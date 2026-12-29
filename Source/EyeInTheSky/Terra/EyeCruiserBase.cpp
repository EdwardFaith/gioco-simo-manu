// EYE IN THE SKY - (Claude di Manu) LA CASA BASE E' UN INCROCIATORE A TERRA (regole di Manu, 29 dicembre 2026, nota 301).
//
//  - Arrivi su un pianeta: con la ruota degli ordini chiami l'incrociatore e scegli dove atterra, lontano dalla contraerea nemica.
//  - A terra e' la CASA BASE PROVVISORIA: davanti alla prua c'e' il campo. Li' si rinasce, da li' escono uomini e mezzi, da li' parte il
//    corridoio delle tre trincee verso la citta' piu' vicina (Terra/EyeFrontTrench.cpp), e da li' si assediano le caserme.
//  - Al massimo DUE per fazione su ogni pianeta. Il primo costa poco, il secondo molti punti comando: bisogna averli messi da parte.
//  - Al fronte il primo e' gratis: se nessuno sceglie il posto scende da solo. Le fazioni senza giocatori fanno lo stesso.
//  - Si puo' abbattere: chi lo perde non ha piu' la casa base finche' non ne arriva un altro.
//  - Sui pianeti fuori dal fronte chi prende il palazzo prende tutto il pianeta.
// Decide chi ospita (AEyeWar::BasesTick); lo stato e' FEyeNetConquest::Bases, uguale per tutti: ogni computer da li' ricava dove sta lo scafo
// (AEyeSkyWar::PrepareBases, BasePose). Il corpo della nave e i pezzi sono quelli di Simo (Terra/EyeSkyWar, Terra/EyeCruiserParts).
#include "Terra/EyeFrontline.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	/** Fra la prua e il campo; le distanze dal bordo della citta' (uu); quanto deve stare lontano dalla contraerea e dagli altri. */
	constexpr float ProwGap = 4500.f;
	constexpr double NearRim = 15000.0, StartRim = 17500.0, FarRim = 60000.0;
	constexpr float FlakSafe = 32000.f, RivalAngle = 45.f, TwinDist = 40000.f;
	constexpr float DownWait = 120.f, LostWait = 600.f;
	constexpr int32 LandMen = 60;

	/** Le prove partono con le case base gia' a terra. */
	bool Quick()
	{
		static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeConquistaTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeStrategiaTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeGuidaTest"));
		return b;
	}

	struct FBasesLocal
	{
		TWeakObjectPtr<UWorld> World;
		int32 Round = -1;
		float AutoAt[3] = { -1.f, -1.f, -1.f };
		TMap<int32, TWeakObjectPtr<AEyeVehicle>> Cars;   // i mezzi parcheggiati al campo: (citta' * 2 + quale) * 8 + fazione * 2 + tipo
		TMap<int32, float> CarAt;
	};
	FBasesLocal& Here0(const UObject* Ctx)
	{
		static FBasesLocal D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FBasesLocal(); D.World = Ctx->GetWorld(); }
		return D;
	}

	double GroundAt(const AEyeVoxelWorld* W, const FVector& P)
	{
		return W->GetGen().SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * (double)VoxelSize;
	}
	/** Quanto puo' essere in pendenza il campo (uu fra il punto piu' basso e il piu' alto, su 30 m). Chi scende da solo, se non trova di meglio, si accontenta. */
	constexpr double FlatEnough = 600.0;
	double GSteep = FlatEnough;
	double Rough(const AEyeVoxelWorld* W, const FVector& P)
	{
		double Lo = 1e30, Hi = -1e30;
		for (int32 q = 0; q < 9; ++q) { const double Z = GroundAt(W, P + FVector((q % 3 - 1) * 1500.0, (q / 3 - 1) * 1500.0, 0.0)); Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z); }
		return Hi - Lo;
	}
	bool Wet(const AEyeVoxelWorld* W, const FVector& P) { return GroundAt(W, P) <= (WaterLevel + 1) * (double)VoxelSize; }
}

// ----------------------------------------------------------------------
// Le domande (tutti i computer)
// ----------------------------------------------------------------------
int32 EyeFrontline::CityFor(const UObject* Ctx, const FVector& At)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	if (!N || !L || N->Frontline.City < 0) { return -1; }
	const int32 Pl = PlanetAtWorld(At.X), Front = N->Frontline.City;
	int32 Best = -1;
	double Bd = 1e30;
	auto Try = [&](int32 c)
	{
		if (!L->Cities.IsValidIndex(c) || L->Cities[c].Planet != Pl) { return; }
		const double D = FVector::Dist2D(L->Cities[c].Center(), At) - L->Cities[c].Radius();
		if (D < Bd) { Bd = D; Best = c; }
	};
	Try(Front);
	for (const FEyeNetBase& B : N->Conquest.Bases) { Try(B.City); }
	return Best >= 0 ? Best : Front;
}

int32 EyeFrontline::Here(const AEyeSurvivor* P) { return P ? CityFor(P, P->GetActorLocation()) : -1; }

const FEyeNetBase* EyeFrontline::BaseIn(const UObject* Ctx, int32 City, int32 Side, int32 Which, bool bDown)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!N || City < 0) { return nullptr; }
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		for (const FEyeNetBase& B : N->Conquest.Bases)
		{
			if (B.City != City || B.Side != Side || B.Slot != Slot || (B.State == 2 && !bDown)) { continue; }
			if (Which-- == 0) { return &B; }
		}
	}
	return nullptr;
}

