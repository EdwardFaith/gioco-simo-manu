#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CSWorldObjects.generated.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;

// Pianeta (o stella): ha gravita' che attira le navi e una superficie che le danneggia.
UCLASS()
class CORSARISTELLARI_API ACSPlanet : public AActor
{
	GENERATED_BODY()

public:
	ACSPlanet();
	virtual void Tick(float DeltaSeconds) override;

	void Setup(const FString& InName, float InRadius, const FLinearColor& InColor, bool bRing,
		const FLinearColor& RingColor, float InGravity, int32 Seed);
	void SetupStar(float InRadius, const FLinearColor& InColor);
	void SetupTreasure(float InRadius);

	FString PlanetName;
	float Radius = 2000.f;
	float Gravity = 600.f;   // accelerazione sulla superficie (unita'/s^2)
	FLinearColor Color = FLinearColor::White;
	bool bTreasure = false;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Spinner;

	float SpinSpeed = 3.f;
};

// Asteroide: ostacolo che fa danno se lo urti.
UCLASS()
class CORSARISTELLARI_API ACSAsteroid : public AActor
{
	GENERATED_BODY()

public:
	ACSAsteroid();
	virtual void Tick(float DeltaSeconds) override;
	void Setup(float InRadius, FRandomStream& Rng);

	float Radius = 300.f;

private:
	FRotator Spin = FRotator::ZeroRotator;
};

// Frammento della Carta Astrale da raccogliere.
UCLASS()
class CORSARISTELLARI_API ACSFragment : public AActor
{
	GENERATED_BODY()

public:
	ACSFragment();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	float PickupRadius = 5500.f;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Gem;

	float Time = 0.f;
	FVector BaseLocation = FVector::ZeroVector;
};

// Cielo stellato e luci: segue la telecamera cosi' le stelle sembrano infinitamente lontane.
UCLASS()
class CORSARISTELLARI_API ACSSkyRig : public AActor
{
	GENERATED_BODY()

public:
	ACSSkyRig();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void SetSunDirection(const FVector& LightDirection);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> FillLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> StarsWhite;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> StarsBlue;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> StarsGold;
};
