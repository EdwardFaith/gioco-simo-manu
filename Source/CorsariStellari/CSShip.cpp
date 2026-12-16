#include "CSShip.h"

#include "CSCannonball.h"
#include "CSEffects.h"
#include "CSGameMode.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ACSShip::ACSShip()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	ShipRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ShipRoot"));
	RootComponent = ShipRoot;
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(ShipRoot);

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

void ACSShip::BuildModel()
{
	using namespace CSVis;
	const FLinearColor Metal(0.08f, 0.08f, 0.09f);

	// Scafo, chiglia, prua e castello di poppa.
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(4.0f, 1.3f, 0.7f), HullColor);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 0.f, -45.f), FRotator::ZeroRotator, FVector(3.4f, 0.9f, 0.5f), HullColor * 0.7f);
	AddPart(this, Body, TEXT("Cone"), FVector(250.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f), FVector(0.7f, 1.3f, 1.0f), HullColor);
	AddPart(this, Body, TEXT("Cube"), FVector(-150.f, 0.f, 65.f), FRotator::ZeroRotator, FVector(1.0f, 1.3f, 0.6f), TrimColor * 0.5f);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, 66.f, 38.f), FRotator::ZeroRotator, FVector(4.0f, 0.08f, 0.12f), TrimColor);
	AddPart(this, Body, TEXT("Cube"), FVector(0.f, -66.f, 38.f), FRotator::ZeroRotator, FVector(4.0f, 0.08f, 0.12f), TrimColor);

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
	// Bandiera in cima all'albero maestro.
	AddPart(this, Body, TEXT("Cube"), FVector(15.f, 0.f, 380.f), FRotator::ZeroRotator, FVector(0.5f, 0.02f, 0.3f), TrimColor, ECSMat::Glow, 1.f);

	// Ali solari laterali.
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, 170.f, 10.f), FRotator(0.f, 0.f, -12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);
	AddPart(this, Body, TEXT("Cube"), FVector(-20.f, -170.f, 10.f), FRotator(0.f, 0.f, 12.f), FVector(1.8f, 2.1f, 0.04f), SailColor, ECSMat::Glow, SailGlow * 0.5f);

	// Cannoni di bordata (3 per lato) e cannone di prua.
	for (float X : { -90.f, 0.f, 90.f })
	{
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, 75.f, 10.f), FRotator(0.f, 0.f, 90.f), FVector(0.13f, 0.13f, 0.5f), Metal);
		AddPart(this, Body, TEXT("Cylinder"), FVector(X, -75.f, 10.f), FRotator(0.f, 0.f, 90.f), FVector(0.13f, 0.13f, 0.5f), Metal);
	}
	AddPart(this, Body, TEXT("Cylinder"), FVector(300.f, 0.f, 40.f), FRotator(-90.f, 0.f, 0.f), FVector(0.14f, 0.14f, 0.6f), Metal);

	// Motore solare a poppa con scia.
	AddPart(this, Body, TEXT("Cylinder"), FVector(-205.f, 0.f, 0.f), FRotator(90.f, 0.f, 0.f), FVector(0.75f, 0.75f, 0.4f), Metal);
	AddPart(this, Body, TEXT("Sphere"), FVector(-222.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(0.6f), EngineColor, ECSMat::Glow, 6.f);
	Plume = AddPart(this, Body, TEXT("Sphere"), FVector(-330.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(2.4f, 0.7f, 0.7f), EngineColor, ECSMat::Additive, 2.f);
	if (Plume)
	{
		PlumeMat = Cast<UMaterialInstanceDynamic>(Plume->GetMaterial(0));
	}
	// Lanterna di poppa.
	AddPart(this, Body, TEXT("Sphere"), FVector(-205.f, 0.f, 120.f), FRotator::ZeroRotator, FVector(0.22f), FLinearColor(1.f, 0.6f, 0.2f), ECSMat::Glow, 8.f);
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
			ACSFlash::Spawn(GetWorld(), GetActorTransform().TransformPosition(Local), 30.f, 140.f, 0.35f,
				FLinearColor(1.f, 0.45f, 0.1f), 6.f);
		}
	}
}

void ACSShip::Steer(float DeltaSeconds, float TurnInput, float TargetSpeed)
{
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
	Bank = FMath::FInterpTo(Bank, TurnInput * 22.f * SpeedFactor, DeltaSeconds, 3.f);
	Body->SetRelativeRotation(FRotator(FMath::Sin(BobTime * 1.3f) * 2.f, 0.f, Bank + FMath::Sin(BobTime * 0.9f) * 2.5f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(BobTime * 1.1f) * 25.f));
}

void ACSShip::ResolveObstacles()
{
	ACSGameMode* G = GM();
	if (!G)
	{
		return;
	}
	const FVector Loc = GetActorLocation();
	for (ACSPlanet* P : G->Planets)
	{
		if (!IsValid(P))
		{
			continue;
		}
		const FVector D = Loc - P->GetActorLocation();
		const float Dist = D.Size();
		const float MinDist = P->Radius + Radius;
		if (Dist < MinDist)
		{
			const FVector N = D.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			SetActorLocation(P->GetActorLocation() + N * MinDist);
			Drift = N * 900.f;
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
		const float MinDist = A->Radius + Radius * 0.8f;
		if (D.SizeSquared() < MinDist * MinDist)
		{
			const FVector N = D.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			SetActorLocation(A->GetActorLocation() + N * MinDist);
			Drift = N * 700.f;
			Speed *= 0.5f;
			if (HitCooldown <= 0.f)
			{
				HitCooldown = 0.6f;
				ACSFlash::Spawn(GetWorld(), A->GetActorLocation() + N * A->Radius, 60.f, 300.f, 0.3f, FLinearColor(1.f, 0.8f, 0.5f), 5.f);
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
		Ball->Init(this, Team, Dir * 5000.f + CurrentVelocity * 0.8f, CannonDamage, Color);
	}
	ACSFlash::Spawn(GetWorld(), Loc, 40.f, 180.f, 0.15f, Color, 15.f);
}

void ACSShip::FireBow()
{
	if (bDead || BowCooldown > 0.f)
	{
		return;
	}
	BowCooldown = BowReload;
	SpawnBall(GetActorTransform().TransformPosition(FVector(340.f, 0.f, 40.f)), GetActorForwardVector());
}

void ACSShip::FireBroadside(bool bRight)
{
	float& Cooldown = bRight ? RightCooldown : LeftCooldown;
	if (bDead || Cooldown > 0.f)
	{
		return;
	}
	Cooldown = BroadsideReload;
	const float Side = bRight ? 1.f : -1.f;
	const FVector Right = GetActorRightVector() * Side;
	const FVector Fwd = GetActorForwardVector();
	for (float X : { -90.f, 0.f, 90.f })
	{
		const FVector Loc = GetActorTransform().TransformPosition(FVector(X, Side * 115.f, 10.f));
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
	ACSFlash::Spawn(GetWorld(), L, 200.f, 2000.f, 1.0f, FLinearColor(1.f, 0.5f, 0.15f), 8.f, 8000.f);
	ACSFlash::Spawn(GetWorld(), L, 100.f, 900.f, 0.5f, FLinearColor(1.f, 0.9f, 0.6f), 20.f);
	ACSDebris::Burst(GetWorld(), L, CurrentVelocity * 0.5f, 16, HullColor, SailColor);
	SetActorHiddenInGame(true);
	if (ACSGameMode* G = GM())
	{
		G->OnShipDestroyed(this);
	}
}
