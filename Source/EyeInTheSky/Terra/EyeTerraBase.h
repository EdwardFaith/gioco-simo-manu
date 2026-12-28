// EYE IN THE SKY - TERRA: la tua base.
//
// Quello che costruisci col tasto B (i blocchi li scrive direttamente il
// sopravvissuto nel mondo; qui ci sono gli OGGETTI):
//  - FALO': luce, calore; [F] cuoce tutta la carne.
//  - LETTO: e' dove ti svegli quando muori; [F] dormi (di notte salti al
//    mattino, e si guarisce).
//  - CASSA: [F] metti dentro le risorse (non cibo, acqua, siringhe e denti) /
//    riprendile. Quello che c'e' dentro non si perde morendo.
//  - TORRETTA: spara da sola a chi ti e' ostile. [F] la ricarichi.
//  - CANTIERE NAVALE: una piattaforma d'acciaio. Al terminale [F] costruisci
//    la nave, a tappe (chiglia, scafo, interni, motori, nucleo celeste): ogni
//    tappa scrive i suoi blocchi nel mondo (la nave si puo' visitare: cabina,
//    cuccette, tavolo, armadietti, plancia con i sedili, sala motori). Finita,
//    [F] SALI E DECOLLA: i blocchi si staccano dal mondo e la nave sale, con
//    te dentro, fino allo spazio (mappa Universe).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeCockpit.h"
#include "EyeTerraBase.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;

/** Tutte le tappe della nave (EyeItems::ShipStages, ripetuto qui per non includere gli oggetti). */
constexpr int32 EyeShipAllStages = 5;
class UPointLightComponent;
class UEyeMesh;

/** Un blocco della nave, in coordinate della nave (x lungo, y largo, z alto). */
struct FEyeShipVox
{
	FIntVector L = FIntVector::ZeroValue;
	uint8 T = 0;
};

struct FEyeBaseObject
{
	uint8 Type = 0;            // EyeItems::EBlueprint
	FVector Pos = FVector::ZeroVector;
	float Yaw = 0.f;
	USceneComponent* Root = nullptr;
	USceneComponent* Head = nullptr;      // torretta: la testa che gira
	UPointLightComponent* Light = nullptr;
	TArray<UStaticMeshComponent*> Flames;
	TArray<int32> Store;       // cassa
	int32 Ammo = 0;            // torretta
	float Timer = 0.f;
	TWeakObjectPtr<AActor> Target;
	FIntVector Pad = FIntVector::ZeroValue;   // cantiere: l'angolo della piattaforma (voxel); cancello: il piede
	bool bOpen = false;        // cancello aperto / faro acceso a mano
	bool bAlongX = false;      // cancello: l'anta corre lungo X del mondo
	class USpotLightComponent* Spot = nullptr;   // faro
	UStaticMeshComponent* Lens = nullptr;        // faro: il vetro; cancello: la spia
	int32 Shot = 0;            // mitragliera: quale canna
	float FallVel = 0.f;       // senza appoggio cade (la gravita' vale anche per la tua roba)
	float FallCheck = 0.f;
	// (Claude di Simo) LA VITA INVISIBILE: le esplosioni la consumano; a zero il pezzo salta e smette di funzionare (F = ripara)
	float HP = -1.f;           // -1: intero
	bool bBroken = false;
	int8 LookFac = -1;         // la fazione con cui e' stato fatto il modello (torrette)
};

/** EDITOR DELLA NAVE: cosa ha la nave (per il pannello dell editor e per il volo). */
struct FEyeShipStats
{
	int32 Blocks = 0, Armor = 0, HeavyArmor = 0, Cannons = 0, Lasers = 0, Thrusters = 0;
	float SpeedBonus = 0.f;   // 0,3 = +30%
};

