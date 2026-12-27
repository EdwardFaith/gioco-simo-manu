// EYE IN THE SKY - TERRA, LO SPAZIO: le navi pirata e la loro ciurma.
//
// Una nave pirata e' fatta di blocchi come la nave-casa (scafo di ruggine e
// ossa, ponte di assi, due alberi con le vele e l'Occhio dipinto sopra, castello
// di poppa con le finestre rosse). Non ruota: va solo avanti e indietro lungo X
// del mondo, come la nave-casa, cosi' ci si puo' camminare sopra con la stessa
// "cornice" dei voxel (AEyeVoxelWorld::BeginShipFrame).
//
// Si affianca alla nave-casa e spara bordate. Le cannonate fanno buchi veri
// nello scafo. A vita zero resta IN AVARIA: si ferma, fuma, e la ciurma sale
// sul ponte. Si abborda (F dalla nave-casa), si uccide la ciurma, il bottino va
// nello zaino; poi la nave pirata esplode e cade.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeCockpit.h"
#include "Space/EyeDeckPlan.h"
#include "EyeSpacePirates.generated.h"

class UEyeMesh;
class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;
class UPointLightComponent;
class AEyeSpacePirate;
class AEyeSurvivor;

UCLASS()
class EYEINTHESKY_API AEyeSpacePirateShip : public AActor
{
	GENERATED_BODY()

public:
	AEyeSpacePirateShip();

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Lunghezza, larghezza (voxel) e quota del ponte (si cammina da z DeckZ in su). Nave pirata 64x16, incrociatore 128x36. */
	int32 Len = 64;
	int32 Wid = 16;
	int32 DeckZ = 9;

