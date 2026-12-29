// EYE IN THE SKY - (Claude di Manu) LA CONQUISTA, rifatta attorno a quattro regole scelte da Manu:
//
//  1. I TURNI, stile Risiko. Ogni 3 minuti comincia un turno: ogni fazione riceve ARMATE (piu' punti = piu' armate, un
//     pianeta intero vale di piu') e RISORSE DI GUERRA. Le armate si mettono sulla mappa (M), nelle proprie citta'; poi si
//     attacca UNA citta' confinante, con le truppe delle citta' accanto. Dove non c'e' nessuno decidono i DADI.
//  2. I BONUS. Ogni citta' da' qualcosa a chi la tiene (fabbrica di carri, hangar, radar, ospedale, miniera, cannone);
//     un pianeta intero da' un POTERE.
//  3. L'ASSEDIO A FASI (dove ci sono i giocatori): generatori, scudo della citta', caserme, bandiera.
//  4. I RIFORNIMENTI. Una citta' tagliata fuori dalla propria capitale non riceve rinforzi, perde gli scudi e uomini.
//
// Lo stato (AEyeNetState::Conquest) lo decide chi ospita; le domande (namespace EyeConquest) valgono su tutti i computer.
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyePrizes.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeAncients.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr int32 MaxGoods = 9999;
	constexpr int32 MaxWalls = 3;
	/** Quanti uomini restano sempre in una citta' da cui parte un attacco. */
	constexpr int32 KeepHome = 60;
	/** Quanto dura un assedio, e quanto si guadagna a ogni fase (secondi). */
	constexpr float SiegeTime = 480.f, PhaseTime = 150.f;

	const FEyeNetConquest* StateIn(const UObject* Ctx)
	{
		const AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S && S->Conquest.Owners.Num() > 0 ? &S->Conquest : nullptr;
	}

	/** Le citta' accanto: strade e ponti orbitali. */
	TArray<int32> Beside(const FCityInfo& CI)
	{
		TArray<int32> Out = CI.Roads;
		for (int32 o : CI.Sky) { Out.AddUnique(o); }
		return Out;
	}

	bool IsPalace(const FCityInfo& CI, int32 Point) { return Point == CI.FirstPoint; }
}

// ----------------------------------------------------------------------
// Le domande: bonus, poteri, rifornimenti, fasi dell'assedio
// ----------------------------------------------------------------------
const TCHAR* EyeConquest::BonusName(EBonus B)
{
	switch (B)
	{
	case EBonus::Capital: return TEXT("QUARTIER GENERALE");
	case EBonus::Factory: return TEXT("FABBRICA DI CARRI");
	case EBonus::Hangar: return TEXT("HANGAR");
	case EBonus::Radar: return TEXT("RADAR");
	case EBonus::Hospital: return TEXT("OSPEDALE");
	case EBonus::Mine: return TEXT("MINIERA");
	case EBonus::Cannon: return TEXT("CANNONE");
	default: return TEXT("");
	}
}

const TCHAR* EyeConquest::BonusText(EBonus B)
{
	switch (B)
	{
	case EBonus::Capital: return TEXT("DA QUI PARTONO I RIFORNIMENTI");
	case EBonus::Factory: return TEXT("CARRI A META' PREZZO E UNO IN PIU'");
	case EBonus::Hangar: return TEXT("CANNONIERE E INCROCIATORE A META' PREZZO, INCROCIATORE PIU' SPESSO");
	case EBonus::Radar: return TEXT("VEDI QUANTI SONO I NEMICI IN ARRIVO");
	case EBonus::Hospital: return TEXT("PARTE DEI CADUTI TORNA A COMBATTERE");
	case EBonus::Mine: return TEXT("PIU' RISORSE A OGNI TURNO");
	case EBonus::Cannon: return TEXT("A OGNI TURNO SPARA SU UNA CITTA' NEMICA ACCANTO");
	default: return TEXT("");
	}
}

const TCHAR* EyeConquest::PowerName(int32 Power)
{
	switch (Power)
	{
	case Levy: return TEXT("LEVA DI MASSA: META' ARMATE IN PIU'");
	case Shields: return TEXT("SCUDI ETERNI: I GENERATORI SI RIACCENDONO A OGNI TURNO");
	case Fleet: return TEXT("GRANDE FLOTTA: UN ATTACCO IN PIU' E VIAGGI PIU' CORTI");
	default: return TEXT("TESORO: RISORSE DOPPIE");
	}
}

void EyeConquest::AssignBonuses(FLayout& L)
{
	// a giro, con un passo diverso per ogni pianeta: i pianeti-casa hanno tutti un po' di tutto
	constexpr int32 First = (int32)EBonus::Factory, Kinds = (int32)EBonus::Cannon - First + 1;
	for (int32 Pl = 0; Pl < L.PlanetCities.Num(); ++Pl)
	{
		int32 k = Pl * 2;
		for (int32 c : L.PlanetCities[Pl])
		{
			FCityInfo& CI = L.Cities[c];
			CI.Bonus = CI.City.Capital < 3 ? EBonus::Capital : (EBonus)(First + (k++ % Kinds));
		}
	}
}

