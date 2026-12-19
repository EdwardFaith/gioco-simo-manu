#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Serialization/BufferArchive.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "EngineUtils.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float VS = VoxelSize;
	constexpr int32 SaveVersion = 4;   // (4: le tre capitali)
	// ogni quanto ragiona il comando supremo (secondi)
	constexpr float StratPeriod = 5.f;
	// le truppe all'inizio: le citta' di casa sono ben difese, quelle dei predoni no
	constexpr int32 HomeGarrison = 260;
	constexpr int32 CapitalGarrison = 420;
	// la battaglia e' vera se un giocatore e' entro questo dalla zona della citta' (uu)
	constexpr float LiveExtra = 25000.f;

	TWeakObjectPtr<AEyeWar> GWar;

	FEyeNetConquest* StateOf(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}

	FString SavePath() { return FPaths::ProjectSavedDir() / TEXT("EyeGuerra.sav"); }
}

// (Manu) IL PIANETA DI CASA E' SICURO... finche' non ci sbarca il nemico: se una citta' del pianeta e' contesa
// (truppe di un'altra parte dentro), i nemici ti attaccano anche a casa (EyeSurvivor::IsSafeFromEnemies).
bool EyeWarHomeSafe(const AEyeSurvivor* P)
{
	if (!P) { return true; }
	const FLayout* L = EyeConquest::Get(P);
	const int32 Pl = PlanetAtWorld(P->GetActorLocation().X);
	if (!L || !L->PlanetCities.IsValidIndex(Pl) || !EyeConquest::IsRunning(P)) { return true; }
	const int32 Mine = P->GetFaction();
	for (int32 C : L->PlanetCities[Pl])
	{
		if (EyeConquest::CityOwner(P, C) != Mine) { return false; }
		for (int32 s = 0; s < Sides; ++s) { if (s != Mine && EyeConquest::Garrison(P, C, s) > 0) { return false; } }
	}
	return true;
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
		AEyeHorde::Get(D, true);
		AEyeCitizens::Get(D, true);
	}
}

void AEyeWar::EndPlay(const EEndPlayReason::Type Reason)
{
	if (!EyeNet::IsClient(this)) { Save(); }
	Super::EndPlay(Reason);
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
	UpdateGeneral(Dt, Me);
	UpdateTest(Dt, Me);
}

void AEyeWar::ServerTick(float Dt)
{
	FEyeNetConquest* SP = StateOf(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!SP || !L || L->Points.Num() == 0) { return; }
	FEyeNetConquest& S = *SP;
	static const bool bReset = FParse::Param(FCommandLine::Get(), TEXT("EyeWarReset"));
	if (S.Owners.Num() != L->Points.Num())
	{
		if (bReset || !Load(S)) { InitState(S); }
	}
	S.Clock += Dt;

	// dove la battaglia e' vera: attorno ai giocatori
	LiveTimer -= Dt;
	if (LiveTimer <= 0.f)
	{
		LiveTimer = 1.f;
		Live.Reset();
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (const AEyeSurvivor* P : All)
		{
			if (!P || P->IsDead()) { continue; }
			// tutte le citta' vicine (al massimo le due piu' vicine a ognuno)
			const FVector Lp = P->GetActorLocation();
			const int32 Pl = PlanetAtWorld(Lp.X);
			if (!L->PlanetCities.IsValidIndex(Pl)) { continue; }
			TArray<TPair<float, int32>> Near;
			for (int32 C : L->PlanetCities[Pl])
			{
				const float D = FVector::Dist2D(Lp, L->Cities[C].Center());
				// in volo alto (nave nello spazio) non si combatte per le citta'
				if (D < L->Cities[C].Radius() + LiveExtra && Lp.Z - L->Cities[C].Center().Z < 60000.f) { Near.Add({ D - L->Cities[C].Radius(), C }); }
			}
			Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
			for (int32 k = 0; k < Near.Num() && k < 2; ++k) { Live.AddUnique(Near[k].Value); }
		}
		if (AEyeHorde* H = AEyeHorde::Get(this)) { H->SetLive(Live); }
	}
	CapTimer -= Dt;
	if (CapTimer <= 0.f)
	{
		CapTimer = 1.f;
		for (int32 C : Live) { LiveRound(S, C, 1.f); }   // (Claude di Simo) prima LiveCapture (punto per punto)
		// le pause dopo le battaglie finiscono anche dove non c'e' piu' nessuno
		for (FEyeNetCityRound& R : S.Rounds) { if (R.Left < 0.f && !Live.Contains(R.City)) { R.Left -= 1.f; } }
		S.Rounds.RemoveAll([](const FEyeNetCityRound& R) { return R.Left < -60.f; });
	}
	StratTimer -= Dt;
	if (StratTimer <= 0.f)
	{
		StratTimer = StratPeriod;
		Arrivals(S);
		Strategy(S);
		for (int32 C = 0; C < L->Cities.Num(); ++C) { if (!Live.Contains(C)) { AbstractBattle(S, C); } }
		// i punti tranquilli non sono piu' contesi
		S.Fronts.RemoveAll([&S](const FEyeNetFront& F) { return F.Capper < 0 && F.Progress == 0 && F.Count0 + F.Count1 + F.Count2 + F.Count3 == 0; });
		CheckVictory(S);
	}
	SaveTimer -= Dt;
	if (SaveTimer <= 0.f)
	{
		SaveTimer = 60.f;
		Save();
	}
}

