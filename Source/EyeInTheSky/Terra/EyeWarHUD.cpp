// EYE IN THE SKY - LA GUERRA GALATTICA (Claude di Manu): QUELLO CHE LO SCHERMO MOSTRA.
//
//  - in gioco, nella citta' dove si combatte: il nome, di chi e', i PUNTI (A, B, C... col colore di chi li tiene e la
//    barra di chi li sta prendendo), le truppe di ogni parte, la prossima ondata; le bandiere dei punti sullo schermo;
//    la barra dei PUNTI COMANDO, gli ordini (F1-F9) e la RUOTA del generale (Bloc Maiusc);
//  - nella mappa (M): le citta' e i punti sul globo, e il bottone GUERRA GALATTICA: i 15 pianeti, di chi sono, le
//    citta', le offensive in viaggio, le riserve; clic su una citta' = ordina l'offensiva li'.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyeSkyWar.h"
#include "Space/EyeDeckPlan.h"
#include "Space/EyeSpacePirates.h"
#include "EngineUtils.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeTerraGen.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	const FLinearColor WBone(0.86f, 0.82f, 0.72f);
	const FLinearColor WDim(0.55f, 0.5f, 0.42f, 0.85f);
	const FLinearColor WGold(1.f, 0.78f, 0.25f);
	const FLinearColor WPanel(0.006f, 0.014f, 0.023f, 0.74f);

	[[maybe_unused]] const TCHAR* KindTag(EPointKind K)
	{
		switch (K)
		{
		case EPointKind::Government: return TEXT("GOVERNO");
		case EPointKind::Fort: return TEXT("FORTE");
		default: return TEXT("QUARTIERE");
		}
	}

	FEyeNetConquest* WarState(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}
}

