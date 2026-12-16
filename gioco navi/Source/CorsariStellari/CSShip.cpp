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
}

ACSGameMode* ACSShip::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ACSShip::BeginPlay()
{
	Super::BeginPlay();
	BuildModel();
	BobTime = FMath::FRand() * 10.f;
}

FVector ACSShip::DeckPoint(const FVector& ModelLocal) const
{
	return Body->GetComponentTransform().TransformPosition(ModelLocal);
}

float ACSShip::GetModelScale() const
{
	return Body->GetRelativeScale3D().X;
}

void ACSShip::AddDeckBox(const FVector& Center, const FVector& Extent)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetupAttachment(Body);
	Box->SetRelativeLocation(Center);
	Box->SetBoxExtent(Extent);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->SetGenerateOverlapEvents(false);
	Box->SetHiddenInGame(true);
	Box->RegisterComponent();
	AddInstanceComponent(Box);
	DeckColliders.Add(Box);
}

void ACSShip::BuildModel()
{
	using namespace CSVis;
	const FLinearColor Metal(0.08f, 0.08f, 0.09f);
	const FLinearColor Plank = HullColor * 1.6f;

	// Scafo, chiglia, prua e castello di poppa.
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(4.0f, 1.3f, 0.7f), HullColor);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 0.f, 34.f), FRotator::ZeroRotator, FVector(3.9f, 1.2f, 0.03f), Plank);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 0.f, -45.f), FRotator::ZeroRotator, FVector(3.4f, 0.9f, 0.5f), HullColor * 0.7f);
	AddPart(this, Body, TEXT("Cone"), FVector(250.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f), FVector(0.7f, 1.3f, 1.0f), HullColor);
	AddPart(this, Body, TEXT("Cube"), FVector(-150.f, 0.f, 65.f), FRotator::ZeroRotator, FVector(1.0f, 1.3f, 0.6f), TrimColor * 0.5f);

	// Parapetti.
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 63.f, 48.f), FRotator::ZeroRotator, FVector(4.0f, 0.04f, 0.28f), HullColor * 1.2f);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, -63.f, 48.f), FRotator::ZeroRotator, FVector(4.0f, 0.04f, 0.28f), HullColor * 1.2f);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 63.f, 63.f), FRotator::ZeroRotator, FVector(4.0f, 0.07f, 0.04f), TrimColor);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, -63.f, 63.f), FRotator::ZeroRotator, FVector(4.0f, 0.07f, 0.04f), TrimColor);

	// Bompresso.
	AddPart(this, Body, TEXT("Cylinder"), FVector(340.f, 0.f, 50.f), FRotator(-70.f, 0.f, 0.f), FVector(0.06f, 0.06f, 2.0f), HullColor * 0.8f);

	// Alberi e vele solari.
	AddPart(this, Body, TEXT("Cylinder"), FVector(40.f, 0.f, 200.f), FRotator::ZeroRotator, FVector(0.1f, 0.1f, 3.4f), HullColor * 0.8f);
	AddPart(this, Body, TEXT("Cube"), FVector(55.f, 0.f, 220.f), FRotator::ZeroRotator, FVector(0.04f, 2.8f, 1.7f), SailColor, ECSMat::Glow, SailGlow);
	AddPart(this, Body, TEXT("Cube"), FVector(55.f, 0.f, 335.f), FRotator::ZeroRotator, FVector(0.04f, 2.0f, 0.8f), SailColor, ECSMat::Glow, SailGlow);
	AddPart(this, Body, TEXT("Cylinder"), FVector(165.f, 0.f, 150.f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 2.4f), HullColor * 0.8f);
	AddPart(this, Body, TEXT("Cube"), FVector(177.f, 0.f, 175.f), FRotator::ZeroRotator, FVector(0.04f, 1.8f, 1.2f), SailColor, ECSMat::Glow, SailGlow);
	AddPart(this, Body, TEXT("Cylinder"), FVector(-110.f, 0.f, 185.f), FRotator::ZeroRotator, FVector(0.08f, 0.08f, 2.2f), HullColor * 0.8f);
	AddPart(this, Body, TEXT("Cube"), FVector(-98.f, 0.f, 200.f), FRotator::ZeroRotator, FVector(0.04f, 1.6f, 1.0f), SailColor, ECSMat::Glow, SailGlow);
	AddPart(this, Body, TEXT("Cube"), FVector(15.f, 0.f, 380.f), FRotator::ZeroRotator, FVector(0.5f, 0.02f, 0.3f), TrimColor, ECSMat::Glow, 1.f);

	// Ali solari laterali.
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, 170.f, 10.f), FRotator(0.f, 0.f, -12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, -170.f, 10.f), FRotator(0.f, 0.f, 12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);

	// Cannoni di bordata (3 per lato), cannone di prua, barili e casse sul ponte.
	for (float X : { -90.f, 0.f, 90.f })
	{
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, 75.f, 10.f), FRotator(0.f, 0.f, 90.f), FVector(0.13f, 0.13f, 0.5f), Metal);
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, -75.f, 10.f), FRotator(0.f, 0.f, 90.f), FVector(0.13f, 0.13f, 0.5f), Metal);
	}
	AddPart(this, Body, TEXT("Cylinder"), FVector(300.f, 0.f, 40.f), FRotator(-90.f, 0.f, 0.f), FVector(0.14f, 0.14f, 0.6f), Metal);
	AddPart(this, Body, TEXT("Cylinder"), FVector(120.f, 45.f, 44.f), FRotator::ZeroRotator, FVector(0.14f, 0.14f, 0.18f), HullColor * 1.3f);
	AddPart(this, Body, TEXT("Cube"), FVector(-60.f, -42.f, 43.f), FRotator(0.f, 20.f, 0.f), FVector(0.2f, 0.2f, 0.16f), Plank * 0.8f);

	// Timone.
	AddPart(this, Body, TEXT("Cylinder"), FVector(-55.f, -28.f, 62.f), FRotator(90.f, 0.f, 0.f), FVector(0.26f, 0.26f, 0.02f), TrimColor * 0.8f);
	AddPart(this, Body, TEXT("Cylinder"), FVector(-58.f, -28.f, 48.f), FRotator::ZeroRotator, FVector(0.04f, 0.04f, 0.22f), HullColor);

	// Motore solare a poppa con scia.
	AddPart(this, Body, TEXT("Cylinder"), FVector(-205.f, 0.f, 0.f), FRotator(90.f, 0.f, 0.f), FVector(0.75f, 0.75f, 0.4f), Metal);
	AddPart(this, Body, TEXT("Sphere"), FVector(-222.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(0.6f), EngineColor, ECSMat::Glow, 6.f);
	Plume = AddPart(this, Body, TEXT("Sphere"), FVector(-330.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(2.4f, 0.7f, 0.7f), EngineColor, ECSMat::Additive, 2.f);
	if (Plume)
	{
		PlumeMat = Cast<UMaterialInstanceDynamic>(Plume->GetMaterial(0));
	}
	AddPart(this, Body, TEXT("Sphere"), FVector(-205.f, 0.f, 120.f), FRotator::ZeroRotator, FVector(0.22f), FLinearColor(1.f, 0.6f, 0.2f), ECSMat::Glow, 8.f);
	AddPart(this, Body, TEXT("Sphere"), FVector(40.f, 0.f, 60.f), FRotator::ZeroRotator, FVector(0.12f), FLinearColor(1.f, 0.6f, 0.2f), ECSMat::Glow, 8.f);

	// Collisioni del ponte (servono solo a chi cammina a bordo).
	AddDeckBox(FVector(0.f, 0.f, 0.f), FVector(200.f, 65.f, DeckHeight));
	AddDeckBox(FVector(235.f, 0.f, 0.f), FVector(35.f, 40.f, DeckHeight));
	AddDeckBox(FVector(-150.f, 0.f, 65.f), FVector(50.f, 65.f, 30.f));
	AddDeckBox(FVector(0.f, 63.f, 70.f), FVector(200.f, 4.f, 40.f));
	AddDeckBox(FVector(0.f, -63.f, 70.f), FVector(200.f, 4.f, 40.f));
	AddDeckBox(FVector(260.f, 0.f, 70.f), FVector(10.f, 45.f, 40.f));
	AddDeckBox(FVector(40.f, 0.f, 200.f), FVector(5.f, 5.f, 170.f));
	AddDeckBox(FVector(165.f, 0.f, 150.f), FVector(4.f, 4.f, 120.f));
}

void ACSShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	BowCooldown -= DeltaSeconds;
	LeftCooldown -= DeltaSeconds;
	RightCooldown -= DeltaSeconds;
	HitCooldown -= DeltaSeconds;
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);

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
			const FVector Local(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(0.f, 120.f));
			ACSFlash::Spawn(GetWorld(), DeckPoint(Local), 60.f, 400.f, 0.35f, FLinearColor(1.f, 0.45f, 0.1f), 6.f);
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

	// Inclinazione in virata e dondolio "marino".
	BobTime += DeltaSeconds;
	Bank = FMath::FInterpTo(Bank, TurnInput * 18.f * SpeedFactor, DeltaSeconds, 3.f);
	Body->SetRelativeRotation(FRotator(FMath::Sin(BobTime * 1.3f) * 1.5f, 0.f, Bank + FMath::Sin(BobTime * 0.9f) * 2.f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(BobTime * 1.1f) * 40.f));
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
			Drift = N * 1200.f;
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
			Drift = N * 900.f;
			Speed *= 0.5f;
			if (HitCooldown <= 0.f)
			{
				HitCooldown = 0.6f;
				ACSFlash::Spawn(GetWorld(), A->GetActorLocation() + N * A->Radius, 100.f, 600.f, 0.3f, FLinearColor(1.f, 0.8f, 0.5f), 5.f);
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
		Ball->Init(this, Team, Dir * 7000.f + CurrentVelocity * 0.8f, CannonDamage, Color);
	}
	ACSFlash::Spawn(GetWorld(), Loc, 80.f, 400.f, 0.15f, Color, 15.f);
}

