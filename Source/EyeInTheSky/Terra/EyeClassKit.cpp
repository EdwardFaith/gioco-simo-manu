// EYE IN THE SKY - (Claude di Simo) le armi delle nove classi: vedi EyeClassKit.h
#include "Terra/EyeClassKit.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "EngineUtils.h"

using namespace EyeFactionShot;

struct FEyeClassKit::FFly
{
	uint8 Act = 0;
	FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector, A = FVector::ZeroVector, B = FVector::ZeroVector;
	float Age = 0.f, Life = 1.f, Damage = 0.f, Next = 0.f, Left = 0.f, Spin = 0.f;
	int32 Count = 0;
	bool bMine = false, bBack = false, bDone = false, bStuck = false, bBlood = false;
	TWeakObjectPtr<AActor> On;
	TArray<AActor*> Cut;                 // solo per riconoscerli: non si usano dopo che sono spariti
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Model;
};

struct FEyeClassKit::FKit
{
	TArray<FFly> Flies;
	FVector WireA = FVector::ZeroVector;
	bool bWire = false;
	TArray<FVector> Eggs, FarEggs;   // dove deve nascere una larva (mie, di un altro)
};

namespace
{
	const FLinearColor KitGold(1.f, 0.8f, 0.3f), KitBug(0.4f, 1.f, 0.1f), KitHot(1.f, 0.42f, 0.1f), KitSilk(0.92f, 0.95f, 0.88f);
	FVector MidOf(const AActor* A) { const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A); return E ? E->GetCenter() : A->GetActorLocation() + FVector(0.f, 0.f, 90.f); }
	/** La scia dell'ago: un filo di acido teso che sgocciola. */
	void NeedleTrail(AEyeTerraFX* FX, const FVector& A, const FVector& B, float C)
	{
		if (!FX) { return; }
		FX->Beam(A, B, KitBug, 2.f + 5.f * C, 0.22f + 0.25f * C);
		FX->Beam(A, B, FLinearColor(0.85f, 1.f, 0.6f), 1.f + 1.6f * C, 0.12f + 0.12f * C);
		const float L = FVector::Dist(A, B);
		const FVector D = (B - A).GetSafeNormal();
		for (int32 i = 0; i < 26; ++i)
		{
			FEyeParticle P;
			P.Pos = A + D * FMath::Min(L, 90.f + i * 110.f) + FMath::VRand() * 5.f; P.Vel = D * 120.f + FMath::VRand() * 45.f; P.Size = FVector(FMath::FRandRange(2.f, 3.f + 3.f * C)); P.Life = FMath::FRandRange(0.5f, 1.f);
			P.Gravity = 500.f; P.Color = KitBug; P.Emissive = 3.f; P.Flags = EyeFX::Shrink;
			FX->Spawn(P, true);
		}
		FX->Blood(B, -D, 14, 300.f, 0.7f, true);
	}
	bool Gone(const AActor* A) { const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A); const AEyeSurvivor* O = Cast<AEyeSurvivor>(A); return !A || (E && E->IsDead()) || (O && O->IsDead()); }
	void Bite(AEyeSurvivor* S, AActor* A, float Damage, uint8 Blow, float Force, const FVector& Dir)
	{
		FVector Skin;
		if (!A || AEyeWar::ShieldHit(S, S->GetEye(), MidOf(A), Skin)) { return; }   // (Claude di Simo) lo scudo acceso vale anche per le classi
		EyeImpact::FScope Hold(Blow, Force, Dir);
		FPointDamageEvent Ev;
		Ev.Damage = Damage; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = MidOf(A);
		A->TakeDamage(Damage, Ev, S->GetController(), S);
	}
	/** Strappa un braccio o una gamba: prima salta il guscio, poi l'arto. */
	void Tear(AEyeSurvivor* S, AActor* A, const FVector& Dir)
	{
		AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A);
		if (!E || E->IsDead()) { return; }
		UPrimitiveComponent* C = E->LimbMesh();
		if (!C) { return; }
		EyeImpact::FScope Hold(EyeImpact::Blade, 0.6f, Dir);
		for (int32 k = 0; k < 2 && !E->IsDead(); ++k)
		{
			FPointDamageEvent Ev;
			Ev.Damage = 26.f; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = C->GetComponentLocation(); Ev.HitInfo.Component = C;
			E->TakeDamage(Ev.Damage, Ev, S->GetController(), S);
		}
	}
	/** Il nemico che stai guardando, con un po' di aiuto (gradi). */
	AActor* Aimed(AEyeSurvivor* S, const FVector& Eye, const FVector& Dir, float Range, float Deg)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
		AActor* Best = nullptr;
		float BA = FMath::Cos(FMath::DegreesToRadians(Deg));
		auto Look = [&](AActor* A)
		{
			const FVector To = MidOf(A) - Eye;
			const float L = To.Size(), K = FVector::DotProduct(To / FMath::Max(L, 1.f), Dir);
			if (L > Range || K < BA) { return; }
			FIntVector V; FVector H, N; float D = L;
			if (W && L > 80.f && W->Raycast(Eye, To / L, L - 60.f, V, H, N, D)) { return; }
			BA = K; Best = A;
		};
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S)) { Look(*It); } }
		TArray<AEyeSurvivor*> Men;
		EyeNet::Survivors(S, Men);
		for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && !O->IsCloaked() && O->GetFaction() != S->GetFaction()) { Look(O); } }
		return Best;
	}
	void Hoop(AEyeTerraFX* FX, const FVector& At, const FVector& Dir, float R, const FVector& Vel, float Grow, const FLinearColor& C, float Life, int32 N, float Thick)
	{
		if (!FX) { return; }
		FVector X, Y;
		Dir.FindBestAxisVectors(X, Y);
		for (int32 i = 0; i < N; ++i)
		{
			const float An = 2.f * PI * i / N;
			const FVector Out = X * FMath::Cos(An) + Y * FMath::Sin(An);
			FEyeParticle P;
			P.Pos = At + Out * R; P.Vel = Vel + Out * Grow; P.Rot = FRotationMatrix::MakeFromXZ(FVector::CrossProduct(Dir, Out), Out).ToQuat();
			P.Size = FVector(2.f * PI * R / N + 8.f, Thick, Thick); P.Life = Life; P.Gravity = 0.f; P.Color = C; P.Emissive = 5.f; P.Flags = EyeFX::Shrink;
			FX->Spawn(P, true);
		}
	}
	void Say(AEyeSurvivor* S, const TCHAR* N, const FVector& P, float Vol = 1.f, float Pitch = 1.f, float Far = 6000.f) { if (UEyeSfx* X = UEyeSfx::Get(S)) { X->Play(N, P, Vol, Pitch * FMath::FRandRange(0.95f, 1.05f), Far); } }
}

FEyeClassKit::FKit& FEyeClassKit::Kit(const AEyeSurvivor* S)
{
	static TMap<TWeakObjectPtr<const AEyeSurvivor>, TSharedPtr<FKit>> All;
	if (All.Num() > 80) { for (auto It = All.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } } }
	TSharedPtr<FKit>& P = All.FindOrAdd(S);
	if (!P) { P = MakeShared<FKit>(); }
	return *P;
}

bool FEyeClassKit::Mine(uint8 Act) { return Act == Claw || Act == Lob || Act == Pour || (Act >= LanceThrow && Act < Rivet && Act != EyeFactionShot::Blades && Act != Spit); }
int32 FEyeClassKit::Flying(const AEyeSurvivor* S) { return Kit(S).Flies.Num(); }

FEyeClassKit::FFly& FEyeClassKit::Add(AEyeSurvivor* S, uint8 Act, const FVector& Pos, const FVector& Vel, float Life, float Damage, bool bMine, const TCHAR* Mesh, float Scale)
{
	TArray<FFly>& L = Kit(S).Flies;
	if (L.Num() > 90)
	{
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : L[0].Model) { if (C.IsValid()) { C->DestroyComponent(); } }
		L.RemoveAt(0);
	}
	FFly& T = L.AddDefaulted_GetRef();
	T.Act = Act; T.Pos = Pos; T.Vel = Vel; T.Life = Life; T.Damage = Damage; T.bMine = bMine;
	for (int32 k = 0, n = Act == Chains ? 26 : 1; k < n && Mesh; ++k)
	{
		UStaticMesh* M = EyeAssets::CloseBody(Mesh);
		if (!M) { break; }
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(S);
		C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(Act != Feather);
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetWorldScale3D(FVector(Scale)); C->SetWorldLocationAndRotation(Pos, Vel.Rotation()); C->RegisterComponent(); C->SetVisibility(true);
		T.Model.Add(C);
	}
	return T;
}

/** LA VOCE: un'onda di quarantacinque metri che passa i muri. */
void FEyeClassKit::Wave(AEyeSurvivor* S, const FVector& From, const FVector& Dir, float Damage, bool bMine, bool bThird)
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { if (bThird) { Hoop(FX, From + Dir * 90.f, Dir, 40.f, Dir * 5200.f, 420.f, FLinearColor(1.f, 0.95f, 0.8f), 0.6f, 26, 9.f); } for (int32 k = 0; k < 5; ++k) { Hoop(FX, From + Dir * (70.f + 70.f * k), Dir, 16.f + 9.f * k, Dir * 6200.f, 130.f, KitGold, 0.62f, 14, 4.5f - 0.5f * k); } }
	if (!bMine) { return; }
	const FVector To = From + Dir * 4500.f;
	TArray<AActor*> Got;
	for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FMath::PointDistToSegment(It->GetCenter(), From, To) < 115.f) { Got.Add(*It); } }
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() != S->GetFaction() && FMath::PointDistToSegment(MidOf(O), From, To) < 110.f) { Got.Add(O); } }
	for (TActorIterator<AEyeVehicle> It(S->GetWorld()); It; ++It) { if (!It->IsWrecked() && !S->FriendRide(*It) && FMath::PointDistToSegment(It->GetActorLocation() + FVector(0.f, 0.f, 120.f), From, To) < 280.f) { Got.Add(*It); } }
	for (AActor* A : Got) { Bite(S, A, Damage, EyeImpact::Holy, bThird ? 1.6f : 0.8f, Dir); S->MarkHit(Gone(A)); if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A); bThird && E && !E->IsDead()) { E->Grabbed(1.2f, S, false); } }   // la terza nota di fila butta a terra
	EyeImpact::FScope Hold(EyeImpact::Holy, 0.7f, Dir);
	AEyeHorde::SpareSide = S->GetFaction();
	for (float D = 200.f; D < 4500.f; D += 330.f) { AEyeHorde::Blast(S, From + Dir * D, 175.f, Damage, S); }
	AEyeHorde::SpareSide = -1;
}

