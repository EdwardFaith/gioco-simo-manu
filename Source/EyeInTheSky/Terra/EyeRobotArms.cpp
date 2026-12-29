// EYE IN THE SKY - (Claude di Simo) LE ARMI NEL BRACCIO DEI ROBOT, chieste da Simo il 27/12/2026: i Seguaci non impugnano piu' niente, l'arma
// e' parte del braccio destro e si cambia ruotando il tamburo. Tre per classe, tutte diverse (la tabella sta in EyeFactionShot::Get):
//   IL FONDITORE:   il MAGLIO spacca i blocchi e recupera rottami, la RIVETTATRICE, la COLATA (ti ripara; mirando fa un muro d'acciaio)
//   L'ARTIGLIERE:   l'OBICE ad arco, la ROTANTE da vicino, il CONTRACCOLPO che respinge tutti e ti spinge indietro
//   IL FALCONIERE:  l'IMPULSO segna i bersagli, l'ARPIONE tira a se' i nemici o te verso i muri, il FASCIO ripara mezzi e alleati e brucia i nemici
// Nella campagna restano le armi e il corpo di prima (AEyeSurvivor::GetKind da' 0).
#include "Terra/EyeSurvivor.h"
#include "Engine/StaticMesh.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeClassKit.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

int32 AEyeSurvivor::GetKind() const
{
	if (bRemote) { return Pose.Visor & 15; }
	// chi gioca la campagna coi Seguaci ha il corpo e le armi di prima
	static const bool bAsk = FString(FCommandLine::Get()).Contains(TEXT("-EyeKind="));
	return Faction == EyeFaction::Eye && !bAsk && !EyeFrontline::On(this) ? 0 : Visor;
}

int32 AEyeSurvivor::KitKind() const
{
	static const bool bAsk = FString(FCommandLine::Get()).Contains(TEXT("-EyeKind="));
	return bRemote || bAsk || EyeFrontline::On(this) ? GetKind() : 0;
}

/** Le tre armi della classe in prima persona: gli stessi pezzi del corpo intero (Terra/EyeMorphArms.h). */
void AEyeSurvivor::BuildFpDrum()
{
	Morph.Reset();
	const int32 Kd = GetKind();
	if (bRemote || !KitKind() || !FEyeMorphArms::Has(Faction, Kd)) { return; }
	const bool bBug = Faction == EyeFaction::Fnord;
	if (IsRobot() && MeleeHand[3])
	{
		// il braccio destro E' l'arma: la mano e l'avambraccio lasciano il posto ai pezzi che si ricompongono
		TArray<USceneComponent*> Old; MeleeHand[3]->GetChildrenComponents(true, Old);
		for (USceneComponent* C : Old) { const UStaticMeshComponent* M = ::Cast<UStaticMeshComponent>(C); if (M && M->GetStaticMesh() && !M->GetStaticMesh()->GetName().Contains(TEXT("Omero"))) { C->SetHiddenInGame(true); } }
	}
	Morph.Build(Faction, Kd, [&](int32 W, int32 Side, const TCHAR* Mesh, FTransform& Base) -> UStaticMeshComponent*
	{
		USceneComponent* On = bBug ? Extra[Side].Get() : MeleeHand[3].Get();
		if (!On) { return nullptr; }
		// le mani: il dorso dei modelli guarda in basso (come i pezzi della mano, che si montano girati)
		Base = bBug ? FTransform(FQuat::Identity, FEyeMorphArms::Reach(Kd, W) * FVector(1.f, Side ? 1.f : -1.f, 1.f), FVector(1.f, Side ? -1.f : 1.f, 1.f))
			: FTransform(FQuat(FVector::ForwardVector, PI), Faction == EyeFaction::Faithful ? FEyeMorphArms::Float(Kd, W, Mesh) : FVector::ZeroVector, FVector(Faction == EyeFaction::Faithful ? 0.74f : 0.86f));
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetStaticMesh(EyeAssets::CloseBody(Mesh)); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false);
		M->SetupAttachment(On); M->SetRelativeTransform(Base); M->RegisterComponent(); M->SetVisibility(On->IsVisible(), false);
		FactionExtras.Add(M);
		return M;
	});
	if (bBug)
	{
		// la falce di prima e la zampa che sputava lasciano il posto alle zampe nuove
		for (int32 i = 0; i < 2; ++i)
		{
			if (!Extra[i]) { continue; }
			for (USceneComponent* C : Extra[i]->GetAttachChildren()) { if (C && C->ComponentHasTag(TEXT("EyeZampa"))) { C->SetHiddenInGame(true); } }
			if (SpitArm[i]) { SpitArm[i]->SetHiddenInGame(true); }
			if (SpitDrop[i]) { SpitDrop[i]->SetHiddenInGame(true); }
		}
	}
}

