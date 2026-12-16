#include "CSHUD.h"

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
	const bool bPlaying = G->Phase == ECSPhase::Playing && !P->bDead;

	// Colpo subito: bordo rosso.
	if (P->HitFlash > 0.f)
	{
		const float A = P->HitFlash / 0.3f * 0.35f;
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, ScreenW, 30.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, ScreenH - 30.f * S, ScreenW, 30.f * S);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), 0.f, 0.f, 30.f * S, ScreenH);
		DrawRect(FLinearColor(1.f, 0.f, 0.f, A), ScreenW - 30.f * S, 0.f, 30.f * S, ScreenH);
	}

	if (bPlaying)
	{
		// Mirino del cannone di prua.
		Marker(P->GetActorLocation() + P->GetActorForwardVector() * 4000.f, FLinearColor(1.f, 1.f, 1.f, 0.6f), FString(), 8.f * S, false);

		// Pirati vicini con barra della vita.
		for (ACSPirateShip* Pi : G->Pirates)
		{
			if (!IsValid(Pi) || Pi->bDead) continue;
			const float Dist = FVector::Dist(Pi->GetActorLocation(), P->GetActorLocation());
			if (Dist > 15000.f) continue;
			APlayerController* PC = GetOwningPlayerController();
			FVector CamLoc; FRotator CamRot;
			PC->GetPlayerViewPoint(CamLoc, CamRot);
			if (FVector::DotProduct(Pi->GetActorLocation() - CamLoc, CamRot.Vector()) < 0.f) continue;
			const FVector Scr = Project(Pi->GetActorLocation() + FVector(0.f, 0.f, 500.f));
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
	}

	// Pannello in alto a sinistra: stato della nave.
	{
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
		Txt(FString::Printf(TEXT("VELOCITA'  %d nodi%s"), FMath::RoundToInt(FMath::Abs(P->Speed) / 20.f), P->bBoosting ? TEXT("   TURBO!") : TEXT("")),
			X, Y, P->bBoosting ? Gold : Pale, Small, 1.0f * S);
		Y += 28.f * S;
		Txt(TEXT("BORDATA SX"), X, Y, Pale, Small, 1.0f * S);
		Bar(X + 110.f * S, Y + 3.f * S, 120.f * S, 10.f * S, P->GetLeftReload(), FLinearColor(1.f, 0.55f, 0.2f));
		Txt(TEXT("DX"), X + 245.f * S, Y, Pale, Small, 1.0f * S);
		Bar(X + 275.f * S, Y + 3.f * S, 95.f * S, 10.f * S, P->GetRightReload(), FLinearColor(1.f, 0.55f, 0.2f));
	}

	// In alto a destra: punteggio.
	{
		const float X = ScreenW - 30.f * S;
		float Y = 28.f * S;
		Txt(FString::Printf(TEXT("CARTA ASTRALE  %d / %d"), G->FragmentsFound, G->FragmentsTotal), X, Y, Cyan, Med, 1.2f * S, 2);
		Y += 40.f * S;
		Txt(FString::Printf(TEXT("BOTTINO  %d"), G->Score), X, Y, Gold, Small, 1.1f * S, 2);
		Y += 26.f * S;
		Txt(FString::Printf(TEXT("PIRATI AFFONDATI  %d"), G->PiratesSunk), X, Y, Pale, Small, 1.1f * S, 2);
		Y += 26.f * S;
		const int32 T = FMath::FloorToInt(G->Phase == ECSPhase::Playing ? G->PlayTime : G->EndTime);
		Txt(FString::Printf(TEXT("TEMPO  %02d:%02d"), T / 60, T % 60), X, Y, Pale, Small, 1.1f * S, 2);
	}

	Radar(G, P);

	// Messaggio centrale.
	if (G->MessageTime > 0.f && G->Phase == ECSPhase::Playing)
	{
		const float A = FMath::Clamp(G->MessageTime, 0.f, 1.f);
		Txt(G->Message, ScreenW * 0.5f, ScreenH * 0.2f, FLinearColor(Gold.R, Gold.G, Gold.B, A), Med, 1.4f * S, 1);
	}

	// Comandi all'inizio.
	if (G->Phase == ECSPhase::Playing && G->PlayTime < 14.f && !UGameplayStatics::IsGamePaused(this))
	{
		const float A = FMath::Clamp(14.f - G->PlayTime, 0.f, 1.f);
		const float X = ScreenW * 0.5f;
		float Y = ScreenH * 0.66f;
		Txt(TEXT("CORSARI DELLE STELLE"), X, Y, FLinearColor(Gold.R, Gold.G, Gold.B, A), Big, 2.2f * S, 1);
		Y += 70.f * S;
		const TCHAR* Lines[] = {
			TEXT("W / S  vele (piu' o meno spinta)     A / D  timone"),
			TEXT("SPAZIO o click  cannone di prua     Q / E  bordata sinistra / destra"),
			TEXT("SHIFT  vento solare (turbo)     tasto destro  guarda di lato     ESC  pausa"),
		};
		for (const TCHAR* L : Lines)
		{
			Txt(L, X, Y, FLinearColor(Pale.R, Pale.G, Pale.B, A), Small, 1.15f * S, 1);
			Y += 28.f * S;
		}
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
			FString::Printf(TEXT("Bottino finale: %d     Pirati affondati: %d"), G->Score, G->PiratesSunk),
			TEXT("R  nuova avventura      ESC  esci") }, Gold, 1.f);
	}
	else if (G->Phase == ECSPhase::Lost)
	{
		Overlay({ TEXT("NAUFRAGIO"),
			TEXT("La Cometa Errante si e' persa tra le stelle."),
			FString::Printf(TEXT("Frammenti: %d / %d     Bottino: %d"), G->FragmentsFound, G->FragmentsTotal, G->Score),
			TEXT("R  riprova      ESC  esci") }, Red, 1.f);
	}
}