void FEyeClassKit::Larva(AEyeSurvivor* S, const FVector& At, const FVector& Vel, float Damage, bool bMine)
{
	int32 N = 0;
	for (const FFly& T : Kit(S).Flies) { N += T.Act == LarvaRun ? 1 : 0; }
	if (N < 14) { Add(S, LarvaRun, At, Vel, 9.f, Damage, bMine, TEXT("AB_Larva"), 0.95f).Spin = FMath::FRandRange(0.f, 6.f); }
}

void FEyeClassKit::Hatch(AEyeSurvivor* S, const FVector& At, bool bMine) { TArray<FVector>& L = bMine ? Kit(S).Eggs : Kit(S).FarEggs; if (L.Num() < 6) { L.Add(At); } }

// ----------------------------------------------------------------------
// Il colpo parte
// ----------------------------------------------------------------------
void FEyeClassKit::Shoot(AEyeSurvivor* S, const FAttack& A, const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& Ends, bool& bHit, bool& bKill)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	const TArray<AActor*> None;
	// dove guardi: le cose che volano partono dalla mano ma vanno sul mirino
	FIntVector V; FVector H, N; float D = 12000.f;
	if (!W || !W->Raycast(Eye, Dir, 12000.f, V, H, N, D)) { D = 12000.f; }
	FHitResult Ph;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeKitAim), false, S);
	if (S->GetWorld()->LineTraceSingleByChannel(Ph, Eye, Eye + Dir * D, ECC_Visibility, Q)) { D = Ph.Distance; }
	const FVector Aim = Eye + Dir * FMath::Max(D, 250.f), Way = (Aim - Muzzle).GetSafeNormal();
	switch (A.Act)
	{
	case Claw:
		Add(S, Claw, Muzzle, Way * 5200.f, 3.f, G.Damage, true, TEXT("AB_Artiglio"), 0.9f); Ends.Add(Way * 5200.f); break;
	case Lob:
	{
		const FVector Vl = Dir * A.Throw + FVector(0.f, 0.f, 210.f) + S->Vel * 0.3f;
		Add(S, Lob, Muzzle, Vl, 7.f, G.Damage, true, TEXT("AB_Bomba"), 0.55f).Left = A.Explode; Ends.Add(Vl);
		break;
	}
	case Pour:
	{
		// gocce pesanti, ad arco: arrivano dove guardi, fino a quattordici metri
		const float Go = 2300.f, Tm = FMath::Min(D, 1400.f) / Go;
		const FVector Vl = (Eye + Dir * FMath::Min(D, 1400.f) - Muzzle).GetSafeNormal() * Go + FVector(0.f, 0.f, 0.5f * AcidGravity * Tm);
		Add(S, Pour, Muzzle, Vl, 1.6f, G.Damage, true, nullptr, 1.f).Count = S->AimAlpha > 0.5f ? 1 : 0; Ends.Add(Vl);
		break;
	}
	case LanceThrow:
		Add(S, LanceThrow, Muzzle, Way * 8500.f, 4.f, G.Damage, true, TEXT("FG_Lancia"), 1.f).Left = A.Pierce; Ends.Add(Way * 8500.f); break;
	case HaloBlade:
		Add(S, HaloBlade, Muzzle, Way * 3600.f, 5.f, G.Damage, true, TEXT("FA_Anello"), 1.9f); Ends.Add(Way * 3600.f); break;
	case Feather:
		Add(S, Feather, Muzzle, Way * A.Throw, 2.4f, G.Damage, true, TEXT("AB_Penna"), 1.f); Ends.Add(Way * A.Throw); break;   // (restano piantate: ricaricando tornano in mano)
	case Dart:
		Add(S, Dart, Muzzle, Way * A.Throw, 1.8f, G.Damage, true, TEXT("AL_ScheggiaA"), 0.9f); Ends.Add(Way * A.Throw); break;
	case TickBug:
		Add(S, TickBug, Muzzle, Way * A.Throw + FVector(0.f, 0.f, 90.f), 7.f, G.Damage, true, TEXT("AB_Zecca"), 0.8f); Ends.Add(Way * A.Throw + FVector(0.f, 0.f, 90.f)); break;
	case Bell:
		Add(S, Bell, Muzzle, Way * A.Throw + FVector(0.f, 0.f, 160.f), 7.f, G.Damage, true, TEXT("AB_Campana"), 0.85f).Count = 6; Ends.Add(Way * A.Throw + FVector(0.f, 0.f, 160.f)); break;
	case Organ:
	{
		// cinque note a ventaglio, poi ognuna si cerca il suo nemico
		const float An = 2.f * PI * Pellet / FMath::Max(1, G.Pellets);
		FVector X, Y;
		Way.FindBestAxisVectors(X, Y);
		const FVector Vl = (Way + (X * FMath::Cos(An) + Y * FMath::Sin(An)) * 0.42f).GetSafeNormal() * A.Throw;
		Add(S, Organ, Muzzle, Vl, 3.6f, G.Damage, true, TEXT("AB_Nota"), 1.1f).Count = Pellet; Ends.Add(Vl);
		break;
	}
	case LarvaRun:
	{
		const FVector Vl = Way.RotateAngleAxis((Pellet - 0.5f * (G.Pellets - 1)) * 11.f, FVector::UpVector) * 900.f + FVector(0.f, 0.f, 240.f);
		Larva(S, Muzzle, Vl, G.Damage, true); Ends.Add(Vl);
		break;
	}
	case StarFall:
	{
		// il punto che guardi, fin dove arriva l'occhio (150 metri); se guardi il cielo, a terra la' sotto
		FVector At = Eye + Dir * 15000.f; float L = 15000.f;
		if (W && W->Raycast(Eye, Dir, 15000.f, V, H, N, L)) { At = H; }
		else if (W && W->Raycast(At, FVector(0.f, 0.f, -1.f), 9000.f, V, H, N, L)) { At = H; }
		FFly& T = Add(S, StarFall, At + FVector(2300.f, 1100.f, 8600.f), FVector::ZeroVector, 1.15f, G.Damage, true, TEXT("AB_Stella"), 1.7f);
		T.A = T.Pos; T.B = At; T.Left = A.Explode;
		Ends.Add(At);
		break;
	}
	case Voice:
	{
		// a tempo cresce: 90, 110, 150 e la terza butta a terra
		float Bt = 0.f, Fl = 0.f; int32 Combo = 0; bool bCh = false;
		FEyeClassWork::Beat(S, Bt, Fl, Combo, bCh);
		const int32 Note = Combo <= 0 ? 0 : (Combo - 1) % 3;
		const FVector From = Eye + Dir * 30.f; Wave(S, From, Dir, G.Damage * (Note == 2 ? 1.67f : (Note == 1 ? 1.22f : 1.f)), true, Note == 2); Ends.Add(Muzzle + Dir * 4500.f); break; }
	case Scale:
	{
		// LA BILANCIA: piu' vita hai tu, piu' ti fa male
		FEyeGun G2 = G;
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Ph.GetActor())) { G2.Damage *= FMath::Clamp(E->GetHealth() / FMath::Max(12.f, S->GetHealth()), 1.f, 1.7f); }
		else if (const AEyeSurvivor* O = Cast<AEyeSurvivor>(Ph.GetActor())) { G2.Damage *= FMath::Clamp(O->GetHealth() / FMath::Max(12.f, S->GetHealth()), 1.f, 1.7f); }
		AActor* Who = nullptr; FVector End;
		const int32 What = S->StrikeRay(Eye, Dir, 6000.f, G2, true, None, End, N, bKill, Who);
		bHit |= What >= 2;
		if (FX)
		{
			// due fili che si attorcigliano: i due piatti
			const FVector R = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
			for (int32 s = -1; s <= 1; s += 2) { EyeShotFx::Trail(FX, EyeShotFx::Laser, Muzzle + R * (6.f * s), End, G2.Damage > G.Damage * 1.5f ? FLinearColor(1.f, 0.5f, 0.2f) : KitGold, s > 0 ? 0 : 1, 2, 0.1f); }
			if (What) { EyeShotFx::Impact(FX, EyeShotFx::Laser, End, -Dir, KitGold, 0, 1); }
		}
		Ends.Add(End);
		break;
	}
	case Chains:
	{
		AActor* First = Aimed(S, Eye, Dir, 3500.f, 5.f);
		TArray<AActor*> Prey; Prey.Add(First);
		if (First)
		{
			// altre due catene, ai due nemici piu' vicini a lui
			TArray<AActor*> More;
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (*It != First && !It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), MidOf(First)) < 1100.f) { More.Add(*It); } }
			More.Sort([First](const AActor& P, const AActor& R) { return FVector::DistSquared(P.GetActorLocation(), First->GetActorLocation()) < FVector::DistSquared(R.GetActorLocation(), First->GetActorLocation()); });
			for (int32 k = 0; k < FMath::Min(2, More.Num()); ++k) { Prey.Add(More[k]); }
		}
		for (AActor* Who : Prey)
		{
		const FVector At = Who ? MidOf(Who) : Aim;
		FFly& T = Add(S, Chains, Muzzle, FVector::ZeroVector, Who ? 2.1f : 0.5f, G.Damage, true, TEXT("AB_Maglia"), 1.f);
		T.On = Who; T.B = Muzzle + (At - Muzzle).GetClampedToMaxSize(3500.f);
		if (Who)
		{
			bHit = true;
			Bite(S, Who, G.Damage, EyeImpact::Holy, 0.2f, Way);
			if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who); E && !E->IsDead()) { E->Grabbed(2.f, S, true); E->SetSlowed(2.f); }
			Say(S, TEXT("metal_break"), At, 0.8f, 1.5f);
		}
		Ends.Add(T.B);
		}
		break;
	}
	case Needle:
	{
		// L'AGO ACIDO: tenuto premuto si carica (AEyeSurvivor::UpdateWeapon). Passa tutti quelli in fila e buca i muri; piu' e' carico, piu' va a fondo
		const float C = FMath::Clamp(S->NeedleT, 0.f, 1.f);
		FEyeGun G2 = G;
		G2.Damage *= FMath::Lerp(0.3f, 1.f, C); G2.BlockDamage = 0;
		FVector From = Eye, End = Eye + Dir * 20000.f;
		float Far = 20000.f, Left = FMath::Lerp(100.f, A.Pierce, C);
		int32 Bodies = 0;
		TArray<AActor*> Skip;
		for (int32 k = 0; k < 14 && Far > 50.f; ++k)
		{
			AActor* Who = nullptr;
			const int32 What = S->StrikeRay(From, Dir, Far, G2, false, Skip, End, N, bKill, Who);
			if (What == 0) { break; }
			bHit |= What >= 2;
			if (FX) { FX->Blood(End, -Dir, 8 + int32(10 * C), 300.f, 0.6f, true); }
			if (What == 3) { break; }
			float Pass = 70.f;
			if (What == 2) { if (++Bodies >= 6) { break; } if (Who) { Skip.Add(Who); } }
			else
			{
				const float Thick = EyeFactionShot::Bore(W, End, Dir, Left, A.Hole);
				if (Thick < 0.f) { break; }
				if (FX) { FX->Blood(End + Dir * Thick, Dir, 8, 260.f, 0.6f, true); }
				Left -= Thick; Pass = Thick;
				if (Left < 40.f) { End += Dir * Thick; break; }
			}
			Far -= float(FVector::Dist(From, End)) + Pass;
			From = End + Dir * Pass;
			End = From + Dir * FMath::Max(0.f, Far);
		}
		NeedleTrail(FX, Muzzle, End, C);
		Say(S, TEXT("hit_acido"), End, 0.9f, 1.2f, 5000.f);
		Ends.Add(End); Ends.Add(FVector(C, 0.f, 0.f));
		break;
	}
	case Wire:
	{
		// IL FILO: il primo colpo pianta un capo, il secondo l'altro
		FKit& K = Kit(S);
		FVector At = Eye + Dir * 2500.f; float L = 2500.f;
		if (!W || !W->Raycast(Eye, Dir, 2500.f, V, H, N, L)) { S->ShowMessage(TEXT("PUNTA UN MURO O IL TERRENO"), 1.f); S->Guns[S->Current].Ammo = FMath::Min(S->Guns[S->Current].Mag, S->Guns[S->Current].Ammo + 1); break; }
		At = H + N * 6.f;
		// piantato per terra il capo sta all'altezza della cintura: un paletto di chitina
		if (N.Z > 0.6f) { At.Z += 85.f; }
		if (!K.bWire || FVector::Dist(K.WireA, At) > 1500.f)
		{
			if (K.bWire) { S->ShowMessage(TEXT("TROPPO LONTANO: 15 METRI AL MASSIMO"), 1.2f); }
			else { S->ShowMessage(TEXT("ORA L'ALTRO CAPO DEL FILO"), 1.2f); }
			K.bWire = true; K.WireA = At;
			S->Guns[S->Current].Ammo = FMath::Min(S->Guns[S->Current].Mag, S->Guns[S->Current].Ammo + 1);
			if (FX) { FX->Sparks(At, FVector::UpVector, 8, KitBug, 200.f); }
			break;
		}
		K.bWire = false;
		int32 Have = 0;
		for (FFly& T : K.Flies) { if (T.Act == Wire && ++Have >= 3) { T.bDone = true; } }
		FFly& T = Add(S, Wire, K.WireA, FVector::ZeroVector, 30.f, G.Damage, true, nullptr, 1.f);
		T.A = K.WireA; T.B = At; T.Count = 7;
		Ends.Add(T.A); Ends.Add(T.B);
		break;
	}
	default: break;
	}
}

