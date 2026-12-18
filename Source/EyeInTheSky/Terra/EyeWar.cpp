#include "Terra/EyeWar.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Engine/World.h"

using namespace EyeTerra;

namespace
{
	constexpr float VS = VoxelSize;
	// la guerra e' viva per le basi entro questa distanza da un giocatore (e nel mondo caricato di chi ospita)
	constexpr float ActiveDist = 26000.f;
	// la zona della bandiera: chi c'e' dentro conta per la conquista
	constexpr float ZoneDist = 950.f;
	// non piu' di tanti soldati della guerra in giro (il gioco deve restare veloce)
	constexpr int32 MaxWarSoldiers = 44;
	constexpr int32 GarrisonSize = 6;
	constexpr int32 LegionSize = 12;

	FString BaseName(const FPlace& B)
	{
		static const TCHAR* Names[] = { TEXT("FERRO"), TEXT("CORVO"), TEXT("LUPO"), TEXT("CENERE"), TEXT("ROVO"), TEXT("FARO"), TEXT("PIETRA"), TEXT("SALE"),
			TEXT("OSSO"), TEXT("VETRO"), TEXT("BRACE"), TEXT("NEBBIA"), TEXT("FALCO"), TEXT("RUGGINE"), TEXT("SPINA"), TEXT("TUONO"),
			TEXT("ARGINE"), TEXT("CROCE"), TEXT("POLVERE"), TEXT("MARTELLO"), TEXT("VIPERA"), TEXT("ALBA"), TEXT("CATENA"), TEXT("ZOLFO") };
		const uint32 H = Hash(B.Center.X, B.Center.Y, 0x5A11u);
		return FString::Printf(TEXT("FORTE %s"), Names[H % UE_ARRAY_COUNT(Names)]);
	}

	FIntPoint CellOf(const FPlace& B) { return FGenerator::WarCellOf(B.Center.X, B.Center.Y); }

	TWeakObjectPtr<AEyeWar> GWar;
}

AEyeWar::AEyeWar()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = false;
}

AEyeWar* AEyeWar::Get(const UObject* Ctx)
{
	if (GWar.IsValid() && Ctx && GWar->GetWorld() == Ctx->GetWorld()) { return GWar.Get(); }
	return nullptr;
}

void AEyeWar::UpdateAll(AEyeTerraDirector* D, AEyeSurvivor* LocalPlayer, float Dt)
{
	if (!D || !D->GetWorld()) { return; }
	if (!Get(D))
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GWar = D->GetWorld()->SpawnActor<AEyeWar>(AEyeWar::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
	}
}

FVector AEyeWar::FlagTop(const FPlace& B)
{
	return FVector((B.Center.X + 0.5f) * VS, (B.Center.Y + 0.5f) * VS, (B.Ground + 18.f) * VS);
}

FVector AEyeWar::BaseFeet(const FPlace& B)
{
	return FVector((B.Center.X + 0.5f) * VS, (B.Center.Y + 0.5f) * VS, B.Ground * VS + 2.f);
}

const FEyeNetWarBase* AEyeWar::FindState(const FIntPoint& Cell) const
{
	const AEyeNetState* S = AEyeNetState::Get(this);
	if (!S) { return nullptr; }
	for (const FEyeNetWarBase& W : S->War) { if (W.CX == Cell.X && W.CY == Cell.Y) { return &W; } }
	return nullptr;
}

FEyeNetWarBase* AEyeWar::StateFor(const FPlace& B, bool bCreate)
{
	AEyeNetState* S = AEyeNetState::Get(this);
	if (!S) { return nullptr; }
	const FIntPoint C = CellOf(B);
	for (FEyeNetWarBase& W : S->War) { if (W.CX == C.X && W.CY == C.Y) { return &W; } }
	if (!bCreate) { return nullptr; }
	FEyeNetWarBase N;
	N.CX = C.X;
	N.CY = C.Y;
	N.Owner = (int8)B.Faction;
	S->War.Add(N);
	return &S->War.Last();
}

int32 AEyeWar::OwnerOf(const FPlace& B) const
{
	if (const FEyeNetWarBase* W = FindState(CellOf(B))) { return W->Owner; }
	return B.Faction;
}

