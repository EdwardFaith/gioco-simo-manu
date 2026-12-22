// EYE IN THE SKY - TERRA: la guerra che e' ancora sopra di noi.
//
// In cielo due flotte si combattono senza fine: caccia che si inseguono e si
// sparano traccianti, contraerea che scoppia lontano. I caccia abbattuti
// cadono in fiamme e si schiantano
// (se vicino a te, scavano un cratere vero). Ogni tanto l'artiglieria colpisce
// a caso intorno a te: si sente il fischio, poi la terra salta.
//
// Nessuno ti guarda (tranne l'Occhio). Sei sotto, come tutti.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeGiantNet.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCruiserParts.h"
#include "Terra/EyeRobotParts.h"
#include "Terra/EyeCruiserInside.h"
#include "EyeSkyWar.generated.h"

class UStaticMeshComponent;

struct FEyeFighter
{
	USceneComponent* Root = nullptr;
	FVector Pos = FVector::ZeroVector;
	FVector Dir = FVector::ForwardVector;
	float Speed = 7000.f;
	int32 Side = 0;         // 0 rossi, 1 ossa, 2 (Manu) Fnord
	int32 Target = INDEX_NONE;
	float FireTimer = 0.f;
	float Roll = 0.f;
	bool bFalling = false;
	float FallSpin = 0.f;
	FVector FallVel = FVector::ZeroVector;
	float Respawn = 0.f;     // > 0: morto, rientra fra un po'
	bool bLow = false;       // passaggio radente
	float SmokeTimer = 0.f;
	float HP = 5.f;          // (Edward) colpi che regge prima di cadere
	EyeRobot::FSet Craft;    // (Claude di Simo) il modello della fazione (Terra/EyeSkyCraft)
};

struct FEyeShell
{
	FVector Target;
	float Time;
	bool bWhistled;
};

/** Una corazzata: 600 m di ferro sospesi nel cielo, sparano bordate all'altra flotta. */
struct FEyeDoor { FVector In = FVector::ZeroVector, Out = FVector::ZeroVector; FIntVector Cell = FIntVector(0); };   // un portone (locale ai cubetti)
struct FEyeEntrance { FVector At; int32 Side = 0; const TCHAR* Name = TEXT(""); };
struct FEyeCapital
{
	USceneComponent* Root = nullptr;
	int32 Side = 0;
	FVector Offset = FVector::ZeroVector;   // rispetto al centro della battaglia
	float Yaw = 0.f;
	float FireTimer = 2.f;
	TArray<FVector> Guns;                   // le torrette (locali)
	bool bSinking = false;                  // (Edward) colpita a morte: precipita in fiamme
	float HP = 150.f;                       // (Manu: cinque volte piu' di prima, "vanno giu' come burro") cannonate/razzi 1,5 l'una
	float SinkT = 0.f;
	bool bCrashed = false;                 // (Claude di Simo) arrivata a terra: lo schianto (una volta)
	// (Claude di Simo) RAGGIUNGIBILE: quando ci voli vicino si ferma (posizione e rotta bloccate) e si puo' abbordare
	bool bHeld = false;
	FVector HeldPos = FVector::ZeroVector;
	FRotator HeldRot = FRotator::ZeroRotator;
	// (Manu) GLI INCROCIATORI DELLE FAZIONI: gli hangar (locali) da cui escono i caccia della fazione, e verso dove
	TArray<FVector> Hangars;
	FVector HangarDir = FVector::ForwardVector;
	/** L'ingombro dello scafo (locale, dai cubetti): per abbordarlo. */
	FBox Hull = FBox(FVector(-31000.f, -3600.f, -3700.f), FVector(36000.f, 3600.f, 15000.f));
	// (Manu) chiamato dal generale (F12): viene sopra la citta', ci resta CallT secondi, poi torna alla sua flotta
	FVector CallPos = FVector::ZeroVector;
	float CallT = 0.f;
	float CallBlend = 0.f;
	float CallFire = 0.f;
	// Quattro fanti, una jeep, un carro. Il carico appartiene allo scafo.
	uint8 Sent = 0;
	TArray<uint64> DeckDamage;
	int32 DeckRevision = 0;
	float CoreHP = 450.f;
	bool bSortie = false;
	bool bAutoSent = false;
	float DropAge = 0.f;
	float DropDuration = 0.f;
	float DropWait = 0.f;
	int32 FailedPads = 0;
	FVector Launch = FVector::ZeroVector;
	FVector Landing = FVector::ZeroVector;
	USceneComponent* Capsule = nullptr;
	UStaticMeshComponent* Pods[2] = { nullptr, nullptr };   // (Claude di Simo) la capsula del soldato, la cassa del mezzo
	float PodHP = 3.f;
	// (Claude di Manu) IL PONTE: quando ci sei vicino l'incrociatore si raddrizza (prua lungo X) e la sua sovrastruttura
	// (l'interno, Space/EyeSpacePirates) si posa sul dorso; i cubetti dello scafo che la toccano si tolgono (e tornano dopo)
	bool bDeck = false;
	FVector DeckCenter = FVector::ZeroVector;
	TMap<FIntVector, UEyeBlockMesh::FCell> DeckCarved;
	// (Claude di Simo) DENTRO LO SCAFO: lo scafo e' vuoto, a piani; si entra rompendo la parete. La poltrona (locale) in plancia, a prua
	FVector SeatLocal = FVector::ZeroVector;
	bool bHasSeat = false;
	// (Claude di Simo) GLI INGRESSI (Terra/EyeCruiserDoors.cpp): l'aria di dentro, i portoni, l'ascensore, la botola sulla pista
	TSet<FIntVector> Air;
	TArray<FEyeDoor> Doors;
	FIntPoint LiftCell = FIntPoint(0, 0);
	TArray<int32> LiftFloors;
	int32 LiftHome = 0;
	FVector RoofHatch = FVector::ZeroVector;   // mondo; zero: la pista non c'e'
	USceneComponent* HatchLamp = nullptr;
	float DeckX = 0.f;
	bool bDeckX = false;
	FIntVector SeatCell = FIntVector(0);   // il cubetto del pavimento sotto la poltrona (si ripara se lo bucano)
	UEyeBlockMesh::FCell SeatFloor;
	// (Claude di Simo) I PEZZI fatti in Blender (Terra/EyeCruiserParts): si rompono; e LA TRASFORMAZIONE in carro armato a terra
	EyeCruiser::FSet Parts;
	EyeCruiserInside::FSet Inside;   // (Claude di Simo) gli arredi di dentro
	FVector PartsLastPos = FVector::ZeroVector;
	float CrushAcc = 0.f;
	float CrushSfx = 0.f;
};

