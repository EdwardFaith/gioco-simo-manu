// EYE IN THE SKY - (Claude di Manu) CHI SUBISCE UN'ESECUZIONE (stessa classe di EyeTerraEnemy.cpp; le mosse stanno in Terra/EyeMelee.cpp).
// Preso, resta davanti a chi lo tiene, si piega e trema; ogni colpo lo fa sobbalzare (Jolt); Rip gli strappa braccia, testa, cuore.
// RETE: comandi 8 (preso) e 9 (strappa), come il calcio e l'esecuzione di prima.
#include "Terra/EyeTerraEnemy.h"

#include "Components/StaticMeshComponent.h"
#include "Core/EyeCarve.h"
#include "Core/EyePose.h"
#include "Engine/StaticMesh.h"
#include "Net/EyeNet.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"

void AEyeTerraEnemy::Grabbed(float Sec, AActor* By, bool bStand)
{
	// chi lo tiene lo vede fermo subito, senza aspettare la risposta di chi ospita
	if (bDead || IsCelestial()) { return; }
	HeldTime = Sec; HeldBy = By; bHeldUp = bStand;
	const float Amount = Sec + (bStand ? 100.f : 0.f);
	if (EyeNet::ForwardCommand(this, 8, Amount, By, FVector::ZeroVector)) { return; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Hit(EyeNet::MakeCommand(this, 8, Amount, By, FVector::ZeroVector)); }
	if (Sec > 0.f)
	{
		if (bStand)
		{
			DownTime = 0.f;
			if (Weapon != INDEX_NONE && !Parts[Weapon].bDetached) { Detach(Weapon, GetActorRightVector(), 40.f); }   // il fucile gli cade
		}
		else { DownTime = FMath::Max(DownTime, Sec); }
	}
	else { DownTime = FMath::Max(DownTime, 1.5f); }   // lasciato a meta': casca
}

bool AEyeTerraEnemy::TickHeld(float Dt)
{
	if (HeldTime <= 0.f || bDead) { return false; }
	HeldTime = FMath::Max(0.f, HeldTime - Dt);
	if (HeldTime <= 0.f && bHeldUp) { DownTime = 1.5f; return false; }
	WishDir = FVector::ZeroVector; WishSpeed = 0.f;
	Vel.X = Vel.Y = 0.f;
	BurstLeft = 0; FireTimer = FMath::Max(FireTimer, 0.6f); AttackTimer = FMath::Min(AttackTimer, 0.3f);
	if (bHeldUp)
	{
		DownTime = 0.f;
		if (const AActor* By = HeldBy.Get())
		{
			// girato verso chi lo tiene, anche se lo hanno preso alle spalle
			const FVector To = By->GetActorLocation() - GetActorLocation();
			Yaw += FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw) * EyeMotion::Blend(18.f, Dt);
			LastSeen = By->GetActorLocation() + FVector(0, 0, 90.f);
		}
	}
	return true;
}

void AEyeTerraEnemy::Jolt(const FVector& Dir, float K)
{
	JoltPV += -float(FVector::DotProduct(Dir, GetActorForwardVector())) * 520.f * K;
	JoltRV += float(FVector::DotProduct(Dir, GetActorRightVector())) * 520.f * K;
}

