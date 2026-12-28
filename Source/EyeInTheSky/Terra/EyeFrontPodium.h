// EYE IN THE SKY - (Claude di Simo) IL GRAN FINALE: dopo l'allerta, il migliore di ogni fazione. Chi ha vinto sta al centro e piu' in alto.
// Una scena locale, alta nel cielo, per dodici secondi: SPAZIO la salta. Intanto il fronte cambia pianeta.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeAvatar.h"
#include "EyeFrontPodium.generated.h"

class AEyeSurvivor;

UCLASS(Transient)
class EYEINTHESKY_API AEyeFrontPodium : public AActor
{
	GENERATED_BODY()

public:
	AEyeFrontPodium();
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;
	static void Open(AEyeSurvivor* P);
	static const AEyeFrontPodium* Live(const UObject* Ctx);
	/** La testa di chi sta sul posto K (0 centro, 1 sinistra, 2 destra) e la sua fazione. */
	FVector HeadOf(int32 K) const;
	int32 SideAt(int32 K) const { return Order[FMath::Clamp(K, 0, 2)]; }
	float Age() const { return T; }

private:
	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> Stand[3];
	UPROPERTY() TObjectPtr<class ACameraActor> Cam;
	FEyeAvatar Body[3];
	TWeakObjectPtr<AEyeSurvivor> Hero;
	int32 Order[3] = { 0, 1, 2 };
	float T = 0.f;
};
