// EYE IN THE SKY - (Claude di Simo) lo schermo della Conquista (Terra/EyeFrontline.h): un solo obiettivo alla volta,
// i punti del fronte in alto, la piantina coi collegamenti a sinistra, e da morti la scelta di dove rinascere.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeDeathReplay.h"
#include "Terra/EyeFrontPodium.h"
#include "Net/EyeAvatar.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	const FLinearColor FBone(0.86f, 0.82f, 0.72f);
	const FLinearColor FDim(0.55f, 0.5f, 0.42f, 0.85f);
	const FLinearColor FGold(1.f, 0.78f, 0.25f);
	const FLinearColor FPanel(0.006f, 0.014f, 0.023f, 0.74f);
	FString Clock(float Sec) { const int32 S = FMath::Max(0, FMath::CeilToInt(Sec)); return FString::Printf(TEXT("%d:%02d"), S / 60, S % 60); }
}

/** La piantina: i punti dove stanno davvero, le linee sono i collegamenti (accese dove Mine puo' andare). */
void AEyeTerraHUD::DrawFrontMap(AEyeSurvivor* P, float X, float Y, float Size, int32 Pick)
{
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!G || !L) { return; }
	const int32 Mine = P->GetFaction();
	const FVector C = L->Cities[G->City].Center();
	float Reach = 1.f;
	for (int32 i = 0; i < G->Num; ++i) { Reach = FMath::Max(Reach, (float)FVector::Dist2D(L->Points[G->First + i].BarracksFeet(), C)); }
	for (int32 s = 0; s < 3; ++s) { Reach = FMath::Max(Reach, (float)FVector::Dist2D(G->Camp[s], C)); }
	auto At = [&](const FVector& W) { return FVector2D(X + Size * 0.5f + (W.Y - C.Y) / Reach * Size * 0.43f, Y + Size * 0.5f - (W.X - C.X) / Reach * Size * 0.43f); };
	auto Line = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& Ink, float Th)
	{
		FCanvasLineItem Li(A, B);
		Li.SetColor(Ink);
		Li.LineThickness = Th;
		Li.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Li);
	};
	DrawRect(FPanel, X, Y, Size, Size);
	for (int32 i = 0; i < G->Num; ++i)
	{
		for (int32 o : G->Links[i])
		{
			if (o < i) { continue; }
			const int32 A = PointOwner(this, G->First + i), B = PointOwner(this, G->First + o);
			const bool bSame = A == B && A < 3;
			const FLinearColor Ink = bSame ? SideColor(A) : FLinearColor(0.6f, 0.6f, 0.6f, 0.35f);
			Line(At(L->Points[G->First + i].BarracksFeet()), At(L->Points[G->First + o].BarracksFeet()), Ink, (bSame ? 2.5f : 1.5f) * U);
		}
	}
	const float Q = FMath::Max(16.f * U, Size * 0.085f);
	for (int32 s = 0; s < 3; ++s)
	{
		const FVector2D A = At(G->Camp[s]);
		if (G->Home[s] >= 0) { Line(A, At(L->Points[G->First + G->Home[s]].BarracksFeet()), SideColor(s), 2.5f * U); }
		DrawRect(SideColor(s), A.X - Q * 0.35f, A.Y - Q * 0.35f, Q * 0.7f, Q * 0.7f);
		// (Claude di Manu) il corridoio: le trincee, piene se prese
		for (int32 k = 0; k < EyeFrontline::NumLines; ++k)
		{
			const FVector2D T = At(G->Line[s][k]);
			const bool bHeld = k < EyeFrontline::Lines(this, s);
			if (Pick == EyeFrontline::LineBase - k && s == Mine) { DrawRect(FLinearColor::White, T.X - Q * 0.4f, T.Y - Q * 0.4f, Q * 0.8f, Q * 0.8f); }
			DrawRect(bHeld ? SideColor(s) : FLinearColor(0.3f, 0.3f, 0.3f), T.X - Q * 0.25f, T.Y - Q * 0.12f, Q * 0.5f, Q * 0.24f);
		}
		if (Pick == -1 && s == Mine) { DrawRect(FLinearColor::White, A.X - Q * 0.2f, A.Y - Q * 0.2f, Q * 0.4f, Q * 0.4f); }
	}
	const float Pulse = 0.6f + 0.4f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f);
	for (int32 i = 0; i < G->Num; ++i)
	{
		const int32 p = G->First + i;
		const FVector2D A = At(L->Points[p].BarracksFeet());
		const int32 Own = PointOwner(this, p);
		const bool bGo = EyeFrontline::CanTake(this, p, Mine);
		if (Pick == p) { DrawRect(FLinearColor::White, A.X - Q * 0.72f, A.Y - Q * 0.72f, Q * 1.44f, Q * 1.44f); }
		else if (bGo) { DrawRect(FLinearColor(1.f, 0.85f, 0.2f, Pulse), A.X - Q * 0.65f, A.Y - Q * 0.65f, Q * 1.3f, Q * 1.3f); }
		DrawRect(Own < 3 ? SideColor(Own) : FLinearColor(0.3f, 0.3f, 0.3f), A.X - Q * 0.5f, A.Y - Q * 0.5f, Q, Q);
		Text(FString::Chr(L->Points[p].Letter), A.X, A.Y - Q * 0.5f, FLinearColor::White, Q / 26.f, true);
	}
	// la squadra: i compagni (quello scelto per rinascere e' cerchiato) e i richiami
	{
		TArray<AEyeSurvivor*> Mates;
		EyeSquad::Members(P, Mates);
		for (const AEyeSurvivor* Q2 : Mates)
		{
			if (Q2 == P) { continue; }
			const FVector2D A = At(Q2->GetActorLocation());
			if (A.X < X || A.X > X + Size || A.Y < Y || A.Y > Y + Size) { continue; }
			if (Pick == EyeSquad::MateBase - EyeSquad::IdOf(Q2)) { DrawRect(FLinearColor::White, A.X - Q * 0.45f, A.Y - Q * 0.45f, Q * 0.9f, Q * 0.9f); }
			DrawRect(Q2->IsDead() ? FLinearColor(0.7f, 0.15f, 0.1f) : FLinearColor(0.3f, 1.f, 0.4f), A.X - Q * 0.25f, A.Y - Q * 0.25f, Q * 0.5f, Q * 0.5f);
		}
		TArray<EyeSquad::FPing> Pn;
		EyeSquad::Pings(P, Pn);
		for (const EyeSquad::FPing& Z : Pn)
		{
			const FVector2D A = At(Z.At);
			if (A.X < X || A.X > X + Size || A.Y < Y || A.Y > Y + Size) { continue; }
			const FLinearColor Ink = Z.Kind == EyeSquad::Foe ? FLinearColor(1.f, 0.25f, 0.15f) : FLinearColor(0.3f, 1.f, 1.f);
			const float R = Q * (0.6f + 0.25f * Pulse);
			Line(A + FVector2D(0.f, -R), A + FVector2D(R, 0.f), Ink, 2.f * U); Line(A + FVector2D(R, 0.f), A + FVector2D(0.f, R), Ink, 2.f * U);
			Line(A + FVector2D(0.f, R), A + FVector2D(-R, 0.f), Ink, 2.f * U); Line(A + FVector2D(-R, 0.f), A + FVector2D(0.f, -R), Ink, 2.f * U);
		}
	}
	// io
	const FVector2D M = At(P->GetActorLocation());
	if (M.X > X && M.X < X + Size && M.Y > Y && M.Y < Y + Size)
	{
		const FVector Fw = FRotator(0.f, P->GetView().Yaw, 0.f).Vector();
		DrawRect(FLinearColor::White, M.X - 3.f * U, M.Y - 3.f * U, 6.f * U, 6.f * U);
		Line(M, M + FVector2D(Fw.Y, -Fw.X) * 12.f * U, FLinearColor::White, 2.f * U);
	}
}

