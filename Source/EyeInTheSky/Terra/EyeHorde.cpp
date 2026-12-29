#include "Terra/EyeHorde.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeBlastFeel.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeSpiderGait.h"
#include "Terra/EyeAlive.h"
#include "Terra/EyeMates.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeBodies.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSabotage.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	TWeakObjectPtr<AEyeHorde> GHorde;

	constexpr int32 SquadSize = 12;
	constexpr int32 FieldMax = 280;        // (Claude di Manu) soldati in campo in tutto, fra tutte le citta' vive (i carri contano 5): pochi e organizzati
	constexpr int32 MaxRealSoldiers = 12;   // (ognuno ha tutta la sua IA: costano, ne bastano pochi attorno a te)  // quanti diventano nemici veri attorno ai giocatori
	constexpr int32 MaxRealTanks = 3;
	constexpr float RealDist = 3000.f;     // entro questo da un giocatore: nemico vero
	constexpr float UnrealDist = 5000.f;   // oltre: torna folla
	constexpr float RealTankDist = 9000.f;
	constexpr float UnrealTankDist = 14000.f;
	constexpr float GridCell = 2500.f;
	constexpr float CorpseTime = 32.f;

	// --- le armi di ogni tipo di soldato ---
	struct FKindStats { float HP, Range, Rate, Damage, Acc, Splash, Speed; };
	const FKindStats& Stats(uint8 K)
	{
		static const FKindStats S[EyeHordeKind::Num] = {
			//  HP     Range    Rate  Dmg   Acc   Splash Speed
			{ 100.f, 7000.f,  1.4f, 18.f, 0.34f,   0.f, 1.f },    // Rifle
			{ 180.f, 6500.f,  0.3f,  9.f, 0.22f,   0.f, 0.8f },   // Heavy (mitragliatrice)
			{ 100.f, 9000.f,  5.5f, 95.f, 0.45f, 420.f, 0.9f },   // Rocket
			{  90.f, 18000.f, 4.0f, 75.f, 0.65f,   0.f, 0.95f },  // Sniper
			{ 140.f, 6000.f,  1.2f, 20.f, 0.36f,   0.f, 1.f },    // Officer
			{ 120.f, 5000.f,  1.6f, 14.f, 0.3f,    0.f, 1.f },    // Banner
			{ 1800.f, 15000.f, 3.8f, 230.f, 0.5f, 620.f, 0.75f }, // Tank
			{  70.f,    0.f, 99.f,   0.f, 0.f,     0.f, 1.05f },  // (Manu) Worker: non spara
		};
		return S[FMath::Min<int32>(K, EyeHordeKind::Num - 1)];
	}

	// --- l'aspetto delle fazioni ---
	struct FLook { FLinearColor Armor, Accent, Under, Visor, Gun, Skin; float Metal; };
	FLook Look(int32 Side)
	{
		FLook L;
		switch (Side)
		{
		case 0:   // Seguaci: corazza nera, spalline rosse, visiera rossa (l'occhio)
			L = { FLinearColor(0.035f, 0.032f, 0.035f), FLinearColor(0.75f, 0.07f, 0.05f), FLinearColor(0.08f, 0.07f, 0.07f), FLinearColor(1.f, 0.12f, 0.06f), FLinearColor(0.05f, 0.05f, 0.06f), FLinearColor(0.1f, 0.09f, 0.09f), 0.6f };
			break;
		case 1:   // Fedeli: avorio e oro, visiera d'oro, cresta
			L = { FLinearColor(0.72f, 0.68f, 0.56f), FLinearColor(0.95f, 0.72f, 0.2f), FLinearColor(0.35f, 0.3f, 0.24f), FLinearColor(1.f, 0.8f, 0.3f), FLinearColor(0.6f, 0.5f, 0.3f), FLinearColor(0.75f, 0.7f, 0.6f), 0.7f };
			break;
		case 2:   // Fnord: chitina verde scuro, occhi verdi, antenne
			L = { FLinearColor(0.045f, 0.085f, 0.035f), FLinearColor(0.25f, 0.75f, 0.2f), FLinearColor(0.08f, 0.12f, 0.05f), FLinearColor(0.35f, 1.f, 0.3f), FLinearColor(0.12f, 0.2f, 0.08f), FLinearColor(0.1f, 0.16f, 0.07f), 0.2f };
			break;
		default:  // predoni: stracci, pelle, fazzoletto rosso
			L = { FLinearColor(0.22f, 0.16f, 0.1f), FLinearColor(0.5f, 0.08f, 0.06f), FLinearColor(0.15f, 0.12f, 0.09f), FLinearColor(0.9f, 0.45f, 0.15f), FLinearColor(0.14f, 0.12f, 0.1f), FLinearColor(0.55f, 0.4f, 0.3f), 0.1f };
			break;
		}
		return L;
	}

	FLinearColor ShotColor(int32 Side)
	{
		switch (Side)
		{
		case 0: return FLinearColor(1.f, 0.1f, 0.06f);    // laser rosso
		case 1: return FLinearColor(1.f, 0.8f, 0.25f);    // plasma d'oro
		case 2: return FLinearColor(0.35f, 1.f, 0.15f);   // acido
		default: return FLinearColor(1.f, 0.6f, 0.25f);   // piombo
		}
	}

	const FTransform Hidden(FQuat::Identity, FVector(0.f, 0.f, -200000.f), FVector::ZeroVector);

	/** Gli schizzi di chi cade nella folla: come il sangue, ma non macchiano i blocchi (con decine di morti al secondo
	 *  le macchie farebbero ricostruire il mondo di continuo). */
	void HordeBlood(AEyeTerraFX* FX, const FVector& Pos, const FVector& Dir, int32 Count, const FLinearColor& Color)
	{
		for (int32 k = 0; k < Count; ++k)
		{
			FEyeParticle P;
			P.Pos = Pos + FMath::VRand() * 12.f;
			P.Vel = (Dir.GetSafeNormal() * 0.6f + FMath::VRand() * 0.6f + FVector(0, 0, 0.5f)) * FMath::FRandRange(250.f, 480.f);
			P.Size = FVector(FMath::FRandRange(5.f, 10.f));
			P.Life = FMath::FRandRange(0.5f, 0.9f);
			P.Gravity = 980.f;
			P.Color = Color * FMath::FRandRange(0.7f, 1.1f);
			P.Flags = EyeFX::Shrink;
			FX->Spawn(P, false);
		}
	}

	/** Un pezzo del corpo: Size in cm, Loc dal piede (avanti X, destra Y, su Z), ruotato. */
	FTransform Piece(const FTransform& Root, const FVector& Loc, const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator)
	{
		const FTransform Local(Rot.Quaternion(), Loc, Size / 100.f);
		return Local * Root;
	}
}

AEyeHorde::AEyeHorde()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = false;
	auto MakeISM = [this](const TCHAR* Name, bool bShadow)
	{
		UEyeHordeISM* C = CreateDefaultSubobject<UEyeHordeISM>(Name);
		C->SetVisibleInRayTracing(false);
		C->SetupAttachment(RootComponent);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bShadow);
		C->NumCustomDataFloats = 4;
		C->bUseDefaultCollision = false;
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	CubeISM = MakeISM(TEXT("HordeCubes"), true);
	SphereISM = MakeISM(TEXT("HordeSpheres"), true);
	CylISM = MakeISM(TEXT("HordeCyls"), true);
	GlowISM = MakeISM(TEXT("HordeGlow"), false);
	Bodies = CreateDefaultSubobject<UEyeBodies>(TEXT("HordeBodies"));
	Bodies->SetupAttachment(RootComponent);
}

FString AEyeHorde::DebugFloating() const
{
	const FLayout* L = EyeConquest::Get(this);
	int32 N[2] = { 0, 0 }, Up[2] = { 0, 0 };
	float Max = 0.f;
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || !L || !L->Cities.IsValidIndex(U.City)) { continue; }
		const int32 T = U.Kind == EyeHordeKind::Tank ? 1 : 0;
		const float H = U.Pos.Z - L->Cities[U.City].Center().Z;
		++N[T];
		if (H > 150.f) { ++Up[T]; Max = FMath::Max(Max, H); }
	}
	return FString::Printf(TEXT("soldati %d (in alto %d), carri %d (in alto %d), il piu' alto %.0f m"), N[0], Up[0], N[1], Up[1], Max / 100.f);
}

AEyeHorde* AEyeHorde::Get(const UObject* Ctx, bool bCreate)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	if (GHorde.IsValid() && GHorde->GetWorld() == World) { return GHorde.Get(); }
	for (TActorIterator<AEyeHorde> It(World); It; ++It) { GHorde = *It; return *It; }
	if (!bCreate) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GHorde = World->SpawnActor<AEyeHorde>(AEyeHorde::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
	return GHorde.Get();
}

void AEyeHorde::EndPlay(const EEndPlayReason::Type Reason)
{
	for (FUnit& U : Units)
	{
		if (U.Real.IsValid() && !U.Real->IsDead()) { U.Real->Destroy(); }
		if (U.RealTank.IsValid() && !U.RealTank->IsWrecked()) { U.RealTank->Destroy(); }
	}
	Super::EndPlay(Reason);
}

void AEyeHorde::InitMeshes()
{
	if (bMeshes) { return; }
	bMeshes = true;
	CubeISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	CubeISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
	EyeAssets::PutShape(SphereISM, TEXT("Sphere"));
	SphereISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
	EyeAssets::PutShape(CylISM, TEXT("Cylinder"));
	CylISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
	GlowISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	GlowISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle")));
	auto Init = [](UInstancedStaticMeshComponent* C, TArray<FTransform>& Xf, int32 N)
	{
		Xf.Init(Hidden, N);
		C->AddInstances(Xf, false, false, false);
		const float Zero[4] = { 0.f, 0.f, 0.f, 0.f };
		for (int32 i = 0; i < N; ++i) { C->SetCustomData(i, MakeArrayView(Zero, 4), false); }
	};
	Init(CubeISM, CubeXf, MaxUnits * CubesPer);
	Init(SphereISM, SphereXf, MaxUnits * SpheresPer);
	Init(CylISM, CylXf, MaxUnits * CylsPer);
	Init(GlowISM, GlowXf, MaxUnits * GlowsPer);
	Units.SetNum(MaxUnits);
	FreeUnits.Reset();
	for (int32 i = MaxUnits - 1; i >= 0; --i) { FreeUnits.Add(i); }
}

// ----------------------------------------------------------------------
// Il giro
// ----------------------------------------------------------------------
void AEyeHorde::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DeltaSeconds > 0.5f && FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"))) { UE_LOG(LogTemp, Display, TEXT("EyeHordeSec: %s t=%.0f il gioco si e' fermato %.1f s"), EyeNet::IsClient(this) ? TEXT("chi entra") : TEXT("ospite"), Time, DeltaSeconds); }
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	Time += Dt;
	++Frame;
	InitMeshes();
	// l'origine delle istanze segue chi gioca (i numeri restano piccoli: niente tremolio lontano dallo zero)
	if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this))
	{
		const FVector At = Me->GetActorLocation();
		if (FVector::Dist2D(GetActorLocation(), At) > 120000.f) { SetActorLocation(FVector(FMath::RoundToDouble(At.X / 1000.0) * 1000.0, FMath::RoundToDouble(At.Y / 1000.0) * 1000.0, 0.0)); }
	}
	GridTimer -= Dt;
	if (GridTimer <= 0.f) { GridTimer = 0.25f; BuildGrid(); }
	const double T0 = FPlatformTime::Seconds();
	if (EyeNet::IsClient(this)) { ClientTick(Dt); }
	else { ServerTick(Dt); }
	UpdateSupports(Dt);
	const double T1 = FPlatformTime::Seconds();
	Render(Dt);
	DbgServerMs += (T1 - T0) * 1000.0;
	DbgRenderMs += (FPlatformTime::Seconds() - T1) * 1000.0;
	++DbgFrames;
}

void AEyeHorde::BuildGrid()
{
	Grid.Reset();
	AliveCount = 0;
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		const FUnit& U = Units[i];
		if (!U.bUsed || !U.bAlive) { continue; }
		++AliveCount;
		Grid.FindOrAdd(FIntPoint(FMath::FloorToInt(U.Pos.X / GridCell), FMath::FloorToInt(U.Pos.Y / GridCell))).Add(i);
	}
}

float AEyeHorde::Below(const FVector& P) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	return W && W->IsGeneratedAt(P) ? W->GroundNear(P, 160.f) : Ground(P);
}

float AEyeHorde::Ground(const FVector& P) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return P.Z; }
	if (W->IsGeneratedAt(P)) { return W->GroundZ(P); }
	const FIntVector V(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize), 0);
	return W->GetGen().Sample(V.X, V.Y).Height * VoxelSize;
}

// ----------------------------------------------------------------------
// Chi ospita: le battaglie
// ----------------------------------------------------------------------
void AEyeHorde::SetLive(const TArray<int32>& Cities)
{
	// le citta' che non sono piu' vive: la folla se ne va (le truppe restano nei numeri della guerra)
	for (int32 C : LiveCities)
	{
		if (Cities.Contains(C)) { continue; }
		for (int32 i = 0; i < Units.Num(); ++i)
		{
			FUnit& U = Units[i];
			if (!U.bUsed || U.City != C) { continue; }
			if (U.Real.IsValid() && !U.Real->IsDead()) { U.Real->Destroy(); }
			if (U.RealTank.IsValid() && !U.RealTank->IsWrecked()) { U.RealTank->Destroy(); }
			FreeUnit(i);
		}
		for (FSquad& Q : Squads) { if (Q.bUsed && Q.City == C && !Q.Leader.IsValid()) { Q.bUsed = false; } }
		for (int32 s = 0; s < Sides; ++s) { CityTimers.Remove(C * Sides + s); }
	}
	LiveCities = Cities;
}

void AEyeHorde::AliveIn(int32 City, int32 Out[4]) const
{
	for (int32 s = 0; s < 4; ++s) { Out[s] = 0; }
	for (const FUnit& U : Units)
	{
		if (U.bUsed && U.bAlive && U.City == City) { Out[FMath::Min<int32>(U.Side, 3)] += U.Kind == EyeHordeKind::Tank ? 5 : 1; }
	}
}

void AEyeHorde::CountAt(const FVector& P, float R, int32 Out[4]) const
{
	const int32 CR = FMath::CeilToInt(R / GridCell);
	const FIntPoint C(FMath::FloorToInt(P.X / GridCell), FMath::FloorToInt(P.Y / GridCell));
	for (int32 dy = -CR; dy <= CR; ++dy)
	for (int32 dx = -CR; dx <= CR; ++dx)
	{
		const TArray<int32>* Cell = Grid.Find(C + FIntPoint(dx, dy));
		if (!Cell) { continue; }
		for (int32 i : *Cell)
		{
			const FUnit& U = Units[i];
			if (!U.bAlive || FVector::Dist2D(U.Pos, P) > R || FMath::Abs(U.Pos.Z - P.Z) > 1500.f) { continue; }
			Out[FMath::Min<int32>(U.Side, 3)] += U.Kind == EyeHordeKind::Tank ? 3 : 1;
		}
	}
}

int32 AEyeHorde::NewUnit(uint8 Side, uint8 Kind, const FVector& At, int32 Squad, int32 City)
{
	if (FreeUnits.Num() == 0) { return -1; }
	const int32 I = FreeUnits.Pop(EAllowShrinking::No);
	FUnit& U = Units[I];
	U = FUnit();
	U.bUsed = true;
	U.bAlive = true;
	U.Side = Side;
	U.Kind = Kind;
	U.Squad = Squad;
	U.City = City;
	U.Pos = At;
	U.Want = At;
	U.GroundZ = Ground(At);
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && W->IsGeneratedAt(At))
	{
		// dentro le case il suolo e' quello della strada (non la cima di un lampione)
		const FLayout* L = EyeConquest::Get(this);
		if (L && L->Cities.IsValidIndex(City) && FVector::Dist2D(L->Cities[City].Center(), At) < L->Cities[City].Radius()) { U.GroundZ = W->GroundNear(FVector(At.X, At.Y, L->Cities[City].Center().Z), 130.f); }
	}
	U.Pos.Z = U.GroundZ;
	U.MaxHP = U.HP = Stats(Kind).HP;
	U.FireCD = FMath::FRandRange(0.5f, 3.f);
	U.ThinkCD = FMath::FRandRange(0.f, 0.5f);
	U.Anim = FMath::FRandRange(0.f, 6.f);
	U.Id = NextId++;
	if (NextId == 0) { NextId = 1; }
	U.bDirty = true;
	ById.Add(U.Id, I);
	return I;
}

void AEyeHorde::FreeUnit(int32 I)
{
	FUnit& U = Units[I];
	if (!U.bUsed) { return; }
	if (const int32* Was = ById.Find(U.Id); Was && *Was == I) { ById.Remove(U.Id); }   // (Claude di Simo) solo se il numero e' davvero suo
	U.bUsed = false;
	U.bAlive = false;
	U.Real.Reset();
	U.RealTank.Reset();
	// i pezzi spariscono
	for (int32 k = 0; k < CubesPer; ++k) { CubeXf[I * CubesPer + k] = Hidden; }
	for (int32 k = 0; k < SpheresPer; ++k) { SphereXf[I * SpheresPer + k] = Hidden; }
	for (int32 k = 0; k < CylsPer; ++k) { CylXf[I * CylsPer + k] = Hidden; }
	for (int32 k = 0; k < GlowsPer; ++k) { GlowXf[I * GlowsPer + k] = Hidden; }
	FreeUnits.Add(I);
}

int32 AEyeHorde::SpawnSquad(int32 City, uint8 Side, int32 Count, const FVector& At0, const FVector& Toward, bool bTanks, bool bDrop, float Step)
{
	FVector At = At0;
	// (Claude di Manu) un carro non compare mai dentro lo scudo di un altro: si mette fuori, davanti al bordo
	if (bTanks)
	{
		if (const EyeCityShield::FDome* Dm = EyeCityShield::Over(this, At, Side))
		{
			FVector Aw = (At - Dm->C).GetSafeNormal2D();
			if (Aw.IsNearlyZero()) { Aw = FVector::ForwardVector; }
			At = Dm->C + Aw * (Dm->R + 2500.f);
			At.Z = Ground(At);
		}
	}
	int32 Q = -1;
	for (int32 i = 0; i < Squads.Num(); ++i) { if (!Squads[i].bUsed) { Q = i; break; } }
	if (Q < 0) { Q = Squads.AddDefaulted(); }
	FSquad& S = Squads[Q];
	S = FSquad();
	S.bUsed = true;
	S.City = City;
	S.Side = Side;
	S.bTanks = bTanks;
	S.Anchor = At;
	S.Goal = At;
	S.Heading = (Toward - At).GetSafeNormal2D();
	if (S.Heading.IsNearlyZero()) { S.Heading = FVector::ForwardVector; }
	S.Mode = Attack;
	const FVector Side2(-S.Heading.Y, S.Heading.X, 0.f);
	int32 Made = 0;
	for (int32 k = 0; k < Count; ++k)
	{
		uint8 Kind = EyeHordeKind::Rifle;
		if (bTanks) { Kind = EyeHordeKind::Tank; }
		else if (k == 0) { Kind = (Side != Neutral && FMath::FRand() < 0.5f) ? EyeHordeKind::Banner : EyeHordeKind::Officer; }
		else if (k == 3) { Kind = EyeHordeKind::Heavy; }
		else if (k == 6 && Side != Neutral) { Kind = EyeHordeKind::Rocket; }
		else if (k == 9 && (City >= 0 || FMath::FRand() < 0.5f)) { Kind = EyeHordeKind::Sniper; }
		const float Lat = bTanks ? (k % 2 ? 1.f : -1.f) * 550.f : ((k % 2) ? 1.f : -1.f) * FMath::Min(120.f, Step * 0.7f);
		const float Back = bTanks ? -(k / 2) * 1000.f : -(k / 2) * Step;
		FVector P = At + Side2 * Lat + S.Heading * Back + (bDrop ? FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 0.f) : FVector::ZeroVector);
		const int32 I = NewUnit(Side, Kind, P, Q, City);
		if (I < 0) { break; }
		Units[I].Slot = (uint8)k;
		Units[I].Yaw = S.Heading.Rotation().Yaw;
		++Made;
	}
	S.Members = Made;
	S.Start = Made;   // (Claude di Manu) per sapere quando la squadra e' decimata
	if (Made == 0) { S.bUsed = false; return -1; }
	return Q;
}

void AEyeHorde::ServerTick(float Dt)
{
	AEyeWar* War = AEyeWar::Get(this);
	// i comandanti delle citta' vive: ogni 3 secondi (a turno)
	for (int32 k = 0; k < LiveCities.Num(); ++k)
	{
		float& T = CityTimers.FindOrAdd(-1 - LiveCities[k]);
		T -= Dt;
		if (T <= 0.f) { T = 3.f; Commander(LiveCities[k], 3.f); }
	}
	MusterTick();
	// le squadre
	for (int32 q = 0; q < Squads.Num(); ++q) { if (Squads[q].bUsed) { ThinkSquad(q, Dt); } }
	// i soldati
	RealCount = 0;
	RealTanks = 0;
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		FUnit& U = Units[i];
		if (!U.bUsed) { continue; }
		if (!U.bAlive)
		{
			U.DeadTime += Dt;
			FlyDead(U, Dt);
			if (U.DeadTime > (U.Kind == EyeHordeKind::Tank ? 50.f : CorpseTime)) { FreeUnit(i); }
			continue;
		}
		if (U.Real.IsValid()) { ++RealCount; }
		if (U.RealTank.IsValid()) { ++RealTanks; }
		U.ThinkCD -= Dt;
		if (U.ThinkCD <= 0.f) { U.ThinkCD = FMath::FRandRange(0.35f, 0.6f); ThinkUnit(i, Dt); }
		MoveUnit(U, Dt, true);
		if (U.Kind == EyeHordeKind::Sniper)
		{
			U.SightTime = (U.Target >= 0 || U.TargetActor.IsValid()) && U.Vel.Size2D() < 100.f ? U.SightTime + Dt : 0.f;
			if (U.SightTime < 0.85f) { U.FireCD = FMath::Max(U.FireCD, Dt + 0.01f); }
		}
		U.FireCD -= Dt;
		U.Flash = FMath::Max(0.f, U.Flash - Dt);
		U.Recoil = FMath::Max(0.f, U.Recoil - Dt * 6.f);
		if (U.FireCD <= 0.f && (U.Target >= 0 || U.TargetActor.IsValid()) && !U.Real.IsValid() && !U.RealTank.IsValid() && U.Kind != EyeHordeKind::Worker)
		{
			Fire(i);
			const FKindStats& St = Stats(U.Kind);
			U.FireCD = St.Rate * FMath::FRandRange(0.75f, 1.35f);
		}
		else if (FVector CoreAt; U.FireCD <= 0.f && U.Kind != EyeHordeKind::Worker && !U.Real.IsValid() && !U.RealTank.IsValid() && U.Vel.Size2D() < 150.f && CoreInFront(U, CoreAt))
		{
			ShootCore(U, CoreAt);
			U.FireCD = Stats(U.Kind).Rate * FMath::FRandRange(0.9f, 1.8f);
		}
		else if (FVector HeartAt; U.FireCD <= 0.f && U.Dome >= 0 && U.Kind != EyeHordeKind::Worker && !U.Real.IsValid() && U.Vel.Size2D() < 150.f)
		{
			// (Claude di Manu) entrati nella sala, i soldati rompono il generatore: in otto ci mettono una trentina di secondi
			U.FireCD = 0.4f;
			if (const int32 Hp = HeartInFront(U, HeartAt); Hp >= 0)
			{
				ShootCore(U, HeartAt);
				U.FireCD = Stats(U.Kind).Rate * FMath::FRandRange(0.9f, 1.8f);
				AEyeWar::HitBarracks(this, Hp | AEyeWar::HeartBit, EyeConquest::Get(this)->Points[Hp].BarracksMaxHP() * 0.0021f * Stats(U.Kind).Rate / 0.7f, HeartAt, U.Side);
			}
		}
	}
	// (Claude di Simo) chi si spinge per non stare uno dentro l'altro: 40 volte al secondo bastano
	static float ApartDt = 0.f;
	ApartDt = FMath::Min(ApartDt + Dt, 0.1f);
	if (ApartDt >= 0.024f) { KeepApart(ApartDt); ApartDt = 0.f; }
	PromoteTimer -= Dt;
	if (PromoteTimer <= 0.f) { PromoteTimer = 0.4f; Promote(0.4f); }
	SoundBudget = FMath::Min(SoundBudget + Dt * 7.f, 7.f);
	BoomBudget = FMath::Min(BoomBudget + Dt * 1.5f, 3.f);
	if (EyeNet::IsNet(this)) { SendNet(Dt); }
	(void)War;
}

// ----------------------------------------------------------------------
// Il comandante di una citta': chi scende in campo, a ondate
// ----------------------------------------------------------------------
bool AEyeHorde::PostSquad(int32 City, int32 Side, int32 Count, const FVector& At, const FVector& Toward, const FVector* GoTo, const TArray<FVector>* Where)
{
	if (!LiveCities.Contains(City) || Side < 0 || Side >= Sides) { return false; }
	FVector P = At;
	P.Z = Ground(P);
	const int32 Q = SpawnSquad(City, (uint8)Side, Count, P, Toward, false, false);
	if (Q < 0) { return false; }
	Squads[Q].Mode = HoldPos;
	Squads[Q].GoalPoint = -1;
	Squads[Q].Goal = GoTo ? *GoTo : P;
	if (GoTo) { Squads[Q].Path.Reset(); Squads[Q].PathI = 0; Squads[Q].Path.Add(*GoTo); }
	if (Where && Where->Num() > 0)
	{
		// (Claude delle costruzioni) nati a un piano alto: il suolo e' quello li' sotto i loro piedi, non la strada ne' il tetto
		Squads[Q].Anchor = GoTo ? *GoTo : (*Where)[0];
		for (FUnit& U : Units)
		{
			if (!U.bUsed || !U.bAlive || U.Squad != Q) { continue; }
			U.Pos = U.Want = (*Where)[U.Slot % Where->Num()];
			U.GroundZ = U.Pos.Z;
			U.Yaw = (Squads[Q].Goal - U.Pos).Rotation().Yaw;
			U.ThinkCD = 0.f;
		}
	}
	return true;
}

