// EYE IN THE SKY - (Claude di Manu) LA FINE DELLA GUERRA INFINITA (regola di Manu, 29 dicembre 2026).
//
//  - A una fazione resta UN SOLO PIANETA: lo sanno tutti, e il fronte va li' (assedio finale). Se lo respinge, prende fiato e riserve.
//  - Perde anche quello: e' SCONFITTA. I suoi giocatori passano a un'altra fazione (tenendo il grado), o atterrano con un incrociatore e si
//    riprendono una citta': allora la fazione torna in guerra.
//  - Ne resta UNA: ha vinto la guerra. Podio, classifica, premio, e dopo 45 secondi comincia la guerra dopo, con la mappa da capo.
//    Il grado di ognuno e le guerre vinte da ogni fazione restano.
// Decide chi ospita (AEyeWar::WarEndTick, una volta al secondo); ogni computer fa le notizie e i premi del suo giocatore.
#include "Terra/EyeWarEnd.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeFrontPodium.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"

#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float EndLength = 45.f;
	struct FEnd
	{
		TWeakObjectPtr<UWorld> World;
		// chi ospita
		int32 Skip[3] = { -1, -1, -1 };   // dopo un assedio respinto: fino a questo fronte non ci si torna
		int32 Done = -1;
		// chi gioca qui
		bool bInit = false;
		uint8 Fate[3] = { 0, 0, 0 };
		uint8 Winner = 255;
		int32 WarNo = 0, KillsAt = 0;
		float PodiumT = 0.f, Hold = 0.f;
	};
	FEnd& End(const UObject* Ctx)
	{
		static FEnd D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FEnd(); D.World = Ctx->GetWorld(); }
		return D;
	}
	uint8& FateOf(FEyeNetFrontline& F, int32 s) { return s == 0 ? F.Fate0 : (s == 1 ? F.Fate1 : F.Fate2); }
	uint8& PeakOf(FEyeNetFrontline& F, int32 s) { return s == 0 ? F.Peak0 : (s == 1 ? F.Peak1 : F.Peak2); }
	int32& WarsOf(FEyeNetFrontline& F, int32 s) { return s == 0 ? F.Wars0 : (s == 1 ? F.Wars1 : F.Wars2); }
	/** Di chi e' una citta' per la guerra: quella dove si combatte il fronte resta di chi l'aveva finche' il fronte non finisce. */
	int32 Holder(const UObject* Ctx, const FEyeNetFrontline& F, int32 City)
	{
		return City == F.City && F.Stage != EyeFrontline::Pause ? (int32)F.Held : CityGovernor(Ctx, City);
	}
}

int32 EyeWarEnd::Fate(const UObject* Ctx, int32 Side)
{
	const FEyeNetFrontline* F = EyeFrontline::State(Ctx);
	return !F || Side < 0 || Side > 2 ? 0 : (Side == 0 ? F->Fate0 : (Side == 1 ? F->Fate1 : F->Fate2));
}

/** La citta' dell'ultimo assedio: la capitale se e' ancora loro, se no quella con piu' punti. */
int32 EyeWarEnd::LastCity(const UObject* Ctx, int32 Side)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	const FEyeNetFrontline* F = EyeFrontline::State(Ctx);
	const AEyeWar* War = AEyeWar::Get(Ctx);
	if (!L || !F || !War) { return -1; }
	const int32 Home = War->CapitalCity(Side);
	int32 Best = -1;
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		if (Holder(Ctx, *F, c) != Side) { continue; }
		if (c == Home) { return c; }
		if (L->Cities[c].NumPoints >= 4 && (Best < 0 || L->Cities[c].NumPoints > L->Cities[Best].NumPoints)) { Best = c; }
	}
	return Best;
}

int32 EyeWarEnd::SiegeFront(const UObject* Ctx, int32 After, int32 Round)
{
	const FEnd& D = End(Ctx);
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 s = (k + Round) % 3;
		if (Fate(Ctx, s) != 1 || Round < D.Skip[s]) { continue; }
		const int32 c = LastCity(Ctx, s);
		if (c >= 0 && c != After) { return c; }
	}
	return -1;
}

