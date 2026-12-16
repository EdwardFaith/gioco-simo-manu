#include "CSHUD.h"

#include "CSBoarding.h"
#include "CSGameMode.h"
#include "CSPirateShip.h"
#include "CSPlayerShip.h"
#include "CSWorldObjects.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FLinearColor Gold(1.f, 0.78f, 0.35f);
	const FLinearColor Cyan(0.35f, 0.9f, 1.f);
	const FLinearColor Red(1.f, 0.25f, 0.2f);
	const FLinearColor Pale(0.92f, 0.9f, 0.85f);
}

void ACSHUD::Txt(const FString& Str, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale, int32 Align)
{
	float TW = 0.f, TH = 0.f;
	GetTextSize(Str, TW, TH, Font, Scale);
	if (Align == 1) X -= TW * 0.5f;
	else if (Align == 2) X -= TW;
	DrawText(Str, FLinearColor(0.f, 0.f, 0.f, Color.A * 0.85f), X + 2.f * S, Y + 2.f * S, Font, Scale);
	DrawText(Str, Color, X, Y, Font, Scale);
}

void ACSHUD::Bar(float X, float Y, float W, float H, float Frac, const FLinearColor& Color)
{
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), X - 2.f * S, Y - 2.f * S, W + 4.f * S, H + 4.f * S);
	DrawRect(FLinearColor(Color.R * 0.25f, Color.G * 0.25f, Color.B * 0.25f, 0.8f), X, Y, W, H);
	DrawRect(Color, X, Y, W * FMath::Clamp(Frac, 0.f, 1.f), H);
}

void ACSHUD::Marker(const FVector& World, const FLinearColor& Color, const FString& Label, float Size, bool bClampToEdge)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC)
	{
		return;
	}
	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);
	const bool bBehind = FVector::DotProduct(World - CamLoc, CamRot.Vector()) < 0.f;

	const FVector Proj = Project(World);
	FVector2D Pt(Proj.X, Proj.Y);
	const FVector2D Ctr(ScreenW * 0.5f, ScreenH * 0.5f);
	const float Margin = 70.f * S;
	if (bBehind)
	{
		Pt = Ctr - (Pt - Ctr);
	}
	const bool bOff = bBehind || Pt.X < Margin || Pt.X > ScreenW - Margin || Pt.Y < Margin || Pt.Y > ScreenH - Margin;
	if (bOff)
	{
		if (!bClampToEdge)
		{
			return;
		}
		FVector2D D = Pt - Ctr;
		if (D.IsNearlyZero())
		{
			D = FVector2D(0.f, 1.f);
		}
		D.Normalize();
		const float K = FMath::Min((ScreenW * 0.5f - Margin) / FMath::Max(FMath::Abs(D.X), 0.001f),
			(ScreenH * 0.5f - Margin) / FMath::Max(FMath::Abs(D.Y), 0.001f));
		Pt = Ctr + D * K;
		// Freccia verso il bersaglio fuori schermo.
		const FVector2D Tip = Pt + D * Size * 1.6f;
		const FVector2D Perp(-D.Y, D.X);
		DrawLine(Tip.X, Tip.Y, Pt.X + Perp.X * Size, Pt.Y + Perp.Y * Size, Color, 3.f * S);
		DrawLine(Tip.X, Tip.Y, Pt.X - Perp.X * Size, Pt.Y - Perp.Y * Size, Color, 3.f * S);
	}

	DrawLine(Pt.X, Pt.Y - Size, Pt.X + Size, Pt.Y, Color, 2.f * S);
	DrawLine(Pt.X + Size, Pt.Y, Pt.X, Pt.Y + Size, Color, 2.f * S);
	DrawLine(Pt.X, Pt.Y + Size, Pt.X - Size, Pt.Y, Color, 2.f * S);
	DrawLine(Pt.X - Size, Pt.Y, Pt.X, Pt.Y - Size, Color, 2.f * S);
	if (!Label.IsEmpty())
	{
		Txt(Label, Pt.X, Pt.Y + Size + 4.f * S, Color, GEngine->GetSmallFont(), 1.1f * S, 1);
	}
}

