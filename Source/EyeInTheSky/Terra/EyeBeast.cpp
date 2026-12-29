// EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI: quando arrivano, cosa fanno, la rete, le prove. Vedi EyeBeast.h (corpo e pose: EyeBeastBody.cpp).
#include "Terra/EyeBeast.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeLiveFront.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	struct FSpec { float Life, Speed, Gap; };   // vita, passo (cm/s), secondi fra una mossa e l'altra
	const FSpec Specs[AEyeBeast::NumKinds] = { { 6000.f, 1500.f, 4.5f }, { 5200.f, 620.f, 3.2f }, { 4800.f, 900.f, 3.0f },
		{ 6400.f, 1700.f, 5.0f }, { 5600.f, 560.f, 3.0f }, { 5600.f, 850.f, 2.6f },
		{ 4600.f, 1900.f, 3.4f },
		{ 5200.f, 1000.f, 2.8f }, { 5600.f, 800.f, 2.6f }, { 6200.f, 1600.f, 4.2f }, { 6400.f, 1700.f, 4.0f }, { 5800.f, 760.f, 2.5f }, { 5000.f, 2000.f, 3.2f }, { 6200.f, 520.f, 2.8f }, { 6400.f, 900.f, 2.4f } };
	const FLinearColor DustCol[AEyeBeast::NumKinds] = { FLinearColor(0.5f, 0.28f, 0.17f), FLinearColor(0.75f, 0.8f, 0.86f), FLinearColor(0.12f, 0.09f, 0.08f),
		FLinearColor(0.72f, 0.86f, 0.9f), FLinearColor(0.2f, 0.16f, 0.09f), FLinearColor(0.42f, 0.4f, 0.12f), FLinearColor(0.3f, 0.26f, 0.34f),
		FLinearColor(0.2f, 0.19f, 0.18f), FLinearColor(0.72f, 0.55f, 0.28f), FLinearColor(0.36f, 0.08f, 0.07f), FLinearColor(0.13f, 0.1f, 0.09f), FLinearColor(0.7f, 0.5f, 0.32f), FLinearColor(0.32f, 0.36f, 0.44f), FLinearColor(0.3f, 0.29f, 0.28f), FLinearColor(0.62f, 0.8f, 0.86f) };
	constexpr float MantaFeet = 450.f;   // dal centro del corpo agli artigli
	constexpr float SeaZ = WaterLevel * VoxelSize;
	/** Mare abbastanza fondo per il leviatano. */
	bool Sea(const AEyeVoxelWorld* W, const FVector& Q) { return W->GroundZ(Q) < SeaZ - 250.f; }
	/** Dove sta coi piedi (il leviatano: sul pelo dell'acqua). */
	float FloorZ(const AEyeVoxelWorld* W, uint8 K, const FVector& Q) { return K == AEyeBeast::Leviathan ? SeaZ : W->GroundZ(Q); }
	constexpr float WormSpeed = 3300.f;
	constexpr float Bite = 2.f;   // quanto fanno male tutte le mosse (chi gioca ne prende un quarto: AEyeSurvivor::TakeDamage)

	AEyeSurvivor* LocalPlayer(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
	/** Il terreno attorno a Q e' alla nostra altezza? */
	bool Clear(const AEyeVoxelWorld* W, const FVector& Q, float Z)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector V = Q + (i == 8 ? FVector::ZeroVector : FRotator(0.f, i * 45.f, 0.f).Vector() * 720.f);
			if (W->IsGeneratedAt(V) && FMath::Abs(W->GroundZ(V) - Z) > 650.f) { return false; }
		}
		return true;
	}
	int32 GNextId = 0;
	bool GTesting = false;
}

const AEyeBeast* AEyeBeast::Mine = nullptr;

AEyeBeast::AEyeBeast()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

AEyeBeast* AEyeBeast::SpawnAt(UWorld* World, const FVector& Feet, float Yaw, uint8 InKind)
{
	if (!World || InKind >= NumKinds) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeBeast* B = World->SpawnActor<AEyeBeast>(AEyeBeast::StaticClass(), FTransform(FRotator(0.f, RigOf(InKind) == Worm ? 0.f : Yaw, 0.f), Feet), SP);
	if (!B) { return nullptr; }
	B->Kind = InKind;
	B->HP = B->MaxHP = Specs[InKind].Life;
	B->Heading = B->NetHeading = Yaw;
	B->NetPos = B->Heard = Feet;
	B->Aim = Feet + FRotator(0.f, Yaw, 0.f).Vector() * 3000.f;
	UE_LOG(LogTemp, Display, TEXT("EyeBeast: arriva %s a %s"), NameOf(InKind), *Feet.ToCompactString());
	return B;
}

void AEyeBeast::Go(uint8 NewState)
{
	State = NewState;
	StateT = 0.f;
	PrevT = -1.f;
	++MoveId;
	Touched.Reset();
	if (Rig() == Worm && (State == MoveA || State == Dead)) { WormCurve(); }
}

void AEyeBeast::Cry(float Pitch, float Volume)
{
	static const TCHAR* Voice[NumKinds] = { TEXT("spider_screech"), TEXT("colossus_call"), TEXT("spider_screech"), TEXT("colossus_call"), TEXT("colossus_call"), TEXT("spider_screech"), TEXT("colossus_call"), TEXT("colossus_call"), TEXT("spider_screech"), TEXT("spider_screech"), TEXT("colossus_call"), TEXT("spider_screech"), TEXT("colossus_call"), TEXT("colossus_call"), TEXT("spider_screech") };
	static const float Tone[NumKinds] = { 0.32f, 1.25f, 0.5f, 0.7f, 0.5f, 0.8f, 1.7f, 0.85f, 0.62f, 0.4f, 0.55f, 0.95f, 2.1f, 0.38f, 1.15f };
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(Voice[Kind], GetActorLocation(), Volume, Tone[Kind] * Pitch, 60000.f); }
}

void AEyeBeast::Dust(const FVector& At, int32 N, float Size) const
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At, N, Size, DustCol[Kind], 3.f, 90.f); FX->Debris(At, DustCol[Kind], N * 2, FVector(0.f, 0.f, 500.f), 650.f, 38.f); }
}

void AEyeBeast::Boom(const FVector& At, float Radius, float Damage)
{
	if (bPuppet) { return; }
	Mine = this;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(At, Radius, Damage * Bite, this); }
	Mine = nullptr;
}

void AEyeBeast::Touch(const FVector& At, float Radius, float Damage)
{
	if (bPuppet) { return; }
	Damage *= Bite;
	auto Hit = [&](AActor* A, const FVector& C, float D)
	{
		if (FVector::Dist(C, At) > Radius || Touched.Contains(A)) { return; }
		Touched.Add(A);
		FPointDamageEvent Ev;
		Ev.Damage = D;
		Ev.ShotDirection = ((C - At).GetSafeNormal2D() + FVector(0.f, 0.f, 0.5f)).GetSafeNormal();
		Ev.HitInfo.ImpactPoint = Ev.HitInfo.Location = C;
		EyeImpact::FScope Blow(EyeImpact::Ram, 1.2f, Ev.ShotDirection);
		A->TakeDamage(D, Ev, nullptr, this);
	};
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(*It); S && (S->GetDriving() || S->IsDead())) { continue; }
		Hit(*It, It->GetActorLocation() + FVector(0.f, 0.f, 80.f), Damage);
	}
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked()) { Hit(*It, It->GetActorLocation() + FVector(0.f, 0.f, 100.f), Damage * 2.f); } }
	AEyeHorde::Blast(this, At, Radius, Damage * 4.f, this);
}

// ---------------------------------------------------------------------------
// I MASSI: li vedono tutti uguali, scoppiano dove decide chi ospita
// ---------------------------------------------------------------------------
void AEyeBeast::Throw(const FVector& From, const FVector& To, float Len, float High)
{
	if (Rocks.Num() == 0) { return; }
	FRock& R = Rocks[NextRock++ % Rocks.Num()];
	R.bOn = true;
	R.From = R.Last = From;
	R.To = To;
	R.T = 0.f;
	R.Len = Len;
	R.High = High;
	R.Mesh->SetWorldLocation(From);
	R.Mesh->SetVisibility(true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("swing"), From, 1.f, 0.4f, 15000.f); }
}

void AEyeBeast::TickRocks(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (FRock& R : Rocks)
	{
		if (!R.bOn) { continue; }
		R.T += Dt;
		const float u = R.T / R.Len;
		const FVector At = FMath::Lerp(R.From, R.To, u) + FVector(0.f, 0.f, 4.f * R.High * u * (1.f - u));
		const FVector D = At - R.Last;
		FIntVector V; FVector Hit = At, N; float Far = 0.f;
		const bool bHit = W && u > 0.12f && D.Size() > 1.f && W->Raycast(R.Last, D.GetSafeNormal(), D.Size() + 120.f, V, Hit, N, Far);
		if (bHit || u > 1.6f)
		{
			R.bOn = false;
			R.Mesh->SetVisibility(false);
			if (bHit && (Like() == Queen || Like() == Manta)) { Boom(Hit, 240.f, 14.f); Clouds.Add({ Hit + N * 60.f, 7.f, 0.5f }); if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("hit_acido"), Hit, 1.f, 0.6f, 9000.f); } }
			else if (bHit && Like() == Boneworm)
			{
				// la sacca si rompe: ne escono due larve (mai piu' di sei vive)
				Boom(Hit, 280.f, 20.f);
				AEyeTerraDirector* Dir = bPuppet ? nullptr : AEyeTerraDirector::Get(this);
				Larvae.RemoveAll([](const TWeakObjectPtr<AActor>& A) { const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A.Get()); return !E || E->IsDead(); });
				for (int32 i = 0; Dir && i < 2 && Larvae.Num() < 6; ++i)
				{
					FVector Q = Hit + FVector(FMath::FRandRange(-220.f, 220.f), FMath::FRandRange(-220.f, 220.f), 0.f);
					if (!W->IsGeneratedAt(Q)) { continue; }
					Q.Z = W->GroundZ(Q) + 2.f;
					if (AEyeTerraEnemy* E = Dir->SpawnEnemy(Kind == Chain ? EEyeEnemyKind::Raider : EEyeEnemyKind::Spider, Q)   /* la Catena sputa macchine finite a meta' */) { E->Alert(Aim); Larvae.Add(E); }
				}
				UE_LOG(LogTemp, Display, TEXT("EyeBeast: sacca rotta, larve vive %d"), Larvae.Num());
			}
			else if (bHit && Like() == Hound) { Boom(Hit, 360.f, 34.f); }
			else if (bHit) { Boom(Hit, 420.f, 50.f); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(Hit, Like() == Yeti ? FLinearColor(0.7f, 0.9f, 1.f) : DustCol[Kind], 26, FVector(0.f, 0.f, 700.f), 1100.f, 46.f); }
			continue;
		}
		R.Last = At;
		// (Claude di Manu) i massi rotolano; la bolla d'acido vola con la coda di gocce dietro
		const bool bBlob = Like() == Queen || Like() == Manta;
		R.Mesh->SetWorldLocationAndRotation(At, bBlob && D.Size() > 1.f ? FRotator(D.Rotation().Pitch, D.Rotation().Yaw, R.T * 160.f) : FRotator(R.T * 210.f, R.T * 130.f, 0.f));
		if ((Like() == Salamander || Like() == Hound) && FMath::FRand() < Dt * 30.f) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, 3, FLinearColor(1.f, 0.4f, 0.08f), 500.f); } }
	}
}

/** Le nubi d'acido della regina: restano sette secondi, chi ci sta dentro si scioglie. */
void AEyeBeast::TickClouds(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = Clouds.Num() - 1; i >= 0; --i)
	{
		FCloud& C = Clouds[i];
		C.T -= Dt;
		if (C.T <= 0.f) { Clouds.RemoveAtSwap(i); continue; }
		if (FX && C.T > 1.5f && FMath::FRand() < Dt * 7.f) { FX->Smoke(C.At + FVector(FMath::FRandRange(-260.f, 260.f), FMath::FRandRange(-260.f, 260.f), FMath::FRandRange(0.f, 120.f)), 1, 210.f, Kind == Fallen ? FLinearColor(0.4f, 0.55f, 0.75f) : Kind == Widow ? FLinearColor(0.3f, 0.75f, 0.68f) : Like() == Manta ? FLinearColor(0.55f, 0.16f, 0.62f) : FLinearColor(0.5f, 0.62f, 0.08f), 2.f, 40.f); }
		if ((C.Hurt -= Dt) > 0.f) { continue; }
		C.Hurt = 0.5f;
		if (bPuppet) { continue; }
		EyeImpact::FScope Melt(EyeImpact::Acid, 0.1f, FVector::UpVector);
		for (TActorIterator<APawn> It(GetWorld()); It; ++It)
		{
			if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(*It); S && (S->GetDriving() || S->IsDead())) { continue; }
			if (FVector::Dist(It->GetActorLocation(), C.At) > 430.f) { continue; }
			FPointDamageEvent Ev;
			Ev.Damage = 6.f * Bite; Ev.ShotDirection = FVector::UpVector; Ev.HitInfo.ImpactPoint = Ev.HitInfo.Location = It->GetActorLocation() + FVector(0.f, 0.f, 100.f);
			It->TakeDamage(6.f * Bite, Ev, nullptr, this);
		}
	}
}