void AEyeWar::WarEndTick(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!L || !N || N->Frontline.City < 0) { return; }
	FEyeNetFrontline& F = N->Frontline;
	if (F.WarWinner < 3) { return; }
	FEnd& D = End(this);
	int32 Cities[3] = { 0, 0, 0 }, Planets[3] = { 0, 0, 0 }, Free = 0;
	for (const TArray<int32>& Of : L->PlanetCities)
	{
		int32 Mine[3] = { 0, 0, 0 };
		bool bFree = false;
		for (int32 c : Of)
		{
			const int32 G = Holder(this, F, c);
			if (G < 3 && G >= 0) { ++Mine[G]; }
			else if (L->Cities[c].NumPoints >= 6) { bFree = true; }
		}
		for (int32 s = 0; s < 3; ++s) { Cities[s] += Mine[s]; Planets[s] += Mine[s] > 0 ? 1 : 0; }
		Free += bFree ? 1 : 0;
	}
	// l'assedio appena finito e' stato respinto
	if (F.Stage == EyeFrontline::Pause && D.Done != F.Round)
	{
		D.Done = F.Round;
		if (F.Winner < 3 && FateOf(F, F.Winner) == 1 && F.Held == F.Winner)
		{
			const int32 s = F.Winner;
			D.Skip[s] = F.Round + 2;
			S.Goods[s] = FMath::Min(999, S.Goods[s] + 150);
			S.Reserve[s] += 200;
			Announce(FString::Printf(TEXT("I %s HANNO RESPINTO L'ASSEDIO FINALE: +150 RISORSE, +200 UOMINI DI RISERVA"), SideName(s)));
			UE_LOG(LogTemp, Display, TEXT("EyeFineGuerra: assedio dei %s respinto"), SideName(s));
		}
	}
	int32 Alive = 0, Last = -1;
	for (int32 s = 0; s < 3; ++s)
	{
		uint8& Fa = FateOf(F, s);
		uint8& Pk = PeakOf(F, s);
		Pk = (uint8)FMath::Clamp(FMath::Max((int32)Pk, Planets[s]), 0, 255);
		const bool bLast = Planets[s] == 1 && (Pk >= 2 || Free == 0);
		const uint8 Was = Fa;
		Fa = Cities[s] == 0 ? 2 : (bLast ? 1 : 0);
		if (Fa != Was)
		{
			if (Fa == 2) { Announce(FString::Printf(TEXT("I %s HANNO PERSO L'ULTIMO PIANETA: SONO SCONFITTI"), SideName(s))); }
			else if (Was == 2) { Announce(FString::Printf(TEXT("I %s HANNO RIPRESO UNA CITTA': TORNANO IN GUERRA"), SideName(s))); D.Skip[s] = F.Round + 2; }
			else if (Fa == 1) { Announce(FString::Printf(TEXT("AI %s RESTA UN SOLO PIANETA: E' L'ASSEDIO FINALE"), SideName(s))); }
			else { Announce(FString::Printf(TEXT("I %s HANNO ROTTO L'ASSEDIO FINALE"), SideName(s))); }
			UE_LOG(LogTemp, Display, TEXT("EyeFineGuerra: %s da %d a %d (%d citta' su %d pianeti, pianeti liberi %d)"), SideName(s), Was, Fa, Cities[s], Planets[s], Free);
		}
		if (Fa != 2) { ++Alive; Last = s; }
	}
	if (Alive != 1) { return; }
	// ne resta una: la guerra e' finita
	F.WarWinner = (uint8)Last;
	F.WarTime = S.Clock - F.WarBorn;
	++WarsOf(F, Last);
	if (F.Stage != EyeFrontline::Pause) { EyeFrontline::FillBest(F); }
	F.Winner = (uint8)Last;
	F.Stage = EyeFrontline::Pause;
	F.Left = EndLength;
	F.Event = EyeFrontline::NoEvent;
	S.Winner = (uint8)Last;
	S.Convoys.Reset();
	Announce(FString::Printf(TEXT("LA GALASSIA E' DEI %s! LA GUERRA %d E' FINITA"), SideName(Last), F.WarNo));
	UE_LOG(LogTemp, Display, TEXT("EyeFineGuerra: la guerra %d la vincono i %s dopo %.0f minuti; vinte %d %d %d"), F.WarNo, SideName(Last), F.WarTime / 60.f, F.Wars0, F.Wars1, F.Wars2);
	SaveFront();
}