/** Una nave da sbarco: scende dall'orbita, si ferma sopra il suolo, cala i soldati, risale. */
struct FEyeLander
{
	USceneComponent* Root = nullptr;
	USceneComponent* Beam = nullptr;
	int32 Side = 0;
	int32 State = 0;        // 0 in orbita (nascosta), 1 scende, 2 sbarca, 3 risale
	FVector Pos = FVector::ZeroVector;
	FVector Ground = FVector::ZeroVector;
	float T = 0.f;
	float Yaw = 0.f;
	int32 Dropped = 0;
	float DropTimer = 0.f;
	float DustTimer = 0.f;
	float HP = 10.f;        // (Edward) cannonate/razzi (1 l'una) o fucilate (0,1 l'una)
	EyeRobot::FSet Craft;   // (Claude di Simo) il modello della fazione (Terra/EyeSkyCraft)
};

UCLASS()
class EYEINTHESKY_API AEyeSkyWar : public AActor
{
	GENERATED_BODY()

public:
	AEyeSkyWar();
	/** (Astra) quante torrette ti stanno puntando, l'aggancio piu' avanti (0..1) e da dove: l'allarme in cabina (EyeTerraHUD). */
	int32 LocalThreats = 0;
	float LocalLock = 0.f;
	FVector ThreatOrigin = FVector::ZeroVector;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Il cannone a caso: colpisce vicino a un punto fra Delay secondi. */
	void CallArtillery(const FVector& Near, float MinDist, float MaxDist, float Delay);
	/** Per il test: una nave da sbarco gia' ferma sopra Ground, che sbarca. */
	void ForceLander(const FVector& Ground, int32 Side);

	static AEyeSkyWar* Get(const UObject* Ctx);
	/** (Edward) TUTTO A BLOCCHI E DISTRUTTIBILE: il colpo (raggio dal mondo) prende un caccia, una corazzata o
	 *  una nave da sbarco? OutHit: dove. */
	bool RayHit(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit) const;
	/** Un colpo in At (gia' trovato con RayHit): stacca i cubetti, abbatte, fa precipitare. bBig: razzo o cannonata.
	 *  (Claude di Manu) Power: il danno del proiettile, o il raggio (cm) dell'esplosione se bBig (0: 40 / 700). */
	void TakeShot(const FVector& At, bool bBig, float Power = 0.f);
	/** Le prove: abbatte con colpi veri (RayHit + TakeShot) il caccia i / la corazzata. Ritorna quanti colpi a segno. */
	int32 DebugShoot(int32 Kind, int32 Shots);

