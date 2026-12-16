#include "CSShip.h"

#include "CSCannonball.h"
#include "CSEffects.h"
#include "CSGameMode.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInstanceDynamic.h"

// Pianta della nave (coordinate del modello, 1 unita' = 30 cm nel mondo):
//   x da -200 (poppa) a +200 (prua), y da -64 a +64.
//   Ponte principale a z=35, parapetto a z=38.5, stiva a z=22.
//   Cabina del capitano a poppa (x -199..-165) con porta verso il ponte.
//   Botola x 44..58, |y|<5, con una rampa che scende in stiva.
//   Cannoni di bordata a x = -100, -40, 90, 150 su entrambi i lati.
const FVector ACSShip::HelmStand(-152.f, 0.f, 35.f);
const FVector ACSShip::WardrobeSpot(-190.f, 30.f, 35.f);
const FVector ACSShip::ChestSpot(-112.f, 0.f, 22.f);
const FVector ACSShip::StashSpot(30.f, 14.f, 22.f);
const FVector ACSShip::AmmoSpot(30.f, -14.f, 22.f);
const FVector ACSShip::BoardSpot(-60.f, 0.f, 35.f);

namespace
{
	const float CannonXs[] = { -100.f, -40.f, 90.f, 150.f };
	const FVector MuzzleLocal(8.7f, 0.f, 0.f);
}

ACSShip::ACSShip()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	ShipRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ShipRoot"));
	RootComponent = ShipRoot;
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(ShipRoot);
	Body->SetRelativeScale3D(FVector(ShipScale));

	HullColor = FLinearColor(0.30f, 0.16f, 0.07f);
	SailColor = FLinearColor(1.f, 0.72f, 0.3f);
	TrimColor = FLinearColor(0.85f, 0.6f, 0.2f);
	EngineColor = FLinearColor(0.3f, 0.7f, 1.f);

	for (float Side : { -1.f, 1.f })
	{
		for (float X : CannonXs)
		{
			FCSCannon C;
			C.Side = Side;
			C.Pivot = FVector(X, Side * 59.f, 39.5f);
			C.Stand = FVector(X, Side * 48.f, DeckHeight);
			Cannons.Add(C);
		}
	}
}

ACSGameMode* ACSShip::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ACSShip::BeginPlay()
{
	Super::BeginPlay();
	BuildModel();
	BuildExtras();
	BobTime = FMath::FRand() * 10.f;
}

FVector ACSShip::DeckPoint(const FVector& ModelLocal) const
{
	return Body->GetComponentTransform().TransformPosition(ModelLocal);
}

FVector ACSShip::DeckDir(const FVector& ModelDir) const
{
	return Body->GetComponentTransform().TransformVectorNoScale(ModelDir);
}

float ACSShip::GetModelScale() const
{
	return Body->GetRelativeScale3D().X;
}

void ACSShip::AddDeckBox(const FVector& Center, const FVector& Extent, const FRotator& Rot)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetupAttachment(Body);
	Box->SetRelativeLocation(Center);
	Box->SetRelativeRotation(Rot);
	Box->SetBoxExtent(Extent);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->SetHiddenInGame(true);
	Box->RegisterComponent();
	AddInstanceComponent(Box);
	DeckColliders.Add(Box);
}

