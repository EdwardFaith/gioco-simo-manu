#include "Flight/EyeEnemyFighter.h"
#include "EyeInTheSky.h"
#include "Combat/EyeProjectile.h"
#include "Core/EyeAssets.h"
#include "Core/EyePlayerController.h"
#include "Flight/EyeExplosion.h"
#include "Flight/EyeShip.h"
#include "Roguelite/EyeDiscountStation.h"
#include "Roguelite/EyeRunComponent.h"
#include "World/EyePlanet.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor CherubWhite(0.9f, 0.88f, 0.82f);
	const FLinearColor CherubGold(1.f, 0.72f, 0.25f);
	const FLinearColor CherubTracer(1.f, 0.75f, 0.2f);

	/** Oltre questa distanza il Cherubino non ti vede. */
	constexpr float DetectionRange = 600000.f;
	/** Attorno al Discount Spaziale non si spara: Edward-Industries paga la protezione. */
	constexpr float NeutralZone = 30000.f;
	/** Sotto questa quota vira via dal pianeta. */
	constexpr float SafeAltitude = 5000.f;
}

AEyeEnemyFighter::AEyeEnemyFighter()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(420.f);
	Collision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Collision;

	// --- Corpo: un grande occhio bianco con l'iride d'oro ---
	BodyParts.Add(AddPart(TEXT("Body"), TEXT("Sphere"), Collision, FVector::ZeroVector, FRotator::ZeroRotator, FVector(2.6f)));
	GoldParts.Add(AddPart(TEXT("Collar"), TEXT("Cylinder"), Collision, FVector(-40, 0, 0), FRotator(90.f, 0, 0), FVector(2.8f, 2.8f, 0.12f)));
	NeonParts.Add(AddPart(TEXT("Iris"), TEXT("Sphere"), Collision, FVector(105, 0, 0), FRotator::ZeroRotator, FVector(0.5f, 1.5f, 1.5f)));
	Pupil = AddPart(TEXT("Pupil"), TEXT("Sphere"), Collision, FVector(125, 0, 0), FRotator::ZeroRotator, FVector(0.3f, 0.7f, 0.7f));
	Flame = AddPart(TEXT("Flame"), TEXT("Cone"), Collision, FVector(-220, 0, 0), FRotator(90.f, 0, 0), FVector(0.8f, 0.8f, 1.5f));
	Flame->SetCastShadow(false);

	// --- Quattro ali: due sopra e due sotto, a X ---
	struct FWingDef { float Side; float Z; float Roll; };
	const FWingDef Defs[] = { { -1.f, 60.f, -22.f }, { 1.f, 60.f, 22.f }, { -1.f, -50.f, 28.f }, { 1.f, -50.f, -28.f } };
	for (int32 i = 0; i < 4; ++i)
	{
		const FWingDef& D = Defs[i];
		USceneComponent* Pivot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("WingPivot_%d"), i));
		Pivot->SetupAttachment(Collision);
		Pivot->SetRelativeLocationAndRotation(FVector(-40.f, D.Side * 110.f, D.Z), FRotator(0.f, 0.f, D.Roll));
		WingPivots.Add(Pivot);
		WingBaseRot.Add(FRotator(0.f, 0.f, D.Roll));

		Wings.Add(AddPart(*FString::Printf(TEXT("Wing_%d"), i), TEXT("Cube"), Pivot, FVector(0.f, D.Side * 190.f, 0.f), FRotator::ZeroRotator, FVector(1.4f, 3.8f, 0.08f)));
		Wings.Add(AddPart(*FString::Printf(TEXT("Feather_%d"), i), TEXT("Cube"), Pivot, FVector(-60.f, D.Side * 140.f, 0.f), FRotator::ZeroRotator, FVector(1.f, 2.6f, 0.1f)));
		NeonParts.Add(AddPart(*FString::Printf(TEXT("WingTrim_%d"), i), TEXT("Cube"), Pivot, FVector(72.f, D.Side * 190.f, 0.f), FRotator::ZeroRotator, FVector(0.06f, 3.8f, 0.12f)));
	}

	// --- Aureola: anello di 12 segmenti al neon che gira sopra la testa ---
	Halo = CreateDefaultSubobject<USceneComponent>(TEXT("Halo"));
	Halo->SetupAttachment(Collision);
	Halo->SetRelativeLocation(FVector(0.f, 0.f, 200.f));
	for (int32 i = 0; i < 12; ++i)
	{
		const float A = i * 30.f;
		const float R = FMath::DegreesToRadians(A);
		NeonParts.Add(AddPart(*FString::Printf(TEXT("Halo_%d"), i), TEXT("Cube"), Halo,
			FVector(FMath::Cos(R) * 150.f, FMath::Sin(R) * 150.f, 0.f), FRotator(0.f, A + 90.f, 0.f), FVector(0.8f, 0.1f, 0.1f)));
	}

	EngineLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EngineLight"));
	EngineLight->SetupAttachment(Collision);
	EngineLight->SetRelativeLocation(FVector(-320.f, 0.f, 0.f));
	EngineLight->SetIntensityUnits(ELightUnits::Unitless);
	EngineLight->SetIntensity(15000.f);
	EngineLight->SetAttenuationRadius(1500.f);
	EngineLight->SetLightColor(FLinearColor(1.f, 0.8f, 0.4f));
	EngineLight->SetCastShadows(false);
}