void AEyeHorde::Commander(int32 City, float Dt)
{
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeOff"));   // (prove: nessun soldato in campo)
	if (bOff) { return; }
	AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!War || !L || !L->Cities.IsValidIndex(City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	int32 G[Sides], Alive[Sides], Tanks[Sides], Owned[Sides];
	int32 Sum = 0;
	for (int32 s = 0; s < Sides; ++s) { G[s] = War->TroopsIn(City, s); Sum += G[s]; Alive[s] = 0; Tanks[s] = 0; }
	CityShares(this, City, Owned);
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || U.City != City) { continue; }
		Alive[U.Side] += U.Kind == EyeHordeKind::Tank ? 5 : 1;
		Tanks[U.Side] += U.Kind == EyeHordeKind::Tank ? 1 : 0;
	}
	int32 Present = 0;
	for (int32 s = 0; s < Sides; ++s) { Present += G[s] > 0 ? 1 : 0; }
	// (Claude di Manu) i 280 in campo si dividono fra le citta' vive: chi combatte pesa il triplo di chi e' in pace
	float Weight = 0.f, Mine3 = 1.f, RawSum = 0.f, Raw[Sides];
	for (int32 c : LiveCities)
	{
		int32 N = 0;
		for (int32 s = 0; s < Sides; ++s) { N += War->TroopsIn(c, s) > 0 ? 1 : 0; }
		const float We = N >= 2 ? 3.f : 1.f;
		Weight += We;
		if (c == City) { Mine3 = We; }
	}
	const int32 Cap = FMath::Min(Present >= 2 ? FieldMax : 90, FMath::RoundToInt(FieldMax * Mine3 / FMath::Max(1.f, Weight)));
	for (int32 s = 0; s < Sides; ++s)
	{
		// nessuno schiaccia l'altro solo coi numeri: ogni parte ha fra un terzo e due terzi dei soldati in campo
		Raw[s] = G[s] <= 0 ? 0.f : (Present >= 3 ? FMath::Clamp((float)G[s] / Sum, 0.24f, 0.5f) : (Present == 2 ? FMath::Clamp((float)G[s] / Sum, 0.38f, 0.62f) : 1.f));
		RawSum += Raw[s];
	}
	int32 Field = 0;
	for (const FUnit& U : Units) { Field += U.bUsed && U.bAlive ? (U.Kind == EyeHordeKind::Tank ? 5 : 1) : 0; }
	const FVector Center = CI.Center();
	for (int32 s = 0; s < Sides; ++s)
	{
		if (G[s] <= 0) { continue; }
		// (Manu) GLI OPERAI: chi ha soldati in campo manda una squadra di operai a ogni caserma distrutta (ogni 30 s)
		{
			float& WT = CityTimers.FindOrAdd(100000 + City * Sides + s);
			if (Time >= WT && Alive[s] >= SquadSize)
			{
				WT = Time + 30.f;
				const int32 Ruin = War->NearestRuin(City, Center, s);
				if (Ruin >= 0 && !HasWorkersFor(Ruin, s))
				{
					// a piedi dalla caserma in piedi piu' vicina; se non ne ha, in capsula vicino al cantiere
					const FVector RuinAt = War->JobFeet(Ruin);
					int32 From = -1;
					float Best = 1e18f;
					for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
					{
						if (PointOwner(this, p) != s || BarracksHP(this, p) <= 0) { continue; }
						const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), RuinAt);
						if (D < Best) { Best = D; From = p; }
					}
					if (From >= 0) { SendWorkers(City, s, Ruin, 6, L->Points[From].BarracksDoor(), false); }
					else
					{
						const FVector Dir = War->ArrivalDir(City, s);
						SendWorkers(City, s, Ruin, 6, RuinAt + Dir * 3500.f, true);
					}
				}
			}
		}
		int32 Coming = 0;
		for (const FMuster& M : Musters) { Coming += M.City == City && M.Side == s ? SquadSize : 0; }
		for (const FSupport& P : Supports) { Coming += P.Kind == 3 && P.Build < 0 && !P.bVisual && (P.Faction & 15) == s && (P.Faction >> 4) - 1 == City ? SquadSize : 0; }
		const int32 Want = FMath::Min(G[s], FMath::RoundToInt(Cap * Raw[s] / FMath::Max(0.01f, RawSum)));
		const int32 Deficit = FMath::Min(Want - Alive[s] - Coming, FieldMax + 12 - Field);
		if (Deficit < SquadSize / 2) { continue; }
		float& Next = CityTimers.FindOrAdd(City * Sides + s);
		if (Time < Next) { continue; }
		const bool bFirst = Alive[s] == 0 && Coming == 0;
		int32 Squ = FMath::Clamp(FMath::RoundToInt(Deficit / (float)SquadSize), 1, bFirst ? 12 : 5);
		const int32 WaveTroops = War->TakeWave(City, s);
		// i punti da guardare (prima il palazzo, poi i forti) e le caserme da cui si puo' uscire
		TArray<int32> Posts, Exits;
		int32 Foreign = 0;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (PointOwner(this, p) != s) { ++Foreign; continue; }
			if (CanMuster(p, s)) { Exits.Add(p); }
			bool bHeld = Musters.ContainsByPredicate([p](const FMuster& M) { return M.Post == p; });
			for (const FSquad& Q : Squads) { bHeld |= Q.bUsed && Q.Members >= 4 && Q.Side == s && Q.Mode == Defend && Q.Duty == DutyGuard && Q.GoalPoint == p; }
			if (!bHeld) { Posts.Add(p); }
		}
		const bool bRules = CityGovernor(this, City) == s;
		const int32 WantTanks = s == Neutral || Present < 2 ? 0 : FMath::Min(3, G[s] / 60);
		(void)Owned;
		// (chi difende manda fuori due squadre su cinque a riprendersi quello che ha perso; chi attacca quattro su cinque)
		auto Goes = [&](int32 k) { return Foreign > 0 && Present >= 2 && (k % 5) < (bRules ? 2 : 4); };
		if (Exits.Num() > 0)
		{
			for (int32 k = 0; k < Squ; ++k)
			{
				int32 Post = -1;
				const bool bGuard = Posts.Num() > 0 && !(k % 2 == 1 && !bRules);
				if (bGuard) { Post = Posts[0]; Posts.RemoveAt(0); }
				const bool bAttack = Post < 0 && Goes(k);
				if (bFirst && Post >= 0)
				{
					// al nostro arrivo le guardie sono gia' al loro posto
					const FPoint& Pt = L->Points[Post];
					const FVector Out = (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D();
					const int32 Q = SpawnSquad(City, (uint8)s, SquadSize, Pt.BarracksDoor() + Out * 700.f, Pt.BarracksDoor() + Out * 1700.f, false, false);
					if (Q >= 0) { Squads[Q].Mode = Defend; Squads[Q].Duty = DutyGuard; Squads[Q].GoalPoint = Post; Squads[Q].Goal = Pt.BarracksDoor(); Squads[Q].Path.Add(Pt.BarracksDoor()); }
					continue;
				}
				// da dove esce: la caserma piu' vicina a dove deve andare
				const FAttack* At = Attacks.Find(City * Sides + s);
				const int32 To = Post >= 0 ? Post : (bAttack && At && At->Target >= 0 ? At->Target : -1);
				int32 From = Exits[k % Exits.Num()];
				if (To >= 0) { for (int32 p : Exits) { if (FVector::DistSquared2D(L->Points[p].BarracksFeet(), L->Points[To].BarracksFeet()) < FVector::DistSquared2D(L->Points[From].BarracksFeet(), L->Points[To].BarracksFeet())) { From = p; } } }
				Muster(City, s, From, Post, bAttack);
			}
			if (Tanks[s] < WantTanks && !(CityShield(this, City) && CityGovernor(this, City) != s))   // (dentro lo scudo nemico escono soldati, non carri)
			{
				const FPoint& Pt = L->Points[Exits[0]];
				const int32 Q = SpawnSquad(City, (uint8)s, 1, Pt.BarracksDoor() + (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D() * 1200.f, Center, true, false);
				if (Q >= 0) { Squads[Q].Mode = Foreign > 0 ? Attack : Defend; Squads[Q].GoalPoint = Foreign > 0 ? -1 : Exits[0]; }
			}
			Next = Time + (bFirst ? 12.f : FMath::FRandRange(34.f, 40.f));
			if (!bFirst && Present >= 2) { War->Announce(FString::Printf(TEXT("RINFORZI DEI %s DALLE CASERME: %d SOLDATI"), SideName(s), Squ * SquadSize), Center, CI.BattleRadius() + 6000.f); }
		}
		else
		{
			// L'ONDATA: dal bordo della battaglia, dalla parte della loro citta' piu' vicina; chi arriva dallo spazio scende in capsula
			const FVector Fwd = s < 3 && EyeFrontline::On(this) ? EyeFrontline::ForwardBase(this, s, City) : FVector::ZeroVector;   // (Claude di Manu) l'incrociatore a terra, o la trincea piu' avanti
			const FVector Dir = !Fwd.IsZero() ? (Fwd - Center).GetSafeNormal2D() : War->ArrivalDir(City, s);
			const FVector Side2(-Dir.Y, Dir.X, 0.f);
			bool bOnPlanet = false;
			for (int32 c : L->PlanetCities[CI.Planet]) { if (c != City) { int32 N[Sides]; CityShares(this, c, N); bOnPlanet |= N[s] > 0; } }
			const bool bDrop = !bOnPlanet || (WaveTroops > 0 && FMath::FRand() < 0.35f);
			// (Claude di Manu) nella guerra infinita i rinforzi partono dalla trincea piu' avanti che si e' presa (se no dal campo)
			const bool bTrench = !Fwd.IsZero();
			const float Edge = bTrench ? FVector::Dist2D(Fwd, Center) + (EyeFrontline::Lines(this, s, City) > 0 ? 900.f : -900.f) : CI.Radius() + (bDrop ? 1500.f : 5000.f);
			for (int32 k = 0; k < Squ; ++k)
			{
				const float Lat = (k - (Squ - 1) * 0.5f) * (bDrop ? 1800.f : 1100.f);
				FVector At = Center + Dir * (Edge + FMath::FRandRange(0.f, 1500.f)) + Side2 * Lat;
				if (bDrop)
				{
					// la capsula scende dal cielo: la squadra nasce quando tocca terra (PlaySupport, tipo 3)
					At.Z = Ground(At);
					FSupport P;
					P.Kind = 3;
					P.From = At + FVector(FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-3000.f, 3000.f), 60000.f);
					P.To = At;
					P.Len = 1.6f + k * 0.25f;
					P.Faction = s | ((City + 1) << 4);
					Supports.Add(P);
					if (AEyeNetState* NS = AEyeNetState::Get(this); NS && EyeNet::IsNet(this)) { NS->Multicast_Support(3, P.From, P.To, (uint8)s); }
				}
				else
				{
					SpawnSquad(City, (uint8)s, SquadSize, At, Center, false, false);
				}
			}
			if (Tanks[s] < WantTanks) { SpawnSquad(City, (uint8)s, 1, Center + Dir * (Edge + 3000.f), Center, true, false); }
			Next = Time + (bFirst ? 12.f : FMath::FRandRange(34.f, 40.f));
			if (!bFirst || Present >= 2) { War->Announce(FString::Printf(TEXT("ONDATA DEI %s SU %s: %d SOLDATI%s"), SideName(s), *CI.Name, Squ * SquadSize, bDrop ? TEXT(" DAL CIELO") : TEXT("")), Center, CI.BattleRadius() + 40000.f); }
		}
		Field += Squ * SquadSize;
	}
	for (int32 s = 0; s < Sides; ++s) { if (G[s] > 0 || Alive[s] > 0) { PlanAttack(City, s); } }   // (Claude di Manu) anche chi e' solo sceso in capsula ha i suoi ordini
	GuardCore(City);
	// (Claude di Manu) I FRONTI IN CAMPAGNA: sulla strada verso ogni citta' accanto di un'altra parte, le due trincee
	// (AEyeWar::UpdateFronts le disegna) e le squadre che le tengono e si sparano attraverso la terra di nessuno
	float& FT = CityTimers.FindOrAdd(200000 + City);
	if (Time >= FT)
	{
		FT = Time + 20.f;
		const int32 Gov = CityGovernor(this, City);
		for (int32 o : CI.Roads)
		{
			const int32 G2 = CityGovernor(this, o);
			if (G2 == Gov) { continue; }
			FVector Front, Dir;
			if (!EyeConquest::FrontAt(*L, City, o, Front, Dir)) { continue; }
			const FVector Perp(-Dir.Y, Dir.X, 0.f);
			TArray<AEyeSurvivor*> Around;
			EyeNet::Survivors(this, Around);
			const bool bSeen = Around.ContainsByPredicate([&Front](const AEyeSurvivor* P) { return P && !P->IsDead() && FVector::Dist2D(P->GetActorLocation(), Front) < 22000.f; });
			for (const int32 s : { Gov, G2 })
			{
				if (s < 0 || s >= Sides || War->TroopsIn(City, s) < SquadSize * 2) { continue; }
				const float Off = s == Gov ? -AEyeWar::FrontBack : AEyeWar::FrontAhead;
				const FVector Line = Front + Dir * Off;
				if (!bSeen || Field > FieldMax) { continue; }   // le trincee si riempiono solo quando un giocatore ci arriva: una squadra per parte
				int32 Near = 0;
				for (const FUnit& U : Units) { if (U.bUsed && U.bAlive && U.Side == s && FVector::DistSquared2D(U.Pos, Line) < 4500.f * 4500.f) { ++Near; } }
				if (Near >= SquadSize / 2) { continue; }
				FVector At = Line + Perp * FMath::FRandRange(-1500.f, 1500.f) - Dir * (s == Gov ? 300.f : -300.f);
				At.Z = Ground(At);
				const int32 Q = SpawnSquad(City, (uint8)s, SquadSize, At, Front, false, false);
				if (Q >= 0) { Squads[Q].Mode = HoldPos; Squads[Q].Goal = At; Squads[Q].GoalPoint = -1; }
			}
		}
	}
	AssignDuties(City);
	(void)Dt;
}

// ----------------------------------------------------------------------
// (Claude di Manu) I COMPITI: prima chi difendeva restava attorno a una bandiera a caso. Ora ogni squadra sa cosa fa:
// una tiene ogni punto, qualcuna porta i rifornimenti da una caserma all'altra, le altre fanno la ronda fra i punti
// e corrono dove attaccano. Chi attacca ha gia' il suo (ChoosePoint).
// ----------------------------------------------------------------------
void AEyeHorde::AssignDuties(int32 City)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	for (int32 s = 0; s < Sides; ++s)
	{
		TArray<int32> Mine;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (PointOwner(this, p) == s) { Mine.Add(p); } }
		TArray<int32> Free;
		TMap<int32, int32> Guards;
		int32 Supply = 0;
		for (int32 q = 0; q < Squads.Num(); ++q)
		{
			FSquad& Q = Squads[q];
			if (!Q.bUsed || Q.City != City || Q.Side != s) { continue; }
			if (Q.Mode != Defend || Q.Leader.IsValid()) { Q.Duty = DutyNone; continue; }
			if (Q.Duty == DutyGuard && !Mine.Contains(Q.GoalPoint)) { Q.Duty = DutyNone; }   // il punto e' caduto: un altro compito
			if (Q.Duty == DutyNone) { Free.Add(q); }
			else if (Q.Duty == DutyGuard) { ++Guards.FindOrAdd(Q.GoalPoint); }
			else if (Q.Duty == DutySupply) { ++Supply; }
		}
		if (Free.IsEmpty() || Mine.IsEmpty()) { continue; }
		// prima il governo, poi i forti, poi i quartieri
		Mine.Sort([L](int32 A, int32 B) { return (uint8)L->Points[A].Kind == (uint8)L->Points[B].Kind ? A < B : L->Points[A].Kind == EPointKind::Government || (L->Points[A].Kind == EPointKind::Fort && L->Points[B].Kind != EPointKind::Government); });
		for (const int32 p : Mine)
		{
			if (Guards.FindRef(p) > 0 || Free.IsEmpty()) { continue; }
			int32 Best = 0;
			for (int32 k = 1; k < Free.Num(); ++k) { if (FVector::DistSquared2D(Squads[Free[k]].Anchor, L->Points[p].BarracksDoor()) < FVector::DistSquared2D(Squads[Free[Best]].Anchor, L->Points[p].BarracksDoor())) { Best = k; } }
			FSquad& Q = Squads[Free[Best]];
			Free.RemoveAt(Best);
			Q.Duty = DutyGuard;
			Q.GoalPoint = p;
			Q.Goal = L->Points[p].BarracksDoor();
			PlanPath(Q, Q.Goal);
		}
		for (const int32 q : Free)
		{
			FSquad& Q = Squads[q];
			const bool bSupply = !Q.bTanks && Mine.Num() >= 2 && Supply < FMath::Max(1, Mine.Num() / 3) && Q.Members >= 6;
			Q.Duty = bSupply ? DutySupply : DutyPatrol;
			Q.Leg = bSupply ? Supply * 4 : q;   // ognuna parte da una tappa diversa
			Q.Wait = 99.f;                      // si muove subito
			if (!bSupply) { continue; }
			++Supply;
			// i portatori: tre operai (che al punto riparano scudo e contraerea), gli altri fanno da scorta
			for (FUnit& U : Units)
			{
				if (!U.bUsed || !U.bAlive || U.Squad != q || U.Kind != EyeHordeKind::Rifle || U.Real.IsValid() || U.Slot < 4 || U.Slot > 7) { continue; }
				U.Kind = EyeHordeKind::Worker;
				U.MaxHP = U.HP = Stats(EyeHordeKind::Worker).HP;
				U.bDirty = true;
			}
		}
	}
}

void AEyeHorde::ThinkDuty(int32 SI, float Dt)
{
	FSquad& Q = Squads[SI];
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(Q.City)) { return; }
	const FCityInfo& CI = L->Cities[Q.City];
	const bool bThere = Q.PathI >= Q.Path.Num();
	// la ronda corre al punto della sua parte che stanno attaccando
	if (Q.Duty == DutyPatrol && ((SI + Frame) % 40) == 0)
	{
		int32 Hot = -1;
		float BestD = 1e18f;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (PointOwner(this, p) != Q.Side) { continue; }
			const FEyeNetFront* F = EyeConquest::Front(this, p);
			if (!F || F->Capper < 0 || F->Capper == Q.Side) { continue; }
			const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), Q.Anchor);
			if (D < BestD) { BestD = D; Hot = p; }
		}
		if (Hot >= 0)
		{
			if (Hot != Q.GoalPoint) { Q.GoalPoint = Hot; Q.Goal = L->Points[Hot].BarracksDoor(); PlanPath(Q, Q.Goal); }
			Q.Wait = 0.f;
			return;
		}
	}
	if (Q.Duty == DutyGuard)
	{
		// scacciata dal posto (un aiuto a un'altra squadra, un assalto): ci torna
		if (bThere && Q.GoalPoint >= 0 && FVector::DistSquared2D(Q.Anchor, L->Points[Q.GoalPoint].BarracksDoor()) > 400.f * 400.f) { Q.Goal = L->Points[Q.GoalPoint].BarracksDoor(); PlanPath(Q, Q.Goal); }
		return;
	}
	if (!bThere || Q.Contact > 0.f) { return; }
	Q.Wait += Dt;
	if (Q.Wait < (Q.Duty == DutySupply ? 6.f : 5.f)) { return; }
	TArray<int32> Mine;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (PointOwner(this, p) == Q.Side) { Mine.Add(p); } }
	if (Mine.IsEmpty()) { Q.Duty = DutyNone; Q.Mode = Attack; Q.GoalPoint = -1; Q.Repath = 0.f; return; }   // persa la citta': si riprende
	if (Q.Duty == DutySupply && Q.Wait < 90.f && (Q.Leg & 1) == 0 && Q.GoalPoint >= 0 && Q.Leg > 0)
	{
		if (AEyeWar* War = AEyeWar::Get(this)) { War->Deliver(Q.GoalPoint, Q.Side); }   // consegnato
	}
	Q.Wait = 0.f;
	++Q.Leg;
	if (Q.Duty == DutySupply)
	{
		// si carica dove la caserma e' in piedi, si consegna al punto che ne ha piu' bisogno
		int32 P = -1;
		float Best = -1e18f;
		for (const int32 p : Mine)
		{
			if (p == Q.GoalPoint) { continue; }
			const int32 HP = BarracksHP(this, p);
			float S = -FVector::Dist2D(L->Points[p].BarracksDoor(), Q.Anchor) / 6000.f;
			if (Q.Leg & 1) { if (HP <= 0) { continue; } S += HP * 0.03f + (L->Points[p].Kind == EPointKind::Government ? 2.f : 0.f); }
			else { S += (100 - HP) * 0.08f + (100 - EyeConquest::ShieldHP(this, p)) * 0.05f + ((p * 7 + Q.Leg * 3 + SI) % 5) * 0.6f; }
			if (S > Best) { Best = S; P = p; }
		}
		if (P < 0) { P = Mine[0]; }
		Q.GoalPoint = P;
		Q.Goal = L->Points[P].BarracksDoor();
	}
	else
	{
		Q.GoalPoint = Mine[(Q.Leg + SI) % Mine.Num()];
		Q.Goal = L->Points[Q.GoalPoint].BarracksDoor();
		if (Mine.Num() == 1)
		{
			// un punto solo: la ronda gira per gli isolati attorno
			const float A = Q.Leg * 72.f;
			Q.Goal = StreetSnap(Q.City, Q.Goal + FRotator(0.f, A, 0.f).Vector() * 4200.f);
		}
	}
	PlanPath(Q, Q.Goal);
}

float AEyeHorde::WatchYaw(const FUnit& U) const
{
	if (!Squads.IsValidIndex(U.Squad)) { return U.Yaw; }
	const FSquad& Q = Squads[U.Squad];
	if (Q.Mode == HoldPos || Q.Mode == Follow) { return Q.Heading.Rotation().Yaw; }
	const FLayout* L = EyeConquest::Get(this);
	const bool bPoint = L && L->Points.IsValidIndex(Q.GoalPoint);
	if (FVector HeartAt; U.Dome >= 0 && HeartInFront(U, HeartAt) >= 0) { return (HeartAt - U.Pos).Rotation().Yaw; }
	if (FVector CoreAt; CoreInFront(U, CoreAt)) { return (CoreAt - U.Pos).Rotation().Yaw; }   // (Claude di Manu) chi e' venuto a rompere il nucleo lo guarda
	if (bPoint && Q.Mode == Attack && !(L->Points[Q.GoalPoint].Contains(U.Pos))) { return (L->Points[Q.GoalPoint].BarracksFeet() - U.Pos).Rotation().Yaw; }   // chi assalta guarda la caserma
	if (bPoint && L->Points[Q.GoalPoint].Contains(U.Pos)) { return L->Points[Q.GoalPoint].BarracksYaw; }   // chi e' dentro guarda il portone
	const FVector Out = U.Pos - (bPoint ? L->Points[Q.GoalPoint].BarracksFeet() : Q.Goal);
	return (Q.PathI < Q.Path.Num() || Out.SizeSquared2D() < 150.f * 150.f) ? U.Yaw : Out.Rotation().Yaw;
}

FString AEyeHorde::DebugDuties() const
{
	int32 N[4] = { 0, 0, 0, 0 }, M[4] = { 0, 0, 0, 0 }, Att = 0, Lead = 0, Front = 0, Work = 0, Moving = 0, All = 0;
	for (const FSquad& Q : Squads)
	{
		if (!Q.bUsed) { continue; }
		if (Q.Leader.IsValid()) { ++Lead; }
		else if (Q.Mode == Attack || Q.Mode == MoveTo || Q.Mode == Retreat) { ++Att; }
		else if (Q.Mode == Build) { ++Work; }
		else if (Q.Mode == HoldPos) { ++Front; }
		else { ++N[Q.Duty & 3]; M[Q.Duty & 3] += Q.Members; }
	}
	for (const FUnit& U : Units) { if (U.bUsed && U.bAlive) { ++All; Moving += U.Vel.Size2D() > 60.f ? 1 : 0; } }
	return FString::Printf(TEXT("squadre: guardia %d (%d uomini), ronda %d (%d), rifornimenti %d (%d), assalto %d, trincea %d, cantieri %d, col generale %d, SENZA COMPITO %d; soldati %d, in movimento %d"),
		N[DutyGuard], M[DutyGuard], N[DutyPatrol], M[DutyPatrol], N[DutySupply], M[DutySupply], Att, Front, Work, Lead, N[DutyNone], All, Moving);
}

// ----------------------------------------------------------------------
// Le squadre: dove vanno
// ----------------------------------------------------------------------
int32 AEyeHorde::SiegePhase(int32 City) const
{
	const AEyeNetState* NS = AEyeNetState::Get(this);
	const FEyeNetCityRound* R = NS ? NS->Conquest.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City && X.Winner == 255; }) : nullptr;
	return R ? R->Phase : 0;
}

bool AEyeHorde::IsSiegeTarget(const FSquad& Q, int32 Point) const { return EyeConquest::IsSiegeTarget(this, Q.City, Q.Side, Point); }

int32 AEyeHorde::ChoosePoint(const FSquad& Q) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(Q.City)) { return -1; }
	const FCityInfo& CI = L->Cities[Q.City];
	int32 Best = -1;
	float BestS = -1e9f;
	int32 NotMine = 0;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { NotMine += PointOwner(this, p) != Q.Side ? 1 : 0; }
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		const int32 O = PointOwner(this, p);
		const FEyeNetFront* F = EyeConquest::Front(this, p);
		float S = -FVector::Dist2D(Q.Anchor, Pt.BarracksFeet()) / 4000.f + FMath::FRandRange(0.f, 1.2f);
		if (Q.Mode == Defend)
		{
			if (O != Q.Side) { continue; }
			if (F) { S += (F->Count0 + F->Count1 + F->Count2 + F->Count3) / 6.f + (F->Capper >= 0 ? 3.f : 0.f); }
			if (Pt.Kind == EPointKind::Government) { S += SiegePhase(Q.City) == 3 ? 8.f : 1.5f; }   // all'ultima fase tutti al palazzo
		}
		else
		{
			if (O == Q.Side) { continue; }
			if (Pt.Kind == EPointKind::Fort) { S += 1.f; }
			// (Claude di Manu) L'AI: le squadre si dividono i punti (due o tre per punto, non tutte sullo stesso)
			int32 Already = 0;
			for (const FSquad& O2 : Squads) { Already += (&O2 != &Q && O2.bUsed && O2.Side == Q.Side && O2.City == Q.City && O2.Mode == Attack && O2.GoalPoint == p) ? 1 : 0; }
			if (Already >= 2) { S -= 0.9f * (Already - 1); }
			if (Pt.Kind == EPointKind::Government && NotMine > 1) { S -= 1.5f; }   // il governo per ultimo
			if (F && F->Capper == Q.Side) { S += 1.5f; }
			if (IsSiegeTarget(Q, p)) { S += 6.f; }   // (Claude di Manu) la fase dell'assedio: tutti su quello che serve adesso
		}
		if (S > BestS) { BestS = S; Best = p; }
	}
	return Best;
}

void AEyeHorde::PlanPath(FSquad& Q, const FVector& To)
{
	// PER LE STRADE: da incrocio a incrocio della griglia della citta' (i palazzi stanno dentro i lotti)
	Q.Path.Reset();
	Q.PathI = 0;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(Q.City) || Q.bTanks && false)
	{
		Q.Path.Add(To);
		return;
	}
	const FCityInfo& CI = L->Cities[Q.City];
	const FCity& C = CI.City;
	const float VS = VoxelSize;
	const float Pitch = FGenerator::LotPitch * VS;
	const FVector O((C.Center.X + FGenerator::StreetWidth * 0.5f) * VS, (C.Center.Y + FGenerator::StreetWidth * 0.5f) * VS, 0.f);
	const float Inner = CI.Radius() - 25.f * VS;
	auto Node = [&](const FVector& P) { return FIntPoint(FMath::RoundToInt((P.X - O.X) / Pitch), FMath::RoundToInt((P.Y - O.Y) / Pitch)); };
	auto NodePos = [&](const FIntPoint& N) { return FVector(O.X + N.X * Pitch, O.Y + N.Y * Pitch, 0.f); };
	FVector From = Q.Anchor;
	// fuori dalle case: dritto fino al bordo della citta', verso il punto
	if (FVector::Dist2D(From, CI.Center()) > Inner)
	{
		const FVector Dir = (CI.Center() - From).GetSafeNormal2D();
		const float Dist = FVector::Dist2D(From, CI.Center()) - Inner + 200.f;
		if (FVector::Dist2D(To, CI.Center()) > Inner) { Q.Path.Add(To); return; }   // tutto fuori (i forti)
		From = From + Dir * Dist;
		Q.Path.Add(From);
	}
	if (FVector::Dist2D(To, CI.Center()) > Inner)
	{
		// dalle case verso fuori: all'incrocio piu' vicino, poi dritto
		Q.Path.Add(NodePos(Node(From)));
		Q.Path.Add(To);
		return;
	}
	FIntPoint A = Node(From), B = Node(To);
	const bool bXFirst = (Hash(A.X + B.Y, A.Y + B.X, (uint32)Q.Side * 7u) & 1) != 0;
	Q.Path.Add(NodePos(A));
	FIntPoint N = A;
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const bool bX = (Pass == 0) == bXFirst;
		while ((bX ? N.X != B.X : N.Y != B.Y) && Q.Path.Num() < 64)
		{
			if (bX) { N.X += B.X > N.X ? 1 : -1; } else { N.Y += B.Y > N.Y ? 1 : -1; }
			Q.Path.Add(NodePos(N));
		}
	}
	Q.Path.Add(To);
}