void ACSShip::BuildModel()
{
	using namespace CSVis;
	const FLinearColor Metal(0.08f, 0.08f, 0.09f);
	const FLinearColor Plank = HullColor * 1.7f;
	const FLinearColor DarkPlank = HullColor * 1.1f;
	const FLinearColor Wall = HullColor * 1.35f;
	const FLinearColor Lamp(1.f, 0.62f, 0.25f);
	const FRotator Zero = FRotator::ZeroRotator;
	const FRotator AlongX(90.f, 0.f, 0.f);
	const FRotator AlongY(0.f, 0.f, 90.f);

	// Cubo "solido": grafica + collisione. Size = dimensioni intere.
	auto Solid = [&](const FVector& C, const FVector& Size, const FLinearColor& Col, const FRotator& Rot)
	{
		AddPart(this, Body, TEXT("Cube"), C, Rot, Size / 100.f, Col);
		AddDeckBox(C, Size * 0.5f, Rot);
	};
	auto Box = [&](const FVector& C, const FVector& Size, const FLinearColor& Col, ECSMat Mat = ECSMat::Lit, float Glow = 1.f)
	{
		AddPart(this, Body, TEXT("Cube"), C, Zero, Size / 100.f, Col, Mat, Glow);
	};

	// --- Scafo: murate, prua, poppa, fondo, chiglia.
	Solid(FVector(0.f, 64.f, 1.75f), FVector(400.f, 1.5f, 73.5f), HullColor, Zero);
	Solid(FVector(0.f, -64.f, 1.75f), FVector(400.f, 1.5f, 73.5f), HullColor, Zero);
	Solid(FVector(200.f, 0.f, 1.75f), FVector(1.5f, 129.5f, 73.5f), HullColor, Zero);
	Solid(FVector(-200.f, 0.f, 6.5f), FVector(1.5f, 129.5f, 83.f), HullColor, Zero);
	Box(FVector(0.f, 0.f, -35.f), FVector(400.f, 128.f, 1.5f), HullColor * 0.8f);
	Box(FVector(0.f, 0.f, -45.f), FVector(340.f, 40.f, 20.f), HullColor * 0.7f);
	AddPart(this, Body, TEXT("Cone"), FVector(250.f, 0.f, 1.75f), FRotator(-90.f, 0.f, 0.f), FVector(0.735f, 1.295f, 1.0f), HullColor);
	for (float S : { -1.f, 1.f })
	{
		Box(FVector(0.f, S * 64.f, 38.8f), FVector(400.f, 2.4f, 0.6f), TrimColor);
		Box(FVector(0.f, S * 64.9f, 28.f), FVector(400.f, 0.4f, 2.f), TrimColor * 0.6f);
		Box(FVector(0.f, S * 64.9f, 0.f), FVector(400.f, 0.4f, 1.2f), TrimColor * 0.4f);
	}

	// --- Ponte con botola, pavimento della stiva, rampa e parapetti della botola.
	Solid(FVector(-77.5f, 0.f, 34.5f), FVector(243.f, 126.5f, 1.f), Plank, Zero);
	Solid(FVector(129.f, 0.f, 34.5f), FVector(142.f, 126.5f, 1.f), Plank, Zero);
	Solid(FVector(51.f, 34.25f, 34.5f), FVector(14.f, 58.25f, 1.f), Plank, Zero);
	Solid(FVector(51.f, -34.25f, 34.5f), FVector(14.f, 58.25f, 1.f), Plank, Zero);
	Solid(FVector(0.f, 0.f, 21.5f), FVector(398.f, 126.5f, 1.f), DarkPlank, Zero);
	Solid(FVector(48.5f, 0.f, 28.5f), FVector(21.4f, 8.f, 0.6f), Plank * 0.85f, FRotator(37.4f, 0.f, 0.f));
	Solid(FVector(51.f, 5.5f, 36.75f), FVector(14.f, 0.5f, 3.5f), TrimColor * 0.5f, Zero);
	Solid(FVector(51.f, -5.5f, 36.75f), FVector(14.f, 0.5f, 3.5f), TrimColor * 0.5f, Zero);
	Solid(FVector(44.f, 0.f, 36.75f), FVector(0.5f, 11.5f, 3.5f), TrimColor * 0.5f, Zero);
	// Travi del soffitto della stiva.
	for (float X = -180.f; X <= 190.f; X += 30.f)
	{
		Box(FVector(X, 0.f, 33.6f), FVector(1.2f, 126.f, 0.8f), DarkPlank * 0.8f);
	}

	// --- Cabina del capitano (castello di poppa) con porta.
	Solid(FVector(-165.f, 33.25f, 41.f), FVector(1.f, 60.5f, 12.f), Wall, Zero);
	Solid(FVector(-165.f, -33.25f, 41.f), FVector(1.f, 60.5f, 12.f), Wall, Zero);
	Solid(FVector(-165.f, 0.f, 44.75f), FVector(1.f, 6.f, 4.5f), Wall, Zero);
	Solid(FVector(-182.5f, 64.f, 42.75f), FVector(35.f, 1.5f, 8.5f), HullColor, Zero);
	Solid(FVector(-182.5f, -64.f, 42.75f), FVector(35.f, 1.5f, 8.5f), HullColor, Zero);
	Solid(FVector(-182.5f, 0.f, 47.5f), FVector(35.f, 129.5f, 1.f), Plank, Zero);
	Box(FVector(-164.3f, 0.f, 47.6f), FVector(0.4f, 129.f, 0.8f), TrimColor);
	Box(FVector(-164.3f, 3.3f, 39.f), FVector(0.4f, 0.6f, 8.f), TrimColor * 0.8f);
	Box(FVector(-164.3f, -3.3f, 39.f), FVector(0.4f, 0.6f, 8.f), TrimColor * 0.8f);
	AddPart(this, Body, TEXT("Sphere"), FVector(-163.5f, 7.f, 44.f), Zero, FVector(0.012f), Lamp, ECSMat::Glow, 12.f);
	AddPart(this, Body, TEXT("Sphere"), FVector(-163.5f, -7.f, 44.f), Zero, FVector(0.012f), Lamp, ECSMat::Glow, 12.f);
	// Finestre di poppa (si vedono da fuori e da dentro).
	for (float Y : { -45.f, -30.f, -15.f, 0.f, 15.f, 30.f, 45.f })
	{
		Box(FVector(-200.9f, Y, 42.5f), FVector(0.3f, 9.f, 5.f), Lamp, ECSMat::Glow, 1.6f);
	}

	// --- Alberi, pennoni e vele solari.
	auto Mast = [&](float X, float Height, float Radius)
	{
		const float Z = DeckHeight + Height * 0.5f;
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, 0.f, Z), Zero, FVector(Radius * 2.f / 100.f, Radius * 2.f / 100.f, Height / 100.f), HullColor * 0.8f);
		AddDeckBox(FVector(X, 0.f, Z), FVector(Radius, Radius, Height * 0.5f));
	};
	Mast(10.f, 345.f, 2.f);
	Mast(120.f, 265.f, 1.75f);
	Mast(-110.f, 225.f, 1.75f);
	auto Yard = [&](float X, float Z, float Len)
	{
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, 0.f, Z), AlongY, FVector(0.015f, 0.015f, Len / 100.f), HullColor * 0.8f);
	};
	Yard(12.f, 268.f, 270.f);
	Yard(12.f, 348.f, 190.f);
	Yard(122.f, 228.f, 200.f);
	Yard(-108.f, 218.f, 160.f);
	Box(FVector(14.f, 0.f, 205.f), FVector(2.f, 260.f, 125.f), SailColor, ECSMat::Glow, SailGlow);
	Box(FVector(14.f, 0.f, 310.f), FVector(2.f, 180.f, 70.f), SailColor, ECSMat::Glow, SailGlow);
	Box(FVector(124.f, 0.f, 175.f), FVector(2.f, 190.f, 100.f), SailColor, ECSMat::Glow, SailGlow);
	Box(FVector(-106.f, 0.f, 175.f), FVector(2.f, 150.f, 80.f), SailColor, ECSMat::Glow, SailGlow);
	Box(FVector(2.f, 0.f, 386.f), FVector(16.f, 0.3f, 7.f), TrimColor, ECSMat::Glow, 1.f);
	AddPart(this, Body, TEXT("Cylinder"), FVector(238.f, 0.f, 52.f), FRotator(-75.f, 0.f, 0.f), FVector(0.025f, 0.025f, 0.9f), HullColor * 0.8f);

	// --- Ali solari laterali.
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, 170.f, 10.f), FRotator(0.f, 0.f, -12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, -170.f, 10.f), FRotator(0.f, 0.f, 12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);

	// --- Cannoni di bordata e cannone di prua.
	for (int32 i = 0; i < Cannons.Num(); ++i)
	{
		BuildCannon(i);
	}
	AddPart(this, Body, TEXT("Cylinder"), FVector(208.f, 0.f, 40.f), AlongX, FVector(0.025f, 0.025f, 0.14f), Metal);
	Solid(FVector(195.f, 0.f, 36.5f), FVector(5.f, 5.f, 3.f), DarkPlank, Zero);

	// --- Timone (la ruota gira quando si sterza).
	Solid(FVector(-146.f, 0.f, 37.5f), FVector(1.2f, 1.2f, 5.f), HullColor, Zero);
	WheelPivot = NewObject<USceneComponent>(this);
	WheelPivot->SetupAttachment(Body);
	WheelPivot->SetRelativeLocation(FVector(-147.f, 0.f, 41.f));
	WheelPivot->RegisterComponent();
	AddInstanceComponent(WheelPivot);
	AddPart(this, WheelPivot, TEXT("Cylinder"), FVector::ZeroVector, AlongX, FVector(0.06f, 0.06f, 0.004f), TrimColor * 0.8f);
	AddPart(this, WheelPivot, TEXT("Cylinder"), FVector::ZeroVector, AlongX, FVector(0.05f, 0.05f, 0.005f), HullColor);
	AddPart(this, WheelPivot, TEXT("Cylinder"), FVector::ZeroVector, AlongX, FVector(0.012f, 0.012f, 0.012f), TrimColor);
	for (int32 k = 0; k < 4; ++k)
	{
		AddPart(this, WheelPivot, TEXT("Cube"), FVector::ZeroVector, FRotator(0.f, 0.f, k * 45.f), FVector(0.004f, 0.072f, 0.004f), TrimColor * 0.6f);
	}
	for (int32 k = 0; k < 8; ++k)
	{
		const float A = k * PI / 4.f;
		AddPart(this, WheelPivot, TEXT("Sphere"), FVector(0.f, FMath::Cos(A) * 3.7f, FMath::Sin(A) * 3.7f), Zero, FVector(0.007f), TrimColor * 0.7f);
	}
	AddPart(this, Body, TEXT("Cylinder"), FVector(-143.f, 5.f, 37.f), Zero, FVector(0.02f, 0.02f, 0.04f), HullColor);
	AddPart(this, Body, TEXT("Sphere"), FVector(-143.f, 5.f, 39.3f), Zero, FVector(0.014f), FLinearColor(0.3f, 0.9f, 1.f), ECSMat::Glow, 6.f);

	// --- Ponte: barili, casse, cime, lanterne.
	auto Barrel = [&](const FVector& L)
	{
		AddPart(this, Body, TEXT("Cylinder"), L + FVector(0.f, 0.f, 2.f), Zero, FVector(0.03f, 0.03f, 0.04f), HullColor * 1.3f);
		AddPart(this, Body, TEXT("Cylinder"), L + FVector(0.f, 0.f, 2.f), Zero, FVector(0.031f, 0.031f, 0.005f), Metal);
		AddDeckBox(L + FVector(0.f, 0.f, 2.f), FVector(1.5f, 1.5f, 2.f));
	};
	Barrel(FVector(105.f, 40.f, 35.f));
	Barrel(FVector(108.f, 44.f, 35.f));
	Barrel(FVector(-60.f, -42.f, 35.f));
	Solid(FVector(-70.f, 44.f, 36.5f), FVector(3.f, 3.f, 3.f), Plank * 0.7f, FRotator(0.f, 20.f, 0.f));
	Solid(FVector(-66.f, 46.f, 36.5f), FVector(3.f, 3.f, 3.f), Plank * 0.6f, Zero);
	AddPart(this, Body, TEXT("Cylinder"), FVector(0.f, -40.f, 35.3f), Zero, FVector(0.05f, 0.05f, 0.006f), FLinearColor(0.55f, 0.45f, 0.3f));
	AddPart(this, Body, TEXT("Sphere"), FVector(12.5f, 0.f, 45.f), Zero, FVector(0.012f), Lamp, ECSMat::Glow, 10.f);
	AddPart(this, Body, TEXT("Sphere"), FVector(122.f, 0.f, 45.f), Zero, FVector(0.012f), Lamp, ECSMat::Glow, 10.f);
	AddPart(this, Body, TEXT("Sphere"), FVector(-202.f, 0.f, 52.f), Zero, FVector(0.05f), Lamp, ECSMat::Glow, 8.f);
	// Lanterne appese in stiva.
	for (float X : { -130.f, -40.f, 70.f, 150.f })
	{
		AddPart(this, Body, TEXT("Sphere"), FVector(X, 0.f, 31.f), Zero, FVector(0.014f), Lamp, ECSMat::Glow, 10.f);
	}

	// --- Motore solare a poppa con scia.
	AddPart(this, Body, TEXT("Cylinder"), FVector(-215.f, 0.f, 0.f), AlongX, FVector(0.75f, 0.75f, 0.3f), Metal);
	AddPart(this, Body, TEXT("Sphere"), FVector(-228.f, 0.f, 0.f), Zero, FVector(0.6f), EngineColor, ECSMat::Glow, 6.f);
	Plume = AddPart(this, Body, TEXT("Sphere"), FVector(-330.f, 0.f, 0.f), Zero, FVector(2.4f, 0.7f, 0.7f), EngineColor, ECSMat::Additive, 2.f);
	if (Plume)
	{
		PlumeMat = Cast<UMaterialInstanceDynamic>(Plume->GetMaterial(0));
	}
}

