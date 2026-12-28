// EYE IN THE SKY - (Claude di Manu) I LUOGHI DELLA CONQUISTA: gli avamposti, le torri e la metro fanno parte della guerra.
//
// Ogni luogo sta nella zona della citta' piu' vicina (EyeConquest::ZoneAt) e puo' essere di una fazione (FEyeNetConquest::Posts):
//  - AVAMPOSTI (banditi, covi, sopravvissuti): si conquistano (via gli ostili, poi dodici secondi li') o si ASSOLDANO dal
//    mercante con i denti d'oro. Danno armate a ogni turno, e uomini in piu' quando attacchi la citta' della loro zona.
//  - TORRI (grattacieli, monoliti, torri dei celesti): chi le tiene ci mette un cannone. A ogni turno spara sulla citta'
//    della zona, se e' dei nemici: una parte della guarnigione e un generatore.
//  - LA METRO: dalla banchina si va a quella della citta' accanto, anche nemica: si entra senza passare dal fronte.
// Decide chi ospita; lo stato arriva a tutti.
#include "Terra/EyePosts.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyePrizes.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeGiant.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	constexpr float TakeTime = 12.f;      // secondi sul posto
	constexpr float Margin = 600.f;       // quanto fuori dal cerchio si conta ancora
	constexpr int32 MenPerCamp = 15;      // armate a turno
	constexpr int32 HelpPerCamp = 40;     // uomini in piu' nell'attacco

	const FEyeNetPost* Find(const UObject* Ctx, uint64 Id)
	{
		const AEyeNetState* NS = AEyeNetState::Get(Ctx);
		return NS ? NS->Conquest.Posts.FindByPredicate([Id](const FEyeNetPost& X) { return X.Id == (int64)Id; }) : nullptr;
	}

	/** Il luogo da conquistare dove sta questo punto. */
	bool PlaceHere(const UObject* Ctx, const FVector& At, FPlace& Out)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return false; }
		TArray<FPlace> Near;
		W->GetGen().PlacesNear(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize), 40, Near);
		for (const FPlace& P : Near)
		{
			if (EyePosts::KindOf(P.Type) == EyePosts::None || IsMoonGone(EyeMoons::BodyOfPlace(P.Id))) { continue; }
			if (FMath::Abs(At.Z - P.Ground * VoxelSize) > 40000.f) { continue; }   // (chi ci passa sopra con la nave non lo prende)
			if (FVector2D::Distance(FVector2D(At), FVector2D(P.Center) * VoxelSize) < P.Radius * VoxelSize + Margin) { Out = P; return true; }
		}
		return false;
	}

	/** Quanti ostili vivi restano nel luogo (per chi e' della fazione F). */
	int32 HostilesAt(const UWorld* World, const FPlace& P, int32 F)
	{
		int32 N = 0;
		const FVector C = AEyeTerraPlaces::PlaceLocation(P);
		for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It)
		{
			if (!It->IsDead() && It->IsHostile() && It->GetTeam() != EyeTeam::FactionFirst + F && (It->PlaceId == P.Id || FVector::Dist2D(It->GetActorLocation(), C) < P.Radius * VoxelSize)) { ++N; }
		}
		return N;
	}
}

EyePosts::EKind EyePosts::KindOf(EPlace T)
{
	switch (T)
	{
	case EPlace::BanditOutpost: case EPlace::BanditFort: case EPlace::CivilOutpost: return Camp;
	case EPlace::Skyscraper: case EPlace::Monolith: case EPlace::CelestialBase: return Tower;
	case EPlace::MoonBase: return Moon;   // (Claude di Simo) la base di una luna
	case EPlace::Prize: return Prize;   // (Claude di Simo) l'obiettivo unico del pianeta
	default: return None;
	}
}

int32 EyePosts::OwnerOf(const UObject* Ctx, uint64 Id)
{
	if (const int32 Body = EyeMoons::BodyOfPlace(Id); Body >= 0) { const int32 O = EyeMoons::OwnerOf(Ctx, Body); return O < 3 ? O : -1; }
	const FEyeNetPost* P = Find(Ctx, Id);
	return P && P->Owner < 3 ? P->Owner : -1;
}

int32 EyePosts::Count(const FEyeNetConquest& S, int32 Side, EKind Kind, int32 City)
{
	int32 N = 0;
	for (const FEyeNetPost& P : S.Posts) { N += P.Owner == Side && P.Kind == Kind && (City < 0 || P.City == City) ? 1 : 0; }
	return N;
}

