// EYE IN THE SKY - regista dello scontro (stile Hotline Miami: ripulisci il piano).
// Si piazza in una mappa qualunque (es. l'Ospedale). Appena la navmesh e' pronta
// sparge i nemici in punti raggiungibili, lontani dal giocatore e tra loro.
// Cosi' un livello preso da un pacchetto diventa giocabile senza piazzare nemici a mano.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeEncounterDirector.generated.h"

class AEyeCharacter;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class EYEINTHESKY_API AEyeEncounterDirector : public AActor
{
	GENERATED_BODY()

public:
	AEyeEncounterDirector();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") int32 EnemyCount = 14;
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") float SearchRadius = 6000.f;
	/** Nessun nemico nasce piu' vicino di cosi' al giocatore (niente morti a sorpresa). */
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") float MinDistanceFromPlayer = 1800.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") float MinDistanceBetweenEnemies = 500.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") TSubclassOf<AEyeCharacter> EnemyClass;
	/** Porta il giocatore all'estremita' dell'edificio (lungo EntranceDirection): l'"ingresso". */
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") bool bMovePlayerToEntrance = true;
	UPROPERTY(EditAnywhere, Category = "Eye|Encounter") FVector EntranceDirection = FVector(-1.f, 0.f, 0.f);

	/** true finche' i nemici non sono ancora stati creati (l'HUD non dichiara vittoria). */
	static bool IsPending(const UWorld* World);

	/** Il regista della mappa, se c'e'. */
	static AEyeEncounterDirector* Find(const UWorld* World);

	/** Dove e' entrato il giocatore: da li' si torna alla nave. */
	bool HasEntrance() const { return bHasEntrance; }
	FVector GetEntrance() const { return EntranceLocation; }

	/** Piano ripulito: accende il faro al neon sull'ingresso. */
	void ShowExitBeacon();

protected:
	void TrySpawn();

	FTimerHandle RetryTimer;
	int32 Attempts = 0;
	int32 StableChecks = 0;
	bool bSpawned = false;
	bool bHasEntrance = false;
	FVector EntranceLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Beacon;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UPointLightComponent> BeaconLight;
};