void ACSShip::BuildCannon(int32 Index)
{
	using namespace CSVis;
	const FCSCannon& C = Cannons[Index];
	const FLinearColor Metal(0.08f, 0.08f, 0.09f);
	const FRotator AlongX(90.f, 0.f, 0.f);
	const float X = C.Pivot.X;
	const float S = C.Side;

	// Affusto con ruote.
	AddPart(this, Body, TEXT("Cube"), FVector(X, S * 59.f, 36.5f), FRotator::ZeroRotator, FVector(0.05f, 0.06f, 0.03f), HullColor * 1.1f);
	AddDeckBox(FVector(X, S * 59.f, 36.5f), FVector(2.5f, 3.f, 1.5f));
	for (float DX : { -2.7f, 2.7f })
	{
		for (float DY : { -2.f, 2.f })
		{
			AddPart(this, Body, TEXT("Cylinder"), FVector(X + DX, S * 59.f + DY, 35.9f), AlongX, FVector(0.018f, 0.018f, 0.006f), Metal);
		}
	}

	// Canna su un perno: si puo' puntare.
	USceneComponent* Pivot = NewObject<USceneComponent>(this);
	Pivot->SetupAttachment(Body);
	Pivot->SetRelativeLocation(C.Pivot);
	Pivot->SetRelativeRotation(FRotator(0.f, S * 90.f, 0.f));
	Pivot->RegisterComponent();
	AddInstanceComponent(Pivot);
	CannonPivots.Add(Pivot);
	AddPart(this, Pivot, TEXT("Cylinder"), FVector(2.5f, 0.f, 0.f), AlongX, FVector(0.02f, 0.02f, 0.11f), Metal);
	AddPart(this, Pivot, TEXT("Cylinder"), FVector(8.f, 0.f, 0.f), AlongX, FVector(0.026f, 0.026f, 0.012f), TrimColor * 0.7f);
	AddPart(this, Pivot, TEXT("Sphere"), FVector(-3.2f, 0.f, 0.f), FRotator::ZeroRotator, FVector(0.022f), Metal);
	AddPart(this, Pivot, TEXT("Cylinder"), FVector::ZeroVector, FRotator(0.f, 0.f, 90.f), FVector(0.008f, 0.008f, 0.05f), Metal);
	CannonFuses.Add(AddPart(this, Pivot, TEXT("Sphere"), FVector(-2.6f, 0.f, 1.05f), FRotator::ZeroRotator, FVector(0.008f),
		FLinearColor(1.f, 0.5f, 0.15f), ECSMat::Glow, 14.f));
}

void ACSShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BowCooldown -= DeltaSeconds;
	BroadsideCooldown -= DeltaSeconds;
	HitCooldown -= DeltaSeconds;
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);

	// La ciurma ricarica i cannoni da sola (uno alla volta).
	const float ReloadTime = GetAutoReloadTime();
	for (FCSCannon& C : Cannons)
	{
		if (!C.bLoaded)
		{
			C.AutoTimer += DeltaSeconds;
			if (C.AutoTimer >= ReloadTime && ConsumeCannonball())
			{
				C.bLoaded = true;
				C.AutoTimer = 0.f;
			}
			break;
		}
	}
	for (int32 i = 0; i < CannonFuses.Num() && i < Cannons.Num(); ++i)
	{
		if (CannonFuses[i])
		{
			CannonFuses[i]->SetVisibility(Cannons[i].bLoaded);
		}
	}

	const float SpeedFrac = FMath::Clamp(Speed / MaxSpeed, 0.f, 1.8f);
	if (PlumeMat)
	{
		PlumeMat->SetScalarParameterValue(TEXT("Intensity"), 0.5f + 3.5f * SpeedFrac);
	}
	if (Plume)
	{
		Plume->SetRelativeScale3D(FVector(0.8f + 2.4f * SpeedFrac, 0.7f, 0.7f));
		Plume->SetRelativeLocation(FVector(-250.f - 110.f * SpeedFrac, 0.f, 0.f));
	}

	// Nave malridotta: scintille e fiammate.
	if (!bDead && Health < MaxHealth * 0.35f)
	{
		SparkTimer -= DeltaSeconds;
		if (SparkTimer <= 0.f)
		{
			SparkTimer = FMath::FRandRange(0.15f, 0.4f);
			const FVector Local(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(36.f, 120.f));
			ACSFlash::Spawn(GetWorld(), DeckPoint(Local), 400.f, 2500.f, 0.35f, FLinearColor(1.f, 0.45f, 0.1f), 6.f);
		}
	}
}