void AEyeWar::BasesNear(const FVector& At, float Radius, TArray<FPlace>& Out) const
{
	Out.Reset();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FGenerator& G = W->GetGen();
	const int32 R = FMath::CeilToInt(Radius / (VS * FGenerator::WarCell)) + 1;
	const FIntPoint C = FGenerator::WarCellOf(FMath::FloorToInt(At.X / VS), FMath::FloorToInt(At.Y / VS));
	for (int32 dy = -R; dy <= R; ++dy)
	for (int32 dx = -R; dx <= R; ++dx)
	{
		FPlace P;
		if (G.WarBaseInCell(C.X + dx, C.Y + dy, P) && FVector::Dist2D(BaseFeet(P), At) < Radius) { Out.Add(P); }
	}
}

bool AEyeWar::NearestBase(const FVector& At, float MaxDist, FPlace& Out) const
{
	TArray<FPlace> All;
	BasesNear(At, MaxDist, All);
	float Best = MaxDist;
	bool bAny = false;
	for (const FPlace& P : All)
	{
		const float D = FVector::Dist2D(BaseFeet(P), At);
		if (D < Best) { Best = D; Out = P; bAny = true; }
	}
	return bAny;
}

bool AEyeWar::GetHud(const FVector& At, FEyeWarHud& Out) const
{
	FPlace B;
	if (!NearestBase(At, 6000.f, B)) { return false; }
	Out.Name = BaseName(B);
	Out.Owner = OwnerOf(B);
	Out.Dist = FVector::Dist2D(BaseFeet(B), At);
	if (const FEyeNetWarBase* W = FindState(CellOf(B)))
	{
		Out.Capper = W->Capper;
		Out.Progress = W->Progress / 100.f;
		Out.Count[0] = W->Count0;
		Out.Count[1] = W->Count1;
		Out.Count[2] = W->Count2;
	}
	return true;
}

// ----------------------------------------------------------------------
// Il giro
// ----------------------------------------------------------------------
void AEyeWar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	Time += Dt;
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!EyeNet::IsClient(this)) { ServerTick(Dt); }
	UpdateFlags(Dt, Me);
	UpdateNews(Me);
}

void AEyeWar::FindActive(TArray<FPlace>& Out) const
{
	Out.Reset();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	TSet<uint64> Seen;
	for (const AEyeSurvivor* S : All)
	{
		if (!S || S->IsDead()) { continue; }
		// in volo alto sulla nave non si combatte per le basi
		TArray<FPlace> Near;
		BasesNear(S->GetActorLocation(), ActiveDist, Near);
		for (const FPlace& P : Near)
		{
			if (FMath::Abs(S->GetActorLocation().Z - BaseFeet(P).Z) > 20000.f) { continue; }
			if (!W->IsGeneratedAt(BaseFeet(P))) { continue; }
			if (Seen.Contains(P.Id)) { continue; }
			Seen.Add(P.Id);
			Out.Add(P);
		}
	}
}

int32 AEyeWar::CountAlive(const TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L) const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& E : L) { N += (E.IsValid() && !E->IsDead()) ? 1 : 0; }
	return N;
}

int32 AEyeWar::WarSoldiers() const
{
	int32 N = 0;
	for (const TPair<FIntPoint, FBaseRun>& R : Runs) { N += CountAlive(R.Value.Garrison) + CountAlive(R.Value.Legion); }
	return N;
}