void ACSHUD::Radar(ACSGameMode* G, ACSPlayerShip* P)
{
	const float R = 120.f * S;
	const FVector2D C(ScreenW - R - 30.f * S, ScreenH - R - 30.f * S);
	const float Range = 32000.f;
	const float Yaw = P->GetActorRotation().Yaw;
	const FVector PLoc = P->GetActorLocation();

	DrawRect(FLinearColor(0.02f, 0.03f, 0.06f, 0.6f), C.X - R, C.Y - R, R * 2.f, R * 2.f);
	const int32 Segs = 40;
	for (int32 i = 0; i < Segs; ++i)
	{
		const float A0 = 2.f * PI * i / Segs;
		const float A1 = 2.f * PI * (i + 1) / Segs;
		DrawLine(C.X + FMath::Cos(A0) * R, C.Y + FMath::Sin(A0) * R, C.X + FMath::Cos(A1) * R, C.Y + FMath::Sin(A1) * R, Gold * 0.8f, 2.f * S);
		DrawLine(C.X + FMath::Cos(A0) * R * 0.5f, C.Y + FMath::Sin(A0) * R * 0.5f, C.X + FMath::Cos(A1) * R * 0.5f, C.Y + FMath::Sin(A1) * R * 0.5f, Gold * 0.3f, 1.f);
	}

	auto ToRadar = [&](const FVector& World, bool bClamp, FVector2D& Out) -> bool
	{
		const FVector Rel = FRotator(0.f, -Yaw, 0.f).RotateVector(World - PLoc);
		FVector2D V(Rel.Y / Range * R, -Rel.X / Range * R);
		if (V.Size() > R)
		{
			if (!bClamp) return false;
			V = V.GetSafeNormal() * R;
		}
		Out = C + V;
		return true;
	};
	auto Dot = [&](const FVector& World, const FLinearColor& Col, float Size, bool bClamp)
	{
		FVector2D Pt;
		if (ToRadar(World, bClamp, Pt))
		{
			DrawRect(Col, Pt.X - Size * 0.5f, Pt.Y - Size * 0.5f, Size, Size);
		}
	};

	for (ACSPlanet* Pl : G->Planets)
	{
		if (IsValid(Pl))
		{
			Dot(Pl->GetActorLocation(), Pl->bTreasure ? Gold : Pl->Color * 1.5f, FMath::Clamp(Pl->Radius / Range * R * 2.f, 5.f * S, 30.f * S), Pl->bTreasure);
		}
	}
	for (ACSFragment* F : G->Fragments)
	{
		if (IsValid(F)) Dot(F->GetActorLocation(), Cyan, 7.f * S, true);
	}
	for (ACSPirateShip* Pi : G->Pirates)
	{
		if (IsValid(Pi) && !Pi->bDead) Dot(Pi->GetActorLocation(), Red, (Pi->bFlagship ? 9.f : 6.f) * S, false);
	}
	// Il giocatore: triangolo verso l'alto.
	DrawLine(C.X, C.Y - 9.f * S, C.X + 6.f * S, C.Y + 7.f * S, FLinearColor::White, 2.f * S);
	DrawLine(C.X + 6.f * S, C.Y + 7.f * S, C.X - 6.f * S, C.Y + 7.f * S, FLinearColor::White, 2.f * S);
	DrawLine(C.X - 6.f * S, C.Y + 7.f * S, C.X, C.Y - 9.f * S, FLinearColor::White, 2.f * S);
	Txt(TEXT("RADAR"), C.X, C.Y - R - 22.f * S, Gold, GEngine->GetSmallFont(), 1.0f * S, 1);
}

void ACSHUD::Overlay(const TArray<FString>& Lines, const FLinearColor& TitleColor, float Alpha)
{
	UFont* Big = GEngine->GetLargeFont();
	UFont* Med = GEngine->GetMediumFont();
	const float BoxW = 900.f * S;
	const float LineH = 34.f * S;
	const float BoxH = 110.f * S + LineH * (Lines.Num() - 1) + 30.f * S;
	const float X = (ScreenW - BoxW) * 0.5f;
	const float Y = (ScreenH - BoxH) * 0.5f;
	DrawRect(FLinearColor(0.01f, 0.02f, 0.05f, 0.78f * Alpha), X, Y, BoxW, BoxH);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.9f * Alpha), X, Y, BoxW, 3.f * S);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.9f * Alpha), X, Y + BoxH - 3.f * S, BoxW, 3.f * S);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		if (i == 0)
		{
			Txt(Lines[0], ScreenW * 0.5f, Y + 22.f * S, FLinearColor(TitleColor.R, TitleColor.G, TitleColor.B, Alpha), Big, 2.0f * S, 1);
		}
		else
		{
			Txt(Lines[i], ScreenW * 0.5f, Y + 100.f * S + LineH * (i - 1), FLinearColor(Pale.R, Pale.G, Pale.B, Alpha), Med, 1.15f * S, 1);
		}
	}
}