void AEyeHorde::ThinkSquad(int32 SI, float Dt)
{
	FSquad& Q = Squads[SI];
	// chi c'e' ancora
	int32 Members = 0, Fighting = 0;
	FVector Sum = FVector::ZeroVector;
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || U.Squad != SI) { continue; }
		++Members;
		Sum += U.Pos;
		Fighting += (U.Target >= 0 || U.TargetActor.IsValid()) ? 1 : 0;
	}
	Q.Members = Members;
	if (Members == 0) { Q.bUsed = false; return; }
	Q.Contact = Fighting > 0 ? 2.f : FMath::Max(0.f, Q.Contact - Dt);
	// (Claude di Manu) L'AI DELL'ORDA (le squadre decimate le riunisce PlanAttack, Terra/EyeHordeTactics.cpp):
	// una squadra ferma senza nemici corre in aiuto di quella della sua fazione sotto il fuoco li' vicino
	FVector Bomb;
	const bool bAlarm = Q.Mode == HoldPos && !Q.bTanks && EyeSabotage::Ticking(this, Q.Goal, Bomb);   // (costruzioni) c'e' una carica accesa: di corsa li', e non si lascia per aiutare altri
	if (!bAlarm && !Q.Leader.IsValid() && Q.Contact <= 0.f && ((Q.Mode == Defend && Q.Duty != DutyGuard) || Q.Mode == HoldPos) && !Q.bTanks && ((SI + Frame) % 45) == 0)
	{
		int32 Help = -1;
		float BestD = 4500.f * 4500.f;
		for (int32 o = 0; o < Squads.Num(); ++o)
		{
			const FSquad& O = Squads[o];
			if (o == SI || !O.bUsed || O.Side != Q.Side || O.Contact <= 0.f || O.City != Q.City) { continue; }
			const float D = FVector::DistSquared2D(O.Anchor, Q.Anchor);
			if (D < BestD && D > 1200.f * 1200.f) { BestD = D; Help = o; }
		}
		if (Help >= 0)
		{
			Q.Goal = Squads[Help].Anchor;
			PlanPath(Q, Q.Goal);
			Q.Wait = 0.f;
			Q.Repath = 15.f;   // resta li' un po', poi torna ai suoi punti
		}
	}
	// i comandati da un generale
	AEyeSurvivor* Lead = Q.Leader.Get();
	if (Q.Leader.IsValid() && (!Lead || Lead->IsDead())) { Q.Leader.Reset(); Lead = nullptr; Q.Mode = Attack; Q.Repath = 0.f; }
	// la citta' dove sono (chi segue un generale passa da una battaglia all'altra)
	if (((SI + Frame) % 60) == 0 || Q.City < 0)
	{
		const int32 Here = EyeConquest::CityAt(this, Q.Anchor, 8000.f);
		if (Here >= 0 && Here != Q.City && LiveCities.Contains(Here))
		{
			Q.City = Here;
			for (FUnit& U : Units) { if (U.bUsed && U.Squad == SI) { U.City = Here; } }
		}
		else if (Q.City < 0 && !Lead)
		{
			// senza citta' e senza generale: tornano a casa (escono dal campo)
			for (int32 i = 0; i < Units.Num(); ++i) { if (Units[i].bUsed && Units[i].Squad == SI) { FreeUnit(i); } }
			Q.bUsed = false;
			return;
		}
	}
	if (Q.Mode == Follow && Lead)
	{
		const FVector Fwd = Lead->GetActorForwardVector().GetSafeNormal2D();
		const FVector Want = Lead->GetActorLocation() - Fwd * (Q.bTanks ? 1400.f : 650.f) + FVector(-Fwd.Y, Fwd.X, 0.f) * ((SI % 3) - 1) * 500.f;
		const FVector D = Want - Q.Anchor;
		const float Step = FMath::Min(D.Size2D(), 620.f * Dt);
		if (D.Size2D() > 50.f) { Q.Anchor += D.GetSafeNormal2D() * Step; }
		if (D.Size2D() > 400.f) { Q.Heading = FMath::Lerp(Q.Heading, D.GetSafeNormal2D(), FMath::Min(1.f, Dt * 2.f)).GetSafeNormal2D(); }
		else { Q.Heading = Fwd; }
		Q.Goal = Want;
		return;
	}
	// (Manu) gli operai: al cantiere; quando la caserma e' in piedi (o non c'e' piu' niente da rifare) restano a difenderla
	if (Q.Mode == Build)
	{
		Q.Repath -= Dt;
		if (Q.Repath <= 0.f)
		{
			Q.Repath = 3.f;
			const AEyeWar* War = AEyeWar::Get(this);
			if (Q.GoalPoint < 0 || (War && War->JobAt(Q.GoalPoint, Q.Side) == AEyeWar::JobNone))   // (Claude di Manu) finito tutto: il prossimo lavoro
			{
				const int32 P = War ? War->NearestRuin(Q.City, Q.Anchor, Q.Side) : -1;
				const FLayout* L = EyeConquest::Get(this);
				if (P >= 0 && L)
				{
					Q.GoalPoint = P;
					Q.Goal = War->JobFeet(P);
					PlanPath(Q, Q.Goal);
				}
				else { Q.Mode = HoldPos; }
			}
		}
	}
	// scegliere dove andare
	Q.Repath -= Dt;
	if (Q.Mode == Defend && Q.Duty != DutyNone && !Q.Leader.IsValid()) { ThinkDuty(SI, Dt); }
	else if (Q.Mode == Attack && !Q.Leader.IsValid() && Q.City >= 0) {}   // dove andare lo dice il piano d'attacco
	else if ((Q.Mode == Attack || Q.Mode == Defend) && Q.Repath <= 0.f)
	{
		Q.Repath = FMath::FRandRange(6.f, 10.f);
		const bool bStale = Q.GoalPoint < 0 || (Q.Mode == Attack && PointOwner(this, Q.GoalPoint) == Q.Side) || (Q.Mode == Defend && PointOwner(this, Q.GoalPoint) != Q.Side);
		if (bStale || FMath::FRand() < 0.15f || (Q.Mode == Attack && !IsSiegeTarget(Q, Q.GoalPoint)))
		{
			int32 P = ChoosePoint(Q);
			if (P < 0)
			{
				Q.Mode = Q.Mode == Attack ? Defend : Attack;
				P = ChoosePoint(Q);
			}
			if (P >= 0 && P != Q.GoalPoint)
			{
				Q.GoalPoint = P;
				const FLayout* L = EyeConquest::Get(this);
				Q.Goal = L->Points[P].BarracksDoor();
				PlanPath(Q, Q.Goal);
				// (Claude di Manu) L'AI: L'AGGIRAMENTO. All'attacco una squadra su due non va dritta: arriva sul punto dal fianco,
				// mentre l'altra lo tiene sotto il fuoco da davanti (a destra o a sinistra, secondo la squadra)
				if (Q.Mode == Attack && !Q.bTanks && !Q.Leader.IsValid() && (SI % 2) == 1 && Q.Path.Num() >= 1)
				{
					const FVector Dir = (Q.Goal - Q.Anchor).GetSafeNormal2D();
					if (FVector::Dist2D(Q.Goal, Q.Anchor) > 4000.f && !Dir.IsNearlyZero())
					{
						const float SideSign = ((SI / 2) % 2) ? 1.f : -1.f;
						FVector Flank = Q.Goal - Dir * 1800.f + FVector(-Dir.Y, Dir.X, 0.f) * SideSign * 2600.f;
						Flank = StreetSnap(Q.City, Flank);
						Flank.Z = Q.Goal.Z;
						Q.Path.Insert(Flank, FMath::Max(0, Q.Path.Num() - 1));
					}
				}
			}
		}
	}
	if (Q.Mode == Retreat && Q.Path.Num() == 0) { Q.Path.Add(Q.Anchor); }
	// lungo la strada: in marcia, poi a sbalzi sotto il fuoco (l'ONDATA d'assalto corre avanti, poi si ferma a sparare)
	if (Q.Path.IsValidIndex(Q.PathI))
	{
		const FVector Next = Q.Path[Q.PathI];
		const FVector D = Next - Q.Anchor;
		const float Dist = D.Size2D();
		float Speed = (Q.bTanks ? 420.f : 400.f);
		if (Q.Contact <= 0.f && Q.Mode == Attack && !Q.bTanks) { Speed = 560.f; }   // all'attacco si corre finche' non si vede il nemico
		if (Q.Contact <= 0.f && Q.Mode == Defend && (Q.Duty == DutyPatrol || Q.Duty == DutySupply)) { Speed *= 0.55f; }   // in ronda e coi carichi si cammina
		if (bAlarm) { Speed = 620.f; }
		else if (Q.Contact > 0.f && Q.Mode != Retreat && Q.Mode != MoveTo)
		{
			Q.Rush -= Dt;
			if (Q.Rush < -4.5f) { Q.Rush = FMath::FRandRange(2.5f, 4.f); }
			Speed *= Q.Rush > 0.f ? 1.35f : 0.12f;
		}
		const float Step = FMath::Min(Dist, Speed * Dt);
		if (Dist > 1.f) { Q.Anchor += D / Dist * Step; Q.Heading = FMath::Lerp(Q.Heading, D / Dist, FMath::Min(1.f, Dt * 3.f)).GetSafeNormal2D(); }
		if (Dist < 120.f) { ++Q.PathI; }
	}
	(void)Dt;
}

void AEyeHorde::OnPointCaptured(int32 Point, int32 Side)
{
	int32 n = 0;
	for (FSquad& Q : Squads)
	{
		if (!Q.bUsed || Q.Leader.IsValid()) { continue; }
		if (Q.GoalPoint != Point) { continue; }
		if (Q.Side == Side)
		{
			// la squadra che era dentro resta di guardia, le altre vanno alla prossima
			if (Q.Mode == Attack && !Q.bTanks && n++ == 0) { Q.Mode = Defend; Q.Duty = DutyGuard; }
		}
		else
		{
			// chi lo difendeva: contrattacco (si raduna e torna)
			if (Q.Mode == Defend) { Q.Mode = Attack; Q.Duty = DutyNone; Q.GoalPoint = -1; }
		}
	}
}

// ----------------------------------------------------------------------
// I soldati: bersagli, movimento, fuoco
// ----------------------------------------------------------------------
const AEyeHorde::FLot* AEyeHorde::LotAt(int32 City, const FVector& P) const
{
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || !L->Cities.IsValidIndex(City)) { return nullptr; }
	const FCity& C = L->Cities[City].City;
	const int32 X = FMath::FloorToInt(P.X / VoxelSize), Y = FMath::FloorToInt(P.Y / VoxelSize);
	const int32 LX = FloorDiv(X - C.Center.X, FGenerator::LotPitch), LY = FloorDiv(Y - C.Center.Y, FGenerator::LotPitch);
	const uint64 Key = ((uint64)(uint32)City << 40) ^ ((uint64)(uint32)(LX + 4096) << 20) ^ (uint64)(uint32)(LY + 4096);
	if (const FLot* Found = LotCache.Find(Key)) { return Found; }
	if (LotCache.Num() > 20000) { LotCache.Reset(); }
	FLot Lot;
	const FBuilding Bd = W->GetGen().BuildingAt(C, LX, LY);
	if (Bd.bValid)
	{
		Lot.bValid = true;
		Lot.Min = Bd.Min;
		Lot.Max = Bd.Max;
		Lot.Top = (Bd.Ground + Bd.Height * (1.f - Bd.Ruin * 0.6f)) * VoxelSize;
	}
	else if (const FBuilding Sp = W->GetGen().SprawlLot(FloorDiv(X, FGenerator::LotPitch), FloorDiv(Y, FGenerator::LotPitch)).B; Sp.bValid)
	{
		// (Claude di Manu) fuori dal distretto continua la citta' infinita: anche li' ci sono palazzi da aggirare
		Lot.bValid = true;
		Lot.Min = Sp.Min;
		Lot.Max = Sp.Max;
		Lot.Top = (Sp.Ground + Sp.Height * (1.f - Sp.Ruin * 0.6f)) * VoxelSize;
	}
	else if (FGenerator::IsCapitalBase(C, LX, LY))
	{
		// il porto spaziale della capitale (hangar, caserme, piazzole): la folla ci gira attorno, non ci passa attraverso
		Lot.bValid = true;
		Lot.Min = C.Center + FIntPoint(-3 * FGenerator::LotPitch + FGenerator::StreetWidth, FGenerator::LotPitch + FGenerator::StreetWidth);
		Lot.Max = C.Center + FIntPoint(3 * FGenerator::LotPitch - 1, 5 * FGenerator::LotPitch - 1);
		Lot.Top = (C.Ground + 15) * VoxelSize;
	}
	return &LotCache.Add(Key, Lot);
}

bool AEyeHorde::LineBlocked(int32 City, const FVector& A, const FVector& B) const
{
	for (int32 k = 1; k <= 4; ++k)
	{
		const FVector P = FMath::Lerp(A, B, k / 5.f);
		const FLot* Lot = LotAt(City, P);
		if (!Lot || !Lot->bValid) { continue; }
		const int32 X = FMath::FloorToInt(P.X / VoxelSize), Y = FMath::FloorToInt(P.Y / VoxelSize);
		if (X >= Lot->Min.X && X <= Lot->Max.X && Y >= Lot->Min.Y && Y <= Lot->Max.Y && P.Z < Lot->Top) { return true; }
	}
	return false;
}

FVector AEyeHorde::StreetSnap(int32 City, const FVector& P) const
{
	const FLot* Lot = LotAt(City, P);
	if (!Lot || !Lot->bValid) { return P; }
	const float X = P.X / VoxelSize, Y = P.Y / VoxelSize;
	if (X < Lot->Min.X - 1 || X > Lot->Max.X + 2 || Y < Lot->Min.Y - 1 || Y > Lot->Max.Y + 2) { return P; }
	// fuori dal palazzo, dal lato piu' vicino (2 voxel di margine)
	const float DL = X - (Lot->Min.X - 2), DR = (Lot->Max.X + 3) - X, DD = Y - (Lot->Min.Y - 2), DU = (Lot->Max.Y + 3) - Y;
	const float M = FMath::Min(FMath::Min(DL, DR), FMath::Min(DD, DU));
	FVector Out = P;
	if (M == DL) { Out.X = (Lot->Min.X - 2) * VoxelSize; }
	else if (M == DR) { Out.X = (Lot->Max.X + 3) * VoxelSize; }
	else if (M == DD) { Out.Y = (Lot->Min.Y - 2) * VoxelSize; }
	else { Out.Y = (Lot->Max.Y + 3) * VoxelSize; }
	return Out;
}

int32 AEyeHorde::FindTarget(const FUnit& U, float Range, AActor*& OutActor) const
{
	OutActor = nullptr;
	int32 Best = -1;
	float BestD = Range * Range;
	const int32 CR = FMath::CeilToInt(Range / GridCell);
	const FIntPoint C(FMath::FloorToInt(U.Pos.X / GridCell), FMath::FloorToInt(U.Pos.Y / GridCell));
	int32 Checks = 0;
	// prima vicino, poi piu' lontano (anelli di celle)
	for (int32 Ring = 0; Ring <= CR && Checks < 8; ++Ring)
	{
		for (int32 dy = -Ring; dy <= Ring; ++dy)
		for (int32 dx = -Ring; dx <= Ring; ++dx)
		{
			if (FMath::Max(FMath::Abs(dx), FMath::Abs(dy)) != Ring) { continue; }
			const TArray<int32>* Cell = Grid.Find(C + FIntPoint(dx, dy));
			if (!Cell) { continue; }
			for (int32 i : *Cell)
			{
				const FUnit& T = Units[i];
				if (!T.bAlive || !IsHostile(U.Side, T.Side) || (T.Dome >= 0 && T.Dome != U.Dome)) { continue; }   // chi sta dentro lo scudo non si colpisce da fuori
				const float D = FVector::DistSquared(U.Pos, T.Pos) * (0.6f + 0.4f * FMath::Clamp(T.HP / FMath::Max(1.f, T.MaxHP), 0.f, 1.f));   // (Claude di Manu) finiscono i feriti
				if (D >= BestD) { continue; }
				if (++Checks > 8) { break; }
				if (U.City >= 0 && LineBlocked(U.City, U.Pos + FVector(0, 0, 140), T.Pos + FVector(0, 0, 120))) { continue; }
				BestD = D;
				Best = i;
			}
		}
		if (Best >= 0 && Ring >= 1) { break; }
	}
	// i giocatori nemici attirano il fuoco
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (AEyeSurvivor* P : All)
	{
		if (!P || P->IsDead() || EyeStory::SideOf(P) == U.Side || P->IsInEditor()) { continue; }
		if (P->IsOnHomePlanet() && P->IsSafeFromEnemies()) { continue; }
		const float D = FVector::DistSquared(U.Pos, P->GetActorLocation()) * 1.4f;
		if (D < BestD && !(U.City >= 0 && LineBlocked(U.City, U.Pos + FVector(0, 0, 140), P->GetActorLocation() + FVector(0, 0, 100))))
		{
			BestD = D;
			Best = -1;
			OutActor = P;
		}
	}
	return OutActor ? -1 : Best;
}

void AEyeHorde::ThinkUnit(int32 I, float Dt)
{
	FUnit& U = Units[I];
	NearBase(U);
	U.bHold = false;
	const FKindStats& St = Stats(U.Kind);
	const int32 Previous = U.Target;
	AActor* PreviousActor = U.TargetActor.Get();
	bool bKeep = false;
	if (U.Target >= 0 && Units.IsValidIndex(U.Target) && Units[U.Target].bAlive && FVector::Dist(U.Pos, Units[U.Target].Pos) < St.Range * 1.1f) { bKeep = FMath::FRand() < 0.7f; }
	if (AActor* A = U.TargetActor.Get())
	{
		const AEyeSurvivor* P = Cast<AEyeSurvivor>(A);
		bKeep = P && !P->IsDead() && FVector::Dist(U.Pos, A->GetActorLocation()) < St.Range * 1.1f && FMath::FRand() < 0.8f;
		if (!bKeep) { U.TargetActor.Reset(); }
	}
	if (U.Kind == EyeHordeKind::Worker) { U.Target = -1; U.TargetActor.Reset(); bKeep = true; }   // (Manu) gli operai non sparano
	if (!bKeep)
	{
		AActor* Act = nullptr;
		U.Target = FindTarget(U, St.Range, Act);
		U.TargetActor = Act;
	}
	if (Previous != U.Target || PreviousActor != U.TargetActor.Get()) { U.SightTime = 0.f; }
	// il suo posto: in formazione dietro la guida della squadra, o attorno al punto quando ci e' arrivata
	if (!Squads.IsValidIndex(U.Squad) || !Squads[U.Squad].bUsed) { U.Want = U.Pos; return; }
	const FSquad& Q = Squads[U.Squad];
	const FVector Side2(-Q.Heading.Y, Q.Heading.X, 0.f);
	const bool bAtGoal = (Q.Mode == Attack || Q.Mode == Defend || Q.Mode == HoldPos || Q.Mode == MoveTo || Q.Mode == Build) && FVector::Dist2D(Q.Anchor, Q.Goal) < 1400.f &&
		(Q.Duty < DutyPatrol || Q.PathI >= Q.Path.Num());   // chi e' di passaggio resta in fila
	if (bAtGoal && Q.Mode == Build)
	{
		// gli operai: attorno a quello che c'e' da rifare (i muri, lo scudo, la contraerea), col martello; ogni tanto cambiano posto
		const AEyeWar* War = AEyeWar::Get(this);
		const int32 Job = War ? War->JobAt(Q.GoalPoint, Q.Side) : 0;
		const float A = (U.Slot / (float)FMath::Max(1, Q.Members)) * 2.f * PI + (U.Squad % 5) * 0.4f + FMath::FloorToFloat(Time / 14.f + U.Slot * 0.37f) * 0.9f;
		FVector C = Q.Goal;
		if (War && Job == AEyeWar::JobFlak) { C = War->FlakYard(Q.GoalPoint); }
		FVector2D Dk(FMath::Cos(A), FMath::Sin(A));
		if (C != Q.Goal) { U.Want = C + FVector(Dk.X, Dk.Y, 0.f) * 330.f; }
		else
		{
			// lungo il bordo del rettangolo
			const float Half = War ? War->JobHalf(Q.GoalPoint) + 90.f : 1100.f;
			Dk /= FMath::Max(FMath::Abs(Dk.X), FMath::Abs(Dk.Y));
			U.Want = C + FVector(Dk.X, Dk.Y, 0.f) * Half;
		}
		U.Yaw = (C - U.Want).Rotation().Yaw;
	}
	else if (bAtGoal && PostOf(U, Q, U.Want, U.bHold)) {}   // (Claude di Manu) il suo posto attorno alla caserma (o dentro)
	else if (FVector Bomb; bAtGoal && Q.Mode == HoldPos && !Q.bTanks && EyeSabotage::Ticking(this, Q.Goal, Bomb))
	{
		// (costruzioni) c'e' una carica accesa: tre ci mettono le mani, gli altri le fanno la guardia
		const float A = U.Slot * 2.1f + (U.Squad % 7) * 0.7f;
		U.Want = Bomb + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (U.Slot < 3 ? 190.f : 520.f);
		U.bHold = U.Slot < 3;
	}
	else if (bAtGoal)
	{
		// sparsi attorno alla bandiera, al riparo dietro gli angoli
		const float A = (U.Slot / 12.f) * 2.f * PI + (U.Squad % 7) * 0.7f;
		const float R = (Q.bTanks ? 1600.f : 350.f) + (U.Slot % 4) * 180.f + (U.Squad % 5) * 140.f;
		U.Want = Q.Goal + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R;
		if (Q.City >= 0) { U.Want = StreetSnap(Q.City, U.Want); }
	}
	else
	{
		const bool bOpen = Q.City < 0 || (EyeConquest::Get(this) && FVector::Dist2D(Q.Anchor, EyeConquest::Get(this)->Cities[Q.City].Center()) > EyeConquest::Get(this)->Cities[Q.City].Radius());
		const float Lat = Q.bTanks ? ((U.Slot % 2) ? 1.f : -1.f) * 600.f : ((U.Slot % 2) ? 1.f : -1.f) * (bOpen ? 160.f + (U.Slot / 2) * 110.f : 110.f);
		const float Back = Q.bTanks ? -(U.Slot / 2) * 1100.f : -(U.Slot / 2) * (bOpen ? 170.f : 210.f);
		U.Want = Q.Anchor + Side2 * Lat + Q.Heading * Back;
		if (Q.City >= 0 && !bOpen) { U.Want = StreetSnap(Q.City, U.Want); }
	}
	// Due coppie di ronda. Stesso percorso, ciascuna con un compagno arretrato.
	const bool Contact = U.Target >= 0 || U.TargetActor.IsValid();
	if (bAtGoal && Q.Mode == Defend && Q.GoalPoint < 0 && !Q.Leader.IsValid() && Q.City >= 0 && !Q.bTanks &&
	    Q.Contact <= 0.f && !Contact && U.Kind == EyeHordeKind::Rifle && U.Slot >= 4 && U.Slot <= 8 && U.Slot != 6)
	{
		const float Phase = Time * 0.16f + U.Squad * 0.83f + (U.Slot >= 7 ? PI : 0.f);
		const FVector Radial(FMath::Cos(Phase), FMath::Sin(Phase), 0.f);
		const FVector Next = Q.Goal + Radial * 1550.f - FVector(-Radial.Y,Radial.X,0.f) * ((U.Slot == 5 || U.Slot == 8) ? 320.f : 0.f);
		const FVector Road = StreetSnap(Q.City, Next);
		if (!LineBlocked(Q.City, U.Pos + FVector(0,0,90), Road + FVector(0,0,90))) { U.Want = Road; }
	}
	if (Contact && !U.bHold && !Q.bTanks && U.Kind != EyeHordeKind::Worker && Q.Mode != Build && Q.Mode != HoldPos && !Q.Leader.IsValid())
	{
		const FVector Threat = U.TargetActor.IsValid() ? U.TargetActor->GetActorLocation() : Units[U.Target].Pos;
		const FVector Dir = (Threat-U.Pos).GetSafeNormal2D();
		const FVector Flank(-Dir.Y,Dir.X,0.f);
		const float Range = FVector::Dist2D(Threat,U.Pos);
		if (U.Kind == EyeHordeKind::Sniper && Range > 1800.f && FVector::Dist2D(U.Pos,Q.Anchor)<3800.f)
		{
			U.Want = U.Pos;
		}
		else
		{
			const float SideSign = (U.Slot & 1) ? 1.f : -1.f;
			const bool Wing = U.Slot % 3 == 1;
			FVector Next = U.Want + Flank * SideSign * (Wing ? 780.f : 180.f);
			if (U.Side == 2 && U.Kind != EyeHordeKind::Sniper && U.Kind != EyeHordeKind::Rocket && Range < 2600.f) { Next = Range > 190.f ? Threat - Dir * 130.f + Flank * SideSign * 40.f : U.Pos; }   // (Claude di Simo) gli Fnord vanno addosso
			else if (Range < 850.f || U.Kind == EyeHordeKind::Sniper) { Next = U.Pos - Dir * 490.f + Flank * SideSign * 210.f; }
			if (Q.City >= 0) { Next = StreetSnap(Q.City, Next); }
			if (Q.City < 0 || !LineBlocked(Q.City,U.Pos+FVector(0,0,80),Next+FVector(0,0,80))) { U.Want = Next; }
		}
	}
	(void)Dt;
}

void AEyeHorde::MoveUnit(FUnit& U, float Dt, bool bAuthority)
{
	// un nemico vero: e' lui che si muove; la folla ne copia la posizione
	if (U.Real.IsValid())
	{
		U.Pos = U.Real->GetActorLocation() - FVector(0.f, 0.f, U.Real->GetSimpleCollisionHalfHeight());
		U.Yaw = U.Real->GetActorRotation().Yaw;
		return;
	}
	if (U.RealTank.IsValid())
	{
		U.Pos = U.RealTank->GetActorLocation();
		U.Yaw = U.RealTank->GetActorRotation().Yaw;
		return;
	}
	const FKindStats& St = Stats(U.Kind);
	const FVector D = (bAuthority && U.Base >= 0 ? Route(U, U.Want) : U.Want) - U.Pos;
	const float Dist = D.Size2D();
	const bool bFighting = U.Target >= 0 || U.TargetActor.IsValid();
	float Speed = (U.Kind == EyeHordeKind::Tank ? 480.f : 430.f) * St.Speed;
	if (Dist > 2500.f || (!bFighting && U.Kind != EyeHordeKind::Tank && Dist > 300.f && Squads.IsValidIndex(U.Squad) && Squads[U.Squad].Mode == Attack)) { Speed *= 1.4f; }   // in ritardo, o all'attacco: corre
	if (bFighting && !U.bHold && Dist < 600.f) { Speed *= 0.35f; }
	FVector WantVel = Dist > 40.f ? D / Dist * FMath::Min(Speed, Dist * 3.f) : FVector::ZeroVector;
	WantVel.Z = 0.f;
	U.Vel = FMath::Lerp(U.Vel, WantVel, FMath::Min(1.f, Dt * (U.Kind == EyeHordeKind::Tank ? 1.5f : 5.f)));
	if (bAuthority) { StepUnit(U, Dt); } else { U.Pos += U.Vel * Dt; }
	// il suolo (ogni tanto; in mezzo si scivola)
	U.GroundTimer -= Dt;
	if (U.GroundTimer <= 0.f)
	{
		U.GroundTimer = FMath::FRandRange(0.25f, 0.45f);
		U.GroundZ = Below(U.Pos);
	}
	U.Pos.Z = FMath::Lerp(U.Pos.Z, U.GroundZ, FMath::Min(1.f, Dt * 10.f));
	// guarda il bersaglio, se no dove va
	FVector Look = U.Vel;
	if (U.Target >= 0 && Units.IsValidIndex(U.Target)) { Look = Units[U.Target].Pos - U.Pos; }
	else if (AActor* A = U.TargetActor.Get()) { Look = A->GetActorLocation() - U.Pos; }
	if (Look.SizeSquared2D() > 100.f)
	{
		const float WantYaw = Look.Rotation().Yaw;
		U.Yaw = FMath::FixedTurn(U.Yaw, WantYaw, (U.Kind == EyeHordeKind::Tank ? 45.f : 360.f) * Dt);
		U.AimPitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Look.Z, Look.Size2D())), -30.f, 30.f);
	}
	else if (bAuthority && U.Kind != EyeHordeKind::Worker && U.Kind != EyeHordeKind::Tank)
	{
		U.Yaw = FMath::FixedTurn(U.Yaw, WatchYaw(U), 80.f * Dt);   // al suo posto: sorveglia fuori
		U.AimPitch = FMath::FInterpTo(U.AimPitch, 0.f, Dt, 2.f);
	}
	// si accuccia per sparare quando e' fermo
	const float WantCrouch = (bFighting && U.Vel.Size2D() < 120.f && U.Kind != EyeHordeKind::Tank && (U.Slot % 3) != 0) ? 1.f : 0.f;
	U.Crouch = FMath::FInterpTo(U.Crouch, WantCrouch, Dt, 5.f);
	U.Anim += U.Vel.Size2D() * Dt * 2.f * PI / (EyeBody::Cycle(U.Vel.Size2D()) * (U.Kind == EyeHordeKind::Heavy ? 1.18f : 1.f));   // il piede in appoggio non scivola
	U.FlightPhase += Dt * FMath::Clamp(U.Vel.Size2D()/300.f,0.f,1.f);
	(void)bAuthority;
}

int32 AEyeHorde::CountInside(int32 City, int32 Side, bool bTanks) const
{
	const EyeCityShield::FDome D = EyeCityShield::Shape(this, City);
	int32 N = 0;
	for (const FUnit& U : Units) { N += U.bUsed && U.bAlive && U.Side == Side && (bTanks ? U.Kind == EyeHordeKind::Tank : U.Kind != EyeHordeKind::Worker) && EyeCityShield::Depth(D, U.Pos) < 0.99 ? 1 : 0; }
	return N;
}

void AEyeHorde::DumpSquads(int32 Side, const FVector& At) const
{
	UE_LOG(LogTemp, Display, TEXT("EyeSquadre: citta' vive %d, in volo %d"), LiveCities.Num(), Supports.Num());
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		const FSquad& Q = Squads[q];
		if (!Q.bUsed || Q.Side != Side || FVector::Dist2D(Q.Anchor, At) > 40000.f) { continue; }
		UE_LOG(LogTemp, Display, TEXT("EyeSquadre: %d citta' %d modo %d uomini %d carri %d punto %d a %.0f m, meta a %.0f m, passi %d/%d"), q, Q.City, (int32)Q.Mode, Q.Members, Q.bTanks ? 1 : 0, Q.GoalPoint, FVector::Dist2D(Q.Anchor, At) / 100.f, FVector::Dist2D(Q.Goal, At) / 100.f, Q.PathI, Q.Path.Num());
	}
}

FString AEyeHorde::WhereAre(int32 Side, const FVector& At) const
{
	FString Out;
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		const FSquad& Q = Squads[q];
		if (!Q.bUsed || Q.Side != Side || Q.bTanks || FVector::Dist(Q.Goal, At) > 900.f) { continue; }
		Out += FString::Printf(TEXT("[squadra %d modo %d guida a %.0f, contatto %.1f:"), q, (int32)Q.Mode, FVector::Dist2D(Q.Anchor, At), Q.Contact);
		for (const FUnit& U : Units) { if (U.bUsed && U.bAlive && U.Squad == q) { const FVector D = U.Pos - At, E = U.Want - At; Out += FString::Printf(TEXT(" %d%s(%.0f %.0f %.0f vuole %.0f %.0f, fermo %.1f)"), U.Slot, U.Real.IsValid() ? TEXT("v") : TEXT(""), D.X, D.Y, D.Z, E.X, E.Y, U.Stuck); } }
		Out += TEXT("]");
	}
	return Out;
}

bool AEyeHorde::CoreInFront(const FUnit& U, FVector& OutAt) const
{
	if (!Squads.IsValidIndex(U.Squad)) { return false; }
	const FSquad& Q = Squads[U.Squad];
	const FLayout* L = EyeConquest::Get(this);
	if (!Q.bUsed || Q.Mode != Attack || Q.GoalPoint >= 0 || !L || !L->Cities.IsValidIndex(Q.City)) { return false; }
	const FVector C = L->Cities[Q.City].CoreFeet();
	if (FVector::DistSquared2D(U.Pos, C) > FMath::Square(1900.f) || !CityShield(this, Q.City) || CityGovernor(this, Q.City) == U.Side) { return false; }
	OutAt = C + FVector(0.f, 0.f, 450.f);
	return true;
}

int32 AEyeHorde::HeartInFront(const FUnit& U, FVector& OutAt) const
{
	if (!Squads.IsValidIndex(U.Squad) || U.Dome < 0 || U.Kind == EyeHordeKind::Tank) { return -1; }
	const FSquad& Q = Squads[U.Squad];
	const AEyeWar* War = AEyeWar::Get(this);
	if (!War || !Q.bUsed || Q.Mode != Attack || Q.GoalPoint != U.Dome || PointOwner(this, U.Dome) == U.Side || HeartHP(this, U.Dome) <= 0) { return -1; }
	const FVector C = War->HeartFeet(U.Dome);
	if (FVector::DistSquared2D(U.Pos, C) > FMath::Square(1100.f)) { return -1; }
	// il cuore delle fazioni: ognuno il suo posto (gli anelli del tempio stanno in alto, la regina in fondo alla pancia)
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const TArray<EyeBase::FSite>* Sites = W ? &EyeBase::Sites(W->GetGen()) : nullptr;
	const int32 Look = Sites && Sites->IsValidIndex(U.Dome) ? (int32)EyeBase::StateOf((*Sites)[U.Dome], U.Dome).Style : 3;
	const bool bNew = Look < 3 && EyeHalls::IsNew(Look, (*Sites)[U.Dome].Size);
	OutAt = C + FVector(0.f, 0.f, bNew ? EyeHalls::HeartOf(Look, (*Sites)[U.Dome].Size).Height * 25.f : 190.f);
	FIntVector V;
	FVector P, N;
	float D = 0.f;
	const FVector Eye = U.Pos + FVector(0.f, 0.f, 140.f), To = OutAt - Eye;
	const bool bWall = W && W->Raycast(Eye, To.GetSafeNormal(), To.Size() - 60.f, V, P, N, D) && (W->GetVoxel(V) & 0x7F) != EyeTerra::HiddenHull;   // (i blocchi nascosti sono il cuore stesso)
	return bWall ? -1 : (int32)U.Dome;   // non attraverso i muri
}

