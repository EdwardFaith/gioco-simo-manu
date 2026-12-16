// EYE IN THE SKY - pianeta procedurale GIGANTE (decine di km di raggio).
//
// Il terreno e' una "cubo-sfera": 6 facce, ognuna un quadtree di pezzi (chunk)
// da 32x32 quadrati. Vicino alla camera i pezzi si dividono fino a ~3 m tra un
// vertice e l'altro; lontano restano grossi. I pezzi si calcolano su thread di
// lavoro (rumore) e diventano ProceduralMesh sul game thread.
//
// La collisione NON sta sui pezzi visibili: ci sono "tessere" invisibili al
// massimo dettaglio attorno a ogni personaggio e alla nave (cosi' anche un
// Apostolo lontano non cade nel vuoto). Rete di sicurezza: chi finisce sotto
// la superficie viene rimesso sopra.
//
// Sassi e cristalli nascono a celle attorno alla camera (deterministici: stesso
// posto = stessi sassi). Da vicino il cielo e' una SkyAtmosphere vera, colorata
// per pianeta; da lontano un alone.
//
// Stesso Seed = stesso pianeta. La forma (rumore) sta in FEyePlanetShape,
// copiabile e usabile da qualunque thread.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tasks/Task.h"
#include "EyePlanet.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class USkyAtmosphereComponent;
class UMaterialInterface;

/** Forma del pianeta: rumore e colori. Nessun UObject: si copia sui thread. */
struct FEyePlanetShape
{
	double Radius = 3000000.0;
	float MountainHeight = 0.05f;
	float SeaLevel = -0.05f;
	/** Colline locali: ampiezza in uu e lunghezza d'onda base in uu. */
	float DetailAmplitude = 12000.f;
	float DetailWavelength = 300000.f;
	int32 Palette = 0;
	FVector NoiseOffset = FVector::ZeroVector;
	FVector DetailOffset = FVector::ZeroVector;

	/** Rumore "continentale" in [-1,1] circa: mari, pianure, catene montuose. */
	float Continental(const FVector& UnitDir) const;
	/** Raggio della superficie in quella direzione (uu dal centro). OutH = valore continentale, OutDetail = colline [-1,1]. */
	double SurfaceRadius(const FVector& UnitDir, float* OutH = nullptr, float* OutDetail = nullptr) const;
	FLinearColor BiomeColor(float H, float Slope, float Detail) const;
	FLinearColor CrystalColor() const;
	FLinearColor RockColor() const;
	FLinearColor SkyColor() const;
};

/** Un pezzo di terreno (visibile o tessera di collisione). */
struct FEyeTerrainChunk
{
	TObjectPtr<UProceduralMeshComponent> Mesh = nullptr;
	UE::Tasks::TTask<TSharedPtr<struct FEyeChunkMeshData>> Task;
	bool bPending = false;
	bool bReady = false;
	double LastWanted = 0.0;
};

/** Cella di oggetti sparsi (sassi, cristalli). */
struct FEyePropCell
{
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Crystals = nullptr;
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Rocks = nullptr;
	double LastWanted = 0.0;
};

UCLASS()
class EYEINTHESKY_API AEyePlanet : public AActor
{
	GENERATED_BODY()

public:
	AEyePlanet();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Eye|Planet")
	FString PlanetName = TEXT("Pianeta senza nome");

	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	int32 Seed = 1;

	/** Raggio al livello del mare, in unita' Unreal (100 = 1 m; 3.000.000 = 30 km). */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	float Radius = 3000000.f;

	/** 0 Parvax (terrestre), 1 Giardino (viola), 2 Placidus (deserto rosso), 3 Capsula (ghiaccio). */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet", meta = (ClampMin = 0, ClampMax = 3))
	int32 Palette = 0;

	/** Altezza massima delle montagne, in frazione del raggio. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	float MountainHeight = 0.04f;

	/** Sotto questo valore di rumore c'e' il mare (-1 = niente mare). */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	float SeaLevel = -0.05f;

