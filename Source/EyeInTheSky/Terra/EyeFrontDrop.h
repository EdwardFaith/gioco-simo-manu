// EYE IN THE SKY - (Claude di Simo) LA DISCESA, scelta da Simo: nella guerra infinita si rinasce appesi al mezzo volante della propria fazione
// (Tritacarne, Trono alato, Libellula), che arriva basso sul posto scelto e ti lascia. SPAZIO: salti giu' prima. Si puo' sparare mentre si scende.
// Il viaggio e' lo stesso su tutti i computer (partenza, arrivo, durata): in rete viaggia un messaggio solo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeRobotParts.h"
#include "EyeFrontDrop.generated.h"

class AEyeSurvivor;

UCLASS(Transient)
class EYEINTHESKY_API AEyeFrontDrop : public AActor
{
	GENERATED_BODY()

public:
	AEyeFrontDrop();
	virtual void Tick(float Dt) override;

	/** Rinato qui: parte la discesa verso Feet. Falso: niente cielo sopra (si rinasce a piedi, come prima). */
	static bool Begin(AEyeSurvivor* P, const FVector& Feet);
	/** Il giocatore di questo computer e' appeso? Lo sposta lui (AEyeSurvivor::UpdateMovement); bJump = SPAZIO. */
	static bool Carry(AEyeSurvivor* P, bool bJump);
	static bool Riding(const AEyeSurvivor* P);
	/** Quello di un altro giocatore (dal messaggio di rete). */
	static AEyeFrontDrop* Show(UWorld* World, const FVector& From, const FVector& To, int32 Side);

private:
	FVector Seat() const;
	void Let(bool bHurt);
	UPROPERTY() TObjectPtr<USceneComponent> Base;
	EyeRobot::FSet Rig;
	TWeakObjectPtr<AEyeSurvivor> Hero;
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
	float T = 0.f, Life0 = 100.f;
	int32 Side = 0;
	bool bFree = false, bBroken = false, bCrying = false;
};
