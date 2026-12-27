// EYE IN THE SKY - (Claude di Simo) IL REPLAY DELLA TUA MORTE, scelto da Simo: tre secondi per capire chi ti ha colpito e da dove.
// Ogni decimo di secondo si annota dove stanno tu e chi ti sta vicino; quando muori due figure (tu e lui) rifanno gli ultimi secondi
// e la telecamera guarda da dietro le sue spalle. Tutto locale: in rete gli altri non vedono e non aspettano niente.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeAvatar.h"
#include "EyeDeathReplay.generated.h"

class AEyeSurvivor;

UCLASS(Transient)
class EYEINTHESKY_API AEyeDeathReplay : public AActor
{
	GENERATED_BODY()

public:
	AEyeDeathReplay();
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;

	/** Ogni fotogramma, solo per chi gioca qui (AEyeSurvivor::Tick): annota, parte dopo la morte, si toglie rinascendo. */
	static void Watch(AEyeSurvivor* Me, float Dt);
	/** Un colpo preso (AEyeSurvivor::TakeDamage). */
	static void Hurt(AEyeSurvivor* Me, AActor* By, const FVector& From, float Damage);
	/** Il replay che si vede adesso (nullptr: nessuno). */
	static const AEyeDeathReplay* Live(const UObject* Ctx);

	FString Who, How;
	int32 Meters = 0, Hits = 0, Hurts = 0;
	/** 0..1 */
	float GetPhase() const { return FMath::Clamp(T / Long, 0.f, 1.f); }

private:
	void Finish();
	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> Stand[2];   // 0 tu, 1 lui
	UPROPERTY() TObjectPtr<class ACameraActor> Cam;
	FEyeAvatar Body[2];
	TWeakObjectPtr<AEyeSurvivor> Hero;
	TWeakObjectPtr<AActor> Slayer;
	int32 View = -1;   // da dove si guarda (scelto una volta)
	struct FSnap { float At = 0.f; FVector Pos = FVector::ZeroVector; float Yaw = 0.f, Pitch = 0.f; };
	struct FBlow { float At = 0.f; FVector From = FVector::ZeroVector; };
	TArray<FSnap> Path[2];
	TArray<FBlow> Blows;
	float T = 0.f, Long = 3.f;
	bool bOver = false, bGhost = false;
	int32 Shown = 0;
	FVector CamAt = FVector::ZeroVector;
};