UCLASS()
class EYEINTHESKY_API AEyeTerraBase : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraBase();
	/** (Claude di Manu) UNA NAVE-CASA PER OGNI GENERALE. In rete su ogni computer ci sono piu' AEyeTerraBase: la MIA (la comanda
	 *  questo computer, come da soli) e una COPIA per ogni altro giocatore (NetOwner = il suo PlayerId), che segue la rete.
	 *  Get = la nave che conta adesso: quella di un altro se ci sono sopra, se no la mia. Vedi Terra/EyeShipNet.cpp. */
	static AEyeTerraBase* Get(const UObject* WorldContext);
	static AEyeTerraBase* Mine(const UObject* WorldContext);
	/** La nave-casa di quel giocatore (la mia o la copia); nullptr: qui non c'e' ancora. */
	static AEyeTerraBase* Of(const UObject* WorldContext, int32 PlayerId);
	/** La nave-casa piu' vicina a un punto (l'hangar dove rientra una navetta). */
	static AEyeTerraBase* Near(const UObject* WorldContext, const FVector& At);
	static void All(const UObject* WorldContext, TArray<AEyeTerraBase*>& Out);
	bool IsMine() const { return NetOwner < 0; }
	/** PlayerId del padrone (anche per la mia). */
	int32 GetShipOwnerId() const;
	/** La nave di chi entra: posata su una piazzola (Center: il blocco d'aria al centro, appena sopra il pavimento). */
	void BuildPadShip(const FIntVector& Center);
	/** Un colpo di questo computer sulla nave di un altro: il buco si vede subito, il danno lo conta lui. */
	void HitCopy(const FVector& At, float Radius);
	/** I buchi in volo: il padrone li manda, le copie li ricevono. */
	void SyncHoles(float Dt);
	TArray<FIntVector> HoleOrder;
	float HoleClock = 0.f;
	int32 HoleSum = -1;
	uint8 HoleSeq = 0, HoleAgain = 0;
	/** Una nave-casa contro l'altra: spinge fuori la sfera dalla scatola dello scafo. */
	bool PushHull(FVector& Center, float Radius) const;
	/** P e' dentro o addosso alla nave posata? */
	bool InParked(const FVector& P, float Margin) const;
	virtual void Tick(float DeltaSeconds) override;

	FVector ObjectSize(int32 Blueprint) const;
	bool CanPlace(int32 Blueprint, const FVector& Ground) const;
	bool Place(int32 Blueprint, const FVector& Ground, float Yaw);
	/** L'oggetto che guardi (entro 2,5 m): indice e scritta [F]. */
	int32 FindUsable(const FVector& Eye, const FVector& Dir, FString& OutPrompt) const;
	void Use(int32 Index, AEyeSurvivor* By);
	bool GetBed(FVector& Out) const;
	bool Has(int32 Blueprint) const;
	bool IsNear(int32 Blueprint, const FVector& P, float Radius) const;
	bool GetObjectLocation(int32 Blueprint, FVector& Out) const;
	const TArray<FEyeBaseObject>& GetObjects() const { return Objects; }

	/** La nave: tappe fatte (0..5) e decollo. */
	int32 GetShipStage() const { return ShipStage; }
	bool IsLaunching() const { return bLaunching; }
	FString ShipStageProblem(const AEyeSurvivor* By) const;
	/** Per le prove: costruisce tutto senza pagare. */
	void DebugBuildShip(const FVector& Ground, float Yaw) { BuildStartShip(Ground, Yaw, EyeShipAllStages); }
	/** La nave che hai gia' (sul tetto del bunker): il cantiere e le prime Stages tappe, senza pagare. */
	void BuildStartShip(const FVector& Ground, float Yaw, int32 Stages);
	/** Il piazzamento senza controlli di distanza (per la base di partenza). */
	void PlaceFree(int32 Blueprint, const FVector& Ground, float Yaw);
	/** (Claude di Simo) i pezzi della base sono solidi: spinge fuori una sfera. */
	bool PushObjects(FVector& Center, float Radius) const;
	/** Un modello di Tools/costruzioni_blender.py attaccato a Parent. */
	class UStaticMeshComponent* Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At = FVector::ZeroVector, const FQuat& Rot = FQuat::Identity);
	void CostruzioniTest(float Dt);
	void DebugLaunch(AEyeSurvivor* By) { Launch(By); }
	/** Per le prove: come premere L in plancia. */
	void DebugLand() { if (bFlying) { bLanding = true; bAutopilot = false; } }
	// SPAZIO (Space/EyeTerraSpace): dove e' la nave in volo, e i comandi delle prove
	FVector GetShipOffset() const { return ShipOffset; }
	FVector GetShipVelocity() const { return ShipVel; }
	void DebugSetShipOffset(const FVector& O) { ShipOffset = O; ShipVel = FVector::ZeroVector; }
	/** (Claude di Manu) -EyeSalitaTest: la nave sale di Dz (il resto del volo va avanti normale). */
	void DebugClimb(float Dz) { ShipOffset.Z += Dz; if (ShipVel.Z < 0.f) { ShipVel.Z = 0.f; } }
	void DebugSetHyper(bool b);
	/** (Claude di Manu) J IN PLANCIA: con un pianeta davanti prende la rotta (il muso ci va da solo, i motori si caricano, si parte);
	 *  se no accende o spegne la corsa. false: non c'e' nessuna meta da raggiungere. */
	bool TakeRoute(AEyeSurvivor* By);
	void DropRoute(AEyeSurvivor* By, const TCHAR* Why);
	int32 GetRoute() const { return RouteTo; }
	void DebugSetThirdPerson(bool b) { bThirdPerson = b; }
	/** (Edward) al timone in prima persona (V): guidi dalla plancia vera, quella di blocchi nella prua. */
	bool IsCockpitView() const { return bFlying && bSeated && !bThirdPerson && !bWrecking; }
	void DebugStandUp(AEyeSurvivor* By) { StandUp(By); }
	void DebugSitDown(AEyeSurvivor* By) { SitDown(By); }
	void DebugSetShipYaw(float Y) { ShipYaw = Y; MakeShipQuat(); }
	void DebugSetShipPitch(float P) { ShipPitch = P; MakeShipQuat(); }
	bool GetShipCabin(FVector& OutPos, FRotator& OutLook) const;
	/** (Edward) Gli occhi del pilota seduto, adesso, in volo (si muovono con la nave: la vista in plancia ci resta attaccata). */
	bool GetPilotEye(FVector& OutPos) const;
	/** (Claude di Simo) Dove si rinasce: in plancia, un passo dietro la consolle, se la nave e' costruita e non distrutta. */
	bool GetRespawnSpot(FVector& OutPos, float& OutYaw) const;
	/** (Claude di Simo) il sedile della cabina di guida: il pavimento sotto e l'orientamento (la prua). */
	const FEyeCockpit& GetCockpit() const { return Cockpit; }
	bool GetSeat(FVector& OutFloor, FQuat& OutRot) const;
	/** Un punto della nave, in voxel locali (x verso la prua, y dal lato della porta, z dal fondo), nel mondo. */
	FVector ShipPoint(const FVector& U) const { return ShipLocal(U); }
	/** Dove stare in una stanza della nave (0 macchine, 1 officina, 2 soggiorno, 3 cucina, 4 camera, 5 plancia, 6 fuori). */
	bool GetShipRoom(int32 Room, FVector& OutPos, FRotator& OutLook) const;
	/** Il ragno sta costruendo o riparando la nave? (percentuale) */
	bool IsShipWorking() const { return bShipWork; }
	int32 GetShipWorkPercent() const;
	int32 GetShipDamage() const { return ShipDamage; }
	/** Lo scafo della nave in volo (0..100): schianti e cannonate lo consumano; a 0 la nave precipita. */
	/** La sagoma per l'HUD (Terra/EyeVehicleHud.cpp). */
	void FillRide(struct FEyeRideInfo& I) const;
	float HelmShotAt = -100.f;   // l'ultimo colpo delle armi di prua
	float GetShipHull() const { return ShipHull; }
	/** (Claude di Simo) lo SCUDO: sopra lo scafo; finche' regge i colpi non fanno danni (si ricarica dopo 4 s senza colpi). */
	float GetShipShield() const { return ShipShield; }
	/** Il colpo lo prende lo scudo? (lampo azzurro; true = scafo e blocchi salvi). */
	bool ShieldTakes(float Amount, const FVector& At);
	/** (Claude di Simo) Il mercante spaziale ripara lo scafo (in volo; non se sta gia' precipitando). Torna quanto ha riparato. */
	float RepairHull(float Amount) { if (bWrecking) { return 0.f; } const float W = ShipHull; ShipHull = FMath::Min(100.f, ShipHull + Amount); return ShipHull - W; }
	/** La nave e' distrutta e sta precipitando. */
	bool IsWrecking() const { return bFlying && bWrecking; }
	/** Un colpo alla nave in volo (lo conta solo il computer che la guida). */
	/** bCollision: urto o schianto (asteroidi, suolo): non fa esplodere la nave nello spazio, la fa precipitare e il ragno la ripara. */
	void DamageShip(float Amount, const FVector& At, bool bCollision = false);
	/** SPAZIO (Space/EyeSpaceHazards): l'urto con un meteorite, la nave rimbalza via lungo Normal. */
	void SpaceImpact(const FVector& Normal, float Push);
	/** Quanto e' grande la nave (raggio in uu, per gli urti nello spazio). */
	float GetShipRadius() const;
	/** FASE D: i motori (la poppa, sala macchine e ugelli): 1 interi, 0 distrutti. Pochi motori = lenta e perde quota. */
	float GetEngineHealth() const { return EngineBase > 0 ? FMath::Clamp((float)EngineNow / (float)EngineBase, 0.f, 1.f) : 1.f; }
	/** Le prove: una cannonata sul fianco, poi il ragno ripara. */
	void DebugDamageShip();

	// --- La nave-casa in volo: la guidi dalla plancia, o la lasci all'autopilota e giri per casa ---
	bool IsFlying() const { return bFlying; }
	bool IsAutopilot() const { return bAutopilot; }
	bool IsPiloting() const { return bSeated; }
	bool IsLanding() const { return bLanding; }
	float GetShipSpeed() const { return ShipVel.Size(); }
	float GetShipAltitude() const;
	/** SPAZIO LIBERO: riscendendo la nave (e chi c'e' sopra) va dal punto della sfera al suo posto nel mondo a blocchi. */
	void OrbitShift(const FVector& Pivot, const FVector& NewPivot, const FQuat& Rot);
	/** Sei dentro la nave in volo? OutOffset = di quanto si e' spostata dal posto in cui era (i suoi blocchi sono li'). */
	bool IsAboard(const FVector& WorldFeet, FVector& OutOffset) const;
	const TMap<FIntVector, uint8>& GetShipCells() const { return ShipCells; }

	// --- La nave gira (imbardata): coordinate "del decollo" (quelle dei blocchi) <-> mondo ---
	/** Un punto in coordinate del decollo (es. GetShipCabin, ShipPoint) -> dove e' ora nel mondo. */
	FVector FlyPoint(const FVector& LaunchPos) const;
	/** Un punto del mondo -> coordinate del decollo. */
	FVector FlyLocal(const FVector& World) const;
	/** La rotazione della nave in volo: imbardata, beccheggio (prua su/giu') e rollio (in virata). */
	FQuat GetShipQuat() const { return ShipQuat; }
	float GetShipYaw() const { return ShipYaw; }
	float GetShipPitch() const { return ShipPitch; }
	/** Solo l'imbardata (chi cammina dentro: la velocita' si gira con questa, la gravita' resta "il pavimento"). */
	FQuat GetShipYawQuat() const { return FRotator(0.f, ShipYaw, 0.f).Quaternion(); }
	/** L'inclinazione della nave nel mondo (beccheggio + rollio, senza l'imbardata): chi e' a bordo si inclina con lei. */
	FQuat GetShipTilt() const { return bFlying ? ShipQuat * GetShipYawQuat().Inverse() : FQuat::Identity; }
	/** Ipervelocita' (J in plancia). */
	bool IsHyper() const { return bFlying && bHyper; }
	/** Seduto in plancia: terza persona (V cambia). */
	bool IsThirdPerson() const { return bThirdPerson; }
	/** (Claude di Manu) LE TELECAMERE DELLA NAVE: alla guida in prima persona si guarda da una telecamera
	 *  (0 plancia, 1 prua, 2 sotto, 3 poppa); V le cambia, poi la vista da fuori. Il nome va nel riquadro dello schermo. */
	int32 GetShipCam() const { return ShipCamIdx; }
	const TCHAR* GetShipCamName() const;
	FRotator GetShipCamTurn() const;
	/** Il centro della nave nel mondo e il suo davanti. */
	FVector GetShipCenter() const;
	/** (Claude di Manu) La scatola della nave posata (mondo): i suoi blocchi hanno i cubetti piu' piccoli e l'onda di luce (MPC_Planet NaveA/NaveB). */
	bool GetParkedBox(FVector& Min, FVector& Max) const;
	FVector GetShipForward() const;
	/** Chi e' seduto in plancia (su questo computer). */
	AEyeSurvivor* GetPilot() const { return bSeated ? Rider.Get() : nullptr; }

	// --- RETE: la nave la muove il computer di chi la guida; gli altri la copiano ---
	/** Lo stato della nave da mandare agli altri. */
	FEyeNetShip MakeNetShip() const;
	/** Lo stato arrivato dalla rete (chi non la guida). */
	void ApplyNetShip(const FEyeNetShip& S);
	/** Questo computer muove la nave (da soli: sempre). */
	bool IsShipOwner() const;

	// --- IL VELIERO DELLE STELLE (Terra/EyeShipVoyage.cpp) ---
	/** L'energia stellare (0..100): le vele la raccolgono, la spinta e il salto la spendono. */
	float GetEnergy() const { return Energy; }
	/** (Claude di Simo) la luce che prendono le vele (0 ombra, 1 come sulla Terra di giorno). */
	float GetSailLight() const { return SailLight; }
	/** Il salto oltre la luce: carica (0..1, J tenuto), in corso, verso quale pianeta. */
	float GetWarpCharge() const { return WarpCharge; }
	bool IsWarping() const { return WarpTime >= 0.f; }
	float GetWarpTime() const { return WarpTime; }
	int32 GetWarpTarget() const { return WarpTarget; }
	/** SISTEMA: quanto dura il salto (2,6 s il vecchio salto; di piu' il VIAGGIO fra i pianeti, che si vede tutto). */
	float GetWarpLength() const { return WarpLength; }
	/** SISTEMA: il viaggio vero (non il salto corto della chiamata K). */
	bool IsVoyage() const { return WarpTime >= 0.f && WarpLength > 3.f; }
	/** Quanto si allarga la vista (velocita', salto): per la camera. */
	float GetFovKick() const { return FovKick; }
	/** DI UN PELO: un meteorite schivato per poco, a tutta velocita' (Space/EyeSpaceHazards). */
	void NearMissBoost() { Energy = FMath::Min(100.f, Energy + 5.f); ShipVel += GetShipForward() * 2500.f; }
	/** K a piedi: la nave vola da te col pilota automatico e si posa accanto. */
	void CallShip(AEyeSurvivor* By);
	bool IsComing() const { return bSummoned; }
	/** L'editor della nave (N, nave posata): voli intorno, metti e togli blocchi. */
	bool IsEditing() const { return bEditing; }
	void ToggleEditor(AEyeSurvivor* By);
	/** (Claude di Simo) SALVA (G nell'editor): la nave com'e' ora diventa quella predefinita, su questo computer
	 *  (Saved/EyeNavePredefinita.sav): torna anche dopo "nuova partita". */
	void SaveDefaultDesign(AEyeSurvivor* By);
	/** Da quanti secondi e' stata salvata (per la scritta nell'editor). */
	float GetDefaultSavedAgo() const { return Time - DefaultSavedAt; }
	/** (Claude di Simo) I MODELLI DELLA NAVE: tre modelli salvati (Saved/EyeNaveModello1..3.sav). 6-7-8 nell'editor montano il
	 *  modello sulla nave (e lo fanno diventare la nave predefinita: le partite nuove partono da li'); G salva nel modello scelto. */
	void SwitchShipSlot(int32 Slot, AEyeSurvivor* By);
	void ApplyShipLayout(const TArray<FEyeNetShipEdit>& InPieces);
	int32 GetShipSlot() const { return ShipSlot; }
	int32 GetShipCustomNum() const { return ShipCustom.Num(); }
	bool IsShipSlotUsed(int32 Slot) const;
	float GetSlotChangedAgo() const { return Time - SlotChangedAt; }
	bool WasSlotEmpty() const { return bSlotWasEmpty; }
	int32 GetEditBlock() const;
	FString GetEditBlockName() const;
	bool GetEditGhost(FVector& OutPos, bool& bOutRemove) const;
	/** EDITOR: le categorie (SCAFO, DIFESA, ARMI, PROPULSORI, ARREDO) e i pezzi della categoria scelta. */
	int32 GetEditCategory() const { return EditCat; }
	static int32 NumEditCategories();
	static const TCHAR* EditCategoryName(int32 Cat);
	void GetEditPieces(int32 Cat, TArray<FString>& OutNames, TArray<FString>& OutDesc, TArray<uint8>& OutBlocks) const;
	int32 GetEditPickInCat() const { return EditPickInCat; }
	FEyeShipStats GetShipStats() const;
	/** Per le prove (-EyeEditorTest): mette sul ponte cannoni, laser, propulsori e corazza, e sceglie ARMI. */
	void DebugEditorFill();
	/** Per le prove: il salto verso un pianeta, senza J ne' energia. */
	void DebugWarp(int32 Target) { if (bFlying) { WarpTime = 0.f; WarpTarget = Target; WarpLength = VoyageLength(Target); bWarpJumped = false; } }
	int32 GetSailCount() const { return Sails.Num(); }
	/** Una cannonata pirata nella nave in volo: i blocchi saltano via (la mesh si rifa'). */
	void BlastShip(const FVector& WorldPos, float Radius);
	/** (Claude di Simo) un'esplosione vicino ai pezzi della base (torrette, fari, cancelli...): consuma la loro vita. */
	void BlastObjects(const FVector& Center, float Radius, float Damage);
	/** (Claude di Simo) Una pallottola nemica da A a B: prende un pezzo della base? (lo rovina; OutHit dove) */
	bool ShotObjects(const FVector& A, const FVector& B, float Damage, FVector& OutHit);
	/** (Claude di Simo) I pezzi rotti restano rotti: Saved/EyeBaseRotti.sav (tipo e posizione), rimessi quando la base rinasce. */
	void SaveBrokenObjects() const;
	void LoadBrokenObjects();
	float BrokenLoadTimer = 4.f;   // si caricano poco dopo l'inizio (quando la base c'e')
	static float ObjectMaxHP(uint8 Type);
	void BreakObject(FEyeBaseObject& O);
	void RepairObject(FEyeBaseObject& O);

	// --- IL MEGAZORD (Terra/EyeWingShip.cpp): le navi personali si agganciano ai fianchi della nave-casa in volo ---
	/** I blocchi della nave com'e' di serie (tutte le tappe), in voxel della nave. */
	void GetDefaultShipBlocks(TMap<FIntVector, uint8>& Out) const;
	/** Dove sta (centro e rotazione nel mondo) una nave agganciata al posto Slot (0..3). Falso: la nave-casa non vola. */
	bool GetDockTransform(int32 Slot, FVector& OutCenter, FQuat& OutRot) const;
	/** Si puo' agganciare adesso (in volo, non in atterraggio, non relitto)? */
	bool CanDock() const { return bFlying && !bLanding && !bWrecking; }
	bool IsDocked(int32 Slot) const { return Slot >= 0 && Slot < 4 && ((DockMask >> Slot) & 1); }
	int32 GetDockedCount() const;
	/** Il fianco (in voxel della nave) di un posto: -34, +34, -68, +68. */
	static int32 DockOffsetY(int32 Slot) { return (Slot % 2 == 0 ? -1 : 1) * 34 * (Slot / 2 + 1); }
	/** ARREMBAGGIO COME IL MEGAZORD: una nave nemica agganciata al posto Slot (0..1) con i SUOI blocchi
	 *  (voxel come quelli della nave del megazord, il posto lo aggiunge qui). nullptr: si stacca. */
	void SetDockSource(int32 Slot, const TMap<FIntVector, uint8>* Cells);
	/** Il posto e' preso (nave agganciata, in aggancio o nave nemica coi rampini)? */
	bool IsSlotTaken(int32 Slot) const;

	void DebugNetCheck(FString& Out) const;
