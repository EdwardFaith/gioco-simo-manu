// EYE IN THE SKY - (Claude di Manu) LA PALLA DI FUOCO che si vede volare (il danno lo fa AEyeSurvivor quando arriva).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeFireBall.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AEyeFireBall : public AActor
{
	GENERATED_BODY()
public:
	AEyeFireBall();
	virtual void Tick(float Dt) override;
	/** Da From a To in Time secondi. */
	static void Launch(const UObject* Ctx, const FVector& From, const FVector& To, float Time);
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Core;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Skin;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
	FVector A = FVector::ZeroVector, Z = FVector::ZeroVector;
	float T = 0.f, Long = 1.f, Puff = 0.f;
};