/** La squadra: chi c'e', quanta vita ha, quanto e' lontano. Il capo ha la stella; sotto, i soldati del gioco che ti seguono. */
void AEyeTerraHUD::DrawSquad(AEyeSurvivor* P, float X, float Y, float W)
{
	TArray<AEyeSurvivor*> All;
	EyeSquad::Members(P, All);
	if (All.Num() == 0) { return; }
	int32 Sq = 0, Men = 0;
	if (const AEyeHorde* H = AEyeHorde::Get(this)) { H->LedBy(P, Sq, Men); }
	const float Row = 24.f * U;
	DrawRect(FPanel, X, Y, W, Row * (All.Num() + 2) + 8.f * U);
	Text(FString::Printf(TEXT("SQUADRA %s   %d / %d"), EyeSquad::Name(EyeSquad::Of(P)), All.Num(), EyeSquad::Size), X + 10.f * U, Y + 4.f * U, FLinearColor(0.45f, 1.f, 0.5f), 0.54f * U);
	for (int32 i = 0; i < All.Num(); ++i)
	{
		const AEyeSurvivor* M = All[i];
		const float Yr = Y + Row * (i + 1) + 6.f * U;
		const bool bDown = M->IsDead();
		const float HP = bDown ? 0.f : FMath::Clamp((M->IsRemoteCopy() ? (float)M->GetPose().Health : M->GetHealth()) / 100.f, 0.f, 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X + 8.f * U, Yr + 17.f * U, W - 16.f * U, 3.f * U);
		DrawRect(HP > 0.35f ? FLinearColor(0.45f, 1.f, 0.5f) : FLinearColor(1.f, 0.35f, 0.2f), X + 8.f * U, Yr + 17.f * U, (W - 16.f * U) * HP, 3.f * U);
		const FString Side = M == P ? FString(TEXT("TU")) : (bDown ? FString(TEXT("CADUTO")) : FString::Printf(TEXT("%.0f m"), FVector::Dist(M->GetActorLocation(), P->GetActorLocation()) / 100.f));
		Text(FString::Printf(TEXT("%s%s"), i == 0 ? TEXT("* ") : TEXT(""), *EyeNet::NameOf(M).Left(14)), X + 10.f * U, Yr, bDown ? FDim : (i == 0 ? FGold : FBone), 0.5f * U);
		Text(Side, X + W - 10.f * U - TextWidth(Side, 0.46f * U), Yr, bDown ? FLinearColor(1.f, 0.4f, 0.3f) : FBone, 0.46f * U);
	}
	Text(Men > 0 ? FString::Printf(TEXT("%d SOLDATI CON TE    T: MANDALI"), Men) : FString(TEXT("T: RICHIAMO    P: CON ME")), X + 10.f * U, Y + Row * (All.Num() + 1) + 7.f * U, FBone, 0.44f * U);
}

