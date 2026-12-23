// EYE IN THE SKY - (Claude di Manu) LA MAPPA DELLA CONQUISTA, come il tabellone del Risiko.
//
//  - in alto le tre fazioni, il turno e i 15 pianeti; al centro IL PIANETA SCELTO diviso in TERRITORI fatti di quadretti (ogni
//    quadretto e' della citta' piu' vicina, come EyeConquest::ZoneAt), col colore di chi li tiene, le strade fra le citta'
//    confinanti, le armate in marcia, le mura, gli assedi e dove sei tu;
//  - a destra il territorio scelto: cosa da', chi c'e' dentro, le mosse del turno, QUANTE PROBABILITA' ha l'attacco, i dadi.
// Si apre dalla mappa (M) col bottone GUERRA GALATTICA. Le mosse le decide chi ospita (AEyeWar::IssueOrder).
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeTerraGen.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	const FLinearColor MBone(0.86f, 0.82f, 0.72f);
	const FLinearColor MDim(0.55f, 0.5f, 0.42f, 0.9f);
	const FLinearColor MGold(1.f, 0.78f, 0.25f);
	const FLinearColor MRed(1.f, 0.35f, 0.18f);
	int32 GPlanet = -1;
	float GAsk = -100.f;

	constexpr int32 GW = 84, GH = 50;   // i quadretti del tabellone

	/** Il disegno di un pianeta: di chi e' ogni quadretto (indice di citta'), a strisce gia' pronte. */
	struct FBoard
	{
		struct FRun { int16 X0, X1, Y; int32 City; bool bEdge; };
		FVector C0 = FVector::ZeroVector;
		FVector2D Shift = FVector2D::ZeroVector;
		TArray<int32> Zone;
		TArray<FRun> Runs;
		double Tile() const { return double(PlanetTile) * VoxelSize; }
		/** Da un punto del mondo al tabellone, 0..1. */
		FVector2D At(const FVector& P) const
		{
			const FVector D = WrapDelta(C0, P);
			return FVector2D(FMath::Frac(D.X / Tile() + Shift.X + 1.0), FMath::Frac(D.Y / Tile() + Shift.Y + 1.0));
		}
	};

	const FBoard& BoardOf(const FLayout& L, int32 Pl)
	{
		static TMap<TPair<const FLayout*, int32>, FBoard> All;
		if (const FBoard* Hit = All.Find({ &L, Pl })) { return *Hit; }
		FBoard& B = All.Add({ &L, Pl });
		const TArray<int32>& Cs = L.PlanetCities[Pl];
		if (Cs.Num() == 0) { return B; }
		B.C0 = L.Cities[Cs[0]].Center();
		// il pianeta si avvolge: si taglia dove le citta' restano piu' lontane dai bordi
		for (int32 Ax = 0; Ax < 2; ++Ax)
		{
			double Best = -1.0;
			for (int32 k = 0; k < 40; ++k)
			{
				double Min = 1.0;
				for (int32 c : Cs)
				{
					const FVector D = WrapDelta(B.C0, L.Cities[c].Center());
					const double V = FMath::Frac((Ax ? D.Y : D.X) / B.Tile() + k / 40.0 + 1.0);
					Min = FMath::Min(Min, FMath::Min(V, 1.0 - V));
				}
				if (Min > Best) { Best = Min; (Ax ? B.Shift.Y : B.Shift.X) = k / 40.0; }
			}
		}
		B.Zone.SetNum(GW * GH);
		for (int32 y = 0; y < GH; ++y)
		{
			for (int32 x = 0; x < GW; ++x)
			{
				const FVector P = B.C0 + FVector(((x + 0.5) / GW - B.Shift.X) * B.Tile(), ((y + 0.5) / GH - B.Shift.Y) * B.Tile(), 0.0);
				float BestD = 1e30f;
				for (int32 c : Cs)
				{
					const float D = WrapDist2D(L.Cities[c].Center(), P) - L.Cities[c].Radius() * 0.5f;
					if (D < BestD) { BestD = D; B.Zone[y * GW + x] = c; }
				}
			}
		}
		auto Z = [&B](int32 x, int32 y) { return B.Zone[FMath::Clamp(y, 0, GH - 1) * GW + FMath::Clamp(x, 0, GW - 1)]; };
		for (int32 y = 0; y < GH; ++y)
		{
			for (int32 x = 0; x < GW; ++x)
			{
				const int32 C = Z(x, y);
				const bool bE = Z(x + 1, y) != C || Z(x - 1, y) != C || Z(x, y + 1) != C || Z(x, y - 1) != C;
				if (x > 0 && B.Runs.Num() && B.Runs.Last().Y == y && B.Runs.Last().City == C && B.Runs.Last().bEdge == bE) { B.Runs.Last().X1 = (int16)(x + 1); continue; }
				B.Runs.Add({ (int16)x, (int16)(x + 1), (int16)y, C, bE });
			}
		}
		return B;
	}

	/** Taglia il segmento A-B dentro 0..1 (Liang-Barsky). false: tutto fuori. */
	bool ClipUnit(FVector2D& A, FVector2D& B)
	{
		double T0 = 0.0, T1 = 1.0;
		const FVector2D D = B - A;
		const double P[4] = { -D.X, D.X, -D.Y, D.Y }, Q[4] = { A.X, 1.0 - A.X, A.Y, 1.0 - A.Y };
		for (int32 i = 0; i < 4; ++i)
		{
			if (FMath::Abs(P[i]) < 1e-9) { if (Q[i] < 0.0) { return false; } continue; }
			const double R = Q[i] / P[i];
			if (P[i] < 0.0) { T0 = FMath::Max(T0, R); } else { T1 = FMath::Min(T1, R); }
		}
		if (T0 >= T1) { return false; }
		const FVector2D S = A;
		A = S + D * T0;
		B = S + D * T1;
		return true;
	}

	uint32 Noise(uint32 V) { V ^= V >> 16; V *= 0x7feb352du; V ^= V >> 15; V *= 0x846ca68bu; return V ^ (V >> 16); }
	FLinearColor Mul(const FLinearColor& C, float K, float A = 1.f) { return FLinearColor(C.R * K, C.G * K, C.B * K, A); }
}