UStaticMeshComponent* AEyeEnemyFighter::AddPart(const TCHAR* Name, const TCHAR* Shape, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(Loc, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return C;
}

void AEyeEnemyFighter::BeginPlay()
{
	Super::BeginPlay();
	Phase = FMath::FRandRange(0.f, 10.f);
	if (Home.IsZero())
	{
		Home = GetActorLocation();
	}

	for (UStaticMeshComponent* P : BodyParts) { EyeAssets::ApplySurface(P, CherubWhite, 0.35f, 0.f); }
	for (UStaticMeshComponent* P : Wings)     { EyeAssets::ApplySurface(P, FLinearColor(0.95f, 0.95f, 0.92f), 0.5f, 0.f); }
	for (UStaticMeshComponent* P : GoldParts) { EyeAssets::ApplySurface(P, CherubGold, 0.2f, 1.f); }
	for (UStaticMeshComponent* P : NeonParts) { EyeAssets::ApplyNeon(P, CherubGold, 18.f); }
	EyeAssets::ApplySurface(Pupil, FLinearColor(0.01f, 0.01f, 0.01f), 0.1f, 0.f);
	EyeAssets::ApplyNeon(Flame, FLinearColor(1.f, 0.85f, 0.5f), 25.f);
}

int32 AEyeEnemyFighter::CountAlive(const UWorld* World)
{
	int32 N = 0;
	if (World)
	{
		for (TActorIterator<AEyeEnemyFighter> It(World); It; ++It)
		{
			N += It->IsDead() ? 0 : 1;
		}
	}
	return N;
}

AEyeShip* AEyeEnemyFighter::FindTarget() const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeShip* Ship = PC ? Cast<AEyeShip>(PC->GetPawn()) : nullptr;
	if (!Ship || Ship->IsDestroyed())
	{
		return nullptr;
	}
	if (const AEyePlayerController* EPC = Cast<AEyePlayerController>(PC); EPC && EPC->GetShopStation())
	{
		return nullptr;
	}
	for (TActorIterator<AEyeDiscountStation> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared(It->GetActorLocation(), Ship->GetActorLocation()) < FMath::Square(NeutralZone))
		{
			return nullptr;
		}
	}
	if (FVector::DistSquared(Ship->GetActorLocation(), GetActorLocation()) > FMath::Square(DetectionRange))
	{
		return nullptr;
	}
	return Ship;
}

void AEyeEnemyFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead || DeltaSeconds <= 0.f)
	{
		return;
	}
	LocalTime += DeltaSeconds;

	const FVector Loc = GetActorLocation();
	AEyeShip* Target = FindTarget();
	if (!Target)
	{
		Mode = EMode::Patrol;
	}
	else if (Mode == EMode::Patrol)
	{
		Mode = EMode::Attack;
	}

	FVector Desired = GetActorForwardVector();
	FVector Aim = Loc;
	float Speed = MaxSpeed;

	switch (Mode)
	{
	case EMode::Attack:
	{
		const FVector ToTarget = Target->GetActorLocation() - Loc;
		const float Dist = ToTarget.Size();
		// Mira al punto di intercetto: dove sara' la nave quando il colpo arriva.
		const float Flight = Dist / BulletSpeed;
		Aim = Target->GetActorLocation() + (Target->GetVelocity() - Velocity) * Flight;
		Desired = (Aim - Loc).GetSafeNormal();
		if (Dist > 9000.f)
		{
			// Da lontano zigzaga un po' per non essere un bersaglio facile.
			Desired += GetActorRightVector() * FMath::Sin(LocalTime * 1.3f + Phase) * 0.12f
				+ GetActorUpVector() * FMath::Cos(LocalTime * 1.1f + Phase) * 0.1f;
		}
		// Disimpegna se sta per speronarti (meno di ~0,6 s all'impatto).
		const float Closing = FVector::DotProduct(Velocity - Target->GetVelocity(), ToTarget.GetSafeNormal());
		// Da vicino rallenta per restarti in coda invece di sfrecciare via.
		if (Dist < 25000.f)
		{
			Speed = FMath::Max(Target->GetVelocity().Size() + 6000.f, MaxSpeed * 0.6f);
		}
		if (Dist < FMath::Max(BreakOffDistance, Closing * 0.5f))
		{
			Mode = EMode::BreakOff;
			ModeTime = FMath::FRandRange(1.6f, 2.8f);
			const FVector Dir = ToTarget.GetSafeNormal();
			BreakDir = (FVector::CrossProduct(Dir, FMath::VRand()).GetSafeNormal() - Dir * 0.3f).GetSafeNormal();
		}
		break;
	}
	case EMode::BreakOff:
		Desired = BreakDir;
		Speed = MaxSpeed * 1.25f;
		ModeTime -= DeltaSeconds;
		if (ModeTime <= 0.f)
		{
			Mode = EMode::Attack;
		}
		break;

	case EMode::Patrol:
	{
		// Gira attorno a casa, largo e lento.
		const FVector Offset = Loc - Home;
		const float D = Offset.Size();
		if (D > 30000.f)
		{
			Desired = -Offset;
		}
		else
		{
			Desired = FVector::CrossProduct(Offset.IsNearlyZero() ? GetActorRightVector() : Offset, FVector::UpVector).GetSafeNormal()
				- Offset.GetSafeNormal() * FMath::Clamp((D - 15000.f) / 15000.f, 0.f, 1.f);
		}
		Speed = MaxSpeed * 0.5f;
		break;
	}
	}

	// Non schiantarti sui pianeti.
	float Altitude = 0.f;
	if (AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), Loc, &Altitude))
	{
		if (Altitude < SafeAltitude)
		{
			Desired = Desired.GetSafeNormal() + Planet->GetUp(Loc) * 3.f * (1.f - Altitude / SafeAltitude);
		}
	}

	Steer(Desired, DeltaSeconds);
	Velocity = FMath::VInterpTo(Velocity, GetActorForwardVector() * Speed, DeltaSeconds, 1.5f);

	FHitResult Hit;
	AddActorWorldOffset(Velocity * DeltaSeconds, true, &Hit);
	if (Hit.bBlockingHit)
	{
		if (AEyeProjectile* Bullet = Cast<AEyeProjectile>(Hit.GetActor()))
		{
			// Ci e' volato dentro un colpo: conta come colpito da chi l'ha sparato.
			AActor* By = Bullet->GetOwner();
			Bullet->Destroy();
			Die(By);
			return;
		}
		if (Cast<AEyeEnemyFighter>(Hit.GetActor()))
		{
			// Gregari che si sfiorano: scivolano via.
			Velocity = FVector::VectorPlaneProject(Velocity, Hit.Normal);
		}
		else
		{
			if (AEyeShip* Rammed = Cast<AEyeShip>(Hit.GetActor()))
			{
				Rammed->TakeHit(Velocity.GetSafeNormal(), this);
			}
			Die(nullptr); // schianto
			return;
		}
	}

	UpdateWeapons(Mode == EMode::Attack ? Target : nullptr, Aim, DeltaSeconds);

	// Animazioni: ali che battono, aureola che gira, motore che pulsa.
	const float Flap = FMath::Sin(LocalTime * 7.f + Phase) * 12.f;
	for (int32 i = 0; i < WingPivots.Num(); ++i)
	{
		const float Sign = (i % 2 == 0) ? -1.f : 1.f;
		WingPivots[i]->SetRelativeRotation(WingBaseRot[i] + FRotator(0.f, 0.f, Flap * Sign));
	}
	Halo->AddLocalRotation(FRotator(0.f, 90.f * DeltaSeconds, 0.f));
	const float Power = Velocity.Size() / MaxSpeed;
	Flame->SetRelativeScale3D(FVector(0.8f, 0.8f, 0.5f + Power * 1.5f + FMath::FRandRange(0.f, 0.2f)));
	EngineLight->SetIntensity(5000.f + Power * 20000.f);
}

