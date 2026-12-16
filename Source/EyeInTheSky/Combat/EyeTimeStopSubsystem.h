// EYE IN THE SKY - Fermo Tempo a livello di mondo.
// Congela pawn, IA e proiettili mettendo CustomTimeDilation a 0.
// Il corpo che il giocatore sta usando resta libero.
// Anche cio' che nasce durante il Fermo Tempo (es. i tuoi proiettili) resta
// sospeso a mezz'aria e riparte quando il tempo riprende.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EyeTimeStopSubsystem.generated.h"

UCLASS()
class EYEINTHESKY_API UEyeTimeStopSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	/** Ferma (o riavvia) il tempo. Chiamarlo di nuovo con un altro Exempt lo aggiorna. */
	void SetTimeStopped(bool bStop, AActor* Exempt);

	bool IsTimeStopped() const { return bStopped; }

private:
	static bool ShouldFreeze(const AActor* Actor);
	void Freeze(AActor* Actor);
	void UnfreezeAll();
	void HandleActorSpawned(AActor* Actor);

	bool bStopped = false;
	TWeakObjectPtr<AActor> ExemptActor;
	TArray<TWeakObjectPtr<AActor>> Frozen;
	FDelegateHandle SpawnHandle;
};