int32 EyePosts::ArmiesOf(const FEyeNetConquest& S, int32 Side) { return Count(S, Side, Camp) * MenPerCamp; }
int32 EyePosts::HelpFor(const FEyeNetConquest& S, int32 Side, int32 City) { return Count(S, Side, Camp, City) * HelpPerCamp; }

// ----------------------------------------------------------------------
// Conquistare e assoldare (chi ospita)
// ----------------------------------------------------------------------
void AEyeWar::TakePost(FEyeNetConquest& S, const FPlace& P, int32 Side, bool bHired)
{
	FEyeNetPost* X = S.Posts.FindByPredicate([&P](const FEyeNetPost& Y) { return Y.Id == (int64)P.Id; });
	if (!X) { X = &S.Posts.AddDefaulted_GetRef(); X->Id = (int64)P.Id; }
	X->Owner = (uint8)Side;
	X->Capper = 255;
	X->Progress = 0;
	X->Kind = (uint8)EyePosts::KindOf(P.Type);
	const FVector At = AEyeTerraPlaces::PlaceLocation(P);
	X->City = (int16)EyeConquest::ZoneAt(this, At);
	if (X->Kind == EyePosts::Moon)
	{
		const int32 Body = EyeMoons::BodyOfPlace(P.Id);
		X->City = -1;
		if (AEyeTerraPlaces* Pls = AEyeTerraPlaces::Get(this)) { Pls->Regarrison(P.Id); }
		if (S.Fall.Body == Body) { S.Fall.Side = (uint8)Side; }   // presa mentre cade: ora la guida lui
		if (S.Raid.Body == Body) { S.Raid = FEyeNetMoonFall(); }
		Announce(FString::Printf(TEXT("%s E' DEI %s: %s"), *EyeMoons::TitleOf(Body), EyeConquest::SideName(Side), *EyeMoons::GiftText(Body)));
		UE_LOG(LogTemp, Display, TEXT("EyePosts: luna %s ai %s"), *Planet(Body).Name, EyeConquest::SideName(Side));
		return;
	}
	if (X->Kind == EyePosts::Prize)
	{
		X->City = -1;
		X->Lit = 0;
		if (AEyeTerraPlaces* Pls = AEyeTerraPlaces::Get(this)) { Pls->Regarrison(P.Id); }
		Announce(FString::Printf(TEXT("%s E' DEI %s: %s"), EyePrizes::Title(P.BaseIndex), EyeConquest::SideName(Side), EyePrizes::GiftText(P.BaseIndex)));
		UE_LOG(LogTemp, Display, TEXT("EyePosts: %s ai %s"), EyePrizes::Title(P.BaseIndex), EyeConquest::SideName(Side));
		return;
	}
	const FString Where = EyeConquest::Get(this)->Cities.IsValidIndex(X->City) ? EyeConquest::Get(this)->Cities[X->City].Name : FString();
	Announce(FString::Printf(TEXT("%s %s: %s%s"), PlaceName(P.Type), bHired ? TEXT("ASSOLDATO") : TEXT("CONQUISTATO"), EyeConquest::SideName(Side),
		X->Kind == EyePosts::Camp ? *FString::Printf(TEXT(", +%d ARMATE A TURNO"), MenPerCamp) : *FString::Printf(TEXT(", IL CANNONE GUARDA %s"), *Where)));
	UE_LOG(LogTemp, Display, TEXT("EyePosts: %s (zona di %s) ai %s%s"), PlaceName(P.Type), *Where, EyeConquest::SideName(Side), bHired ? TEXT(", assoldato") : TEXT(""));
}

void AEyeWar::HirePost(FEyeNetConquest& S, const FVector& At, int32 Side)
{
	FPlace P;
	if (PlaceHere(this, At, P) && EyePosts::KindOf(P.Type) == EyePosts::Camp && EyePosts::OwnerOf(this, P.Id) != Side) { TakePost(S, P, Side, true); }
}