void FEyeClassKit::Heard(AEyeSurvivor* S, const FAttack& A, const FVector& Muzzle, const TArray<FVector>& Ends)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	int32 k = 0;
	auto Near = [&](const FVector& P) { AActor* Who = nullptr; float BD = 260.f; for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), P); if (!It->IsDead() && D < BD) { BD = D; Who = *It; } } return Who; };
	for (const FVector& E : Ends)
	{
		switch (A.Act)
		{
		case Claw: Add(S, Claw, Muzzle, E, 3.f, 0.f, false, TEXT("AB_Artiglio"), 0.9f); break;
		case Lob: Add(S, Lob, Muzzle, E, 7.f, 0.f, false, TEXT("AB_Bomba"), 0.55f).Left = A.Explode; break;
		case Pour: Add(S, Pour, Muzzle, E, 1.6f, 0.f, false, nullptr, 1.f); break;
		case LanceThrow: Add(S, LanceThrow, Muzzle, E, 4.f, 0.f, false, TEXT("FG_Lancia"), 1.f).Left = A.Pierce; break;
		case HaloBlade: Add(S, HaloBlade, Muzzle, E, 5.f, 0.f, false, TEXT("FA_Anello"), 1.9f); break;
		case Feather: Add(S, Feather, Muzzle, E, 2.4f, 0.f, false, TEXT("AB_Penna"), 1.f); break;
		case Dart: Add(S, Dart, Muzzle, E, 1.8f, 0.f, false, TEXT("AL_ScheggiaA"), 0.9f); break;
		case TickBug: Add(S, TickBug, Muzzle, E, 7.f, 0.f, false, TEXT("AB_Zecca"), 0.8f); break;
		case Bell: Add(S, Bell, Muzzle, E, 7.f, 0.f, false, TEXT("AB_Campana"), 0.85f).Count = 6; break;
		case Organ: Add(S, Organ, Muzzle, E, 3.6f, 0.f, false, TEXT("AB_Nota"), 1.1f).Count = k; break;
		case LarvaRun: Larva(S, Muzzle, E, 0.f, false); break;
		case StarFall: { FFly& T = Add(S, StarFall, E + FVector(2300.f, 1100.f, 8600.f), FVector::ZeroVector, 1.15f, 0.f, false, TEXT("AB_Stella"), 1.7f); T.A = T.Pos; T.B = E; T.Left = A.Explode; break; }
		case Voice: Wave(S, Muzzle, (E - Muzzle).GetSafeNormal(), 0.f, false, false); break;
		case Scale: if (FX) { EyeShotFx::Trail(FX, EyeShotFx::Laser, Muzzle, E, KitGold, 0, 1, 0.1f); EyeShotFx::Impact(FX, EyeShotFx::Laser, E, (Muzzle - E).GetSafeNormal(), KitGold, 0, 1); } break;
		case Chains: { AActor* Who = Near(E); FFly& T = Add(S, Chains, Muzzle, FVector::ZeroVector, Who ? 2.1f : 0.5f, 0.f, false, TEXT("AB_Maglia"), 1.f); T.On = Who; T.B = E; break; }
		case Needle: if (k == 0) { NeedleTrail(FX, Muzzle, E, Ends.Num() > 1 ? float(Ends[1].X) : 1.f); Say(S, TEXT("hit_acido"), E, 0.9f, 1.2f, 5000.f); } break;
		case Wire: if (k == 1) { FFly& T = Add(S, Wire, Ends[0], FVector::ZeroVector, 30.f, 0.f, false, nullptr, 1.f); T.A = Ends[0]; T.B = E; T.Count = 7; } break;
		default: break;
		}
		++k;
	}
}

