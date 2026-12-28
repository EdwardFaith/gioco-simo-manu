// EYE IN THE SKY - (Claude di Manu) GLI OPERAI: si mandano SEMPRE, e si sceglie cosa devono rifare.
//
// F7 (o OPERAI dalla ruota) apre il pannello dei cantieri: tutte le cose rotte delle citta' dove tenete qualcosa, anche nei punti
// appena presi. Le caserme rase al suolo o coi muri rotti, i generatori degli scudi, le contraeree, i palazzi rovinati della citta'
// dove sei. Una squadra di otto scende in capsula, costruisce blocco per blocco (AEyeWar::BuildTick) e, finito un lavoro, passa a
// quello dopo. Non costano niente; ne lavorano al massimo tre squadre per citta': le altre chiamate spostano quelle che ci sono.
// Dove non c'e' nessuno a guardare il lavoro finisce da solo in un minuto.
#include "Terra/EyeCitizens.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeWar.h"

#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

using namespace EyeConquest;

namespace
{
	constexpr int32 CrewMen = 8, MaxCrews = 3;
	constexpr float FarTime = 60.f;

	struct FJobRow
	{
		int32 Arg = -1;      // il punto, o -2 - citta' per i palazzi
		int32 Kind = 0;      // AEyeWar::EJob; 5 i palazzi della citta'
		int32 City = -1;
		float Dist = 0.f;
		FString Name, What;
		int32 Done = -1;     // quanto e' gia' fatto (-1 non ci lavora nessuno)
	};

	void ListJobs(const AEyeWar* War, const AEyeSurvivor* P, TArray<FJobRow>& Out)
	{
		Out.Reset();
		const FLayout* L = EyeConquest::Get(War);
		if (!L || !P) { return; }
		const int32 Mine = P->GetFaction();
		const FVector At = P->GetActorLocation();
		const int32 Here = EyeTerra::PlanetAtWorld(At.X);
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			const int32 Job = War->JobAt(p, Mine);
			if (Job == AEyeWar::JobNone) { continue; }
			const FPoint& Pt = L->Points[p];
			FJobRow R;
			R.Arg = p;
			R.Kind = Job;
			R.City = Pt.City;
			R.Dist = FVector::Dist2D(Pt.BarracksFeet(), At) + (L->Cities[Pt.City].Planet == Here ? 0.f : 1e8f);
			R.Name = Pt.Name;
			const FEyeNetFront* F = EyeConquest::Front(War, p);
			const bool bWork = F && F->Builder == Mine;
			switch (Job)
			{
			case AEyeWar::JobRuin: R.What = TEXT("CASERMA RASA AL SUOLO"); if (bWork) { R.Done = F->Build; } break;
			case AEyeWar::JobShield: R.What = TEXT("SCUDO GIU'"); if (bWork) { R.Done = FMath::Max(ShieldHP(War, p), ShieldRepair(War, p)); } break;
			case AEyeWar::JobHeart: R.What = TEXT("GENERATORE DELLA CASERMA ROTTO"); if (bWork) { R.Done = FMath::Max(HeartHP(War, p), HeartRepair(War, p)); } break;
			case AEyeWar::JobWalls: R.What = FString::Printf(TEXT("MURI ROTTI, NE RESTA IL %d%%"), BarracksHP(War, p)); if (bWork) { R.Done = F->Build; } break;
			default: R.What = TEXT("CONTRAEREA ROTTA"); if (bWork) { R.Done = FlakHP(War, p); } break;
			}
			Out.Add(R);
		}
		// (Claude di Manu) i nuclei delle citta' che governiamo
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			const int32 Pt = c | AEyeWar::CoreBit;
			if (War->JobAt(Pt, Mine) == AEyeWar::JobNone) { continue; }
			FJobRow R;
			R.Arg = Pt;
			R.Kind = AEyeWar::JobCore;
			R.City = c;
			R.Dist = FVector::Dist2D(L->Cities[c].CoreFeet(), At) * 0.5f + (L->Cities[c].Planet == Here ? 0.f : 1e8f);   // il primo della lista
			R.Name = TEXT("NUCLEO DELLA CITTA'");
			const int32 Hp = CoreHP(War, c), Rep = CoreRepair(War, c);
			R.What = Hp > 0 ? FString::Printf(TEXT("IL NUCLEO E' AL %d%%: SE SI ROMPE CADE LO SCUDO"), Hp) : FString(TEXT("NUCLEO ROTTO: LO SCUDO DELLA CITTA' E' GIU'"));
			if (Rep > 0) { R.Done = Rep; }
			Out.Add(R);
		}
		const int32 City = CityAt(War, At, 25000.f);
		if (const AEyeCitizens* Ci = AEyeCitizens::Get(War); Ci && City >= 0)
		{
			bool bOurs = false;
			const FCityInfo& CI = L->Cities[City];
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { bOurs |= PointOwner(War, p) == Mine; }
			const int32 N = bOurs ? Ci->BrokenIn(City) : 0;
			if (N > 12)
			{
				FJobRow R;
				R.Arg = -2 - City;
				R.Kind = 5;
				R.City = City;
				R.Dist = 2000.f;
				R.Name = TEXT("PALAZZI E STRADE");
				R.What = FString::Printf(TEXT("%d BLOCCHI DA RIMETTERE A POSTO"), N);
				Out.Add(R);
			}
		}
		Out.Sort([](const FJobRow& A, const FJobRow& B) { return A.Dist < B.Dist; });
	}
}