void AEyeHorde::ShootCore(FUnit& U, const FVector& At)
{
	const FRotator R(0.f, U.Yaw, 0.f);
	const bool bTank = U.Kind == EyeHordeKind::Tank;
	const FVector Muzzle = U.Pos + R.RotateVector(bTank ? FVector(560.f, 0.f, 240.f) : FVector(70.f, 12.f, 132.f - U.Crouch * 40.f));
	FVector Hit = At + FVector(FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-250.f, 250.f));
	Hit += (Muzzle - Hit).GetSafeNormal() * 300.f;   // sulla pelle, non al centro
	FVector Skin;
	if (bTank && EyeCityShield::Shot(this, Muzzle, Hit, U.Side, Skin)) { Hit = Skin; EyeCityShield::Touch(this, Hit, nullptr, nullptr); }
	U.Recoil = 1.f;
	U.Flash = 0.08f;
	U.bFiring = true;
	U.NetAge = 0.f;
	Tracer(Muzzle, Hit, U.Side, U.Kind);
	if (UEyeSfx* S = UEyeSfx::Get(this); S && SoundBudget >= 1.f && FVector::Dist(S->GetListener(), Muzzle) < 9000.f)
	{
		SoundBudget -= 1.f;
		S->Play(EyeImpact::SoldierShot(U.Side, U.Kind), Muzzle, 0.6f, FMath::FRandRange(0.95f, 1.05f), 9000.f);
	}
}

void AEyeHorde::Fire(int32 I)
{
	FUnit& U = Units[I];
	const FKindStats& St = Stats(U.Kind);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FVector TP;
	FUnit* T = nullptr;
	AActor* TA = U.TargetActor.Get();
	if (U.Target >= 0 && Units.IsValidIndex(U.Target) && Units[U.Target].bAlive)
	{
		T = &Units[U.Target];
		TP = T->Pos + FVector(0, 0, T->Kind == EyeHordeKind::Tank ? 160.f : 110.f - T->Crouch * 40.f);
	}
	else if (TA) { TP = TA->GetActorLocation() + FVector(0, 0, 40.f); }
	else { U.Target = -1; return; }
	const FRotator R(0.f, U.Yaw, 0.f);
	const FVector Muzzle = U.Kind == EyeHordeKind::Tank ? U.Pos + R.RotateVector(FVector(560.f, 0.f, 240.f)) : U.Pos + R.RotateVector(FVector(70.f, 12.f, 132.f - U.Crouch * 40.f));
	const float Dist = FVector::Dist(Muzzle, TP);
	const bool bMarksman = U.Kind == EyeHordeKind::Sniper;
	if (W && W->IsGeneratedAt(Muzzle) && W->IsGeneratedAt(TP) && !W->LineOfSight(Muzzle,TP))
	{
		U.Target = -1; U.TargetActor.Reset(); U.SightTime = 0.f; return;
	}
	if (Dist > St.Range * 1.15f) { U.Target = -1; U.TargetActor.Reset(); return; }
	U.Recoil = 1.f;
	U.Flash = 0.08f;
	U.bFiring = true;
	++DbgShots[U.Side & 3];
	if (TA) { ++DbgAtPlayer[U.Side & 3]; }
	U.NetAge = 0.f;
	// vicino ai giocatori, contro un giocatore o un nemico vero: proiettili VERI (si schivano, fanno male davvero)
	float NearPlayer = 1e12f;
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (const AEyeSurvivor* P : All) { if (P && !P->IsDead()) { NearPlayer = FMath::Min(NearPlayer, FVector::DistSquared(P->GetActorLocation(), Muzzle)); } }
	const bool bRealTarget = TA != nullptr || (T && (T->Real.IsValid() || T->RealTank.IsValid()));
	const bool bSplash = St.Splash > 0.f;
	// (Claude di Manu) la cannonata di un carro si ferma sullo scudo della citta'
	FVector CitySkin;
	const bool bSkin = U.Kind == EyeHordeKind::Tank && EyeCityShield::Shot(this, Muzzle, TP, U.Side, CitySkin);
	if (D && bRealTarget && !bSkin && NearPlayer < FMath::Square(16000.f))
	{
		const FVector Dir = FMath::VRandCone((TP - Muzzle).GetSafeNormal(), FMath::DegreesToRadians(bMarksman ? 0.32f : 1.6f + Dist / 3000.f));
		const float Spd = bSplash ? 5200.f : (U.Side == 0 ? 9500.f : (U.Side == 1 ? 5200.f : 6200.f));
		if (!bSplash && !bMarksman && (U.Side == 1 || U.Side == 2)) { D->FireRite(Muzzle, TP, U.Side, FMath::Max(St.Damage, U.Kind == EyeHordeKind::Heavy ? 9.f : 14.f) * 0.75f, this, 1.6f + Dist / 3000.f, U.Side); }   // (Claude di Simo) luce e acido
		else D->FireBullet(Muzzle, Dir * Spd, St.Damage * (bSplash ? 0.6f : 0.75f), this, ShotColor(U.Side), bSplash ? St.Splash * 0.6f : 0.f, U.Side < 3 ? U.Side : -1);
	}
	else
	{
		// fra la folla: si tira a sorte (colpito o no), il tracciante si vede lo stesso
		// (fra la folla le battaglie durano minuti, non secondi)
		float Acc = St.Acc * 0.6f * FMath::Clamp(1.2f - Dist / St.Range * 0.7f, 0.2f, 1.f);
		if (T && T->Crouch > 0.5f) { Acc *= 0.65f; }
		if (U.Vel.Size2D() > 200.f) { Acc *= 0.6f; }
		const bool bHit = FMath::FRand() < Acc;
		FVector Hit = TP;
		if (!bHit) { Hit += FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-0.5f, 0.3f)) * (120.f + Dist * 0.03f); }
		if (bSkin) { Hit = CitySkin; EyeCityShield::Touch(this, Hit, nullptr, nullptr); }
		if (bSplash)
		{
			// razzi e cannonate: vicino ai giocatori sono esplosioni vere (buchi nei muri), lontano solo il danno
			if (W && NearPlayer < FMath::Square(9000.f) && BoomBudget >= 1.f && W->IsGeneratedAt(Hit))
			{
				BoomBudget -= 1.f;
				++DbgBooms;
				TGuardValue<int32> ByWho(AEyeWar::BoomSide, U.Side < 3 ? U.Side : -1);   // la loro cupola non ferma i loro cannoni
				W->Detonate(Hit, St.Splash * 0.55f, St.Damage * 0.7f, this);
			}
			else
			{
				Blast(this, Hit, St.Splash / 2.4f, St.Damage, this);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && FVector::DistSquared(Hit, GetActorLocation()) < FMath::Square(250000.f)) { FX->Fireball(Hit, St.Splash * 0.45f); }
			}
		}
		else if (bHit && T)
		{
			++DbgHits[U.Side & 3];
			const bool bClaw = U.Side == 2 && Dist < 420.f;   // (Claude di Simo) da vicino gli Fnord tagliano: fa piu' male
			EyeImpact::FScope Blow(bClaw ? (uint8)EyeImpact::Claw : EyeImpact::SoldierHit(U.Side, U.Kind), 0.85f, Hit - Muzzle);
			// (Claude di Manu) non tutti nello stesso punto: i buchi si vedono sparsi sul corpo
			HitUnit(this, T->Id, St.Damage * (bClaw ? 1.8f : 1.f), Hit + FVector(FMath::FRandRange(-13.f, 13.f), FMath::FRandRange(-13.f, 13.f), FMath::FRandRange(-45.f, 40.f)), this);
		}
		Tracer(Muzzle, Hit, U.Side, U.Kind);
	}
	// il rumore della battaglia: i colpi vicini a chi ascolta (pochi al secondo)
	if (UEyeSfx* S = UEyeSfx::Get(this); S && SoundBudget >= 1.f)
	{
		const float LD = FVector::Dist(S->GetListener(), Muzzle);
		if (LD < 9000.f || (bSplash && LD < 40000.f))
		{
			SoundBudget -= 1.f;
			const FName Voice = EyeImpact::SoldierShot(U.Side, U.Kind);   // (Claude di Simo) ognuno col suo
			if (U.Kind == EyeHordeKind::Tank) { S->PlayFar(Voice, Muzzle, 0.9f, FMath::FRandRange(0.94f, 1.03f), 60000.f); }
			else { S->Play(Voice, Muzzle, U.Kind == EyeHordeKind::Rocket ? 0.7f : 0.6f, FMath::FRandRange(0.95f, 1.05f), 9000.f); }
		}
	}
}

void AEyeHorde::Tracer(const FVector& From, const FVector& To, int32 Side, uint8 Kind)
{
	static const bool bNoFx = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNoFx"));
	AEyeTerraFX* FX = bNoFx ? nullptr : AEyeTerraFX::Get(this);
	if (!FX) { return; }
	EyeBlast::Whizz(this, From, To, 32000.f, Kind == EyeHordeKind::Tank || Kind == EyeHordeKind::Rocket);   // (Claude di Manu) se ti sfiora, fischia
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = (PC && PC->PlayerCameraManager) ? PC->PlayerCameraManager->GetCameraLocation() : GetActorLocation();
	const float CD = FMath::Min(FVector::Dist(Cam, From), FVector::Dist(Cam, To));
	if (CD > 45000.f) { return; }
	const FVector Dir = (To - From).GetSafeNormal();
	const float Len = FVector::Dist(From, To);
	const FLinearColor C = ShotColor(Side);
	if (CD < 14000.f && (Side == 1 || Side == 2) && Kind != EyeHordeKind::Tank && Kind != EyeHordeKind::Rocket)
	{
		// (Claude di Simo) da vicino si vede che attacco e': lo sputo ad arco degli Fnord, il dardo di luce dei Fedeli
		const uint8 K = Side == 1 ? EyeShotFx::Pulse : EyeShotFx::Acid;
		if (Side == 2 && Len < 420.f) { return; }   // a quella distanza sono falci
		EyeShotFx::Trail(FX, K, From, To, C, 0, 1, 1.f);
		EyeShotFx::Impact(FX, K, To, -Dir, C, 0, 1);
		return;
	}
	FEyeParticle P;
	const float Streak = FMath::Min(Len, Kind == EyeHordeKind::Tank || Kind == EyeHordeKind::Rocket ? 600.f : 380.f);
	P.Pos = To - Dir * Streak * 0.5f - Dir * FMath::FRandRange(0.f, FMath::Max(0.f, Len - Streak));
	P.Vel = Dir * 9000.f;
	const float Thick = (Kind == EyeHordeKind::Tank ? 26.f : (Kind == EyeHordeKind::Rocket ? 18.f : 5.f)) * (1.f + CD / 20000.f);
	P.Size = FVector(Streak, Thick, Thick);
	P.Rot = Dir.ToOrientationQuat();
	P.Life = 0.07f;
	P.Gravity = 0.f;
	P.Color = C;
	P.Emissive = 50.f;
	FX->Spawn(P, true);
	// la vampata
	if (CD < 20000.f)
	{
		FEyeParticle M;
		M.Pos = From;
		M.Size = FVector(Kind == EyeHordeKind::Tank ? 90.f : 16.f);
		M.Life = 0.05f;
		M.Gravity = 0.f;
		M.Color = FLinearColor(1.f, 0.6f, 0.25f);
		M.Emissive = 40.f;
		M.Flags = EyeFX::Shrink;
		FX->Spawn(M, true);
	}
}

float AEyeHorde::HitMul(int32 Id) const
{
	const int32* I = ById.Find((uint16)Id);
	if (!I || EyeImpact::Now().Hit == EyeImpact::None || Units[*I].Real.IsValid()) { return 1.f; }   // (quello vero se lo conta da se')
	const EyeImpact::FStyle& S = EyeImpact::Style(EyeImpact::Now().Hit);
	return Units[*I].Kind == EyeHordeKind::Tank ? S.Armor : (Units[*I].Side == 2 ? S.Bug : S.Flesh);
}

void AEyeHorde::FlyDead(FUnit& U, float Dt)
{
	if (U.Kind == EyeHordeKind::Tank) { return; }
	const bool bWas = U.Fly.bOn;
	EyeImpact::Fly(this, U.Pos, U.Fly, Dt);
	if (bWas) { U.Vel = U.Fly.bOn ? FVector(U.Fly.Vel.X, U.Fly.Vel.Y, 0.f) : FVector::ZeroVector; }   // viaggia nel pacchetto: vola anche dagli altri
	if (U.Fly.Hit) { EyeImpact::Smoulder(this, U.Fly.Hit, U.Pos + FVector(0, 0, 45.f), U.DeadTime, Dt); }
}

void AEyeHorde::KillUnit(int32 I, const FVector& Dir, bool bCount)
{
	FUnit& U = Units[I];
	if (!U.bAlive) { return; }
	U.bAlive = false;
	U.bLaid = false; U.Torn = 0.f;
	U.DeadTime = 0.f;
	static const bool bTellDead = FParse::Param(FCommandLine::Get(), TEXT("EyeCantiereTest"));
	if (bTellDead && U.Side == 1)
	{
		// (prova del cantiere) chi gli stava piu' vicino, e cosa faceva la sua squadra
		float Near = 1e9f; int32 Who = -1;
		for (int32 o = 0; o < Units.Num(); ++o) { if (Units[o].bUsed && Units[o].bAlive && Units[o].Side != U.Side) { const float D = FVector::Dist(Units[o].Pos, U.Pos); if (D < Near) { Near = D; Who = o; } } }
		const FSquad* Sq = Squads.IsValidIndex(U.Squad) ? &Squads[U.Squad] : nullptr;
		UE_LOG(LogTemp, Display, TEXT("EyeCaduto: tipo %d squadra %d (modo %d, compito %d, punto %d, uomini %d), nemico piu' vicino a %.0f tipo %d, vero %d"), (int32)U.Kind, U.Squad, Sq ? (int32)Sq->Mode : -1, Sq ? (int32)Sq->Duty : -1, Sq ? Sq->GoalPoint : -1, Sq ? Sq->Members : -1, Near, Who >= 0 ? (int32)Units[Who].Kind : -1, U.bRealFlag ? 1 : 0);
	}
	++DbgDead[U.Side & 3];
	U.FallDir = Dir.GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : Dir.GetSafeNormal2D();
	// (Claude di Simo) sbalzato via dal colpo (Terra/EyeImpact); da chi e' entrato la spinta arriva col pacchetto
	const FVector Sent = EyeNet::IsClient(this) ? U.Vel : FVector::ZeroVector;
	U.Vel = FVector::ZeroVector;
	U.Fly = EyeImpact::FFlight();
	if (U.Kind != EyeHordeKind::Tank)
	{
		if (const EyeImpact::FNow& N = EyeImpact::Now(); N.Hit != EyeImpact::None)
		{
			EyeImpact::Throw(U.Fly, N, U.FallDir, U.Pos.X, U.Kind == EyeHordeKind::Heavy ? 0.8f : 1.f);
			U.Vel = FVector(U.Fly.Vel.X, U.Fly.Vel.Y, 0.f);
			if (EyeImpact::Style(N.Hit).Push > 0.f) { if (const FVector Way = U.Vel.GetSafeNormal2D(); !Way.IsNearlyZero()) { U.FallDir = Way; } }
		}
		else if (Sent.Size2D() > 90.f)
		{
			U.FallDir = Sent.GetSafeNormal2D();
			U.Fly.Vel = Sent + FVector(0.f, 0.f, Sent.Size2D() * 0.35f);
			U.Fly.Spin = Sent.Size2D() * 0.2f;
			U.Fly.bOn = true;
		}
	}
	U.NetAge = 99.f;
	if (bCount && !EyeNet::IsClient(this))
	{
		if (AEyeWar* War = AEyeWar::Get(this)) { War->OnUnitLost(U.City, U.Side, U.Kind == EyeHordeKind::Tank ? 5 : 1); }
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = (PC && PC->PlayerCameraManager) ? PC->PlayerCameraManager->GetCameraLocation() : GetActorLocation();
	const float CD = FVector::Dist(Cam, U.Pos);
	if (FX && CD < 30000.f)
	{
		if (U.Kind == EyeHordeKind::Tank)
		{
			FX->Fireball(U.Pos + FVector(0, 0, 200), 420.f);
			FX->Smoke(U.Pos + FVector(0, 0, 250), 8, 260.f, FLinearColor(0.08f, 0.08f, 0.08f), 8.f, 120.f);
		}
		else if (U.Side == 2) { HordeBlood(FX, U.Pos + FVector(0, 0, 110), Dir, CD < 8000.f ? 6 : 3, FLinearColor(0.2f, 0.35f, 0.05f)); }
		else { HordeBlood(FX, U.Pos + FVector(0, 0, 110), Dir, CD < 8000.f ? 6 : 3, FLinearColor(0.45f, 0.02f, 0.02f)); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this); S && CD < 6000.f && FMath::FRand() < 0.5f)
	{
		S->Play(U.Kind == EyeHordeKind::Tank ? TEXT("explosion_near") : (U.Side == 2 ? TEXT("spider_death") : TEXT("human_death")), U.Pos, 0.6f, FMath::FRandRange(0.85f, 1.15f), 6000.f);
	}
	U.bDirty = true;   // i caduti diventano piu' scuri
}

// ----------------------------------------------------------------------
// I colpi
// ----------------------------------------------------------------------
bool AEyeHorde::RayHit(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit, int32& OutId, int32 IgnoreSide)
{
	const AEyeHorde* H = Get(Ctx);
	if (!H) { return false; }
	float Best = MaxDist;
	bool bAny = false;
	for (const FUnit& U : H->Units)
	{
		if (!U.bUsed || U.bRealFlag || U.Real.IsValid() || U.RealTank.IsValid() || U.Side == IgnoreSide) { continue; }
		const bool bTank = U.Kind == EyeHordeKind::Tank;
		if (!U.bAlive)
		{
			// (Claude di Manu) i caduti vicini si colpiscono ancora: il corpo steso
			if (bTank || !U.bLaid || U.DeadTime < 0.6f || U.DeadTime > CorpseTime - 4.f || U.LaidRoot.GetScale3D().X < 0.3f || FVector::DistSquared(U.Pos, Start) > FMath::Square(5000.f)) { continue; }
			FVector P1, P2;
			FMath::SegmentDistToSegmentSafe(Start, Start + Dir * Best, U.LaidRoot.TransformPosition(FVector(0, 0, 14.f)), U.LaidRoot.TransformPosition(FVector(0, 0, U.Side == 1 || U.Side == 2 ? 125.f : 168.f)), P1, P2);
			const float Al = FVector::Dist(Start, P1);
			if (FVector::Dist(P1, P2) < 30.f && Al < Best) { Best = Al; OutHit = P1; OutId = U.Id; bAny = true; }
			continue;
		}
		const FVector C = U.Pos + FVector(0, 0, bTank ? 150.f : 105.f - U.Crouch * 35.f);
		const float Rad = bTank ? 330.f : 42.f;
		const FVector To = C - Start;
		const float Along = FVector::DotProduct(To, Dir);
		if (Along < 0.f || Along > Best) { continue; }
		const float Off = (To - Dir * Along).Size();
		// il corpo: un po' piu' alto che largo (anche la testa)
		const float Up = FMath::Abs(FVector::DotProduct(To - Dir * Along, FVector::UpVector));
		if (Off < Rad || (!bTank && Up < 85.f && Off < 52.f))
		{
			Best = Along;
			OutHit = Start + Dir * Along;
			OutId = U.Id;
			bAny = true;
		}
	}
	if (const AEyeCitizens* Cz = AEyeCitizens::Get(Ctx)) { bAny |= Cz->RayHit(Start, Dir, Best, OutHit, OutId); }   // gli abitanti
	return bAny;
}

void AEyeHorde::HitUnit(const UObject* Ctx, int32 Id, float Damage, const FVector& Point, AActor* By)
{
	if (Id >= AEyeCitizens::FirstId)
	{
		if (AEyeCitizens* Cz = AEyeCitizens::Get(Ctx)) { Cz->Hit(Id, Point); }
		return;
	}
	AEyeHorde* H = Get(Ctx);
	if (!H) { return; }
	if (EyeNet::IsClient(Ctx))
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(Id, Damage, Point, false, 0.f, EyeImpact::Now().Hit, (uint16)FMath::Clamp(FMath::RoundToInt(EyeImpact::Now().Force * 100.f), 0, 300), EyeImpact::Now().Dir); }
		// subito il sangue (il resto lo decide chi ospita)
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx)) { HordeBlood(FX, Point, FVector::UpVector, 4, FLinearColor(0.45f, 0.02f, 0.02f)); }
		return;
	}
	// (Claude di Simo) i danni per tipo valgono per chi gioca; fra soldati la guerra resta equilibrata com'era
	H->ServerHit(Id, Damage * (By != H ? H->HitMul(Id) : 1.f), Point, false, 0.f);
	(void)By;
}

void AEyeHorde::Blast(const UObject* Ctx, const FVector& Center, float Radius, float Damage, AActor* By)
{
	if (AEyeCitizens* Cz = AEyeCitizens::Get(Ctx)) { Cz->Blast(Center, Radius); }
	AEyeHorde* H = Get(Ctx);
	if (!H || Damage <= 0.f) { return; }
	if (EyeNet::IsClient(Ctx))
	{
		// le esplosioni di chi e' entrato: la folla la comanda chi ospita
		if (!EyeNet::IsApplying())
		{
			if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1, Damage, Center, true, Radius, EyeImpact::Now().Hit, (uint16)FMath::Clamp(FMath::RoundToInt(EyeImpact::Now().Force * 100.f), 0, 300), FVector::ZeroVector); }
		}
		return;
	}
	H->ServerHit(-1, Damage, Center, true, Radius);
	(void)By;
}

void AEyeHorde::FieldTouch(const FVector& At, float R, int32 OnlySide, int32 Spare, float Heal, float Daze, bool bOnlyTanks)
{
	for (FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || U.Real.IsValid() || U.RealTank.IsValid() || (OnlySide >= 0 && U.Side != OnlySide) || (int32)U.Side == Spare || (bOnlyTanks && U.Kind != EyeHordeKind::Tank)) { continue; }
		if (FVector::DistSquared(U.Pos, At) > FMath::Square(R)) { continue; }
		if (Heal > 0.f) { U.HP = FMath::Min(U.MaxHP, U.HP + Heal); }
		if (Daze > 0.f) { U.FireCD = FMath::Max(U.FireCD, Daze); U.Crouch = 1.f; U.Vel = FVector::ZeroVector; U.Target = -1; U.TargetActor.Reset(); }
	}
}

void AEyeHorde::ServerHit(int32 Id, float Damage, const FVector& Point, bool bBlast, float Radius)
{
	const EyeImpact::FNow Got = EyeImpact::Read(Damage, bBlast);
	EyeImpact::FScope Hold(Got.Hit, Got.Force, bBlast ? FVector::ZeroVector : Got.Dir);
	if (bBlast)
	{
		if (AEyeWar* W = AEyeWar::Get(this)) { W->ServerBarracksBlast(Point, Radius, Damage); }   // (Manu) le caserme
		AEyeFieldProps::ServerBlast(this, Point, Radius, Damage);   // (Claude di Simo) gli oggetti da campo
		const float Reach = Radius * 2.4f;
		const int32 CR = FMath::CeilToInt(Reach / GridCell);
		const FIntPoint C(FMath::FloorToInt(Point.X / GridCell), FMath::FloorToInt(Point.Y / GridCell));
		TArray<int32> Hit;
		for (int32 dy = -CR; dy <= CR; ++dy)
		for (int32 dx = -CR; dx <= CR; ++dx)
		{
			if (const TArray<int32>* Cell = Grid.Find(C + FIntPoint(dx, dy))) { Hit.Append(*Cell); }
		}
		for (int32 i : Hit)
		{
			FUnit& U = Units[i];
			if (!U.bAlive || U.Real.IsValid() || U.RealTank.IsValid() || U.Side == SpareSide) { continue; }
			const float D = FVector::Dist(U.Pos + FVector(0, 0, 80), Point);
			if (D > Reach) { continue; }
			FVector Skin;
			if (U.Dome >= 0 && AEyeWar::ShieldHit(this, Point, U.Pos + FVector(0, 0, 80), Skin)) { continue; }   // (Claude di Manu) lo scudo li copre
			const float F = FMath::Clamp(1.f - D / Reach, 0.f, 1.f);
			U.HP -= Damage * F * F * (U.Kind == EyeHordeKind::Tank ? 1.5f * EyeImpact::Style(Got.Hit).Armor : 2.f);
			U.Crouch = 1.f;
			BlastWounds(U, Point, F);
			EyeImpact::FScope Near(Got.Hit, Got.Force * FMath::Lerp(0.45f, 1.15f, F));
			if (U.HP <= 0.f) { KillUnit(i, U.Pos - Point, true); }
		}
		return;
	}
	const int32* I = ById.Find((uint16)Id);
	if (!I) { return; }
	FUnit& U = Units[*I];
	if (!U.bAlive) { HitCorpse(U, Point, Got.Dir, Damage); return; }
	if (U.Real.IsValid())
	{
		FPointDamageEvent Ev;
		Ev.Damage = Damage;
		Ev.HitInfo.ImpactPoint = Point;
		Ev.ShotDirection = Got.Dir;
		U.Real->TakeDamage(Damage, Ev, nullptr, this);
		return;
	}
	U.HP -= Damage;
	// (Claude di Manu) si rompono come tutto il resto: saltano i cubetti, e il colpo che uccide porta via un pezzo intero
	const bool bLast = U.HP <= 0.f && U.Kind != EyeHordeKind::Tank;
	AddWound(U, Point, Got.Dir, bLast ? FMath::Clamp(Damage * 0.35f, 22.f, 30.f) : Damage * 0.3f, bLast ? 30.f : 0.f);
	if (U.Kind != EyeHordeKind::Tank) { Chips(U, Point - Got.Dir * 14.f, Got.Dir, bLast ? 14 : 5); }
	U.Crouch = FMath::Max(U.Crouch, 0.6f);
	if (U.HP <= 0.f) { KillUnit(*I, Got.Dir.IsNearlyZero() ? U.Pos - Point + FVector(0, 0, 1) : Got.Dir, true); }
}

