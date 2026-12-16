#include "CSWorldObjects.h"

#include "CSPlayerShip.h"
#include "CSGameMode.h"
#include "CSVisuals.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

// ---------------------------------------------------------------- Pianeti

ACSPlanet::ACSPlanet()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Spinner = CreateDefaultSubobject<USceneComponent>(TEXT("Spinner"));
	Spinner->SetupAttachment(RootComponent);
}

void ACSPlanet::Setup(const FString& InName, float InRadius, const FLinearColor& InColor, bool bRing,
	const FLinearColor& RingColor, float InGravity, int32 Seed)
{
	PlanetName = InName;
	Radius = InRadius;
	Color = InColor;
	Gravity = InGravity;
	FRandomStream Rng(Seed);
	SpinSpeed = Rng.FRandRange(2.f, 6.f);

	const float D = Radius * 2.f / 100.f;
	CSVis::AddPart(this, Spinner, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D), Color);

	// "Continenti" e crateri: sfere schiacciate appoggiate alla superficie.
	for (int32 i = 0; i < 14; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const float Size = Rng.FRandRange(0.25f, 0.55f) * D;
		const FLinearColor Tint = (i % 2 == 0) ? Color * 0.6f : Color * 1.35f;
		CSVis::AddPart(this, Spinner, TEXT("Sphere"), Dir * Radius * 0.9f, Dir.Rotation(),
			FVector(Size * 0.22f, Size, Size), Tint);
	}

	// Atmosfera luminosa sul bordo.
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D * 1.12f),
		Color, ECSMat::Halo, 2.5f);

	if (bRing)
	{
		const FRotator Tilt(Rng.FRandRange(-20.f, 20.f), 0.f, Rng.FRandRange(10.f, 25.f));
		CSVis::AddPart(this, RootComponent, TEXT("Cylinder"), FVector::ZeroVector, Tilt,
			FVector(D * 2.1f, D * 2.1f, 0.02f), RingColor, ECSMat::Additive, 0.35f);
		CSVis::AddPart(this, RootComponent, TEXT("Cylinder"), FVector::ZeroVector, Tilt,
			FVector(D * 1.6f, D * 1.6f, 0.03f), RingColor, ECSMat::Additive, 0.25f);
	}
}

void ACSPlanet::SetupStar(float InRadius, const FLinearColor& InColor)
{
	PlanetName = TEXT("Sole");
	Radius = InRadius;
	Color = InColor;
	Gravity = 0.f;
	SpinSpeed = 1.f;
	const float D = Radius * 2.f / 100.f;
	CSVis::AddPart(this, Spinner, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D), Color, ECSMat::Glow, 12.f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D * 1.2f), Color, ECSMat::Halo, 4.f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D * 1.6f), Color, ECSMat::Halo, 1.f);
}

void ACSPlanet::SetupTreasure(float InRadius)
{
	PlanetName = TEXT("Aurelia");
	Radius = InRadius;
	Color = FLinearColor(1.f, 0.7f, 0.2f);
	Gravity = 300.f;
	bTreasure = true;
	SpinSpeed = 8.f;
	const float D = Radius * 2.f / 100.f;
	const FLinearColor Gold(1.f, 0.72f, 0.22f);

	CSVis::AddPart(this, Spinner, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D), FLinearColor(0.55f, 0.35f, 0.1f));
	FRandomStream Rng(777);
	for (int32 i = 0; i < 24; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		const float Size = Rng.FRandRange(0.1f, 0.25f) * D;
		CSVis::AddPart(this, Spinner, TEXT("Cube"), Dir * Radius * 0.97f, Dir.Rotation(),
			FVector(Size * 0.4f, Size, Size), Gold, ECSMat::Glow, 4.f);
	}
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(D * 1.18f), Gold, ECSMat::Halo, 5.f);
	CSVis::AddPart(this, RootComponent, TEXT("Cylinder"), FVector::ZeroVector, FRotator(0.f, 0.f, 18.f),
		FVector(D * 2.2f, D * 2.2f, 0.02f), Gold, ECSMat::Additive, 0.6f);
	// Faro: colonna di luce visibile da lontano.
	CSVis::AddPart(this, RootComponent, TEXT("Cylinder"), FVector(0.f, 0.f, 0.f), FRotator::ZeroRotator,
		FVector(1.2f * CSWorld, 1.2f * CSWorld, 1000.f * CSWorld), Gold, ECSMat::Additive, 3.f);
}

