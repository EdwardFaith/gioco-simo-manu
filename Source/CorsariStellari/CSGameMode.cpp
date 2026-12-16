#include "CSGameMode.h"

#include "CSEffects.h"
#include "CSHUD.h"
#include "CSPirateShip.h"
#include "CSPlayerShip.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

ACSGameMode::ACSGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	DefaultPawnClass = ACSPlayerShip::StaticClass();
	HUDClass = ACSHUD::StaticClass();
}

void ACSGameMode::RestartPlayer(AController* NewPlayer)
{
	// La mappa e' vuota (niente PlayerStart): si parte dal centro del sistema.
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, FVector::ZeroVector));
}

void ACSGameMode::BeginPlay()
{
	Super::BeginPlay();
	Rng.Initialize(FMath::Rand());
	BuildUniverse();

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	ShowMessage(TEXT("Recupera i 5 frammenti della Carta Astrale!"), 7.f);
}

bool ACSGameMode::IsFree(const FVector& Loc, float Clearance) const
{
	for (const ACSPlanet* P : Planets)
	{
		if (IsValid(P) && FVector::Dist(Loc, P->GetActorLocation()) < P->Radius + Clearance)
		{
			return false;
		}
	}
	for (const ACSFragment* F : Fragments)
	{
		if (IsValid(F) && FVector::Dist(Loc, F->GetActorLocation()) < Clearance)
		{
			return false;
		}
	}
	return true;
}

void ACSGameMode::BuildUniverse()
{
	UWorld* W = GetWorld();

	// Sole lontano e luci.
	const FVector SunLoc(110000.f, 45000.f, 12000.f);
	Sun = CSVis::SpawnAt<ACSPlanet>(W, SunLoc);
	if (Sun)
	{
		Sun->SetupStar(9000.f, FLinearColor(1.f, 0.6f, 0.25f));
	}
	if (ACSSkyRig* Sky = CSVis::SpawnAt<ACSSkyRig>(W, FVector::ZeroVector))
	{
		Sky->SetSunDirection(-SunLoc.GetSafeNormal());
	}

	// Pianeti del sistema.
	struct FPlanetDef { const TCHAR* Name; FVector Loc; float Radius; FLinearColor Color; bool bRing; FLinearColor Ring; };
	const FPlanetDef Defs[] = {
		{ TEXT("Nerea"),    FVector(14000.f, -9000.f, -500.f),  2500.f, FLinearColor(0.1f, 0.3f, 0.85f),  true,  FLinearColor(0.5f, 0.8f, 1.f) },
		{ TEXT("Vulcania"), FVector(-12000.f, 15000.f, 300.f),  3200.f, FLinearColor(0.75f, 0.22f, 0.06f), false, FLinearColor::Black },
		{ TEXT("Smeraldo"), FVector(26000.f, 16000.f, 0.f),     2000.f, FLinearColor(0.1f, 0.6f, 0.25f),  false, FLinearColor::Black },
		{ TEXT("Glaciale"), FVector(-22000.f, -16000.f, -300.f), 2800.f, FLinearColor(0.6f, 0.85f, 0.95f), true,  FLinearColor(0.9f, 0.9f, 1.f) },
		{ TEXT("Pietra"),   FVector(9000.f, 6000.f, 200.f),      900.f,  FLinearColor(0.4f, 0.37f, 0.33f), false, FLinearColor::Black },
	};
	int32 Seed = 11;
	for (const FPlanetDef& D : Defs)
	{
		if (ACSPlanet* P = CSVis::SpawnAt<ACSPlanet>(W, D.Loc))
		{
			P->Setup(D.Name, D.Radius, D.Color, D.bRing, D.Ring, D.Radius * 0.22f, Seed++);
			Planets.Add(P);
		}
	}

	// Frammenti della Carta Astrale.
	const FVector FragmentLocs[] = {
		FVector(5500.f, 2500.f, 0.f),
		FVector(14000.f, -12900.f, 0.f),
		FVector(-17850.f, -6500.f, 0.f),
		FVector(29000.f, 18800.f, 0.f),
		FVector(-12000.f, 19800.f, 0.f),
	};
	for (const FVector& L : FragmentLocs)
	{
		if (ACSFragment* F = CSVis::SpawnAt<ACSFragment>(W, L))
		{
			Fragments.Add(F);
		}
	}
	FragmentsTotal = Fragments.Num();

	// Fascia di asteroidi ad anello + ammasso attorno al terzo frammento.
	auto AddAsteroid = [this, W](const FVector& L, float R)
	{
		if (!IsFree(L, R + 900.f))
		{
			return;
		}
		if (ACSAsteroid* A = CSVis::SpawnAt<ACSAsteroid>(W, L))
		{
			A->Setup(R, Rng);
			Asteroids.Add(A);
		}
	};
	for (int32 i = 0; i < 170; ++i)
	{
		const float Angle = Rng.FRandRange(0.f, 2.f * PI);
		const float Dist = Rng.FRandRange(17000.f, 21500.f);
		AddAsteroid(FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, Rng.FRandRange(-500.f, 500.f)), Rng.FRandRange(150.f, 650.f));
	}
	for (int32 i = 0; i < 25; ++i)
	{
		const FVector2D R = FMath::RandPointInCircle(3000.f);
		AddAsteroid(FragmentLocs[2] + FVector(R.X, R.Y, Rng.FRandRange(-300.f, 300.f)), Rng.FRandRange(150.f, 450.f));
	}

	// Primi pirati.
	SpawnPirate(FVector(13000.f, 4000.f, 0.f));
	SpawnPirate(FVector(-9000.f, -10000.f, 0.f));
	SpawnPirate(FVector(21000.f, -2000.f, 0.f));
}

