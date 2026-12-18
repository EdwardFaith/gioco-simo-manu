// EYE IN THE SKY - TERRA: LE NAVI DA GUERRA CHE SI ABBORDANO (cielo e mare).
//
// Le corazzate e le navi del cielo (EyeSkyWar) e del mare (EyeSeaWar) sono lontane e fatte solo di cubetti da
// vedere e da bucare. Queste invece sono fatte di BLOCCHI VERI come la nave-casa e le navi pirata: ci si
// cammina sopra e DENTRO (la "cornice" dei voxel, AEyeVoxelWorld::BeginShipFrame, via AEyeTerraSpace::FindDeck).
//
//  - INCROCIATORE DEL CIELO: sta sospeso a 70 m sopra il suolo, ti si mette di fianco e bombarda (l'artiglieria
//    di EyeSkyWar: fischio e poi la terra salta). Motori accesi a poppa.
//  - NAVE DA GUERRA DEL MARE: galleggia sul mare delle corazzate, va avanti e indietro e cannoneggia la riva.
//
// DENTRO (uguale per tutte e due): stiva e sala macchine in basso, il ponte di mezzo con le stanze (alloggi,
// mensa, armeria, infermeria, deposito) divise da paratie con le porte e un corridoio, le scale fra un piano e
// l'altro, il ponte di coperta con le torrette, il castello con la plancia del capitano in alto.
// EQUIPAGGIO: marinai/soldati della fazione su ogni piano (e il capitano in plancia). Ti vedono se sei sul loro
// piano e non c'e' una parete in mezzo; sul ponte sparano anche a chi si avvicina da fuori.
//
// I colpi fanno buchi veri (fucili, razzi, granate, poteri, cannoni della nave-casa). A vita zero e' IN AVARIA:
// si ferma e fuma. F vicino (fino a 60 m, o 150 m in avaria): ARREMBAGGIO, il rampino ti porta sul ponte.
// Uccisi tutti: NAVE CONQUISTATA e bottino. F vicino al rampino (a poppa del ponte) per tornare da dove sei
// venuto. Troppi colpi: precipita (cielo) o affonda (mare).
//
// In rete ogni computer ha le sue (come le battaglie del cielo e del mare).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeWarVessel.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;
class UPointLightComponent;
class AEyeVesselCrew;
class AEyeSurvivor;

UENUM()
enum class EEyeVesselKind : uint8 { Sky, Sea };

UCLASS()
class EYEINTHESKY_API AEyeWarVessel : public AActor
{
	GENERATED_BODY()

public:
	AEyeWarVessel();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// --- le misure (in blocchi da 50 cm). Ogni piano: pavimento a quella quota, 4 blocchi d'aria sopra ---
	static constexpr int32 FloorLow = 2;     // stiva e sala macchine
	static constexpr int32 FloorMid = 7;     // il ponte di mezzo: le stanze
	static constexpr int32 DeckZ = 12;       // il ponte di coperta
	static constexpr int32 FloorBridge = 18; // la plancia, nel castello

	/** Una nave nuova. DeckCenter: il centro del ponte di coperta (mondo). Dir: prua verso +X (1) o -X (-1). */
	static AEyeWarVessel* SpawnVessel(UWorld* World, EEyeVesselKind Kind, const FVector& DeckCenter, int32 Dir, int32 Faction, int32 Seed);
	/** Chiamato da AEyeSkyWar::Tick: fa arrivare e sparire le navi attorno al giocatore. */
	static void TickFleet(const UObject* Ctx, float Dt, const FVector& PlayerPos);

	// --- la cornice per camminarci (stesse regole delle navi pirata: mondo = cella * 50 + Offset) ---
	const TMap<FIntVector, uint8>& GetCells() const { return Cells; }
	FVector GetFrameOffset() const { return Offset; }
	bool ContainsFeet(const FVector& Feet) const;
	/** Tutte le navi: i piedi sono su (o dentro) una di loro? */
	static bool FindDeck(const UObject* Ctx, const FVector& Feet, FVector& OutOffset, const TMap<FIntVector, uint8>*& OutCells);