void AEyeSurvivor::UpdateFpDrum(float Dt)
{
	if (!Morph.IsOn()) { return; }
	const FEyeGun& G = Guns[Current];
	FEyeMorphIn Mi;
	Mi.Pick = Current; Mi.Kick[0] = RiteKick[0]; Mi.Kick[1] = RiteKick[1]; Mi.Aim = AimAlpha; Mi.Charge = NeedleT;
	Mi.Reload = ReloadTimer > 0.f ? 1.f - ReloadTimer / FMath::Max(0.1f, G.ReloadTime) : -1.f;
	Mi.Ammo = G.Mag > 0 ? G.Ammo : 1;
	Morph.Tick(Dt, Mi);
}

/** Il braccio dell'arma punta dove guardi; l'altro resta basso e pronto. */
void AEyeSurvivor::ArmPose(int32 s, FVector& At, FRotator& Rot) const
{
	const float T = GetWorld()->GetTimeSeconds(), Walk = FMath::Sin(BobPhase + s * PI) * BobAmount, K = RiteKick[1];
	if (s == 0)
	{
		At = FVector(30.f + 1.6f * Walk, -21.f + 0.3f * FMath::Sin(T * 0.9f), -27.f + 0.4f * FMath::Sin(T * 1.4f) - FMath::Abs(Walk) * 0.8f);
		Rot = FRotator(12.f, 12.f, 0.f);
		if (ReloadTimer > 0.f)
		{
			// la sinistra va al tamburo, spinge dentro i colpi e torna
			const float P = FMath::Min(1.f, 1.7f * FMath::Sin(PI * FMath::Clamp(1.f - ReloadTimer / FMath::Max(0.1f, Guns[Current].ReloadTime), 0.f, 1.f)));
			At = FMath::Lerp(At, FVector(33.f, 5.f + 2.f * FMath::Sin(T * 13.f), -17.f), P);
			Rot = FMath::Lerp(Rot, FRotator(6.f, 58.f, -30.f), P);
		}
	}
	else
	{
		At = FVector(42.f + 1.2f * Walk - 7.f * K, 15.5f + 0.3f * FMath::Sin(T * 0.8f), -12.5f + 0.4f * FMath::Sin(T * 1.3f) - FMath::Abs(Walk) * 0.8f + 1.5f * K);
		Rot = FRotator(3.f + 9.f * K, -5.f, 0.f);
		At = FMath::Lerp(At, FVector(43.f - 6.f * K, 7.5f, -12.f), AimAlpha);
		Rot = FMath::Lerp(Rot, FRotator(2.f + 5.f * K, -2.f, 0.f), AimAlpha);
		if (NeedleT > 0.f) { At += FVector(-11.f, 3.f, 5.f) * NeedleT + FMath::VRand() * 0.22f * NeedleT; Rot.Pitch += 20.f * NeedleT; }   // il maglio si carica
		if (Current == 0 && GetKind() == 1 && KitKind() > 0 && K > 0.05f)
		{
			// il maglio non spara: si carica dietro e arriva davanti
			const float P = FMath::Sin(PI * FMath::Clamp(1.f - K, 0.f, 1.f));
			At += FVector(-10.f * K + 26.f * P, -10.f * P, 12.f * K - 2.f * P); Rot.Pitch += 48.f * K - 20.f * P;
		}
		if (SwitchTimer > 0.f) { const float P = FMath::Sin(PI * FMath::Clamp(SwitchTimer / 0.35f, 0.f, 1.f)); At.Z += 3.f * P; At.X -= 4.f * P; Rot.Pitch += 16.f * P; }
		if (ReloadTimer > 0.f) { const float P = FMath::Min(1.f, 1.7f * FMath::Sin(PI * FMath::Clamp(1.f - ReloadTimer / FMath::Max(0.1f, Guns[Current].ReloadTime), 0.f, 1.f))); At += FVector(-4.f, -5.f, 2.f) * P; Rot.Pitch += 14.f * P; Rot.Yaw -= 14.f * P; }
	}
	At.Y += SwayLag.X * 0.7f; At.Z += SwayLag.Y * 0.7f - LandDip * 0.08f;
}

