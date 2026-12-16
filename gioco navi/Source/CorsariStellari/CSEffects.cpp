#include "CSEffects.h"

#include "CSVisuals.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ACSFlash::ACSFlash()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSFlash::Spawn(UWorld* World, const FVector& Loc, float StartSize, float EndSize, float InLife,
	const FLinearColor& Color, float Intensity, float LightRadius)
{
	ACSFlash* Flash = CSVis::SpawnAt<ACSFlash>(World, Loc);
	if (!Flash)
	{
		return;
	}
	Flash->Life = FMath::Max(InLife, 0.01f);
	Flash->Size0 = StartSize;
	Flash->Size1 = EndSize;
	Flash->Glow = Intensity;
	Flash->Ball = CSVis::AddPart(Flash, Flash->GetRootComponent(), TEXT("Sphere"), FVector::ZeroVector,
		FRotator::ZeroRotator, FVector(StartSize / 100.f), Color, ECSMat::Additive, Intensity);
	if (Flash->Ball)
	{
		Flash->Mat = Cast<UMaterialInstanceDynamic>(Flash->Ball->GetMaterial(0));
	}

	if (LightRadius > 0.f)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Flash);
		L->SetMobility(EComponentMobility::Movable);
		L->SetupAttachment(Flash->GetRootComponent());
		L->SetCastShadows(false);
		L->RegisterComponent();
		L->SetIntensityUnits(ELightUnits::Unitless);
		Flash->LightIntensity = Intensity * 4000.f;
		L->SetIntensity(Flash->LightIntensity);
		L->SetAttenuationRadius(LightRadius);
		L->SetLightColor(Color);
		Flash->Light = L;
	}
}

void ACSFlash::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / Life, 0.f, 1.f);
	const float Size = FMath::Lerp(Size0, Size1, FMath::Sqrt(T));
	const float Fade = FMath::Square(1.f - T);
	if (Ball)
	{
		Ball->SetRelativeScale3D(FVector(Size / 100.f));
	}
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Intensity"), Glow * Fade);
	}
	if (Light)
	{
		Light->SetIntensity(LightIntensity * Fade);
	}
	if (T >= 1.f)
	{
		Destroy();
	}
}

ACSDebris::ACSDebris()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSDebris::Burst(UWorld* World, const FVector& Loc, const FVector& BaseVel, int32 Count,
	const FLinearColor& ColorA, const FLinearColor& ColorB, float Scale)
{
	for (int32 i = 0; i < Count; ++i)
	{
		ACSDebris* D = CSVis::SpawnAt<ACSDebris>(World, Loc + FMath::VRand() * 80.f * Scale, FMath::VRand().Rotation());
		if (!D)
		{
			continue;
		}
		const bool bGlow = (i % 4 == 0);
		D->BaseScale = FVector(FMath::FRandRange(0.2f, 0.7f), FMath::FRandRange(0.1f, 0.4f), FMath::FRandRange(0.05f, 0.3f)) * Scale;
		D->Piece = CSVis::AddPart(D, D->GetRootComponent(), TEXT("Cube"), FVector::ZeroVector, FRotator::ZeroRotator,
			D->BaseScale, bGlow ? ColorB : ColorA, bGlow ? ECSMat::Glow : ECSMat::Lit, 3.f);
		D->Vel = BaseVel + FMath::VRand() * FMath::FRandRange(400.f, 1400.f) * Scale;
		D->Spin = FRotator(FMath::FRandRange(-360.f, 360.f), FMath::FRandRange(-360.f, 360.f), FMath::FRandRange(-360.f, 360.f));
		D->Life = FMath::FRandRange(2.f, 4.f);
	}
}

void ACSDebris::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Vel *= FMath::Exp(-0.6f * DeltaSeconds);
	SetActorLocation(GetActorLocation() + Vel * DeltaSeconds);
	AddActorLocalRotation(Spin * DeltaSeconds);
	const float Remaining = Life - Age;
	if (Piece && Remaining < 1.f)
	{
		Piece->SetRelativeScale3D(BaseScale * FMath::Max(Remaining, 0.01f));
	}
	if (Remaining <= 0.f)
	{
		Destroy();
	}
}