void AEyeWar::UpdatePosts(FEyeNetConquest& S, float Dt)
{
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	UpdatePrizes(S, All, Dt);   // (Claude di Simo) gli obiettivi dei pianeti si prendono in tre passi (Terra/EyePrizes.cpp)
	TSet<int64> Busy;
	for (AEyeSurvivor* Me : All)
	{
		FPlace P;
		if (!Me || Me->IsDead() || !PlaceHere(this, Me->GetActorLocation(), P)) { continue; }
		if (P.Type == EPlace::Prize) { continue; }
		const int32 F = Me->GetFaction();
		if (EyePosts::OwnerOf(this, P.Id) == F || Busy.Contains((int64)P.Id)) { continue; }
		Busy.Add((int64)P.Id);
		if (HostilesAt(GetWorld(), P, F) > 0) { continue; }
		FEyeNetPost* X = S.Posts.FindByPredicate([&P](const FEyeNetPost& Y) { return Y.Id == (int64)P.Id; });
		if (!X) { X = &S.Posts.AddDefaulted_GetRef(); X->Id = (int64)P.Id; X->Kind = (uint8)EyePosts::KindOf(P.Type); }
		if (X->Capper != F) { X->Capper = (uint8)F; X->Progress = 0; }
		X->Progress = (uint8)FMath::Min(100, X->Progress + FMath::CeilToInt(100.f * Dt / TakeTime));
		if (X->Progress >= 100) { TakePost(S, P, F, false); }
	}
	for (FEyeNetPost& X : S.Posts) { if (X.Capper != 255 && X.Kind != EyePosts::Prize && !Busy.Contains(X.Id)) { X.Progress = X.Progress > 10 ? X.Progress - 10 : 0; if (X.Progress == 0) { X.Capper = 255; } } }
	S.Posts.RemoveAll([](const FEyeNetPost& X) { return X.Owner > 2 && X.Capper == 255; });
}

// A ogni turno i cannoni delle torri sparano sulla citta' della loro zona
void AEyeWar::FireTowers(FEyeNetConquest& S)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	TSet<int32> Hit;
	for (const FEyeNetPost& X : S.Posts)
	{
		if (X.Kind != EyePosts::Tower || X.Owner > 2 || !L->Cities.IsValidIndex(X.City) || Hit.Contains(X.City)) { continue; }
		const int32 Gov = EyeConquest::CityGovernor(this, X.City);
		if (Gov == X.Owner) { continue; }
		Hit.Add(X.City);
		const EyeConquest::FCityInfo& CI = L->Cities[X.City];
		uint16& Men = S.Garrison[X.City * EyeConquest::Sides + Gov];
		Men = (uint16)(Men * 90 / 100);
		for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (S.Owners[p] != Gov || S.Generators[p] == 0 || S.Generators[p] > 100) { continue; }
			DropShield(S, p, X.Owner, TEXT("IL CANNONE DELLA TORRE"));
			break;
		}
		Announce(FString::Printf(TEXT("IL CANNONE DELLA TORRE COLPISCE %s"), *CI.Name), CI.Center(), CI.BattleRadius() + 200000.f);
	}
	// chi tiene la citta' della zona si riprende i luoghi che gli danno fastidio: uno su sei a ogni turno (se la citta' non e' accerchiata)
	for (FEyeNetPost& X : S.Posts)
	{
		if (X.Owner > 2 || !L->Cities.IsValidIndex(X.City) || EyeConquest::IsCut(this, X.City)) { continue; }
		const int32 Gov = EyeConquest::CityGovernor(this, X.City);
		if (Gov == X.Owner || Gov > 2 || FMath::FRand() > 1.f / 6.f) { continue; }
		Announce(FString::Printf(TEXT("I %s SI SONO RIPRESI %s VICINO A %s"), EyeConquest::SideName(Gov), X.Kind == EyePosts::Camp ? TEXT("UN AVAMPOSTO") : TEXT("UNA TORRE"), *L->Cities[X.City].Name));
		X.Owner = (uint8)Gov;
		X.Capper = 255;
		X.Progress = 0;
	}
}

