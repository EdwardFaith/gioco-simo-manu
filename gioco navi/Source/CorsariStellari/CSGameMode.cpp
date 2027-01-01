#include "CSGameMode.h"

#include "CSBoarding.h"
#include "CSEffects.h"
#include "CSHUD.h"
#include "CSPirateShip.h"
#include "CSPlayerShip.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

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
	PlayerShip = NewPlayer ? Cast<ACSPlayerShip>(NewPlayer->GetPawn()) : nullptr;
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
	ShowMessage(TEXT("Recupera i 5 frammenti della Carta Astrale!   (F: lascia il timone e cammina sulla nave)"), 8.f);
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
	const float K = CSWorld;

	// Sole lontano e luci.
	const FVector SunLoc = FVector(110000.f, 45000.f, 12000.f) * K;
	Sun = CSVis::SpawnAt<ACSPlanet>(W, SunLoc);
	if (Sun)
	{
		Sun->SetupStar(9000.f * K, FLinearColor(1.f, 0.6f, 0.25f));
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
		if (ACSPlanet* P = CSVis::SpawnAt<ACSPlanet>(W, D.Loc * K))
		{
			P->Setup(D.Name, D.Radius * K, D.Color, D.bRing, D.Ring, D.Radius * K * 0.22f, Seed++);
			Planets.Add(P);
		}
	}

	// Frammenti della Carta Astrale.
	const FVector FragmentLocs[] = {
		FVector(5500.f, 2500.f, 0.f) * K,
		FVector(14000.f, -12900.f, 0.f) * K,
		FVector(-17850.f, -6500.f, 0.f) * K,
		FVector(29000.f, 18800.f, 0.f) * K,
		FVector(-12000.f, 19800.f, 0.f) * K,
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
	auto AddAsteroid = [this, W, K](const FVector& L, float R)
	{
		if (!IsFree(L, R + 900.f * K))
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
		const float Dist = Rng.FRandRange(17000.f, 21500.f) * K;
		AddAsteroid(FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, Rng.FRandRange(-500.f, 500.f) * K), Rng.FRandRange(150.f, 650.f) * K);
	}
	for (int32 i = 0; i < 25; ++i)
	{
		const FVector2D R = FMath::RandPointInCircle(3000.f * K);
		AddAsteroid(FragmentLocs[2] + FVector(R.X, R.Y, Rng.FRandRange(-300.f, 300.f) * K), Rng.FRandRange(150.f, 450.f) * K);
	}

	// Primi pirati.
	SpawnPirate(FVector(13000.f, 4000.f, 0.f) * K);
	SpawnPirate(FVector(-9000.f, -10000.f, 0.f) * K);
	SpawnPirate(FVector(21000.f, -2000.f, 0.f) * K);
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
	const float K = CSWorld;
	const FVector Loc = FVector(-36000.f, 30000.f, 0.f) * K;
	TreasurePlanet = CSVis::SpawnAt<ACSPlanet>(GetWorld(), Loc);
	if (TreasurePlanet)
	{
		TreasurePlanet->SetupTreasure(4000.f * K);
		Planets.Add(TreasurePlanet);
	}
	// I guardiani del tesoro.
	SpawnPirate(Loc + FVector(7000.f, -3000.f, 0.f) * K, true);
	SpawnPirate(Loc + FVector(5000.f, -7000.f, 0.f) * K);
	SpawnPirate(Loc + FVector(8000.f, 2000.f, 0.f) * K);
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
	if (IsValid(PlayerShip))
	{
		return PlayerShip;
	}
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
	ACSFlash::Spawn(GetWorld(), Fragment->GetActorLocation(), 2000.f, 25000.f, 0.8f, FLinearColor(0.3f, 0.9f, 1.f), 6.f, 60000.f);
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
		EndReason = TEXT("La Cometa Errante e' andata in pezzi tra le stelle.");
		ShowMessage(TEXT("La Cometa Errante e' andata in pezzi..."), 1000.f);
	}
}

// ================================================================ Timone e ciurma

bool ACSGameMode::IsOnFoot() const
{
	return IsValid(Captain);
}

void ACSGameMode::LeaveHelm()
{
	ACSPlayerShip* P = GetPlayerShip();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!P || !PC || IsOnFoot())
	{
		return;
	}
	const FVector Feet = P->DeckPoint(ACSShip::HelmStand);
	const float Yaw = P->GetActorRotation().Yaw;
	Captain = CSVis::SpawnAt<ACSBoarder>(GetWorld(), Feet + FVector(0.f, 0.f, 100.f), FRotator(0.f, Yaw, 0.f));
	if (!Captain)
	{
		return;
	}
	Captain->Health = P->CaptainHealth;
	Captain->MaxHealth = P->CaptainMaxHealth;
	P->SetFirstPerson(false);
	PC->Possess(Captain);
	Captain->PlaceCaptain(Feet, Yaw);
	ShowMessage(TEXT("A piedi sul ponte. F vicino a cannoni, timone, stiva e cabina per usarli."), 4.f);
}