void ACSHUD::DrawShipHUD(ACSGameMode* G, ACSPlayerShip* P)
{
	UFont* Med = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	APlayerController* PC = GetOwningPlayerController();
	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);

	if (G->Phase == ECSPhase::Playing && !P->bDead)
	{
		// Mirino del cannone di prua.
		Marker(P->GetActorLocation() + P->GetActorForwardVector() * 9000.f, FLinearColor(1.f, 1.f, 1.f, 0.6f), FString(), 8.f * S, false);

		// Pirati vicini con barra della vita.
		for (ACSPirateShip* Pi : G->Pirates)
		{
			if (!IsValid(Pi) || Pi->bDead) continue;
			const float Dist = FVector::Dist(Pi->GetActorLocation(), P->GetActorLocation());
			if (Dist > 22000.f) continue;
			if (FVector::DotProduct(Pi->GetActorLocation() - CamLoc, CamRot.Vector()) < 0.f) continue;
			const FVector Scr = Project(Pi->GetActorLocation() + FVector(0.f, 0.f, 1300.f * Pi->GetModelScale() / ACSShip::ShipScale));
			const float W = 70.f * S;
			Bar(Scr.X - W * 0.5f, Scr.Y, W, 6.f * S, Pi->Health / Pi->MaxHealth, Red);
			Txt(FString::Printf(TEXT("%s %dm"), Pi->bFlagship ? TEXT("AMMIRAGLIA") : TEXT("PIRATA"), FMath::RoundToInt(Dist / 100.f)),
				Scr.X, Scr.Y - 22.f * S, Red, Small, 1.0f * S, 1);
		}

		// Obiettivo.
		FVector ObjLoc;
		FString ObjLabel;
		if (G->GetObjective(ObjLoc, ObjLabel))
		{
			const int32 Meters = FMath::RoundToInt(FVector::Dist(ObjLoc, P->GetActorLocation()) / 100.f);
			Marker(ObjLoc, ObjLabel == TEXT("AURELIA") ? Gold : Cyan, FString::Printf(TEXT("%s  %dm"), *ObjLabel, Meters), 14.f * S, true);
		}

		// Abbordaggio possibile?
		if (ACSPirateShip* Target = G->FindBoardTarget())
		{
			Marker(Target->GetActorLocation(), Gold, FString(), 22.f * S, false);
			Txt(TEXT("F  ALL'ARREMBAGGIO!"), ScreenW * 0.5f, ScreenH * 0.74f, Gold, Med, 1.6f * S, 1);
			Txt(FString::Printf(TEXT("Equipaggio nemico stimato: %d   (danneggia la nave per trovarne meno)"),
				2 + FMath::CeilToInt(Target->Health / Target->MaxHealth * 3.f) + (Target->bFlagship ? 3 : 0)),
				ScreenW * 0.5f, ScreenH * 0.74f + 44.f * S, Pale, Small, 1.0f * S, 1);
		}
	}

	// Pannello in alto a sinistra: stato della nave.
	const float X = 30.f * S;
	float Y = 28.f * S;
	Txt(TEXT("COMETA ERRANTE"), X, Y, Gold, Med, 1.2f * S);
	Y += 38.f * S;
	Txt(TEXT("SCAFO"), X, Y, Pale, Small, 1.0f * S);
	const float HF = P->Health / P->MaxHealth;
	Bar(X + 110.f * S, Y + 3.f * S, 260.f * S, 14.f * S, HF, HF > 0.35f ? FLinearColor(0.3f, 0.95f, 0.45f) : Red);
	Y += 28.f * S;
	Txt(TEXT("VENTO SOLARE"), X, Y, Pale, Small, 1.0f * S);
	Bar(X + 110.f * S, Y + 3.f * S, 260.f * S, 14.f * S, P->Energy / P->MaxEnergy, Gold);
	Y += 28.f * S;
	Txt(TEXT("VELE"), X, Y, Pale, Small, 1.0f * S);
	Bar(X + 110.f * S, Y + 3.f * S, 260.f * S, 14.f * S, FMath::Abs(P->Throttle), P->Throttle >= 0.f ? Cyan : Red);
	Y += 28.f * S;
	Txt(FString::Printf(TEXT("VELOCITA'  %d nodi%s"), FMath::RoundToInt(FMath::Abs(P->Speed) / 25.f), P->bBoosting ? TEXT("   TURBO!") : TEXT("")),
		X, Y, P->bBoosting ? Gold : Pale, Small, 1.0f * S);
	Y += 28.f * S;
	Txt(TEXT("BORDATA SX"), X, Y, Pale, Small, 1.0f * S);
	Bar(X + 110.f * S, Y + 3.f * S, 120.f * S, 10.f * S, P->GetLeftReload(), FLinearColor(1.f, 0.55f, 0.2f));
	Txt(TEXT("DX"), X + 245.f * S, Y, Pale, Small, 1.0f * S);
	Bar(X + 275.f * S, Y + 3.f * S, 95.f * S, 10.f * S, P->GetRightReload(), FLinearColor(1.f, 0.55f, 0.2f));
	Y += 28.f * S;
	Txt(FString::Printf(TEXT("VISUALE: %s  (V)"), P->bFirstPerson ? TEXT("TIMONE") : TEXT("ESTERNA")), X, Y, Pale * 0.8f, Small, 1.0f * S);

	Radar(G, P);
}