bool EyeConquest::HasBonus(const UObject* Ctx, int32 Side, EBonus B)
{
	const FEyeNetConquest* S = StateIn(Ctx);
	return S && S->Perks.IsValidIndex(Side) && (S->Perks[Side] & (1 << (int32)B)) != 0;
}

bool EyeConquest::HasPower(const UObject* Ctx, int32 Side, int32 Power)
{
	const FEyeNetConquest* S = StateIn(Ctx);
	return S && S->Perks.IsValidIndex(Side) && (S->Perks[Side] & (1 << (16 + Power))) != 0;
}

bool EyeConquest::IsCut(const UObject* Ctx, int32 City)
{
	const FEyeNetConquest* S = StateIn(Ctx);
	return S && S->Cut.IsValidIndex(City) && S->Cut[City] != 0;
}

int32 EyeConquest::WallsOf(const UObject* Ctx, int32 City)
{
	const FEyeNetConquest* S = StateIn(Ctx);
	return S && S->Walls.IsValidIndex(City) ? (int32)S->Walls[City] : 0;
}

int32 EyeConquest::GoodsOf(const UObject* Ctx, int32 Side)
{
	const FEyeNetConquest* S = StateIn(Ctx);
	return S && S->Goods.IsValidIndex(Side) ? S->Goods[Side] : 0;
}

// L'ASSEDIO (Claude di Manu): le caserme si prendono UNA PER VOLTA. Lo scudo ferma i colpi da fuori, a piedi si passa: si
// entra nel rettangolo e la si conquista, poi si puo' radere al suolo. Presa meta' delle caserme, tocca al palazzo. Preso il palazzo, la citta' intera e' di chi attacca.
namespace
{
	/** Quante caserme (senza il palazzo) deve prendere chi attacca, e quante chi governa non ha gia' piu'. */
	int32 HalfOfCity(const UObject* Ctx, const FCityInfo& CI, int32& Lost)
	{
		const int32 Gov = PointOwner(Ctx, CI.FirstPoint);
		int32 N = 0;
		Lost = 0;
		for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints; ++p) { ++N; Lost += PointOwner(Ctx, p) != Gov ? 1 : 0; }
		return FMath::DivideAndRoundUp(N, 2);
	}
}

bool EyeConquest::CanTake(const UObject* Ctx, int32 Point, int32 Side)
{
	const FLayout* L = Get(Ctx);
	if (!L || !L->Points.IsValidIndex(Point)) { return false; }
	const FCityInfo& CI = L->Cities[L->Points[Point].City];
	if (EyeFrontline::On(Ctx)) { return EyeFrontline::CanTake(Ctx, Point, Side); }   // (Claude di Simo) solo i punti collegati
	if (!IsPalace(CI, Point)) { return true; }
	int32 Done = 0, Total = 0;
	return Siege(Ctx, L->Points[Point].City, Side, Done, Total) == 3;
}

bool EyeConquest::IsShielded(const UObject* Ctx, int32 Point)
{
	const FLayout* L = Get(Ctx);
	if (!L || !L->Points.IsValidIndex(Point) || BarracksHP(Ctx, Point) <= 0) { return false; }
	return !IsCut(Ctx, L->Points[Point].City) && ShieldHP(Ctx, Point) > 0;   // accerchiata: niente corrente agli scudi
}

int32 EyeConquest::Siege(const UObject* Ctx, int32 City, int32 Side, int32& Done, int32& Total)
{
	Done = Total = 0;
	const FLayout* L = Get(Ctx);
	if (const EyeFrontline::FGraph* FG = EyeFrontline::On(Ctx) ? EyeFrontline::GraphOf(Ctx, City) : nullptr)
	{
		// (Claude di Simo) la Conquista: un punto collegato alla volta, il palazzo e' un punto come gli altri
		if (City != FG->City) { return 0; }
		Total = FG->Num;
		for (int32 i = 0; i < FG->Num; ++i) { Done += PointOwner(Ctx, FG->First + i) == Side ? 1 : 0; }
		return Done < Total ? 1 : 0;
	}
	if (!L || !L->Cities.IsValidIndex(City) || CityGovernor(Ctx, City) == Side) { return 0; }
	const FCityInfo& CI = L->Cities[City];
	int32 Lost = 0;
	Total = HalfOfCity(Ctx, CI, Lost);
	// (Claude di Manu) prima di tutto il nucleo: finche' vive lo scudo tiene fuori navi e mezzi, e il palazzo non cade
	if (CityShield(Ctx, City)) { Total = 100; Done = 100 - CoreHP(Ctx, City); return 1; }
	for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints; ++p) { Done += PointOwner(Ctx, p) == Side ? 1 : 0; }
	if (Done < Total) { return 2; }
	Done = Total;
	return 3;
}