// ----------------------------------------------------------------------
// Il gigante di guardia: chi si avvicina a una citta' che vale (e non e' sua) lo trova fra se' e le mura, una volta per turno
// ----------------------------------------------------------------------
void AEyeWar::UpdateGuardian(const FEyeNetConquest& S)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || W->IsSuspended()) { return; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (AEyeSurvivor* Me : All)
	{
		if (!Me || Me->IsDead()) { continue; }
		// (Claude di Manu) prima che la partita sia pronta la fazione non si sa ancora: la TUA capitale sembrava nemica, il gigante
		// nasceva a 40 m dalla nave-casa e la faceva a pezzi nei primi secondi
		if (Me->IsLocallyControlled() && !Me->IsReady()) { continue; }
		const FVector At = Me->GetActorLocation();
		// la citta' nemica che vale (capitale, cannone, hangar) a cui ci si sta avvicinando
		int32 C = -1;
		float D = 0.f;
		const int32 Pl = EyeTerra::PlanetAtWorld(At.X);
		if (!L->PlanetCities.IsValidIndex(Pl)) { continue; }
		for (int32 K : L->PlanetCities[Pl])
		{
			const EyeConquest::FCityInfo& X = L->Cities[K];
			if (X.Bonus != EyeConquest::EBonus::Capital && X.Bonus != EyeConquest::EBonus::Cannon && X.Bonus != EyeConquest::EBonus::Hangar) { continue; }
			const float DK = EyeConquest::WrapDist2D(At, X.Center());
			if (DK > X.BattleRadius() + 60000.f || DK < X.Radius() || At.Z - X.Center().Z > 40000.f) { continue; }
			if (EyeConquest::IsFriendly(this, K, Me->GetFaction()) || GuardTurn.FindRef(K) == S.Turn) { continue; }
			if (C < 0 || DK < D) { C = K; D = DK; }
		}
		if (C < 0) { continue; }
		const EyeConquest::FCityInfo& CI = L->Cities[C];
		bool bAlive = false;
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { bAlive |= !It->IsDead(); }
		if (bAlive) { return; }
		const FVector Dir = EyeConquest::WrapDelta(At, CI.Center()).GetSafeNormal2D();
		// davanti a chi arriva, dove il mondo c'e' gia': il piu' lontano possibile, fino a 60 m
		FVector Spot = FVector::ZeroVector;
		for (float Ahead = 24000.f; Ahead >= 6000.f && Spot.IsZero(); Ahead -= 3000.f)
		{
			const FVector Try = At + Dir * Ahead;
			if (W->IsGeneratedAt(Try)) { Spot = Try; }
		}
		if (Spot.IsZero()) { continue; }
		// mai addosso alla base di chi gioca
		if (const AEyeTerraBase* HB = AEyeTerraBase::Get(this); HB && !HB->IsFlying() && EyeConquest::WrapDist2D(Spot, HB->GetShipCenter()) < 40000.f) { continue; }
		Spot.Z = W->GroundZ(Spot);
		GuardTurn.Add(C, S.Turn);
		// (Claude di Simo) il colosso della fazione che tiene la citta'
		const int32 Lord = EyeConquest::CityOwner(this, C);
		const AEyeGiant* Guard = AEyeGiant::SpawnAt(GetWorld(), Spot, (At - Spot).Rotation().Yaw, Lord >= 0 && Lord < 3 ? Lord : -1);
		Announce(FString::Printf(TEXT("%s FA LA GUARDIA A %s"), Guard ? *Guard->GetGiantName() : TEXT("UN COLOSSO"), *CI.Name), At, 200000.f);
		UE_LOG(LogTemp, Display, TEXT("EyePosts: gigante di guardia a %s"), *CI.Name);
		return;
	}
}

// ----------------------------------------------------------------------
// Il giocatore: la barra della conquista, l'assoldare, la metro
// ----------------------------------------------------------------------
static bool MakePanel(const AEyeSurvivor* Me, FString& Title, FString& Line, float& Progress, int32& Owner);
bool EyePosts::GetPanel(const AEyeSurvivor* Me, FString& Title, FString& Line, float& Progress, int32& Owner)
{
	// (cercare il luogo e contare i nemici costa: quattro volte al secondo, non a ogni disegno)
	static FString T, L;
	static float P = -1.f;
	static int32 O = -1;
	static bool bOn = false;
	static double Next = 0.0;
	const double Now = FPlatformTime::Seconds();
	if (Now >= Next) { Next = Now + 0.25; bOn = MakePanel(Me, T, L, P, O); }
	Title = T; Line = L; Progress = P; Owner = O;
	return bOn;
}

