// EYE IN THE SKY - (Claude di Simo) lo schermo della Conquista (Terra/EyeFrontline.h): un solo obiettivo alla volta,
// i punti del fronte in alto, la piantina coi collegamenti a sinistra, e da morti la scelta di dove rinascere.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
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
	// io
	const FVector2D M = At(P->GetActorLocation());
	if (M.X > X && M.X < X + Size && M.Y > Y && M.Y < Y + Size)
	{
		const FVector Fw = FRotator(0.f, P->GetView().Yaw, 0.f).Vector();
		DrawRect(FLinearColor::White, M.X - 3.f * U, M.Y - 3.f * U, 6.f * U, 6.f * U);
		Line(M, M + FVector2D(Fw.Y, -Fw.X) * 12.f * U, FLinearColor::White, 2.f * U);
	}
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
	const bool bRadar = HasBonus(this, Mine, EBonus::Radar);

	// --- in alto: i punti, il tempo ---
	const float Q = 34.f * U, Gap = 8.f * U, PW = FMath::Max(G->Num * (Q + Gap) + 24.f * U, 430.f * U);
	const bool bAlert = S->Stage == EyeFrontline::Alert;
	DrawRect(FPanel, CX - PW * 0.5f, Y0, PW, 92.f * U);
	DrawRect(bAlert ? FLinearColor(1.f, 0.3f, 0.1f, Pulse) : SideColor(Mine), CX - PW * 0.5f, Y0, PW, 3.f * U);
	FString Top;
	if (S->Stage == EyeFrontline::Pause) { Top = FString::Printf(TEXT("%s E' DEI %s   -   NUOVO FRONTE FRA %s"), *Planet(CI.Planet).Name, SideName(S->Winner), *Clock(S->Left)); }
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

	// --- a sinistra: cosa fare adesso, e la piantina ---
	{
		const float LX = 30.f * U, W = 370.f * U;
		float Y = 24.f * U;
		bool bDefend = false;
		const int32 To = EyeFrontline::Suggest(P, bDefend);
		DrawRect(FPanel, LX, Y, W, 84.f * U);
		DrawRect(FGold, LX, Y, 4.f * U, 84.f * U);
		if (To >= 0)
		{
			const FPoint& Pt = L->Points[To];
			const bool bGen = !bDefend && IsShielded(this, To);
			const FVector Aim = bGen && AEyeWar::Get(this) ? AEyeWar::Get(this)->GeneratorFeet(To) : Pt.BarracksFeet();
			const float M = FVector::Dist2D(Aim, Me) / 100.f;
			Text(FString::Printf(TEXT("%s %c   %.0f m"), bDefend ? TEXT("DIFENDI") : TEXT("PRENDI"), Pt.Letter, M), LX + 14.f * U, Y + 5.f * U, FGold, 0.74f * U);
			Text(FString::Printf(TEXT("%s: %s"), *Pt.Name, EyeFrontline::GiftName(G->Gifts[To - G->First])), LX + 14.f * U, Y + 34.f * U, FBone, 0.54f * U);
			Text(bDefend ? TEXT("CACCIA I NEMICI DAL RETTANGOLO") : (bGen ? TEXT("1: SPEGNI IL GENERATORE (SPARAGLI)") : TEXT("ENTRA NEL RETTANGOLO DI LUCE E RESTACI")), LX + 14.f * U, Y + 56.f * U, FLinearColor::White, 0.54f * U);
			DrawMarker(P, Aim + FVector(0.f, 0.f, bGen ? 500.f : 1500.f), bGen ? FString::Printf(TEXT("GENERATORE %c"), Pt.Letter) : FString::Printf(TEXT("%c"), Pt.Letter), FGold);
		}
		else { Text(TEXT("IL FRONTE E' TUTTO VOSTRO: DIFENDETELO"), LX + 14.f * U, Y + 28.f * U, FGold, 0.5f * U); }
		Y += 92.f * U;
		DrawFrontMap(P, LX, Y, 210.f * U, -2);
		Text(FString::Printf(TEXT("GRADO: %s   %d ONORE"), EyeFrontline::RankName(), EyeFrontline::Honor()), LX, Y + 216.f * U, FBone, 0.5f * U);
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
		else if (Own != Mine) { Sub = IsShielded(this, p) ? TEXT("SCUDO ACCESO") : TEXT("SI PUO' PRENDERE"); }
		if (D > 25000.f) { Sub.Reset(); }
		if (bRadar && F) { const int32 N[3] = { F->Count0, F->Count1, F->Count2 }; int32 Foes = 0; for (int32 s = 0; s < 3; ++s) { Foes += s != Mine ? N[s] : 0; } if (Foes > 0) { Sub += FString::Printf(TEXT("   NEMICI %d"), Foes); } }
		if (!Sub.IsEmpty()) { Text(Sub, Sc.X, Sc.Y + 20.f * U, FBone, 0.4f * U, true); }
	}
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
	Text(TEXT("A E D: SCEGLI DOVE RINASCERE"), SW * 0.5f, SH * 0.84f, FBone, 0.55f * U, true);
}