void AEyeWar::ServerTick(float Dt)
{
	ScanTimer -= Dt;
	if (ScanTimer <= 0.f)
	{
		ScanTimer = 2.f;
		TArray<FPlace> Active;
		FindActive(Active);
		TSet<FIntPoint> Now;
		for (const FPlace& P : Active)
		{
			const FIntPoint C = CellOf(P);
			Now.Add(C);
			if (!Runs.Contains(C))
			{
				FBaseRun R;
				R.Base = P;
				// la prima legione arriva presto: la guerra si vede subito
				R.NextLegion = Time + FMath::FRandRange(8.f, 25.f);
				Runs.Add(C, R);
				SpawnGarrison(Runs[C], GarrisonSize);
				UE_LOG(LogTemp, Display, TEXT("EyeWar: base attiva %s (%d,%d) dei %s"), *BaseName(P), C.X, C.Y, EyeFaction::Name(OwnerOf(P)));
			}
		}
		// le basi lontane si spengono (chi c'era resta: il regista pulisce i lontani)
		for (auto It = Runs.CreateIterator(); It; ++It)
		{
			if (Now.Contains(It.Key())) { It.Value().Idle = 0.f; continue; }
			It.Value().Idle += 2.f;
			if (It.Value().Idle > 30.f) { It.RemoveCurrent(); }
		}
	}
	for (TPair<FIntPoint, FBaseRun>& Pair : Runs)
	{
		FBaseRun& R = Pair.Value;
		if (R.Idle > 0.f) { continue; }
		// la guarnigione si rinforza (se nessuno la sta conquistando)
		if (Time > R.NextGarrison)
		{
			R.NextGarrison = Time + 50.f;
			const FEyeNetWarBase* S = FindState(Pair.Key);
			const int32 Have = CountAlive(R.Garrison);
			if ((!S || S->Capper < 0) && Have < GarrisonSize - 2) { SpawnGarrison(R, GarrisonSize - Have); }
		}
		// le legioni: quando la precedente e' finita (o quasi), dopo una pausa
		if (CountAlive(R.Legion) < 3 && Time > R.NextLegion)
		{
			R.NextLegion = Time + FMath::FRandRange(70.f, 110.f);
			LaunchLegion(R, false);
		}
		// i carri vanno alla bandiera
		for (TWeakObjectPtr<AEyeVehicle>& T : R.Tanks) { if (T.IsValid() && !T->IsWrecked()) { T->SetArmyGoal(BaseFeet(R.Base)); } }
		R.CapTimer -= Dt;
		if (R.CapTimer <= 0.f)
		{
			R.CapTimer = 1.f;
			UpdateCapture(R);
		}
	}
}

void AEyeWar::SpawnGarrison(FBaseRun& R, int32 Count)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!D || !W || Count <= 0 || WarSoldiers() >= MaxWarSoldiers) { return; }
	const int32 F = OwnerOf(R.Base);
	const FPlace& B = R.Base;
	const float Rw = B.Radius - 4.f;
	for (int32 i = 0; i < Count; ++i)
	{
		// ai cancelli (dentro le mura) e sulle torrette
		FVector Post;
		float Yaw = 0.f;
		const int32 Slot = (R.Garrison.Num() + i) % 6;
		if (Slot < 4)
		{
			const float A = Slot * HALF_PI;
			Post = FVector((B.Center.X + 0.5f + FMath::Cos(A) * (Rw - 6.f)) * VS, (B.Center.Y + 0.5f + FMath::Sin(A) * (Rw - 6.f)) * VS, 0.f);
			Yaw = FMath::RadiansToDegrees(A);
		}
		else
		{
			const FIntPoint T = Slot == 4 ? FIntPoint(B.Center.X + 21, B.Center.Y + 21) : FIntPoint(B.Center.X - 23, B.Center.Y - 23);
			Post = FVector((T.X + 0.5f) * VS, (T.Y + 0.5f) * VS, 0.f);
			Yaw = Slot == 4 ? 45.f : -135.f;
		}
		Post.Z = W->GroundZ(Post) + 2.f;
		const bool bHeavy = (i % 3) == 2;
		if (AEyeTerraEnemy* E = D->SpawnEnemy(bHeavy ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, Post))
		{
			E->MakeSoldier(F, false);
			E->SetPost(Post, Yaw, true);
			R.Garrison.Add(E);
		}
	}
}