void ACSGameMode::TakeHelm()
{
	ACSPlayerShip* P = GetPlayerShip();
	if (!P || !IsOnFoot())
	{
		return;
	}
	if (IsBoarding())
	{
		ShowMessage(TEXT("Prima finisci l'arrembaggio (B)!"), 2.f);
		return;
	}
	APlayerController* PC = Cast<APlayerController>(Captain->GetController());
	P->CaptainHealth = Captain->Health;
	bShowEquip = false;
	bShowInventory = false;
	Captain->Destroy();
	Captain = nullptr;
	if (PC)
	{
		PC->Possess(P);
	}
	P->SetFirstPerson(true);
}

void ACSGameMode::SpawnDeckhand(int32 Slot)
{
	ACSPlayerShip* P = GetPlayerShip();
	if (!P || P->Cannons.Num() == 0)
	{
		return;
	}
	const FCSCannon& Cn = P->Cannons[Slot % P->Cannons.Num()];
	const FVector Local = Cn.Stand + FVector(6.f, 0.f, 0.f);
	const float LocalYaw = Cn.Side * 90.f;
	ACSCrewman* C = CSVis::SpawnAt<ACSCrewman>(GetWorld(), P->DeckPoint(Local) + FVector(0.f, 0.f, 100.f));
	if (!C)
	{
		return;
	}
	C->Setup(0, Slot % 2 == 1, false);
	C->HomeShip = P;
	C->HomeLocal = Local;
	C->HomeYaw = LocalYaw;
	C->PlaceAt(P->DeckPoint(Local), P->GetActorRotation().Yaw + LocalYaw);
	Crew.Add(C);
}

// ================================================================ Partita