private:
	int32 NetOwner = -1;          // di chi e' la copia (-1: e' la mia)
	int32 NetFac = 0;
	bool bNetStamped = false;     // copia posata: i suoi blocchi sono nel mondo di questo computer
	FQuat NetTurn = FQuat::Identity;   // dallo spazio del padrone al mio (uno in orbita, l'altro no)
	int32 ShipSpace = -1;         // la mia: in che spazio vola (AEyeTerraSpace::FreePlanet)
	float NetBeat = 0.f;
	mutable FBox ParkBox = FBox(ForceInit);
	mutable FIntVector ParkKey = FIntVector::ZeroValue;
	mutable int32 ParkN = -1;
	bool LocalAboard() const;
public:
	/** (Claude di Manu) su che nave sono adesso: subito, senza aspettare il prossimo fotogramma (dopo un teletrasporto o scesi dalla navetta). */
	static void RefreshHere(const AEyeSurvivor* Me);
private:
	void UpdateFleet(float Dt);
	void TickCopy(float Dt);
	void StampCopy(bool bOn);
	void SyncDocks();
	void MergeDock(int32 Slot, bool bOn);
	void RecalcShipBounds();
	uint8 DockMask = 0;
	TMap<FIntVector, uint8> DockAdded[4];     // i blocchi che ogni nave agganciata aggiunge (coordinate del decollo)
	TMap<FIntVector, uint8> DockRemoved[4];   // i pezzi di murata tolti per le passerelle (da rimettere)
	TMap<FIntVector, uint8> DockSource[4];    // arrembaggio: i blocchi della nave nemica (vuoto = nave del megazord)
	uint8 PirateMask = 0;
	FIntVector MeshMin = FIntVector::ZeroValue;
	// --- IL VELIERO DELLE STELLE ---
	void UpdateVoyage(float Dt, AEyeSurvivor* Me, bool bOwner);
	void UpdateWarp(float Dt, AEyeSurvivor* Me, bool bOwner);
	void UpdateSails(float Dt);
	void BuildSails();
	void ClearSails();
	void UpdateEditor(float Dt);
	void UpdateHelmGuns(float Dt, AEyeSurvivor* Me);
	
	/** Nello spazio guardi un pianeta: J tenuto e' il salto (non l'ipervelocita'). */
	bool WarpAimed() const;
	float SailLight = 1.f;
	float Energy = 100.f;   // FACILE: si parte col pieno
	int32 RouteTo = -1;       // la meta mentre il muso si allinea e i motori si caricano
	float RouteT = 0.f;
	float WarpCharge = 0.f;
	float WarpTime = -1.f;
	int32 WarpTarget = 0;
	float WarpLength = 2.6f;   // SISTEMA
	float VoyageLength(int32 Target) const;
	bool bWarpJumped = false;
	float FovKick = 0.f;
	float SailOpen = 0.f;
	bool bSummoned = false;
	TWeakObjectPtr<AEyeSurvivor> Summoner;
	FVector SummonSpot = FVector::ZeroVector;
	bool bEditing = false;
	float DefaultSavedAt = -100.f;   // (Claude di Simo) quando e' stato premuto SALVA
	int32 ShipSlot = 0;              // (Claude di Simo) il modello della nave scelto (0..2)
	bool bShipSlotRead = false;
	float SlotChangedAt = -100.f;
	bool bSlotWasEmpty = false;
	float EditOpenTime = -10.f;
	float EditCloseTime = -10.f;   // lo stesso N che chiude non deve riaprire (il giocatore legge i tasti dopo la nave)
	TWeakObjectPtr<AEyeSurvivor> Editor;
	int32 EditPick = 0;
	int32 EditCat = 0, EditPickInCat = 0;
	float ThrusterFx = 0.f;
	// (Claude di Simo) I MODELLI VERI di cannoni, laser e propulsori: pezzi montati sui loro blocchi, rivolti fuori dalla nave
	UPROPERTY() TObjectPtr<USceneComponent> MountRoot;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MountParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MountGlows;   // le luci dentro gli ugelli
	uint32 MountSig = 0;
	int32 MountN = -1;
	float MountTimer = 0.f;
	float ThrustGlow = 0.f;
	TMap<FIntVector, uint8> MountStyle;   // lo stile scelto per ogni arma o motore (0: della tua fazione)
	int32 ShipEditVer = 0, ShipEditSent = -1;   // (Claude di Simo) l'editor cambiato: va salvato e mandato
	uint32 NetEditSig = 0;
	void SyncShipEdits();
	void SaveShipDesign() const;
	void LoadShipDesign();
	int32 EditStyle = 0;
	int32 LastAutoStyle = 1;   // (Claude di Simo) lo stile "della fazione della nave" deciso per ultimo (1 Seguaci, 2 Fedeli, 3 Fnord)
	int32 MountSkipped = 0;
	float MountRetry = 0.f;
	void UpdateMountModels(float Dt);
	// (Claude di Manu) L'ASPETTO DELLA NAVE COMPATTA (Terra/EyeShipLook.cpp): i modelli Blender della fazione
	// (occhio, ali, anelli, zampe, motori), la navetta nell'hangar, le armi appese in armeria
	// Ogni pezzo e' SOLIDO (spinge fuori chi cammina, la navetta e le altre navi: EyeSolid::PushOut) e DISTRUTTIBILE:
	// ha la sua vita, i colpi e le esplosioni la tolgono, finita la vita (o rotto lo scafo dove e' attaccato) si stacca e cade.
	struct FLookPart
	{
		int32 Comp = -1;            // indice in LookParts
		uint8 Shape = 0;            // 0 scatola (le misure del modello), 1 anello attorno all'asse X
		float HP = 1.f, MaxHP = 1.f;
		FIntVector Anchor = FIntVector::ZeroValue;   // il blocco dello scafo che lo tiene (coordinate del progetto)
		bool bAnchor = false;
		bool bGone = false, bFalling = false;
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float FallT = 0.f, Flash = 0.f;
		FBox Box = FBox(ForceInit);   // la forma solida, nelle misure del pezzo
	};
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> LookParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LookSpin;   // gli anelli d'oro che girano
	UPROPERTY() TObjectPtr<UPrimitiveComponent> LookShuttle;         // la navetta a cubetti nell'hangar
	TArray<FLookPart> LookInfo;
	int32 LookFac = -1;
	TSet<FIntVector> WalkSolids, ShuttleSolids, SeatSolids;   // (Claude di Manu) vedi GetWalkSolids
	void RefreshWalkSolids();
	uint32 LookSig = 0;
	float LookTimer = 0.f;
	void UpdateShipLook(float Dt);
	void BreakLook(int32 i, bool bFx);
	bool LookSolidAt(const FIntVector& L) const;
	bool LookReadyAt(const FIntVector& L) const;