void AEyeTerraHUD::DrawFrontline(AEyeSurvivor* P)
{
	const FEyeNetFrontline* S = EyeFrontline::State(this);
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	const FLayout* L = EyeConquest::Get(this);
	const int32 Mine = P->GetFaction();
	if (!S || !G || !L || Mine > 2) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, CX = SW * 0.5f, Y0 = 84.f * U;
	const FCityInfo& CI = L->Cities[S->City];
	const FVector Me = P->GetActorLocation();
	const float Pulse = 0.6f + 0.4f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f);
	if (EyeFrontline::AtHome(P))   // (Claude di Manu) nella capitale: niente fronte sullo schermo, solo come andarci
	{
		const float W = 430.f * U, X = 30.f * U, Y = 24.f * U;
		DrawRect(FPanel, X, Y, W, 92.f * U);
		DrawRect(SideColor(Mine), X, Y, 4.f * U, 92.f * U);
		Text(TEXT("LA TUA CAPITALE"), X + 14.f * U, Y + 6.f * U, FGold, 0.74f * U);
		Text(TEXT("INVIO: GUERRA VELOCE"), X + 14.f * U, Y + 36.f * U, FLinearColor(1.f, 1.f, 1.f, Pulse), 0.62f * U);
		Text(FString::Printf(TEXT("SI COMBATTE A %s, %s"), *CI.Name, *Planet(CI.Planet).Name), X + 14.f * U, Y + 64.f * U, FBone, 0.5f * U);
		return;
	}
	const bool bRadar = HasBonus(this, Mine, EBonus::Radar);

	// --- in alto: i punti, il tempo ---
	const float Q = 34.f * U, Gap = 8.f * U, PW = FMath::Max(G->Num * (Q + Gap) + 24.f * U, 430.f * U);
	const bool bAlert = S->Stage == EyeFrontline::Alert;
	DrawRect(FPanel, CX - PW * 0.5f, Y0, PW, 92.f * U);
	DrawRect(bAlert ? FLinearColor(1.f, 0.3f, 0.1f, Pulse) : SideColor(Mine), CX - PW * 0.5f, Y0, PW, 3.f * U);
	FString Top;
	if (S->Stage == EyeFrontline::Pause) { Top = FString::Printf(TEXT("%s E' DEI %s   -   NUOVO FRONTE FRA %s"), *Planet(CI.Planet).Name, SideName(S->Winner), *Clock(S->Left)); }
	else if (EyeFrontline::Finale(this)) { Top = FString::Printf(TEXT("GRAN FINALE  %s   -   IL PALAZZO VALE 5"), *Clock(S->Left)); }
	else if (bAlert) { Top = FString::Printf(TEXT("ALLERTA  %s   -   CHI HA PIU' PUNTI VINCE %s"), *Clock(S->Left), *Planet(CI.Planet).Name); }
	else { Top = FString::Printf(TEXT("%s, %s   -   ALLERTA FRA %s"), *CI.Name, *Planet(CI.Planet).Name, *Clock(S->Left)); }
	Text(Top, CX, Y0 + 7.f * U, bAlert ? FLinearColor(1.f, 0.55f, 0.25f) : FBone, 0.56f * U, true);
	float X = CX - (G->Num * (Q + Gap) - Gap) * 0.5f;
	for (int32 i = 0; i < G->Num; ++i, X += Q + Gap)
	{
		const int32 p = G->First + i, Own = PointOwner(this, p);
		const FEyeNetFront* F = EyeConquest::Front(this, p);
		if (EyeFrontline::CanTake(this, p, Mine)) { DrawRect(FLinearColor(1.f, 0.85f, 0.2f, Pulse), X - 2.f * U, Y0 + 26.f * U, Q + 4.f * U, Q + 4.f * U); }
		DrawRect(Own < 3 ? SideColor(Own) : FLinearColor(0.28f, 0.28f, 0.28f), X, Y0 + 28.f * U, Q, Q);
		if (F && F->Capper >= 0 && F->Progress > 0) { const float H = Q * F->Progress / 100.f; DrawRect(SideColor(F->Capper), X, Y0 + 28.f * U + Q - H, Q, H); }
		Text(FString::Chr(L->Points[p].Letter), X + Q * 0.5f, Y0 + 31.f * U, FLinearColor::White, 0.95f * U, true);
	}
	// quanto vale ognuno (e in allerta quanto ha tenuto)
	{
		const int32 Held[3] = { S->Score0, S->Score1, S->Score2 };
		for (int32 s = 0; s < 3; ++s)
		{
			const FString T = bAlert ? FString::Printf(TEXT("%s %d  (%d)"), SideName(s), EyeFrontline::Worth(this, s), Held[s]) : FString::Printf(TEXT("%s %d"), SideName(s), EyeFrontline::Worth(this, s));
			Text(T, CX + (s - 1) * PW * 0.33f, Y0 + 70.f * U, SideColor(s), 0.5f * U, true);
		}
	}

	// --- (Claude di Simo) la svolta: la barra di chi perde, sotto il suo nome; piena, il segno del posto ---
	if (S->Stage != EyeFrontline::Pause)
	{
		const int32 Full[3] = { S->Turn0, S->Turn1, S->Turn2 };
		for (int32 s = 0; s < 3; ++s)
		{
			const bool bNow = S->TurnSide == s;
			if (!bNow && Full[s] < 5) { continue; }
			const float Bw = PW * 0.24f, Bx = CX + (s - 1) * PW * 0.33f - Bw * 0.5f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Bx, Y0 + 86.f * U, Bw, 4.f * U);
			DrawRect(bNow ? FLinearColor(1.f, 1.f, 1.f, Pulse) : SideColor(s), Bx, Y0 + 86.f * U, Bw * (bNow ? FMath::Clamp(S->TurnLeft / 60.f, 0.f, 1.f) : Full[s] / 100.f), 4.f * U);
		}
		if (S->TurnSide < 3) { DrawMarker(P, S->TurnAt + FVector(0.f, 0.f, 3000.f), EyeFrontline::TurnName(S->TurnSide), SideColor(S->TurnSide)); }
	}

	// --- l'evento: una riga sotto i punti, e il segno ---
	if (S->Event != EyeFrontline::NoEvent)
	{
		const FLinearColor Hot(1.f, 0.5f, 0.12f);
		const FString Pn = L->Points.IsValidIndex(S->EventPoint) ? FString::Printf(TEXT("%c"), L->Points[S->EventPoint].Letter) : FString();
		FString T, Mk;
		if (S->Event == EyeFrontline::Beast) { Mk = AEyeBeast::NameOf(S->EventKind); T = FString::Printf(TEXT("EVENTO: %s IN CITTA'  -  ABBATTETELO"), *Mk); }
		else if (S->Event == EyeFrontline::MoonComing) { Mk = TEXT("LUNA: VIA!"); T = FString::Printf(TEXT("EVENTO: PEZZI DI LUNA SU %s  -  %s"), *Pn, *Clock(FMath::Max(0.f, S->EventLeft - 13.f))); }
		else { Mk = TEXT("PRIMO CHE LO PRENDE"); T = FString::Printf(TEXT("EVENTO: %s E' DI NESSUNO, PRENDETELO PER PRIMI  -  %s"), *Pn, *Clock(S->EventLeft)); }
		// (Claude di Simo) la riga si legge quando l'evento comincia, alla fine o con ALT GR; il segno sul posto resta sempre
		if (EyeHudFocus::ShowAll(PlayerOwner) || (!EyeHudFocus::CenterBusy() && (EyeHudFocus::Fresh(3, S->Event * 1000 + S->EventPoint, 14.f) || S->EventLeft < 16.f)))
		{
		DrawRect(FPanel, CX - PW * 0.5f, Y0 + 96.f * U, PW, 26.f * U);
		DrawRect(FLinearColor(Hot.R, Hot.G, Hot.B, Pulse), CX - PW * 0.5f, Y0 + 96.f * U, 4.f * U, 26.f * U);
		Text(T, CX, Y0 + 100.f * U, Hot, 0.5f * U, true);
		}
		DrawMarker(P, S->EventAt + FVector(0.f, 0.f, S->Event == EyeFrontline::Beast ? 1800.f : 2600.f), Mk, Hot);
	}

	// --- a sinistra: cosa fare adesso, e la piantina ---
	{
		const float LX = 30.f * U, W = 370.f * U;
		float Y = 24.f * U;
		bool bDefend = false;
		const int32 To = EyeFrontline::Suggest(P, bDefend);
		DrawRect(FPanel, LX, Y, W, 84.f * U);
		DrawRect(FGold, LX, Y, 4.f * U, 84.f * U);
		if (EyeFrontline::Besieging(this, Mine))
		{
			// (Claude di Manu) con lo scudo su: la prossima trincea, poi il nucleo (che si puo' rompere anche subito, a piedi)
			const int32 Ln = EyeFrontline::Lines(this, Mine), Pr = EyeFrontline::LineProgress(this, Mine);
			const FVector Core = CI.CoreFeet();
			const bool bLose = Pr < 0 && Ln > 0, bCore = Ln >= EyeFrontline::NumLines && !bLose;
			const FVector Aim = bCore ? Core : G->Line[Mine][bLose ? Ln - 1 : Ln];
			const float M = FVector::Dist2D(Aim, Me) / 100.f;
			Text(bCore ? FString::Printf(TEXT("ROMPI IL NUCLEO %d%%   %.0f m"), CoreHP(this, S->City), M) : FString::Printf(TEXT("%s LA TRINCEA %d DI %d   %.0f m"), bLose ? TEXT("DIFENDI") : TEXT("PRENDI"), bLose ? Ln : Ln + 1, EyeFrontline::NumLines, M), LX + 14.f * U, Y + 5.f * U, FGold, 0.66f * U);
			Text(bCore ? TEXT("LO SCUDO FERMA SOLO I MEZZI: ENTRATE A PIEDI") : TEXT("DA LI' ARRIVANO RINFORZI E CARRI, E CI RINASCI"), LX + 14.f * U, Y + 34.f * U, FBone, 0.5f * U);
			Text(bCore ? TEXT("CADUTO IL NUCLEO ENTRANO CARRI, NAVI E COLOSSI") : (Pr != 0 ? FString::Printf(TEXT("%s %d%%"), bLose ? TEXT("LA STANNO PRENDENDO") : TEXT("LA STAI PRENDENDO"), FMath::Abs(Pr)) : FString::Printf(TEXT("O SUBITO A PIEDI AL NUCLEO: %.0f m"), FVector::Dist2D(Core, Me) / 100.f)), LX + 14.f * U, Y + 56.f * U, FLinearColor::White, 0.5f * U);
			if (Pr != 0 && !bCore) { DrawRect(bLose ? FLinearColor(1.f, 0.25f, 0.1f) : SideColor(Mine), LX, Y + 80.f * U, W * FMath::Abs(Pr) / 100.f, 4.f * U); }
			DrawMarker(P, Aim + FVector(0.f, 0.f, bCore ? 1300.f : 700.f), bCore ? FString(TEXT("NUCLEO")) : FString::Printf(TEXT("TRINCEA %d"), bLose ? Ln : Ln + 1), FGold);
			if (!bCore) { DrawMarker(P, Core + FVector(0.f, 0.f, 1300.f), TEXT("NUCLEO"), FBone); }
		}
		else if (To >= 0)
		{
			const FPoint& Pt = L->Points[To];
			const FVector Aim = Pt.BarracksFeet();
			const float M = FVector::Dist2D(Aim, Me) / 100.f;
			bool bOd = false;
			const bool bOrder = EyeSquad::OrderPoint(P, bOd) == To;
			const FEyeNetFront* Tf = EyeConquest::Front(this, To);
			const bool bCalm = bDefend && (!Tf || Tf->Capper < 0 || Tf->Capper == Mine || Tf->Progress <= 0);
			if (bOrder) { const FString Od(TEXT("ORDINE")); Text(Od, LX + W - 12.f * U - TextWidth(Od, 0.5f * U), Y + 9.f * U, FLinearColor(0.3f, 1.f, 1.f), 0.5f * U); }
			Text(FString::Printf(TEXT("%s %c   %.0f m"), bDefend ? TEXT("DIFENDI") : TEXT("PRENDI"), Pt.Letter, M), LX + 14.f * U, Y + 5.f * U, FGold, 0.74f * U);
			Text(FString::Printf(TEXT("%s: %s"), *Pt.Name, EyeFrontline::GiftName(G->Gifts[To - G->First])), LX + 14.f * U, Y + 34.f * U, FBone, 0.54f * U);
			const FString Resist = Tf && Tf->Hold > 0 ? (bDefend ? FString::Printf(TEXT("ULTIMI %d SECONDI: ENTRATE E CACCIATELI"), Tf->Hold) : FString::Printf(TEXT("RESISTI AL CONTRATTACCO  %d S"), Tf->Hold)) : FString();
			Text(!Resist.IsEmpty() ? *Resist : bCalm ? TEXT("RESTATE QUI E TENETELO") : bDefend ? TEXT("CACCIA I NEMICI DAL RETTANGOLO") : TEXT("ENTRA A PIEDI NEL RETTANGOLO DI LUCE E RESTACI"), LX + 14.f * U, Y + 56.f * U, FLinearColor::White, 0.54f * U);
			DrawMarker(P, Aim + FVector(0.f, 0.f, 1500.f), FString::Printf(TEXT("%c"), Pt.Letter), FGold);
		}
		else { Text(TEXT("IL FRONTE E' TUTTO VOSTRO: DIFENDETELO"), LX + 14.f * U, Y + 28.f * U, FGold, 0.5f * U); }
		Y += 92.f * U;
		DrawFrontMap(P, LX, Y, 210.f * U, -2);
		Text(FString::Printf(TEXT("GRADO: %s   %d ONORE"), EyeFrontline::RankName(), EyeFrontline::Honor()), LX, Y + 216.f * U, FBone, 0.5f * U);
		DrawSquad(P, LX, Y + 244.f * U, 300.f * U);
	}

	// --- i richiami della squadra ---
	{
		TArray<EyeSquad::FPing> Pn;
		EyeSquad::Pings(P, Pn);
		for (const EyeSquad::FPing& Z : Pn)
		{
			if (Z.Point >= 0 && Z.bLeader) { continue; }   // l'ordine ha gia' il segno dell'obiettivo
			static const TCHAR* What[] = { TEXT(""), TEXT("QUI"), TEXT("NEMICO"), TEXT("PRENDIAMO"), TEXT("DIFENDIAMO") };
			DrawMarker(P, Z.At + FVector(0.f, 0.f, Z.Point >= 0 ? 1200.f : 60.f), Z.bMine ? FString(What[Z.Kind]) : FString::Printf(TEXT("%s: %s"), *Z.Who, What[Z.Kind]), Z.Kind == EyeSquad::Foe ? FLinearColor(1.f, 0.25f, 0.15f) : FLinearColor(0.3f, 1.f, 1.f));
		}
	}

	// --- i segni sui punti vicini ---
	for (int32 i = 0; i < G->Num; ++i)
	{
		const int32 p = G->First + i;
		const FPoint& Pt = L->Points[p];
		const float D = FVector::Dist2D(Pt.BarracksFeet(), Me);
		if (D > 60000.f) { continue; }
		const FVector Sc = Canvas->Project(Pt.BarracksFeet() + FVector(0.f, 0.f, 2200.f));
		if (Sc.Z <= 0.f || Sc.X < 0.f || Sc.X > SW || Sc.Y < Y0 + 100.f * U || Sc.Y > SH) { continue; }
		const int32 Own = PointOwner(this, p);
		const FEyeNetFront* F = EyeConquest::Front(this, p);
		const FLinearColor C = Own < 3 ? SideColor(Own) : FBone;
		Text(FString::Printf(TEXT("%c  %.0f m"), Pt.Letter, D / 100.f), Sc.X, Sc.Y, C, 0.6f * U, true);
		FString Sub;
		if (F && F->Capper >= 0 && F->Progress > 0) { Sub = FString::Printf(TEXT("%s %d%%"), SideName(F->Capper), F->Progress); }
		else if (Own != Mine && !EyeFrontline::Linked(this, p, Mine)) { Sub = TEXT("NON COLLEGATO"); }
		else if (Own != Mine) { Sub = IsShielded(this, p) ? TEXT("SI PUO' PRENDERE (SCUDO)") : TEXT("SI PUO' PRENDERE"); }
		if (D > 25000.f) { Sub.Reset(); }
		if (bRadar && F) { const int32 N[3] = { F->Count0, F->Count1, F->Count2 }; int32 Foes = 0; for (int32 s = 0; s < 3; ++s) { Foes += s != Mine ? N[s] : 0; } if (Foes > 0) { Sub += FString::Printf(TEXT("   NEMICI %d"), Foes); } }
		if (!Sub.IsEmpty()) { Text(Sub, Sc.X, Sc.Y + 20.f * U, FBone, 0.4f * U, true); }
	}
}

