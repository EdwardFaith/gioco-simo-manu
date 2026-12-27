// EYE IN THE SKY - (Claude di Simo) I pezzi dei mega robot: vedi Terra/EyeRobotParts.h.
#include "Terra/EyeRobotParts.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSurvivor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace EyeRobot
{
	int32 Add(FSet& S, AActor* Owner, USceneComponent* Parent, const TCHAR* Mesh, const FVector& Loc, const FRotator& Rot, float Scale, float HP,
		EAnim Anim, float Speed, float Amount, bool bLeft)
	{
		if (!Owner || !Parent || S.Parts.Num() >= 32) { return -1; }
		const FString N = Mesh;
		UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), *N, *N));
		if (!SM) { return -1; }
		FPart& P = S.Parts.AddDefaulted_GetRef();
		const float Y = bLeft ? -1.f : 1.f;
		P.Parent = Parent;
		P.Loc = FVector(Loc.X, Loc.Y * Y, Loc.Z);
		P.Rot = FRotator(Rot.Pitch, Rot.Yaw * Y, Rot.Roll * Y);
		P.Scale = FVector(Scale, Scale * Y, Scale);
		P.Anim = P.BornAnim = Anim; P.Speed = Speed; P.Amount = Amount; P.Phase = bLeft ? PI : 0.f;
		P.HP = P.MaxHP = HP;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(SM);
		C->SetRelativeLocationAndRotation(P.Loc, P.Rot);
		C->SetRelativeScale3D(P.Scale);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetBoundsScale(1.3f);
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		P.C = C;
		return S.Parts.Num() - 1;
	}

	void Tick(FSet& S, float Dt, UObject* Ctx)
	{
		S.Time += Dt;
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		for (FPart& P : S.Parts)
		{
			if (!P.C) { continue; }
			if (P.Flash > 0.f) { P.Flash = FMath::Max(0.f, P.Flash - Dt * 3.f); P.C->SetCustomPrimitiveDataFloat(4, P.Flash); }
			if (!P.bGone)
			{
				const float T = S.Time * P.Speed + P.Phase;
				switch (P.Anim)
				{
				case EAnim::Spin: P.C->SetRelativeRotation(FQuat(P.Rot) * FQuat(FVector::XAxisVector, FMath::Fmod(T, 2.f * PI))); break;
				case EAnim::SpinY: P.C->SetRelativeRotation(FQuat(P.Rot) * FQuat(FVector::YAxisVector, FMath::Fmod(T, 2.f * PI))); break;
				case EAnim::SpinZ: P.C->SetRelativeRotation(FQuat(P.Rot) * FQuat(FVector::ZAxisVector, FMath::Fmod(T, 2.f * PI))); break;
				case EAnim::Flap: P.C->SetRelativeRotation(FRotator(P.Rot.Pitch, P.Rot.Yaw, P.Rot.Roll + FMath::Sin(T) * P.Amount * FMath::Sign(P.Scale.Y))); break;
				case EAnim::Wave: P.C->SetRelativeRotation(FRotator(P.Rot.Pitch + FMath::Sin(T) * P.Amount, P.Rot.Yaw, P.Rot.Roll)); break;
				case EAnim::Bob: P.C->SetRelativeLocation(P.Loc + FVector(0.f, 0.f, FMath::Sin(T) * P.Amount)); P.C->SetRelativeRotation(FRotator(P.Rot.Pitch + FMath::Sin(T * 0.7f) * 4.f, P.Rot.Yaw, P.Rot.Roll)); break;
				default: break;
				}
				continue;
			}
			if (!P.bFalling) { continue; }
			// il pezzo staccato cade, gira e fuma; a terra scoppia
			P.FallT += Dt;
			P.Vel.Z -= 1960.f * Dt;
			const FVector At = P.C->GetComponentLocation() + P.Vel * Dt;
			P.C->SetWorldLocationAndRotation(At, P.C->GetComponentRotation() + P.Spin * Dt);
			AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
			if (FX && !P.bSoft && FMath::FRand() < Dt * 10.f) { FX->Smoke(At, 1, FMath::Min(S.SmokeMax, P.C->Bounds.SphereRadius * 0.5f), FLinearColor(0.05f, 0.045f, 0.04f), 5.f, 80.f); }
			const float G = W ? W->GroundZ(At) : -1e9f;
			if (At.Z - P.C->Bounds.SphereRadius * 0.3f < G || P.FallT > (P.bSoft ? 4.f : 12.f))
			{
				P.bFalling = false;
				P.C->SetVisibility(false);
				if (P.bSoft) { continue; }
				if (FX) { FX->Fireball(At, FMath::Clamp(P.C->Bounds.SphereRadius * 0.6f, 150.f, 2500.f)); FX->Debris(At, FLinearColor(0.1f, 0.09f, 0.08f), 8, FVector::ZeroVector, 1500.f, FMath::Clamp(P.C->Bounds.SphereRadius * 0.05f, 10.f, 120.f)); }
				if (UEyeSfx* Sx = UEyeSfx::Get(Ctx)) { Sx->Play(TEXT("metal_break"), At, 1.f, 0.7f, 8000.f); }
			}
		}
	}

	int32 Hit(FSet& S, const FVector& At, float Radius, float Damage)
	{
		int32 N = 0;
		for (int32 i = 0; i < S.Parts.Num(); ++i)
		{
			FPart& P = S.Parts[i];
			if (P.bGone || !P.C) { continue; }
			const FBoxSphereBounds& B = P.C->Bounds;
			const float D = FVector::Dist(At, B.Origin) - B.SphereRadius * 0.7f;
			if (D > Radius) { continue; }
			P.HP -= Damage * (D < 0.f ? 1.f : 0.5f);
			P.Flash = 1.f;
			if (P.HP <= 0.f) { Break(S, i, true); ++N; }
		}
		return N;
	}

	void Break(FSet& S, int32 Idx, bool bFx)
	{
		if (!S.Parts.IsValidIndex(Idx)) { return; }
		FPart& P = S.Parts[Idx];
		if (P.bGone || !P.C) { return; }
		P.bGone = true;
		P.HP = 0.f;
		const FVector W = P.C->Bounds.Origin;
		const float R = P.C->Bounds.SphereRadius;
		const FVector Ctr = P.Parent ? P.Parent->GetComponentLocation() : W;
		P.C->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		P.C->SetCustomPrimitiveDataFloat(3, 0.6f);   // bruciato
		EyeCarve::Hit(P.C, W + FMath::VRand() * R * 0.45f, R * 0.3f);   // (Claude di Manu) strappato: si vedono i cubi dentro
		P.bFalling = true;
		P.FallT = 0.f;
		P.Vel = (W - Ctr).GetSafeNormal2D() * FMath::FRandRange(300.f, 900.f) + FVector(0.f, 0.f, FMath::FRandRange(200.f, 700.f));
		P.Spin = FRotator(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f));
		if (P.bSoft)
		{
			P.C->SetCustomPrimitiveDataFloat(3, 0.f);
			P.Vel *= 0.45f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P.C)) { FX->Sparks(W, FVector::UpVector, 5, FLinearColor(0.6f, 0.04f, 0.03f), 500.f); }
			if (UEyeSfx* Sx = UEyeSfx::Get(P.C)) { Sx->Play(TEXT("impact_flesh"), W, 0.35f, FMath::FRandRange(0.8f, 1.f), 3000.f); }
			return;
		}
		if (!bFx) { return; }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(P.C))
		{
			FX->Fireball(W, FMath::Clamp(R * 0.5f, 120.f, 2500.f));
			FX->Flash(W, FLinearColor(1.f, 0.55f, 0.2f), 25.f, R * 4.f, 0.4f);
			FX->Debris(W, FLinearColor(0.12f, 0.1f, 0.09f), 10, P.Vel, 1200.f, FMath::Clamp(R * 0.04f, 8.f, 100.f));
		}
		if (UEyeSfx* Sx = UEyeSfx::Get(P.C)) { Sx->Play(TEXT("explosion_near"), W, 1.f, 1.f, 12000.f); }
		AEyeSurvivor::Shake(P.C, W, 0.3f, 4000.f);
	}

	void BreakAll(FSet& S, bool bFx)
	{
		for (int32 i = 0; i < S.Parts.Num(); ++i) { Break(S, i, bFx); }
	}

	void Restore(FSet& S)
	{
		for (FPart& P : S.Parts)
		{
			if (!P.C || !P.bGone) { continue; }
			P.bGone = false; P.bFalling = false; P.HP = P.MaxHP;
			EyeCarve::Heal(P.C);
			P.C->AttachToComponent(P.Parent, FAttachmentTransformRules::KeepRelativeTransform);
			P.C->SetRelativeLocationAndRotation(P.Loc, P.Rot);
			P.C->SetRelativeScale3D(P.Scale);
			P.C->SetVisibility(true);
			P.C->SetCustomPrimitiveDataFloat(3, 0.f);
		}
	}

	uint32 GoneMask(const FSet& S)
	{
		uint32 M = 0;
		for (int32 i = 0; i < S.Parts.Num() && i < 32; ++i) { if (S.Parts[i].bGone) { M |= (1u << i); } }
		return M;
	}

	void ApplyMask(FSet& S, uint32 Mask)
	{
		if (Mask == 0 && GoneMask(S) != 0) { Restore(S); return; }
		for (int32 i = 0; i < S.Parts.Num() && i < 32; ++i) { if ((Mask & (1u << i)) && !S.Parts[i].bGone) { Break(S, i, true); } }
	}

	int32 Alive(const FSet& S)
	{
		int32 N = 0;
		for (const FPart& P : S.Parts) { N += P.bGone ? 0 : 1; }
		return N;
	}
}