void ACSShip::SetGrappled(bool bInGrappled)
{
	bGrappled = bInGrappled;
	if (bGrappled)
	{
		Speed = 0.f;
		Drift = FVector::ZeroVector;
		CurrentVelocity = FVector::ZeroVector;
		Bank = 0.f;
		Body->SetRelativeRotation(FRotator::ZeroRotator);
		Body->SetRelativeLocation(FVector::ZeroVector);
		FVector L = GetActorLocation();
		L.Z = 0.f;
		SetActorLocation(L);
	}
}

void ACSShip::Steer(float DeltaSeconds, float TurnInput, float TargetSpeed)
{
	if (bGrappled)
	{
		return;
	}
	Speed = FMath::FInterpTo(Speed, TargetSpeed, DeltaSeconds, Acceleration);
	const float SpeedFactor = 0.45f + 0.55f * FMath::Clamp(FMath::Abs(Speed) / MaxSpeed, 0.f, 1.f);

	FRotator Rot = GetActorRotation();
	Rot.Pitch = 0.f;
	Rot.Roll = 0.f;
	Rot.Yaw += TurnInput * TurnRate * SpeedFactor * DeltaSeconds;
	SetActorRotation(Rot);

	if (ACSGameMode* G = GM())
	{
		Drift += G->GetGravityAt(GetActorLocation()) * DeltaSeconds;
	}
	Drift *= FMath::Exp(-0.9f * DeltaSeconds);
	CurrentVelocity = Rot.Vector() * Speed + Drift;

	FVector NewLoc = GetActorLocation() + CurrentVelocity * DeltaSeconds;
	NewLoc.Z = FMath::FInterpTo(NewLoc.Z, 0.f, DeltaSeconds, 1.5f);
	SetActorLocation(NewLoc);
	ResolveObstacles();

	// Inclinazione in virata e dondolio "marino" (leggero: a bordo si cammina).
	BobTime += DeltaSeconds;
	Bank = FMath::FInterpTo(Bank, TurnInput * 5.f * SpeedFactor, DeltaSeconds, 2.f);
	Body->SetRelativeRotation(FRotator(FMath::Sin(BobTime * 0.7f) * 0.6f, 0.f, Bank + FMath::Sin(BobTime * 0.5f) * 0.8f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(BobTime * 0.6f) * 60.f));

	WheelAngle = FMath::FInterpTo(WheelAngle, TurnInput * 140.f, DeltaSeconds, 3.f);
	if (WheelPivot)
	{
		WheelPivot->SetRelativeRotation(FRotator(0.f, 0.f, WheelAngle));
	}
}