void AEyeSurvivor::CastArm(const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& NetEnds, bool& bHit, bool& bKill)
{
	using namespace EyeFactionShot;
	const FAttack& A = *Get(Faction, Current, KitKind());
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const TArray<AActor*> None;
	EyeImpact::FScope Blow(ArmBlow(A.Act), EyeImpact::ForceFor(G.Damage, G.Pellets) * (A.Act == Hammer ? 1.6f : 1.f), Dir);
	FVector End = Eye + Dir * 30000.f, N = -Dir;
	AActor* Who = nullptr;

	if (A.Act == Push)
	{
		// IL CONTRACCOLPO: un'onda davanti. Chi e' vicino vola via, e tu rinculi: in aria e' un salto
		const FVector Mid = Eye + Dir * 430.f;
		AEyeHorde::SpareSide = Faction;
		AEyeHorde::Blast(this, Mid, 470.f, G.Damage, this);
		AEyeHorde::SpareSide = -1;
		auto InCone = [&](const FVector& At) { const FVector To = At - Eye; const float L = To.Size(); return L < 950.f && (L < 170.f || FVector::DotProduct(To / L, Dir) > 0.55f); };
		auto Throw = [&](AActor* O, const FVector& At)
		{
			FVector Skin;
			if (AEyeWar::ShieldHit(this, Eye, At, Skin)) { return; }   // (Claude di Simo) lo scudo acceso vale anche per le classi
			EyeImpact::FScope Far(EyeImpact::Ion, 2.2f, (At - Eye + FVector(0.f, 0.f, 120.f)).GetSafeNormal());
			FPointDamageEvent Ev;
			Ev.Damage = G.Damage; Ev.ShotDirection = (At - Eye).GetSafeNormal(); Ev.HitInfo.ImpactPoint = At;
			O->TakeDamage(Ev.Damage, Ev, GetController(), this);
			bHit = true;
		};
		TArray<AEyeTerraEnemy*> Foes;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(this) && InCone(It->GetCenter())) { Foes.Add(*It); } }
		for (AEyeTerraEnemy* E : Foes) { Throw(E, E->GetCenter()); bKill |= E->IsDead(); }
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (AEyeSurvivor* O : All) { if (O && O != this && !O->IsDead() && O->GetFaction() != Faction && InCone(O->GetActorLocation() + FVector(0.f, 0.f, 90.f))) { Throw(O, O->GetActorLocation() + FVector(0.f, 0.f, 90.f)); } }
		TArray<AEyeVehicle*> Rides;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && Driving.Get() != *It && InCone(It->GetActorLocation())) { Rides.Add(*It); } }
		for (AEyeVehicle* V : Rides) { if (!FriendRide(V)) { Throw(V, V->GetActorLocation()); } }
		const bool bGround = MoveState.bGround;
		Vel -= Dir * (bGround ? 700.f : 1050.f);
		if (Dir.Z < -0.25f || bGround) { Vel.Z = FMath::Max(Vel.Z, bGround ? 240.f : 520.f); }
		End = Eye + Dir * 900.f;
		ArmLook(A, Muzzle, End, Pellet);
		NetEnds.Add(End);
		return;
	}
	if (A.Act == Mend)
	{
		// IL FASCIO: prima guarda se davanti c'e' qualcosa di amico da riparare
		FHitResult H;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeMend), false, this);
		FIntVector Vx; FVector VH, VN; float VD = 3200.f;
		const bool bWall = W && W->Raycast(Eye, Dir, 3200.f, Vx, VH, VN, VD);
		if (GetWorld()->SweepSingleByChannel(H, Eye, Eye + Dir * (bWall ? VD : 3200.f), FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(14.f), Q) && H.GetActor())
		{
			AEyeVehicle* V = Cast<AEyeVehicle>(H.GetActor());
			AEyeSurvivor* O = Cast<AEyeSurvivor>(H.GetActor());
			if ((V && !V->IsWrecked() && FriendRide(V)) || (O && O->GetFaction() == Faction))
			{
				MendActor(H.GetActor(), V ? 22.f : 3.f, H.ImpactPoint);
				ArmLook(A, Muzzle, H.ImpactPoint, Pellet);
				NetEnds.Add(H.ImpactPoint);
				return;
			}
		}
	}

	const float Range = A.Act == Hammer ? 340.f : (A.Act == Mend ? 3200.f : 30000.f);
	FEyeGun Now = G;
	const float Hold = A.Act == Hammer ? FMath::Clamp((NeedleT - 0.2f) / 0.8f, 0.f, 1.f) : 0.f;
	if (A.Act == Hammer) { Now.Damage *= FMath::Lerp(1.f, 1.75f, Hold); }                    // tenuto premuto: 420
	if (A.Act == Mend && GunHeat > 0.97f) { Now.Damage *= 1.67f; }                            // dopo un secondo: 40
	int32 What = StrikeRay(Eye, Dir, Range, Now, A.Act != Mend, None, End, N, bKill, Who);
	if (What >= 2) { bHit = true; }
	if (A.Act == Tag && What == 1)
	{
		// L'IMPULSO passa i muri sottili
		const float Thick = Bore(W, End, Dir, A.Pierce, A.Hole);
		if (Thick > 0.f)
		{
			EyeShotFx::Impact(FX, EyeShotFx::Rail, End, -Dir, ArmColor(Tag), 0, 1);
			const FVector From = End + Dir * Thick;
			What = StrikeRay(From, Dir, Range, Now, false, None, End, N, bKill, Who);
			bHit |= What >= 2;
		}
	}
	if (A.Act == Rivet) { FEyeClassKit::PinRivet(this, What == 2 ? Who : nullptr, End, Dir, true); }
	AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who);
	if (A.Act == Hammer)
	{
		// IL MAGLIO: sfonda i blocchi, travolge chi sta intorno, e coi rottami ti rattoppi
		if (What > 0)
		{
			if (W && What != 2) { W->Carve(End + Dir * 55.f, 135.f + 75.f * Hold, false, 6); if (What == 1) { for (int32 k = 0; k < 5; ++k) { FEyeClassWork::Broke(this); } } }
			AEyeHorde::SpareSide = Faction;
			AEyeHorde::Blast(this, End, 190.f, Now.Damage * 0.6f, this);
			AEyeHorde::SpareSide = -1;
			// l'onda d'urto: chi sta intorno vola via
			FEyeClassWork::Harm(this, End - Dir * 20.f, FMath::Lerp(170.f, 330.f, Hold), Now.Damage * 0.35f, EyeImpact::Heavy, 1.5f + Hold);
			AddPowerEnergy(3.f);
			Trauma = FMath::Max(Trauma, 0.3f + 0.25f * Hold);
			if (FX) { FX->Smoke(End, 4, 34.f, FLinearColor(0.3f, 0.27f, 0.24f), 0.9f, 120.f); }
			if (Sfx) { Sfx->Play(TEXT("metal_break"), End, 1.f, FMath::FRandRange(0.6f, 0.75f), 6000.f); }
		}
	}
	else if (A.Act == Tag && E) { TagFoe(E, 8.f); }   // L'IMPULSO: chi e' segnato prende piu' danni da tutto quello che fai, anche dai mezzi
	else if (A.Act == Mend && E) { MarkEnemy(E, PM_Burning, 2.f); }
	ArmLook(A, Muzzle, End, Pellet);
	if (Pellet % 2 == 0 || G.Pellets == 1) { NetEnds.Add(End); }
	EyePlanetRules::OnShot(W, Muzzle, End, ArmBlow(A.Act));
}

