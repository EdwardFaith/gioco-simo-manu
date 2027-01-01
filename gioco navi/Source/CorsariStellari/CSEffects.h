#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CSEffects.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;

// Lampo luminoso che si espande e svanisce (spari, impatti, esplosioni).
UCLASS()
class CORSARISTELLARI_API ACSFlash : public AActor
{
	GENERATED_BODY()

public:
	ACSFlash();
	virtual void Tick(float DeltaSeconds) override;

	static void Spawn(UWorld* World, const FVector& Loc, float StartSize, float EndSize, float Life,
		const FLinearColor& Color, float Intensity, float LightRadius = 0.f);

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Ball;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Mat;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	float Age = 0.f;
	float Life = 0.3f;
	float Size0 = 50.f;
	float Size1 = 200.f;
	float Glow = 10.f;
	float LightIntensity = 0.f;
};

// Rottame che vola via quando una nave affonda.
UCLASS()
class CORSARISTELLARI_API ACSDebris : public AActor
{
	GENERATED_BODY()

public:
	ACSDebris();
	virtual void Tick(float DeltaSeconds) override;

	static void Burst(UWorld* World, const FVector& Loc, const FVector& BaseVel, int32 Count,
		const FLinearColor& ColorA, const FLinearColor& ColorB, float Scale = 1.f);

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Piece;

	FVector Vel = FVector::ZeroVector;
	FRotator Spin = FRotator::ZeroRotator;
	FVector BaseScale = FVector::OneVector;
	float Age = 0.f;
	float Life = 3.f;
};