// ----------------------------------------------------------------------
// In volo
// ----------------------------------------------------------------------
void FEyeClassKit::Fly(AEyeSurvivor* S, FFly& T, float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	UWorld* World = S->GetWorld();
	const FVector Chest = S->GetActorLocation() + FVector(0.f, 0.f, 105.f);
	const FVector Hand = Chest + FRotator(0.f, S->bRemote ? S->GetActorRotation().Yaw : S->Yaw, 0.f).RotateVector(FVector(45.f, 24.f, 14.f));
	auto Place = [&](const FVector& P, const FQuat& R) { if (T.Model.Num() && T.Model[0].IsValid()) { T.Model[0]->SetWorldLocationAndRotation(P, R); } };
	auto Got = [&](AActor* A) { S->MarkHit(Gone(A)); };
	/** Un passo in linea retta: 0 niente, 1 un blocco, 2 qualcuno, 3 qualcosa di grosso. Il danno lo fa solo chi ha sparato. */
	auto Step = [&](float Len, float Damage, uint8 Blow, bool bBlocks, FVector& End, FVector& N, AActor*& Who) -> int32
	{
		const FVector Dir = T.Vel.GetSafeNormal();
		End = T.Pos + Dir * Len; N = -Dir; Who = nullptr;
		if (T.bMine)
		{
			FEyeGun G;
			G.Damage = Damage; G.BlockDamage = 2;
			EyeImpact::FScope Hold(Blow, EyeImpact::ForceFor(Damage, 1), Dir);
			bool bKill = false;
			const int32 What = S->StrikeRay(T.Pos, Dir, Len, G, bBlocks, T.Cut, End, N, bKill, Who);
			if (What >= 2) { S->MarkHit(bKill); }
			return What;
		}
		FIntVector V; FVector H; float D = Len;
		FHitResult Ph;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeKitFly), false, S);
		Q.AddIgnoredActors(T.Cut);
		const bool bV = W && W->Raycast(T.Pos, Dir, Len, V, H, N, D);
		if (World->LineTraceSingleByChannel(Ph, T.Pos, T.Pos + Dir * (bV ? D : Len), ECC_Visibility, Q) && Ph.GetActor()) { End = Ph.ImpactPoint; Who = Ph.GetActor(); return 2; }
		if (bV) { End = H; return 1; }
		return 0;
	};
	T.Age += Dt; T.Next -= Dt; T.Spin += Dt;
	T.Cut.RemoveAllSwap([](const AActor* A) { return !IsValid(A); });
	FVector End, N; AActor* Who = nullptr;
	const float Len = T.Vel.Size() * Dt;
	const FQuat Face = T.Vel.IsNearlyZero() ? FQuat::Identity : T.Vel.ToOrientationQuat();

	const bool bRecall = S->bRemote ? (S->Pose.Flags & EyePoseFlags::Reload) != 0 : S->ReloadTimer > 0.f;
	switch (T.Act)
	{
	case Lob:
	{
		// LA GRANATA: grossa, fischia, lascia il fumo
		T.Vel.Z -= AcidGravity * Dt;
		if (FX)
		{
			const FVector Tail = T.Pos - T.Vel.GetSafeNormal() * 26.f;
			FX->Smoke(Tail, 1, 13.f, FLinearColor(0.34f, 0.31f, 0.29f), 0.8f, 20.f);
			FX->Sparks(Tail, -T.Vel.GetSafeNormal(), 1, KitHot, 260.f);
		}
		if (T.Count == 0 && T.Age > 0.12f) { T.Count = 1; Say(S, TEXT("swing"), T.Pos, 0.9f, 2.1f, 9000.f); }
		int32 What = 0;
		if (FVector Skin; AEyeWar::ShieldHit(S, T.Pos, T.Pos + T.Vel * Dt, Skin)) { What = 1; End = Skin; }
		else { What = Step(Len, T.Damage, EyeImpact::Shell, false, End, N, Who); }
		T.Pos = End;
		Place(T.Pos, Face * FQuat(FVector::ForwardVector, T.Age * 6.f));
		if (!What) { return; }
		if (T.bMine && W) { EyeImpact::FScope Hold(EyeImpact::Shell, 1.4f, FVector::UpVector); W->Detonate(End - T.Vel.GetSafeNormal() * 30.f, T.Left, T.Damage, S); }
		Hoop(FX, End, FVector::UpVector, 50.f, FVector::ZeroVector, 1500.f, KitHot, 0.3f, 26, 7.f);
		AEyeSurvivor::Shake(S, End, 0.45f, 1800.f);
		T.bDone = true;
		return;
	}
	case Pour:
	{
		if (!T.bStuck)
		{
			T.Vel.Z -= AcidGravity * Dt;
			const int32 What = Step(Len, T.Damage, EyeImpact::Fire, false, End, N, Who);
			if (FX)
			{
				FEyeParticle P;
				P.Pos = (T.Pos + End) * 0.5f; P.Rot = Face; P.Size = FVector(FMath::Max(16.f, Len * 0.8f), 7.f, 7.f) * FMath::Clamp(T.Age * 7.f, 0.25f, 1.f); P.Life = FMath::Max(Dt, 0.01f) * 1.6f; P.Gravity = 0.f; P.Color = FLinearColor(1.f, 0.42f, 0.06f); P.Emissive = 7.f;
				FX->Spawn(P, true);
				if (FMath::FRand() < Dt * 14.f) { FX->Sparks(End, -T.Vel.GetSafeNormal(), 1, KitHot, 200.f); }
			}
			T.Pos = End;
			if (!What) { return; }
			if (FX) { FX->Sparks(End, N, 7, KitHot, 420.f); }
			if (What >= 2) { if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who); E && T.bMine && !E->IsDead()) { S->MarkEnemy(E, AEyeSurvivor::PM_Burning, 3.f); } T.bDone = true; return; }
			if (T.bMine && T.Count > 0) { if ((++S->PourCount % 2) == 0) { S->PourWall(End + N * 50.f); } T.bDone = true; return; }   // mirando, il metallo si rapprende
			// la pozza che scotta: una sola per posto
			int32 Pools = 0;
			for (FFly& O : Kit(S).Flies) { if (&O != &T && O.Act == Pour && O.bStuck) { ++Pools; if (FVector::DistSquared(O.Pos, End) < 8100.f) { O.Life = O.Age + 3.f; O.Left = FMath::Min(110.f, O.Left + 6.f); T.bDone = true; return; } } }
			if (Pools >= 10) { T.bDone = true; return; }
			T.bStuck = true; T.Life = T.Age + 3.f; T.Left = 60.f; T.A = N; T.Next = 0.f; T.Spin = 0.f;
			return;
		}
		if (T.Next <= 0.f)
		{
			T.Next = 0.1f; ++T.Count;
			const float K = FMath::Clamp(T.Life - T.Age, 0.f, 1.f);
			if (FX)
			{
				FVector X, Y; T.A.FindBestAxisVectors(X, Y);
				for (int32 i = 0; i < 5; ++i)
				{
					const float An = FMath::FRand() * 2.f * PI, R = T.Left * 0.8f * FMath::Sqrt(FMath::FRand());
					FEyeParticle P;
					P.Pos = T.Pos + (X * FMath::Cos(An) + Y * FMath::Sin(An)) * R + T.A * 2.f; P.Rot = FRotationMatrix::MakeFromZ(T.A).ToQuat(); P.Size = FVector(30.f, 30.f, 4.f) * FMath::FRandRange(0.6f, 1.2f); P.Life = 0.34f; P.Gravity = 0.f;
					P.Color = FMath::Lerp(FLinearColor(0.35f, 0.05f, 0.01f), FLinearColor(1.f, 0.4f, 0.06f), K); P.Emissive = 1.f + 5.f * K; P.Flags = EyeFX::Shrink;
					FX->Spawn(P, true);
				}
				if (T.Count % 5 == 0) { FX->Smoke(T.Pos + T.A * 10.f, 1, 18.f, FLinearColor(0.3f, 0.27f, 0.25f), 0.8f, 70.f); }
			}
			if (T.bMine && T.Count % 4 == 0) { FEyeClassWork::Harm(S, T.Pos + T.A * 30.f, T.Left + 20.f, T.Damage * 0.4f, EyeImpact::Fire, 0.05f); }
		}
		return;
	}
	case Rivet:
	{
		// il rivetto piantato si raffredda piano
		if (AActor* A = T.On.Get()) { if (Gone(A)) { T.bDone = true; return; } T.Pos = MidOf(A) + T.A; }
		if (FX && T.Next <= 0.f)
		{
			T.Next = 0.07f;
			FEyeParticle P;
			P.Pos = T.Pos; P.Rot = T.B.ToOrientationQuat(); P.Size = FVector(9.f, 4.5f, 4.5f); P.Life = 0.1f; P.Gravity = 0.f;
			P.Color = FMath::Lerp(FLinearColor(1.f, 0.42f, 0.08f), FLinearColor(0.25f, 0.05f, 0.03f), T.Age / T.Life); P.Emissive = 8.f * (1.f - T.Age / T.Life);
			FX->Spawn(P, true);
		}
		return;
	}
	case Claw:
	{
		if (T.bStuck)
		{
			// ha preso un muro: la catena tira te
			const FVector To = T.Pos - Chest;
			if (T.bMine) { S->Vel = To.GetSafeNormal() * 2100.f + FVector(0.f, 0.f, 90.f); }
			if (To.Size() < 230.f || T.Age > T.Left || (T.bMine && S->In.bJumpPressed)) { T.bStuck = false; T.bBack = true; T.On = nullptr; if (T.bMine) { S->Vel = S->Vel * 0.35f + FVector(0.f, 0.f, 260.f); } }
			if (FX) { FX->Beam(Hand, T.Pos, FLinearColor(0.32f, 0.3f, 0.3f), 1.8f, FMath::Max(Dt, 0.01f) * 1.5f); }
			return;
		}
		if (T.bBack)
		{
			const FVector To = Hand - T.Pos;
			const float Go = 6200.f * Dt;
			if (To.Size() < Go + 40.f) { T.bDone = true; Say(S, TEXT("weapon_switch"), Hand, 0.8f, 0.7f, 2500.f); return; }
			T.Pos += To.GetSafeNormal() * Go;
			// chi e' rimasto nella presa viene trascinato
			if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(T.On.Get()); E && !E->IsDead() && T.bMine && T.Next <= 0.f && FVector::Dist(E->GetCenter(), Chest) > 260.f) { T.Next = 0.18f; Bite(S, E, 4.f, EyeImpact::Ion, 0.9f, (Chest - E->GetCenter()).GetSafeNormal() + FVector(0.f, 0.f, 0.25f)); }
			Place(T.Pos, (-To).ToOrientationQuat());
		}
		else
		{
			const int32 What = Step(Len, T.Damage, EyeImpact::Claw, true, End, N, Who);
			T.Pos = End;
			if (What || T.Age * 5200.f > 3500.f)
			{
				T.bBack = true; T.On = Who; T.Next = 0.f;
				if (What == 2 && T.bMine) { Tear(S, Who, -T.Vel.GetSafeNormal()); }
				if (What && FX) { FX->Sparks(End, N, 14, KitHot, 600.f); if (What == 1) { FX->Debris(End, FLinearColor(0.3f, 0.28f, 0.25f), 8, N * 160.f, 260.f, 6.f); } }
				if (What) { Say(S, TEXT("metal_break"), End, 0.9f, 1.2f); }
				if (What == 1 && FVector::Dist(End, Chest) > 350.f) { T.bBack = false; T.bStuck = true; T.Left = T.Age + FMath::Min(1.4f, float(FVector::Dist(End, Chest)) / 2000.f + 0.15f); }
			}
			Place(T.Pos, Face * FQuat(FVector::ForwardVector, T.Age * 9.f));
			if (FX) { FX->Sparks(T.Pos - T.Vel.GetSafeNormal() * 30.f, -T.Vel.GetSafeNormal(), 1, KitHot, 400.f); }
		}
		if (FX) { FX->Beam(Hand, T.Pos, FLinearColor(0.32f, 0.3f, 0.3f), 1.6f, FMath::Max(Dt, 0.01f) * 1.5f); }
		return;
	}
	case LanceThrow:
	case HaloBlade:
	{
		const bool bRing = T.Act == HaloBlade;
		const FVector Began = T.Pos;   // da dove parte questo passo: chi e' accanto alla strada viene preso
		if (T.bStuck)
		{
			// LA LANCIA PIANTATA: brilla li' dov'e'; cliccando, ricaricando o quando sei pronto torna, e torna tagliando
			if (FX && T.Next <= 0.f) { T.Next = 0.12f; FX->LightShards(T.Pos, 1, KitGold, 90.f); }
			const bool bCall = T.bMine ? T.Age > T.Left + 0.25f && (S->In.bFirePressed || S->In.bReload || S->Guns[0].Ammo > 0 || S->Current != 0) : T.Age > T.Left + 1.5f;
			if (!bCall) { return; }
			T.bStuck = false; T.bBack = true; T.Cut.Reset(); T.Life = T.Age + 4.f;
			Say(S, TEXT("metal_break"), T.Pos, 0.7f, 1.6f);
		}
		if (T.bBack)
		{
			const FVector To = Hand - T.Pos;
			const float Go = (bRing ? 4200.f : 9500.f) * Dt;
			if (To.Size() < Go + 60.f)
			{
				// e' tornata in mano: si puo' rilanciare subito
				T.bDone = true;
				if (T.bMine && S->ReloadTimer > 0.f && S->Guns[S->Current].bRite && S->Guns[S->Current].Mag == 1) { S->Guns[S->Current].Ammo = 1; S->ReloadTimer = 0.f; }
				Say(S, TEXT("arm_aureola"), Hand, 0.5f, 1.6f, 2500.f);
				return;
			}
			T.Vel = To.GetSafeNormal() * T.Vel.Size();
			T.Pos += To.GetSafeNormal() * Go;
		}
		else if (bRing)
		{
			FIntVector V; FVector H; float D = Len + 50.f;
			const FVector Dir = T.Vel.GetSafeNormal();
			if (W && W->Raycast(T.Pos, Dir, Len + 50.f, V, H, N, D))
			{
				// L'AUREOLA rimbalza tre volte, verso il nemico piu' vicino; poi torna
				T.Cut.Reset();
				if (++T.Count > 3) { T.bBack = true; }
				else
				{
					T.Pos = H + N * 30.f;
					AActor* Next = FEyeClassWork::Foe(S, T.Pos, 2200.f, true);
					T.Vel = (Next ? (MidOf(Next) - T.Pos).GetSafeNormal() : (Dir - 2.f * FVector::DotProduct(Dir, N) * N).GetSafeNormal()) * T.Vel.Size();
					T.Left += 0.45f;
				}
				if (T.bMine) { W->Carve(H, 95.f, false, 5); }
				if (FX) { FX->Sparks(H, N, 24, KitGold, 700.f); }
				Say(S, TEXT("metal_break"), H, 0.8f, 1.5f);
			}
			else { T.Pos += Dir * Len; if (T.Age > 1.5f + T.Left) { T.bBack = true; T.Cut.Reset(); } }
		}
		else
		{
			// la lancia passa i corpi, e i muri finche' ne ha la forza
			float Far = Len;
			for (int32 k = 0; k < 6 && Far > 5.f && !T.bBack; ++k)
			{
				const int32 What = Step(Far, T.Damage, EyeImpact::Holy, false, End, N, Who);
				const FVector Dir = T.Vel.GetSafeNormal();
				if (What == 0) { T.Pos = End; break; }
				Far -= float(FVector::Dist(T.Pos, End));
				T.Pos = End;
				if (What == 2 && Who) { T.Cut.Add(Who); if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who); E && T.bMine && !E->IsDead()) { E->Grabbed(1.2f, S, true); } if (FX) { FX->LightShards(End, 14, KitGold, 600.f); } T.Pos += Dir * 30.f; Far -= 30.f; }
				else if (What == 1)
				{
					const float Thick = T.bMine ? Bore(W, End, Dir, T.Left, 75.f) : 120.f;
					if (FX) { FX->Sparks(End, -Dir, 16, KitGold, 700.f); }
					Say(S, TEXT("block_break"), End, 0.7f, 1.2f);
					if (Thick < 0.f || T.Left - Thick < 20.f) { T.bStuck = true; T.Life = T.Age + 12.f; T.Left = T.Age; Place(T.Pos, Face); break; }
					T.Left -= Thick; T.Pos += Dir * Thick; Far -= Thick;
				}
				else { T.bBack = true; T.Cut.Reset(); }
			}
			if (T.bStuck) { return; }
			if (T.Age > 0.75f) { T.bBack = true; T.Cut.Reset(); }
		}
		static const bool bSay = FParse::Param(FCommandLine::Get(), TEXT("EyeClassiTest"));
		if (bSay && !bRing && T.bMine)
		{
			float Close = 1e9f; bool bFoe = false;
			for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { const float Q = FMath::PointDistToSegment(It->GetCenter(), Began, T.Pos); if (!It->IsDead() && Q < Close) { Close = Q; bFoe = It->IsHostileTo(S); } }
			UE_LOG(LogTemp, Display, TEXT("EyeLancia: eta' %.2f, fatti %.0f da me, torna %d, vicino %.0f ostile %d, tagliati %d"), T.Age, FVector::Dist(T.Pos, Chest), T.bBack ? 1 : 0, Close, bFoe ? 1 : 0, T.Cut.Num());
		}
		// l'aureola taglia tutti quelli vicini; la lancia prende chi sfiora, all'andata a danno pieno e al ritorno meno
		if (T.bMine)
		{
			for (int32 k = 0; k < 4; ++k)
			{
				AActor* A = nullptr;
				const float R = bRing ? 150.f : 110.f;
				for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && !T.Cut.Contains(*It) && FMath::PointDistToSegment(It->GetCenter(), Began, T.Pos) < R) { A = *It; break; } }
				if (!A) { AActor* O = FEyeClassWork::Foe(S, T.Pos, R, false); if (O && !T.Cut.Contains(O)) { A = O; } }
				if (!A) { break; }
				T.Cut.Add(A);
				Bite(S, A, T.Damage * (bRing || !T.bBack ? 1.f : 0.7f), EyeImpact::Blade, 0.8f, T.Vel.GetSafeNormal());
				if (bRing && FMath::FRand() < 0.4f) { Tear(S, A, T.Vel.GetSafeNormal()); }
				Got(A);
			}
			if (T.Next <= 0.f) { T.Next = 0.06f; EyeImpact::FScope Hold(EyeImpact::Blade, 1.f, T.Vel.GetSafeNormal()); AEyeHorde::SpareSide = S->GetFaction(); AEyeHorde::Blast(S, T.Pos, bRing ? 115.f : 80.f, T.Damage, S); AEyeHorde::SpareSide = -1; }
		}
		if (bRing) { Place(T.Pos, FRotator(9.f, T.Age * 1500.f, 7.f).Quaternion()); if (FX) { FX->Sparks(T.Pos, -T.Vel.GetSafeNormal(), 1, KitGold, 300.f); FX->Beam(Began, T.Pos, KitGold, 7.f, 0.26f); FX->Beam(Began, T.Pos, FLinearColor(1.f, 0.96f, 0.85f), 2.5f, 0.18f); } }
		else
		{
			Place(T.Pos, (T.bBack ? (-T.Vel).ToOrientationQuat() : Face) * FQuat(FVector::ForwardVector, T.Age * 14.f));
			if (FX) { FX->Beam(T.Pos - T.Vel.GetSafeNormal() * 260.f, T.Pos, KitGold, 2.6f, 0.12f); }
		}
		return;
	}
	case Feather:
	case Dart:
	{
		if (T.bBack)
		{
			// LE PIUME richiamate: tornano in mano e tagliano chi trovano per strada
			const FVector To = Hand - T.Pos, From = T.Pos;
			const float Go = 7500.f * Dt;
			if (To.Size() < Go + 60.f) { T.bDone = true; return; }
			T.Pos += To.GetSafeNormal() * Go;
			Place(T.Pos, To.ToOrientationQuat());
			if (FX) { FX->Beam(From, T.Pos, KitGold, 1.6f, 0.1f); }
			if (T.bMine)
			{
				for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It)
				{
					if (It->IsDead() || !It->IsHostileTo(S) || T.Cut.Contains(*It) || FMath::PointDistToSegment(It->GetCenter(), From, T.Pos) > 75.f) { continue; }
					T.Cut.Add(*It); Bite(S, *It, T.Damage * 0.7f, EyeImpact::Blade, 0.3f, To.GetSafeNormal()); Got(*It);
					break;
				}
			}
			return;
		}
		if (T.bStuck)
		{
			if (T.On.IsValid()) { T.Pos = MidOf(T.On.Get()) + T.A; Place(T.Pos, T.B.ToOrientationQuat()); }
			if (T.Act == Feather && bRecall) { T.bBack = true; T.On = nullptr; T.Life = T.Age + 3.f; T.Cut.Reset(); }
			return;
		}
		const int32 What = Step(Len, T.Damage, T.Act == Feather ? EyeImpact::Blade : EyeImpact::Thorn, true, End, N, Who);
		if (FX)
		{
			FEyeParticle P;
			P.Pos = (T.Pos + End) * 0.5f; P.Rot = Face; P.Size = FVector(FMath::Max(30.f, Len), 1.6f, 1.6f); P.Life = 0.12f; P.Gravity = 0.f; P.Color = T.Act == Feather ? KitGold : KitBug; P.Emissive = 4.f; P.Flags = EyeFX::Shrink;
			FX->Spawn(P, true);
		}
		T.Pos = End;
		Place(T.Pos - T.Vel.GetSafeNormal() * 24.f, Face);
		if (!What) { return; }
		if (T.Act == Dart)
		{
			if (FX) { FX->Blood(End, N, 10, 260.f, 0.6f, true); }
			Say(S, TEXT("hit_acido"), End, 0.7f, 1.3f, 4000.f);
			if (What == 2 && Who && !Gone(Who))
			{
				// IL VELENO: quattro secondi, e chi lo ha addosso rallenta
				if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who); E && T.bMine) { E->SetSlowed(1.6f); }
				FFly P; P.Act = Dart; P.bStuck = true; P.bMine = T.bMine; P.Life = 4.f; P.On = Who; P.Damage = 12.5f; P.Next = 0.5f; P.Pos = End;
				T.bDone = true;
				Kit(S).Flies.Add(MoveTemp(P));   // (T non si usa piu' dopo questa riga)
				return;
			}
		}
		else if (What == 1) { if (FX) { FX->LightShards(End, 5, KitGold, 260.f); } Say(S, TEXT("glass_hit"), End, 0.4f, 1.5f, 3000.f); }
		if (T.Act == Feather && (What == 1 || (What == 2 && Who && !Gone(Who))))
		{
			// restano piantate, nei muri e nei nemici, finche' non le richiami
			T.bStuck = true; T.Life = T.Age + 9.f; T.B = T.Vel.GetSafeNormal();
			if (What == 2) { T.On = Who; T.A = (End - MidOf(Who)).GetClampedToMaxSize(42.f); }
		}
		else if (What == 1) { T.bStuck = true; T.Life = T.Age + 1.6f; }
		else { T.bDone = true; }
		return;
	}
	case TickBug:
	{
		if (AActor* A = T.On.Get())
		{
			if (Gone(A)) { T.Age = T.Life; }
			else
			{
				T.Pos = MidOf(A) + T.A;
				Place(T.Pos, FRotationMatrix::MakeFromXZ(-T.A.GetSafeNormal(), FVector::UpVector).ToQuat() * FQuat(FVector::ForwardVector, 0.25f * FMath::Sin(T.Age * 30.f)));
				if (T.Model.Num() && T.Model[0].IsValid()) { T.Model[0]->SetWorldScale3D(FVector(0.8f + 0.25f * FMath::Clamp(3.f - (T.Life - T.Age), 0.f, 3.f))); }   // si gonfia
				// sei sullo stesso nemico: si gonfiano e scoppiano insieme
				int32 Six = 0;
				for (const FFly& O : Kit(S).Flies) { Six += O.Act == TickBug && O.On.Get() == A && !O.bDone ? 1 : 0; }
				if (Six >= 6)
				{
					for (FFly& O : Kit(S).Flies) { if (O.Act == TickBug && O.On.Get() == A) { O.bDone = true; } }
					if (FX) { FX->Blood(MidOf(A), FVector::UpVector, 46, 760.f, 1.f, true); FX->Flash(MidOf(A), KitBug, 14.f, 800.f, 0.16f); Hoop(FX, MidOf(A), FVector::UpVector, 30.f, FVector::ZeroVector, 1100.f, KitBug, 0.3f, 24, 7.f); }
					Say(S, TEXT("arm_mozze_nido"), MidOf(A), 1.f, 0.7f);
					if (T.bMine) { FEyeClassWork::Harm(S, MidOf(A), 230.f, 200.f, EyeImpact::Acid, 1.2f); }
					return;
				}
				if (T.Next <= 0.f)
				{
					T.Next = 0.5f;
					if (T.bMine) { Bite(S, A, 13.f, EyeImpact::Swarm, 0.05f, FVector::DownVector); S->Heal(3.f); }
					if (FX) { FX->Beam(T.Pos, Chest, KitBug * 0.6f, 1.2f, 0.25f); FX->Blood(T.Pos, T.A.GetSafeNormal(), 3, 160.f); }
				}
			}
		}
		else if (!T.bStuck)
		{
			T.Vel.Z -= AcidGravity * Dt;
			const int32 What = Step(Len, T.Damage, EyeImpact::Swarm, false, End, N, Who);
			T.Pos = End;
			Place(T.Pos, Face);
			if (What == 1) { T.bStuck = true; T.Pos += N * 6.f; Place(T.Pos, FRotationMatrix::MakeFromZ(N).ToQuat()); T.Life = T.Age + 5.f; }
			else if (What == 2 && Who && !Gone(Who)) { T.On = Who; T.A = (End - MidOf(Who)).GetClampedToMaxSize(38.f); T.Life = T.Age + 3.f; T.Next = 0.3f; Say(S, TEXT("impact_flesh"), End, 0.7f, 1.4f, 3000.f); }
			else if (What >= 2) { T.Age = T.Life; }
		}
		else if (AActor* Prey = T.Next <= 0.f ? FEyeClassWork::Foe(S, T.Pos, 420.f, true) : nullptr)
		{
			// chi le passa vicino se la ritrova addosso
			T.bStuck = false; T.Life = T.Age + 4.f; T.Vel = (MidOf(Prey) - T.Pos).GetSafeNormal() * 1500.f + FVector(0.f, 0.f, 220.f); T.Next = 0.6f;
		}
		if (T.Age >= T.Life)
		{
			if (T.bMine) { FEyeClassWork::Harm(S, T.Pos, 190.f, 60.f, EyeImpact::Acid, 0.6f); }
			if (FX) { FX->Blood(T.Pos, FVector::UpVector, 18, 420.f, 0.9f, true); FX->Flash(T.Pos, KitBug, 7.f, 400.f, 0.12f); }
			Say(S, TEXT("arm_mozze_nido"), T.Pos, 0.8f, 1.4f, 4000.f);
			T.bDone = true;
		}
		return;
	}
	case Bell:
	{
		T.Vel.Z -= 1500.f * Dt;
		// passo a passo contro i blocchi, e attenti ai corpi
		FIntVector V; FVector H; float D = Len + 22.f;
		const FVector Dir = T.Vel.GetSafeNormal();
		bool bToll = false;
		if (W && W->Raycast(T.Pos, Dir, Len + 22.f, V, H, N, D))
		{
			T.Pos = H + N * 24.f;
			T.Vel = (T.Vel - 2.f * FVector::DotProduct(T.Vel, N) * N) * 0.74f;
			if (N.Z > 0.6f) { T.Vel.Z = FMath::Max(T.Vel.Z, 520.f); }   // non si ferma mai per terra
			bToll = true;
		}
		else { T.Pos += Dir * Len; }
		if (!bToll && T.Next <= 0.f)
		{
			if (AActor* A = FEyeClassWork::Foe(S, T.Pos, 120.f, false)) { bToll = true; const FVector Off = (T.Pos - MidOf(A)).GetSafeNormal(); T.Vel = Off * T.Vel.Size() * 0.7f + FVector(0.f, 0.f, 380.f); }
		}
		if (bToll && T.Next <= 0.f)
		{
			T.Next = 0.13f;
			if (T.bMine) { FEyeClassWork::Harm(S, T.Pos, 330.f, T.Damage, EyeImpact::Holy, 1.1f);
				// il rintocco stordisce per un secondo
				for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), T.Pos) < 375.f) { It->Grabbed(1.f, S, false); } } }
			Hoop(FX, T.Pos, FVector::UpVector, 30.f, FVector::ZeroVector, 900.f, KitGold, 0.38f, 22, 5.f);
			Hoop(FX, T.Pos, FVector::UpVector, 20.f, FVector(0.f, 0.f, 160.f), 560.f, KitGold, 0.32f, 14, 3.f);
			if (FX) { FX->Flash(T.Pos, KitGold, 9.f, 700.f, 0.14f); }
			Say(S, TEXT("glass_hit"), T.Pos, 1.f, 0.42f + 0.06f * (6 - T.Count), 9000.f);
			Say(S, TEXT("arm_tromba"), T.Pos, 0.5f, 1.4f, 7000.f);
			if (--T.Count <= 0) { if (FX) { FX->LightShards(T.Pos, 26, KitGold, 520.f); } T.bDone = true; }
		}
		Place(T.Pos, FRotator(24.f * FMath::Sin(T.Age * 15.f), T.Age * 160.f, 24.f * FMath::Cos(T.Age * 13.f)).Quaternion());
		return;
	}
	case Organ:
	{
		AActor* A = T.On.Get();
		if ((!A || Gone(A)) && T.Next <= 0.f)
		{
			// ognuna preferisce un nemico diverso, davanti
			T.Next = 0.12f; A = nullptr;
			TArray<AActor*> Taken;
			for (const FFly& O : Kit(S).Flies) { if (O.Act == Organ && &O != &T && O.On.IsValid()) { Taken.Add(O.On.Get()); } }
			float BD = 4500.f;
			const FVector Dir = T.Vel.GetSafeNormal();
			auto Look = [&](AActor* X) { const FVector To = MidOf(X) - T.Pos; const float L = To.Size() + (Taken.Contains(X) ? 1500.f : 0.f); if (L < BD && FVector::DotProduct(To.GetSafeNormal(), Dir) > 0.1f) { BD = L; A = X; } };
			for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S)) { Look(*It); } }
			TArray<AEyeSurvivor*> Men;
			EyeNet::Survivors(S, Men);
			for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && !O->IsCloaked() && O->GetFaction() != S->GetFaction()) { Look(O); } }
			T.On = A;
		}
		const float Speed = 2600.f;
		if (A) { T.Vel = FMath::VInterpNormalRotationTo(T.Vel.GetSafeNormal(), (MidOf(A) - T.Pos).GetSafeNormal(), Dt, 90.f + 420.f * FMath::Clamp(T.Age * 1.6f, 0.f, 1.f)) * Speed; }
		const int32 What = Step(Speed * Dt, T.Damage, EyeImpact::Holy, true, End, N, Who);
		T.Pos = End;
		Place(T.Pos, Face * FQuat(FVector::ForwardVector, 0.5f * FMath::Sin(T.Age * 12.f + T.Count)));
		if (FX && FMath::FRand() < Dt * 60.f) { FX->Sparks(T.Pos, -T.Vel.GetSafeNormal(), 1, KitGold, 160.f); }
		if (What || T.Age >= T.Life)
		{
			static const float Tone[5] = { 1.f, 1.12f, 1.26f, 1.5f, 1.68f };
			if (FX) { FX->LightShards(T.Pos, 12, KitGold, 420.f); FX->Flash(T.Pos, KitGold, 6.f, 420.f, 0.1f); FX->Beam(T.Pos - FVector(0.f, 0.f, 110.f), T.Pos + FVector(0.f, 0.f, 210.f), KitGold, 26.f, 0.24f); FX->Beam(T.Pos - FVector(0.f, 0.f, 110.f), T.Pos + FVector(0.f, 0.f, 240.f), FLinearColor(1.f, 0.96f, 0.84f), 9.f, 0.3f); }
			Say(S, TEXT("heal"), T.Pos, 0.8f, Tone[T.Count % 5], 5000.f);
			T.bDone = true;
		}
		return;
	}
	case LarvaRun:
	{
		if (!W) { T.bDone = true; return; }
		if (T.bBack)
		{
			// ha morso: resta attaccata, si gonfia e scoppia
			if (AActor* A = T.On.Get(); A && !Gone(A)) { T.Pos = MidOf(A) + T.A; }
			Place(T.Pos, (-T.A).ToOrientationQuat() * FQuat(FVector::ForwardVector, 0.3f * FMath::Sin(T.Age * 40.f)));
			if (T.Model.Num() && T.Model[0].IsValid()) { T.Model[0]->SetWorldScale3D(FVector(0.95f + 0.7f * FMath::Clamp(1.f - (T.Life - T.Age) / 0.5f, 0.f, 1.f))); }
		}
		else if (!T.bStuck)
		{
			// lanciata: cade a terra
			T.Vel.Z -= 1100.f * Dt;
			const int32 What = Step(Len, T.Damage * 0.5f, EyeImpact::Swarm, false, End, N, Who);
			T.Pos = End;
			if (What >= 2) { T.Age = T.Life; }
			else if (What == 1) { if (N.Z > 0.5f) { T.bStuck = true; } else { T.Vel = FVector(N.X * 120.f, N.Y * 120.f, FMath::Min(T.Vel.Z, 0.f)); T.Pos += N * 8.f; } }
			Place(T.Pos, FRotator(0.f, T.Vel.Rotation().Yaw, 0.f).Quaternion());
		}
		else
		{
			if (T.Next <= 0.f) { T.Next = 0.3f; T.On = FEyeClassWork::Foe(S, T.Pos + FVector(0.f, 0.f, 40.f), 3000.f, false); }
			AActor* A = T.On.Get();
			FVector Way = T.Vel.GetSafeNormal2D();
			if (A) { Way = FMath::VInterpNormalRotationTo(Way.IsNearlyZero() ? FVector::ForwardVector : Way, (MidOf(A) - T.Pos).GetSafeNormal2D(), Dt, 420.f); }
			const float Speed = A ? 980.f : 380.f;
			T.Vel = Way * Speed;
			const FVector Np = T.Pos + Way * Speed * Dt;
			// davanti c'e' un muro: ci sale sopra
			FIntVector V; FVector H; float D = 40.f;
			float Up = 0.f;
			if (W->Raycast(T.Pos + FVector(0.f, 0.f, 18.f), Way, 45.f, V, H, N, D)) { T.Pos.Z += 720.f * Dt; Up = 70.f; }
			else { T.Pos = Np; const float Gz = W->GroundNear(T.Pos + FVector(0.f, 0.f, 30.f), 60.f); T.Pos.Z = T.Pos.Z > Gz + 4.f ? FMath::Max(Gz, T.Pos.Z - 900.f * Dt) : Gz; }
			const float Wob = T.Spin * 22.f;
			Place(T.Pos + FVector(0.f, 0.f, 2.5f * FMath::Abs(FMath::Sin(Wob))), FRotator(Up + 5.f * FMath::Sin(Wob), Way.Rotation().Yaw + 7.f * FMath::Sin(Wob * 0.5f), 6.f * FMath::Cos(Wob)).Quaternion());
			if (A && FVector::Dist(MidOf(A), T.Pos) < 150.f)
			{
				T.bBack = true; T.Life = T.Age + 0.5f; T.A = (T.Pos + FVector(0.f, 0.f, 50.f) - MidOf(A)).GetSafeNormal() * 34.f;
				if (T.bMine) { Bite(S, A, 30.f, EyeImpact::Swarm, 0.2f, Way); Got(A); }
				if (FX) { FX->Blood(T.Pos + FVector(0.f, 0.f, 40.f), -Way, 10, 260.f); }
				Say(S, TEXT("impact_flesh"), T.Pos, 0.9f, 1.3f, 3500.f);
			}
		}
		if (T.Age >= T.Life)
		{
			if (T.bMine) { FEyeClassWork::Harm(S, T.Pos + FVector(0.f, 0.f, 35.f), 270.f, T.Damage, EyeImpact::Acid, 1.f); }
			if (FX) { FX->Blood(T.Pos + FVector(0.f, 0.f, 20.f), FVector::UpVector, 30, 620.f, 0.9f, true); FX->Flash(T.Pos + FVector(0.f, 0.f, 30.f), KitBug, 10.f, 650.f, 0.14f); FX->Smoke(T.Pos, 3, 34.f, FLinearColor(0.2f, 0.4f, 0.1f), 0.9f, 60.f); }
			Say(S, TEXT("arm_mozze_nido"), T.Pos, 0.9f, 0.9f);
			T.bDone = true;
		}
		return;
	}
	case StarFall:
	{
		// il segno a terra si stringe, poi la stella arriva
		const float K = FMath::Clamp(T.Age / T.Life, 0.f, 1.f), Kf = FMath::Clamp((K - 0.35f) / 0.65f, 0.f, 1.f);
		T.Pos = FMath::Lerp(T.A, T.B, Kf * Kf);
		Place(T.Pos, FRotator(T.Age * 210.f, T.Age * 330.f, T.Age * 90.f).Quaternion());
		if (T.Next <= 0.f && FX)
		{
			T.Next = 0.09f;
			Hoop(FX, T.B + FVector(0.f, 0.f, 14.f), FVector::UpVector, T.Left * (1.25f - 0.95f * K), FVector::ZeroVector, 0.f, KitGold, 0.16f, 26, 5.f);
			if (Kf > 0.f) { FX->LightShards(T.Pos, 8, KitGold, 240.f); }
		}
		if (FX && Kf > 0.f) { FX->Beam(T.Pos + (T.A - T.B).GetSafeNormal() * 900.f, T.Pos, KitGold, 30.f, 0.1f); }
		if (K >= 1.f)
		{
			if (T.bMine && W) { EyeImpact::FScope Hold(EyeImpact::Blast, 1.4f, FVector::UpVector); W->Detonate(T.B + FVector(0.f, 0.f, 40.f), T.Left, T.Damage, S); }
			Hoop(FX, T.B + FVector(0.f, 0.f, 30.f), FVector::UpVector, 60.f, FVector::ZeroVector, 2100.f, KitGold, 0.5f, 34, 11.f);
			Hoop(FX, T.B + FVector(0.f, 0.f, 45.f), FVector::UpVector, 40.f, FVector::ZeroVector, 1500.f, FLinearColor(1.f, 1.f, 0.96f), 0.62f, 40, 22.f);
			if (FX) { FX->LightShards(T.B + FVector(0.f, 0.f, 60.f), 60, KitGold, 1300.f); FX->Flash(T.B + FVector(0.f, 0.f, 150.f), KitGold, 40.f, 2600.f, 0.35f); }
			AEyeSurvivor::Shake(S, T.B, 0.7f, 2600.f);
			Say(S, TEXT("arm_sole_tascabile"), T.B, 1.f, 0.55f, 16000.f);
			T.bDone = true;
		}
		return;
	}
	case Chains:
	{
		// la catena esce dalla mano, si avvolge e resta tesa
		const FVector To = T.On.IsValid() ? MidOf(T.On.Get()) : T.B, From = Hand;
		if (T.bMine && T.Left >= 1.f && T.On.IsValid()) { const float Pain = T.Left; T.Left = 0.f; T.bBlood = true; Bite(S, T.On.Get(), Pain, EyeImpact::Holy, 0.1f, FVector::UpVector); T.bBlood = false; if (FX) { FX->LightShards(To, 8, KitGold, 260.f); } }
		const float Reach = FMath::Clamp(T.Age / 0.12f, 0.f, 1.f), Dist = FVector::Dist(From, To);
		const FVector Way = (To - From).GetSafeNormal();
		const int32 Num = T.Model.Num(), Links = T.On.IsValid() ? Num - 10 : Num;
		for (int32 i = 0; i < Num; ++i)
		{
			UStaticMeshComponent* C = T.Model[i].Get();
			if (!C) { continue; }
			FVector P, F = Way;
			if (i < Links)
			{
				const float U = (i + 0.5f) / Links;
				P = From + Way * (Dist * U * Reach); P.Z -= FMath::Sin(U * PI) * 24.f * Reach;
			}
			else
			{
				const float An = 2.f * PI * (i - Links) / 10.f + T.Age * 0.8f;
				P = To + FVector(FMath::Cos(An) * 36.f, FMath::Sin(An) * 36.f, -30.f + 6.f * (i - Links)); F = FVector(-FMath::Sin(An), FMath::Cos(An), 0.2f);
			}
			C->SetWorldLocationAndRotation(P, F.ToOrientationQuat() * FQuat(FVector::ForwardVector, i % 2 ? HALF_PI : 0.f));
			C->SetWorldScale3D(FVector(i < Links ? FMath::Clamp(Dist * Reach / (Links * 26.f), 0.5f, 5.f) : 0.8f, i < Links ? 1.1f : 0.8f, i < Links ? 1.1f : 0.8f));
		}
		if (FX && FMath::FRand() < Dt * 25.f) { FX->LightShards(To, 2, KitGold, 160.f); }
		if (T.Age >= T.Life && T.On.IsValid()) { Say(S, TEXT("metal_break"), To, 0.6f, 1.8f, 3000.f); if (FX) { FX->Sparks(To, FVector::UpVector, 20, KitGold, 420.f); } }
		return;
	}
	case Silk:
	{
		AActor* A = T.On.Get();
		if (!A || Gone(A)) { T.bDone = true; return; }
		if (T.Next <= 0.f && FX)
		{
			// il bozzolo: fili tutto intorno, e i tiranti a terra
			T.Next = 0.09f;
			const FVector C = MidOf(A);
			for (int32 i = 0; i < 9; ++i)
			{
				const float A0 = 0.7f * i, A1 = A0 + 2.1f, Z0 = -72.f + 15.f * i;
				FX->Beam(C + FVector(FMath::Cos(A0) * 34.f, FMath::Sin(A0) * 34.f, Z0), C + FVector(FMath::Cos(A1) * 34.f, FMath::Sin(A1) * 34.f, Z0 + 13.f), KitSilk * 0.35f, 1.6f, 0.13f);
				if (i < 5) { FX->Beam(C + FVector(0.f, 0.f, -10.f + 14.f * i), C + FVector(FMath::Cos(i * 1.256f) * 130.f, FMath::Sin(i * 1.256f) * 130.f, -86.f), KitSilk * 0.3f, 1.2f, 0.13f); }
			}
		}
		return;
	}
	case Wire:
	{
		const FVector Ab = T.B - T.A;
		if (FX && T.Next <= 0.f)
		{
			// sottile, con un riflesso che ci corre sopra: chi sta attento lo vede
			FX->Beam(T.A, T.B, KitSilk * 0.22f, 0.9f, 0.14f);
			const float U = FMath::Frac(T.Age * 0.7f);
			FX->Beam(T.A + Ab * U, T.A + Ab * FMath::Min(1.f, U + 0.06f), KitBug, 1.8f, 0.14f);
			for (const FVector& P : { T.A, T.B }) { FX->Beam(P - FVector(0.f, 0.f, 12.f), P + FVector(0.f, 0.f, 8.f), FLinearColor(0.05f, 0.07f, 0.03f), 5.f, 0.14f); }
			T.Next = 0.1f;
			if (T.bMine)
			{
				AActor* A = nullptr;
				for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && !T.Cut.Contains(*It) && FMath::PointDistToSegment(It->GetCenter(), T.A, T.B) < 78.f) { A = *It; break; } }
				if (!A)
				{
					TArray<AEyeSurvivor*> Men;
					EyeNet::Survivors(S, Men);
					for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() != S->GetFaction() && !T.Cut.Contains(O) && FMath::PointDistToSegment(MidOf(O), T.A, T.B) < 70.f) { A = O; break; } }
				}
				if (A)
				{
					T.Cut.Add(A);
					FVector Side = FVector::CrossProduct(Ab.GetSafeNormal(), FVector::UpVector).GetSafeNormal(); if (Side.IsNearlyZero()) { Side = FVector::ForwardVector; }
					Tear(S, A, Side); if (!Gone(A)) { Tear(S, A, -Side); }
					if (!Gone(A)) { Bite(S, A, T.Damage, EyeImpact::Blade, 0.3f, Side); }
					Got(A);
					FX->Blood(MidOf(A), Side, 26, 520.f);
					Say(S, TEXT("gore"), MidOf(A), 1.f, 1.2f);
					if (--T.Count <= 0) { T.bDone = true; }
				}
				EyeImpact::FScope Hold(EyeImpact::Blade, 0.3f, FVector::ForwardVector);
				AEyeHorde::SpareSide = S->GetFaction();
				for (float U2 = 0.1f; U2 < 1.f; U2 += 0.2f) { AEyeHorde::Blast(S, T.A + Ab * U2, 70.f, T.Damage, S); }
				AEyeHorde::SpareSide = -1;
			}
		}
		// un'esplosione che porta via il muro lo stacca
		if (W && T.Age > 1.f && T.Count > 0 && FMath::FRand() < Dt * 3.f)
		{
			auto Held = [&](const FVector& P) { for (int32 x = -1; x <= 1; ++x) for (int32 y = -1; y <= 1; ++y) for (int32 z = -1; z <= 1; ++z) { if (W->IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(x, y, z) * 60.f))) { return true; } } return false; };
			if (W->IsGeneratedAt(T.A) && (!Held(T.A) || !Held(T.B))) { T.bDone = true; }
		}
		return;
	}
	default: T.bDone = true; return;
	}
}

