// EYE IN THE SKY - LA GUERRA GALATTICA (Claude di Manu): QUELLO CHE LO SCHERMO MOSTRA.
//
//  - in gioco, nella citta' dove si combatte: il nome, di chi e', i PUNTI (A, B, C... col colore di chi li tiene e la
//    barra di chi li sta prendendo), le truppe di ogni parte, la prossima ondata; le bandiere dei punti sullo schermo;
//    la barra dei PUNTI COMANDO, gli ordini (F1-F9) e la RUOTA del generale (Bloc Maiusc);
//  - nella mappa (M): le citta' e i punti sul globo, e il bottone GUERRA GALATTICA: i 15 pianeti, di chi sono, le
//    citta', le offensive in viaggio, le riserve; clic su una citta' = ordina l'offensiva li'.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeSkyWar.h"
#include "Space/EyeSpacePirates.h"
#include "EngineUtils.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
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
	int32 GWarPlanet = -1;
	float GResetAsk = -100.f;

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
	// Percorso sul ponte. Le cinque sezioni seguono le paratie della nave.
	if (P && !P->IsInMenu() && !P->IsDead() && !P->IsRiding() && !P->IsWheelOpen() && !P->IsPowerWheelOpen())
	{
		const AEyeSkyWar* Fleet = AEyeSkyWar::Get(this);
		bool bOnDeck = false;
		if (Fleet)
		{
			for (int32 I=0;I<Fleet->NumCapitals();++I)
			{
				if (Fleet->HasDeck(I) && FVector::DistSquared(P->GetActorLocation(),Fleet->GetCapitalCenter(I))<FMath::Square(25000.f)) { bOnDeck=true; break; }
			}
		}
		if (bOnDeck)
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
		{
			if (!It->IsCapital() || It->IsSinking() || It->IsBreached() || !It->ContainsFeet(P->GetActorLocation())) { continue; }
			const FVector L = It->ToShip(P->GetActorLocation());
			const int32 Idx = It->GetCapitalIndex();
			const int32 Sent = Fleet->CargoSent(Idx);
			const int32 Section = L.X < 29 ? 0 : L.X < 50 ? 1 : L.X < 70 ? 2 : L.X < 90 ? 3 : 4;
			const bool bRoof = L.Z >= It->DeckZ + 8.5f;
			const bool bSame = It->GetFaction() == P->GetFaction();
			const TCHAR* Names[] = { TEXT("HANGAR"),TEXT("ALLOGGI"),TEXT("NUCLEO"),TEXT("MOTORI"),TEXT("PLANCIA") };
			const TCHAR* Room = Names[Section];
			if (Section == 1) { Room = L.Y > 18 ? TEXT("ARMERIA") : L.Y < 11 ? TEXT("CAMERATE") : TEXT("CROCEVIA"); }
			if (Section == 3 && L.Y > 18) { Room = TEXT("MENSA"); }
			FString Info;
			const int32 Station=It->ServiceAt(P->GetActorLocation());
			if (bRoof) { Info = TEXT("Scala alla H o a prua   /   F  Rientra"); }
			else if (Station>=0)
			{
				Room = Station==0 ? TEXT("INFERMERIA") : TEXT("ARMERIA");
				Info = !It->HasBlock(39,Station==0?4:25,1) ? TEXT("Postazione distrutta") :
					(Station==0 ? TEXT("[F]  Cura  +35") : TEXT("[F]  Rifornisci l'arma"));
			}
			else if (Section == 0)
			{
				if (!bSame) { Info = TEXT("Terminale bloccato   /   F  Rientra"); }
				else if (!It->PanelOnline()) { Info=TEXT("Console distrutta   /   F  Rientra"); }
				else if (Fleet->Dropping(Idx)) { Info = FString::Printf(TEXT("Sbarco in corso    %d / 6"), Sent); }
				else if (Sent >= 6) { Info = TEXT("Stiva esaurita   /   F fuori dalla console"); }
				else if (It->AtDispatch(P->GetActorLocation())) { Info = TEXT("[F]  Sbarca truppe e mezzi"); }
				else { Info = FString::Printf(TEXT("Console   %.0f m    /    %d fanti   %d mezzi"),
					FVector::Dist(P->GetActorLocation(),It->DispatchPanel()) / 100.f, FMath::Max(0,4-Sent), int32(It->BayOnline(0))+int32(It->BayOnline(1))); }
			}
			else if (Section == 4) { Info = It->HelmOnline() ? TEXT("Scala laterale per la pista   /   Timone a prua") : TEXT("Timone distrutto   /   Scala per la pista"); }
			else if (Section==1) { Info=TEXT("Croce verde  cure    /    Giallo  munizioni"); }
			else { Info = TEXT("Ciano  via tecnica    /    Giallo  via armeria"); }
			const float Unit = FMath::Min(U,Canvas->ClipX / 1180.f);
			const float Left = (Canvas->ClipX - 580.f*Unit)*0.5f, TopY = 112.f*Unit;
			const FLinearColor Signal = bSame ? FLinearColor(0.13f,0.96f,0.82f) : FLinearColor(1.f,0.48f,0.16f);
			DrawRect(FLinearColor(0.004f,0.015f,0.029f,0.9f),Left,TopY,580.f*Unit,83.f*Unit);
			for (int32 J=0; J<5; ++J)
			{
				const float X = Left + J*116.f*Unit;
				const FLinearColor Ink = J == Section ? Signal : FLinearColor(0.56f,0.72f,0.79f);
				DrawRect(Ink,X,TopY,112.f*Unit,(J == Section ? 5.f : 1.f)*Unit);
				Text(Names[J],X+56.f*Unit,TopY+10.f*Unit,Ink,0.39f*Unit,true);
			}
			const FString Caption = FString(bRoof ? TEXT("PISTA") : Room) + TEXT("   /   ") + Info;
			const float Size = 0.48f*Unit;
			Text(Caption,Canvas->ClipX*0.5f,TopY+43.f*Unit,FLinearColor::White,
				Size*FMath::Min(1.f,552.f*Unit/FMath::Max(1.f,TextWidth(Caption,Size))),true);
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
				Text(FString::Printf(TEXT("%s  %.0f m"), E.Name, FVector::Dist(P->GetActorLocation(), E.At) / 100.f), Sc.X, Sc.Y - 26.f * U, DC, 0.45f * U, true);
			}
		}
	}
	// (Claude di Manu) LA VITA DELL'INCROCIATORE che stai mirando (fino a 5 km): nome e barra, restano 3 s dopo l'ultimo colpo d'occhio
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
			if (LastCap >= 0 && Now - SeenT < 3.f && !Sky->IsCapitalSinking(LastCap))
			{
				const int32 Sd = Sky->GetCapitalSide(LastCap);
				const float HP = Sky->GetCapitalHealth01(LastCap);
				const float BW = 520.f * U, BH = 14.f * U, BX = Canvas->ClipX * 0.5f - BW * 0.5f, BY = Canvas->ClipY * 0.27f;
				Text(FString::Printf(TEXT("%s DEI %s%s"), AEyeSkyWar::CapitalName(Sd), SideName(Sd), Sd == P->GetFaction() ? TEXT(" (VOSTRO)") : TEXT("")), Canvas->ClipX * 0.5f, BY - 24.f * U, SideColor(Sd), 0.6f * U, true);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f), BX - 2.f * U, BY - 2.f * U, BW + 4.f * U, BH + 4.f * U);
				DrawRect(FLinearColor(0.25f, 0.05f, 0.04f, 0.9f), BX, BY, BW, BH);
				DrawRect(HP > 0.5f ? FLinearColor(0.85f, 0.75f, 0.2f) : FLinearColor(0.95f, 0.25f, 0.1f), BX, BY, BW * HP, BH);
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
	const bool bCity = War->GetHud(P->GetActorLocation(), H);
	// (Claude di Manu) IL CORRIDOIO: in che zona sei e se puoi chiamare aiuti (in alto a destra, sempre)
	{
		const int32 Z = EyeConquest::ZoneAt(this, P->GetActorLocation());
		const FLayout* ZL = EyeConquest::Get(this);
		if (Z >= 0 && ZL && (!bCity || bOrders || EyeConquest::FlakAgainst(this,Z,Mine)>0))
		{
			const bool bF = EyeConquest::IsFriendly(this, Z, Mine), bR = !bF && EyeConquest::IsFrontier(this, Z, Mine);
			const FLinearColor ZC = bF ? SideColor(Mine) : (bR ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor(0.75f, 0.3f, 0.25f));
			const FString L1 = FString::Printf(TEXT("ZONA: %s%s"), *ZL->Cities[Z].Name, ZL->Cities[Z].bLanding ? TEXT(" (SBARCO)") : TEXT(""));
			const FString L2 = bF ? TEXT("ZONA AMICA: AIUTI SI'") : (bR ? TEXT("FRONTE: AIUTI SI'") : TEXT("FUORI DAL CORRIDOIO: NIENTE AIUTI"));
			const int32 NF = EyeConquest::FlakAgainst(this, Z, Mine);
			const FString L3 = NF > 0 ? FString::Printf(TEXT("CONTRAEREA NEMICA: %d TORRETTE"), NF) : FString();
			const float ZX = SW - 20.f * U;
			Text(L1, ZX - TextWidth(L1, 0.5f * U), 230.f * U, ZC, 0.5f * U);
			Text(L2, ZX - TextWidth(L2, 0.5f * U), 250.f * U, ZC, 0.5f * U);
			if (!L3.IsEmpty()) { Text(L3, ZX - TextWidth(L3, 0.45f * U), 270.f * U, FLinearColor(1.f, 0.45f, 0.2f), 0.45f * U); }
		}
	}
	if (bCity)
	{
		// --- il pannello della citta' (in alto, al centro) ---
		const float BoxW = 44.f * U;
		const float PW = 640.f * U;   // (Claude di Simo) la citta' intera: niente piu' caselle dei punti
		const float CX = SW * 0.5f, Y0 = 90.f * U;   // (Claude di Simo) sotto la bussola e i suoi segni (prima li copriva)
		const float PH = (bOrders ? (H.NextFaction >= 0 ? 194.f : 170.f) : (H.NextFaction >= 0 ? 98.f : 78.f)) * U;   // (Manu) +16: la riga delle caserme; (Claude di Manu) +18: i generali IA
		DrawRect(WPanel, CX - PW * 0.5f, Y0 - 6.f * U, PW, PH);
		const FLinearColor OC = H.Owner >= 0 ? SideColor(H.Owner) : WBone;
		DrawRect(OC, CX - PW * 0.5f, Y0 - 6.f * U, PW, 3.f * U);
		const FString Who = H.Owner >= 0 ? FString::Printf(TEXT("DEI %s%s"), SideName(H.Owner), H.Owner == Mine ? TEXT(" (VOSTRA)") : TEXT("")) : FString(TEXT("CONTESA"));
		Text(FString::Printf(TEXT("%s  -  %s"), *H.Name, *Who), CX, Y0, OC, 0.62f * U, true);
		if (bOrders) Text(FString::Printf(TEXT("%s   -   IL GOVERNO: %s"), *H.Planet, SideName(H.Governor)), CX, Y0 + 20.f * U, WDim, 0.53f * U, true);
		// (Claude di Simo) TUTTA LA CITTA' E' LA ZONA: niente piu' punti A, B, C... La BATTAGLIA A TEMPO (10 min): punti per chi
		// sta in citta' con le truppe, per le uccisioni e per chi la difende; a fine tempo chi ha piu' punti prende la citta'
		const float BY = Y0 + (bOrders ? 40.f : 21.f) * U;
		if (H.bRound && H.RoundLeft > 0.f)
		{
			const int32 Sec = FMath::CeilToInt(H.RoundLeft);
			Text(FString::Printf(TEXT("BATTAGLIA PER LA CITTA'   %d:%02d"), Sec / 60, Sec % 60), CX, BY - 2.f * U, WGold, 0.62f * U, true);
			int32 Top = 1;
			for (int32 s = 0; s < Sides; ++s) { Top = FMath::Max(Top, H.Score[s]); }
			float SX = CX - PW * 0.5f + 20.f * U;
			const float SBW = (PW - 40.f * U) / Sides - 8.f * U;
			for (int32 s = 0; s < Sides; ++s)
			{
				const FLinearColor C = SideColor(s);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), SX, BY + 22.f * U, SBW, 8.f * U);
				DrawRect(C, SX, BY + 22.f * U, SBW * H.Score[s] / float(Top), 8.f * U);
				Text(FString::Printf(TEXT("%s %d"), SideName(s), H.Score[s]), SX, BY + 32.f * U, s == Mine ? FLinearColor::White : C, 0.48f * U);
				SX += SBW + 8.f * U;
			}
		}
		else if (H.bRound)
		{
			Text(FString::Printf(TEXT("BATTAGLIA FINITA: HANNO VINTO I %s"), SideName(H.RoundWinner)), CX, BY + 6.f * U, SideColor(H.RoundWinner), 0.6f * U, true);
		}
		else
		{
			Text(TEXT("PRIMA I GENERATORI (SCUDO GIU'), POI LE CASERME NEMICHE. LE TUE LE RIPARANO I TUOI OPERAI (DALLA RUOTA)"), CX, BY + 6.f * U, WDim, 0.5f * U, true);
		}
		// (Manu) LE CASERME della citta': di chi sono, quante in piedi, rovine e cantieri
		if (bOrders)
		{
			int32 Up[4] = { 0, 0, 0, 0 }, Ruins = 0, Sites = 0;
			for (const FEyeWarHudPoint& Pt : H.Points)
			{
				if (Pt.HP > 0) { ++Up[FMath::Clamp(Pt.Owner, 0, 3)]; }
				else if (Pt.Builder >= 0) { ++Sites; }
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
				// (Claude di Manu) lo scudo: acceso (col generatore) o giu'
				const FLinearColor ShC(0.35f, 0.65f, 1.f);
				if (Pt.Gen > 0) { Text(Pt.Owner == Mine ? TEXT("SCUDO ACCESO") : TEXT("SCUDO ACCESO: COLPISCI IL GENERATORE"), Sc.X, Sc.Y + 9.f * U, ShC, 0.4f * U, true); }
				else if (Pt.GenRepair > 0) { Text(FString::Printf(TEXT("SCUDO GIU' - OPERAI AL GENERATORE %d%%"), Pt.GenRepair), Sc.X, Sc.Y + 9.f * U, WGold, 0.4f * U, true); }
				else { Text(Pt.Owner == Mine ? TEXT("SCUDO GIU': F11 MANDA GLI OPERAI") : TEXT("SCUDO GIU': ORA SI PUO' DISTRUGGERE"), Sc.X, Sc.Y + 9.f * U, FLinearColor(1.f, 0.4f, 0.2f), 0.4f * U, true); }
				// il segno sul generatore (vicino)
				if (Pt.Gen > 0 && Pt.Dist < 16000.f)
				{
					const FVector Gs = Canvas->Project(Pt.Generator + FVector(0.f, 0.f, 650.f));
					if (Gs.Z > 0.f && Gs.X > 0.f && Gs.X < SW && Gs.Y > Y0 + PH + 20.f * U && Gs.Y < SH)
					{
						Text(TEXT("GENERATORE"), Gs.X, Gs.Y - 14.f * U, ShC, 0.4f * U, true);
						DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Gs.X - 40.f * U, Gs.Y, 80.f * U, 5.f * U);
						DrawRect(ShC, Gs.X - 40.f * U, Gs.Y, 80.f * U * Pt.Gen / 100.f, 5.f * U);
					}
				}
			}
			else if (Pt.Builder >= 0)
			{
				const FLinearColor BC = SideColor(Pt.Builder);
				Text(FString::Printf(TEXT("CANTIERE DEI %s  %d%%"), SideName(Pt.Builder), FMath::RoundToInt(Pt.Build * 100.f)), Sc.X, Sc.Y - 16.f * U, BC, 0.46f * U, true);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Sc.X - BW2 * 0.5f, Sc.Y, BW2, 6.f * U);
				DrawRect(BC, Sc.X - BW2 * 0.5f, Sc.Y, BW2 * Pt.Build, 6.f * U);
			}
			else
			{
				Text(FString::Printf(TEXT("ROVINE: %s"), *Pt.Name), Sc.X, Sc.Y - 16.f * U, WDim, 0.46f * U, true);
				Text(TEXT("F11: MANDA GLI OPERAI"), Sc.X, Sc.Y, WGold, 0.42f * U, true);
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
			Text(FString::Printf(TEXT("IN ARRIVO: OFFENSIVA DEI %s, %d SOLDATI FRA %d s"), SideName(H.NextFaction), H.NextTroops, FMath::CeilToInt(H.NextIn)), CX, BY + (bOrders ? BoxW + 66.f * U : 51.f*U), SideColor(H.NextFaction), 0.56f * U, true);
		}
	}
	// --- il generale: punti comando, squadre, ordini (a destra) ---
	if (bCity || War->GetMySquads() > 0)
	{
		const float X = 40.f * U, Y = 178.f * U;   // (Claude di Simo) a sinistra sotto gli obiettivi (prima copriva lo scanner a destra)
		const float Max = War->GetMaxCP(), Cp = War->GetCP();
		DrawRect(WPanel, X - 10.f * U, Y - 8.f * U, 350.f * U, (bOrders ? 324.f : 81.f) * U);
		Text(TEXT("BLOC MAIUSC    /    ORDINI"), X, Y, WGold, 0.54f * U);
		Text(FString::Printf(TEXT("PUNTI COMANDO %d/%d  (+%.1f/s)"), FMath::FloorToInt(Cp), FMath::RoundToInt(Max), War->GetCPRate()), X, Y + 20.f * U, WBone, 0.50f * U);
		DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), X, Y + 42.f * U, 330.f * U, 7.f * U);
		DrawRect(WGold, X, Y + 42.f * U, 330.f * U * FMath::Clamp(Cp / Max, 0.f, 1.f), 7.f * U);
		Text(FString::Printf(TEXT("LE TUE SQUADRE: %d  (%d SOLDATI)"), War->GetMySquads(), War->GetMySoldiers()), X, Y + 54.f * U, WBone, 0.50f * U);
		float LY = Y + 80.f * U;
		for (uint8 o = 0; bOrders && o < EyeGeneral::WheelOrders; ++o)
		{
			const float Cost = EyeGeneral::Cost(o);
			const bool bOk = Cp >= Cost;
			// (Manu) niente piu' tasti F: si danno dalla ruota (BLOC MAIUSC)
			const TCHAR* Nm = o == EyeGeneral::Call ? EyeGeneral::CallName(Mine) : EyeGeneral::Name(o);
			Text(Cost > 0.f ? FString::Printf(TEXT("%s  (%d)"), Nm, FMath::RoundToInt(Cost)) : FString(Nm), X, LY, bOk ? (War->GetLastOrder() == o ? FLinearColor::White : WBone) : WDim, 0.47f * U);
			LY += 17.5f * U;
		}
		if (bOrders) Text(TEXT("M    /    MAPPA DELLA GUERRA"), X, LY + 2.f * U, WGold, 0.43f * U);
	}
	// --- (Manu) SCEGLI DOVE: il segno sul punto dell'ordine ---
	if (War->GetAimOrder() >= 0)
	{
		const FVector Sp = Canvas->Project(War->GetAimAt());
		const FLinearColor C = War->GetAimOrder() == EyeGeneral::Attack ? SideColor(Mine) : FLinearColor(1.f, 0.25f, 0.1f);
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
		Text(FString::Printf(TEXT("PUNTI COMANDO %d"), FMath::FloorToInt(War->GetCP())), CX, CY + 12.f * U, WGold, 0.56f * U, true);
		for (int32 o = 0; o < EyeGeneral::WheelOrders; ++o)
		{
			const float A = o * 2.f * PI / EyeGeneral::WheelOrders;
			const float X = CX + FMath::Sin(A) * R, Y = CY - FMath::Cos(A) * R;
			const bool bPick = War->GetWheelPick() == o;
			const float Cost = EyeGeneral::Cost((uint8)o);
			const bool bOk = War->GetCP() >= Cost;
			const float BW = 150.f * U, BH = 44.f * U;
			DrawRect(bPick ? SideColor(Mine) * FLinearColor(1, 1, 1, 0.9f) : FLinearColor(0.03f, 0.03f, 0.04f, 0.85f), X - BW * 0.5f, Y - BH * 0.5f, BW, BH);
			const FLinearColor TC = bPick ? FLinearColor::Black : (bOk ? WBone : WDim);
			Text(o == EyeGeneral::Call ? EyeGeneral::CallName(Mine) : EyeGeneral::Name((uint8)o), X, Y - 16.f * U, TC, 0.53f * U, true);
			Text(Cost > 0.f ? FString::Printf(TEXT("%d PUNTI"), FMath::RoundToInt(Cost)) : FString(TEXT("GRATIS")), X, Y + 2.f * U, bPick ? FLinearColor::Black : WGold, 0.45f * U, true);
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
	// --- LA GALASSIA ---
	DrawRect(FLinearColor(0.f, 0.005f, 0.015f, 0.96f), 0, 60.f * U, SW, SH - 60.f * U);
	if (GWarPlanet < 0) { GWarPlanet = FMath::Clamp(MapPl, 0, SystemCount - 1); }
	// in alto: le tre fazioni
	{
		float X = 40.f * U;
		const float Y = 70.f * U;
		for (int32 F = 0; F < 3; ++F)
		{
			int32 Pts = 0, Cities = 0, Planets = 0, Troops = 0;
			for (uint8 O : S->Owners) { Pts += O == F ? 1 : 0; }
			for (int32 c = 0; c < L->Cities.Num(); ++c) { Cities += CityOwner(this, c) == F ? 1 : 0; Troops += Garrison(this, c, F); }
			for (int32 pl = 0; pl < SystemCount; ++pl) { Planets += PlanetOwner(this, pl) == F ? 1 : 0; }
			const FLinearColor C = SideColor(F);
			DrawRect(FLinearColor(C.R * 0.15f, C.G * 0.15f, C.B * 0.15f, 0.9f), X, Y, 380.f * U, 64.f * U);
			DrawRect(C, X, Y, 4.f * U, 64.f * U);
			Text(FString::Printf(TEXT("%s%s"), SideName(F), F == Mine ? TEXT("  (LA TUA FAZIONE)") : TEXT("")), X + 14.f * U, Y + 6.f * U, C, 0.52f * U);
			Text(FString::Printf(TEXT("PIANETI %d   CITTA' %d   PUNTI %d"), Planets, Cities, Pts), X + 14.f * U, Y + 28.f * U, WBone, 0.52f * U);
			Text(FString::Printf(TEXT("SOLDATI IN CAMPO %d   RISERVA %d"), Troops, S->Reserve.IsValidIndex(F) ? S->Reserve[F] : 0), X + 14.f * U, Y + 44.f * U, WDim, 0.52f * U);
			X += 400.f * U;
		}
		if (S->Winner != 255) { Text(FString::Printf(TEXT("LA GALASSIA E' DEI %s"), SideName(S->Winner)), SW - 40.f * U, Y + 20.f * U, SideColor(S->Winner), 0.7f * U); }
	}
	// a sinistra: i 15 pianeti (5 x 3), clic = scegli
	const float GX = 40.f * U, GY = 150.f * U, CW = 150.f * U, CH = 92.f * U;
	for (int32 pl = 0; pl < SystemCount; ++pl)
	{
		const float X = GX + (pl % 5) * (CW + 10.f * U), Y = GY + (pl / 5) * (CH + 10.f * U);
		const bool bSel = pl == GWarPlanet;
		const bool bHover = MouseX >= X && MouseX <= X + CW && MouseY >= Y && MouseY <= Y + CH;
		const int32 O = PlanetOwner(this, pl);
		DrawRect(bSel ? FLinearColor(0.12f, 0.1f, 0.06f, 0.95f) : (bHover ? FLinearColor(0.07f, 0.07f, 0.08f, 0.95f) : FLinearColor(0.03f, 0.03f, 0.04f, 0.9f)), X, Y, CW, CH);
		DrawRect(O >= 0 ? SideColor(O) : WDim, X, Y, CW, 3.f * U);
		Text(Planet(pl).Name, X + 8.f * U, Y + 8.f * U, Planet(pl).Atmo, 0.60f * U);
		for (int32 F = 0; F < 3; ++F) { if (HomePlanet(F) == pl) { Text(TEXT("CASA"), X + CW - 8.f * U - TextWidth(TEXT("CASA"), 0.44f * U), Y + 10.f * U, SideColor(F), 0.44f * U); } }
		int32 N[Sides];
		PlanetShares(this, pl, N);
		int32 Tot = 0;
		for (int32 s = 0; s < Sides; ++s) { Tot += N[s]; }
		float BX = X + 8.f * U;
		for (int32 s = 0; s < Sides; ++s)
		{
			const float W = (CW - 16.f * U) * N[s] / FMath::Max(1, Tot);
			DrawRect(SideColor(s), BX, Y + 36.f * U, W, 10.f * U);
			BX += W;
		}
		Text(FString::Printf(TEXT("%d CITTA'  %d PUNTI"), L->PlanetCities.IsValidIndex(pl) ? L->PlanetCities[pl].Num() : 0, Tot), X + 8.f * U, Y + 52.f * U, WDim, 0.47f * U);
		// le offensive in viaggio verso questo pianeta
		int32 Inc[3] = { 0, 0, 0 };
		for (const FEyeNetOffensive& Of : S->Offensives) { if (L->Cities.IsValidIndex(Of.City) && L->Cities[Of.City].Planet == pl && Of.Faction < 3) { ++Inc[Of.Faction]; } }
		float IX = X + 8.f * U;
		for (int32 F = 0; F < 3; ++F) { for (int32 k = 0; k < Inc[F]; ++k) { DrawRect(SideColor(F), IX, Y + 72.f * U, 8.f * U, 8.f * U); IX += 11.f * U; } }
		if (bHover && bClick) { GWarPlanet = pl; WarMapCity = -1; bClick = false; }
	}
	// le offensive in viaggio (sotto i pianeti)
	{
		float Y = GY + 3.f * (CH + 10.f * U) + 10.f * U;
		Text(TEXT("OFFENSIVE IN VIAGGIO"), GX, Y, WGold, 0.62f * U);
		Y += 26.f * U;
		int32 Shown = 0;
		for (const FEyeNetOffensive& Of : S->Offensives)
		{
			if (!L->Cities.IsValidIndex(Of.City) || Shown >= 8) { continue; }
			const FCityInfo& CI = L->Cities[Of.City];
			Text(FString::Printf(TEXT("%s -> %s (%s): %d SOLDATI, FRA %d s%s"), SideName(Of.Faction), *CI.Name, *Planet(CI.Planet).Name, Of.Troops, FMath::Max(0, FMath::CeilToInt(Of.Arrive - S->Clock)), Of.bOrdered ? TEXT("  [ORDINE]") : TEXT("")),
				GX, Y, SideColor(Of.Faction), 0.4f * U);
			Y += 24.f * U;
			++Shown;
		}
		if (Shown == 0) { Text(TEXT("NESSUNA"), GX, Y, WDim, 0.52f * U); }
	}
	// a destra: le citta' del pianeta scelto
	{
		const float X = GX + 5.f * (CW + 10.f * U) + 30.f * U;
		float Y = GY;
		const float W = SW - X - 40.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 14.f * U, Y - 14.f * U, W + 28.f * U, SH - Y - 30.f * U);
		Text(FString::Printf(TEXT("%s: LE CITTA'"), *Planet(GWarPlanet).Name), X, Y, Planet(GWarPlanet).Atmo, 0.6f * U);
		Y += 36.f * U;
		if (L->PlanetCities.IsValidIndex(GWarPlanet))
		{
			for (int32 c : L->PlanetCities[GWarPlanet])
			{
				const FCityInfo& CI = L->Cities[c];
				const bool bSel = c == WarMapCity;
				const bool bHover = MouseX >= X && MouseX <= X + W && MouseY >= Y - 2.f * U && MouseY <= Y + 46.f * U;
				if (bSel || bHover) { DrawRect(FLinearColor(0.1f, 0.09f, 0.06f, 0.8f), X - 6.f * U, Y - 4.f * U, W + 12.f * U, 50.f * U); }
				const int32 O = CityOwner(this, c);
				Text(FString::Printf(TEXT("%s%s"), *CI.Name, CI.bLanding ? TEXT("  (SBARCO)") : TEXT("")), X, Y, O >= 0 ? SideColor(O) : WBone, 0.62f * U);
				{
					const bool bF = EyeConquest::IsFriendly(this, c, Mine), bR = !bF && EyeConquest::IsFrontier(this, c, Mine);
					const TCHAR* St = bF ? TEXT("TUA") : (bR ? TEXT("FRONTE") : TEXT("FUORI DAL CORRIDOIO"));
					Text(St, X + W - TextWidth(St, 0.44f * U) - CI.NumPoints * 16.f * U - 12.f * U, Y + 4.f * U, bF ? SideColor(Mine) : (bR ? FLinearColor(1.f, 0.85f, 0.2f) : WDim), 0.44f * U);
				}
				FString Tr;
				for (int32 s = 0; s < Sides; ++s) { const int32 G = Garrison(this, c, s); if (G > 0) { Tr += FString::Printf(TEXT("%s%s %d"), Tr.IsEmpty() ? TEXT("") : TEXT("  "), SideName(s), G); } }
				Text(FString::Printf(TEXT("%s   %s"), O >= 0 ? *FString::Printf(TEXT("DEI %s"), SideName(O)) : TEXT("CONTESA"), *Tr), X, Y + 24.f * U, WDim, 0.47f * U);
				// i punti: quadratini
				float PX = X + W - CI.NumPoints * 16.f * U;
				for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { DrawRect(SideColor(PointOwner(this, p)), PX, Y + 4.f * U, 12.f * U, 12.f * U); PX += 16.f * U; }
				if (bHover && bClick) { WarMapCity = c; bClick = false; }
				Y += 54.f * U;
			}
		}
		// l'ordine
		Y = FMath::Max(Y + 10.f * U, SH - 190.f * U);
		if (L->Cities.IsValidIndex(WarMapCity))
		{
			const FCityInfo& CI = L->Cities[WarMapCity];
			const bool bOurs = CityOwner(this, WarMapCity) == Mine;
			const bool bOrdered = S->Order.IsValidIndex(Mine) && S->Order[Mine] == WarMapCity;
			const bool bOut = !bOurs && !EyeConquest::InCorridor(this, WarMapCity, Mine);   // (Claude di Manu) il corridoio
			Text(CI.Name, X, Y, WGold, 0.5f * U);
			const bool bAss = War->IsPickingAssault();
			if (Button(X, Y + 26.f * U, 330.f * U, 36.f * U, bOurs ? TEXT("E' GIA' VOSTRA") : (bOut ? TEXT("FUORI DAL CORRIDOIO") : (bOrdered ? TEXT("OFFENSIVA GIA' ORDINATA") : (bAss ? TEXT("LANCIA L'ASSALTO QUI") : TEXT("ORDINA L'OFFENSIVA QUI")))), !bOurs && !bOrdered && !bOut, SideColor(Mine)))
			{
				if (bAss)
				{
					// (Manu) l'assalto scelto dalla ruota: parte sulla citta' cliccata, poi si torna a giocare
					if (War->IssueOrder(EyeGeneral::Assault, WarMapCity)) { War->StopPickingAssault(); P->CloseMenu(); }
				}
				else { War->IssueOrder(EyeGeneral::Offensive, WarMapCity); }
			}
		}
		else { Text(War->IsPickingAssault() ? TEXT("ASSALTO: CLICCA LA CITTA' DA ATTACCARE (A DESTRA I PIANETI)") : TEXT("CLIC SU UNA CITTA' PER ORDINARE L'OFFENSIVA DELLA TUA FAZIONE"), X, Y, War->IsPickingAssault() ? WGold : WDim, 0.52f * U); }
		if (S->Order.IsValidIndex(Mine) && L->Cities.IsValidIndex(S->Order[Mine]))
		{
			Text(FString::Printf(TEXT("ORDINE DEI %s: %s"), SideName(Mine), *L->Cities[S->Order[Mine]].Name), X, Y + 72.f * U, SideColor(Mine), 0.52f * U);
		}
		// chi ospita puo' ricominciare la guerra (due clic)
		if (!EyeNet::IsClient(this))
		{
			const float Now = GetWorld()->GetRealTimeSeconds();
			const bool bAsk = Now - GResetAsk < 3.f;
			if (Button(X, SH - 80.f * U, 330.f * U, 34.f * U, bAsk ? TEXT("SICURO? CLICCA ANCORA") : TEXT("RICOMINCIA LA GUERRA"), true, FLinearColor(0.8f, 0.2f, 0.15f)))
			{
				if (bAsk) { War->ResetWar(); GResetAsk = -100.f; }
				else { GResetAsk = Now; }
			}
		}
	}
	return true;
}