	/** Costruisce la nave. InDir = +1 prua verso +X del mondo, -1 verso -X. Center = centro del ponte (uu).
	 *  bInCruiser: INCROCIATORE, una nave grande con ponte piano e piazzole dove si atterra, torre di comando e interni. */
	void Setup(int32 InDir, int32 InSide, const FVector& Center, int32 Seed, bool bInCruiser = false);
	bool IsCruiser() const { return bCruiser; }
	/** (Claude di Manu) L'INCROCIATORE DA VISITARE (Space/EyeCruiserDeck.cpp, misure in EyeDeckPlan.h): tre piani, la pista sul
	 *  tetto, la terrazza attorno. Center: la cima dello scafo spianato. InDir: da che parte sta la prua (+1 verso +X).
	 *  Distruggi il reattore: BreachTime secondi e salta tutto. */
	void SetupCapital(const FVector& Center, int32 InSide, int32 InCap, int32 InDir = 1);
	static constexpr float BreachTime = 30.f;
	/** Blocchi solidi che non si disegnano: una nave posata, un arredo fatto in Blender. */
	static constexpr uint8 GhostShip = 125;
	static constexpr uint8 GhostProp = 126;
	bool IsCapital() const { return bCapital; }
	int32 GetCapitalIndex() const { return CapIndex; }
	/** Il ponte (vivo) dell'incrociatore Cap, se c'e'. */
	static AEyeSpacePirateShip* OfCapital(const UObject* Ctx, int32 Cap);
	bool IsBreached() const { return bBreach; }
	float GetBreachLeft() const { return BreachLeft; }
	/** Dove si scende nell'hangar (e il punto del reattore, per le prove). */
	FVector GetHangarPoint() const;
	bool PanelOnline() const;             // la consolle dello sbarco, il timone, le due piazzole dei mezzi: ancora interi?
	bool HelmOnline() const;
	bool BayOnline(int32 Bay) const;
	/** Le postazioni: 0 infermeria, 1 armeria, 2 e 3 le capsule (alloggi, macchine). -1: nessuna qui. */
	int32 ServiceAt(const FVector& Feet) const;
	FVector StationPoint(int32 Station) const;
	bool StationOnline(int32 Station) const;
	void UseService(AEyeSurvivor* P, int32 Station);
	/** Ti posa sul terreno asciutto sotto l'incrociatore: la via d'uscita che c'e' sempre. */
	void LaunchPod(AEyeSurvivor* P);
	FVector DispatchPanel() const;
	bool AtDispatch(const FVector& Feet) const { return FVector::DistSquared(Feet, DispatchPanel()) < 230.f * 230.f; }
	FVector GetReactorPoint() const;
	/** (Claude di Manu) Un punto sulla PISTA (il tetto). */
	FVector GetRoofPoint(float X, float Y) const;
	/** (Claude di Simo) la poltrona del comandante (plancia della corazzata). */
	FVector GetCaptainSeat() const;
	/** (Claude di Manu) I LIVELLI: 0 macchine, 1 alloggi, 2 ponte, 3 pista. */
	int32 LevelAt(const FVector& Feet) const;
	static const TCHAR* LevelName(int32 Level);
	const TCHAR* RoomName(const FVector& Feet) const;
	/** La strada piu' corta verso l'aperto (portone o scalone). false: sei gia' fuori. */
	bool WayOut(const FVector& Feet, FVector& OutAt, FString& OutText) const;
	/** Il punto a terra e "ci si puo' stare?" di un livello preciso. */
	FVector DeckPoint(float X, float Y, int32 Level) const;
	bool IsWalkable(float X, float Y, int32 Level) const;
	bool HasCell(int32 X, int32 Y, int32 Z) const { return Cells.Contains(ShipToCell(X, Y, Z)); }
	FIntVector CellToShip(const FIntVector& C) const;
	float DeckYaw() const { return Dir > 0 ? 0.f : 180.f; }
	/** LE NAVI SULLA PISTA: per loro il ponte e' fatto di scatole solide; quelle posate diventano solide per chi cammina. */
	bool PushShip(FVector& Center, float Radius) const;
	/** (Claude di Manu) IL PONTE DEL RELITTO (precipitato con lo scafo, storto): solido, colpibile, si rompe a blocchi. */
	static AEyeSpacePirateShip* WreckOf(const UObject* Ctx, int32 Cap);
	bool PushWreck(FVector& Center, float Radius) const;
	bool RayWreck(const FVector& Start, const FVector& Dir, float& Best) const;
	int32 HitWreck(const FVector& At, float Radius);
	/** (Claude di Manu) lo scafo di una nave pirata in volo, per le altre navi (Space/EyeShipImpact.cpp). */
	bool PushHullBox(FVector& Center, float Radius) const;
	/** -EyeUrtoTest: le navi contro i palazzi, fra loro, contro la terra, e una abbattuta. */
	static void ImpactTest(UObject* Ctx, float Dt, AEyeSurvivor* Me, const FVector& City);
	int32 DebugInside() const;
	int32 DebugHits(bool bGround) const { return bGround ? HitGround : HitShips; }
	/** Per le prove: spostata li', con quella velocita'. */
	void DebugThrow(const FVector& Center, const FVector& InVel) { Offset += Center - GetCenter(); Vel = InVel; }
	void StampShip(const AActor* Who, const TArray<FVector>& Centers, const TArray<FVector>* Steps = nullptr);
	void UnstampShip(const AActor* Who);
	bool HasShip(const AActor* Who) const { return Stamped.Contains(Who); }
	/** La piazzola libera piu' vicina (-1 nessuna) e il suo centro (i piedi). */
	int32 FreePad(const FVector& Near, bool bHome, const AActor* Self) const;
	FVector PadPoint(int32 Pad) const;
	/** I portoni del ponte (centro sulla soglia, coordinate della nave). */
	struct FGate { float X, Y; };
	const TArray<FGate>& GetGates() const { return Gates; }
	FEyeCockpit CapCockpit;   // (Claude di Simo) la cabina di guida standard sulla plancia della corazzata

	// --- La cornice per camminarci sopra ---
	const TMap<FIntVector, uint8>& GetCells() const { return Cells; }
	/** mondo = cella * 50 + Offset */
	FVector GetFrameOffset() const { return Offset; }
	/** I piedi sono sul ponte (o dentro lo scafo) di questa nave? */
	bool ContainsFeet(const FVector& Feet) const;

	// --- Coordinate della nave (in voxel: x 0 poppa .. Len prua, y 0 .. Wid, z dal fondo) ---
	FVector ToShip(const FVector& World) const;
	FVector ToWorld(const FVector& Ship) const;
	/** I piedi sul ponte in quel punto (cerca il primo blocco pieno sotto la quota del ponte). */
	FVector DeckPoint(float X, float Y) const;
	/** Ci si puo' stare in piedi (pavimento sotto, aria per il corpo)? */
	bool IsWalkable(float X, float Y) const;
	/** Il lato (y basso o alto) che guarda verso un punto del mondo. */
	float SideFacing(const FVector& World) const;

	FVector GetCenter() const;
	int32 GetDir() const { return Dir; }
	int32 GetSide() const { return Side; }