public:
	/** (Claude di Manu) LA NAVETTA A CUBETTI (12 x 8 x 6 blocchi, muso verso +X, una per fazione): quella dell'hangar e la
	 *  nave personale (Terra/EyeWingShip) sono la stessa. */
	static void GetShuttleBlocks(TMap<FIntVector, uint8>& Out, int32 Fac);
	/** Un punto dell'hangar (coordinate della nave) -> mondo, anche in volo; e la direzione del fianco destro (+Y). */
	FVector HangarPoint(const FVector& U) const { return FlyPoint(ShipLocal(U)); }
	FVector HangarSide() const { return (HangarPoint(FVector(18.f, 11.f, 4.f)) - HangarPoint(FVector(18.f, 10.f, 4.f))).GetSafeNormal(); }
	bool IsShuttleHome() const { return LookShuttle && LookShuttle->IsVisible(); }
	/** (Claude di Manu) Quello che dentro la nave non e' un blocco ma ferma chi cammina: la navetta (cubo per cubo) e la cabina di guida.
	 *  Coordinate dei blocchi della nave: il mondo se e' posata, quelle del decollo se vola. Spot = un punto libero vicino, per chi ci si trova dentro. */
	const TSet<FIntVector>& GetWalkSolids() const { return WalkSolids; }
	bool FreeFromSolids(FVector& Feet, const FVector& Half) const;
	/** (Claude di Manu) I pezzi della nave sono solidi: spinge fuori la sfera (Center, Radius). */
	bool PushLook(FVector& Center, float Radius) const;
	/** Il raggio prende un pezzo della nave? Ritorna quale (-1 niente) e a che distanza. */
	int32 RayLook(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist) const;
	/** Un colpo su un pezzo; un'esplosione toglie vita ai pezzi vicini. */
	void HitLook(int32 i, float Damage, const FVector& At);
	void BlastLook(const FVector& At, float Radius, float Damage);
	int32 GetMountPartCount() const { return MountParts.Num(); }
	FVector DebugMountSpot(int32 i) const { return MountParts.IsValidIndex(i) && MountParts[i] ? MountParts[i]->GetComponentLocation() : FVector::ZeroVector; }
	static constexpr int32 NumMountStyles = 6;
	/** (Claude di Simo) Un pezzo dell'editor messo (T) o tolto (0), con lo stile: lo segna, lo salva (chi ospita) e lo manda in rete (bSend: chi e' entrato lo manda a chi ospita). */
	void ApplyShipEdit(const FIntVector& L, uint8 T, uint8 Style, bool bSend);
	static FString MountStyleName(int32 S);
	int32 GetEditStyle() const { return EditStyle; }
	int32 GetAutoStyle() const { return LastAutoStyle; }
