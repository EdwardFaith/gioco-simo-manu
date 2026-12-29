// EYE IN THE SKY - (Claude di Manu) LA REGIA DELLA CAMPAGNA (EyeShots.h).
#include "Terra/EyeShots.h"
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/PostProcessComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeStory;

namespace EyeShots
{
	namespace
	{
		TArray<FShot> Reel;
		int32 Now = -1;
		float ShotT = 0.f, SkipT = 0.f, JoltK = 0.f, NowRoll = 0.f, NoiseT = 0.f;
		bool bMaySkip = true, bCut = false;
		FVector EyeAt = FVector::ZeroVector, LookAt = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Glass;   // il fuoco

		FVector Spline(const FVector& A, const FVector& B, const FVector& C, const FVector& D, float K)
		{
			const FVector M1 = (C - A) * 0.5f, M2 = (D - B) * 0.5f;
			const float K2 = K * K, K3 = K2 * K;
			return B * (2.f * K3 - 3.f * K2 + 1.f) + M1 * (K3 - 2.f * K2 + K) + C * (-2.f * K3 + 3.f * K2) + M2 * (K3 - K2);
		}
		void Read(const FShot& Q, float T, FVector& At, FVector& Look, float& Fov, float& Roll)
		{
			const TArray<FKey>& L = Q.Keys;
			const int32 N = L.Num();
			int32 i = 0;
			while (i < N - 2 && T >= L[i + 1].T) { ++i; }
			const int32 j = FMath::Min(i + 1, N - 1);
			float K = j == i ? 0.f : FMath::Clamp((T - L[i].T) / FMath::Max(0.01f, L[j].T - L[i].T), 0.f, 1.f);
			if (N == 2) { K = FMath::Lerp(K, FMath::SmoothStep(0.f, 1.f, K), 0.65f); }   // due punti soli: si parte e ci si ferma piano
			const FKey& P0 = L[FMath::Max(0, i - 1)]; const FKey& P1 = L[i]; const FKey& P2 = L[j]; const FKey& P3 = L[FMath::Min(N - 1, j + 1)];
			At = Spline(P0.At, P1.At, P2.At, P3.At, K);
			Look = Spline(P0.Look, P1.Look, P2.Look, P3.Look, K);
			Fov = FMath::Lerp(P1.Fov, P2.Fov, FMath::SmoothStep(0.f, 1.f, K));
			Roll = FMath::Lerp(P1.Roll, P2.Roll, FMath::SmoothStep(0.f, 1.f, K));
		}
		float Length(const FShot& Q) { return Q.Keys.Num() ? Q.Keys.Last().T : 0.f; }
	}

	FRotator Hand(float C, float Power)
	{
		auto N = [](float X) { return FMath::PerlinNoise1D(X); };
		return FRotator(N(C * 0.9f) * 1.5f + N(C * 3.7f + 20.f) * 0.35f, N(C * 0.7f + 40.f) * 1.7f + N(C * 3.1f + 60.f) * 0.4f, N(C * 0.6f + 80.f) * 1.1f) * Power;
	}

	void Focus(AEyeSurvivor* P, float Dist, float Fstop)
	{
		AActor* A = Glass.Get();
		if (Fstop <= 0.f) { if (A) { A->Destroy(); } return; }
		if (!A)
		{
			A = P->GetWorld()->SpawnActor<AActor>();
			if (!A) { return; }
			Glass = A;
			UPostProcessComponent* Pp = NewObject<UPostProcessComponent>(A, TEXT("Fuoco"));
			A->SetRootComponent(Pp);
			Pp->bUnbound = true; Pp->Priority = 55.f;
			Pp->Settings.bOverride_DepthOfFieldFstop = Pp->Settings.bOverride_DepthOfFieldSensorWidth = Pp->Settings.bOverride_DepthOfFieldFocalDistance = true;
			Pp->Settings.DepthOfFieldSensorWidth = 60.f;
			Pp->Settings.DepthOfFieldFocalDistance = Dist;
			Pp->RegisterComponent();
		}
		if (UPostProcessComponent* Pp = A->FindComponentByClass<UPostProcessComponent>())
		{
			Pp->Settings.DepthOfFieldFstop = Fstop;
			Pp->Settings.DepthOfFieldFocalDistance = FMath::Max(30.f, bCut ? Dist : FMath::Lerp(Pp->Settings.DepthOfFieldFocalDistance, Dist, 0.12f));
		}
	}

