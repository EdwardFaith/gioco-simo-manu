#pragma once

#include "CoreMinimal.h"
#include "CSInventory.h"
#include "CSShip.h"
#include "CSPlayerShip.generated.h"

class USpringArmComponent;
class UCameraComponent;

// La "Cometa Errante": il veliero del giocatore.
// Visuale esterna in terza persona; con V si passa alla prima persona al timone.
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

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> HelmCamera;

	float Energy = 100.f;
	float MaxEnergy = 100.f;
	float Throttle = 0.f;
	bool bBoosting = false;
	bool bFirstPerson = false;

	// Inventario del capitano e stiva (restano tra un abbordaggio e l'altro).
	FCSInventory Inv;

	void Heal(float Amount) { Health = FMath::Min(MaxHealth, Health + Amount); }
	void SetFirstPerson(bool bEnable);

private:
	float CameraYawOffset = 0.f;
	float HelmYaw = 0.f;
	float HelmPitch = 0.f;
};