void ACSGameMode::RunTestOptions()
{
	ACSPlayerShip* P = GetPlayerShip();
	if (!P)
	{
		return;
	}
	const TCHAR* Cmd = FCommandLine::Get();
	const float Yaw = P->GetActorRotation().Yaw;
	if (FParse::Param(Cmd, TEXT("testhelm")))
	{
		P->SetFirstPerson(true);
	}
	if (FParse::Param(Cmd, TEXT("testhold")))
	{
		P->Inv.AddLoot(0, 6);
		P->Inv.AddLoot(1, 4);
		P->Inv.AddLoot(3, 5);
		P->RefreshInterior();
	}
	const bool bFoot = FParse::Param(Cmd, TEXT("testfoot")) || FParse::Param(Cmd, TEXT("testcannon")) || FParse::Param(Cmd, TEXT("testhold"))
		|| FParse::Param(Cmd, TEXT("testcabin")) || FParse::Param(Cmd, TEXT("testequip")) || FParse::Param(Cmd, TEXT("testdeck"));
	if (bFoot)
	{
		LeaveHelm();
	}
	if (!IsOnFoot())
	{
		if (FParse::Param(Cmd, TEXT("testboard")) && Pirates.Num() > 0)
		{
			StartBoarding(Pirates[0]);
		}
		return;
	}
	if (FParse::Param(Cmd, TEXT("testcannon")))
	{
		Captain->ManCannon(5);
	}
	else if (FParse::Param(Cmd, TEXT("testhold")))
	{
		Captain->PlaceCaptain(P->DeckPoint(FVector(-92.f, 6.f, ACSShip::HoldFloor)), Yaw + 175.f);
	}
	else if (FParse::Param(Cmd, TEXT("testcabin")) || FParse::Param(Cmd, TEXT("testequip")))
	{
		Captain->PlaceCaptain(P->DeckPoint(FVector(-172.f, -8.f, ACSShip::DeckHeight)), Yaw + 130.f);
		bShowEquip = FParse::Param(Cmd, TEXT("testequip"));
	}
	else if (FParse::Param(Cmd, TEXT("testdeck")))
	{
		Captain->PlaceCaptain(P->DeckPoint(FVector(150.f, 30.f, ACSShip::DeckHeight)), Yaw + 190.f);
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
			if (bShowEquip || bShowInventory)
			{
				bShowEquip = false;
				bShowInventory = false;
				return;
			}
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

	// -testshot: salva screenshot della sola finestra di gioco (Saved/Screenshots) a 5 e 9 secondi.
	static int32 ShotsDone = 0;
	if (ShotsDone < 2 && FParse::Param(FCommandLine::Get(), TEXT("testshot")) && GetWorld()->GetRealTimeSeconds() > 5.f + ShotsDone * 4.f)
	{
		++ShotsDone;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("test%d.png"), ShotsDone), true, false);
	}
	LootReportTime -= DeltaSeconds;
	BoardingCooldown -= DeltaSeconds;
	Crew.RemoveAll([](const TObjectPtr<ACSCrewman>& C) { return !IsValid(C) || C->bDead; });
	if (PC && (PC->WasInputKeyJustPressed(EKeys::I) || PC->WasInputKeyJustPressed(EKeys::Tab) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)))
	{
		bShowInventory = !bShowInventory;
	}
	if (Phase != ECSPhase::Playing)
	{
		return;
	}
	PlayTime += DeltaSeconds;

	ACSPlayerShip* Player = GetPlayerShip();

	// La ciurma prende posto ai cannoni della Cometa.
	if (!bDeckhandsSpawned && Player && PlayTime > 0.3f)
	{
		bDeckhandsSpawned = true;
		for (int32 i = 0; i < Player->Inv.Crew; ++i)
		{
			SpawnDeckhand(i);
		}
	}

	// Opzioni di test da riga di comando (vedi README).
	static bool bTestDone = false;
	if (!bTestDone && PlayTime > 2.f)
	{
		bTestDone = true;
		RunTestOptions();
	}

	Pirates.RemoveAll([](const TObjectPtr<ACSPirateShip>& S) { return !IsValid(S) || S->bDead; });

	if (Player && !Player->bDead)
	{
		const float K = CSWorld;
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
					const FVector L = PLoc + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Rng.FRandRange(15000.f, 19000.f) * K;
					if (IsFree(L, 2500.f * K) && L.Size2D() < WorldRadius)
					{
						SpawnPirate(FVector(L.X, L.Y, 0.f));
						break;
					}
				}
			}
		}

		// Arrivo su Aurelia = vittoria.
		if (IsValid(TreasurePlanet) && FVector::Dist(PLoc, TreasurePlanet->GetActorLocation()) < TreasurePlanet->Radius + Player->Radius + 1600.f * K)
		{
			Phase = ECSPhase::Won;
			EndTime = PlayTime;
			Score += 1000 + FMath::Max(0, FMath::RoundToInt((600.f - PlayTime) * 2.f));
			ShowMessage(TEXT("Hai trovato il tesoro di Aurelia!"), 1000.f);
		}

		// Confine del sistema.
		if (PLoc.Size2D() > WorldRadius)
		{
			Player->Drift += -PLoc.GetSafeNormal2D() * 2500.f * K * DeltaSeconds;
			if (MessageTime < 0.5f)
			{
				ShowMessage(TEXT("Oltre questo punto c'e' solo il vuoto. Torna indietro!"), 1.5f);
			}
		}
	}
}

// ================================================================ Arrembaggio

bool ACSGameMode::IsBoarding() const
{
	return IsValid(BoardedShip) && IsValid(Captain);
}

ACSPirateShip* ACSGameMode::FindBoardTarget() const
{
	const ACSPlayerShip* P = GetPlayerShip();
	if (!P || P->bDead || IsBoarding() || BoardingCooldown > 0.f || Phase != ECSPhase::Playing)
	{
		return nullptr;
	}
	ACSPirateShip* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	for (ACSPirateShip* T : Pirates)
	{
		if (!IsValid(T) || T->bDead || T->bGrappled)
		{
			continue;
		}
		const float D = FVector::Dist2D(T->GetActorLocation(), P->GetActorLocation());
		if (D < P->Radius + T->Radius + 6000.f && D < BestDist)
		{
			BestDist = D;
			Best = T;
		}
	}
	return Best;
}

int32 ACSGameMode::CountCrew(int32 InTeam) const
{
	int32 N = 0;
	for (const ACSCrewman* C : Crew)
	{
		if (IsValid(C) && !C->bDead && C->Team == InTeam && (InTeam == 1 || C->bBoarding))
		{
			++N;
		}
	}
	return N;
}

