#include "Terra/EyeCitizens.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeBodies.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraDirector.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "EngineUtils.h"

using namespace EyeTerra;

int32 AEyeCitizens::FMute::Depth = 0;

namespace
{
	TWeakObjectPtr<AEyeCitizens> GCitizens;
	constexpr int32 MaxPeople = 110;
	constexpr int32 CubesOf = 9, CylsOf = 2;   // pezzi a testa (piu' una sfera e una luce)
	constexpr float BodyTime = 25.f;
	const FTransform Gone(FQuat::Identity, FVector(0.f, 0.f, -200000.f), FVector::ZeroVector);

	FTransform Bit(const FTransform& Root, const FVector& Loc, const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator)
	{
		return FTransform(Rot.Quaternion(), Loc, Size / 100.f) * Root;
	}

	constexpr float QuietTime = 5.f;   // secondi senza altri danni prima di mettere mano a un cantiere

	/** Ogni quanti secondi gli abitanti fanno il giro delle riparazioni: 45 minuti (-EyeRepairDelay=N per le prove). */
	float RepairDelay()
	{
		static float D = -1.f;
		if (D < 0.f) { D = 45.f * 60.f; FParse::Value(FCommandLine::Get(), TEXT("EyeRepairDelay="), D); }
		return D;
	}

	FLinearColor AccentOf(int32 Side)
	{
		static const FLinearColor A[4] = { FLinearColor(0.75f, 0.07f, 0.05f), FLinearColor(0.95f, 0.72f, 0.2f), FLinearColor(0.25f, 0.75f, 0.2f), FLinearColor(0.5f, 0.1f, 0.06f) };
		return A[FMath::Clamp(Side, 0, 3)];
	}

	FLinearColor ClothOf(int32 Side, int32 Style)
	{
		static const FLinearColor C[4][4] = {
			{ FLinearColor(0.1f, 0.03f, 0.03f), FLinearColor(0.06f, 0.055f, 0.06f), FLinearColor(0.28f, 0.05f, 0.04f), FLinearColor(0.14f, 0.1f, 0.09f) },     // Seguaci
			{ FLinearColor(0.62f, 0.56f, 0.42f), FLinearColor(0.5f, 0.36f, 0.14f), FLinearColor(0.7f, 0.68f, 0.62f), FLinearColor(0.3f, 0.2f, 0.12f) },        // Fedeli
			{ FLinearColor(0.08f, 0.2f, 0.06f), FLinearColor(0.16f, 0.12f, 0.2f), FLinearColor(0.2f, 0.26f, 0.06f), FLinearColor(0.05f, 0.11f, 0.1f) },         // Fnord
			{ FLinearColor(0.2f, 0.14f, 0.09f), FLinearColor(0.12f, 0.13f, 0.1f), FLinearColor(0.25f, 0.2f, 0.14f), FLinearColor(0.16f, 0.07f, 0.05f) },        // predoni
		};
		return C[FMath::Clamp(Side, 0, 3)][Style & 3];
	}
}

AEyeCitizens::AEyeCitizens()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = false;
	auto Make = [this](const TCHAR* Name, bool bShadow)
	{
		UEyeHordeISM* C = CreateDefaultSubobject<UEyeHordeISM>(Name);
		C->SetupAttachment(RootComponent);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(bShadow);
		C->NumCustomDataFloats = 4;
		C->bUseDefaultCollision = false;
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	Cubes = Make(TEXT("CitCubes"), true);
	Spheres = Make(TEXT("CitSpheres"), true);
	Cyls = Make(TEXT("CitCyls"), true);
	Glows = Make(TEXT("CitGlows"), false);
	Bodies = CreateDefaultSubobject<UEyeBodies>(TEXT("CitBodies"));
	Bodies->SetupAttachment(RootComponent);
}

AEyeCitizens* AEyeCitizens::Get(const UObject* Ctx, bool bCreate)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	if (GCitizens.IsValid() && GCitizens->GetWorld() == World) { return GCitizens.Get(); }
	if (!bCreate) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GCitizens = World->SpawnActor<AEyeCitizens>(AEyeCitizens::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
	return GCitizens.Get();
}

void AEyeCitizens::InitMeshes()
{
	if (bMeshes) { return; }
	bMeshes = true;
	auto Init = [](UEyeHordeISM* C, TArray<FTransform>& Xf, int32 N, const TCHAR* Shape, const TCHAR* Mat)
	{
		EyeAssets::PutShape(C, Shape);
		C->SetMaterial(0, EyeAssets::Material(Mat));
		Xf.Init(Gone, N);
		C->AddInstances(Xf, false, false, false);
	};
	Init(Cubes, CubeXf, MaxPeople * CubesOf, TEXT("Cube"), TEXT("M_TerraParticle"));
	Init(Spheres, SphereXf, MaxPeople, TEXT("Sphere"), TEXT("M_TerraParticle"));
	Init(Cyls, CylXf, MaxPeople * CylsOf, TEXT("Cylinder"), TEXT("M_TerraParticle"));
	Init(Glows, GlowXf, MaxPeople, TEXT("Cube"), TEXT("M_TerraGlowParticle"));
	People.SetNum(MaxPeople);
}

// ----------------------------------------------------------------------
// I danni: quali blocchi mancano
// ----------------------------------------------------------------------
int32 AEyeCitizens::ZoneOf(const FIntVector& V) const
{
	auto In = [&V](const FZone& Z)
	{
		if (FVector2D::DistSquared(Z.Center, FVector2D(V.X, V.Y)) > Z.R2) { return false; }
		if (!Z.bCapital) { return true; }
		// la base dei giocatori (bunker, porte, piazzole, navi posate): quella e' affare loro e del ragno
		const double X = V.X - (Z.Center.X + 7.0), Y = V.Y - (Z.Center.Y + 176.0);
		return !(FMath::Abs(X) <= 52.0 && Y >= -76.0 && Y <= 46.0);
	};
	if (Zones.IsValidIndex(LastZone) && In(Zones[LastZone])) { return LastZone; }
	for (int32 i = 0; i < Zones.Num(); ++i)
	{
		if (In(Zones[i])) { LastZone = i; return i; }
	}
	return -1;
}

void AEyeCitizens::OnVoxel(const AEyeVoxelWorld* W, const FIntVector& V, uint8 Old, uint8 New, bool bFalling)
{
	if (FMute::Depth > 0 || !W || !GCitizens.IsValid() || GCitizens->GetWorld() != W->GetWorld()) { return; }
	if (EyeBase::PointAt(W->GetGen(), V.X, V.Y) >= 0) { return; }   // (Claude di Manu) alle caserme pensano gli operai
	GCitizens->Voxel(V, Old, New, bFalling);
}

void AEyeCitizens::Voxel(const FIntVector& V, uint8 OldT, uint8 NewT, bool bFalling)
{
	const uint8 Old = OldT & (uint8)~BloodFlag, New = NewT & (uint8)~BloodFlag;
	if (Old == New) { return; }   // solo una macchia di sangue
	const int32 Zi = ZoneOf(V);
	if (Zi < 0 || V.Z < Zones[Zi].Ground - 5) { return; }
	const FIntPoint K(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize));
	FSite* S = Sites.Find(K);
	if (New != 0 && New != Scorched)
	{
		const uint8* Was = S ? S->Cells.Find(V) : nullptr;
		if (Was && !bFalling && (bRestoring || *Was == New))
		{
			// rimesso com'era (chi e' entrato in partita capisce da qui che chi ospita sta riparando)
			if (EyeNet::IsApplying()) { S->bDue = true; }
			S->Cells.Remove(V);
			S->Rubble.Remove(V);
			if (Fixed.Num() < 80) { Fixed.Add({ V, New }); }
			return;
		}
		if (bFalling)
		{
			FSite& T = Sites.FindOrAdd(K);
			T.City = Zones[Zi].City;
			T.Rubble.Add(V);
			T.bOrdered = false;
			T.LastHit = GetWorld()->GetTimeSeconds();
			return;
		}
		// messo da un giocatore (o una nave posata): li' non si tocca piu'
		if (Was) { S->Cells.Remove(V); }
		if (Placed.Num() < 400000) { Placed.Add(V); }
		return;
	}
	// tolto (o bruciato)
	if (S && S->Rubble.Contains(V))
	{
		if (New == 0) { S->Rubble.Remove(V); }
		return;
	}
	if (Placed.Contains(V))
	{
		if (New == 0) { Placed.Remove(V); }
		return;
	}
	if (Old == 0 || bRestoring || IsCrate(Old)) { return; }   // (le casse rotte non tornano piene)
	FSite& T = Sites.FindOrAdd(K);
	T.City = Zones[Zi].City;
	T.LastHit = GetWorld()->GetTimeSeconds();
	T.bOrdered = false;
	if (!T.Cells.Contains(V)) { T.Cells.Add(V, Old); }
}

bool AEyeCitizens::IsRestoring()
{
	return GCitizens.IsValid() && GCitizens->bRestoring;
}

bool AEyeCitizens::InBattle(int32 City) const
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (const TPair<double, bool>* C = BattleCache.Find(City); C && Now - C->Key < 1.0) { return C->Value; }
	int32 Present = 0;
	for (int32 s = 0; s < EyeConquest::Sides; ++s) { Present += EyeConquest::Garrison(this, City, s) > 0 ? 1 : 0; }
	bool bFight = Present >= 2;
	if (const EyeConquest::FLayout* L = EyeConquest::Get(this); L && L->Cities.IsValidIndex(City))
	{
		const EyeConquest::FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			const FEyeNetFront* Fr = EyeConquest::Front(this, p);
			bFight |= Fr && Fr->Capper >= 0;
		}
	}
	BattleCache.Add(City, TPair<double, bool>(Now, bFight));
	return bFight;
}

int32 AEyeCitizens::BrokenIn(int32 City) const
{
	int32 N = 0;
	for (const TPair<FIntPoint, FSite>& S : Sites) { if (S.Value.City == City) { N += S.Value.Cells.Num() + S.Value.Rubble.Num(); } }
	return N;
}

void AEyeCitizens::OrderRepair(int32 City)
{
	for (TPair<FIntPoint, FSite>& S : Sites) { if (S.Value.City == City) { S.Value.bDue = S.Value.bForce = true; } }
}

bool AEyeCitizens::IsReady(const FSite& S) const
{
	return S.bDue && (S.Cells.Num() || S.Rubble.Num()) && GetWorld()->GetTimeSeconds() - S.LastHit > QuietTime && (S.bForce || !InBattle(S.City));
}

// ----------------------------------------------------------------------
// Chi ospita: i blocchi tornano al loro posto
// ----------------------------------------------------------------------
void AEyeCitizens::Repair(AEyeVoxelWorld& W, float Dt)
{
	RepairT -= Dt;
	if (RepairT > 0.f) { return; }
	RepairT = 0.2f;
	// il giro delle riparazioni: tocca a tutto quello che e' rotto adesso; le citta' sotto attacco aspettano la fine
	const double Clock = GetWorld()->GetTimeSeconds();
	if (Clock >= NextRepair)
	{
		if (NextRepair > 0.0) { for (TPair<FIntPoint, FSite>& S : Sites) { S.Value.bDue = true; } }
		NextRepair = (NextRepair > 0.0 ? Clock : 0.0) + RepairDelay();
	}
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	// i cantieri pronti, prima quelli vicini a un giocatore
	TArray<TPair<double, FIntPoint>> Ready;
	int32 Total = 0;
	for (auto It = Sites.CreateIterator(); It; ++It)
	{
		const FSite& S = It.Value();
		if (S.Cells.Num() == 0 && S.Rubble.Num() == 0) { It.RemoveCurrent(); continue; }
		if (!IsReady(S)) { continue; }
		Total += S.Cells.Num() + S.Rubble.Num();
		const FVector2D At((It.Key().X + 0.5) * ChunkSize * VoxelSize, (It.Key().Y + 0.5) * ChunkSize * VoxelSize);
		double D = 1e18;
		for (const AEyeSurvivor* P : All)
		{
			if (P) { D = FMath::Min(D, FVector2D::DistSquared(At, FVector2D(P->GetActorLocation()))); }
		}
		Ready.Add(TPair<double, FIntPoint>(D, It.Key()));
	}
	if (Ready.Num() == 0) { return; }
	Ready.Sort([](const TPair<double, FIntPoint>& A, const TPair<double, FIntPoint>& B) { return A.Key < B.Key; });
	const int32 Active = FMath::Min(Ready.Num(), 4);
	const int32 Each = FMath::Clamp(Total / 600, 6, 32) / FMath::Min(Active, 2) + 1;   // in tutto da 30 a 300 blocchi al secondo
	TGuardValue<bool> Guard(bRestoring, true);
	for (int32 a = 0; a < Active; ++a)
	{
		FSite& S = Sites[Ready[a].Value];
		// prima le macerie, dall'alto
		if (S.Rubble.Num())
		{
			TArray<FIntVector> R = S.Rubble.Array();
			R.Sort([](const FIntVector& A, const FIntVector& B) { return A.Z > B.Z; });
			for (int32 k = 0; k < R.Num() && k < Each * 3; ++k)
			{
				if (W.GetVoxel(R[k]) != 255) { W.SetVoxel(R[k], 0); }
				S.Rubble.Remove(R[k]);
			}
			continue;
		}
		if (!S.bOrdered)
		{
			S.bOrdered = true;
			S.Cells.GenerateKeyArray(S.Order);
			S.Order.Sort([](const FIntVector& A, const FIntVector& B) { return A.Z != B.Z ? A.Z > B.Z : (A.Y != B.Y ? A.Y > B.Y : A.X > B.X); });
		}
		int32 Put = 0;
		for (int32 Look = 0; Look < Each + 40 && Put < Each && S.Order.Num(); ++Look)
		{
			const FIntVector V = S.Order.Pop(EAllowShrinking::No);
			const uint8* Found = S.Cells.Find(V);
			if (!Found) { continue; }
			const uint8 Type = *Found;
			const FVector C = AEyeVoxelWorld::VoxelCenter(V);
			bool bOccupied = false;
			for (const AEyeSurvivor* P : All)
			{
				if (!P) { continue; }
				const FVector D = C - P->GetActorLocation();
				bOccupied |= FMath::Abs(D.X) < 85.f && FMath::Abs(D.Y) < 85.f && FMath::Abs(D.Z) < 230.f;
			}
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It && !bOccupied; ++It)
			{
				const FVector D = C - It->GetActorLocation();
				bOccupied = D.SizeSquared2D() < FMath::Square(420.f) && D.Z > -20.f && D.Z < 320.f;
			}
			if (bOccupied) { continue; }   // c'e' qualcuno: si riprova al giro dopo (sotto)
			const uint8 Now = W.GetVoxel(V);
			if (Now == 255) { continue; }
			if (Now != 0 && (Now & (uint8)~BloodFlag) != Scorched) { S.Cells.Remove(V); continue; }
			W.SetVoxel(V, Type);
			S.Cells.Remove(V);
			++Put;
		}
		// finito il giro ma ne mancano ancora (c'era qualcuno in mezzo): fra poco si riprova
		if (S.Order.Num() == 0 && S.Cells.Num())
		{
			S.bOrdered = false;
			S.LastHit = Clock - QuietTime + 4.0;
		}
	}
}

