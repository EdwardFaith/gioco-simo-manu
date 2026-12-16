// EYE IN THE SKY - esplosione nello spazio: palla di luce che si espande e
// svanisce, piu' detriti che volano via senza gravita'.
// Si usa con AEyeExplosion::Spawn(...), non serve piazzarla a mano.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeExplosion.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS()
class EYEINTHESKY_API AEyeExplosion : public AActor
{
	GENERATED_BODY()

public:
	AEyeExplosion();

	/**
	 * Crea un'esplosione.
	 * @param Size        raggio finale della palla di luce (uu)
	 * @param DebrisCount quanti pezzi volano via (0 = solo il lampo)
	 */
	static AEyeExplosion* Spawn(UWorld* World, const FVector& Location, const FVector& Velocity,
		const FLinearColor& Color, float Size, int32 DebrisCount, const FLinearColor& DebrisColor);

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Ball;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UPointLightComponent> Light;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BallMID;

	FVector Drift = FVector::ZeroVector;
	float Size = 1000.f;
	float Age = 0.f;
	float Duration = 1.1f;
};
