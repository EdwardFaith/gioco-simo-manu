#pragma once

#include "CoreMinimal.h"
#include "CSShip.h"
#include "CSPlayerShip.generated.h"

class USpringArmComponent;
class UCameraComponent;

// La "Cometa Errante": il veliero del giocatore.
UCLASS()
class CORSARISTELLARI_API ACSPlayerShip : public ACSShip
{
	GENERATED_BODY()

public:
	ACSPlayerShip();
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> Arm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	float Energy = 100.f;
	float MaxEnergy = 100.f;
	float Throttle = 0.f;
	bool bBoosting = false;

	void Heal(float Amount) { Health = FMath::Min(MaxHealth, Health + Amount); }

private:
	float CameraYawOffset = 0.f;
};