bool EyeFrontline::BaseUp(const UObject* Ctx, int32 City, int32 Side)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!N) { return false; }
	for (const FEyeNetBase& B : N->Conquest.Bases) { if (B.City == City && B.Side == Side && B.State == 1) { return true; } }
	return false;
}

int32 EyeFrontline::NextSlot(const UObject* Ctx, int32 Planet, int32 Side)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	bool bHas[2] = { false, false };
	if (N && L) { for (const FEyeNetBase& B : N->Conquest.Bases) { if (B.Side == Side && B.State != 2 && L->Cities.IsValidIndex(B.City) && L->Cities[B.City].Planet == Planet) { bHas[FMath::Min<int32>(B.Slot, 1)] = true; } } }
	return !bHas[0] ? 0 : (!bHas[1] ? 1 : -1);
}

float EyeFrontline::CruiserCost(const UObject* Ctx, int32 Planet, int32 Side)
{
	if (NextSlot(Ctx, Planet, Side) != 0) { return SecondCost; }
	// il primo del fronte lo manda la fazione: e' gratis, si sceglie solo dove
	const FEyeNetFrontline* S = State(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	if (S && L && L->Cities.IsValidIndex(S->City) && L->Cities[S->City].Planet == Planet && !BaseIn(Ctx, S->City, Side, 0, true)) { return 0.f; }
	return FirstCost;
}

float EyeFrontline::AutoIn(const UObject* Ctx, int32 Side)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!N || Side < 0 || Side > 2 || N->Frontline.City < 0 || BaseIn(Ctx, N->Frontline.City, Side)) { return -1.f; }
	return FMath::Max(0.f, (Side == 0 ? N->Frontline.Land0 : (Side == 1 ? N->Frontline.Land1 : N->Frontline.Land2)) - N->Conquest.Clock);
}

bool EyeFrontline::LandingSpot(const UObject* Ctx, int32 Side, const FVector& Want, int32& City, FVector& At, FString* Why)
{
	City = -1;
	At = Want;
	auto No = [Why](const FString& T) { if (Why) { *Why = T; } return false; };
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	const int32 Pl = PlanetAtWorld(Want.X);
	if (!N || !L || !W || Side < 0 || Side > 2 || !L->PlanetCities.IsValidIndex(Pl) || N->Frontline.City < 0) { return No(TEXT("QUI L'INCROCIATORE NON PUO' SCENDERE")); }
	double Bd = 1e30;
	for (int32 c : L->PlanetCities[Pl]) { const double D = FVector::Dist2D(L->Cities[c].Center(), Want) - L->Cities[c].Radius(); if (D < Bd) { Bd = D; City = c; } }
	if (City < 0) { return No(TEXT("SU QUESTO PIANETA NON C'E' NESSUNA CITTA' DA PRENDERE")); }
	const FCityInfo& CI = L->Cities[City];
	const double Rim = Bd - 1000.0;
	At.Z = GroundAt(W, Want) + 4.0;
	if (CI.StartOwner != Neutral && CityGovernor(Ctx, City) == Side) { return No(FString::Printf(TEXT("%s E' GIA' VOSTRA: L'INCROCIATORE SERVE DOVE C'E' DA CONQUISTARE"), *CI.Name)); }
	if (City != N->Frontline.City && CityGovernor(Ctx, City) == Side) { return No(FString::Printf(TEXT("%s E' GIA' VOSTRA: L'INCROCIATORE SERVE DOVE C'E' DA CONQUISTARE"), *CI.Name)); }
	if (Rim < NearRim) { return No(FString::Printf(TEXT("TROPPO VICINO A %s: ALMENO %d METRI DALLE CASE"), *CI.Name, FMath::RoundToInt(NearRim / 100.0))); }
	if (Rim > FarRim) { return No(FString::Printf(TEXT("TROPPO LONTANO: AVVICINATI A %s (MANCANO %d METRI)"), *CI.Name, FMath::CeilToInt((Rim - FarRim) / 100.0))); }
	const FVector Out = (Want - CI.Center()).GetSafeNormal2D();
	if (Wet(W, At) || Wet(W, At + Out * (ProwGap + 30000.0))) { return No(TEXT("QUI C'E' L'ACQUA: SCEGLI LA TERRA ASCIUTTA")); }
	if (Rough(W, At) > GSteep) { return No(TEXT("QUI E' TROPPO RIPIDO: SCEGLI UN POSTO IN PIANO")); }
	for (int32 c : L->PlanetCities[Pl])
	{
		for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p)
		{
			const int32 Own = PointOwner(Ctx, p);
			if (Own < 0 || Own > 2 || Own == Side || !HasFlak(*L, p) || FlakHP(Ctx, p) <= 0) { continue; }
			const double D = FVector::Dist2D(L->Points[p].BarracksFeet(), At);
			if (D < FlakSafe) { return No(FString::Printf(TEXT("TROPPO VICINO ALLA CONTRAEREA: ANCORA %d METRI PIU' LONTANO"), FMath::CeilToInt((FlakSafe - D) / 100.0))); }
		}
	}
	const float A = FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X));
	for (const FEyeNetBase& B : N->Conquest.Bases)
	{
		if (B.State >= 2 || !L->Cities.IsValidIndex(B.City) || L->Cities[B.City].Planet != Pl) { continue; }   // (abbattuto, o in volo)
		if (B.Side == Side) { if (FVector::Dist2D(B.At, At) < TwinDist) { return No(TEXT("QUI C'E' GIA' IL VOSTRO PRIMO INCROCIATORE: PIU' LONTANO")); } continue; }
		const FVector To = (FVector(B.At) - CI.Center()).GetSafeNormal2D();
		const bool bClose = B.City == City && FMath::Abs(FMath::FindDeltaAngleDegrees(A, (float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)))) < RivalAngle;
		if (bClose || FVector::Dist2D(B.At, At) < 30000.0) { return No(FString::Printf(TEXT("TROPPO VICINO ALL'INCROCIATORE DEI %s: UN ALTRO LATO DELLA CITTA'"), SideName(B.Side))); }
	}
	return true;
}