/** Un raggio continuo: insegue Aim, si ferma sul primo muro, ferisce chi tocca cinque volte al secondo e scava dove batte. */
void AEyeBeast::Ray(const FVector& M, float Width, float Hurt, const FLinearColor& Col, float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!W) { return; }
	RayAt = RayAt.IsZero() ? Aim : FMath::VInterpTo(RayAt, Aim, Dt, 12.f);
	const FVector Dir = (RayAt + FVector(0.f, 0.f, 60.f) - M).GetSafeNormal();
	FIntVector V; FVector End, N; float Far = 0.f;
	const bool bHit = W->Raycast(M, Dir, 11000.f, V, End, N, Far);
	if (!bHit) { End = M + Dir * 11000.f; }
	if (FX && Like() == Leviathan) { FX->WaterJet(M, End, N, bHit, Width * 1.1f, Dt); }   // (acqua vera: era un raggio di luce bianco)
	else if (FX)
	{
		FX->Beam(M, End, Col * 0.8f, Width * FMath::FRandRange(0.85f, 1.1f), 0.05f);
		FX->Beam(M, End, FLinearColor(1.f, 1.f, 1.f), Width * 0.4f, 0.05f);
		if (bHit && FMath::FRand() < Dt * 40.f) { FX->Sparks(End, N, 6, Col, 1100.f); }
		if (FMath::FRand() < Dt * 12.f) { FX->Flash(M, Col, 16.f, 2400.f, 0.1f); if (bHit) { FX->Flash(End, Col, 16.f, 2000.f, 0.12f); } }
	}
	NoiseT -= Dt;
	if (NoiseT > 0.f) { return; }
	NoiseT = 0.2f;
	++RayN;
	if (UEyeSfx* S = UEyeSfx::Get(this); S && RayN % 2 == 0) { S->PlayFar(Like() == Leviathan ? TEXT("splash") : TEXT("nave_laser"), M, 0.8f, Like() == Leviathan ? 0.7f : 0.55f, 16000.f); }
	if (bPuppet) { return; }
	Touched.Reset();
	EyeImpact::FScope Burn(EyeImpact::Beam, 0.4f, Dir);
	auto In = [&](const FVector& C) { return FMath::PointDistToSegment(C, M, End) < Width * 0.5f + 80.f; };
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const FVector C = It->GetActorLocation() + FVector(0.f, 0.f, 90.f);
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(*It); S && (S->GetDriving() || S->IsDead())) { continue; }
		if (!In(C)) { continue; }
		FPointDamageEvent Ev;
		Ev.Damage = Hurt * Bite; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = Ev.HitInfo.Location = C;
		It->TakeDamage(Ev.Damage, Ev, nullptr, this);
	}
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && In(It->GetActorLocation() + FVector(0.f, 0.f, 120.f))) { It->TakeDamage(Hurt * 3.f, FDamageEvent(), nullptr, this); } }
	AEyeHorde::Blast(this, End, 420.f, 30.f, this);
	if (bHit && RayN % 3 == 0) { Boom(End, 260.f, 5.f); }
}

// ---------------------------------------------------------------------------
// LA TESTA: chi cerca, dove va, che mossa fa (solo chi ospita)
// ---------------------------------------------------------------------------
AEyeSurvivor* AEyeBeast::FindPrey()
{
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	AEyeSurvivor* Best = nullptr;
	float BestD = 30000.f;
	for (AEyeSurvivor* S : All)
	{
		if (!S || S->IsDead() || FMath::Abs(S->GetActorLocation().Z - GetActorLocation().Z) > 9000.f) { continue; }
		const float D = FVector::Dist2D(S->GetActorLocation(), GetActorLocation());
		if (D < BestD) { BestD = D; Best = S; }
	}
	return Best;
}

bool AEyeBeast::Stride(float Dt, float WantYaw, float Speed, float Turn, bool bCharge)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return true; }
	FVector L = GetActorLocation();
	SteerCool -= Dt;
	SmashCool -= Dt;
	if (!bCharge && SteerCool <= 0.f)
	{
		SteerCool = 0.5f;
		const float Try[10] = { SteerOff, 0.f, 25.f, -25.f, 50.f, -50.f, 80.f, -80.f, 115.f, -115.f };
		bWall = true;
		for (const float Off : Try)
		{
			bool bOk = true;
			for (int32 k = 1; k <= 3 && bOk; ++k) { bOk = Clear(W, L + FRotator(0.f, WantYaw + Off, 0.f).Vector() * (900.f * k), L.Z); }
			if (bOk) { SteerOff = FMath::FRand() < 0.15f ? 0.f : Off; bWall = false; break; }
		}
		if (bWall) { SteerOff = 0.f; }
	}
	Heading = FMath::FixedTurn(Heading, WantYaw + (bCharge ? 0.f : SteerOff), Turn * Dt);
	const FVector Dir = FRotator(0.f, Heading, 0.f).Vector();
	bool bFree = true;
	const FVector F = L + Dir * 950.f;
	if ((bWall || bCharge) && SmashCool <= 0.f && W->IsGeneratedAt(F))
	{
		const float Top = W->GroundZ(F);
		if (Top - L.Z > 750.f)
		{
			SmashCool = 0.5f;
			Boom(FVector(F.X, F.Y, FMath::Min(Top - 150.f, L.Z + FMath::FRandRange(500.f, 1300.f))), 560.f, 25.f);
			bFree = false;
		}
	}
	L += Dir * Speed * Dt;
	const float G = W->GroundZ(L);
	if (FMath::Abs(G - L.Z) < 750.f) { L.Z = FMath::FInterpTo(L.Z, G, Dt, 4.f); }
	else if (G < L.Z) { L.Z = FMath::Max(G, L.Z - 1400.f * Dt); }
	SetActorLocation(L);
	return bFree;
}

void AEyeBeast::Think(float Dt)
{
	PreyT -= Dt;
	if (PreyT <= 0.f) { PreyT = 1.f; Prey = FindPrey(); }
	MoveCool -= Dt * (bRage ? 1.5f : 1.f);
	if (!bRage && HP < MaxHP * 0.5f && State == Walk && Rig() != Worm && Like() != Manta) { bRage = true; Go(Roar); return; }
	if (HP < MaxHP * 0.5f) { bRage = true; }
	if (State == Roar && StateT > 2.f) { Go(Walk); }
	if (Like() == Leviathan) { ThinkLeviathan(Dt); } else if (Rig() == Worm) { ThinkWorm(Dt); } else if (Rig() == Yeti) { ThinkYeti(Dt); } else if (Like() == Queen) { ThinkQueen(Dt); } else if (Like() == Manta) { ThinkManta(Dt); } else if (Like() == Scorpion) { ThinkScorpion(Dt); } else { ThinkSalamander(Dt); }
}