void AEyeWar::InitState(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	S = FEyeNetConquest();
	S.Owners.SetNum(L->Points.Num());
	S.Garrison.SetNumZeroed(L->Cities.Num() * Sides);
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		const FCityInfo& CI = L->Cities[c];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { S.Owners[p] = (uint8)CI.StartOwner; }
		int32 G;
		if (CI.StartOwner == Neutral)
		{
			// i predoni: tanti quanto e' grande la citta'
			G = 50 + FMath::RoundToInt(Hash01(CI.City.Seed * 3u + 1u) * 70.f) + FMath::RoundToInt(CI.City.Radius / 12.f);
		}
		else
		{
			const bool bCapital = L->PlanetCities[CI.Planet].Num() > 0 && L->PlanetCities[CI.Planet][0] == c;
			G = bCapital ? CapitalGarrison : HomeGarrison;
		}
		S.Garrison[c * Sides + CI.StartOwner] = (uint16)G;
	}
	S.Reserve = { 350, 350, 350 };
	S.Order = { -1, -1, -1 };
	S.Clock = 0.f;
	S.Winner = 255;
	Waves.Reset();
	UE_LOG(LogTemp, Display, TEXT("EyeWar: GUERRA GALATTICA nuova: %d citta', %d punti"), L->Cities.Num(), L->Points.Num());
}

void AEyeWar::ResetWar()
{
	if (EyeNet::IsClient(this)) { return; }
	if (FEyeNetConquest* S = StateOf(this))
	{
		InitState(*S);
		Save();
		Announce(TEXT("LA GUERRA RICOMINCIA: OGNI FAZIONE TORNA SUL SUO PIANETA"));
	}
}

int32 AEyeWar::PointsOf(const FEyeNetConquest& S, int32 Side) const
{
	int32 N = 0;
	for (uint8 O : S.Owners) { N += O == Side ? 1 : 0; }
	return N;
}

// ----------------------------------------------------------------------
// Il comando supremo: riserve, offensive, colonizzazione
// ----------------------------------------------------------------------
bool AEyeWar::Launch(FEyeNetConquest& S, int32 F, int32 City, int32 Troops, bool bOrdered)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !S.Reserve.IsValidIndex(F)) { return false; }
	Troops = FMath::Min(Troops, S.Reserve[F]);
	if (Troops < 20) { return false; }
	S.Reserve[F] -= Troops;
	const int32 Pl = L->Cities[City].Planet;
	// da dove partono: dal pianeta piu' vicino dove la fazione c'e'
	float Gap = 99.f;
	for (int32 p = 0; p < L->Points.Num(); ++p)
	{
		if (S.Owners[p] == F) { Gap = FMath::Min(Gap, OrbitGap(Pl, L->Cities[L->Points[p].City].Planet)); }
	}
	if (Gap > 50.f) { Gap = OrbitGap(Pl, HomePlanet(F)); }
	const float Travel = Gap <= 0.f ? FMath::FRandRange(25.f, 45.f) : 55.f + Gap * 35.f + FMath::FRandRange(0.f, 20.f);
	FEyeNetOffensive O;
	O.Faction = (uint8)F;
	O.City = (uint16)City;
	O.Troops = (uint16)FMath::Min(Troops, 65000);
	O.Arrive = S.Clock + (bOrdered ? FMath::Min(Travel, 30.f) : Travel);
	O.bOrdered = bOrdered;
	S.Offensives.Add(O);
	const FCityInfo& CI = L->Cities[City];
	UE_LOG(LogTemp, Display, TEXT("EyeWar: OFFENSIVA dei %s su %s (%s): %d truppe, arrivano fra %.0f s"), SideName(F), *CI.Name, *Planet(Pl).Name, Troops, O.Arrive - S.Clock);
	if (CityOwner(this, City) == F) { Announce(FString::Printf(TEXT("I %s MANDANO RINFORZI A %s (%s): %d SOLDATI"), SideName(F), *CI.Name, *Planet(Pl).Name, Troops)); }
	else { Announce(FString::Printf(TEXT("I %s LANCIANO UN'OFFENSIVA SU %s (%s): %d SOLDATI"), SideName(F), *CI.Name, *Planet(Pl).Name, Troops)); }
	return true;
}

int32 AEyeWar::PickTarget(const FEyeNetConquest& S, int32 F) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return -1; }
	// dove la fazione c'e' gia'
	TArray<bool> Present;
	Present.Init(false, SystemCount);
	int32 Mine = 0;
	for (int32 p = 0; p < L->Points.Num(); ++p)
	{
		if (S.Owners[p] == F) { Present[L->Cities[L->Points[p].City].Planet] = true; ++Mine; }
	}
	const float Share = L->Points.Num() > 0 ? (float)Mine / L->Points.Num() : 0.f;
	int32 Best = -1;
	float BestScore = -1e9f;
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		const FCityInfo& CI = L->Cities[c];
		int32 N[Sides] = { 0, 0, 0, 0 };
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { ++N[FMath::Clamp((int32)S.Owners[p], 0, 3)]; }
		if (N[F] == CI.NumPoints) { continue; }
		// LA CAPITALE SI PRENDE PER ULTIMA: finche' chi la tiene ha un'altra citta' sul pianeta, i generali non ci vanno
		// (i giocatori possono sempre ordinarlo dalla mappa)
		if (CI.City.Capital < 3 && CI.City.Capital != F)
		{
			bool bOthers = false;
			for (int32 o : L->PlanetCities[CI.Planet]) { bOthers |= o != c && CityOwner(this, o) == CI.City.Capital; }
			if (bOthers) { continue; }
		}
		// gia' in viaggio un'offensiva nostra li'?
		bool bGoing = false;
		for (const FEyeNetOffensive& O : S.Offensives) { bGoing |= O.Faction == F && O.City == c; }
		if (bGoing) { continue; }
		float Gap = 99.f;
		for (int32 q = 0; q < SystemCount; ++q) { if (Present[q]) { Gap = FMath::Min(Gap, OrbitGap(CI.Planet, q)); } }
		float Score = 2.f - FMath::Min(Gap, 4.f) * 1.3f;
		const int32 MineHere = S.Garrison[c * Sides + F];
		int32 Foes = 0;
		for (int32 s = 0; s < Sides; ++s) { if (s != F) { Foes += S.Garrison[c * Sides + s]; } }
		if (MineHere > 0 || N[F] > 0) { Score += 1.6f; }                              // si continua dove si combatte gia'
		Score += 1.3f * N[Neutral] / FMath::Max(1, CI.NumPoints);                      // colonizzare: i predoni cedono prima
		Score -= Foes / 350.f;
		for (int32 g = 0; g < 3; ++g)
		{
			// i pianeti-casa delle altre fazioni: solo quando si e' forti
			if (g != F && CI.Planet == HomePlanet(g)) { Score -= Share > 0.35f ? 0.4f : 1.8f; }
		}
		Score += FMath::FRandRange(0.f, 0.7f);
		if (Score > BestScore) { BestScore = Score; Best = c; }
	}
	return Best;
}