bool EyeConquest::IsSiegeTarget(const UObject* Ctx, int32 City, int32 Side, int32 Point)
{
	const FLayout* L = Get(Ctx);
	if (!L || !L->Points.IsValidIndex(Point) || PointOwner(Ctx, Point) == Side) { return false; }
	if (EyeFrontline::On(Ctx)) { return EyeFrontline::CanTake(Ctx, Point, Side); }
	const bool bPalace = L->Points[Point].Kind == EPointKind::Government;
	int32 Done = 0, Total = 0;
	const int32 Ph = Siege(Ctx, City, Side, Done, Total);
	return Ph == 1 || Ph == 2 ? !bPalace : (Ph > 2 && bPalace);
}

const TCHAR* EyeConquest::PhaseName(int32 Phase)
{
	switch (Phase)
	{
	case 1: return TEXT("NUCLEO");
	case 2: return TEXT("CASERME");
	case 3: return TEXT("PALAZZO");
	default: return TEXT("");
	}
}

// ----------------------------------------------------------------------
// I rifornimenti: chi e' collegato alla capitale (o, persa quella, al gruppo di citta' piu' grande)
// ----------------------------------------------------------------------
float AEyeWar::TurnLength()
{
	static const float Len = []() { float T = 180.f; FParse::Value(FCommandLine::Get(), TEXT("EyeTurno="), T); return FMath::Max(10.f, T); }();
	return Len;
}

void AEyeWar::UpdateSupply(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	const int32 NC = L->Cities.Num();
	S.Cut.SetNumZeroed(NC);
	S.Walls.SetNumZeroed(NC);
	S.Goods.SetNumZeroed(3);
	S.Attacks.SetNumZeroed(3);
	S.Perks.SetNumZeroed(3);
	TArray<uint8> Cut;
	Cut.SetNumZeroed(NC);
	for (int32 F = 0; F < 3; ++F)
	{
		// i gruppi di citta' collegate
		TArray<int32> Group;
		Group.Init(-1, NC);
		TArray<int32> Size;
		int32 Main = -1;
		for (int32 c = 0; c < NC; ++c)
		{
			if (Group[c] >= 0 || !IsFriendly(this, c, F)) { continue; }
			const int32 G = Size.Add(0);
			TArray<int32> Open = { c };
			Group[c] = G;
			while (Open.Num() > 0)
			{
				const int32 At = Open.Pop();
				Size[G] += L->Cities[At].NumPoints;
				if (L->Cities[At].City.Capital == F) { Main = G; }
				for (int32 o : Beside(L->Cities[At])) { if (Group[o] < 0 && IsFriendly(this, o, F)) { Group[o] = G; Open.Add(o); } }
			}
		}
		if (Main < 0) { for (int32 g = 0; g < Size.Num(); ++g) { if (Main < 0 || Size[g] > Size[Main]) { Main = g; } } }
		int32 Perks = 0;
		for (int32 c = 0; c < NC; ++c)
		{
			if (Group[c] < 0) { continue; }
			if (Group[c] != Main) { Cut[c] = 1; continue; }
			Perks |= 1 << (int32)L->Cities[c].Bonus;
		}
		for (int32 Pl = 0; Pl < SystemCount; ++Pl) { if (Pl != HomePlanet(F) && PlanetOwner(this, Pl) == F) { Perks |= 1 << (16 + PlanetPower(Pl)); } }
		S.Perks[F] = Perks | EyeMoons::PerksOf(this, F) | EyePrizes::PerksOf(this, F) | EyeAncients::PerksOf(this, F);   // (Claude di Simo) e i bonus delle lune e degli obiettivi dei pianeti
	}
	for (int32 c = 0; c < NC; ++c)
	{
		if (Cut[c] && !S.Cut[c]) { Announce(FString::Printf(TEXT("%s DEI %s E' ACCERCHIATA: SENZA RINFORZI E SENZA SCUDI"), *L->Cities[c].Name, SideName(CityGovernor(this, c)))); }
	}
	S.Cut = Cut;
}

// ----------------------------------------------------------------------
// Il turno
// ----------------------------------------------------------------------
int32 AEyeWar::ArmiesPerTurn(const FEyeNetConquest& S, int32 F) const
{
	int32 N = 150 + PointsOf(S, F) * 7;
	for (int32 Pl = 0; Pl < SystemCount; ++Pl) { N += PlanetOwner(this, Pl) == F ? 100 : 0; }
	N += EyePosts::ArmiesOf(S, F);   // gli avamposti
	N += EyePrizes::ArmiesOf(this, F);
	N += EyeMoons::ArmiesOf(this, F);   // (Claude di Simo) le lune
	return HasPower(this, F, Levy) ? N * 3 / 2 : N;
}