void AEyeBeast::ThinkWorm(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* T = Prey.Get();
	FVector L = GetActorLocation();
	// SENTE I PASSI: chi corre, guida o spara. Fermo (o accovacciato, piano) non ti trova, e va dove ti ha sentito l'ultima volta
	Quiet += Dt;
	if (T)
	{
		const float V = T->GetDriving() ? 1000.f : (float)T->GetVelocity().Size2D();
		if (V > 330.f || State != Walk) { Heard = T->GetActorLocation(); Quiet = 0.f; }
	}
	switch (State)
	{
	case Walk:
	{
		if (!T) { break; }
		FVector Goal = Heard;
		const float D = FVector::Dist2D(L, Heard);
		if (MoveCool > 0.f || D < 2600.f) { Goal = Heard + FRotator(0.f, Clock * 14.f + NetId * 70.f, 0.f).Vector() * 4600.f; }   // ti gira attorno
		const FVector To = (Goal - L).GetSafeNormal2D();
		if (!To.IsNearlyZero()) { Heading = FMath::FixedTurn(Heading, To.Rotation().Yaw, 80.f * Dt); }
		L += FRotator(0.f, Heading, 0.f).Vector() * Specs[Kind].Speed * (D > 9000.f ? 1.8f : 1.f) * Dt;
		L.Z = W->GroundZ(L);
		SetActorLocation(L);
		Phase += Dt;
		if (Quiet > 5.f) { MoveCool = FMath::Max(MoveCool, 2.f); if (Quiet > 16.f) { Quiet = 0.f; Heard += FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 5000.f; } break; }
		if (MoveCool <= 0.f && D > 2600.f && D < 7000.f)
		{
			LastMove = LastMove == 1 ? 2 : 1;
			if (FMath::FRand() < 0.25f) { LastMove = 3 - LastMove; }
			Aim = Heard;
			Aim.Z = W->GroundZ(Aim);
			Go(Warn);
		}
		break;
	}
	case Warn: if (StateT > 1.7f) { Go(LastMove == 1 ? MoveA : MoveB); } break;
	case MoveA:
		if (HeadS > CurveL.Last() * 0.5f && OnCurve(HeadS - 7000.f).Z < Aim.Z - 1500.f && OnCurve(HeadS).Z < Aim.Z - 1500.f)
		{
			SetActorLocation(Aim);
			MoveCool = Specs[Kind].Gap;
			Go(Walk);
		}
		break;
	case MoveB:
		if (T) { const FVector A = T->GetActorLocation() + T->GetVelocity() * 0.4f; Aim = FMath::VInterpConstantTo(Aim, FVector(A.X, A.Y, T->GetActorLocation().Z), Dt, 2500.f); }
		if (StateT > 12.4f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	default: break;
	}
}

void AEyeBeast::ThinkLeviathan(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* T = Prey.Get();
	FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : L;
	switch (State)
	{
	case Walk:
	{
		if (!T) { break; }
		// gira nell'acqua piu' vicina a te (sotto le isole ci passa): lontano dalla riva sei al sicuro
		Quiet -= Dt;
		if (Quiet <= 0.f)
		{
			Quiet = 1.2f;
			const FVector P = At + FRotator(0.f, Clock * 14.f + NetId * 70.f, 0.f).Vector() * 4200.f;
			float Best = 1.0e9f;
			for (int32 i = 0; i < 30; ++i)
			{
				const FVector Q = At + FRotator(0.f, i * 137.5f, 0.f).Vector() * (2400.f + i * 210.f);
				const float D = FVector::Dist2D(Q, P);
				if (D < Best && Sea(W, Q)) { Best = D; Heard = Q; }
			}
		}
		const float Go2 = FVector::Dist2D(L, Heard), D = FVector::Dist2D(L, At);
		if (Go2 > 250.f)
		{
			Heading = FMath::FixedTurn(Heading, (Heard - L).Rotation().Yaw, 110.f * Dt);
			L += FRotator(0.f, Heading, 0.f).Vector() * FMath::Min(Go2 * 2.f, Specs[Kind].Speed * (Go2 > 9000.f ? 2.f : 1.f)) * Dt;
		}
		L.Z = SeaZ;
		SetActorLocation(L);
		Phase += Dt;
		if (MoveCool <= 0.f && D > 1700.f && D < 8000.f && Sea(W, L))
		{
			// il salto: gli serve altra acqua oltre a te. Senno' si alza e usa il getto
			const FVector Dir = (At - L).GetSafeNormal2D();
			FVector Land = FVector::ZeroVector;
			for (float Far = 0.f; Far < 4500.f && Land.IsZero(); Far += 700.f) { const FVector Q = At + Dir * Far; if (Sea(W, Q)) { Land = Q; } }
			LastMove = !Land.IsZero() && FVector::Dist2D(L, Land) < 9000.f && (LastMove != 1 || FMath::FRand() < 0.25f) ? 1 : 2;
			Aim = LastMove == 1 ? Land : At;
			Aim.Z = LastMove == 1 ? SeaZ : At.Z;
			Go(Warn);
		}
		break;
	}
	case Warn: if (StateT > 1.7f) { Go(LastMove == 1 ? MoveA : MoveB); } break;
	case MoveA:
		if (HeadS > CurveL.Last() * 0.5f && OnCurve(HeadS - 7000.f).Z < Aim.Z - 1500.f && OnCurve(HeadS).Z < Aim.Z - 1500.f) { SetActorLocation(Aim); MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveB:
		if (T) { Aim = FMath::VInterpConstantTo(Aim, At, Dt, StateT < 2.8f || (StateT > 6.f && StateT < 7.f) ? 4000.f : 600.f); }
		if (StateT > 12.4f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	default: break;
	}
}

void AEyeBeast::ThinkQueen(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* T = Prey.Get();
	const FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : Aim;
	const float D = FVector::Dist2D(At, L), Yaw = (At - L).Rotation().Yaw, Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, Yaw));
	float Want = 0.f;
	switch (State)
	{
	case Walk:
		if (!T) { break; }
		Aim = At;
		if (MoveCool <= 0.f && Off < 35.f)
		{
			if (D < 1900.f && At.Z - L.Z < 1200.f && !(Parts[5].bGone && Parts[7].bGone)) { Go(MoveA); break; }
			if (D > 1500.f && D < 9500.f)
			{
				const FVector Land(At.X, At.Y, W->GroundZ(At));
				const bool bLeap = LastMove != 3 && D < 6500.f && FMath::Abs(Land.Z - L.Z) < 1200.f && Clear(W, Land, Land.Z);
				LastMove = bLeap ? 3 : 2;
				Go(bLeap ? MoveC : MoveB);
				break;
			}
		}
		if (D > 1400.f || Off > 30.f) { Want = 1.f; Stride(Dt, Yaw, Specs[Kind].Speed * Gait * (Off > 70.f ? 0.4f : 1.f), 85.f, false); }
		break;
	case MoveA:
		Heading = FMath::FixedTurn(Heading, Yaw, 45.f * Dt);
		if (StateT > 2.6f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveB:
		if (T) { Aim = At + T->GetVelocity() * 0.5f; Heading = FMath::FixedTurn(Heading, Yaw, 40.f * Dt); }
		if (StateT > 3.6f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveC:
		if (StateT < 0.9f)
		{
			if (T) { const FVector A = At + T->GetVelocity() * 0.5f; Aim = FVector(A.X, A.Y, W->GroundZ(A)); if (FMath::Abs(Aim.Z - L.Z) > 1500.f) { Aim = L + (Aim - L).GetSafeNormal2D() * 600.f; Aim.Z = W->GroundZ(Aim); } }
			Heading = FMath::FixedTurn(Heading, Yaw, 90.f * Dt);
			JumpFrom = L;
		}
		else if (StateT < 2.05f)
		{
			const float u = FMath::Clamp((StateT - 0.9f) / 1.1f, 0.f, 1.f);
			SetActorLocation(FMath::Lerp(JumpFrom, Aim, u) + FVector(0.f, 0.f, 4.f * (700.f + FVector::Dist2D(JumpFrom, Aim) * 0.18f) * u * (1.f - u)));
		}
		else { SetActorLocation(Aim); }
		if (StateT > 2.7f) { Go(Tired); }
		break;
	case Tired: if (StateT > 3.6f) { MoveCool = Specs[Kind].Gap; Go(Walk); } break;
	default: break;
	}
	Gait = FMath::Lerp(Gait, Want, EyeMotion::Blend(5.f, Dt));
	Phase += Gait * Specs[Kind].Speed / 900.f * Dt;
}

void AEyeBeast::ThinkManta(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* T = Prey.Get();
	FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : Aim;
	const FVector Dir = FRotator(0.f, Heading, 0.f).Vector();
	// quanto stare alti: sopra i palazzi e le isole qui davanti, ma non troppo sopra di te
	auto Height = [&](float Over) { return FMath::Clamp(FMath::Max3(W->GroundZ(L), W->GroundZ(L + Dir * 1600.f), W->GroundZ(L + Dir * 3200.f)) + 1300.f, At.Z + Over, At.Z + 6500.f); };
	auto Fly = [&](float WantYaw, float Speed, float Turn, float WantZ)
	{
		Heading = FMath::FixedTurn(Heading, WantYaw, Turn * Dt);
		L += FRotator(0.f, Heading, 0.f).Vector() * Speed * Dt;
		L.Z += FMath::Clamp((WantZ - L.Z) * 1.2f, -1300.f, 1300.f) * Dt;
		SetActorLocation(L);
	};
	if (IsDowned() && State != Tired) { Go(Tired); }
	switch (State)
	{
	case Walk:
	{
		if (!T) { Fly(Heading + 20.f, Specs[Kind].Speed, 20.f, Height(2600.f)); break; }
		Aim = At;
		const FVector Out = (L - At).GetSafeNormal2D();
		const FVector Goal = At + FRotator(0.f, 38.f, 0.f).RotateVector(Out.IsNearlyZero() ? FVector::ForwardVector : Out) * 4600.f;   // gira in tondo
		Fly((Goal - L).Rotation().Yaw, Specs[Kind].Speed * (bRage ? 1.2f : 1.f), 60.f, Height(2300.f));
		const float D = FVector::Dist2D(L, At);
		if (MoveCool <= 0.f && D > 2500.f && D < 9000.f)
		{
			// due picchiate e una pioggia di spore, poi si posa a riprendere fiato
			LastMove = (LastMove + 1) % 4;
			Go(LastMove == 0 ? Tired : (LastMove == 2 ? MoveB : MoveA));
		}
		break;
	}
	case MoveA:
		if (StateT < 1.f)
		{
			if (T && StateT < 0.85f) { Aim = At + T->GetVelocity() * 0.6f; Aim.Z = At.Z; }
			Fly((Aim - L).Rotation().Yaw, 350.f, 150.f, L.Z + 200.f);
			JumpFrom = L;
			break;
		}
		{
			// giu' lungo una parabola fino a te, e di nuovo su dall'altra parte
			const float u = (StateT - 1.f) / 2.9f;
			const FVector D = (Aim - JumpFrom).GetSafeNormal2D();
			const float Far = FMath::Max(1500.f, (float)FVector::Dist2D(Aim, JumpFrom));
			FVector Q = JumpFrom + D * (Far * 2.f * u);
			const float Low = FMath::Max((float)Aim.Z, W->GroundZ(Aim)) + 330.f;
			Q.Z = FMath::Lerp(JumpFrom.Z, (double)Low, FMath::Clamp(4.f * u * (1.f - u), 0.f, 1.f));
			// un palazzo in mezzo: lo sfonda
			SmashCool -= Dt;
			const FVector Step = (Q - L).GetSafeNormal();
			FIntVector V; FVector Hit, N; float Hd = 0.f;
			if (SmashCool <= 0.f && u < 0.9f && W->Raycast(Q, Step, 900.f, V, Hit, N, Hd) && Hit.Z > Low - 100.f) { SmashCool = 0.3f; Boom(Hit, 520.f, 12.f); }
			Heading = D.Rotation().Yaw;
			SetActorLocation(Q);
			if (u >= 1.f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		}
		break;
	case MoveB:
		Aim = At;
		Fly((At - L).Rotation().Yaw, FVector::Dist2D(L, At) > 500.f ? 2600.f : 1500.f, 70.f, Height(1900.f));
		if (StateT > 5.2f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case Tired:
	{
		// si posa; senza un'ala ci resta, e morde chi si avvicina al muso
		const float G = W->GroundZ(L) + MantaFeet;
		L.Z = StateT < 1.5f || IsDowned() ? FMath::Max((double)G, L.Z - FMath::Max(900.0, (L.Z - G) / FMath::Max(0.1f, 1.5f - StateT)) * Dt) : (double)G;
		L += Dir * (StateT < 1.2f ? 700.f * (1.2f - StateT) : 0.f) * Dt;
		SetActorLocation(L);
		if (T && StateT > 1.5f) { Heading = FMath::FixedTurn(Heading, (At - L).Rotation().Yaw, (IsDowned() ? 30.f : 12.f) * Dt); Aim = At; }
		if (IsDowned())
		{
			NoiseT -= Dt;
			if (NoiseT <= 0.f && StateT > 2.f) { NoiseT = 1.3f; Touched.Reset(); Touch(L + FRotator(0.f, Heading, 0.f).Vector() * 900.f - FVector(0.f, 0.f, 250.f), 620.f, 18.f); }
		}
		else if (StateT > 8.f) { MoveCool = 2.f; Go(Walk); }
		break;
	}
	default: Fly(Heading, 900.f, 0.f, Height(2300.f)); break;
	}
}

void AEyeBeast::ThinkScorpion(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* T = Prey.Get();
	const FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : Aim;
	const float D = FVector::Dist2D(At, L), Yaw = (At - L).Rotation().Yaw, Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, Yaw));
	constexpr float Deep = 2300.f;
	float Want = 0.f;
	switch (State)
	{
	case Walk:
		if (!T) { break; }
		Aim = At;
		if (MoveCool <= 0.f && Off < 35.f)
		{
			if (D < 2000.f && At.Z - L.Z < 1200.f) { Go(MoveA); break; }
			if (D > 1500.f && D < 9000.f)
			{
				const FVector Land(At.X, At.Y, W->GroundZ(At));
				const bool bDig = LastMove != 3 && FMath::Abs(Land.Z - L.Z) < 1200.f && Clear(W, Land, Land.Z);
				// senza il pungiglione non puo' piu' sparare la luce
				if (!bDig && Parts[12].bGone) { LastMove = 2; MoveCool = 1.f; break; }
				LastMove = bDig ? 3 : 2;
				Go(bDig ? MoveC : MoveB);
				break;
			}
		}
		if (D > 1500.f || Off > 30.f) { Want = 1.f; Stride(Dt, Yaw, Specs[Kind].Speed * Gait * (Off > 70.f ? 0.4f : 1.f), 80.f, false); }
		break;
	case MoveA:
		Heading = FMath::FixedTurn(Heading, Yaw, 42.f * Dt);
		if (StateT > 2.7f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveB:
		if (T) { Aim = StateT < 0.8f ? At : FMath::VInterpConstantTo(Aim, At, Dt, 430.f); }   // piu' lento di chi corre
		Heading = FMath::FixedTurn(Heading, (Aim - L).Rotation().Yaw, 26.f * Dt);
		if (StateT > 4.4f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveC:
		if (PrevT < 0.f || StateT < 0.1f) { JumpFrom = L; }
		if (StateT < 1.f) { SetActorLocation(JumpFrom - FVector(0.f, 0.f, Deep * EyeMotion::Ease(StateT))); }
		else if (StateT < 2.2f)
		{
			// sotto terra: ti segue fino a mezzo secondo prima di uscire
			if (T && StateT < 1.7f) { Aim = FVector(At.X, At.Y, W->GroundZ(At)); if (FVector::Dist2D(JumpFrom, Aim) > 9500.f || FMath::Abs(Aim.Z - JumpFrom.Z) > 1800.f) { Aim = JumpFrom; } }
			const FVector Q = FMath::Lerp(FVector(L.X, L.Y, 0.f), FVector(Aim.X, Aim.Y, 0.f), EyeMotion::Blend(5.f, Dt));
			SetActorLocation(FVector(Q.X, Q.Y, Aim.Z - Deep));
		}
		else { SetActorLocation(Aim - FVector(0.f, 0.f, Deep * (1.f - EyeMotion::Ease((StateT - 2.2f) / 0.28f)))); }
		if (StateT > 3.3f) { SetActorLocation(Aim); Go(Tired); }
		break;
	case Tired: if (StateT > 4.f) { MoveCool = Specs[Kind].Gap; Go(Walk); } break;
	default: break;
	}
	Gait = FMath::Lerp(Gait, Want, EyeMotion::Blend(5.f, Dt));
	Phase += Gait * Specs[Kind].Speed / 900.f * Dt;
}

AEyeBeast* AEyeBeast::WakeLair(UWorld* World, const FVector& Near, const FVector& Look, uint8 InKind)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(World);
	FVector At;
	if (!W || !FindPlace(W, InKind, Near, 300.f, 110.f, 60, At)) { return nullptr; }
	return SpawnAt(World, At, (Look - At).Rotation().Yaw, InKind);
}

bool AEyeBeast::FindPlace(const AEyeVoxelWorld* W, uint8 K, const FVector& Near, float From, float Step, int32 N, FVector& Out)
{
	for (int32 i = 0; i < N; ++i)
	{
		FVector Q = Near + FRotator(0.f, i * 137.5f, 0.f).Vector() * (From + i * Step);
		if (K == Leviathan) { if (Sea(W, Q)) { Q.Z = SeaZ; Out = Q; return true; } continue; }
		if (!W->IsGeneratedAt(Q)) { continue; }
		Q.Z = W->GroundZ(Q);
		if (K == Worm || (Q.Z > SeaZ && Clear(W, Q, Q.Z))) { Out = Q; return true; }
	}
	return false;
}

void AEyeBeast::ThinkYeti(float Dt)
{
	AEyeSurvivor* T = Prey.Get();
	const FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : Aim;
	const float D = FVector::Dist2D(At, L), Yaw = (At - L).Rotation().Yaw;
	const bool bArm = !Parts[5].bGone || !Parts[9].bGone, bRight = !Parts[6].bGone;
	float Want = 0.f;
	if (Like() == Guardian && State == MoveB)
	{
		// il raggio dell'occhio ti insegue piano: mettiti dietro un muro spesso o corri; poi resta accecato
		if (T) { Aim = StateT < 0.9f ? At : FMath::VInterpConstantTo(Aim, At, Dt, 560.f); }
		Heading = FMath::FixedTurn(Heading, (Aim - L).Rotation().Yaw, 45.f * Dt);
		if (StateT > 4.4f) { MoveCool = 1.f; Go(Tired); }
	}
	else if (Like() == Guardian && State == MoveC)
	{
		// le radici: tre volte sotto i tuoi piedi. La terra trema un attimo prima: spostati
		const float U = StateT < 1.f ? 0.f : FMath::Frac(StateT - 0.7f);
		if (T && StateT < 3.1f && U < 0.3f) { Aim = At + T->GetVelocity() * 0.35f; Aim.Z = AEyeVoxelWorld::Get(this)->GroundZ(Aim); }
		if (StateT > 4.6f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
	}
	else switch (State)
	{
	case Walk:
	{
		if (!T) { break; }
		Aim = At;
		const float Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, Yaw));
		const bool bHigh = At.Z - L.Z > 2200.f;
		if (MoveCool <= 0.f && Off < 25.f)
		{
			if (D < 1900.f && !bHigh && bArm) { Go(MoveA); break; }
			if (D > 1500.f && D < 11000.f)
			{
				LastMove = LastMove == 2 ? 3 : 2;
				if (bHigh || D > 6500.f) { LastMove = 2; }
				if (!bRight && Like() == Yeti) { LastMove = 3; }
				if (Like() == Guardian) { Go(LastMove == 2 ? MoveB : MoveC); break; }
				if (LastMove == 2 || D < 6500.f) { Go(LastMove == 2 ? MoveB : MoveC); break; }
			}
		}
		if (D > 1300.f) { Want = 1.f; Stride(Dt, Yaw, Specs[Kind].Speed * Gait, 55.f, false); }
		else { Heading = FMath::FixedTurn(Heading, Yaw, 55.f * Dt); }
		break;
	}
	case MoveA: if (StateT > 2.6f) { MoveCool = Specs[Kind].Gap; Go(Walk); } break;
	case MoveB:
		if (StateT < 1.35f && T)
		{
			Heading = FMath::FixedTurn(Heading, Yaw, 70.f * Dt);
			Aim = At + T->GetVelocity() * 0.45f;
		}
		if (StateT > 2.5f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case MoveC:
		if (StateT < 1.f) { Heading = FMath::FixedTurn(Heading, Yaw, 90.f * Dt); Aim = At; break; }
		Want = 1.f;
		// corre dritto: scansati; se sbatte in un palazzo resta stordito col cuore scoperto
		if (!Stride(Dt, Yaw, 2100.f * Gait, 14.f, true)) { MoveCool = 1.f; Go(Tired); break; }
		Touch(GetActorLocation() + FRotator(0.f, Heading, 0.f).Vector() * 350.f + FVector(0.f, 0.f, 350.f), 720.f, 32.f);
		if (StateT > 4.2f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case Tired: if (StateT > 5.f) { Go(Walk); } break;
	default: break;
	}
	Gait = FMath::Lerp(Gait, Want, EyeMotion::Blend(3.5f, Dt));
	Phase += Gait * (State == MoveC ? 2100.f / 1900.f : Specs[Kind].Speed / 1150.f) * Dt;
}

void AEyeBeast::ThinkSalamander(float Dt)
{
	AEyeSurvivor* T = Prey.Get();
	const FVector L = GetActorLocation();
	const FVector At = T ? T->GetActorLocation() : Aim;
	const float D = FVector::Dist2D(At, L), Yaw = (At - L).Rotation().Yaw, Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, Yaw));
	float Want = 0.f;
	switch (State)
	{
	case Walk:
		if (!T) { break; }
		Aim = At;
		if (MoveCool <= 0.f)
		{
			if (D < 2300.f && Off > 65.f && !Parts[5].bGone) { Go(MoveB); break; }
			if (D < (Like() == Hound ? 6500.f : 3200.f) && Off < 30.f && At.Z - L.Z < 1500.f && !(Like() == Hound && LastMove == 0 && D > 2600.f)) { Go(MoveA); break; }
			if (D > 3000.f && D < 10000.f && Off < 40.f && LastMove != 3) { LastMove = 3; Go(MoveC); break; }
			if (D < 3200.f) { LastMove = 0; }
		}
		if (D > 1700.f || Off > 30.f) { Want = 1.f; Stride(Dt, Yaw, Specs[Kind].Speed * Gait * (Off > 70.f ? 0.45f : 1.f), 75.f, false); }
		break;
	case MoveA:
		LastMove = 0;
		// il fuoco ti insegue piano: corri di lato, o mettiti dietro un muro
		if (T) { Aim = StateT < 0.6f ? At : FMath::VInterpConstantTo(Aim, At, Dt, Like() == Hound ? 430.f : 520.f); }
		Heading = FMath::FixedTurn(Heading, (Aim - L).Rotation().Yaw, 28.f * Dt);
		if (StateT > 4.f) { Go(Tired); }
		break;
	case MoveB: if (StateT > 2.f) { MoveCool = Specs[Kind].Gap; Go(Walk); } break;
	case MoveC:
		if (T) { Aim = At + T->GetVelocity() * 0.4f; Heading = FMath::FixedTurn(Heading, Yaw, 40.f * Dt); }
		if (StateT > 3.f) { MoveCool = Specs[Kind].Gap; Go(Walk); }
		break;
	case Tired: if (StateT > 3.8f) { MoveCool = Specs[Kind].Gap; Go(Walk); } break;
	default: break;
	}
	Gait = FMath::Lerp(Gait, Want, EyeMotion::Blend(4.f, Dt));
	Phase += Gait * Specs[Kind].Speed / 950.f * Dt;
}

// ---------------------------------------------------------------------------
// LE MOSSE: quello che si vede e si sente per tutti; i danni li fa solo chi ospita (Boom, Touch)
// ---------------------------------------------------------------------------
void AEyeBeast::Act(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const FVector L = GetActorLocation();
	const FVector Fw = FRotator(0.f, Heading, 0.f).Vector();
	auto Mouth = [&](int32 I, const FVector& At) { return Parts[I].Pivot->GetComponentTransform().TransformPosition(At); };
	if (State == Roar && Beat(0.25f)) { Cry(0.8f); AEyeSurvivor::Shake(this, L, 0.9f, 9000.f); }
	if (Rig() == Worm)
	{
		if (State == Walk || State == Warn)
		{
			// la sabbia si gonfia dove passa
			const float Rate = State == Warn ? 26.f : 12.f;
			if (FMath::FRand() < Dt * Rate) { Dust(L + FVector(FMath::FRandRange(-260.f, 260.f), FMath::FRandRange(-260.f, 260.f), 40.f), State == Warn ? 2 : 1, 190.f); }
			if (State == Warn && LastMove != 2 && FMath::FRand() < Dt * 8.f) { Dust(Aim + FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f), 30.f), 1, 120.f); }
			NoiseT -= Dt;
			if (NoiseT <= 0.f)
			{
				NoiseT = State == Warn ? 0.3f : 0.9f;
				AEyeSurvivor::Shake(this, L, State == Warn ? 0.45f : 0.22f, 5500.f);
				if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), L, State == Warn ? 0.6f : 0.35f, 0.35f, 12000.f); }
			}
			return;
		}
		if (State == MoveA)
		{
			HeadS = CurveL[2] - 900.f + StateT * WormSpeed;
			const FVector H = OnCurve(HeadS);
			if (Like() == Leviathan && FX && (Beat(0.27f))) { FX->Debris(L, DustCol[Kind], 60, FVector(0.f, 0.f, 2200.f), 900.f, 60.f); }
			if (Beat(0.27f)) { if (Sfx && Like() == Leviathan) { Sfx->PlayFar(TEXT("splash"), L, 1.f, 0.35f, 20000.f); } Boom(L, 520.f, 26.f); Dust(L, 14, 420.f); Cry(1.f); AEyeSurvivor::Shake(this, L, 1.f, 9000.f); }
			if (H.Z < Aim.Z + 150.f && HeadS > CurveL.Last() * 0.3f && !bSlammed && StateT > 1.f) { bSlammed = true; if (FX && Like() == Leviathan) { FX->Debris(Aim, DustCol[Kind], 60, FVector(0.f, 0.f, 2400.f), 1000.f, 60.f); } if (Sfx && Like() == Leviathan) { Sfx->PlayFar(TEXT("splash"), Aim, 1.f, 0.3f, 20000.f); } Boom(Aim, 560.f, 55.f); Dust(Aim, 16, 460.f); AEyeSurvivor::Shake(this, Aim, 1.f, 9000.f); }
			if (H.Z > L.Z - 200.f || HeadS < CurveL.Last() * 0.3f) { Touch(H, 620.f, 30.f); }
			if (bSlammed && FMath::FRand() < Dt * 14.f) { Dust(Aim, 2, 260.f); }
			return;
		}
		if (State == MoveB)
		{
			bSlammed = false;
			WormCurve();
			const float Rise = EyeMotion::Ease(StateT / 1.5f) * (1.f - EyeMotion::Ease((StateT - 10.6f) / 1.7f));
			HeadS = FMath::Lerp(CurveL[2] - 900.f, CurveL.Last(), Rise);
			if (Beat(0.3f)) { Boom(L, 520.f, 26.f); Dust(L, 14, 420.f); Cry(0.9f); AEyeSurvivor::Shake(this, L, 1.f, 9000.f); }
			if (Like() == Leviathan)
			{
				// il getto: due volte tre secondi, dalla gola
				const FVector M = Mouth(0, FVector(700.f, 0.f, -120.f));
				if (Beat(2.2f) || Beat(6.3f)) { Cry(1.3f); RayAt = FVector::ZeroVector; }
				const bool bCharge = (StateT > 2.2f && StateT < 3.f) || (StateT > 6.3f && StateT < 7.1f);
				if (bCharge && FX && FMath::FRand() < Dt * 26.f) { FX->Flash(M, FLinearColor(0.2f, 0.9f, 1.f), 18.f, 2400.f, 0.12f); FX->Sparks(M, FVector::UpVector, 5, FLinearColor(0.5f, 0.95f, 1.f), 700.f); }
				if ((StateT > 3.f && StateT < 5.8f) || (StateT > 7.1f && StateT < 10.f)) { Ray(M, 150.f, 5.f, FLinearColor(0.25f, 0.85f, 1.f), Dt); }
				return;
			}
			static const float When[4] = { 3.f, 5.2f, 7.4f, 9.2f };
			for (const float At : When)
			{
				if (StateT > At - 0.7f && StateT < At && FX && FMath::FRand() < Dt * 24.f) { FX->Flash(Mouth(0, FVector(560.f, 0.f, Like() == Boneworm ? -200.f : 0.f)), Kind == Boneworm ? FLinearColor(0.7f, 1.f, 0.25f) : FLinearColor(1.f, 0.5f, 0.1f), 16.f, 2200.f, 0.12f); }
				if (Beat(At)) { const FVector M = Mouth(0, FVector(700.f, 0.f, Like() == Boneworm ? -180.f : 0.f)); const float Far = FVector::Dist(M, Aim); Throw(M, Aim, FMath::Clamp(Far / 3600.f, 0.9f, 2.6f), Far * 0.08f); Cry(1.5f, 0.8f); }
			}
			return;
		}
		if (State == Dead)
		{
			WormCurve();
			HeadS = FMath::Min(CurveL.Last(), FMath::Max(HeadS, CurveL[2] + 3200.f) + Dt * 4000.f);
			if (Beat(1.65f)) { const FVector D = (Aim - L).GetSafeNormal2D(); for (int32 i = 1; i < 5; ++i) { Dust(L + D * (1050.f * i), 8, 420.f); } AEyeSurvivor::Shake(this, L, 1.f, 14000.f); if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), L, 1.f, 0.4f, 60000.f); } }
		}
		return;
	}
	if (Rig() == Yeti)
	{
		if (State == Warn || (Like() == Yeti && State == MoveC && Beat(0.05f))) { Cry(1.1f); }
		if (State == MoveA)
		{
			if (Beat(0.1f)) { Cry(1.3f, 0.8f); }
			if (Beat(1.12f))
			{
				const FVector At = L + Fw * 1150.f;
				Boom(FVector(At.X, At.Y, W->GroundZ(At) + 60.f), 560.f, 60.f);
				Touch(At, 520.f, 22.f);
				Dust(At, 12, 300.f);
				AEyeSurvivor::Shake(this, At, 1.f, 7000.f);
			}
			// la crepa di ghiaccio che corre in avanti
			for (int32 k = 0; k < 4; ++k)
			{
				if (!Beat(1.3f + k * 0.16f)) { continue; }
				const FVector At = L + Fw * (1900.f + k * 620.f);
				const FVector G(At.X, At.Y, W->GroundZ(At) + 40.f);
				if (FX) { FX->Debris(G, Like() == Yeti ? FLinearColor(0.65f, 0.88f, 1.f) : FLinearColor(0.2f, 0.32f, 0.08f), 26, FVector(0.f, 0.f, 1300.f), 420.f, 55.f); FX->Smoke(G, 3, 220.f, DustCol[Kind], 2.f, 120.f); }
				if (Sfx) { Sfx->Play(Like() == Yeti ? TEXT("glass_hit") : TEXT("stomp"), G, 1.f, 0.4f, 9000.f); }
				Touch(G, 420.f, 18.f);
			}
		}
		else if (Like() == Guardian && State == MoveB)
		{
			const FVector M = Mouth(2, FVector(330.f, 0.f, 110.f));
			const FLinearColor Green(0.3f, 1.f, 0.35f);
			if (Beat(0.05f)) { Cry(1.2f); RayAt = FVector::ZeroVector; }
			if (StateT < 1.1f) { if (FX && FMath::FRand() < Dt * 28.f) { FX->Flash(M, Green, 20.f, 2600.f, 0.12f); FX->Sparks(M, Fw, 4, Green, 600.f); } }
			else if (StateT < 4.1f) { Ray(M, 95.f, 5.f, Green, Dt); }
		}
		else if (Like() == Guardian && State == MoveC)
		{
			if (Beat(0.05f)) { Cry(0.9f); }
			if (Beat(0.92f)) { Dust(L + Fw * 1100.f, 10, 300.f); AEyeSurvivor::Shake(this, L, 0.9f, 7000.f); if (Sfx) { Sfx->PlayFar(TEXT("stomp"), L, 1.f, 0.45f, 16000.f); } }
			// la terra trema dove usciranno, poi la gabbia di radici
			if (StateT > 1.f && StateT < 3.7f && FMath::Frac(StateT - 0.7f) > 0.3f && FMath::FRand() < Dt * 22.f) { Dust(Aim + FVector(FMath::FRandRange(-330.f, 330.f), FMath::FRandRange(-330.f, 330.f), 20.f), 1, 90.f); }
			for (int32 k = 0; k < 3; ++k)
			{
				if (!Beat(1.7f + k)) { continue; }
				const FVector G = Aim + FVector(0.f, 0.f, 40.f);
				if (FX)
				{
					for (int32 i = 0; i < 7; ++i)
					{
						const FVector Q = G + FRotator(0.f, i * 51.4f, 0.f).Vector() * (i ? 300.f : 0.f);
						// una radice: un palo scuro piegato verso il centro, che resta un attimo e rientra
						const FVector Tip = Q + FVector((G.X - Q.X) * 0.5f, (G.Y - Q.Y) * 0.5f, i ? 560.f : 780.f);
						FEyeParticle P;
						P.Pos = (Q + Tip) * 0.5f;
						P.Vel = FVector::ZeroVector;
						P.Size = FVector((Tip - Q).Size(), 75.f, 75.f);
						P.Rot = FRotationMatrix::MakeFromX((Tip - Q).GetSafeNormal()).ToQuat();
						P.Life = P.MaxLife = 1.f;
						P.Gravity = 0.f;
						P.Color = FLinearColor(0.16f, 0.085f, 0.04f);
						P.Emissive = 0.f;
						P.Flags = EyeFX::Shrink;
						FX->Spawn(P, false);
					}
					FX->Debris(G, FLinearColor(0.2f, 0.12f, 0.05f), 34, FVector(0.f, 0.f, 1400.f), 600.f, 50.f);
				}
				if (Sfx) { Sfx->PlayFar(TEXT("stomp"), G, 1.f, 0.7f, 12000.f); }
				AEyeSurvivor::Shake(this, G, 0.7f, 3500.f);
				Touched.Reset();
				Touch(G, 440.f, 30.f);
			}
		}
		else if (State == MoveB)
		{
			if (Beat(0.6f)) { const FVector At = Mouth(6, FVector(20.f, 0.f, -560.f)); Dust(FVector(At.X, At.Y, L.Z), 8, 220.f); AEyeSurvivor::Shake(this, L, 0.5f, 5000.f); }
			if (Beat(1.5f)) { const FVector H = Mouth(6, FVector(60.f, 0.f, -700.f)); const float Far = FVector::Dist(H, Aim); Throw(H, Aim, FMath::Clamp(Far / 4200.f, 0.8f, 2.4f), Far * 0.1f); Cry(1.4f, 0.8f); }
		}
	}
	else if (Like() == Manta)
	{
		const float Under = L.Z - W->GroundZ(L);
		if (State == MoveA)
		{
			if (Beat(0.05f)) { Cry(1.1f); }
			if (Beat(1.f) && Sfx) { Sfx->PlayFar(TEXT("swing"), L, 1.f, 0.25f, 30000.f); }
			if (StateT > 1.6f && StateT < 3.4f) { Touch(L - FVector(0.f, 0.f, 200.f), 900.f, 30.f); }
			if (Under < 900.f && FMath::FRand() < Dt * 30.f) { Dust(L - FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-600.f, 600.f), Under - 30.f), 2, 220.f); }
			if (Beat(2.45f)) { AEyeSurvivor::Shake(this, L, 1.f, 5000.f); }
		}
		else if (State == MoveB)
		{
			if (Beat(0.1f)) { Cry(1.4f, 0.8f); }
			for (int32 k = 0; k < 8; ++k)
			{
				if (!Beat(0.9f + k * 0.5f)) { continue; }
				const FVector M = Mouth(0, FVector(40.f, 0.f, -330.f));
				FVector To = M + Fw * 700.f + FVector::CrossProduct(FVector::UpVector, Fw) * ((k % 3 - 1) * 420.f);
				To.Z = FMath::Max((double)W->GroundZ(To), Aim.Z - 600.f) - 100.f;
				Throw(M, To, FMath::Clamp(FMath::Sqrt(FMath::Max(200.f, float(M.Z - To.Z)) / 700.f), 0.6f, 2.4f), 0.f);
			}
		}
		else if (State == Tired)
		{
			if (Beat(1.5f)) { Dust(L - FVector(0.f, 0.f, MantaFeet), 12, 320.f); AEyeSurvivor::Shake(this, L, 0.8f, 6000.f); if (Sfx) { Sfx->PlayFar(TEXT("stomp"), L, 1.f, 0.5f, 16000.f); } Cry(0.7f, 0.7f); }
		}
		if (State != Dead && FX && FMath::FRand() < Dt * 8.f) { FX->LightShards(Mouth(0, FVector(40.f, 0.f, -280.f)), 1, Kind == Fallen ? FLinearColor(0.55f, 0.8f, 1.f) : FLinearColor(0.95f, 0.3f, 1.f), 120.f); }
	}
	else if (Like() == Queen)
	{
		if (State == MoveA)
		{
			if (Beat(0.1f)) { Cry(1.4f, 0.8f); }
			const FVector Side = FVector::CrossProduct(FVector::UpVector, Fw);
			const float When[3] = { 0.84f, 1.29f, 1.86f };
			for (int32 k = 0; k < 3; ++k)
			{
				if (!Beat(When[k]) || (k < 2 && Parts[5 + k * 2].bGone)) { continue; }
				FVector At = L + Fw * 1250.f + Side * (k == 0 ? 220.f : (k == 1 ? -220.f : 0.f));
				At.Z = W->GroundZ(At) + 60.f;
				Touched.Reset();
				Touch(At, k == 2 ? 620.f : 500.f, 26.f);
				Boom(At, 260.f, 6.f);
				Dust(At, 7, 200.f);
				AEyeSurvivor::Shake(this, At, 0.7f, 5000.f);
				if (Sfx) { Sfx->PlayFar(TEXT("swing"), At, 1.f, 0.55f, 12000.f); }
			}
		}
		else if (State == MoveB)
		{
			if (Beat(0.1f)) { Cry(1.1f); }
			for (int32 k = 0; k < 5; ++k)
			{
				if (!Beat(1.f + k * 0.4f)) { continue; }
				// a ventaglio attorno a te, sempre uguale per tutti
				const FVector M = Mouth(2, FVector(400.f, 0.f, -40.f));
				const FVector At = Aim + (k == 0 ? FVector::ZeroVector : FRotator(0.f, k * 90.f + 45.f, 0.f).Vector() * 620.f);
				const float Far = FVector::Dist(M, At);
				Throw(M, At, FMath::Clamp(Far / 3200.f, 0.9f, 2.4f), 500.f + Far * 0.2f);
				if (Sfx) { Sfx->PlayFar(TEXT("arm_sputa_acido"), M, 1.f, 0.55f, 14000.f); }
			}
		}
		else if (State == MoveC)
		{
			if (Beat(0.1f)) { Cry(0.9f); }
			if (Beat(0.92f)) { Dust(L, 9, 300.f); }
			if (Beat(2.02f))
			{
				Touched.Reset();
				Touch(Aim + FVector(0.f, 0.f, 80.f), 1150.f, 34.f);
				for (int32 i = 0; i < 8; ++i) { Dust(Aim + FRotator(0.f, i * 45.f, 0.f).Vector() * 850.f, 3, 240.f); }
				AEyeSurvivor::Shake(this, Aim, 1.f, 8000.f);
				if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), Aim, 1.f, 0.5f, 20000.f); }
			}
		}
	}
	else if (Like() == Scorpion) { ActScorpion(Dt); }
	else
	{
		if ((State == MoveA || State == MoveC) && Beat(0.1f)) { Cry(1.f); }
		if (Like() == Hound && State == MoveA)
		{
			// il faro: si accende, poi brucia quello che guarda
			const FVector M = Mouth(2, FVector(470.f, 0.f, 132.f));
			const FLinearColor Red(1.f, 0.16f, 0.05f);
			if (Beat(0.05f)) { RayAt = FVector::ZeroVector; }
			if (StateT < 0.9f) { if (FX && FMath::FRand() < Dt * 28.f) { FX->Flash(M, Red, 20.f, 2600.f, 0.12f); FX->Sparks(M, Fw, 4, Red, 600.f); } }
			else if (StateT < 3.7f) { Ray(M, 85.f, 4.5f, Red, Dt); }
		}
		else if (Like() == Hound && State == MoveC)
		{
			// le ciminiere sparano: destra, sinistra, destra
			for (int32 k = 0; k < 3; ++k)
			{
				if (!Beat(1.f + k * 0.7f)) { continue; }
				const FVector M = Mouth(0, FVector(-262.f, k % 2 ? -166.f : 166.f, 620.f));
				const float Far = FVector::Dist(M, Aim);
				Throw(M, Aim + (k ? FRotator(0.f, k * 150.f, 0.f).Vector() * 260.f : FVector::ZeroVector), FMath::Clamp(Far / 2600.f, 1.1f, 2.8f), 900.f + Far * 0.22f);
				if (FX) { FX->Flash(M, FLinearColor(1.f, 0.45f, 0.1f), 24.f, 3200.f, 0.2f); FX->Smoke(M, 6, 200.f, FLinearColor(0.1f, 0.1f, 0.1f), 2.5f, 260.f); }
				if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), M, 1.f, 0.9f, 20000.f); }
				AEyeSurvivor::Shake(this, L, 0.5f, 5000.f);
			}
		}
		else
		if (State == MoveA)
		{
			const FVector M = Mouth(2, FVector(600.f, 0.f, -40.f));
			if (StateT < 0.9f) { if (FX && FMath::FRand() < Dt * 26.f) { FX->Flash(M, FLinearColor(1.f, 0.45f, 0.08f), 14.f, 1800.f, 0.12f); } }
			else if (StateT < 3.7f)
			{
				const FVector Dir = (Aim + FVector(0.f, 0.f, 60.f) - M).GetSafeNormal();
				if (FX)
				{
					const int32 N = FMath::Clamp(FMath::RoundToInt(Dt * 150.f), 1, 6);
					for (int32 i = 0; i < N; ++i)
					{
						FEyeParticle Q;
						Q.Pos = M + FMath::VRand() * 60.f;
						Q.Vel = (Dir + FMath::VRand() * 0.13f) * FMath::FRandRange(2300.f, 3200.f);
						Q.Size = FVector(FMath::FRandRange(55.f, 120.f));
						Q.Rot = FRotator(FMath::FRandRange(0.f, 90.f), FMath::FRandRange(0.f, 90.f), 0.f).Quaternion();
						Q.Life = Q.MaxLife = FMath::FRandRange(0.8f, 1.25f);
						Q.Gravity = -150.f;
						Q.Drag = 0.5f;
						Q.Color = FLinearColor(1.f, 0.36f, 0.07f);
						Q.Heat = 0.55f;
						Q.Emissive = 0.45f;
						Q.Flags = EyeFX::Haze | EyeFX::Grow | EyeFX::Fade;
						FX->Spawn(Q, false);
						if (i % 2 == 0) { Q.Size *= 0.35f; Q.Emissive = 1.1f; Q.Heat = 0.f; Q.Flags = EyeFX::Shrink | EyeFX::Fade; FX->Spawn(Q, true); }
					}
					if (FMath::FRand() < Dt * 9.f) { FX->Flash(M + Dir * 900.f, FLinearColor(1.f, 0.4f, 0.08f), 14.f, 2600.f, 0.2f); }
				}
				NoiseT -= Dt;
				if (NoiseT <= 0.f)
				{
					NoiseT = 0.25f;
					if (Sfx) { Sfx->Play(TEXT("hit_brucia"), M, 1.f, 0.45f, 12000.f); }
					if (!bPuppet)
					{
						// il fuoco: chi sta nel cono e non ha un muro davanti
						Touched.Reset();
						EyeImpact::FScope Burn(EyeImpact::Fire, 0.3f, Dir);
						auto In = [&](const FVector& C)
						{
							const FVector To = C - M;
							const float Far = To.Size();
							if (Far > 3300.f || FVector::DotProduct(To / FMath::Max(1.f, Far), Dir) < 0.95f) { return false; }
							FIntVector V; FVector Hit, N; float Hd = 0.f;
							return !W->Raycast(M, To / Far, Far - 60.f, V, Hit, N, Hd);
						};
						for (TActorIterator<APawn> It(GetWorld()); It; ++It)
						{
							const FVector C = It->GetActorLocation() + FVector(0.f, 0.f, 90.f);
							if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(*It); S && (S->GetDriving() || S->IsDead())) { continue; }
							if (!In(C)) { continue; }
							FPointDamageEvent Ev;
							Ev.Damage = 5.f * Bite; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = Ev.HitInfo.Location = C;
							It->TakeDamage(5.f * Bite, Ev, nullptr, this);
						}
						for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && In(It->GetActorLocation() + FVector(0.f, 0.f, 120.f))) { It->TakeDamage(9.f, FDamageEvent(), nullptr, this); } }
						AEyeHorde::Blast(this, M + Dir * 1700.f, 500.f, 25.f, this);
					}
				}
			}
		}
		else if (State == MoveB && Beat(1.05f))
		{
			// la frustata: un giro intero, prende tutto intorno (salta, o stalle sotto il muso)
			Touch(L - Fw * 300.f + FVector(0.f, 0.f, 100.f), 2350.f, 28.f);
			AEyeSurvivor::Shake(this, L, 0.8f, 6000.f);
			for (int32 i = 0; i < 8; ++i) { Dust(L + FRotator(0.f, i * 45.f, 0.f).Vector() * 1700.f, 3, 240.f); }
			if (Sfx) { Sfx->PlayFar(TEXT("swing"), L, 1.f, 0.3f, 15000.f); Sfx->PlayFar(TEXT("stomp"), L, 1.f, 0.6f, 15000.f); }
		}
		else if (State == MoveC)
		{
			for (int32 k = 0; k < 3; ++k) { if (Beat(1.f + k * 0.7f)) { const FVector M = Mouth(2, FVector(640.f, 0.f, 0.f)); const float Far = FVector::Dist(M, Aim); Throw(M, Aim + FMath::VRand().GetSafeNormal2D() * (k * 160.f), FMath::Clamp(Far / 3400.f, 0.8f, 2.6f), Far * 0.16f); Cry(1.7f, 0.6f); } }
		}
		if (Like() == Hound)
		{
			// fumo dalle ciminiere; surriscaldato, sbuffa vapore
			if (State != Dead && FX && FMath::FRand() < Dt * (State == Tired ? 26.f : 9.f)) { FX->Smoke(Mouth(0, FVector(-262.f, FMath::RandBool() ? 166.f : -166.f, 620.f)), 1, State == Tired ? 210.f : 130.f, State == Tired ? FLinearColor(0.6f, 0.6f, 0.6f) : FLinearColor(0.06f, 0.06f, 0.06f), 3.f, 220.f); }
		}
		else if (State != Dead && FX && FMath::FRand() < Dt * 5.f) { FX->Smoke(Mouth(0, FVector(0.f, 0.f, 330.f)), 1, 150.f, FLinearColor(0.1f, 0.08f, 0.07f), 4.f, 160.f); }
	}
	// i passi: un tonfo ogni mezzo giro di gambe
	if (State != Dead && Gait > 0.4f && FMath::FloorToInt(Phase * 2.f) != LastStep)
	{
		LastStep = FMath::FloorToInt(Phase * 2.f);
		const float V = Rig() == Yeti ? 1.f : (Like() == Queen || Like() == Scorpion ? 0.55f : (Like() == Hound ? 0.75f : 0.4f));
		AEyeSurvivor::Shake(this, L, 0.32f * V, 4500.f);
		if (Sfx) { Sfx->PlayFar(TEXT("stomp"), L, 0.9f * V, Rig() == Yeti ? 0.6f : 0.9f, 14000.f); }
		Dust(L + FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), 20.f), 2, 150.f);
	}
	if (State == Dead && Like() != Manta && Beat(1.4f)) { Dust(L + Fw * 900.f, 14, 420.f); AEyeSurvivor::Shake(this, L, 1.f, 12000.f); if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), L, 1.f, 0.4f, 60000.f); } }
}