void AEyeWar::Strategy(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.Winner != 255) { return; }
	static int32 Turn = 0;
	if ((++Turn % 2) != 0) { return; }   // ogni 10 secondi
	for (int32 F = 0; F < 3; ++F)
	{
		const int32 Pts = PointsOf(S, F);
		if (Pts == 0 && S.Garrison.Num() > 0)
		{
			// una fazione senza piu' punti: le restano solo le riserve (puo' ancora tornare)
		}
		// PIU' BASI = PIU' TRUPPE
		S.Reserve[F] = FMath::Min(S.Reserve[F] + 6 + FMath::RoundToInt(Pts * 0.8f), 5000);
		int32 Active = 0;
		for (const FEyeNetOffensive& O : S.Offensives) { Active += O.Faction == F ? 1 : 0; }
		// l'ordine dei generali (i giocatori, dalla mappa): ha la precedenza
		if (S.Order.IsValidIndex(F) && S.Order[F] >= 0)
		{
			const int32 C = S.Order[F];
			if (CityOwner(this, C) == F) { S.Order[F] = -1; }
			else
			{
				bool bGoing = false;
				for (const FEyeNetOffensive& O : S.Offensives) { bGoing |= O.Faction == F && O.City == C; }
				if (!bGoing && S.Reserve[F] >= 60) { Launch(S, F, C, FMath::Clamp(S.Reserve[F] * 7 / 10, 60, 800), true); ++Active; }
			}
		}
		// la difesa: le citta' nostre attaccate ricevono rinforzi
		for (int32 c = 0; c < L->Cities.Num() && S.Reserve[F] >= 80; ++c)
		{
			const int32 MineHere = S.Garrison[c * Sides + F];
			int32 Shares[Sides];
			CityShares(this, c, Shares);
			if (Shares[F] == 0) { continue; }
			int32 Foes = 0;
			for (int32 s = 0; s < Sides; ++s) { if (s != F) { Foes += S.Garrison[c * Sides + s]; } }
			bool bGoing = false;
			for (const FEyeNetOffensive& O : S.Offensives) { bGoing |= O.Faction == F && O.City == c; }
			if (!bGoing && Foes > MineHere + 30) { Launch(S, F, c, FMath::Clamp(Foes - MineHere + 60, 60, S.Reserve[F] / 2), false); ++Active; }
		}
		// le offensive: due alla volta (tre se si e' grandi)
		const int32 MaxActive = Pts > 60 ? 3 : 2;
		if (Active < MaxActive && S.Reserve[F] >= 140)
		{
			const int32 T = PickTarget(S, F);
			if (T >= 0) { Launch(S, F, T, FMath::Clamp(S.Reserve[F] * 45 / 100, 100, 700), false); }
		}
	}
}

void AEyeWar::Arrivals(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	for (int32 i = S.Offensives.Num() - 1; i >= 0; --i)
	{
		const FEyeNetOffensive O = S.Offensives[i];
		if (S.Clock < O.Arrive) { continue; }
		S.Offensives.RemoveAt(i);
		if (!L->Cities.IsValidIndex(O.City)) { continue; }
		const int32 K = O.City * Sides + O.Faction;
		S.Garrison[K] = (uint16)FMath::Min(65000, (int32)S.Garrison[K] + O.Troops);
		Waves.FindOrAdd(K) += O.Troops;
		const FCityInfo& CI = L->Cities[O.City];
		const bool bOwn = CityOwner(this, O.City) == O.Faction;
		const FString Msg = bOwn ? FString::Printf(TEXT("I RINFORZI DEI %s SONO ARRIVATI A %s: %d SOLDATI"), SideName(O.Faction), *CI.Name, (int32)O.Troops)
			: FString::Printf(TEXT("L'OFFENSIVA DEI %s E' ARRIVATA A %s: %d SOLDATI"), SideName(O.Faction), *CI.Name, (int32)O.Troops);
		Announce(Msg, CI.Center(), 300000.f);
	}
}

int32 AEyeWar::TakeWave(int32 City, int32 Side)
{
	int32* W = Waves.Find(City * Sides + Side);
	if (!W) { return 0; }
	const int32 N = *W;
	Waves.Remove(City * Sides + Side);
	return N;
}