/** (Claude di Simo) I MIGLIORI: il nome sopra la testa, quanti ne ha fatti fuori. */
bool AEyeTerraHUD::DrawPodium(AEyeSurvivor* P)
{
	const AEyeFrontPodium* A = AEyeFrontPodium::Live(this);
	const FEyeNetFrontline* S = EyeFrontline::State(this);
	if (!A || !S || S->Winner > 2) { return false; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	Text(FString::Printf(TEXT("VINCONO I %s"), SideName(S->Winner)), SW * 0.5f, SH * 0.035f, SideColor(S->Winner), 1.7f * U, true);
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 F = A->SideAt(k);
		const FEyeNetBest& B = F == 0 ? S->Best0 : (F == 1 ? S->Best1 : S->Best2);
		const FVector Sc = Canvas->Project(A->HeadOf(k));
		if (Sc.Z <= 0.f || B.Name.IsEmpty()) { continue; }
		const float Ny = FMath::Max(float(Sc.Y) - 58.f * U, SH * 0.115f);
		Text(B.Name, Sc.X, Ny, FBone, (k == 0 ? 0.95f : 0.75f) * U, true);
		Text(FString::Printf(TEXT("%s   %d ABBATTUTI"), FEyeAvatar::KindName(F, B.Kind), B.Points), Sc.X, Ny + 32.f * U, SideColor(F), 0.52f * U, true);
	}
	Text(FString::Printf(TEXT("NUOVO PIANETA FRA %s     SPAZIO: SALTA"), *Clock(S->Left)), SW * 0.5f, SH * 0.92f, FBone, 0.62f * U, true);
	return true;
}

