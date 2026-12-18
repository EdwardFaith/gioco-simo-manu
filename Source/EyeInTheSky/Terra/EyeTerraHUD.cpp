// EYE IN THE SKY - TERRA: l'HUD e i menu (disegnati a mano sul Canvas).
//
// In gioco: bussola (nemici, obiettivo, letto, cantiere, relitto), vita /
// fame / sete, l'ora, il bioma, l'arma, il potere, le parole del ragno e
// l'obiettivo, il segnalino a schermo, cosa puoi usare (F), l'Occhio che
// vede attraverso i muri, il mirino del fucile di precisione, il bagliore.
// Menu (mouse): lo zaino del ragno (ZAINO / FABBRICA / POTERI / COSTRUISCI),
// il mercante (compra / vendi), la mappa dei luoghi conosciuti.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeMissions.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeFriend.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Space/EyeSpaceHazards.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeWingShip.h"
#include "Camera/PlayerCameraManager.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeTerraGen.h"

using namespace EyeTerra;

namespace
{
	const FLinearColor CBone(0.86f, 0.82f, 0.72f);
	const FLinearColor CBlood(0.75f, 0.05f, 0.03f);
	const FLinearColor CDim(0.55f, 0.5f, 0.42f, 0.8f);
	const FLinearColor CGold(1.f, 0.78f, 0.25f);
	const FLinearColor CSpiderRed(1.f, 0.3f, 0.2f);
	const FLinearColor CPanel(0.03f, 0.025f, 0.02f, 0.88f);
	const FLinearColor CWater(0.3f, 0.65f, 1.f);
	const FLinearColor CFood(0.95f, 0.6f, 0.2f);

	FLinearColor PlaceColor(EPlace T)
	{
		switch (T)
		{
		case EPlace::BanditOutpost: return FLinearColor(1.f, 0.55f, 0.15f);
		case EPlace::BanditFort: return FLinearColor(1.f, 0.15f, 0.1f);
		case EPlace::CivilOutpost: return FLinearColor(0.35f, 1.f, 0.4f);
		case EPlace::CelestialBase: return FLinearColor(0.85f, 0.9f, 1.f);
		case EPlace::Supermarket: return FLinearColor(1.f, 0.9f, 0.3f);
		case EPlace::Metro: return FLinearColor(0.4f, 0.7f, 1.f);
		case EPlace::Bunker: return FLinearColor(0.3f, 1.f, 0.75f);
		case EPlace::Skyscraper: return FLinearColor(0.75f, 0.72f, 0.65f);
		case EPlace::Monolith: return FLinearColor(0.75f, 0.2f, 1.f);
		case EPlace::Front: return FLinearColor(0.95f, 0.35f, 0.2f);
		default: return FLinearColor::White;
		}
	}

	FLinearColor BiomeColor(EBiome B)
	{
		switch (B)
		{
		case EBiome::City: return FLinearColor(0.32f, 0.3f, 0.28f);
		case EBiome::EyeForest: return FLinearColor(0.16f, 0.22f, 0.1f);
		case EBiome::Fungal: return FLinearColor(0.3f, 0.16f, 0.3f);
		case EBiome::Crater: return FLinearColor(0.25f, 0.18f, 0.12f);
		case EBiome::Ashlands: return FLinearColor(0.28f, 0.26f, 0.2f);
		case EBiome::Mountains: return FLinearColor(0.38f, 0.36f, 0.34f);
		case EBiome::Shore: return FLinearColor(0.45f, 0.4f, 0.28f);
		case EBiome::FleshSwamp: return FLinearColor(0.35f, 0.12f, 0.12f);
		case EBiome::GlassDesert: return FLinearColor(0.5f, 0.48f, 0.4f);
		case EBiome::Winter: return FLinearColor(0.6f, 0.63f, 0.68f);
		case EBiome::Sea: return FLinearColor(0.05f, 0.11f, 0.18f);
		case EBiome::Industrial: return FLinearColor(0.42f, 0.33f, 0.12f);
		default: return FLinearColor(0.2f, 0.2f, 0.2f);
		}
	}

	const TCHAR* PlaceLetter(EPlace T)
	{
		switch (T)
		{
		case EPlace::BanditOutpost: return TEXT("B");
		case EPlace::BanditFort: return TEXT("X");
		case EPlace::CivilOutpost: return TEXT("S");
		case EPlace::CelestialBase: return TEXT("+");
		case EPlace::Supermarket: return TEXT("$");
		case EPlace::Metro: return TEXT("M");
		case EPlace::Bunker: return TEXT("H");
		case EPlace::Skyscraper: return TEXT("T");
		case EPlace::Monolith: return TEXT("O");
		case EPlace::Front: return TEXT("F");
		default: return TEXT("?");
		}
	}
}

// ======================================================================
// Strumenti
// ======================================================================
void AEyeTerraHUD::Text(const FString& S, float X, float Y, const FLinearColor& C, float Scale, bool bCenter)
{
	UFont* Font = GEngine->GetLargeFont();
	Scale *= 1.6f;
	float W = 0.f, H = 0.f;
	if (bCenter)
	{
		GetTextSize(S, W, H, Font, Scale);
		X -= W * 0.5f;
	}
	DrawText(S, FLinearColor(0.f, 0.f, 0.f, C.A * 0.8f), X + 2.f * Scale, Y + 2.f * Scale, Font, Scale);
	DrawText(S, C, X, Y, Font, Scale);
}

float AEyeTerraHUD::TextWidth(const FString& S, float Scale)
{
	float W = 0.f, H = 0.f;
	GetTextSize(S, W, H, GEngine->GetLargeFont(), Scale * 1.6f);
	return W;
}

bool AEyeTerraHUD::Button(float X, float Y, float W, float H, const FString& Label, bool bEnabled, const FLinearColor& Accent)
{
	const bool bHover = MouseX >= X && MouseX <= X + W && MouseY >= Y && MouseY <= Y + H;
	const FLinearColor Bg = !bEnabled ? FLinearColor(0.08f, 0.07f, 0.06f, 0.9f) : (bHover ? Accent * FLinearColor(0.55f, 0.55f, 0.55f, 1.f) : FLinearColor(0.14f, 0.11f, 0.09f, 0.95f));
	DrawRect(Bg, X, Y, W, H);
	DrawRect(bEnabled ? Accent : CDim * FLinearColor(1, 1, 1, 0.4f), X, Y + H - 2.f * U, W, 2.f * U);
	Text(Label, X + W * 0.5f, Y + H * 0.5f - 11.f * U, bEnabled ? (bHover ? FLinearColor::White : CBone) : CDim, 0.62f * U, true);
	return bEnabled && bHover && bClick;
}

void AEyeTerraHUD::DrawMarker(AEyeSurvivor* P, const FVector& World, const FString& Label, const FLinearColor& C)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FVector Eye = P->GetEye();
	const FVector Fwd = P->GetView().Vector();
	const FVector To = World - Eye;
	float X, Y;
	bool bEdge = false;
	if (FVector::DotProduct(To, Fwd) > 10.f)
	{
		const FVector S = Project(World);
		X = S.X;
		Y = S.Y;
	}
	else
	{
		// dietro: lo metto sul bordo, dalla parte giusta
		const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - P->GetView().Yaw);
		X = Rel > 0.f ? SW : 0.f;
		Y = SH * 0.5f;
		bEdge = true;
	}
	const float M = 50.f * U;
	if (X < M || X > SW - M || Y < M || Y > SH - M) { bEdge = true; }
	X = FMath::Clamp(X, M, SW - M);
	Y = FMath::Clamp(Y, M + 60.f * U, SH - M - 120.f * U);
	const float T = GetWorld()->GetTimeSeconds();
	const float S = (9.f + FMath::Sin(T * 5.f) * 1.5f) * U;
	// un rombo
	DrawLine(X, Y - S, X + S, Y, C, 2.5f);
	DrawLine(X + S, Y, X, Y + S, C, 2.5f);
	DrawLine(X, Y + S, X - S, Y, C, 2.5f);
	DrawLine(X - S, Y, X, Y - S, C, 2.5f);
	DrawRect(C * FLinearColor(1, 1, 1, 0.6f), X - 2.f * U, Y - 2.f * U, 4.f * U, 4.f * U);
	const float Dist = FVector::Dist(World, P->GetActorLocation()) / 100.f;
	const FString D = Dist > 1000.f ? FString::Printf(TEXT("%.1f km"), Dist / 1000.f) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(Dist));
	Text(Label, X, Y - S - 26.f * U, C, 0.55f * U, true);
	Text(D, X, Y + S + 2.f * U, C * FLinearColor(1, 1, 1, 0.75f), 0.5f * U, true);
	(void)bEdge;
}

// ======================================================================
void AEyeTerraHUD::DrawHUD()
{
	Super::DrawHUD();
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetOwningPawn());
	if (!P || !Canvas)
	{
		return;
	}
	U = Canvas->ClipY / 1080.f;
	bClick = false;
	if (PlayerOwner)
	{
		PlayerOwner->GetMousePosition(MouseX, MouseY);
		bClick = PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}
	DrawGame(P);
	if (!P->IsReady() || P->IsDead())
	{
		return;
	}
	switch (P->GetMenu())
	{
	case EEyeMenu::Spider: DrawSpiderMenu(P); break;
	case EEyeMenu::Trade: DrawTradeMenu(P); break;
	case EEyeMenu::Map: DrawMap(P); break;
	case EEyeMenu::Phone: DrawPhone(P); break;
	default: break;
	}
}