ACSPirateShip* ACSGameMode::SpawnPirate(const FVector& Loc, bool bFlagship)
{
	ACSPirateShip* P = CSVis::SpawnAt<ACSPirateShip>(GetWorld(), Loc, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f));
	if (P)
	{
		if (bFlagship)
		{
			P->MakeFlagship();
		}
		Pirates.Add(P);
	}
	return P;
}

void ACSGameMode::SpawnTreasurePlanet()
{
	const FVector Loc(-36000.f, 30000.f, 0.f);
	TreasurePlanet = CSVis::SpawnAt<ACSPlanet>(GetWorld(), Loc);
	if (TreasurePlanet)
	{
		TreasurePlanet->SetupTreasure(4000.f);
		Planets.Add(TreasurePlanet);
	}
	// I guardiani del tesoro.
	SpawnPirate(Loc + FVector(7000.f, -3000.f, 0.f), true);
	SpawnPirate(Loc + FVector(5000.f, -7000.f, 0.f));
	SpawnPirate(Loc + FVector(8000.f, 2000.f, 0.f));
}

FVector ACSGameMode::GetGravityAt(const FVector& Loc) const
{
	FVector Acc = FVector::ZeroVector;
	for (const ACSPlanet* P : Planets)
	{
		if (!IsValid(P) || P->Gravity <= 0.f)
		{
			continue;
		}
		const FVector D = P->GetActorLocation() - Loc;
		const float Dist = FMath::Max(D.Size(), P->Radius);
		if (Dist < P->Radius * 5.f)
		{
			Acc += D.GetSafeNormal() * P->Gravity * FMath::Square(P->Radius / Dist);
		}
	}
	return Acc;
}

void ACSGameMode::ShowMessage(const FString& InMessage, float Duration)
{
	Message = InMessage;
	MessageTime = Duration;
}

ACSPlayerShip* ACSGameMode::GetPlayerShip() const
{
	return Cast<ACSPlayerShip>(UGameplayStatics::GetPlayerPawn(this, 0));
}

bool ACSGameMode::GetObjective(FVector& OutLocation, FString& OutLabel) const
{
	if (IsValid(TreasurePlanet))
	{
		OutLocation = TreasurePlanet->GetActorLocation();
		OutLabel = TEXT("AURELIA");
		return true;
	}
	const ACSPlayerShip* P = GetPlayerShip();
	const FVector From = P ? P->GetActorLocation() : FVector::ZeroVector;
	float Best = TNumericLimits<float>::Max();
	bool bFound = false;
	for (const ACSFragment* F : Fragments)
	{
		if (!IsValid(F))
		{
			continue;
		}
		const float D = FVector::DistSquared(From, F->GetActorLocation());
		if (D < Best)
		{
			Best = D;
			OutLocation = F->GetActorLocation();
			bFound = true;
		}
	}
	OutLabel = TEXT("FRAMMENTO");
	return bFound;
}