void ACSShip::FireBow()
{
	if (bDead || bGrappled || BowCooldown > 0.f)
	{
		return;
	}
	BowCooldown = BowReload;
	SpawnBall(DeckPoint(FVector(345.f, 0.f, 40.f)), GetActorForwardVector());
}

void ACSShip::FireBroadside(bool bRight)
{
	float& Cooldown = bRight ? RightCooldown : LeftCooldown;
	if (bDead || bGrappled || Cooldown > 0.f)
	{
		return;
	}
	Cooldown = BroadsideReload;
	const float Side = bRight ? 1.f : -1.f;
	const FVector Right = GetActorRightVector() * Side;
	const FVector Fwd = GetActorForwardVector();
	for (float X : { -90.f, 0.f, 90.f })
	{
		const FVector Loc = DeckPoint(FVector(X, Side * 105.f, 10.f));
		const FVector Dir = (Right + Fwd * FMath::FRandRange(-0.05f, 0.05f)).GetSafeNormal();
		SpawnBall(Loc, Dir);
	}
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
	ACSFlash::Spawn(GetWorld(), L, 400.f, 4500.f, 1.0f, FLinearColor(1.f, 0.5f, 0.15f), 8.f, 15000.f);
	ACSFlash::Spawn(GetWorld(), L, 200.f, 2000.f, 0.5f, FLinearColor(1.f, 0.9f, 0.6f), 20.f);
	ACSDebris::Burst(GetWorld(), L, CurrentVelocity * 0.5f, 18, HullColor, SailColor);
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