	// (Claude di Simo) LE CORAZZATE ESPLORABILI (l'interno e' Space/EyeSpacePirates, modo corazzata)
	/** La corazzata (non in caduta) piu' vicina a P, se il suo scafo e' entro MaxDist: l'indice, se no -1. */
	int32 FindCapitalNear(const FVector& P, float MaxDist) const;
	FVector GetCapitalCenter(int32 i) const;
	FTransform GetCapitalTransform(int32 i) const { return Capitals.IsValidIndex(i) && Capitals[i].Root ? Capitals[i].Root->GetComponentTransform() : FTransform::Identity; }
	int32 GetCapitalSide(int32 i) const { return Capitals.IsValidIndex(i) ? Capitals[i].Side : 0; }
	bool IsCapitalSinking(int32 i) const { return Capitals.IsValidIndex(i) && Capitals[i].bSinking; }
	/** Il reattore e' saltato: la corazzata esplode e precipita. */
	void BlowCapital(int32 i);
	/** (Claude di Simo) LA CORAZZATA SI GUIDA: dalla poltrona del comandante (conquistata) la prendi tu. */
	void TakeCommand(int32 i, class AEyeSurvivor* P);
	void LeaveCommand();
	/** Prove: comandi finti (avanti, rotta, bordata). */
	void DebugCommandInput(float Fwd, float Turn, bool bFire) { DbgFwd = Fwd; DbgTurn = Turn; bDbgFire = bFire; }
	void DebugCommandUp(float InUp) { DbgUp = InUp; }
	bool IsCommanding(const class AEyeSurvivor* P) const { return CommandCap >= 0 && Commander.Get() == P && P != nullptr; }
	/** (Claude di Simo) LO SCAFO E' SOLIDO: spinge fuori la sfera dalle corazzate (non da quella Skip: ci sei dentro). */
	bool PushHull(FVector& Center, float Radius, int32 Skip) const;
	/** (Manu) L'ordine del generale (F12): l'incrociatore della fazione viene sopra Over. Falso se e' abbattuto. */
	bool CallCruiser(int32 Faction, const FVector& Over);
	/** (Manu) Il nome dell'incrociatore di una fazione ("L'INCROCIATORE ROSSO", "L'ANGELO", "LA BALENA"). */
	static const TCHAR* CapitalName(int32 Side);
	/** (Manu) L'incrociatore (indice) di una fazione, -1 se non c'e'. */
	int32 CapitalOf(int32 Side) const { for (int32 i = 0; i < Capitals.Num(); ++i) { if (Capitals[i].Side == Side) { return i; } } return -1; }
	/** (Manu) Per le prove: dove guardare l'incrociatore i (centro e lunghezza). */
	/** (Claude di Manu) IL PONTE: l'incrociatore e' fermo e dritto (prua lungo X), pronto per la sovrastruttura. */
	bool IsDeckReady(int32 i) const;
	/** Posa la sovrastruttura (HalfX/HalfY/Height in cm, centrata sul dorso): il centro del pavimento in OutFloor. */
	bool MakeDeck(int32 i, float HalfX, float HalfY, float Height, FVector& OutFloor);
	/** Toglie la sovrastruttura: i cubetti dello scafo tornano. */
	void ClearDeck(int32 i);
	int32 CargoSent(int32 Idx) const { return Capitals.IsValidIndex(Idx) ? Capitals[Idx].Sent : 6; }
	bool Dropping(int32 Idx) const { return Capitals.IsValidIndex(Idx) && Capitals[Idx].bSortie; }
	void Dispatch(int32 Idx, AEyeSurvivor* OperatorPawn);
	void RecordDeckHit(int32 Idx, int32 Cell);
	void RecordCore(int32 Idx, float HP);
	const FEyeCapital* DeckState(int32 Idx) const { return Capitals.IsValidIndex(Idx) ? &Capitals[Idx] : nullptr; }
	int32 NumCapitals() const { return Capitals.Num(); }
	bool HasDeck(int32 i) const { return Capitals.IsValidIndex(i) && Capitals[i].bDeck; }
	/** La vita dell'incrociatore, da 0 a 1 (la barra dell'HUD). */
	float GetCapitalHealth01(int32 i) const { return Capitals.IsValidIndex(i) ? FMath::Clamp(Capitals[i].HP / 150.f, 0.f, 1.f) : 0.f; }
	/** (Claude di Manu) Un'esplosione (granata, razzo, cannonata, carro, gundam) vicino a uno scafo del cielo: lo buca. */
	void OnExplosion(const FVector& At, float Radius);
	/** (Claude di Manu) Una nave (navetta o nave-casa) che ci sbatte contro a velocita' Into: stacca i pezzi dello scafo. */
	void Ram(const FVector& At, float Into);
	float GetCapitalLength(int32 i) const { return Capitals.IsValidIndex(i) ? Capitals[i].Hull.GetSize().X : 0.f; }