void AEyeTerraEnemy::PoseHeld(float Dt)
{
	HeldBlend = EyeMotion::Follow(HeldBlend, HeldTime > 0.f && bHeldUp && !bDead ? 1.f : 0.f, 14.f, Dt);
	EyeMotion::Spring(JoltP, JoltPV, 0.f, 12.f, Dt);
	EyeMotion::Spring(JoltR, JoltRV, 0.f, 12.f, Dt);
	if (bDead || Torso == INDEX_NONE || (HeldBlend < 0.01f && FMath::Abs(JoltP) + FMath::Abs(JoltR) < 0.3f)) { return; }
	const float T = GetWorld()->GetTimeSeconds();
	const FRotator Shake(14.f * HeldBlend + JoltP + FMath::Sin(T * 23.f) * 1.8f * HeldBlend, 0.f, JoltR + FMath::Sin(T * 17.f) * 2.f * HeldBlend);
	USceneComponent* P = Parts[Torso].Pivot;
	EyePose::Turn(P, FQuat::Slerp(P->GetRelativeRotation().Quaternion(), Shake.Quaternion(), HeldBlend) * FQuat::Slerp(Shake.Quaternion(), FQuat::Identity, HeldBlend));
	if (Head != INDEX_NONE && !Parts[Head].bDetached) { EyePose::Turn(Parts[Head].Pivot, FRotator(JoltP * 0.9f + 6.f * HeldBlend, JoltR * 0.8f, JoltR * 0.7f)); }
	if (!IsHuman() || HeldBlend < 0.01f) { return; }
	// le ginocchia cedono e le braccia annaspano
	EyePose::Place(P, P->GetRelativeLocation() + FVector(0.f, 0.f, -9.f * HeldBlend));
	for (int32 i = 0; i < Legs.Num(); ++i)
	{
		if (Parts[Legs[i]].bDetached) { continue; }
		EyePose::Turn(Parts[Legs[i]].Pivot, FMath::Lerp(Parts[Legs[i]].Pivot->GetRelativeRotation(), FRotator(i == 0 ? 38.f : 14.f, 0.f, i == 0 ? -6.f : 6.f), HeldBlend));
		for (const FEyeBodyPart& C : Parts) { if (C.Parent == Legs[i] && !C.bDetached) { EyePose::Turn(C.Pivot, FRotator(-(i == 0 ? 58.f : 40.f) * HeldBlend, 0.f, 0.f)); } }
	}
	for (int32 i = 0; i < Arms.Num(); ++i)
	{
		if (Parts[Arms[i]].bDetached) { continue; }
		const float S = i == 0 ? -1.f : 1.f;
		EyePose::Turn(Parts[Arms[i]].Pivot, FRotator(28.f + FMath::Sin(T * 13.f + i * 2.f) * 16.f - JoltP * 0.8f, 0.f, S * (26.f + FMath::Sin(T * 11.f + i) * 9.f)));
		for (const FEyeBodyPart& C : Parts) { if (C.Parent == Arms[i] && C.bArm && !C.bDetached) { EyePose::Turn(C.Pivot, FRotator(48.f + FMath::Sin(T * 15.f + i) * 18.f, 0.f, 0.f)); } }
	}
}

void AEyeTerraEnemy::SideModels(int32 Side, TArray<USceneComponent*>& Out) const
{
	const int32 F = GetSoldierFaction();
	if (F == 1)
	{
		// le mani di luce: 0 e 1 a destra, 2 e 3 a sinistra
		for (int32 k = 0; k < 2; ++k) { const int32 I = (Side == 0 ? 2 : 0) + k; if (ModelHaloArms.IsValidIndex(I) && ModelHaloArms[I].IsValid()) { Out.Add(ModelHaloArms[I].Get()); } }
	}
	else if (F == 2)
	{
		for (int32 k = 0; k < 2; ++k)
		{
			const int32 I = (Side == 0 ? 0 : 3) + k;
			if (ModelLegs.IsValidIndex(I) && ModelLegs[I].IsValid() && ModelLegs[I]->IsVisible() && ModelLegs[I]->GetAttachParent()) { Out.Add(ModelLegs[I].Get()); }
		}
	}
}