	// --- coordinate della nave: x 0 poppa .. Len prua, y 0 .. Wid, z dal fondo ---
	FVector ToShip(const FVector& World) const;
	FVector ToWorld(const FVector& Ship) const;
	bool IsSolidAt(int32 X, int32 Y, int32 Z) const;
	/** Su quel piano (Floor = quota del pavimento) ci si sta in piedi? */
	bool IsWalkable(float X, float Y, int32 Floor) const;
	/** Fra due punti dello stesso piano non c'e' una parete (gli occhi a Floor + 3)? */
	bool ClearLine(const FVector2D& A, const FVector2D& B, int32 Floor) const;
	/** Su che piano sono dei piedi (mondo)? -1: fuori. */
	int32 FloorOf(const FVector& Feet) const;
	FVector GetCenter() const;
	int32 GetLen() const { return Len; }
	int32 GetWid() const { return Wid; }
	int32 GetFaction() const { return Faction; }
	EEyeVesselKind GetKind() const { return Kind; }

	// --- i colpi ---
	bool HitsHull(const FVector& P) const;
	float GetBoundRadius() const { return Len * 0.5f * 50.f + 600.f; }
	void TakeHit(const FVector& P, float Damage, float Radius, AActor* By);
	static AEyeWarVessel* RayHull(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit);
	static void BlastAll(const UObject* Ctx, const FVector& At, float Radius, float Damage, AActor* By);
	bool IsDisabled() const { return bDisabled; }
	bool IsSinking() const { return bSinking; }
	bool IsCaptured() const { return bCaptured; }
	int32 CrewAlive() const;
	void OnCrewDied(AEyeVesselCrew* Who, AActor* Killer);
	/** Per le prove. */
	void DebugDisable();

private:
	void Build(int32 Seed);
	void BuildHull(FRandomStream& R);
	void BuildInterior(FRandomStream& R);
	void BuildTop(FRandomStream& R);
	void Remesh();
	void SpawnCrew();
	FIntVector ShipToCell(int32 X, int32 Y, int32 Z) const;
	void Put(int32 X, int32 Y, int32 Z, uint8 B);
	bool InHull(int32 X, int32 Y, int32 Z) const;
	void UpdateMove(float Dt, AEyeSurvivor* P);
	void UpdateGuns(float Dt, AEyeSurvivor* P);
	void UpdateBoarding(AEyeSurvivor* P);
	void Disable();
	void Sink();
	void GiveLoot(AEyeSurvivor* To);
	FVector BoardSpot() const;

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
	UPROPERTY() TArray<TObjectPtr<AEyeVesselCrew>> Crew;

	EEyeVesselKind Kind = EEyeVesselKind::Sky;
	TMap<FIntVector, uint8> Cells;
	FVector Offset = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;   // dove e' nata (il mare: ci resta vicino)
	FVector BoardFrom = FVector::ZeroVector;
	int32 Len = 84;
	int32 Wid = 20;
	int32 Dir = 1;
	int32 Faction = 0;
	float Health = 220.f;
	float MaxHealth = 220.f;
	float Time = 0.f;
	float NextSalvo = 6.f;
	float RemeshTimer = 0.f;
	float FxTimer = 0.f;
	float SinkTime = 0.f;
	float LeftTime = 0.f;
	float PatrolPhase = 0.f;
	TArray<FVector> GunSpots;   // in coordinate della nave: le bocche delle torrette
	bool bDisabled = false;
	bool bSinking = false;
	bool bCaptured = false;
	bool bDirty = false;
	bool bBoardedOnce = false;
	bool bCrashed = false;
};

/** Un marinaio / soldato della nave: cammina sul suo piano, ti spara se ti vede. */
UCLASS()
class EYEINTHESKY_API AEyeVesselCrew : public AActor
{
	GENERATED_BODY()

public:
	AEyeVesselCrew();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	void Init(AEyeWarVessel* InShip, const FVector2D& InPos, int32 InFloor, bool bInCaptain);
	bool IsDead() const { return bDead; }
	void Kill(AActor* By);

private:
	UStaticMeshComponent* Part(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em = 0.f);
	void Shoot(AEyeSurvivor* P);

	UPROPERTY() TObjectPtr<UBoxComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Visual;

	TWeakObjectPtr<AEyeWarVessel> Ship;
	FVector2D Pos = FVector2D::ZeroVector;
	FVector2D WanderTo = FVector2D::ZeroVector;
	int32 Floor = 0;
	float Yaw = 0.f;
	float Health = 70.f;
	float NextShot = 2.f;
	float Time = 0.f;
	float DeadTime = 0.f;
	float WanderTimer = 0.f;
	float SeenTime = 0.f;
	bool bDead = false;
	bool bCaptain = false;
};