// ----------------------------------------------------------------------
// Le battaglie dove non c'e' nessuno: calcolate
// ----------------------------------------------------------------------
void AEyeWar::AbstractBattle(FEyeNetConquest& S, int32 City)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	const FCityInfo& CI = L->Cities[City];
	int32 T[Sides];
	int32 Present = 0;
	for (int32 s = 0; s < Sides; ++s) { T[s] = S.Garrison[City * Sides + s]; Present += T[s] > 0 ? 1 : 0; }
	int32 N[Sides] = { 0, 0, 0, 0 };
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { ++N[S.Owners[p]]; }
	if (Present == 0) { return; }
	// le perdite: ognuno spara a tutti gli altri; chi tiene il governo si difende meglio
	if (Present >= 2)
	{
		const int32 Gov = S.Owners[CI.FirstPoint];
		int32 Loss[Sides] = { 0, 0, 0, 0 };
		for (int32 s = 0; s < Sides; ++s)
		{
			if (T[s] == 0) { continue; }
			int32 Fire = 0;
			for (int32 o = 0; o < Sides; ++o) { if (o != s) { Fire += T[o]; } }
			const float K = 0.035f * FMath::FRandRange(0.5f, 1.5f) * (s == Gov ? 0.7f : 1.f) * (s == Neutral ? 1.2f : 1.f);
			Loss[s] = FMath::Min(T[s], FMath::CeilToInt(Fire * K));
		}
		for (int32 s = 0; s < Sides; ++s) { T[s] -= Loss[s]; S.Garrison[City * Sides + s] = (uint16)T[s]; }
	}
	// la conquista: il piu' forte (se e' ben piu' forte degli altri) prende un punto alla volta
	int32 Best = -1;
	for (int32 s = 0; s < Sides; ++s) { if (T[s] > 0 && (Best < 0 || T[s] > T[Best])) { Best = s; } }
	if (Best < 0 || N[Best] == CI.NumPoints) { return; }
	int32 Second = 0;
	for (int32 s = 0; s < Sides; ++s) { if (s != Best) { Second = FMath::Max(Second, T[s]); } }
	if (T[Best] < Second * 1.4f + 5) { return; }
	// prima i forti, poi i quartieri, il governo per ultimo
	int32 Pick = -1;
	for (int32 Pass = 0; Pass < 3 && Pick < 0; ++Pass)
	{
		const EPointKind Want = Pass == 0 ? EPointKind::Fort : (Pass == 1 ? EPointKind::District : EPointKind::Government);
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (S.Owners[p] != Best && L->Points[p].Kind == Want) { Pick = p; break; }
		}
	}
	if (Pick < 0) { return; }
	FEyeNetFront* F = FrontFor(S, Pick, true);
	if (F->Capper != Best) { F->Capper = (int8)Best; F->Progress = 0; }
	const int32 Defenders = T[S.Owners[Pick]];
	F->Progress = (uint8)FMath::Min(100, F->Progress + (Defenders == 0 ? 45 : 18));
	if (F->Progress >= 100) { SetPointOwner(S, Pick, Best); }
}

FEyeNetFront* AEyeWar::FrontFor(FEyeNetConquest& S, int32 Point, bool bCreate)
{
	for (FEyeNetFront& F : S.Fronts) { if (F.Point == Point) { return &F; } }
	if (!bCreate) { return nullptr; }
	FEyeNetFront N;
	N.Point = (uint16)Point;
	S.Fronts.Add(N);
	return &S.Fronts.Last();
}

void AEyeWar::SetPointOwner(FEyeNetConquest& S, int32 Point, int32 Side)
{
	if (!S.Owners.IsValidIndex(Point)) { return; }
	S.Owners[Point] = (uint8)Side;
	if (FEyeNetFront* F = FrontFor(S, Point, false)) { F->Capper = -1; F->Progress = 0; }
	if (AEyeHorde* H = AEyeHorde::Get(this)) { H->OnPointCaptured(Point, Side); }
	const FLayout* L = EyeConquest::Get(this);
	if (L) { UE_LOG(LogTemp, Display, TEXT("EyeWar: %s di %s passa ai %s"), *L->Points[Point].Name, *L->Cities[L->Points[Point].City].Name, SideName(Side)); }
}

// ----------------------------------------------------------------------
// Le battaglie vere: chi c'e' attorno alle bandiere
// ----------------------------------------------------------------------
void AEyeWar::LiveCapture(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H) { return; }
	const FCityInfo& CI = L->Cities[City];
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		const FVector Feet = Pt.Feet();
		const float R = Pt.ZoneRadius();
		int32 C[Sides] = { 0, 0, 0, 0 };
		H->CountAt(Feet, R, C);
		// i giocatori contano come tre soldati
		for (const AEyeSurvivor* P : All)
		{
			if (!P || P->IsDead()) { continue; }
			const FVector Lp = P->GetActorLocation();
			if (FVector::Dist2D(Lp, Feet) < R && FMath::Abs(Lp.Z - Feet.Z) < 1500.f) { C[FMath::Clamp((int32)P->GetFaction(), 0, 2)] += 3; }
		}
		const int32 Holder = S.Owners[p];
		int32 Best = -1;
		for (int32 s = 0; s < Sides; ++s) { if (s != Holder && C[s] > 0 && (Best < 0 || C[s] > C[Best])) { Best = s; } }
		const bool bAny = C[0] + C[1] + C[2] + C[3] > 0;
		FEyeNetFront* F = FrontFor(S, p, bAny || (Best >= 0));
		if (!F) { continue; }
		F->Count0 = (uint8)FMath::Min(C[0], 255);
		F->Count1 = (uint8)FMath::Min(C[1], 255);
		F->Count2 = (uint8)FMath::Min(C[2], 255);
		F->Count3 = (uint8)FMath::Min(C[3], 255);
		// il PALAZZO DEL GOVERNO si prende per ultimo: prima tutti gli altri punti della citta'
		bool bGovLocked = false;
		if (Best >= 0 && Pt.Kind == EPointKind::Government)
		{
			for (int32 q = CI.FirstPoint; q < CI.FirstPoint + CI.NumPoints; ++q) { bGovLocked |= q != p && S.Owners[q] != Best; }
		}
		if (Best >= 0 && C[Best] > C[Holder] && !bGovLocked)
		{
			if (F->Capper != Best) { F->Capper = (int8)Best; F->Progress = 0; }
			const int32 Lead = FMath::Min(C[Best] - C[Holder], 10);
			const float Speed = Pt.Kind == EPointKind::Government ? 0.6f : 1.f;
			F->Progress = (uint8)FMath::Min(100, F->Progress + FMath::RoundToInt((4 + Lead * 2) * Speed * Dt));
			if (F->Progress >= 100) { SetPointOwner(S, p, Best); }
		}
		else if (F->Progress > 0)
		{
			F->Progress = (uint8)FMath::Max(0, (int32)F->Progress - 10);
			if (F->Progress == 0) { F->Capper = -1; }
		}
	}
}