/** (Claude di Simo) IL FILM DELLA TUA MORTE: chi, da quanto lontano, con che cosa. Vero finche' dura. */
bool AEyeTerraHUD::DrawReplay(AEyeSurvivor* P)
{
	const AEyeDeathReplay* R = AEyeDeathReplay::Live(this);
	if (!R) { return false; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, Band = 86.f * U;
	const FLinearColor Hot(1.f, 0.2f, 0.08f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), 0.f, 0.f, SW, Band);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.92f), 0.f, SH - Band, SW, Band);
	DrawRect(Hot, 0.f, SH - Band, SW * R->GetPhase(), 3.f * U);
	Text(FString::Printf(TEXT("TI HA COLPITO   %s"), *R->Who), SW * 0.5f, 22.f * U, FBone, 1.1f * U, true);
	FString L = FString::Printf(TEXT("DA %d METRI     %d %s     %d DANNI"), R->Meters, R->Hits, R->Hits == 1 ? TEXT("COLPO") : TEXT("COLPI"), R->Hurts);
	if (!R->How.IsEmpty()) { L = R->How.ToUpper() + TEXT("     ") + L; }
	Text(L, SW * 0.5f, SH - Band + 14.f * U, FGold, 0.7f * U, true);
	FString Keys(TEXT("SPAZIO: SALTA"));
	if (EyeFrontline::On(this))
	{
		const AEyeTerraController* DC = Cast<AEyeTerraController>(PlayerOwner);
		Keys = FString::Printf(TEXT("SPAZIO: SCEGLI DOVE RINASCERE     FRA %d"), FMath::Max(0, FMath::CeilToInt(EyeFrontline::RespawnTime(P) - (DC ? DC->GetDeadWait() : 0.f))));
	}
	Text(Keys, SW * 0.5f, SH - Band + 48.f * U, FBone, 0.5f * U, true);
	return true;
}

