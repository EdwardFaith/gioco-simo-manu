// EYE IN THE SKY - TERRA: LA GUERRA DELLE FAZIONI, TIPO PLANETSIDE 2 (Claude di Edward).
//
// Su ogni pianeta ci sono le BASI DA CONQUISTARE (EyeTerra::EPlace::WarBase, una per cella della griglia da
// WarCell voxel, collegate alle vicine): mura, bunker, pennone. Ogni pianeta e' diviso fra le tre fazioni.
// Vicino ai giocatori la guerra e' viva:
//  - ogni base ha la sua GUARNIGIONE della fazione che la tiene;
//  - dalle basi vicine di un'altra fazione partono le LEGIONI: colonne di soldati con i carri armati, che
//    marciano verso la bandiera;
//  - CONQUISTA: vicino alla bandiera conta chi ha piu' gente (soldati e giocatori); se sono di piu' gli
//    attaccanti la barra si riempie e la base passa a loro. La bandiera scende mentre la conquistano.
// GUERRA CONDIVISA: decide chi ospita; lo stato delle basi cambiate viaggia in AEyeNetState::War, cosi' i due
// giocatori vedono le stesse bandiere, gli stessi soldati e la stessa base che cambia di mano. Ognuno ha il suo
// AEyeWar (non replicato): sul server comanda, su tutti fa le bandiere, i messaggi e lo schermo.
// Il mondo a blocchi esiste solo attorno a chi gioca (circa 190 m): li' la guerra e' simulata, piu' in la' no
// (le legioni partono dal bordo del mondo caricato, sulla strada verso la base).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "EyeWar.generated.h"

class AEyeTerraEnemy;
class AEyeTerraDirector;
class AEyeSurvivor;
class AEyeVehicle;
class UStaticMeshComponent;
struct FEyeNetWarBase;

/** Quello che lo schermo mostra della base vicina. */
struct FEyeWarHud
{
	FString Name;
	int32 Owner = 0;
	int32 Capper = -1;
	float Progress = 0.f;
	int32 Count[3] = { 0, 0, 0 };
	float Dist = 0.f;
};

UCLASS()
class EYEINTHESKY_API AEyeWar : public AActor
{
	GENERATED_BODY()

public:
	AEyeWar();
	virtual void Tick(float DeltaSeconds) override;

	/** Dal regista, su tutti i computer: crea la guerra la prima volta e la fa andare. */
	static void UpdateAll(AEyeTerraDirector* D, AEyeSurvivor* LocalPlayer, float Dt);
	static AEyeWar* Get(const UObject* Ctx);

	/** Chi tiene la base adesso (lo stato condiviso, se c'e'; se no quello di partenza). */
	int32 OwnerOf(const EyeTerra::FPlace& B) const;
	/** La base piu' vicina a questo punto entro MaxDist (uu); falso se non ce n'e'. */
	bool NearestBase(const FVector& At, float MaxDist, EyeTerra::FPlace& Out) const;
	/** Per lo schermo: la base vicina al giocatore (entro 6000 uu). */
	bool GetHud(const FVector& At, FEyeWarHud& Out) const;
	/** Le basi entro Radius uu (per la mappa). */
	void BasesNear(const FVector& At, float Radius, TArray<EyeTerra::FPlace>& Out) const;
	/** Il punto (mondo) in cima al pennone. */
	static FVector FlagTop(const EyeTerra::FPlace& B);
	/** Il centro della base, al livello del piazzale (mondo). */
	static FVector BaseFeet(const EyeTerra::FPlace& B);

	// --- per le prove (-EyeWarBaseTest) ---
	/** Sul server: fa partire subito una legione contro la base piu' vicina. Ritorna i soldati messi. */
	int32 DebugLaunchLegion(const FVector& Near);
	int32 DebugActiveBases() const { return Runs.Num(); }

private:
	struct FBaseRun
	{
		EyeTerra::FPlace Base;
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Garrison;
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Legion;
		TArray<TWeakObjectPtr<AEyeVehicle>> Tanks;
		int32 LegionFaction = -1;
		float NextLegion = 0.f;
		float NextGarrison = 0.f;
		float CapTimer = 0.f;
		float Idle = 0.f;
	};

	// --- server ---
	void ServerTick(float Dt);
	void FindActive(TArray<EyeTerra::FPlace>& Out) const;
	void SpawnGarrison(FBaseRun& R, int32 Count);
	int32 LaunchLegion(FBaseRun& R, bool bForce);
	void UpdateCapture(FBaseRun& R);
	FEyeNetWarBase* StateFor(const EyeTerra::FPlace& B, bool bCreate);
	const FEyeNetWarBase* FindState(const FIntPoint& Cell) const;
	int32 CountAlive(const TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L) const;
	int32 WarSoldiers() const;

	// --- tutti ---
	void UpdateFlags(float Dt, AEyeSurvivor* Me);
	void UpdateNews(AEyeSurvivor* Me);

	TMap<FIntPoint, FBaseRun> Runs;
	TMap<FIntPoint, UStaticMeshComponent*> Flags;
	TMap<FIntPoint, int32> LastOwner;
	float Time = 0.f;
	float ScanTimer = 0.f;
	float FlagTimer = 0.f;
	float NewsTimer = 0.f;
	bool bNewsPrimed = false;
};