// ----------------------------------------------------------------------
// La gente
// ----------------------------------------------------------------------
void AEyeCitizens::NextCorner(FCit& C, const FZone& Z) const
{
	// il prossimo incrocio lungo la strada
	const double Pitch = FGenerator::LotPitch;
	const double A = (C.Axis == 0 ? C.Pos.X : C.Pos.Y) / VoxelSize - (C.Axis == 0 ? Z.Center.X : Z.Center.Y);
	const double B = (C.Axis == 0 ? C.Pos.Y : C.Pos.X) / VoxelSize - (C.Axis == 0 ? Z.Center.Y : Z.Center.X);
	const double I = C.Dir > 0 ? FMath::FloorToDouble((A - C.Lane) / Pitch + 1.04) : FMath::CeilToDouble((A - C.Lane) / Pitch - 1.04);
	const double GA = I * Pitch + C.Lane;
	const double GB = FMath::RoundToDouble((B - C.Lane) / Pitch) * Pitch + C.Lane;
	const double X = Z.Center.X + (C.Axis == 0 ? GA : GB), Y = Z.Center.Y + (C.Axis == 0 ? GB : GA);
	C.Goal = FVector(X * VoxelSize, Y * VoxelSize, C.Pos.Z);
	if (FVector2D::DistSquared(FVector2D(X, Y), Z.Center) > Z.R2 * 0.95) { C.Dir = -C.Dir; }
}

void AEyeCitizens::Dress(FCit& C) const
{
	// (Claude di Simo) altezza e colori dal numero Seed: chi ospita e chi e' entrato vedono la stessa persona
	C.Scale = 0.86f + 0.2f * (C.Seed / 255.f);
	C.Cloth = ClothOf(C.Side, C.Style) * (0.6f + 0.65f * (((C.Seed * 37u) & 255u) / 255.f));
	C.bDirty = true;
}

void AEyeCitizens::Populate(AEyeVoxelWorld& W, const AEyeSurvivor& Me, float Dt)
{
	// (Claude di Simo) IN RETE chi ospita popola la citta' attorno a ogni giocatore che sta nel suo mondo caricato
	struct FWho { FVector Pos = FVector::ZeroVector; int32 Zone = -1, City = -1, Side = -1, Want = 0, N = 0, Pid = -1; bool bHigh = false, bBattle = false; };
	TArray<FWho> Who;
	TArray<AEyeSurvivor*> All;
	if (EyeNet::IsNet(this)) { EyeNet::Survivors(this, All); }
	All.Remove(const_cast<AEyeSurvivor*>(&Me));
	All.Insert(const_cast<AEyeSurvivor*>(&Me), 0);   // io per primo
	for (const AEyeSurvivor* S : All)
	{
		if (!S || (S != &Me && (S->IsDead() || !W.IsShownAt(S->GetActorLocation())))) { continue; }
		FWho X;
		X.Pos = S->GetActorLocation();
		X.Pid = S == &Me ? -1 : (S->GetPlayerState() ? S->GetPlayerState()->GetPlayerId() : -2);
		const FVector2D V(X.Pos.X / VoxelSize, X.Pos.Y / VoxelSize);
		for (int32 i = 0; i < Zones.Num(); ++i)
		{
			if (FVector2D::Distance(Zones[i].Center, V) < FMath::Sqrt(Zones[i].R2) + 120.0) { X.Zone = i; break; }
		}
		FHere& H = Heres.FindOrAdd(X.Pid);
		if (H.Zone != X.Zone) { H.T = 0.f; H.Zone = X.Zone; }
		H.T += Dt;
		if (S == &Me) { HereZone = X.Zone; HereT = H.T; }
		X.City = X.Zone >= 0 ? Zones[X.Zone].City : -1;
		X.bHigh = X.Zone >= 0 && X.Pos.Z > Zones[X.Zone].Ground * VoxelSize + 15000.f;
		X.bBattle = X.City >= 0 && InBattle(X.City);
		X.Side = X.City >= 0 ? EyeConquest::CityGovernor(this, X.City) : -1;
		if (X.City >= 0 && !X.bHigh) { X.Want = X.bBattle ? 10 : (Zones[X.Zone].bCapital ? 100 : (X.Side == EyeConquest::Neutral ? 35 : 75)); }
		Who.Add(X);
	}
	if (Who.Num() > 1) { for (FWho& X : Who) { X.Want = X.Want * 2 / 3; } }   // in due: c'e' posto per tutti
	for (FCit& C : People)
	{
		if (!C.bUsed) { continue; }
		int32 Bi = 0;
		float D = FLT_MAX;
		for (int32 k = 0; k < Who.Num(); ++k) { const float Dk = FVector::Dist2D(C.Pos, Who[k].Pos); if (Dk < D) { D = Dk; Bi = k; } }
		FWho& X = Who[Bi];
		if (!C.bAlive)
		{
			if (C.Dead > BodyTime || D > 20000.f) { C.bUsed = false; }
			continue;
		}
		if (D > 17500.f || X.City < 0 || X.bHigh || !W.IsShownAt(C.Pos)) { C.bUsed = false; continue; }
		// la battaglia, o la citta' ha cambiato padrone: via, al riparo
		if (C.Task != ETask::Flee && (X.bBattle || (X.Side >= 0 && C.Side != X.Side)))
		{
			C.Task = ETask::Flee;
			C.Wait = FMath::FRandRange(4.f, 14.f);
			C.Away = (C.Pos - X.Pos).GetSafeNormal2D();
		}
		++X.N;
	}
	for (FWho& X : Who)
	{
		FHere& H = Heres.FindOrAdd(X.Pid);
		H.Spawn -= Dt;
		if (X.Want <= X.N || H.Spawn > 0.f) { continue; }
		const bool bFirst = H.T < 4.f;   // appena arrivato: la citta' e' gia' piena; dopo, la gente arriva da lontano
		H.Spawn = bFirst ? 0.f : 0.12f;
		const FZone& Z = Zones[X.Zone];
		const FVector MyPos = X.Pos;
		for (int32 Try = 0; Try < (bFirst ? 14 : 5) && X.N < X.Want; ++Try)
		{
			FCit* Free = People.FindByPredicate([](const FCit& C) { return !C.bUsed; });
			if (!Free) { return; }
			FCit C;
			C.Axis = FMath::RandBool() ? 0 : 1;
			C.Dir = FMath::RandBool() ? 1 : -1;
			static const float Lanes[] = { 1.5f, 12.5f, 15.f };
			C.Lane = Lanes[FMath::RandRange(0, 2)];
			const float Ang = FMath::FRandRange(0.f, 2.f * PI), Dist = FMath::FRandRange(bFirst ? 900.f : 11500.f, 15500.f);
			FVector P = MyPos + FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * Dist;
			double& Cross = C.Axis == 0 ? P.Y : P.X;
			const double CC = C.Axis == 0 ? Z.Center.Y : Z.Center.X;
			Cross = (CC + FMath::RoundToDouble((Cross / VoxelSize - CC - C.Lane) / FGenerator::LotPitch) * FGenerator::LotPitch + C.Lane) * VoxelSize;
			P.Z = Z.Ground * VoxelSize;
			if (FVector2D::DistSquared(FVector2D(P.X, P.Y) / VoxelSize, Z.Center) > Z.R2 * 0.9 || FVector::Dist2D(P, MyPos) < (bFirst ? 700.f : 9000.f) || !W.IsShownAt(P)) { continue; }
			P.Z = W.GroundNear(P, 60.f);
			if (FMath::Abs(P.Z - Z.Ground * VoxelSize) > 120.f || W.IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 60.f)))) { continue; }
			C.bUsed = C.bAlive = true;
			C.Pos = P;
			C.GroundZ = P.Z;
			C.Side = (int8)FMath::Clamp(X.Side, 0, 3);
			C.Style = (uint8)FMath::RandRange(0, 3);
			C.Seed = (uint8)FMath::RandRange(0, 255);
			Dress(C);
			C.Zone = (int16)X.Zone;
			C.MaxSpeed = FMath::FRandRange(115.f, 190.f);
			C.Anim = FMath::FRandRange(0.f, 6.f);
			NextCorner(C, Z);
			C.Yaw = (C.Goal - C.Pos).Rotation().Yaw;
			if (FMath::FRand() < 0.18f) { C.Task = ETask::Idle; C.Wait = FMath::FRandRange(4.f, 15.f); }
			*Free = C;
			++X.N;
		}
	}
}

bool AEyeCitizens::WorkSpot(const AEyeVoxelWorld& W, const FSite& S, FVector& Out) const
{
	const int32 Zi = Zones.IndexOfByPredicate([&S](const FZone& Z) { return Z.City == S.City; });
	if (Zi < 0) { return false; }
	const float G = Zones[Zi].Ground * VoxelSize;
	TArray<FIntVector> Keys;
	for (const TPair<FIntVector, uint8>& C : S.Cells) { Keys.Add(C.Key); if (Keys.Num() >= 400) { break; } }
	for (const FIntVector& C : S.Rubble) { Keys.Add(C); if (Keys.Num() >= 500) { break; } }
	for (int32 k = 0; k < 14 && Keys.Num(); ++k)
	{
		FVector P = AEyeVoxelWorld::VoxelCenter(Keys[FMath::RandRange(0, Keys.Num() - 1)]);
		const float A = FMath::FRandRange(0.f, 2.f * PI);
		P += FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(180.f, 700.f);
		P.Z = G;
		if (!W.IsShownAt(P)) { continue; }
		P.Z = W.GroundNear(P, 160.f);
		if (FMath::Abs(P.Z - G) > 330.f || S.Cells.Contains(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 25.f)))) { continue; }
		if (W.IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 75.f))) || W.IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 150.f)))) { continue; }
		Out = P;
		return true;
	}
	return false;
}