void AEyeTerraEnemy::CopyPart(int32 Code, TArray<FPiece>& Out) const
{
	auto Add = [&Out](const USceneComponent* C, const FTransform& At)
	{
		const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C);
		if (!M || !M->GetStaticMesh() || !M->IsVisible()) { return; }
		FPiece P;
		P.Mesh = M->GetStaticMesh(); P.At = At; P.Data = M->GetCustomPrimitiveData().Data;
		for (int32 m = 0; m < M->GetNumMaterials(); ++m) { P.Mats.Add(M->GetMaterial(m)); }
		Out.Add(P);
	};
	const int32 Side = Code == RipArmR ? 1 : 0;
	if (Code != RipHead)
	{
		TArray<USceneComponent*> S;
		SideModels(Side, S);
		if (S.Num() > 0)
		{
			// un pezzo solo, steso all'ingiu' dall'attacco come un braccio
			const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(S[0]);
			const bool bGold = GetSoldierFaction() == 1;
			const FBox B = M ? M->GetStaticMesh()->GetBoundingBox() : FBox(ForceInit);
			const FQuat Q = bGold ? FQuat(FVector::ForwardVector, -HALF_PI) : FRotator(-90.f, 0.f, 0.f).Quaternion();
			Add(M, FTransform(Q, FVector(0.f, 0.f, bGold ? B.Min.Y : B.Min.X)));
			return;
		}
	}
	const int32 Root = Code == RipHead ? Head : (Arms.IsValidIndex(Side) ? Arms[Side] : INDEX_NONE);
	if (Root == INDEX_NONE || Parts[Root].bDetached) { return; }
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (Parts[i].bDetached || !Parts[i].Pivot || (i != Root && (Parts[i].Parent != Root || i == Weapon))) { continue; }
		// il gomito resta un poco piegato, comunque lo tenesse
		const FTransform Base = i == Root ? FTransform::Identity : FTransform(FRotator(16.f, 0.f, 0.f), Parts[i].Pivot->GetRelativeLocation());
		for (const USceneComponent* C : Parts[i].Pivot->GetAttachChildren())
		{
			if (C && C->ComponentHasTag(TEXT("EyeModel"))) { Add(C, C->GetRelativeTransform() * Base); }
		}
	}
}

void AEyeTerraEnemy::Rip(int32 Code, const FVector& Dir, AActor* By)
{
	if (EyeNet::ForwardCommand(this, 9, (float)Code, By, Dir)) { return; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Hit(EyeNet::MakeCommand(this, 9, (float)Code, By, Dir)); }
	if (IsCelestial() || Parts.Num() == 0) { return; }
	const int32 Had = FlyModels.Num();
	const AEyeSurvivor* Hand = Cast<AEyeSurvivor>(By);
	const bool bKept = Hand && !Hand->IsRemoteCopy() && Hand->HoldsTrophy() && (Code <= RipHead);
	// quello che resta in mano a chi l'ha strappato non vola anche via
	auto Vanish = [this, Had]() { for (int32 i = FlyModels.Num() - 1; i >= Had; --i) { if (USceneComponent* C = FlyModels[i].C.Get(); C && !FlyModels[i].bGun) { C->SetVisibility(false, true); C->DestroyComponent(); FlyModels.RemoveAt(i); } } };
	auto OffWithHead = [this, &Dir](float Force) { if (Head != INDEX_NONE && !Parts[Head].bDetached) { Parts[Head].bDetachable = true; Detach(Head, Dir.GetSafeNormal(), Force); } };
	const FVector Push = By ? (GetActorLocation() - By->GetActorLocation()).GetSafeNormal2D() : -GetActorForwardVector();
	switch (Code)
	{
	case RipArmL:
	case RipArmR:
	{
		TArray<USceneComponent*> S;
		SideModels(Code, S);
		for (USceneComponent* C : S) { FlingOne(C, C->GetComponentLocation(), (Dir + FMath::VRand() * 0.3f).GetSafeNormal(), 90.f); }
		if (HasArm(Code)) { Detach(Arms[Code], Dir, 90.f); }
		if (bKept) { Vanish(); }
		Health = FMath::Max(1.f, Health * 0.5f);
		return;
	}
	case RipSkull:
		if (Head != INDEX_NONE && !Parts[Head].bDetached) { EyeCarve::HitActor(this, Parts[Head].Pivot->GetComponentLocation() + FVector(0, 0, 16.f), 7.f); }
		return;
	case RipChest: EyeCarve::HitActor(this, GetCenter() - Push * 12.f, 8.f); return;
	case RipHead:
		OffWithHead(120.f);
		if (bKept) { Vanish(); }
		break;
	case RipBurst: OffWithHead(60.f); Vanish(); break;   // non resta niente
	case RipHeart: EyeCarve::HitActor(this, GetCenter() - Push * 9.f, 13.f); break;
	case RipAll:
		if (!bDead) { Die(Push, By, 2); }
		Gib(Push, 900.f);
		return;
	default: return;
	}
	HeldTime = 0.f;
	if (!bDead)
	{
		Die(Push, By, 3);
		Vel += Push * (Code == RipHeart ? 120.f : 230.f) + FVector(0, 0, 60.f);
	}
}