void FEyeClassKit::Tick(AEyeSurvivor* S, float Dt)
{
	FKit& K = Kit(S);
	for (int32 i = K.Flies.Num() - 1; i >= 0; --i)
	{
		if (!K.Flies.IsValidIndex(i)) { continue; }
		// il veleno: niente da vedere volare, solo chi ce l'ha addosso
		if (FFly& P = K.Flies[i]; P.Act == Dart && P.On.IsValid())
		{
			P.Age += Dt; P.Next -= Dt;
			AActor* A = P.On.Get();
			if (Gone(A)) { P.bDone = true; }
			else if (P.Next <= 0.f)
			{
				P.Next = 0.5f;
				if (P.bMine) { Bite(S, A, P.Damage, P.bBlood ? EyeImpact::Blade : EyeImpact::Acid, 0.02f, FVector::DownVector); if (!P.bBlood) if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A); E && !E->IsDead()) { E->SetSlowed(0.55f); } }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) 
				{
					if (P.bBlood) { FX->Blood(MidOf(A), FMath::VRand(), 9, 200.f); }
					else
					{
						// le vene verdi che si allargano
						FX->Smoke(MidOf(A), 1, 16.f, FLinearColor(0.22f, 0.5f, 0.08f), 0.8f, 50.f);
						for (int32 v = 0; v < 5; ++v) { const FVector V0 = MidOf(A) + FMath::VRand() * 20.f, V1 = V0 + FMath::VRand() * 26.f; FX->Beam(V0, V1, KitBug, 1.5f, 0.45f); FX->Beam(V1, V1 + FMath::VRand() * 18.f, KitBug, 1.f, 0.4f); }
					}
				}
			}
		}
		else { Fly(S, K.Flies[i], Dt); }
		FFly& T = K.Flies[i];
		if (T.bDone || T.Age >= T.Life)
		{
			for (const TWeakObjectPtr<UStaticMeshComponent>& C : T.Model) { if (C.IsValid()) { C->DestroyComponent(); } }
			K.Flies.RemoveAt(i);
		}
	}
	if (S->bRemote) { S->GunHeat = FMath::Max(0.f, S->GunHeat - Dt * 0.5f); }
	for (const FVector& P : K.Eggs) { Larva(S, P, FVector(0.f, 0.f, 420.f), 95.f, true); }
	for (const FVector& P : K.FarEggs) { Larva(S, P, FVector(0.f, 0.f, 420.f), 0.f, false); }
	K.Eggs.Reset(); K.FarEggs.Reset();
	// il primo capo del filo, finche' non pianti il secondo
	if (K.bWire && !S->bRemote)
	{
		if (S->KitKind() != 2 || S->GetFaction() != 2 || S->IsDead()) { K.bWire = false; }
		else if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { const FVector Far = S->Camera->GetComponentLocation() + S->Camera->GetForwardVector() * 120.f - FVector(0.f, 0.f, 25.f); FX->Beam(K.WireA, Far, FVector::Dist(K.WireA, Far) < 1500.f ? KitSilk * 0.25f : FLinearColor(0.6f, 0.05f, 0.03f), 0.9f, FMath::Max(Dt, 0.01f) * 1.5f); }
	}
}