void AEyeWar::CheckVictory(FEyeNetConquest& S)
{
	if (S.Winner != 255 || S.Owners.Num() == 0) { return; }
	const int32 First = S.Owners[0];
	if (First > 2) { return; }
	for (uint8 O : S.Owners) { if (O != First) { return; } }
	S.Winner = (uint8)First;
	Announce(FString::Printf(TEXT("LA GALASSIA E' DEI %s! LA GUERRA E' FINITA"), SideName(First)));
}

// ----------------------------------------------------------------------
// Per la folla
// ----------------------------------------------------------------------
void AEyeWar::OnUnitLost(int32 City, int32 Side, int32 Count)
{
	FEyeNetConquest* S = StateOf(this);
	if (!S || City < 0 || !S->Garrison.IsValidIndex(City * Sides + Side)) { return; }
	uint16& G = S->Garrison[City * Sides + Side];
	G = (uint16)FMath::Max(0, (int32)G - Count);
	// (Claude di Simo) LA BATTAGLIA A TEMPO: ogni caduto da' punti alle altre parti in citta'
	for (FEyeNetCityRound& R : S->Rounds)
	{
		if (R.City != City || R.Left <= 0.f) { continue; }
		int32 Others = 0;
		for (int32 s = 0; s < Sides; ++s) { if (s != Side && S->Garrison.IsValidIndex(City * Sides + s) && S->Garrison[City * Sides + s] > 0) { ++Others; } }
		for (int32 s = 0; s < Sides; ++s) { if (s != Side && S->Garrison.IsValidIndex(City * Sides + s) && S->Garrison[City * Sides + s] > 0) { R.Score(s) += 15 * Count / FMath::Max(1, Others); } }
	}
}

int32 AEyeWar::TroopsIn(int32 City, int32 Side) const
{
	return EyeConquest::Garrison(this, City, Side);
}

FVector AEyeWar::ArrivalDir(int32 City, int32 Side) const
{
	// la direzione della citta' piu' vicina della stessa parte, sullo stesso pianeta; se no una a caso (fissa)
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City)) { return FVector::ForwardVector; }
	const FCityInfo& CI = L->Cities[City];
	float Best = 1e30f;
	FVector Dir = FVector::ZeroVector;
	for (int32 c : L->PlanetCities[CI.Planet])
	{
		if (c == City) { continue; }
		int32 N[Sides];
		CityShares(this, c, N);
		if (N[Side] == 0) { continue; }
		const float D = FVector::Dist2D(L->Cities[c].Center(), CI.Center());
		if (D < Best) { Best = D; Dir = (L->Cities[c].Center() - CI.Center()).GetSafeNormal2D(); }
	}
	if (Dir.IsNearlyZero())
	{
		const float A = Hash01(CI.City.Seed * 17u + Side * 31u) * 2.f * PI;
		Dir = FVector(FMath::Cos(A), FMath::Sin(A), 0.f);
	}
	return Dir;
}

void AEyeWar::Announce(const FString& Msg, const FVector& Where, float MaxDist)
{
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	if (AEyeNetState* NS = AEyeNetState::Get(this); NS && EyeNet::IsNet(this) && MaxDist <= 0.f)
	{
		NS->Multicast_Feed(Msg, nullptr, nullptr);
		return;
	}
	// da solo (o solo a chi e' vicino): il messaggio sullo schermo
	if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this))
	{
		if (MaxDist <= 0.f || FVector::Dist2D(Me->GetActorLocation(), Where) < MaxDist) { Me->ShowMessage(Msg, 4.f, false); }
	}
}

// ----------------------------------------------------------------------
// Il salvataggio (chi ospita): la guerra continua alla prossima partita
// ----------------------------------------------------------------------
void AEyeWar::Save() const
{
	const FEyeNetConquest* SP = StateOf(this);
	if (!SP || SP->Owners.Num() == 0) { return; }
	FEyeNetConquest S = *SP;
	FBufferArchive Ar;
	int32 V = SaveVersion;
	int32 NP = S.Owners.Num(), NG = S.Garrison.Num();
	Ar << V << NP << NG;
	Ar << S.Owners << S.Garrison << S.Reserve << S.Order << S.Clock << S.Winner;
	int32 NO = S.Offensives.Num();
	Ar << NO;
	for (FEyeNetOffensive& O : S.Offensives) { Ar << O.Faction << O.City << O.Troops << O.Arrive << O.bOrdered; }
	FFileHelper::SaveArrayToFile(Ar, *SavePath());
}

bool AEyeWar::Load(FEyeNetConquest& S) const
{
	const FLayout* L = EyeConquest::Get(this);
	TArray<uint8> Data;
	if (!L || !FFileHelper::LoadFileToArray(Data, *SavePath())) { return false; }
	FMemoryReader Ar(Data);
	int32 V = 0, NP = 0, NG = 0;
	Ar << V << NP << NG;
	if (V != SaveVersion || NP != L->Points.Num() || NG != L->Cities.Num() * Sides) { return false; }
	FEyeNetConquest N;
	Ar << N.Owners << N.Garrison << N.Reserve << N.Order << N.Clock << N.Winner;
	int32 NO = 0;
	Ar << NO;
	for (int32 i = 0; i < NO && !Ar.IsError(); ++i)
	{
		FEyeNetOffensive O;
		Ar << O.Faction << O.City << O.Troops << O.Arrive << O.bOrdered;
		N.Offensives.Add(O);
	}
	if (Ar.IsError() || N.Owners.Num() != NP || N.Reserve.Num() != 3 || N.Order.Num() != 3) { return false; }
	S = N;
	UE_LOG(LogTemp, Display, TEXT("EyeWar: guerra caricata (orologio %.0f s)"), S.Clock);
	return true;
}