/** La mappa da capo: ogni fazione sul suo pianeta. Restano il numero della guerra, le guerre vinte, il grado dei giocatori. */
void AEyeWar::NewWar(FEyeNetConquest& S)
{
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!N) { return; }
	FEyeNetFrontline& F = N->Frontline;
	const int32 Old = F.City;
	const float Clock = S.Clock;
	const TArray<FEyeNetAncient> Ancients = S.Ancients;
	InitState(S);
	S.Clock = Clock;   // gli orologi di tutto il resto continuano
	S.Ancients = Ancients;
	F.Fate0 = F.Fate1 = F.Fate2 = 0;
	F.Peak0 = F.Peak1 = F.Peak2 = 0;
	F.Win0 = F.Win1 = F.Win2 = 0;
	F.WarWinner = 255;
	F.WarBorn = Clock;
	++F.WarNo;
	End(this).Skip[0] = End(this).Skip[1] = End(this).Skip[2] = -1;
	BeginFront(S, EyeFrontline::NextFront(this, Old, 0));
	Announce(FString::Printf(TEXT("COMINCIA LA GUERRA %d: OGNI FAZIONE TORNA SUL SUO PIANETA"), F.WarNo));
	UE_LOG(LogTemp, Display, TEXT("EyeFineGuerra: comincia la guerra %d"), F.WarNo);
	SaveFront();
	Save();
}

// ----------------------------------------------------------------------
// Chi gioca qui
// ----------------------------------------------------------------------
/** La fazione viva con meno giocatori. */
int32 EyeWarEnd::Refuge(const AEyeSurvivor* P)
{
	TArray<AEyeSurvivor*> Who;
	EyeNet::Survivors(P, Who);
	int32 Num[3] = { 0, 0, 0 }, Best = -1;
	for (const AEyeSurvivor* A : Who) { if (A && A->GetFaction() < 3) { ++Num[A->GetFaction()]; } }
	for (int32 s = 0; s < 3; ++s) { if (s != P->GetFaction() && Fate(P, s) != 2 && (Best < 0 || Num[s] < Num[Best])) { Best = s; } }
	return Best;
}

bool EyeWarEnd::Join(AEyeSurvivor* P, int32 Side)
{
	UEyeSessions* Ses = P ? UEyeSessions::Get(P) : nullptr;
	if (!Ses || Side < 0 || Side > 2 || Side == P->GetFaction()) { return false; }
	const int32 Before = P->GetFaction();
	Ses->SetFaction(Side);
	if (!P->RestartAsFaction(true)) { Ses->SetFaction(Before); return false; }
	UE_LOG(LogTemp, Display, TEXT("EyeFineGuerra: passo dai %s ai %s, onore %d"), SideName(Before), SideName(Side), EyeFrontline::Honor());
	return true;
}