// ----------------------------------------------------------------------
// I rivetti, le catene, gli anelli
// ----------------------------------------------------------------------
void FEyeClassKit::Ripple(AEyeTerraFX* FX, const FVector& At, const FVector& Dir, float R, float Grow, const FLinearColor& C, float Life) { Hoop(FX, At, Dir, R, FVector::ZeroVector, Grow, C, Life, 24, 6.f); }

void FEyeClassKit::PinRivet(AEyeSurvivor* S, AActor* Who, const FVector& At, const FVector& Dir, bool bMine)
{
	if (!bMine)
	{
		float BD = 160.f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), At); if (!It->IsDead() && D < BD) { BD = D; Who = *It; } }
	}
	if (FVector::DistSquared(At, S->GetActorLocation()) > FMath::Square(20000.f) || (Who && Gone(Who))) { return; }
	TArray<FFly>& L = Kit(S).Flies;
	int32 Have = 0, All = 0;
	for (const FFly& O : L) { All += O.Act == EyeFactionShot::Rivet ? 1 : 0; Have += O.Act == EyeFactionShot::Rivet && Who && O.On.Get() == Who && !O.bDone ? 1 : 0; }
	if (Have >= 2)
	{
		// il terzo: scoppiano
		for (FFly& O : L) { if (O.Act == EyeFactionShot::Rivet && O.On.Get() == Who) { O.bDone = true; } }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { FX->Fireball(At, 70.f); FX->Sparks(At, -Dir, 26, KitHot, 900.f); FX->Flash(At, KitHot, 12.f, 600.f, 0.1f); }
		Say(S, TEXT("metal_break"), At, 1.f, 0.8f);
		if (bMine) { FEyeClassWork::Harm(S, At, 120.f, 90.f, EyeImpact::Shell, 0.9f); S->MarkHit(Gone(Who)); }
		return;
	}
	if (All > 30) { return; }
	FFly& T = Add(S, EyeFactionShot::Rivet, At, FVector::ZeroVector, Who ? 4.f : 2.2f, 0.f, bMine, nullptr, 1.f);
	T.On = Who; T.B = Dir; if (Who) { T.A = (At - MidOf(Who)).GetClampedToMaxSize(60.f); }
}

