// EYE IN THE SKY - (Claude di Manu) LA PROVA DELLE REGOLE DI STRATEGIA: -EyeConquista -EyeStrategiaTest -EyeWarReset (senza -EyeConquistaTest).
// I nuclei delle capitali, la citta' dei predoni senza nucleo, il palazzo, il nucleo di chi conquista, i punti comando, il giro dei fronti, l'incursione.
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "EngineUtils.h"
#include "Terra/EyeAncients.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::StrategyTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f;
	static int32 Step = 0, Bad = 0, Good = 0, Shots = 0, Reserve0 = 0;
	static FHoldings Start;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	AEyeHorde* Hd = AEyeHorde::Get(this);
	const int32 F = Me->GetFaction(), R = (F + 1) % 3;
	T += Dt; ST += Dt;
	if (!L || !NS || !W || !G || !Hd || F > 2 || T < 16.f || Step >= 99 || EyeNet::IsClient(this)) { return; }
	Me->bGodMode = Step != 9;   // (al passo 9 deve poter morire)
	FEyeNetConquest& S = NS->Conquest;
	auto Say = [&](bool bOk, const FString& What) { (bOk ? Good : Bad) += 1; UE_LOG(LogTemp, Display, TEXT("EyeStrategia: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *What); };
	auto Next = [&]() { ++Step; ST = 0.f; };
	auto At = [&](float Sec) { return ST > Sec && ST - Dt <= Sec; };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Strategia_%02d_%s"), Shots++, N), true, false); };
	auto Look = [&](const FVector& P) { const FRotator Rt = (P - Me->GetEye()).Rotation(); Me->SetView(Rt.Yaw, Rt.Pitch); };
	const int32 City = NS->Frontline.City, Palace = G->First, Home = HomeCity(F);
	auto Tell = [&](const FHoldings& X) { return FString::Printf(TEXT("pianeti %d, citta' %d, fronte %d: +%d ogni dieci minuti, massimo %d, %d squadre, %d carri, riserva %d (+%d)"), X.Planets, X.Cities, X.Front, X.Grant(), X.MaxPoints(true), X.Squads(), X.Tanks(), X.MaxReserve(), X.ReserveGrow()); };
	/** Da' a Side N caserme del fronte, partendo dal suo quartiere e andando avanti per collegamenti. */
	auto Give = [&](int32 Side, int32 N)
	{
		TArray<int32> Open; Open.Add(G->Home[Side]);
		for (int32 k = 0; k < Open.Num() && N > 0; ++k)
		{
			const int32 i = Open[k];
			if (i != 0) { SetPointOwner(S, G->First + i, Side); --N; }
			for (int32 o : G->Links[i]) { if (o != 0) { Open.AddUnique(o); } }
		}
	};
	static int32 Jump = 0, Far = -1;   // Far: la citta' dell'altro pianeta (passi 7 e 10)
	if (static bool bOnce = true; bOnce) { bOnce = false; FParse::Value(FCommandLine::Get(), TEXT("EyeStrategiaDa="), Jump); if (Jump > 0) { Step = Jump; ST = 0.f; EyeFrontline::GoToWar(Me); return; } }
	switch (Step)
	{
	case 0:   // com'e' il mondo all'inizio
	{
		for (int32 f = 0; f < 3; ++f)
		{
			const int32 H = HomeCity(f);
			Say(HasCore(this, H) && CityShield(this, H) && CoreHP(this, H) == 100 && CityGovernor(this, H) == f, FString::Printf(TEXT("la capitale dei %s (%s) ha il nucleo e lo scudo"), SideName(f), *L->Cities[H].Name));
		}
		int32 Robbed = 0, Wrong = 0;
		for (int32 c = 0; c < L->Cities.Num(); ++c) { if (CityGovernor(this, c) == Neutral) { ++Robbed; Wrong += HasCore(this, c) || CityShield(this, c) || CoreHP(this, c) != 0 ? 1 : 0; } }
		Say(Robbed > 0 && Wrong == 0, FString::Printf(TEXT("le %d citta' dei predoni (su %d) sono senza nucleo e senza scudo (sbagliate %d)"), Robbed, L->Cities.Num(), Wrong));
		const EyeCityShield::FDome D = EyeCityShield::Shape(this, City);
		const FVector Out(1.f, 0.f, 0.f), From = D.C + Out * (D.R + 900.f) + FVector(0.f, 0.f, 300.f);
		FVector To = D.C + Out * (D.R - 900.f) + FVector(0.f, 0.f, 300.f);
		Say(CityGovernor(this, City) == Neutral && !EyeCityShield::Wall(this, From, To, 180.f, F, true, nullptr), TEXT("nella citta' dei predoni i mezzi entrano"));
		Say(EyeFrontline::Besieging(this, F), TEXT("le trincee ci sono anche contro i predoni"));
		int32 Have = 0, Need = 0;
		EyeFrontline::PalaceGate(this, F, Have, Need);   // (prima: gli argomenti di Say si calcolano dall'ultimo)
		Say(EyeFrontline::PalaceGate(this, F, Have, Need) == EyeFrontline::GateBarracks && !EyeFrontline::CanTake(this, Palace, F), FString::Printf(TEXT("il palazzo e' chiuso: servono %d caserme su %d, ne abbiamo %d"), Need, G->Num - 1, Have));
		Start = Holdings(this, F, true);
		Say(Start.Planets == 1 && !Start.bRaided && FMath::RoundToInt(GetMaxCP()) == Start.MaxPoints(true) && FMath::RoundToInt(CP) == Start.Grant() && FMath::Abs(NextGrant(this) + S.Clock - GrantEvery) < 1.f, FString::Printf(TEXT("all'inizio: %s (punti %.1f su %.1f, prossimi fra %.1f, orologio %.1f)"), *Tell(Start), CP, GetMaxCP(), NextGrant(this), S.Clock));
		Me->Teleport(L->Cities[Home].CoreFeet() + (L->Cities[Home].Center() - L->Cities[Home].CoreFeet()).GetSafeNormal2D() * 2600.f + FVector(0.f, 0.f, 200.f));
		Next();
		break;
	}
	case 1:   // la capitale, il nucleo da vicino e la cupola
	{
		const FVector Core = L->Cities[Home].CoreFeet(), In = (L->Cities[Home].Center() - Core).GetSafeNormal2D();
		static const bool bFoto = !FParse::Param(FCommandLine::Get(), TEXT("nullrhi"));
		if (!bFoto) { Next(); break; }
		if (At(9.f)) { FVector P = Core + In * 2400.f; P.Z = W->GroundZ(P) + 60.f; Me->Teleport(P); }
		Look(Core + FVector(0.f, 0.f, 700.f));
		if (At(12.f)) { Shot(TEXT("capitale_nucleo")); }
		if (At(13.f)) { FVector P = Core - In * 2400.f + FVector(-In.Y, In.X, 0.f) * 900.f; P.Z = W->GroundZ(P) + 60.f; Me->Teleport(P); }
		if (At(17.f)) { Shot(TEXT("capitale_nucleo2")); }
		if (At(18.f)) { FVector P = L->Cities[Home].Center() - In * (L->Cities[Home].Radius() + 9000.f); P.Z = W->GroundZ(P) + 1500.f; Me->Teleport(P); }
		if (ST > 18.f) { Look(L->Cities[Home].Center() + FVector(0.f, 0.f, 6000.f)); }
		if (At(23.f)) { Shot(TEXT("capitale_cupola")); }
		if (ST > 24.f) { Next(); }
		break;
	}
	case 2:   // si va al fronte: le caserme, poi il palazzo
	{
		if (At(Dt * 0.5f) || ST <= Dt) { EyeFrontline::GoToWar(Me); }
		if (ST < 14.f) { break; }
		Shot(TEXT("fronte_predoni"));
		int32 Have = 0, Need = 0;
		EyeFrontline::PalaceGate(this, F, Have, Need);
		Give(F, Need);
		Have = Need;
		Say(EyeFrontline::PalaceGate(this, F, Have, Need) == EyeFrontline::GateOpen && EyeFrontline::CanTake(this, Palace, F), FString::Printf(TEXT("con %d caserme il palazzo si apre"), Have));
		CapturePoint(S, Palace, F);
		Say(HasCore(this, City) && !CityShield(this, City) && CoreRepair(this, City) > 0 && CityGovernor(this, City) == F, TEXT("preso il palazzo la citta' e' nostra e il nucleo e' in costruzione"));
		Next();
		break;
	}
	case 3:
		if (FMath::FloorToInt(ST) != FMath::FloorToInt(ST - Dt)) { Hd->ClearFoes(L->Cities[City].CoreFeet(), 6000.f, F); }
	{
		static float Up = 0.f;   // le cupole si rileggono una volta a fotogramma: si guarda un attimo dopo
		Up = CityShield(this, City) ? Up + Dt : 0.f;
		if (Up > 0.3f || ST > 60.f)
		{
			Up = 0.f;
			Say(CityShield(this, City), FString::Printf(TEXT("il nucleo si finisce da solo in %.0f s (nella prova dieci volte piu' in fretta) e lo scudo si alza"), ST));
			// l'altra fazione: col nostro nucleo in piedi il palazzo non si prende
			for (int32 i = 1; i < G->Num; ++i) { SetPointOwner(S, G->First + i, R); }
			int32 Have = 0, Need = 0;
			EyeFrontline::PalaceGate(this, R, Have, Need);
			Say(EyeFrontline::PalaceGate(this, R, Have, Need) == EyeFrontline::GateCore && !EyeFrontline::CanTake(this, Palace, R), FString::Printf(TEXT("i %s hanno %d caserme ma il palazzo no: prima il nucleo"), SideName(R), Have));
			const EyeCityShield::FDome D = EyeCityShield::Shape(this, City);
			const FVector From = D.C + FVector(D.R + 900.f, 0.f, 300.f);
			FVector To = D.C + FVector(D.R - 900.f, 0.f, 300.f), To2 = To;
			Say(EyeCityShield::Wall(this, From, To, 180.f, R, true, nullptr) && !EyeCityShield::Wall(this, From, To2, 180.f, F, true, nullptr), TEXT("lo scudo ferma i mezzi loro e non i nostri"));
			DamageCore(S, City, 1e7f, R);
			Say(!CityShield(this, City) && EyeFrontline::CanTake(this, Palace, R), TEXT("rotto il nucleo lo scudo cade e il palazzo si puo' prendere"));
			CapturePoint(S, Palace, R);
			Say(CityGovernor(this, City) == R && CoreRepair(this, City) > 0, TEXT("preso il palazzo il nucleo in costruzione e' il loro"));
			Next();
		}
		break;
	}
	case 4:   // i pianeti: piu' ne hai, piu' chiami
	{
		int32 Given = 0;
		for (int32 Pl = 0; Pl < L->PlanetCities.Num() && Given < 5; ++Pl)
		{
			if (L->PlanetCities[Pl].Num() == 0 || PlanetOwner(this, Pl) != Neutral) { continue; }
			for (int32 c : L->PlanetCities[Pl]) { for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p) { SetPointOwner(S, p, F); } S.Cores[c] = 100; }
			++Given;
		}
		const FHoldings Now = Holdings(this, F, true);
		Say(Now.Planets == Start.Planets + Given && Now.Grant() > Start.Grant() * 3 / 2 && Now.MaxPoints(true) > Start.MaxPoints(true) && Now.Squads() > Start.Squads() && Now.Tanks() > Start.Tanks(), FString::Printf(TEXT("con %d pianeti in piu': %s"), Given, *Tell(Now)));
		// il giro dei fronti
		const int32 A = EyeFrontline::NextFront(this, City, 0), B = EyeFrontline::NextFront(this, City, 2);
		Say(L->Cities.IsValidIndex(A) && A != City && CityGovernor(this, A) == Neutral, FString::Printf(TEXT("il fronte dopo e' un pianeta libero (%s)"), A >= 0 ? *L->Cities[A].Name : TEXT("-")));
		Say(L->Cities.IsValidIndex(B) && B != City && CityGovernor(this, B) == F, FString::Printf(TEXT("il terzo e' un pianeta di chi sta vincendo (%s)"), B >= 0 ? *L->Cities[B].Name : TEXT("-")));
		// l'incursione nella capitale
		DamageCore(S, Home, 1e7f, R);
		const FHoldings Hit = Holdings(this, F, true);
		Say(Hit.bRaided && Hit.Grant() == Now.Grant() / 2 && !CityShield(this, Home), FString::Printf(TEXT("rotto il nucleo della capitale i punti comando vanno a meta' (+%d)"), Hit.Grant()));
		// i rinforzi chiamati davvero
		S.Reserve[F] = 300;
		Reserve0 = S.Reserve[F];
		CP = 100.f;
		const FVector Fw = Me->GetActorForwardVector().GetSafeNormal2D();
		const bool bOk = OrderAt(EyeGeneral::Reinforce, Me->GetActorLocation() + Fw * 1500.f);
		Say(bOk && Reserve0 - S.Reserve[F] == Hit.Squads() * 12, FString::Printf(TEXT("chiamati %d uomini (la riserva va da %d a %d)"), Hit.Squads() * 12, Reserve0, S.Reserve[F]));
		Reserve0 = S.Reserve[F];
		Next();
		break;
	}
	case 5:
		if (At(6.f)) { Shot(TEXT("rinforzi")); }
		if (ST > 14.f && (S.Cores[Home] == 100 || ST > 60.f))
		{
			Say(S.Reserve[F] > Reserve0, FString::Printf(TEXT("la riserva ricresce da sola (da %d a %d)"), Reserve0, S.Reserve[F]));
			Say(CoreHP(this, Home) == 100 && !Holdings(this, F, true).bRaided, FString::Printf(TEXT("il nucleo della capitale si rifa' da solo in %.0f s (nella prova piu' in fretta) e i punti tornano pieni"), ST));
			// la consegna: dieci minuti dopo
			CP = 0.f;
			S.Clock = GrantEvery * (FMath::FloorToInt(S.Clock / GrantEvery) + 1) + 0.5f;
			BeginFront(S, EyeFrontline::NextFront(this, City, 2));
			Next();
		}
		break;
	case 6:   // il fronte su un pianeta conquistato
		if (ST < 3.f) { break; }
		{
			Say(CP >= 100.f && CPBeat >= 1, FString::Printf(TEXT("passati dieci minuti arrivano i punti comando: %d"), FMath::FloorToInt(CP)));
			int32 Ours = 0;
			for (int32 i = 0; i < G->Num; ++i) { Ours += PointOwner(this, G->First + i) == F ? 1 : 0; }
			Say(Ours == G->Num && CityShield(this, City) && S.Garrison[City * Sides + F] > S.Garrison[City * Sides + R], FString::Printf(TEXT("il fronte su %s, nostra: %d punti su %d, nucleo e scudo accesi, piu' uomini a difenderla"), *L->Cities[City].Name, Ours, G->Num));
			Say(!EyeFrontline::Besieging(this, F) && EyeFrontline::Besieging(this, R) && EyeFrontline::CanTake(this, G->First + G->Home[R], R), TEXT("noi difendiamo, gli altri assediano e possono cominciare dal loro quartiere"));
		}
		Next();
		break;
	case 7:   // le case base: gli incrociatori a terra
	{
		static float Pay = 0.f;
		using namespace EyeFrontline;
		if (ST < 6.f) { break; }
		if (At(6.f))
		{
			Say(BaseUp(this, City, 0) && BaseUp(this, City, 1) && BaseUp(this, City, 2), TEXT("al fronte le tre fazioni hanno il loro incrociatore a terra"));
			int32 C2 = -1; FVector P2; FString Why;
			const bool bIn = LandingSpot(this, R, L->Cities[City].Center(), C2, P2, &Why);
			Say(!bIn, FString::Printf(TEXT("in citta' non si atterra (%s)"), *Why));
			// un pianeta libero dove non siamo mai stati
			for (int32 c = 0; c < L->Cities.Num() && Far < 0; ++c) { if (L->Cities[c].Planet != L->Cities[City].Planet && L->Cities[c].StartOwner == Neutral && CityGovernor(this, c) == Neutral && L->Cities[c].NumPoints > 3 && PlanetOwner(this, L->Cities[c].Planet) == Neutral) { Far = c; } }
			const FCityInfo& CI = L->Cities[Far];
			FString Err;
			bool bLand = false;
			for (int32 a = 0; a < 24 && !bLand; ++a)
			{
				const FVector Dir = FRotator(0.f, a * 15.f, 0.f).Vector();
				bLand = LandingSpot(this, F, CI.Center() + Dir * (CI.Radius() + 26000.0), C2, P2, &Err) && C2 == Far;
			}
			CP = 100.f;
			Pay = OrderCost(EyeGeneral::Cruiser, P2);
			const bool bCalled = bLand && OrderAt(EyeGeneral::Cruiser, P2);
			Say(bCalled && Pay == FirstCost && FMath::IsNearlyEqual(CP, 100.f - FirstCost, 2.f) && BaseIn(this, Far, F), FString::Printf(TEXT("chiamato l'incrociatore su %s, a %s: costa %.0f (%s)"), *EyeTerra::Planet(CI.Planet).Name, *CI.Name, Pay, *Err));
		}
		if (At(11.f))
		{
			const FGraph* X = GraphOf(this, Far);
			Say(BaseUp(this, Far, F) && X && X->Has[F] && !X->Has[R] && S.Garrison[Far * Sides + F] > 0, FString::Printf(TEXT("a terra: %s ha il suo campo, il corridoio e %d uomini"), *L->Cities[Far].Name, S.Garrison[Far * Sides + F]));
			TArray<int32> All;
			SpawnChoices(Me, All);
			const int32 Code = BaseCode - Far * 2;
			Say(All.Contains(-1) && All.Contains(Code), FString::Printf(TEXT("%d posti dove rinascere, anche l'incrociatore lontano (%s)"), All.Num(), *SpawnName(Me, Code)));
			SetPick(Me, Code);
			FVector Feet; float Yaw = 0.f; FString Name;
			const bool bSpot = SpawnSpot(Me, Feet, Yaw, Name);
			Say(SpawnPick(Me) == Code && bSpot && FVector::Dist2D(Feet, BaseIn(this, Far, F)->At) < 4000.f, FString::Printf(TEXT("scelto l'incrociatore lontano si rinasce li' (%s)"), *Name));
			Me->Teleport(FVector(BaseIn(this, Far, F)->At) + FVector(0.f, 0.f, 300.f));
		}
		if (At(24.f)) { Look(L->Cities[Far].Center()); }
		if (At(26.f)) { Shot(TEXT("campo_verso_citta")); }
		// le foto dall'alto: sospesi, col campo davanti e lo scafo dietro; poi di fianco
		if (ST > 26.2f && ST < 34.f)
		{
			const FVector B = BaseIn(this, Far, F)->At, To = (L->Cities[Far].Center() - B).GetSafeNormal2D(), Rt(-To.Y, To.X, 0.f);
			const FVector Eye = ST < 30.6f ? B + To * 9000.f + Rt * 5000.f + FVector(0.f, 0.f, 7000.f) : B - To * 20000.f + Rt * 45000.f + FVector(0.f, 0.f, 16000.f);
			Me->Teleport(Eye);
			Look(ST < 30.6f ? B - To * 7000.f + FVector(0.f, 0.f, 1500.f) : B - To * 26000.f + FVector(0.f, 0.f, 6000.f));
		}
		if (At(30.f)) { Shot(TEXT("incrociatore_a_terra")); }
		// ogni struttura si rompe a cubetti: lo scafo della casa base, coi colpi veri di un razzo
		if (At(30.5f))
		{
			AEyeSkyWar* Sky = AEyeSkyWar::Get(this);
			auto Cells = [Sky]() { int32 N = 0; TInlineComponentArray<UEyeBlockMesh*> Ms(Sky); for (const UEyeBlockMesh* M : Ms) { if (!M) { continue; } N += M->NumCells() * 64; for (const TPair<FIntVector, uint64>& P : M->Left) { if (M->Cells.Contains(P.Key)) { N -= 64 - (int32)FMath::CountBits(P.Value); } } } return N; };   // (ogni cubo ne ha 64 piccoli)
			const FVector Eye = Me->GetEye(), Dir = ((Sky ? Sky->GetCapitalCenter(F) : Eye + FVector(1.f, 0.f, 0.f)) - Eye).GetSafeNormal();
			const int32 Was = Sky ? Cells() : 0;
			int32 Hits = 0;
			for (int32 k = 0; k < 6 && Sky; ++k) { FVector Hit; if (Sky->RayHit(Eye, (Dir + FVector(0.f, 0.f, k * 0.01f)).GetSafeNormal(), 90000.f, Hit)) { Sky->TakeShot(Hit, true, 900.f); ++Hits; } }
			Say(Hits > 0 && Cells() < Was, FString::Printf(TEXT("lo scafo a terra si rompe a cubetti: %d colpi, da %d a %d"), Hits, Was, Sky ? Cells() : 0));
		}
		if (At(33.5f)) { Shot(TEXT("incrociatore_di_fianco")); }
		if (At(31.f))
		{
			Say(Here(Me) == Far, TEXT("qui si combatte per la citta' di questo pianeta, non per il fronte"));
			int32 Cars = 0;
			TArray<int32> All;
			SpawnChoices(Me, All);
			for (int32 p : All) { Cars += p <= CarCode ? 1 : 0; }
			Say(Cars > 0, FString::Printf(TEXT("vicino ai mezzi del campo si puo' rinascere (%d)"), Cars));
			Say(Besieging(this, F, Far) && EyeFrontline::CanTake(this, GraphOf(this, Far)->First + GraphOf(this, Far)->Home[F], F), TEXT("da qui parte l'assedio: la prima caserma si puo' prendere"));
			// il secondo incrociatore: costa molto, il terzo non c'e'
			const FVector C = L->Cities[Far].Center(), B0 = BaseIn(this, Far, F)->At;
			int32 C2 = -1; FVector P2; FString Err;
			bool bLand = false;
			for (int32 a = 1; a < 23 && !bLand; ++a) { bLand = LandingSpot(this, F, C + FRotator(0.f, a * 15.f, 0.f).RotateVector((B0 - C).GetSafeNormal2D()) * (L->Cities[Far].Radius() + 26000.0), C2, P2, &Err); }
			CP = 100.f;
			const bool bPoor = OrderAt(EyeGeneral::Cruiser, P2);
			CP = 260.f; S.Goods[F] = 200;
			const bool bRich = bLand && OrderAt(EyeGeneral::Cruiser, P2);
			Say(!bPoor && bRich && CP < 70.f && NextSlot(this, L->Cities[Far].Planet, F) == -1, FString::Printf(TEXT("il secondo incrociatore vuole %.0f punti: con 100 no, con 260 si'; il terzo mai (%s)"), SecondCost, *Err));
		}
		static bool bDrove = false;
		if (ST > 37.f && !bDrove) { bDrove = true; Step = 10; ST = 0.f; break; }   // prima la si guida, poi si torna qui
		if (At(38.f))
		{
			// il palazzo: preso quello, il pianeta e' nostro
			const FGraph* X = GraphOf(this, Far);
			for (int32 i = 1; i < X->Num; ++i) { SetPointOwner(S, X->First + i, F); }
			CapturePoint(S, X->First, F);
			Say(PlanetOwner(this, L->Cities[Far].Planet) == F, FString::Printf(TEXT("preso il palazzo di %s il pianeta e' nostro"), *L->Cities[Far].Name));
			BaseLost(Far, F, 0);
			TArray<int32> All;
			SpawnChoices(Me, All);
			Say(!All.Contains(BaseCode - Far * 2), TEXT("abbattuto l'incrociatore, li' non si rinasce piu'"));
			Next();
		}
		break;
	}
	case 10:   // la casa base si guida: su, altrove, giu'; e se chi guida la lascia torna dov'era (Terra/EyeCruiserDrive.cpp)
	{
		using namespace EyeFrontline;
		AEyeSkyWar* Sky = AEyeSkyWar::Get(this);
		static FVector Camp0 = FVector::ZeroVector, Ship0 = FVector::ZeroVector;
		static int32 Phase = 0, Turn = 2;
		static float PT = 0.f;
		const FEyeNetBase* B = nullptr;
		for (const FEyeNetBase& O : S.Bases) { if (O.Side == F && O.Slot == 0 && L->Cities[O.City].Planet == L->Cities[Far].Planet) { B = &O; } }
		PT += Dt;
		auto Go = [&]() { ++Phase; PT = 0.f; };
		auto Board = [&]() { FVector P = HelmSpot(this, *B); P.Z = W->GroundZ(P) + 60.f; Me->Teleport(P); };
		if (!Sky || !B || ST > 150.f) { Say(false, FString::Printf(TEXT("la casa base si guida (ferma alla parte %d)"), Phase)); Step = 7; ST = 37.5f; break; }
		TArray<int32> All;
		if (Phase == 0) { Board(); Camp0 = B->At; Ship0 = Sky->GetCapitalCenter(F); Go(); break; }
		if (Phase == 1 && PT > 1.f)
		{
			CP = 15.f;
			const bool bPoor = Sky->BoardBase(F);
			CP = 60.f;
			const bool bGo = Sky->BoardBase(F);
			Say(!bPoor && bGo && CP < 42.f, FString::Printf(TEXT("per guidarla servono %.0f punti comando: con 15 no, con 60 si'"), FlyCost));
			Go();
		}
		else if (Phase == 2 && PT > 1.f)
		{
			SpawnChoices(Me, All);
			int32 C3 = -1; FVector P3; float Y3 = 0.f; bool bUp3 = false;
			CampOf(Me, -1, C3, P3, Y3, bUp3);   // (-1: la casa base di questa citta')
			Say(B->State == 3 && Sky->IsCommanding(Me) && !(bUp3 && FVector::Dist2D(P3, B->At) < 1000.f), TEXT("la guido io, e finche' vola li' non si rinasce"));
			Sky->DebugCommandUp(1.f);
			Sky->DebugCommandInput(1.f, 0.15f, false);
			Go();
		}
		else if (Phase == 3 && PT > 17.f)
		{
			const FVector D = Sky->GetCapitalCenter(F) - Ship0;
			Shot(TEXT("casa_base_in_volo"));
			Say(D.Size2D() > 10000.f && D.Z > 8000.f && FVector::Dist(B->Fly, Sky->GetCapitalCenter(F)) < 3000.f, FString::Printf(TEXT("chiuse le porte vola: %.0f m avanti e %.0f m piu' in alto"), D.Size2D() / 100.0, D.Z / 100.0));
			Sky->DebugCommandUp(0.f);
			Sky->DebugCommandInput(0.f, 0.f, false);
			Go();
		}
		else if (Phase == 4 && PT > 1.f)
		{
			// un altro lato della citta', dove si puo'
			const FVector C = L->Cities[Far].Center();
			int32 C2 = -1; FVector P2;
			bool bCan = false;
			for (; Turn < 22 && !bCan; ++Turn)
			{
				const FVector Dir = FRotator(0.f, Turn * 15.f, 0.f).RotateVector((Camp0 - C).GetSafeNormal2D());
				bCan = LandingSpot(this, F, C + Dir * (L->Cities[Far].Radius() + 26000.0), C2, P2) && C2 == Far;
				if (bCan) { Sky->DebugDrive(F, P2 + Dir * 40000.f + FVector(0.f, 0.f, 26000.f)); }
			}
			if (!bCan) { Say(false, TEXT("un altro posto dove posarsi")); Phase = 6; PT = 0.f; Sky->LeaveCommand(); break; }
			Go();
		}
		else if (Phase == 5 && PT > 1.5f)
		{
			FString Err;
			if (Sky->AskLand(F, &Err)) { Go(); }
			else { UE_LOG(LogTemp, Display, TEXT("EyeStrategia: qui no (%s), provo piu' in la'"), *Err); Phase = 4; PT = -6.f; }
		}
		else if (Phase == 6)
		{
			if (PT > 5.f && PT - Dt <= 5.f) { Shot(TEXT("casa_base_si_posa")); }
			if (B->State != 1 || S.Clock - B->Born < LandingTime(*B) + 2.5f) { break; }   // due secondi dopo: si scende al fotogramma dopo
			SpawnChoices(Me, All);
			FVector Again;
			Say(!Sky->IsCommanding(Me) && !Me->IsRiding() && FVector::Dist2D(Me->GetActorLocation(), B->At) < 4000.f && FVector::Dist2D(B->At, Camp0) > 5000.f && All.Contains(-1) && PickAt(Me, -1, Again) && FVector::Dist2D(Again, B->At) < 1000.f,
				FString::Printf(TEXT("si e' posata %.0f m piu' in la', io sono al campo e ci si rinasce"), FVector::Dist2D(B->At, Camp0) / 100.0));
			Shot(TEXT("casa_base_spostata"));
			Camp0 = B->At;
			Go();
		}
		else if (Phase == 7 && PT > 2.f) { Board(); CP = 60.f; Sky->BoardBase(F); Go(); }
		else if (Phase == 8)
		{
			Sky->DebugCommandUp(1.f);
			Sky->DebugCommandInput(1.f, 0.f, false);
			if (PT < 12.f) { break; }
			Sky->DebugCommandUp(0.f);
			Sky->DebugCommandInput(0.f, 0.f, false);
			Sky->LeaveCommand();
			Go();
		}
		else if (Phase == 9 && PT > 3.f && (B->State == 1 || PT > 40.f))
		{
			Say(B->State == 1 && FVector::Dist2D(B->At, Camp0) < 10.f && !Me->IsRiding(), TEXT("lasciata in volo, torna da sola dov'era"));
			Step = 7;
			ST = 37.5f;
		}
		break;
	}
	case 8:   // gli angeli antichi
	{
		const int32 Pl = EyeTerra::PlanetAtWorld(Me->GetActorLocation().X);
		static FVector Ruin = FVector::ZeroVector;
		static TWeakObjectPtr<AEyeTerraEnemy> Angel;
		if (Ruin.IsZero())
		{
			int32 N = 0;
			for (int32 n = 0; n < EyeAncients::PerPlanet; ++n) { N += EyeAncients::Spot(this, Pl, n, Ruin) ? 1 : 0; }
			if (N < EyeAncients::PerPlanet && ST < 60.f) { Ruin = FVector::ZeroVector; break; }
			Say(N == EyeAncients::PerPlanet && AEyeTerraEnemy::KindFaction(EEyeEnemyKind::Seraph) < 0 && AEyeTerraEnemy::KindFaction(EEyeEnemyKind::Wheel) < 0, FString::Printf(TEXT("%d rovine con un angelo antico su %s, trovate in %.0f s; non sono di nessuna fazione"), N, *EyeTerra::Planet(Pl).Name, ST));
			EyeAncients::Spot(this, Pl, 0, Ruin);
			Me->Teleport(Ruin + FVector(5200.f, 0.f, 1200.f));
			ST = 0.f;
			break;
		}
		if (!Angel.IsValid()) { for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (It->PlaceId == EyeAncients::Tag + Pl * EyeAncients::PerPlanet) { Angel = *It; ST = FMath::Max(ST, 20.f); } } if (ST < 90.f) { break; } }
		if (Angel.IsValid()) { Look(Angel->GetCenter()); }
		if (At(23.f)) { Shot(TEXT("angelo_antico")); }
		if (ST < 24.f) { break; }
		{
			// e la rovina antica: blocchi veri, si buca
			auto Full = [&]() { int32 N = 0; const FIntVector V = AEyeVoxelWorld::ToVoxel(Ruin + FVector(0.f, 0.f, 200.f)); for (int32 x = -60; x <= 60; x += 2) { for (int32 y = -60; y <= 60; y += 2) { for (int32 z = 0; z < 50; z += 2) { N += W->GetVoxel(V + FIntVector(x, y, z)) ? 1 : 0; } } } return N; };
			const int32 Was = Full();
			for (int32 a = 0; a < 6; ++a) { FVector H, Nn; FIntVector V; float D = 0.f; const FVector From = Me->GetEye(); if (W->Raycast(From, (Ruin + FVector(0.f, 0.f, 300.f * a) - From).GetSafeNormal(), 20000.f, V, H, Nn, D)) { W->Detonate(H, 500.f, 0.f, nullptr); } }
			Say(Full() < Was, FString::Printf(TEXT("la rovina si rompe a cubetti (da %d a %d)"), Was, Full()));
		}
		Say(Angel.IsValid() && Angel->IsHostileTo(Me) && Angel->GetTeam() == EyeTeam::Celestials, TEXT("nella rovina c'e' l'angelo, nemico di tutti"));
		if (Angel.IsValid())
		{
			CP = 10.f;
			const int32 R0 = S.Reserve[F], G0 = S.Goods[F];
			Angel->TakeDamage(1.0e6f, FDamageEvent(), nullptr, Me);
			Say(EyeAncients::PerksOf(this, F) != 0 && !EyeAncients::Alive(this, Pl, 0) && S.Goods[F] == G0 + EyeAncients::PrizeGoods, FString::Printf(TEXT("abbattuto: riserva da %d a %d, risorse da %d a %d, l'ospedale per dieci minuti"), R0, S.Reserve[F], G0, S.Goods[F]));
		}
		Next();
		break;
	}
	case 9:
	{
		if (At(2.f)) { Say(CP > 80.f, FString::Printf(TEXT("a ogni giocatore della fazione arrivano i punti comando del premio (%d)"), FMath::FloorToInt(CP))); }
		// da morto si sceglie dove rinascere, come in Battlefield: qui il secondo incrociatore
		if (At(3.f)) { Me->TakeDamage(1.0e6f, FDamageEvent(), nullptr, nullptr); }
		static FVector Want;
		static FString Name;
		static int32 Many = 0;
		static bool bGood = false;
		if (At(4.6f)) { Shot(TEXT("scelta_rinascita")); }
		if (At(5.f))   // (con l'ospedale si rinasce dopo quattro secondi)
		{
			TArray<int32> All;
			EyeFrontline::SpawnChoices(Me, All);
			for (int32 c : All) { if (c <= EyeFrontline::BaseCode && c > EyeFrontline::CarCode) { EyeFrontline::SetPick(Me, c); } }
			Many = All.Num();
			float Yaw = 0.f;
			bGood = Me->IsDead() && EyeFrontline::SpawnSpot(Me, Want, Yaw, Name);
		}
		if (At(10.f)) { Say(bGood && !Me->IsDead() && FVector::Dist2D(Me->GetActorLocation(), Want) < 2500.f, FString::Printf(TEXT("da morto %d posti; scelto %s, rinato a %.0f m da li'"), Many, *Name, FVector::Dist2D(Me->GetActorLocation(), Want) / 100.0)); Shot(TEXT("rinato")); }
		if (ST > 12.f) { UE_LOG(LogTemp, Display, TEXT("EyeStrategia: FINE, %d giusti, %d sbagliati"), Good, Bad); Step = 99; FGenericPlatformMisc::RequestExit(false); }
		break;
	}
	default: break;
	}
}