/** Chi ospita: la squadra parte (By puo' mancare). */
bool AEyeWar::OrderWorkers(FEyeNetConquest& S, AEyeSurvivor* By, int32 F, int32 Arg, const FVector& From, FString& OutSay)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this, true);
	if (!L || !H) { return false; }
	if (Arg <= -2)
	{
		const int32 City = -2 - Arg;
		AEyeCitizens* Ci = AEyeCitizens::Get(this);
		if (!L->Cities.IsValidIndex(City) || !Ci) { return false; }
		Ci->OrderRepair(City);
		OutSay = FString::Printf(TEXT("GLI OPERAI RIMETTONO A POSTO I PALAZZI DI %s"), *L->Cities[City].Name);
		return true;
	}
	if (Arg < 0)
	{
		const int32 City = CityAt(this, From, 25000.f);
		Arg = City >= 0 ? NearestRuin(City, From, F) : -1;
	}
	if (JobAt(Arg, F) == JobNone) { OutSay = TEXT("QUI NON C'E' NIENTE DA RIFARE"); return false; }
	// (una caserma o il nucleo della citta')
	const struct { int32 City; FString Name; float Half; } Pt = { JobCity(Arg), JobName(Arg), JobHalf(Arg) };
	const FVector Feet = JobFeet(Arg);
	if (!Live.Contains(Pt.City))
	{
		FarJobs.Add(Arg, S.Clock + FarTime);
		OutSay = FString::Printf(TEXT("OPERAI IN VIAGGIO VERSO %s: FRA UN MINUTO E' RIFATTA"), *Pt.Name);
		return true;
	}
	// se in citta' ci sono nemici scendono con la scorta: due squadre che tengono il rettangolo
	int32 Foes = 0;
	for (int32 s = 0; s < Sides; ++s) { if (s != F && S.Garrison.IsValidIndex(Pt.City * Sides + s)) { Foes += S.Garrison[Pt.City * Sides + s]; } }
	// (gli operai mandati dal comandante arrivano da soli: chi chiama porta anche la scorta, se li' non c'e' nessuno di guardia)
	const bool bAlone = Foes > 0 && !H->HasGuardFor(Arg, F);
	UE_LOG(LogTemp, Display, TEXT("EyeOperai: punto %d, nemici in citta' %d, squadra gia' li' %d, serve la scorta %d"), Arg, Foes, H->HasWorkersFor(Arg, F) ? 1 : 0, bAlone ? 1 : 0);
	if (H->HasWorkersFor(Arg, F) && !bAlone) { OutSay = FString::Printf(TEXT("GLI OPERAI SONO GIA' A %s"), *Pt.Name); return false; }
	if (!H->HasWorkersFor(Arg, F) && H->CrewsIn(Pt.City, F) >= MaxCrews && H->RedirectWorkers(Pt.City, F, Arg))
	{
		OutSay = FString::Printf(TEXT("GLI OPERAI SI SPOSTANO A %s"), *Pt.Name);
		return true;
	}
	// scendono dalla parte di chi li ha chiamati (fra il generale e il cantiere)
	const FVector Toward = (From - Feet).GetSafeNormal2D();
	H->SendWorkers(Pt.City, F, Arg, CrewMen, Feet + (Toward.IsNearlyZero() ? FVector(1.f, 0.f, 0.f) : Toward) * (Pt.Half * 1.45f + 900.f), true, bAlone);
	Announce(FString::Printf(TEXT("GLI OPERAI DEI %s SCENDONO A %s%s"), SideName(F), *Pt.Name, bAlone ? TEXT(" CON LA SCORTA: DIFENDETELI") : TEXT("")), Feet, 60000.f);
	OutSay = FString::Printf(TEXT("OPERAI IN ARRIVO A %s"), *Pt.Name);
	(void)By;
	return true;
}