void FEyeClassKit::Shared(AEyeSurvivor* S, AActor* Who, float Damage)
{
	TArray<FFly>& L = Kit(S).Flies;
	bool bTied = false;
	for (const FFly& O : L) { if (O.Act == Chains && O.bMine && O.On.Get() == Who) { if (O.bBlood) { return; } bTied = true; } }   // (bBlood: e' gia' il dolore di un altro)
	if (!bTied || Damage < 2.f) { return; }
	for (FFly& O : L) { if (O.Act == Chains && O.bMine && O.On.IsValid() && O.On.Get() != Who && O.Age > 0.05f) { O.Left += Damage * 0.5f; } }
}

// ----------------------------------------------------------------------
// LE FALCI DEGLI FNORD: la prima arma di ogni classe
// ----------------------------------------------------------------------
void FEyeClassKit::BladeOf(const AEyeSurvivor* S, float& Speed, float& Edge, float& Reach, float& Fan)
{
	Speed = 1.f;
	if (S->GetFaction() != 2 || S->KitKind() <= 0) { return; }
	switch (S->KitKind())
	{
	case 1: Speed = 1.2f; Edge = 2.67f; Reach += 60.f; Fan = 1.8f; break;    // falci reali: larghe
	case 2: Speed = 1.95f; Edge = 1.66f; Fan = 0.8f; break;                     // doppie falci: velocissime
	default: Speed = 1.4f; Edge = 1.87f; Reach += 45.f; break;                  // falce uncinata
	}
}