void ACSHUD::DrawBoardingHUD(ACSGameMode* G, ACSPlayerShip* P)
{
	ACSBoarder* B = G->Boarder;
	UFont* Med = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	APlayerController* PC = GetOwningPlayerController();
	FVector CamLoc;
	FRotator CamRot;
	PC->GetPlayerViewPoint(CamLoc, CamRot);

	// Colpito: bordo rosso.
	if (B->HitFlash > 0.f)
	{
		const float A = B->HitFlash / 0.35f * 0.4f;
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, ScreenW, 40.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, ScreenH - 40.f * S, ScreenW, 40.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, 40.f * S, ScreenH);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), ScreenW - 40.f * S, 0.f, 40.f * S, ScreenH);
	}

	// Mirino.
	const float CX = ScreenW * 0.5f, CY = ScreenH * 0.5f;
	const FLinearColor CrossCol(1.f, 1.f, 1.f, 0.8f);
	if (B->Weapon == 1)
	{
		DrawLine(CX - 14.f * S, CY, CX - 5.f * S, CY, CrossCol, 2.f * S);
		DrawLine(CX + 5.f * S, CY, CX + 14.f * S, CY, CrossCol, 2.f * S);
		DrawLine(CX, CY - 14.f * S, CX, CY - 5.f * S, CrossCol, 2.f * S);
		DrawLine(CX, CY + 5.f * S, CX, CY + 14.f * S, CrossCol, 2.f * S);
	}
	else
	{
		DrawRect(CrossCol, CX - 2.f * S, CY - 2.f * S, 4.f * S, 4.f * S);
	}

	// Pirati sul ponte: rossi i nemici, azzurri la tua ciurma.
	for (ACSCrewman* C : G->Crew)
	{
		if (!IsValid(C) || C->bDead) continue;
		const FVector Head = C->GetActorLocation() + FVector(0.f, 0.f, 120.f);
		if (FVector::DotProduct(Head - CamLoc, CamRot.Vector()) < 0.f) continue;
		const FVector Scr = Project(Head);
		const float W = 60.f * S;
		const FLinearColor Col = C->Team == 1 ? Red : Cyan;
		Bar(Scr.X - W * 0.5f, Scr.Y, W, 5.f * S, C->Health / C->MaxHealth, Col);
		if (C->Team == 1 && C->bTough)
		{
			Txt(TEXT("NOSTROMO"), Scr.X, Scr.Y - 20.f * S, Red, Small, 0.9f * S, 1);
		}
	}

	// In basso a sinistra: capitano e arma.
	const float X = 30.f * S;
	float Y = ScreenH - 170.f * S;
	Txt(TEXT("CAPITANO"), X, Y, Gold, Med, 1.2f * S);
	Y += 38.f * S;
	Txt(TEXT("VITA"), X, Y, Pale, Small, 1.0f * S);
	const float HF = B->Health / B->MaxHealth;
	Bar(X + 90.f * S, Y + 3.f * S, 280.f * S, 16.f * S, HF, HF > 0.35f ? FLinearColor(0.3f, 0.95f, 0.45f) : Red);
	Y += 30.f * S;
	const FString AmmoTxt = B->Weapon == 1 ? FString::Printf(TEXT("   colpi %d / %d"), P->Inv.Ammo, P->Inv.MaxAmmo) : FString();
	Txt(B->WeaponName() + AmmoTxt, X, Y, B->Weapon == 1 && P->Inv.Ammo == 0 ? Red : Cyan, Small, 1.1f * S);
	Y += 28.f * S;
	Txt(FString::Printf(TEXT("MEDIKIT %d  (H)      1 sciabola   2 pistola"), P->Inv.Medkits), X, Y, Pale, Small, 1.0f * S);

	// In alto al centro: situazione.
	const int32 Enemies = G->CountCrew(1);
	const int32 Allies = G->CountCrew(0);
	Txt(FString::Printf(TEXT("ARREMBAGGIO   pirati nemici %d   la tua ciurma %d"), Enemies, Allies), ScreenW * 0.5f, 26.f * S,
		Enemies > 0 ? Red : Gold, Med, 1.2f * S, 1);
	if (Enemies == 0)
	{
		Txt(TEXT("F  PRENDI IL BOTTINO E TORNA A BORDO"), ScreenW * 0.5f, ScreenH * 0.72f, Gold, Med, 1.5f * S, 1);
	}
	else
	{
		Txt(TEXT("F  ritirata sulla Cometa"), ScreenW * 0.5f, ScreenH - 40.f * S, Pale * 0.8f, Small, 1.0f * S, 1);
	}
}

