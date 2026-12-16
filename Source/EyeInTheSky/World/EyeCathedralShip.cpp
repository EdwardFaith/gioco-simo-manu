#include "World/EyeCathedralShip.h"
#include "EyeInTheSky.h"
#include "Core/EyeAssets.h"
#include "Core/EyePlayerController.h"
#include "Flight/EyeEnemyFighter.h"
#include "Flight/EyeShip.h"
#include "Roguelite/EyeDiscountStation.h"
#include "Roguelite/EyeRunCarrier.h"
#include "World/EyePlanet.h"
#include "EngineUtils.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"

namespace
{
	UHierarchicalInstancedStaticMeshComponent* MakeLayer(AActor* Owner, const TCHAR* Name, USceneComponent* Parent)
	{
		UHierarchicalInstancedStaticMeshComponent* C = Owner->CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
		if (Parent)
		{
			C->SetupAttachment(Parent);
		}
		C->SetCollisionProfileName(TEXT("BlockAll"));
		C->bNeverDistanceCull = true;
		return C;
	}
}

AEyeCathedralShip::AEyeCathedralShip()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	Stone = MakeLayer(this, TEXT("Stone"), nullptr);
	RootComponent = Stone;
	Gold = MakeLayer(this, TEXT("Gold"), Stone);
	Windows = MakeLayer(this, TEXT("Windows"), Stone);
	Engines = MakeLayer(this, TEXT("Engines"), Stone);
	Windows->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Engines->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEyeCathedralShip::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();
}

void AEyeCathedralShip::BeginPlay()
{
	Super::BeginPlay();
	Build();
	NextPatrol = FirstPatrolDelay;

	// Gia' ripulita in questa run (sei tornato dall'abbordaggio)?
	if (const UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this);
		Carrier && Carrier->State.bActive && Carrier->State.PurifiedCathedrals.Contains(GetName()))
	{
		Purify();
	}
}

void AEyeCathedralShip::Purify()
{
	bPurified = true;
	// Vetrate color sangue rappreso, motori spenti: e' una carcassa alla deriva.
	EyeAssets::ApplyNeon(Windows, FLinearColor(0.3f, 0.01f, 0.01f), 0.7f);
	Engines->SetHiddenInGame(true);
	UE_LOG(LogEye, Log, TEXT("%s e' purificata: spenta."), *GetName());
}

AEyeCathedralShip* AEyeCathedralShip::FindBoardable(const UWorld* World, const FVector& Location)
{
	for (TActorIterator<AEyeCathedralShip> It(World); It; ++It)
	{
		const float Range = It->Unit * (It->Bays + 8);
		if (!It->bPurified && FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(Range))
		{
			return *It;
		}
	}
	return nullptr;
}

void AEyeCathedralShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	Fighters.RemoveAll([](const TWeakObjectPtr<AEyeEnemyFighter>& F) { return !F.IsValid() || F->IsDead(); });
	if (bPurified)
	{
		return;
	}

	// Solo se Edward e' in nave, vivo e fuori dal negozio.
	AEyePlayerController* PC = Cast<AEyePlayerController>(GetWorld()->GetFirstPlayerController());
	AEyeShip* Ship = PC ? Cast<AEyeShip>(PC->GetPawn()) : nullptr;
	if (!Ship || Ship->IsDestroyed() || PC->IsPlayerDead() || PC->GetShopStation())
	{
		return;
	}
	const FVector ShipLoc = Ship->GetActorLocation();
	for (TActorIterator<AEyeDiscountStation> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared(It->GetActorLocation(), ShipLoc) < FMath::Square(40000.f))
		{
			NextPatrol = FMath::Max(NextPatrol, Clock + 10.f); // zona neutrale: niente agguati appena esci
			return;
		}
	}

	// Vicino alla cattedrale: l'hangar a prua lancia ondate.
	const float Dist = FVector::Dist(ShipLoc, GetActorLocation());
	if (Dist < LaunchRange)
	{
		if (Clock >= NextWave && Fighters.Num() < MaxFighters)
		{
			const FVector Bow = GetActorTransform().TransformPosition(FVector((Bays + 7) * Unit, 0.f, 0.f));
			for (AEyeEnemyFighter* F : AEyeEnemyFighter::SpawnSquad(GetWorld(), Bow, ShipLoc, WaveSize, 20000.f))
			{
				Fighters.Add(F);
			}
			NextWave = Clock + WaveCooldown;
			PC->ShowMessage(TEXT("La cattedrale apre l'hangar: CHERUBINI IN ARRIVO"), 3.f);
		}
		return;
	}

	// Lontano: pattuglie, ma solo dalla cattedrale piu' vicina e una alla volta.
	for (TActorIterator<AEyeCathedralShip> It(GetWorld()); It; ++It)
	{
		if (*It != this && !It->bPurified && FVector::DistSquared(It->GetActorLocation(), ShipLoc) < FMath::Square(Dist))
		{
			NextPatrol = FMath::Max(NextPatrol, Clock + 15.f);
			return;
		}
	}
	if (Clock >= NextPatrol && AEyeEnemyFighter::CountAlive(GetWorld()) == 0)
	{
		SendPatrol(Ship);
	}
}