	// (Claude di Simo) GLI INGRESSI (Terra/EyeCruiserDoors.cpp)
	void GetEntrances(const FVector& From, TArray<FEyeEntrance>& Out) const;
	/** Dalla pista giu' nello scafo (all'ascensore). */
	bool EnterHull(int32 i, class AEyeSurvivor* P);
	/** Dov'e' la botola sulla pista (i piedi), zero se non c'e'. */
	void SetRoofHatch(int32 i, const FVector& Feet);
	FVector GetRoofHatch(int32 i) const { return Capitals.IsValidIndex(i) ? Capitals[i].RoofHatch : FVector::ZeroVector; }

	bool bArtillery = true;
	// (Claude di Simo) IN RETE (Terra/EyeGiantNet.h, FEyeNetSky): li muove chi ospita, chi entra (vicino) li copia
	void NetHit(uint8 Kind, int32 Idx, const FVector& Local, float Radius);
	void GetHoles(TArray<FEyeNetHole>& Out) const;
	void ApplyHoles(const TArray<FEyeNetHole>& In);
	void NetCapCommand(int32 Idx, int32 Pid, bool bOn);
	void NetCapMove(int32 Idx, const FVector& Pos, const FRotator& Rot);
	bool IsNetCopy() const { return bNetCopy; }

private:
	USceneComponent* MakeFighter(int32 Side, int32 Variant);
	USceneComponent* MakeCapital(FEyeCapital& C);
	USceneComponent* MakeLander(FEyeLander& L);
	void UpdateCapitals(float Dt, const FVector& Center, const FVector& PlayerPos);
	void UpdateLanders(float Dt, const FVector& PlayerPos);
	void UpdateCargo(float Dt);
	void UpdateCraft(float Dt, const FVector& PlayerPos);
	/** Il centro della capsula in volo; OutR 0 = non c'e'. */
	FVector PodCenter(const FEyeCapital& C, float& OutR) const;
	void ShowCapsule(FEyeCapital& C, bool bOn, const FVector& At);
	UStaticMeshComponent* Cyl(USceneComponent* Parent, const FVector& Loc, float Len, float Dia, const FLinearColor& Color, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, float Metal = 0.6f);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"), float Metal = 0.6f);
	void SpawnFighterAt(FEyeFighter& F, const FVector& Center);
	void UpdateFighters(float Dt, const FVector& Center, const FVector& PlayerPos);
	void UpdateFlak(float Dt, const FVector& PlayerPos);
	void UpdateShells(float Dt, const FVector& PlayerPos);
	void Crash(FEyeFighter& F, const FVector& PlayerPos);