void AEyeTerraHUD::DrawGame(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float T = GetWorld()->GetTimeSeconds();

	if (!P->IsReady())
	{
		DrawRect(FLinearColor::Black, 0, 0, SW, SH);
		Text(TEXT("LA TERRA SI RICORDA DI TE..."), SW * 0.5f, SH * 0.45f, CBone, 1.4f * U, true);
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			Text(FString::Printf(TEXT("%d colonne"), W->GetColumnCount()), SW * 0.5f, SH * 0.52f, CDim, 0.8f * U, true);
		}
		return;
	}
	const bool bMenu = P->IsInMenu();
	AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this);
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);

	// Il mirino del fucile di precisione: il mondo in un cerchio
	const FEyeGun& G = P->GetGun();
	const bool bScoped = G.bScope && P->GetAimAlpha() > 0.85f && !bMenu;
	if (bScoped)
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f, R = SH * 0.44f;
		const int32 Bands = 90;
		for (int32 i = 0; i < Bands; ++i)
		{
			const float Y0 = CY - R + (2.f * R) * i / Bands;
			const float Yc = Y0 + R / Bands - CY;
			const float Half = FMath::Sqrt(FMath::Max(0.f, R * R - Yc * Yc));
			DrawRect(FLinearColor::Black, 0, Y0, CX - Half, 2.f * R / Bands + 1.f);
			DrawRect(FLinearColor::Black, CX + Half, Y0, SW - (CX + Half), 2.f * R / Bands + 1.f);
		}
		DrawRect(FLinearColor::Black, 0, 0, SW, CY - R);
		DrawRect(FLinearColor::Black, 0, CY + R, SW, SH - (CY + R));
		DrawLine(CX - R, CY, CX + R, CY, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		DrawLine(CX, CY - R, CX, CY + R, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		for (int32 k = 1; k <= 4; ++k)
		{
			DrawLine(CX - 8.f * U, CY + k * 30.f * U, CX + 8.f * U, CY + k * 30.f * U, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		}
		DrawRect(FLinearColor(1.f, 0.1f, 0.05f), CX - 2.f, CY - 2.f, 4.f, 4.f);
	}

	// Il bagliore dell'Occhio (lo hai fissato)
	if (P->GetGlare() > 0.01f)
	{
		DrawRect(FLinearColor(1.f, 0.95f, 0.8f, FMath::Clamp(P->GetGlare(), 0.f, 0.95f)), 0, 0, SW, SH);
	}
	// Danno: rosso
	if (P->GetDamageFlash() > 0.f)
	{
		DrawRect(FLinearColor(0.5f, 0.f, 0.f, P->GetDamageFlash() * 0.35f), 0, 0, SW, SH);
	}
	if (P->GetHealth() < 35.f && !P->IsDead())
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(T * 7.f);
		DrawRect(FLinearColor(0.3f, 0.f, 0.f, 0.12f + Pulse * 0.1f), 0, 0, SW, SH);
	}
	// Fame / sete gravi: i bordi si scuriscono
	if ((P->GetHunger() < 10.f || P->GetThirst() < 10.f) && !P->IsDead())
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.18f + 0.06f * FMath::Sin(T * 2.f)), 0, 0, SW, SH);
	}

	if (P->IsDead())
	{
		const float A = FMath::Clamp(Fade, 0.f, 1.f);
		Fade += GetWorld()->GetDeltaSeconds() * 0.4f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, A * 0.7f), 0, 0, SW, SH);
		Text(TEXT("SEI MORTO"), SW * 0.5f, SH * 0.38f, CBlood, 3.f * U, true);
		FVector Bed;
		const bool bBed = Base && Base->GetBed(Bed);
		Text(bBed ? TEXT("TI RISVEGLI NEL TUO LETTO") : TEXT("TI RISVEGLI DOVE SEI NATO"), SW * 0.5f, SH * 0.5f, CBone * FLinearColor(1, 1, 1, A), 1.2f * U, true);
		Text(TEXT("META' DELLO ZAINO E' PERSA"), SW * 0.5f, SH * 0.56f, CDim, 0.8f * U, true);
		Text(FString::Printf(TEXT("%d uccisi    %d punti"), P->GetKills(), P->GetScore()), SW * 0.5f, SH * 0.61f, CDim, 0.8f * U, true);
		return;
	}
	Fade = 0.f;

	// L'Occhio: i nemici attraverso i muri
	if (P->GetEyeVision() > 0.f)
	{
		DrawRect(FLinearColor(0.15f, 0.f, 0.05f, 0.12f), 0, 0, SW, SH);
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			AEyeTerraEnemy* E = *It;
			if (E->IsDead()) { continue; }
			const FVector C = E->GetCenter();
			const FVector To = C - P->GetEye();
			if (To.Size() > 9000.f || FVector::DotProduct(To, P->GetView().Vector()) < 0.f) { continue; }
			const FVector S = Project(C);
			const float Sz = FMath::Clamp(9000.f / FMath::Max(To.Size(), 1.f), 0.4f, 6.f) * 14.f * U;
			const FLinearColor Col = E->IsAlly() || E->IsHacked() ? FLinearColor(0.3f, 1.f, 0.4f) : (E->IsHostile() ? FLinearColor(1.f, 0.15f, 0.1f) : FLinearColor(1.f, 0.85f, 0.3f));
			DrawLine(S.X - Sz, S.Y - Sz * 1.6f, S.X + Sz, S.Y - Sz * 1.6f, Col, 2.f);
			DrawLine(S.X + Sz, S.Y - Sz * 1.6f, S.X + Sz, S.Y + Sz * 1.6f, Col, 2.f);
			DrawLine(S.X + Sz, S.Y + Sz * 1.6f, S.X - Sz, S.Y + Sz * 1.6f, Col, 2.f);
			DrawLine(S.X - Sz, S.Y + Sz * 1.6f, S.X - Sz, S.Y - Sz * 1.6f, Col, 2.f);
		}
	}

	if (!bMenu && !bScoped) { DrawScanner(P); }
	// Segnalini a schermo: l'obiettivo del ragno e la cassa che sente
	FVector Wp;
	FString WpLabel;
	const bool bWp = Bot && Bot->GetWaypoint(Wp, WpLabel);
	if (!bMenu && !bScoped)
	{
		if (bWp) { DrawMarker(P, Wp, WpLabel, CGold); }
		// FASE C: la meta del telefono (per un pianeta: il segno nel cielo, dove lo vedi)
		EyePhone::FDest Goal;
		if (EyePhone::Resolve(P, (EyePhone::EKind)P->GetPhoneKind(), P->GetPhoneId(), Goal))
		{
			const FLinearColor GC(0.3f, 1.f, 0.9f);
			if (Goal.bWhere)
			{
				DrawMarker(P, Goal.Where + FVector(0, 0, 150.f), FString::Printf(TEXT("META: %s"), *Goal.Name), GC);
			}
			else if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
			{
				for (const AEyeTerraSpace::FPlanetMark& Mk : Sp->GetPlanetMarks())
				{
					if (Mk.Index == Goal.Id && PlayerOwner && PlayerOwner->PlayerCameraManager)
					{
						DrawMarker(P, PlayerOwner->PlayerCameraManager->GetCameraLocation() + Mk.Dir * 200000.f, FString::Printf(TEXT("META: %s - %s"), *Goal.Name, AEyeTerraSpace::InOrbit(this) ? TEXT("TIENI J IN PLANCIA") : TEXT("SALI IN ORBITA (2,5 KM)")), GC);
					}
				}
			}
		}
		// RETE: il nome sopra gli altri giocatori (rosso se morti)
		for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
		{
			// solo gli alleati della tua fazione hanno il segno (gli altri li riconosci dal corpo)
			if (*It == P || !It->IsRemoteCopy() || It->GetFaction() != P->GetFaction()) { continue; }
			DrawMarker(P, It->GetNameAnchor(), EyeNet::NameOf(*It), It->IsDead() ? FLinearColor(1.f, 0.3f, 0.25f) : EyeFaction::Color(P->GetFaction()));
		}
		FVector Crate;
		if (Bot && Bot->GetCrateHint(Crate) && (!bWp || FVector::Dist(Crate, Wp) > 300.f) && FVector::Dist(Crate, P->GetActorLocation()) < 2500.f)
		{
			DrawMarker(P, Crate, TEXT("CASSA"), FLinearColor(0.8f, 0.55f, 0.3f, 0.85f));
		}
	}

	// La ruota delle armi (tenendo la rotella del mouse o Y): otto spicchi intorno al mirino
	if (P->IsWheelOpen() && !bMenu)
	{
		const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f, R = 230.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		for (int32 g = 0; g < AEyeSurvivor::NumGuns; ++g)
		{
			const float A = FMath::DegreesToRadians(g * 45.f);
			const float X = CX + FMath::Sin(A) * R, Y = CY - FMath::Cos(A) * R;
			const bool bPick = P->GetWheelPick() == g;
			const bool bOwned = P->GetGunAt(g).bOwned;
			const float W = 250.f * U, H = 64.f * U;
			DrawRect(bPick ? FLinearColor(0.45f, 0.06f, 0.04f, 0.92f) : FLinearColor(0.06f, 0.05f, 0.045f, 0.85f), X - W * 0.5f, Y - H * 0.5f, W, H);
			if (g == P->GetGunIndex()) { DrawRect(FLinearColor(0.9f, 0.75f, 0.4f, 0.9f), X - W * 0.5f, Y + H * 0.5f - 4.f * U, W, 4.f * U); }
			Text(FString::Printf(TEXT("%d  %s"), g + 1, *P->GetGunAt(g).Name), X, Y - 22.f * U, bOwned ? (bPick ? FLinearColor::White : CBone) : CDim, 0.55f * U, true);
			const FEyeGun& WG = P->GetGunAt(g);
			int32 FamI = 1, FamN = 1;
			P->GetFamilyInfo(g, FamI, FamN);
			const FString Ammo = WG.bMelee ? FString(TEXT("MISCHIA")) : FString::Printf(TEXT("%d / %d"), WG.Ammo, WG.Reserve);
			Text(FamN > 1 ? FString::Printf(TEXT("%s   MODELLO %d/%d"), *Ammo, FamI, FamN) : Ammo, X, Y + 4.f * U, bPick && FamN > 1 ? CGold : CDim, 0.45f * U, true);
		}
		Text(TEXT("MUOVI IL MOUSE E LASCIA"), CX, CY - 10.f * U, CDim, 0.5f * U, true);
		Text(TEXT("CLIC SINISTRO / DESTRO: CAMBIA MODELLO DELLA FAMIGLIA"), CX, CY + 16.f * U, CGold, 0.45f * U, true);
	}

	// Bussola in alto
	{
		const float CX = SW * 0.5f, CY = 34.f * U, HalfW = 340.f * U;
		const float Yaw = P->GetView().Yaw;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), CX - HalfW, CY - 4.f * U, HalfW * 2.f, 30.f * U);
		static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SO"), TEXT("O"), TEXT("NO") };
		for (int32 i = 0; i < 72; ++i)
		{
			const float A = i * 5.f;
			const float Rel = FRotator::NormalizeAxis(A - Yaw);
			if (FMath::Abs(Rel) > 60.f) { continue; }
			const float X = CX + Rel / 60.f * HalfW;
			if (i % 9 == 0)
			{
				Text(Names[i / 9], X, CY - 2.f * U, CBone, 0.7f * U, true);
			}
			else
			{
				DrawRect(CDim, X - 1.f, CY + (i % 3 == 0 ? 8.f : 14.f) * U, 2.f, (i % 3 == 0 ? 12.f : 6.f) * U);
			}
		}
		auto Pin = [&](const FVector& World, const TCHAR* Sym, const FLinearColor& C)
		{
			const FVector To = World - P->GetActorLocation();
			const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw);
			const float X = CX + FMath::Clamp(Rel / 60.f, -1.f, 1.f) * HalfW;
			Text(Sym, X, CY + 16.f * U, C, 0.7f * U, true);
		};
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !It->IsHostile() || !It->IsAlerted()) { continue; }
			const FVector To = It->GetActorLocation() - P->GetActorLocation();
			if (To.Size() > 9000.f) { continue; }
			const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw);
			const float X = CX + FMath::Clamp(Rel / 60.f, -1.f, 1.f) * HalfW;
			DrawRect(CBlood, X - 3.f * U, CY + 22.f * U, 6.f * U, 6.f * U);
		}
		if (D && !D->IsWreckLooted() && D->IsShipFound()) { Pin(D->GetShipLocation(), TEXT("^"), FLinearColor(0.4f, 0.8f, 1.f)); }
		FVector Bed, Yard;
		if (Base && Base->GetBed(Bed)) { Pin(Bed, TEXT("L"), CBone); }
		if (Base && Base->GetObjectLocation(EyeItems::B_Shipyard, Yard)) { Pin(Yard, TEXT("N"), FLinearColor(0.4f, 1.f, 0.5f)); }
		if (bWp) { Pin(Wp, TEXT("V"), CGold); }
	}

	// L'ora e il bioma (in alto a destra della bussola)
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this))
	{
		Text(FString::Printf(TEXT("%s  %s"), *Sky->GetClock(), Sky->GetHourName()), SW * 0.5f + 360.f * U, 30.f * U, CDim, 0.6f * U);
	}

	// L'obiettivo del ragno (in alto a sinistra)
	if (Bot && !Bot->GetObjective().IsEmpty() && !bMenu)
	{
		const FString& Obj = Bot->GetObjective();
		const float X = 30.f * U, Y = 24.f * U;
		const float W = FMath::Max(260.f * U, TextWidth(Obj, 0.6f * U) + 30.f * U);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X, Y, W, 62.f * U);
		DrawRect(CSpiderRed, X, Y, 4.f * U, 62.f * U);
		Text(TEXT("OBIETTIVO"), X + 14.f * U, Y + 6.f * U, CSpiderRed, 0.5f * U);
		Text(Obj, X + 14.f * U, Y + 28.f * U, CBone, 0.6f * U);
	}

	// L'inizio guidato e le missioni della fazione (sotto l'obiettivo del ragno)
	{
		FString MTitle, MLine;
		float MProg = -1.f;
		if (!bMenu && EyeMissions::GetPanel(MTitle, MLine, MProg))
		{
			const bool bBot = Bot && !Bot->GetObjective().IsEmpty();
			const float X = 30.f * U, Y = (bBot ? 94.f : 24.f) * U;
			const float W = FMath::Max(300.f * U, TextWidth(MLine, 0.55f * U) + 30.f * U);
			const FLinearColor CM(0.95f, 0.75f, 0.25f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), X, Y, W, 62.f * U);
			DrawRect(CM, X, Y, 4.f * U, 62.f * U);
			Text(MTitle, X + 14.f * U, Y + 6.f * U, CM, 0.5f * U);
			Text(MLine, X + 14.f * U, Y + 28.f * U, CBone, 0.55f * U);
			if (MProg >= 0.f)
			{
				DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X + 14.f * U, Y + 52.f * U, W - 28.f * U, 4.f * U);
				DrawRect(CM, X + 14.f * U, Y + 52.f * U, (W - 28.f * U) * MProg, 4.f * U);
			}
		}
	}

	// Le parole del ragno (sottotitolo)
	if (Bot && Bot->GetLineAlpha() > 0.f && !Bot->GetLine().IsEmpty())
	{
		const float A = Bot->GetLineAlpha();
		const FString& L = Bot->GetLine();
		const float Y = SH - 220.f * U;
		const float W = TextWidth(L, 0.75f * U) + 160.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f * A), SW * 0.5f - W * 0.5f, Y - 8.f * U, W, 44.f * U);
		const float NameW = TextWidth(TEXT("RAGNO:  "), 0.75f * U);
		const float TotalW = NameW + TextWidth(L, 0.75f * U);
		Text(TEXT("RAGNO:"), SW * 0.5f - TotalW * 0.5f, Y, CSpiderRed * FLinearColor(1, 1, 1, A), 0.75f * U);
		Text(L, SW * 0.5f - TotalW * 0.5f + NameW, Y, CBone * FLinearColor(1, 1, 1, A), 0.75f * U);
	}

	// Vita, fame, sete (in basso a sinistra)
	{
		const float X = 40.f * U, Y = SH - 110.f * U, W = 300.f * U, H = 16.f * U;
		const float HP = FMath::Clamp(P->GetHealth() / 100.f, 0.f, 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 3.f, Y - 3.f, W + 6.f, H + 6.f);
		DrawRect(HP < 0.35f ? CBlood : CBone, X, Y, W * HP, H);
		Text(FString::Printf(TEXT("%d"), FMath::CeilToInt(P->GetHealth())), X, Y - 36.f * U, HP < 0.35f ? CBlood : CBone, 1.1f * U);
		if (P->HasUpgrade(EyeItems::R_Armor)) { Text(TEXT("CORAZZA"), X + 70.f * U, Y - 24.f * U, CDim, 0.5f * U); }
		auto Bar = [&](float Yb, float V, const FLinearColor& C, const TCHAR* Label, int32 Have)
		{
			const float F = FMath::Clamp(V / 100.f, 0.f, 1.f);
			const bool bLow = F < 0.25f;
			const float Blink = bLow ? 0.6f + 0.4f * FMath::Sin(T * 6.f) : 1.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X - 2.f, Yb - 2.f, 200.f * U + 4.f, 9.f * U + 4.f);
			DrawRect(C * FLinearColor(Blink, Blink, Blink, 1.f), X, Yb, 200.f * U * F, 9.f * U);
			Text(FString::Printf(TEXT("%s  (%d)"), Label, Have), X + 210.f * U, Yb - 6.f * U, bLow ? CBlood : CDim, 0.45f * U);
		};
		const EyeItems::FInventory& Inv = P->GetInv();
		Bar(Y + 28.f * U, P->GetHunger(), CFood, TEXT("FAME  Z"), Inv.Get(EyeItems::Food));
		Bar(Y + 46.f * U, P->GetThirst(), CWater, TEXT("SETE  X"), Inv.Get(EyeItems::Water));
		if (D && AEyeTerraSpace::AltitudeOf(this, P->GetActorLocation()) < 150000.f) { Text(BiomeName(D->GetBiome()), X, Y + 64.f * U, CDim, 0.55f * U); }   // fuori dall'atmosfera niente nomi
		Text(FString::Printf(TEXT("SIRINGHE %d [H]    DENTI %d    ZAINO %d/%d kg"), Inv.Get(EyeItems::Medkit), Inv.Get(EyeItems::Teeth), FMath::RoundToInt(Inv.Weight()), FMath::RoundToInt(Inv.Capacity)), X, Y - 64.f * U, CDim, 0.5f * U);
	}

	// Arma e potere (in basso a destra; al volante le armi sono in tasca)
	if (!P->GetDriving())
	{
		const float X = SW - 330.f * U, Y = SH - 120.f * U;
		Text(G.Name.ToUpper(), X, Y, CDim, 0.7f * U);
		if (G.bMelee)
		{
			Text(TEXT("PICCONE"), X, Y + 30.f * U, CBone, 1.3f * U);
		}
		else
		{
			Text(FString::Printf(TEXT("%d"), G.Ammo), X, Y + 22.f * U, G.Ammo == 0 ? CBlood : CBone, 2.2f * U);
			Text(FString::Printf(TEXT("/ %d"), G.Reserve), X + 110.f * U, Y + 52.f * U, CDim, 1.f * U);
		}
		Text(FString::Printf(TEXT("GRANATE %d"), P->GetGrenades()), X + 190.f * U, Y + 56.f * U, CDim, 0.6f * U);
		if (P->IsReloading())
		{
			Text(TEXT("RICARICA"), SW * 0.5f, SH * 0.58f, CBone, 0.8f * U, true);
		}
		else if (G.Ammo == 0 && !G.bMelee && !bMenu)
		{
			Text(TEXT("[R] RICARICA"), SW * 0.5f, SH * 0.58f, CBlood, 0.8f * U, true);
		}
		// I POTERI: tutti e quattro, ognuno col suo tasto del tastierino numerico e la sua ricarica
		for (int32 Pw = 0; Pw < EyeItems::P_Num; ++Pw)
		{
			if (!P->OwnsPower(Pw)) { continue; }
			const float Cd = P->GetPowerCooldownOf(Pw);
			const float Max = EyeItems::PowerCooldown(Pw, P->GetPowerLevel()) * 0.5f;
			const float Y2 = Y - (56.f + 34.f * (EyeItems::P_Num - 1 - Pw)) * U;
			const bool bSel = Pw == P->GetPower();
			Text(FString::Printf(TEXT("[NUM %d] %s%s"), Pw + 1, EyeItems::PowerName(Pw), bSel ? TEXT("  <") : TEXT("")), X, Y2, Cd > 0.f ? CDim : FLinearColor(0.7f, 0.85f, 1.f), 0.5f * U);
			DrawRect(FLinearColor(0, 0, 0, 0.5f), X, Y2 + 20.f * U, 200.f * U, 4.f * U);
			DrawRect(FLinearColor(0.6f, 0.8f, 1.f), X, Y2 + 20.f * U, 200.f * U * (1.f - FMath::Clamp(Cd / FMath::Max(Max, 0.1f), 0.f, 1.f)), 4.f * U);
		}
	}

	if (bMenu)
	{
		return;
	}

	// Al volante: tachimetro e comandi; il mirino solo sul carro (il cannone)
	const AEyeVehicle* Veh = P->GetDriving();
	if (Veh)
	{
		const bool bTank = Veh->GetKind() == EEyeVehicleKind::Tank;
		const FString L1 = FString::Printf(TEXT("%s   %d km/h"), Veh->GetKindName(), FMath::RoundToInt(Veh->GetSpeedKmh()));
		const TCHAR* L2 = bTank ? TEXT("W/S AVANTI-INDIETRO  A/D GIRA  CLIC CANNONE  F SCENDI") : TEXT("W/S GAS-FRENO  A/D STERZA  SPAZIO FRENO A MANO  SHIFT SPINGE  F SCENDI");
		Text(L1, SW * 0.5f, SH - 150.f * U, CBone, 0.9f * U, true);
		Text(L2, SW * 0.5f, SH - 125.f * U, CBone * 0.85f, 0.6f * U, true);
		{
			// la vita del veicolo (blindatura): verde, gialla, rossa
			const float H = Veh->GetHealth01();
			const float BW = 260.f * U, BH = 9.f * U, BX = SW * 0.5f - BW * 0.5f, BY = SH - 178.f * U;
			const FLinearColor HC = H > 0.6f ? FLinearColor(0.35f, 0.85f, 0.4f) : (H > 0.3f ? FLinearColor(0.95f, 0.75f, 0.2f) : FLinearColor(0.95f, 0.2f, 0.15f));
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), BX - 2.f, BY - 2.f, BW + 4.f, BH + 4.f);
			DrawRect(HC, BX, BY, BW * H, BH);
			Text(bTank ? TEXT("CORAZZA") : TEXT("CARROZZERIA"), SW * 0.5f, BY - 18.f * U, CBone * 0.8f, 0.55f * U, true);
		}
		if (bTank)
		{
			const float CX = SW * 0.5f, CY = SH * 0.5f;
			const FLinearColor C(1.f, 0.6f, 0.2f, 0.9f);
			DrawLine(CX - 22.f * U, CY, CX - 8.f * U, CY, C, 2.f);
			DrawLine(CX + 8.f * U, CY, CX + 22.f * U, CY, C, 2.f);
			DrawLine(CX, CY + 8.f * U, CX, CY + 22.f * U, C, 2.f);
			for (int32 k = 1; k <= 3; ++k) { DrawLine(CX - 5.f * U, CY + (8.f + k * 10.f) * U, CX + 5.f * U, CY + (8.f + k * 10.f) * U, C, 1.f); }
			const float R = Veh->GetReload01();
			if (R > 0.f) { DrawRect(C, CX - 30.f * U, CY + 50.f * U, 60.f * U * (1.f - R), 4.f * U); }
		}
	}

	// Mirino
	if (!bScoped && !Veh)
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f;
		const FLinearColor C(0.95f, 0.92f, 0.85f, 0.85f);
		if (P->IsBuilding())
		{
			DrawRect(C, CX - 2.f, CY - 2.f, 4.f, 4.f);
		}
		else if (G.bMelee)
		{
			DrawLine(CX - 6.f * U, CY - 6.f * U, CX + 6.f * U, CY + 6.f * U, C, 2.f);
			DrawLine(CX + 6.f * U, CY - 6.f * U, CX - 6.f * U, CY + 6.f * U, C, 2.f);
		}
		else
		{
			const float Gap = (6.f + P->GetSpread() * 7.f) * U;
			const float L = 9.f * U;
			DrawRect(C, CX - 1.f, CY - Gap - L, 2.f, L);
			DrawRect(C, CX - 1.f, CY + Gap, 2.f, L);
			DrawRect(C, CX - Gap - L, CY - 1.f, L, 2.f);
			DrawRect(C, CX + Gap, CY - 1.f, L, 2.f);
		}
	}
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f;
		if (P->GetHitMarker() > 0.f)
		{
			const FLinearColor HC = P->GetHitMarkerKill() ? CBlood : FLinearColor::White;
			const float S = 14.f * U;
			for (int32 i = 0; i < 4; ++i)
			{
				const float SX = (i % 2) ? 1.f : -1.f, SY = (i / 2) ? 1.f : -1.f;
				DrawLine(CX + SX * S * 0.5f, CY + SY * S * 0.5f, CX + SX * S * 1.3f, CY + SY * S * 1.3f, HC, 2.5f);
			}
		}
		if (P->GetExecuteTarget() && !P->IsExecuting())
		{
			Text(TEXT("[F] GIUSTIZIA"), CX, CY + 40.f * U, CBlood, 0.9f * U, true);
		}
		else if (!P->GetUsePrompt().IsEmpty())
		{
			Text(P->GetUsePrompt(), CX, CY + 40.f * U, CBone, 0.75f * U, true);
		}
	}

	// La nave-casa in volo: quota, velocita', autopilota
	if (const AEyeTerraBase* SB = AEyeTerraBase::Get(this); SB && SB->IsFlying())
	{
		const int32 Hull = FMath::RoundToInt(SB->GetShipHull());
		const FString L1 = SB->IsWrecking()
			? FString(TEXT("NAVE-CASA DISTRUTTA: PRECIPITA!"))
			: FString::Printf(TEXT("NAVE-CASA   QUOTA %d m   %d km/h   SCAFO %d%%   MOTORI %d%%   %s"), FMath::RoundToInt(SB->GetShipAltitude() / 100.f), FMath::RoundToInt(SB->GetShipSpeed() * 0.036f), Hull, FMath::RoundToInt(SB->GetEngineHealth() * 100.f), SB->IsLanding() ? TEXT("ATTERRAGGIO") : (SB->IsAutopilot() ? TEXT("AUTOPILOTA") : (SB->IsHyper() ? TEXT("IPERVELOCITA'") : TEXT("MANUALE"))));
		const TCHAR* L2 = SB->IsPiloting() ? TEXT("MOUSE PRUA  A/D VIRATA  W/S VELOCITA'  SHIFT SPINTA  J IPERVELOCITA' (GUARDANDO UN PIANETA: SALTO)  LMB CANNONI  V VISTA  L ATTERRA  F ALZATI") : TEXT("F IN PLANCIA PER GUIDARE   F AI CANNONI SUI FIANCHI   P AUTOPILOTA");
		const FLinearColor C1 = (SB->IsWrecking() || Hull < 25) ? FLinearColor(1.f, 0.15f, 0.1f) : (SB->IsAutopilot() ? CBone : FLinearColor(1.f, 0.55f, 0.2f));
		Text(L1, SW * 0.5f, SH - 150.f * U, C1, 0.8f * U, true);
		Text(L2, SW * 0.5f, SH - 125.f * U, CBone, 0.6f * U, true);
		// l'energia stellare raccolta dalle vele
		const FLinearColor EC(1.f, 0.8f, 0.35f);
		const float BW = 360.f * U, BX = SW * 0.5f - BW * 0.5f, BY = SH - 178.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), BX, BY, BW, 12.f * U);
		DrawRect(SB->GetEnergy() >= 30.f ? EC : CBlood, BX, BY, BW * SB->GetEnergy() / 100.f, 12.f * U);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.6f), BX + BW * 0.3f, BY - 3.f * U, 2.f * U, 18.f * U);   // il segno del salto (30)
		Text(FString::Printf(TEXT("ENERGIA STELLARE %d"), FMath::FloorToInt(SB->GetEnergy())), BX - 12.f * U - TextWidth(TEXT("ENERGIA STELLARE 100"), 0.5f * U), BY - 4.f * U, EC, 0.5f * U);
		// il salto: la carica (J tenuto) e il tunnel
		if (SB->GetWarpCharge() > 0.f || SB->IsWarping())
		{
			// SISTEMA: nel viaggio la barra e' il cammino fatto
			const float C = SB->IsWarping() ? (SB->IsVoyage() ? SB->GetWarpTime() / SB->GetWarpLength() : 1.f) : SB->GetWarpCharge();
			DrawRect(FLinearColor(0.6f, 0.8f, 1.f, 0.9f), SW * 0.5f - 200.f * U, SH * 0.5f + 70.f * U, 400.f * U * C, 6.f * U);
			const FString WarpText = !SB->IsWarping() ? FString(TEXT("CARICA DEL VIAGGIO..."))
				: SB->IsVoyage() ? FString::Printf(TEXT("OLTRE LA LUCE: %s  -  %d s"), *EyeTerra::BodyName(SB->GetWarpTarget()), FMath::CeilToInt(SB->GetWarpLength() - SB->GetWarpTime()))
				: FString::Printf(TEXT("OLTRE LA LUCE: %s"), *EyeTerra::BodyName(SB->GetWarpTarget()));
			Text(WarpText, SW * 0.5f, SH * 0.5f + 84.f * U, FLinearColor(0.7f, 0.85f, 1.f), 0.8f * U, true);
		}
		// i pianeti nel cielo dello spazio: nome, che cosa sono, J su quello che guardi
		if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this); Sp && !SB->IsWarping())
		{
			const APlayerController* PC = GetOwningPlayerController();
			const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
			for (const AEyeTerraSpace::FPlanetMark& M : Sp->GetPlanetMarks())
			{
				const FVector S = Canvas->Project(Cam + M.Dir * AEyeTerraSpace::PlanetDistance);
				if (S.Z <= 0.f) { continue; }
				const EyeTerra::FPlanetInfo& PI2 = EyeTerra::Planet(M.Index);
				const bool bAim = Sp->GetAimedPlanet() == M.Index;
				const FLinearColor C = bAim ? FLinearColor(0.7f, 0.9f, 1.f) : FLinearColor(PI2.Atmo.R, PI2.Atmo.G, PI2.Atmo.B, 0.7f);
				const FString Eta = FString::Printf(TEXT("  VIAGGIO %d s"), FMath::RoundToInt(Sp->VoyageSeconds(EyeTerra::PlanetAtWorld(Cam.X), M.Index)));
					Text(FString::Printf(TEXT("%s  %.0f km%s"), *PI2.Name, (float)(M.Distance / 100000.0), *Eta), S.X, S.Y - 30.f * U, C, (bAim ? 0.8f : 0.55f) * U, true);
				if (bAim)
				{
					Text(PI2.Desc, S.X, S.Y + 4.f * U, CBone, 0.5f * U, true);
					Text(SB->IsPiloting() ? (AEyeTerraSpace::InOrbit(this) ? TEXT("TIENI J: VIAGGIO FRA I PIANETI (30 ENERGIA)") : TEXT("SALI IN ORBITA (2,5 KM) PER IL VIAGGIO")) : TEXT("IN PLANCIA: J PER IL VIAGGIO"), S.X, S.Y + 30.f * U, FLinearColor(0.7f, 0.9f, 1.f), 0.55f * U, true);
				}
			}
			// SISTEMA: l'Occhio puntato
			if (Sp->GetAimedPlanet() == EyeTerra::EyeBody)
			{
				Text(TEXT("L'OCCHIO  -  LA STELLA DEL SISTEMA. AVVICINARSI BRUCIA LA NAVE"), SW * 0.5f, SH * 0.5f - 60.f * U, FLinearColor(1.f, 0.65f, 0.3f), 0.7f * U, true);
			}
		}
		if (SB->IsPiloting())
		{
			// il mirino dei cannoni di prua
			const float CX = SW * 0.5f, CY = SH * 0.5f;
			for (int32 i = 0; i < 4; ++i)
			{
				const float A = i * HALF_PI + PI * 0.25f;
				DrawLine(CX + FMath::Cos(A) * 10.f * U, CY + FMath::Sin(A) * 10.f * U, CX + FMath::Cos(A) * 22.f * U, CY + FMath::Sin(A) * 22.f * U, FLinearColor(1.f, 0.6f, 0.25f, 0.8f), 2.f);
			}
		}
	}
	// la nave in arrivo (K)
	if (const AEyeTerraBase* CB = AEyeTerraBase::Get(this); CB && CB->IsComing() && CB->IsFlying())
	{
		const FVector Sc = Canvas->Project(CB->GetShipCenter());
		if (Sc.Z > 0.f)
		{
			Text(FString::Printf(TEXT("LA NAVE  %d m"), FMath::RoundToInt(FVector::Dist(CB->GetShipCenter(), P->GetActorLocation()) / 100.f)), Sc.X, Sc.Y, FLinearColor(1.f, 0.8f, 0.35f), 0.6f * U, true);
		}
	}
	// L'EDITOR DELLA NAVE: catalogo per categorie a sinistra, la scheda della nave a destra, i tasti in basso
	if (const AEyeTerraBase* EB = AEyeTerraBase::Get(this); EB && EB->IsEditing())
	{
		const FLinearColor CatCol[] = { FLinearColor(0.3f, 1.f, 0.4f), FLinearColor(0.35f, 0.6f, 1.f), FLinearColor(1.f, 0.35f, 0.2f), FLinearColor(1.f, 0.65f, 0.1f), FLinearColor(0.9f, 0.5f, 1.f) };
		const FLinearColor CPanelE(0.015f, 0.02f, 0.03f, 0.86f), CLine(0.35f, 0.5f, 0.6f, 0.6f);
		const int32 Cat = EB->GetEditCategory();
		const FLinearColor Acc = CatCol[FMath::Clamp(Cat, 0, 4)];
		// --- il titolo ---
		DrawRect(CPanelE, SW * 0.5f - 300.f * U, 20.f * U, 600.f * U, 58.f * U);
		DrawRect(Acc, SW * 0.5f - 300.f * U, 68.f * U, 600.f * U, 2.f * U);
		Text(TEXT("CANTIERE  -  EDITOR DELLA NAVE"), SW * 0.5f, 26.f * U, CBone, 0.8f * U, true);
		// --- il catalogo ---
		const float PX = 30.f * U, PW = 470.f * U;
		float Y = SH * 0.2f;
		const int32 NC = AEyeTerraBase::NumEditCategories();
		TArray<FString> Names, Desc;
		TArray<uint8> Blocks;
		EB->GetEditPieces(Cat, Names, Desc, Blocks);
		const float PH = (112.f + Names.Num() * 64.f + 70.f) * U;
		DrawRect(CPanelE, PX, Y, PW, PH);
		DrawRect(Acc, PX, Y, 4.f * U, PH);
		Text(TEXT("CATALOGO"), PX + 18.f * U, Y + 10.f * U, CDim, 0.5f * U);
		// le schede delle categorie (1-5)
		const float TW = (PW - 24.f * U) / NC;
		for (int32 c = 0; c < NC; ++c)
		{
			const float TX = PX + 12.f * U + c * TW;
			const bool bOn = c == Cat;
			DrawRect(bOn ? CatCol[c] * FLinearColor(1, 1, 1, 0.3f) : FLinearColor(1.f, 1.f, 1.f, 0.05f), TX + 2.f * U, Y + 40.f * U, TW - 4.f * U, 52.f * U);
			if (bOn) { DrawRect(CatCol[c], TX + 2.f * U, Y + 90.f * U, TW - 4.f * U, 3.f * U); }
			Text(FString::Printf(TEXT("%d"), c + 1), TX + TW * 0.5f, Y + 43.f * U, bOn ? CatCol[c] : CDim, 0.5f * U, true);
			FString N = AEyeTerraBase::EditCategoryName(c);
			if (N.Len() > 7) { N = N.Left(6) + TEXT("."); }
			Text(N, TX + TW * 0.5f, Y + 66.f * U, bOn ? CBone : CDim, 0.5f * U, true);
		}
		// i pezzi: il colore del blocco, il nome, a cosa serve
		float RY = Y + 108.f * U;
		for (int32 i = 0; i < Names.Num(); ++i)
		{
			const bool bSel = i == EB->GetEditPickInCat();
			if (bSel)
			{
				DrawRect(Acc * FLinearColor(1, 1, 1, 0.18f), PX + 10.f * U, RY, PW - 20.f * U, 58.f * U);
				DrawRect(Acc, PX + 10.f * U, RY, 3.f * U, 58.f * U);
			}
			FLinearColor BC = EyeTerra::Block(Blocks[i]).Color;
			BC.A = 1.f;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), PX + 22.f * U, RY + 8.f * U, 34.f * U, 34.f * U);
			DrawRect(BC.GetClamped() * 1.6f + FLinearColor(0.05f, 0.05f, 0.05f, 0.f), PX + 25.f * U, RY + 11.f * U, 28.f * U, 28.f * U);
			Text(Names[i], PX + 70.f * U, RY + 4.f * U, bSel ? CBone : CBone * FLinearColor(1, 1, 1, 0.7f), 0.66f * U);
			Text(Desc[i], PX + 70.f * U, RY + 32.f * U, bSel ? Acc : CDim, 0.5f * U);
			RY += 64.f * U;
		}
		Text(TEXT("1-5 categoria   ROTELLA / Q-E pezzo"), PX + PW * 0.5f, RY + 18.f * U, CDim, 0.5f * U, true);
		// --- la scheda della nave ---
		const FEyeShipStats St = EB->GetShipStats();
		const float SX = SW - 30.f * U - 400.f * U, SWd = 400.f * U;
		const float SY = SH * 0.2f;
		DrawRect(CPanelE, SX, SY, SWd, 425.f * U);
		DrawRect(CLine, SX, SY, SWd, 2.f * U);
		Text(TEXT("LA TUA NAVE"), SX + 18.f * U, SY + 10.f * U, CDim, 0.5f * U);
		auto Row = [&](int32 R, const TCHAR* Label, const FString& Val, const FLinearColor& C, float Bar)
		{
			const float RY2 = SY + (52.f + R * 54.f) * U;
			Text(Label, SX + 18.f * U, RY2, CBone, 0.56f * U);
			Text(Val, SX + SWd - 18.f * U - TextWidth(Val, 0.56f * U), RY2, C, 0.56f * U);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.07f), SX + 18.f * U, RY2 + 28.f * U, SWd - 36.f * U, 5.f * U);
			DrawRect(C, SX + 18.f * U, RY2 + 28.f * U, (SWd - 36.f * U) * FMath::Clamp(Bar, 0.f, 1.f), 5.f * U);
		};
		Row(0, TEXT("BLOCCHI AGGIUNTI"), FString::FromInt(St.Blocks), CatCol[0], St.Blocks / 300.f);
		Row(1, TEXT("CORAZZA"), FString::Printf(TEXT("%d + %d pesante"), St.Armor, St.HeavyArmor), CatCol[1], (St.Armor + St.HeavyArmor * 2.f) / 120.f);
		Row(2, TEXT("CANNONI"), FString::FromInt(St.Cannons), CatCol[2], St.Cannons / 6.f);
		Row(3, TEXT("TORRETTE LASER"), FString::FromInt(St.Lasers), CatCol[2], St.Lasers / 4.f);
		Row(4, TEXT("PROPULSORI"), FString::FromInt(St.Thrusters), CatCol[3], St.Thrusters / 10.f);
		Row(5, TEXT("VELOCITA'"), FString::Printf(TEXT("+%d%%"), FMath::RoundToInt(St.SpeedBonus * 100.f)), CatCol[3], St.SpeedBonus / 0.6f);
		Text(St.Cannons + St.Lasers > 0 ? TEXT("In plancia LMB: sparano le TUE armi") : TEXT("Senza armi: sparano i cannoni di prua"), SX + SWd * 0.5f, SY + 388.f * U, CDim, 0.46f * U, true);
		// --- i tasti ---
		const float BY = SH - 70.f * U;
		DrawRect(CPanelE, SW * 0.5f - 420.f * U, BY, 840.f * U, 44.f * U);
		Text(TEXT("WASD + SPAZIO/CTRL vola    SHIFT veloce    LMB metti    RMB togli    N esci"), SW * 0.5f, BY + 10.f * U, CBone, 0.56f * U, true);
		// il mirino del cantiere
		DrawRect(Acc, SW * 0.5f - 10.f * U, SH * 0.5f - 1.f * U, 20.f * U, 2.f * U);
		DrawRect(Acc, SW * 0.5f - 1.f * U, SH * 0.5f - 10.f * U, 2.f * U, 20.f * U);
	}
	// la classe: l'abilita' (V) e il jetpack
	{
		const EyeClass::FInfo& CI = EyeClass::Get(P->GetClass());
		const float X = 40.f * U, Y = SH - 205.f * U;
		const float CD = P->GetAbilityCooldown();
		Text(FString::Printf(TEXT("%s   V: %s"), CI.Name, CD > 0.f ? *FString::Printf(TEXT("%.0f s"), CD) : TEXT("PRONTA")), X, Y, CD > 0.f ? CDim : CI.Color, 0.5f * U);
		if (P->GetClass() == EyeClass::LightAssault && P->GetJetFuel() < 0.999f)
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y + 24.f * U, 160.f * U, 6.f * U);
			DrawRect(CI.Color, X, Y + 24.f * U, 160.f * U * P->GetJetFuel(), 6.f * U);
		}
		if (P->IsCloaked()) { DrawRect(FLinearColor(0.2f, 0.5f, 1.f, 0.12f), 0, 0, SW, SH); }
	}

	// Costruzione: cosa stai piazzando
	if (P->IsBuilding())
	{
		const EyeItems::FBlueprint& BP = EyeItems::Blueprint(P->GetBlueprint());
		const bool bHave = P->GetInv().Has(BP.Cost);
		const float Y = 80.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), SW * 0.5f - 300.f * U, Y, 600.f * U, 74.f * U);
		Text(FString::Printf(TEXT("COSTRUISCI: %s"), BP.Name), SW * 0.5f, Y + 6.f * U, FLinearColor(0.4f, 1.f, 0.5f), 0.75f * U, true);
		Text(FString::Printf(TEXT("%s   -   rotella cambia, clic piazza, B esce"), *EyeItems::Describe(BP.Cost)), SW * 0.5f, Y + 40.f * U, bHave ? CBone : CBlood, 0.5f * U, true);
	}

	// Combo e punti
	if (P->GetCombo() > 1 && P->GetComboTime() > 0.f)
	{
		const float Shake = FMath::Sin(T * 40.f) * 2.f * U;
		const float X = SW - 60.f * U, Y = 120.f * U;
		const FString C = FString::Printf(TEXT("COMBO x%d"), P->GetCombo());
		Text(C, X - TextWidth(C, 1.8f * U) + Shake, Y, FLinearColor(1.f, 0.85f, 0.2f), 1.8f * U);
		const FString& Word = P->GetComboWord();
		Text(Word, X - TextWidth(Word, 1.1f * U), Y + 54.f * U, CBlood, 1.1f * U);
		DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.8f), X - 200.f * U, Y + 96.f * U, 200.f * U * FMath::Clamp(P->GetComboTime() / 4.f, 0.f, 1.f), 4.f * U);
	}
	Text(FString::Printf(TEXT("%d"), P->GetScore()), SW - 180.f * U, 60.f * U, CDim, 0.9f * U);
	Text(TEXT("TAB ragno   M mappa   B costruisci"), SW - 30.f * U - TextWidth(TEXT("TAB ragno   M mappa   B costruisci"), 0.45f * U), SH - 30.f * U, CDim * FLinearColor(1, 1, 1, 0.6f), 0.45f * U);

	// Messaggi
	if (P->GetMessageTime() > 0.f && !P->GetMessage().IsEmpty())
	{
		const float A = FMath::Clamp(P->GetMessageTime() * 2.f, 0.f, 1.f);
		if (P->IsMessageBig())
		{
			Text(P->GetMessage(), SW * 0.5f, SH * 0.22f, CBone * FLinearColor(1, 1, 1, A), 2.f * U, true);
		}
		else
		{
			Text(P->GetMessage(), SW * 0.5f, SH * 0.66f, CBone * FLinearColor(1, 1, 1, A), 0.9f * U, true);
		}
	}
}