void AEyeBeast::ActScorpion(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const FVector L = GetActorLocation(), Fw = FRotator(0.f, Heading, 0.f).Vector(), Side = FVector::CrossProduct(FVector::UpVector, Fw);
	const FVector Tip = Parts[12].Pivot->GetComponentTransform().TransformPosition(FVector(-570.f, 0.f, 190.f));
	const FLinearColor Gold(1.f, 0.75f, 0.25f);
	if (State == MoveA)
	{
		if (Beat(0.1f)) { Cry(1.3f, 0.8f); }
		static const float When[3] = { 0.84f, 1.29f, 1.86f };
		for (int32 k = 0; k < 3; ++k)
		{
			if (!Beat(When[k]) || (k < 2 && Parts[3 + k * 2].bGone) || (k == 2 && Parts[12].bGone)) { continue; }
			FVector At = L + Fw * (k == 2 ? 900.f : 1300.f) + Side * (k == 0 ? 200.f : (k == 1 ? -200.f : 0.f));
			At.Z = W->GroundZ(At) + 60.f;
			Touched.Reset();
			Touch(At, k == 2 ? 600.f : 480.f, k == 2 ? 34.f : 22.f);
			Boom(At, k == 2 ? 340.f : 240.f, 6.f);
			Dust(At, k == 2 ? 10 : 6, 200.f);
			if (FX && k == 2) { FX->Flash(At, Gold, 26.f, 3000.f, 0.2f); FX->LightShards(At, 14, Gold, 700.f); }
			AEyeSurvivor::Shake(this, At, k == 2 ? 1.f : 0.6f, 5000.f);
			if (Sfx) { Sfx->PlayFar(k == 2 ? TEXT("stomp") : TEXT("swing"), At, 1.f, 0.6f, 12000.f); }
		}
	}
	else if (State == MoveB)
	{
		if (Beat(0.05f)) { Cry(1.1f); RayAt = FVector::ZeroVector; }
		if (StateT < 1.1f) { if (FX && FMath::FRand() < Dt * 28.f) { FX->Flash(Tip, Gold, 22.f, 2800.f, 0.12f); FX->LightShards(Tip, 2, Gold, 300.f); } }
		else if (StateT < 3.9f && !Parts[12].bGone) { Ray(Tip, 90.f, 5.f, Gold, Dt); }
	}
	else if (State == MoveC)
	{
		if (Beat(0.05f)) { Cry(0.9f); if (!bPuppet) { Boom(L + FVector(0.f, 0.f, 40.f), 420.f, 0.f); } }
		if (StateT < 1.f && FMath::FRand() < Dt * 30.f) { const FVector Q = (bPuppet ? NetPos : JumpFrom) + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 700.f; Dust(FVector(Q.X, Q.Y, W->GroundZ(Q) + 30.f), 1, 260.f); }
		if (StateT > 1.f && StateT < 2.2f && FMath::FRand() < Dt * 26.f)
		{
			// la terra si gonfia dove sta per uscire: spostati
			const FVector Q = (StateT > 1.7f ? Aim : L) + FVector(FMath::FRandRange(-380.f, 380.f), FMath::FRandRange(-380.f, 380.f), 0.f);
			Dust(FVector(Q.X, Q.Y, W->GroundZ(Q) + 30.f), 1, 170.f);
			AEyeSurvivor::Shake(this, Aim, 0.35f, 3500.f);
		}
		if (Beat(2.26f))
		{
			Touched.Reset();
			Boom(Aim + FVector(0.f, 0.f, 40.f), 480.f, 8.f);
			Touch(Aim + FVector(0.f, 0.f, 80.f), 950.f, 30.f);
			for (int32 i = 0; i < 8; ++i) { Dust(Aim + FRotator(0.f, i * 45.f, 0.f).Vector() * 750.f, 3, 260.f); }
			AEyeSurvivor::Shake(this, Aim, 1.f, 8000.f);
			if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), Aim, 1.f, 0.5f, 20000.f); }
			Cry(1.2f);
		}
	}
	if (State != Dead && FX && FMath::FRand() < Dt * 5.f) { FX->LightShards(Parts[1].Pivot->GetComponentTransform().TransformPosition(FVector(-190.f, 0.f, 340.f)), 1, Gold, 120.f); }
}