bool EyeFrontline::CampOf(const AEyeSurvivor* P, int32 Pick, int32& City, FVector& At, float& Yaw, bool& bUp)
{
	const int32 F = P ? (int32)P->GetFaction() : 3;
	const FLayout* L = P ? EyeConquest::Get(P) : nullptr;
	const FEyeNetFrontline* S = P ? State(P) : nullptr;
	if (!L || !S || F > 2) { return false; }
	auto Set = [&](const FEyeNetBase& B) { City = B.City; At = B.At; Yaw = (L->Cities[City].Center() - At).Rotation().Yaw; bUp = B.State == 1; return true; };
	if (Pick != -1)
	{
		const int32 Id = BaseCode - Pick;
		for (const FEyeNetBase& B : AEyeNetState::Get(P)->Conquest.Bases) { if (B.Side == F && B.City * 2 + B.Slot == Id) { return Set(B); } }
		return false;
	}
	const int32 At0 = Here(P);
	for (int32 k = 0; k < 2; ++k) { if (const FEyeNetBase* B = BaseIn(P, At0, F, k); B && B->State == 1) { return Set(*B); } }
	// non e' ancora sceso: la zona di sbarco del fronte
	const FGraph* G = Graph(P);
	if (!G) { return false; }
	City = S->City;
	At = G->Camp[F];
	Yaw = G->CampYaw[F];
	bUp = BaseUp(P, City, F);
	return true;
}

AEyeVehicle* EyeFrontline::CarOf(const AEyeSurvivor* P, int32 Pick)
{
	const int32 F = P ? (int32)P->GetFaction() : 3;
	if (F > 2) { return nullptr; }
	for (TActorIterator<AEyeVehicle> It(P->GetWorld()); It; ++It)
	{
		if (CarCode - (int32)It->GetUniqueID() != Pick) { continue; }
		const FVector At = It->GetActorLocation();
		if (It->IsWrecked() || It->IsArmy() || It->IsMech() || It->OwnerSide() != F || PlanetAtWorld(At.X) != PlanetAtWorld(P->GetActorLocation().X)) { return nullptr; }
		if (EyeCityShield::Over(P, At, F)) { return nullptr; }   // sotto lo scudo di un nemico no
		// in volo no; e niente nemici addosso (entro 15 m)
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P); W && W->IsGeneratedAt(At) && At.Z - W->GroundNear(At, 100.f) > 400.f) { return nullptr; }
		if (const AEyeHorde* H = AEyeHorde::Get(P)) { int32 N[4]; H->CountNear(At, 1500.f, N); for (int32 s = 0; s < 4; ++s) { if (s != F && N[s] > 0) { return nullptr; } } }
		return *It;
	}
	return nullptr;
}

bool EyeFrontline::PickAt(const AEyeSurvivor* P, int32 Pick, FVector& At)
{
	const FLayout* L = EyeConquest::Get(P);
	const FGraph* G = GraphOf(P, Here(P));
	const int32 F = FMath::Clamp((int32)P->GetFaction(), 0, 2);
	if (!L || !G) { return false; }
	if (Pick <= CarCode) { const AEyeVehicle* V = CarOf(P, Pick); if (V) { At = V->GetActorLocation(); } return V != nullptr; }
	if (Pick == -1 || Pick <= BaseCode) { int32 City = -1; float Yaw = 0.f; bool bUp = false; return CampOf(P, Pick, City, At, Yaw, bUp); }
	if (Pick <= EyeSquad::MateBase) { const AEyeSurvivor* M = EyeSquad::ById(P, EyeSquad::MateBase - Pick); if (M) { At = M->GetActorLocation(); } return M != nullptr; }
	if (Pick <= LineBase) { At = G->Line[F][FMath::Clamp(LineBase - Pick, 0, NumLines - 1)]; return true; }
	if (!L->Points.IsValidIndex(Pick)) { return false; }
	At = L->Points[Pick].BarracksFeet();
	return true;
}

FVector EyeFrontline::LookGround(const UObject* Ctx, const FVector& From, const FVector& Dir, float Range)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W) { return From + Dir * 6000.f; }
	float Lo = 0.f, Step = 1200.f;
	for (float T = Step; T < Range; T += Step)
	{
		const FVector P = From + Dir * T;
		if (P.Z < GroundAt(W, P))
		{
			float Hi = T;
			for (int32 k = 0; k < 8; ++k) { const float M = (Lo + Hi) * 0.5f; const FVector Q = From + Dir * M; if (Q.Z < GroundAt(W, Q)) { Hi = M; } else { Lo = M; } }
			FVector Out = From + Dir * Hi;
			Out.Z = GroundAt(W, Out) + 4.0;
			return Out;
		}
		Lo = T;
		Step = FMath::Min(6000.f, Step * 1.06f);
	}
	FVector Out = From + Dir * Range;   // guarda l'orizzonte: il punto piu' lontano
	Out.Z = GroundAt(W, Out) + 4.0;
	return Out;
}