/** Le caserme lontane, dove non guarda nessuno: finito il minuto sono rifatte. Se intanto ci e' arrivato qualcuno, scendono davvero. */
void AEyeWar::FarJobsTick(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	for (auto It = FarJobs.CreateIterator(); It; ++It)
	{
		const int32 p = It.Key();
		if (p & CoreBit)
		{
			const int32 c = JobCity(p), Own = c >= 0 ? CityGovernor(this, c) : Neutral;
			if (Own > 2) { It.RemoveCurrent(); continue; }
			if (Live.Contains(c)) { FString Say; OrderWorkers(S, nullptr, Own, p, L->Cities[c].CoreFeet() + (L->Cities[c].Center() - L->Cities[c].CoreFeet()).GetSafeNormal2D() * 2000.f, Say); It.RemoveCurrent(); continue; }
			if (S.Clock < It.Value()) { continue; }
			if (S.Cores.IsValidIndex(c)) { S.Cores[c] = 100; CoreHPF.Remove(c); }
			It.RemoveCurrent();
			continue;
		}
		if (!L->Points.IsValidIndex(p) || !S.Owners.IsValidIndex(p) || S.Owners[p] > 2) { It.RemoveCurrent(); continue; }
		if (Live.Contains(L->Points[p].City))
		{
			FString Say;
			OrderWorkers(S, nullptr, S.Owners[p], p, L->Points[p].BarracksDoor(), Say);
			It.RemoveCurrent();
			continue;
		}
		if (S.Clock < It.Value()) { continue; }
		SetPointOwner(S, p, S.Owners[p]);   // (lontano: torna intera, col suo generatore)
		It.RemoveCurrent();
	}
}