void ACSShip::ResolveObstacles()
{
	ACSGameMode* G = GM();
	if (!G)
	{
		return;
	}
	for (ACSPlanet* P : G->Planets)
	{
		if (!IsValid(P))
		{
			continue;
		}
		const FVector D = GetActorLocation() - P->GetActorLocation();
		const float Dist = D.Size();
		const float MinDist = P->Radius + Radius;
		if (Dist < MinDist)
		{
			const FVector N = D.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			SetActorLocation(P->GetActorLocation() + N * MinDist);
			Drift = N * 1200.f * CSWorld;
			Speed *= 0.4f;
			if (HitCooldown <= 0.f)
			{
				HitCooldown = 0.8f;
				TakeCannonHit(12.f);
			}
		}
	}
	for (ACSAsteroid* A : G->Asteroids)
	{
		if (!IsValid(A))
		{
			continue;
		}
		const FVector D = GetActorLocation() - A->GetActorLocation();
		const float MinDist = A->Radius + Radius * 0.6f;
		if (D.SizeSquared() < MinDist * MinDist)
		{
			const FVector N = D.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			SetActorLocation(A->GetActorLocation() + N * MinDist);
			Drift = N * 900.f * CSWorld;
			Speed *= 0.5f;
			if (HitCooldown <= 0.f)
			{
				HitCooldown = 0.6f;
				ACSFlash::Spawn(GetWorld(), A->GetActorLocation() + N * A->Radius, 3000.f, 20000.f, 0.3f, FLinearColor(1.f, 0.8f, 0.5f), 5.f);
				TakeCannonHit(8.f);
			}
		}
	}
}