bool AEyeTerraHUD::DrawWarMap(AEyeSurvivor* P, int32 MapPl)
{
	AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!War || !L || !NS || !P || !Canvas) { return false; }
	const FEyeNetConquest& S = NS->Conquest;
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const int32 Mine = P->GetFaction();
	const float Now = GetWorld()->GetRealTimeSeconds();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * 5.f);
	const bool bAss = War->IsPickingAssault();
	const float Pad = 40.f * U, X1 = SW - Pad, ColW = 500.f * U, ColX = X1 - ColW;
	DrawRect(FLinearColor(0.f, 0.004f, 0.011f, 0.97f), 0, 60.f * U, SW, SH - 60.f * U);
	if (GPlanet < 0) { GPlanet = MapPl >= 0 && MapPl < SystemCount ? MapPl : HomePlanet(Mine); }
	auto Hit = [this](float X, float Y, float W, float H) { return MouseX >= X && MouseX < X + W && MouseY >= Y && MouseY < Y + H; };

	// ------------------------------------------------ le tre fazioni e il turno
	{
		const float Y = 66.f * U, W = (ColX - Pad - 20.f * U - 24.f * U) / 3.f;
		for (int32 F = 0; F < 3; ++F)
		{
			int32 Cities = 0, Planets = 0, Troops = 0;
			for (int32 c = 0; c < L->Cities.Num(); ++c) { Cities += CityGovernor(this, c) == F ? 1 : 0; Troops += Garrison(this, c, F); }
			for (int32 pl = 0; pl < SystemCount; ++pl) { Planets += PlanetOwner(this, pl) == F ? 1 : 0; }
			const FLinearColor C = SideColor(F);
			const float X = Pad + F * (W + 12.f * U);
			DrawRect(Mul(C, 0.10f, 0.95f), X, Y, W, 58.f * U);
			DrawRect(C, X, Y, (F == Mine ? 8.f : 3.f) * U, 58.f * U);
			Text(FString::Printf(TEXT("%s%s"), SideName(F), F == Mine ? TEXT("   (VOI)") : TEXT("")), X + 18.f * U, Y + 5.f * U, C, 0.56f * U);
			Text(FString::Printf(TEXT("CITTA' %d   PIANETI %d   SOLDATI %d"), Cities, Planets, Troops), X + 18.f * U, Y + 32.f * U, MBone, 0.46f * U);
		}
		if (S.Winner != 255) { Text(FString::Printf(TEXT("LA GALASSIA E' DEI %s"), SideName(S.Winner)), ColX, Y + 14.f * U, SideColor(S.Winner), 0.7f * U); }
		else
		{
			const int32 Sec = FMath::Max(0, FMath::CeilToInt(S.TurnEnd - S.Clock));
			Text(FString::Printf(TEXT("TURNO %d"), S.Turn), ColX, Y + 2.f * U, MGold, 0.72f * U);
			const FString Tm = FString::Printf(TEXT("%d:%02d"), Sec / 60, Sec % 60);
			Text(Tm, X1 - TextWidth(Tm, 0.72f * U), Y + 2.f * U, MBone, 0.72f * U);
			Text(FString::Printf(TEXT("AL PROSSIMO: +%d ARMATE   +%d RISORSE"), War->ArmiesPerTurn(S, Mine), War->GoodsPerTurn(S, Mine)), ColX, Y + 36.f * U, MDim, 0.46f * U);
		}
	}

	// ------------------------------------------------ i pianeti: una striscia
	{
		const float Y = 134.f * U, G = 6.f * U, W = (SW - 2.f * Pad - (SystemCount - 1) * G) / SystemCount, H = 54.f * U;
		for (int32 pl = 0; pl < SystemCount; ++pl)
		{
			const float X = Pad + pl * (W + G);
			const bool bSel = pl == GPlanet, bHover = Hit(X, Y, W, H);
			bool bFront = false, bInc = false;
			for (int32 c : L->PlanetCities[pl]) { bFront |= !IsFriendly(this, c, Mine) && IsFrontier(this, c, Mine); }
			for (const FEyeNetOffensive& O : S.Offensives) { bInc |= L->Cities.IsValidIndex(O.City) && L->Cities[O.City].Planet == pl; }
			DrawRect(bSel ? FLinearColor(0.13f, 0.11f, 0.06f, 0.98f) : FLinearColor(0.025f, 0.03f, 0.04f, bHover ? 1.f : 0.85f), X, Y, W, H);
			if (bSel) { DrawRect(MGold, X, Y + H - 3.f * U, W, 3.f * U); }
			Text(Planet(pl).Name, X + 8.f * U, Y + 5.f * U, bSel || bHover ? MBone : Planet(pl).Atmo, 0.5f * U);
			// un quadretto per citta', col colore di chi la governa
			float Bx = X + 8.f * U;
			for (int32 c : L->PlanetCities[pl]) { DrawRect(SideColor(CityGovernor(this, c)), Bx, Y + 31.f * U, 9.f * U, 9.f * U); Bx += 11.f * U; }
			if (bFront) { DrawRect(Mul(SideColor(Mine), 1.f, 0.35f + 0.6f * Pulse), X + W - 14.f * U, Y + 7.f * U, 7.f * U, 7.f * U); }   // qui potete attaccare
			if (bInc) { DrawRect(FLinearColor(1.f, 0.35f, 0.15f, 0.35f + 0.6f * Pulse), X + W - 14.f * U, Y + 18.f * U, 7.f * U, 7.f * U); }   // qui arriva qualcuno
			if (bHover && bClick) { GPlanet = pl; WarMapCity = -1; bClick = false; }
		}
	}

	// ------------------------------------------------ IL TABELLONE
	const float MX = Pad, MY = 204.f * U, MW = ColX - 20.f * U - MX, MH = SH - 44.f * U - MY;
	const FBoard& B = BoardOf(*L, GPlanet);
	const TArray<int32>& Cs = L->PlanetCities[GPlanet];
	if (!Cs.Contains(WarMapCity))
	{
		// la prima scelta: una citta' da attaccare, se c'e' (se no la prima del pianeta)
		WarMapCity = Cs.Num() ? Cs[0] : -1;
		for (int32 c : Cs) { if (!IsFriendly(this, c, Mine) && IsFrontier(this, c, Mine)) { WarMapCity = c; break; } }
	}
	auto Scr = [&](const FVector2D& V) { return FVector2D(MX + V.X * MW, MY + V.Y * MH); };
	const float Cw = MW / GW, Ch = MH / GH;
	int32 Over = -1;
	if (Hit(MX, MY, MW, MH) && B.Zone.Num())
	{
		Over = B.Zone[FMath::Clamp(int32((MouseY - MY) / Ch), 0, GH - 1) * GW + FMath::Clamp(int32((MouseX - MX) / Cw), 0, GW - 1)];
		if (bClick) { WarMapCity = Over; bClick = false; }
	}
	for (const FBoard::FRun& R : B.Runs)
	{
		const int32 Gov = CityGovernor(this, R.City);
		float K = R.bEdge ? 0.42f : 0.13f;
		if (R.City == WarMapCity) { K = R.bEdge ? 0.75f + 0.25f * Pulse : 0.24f; }
		else if (R.City == Over) { K *= 1.45f; }
		if (IsCut(this, R.City)) { K *= 0.55f; }
		DrawRect(Mul(SideColor(Gov), K), MX + R.X0 * Cw, MY + R.Y * Ch, (R.X1 - R.X0) * Cw + 0.5f, Ch + 0.5f);
	}
	// il codice che scorre sui territori, e i solchi fra i quadretti
	if (B.Zone.Num())
	{
		const uint32 Step = (uint32)(Now * 2.5f);
		for (uint32 k = 0; k < 150; ++k)
		{
			const uint32 N = Noise(k * 7919u + (Step + k % 5) / 5 * 104729u);
			const int32 x = N % GW, y = (N >> 9) % GH;
			DrawRect(Mul(SideColor(CityGovernor(this, B.Zone[y * GW + x])), 0.5f, 0.35f), MX + x * Cw, MY + y * Ch, Cw, Ch);
		}
	}
	for (int32 x = 0; x <= GW; ++x) { DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), MX + x * Cw - 0.5f, MY, 1.f, MH); }
	for (int32 y = 0; y <= GH; ++y) { DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), MX, MY + y * Ch - 0.5f, MW, 1.f); }

	// le strade fra le citta' confinanti (passano anche dal bordo: il pianeta e' tondo)
	auto Road = [&](int32 A, int32 C, TFunctionRef<void(FVector2D, FVector2D)> Draw)
	{
		const FVector Ca = L->Cities[A].Center(), Cc = L->Cities[C].Center();
		const FVector D3 = WrapDelta(Ca, Cc);
		const FVector2D D(D3.X / B.Tile(), D3.Y / B.Tile()), Ua = B.At(Ca), Uc = B.At(Cc);
		FVector2D P0 = Ua, P1 = Ua + D;
		const bool bWhole = P1.X >= 0 && P1.X <= 1 && P1.Y >= 0 && P1.Y <= 1;
		if (ClipUnit(P0, P1)) { Draw(Scr(P0), Scr(P1)); }
		if (!bWhole) { P0 = Uc - D; P1 = Uc; if (ClipUnit(P0, P1)) { Draw(Scr(P0), Scr(P1)); } }
	};
	for (int32 c : Cs)
	{
		for (int32 o : L->Cities[c].Roads)
		{
			if (o < c) { continue; }
			const int32 Ga = CityGovernor(this, c), Gb = CityGovernor(this, o);
			const bool bFront = Ga != Gb;
			Road(c, o, [&](FVector2D A, FVector2D Z)
			{
				DrawLine(A.X, A.Y, Z.X, Z.Y, FLinearColor(0.f, 0.f, 0.f, 0.8f), 7.f * U);
				DrawLine(A.X, A.Y, Z.X, Z.Y, bFront ? FLinearColor(1.f, 0.55f, 0.2f, 0.9f) : Mul(SideColor(Ga), 0.8f, 0.9f), 3.f * U);
			});
		}
	}
	// le armate in marcia: quadretti che corrono dalla citta' da cui partono (o dal cielo)
	for (const FEyeNetOffensive& O : S.Offensives)
	{
		if (!L->Cities.IsValidIndex(O.City) || L->Cities[O.City].Planet != GPlanet) { continue; }
		int32 From = -1;
		for (int32 o : L->Cities[O.City].Roads) { if (IsFriendly(this, o, O.Faction)) { From = o; break; } }
		auto March = [&](FVector2D A, FVector2D Z)
		{
			for (int32 k = 0; k < 7; ++k)
			{
				const FVector2D V = FMath::Lerp(A, Z, FMath::Frac(Now * 0.22 + k / 7.0));
				DrawRect(FLinearColor::Black, V.X - 6.f * U, V.Y - 6.f * U, 12.f * U, 12.f * U);
				DrawRect(SideColor(O.Faction), V.X - 4.f * U, V.Y - 4.f * U, 8.f * U, 8.f * U);
			}
		};
		const FVector2D To = Scr(B.At(L->Cities[O.City].Center()));
		if (From >= 0) { Road(From, O.City, March); } else { March(FVector2D(To.X, MY), To); }
	}

	// le citta': il numero delle armate dentro il quadrato, come i carrarmati del Risiko
	for (int32 c : Cs)
	{
		const FCityInfo& CI = L->Cities[c];
		const FVector2D V = Scr(B.At(CI.Center()));
		const int32 Gov = CityGovernor(this, c);
		const FLinearColor C = SideColor(Gov);
		const bool bSel = c == WarMapCity, bCut = IsCut(this, c);
		const float H = (CI.Bonus == EBonus::Capital ? 50.f : 40.f) * U, W = H * 1.6f;
		const FEyeNetCityRound* R = S.Rounds.FindByPredicate([c](const FEyeNetCityRound& Q) { return Q.City == c && Q.Winner == 255; });
		if (R) { const float E = (10.f + 6.f * Pulse) * U; DrawRect(Mul(SideColor(R->Attacker), 1.f, 0.4f + 0.4f * Pulse), V.X - W * 0.5f - E, V.Y - H * 0.5f - E, W + 2.f * E, H + 2.f * E); }
		// le mura: una cornice per livello
		for (int32 w = WallsOf(this, c); w > 0; --w) { const float E = (3.f + w * 5.f) * U; DrawRect(FLinearColor(0.02f, 0.02f, 0.02f), V.X - W * 0.5f - E, V.Y - H * 0.5f - E, W + 2.f * E, H + 2.f * E); DrawRect(Mul(MBone, 0.75f), V.X - W * 0.5f - E + 2.f * U, V.Y - H * 0.5f - E + 2.f * U, W + 2.f * E - 4.f * U, H + 2.f * E - 4.f * U); }
		DrawRect(bSel ? FLinearColor::White : FLinearColor::Black, V.X - W * 0.5f - 3.f * U, V.Y - H * 0.5f - 3.f * U, W + 6.f * U, H + 6.f * U);
		DrawRect(bCut ? Mul(C, 0.35f) : C, V.X - W * 0.5f, V.Y - H * 0.5f, W, H);
		DrawRect(Mul(C, 0.07f), V.X - W * 0.5f + 4.f * U, V.Y - H * 0.5f + 4.f * U, W - 8.f * U, H - 8.f * U);
		Text(FString::FromInt(Garrison(this, c, Gov)), V.X, V.Y - H * 0.36f, FLinearColor::White, (H > 45.f * U ? 0.8f : 0.66f) * U, true);
		float Ty = V.Y + H * 0.5f + 8.f * U + WallsOf(this, c) * 5.f * U;
		auto Line = [&](const FString& T, const FLinearColor& Col, float Sc)
		{
			const float Tw = TextWidth(T, Sc);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), V.X - Tw * 0.5f - 6.f * U, Ty, Tw + 12.f * U, Sc * 34.f);
			Text(T, V.X, Ty + 1.f * U, Col, Sc, true);
			Ty += Sc * 34.f + 1.f * U;
		};
		Line(CI.Name, bSel ? FLinearColor::White : MBone, 0.54f * U);
		if (CI.Bonus != EBonus::None) { Line(BonusName(CI.Bonus), MGold, 0.42f * U); }
		if (bCut) { Line(TEXT("ACCERCHIATA"), MRed, 0.42f * U); }
		if (R) { Line(FString::Printf(TEXT("ASSEDIO: FASE %d"), FMath::Max(1, (int32)R->Phase)), SideColor(R->Attacker), 0.42f * U); }
		for (int32 s = 0; s < Sides; ++s) { const int32 G = Garrison(this, c, s); if (s != Gov && G > 0) { Line(FString::Printf(TEXT("%s %d"), SideName(s), G), SideColor(s), 0.42f * U); } }
		if (CI.Sky.Num()) { DrawRect(FLinearColor(0.55f, 0.8f, 1.f), V.X + W * 0.5f - 5.f * U, V.Y - H * 0.5f - 5.f * U, 12.f * U, 12.f * U); }   // il ponte orbitale
	}
	// tu
	if (PlanetAtWorld(P->GetActorLocation().X) == GPlanet)
	{
		FVector2D V = Scr(B.At(P->GetActorLocation()));
		// dentro una citta' il segno sta sopra il suo riquadro (se no copre il numero delle armate)
		for (int32 c : Cs) { const FVector2D Q = Scr(B.At(L->Cities[c].Center())); if (FMath::Abs(Q.X - V.X) < 52.f * U && FMath::Abs(Q.Y - V.Y) < 44.f * U) { V = Q - FVector2D(14.f * U, 58.f * U); break; } }
		const float E = (6.f + 4.f * Pulse) * U;
		DrawRect(FLinearColor::Black, V.X - E - 3.f * U, V.Y - E - 3.f * U, 2.f * E + 6.f * U, 2.f * E + 6.f * U);
		DrawRect(FLinearColor::White, V.X - E, V.Y - E, 2.f * E, 2.f * E);
		Text(TEXT("TU"), V.X + 16.f * U, V.Y - 10.f * U, FLinearColor::White, 0.5f * U);
	}

	// ------------------------------------------------ IL TERRITORIO SCELTO
	float Y = MY;
	DrawRect(FLinearColor(0.008f, 0.012f, 0.018f, 0.95f), ColX - 10.f * U, Y, ColW + 10.f * U, MH);
	const float X = ColX + 8.f * U, W = ColW - 26.f * U;
	Y += 12.f * U;
	if (L->Cities.IsValidIndex(WarMapCity))
	{
		const int32 City = WarMapCity;
		const FCityInfo& CI = L->Cities[City];
		const int32 Gov = CityGovernor(this, City);
		const bool bFr = IsFriendly(this, City, Mine), bFront = !bFr && IsFrontier(this, City, Mine), bCut = IsCut(this, City);
		auto Row = [&](const FString& T, const FLinearColor& C, float Sc = 0.48f) { Text(T, X, Y, C, Sc * U); Y += Sc * 46.f * U; };
		Row(CI.Name, SideColor(Gov), 0.8f);
		Row(FString::Printf(TEXT("DEI %s   %s"), SideName(Gov), bFr ? TEXT("(VOSTRA)") : (bFront ? TEXT("(CONFINA CON VOI)") : TEXT("(LONTANA DAL FRONTE)"))), bFront ? MGold : MBone, 0.5f);
		if (CI.Bonus != EBonus::None) { Row(FString::Printf(TEXT("%s: %s"), BonusName(CI.Bonus), BonusText(CI.Bonus)), MGold, 0.42f); }
		if (bCut) { Row(TEXT("ACCERCHIATA: NIENTE RINFORZI, SCUDI SPENTI"), MRed, 0.46f); }
		// chi c'e' dentro: una barra per parte
		{
			int32 Tot = 1;
			for (int32 s = 0; s < Sides; ++s) { Tot += Garrison(this, City, s); }
			float Bx = X;
			Y += 4.f * U;
			for (int32 s = 0; s < Sides; ++s) { const float Bw = W * Garrison(this, City, s) / Tot; DrawRect(SideColor(s), Bx, Y, Bw, 14.f * U); Bx += Bw; }
			Y += 20.f * U;
			FString Tr;
			for (int32 s = 0; s < Sides; ++s) { const int32 G = Garrison(this, City, s); if (G > 0) { Tr += FString::Printf(TEXT("%s%s %d"), Tr.IsEmpty() ? TEXT("") : TEXT("   "), SideName(s), G); } }
			Row(Tr.IsEmpty() ? FString(TEXT("NESSUN SOLDATO")) : Tr, MBone, 0.46f);
		}
		// le caserme (il quadrato pieno e' quella in piedi) e gli avamposti della zona
		{
			Text(TEXT("CASERME"), X, Y, MDim, 0.46f * U);
			float Bx = X + 130.f * U;
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
			{
				const FLinearColor C = SideColor(PointOwner(this, p));
				DrawRect(C, Bx, Y + 1.f * U, 18.f * U, 18.f * U);
				if (BarracksHP(this, p) <= 0) { DrawRect(FLinearColor(0.01f, 0.01f, 0.015f), Bx + 3.f * U, Y + 4.f * U, 12.f * U, 12.f * U); }
				Bx += 24.f * U;
			}
			Y += 26.f * U;
			FString Ps;
			for (int32 s = 0; s < 3; ++s)
			{
				const int32 Nc = EyePosts::Count(S, s, EyePosts::Camp, City), Nt = EyePosts::Count(S, s, EyePosts::Tower, City);
				if (Nc + Nt > 0) { Ps += FString::Printf(TEXT("%s: %d AVAMPOSTI, %d TORRI   "), SideName(s), Nc, Nt); }
			}
			if (!Ps.IsEmpty()) { Row(Ps, MBone, 0.42f); }
			FString Nb;
			for (int32 o : CI.Roads) { Nb += (Nb.IsEmpty() ? TEXT("") : TEXT(", ")) + L->Cities[o].Name; }
			Row(FString::Printf(TEXT("CONFINA CON: %s"), *Nb), MDim, 0.4f);
			if (CI.Sky.Num())
			{
				FString Sk;
				for (int32 o : CI.Sky) { Sk += FString::Printf(TEXT("%s%s (%s)"), Sk.IsEmpty() ? TEXT("") : TEXT(", "), *L->Cities[o].Name, *Planet(L->Cities[o].Planet).Name); }
				Row(FString::Printf(TEXT("PONTE ORBITALE: %s"), *Sk), FLinearColor(0.55f, 0.8f, 1.f), 0.4f);
			}
		}
		Y += 10.f * U;
		// LE MOSSE DEL TURNO
		const int32 Men = S.Reserve.IsValidIndex(Mine) ? S.Reserve[Mine] : 0, Gd = GoodsOf(this, Mine), Wl = WallsOf(this, City);
		DrawRect(Mul(SideColor(Mine), 0.16f), X, Y, W, 34.f * U);
		Text(FString::Printf(TEXT("DA PIAZZARE: %d ARMATE    RISORSE: %d"), Men, Gd), X + 10.f * U, Y + 7.f * U, MBone, 0.48f * U);
		Y += 42.f * U;
		if (bFr && !bAss)
		{
			if (Button(X, Y, W, 42.f * U, bCut ? FString(TEXT("ACCERCHIATA: NON SI RINFORZA")) : FString::Printf(TEXT("METTI %d ARMATE"), FMath::Min(Men, AEyeWar::PlaceStep)), !bCut && Men > 0, Mul(SideColor(Mine), 0.55f))) { War->IssueOrder(EyeGeneral::PlaceMen, City); }
			Y += 50.f * U;
			if (Button(X, Y, W, 42.f * U, Wl >= 3 ? FString(TEXT("MURA AL MASSIMO")) : FString::Printf(TEXT("ALZA LE MURA A %d   (%d RISORSE)"), Wl + 1, AEyeWar::WallsPrice(Wl)), !bCut && Wl < 3 && Gd >= AEyeWar::WallsPrice(Wl), Mul(MGold, 0.5f))) { War->IssueOrder(EyeGeneral::Walls, City); }
			Y += 50.f * U;
			if (Button(X, Y, W, 42.f * U, FString::Printf(TEXT("RIPARA LE TORRETTE   (%d RISORSE)"), AEyeWar::GunsPrice), !bCut && Gd >= AEyeWar::GunsPrice, Mul(MGold, 0.5f))) { War->IssueOrder(EyeGeneral::Guns, City); }
			Y += 54.f * U;
		}
		else
		{
			const bool bOrdered = S.Order.IsValidIndex(Mine) && S.Order[Mine] == City;
			const bool bDone = S.Attacks.IsValidIndex(Mine) && S.Attacks[Mine] >= War->MaxAttacks(Mine);
			const int32 Go = War->CanMuster(S, Mine, City) + EyePosts::HelpFor(S, Mine, City);
			const FString Lab = !bFront ? FString(TEXT("NON CONFINA CON VOI")) : (bOrdered ? FString(TEXT("SARA' IL PROSSIMO ATTACCO")) : (bDone ? FString(TEXT("ATTACCA AL PROSSIMO TURNO")) : FString::Printf(TEXT("ATTACCA CON %d UOMINI"), Go)));
			if (Button(X, Y, W, 48.f * U, Lab, !bOrdered && bFront, Mul(SideColor(Mine), 0.55f)))
			{
				if (bAss) { if (War->IssueOrder(EyeGeneral::Assault, City)) { War->StopPickingAssault(); P->CloseMenu(); } }
				else { War->IssueOrder(EyeGeneral::Offensive, City); }
			}
			Y += 56.f * U;
			if (bFront)
			{
				// quante volte su cento vincono da soli (si rifa' il conto una volta al secondo)
				static int32 OddsCity = -1, Odds = 0;
				static float OddsNext = 0.f;
				if (OddsCity != City || Now > OddsNext) { OddsCity = City; OddsNext = Now + 1.f; Odds = War->AttackOdds(S, Mine, City, Go); }
				DrawRect(FLinearColor(0.05f, 0.05f, 0.06f), X, Y, W, 16.f * U);
				DrawRect(Odds >= 60 ? FLinearColor(0.3f, 0.9f, 0.45f) : (Odds >= 30 ? MGold : MRed), X, Y, W * Odds / 100.f, 16.f * U);
				Y += 22.f * U;
				Row(FString::Printf(TEXT("SE COMBATTONO DA SOLI VINCONO %d VOLTE SU 100"), Odds), MBone, 0.44f);
				Row(TEXT("SE CI VAI ANCHE TU, DECIDI TU. COME SI PRENDE:"), MGold, 0.44f);
				Row(TEXT("1  SPEGNI I GENERATORI (LUCE AZZURRA)"), MBone, 0.42f);
				Row(TEXT("2  SPEGNI QUELLO DEL PALAZZO: CADE LO SCUDO"), MBone, 0.42f);
				Row(TEXT("3  DISTRUGGI LE CASERME (LUCE ARANCIONE)"), MBone, 0.42f);
				Row(TEXT("4  STAI NEL CERCHIO D'ORO: SALE LA BANDIERA"), MBone, 0.42f);
			}
		}
		// i dadi dell'ultima battaglia qui
		if (const FEyeNetDice* D = S.Dice.FindByPredicate([City](const FEyeNetDice& Q) { return Q.City == City; }))
		{
			Text(TEXT("ULTIMI DADI"), X, Y + 6.f * U, MDim, 0.44f * U);
			float Dx = X + 140.f * U;
			auto Dice = [&](const TArray<uint8>& V, int32 Side) { for (uint8 N : V) { DrawRect(SideColor(Side), Dx, Y, 30.f * U, 30.f * U); Text(FString::FromInt(N), Dx + 15.f * U, Y + 4.f * U, FLinearColor::Black, 0.66f * U, true); Dx += 35.f * U; } };
			Dice(D->A, D->Att);
			Dx += 18.f * U;
			Dice(D->D, D->Def);
			Y += 42.f * U;
		}
	}
	// le offensive di tutta la galassia
	{
		Y += 8.f * U;
		Text(TEXT("ARMATE IN MARCIA"), X, Y, MGold, 0.5f * U);
		Y += 26.f * U;
		int32 Shown = 0;
		const float Bottom = MY + MH - 58.f * U;
		for (const FEyeNetOffensive& O : S.Offensives)
		{
			if (!L->Cities.IsValidIndex(O.City) || Y > Bottom - 20.f * U) { continue; }
			const FCityInfo& CI = L->Cities[O.City];
			const bool bKnown = O.Faction == Mine || HasBonus(this, Mine, EBonus::Radar);
			DrawRect(SideColor(O.Faction), X, Y + 4.f * U, 10.f * U, 10.f * U);
			Text(FString::Printf(TEXT("%s SU %s (%s), %s UOMINI, %d s"), SideName(O.Faction), *CI.Name, *Planet(CI.Planet).Name, bKnown ? *FString::FromInt(O.Troops) : TEXT("??"), FMath::Max(0, FMath::CeilToInt(O.Arrive - S.Clock))), X + 18.f * U, Y, MBone, 0.4f * U);
			Y += 21.f * U;
			++Shown;
		}
		if (Shown == 0) { Text(TEXT("NESSUNA"), X, Y, MDim, 0.44f * U); }
	}
	if (bAss) { Text(TEXT("ASSALTO: CLICCA IL TERRITORIO DA ATTACCARE"), MX + 14.f * U, MY + 10.f * U, MGold, 0.6f * U); }
	// chi ospita puo' ricominciare la guerra (due clic)
	if (!EyeNet::IsClient(this))
	{
		const bool bSure = Now - GAsk < 3.f;
		if (Button(X, MY + MH - 48.f * U, W, 36.f * U, bSure ? TEXT("SICURO? CLICCA ANCORA") : TEXT("RICOMINCIA LA GUERRA"), true, FLinearColor(0.8f, 0.2f, 0.15f)))
		{
			if (bSure) { War->ResetWar(); GAsk = -100.f; }
			else { GAsk = Now; }
		}
	}
	return true;
}