void ACSGameMode::StartBoarding(ACSPirateShip* Target)
{
	ACSPlayerShip* P = GetPlayerShip();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!P || !PC || !IsValid(Target) || IsBoarding())
	{
		return;
	}
	UWorld* W = GetWorld();
	bShowEquip = false;

	// Affianca la nave pirata alla Cometa e aggancia entrambe.
	const FVector Right = P->GetActorRightVector();
	const float Side = FVector::DotProduct(Target->GetActorLocation() - P->GetActorLocation(), Right) >= 0.f ? 1.f : -1.f;
	BoardSide = Side;
	P->SetGrappled(true);
	const float Gap = P->GetHalfBeam() + Target->GetHalfBeam() + 200.f;
	Target->SetActorRotation(P->GetActorRotation());
	Target->SetActorLocation(P->GetActorLocation() + Right * Side * Gap);
	Target->SetGrappled(true);
	BoardedShip = Target;
	BoardingCooldown = 1.f;

	// Rampini: corde luminose tra le due navi.
	for (float X : { -120.f, -20.f, 80.f, 170.f })
	{
		ACSBeam::Spawn(W, P->DeckPoint(FVector(X, Side * 64.f, 39.f)), Target->DeckPoint(FVector(X * 0.9f, -Side * 64.f, 39.f)),
			FLinearColor(1.f, 0.8f, 0.4f), 0.06f, 2.f);
	}

	// Il capitano salta sul ponte nemico.
	const FVector BoardFeet = Target->DeckPoint(FVector(-40.f, -Side * 45.f, ACSShip::DeckHeight));
	const float FaceYaw = (Right * Side).Rotation().Yaw;
	if (!IsOnFoot())
	{
		Captain = CSVis::SpawnAt<ACSBoarder>(W, BoardFeet + FVector(0.f, 0.f, 100.f), FRotator(0.f, FaceYaw, 0.f));
		if (!Captain)
		{
			P->SetGrappled(false);
			Target->SetGrappled(false);
			BoardedShip = nullptr;
			return;
		}
		Captain->Health = P->CaptainHealth;
		P->SetFirstPerson(false);
		PC->Possess(Captain);
	}
	else
	{
		Captain->LeaveCannon();
	}
	Captain->PlaceCaptain(BoardFeet, FaceYaw);

	// La tua ciurma (fino a 4) salta con te.
	int32 Allies = 0;
	for (ACSCrewman* C : Crew)
	{
		if (IsValid(C) && C->Team == 0 && Allies < 4)
		{
			C->bBoarding = true;
			C->PlaceAt(Target->DeckPoint(FVector(-90.f + Allies * 25.f, -Side * 38.f, ACSShip::DeckHeight)), FaceYaw);
			++Allies;
		}
	}

	// L'equipaggio pirata: piu' la nave e' integra, piu' sono.
	const float HealthFrac = Target->Health / Target->MaxHealth;
	const int32 Enemies = 2 + FMath::CeilToInt(HealthFrac * 3.f) + (Target->bFlagship ? 3 : 0);
	for (int32 i = 0; i < Enemies; ++i)
	{
		const float X = Rng.FRandRange(-120.f, 170.f);
		const float Y = Rng.FRandRange(12.f, 48.f) * Side;
		const FVector Feet = Target->DeckPoint(FVector(X, Y, ACSShip::DeckHeight));
		if (ACSCrewman* C = CSVis::SpawnAt<ACSCrewman>(W, Feet + FVector(0.f, 0.f, 100.f), FRotator(0.f, FaceYaw + 180.f, 0.f)))
		{
			C->Setup(1, Rng.FRand() < 0.4f, Target->bFlagship && i < 2);
			C->bBoarding = true;
			C->PlaceAt(Feet, FaceYaw + 180.f);
			Crew.Add(C);
		}
	}
	ShowMessage(FString::Printf(TEXT("All'arrembaggio! %d pirati sul ponte nemico"), Enemies), 4.f);
}