void AEyeCitizens::AssignBuilders(AEyeVoxelWorld& W, const AEyeSurvivor& Me)
{
	const FVector MyPos = Me.GetActorLocation();
	const double Now = GetWorld()->GetTimeSeconds();
	TArray<TPair<double, FIntPoint>> Near;
	int32 Blocks = 0;
	for (const TPair<FIntPoint, FSite>& S : Sites)
	{
		if (!IsReady(S.Value)) { continue; }
		const double D = FVector2D::Distance(FVector2D((S.Key.X + 0.5) * ChunkSize * VoxelSize, (S.Key.Y + 0.5) * ChunkSize * VoxelSize), FVector2D(MyPos));
		if (D > 16000.0) { continue; }
		Near.Add(TPair<double, FIntPoint>(D, S.Key));
		Blocks += S.Value.Cells.Num();
	}
	Near.Sort([](const TPair<double, FIntPoint>& A, const TPair<double, FIntPoint>& B) { return A.Key < B.Key; });
	const int32 MaxSites = FMath::Min(Near.Num(), 4);
	const int32 PerSite = MaxSites > 0 ? FMath::Clamp(24 / MaxSites, 6, 10) : 0;
	TMap<FIntPoint, int32> Count;
	for (FCit& C : People)
	{
		if (!C.bUsed || !C.bAlive || C.Task != ETask::Build) { continue; }
		const FSite* S = Sites.Find(C.Site);
		if (!S || !IsReady(*S)) { C.Task = ETask::Idle; C.Wait = FMath::FRandRange(1.f, 4.f); continue; }
		++Count.FindOrAdd(C.Site);
		// ogni tanto si sposta lungo il cantiere; chi non arriva (un muro in mezzo) cambia posto
		FVector At;
		if (((C.bArrived && FMath::FRand() < 0.12f) || C.Stuck > 6.f) && WorkSpot(W, *S, At)) { C.Goal = At; C.bArrived = false; C.Stuck = 0.f; }
	}
	if (Blocks > 60 && Now - LastMsg > 150.0)
	{
		LastMsg = Now;
		if (AEyeSurvivor* P = EyeNet::LocalSurvivor(this)) { P->ShowMessage(TEXT("GLI ABITANTI RIPARANO LA CITTA'"), 4.f, true); }
	}
	for (int32 k = 0; k < MaxSites; ++k)
	{
		const FSite& S = Sites[Near[k].Value];
		for (int32 n = Count.FindRef(Near[k].Value); n < PerSite; ++n)
		{
			FVector At;
			if (!WorkSpot(W, S, At)) { break; }
			FCit* Best = nullptr;
			float BestD = 9000.f;
			for (FCit& C : People)
			{
				if (!C.bUsed || !C.bAlive || (C.Task != ETask::Walk && C.Task != ETask::Idle)) { continue; }
				const float D = FVector::Dist2D(C.Pos, At);
				if (D < BestD) { BestD = D; Best = &C; }
			}
			if (!Best) { break; }
			Best->Task = ETask::Build;
			Best->Site = Near[k].Value;
			Best->Goal = At;
			Best->bArrived = false;
			Best->Stuck = 0.f;
		}
	}
}

void AEyeCitizens::Move(AEyeVoxelWorld& W, FCit& C, float Dt)
{
	if (!C.bAlive)
	{
		C.Dead += Dt;
		EyeImpact::Fly(this, C.Pos, C.Fly, Dt);
		if (C.Fly.Hit) { EyeImpact::Smoulder(this, C.Fly.Hit, C.Pos + FVector(0, 0, 45.f), C.Dead, Dt); }
		return;
	}
	const int32 Zi = Zones.IsValidIndex(C.Zone) ? C.Zone : HereZone;   // (Claude di Simo) la sua citta'
	float Want = 0.f;
	switch (C.Task)
	{
	case ETask::Idle:
		C.Wait -= Dt;
		if (C.Wait <= 0.f)
		{
			C.Task = ETask::Walk;
			if (Zi >= 0) { NextCorner(C, Zones[Zi]); }
		}
		break;
	case ETask::Walk:
		Want = C.MaxSpeed;
		if (Zi >= 0 && FVector::Dist2D(C.Pos, C.Goal) < 70.f)
		{
			if (FMath::FRand() < 0.4f) { C.Axis = 1 - C.Axis; C.Dir = FMath::RandBool() ? 1 : -1; }
			if (FMath::FRand() < 0.08f) { C.Task = ETask::Idle; C.Wait = FMath::FRandRange(3.f, 12.f); }
			NextCorner(C, Zones[Zi]);
		}
		break;
	case ETask::Flee:
		Want = 430.f;
		C.Wait -= Dt;
		if (C.Wait <= 0.f) { C.bUsed = false; return; }   // al riparo, dentro una porta
		C.Goal = C.Pos + C.Away * 1000.f;
		break;
	case ETask::Build:
		if (!C.bArrived)
		{
			Want = 300.f;
			C.Stuck += Dt * 0.5f;
			if (FVector::Dist2D(C.Pos, C.Goal) < 80.f) { C.bArrived = true; C.Stuck = 0.f; }
		}
		else if (const FSite* S = Sites.Find(C.Site); S && S->Cells.Num())
		{
			// la faccia verso il cantiere, il martello che va
			const FIntVector V = S->Order.Num() ? S->Order.Last() : S->Cells.CreateConstIterator().Key();
			const FVector To = AEyeVoxelWorld::VoxelCenter(V) - C.Pos;
			if (To.SizeSquared2D() > 400.f) { C.Yaw = FMath::FixedTurn(C.Yaw, To.Rotation().Yaw, 220.f * Dt); }
		}
		C.Tool += Dt * 7.f;
		break;
	}
	C.Speed = FMath::FInterpTo(C.Speed, Want, Dt, 6.f);
	if (C.Speed > 5.f)
	{
		FVector D = (C.Goal - C.Pos).GetSafeNormal2D();
		auto Blocked = [&W, &C](const FVector& Dir)
		{
			const FVector P = C.Pos + Dir * 70.f;
			return W.IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 80.f))) || W.IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0, 0, 140.f)));
		};
		if (Blocked(D))
		{
			bool bFree = false;
			for (const float A : { 50.f, -50.f, 95.f, -95.f })
			{
				const FVector T = D.RotateAngleAxis(A, FVector::UpVector);
				if (!Blocked(T)) { D = T; bFree = true; break; }
			}
			C.Stuck += Dt;
			if (C.Task == ETask::Flee)
			{
				C.Away = D;
				if (!bFree) { C.Wait = FMath::Min(C.Wait, 0.4f); }
			}
			else if (C.Task == ETask::Walk && Zi >= 0 && (!bFree || C.Stuck > 3.f))
			{
				C.Dir = -C.Dir;
				C.Stuck = 0.f;
				NextCorner(C, Zones[Zi]);
			}
			if (!bFree) { D = FVector::ZeroVector; }
		}
		C.Pos += D * C.Speed * Dt;
		if (!D.IsNearlyZero()) { C.Yaw = FMath::FixedTurn(C.Yaw, D.Rotation().Yaw, 300.f * Dt); }
		C.Anim += C.Speed * Dt * 2.f * PI / (EyeBody::Cycle(C.Speed) * FMath::Max(C.Scale, 0.4f));
	}
	C.GroundT -= Dt;
	if (C.GroundT <= 0.f) { C.GroundT = 0.15f; C.GroundZ = W.GroundNear(C.Pos, 70.f); }
	C.Pos.Z = FMath::FInterpTo(C.Pos.Z, C.GroundZ, Dt, 10.f);
}

void AEyeCitizens::ThrowBlocks(const AEyeSurvivor& Me)
{
	// i blocchi appena rimessi volano dalle mani degli operai al loro posto
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	for (const TPair<FIntVector, uint8>& F : Fixed)
	{
		const FVector To = AEyeVoxelWorld::VoxelCenter(F.Key);
		if (!FX || FVector::DistSquared(To, Me.GetActorLocation()) > FMath::Square(12000.f)) { continue; }
		const FCit* From = nullptr;
		float BestD = 2200.f;
		for (const FCit& C : People)
		{
			if (!C.bUsed || !C.bAlive || C.Task != ETask::Build || !C.bArrived) { continue; }
			const float D = FVector::Dist2D(C.Pos, To) + FMath::FRandRange(0.f, 500.f);
			if (D < BestD) { BestD = D; From = &C; }
		}
		if (From && FMath::FRand() < 0.5f)
		{
			FEyeParticle P;
			P.Pos = From->Pos + FVector(0, 0, 130.f);
			P.Life = 0.4f;
			P.Vel = (To - P.Pos) / P.Life;
			P.Gravity = 0.f;
			P.Size = FVector(30.f);
			P.Color = Block(F.Value).Color;
			P.Spin = FMath::VRand() * 8.f;
			FX->Spawn(P, false);
		}
		if (FMath::FRand() < 0.06f) { FX->Smoke(To, 1, 45.f, FLinearColor(0.32f, 0.29f, 0.25f), 1.2f, 30.f); }
		if (Sfx && FMath::FRand() < 0.04f) { Sfx->Play(FMath::RandBool() ? FName("impact_stone") : FName("impact_metal"), To, 0.5f, FMath::FRandRange(0.9f, 1.3f), 4000.f); }
	}
	Fixed.Reset();
}

void AEyeCitizens::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!W || !L) { return; }
	InitMeshes();
	// (Claude di Simo) -EyeCitizenDuoTest (su tutti e due): ognuno scrive ogni 3 s le persone che vede; chi e' entrato a 40 s
	// colpisce la persona piu' vicina: da tutti e due deve risultare a terra
	static const bool bCitDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeCitizenDuoTest"));
	if (bCitDuo)
	{
		static double NextLog = 0.0; static bool bShot = false;
		const double Tn = GetWorld()->GetTimeSeconds();
		if (Tn > 30.0 && Tn > NextLog)
		{
			NextLog = Tn + 3.0;
			FString Lq; int32 Shown = 0;
			for (int32 i = 0; i < People.Num() && Shown < 4; ++i) { if (People[i].bUsed) { Lq += FString::Printf(TEXT(" [%d viva%d seme%d %s]"), i, People[i].bAlive ? 1 : 0, People[i].Seed, *People[i].Pos.ToCompactString()); ++Shown; } }
			int32 Used = 0; for (const FCit& Cq : People) { Used += Cq.bUsed ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeCitizenDuo t=%.0f %s: persone %d (vive %d), copia di chi ospita %d:%s"), Tn, EyeNet::IsClient(this) ? TEXT("OSPITE") : TEXT("HOST"), Used, NumAlive(), bCovered ? 1 : 0, *Lq);
		}
		// e il primo ferito che si vede va in foto, da tutti e due: Abitante_OSPITE e Abitante_HOST
		static double SnapAt = 0.0;
		if (AEyeSurvivor* Mw = EyeNet::LocalSurvivor(this); Mw && SnapAt >= 0.0)
		{
			for (const FCit& Cw : People)
			{
				if (!Cw.bUsed || Cw.Wounds.Num() == 0) { continue; }
				if (SnapAt == 0.0)
				{
					SnapAt = Tn + 4.0;
					UE_LOG(LogTemp, Display, TEXT("EyeCitizenDuo %s: un ferito con %d buchi"), EyeNet::IsClient(this) ? TEXT("OSPITE") : TEXT("HOST"), Cw.Wounds.Num());
				}
				Mw->Teleport(Cw.Pos + FVector(170.f, EyeNet::IsClient(this) ? 90.f : -90.f, 20.f));
				const FRotator Vw = (Cw.Pos + FVector(0, 0, Cw.bAlive ? 100.f : 20.f) - Mw->GetEye()).Rotation();
				Mw->SetView(Vw.Yaw, Vw.Pitch);
				if (Tn > SnapAt) { SnapAt = -1.0; FScreenshotRequest::RequestScreenshot(EyeNet::IsClient(this) ? TEXT("Abitante_OSPITE") : TEXT("Abitante_HOST"), false, false); }
				break;
			}
		}
		if (EyeNet::IsClient(this) && bCovered && !bShot && Tn > 40.0)
		{
			const AEyeSurvivor* Mq = EyeNet::LocalSurvivor(this);
			int32 Bi = -1; float Bd = 1e9f;
			for (int32 i = 0; i < People.Num(); ++i) { if (People[i].bUsed && People[i].bAlive && Mq) { const float Dq = FVector::Dist(People[i].Pos, Mq->GetActorLocation()); if (Dq < Bd) { Bd = Dq; Bi = i; } } }
			if (Bi >= 0) { bShot = true; UE_LOG(LogTemp, Display, TEXT("EyeCitizenDuo: colpisco la persona %d a %.0f m"), Bi, Bd / 100.f); Hit(FirstId + Bi, People[Bi].Pos + FVector(12.f, 0, 112.f), false); }
		}
	}
	if (Zones.Num() == 0)
	{
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			const FCity& C = L->Cities[c].City;
			FZone Z;
			Z.Center = FVector2D(C.Center.X, C.Center.Y);
			Z.R2 = FMath::Square((double)C.Radius + 20.0);
			Z.Ground = C.Ground;
			Z.City = c;
			Z.bCapital = C.Capital < 3;
			Zones.Add(Z);
		}
	}
	if (!EyeNet::IsClient(this)) { Repair(*W, Dt); }
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me) { return; }
	// l'origine delle istanze segue chi gioca (i numeri restano piccoli)
	const FVector At = Me->GetActorLocation();
	if (FVector::Dist2D(GetActorLocation(), At) > 100000.f)
	{
		SetActorLocation(FVector(FMath::RoundToDouble(At.X / 1000.0) * 1000.0, FMath::RoundToDouble(At.Y / 1000.0) * 1000.0, 0.0));
	}
	// (Claude di Simo) in rete, vicino a chi ospita: le persone sono le sue (arrivano col pacchetto)
	if (bCovered && EyeNet::IsClient(this) && GetWorld()->GetTimeSeconds() - LastPacket > 3.0) { bCovered = false; for (FCit& C : People) { C.bUsed = false; } }
	if (bCovered && EyeNet::IsClient(this)) { PuppetTick(Dt); ThrowBlocks(*Me); Render(); return; }
	Populate(*W, *Me, Dt);
	extern int32 GEyePose; extern FVector GEyePoseAt;   // la prova delle pose: Terra/EyePosaTest.cpp
	static const bool bPose = FParse::Param(FCommandLine::Get(), TEXT("EyePosaGente"));
	if (bPose && GEyePose >= 0)
	{
		// otto persone in fila: 0-5 i sei gesti, 6 il curvo, 7 l'operaio
		static const uint8 Seeds[8] = { 12, 13, 2, 3, 4, 5, 7, 11 };
		while (People.Num() < 8) { People.AddDefaulted(); }
		for (int32 i = 0; i < People.Num(); ++i)
		{
			FCit& C = People[i];
			if (i >= 8) { C.bUsed = false; continue; }
			const bool bNew = !C.bUsed || C.Seed != Seeds[i];
			C.bUsed = C.bAlive = true; C.Lost = 0; C.Seed = Seeds[i]; C.Side = i % 3 == 1 ? 0 : 3; C.Style = i & 3; C.Scale = 1.f;
			C.Pos = GEyePoseAt + FVector((i - 3.5) * 125.0, 0.0, 0.0); C.Pos.Z = W->GroundNear(C.Pos + FVector(0, 0, 50.f), 200.f);
			C.Yaw = GEyePose == 0 || GEyePose == 3 ? -70.f : 0.f;
			C.Task = i == 7 ? ETask::Build : (GEyePose == 2 ? ETask::Flee : (GEyePose == 1 || GEyePose == 7 ? ETask::Walk : ETask::Idle));
			C.bArrived = i == 7; C.Tool += i == 7 ? Dt * 7.f : 0.f;
			C.Speed = i == 7 ? 0.f : (GEyePose == 2 ? 430.f : (C.Task == ETask::Walk ? 140.f : 0.f));
			C.Anim += C.Speed * Dt * 2.f * PI / EyeBody::Cycle(C.Speed);
			C.Hello = GEyePose == 3 && i < 7 ? 1.6f : -20.f;
			if (bNew) { Dress(C); C.bDirty = true; }
		}
		Render();
		return;
	}
	AssignT -= Dt;
	if (AssignT <= 0.f) { AssignT = 1.f; AssignBuilders(*W, *Me); }
	for (FCit& C : People)
	{
		if (!C.bUsed) { continue; }
		Move(*W, C, Dt);
		// non si attraversa chi gioca: gli si gira attorno
		const FVector D = C.Pos - At;
		const float Near = D.Size2D();
		if (C.bAlive && Near < 95.f && FMath::Abs(D.Z) < 250.f) { C.Pos += (Near > 1.f ? D.GetSafeNormal2D() : FVector::ForwardVector) * FMath::Min(95.f - Near, 420.f * Dt); }
		// (Claude di Simo) qualcuno saluta chi gioca quando gli passa vicino, una volta sola
		if (C.Hello > 0.f) { C.Hello -= Dt; if (C.Hello <= 0.f) { C.Hello = -25.f; } }
		else if (C.Hello < 0.f) { C.Hello = FMath::Min(0.f, C.Hello + Dt); }
		else if (C.bAlive && Near < 700.f && Near > 200.f && (C.Task == ETask::Idle || C.Task == ETask::Walk)) { C.Hello = C.Seed % 3 == 0 ? 2.6f : -25.f; }
		// (Claude di Simo) e nessuno si ferma a chiacchierare in faccia a chi gioca: chi sta fermo a meno di due metri e mezzo se ne va
		if (C.bAlive && C.Task == ETask::Idle && Near < 250.f && FMath::Abs(D.Z) < 250.f) { C.Wait = 0.f; }
		// chi ha la strada che passa da te ti gira attorno (prima ti camminava contro e restava li', faccia a faccia)
		if (C.bAlive && C.Task != ETask::Flee && !(C.Task == ETask::Build && C.bArrived) && Near < 230.f && Near > 1.f && FMath::Abs(D.Z) < 250.f && FVector::DotProduct(C.Goal - C.Pos, D) < 0.f)
		{
			const FVector N = D.GetSafeNormal2D(), Tan = FVector::CrossProduct(FVector::UpVector, N);
			const float Side = FVector::DotProduct(C.Goal - C.Pos, Tan);
			const FVector Go = (Tan * (FMath::Abs(Side) > 20.f ? FMath::Sign(Side) : ((C.Seed & 1) ? 1.f : -1.f)) + N * 0.8f).GetSafeNormal2D();
			const FVector To = C.Pos + Go * 60.f + FVector(0, 0, 100.f);
			if (!W->IsSolid(AEyeVoxelWorld::ToVoxel(To)))
			{
				C.Pos += Go * FMath::Max(C.Speed, 90.f) * 1.5f * FMath::Min(1.f, (230.f - Near) / 90.f) * Dt;
				C.Yaw = FMath::FixedTurn(C.Yaw, Go.Rotation().Yaw, 420.f * Dt);
			}
		}
	}
	ThrowBlocks(*Me);
	Render();
	SendNet(Dt);
}

