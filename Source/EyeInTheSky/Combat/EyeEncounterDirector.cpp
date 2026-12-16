#include "Combat/EyeEncounterDirector.h"
#include "EyeInTheSky.h"
#include "Combat/EyeEnemy.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "NavigationSystem.h"
#include "TimerManager.h"

AEyeEncounterDirector::AEyeEncounterDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	EnemyClass = AEyeEnemy::StaticClass();
	// Serve una radice: senza, un attore non ha posizione (resterebbe sempre in 0,0,0).
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Faro dell'uscita: colonna al neon, spenta finche' il piano non e' pulito.
	Beacon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beacon"));
	Beacon->SetupAttachment(RootComponent);
	Beacon->SetUsingAbsoluteLocation(true);
	Beacon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beacon->SetHiddenInGame(true);
	Beacon->CastShadow = false;
	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(Beacon);
	BeaconLight->SetIntensityUnits(ELightUnits::Candelas);
	BeaconLight->SetIntensity(8.f);
	BeaconLight->SetAttenuationRadius(700.f);
	BeaconLight->SetLightColor(FLinearColor(0.2f, 1.f, 0.6f));
	BeaconLight->SetVisibility(false);
	BeaconLight->CastShadows = false;
}

AEyeEncounterDirector* AEyeEncounterDirector::Find(const UWorld* World)
{
	TActorIterator<AEyeEncounterDirector> It(World);
	return It ? *It : nullptr;
}

void AEyeEncounterDirector::ShowExitBeacon()
{
	if (!bHasEntrance)
	{
		return;
	}
	Beacon->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
	EyeAssets::ApplyNeon(Beacon, FLinearColor(0.2f, 1.f, 0.6f), 8.f);
	Beacon->SetWorldLocation(EntranceLocation + FVector(0.f, 0.f, 150.f));
	Beacon->SetWorldScale3D(FVector(0.35f, 0.35f, 3.f));
	Beacon->SetHiddenInGame(false);
	BeaconLight->SetVisibility(true);
}

bool AEyeEncounterDirector::IsPending(const UWorld* World)
{
	for (TActorIterator<AEyeEncounterDirector> It(World); It; ++It)
	{
		if (!It->bSpawned)
		{
			return true;
		}
	}
	return false;
}

void AEyeEncounterDirector::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(RetryTimer, this, &AEyeEncounterDirector::TrySpawn, 0.5f, true, 0.5f);
}

