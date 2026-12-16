#include "Core/EyeHUD.h"
#include "Core/EyeCharacter.h"
#include "Core/EyePlayerController.h"
#include "Combat/EyePowersComponent.h"
#include "Combat/EyeEncounterDirector.h"
#include "Flight/EyeEnemyFighter.h"
#include "Flight/EyeShip.h"
#include "World/EyePlanet.h"
#include "World/EyeCathedralShip.h"
#include "Roguelite/EyeDiscountStation.h"
#include "Roguelite/EyeRunComponent.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor Cyan(0.05f, 0.9f, 1.f);
	const FLinearColor Magenta(1.f, 0.1f, 0.8f);
	const FLinearColor Acid(0.5f, 1.f, 0.1f);
	const FLinearColor Gold(0.95f, 0.85f, 0.5f);
	const FLinearColor Enemy(1.f, 0.35f, 0.15f);
}

void AEyeHUD::DrawCentered(const FString& Text, float Y, const FLinearColor& Color, float Scale)
{
	UFont* Font = GEngine->GetLargeFont();
	float W = 0.f, H = 0.f;
	GetTextSize(Text, W, H, Font, Scale);
	DrawText(Text, Color, (Canvas->ClipX - W) * 0.5f, Y, Font, Scale);
}

void AEyeHUD::DrawPowerBar(float X, float Y, const FString& Label, float Ready, bool bActive, const FLinearColor& Color)
{
	const float W = 220.f, H = 8.f;
	const bool bReady = Ready >= 1.f;
	const FLinearColor TextColor = bActive ? FLinearColor::White : (bReady ? Color : FLinearColor(0.4f, 0.4f, 0.4f));

	DrawText(Label, TextColor, X, Y, GEngine->GetMediumFont(), 1.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Y + 22.f, W, H);
	DrawRect(bReady ? Color : Color * 0.5f, X, Y + 22.f, W * FMath::Clamp(Ready, 0.f, 1.f), H);
}