// ----------------------------------------------------------------------
// Per lo schermo
// ----------------------------------------------------------------------
bool AEyeWar::GetHud(const FVector& At, FEyeWarHud& Out) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return false; }
	const int32 C = CityAt(this, At, 0.f);
	if (C < 0) { return false; }
	const FCityInfo& CI = L->Cities[C];
	Out = FEyeWarHud();
	Out.City = C;
	Out.Name = CI.Name;
	Out.Planet = Planet(CI.Planet).Name;
	Out.Owner = CityOwner(this, C);
	Out.Governor = CityGovernor(this, C);
	for (int32 s = 0; s < Sides; ++s) { Out.Troops[s] = EyeConquest::Garrison(this, C, s); }
	if (const AEyeHorde* H = AEyeHorde::Get(this)) { H->AliveIn(C, Out.Alive); }
	int32 Present = 0;
	for (int32 s = 0; s < Sides; ++s) { Present += Out.Troops[s] > 0 ? 1 : 0; }
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		FEyeWarHudPoint HP;
		HP.Letter = Pt.Letter;
		HP.Name = Pt.Name;
		HP.Kind = Pt.Kind;
		HP.Owner = PointOwner(this, p);
		HP.Top = Pt.FlagTop();
		HP.Dist = FVector::Dist(Pt.Feet(), At);
		if (const FEyeNetFront* F = EyeConquest::Front(this, p))
		{
			HP.Capper = F->Capper;
			HP.Progress = F->Progress / 100.f;
			HP.Count[0] = F->Count0; HP.Count[1] = F->Count1; HP.Count[2] = F->Count2; HP.Count[3] = F->Count3;
		}
		Out.Points.Add(HP);
	}
	Out.bBattle = Present >= 2 || Out.Owner < 0;
	// (Claude di Simo) la battaglia a tempo della citta' intera
	if (const AEyeNetState* RNS = AEyeNetState::Get(this))
	{
		for (const FEyeNetCityRound& R : RNS->Conquest.Rounds)
		{
			if (R.City != C) { continue; }
			Out.bRound = true;
			Out.RoundLeft = R.Left;
			for (int32 s = 0; s < Sides; ++s) { Out.Score[s] = R.GetScore(s); }
			Out.RoundWinner = R.Winner < Sides ? R.Winner : 3;
		}
	}
	if (const AEyeNetState* NS = AEyeNetState::Get(this))
	{
		float Soonest = 1e9f;
		for (const FEyeNetOffensive& O : NS->Conquest.Offensives)
		{
			if (O.City != C) { continue; }
			const float In = O.Arrive - NS->Conquest.Clock;
			if (In < Soonest) { Soonest = In; Out.NextFaction = O.Faction; Out.NextIn = FMath::Max(0.f, In); Out.NextTroops = O.Troops; }
		}
	}
	return true;
}

// ----------------------------------------------------------------------
// Compatibilita': le vecchie basi sono i forti delle citta'
// ----------------------------------------------------------------------
FVector AEyeWar::FlagTop(const FPlace& B)
{
	return FVector((B.Center.X + 0.5f) * VS, (B.Center.Y + 0.5f) * VS, (B.Ground + 18.f) * VS);
}

FVector AEyeWar::BaseFeet(const FPlace& B)
{
	return FVector((B.Center.X + 0.5f) * VS, (B.Center.Y + 0.5f) * VS, B.Ground * VS + 2.f);
}

int32 AEyeWar::OwnerOf(const FPlace& B) const
{
	if (const FLayout* L = EyeConquest::Get(this))
	{
		for (int32 p = 0; p < L->Points.Num(); ++p) { if (L->Points[p].Kind == EPointKind::Fort && L->Points[p].Center == B.Center) { return PointOwner(this, p); } }
	}
	return B.Faction;
}