void AEyeBeast::Die()
{
	for (FRock& R : Rocks) { R.bOn = false; R.Mesh->SetVisibility(false); }
	Cry(0.7f);
	UE_LOG(LogTemp, Display, TEXT("EyeBeast: %s abbattuto"), NameOf(Kind));
	AEyeSurvivor* S = LocalPlayer(this);
	if (!S || FVector::Dist(S->GetActorLocation(), GetActorLocation()) > 60000.f) { return; }
	S->AddKill(1500, FString::Printf(TEXT("%s ABBATTUT%s"), NameOf(Kind), Kind == Worm || Kind == Yeti || Kind == Leviathan || Kind == Guardian || Kind == Manta || Kind == Hound || Kind == Scorpion || Kind == Prophet || Kind == Fallen || Kind == Obsolete ? TEXT("O") : TEXT("A")));
	S->GiveItem(EyeItems::Teeth, 120);
	S->GiveItem(EyeItems::Scrap, 80);
	EyeLiveFront::Tell(this, EyeLiveFront::Monster, NameOf(Kind));
	EyeReward::Show(this, EyeReward::Great, FString(NameOf(Kind)), TEXT("+80 RISORSE ALLA FAZIONE"), FLinearColor(1.f, 0.78f, 0.25f), 120, TEXT("DENTI D'ORO"), GetActorLocation());
	S->HitStop(0.25f);
	S->EyeNotice();
	AEyeSurvivor::DiaryAdd(TEXT("Diario.Mostri"));
}