// ----------------------------------------------------------------------
// I colpi
// ----------------------------------------------------------------------
bool AEyeCitizens::RayHit(const FVector& Start, const FVector& Dir, float& Best, FVector& OutHit, int32& OutId) const
{
	bool bAny = false;
	for (int32 i = 0; i < People.Num(); ++i)
	{
		const FCit& C = People[i];
		if (!C.bUsed) { continue; }
		if (!C.bAlive)
		{
			// anche i corpi a terra si fanno a pezzi
			if (C.Dead < 0.5f) { continue; }
			const FVector Lie = C.Pos + C.FallDir * 80.f + FVector(0, 0, 16.f) - Start;
			const float L = FVector::DotProduct(Lie, Dir);
			if (L < 0.f || L > Best) { continue; }
			const FVector O = Lie - Dir * L;
			if (O.Size2D() < 75.f && FMath::Abs(O.Z) < 26.f) { Best = L; OutHit = Start + Dir * L; OutId = FirstId + i; bAny = true; }
			continue;
		}
		const FVector To = C.Pos + FVector(0, 0, 95.f * C.Scale) - Start;
		const float Along = FVector::DotProduct(To, Dir);
		if (Along < 0.f || Along > Best) { continue; }
		const FVector Off = To - Dir * Along;
		if (Off.Size2D() < 36.f && FMath::Abs(Off.Z) < 92.f)
		{
			Best = Along;
			OutHit = Start + Dir * Along;
			OutId = FirstId + i;
			bAny = true;
		}
	}
	return bAny;
}

void AEyeCitizens::Tear(int32 I, uint8 Bits, const FVector& Dir, float Force)
{
	FCit& C = People[I];
	Bits &= (uint8)~C.Lost;
	if (!Bits) { return; }
	C.Lost |= Bits;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector O = GetActorLocation();
	const int32 B = I * CubesOf;
	const FLinearColor Cloth = C.Cloth * 0.8f, Flesh(0.3f, 0.02f, 0.02f);
	auto Fly = [&](const FTransform& X, const FLinearColor& Col)
	{
		const FVector Size = X.GetScale3D() * 100.f;
		if (!FX || Size.GetMax() < 1.f) { return; }
		const FVector At = X.GetLocation() + O;
		FX->Gib(At, Dir * Force * FMath::FRandRange(0.6f, 1.2f) + FVector(0, 0, FMath::FRandRange(220.f, 520.f)) + FMath::VRand() * 180.f, Size, Col, X.GetRotation(), 30.f);
		FX->Blood(At, Dir, 5, 350.f, 0.8f);
	};
	if (Bits & PHead) { Fly(SphereXf[I], C.Side == 2 ? FLinearColor(0.16f, 0.34f, 0.12f) : FLinearColor(0.42f, 0.27f, 0.19f)); }
	if (Bits & PArmL) { Fly(CubeXf[B + 4], Cloth); }
	if (Bits & PArmR) { Fly(CubeXf[B + 5], Cloth); }
	if (Bits & PLegL) { Fly(CubeXf[B + 0], Cloth * 0.7f); }
	if (Bits & PLegR) { Fly(CubeXf[B + 1], Cloth * 0.7f); }
	if (Bits & PBody)
	{
		// il busto: si apre in pezzi
		const FVector At = CubeXf[B + 2].GetLocation() + O;
		for (int32 k = 0; k < 4; ++k) { Fly(FTransform(CubeXf[B + 2].GetRotation(), CubeXf[B + 2].GetLocation() + FMath::VRand() * 14.f, FVector(0.16f, 0.18f, 0.24f)), k % 2 ? Flesh : Cloth); }
		if (FX) { FX->Blood(At, Dir + FVector(0, 0, 0.5f), 45, 900.f, 0.9f); FX->Debris(At, Flesh, 10, Dir * 300.f, 600.f, 9.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("gib"), C.Pos, (Bits & PBody) ? 1.f : 0.6f, FMath::FRandRange(0.9f, 1.15f), 6000.f); }
	if (C.Lost == PAll)
	{
		C.bUsed = false;
		if (EyeNet::IsNet(this) && !EyeNet::IsClient(this)) { GoneOut.Add((uint8)I); GoneOut.Add((uint8)PAll); GoneOut.Add((uint8)FMath::RoundToInt(Dir.Rotation().Yaw / 360.f * 256.f)); }   // (Claude di Simo) lo vedono anche gli altri
	}
}

void AEyeCitizens::Hit(int32 Id, const FVector& Point, bool bBlast)
{
	const int32 I = Id - FirstId;
	if (!People.IsValidIndex(I) || !People[I].bUsed) { return; }
	if (bCovered && EyeNet::IsClient(this))
	{
		// (Claude di Simo) in rete questa persona e' di chi ospita: il colpo va a lui, il resto arriva col prossimo pacchetto
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(Point, (People[I].Pos - Point).GetSafeNormal2D(), 6, 300.f); }
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CitizenHit(Id, Point, bBlast, EyeImpact::Now().Hit, (uint16)FMath::Clamp(FMath::RoundToInt(EyeImpact::Now().Force * 100.f), 0, 300), EyeImpact::Now().Dir); }
		return;
	}
	FCit& C = People[I];
	const bool bWasAlive = C.bAlive;
	FVector Away = (C.Pos - Point).GetSafeNormal2D();
	const EyeImpact::FNow Blow = EyeImpact::Read(30.f, bBlast);
	if (!bBlast && !Blow.Dir.GetSafeNormal2D().IsNearlyZero()) { Away = Blow.Dir.GetSafeNormal2D(); }
	if (Away.IsNearlyZero()) { Away = FVector::ForwardVector; }
	// (Claude di Manu) il buco a cubetti dove ha preso (prima che cada)
	if (!bBlast) { Wound(C, Point, 11.f); }
	else
	{
		const FVector Sd = FVector::CrossProduct(FVector::UpVector, Away);
		for (int32 k = 0; k < 3; ++k) { Wound(C, C.Pos - Away * 12.f + Sd * FMath::FRandRange(-16.f, 16.f) + FVector(0, 0, FMath::FRandRange(50.f, 140.f)), FMath::FRandRange(10.f, 17.f)); }
	}
	EyeImpact::Throw(C.Fly, Blow, Away, C.Pos.X, bWasAlive ? 1.f : 0.6f);   // (Claude di Simo) vola via come vuole il colpo
	if (bWasAlive)
	{
		C.bAlive = false;
		C.Dead = 0.f;
		C.bDirty = true;
		C.FallDir = Away;
	}
	static const uint8 Limbs[5] = { PHead, PArmL, PArmR, PLegL, PLegR };
	if (bBlast)
	{
		// l'esplosione: da vicino in mille pezzi, da lontano un braccio o una gamba
		const float D = FVector::Dist(C.Pos + FVector(0, 0, 80.f), Point);
		uint8 Bits = PAll;
		if (D > 420.f) { Bits = 0; for (int32 k = FMath::RandRange(1, 3); k > 0; --k) { Bits |= Limbs[FMath::RandRange(0, 4)]; } }
		Tear(I, Bits, Away, 700.f);
	}
	else if (bWasAlive)
	{
		// dove prende il colpo si stacca
		const float Z = (Point.Z - C.Pos.Z) / C.Scale;
		const bool bLeft = FVector::CrossProduct(FRotator(0.f, C.Yaw, 0.f).Vector(), Point - C.Pos).Z < 0.f;
		if (Z > 142.f) { Tear(I, PHead, Away, 320.f); }
		else if (Z < 72.f) { Tear(I, bLeft ? PLegL : PLegR, Away, 260.f); }
		else if (FMath::FRand() < 0.6f) { Tear(I, bLeft ? PArmL : PArmR, Away, 300.f); }
	}
	else
	{
		// un corpo a terra: un pezzo a colpo, il busto per ultimo
		uint8 Bit = PBody;
		const int32 From = FMath::RandRange(0, 4);
		for (int32 k = 0; k < 5; ++k) { if (!(C.Lost & Limbs[(From + k) % 5])) { Bit = Limbs[(From + k) % 5]; break; } }
		Tear(I, Bit, Away, 260.f);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(bBlast ? C.Pos + FVector(0, 0, 90.f) : Point, Away, 10, 350.f); }
	if (!bWasAlive) { return; }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("civil_scream"), C.Pos, 0.7f, FMath::FRandRange(0.9f, 1.2f), 4000.f); }
	for (FCit& O : People)
	{
		if (!O.bUsed || !O.bAlive || O.Task == ETask::Flee || FVector::DistSquared2D(O.Pos, Point) > FMath::Square(3500.f)) { continue; }
		O.Task = ETask::Flee;
		O.Wait = FMath::FRandRange(6.f, 14.f);
		O.Away = (O.Pos - Point).GetSafeNormal2D();
	}
}