void AEyeCathedralShip::SendPatrol(AEyeShip* Ship)
{
	// Arrivano davanti a te (di lato, non alle spalle), sempre un po' di piu'.
	const FVector ShipLoc = Ship->GetActorLocation();
	FVector Dir = (Ship->GetActorForwardVector() * 0.8f + FMath::VRand() * 0.6f).GetSafeNormal();
	FVector Center = ShipLoc + Dir * 40000.f;
	float Altitude = 0.f;
	if (AEyePlanet::FindNearest(GetWorld(), Center, &Altitude) && Altitude < 8000.f)
	{
		Center = ShipLoc + Ship->GetActorUpVector() * 40000.f; // non dentro un pianeta
	}
	const int32 Count = FMath::Min(2 + PatrolsSent, 4);
	for (AEyeEnemyFighter* F : AEyeEnemyFighter::SpawnSquad(GetWorld(), Center, ShipLoc, Count, 18000.f))
	{
		Fighters.Add(F);
	}
	++PatrolsSent;
	NextPatrol = Clock + PatrolInterval * FMath::FRandRange(0.8f, 1.25f);

	if (AEyePlayerController* PC = Cast<AEyePlayerController>(Ship->GetController()))
	{
		PC->ShowMessage(FString::Printf(TEXT("La flotta di Dio ti ha trovato: %d CHERUBINI IN ARRIVO"), Count), 3.f);
	}
	UE_LOG(LogEye, Log, TEXT("%s manda una pattuglia di %d Cherubini."), *GetName(), Count);
}

void AEyeCathedralShip::Build()
{
	Stone->ClearInstances();
	Gold->ClearInstances();
	Windows->ClearInstances();
	Engines->ClearInstances();

	Stone->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	Gold->SetStaticMesh(EyeAssets::Shape(TEXT("Cone")));
	Windows->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	Engines->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
	EyeAssets::ApplySurface(Stone, FLinearColor(0.78f, 0.74f, 0.65f), 0.55f, 0.f);
	EyeAssets::ApplySurface(Gold, FLinearColor(1.f, 0.72f, 0.25f), 0.2f, 1.f);
	EyeAssets::ApplyNeon(Windows, FLinearColor(1.f, 0.65f, 0.2f), 12.f);
	EyeAssets::ApplyNeon(Engines, FLinearColor(0.6f, 0.85f, 1.f), 25.f);

	FRandomStream Stream(Seed);
	const float U = Unit;
	const float S = U / 100.f; // scala del cubo base (100 uu) per 1 modulo

	auto Box = [&](const FVector& CenterU, const FVector& SizeU)
	{
		Stone->AddInstance(FTransform(FQuat::Identity, CenterU * U, SizeU * S));
	};
	auto Spire = [&](const FVector& BaseU, float Width, float Height)
	{
		// Il cono dell'engine ha la base a z = -50: lo alziamo di meta' altezza.
		Gold->AddInstance(FTransform(FQuat::Identity, (BaseU + FVector(0, 0, Height * 0.5f)) * U, FVector(Width, Width, Height) * S));
	};
	auto Window = [&](const FVector& CenterU, const FVector& SizeU)
	{
		Windows->AddInstance(FTransform(FQuat::Identity, CenterU * U, SizeU * S));
	};

	const float Length = Bays * 2.f;

	// Navata centrale lungo X, con tetto a guglie.
	Box(FVector(0, 0, 0), FVector(Length, 5.f, 6.f));
	Box(FVector(0, 0, 4.f), FVector(Length * 0.9f, 3.f, 2.f));

	// Transetto: la croce.
	Box(FVector(Length * 0.2f, 0, 0), FVector(4.f, 18.f, 5.f));

	// Abside (prua) e "rosone" luminoso.
	Box(FVector(Length * 0.5f + 2.f, 0, 0), FVector(4.f, 4.f, 8.f));
	Window(FVector(Length * 0.5f + 4.05f, 0, 1.f), FVector(0.1f, 3.f, 3.f));

	for (int32 i = 0; i < Bays; ++i)
	{
		const float X = -Length * 0.5f + 1.f + i * 2.f;

		// Contrafforti e vetrate sui due lati.
		for (const float Side : { -1.f, 1.f })
		{
			Box(FVector(X, Side * 3.2f, -0.5f), FVector(0.6f, 1.4f, 5.f));
			Window(FVector(X + 1.f, Side * 2.55f, 0.5f), FVector(0.9f, 0.1f, 3.5f));
		}

		// Torri con guglie, di altezza casuale (alcune enormi).
		if (i % 2 == 0)
		{
			for (const float Side : { -1.f, 1.f })
			{
				const float H = Stream.FRandRange(6.f, 14.f);
				Box(FVector(X, Side * 4.5f, H * 0.5f), FVector(1.6f, 1.6f, H));
				Window(FVector(X + 0.81f, Side * 4.5f, H * 0.6f), FVector(0.1f, 0.8f, H * 0.4f));
				Spire(FVector(X, Side * 4.5f, H), 1.8f, Stream.FRandRange(5.f, 9.f));
			}
		}
		// Piccole guglie sul tetto della navata.
		Spire(FVector(X, 0.f, 5.f), 0.8f, 3.f);
	}

	// Campanile centrale colossale.
	Box(FVector(Length * 0.2f, 0, 10.f), FVector(3.f, 3.f, 20.f));
	Spire(FVector(Length * 0.2f, 0, 20.f), 3.2f, 16.f);

	// Motori a poppa.
	for (const float Y : { -2.5f, 0.f, 2.5f })
	{
		Engines->AddInstance(FTransform(FRotator(90.f, 0.f, 0.f).Quaternion(), FVector(-Length * 0.5f - 1.f, Y, 0.f) * U, FVector(1.8f, 1.8f, 1.5f) * S));
	}
}