// ----------------------------------------------------------------------
// Chi ospita
// ----------------------------------------------------------------------
bool AEyeWar::LandBase(FEyeNetConquest& S, int32 Side, const FVector& Want, const FString& Who, FString* Why, const FEyeNetBase* Hop)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	int32 City = -1;
	FVector At;
	if (!L || !N || !EyeFrontline::LandingSpot(this, Side, Want, City, At, Why)) { return false; }
	const int32 Pl = L->Cities[City].Planet, Slot = Hop ? (int32)Hop->Slot : EyeFrontline::NextSlot(this, Pl, Side);   // Hop: la stavano guidando, si posa qui
	if (Slot < 0) { if (Why) { *Why = TEXT("SU QUESTO PIANETA AVETE GIA' DUE INCROCIATORI"); } return false; }
	const bool bFront = City == N->Frontline.City;
	FEyeNetBase B;
	B.Side = (uint8)Side;
	B.Slot = (uint8)Slot;
	B.City = (int16)City;
	B.At = At;
	B.Born = S.Clock - (Quick() && !Hop ? EyeFrontline::LandTime - 2.f : 0.f);
	if (Hop) { B.bHop = 1; B.Fly = Hop->Fly; B.Pilot = Hop->Pilot; }
	// al posto di uno abbattuto: se scende dalla stessa parte il corridoio resta, se no si ricomincia
	const FEyeNetBase* Old = nullptr;
	for (const FEyeNetBase& O : S.Bases) { if (O.Side == Side && O.Slot == Slot && L->Cities[O.City].Planet == Pl) { Old = &O; } }
	if (Old && Old->City == City && Slot == 0)
	{
		const FVector C = L->Cities[City].Center();
		if (FVector::DotProduct((FVector(Old->At) - C).GetSafeNormal2D(), (At - C).GetSafeNormal2D()) > 0.96)
		{
			const double R = FVector::Dist2D(At, C);
			B.At = C + (FVector(Old->At) - C).GetSafeNormal2D() * R;   // proprio sulla stessa linea: le trincee non si spostano
			B.At.Z = At.Z;
			B.Lines = Old->Lines;
			B.LineP = Old->LineP;
		}
		else if (bFront) { (Side == 0 ? N->Frontline.Line0 : (Side == 1 ? N->Frontline.Line1 : N->Frontline.Line2)) = 0; }
	}
	const bool bNewCity = !bFront && !S.Bases.ContainsByPredicate([City](const FEyeNetBase& O) { return O.City == City; });
	S.Bases.RemoveAll([&](const FEyeNetBase& O) { return O.Side == Side && O.Slot == Slot && L->Cities[O.City].Planet == Pl; });
	S.Bases.Add(B);
	if (bNewCity)
	{
		// un pianeta dove non si combatteva: chi lo tiene e' in casa, i predoni hanno le caserme e basta (niente nucleo, niente contraerea)
		const FCityInfo& CI = L->Cities[City];
		const int32 Own = CityGovernor(this, City);
		const bool bHeld = Own >= 0 && Own < 3;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (S.Barracks[p] == 0) { S.Barracks[p] = 100; } if (!bHeld) { S.Flaks[p] = 0; } }
		for (int32 s = 0; s < Sides; ++s) { S.Garrison[City * Sides + s] = s == Own ? 120 : (s == Neutral && !bHeld ? 90 : 0); }
	}
	const TCHAR* Ship = AEyeSkyWar::CapitalName(Side);
	Announce(Hop ? FString::Printf(TEXT("LA CASA BASE DEI %s SI POSA DAVANTI A %s"), SideName(Side), *L->Cities[City].Name) : Slot == 0 ? FString::Printf(TEXT("%s SU %s: %s SCENDE, SARA' LA CASA BASE DEI %s"), *Who, *Planet(Pl).Name, Ship, SideName(Side))
		: FString::Printf(TEXT("%s SU %s: SCENDE IL SECONDO INCROCIATORE DEI %s"), *Who, *Planet(Pl).Name, SideName(Side)), At, 300000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: l'incrociatore %d dei %s scende a %s su %s, a %.0f m dal bordo"), Slot + 1, SideName(Side), *L->Cities[City].Name, *Planet(Pl).Name, (FVector::Dist2D(At, L->Cities[City].Center()) - L->Cities[City].Radius()) / 100.0);
	return true;
}

/** Abbattuto: da adesso li' non si rinasce e non arriva nessuno. */
void AEyeWar::BaseLost(int32 City, int32 Side, int32 Slot)
{
	AEyeNetState* N = AEyeNetState::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!N || !L || EyeNet::IsClient(this)) { return; }
	for (FEyeNetBase& B : N->Conquest.Bases)
	{
		if (B.City != City || B.Side != Side || B.Slot != Slot || B.State == 2) { continue; }
		B.State = 2;
		B.Born = N->Conquest.Clock;
		Announce(FString::Printf(TEXT("ABBATTUTO L'INCROCIATORE DEI %s SU %s: NON HANNO PIU' LA CASA BASE"), SideName(Side), *Planet(L->Cities[City].Planet).Name), B.At, 400000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: abbattuto l'incrociatore %d dei %s a %s"), Slot + 1, SideName(Side), *L->Cities[City].Name);
	}
}

