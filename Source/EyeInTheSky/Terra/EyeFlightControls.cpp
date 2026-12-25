#include "Terra/EyeFlightControls.h"
#include "Terra/EyeSurvivor.h"
#include "Misc/ConfigCacheIni.h"
#include "GameFramework/PlayerController.h"

namespace EyeFlight
{
	static FSettings GSettings;
	static bool bLoaded = false;

	static int32 ReadInt(const TCHAR* Key, int32 Default)
	{
		int32 V = Default;
		if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), Key, V, GGameUserSettingsIni); }
		return V;
	}

	void Reload()
	{
		GSettings.Sens = FMath::Clamp(ReadInt(TEXT("FlySens"), 100), 20, 300) / 100.f;
		GSettings.bInvertY = ReadInt(TEXT("FlyInvert"), 0) != 0;
		GSettings.bStrafeAD = ReadInt(TEXT("FlyStrafe"), 0) != 0;
		GSettings.bHover = ReadInt(TEXT("FlyHover"), 1) != 0;
		bLoaded = true;
	}

	const FSettings& Get()
	{
		if (!bLoaded) { Reload(); }
		return GSettings;
	}

	static bool bFreeToggle = false;
	static uint64 FreeToggleFrame = 0;

	bool FreeLook(const APlayerController* PC)
	{
		if (!PC) { return bFreeToggle; }
		// K: acceso/spento (una volta sola per fotogramma: lo chiedono la nave, la navetta e la telecamera)
		if (PC->WasInputKeyJustPressed(EKeys::K) && FreeToggleFrame != GFrameCounter)
		{
			FreeToggleFrame = GFrameCounter;
			bFreeToggle = !bFreeToggle;
		}
		return bFreeToggle || PC->IsInputKeyDown(EKeys::LeftAlt) || PC->IsInputKeyDown(EKeys::RightAlt);
	}

	bool IsFreeLookToggled() { return bFreeToggle; }
	void ResetFreeLook() { bFreeToggle = false; }

	float Turn(float Err, float& Spin, float Max, float Accel, float Resp, float Dt)
	{
		if (Dt <= 0.f) { return 0.f; }
		const float Far = FMath::Abs(Err);
		const float Want = FMath::Sign(Err) * FMath::Min3(Far * Resp, Max, FMath::Sqrt(1.5f * Accel * Far));
		Spin = FMath::FInterpConstantTo(Spin, Want, Dt, Accel);
		const float Step = Spin * Dt;
		if (Step * Err > 0.f && FMath::Abs(Step) > Far) { Spin = 0.f; return Err; }   // non si va oltre
		return Step;
	}

	void SteerWithMouse(AEyeSurvivor* Pilot, bool bFreeLook, float& HelmYaw, float& HelmPitch, float MaxPitch, bool& bFreeWas)
	{
		if (!Pilot) { return; }
		if (bFreeLook)
		{
			// sguardo libero: la prua resta dov'e', il mouse muove solo gli occhi
			bFreeWas = true;
			return;
		}
		if (bFreeWas)
		{
			// lasciato ALT: la vista torna sulla prua
			bFreeWas = false;
			Pilot->SetView(HelmYaw, HelmPitch);
			return;
		}
		// quanto si e' mosso il mouse dall'ultima volta (la vista era stata messa sulla prua)
		const FRotator View = Pilot->GetView();
		const FSettings& S = Get();
		const float DY = FMath::FindDeltaAngleDegrees(HelmYaw, View.Yaw);
		const float DP = FMath::FindDeltaAngleDegrees(HelmPitch, View.Pitch);
		HelmYaw = FRotator::NormalizeAxis(HelmYaw + DY * S.Sens);
		HelmPitch = FMath::Clamp(HelmPitch + DP * S.Sens * (S.bInvertY ? -1.f : 1.f), -MaxPitch, MaxPitch);
		Pilot->SetView(HelmYaw, HelmPitch);
	}
}

#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Space/EyeTerraSpace.h"

namespace EyeFlight
{
	float SweepGround(const UObject* Ctx, const FVector& From, FVector& InOutVel, float Dt, float Clearance, bool bBlocks)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || Dt <= 0.f) { return 0.f; }
		const FVector Move = InOutVel * Dt;
		const float Len = Move.Size();
		if (Len < 1.f) { return 0.f; }
		FVector FreeC;
		double FreeR = 0.0;
		const bool bFree = AEyeTerraSpace::GetFreeOrbit(Ctx, FreeC, FreeR);
		// quanto e' sopra il "pavimento" un punto, e verso dove e' "su"
		auto Above = [&](const FVector& P, FVector& Up) -> float
		{
			if (bFree)
			{
				const FVector3d D = FVector3d(P) - FVector3d(FreeC);
				Up = FVector(D.GetSafeNormal());
				return (float)(D.Size() - FreeR);
			}
			Up = FVector::UpVector;
			const EyeTerra::FColumnSample S = W->GetGen().Sample(FMath::FloorToInt(P.X / EyeTerra::VoxelSize), FMath::FloorToInt(P.Y / EyeTerra::VoxelSize));
			return P.Z - FMath::Max(S.Height, EyeTerra::WaterLevel) * EyeTerra::VoxelSize;
		};
		const int32 Steps = FMath::Clamp(FMath::CeilToInt(Len / 250.f), 1, 96);
		FVector Up = FVector::UpVector;
		float Hit = -1.f;
		for (int32 i = 1; i <= Steps; ++i)
		{
			const FVector P = From + Move * (i / (float)Steps);
			if (Above(P, Up) < Clearance) { Hit = (i - 1) / (float)Steps; break; }
		}
		// i palazzi e le rocce gia' caricati: un raggio lungo il tratto
		if (bBlocks && !bFree)
		{
			FIntVector V; FVector HitP, N; float D = 0.f;
			const FVector Dir = Move / Len;
			if (W->Raycast(From, Dir, Len + Clearance, V, HitP, N, D))
			{
				const float F = FMath::Max(0.f, (D - Clearance) / Len);
				if (Hit < 0.f || F < Hit) { Hit = F; Up = N.IsNearlyZero() ? -Dir : N; }
			}
		}
		if (Hit < 0.f)
		{
			return 0.f;
		}
		// l'urto: la parte di velocita' contro il suolo si annulla, il resto scivola (frenato)
		const float Into = -FVector::DotProduct(InOutVel, Up);
		if (Into <= 0.f) { return 0.f; }   // si sta gia' allontanando
		FVector Slide = InOutVel + Up * Into;
		Slide *= Into > 2500.f ? 0.35f : 0.85f;
		// la nave resta dov'e' (fuori): niente piu' velocita' verso il suolo; se e' gia' troppo vicina, la spinge fuori
		FVector UpHere;
		const float Now = Above(From, UpHere);
		InOutVel = Slide + (Now < Clearance ? UpHere * FMath::Min((Clearance - Now) / Dt, 3000.f) : FVector::ZeroVector);
		return Into;
	}
}
