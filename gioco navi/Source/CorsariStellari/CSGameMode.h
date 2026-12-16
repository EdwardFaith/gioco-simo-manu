#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CSGameMode.generated.h"

class ACSPlanet;
class ACSAsteroid;
class ACSFragment;
class ACSShip;
class ACSPirateShip;
class ACSPlayerShip;
class ACSBoarder;
class ACSCrewman;

UENUM()
enum class ECSPhase : uint8
{
	Playing,
	Won,
	Lost
};

// Regole della partita: costruisce il sistema stellare, conta punti e frammenti,
// fa comparire i pirati e decide vittoria/sconfitta.
UCLASS()
class CORSARISTELLARI_API ACSGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACSGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	UPROPERTY()
	TArray<TObjectPtr<ACSPlanet>> Planets;

	UPROPERTY()
	TArray<TObjectPtr<ACSAsteroid>> Asteroids;

	UPROPERTY()
	TArray<TObjectPtr<ACSFragment>> Fragments;

	UPROPERTY()
	TArray<TObjectPtr<ACSPirateShip>> Pirates;

	UPROPERTY()
	TObjectPtr<ACSPlanet> TreasurePlanet;

	UPROPERTY()
	TObjectPtr<ACSPlanet> Sun;

	UPROPERTY()
	TObjectPtr<ACSPlayerShip> PlayerShip;

	// Arrembaggio in corso.
	UPROPERTY()
	TObjectPtr<ACSBoarder> Boarder;

	UPROPERTY()
	TObjectPtr<ACSPirateShip> BoardedShip;

	UPROPERTY()
	TArray<TObjectPtr<ACSCrewman>> Crew;   // pirati a piedi di entrambe le squadre

	bool bShowInventory = false;
	float BoardingCooldown = 0.f;
	FString LootReport;
	float LootReportTime = 0.f;
	FString EndReason;

	bool IsBoarding() const;
	ACSPirateShip* FindBoardTarget() const;
	void StartBoarding(ACSPirateShip* Target);
	void EndBoarding();
	int32 CountCrew(int32 InTeam) const;
	void OnCrewmanDied(ACSCrewman* Crewman);
	void OnBoarderDied();

	ECSPhase Phase = ECSPhase::Playing;
	int32 FragmentsFound = 0;
	int32 FragmentsTotal = 5;
	int32 Score = 0;
	int32 PiratesSunk = 0;
	float PlayTime = 0.f;
	float EndTime = 0.f;

	FString Message;
	float MessageTime = 0.f;

	FVector GetGravityAt(const FVector& Loc) const;
	void ShowMessage(const FString& InMessage, float Duration = 4.f);
	void OnFragmentCollected(ACSFragment* Fragment);
	void OnShipDestroyed(ACSShip* Ship);
	ACSPlayerShip* GetPlayerShip() const;
	bool GetObjective(FVector& OutLocation, FString& OutLabel) const;

	static constexpr float WorldRadius = 60000.f;

private:
	void BuildUniverse();
	ACSPirateShip* SpawnPirate(const FVector& Loc, bool bFlagship = false);
	void SpawnTreasurePlanet();
	bool IsFree(const FVector& Loc, float Clearance) const;

	FRandomStream Rng;
	float RespawnTimer = 8.f;
};
