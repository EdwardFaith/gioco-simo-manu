// EYE IN THE SKY - proiettile visibile (tracciante neon). Un colpo = un morto.
// E' un proiettile vero (non un raggio istantaneo) cosi' il Fermo Tempo
// puo' congelarlo a mezz'aria.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UProjectileMovementComponent;
class AEyeCharacter;

UCLASS()
class EYEINTHESKY_API AEyeProjectile : public AActor
{
	GENERATED_BODY()

public:
	AEyeProjectile();

	virtual void Tick(float DeltaSeconds) override;

	void Launch(AActor* InShooter, const FVector& Velocity, const FLinearColor& Color);

	/** Respinto dalla spada: torna verso chi l'ha sparato (o dritto lungo Aim). */
	void Deflect(AActor* NewOwner, const FVector& Aim);

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<UPointLightComponent> Glow;

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<UProjectileMovementComponent> Movement;

	/** Secondi di vita "locali" (si fermano col Fermo Tempo). */
	UPROPERTY(EditAnywhere, Category = "Eye")
	float MaxAge = 4.f;

protected:
	UFUNCTION()
	void HandleStop(const FHitResult& Hit);

	TWeakObjectPtr<AActor> Shooter;
	FVector Direction = FVector::ForwardVector;
	float Age = 0.f;
};