/** LA COLATA CHE SI RAPPRENDE: un muro d'acciaio largo tre blocchi e alto tre, dal basso in alto, senza buchi. */
void AEyeSurvivor::PourWall(const FVector& Spot)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!W) { return; }
	const FVector Look = Camera->GetForwardVector();
	if (Now > PourUntil || FVector::Dist2D(AEyeVoxelWorld::VoxelCenter(PourBase), Spot) > 420.f)
	{
		// un muro nuovo: il piede sta a terra, sotto il punto che tocchi
		PourBase = AEyeVoxelWorld::ToVoxel(Spot);
		for (int32 k = 0; k < 5 && !W->IsSolid(FIntVector(PourBase.X, PourBase.Y, PourBase.Z - 1)); ++k) { --PourBase.Z; }
		PourSide = FMath::Abs(Look.X) > FMath::Abs(Look.Y) ? FIntVector(0, 1, 0) : FIntVector(1, 0, 0);
	}
	PourUntil = Now + 1.6f;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyePour), false, this);
	for (int32 h = 0; h < 3; ++h)
	{
		for (const int32 w : { 0, -1, 1 })
		{
			FIntVector C(PourBase.X + PourSide.X * w, PourBase.Y + PourSide.Y * w, PourBase.Z + h);
			// il terreno di fianco puo' essere piu' basso: si riempie anche sotto
			for (int32 k = 0; k < 3 && h == 0 && !W->IsSolid(FIntVector(C.X, C.Y, C.Z - 1)); ++k) { --C.Z; }
			for (; C.Z <= PourBase.Z + h; ++C.Z)
			{
				if (W->IsSolid(C)) { continue; }
				const FVector P = AEyeVoxelWorld::VoxelCenter(C);
				if (FVector::Dist2D(P, GetActorLocation()) < 125.f || GetWorld()->OverlapAnyTestByObjectType(P, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(46.f)), Q)) { continue; }
				W->SetVoxel(C, EyeTerra::Steel);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P, FVector::UpVector, 8, FLinearColor(1.f, 0.45f, 0.1f), 260.f); FX->Smoke(P, 1, 26.f, FLinearColor(0.4f, 0.36f, 0.33f), 0.7f, 70.f); }
				if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("build"), P, 0.7f, FMath::FRandRange(0.7f, 0.9f), 2500.f); }
				return;
			}
		}
	}
}