int32 AEyeWar::GoodsPerTurn(const FEyeNetConquest& S, int32 F) const
{
	const FLayout* L = EyeConquest::Get(this);
	int32 N = 30 + PointsOf(S, F) * 3;
	for (int32 c = 0; L && c < L->Cities.Num(); ++c) { N += L->Cities[c].Bonus == EBonus::Mine && IsFriendly(this, c, F) && !IsCut(this, c) ? 40 : 0; }
	N += EyeMoons::GoodsOf(this, F) + EyePrizes::GoodsOf(this, F);
	return HasPower(this, F, Treasure) ? N * 2 : N;
}

int32 AEyeWar::MaxAttacks(int32 F) const { return HasPower(this, F, Fleet) ? 2 : 1; }

void AEyeWar::UpdateTurn(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.Winner != 255) { return; }
	UpdateSupply(S);
	if (S.Turn > 0 && S.Clock < S.TurnEnd && S.TurnEnd - S.Clock <= TurnLength() + 1.f) { return; }
	++S.Turn;
	S.TurnEnd = S.Clock + TurnLength();
	FString News = FString::Printf(TEXT("TURNO %d"), S.Turn);
	for (int32 F = 0; F < 3; ++F)
	{
		const int32 Men = ArmiesPerTurn(S, F), Stuff = GoodsPerTurn(S, F);
		S.Reserve[F] = FMath::Min(S.Reserve[F] + Men, 5000);
		S.Goods[F] = FMath::Min(S.Goods[F] + Stuff, MaxGoods);
		S.Attacks[F] = 0;
		News += FString::Printf(TEXT("   %s +%d ARMATE"), SideName(F), Men);
	}
	Announce(News);
	UE_LOG(LogTemp, Display, TEXT("EyeRisiko: %s; risorse %d / %d / %d"), *News, S.Goods[0], S.Goods[1], S.Goods[2]);
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		const int32 Gov = CityGovernor(this, c);
		uint16& Men = S.Garrison[c * Sides + Gov];
		if (S.Cut[c]) { Men = (uint16)(Men * 85 / 100); continue; }   // accerchiata: a ogni turno si perde un uomo su sette
		if (Gov > 2) { continue; }
		const FCityInfo& CI = L->Cities[c];
		if (HasPower(this, Gov, Shields))
		{
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (S.Owners[p] == Gov && S.Barracks[p] > 0 && !Live.Contains(c)) { S.Generators[p] = 100; GenHPF.Remove(p); } }
		}
		if (CI.Bonus == EBonus::Cannon) { FireCannon(S, c, Gov); }
	}
	AiMoons(S);   // (Claude di Simo) i nemici e le lune
	FireTowers(S);   // e quelli delle torri conquistate (Terra/EyePosts.cpp)
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	PrizeTurn(S, All);   // (Claude di Simo) quello che danno gli obiettivi dei pianeti
	for (int32 F = 0; F < 3; ++F)
	{
		// se c'e' un giocatore, le armate le mette lui (UpdateTurnAi le mette alla fine, se se ne dimentica)
		const bool bHuman = All.ContainsByPredicate([F](const AEyeSurvivor* P) { return P && P->GetFaction() == F; });
		if (!bHuman) { PlaceArmies(S, F); }
	}
}

int32 AEyeWar::MyBreaks = 0;

void AEyeWar::AddGoods(AEyeSurvivor* By, int32 N)
{
	AEyeNetState* NS = AEyeNetState::Get(By);
	if (!By || !NS || N == 0) { return; }
	const int32 F = By->GetFaction();
	if (!NS->Conquest.Goods.IsValidIndex(F)) { return; }
	// subito anche qui (su chi e' entrato: poi arriva il conto vero di chi ospita)
	int32& G = NS->Conquest.Goods[F];
	G = FMath::Clamp(G + N, 0, MaxGoods);
	if (AEyeTerraController* PC = EyeNet::IsClient(By) ? EyeNet::LocalController(By) : nullptr) { PC->Server_General(EyeGeneral::Stock, By->GetActorLocation(), By->GetActorLocation(), N, (uint8)F); }
}

void AEyeWar::SendPostHire(AEyeSurvivor* Me)
{
	const FVector At = Me->GetActorLocation();
	if (AEyeTerraController* PC = EyeNet::IsClient(Me) ? EyeNet::LocalController(Me) : nullptr) { PC->Server_General(EyeGeneral::Hire, At, At, 0, (uint8)Me->GetFaction()); return; }
	if (AEyeNetState* NS = AEyeNetState::Get(this)) { HirePost(NS->Conquest, At, Me->GetFaction()); }
}