	// --- Combattimento ---
	/** Un punto del mondo e' dentro un blocco dello scafo? */
	bool HitsHull(const FVector& P) const;
	/** Colpita da una palla di cannone: buco nello scafo, danno. */
	void TakeCannonball(const FVector& P, bool bByPlayer = false);   // (Claude di Simo) bByPlayer: in rete, chi e'entrato la manda a chi ospita
	/** (Edward) Qualsiasi colpo: pallottole (Radius 0: un blocco), razzi, granate e poteri (Radius in cm).
	 *  Toglie blocchi, danno allo scafo e alla ciurma vicina. Damage come quello dell'arma. */
	void TakeHit(const FVector& P, float Damage, float Radius, AActor* By);
	/** Il raggio della nave (per vedere in fretta se un colpo puo' toccarla). */
	float GetBoundRadius() const { return bCapital ? 6200.f : Len * 0.5f * 50.f + 300.f; }
	/** Tutte le navi pirata: il primo blocco dello scafo lungo un raggio (per i fucili). */
	static AEyeSpacePirateShip* RayHull(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit);
	/** Tutte le navi pirata: un'esplosione (razzi, granate, poteri, cannoni dei carri). */
	static void BlastAll(const UObject* Ctx, const FVector& At, float Radius, float Damage, AActor* By);
	float GetHealth01() const { return FMath::Clamp(Health / MaxHealth, 0.f, 1.f); }
	bool IsDisabled() const { return bDisabled; }
	bool IsSinking() const { return bSinking; }
	/** Dove va (per il segno di mira davanti ai bersagli, nell'HUD). */
	FVector GetVel() const { return Vel; }
	bool IsCaptured() const { return bCaptured; }
	int32 CrewAlive() const;
	void OnCrewDied(AEyeSpacePirate* Who, AActor* Killer);
	/** Esplode e cade (bLoud = esplosione grande). */
	void Sink(bool bLoud);
	/** Il giocatore e' salito a bordo. */
	void OnBoarded();
	/** ARREMBAGGIO COME IL MEGAZORD: i rampini la tirano al fianco della nave-casa (posto Slot del megazord),
	 *  poi i suoi blocchi entrano nella nave-casa con la passerella (si attraversa a piedi). */
	void StartGrapple(int32 Slot);
	bool IsGrappling() const { return bGrapple; }
	// --- (Edward) LE FAZIONI DEI PIRATI: quelli della tua ti scortano, fazioni diverse si sparano fra loro ---
	void SetFaction(int32 F, bool bInFriendly);
	int32 GetFaction() const { return Faction; }
	bool IsFriendly() const { return bFriendly; }
	/** (Claude di Simo) attaccata dal giocatore: da ora spara anche nello spazio */
	void Provoke() { bProvoked = true; }
	/** (Claude di Manu) LA NAVE DI UN GENERALE IA (Terra/EyeAdmirals.cpp): il suo nome sopra; Station non zero = di guardia
	 *  sopra una battaglia (gira li', caccia le navi nemiche, e' gestita dalla guerra); bWar = in guerra, spara per prima. */
	void SetGeneral(int32 Id, const FVector& Station, const FString& Name, bool bWar);
	int32 GetGeneralId() const { return GeneralId; }
	bool IsBattleGeneral() const { return GeneralId >= 0 && !GenStation.IsZero(); }
	/** La nave pirata nemica piu' vicina (di un'altra fazione), entro Range. */
	AEyeSpacePirateShip* FindFoe(float Range) const;
	bool IsDockedToHome() const { return bDockedNow; }
	int32 GetDockSlot() const { return DockSlot; }
	/** Si stacca dalla nave-casa (torna una nave a se', li' dov'e'). */
	void UndockFromHome();
	/** Per le prove: in avaria subito. */
	void DebugDisable();
	/** Per le prove (-EyeCruiserTest): l'incrociatore alleato scende subito; stato 0 niente, 1 scende, 2 posato, 3 riparte. */
	void DebugStartLanding() { LandWait = 999.f; }
	int32 DebugLandState() const { return (int32)LandState; }
	bool DebugTroopsOut() const { return bTroopsOut; }
	int32 DebugCrushed() const { return CrushedTotal; }
	/** La quota del suolo dove si e' posato (voxel), per le prove. */
	int32 DebugPad() const { return LandPad; }
	// --- (Claude di Simo) IN RETE (Terra/EyeGiantNet.h): le muove chi ospita, chi entra ha dei "pupazzi" ---
	int32 GetNetId() const { return NetId; }
	bool IsPuppet() const { return bPuppet; }
	static void PublishNet(UObject* Ctx);
	static void ClientSync(UObject* Ctx);
	static AEyeSpacePirateShip* FindByNetId(const UObject* Ctx, int32 Id);
	/** Chi e' entrato: i blocchi tolti da chi ospita. */
	void ApplyNetCells(const TArray<int16>& In);
	/** Chi e' entrato: una palla della bordata di chi ospita (solo da vedere e da prendere). */
	void PuppetFire(const FVector& From, const FVector& InVel);
	AEyeSpacePirate* GetCrewAt(int32 Index) const { return Crew.IsValidIndex(Index) ? Crew[Index].Get() : nullptr; }
	int32 CrewIndexOf(const AEyeSpacePirate* Who) const { return Crew.IndexOfByKey(Who); }

