#pragma once

#include "CoreMinimal.h"
#include "CSInventory.h"
#include "CSShip.h"
#include "CSPlayerShip.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UBoxComponent;

// La "Cometa Errante": il veliero del giocatore.
// Al timone: visuale esterna in terza persona, con V la prima persona.
// Con F si lascia il timone e si gira a piedi per la nave (ponte, stiva, cabina).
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

	// Il capitano: la vita resta salvata quando prende il timone.
	float CaptainHealth = 100.f;
	float CaptainMaxHealth = 100.f;

	// Inventario del capitano e stiva (restano tra un abbordaggio e l'altro).
	FCSInventory Inv;

	void Heal(float Amount) { Health = FMath::Min(MaxHealth, Health + Amount); }
	void SetFirstPerson(bool bEnable);
	bool IsAtHelm() const { return GetController() != nullptr; }
	// Ricostruisce casse del bottino in stiva, armi e vestiti nella cabina.
	void RefreshInterior();

protected:
	virtual void BuildExtras() override;
	virtual float GetAutoReloadTime() const override;
	virtual bool ConsumeCannonball() override;

private:
	void AddLamp(const FVector& ModelLoc, float LightRadius, float Intensity);
	void AddDynPart(const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color, float Glow = 0.f);
	void AddDynBox(const FVector& Center, const FVector& Extent);

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> DynParts;

	float CameraYawOffset = 0.f;
	float HelmYaw = 0.f;
	float HelmPitch = 0.f;
};