// ----------------------------------------------------------------------
// Lo schermo: il pannello dei cantieri
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawWorkers(AEyeSurvivor* P)
{
	AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!War || !L) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FLinearColor Bone(0.86f, 0.82f, 0.72f), Dim(0.55f, 0.5f, 0.42f, 0.9f), Gold(1.f, 0.78f, 0.25f), Hot(1.f, 0.45f, 0.2f);
	const int32 Mine = P->GetFaction();
	const FLinearColor MC = SideColor(Mine);
	const float W = 1000.f * U, H = 800.f * U, X0 = (SW - W) * 0.5f, Y0 = (SH - H) * 0.5f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0, 0, SW, SH);
	DrawRect(FLinearColor(0.07f, 0.08f, 0.09f, 0.98f), X0 - 12.f * U, Y0 - 12.f * U, W + 24.f * U, H + 24.f * U);
	DrawRect(FLinearColor(0.012f, 0.02f, 0.026f, 0.98f), X0, Y0, W, H);
	DrawRect(MC, X0, Y0, W, 3.f * U);
	Text(TEXT("OPERAI"), X0 + 28.f * U, Y0 + 20.f * U, Gold, 0.85f * U);
	Text(TEXT("SCEGLI COSA RICOSTRUIRE: SCENDE UNA SQUADRA DI OTTO. LI PUOI MANDARE SEMPRE."), X0 + 28.f * U, Y0 + 62.f * U, Dim, 0.46f * U);
	KeyHints({ { TEXT("INVIO"), TEXT("il primo") }, { TEXT("ESC"), TEXT("chiudi") } }, X0 + W - 190.f * U, Y0 + 26.f * U, 0.46f * U);
	static TArray<FJobRow> All;
	static double Next = 0.0;
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now > Next || Next > Now + 1.0) { Next = Now + 0.4; ListJobs(War, P, All); }
	float Y = Y0 + 104.f * U;
	const float RowH = 72.f * U, X = X0 + 28.f * U, ListW = W - 56.f * U;
	if (All.Num() == 0)
	{
		Text(TEXT("NON C'E' NIENTE DI ROTTO NELLE VOSTRE CITTA'."), X, Y + 20.f * U, Bone, 0.6f * U);
		Text(TEXT("QUANDO CONQUISTI UNA CASERMA RASA AL SUOLO LA TROVI QUI, E GLI OPERAI LA RIFANNO."), X, Y + 54.f * U, Dim, 0.46f * U);
	}
	int32 Go = MIN_int32;
	for (int32 i = 0; i < FMath::Min(8, All.Num()); ++i, Y += RowH + 8.f * U)
	{
		const FJobRow& R = All[i];
		const bool bHover = MouseX >= X && MouseX <= X + ListW && MouseY >= Y && MouseY <= Y + RowH;
		const FLinearColor KC = R.Kind == AEyeWar::JobRuin ? Hot : (R.Kind == AEyeWar::JobShield || R.Kind == AEyeWar::JobCore ? FLinearColor(0.35f, 0.7f, 1.f) : (R.Kind == 5 ? Bone : Gold));
		DrawRect(bHover ? FLinearColor(0.07f, 0.11f, 0.12f, 1.f) : FLinearColor(0.028f, 0.042f, 0.05f, 0.96f), X, Y, ListW, RowH);
		DrawRect(KC, X, Y, 6.f * U, RowH);
		Text(R.Name, X + 20.f * U, Y + 6.f * U, FLinearColor::White, 0.6f * U);
		const FString Where = R.Dist > 1e7f ? FString::Printf(TEXT("%s, SU %s"), *L->Cities[R.City].Name, *EyeTerra::Planet(L->Cities[R.City].Planet).Name) : FString::Printf(TEXT("%s, %.0f m"), *L->Cities[R.City].Name, R.Dist / 100.f);
		Text(Where, X + 32.f * U + TextWidth(R.Name, 0.6f * U), Y + 12.f * U, Dim, 0.42f * U);
		if (R.Done >= 0)
		{
			Text(FString::Printf(TEXT("OPERAI AL LAVORO  %d%%"), R.Done), X + 20.f * U, Y + 34.f * U, MC, 0.48f * U);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X + 20.f * U, Y + 58.f * U, 420.f * U, 6.f * U);
			DrawRect(MC, X + 20.f * U, Y + 58.f * U, 420.f * U * FMath::Clamp(R.Done / 100.f, 0.f, 1.f), 6.f * U);
		}
		else { Text(R.What, X + 20.f * U, Y + 38.f * U, KC, 0.48f * U); }
		if (Button(X + ListW - 236.f * U, Y + 13.f * U, 218.f * U, RowH - 26.f * U, R.Done >= 0 ? TEXT("CI SONO GIA'") : TEXT("MANDALI QUI"), R.Done < 0, MC) || (bHover && bClick && R.Done < 0)) { Go = R.Arg; }
	}
	if (All.Num() > 8) { Text(FString::Printf(TEXT("E ALTRI %d PIU' LONTANI"), All.Num() - 8), X, Y + 2.f * U, Dim, 0.46f * U); }
	const APlayerController* PC = GetOwningPlayerController();
	if (Go == MIN_int32 && PC && PC->WasInputKeyJustPressed(EKeys::Enter)) { for (const FJobRow& R : All) { if (R.Done < 0) { Go = R.Arg; break; } } }
	if (Go != MIN_int32) { bClick = false; War->IssueOrder(EyeGeneral::Workers, Go); P->CloseMenu(); }
}