// ----------------------------------------------------------------------
// In gioco
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawWarGame(AEyeSurvivor* P)
{
	// (Claude di Manu) A BORDO DI UN INCROCIATORE: a che piano sei, in che stanza, cosa fa F qui, e da che parte si esce
	if (P && !P->IsInMenu() && !P->IsDead() && !P->IsRiding() && !P->IsWheelOpen() && !P->IsPowerWheelOpen())
	{
		const AEyeSkyWar* Fleet = AEyeSkyWar::Get(this);
		const FVector Feet = P->GetActorLocation();
		if (Fleet)
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
		{
			if (!It->IsCapital() || It->IsSinking() || !It->ContainsFeet(Feet)) { continue; }
			const int32 Idx = It->GetCapitalIndex(), Level = It->LevelAt(Feet), Station = It->ServiceAt(Feet);
			const int32 Sent = Fleet->CargoSent(Idx);
			const bool bSame = It->GetFaction() == P->GetFaction();
			FVector OutAt; FString OutText, Info;
			if (Station >= 2) { Info = TEXT("[F]  CAPSULA: SCENDI A TERRA"); }
			else if (It->IsBreached()) { Info = TEXT("IL REATTORE SALTA: CAPSULE A POPPA O PISTA"); }
			else if (Station >= 0) { Info = !It->StationOnline(Station) ? TEXT("POSTAZIONE DISTRUTTA") : (Station == 0 ? TEXT("[F]  CURA  +35") : TEXT("[F]  MUNIZIONI PER L'ARMA IN MANO")); }
			else if (It->AtDispatch(Feet))
			{
				if (!bSame) { Info = TEXT("CONSOLLE NEMICA: BLOCCATA"); }
				else if (!It->PanelOnline()) { Info = TEXT("CONSOLLE DISTRUTTA"); }
				else if (Fleet->Dropping(Idx)) { Info = FString::Printf(TEXT("SBARCO IN CORSO   %d / 6"), Sent); }
				else if (Sent >= 6) { Info = TEXT("STIVA VUOTA: TUTTI SBARCATI"); }
				else { Info = FString::Printf(TEXT("[F]  SBARCA A TERRA   (%d FANTI, %d MEZZI)"), FMath::Max(0, 4 - Sent), int32(It->BayOnline(0)) + int32(It->BayOnline(1))); }
			}
			else if (Level == FEyeDeckPlan::Roof) { Info = TEXT("CHIOSCHI AZZURRI: LE SCALE   -   F ALLA NAVETTA: RIPARTI"); }
			else if (It->WayOut(Feet, OutAt, OutText)) { Info = FString::Printf(TEXT("%s A %.0f M (SEGNALINO)"), *OutText, FVector::Dist2D(Feet, OutAt) / 100.f); }
			else { Info = TEXT("ALL'APERTO: I PORTONI AZZURRI PORTANO DENTRO"); }
			const float Unit = FMath::Min(U, Canvas->ClipX / 1180.f);
			const float W0 = 560.f * Unit, Left = (Canvas->ClipX - W0) * 0.5f, TopY = 104.f * Unit;
			const FLinearColor Signal = bSame ? FLinearColor(0.13f, 0.96f, 0.82f) : FLinearColor(1.f, 0.48f, 0.16f);
			DrawRect(FLinearColor(0.004f, 0.015f, 0.029f, 0.86f), Left, TopY, W0, 78.f * Unit);
			// i quattro piani, dal basso all'alto
			for (int32 J = 0; J <= FEyeDeckPlan::Roof; ++J)
			{
				const float X = Left + J * W0 * 0.25f;
				const FLinearColor Ink = J == Level ? Signal : FLinearColor(0.42f, 0.55f, 0.62f);
				DrawRect(Ink, X + 2.f * Unit, TopY, W0 * 0.25f - 4.f * Unit, (J == Level ? 5.f : 1.f) * Unit);
				Text(FString::Printf(TEXT("%d  %s"), J, AEyeSpacePirateShip::LevelName(J)), X + W0 * 0.125f, TopY + 10.f * Unit, Ink, 0.39f * Unit, true);
			}
			const FString Caption = FString(It->RoomName(Feet)) + TEXT("   -   ") + Info;
			const float Size = 0.46f * Unit;
			Text(Caption, Canvas->ClipX * 0.5f, TopY + 41.f * Unit, FLinearColor::White, Size * FMath::Min(1.f, (W0 - 24.f * Unit) / FMath::Max(1.f, TextWidth(Caption, Size))), true);
			break;
		}
	}
	// (Claude di Simo) GLI INGRESSI DEGLI INCROCIATORI: portoni e botola, quando sei fuori e vicino (meno di 1100 m)
	if (P && !P->IsInMenu())
	{
		if (const AEyeSkyWar* DSky = AEyeSkyWar::Get(this))
		{
			TArray<FEyeEntrance> Es;
			DSky->GetEntrances(P->GetActorLocation(), Es);
			for (const FEyeEntrance& E : Es)
			{
				const FVector Sc = Canvas->Project(E.At);
				if (Sc.Z <= 0.f || Sc.X < 0.f || Sc.Y < 0.f || Sc.X > Canvas->ClipX || Sc.Y > Canvas->ClipY) { continue; }
				const FLinearColor DC(0.3f, 0.9f, 1.f, 0.95f);
				DrawRect(DC, Sc.X - 5.f * U, Sc.Y - 5.f * U, 10.f * U, 10.f * U);
				Text(FString::Printf(TEXT("%s  %.0f m"), *E.Name, FVector::Dist(P->GetActorLocation(), E.At) / 100.f), Sc.X, Sc.Y - 26.f * U, DC, 0.45f * U, true);
			}
		}
	}
	// (Claude di Manu) L'INCROCIATORE che stai mirando (fino a 5 km): solo il nome, la vita e' invisibile come per tutti (Simo). Resta 3 s dopo l'ultimo colpo d'occhio
	if (P && !P->IsInMenu() && PlayerOwner && PlayerOwner->PlayerCameraManager)
	{
		if (const AEyeSkyWar* Sky = AEyeSkyWar::Get(this))
		{
			static int32 LastCap = -1;
			static float SeenT = -100.f;
			const float Now = GetWorld()->GetTimeSeconds();
			const FVector Cam = PlayerOwner->PlayerCameraManager->GetCameraLocation();
			const FVector Dir = PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector();
			FVector Hit;
			if (Sky->RayHit(Cam, Dir, 500000.f, Hit))
			{
				const int32 Ci = Sky->FindCapitalNear(Hit, 6000.f);
				if (Ci >= 0) { LastCap = Ci; SeenT = Now; }
			}
			if (LastCap >= 0 && !EyeHudFocus::CenterBusy() && Now - SeenT < 3.f && !Sky->IsCapitalSinking(LastCap))
			{
				const int32 Sd = Sky->GetCapitalSide(LastCap);
				Text(FString::Printf(TEXT("%s DEI %s%s"), AEyeSkyWar::CapitalName(Sd), SideName(Sd), Sd == P->GetFaction() ? TEXT(" (VOSTRO)") : TEXT("")), Canvas->ClipX * 0.5f, Canvas->ClipY * 0.27f - 24.f * U, SideColor(Sd), 0.6f * U, true);
			}
		}
	}
	AEyeWar* War = AEyeWar::Get(this);
	if (!War || !P || P->IsInMenu() || !EyeConquest::IsRunning(this)) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	[[maybe_unused]] const float T = GetWorld()->GetTimeSeconds();
	const int32 Mine = P->GetFaction();
	FEyeWarHud H;
	const bool bOrders = War->IsWheelOpen();
	const bool bFrontline = EyeFrontline::On(this);   // (Claude di Simo) la Conquista ha il suo schermo (Terra/EyeFrontlineHud.cpp)
	const bool bCity = War->GetHud(P->GetActorLocation(), H) && !bFrontline;
	if (bFrontline && !P->IsDead()) { DrawFrontline(P); }
	// (Claude di Manu) IL CORRIDOIO: in che zona sei e se puoi chiamare aiuti (in alto a destra, sempre)
	{
		const int32 Z = EyeConquest::ZoneAt(this, P->GetActorLocation());
		const FLayout* ZL = EyeConquest::Get(this);
		// (Claude di Simo) la zona amica si legge entrando (9 s) o con ALT GR; il fronte e le contraeree restano
		const bool bZoneTell = EyeHudFocus::Fresh(0, Z) || EyeHudFocus::ShowAll(PlayerOwner) || bOrders || (!EyeHudFocus::SiegeOn() && !EyeConquest::IsFriendly(this, FMath::Max(Z, 0), Mine));
		if (!bFrontline && bZoneTell && Z >= 0 && ZL && (!bCity || bOrders || EyeConquest::FlakAgainst(this,Z,Mine)>0))
		{
			const bool bF = EyeConquest::IsFriendly(this, Z, Mine), bR = !bF && EyeConquest::IsFrontier(this, Z, Mine);
			const FLinearColor ZC = bF ? SideColor(Mine) : (bR ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.75f, 0.3f, 0.25f));
			const FString L1 = FString::Printf(TEXT("ZONA: %s%s"), *ZL->Cities[Z].Name, ZL->Cities[Z].bLanding ? TEXT(" (SBARCO)") : TEXT(""));
			const FString L2 = bF ? TEXT("ZONA AMICA: AIUTI SI'") : (bR ? TEXT("FRONTE: AIUTI SI'") : TEXT("FUORI DAL CORRIDOIO: NIENTE AIUTI"));
			const int32 NF = EyeConquest::FlakAgainst(this, Z, Mine);
			const FString L3 = NF > 0 ? FString::Printf(TEXT("CONTRAEREA NEMICA: %d TORRETTE"), NF) : FString();
			const float ZX = SW - 20.f * U, ZY = MiniDrop() > 0.f ? MiniDrop() - 130.f * U : 0.f;   // sotto la minimappa, l'ora e i punti
			Text(L1, ZX - TextWidth(L1, 0.5f * U), 230.f * U + ZY, ZC, 0.5f * U);
			Text(L2, ZX - TextWidth(L2, 0.5f * U), 250.f * U + ZY, ZC, 0.5f * U);
			if (!L3.IsEmpty()) { Text(L3, ZX - TextWidth(L3, 0.45f * U), 270.f * U + ZY, FLinearColor(1.f, 0.45f, 0.2f), 0.45f * U); }
		}
	}
	if (bCity)
	{
		// --- il pannello della citta' (in alto, al centro) ---
		const float BoxW = 44.f * U;
		const float PW = 640.f * U;   // (Claude di Simo) la citta' intera: niente piu' caselle dei punti
		const float CX = SW * 0.5f, Y0 = 90.f * U;   // (Claude di Simo) sotto la bussola e i suoi segni (prima li copriva)
		const float PH = (bOrders ? (H.NextFaction >= 0 ? 194.f : 170.f) : (H.NextFaction >= 0 ? 98.f : 78.f)) * U;   // (Manu) +16: la riga delle caserme; (Claude di Manu) +18: i generali IA
		// (Claude di Simo) la citta' vostra e tranquilla: il cartello si legge entrando (9 s) o con ALT GR, poi lascia libero lo schermo
		const bool bCalm = H.Owner == Mine && !(H.bRound && H.RoundLeft > -20.f) && !H.bCut && H.NextFaction < 0;
		const bool bSign = EyeHudFocus::Fresh(1, (int32)GetTypeHash(H.Name)) || (!bCalm && !EyeHudFocus::SiegeOn()) ||   // nell'assedio lo dice gia' la scheda
			 bOrders || EyeHudFocus::ShowAll(PlayerOwner);
		const float BY = Y0 + (bOrders ? 40.f : 21.f) * U;
		if (bSign)
		{
		EyeArt::Panel(Canvas, Mine, CX - PW * 0.5f, Y0 - 6.f * U, PW, PH, U);
		const FLinearColor OC = H.Owner >= 0 ? SideColor(H.Owner) : WBone;
		const FString Who = H.Owner >= 0 ? FString::Printf(TEXT("DEI %s%s"), SideName(H.Owner), H.Owner == Mine ? TEXT(" (VOSTRA)") : TEXT("")) : FString(TEXT("CONTESA"));
		Text(FString::Printf(TEXT("%s  -  %s"), *H.Name, *Who), CX, Y0, OC, 0.62f * U, true);
		if (bOrders) Text(FString::Printf(TEXT("%s   -   IL GOVERNO: %s"), *H.Planet, SideName(H.Governor)), CX, Y0 + 20.f * U, WDim, 0.53f * U, true);
		// (Claude di Manu) L'ASSEDIO A FASI (Terra/EyeRisiko.cpp): tre caselle, quella di adesso accesa, e cosa fare
		if (H.bRound && H.RoundLeft > 0.f && H.Attacker >= 0 && H.Phase > 0)
		{
			const int32 Sec = FMath::CeilToInt(H.RoundLeft);
			const FLinearColor AC = SideColor(H.Attacker);
			const float GW = (PW - 40.f * U) / 3.f;
			for (int32 k = 1; k <= 3; ++k)
			{
				const float SX = CX - PW * 0.5f + 20.f * U + (k - 1) * GW;
				const float Full = k < H.Phase ? 1.f : (k > H.Phase ? 0.f : (k == 3 ? H.Flag / 100.f : H.PhaseDone / FMath::Max(1.f, (float)H.PhaseTotal)));
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), SX, BY, GW - 6.f * U, 9.f * U);
				DrawRect(k == H.Phase ? AC : AC * 0.6f, SX, BY, (GW - 6.f * U) * FMath::Clamp(Full, 0.f, 1.f), 9.f * U);
				Text(FString::Printf(TEXT("%d %s"), k, PhaseName(k)), SX, BY + 12.f * U, k == H.Phase ? FLinearColor::White : WDim, 0.44f * U);
			}
			const bool bAtt = H.Attacker == Mine;
			FString Todo;
			switch (H.Phase)
			{
			case 1: Todo = FString::Printf(TEXT("%s, REGGE AL %d%%"), bAtt ? TEXT("ROMPETE IL NUCLEO DELLA CITTA'") : TEXT("DIFENDETE IL NUCLEO DELLA CITTA'"), H.PhaseTotal - H.PhaseDone); break;
			case 2: Todo = FString::Printf(TEXT("%s: %d SU %d"), bAtt ? TEXT("PRENDETE LE CASERME UNA PER VOLTA") : TEXT("DIFENDETE LE CASERME, PERSE"), H.PhaseDone, H.PhaseTotal); break;
			default: Todo = FString::Printf(TEXT("%s: %d%%"), bAtt ? TEXT("ENTRATE NEL PALAZZO E PRENDETELO") : TEXT("TUTTI AL PALAZZO, LO STANNO PRENDENDO"), H.Flag); break;
			}
			if (!bAtt && H.Governor != Mine) { Todo = FString::Printf(TEXT("I %s ASSEDIANO I %s"), SideName(H.Attacker), SideName(H.Governor)); }
			Text(FString::Printf(TEXT("%d:%02d   %s"), Sec / 60, Sec % 60, *Todo), CX, BY + 31.f * U, WGold, 0.52f * U, true);
		}
		else if (H.bRound && H.RoundLeft <= 0.f && H.RoundLeft > -20.f)
		{
			Text(FString::Printf(TEXT("ASSEDIO FINITO: LA CITTA' E' DEI %s"), SideName(H.RoundWinner)), CX, BY + 6.f * U, SideColor(H.RoundWinner), 0.6f * U, true);
		}
		else
		{
			FString Info = FString::Printf(TEXT("%s: %s"), BonusName(H.Bonus), BonusText(H.Bonus));
			if (H.Walls > 0) { Info += FString::Printf(TEXT("   MURA %d"), H.Walls); }
			Text(H.bCut ? TEXT("CITTA' ACCERCHIATA: NIENTE RINFORZI E SCUDI SPENTI") : *Info, CX, BY + 6.f * U, H.bCut ? FLinearColor(1.f, 0.4f, 0.2f) : WDim, 0.5f * U, true);
		}
		// (Manu) LE CASERME della citta': di chi sono, quante in piedi, rovine e cantieri
		if (bOrders)
		{
			int32 Up[4] = { 0, 0, 0, 0 }, Ruins = 0, Sites = 0;
			for (const FEyeWarHudPoint& Pt : H.Points)
			{
				if (Pt.HP > 0) { ++Up[FMath::Clamp(Pt.Owner, 0, 3)]; }
				else if (Pt.Builder >= 0 && Pt.Build > 0.f) { ++Sites; }
				else { ++Ruins; }
			}
			FString Bt = TEXT("CASERME:");
			for (int32 s = 0; s < Sides; ++s) { if (Up[s] > 0) { Bt += FString::Printf(TEXT("  %s %d"), SideName(s), Up[s]); } }
			if (Ruins > 0) { Bt += FString::Printf(TEXT("  ROVINE %d"), Ruins); }
			if (Sites > 0) { Bt += FString::Printf(TEXT("  CANTIERI %d"), Sites); }
			int32 Shields = 0;
			for (const FEyeWarHudPoint& Pt : H.Points) { if (Pt.HP > 0 && Pt.Gen > 0) { ++Shields; } }
			Bt += FString::Printf(TEXT("   SCUDI ACCESI %d"), Shields);
			Text(Bt, CX, BY + BoxW + 28.f * U, WGold, 0.5f * U, true);
			// (Claude di Manu) I GENERALI IA in citta' (e quelli in arrivo): le loro navi sono nel cielo della battaglia
			FString Gt = TEXT("GENERALI IA QUI:");
			bool bAnyG = false;
			for (int32 s = 0; s < 3; ++s)
			{
				if (H.Generals[s] + H.GeneralsComing[s] == 0) { continue; }
				bAnyG = true;
				Gt += FString::Printf(TEXT("  %s %d"), SideName(s), H.Generals[s]);
				if (H.GeneralsComing[s] > 0) { Gt += FString::Printf(TEXT(" (+%d IN ARRIVO)"), H.GeneralsComing[s]); }
			}
			if (!bAnyG) { Gt += TEXT("  NESSUNO"); }
			Text(Gt, CX, BY + BoxW + 46.f * U, WBone, 0.48f * U, true);
		}
		}
		// i segni sopra le caserme vicine: il nome, la vita (o le rovine, o il cantiere)
		for (const FEyeWarHudPoint& Pt : H.Points)
		{
			if (Pt.Dist > 40000.f) { continue; }
			const FVector Sc = Canvas->Project(Pt.Barracks + FVector(0.f, 0.f, Pt.Kind == EPointKind::Government ? 2300.f : 1800.f));
			if (Sc.Z <= 0.f || Sc.X < 0.f || Sc.X > SW || Sc.Y < Y0 + PH + 20.f * U || Sc.Y > SH) { continue; }   // non sotto il pannello
			const FLinearColor C = SideColor(FMath::Clamp(Pt.Owner, 0, 3));
			const float BW2 = 110.f * U;
			FString Lab = FString::Printf(TEXT("CASERMA %s  %dm"), *Pt.Name, FMath::RoundToInt(Pt.Dist / 100.f));
			if (Pt.HP > 0)
			{
				Text(Lab, Sc.X, Sc.Y - 16.f * U, Pt.Owner == Mine ? FLinearColor::White : C, 0.46f * U, true);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Sc.X - BW2 * 0.5f, Sc.Y, BW2, 6.f * U);
				DrawRect(C, Sc.X - BW2 * 0.5f, Sc.Y, BW2 * Pt.HP / 100.f, 6.f * U);
				// (Claude di Manu) lo scudo: acceso o giu'
				const FLinearColor ShC(0.35f, 0.65f, 1.f);
				const FLinearColor Warn(1.f, 0.4f, 0.2f);
				const bool bLocked = Pt.Kind == EPointKind::Government && Pt.Owner != Mine && H.Phase < 2;
				FString St;
				FLinearColor Sc2 = Warn;
				if (Pt.Capper >= 0 && Pt.Progress > 0) { St = FString::Printf(TEXT("%s %d%%"), Pt.Capper == Mine ? TEXT("LA STATE PRENDENDO") : TEXT("LA STANNO PRENDENDO"), FMath::RoundToInt(Pt.Progress * 100.f)); Sc2 = SideColor(Pt.Capper); }
				else if (bLocked && Pt.Gen > 0) { St = TEXT("IL PALAZZO VIENE DOPO LE CASERME"); Sc2 = ShC; }
				else if (H.bCut) { St = TEXT("ACCERCHIATA: SCUDO SPENTO"); }
				else if (Pt.Gen > 0) { St = Pt.Owner == Mine ? TEXT("SCUDO ACCESO") : TEXT("LO SCUDO FERMA SOLO I COLPI: ENTRA A PIEDI"); Sc2 = ShC; }
				else if (Pt.GenRepair > 0) { St = FString::Printf(TEXT("SCUDO GIU' - GLI OPERAI LO RIALZANO %d%%"), Pt.GenRepair); Sc2 = WGold; }
				else { St = Pt.Owner == Mine ? TEXT("SCUDO GIU': CHIAMA GLI OPERAI (F7)") : TEXT("SCUDO GIU': ENTRA NEL RETTANGOLO"); }
				Text(St, Sc.X, Sc.Y + 9.f * U, Sc2, 0.4f * U, true);
			}
			else if (Pt.Builder >= 0 && Pt.Build > 0.f)
			{
				const FLinearColor BC = SideColor(Pt.Builder);
				Text(FString::Printf(TEXT("CANTIERE DEI %s  %d%%"), SideName(Pt.Builder), FMath::RoundToInt(Pt.Build * 100.f)), Sc.X, Sc.Y - 16.f * U, BC, 0.46f * U, true);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Sc.X - BW2 * 0.5f, Sc.Y, BW2, 6.f * U);
				DrawRect(BC, Sc.X - BW2 * 0.5f, Sc.Y, BW2 * Pt.Build, 6.f * U);
			}
			else
			{
				const bool bTaking = Pt.Capper >= 0 && Pt.Progress > 0;
				Text(FString::Printf(TEXT("RASA AL SUOLO: %s  %dm"), *Pt.Name, FMath::RoundToInt(Pt.Dist / 100.f)), Sc.X, Sc.Y - 16.f * U, C, 0.46f * U, true);
				Text(bTaking ? FString::Printf(TEXT("%s %d%%"), Pt.Capper == Mine ? TEXT("LA STATE PRENDENDO") : TEXT("LA STANNO PRENDENDO"), FMath::RoundToInt(Pt.Progress * 100.f)) : FString(Pt.Owner == Mine ? TEXT("CHIAMA GLI OPERAI (F7)") : TEXT("ENTRA NEL RETTANGOLO")), Sc.X, Sc.Y, bTaking ? SideColor(Pt.Capper) : WGold, 0.42f * U, true);
			}
		}
		// le truppe
		FString Tr;
		for (int32 s = 0; s < Sides; ++s)
		{
			if (H.Troops[s] <= 0 && H.Alive[s] <= 0) { continue; }
			Tr += FString::Printf(TEXT("%s%s %d (IN CAMPO %d)"), Tr.IsEmpty() ? TEXT("") : TEXT("    "), SideName(s), H.Troops[s], H.Alive[s]);
		}
		if (bOrders) Text(Tr, CX, BY + BoxW + 12.f * U, WBone, 0.53f * U, true);
		if (H.NextFaction >= 0)
		{
			// (Claude di Manu) quanti sono lo dice solo il radar
			const FString Many = H.NextFaction == Mine || HasBonus(this, Mine, EBonus::Radar) ? FString::Printf(TEXT("%d SOLDATI"), H.NextTroops) : FString(TEXT("QUANTI NON SI SA (SERVE UN RADAR)"));
			Text(FString::Printf(TEXT("IN ARRIVO: OFFENSIVA DEI %s, %s, FRA %d s"), SideName(H.NextFaction), *Many, FMath::CeilToInt(H.NextIn)), CX, BY + (bOrders ? BoxW + 66.f * U : 51.f*U), SideColor(H.NextFaction), 0.56f * U, true);
		}
	}
	// --- il generale: punti comando, squadre, ordini (a destra) ---
	DrawRectangle(P);   // (Claude di Manu) dentro un rettangolo: la conquista o il cantiere (Terra/EyeBarracksZone.cpp)
	const bool bGuide = !bOrders && (bFrontline || DrawSiegeGuide(P));   // (Claude di Manu) in una citta' nemica: come si prende (Terra/EyeSiegeGuide.cpp)
	const bool bAllHud = EyeHudFocus::ShowAll(PlayerOwner);
	// (Claude di Simo) i punti comando: solo se hai squadre, con la ruota aperta o con ALT GR
	if (!bGuide && (War->GetMySquads() > 0 || bOrders || (bAllHud && bCity)))
	{
		const float X = 40.f * U, Y = (bAllHud ? 178.f : 108.f) * U;   // (Claude di Simo) a sinistra sotto gli obiettivi (prima copriva lo scanner a destra)
		const float Max = War->GetMaxCP(), Cp = War->GetCP();
		DrawRect(WPanel, X - 10.f * U, Y - 8.f * U, 350.f * U, (bOrders ? 324.f : 81.f) * U);
		Text(TEXT("BLOC MAIUSC    /    ORDINI"), X, Y, WGold, 0.54f * U);
		Text(FString::Printf(TEXT("PUNTI COMANDO %d/%d  (+%.1f/s)"), FMath::FloorToInt(Cp), FMath::RoundToInt(Max), War->GetCPRate()), X, Y + 20.f * U, WBone, 0.50f * U);
		DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), X, Y + 42.f * U, 330.f * U, 7.f * U);
		DrawRect(WGold, X, Y + 42.f * U, 330.f * U * FMath::Clamp(Cp / Max, 0.f, 1.f), 7.f * U);
		const FEyeNetConquest* CS = WarState(this);
		Text(FString::Printf(TEXT("SQUADRE %d (%d)    RISORSE %d    TURNO %d s"), War->GetMySquads(), War->GetMySoldiers(), GoodsOf(this, Mine), CS ? FMath::Max(0, FMath::CeilToInt(CS->TurnEnd - CS->Clock)) : 0), X, Y + 54.f * U, WBone, 0.50f * U);
		float LY = Y + 80.f * U;
		for (uint8 o = 0; bOrders && o < EyeGeneral::WheelOrders; ++o)
		{
			const float Cost = War->OrderCost(o, P->GetActorLocation());
			const int32 Stuff = War->OrderGoods(o, P->GetActorLocation());
			const bool bOk = Cp >= Cost && GoodsOf(this, Mine) >= Stuff;
			// (Manu) niente piu' tasti F: si danno dalla ruota (BLOC MAIUSC)
			const TCHAR* Nm = o == EyeGeneral::Call ? EyeGeneral::CallName(Mine) : EyeGeneral::Name(o);
			Text(Cost > 0.f ? (Stuff > 0 ? FString::Printf(TEXT("%s  (%d, %d RISORSE)"), Nm, FMath::RoundToInt(Cost), Stuff) : FString::Printf(TEXT("%s  (%d)"), Nm, FMath::RoundToInt(Cost))) : FString(Nm), X, LY, bOk ? (War->GetLastOrder() == o ? FLinearColor::White : WBone) : WDim, 0.47f * U);
			LY += 17.5f * U;
		}
		if (bOrders) Text(TEXT("M    /    MAPPA DELLA GUERRA"), X, LY + 2.f * U, WGold, 0.43f * U);
	}
	// --- (Manu) SCEGLI DOVE: il segno sul punto dell'ordine ---
	if (War->GetAimOrder() >= 0)
	{
		const FVector Sp = Canvas->Project(War->GetAimAt());
		// (Claude di Manu) l'incrociatore: verde dove puo' atterrare, e se no si dice perche'
		const bool bLand = War->GetAimOrder() == EyeGeneral::Cruiser && EyeFrontline::On(this);
		bool bLandOk = false;
		if (bLand)
		{
			FString Why;
			int32 To = -1;
			FVector Spot;
			bLandOk = EyeFrontline::LandingSpot(this, Mine, War->GetAimAt(), To, Spot, &Why);
			const FString Say = bLandOk ? FString::Printf(TEXT("QUI VA BENE: SARA' LA CASA BASE PER PRENDERE %s"), *EyeConquest::Get(this)->Cities[To].Name) : Why;
			Text(Say, SW * 0.5f, SH * 0.735f, bLandOk ? FLinearColor(0.35f, 1.f, 0.4f) : FLinearColor(1.f, 0.45f, 0.2f), 0.62f * U, true);
		}
		const FLinearColor C = bLand ? (bLandOk ? FLinearColor(0.35f, 1.f, 0.4f) : FLinearColor(1.f, 0.25f, 0.1f)) : War->GetAimOrder() == EyeGeneral::Attack ? SideColor(Mine) : FLinearColor(1.f, 0.25f, 0.1f);
		if (Sp.Z > 0.f)
		{
			const float R = 26.f * U, Th = 3.f * U;
			DrawRect(C, Sp.X - R, Sp.Y - Th * 0.5f, R * 0.7f, Th);
			DrawRect(C, Sp.X + R * 0.3f, Sp.Y - Th * 0.5f, R * 0.7f, Th);
			DrawRect(C, Sp.X - Th * 0.5f, Sp.Y - R, Th, R * 0.7f);
			DrawRect(C, Sp.X - Th * 0.5f, Sp.Y + R * 0.3f, Th, R * 0.7f);
			for (int32 k = 0; k < 24; ++k)
			{
				const float A = k * 2.f * PI / 24.f;
				DrawRect(C, Sp.X + FMath::Cos(A) * R - Th * 0.5f, Sp.Y + FMath::Sin(A) * R - Th * 0.5f, Th, Th);
			}
			Text(FString::Printf(TEXT("%s QUI  %.0f m"), War->GetAimOrder() == EyeGeneral::Call ? EyeGeneral::CallName(Mine) : EyeGeneral::Name((uint8)War->GetAimOrder()), FVector::Dist(P->GetActorLocation(), War->GetAimAt()) / 100.f), Sp.X, Sp.Y + R + 8.f * U, C, 0.55f * U, true);
		}
		Text(TEXT("CLIC SINISTRO: ORDINA LI'    CLIC DESTRO: ANNULLA"), SW * 0.5f, SH * 0.78f, WGold, 0.6f * U, true);
	}
	// --- la ruota del generale ---
	if (War->IsWheelOpen())
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f, R = 215.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0, 0, SW, SH);
		Text(TEXT("GLI ORDINI DEL GENERALE"), CX, CY - 12.f * U, SideColor(Mine), 0.6f * U, true);
		Text(FString::Printf(TEXT("PUNTI COMANDO %d SU %d"), FMath::FloorToInt(War->GetCP()), FMath::RoundToInt(War->GetMaxCP())), CX, CY + 12.f * U, WGold, 0.56f * U, true);
		// (Claude di Manu) da dove vengono: quello che la fazione possiede nel sistema solare (Terra/EyeHoldings.cpp)
		const EyeConquest::FHoldings Hd = EyeConquest::Holdings(this, Mine);
		const FEyeNetConquest* Ws = WarState(this);
		const int32 Kept = Ws && Ws->Reserve.IsValidIndex(Mine) ? Ws->Reserve[Mine] : 0;
		const float Nx = NextGrant(this);
		const FString When = EyeFrontline::On(this) ? FString::Printf(TEXT("+%d FRA %d:%02d"), Hd.Grant(), (int32)Nx / 60, (int32)Nx % 60) : FString::Printf(TEXT("+%d AL MINUTO"), Hd.PerMinute());
		Text(FString::Printf(TEXT("%s:  PIANETI %d   CITTA' %d%s"), *When, Hd.Planets, Hd.Cities, Hd.Front > 0 ? *FString::Printf(TEXT("   FRONTE %d"), Hd.Front) : TEXT("")), CX, CY + 36.f * U, Hd.bRaided ? FLinearColor(1.f, 0.4f, 0.2f) : WBone, 0.46f * U, true);
		Text(Hd.bRaided ? FString(TEXT("CAPITALE SENZA NUCLEO: PUNTI A META'")) : FString::Printf(TEXT("UOMINI IN RISERVA %d    RISORSE %d"), Kept, GoodsOf(this, Mine)), CX, CY + 56.f * U, Hd.bRaided ? FLinearColor(1.f, 0.4f, 0.2f) : WBone, 0.46f * U, true);
		for (int32 o = 0; o < EyeGeneral::WheelOrders; ++o)
		{
			const float A = o * 2.f * PI / EyeGeneral::WheelOrders;
			const float X = CX + FMath::Sin(A) * R, Y = CY - FMath::Cos(A) * R;
			const bool bPick = War->GetWheelPick() == o;
			const float Cost = War->OrderCost((uint8)o, P->GetActorLocation());
			const int32 Stuff = War->OrderGoods((uint8)o, P->GetActorLocation());
			const bool bOk = War->GetCP() >= Cost && GoodsOf(this, Mine) >= Stuff;
			const float BW = 172.f * U, BH = 44.f * U;
			DrawRect(bPick ? SideColor(Mine) * FLinearColor(1, 1, 1, 0.9f) : FLinearColor(0.03f, 0.03f, 0.04f, 0.85f), X - BW * 0.5f, Y - BH * 0.5f, BW, BH);
			const FLinearColor TC = bPick ? FLinearColor::Black : (bOk ? WBone : WDim);
			Text(o == EyeGeneral::Call ? EyeGeneral::CallName(Mine) : EyeGeneral::Name((uint8)o), X, Y - 16.f * U, TC, 0.53f * U, true);
			FString Pay = Cost > 0.f ? FString::Printf(TEXT("%d PUNTI"), FMath::RoundToInt(Cost)) : FString(TEXT("GRATIS"));
			if (o == EyeGeneral::Reinforce) { Pay += FString::Printf(TEXT(" - %d UOMINI"), FMath::Min(Hd.Squads(), Kept / 12) * 12); }
			else if (o == EyeGeneral::Tanks) { Pay += FString::Printf(TEXT(" - %d CARRI"), Hd.Tanks() + (HasBonus(this, Mine, EBonus::Factory) ? 1 : 0)); }
			else if (Stuff > 0) { Pay += FString::Printf(TEXT(" - %d RISORSE"), Stuff); }
			Text(Pay, X, Y + 2.f * U, bPick ? FLinearColor::Black : WGold, 0.45f * U, true);
		}
	}
}