// ======================================================================
// Lo zaino del ragno
// ======================================================================
void AEyeTerraHUD::DrawSpiderMenu(AEyeSurvivor* P)
{
	using namespace EyeItems;
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0, 0, SW, SH);
	const float PW = 1240.f * U, PH = 820.f * U;
	const float PX = (SW - PW) * 0.5f, PY = (SH - PH) * 0.5f;
	DrawRect(CPanel, PX, PY, PW, PH);
	DrawRect(CSpiderRed, PX, PY, PW, 4.f * U);
	Text(TEXT("IL RAGNO"), PX + 30.f * U, PY + 18.f * U, CSpiderRed, 1.1f * U);
	FInventory& Inv = P->GetInv();
	Text(FString::Printf(TEXT("ZAINO %d / %d kg      DENTI %d"), FMath::RoundToInt(Inv.Weight()), FMath::RoundToInt(Inv.Capacity), Inv.Get(Teeth)), PX + PW - 30.f * U - TextWidth(FString::Printf(TEXT("ZAINO %d / %d kg      DENTI %d"), FMath::RoundToInt(Inv.Weight()), FMath::RoundToInt(Inv.Capacity), Inv.Get(Teeth)), 0.6f * U), PY + 26.f * U, CBone, 0.6f * U);

	static const TCHAR* Tabs[] = { TEXT("ZAINO"), TEXT("FABBRICA"), TEXT("POTERI"), TEXT("COSTRUISCI"), TEXT("ARMADIO"), TEXT("CLASSE"), TEXT("ARSENALE") };
	static_assert(UE_ARRAY_COUNT(Tabs) == EyeTab::Num, "una scheda per ogni EyeTab");
	for (int32 i = 0; i < EyeTab::Num; ++i)
	{
		const float BX = PX + 30.f * U + i * 168.f * U;
		const bool bSel = P->MenuTab == i;
		if (Button(BX, PY + 80.f * U, 160.f * U, 44.f * U, Tabs[i], true, bSel ? CSpiderRed : CDim)) { P->MenuTab = i; }
		if (bSel) { DrawRect(CSpiderRed, BX, PY + 80.f * U, 160.f * U, 3.f * U); }
	}
	const float CX = PX + 30.f * U, CY = PY + 150.f * U;
	Tooltip.Reset();

	switch (P->MenuTab)
	{
	case EyeTab::Pack:
	{
		for (int32 i = 0; i < Num; ++i)
		{
			const EyeItems::FItemInfo& I = Info(i);
			const int32 Col = i % 3, Row = i / 3;
			const float X = CX + Col * 395.f * U, Y = CY + Row * 76.f * U;
			const int32 N = Inv.Get(i);
			DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), X, Y, 380.f * U, 66.f * U);
			DrawRect(I.Color * FLinearColor(1, 1, 1, N ? 1.f : 0.25f), X + 10.f * U, Y + 13.f * U, 40.f * U, 40.f * U);
			Text(I.Name, X + 64.f * U, Y + 8.f * U, N ? CBone : CDim, 0.62f * U);
			Text(FString::Printf(TEXT("x%d     %.1f kg"), N, N * I.Weight), X + 64.f * U, Y + 36.f * U, CDim, 0.5f * U);
		}
		// le armi e i potenziamenti
		float Y = CY + 5 * 76.f * U + 10.f * U;
		FString Guns, Ups;
		for (int32 g = 0; g < AEyeSurvivor::NumGuns; ++g)
		{
			if (P->GetGunAt(g).bOwned) { Guns += P->GetGunAt(g).Name.ToUpper() + TEXT("   "); }
		}
		for (int32 r = R_Backpack; r <= R_Torch; ++r)
		{
			if (P->HasUpgrade(r)) { Ups += FString(Recipe(r).Name) + TEXT("   "); }
		}
		Text(TEXT("ARMI"), CX, Y, CSpiderRed, 0.55f * U);
		Text(Guns, CX + 140.f * U, Y, CBone, 0.55f * U);
		Text(TEXT("POTENZIAMENTI"), CX, Y + 34.f * U, CSpiderRed, 0.55f * U);
		Text(Ups.IsEmpty() ? FString(TEXT("nessuno: FABBRICA")) : Ups, CX + 250.f * U, Y + 34.f * U, Ups.IsEmpty() ? CDim : CBone, 0.55f * U);
		Text(TEXT("Z mangia   X bevi   H siringa   L torcia   1-8 armi   ROTELLA PREMUTA (o Y): RUOTA DELLE ARMI"), CX, Y + 80.f * U, CDim, 0.5f * U);
		break;
	}
	case EyeTab::Craft:
	case EyeTab::Powers:
	{
		TArray<int32> List;
		for (int32 r = 0; r < R_Num; ++r)
		{
			const bool bPower = Recipe(r).Kind == ERecipeKind::Power;
			if (bPower == (P->MenuTab == EyeTab::Powers)) { List.Add(r); }
		}
		const float RowH = P->MenuTab == EyeTab::Powers ? 90.f * U : 47.f * U;
		for (int32 k = 0; k < List.Num(); ++k)
		{
			const int32 r = List[k];
			const FRecipe& Rc = Recipe(r);
			const float Y = CY + k * RowH;
			const FString Why = P->CraftProblem(r);
			const bool bHover = MouseY >= Y && MouseY < Y + RowH - 4.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, RowH - 4.f * U);
			Text(Rc.Name, CX + 14.f * U, Y + 6.f * U, Why.IsEmpty() ? CBone : CDim, 0.6f * U);
			Text(Describe(Rc.Cost), CX + 330.f * U, Y + 8.f * U, Why.IsEmpty() ? CGold : CDim, 0.5f * U);
			if (P->MenuTab == EyeTab::Powers)
			{
				Text(Rc.Desc, CX + 14.f * U, Y + 44.f * U, CDim, 0.48f * U);
			}
			else if (bHover)
			{
				Tooltip = Rc.Desc;
			}
			const float BX = PX + PW - 30.f * U - 180.f * U;
			if (Button(BX, Y + 4.f * U, 170.f * U, 36.f * U, Why.IsEmpty() ? FString(TEXT("FABBRICA")) : Why, Why.IsEmpty(), CSpiderRed))
			{
				P->Craft(r);
			}
			// i poteri gia' tuoi: sceglilo
			if (r >= R_PowerEye && r <= R_PowerHack && P->OwnsPower(r - R_PowerEye))
			{
				const bool bCur = P->GetPower() == r - R_PowerEye;
				if (Button(BX - 180.f * U, Y + 4.f * U, 170.f * U, 36.f * U, bCur ? TEXT("IN USO (Q)") : TEXT("USA CON Q"), !bCur, FLinearColor(0.5f, 0.75f, 1.f)))
				{
					P->SelectPower(r - R_PowerEye);
				}
			}
		}
		if (P->MenuTab == EyeTab::Powers)
		{
			Text(FString::Printf(TEXT("LIVELLO DEI POTERI: %d / 4"), P->GetPowerLevel() + 1), CX, PY + PH - 50.f * U, FLinearColor(0.6f, 0.8f, 1.f), 0.6f * U);
		}
		break;
	}
	case EyeTab::Build:
	{
		// due colonne: a sinistra la casa, a destra (dalla meta' in poi) blocchi e fortificazioni
		const int32 Rows = (B_Num + 1) / 2;
		const float ColW = (PW - 60.f * U - 16.f * U) * 0.5f;
		for (int32 b = 0; b < B_Num; ++b)
		{
			const FBlueprint& BP = Blueprint(b);
			const int32 Col = b / Rows, Row = b % Rows;
			const float X = CX + Col * (ColW + 16.f * U);
			const float Y = CY + Row * 56.f * U;
			const bool bHave = Inv.Has(BP.Cost);
			const bool bHover = MouseY >= Y && MouseY < Y + 52.f * U && MouseX >= X && MouseX < X + ColW;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), X, Y, ColW, 52.f * U);
			if (b >= B_ConcreteBlock) { DrawRect(FLinearColor(0.78f, 0.56f, 0.04f, 0.8f), X, Y, 4.f * U, 52.f * U); }   // le difese: la striscia gialla
			Text(BP.Name, X + 14.f * U, Y + 5.f * U, bHave ? CBone : CDim, 0.52f * U);
			Text(Describe(BP.Cost), X + 14.f * U, Y + 29.f * U, bHave ? CGold : CDim, 0.4f * U);
			if (bHover) { Tooltip = BP.Desc; }
			if (Button(X + ColW - 150.f * U, Y + 8.f * U, 140.f * U, 36.f * U, bHave ? TEXT("COSTRUISCI") : TEXT("MANCA ROBA"), bHave, FLinearColor(0.4f, 1.f, 0.5f)))
			{
				P->StartBuilding(b);
				return;
			}
		}
		// la nave
		if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
		{
			const int32 S = Base->GetShipStage();
			const float Y = CY + Rows * 56.f * U + 10.f * U;
			FString Line = !Base->Has(B_Shipyard) ? FString(TEXT("NAVE: prima costruisci il CANTIERE")) :
				(S >= ShipStages ? FString(TEXT("NAVE: PRONTA. Sali in cabina e premi F.")) :
				S >= ShipFlyStage ? FString::Printf(TEXT("NAVE: vola sul pianeta (F in plancia, L atterra). Per lo spazio: %s (%s) al cantiere"), ShipStageName(S), *Describe(ShipStageCost(S))) :
				FString::Printf(TEXT("NAVE %d/%d - prossima tappa: %s (%s) - al cantiere, F"), S, ShipStages, ShipStageName(S), *Describe(ShipStageCost(S))));
			Text(Line, CX, Y, FLinearColor(0.4f, 1.f, 0.5f), 0.55f * U);
		}
		break;
	}
	case EyeTab::Wardrobe:
	{
		// l'armadio: il ragno tiene i vestiti e ne cuce di nuovi per qualche dente
		for (int32 o = 0; o < EyeOutfits::Num; ++o)
		{
			const EyeOutfits::FOutfit& O = EyeOutfits::Get(o);
			const float Y = CY + o * 104.f * U;
			const bool bMine = P->OwnsOutfit(o);
			const bool bOn = P->GetOutfit() == o;
			const bool bHover = MouseY >= Y && MouseY < Y + 96.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 96.f * U);
			if (bOn) { DrawRect(CSpiderRed, CX, Y, 4.f * U, 96.f * U); }
			// il campione di stoffa: manica e guanto
			const FLinearColor Sl = (O.Sleeve * 3.f).GetClamped(0.f, 1.f), Gl = (O.Glove * 3.f).GetClamped(0.f, 1.f);
			DrawRect(FLinearColor(Sl.R, Sl.G, Sl.B, 1.f), CX + 16.f * U, Y + 14.f * U, 54.f * U, 68.f * U);
			DrawRect(FLinearColor(Gl.R, Gl.G, Gl.B, 1.f), CX + 74.f * U, Y + 38.f * U, 26.f * U, 30.f * U);
			Text(O.Name, CX + 120.f * U, Y + 10.f * U, bMine ? CBone : CDim, 0.62f * U);
			Text(O.Desc, CX + 120.f * U, Y + 46.f * U, CDim, 0.48f * U);
			FString Bonus;
			if (O.Armor > 0.f) { Bonus += FString::Printf(TEXT("-%d%% danni   "), FMath::RoundToInt(O.Armor * 100.f)); }
			if (O.Speed != 1.f) { Bonus += FString::Printf(TEXT("%+d%% velocita'   "), FMath::RoundToInt((O.Speed - 1.f) * 100.f)); }
			if (O.Thirst != 1.f) { Bonus += FString::Printf(TEXT("%+d%% sete"), FMath::RoundToInt((O.Thirst - 1.f) * 100.f)); }
			Text(Bonus, CX + 620.f * U, Y + 12.f * U, CGold, 0.48f * U);
			const bool bCan = !bOn && (bMine || Inv.Get(Teeth) >= O.Teeth);
			const FString Label = bOn ? FString(TEXT("INDOSSATO")) : (bMine ? FString(TEXT("INDOSSA")) : FString::Printf(TEXT("CUCI: %d DENTI"), O.Teeth));
			if (Button(PX + PW - 250.f * U, Y + 28.f * U, 210.f * U, 40.f * U, Label, bCan, CSpiderRed))
			{
				P->WearOutfit(o);
			}
		}
		break;
	}
	case EyeTab::Class:
	{
		// le classi (come in PlanetSide 2): si cambiano solo sulla nave-casa
		const bool bShip = P->IsAtShip();
		for (int32 c = 0; c < EyeClass::Num; ++c)
		{
			const EyeClass::FInfo& CI = EyeClass::Get(c);
			const float Y = CY + c * 100.f * U;
			const bool bOn = P->GetClass() == c;
			DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 92.f * U);
			DrawRect(FLinearColor(CI.Color.R, CI.Color.G, CI.Color.B, bOn ? 1.f : 0.45f), CX, Y, bOn ? 8.f * U : 4.f * U, 92.f * U);
			Text(CI.Name, CX + 20.f * U, Y + 8.f * U, bOn ? CI.Color : CBone, 0.7f * U);
			Text(CI.Desc, CX + 20.f * U, Y + 42.f * U, CDim, 0.46f * U);
			Text(FString::Printf(TEXT("V: %s"), CI.Ability), CX + 20.f * U, Y + 66.f * U, CGold, 0.44f * U);
			Text(FString::Printf(TEXT("RESISTENZA %d%%   VELOCITA' %d%%"), FMath::RoundToInt(100.f / CI.Armor), FMath::RoundToInt(CI.Speed * 100.f)), CX + 560.f * U, Y + 12.f * U, CBone, 0.5f * U);
			const FString Label = bOn ? FString(TEXT("IN USO")) : (bShip ? FString(TEXT("DIVENTA")) : FString(TEXT("SOLO SULLA NAVE")));
			if (Button(PX + PW - 250.f * U, Y + 24.f * U, 210.f * U, 40.f * U, Label, !bOn && bShip, CI.Color))
			{
				P->SetClass(c);
			}
		}
		break;
	}
	case EyeTab::Arsenal:
	{
		// l'arsenale: 60 armi, divise per posto (1-8). Quelle di un'altra fazione si vedono ma non si prendono.
		for (int32 s = 0; s < EyeArsenal::NumSlots; ++s)
		{
			const bool bSel = ArsenalSlot == s;
			if (Button(CX + s * 147.f * U, CY, 140.f * U, 34.f * U, FString::Printf(TEXT("%d %s"), s + 1, EyeArsenal::SlotName(s)), true, bSel ? CGold : CDim)) { ArsenalSlot = s; }
		}
		const bool bShip = P->IsAtShip();
		const FEyeGun& Cur = P->GetGunAt(ArsenalSlot);
		float Y = CY + 46.f * U;
		Text(FString::Printf(TEXT("IN MANO NEL POSTO %d: %s"), ArsenalSlot + 1, *Cur.Name), CX, Y, CGold, 0.55f * U);
		if (Cur.Arsenal >= 0 && Button(PX + PW - 300.f * U, Y - 6.f * U, 260.f * U, 34.f * U, TEXT("RIMETTI QUELLA DI BASE"), bShip, CDim))
		{
			P->EquipArsenal(-1, ArsenalSlot);
		}
		Y += 40.f * U;
		for (int32 w = 0; w < EyeArsenal::Num(); ++w)
		{
			const EyeArsenal::FWeapon& Wd = EyeArsenal::Get(w);
			if (Wd.Slot != ArsenalSlot) { continue; }
			const bool bCan = EyeArsenal::CanUse(Wd, P->GetClass(), P->GetFaction());
			const bool bOn = Cur.Arsenal == w;
			const bool bHover = MouseY >= Y && MouseY < Y + 50.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 50.f * U);
			DrawRect(FLinearColor(Wd.Color.R, Wd.Color.G, Wd.Color.B, 1.f), CX, Y, 5.f * U, 50.f * U);
			Text(Wd.Name, CX + 16.f * U, Y + 4.f * U, bCan ? (bOn ? CGold : CBone) : CDim, 0.52f * U);
			Text(Wd.Desc, CX + 16.f * U, Y + 28.f * U, CDim, 0.4f * U);
			const FString Stats = Wd.Slot == EyeArsenal::SMelee
				? FString::Printf(TEXT("DANNO %d   COLPI/S %.1f   PORTATA %.1f m"), FMath::RoundToInt(Wd.Damage), Wd.Rate, Wd.Reach / 100.f)
				: FString::Printf(TEXT("DANNO %d%s   COLPI/S %.1f   CARICATORE %d%s%s"), FMath::RoundToInt(Wd.Damage), Wd.Pellets > 1 ? *FString::Printf(TEXT("x%d"), Wd.Pellets) : TEXT(""), Wd.Rate, Wd.Mag, Wd.bAuto ? TEXT("   AUTO") : TEXT(""), Wd.Explode > 0.f ? TEXT("   ESPLODE") : TEXT(""));
			Text(Stats, CX + 470.f * U, Y + 6.f * U, bCan ? CBone : CDim, 0.42f * U);
			FString Who;
			if (Wd.Faction >= 0) { Who = FString::Printf(TEXT("SOLO %s   "), EyeFaction::Name(Wd.Faction)); }
			for (int32 c = 0; c < EyeClass::Num; ++c) { if (Wd.Classes & (1 << c)) { Who += FString(EyeClass::Get(c).Name).Left(4) + TEXT(" "); } }
			Text(Who, CX + 470.f * U, Y + 28.f * U, Wd.Faction >= 0 ? EyeFaction::Color(Wd.Faction) : CDim, 0.36f * U);
			const FString Label = bOn ? FString(TEXT("IN MANO")) : (!bCan ? FString(TEXT("NON PER TE")) : (bShip ? FString(TEXT("PRENDI")) : FString(TEXT("SULLA NAVE"))));
			if (Button(PX + PW - 200.f * U, Y + 7.f * U, 160.f * U, 36.f * U, Label, bCan && !bOn && bShip, CGold))
			{
				P->EquipArsenal(w);
			}
			Y += 54.f * U;
		}
		Text(TEXT("Le armi si prendono sulla nave-casa. Quelle colorate di una fazione sono la sua tecnologia."), CX, PY + PH - 34.f * U, CDim, 0.45f * U);
		break;
	}
	default:
		break;
	}
	if (!Tooltip.IsEmpty())
	{
		const float W = TextWidth(Tooltip, 0.5f * U) + 24.f * U;
		const float X = FMath::Min(MouseX + 18.f * U, SW - W - 10.f * U);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.9f), X, MouseY + 18.f * U, W, 34.f * U);
		Text(Tooltip, X + 12.f * U, MouseY + 24.f * U, CBone, 0.5f * U);
	}
	Text(TEXT("TAB / ESC chiude"), PX + PW - 30.f * U - TextWidth(TEXT("TAB / ESC chiude"), 0.45f * U), PY + PH - 34.f * U, CDim, 0.45f * U);
}