void EyeWarEnd::Local(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	const FEyeNetFrontline* F = EyeFrontline::State(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	const AEyeWar* War = AEyeWar::Get(Ctx);
	if (!F || !L || !War || !Me || Me->GetFaction() > 2) { return; }
	FEnd& D = End(Ctx);
	const int32 Mine = Me->GetFaction();
	UEyeSfx* Sx = UEyeSfx::Get(Ctx);
	if (!D.bInit)
	{
		D.bInit = true;
		for (int32 s = 0; s < 3; ++s) { D.Fate[s] = (uint8)Fate(Ctx, s); }
		D.Winner = F->WarWinner; D.WarNo = F->WarNo; D.KillsAt = Me->GetKills();
	}
	if (D.WarNo != F->WarNo)
	{
		D.WarNo = F->WarNo;
		D.KillsAt = Me->GetKills();
		for (uint8& X : D.Fate) { X = 0; }
		Me->ShowMessage(FString::Printf(TEXT("COMINCIA LA GUERRA %d: OGNI FAZIONE TORNA SUL SUO PIANETA. IL TUO GRADO RESTA"), F->WarNo), 8.f, true);
		if (Sx) { Sx->Play2D(TEXT("ship_horn"), 0.8f, 0.9f); }
	}
	for (int32 s = 0; s < 3; ++s)
	{
		const uint8 Now = (uint8)Fate(Ctx, s), Was = D.Fate[s];
		if (Now == Was) { continue; }
		D.Fate[s] = Now;
		const int32 C = LastCity(Ctx, s);
		const FString Pl = L->Cities.IsValidIndex(C) ? FString(Planet(L->Cities[C].Planet).Name) : FString();
		if (Now == 1 && s == Mine) { Me->ShowMessage(FString::Printf(TEXT("CI RESTA SOLO %s! IL PROSSIMO FRONTE E' QUI: SE CADE, SIAMO FUORI"), *Pl), 9.f, true); }
		else if (Now == 1) { Me->ShowMessage(FString::Printf(TEXT("AI %s RESTA SOLO %s: PARTE L'ASSEDIO FINALE"), SideName(s), *Pl), 8.f, true); }
		else if (Now == 2 && s != Mine && F->WarWinner > 2) { Me->ShowMessage(FString::Printf(TEXT("I %s SONO SCONFITTI   +50 ONORE"), SideName(s)), 8.f, true); EyeFrontline::GiveHonor(50); }
		if (Sx) { Sx->Play2D(Now == 2 ? TEXT("collapse") : TEXT("ship_horn"), 0.8f, Now == 2 ? 0.6f : 0.75f); }
	}
	if (D.Winner != F->WarWinner)
	{
		D.Winner = F->WarWinner;
		if (D.Winner < 3)
		{
			const bool bWon = D.Winner == Mine;
			if (AEyeTerraController* PC = Cast<AEyeTerraController>(Me->GetController())) { PC->Server_FrontScore(Me->GetKills() - D.KillsAt); }
			EyeFrontline::GiveHonor(bWon ? 400 : 150);
			EyeReward::Show(Ctx, EyeReward::Epic, bWon ? FString(TEXT("GUERRA VINTA!")) : FString::Printf(TEXT("HANNO VINTO I %s"), SideName(D.Winner)), bWon ? FString(TEXT("LA GALASSIA E' VOSTRA")) : FString(TEXT("LA PROSSIMA GUERRA RICOMINCIA DA CAPO")), SideColor(D.Winner), bWon ? 400 : 150, TEXT("ONORE"), Me->GetActorLocation(), 400000 + F->WarNo);
			if (Sx) { Sx->Play2D(TEXT("ship_horn"), 1.f, 0.6f); Sx->Play2D(TEXT("bell"), 0.8f, 0.7f); }
			D.PodiumT = 5.f;
		}
	}
	if (D.PodiumT > 0.f && (D.PodiumT -= Dt) <= 0.f) { AEyeFrontPodium::Open(Me); }
	// chi e' rimasto senza fazione: INVIO tenuto premuto, si passa a un'altra
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	const bool bOut = D.Fate[Mine] == 2 && F->WarWinner > 2 && !Me->IsInMenu() && !Me->IsDead();
	D.Hold = bOut && PC && (PC->IsInputKeyDown(EKeys::Enter) || PC->IsInputKeyDown(EKeys::Gamepad_Special_Left)) ? D.Hold + Dt : 0.f;
	if (D.Hold > 1.5f) { D.Hold = 0.f; Join(Me, Refuge(Me)); }
}

float EyeWarEnd::Holding(const UObject* Ctx) { return FMath::Clamp(End(Ctx).Hold / 1.5f, 0.f, 1.f); }

/** Vero: c'e' la classifica della guerra finita, il resto dello schermo del fronte non serve. */
bool AEyeTerraHUD::DrawWarEnd(AEyeSurvivor* P)
{
	const FEyeNetFrontline* F = EyeFrontline::State(this);
	const int32 Mine = P->GetFaction();
	if (!F || Mine > 2) { return false; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FLinearColor Panel(0.006f, 0.014f, 0.023f, 0.82f), Bone(0.92f, 0.88f, 0.8f), Gold(1.f, 0.78f, 0.36f);
	auto Time = [](float Sec) { const int32 M = FMath::RoundToInt(Sec / 60.f); return M >= 60 ? FString::Printf(TEXT("%d ORE E %d MINUTI"), M / 60, M % 60) : FString::Printf(TEXT("%d MINUTI"), FMath::Max(1, M)); };
	if (F->WarWinner < 3)
	{
		const float W = 860.f * U, H = 330.f * U, X = (SW - W) * 0.5f, Y = SH * 0.2f;
		const FLinearColor C = SideColor(F->WarWinner);
		DrawRect(Panel, X, Y, W, H);
		DrawRect(C, X, Y, W, 4.f * U);
		Text(FString::Printf(TEXT("LA GALASSIA E' DEI %s"), SideName(F->WarWinner)), SW * 0.5f, Y + 14.f * U, C, 1.25f * U, true);
		Text(FString::Printf(TEXT("GUERRA %d, DURATA %s"), F->WarNo, *Time(F->WarTime)), SW * 0.5f, Y + 62.f * U, Bone, 0.56f * U, true);
		const float Cx[4] = { X + 40.f * U, X + 300.f * U, X + 440.f * U, X + 580.f * U };
		Text(TEXT("FAZIONE"), Cx[0], Y + 98.f * U, Gold, 0.46f * U);
		Text(TEXT("FRONTI"), Cx[1], Y + 98.f * U, Gold, 0.46f * U);
		Text(TEXT("GUERRE"), Cx[2], Y + 98.f * U, Gold, 0.46f * U);
		Text(TEXT("IL MIGLIORE"), Cx[3], Y + 98.f * U, Gold, 0.46f * U);
		const int32 Win[3] = { F->Win0, F->Win1, F->Win2 }, Wars[3] = { F->Wars0, F->Wars1, F->Wars2 };
		TArray<int32> Order = { 0, 1, 2 };
		Order.Sort([&](int32 A, int32 B) { const int32 Va = (A == F->WarWinner ? 10000 : 0) + Win[A] * 10, Vb = (B == F->WarWinner ? 10000 : 0) + Win[B] * 10; return Va != Vb ? Va > Vb : A < B; });
		for (int32 k = 0; k < 3; ++k)
		{
			const int32 s = Order[k];
			const FEyeNetBest& B = s == 0 ? F->Best0 : (s == 1 ? F->Best1 : F->Best2);
			const float Yr = Y + (126.f + 44.f * k) * U;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, s == Mine ? 0.09f : 0.035f), X + 20.f * U, Yr, W - 40.f * U, 38.f * U);
			DrawRect(SideColor(s), X + 20.f * U, Yr, 5.f * U, 38.f * U);
			Text(FString::Printf(TEXT("%d  %s"), k + 1, SideName(s)), Cx[0], Yr + 5.f * U, SideColor(s), 0.74f * U);
			Text(FString::FromInt(Win[s]), Cx[1], Yr + 5.f * U, Bone, 0.74f * U);
			Text(FString::FromInt(Wars[s]), Cx[2], Yr + 5.f * U, Bone, 0.74f * U);
			Text(FString::Printf(TEXT("%s, %d"), *B.Name.Left(16), B.Points), Cx[3], Yr + 8.f * U, Bone, 0.56f * U);
		}
		Text(FString::Printf(TEXT("IL TUO GRADO RESTA: %s"), EyeFrontline::RankName()), SW * 0.5f, Y + 268.f * U, Gold, 0.56f * U, true);
		Text(FString::Printf(TEXT("LA GUERRA %d COMINCIA FRA %d SECONDI"), F->WarNo + 1, FMath::Max(0, FMath::CeilToInt(F->Left))), SW * 0.5f, Y + 296.f * U, Bone, 0.56f * U, true);
		return true;
	}
	if (EyeWarEnd::Fate(this, Mine) == 2)
	{
		const int32 To = EyeWarEnd::Refuge(P);
		const float W = 700.f * U, H = 104.f * U, X = (SW - W) * 0.5f, Y = SH * 0.64f;
		DrawRect(Panel, X, Y, W, H);
		DrawRect(SideColor(Mine), X, Y, W, 3.f * U);
		Text(FString::Printf(TEXT("I %s SONO SCONFITTI"), SideName(Mine)), SW * 0.5f, Y + 9.f * U, SideColor(Mine), 0.8f * U, true);
		if (To >= 0) { Text(FString::Printf(TEXT("TIENI PREMUTO INVIO: PASSI AI %s E TIENI IL TUO GRADO"), SideName(To)), SW * 0.5f, Y + 44.f * U, FLinearColor::White, 0.56f * U, true); }
		Text(TEXT("OPPURE FAI ATTERRARE UN INCROCIATORE E RIPRENDETE UNA CITTA'"), SW * 0.5f, Y + 72.f * U, Bone, 0.5f * U, true);
		if (const float K = EyeWarEnd::Holding(this); K > 0.f && To >= 0) { DrawRect(SideColor(To), X, Y + H - 5.f * U, W * K, 5.f * U); }
	}
	return false;
}