void AEyeBeast::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	FrameDt = Dt;
	if (!bBuilt) { Build(); }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* Me = LocalPlayer(this);
	if (!W || W->IsSuspended() || !Me) { return; }
	Clock += Dt;
	HurtT -= Dt;
	PrevT = StateT;
	StateT += Dt;
	if (State == Walk) { bSlammed = false; }
	if (!bPuppet)
	{
		if (State != Dead)
		{
			const FVector Was = GetActorLocation();
			Think(Dt);
			// (Claude di Manu, regola di Manu) i mostri non entrano in nessuna citta' con lo scudo
			if (FVector Now = GetActorLocation(); EyeCityShield::Wall(this, Was, Now, 1300.f, 99, true)) { SetActorLocation(Now); }
		}
	}
	else
	{
		const FVector Old = GetActorLocation();
		const float Far = FVector::Dist(Old, NetPos);
		SetActorLocation(Far > 3000.f || (Rig() == Worm && State != Walk) ? NetPos : FMath::VInterpTo(Old, NetPos, Dt, 8.f));
		Heading = FMath::RInterpTo(FRotator(0.f, Heading, 0.f), FRotator(0.f, NetHeading, 0.f), Dt, 8.f).Yaw;
		if (Rig() != Worm) { Gait = FMath::Lerp(Gait, State != Dead && FVector::Dist2D(Old, GetActorLocation()) > Dt * 90.f ? 1.f : 0.f, EyeMotion::Blend(4.f, Dt)); }
	}
	Act(Dt);
	if (Rig() == Worm) { SetActorRotation(FRotator::ZeroRotator); PoseWorm(Dt); }
	else
	{
		float Turn = 0.f, Fall = 0.f;
		if (Rig() == Salamander && State == MoveB) { Turn = 360.f * EyeMotion::Ease((StateT - 0.6f) / 0.8f); }
		if (Rig() == Yeti && State == Dead)
		{
			// cade in avanti tutto intero; il petto e' spesso, a terra ci sta appoggiato
			Fall = FMath::Min(84.f, FMath::Square(StateT) * 45.f);
			if (!bTold) { bTold = true; NetPos = GetActorLocation(); }
			SetActorLocation(NetPos + FVector(0.f, 0.f, FMath::Square(Fall / 84.f) * 430.f - FMath::Max(0.f, StateT - 60.f) * 110.f));
		}
		if (Like() == Manta && State == Dead && !bSlammed)
		{
			// precipita girando su se stessa, e la terra trema
			FVector Q = GetActorLocation() + FRotator(0.f, Heading, 0.f).Vector() * 700.f * Dt;
			Q.Z -= 1100.f * StateT * Dt;
			Heading += 40.f * Dt;
			const float G = W->GroundZ(Q) + 300.f;
			if (Q.Z <= G)
			{
				Q.Z = G;
				bSlammed = true;
				Dust(Q - FVector(0.f, 0.f, 250.f), 16, 420.f);
				AEyeSurvivor::Shake(this, Q, 1.f, 14000.f);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), Q, 1.f, 0.4f, 60000.f); }
			}
			SetActorLocation(Q);
		}
		SetActorRotation(FRotator(-Fall, Heading + Turn, 0.f));
		if (State != Dead || StateT < 9.f) { if (Rig() == Yeti) { PoseYeti(Dt); } else if (Like() == Queen) { PoseQueen(Dt); } else if (Like() == Manta) { PoseManta(Dt); } else if (Like() == Scorpion) { PoseScorpion(Dt); } else { PoseSalamander(Dt); } }
	}
	bEased = true;
	TickRocks(Dt);
	TickClouds(Dt);
	TickFalling(Dt);
	if (State == Dead)
	{
		if (Like() == Salamander && Beat(2.5f)) { EyeBlocks::ScorchActor(this, 0.6f); }   // la lava si raffredda
		if (StateT > 60.f && Rig() != Yeti) { AddActorWorldOffset(FVector(0.f, 0.f, -110.f * Dt)); if (Rig() == Worm) { WormCurve(); } }
		if (StateT > 80.f) { Destroy(); }
		return;
	}
	// il primo incontro: cosa fa e dove colpirlo
	if (!bSeen && FVector::Dist(Me->GetActorLocation(), GetActorLocation()) < 11000.f)
	{
		bSeen = true;
		static const TCHAR* Hint[NumKinds] = { TEXT("SENTE I TUOI PASSI: SE STAI FERMO NON TI TROVA. SPARA NELLA GOLA QUANDO APRE LA BOCCA"),
			TEXT("MIRA AL CUORE DI GHIACCIO NEL PETTO. SE CARICA, FALLO SBATTERE CONTRO UN PALAZZO"), TEXT("DOPO IL FUOCO RIPRENDE FIATO: SPARA NELLA GOLA O NELLA LAVA SULLA SCHIENA"),
			TEXT("VIVE NEL MARE: ALLONTANATI DALLA RIVA. QUANDO SI ALZA, SPARA NELLA GOLA"), TEXT("DOPO IL RAGGIO RESTA ACCECATO: SPARA NELL'OCCHIO. SE LA TERRA TREMA, SPOSTATI"),
			TEXT("SPARA ALLE UOVA ACCESE NELL'ADDOME. DOPO IL BALZO E' STANCA. STAI FUORI DALLE NUBI"),
			TEXT("SPARA ALLA SACCA ACCESA SOTTO LA PANCIA. STACCALE UN'ALA E NON VOLA PIU'"),
			TEXT("DOPO IL RAGGIO SI SURRISCALDA: SPARA NELLA FORNACE DEL PETTO. OCCHIO ALLA MAZZA SULLA CODA"), TEXT("SPARA ALLA GEMMA SUL DORSO E AL PUNGIGLIONE. SE SI SEPPELLISCE, CORRI VIA"),
			TEXT("SENTE I TUOI PASSI. QUANDO SI ALZA, SPARA NELLA GOLA VERDE, E SCHIACCIA LE LARVE"), TEXT("SENTE I TUOI PASSI. QUANDO SI ALZA, SPARA NELLA FORNACE SOTTO LA TESTA. I PEZZI CHE SPUTA SI RIMETTONO IN PIEDI"),
			TEXT("LO SPECCHIO NON E' IL SUO VOLTO: SPARA ALLA LUCE DELLE CANDELE SUL DORSO E AL TURIBOLO SULLA CODA"), TEXT("SPARA AL CUORE SCOPERTO SOTTO IL PETTO. STACCAGLI UN'ALA E NON VOLA PIU'"),
			TEXT("DOPO IL RAGGIO LO SCHERMO SI RIAVVIA: SPARA LI', O ALLA BATTERIA NEL PETTO"), TEXT("SPARA ALLE LUCI NEL VENTRE. DOPO IL BALZO E' STANCA. STAI FUORI DALLE NUBI") };
		static const TCHAR* Bot[NumKinds] = { TEXT("Fermo. Non muoverti. E' nato mangiando i morti di questa guerra, e sente ogni passo."), TEXT("L'umano che Edward guari' per primo. Il cuore di ghiaccio batte ancora. Miralo."),
			TEXT("L'ultima malattia. Edward l'aveva tolta agli umani: da qualche parte doveva pur metterla."), TEXT("C'e' qualcosa nell'acqua. E' lungo settanta metri. Io non so nuotare."), TEXT("Dio gli disse di non far entrare nessuno. Dio e' morto. Nessuno gliel'ha detto."),
			TEXT("Ogni Fnord che hai ucciso era suo figlio. Direi che lo sa."), TEXT("Guarda su. No, piu' su. Quella non e' una nuvola: e' il telo che copriva il corpo di Dio."),
			TEXT("Un modello da guardia del 2030. La garanzia e' scaduta. Lui no."), TEXT("I Fedeli ci hanno chiuso dentro un pezzo di Dio. Ha imparato a camminare."), TEXT("L'hanno trovata nel suo cadavere. Non ha mai smesso di cercare il resto."),
			TEXT("Una catena di montaggio. Nessuno le ha mai detto di fermarsi. Fabbrica ancora."), TEXT("E' un sintetico. Un bandito con una veste addosso. Pero' la predica e' buona."), TEXT("Faceva la scorta a Dio. Quel giorno era in ritardo."),
			TEXT("Un robot del 2026, come te. Ti saluta. Rispondi in fretta."), TEXT("Porta il lutto da duecentomila anni. Non diciamole chi ti ha costruito.") };
		Me->ShowMessage(FString::Printf(TEXT("%s! %s"), NameOf(Kind), Hint[Kind]), 6.f, true);
		if (AEyeSpiderBot* B = AEyeSpiderBot::Get(this)) { B->Say(Bot[Kind]); }
	}
}