// ----------------------------------------------------------------------
// Vicino ai giocatori: nemici veri
// ----------------------------------------------------------------------
void AEyeHorde::Promote(float Dt)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (!D) { return; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	TArray<FVector> Pl;
	for (const AEyeSurvivor* P : All) { if (P && !P->IsDead()) { Pl.Add(P->GetActorLocation()); } }
	{
		// (Claude di Simo) anche attorno ai compagni con un nome: mandati all'attacco lontano da te, trovano nemici veri
		TArray<EyeMates::FView> Mt; EyeMates::EOrder Ord; FVector OrdAt; float Ago;
		if (EyeMates::Views(this, Mt, Ord, OrdAt, Ago) && Ord != EyeMates::Follow) { for (const EyeMates::FView& M : Mt) { Pl.Add(M.E->GetActorLocation()); } }
	}
	auto NearestSq = [&Pl](const FVector& At)
	{
		float B = 1e18f;
		for (const FVector& P : Pl) { B = FMath::Min(B, FVector::DistSquared(P, At)); }
		return B;
	};
	int32 Real = 0, RealT = 0;
	for (const FUnit& U : Units) { Real += (U.bAlive && U.Real.IsValid()) ? 1 : 0; RealT += (U.bAlive && U.RealTank.IsValid()) ? 1 : 0; }
	// (Claude di Simo) UNO ALLA VOLTA, il piu' vicino per primo: un soldato vero costa 10 ms, e chi rinasceva in mezzo a una battaglia
	// ne accendeva dodici nello stesso fotogramma (uno scatto di 170 ms). Gli altri intanto restano nella folla, che si vede e spara.
	static const bool bAllAtOnce = FParse::Param(FCommandLine::Get(), TEXT("EyeTuttiSubito"));   // com'era, per misurare
	int32 Next = -1, Waiting = 0, Gone = 0;
	float NextSq = 1e18f;
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		const FUnit& U = Units[i];
		if (!U.bUsed || !U.bAlive || U.bRealFlag || U.Kind == EyeHordeKind::Worker) { continue; }
		const bool bTank = U.Kind == EyeHordeKind::Tank;
		if (bTank ? RealT >= MaxRealTanks : Real >= MaxRealSoldiers) { continue; }
		const float DSq = NearestSq(U.Pos);
		if (DSq >= FMath::Square(bTank ? RealTankDist : RealDist)) { continue; }
		++Waiting;
		if (DSq < NextSq) { NextSq = DSq; Next = i; }
	}
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		FUnit& U = Units[i];
		if (!U.bUsed || !U.bAlive || U.Kind == EyeHordeKind::Worker) { continue; }
		const bool bTank = U.Kind == EyeHordeKind::Tank;
		const float DSq = NearestSq(U.Pos);
		// gia' vero: e' morto? e' lontano?
		if (U.bRealFlag)
		{
			if (bTank)
			{
				AEyeVehicle* V = U.RealTank.Get();
				if (!V) { U.bRealFlag = false; continue; }
				if (V->IsWrecked()) { KillUnit(i, FVector::UpVector, true); U.RealTank.Reset(); U.bRealFlag = false; continue; }
				U.HP = U.MaxHP * V->GetHealth01();
				if (Squads.IsValidIndex(U.Squad)) { V->SetArmyGoal(U.Want); }
				if (DSq > FMath::Square(UnrealTankDist) && (bAllAtOnce || ++Gone <= 2))
				{ V->Destroy(); U.RealTank.Reset(); U.bRealFlag = false; --RealT; }
			}
			else
			{
				AEyeTerraEnemy* E = U.Real.Get();
				if (!E) { U.bRealFlag = false; continue; }   // il regista l'ha tolto: torna folla
				if (E->IsDead()) { KillUnit(i, FVector::UpVector, true); U.Real.Reset(); U.bRealFlag = false; U.DeadTime = CorpseTime; continue; }   // il corpo vero resta, quello della folla sparisce
				FVector Bomb;
				if (Squads.IsValidIndex(U.Squad)) { E->SetPost(U.Base >= 0 ? Route(U, U.Want) : U.Want, WatchYaw(U), false, U.bHold && Squads[U.Squad].Mode == HoldPos && EyeSabotage::Ticking(this, Squads[U.Squad].Goal, Bomb)); }   // (costruzioni) chi deve togliere una carica ci va e basta
				if (DSq > FMath::Square(UnrealDist) && (bAllAtOnce || ++Gone <= 2))
				{ TakeWounds(U, E); E->Destroy(); U.Real.Reset(); U.bRealFlag = false; --Real; ++DbgDespawns; }
			}
			continue;
		}
		if (!bAllAtOnce && i != Next) { continue; }
		if (bTank)
		{
			if (!(bPuppetFar && Puppets.Num() > 0) && DSq < FMath::Square(RealTankDist) && RealT < MaxRealTanks)
			{
				if (AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, U.Pos + FVector(0, 0, 4.f), U.Yaw))
				{
					const uint8 Team = (uint8)(U.Side < 3 ? EyeTeam::FactionFirst + U.Side : EyeTeam::FactionFirst);
					V->MakeArmy(Team, true, U.Want, SideColor(U.Side));
					{
						TArray<FVector4> Hole;
						const FRotator Turn(0.f, U.Yaw, 0.f);
						for (const FEyeWound& Wd : U.Wounds) { Hole.Add(FVector4(U.Pos + Turn.RotateVector(FVector(Wd.P)), Wd.R)); }
						V->CarryDamage(U.HP / FMath::Max(1.f, U.MaxHP), Hole);
					}
					U.RealTank = V;
					U.bRealFlag = true;
					++RealT;
				}
			}
			continue;
		}
		static const bool bNoReal = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNoReal"));
		if (!bNoReal && !(bPuppetFar && Puppets.Num() > 0) && DSq < FMath::Square(RealDist) && Real < MaxRealSoldiers)
		{
			const bool bHeavy = U.Kind == EyeHordeKind::Heavy || U.Kind == EyeHordeKind::Officer;
			AEyeTerraEnemy* E = D->SpawnEnemy(bHeavy ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, U.Pos + FVector(0, 0, 4.f));
			if (!E) { continue; }
			++DbgSpawns;
			E->SetMarksman(U.Kind == EyeHordeKind::Sniper);
			if (U.Side < 3) { E->SetClassKind((uint8)(1 + U.Id % 3)); E->MakeSoldier(U.Side, false); }   // la stessa classe che si vedeva da lontano
			// (Claude di Simo) da vicino ognuno ha il suo ruolo (Terra/EyeRoles.cpp); un medico ogni squadra
			E->SetSoldierRole(U.Kind == EyeHordeKind::Heavy ? AEyeTerraEnemy::RoleShield : U.Kind == EyeHordeKind::Officer ? AEyeTerraEnemy::RoleOfficer
				: U.Kind == EyeHordeKind::Sniper ? AEyeTerraEnemy::RoleSniper : U.Kind == EyeHordeKind::Rifle && U.Slot == 5 && U.Side < 3 ? AEyeTerraEnemy::RoleMedic : AEyeTerraEnemy::RoleNone);
			E->SetPost(U.Want, U.Yaw, false);
			E->SetActorRotation(FRotator(0.f, U.Yaw, 0.f));
			// le ferite della folla restano
			if (U.HP < U.MaxHP)
			{
				FDamageEvent Ev;
				E->TakeDamage((1.f - U.HP / U.MaxHP) * 60.f, Ev, nullptr, nullptr);
			}
			U.Real = E;
			U.bRealFlag = true;
			U.bGiven = false; U.GiveIn = 0.8f;
			++Real;
		}
	}
	RealCount = Real;
	RealTanks = RealT;
	if (!bAllAtOnce && (Waiting > 1 || Gone > 2) && !(bPuppetFar && Puppets.Num() > 0)) { PromoteTimer = 0.1f; }   // ce ne sono altri: dodici in poco piu' di un secondo
	(void)Dt;
}

// ----------------------------------------------------------------------
// Gli ordini del generale e i rinforzi
// ----------------------------------------------------------------------
int32 AEyeHorde::Command(AEyeSurvivor* By, int32 Faction, uint8 Order, const FVector& At)
{
	if (!By) { return 0; }
	const FVector Me = By->GetActorLocation();
	int32 N = 0;
	if (Order == EyeGeneral::Follow)
	{
		// le 3 squadre piu' vicine (entro 120 m) che non sono gia' di un altro generale, piu' quelle gia' tue
		TArray<TPair<float, int32>> Near;
		for (int32 q = 0; q < Squads.Num(); ++q)
		{
			const FSquad& Q = Squads[q];
			if (!Q.bUsed || Q.Side != Faction || Q.Members == 0) { continue; }
			if (Q.Leader.IsValid() && Q.Leader.Get() != By) { continue; }
			const float D = FVector::Dist2D(Q.Anchor, Me);
			if (D < 12000.f || Q.Leader.Get() == By) { Near.Add({ Q.Leader.Get() == By ? -1.f : D, q }); }
		}
		Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		for (int32 k = 0; k < Near.Num() && k < 4; ++k)
		{
			FSquad& Q = Squads[Near[k].Value];
			Q.Leader = By;
			Q.Mode = Follow;
			Q.Path.Reset();
			++N;
		}
		return N;
	}
	for (FSquad& Q : Squads)
	{
		if (!Q.bUsed || Q.Side != Faction || Q.Leader.Get() != By) { continue; }
		++N;
		switch (Order)
		{
		case EyeGeneral::Attack:
			Q.Mode = MoveTo;
			Q.Goal = At + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 0.f);
			PlanPath(Q, Q.Goal);
			break;
		case EyeGeneral::Hold:
			Q.Mode = HoldPos;
			Q.Goal = Me + FVector(FMath::FRandRange(-400.f, 400.f), FMath::FRandRange(-400.f, 400.f), 0.f);
			PlanPath(Q, Q.Goal);
			break;
		case EyeGeneral::Free:
			Q.Leader.Reset();
			Q.Mode = Q.City >= 0 ? Attack : Retreat;
			Q.Repath = 0.f;
			Q.GoalPoint = -1;
			break;
		default: break;
		}
	}
	return N;
}

void AEyeHorde::LedBy(const AEyeSurvivor* P, int32& OutSquads, int32& OutSoldiers) const
{
	OutSquads = 0;
	OutSoldiers = 0;
	if (!P) { return; }
	if (EyeNet::IsClient(this))
	{
		// chi e' entrato: lo dice il pacchetto (chi guida ogni soldato)
		const APlayerState* PS = P->GetPlayerState();
		const uint8 Me = PS ? (uint8)((PS->GetPlayerId() & 0x7F) + 1) : 0;
		TSet<int32> Sq;
		for (const FUnit& U : Units) { if (U.bUsed && U.bAlive && Me && U.Squad == -1000 - Me) { ++OutSoldiers; } }
		OutSquads = (OutSoldiers + SquadSize - 1) / SquadSize;
		return;
	}
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		if (!Squads[q].bUsed || Squads[q].Leader.Get() != P) { continue; }
		++OutSquads;
		OutSoldiers += Squads[q].Members;
	}
}

void AEyeHorde::SendWorkers(int32 City, int32 Side, int32 Point, int32 Count, const FVector& From, bool bDrop, bool bEscort)
{
	const AEyeWar* War = AEyeWar::Get(this);
	if (!War || War->JobCity(Point) < 0 || Count <= 0) { return; }
	if (!bDrop) { SpawnWorkerSquad(City, (uint8)Side, Point, Count, From); return; }
	FVector To = From;
	To.Z = Ground(To);
	FSupport P;
	P.Kind = 3;
	// (gli operai arrivano sempre: si sceglie un punto di partenza che la contraerea non prende, uguale su tutti i computer)
	for (int32 Try = 0; Try < 60; ++Try)
	{
		P.From = To + FVector(FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-3000.f, 3000.f), 60000.f);
		if (EyeTerra::Hash01(EyeTerra::Hash(FMath::RoundToInt(P.From.X * 0.1f), FMath::RoundToInt(P.From.Y * 0.1f), 0xF1A4u + 3)) > 0.78f) { break; }
	}
	P.To = To;
	P.Len = 1.6f;
	P.Faction = Side | ((City + 1) << 4);
	P.Build = Point;
	P.Workers = Count;
	P.bEscort = bEscort;
	Supports.Add(P);
	if (AEyeNetState* NS = AEyeNetState::Get(this); NS && EyeNet::IsNet(this)) { NS->Multicast_Support(3, P.From, P.To, (uint8)Side); }
}

int32 AEyeHorde::SpawnWorkerSquad(int32 City, uint8 Side, int32 Point, int32 Count, const FVector& At)
{
	const AEyeWar* War = AEyeWar::Get(this);
	if (!War || War->JobCity(Point) < 0) { return -1; }
	const FVector Goal = War->JobFeet(Point);
	const int32 Q = SpawnSquad(City, Side, Count, At, Goal, false, true);
	if (Q < 0) { return -1; }
	for (FUnit& U : Units)
	{
		if (!U.bUsed || U.Squad != Q) { continue; }
		U.Kind = EyeHordeKind::Worker;
		U.MaxHP = U.HP = Stats(EyeHordeKind::Worker).HP;
		U.bDirty = true;
	}
	FSquad& S = Squads[Q];
	S.Mode = Build;
	S.GoalPoint = Point;
	S.Goal = Goal;
	S.Repath = 3.f;
	PlanPath(S, Goal);
	return Q;
}

bool AEyeHorde::HasWorkersFor(int32 Point, int32 Side) const
{
	for (const FSquad& Q : Squads) { if (Q.bUsed && Q.Members > 0 && Q.Mode == Build && Q.GoalPoint == Point && Q.Side == Side) { return true; } }
	for (const FSupport& S : Supports) { if (S.Kind == 3 && S.Build == Point && (S.Faction & 15) == Side) { return true; } }
	return false;
}

bool AEyeHorde::HasGuardFor(int32 Point, int32 Side) const
{
	for (const FSquad& Q : Squads) { if (Q.bUsed && Q.Members >= 5 && Q.Mode == Defend && Q.Duty == DutyGuard && Q.GoalPoint == Point && Q.Side == Side) { return true; } }
	for (const FSupport& S : Supports) { if (S.Kind == 3 && S.bEscort && S.Build == Point && (S.Faction & 15) == Side) { return true; } }
	return false;
}

int32 AEyeHorde::CrewsIn(int32 City, int32 Side) const
{
	int32 N = 0;
	for (const FSquad& Q : Squads) { N += Q.bUsed && Q.Members > 0 && Q.Mode == Build && Q.City == City && Q.Side == Side ? 1 : 0; }
	for (const FSupport& S : Supports) { N += S.Kind == 3 && S.Build >= 0 && (S.Faction & 15) == Side && (S.Faction >> 4) - 1 == City ? 1 : 0; }
	return N;
}

bool AEyeHorde::RedirectWorkers(int32 City, int32 Side, int32 Point)
{
	const AEyeWar* War = AEyeWar::Get(this);
	if (!War || War->JobCity(Point) < 0) { return false; }
	const FVector To = War->JobFeet(Point);
	int32 Best = -1;
	float BestD = 1e18f;
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		const FSquad& Q = Squads[q];
		if (!Q.bUsed || Q.Mode != Build || Q.City != City || Q.Side != Side || Q.Members == 0) { continue; }
		// chi ha gia' finito viene prima, poi la piu' vicina
		const float D = FVector::Dist2D(Q.Anchor, To) + (War->JobAt(Q.GoalPoint, Side) != AEyeWar::JobNone ? 1e6f : 0.f);
		if (D < BestD) { BestD = D; Best = q; }
	}
	if (Best < 0) { return false; }
	FSquad& Q = Squads[Best];
	Q.GoalPoint = Point;
	Q.Goal = To;
	Q.Repath = 3.f;
	PlanPath(Q, To);
	return true;
}

void AEyeHorde::CountInRect(const FVector& Feet, float Half, int32 Out[4]) const
{
	for (int32 s = 0; s < 4; ++s) { Out[s] = 0; }
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || U.Kind == EyeHordeKind::Worker || U.Kind == EyeHordeKind::Tank) { continue; }   // un carro non tiene e non prende una caserma
		const FVector D = U.Pos - Feet;
		if (FMath::Abs(D.X) < Half && FMath::Abs(D.Y) < Half && D.Z > -1300.f && D.Z < 2600.f) { ++Out[U.Side & 3]; }
	}
}

int32 AEyeHorde::ClearFoes(const FVector& P, float Half, int32 Keep)
{
	int32 N = 0;
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		FUnit& U = Units[i];
		if (!U.bUsed || !U.bAlive || U.Side == Keep || FMath::Abs(U.Pos.X - P.X) > Half || FMath::Abs(U.Pos.Y - P.Y) > Half) { continue; }
		++N;
		if (AEyeTerraEnemy* E = U.Real.Get()) { E->TakeDamage(1e5f, FDamageEvent(), nullptr, this); }
		else if (!U.RealTank.IsValid()) { KillUnit(i, U.Pos - P, true); }
	}
	return N;
}

void AEyeHorde::FightersAndWorkersAt(const FVector& P, float R, int32 OutFighters[4], int32 OutWorkers[4], float Up) const
{
	for (int32 s = 0; s < 4; ++s) { OutFighters[s] = 0; OutWorkers[s] = 0; }
	const float RSq = R * R;
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || FVector::DistSquared2D(U.Pos, P) > RSq || FMath::Abs(U.Pos.Z - P.Z) > Up) { continue; }
		if (U.Kind == EyeHordeKind::Worker) { ++OutWorkers[U.Side & 3]; }
		else { OutFighters[U.Side & 3] += U.Kind == EyeHordeKind::Tank ? 3 : 1; }
	}
}

void AEyeHorde::DropIn(int32 City, int32 Side, int32 Count, int32 Tanks, const FVector& At, AEyeSurvivor* Leader)
{
	// le capsule: una per squadra, sparse attorno al punto
	const int32 Squ = Count > 0 ? FMath::Max(1, (Count + SquadSize - 1) / SquadSize) : 0;
	for (int32 k = 0; k < Squ; ++k)
	{
		const float A = k * 2.f * PI / Squ + FMath::FRandRange(-0.3f, 0.3f);
		FVector To = At + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(900.f, 1800.f);
		if (const EyeCityShield::FDome* Dm = EyeCityShield::Over(this, To, Side)) { To = Dm->C + (To - Dm->C).GetSafeNormal2D() * (Dm->R + 900.f + k * 250.f); }   // (Claude di Manu) lo scudo della citta' ferma anche le capsule: si scende fuori
		To.Z = Ground(To);
		FSupport P;
		P.Kind = 3;
		P.From = To + FVector(FMath::FRandRange(-4000.f, 4000.f), FMath::FRandRange(-4000.f, 4000.f), 60000.f);
		P.To = To;
		P.Len = 1.4f + k * 0.3f;
		P.Faction = Side | ((City + 1) << 4);
		P.Done = Leader ? 1 : 0;
		Supports.Add(P);
		if (AEyeNetState* NS = AEyeNetState::Get(this); NS && EyeNet::IsNet(this)) { NS->Multicast_Support(3, P.From, P.To, (uint8)Side); }
		// chi le ha chiamate: le guida lui
		if (Leader) { PendingLeaders.Add(TWeakObjectPtr<AEyeSurvivor>(Leader)); }
	}
	if (Tanks > 0)
	{
		const FVector Fwd = Leader ? Leader->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector;
		FVector Back = At - Fwd * 7000.f;
		Back.Z = Ground(Back);
		const int32 Q = SpawnSquad(City, (uint8)Side, Tanks, Back, At, true, false);
		if (Q >= 0 && Leader) { Squads[Q].Leader = Leader; Squads[Q].Mode = Follow; }
	}
}

// ----------------------------------------------------------------------
// I supporti in volo: capsule, bombardamento, cannoniera
// ----------------------------------------------------------------------
void AEyeHorde::PlaySupport(uint8 Kind, const FVector& From, const FVector& To, int32 Faction, bool bVisual)
{
	// (Manu) 5: l'incrociatore della fazione chiamato sopra una citta' (F12): lo vedono arrivare tutti
	if (Kind == 5)
	{
		if (AEyeSkyWar* SW = AEyeSkyWar::Get(this)) { SW->CallCruiser(Faction, To); }
		return;
	}
	FSupport S;
	S.Kind = Kind;
	S.From = From;
	S.To = To;
	S.Faction = Faction;
	S.Len = Kind == 6 ? 13.f : Kind == 1 ? 6.f : (Kind == 2 ? 7.f : 1.5f);
	S.bVisual = bVisual;   // solo da vedere (chi ospita ha gia' il suo)
	Supports.Add(S);
	if (UEyeSfx* Sfx = UEyeSfx::Get(this))
	{
		if (Kind == 6) { Sfx->PlayFar(TEXT("whistle"), To, 1.f, 0.45f, 90000.f); }
		if (Kind == 1) { Sfx->PlayFar(TEXT("whistle"), To, 1.f, 0.7f, 60000.f); }
		if (Kind == 2) { Sfx->PlayFar(TEXT("jet_pass"), To, 1.f, 0.8f, 80000.f); }
	}
}

void AEyeHorde::UpdateSupports(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const bool bAuth = !EyeNet::IsClient(this);
	for (int32 i = Supports.Num() - 1; i >= 0; --i)
	{
		FSupport& S = Supports[i];
		const bool bVisualOnly = S.bVisual;
		S.T += Dt;
		const float K = FMath::Clamp(S.T / S.Len, 0.f, 1.f);
		// (Claude di Manu) LA CONTRAEREA delle citta': capsule e cannoniere che scendono dove le contraeree sparano ai loro
		// colori possono essere abbattute. Deciso una volta, uguale su tutti i computer (dal punto di partenza e dallo stato).
		if ((S.Kind == 3 || S.Kind == 2) && S.Count == 0)
		{
			S.Count = 1;
			const int32 Side = S.Kind == 3 ? (S.Faction & 15) : (S.Faction & 3);
			const int32 City = EyeConquest::ZoneAt(this, S.To);
			const int32 NF = City >= 0 ? EyeConquest::FlakAgainst(this, City, Side) : 0;
			const float Chance = FMath::Min(S.Kind == 3 ? 0.75f : 0.85f, NF * (S.Kind == 3 ? 0.12f : 0.2f));
			const uint32 H = EyeTerra::Hash(FMath::RoundToInt(S.From.X * 0.1f), FMath::RoundToInt(S.From.Y * 0.1f), 0xF1A4u + S.Kind);
			if (NF > 0 && EyeTerra::Hash01(H) < Chance)
			{
				S.Count = 2;
				S.ShotAt = S.Kind == 3 ? 0.35f + EyeTerra::Hash01(H * 7u + 1u) * 0.3f : 0.3f + EyeTerra::Hash01(H * 7u + 1u) * 0.25f;   // a che punto del volo
			}
		}
		if ((S.Kind == 3 || S.Kind == 2) && S.Count == 2 && K >= S.ShotAt)
		{
			// ABBATTUTA: scoppia in aria, i pezzi cadono in fiamme
			FVector P;
			if (S.Kind == 3) { P = FMath::Lerp(S.From, S.To, K * K); }
			else
			{
				const FVector Dir = (S.To - S.From).GetSafeNormal2D();
				P = FMath::Lerp(S.From - Dir * 30000.f + FVector(0, 0, 9000.f), S.To + Dir * 30000.f + FVector(0, 0, 9000.f), K);
				for (USceneComponent* M : GunRoot) { if (M) { M->SetVisibility(false, true); } }
			}
			if (FX)
			{
				FX->Fireball(P, S.Kind == 2 ? 900.f : 420.f);
				FX->Smoke(P, 10, S.Kind == 2 ? 900.f : 500.f, FLinearColor(0.05f, 0.05f, 0.05f), 9.f, 200.f);
				FX->Sparks(P, FVector::DownVector, 30, FLinearColor(1.f, 0.55f, 0.2f), 2500.f);
				FX->Flash(P, FLinearColor(1.f, 0.6f, 0.25f), 30.f, 20000.f, 0.4f);
			}
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), P, 1.f, S.Kind == 2 ? 0.7f : 1.f, 60000.f); }
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && FVector::Dist2D(Me->GetActorLocation(), S.To) < 60000.f)
			{
				static float LastMsg = -100.f;
				if (Time - LastMsg > 4.f)
				{
					LastMsg = Time;
					Me->ShowMessage(S.Kind == 2 ? TEXT("LA CONTRAEREA HA ABBATTUTO LA CANNONIERA! DISTRUGGI LE TORRETTE DELLA CITTA'") : TEXT("LA CONTRAEREA ABBATTE LE CAPSULE! DISTRUGGI LE TORRETTE DELLA CITTA'"), 3.5f, true);
				}
			}
			if (bAuth && !bVisualOnly && S.Kind == 3)
			{
				// la squadra dentro e' perduta (era gia' contata fra le truppe della citta')
				const int32 Side = S.Faction & 15;
				const int32 City = (S.Faction >> 4) - 1;
				if (AEyeWar* War = AEyeWar::Get(this); War && City >= 0) { War->OnUnitLost(City, Side, S.Build >= 0 ? 0 : SquadSize); }
				if (S.Done == 1 && PendingLeaders.Num() > 0) { PendingLeaders.RemoveAt(0); }
			}
			Supports.RemoveAt(i);
			continue;
		}
		if (S.Kind == 3)
		{
			// LA CAPSULA: una scia di fuoco dal cielo, poi l'impatto e la squadra esce
			const FVector P = FMath::Lerp(S.From, S.To, K * K);
			if (FX)
			{
				FEyeParticle G;
				G.Pos = P;
				G.Size = FVector(140.f, 140.f, 900.f);
				G.Rot = (S.To - S.From).GetSafeNormal().ToOrientationQuat() * FQuat(FVector::RightVector, HALF_PI);
				G.Life = 0.06f;
				G.Gravity = 0.f;
				G.Color = FLinearColor(1.f, 0.55f, 0.2f);
				G.Emissive = 30.f;
				FX->Spawn(G, true);
			}
			if (K >= 1.f)
			{
				if (FX) { FX->Fireball(S.To + FVector(0, 0, 80), 260.f); FX->Smoke(S.To, 6, 240.f, FLinearColor(0.35f, 0.32f, 0.3f), 3.f, 80.f); }
				if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), S.To, 0.8f, 1.2f, 40000.f); }
				if (bAuth && !bVisualOnly)
				{
					const int32 Side = S.Faction & 15;
					const int32 City = (S.Faction >> 4) - 1;
					const FLayout* L = EyeConquest::Get(this);
					const FVector Toward = (L && L->Cities.IsValidIndex(City)) ? L->Cities[City].Center() : S.To + FVector(1000.f, 0.f, 0.f);
					const int32 Q = S.Build >= 0 ? SpawnWorkerSquad(City, (uint8)Side, S.Build, S.Workers, S.To) : SpawnSquad(City, (uint8)Side, SquadSize, S.To, Toward, false, true);
					const AEyeWar* JobWar = AEyeWar::Get(this);
					if (S.bEscort && JobWar && JobWar->JobCity(S.Build) >= 0)
					{
						// LA SCORTA: tiene il rettangolo mentre gli operai lavorano
						const FVector Post = JobWar->JobFeet(S.Build);
						for (int32 k = 0; k < 2; ++k)
						{
							const int32 G = SpawnSquad(City, (uint8)Side, SquadSize, S.To + (Post - S.To).GetSafeNormal2D() * (k ? 500.f : 0.f), Post, false, true);
							if (G >= 0) { FSquad& E = Squads[G]; const bool bCore = (S.Build & AEyeWar::CoreBit) != 0; E.Mode = bCore ? HoldPos : Defend; E.Duty = bCore ? DutyNone : DutyGuard; E.GoalPoint = bCore ? -1 : S.Build; E.Goal = Post; PlanPath(E, Post); }
						}
					}
					if (Q >= 0 && S.Build < 0 && PendingLeaders.Num() > 0 && S.Done == 1)
					{
						if (AEyeSurvivor* Lead = PendingLeaders[0].Get()) { Squads[Q].Leader = Lead; Squads[Q].Mode = Follow; }
						PendingLeaders.RemoveAt(0);
					}
				}
				Supports.RemoveAt(i);
			}
			continue;
		}
		if (S.Kind == 6)
		{
			// (Claude di Simo) I PEZZI DI LUNA: 27 massi infuocati in 11 secondi (From sta sopra To di quanto si allargano), gli stessi su ogni computer
			constexpr int32 Rocks = 27;
			constexpr float Fly = 1.3f, Every = 0.4f;
			const float Wide = FMath::Clamp((float)(S.From.Z - S.To.Z), 2500.f, 9000.f);
			const FVector Slope = FVector(0.35f, 0.25f, 1.f) * 9000.f;
			auto Spot = [&](int32 k)
			{
				const uint32 H = (uint32)FMath::Abs((int32)(S.To.X / 10.0)) * 31u + (uint32)FMath::Abs((int32)(S.To.Y / 10.0)) * 17u + (uint32)k * 101u;
				const float A = EyeTerra::Hash01(H) * 2.f * PI, R = FMath::Sqrt(EyeTerra::Hash01(H * 7u + 3u)) * Wide;
				FVector G = S.To + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
				G.Z = Ground(G);
				return G;
			};
			while (S.Count < Rocks && S.T >= S.Count * Every)
			{
				if (FX)
				{
					FEyeParticle B;
					B.Pos = Spot(S.Count) + Slope;
					B.Vel = -Slope / Fly;
					B.Size = FVector(760.f + 90.f * (S.Count % 5));
					B.Rot = FQuat(FRotator(37.f * S.Count, 61.f * S.Count, 0.f));
					B.Life = Fly;
					B.Gravity = 0.f;
					B.Color = FLinearColor(0.2f, 0.17f, 0.15f);
					FX->Spawn(B, false);
					// la coda di fuoco, dietro il masso
					const FVector Back = Slope.GetSafeNormal();
					const float Big = B.Size.X;
					for (int32 q = 0; q < 7; ++q)
					{
						FEyeParticle C = B;
						C.Pos = B.Pos + Back * Big * (0.45f + q * 0.5f);
						C.Size = FVector(Big * (0.95f - q * 0.12f));
						C.Rot = FQuat(FRotator(23.f * q, 47.f * q + 31.f * S.Count, 0.f));
						C.Color = FLinearColor(1.f, 0.22f - q * 0.025f, 0.02f);
						C.Emissive = 1.6f - q * 0.15f;
						FX->Spawn(C, true);
					}
				}
				++S.Count;
			}
			while (S.Done < S.Count && S.T >= S.Done * Every + Fly)
			{
				FVector G = Spot(S.Done);
				EyeCityShield::FromSky(this, G, -1);   // (Claude di Manu) lo scudo della citta' regge anche i pezzi piccoli
				if (bAuth && !bVisualOnly && W) { W->Detonate(G + FVector(0, 0, 60), 520.f, 320.f, this); }
				if (FX) { FX->Fireball(G, 620.f); FX->Smoke(G, 12, 1100.f, FLinearColor(0.1f, 0.09f, 0.08f), 12.f, 420.f); }
				AEyeSurvivor::Shake(this, G, 0.6f, 9000.f);
				++S.Done;
				if (S.Done == Rocks) { UE_LOG(LogTemp, Display, TEXT("EyeHorde: %d pezzi di luna caduti su %s, larghi %.0f m"), S.Done, *S.To.ToCompactString(), Wide / 100.f); }
			}
			if (S.T > S.Len) { Supports.RemoveAt(i); }
			continue;
		}
		if (S.Kind == 1)
		{
			// IL BOMBARDAMENTO ORBITALE: 10 colpi dal cielo in 6 secondi attorno al punto
			S.Next -= Dt;
			if (S.Next <= 0.f && S.Count < 10 && S.T > 1.2f)
			{
				S.Next = 0.5f;
				const FVector Hit = S.To + FVector(FMath::FRandRange(-1800.f, 1800.f), FMath::FRandRange(-1800.f, 1800.f), 0.f);
				FVector G = Hit;
				G.Z = Ground(Hit);
				EyeCityShield::FromSky(this, G, S.Faction & 3);   // (Claude di Manu) i colpi dell'incrociatore si fermano sullo scudo della citta'
				if (FX)
				{
					FEyeParticle B;
					B.Pos = G + FVector(0, 0, 6000.f);
					B.Size = FVector(12000.f, 160.f, 160.f);
					B.Rot = FQuat(FVector::RightVector, HALF_PI);
					B.Life = 0.25f;
					B.Gravity = 0.f;
					B.Color = SideColor(S.Faction & 3);
					B.Emissive = 60.f;
					FX->Spawn(B, true);
				}
				if (bAuth && !bVisualOnly && W) { W->Detonate(G + FVector(0, 0, 60), 420.f, 260.f, this); }
				else if (FX) { FX->Fireball(G, 380.f); }
				++S.Count;
			}
			if (S.T > S.Len) { Supports.RemoveAt(i); }
			continue;
		}
		if (S.Kind == 2)
		{
			// LA CANNONIERA: passa bassa sulla linea e mitraglia (raffiche rosse dal cielo)
			const FVector Dir = (S.To - S.From).GetSafeNormal2D();
			const FVector Start = S.From - Dir * 30000.f + FVector(0, 0, 9000.f);
			const FVector End = S.To + Dir * 30000.f + FVector(0, 0, 9000.f);
			const FVector P = FMath::Lerp(Start, End, K);
			// (Claude di Simo) il modello vero, lo stesso della cannoniera che si guida (Terra/EyeVehicleGunship.cpp), un po' piu' grande
			const int32 GF = FMath::Clamp((int32)(S.Faction & 3), 0, 2);
			if (GunRoot.Num() == 0) { GunRoot.SetNum(3); }
			if (!GunRoot[GF])
			{
				USceneComponent* Rt = NewObject<USceneComponent>(this);
				Rt->SetupAttachment(RootComponent);
				Rt->SetAbsolute(true, true, true);
				Rt->RegisterComponent();
				Rt->SetWorldScale3D(FVector(1.4f));
				GunRoot[GF] = Rt;
				EyeRobot::AddGunship(GunLook[GF], this, Rt, nullptr, GF);
			}
			GunRoot[GF]->SetVisibility(true, true);
			GunRoot[GF]->SetWorldLocationAndRotation(P - FVector(0.f, 0.f, 280.f), Dir.Rotation() + FRotator(-6.f, 0.f, FMath::Sin(S.T * 2.f) * 8.f));
			EyeRobot::Tick(GunLook[GF], Dt, this);
			// sopra la linea dell'attacco: le raffiche
			const float Along = FVector::DotProduct(P - S.From, Dir);
			const float LineLen = FVector::Dist2D(S.From, S.To);
			S.Next -= Dt;
			if (Along > -2000.f && Along < LineLen + 2000.f && S.Next <= 0.f)
			{
				S.Next = 0.07f;
				FVector G = FVector(P.X, P.Y, 0.f) + Dir * 1500.f + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 0.f);
				G.Z = Ground(G);
				Tracer(P + FVector(0, 0, -200.f), G, S.Faction & 3, EyeHordeKind::Heavy);
				if (FX && FMath::FRand() < 0.3f) { FX->Sparks(G, FVector::UpVector, 4, FLinearColor(1.f, 0.6f, 0.2f), 700.f); }
				if (bAuth && !bVisualOnly)
				{
					ServerHit(-1, 70.f, G, true, 170.f);
					if (D && FMath::FRand() < 0.25f) { D->FireBullet(P + FVector(0, 0, -300.f), (G - P).GetSafeNormal() * 12000.f, 30.f, this, SideColor(S.Faction & 3), 0.f, S.Faction & 3); }
				}
			}
			if (K >= 1.f)
			{
				for (USceneComponent* M : GunRoot) { if (M) { M->SetVisibility(false, true); } }
				Supports.RemoveAt(i);
			}
		}
	}
}