// ----------------------------------------------------------------------
// Sul globo della mappa: le citta' e i loro punti
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawWarGlobe(AEyeSurvivor* P, int32 Planet, TFunctionRef<void(const FVector&, const FLinearColor&, const FString&, float)> Mark)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->PlanetCities.IsValidIndex(Planet) || !EyeConquest::IsRunning(this)) { return; }
	const int32 Mine = P ? (int32)P->GetFaction() : -1;
	// (Claude di Manu) IL CORRIDOIO: le strade fra le citta' accanto, a puntini. Del tuo colore dentro il corridoio,
	// gialle dove c'e' il fronte (una tua citta' e una da prendere), grigie fuori.
	for (int32 c : L->PlanetCities[Planet])
	{
		const FCityInfo& CI = L->Cities[c];
		for (int32 o : CI.Roads)
		{
			if (o < c) { continue; }
			const bool bA = EyeConquest::IsFriendly(this, c, Mine), bB = EyeConquest::IsFriendly(this, o, Mine);
			const FLinearColor C = (bA && bB) ? SideColor(Mine) * 0.8f : ((bA || bB) ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.3f, 0.3f, 0.32f));
			const FVector A = CI.Center();
			const FVector D = EyeConquest::WrapDelta(A, L->Cities[o].Center());
			const int32 N = FMath::Clamp(FMath::RoundToInt(D.Size2D() / 9000.f), 6, 40);
			for (int32 k = 1; k < N; ++k) { Mark(A + D * ((float)k / N), C, FString(), (bA || bB) ? 1.6f : 1.1f); }
		}
	}
	for (int32 c : L->PlanetCities[Planet])
	{
		const FCityInfo& CI = L->Cities[c];
		const int32 O = CityOwner(this, c);
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			Mark(L->Points[p].Feet(), SideColor(PointOwner(this, p)), FString(), 3.5f);
		}
		const TCHAR* Tag = EyeConquest::IsFriendly(this, c, Mine) ? TEXT("") : (EyeConquest::IsFrontier(this, c, Mine) ? TEXT("  [FRONTE]") : TEXT("  [FUORI]"));
		Mark(CI.Center(), O >= 0 ? SideColor(O) : WBone, FString::Printf(TEXT("%s%s%s"), *CI.Name, CI.bLanding ? TEXT("  (SBARCO)") : TEXT(""), Tag), 6.f);
	}
}