void AEyeWar::BasesNear(const FVector& At, float Radius, TArray<FPlace>& Out) const
{
	Out.Reset();
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W) { return; }
	for (const FPoint& Pt : L->Points)
	{
		if (Pt.Kind != EPointKind::Fort || FVector::Dist2D(Pt.Feet(), At) > Radius) { continue; }
		const FIntPoint Cell = FGenerator::WarCellOf(Pt.Center.X, Pt.Center.Y);
		FPlace P;
		if (W->GetGen().WarBaseInCell(Cell.X, Cell.Y, P)) { Out.Add(P); }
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

int32 AEyeWar::DebugLaunchLegion(const FVector& Near)
{
	FEyeNetConquest* S = StateOf(this);
	const int32 C = CityAt(this, Near, 200000.f);
	if (!S || C < 0 || S->Owners.Num() == 0) { return 0; }
	const int32 Holder = CityGovernor(this, C);
	const int32 F = Holder == 0 ? 1 : 0;
	S->Reserve[F] += 240;
	Launch(*S, F, C, 240, true);
	S->Offensives.Last().Arrive = S->Clock;
	Arrivals(*S);
	return 240;
}

// ----------------------------------------------------------------------
// Su tutti i computer: le bandiere dei punti
// ----------------------------------------------------------------------
void AEyeWar::UpdateFlags(float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !Me) { return; }
	FlagTimer -= Dt;
	if (FlagTimer <= 0.f)
	{
		FlagTimer = 1.f;
		const FVector At = Me->GetActorLocation();
		const int32 Pl = PlanetAtWorld(At.X);
		TSet<int32> Keep;
		if (L->PlanetCities.IsValidIndex(Pl))
		{
			for (int32 c : L->PlanetCities[Pl])
			{
				const FCityInfo& CI = L->Cities[c];
				if (FVector::Dist2D(CI.Center(), At) > CI.BattleRadius() + 150000.f) { continue; }
				for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
				{
					Keep.Add(p);
					if (Flags.Contains(p)) { continue; }
					auto Make = [this](const TCHAR* Shape, bool bShadow)
					{
						UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
						M->SetupAttachment(RootComponent);
						M->SetStaticMesh(EyeAssets::Shape(Shape));
						M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
						M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						M->SetAbsolute(true, true, true);
						M->SetCastShadow(bShadow);
						M->RegisterComponent();
						return M;
					};
					FFlag F;
					F.Pole = Make(TEXT("Cylinder"), true);
					F.Cloth = Make(TEXT("Cube"), true);
					F.Base = Make(TEXT("Cylinder"), false);
					const FPoint& Pt = L->Points[p];
					const FVector Feet = Pt.Feet(), Top = Pt.FlagTop();
					const float H = Top.Z - Feet.Z;
					F.Pole->SetWorldLocation((Feet + Top) * 0.5f);
					F.Pole->SetWorldScale3D(FVector(0.22f, 0.22f, H / 100.f));
					F.Pole->SetCustomPrimitiveDataVector4(0, FVector4(0.2f, 0.2f, 0.22f, 0.f));
					F.Pole->SetCustomPrimitiveDataFloat(5, 0.9f);
					// la zona della bandiera: un disco basso sul suolo (in citta' le strade sono piatte)
					const float ZR = Pt.ZoneRadius();
					F.Base->SetWorldLocation(Feet + FVector(0.f, 0.f, 4.f));
					F.Base->SetWorldScale3D(FVector(ZR / 50.f * 0.35f, ZR / 50.f * 0.35f, 0.06f));
					Flags.Add(p, F);
				}
			}
		}
		for (auto It = Flags.CreateIterator(); It; ++It)
		{
			if (Keep.Contains(It.Key())) { continue; }
			for (UStaticMeshComponent* M : { It.Value().Pole, It.Value().Cloth, It.Value().Base }) { if (M) { M->DestroyComponent(); } }
			It.RemoveCurrent();
		}
	}
	// i colori di chi tiene; la bandiera scende mentre la conquistano; il disco a terra dei punti contesi lampeggia
	float ViewYaw = 0.f;
	FVector View = Me->GetActorLocation();
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
	{
		ViewYaw = PC->PlayerCameraManager->GetCameraRotation().Yaw;
		View = PC->PlayerCameraManager->GetCameraLocation();
	}
	for (TPair<int32, FFlag>& Pair : Flags)
	{
		const FPoint& Pt = L->Points[Pair.Key];
		const FFlag& F = Pair.Value;
		const int32 Holder = PointOwner(this, Pair.Key);
		const FLinearColor C = SideColor(Holder);
		const FEyeNetFront* Fr = EyeConquest::Front(this, Pair.Key);
		const float Down = Fr ? Fr->Progress / 100.f : 0.f;
		const bool bContest = Fr && Fr->Capper >= 0;
		const FVector Top = Pt.FlagTop();
		const float H = Top.Z - Pt.Feet().Z;
		const float Big = Pt.Kind == EPointKind::Government ? 1.6f : 1.f;
		const float Wave = FMath::Sin(Time * 3.f + Pt.Center.X) * 10.f;
		const float Yaw = ViewYaw + 90.f + Wave;
		const FVector At = Top - FVector(0.f, 0.f, 120.f * Big + Down * (H - 300.f));
		F.Cloth->SetWorldLocationAndRotation(At + FRotator(0.f, Yaw, 0.f).Vector() * 190.f * Big, FRotator(0.f, Yaw, 0.f));
		F.Cloth->SetWorldScale3D(FVector(3.6f * Big, 0.12f, 2.2f * Big));
		F.Cloth->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.5f));
		F.Cloth->SetCustomPrimitiveDataFloat(4, 0.9f);
		const FLinearColor BC = bContest ? FMath::Lerp(C, SideColor(Fr->Capper), Down) : C;
		F.Base->SetCustomPrimitiveDataVector4(0, FVector4(BC.R, BC.G, BC.B, bContest ? 1.5f + FMath::Sin(Time * 6.f) : 0.6f));
	}
}