/** Una volta al secondo. */
void AEyeWar::BasesTick(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who)
{
	using namespace EyeFrontline;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !N || !W) { return; }
	FEyeNetFrontline& F = N->Frontline;
	FBasesLocal& D = Here0(this);
	float* Land[3] = { &F.Land0, &F.Land1, &F.Land2 };
	int32 Players[3] = { 0, 0, 0 };
	for (const AEyeSurvivor* P : Who) { if (P) { ++Players[FMath::Clamp((int32)P->GetFaction(), 0, 2)]; } }
	if (D.Round != F.Round)
	{
		D.Round = F.Round;
		// chi ha giocatori ha il tempo di scegliere il posto; le altre fazioni scendono prima, una dopo l'altra
		for (int32 s = 0; s < 3; ++s) { *Land[s] = S.Clock + (Quick() ? 0.f : (Players[s] > 0 ? 75.f : 18.f + 9.f * s)); }
	}
	// 1. al fronte: chi non ha scelto scende da solo, al suo posto di partenza; piu' indietro se c'e' la contraerea
	if (F.Stage != Pause)
	{
		for (int32 s = 0; s < 3; ++s)
		{
			if (BaseIn(this, F.City, s) || S.Clock < *Land[s]) { continue; }
			const FGraph* G = Graph(this);
			if (!G) { break; }
			const FVector C = L->Cities[F.City].Center(), Out = (G->Camp[s] - C).GetSafeNormal2D();
			const double Rim = L->Cities[F.City].Radius() + 1000.0;
			bool bDone = false;
			for (int32 Turn = 0; Turn < 18 && !bDone; ++Turn)   // dritto, poi un po' piu' di lato; il secondo giro va bene anche in salita
			{
				TGuardValue<double> Slack(GSteep, Turn < 9 ? FlatEnough : 1.0e6);
				const FVector Dir = FRotator(0.f, (Turn % 2 ? 1.f : -1.f) * ((Turn % 9 + 1) / 2) * 10.f, 0.f).RotateVector(Out);
				for (double R = StartRim; R <= FarRim && !bDone; R += 6000.0) { bDone = LandBase(S, s, C + Dir * (Rim + R), FString(TEXT("ARRIVANO I RINFORZI"))); }
			}
			*Land[s] = S.Clock + (bDone ? DownWait : 10.f);
			if (!bDone) { UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: i %s non trovano dove atterrare, riprovano"), SideName(s)); }
		}
	}
	for (int32 k = S.Bases.Num() - 1; k >= 0; --k)
	{
		FEyeNetBase& B = S.Bases[k];
		const bool bFront = B.City == F.City;
		// 2. a terra: escono gli uomini
		if (B.State == 3)   // in volo: se chi guida e' morto o se n'e' andato torna dov'era
		{
			if (!BasePiloted(B, Who)) { BaseReturn(S, B); }
			continue;
		}
		if (B.State == 0 && B.bHop && S.Clock - B.Born >= LandingTime(B))
		{
			B.State = 1;
			B.Pilot = -1;
			Announce(FString::Printf(TEXT("LA CASA BASE DEI %s E' DI NUOVO A TERRA: SI RINASCE LI'"), SideName(B.Side)), B.At, 200000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: di nuovo a terra l'incrociatore %d dei %s"), B.Slot + 1, SideName(B.Side));
			SaveFront();
		}
		if (B.State == 0 && !B.bHop && S.Clock - B.Born >= LandTime)
		{
			B.State = 1;
			uint16& Men = S.Garrison[B.City * Sides + B.Side];
			const int32 More = B.Slot == 0 ? LandMen : LandMen / 2;
			Men = (uint16)FMath::Min(400, Men + More);
			Waves.FindOrAdd(B.City * Sides + B.Side) += More;
			Announce(FString::Printf(TEXT("L'INCROCIATORE DEI %s E' A TERRA: DA QUI PARTONO UOMINI, MEZZI E TRINCEE"), SideName(B.Side)), B.At, 200000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: a terra l'incrociatore %d dei %s, %d uomini"), B.Slot + 1, SideName(B.Side), More);
		}
		// 3. abbattuto: al fronte ne arriva un altro da solo dopo un po'; altrove, se nessuno lo richiama, si perde anche il corridoio
		if (B.State == 2)
		{
			if (bFront && B.Slot == 0) { *Land[B.Side] = FMath::Max(*Land[B.Side], B.Born + DownWait); }
			else if (S.Clock - B.Born > LostWait || B.Slot == 1) { S.Bases.RemoveAt(k); }
			continue;
		}
		if (B.State != 1) { continue; }
		// 4. sugli altri pianeti gli uomini li manda la casa base (al fronte ci pensa FrontTick)
		if (!bFront && Live.Contains((int32)B.City) && B.Slot == 0 && FMath::FloorToInt(S.Clock) % 10 == 0)
		{
			const FHoldings Hd = Holdings(this, B.Side);
			const int32 Own = CityGovernor(this, B.City), Want = Own == B.Side ? 40 : 60 + 4 * FMath::Clamp(Hd.Planets - 1, 0, 10);
			uint16& Men = S.Garrison[B.City * Sides + B.Side];
			const int32 Add = FMath::Clamp(Want - (int32)Men, 0, 24);
			if (Add > 0) { Men = (uint16)(Men + Add); Waves.FindOrAdd(B.City * Sides + B.Side) += Add; }
			uint16& Foe = S.Garrison[B.City * Sides + Own];
			if (Own != B.Side) { Foe = (uint16)FMath::Clamp(Foe + 8, 50, 110); }
		}
		// 5. i mezzi parcheggiati al campo: un carro e una jeep; se se ne vanno, altri due minuti dopo
		if (FMath::FloorToInt(S.Clock) % 5 != 0) { continue; }
		const FVector To = (L->Cities[B.City].Center() - FVector(B.At)).GetSafeNormal2D(), Rt(-To.Y, To.X, 0.f);
		bool bNear = false;
		for (const AEyeSurvivor* P : Who) { bNear |= P && FVector::Dist2D(P->GetActorLocation(), B.At) < 25000.f; }
		for (int32 t = 0; t < 2 && bNear; ++t)
		{
			const int32 Key = (B.City * 2 + B.Slot) * 8 + B.Side * 2 + t;
			const FVector Spot = FVector(B.At) + Rt * (t ? -1500.f : 1500.f) - To * 300.f;
			AEyeVehicle* Old = D.Cars.FindRef(Key).Get();
			if (Old && !Old->IsWrecked() && FVector::Dist2D(Old->GetActorLocation(), Spot) < 5000.f) { D.CarAt.Remove(Key); continue; }
			const float When = D.CarAt.FindOrAdd(Key, D.Cars.Contains(Key) ? S.Clock + 120.f : S.Clock);
			if (S.Clock < When || !W->IsAreaReady(Spot, 1)) { continue; }
			AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), t ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank, FVector(Spot.X, Spot.Y, W->GroundZ(Spot)), To.Rotation().Yaw);
			D.CarAt.Remove(Key);
			if (!V) { continue; }
			V->SetFactionLook(B.Side);
			if (Old && Old->IsWrecked()) { Old->Destroy(); }
			D.Cars.Add(Key, V);
		}
	}
}