private:
	/** EDITOR: le armi messe con l editor (in coordinate della nave), vive nel volo. */
	void GetLiveMounts(TArray<FIntVector>& OutCannons, TArray<FIntVector>& OutLasers, TArray<FIntVector>* OutThrusters = nullptr) const;
	void UpdateThrusterFx(float Dt, bool bBoost);
	FVector EditGhostPos = FVector::ZeroVector;
	bool bEditGhost = false;
	bool bEditRemove = false;
	float HelmGunReady = 0.f;
	int32 HelmGunSide = 0;
	
	FVector NetLastOffset = FVector::ZeroVector;
	float NetAge = 0.f;
	float BlastRemesh = -1.f;
	/** IL RAGNO RIPARA A OGNI COLPO: i blocchi persi in volo (coordinate del decollo) che rimette uno alla volta. */
	TMap<FIntVector, uint8> FlightLost;
	/** GUIDA: la rotta della nave e' sua (A/D, frecce), il mouse guarda libero (ALT: il mouse guida). */
	float HelmYaw = 0.f;
	float HelmPitch = 0.f;
	bool bHelmInit = false;
	bool bHelmFree = false;    // ALT: sguardo libero (Terra/EyeFlightControls)
	bool bHelmMouse = false;   // il pilota guida col mouse: la sua vista e' la prua, non gira con la nave
	bool bHelmBrake = false;
	float FlightFixAcc = 0.f;
	float FlightFixFx = 0.f;
	bool bFlightFixSaid = false;
	void UpdateFlightRepair(float Dt);
	TMap<FIntVector, uint8> ShipCustom;          // l'editor: blocchi messi (tipo) o tolti (0), in coordinate della nave
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sails;
	TArray<FVector> SailBase;                     // per ogni vela: (larghezza, altezza, 0) per l'animazione
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EditGhostMesh;

	FQuat ShipQuat = FQuat::Identity;
	float ShipYaw = 0.f;
	float ShipPitch = 0.f;   // + prua in su
	float ShipRoll = 0.f;    // + si piega a destra
	// (Claude di Manu) IL PESO DELLA NAVE: le velocita' di rotazione (parte e si ferma con inerzia) e l'assetto che cambia quando accelera,
	// frena, va di lato o resta sospesa. Solo FeelPitch/FeelRoll: non spostano la rotta scelta dal pilota.
	float YawSpin = 0.f, PitchSpin = 0.f, RollSpin = 0.f;
	float FeelPitch = 0.f, FeelRoll = 0.f, FeelPitchV = 0.f, FeelRollV = 0.f;
	FVector FeelVel = FVector::ZeroVector;
	void ResetFeel() { YawSpin = PitchSpin = RollSpin = FeelPitch = FeelRoll = FeelPitchV = FeelRollV = 0.f; FeelVel = ShipVel; }
	void UpdateFeel(float Dt, bool bCalm);
	bool bHyper = false;
	/** ShipQuat da imbardata, beccheggio e rollio (rispetto alla prua, che puo' guardare +X o -X). */
	void MakeShipQuat();
	FVector ShipPivot = FVector::ZeroVector;
	bool bThirdPerson = true;
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> LookEyes;   // (Claude di Manu) gli occhi di prua: dalla plancia non si disegnano, coprivano la rotta
	int32 ShipCamIdx = 0;   // (Claude di Manu) la telecamera di guida: di base la plancia, con la cloche e le mani (V: le altre)
	float NetSendClock = 0.f;
	int32 NetLaunchSeq = 0;
	FIntVector LastLandOff = FIntVector::ZeroValue;
	void UpdateShipVisual(float Dt);
	/** (Claude di Simo) la cabina di guida standard al posto del pilota (EyeCockpit). */
	void UpdateCockpit(float Dt);
	FEyeCockpit Cockpit;
	/** Porta con la nave chi ci cammina dentro (il giocatore di questo computer). */
	void CarryAboard(const FVector& OldOffset, const FQuat& OldQuat, float OldYaw);
	void LaunchCells();
	void SendNetShip(float Dt, bool bForce);

	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough = 0.7f, float Metal = 0.f, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void BuildVisual(FEyeBaseObject& O);
	void StampPad(FEyeBaseObject& O);
	/** I blocchi di una tappa (la nave-casa: macchine, officina, soggiorno, cucina, camera, plancia). */
	void ShipStageBlocks(int32 Stage, TArray<FEyeShipVox>& Out) const;
	void ShipStageBlocksRaw(int32 Stage, TArray<FEyeShipVox>& Out) const;
	/** Il ponte di coperta sul dorso, la scala dall'officina, il cassero a poppa (cabina del capitano) e il casseretto sopra. */
	void ShipDeckBlocks(TArray<FEyeShipVox>& Out) const;
	int32 ShipFac = -1;