// ======================================================================
// Il mercante
// ======================================================================
void AEyeTerraHUD::DrawTradeMenu(AEyeSurvivor* P)
{
	using namespace EyeItems;
	AEyeTerraEnemy* Tr = P->GetTrader();
	if (!Tr)
	{
		return;
	}
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0, 0, SW, SH);
	const float PW = 1240.f * U, PH = 800.f * U;
	const float PX = (SW - PW) * 0.5f, PY = (SH - PH) * 0.5f;
	DrawRect(CPanel, PX, PY, PW, PH);
	DrawRect(CGold, PX, PY, PW, 4.f * U);
	Text(FString::Printf(TEXT("%s  -  %s"), TraderTitle(Tr->TraderKind), *Tr->NpcName.ToUpper()), PX + 30.f * U, PY + 18.f * U, CGold, 1.f * U);
	FInventory& Inv = P->GetInv();
	const FString Money = FString::Printf(TEXT("DENTI %d"), Inv.Get(Teeth));
	Text(Money, PX + PW - 30.f * U - TextWidth(Money, 0.8f * U), PY + 22.f * U, CGold, 0.8f * U);

	// compra
	const float LX = PX + 30.f * U, Y0 = PY + 90.f * U;
	Text(TEXT("COMPRA"), LX, Y0, CBone, 0.7f * U);
	TArray<FOffer> Offers;
	TraderOffers(Tr->TraderKind, Offers);
	for (int32 i = 0; i < Offers.Num(); ++i)
	{
		const FOffer& O = Offers[i];
		const float Y = Y0 + 44.f * U + i * 50.f * U;
		const bool bCan = Inv.Get(Teeth) >= O.Price;
		DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), LX, Y, 580.f * U, 46.f * U);
		Text(O.Count > 1 ? FString::Printf(TEXT("%s x%d"), O.Name, O.Count) : FString(O.Name), LX + 12.f * U, Y + 9.f * U, bCan ? CBone : CDim, 0.58f * U);
		if (Button(LX + 400.f * U, Y + 5.f * U, 170.f * U, 36.f * U, FString::Printf(TEXT("%d DENTI"), O.Price), bCan, CGold))
		{
			P->Buy(O);
		}
	}
	// vendi
	const float RX = PX + PW * 0.5f + 20.f * U;
	Text(TEXT("VENDI"), RX, Y0, CBone, 0.7f * U);
	int32 Row = 0;
	for (int32 i = 0; i < Num; ++i)
	{
		if (i == Teeth) { continue; }
		const int32 N = Inv.Get(i);
		const float Y = Y0 + 44.f * U + Row * 50.f * U;
		++Row;
		DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), RX, Y, 570.f * U, 46.f * U);
		DrawRect(Info(i).Color * FLinearColor(1, 1, 1, N ? 1.f : 0.25f), RX + 8.f * U, Y + 11.f * U, 24.f * U, 24.f * U);
		Text(FString::Printf(TEXT("%s x%d"), Info(i).Name, N), RX + 44.f * U, Y + 9.f * U, N ? CBone : CDim, 0.55f * U);
		if (Button(RX + 270.f * U, Y + 5.f * U, 140.f * U, 36.f * U, FString::Printf(TEXT("1 = %d"), SellPrice(i)), N > 0, CGold)) { P->Sell(i, 1); }
		if (Button(RX + 420.f * U, Y + 5.f * U, 140.f * U, 36.f * U, TEXT("TUTTI"), N > 1, CGold)) { P->Sell(i, N); }
	}
	Text(TEXT("F / ESC chiude"), PX + PW - 30.f * U - TextWidth(TEXT("F / ESC chiude"), 0.45f * U), PY + PH - 34.f * U, CDim, 0.45f * U);
}