/** Fuori dal fronte: preso il palazzo, il pianeta e' suo (tutte le citta' dei predoni o di chi l'ha perso). */
void AEyeWar::PlanetTaken(FEyeNetConquest& S, int32 City, int32 Side, int32 Was)
{
	const FLayout* L = EyeConquest::Get(this);
	const FEyeNetFrontline* F = EyeFrontline::State(this);
	if (!L || !F || F->City == City || Side < 0 || Side > 2 || !EyeFrontline::GraphOf(this, City)) { return; }
	const int32 Pl = L->Cities[City].Planet;
	for (int32 c : L->PlanetCities[Pl])
	{
		const int32 Gov = CityGovernor(this, c);
		if (c != City && Gov != Was && Gov != Neutral) { continue; }   // una terza fazione tiene quella che ha
		if (L->Cities[c].StartOwner != Neutral && c != City && HomeCity(Was) != City) { continue; }   // le capitali non cadono da lontano; caduta la capitale cadono le sue citta'
		for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p) { if (S.Owners[p] != Side) { SetPointOwner(S, p, Side); } }
		if (c != City && S.Cores.IsValidIndex(c)) { S.Cores[c] = 101; CoreHPF.Remove(c); }
		for (int32 s = 0; s < Sides; ++s) { if (s != Side) { S.Garrison[c * Sides + s] = 0; } }
	}
	const bool bAll = PlanetOwner(this, Pl) == Side;   // se una terza fazione ha una citta' qui, manca ancora quella
	Announce(FString::Printf(TEXT("%s E' DEI %s! %s"), bAll ? *Planet(Pl).Name : *L->Cities[City].Name, SideName(Side), bAll ? TEXT("PIU' PUNTI COMANDO E PIU' RISERVE") : TEXT("SU QUESTO PIANETA RESTA UN'ALTRA FAZIONE")));
	UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: i %s conquistano %s partendo dal loro incrociatore"), SideName(Side), *Planet(Pl).Name);
	SaveFront();
}