	TArray<FEyeFighter> Fighters;
	TArray<FEyeShell> Shells;
	TArray<FEyeCapital> Capitals;
	TArray<FEyeLander> Landers;
	float LanderTimer = 300.f;
	FVector BattleCenter = FVector::ZeroVector;
	float FlakTimer = 1.f;
	float ArtilleryTimer = 25.f;
	float LowPassTimer = 20.f;
	bool bPlayerFlying = false;   // (Claude di Simo) in navetta o sulla nave-casa in volo: le corazzate vicine si fermano
	// (Claude di Simo) la corazzata guidata da te
	TWeakObjectPtr<class AEyeSurvivor> Commander;
	int32 CommandCap = -1;
	float CmdSpeed = 0.f;
	float CmdFire = 0.f;
	float DbgFwd = 0.f, DbgTurn = 0.f;
	bool bDbgFire = false;
	float DbgUp = 0.f;
	bool bAIShot = false;
	bool bCmdTank = false;
	void UpdateCommand(float Dt, FEyeCapital& C, int32 i, FVector& Pos, FRotator& Rot);
	/** (Manu) L'incrociatore nemico piu' vicino a quello i (-1 nessuno). */
	int32 EnemyCapital(int32 i) const;
	/** (Astra) le torrette vive girano verso chi si avvicina, i caccia o l'incrociatore nemico; agganciato il bersaglio sparano. */
	void UpdateTurrets(float Dt, int32 i);
	/** (Manu) Il colpo di un incrociatore: traccianti (rossi), lampi di luce (angelo), raggi dagli occhi (balena). */
	void CapitalShot(const FEyeCapital& C, const FVector& From, const FVector& To, float Width);
	/** (Claude di Manu) Un colpo che arriva allo scafo i: buco, vita, e se e' finita precipita. Solo chi ospita. */
	void HurtCapital(int32 i, const FVector& At, float Radius, float Damage);
	/** (Claude di Manu) UN PROIETTILE sullo scafo i: rovina solo il cubo colpito, e il pezzo (torretta...) che tocca. */
	void ShootCapital(int32 i, const FVector& At, float Damage);
	/** Vita finita o scafo troppo bucato: precipita. */
	void SinkIfDone(int32 i, const FVector& At);
	/** (Claude di Manu) Le bordate sulla citta' sotto (caserme e truppe nemiche). */
	bool BombardBelow(FEyeCapital& C, const FVector& Over);
	TArray<float> GroundFire;
	void CruiserTest(float Dt, class AEyeSurvivor* Me);
	void PumpTest(float Dt, class AEyeSurvivor* Me);
	void InteriorTest(float Dt, class AEyeSurvivor* Me);
	int32 BrokenProp = -1;
	float TestHP = 0.f;
	FVector TestFeet = FVector::ZeroVector;
	int32 TestTurret = -1;
	float CruiserTestT = 0.f;
	int32 CruiserTestStep = 0;
	float CruiserTestT2 = 0.f;
	// (Claude di Simo) in rete
	bool bNetCopy = false;
	TArray<int32> RemoteCmd;
	TArray<FTransform> RemoteXf;
	TArray<FEyeNetHole> Holes;
	bool bWasCopy = false;
	TArray<uint8> PrevCap, PrevFighter;
	float CmdSendT = 0.f;
	void PublishNet();
	void ClientSync(float Dt, const FVector& PlayerPos);
	// (Claude di Simo) lo scafo vuoto e la plancia dentro
	void HollowCapital(FEyeCapital& C);
	static FIntVector CellOf(const UEyeBlockMesh* M, const FVector& W);
	bool InsideHull(const FEyeCapital& C, const FVector& W) const;
	void CarveDoors(FEyeCapital& C, UEyeBlockMesh* M, TSet<FIntVector>& Air);
	void PaintLift(FEyeCapital& C, UEyeBlockMesh* M);
	FVector LiftWorld(const FEyeCapital& C, int32 Floor) const;
	bool LiftAt(int32 i, int32 Floor, FVector& Out) const;
	void UpdateLift(float Dt, class AEyeSurvivor* P);
	float BestDeckX(const FEyeCapital& C, const UEyeBlockMesh* M, float HalfX, float HalfY, float Height) const;
	void SolidTest(float Dt, class AEyeSurvivor* Me);
	void CraftTest(float Dt, class AEyeSurvivor* Me);   // Terra/EyeSkyCraft.cpp
	float LiftCool = 0.f;
	float LiftHint = 0.f;
	void UpdateSeats(float Dt, class AEyeSurvivor* P);
	bool CapBusy(int32 i) const;
	float SeatCool = 0.f;
	float SeatHint = 0.f;
	void ScafoTest(float Dt, class AEyeSurvivor* P);
public:
	FVector GetSeatWorld(int32 i) const;
	/** Qualcuno (qualunque giocatore) e' dentro lo scafo o sul dorso? Allora non si gira. */
	bool AnyoneAboard(int32 i) const;
	/** Quanto e' vicino il giocatore piu' vicino (tutti, anche chi e' entrato). */
	float NearestPlayer(const FVector& At) const;
private:
	void SendHit(uint8 Kind, int32 Idx, const USceneComponent* Root, const FVector& At, float Radius);
	// (Claude di Simo) i pezzi e il carro armato
	float CapGround(const FEyeCapital& C, const FVector& Pos, float Yaw, float* OutPitch = nullptr) const;
	void CrushAhead(FEyeCapital& C, const FVector& Pos, const FRotator& Rot, float Moved, bool bBack);
	void UpdateParts(float Dt);
	void OnPartsBroken(int32 i, const TArray<int32>& Broken);
public:
	/** (Claude di Simo) 0 nave, 1 carro armato (la trasformazione quando scende vicino al suolo). */
	float GetCapitalGround(int32 i) const { return Capitals.IsValidIndex(i) ? Capitals[i].Parts.Ground : 0.f; }
	int32 GetCapitalParts(int32 i, bool bAlive) const { return Capitals.IsValidIndex(i) ? (bAlive ? Capitals[i].Parts.Parts.Num() - FMath::CountBits(EyeCruiser::GoneMask(Capitals[i].Parts)) : Capitals[i].Parts.Parts.Num()) : 0; }
private:
	float Time = 0.f;
};
