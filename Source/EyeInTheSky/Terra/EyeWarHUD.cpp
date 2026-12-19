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
	const FLinearColor WPanel(0.02f, 0.02f, 0.025f, 0.78f);
	int32 GWarPlanet = -1;
	float GResetAsk = -100.f;

	const TCHAR* KindTag(EPointKind K)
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
	AEyeWar* War = AEyeWar::Get(this);
	if (!War || !P || P->IsInMenu() || !EyeConquest::IsRunning(this)) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float T = GetWorld()->GetTimeSeconds();
	const int32 Mine = P->GetFaction();
	FEyeWarHud H;
	const bool bCity = War->GetHud(P->GetActorLocation(), H);
	if (bCity)
	{
		// --- il pannello della citta' (in alto, al centro) ---
		const int32 NP = H.Points.Num();
		const float BoxW = 44.f * U, Gap = 6.f * U;
		const float PW = FMath::Max(520.f * U, NP * (BoxW + Gap) + 40.f * U);
		const float CX = SW * 0.5f, Y0 = 52.f * U;
		const float PH = (H.NextFaction >= 0 ? 160.f : 136.f) * U;
		DrawRect(WPanel, CX - PW * 0.5f, Y0 - 6.f * U, PW, PH);
		const FLinearColor OC = H.Owner >= 0 ? SideColor(H.Owner) : WBone;
		DrawRect(OC, CX - PW * 0.5f, Y0 - 6.f * U, PW, 3.f * U);
		const FString Who = H.Owner >= 0 ? FString::Printf(TEXT("DEI %s%s"), SideName(H.Owner), H.Owner == Mine ? TEXT(" (VOSTRA)") : TEXT("")) : FString(TEXT("CONTESA"));
		Text(FString::Printf(TEXT("%s  -  %s"), *H.Name, *Who), CX, Y0, OC, 0.62f * U, true);
		Text(FString::Printf(TEXT("%s   -   IL GOVERNO: %s"), *H.Planet, SideName(H.Governor)), CX, Y0 + 20.f * U, WDim, 0.53f * U, true);
		// i punti
		const float BX0 = CX - (NP * (BoxW + Gap) - Gap) * 0.5f;
		const float BY = Y0 + 40.f * U;
		for (int32 i = 0; i < NP; ++i)
		{
			const FEyeWarHudPoint& Pt = H.Points[i];
			const float X = BX0 + i * (BoxW + Gap);
			const FLinearColor C = SideColor(Pt.Owner);
			const bool bHot = Pt.Capper >= 0;
			const float Blink = bHot ? 0.6f + 0.4f * FMath::Abs(FMath::Sin(T * 4.f)) : 1.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - 2.f * U, BY - 2.f * U, BoxW + 4.f * U, BoxW + 4.f * U);
			DrawRect(C * Blink * FLinearColor(1, 1, 1, 0.85f), X, BY, BoxW, BoxW);
			Text(FString(1, &Pt.Letter), X + BoxW * 0.5f, BY + 6.f * U, Pt.Owner == 1 ? FLinearColor(0.1f, 0.08f, 0.05f) : FLinearColor::White, 0.7f * U, true);
			if (Pt.Kind == EPointKind::Government) { DrawRect(WGold, X + 4.f * U, BY + 3.f * U, BoxW - 8.f * U, 3.f * U); }
			if (bHot)
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), X, BY + BoxW + 3.f * U, BoxW, 5.f * U);
				DrawRect(SideColor(Pt.Capper), X, BY + BoxW + 3.f * U, BoxW * FMath::Clamp(Pt.Progress, 0.f, 1.f), 5.f * U);
			}
		}
		// le truppe
		FString Tr;
		for (int32 s = 0; s < Sides; ++s)
		{
			if (H.Troops[s] <= 0 && H.Alive[s] <= 0) { continue; }
			Tr += FString::Printf(TEXT("%s%s %d (IN CAMPO %d)"), Tr.IsEmpty() ? TEXT("") : TEXT("    "), SideName(s), H.Troops[s], H.Alive[s]);
		}
		Text(Tr, CX, BY + BoxW + 12.f * U, WBone, 0.53f * U, true);
		if (H.NextFaction >= 0)
		{
			Text(FString::Printf(TEXT("IN ARRIVO: OFFENSIVA DEI %s, %d SOLDATI FRA %d s"), SideName(H.NextFaction), H.NextTroops, FMath::CeilToInt(H.NextIn)), CX, BY + BoxW + 34.f * U, SideColor(H.NextFaction), 0.56f * U, true);
		}
		// --- le bandiere dei punti sullo schermo (solo davanti, solo in questa citta') ---
		const FVector Eye = P->GetEye();
		const FVector Fwd = P->GetView().Vector();
		const FEyeWarHudPoint* Here = nullptr;
		for (const FEyeWarHudPoint& Pt : H.Points)
		{
			const FVector To = Pt.Top - Eye;
			if (Pt.Dist < 1500.f * 1.2f && !Here) { Here = &Pt; }
			if (FVector::DotProduct(To, Fwd) < 100.f) { continue; }
			const FVector S = Project(Pt.Top + FVector(0.f, 0.f, 300.f));
			if (S.X < 0.f || S.X > SW || S.Y < 0.f || S.Y > SH) { continue; }
			const FLinearColor C = SideColor(Pt.Owner);
			const float Sz = 13.f * U;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), S.X - Sz - 2.f * U, S.Y - Sz - 2.f * U, 2.f * Sz + 4.f * U, 2.f * Sz + 4.f * U);
			DrawRect(C * FLinearColor(1, 1, 1, 0.85f), S.X - Sz, S.Y - Sz, 2.f * Sz, 2.f * Sz);
			Text(FString(1, &Pt.Letter), S.X, S.Y - Sz + 2.f * U, Pt.Owner == 1 ? FLinearColor(0.1f, 0.08f, 0.05f) : FLinearColor::White, 0.55f * U, true);
			Text(FString::Printf(TEXT("%d m"), FMath::RoundToInt(Pt.Dist / 100.f)), S.X, S.Y + Sz + 2.f * U, C, 0.50f * U, true);
			if (Pt.Capper >= 0)
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), S.X - Sz, S.Y + Sz + 18.f * U, 2.f * Sz, 4.f * U);
				DrawRect(SideColor(Pt.Capper), S.X - Sz, S.Y + Sz + 18.f * U, 2.f * Sz * Pt.Progress, 4.f * U);
			}
		}
		// --- sei su un punto: la grande barra ---
		for (const FEyeWarHudPoint& Pt : H.Points)
		{
			const float ZR = Pt.Kind == EPointKind::Government ? 1700.f : (Pt.Kind == EPointKind::Fort ? 1300.f : 1400.f);
			if (Pt.Dist > ZR) { continue; }
			const float BW = 380.f * U, BX = SW * 0.5f - BW * 0.5f, BY2 = SH * 0.68f;
			FString Msg;
			FLinearColor C = SideColor(Pt.Owner);
			if (Pt.Capper >= 0)
			{
				C = SideColor(Pt.Capper);
				Msg = Pt.Capper == Mine ? FString::Printf(TEXT("STATE CONQUISTANDO %c - %s"), Pt.Letter, *Pt.Name)
					: FString::Printf(TEXT("I %s PRENDONO %c - DIFENDILO!"), SideName(Pt.Capper), Pt.Letter);
			}
			else if (Pt.Owner == Mine) { Msg = FString::Printf(TEXT("%c - %s: E' VOSTRO"), Pt.Letter, *Pt.Name); }
			else
			{
				bool bLocked = false;
				if (Pt.Kind == EPointKind::Government) { for (const FEyeWarHudPoint& Q : H.Points) { bLocked |= &Q != &Pt && Q.Owner != Mine; } }
				Msg = bLocked ? FString::Printf(TEXT("%c - %s: PRIMA PRENDETE TUTTI GLI ALTRI PUNTI"), Pt.Letter, *Pt.Name)
					: FString::Printf(TEXT("%c - %s (%s): RESTA QUI CON LE TUE TRUPPE PER PRENDERLO"), Pt.Letter, *Pt.Name, KindTag(Pt.Kind));
			}
			DrawRect(WPanel, BX - 10.f * U, BY2 - 26.f * U, BW + 20.f * U, 52.f * U);
			Text(Msg, SW * 0.5f, BY2 - 22.f * U, C, 0.58f * U, true);
			DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), BX, BY2 + 4.f * U, BW, 10.f * U);
			if (Pt.Capper >= 0) { DrawRect(C, BX, BY2 + 4.f * U, BW * Pt.Progress, 10.f * U); }
			FString Cnt;
			for (int32 s = 0; s < Sides; ++s) { if (Pt.Count[s] > 0) { Cnt += FString::Printf(TEXT("%s%s %d"), Cnt.IsEmpty() ? TEXT("") : TEXT("  "), SideName(s), Pt.Count[s]); } }
			if (!Cnt.IsEmpty()) { Text(Cnt, SW * 0.5f, BY2 + 16.f * U, WDim, 0.47f * U, true); }
			break;
		}
	}
	// --- il generale: punti comando, squadre, ordini (a destra) ---
	if (bCity || War->GetMySquads() > 0)
	{
		const float X = SW - 360.f * U, Y = SH * 0.3f;
		const float Max = War->GetMaxCP(), Cp = War->GetCP();
		DrawRect(WPanel, X - 10.f * U, Y - 8.f * U, 350.f * U, 262.f * U);
		Text(TEXT("IL GENERALE"), X, Y, SideColor(Mine), 0.5f * U);
		Text(FString::Printf(TEXT("PUNTI COMANDO %d/%d  (+%.1f/s)"), FMath::FloorToInt(Cp), FMath::RoundToInt(Max), War->GetCPRate()), X, Y + 20.f * U, WBone, 0.50f * U);
		DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.9f), X, Y + 42.f * U, 330.f * U, 7.f * U);
		DrawRect(WGold, X, Y + 42.f * U, 330.f * U * FMath::Clamp(Cp / Max, 0.f, 1.f), 7.f * U);
		Text(FString::Printf(TEXT("LE TUE SQUADRE: %d  (%d SOLDATI)"), War->GetMySquads(), War->GetMySoldiers()), X, Y + 54.f * U, WBone, 0.50f * U);
		float LY = Y + 80.f * U;
		for (uint8 o = 0; o < 9; ++o)
		{
			const float Cost = EyeGeneral::Cost(o);
			const bool bOk = Cp >= Cost;
			const FString K = FString::Printf(TEXT("F%d"), o + 1);
			Text(K, X, LY, bOk ? WGold : WDim, 0.47f * U);
			Text(Cost > 0.f ? FString::Printf(TEXT("%s  (%d)"), EyeGeneral::Name(o), FMath::RoundToInt(Cost)) : FString(EyeGeneral::Name(o)), X + 40.f * U, LY, bOk ? (War->GetLastOrder() == o ? FLinearColor::White : WBone) : WDim, 0.47f * U);
			LY += 17.5f * U;
		}
		Text(TEXT("BLOC MAIUSC: LA RUOTA   M: LA GUERRA"), X, LY + 2.f * U, WDim, 0.43f * U);
	}
	// --- la ruota del generale ---
	if (War->IsWheelOpen())
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f, R = 190.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0, 0, SW, SH);
		Text(TEXT("GLI ORDINI DEL GENERALE"), CX, CY - 12.f * U, SideColor(Mine), 0.6f * U, true);
		Text(FString::Printf(TEXT("PUNTI COMANDO %d"), FMath::FloorToInt(War->GetCP())), CX, CY + 12.f * U, WGold, 0.56f * U, true);
		for (int32 o = 0; o < 9; ++o)
		{
			const float A = o * 2.f * PI / 9.f;
			const float X = CX + FMath::Sin(A) * R, Y = CY - FMath::Cos(A) * R;
			const bool bPick = War->GetWheelPick() == o;
			const float Cost = EyeGeneral::Cost((uint8)o);
			const bool bOk = War->GetCP() >= Cost;
			const float BW = 150.f * U, BH = 44.f * U;
			DrawRect(bPick ? SideColor(Mine) * FLinearColor(1, 1, 1, 0.9f) : FLinearColor(0.03f, 0.03f, 0.04f, 0.85f), X - BW * 0.5f, Y - BH * 0.5f, BW, BH);
			const FLinearColor TC = bPick ? FLinearColor::Black : (bOk ? WBone : WDim);
			Text(EyeGeneral::Name((uint8)o), X, Y - 16.f * U, TC, 0.53f * U, true);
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
	for (int32 c : L->PlanetCities[Planet])
	{
		const FCityInfo& CI = L->Cities[c];
		const int32 O = CityOwner(this, c);
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			Mark(L->Points[p].Feet(), SideColor(PointOwner(this, p)), FString(), 3.5f);
		}
		Mark(CI.Center(), O >= 0 ? SideColor(O) : WBone, CI.Name, 6.f);
	}
	(void)P;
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
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), LX - 16.f * U, LY - 16.f * U, 400.f * U, (60.f + L->PlanetCities[MapPl].Num() * 30.f) * U);
		Text(FString::Printf(TEXT("LA GUERRA SU %s"), *Planet(MapPl).Name), LX, LY, WGold, 0.6f * U);
		LY += 36.f * U;
		for (int32 c : L->PlanetCities[MapPl])
		{
			const FCityInfo& CI = L->Cities[c];
			int32 N[Sides];
			CityShares(this, c, N);
			const int32 O = CityOwner(this, c);
			Text(CI.Name.Left(26), LX, LY, O >= 0 ? SideColor(O) : WBone, 0.60f * U);
			float BX = LX + 250.f * U;
			for (int32 s = 0; s < Sides; ++s)
			{
				const float W = 110.f * U * N[s] / FMath::Max(1, CI.NumPoints);
				DrawRect(SideColor(s), BX, LY + 6.f * U, W, 10.f * U);
				BX += W;
			}
			LY += 30.f * U;
		}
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
				Text(CI.Name, X, Y, O >= 0 ? SideColor(O) : WBone, 0.62f * U);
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
			Text(CI.Name, X, Y, WGold, 0.5f * U);
			if (Button(X, Y + 26.f * U, 330.f * U, 36.f * U, bOurs ? TEXT("E' GIA' VOSTRA") : (bOrdered ? TEXT("OFFENSIVA GIA' ORDINATA") : TEXT("ORDINA L'OFFENSIVA QUI")), !bOurs && !bOrdered, SideColor(Mine)))
			{
				War->IssueOrder(EyeGeneral::Offensive, WarMapCity);
			}
		}
		else { Text(TEXT("CLIC SU UNA CITTA' PER ORDINARE L'OFFENSIVA DELLA TUA FAZIONE"), X, Y, WDim, 0.52f * U); }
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