void AEyeHUD::DrawHUD()
{
	Super::DrawHUD();

	AEyePlayerController* PC = Cast<AEyePlayerController>(GetOwningPlayerController());
	if (!PC || !Canvas)
	{
		return;
	}
	UEyePowersComponent* Powers = PC->Powers;
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	const bool bHasPlanets = TActorIterator<AEyePlanet>(GetWorld()) ? true : false;

	// ================================================================ NAVE
	if (AEyeShip* Ship = Cast<AEyeShip>(PC->GetPawn()))
	{
		// Colpito: lampo rosso
		const float HitFlash = FMath::Max(0.f, 0.4f - Ship->GetTimeSinceHit());
		if (HitFlash > 0.f)
		{
			DrawRect(FLinearColor(0.8f, 0.f, 0.f, HitFlash), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		}

		DrawFighterMarkers(PC, Ship);

		// Mirino della nave
		DrawLine(CX - 30.f, CY, CX - 12.f, CY, Magenta, 2.f);
		DrawLine(CX + 12.f, CY, CX + 30.f, CY, Magenta, 2.f);
		DrawLine(CX, CY - 30.f, CX, CY - 12.f, Magenta, 2.f);

		const float X = 40.f;
		const float Y = Canvas->ClipY - 170.f;
		const float Speed = Ship->GetSpeed() / 100.f;
		const FString SpeedText = Speed >= 1000.f ? FString::Printf(TEXT("%.1f km/s"), Speed / 1000.f) : FString::Printf(TEXT("%.0f m/s"), Speed);
		DrawText(FString::Printf(TEXT("VELOCITA'  %s%s"), *SpeedText,
			Ship->IsPulsing() ? TEXT("  >>> IMPULSO") : (Ship->IsBoosting() ? TEXT("  >> POSTBRUCIATORE") : TEXT(""))),
			Ship->IsPulsing() ? Magenta : Cyan, X, Y, GEngine->GetMediumFont(), 1.2f);
		DrawText(TEXT("[SPAZIO] impulso"), FLinearColor(0.6f, 0.6f, 0.6f), Canvas->ClipX - 230.f, Canvas->ClipY - 80.f, GEngine->GetMediumFont(), 1.f);
		DrawNavMarkers(PC, true);
		// Scafo: un segmento per punto
		const int32 HP = Ship->GetHullPoints();
		const FLinearColor HullColor = HP <= 1 ? FLinearColor(1.f, 0.1f, 0.1f) : Acid;
		DrawText(TEXT("SCAFO"), HullColor, X, Y - 40.f, GEngine->GetMediumFont(), 1.f);
		for (int32 i = 0; i < Ship->MaxHullPoints; ++i)
		{
			DrawRect(i < HP ? HullColor : FLinearColor(0.f, 0.f, 0.f, 0.6f), X + 80.f + i * 36.f, Y - 36.f, 30.f, 12.f);
		}
		DrawText(TEXT("[V] visuale"), FLinearColor(0.6f, 0.6f, 0.6f), Canvas->ClipX - 200.f, Canvas->ClipY - 50.f, GEngine->GetMediumFont(), 1.f);

		DrawText(TEXT("MANETTA"), Cyan, X, Y + 32.f, GEngine->GetMediumFont(), 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X, Y + 56.f, 260.f, 10.f);
		DrawRect(Cyan, X, Y + 56.f, 260.f * Ship->GetThrottle(), 10.f);

		float Altitude = 0.f;
		if (AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), Ship->GetActorLocation(), &Altitude))
		{
			DrawText(FString::Printf(TEXT("%s   quota %.1f km"), *Planet->PlanetName, Altitude / 100000.f),
				Gold, X, Y + 80.f, GEngine->GetMediumFont(), 1.2f);
			if (Altitude < 8000.f)
			{
				DrawCentered(TEXT("[F] ATTERRA E SCENDI"), Canvas->ClipY - 140.f, Acid, 1.4f);
			}
		}
		if (!PC->GetShopStation() && AEyeDiscountStation::FindDockable(GetWorld(), Ship->GetActorLocation()))
		{
			DrawCentered(TEXT("[F] ATTRACCA AL DISCOUNT SPAZIALE"), Canvas->ClipY - 180.f, Magenta, 1.4f);
		}
		else if (PC->FindBoardableCathedral())
		{
			DrawCentered(TEXT("[F] ABBORDA LA CATTEDRALE"), Canvas->ClipY - 180.f, Gold, 1.4f);
		}
	}
	// =============================================================== A PIEDI
	else
	{
		if (Powers->IsActive(EEyePower::TimeStop))
		{
			DrawRect(FLinearColor(0.05f, 0.15f, 0.6f, 0.22f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
			DrawCentered(FString::Printf(TEXT("TEMPO FERMO  %.1f"), Powers->GetActiveRemaining(EEyePower::TimeStop)),
				CY * 0.35f, Cyan, 1.4f);
		}
		if (Powers->IsActive(EEyePower::MindHack))
		{
			DrawRect(FLinearColor(0.6f, 0.f, 0.4f, 0.15f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
			DrawCentered(FString::Printf(TEXT("HACKING MENTALE  %.1f   [E] rilascia"), Powers->GetActiveRemaining(EEyePower::MindHack)),
				CY * 0.45f, Magenta, 1.2f);
		}

		// Mirino
		const FLinearColor CrossColor(1.f, 1.f, 1.f, 0.85f);
		DrawLine(CX - 10.f, CY, CX - 3.f, CY, CrossColor, 2.f);
		DrawLine(CX + 3.f, CY, CX + 10.f, CY, CrossColor, 2.f);
		DrawLine(CX, CY - 10.f, CX, CY - 3.f, CrossColor, 2.f);
		DrawLine(CX, CY + 3.f, CX, CY + 10.f, CrossColor, 2.f);

		// Poteri (quelli non comprati appaiono spenti)
		const float X = 40.f;
		float Y = Canvas->ClipY - 200.f;
		auto Power = [&](EEyePower P, const TCHAR* Label, const FLinearColor& Color)
		{
			if (Powers->IsUnlocked(P))
			{
				DrawPowerBar(X, Y, Label, Powers->GetReadyFraction(P), Powers->IsActive(P), Color);
			}
			else
			{
				DrawText(FString::Printf(TEXT("%s  -  in vendita al Discount"), Label), FLinearColor(0.3f, 0.3f, 0.3f),
					X, Y, GEngine->GetMediumFont(), 1.f);
			}
			Y += 55.f;
		};
		Power(EEyePower::TimeStop, TEXT("[Q] FERMO TEMPO"), Cyan);
		Power(EEyePower::MindHack, TEXT("[E] HACKING MENTALE"), Magenta);
		Power(EEyePower::Teleport, TEXT("[SHIFT / TASTO DX] TELETRASPORTO"), Acid);

		// Arma e siringhe
		if (const AEyeCharacter* Body = PC->GetPlayerBody())
		{
			const TCHAR* WeaponNames[3] = { TEXT("[1] PISTOLA"), TEXT("[2] SPACCACATTEDRALI"), TEXT("[3] ERESIA") };
			DrawText(FString::Printf(TEXT("%s    UPRONIO x%d"), WeaponNames[(int32)Body->Weapon], Body->Shields),
				FLinearColor::White, Canvas->ClipX - 420.f, Canvas->ClipY - 70.f, GEngine->GetMediumFont(), 1.2f);
		}

		if (PC->FindBoardableShip())
		{
			DrawCentered(TEXT("[F] SALI SULLA NAVE"), Canvas->ClipY - 140.f, Acid, 1.4f);
		}
		DrawNavMarkers(PC, false);

		// Dentro una cattedrale abbordata: a piano pulito, la via del ritorno.
		if (PC->IsBoarding() && PC->IsFloorCleared() && !PC->IsPlayerDead())
		{
			const float ExitDist = PC->GetExitDistance();
			if (ExitDist >= 0.f && ExitDist < PC->ExitRadius)
			{
				DrawCentered(TEXT("[F] TORNA ALLA NAVE"), Canvas->ClipY - 140.f, Acid, 1.4f);
			}
			else if (ExitDist >= 0.f)
			{
				DrawCentered(FString::Printf(TEXT("USCITA  %.0f m  -  segui il faro verde"), ExitDist / 100.f), Canvas->ClipY - 140.f, Acid, 1.2f);
			}
		}
	}

	// ======================================================= NEMICI E FINE RUN
	int32 Alive = 0;
	for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
	{
		if (!It->bPlayerTeam && !It->IsDead())
		{
			++Alive;
		}
	}
	if (Powers->IsActive(EEyePower::MindHack))
	{
		++Alive; // l'ospite dell'hacking e' ancora un nemico
	}
	if (Alive > 0 || !bHasPlanets)
	{
		DrawText(FString::Printf(TEXT("APOSTOLI: %d"), Alive), Gold, Canvas->ClipX - 220.f, 40.f, GEngine->GetLargeFont(), 1.f);
	}

	// Crediti e ciclo (solo nella run vera)
	if (PC->Run->GetCycle() > 0)
	{
		DrawText(FString::Printf(TEXT("CREDITI  %d"), PC->Run->GetCredits()), Gold, 40.f, 40.f, GEngine->GetLargeFont(), 1.f);
		DrawText(FString::Printf(TEXT("CICLO %d  -  uccisioni: %d"), PC->Run->GetCycle(), PC->Run->GetKills()),
			FLinearColor(0.6f, 0.6f, 0.6f), 40.f, 75.f, GEngine->GetMediumFont(), 1.f);
	}

	if (const AEyeDiscountStation* Station = PC->GetShopStation())
	{
		DrawShop(PC, Station);
	}

	if (PC->GetMessageTimeLeft() > 0.f)
	{
		DrawCentered(PC->GetMessage(), CY * 0.25f, FLinearColor::White, 1.1f);
	}

	if (PC->IsPlayerDead())
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		DrawCentered(PC->GetPawn<AEyeShip>() ? TEXT("NAVE DISTRUTTA") : TEXT("SEI MORTO"), CY - 60.f, FLinearColor(0.9f, 0.05f, 0.05f), 3.f);
		DrawCentered(TEXT("Il ciclo ricomincia. Di nuovo."), CY + 30.f, FLinearColor(0.8f, 0.8f, 0.8f), 1.2f);
	}
	else if (Alive == 0 && !bHasPlanets && !PC->IsBoarding() && !AEyeEncounterDirector::IsPending(GetWorld()))
	{
		DrawCentered(TEXT("STANZA PURIFICATA"), CY - 80.f, Cyan, 2.5f);
		DrawCentered(TEXT("[R] ricomincia"), CY + 10.f, FLinearColor::White, 1.2f);
	}
}

void AEyeHUD::DrawShop(AEyePlayerController* PC, const AEyeDiscountStation* Station)
{
	// Pannello del Discount Spaziale: luci al neon, prezzi gonfiati, un'offerta "imperdibile".
	const float W = 1100.f;
	const float H = 560.f;
	const float X = (Canvas->ClipX - W) * 0.5f;
	const float Y = (Canvas->ClipY - H) * 0.5f;
	DrawRect(FLinearColor(0.02f, 0.f, 0.04f, 0.88f), X, Y, W, H);
	DrawRect(Magenta, X, Y, W, 4.f);
	DrawRect(Cyan, X, Y + H - 4.f, W, 4.f);

	UFont* Big = GEngine->GetLargeFont();
	UFont* Mid = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();

	DrawText(TEXT("DISCOUNT SPAZIALE"), Magenta, X + 30.f, Y + 20.f, Big, 1.6f);
	DrawText(TEXT("una filiale Edward-Industries"), Cyan, X + 520.f, Y + 36.f, Mid, 1.f);
	DrawText(FString::Printf(TEXT("Il commesso: \"%s\""), *Station->GetClerkLine()), FLinearColor(0.85f, 0.85f, 0.85f),
		X + 30.f, Y + 75.f, Mid, 1.f);

	const TConstArrayView<FEyeShopEntry> Catalog = UEyeRunComponent::GetCatalog();
	float RowY = Y + 120.f;
	for (int32 i = 0; i < Catalog.Num(); ++i)
	{
		const FEyeShopEntry& E = Catalog[i];
		const int32 Price = UEyeRunComponent::GetPrice(i, Station->GetDealItem(), Station->GetDealPercent());
		const bool bOwned = PC->Run->IsOwned(i);
		const bool bAfford = PC->Run->GetCredits() >= Price;
		const bool bDeal = (i == Station->GetDealItem());

		const FLinearColor NameColor = bOwned ? FLinearColor(0.35f, 0.35f, 0.35f) : (bAfford ? FLinearColor::White : FLinearColor(0.7f, 0.3f, 0.3f));
		DrawText(FString::Printf(TEXT("[%d]  %s"), i + 1, E.Name), NameColor, X + 30.f, RowY, Mid, 1.2f);

		FString PriceText = bOwned ? TEXT("POSSEDUTO") : FString::Printf(TEXT("%d cr"), Price);
		if (bDeal && !bOwned)
		{
			PriceText = FString::Printf(TEXT("%d cr   (era %d)  -%d%%!"), Price, E.Price, Station->GetDealPercent());
		}
		DrawText(PriceText, bDeal ? Acid : Gold, X + 650.f, RowY, Mid, 1.2f);
		DrawText(E.Pitch, FLinearColor(0.55f, 0.55f, 0.6f), X + 70.f, RowY + 26.f, Small, 1.f);
		RowY += 62.f;
	}

	DrawText(FString::Printf(TEXT("Crediti: %d      [1-6] compra      [F] esci"), PC->Run->GetCredits()),
		Gold, X + 30.f, Y + H - 44.f, Mid, 1.1f);
}

void AEyeHUD::DrawNavMarker(const FVector& World, const FString& Label, const FLinearColor& Color, const FVector& From)
{
	const FVector S = Project(World, false);
	if (S.Z <= 0.f || S.X < 0.f || S.Y < 0.f || S.X > Canvas->ClipX || S.Y > Canvas->ClipY)
	{
		return; // solo se e' davanti a te
	}
	const float Dist = FVector::Dist(World, From) / 100.f;
	const FString DistText = Dist >= 1000.f ? FString::Printf(TEXT("%.0f km"), Dist / 1000.f) : FString::Printf(TEXT("%.0f m"), Dist);
	DrawLine(S.X - 7.f, S.Y, S.X, S.Y - 7.f, Color, 2.f);
	DrawLine(S.X, S.Y - 7.f, S.X + 7.f, S.Y, Color, 2.f);
	DrawLine(S.X + 7.f, S.Y, S.X, S.Y + 7.f, Color, 2.f);
	DrawLine(S.X, S.Y + 7.f, S.X - 7.f, S.Y, Color, 2.f);
	DrawText(FString::Printf(TEXT("%s  %s"), *Label, *DistText), Color, S.X + 12.f, S.Y - 8.f, GEngine->GetSmallFont(), 1.f);
}

void AEyeHUD::DrawNavMarkers(AEyePlayerController* PC, bool bInShip)
{
	if (!PC->PlayerCameraManager)
	{
		return;
	}
	const FVector From = PC->PlayerCameraManager->GetCameraLocation();
	const FLinearColor Nav(0.8f, 0.9f, 1.f, 0.8f);
	for (TActorIterator<AEyePlanet> It(GetWorld()); It; ++It)
	{
		const float Alt = It->GetAltitude(From);
		// Da lontano il pianeta; da vicino (dentro la sua gravita') il villaggio.
		if (bInShip && Alt > It->Radius * 0.5f)
		{
			DrawNavMarker(It->GetActorLocation(), It->PlanetName.ToUpper(), Nav, From);
		}
		else if (It->HasVillage() && FVector::Dist(From, It->GetActorLocation()) < It->GetGravityRange())
		{
			DrawNavMarker(It->GetVillageLocation(), TEXT("VILLAGGIO"), Acid, From);
		}
	}
	if (bInShip)
	{
		for (TActorIterator<AEyeDiscountStation> It(GetWorld()); It; ++It)
		{
			DrawNavMarker(It->GetActorLocation(), TEXT("DISCOUNT SPAZIALE"), Magenta, From);
		}
		for (TActorIterator<AEyeCathedralShip> It(GetWorld()); It; ++It)
		{
			if (!It->IsPurified())
			{
				DrawNavMarker(It->GetActorLocation(), TEXT("CATTEDRALE"), Gold, From);
			}
		}
	}
}

void AEyeHUD::DrawFighterMarkers(AEyePlayerController* PC, AEyeShip* Ship)
{
	// Mirini sui Cherubini: riquadro + distanza; il rombo e' dove devi sparare
	// (anticipo calcolato con la velocita' dei tuoi colpi). Fuori schermo: freccia sul bordo.
	if (!PC->PlayerCameraManager)
	{
		return;
	}
	const FVector CamLoc = PC->PlayerCameraManager->GetCameraLocation();
	const FRotator CamRot = PC->PlayerCameraManager->GetCameraRotation();
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	int32 Count = 0;

	for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It)
	{
		if (It->IsDead())
		{
			continue;
		}
		++Count;
		const FVector Loc = It->GetActorLocation();
		const float Dist = FVector::Dist(Loc, Ship->GetActorLocation());
		const FVector Local = CamRot.UnrotateVector(Loc - CamLoc);

		FVector2D S = FVector2D::ZeroVector;
		const bool bOnScreen = Local.X > 0.f && PC->ProjectWorldLocationToScreen(Loc, S, true)
			&& S.X > 0.f && S.Y > 0.f && S.X < Canvas->ClipX && S.Y < Canvas->ClipY;
		if (bOnScreen)
		{
			const float H = FMath::Clamp(900000.f / FMath::Max(Dist, 1.f), 14.f, 70.f);
			const float L = H * 0.45f;
			for (const float SX : { -1.f, 1.f })
			{
				for (const float SY : { -1.f, 1.f })
				{
					DrawLine(S.X + SX * H, S.Y + SY * H, S.X + SX * (H - L), S.Y + SY * H, Enemy, 2.f);
					DrawLine(S.X + SX * H, S.Y + SY * H, S.X + SX * H, S.Y + SY * (H - L), Enemy, 2.f);
				}
			}
			DrawText(FString::Printf(TEXT("%.1f km"), Dist / 100000.f), Enemy, S.X + H + 6.f, S.Y - 8.f, GEngine->GetSmallFont(), 1.f);

			// Punto di anticipo
			const FVector Lead = Loc + (It->GetVelocity() - Ship->GetVelocity()) * (Dist / Ship->BulletSpeed);
			FVector2D P = FVector2D::ZeroVector;
			if (Dist < 40000.f && PC->ProjectWorldLocationToScreen(Lead, P, true))
			{
				const float R = 7.f;
				DrawLine(P.X, P.Y - R, P.X + R, P.Y, Enemy, 2.f);
				DrawLine(P.X + R, P.Y, P.X, P.Y + R, Enemy, 2.f);
				DrawLine(P.X, P.Y + R, P.X - R, P.Y, Enemy, 2.f);
				DrawLine(P.X - R, P.Y, P.X, P.Y - R, Enemy, 2.f);
			}
		}
		else
		{
			// Freccia sul bordo verso il nemico.
			FVector2D Dir(Local.Y, -Local.Z);
			if (Dir.IsNearlyZero())
			{
				Dir = FVector2D(0.f, 1.f);
			}
			Dir.Normalize();
			const float Rad = FMath::Min(CX, CY) - 50.f;
			const FVector2D Tip(CX + Dir.X * Rad, CY + Dir.Y * Rad);
			const FVector2D Side(-Dir.Y, Dir.X);
			const FVector2D A = Tip - Dir * 22.f + Side * 12.f;
			const FVector2D B = Tip - Dir * 22.f - Side * 12.f;
			DrawLine(Tip.X, Tip.Y, A.X, A.Y, Enemy, 3.f);
			DrawLine(Tip.X, Tip.Y, B.X, B.Y, Enemy, 3.f);
			DrawLine(A.X, A.Y, B.X, B.Y, Enemy, 3.f);
		}
	}

	if (Count > 0)
	{
		DrawText(FString::Printf(TEXT("CHERUBINI: %d"), Count), Enemy, Canvas->ClipX - 260.f, 80.f, GEngine->GetLargeFont(), 1.f);
	}
}