	float Health = 100.f;
	float MaxHealth = 100.f;
	// (Edward) la velocita' VERA della nave-casa, misurata dallo spostamento (quella dichiarata non torna col nuovo volo)
	FVector LastHC = FVector::ZeroVector;
	FVector HomeVel = FVector::ZeroVector;
	bool bHaveHC = false;

private:
	void Build(int32 Seed);
	void Remesh();
	FIntVector ShipToCell(int32 X, int32 Y, int32 Z) const;
	void Put(int32 X, int32 Y, int32 Z, uint8 Block);
	void UpdateSail(float Dt);
	/** GLI URTI: terra, palazzi, soldati, navi, giganti, nave-casa. Corregge lo spostamento di questo fotogramma. */
	void HitWorld(float Dt, FVector& Delta);
	void CrashDown(const FVector& At);
	float HitCool = 0.f, ScanTimer = 0.f;
	int32 HitGround = 0, HitShips = 0;
	void FireBroadside();
	void Disable();
	void SpawnCrew();
	void GiveLoot(AEyeSurvivor* To);
	void BuildCapital();
	void FurnishDeck();
	void BreakProp(int32 I);
	int32 AppliedRevision = -1;
	float ServiceReady[2] = {};
	void ApplyDeckDamage();
	void DeckLighting();
	void InstallSigns();
	bool InDeckZone(const FVector& S) const;   // (coordinate della nave) da qui si cammina nella griglia del ponte
	/** Il guscio dei piani bassi, la chiglia e la terrazza non si bucano: sotto c'e' solo il vuoto dello scafo. */
	bool IsArmour(const FIntVector& C) const;
	bool RemoveDeckCell(const FIntVector& C, bool bRecord);
	void TouchDeck(const FIntVector& C);
	void RemeshDeck();
	/** Lo scafo precipita: il ponte cade con lui. */
	void FollowWreck();
	bool bHung = false;        // attaccato allo scafo che cade; HungAt: com'era girato in quel momento
	FTransform HungAt;
	FVector ToUpright(const FVector& W) const;
	FVector FromUpright(const FVector& W) const;
	bool NearDeck(const FVector& Upright, float Radius) const;
	static FIntVector ChunkOf(const FIntVector& C) { return FIntVector(C.X >> 5, C.Y >> 5, C.Z >> 4); }
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> DeckSigns;
	UPROPERTY() TMap<FIntVector, TObjectPtr<UEyeMesh>> DeckChunks;
	TSet<FIntVector> DirtyChunks;
	TArray<FIntVector> SignSupports;
	TArray<FGate> Gates;
	struct FDeckLamp { FVector At; FIntVector Support; int32 Level = 0; UPointLightComponent* C = nullptr; bool bOut = false; };   // bOut: all'aperto (terrazza e pista)
	TArray<FDeckLamp> DeckLamps;
	struct FDeckProp { UStaticMeshComponent* C = nullptr; int32 Left = 0; };
	TArray<FDeckProp> DeckProps;
	TMap<FIntVector, int32> PropAt;
	TMap<TObjectKey<const AActor>, TArray<FIntVector>> Stamped;
	TArray<FIntVector> IndexCell;        // il numero di ogni blocco (per i danni in rete) e viceversa
	TMap<FIntVector, int32> CellIndex;
	void UpdateCapital(float Dt, AEyeSurvivor* P);
	bool bCapital = false;
	int32 CapIndex = -1;
	float ReactorHP = 1800.f;   // EyeCapitalTough::Core
	bool bBreach = false;
	float BreachLeft = 0.f;
	float AlarmT = 0.f;

	UPROPERTY() TObjectPtr<UEyeMesh> Mesh;
	UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lantern;
	UPROPERTY() TArray<TObjectPtr<AEyeSpacePirate>> Crew;