/** Quello che si vede, uguale per chi spara e per chi guarda. */
void AEyeSurvivor::ArmLook(const EyeFactionShot::FAttack& A, const FVector& Muzzle, const FVector& End, int32 Pellet)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	const FVector Dir = (End - Muzzle).GetSafeNormal();
	const FLinearColor C = A.Act == EyeFactionShot::Mend ? FMath::Lerp(FLinearColor(1.f, 0.1f, 0.04f), FLinearColor(1.f, 0.9f, 0.78f), GunHeat) : EyeFactionShot::ArmColor(A.Act);
	if (A.Act == EyeFactionShot::Hammer)
	{
		EyeShotFx::Impact(FX, EyeShotFx::Bullet, End, -Dir, C, 0, 1);
		FX->Sparks(End, -Dir, 22, C, 900.f);
		FEyeClassKit::Ripple(FX, End - Dir * 12.f, Dir, 30.f, 1300.f, FLinearColor(1.f, 0.72f, 0.42f), 0.28f);
		return;
	}
	if (A.Act == EyeFactionShot::Gatling)
	{
		// traccianti lunghi, bossoli, e le canne che arrossano
		const FVector R = FVector::CrossProduct(FVector::UpVector, Dir).GetSafeNormal();
		FX->Tracer(Muzzle, End, FMath::Lerp(C, FLinearColor(1.f, 0.35f, 0.12f), GunHeat), 26000.f, 3.2f);
		FX->Casing(Muzzle - Dir * 34.f, R * FMath::FRandRange(190.f, 300.f) + FVector(0.f, 0.f, 210.f), false);
		if (FMath::FRand() < GunHeat * 0.6f) { FX->Smoke(Muzzle, 1, 7.f, FLinearColor(0.42f, 0.38f, 0.35f), 0.5f, 90.f); }
		if (GunHeat > 0.4f) { FX->Flash(Muzzle - Dir * 12.f, FLinearColor(1.f, 0.16f, 0.03f), 5.f * GunHeat, 120.f, 0.07f); }
	}
	if (A.Act == EyeFactionShot::Push)
	{
		// anelli d'aria che si allargano
		FVector X, Y;
		Dir.FindBestAxisVectors(X, Y);
		for (int32 r = 0; r < 3; ++r)
		{
			for (int32 i = 0; i < 18; ++i)
			{
				const float An = 2.f * PI * i / 18.f + r * 0.2f;
				const FVector Out = X * FMath::Cos(An) + Y * FMath::Sin(An);
				FEyeParticle P;
				P.Pos = Muzzle + Dir * (60.f + 130.f * r) + Out * (22.f + 46.f * r);
				P.Vel = Dir * 1500.f + Out * 620.f;
				P.Rot = Dir.ToOrientationQuat();
				P.Size = FVector(46.f, 7.f, 7.f); P.Life = 0.32f; P.Gravity = 0.f; P.Drag = 3.f;
				P.Color = C; P.Emissive = 5.f; P.Flags = EyeFX::Shrink;
				FX->Spawn(P, true);
			}
		}
		FX->Smoke(Muzzle + Dir * 80.f, 5, 40.f, FLinearColor(0.5f, 0.48f, 0.45f), 0.6f, 400.f);
		return;
	}
	EyeShotFx::Trail(FX, A.Kind, Muzzle, End, C, Pellet, A.Pellets, 1.f / FMath::Max(A.Rate, 0.1f));
	if (FVector::DistSquared(Muzzle, End) < FMath::Square(25000.f)) { EyeShotFx::Impact(FX, A.Kind, End, -Dir, C, Pellet, A.Pellets); }
}