int32 AEyeWar::LaunchLegion(FBaseRun& R, bool bForce)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!D || !W) { return 0; }
	if (!bForce && WarSoldiers() + LegionSize / 2 > MaxWarSoldiers) { return 0; }
	const FPlace& B = R.Base;
	const int32 Holder = OwnerOf(B);
	// da dove: una base vicina di un'altra fazione (la rete di PlanetSide); se non ce n'e', da lontano
	TArray<FPlace> Nb;
	W->GetGen().WarNeighbors(B, Nb);
	TArray<FPlace> Foes;
	for (const FPlace& N : Nb) { if (OwnerOf(N) != Holder) { Foes.Add(N); } }
	int32 Attacker;
	FVector Dir;
	if (Foes.Num() > 0)
	{
		const FPlace& From = Foes[FMath::RandRange(0, Foes.Num() - 1)];
		Attacker = OwnerOf(From);
		Dir = (BaseFeet(From) - BaseFeet(B)).GetSafeNormal2D();
	}
	else
	{
		// in mezzo al proprio territorio le legioni arrivano di rado
		if (!bForce && FMath::FRand() < 0.6f) { return 0; }
		Attacker = (Holder + FMath::RandRange(1, 2)) % 3;
		const float A = FMath::FRandRange(0.f, 2.f * PI);
		Dir = FVector(FMath::Cos(A), FMath::Sin(A), 0.f);
	}
	const FVector Flag = BaseFeet(B);
	// la partenza: sulla strada verso la base nemica, al bordo del mondo caricato
	FVector Start = Flag;
	for (float Dist = 12000.f; Dist >= 4000.f; Dist -= 1000.f)
	{
		const FVector P = Flag + Dir * Dist;
		if (W->IsGeneratedAt(P) && W->IsGeneratedAt(P + Dir * 2500.f)) { Start = P; break; }
	}
	if (Start.Equals(Flag)) { return 0; }
	const FVector Side(-Dir.Y, Dir.X, 0.f);
	const float Yaw = (-Dir).Rotation().Yaw;
	int32 Out = 0;
	// la colonna: file da tre, una dietro l'altra
	for (int32 i = 0; i < LegionSize; ++i)
	{
		const int32 Row = i / 3, Col = i % 3 - 1;
		FVector At = Start + Dir * (Row * 280.f) + Side * (Col * 220.f);
		if (!W->IsGeneratedAt(At)) { continue; }
		At.Z = W->GroundZ(At) + 2.f;
		const bool bHeavy = (i % 4) == 0;
		AEyeTerraEnemy* E = D->SpawnEnemy(bHeavy ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, At);
		if (!E) { continue; }
		E->MakeSoldier(Attacker, false);
		// ognuno al suo posto attorno alla bandiera: ci corre, e combatte chi trova
		const float A = (i / (float)LegionSize) * 2.f * PI;
		FVector Post = Flag + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(250.f, 750.f);
		Post.Z = W->GroundZ(Post) + 2.f;
		E->SetPost(Post, Yaw, false);
		R.Legion.Add(E);
		++Out;
	}
	R.LegionFaction = Attacker;
	// i carri: uno, due se la base e' grossa preda (dietro la colonna)
	const int32 NTanks = FMath::FRand() < 0.45f ? 2 : 1;
	int32 Tanks = 0;
	for (int32 k = 0; k < NTanks; ++k)
	{
		FVector At = Start + Dir * (1700.f + k * 900.f) + Side * (k == 0 ? -500.f : 500.f);
		if (!W->IsGeneratedAt(At)) { At = Start + Side * (k == 0 ? -700.f : 700.f); }
		if (!W->IsGeneratedAt(At)) { continue; }
		At.Z = W->GroundZ(At) + 4.f;
		if (AEyeVehicle* T = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, At, Yaw))
		{
			T->MakeArmy((uint8)(EyeTeam::FactionFirst + Attacker), true, Flag, EyeFaction::Color(Attacker));
			R.Tanks.Add(T);
			++Tanks;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeWar: LEGIONE dei %s (%d soldati, %d carri) contro %s dei %s"), EyeFaction::Name(Attacker), Out, Tanks, *BaseName(B), EyeFaction::Name(Holder));
	if (Out > 0)
	{
		const FString Msg = FString::Printf(TEXT("UNA LEGIONE DEI %s MARCIA SU %s"), EyeFaction::Name(Attacker), *BaseName(B));
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		if (AEyeNetState* S = AEyeNetState::Get(this); S && EyeNet::IsNet(this)) { S->Multicast_Feed(Msg, nullptr, nullptr); }
		else if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(Msg, 4.f, false); }
	}
	return Out;
}

int32 AEyeWar::DebugLaunchLegion(const FVector& Near)
{
	FPlace B;
	if (!NearestBase(Near, 60000.f, B)) { return 0; }
	FBaseRun* R = Runs.Find(CellOf(B));
	if (!R)
	{
		FBaseRun N;
		N.Base = B;
		N.NextLegion = Time + 999.f;
		R = &Runs.Add(CellOf(B), N);
		SpawnGarrison(*R, GarrisonSize);
	}
	R->NextLegion = Time + 999.f;
	return LaunchLegion(*R, true);
}