void ACSPlanet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Spinner)
	{
		Spinner->AddLocalRotation(FRotator(0.f, SpinSpeed * DeltaSeconds, 0.f));
	}
}

// ---------------------------------------------------------------- Asteroidi

ACSAsteroid::ACSAsteroid()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSAsteroid::Setup(float InRadius, FRandomStream& Rng)
{
	Radius = InRadius;
	const float D = Radius * 2.f / 100.f;
	const float G = Rng.FRandRange(0.18f, 0.32f);
	const FLinearColor Rock(G * 1.25f, G, G * 0.75f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator,
		FVector(D * Rng.FRandRange(0.8f, 1.2f), D * Rng.FRandRange(0.75f, 1.1f), D * Rng.FRandRange(0.6f, 0.95f)), Rock);
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector Dir = Rng.GetUnitVector();
		CSVis::AddPart(this, RootComponent, TEXT("Sphere"), Dir * Radius * 0.55f, FRotator::ZeroRotator,
			FVector(D * Rng.FRandRange(0.35f, 0.6f)), Rock * Rng.FRandRange(0.7f, 1.2f));
	}
	if (Rng.FRand() < 0.15f)
	{
		// Qualche cristallo luminoso per dare colore alla fascia.
		const FVector Dir = Rng.GetUnitVector();
		CSVis::AddPart(this, RootComponent, TEXT("Cone"), Dir * Radius * 0.8f, Dir.Rotation() + FRotator(-90.f, 0.f, 0.f),
			FVector(D * 0.15f, D * 0.15f, D * 0.45f), FLinearColor(0.3f, 0.6f, 1.f), ECSMat::Glow, 3.f);
	}
	Spin = FRotator(Rng.FRandRange(-15.f, 15.f), Rng.FRandRange(-20.f, 20.f), Rng.FRandRange(-15.f, 15.f));
	SetActorRotation(FRotator(Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.f, 360.f), 0.f));
}

void ACSAsteroid::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AddActorLocalRotation(Spin * DeltaSeconds);
}

// ---------------------------------------------------------------- Frammenti

ACSFragment::ACSFragment()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Gem = CreateDefaultSubobject<USceneComponent>(TEXT("Gem"));
	Gem->SetupAttachment(RootComponent);
}

void ACSFragment::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
	Time = FMath::FRand() * 5.f;
	const FLinearColor Cyan(0.25f, 0.9f, 1.f);
	const float K = CSWorld;
	CSVis::AddPart(this, Gem, TEXT("Cube"), FVector::ZeroVector, FRotator(45.f, 0.f, 45.f), FVector(1.4f) * K, Cyan, ECSMat::Glow, 5.f);
	CSVis::AddPart(this, Gem, TEXT("Cube"), FVector::ZeroVector, FRotator(0.f, 45.f, 0.f), FVector(1.0f, 1.0f, 2.2f) * K, Cyan, ECSMat::Additive, 1.5f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(4.5f) * K, Cyan, ECSMat::Halo, 3.f);
	// Colonna di luce per vederli da lontano.
	CSVis::AddPart(this, RootComponent, TEXT("Cylinder"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.25f * K, 0.25f * K, 120.f * K), Cyan, ECSMat::Additive, 2.f);
}