// ----------------------------------------------------------------------
// -EyeConquista -EyeConquistaTest -EyeFineGuerraTest
// ----------------------------------------------------------------------
void AEyeWar::WarEndTest(AEyeSurvivor* Me, float Dt)
{
	static int32 B = 0, Honor0 = 0, F = 0, E1 = 0, E2 = 0, No0 = 0, Shot = 0;
	static float T = 0.f;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!L || !N || N->Frontline.City < 0 || EyeNet::IsClient(this)) { return; }
	FEyeNetConquest& S = N->Conquest;
	FEyeNetFrontline& Fr = N->Frontline;
	T += Dt;
	Me->bGodMode = true;
	auto Say = [&](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeFineGuerraTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Snap = [](const TCHAR* A) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeFineGuerra_%s"), A), true, false); };
	auto Next = [&]() { ++B; T = 0.f; Shot = 0; };
	auto Give = [&](int32 Pl, int32 Side) { for (int32 c : L->PlanetCities[Pl]) { for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p) { if (S.Owners[p] != Side) { SetPointOwner(S, p, Side); } } } };
	switch (B)
	{
	case 0:
		if (T < 12.f || !Me->IsReady() || S.Goods.Num() < 3) { return; }
		F = Me->GetFaction(); E1 = (F + 1) % 3; E2 = (F + 2) % 3;
		Say(Fr.Fate0 + Fr.Fate1 + Fr.Fate2 == 0 && Fr.WarWinner > 2, TEXT("all'inizio nessuno e' sotto assedio"));
		for (int32 s = 0; s < 3; ++s) { UE_LOG(LogTemp, Display, TEXT("EyeFineGuerraTest: capitale dei %s, %s su %s, %d punti, %d citta' sul pianeta"), SideName(s), *L->Cities[HomeCity(s)].Name, *Planet(L->Cities[HomeCity(s)].Planet).Name, L->Cities[HomeCity(s)].NumPoints, L->PlanetCities[L->Cities[HomeCity(s)].Planet].Num()); }
		// tutti i pianeti liberi sono presi: a E1 non resta che il suo
		for (int32 Pl = 0; Pl < L->PlanetCities.Num(); ++Pl) { if (L->PlanetCities[Pl].Num() > 0 && L->Cities[L->PlanetCities[Pl][0]].StartOwner == Neutral && Pl != L->Cities[Fr.City].Planet) { Give(Pl, Pl % 2 ? F : E2); } }
		Fr.Peak0 = Fr.Peak1 = Fr.Peak2 = 2;
		Next();
		break;
	case 1:
		if (T < 2.5f) { return; }
		Say(EyeWarEnd::Fate(this, E1) == 1 && EyeWarEnd::Fate(this, F) == 0 && EyeWarEnd::Fate(this, E2) == 0, FString::Printf(TEXT("ai %s resta un solo pianeta"), SideName(E1)));
		Say(EyeFrontline::NextFront(this, Fr.City, Fr.Round) == HomeCity(E1), TEXT("il prossimo fronte e' la loro capitale"));
		if (Shot == 0) { Shot = 1; Snap(TEXT("1assedio")); }
		BeginFront(S, HomeCity(E1));
		Next();
		break;
	case 2:   // il fronte sulla capitale: la difende chi ce l'ha; presa in mezzo alla battaglia non conta finche' il fronte non finisce
		if (T < 9.f) { return; }
		{
			const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
			Say(G && G->Num >= 4 && Fr.Held == E1, FString::Printf(TEXT("il fronte e' sulla capitale, %d punti, la difendono i %s"), G ? G->Num : 0, Fr.Held < 3 ? SideName(Fr.Held) : TEXT("nessuno")));
			Say(G && EyeConquest::CoreHP(this, G->City) == 100, TEXT("col suo nucleo e lo scudo"));
			if (G) { for (int32 i = 0; i < G->Num; ++i) { SetPointOwner(S, G->First + i, F); } }
		}
		Next();
		break;
	case 3:
		if (T < 2.5f) { return; }
		if (Shot == 0) { Shot = 1; Snap(TEXT("2capitale")); Say(EyeWarEnd::Fate(this, E1) == 1, TEXT("a fronte aperto non sono ancora sconfitti")); Fr.Stage = EyeFrontline::Alert; Fr.Left = 0.5f; return; }
		if (T < 6.f) { return; }
		Say(EyeWarEnd::Fate(this, E1) == 2 && Fr.WarWinner > 2, TEXT("finito il fronte sono sconfitti, e la guerra continua fra due"));
		Give(L->Cities[HomeCity(E1)].Planet, E1);
		Next();
		break;
	case 4:
		if (T < 2.5f) { return; }
		Say(EyeWarEnd::Fate(this, E1) != 2, TEXT("ripresa una citta' tornano in guerra"));
		Give(L->Cities[HomeCity(E1)].Planet, F);
		Next();
		break;
	case 5:   // la mia fazione perde tutto: passo a un'altra
		if (T < 2.5f) { return; }
		for (int32 Pl = 0; Pl < L->PlanetCities.Num(); ++Pl) { if (L->PlanetCities[Pl].Num() > 0) { Give(Pl, Pl == L->Cities[HomeCity(E1)].Planet ? E1 : E2); } }
		BeginFront(S, EyeFrontline::NextFront(this, Fr.City, 0));
		Next();
		break;
	case 6:
		if (T < 14.f) { return; }
		if (Shot == 0) { Shot = 1; Say(EyeWarEnd::Fate(this, F) == 2, TEXT("la mia fazione e' sconfitta")); Snap(TEXT("3sconfitti")); return; }
		if (T < 16.f) { return; }
		Honor0 = EyeFrontline::Honor();
		{ const int32 To = EyeWarEnd::Refuge(Me); Say(EyeWarEnd::Join(Me, To) && Me->GetFaction() == To && EyeFrontline::Honor() == Honor0, FString::Printf(TEXT("sono passato ai %s, il grado e' rimasto (%d onore)"), To >= 0 ? SideName(To) : TEXT("?"), Honor0)); }
		Next();
		break;
	case 7:
		if (T < 14.f) { return; }
		Say(Me->IsReady() && !Me->IsDead(), TEXT("rinato con la fazione nuova"));
		Snap(TEXT("4nuova"));
		F = Me->GetFaction(); E1 = (F + 1) % 3; E2 = (F + 2) % 3;
		Honor0 = EyeFrontline::Honor(); No0 = Fr.WarNo;
		for (int32 Pl = 0; Pl < L->PlanetCities.Num(); ++Pl) { if (L->PlanetCities[Pl].Num() > 0) { Give(Pl, F); } }
		Fr.Held = (uint8)F;
		Next();
		break;
	case 8:
		if (T < 3.f) { return; }
		if (Shot == 0) { Shot = 1; Say(Fr.WarWinner == F && S.Winner == F, TEXT("resto io solo: la guerra e' vinta")); Say(EyeFrontline::Honor() >= Honor0 + 400, FString::Printf(TEXT("onore da %d a %d"), Honor0, EyeFrontline::Honor())); }
		if (Shot == 1 && T > 11.f) { Shot = 2; Say(AEyeFrontPodium::Live(this) != nullptr, TEXT("il podio")); Snap(TEXT("5podio")); }
		if (Shot == 2 && T > 25.f) { Shot = 3; Snap(TEXT("6classifica")); Fr.Left = FMath::Min(Fr.Left, 4.f); }
		if (Shot == 3 && T > 36.f)
		{
			int32 Mine = 0, Free = 0;
			for (uint8 O : S.Owners) { Mine += O == F ? 1 : 0; Free += O == Neutral ? 1 : 0; }
			Say(Fr.WarNo == No0 + 1 && Fr.WarWinner > 2 && Fr.Stage == EyeFrontline::War && Mine > 0 && Free > Mine, FString::Printf(TEXT("comincia la guerra %d: miei %d punti, liberi %d, vinte %d %d %d"), Fr.WarNo, Mine, Free, Fr.Wars0, Fr.Wars1, Fr.Wars2));
			Say(L->Cities[Fr.City].StartOwner == Neutral && EyeWarEnd::Fate(this, E1) == 0, TEXT("il fronte nuovo e' su un pianeta libero"));
			Snap(TEXT("7nuovaguerra"));
			Next();
		}
		break;
	case 9:
		if (T > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeFineGuerraTest: FINE")); Next(); FGenericPlatformMisc::RequestExit(false); }
		break;
	default: break;
	}
}