	/** Colline locali (uu): rendono il terreno vario anche da vicino. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	float HillHeight = 12000.f;

	/** Atmosfera vera (km di spessore). 0 = niente cielo. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet")
	float AtmosphereKm = 10.f;

	/** Dettaglio: un pezzo si divide se la camera e' piu' vicina di (lato * SplitFactor). */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet|LOD")
	float SplitFactor = 1.6f;

	/** Pezzi calcolati in parallelo al massimo. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet|LOD")
	int32 MaxTasksInFlight = 24;

	/** Oggetti per cella (una cella ~ 700 m). */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet|Contenuto")
	int32 CrystalsPerCell = 5;

	UPROPERTY(EditAnywhere, Category = "Eye|Planet|Contenuto")
	int32 RocksPerCell = 14;

	/** Sagome nere con la testa a margherita, condannate a ballare. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet|Contenuto")
	int32 DancerCount = 8;

	/** Apostoli di guardia vicino ai ballerini. */
	UPROPERTY(EditAnywhere, Category = "Eye|Planet|Contenuto")
	int32 GuardCount = 0;

	float GetGravityRange() const { return Radius * 1.6f; }

	/** Direzione "su" in un punto del mondo (dal centro verso fuori). */
	FVector GetUp(const FVector& WorldLocation) const;

	/** Punto della superficie nella direzione data (direzione nel mondo). */
	FVector GetSurfacePoint(const FVector& WorldDirection) const;

	/** Altezza sopra la superficie (puo' essere negativa). */
	float GetAltitude(const FVector& WorldLocation) const;

	/** Il villaggio dei ballerini (punto d'interesse sull'HUD). */
	bool HasVillage() const { return bHasVillage; }
	FVector GetVillageLocation() const { return GetSurfacePoint(VillageDir); }

	/** Pianeta la cui superficie e' piu' vicina. */
	static AEyePlanet* FindNearest(const UWorld* World, const FVector& Location, float* OutAltitude = nullptr);

	/** Statistiche per il log di debug. */
	int32 GetVisibleChunkCount() const;
	int32 GetColliderCount() const;
	int32 GetPendingCount() const;

protected:
	void MakeShape();
	void UpdateTerrain(const FVector& CameraLocal);
	void UpdateColliders(double Now);
	void UpdateProps(const FVector& CameraLocal, double Now);
	void UpdateSky(const FVector& CameraWorld);
	void KeepPawnsAboveGround();
	void SpawnInhabitants();
	void BuildEditorPreview();

	void RequestChunk(TMap<uint64, FEyeTerrainChunk>& Map, uint64 Key, bool bCollision, int32& Budget);
	void FinishChunks(TMap<uint64, FEyeTerrainChunk>& Map, bool bCollision, int32& Budget);
	void ReleaseChunk(FEyeTerrainChunk& Chunk, bool bCollision);
	UProceduralMeshComponent* AcquireMesh(bool bCollision);
	bool IsCovered(uint64 Key, const TSet<uint64>& Desired) const;

	FEyePlanetShape Shape;
	int32 MaxDepth = 10;
	FVector VillageDir = FVector::UpVector;
	bool bHasVillage = false;

	TMap<uint64, FEyeTerrainChunk> Chunks;
	TMap<uint64, FEyeTerrainChunk> Colliders;
	TMap<uint64, FEyePropCell> PropCells;
	TSet<uint64> DesiredLeaves;
	double NextLodUpdate = 0.0;
	double NextColliderUpdate = 0.0;
	FVector LastLodCamera = FVector(1e30);

	/** Tutti i componenti creati a runtime (per il GC) e quelli liberi da riusare. */
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> RuntimeComponents;
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> FreeMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> FreeColliders;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SurfaceMaterial;

	/** Anteprima leggera nell'editor (a runtime resta vuota). */
	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<UProceduralMeshComponent> Surface;

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<UStaticMeshComponent> Atmosphere;

	UPROPERTY(VisibleAnywhere, Category = "Eye")
	TObjectPtr<USkyAtmosphereComponent> Sky;
};