// ----------------------------------------------------------------------
// Nella mappa: LA GUERRA GALATTICA
// ----------------------------------------------------------------------
bool AEyeTerraHUD::DrawWarPanel(AEyeSurvivor* P, int32 MapPl)
{
	AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	const FEyeNetConquest* S = WarState(this);
	if (!War || !L || !S || S->Owners.Num() == 0 || !P) { return false; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const int32 Mine = P->GetFaction();
	if (AEyeWar::TestMapPage >= 0) { WarMapPage = AEyeWar::TestMapPage; }
	if (War->IsPickingAssault()) { WarMapPage = 1; }   // (Manu) l'assalto: si sceglie la citta' sulla galassia
	// il bottone in alto: globo <-> galassia
	if (Button(SW * 0.5f - 130.f * U, 14.f * U, 260.f * U, 34.f * U, WarMapPage == 0 ? TEXT("GUERRA GALATTICA") : TEXT("TORNA AL GLOBO"), true, WGold))
	{
		WarMapPage = 1 - WarMapPage;
		bClick = false;
	}
	if (WarMapPage == 0)
	{
		// (Claude di Simo) le lune di questo pianeta (o di questa luna): di chi sono e che cosa danno
		{
			TArray<int32> Moons;
			for (int32 b = SystemCount; b < BodyCount; ++b) { if (MapPl >= 0 && MoonParent(b) == MoonParent(MapPl)) { Moons.Add(b); } }
			const float X = 40.f * U;
			float Y = (IsMoon(MapPl) || !L->PlanetCities.IsValidIndex(MapPl) ? 150.f : 290.f + L->PlanetCities[MapPl].Num() * 30.f) * U;
			if (Moons.Num())
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 16.f * U, Y - 12.f * U, 450.f * U, (44.f + Moons.Num() * 42.f) * U);
				Text(TEXT("LE LUNE"), X, Y, WGold, 0.6f * U);
				Y += 32.f * U;
				for (int32 b : Moons)
				{
					const int32 O = EyeMoons::OwnerOf(this, b);
					Text(FString::Printf(TEXT("%s   %s"), *Planet(b).Name, O < 0 ? TEXT("CADUTA") : (O < 3 ? SideName(O) : TEXT("DI NESSUNO"))), X, Y, O < 0 ? WDim : (O < 3 ? SideColor(O) : WBone), 0.5f * U);
					Text(EyeMoons::GiftText(b).Left(58), X, Y + 20.f * U, WDim, 0.38f * U);
					Y += 42.f * U;
				}
			}
		}
		// sul globo: le citta' di questo pianeta (a sinistra)
		if (!L->PlanetCities.IsValidIndex(MapPl)) { return false; }
		float LY = 150.f * U;
		const float LX = 40.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), LX - 16.f * U, LY - 16.f * U, 450.f * U, (90.f + L->PlanetCities[MapPl].Num() * 30.f) * U);
		Text(FString::Printf(TEXT("LA GUERRA SU %s"), *Planet(MapPl).Name), LX, LY, WGold, 0.6f * U);
		LY += 36.f * U;
		for (int32 c : L->PlanetCities[MapPl])
		{
			const FCityInfo& CI = L->Cities[c];
			int32 N[Sides];
			CityShares(this, c, N);
			const int32 O = CityOwner(this, c);
			Text(CI.Name.Left(26), LX, LY, O >= 0 ? SideColor(O) : WBone, 0.60f * U);
			// (Claude di Manu) il corridoio: tua, fronte (aiuti si'), fuori (niente aiuti)
			const bool bF = EyeConquest::IsFriendly(this, c, Mine), bR = !bF && EyeConquest::IsFrontier(this, c, Mine);
			Text(bF ? TEXT("TUA") : (bR ? TEXT("FRONTE") : TEXT("FUORI")), LX + 372.f * U, LY + 2.f * U, bF ? SideColor(Mine) : (bR ? FLinearColor(1.f, 0.85f, 0.2f) : WDim), 0.44f * U);
			float BX = LX + 250.f * U;
			for (int32 s = 0; s < Sides; ++s)
			{
				const float W = 110.f * U * N[s] / FMath::Max(1, CI.NumPoints);
				DrawRect(SideColor(s), BX, LY + 6.f * U, W, 10.f * U);
				BX += W;
			}
			LY += 30.f * U;
		}
		Text(TEXT("AIUTI SOLO NELLE CITTA' TUE E AL FRONTE"), LX, LY + 4.f * U, FLinearColor(1.f, 0.85f, 0.2f), 0.44f * U);
		return false;
	}
	return DrawWarMap(P, MapPl);   // il tabellone della conquista (Terra/EyeWarMap.cpp)
}