	bool On() { return Now >= 0; }
	int32 Shot() { return Now; }
	float Time() { return ShotT; }
	void Jolt(float Power) { JoltK = FMath::Max(JoltK, Power); }

	void Play(AEyeSurvivor* P, TArray<FShot>&& Film, bool bSkip)
	{
		Reel = MoveTemp(Film);
		Reel.RemoveAll([](const FShot& Q) { return Q.Keys.Num() == 0; });
		Now = Reel.Num() ? 0 : -1;
		ShotT = SkipT = JoltK = 0.f; bMaySkip = bSkip; bCut = true;
		if (Now < 0) { return; }
		S.bLock = true; S.Screen = EScreen::Film; S.Bars = FMath::Max(S.Bars, 0.01f);
	}

	void Stop(AEyeSurvivor* P)
	{
		if (Now < 0) { return; }
		Now = -1; Reel.Reset();
		Focus(P, 0.f, 0.f);
		P->SetSeatCam(false);
		S.bLock = false; S.Zoom = 0.f;
		if (S.Screen == EScreen::Film) { S.Screen = EScreen::None; }
	}

	bool Tick(AEyeSurvivor* P, float Dt)
	{
		if (Now < 0) { return false; }
		// saltare: si tiene SPAZIO; le azioni delle scene si fanno lo stesso
		const APlayerController* PC = Cast<APlayerController>(P->GetController());
		const bool bHeld = bMaySkip && PC && (PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom));
		SkipT = bHeld ? SkipT + Dt : 0.f;
		S.Skip = bMaySkip ? FMath::Clamp(SkipT / 0.8f, 0.f, 1.f) : 0.f;
		ShotT += Dt; NoiseT += Dt; JoltK = FMath::Max(0.f, JoltK - Dt * 0.9f);
		if (S.Skip >= 1.f)
		{
			for (; Now < Reel.Num(); ++Now) { ShotT = Length(Reel[Now]); if (Reel[Now].Act) { Reel[Now].Act(ShotT, 0.f); } }
			S.Skip = 0.f;
		}
		else if (ShotT >= Length(Reel[Now]))
		{
			if (Reel[Now].Act) { Reel[Now].Act(Length(Reel[Now]), Dt); }
			ShotT = 0.f; ++Now; bCut = true;
		}
		if (Now >= Reel.Num()) { Now = 0; Stop(P); return false; }
		const FShot& Q = Reel[Now];
		if (Q.Act) { Q.Act(ShotT, Dt); }
		if (Now < 0) { return false; }   // l'azione ha chiuso il filmato
		FVector At, Look; float Fov, Roll;
		Read(Q, ShotT, At, Look, Fov, Roll);
		if (Q.Follow) { const FVector F = Q.Follow(); LookAt = bCut ? F : FMath::VInterpTo(LookAt, F, Dt, 5.f); Look = LookAt; }
		// la camera non sta mai dentro un muro: se la scena e' cambiata (crolli, armadi) si avvicina a quello che guarda finche' e' libera
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P))
		{
			const FVector To = (Look - At).GetSafeNormal();
			const float Far = (float)FVector::Dist(Look, At) - 40.f;
			for (float D = 0.f; D < FMath::Min(Far, 900.f) && (W->IsSolid(AEyeVoxelWorld::ToVoxel(At)) || W->IsSolid(AEyeVoxelWorld::ToVoxel(At + To * 14.f))); D += 20.f) { At += To * 20.f; }
		}
		EyeAt = At;
		const FRotator Aim = (Look - At).Rotation(), Hd = Hand(NoiseT, Q.Shake + JoltK * 3.f);
		const FRotator Big = FRotator(FMath::PerlinNoise1D(NoiseT * 19.f), FMath::PerlinNoise1D(NoiseT * 17.f + 9.f), FMath::PerlinNoise1D(NoiseT * 15.f + 33.f)) * JoltK * 5.f;
		P->SetSeatCam(true, At + Aim.RotateVector(FVector(0.f, FMath::PerlinNoise1D(NoiseT * 0.8f + 7.f), FMath::PerlinNoise1D(NoiseT * 1.1f + 70.f)) * 3.f * Q.Shake), true, FRotator(Aim.Pitch + Hd.Pitch + Big.Pitch, Aim.Yaw + Hd.Yaw + Big.Yaw, Roll + Hd.Roll + Big.Roll));
		S.Zoom = Fov;
		Focus(P, (float)FVector::Dist(At, Look), Q.Fstop);
		bCut = false;
		return true;
	}
}