void AEyeEnemyFighter::Steer(const FVector& DesiredDir, float DeltaSeconds)
{
	const FVector Want = DesiredDir.GetSafeNormal();
	if (Want.IsNearlyZero())
	{
		return;
	}
	const FVector Fwd = GetActorForwardVector();
	const FVector Up = GetActorUpVector();
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd, Want), -1.f, 1.f));
	const float MaxStep = FMath::DegreesToRadians(TurnRate) * DeltaSeconds;

	FVector NewFwd = Want;
	if (Angle > MaxStep)
	{
		FVector Axis = FVector::CrossProduct(Fwd, Want).GetSafeNormal();
		if (Axis.IsNearlyZero())
		{
			Axis = Up; // esattamente all'indietro: gira di lato
		}
		NewFwd = FQuat(Axis, MaxStep).RotateVector(Fwd);
	}

	// Inclinati nella virata, come un aereo.
	const FVector Lateral = Want - Fwd * FVector::DotProduct(Want, Fwd);
	const FVector WantUp = (Up + Lateral * 0.8f).GetSafeNormal();
	const FVector NewUp = FMath::VInterpTo(Up, WantUp, DeltaSeconds, 3.f).GetSafeNormal();
	SetActorRotation(FRotationMatrix::MakeFromXZ(NewFwd, NewUp).Rotator());
}

void AEyeEnemyFighter::UpdateWeapons(AEyeShip* Target, const FVector& AimPoint, float DeltaSeconds)
{
	if (!Target)
	{
		OnTargetTime = 0.f;
		ShotsLeft = 0;
		return;
	}
	const FVector ToAim = AimPoint - GetActorLocation();
	if (ToAim.SizeSquared() > FMath::Square(FireRange))
	{
		OnTargetTime = 0.f;
		return;
	}

	const float AngleDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(GetActorForwardVector(), ToAim.GetSafeNormal()), -1.f, 1.f)));
	OnTargetTime = (AngleDeg <= FireCone) ? OnTargetTime + DeltaSeconds : FMath::Max(0.f, OnTargetTime - DeltaSeconds);

	if (OnTargetTime >= ReactionTime && LocalTime >= NextShotTime)
	{
		if (ShotsLeft <= 0)
		{
			ShotsLeft = BurstShots;
		}
		FireShot();
		--ShotsLeft;
		NextShotTime = LocalTime + (ShotsLeft > 0 ? ShotInterval : BurstCooldown * FMath::FRandRange(0.8f, 1.3f));
	}
}

void AEyeEnemyFighter::FireShot()
{
	bLeftGun = !bLeftGun;
	const FVector Muzzle = GetActorTransform().TransformPosition(FVector(260.f, bLeftGun ? -160.f : 160.f, 0.f));
	const FVector Dir = FMath::VRandCone(GetActorForwardVector(), FMath::DegreesToRadians(1.f));

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AEyeProjectile* P = GetWorld()->SpawnActor<AEyeProjectile>(Muzzle, Dir.Rotation(), Params))
	{
		P->SetActorScale3D(FVector(8.f));
		P->Launch(this, Velocity + Dir * BulletSpeed, CherubTracer);
		Collision->IgnoreActorWhenMoving(P, true); // non schiantarti sui tuoi colpi
	}
}

void AEyeEnemyFighter::Die(AActor* Killer)
{
	if (bDead)
	{
		return;
	}
	bDead = true;

	AEyeExplosion::Spawn(GetWorld(), GetActorLocation(), Velocity, CherubTracer, 900.f, 14, CherubWhite);
	UE_LOG(LogEye, Log, TEXT("Cherubino %s abbattuto (%s)."), *GetName(), Killer ? *Killer->GetName() : TEXT("schianto"));

	if (const APawn* KillerPawn = Cast<APawn>(Killer))
	{
		if (AEyePlayerController* PC = Cast<AEyePlayerController>(KillerPawn->GetController()))
		{
			PC->Run->AddCredits(Bounty, TEXT("Cherubino abbattuto"), true);
		}
	}
	Destroy();
}

TArray<AEyeEnemyFighter*> AEyeEnemyFighter::SpawnSquad(UWorld* World, const FVector& Center, const FVector& LookAt, int32 Count, float InitialSpeed)
{
	TArray<AEyeEnemyFighter*> Out;
	if (!World)
	{
		return Out;
	}
	const FRotator Facing = (LookAt - Center).Rotation();
	const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
	const FVector Back = -Facing.Vector();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	for (int32 i = 0; i < Count; ++i)
	{
		const float Slot = i - (Count - 1) * 0.5f;
		const FVector Loc = Center + Right * Slot * 2200.f + Back * FMath::Abs(Slot) * 1500.f;
		if (AEyeEnemyFighter* F = World->SpawnActor<AEyeEnemyFighter>(Loc, Facing, Params))
		{
			F->SetHome(Center);
			F->LaunchForward(InitialSpeed);
			AEyeExplosion::Spawn(World, Loc, FVector::ZeroVector, FLinearColor(1.f, 0.95f, 0.8f), 700.f, 0, FLinearColor::White);
			Out.Add(F);
		}
	}
	return Out;
}