// ----------------------------------------------------------------------
// Lo scafo (tutti i computer)
// ----------------------------------------------------------------------
/** Gli incrociatori a terra sul pianeta di chi gioca qui: il primo e' quello della fazione, il secondo si costruisce quando serve (indice 3 + fazione). */
void AEyeSkyWar::PrepareBases(float Dt, const FVector& PlayerPos)
{
	const AEyeNetState* N = AEyeNetState::Get(this);
	const FLayout* L = EyeFrontline::On(this) ? EyeConquest::Get(this) : nullptr;
	const int32 Pl = PlanetAtWorld(PlayerPos.X);
	// (Claude delle costruzioni) le case base sono navi loro (le navi-citta'): da 3 a 5 le prime, da 6 a 8 le seconde. Le tre della flotta restano in cielo
	const FEyeNetBase* Of[9] = {}, *Dead[9] = {};
	if (N && L) { for (const FEyeNetBase& B : N->Conquest.Bases) { if (B.State != 2 && B.Side < 3 && L->Cities.IsValidIndex(B.City) && L->Cities[B.City].Planet == Pl) { Of[3 + B.Side + (B.Slot ? 3 : 0)] = &B; } else if (B.State == 2 && B.Pilot < 0 && B.Side < 3 && L->Cities.IsValidIndex(B.City) && L->Cities[B.City].Planet == Pl) { Dead[3 + B.Side + (B.Slot ? 3 : 0)] = &B; } } }
	if (L) { EyeCruiserTown::Warm(); }
	bool bAnyBase = false;
	for (const FEyeNetBase* B : Of) { bAnyBase |= B != nullptr; }
	for (const FEyeNetBase* B : Dead) { bAnyBase |= B != nullptr; }
	if (bAnyBase && Capitals.Num() == 3)
	{
		Capitals.SetNum(9);
		for (int32 s = 0; s < 6; ++s) { Capitals[3 + s].Side = s % 3; }
		UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: posto per i secondi incrociatori"));
	}
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		const FEyeNetBase* B = i < 9 ? Of[i] : nullptr;
		if (i < 9 && !B && Dead[i] && !C.Root) { TownRuin(C, Dead[i]->At, (L->Cities[Dead[i]->City].Center() - FVector(Dead[i]->At)).GetSafeNormal2D()); continue; }   // (Claude delle costruzioni)
		if (!B)
		{
			if (C.bBase)
			{
				// riparte: sale piano verso la flotta (o sparisce in alto, se era il secondo)
				if (CommandCap == i && !C.bSinking) { EndDrive(i); }
				C.bBase = C.bFlying = false;
				C.BaseCity = -1;
				C.bHeld = false;
				if (C.Root) { C.CallPos = C.Root->GetComponentLocation(); C.CallBlend = 1.f; C.CallT = 0.f; }
			}
			if (i >= 3 && C.Root && !C.bSinking && C.Root->IsVisible()) { C.Root->SetWorldLocation(FVector(0.f, 0.f, 9.0e7f)); C.Root->SetVisibility(false, true); }
			continue;
		}
		if (!C.Root)
		{
			C.Offset = FVector(0.f, 0.f, 90000.f);
			if (!BuildTown(C, C.Side)) { BuildCapital(C, C.Side); }   // (Claude delle costruzioni) la nave-citta'; se mancano i suoi dati, l'incrociatore di prima
			UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: costruito l'incrociatore dei %s che fa da casa base"), SideName(C.Side));
		}
		if (C.bSinking) { continue; }   // sta cadendo: BasePose lo dice a chi ospita
		const float Net = N->Conquest.Clock - B->Born;
		const bool bHop = C.bBase && B->State == 0 && B->bHop;   // si posa da dove la guidavano: i danni restano
		if (!C.bBase || C.BaseCity != B->City || FVector::DistSquared2D(C.BaseAt, B->At) > 100.f * 100.f || (bHop && C.BaseBorn != B->Born))
		{
			const FVector Now = C.Root->GetComponentLocation();
			const bool bSeen = bHop && FVector::Dist2D(Now, B->Fly) < 100000.f;
			C.HopFrom = bSeen ? Now : FVector(B->Fly);
			C.HopYaw = bSeen ? C.Root->GetComponentRotation().Yaw : B->Yaw;
			if (i >= 3 && !bHop) { C.Root->SetVisibility(true, true); EyeCruiser::Restore(C.Parts, C.Root); if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root)) { M->Restore(); } C.HP = EyeCapitalTough::Hull; }
			C.bBase = true;
			C.BaseCity = B->City;
			C.BaseSlot = B->Slot;
			C.BaseAt = B->At;
			C.BaseT = Net;
			C.LandT = EyeFrontline::LandingTime(*B);
			C.bHop = B->State == 0 && B->bHop;
			C.BaseBorn = B->Born;
			C.bTouched = B->State == 3 || Net > C.LandT + 3.f;   // era gia' a terra: niente botto
			C.CallT = C.CallBlend = 0.f;
			C.bHeld = false;
			C.Crush.Reset();
			const FVector To = (L->Cities[B->City].Center() - C.BaseAt).GetSafeNormal2D();
			C.BaseYaw = To.Rotation().Yaw;
			const FVector Mid = C.BaseAt - To * (C.Hull.Max.X + ProwGap);
			C.BaseRest = FVector(Mid.X, Mid.Y, CapGround(C, Mid, C.BaseYaw) + C.Parts.GroundOff);
			if (C.Town) { TownRest(C, To); C.Parts.Open = C.bTouched && B->State == 1 ? 1.f : C.Parts.Open; }   // (Claude delle costruzioni) a quarti di giro, col campo davanti; chi entra e la trova a terra la vede gia' aperta
			UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: lo scafo %d va a %s, quota %.0f m, appoggio %.0f m, lungo %.0f m"), i, *C.BaseRest.ToCompactString(), C.BaseRest.Z / 100.f, C.Parts.GroundOff / 100.f, C.Hull.GetSize().X / 100.f);
		}
		if (B->State == 3 && !C.bFlying) { C.FlyPos = FVector(B->Fly).IsZero() ? C.BaseRest : FVector(B->Fly); C.FlyYaw = FVector(B->Fly).IsZero() ? C.BaseYaw : B->Yaw; C.Crush.Reset(); }
		C.bFlying = B->State == 3;
		C.BaseT += Dt;
		if (FMath::Abs(C.BaseT - Net) > 1.5f) { C.BaseT = Net; }
		if (B->State == 1 && C.bTouched) { C.BaseT = FMath::Max(C.BaseT, C.LandT); }
		// niente ponte da visitare: e' una base, non una nave da abbordare
		if (C.bDeck && !bNetCopy && !AnyoneAboard(i)) { DropDeck(i); }
	}
}