void ACSShip::SpawnBall(const FVector& Loc, const FVector& Dir)
{
	const FLinearColor Color = (Team == 0) ? FLinearColor(1.f, 0.65f, 0.2f) : FLinearColor(1.f, 0.15f, 0.1f);
	if (ACSCannonball* Ball = CSVis::SpawnAt<ACSCannonball>(GetWorld(), Loc, Dir.Rotation()))
	{
		Ball->Init(this, Team, Dir * 7000.f * CSWorld + CurrentVelocity * 0.8f, CannonDamage, Color);
	}
	ACSFlash::Spawn(GetWorld(), Loc, 150.f, 1100.f, 0.2f, Color, 15.f, 9000.f);
}

void ACSShip::FireBow()
{
	if (bDead || bGrappled || BowCooldown > 0.f)
	{
		return;
	}
	BowCooldown = BowReload;
	SpawnBall(DeckPoint(FVector(217.f, 0.f, 40.f)), GetActorForwardVector());
}

FVector ACSShip::CannonMuzzle(int32 Index) const
{
	return CannonPivots.IsValidIndex(Index) && CannonPivots[Index]
		? CannonPivots[Index]->GetComponentTransform().TransformPosition(MuzzleLocal)
		: GetActorLocation();
}

FVector ACSShip::CannonForward(int32 Index) const
{
	return CannonPivots.IsValidIndex(Index) && CannonPivots[Index]
		? CannonPivots[Index]->GetForwardVector()
		: GetActorRightVector();
}