void ACSGameMode::OnFragmentCollected(ACSFragment* Fragment)
{
	if (!Fragment || !Fragments.Contains(Fragment))
	{
		return;
	}
	Fragments.Remove(Fragment);
	ACSFlash::Spawn(GetWorld(), Fragment->GetActorLocation(), 200.f, 2500.f, 0.8f, FLinearColor(0.3f, 0.9f, 1.f), 6.f, 6000.f);
	Fragment->Destroy();

	++FragmentsFound;
	Score += 250;
	if (ACSPlayerShip* P = GetPlayerShip())
	{
		P->Heal(25.f);
		P->Energy = P->MaxEnergy;
	}

	if (FragmentsFound >= FragmentsTotal)
	{
		SpawnTreasurePlanet();
		ShowMessage(TEXT("La Carta Astrale e' completa! Rotta verso AURELIA, il pianeta perduto!"), 8.f);
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("Frammento recuperato! (%d / %d)  I pirati ti danno la caccia..."), FragmentsFound, FragmentsTotal), 5.f);
	}
}

void ACSGameMode::OnShipDestroyed(ACSShip* Ship)
{
	if (ACSPirateShip* Pirate = Cast<ACSPirateShip>(Ship))
	{
		Pirates.Remove(Pirate);
		++PiratesSunk;
		Score += Pirate->bFlagship ? 600 : 100;
		ShowMessage(Pirate->bFlagship ? TEXT("L'ammiraglia pirata e' affondata!") : TEXT("Nave pirata affondata! +100"), 3.f);
	}
	else if (Phase == ECSPhase::Playing)
	{
		Phase = ECSPhase::Lost;
		EndTime = PlayTime;
		ShowMessage(TEXT("La Cometa Errante e' andata in pezzi..."), 1000.f);
	}
}

void ACSGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bPaused = UGameplayStatics::IsGamePaused(this);
	if (PC)
	{
		if (Phase == ECSPhase::Playing && PC->WasInputKeyJustPressed(EKeys::Escape))
		{
			UGameplayStatics::SetGamePaused(this, !bPaused);
			return;
		}
		if (bPaused || Phase != ECSPhase::Playing)
		{
			if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right))
			{
				UGameplayStatics::SetGamePaused(this, false);
				UGameplayStatics::OpenLevel(this, FName(TEXT("Spazio")));
				return;
			}
			if (PC->WasInputKeyJustPressed(EKeys::X) || (Phase != ECSPhase::Playing && PC->WasInputKeyJustPressed(EKeys::Escape)))
			{
				UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
				return;
			}
		}
	}
	if (bPaused)
	{
		return;
	}

	MessageTime -= DeltaSeconds;
	if (Phase != ECSPhase::Playing)
	{
		return;
	}
	PlayTime += DeltaSeconds;

	ACSPlayerShip* Player = GetPlayerShip();
	Pirates.RemoveAll([](const TObjectPtr<ACSPirateShip>& S) { return !IsValid(S) || S->bDead; });

	if (Player && !Player->bDead)
	{
		const FVector PLoc = Player->GetActorLocation();

		// Rinforzi pirati: piu' frammenti trovi, piu' navi ti inseguono.
		const int32 Wanted = 3 + FragmentsFound + (TreasurePlanet ? 1 : 0);
		if (Pirates.Num() < Wanted)
		{
			RespawnTimer -= DeltaSeconds;
			if (RespawnTimer <= 0.f)
			{
				RespawnTimer = FMath::Max(5.f, 13.f - FragmentsFound * 1.5f);
				for (int32 Try = 0; Try < 10; ++Try)
				{
					const float Angle = Rng.FRandRange(0.f, 2.f * PI);
					const FVector L = PLoc + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Rng.FRandRange(10000.f, 13000.f);
					if (IsFree(L, 2500.f) && L.Size2D() < WorldRadius)
					{
						SpawnPirate(FVector(L.X, L.Y, 0.f));
						break;
					}
				}
			}
		}

		// Arrivo su Aurelia = vittoria.
		if (IsValid(TreasurePlanet) && FVector::Dist(PLoc, TreasurePlanet->GetActorLocation()) < TreasurePlanet->Radius + 1600.f)
		{
			Phase = ECSPhase::Won;
			EndTime = PlayTime;
			Score += 1000 + FMath::Max(0, FMath::RoundToInt((600.f - PlayTime) * 2.f));
			ShowMessage(TEXT("Hai trovato il tesoro di Aurelia!"), 1000.f);
		}

		// Confine del sistema.
		if (PLoc.Size2D() > WorldRadius)
		{
			Player->Drift += -PLoc.GetSafeNormal2D() * 2500.f * DeltaSeconds;
			if (MessageTime < 0.5f)
			{
				ShowMessage(TEXT("Oltre questo punto c'e' solo il vuoto. Torna indietro!"), 1.5f);
			}
		}
	}
}