void AEyeWar::UpdateCapture(FBaseRun& R)
{
	const FVector Flag = BaseFeet(R.Base);
	int32 Count[3] = { 0, 0, 0 };
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		const int32 F = It->GetSoldierFaction();
		if (F < 0 || It->IsDead()) { continue; }
		const FVector L = It->GetActorLocation();
		if (FVector::Dist2D(L, Flag) < ZoneDist && FMath::Abs(L.Z - Flag.Z) < 900.f) { ++Count[F]; }
	}
	// i giocatori contano doppio
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (const AEyeSurvivor* S : All)
	{
		if (!S || S->IsDead()) { continue; }
		const FVector L = S->GetActorLocation();
		if (FVector::Dist2D(L, Flag) < ZoneDist && FMath::Abs(L.Z - Flag.Z) < 900.f) { Count[FMath::Clamp((int32)S->GetFaction(), 0, 2)] += 2; }
	}
	const int32 Holder = OwnerOf(R.Base);
	int32 Best = -1;
	for (int32 f = 0; f < 3; ++f) { if (f != Holder && (Best < 0 || Count[f] > Count[Best])) { Best = f; } }
	FEyeNetWarBase* S = StateFor(R.Base, Count[Best] > 0 || Count[Holder] > 0 || FindState(CellOf(R.Base)) != nullptr);
	if (!S) { return; }
	S->Count0 = (uint8)FMath::Min(Count[0], 255);
	S->Count1 = (uint8)FMath::Min(Count[1], 255);
	S->Count2 = (uint8)FMath::Min(Count[2], 255);
	if (Count[Best] > Count[Holder])
	{
		if (S->Capper != Best) { S->Capper = (int8)Best; S->Progress = 0; }
		S->Progress = (uint8)FMath::Min(100, S->Progress + 4 + 2 * FMath::Min(Count[Best] - Count[Holder], 6));
		if (S->Progress >= 100)
		{
			// CONQUISTATA: passa agli attaccanti; i loro soldati diventano la nuova guarnigione
			S->Owner = (int8)Best;
			S->Capper = -1;
			S->Progress = 0;
			UE_LOG(LogTemp, Display, TEXT("EyeWar: %s CONQUISTATA dai %s"), *BaseName(R.Base), EyeFaction::Name(Best));
			TArray<TWeakObjectPtr<AEyeTerraEnemy>> NewG;
			for (TWeakObjectPtr<AEyeTerraEnemy>& E : R.Legion)
			{
				if (E.IsValid() && !E->IsDead() && E->GetSoldierFaction() == Best) { E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, true); NewG.Add(E); }
			}
			R.Legion.Reset();
			R.Garrison = NewG;
			R.NextGarrison = Time + 20.f;
			// il contrattacco di chi l'ha persa arriva presto
			R.NextLegion = Time + FMath::FRandRange(35.f, 55.f);
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("ship_horn"), FlagTop(R.Base), 1.f, 0.8f, 30000.f); }
		}
	}
	else if (S->Progress > 0)
	{
		S->Progress = (uint8)FMath::Max(0, (int32)S->Progress - 8);
		if (S->Progress == 0) { S->Capper = -1; }
	}
	// tornata com'era all'inizio e tranquilla: non serve piu' mandarla
	if (S->Owner == (int8)R.Base.Faction && S->Capper < 0 && Count[0] + Count[1] + Count[2] == 0)
	{
		AEyeNetState* NS = AEyeNetState::Get(this);
		const FIntPoint C = CellOf(R.Base);
		if (NS) { NS->War.RemoveAll([C](const FEyeNetWarBase& W) { return W.CX == C.X && W.CY == C.Y; }); }
	}
}