int32 AEyeCitizens::RunOver(const FTransform& Vehicle, float HalfLen, float HalfWid, const FVector& Dir)
{
	int32 N = 0;
	const FVector Ctr = Vehicle.GetLocation();
	for (int32 i = 0; i < People.Num(); ++i)
	{
		const FCit& C = People[i];
		if (!C.bUsed || !C.bAlive || FVector::DistSquared2D(C.Pos, Ctr) > FMath::Square(HalfLen + HalfWid + 300.f)) { continue; }
		const FVector L = Vehicle.InverseTransformPosition(C.Pos);
		if (FMath::Abs(L.X) < HalfLen + 40.f && FMath::Abs(L.Y) < HalfWid + 30.f && L.Z > -120.f && L.Z < 220.f)
		{
			// il colpo arriva dal muso, all'altezza delle gambe: cade all'indietro e perde qualche pezzo
			Hit(FirstId + i, C.Pos + FVector(0, 0, 60.f) - Dir * 60.f, false);
			++N;
		}
	}
	return N;
}

void AEyeCitizens::Blast(const FVector& Center, float Radius)
{
	if (bCovered && EyeNet::IsClient(this))
	{
		// (Claude di Simo) le esplosioni di chi e' entrato le fa anche chi ospita (quelle arrivate da lui le ha gia' fatte)
		if (!EyeNet::IsApplying()) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CitizenBlast(Center, Radius); } }
		return;
	}
	for (int32 i = 0; i < People.Num(); ++i)
	{
		FCit& C = People[i];
		if (!C.bUsed) { continue; }
		const float D = FVector::Dist(C.Pos + FVector(0, 0, 80.f), Center);
		if (D < Radius * 1.3f) { Hit(FirstId + i, Center, true); }
		else if (C.bAlive && D < 6000.f && C.Task != ETask::Flee)
		{
			C.Task = ETask::Flee;
			C.Wait = FMath::FRandRange(6.f, 14.f);
			C.Away = (C.Pos - Center).GetSafeNormal2D();
		}
	}
}

int32 AEyeCitizens::NumAlive() const
{
	int32 N = 0;
	for (const FCit& C : People) { N += C.bUsed && C.bAlive ? 1 : 0; }
	return N;
}

int32 AEyeCitizens::NumBuilders() const
{
	int32 N = 0;
	for (const FCit& C : People) { N += C.bUsed && C.bAlive && C.Task == ETask::Build ? 1 : 0; }
	return N;
}

int32 AEyeCitizens::NumBroken() const
{
	int32 N = 0;
	for (const TPair<FIntPoint, FSite>& S : Sites) { N += S.Value.Cells.Num() + S.Value.Rubble.Num(); }
	return N;
}

bool AEyeCitizens::Nearest(const FVector& P, FVector& Out) const
{
	double Best = 1e30;
	for (const FCit& C : People)
	{
		const double D = FVector::DistSquared(C.Pos, P);
		if (C.bUsed && C.bAlive && D < Best) { Best = D; Out = C.Pos; }
	}
	return Best < 1e30;
}

// ----------------------------------------------------------------------
// Il disegno
// ----------------------------------------------------------------------
void AEyeCitizens::Paint(int32 I)
{
	FCit& C = People[I];
	C.bDirty = false;
	C.Painted = C.Task;
	const float K = C.bAlive ? 1.f : 0.45f;
	auto Set = [](UEyeHordeISM* M, int32 Idx, const FLinearColor& Col, float Em)
	{
		const float D[4] = { Col.R, Col.G, Col.B, Em };
		M->SetCustomData(Idx, MakeArrayView(D, 4), false);
	};
	static const FLinearColor Skins[4] = { FLinearColor(0.5f, 0.33f, 0.23f), FLinearColor(0.62f, 0.45f, 0.34f), FLinearColor(0.2f, 0.12f, 0.08f), FLinearColor(0.36f, 0.22f, 0.14f) };
	const FLinearColor Skin = (C.Side == 2 ? FLinearColor(0.16f, 0.34f, 0.12f) : Skins[(C.Style + I) & 3]) * K;
	const FLinearColor Acc = AccentOf(C.Side) * K, Cl = C.Cloth * K;
	const bool bBuild = C.Task == ETask::Build;
	const int32 B = I * CubesOf;
	Set(Cubes, B + 0, Cl * 0.6f, 0.f);
	Set(Cubes, B + 1, Cl * 0.6f, 0.f);
	Set(Cubes, B + 2, Cl, 0.f);
	Set(Cubes, B + 3, (C.Style == 0 || C.Side == 1) ? Cl : Cl * 0.75f, 0.f);                              // la veste
	Set(Cubes, B + 4, Cl * 0.9f, 0.f);
	Set(Cubes, B + 5, Cl * 0.9f, 0.f);
	Set(Cubes, B + 6, bBuild ? FLinearColor(0.35f, 0.33f, 0.3f) * K : Acc, 0.f);                          // martello / sciarpa
	Set(Cubes, B + 7, (bBuild ? FLinearColor(0.16f, 0.1f, 0.05f) : FLinearColor(0.2f, 0.13f, 0.08f)) * K, 0.f);   // manico / borsa
	Set(Cubes, B + 8, C.Side == 0 ? Cl * 0.8f : Acc, 0.f);                                                // cappuccio, cintura
	Set(Spheres, I, Skin, 0.f);
	Set(Cyls, I * CylsOf, bBuild ? FLinearColor(0.95f, 0.6f, 0.05f) * K : Acc, 0.f);                      // casco da cantiere / aureola
	Set(Cyls, I * CylsOf + 1, Skin * 0.6f, 0.f);
	Set(Glows, I, C.bAlive ? AccentOf(C.Side) : FLinearColor::Black, C.bAlive ? 3.f : 0.f);
}

FTransform AEyeCitizens::RootOf(const FCit& C) const
{
	const FVector O = GetActorLocation();
	FVector Feet = C.Pos - O;
	FQuat Q = FRotator(0.f, C.Yaw, 0.f).Quaternion();
	if (!C.bAlive)
	{
		const FVector Axis = FVector::CrossProduct(FVector::UpVector, C.FallDir).GetSafeNormal();
		Q = FQuat(Axis, FMath::Min(C.Dead / 0.45f, 1.f) * HALF_PI) * Q;
		Feet.Z += 10.f - FMath::Max(0.f, C.Dead - BodyTime + 4.f) * 20.f;
		if (FMath::Abs(C.Fly.Turn) > 0.5f)
		{
			const FVector Mid = Feet + Q.RotateVector(FVector(0, 0, 85.f * C.Scale));
			Q = EyeImpact::Tumble(C.Fly, C.FallDir) * Q;
			Feet = Mid - Q.RotateVector(FVector(0, 0, 85.f * C.Scale));
		}
	}
	return FTransform(Q, Feet, FVector(C.Scale * (C.bAlive || !C.Fly.Hit ? 1.f : EyeImpact::Left(C.Fly.Hit, C.Dead))));
}

void AEyeCitizens::Wound(FCit& C, const FVector& World, float Radius)
{
	const FVector L = RootOf(C).InverseTransformPosition(World - GetActorLocation());
	const FVector3f P(FMath::Clamp((float)L.X, -40.f, 40.f), FMath::Clamp((float)L.Y, -45.f, 45.f), FMath::Clamp((float)L.Z, 8.f, 190.f));
	const float R = C.Side == 1 ? Radius * 1.5f : Radius;
	for (FEyeWound& W : C.Wounds) { if (FVector3f::Dist(W.P, P) < W.R) { W.R = FMath::Min(FMath::Pow(FMath::Cube(W.R) + FMath::Cube(R), 1.f / 3.f), 22.f); C.WoundSend = 3; return; } }
	if (C.Wounds.Num() >= 5) { return; }
	FEyeWound& W = C.Wounds.AddDefaulted_GetRef();
	W.P = P; W.R = R;
	C.WoundSend = 3;
}

void AEyeCitizens::Render()
{
	const FVector O = GetActorLocation();
	FBox Box(ForceInit);
	const bool bBodies = Bodies && Bodies->Ready();
	if (bBodies)
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		Bodies->Begin((PC && PC->PlayerCameraManager) ? PC->PlayerCameraManager->GetCameraLocation() : O);
	}
	for (int32 i = 0; i < People.Num(); ++i)
	{
		FCit& C = People[i];
		const int32 B = i * CubesOf, Y = i * CylsOf;
		if (!C.bUsed)
		{
			for (int32 k = 0; k < CubesOf; ++k) { CubeXf[B + k] = Gone; }
			SphereXf[i] = GlowXf[i] = CylXf[Y] = CylXf[Y + 1] = Gone;
			continue;
		}
		if (C.bDirty || C.Painted != C.Task) { Paint(i); }
		{
			// i gesti entrano ed escono piano (Claude di Simo)
			const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
			C.Act = EyeMotion::Follow(C.Act, C.bAlive && C.Task == ETask::Idle && C.Speed < 25.f ? 1.f : 0.f, 4.f, Dt);
			C.Run = EyeMotion::Follow(C.Run, C.bAlive && C.Task == ETask::Flee ? 1.f : 0.f, 6.f, Dt);
		}
		Box += C.Pos - O;
		const FTransform Root = RootOf(C);
		const bool bTool = C.Task == ETask::Build && C.bAlive, bWork = bTool && C.bArrived, bFlee = C.Task == ETask::Flee && C.bAlive;
		const float Walk = C.bAlive ? FMath::Cos(C.Anim) * FMath::Clamp(C.Speed / 140.f, 0.f, 1.3f) : 0.f;
		CubeXf[B + 0] = Bit(Root, FVector(Walk * 16.f, -9.f, 42.f), FVector(13, 13, 84), FRotator(Walk * 28.f, 0, 0));
		CubeXf[B + 1] = Bit(Root, FVector(-Walk * 16.f, 9.f, 42.f), FVector(13, 13, 84), FRotator(-Walk * 28.f, 0, 0));
		const float Lean = bFlee ? -14.f : (bWork ? -16.f + FMath::Sin(C.Tool) * 5.f : 0.f);
		const FTransform T = FTransform(FRotator(Lean, 0.f, 0.f).Quaternion(), FVector(0.f, 0.f, 84.f + FMath::Abs(Walk) * 3.f)) * Root;
		CubeXf[B + 2] = Bit(T, FVector(0, 0, 29), FVector(22, 36, 56));
		// la veste lunga (Fedeli, e chi porta la tunica); gli altri una giacca corta
		CubeXf[B + 3] = (C.Side == 1 || C.Style == 0) ? Bit(T, FVector(0, 0, -22), FVector(27, 39, 60)) : Bit(T, FVector(0, 0, 2), FVector(25, 39, 20));
		const float ArmL = bFlee ? 165.f : (bWork ? 40.f : -Walk * 30.f), ArmR = bFlee ? 150.f : (bWork ? 75.f + FMath::Sin(C.Tool) * 45.f : Walk * 30.f);
		if (bBodies)
		{
			for (int32 k = 0; k < CubesOf; ++k) { CubeXf[B + k] = Gone; }
			SphereXf[i] = GlowXf[i] = CylXf[Y] = CylXf[Y + 1] = Gone;
			Bodies->BeginBody(&C.Wounds, Root);
			BodyCit(i, C, Root, Walk, ArmL, ArmR, -Lean, bTool);
			Bodies->EndBody();
			continue;
		}
		auto Arm = [&T](float Side, float Deg)
		{
			const float R = FMath::DegreesToRadians(Deg);
			return Bit(T, FVector(FMath::Sin(R) * 24.f, Side, 52.f - FMath::Cos(R) * 24.f), FVector(10, 10, 50), FRotator(Deg, 0, 0));
		};
		CubeXf[B + 4] = Arm(-23.f, ArmL);
		CubeXf[B + 5] = Arm(23.f, ArmR);
		if (bTool)
		{
			// il martello in mano
			const float R = FMath::DegreesToRadians(ArmR);
			const FTransform H = FTransform(FRotator(ArmR - 80.f, 0.f, 0.f).Quaternion(), FVector(FMath::Sin(R) * 48.f, 23.f, 52.f - FMath::Cos(R) * 48.f)) * T;
			CubeXf[B + 7] = Bit(H, FVector(0, 0, 16), FVector(5, 5, 44));
			CubeXf[B + 6] = Bit(H, FVector(0, 0, 38), FVector(26, 11, 11));
		}
		else
		{
			CubeXf[B + 6] = C.Style == 1 ? Bit(T, FVector(2, 0, 56), FVector(27, 30, 9)) : Gone;      // la sciarpa
			CubeXf[B + 7] = C.Style == 2 ? Bit(T, FVector(-4, 27, 4), FVector(26, 10, 24)) : (C.Style == 3 ? Bit(T, FVector(-18, 0, 32), FVector(14, 28, 34)) : Gone);   // borsa, zaino
		}
		const float LookAround = (C.Task == ETask::Idle && C.bAlive) ? FMath::Sin(C.Wait * 1.3f + i) * 35.f : 0.f;
		const FTransform Head = FTransform(FRotator(bFlee ? 10.f : 0.f, LookAround, 0.f).Quaternion(), FVector(0.f, 0.f, 72.f)) * T;
		SphereXf[i] = C.Side == 2 ? Bit(Head, FVector(6, 0, 0), FVector(32, 22, 23)) : Bit(Head, FVector::ZeroVector, FVector(23, 21, 25));
		// Seguaci: il cappuccio e l'occhio sul petto; Fedeli: l'aureola; Fnord: le antenne; predoni: la bandana
		if (C.Side == 0) { CubeXf[B + 8] = bTool ? Gone : Bit(Head, FVector(-6, 0, 3), FVector(20, 26, 30)); }
		else if (C.Side == 3) { CubeXf[B + 8] = Bit(Head, FVector(0, 0, 8), FVector(25, 23, 6)); }
		else { CubeXf[B + 8] = Bit(T, FVector(0, 0, 4), FVector(24, 38, 7)); }
		if (bTool) { CylXf[Y] = Bit(Head, FVector(0, 0, 10), FVector(30, 30, 11)); }
		else if (C.Side == 1) { CylXf[Y] = Bit(Head, FVector(-4, 0, 22), FVector(30, 30, 2)); }
		else if (C.Side == 2) { CylXf[Y] = Bit(Head, FVector(4, -6, 18), FVector(3, 3, 24), FRotator(25, 0, -20)); }
		else { CylXf[Y] = Gone; }
		CylXf[Y + 1] = C.Side == 2 ? Bit(Head, FVector(4, 6, 18), FVector(3, 3, 24), FRotator(25, 0, 20)) : Gone;
		if (C.Side == 0) { GlowXf[i] = Bit(T, FVector(12, 0, 40), FVector(3, 9, 6)); }
		else if (C.Side == 1) { GlowXf[i] = Bit(T, FVector(12, 0, 40), FVector(3, 4, 12)); }
		else if (C.Side == 2) { GlowXf[i] = Bit(Head, FVector(18, 0, 3), FVector(5, 18, 4)); }
		else { GlowXf[i] = Gone; }
		if (C.Lost)
		{
			if (C.Lost & PHead) { SphereXf[i] = CylXf[Y] = CylXf[Y + 1] = Gone; if (C.Side != 1 && C.Side != 2) { CubeXf[B + 8] = Gone; } if (C.Side == 2) { GlowXf[i] = Gone; } }
			if (C.Lost & PArmL) { CubeXf[B + 4] = Gone; }
			if (C.Lost & PArmR) { CubeXf[B + 5] = Gone; }
			if (C.Lost & PLegL) { CubeXf[B + 0] = Gone; }
			if (C.Lost & PLegR) { CubeXf[B + 1] = Gone; }
		}
	}
	if (bBodies) { Bodies->End(); }
	// (Claude di Simo) come nella folla dei soldati: i blocchi vecchi, tutti nascosti, non si disegnano e non si mandano piu'
	if (Cubes->IsVisible() == bBodies) { for (UEyeHordeISM* M : { Cubes.Get(), Spheres.Get(), Cyls.Get(), Glows.Get() }) { M->SetVisibility(!bBodies); } }
	if (bBodies) { return; }
	if (Box.IsValid) { Box = Box.ExpandBy(400.f); }
	for (UEyeHordeISM* M : { Cubes.Get(), Spheres.Get(), Cyls.Get(), Glows.Get() }) { M->LocalBox = Box; }
	Cubes->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(CubeXf), false, false, true);
	Spheres->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(SphereXf), false, false, true);
	Cyls->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(CylXf), false, false, true);
	Glows->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(GlowXf), false, false, true);
}

