// EYE IN THE SKY - TERRA: FASE F, GLI ESERCITI E LE BATTAGLIE CAMPALI.
//
// Sulla mappa ci sono i FRONTI DI TRINCEA (EyeTerra::EPlace::Front, scavati dal generatore: due trincee a
// zig-zag una davanti all'altra, i reticolati, i crateri, i fortini). Quando ti avvicini il fronte si accende
// (AEyeFront): ogni lato ha il suo esercito (una fazione, o gli UOMINI TESCHIO) che tiene la sua trincea,
// spara oltre i sacchetti e ogni tanto va all'ASSALTO attraverso la terra di nessuno. Arrivano rinforzi a
// ondate dai camminamenti, l'artiglieria fischia e fa saltare i blocchi. Se ti allontani il fronte si spegne.
// Solo locale (come i giganti): ognuno vede la sua battaglia.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "EyeArmy.generated.h"

class AEyeTerraEnemy;
class AEyeTerraDirector;
class AEyeSurvivor;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeFront : public AActor
{
	GENERATED_BODY()

public:
	AEyeFront();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Dal regista: accende i fronti vicini al giocatore, spegne quelli lontani. */
	static void UpdateAll(AEyeTerraDirector* D, AEyeSurvivor* Player, float Dt);
	/** Il fronte acceso piu' vicino (per le prove e la mappa). */
	static AEyeFront* Nearest(const UObject* Ctx, const FVector& From);

	void Setup(const EyeTerra::FPlace& P, int32 PlayerFaction);
	/** (Claude di Simo) IN RETE: chi e' entrato accende la copia del fronte di chi ospita (eserciti dati, nessun soldato suo). */
	void SetupCopy(const EyeTerra::FPlace& P, int32 PlayerFaction, int32 A0, int32 A1);
	bool IsNetCopy() const { return bNetCopy; }
	const EyeTerra::FPlace& GetPlace() const { return Place; }
	/** L'esercito del lato: 0..2 una fazione (EyeFaction), 3 gli uomini teschio. */
	int32 GetArmy(int32 Side) const { return Army[Side]; }
	FString GetArmyName(int32 Side) const;
	FLinearColor GetArmyColor(int32 Side) const;
	int32 CountAlive(int32 Side) const;
	int32 GetKills(int32 Side) const { return Kills[Side]; }
	/** Il lato che sta andando all'assalto (-1 nessuno). */
	int32 GetAssaulting() const { return Assaulting; }
	/** Per le prove: assalto subito del lato Side. */
	void ForceAssault(int32 Side) { StartAssault(Side); }
	/** Il posto Slot sul gradino di tiro della trincea del lato Side (mondo, piedi). */
	FVector SlotPoint(int32 Side, int32 Slot) const;
	/** Il fondo di un camminamento dietro la trincea (da dove arrivano i rinforzi). */
	FVector RearPoint(int32 Side, int32 K) const;
	/** Il centro della trincea del lato (mondo, al livello del suolo). */
	FVector LineCenter(int32 Side) const;
	static constexpr int32 SlotsPerSide = 11;

private:
	static void ClientUpdate(AEyeTerraDirector* D, AEyeSurvivor* Player);
	void MakeFlags();
	bool bNetCopy = false;
	void Spawn(int32 Side, int32 Count, bool bAtSlots);
	void StartAssault(int32 Side);
	void EndAssault();
	void UpdateShells(float Dt);
	FVector VoxToWorld(float U, float V, float Z) const;
	float YawToward(int32 Side) const;

	EyeTerra::FPlace Place;
	int32 Army[2] = { 0, 3 };
	int32 MyFaction = 0;
	TArray<TWeakObjectPtr<AEyeTerraEnemy>> Units[2];
	int32 Kills[2] = { 0, 0 };
	float WaveTimer[2] = { 25.f, 30.f };
	float AssaultTimer = 40.f;
	int32 Assaulting = -1;
	float AssaultTime = 0.f;
	float ShellTimer = 6.f;
	struct FShell { FVector At; float Time; bool bWhistled; };
	TArray<FShell> Shells;
	float Life = 0.f;
	bool bAnnounced = false;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Flags;
	// i carri armati (a blocchi) di ogni esercito: dietro la trincea, avanti quando si assalta
	TArray<TWeakObjectPtr<class AEyeVehicle>> Tanks[2];
	float TankTimer[2] = { 3.f, 8.f };
	void UpdateTanks(float Dt);
	void SpawnTank(int32 Side);
	uint8 TeamOf(int32 Side) const;
	FVector TankPost(int32 Side, int32 K) const;
public:
	int32 CountTanks(int32 Side) const;
	static constexpr int32 MaxTanks = 2;
};