float AEyeBeast::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (State == Dead || Damage <= 0.f || IsHiddenUnder()) { return 0.f; }
	FVector At = Rig() == Worm ? OnCurve(HeadS - 400.f) : GetActorLocation() + FVector(0.f, 0.f, Like() == Manta ? 0.f : 900.f);
	if (Event.IsOfType(FPointDamageEvent::ClassID)) { At = static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint; }
	else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { At = static_cast<const FRadialDamageEvent&>(Event).Origin; }
	if (bPuppet) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_BeastHit(NetId, At, Damage); } return Damage; }
	NetHit(At, Damage, DamageCauser, false);
	return Damage;
}

void AEyeBeast::OnExplosion(const UObject* Ctx, const FVector& Center, float Radius)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeBeast> It(W); It; ++It)
	{
		if (It->bPuppet || *It == Mine || It->State == Dead || FVector::Dist(It->GetActorLocation(), Center) > Radius + 11000.f) { continue; }
		It->NetHit(Center, FMath::Clamp(Radius * 0.45f, 30.f, 300.f), EyeNet::IsApplying() ? EyeNet::BoomBy() : LocalPlayer(Ctx), true);   // (dalla rete: di chi l'ha fatta)
	}
}

// ---------------------------------------------------------------------------
// ARRIVANO
// ---------------------------------------------------------------------------
int32 AEyeBeast::TopFaction() const
{
	int32 B = -1;
	for (int32 s = 0; s < 3; ++s) { if (HurtBy[s] > 0.f && (B < 0 || HurtBy[s] > HurtBy[B])) { B = s; } }
	return B;
}

AEyeBeast* AEyeBeast::BringNear(AEyeSurvivor* S, float From)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	const FVector L = S->GetActorLocation();
	const int32 K = KindOf(PlanetAtWorld(L.X));
	if (!W || K < 0 || IsLairBoss(K) || !W->IsGeneratedAt(L)) { return nullptr; }
	FVector At = L;
	if (!FindPlace(W, (uint8)K, L, K == Leviathan ? 5000.f : From, 130.f, 30, At)) { return nullptr; }
	At.Z = FloorZ(W, (uint8)K, At);
	if (BaseOf(K) == Manta) { At.Z += 5000.f; }
	return SpawnAt(S->GetWorld(), At, (L - At).Rotation().Yaw, (uint8)K);
}

void AEyeBeast::UpdateSpawner(UObject* Ctx, float Dt)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!World || !W) { return; }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMostriTest")), bDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeMostriDuo"));
	GTesting = bTest || bDuo;
	if (EyeNet::IsClient(Ctx)) { ClientSync(Ctx); if (bDuo) { DuoTest(Ctx, Dt); } return; }
	if (EyeNet::IsNet(Ctx)) { PublishNet(Ctx); }
	if (bDuo) { DuoTest(Ctx, Dt); return; }
	if (bTest) { Test(Ctx, Dt); return; }
	if (W->IsSuspended()) { return; }
	static float Next = 70.f;
	bool bAlive = false;
	for (TActorIterator<AEyeBeast> It(World); It; ++It)
	{
		if (It->State == Dead) { continue; }
		float Far = 0.f;
		if (!EyeNet::NearestSurvivor(Ctx, It->GetActorLocation(), &Far) || Far > 90000.f) { It->Destroy(); Next = 60.f; continue; }   // lasciato indietro
		bAlive = true;
	}
	if (bAlive) { Next = 420.f; return; }   // abbattuto: il prossimo fra sette minuti
	if (EyeFrontline::Playing()) { return; }   // nella Conquista il mostro e' un evento (EyeFrontline)
	// serve qualcuno a terra, sul pianeta di un mostro
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(Ctx, All);
	for (AEyeSurvivor* S : All)
	{
		if (!S || S->IsDead()) { continue; }
		const FVector L = S->GetActorLocation();
		const int32 K = KindOf(PlanetAtWorld(L.X));
		if (K < 0 || IsLairBoss(K) || AEyeTerraSpace::AltitudeOf(Ctx, L) > 8000.f || !W->IsGeneratedAt(L)) { continue; }
		Next -= Dt;
		if (Next > 0.f) { return; }
		// un posto libero a 90-120 m; il verme arriva da sotto, dovunque
		FVector At = L + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 10000.f;
		if (!FindPlace(W, (uint8)K, L, K == Leviathan ? 5000.f : 9000.f, 130.f, 30, At) && K == Leviathan) { Next = 10.f; return; }   // niente mare qui vicino
		At.Z = FloorZ(W, (uint8)K, At);
		if (BaseOf(K) == Manta) { At.Z += 5000.f; }   // arriva dal cielo
		SpawnAt(World, At, (L - At).Rotation().Yaw, (uint8)K);
		Next = 420.f;
		return;
	}
}

// ---------------------------------------------------------------------------
// IN RETE
// ---------------------------------------------------------------------------
AEyeBeast* AEyeBeast::FindByNetId(const UObject* Ctx, int32 Id)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || Id == 0) { return nullptr; }
	for (TActorIterator<AEyeBeast> It(W); It; ++It) { if (It->NetId == Id) { return *It; } }
	return nullptr;
}

void AEyeBeast::PublishNet(UObject* Ctx)
{
	AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!NS) { return; }
	TArray<FEyeNetBeast> L;
	for (TActorIterator<AEyeBeast> It(Ctx->GetWorld()); It; ++It)
	{
		AEyeBeast* B = *It;
		if (B->NetId == 0) { B->NetId = ++GNextId; }
		FEyeNetBeast E;
		E.Id = B->NetId;
		E.Kind = B->Kind;
		E.State = B->State;
		E.Move = B->MoveId;
		E.Pos = B->State == Dead && B->Rig() == Yeti && B->bTold ? B->NetPos : B->GetActorLocation();
		E.Aim = B->Aim;
		E.Heading = B->Heading;
		E.Phase = B->Phase;
		E.Gone = (int32)B->GoneMask();
		L.Add(E);
	}
	NS->Beasts = MoveTemp(L);
}

void AEyeBeast::ClientSync(UObject* Ctx)
{
	const AEyeNetState* NS = AEyeNetState::Get(Ctx);
	UWorld* World = Ctx->GetWorld();
	if (!NS) { return; }
	TSet<int32> Seen;
	for (const FEyeNetBeast& E : NS->Beasts)
	{
		Seen.Add(E.Id);
		AEyeBeast* B = FindByNetId(Ctx, E.Id);
		if (!B)
		{
			if (E.State == Dead) { continue; }
			B = SpawnAt(World, E.Pos, E.Heading, E.Kind);
			if (!B) { continue; }
			B->NetId = E.Id;
			B->bPuppet = true;
			B->MoveId = E.Move;
			B->State = E.State;
			B->Aim = E.Aim;
		}
		if (B->State == Dead) { continue; }
		B->NetHeading = E.Heading;
		B->Phase = E.Phase;
		B->Aim = E.Aim;
		B->NetPos = E.Pos;
		if (B->MoveId != E.Move && B->bBuilt)
		{
			if (B->Rig() == Worm) { B->SetActorLocation(E.Pos); }
			B->Go(E.State);
			B->MoveId = E.Move;
			if (B->State == Dead) { B->SetActorLocation(E.Pos); B->Die(); }
		}
		if (B->bBuilt) { for (int32 i = 0; i < B->Parts.Num() && i < 32; ++i) { if ((uint32(E.Gone) >> i) & 1u) { B->Sever(i); } } }
	}
	for (TActorIterator<AEyeBeast> It(World); It; ++It) { if (It->bPuppet && It->State != Dead && !Seen.Contains(It->NetId)) { It->Destroy(); } }
}

void AEyeNetState::Multicast_BeastBlast_Implementation(int32 Id, const TArray<uint8>& Hits)
{
	if (HasAuthority()) { return; }
	if (AEyeBeast* B = AEyeBeast::FindByNetId(this, Id)) { B->NetBlastFromHost(Hits); }
}

void AEyeTerraController::Server_BeastHit_Implementation(int32 Id, FVector_NetQuantize At, float Damage)
{
	if (AEyeBeast* B = AEyeBeast::FindByNetId(this, Id)) { B->NetHit(At, FMath::Clamp(Damage, 0.f, 1000.f), GetPawn(), false); }
}