void ACSHUD::DrawInventory(ACSGameMode* G, ACSPlayerShip* P)
{
	UFont* Big = GEngine->GetLargeFont();
	UFont* Med = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const FCSInventory& Inv = P->Inv;

	const float W = 1100.f * S, H = 640.f * S;
	const float X = (ScreenW - W) * 0.5f, Y = (ScreenH - H) * 0.5f;
	DrawRect(FLinearColor(0.01f, 0.02f, 0.05f, 0.88f), X, Y, W, H);
	DrawRect(Gold, X, Y, W, 3.f * S);
	DrawRect(Gold, X, Y + H - 3.f * S, W, 3.f * S);
	DrawRect(FLinearColor(Gold.R, Gold.G, Gold.B, 0.4f), X + W * 0.42f, Y + 90.f * S, 2.f * S, H - 140.f * S);
	Txt(TEXT("INVENTARIO E STIVA"), X + W * 0.5f, Y + 20.f * S, Gold, Big, 1.6f * S, 1);

	// Colonna sinistra: il capitano.
	float LX = X + 40.f * S;
	float LY = Y + 100.f * S;
	const float Line = 34.f * S;
	Txt(TEXT("CAPITANO"), LX, LY, Gold, Med, 1.2f * S);
	LY += Line + 10.f * S;
	Txt(TEXT("1  Sciabola al plasma"), LX, LY, Pale, Small, 1.15f * S); LY += Line;
	Txt(FString::Printf(TEXT("2  Pistola a plasma   %d / %d colpi"), Inv.Ammo, Inv.MaxAmmo), LX, LY, Pale, Small, 1.15f * S); LY += Line;
	Txt(FString::Printf(TEXT("Medikit   %d"), Inv.Medkits), LX, LY, Pale, Small, 1.15f * S); LY += Line + 14.f * S;
	Txt(TEXT("NAVE"), LX, LY, Gold, Med, 1.2f * S); LY += Line + 10.f * S;
	Txt(FString::Printf(TEXT("Ciurma   %d / %d pirati"), Inv.Crew, Inv.MaxCrew), LX, LY, Cyan, Small, 1.15f * S); LY += Line;
	Txt(FString::Printf(TEXT("Scafo   %d%%"), FMath::RoundToInt(P->Health / P->MaxHealth * 100.f)), LX, LY, Pale, Small, 1.15f * S); LY += Line;
	Txt(FString::Printf(TEXT("Carta Astrale   %d / %d frammenti"), G->FragmentsFound, G->FragmentsTotal), LX, LY, Cyan, Small, 1.15f * S); LY += Line;
	Txt(FString::Printf(TEXT("Pirati affondati   %d"), G->PiratesSunk), LX, LY, Pale, Small, 1.15f * S);

	// Colonna destra: la stiva.
	float RX = X + W * 0.42f + 40.f * S;
	float RY = Y + 100.f * S;
	const float RW = W * 0.58f - 80.f * S;
	Txt(TEXT("STIVA"), RX, RY, Gold, Med, 1.2f * S);
	Txt(FString::Printf(TEXT("%d / %d"), Inv.HoldUsed(), Inv.HoldCapacity), RX + RW, RY + 4.f * S, Pale, Small, 1.1f * S, 2);
	RY += Line + 4.f * S;
	Bar(RX, RY, RW, 10.f * S, float(Inv.HoldUsed()) / FMath::Max(1, Inv.HoldCapacity), Gold);
	RY += 26.f * S;
	const TArray<FCSLootType>& Types = FCSInventory::LootTypes();
	if (Inv.Hold.Num() == 0)
	{
		Txt(TEXT("Vuota. Abborda le navi pirata per riempirla!"), RX, RY, Pale * 0.8f, Small, 1.1f * S);
	}
	for (const FCSHoldItem& Item : Inv.Hold)
	{
		if (!Types.IsValidIndex(Item.Type)) continue;
		const FCSLootType& T = Types[Item.Type];
		DrawRect(T.Color, RX, RY + 5.f * S, 16.f * S, 16.f * S);
		Txt(FString::Printf(TEXT("%s  x%d"), *T.Name, Item.Count), RX + 28.f * S, RY, Pale, Small, 1.15f * S);
		Txt(FString::Printf(TEXT("%d dobloni"), T.Value * Item.Count), RX + RW, RY, Gold, Small, 1.15f * S, 2);
		RY += Line;
	}
	Txt(FString::Printf(TEXT("VALORE TOTALE   %d dobloni"), Inv.HoldValue()), RX + RW, Y + H - 90.f * S, Gold, Med, 1.2f * S, 2);

	Txt(TEXT("I / TAB  chiudi"), X + W * 0.5f, Y + H - 40.f * S, Pale * 0.8f, Small, 1.0f * S, 1);
}

void ACSHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	ScreenW = Canvas->ClipX;
	ScreenH = Canvas->ClipY;
	S = ScreenH / 1080.f;

	ACSGameMode* G = GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	ACSPlayerShip* P = G ? G->GetPlayerShip() : nullptr;
	if (!G || !P)
	{
		return;
	}
	UFont* Med = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Big = GEngine->GetLargeFont();

	// Nave colpita: bordo rosso.
	if (P->HitFlash > 0.f)
	{
		const float A = P->HitFlash / 0.3f * 0.35f;
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, ScreenW, 30.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, ScreenH - 30.f * S, ScreenW, 30.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, 30.f * S, ScreenH);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), ScreenW - 30.f * S, 0.f, 30.f * S, ScreenH);
	}

	if (G->IsBoarding())
	{
		DrawBoardingHUD(G, P);
	}
	else
	{
		DrawShipHUD(G, P);
	}

	// In alto a destra: punteggio e stiva.
	if (!G->IsBoarding())
	{
		const float X = ScreenW - 30.f * S;
		float Y = 28.f * S;
		Txt(FString::Printf(TEXT("CARTA ASTRALE  %d / %d"), G->FragmentsFound, G->FragmentsTotal), X, Y, Cyan, Med, 1.2f * S, 2);
		Y += 40.f * S;
		Txt(FString::Printf(TEXT("PUNTI  %d"), G->Score), X, Y, Gold, Small, 1.1f * S, 2);
		Y += 26.f * S;
		Txt(FString::Printf(TEXT("STIVA  %d / %d   (%d dobloni)"), P->Inv.HoldUsed(), P->Inv.HoldCapacity, P->Inv.HoldValue()), X, Y, Gold, Small, 1.1f * S, 2);
		Y += 26.f * S;
		Txt(FString::Printf(TEXT("CIURMA  %d     PIRATI AFFONDATI  %d"), P->Inv.Crew, G->PiratesSunk), X, Y, Pale, Small, 1.1f * S, 2);
		Y += 26.f * S;
		const int32 T = FMath::FloorToInt(G->Phase == ECSPhase::Playing ? G->PlayTime : G->EndTime);
		Txt(FString::Printf(TEXT("TEMPO  %02d:%02d"), T / 60, T % 60), X, Y, Pale, Small, 1.1f * S, 2);
	}

	// Messaggi.
	if (G->MessageTime > 0.f && G->Phase == ECSPhase::Playing)
	{
		const float A = FMath::Clamp(G->MessageTime, 0.f, 1.f);
		Txt(G->Message, ScreenW * 0.5f, ScreenH * 0.2f, FLinearColor(Gold.R, Gold.G, Gold.B, A), Med, 1.4f * S, 1);
	}
	if (G->LootReportTime > 0.f && !G->LootReport.IsEmpty())
	{
		const float A = FMath::Clamp(G->LootReportTime, 0.f, 1.f);
		Txt(G->LootReport, ScreenW * 0.5f, ScreenH * 0.2f + 50.f * S, FLinearColor(Cyan.R, Cyan.G, Cyan.B, A), Small, 1.2f * S, 1);
	}

	// Comandi all'inizio.
	if (G->Phase == ECSPhase::Playing && G->PlayTime < 16.f && !UGameplayStatics::IsGamePaused(this) && !G->IsBoarding())
	{
		const float A = FMath::Clamp(16.f - G->PlayTime, 0.f, 1.f);
		const float X = ScreenW * 0.5f;
		float Y = ScreenH * 0.62f;
		Txt(TEXT("CORSARI DELLE STELLE"), X, Y, FLinearColor(Gold.R, Gold.G, Gold.B, A), Big, 2.2f * S, 1);
		Y += 70.f * S;
		const TCHAR* Lines[] = {
			TEXT("W / S  vele     A / D  timone     SHIFT  vento solare (turbo)"),
			TEXT("SPAZIO o click  cannone di prua     Q / E  bordata sinistra / destra"),
			TEXT("V  visuale dal timone     F  arrembaggio (vicino a una nave pirata)     I  inventario e stiva"),
			TEXT("A piedi: WASD + mouse, click attacca, 1 sciabola, 2 pistola, H medikit     ESC pausa"),
		};
		for (const TCHAR* L : Lines)
		{
			Txt(L, X, Y, FLinearColor(Pale.R, Pale.G, Pale.B, A), Small, 1.15f * S, 1);
			Y += 28.f * S;
		}
	}

	if (G->bShowInventory)
	{
		DrawInventory(G, P);
	}

	// Pausa / fine partita.
	if (UGameplayStatics::IsGamePaused(this))
	{
		Overlay({ TEXT("PAUSA"), TEXT("ESC  riprendi"), TEXT("R  ricomincia"), TEXT("X  esci dal gioco") }, Gold, 1.f);
	}
	else if (G->Phase == ECSPhase::Won)
	{
		Overlay({ TEXT("TESORO TROVATO!"),
			TEXT("Hai raggiunto Aurelia, il pianeta perduto dei corsari."),
			FString::Printf(TEXT("Punti: %d     Stiva: %d dobloni     Pirati affondati: %d"), G->Score, P->Inv.HoldValue(), G->PiratesSunk),
			TEXT("R  nuova avventura      ESC  esci") }, Gold, 1.f);
	}
	else if (G->Phase == ECSPhase::Lost)
	{
		Overlay({ TEXT("NAUFRAGIO"),
			G->EndReason,
			FString::Printf(TEXT("Frammenti: %d / %d     Punti: %d     Stiva: %d dobloni"), G->FragmentsFound, G->FragmentsTotal, G->Score, P->Inv.HoldValue()),
			TEXT("R  riprova      ESC  esci") }, Red, 1.f);
	}
}