// ----------------------------------------------------------------------
// Rete: chi ospita manda la folla a pezzi; chi e' entrato la ricostruisce
// ----------------------------------------------------------------------
void AEyeHorde::SendNet(float Dt)
{
	static const bool bDbgSec = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"));
	if (bDbgSec && Time - DbgSecAt >= 1.f)
	{
		int32 Speed = 0, OutBps = 0;
		if (const UNetDriver* ND0 = GetWorld()->GetNetDriver()) { for (const UNetConnection* C0 : ND0->ClientConnections) { if (C0) { Speed = C0->CurrentNetSpeed; OutBps = C0->OutBytesPerSecond; } } }
		if (DbgSent < 20 || DbgNotReady > 0) { UE_LOG(LogTemp, Display, TEXT("EyeHordeSec: ospite t=%.0f mandati %d, connessione piena %d, senza giocatori %d, velocita' %d B/s, uscita %d B/s"), Time, DbgSent, DbgNotReady, DbgNoOrigin, Speed, OutBps); }
		DbgSecAt = Time; DbgSent = DbgNotReady = DbgNoOrigin = 0;
	}
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	NetTimer -= Dt;
	if (NetTimer > 0.f) { return; }
	// Le fazioni nascono su pianeti diversi: ogni pacchetto e' per UN gruppo di giocatori (a turno), coi soldati attorno a lui.
	// Prima partivano solo quelli attorno a chi ospita, e gli altri vedevano la loro citta' vuota
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	TArray<FVector, TInlineAllocator<8>> Origins;
	TArray<AEyeSurvivor*, TInlineAllocator<8>> Remotes;
	for (AEyeSurvivor* S : All)
	{
		if (!S || !S->IsRemoteCopy()) { continue; }
		Remotes.Add(S);
		const FVector At = S->GetActorLocation();
		bool bNear = false;
		for (const FVector& Q : Origins) { bNear |= FVector::DistSquared(Q, At) < FMath::Square(80000.0); }
		if (!bNear) { Origins.Add(At); }
	}
	if (Origins.IsEmpty()) { NetTimer = 0.2f; ++DbgNoOrigin; return; }
	NetTimer = 1.f / (30.f * FMath::Min(Origins.Num(), 2));
	constexpr int32 PerPacket = 60;
	const int32 Group = (int32)(++NetTurn % (uint32)Origins.Num());
	if (NetCursors.Num() < Origins.Num()) { NetCursors.SetNumZeroed(Origins.Num()); }
	int32& Cursor = NetCursors[Group];
	const FVector O(FMath::RoundToDouble(Origins[Group].X / 1024.0) * 1024.0, FMath::RoundToDouble(Origins[Group].Y / 1024.0) * 1024.0, FMath::RoundToDouble(Origins[Group].Z / 1024.0) * 1024.0);
	TArray<uint8> Data;
	Data.Reserve(16 + PerPacket * 15);
	auto W8 = [&Data](uint8 V) { Data.Add(V); };
	auto W16 = [&Data](int32 V) { const uint16 U = (uint16)(int16)FMath::Clamp(V, -32767, 32767); Data.Add(U & 0xFF); Data.Add(U >> 8); };
	auto WU16 = [&Data](uint16 V) { Data.Add(V & 0xFF); Data.Add(V >> 8); };
	auto WF = [&Data](float V) { const uint8* B = (const uint8*)&V; for (int32 k = 0; k < 4; ++k) { Data.Add(B[k]); } };
	W8(0xB7);
	WF((float)O.X); WF((float)O.Y); WF((float)O.Z);
	const int32 CountAt = Data.Num();
	WU16(0);
	int32 N = 0;
	TArray<uint8> Tail;   // (Claude di Manu) i buchi dei soldati di questo pacchetto, in fondo
	const int32 Total = Units.Num();
	for (int32 Step = 0; Step < Total && N < PerPacket; ++Step)
	{
		Cursor = (Cursor + 1) % Total;
		FUnit& U = Units[Cursor];
		if (!U.bUsed) { continue; }
		if (!U.bAlive && U.NetAge > 3.f && U.DeadTime > 2.f && U.WoundSend == 0) { continue; }   // i morti: detto un paio di volte, basta
		const FVector L = U.Pos - O;
		if (FMath::Abs(L.X) > 260000.f || FMath::Abs(L.Y) > 260000.f || FMath::Abs(L.Z) > 260000.f) { continue; }
		WU16(U.Id);
		W16(FMath::RoundToInt(L.X / 8.f)); W16(FMath::RoundToInt(L.Y / 8.f)); W16(FMath::RoundToInt(L.Z / 8.f));
		W8((uint8)(int8)FMath::Clamp(FMath::RoundToInt(U.Vel.X / 8.f), -127, 127));
		W8((uint8)(int8)FMath::Clamp(FMath::RoundToInt(U.Vel.Y / 8.f), -127, 127));
		W8((uint8)FMath::RoundToInt(FRotator::NormalizeAxis(U.Yaw) / 360.f * 255.f + 128.f));
		W8((uint8)FMath::Clamp(FMath::RoundToInt(U.HP / FMath::Max(1.f, U.MaxHP) * 255.f), 0, 255));
		const uint8 Bits = (U.Side & 3) | (U.bAlive ? 0 : 4) | (U.bRealFlag ? 8 : 0) | (U.bFiring ? 16 : 0) | (U.Crouch > 0.5f ? 32 : 0);
		W8(Bits);
		uint8 Lead = 0;
		if (Squads.IsValidIndex(U.Squad) && Squads[U.Squad].Leader.IsValid())
		{
			if (const APlayerState* PS = Squads[U.Squad].Leader->GetPlayerState()) { Lead = (uint8)((PS->GetPlayerId() & 0x7F) + 1); }
		}
		W8((uint8)(U.Kind | (Lead << 3)) );
		W8(Lead);
		WriteWounds(U, Tail);
		U.bFiring = false;
		U.NetAge = U.bAlive ? 0.f : U.NetAge + 1.f;
		++N;
	}
	Data[CountAt] = N & 0xFF;
	Data[CountAt + 1] = (N >> 8) & 0xFF;
	Data.Append(Tail);
	// (Claude di Simo) dritto a chi e' vicino a questo gruppo (prima: un multicast, e Unreal ne lascia passare solo 2 per aggiornamento
	// dello stato della partita, ~10 al secondo, e nessuno quando la connessione e' occupata: buchi di molti secondi per chi entra)
	if (N > 0)
	{
		for (AEyeSurvivor* S : Remotes)
		{
			if (FVector::DistSquared(S->GetActorLocation(), Origins[Group]) > FMath::Square(80000.0)) { continue; }
			if (AEyeTerraController* PC = Cast<AEyeTerraController>(S->GetController())) { PC->Client_Horde(Data); ++DbgSent; }
		}
	}
	if (bDbgSec)
	{
		if (const UNetDriver* ND = GetWorld()->GetNetDriver()) { for (UNetConnection* C : ND->ClientConnections) { if (C && !C->IsNetReady(false)) { ++DbgNotReady; } } }
	}
	static const bool bDbg = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"));   // (prove: cosa parte e cosa arriva)
	if (bDbg && NetTurn % 150 == 0) { UE_LOG(LogTemp, Display, TEXT("EyeHordeNet: gruppi %d, centro %s, mandati %d, citta' vive %d, soldati %d"), Origins.Num(), *O.ToCompactString(), N, LiveCities.Num(), AliveCount); }
}

void AEyeHorde::ReceivePacket(const TArray<uint8>& Data)
{
	static const bool bDbgGap = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"));
	if (!EyeNet::IsClient(this) || Data.Num() < 15 || Data[0] != 0xB7) { return; }
	InitMeshes();
	int32 At = 1;
	auto R8 = [&Data, &At]() { return Data.IsValidIndex(At) ? Data[At++] : (uint8)0; };
	auto RU16 = [&]() { const uint16 Lo = R8(); const uint16 Hi = R8(); return (uint16)(Lo | (Hi << 8)); };
	auto R16 = [&]() { return (int32)(int16)RU16(); };
	auto RF = [&]() { float V; uint8 B[4] = { R8(), R8(), R8(), R8() }; FMemory::Memcpy(&V, B, 4); return V; };
	// (una lettura per riga: dentro una sola chiamata il C++ non garantisce l'ordine, e X e Z arrivavano scambiate)
	const float OX = RF();
	const float OY = RF();
	const float OZ = RF();
	const FVector O(OX, OY, OZ);
	const int32 N = RU16();
	static const bool bDbg = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"));
	if (bDbgGap && Time - LastPacket > 1.f && LastPacket > 0.f) { UE_LOG(LogTemp, Display, TEXT("EyeHordeSec: chi entra t=%.0f buco di %.1f s senza pacchetti"), Time, Time - LastPacket); }
	LastPacket = Time;
	static int32 Got = 0;
	if (bDbg && ++Got % 150 == 1) { const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); UE_LOG(LogTemp, Display, TEXT("EyeHordeNet: arrivati %d pacchetti, centro %s, io %s, soldati %d"), Got, *O.ToCompactString(), Me ? *Me->GetActorLocation().ToCompactString() : TEXT("-"), N); }
	// i soldati attorno a un altro giocatore, lontano da me: non mi servono
	if (const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { if (FVector::DistSquared(O, Me->GetActorLocation()) > FMath::Square(400000.0)) { return; } }
	for (int32 k = 0; k < N && At + 15 <= Data.Num(); ++k)
	{
		const uint16 Id = RU16();
		const float PX = R16() * 8.f;
		const float PY = R16() * 8.f;
		const float PZ = R16() * 8.f;
		const FVector P = O + FVector(PX, PY, PZ);
		const float VX = (int8)R8() * 8.f, VY = (int8)R8() * 8.f;
		const float Yaw = (R8() - 128.f) / 255.f * 360.f;
		const float HP01 = R8() / 255.f;
		const uint8 Bits = R8();
		const uint8 KindLead = R8();
		const uint8 Lead = R8();
		const uint8 Kind = KindLead & 7;
		const uint8 Side = Bits & 3;
		int32* Found = ById.Find(Id);
		int32 I;
		if (!Found)
		{
			if (Bits & 4) { continue; }   // un morto mai visto: niente
			// (Claude di Simo) NewUnit gli da' un numero nostro: se e' lo stesso di un soldato arrivato prima, gli rubava il posto
			// (quello restava orfano, mai piu' aggiornato, e arrivava un doppione: eserciti doppi per chi entra). Ora si rimette.
			const auto LocalId = NextId;
			const int32* PrevP = ById.Find(LocalId);
			const int32 Prev = PrevP ? *PrevP : INDEX_NONE;
			I = NewUnit(Side, Kind, P, -1, EyeConquest::CityAt(this, P, 20000.f));   // la citta': per il conto "in campo"
			if (I < 0) { continue; }
			ById.Remove(Units[I].Id);
			if (Prev != INDEX_NONE && Prev != I && Units[Prev].bUsed && Units[Prev].Id == LocalId) { ById.Add(LocalId, Prev); }
			Units[I].Id = Id;
			ById.Add(Id, I);
			Units[I].Pos = P;
		}
		else { I = *Found; }
		FUnit& U = Units[I];
		U.NetAge = 0.f;
		U.Want = P;                   // dove deve essere adesso
		U.Vel = FVector(VX, VY, 0.f);
		U.Yaw = Yaw;
		U.HP = HP01 * U.MaxHP;
		if ((Bits & 8) && !U.bRealFlag) { U.bGiven = false; U.GiveIn = 1.f; }
		U.bRealFlag = (Bits & 8) != 0;
		U.Crouch = (Bits & 32) ? 1.f : U.Crouch * 0.8f;
		U.Squad = Lead ? -1000 - Lead : -1;
		if (Bits & 16) { U.bFiring = true; U.FireCD = FMath::Min(U.FireCD, FMath::FRandRange(0.f, 0.3f)); }
		if ((Bits & 4) && U.bAlive) { KillUnit(I, FRotator(0.f, Yaw + 180.f, 0.f).Vector(), false); }
		if (U.Kind != Kind || U.Side != Side) { U.Kind = Kind; U.Side = Side; U.bDirty = true; }
	}
	ReadWounds(Data, At);
}

void AEyeHorde::ClientTick(float Dt)
{
	// -EyeHordeLog: chi e' entrato scrive quanti soldati gli arrivano dalla rete
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeLog"));
	static float LogT = 0.f;
	if (bLog && (LogT += Dt) > 10.f)
	{
		LogT = 0.f;
		int32 N = 0, Dead = 0;
		for (const FUnit& U : Units) { N += U.bUsed && U.bAlive ? 1 : 0; Dead += U.bUsed && !U.bAlive ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeHordeLog (rete): soldati vivi %d, caduti %d, supporti %d"), N, Dead, Supports.Num());
	}
	// i soldati arrivati dalla rete: scivolano verso dove sono davvero, sparano per finta (i danni li fa chi ospita)
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		FUnit& U = Units[i];
		if (!U.bUsed) { continue; }
		U.NetAge += Dt;
		if (!U.bAlive)
		{
			U.DeadTime += Dt;
			FlyDead(U, Dt);
			if (U.DeadTime > (U.Kind == EyeHordeKind::Tank ? 50.f : CorpseTime)) { FreeUnit(i); }
			continue;
		}
		if (U.NetAge > 8.f && Time - LastPacket < 2.f) { FreeUnit(i); continue; }   // (Claude di Simo) via solo se la rete va e lui non arriva piu' (se la rete si ferma un attimo, restano)
		if (Time - LastPacket > 30.f) { FreeUnit(i); continue; }   // niente da 30 s: la battaglia e' finita o sei lontano
		U.Want += U.Vel * Dt;
		const FVector Old = U.Pos;
		U.Pos = FMath::Lerp(U.Pos, U.Want, FMath::Min(1.f, Dt * 6.f));
		U.Anim += (U.Pos-Old).Size2D()*2.f*PI/(EyeBody::Cycle(U.Vel.Size2D()) * (U.Kind == EyeHordeKind::Heavy ? 1.18f : 1.f));
		U.FlightPhase += Dt * FMath::Clamp(U.Vel.Size2D()/300.f,0.f,1.f);
		U.Recoil = FMath::Max(0.f, U.Recoil - Dt * 6.f);
		if (U.bFiring)
		{
			U.FireCD -= Dt;
			if (U.FireCD <= 0.f)
			{
				U.FireCD = Stats(U.Kind).Rate * FMath::FRandRange(0.8f, 1.4f);
				U.Recoil = 1.f;
				// il bersaglio: il nemico piu' vicino che si vede (per il tracciante)
				AActor* Dummy = nullptr;
				const int32 T = FindTarget(U, Stats(U.Kind).Range, Dummy);
				const FRotator R(0.f, U.Yaw, 0.f);
				const FVector Muzzle = U.Kind == EyeHordeKind::Tank ? U.Pos + R.RotateVector(FVector(560.f, 0.f, 240.f)) : U.Pos + R.RotateVector(FVector(70.f, 12.f, 132.f - U.Crouch * 40.f));
				const FVector To = T >= 0 ? Units[T].Pos + FVector(0, 0, 100.f) : (Dummy ? Dummy->GetActorLocation() : Muzzle + R.Vector() * 3000.f);
				Tracer(Muzzle, To + FVector(FMath::FRandRange(-80.f, 80.f), FMath::FRandRange(-80.f, 80.f), FMath::FRandRange(-60.f, 60.f)), U.Side, U.Kind);
				if (UEyeSfx* S = UEyeSfx::Get(this); S && SoundBudget >= 1.f && FVector::Dist(S->GetListener(), Muzzle) < 8000.f)
				{
					SoundBudget -= 1.f;
					S->Play(EyeImpact::SoldierShot(U.Side, U.Kind), Muzzle, 0.55f, FMath::FRandRange(0.95f, 1.05f), 9000.f);
				}
				if (FMath::FRand() < 0.3f) { U.bFiring = false; }
			}
		}
		U.GroundTimer -= Dt;
		if (U.GroundTimer <= 0.f) { U.GroundTimer = 0.4f; U.GroundZ = Below(U.Pos); }
		U.Pos.Z = FMath::Lerp(U.Pos.Z, FMath::Max(U.GroundZ, U.Want.Z - 300.f), FMath::Min(1.f, Dt * 8.f));
	}
	SoundBudget = FMath::Min(SoundBudget + Dt * 6.f, 6.f);
}

FString AEyeHorde::DebugStats() const
{
	FString S = FString::Printf(TEXT(" [tempo: ragionare %.2f ms, disegnare %.2f ms a fotogramma, posti %d, esplosioni vere %d, nemici veri creati %d tolti %d]"), DbgServerMs / FMath::Max(1, DbgFrames), DbgRenderMs / FMath::Max(1, DbgFrames), UploadUnits, DbgBooms, DbgSpawns, DbgDespawns);
	const_cast<AEyeHorde*>(this)->DbgServerMs = 0.0;
	const_cast<AEyeHorde*>(this)->DbgRenderMs = 0.0;
	const_cast<AEyeHorde*>(this)->DbgFrames = 0;
	for (int32 s = 0; s < 4; ++s) { S += FString::Printf(TEXT(" [%d: spari %d (ai giocatori %d), a segno %d, caduti %d]"), s, DbgShots[s], DbgAtPlayer[s], DbgHits[s], DbgDead[s]); }
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		if (!Units[i].bUsed || !Units[i].bAlive || Units[i].bRealFlag) { continue; }
		FTransform W;
		CubeISM->GetInstanceTransform(i * CubesPer + 2, W, true);
		S += FString::Printf(TEXT(" | soldato %d a %s, busto %s (scala %s), attore %s, istanze %d, visibile %d, limiti %s r%.0f, mesh %s mat %s"), i, *Units[i].Pos.ToCompactString(), *W.GetLocation().ToCompactString(), *W.GetScale3D().ToCompactString(),
			*GetActorLocation().ToCompactString(), CubeISM->GetInstanceCount(), CubeISM->IsVisible() ? 1 : 0, *CubeISM->Bounds.Origin.ToCompactString(), CubeISM->Bounds.SphereRadius,
			CubeISM->GetStaticMesh() ? *CubeISM->GetStaticMesh()->GetName() : TEXT("-"), CubeISM->GetMaterial(0) ? *CubeISM->GetMaterial(0)->GetName() : TEXT("-"));
		break;
	}
	return S;
}

bool AEyeHorde::NearestUnit(const FVector& P, int32 Side, FVector& Out) const
{
	float Best = 1e18f;
	bool bAny = false;
	for (const FUnit& U : Units)
	{
		if (!U.bUsed || !U.bAlive || (Side >= 0 && U.Side != Side)) { continue; }
		const float D = FVector::DistSquared(U.Pos, P);
		if (D < Best) { Best = D; Out = U.Pos; bAny = true; }
	}
	return bAny;
}

// ----------------------------------------------------------------------
// Il disegno: ogni soldato e' fatto di pochi pezzi (gambe, busto, spalline, braccia, arma, zaino, elmo, visiera)
// ----------------------------------------------------------------------
void AEyeHorde::PaintUnit(int32 I)
{
	FUnit& U = Units[I];
	U.bDirty = false;
	const FLook L = Look(U.Side);
	const float Dead = U.bAlive ? 1.f : 0.45f;
	auto Set = [this](UInstancedStaticMeshComponent* C, int32 Idx, const FLinearColor& Col, float Em)
	{
		const float D[4] = { Col.R, Col.G, Col.B, Em };
		C->SetCustomData(Idx, MakeArrayView(D, 4), false);
	};
	const int32 C0 = I * CubesPer, S0 = I * SpheresPer, Y0 = I * CylsPer, G0 = I * GlowsPer;
	if (U.Kind == EyeHordeKind::Tank)
	{
		const FLinearColor Hull = (U.Side == 1 ? FLinearColor(0.7f, 0.65f, 0.52f) : (U.Side == 2 ? FLinearColor(0.05f, 0.11f, 0.04f) : FLinearColor(0.06f, 0.06f, 0.07f))) * Dead;
		Set(CubeISM, C0 + 0, Hull, 0.f);
		Set(CubeISM, C0 + 1, FLinearColor(0.03f, 0.03f, 0.03f), 0.f);
		Set(CubeISM, C0 + 2, FLinearColor(0.03f, 0.03f, 0.03f), 0.f);
		Set(CubeISM, C0 + 3, Hull * 0.9f, 0.f);
		Set(CubeISM, C0 + 4, L.Gun * Dead, 0.f);
		Set(CubeISM, C0 + 5, L.Accent * Dead, U.bAlive ? 0.4f : 0.f);
		Set(CubeISM, C0 + 6, Hull * 0.7f, 0.f);
		Set(CubeISM, C0 + 7, L.Accent * Dead, U.bAlive ? 0.6f : 0.f);
		Set(CubeISM, C0 + 8, L.Accent * Dead, U.bAlive ? 0.6f : 0.f);
		Set(SphereISM, S0, (U.Side == 1 ? L.Accent : Hull) * Dead, 0.f);
		Set(CylISM, Y0 + 0, FLinearColor(0.05f, 0.05f, 0.05f), 0.f);
		Set(CylISM, Y0 + 1, L.Accent * Dead, 0.f);
		Set(GlowISM, G0, U.bAlive ? L.Visor : FLinearColor::Black, U.bAlive ? 8.f : 0.f);
	}
	else
	{
		const FLinearColor Armor = L.Armor * Dead;
		Set(CubeISM, C0 + 0, L.Under * Dead, 0.f);   // gamba sx
		Set(CubeISM, C0 + 1, L.Under * Dead, 0.f);   // gamba dx
		Set(CubeISM, C0 + 2, Armor, 0.f);             // busto
		Set(CubeISM, C0 + 3, L.Accent * Dead, U.bAlive ? 0.35f : 0.f);   // spalline
		Set(CubeISM, C0 + 4, L.Accent * Dead, U.bAlive ? 0.35f : 0.f);
		Set(CubeISM, C0 + 5, Armor * 0.9f, 0.f);      // braccia
		Set(CubeISM, C0 + 6, Armor * 0.9f, 0.f);
		Set(CubeISM, C0 + 7, L.Gun, 0.f);             // arma
		// la schiena: zaino; mantello per gli ufficiali; la bandiera per i portabandiera
		const bool bCloth = U.Kind == EyeHordeKind::Officer || U.Kind == EyeHordeKind::Banner;
		Set(CubeISM, C0 + 8, bCloth ? L.Accent * Dead : L.Under * 0.8f * Dead, bCloth && U.bAlive ? 0.25f : 0.f);
		Set(SphereISM, S0, (U.Side == 3 ? L.Skin : Armor * 1.15f), 0.f);   // elmo (i predoni: la testa)
		Set(CylISM, Y0 + 0, (U.Side == 1 ? L.Accent : L.Under) * Dead, U.Side == 1 && U.bAlive ? 0.5f : 0.f);
		Set(CylISM, Y0 + 1, (U.Kind == EyeHordeKind::Banner ? FLinearColor(0.2f, 0.18f, 0.15f) : L.Under) * Dead, 0.f);
		Set(GlowISM, G0, U.bAlive ? L.Visor : FLinearColor::Black, U.bAlive ? 10.f : 0.f);
		if (U.Kind == EyeHordeKind::Worker)
		{
			// (Manu) l'operaio: tuta scura, gilet arancione a strisce, casco giallo, il martello; la cassetta degli attrezzi coi colori della parte
			const FLinearColor Vest(1.f, 0.42f, 0.04f);
			Set(CubeISM, C0 + 0, FLinearColor(0.08f, 0.1f, 0.16f) * Dead, 0.f);
			Set(CubeISM, C0 + 1, FLinearColor(0.08f, 0.1f, 0.16f) * Dead, 0.f);
			Set(CubeISM, C0 + 2, Vest * Dead, U.bAlive ? 0.15f : 0.f);
			Set(CubeISM, C0 + 3, FLinearColor(0.9f, 0.9f, 0.85f) * Dead, U.bAlive ? 0.6f : 0.f);   // le strisce che brillano
			Set(CubeISM, C0 + 4, FLinearColor(0.9f, 0.9f, 0.85f) * Dead, U.bAlive ? 0.6f : 0.f);
			Set(CubeISM, C0 + 5, FLinearColor(0.08f, 0.1f, 0.16f) * Dead, 0.f);
			Set(CubeISM, C0 + 6, FLinearColor(0.08f, 0.1f, 0.16f) * Dead, 0.f);
			Set(CubeISM, C0 + 7, FLinearColor(0.35f, 0.22f, 0.1f), 0.f);    // il manico
			Set(CubeISM, C0 + 8, L.Accent * Dead, U.bAlive ? 0.3f : 0.f);   // la cassetta
			Set(SphereISM, S0, FLinearColor(1.f, 0.78f, 0.05f) * Dead, 0.f);
			Set(CylISM, Y0 + 0, L.Accent * Dead, 0.f);
			Set(CylISM, Y0 + 1, FLinearColor(0.25f, 0.25f, 0.27f), 0.f);    // la testa del martello
		}
	}
	bColorsDirty = true;
}

/** (Claude di Manu) Quanto resta in ginocchio chi muore (secondi): 0 per due su tre, sempre uguale per lo stesso soldato. */
static float DeadHold(int32 I)
{
	const uint32 H = (uint32(I) * 2654435761u) >> 16;
	return H % 3 == 0 ? 0.35f + float((H >> 4) & 15) * 0.045f : 0.f;
}