// ----------------------------------------------------------------------
// (Claude di Simo) IN RETE: chi ospita manda a chi gli sta vicino le persone che vede lui
// Pacchetto: [quanti giocatori coperti][i loro PlayerId, 4 byte] [quante persone] e per ognuna 18 byte:
// indice, bit (viva, compito, fazione, stile, arrivato), pezzi persi, direzione, direzione della caduta, seme, x y z (cm);
// infine [quanti spariti] e per ognuno indice, pezzi, direzione.
// ----------------------------------------------------------------------
namespace CitNet
{
	void Put32(TArray<uint8>& D, int32 V) { D.Add((uint8)(V & 255)); D.Add((uint8)((V >> 8) & 255)); D.Add((uint8)((V >> 16) & 255)); D.Add((uint8)((V >> 24) & 255)); }
	int32 Get32(const TArray<uint8>& D, int32& At)
	{
		if (At + 4 > D.Num()) { At = D.Num(); return 0; }
		const int32 V = (int32)((uint32)D[At] | ((uint32)D[At + 1] << 8) | ((uint32)D[At + 2] << 16) | ((uint32)D[At + 3] << 24));
		At += 4;
		return V;
	}
	uint8 Ang(float Yaw) { return (uint8)(FMath::RoundToInt(FRotator::NormalizeAxis(Yaw) / 360.f * 256.f) & 255); }
	float Yaw(uint8 A) { return A * 360.f / 256.f; }
}

void AEyeCitizens::SendNet(float Dt)
{
	if (!EyeNet::IsNet(this) || EyeNet::IsClient(this)) { GoneOut.Reset(); return; }
	SendT -= Dt;
	if (SendT > 0.f) { return; }
	SendT = 0.2f;
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!NS || !W) { return; }
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	TArray<FVector> Near;
	TArray<int32> Pids;
	for (const AEyeSurvivor* S : All)
	{
		if (!S || S == Me || !S->GetPlayerState() || !W->IsShownAt(S->GetActorLocation())) { continue; }
		Pids.Add(S->GetPlayerState()->GetPlayerId());
		Near.Add(S->GetActorLocation());
	}
	TArray<uint8> D;
	D.Add((uint8)Pids.Num());
	for (const int32 P : Pids) { CitNet::Put32(D, P); }
	const int32 CountAt = D.Num();
	D.Add(0);
	int32 N = 0;
	for (int32 i = 0; i < People.Num() && i < 255 && Near.Num(); ++i)
	{
		const FCit& C = People[i];
		if (!C.bUsed) { continue; }
		bool bClose = false;
		for (const FVector& P : Near) { if (FVector::DistSquared2D(C.Pos, P) < FMath::Square(21000.f)) { bClose = true; break; } }
		if (!bClose) { continue; }
		D.Add((uint8)i);
		D.Add((uint8)((C.bAlive ? 1 : 0) | (((uint8)C.Task & 3) << 1) | ((C.Side & 3) << 3) | ((C.Style & 3) << 5) | (C.bArrived ? 128 : 0)));
		D.Add(C.Lost);
		D.Add(CitNet::Ang(C.Yaw));
		D.Add(CitNet::Ang(C.FallDir.Rotation().Yaw));
		D.Add(C.Seed);
		CitNet::Put32(D, FMath::RoundToInt(C.Pos.X));
		CitNet::Put32(D, FMath::RoundToInt(C.Pos.Y));
		CitNet::Put32(D, FMath::RoundToInt(C.Pos.Z));
		++N;
	}
	D[CountAt] = (uint8)N;
	const int32 NGone = FMath::Min(GoneOut.Num() / 3, 80);
	D.Add((uint8)NGone);
	D.Append(GoneOut.GetData(), NGone * 3);
	GoneOut.Reset();
	// (Claude di Manu) i buchi: chi, quale di quanti, dove, quanto largo
	const int32 HolesAt = D.Num();
	D.Add(0);
	for (int32 i = 0; i < People.Num() && i < 255 && Near.Num(); ++i)
	{
		FCit& C = People[i];
		if (!C.bUsed || C.Wounds.Num() == 0 || D[HolesAt] > 24 || (C.WoundSend == 0 && (++HoleTurn % 16) != 0)) { continue; }
		if (C.WoundSend > 0) { --C.WoundSend; }
		for (int32 k = 0; k < C.Wounds.Num(); ++k)
		{
			const FEyeWound& H = C.Wounds[k];
			D.Add((uint8)i); D.Add((uint8)(k | (C.Wounds.Num() << 4)));
			D.Add((uint8)(int8)FMath::RoundToInt(H.P.X)); D.Add((uint8)(int8)FMath::RoundToInt(H.P.Y)); D.Add((uint8)FMath::RoundToInt(H.P.Z)); D.Add((uint8)FMath::RoundToInt(H.R * 8.f));
			++D[HolesAt];
		}
	}
	NS->Multicast_Citizens(D);
}

void AEyeCitizens::NetPacket(const TArray<uint8>& D)
{
	if (!EyeNet::IsClient(this) || D.Num() < 2) { return; }
	InitMeshes();
	const int32 MyId = EyeNet::LocalPlayerId(this);
	int32 At = 0;
	const int32 NP = D[At++];
	bool bMine = false;
	for (int32 k = 0; k < NP; ++k) { bMine |= CitNet::Get32(D, At) == MyId; }
	if (bMine != bCovered)
	{
		// si cambia: via quelli che c'erano (i miei o quelli di chi ospita)
		bCovered = bMine;
		for (FCit& C : People) { C.bUsed = false; }
	}
	if (!bCovered || At >= D.Num()) { return; }
	const double Now = GetWorld()->GetTimeSeconds();
	const float Gap = FMath::Clamp((float)(Now - LastPacket), 0.05f, 1.f);
	LastPacket = Now;
	const int32 NC = D[At++];
	TBitArray<> Seen(false, People.Num());
	for (int32 k = 0; k < NC && At + 18 <= D.Num(); ++k)
	{
		const int32 I = D[At];
		const uint8 Fl = D[At + 1], Lost = D[At + 2], Yaw = D[At + 3], Fall = D[At + 4], Seed = D[At + 5];
		At += 6;
		FVector P;
		P.X = CitNet::Get32(D, At); P.Y = CitNet::Get32(D, At); P.Z = CitNet::Get32(D, At);
		if (!People.IsValidIndex(I)) { continue; }
		Seen[I] = true;
		FCit& C = People[I];
		const bool bAlive = (Fl & 1) != 0;
		const int8 Side = (int8)((Fl >> 3) & 3);
		const uint8 Style = (uint8)((Fl >> 5) & 3);
		if (!C.bUsed || C.Seed != Seed || C.Side != Side || C.Style != Style)
		{
			C = FCit();
			C.bUsed = true;
			C.bAlive = bAlive;
			C.Dead = bAlive ? 0.f : 1.f;   // gia' a terra
			C.Pos = C.NetPos = P;
			C.Yaw = C.NetYaw = CitNet::Yaw(Yaw);
			C.FallDir = FRotator(0.f, CitNet::Yaw(Fall), 0.f).Vector();
			C.Seed = Seed; C.Side = Side; C.Style = Style; C.Lost = Lost;
			C.Anim = I * 0.7f;
			Dress(C);
		}
		else
		{
			C.NetVel = (P - C.NetPos) / Gap;
			if (C.bAlive && C.NetVel.SizeSquared2D() > FMath::Square(900.f)) { C.NetVel = FVector::ZeroVector; C.Pos = P; }   // salto: niente scivolata
			C.NetPos = P;
			C.NetYaw = CitNet::Yaw(Yaw);
			if (C.bAlive && !bAlive)
			{
				C.bAlive = false; C.Dead = 0.f; C.bDirty = true;
				C.FallDir = FRotator(0.f, CitNet::Yaw(Fall), 0.f).Vector();
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("civil_scream"), C.Pos, 0.7f, FMath::FRandRange(0.9f, 1.2f), 4000.f); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(C.Pos + FVector(0, 0, 90.f), C.FallDir, 10, 350.f); }
			}
			if (Lost & ~C.Lost) { Tear(I, Lost, C.FallDir, 300.f); }
			if (!C.bUsed) { continue; }
		}
		const ETask Task = (ETask)((Fl >> 1) & 3);
		if (Task != C.Task) { C.Task = Task; C.bDirty = true; }
		C.bArrived = (Fl & 128) != 0;
	}
	for (int32 i = 0; i < People.Num(); ++i) { if (People[i].bUsed && !Seen[i]) { People[i].bUsed = false; } }
	// chi e' andato in mille pezzi (da chi ospita e' gia' sparito)
	if (At < D.Num())
	{
		const int32 NG = D[At++];
		for (int32 k = 0; k < NG && At + 3 <= D.Num(); ++k, At += 3)
		{
			const int32 I = D[At];
			if (People.IsValidIndex(I) && People[I].bUsed) { Tear(I, D[At + 1], FRotator(0.f, CitNet::Yaw(D[At + 2]), 0.f).Vector(), 600.f); People[I].bUsed = false; }
		}
	}
	if (At < D.Num())
	{
		const int32 NH = D[At++];
		for (int32 k = 0; k < NH && At + 6 <= D.Num(); ++k, At += 6)
		{
			const int32 I = D[At], Which = D[At + 1] & 15, Of = D[At + 1] >> 4;
			if (!People.IsValidIndex(I) || !People[I].bUsed || Which >= Of || Of > 5) { continue; }
			TArray<FEyeWound>& Ws = People[I].Wounds;
			if (Ws.Num() != Of) { Ws.SetNum(Of); }
			const FVector3f P((int8)D[At + 2], (int8)D[At + 3], D[At + 4]);
			if (Ws[Which].R <= 0.f || FVector3f::Dist(Ws[Which].P, P) > 2.f) { Ws[Which] = FEyeWound(); Ws[Which].P = P; }
			Ws[Which].R = D[At + 5] / 8.f;
		}
	}
}