void AEyeWar::FireCannon(FEyeNetConquest& S, int32 City, int32 F)
{
	const FLayout* L = EyeConquest::Get(this);
	int32 To = -1, Most = 0;
	for (int32 o : L->Cities[City].Roads)
	{
		const int32 G = CityGovernor(this, o);
		if (G != F && S.Garrison[o * Sides + G] > Most) { Most = S.Garrison[o * Sides + G]; To = o; }
	}
	if (To < 0) { return; }
	const int32 G = CityGovernor(this, To);
	S.Garrison[To * Sides + G] = (uint16)(Most * 90 / 100);
	const FCityInfo& CI = L->Cities[To];
	for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		if (S.Owners[p] != G || S.Generators[p] == 0 || S.Generators[p] > 100) { continue; }
		DropShield(S, p, F, TEXT("IL CANNONE COLPISCE"));
		break;
	}
	Announce(FString::Printf(TEXT("IL CANNONE DI %s COLPISCE %s"), *L->Cities[City].Name, *CI.Name), CI.Center(), CI.BattleRadius() + 200000.f);
}

// ----------------------------------------------------------------------
// Mettere le armate, attaccare, fortificare
// ----------------------------------------------------------------------
int32 AEyeWar::Threat(const FEyeNetConquest& S, int32 City, int32 F) const
{
	const FLayout* L = EyeConquest::Get(this);
	int32 T = 0;
	for (int32 o : Beside(L->Cities[City]))
	{
		if (IsFriendly(this, o, F)) { continue; }
		for (int32 s = 0; s < 3; ++s) { T += s != F ? S.Garrison[o * Sides + s] : 0; }
		T += S.Garrison[o * Sides + Neutral] / 3;   // i predoni attaccano poco
	}
	for (int32 s = 0; s < Sides; ++s) { T += s != F ? S.Garrison[City * Sides + s] * 2 : 0; }
	return T;
}

void AEyeWar::PlaceArmies(FEyeNetConquest& S, int32 F)
{
	const FLayout* L = EyeConquest::Get(this);
	// due terzi alle citta' di confine, dove la minaccia supera di piu' la guarnigione; il resto e' riserva
	int32 Left = S.Reserve[F] * 2 / 3;
	TMap<int32, int32> Need;
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		if (!IsFriendly(this, c, F) || S.Cut[c]) { continue; }
		if (const int32 T = Threat(S, c, F)) { Need.Add(c, T - S.Garrison[c * Sides + F]); }
	}
	while (Left >= 40 && Need.Num() > 0)
	{
		int32 Best = -1;
		for (const TPair<int32, int32>& It : Need) { if (Best < 0 || It.Value > Need[Best]) { Best = It.Key; } }
		Place(S, F, Best, 40);
		Need[Best] -= 40;
		Left -= 40;
	}
	// e le mura dove serve di piu'
	int32 Front = -1;
	for (const TPair<int32, int32>& It : Need) { if (S.Walls[It.Key] < MaxWalls && (Front < 0 || It.Value > Need[Front])) { Front = It.Key; } }
	if (Front >= 0 && S.Goods[F] > 250) { BuildWalls(S, F, Front); }
}

int32 AEyeWar::Place(FEyeNetConquest& S, int32 F, int32 City, int32 Men)
{
	if (!S.Reserve.IsValidIndex(F) || !S.Cut.IsValidIndex(City) || !IsFriendly(this, City, F) || S.Cut[City]) { return 0; }
	Men = FMath::Min(Men, S.Reserve[F]);
	if (Men <= 0) { return 0; }
	S.Reserve[F] -= Men;
	uint16& G = S.Garrison[City * Sides + F];
	G = (uint16)FMath::Min(65000, (int32)G + Men);
	return Men;
}

int32 AEyeWar::WallsPrice(int32 Level) { return 60 * (Level + 1); }

bool AEyeWar::BuildWalls(FEyeNetConquest& S, int32 F, int32 City)
{
	if (!S.Walls.IsValidIndex(City) || !IsFriendly(this, City, F) || S.Cut[City] || S.Walls[City] >= MaxWalls || S.Goods[F] < WallsPrice(S.Walls[City])) { return false; }
	S.Goods[F] -= WallsPrice(S.Walls[City]);
	++S.Walls[City];
	return true;
}

bool AEyeWar::BuildGuns(FEyeNetConquest& S, int32 F, int32 City)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !IsFriendly(this, City, F) || S.Cut[City] || S.Goods[F] < GunsPrice) { return false; }
	const FCityInfo& CI = L->Cities[City];
	int32 Fixed = 0;
	if (S.Cores.IsValidIndex(City) && S.Cores[City] != 100 && !Live.Contains(City)) { S.Cores[City] = 100; CoreHPF.Remove(City); ++Fixed; }   // (Claude di Manu) il nucleo: solo dove non si combatte
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		if (S.Owners[p] != F || S.Barracks[p] == 0) { continue; }
		if (EyeConquest::HasFlak(*L, p) && S.Flaks[p] < 100) { S.Flaks[p] = 100; FlakHPF.Remove(p); ++Fixed; }
		if (S.Generators[p] != 100) { S.Generators[p] = 100; GenHPF.Remove(p); ++Fixed; }
	}
	if (Fixed == 0) { return false; }
	S.Goods[F] -= GunsPrice;
	return true;
}

