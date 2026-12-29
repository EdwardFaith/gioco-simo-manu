// EYE IN THE SKY - TERRA: il mondo a voxel distruttibile.
//
// Colonne 32x32x256 voxel da 50 cm, generate sui thread di lavoro attorno al
// giocatore (FGenerator) e trasformate in mesh "greedy" con occlusione ai
// vertici (le fessure e gli angoli sono scuri, come in un mondo a blocchi
// vero). Tutto si rompe: i colpi scheggiano i blocchi, le esplosioni li
// scavano, quello che resta senza appoggio CADE come un blocco unico e si
// sbriciola a terra. Il sangue sporca i blocchi per sempre.
//
// Niente collisioni di Unreal: chi si muove (giocatore, nemici, schegge)
// chiede direttamente ai voxel (MoveBox, Raycast, IsSolid). Cosi' un blocco
// rotto e' subito attraversabile, senza ricalcolare nessuna collisione.
//
// Oltre il raggio dei voxel: un terreno "lontano" liscio (due anelli di
// dettaglio, fino a 7 km), le sagome dei palazzi delle citta' lontane e il
// mare tossico.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tasks/Task.h"
#include "Terra/EyeTerraGen.h"
#include "Core/EyeMesh.h"
#include "EyeVoxelWorld.generated.h"

class UEyeMesh;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;

/** 32x32x32 blocchi. (Claude di Manu) I dati sono condivisi: chi prepara le mesh su un altro thread ne tiene una copia senza copiarli
 *  davvero; chi li cambia (Edit) se li duplica solo se qualcuno li sta ancora leggendo. */
struct FEyeVoxSection
{
	typedef TSharedPtr<TArray<uint8>, ESPMode::ThreadSafe> FBlocks;
	FBlocks Data;            // nessuno = uniforme
	uint8 Uniform = 0;
	FORCEINLINE uint8 Get(int32 I) const { return Data.IsValid() ? (*Data)[I] : Uniform; }
	TArray<uint8>& Edit();
};

struct FEyeVoxMeshData
{
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
};

/** Le otto sezioni di una colonna, pronte per la scheda video. */
struct FEyeVoxColumnMesh
{
	FEyeMeshPartPtr Parts[EyeTerra::SectionsPerColumn];
};

struct FEyeVoxGenResult
{
	FEyeVoxSection Sections[EyeTerra::SectionsPerColumn];
	TArray<EyeTerra::FColumnSample> Samples; // 32x32 (per biomi e altezza)
	TArray<uint8> Roof;                      // 32x32 (vedi FEyeVoxColumn)
};

struct FEyeVoxColumn
{
	FIntPoint Key = FIntPoint::ZeroValue;
	FEyeVoxSection Sections[EyeTerra::SectionsPerColumn];
	TArray<uint8> TopZ;        // 32x32: primo voxel d'aria sopra il terreno generato
	TArray<uint8> Biome;       // 32x32
	TArray<uint8> Roof;        // (Claude di Manu) 32x32: la Z del blocco piu' alto che ripara dalla pioggia (cavi, ragnatele e ferri no)
	TSharedPtr<TSet<int32>, ESPMode::ThreadSafe> Scars;   // (Claude di Manu) i blocchi rotti (x | y<<5 | z<<10): li' niente pelle liscia, si vedono i cubi
	bool bGenerated = false;
	bool bGenPending = false;
	bool bModified = false;
	UE::Tasks::TTask<TSharedPtr<FEyeVoxGenResult>> GenTask;
	TObjectPtr<UEyeMesh> Mesh = nullptr;
	// (Claude di Manu) LA COLONNA COMPARE INTERA: un lavoro solo prepara tutte le sezioni che servono, e si mettono insieme
	bool bFine = false;        // coi rilievi (solo vicino)
	uint8 DirtyMask = 0;       // sezioni da rifare
	uint8 MeshedMask = 0;      // sezioni con mesh valida (o vuota)
	uint8 PendingMask = 0;     // sezioni in calcolo
	UE::Tasks::TTask<TSharedPtr<FEyeVoxColumnMesh>> MeshTask;
	double LastWanted = 0.0;
	bool bRenew = false;       // (Claude delle costruzioni) il mondo qui e' cambiato (RenewArea): si rifa' di nascosto e si cambia quando e' pronta, senza lasciare buchi
	bool bStale = false;       // (Claude di Simo) il mondo qui e' cambiato (RegenArea): appena e' libera si butta e si rifa'
	uint32 BaseSerial = 0;     // (Claude di Manu) com'erano le caserme quando e' partita la generazione
};