// ======================================================================
// La mappa
// ======================================================================
void AEyeTerraHUD::BuildMap(AEyeSurvivor* P)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	constexpr int32 N = 96;
	constexpr int32 Step = 48;   // voxel per cella: 24 m
	MapCenter = P->GetActorLocation();
	MapScale = Step * VoxelSize;
	MapColors.SetNum(N * N);
	const FGenerator& Gen = W->GetGen();
	const int32 X0 = FMath::FloorToInt(MapCenter.X / VoxelSize) - N / 2 * Step;
	const int32 Y0 = FMath::FloorToInt(MapCenter.Y / VoxelSize) - N / 2 * Step;
	for (int32 y = 0; y < N; ++y)
	{
		for (int32 x = 0; x < N; ++x)
		{
			const FColumnSample S = Gen.Sample(X0 + x * Step, Y0 + y * Step);
			FLinearColor C = BiomeColor(S.Biome);
			if (S.Height <= 34) { C = FLinearColor(0.08f, 0.14f, 0.2f); }
			else
			{
				const float Shade = FMath::Clamp(0.65f + (S.Height - 40) / 140.f, 0.5f, 1.4f);
				C *= Shade;
			}
			if (S.CityWeight > 0.5f) { C = FMath::Lerp(C, FLinearColor(0.42f, 0.4f, 0.38f), 0.6f); }
			C.A = 1.f;
			MapColors[x + y * N] = C;
		}
	}
}