int32 AEyeWar::CanMuster(const FEyeNetConquest& S, int32 F, int32 City) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City)) { return 0; }
	int32 N = 0;
	for (int32 o : Beside(L->Cities[City])) { if (IsFriendly(this, o, F)) { N += FMath::Max(0, S.Garrison[o * Sides + F] - KeepHome); } }
	return FMath::Min(N, 800);
}

bool AEyeWar::Attack(FEyeNetConquest& S, int32 F, int32 City, bool bOrdered)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !S.Attacks.IsValidIndex(F) || S.Attacks[F] >= MaxAttacks(F) || !InCorridor(this, City, F)) { return false; }
	// partono dalle citta' accanto (prima dalla piu' piena); se non bastano, dalla riserva
	int32 Want = CanMuster(S, F, City), Men = 0;
	while (Men < Want)
	{
		int32 From = -1;
		for (int32 o : Beside(L->Cities[City]))
		{
			if (IsFriendly(this, o, F) && S.Garrison[o * Sides + F] > KeepHome && (From < 0 || S.Garrison[o * Sides + F] > S.Garrison[From * Sides + F])) { From = o; }
		}
		if (From < 0) { break; }
		const int32 Take = FMath::Min3(40, Want - Men, S.Garrison[From * Sides + F] - KeepHome);
		S.Garrison[From * Sides + F] = (uint16)(S.Garrison[From * Sides + F] - Take);
		Men += Take;
	}
	const int32 Extra = Men < 200 ? FMath::Min(200 - Men, S.Reserve[F] / 2) : 0;
	const int32 Help = EyePosts::HelpFor(S, F, City);   // gli avamposti della zona ci mettono i loro
	S.Reserve[F] += Men + Help;
	if (Men + Extra + Help < 40 || !Launch(S, F, City, Men + Extra + Help, bOrdered)) { S.Reserve[F] -= Help; return false; }
	FEyeNetOffensive& O = S.Offensives.Last();
	if (HasPower(this, F, Fleet)) { O.Arrive = S.Clock + (O.Arrive - S.Clock) * 0.5f; }
	++S.Attacks[F];
	return true;
}

/** Le fazioni del computer, e quella del giocatore quando il turno sta per finire. */
void AEyeWar::UpdateTurnAi(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.Winner != 255 || S.Attacks.Num() != 3) { return; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	const float Gone = 1.f - (S.TurnEnd - S.Clock) / TurnLength();
	for (int32 F = 0; F < 3; ++F)
	{
		// l'ordine dei generali (i giocatori, dalla mappa): ha la precedenza
		if (S.Order.IsValidIndex(F) && S.Order[F] >= 0)
		{
			const int32 C = S.Order[F];
			if (CityOwner(this, C) == F || !InCorridor(this, C, F) || Attack(S, F, C, true)) { S.Order[F] = -1; }
			continue;
		}
		const bool bHuman = All.ContainsByPredicate([F](const AEyeSurvivor* P) { return P && P->GetFaction() == F; });
		if (S.Attacks[F] >= MaxAttacks(F) || Gone < (bHuman ? 0.75f : 0.12f + F * 0.18f)) { continue; }
		if (bHuman) { PlaceArmies(S, F); }
		const int32 T = PickTarget(S, F);
		if (T < 0 || !Attack(S, F, T, false)) { S.Attacks[F] = 255; }   // questo turno si passa
	}
}

// ----------------------------------------------------------------------
// I dadi: le battaglie dove non c'e' nessuno
// ----------------------------------------------------------------------
// Una citta' passa di mano TUTTA INTERA, come un territorio del Risiko (mai meta' a testa)
void AEyeWar::TakeCity(FEyeNetConquest& S, int32 City, int32 Side)
{
	const FLayout* L = EyeConquest::Get(this);
	const FCityInfo& CI = L->Cities[City];
	const int32 Was = CityGovernor(this, City);
	const bool bFought = Live.Contains(City);   // dove si combatte davvero lo scudo del nuovo padrone lo rialzano gli operai
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (S.Owners[p] != Side) { SetPointOwner(S, p, Side); if (bFought) { DropShield(S, p, Side, nullptr); } } }
	if (Was != Side)
	{
		if (S.Cores.IsValidIndex(City)) { S.Cores[City] = 100; CoreHPF.Remove(City); if (bFought) { NewCore(S, City, Side); } }   // dove si e' combattuto il nucleo nuovo lo costruisce chi l'ha presa
		S.Garrison[City * Sides + Was] = 0;
		if (S.Walls.IsValidIndex(City)) { S.Walls[City] = 0; }
		if (Side < 3 && S.Goods.IsValidIndex(Side)) { S.Goods[Side] = FMath::Min(S.Goods[Side] + 60, MaxGoods); }
	}
}