// ---------------------------------------------------------------------------
// LE PROVE
// ---------------------------------------------------------------------------
// -EyeMostriTest[=mostro da cui partire]: su ogni pianeta fa arrivare il suo mostro, gli fa fare ogni mossa (una foto ognuna), lo colpisce fino a
// abbatterlo e passa al prossimo.
void AEyeBeast::Test(UObject* Ctx, float Dt)
{
	UWorld* World = Ctx->GetWorld();
	AEyeSurvivor* Me = LocalPlayer(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !Me->IsReady()) { return; }
	static const int32 Only = [] { int32 V = -1; FParse::Value(FCommandLine::Get(), TEXT("EyeMostro="), V); return V; }();
	static const int32 From0 = [] { int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeMostroDa="), V); return FMath::Clamp(V, 0, NumKinds - 1); }();   // da quale partire
	static int32 K = Only >= 0 ? Only : From0, Step = 0, Shots = 0, LimbShots = 0;
	static float T = 0.f, Low = 1.0e9f, Worst = 0.f;
	static TWeakObjectPtr<AEyeBeast> B;
	static FVector Spot;
	T += Dt;
	Me->Heal(100.f);
	auto Next = [] { T = 0.f; ++Step; };
	auto Photo = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mostro%d_%s.png"), K, Name), false, false); };
	// chi guarda sta di tre quarti
	auto Watch = [&](float Far, float High)
	{
		AEyeBeast* X = B.Get();
		if (!X) { return; }
		const FVector C = X->GetActorLocation();
		FVector E = C;
		for (const float Yw : { 38.f, -38.f, 75.f, -75.f, 0.f, 120.f, -120.f, 180.f })
		{
			E = C + FRotator(0.f, X->Heading + Yw, 0.f).Vector() * Far;
			E.Z = FMath::Max(W->GroundZ(E), SeaZ) + 30.f;
			const FVector From = E + FVector(0.f, 0.f, 160.f), To = C + FVector(0.f, 0.f, 550.f);
			FIntVector V; FVector H, N; float Hd = 0.f;
			if (E.Z - C.Z < 900.f && !W->Raycast(From, (To - From).GetSafeNormal(), (To - From).Size() - 500.f, V, H, N, Hd)) { break; }
		}
		Me->Teleport(E);
		const FRotator V = (C + FVector(0.f, 0.f, High) - E).Rotation();
		Me->SetView(V.Yaw, V.Pitch);
	};
	AEyeBeast* X = B.Get();
	// -EyeAla (con -EyeMostro=6): la manta perde un'ala in volo; deve cadere, restare a terra e mordere
	static const bool bWing = FParse::Param(FCommandLine::Get(), TEXT("EyeAla"));
	if (bWing && Step == 3 && X && BaseOf(K) == Manta)
	{
		static int32 Tick = 0;
		if (Tick == 0) { X->Sever(3); }
		if (T > Tick * 2.f)
		{
			++Tick;
			UE_LOG(LogTemp, Display, TEXT("EyeAla: %.1f s stato %d, da terra %.0f, persi %x"), T, X->State, X->GetActorLocation().Z - W->GroundZ(X->GetActorLocation()), X->GoneMask());
			if (Tick == 3) { Watch(2300.f, 300.f); }
			if (Tick == 4) { Photo(TEXT("senzala")); }
			if (Tick == 8) { T = 0.f; Step = 9; }
		}
		return;
	}
	if (X && X->State != Dead) { Worst = FMath::Max(Worst, World->GetDeltaSeconds()); X->MoveCool = 99.f; X->Prey = Me; }
	switch (Step)
	{
	case 0: Spot = FVector(PlanetCenterX(PlanetOf(K)) + 30000.f, 24000.f, 0.f); Spot.Z = W->GroundZ(Spot) + 50.f; Me->Teleport(Spot); Next(); break;
	case 1:
		if (T > 9.f && W->IsGeneratedAt(Spot + FVector(4000.f, 0.f, 0.f)) && Me->IsReady())
		{
			FVector At = Me->GetActorLocation() + FVector(4500.f, 0.f, 0.f);
			for (int32 i = 0; i < 160; ++i) { const FVector Q = Me->GetActorLocation() + FRotator(0.f, i * 137.5f, 0.f).Vector() * (1500.f + i * 60.f); if (Clear(W, FVector(Q.X, Q.Y, 0.f), W->GroundZ(Q)) && Clear(W, Q + FVector(1500.f, 0.f, 0.f), W->GroundZ(Q)) && Clear(W, Q + FVector(0.f, 1500.f, 0.f), W->GroundZ(Q)) && Clear(W, Q - FVector(0.f, 1500.f, 0.f), W->GroundZ(Q))) { At = Q; break; } }
			if (K == Leviathan) { UE_LOG(LogTemp, Display, TEXT("EyeMostri: mare trovato %d"), FindPlace(W, (uint8)K, Me->GetActorLocation(), 2500.f, 80.f, 160, At) ? 1 : 0); }
			At.Z = FloorZ(W, (uint8)K, At);
			if (BaseOf(K) == Manta) { At.Z += 2500.f; }
			B = SpawnAt(World, At, 180.f, (uint8)K);
			Next();
		}
		break;
	case 2: Watch(RigOf(K) == Worm ? 3800.f : 2700.f, 700.f); if (T > 3.f) { Photo(TEXT("cammina")); Next(); } break;
	case 3:
		if (T > 0.6f && X) { X->Aim = Me->GetActorLocation(); X->LastMove = 1; if (RigOf(K) == Worm) { X->Aim = X->GetActorLocation() + FVector(4800.f, 0.f, 0.f); X->Aim.Z = FloorZ(W, (uint8)K, X->Aim); } X->Go(MoveA); Next(); }
		break;
	case 4: Watch(RigOf(K) == Worm ? 6500.f : 2700.f, RigOf(K) == Worm ? 1500.f : 600.f); if (T > (RigOf(K) == Worm ? 1.9f : (RigOf(K) == Salamander || BaseOf(K) == Manta ? 2.2f : (BaseOf(K) == Queen ? 0.95f : (BaseOf(K) == Scorpion ? 1.95f : 1.2f))))) { Photo(TEXT("mossa1")); Next(); } break;
	case 5: if (T > 5.f && X) { UE_LOG(LogTemp, Display, TEXT("EyeMostri: %s dopo la prima mossa sta nello stato %d, mossa %d"), NameOf((uint8)K), X->State, X->MoveId); if (RigOf(K) == Worm) { X->Aim = Me->GetActorLocation(); } X->Go(MoveB); Next(); } break;
	case 6: Watch(RigOf(K) == Worm ? 5200.f : 2700.f, RigOf(K) == Worm ? 1700.f : 600.f); if (T > (K == Leviathan ? 4.4f : (RigOf(K) == Worm ? 3.6f : (K == Yeti ? 1.4f : (K == Guardian ? 2.6f : (BaseOf(K) == Queen || BaseOf(K) == Manta || BaseOf(K) == Scorpion ? 2.3f : 1.f)))))) { Photo(TEXT("mossa2")); Next(); } break;
	case 7: if (T > (RigOf(K) == Worm ? 0.5f : (BaseOf(K) == Scorpion ? 6.f : 3.f)) && X) { if (RigOf(K) != Worm) { X->Aim = Me->GetActorLocation(); X->Go(BaseOf(K) == Manta ? Tired : MoveC); } Next(); } break;
	case 8: if (RigOf(K) != Worm) { Watch(2300.f, 600.f); } if (T > (RigOf(K) == Yeti ? 1.85f : (BaseOf(K) == Manta || BaseOf(K) == Scorpion ? 3.f : 1.5f))) { if (RigOf(K) != Worm) { Photo(TEXT("mossa3")); } Next(); } break;
	case 9:
		// (Claude di Simo) prima un arto solo, a colpi veri: si deve staccare
		if (X && X->State != Dead && LimbShots >= 0 && LimbShots < 100)
		{
			if (T < 0.03f) { break; }
			T = 0.f;
			int32 L = INDEX_NONE;
			auto Left = [X](int32 i) { return float(X->Parts[i].Mesh->Cells.Num()) - X->Parts[i].Hold * X->Parts[i].Start; };
			for (int32 i = 0; i < X->Parts.Num(); ++i) { if (X->Parts[i].bCanLose && !X->Parts[i].bGone && X->Parts[i].Start > 0 && X->Parts[i].Mesh->GetVisibleFlag() && (L == INDEX_NONE || Left(i) < Left(L))) { L = i; } }
			if (L == INDEX_NONE && X->GoneMask() == 0)
			{
				// i vermi mostrano la coda solo quando saltano
				if (RigOf(K) == Worm && (X->IsHiddenUnder() || X->State != MoveA)) { X->Aim = X->GetActorLocation() + FVector(4800.f, 0.f, 0.f); X->Aim.Z = FloorZ(W, (uint8)K, X->Aim); X->Go(MoveA); }
				static float Wait = 0.f; Wait += 0.03f;
				if (Wait > 30.f) { UE_LOG(LogTemp, Display, TEXT("EyeMostri: %s nessun arto da colpire"), NameOf((uint8)K)); LimbShots = -1; }
				break;
			}
			if (X->GoneMask() != 0)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeMostri: %s arto %d staccato con %d colpi, persi %x"), NameOf((uint8)K), L, LimbShots, X->GoneMask());
				LimbShots = -1; break;
			}
			++LimbShots;
			if (X->IsHiddenUnder() && RigOf(K) != Worm) { X->Go(MoveB); X->StateT = 2.f; }
			const auto& Cs = X->Parts[L].Box;
			FPointDamageEvent Ev;
			Ev.HitInfo.ImpactPoint = X->Parts[L].Mesh->GetComponentTransform().TransformPosition(FMath::RandPointInBox(Cs));
			X->TakeDamage(40.f, Ev, nullptr, Me);
			if (LimbShots == 100) { UE_LOG(LogTemp, Display, TEXT("EyeMostri: %s arto %d NON staccato, cubetti %d su %d"), NameOf((uint8)K), L, X->Parts[L].Mesh->Cells.Num(), X->Parts[L].Start); }
			break;
		}
		// colpi da 40: meta' nel punto debole
		if (X && X->State != Dead && Shots < 600 && T > 0.03f)
		{
			T = 0.f;
			++Shots;
			if (X->IsHiddenUnder()) { X->Go(MoveB); X->StateT = 2.f; }
			const FWeak& Q = X->Weak[Shots % X->Weak.Num()];
			FPointDamageEvent Ev;
			Ev.HitInfo.ImpactPoint = Shots % 2 ? X->Parts[Q.Part].Mesh->GetComponentTransform().TransformPosition(Q.At) : X->Parts[Shots % 3].Mesh->GetComponentTransform().TransformPosition(FMath::RandPointInBox(X->Parts[Shots % 3].Box));
			X->TakeDamage(40.f, Ev, nullptr, Me);
			if (Shots == 20) { Watch(RigOf(K) == Worm ? 5200.f : 3300.f, 700.f); }
			if (Shots == 26) { Photo(TEXT("ferito")); }
		}
		else if (!X || X->State == Dead || Shots >= 600)
		{
			FVector C = Me->GetActorLocation();
			for (int32 n = 0; X && n < 1; ++n) { C = X->Parts[1].Mesh->GetComponentTransform().TransformPosition(X->Parts[1].Box.GetCenter()); }
			const bool bPush = X && X->PushBody(C, 60.f);
			UE_LOG(LogTemp, Display, TEXT("EyeMostri: %s abbattuto %d con %d colpi, solido %d, pezzi persi %x, fotogramma peggiore %.0f ms"), NameOf((uint8)K), X && X->State == Dead ? 1 : 0, Shots, bPush ? 1 : 0, X ? X->GoneMask() : 0u, Worst * 1000.f);
			Next();
		}
		break;
	case 10: if (T > 3.6f) { Watch(RigOf(K) == Worm ? 7500.f : 2900.f, 300.f); } if (T > 4.f) { Photo(TEXT("morto")); Next(); } break;
	case 11:
		if (T < 0.7f) { break; }
		if (X) { X->Destroy(); }
		Shots = LimbShots = 0; Worst = 0.f; T = 0.f; Step = 0; ++K;
		if (K >= NumKinds || Only >= 0) { UE_LOG(LogTemp, Display, TEXT("EyeMostri: FINITO")); FPlatformMisc::RequestExit(false); Step = 99; }
		break;
	default: break;
	}
}

// -EyeMostriDuo (su tutti e due): chi ospita porta lo yeti; chi e' entrato lo vede, gli spara nel cuore; mosse, pezzi e morte devono essere uguali.
void AEyeBeast::DuoTest(UObject* Ctx, float Dt)
{
	UWorld* World = Ctx->GetWorld();
	AEyeSurvivor* Me = LocalPlayer(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !Me->IsReady() || !EyeNet::IsNet(Ctx)) { return; }
	static float T = 0.f, Tell = 0.f, Shoot = 0.f, Low = 100.f;
	static int32 Step = 0;
	static int32 K = [] { int32 V = Yeti; FParse::Value(FCommandLine::Get(), TEXT("EyeMostro="), V); return FMath::Clamp(V, 0, NumKinds - 1); }();
	const bool bGuest = EyeNet::IsClient(Ctx);
	T += Dt;
	Low = FMath::Min(Low, Me->GetHealth());
	Me->Heal(100.f);
	AEyeBeast* X = nullptr;
	for (TActorIterator<AEyeBeast> It(World); It; ++It) { X = *It; }
	if ((Tell -= Dt) < 0.f)
	{
		Tell = 2.f;
		int32 N = 0;
		if (X) { for (const FPart& Q : X->Parts) { N += Q.Mesh->Cells.Num(); } }
		UE_LOG(LogTemp, Display, TEXT("EyeMostriDuo %s: passo %d, mostro %d stato %d mossa %d a %s cubetti %d persi %x vita %.0f, io sceso a %.0f"), bGuest ? TEXT("CLIENTE") : TEXT("OSPITE"), Step, X ? X->NetId : 0, X ? X->State : -1, X ? X->MoveId : 0,
			X ? *X->GetActorLocation().ToCompactString() : TEXT("-"), N, X ? X->GoneMask() : 0u, X ? X->HP : 0.f, Low);
	}
	if (X && !bGuest && K == Worm) { X->Heard = Me->GetActorLocation(); X->Quiet = 0.f; }   // come se corresse
	auto Next = [] { T = 0.f; ++Step; };
	FVector Spot(PlanetCenterX(PlanetOf(K)) + 30000.f, 24000.f + (bGuest ? 600.f : 0.f), 0.f);
	switch (Step)
	{
	case 0: if (T > 3.f) { Spot.Z = W->GroundZ(Spot) + 50.f; Me->Teleport(Spot); Next(); } break;
	case 1:
		if (bGuest) { if (X && X->bBuilt) { Next(); } break; }
		if (T > 12.f)
		{
			TArray<AEyeSurvivor*> All;
			EyeNet::Survivors(Ctx, All);
			if (All.ContainsByPredicate([&](const AEyeSurvivor* S) { return S && S != Me && FVector::Dist2D(S->GetActorLocation(), Me->GetActorLocation()) < 3000.f; }))
			{
				FVector At = Me->GetActorLocation() + FVector(5000.f, 0.f, 0.f);
				if (K == Leviathan) { FindPlace(W, (uint8)K, Me->GetActorLocation(), 2500.f, 80.f, 160, At); }
				At.Z = FloorZ(W, (uint8)K, At);
				if (BaseOf(K) == Manta) { At.Z += 2500.f; }
				SpawnAt(World, At, 180.f, (uint8)K);
				Next();
			}
		}
		break;
	case 2:
		if (X) { const FRotator V = (X->GetActorLocation() + FVector(0.f, 0.f, 700.f) - Me->GetEye()).Rotation(); Me->SetView(V.Yaw, V.Pitch); }
		if (bGuest && T > 14.f && X && X->State != Dead && !X->IsHiddenUnder() && (Shoot -= Dt) < 0.f)
		{
			Shoot = 0.12f;
			const FWeak& Q = X->Weak[0];
			FPointDamageEvent Ev;
			Ev.HitInfo.ImpactPoint = X->Parts[Q.Part].Mesh->GetComponentTransform().TransformPosition(Q.At);
			X->TakeDamage(40.f, Ev, nullptr, Me);
		}
		if (bGuest && T > 9.f && T - Dt <= 9.f) { FScreenshotRequest::RequestScreenshot(TEXT("MostroDuo.png"), false, false); }
		if (X && X->State == Dead) { UE_LOG(LogTemp, Display, TEXT("EyeMostriDuo %s: abbattuto dopo %.0f s, persi %x"), bGuest ? TEXT("CLIENTE") : TEXT("OSPITE"), T, X->GoneMask()); Next(); }
		break;
	case 3: if (T > 6.f && !bGuest) { FPlatformMisc::RequestExit(false); Next(); } break;
	default: break;
	}
}