void AEyeTerraHUD::DrawMap(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	if (MapColors.Num() == 0 || FVector::Dist2D(MapCenter, P->GetActorLocation()) > 30000.f)
	{
		BuildMap(P);
	}
	constexpr int32 N = 96;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), 0, 0, SW, SH);
	const float Size = 900.f * U;
	const float MX = (SW - Size) * 0.5f, MY = (SH - Size) * 0.5f + 20.f * U;
	const float Cell = Size / N;
	for (int32 i = 0; i < MapColors.Num(); ++i)
	{
		DrawRect(MapColors[i], MX + (i / N) * Cell, MY + (N - 1 - i % N) * Cell, Cell + 0.5f, Cell + 0.5f);
	}
	// mondo -> mappa: il nord (+X, come la bussola) in alto, l'est (+Y) a destra
	const float Half = N * 0.5f * MapScale;
	auto ToMap = [&](const FVector& Wp, float& OX, float& OY) -> bool
	{
		const float Fx = (Wp.X - (MapCenter.X - Half)) / (2.f * Half);
		const float Fy = (Wp.Y - (MapCenter.Y - Half)) / (2.f * Half);
		OX = MX + Fy * Size;
		OY = MY + (1.f - Fx) * Size;
		return Fx >= 0.f && Fx <= 1.f && Fy >= 0.f && Fy <= 1.f;
	};
	Text(TEXT("MAPPA"), MX, MY - 56.f * U, CBone, 1.f * U);
	Text(TEXT("M / ESC chiude"), MX + Size - TextWidth(TEXT("M / ESC chiude"), 0.45f * U), MY - 30.f * U, CDim, 0.45f * U);
	float X, Y;
	if (AEyeTerraPlaces* Places = AEyeTerraPlaces::Get(this))
	{
		for (const TPair<uint64, FPlace>& It : Places->GetKnown())
		{
			const FPlace& Pl = It.Value;
			if (!ToMap(AEyeTerraPlaces::PlaceLocation(Pl), X, Y)) { continue; }
			const FLinearColor C = PlaceColor(Pl.Type) * (Places->IsAngry(Pl.Id) ? FLinearColor(1.f, 0.4f, 0.4f) : FLinearColor::White);
			DrawRect(FLinearColor(0, 0, 0, 0.7f), X - 11.f * U, Y - 11.f * U, 22.f * U, 22.f * U);
			Text(PlaceLetter(Pl.Type), X, Y - 11.f * U, C, 0.55f * U, true);
			if (FVector2D::Distance(FVector2D(MouseX, MouseY), FVector2D(X, Y)) < 18.f * U || Places->IsVisited(Pl.Id))
			{
				Text(PlaceName(Pl.Type), X + 14.f * U, Y - 8.f * U, C * FLinearColor(1, 1, 1, 0.85f), 0.42f * U);
			}
		}
	}
	if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
	{
		FVector L;
		if (Base->GetBed(L) && ToMap(L, X, Y)) { Text(TEXT("LETTO"), X, Y - 10.f * U, CBone, 0.45f * U, true); }
		if (Base->GetObjectLocation(EyeItems::B_Shipyard, L) && ToMap(L, X, Y)) { Text(TEXT("CANTIERE"), X, Y - 10.f * U, FLinearColor(0.4f, 1.f, 0.5f), 0.45f * U, true); }
	}
	if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
	{
		if (D->IsShipFound() && ToMap(D->GetShipLocation(), X, Y)) { Text(TEXT("RELITTO"), X, Y - 10.f * U, FLinearColor(0.4f, 0.8f, 1.f), 0.45f * U, true); }
	}
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		FVector Wp;
		FString L;
		if (Bot->GetWaypoint(Wp, L))
		{
			const bool bIn = ToMap(Wp, X, Y);
			X = FMath::Clamp(X, MX, MX + Size);
			Y = FMath::Clamp(Y, MY, MY + Size);
			DrawRect(CGold, X - 5.f * U, Y - 5.f * U, 10.f * U, 10.f * U);
			Text(bIn ? L : L + TEXT(" ->"), X, Y + 8.f * U, CGold, 0.45f * U, true);
		}
	}
	// FASE C: gli amici della tua fazione, le navi, lo zaino perso e la meta del telefono (fuori mappa: sul bordo)
	{
		TArray<EyePhone::FDest> Dests;
		EyePhone::List(P, Dests);
		for (const EyePhone::FDest& D : Dests)
		{
			if (!D.bWhere) { continue; }
			const bool bGoal = (uint8)D.Kind == P->GetPhoneKind() && D.Id == P->GetPhoneId();
			const bool bIn = ToMap(D.Where, X, Y);
			if (!bIn && !bGoal && D.Kind != EyePhone::EKind::Friend) { continue; }
			X = FMath::Clamp(X, MX, MX + Size);
			Y = FMath::Clamp(Y, MY, MY + Size);
			const float R = (bGoal ? 8.f : 6.f) * U;
			DrawRect(FLinearColor::Black, X - R - 2.f * U, Y - R - 2.f * U, 2.f * R + 4.f * U, 2.f * R + 4.f * U);
			DrawRect(bGoal ? FLinearColor(0.3f, 1.f, 0.9f) : D.Color, X - R, Y - R, 2.f * R, 2.f * R);
			Text(bIn ? D.Name : D.Name + TEXT(" ->"), X, Y + 9.f * U, bGoal ? FLinearColor(0.3f, 1.f, 0.9f) : D.Color, 0.42f * U, true);
		}
	}
	// FASE E: i giganti (rossi; fuori mappa sul bordo, con la freccia)
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) { continue; }
		const bool bIn = ToMap(It->GetActorLocation(), X, Y);
		X = FMath::Clamp(X, MX, MX + Size);
		Y = FMath::Clamp(Y, MY, MY + Size);
		const float R = (10.f + 3.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f)) * U;
		DrawRect(FLinearColor::Black, X - R - 2.f * U, Y - R - 2.f * U, 2.f * R + 4.f * U, 2.f * R + 4.f * U);
		DrawRect(FLinearColor(1.f, 0.1f, 0.05f), X - R, Y - R, 2.f * R, 2.f * R);
		Text(FString::Printf(TEXT("%s %d%%%s"), *It->GetGiantName(), FMath::RoundToInt(It->GetHealth() * 100.f), bIn ? TEXT("") : TEXT(" ->")), X, Y + 12.f * U, FLinearColor(1.f, 0.3f, 0.2f), 0.48f * U, true);
	}
	// tu: una freccia
	if (ToMap(P->GetActorLocation(), X, Y))
	{
		const float Yaw = FMath::DegreesToRadians(P->GetView().Yaw);
		const FVector2D F(FMath::Sin(Yaw), -FMath::Cos(Yaw));
		const FVector2D R(-F.Y, F.X);
		const float S = 14.f * U;
		const FVector2D Tip = FVector2D(X, Y) + F * S, A = FVector2D(X, Y) - F * S * 0.6f + R * S * 0.6f, B = FVector2D(X, Y) - F * S * 0.6f - R * S * 0.6f;
		DrawLine(Tip.X, Tip.Y, A.X, A.Y, FLinearColor::White, 3.f);
		DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor::White, 3.f);
		DrawLine(B.X, B.Y, Tip.X, Tip.Y, FLinearColor::White, 3.f);
	}
	// legenda
	const float LX = MX + Size + 24.f * U;
	float LY = MY;
	for (int32 t = 0; t < (int32)EPlace::Num; ++t)
	{
		Text(FString::Printf(TEXT("%s  %s"), PlaceLetter((EPlace)t), PlaceName((EPlace)t)), LX, LY, PlaceColor((EPlace)t), 0.45f * U);
		LY += 28.f * U;
	}
	Text(TEXT("rosso = ti odiano"), LX, LY + 10.f * U, CDim, 0.42f * U);
	Text(FString::Printf(TEXT("%.1f km"), N * MapScale / 100000.f), MX, MY + Size + 8.f * U, CDim, 0.45f * U);
}