void FEyeClassKit::Blades(AEyeSurvivor* S, int32 Hits, const FVector& Dir)
{
	if (S->GetFaction() != 2 || S->bRemote) { return; }
	const FVector Chest = S->GetActorLocation() + FVector(0.f, 0.f, 95.f);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	const int32 K = S->KitKind();
	if (K == 1)
	{
		// LA REGINA: il giro completo, prende anche chi sta dietro
		FEyeClassWork::Harm(S, Chest, 330.f, 90.f, EyeImpact::Claw, 0.8f);
		Hoop(FX, Chest, FVector::UpVector, 210.f, FVector::ZeroVector, 520.f, KitBug, 0.24f, 30, 4.f);
		Hoop(FX, Chest - FVector(0.f, 0.f, 14.f), FVector::UpVector, 185.f, FVector::ZeroVector, 460.f, KitBug * 0.5f, 0.32f, 26, 2.5f);
	}
	else if (K >= 2 && Hits > 0)
	{
		AActor* A = Aimed(S, S->GetEye(), S->Camera->GetForwardVector(), 380.f, 40.f);
		if (K == 2 && A)
		{
			if (FMath::FRand() < 0.55f) { Tear(S, A, Dir); }
			// il taglio sanguina per tre secondi (uno solo per nemico: si rinnova)
			FFly* Old = Gone(A) ? nullptr : Kit(S).Flies.FindByPredicate([A](const FFly& O) { return O.Act == Dart && O.bBlood && O.On.Get() == A; });
			if (Old) { Old->Life = Old->Age + 3.f; }
			else if (!Gone(A)) { FFly P; P.Act = Dart; P.bStuck = P.bMine = P.bBlood = true; P.Life = 3.f; P.On = A; P.Damage = 7.f; P.Next = 0.5f; P.Pos = MidOf(A); Kit(S).Flies.Add(MoveTemp(P)); }
		}   // LA VEDOVA: gli arti volano via
		if (K == 3)
		{
			// IL PARASSITA: uncina e beve
			S->Heal(FMath::Min(60.f, 0.5f * 105.f * Hits));
			if (A && FX) { for (int32 i = 0; i < 3; ++i) { FX->Beam(MidOf(A) + FMath::VRand() * 20.f, Chest - FVector(0.f, 0.f, 20.f), FLinearColor(0.7f, 0.04f, 0.03f), 1.6f, 0.22f); } }
			if (A && !Gone(A) && FVector::Dist(MidOf(A), Chest) > 150.f) { Bite(S, A, 3.f, EyeImpact::Ion, 0.35f, (Chest - MidOf(A)).GetSafeNormal()); }
		}
	}
}

// ----------------------------------------------------------------------
// LA RAGNATELA (X, J): ce l'hanno tutti gli Fnord
// ----------------------------------------------------------------------
void FEyeClassKit::Web(AEyeSurvivor* S)
{
	if (S->WebWait > 0.f || S->bSwarm) { return; }
	const FVector Eye = S->Camera->GetComponentLocation(), Dir = S->Camera->GetForwardVector();
	const FVector Muzzle = S->RiteMuzzle();
	AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Aimed(S, Eye, Dir, 4200.f, 4.f));
	AEyeSurvivor* O = E ? nullptr : Cast<AEyeSurvivor>(Aimed(S, Eye, Dir, 4200.f, 4.f));
	if (E && E->IsCelestial()) { E = nullptr; }
	if (!E && !O)
	{
		if (S->ThrowWeb()) { S->WebWait = 0.25f; S->RiteKick[1] = 1.f; }
		else if (S->bGrapple) { S->DropWeb(false); }
		else { if (UEyeSfx* X = UEyeSfx::Get(S)) { X->Play2D(TEXT("empty"), 0.5f); } S->ShowMessage(TEXT("NIENTE A CUI AGGANCIARSI ENTRO 80 METRI"), 1.2f); }
		return;
	}
	// un nemico: resta nel bozzolo
	S->WebWait = S->WebMax = 3.f;
	S->RiteKick[0] = S->RiteKick[1] = 1.f;
	AActor* Who = E ? static_cast<AActor*>(E) : static_cast<AActor*>(O);
	const FVector End = MidOf(Who);
	Bite(S, Who, 12.f, EyeImpact::Thorn, 0.1f, (End - Muzzle).GetSafeNormal());
	S->MarkHit(Gone(Who));
	if (E && !E->IsDead()) { E->Grabbed(3.f, S, true); E->SetSlowed(3.f); }
	Add(S, Silk, End, FVector::ZeroVector, E ? 3.f : 1.8f, 0.f, true, nullptr, 1.f).On = Who;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { FX->Beam(Muzzle, End, KitSilk, 2.4f, 0.35f); }
	Say(S, TEXT("swing"), S->GetActorLocation(), 0.9f, 1.5f, 2500.f);
	S->SendShot(EyeFactionShot::NetWeb, Muzzle, { End });
	UE_LOG(LogTemp, Display, TEXT("EyeMossa: ragnatela su %s"), *Who->GetName());
}

void FEyeClassKit::WebHeard(AEyeSurvivor* S, const FVector& Muzzle, const FVector& End)
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { FX->Beam(Muzzle, End, KitSilk, 4.f, 0.35f); }
	Say(S, TEXT("swing"), Muzzle, 0.9f, 1.5f, 2500.f);
	AActor* Who = nullptr; float BD = 260.f;
	for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), End); if (!It->IsDead() && D < BD) { BD = D; Who = *It; } }
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	for (AEyeSurvivor* O : Men)
	{
		if (!O || O == S || O->IsDead() || O->GetFaction() == S->GetFaction()) { continue; }
		const float D = FVector::Dist(MidOf(O), End);
		if (D < BD) { BD = D; Who = O; }
	}
	if (!Who) { return; }
	AEyeSurvivor* O = Cast<AEyeSurvivor>(Who);
	Add(S, Silk, End, FVector::ZeroVector, O ? 1.8f : 3.f, 0.f, false, nullptr, 1.f).On = Who;
	if (O && !O->bRemote) { O->WebbedT = 1.8f; O->ShowMessage(TEXT("SEI NELLA RAGNATELA"), 1.2f); }   // il preso sono io: cammino piano
}