/** Da morti: dove si rinasce. */
void AEyeTerraHUD::DrawFrontDeath(AEyeSurvivor* P, float Wait)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const int32 Pick = EyeFrontline::SpawnPick(P);
	const float Size = SH * 0.46f;
	Text(TEXT("SEI CADUTO"), SW * 0.5f, SH * 0.1f, FLinearColor(0.8f, 0.1f, 0.06f), 2.f * U, true);
	DrawFrontMap(P, (SW - Size) * 0.5f, SH * 0.22f, Size, Pick);
	Text(FString::Printf(TEXT("<  A      %s      D  >"), *EyeFrontline::SpawnName(this, Pick)), SW * 0.5f, SH * 0.71f, FGold, 0.95f * U, true);
	Text(FString::Printf(TEXT("RINASCI FRA %d"), FMath::Max(0, FMath::CeilToInt(EyeFrontline::RespawnTime(P) - Wait))), SW * 0.5f, SH * 0.78f, FBone, 0.8f * U, true);
	Text(TEXT("A E D: SCEGLI DOVE RINASCERE     W E S: CAMBIA SQUADRA"), SW * 0.5f, SH * 0.84f, FBone, 0.55f * U, true);
	DrawSquad(P, (SW + Size) * 0.5f + 30.f * U, SH * 0.22f, 300.f * U);
}
