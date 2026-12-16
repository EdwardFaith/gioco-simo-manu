#include "Flight/EyeExplosion.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

AEyeExplosion::AEyeExplosion()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("EyeFreezable"));

	Ball = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball"));
	Ball->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
	Ball->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ball->SetCastShadow(false);
	RootComponent = Ball;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Ball);
	Light->SetIntensityUnits(ELightUnits::Unitless);
	Light->SetCastShadows(false);
}

AEyeExplosion* AEyeExplosion::Spawn(UWorld* World, const FVector& Location, const FVector& Velocity,
	const FLinearColor& Color, float InSize, int32 DebrisCount, const FLinearColor& DebrisColor)
{
	if (!World)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeExplosion* E = World->SpawnActor<AEyeExplosion>(Location, FRotator::ZeroRotator, Params);
	if (!E)
	{
		return nullptr;
	}
	E->Size = InSize;
	E->Drift = Velocity * 0.5f;
	E->BallMID = EyeAssets::ApplyNeon(E->Ball, Color, 30.f);
	E->Ball->SetWorldScale3D(FVector(InSize * 0.004f));
	E->Light->SetLightColor(Color);
	E->Light->SetAttenuationRadius(InSize * 12.f);
	E->Light->SetIntensity(400000.f);

	// Detriti: cubetti che volano via e ruotano, senza gravita' (siamo nello spazio).
	for (int32 i = 0; i < DebrisCount; ++i)
	{
		AStaticMeshActor* Piece = World->SpawnActor<AStaticMeshActor>(Location + FMath::VRand() * InSize * 0.2f, FMath::VRand().Rotation(), Params);
		if (!Piece)
		{
			continue;
		}
		UStaticMeshComponent* C = Piece->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(EyeAssets::Shape(i % 3 == 0 ? TEXT("Cone") : TEXT("Cube")));
		C->SetWorldScale3D(FVector(FMath::FRandRange(0.3f, 1.4f), FMath::FRandRange(0.3f, 1.4f), FMath::FRandRange(0.1f, 0.6f)) * (InSize / 1000.f));
		if (i % 4 == 0)
		{
			EyeAssets::ApplyNeon(C, Color, 12.f); // pezzi ancora incandescenti
		}
		else
		{
			EyeAssets::ApplySurface(C, DebrisColor, 0.4f, 0.6f);
		}
		C->SetCollisionProfileName(TEXT("PhysicsActor"));
		C->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore); // proiettili
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		C->SetEnableGravity(false);
		C->SetSimulatePhysics(true);
		C->SetLinearDamping(0.f);
		C->SetPhysicsLinearVelocity(Velocity * 0.6f + FMath::VRand() * FMath::FRandRange(0.5f, 2.5f) * InSize);
		C->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * FMath::FRandRange(90.f, 540.f));
		Piece->SetLifeSpan(FMath::FRandRange(5.f, 9.f));
	}
	return E;
}

void AEyeExplosion::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / Duration, 0.f, 1.f);

	AddActorWorldOffset(Drift * DeltaSeconds);
	// Cresce in fretta e poi si spegne.
	const float Grow = 1.f - FMath::Square(1.f - FMath::Min(T * 2.5f, 1.f));
	Ball->SetWorldScale3D(FVector(FMath::Max(Size * 0.02f * Grow, 0.01f)));
	const float Fade = FMath::Square(1.f - T);
	if (BallMID)
	{
		BallMID->SetScalarParameterValue(TEXT("Intensity"), 30.f * Fade);
	}
	Light->SetIntensity(400000.f * Fade);

	if (T >= 1.f)
	{
		Destroy();
	}
}
