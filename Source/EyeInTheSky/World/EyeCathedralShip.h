// EYE IN THE SKY - nave-cattedrale della flotta di Dio.
// Mega-struttura gotica generata da un seed: navata, torri, guglie dorate,
// vetrate luminose. E' anche la portaerei dei Cherubini:
//  - se ti avvicini (LaunchRange) apre l'hangar a prua e lancia ondate;
//  - la cattedrale piu' vicina ti manda pattuglie mentre voli nello spazio,
//    cosi' non si vola mai a vuoto. Al Discount Spaziale non ti seguono.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeCathedralShip.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class AEyeEnemyFighter;

UCLASS()
class EYEINTHESKY_API AEyeCathedralShip : public AActor
{
	GENERATED_BODY()

public:
	AEyeCathedralShip();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Eye|Cathedral")
	int32 Seed = 7;

	/** Lato di un "modulo" della cattedrale, in unita' Unreal. */
	UPROPERTY(EditAnywhere, Category = "Eye|Cathedral")
	float Unit = 4000.f;

	/** Numero di campate lungo la navata. */
	UPROPERTY(EditAnywhere, Category = "Eye|Cathedral")
	int32 Bays = 12;

	// --- Hangar dei Cherubini ---
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") float LaunchRange = 450000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") int32 WaveSize = 3;
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") float WaveCooldown = 30.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") int32 MaxFighters = 6;
	/** Pattuglie: la prima arriva dopo questi secondi di volo. */
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") float FirstPatrolDelay = 20.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fleet") float PatrolInterval = 60.f;

	/** Ripulita da Edward in questa run: spenta, non lancia piu' Cherubini. */
	bool IsPurified() const { return bPurified; }
	void Purify();

	/** Cattedrale abbastanza vicina da abbordarla (non gia' ripulita), se c'e'. */
	static AEyeCathedralShip* FindBoardable(const UWorld* World, const FVector& Location);

protected:
	void Build();
	void SendPatrol(class AEyeShip* Ship);

	TArray<TWeakObjectPtr<AEyeEnemyFighter>> Fighters;
	float Clock = 0.f;
	float NextWave = 0.f;
	float NextPatrol = 0.f;
	int32 PatrolsSent = 0;
	bool bPurified = false;

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Stone;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Gold;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Windows;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Engines;
};