// ----------------------------------------------------------------------
// Su tutti i computer: le bandiere e le notizie
// ----------------------------------------------------------------------
void AEyeWar::UpdateFlags(float Dt, AEyeSurvivor* Me)
{
	FlagTimer -= Dt;
	if (Me && FlagTimer <= 0.f)
	{
		FlagTimer = 1.5f;
		TArray<FPlace> Near;
		BasesNear(Me->GetActorLocation(), 45000.f, Near);
		TSet<FIntPoint> Keep;
		for (const FPlace& P : Near)
		{
			const FIntPoint C = CellOf(P);
			Keep.Add(C);
			if (!Flags.Contains(C))
			{
				UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
				M->SetupAttachment(RootComponent);
				M->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
				M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
				M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				M->SetAbsolute(true, true, true);
				M->RegisterComponent();
				M->SetWorldScale3D(FVector(3.2f, 0.12f, 2.f));
				Flags.Add(C, M);
			}
		}
		for (auto It = Flags.CreateIterator(); It; ++It)
		{
			if (!Keep.Contains(It.Key())) { if (It.Value()) { It.Value()->DestroyComponent(); } It.RemoveCurrent(); }
		}
	}
	// colore di chi la tiene; scende sul pennone mentre la conquistano; sventola
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// la bandiera si gira verso chi guarda (di taglio sembrerebbe una striscia)
	float ViewYaw = 0.f;
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager) { ViewYaw = PC->PlayerCameraManager->GetCameraRotation().Yaw; }
	for (TPair<FIntPoint, UStaticMeshComponent*>& F : Flags)
	{
		FPlace P;
		if (!F.Value || !W->GetGen().WarBaseInCell(F.Key.X, F.Key.Y, P)) { continue; }
		const int32 Holder = OwnerOf(P);
		float Down = 0.f;
		if (const FEyeNetWarBase* S = FindState(F.Key)) { Down = S->Progress / 100.f; }
		const FLinearColor C = EyeFaction::Color(Holder);
		F.Value->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.4f));
		F.Value->SetCustomPrimitiveDataFloat(4, 0.9f);
		const float Wave = FMath::Sin(Time * 3.f + P.Center.X) * 10.f;
		const float Yaw = ViewYaw + 90.f + Wave;
		const FVector Top = FlagTop(P) - FVector(0.f, 0.f, 90.f + Down * 9.f * VS);
		F.Value->SetWorldLocationAndRotation(Top + FRotator(0.f, Yaw, 0.f).Vector() * 170.f, FRotator(0.f, Yaw, 0.f));
	}
}

void AEyeWar::UpdateNews(AEyeSurvivor* Me)
{
	// le basi vicine che cambiano di mano: lo si dice a chi gioca qui (anche a chi e' entrato)
	if (!Me) { return; }
	const AEyeNetState* S = AEyeNetState::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!S || !W) { return; }
	TSet<FIntPoint> InState;
	for (const FEyeNetWarBase& B : S->War)
	{
		const FIntPoint C(B.CX, B.CY);
		InState.Add(C);
		int32* Last = LastOwner.Find(C);
		if (!Last)
		{
			FPlace P;
			const int32 Def = W->GetGen().WarBaseInCell(C.X, C.Y, P) ? P.Faction : B.Owner;
			LastOwner.Add(C, Def);
			Last = LastOwner.Find(C);
		}
		if (*Last != B.Owner)
		{
			FPlace P;
			if (W->GetGen().WarBaseInCell(C.X, C.Y, P))
			{
				const int32 Mine = Me->GetFaction();
				FString Msg;
				if (B.Owner == Mine) { Msg = FString::Printf(TEXT("%s CONQUISTATA! ORA E' DEI %s"), *BaseName(P), EyeFaction::Name(B.Owner)); }
				else if (*Last == Mine) { Msg = FString::Printf(TEXT("%s PERSA: L'HANNO PRESA I %s"), *BaseName(P), EyeFaction::Name(B.Owner)); }
				else { Msg = FString::Printf(TEXT("%s PASSA AI %s"), *BaseName(P), EyeFaction::Name(B.Owner)); }
				if (FVector::Dist2D(BaseFeet(P), Me->GetActorLocation()) < 60000.f) { Me->ShowMessage(Msg, 5.f, true); }
			}
			*Last = B.Owner;
		}
	}
	// tolte dallo stato: tornate al padrone di partenza
	for (TPair<FIntPoint, int32>& L : LastOwner)
	{
		if (InState.Contains(L.Key)) { continue; }
		FPlace P;
		if (W->GetGen().WarBaseInCell(L.Key.X, L.Key.Y, P)) { L.Value = P.Faction; }
	}
}
