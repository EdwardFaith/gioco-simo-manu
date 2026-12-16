#include "World/EyeStarfield.h"
#include "Core/EyeAssets.h"
#include "World/EyePlanet.h"

#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AEyeStarfield::AEyeStarfield()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	for (int32 i = 0; i < 3; ++i)
	{
		UInstancedStaticMeshComponent* Layer = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Stars_%d"), i));
		Layer->SetupAttachment(Root);
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetCastShadow(false);
		Layer->bNeverDistanceCull = true;
		StarLayers.Add(Layer);
	}
}

void AEyeStarfield::BeginPlay()
{
	Super::BeginPlay();

	// Bianco, azzurro, rosa: tre "famiglie" di stelle.
	const FLinearColor Colors[3] = { {1.f, 0.95f, 0.9f}, {0.5f, 0.7f, 1.f}, {1.f, 0.4f, 0.8f} };
	FRandomStream Stream(Seed);
	for (int32 L = 0; L < StarLayers.Num(); ++L)
	{
		UInstancedStaticMeshComponent* Layer = StarLayers[L];
		Layer->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		EyeAssets::ApplyNeon(Layer, Colors[L], 40.f);

		TArray<FTransform> Instances;
		const int32 Count = StarCount / StarLayers.Num();
		for (int32 i = 0; i < Count; ++i)
		{
			// Piu' stelle vicino a una "via lattea" (piano inclinato).
			FVector Dir = Stream.GetUnitVector();
			if (Stream.FRand() < 0.45f)
			{
				Dir.Z *= 0.12f;
				Dir = FRotator(35.f, 0.f, 20.f).RotateVector(Dir.GetSafeNormal());
			}
			// Grandezza apparente costante qualunque sia la distanza (tarata su 60 km).
			const float Size = (FMath::Pow(Stream.FRand(), 4.f) * 600.f + 120.f) * (Distance / 6000000.f);
			Instances.Add(FTransform(FQuat::Identity, Dir * Distance, FVector(Size)));
		}
		Layer->AddInstances(Instances, false);
	}
}

void AEyeStarfield::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Cam)
	{
		return;
	}
	const FVector CamLoc = Cam->GetCameraLocation();
	SetActorLocation(CamLoc);

	// Di giorno, dentro l'atmosfera di un pianeta, le stelle non si vedono.
	if (!Sun.IsValid())
	{
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			const UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(It->GetLightComponent());
			if (L && L->IsUsedAsAtmosphereSunLight())
			{
				Sun = *It;
			}
		}
	}
	bool bVisible = true;
	float Altitude = 0.f;
	if (const AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), CamLoc, &Altitude); Planet && Sun.IsValid() && Planet->AtmosphereKm > 0.f)
	{
		const float SunDot = FVector::DotProduct(Planet->GetUp(CamLoc), -Sun->GetActorForwardVector());
		bVisible = !(Altitude < Planet->AtmosphereKm * 100000.f * 0.8f && SunDot > -0.12f);
	}
	if (bVisible != bStarsVisible)
	{
		bStarsVisible = bVisible;
		for (UInstancedStaticMeshComponent* Layer : StarLayers)
		{
			Layer->SetVisibility(bVisible);
		}
	}
}