void AEyeEncounterDirector::TrySpawn()
{
	++Attempts;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const bool bNavIdle = Nav && Nav->GetDefaultNavDataInstance() && !Nav->IsNavigationBuildInProgress();
	StableChecks = bNavIdle ? StableChecks + 1 : 0;
	const bool bNavReady = StableChecks >= 4 && Attempts >= 6; // almeno 3 s, e ferma da 2 s
	if (!bNavReady && Attempts < 60)
	{
		return; // aspetta la navmesh (al massimo ~30 s)
	}

	// Centro: il giocatore (o il PlayerStart se non c'e' ancora un pawn).
	FVector Origin = GetActorLocation();
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->GetPawn())
	{
		Origin = PC->GetPawn()->GetActorLocation();
	}
	else if (TActorIterator<APlayerStart> Start(GetWorld()); Start)
	{
		Origin = Start->GetActorLocation();
	}

	// Ingresso: il punto navigabile piu' estremo nella direzione scelta.
	APawn* PlayerPawn = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (bNavReady && bMovePlayerToEntrance && PlayerPawn)
	{
		FVector Best = Origin;
		float BestScore = -TNumericLimits<float>::Max();
		for (int32 i = 0; i < 400; ++i)
		{
			FNavLocation P;
			if (Nav->GetRandomPointInNavigableRadius(GetActorLocation(), SearchRadius, P) && P.Location.Z < GetActorLocation().Z)
			{
				const float Score = FVector::DotProduct(P.Location, EntranceDirection);
				if (Score > BestScore)
				{
					BestScore = Score;
					Best = P.Location;
				}
			}
		}
		if (BestScore > -TNumericLimits<float>::Max())
		{
			PlayerPawn->SetActorLocation(Best + FVector(0.f, 0.f, 95.f), false, nullptr, ETeleportType::TeleportPhysics);
			// guarda verso l'interno dell'edificio
			GetWorld()->GetFirstPlayerController()->SetControlRotation((-EntranceDirection).Rotation());
			Origin = Best;
		}
	}
	if (!bHasEntrance && PlayerPawn)
	{
		bHasEntrance = true;
		EntranceLocation = Origin; // punto a terra (o centro del pawn se non e' stato spostato)
		UE_LOG(LogEye, Log, TEXT("Regista: ingresso in %s"), *EntranceLocation.ToString());
	}

	// Diagnostica: dove sta la navmesh (estensione dei punti navigabili).
	if (bNavReady)
	{
		FBox NavBox(ForceInit);
		for (int32 i = 0; i < 300; ++i)
		{
			FNavLocation P;
			if (Nav->GetRandomPointInNavigableRadius(GetActorLocation(), SearchRadius, P))
			{
				NavBox += P.Location;
			}
		}
		UE_LOG(LogEye, Log, TEXT("Regista: navmesh da %s a %s, giocatore in %s, regista in %s"),
			*NavBox.Min.ToString(), *NavBox.Max.ToString(), *Origin.ToString(), *GetActorLocation().ToString());
	}

	TArray<FVector> Placed;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;

	int32 RejectFar = 0, RejectSeen = 0, RejectCrowd = 0;
	for (int32 Try = 0; Try < EnemyCount * 60 && Placed.Num() < EnemyCount; ++Try)
	{
		// Prima meta' dei tentativi: punti raggiungibili; poi anche stanze separate (porte chiuse).
		FNavLocation Point;
		const bool bGot = bNavReady && (Try < EnemyCount * 30
			? Nav->GetRandomReachablePointInRadius(Origin, SearchRadius, Point)
			: Nav->GetRandomPointInNavigableRadius(GetActorLocation(), SearchRadius, Point));
		if (!bGot)
		{
			continue;
		}
		const FVector Loc = Point.Location;
		if (FVector::Dist(Loc, Origin) < MinDistanceFromPlayer
			|| FMath::Abs(Loc.Z - Origin.Z) > 150.f) // stesso piano del giocatore
		{
			++RejectFar;
			continue;
		}
		// Nelle altre stanze: il giocatore non deve vederlo da dove parte.
		FHitResult Block;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeSpawnSight), false);
		if (PlayerPawn)
		{
			Q.AddIgnoredActor(PlayerPawn);
		}
		if (!GetWorld()->LineTraceSingleByChannel(Block, Origin + FVector(0.f, 0.f, 160.f), Loc + FVector(0.f, 0.f, 160.f), ECC_Visibility, Q))
		{
			++RejectSeen;
			continue;
		}
		bool bCrowded = false;
		for (const FVector& Other : Placed)
		{
			bCrowded |= FVector::Dist(Other, Loc) < MinDistanceBetweenEnemies;
		}
		if (bCrowded)
		{
			++RejectCrowd;
			continue;
		}
		const FRotator Facing(0.f, FMath::FRandRange(-180.f, 180.f), 0.f);
		if (GetWorld()->SpawnActor<AEyeCharacter>(EnemyClass, Loc + FVector(0.f, 0.f, 95.f), Facing, Params))
		{
			Placed.Add(Loc);
		}
	}

	bSpawned = true;
	GetWorldTimerManager().ClearTimer(RetryTimer);
	UE_LOG(LogEye, Log, TEXT("Regista: %d nemici piazzati (navmesh %s, attesa %d). Scartati: vicini/altro piano %d, in vista %d, ammassati %d."),
		Placed.Num(), bNavReady ? TEXT("pronta") : TEXT("ASSENTE"), Attempts, RejectFar, RejectSeen, RejectCrowd);
}