public:
	/** (Claude di Simo) LE NAVI-CASA DELLE FAZIONI: la fazione di chi possiede la nave (in rete: chi ospita). (Claude di Manu: pubblica, serve alla navetta) */
	int32 GetShipFaction() const;
	/** (Claude di Simo) la fazione della base su cui nasce la nave-casa (prima di costruirla). */
	void SetShipFaction(int32 F) { ShipFac = F; }
private:
	void NaveFotoTest();
	void CittaFotoTest();
	void SottoTest();   // -EyeSottoTest
	void NavettaTest();   // (Claude di Manu) -EyeNavettaTest: si cammina contro la navetta dell'hangar, posati e in volo
	/** Strutture organiche modificabili della fazione. */
	void ShipRigBlocks(TArray<FEyeShipVox>& Out, int32 Fac) const;
public:
	/** Il colore dei blocchi di fuori secondo la fazione (legno -> ferro nero, marmo, osso). */
	static uint8 ShipTint(uint8 T, int32 Fac);
	/** La nave e' piu' corta: il tratto x 25..34 del progetto (il vecchio soggiorno) non c'e'. */
	static bool ShipGap(int32 X) { return X >= 25 && X <= 34; }
private:
public:
	/** Le cose da usare sulla nave (F): carta stellare, armeria, branda, cucina, dispensa, campana, cannocchiale, timone. */
	int32 FindShipSpot(const FVector& Eye, const FVector& Dir, FString& OutPrompt) const;
	void UseShipSpot(int32 Spot, AEyeSurvivor* By);
	/** (Claude di Manu) IL SALTO NELLA BATTAGLIA (Terra/EyeBattleJump.cpp): la nave, con chi la guida, sopra la citta'. */
	bool JumpToBattle(int32 City, AEyeSurvivor* By);
	/** B al timone (nave-casa o navetta): apre il computer di bordo. */
	bool BattleKey(AEyeSurvivor* Me) const;
	void UpdateBattleJump(float Dt);
	int32 JumpCity = -1;
	float JumpT = 0.f, JumpSafe = -1.f;   // JumpSafe: appena arrivati, qualche secondo senza danni
	bool bJumpWing = false;
	bool IsJumpSafe() const { return Time < JumpSafe; }
	/** Per le prove: la nave-casa in volo, qui, con questa prua. */
	void DebugPlace(const FVector& At, float Yaw, float Speed, AEyeSurvivor* Me);
	void DebugFinishShip() { ShipStage = EyeShipAllStages; bShipWork = false; Work.Reset(); ShipDamage = 0; }
