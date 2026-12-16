#include "CSCannonball.h"

#include "CSEffects.h"
#include "CSGameMode.h"
#include "CSShip.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"
#include "EngineUtils.h"

ACSCannonball::ACSCannonball()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSCannonball::Init(ACSShip* InShooter, int32 InTeam, const FVector& InVelocity, float InDamage, const FLinearColor& InColor)
{
	Shooter = InShooter;
	Team = InTeam;
	Velocity = InVelocity;
	Damage = InDamage;
	Color = InColor;
	SetActorRotation(Velocity.Rotation());
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.6f), Color, ECSMat::Glow, 8.f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector(-400.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(9.f, 1.6f, 1.6f), Color, ECSMat::Additive, 2.5f);
	bReady = true;
}

void ACSCannonball::Explode(float Size)
{
	ACSFlash::Spawn(GetWorld(), GetActorLocation(), Size * 0.1f, Size, 0.35f, Color, 10.f, Size * 3.f);
	Destroy();
}

void ACSCannonball::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady)
	{
		return;
	}
	Life -= DeltaSeconds;
	if (Life <= 0.f)
	{
		Destroy();
		return;
	}

	const FVector Start = GetActorLocation();
	const FVector End = Start + Velocity * DeltaSeconds;
	SetActorLocation(End);

	// Controllo colpi sulle navi (segmento contro sfera, cosi' non "attraversa" i bersagli).
	for (TActorIterator<ACSShip> It(GetWorld()); It; ++It)
	{
		ACSShip* Ship = *It;
		if (!Ship || Ship->bDead || Ship->Team == Team)
		{
			continue;
		}
		const FVector Closest = FMath::ClosestPointOnSegment(Ship->GetActorLocation(), Start, End);
		if (FVector::DistSquared(Closest, Ship->GetActorLocation()) < FMath::Square(Ship->Radius + 40.f))
		{
			Ship->TakeCannonHit(Damage);
			SetActorLocation(Closest);
			Explode(3500.f);
			return;
		}
	}

	if (ACSGameMode* G = Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()))
	{
		for (ACSAsteroid* A : G->Asteroids)
		{
			if (IsValid(A) && FVector::DistSquared(End, A->GetActorLocation()) < FMath::Square(A->Radius))
			{
				Explode(2500.f);
				return;
			}
		}
		for (ACSPlanet* P : G->Planets)
		{
			if (IsValid(P) && FVector::DistSquared(End, P->GetActorLocation()) < FMath::Square(P->Radius))
			{
				Explode(2500.f);
				return;
			}
		}
	}
}