// ----------------------------------------------------------------------
// Su tutti i computer: le notizie della guerra
// ----------------------------------------------------------------------
void AEyeWar::UpdateNews(AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!L || !NS || !Me || NS->Conquest.Owners.Num() != L->Points.Num()) { return; }
	const TArray<uint8>& O = NS->Conquest.Owners;
	if (!bNewsPrimed || LastOwners.Num() != O.Num())
	{
		bNewsPrimed = true;
		LastOwners = O;
		LastCityOwner.SetNum(L->Cities.Num());
		for (int32 c = 0; c < L->Cities.Num(); ++c) { LastCityOwner[c] = CityOwner(this, c); }
		LastPlanetOwner.SetNum(SystemCount);
		for (int32 p = 0; p < SystemCount; ++p) { LastPlanetOwner[p] = PlanetOwner(this, p); }
		return;
	}
	const int32 Mine = Me->GetFaction();
	const FVector At = Me->GetActorLocation();
	bool bChanged = false;
	for (int32 p = 0; p < O.Num(); ++p)
	{
		if (O[p] == LastOwners[p]) { continue; }
		bChanged = true;
		const FPoint& Pt = L->Points[p];
		const FCityInfo& CI = L->Cities[Pt.City];
		if (FVector::Dist2D(Pt.Feet(), At) < CI.BattleRadius() + 30000.f)
		{
			FString Msg;
			if (O[p] == Mine) { Msg = FString::Printf(TEXT("%s (%c) CONQUISTATO!"), *Pt.Name, Pt.Letter); }
			else if (LastOwners[p] == Mine) { Msg = FString::Printf(TEXT("%s (%c) PERSO: L'HANNO PRESO I %s"), *Pt.Name, Pt.Letter, SideName(O[p])); }
			else { Msg = FString::Printf(TEXT("%s (%c) PASSA AI %s"), *Pt.Name, Pt.Letter, SideName(O[p])); }
			Me->ShowMessage(Msg, 4.f, true);
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(O[p] == Mine ? TEXT("bell") : TEXT("ship_horn"), Pt.FlagTop(), 1.f, O[p] == Mine ? 1.1f : 0.8f, 30000.f); }
		}
		LastOwners[p] = O[p];
	}
	if (!bChanged) { return; }
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		const int32 Now = CityOwner(this, c);
		if (Now == LastCityOwner[c]) { continue; }
		const int32 Was = LastCityOwner[c];
		LastCityOwner[c] = Now;
		if (Now < 0) { continue; }
		const FCityInfo& CI = L->Cities[c];
		FString Msg;
		if (Now == Mine) { Msg = FString::Printf(TEXT("%s (%s) E' VOSTRA: IL GOVERNO E LE ARMATE SONO DEI %s"), *CI.Name, *Planet(CI.Planet).Name, SideName(Now)); }
		else if (Was == Mine) { Msg = FString::Printf(TEXT("%s (%s) E' CADUTA IN MANO AI %s"), *CI.Name, *Planet(CI.Planet).Name, SideName(Now)); }
		else { Msg = FString::Printf(TEXT("%s (%s) ORA E' DEI %s"), *CI.Name, *Planet(CI.Planet).Name, SideName(Now)); }
		Me->ShowMessage(Msg, 5.f, true);
	}
	for (int32 p = 0; p < SystemCount; ++p)
	{
		const int32 Now = PlanetOwner(this, p);
		if (Now == LastPlanetOwner[p]) { continue; }
		LastPlanetOwner[p] = Now;
		if (Now < 0 || Now > 2) { continue; }
		Me->ShowMessage(FString::Printf(TEXT("IL PIANETA %s E' DEI %s!"), *Planet(p).Name, SideName(Now)), 6.f, true);
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("ship_horn"), At, 1.f, 0.6f, 100000.f); }
	}
}

// ----------------------------------------------------------------------
// (Claude di Simo) LA CITTA' INTERA E' LA ZONA DA CONQUISTARE: la battaglia a tempo
//  - parte quando in citta' ci sono due parti (o una che non la tiene);
//  - ogni secondo: punti per chi c'e' (soldati in citta', i giocatori contano tre), punti di difesa a chi la governa;
//    ogni caduto da' punti alle altre parti (OnUnitLost);
//  - dopo 10 minuti chi ha piu' punti prende TUTTI i punti della citta'; poi un minuto di pausa.
// ----------------------------------------------------------------------
void AEyeWar::LiveRound(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !L->Cities.IsValidIndex(City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	int32 C[Sides] = { 0, 0, 0, 0 };
	H->CountAt(CI.Center(), CI.Radius(), C);
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (const AEyeSurvivor* P : All)
	{
		if (!P || P->IsDead()) { continue; }
		if (FVector::Dist2D(P->GetActorLocation(), CI.Center()) < CI.Radius()) { C[FMath::Clamp((int32)P->GetFaction(), 0, 2)] += 3; }
	}
	const int32 Gov = CityGovernor(this, City);
	int32 Present = 0, Lone = -1;
	for (int32 s = 0; s < Sides; ++s) { if (C[s] > 0) { ++Present; Lone = s; } }
	FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; });
	if (!R)
	{
		if (Present >= 2 || (Present == 1 && Lone != Gov))
		{
			R = &S.Rounds.AddDefaulted_GetRef();
			R->City = (int16)City;
			R->Left = FParse::Param(FCommandLine::Get(), TEXT("EyeRoundTest")) ? 25.f : 600.f;   // prova: 25 s
			Announce(FString::Printf(TEXT("COMINCIA LA BATTAGLIA PER %s: 10 MINUTI, CHI FA PIU' PUNTI SI PRENDE LA CITTA'"), *CI.Name), CI.Center(), CI.BattleRadius() + 100000.f);
		}
		return;
	}
	if (R->Left <= 0.f)
	{
		R->Left -= Dt;   // la pausa dopo la battaglia
		return;
	}
	R->Left -= Dt;
	for (int32 s = 0; s < Sides; ++s) { R->Score(s) += FMath::Min(C[s], 60); }
	if (Gov >= 0 && Gov < Sides && C[Gov] > 0) { R->Score(Gov) += 10; }   // chi la tiene e la difende
	if (R->Left > 0.f) { return; }
	int32 Best = Gov >= 0 && Gov < Sides ? Gov : 0;
	for (int32 s = 0; s < Sides; ++s) { if (R->GetScore(s) > R->GetScore(Best)) { Best = s; } }
	R->Winner = (uint8)Best;
	R->Left = -0.01f;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (S.Owners[p] != Best) { SetPointOwner(S, p, Best); } }
	Announce(FString::Printf(TEXT("FINE DELLA BATTAGLIA: %s E' DEI %s (%d PUNTI)"), *CI.Name, SideName(Best), R->GetScore(Best)), CI.Center(), CI.BattleRadius() + 200000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeWar: battaglia a tempo finita a %s, vincono i %s (%d / %d / %d / %d)"), *CI.Name, SideName(Best), R->Score0, R->Score1, R->Score2, R->Score3);
}