bool AEyeSurvivor::FriendRide(const AEyeVehicle* V) const { return V && V->GetMechFaction() == Faction; }

/** Ripara un veicolo o cura un compagno, su qualunque computer si trovi: viaggia come un colpo, ma di tipo RIPARA. */
void AEyeSurvivor::MendActor(AActor* Who, float Much, const FVector& At)
{
	if (!Who || Much <= 0.f) { return; }
	EyeImpact::FScope Good(EyeImpact::Mend, 0.f, FVector::UpVector);
	FPointDamageEvent Ev;
	Ev.Damage = Much; Ev.ShotDirection = FVector::UpVector; Ev.HitInfo.ImpactPoint = At;
	Who->TakeDamage(Much, Ev, GetController(), this);
}

void AEyeSurvivor::TagFoe(AActor* Who, float Secs, bool bTell)
{
	if (!Who) { return; }
	const float Now = GetWorld()->GetTimeSeconds(), Until = Now + Secs;
	auto Tell = [&]() { if (bTell && EyeNet::IsNet(this)) { const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who); TArray<FVector> At; At.Add(E ? E->GetCenter() : Who->GetActorLocation() + FVector(0.f, 0.f, 90.f)); SendShot(FEyeClassWork::NetTag, GetActorLocation(), At); } };
	for (FTagged& T : Tagged) { if (T.Who.Get() == Who) { if (T.Until - Now < Secs * 0.5f) { Tell(); } T.Until = FMath::Max(T.Until, Until); return; } }
	Tell();
	Tagged.Add({ Who, Until });
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("hitmarker"), 0.5f, 1.5f); }
}

float AEyeSurvivor::TagBonus(const AActor* Who) const
{
	for (const FTagged& T : Tagged) { if (T.Who.Get() == Who) { return 1.35f; } }
	return 1.f;
}

/** I segnati: quattro angoli rossi intorno, che girano piano. Si vedono attraverso la polvere, non attraverso i muri. */
void AEyeSurvivor::UpdateTags(float Dt)
{
	const float T = GetWorld()->GetTimeSeconds();
	Tagged.RemoveAllSwap([T](const FTagged& X) { return !X.Who.IsValid() || T > X.Until; });
	if (Tagged.Num() == 0 || (TagTick -= Dt) > 0.f) { return; }
	TagTick = 0.05f;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	for (const FTagged& X : Tagged)
	{
		const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(X.Who.Get());
		if (E && E->IsDead()) { continue; }
		const FVector C = E ? E->GetCenter() : X.Who->GetActorLocation();
		for (int32 i = 0; i < 4; ++i)
		{
			const float An = HALF_PI * i + T * 1.2f;
			FEyeParticle P;
			P.Pos = C + FVector(FMath::Cos(An) * 62.f, FMath::Sin(An) * 62.f, 78.f);
			P.Size = FVector(3.f, 3.f, 16.f); P.Life = 0.07f; P.Gravity = 0.f;
			P.Color = FLinearColor(1.f, 0.12f, 0.05f); P.Emissive = 9.f;
			FX->Spawn(P, true);
		}
	}
}