namespace
{
	// i dadi del Risiko: tre a chi attacca, due a chi difende (meno, se si e' in pochi); a parita' vince chi difende.
	// Le mura: un punto sul dado piu' alto (livello 1), su tutti e due (2), e un dado in piu' (3).
	// (contati, su 100) chi attacca 300 difensori vince: con 300 uomini 71 senza mura, 15 mura 1, 1 mura 2; con 600: 96 mura 1,
	// 55 mura 2, 10 mura 3; con 1200: 80 mura 3. L'ospedale: 300 contro 300, da 71 a 88 se ce l'ha chi attacca, a 49 se chi difende.
	int32 OneRoll(int32& Att, int32& Def, int32 Wall, bool bHospA, bool bHospD, uint8 A[3], uint8 D[3], int32& Na, int32& Nd)
	{
		const int32 Unit = FMath::Max(4, (Att + Def) / 40);
		Na = FMath::Clamp(Att / Unit, 1, 3);
		Nd = FMath::Clamp(Def / Unit, 1, Wall >= 3 ? 3 : 2);
		auto Throw = [](uint8* Out, int32 N)
		{
			for (int32 i = 0; i < N; ++i)
			{
				uint8 V = (uint8)FMath::RandRange(1, 6);
				int32 k = i;
				for (; k > 0 && Out[k - 1] < V; --k) { Out[k] = Out[k - 1]; }   // dal piu' alto
				Out[k] = V;
			}
		};
		Throw(A, Na);
		Throw(D, Nd);
		int32 LostA = 0, LostD = 0;
		for (int32 i = 0; i < FMath::Min(Na, Nd); ++i) { if (A[i] > D[i] + (i < FMath::Min(Wall, 2) ? 1 : 0)) { ++LostD; } else { ++LostA; } }
		Att = FMath::Max(0, Att - LostA * Unit * (bHospA ? 9 : 10) / 10);
		Def = FMath::Max(0, Def - LostD * Unit * (bHospD ? 9 : 10) / 10);
		return Unit;
	}
}

int32 AEyeWar::AttackOdds(const FEyeNetConquest& S, int32 F, int32 City, int32 Men) const
{
	const int32 Gov = CityGovernor(this, City);
	const int32 Start = Garrison(this, City, Gov);
	if (Men <= 0) { return 0; }
	if (Start <= 0) { return 100; }
	const int32 Wall = S.Walls.IsValidIndex(City) ? S.Walls[City] : 0;
	const bool bHa = HasBonus(this, F, EBonus::Hospital), bHd = HasBonus(this, Gov, EBonus::Hospital);
	int32 Won = 0;
	for (int32 k = 0; k < 200; ++k)
	{
		int32 A = Men, D = Start, Na = 0, Nd = 0;
		uint8 Da[3], Dd[3];
		for (int32 g = 0; g < 500 && A > 0 && D > 0; ++g) { OneRoll(A, D, Wall, bHa, bHd, Da, Dd, Na, Nd); }
		Won += D == 0 ? 1 : 0;
	}
	return Won / 2;
}

void AEyeWar::RollDice(FEyeNetConquest& S, int32 City, int32 T[4])
{
	const int32 Gov = CityGovernor(this, City);
	int32 Def = T[Gov] > 0 ? Gov : -1, Att = -1;
	for (int32 s = 0; s < Sides; ++s) { if (s != Def && T[s] > 0 && (Att < 0 || T[s] > T[Att])) { Att = s; } }
	if (Att < 0) { return; }
	if (Def < 0) { for (int32 s = 0; s < Sides; ++s) { if (s != Att && T[s] > 0 && (Def < 0 || T[s] > T[Def])) { Def = s; } } }
	if (Def < 0) { return; }
	const int32 Wall = Def == Gov && S.Walls.IsValidIndex(City) ? S.Walls[City] : 0;
	FEyeNetDice D;
	D.City = (int16)City;
	D.Att = (uint8)Att;
	D.Def = (uint8)Def;
	uint8 A[3], B[3];
	int32 Na = 0, Nd = 0;
	const int32 Unit = OneRoll(T[Att], T[Def], Wall, HasBonus(this, Att, EBonus::Hospital), HasBonus(this, Def, EBonus::Hospital), A, B, Na, Nd);
	D.A.Append(A, Na);
	D.D.Append(B, Nd);
	// chi altro c'e' ci rimette comunque
	for (int32 s = 0; s < Sides; ++s) { if (s != Att && s != Def && T[s] > 0) { T[s] = FMath::Max(0, T[s] - Unit); } }
	S.Dice.RemoveAll([City](const FEyeNetDice& X) { return X.City == City; });
	if (S.Dice.Num() >= 8) { S.Dice.RemoveAt(0); }
	S.Dice.Add(D);
}

