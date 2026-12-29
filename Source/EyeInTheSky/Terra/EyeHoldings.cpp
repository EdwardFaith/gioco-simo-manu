// EYE IN THE SKY - (Claude di Manu) QUELLO CHE UNA FAZIONE POSSIEDE, e cosa ci guadagna in battaglia (regole di Manu, 29 dicembre 2026, nota 299).
//
//  - IL NUCLEO ce l'hanno solo le fazioni: le capitali e le citta' che conquistano. Una citta' dei predoni ha solo le caserme.
//  - Preso il palazzo la citta' cambia padrone e ci nasce il SUO nucleo: cresce da solo in tre minuti, con gli operai di meno (AEyeWar::CoreTick).
//  - I PUNTI COMANDO, la riserva e la grandezza dei rinforzi vengono da pianeti, citta' e punti del fronte: piu' ne hai nel sistema solare,
//    piu' gente puoi chiamare. In guerra infinita i punti arrivano ogni dieci minuti a ogni giocatore (in campagna crescono piano piano).
//    Rotto il nucleo della capitale (un'incursione), ne arriva la meta'.
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWar.h"

using namespace EyeConquest;

bool EyeConquest::HasCore(const UObject* Ctx, int32 City)
{
	const int32 Gov = CityGovernor(Ctx, City);
	return Gov >= 0 && Gov < Neutral;
}

// ----------------------------------------------------------------------
// I conti (tutti i computer: vengono da Conquest.Owners, che e' uguale per tutti)
// ----------------------------------------------------------------------
int32 EyeConquest::FHoldings::PerMinute() const
{
	const int32 N = 40 + 12 * Planets + 3 * Cities + 4 * Front;
	return bRaided ? N / 2 : N;
}
int32 EyeConquest::FHoldings::Grant() const
{
	const int32 N = 100 + 30 * Planets + 8 * Cities + 10 * Front;
	return bRaided ? N / 2 : N;
}
int32 EyeConquest::FHoldings::MaxPoints(bool bFrontline) const
{
	// in guerra infinita si possono mettere da parte due consegne: per il secondo incrociatore bisogna risparmiare
	return bFrontline ? 2 * (100 + 30 * Planets + 8 * Cities + 10 * Front) : FMath::Clamp(70 + 10 * Planets + 3 * Cities, 90, 300);
}
int32 EyeConquest::FHoldings::Squads() const { return FMath::Clamp(2 + Planets / 3, 2, 5); }
int32 EyeConquest::FHoldings::Tanks() const { return FMath::Clamp(2 + Planets / 4, 2, 5); }
int32 EyeConquest::FHoldings::MaxReserve() const { return 150 + 50 * Planets + 10 * Cities; }
int32 EyeConquest::FHoldings::ReserveGrow() const { return 6 + 2 * Planets + Cities / 2; }

EyeConquest::FHoldings EyeConquest::Holdings(const UObject* Ctx, int32 Side, bool bFresh)
{
	static FHoldings Kept[3];
	static TWeakObjectPtr<const UWorld> Of;
	static double At[3] = { -1.0, -1.0, -1.0 };
	const FLayout* L = Get(Ctx);
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!L || !W || Side < 0 || Side > 2) { return FHoldings(); }
	if (Of.Get() != W) { Of = W; At[0] = At[1] = At[2] = -1.0; }
	const double Now = W->GetTimeSeconds();
	if (!bFresh && At[Side] >= 0.0 && Now - At[Side] < 0.5) { return Kept[Side]; }
	FHoldings H;
	for (const TArray<int32>& Of1 : L->PlanetCities)
	{
		int32 Mine = 0;
		for (int32 c : Of1) { Mine += CityGovernor(Ctx, c) == Side ? 1 : 0; }
		H.Cities += Mine;
		H.Planets += Mine > 0 && Mine == Of1.Num() ? 1 : 0;
	}
	if (const EyeFrontline::FGraph* G = EyeFrontline::Graph(Ctx))
	{
		for (int32 i = 0; i < G->Num; ++i) { H.Front += PointOwner(Ctx, G->First + i) == Side && EyeFrontline::Linked(Ctx, G->First + i, Side) ? 1 : 0; }
	}
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		// la capitale (come AEyeWar::HomeCity)
		const FCityInfo& CI = L->Cities[c];
		if (CI.StartOwner != Side || !L->PlanetCities.IsValidIndex(CI.Planet) || L->PlanetCities[CI.Planet].Num() == 0 || L->PlanetCities[CI.Planet][0] != c) { continue; }
		H.bRaided = CityGovernor(Ctx, c) == Side && CoreHP(Ctx, c) == 0;
		break;
	}
	Kept[Side] = H;
	At[Side] = Now;
	return H;
}