void AEyeCitizens::PuppetTick(float Dt)
{
	const float Age = FMath::Clamp((float)(GetWorld()->GetTimeSeconds() - LastPacket), 0.f, 0.3f);
	for (FCit& C : People)
	{
		if (!C.bUsed) { continue; }
		if (!C.bAlive) { C.Dead += Dt; C.Pos = FMath::VInterpTo(C.Pos, C.NetPos, Dt, 6.f); continue; }
		const FVector Goal = C.NetPos + C.NetVel * Age;
		C.Pos = FMath::VInterpTo(C.Pos, Goal, Dt, 8.f);
		C.Speed = FMath::FInterpTo(C.Speed, C.NetVel.Size2D(), Dt, 6.f);
		C.Anim += C.Speed * Dt * 2.f * PI / (EyeBody::Cycle(C.Speed) * FMath::Max(C.Scale, 0.4f));
		C.Yaw = FMath::FixedTurn(C.Yaw, C.NetYaw, 400.f * Dt);
		if (C.Task == ETask::Build && C.bArrived) { C.Tool += Dt * 7.f; }
		if (C.Task == ETask::Idle) { C.Wait += Dt; }
	}
}

void AEyeNetState::Multicast_Citizens_Implementation(const TArray<uint8>& Data)
{
	if (AEyeCitizens* Cz = AEyeCitizens::Get(this, true)) { Cz->NetPacket(Data); }
}

void AEyeTerraController::Server_CitizenHit_Implementation(int32 Id, FVector_NetQuantize Point, bool bBlast, uint8 Blow, uint16 BlowForce, FVector_NetQuantizeNormal BlowDir)
{
	EyeImpact::FScope Hold(Blow, BlowForce / 100.f, BlowDir);
	if (AEyeCitizens* Cz = AEyeCitizens::Get(this)) { Cz->NetHit(Id, Point, bBlast); }
}

void AEyeTerraController::Server_CitizenBlast_Implementation(FVector_NetQuantize Center, float Radius)
{
	if (AEyeCitizens* Cz = AEyeCitizens::Get(this)) { Cz->NetBlast(Center, FMath::Min(Radius, 3000.f)); }
}

// ----------------------------------------------------------------------
// (Claude di Manu) Una persona coi corpi fatti in Blender: Seguaci in tonaca col cappuccio (gli operai in tuta rossa),
// Fedeli anelli d'occhi (piccoli i civili, medi gli operai), Fnord ragni, la gente qualunque in quattro modi (operai col gilet).
// ----------------------------------------------------------------------
namespace
{
	enum EBodyId
	{
		RC_Busto, RC_Testa, RC_Mano, RC_ManoS, RO_Busto, RO_Testa, RO_Mano, RO_ManoS,
		P_Coscia, P_CosciaS, P_Stinco, P_StincoS, PC_Busto, PC_Busto2, PO_Busto, PC_TestaA, PC_TestaB, PC_TestaC, PO_Testa, PC_Mano, PC_ManoS,
		P_Busto, P_Testa, P_Mano, P_ManoS, O_Cerchio, O_Nucleo, OO_Armi, OC_Armi, O_AlaD, O_AlaS, O_AlaBassaD, O_AlaBassaS,
		VC_Corpo, VC_Testa, VC_Addome, VO_Corpo, VO_Testa, V_Addome, V_Zampa, V_Mano, Martello,
		RC_Br, RC_BrS, RC_Av, RC_AvS, RO_Br, RO_BrS, RO_Av, RO_AvS, PC_Br, PC_BrS, PC_Av, PC_AvS, P_Br, P_BrS, P_Av, P_AvS,
		// (Claude di Simo) i corpi di prima dei soldati adesso sono della gente di ogni fazione
		IF_Busto, IF_Testa, IF_Br, IF_BrS, IF_Av, IF_AvS, IF_Coscia, IF_CosciaS, IF_Stinco, IF_StincoS, I_FaldaS, I_FaldaD, SF_Corpo, SF_AliS, SF_AliD, SF_BrS, SF_BrD, WF_Corpo, WF_Testa, WF_Addome, W_Zampa, W_Falci, NumBodyIds
	};
	const TCHAR* BodyNames[NumBodyIds] = {
		TEXT("RC_Busto"), TEXT("RC_Testa"), TEXT("RC_Mano"), TEXT("RC_ManoS"), TEXT("RO_Busto"), TEXT("RO_Testa"), TEXT("RO_Mano"), TEXT("RO_ManoS"),
		TEXT("P_Coscia"), TEXT("P_CosciaS"), TEXT("P_Stinco"), TEXT("P_StincoS"), TEXT("PC_Busto"), TEXT("PC_Busto2"), TEXT("PO_Busto"), TEXT("PC_TestaA"), TEXT("PC_TestaB"), TEXT("PC_TestaC"), TEXT("PO_Testa"), TEXT("PC_Mano"), TEXT("PC_ManoS"),
		TEXT("P_Busto"), TEXT("P_Testa"), TEXT("P_Mano"), TEXT("P_ManoS"), TEXT("O_Cerchio"), TEXT("O_Nucleo"), TEXT("OO_Armi"), TEXT("OC_Armi"), TEXT("O_AlaD"), TEXT("O_AlaS"), TEXT("O_AlaBassaD"), TEXT("O_AlaBassaS"),
		TEXT("VC_Corpo"), TEXT("VC_Testa"), TEXT("VC_Addome"), TEXT("VO_Corpo"), TEXT("VO_Testa"), TEXT("V_Addome"), TEXT("V_Zampa"), TEXT("V_Mano"), TEXT("Martello"),
		TEXT("RC_Braccio"), TEXT("RC_BraccioS"), TEXT("RC_Avambraccio"), TEXT("RC_AvambraccioS"), TEXT("RO_Braccio"), TEXT("RO_BraccioS"), TEXT("RO_Avambraccio"), TEXT("RO_AvambraccioS"),
		TEXT("PC_Braccio"), TEXT("PC_BraccioS"), TEXT("PC_Avambraccio"), TEXT("PC_AvambraccioS"), TEXT("P_Braccio"), TEXT("P_BraccioS"), TEXT("P_Avambraccio"), TEXT("P_AvambraccioS"),
		TEXT("IF_Busto"), TEXT("IF_Testa"), TEXT("IF_Braccio"), TEXT("IF_BraccioS"), TEXT("IF_Avambraccio"), TEXT("IF_AvambraccioS"), TEXT("IF_Coscia"), TEXT("IF_CosciaS"), TEXT("IF_Stinco"), TEXT("IF_StincoS"), TEXT("I_CappottoS"), TEXT("I_CappottoD"),
		TEXT("SF_Corpo"), TEXT("SF_AliS"), TEXT("SF_AliD"), TEXT("SF_BracciaS"), TEXT("SF_BracciaD"), TEXT("WF_Corpo"), TEXT("WF_Testa"), TEXT("WF_Addome"), TEXT("W_Zampa"), TEXT("W_Falci") };
}