/** Dove sta adesso l'incrociatore i, se e' una casa base: scende da dietro in 25 secondi, poi resta fermo. */
bool AEyeSkyWar::BasePose(int32 i, FVector& Pos, FRotator& Rot)
{
	FEyeCapital& C = Capitals[i];
	if (!C.bBase || !C.Root) { return false; }
	if (C.bSinking)
	{
		// l'hanno abbattuto: cade da dov'e' (UpdateCapitals); la guerra lo sa da chi ospita
		C.bBase = false;
		if (!EyeNet::IsClient(this)) { if (AEyeWar* War = AEyeWar::Get(this)) { War->BaseLost(C.BaseCity, C.Side, C.BaseSlot); } }
		else if (!bNetCopy) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_General(EyeGeneral::BaseDown, C.BaseAt, C.BaseAt, C.BaseCity * 2 + C.BaseSlot, (uint8)C.Side); } }
		return false;
	}
	if (C.bFlying) { return FlyPose(i, Pos, Rot); }   // la guida qualcuno (Terra/EyeCruiserDrive.cpp)
	const FVector Back = -FRotator(0.f, C.BaseYaw, 0.f).Vector();
	const float U = FMath::Clamp(C.BaseT / FMath::Max(1.f, C.LandT), 0.f, 1.f);
	if (C.bHop)
	{
		HopPose(i, U, Pos, Rot);
		if (U >= 1.f && !C.bTouched) { C.bTouched = true; Touchdown(i); }
		return true;
	}
	const float A = FMath::SmoothStep(0.f, 0.65f, U), Z = FMath::SmoothStep(0.45f, 1.f, U);
	const FVector High = C.BaseRest + Back * 160000.f + FVector(0.f, 0.f, 120000.f), Over = C.BaseRest + FVector(0.f, 0.f, 26000.f);
	Pos = FMath::Lerp(High, Over, A);
	Pos.Z = FMath::Lerp(Pos.Z, C.BaseRest.Z, Z);
	Rot = FRotator(6.f * (1.f - A) * U * 2.f, C.BaseYaw, 0.f);
	if (U >= 1.f && !C.bTouched) { C.bTouched = true; Touchdown(i); }
	return true;
}

void AEyeSkyWar::Touchdown(int32 i)
{
	FEyeCapital& C = Capitals[i];
	if (C.Town) { TownTouch(i); return; }   // (Claude delle costruzioni) il suolo si spiana sotto la nave-citta', chi c'e' sotto va spinto fuori
	const FVector Fw = FRotator(0.f, C.BaseYaw, 0.f).Vector(), Rt(-Fw.Y, Fw.X, 0.f);
	const FVector G = C.BaseRest - FVector(0.f, 0.f, C.Parts.GroundOff);
	AEyeSurvivor::Shake(this, C.BaseAt, 1.f, 90000.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 k = -4; k <= 4; ++k) { for (float s : { -1.f, 1.f }) { FX->Smoke(G + Fw * (k * 6500.f) + Rt * (s * 6500.f) + FVector(0.f, 0.f, 800.f), 2, 4500.f, FLinearColor(0.16f, 0.14f, 0.11f), 9.f, 260.f); } }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), C.BaseAt, 0.9f, 0.42f, 260000.f); }
	// chi ci sta sotto: i miei finiscono al campo, gli altri schiacciati
	const FTransform X(FRotator(0.f, C.BaseYaw, 0.f), C.BaseRest);
	const FBox In = C.Hull.ExpandBy(FVector(200.f, 200.f, C.Parts.GroundOff + 600.f));
	if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && !Me->IsDead() && !Me->IsRiding() && In.IsInside(X.InverseTransformPositionNoScale(Me->GetActorLocation())))
	{
		if ((int32)Me->GetFaction() == C.Side)
		{
			FVector At = C.BaseAt;
			if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && W->IsGeneratedAt(At)) { At.Z = W->GroundZ(At) + 4.f; }
			Me->Teleport(At);
		}
		else { Me->TakeDamage(9999.f, FDamageEvent(), nullptr, nullptr); }
	}
	if (!bNetCopy && !EyeNet::IsClient(this)) { EyeLanding::CrushPawns(this, C.BaseRest, C.Hull.GetSize().X * 0.5f + 1000.f, [&](const FVector& P) { return In.IsInside(X.InverseTransformPositionNoScale(P)); }); }
	// le case e gli alberi sotto lo scafo e davanti alla prua si schiacciano, un po' alla volta
	C.Crush.Reset();
	const float HalfW = FMath::Max(5000.f, C.Hull.GetExtent().Y * 0.9f);
	for (float x = C.Hull.Min.X - 600.f; x <= C.Hull.Max.X + ProwGap + 2500.f; x += 2400.f)
	{
		const bool bCamp = x > C.Hull.Max.X;
		for (float y = -(bCamp ? 3600.f : HalfW); y <= (bCamp ? 3600.f : HalfW) + 1.f; y += 2400.f) { C.Crush.Add(C.BaseRest + Fw * x + Rt * y); }
	}
}

/** Pochi colpi per volta: solo dove il mondo c'e' e c'e' qualcosa in piedi. */
void AEyeSkyWar::CrushBases()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || EyeNet::IsClient(this)) { return; }
	for (FEyeCapital& C : Capitals)
	{
		if (!C.bBase || !C.bTouched || C.bFlying || C.Crush.Num() == 0 || !C.Root) { continue; }
		int32 Hits = 0;
		for (int32 n = 0; n < 24 && C.Crush.Num() > 0 && Hits < 2; ++n)
		{
			const FVector P = C.Crush.Pop(EAllowShrinking::No);
			if (!W->IsGeneratedAt(P)) { C.Crush.Insert(P, 0); continue; }   // non e' ancora nato: piu' tardi
			const double Floor = GroundAt(W, P);
			for (int32 h = 2; h >= 0; --h)
			{
				const FVector At(P.X, P.Y, Floor + 1750.0 + h * 2500.0);
				bool bAny = false;
				for (float dz = -1300.f; dz <= 1300.f && !bAny; dz += 325.f) { for (const FVector2D& O : { FVector2D(0, 0), FVector2D(900, 0), FVector2D(-900, 0), FVector2D(0, 900), FVector2D(0, -900) }) { const uint8 T = W->GetVoxel(AEyeVoxelWorld::ToVoxel(At + FVector(O.X, O.Y, dz))); if (T != 0 && T != 255) { bAny = true; break; } } }
				if (bAny) { W->Carve(At, 1550.f, false, 2); ++Hits; }
			}
		}
	}
}