// ----------------------------------------------------------------------
// L'ASSEDIO A FASI: le battaglie dove ci sono i giocatori
// ----------------------------------------------------------------------
void AEyeWar::LiveRound(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !L->Cities.IsValidIndex(City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	const float Near = CI.BattleRadius() + 100000.f;
	// chi c'e': i giocatori contano come tre soldati
	auto Count = [&](const FVector& At, float R, int32 C[4])
	{
		for (int32 s = 0; s < Sides; ++s) { C[s] = 0; }
		H->CountAt(At, R, C);
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (const AEyeSurvivor* P : All) { if (P && !P->IsDead() && FVector::Dist2D(P->GetActorLocation(), At) < R) { C[FMath::Clamp((int32)P->GetFaction(), 0, 2)] += 3; } }
	};
	int32 C[Sides];
	Count(CI.Center(), CI.Radius(), C);
	const int32 Gov = CityGovernor(this, City);
	int32 Strong = -1;
	for (int32 s = 0; s < Sides; ++s) { if (s != Gov && C[s] > 0 && (Strong < 0 || C[s] > C[Strong])) { Strong = s; } }
	FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; });
	if (!R)
	{
		if (Strong < 0) { return; }
		// un assedio vuole un giocatore o almeno dieci uomini: due sbandati in citta' non sono una battaglia
		bool bPlayer = false;
		TArray<AEyeSurvivor*> Who;
		EyeNet::Survivors(this, Who);
		for (const AEyeSurvivor* P : Who) { bPlayer |= P && !P->IsDead() && P->GetFaction() == Strong && FVector::Dist2D(P->GetActorLocation(), CI.Center()) < CI.Radius(); }
		if (!bPlayer && C[Strong] + S.Garrison[City * Sides + Strong] < 10) { return; }
		R = &S.Rounds.AddDefaulted_GetRef();
		R->City = (int16)City;
		R->Left = SiegeTime;
		R->Attacker = (uint8)Strong;
		R->Phase = 0;
		Announce(FString::Printf(TEXT("I %s ASSEDIANO %s"), SideName(Strong), *CI.Name), CI.Center(), Near);
	}
	R->Left -= Dt;
	if (R->Winner != 255) { return; }   // la pausa dopo l'assedio
	const int32 A = R->Attacker;
	auto Finish = [&](int32 Winner, const FString& Msg)
	{
		R->Winner = (uint8)Winner;
		R->Left = -0.01f;
		Announce(Msg, CI.Center(), CI.BattleRadius() + 200000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeRisiko: assedio di %s finito alla fase %d: %s"), *CI.Name, R->Phase, *Msg);
	};
	if (Gov == A) { Finish(A, FString::Printf(TEXT("%s E' DEI %s: %s"), *CI.Name, SideName(A), BonusName(CI.Bonus))); return; }
	if (C[A] == 0 && S.Garrison[City * Sides + A] == 0)
	{
		if (Strong >= 0) { R->Attacker = (uint8)Strong; return; }
		Finish(Gov, FString::Printf(TEXT("ASSEDIO RESPINTO: %s RESTA AI %s"), *CI.Name, SideName(Gov)));
		return;
	}
	if (R->Left <= 0.f)
	{
		uint16& Men = S.Garrison[City * Sides + A];
		Men /= 2;
		Finish(Gov, FString::Printf(TEXT("TEMPO SCADUTO: %s RESISTE, I %s PERDONO META' DEGLI UOMINI"), *CI.Name, SideName(A)));
		return;
	}
	int32 Done = 0, Total = 0;
	const int32 Now = Siege(this, City, A, Done, Total);
	// quanto hanno gia' preso del palazzo (lo schermo)
	const FEyeNetFront* PF = EyeConquest::Front(this, CI.FirstPoint);
	R->Flag = Now == 3 && PF && PF->Capper == A ? PF->Progress : 0;
	if (Now > R->Phase)
	{
		// ogni fase cambia la battaglia: piu' tempo e uomini freschi a chi attacca, e un altro bersaglio per tutti
		static const TCHAR* Do[] = { TEXT(""), TEXT("ROMPETE IL NUCLEO SUL BORDO DELLA CITTA': CADE LO SCUDO ED ENTRANO NAVI E MEZZI"),
			TEXT("LO SCUDO DELLA CITTA' E' GIU': ENTRATE E PRENDETE LE CASERME, UNA PER VOLTA"), TEXT("META' DELLE CASERME E' PRESA: ENTRATE NEL PALAZZO E PRENDETELO") };
		if (R->Phase > 0)
		{
			R->Left += PhaseTime;
			if (A < 3 && S.Reserve.IsValidIndex(A))
			{
				const int32 Men = FMath::Min(24, S.Reserve[A]);
				S.Reserve[A] -= Men;
				S.Garrison[City * Sides + A] = (uint16)FMath::Min(65000, (int32)S.Garrison[City * Sides + A] + Men);
				Waves.FindOrAdd(City * Sides + A) += Men;
			}
		}
		Announce(Do[FMath::Clamp(Now, 0, 3)], CI.Center(), Near);
		UE_LOG(LogTemp, Display, TEXT("EyeRisiko: %s, i %s passano alla fase %d"), *CI.Name, SideName(A), Now);
	}
	R->Phase = (uint8)Now;   // (si puo' anche tornare indietro: una caserma ripresa dai difensori)
}