void AEyeCitizens::BodyCit(int32 I, const FCit& C, const FTransform& Root, float Walk, float ArmL, float ArmR, float Lean, bool bTool)
{
	UEyeBodies* B = Bodies;
	if (BodyIds.Num() != NumBodyIds)
	{
		BodyIds.SetNum(NumBodyIds);
		for (int32 k = 0; k < NumBodyIds; ++k) { BodyIds[k] = B->Piece(BodyNames[k]); }
	}
	const int32* Id = BodyIds.GetData();
	auto Has = [&C](uint8 Bit) { return !(C.Lost & Bit); };
	if (!Has(PBody)) { return; }
	FEyeBodyLook L;
	L.Tint = C.Cloth * (C.bAlive ? 1.f : 0.45f);
	L.Off = C.bAlive ? 0.f : 0.6f;
	const bool bBuild = C.Task == ETask::Build;
	const float Ph = GetWorld()->GetTimeSeconds() + I * 0.37f;
	if (C.Side == 1)
	{
		static const FQuat Q[3] = { FQuat(0.10928f, -0.61976f, 0.13495f, 0.76534f), FQuat(-0.22578f, -0.37576f, -0.46291f, 0.77042f), FQuat(-0.28693f, 0.26031f, 0.34421f, 0.85523f) };
		static const float QS[3] = { 1.f, 0.93f, 0.865f };
		const float K = bBuild ? 0.9f : 0.74f;
		// (Claude di Manu) si butta in avanti quando va, ondeggia quando sta; chi scappa batte le ali forte
		const float Go = C.bAlive ? FMath::Clamp(C.Speed / 350.f, 0.f, 1.f) : 0.f;
		const FTransform Core = FTransform(FRotator(-15.f * Go + Lean * 0.4f, FMath::Sin(Ph * 0.6f) * 9.f * (1.f - Go), FMath::Sin(Ph * 1.1f) * 4.f), FVector(0.f, 0.f, 113.3f + FMath::Sin(Ph * 1.7f) * 2.5f), FVector(K)) * Root;
		if (Id[SF_Corpo] >= 0)
		{
			// la statua viva: chi abita qui, un po' piu' piccola dei soldati. Chi ripara muove le mani
			const float Fl = C.bAlive ? FMath::Sin(Ph * 2.1f + C.Anim * 0.5f) * (6.f + Go * 15.f) : -30.f;
			B->Put(Id[SF_Corpo], Core, L);
			for (int32 s = -1; s <= 1; s += 2)
			{
				B->Put(s > 0 ? Id[SF_AliD] : Id[SF_AliS], FTransform(FRotator(Fl * 0.2f, 0.f, s * Fl).Quaternion(), FVector(-12.f, s * 7.f, 26.f)) * Core, L);
				if (Has(s > 0 ? PArmR : PArmL)) { B->Put(s > 0 ? Id[SF_BrD] : Id[SF_BrS], FTransform(FRotator(bTool ? FMath::Sin(C.Tool + s) * 20.f : FMath::Sin(Ph * 0.8f + s) * 4.f, 0.f, 0.f), FVector(-2.f, s * 20.f, 34.f)) * Core, L); }
			}
			return;
		}
		for (int32 k = 0; k < (bBuild ? 3 : 2); ++k)
		{
			const float Spin = Ph * (0.5f + 0.2f * k) * (k == 1 ? -1.f : 1.f);
			B->Put(Id[O_Cerchio], FTransform(Q[k] * FQuat(FVector::UpVector, Spin), FVector::ZeroVector, FVector(QS[k])) * Core, L);
		}
		B->Put(Id[O_Nucleo], Core, L);
		B->Put(bBuild ? Id[OO_Armi] : Id[OC_Armi], FTransform(FRotator(bTool ? FMath::Sin(C.Tool) * 20.f : 0.f, 0.f, 0.f)) * Core, L);
		const float Flap = FMath::Sin(Ph * 2.1f + C.Anim * 0.5f) * (6.f + Go * 15.f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			B->Put(s > 0 ? Id[O_AlaD] : Id[O_AlaS], FTransform(FRotator(Flap * 0.5f, s * (-10.f + Flap), 0.f), FVector(-20.f, s * 24.f, 20.f)) * Core, L);
			if (bBuild) { B->Put(s > 0 ? Id[O_AlaBassaD] : Id[O_AlaBassaS], FTransform(FRotator(-Flap * 0.4f, s * (-14.f - Flap * 0.6f), 0.f), FVector(-20.f, s * 24.f, -8.f)) * Core, L); }
		}
		return;
	}
	if (C.Side == 2)
	{
		const float Amp = FMath::Clamp(C.Speed / 200.f, 0.f, 1.f);
		const float Look = C.bAlive ? FMath::Sin(Ph * 0.7f + I) * FMath::Square(FMath::Sin(Ph * 0.31f + I * 2.f)) * 34.f * (1.f - Amp) : 0.f, Brt = C.bAlive ? FMath::Sin(Ph * 1.9f) : 0.f;
		const FTransform Cc = FTransform(FRotator(FMath::Sin(C.Anim * 2.f) * 1.6f * Amp, FMath::Sin(C.Anim) * 3.f * Amp, FMath::Sin(C.Anim) * 2.4f * Amp), FVector(0.f, 0.f, 78.f + FMath::Abs(FMath::Sin(C.Anim)) * 3.f * Amp + Brt * 0.8f)) * Root;
		const bool bNew = Id[WF_Corpo] >= 0;
		B->Put(bNew ? Id[WF_Corpo] : bBuild ? Id[VO_Corpo] : Id[VC_Corpo], Cc, L);
		if (Has(PHead)) { B->Put(bNew ? Id[WF_Testa] : bBuild ? Id[VO_Testa] : Id[VC_Testa], FTransform(FRotator(-6.f + Brt * 2.f, Look, 0.f), bNew ? FVector(44.f, 0.f, 62.f) : FVector(22.f, 0.f, 2.f)) * Cc, L); }
		B->Put(bNew ? Id[WF_Addome] : bBuild ? Id[V_Addome] : Id[VC_Addome], FTransform(FRotator(Brt * 4.f, 0.f, 0.f), FVector(bNew ? -26.f : -28.f, 0.f, 2.f), FVector(1.f + Brt * 0.02f)) * Cc, L);
		static const float A[3] = { 50.f, 92.f, 138.f };
		for (int32 s = -1; s <= 1; s += 2)
		{
			if (!Has(s < 0 ? PLegL : PLegR)) { continue; }
			for (int32 k = 0; k < 3; ++k)
			{
				const float P = C.Anim + ((k + (s > 0 ? 1 : 0)) % 2) * PI;
				const EyeMotion::FStep Foot = EyeMotion::Step(P);
				const float Sw = Foot.Reach * 14.f * Amp, Up = Foot.Lift * 17.f * Amp;
				const float Ar = FMath::DegreesToRadians(A[k]);
				B->Put(Id[bNew ? W_Zampa : V_Zampa], FTransform(FRotator(Up, s * (A[k] + (k % 2 ? 6.f : -6.f)) - Sw * s, 0.f), FVector(21.f * FMath::Cos(Ar) + 1.f, s * 17.5f * FMath::Sin(Ar), -5.f)) * Cc, L);
			}
		}
		const float Hit = bTool ? FMath::Sin(C.Tool) * 30.f : 0.f;
		if (bNew)
		{
			// le falci stanno raccolte; chi ripara le batte
			if (Has(PArmR) && Has(PArmL)) { B->Put(Id[W_Falci], FTransform(FRotator(Hit * 0.7f + Brt * 2.f - (C.bAlive ? 0.f : 30.f), 0.f, 0.f)) * Cc, L); }
			return;
		}
		for (int32 s = -1; s <= 1; s += 2)
		{
			// (Claude di Simo) le mani si sfregano una con l'altra quando sta fermo; una si alza per salutare
			const float Rub = C.Act * FMath::Sin(Ph * 6.f + s) * 12.f, Hi = s > 0 && C.Hello > 0.f ? EyeMotion::Gesture(1.f - C.Hello / 2.6f, 0.2f) * (70.f + 14.f * FMath::Sin(Ph * 11.f)) : 0.f;
			if (Has(s < 0 ? PArmL : PArmR)) { B->Put(Id[V_Mano], FTransform(FRotator(25.f + (s > 0 ? Hit : 0.f) + Rub + Hi, -s * (8.f + C.Act * 10.f), 0.f), FVector(20.f, s * 12.f, -6.f)) * Cc, L); }
		}
		if (bTool) { B->Put(Id[Martello], FTransform(FRotator(60.f + Hit, 0.f, 0.f), FVector(46.f, 7.f, -38.f + Hit * 0.3f)) * Cc, L); }
		return;
	}
	// gli umani: il busto ondeggia col passo, le braccia piegano il gomito
	int32 Busto, Testa, Arms;
	const bool bCoat = C.Side == 0 && Id[IF_Busto] >= 0;   // i Seguaci: gli uomini di metallo e carne col giaccone
	if (bCoat) { Busto = IF_Busto; Testa = IF_Testa; Arms = IF_Br; }
	else if (C.Side == 0) { Busto = bBuild ? RO_Busto : RC_Busto; Testa = bBuild ? RO_Testa : RC_Testa; Arms = bBuild ? RO_Br : RC_Br; }
	else if (bBuild) { Busto = PO_Busto; Testa = PO_Testa; Arms = PC_Br; }
	else
	{
		static const int32 Bs[4] = { PC_Busto, PC_Busto, PC_Busto2, P_Busto }, Ts[4] = { PC_TestaA, PC_TestaB, PC_TestaC, P_Testa };
		Busto = Bs[C.Style & 3]; Testa = Ts[C.Style & 3]; Arms = (C.Style & 3) == 3 ? P_Br : PC_Br;
	}
	EyeBody::FStance St;
	St.Phase = C.Anim;
	St.Speed = C.bAlive ? C.Speed : 0.f;
	// (Claude di Simo) OGNUNO A MODO SUO (dal seme: uguale per tutti in rete): chi e' curvo, chi cammina a mani in tasca, chi
	// incrocia le braccia, chi spiega qualcosa. Chi scappa corre davvero, o si copre la testa
	const float Mv = EyeMotion::Unit(C.Speed / 90.f), Who = (C.Seed * 37 % 101) / 100.f;
	const bool bOld = C.Seed % 7 == 0 && !bBuild, bCover = C.Seed % 3 == 0;
	const float Beat = C.Tool / (2.f * PI) - FMath::FloorToFloat(C.Tool / (2.f * PI));
	const float Raise = Beat < 0.62f ? EyeMotion::Ease(Beat / 0.62f) : 1.f - FMath::Square(EyeMotion::Unit((Beat - 0.62f) / 0.13f)) + 0.12f * FMath::Sin(PI * EyeMotion::Unit((Beat - 0.75f) / 0.2f));   // su piano, giu' di colpo, rimbalza
	const bool bHammer = bTool && C.bArrived;
	St.Lean = bHammer ? 20.f - Raise * 15.f : FMath::Lerp((bOld ? 13.f : Who * 5.f - 1.f) * (C.bAlive ? 1.f : 0.f), bCover ? 27.f : 12.f, C.Run);
	St.Cr = C.Run * (bCover ? 0.32f : 0.f);
	St.Hurt = bOld && C.bAlive ? 0.35f * (1.f - C.Run) : 0.f;
	St.Clock = C.bAlive ? Ph * 1.1f + I : 0.f;
	St.Guard = bHammer ? 0.6f : 0.f;
	St.Limp = C.bAlive ? 0.f : 1.f;
	EyeBody::FPose P;
	EyeBody::Stand(Root, St, 1.f, P);
	const int32 Lg = bCoat ? IF_Coscia : P_Coscia;   // Coscia, CosciaS, Stinco, StincoS in fila
	EyeBody::Legs(B, Has(PLegR) ? Id[Lg] : -1, Has(PLegL) ? Id[Lg + 1] : -1, Has(PLegR) ? Id[Lg + 2] : -1, Has(PLegL) ? Id[Lg + 3] : -1, P, L);
	const FTransform& Ch = P.Chest;
	B->Put(Id[Busto], Ch, L);
	for (int32 s = 0; s < 2 && bCoat; ++s)
	{
		const float Thigh = FRotator::NormalizeAxis(P.Leg[s][0].GetRelativeTransform(Ch).Rotator().Pitch);
		const FQuat Q = FRotator(FMath::Clamp(Thigh * (Thigh > 0.f ? 0.62f : 0.8f), -50.f, 60.f), 0.f, 0.f).Quaternion();
		B->Put(Id[I_FaldaS + s], FTransform(Q, FVector(0.f, 0.f, 9.f) - Q.RotateVector(FVector(0.f, 0.f, 9.f))) * Ch, L);
	}
	if (Has(PHead))
	{
		// si guarda intorno; se gli passi vicino ti segue con gli occhi; chi scappa ogni tanto si volta
		float LookYaw = C.bAlive ? (FMath::Sin(Ph * 0.5f + I) + 0.5f * FMath::Sin(Ph * 1.13f + I * 2.f)) * (8.f + 20.f * C.Act) : 0.f, LookUp = 0.f;
		if (C.bAlive)
		{
			const APlayerController* PC = GetWorld()->GetFirstPlayerController();
			const FVector To = PC && PC->PlayerCameraManager ? Root.InverseTransformPosition(PC->PlayerCameraManager->GetCameraLocation() - GetActorLocation()) - FVector(0.f, 0.f, 155.f) : FVector(1e6f);
			const float D = To.Size2D(), Yaw = To.Rotation().Yaw;
			const float See = (1.f - C.Run) * (1.f - EyeMotion::Unit((D - 450.f) / 250.f)) * (1.f - EyeMotion::Unit((FMath::Abs(Yaw) - 75.f) / 25.f));
			LookYaw = FMath::Lerp(LookYaw, Yaw, See * 0.85f);
			LookUp = FMath::Clamp(float(To.Rotation().Pitch), -25.f, 30.f) * See;
			LookYaw += C.Run * (bCover ? 0.f : 78.f * EyeMotion::Pulse(FMath::Fmod(Ph + I * 1.3f, 3.4f), 0.f, 0.3f, 0.75f));
			if (bHammer) { LookYaw *= 0.2f; LookUp = -14.f; }
		}
		B->Put(Id[Testa], FTransform(FRotator(P.Lean * 0.8f + LookUp - (bOld ? 4.f : 0.f), LookYaw - P.Yaw, 0.f), EyeBody::Collo) * Ch, L);
	}
	if (!C.bAlive)
	{
		if (Has(PArmR)) { EyeBody::Arm(B, Id[Arms], Id[Arms + 2], Ch, false, ArmR, 10.f, 7.f, L); }
		if (Has(PArmL)) { EyeBody::Arm(B, Id[Arms + 1], Id[Arms + 3], Ch, true, ArmL, 10.f, 7.f, L); }
		return;
	}
	const int32 Way = C.Seed % 6;
	for (int32 k = 0; k < 2; ++k)
	{
		const float S = k == 0 ? -1.f : 1.f;   // 0 sinistra, 1 destra
		if (!Has(k == 0 ? PArmL : PArmR)) { continue; }
		const int32 Up = Id[Arms + (k == 0 ? 1 : 0)], Lo = Id[Arms + (k == 0 ? 3 : 2)];
		if (bTool && k == 1)
		{
			const float R = bHammer ? Raise : 0.15f;
			const FTransform Hand = EyeBody::Arm(B, Up, Lo, Ch, false, FMath::Lerp(38.f, 118.f, R), FMath::Lerp(18.f, 82.f, R), 9.f, L);
			B->Put(Id[Martello], FTransform(FRotator(bHammer ? -14.f + R * 26.f : 0.f, 0.f, 0.f), FVector(4.f, 0.f, -31.f)) * Hand, L);
			continue;
		}
		// la mano dal passo: chi corre pompa coi gomiti piegati
		const float Sw = S * P.Swing * FMath::Lerp(17.f + Who * 13.f, 46.f, C.Run) + C.Run * 14.f, El = FMath::Lerp(12.f + FMath::Max(0.f, Sw) * 0.5f, 82.f, C.Run);
		const FVector Sho(EyeBody::Spalla.X, EyeBody::Spalla.Y * S, EyeBody::Spalla.Z);
		const float A0 = FMath::DegreesToRadians(Sw), A1 = FMath::DegreesToRadians(Sw + El);
		FVector H = Sho + FVector(FMath::Sin(A0), 0.f, -FMath::Cos(A0)) * EyeBody::L1 + FVector(FMath::Sin(A1), 0.f, -FMath::Cos(A1)) * 31.f + FVector(0.f, S * 5.f, 0.f);
		// camminando: le mani dietro la schiena (chi e' curvo) o in tasca
		if (bOld) { H = FMath::Lerp(H, FVector(-17.f, S * 5.f, 4.f), 1.f - C.Run); }
		else if (Way == 1) { H = FMath::Lerp(H, FVector(9.f, S * 19.f, -3.f), (1.f - C.Run) * 0.9f); }
		// fermo: il suo gesto
		FVector G = H;
		const float Q = Ph * 2.6f, Say = 0.5f + 0.5f * FMath::Sin(Ph * 0.7f + I);
		switch (Way)
		{
		case 0: case 5: G = k == 1 ? FVector(30.f + 5.f * FMath::Sin(Q), 13.f + 7.f * FMath::Sin(Q * 0.71f), 25.f + 11.f * FMath::Sin(Q * 1.3f) * Say) : (Way == 0 ? FVector(27.f + 5.f * FMath::Sin(Q * 0.9f + 1.f), -14.f, 20.f + 8.f * FMath::Sin(Q * 1.1f + 2.f) * Say) : H); break;   // racconta
		case 2: G = k == 1 ? FVector(21.f, -9.f, 27.f) : FVector(17.f, 11.f, 24.f); break;        // braccia conserte
		case 3: G = FVector(5.f, S * 20.f, 5.f); break;                                           // mani sui fianchi
		case 4: G = k == 1 ? FMath::Lerp(H, FVector(22.f, 9.f, 66.f), EyeMotion::Unit(Say * 2.f - 0.6f)) : H; break;   // la mano sopra gli occhi a guardare lontano
		default: break;
		}
		H = FMath::Lerp(H, G, C.Act * (bOld ? 0.f : 1.f));
		if (bCover) { H = FMath::Lerp(H, FVector(8.f, S * 10.f, 79.f), C.Run); }                  // scappa con le mani sulla testa
		if (k == 1 && C.Hello > 0.f)
		{
			const float Hi = EyeMotion::Gesture(1.f - C.Hello / 2.6f, 0.2f);
			H = FMath::Lerp(H, FVector(15.f, 31.f + 9.f * FMath::Sin(Ph * 10.f), 84.f), Hi);
		}
		EyeBody::Reach(B, Up, Lo, Ch, k == 0, H, L);
	}
}