private:
	TWeakObjectPtr<AEyeSurvivor> WheelRequest;
	/** Il ragno comincia: una tappa (Stage >= 0) o la riparazione (-1). */
	void StartShipWork(int32 Stage);
	void UpdateShipWork(float Dt);
	void RebuildShipExpected();
	int32 FindShipDamage(TArray<FEyeShipVox>* Out) const;
	int32 RepairCost() const { return FMath::Max(1, (ShipDamage + 7) / 8); }
	void MakeShipTV();
	/** Un punto continuo della nave (voxel locali) -> mondo. */
	FVector ShipLocal(const FVector& U) const;
	void Launch(AEyeSurvivor* By);
	void UpdateLaunch(float Dt);
	void UpdateTurret(FEyeBaseObject& O, float Dt);
	void UpdateWire(FEyeBaseObject& O, float Dt);
	void UpdateSearchlight(FEyeBaseObject& O, float Dt);
	/** Il cancello: scrive i pali e l'anta (chiusa) o la toglie (aperta). */
	void SetGate(FEyeBaseObject& O, bool bOpen);
	/** Voxel della nave in coordinate locali (x lungo, y largo, z alto) -> mondo. */
	FIntVector ShipToWorld(int32 X, int32 Y, int32 Z) const;

	TArray<FEyeBaseObject> Objects;
	int32 ShipStage = 0;
	int32 Shipyard = INDEX_NONE;
	FIntVector ShipOrigin = FIntVector::ZeroValue;
	int32 ShipDirX = 1;   // la nave guarda verso +X o -X del mondo

	bool bLaunching = false;
	float LaunchTime = 0.f;
	FVector LaunchStart = FVector::ZeroVector;
	FVector RiderOffset = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<UEyeMesh> ShipMesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> EngineLight;
	/** (Edward) LA PLANCIA NUOVA anche sulle navi gia' costruite: riscrive i blocchi della prua prima del decollo. */
	
	
	TWeakObjectPtr<AEyeSurvivor> Rider;
	float Time = 0.f;

	// il volo
	void UpdateFlight(float Dt);
	void SitDown(AEyeSurvivor* By);
	void StandUp(AEyeSurvivor* By);
	bool bFlying = false;
	bool bAutopilot = false;
	bool bSeated = false;
	bool bLanding = false;
	bool bLandSeek = false;        // (Claude di Simo) sotto c'era il mare: la nave va da sola alla terra piu' vicina
	FVector LandSeekSpot = FVector::ZeroVector;
	// (Claude di Simo) NON RESTA PIU' BLOCCATA A SCENDERE: se in LandTime non si posa cerca un altro posto (Terra/EyeShipLanding.cpp)
	float LandTime = 0.f;
	int32 LandTries = 0;
	/** Un posto libero e quasi piano per la nave attorno a Near (da MinRing in poi). Il centro della nave, a terra. */
	bool FindLandingSpot(const FVector& Near, float MinDist, FVector& Out) const;
	void LandWatchdog(float Dt);
	/** Il mondo sotto la nave e' caricato? Se no non ci si posa (il vuoto non caricato sembra terra). */
	bool IsGroundLoaded() const;
	void AtterraTest(float Dt);
	bool bCeilingSaid = false;
	/** Si posa: i blocchi tornano nel mondo dove la nave e' arrivata. */
	bool TouchesGround(const FIntVector& Off) const;
	void Land(const FIntVector& Off, bool bWreck = false);
	// ATTERRAGGIO VERO (Terra/EyeShipLanding.cpp): toccato qualcosa, schiaccia quello che sta sopra il suolo vero
	// (alberi, palazzi, massi) e continua a scendere; falso = e' sul suolo vero, si posa
	bool CrushLanding(const FIntVector& Off);
	int32 LandPadZ = INT_MIN;
	FIntPoint LandPadAt = FIntPoint::ZeroValue;
	float LastCrushSfx = -10.f;

	// schianti e scafo
	float ShipHull = 100.f;
	float ShipShield = 100.f;
	float ShieldDelay = 0.f;   // dopo un colpo: fra quanto si ricarica
	/** FASE D: i blocchi dei motori al decollo (in coordinate del mondo, come ShipCells) e quanti ne restano. */
	TSet<FIntVector> EngineKeys;
	int32 EngineNow = 0;
	int32 EngineBase = 0;
	bool bEngineWarned = false;
	bool bWrecking = false;
	bool bLastLandWreck = false;
	float FlySpeed = 0.f;          // la velocita' lungo la prua che tiene il pilota (W/S)
	float CrashCooldown = 0.f;
	float WarnTimer = 0.f;
	float WreckTimer = -1.f;
	float ControlFix = -1.f;   // il ragno sta riparando i comandi (secondi che mancano)
	/** I punti della pelle esterna della nave (coordinate del decollo): toccano il mondo? */
	TArray<FVector> SkinPts;
	int32 CountShipHits(FVector& OutAt) const;
	void StartWreck(bool bCollision = false);
	float HullFixDelay = -1.f;   // dopo un urto: fra quanto il ragno comincia a rattoppare lo scafo
	float InsideTime = 0.f;   // da quanto la nave e' dentro il pianeta (poi il ragno la tira fuori)
	/** Dopo lo schianto finale: il relitto si spacca e il ragno comincia a ripararlo. */
	void WreckAftermath();
	FVector ShipOffset = FVector::ZeroVector;   // quanto si e' mossa la nave dal cantiere
	FVector ShipVel = FVector::ZeroVector;
	FVector AutoDir = FVector::ZeroVector;
	FIntVector ShipMin = FIntVector::ZeroValue, ShipMax = FIntVector::ZeroValue;
	// (Claude di Manu) LA PISTA DEGLI INCROCIATORI (Terra/EyeDeckLanding.cpp): 0 no, 1 scende, 2 posata, 3 risale
	int32 PadPhase = 0, PadCap = -1, PadCells = 0;
	float PadT = 0.f, PadHint = -10.f, PadSync = 0.f, PadRelYaw = 0.f;
	FVector PadLocal = FVector::ZeroVector;
	TWeakObjectPtr<class AEyeSpacePirateShip> PadStamp;
	FVector PadOffset(const class AEyeSpacePirateShip& D, float Yaw) const;
	bool UpdatePad(float Dt, class AEyeSurvivor* R);
	void SyncPad(float Dt);
	void LeavePad();
public:
	/** La nave-casa atterra sulla pista dell'incrociatore Cap (il ponte c'e' gia'). */
	bool LandOnDeck(int32 Cap, class AEyeSurvivor* By);
	/** Posata su una pista: i suoi blocchi sono nella griglia del ponte (si cammina in quella). */
	bool IsOnPad() const { return PadStamp.IsValid(); }
	int32 GetPadPhase() const { return PadPhase; }
private:
	TMap<FIntVector, uint8> ShipCells;          // i blocchi della nave, dove erano al decollo
	float SpaceTimer = 0.f;

	// il cantiere del ragno
	TArray<FEyeShipVox> Work;
	bool bShipWork = false;
	int32 WorkStage = -1;
	int32 WorkTotal = 1;
	int32 WorkDone = 0;
	float WorkAcc = 0.f;
	float WorkFx = 0.f;
	TMap<FIntVector, uint8> ShipExpected;
	int32 ShipDamage = 0;
	float DamageTimer = 0.f;
	UPROPERTY() TObjectPtr<USceneComponent> ShipTV;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> ShipLights;
};