/** Un pezzo di struttura che si e' staccato e cade. */
struct FEyeFallingCluster
{
	TArray<FIntVector> Cells;  // offset dal minimo
	TArray<uint8> Types;
	FVector Origin;            // uu, angolo minimo
	FVector Vel = FVector::ZeroVector;
	FRotator Tilt = FRotator::ZeroRotator;
	FRotator TiltRate = FRotator::ZeroRotator;
	TObjectPtr<UEyeMesh> Mesh = nullptr;
	TArray<FIntVector> Bottom; // celle con il vuoto sotto
	float Age = 0.f;
	bool bGhost = false;       // (Claude di Simo) solo da vedere: e' caduto su un altro computer
};

struct FEyeMoveResult
{
	bool bGround = false;
	bool bHitWall = false;
	bool bHitCeiling = false;
	float SteppedUp = 0.f;     // uu saliti con lo scalino automatico
};

UCLASS()
class EYEINTHESKY_API AEyeVoxelWorld : public AActor
{
	GENERATED_BODY()

public:
	AEyeVoxelWorld();

	static AEyeVoxelWorld* Get(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Raggio dei voxel in colonne (16 m l'una). */
	UPROPERTY(EditAnywhere, Category = "Terra")
	int32 LoadRadius = 12;

	UPROPERTY(EditAnywhere, Category = "Terra")
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, Category = "Terra")
	int32 MaxGenTasks = 40;

	UPROPERTY(EditAnywhere, Category = "Terra")
	int32 MaxMeshTasks = 40;   // colonne

	const EyeTerra::FGenerator& GetGen() const { return Gen; }

	// --- Domande ai voxel ---
	static FORCEINLINE FIntVector ToVoxel(const FVector& P)
	{
		return FIntVector(FMath::FloorToInt(P.X / EyeTerra::VoxelSize), FMath::FloorToInt(P.Y / EyeTerra::VoxelSize), FMath::FloorToInt(P.Z / EyeTerra::VoxelSize));
	}
	static FORCEINLINE FVector VoxelCenter(const FIntVector& V)
	{
		return FVector((V.X + 0.5) * EyeTerra::VoxelSize, (V.Y + 0.5) * EyeTerra::VoxelSize, (V.Z + 0.5) * EyeTerra::VoxelSize);
	}
	/** 255 = colonna non ancora generata. */
	uint8 GetVoxel(const FIntVector& V) const;
	/** Le colonne non generate contano come piene (non ci si cade dentro). */
	FORCEINLINE bool IsSolid(const FIntVector& V) const
	{
		if (V.Z < 0) { return true; }
		if (V.Z >= EyeTerra::WorldHeight) { return false; }
		return GetVoxel(V) != 0;
	}
	bool IsGeneratedAt(const FVector& P) const;
	bool IsAreaReady(const FVector& P, int32 RadiusColumns) const;
	/** (Claude di Manu) fin dove (cm, in piano) il mondo attorno a P e' tutto disegnato: li' comincia la foschia dell'orizzonte. */
	float DrawnDistance(const FVector& P) const;
	/** Il suolo lontano (in volo, 7 km) e' acceso e pronto. */
	bool IsFarReady() const;
	/** Quota (uu) del primo vuoto sopra il terreno in quel punto, cercando dall'alto. */
	float GroundZ(const FVector& P) const;
	/** Il suolo sotto i piedi di chi sta a P: cerca in giu' da Up sopra P (non sale sui lampioni e sui tetti come GroundZ). */
	float GroundNear(const FVector& P, float Up) const;
	/** Quel punto e' dentro il mondo che si vede (blocchi caricati e disegnati attorno a questo giocatore)? */
	bool IsShownAt(const FVector& P) const;
	EyeTerra::EBiome BiomeAt(const FVector& P) const;
	EyeTerra::FColumnSample SampleAt(const FVector& P) const;

	/** Raggio contro i voxel. OutVoxel = il blocco colpito, OutNormal = faccia. */
	bool Raycast(const FVector& Start, const FVector& Dir, float MaxDist, FIntVector& OutVoxel, FVector& OutHit, FVector& OutNormal, float& OutDist) const;
	bool LineOfSight(const FVector& A, const FVector& B) const;

	/** Una scatola (piedi al centro in basso, Half = mezza larghezza x/y, Z = altezza) e' dentro un blocco? */
	bool BoxBlocked(const FVector& Feet, const FVector& Half) const;
	/** Muove la scatola con la velocita', asse per asse, con lo scalino automatico (StepUp in uu). */
	void MoveBox(FVector& Feet, FVector& Vel, const FVector& Half, float Dt, float StepUp, FEyeMoveResult& Out, double DeltaCorrectionZ = 0.0) const;

	// --- Modifiche ---
	void SetVoxel(const FIntVector& V, uint8 Type);
	/** Un colpo su un blocco. Ritorna true se si e' rotto. */
	bool HitVoxel(const FIntVector& V, int32 Damage, const FVector& HitPoint, const FVector& Normal);
	void Stain(const FIntVector& V);
	/** (Claude di Manu) I blocchi accesi di una sezione (32x32x32), a gruppi di 2 m (Terra/EyeLamps). Falso se non e' caricata. */
	bool CollectLamps(const FIntVector& Section, float (*Power)(uint8), TArray<struct FEyeLamp>& Out) const;
	/** Scava una sfera (raggio in uu). Ritorna quanti blocchi ha tolto. */
	int32 Carve(const FVector& Center, float Radius, bool bScorch = true, int32 MaxDebris = 90);
	/** Esplosione completa: scava, fiamme, fumo, suono, scossa, danno a chi e' vicino. */
	void Detonate(const FVector& Center, float Radius, float Damage, AActor* Cause);
	/** Solo la parte da vedere e sentire di un'esplosione (fuoco, suono, scossa): in rete, quelle degli altri. */
	void DetonateFX(const FVector& Center, float Radius);
	/** Un blocco cambiato da un altro giocatore (se la colonna non c'e' ancora, aspetta). */
	void ApplyRemoteVoxel(const FIntVector& V, uint8 Type);

	// --- (Claude di Manu) LE CASERME FATTE DI BLOCCHI (Terra/EyeBarracksPlan.h) ---
	/** Il segno in rete "questa caserma ora e' cosi'": BaseMark + stile (0..3) + 4 se e' rasa. */
	static constexpr uint8 BaseMark = 0xF0;
	/** Chi ospita: la caserma del punto torna intera (di quello stile) o rasa al suolo, su tutti i computer. */
	void SetBase(int32 Point, int32 Style, bool bRazed);
	/** Riscrive la caserma del punto com'e' nel suo stato (solo su questo computer). */
	void RestampBase(int32 Point);
	/** (Claude delle costruzioni) I blocchi nascosti di un cuore o di uno stampo: ci sono o no, anche sotto lo scudo. Solo su questo
	 *  computer (lo dice la vita del cuore, che e' gia' in rete). */
	void ShowHulls(const TArray<FIntVector>& Cells, bool bOn);
	/** Quanti blocchi del progetto (di quello stile) ci sono ancora, 0..1; -1 se il mondo li' non e' caricato. */
	float MeasureBase(int32 Point, int32 Style) const;
	/** Quel che resta della caserma viene giu' tutto (a pezzi, per tutti). */
	void CrumbleBase(int32 Point);
	/** Gli operai: mette al suo posto fino a Num blocchi del progetto, dal basso in alto. Quanti ne mancavano (0 = finita). */
	int32 BuildBase(int32 Point, int32 Style, int32 Num, FVector* OutAt = nullptr);
	/** Qui i blocchi non si toccano: il pavimento delle caserme (il rettangolo da conquistare) e tutto quello che sta sotto uno scudo acceso. */
	bool IsBaseLocked(const FIntVector& V) const;
	/** Le caserme toccate dall'ultima volta che qualcuno ha guardato (chi ospita rifa' il conto della loro vita). */
	TSet<int32> BaseTouched;
	/** I piedi dei giocatori: li' gli operai non mettono blocchi. */
	TArray<FVector> BuildKeepOut;
	/** In rete, su chi ospita: dove sono gli altri giocatori (il mondo resta vivo anche li'). */
	TArray<FVector> ExtraFoci;
	/** Il raggio di luce celeste: scava un cilindro lungo la linea. */
	void CarveLine(const FVector& A, const FVector& B, float Radius);
	/** Stacca dei blocchi dal mondo e ne fa una mesh sola (la nave che decolla). OutOrigin = angolo minimo. */
	UEyeMesh* DetachToMesh(const TArray<FIntVector>& Cells, FVector& OutOrigin);
	/** Una mesh da blocchi che qui non ci sono (la nave di un altro, posata dove il mondo non e' ancora caricato):
	 *  i blocchi in arrivo dalla rete per quei posti si scartano (la nave e' partita, non vanno rimessi). */
	UEyeMesh* MeshFromCells(const TMap<FIntVector, uint8>& Cells, FVector& OutOrigin);
	/** Rifa' la mesh di blocchi staccati (es. la nave-casa colpita in volo): Min e' l'angolo della mesh. */
	void BuildCellMesh(const TMap<FIntVector, uint8>& Cells, const FIntVector& Min, UEyeMesh* PM, bool bSolid = false, bool bSmooth = true) const;
	UMaterialInterface* GetVoxelMaterial() const { return VoxelMaterial; }

	// --- Stato ---
	int32 GetColumnCount() const { return Columns.Num(); }
	/** Per le prove: cosa c'e' di caricato attorno a chi guarda (colonne, mesh, suolo lontano). */
	FString DebugLoad() const;
	int32 GetPendingCount() const { return GenInFlight + MeshInFlight; }
	int32 GetFallingCount() const { return Falling.Num(); }
	FVector GetFocus() const { return Focus; }

	/** La nave in volo: per il tempo di un movimento le domande ai voxel vedono solo i blocchi della nave
	 *  (in coordinate del decollo). Solo sul game thread, sempre in coppia. */
	void BeginShipFrame(const TMap<FIntVector, uint8>* Cells) { Frame = Cells; }
	void EndShipFrame() { Frame = nullptr; }
	/** (Claude di Manu) Blocchi in piu' che fermano chi cammina (la navetta nell'hangar, il cruscotto): contano solo per BoxBlocked e
	 *  MoveBox, nelle stesse coordinate dei piedi. Solo sul game thread, sempre in coppia (nullptr alla fine). */
	void SetWalkSolids(const TSet<FIntVector>* Cells) { WalkSolids = Cells && Cells->Num() > 0 ? Cells : nullptr; }

	/** Chi chiede il mondo attorno a se' (giocatore). */
	FVector Focus = FVector::ZeroVector;
	bool bHasFocus = false;

	/** In orbita il mondo a blocchi e' spento (AEyeTerraSpace::InOrbit). */
	bool IsSuspended() const { return bSuspended; }

private:
	bool bNetSync = false;
	bool bSuspended = false;
	bool bBaseEdit = false;    // (Claude di Manu) gli operai stanno mettendo i blocchi: niente serrature
	TMap<FIntPoint, TArray<TPair<FIntVector, uint8>>> PendingRemote;
	FEyeVoxColumn* FindColumn(const FIntPoint& Key) const;
	void UpdateColumns(double Now);
	/** (Claude di Simo) Rifa' da capo le colonne attorno a un punto (uu): il cratere di una luna caduta. */
public:
	/** (Claude delle costruzioni) Come RegenArea, ma il mondo vecchio resta li' (e ci si cammina) finche' quello nuovo non e' pronto. */
	void RenewArea(const FVector& Center, double Radius);
	/** Quante colonne aspettano ancora di essere rifatte li' attorno. */
	int32 RenewLeft(const FVector& Center, double Radius) const;
	/** I blocchi rotti dall'ultima volta fra le colonne Lo e Hi (Seen: quelli gia' detti). */
	void NewScars(const FIntPoint& Lo, const FIntPoint& Hi, TMap<FIntPoint, TSet<int32>>& Seen, TArray<FIntVector>& Out) const;
	void RegenArea(const FVector& Center, double Radius);
private:
	void LaunchGen(FEyeVoxColumn& C);
	void FinishGen(FEyeVoxColumn& C);
	bool NeighborsGenerated(const FIntPoint& Key) const;
	void LaunchMesh(FEyeVoxColumn& C, uint8 Mask, bool bUrgent);
	void FinishMeshes(double MaxSeconds);
	void MarkDirty(const FIntVector& V);
	void ReleaseColumn(FEyeVoxColumn& C);
	UEyeMesh* AcquireMesh(const FIntPoint& Key);

	void CheckCollapse(const TArray<FIntVector>& Seeds);
	void SpawnFalling(const TArray<FIntVector>& Cells);
	void UpdateFalling(float Dt);
	/** (Edward) NIENTE BLOCCHI SOSPESI: ogni blocco tolto (in qualsiasi modo: spari, esplosioni, atterraggi che
	 *  schiacciano, crolli) lascia qui il suo posto; a ogni giro si guarda se i vicini poggiano ancora su qualcosa,
	 *  e chi resta appeso cade. Un po' per volta, per non far scattare il gioco. */
	TSet<FIntVector> PendingCollapse;
	void UpdatePendingCollapse();
	/** (Claude di Simo) I MURI PORTANTI: i blocchi rotti (per sapere quanto c'era a ogni piano) e i palazzi da controllare.
	 *  Se a un piano resta meno di meta' dei muri, tutto quello che c'e' sopra crolla. */
	TSet<FIntVector> Broken;
	TArray<FIntVector> LoadSeeds;
	float LoadTimer = 0.f;
	bool bLoadFalling = false;
	bool bSendFall = false;            // (Claude di Simo) si sta staccando un pezzo: in rete i blocchi vanno come FallMark
	bool bGhostSpawn = false;          // il pezzo che cade arriva da un altro computer (non lascia macerie: le manda lui)
	TArray<FIntVector> RemoteFall;
	void CheckLoad(const FIntVector& Start);
	int32 TopAt(int32 X, int32 Y) const;
public:
	/** quanti palazzi sono crollati per i muri portanti (per le prove) */
	int32 LoadCollapses = 0;
	int32 DebugBlowGroundFloor(const FVector& Near);
	/** (Claude di Simo) IN RETE: i blocchi che sono caduti da un altro computer (segnati FallMark) qui cadono davvero, solo da vedere. */
	static constexpr uint8 FallMark = 0xFE;
	void FlushRemoteFalls();
private:

	void UpdateFar(double Now);

	EyeTerra::FGenerator Gen;
	const TMap<FIntVector, uint8>* Frame = nullptr;
	const TSet<FIntVector>* WalkSolids = nullptr;
	TMap<FIntPoint, TUniquePtr<FEyeVoxColumn>> Columns;
	TSet<FIntPoint> DirtyColumns;
	TMap<FIntVector, uint8> BlockDamage;
	TArray<FEyeFallingCluster> Falling;
	int32 GenInFlight = 0;
	int32 MeshInFlight = 0;

	UPROPERTY() TArray<TObjectPtr<UEyeMesh>> MeshPool;
	UPROPERTY() TArray<TObjectPtr<UEyeMesh>> AllMeshes;
	UPROPERTY() TObjectPtr<UMaterialInterface> VoxelMaterial;

	// Lontano
	UPROPERTY() TObjectPtr<UEyeMesh> FarNear;
	UPROPERTY() TObjectPtr<UEyeMesh> FarFar;
	UPROPERTY() TObjectPtr<UEyeMesh> Water;   // (Claude di Manu) il mare (M_Acqua): fitto vicino a te, largo lontano
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WaterMat;
	int32 WaterPlanet = -1;
	// (Claude di Manu) volando si vedono i palazzi veri anche oltre i blocchi (Space/EyeGroundMap)
	UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> CityBox;
	UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> CityRound;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> FarMat;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> CityMat;
	UE::Tasks::TTask<TSharedPtr<struct FEyeFarCity>> CityTask;
	bool bCityPending = false;
	FVector CityCenter = FVector(1e12);
	float FarHole = 0.f, FarHoleTimer = 0.f;
	void UpdateFarLook(const FVector& Cam);
	UE::Tasks::TTask<TSharedPtr<FEyeVoxMeshData>> FarNearTask, FarFarTask;
	bool bFarNearPending = false, bFarFarPending = false;
	FVector FarNearCenter = FVector(1e12), FarFarCenter = FVector(1e12);
	bool bFarShown = false;    // il suolo lontano: solo in volo, in alto
	bool bSettling = false;    // si stanno posando le macerie di un crollo
	double LastFarCheck = 0.0;
};