static bool MakePanel(const AEyeSurvivor* Me, FString& Title, FString& Line, float& Progress, int32& Owner)
{
	using namespace EyePosts;
	FPlace P;
	if (!Me || !EyeConquest::IsRunning(Me) || !PlaceHere(Me, Me->GetActorLocation(), P)) { return false; }
	const FEyeNetPost* X = Find(Me, P.Id);
	const int32 F = Me->GetFaction();
	Owner = OwnerOf(Me, P.Id);
	Title = PlaceName(P.Type);
	const int32 Body = EyeMoons::BodyOfPlace(P.Id);
	if (Body >= 0) { Title = EyeMoons::TitleOf(Body); }
	Progress = X && X->Capper < 3 ? X->Progress / 100.f : -1.f;
	if (P.Type == EPlace::Prize) { Title = EyePrizes::Title(P.BaseIndex); EyePrizes::Panel(Me, P, Line, Progress); return true; }
	if (Owner == F && Body >= 0) { Line = FString::Printf(TEXT("VOSTRA: %s. AL QUADRO, IN MEZZO ALLA BASE, SI GUIDA"), *EyeMoons::GiftText(Body)); return true; }
	if (Owner == F) { Line = KindOf(P.Type) == Camp ? FString::Printf(TEXT("VOSTRO: +%d ARMATE A TURNO"), MenPerCamp) : FString(TEXT("VOSTRO: IL CANNONE SPARA A OGNI TURNO")); return true; }
	const int32 N = HostilesAt(Me->GetWorld(), P, F);
	if (N > 0) { Line = FString::Printf(TEXT("RESTANO %d NEMICI"), N); }
	else if (Progress > 0.f) { Line = TEXT("RESTA QUI: LO STATE PRENDENDO"); }
	else if (Body >= 0) { Line = FString::Printf(TEXT("RESTA QUI PER PRENDERLA: %s"), *EyeMoons::GiftText(Body)); }
	else { Line = KindOf(P.Type) == Camp ? FString::Printf(TEXT("RESTA QUI PER PRENDERLO, O ASSOLDALO DAL MERCANTE (%d DENTI)"), HirePrice) : FString(TEXT("RESTA QUI PER PRENDERLO")); }
	return true;
}

bool EyePosts::CanHire(const AEyeSurvivor* Me)
{
	FPlace P;
	return Me && EyeConquest::IsRunning(Me) && PlaceHere(Me, Me->GetActorLocation(), P) && KindOf(P.Type) == Camp && OwnerOf(Me, P.Id) != Me->GetFaction();
}

void EyePosts::Hire(AEyeSurvivor* Me)
{
	AEyeWar* War = AEyeWar::Get(Me);
	if (!War || !CanHire(Me)) { return; }
	if (!Me->GetInv().Take(EyeItems::Teeth, HirePrice)) { Me->ShowMessage(TEXT("NON HAI ABBASTANZA DENTI"), 2.f); return; }
	War->SendPostHire(Me);
	Me->ShowMessage(TEXT("ASSOLDATI: COMBATTONO PER LA TUA FAZIONE"), 3.f);
}

void EyePosts::MetroLines(const AEyeSurvivor* Me, TArray<FLine>& Out)
{
	Out.Reset();
	const EyeConquest::FLayout* L = EyeConquest::Get(Me);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	if (!L || !W || !Me) { return; }
	const int32 Here = EyeConquest::CityAt(Me, Me->GetActorLocation(), 0.f);
	if (Here < 0) { return; }
	for (int32 o : L->Cities[Here].Roads)
	{
		const EyeConquest::FCityInfo& CI = L->Cities[o];
		// la prima stazione della citta' accanto, partendo dal centro
		FPlace M;
		bool bFound = false;
		const int32 Span = CI.City.Radius / FGenerator::LotPitch + 1;
		for (int32 R = 0; R <= Span && !bFound; ++R)
		{
			for (int32 x = -R; x <= R && !bFound; ++x) { for (int32 y = -R; y <= R && !bFound; ++y) { if (FMath::Max(FMath::Abs(x), FMath::Abs(y)) == R) { bFound = W->GetGen().MetroAt(CI.City, x, y, M); } } }
		}
		if (!bFound) { continue; }
		FLine& X = Out.AddDefaulted_GetRef();
		X.City = o;
		X.Name = CI.Name;
		X.Owner = EyeConquest::CityGovernor(Me, o);
		// sul marciapiede, davanti al banco di mezzo
		X.At = FVector((M.Center.X - 7 + 3.5f) * VoxelSize, ((M.Center.Y - 7) + (M.Ground - M.Floor - 1) + 1 + 1.5f) * VoxelSize, M.Floor * VoxelSize + 20.f);
	}
}

void EyePosts::Ride(AEyeSurvivor* Me, const FLine& To)
{
	if (!Me) { return; }
	Me->CloseMenu();
	Me->Teleport(To.At);
	const bool bEnemy = To.Owner != Me->GetFaction();
	Me->ShowMessage(FString::Printf(TEXT("METRO: %s%s"), *To.Name, bEnemy ? TEXT(". SIETE DIETRO LE LINEE NEMICHE") : TEXT("")), 4.f);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Me)) { Bot->Say(bEnemy ? TEXT("Sbuchiamo in mezzo a loro, e non lo sanno. I generatori, in silenzio.") : TEXT("Prossima fermata, casa.")); }
	UE_LOG(LogTemp, Display, TEXT("EyePosts: metro fino a %s"), *To.Name);
}