	bool bCruiser = false;
	TArray<float> GunXs;   // dove stanno i cannoni sui fianchi (in x della nave)
	TMap<FIntVector, uint8> Cells;
	FIntVector Origin = FIntVector(0, 0, 40);
	FVector Offset = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	int32 Dir = 1;
	int32 Side = 1;
	int32 Faction = 0;
	bool bFriendly = false;
	bool bProvoked = false;   // (Claude di Simo) nello spazio le fazioni nemiche sparano solo se provocate
	int32 GeneralId = -1;     // (Claude di Manu) la nave di un generale IA
	FVector GenStation = FVector::ZeroVector;
	FString GenName;
	bool bRecolored = false;
	FVector BroadsideAt = FVector::ZeroVector;   // dove punta la bordata in corso
	float Time = 0.f;
	float NextBroadside = 7.f;
	float RemeshTimer = 0.f;
	float SinkTime = 0.f;
	float FxTimer = 0.f;
	float LeftTime = 0.f;
	int32 ShotsQueued = 0;
	float ShotTimer = 0.f;
	bool bDisabled = false;
	bool bSinking = false;
	bool bCaptured = false;
	TArray<TWeakObjectPtr<class AEyeTerraEnemy>> DeckSoldiers;
    bool bCrewSpawned = false;
	bool bBoarded = false;
	bool bDirty = false;
	// arrembaggio-megazord
	int32 DockSlot = -1;
	bool bGrapple = false;
	bool bDockedNow = false;
	// (Claude di Simo) in rete
	int32 NetId = 0;
	int32 NetSeed = 0;
	bool bPuppet = false;
	FVector NetOffset = FVector::ZeroVector;
	TArray<int16> PendingCells;   // chi ospita: i blocchi tolti da mandare a tutti
	bool RemoveCell(const FIntVector& C);
	void TickPuppet(float Dt);
	float GrappleT = 0.f;
	float RopeFx = 0.f;
	void UpdateGrapple(float Dt);
	// INCROCIATORE ALLEATO NEL CIELO DI UN PIANETA: scende fino al suolo SCHIACCIANDO quello che trova, si posa,
	// fa scendere le truppe, poi riparte
	enum class ELand : uint8 { None, Descend, Landed, Ascend };
	ELand LandState = ELand::None;
	bool bLandDone = false;
	bool bTroopsOut = false;
	int32 CrushedTotal = 0;
	float LandWait = 0.f;
	float LandTimer = 0.f;
	float CrushTimer = 0.f;
	int32 LandPad = INT_MIN;
	/** Dove va il centro della nave mentre atterra/riparte; vero = comanda lei (non segue la nave-casa). */
	bool UpdateLanding(float Dt, FVector& OutWant);
	/** Per ogni colonna dello scafo (voxel del mondo), la quota piu' bassa; MinBottom = la chiglia. */
	void BuildFootprint(TArray<EyeLanding::FColumn>& Out, int32& MinBottom) const;
	void DeployTroops();
	/** Nave pirata (voxel, x 0..Len) -> nave-casa (voxel locali, posto incluso) e ritorno. */
	FVector ToHomeLocal(const FVector& S) const;
	bool HomeLocalToShip(const FVector& World, FVector& OutS) const;
};

/** Un pirata della ciurma: cammina sul ponte della sua nave e spara. Due colpi e cade. */
UCLASS()
class EYEINTHESKY_API AEyeSpacePirate : public AActor
{
	GENERATED_BODY()

public:
	AEyeSpacePirate();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Pos = punto del ponte in coordinate nave (voxel). */
	void Init(AEyeSpacePirateShip* InShip, const FVector2D& InPos, bool bInCaptain);
	bool IsDead() const { return bDead; }
	/** Per le prove. */
	void DebugKill(AActor* By);
	// (Claude di Simo) in rete
	FVector2D GetDeckPos() const { return Pos; }
	float GetYaw() const { return Yaw; }
	void SetNetPose(const FVector2D& P, float InYaw) { bNetPose = true; NetPos = P; NetYaw = InYaw; }
	/** Chi ospita: il colpo che arriva da chi e' entrato. */
	void NetDamage(float Damage, AActor* By);

private:
	UStaticMeshComponent* Part(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em = 0.f);
	void Shoot(AEyeSurvivor* P);

	UPROPERTY() TObjectPtr<UBoxComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Visual;
	
	
	
	

	TWeakObjectPtr<AEyeSpacePirateShip> Ship;
	FVector2D Pos = FVector2D::ZeroVector;
	FVector2D WanderTo = FVector2D::ZeroVector;
	float Yaw = 0.f;
	float Health = 60.f;
	float NextShot = 2.f;
	float Time = 0.f;
	float DeadTime = 0.f;
	float WanderTimer = 0.f;
	float SeenTime = 0.f;
	bool bDead = false;
	bool bCaptain = false;
	bool bNetPose = false;   // (Claude di Simo) pupazzo: va dove dice chi ospita
	FVector2D NetPos = FVector2D::ZeroVector;
	float NetYaw = 0.f;
};