void ACSGameMode::EndBoarding()
{
	if (!IsBoarding())
	{
		return;
	}
	const int32 EnemiesLeft = CountCrew(1);
	ACSPirateShip* Target = BoardedShip;
	ACSPlayerShip* P = GetPlayerShip();

	// I pirati restano sulla loro nave; la tua ciurma torna ai cannoni.
	for (ACSCrewman* C : Crew)
	{
		if (!IsValid(C))
		{
			continue;
		}
		if (C->Team == 1)
		{
			C->Destroy();
		}
		else if (C->bBoarding)
		{
			C->bBoarding = false;
			if (C->HomeShip.IsValid())
			{
				C->PlaceAt(C->HomeShip->DeckPoint(C->HomeLocal), C->HomeShip->GetActorRotation().Yaw + C->HomeYaw);
			}
		}
	}
	Crew.RemoveAll([](const TObjectPtr<ACSCrewman>& C) { return !IsValid(C) || C->Team == 1; });
	BoardedShip = nullptr;
	BoardingCooldown = 1.f;
	if (!P)
	{
		return;
	}

	// Il capitano torna sul ponte della Cometa (se non ci e' gia' saltato da solo).
	const UPrimitiveComponent* Base = Cast<UPrimitiveComponent>(Captain->GetCharacterMovement()->GetMovementBaseObject());
	if (!Base || Base->GetOwner() != P)
	{
		Captain->PlaceCaptain(P->DeckPoint(FVector(-60.f, BoardSide * 40.f, ACSShip::DeckHeight)), P->GetActorRotation().Yaw);
	}
	P->SetGrappled(false);

	if (EnemiesLeft == 0 && IsValid(Target))
	{
		// Bottino nella stiva.
		FCSInventory& Inv = P->Inv;
		const TArray<FCSLootType>& Types = FCSInventory::LootTypes();
		const int32 Kinds = Target->bFlagship ? 4 : Rng.RandRange(2, 3);
		LootReport.Reset();
		bool bFull = false;
		for (int32 k = 0; k < Kinds; ++k)
		{
			int32 Type = Rng.RandRange(0, Types.Num() - 1);
			if (Type == Types.Num() - 1 && !Target->bFlagship && Rng.FRand() < 0.6f)
			{
				Type = 0;   // la bussola antica e' rara
			}
			const int32 Count = Rng.RandRange(2, 6) * (Target->bFlagship ? 2 : 1);
			const int32 Added = Inv.AddLoot(Type, Count);
			if (Added > 0)
			{
				LootReport += FString::Printf(TEXT("+%d %s   "), Added, *Types[Type].Name);
			}
			bFull |= Added < Count;
		}
		const int32 Balls = FMath::Min(Inv.MaxCannonballs - Inv.Cannonballs, Rng.RandRange(6, 10));
		Inv.Cannonballs += Balls;
		LootReport += FString::Printf(TEXT("+%d palle di cannone   "), Balls);
		// A volte nella stiva nemica c'e' anche equipaggiamento nuovo.
		if (Target->bFlagship || Rng.FRand() < 0.65f)
		{
			const FString Gear = Inv.UnlockRandomGear(Rng);
			if (!Gear.IsEmpty())
			{
				LootReport += FString::Printf(TEXT("NUOVO: %s (armadio in cabina)   "), *Gear);
			}
		}
		if (bFull)
		{
			LootReport += TEXT("(stiva piena!)");
		}
		LootReportTime = 9.f;
		Inv.Ammo = FMath::Min(Inv.MaxAmmo, Inv.Ammo + 15);
		Inv.Medkits += 1;
		FString Recruit;
		if (Inv.Crew < Inv.MaxCrew)
		{
			SpawnDeckhand(Inv.Crew);
			++Inv.Crew;
			Recruit = TEXT(" Un prigioniero si unisce alla ciurma!");
		}
		P->Heal(30.f);
		P->RefreshInterior();
		Score += Target->bFlagship ? 600 : 300;
		ShowMessage(FString::Printf(TEXT("Nave catturata! Bottino nella stiva.%s"), *Recruit), 5.f);
		// La nave catturata viene affondata (non lasciamo navi ai pirati).
		Target->SetGrappled(false);
		Target->TakeCannonHit(100000.f);
	}
	else if (IsValid(Target))
	{
		Target->SetGrappled(false);
		ShowMessage(TEXT("Ritirata! La nave pirata si sgancia."), 3.f);
	}
}

void ACSGameMode::OnCrewmanDied(ACSCrewman* Crewman)
{
	Crew.Remove(Crewman);
	if (!Crewman)
	{
		return;
	}
	if (Crewman->Team == 0)
	{
		if (ACSPlayerShip* P = GetPlayerShip())
		{
			P->Inv.Crew = FMath::Max(0, P->Inv.Crew - 1);
		}
		ShowMessage(TEXT("Hai perso un uomo della ciurma!"), 2.5f);
	}
	else if (CountCrew(1) == 0 && IsBoarding())
	{
		ShowMessage(TEXT("Ponte libero! Premi B per prendere il bottino e tornare a bordo."), 8.f);
	}
}

void ACSGameMode::OnBoarderDied()
{
	if (Phase != ECSPhase::Playing)
	{
		return;
	}
	Phase = ECSPhase::Lost;
	EndTime = PlayTime;
	EndReason = IsBoarding() ? TEXT("Sei caduto durante l'arrembaggio.") : TEXT("Il capitano e' caduto.");
	ShowMessage(TEXT("Il capitano e' caduto..."), 1000.f);
}