float EyeConquest::NextGrant(const UObject* Ctx)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	return N ? GrantEvery - FMath::Fmod(FMath::Max(0.f, (float)N->Conquest.Clock), GrantEvery) : GrantEvery;
}

// ----------------------------------------------------------------------
// Il nucleo di chi ha appena preso la citta' (chi ospita)
// ----------------------------------------------------------------------
void AEyeWar::NewCore(FEyeNetConquest& S, int32 City, int32 Side)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !S.Cores.IsValidIndex(City) || Side < 0 || Side > 2) { return; }
	S.Cores[City] = 101;   // si vede il cantiere; lo fa crescere CoreTick
	CoreHPF.Remove(City);
	const FCityInfo& CI = L->Cities[City];
	Announce(FString::Printf(TEXT("%s E' DEI %s: COSTRUISCONO IL LORO NUCLEO, POI SI ALZA LO SCUDO"), *CI.Name, SideName(Side)), CI.Center(), CI.BattleRadius() + 60000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeNucleo: %s passa ai %s, il nucleo nuovo e' in costruzione"), *CI.Name, SideName(Side));
}

/** Una volta al secondo, in guerra infinita: i nuclei dove non si combatte si rifanno da soli in cinque minuti (se non c'e' un nemico li'). */
void AEyeWar::CoresRest(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who)
{
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeStrategiaTest"));
	static int32 Beat = 0;
	if (++Beat % (bTest ? 1 : 3) != 0) { return; }
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.Cores.Num() != L->Cities.Num()) { return; }
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		if (S.Cores[c] == 100 || Live.Contains(c) || !HasCore(this, c)) { continue; }
		const int32 Own = CityGovernor(this, c);
		const FVector At = L->Cities[c].CoreFeet();
		bool bFoe = false;
		for (const AEyeSurvivor* P : Who) { bFoe |= P && !P->IsDead() && (int32)P->GetFaction() != Own && FVector::Dist2D(P->GetActorLocation(), At) < 6000.f; }
		if (bFoe) { continue; }
		uint8& G = S.Cores[c];
		const int32 Step = bTest ? 8 : 1;
		const bool bWas = G == 0 || G > 100;
		if (bWas) { const int32 N = (G == 0 ? 100 : (int32)G) + Step; G = (uint8)(N >= 200 ? 100 : N); }
		else { G = (uint8)FMath::Min(100, G + Step); }
		CoreHPF.Remove(c);
		if (bWas && G == 100)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeNucleo: %s dei %s ha di nuovo il nucleo"), *L->Cities[c].Name, SideName(Own));
			if (c == HomeCity(Own)) { Announce(FString::Printf(TEXT("I %s HANNO RIFATTO IL NUCLEO DELLA CAPITALE: PUNTI COMANDO DI NUOVO PIENI"), SideName(Own))); }
		}
	}
}

// ----------------------------------------------------------------------
// Il palazzo: quando si puo' prendere
// ----------------------------------------------------------------------
EyeFrontline::EGate EyeFrontline::PalaceGate(const UObject* Ctx, int32 Side, int32& Have, int32& Need, int32 City)
{
	Have = Need = 0;
	const FGraph* G = City >= 0 ? GraphOf(Ctx, City) : Graph(Ctx);
	if (!G || Side < 0 || Side > 2) { return GateOpen; }
	for (int32 i = 1; i < G->Num; ++i) { Have += PointOwner(Ctx, G->First + i) == Side ? 1 : 0; }
	Need = FMath::DivideAndRoundUp(G->Num - 1, 3);
	const int32 Gov = PointOwner(Ctx, G->First);
	const FEyeNetFrontline* S = State(Ctx);
	if (Gov == Side || (S && S->City == G->City && Finale(Ctx))) { return GateOpen; }   // nel gran finale il palazzo e' aperto a tutti
	if (CityShield(Ctx, G->City)) { return GateCore; }
	return Have < Need ? GateBarracks : GateOpen;
}
