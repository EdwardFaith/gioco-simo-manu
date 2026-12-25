// EYE IN THE SKY - (Claude di Simo) I pezzi degli incrociatori: vedi Terra/EyeCruiserParts.h.
#include "Terra/EyeCruiserParts.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSurvivor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace EyeCruiser
{
	namespace
	{
		const TCHAR* FacLetter(int32 Side) { return Side == 0 ? TEXT("R") : (Side == 1 ? TEXT("O") : TEXT("V")); }

		struct FBuilder
		{
			AActor* Owner = nullptr;
			USceneComponent* Root = nullptr;
			FSet* S = nullptr;
			bool bMissing = false;

			FPart* Add(const TCHAR* Name, EPart K, const FVector& Fly, const FRotator& FR, const FVector& Land, const FRotator& LR, const FVector& Sc, float HP, bool bLeft = false)
			{
				const FString N = FString::Printf(TEXT("INC_%s_%s"), FacLetter(S->Side), Name);
				UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), *N, *N));
				if (!SM) { bMissing = true; return nullptr; }
				if (S->Parts.Num() >= 32) { return nullptr; }   // la maschera di rete ne tiene 32
				FPart& P = S->Parts.AddDefaulted_GetRef();
				P.Kind = K;
				const float Y = bLeft ? -1.f : 1.f;
				P.Fly = FVector(Fly.X, Fly.Y * Y, Fly.Z);
				P.Land = FVector(Land.X, Land.Y * Y, Land.Z);
				P.FlyRot = FRotator(FR.Pitch, FR.Yaw * Y, FR.Roll * Y);
				P.LandRot = FRotator(LR.Pitch, LR.Yaw * Y, LR.Roll * Y);
				P.Scale = FVector(Sc.X, Sc.Y * Y, Sc.Z);
				P.HP = P.MaxHP = HP * EyeCapitalTough::Parts;   // (Claude di Manu) tre motori cadevano in cinque secondi
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
				C->SetupAttachment(Root);
				C->SetStaticMesh(SM);
				C->SetRelativeLocationAndRotation(P.Fly, P.FlyRot);
				C->SetRelativeScale3D(P.Scale);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetCastShadow(true);
				C->SetBoundsScale(1.5f);   // la curva del pianeta (M_Corpo) li sposta un po'
				C->bNeverDistanceCull = true;
				C->RegisterComponent();
				Owner->AddInstanceComponent(C);
				P.C = C;
				return &P;
			}
			void Pair(const TCHAR* Name, EPart K, const FVector& Fly, const FRotator& FR, const FVector& Land, const FRotator& LR, const FVector& Sc, float HP, int32 Index = 0, const FVector& Tip = FVector::ZeroVector)
			{
				for (int32 s = 0; s < 2; ++s)
				{
					if (FPart* P = Add(Name, K, Fly, FR, Land, LR, Sc, HP, s == 1)) { P->Index = Index; P->Tip = Tip; }
				}
			}
		};

		FQuat PartQuat(const FPart& P, float K) { return FQuat::Slerp(P.FlyRot.Quaternion(), P.LandRot.Quaternion(), K); }
	}

	const TCHAR* PartName(EPart K)
	{
		switch (K)
		{
		case EPart::Turret: return TEXT("UNA TORRETTA");
		case EPart::Engine: return TEXT("UN MOTORE");
		case EPart::Bridge: return TEXT("IL PONTE DI COMANDO");
		case EPart::Wing: return TEXT("UN'ALA");
		case EPart::Ring: return TEXT("UN ANELLO");
		case EPart::Eye: return TEXT("L'OCCHIO");
		case EPart::Track: return TEXT("UN CINGOLO");
		case EPart::Leg: return TEXT("UNA ZAMPA");
		case EPart::Rib: return TEXT("UNA COSTOLA");
		default: return TEXT("LE UOVA");
		}
	}

	bool Build(AActor* Owner, USceneComponent* Root, int32 Side, FSet& Out)
	{
		Out = FSet();
		Out.Side = Side;
		if (!Owner || !Root) { return false; }
		FBuilder B{ Owner, Root, &Out };
		const FRotator Z = FRotator::ZeroRotator;
		if (Side == 0)
		{
			// ROSSI (rif. 14, 05): l'occhio a prua, le ali a freccia, tre motori, il ponte a gradoni, sei torrette a due canne
			if (FPart* P = B.Add(TEXT("Occhio"), EPart::Eye, FVector(24500, 0, 0), Z, FVector(24500, 0, 0), Z, FVector(30.f), 12.f)) { P->Tip = FVector(160, 0, 0); }
			B.Add(TEXT("Ponte"), EPart::Bridge, FVector(-6000, 0, 5800), Z, FVector(-6000, 0, 5800), Z, FVector(14.f), 10.f);
			const float TX[3] = { 12000.f, 3000.f, -14000.f }, TZ[3] = { 4500.f, 5200.f, 4200.f };
			for (int32 k = 0; k < 3; ++k) { B.Pair(TEXT("Torretta"), EPart::Turret, FVector(TX[k], 3600, TZ[k]), Z, FVector(TX[k], 3600, TZ[k]), Z, FVector(10.f), 4.f, k, FVector(450, 0, 98)); }
			B.Pair(TEXT("Motore"), EPart::Engine, FVector(-26500, 4500, -300), Z, FVector(-26500, 4500, -300), Z, FVector(13.f), 7.f);
			B.Add(TEXT("Motore"), EPart::Engine, FVector(-25500, 0, 3200), Z, FVector(-25500, 0, 3200), Z, FVector(13.f), 7.f);
			B.Pair(TEXT("Ala"), EPart::Wing, FVector(-4000, 6200, -800), Z, FVector(-5000, 6000, 600), FRotator(0, 0, -55), FVector(16.f), 9.f);
			for (int32 k = 0; k < 2; ++k) { const float X = k ? -13000.f : 13000.f; B.Pair(TEXT("Cingolo"), EPart::Track, FVector(X, 5200, -2600), Z, FVector(X, 5200, -5600), Z, FVector(14.f), 10.f); }
			Out.GroundOff = 5600.f + 240.f * 14.f;
		}
		else if (Side == 1)
		{
			// ORO (rif. 13, 04): marmo e oro, due anelli attorno allo scafo, le ali di luce, i cannoni che fluttuano
			B.Add(TEXT("Ponte"), EPart::Bridge, FVector(14000, 0, 3000), Z, FVector(14000, 0, 3000), Z, FVector(12.f), 10.f);
			B.Add(TEXT("Anello"), EPart::Ring, FVector(5000, 0, 0), Z, FVector(-1000, 0, 13500), FRotator(0, 55, 0), FVector(13.f), 12.f);
			B.Add(TEXT("Anello"), EPart::Ring, FVector(-9000, 0, 0), Z, FVector(-1000, 0, 13500), FRotator(0, -55, 0), FVector(13.f), 12.f);
			B.Pair(TEXT("Ala"), EPart::Wing, FVector(0, 3500, 1500), Z, FVector(-2000, 3500, 2500), FRotator(0, 25, -35), FVector(15.f), 9.f);
			B.Pair(TEXT("Motore"), EPart::Engine, FVector(-27500, 2800, 0), Z, FVector(-27500, 2800, 0), Z, FVector(12.f), 7.f);
			const float TX[3] = { 9000.f, -2000.f, -14500.f }, TZ[3] = { 3600.f, 3850.f, 3200.f };
			for (int32 k = 0; k < 3; ++k) { B.Pair(TEXT("Torretta"), EPart::Turret, FVector(TX[k], 2600, TZ[k]), Z, FVector(TX[k], 2600, TZ[k]), Z, FVector(10.f), 4.f, k, FVector(285, 0, 120)); }
			for (int32 k = 0; k < 2; ++k) { const float X = k ? -12500.f : 12500.f; B.Pair(TEXT("Cingolo"), EPart::Track, FVector(X, 4200, -1200), Z, FVector(X, 4200, -4300), Z, FVector(14.f), 10.f); }
			Out.GroundOff = 4300.f + 240.f * 14.f;
		}
		else
		{
			// VERDI (rif. 06, 08, 12): carapace di chitina, la testa con gli otto occhi, le costole, le uova, OTTO ZAMPE DI RAGNO
			B.Add(TEXT("Ponte"), EPart::Bridge, FVector(23000, 0, 0), Z, FVector(23000, 0, 0), Z, FVector(12.f), 10.f);
			const float RX[5] = { -24000.f, -19000.f, -14000.f, -9000.f, -4000.f };
			for (int32 k = 0; k < 5; ++k)
			{
				const float D = (RX[k] + 13000.f) / 15000.f;
				const float F = FMath::Max(0.6f, FMath::Sqrt(FMath::Max(0.f, 1.f - D * D))) + 0.08f;
				B.Add(TEXT("Costola"), EPart::Rib, FVector(RX[k], 0, -1500), Z, FVector(RX[k], 0, -1500), Z, FVector(21.f, 21.f * F, 23.f * F), 5.f);
			}
			const float LX[4] = { 19000.f, 14500.f, 10000.f, 5500.f };
			for (int32 k = 0; k < 4; ++k) { B.Pair(TEXT("Zampa"), EPart::Leg, FVector(LX[k], 6500, 0), FRotator(0, 75, -35), FVector(LX[k], 6500, 0), FRotator(0, -35 + k * 23.f, 0), FVector(13.f), 6.f, k); }
			B.Pair(TEXT("Motore"), EPart::Engine, FVector(-28500, 3500, 1000), Z, FVector(-28500, 3500, 1000), Z, FVector(12.f), 7.f);
			const float TX[3] = { -21500.f, -16500.f, -6500.f }, TZ[3] = { 6500.f, 7900.f, 7200.f };
			for (int32 k = 0; k < 3; ++k) { B.Pair(TEXT("Torretta"), EPart::Turret, FVector(TX[k], 5000, TZ[k]), Z, FVector(TX[k], 5000, TZ[k]), Z, FVector(9.f), 4.f, k, FVector(345, 0, 70)); }
			B.Pair(TEXT("Sacco"), EPart::Eggs, FVector(-9000, 4500, -6500), FRotator(0, 0, 180), FVector(-9000, 4500, -6500), FRotator(0, 0, 180), FVector(11.f), 5.f);
			Out.GroundOff = 900.f * 13.f - 100.f;
		}
		Out.bModels = !B.bMissing && Out.Parts.Num() > 0;
		if (B.bMissing) { UE_LOG(LogTemp, Warning, TEXT("EyeCruiser: mancano dei modelli SM_INC_* in /Game/Modelli (Tools/incrociatori_blender.py)")); }
		UE_LOG(LogTemp, Display, TEXT("EyeCruiser: fazione %d, %d pezzi, a terra a %.0f m sotto il centro"), Side, Out.Parts.Num(), Out.GroundOff / 100.f);
		return Out.bModels;
	}

	void Pose(FSet& S, float Ground, float Moved, float Time)
	{
		S.Ground = Ground;
		if (Ground > 0.5f) { S.Walk += FMath::Abs(Moved); }
		const float KT = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Ground * 1.7f, 0.f, 1.f));          // cingoli e zampe, prima
		const float KW = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Ground * 1.7f - 0.7f, 0.f, 1.f));   // ali e anelli, dopo
		for (FPart& P : S.Parts)
		{
			if (P.bGone || !P.C) { continue; }
			const float K = (P.Kind == EPart::Track || P.Kind == EPart::Leg) ? KT : KW;
			FVector L = FMath::Lerp(P.Fly, P.Land, K);
			FQuat Q = PartQuat(P, K);
			const float Sg = P.Scale.Y < 0.f ? -1.f : 1.f;
			if (P.Kind == EPart::Ring)
			{
				// gli anelli girano sempre piano; da carro salgono sopra e girano veloci (rif. 04)
				Q = Q * FQuat(FVector::XAxisVector, Time * (0.12f + 0.55f * KW) * (P.Fly.X > 0.f ? 1.f : -1.f));
				L.Z += FMath::Sin(Time * 0.8f + P.Fly.X) * 300.f * KW;
			}
			else if (P.Kind == EPart::Leg && KT > 0.f)
			{
				// IL PASSO DEL RAGNO: le zampe vanno avanti e indietro a coppie alterne, la punta si alza quando torna avanti
				const float Ph = S.Walk / 2600.f + P.Index * PI * 0.5f + (Sg < 0.f ? PI : 0.f);
				const FRotator Add(0.f, FMath::Sin(Ph) * 14.f * Sg * KT, -FMath::Max(0.f, FMath::Cos(Ph)) * 9.f * Sg * KT);
				Q = Add.Quaternion() * Q;
			}
			else if (P.Kind == EPart::Track && KT > 0.f)
			{
				L.Z += FMath::Sin(S.Walk / 900.f + P.Fly.X * 0.001f) * 25.f * KT;   // sobbalza sul terreno
			}
			P.C->SetRelativeLocationAndRotation(L, Q);
		}
	}

	TArray<int32> Hit(FSet& S, USceneComponent* Root, const FVector& At, float Radius, float Damage)
	{
		TArray<int32> Broken;
		for (int32 i = 0; i < S.Parts.Num(); ++i)
		{
			FPart& P = S.Parts[i];
			if (P.bGone || !P.C) { continue; }
			const FBoxSphereBounds& B = P.C->Bounds;
			float D = FVector::Dist(At, B.Origin) - B.SphereRadius * 0.75f;
			if (D > Radius + B.SphereRadius) { continue; }
			if (HasShape(P)) { D = TouchPart(P, At, Radius); if (D < 0.f) { continue; } D -= 300.f; }   // la distanza vera: addosso danno pieno, vicino meta'
			if (D > Radius) { continue; }
			EyeCarve::Hit(P.C, At, FMath::Max(Radius * 0.5f, 60.f));   // (Claude di Manu) il buco a cubi dove ha preso
			P.HP -= Damage * (D < 0.f ? 1.f : 0.5f);
			P.Flash = 1.f;
			if (P.HP <= 0.f) { Break(S, i, Root, true); Broken.Add(i); }
		}
		return Broken;
	}

	void Break(FSet& S, int32 Idx, USceneComponent* Root, bool bFx)
	{
		if (!S.Parts.IsValidIndex(Idx)) { return; }
		FPart& P = S.Parts[Idx];
		if (P.bGone || !P.C) { return; }
		P.bGone = true;
		P.HP = 0.f;
		const FVector W = P.C->Bounds.Origin;
		const float Size = FMath::Clamp(P.C->Bounds.SphereRadius * 0.6f, 1500.f, 7000.f);
		const FVector Ctr = Root ? Root->GetComponentLocation() : W;
		P.C->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		P.bFalling = true;
		P.FallT = 0.f;
		P.Vel = (W - Ctr).GetSafeNormal2D() * FMath::FRandRange(1500.f, 3000.f) + FVector(0.f, 0.f, FMath::FRandRange(600.f, 1500.f));
		P.Spin = FRotator(FMath::FRandRange(-35.f, 35.f), FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-45.f, 45.f));
		P.C->SetCustomPrimitiveDataFloat(3, 0.6f);   // bruciato
		EyeCarve::Hit(P.C, W + (Ctr - W).GetSafeNormal() * P.C->Bounds.SphereRadius * 0.5f, P.C->Bounds.SphereRadius * 0.3f);
		if (!bFx) { return; }
		UObject* Ctx = P.C->GetOwner();
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			FX->Fireball(W, Size);
			FX->Fireball(W + FMath::VRand() * Size * 0.5f, Size * 0.6f);
			FX->Flash(W, FLinearColor(1.f, 0.55f, 0.2f), 40.f, Size * 30.f, 0.6f);
			FX->Smoke(W, 6, Size * 1.4f, FLinearColor(0.05f, 0.04f, 0.035f), 14.f, 300.f);
			FX->Debris(W, FLinearColor(0.12f, 0.1f, 0.09f), 14, P.Vel, 4000.f, 220.f);
		}
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->PlayFar(TEXT("explosion_far"), W, 1.f, 0.55f, 500000.f); }
		AEyeSurvivor::Shake(Ctx, W, 0.5f, 60000.f);
	}

	void Tick(FSet& S, float Dt, UObject* Ctx, bool bHost)
	{
		AEyeTerraFX* FX = nullptr;
		AEyeVoxelWorld* VW = nullptr;
		for (FPart& P : S.Parts)
		{
			if (!P.C) { continue; }
			if (P.Flash > 0.f)
			{
				P.Flash = FMath::Max(0.f, P.Flash - Dt * 4.f);
				P.C->SetCustomPrimitiveDataFloat(4, P.Flash);
			}
			if (!P.bFalling) { continue; }
			if (!FX) { FX = AEyeTerraFX::Get(Ctx); VW = AEyeVoxelWorld::Get(Ctx); }
			P.FallT += Dt;
			P.Vel.Z -= 1960.f * Dt;
			P.Vel *= 1.f - 0.05f * Dt;
			const FVector Pos = P.C->GetComponentLocation() + P.Vel * Dt;
			P.C->SetWorldLocationAndRotation(Pos, (P.C->GetComponentRotation() + P.Spin * Dt));
			if (FX && FMath::FRand() < Dt * 10.f)
			{
				FX->Smoke(P.C->Bounds.Origin, 1, 2600.f, FLinearColor(0.04f, 0.035f, 0.03f), 16.f, 200.f);
				if (FMath::FRand() < 0.4f) { FX->Fireball(P.C->Bounds.Origin, 900.f); }
			}
			const float G = VW ? VW->GroundZ(Pos) : -1e9f;
			if (Pos.Z < G + 300.f || P.FallT > 40.f)
			{
				// arriva a terra: scoppia e scava
				P.bFalling = false;
				P.C->SetVisibility(false, true);
				if (P.FallT <= 40.f)
				{
					const FVector At(Pos.X, Pos.Y, G + 200.f);
					const float Size = FMath::Clamp(P.C->Bounds.SphereRadius * 0.4f, 1200.f, 4000.f);
					if (FX) { FX->Fireball(At, Size * 1.5f); FX->Smoke(At, 8, Size * 2.f, FLinearColor(0.05f, 0.04f, 0.035f), 18.f, 300.f); }
					if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->PlayFar(TEXT("explosion_far"), At, 1.f, 0.5f, 300000.f); }
					AEyeSurvivor::Shake(Ctx, At, 0.6f, 40000.f);
					if (bHost && VW) { VW->Carve(At, Size, true, 12); }
				}
			}
		}
	}

	void Restore(FSet& S, USceneComponent* Root)
	{
		for (FPart& P : S.Parts)
		{
			if (!P.C) { continue; }
			if (P.bGone || P.bFalling)
			{
				P.C->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform);
				P.C->SetRelativeScale3D(P.Scale);
				P.C->SetVisibility(true, true);
				P.C->SetCustomPrimitiveDataFloat(3, 0.f);
			}
			EyeCarve::Heal(P.C);
			P.bGone = false;
			P.bFalling = false;
			P.HP = P.MaxHP;
			P.Aim = FRotator::ZeroRotator; P.ReloadAA = P.Lock = P.Kick = 0.f; P.Tracked.Reset();
			P.C->SetRelativeLocationAndRotation(P.Fly, P.FlyRot);
		}
		S.Ground = 0.f;
	}

	int32 Count(const FSet& S, EPart K, bool bAlive)
	{
		int32 N = 0;
		for (const FPart& P : S.Parts) { if (P.Kind == K && (!bAlive || !P.bGone)) { ++N; } }
		return N;
	}

	int32 EnginesLeft(const FSet& S) { return Count(S, EPart::Engine, true); }

	uint32 GoneMask(const FSet& S)
	{
		uint32 M = 0;
		for (int32 i = 0; i < S.Parts.Num() && i < 32; ++i) { if (S.Parts[i].bGone) { M |= 1u << i; } }
		return M;
	}

	void ApplyMask(FSet& S, uint32 Mask, USceneComponent* Root)
	{
		bool bAnyBack = false;
		for (int32 i = 0; i < S.Parts.Num() && i < 32; ++i)
		{
			const bool bGone = (Mask >> i) & 1u;
			if (bGone && !S.Parts[i].bGone) { Break(S, i, Root, true); }
			else if (!bGone && S.Parts[i].bGone) { bAnyBack = true; }
		}
		if (bAnyBack && Mask == 0) { Restore(S, Root); }
	}

	void Guns(const FSet& S, TArray<FVector>& Out)
	{
		for (const FPart& P : S.Parts)
		{
			if (P.bGone || !P.C || (P.Kind != EPart::Turret && P.Kind != EPart::Eye)) { continue; }
			Out.Add(P.C->GetRelativeTransform().TransformPosition(P.Tip));   // (Astra) la bocca vera, dopo che la torretta si e' girata
		}
	}

	bool Ray(const FSet& S, const FVector& Start, const FVector& Dir, float& Best)
	{
		bool bHit = false;
		for (const FPart& P : S.Parts)
		{
			if (P.bGone || !P.C) { continue; }
			if (HasShape(P)) { if (FMath::PointDistToLine(P.C->Bounds.Origin, Dir, Start) <= P.C->Bounds.SphereRadius) { bHit |= RayPart(P, Start, Dir, Best); } continue; }   // la forma vera
			const FVector O = P.C->Bounds.Origin;
			const float R = P.C->Bounds.SphereRadius * 0.7f;
			const float T = FVector::DotProduct(O - Start, Dir);
			if (T < -R || T - R > Best) { continue; }
			const float D2 = FVector::DistSquared(Start + Dir * T, O);
			if (D2 > R * R) { continue; }
			const float T0 = FMath::Max(0.f, T - FMath::Sqrt(R * R - D2));
			if (T0 < Best) { Best = T0; bHit = true; }
		}
		return bHit;
	}

	float Dist(const FSet& S, const FVector& Pt)
	{
		float Best = 1e20f;
		for (const FPart& P : S.Parts)
		{
			if (P.bGone || !P.C) { continue; }
			Best = FMath::Min(Best, FMath::Max(0.f, FVector::Dist(Pt, P.C->Bounds.Origin) - P.C->Bounds.SphereRadius * 0.7f));
		}
		return Best;
	}
}