// ----------------------------------------------------------------------
// FASE C: IL TELEFONO (O). Le mete: clic = segui (di nuovo clic = smetti).
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawPhone(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float W = 460.f * U, H = 860.f * U;
	const float X0 = SW - W - 60.f * U, Y0 = (SH - H) * 0.5f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0, 0, SW, SH);
	// il telefono: cornice, schermo, la tacca in alto
	DrawRect(FLinearColor(0.08f, 0.08f, 0.09f, 0.98f), X0 - 14.f * U, Y0 - 14.f * U, W + 28.f * U, H + 28.f * U);
	DrawRect(FLinearColor(0.02f, 0.05f, 0.06f, 0.98f), X0, Y0, W, H);
	DrawRect(FLinearColor(0.08f, 0.08f, 0.09f, 1.f), X0 + W * 0.35f, Y0, W * 0.3f, 16.f * U);
	Text(TEXT("TELEFONO"), X0 + 24.f * U, Y0 + 30.f * U, FLinearColor(0.3f, 1.f, 0.9f), 0.8f * U);
	Text(TEXT("O / ESC chiude"), X0 + W - 24.f * U - TextWidth(TEXT("O / ESC chiude"), 0.4f * U), Y0 + 42.f * U, CDim, 0.4f * U);
	TArray<EyePhone::FDest> Dests;
	EyePhone::List(P, Dests);
	float Y = Y0 + 90.f * U;
	const TCHAR* LastHead = nullptr;
	for (const EyePhone::FDest& D : Dests)
	{
		const TCHAR* Head = D.Kind == EyePhone::EKind::Planet ? TEXT("PIANETI") : (D.Kind == EyePhone::EKind::Friend ? TEXT("AMICI DELLA TUA FAZIONE") : (D.Kind == EyePhone::EKind::FriendShip ? TEXT("NAVI DEGLI AMICI") : TEXT("LE TUE COSE")));
		if (Head != LastHead)
		{
			LastHead = Head;
			Text(Head, X0 + 24.f * U, Y + 4.f * U, CDim, 0.42f * U);
			Y += 30.f * U;
		}
		if (Y > Y0 + H - 110.f * U) { break; }
		const bool bGoal = (uint8)D.Kind == P->GetPhoneKind() && D.Id == P->GetPhoneId();
		const bool bHover = MouseX >= X0 + 16.f * U && MouseX <= X0 + W - 16.f * U && MouseY >= Y && MouseY <= Y + 44.f * U;
		DrawRect(bGoal ? FLinearColor(0.05f, 0.35f, 0.32f, 0.95f) : (bHover ? FLinearColor(0.1f, 0.16f, 0.18f, 0.95f) : FLinearColor(0.05f, 0.08f, 0.09f, 0.9f)), X0 + 16.f * U, Y, W - 32.f * U, 44.f * U);
		DrawRect(D.Color, X0 + 16.f * U, Y, 6.f * U, 44.f * U);
		Text(D.Name, X0 + 34.f * U, Y + 8.f * U, bGoal ? FLinearColor::White : CBone, 0.5f * U);
		Text(D.Info, X0 + W - 30.f * U - TextWidth(D.Info, 0.42f * U), Y + 12.f * U, CDim, 0.42f * U);
		if (bHover && bClick)
		{
			if (bGoal) { P->SetPhoneTarget(0, -1); P->ShowMessage(TEXT("NESSUNA META"), 1.5f, false); }
			else
			{
				P->SetPhoneTarget((uint8)D.Kind, D.Id);
				P->ShowMessage(D.Kind == EyePhone::EKind::Planet ? FString::Printf(TEXT("META: %s. SALI IN ORBITA (2,5 KM) E TIENI J IN PLANCIA"), *D.Name) : FString::Printf(TEXT("META: %s (%s). SEGUI IL SEGNO"), *D.Name, *D.Info), 3.f, false);
			}
		}
		Y += 50.f * U;
	}
	if (P->GetPhoneKind() != 0 && Button(X0 + 16.f * U, Y0 + H - 70.f * U, W - 32.f * U, 50.f * U, TEXT("NESSUNA META"), true, CDim))
	{
		P->SetPhoneTarget(0, -1);
	}
}

