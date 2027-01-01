#include "CSPirateShip.h"

#include "CSGameMode.h"
#include "CSPlayerShip.h"
#include "CSVisuals.h"
#include "CSWorldObjects.h"

ACSPirateShip::ACSPirateShip()
{
	Team = 1;
	MaxHealth = Health = 50.f;
	MaxSpeed = 2600.f * CSWorld;
	TurnRate = 60.f;
	CannonDamage = 7.f;
	BowReload = 1.1f;
	BroadsideReload = 1.4f;
	AggroRange = 16000.f * CSWorld;
	Radius = 6200.f;

	HullColor = FLinearColor(0.07f, 0.07f, 0.09f);
	SailColor = FLinearColor(0.85f, 0.06f, 0.05f);
	TrimColor = FLinearColor(0.6f, 0.55f, 0.45f);
	EngineColor = FLinearColor(1.f, 0.25f, 0.1f);
	SailGlow = 0.9f;
}

void ACSPirateShip::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
	Waypoint = Home;
	Side = FMath::RandBool() ? 1.f : -1.f;
	Reaction = FMath::FRandRange(0.f, 1.f);
}

void ACSPirateShip::MakeFlagship()
{
	bFlagship = true;
	MaxHealth = Health = 220.f;
	MaxSpeed = 2300.f * CSWorld;
	TurnRate = 45.f;
	CannonDamage = 10.f;
	BroadsideReload = 1.0f;
	Radius = 10500.f;
	AggroRange = 20000.f * CSWorld;
	Body->SetRelativeScale3D(FVector(ShipScale * 1.7f));
}

void ACSPirateShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead || bGrappled)
	{
		return;
	}

	const float K = CSWorld;
	ACSGameMode* G = GM();
	ACSPlayerShip* Player = G ? G->GetPlayerShip() : nullptr;
	const FVector Loc = GetActorLocation();
	// Durante un abbordaggio le altre navi restano a distanza.
	const bool bPlayerOk = Player && !Player->bDead && G->Phase == ECSPhase::Playing && !G->IsBoarding();

	FVector Desired = GetActorForwardVector();
	float TargetSpeed = MaxSpeed * 0.5f;

	const float Dist = bPlayerOk ? FVector::Dist2D(Player->GetActorLocation(), Loc) : 1e12f;
	bAggro = bPlayerOk && (Dist < AggroRange || (bAggro && Dist < AggroRange * 1.5f));

	if (bAggro)
	{
		// Mira un po' avanti al giocatore.
		const FVector Target = Player->GetActorLocation() + Player->GetVelocity() * FMath::Min(Dist / (7000.f * K), 1.2f);
		const FVector ToTarget = (Target - Loc).GetSafeNormal2D();
		SideTimer -= DeltaSeconds;
		if (SideTimer <= 0.f)
		{
			SideTimer = FMath::FRandRange(6.f, 12.f);
			Side = FMath::RandBool() ? 1.f : -1.f;
		}
		if (Dist > 6000.f * K)
		{
			Desired = ToTarget;
			TargetSpeed = MaxSpeed;
		}
		else
		{
			// Da vicino si mette di fianco per sparare le bordate.
			const FVector Flank = FVector::CrossProduct(ToTarget, FVector::UpVector) * Side;
			const float Approach = FMath::Clamp((Dist - 3800.f * K) / (2000.f * K), -1.f, 1.f);
			Desired = (Flank + ToTarget * Approach).GetSafeNormal2D();
			TargetSpeed = MaxSpeed * 0.7f;
		}

		Reaction -= DeltaSeconds;
		if (Reaction <= 0.f && Dist < 8000.f * K)
		{
			const float DotRight = FVector::DotProduct(ToTarget, GetActorRightVector());
			const float DotFwd = FVector::DotProduct(ToTarget, GetActorForwardVector());
			if (DotRight > 0.8f)
			{
				FireBroadside(true);
				Reaction = FMath::FRandRange(0.6f, 1.6f);
			}
			else if (DotRight < -0.8f)
			{
				FireBroadside(false);
				Reaction = FMath::FRandRange(0.6f, 1.6f);
			}
			else if (DotFwd > 0.96f)
			{
				FireBow();
			}
		}
	}
	else
	{
		// Pattuglia attorno alla base.
		WaypointTimer -= DeltaSeconds;
		if (WaypointTimer <= 0.f || FVector::Dist2D(Loc, Waypoint) < 1500.f * K)
		{
			WaypointTimer = FMath::FRandRange(8.f, 15.f);
			const FVector2D R = FMath::RandPointInCircle(6000.f * K);
			Waypoint = Home + FVector(R.X, R.Y, 0.f);
		}
		Desired = (Waypoint - Loc).GetSafeNormal2D();
		// Se stai abbordando qualcuno, gli altri si tengono lontani.
		if (Player && G && G->IsBoarding() && FVector::Dist2D(Player->GetActorLocation(), Loc) < 9000.f * K)
		{
			Desired = (Loc - Player->GetActorLocation()).GetSafeNormal2D();
		}
	}

	// Evita pianeti, asteroidi e altre navi.
	FVector Avoid = FVector::ZeroVector;
	if (G)
	{
		for (ACSPlanet* P : G->Planets)
		{
			if (!IsValid(P)) continue;
			const FVector D = Loc - P->GetActorLocation();
			const float Safe = P->Radius + Radius + 2500.f * K;
			const float d = D.Size2D();
			if (d < Safe)
			{
				Avoid += D.GetSafeNormal2D() * (Safe - d) / Safe * 3.f;
			}
		}
		for (ACSAsteroid* A : G->Asteroids)
		{
			if (!IsValid(A)) continue;
			const FVector D = Loc - A->GetActorLocation();
			const float Safe = A->Radius + Radius + 900.f * K;
			if (D.SizeSquared2D() < Safe * Safe)
			{
				const float d = D.Size2D();
				Avoid += D.GetSafeNormal2D() * (Safe - d) / Safe * 1.5f;
			}
		}
		for (ACSPirateShip* Other : G->Pirates)
		{
			if (!IsValid(Other) || Other == this) continue;
			const FVector D = Loc - Other->GetActorLocation();
			const float Safe = Radius + Other->Radius + 800.f * K;
			if (D.SizeSquared2D() < Safe * Safe)
			{
				Avoid += D.GetSafeNormal2D();
			}
		}
		// Niente speronamenti: le navi non si attraversano.
		if (Player && !Player->bDead)
		{
			const FVector D = Loc - Player->GetActorLocation();
			const float Safe = Radius + Player->Radius + 1500.f;
			if (D.SizeSquared2D() < Safe * Safe)
			{
				Avoid += D.GetSafeNormal2D() * 2.f;
			}
		}
	}
	Desired = (Desired + Avoid).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());

	const float Delta = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Desired.Rotation().Yaw);
	const float Turn = FMath::Clamp(Delta / 25.f, -1.f, 1.f);
	Steer(DeltaSeconds, Turn, TargetSpeed);
}

void ACSPirateShip::Die()
{
	Super::Die();
	SetLifeSpan(0.2f);
}
