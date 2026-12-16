#include "Combat/EyeProjectile.h"
#include "Core/EyeCharacter.h"
#include "Core/EyePlayerController.h"
#include "Flight/EyeEnemyFighter.h"
#include "Flight/EyeShip.h"
#include "Roguelite/EyeRunComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AEyeProjectile::AEyeProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(5.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_GameTraceChannel1); // "Projectile"
	Collision->SetCollisionResponseToAllChannels(ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore); // i proiettili non si scontrano tra loro
	Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Collision;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetStaticMesh(SphereMesh.Object);
	Visual->SetRelativeScale3D(FVector(0.6f, 0.05f, 0.05f)); // allungato: sembra una scia
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCastShadow(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Collision);
	Glow->SetIntensityUnits(ELightUnits::Unitless);
	Glow->SetIntensity(6000.f);
	Glow->SetAttenuationRadius(300.f);
	Glow->SetCastShadows(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 0.f;
	Movement->MaxSpeed = 0.f; // nessun limite
	Movement->ProjectileGravityScale = 0.f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
}

void AEyeProjectile::Launch(AActor* InShooter, const FVector& Velocity, const FLinearColor& Color)
{
	Shooter = InShooter;
	Direction = Velocity.GetSafeNormal();
	if (InShooter)
	{
		Collision->IgnoreActorWhenMoving(InShooter, true);
	}

	Movement->Velocity = Velocity;
	Movement->OnProjectileStop.AddUniqueDynamic(this, &AEyeProjectile::HandleStop);

	Glow->SetLightColor(Color);
	if (UMaterialInstanceDynamic* MID = Visual->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color * 4.f);
	}
}

void AEyeProjectile::Deflect(AActor* NewOwner, const FVector& Aim)
{
	const float Speed = Movement->Velocity.Size() * 1.3f;
	FVector Dir = Aim;
	if (const AActor* Old = Shooter.Get())
	{
		Dir = (Old->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		Collision->IgnoreActorWhenMoving(const_cast<AActor*>(Old), false);
	}
	SetOwner(NewOwner);
	Age = 0.f;
	Launch(NewOwner, Dir * Speed, FLinearColor(1.f, 1.f, 1.f));
}

void AEyeProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Age > MaxAge)
	{
		Destroy();
	}
}

void AEyeProjectile::HandleStop(const FHitResult& Hit)
{
	if (AEyeCharacter* Victim = Cast<AEyeCharacter>(Hit.GetActor()))
	{
		if (Victim != Shooter.Get())
		{
			Victim->Die(Direction, Shooter.Get());
		}
	}
	else if (AEyeEnemyFighter* Fighter = Cast<AEyeEnemyFighter>(Hit.GetActor()))
	{
		if (Fighter != Shooter.Get())
		{
			Fighter->Die(Shooter.Get());
		}
	}
	else if (AEyeShip* Ship = Cast<AEyeShip>(Hit.GetActor()))
	{
		if (Ship != Shooter.Get())
		{
			Ship->TakeHit(Direction, Shooter.Get());
		}
	}
	else if (UPrimitiveComponent* Other = Hit.GetComponent())
	{
		// Cristalli dei pianeti: si frantumano e danno Upronio grezzo (crediti).
		UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(Other);
		if (ISM && ISM->ComponentHasTag(TEXT("EyeMinable")) && Hit.Item != INDEX_NONE && ISM->RemoveInstance(Hit.Item))
		{
			if (const APawn* ShooterPawn = Cast<APawn>(Shooter.Get()))
			{
				if (AEyePlayerController* PC = Cast<AEyePlayerController>(ShooterPawn->GetController()))
				{
					PC->Run->AddCredits(5, TEXT("Upronio grezzo"));
				}
			}
		}
		if (Other->IsSimulatingPhysics())
		{
			Other->AddImpulseAtLocation(Direction * 30000.f, Hit.ImpactPoint);
		}
	}
	Destroy();
}