void AEyeHorde::Render(float Dt)
{
	if (!bMeshes) { return; }
	static const bool bNoDraw = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNoDraw"));
	if (bNoDraw) { CubeISM->SetVisibility(false); SphereISM->SetVisibility(false); CylISM->SetVisibility(false); GlowISM->SetVisibility(false); return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = (PC && PC->PlayerCameraManager) ? PC->PlayerCameraManager->GetCameraLocation() : GetActorLocation();
	const FVector O = GetActorLocation();
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	bool bAny = false;
	int32 High = 0;
	const bool bBodies = Bodies && Bodies->Ready();
	GiveWounds(Dt);
	for (const FPuppet& Pu : Puppets)
	{
		if (!Units.IsValidIndex(Pu.I)) { continue; }
		FUnit& U = Units[Pu.I];
		U.Pos = Pu.At;
		U.Yaw = Pu.Yaw;
		U.Vel = U.bAlive ? FRotator(0.f, Pu.Yaw, 0.f).Vector() * PuppetSpeed : FVector::ZeroVector;
		U.Crouch = PuppetCrouch;
		U.bFiring = bPuppetAim;
		U.FireCD = 1e6f;   // non sparano e non muoiono
		if (!bPuppetHurt) { U.HP = U.MaxHP; U.bAlive = true; U.DeadTime = 0.f; }
		U.AimPitch = 0.f;
		U.Target = -1;
		U.TargetActor = nullptr;
		if (U.bAlive) { U.Anim += PuppetSpeed * Dt * 2.f * PI / EyeBody::Cycle(PuppetSpeed); }
	}
	if (bBodies) { Bodies->Begin(Cam); }
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		FUnit& U = Units[i];
		if (!U.bUsed) { continue; }
		bAny = true;
		High = i + 1;
		if (U.bDirty) { PaintUnit(i); }
		const int32 C0 = i * CubesPer, S0 = i * SpheresPer, Y0 = i * CylsPer, G0 = i * GlowsPer;
		// chi e' diventato un nemico vero (o un carro vero) si disegna da se'; oltre il mondo caricato non si disegna nessuno
		const bool bVoid = VW && !VW->IsShownAt(U.Pos);
		if (bVoid || (U.bAlive && (U.bRealFlag || U.Real.IsValid() || U.RealTank.IsValid())))
		{
			for (int32 k = 0; k < CubesPer; ++k) { CubeXf[C0 + k] = Hidden; }
			SphereXf[S0] = Hidden; CylXf[Y0] = Hidden; CylXf[Y0 + 1] = Hidden; GlowXf[G0] = Hidden;
			continue;
		}
		const float CD = FVector::Dist(Cam, U.Pos);
		// lontano: si aggiorna meno spesso (i numeri restano quelli di prima)
		if (!bBodies && U.bAlive && CD > 30000.f && ((i + Frame) % 4) != 0) { continue; }
		if (!bBodies && !U.bAlive && !U.Fly.bOn && U.DeadTime > 1.f && ((i + Frame) % 8) != 0) { continue; }
		// la radice: il piede, girato; i caduti si piegano a terra
		FVector Feet = U.Pos - O;
		Pose(U, Dt);
		FQuat Q = FRotator(0.f, U.ShowYaw, 0.f).Quaternion();
		float Fall = 0.f;
		if (!U.bAlive)
		{
			// cedono le ginocchia, poi cade sempre piu' in fretta, tocca terra e rimbalza appena; ognuno si gira a modo suo
			// (Claude di Manu) uno su tre resta un attimo in ginocchio prima di crollare; chi e' stato lanciato via no
			const float Hold = U.Fly.Hit || U.Side == 1 || U.Side == 2 ? 0.f : DeadHold(i);
			const float A = FMath::Clamp((U.DeadTime - 0.07f - Hold) / 0.5f, 0.f, 1.f), Bn = FMath::Clamp((U.DeadTime - 0.57f - Hold) / 0.24f, 0.f, 1.f);
			Fall = FMath::Pow(A, 2.1f) - 0.05f * FMath::Sin(PI * Bn);
			const FVector Axis = FVector::CrossProduct(FVector::UpVector, U.FallDir).GetSafeNormal();
			if (U.Kind == EyeHordeKind::Tank) { Q = FQuat(Axis, FMath::Min(U.DeadTime / 0.45f, 1.f) * HALF_PI * 0.12f) * Q; }
			else if (bBodies && U.Side == 2)
			{
				// il ragno: le zampe cedono; due volte su tre si ribalta sulla schiena con un saltino, se no resta schiacciato
				const bool bFlip = (uint32(i) * 2654435761u >> 20) % 3 != 0;
				const float Way = (i & 1) ? 1.f : -1.f, Give = EyeMotion::Ease(U.DeadTime / 0.26f), Over = EyeMotion::Ease((U.DeadTime - 0.3f) / 0.55f);
				const float Hop = bFlip ? FMath::Sin(PI * Over) * 34.f : 0.f;
				const FVector Mid = Feet + FVector(0.f, 0.f, FMath::Lerp(FMath::Lerp(78.f, 34.f, Give), bFlip ? 24.f : 20.f, Over) + Hop);
				Q = Q * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Way * (bFlip ? 176.f : 9.f) * Over));
				Feet = Mid - Q.RotateVector(FVector(0.f, 0.f, 78.f));
				Fall = Over;
			}
			else
			{
				Q = FQuat(Axis, Fall * HALF_PI) * FQuat(FVector::UpVector, Fall * (float((uint32(i) * 2654435761u) >> 28) / 15.f - 0.5f) * 1.1f) * Q;
				Feet.Z += Fall * (U.Side == 3 || U.Side == 0 ? 11.f : 5.f);   // disteso SUL terreno, non mezzo dentro
			}
			if (U.DeadTime > CorpseTime - 4.f && U.Kind != EyeHordeKind::Tank) { Feet.Z -= (U.DeadTime - (CorpseTime - 4.f)) * 30.f; }
			if (FMath::Abs(U.Fly.Turn) > 0.5f)
			{
				// gira in aria attorno al centro
				const FVector Mid = Feet + Q.RotateVector(FVector(0, 0, 85.f));
				Q = EyeImpact::Tumble(U.Fly, U.FallDir) * Q;
				Feet = Mid - Q.RotateVector(FVector(0, 0, 85.f));
			}
		}
		const FTransform Root(Q, Feet, U.bAlive || !U.Fly.Hit ? FVector::OneVector : FVector(EyeImpact::Left(U.Fly.Hit, U.DeadTime)));
		if (!U.bAlive) { U.LaidRoot = Root; U.LaidRoot.AddToTranslation(O); U.bLaid = true; }
		if (U.Kind == EyeHordeKind::Tank && bBodies)
		{
			for (int32 k = 0; k < CubesPer; ++k) { CubeXf[C0 + k] = Hidden; }
			SphereXf[S0] = Hidden; CylXf[Y0] = Hidden; CylXf[Y0 + 1] = Hidden; GlowXf[G0] = Hidden;
			Bodies->BeginBody(&U.Wounds, Root);
			BodyTank(U, Root);
			Bodies->EndBody();
			continue;
		}
		if (U.Kind == EyeHordeKind::Tank)
		{
			const FRotator TurretR(0.f, 0.f, 0.f);
			const float Kick = U.Recoil * 60.f;
			const bool bBug = U.Side == 2;
			CubeXf[C0 + 0] = bBug ? Hidden : Piece(Root, FVector(0, 0, 115), FVector(700, 360, 130));
			const float Tread = FMath::Sin(U.Anim * 2.f) * (bBug ? 25.f : 0.f);
			CubeXf[C0 + 1] = Piece(Root, FVector(0, -175, 60 + Tread), FVector(bBug ? 620 : 730, 95, bBug ? 70 : 115));
			CubeXf[C0 + 2] = Piece(Root, FVector(0, 175, 60 - Tread), FVector(bBug ? 620 : 730, 95, bBug ? 70 : 115));
			CubeXf[C0 + 3] = Piece(Root, FVector(-30, 0, U.Side == 1 ? 250 : 225), FVector(U.Side == 1 ? 260 : 310, 240, U.Side == 1 ? 130 : 95));
			CubeXf[C0 + 4] = Piece(Root, FVector(300 - Kick, 0, 240), FVector(440, 28, 28), FRotator(U.AimPitch * 0.5f, 0, 0));
			CubeXf[C0 + 5] = Piece(Root, FVector(365, 0, 110), FVector(50, 340, 80), FRotator(-35, 0, 0));
			CubeXf[C0 + 6] = Piece(Root, FVector(-330, 0, 160), FVector(110, 300, 80));
			CubeXf[C0 + 7] = Piece(Root, FVector(0, -182, 128), FVector(720, 14, 14));
			CubeXf[C0 + 8] = Piece(Root, FVector(0, 182, 128), FVector(720, 14, 14));
			SphereXf[S0] = bBug ? Piece(Root, FVector(0, 0, 160), FVector(760, 430, 250)) : (U.Side == 1 ? Piece(Root, FVector(-30, 0, 320), FVector(200, 200, 140)) : Piece(Root, FVector(-80, 60, 285), FVector(70, 70, 50)));
			CylXf[Y0 + 0] = Piece(Root, FVector(-150, -90, 380), FVector(4, 4, 260));
			CylXf[Y0 + 1] = U.Side == 0 ? Piece(Root, FVector(-150, -90, 520), FVector(30, 30, 6)) : Hidden;
			GlowXf[G0] = Piece(Root, FVector(372, 0, 160), FVector(10, 300, 14));
			continue;
		}
		// --- un soldato ---
		const bool bFnord = U.Side == 2, bRag = U.Side == 3;
		const float Walk = FMath::Sin(U.Anim) * FMath::Clamp(U.Vel.Size2D() / 300.f, 0.f, 1.f);
		const float Cr = U.bAlive ? U.Crouch : 0.f;
		const float Hip = 92.f - Cr * 38.f;
		const float Big = U.Kind == EyeHordeKind::Heavy ? 1.18f : (U.Kind == EyeHordeKind::Officer ? 1.06f : 1.f);
		const float Bob = FMath::Abs(Walk) * 4.f;
		const float Lean = bFnord ? 22.f : Cr * 10.f;
		if (bBodies)
		{
			// (Claude di Manu) i corpi veri; i blocchi di prima spariscono
			for (int32 k = 0; k < CubesPer; ++k) { CubeXf[C0 + k] = Hidden; }
			SphereXf[S0] = Hidden; CylXf[Y0] = Hidden; CylXf[Y0 + 1] = Hidden; GlowXf[G0] = Hidden;
			const bool bWorkerB = U.Kind == EyeHordeKind::Worker;
			const float AimB = bWorkerB ? (U.Vel.Size2D() < 80.f && U.bAlive ? -30.f + FMath::Sin(Time * 9.f + i * 1.7f) * 45.f : -35.f) : U.AimPitch;
			EyeBody::FStance St;
			St.Phase = U.Anim;
			St.Speed = U.bAlive ? U.ShowVel.Size() : 0.f;
			St.Dir = U.ShowVel.GetSafeNormal();
			St.Cr = U.bAlive ? Cr : FMath::Clamp(U.DeadTime / 0.18f, 0.f, 1.f) * (1.f - EyeMotion::Ease((U.DeadTime - 0.22f - (U.Fly.Hit ? 0.f : DeadHold(i))) / 0.4f)) * (DeadHold(i) > 0.f ? 0.95f : 0.75f);
			St.Lean = U.Tilt.X;
			St.Side = U.Tilt.Y;
			St.Flinch = U.Flinch;
			St.Clock = U.bAlive ? Time + i * 1.37f : 0.f;
			St.Limp = Fall;
			if (U.bAlive) { St.Guard = 1.f - U.Rest; St.Turn = U.Turn; St.Hurt = U.Hurt; }
			Bodies->BeginBody(&U.Wounds, Root);
			BodyUnit(i, U, Root, St, Big, bWorkerB ? AimB : U.ShowAim, U.Recoil * 7.f);
			Bodies->EndBody();
			continue;
		}
		// le gambe: oscillano camminando; accucciato una in ginocchio
		CubeXf[C0 + 0] = Piece(Root, FVector(Walk * 18.f, -10.f * Big, Hip - 44.f + Cr * 10.f), FVector(14, 14, (bFnord ? 92.f : 86.f)) * FVector(Big, Big, 1.f), FRotator(Walk * 32.f - Cr * 55.f, 0, 0));
		CubeXf[C0 + 1] = Piece(Root, FVector(-Walk * 18.f + Cr * 8.f, 10.f * Big, Hip - 44.f), FVector(14, 14, (bFnord ? 92.f : 86.f)) * FVector(Big, Big, 1.f), FRotator(-Walk * 32.f + Cr * 20.f, 0, 0));
		// il busto
		const FTransform Torso = FTransform(FRotator(-Lean, 0.f, 0.f).Quaternion(), FVector(0.f, 0.f, Hip + Bob)) * Root;
		CubeXf[C0 + 2] = Piece(Torso, FVector(0, 0, 30), FVector(bFnord ? 34.f : 26.f, 40.f, bFnord ? 50.f : 58.f) * Big);
		const float Pad = bRag ? 0.4f : 1.f;
		CubeXf[C0 + 3] = Piece(Torso, FVector(0, -23.f * Big, 55), FVector(24, 15, 10) * Big * Pad, FRotator(0, 0, -14));
		CubeXf[C0 + 4] = Piece(Torso, FVector(0, 23.f * Big, 55), FVector(24, 15, 10) * Big * Pad, FRotator(0, 0, 14));
		// le braccia tengono l'arma puntata (rinculo all'indietro); (Manu) l'operaio fermo martella
		const bool bWorker = U.Kind == EyeHordeKind::Worker;
		const float Aim = bWorker ? (U.Vel.Size2D() < 80.f && U.bAlive ? -30.f + FMath::Sin(Time * 9.f + i * 1.7f) * 45.f : -35.f) : U.AimPitch;
		const float Kick = U.Recoil * 7.f;
		CubeXf[C0 + 5] = Piece(Torso, FVector(14 - Kick, -18.f * Big, 40), FVector(11, 11, 48) * Big, FRotator(-70 + Aim, 18, 0));
		CubeXf[C0 + 6] = Piece(Torso, FVector(20 - Kick, 14.f * Big, 38), FVector(11, 11, 44) * Big, FRotator(-80 + Aim, -10, 0));
		// l'arma
		FVector GunSize(62, 7, 11);
		if (U.Kind == EyeHordeKind::Heavy) { GunSize = FVector(80, 14, 16); }
		else if (U.Kind == EyeHordeKind::Sniper) { GunSize = FVector(105, 6, 9); }
		else if (U.Kind == EyeHordeKind::Rocket) { GunSize = FVector(40, 7, 10); }
		else if (U.Kind == EyeHordeKind::Officer) { GunSize = FVector(34, 6, 10); }
		else if (bWorker) { GunSize = FVector(44, 6, 6); }
		CubeXf[C0 + 7] = Piece(Torso, FVector(38 - Kick, 6, 32), GunSize, FRotator(Aim, 0, 0));
		// la schiena
		if (U.Kind == EyeHordeKind::Banner)
		{
			const float Wave = FMath::Sin(Time * 4.f + i) * 8.f;
			CubeXf[C0 + 8] = Piece(Torso, FVector(-22, -45, 175), FVector(4, 80, 52), FRotator(0, Wave, 0));
		}
		else if (U.Kind == EyeHordeKind::Officer)
		{
			CubeXf[C0 + 8] = Piece(Torso, FVector(-17, 0, 8), FVector(5, 40, 74), FRotator(-8 - FMath::Abs(Walk) * 10.f, 0, 0));
		}
		else { CubeXf[C0 + 8] = Piece(Torso, FVector(-18, 0, 34), FVector(14, 30, bRag ? 22.f : 34.f) * Big); }
		// la testa: elmo (Fnord: il capo allungato da insetto; predoni: la testa nuda)
		const FTransform Head = FTransform(FRotator(Aim * 0.4f, 0.f, 0.f).Quaternion(), FVector(bFnord ? 10.f : 0.f, 0.f, 76.f * Big)) * Torso;
		SphereXf[S0] = bFnord ? Piece(Head, FVector(8, 0, 0), FVector(36, 22, 22)) : Piece(Head, FVector(0, 0, 0), FVector(26, 24, 27) * (U.Side == 1 ? 1.05f : 1.f));
		GlowXf[G0] = bFnord ? Piece(Head, FVector(18, 0, 3), FVector(6, 20, 5)) : Piece(Head, FVector(11, 0, 1), FVector(4, 17, 5));
		// i cilindri: cresta dei Fedeli, antenne degli Fnord, tubo del lanciarazzi, asta della bandiera
		if (U.Kind == EyeHordeKind::Rocket) { CylXf[Y0 + 0] = Piece(Torso, FVector(10, 26, 62), FVector(14, 14, 95), FRotator(-90 + Aim, 0, 0)); }
		else if (U.Side == 1) { CylXf[Y0 + 0] = Piece(Head, FVector(-3, 0, 16), FVector(5, 5, 16), FRotator(0, 0, 0)); }
		else if (bFnord) { CylXf[Y0 + 0] = Piece(Head, FVector(4, -6, 16), FVector(2.5f, 2.5f, 26), FRotator(25, 0, -20)); }
		else if (U.Kind == EyeHordeKind::Officer) { CylXf[Y0 + 0] = Piece(Torso, FVector(-22, 10, 80), FVector(2, 2, 70)); }
		else { CylXf[Y0 + 0] = Hidden; }
		if (U.Kind == EyeHordeKind::Banner) { CylXf[Y0 + 1] = Piece(Torso, FVector(-22, 0, 100), FVector(4, 4, 250)); }
		else if (bWorker)
		{
			// la testa del martello in cima al manico; la tesa del casco
			const FTransform Hammer = FTransform(FRotator(Aim, 0.f, 0.f).Quaternion(), FVector(38 - Kick, 6, 32)) * Torso;
			CylXf[Y0 + 1] = Piece(Hammer, FVector(24, 0, 0), FVector(9, 9, 22), FRotator(0, 0, 90));
			CylXf[Y0 + 0] = Piece(Head, FVector(0, 0, 6), FVector(32, 32, 3));
		}
		else if (bFnord) { CylXf[Y0 + 1] = Piece(Head, FVector(4, 6, 16), FVector(2.5f, 2.5f, 26), FRotator(25, 0, 20)); }
		else { CylXf[Y0 + 1] = Hidden; }
	}
	if (bBodies) { Bodies->End(); }
	// (Claude di Simo) coi corpi veri i blocchi di prima sono tutti nascosti: si spengono e non si mandano piu' alla scheda video a ogni
	// fotogramma (erano migliaia di posti vuoti)
	if (CubeISM->IsVisible() == bBodies) { for (UEyeHordeISM* C : { CubeISM.Get(), SphereISM.Get(), CylISM.Get(), GlowISM.Get() }) { C->SetVisibility(!bBodies); } }
	if (bBodies) { UploadUnits = High; bColorsDirty = false; return; }
	// solo i posti usati (i soldati prendono i posti dall'inizio); quelli appena liberati una volta ancora, nascosti
	const int32 N = FMath::Max(High, UploadUnits);
	UploadUnits = High;
	if (N == 0 && !bColorsDirty) { return; }
	// i confini della folla: dai soldati, con un margine per carri e bandiere
	FBox Box(ForceInit);
	const FVector Origin = GetActorLocation();
	for (int32 i = 0; i < High; ++i) { if (Units[i].bUsed) { Box += Units[i].Pos - Origin; } }
	if (Box.IsValid) { Box = Box.ExpandBy(1500.f); }
	for (UEyeHordeISM* C : { CubeISM.Get(), SphereISM.Get(), CylISM.Get(), GlowISM.Get() }) { C->LocalBox = Box; }
	// senza "MarkRenderStateDirty": alla scheda video vanno solo i pezzi mossi (prima il disegno si rifaceva da capo ogni volta)
	CubeISM->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(CubeXf.GetData(), N * CubesPer), false, false, true);
	SphereISM->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(SphereXf.GetData(), N * SpheresPer), false, false, true);
	CylISM->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(CylXf.GetData(), N * CylsPer), false, false, true);
	GlowISM->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(GlowXf.GetData(), N * GlowsPer), false, false, true);
	bColorsDirty = false;
	(void)Dt;
}

// ----------------------------------------------------------------------
// RPC (rete)
// ----------------------------------------------------------------------
void AEyeNetState::Multicast_Horde_Implementation(const TArray<uint8>& Data)
{
	if (HasAuthority()) { return; }
	if (AEyeHorde* H = AEyeHorde::Get(this, true)) { H->ReceivePacket(Data); }
}

void AEyeTerraController::Client_Horde_Implementation(const TArray<uint8>& Data)
{
	if (AEyeHorde* H = AEyeHorde::Get(this, true)) { H->ReceivePacket(Data); }
}

void AEyeNetState::Multicast_Support_Implementation(uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To, uint8 Faction)
{
	if (HasAuthority()) { return; }
	if (AEyeHorde* H = AEyeHorde::Get(this, true)) { H->PlaySupport(Kind, From, To, Faction); }
}