void ACSFragment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	if (Gem)
	{
		Gem->SetRelativeRotation(FRotator(0.f, Time * 60.f, 0.f));
	}
	SetActorLocation(BaseLocation + FVector(0.f, 0.f, FMath::Sin(Time * 1.5f) * 60.f * CSWorld));

	ACSGameMode* GM = GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	ACSPlayerShip* Player = GM ? GM->GetPlayerShip() : nullptr;
	if (Player && !Player->bDead && GM->Phase == ECSPhase::Playing &&
		FVector::Dist(Player->GetActorLocation(), GetActorLocation()) < PickupRadius + Player->Radius)
	{
		GM->OnFragmentCollected(this);
	}
}

// ---------------------------------------------------------------- Cielo

ACSSkyRig::ACSSkyRig()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunLight"));
	SunLight->SetupAttachment(RootComponent);
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->SetUsingAbsoluteRotation(true);
	SunLight->Intensity = 8.f;
	SunLight->LightColor = FColor(255, 228, 196);
	// Le navi sono lunghe ~120 m: ombre fino a 800 m dalla telecamera.
	SunLight->DynamicShadowDistanceMovableLight = 80000.f;
	SunLight->DynamicShadowCascades = 4;

	FillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("FillLight"));
	FillLight->SetupAttachment(RootComponent);
	FillLight->SetMobility(EComponentMobility::Movable);
	FillLight->SetUsingAbsoluteRotation(true);
	FillLight->Intensity = 0.7f;
	FillLight->LightColor = FColor(150, 165, 220);
	FillLight->CastShadows = false;

	auto MakeStars = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(RootComponent);
		ISM->SetMobility(EComponentMobility::Movable);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetCastShadow(false);
		return ISM;
	};
	StarsWhite = MakeStars(TEXT("StarsWhite"));
	StarsBlue = MakeStars(TEXT("StarsBlue"));
	StarsGold = MakeStars(TEXT("StarsGold"));
}

void ACSSkyRig::BeginPlay()
{
	Super::BeginPlay();
	FRandomStream Rng(4242);
	struct FStarSet { UInstancedStaticMeshComponent* ISM; FLinearColor Color; int32 Count; float Intensity; };
	const FStarSet Sets[] = {
		{ StarsWhite, FLinearColor(1.f, 1.f, 1.f), 1600, 6.f },
		{ StarsBlue, FLinearColor(0.5f, 0.7f, 1.f), 700, 6.f },
		{ StarsGold, FLinearColor(1.f, 0.75f, 0.45f), 500, 6.f },
	};
	for (const FStarSet& Set : Sets)
	{
		Set.ISM->SetStaticMesh(CSVis::Mesh(TEXT("Sphere")));
		if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(CSVis::Material(ECSMat::Additive), Set.ISM))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Set.Color);
			MID->SetScalarParameterValue(TEXT("Intensity"), Set.Intensity);
			Set.ISM->SetMaterial(0, MID);
		}
		for (int32 i = 0; i < Set.Count; ++i)
		{
			FVector Dir = Rng.GetUnitVector();
			// Piu' stelle vicino al piano galattico.
			if (Rng.FRand() < 0.5f)
			{
				Dir.Z *= 0.25f;
				Dir.Normalize();
			}
			const float Size = Rng.FRandRange(3.f, 9.f) * (Rng.FRand() < 0.05f ? 2.5f : 1.f) * CSWorld;
			Set.ISM->AddInstance(FTransform(FRotator::ZeroRotator, Dir * 400000.f * CSWorld, FVector(Size)));
		}
	}
}

void ACSSkyRig::SetSunDirection(const FVector& LightDirection)
{
	SunLight->SetWorldRotation(LightDirection.Rotation());
	FillLight->SetWorldRotation((-LightDirection + FVector(0.f, 0.f, -0.4f)).Rotation());
}

void ACSSkyRig::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		SetActorLocation(Cam->GetCameraLocation());
	}
}
