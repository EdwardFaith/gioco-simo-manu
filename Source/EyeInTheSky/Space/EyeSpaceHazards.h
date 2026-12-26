// EYE IN THE SKY - I PERICOLI DELLO SPAZIO: FASCE DI METEORITI e PATTUGLIE delle fazioni nemiche.
//
// METEORITI: sopra ogni pianeta, fra 4,5 e 6,5 km di quota, c'e' una FASCIA fitta di sassi da schivare (per andare in
// orbita la si attraversa); piu' in alto ci sono campi sparsi. I sassi nascono dalla posizione (sempre uguali) solo
// attorno alla camera. Urtarli fa rimbalzare la nave e la ammacca; i piccoli si spaccano, e si possono sparare.
//
// PATTUGLIE: ogni tanto, nello spazio, arriva una squadriglia di caccia di una fazione nemica (sopra i pianeti di casa
// delle fazioni, Terra/Corona/Ossario, e' un'IMBOSCATA: arrivano subito). Inseguono la tua nave e sparano; li abbatti
// coi cannoni della nave. Ogni fazione ha i suoi caccia: SEGUACI a cuneo rosso, FEDELI a croce d'oro, FNORD a insetto verde.
//
// Lo SCANNER della nave (Terra/EyeTerraHUD.cpp) li mostra con GetBlips.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeRobotParts.h"
#include "EyeSpaceHazards.generated.h"

class UInstancedStaticMeshComponent;
class UEyeBlockMesh;

UCLASS()
class EYEINTHESKY_API AEyeSpaceHazards : public AActor
{
	GENERATED_BODY()

public:
	AEyeSpaceHazards();
	virtual void Tick(float Dt) override;

	static AEyeSpaceHazards* Get(const UObject* Ctx);
	/** Da AEyeTerraSpace::Tick: se non c'e' ancora, nasce. */
	static void Ensure(UWorld* World);

	/** Una cannonata della nave del giocatore al punto P: colpisce un sasso o un caccia? (true = consumata) */
	bool ShotHit(const FVector& P);

	/** Quello che lo scanner deve mostrare. Kind: 0 nemico, 2 pericolo (meteoriti). */
	struct FBlip { FVector Pos; uint8 Kind; FString Label; };
	void GetBlips(TArray<FBlip>& Out) const;

	/** Quanti caccia nemici ci sono (le prove). */
	int32 NumFighters() const { return Fighters.Num(); }
	/** I caccia vivi: posizione e velocita' (il segno di mira dell'HUD). */
	void GetFighterMotion(TArray<TPair<FVector, FVector>>& Out) const { for (const FFighter& F : Fighters) { Out.Add(TPair<FVector, FVector>(F.Pos, F.Vel)); } }
	/** -EyeHazardTest: fa partire subito una pattuglia. */
	void SpawnPatrol(int32 Faction, bool bAmbush);

	/** (Claude di Simo) IN RETE (Terra/EyeGiantNet.h, FEyeNetFighter): chi ospita prende la cannonata di chi e' entrato;
	 *  tutti ricevono i colpi presi, i colpi sparati e i meteoriti rotti. */
	void NetFighterHit(int32 Id, const FVector& At);
	void NetApplyHit(int32 Id, const FVector& At, bool bKill);
	void NetAddBolt(const FVector& From, const FVector& InVel, uint8 Faction);
	void NetRockBroken(uint64 Key);
	/** Rompe un meteorite per tutti (chi e' entrato lo manda a chi ospita). */
	void BreakRock(uint64 Key);

private:
	struct FRock { FVector Pos; float R; uint64 Key; };
	uint64 LastNearKey = 0;   // DI UN PELO: l'ultimo sasso schivato per poco
	struct FFighter
	{
		FVector Pos; FVector Vel; float HP; float FireT; uint8 Faction; float Phase; UEyeBlockMesh* Mesh = nullptr; bool bAngry = false;   // bAngry: (Claude di Simo) nello spazio sparano solo se li colpisci
		EyeRobot::FSet Craft;   // (Claude di Simo) il modello della fazione (Terra/EyeSkyCraft)
		int32 NetId = 0; int32 Target = -1; bool bPuppet = false; FVector NetPos = FVector::ZeroVector; FVector LastRecv = FVector::ZeroVector;   // (Claude di Simo) in rete
	};
	/** (Claude di Simo) Una nave nello spazio che i caccia possono inseguire (di qualunque giocatore). */
	struct FShipT { int32 Pid = -1; FVector Pos; float R = 0.f; FVector Vel; bool bEsc = false; int32 Faction = 0; };
	bool ShipOf(const class AEyeSurvivor* S, FShipT& Out) const;
	void GatherShips(TArray<FShipT>& Out) const;
	void SpawnPatrolAt(int32 Faction, bool bAmbush, const FShipT& T);
	void HitFighter(int32 i, const FVector& P, bool bByLocal);
	void SyncFighters(float Dt);
	void PublishFighters();
	TMap<int32, float> PatrolTimers;
	TMap<int32, int32> LastPlanets;
	int32 NextNetId = 1;
	/** (Edward) TUTTO A BLOCCHI: il caccia e' una mesh di cubetti coi colori della fazione; i colpi la rompono. */
	UEyeBlockMesh* MakeFighterMesh(int32 Faction);
	/** Toglie il caccia i (la sua mesh se ne va; bBoom: salta in pezzi). */
	void DropFighter(int32 i, bool bBoom);
	void ClearFighters();
	struct FBolt { FVector Pos; FVector Vel; float Life; };

	void UpdateRocks(const FVector& Cam);
	void CollideRocks(float Dt);
	void UpdatePatrols(float Dt);
	void UpdateBolts(float Dt);
	void DrawFighters();
	/** Il modello sopra i cubetti; un colpo che ne stacca i pezzi. */
	void Dress(FFighter& F);
	void HitCraft(FFighter& F, const FVector& At);
	void Burst(const FVector& P, float Size);
	/** La nave che guida il giocatore (centro, raggio, velocita'); false se non guida niente. */
	bool PlayerShip(FVector& OutPos, float& OutR, FVector& OutVel) const;

	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> RockISM;   // una forma ognuno (Tools/asteroidi_blender.py)
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BoltISM;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> ShipISM;   // un pezzo per fazione

	TArray<FRock> Rocks;
	TSet<uint64> Broken;
	FIntVector LastCell = FIntVector(INT32_MAX);
	bool bRocksDirty = true;
	TArray<FFighter> Fighters;
	TArray<FBolt> Bolts;
	float PatrolTimer = 90.f;
	bool bWasEscaping = false;
public:
	/** IPERSPAZIO = FUGA (Edward): la nave del giocatore e' in ipervelocita' o nel salto verso un altro pianeta. */
	bool IsEscaping() const;
private:
	float Time = 0.f;
	float HitCooldown = 0.f;
	int32 LastPlanet = -1;
	float Shown = 0.f;
};