void AEyeTerraController::Server_HordeHit_Implementation(int32 Id, float Damage, FVector_NetQuantize Point, bool bBlast, float Radius, uint8 Blow, uint16 BlowForce, FVector_NetQuantizeNormal BlowDir)
{
	EyeImpact::FScope Hold(Blow, BlowForce / 100.f, BlowDir);
	// (Manu) Id <= -1000: un colpo a una caserma (-1000 - (punto * 4 + parte di chi spara))
	if (!bBlast && Id <= -1000)
	{
		if (AEyeWar* W = AEyeWar::Get(this)) { const int32 K = -1000 - Id; W->ServerBarracksHit(K / 4, FMath::Min(Damage, 600.f), K % 4); }
		return;
	}
	if (AEyeHorde* H = AEyeHorde::Get(this))
	{
		if (bBlast) { H->ServerHit(Id, FMath::Min(Damage, 2000.f), Point, true, FMath::Min(Radius, 2000.f)); }
		else { H->NetHit(Id, FMath::Min(Damage, 2000.f), Point); }
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) Un soldato coi corpi fatti in Blender (Terra/EyeBodies): rossi e predoni umani veri,
// Fedeli anelli d'occhi, Fnord ragni. Le pose come prima: passo, accucciato, mira, rinculo; i caduti si piegano gia' in Root.
// ----------------------------------------------------------------------
void AEyeHorde::Eaten(uint16 Id)
{
	for (FUnit& X : Units) { if (X.bUsed && !X.bAlive && X.Id == Id) { X.DeadTime = FMath::Max(X.DeadTime, CorpseTime - 3.f); } }
}

void AEyeHorde::DebugPuppets(bool bHit, bool bKill)
{
	for (const FPuppet& Pu : Puppets)
	{
		FUnit& U = Units[Pu.I];
		bPuppetHurt = bHit || bKill;
		if (bHit) { U.HP -= 8.f; }
		if (bKill && U.bAlive) { U.bAlive = false; U.HP = 0.f; U.DeadTime = 0.f; U.FallDir = FRotator(0.f, Pu.Yaw + 180.f, 0.f).Vector(); }
	}
}

void AEyeHorde::Pose(FUnit& U, float Dt)
{
	const FVector VL = FRotator(0.f, -U.Yaw, 0.f).RotateVector(FVector(U.Vel.X, U.Vel.Y, 0.f));
	const FVector2f V(VL.X, VL.Y);
	if (U.ShowHP < 0.f) { U.ShowYaw = U.Yaw; U.ShowAim = U.AimPitch; U.ShowVel = V; U.ShowHP = U.HP; }   // appena arrivato
	if (!U.bAlive) { return; }
	const bool bAim = U.bFiring || U.Recoil > 0.03f || U.Target >= 0 || U.TargetActor.IsValid();
	U.Rest = EyeMotion::Follow(U.Rest, bAim ? 0.f : 1.f, bAim ? 12.f : 2.5f, Dt);
	const float Swing = FRotator::NormalizeAxis(U.Yaw - U.ShowYaw) * EyeMotion::Blend(11.f, Dt);
	U.ShowYaw += Swing;
	// (Claude di Simo) girandosi da fermo rifa' i passi; chi ha poca vita zoppica; fra una raffica e l'altra cambia il caricatore
	const float Rate = Dt > 0.f ? FMath::Abs(Swing) / Dt : 0.f, Slow = 1.f - EyeMotion::Unit(U.ShowVel.Size() / 90.f);
	U.Turn = EyeMotion::Follow(U.Turn, EyeMotion::Unit((Rate - 15.f) / 70.f) * Slow, 7.f, Dt);
	if (U.Turn > 0.03f) { U.Anim += Dt * 8.5f * U.Turn * Slow; }
	U.Hurt = EyeMotion::Follow(U.Hurt, EyeMotion::Unit((0.45f - U.HP / FMath::Max(1.f, U.MaxHP)) / 0.3f), 2.f, Dt);
	{
		const float Turnout = FMath::Fmod(Time + U.Id * 2.713f, 9.f);
		U.Reload = EyeMotion::Follow(U.Reload, bAim && !U.bFiring && U.Recoil < 0.02f && Turnout < 1.5f ? 1.f : 0.f, U.Recoil > 0.02f ? 20.f : 7.f, Dt);
	}
	U.ShowAim = EyeMotion::Follow(U.ShowAim, U.AimPitch, 13.f, Dt);
	// parte: si butta avanti; frena: il peso resta indietro; scarta: si piega di lato
	const FVector2f Push = V - U.ShowVel;
	U.ShowVel += Push * EyeMotion::Blend(6.f, Dt);
	const FVector2f Want(FMath::Clamp(Push.X * 0.055f, -13.f, 15.f), FMath::Clamp(Push.Y * 0.05f, -12.f, 12.f));
	U.Tilt += (Want - U.Tilt) * EyeMotion::Blend(12.f, Dt);
	if (U.HP < U.ShowHP - 0.5f) { U.Flinch = 1.f; }
	// (Claude di Simo) il guscio che salta: schegge del colore della sua gente (qui, per gli occhi di tutti)
	if (U.bAlive && U.Side < 3 && U.Kind != EyeHordeKind::Tank && U.ShowHP >= 0.55f * U.MaxHP && U.HP < 0.55f * U.MaxHP)
	{
		if (AEyeTerraFX* Fx = AEyeTerraFX::Get(this))
		{
			static const FLinearColor Main[3] = { FLinearColor(0.12f, 0.07f, 0.045f), FLinearColor(0.60f, 0.60f, 0.58f), FLinearColor(0.02f, 0.045f, 0.02f) };
			Fx->Debris(U.Pos + FVector(0.f, 0.f, 120.f), Main[U.Side], 10, FVector(0.f, 0.f, 220.f), 380.f, 4.f);
		}
	}
	U.ShowHP = U.HP;
	U.Flinch *= FMath::Exp(-6.5f * Dt);
}

void AEyeHorde::BodyTank(FUnit& U, const FTransform& Root)
{
	// (Claude di Simo) gli stessi pezzi del mezzo vero (Terra/EyeVehicleModels::MountLand): Treno talpa, Altare in cammino, Millepiedi
	static const TCHAR* const Names[3][6] = {
		{ TEXT("MZ_R2_Motrice"), TEXT("MZ_R2_Trivella"), TEXT("MZ_R2_Torre"), TEXT("MZ_R2_Vagone"), nullptr, nullptr },
		{ TEXT("MZ_O2_Corpo"), TEXT("MZ_O2_Rosone"), TEXT("MZ_O2_Guglia"), TEXT("MZ_O2_Braccio"), nullptr, nullptr },
		{ TEXT("MZ_V2_Testa"), TEXT("MZ_V2_Tenaglia"), TEXT("MZ_V2_Anello"), TEXT("MZ_V2_Zampa"), TEXT("MZ_V2_Coda"), nullptr } };
	const int32 F = U.Side < 3 ? U.Side : 0;
	if (!BI.bTanks)
	{
		BI.bTanks = true;
		for (int32 s = 0; s < 3; ++s) { for (int32 k = 0; k < 6; ++k) { BI.Tank[s][k] = Names[s][k] ? Bodies->Piece(Names[s][k]) : -1; } }
	}
	const int32* Id = BI.Tank[F];
	FEyeBodyLook L;
	L.Off = U.bAlive ? 0.f : 0.75f;   // il relitto: bruciato e spento
	const float Aim = U.bAlive ? FMath::Clamp(U.AimPitch, -8.f, 25.f) : -9.f, Kick = U.Recoil * 30.f, Walk = U.Anim * 1.5f;
	const FTransform Base = FTransform(FRotator(0.f, 0.f, U.bAlive ? 0.f : 7.f)) * Root;
	auto Put = [&](int32 k, const FVector& At, const FRotator& R = FRotator::ZeroRotator, bool bLeft = false)
	{
		if (Id[k] >= 0) { Bodies->Put(Id[k], FTransform(R, FVector(At.X, bLeft ? -At.Y : At.Y, At.Z), FVector(1.f, bLeft ? -1.f : 1.f, 1.f)) * Base, L); }
	};
	if (F == 0)
	{
		Put(0, FVector::ZeroVector);
		Put(1, FVector(246.f, 0.f, 128.f), FRotator(0.f, 0.f, FMath::Fmod(U.Anim * 60.f, 360.f)));
		Put(2, FVector(-134.f - Kick, 0.f, 274.f), FRotator(Aim, 0.f, 0.f));
		for (int32 c = 0; c < 2; ++c)
		{
			const float X = -418.f - 346.f * c;
			Put(3, FVector(X, 0.f, 0.f));
			Put(2, FVector(X + 85.f, 0.f, 201.f)); Put(2, FVector(X - 85.f, 0.f, 201.f));
		}
		return;
	}
	if (F == 1)
	{
		Put(0, FVector(0.f, 0.f, 170.f));
		Put(1, FVector(266.f - Kick, 0.f, 408.f), FRotator(Aim, 0.f, 0.f));
		for (int32 s = 0; s < 2; ++s)
		{
			for (const float X : { 190.f, -190.f }) { Put(2, FVector(X, 112.f, 376.f), FRotator::ZeroRotator, s == 0); }
			for (int32 k = 0; k < 3; ++k) { Put(3, FVector(200.f - 200.f * k, 168.f, 191.f), FRotator(0.f, 9.f * FMath::Sin(Walk + ((k + s) % 2) * PI), 0.f), s == 0); }
		}
		return;
	}
	Put(0, FVector(330.f - Kick, 0.f, 112.f), FRotator(Aim * 0.5f, 0.f, 0.f));
	for (int32 s = 0; s < 2; ++s) { Put(1, FVector(396.f - Kick, 46.f, 84.f), FRotator::ZeroRotator, s == 0); }
	for (int32 i = 0; i < 5; ++i)
	{
		const float X = 250.f - 122.f * i;
		Put(2, FVector(X, 0.f, 104.f));
		for (int32 s = 0; s < 2; ++s) { for (const float D : { 28.f, -28.f }) { Put(3, FVector(X + D, 58.f, 92.f), FRotator(0.f, 13.f * FMath::Sin(Walk + i * 1.1f + (D > 0.f ? 0.f : 0.55f) + s * PI), 0.f), s == 0); } }
	}
	Put(4, FVector(-302.f, 0.f, 102.f));
}

/** (Claude di Simo) sotto questa parte di vita il guscio e' saltato: il corpo della folla cambia modello. */
static constexpr float ShellAt = 0.55f;

void AEyeHorde::BodyUnit(int32 I, const FUnit& U, const FTransform& Root, const EyeBody::FStance& St, float Big, float Aim, float Kick)
{
	const float Cr = St.Cr;
	UEyeBodies* B = Bodies;
	if (!BI.bInit)
	{
		BI.bInit = true;
		auto Load = [B](int32* Out, std::initializer_list<const TCHAR*> Names) { int32 k = 0; for (const TCHAR* N : Names) { Out[k++] = N ? B->Piece(N) : -1; } };
		Load(BI.R, { TEXT("R_Busto"), TEXT("R_Testa"), TEXT("R_Coscia"), TEXT("R_CosciaS"), TEXT("R_Stinco"), TEXT("R_StincoS"), TEXT("R_Braccia"), TEXT("R_AlaD"), TEXT("R_AlaS") });
		Load(BI.P, { TEXT("P_Busto"), TEXT("P_Testa"), TEXT("P_Braccia"), TEXT("PC_Mano"), TEXT("PC_ManoS"), TEXT("PO_Busto"), TEXT("PO_Testa") });
		Load(BI.MG, { TEXT("MG_Busto"), TEXT("MG_Fiore"), TEXT("MG_FioreB"), TEXT("MG_FioreR"), TEXT("MG_Braccia") });
		Load(BI.MGLegs, { TEXT("MG_Coscia"), TEXT("MG_CosciaS"), TEXT("MG_Stinco"), TEXT("MG_StincoS") });
		Load(BI.MGArm, { TEXT("MG_Braccio"), TEXT("MG_BraccioS"), TEXT("MG_Avambraccio"), TEXT("MG_AvambraccioS") });
		Load(BI.RO, { TEXT("RO_Busto"), TEXT("RO_Testa"), TEXT("RO_Mano"), TEXT("RO_ManoS") });
		Load(BI.Legs, { TEXT("P_Coscia"), TEXT("P_CosciaS"), TEXT("P_Stinco"), TEXT("P_StincoS") });
		Load(BI.O, { TEXT("O_Cerchio"), TEXT("O_Nucleo"), TEXT("O_Armi"), TEXT("OO_Armi"), TEXT("O_AlaD"), TEXT("O_AlaS"), TEXT("O_AlaBassaD"), TEXT("O_AlaBassaS"), TEXT("OC_Armi") });
		Load(BI.V, { TEXT("V_Corpo"), TEXT("V_Testa"), TEXT("V_Addome"), TEXT("V_Zampa"), TEXT("V_Braccia"), TEXT("V_Mano"), TEXT("VO_Corpo"), TEXT("VO_Testa"), nullptr });
		const TCHAR* St[3] = { TEXT("AN_"), TEXT("AO_"), TEXT("AV_") };
		const TCHAR* Gn[5] = { TEXT("Fucile"), TEXT("Mitra"), TEXT("Razzo"), TEXT("Cecchino"), TEXT("Pistola") };
		for (int32 s = 0; s < 3; ++s) { for (int32 g = 0; g < 5; ++g) { BI.Gun[s][g] = B->Piece(*(FString(St[s]) + Gn[g])); } }
		Load(BI.Arm, { TEXT("RO_Braccio"), TEXT("RO_BraccioS"), TEXT("RO_Avambraccio"), TEXT("RO_AvambraccioS"), TEXT("PC_Braccio"), TEXT("PC_BraccioS"), TEXT("PC_Avambraccio"), TEXT("PC_AvambraccioS") });
		BI.Hammer = B->Piece(TEXT("Martello"));
		BI.Banner = B->Piece(TEXT("Stendardo"));
		// (Claude di Simo) i corpi nuovi, gli stessi dei giocatori; quando un soldato ha perso meta' della vita si vede la rovina sotto il guscio
		Load(BI.I[0], { TEXT("IF_Busto"), TEXT("IF_Testa"), TEXT("IF_Coscia"), TEXT("IF_CosciaS"), TEXT("IF_Stinco"), TEXT("IF_StincoS"), TEXT("I_Braccia") });
		Load(BI.I[1], { TEXT("I_Busto"), TEXT("I_Testa"), TEXT("I_Coscia"), TEXT("I_CosciaS"), TEXT("I_Stinco"), TEXT("I_StincoS"), TEXT("IR_Braccia") });
		Load(BI.IArm[0], { TEXT("IF_Braccio"), TEXT("IF_BraccioS"), TEXT("IF_Avambraccio"), TEXT("IF_AvambraccioS") });
		Load(BI.IArm[1], { TEXT("I_Braccio"), TEXT("I_BraccioS"), TEXT("I_Avambraccio"), TEXT("I_AvambraccioS") });
		Load(BI.Coat, { TEXT("I_CappottoS"), TEXT("I_CappottoD") });
		Load(BI.Pod, { TEXT("I_AlaS"), TEXT("I_AlaD") });
		Load(BI.S[0], { TEXT("SF_Corpo"), TEXT("SF_AliS"), TEXT("SF_AliD"), TEXT("SF_BracciaS"), TEXT("SF_BracciaD") });
		Load(BI.S[1], { TEXT("SR_Corpo"), TEXT("SF_AliS"), TEXT("SR_AliD"), TEXT("SF_BracciaS"), TEXT("SR_BracciaD") });
		BI.Soul = B->Piece(TEXT("S_Alone"));
		Load(BI.W[0], { TEXT("WF_Corpo"), TEXT("WF_Testa"), TEXT("WF_Addome"), TEXT("W_Falci") });
		Load(BI.W[1], { TEXT("W_Corpo"), TEXT("W_Testa"), TEXT("W_Addome"), TEXT("WR_Falci") });
		// (Claude di Manu) anche da lontano le zampe hanno il ginocchio (Terra/EyeSpiderGait.h)
		BI.bKnees = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_W_Tibia.SM_W_Tibia")) && LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_QP_Tibia.SM_QP_Tibia"));
		if (BI.bKnees) { Load(BI.WLeg, { TEXT("W_Femore"), TEXT("W_FemoreOssa") }); Load(BI.WShin, { TEXT("W_Tibia"), TEXT("W_TibiaOssa") }); }
		else { Load(BI.WLeg, { TEXT("W_Zampa"), TEXT("W_ZampaOssa") }); }
		static const TCHAR* const Cls[3][3] = { { TEXT("KF"), TEXT("KA"), TEXT("KN") }, { TEXT("FG"), TEXT("FA"), TEXT("FC") }, { TEXT("QR"), TEXT("QV"), TEXT("QP") } };
		static const TCHAR* const NI[10] = { TEXT("Busto"), TEXT("Testa"), TEXT("Coscia"), TEXT("CosciaS"), TEXT("Stinco"), TEXT("StincoS"), TEXT("Braccio"), TEXT("BraccioS"), TEXT("Avambraccio"), TEXT("AvambraccioS") };
		static const TCHAR* const NF[5] = { TEXT("Corpo"), TEXT("BracciaD"), TEXT("BracciaS"), TEXT("AliD"), TEXT("AliS") };
		static const TCHAR* const NQ[4] = { TEXT("Corpo"), TEXT("Testa"), TEXT("Addome"), TEXT("Falci") };
		for (int32 c = 0; c < 3; ++c)
		{
			for (int32 r = 0; r < 2; ++r)
			{
				auto Pc = [&](int32 f, const TCHAR* N) { return B->Piece(*FString::Printf(TEXT("%s%s_%s"), Cls[f][c], r ? TEXT("R") : TEXT("F"), N)); };
				for (int32 k = 0; k < 10; ++k) { BI.CI[c][r][k] = Pc(0, NI[k]); }
				for (int32 k = 0; k < 5; ++k) { BI.CF[c][r][k] = k < 3 || c == 1 ? Pc(1, NF[k]) : -1; }
				for (int32 k = 0; k < 4; ++k) { BI.CQ[c][r][k] = Pc(2, NQ[k]); }
			}
			BI.CLeg[c] = B->Piece(*FString::Printf(TEXT("%s_%s"), Cls[2][c], BI.bKnees ? TEXT("Femore") : TEXT("Zampa")));
			BI.CShin[c] = BI.bKnees ? B->Piece(*FString::Printf(TEXT("%s_Tibia"), Cls[2][c])) : -1;
		}
		Load(BI.Crate, { TEXT("VOL_R_Cassa"), TEXT("VOL_O_Cassa"), TEXT("VOL_V_Cassa") });
	}
	FEyeBodyLook L;
	L.Off = U.bAlive ? 0.f : 0.6f;
	L.Flash = 0.f;   // U.Flash e' il lampo dello sparo, non un colpo preso
	const bool bWorker = U.Kind == EyeHordeKind::Worker;
	const int32 Bare = !U.bAlive || U.HP < ShellAt * U.MaxHP ? 1 : 0;   // il guscio e' saltato
	const int32 Cl = U.Id % 3;   // (Claude di Simo) la classe; chi lavora tiene il corpo di prima
	const bool bClass = !bWorker && U.Side < 3 && (U.Side == 0 ? BI.CI[Cl][0][0] : U.Side == 1 ? BI.CF[Cl][0][0] : BI.CQ[Cl][0][0]) >= 0;
	// (Claude di Manu) chi porta i rifornimenti cammina con la cassa in braccio (il modello di quella da sbarco, in piccolo)
	const bool bCarry = bWorker && U.bAlive && U.Vel.Size2D() > 80.f;
	const FTransform CrateXf(FRotator(0.f, 90.f, 0.f), FVector(36.f, 0.f, 4.f), FVector(0.085f));
	const int32 G = U.Kind == EyeHordeKind::Heavy ? 1 : U.Kind == EyeHordeKind::Rocket ? 2 : U.Kind == EyeHordeKind::Sniper ? 3 : U.Kind == EyeHordeKind::Officer ? 4 : 0;
	// da morti il tempo si ferma piano: cerchi, ali e respiro si spengono (prima i Fedeli giravano anche da cadaveri)
	const float DeadT = U.bAlive ? 0.f : U.DeadTime;
	const float Ph = Time + I * 0.37f - DeadT + (U.bAlive ? 0.f : 1.4f * (1.f - FMath::Exp(-2.4f * DeadT)));
	// Variazioni ripetibili senza sorteggi ad ogni fotogramma.
	const float Profile = float((uint32(I)*2654435761u)>>28)/15.f-0.5f;
	const float Breath = U.bAlive ? FMath::Sin(Ph*(1.9f+Profile*0.3f)) : 0.f;
	if (U.Side == 1)
	{
		// (Claude di Simo) i Fedeli: la statua viva che fluttua. Sei ali, quattro braccia, l'alone dell'anima. Niente armi in mano
		const float K = bWorker ? 0.9f : 1.f;
		const float Fly = FMath::Clamp(St.Speed / 300.f, 0.f, 1.f);
		const FQuat Bank = FRotator(-Fly * 13.f * St.Dir.X - St.Lean * 1.4f + St.Flinch * 20.f, 0.f, Fly * 13.f * St.Dir.Y + St.Side * 1.4f).Quaternion();
		const FQuat Drift = U.bAlive && bClass ? FRotator(2.5f * FMath::Sin(Ph * 0.43f + 1.f), 0.f, 3.6f * FMath::Sin(Ph * 0.6f)).Quaternion() : FQuat::Identity;   // ondeggia come sott'acqua
		const FTransform Core = FTransform(Bank * Drift, FVector(-St.Flinch * 8.f, 0.f, (bWorker ? 113.3f : 118.f) + FMath::Sin(Ph * 1.7f) * 3.f), FVector(K)) * Root;
		B->Put(bClass ? BI.CF[Cl][Bare][0] : BI.S[Bare][0], Core, L);
		if (U.bAlive && BI.Soul >= 0) { B->Put(BI.Soul, FTransform(FQuat::Identity, FVector(-22.f, 0.f, 66.f + 3.f * FMath::Sin(Ph * 1.1f)), FVector(1.15f + 0.08f * FMath::Sin(Ph * 1.7f))) * Core, L); }
		const float Run = FMath::Clamp(U.Vel.Size2D() / 300.f, 0.f, 1.f);
		const float Flap = FMath::Sin(Ph * 2.1f + 4.f * U.FlightPhase) * (6.f + Run * 12.f) * FMath::Exp(-3.f * DeadT);
		const float Drop = U.bAlive ? 0.f : EyeMotion::Ease(DeadT / 0.7f);   // le ali si chiudono sul corpo
		for (int32 s = -1; s <= 1; s += 2)
		{
			const int32 k = s > 0 ? 1 : 0;
			if (!bClass || Cl == 1) B->Put(bClass ? BI.CF[Cl][Bare][k ? 3 : 4] : BI.S[Bare][1 + k], FTransform(FRotator(Flap * 0.2f, 0.f, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(s * (Flap - Drop * (34.f + Profile * 20.f)))), FVector(-12.f, s * 7.f, 26.f)) * Core, L);
			// le mani scagliano la magia: vanno avanti a ogni colpo
			B->Put(bClass ? BI.CF[Cl][Bare][k ? 1 : 2] : BI.S[Bare][3 + k], FTransform(FRotator(Aim * 0.5f + Kick * 1.4f + Breath * 2.f, s * (-Kick * 3.f + FMath::Sin(Ph * 0.8f + k) * 3.f), s * Drop * 20.f), FVector(-2.f, s * 20.f, 34.f)) * Core, L);
		}
		return;
	}
	if (U.Side == 2)
	{
		// (Claude di Simo) i Fnord: la cacciatrice, sei zampe che camminano a tre a tre e due falci. Niente fucile
		const float Amp = FMath::Clamp(U.Vel.Size2D() / 250.f, 0.f, 1.f);
		const FQuat Tip = FRotator(-St.Lean * 0.8f + St.Flinch * 11.f + FMath::Sin(U.Anim * 2.f) * 1.6f * Amp, FMath::Sin(U.Anim) * 3.f * Amp, St.Side * 0.8f + FMath::Sin(U.Anim) * 2.4f * Amp).Quaternion();
		const FTransform C = FTransform(Tip, FVector(0.f, 0.f, 78.f * Big - Cr * 20.f + FMath::Abs(FMath::Sin(U.Anim)) * 3.f * Amp - St.Flinch * 6.f), FVector(Big)) * Root;
		B->Put(bClass ? BI.CQ[Cl][Bare][0] : BI.W[Bare][0], C, L);
		B->Put(bClass ? BI.CQ[Cl][Bare][1] : BI.W[Bare][1], FTransform(U.bAlive && bClass ? FRotator(Aim * 0.4f + FEyeAlive::Snap(Ph * 1.7f, I + 4, 9.f) * 9.f, FEyeAlive::Snap(Ph * 1.1f, I + 8, 9.f) * 24.f * (1.f - 0.7f * Amp), FEyeAlive::Snap(Ph * 1.7f, I, 9.f) * 20.f) : FRotator(Aim * 0.4f, 0.f, 0.f), FVector(44.f, 0.f, 62.f)) * C, L);
		B->Put(bClass ? BI.CQ[Cl][Bare][2] : BI.W[Bare][2], FTransform(FRotator(Breath*3.f, Profile*4.f, 0.f), FVector(-26.f, 0.f, 2.f), FVector(1.f+Profile*0.10f)) * C, L);
		static const float A[3] = { 50.f, 92.f, 138.f };
		for (int32 s = -1; s <= 1; s += 2)
		{
			for (int32 k = 0; k < 3; ++k)
			{
				const float P = U.Anim + ((k + (s > 0 ? 1 : 0)) % 2) * PI;
				const EyeMotion::FStep Foot = EyeMotion::Step(P);   // la zampa a terra resta piantata, poi scatta in avanti sollevata
				const float Sw = Foot.Reach * 14.f * Amp, Up = Foot.Lift * 19.f * Amp + Cr * 12.f;
				const float Ar = FMath::DegreesToRadians(A[k]);
				const int32 Old = Bare && (k + (s > 0 ? 1 : 0)) % 2 ? 1 : 0;
				const FVector Hip(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -5.f);
				const EyeSpider::FGeom& Gm = EyeSpider::Geom(bClass ? Cl + 1 : 0);
				auto Leg = [&](const FRotator& H, float Kn)
				{
					const FTransform T = FTransform(H, Hip) * C;
					B->Put(bClass ? BI.CLeg[Cl] : BI.WLeg[Old], T, L);
					B->Put(bClass ? BI.CShin[Cl] : BI.WShin[Old], FTransform(FRotator(Kn, 0.f, 0.f), FVector(Gm.Knee.X, 0.f, Gm.Knee.Y)) * T, L);
				};
				if (BI.bKnees && U.bAlive)
				{
					// il piede in appoggio sta fermo sul terreno: il corpo ci passa sopra
					const int32 Li = k + (s > 0 ? 3 : 0);
					const float Ry = FMath::DegreesToRadians(EyeSpider::RestYaw(Li)), Span = FMath::Min(EyeBody::Cycle(U.Vel.Size2D()) * 0.25f, 52.f) * Amp / Big;
					FVector Dir = Root.InverseTransformVectorNoScale(U.Vel.GetSafeNormal2D());
					if (Dir.IsNearlyZero()) { Dir = FVector(1.f, 0.f, 0.f); }
					const FVector W0(Hip.X + FMath::Cos(Ry) * Gm.Tip.X, Hip.Y + FMath::Sin(Ry) * Gm.Tip.X, 0.f);
					const FVector Ft = C.InverseTransformPosition(Root.TransformPosition((W0 + Dir * Foot.Reach * Span + FVector(0.f, 0.f, Foot.Lift * 24.f * Amp)) * Big));
					const EyeSpider::FPose Q = EyeSpider::Solve(Gm, Ft - Hip, EyeSpider::RestYaw(Li));
					Leg(Q.Hip, Q.Knee);
					continue;
				}
				if (!U.bAlive)
				{
					// cedono aprendosi, poi si rattrappiscono con qualche scatto
					const bool bFlip = (uint32(I) * 2654435761u >> 20) % 3 != 0;
					const int32 n = k + (s > 0 ? 3 : 0);
					const float Curl = EyeMotion::Ease((DeadT - (bFlip ? 0.7f : 0.85f)) / 0.8f), Give = EyeMotion::Ease(DeadT / 0.26f) * (48.f + 6.f * k);
					const float Shut = bFlip ? -66.f - 6.f * ((n * 7) % 3) : 44.f + 5.f * ((n * 5) % 3), Jerk = FMath::Exp(-1.5f * DeadT) * FMath::Sin(DeadT * (19.f + n * 2.3f) + n * 1.9f) * 17.f;
					if (BI.bKnees) { Leg(FRotator(FMath::Lerp(Give, Shut, Curl) + Jerk, s * FMath::Lerp(A[k], 92.f + (A[k] - 92.f) * 0.55f, Curl) + Jerk * 0.4f, 0.f), -46.f * Curl + Jerk * 0.8f); continue; }
					B->Put(bClass ? BI.CLeg[Cl] : BI.WLeg[Bare && (k + (s > 0 ? 1 : 0)) % 2 ? 1 : 0], FTransform(FRotator(FMath::Lerp(Give, Shut, Curl) + Jerk, s * FMath::Lerp(A[k], 92.f + (A[k] - 92.f) * 0.55f, Curl) + Jerk * 0.4f, 0.f), FVector(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -5.f)) * C, L);
					continue;
				}
				B->Put(bClass ? BI.CLeg[Cl] : BI.WLeg[Bare && (k + (s > 0 ? 1 : 0)) % 2 ? 1 : 0], FTransform(FRotator(Up, s * (A[k] + (k % 2 ? 6.f : -6.f)) - Sw * s, 0.f), FVector(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -5.f)) * C, L);
			}
		}
		// le falci: chi lavora le usa per costruire, chi combatte le abbatte a ogni colpo; la cassa si porta sulla schiena
		const float Hit = bWorker ? (U.Vel.Size2D() < 80.f && U.bAlive ? FMath::Sin(Time * 9.f + I * 1.7f) * 22.f : 0.f) : Aim - Kick * 5.f;
		B->Put(bClass ? BI.CQ[Cl][Bare][3] : BI.W[Bare][3], FTransform(FRotator(Hit + Breath * 2.f - (U.bAlive ? 0.f : 30.f * EyeMotion::Ease(DeadT / 0.6f)), 0.f, 0.f), FVector::ZeroVector) * C, L);
		if (bCarry) { B->Put(BI.Crate[2], FTransform(FRotator(0.f, 90.f, 0.f), FVector(-30.f, 0.f, 34.f), FVector(0.085f)) * C, L); }
		return;
	}
	// gli umani: i Seguaci (rossi) e i predoni
	const bool bRed = U.Side == 0;
	EyeBody::FPose P;
	EyeBody::Stand(Root, St, Big, P);
	const FTransform& Ch = P.Chest;
	const float Walk = P.Swing;
	if (bWorker)
	{
		EyeBody::Legs(B, BI.Legs[0], BI.Legs[1], BI.Legs[2], BI.Legs[3], P, L);
		B->Put(bRed ? BI.RO[0] : BI.P[5], Ch, L);
		B->Put(bRed ? BI.RO[1] : BI.P[6], FTransform(FRotator((U.Vel.Size2D() < 80.f ? Aim * 0.3f : 0.f) + P.Lean * 0.8f, -P.Yaw, 0.f), EyeBody::Collo) * Ch, L);
		// la destra alza il martello e batte piegando il gomito; la sinistra oscilla col passo
		const int32 A0 = bRed ? 0 : 4;
		const float Hit = FMath::Max(0.f, Aim);
		if (bCarry)
		{
			B->Put(BI.Crate[U.Side < 3 ? U.Side : 0], CrateXf * Ch, L);
			EyeBody::Reach(B, BI.Arm[A0], BI.Arm[A0 + 2], Ch, false, FVector(33.f, 15.f, 6.f), L);
			EyeBody::Reach(B, BI.Arm[A0 + 1], BI.Arm[A0 + 3], Ch, true, FVector(33.f, -15.f, 6.f), L);
			return;
		}
		const FTransform Hand = EyeBody::Arm(B, BI.Arm[A0], BI.Arm[A0 + 2], Ch, false, 40.f + Hit * 0.8f, 30.f + Hit * 0.6f, 8.f, L);
		B->Put(BI.Hammer, FTransform(FVector(4.f, 0.f, -31.f)) * Hand, L);
		EyeBody::Arm(B, BI.Arm[A0 + 1], BI.Arm[A0 + 3], Ch, true, -Walk * 28.f, 12.f + FMath::Max(0.f, -Walk) * 25.f, 7.f, L);
		return;
	}
	if (bRed && bClass)
	{
		// (Claude di Simo) IL ROBOT: niente fucile in mano, l'arma e' il braccio destro. Da fermo lo tiene basso, sparando si distende
		const int32* Id = BI.CI[Cl][Bare];
		EyeBody::Legs(B, Id[2], Id[3], Id[4], Id[5], P, L);
		B->Put(Id[0], Ch, L);
		const float Scan = U.bAlive ? FEyeAlive::Snap(Ph * 0.6f, I) * 34.f * U.Rest : 0.f;   // a scatti, come una telecamera
		B->Put(Id[1], FTransform(FRotator(Aim * 0.4f + P.Lean * 0.85f - St.Limp * 14.f, -P.Yaw + Scan, St.Limp * Profile * 60.f), EyeBody::Collo) * Ch, L);
		const float Fall = U.bAlive ? 0.f : EyeMotion::Ease(DeadT / 0.45f), Up = (1.f - U.Rest * 0.75f) * (1.f - Fall);
		EyeBody::Arm(B, Id[6], Id[8], Ch, false, FMath::Lerp(Walk * 22.f, 74.f + Aim + P.Lean, Up) - Kick * 1.6f * Up + Fall * (40.f + Profile * 90.f), FMath::Lerp(26.f, 12.f, Up) + Kick * 2.4f * Up, 7.f + Fall * 45.f, L);
		EyeBody::Arm(B, Id[7], Id[9], Ch, true, FMath::Lerp(-Walk * 26.f, 30.f + Aim * 0.4f, Up) + Fall * (60.f - Profile * 120.f), FMath::Lerp(18.f, 62.f, Up), 8.f + Fall * 40.f, L);
		if (U.Kind == EyeHordeKind::Banner) { B->Put(BI.Banner, FTransform(FRotator(Walk * 4.f, 0.f, Walk * 3.f), FVector(-24.f, -10.f, 20.f)) * Ch, L); }
		return;
	}
	if (bRed) { const int32* Id = BI.I[Bare]; EyeBody::Legs(B, Id[2], Id[3], Id[4], Id[5], P, L); }
	else { EyeBody::Legs(B, BI.MGLegs[0], BI.MGLegs[1], BI.MGLegs[2], BI.MGLegs[3], P, L); }
	// il busto ondeggia col passo; la testa resta dritta verso il bersaglio e, se non c'e' nessuno, si guarda intorno
	B->Put(bRed ? BI.I[Bare][0] : BI.MG[0], Ch, L);
	if (bRed && !Bare)
	{
		// (Claude di Simo) le due falde del giaccone: ognuna segue la sua coscia
		for (int32 s = 0; s < 2; ++s)
		{
			const float Thigh = FRotator::NormalizeAxis(P.Leg[s][0].GetRelativeTransform(Ch).Rotator().Pitch);
			const FQuat Q = FRotator(FMath::Clamp(Thigh * (Thigh > 0.f ? 0.62f : 0.8f) - P.Run * 6.f, -50.f, 60.f), 0.f, 0.f).Quaternion();
			const FVector Pv(0.f, 0.f, 9.f);
			B->Put(BI.Coat[s], FTransform(Q, Pv - Q.RotateVector(Pv)) * Ch, L);
		}
	}
	const float Look = U.bAlive ? (FMath::Sin(Ph * 0.41f + I) + 0.6f * FMath::Sin(Ph * 0.93f + I * 2.f)) * 21.f * U.Rest : 0.f;
	B->Put(bRed ? BI.I[Bare][1] : BI.MG[I % 3 == 0 ? 2 : 1], FTransform(FRotator(Aim * 0.4f + P.Lean * 0.85f + Breath * 0.6f - St.Limp * 14.f - U.Reload * 24.f, -P.Yaw + Look, Profile * 6.f + St.Limp * Profile * 60.f), EyeBody::Collo, FVector(1.f+Profile*0.11f)) * Ch, L);
	const int32* ArmId = bRed ? BI.IArm[1] : BI.MGArm;
	if (!U.bAlive && ArmId[0] >= 0)
	{
		// (Claude di Manu) da morti le mani mollano il fucile: le braccia si aprono ognuna a modo suo e l'arma cade li' accanto
		struct FFling { float S0, E0, O0, S1, E1, O1; };   // spalla, gomito, in fuori: sinistra e destra, a fine caduta
		static const FFling Flings[6] = { { 150.f, 22.f, 24.f, 34.f, 40.f, 58.f }, { 20.f, 55.f, 66.f, 118.f, 24.f, 52.f }, { 88.f, 18.f, 78.f, 80.f, 26.f, 74.f },
			{ 34.f, 96.f, 6.f, 44.f, 104.f, 4.f }, { -24.f, 20.f, 40.f, 140.f, 34.f, 30.f }, { 60.f, 70.f, 50.f, -30.f, 12.f, 34.f } };
		const FFling& F = Flings[(uint32(I) * 2654435761u >> 23) % 6];
		const float Go = EyeMotion::Ease((DeadT - 0.04f) / 0.42f), Down = St.Limp, Wild = FMath::Exp(-3.6f * DeadT) * FMath::Sin(DeadT * 21.f + I);
		// in ginocchio pendono; cadendo volano dove capita
		auto One = [&](bool bLeft, float S, float E, float O)
		{
			const float Kn = bLeft ? 8.f : 14.f;
			return EyeBody::Arm(B, ArmId[bLeft ? 1 : 0], ArmId[bLeft ? 3 : 2], Ch, bLeft,
				FMath::Lerp(FMath::Lerp(62.f, Kn, Go), S, Down) + Wild * 26.f, FMath::Lerp(FMath::Lerp(58.f, 14.f, Go), E, Down), FMath::Lerp(FMath::Lerp(6.f, 16.f, Go), O, Down) + Wild * 9.f, L);
		};
		One(true, F.S0, F.E0, F.O0);
		const FTransform Hand = One(false, F.S1, F.E1, F.O1);
		if (U.Fly.Hit) { B->Put(BI.Gun[0][G], FTransform(FRotator(-80.f, 0.f, 0.f), FVector(0.f, 0.f, -31.f)) * Hand, L); }
		else
		{
			// l'arma: scivola, gira e batte per terra
			const float t = FMath::Clamp((DeadT - 0.06f) / 0.46f, 0.f, 1.f), Hop = DeadT > 0.52f && DeadT < 0.74f ? FMath::Sin(PI * (DeadT - 0.52f) / 0.22f) * 7.f : 0.f;
			const float Sd = Profile > 0.f ? 1.f : -1.f;
			const FVector At(30.f + 26.f * t, Sd * (10.f + 34.f * t), FMath::Lerp(122.f, 5.f, t * t) + Hop - FMath::Max(0.f, DeadT - (CorpseTime - 4.f)) * 30.f);
			const FTransform Up(FRotator(0.f, U.ShowYaw, 0.f), U.Pos - GetActorLocation());
			B->Put(BI.Gun[0][G], FTransform(FRotator(-26.f * FMath::Sin(PI * t), Sd * (30.f + Profile * 160.f) * t, 86.f * Sd * t), At) * Up, L);
		}
	}
	else
	{
	// le braccia col fucile girano attorno alle spalle: la mira resta ferma anche se il corpo si muove; senza nemici il fucile
	// si abbassa; il rinculo spinge indietro e alza la canna
	const float Bob = FMath::Abs(Walk) * 1.6f * (0.4f + 0.6f * U.Rest), Low = U.Rest * FMath::Lerp(27.f, 17.f, P.Run) - U.Reload * (9.f + 5.f * FMath::Sin(Time * 11.f));
	const FTransform Sh = FTransform(FRotator(Aim + P.Lean * 0.9f - Low + Kick * 0.9f + Bob + Breath * 0.5f - St.Limp * 22.f, -P.Yaw + Walk * 3.f - U.Rest * 9.f - U.Reload * 12.f, U.Reload * 26.f), FVector(0.f, 0.f, EyeBody::Spalla.Z + Bob * 0.6f)) * Ch;
	B->Put(bRed ? BI.I[Bare][6] : BI.MG[4], FTransform(FVector(-Kick, 0.f, 0.f)) * Sh, L);
	B->Put(BI.Gun[0][G], FTransform(EyeBody::Arma - FVector(Kick, 0.f, EyeBody::Spalla.Z)) * Sh, L);
	}
	if (bRed)
	{
		// i reattori dello zaino: tremano appena
		const float Run = FMath::Clamp(U.Vel.Size2D() / 300.f, 0.f, 1.f);
		const float Flap = FMath::Sin(Ph*1.6f + U.Anim*0.4f) * (4.f+Run*14.f)+Profile*8.f;
		B->Put(BI.Pod[1], FTransform(FRotator(Flap * 0.1f, 0.f, 0.f), FVector(-19.f, 9.f, 50.f)) * Ch, L);
		B->Put(BI.Pod[0], FTransform(FRotator(Flap * 0.1f, 0.f, 0.f), FVector(-19.f, -9.f, 50.f)) * Ch, L);
	}
	if (U.Kind == EyeHordeKind::Banner) { B->Put(BI.Banner, FTransform(FRotator(Walk * 4.f, 0.f, Walk * 3.f), FVector(-24.f, -10.f, 20.f)) * Ch, L); }
}