// ======================================================================
// LO SCANNER DELLA NAVE (in volo): un radar visto dall'alto, girato come la prua, e i segni a schermo dei nemici
// ROSSO nemici (caccia, pirati, giocatori di altre fazioni)  VERDE alleati  ARANCIO pericoli (meteoriti)
// AZZURRO obiettivi  BLU pianeti (sul bordo, nella loro direzione)
// ======================================================================
void AEyeTerraHUD::DrawScanner(AEyeSurvivor* P)
{
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeWingShip* Wing = AEyeWingShip::PilotedBy(P);
	const bool bHome = Base && Base->IsFlying() && Base->GetPilot() == P;
	if (!Wing && !bHome) { return; }
	const FVector Ship = Wing ? Wing->GetPos() : Base->GetShipCenter();
	const float Yaw = P->GetView().Yaw;
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float R = 112.f * U;
	const float CX = SW - R - 30.f * U, CY = SH * 0.40f;
	const float Range = 150000.f;   // 1,5 km
	const FLinearColor CEnemy(1.f, 0.22f, 0.15f), CAlly(0.3f, 1.f, 0.45f), CHaz(1.f, 0.6f, 0.15f), CObj(0.3f, 1.f, 0.9f), CPlan(0.45f, 0.65f, 1.f);
	const FLinearColor Frame(0.6f, 0.85f, 1.f, 0.55f);
	// il disco
	DrawRect(FLinearColor(0.02f, 0.05f, 0.08f, 0.55f), CX - R, CY - R, R * 2.f, R * 2.f);
	for (int32 Ring = 1; Ring <= 2; ++Ring)
	{
		const float RR = R * Ring / 2.f;
		for (int32 i = 0; i < 48; ++i)
		{
			const float A0 = i * 2.f * PI / 48.f, A1 = (i + 1) * 2.f * PI / 48.f;
			DrawLine(CX + FMath::Cos(A0) * RR, CY + FMath::Sin(A0) * RR, CX + FMath::Cos(A1) * RR, CY + FMath::Sin(A1) * RR, Frame, Ring == 2 ? 2.f : 1.f);
		}
	}
	DrawLine(CX - R, CY, CX + R, CY, Frame * FLinearColor(1, 1, 1, 0.4f), 1.f);
	DrawLine(CX, CY - R, CX, CY + R, Frame * FLinearColor(1, 1, 1, 0.4f), 1.f);
	// il fascio che gira
	const float Sweep = GetWorld()->GetTimeSeconds() * 2.2f;
	DrawLine(CX, CY, CX + FMath::Cos(Sweep) * R, CY + FMath::Sin(Sweep) * R, FLinearColor(0.5f, 1.f, 0.8f, 0.5f), 2.f);
	// la tua nave: una freccia in mezzo, sempre verso l'alto (il radar gira con la prua)
	DrawLine(CX, CY - 9.f * U, CX - 6.f * U, CY + 6.f * U, FLinearColor::White, 2.f);
	DrawLine(CX, CY - 9.f * U, CX + 6.f * U, CY + 6.f * U, FLinearColor::White, 2.f);
	Text(TEXT("SCANNER"), CX, CY - R - 22.f * U, Frame, 0.55f * U, true);
	Text(TEXT("1,5 km"), CX + R - 26.f * U, CY + R - 16.f * U, Frame, 0.4f * U, true);

	int32 NEnemy = 0, NAlly = 0, NHaz = 0, NObj = 0;
	auto Blip = [&](const FVector& At, const FLinearColor& C, float Size, bool bEdgeArrow)
	{
		const FVector D = At - Ship;
		const FVector L = FRotator(0.f, -Yaw, 0.f).RotateVector(FVector(D.X, D.Y, 0.f));   // avanti = in su
		FVector2D S(L.Y / Range * R, -L.X / Range * R);
		const bool bOut = S.Size() > R * 0.94f;
		if (bOut)
		{
			if (!bEdgeArrow) { return; }
			S = S.GetSafeNormal() * R * 0.94f;
		}
		const float Z = FMath::Clamp(D.Z / Range, -1.f, 1.f);   // sopra (grande) o sotto (piccolo)
		const float Sz = Size * U * (1.f + Z * 0.4f);
		DrawRect(C, CX + S.X - Sz, CY + S.Y - Sz, Sz * 2.f, Sz * 2.f);
		if (FMath::Abs(Z) > 0.15f) { DrawLine(CX + S.X, CY + S.Y, CX + S.X, CY + S.Y + Z * 14.f * U, C, 1.f); }   // la stanghetta: quanto sopra/sotto
	};
	const int32 Mine = P->GetFaction();
	TArray<TPair<FVector, FString>> Brackets;
	if (const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this))
	{
		TArray<AEyeSpaceHazards::FBlip> Bl;
		Hz->GetBlips(Bl);
		for (const AEyeSpaceHazards::FBlip& B : Bl)
		{
			if (B.Kind == 0) { Blip(B.Pos, CEnemy, 4.f, true); ++NEnemy; Brackets.Add({ B.Pos, B.Label }); }
			else { Blip(B.Pos, CHaz, 2.5f, false); ++NHaz; }
		}
	}
	for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
	{
		if (It->IsSinking()) { continue; }
		Blip(It->GetCenter(), CEnemy, 5.f, true);
		++NEnemy;
		Brackets.Add({ It->GetCenter(), TEXT("PIRATI") });
	}
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (*It == P || !It->IsRemoteCopy() || It->IsDead()) { continue; }
		const bool bAlly = It->GetFaction() == Mine;
		Blip(It->GetActorLocation(), bAlly ? CAlly : CEnemy, 3.5f, bAlly);
		bAlly ? ++NAlly : ++NEnemy;
	}
	// gli obiettivi: la meta del telefono e quella del ragno
	EyePhone::FDest Goal;
	if (EyePhone::Resolve(P, (EyePhone::EKind)P->GetPhoneKind(), P->GetPhoneId(), Goal) && Goal.bWhere) { Blip(Goal.Where, CObj, 4.f, true); ++NObj; }
	FVector Wp;
	FString WpL;
	if (const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this); Bot && Bot->GetWaypoint(Wp, WpL)) { Blip(Wp, CObj, 4.f, true); ++NObj; }
	// i pianeti: sul bordo, nella loro direzione, col nome
	TArray<FString> PlanetLines;
	if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
	{
		for (const AEyeTerraSpace::FPlanetMark& Mk : Sp->GetPlanetMarks())
		{
			const FVector L = FRotator(0.f, -Yaw, 0.f).RotateVector(FVector(Mk.Dir.X, Mk.Dir.Y, 0.f));
			const FVector2D S = FVector2D(L.Y, -L.X).GetSafeNormal() * (R + 10.f * U);
			DrawRect(CPlan, CX + S.X - 4.f * U, CY + S.Y - 4.f * U, 8.f * U, 8.f * U);
			const FString& Name = EyeTerra::Planet(Mk.Index).Name;
			Text(Name.Left(3), CX + S.X, CY + S.Y + 5.f * U, CPlan, 0.4f * U, true);
			if (PlanetLines.Num() < 3) { PlanetLines.Add(FString::Printf(TEXT("%s  %.0f km"), *Name, Mk.Distance / 100000.0)); }
		}
	}
	// la legenda
	float Y = CY + R + 18.f * U;
	auto Line = [&](const FString& S, const FLinearColor& C) { Text(S, CX, Y, C, 0.5f * U, true); Y += 17.f * U; };
	Line(FString::Printf(TEXT("NEMICI %d   ALLEATI %d"), NEnemy, NAlly), NEnemy > 0 ? CEnemy : CAlly);
	Line(FString::Printf(TEXT("PERICOLI %d   OBIETTIVI %d"), NHaz, NObj), NHaz > 0 ? CHaz : CObj);
	for (const FString& S : PlanetLines) { Line(S, CPlan); }
	// a schermo: i nemici vicini con la loro distanza
	for (int32 i = 0; i < Brackets.Num() && i < 6; ++i)
	{
		if (FVector::Dist(Brackets[i].Key, Ship) < 300000.f) { DrawMarker(P, Brackets[i].Key, Brackets[i].Value, CEnemy); }
	}
}