void ACSShip::AimCannon(int32 Index, const FVector& WorldDir)
{
	if (!CannonPivots.IsValidIndex(Index) || !CannonPivots[Index] || !Cannons.IsValidIndex(Index))
	{
		return;
	}
	const FRotator Local = Body->GetComponentTransform().InverseTransformVectorNoScale(WorldDir).Rotation();
	const float BaseYaw = Cannons[Index].Side * 90.f;
	const float Yaw = BaseYaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(BaseYaw, Local.Yaw), -40.f, 40.f);
	const float Pitch = FMath::Clamp(Local.Pitch, -8.f, 25.f);
	CannonPivots[Index]->SetRelativeRotation(FRotator(Pitch, Yaw, 0.f));
}

void ACSShip::ResetCannonAim(int32 Index)
{
	if (CannonPivots.IsValidIndex(Index) && CannonPivots[Index] && Cannons.IsValidIndex(Index))
	{
		CannonPivots[Index]->SetRelativeRotation(FRotator(0.f, Cannons[Index].Side * 90.f, 0.f));
	}
}

bool ACSShip::FireCannon(int32 Index)
{
	if (bDead || bGrappled || !Cannons.IsValidIndex(Index) || !Cannons[Index].bLoaded)
	{
		return false;
	}
	FCSCannon& C = Cannons[Index];
	C.bLoaded = false;
	C.AutoTimer = 0.f;
	SpawnBall(CannonMuzzle(Index), CannonForward(Index));
	return true;
}

int32 ACSShip::FireBroadside(bool bRight)
{
	if (bDead || bGrappled || BroadsideCooldown > 0.f)
	{
		return 0;
	}
	const float Side = bRight ? 1.f : -1.f;
	const FVector Out = GetActorRightVector() * Side;
	const FVector Fwd = GetActorForwardVector();
	int32 Fired = 0;
	for (int32 i = 0; i < Cannons.Num(); ++i)
	{
		if (Cannons[i].Side == Side && Cannons[i].bLoaded)
		{
			AimCannon(i, Out + Fwd * FMath::FRandRange(-0.04f, 0.04f));
			Fired += FireCannon(i) ? 1 : 0;
		}
	}
	if (Fired > 0)
	{
		BroadsideCooldown = 0.4f;
	}
	return Fired;
}

int32 ACSShip::CountLoaded(bool bRight) const
{
	const float Side = bRight ? 1.f : -1.f;
	int32 N = 0;
	for (const FCSCannon& C : Cannons)
	{
		N += (C.Side == Side && C.bLoaded) ? 1 : 0;
	}
	return N;
}

void ACSShip::TakeCannonHit(float Amount)
{
	if (bDead)
	{
		return;
	}
	Health -= Amount;
	HitFlash = 0.3f;
	if (Health <= 0.f)
	{
		Health = 0.f;
		Die();
	}
}

void ACSShip::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	const FVector L = GetActorLocation();
	ACSFlash::Spawn(GetWorld(), L, 4000.f, 40000.f, 1.4f, FLinearColor(1.f, 0.5f, 0.15f), 8.f, 150000.f);
	ACSFlash::Spawn(GetWorld(), L, 2000.f, 16000.f, 0.7f, FLinearColor(1.f, 0.9f, 0.6f), 20.f);
	ACSDebris::Burst(GetWorld(), L, CurrentVelocity * 0.5f, 30, HullColor, SailColor, 8.f);
	SetActorHiddenInGame(true);
	for (UBoxComponent* Box : DeckColliders)
	{
		if (Box)
		{
			Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	if (ACSGameMode* G = GM())
	{
		G->OnShipDestroyed(this);
	}
}
