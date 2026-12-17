// EYE IN THE SKY - TERRA: la tua base.
//
// Quello che costruisci col tasto B (i blocchi li scrive direttamente il
// sopravvissuto nel mondo; qui ci sono gli OGGETTI):
//  - FALO': luce, calore; [F] cuoce tutta la carne.
//  - LETTO: e' dove ti svegli quando muori; [F] dormi (di notte salti al
//    mattino, ma fame e sete scendono).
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
#include "EyeTerraBase.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;

/** Tutte le tappe della nave (EyeItems::ShipStages, ripetuto qui per non includere gli oggetti). */
constexpr int32 EyeShipAllStages = 5;
class UPointLightComponent;
class UProceduralMeshComponent;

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
};

UCLASS()
class EYEINTHESKY_API AEyeTerraBase : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraBase();
	static AEyeTerraBase* Get(const UObject* WorldContext);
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
	void DebugLaunch(AEyeSurvivor* By) { Launch(By); }
	/** Per le prove: come premere L in plancia. */
	void DebugLand() { if (bFlying) { bLanding = true; bAutopilot = false; } }
	// SPAZIO (Space/EyeTerraSpace): dove e' la nave in volo, e i comandi delle prove
	FVector GetShipOffset() const { return ShipOffset; }
	FVector GetShipVelocity() const { return ShipVel; }
	void DebugSetShipOffset(const FVector& O) { ShipOffset = O; ShipVel = FVector::ZeroVector; }
	void DebugStandUp(AEyeSurvivor* By) { StandUp(By); }
	void DebugSetShipYaw(float Y) { ShipYaw = Y; MakeShipQuat(); }
	void DebugSetShipPitch(float P) { ShipPitch = P; MakeShipQuat(); }
	bool GetShipCabin(FVector& OutPos, FRotator& OutLook) const;
	/** Un punto della nave, in voxel locali (x verso la prua, y dal lato della porta, z dal fondo), nel mondo. */
	FVector ShipPoint(const FVector& U) const { return ShipLocal(U); }
	/** Dove stare in una stanza della nave (0 macchine, 1 officina, 2 soggiorno, 3 cucina, 4 camera, 5 plancia, 6 fuori). */
	bool GetShipRoom(int32 Room, FVector& OutPos, FRotator& OutLook) const;
	/** Il ragno sta costruendo o riparando la nave? (percentuale) */
	bool IsShipWorking() const { return bShipWork; }
	int32 GetShipWorkPercent() const;
	int32 GetShipDamage() const { return ShipDamage; }
	/** Lo scafo della nave in volo (0..100): schianti e cannonate lo consumano; a 0 la nave precipita. */
	float GetShipHull() const { return ShipHull; }
	/** La nave e' distrutta e sta precipitando. */
	bool IsWrecking() const { return bFlying && bWrecking; }
	/** Un colpo alla nave in volo (lo conta solo il computer che la guida). */
	void DamageShip(float Amount, const FVector& At);
	/** Le prove: una cannonata sul fianco, poi il ragno ripara. */
	void DebugDamageShip();

	// --- La nave-casa in volo: la guidi dalla plancia, o la lasci all'autopilota e giri per casa ---
	bool IsFlying() const { return bFlying; }
	bool IsAutopilot() const { return bAutopilot; }
	bool IsPiloting() const { return bSeated; }
	bool IsLanding() const { return bLanding; }
	float GetShipSpeed() const { return ShipVel.Size(); }
	float GetShipAltitude() const;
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
	/** Il centro della nave nel mondo e il suo davanti. */
	FVector GetShipCenter() const;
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
	/** Il salto oltre la luce: carica (0..1, J tenuto), in corso, verso quale pianeta. */
	float GetWarpCharge() const { return WarpCharge; }
	bool IsWarping() const { return WarpTime >= 0.f; }
	float GetWarpTime() const { return WarpTime; }
	int32 GetWarpTarget() const { return WarpTarget; }
	/** Quanto si allarga la vista (velocita', salto): per la camera. */
	float GetFovKick() const { return FovKick; }
	/** K a piedi: la nave vola da te col pilota automatico e si posa accanto. */
	void CallShip(AEyeSurvivor* By);
	bool IsComing() const { return bSummoned; }
	/** L'editor della nave (N, nave posata): voli intorno, metti e togli blocchi. */
	bool IsEditing() const { return bEditing; }
	void ToggleEditor(AEyeSurvivor* By);
	int32 GetEditBlock() const;
	FString GetEditBlockName() const;
	bool GetEditGhost(FVector& OutPos, bool& bOutRemove) const;
	/** Per le prove: il salto verso un pianeta, senza J ne' energia. */
	void DebugWarp(int32 Target) { if (bFlying) { WarpTime = 0.f; WarpTarget = Target; bWarpJumped = false; } }
	int32 GetSailCount() const { return Sails.Num(); }
	/** Una cannonata pirata nella nave in volo: i blocchi saltano via (la mesh si rifa'). */
	void BlastShip(const FVector& WorldPos, float Radius);

private:
	// --- IL VELIERO DELLE STELLE ---
	void UpdateVoyage(float Dt, AEyeSurvivor* Me, bool bOwner);
	void UpdateWarp(float Dt, AEyeSurvivor* Me, bool bOwner);
	void UpdateSails(float Dt);
	void BuildSails();
	void ClearSails();
	void UpdateEditor(float Dt);
	void UpdateHelmGuns(float Dt, AEyeSurvivor* Me);
	void CheckRefit();
	/** Nello spazio guardi un pianeta: J tenuto e' il salto (non l'ipervelocita'). */
	bool WarpAimed() const;
	float Energy = 60.f;
	float WarpCharge = 0.f;
	float WarpTime = -1.f;
	int32 WarpTarget = 0;
	bool bWarpJumped = false;
	float FovKick = 0.f;
	float SailOpen = 0.f;
	bool bSummoned = false;
	TWeakObjectPtr<AEyeSurvivor> Summoner;
	FVector SummonSpot = FVector::ZeroVector;
	bool bEditing = false;
	float EditOpenTime = -10.f;
	TWeakObjectPtr<AEyeSurvivor> Editor;
	int32 EditPick = 0;
	FVector EditGhostPos = FVector::ZeroVector;
	bool bEditGhost = false;
	bool bEditRemove = false;
	float HelmGunReady = 0.f;
	int32 HelmGunSide = 0;
	bool bRefitChecked = false;
	float BlastRemesh = -1.f;
	TMap<FIntVector, uint8> ShipCustom;          // l'editor: blocchi messi (tipo) o tolti (0), in coordinate della nave
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sails;
	TArray<FVector> SailBase;                     // per ogni vela: (larghezza, altezza, 0) per l'animazione
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EditGhostMesh;

	FQuat ShipQuat = FQuat::Identity;
	float ShipYaw = 0.f;
	float ShipPitch = 0.f;   // + prua in su
	float ShipRoll = 0.f;    // + si piega a destra
	bool bHyper = false;
	/** ShipQuat da imbardata, beccheggio e rollio (rispetto alla prua, che puo' guardare +X o -X). */
	void MakeShipQuat();
	FVector ShipPivot = FVector::ZeroVector;
	bool bThirdPerson = true;
	float NetSendClock = 0.f;
	int32 NetLaunchSeq = 0;
	bool bNetFollower = false;
	float ClaimTime = -100.f;
	float NetRetry = 0.f;
	FIntVector LastLandOff = FIntVector::ZeroValue;
	void UpdateShipVisual(float Dt);
	/** Porta con la nave chi ci cammina dentro (il giocatore di questo computer). */
	void CarryAboard(const FVector& OldOffset, const FQuat& OldQuat, float OldYaw);
	void LaunchCells();
	void SendNetShip(float Dt, bool bForce);

	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough = 0.7f, float Metal = 0.f, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void BuildVisual(FEyeBaseObject& O);
	void StampPad(FEyeBaseObject& O);
	/** I blocchi di una tappa (la nave-casa: macchine, officina, soggiorno, cucina, camera, plancia). */
	void ShipStageBlocks(int32 Stage, TArray<FEyeShipVox>& Out) const;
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
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> ShipMesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> EngineLight;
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
	bool bCeilingSaid = false;
	/** Si posa: i blocchi tornano nel mondo dove la nave e' arrivata. */
	bool TouchesGround(const FIntVector& Off) const;
	void Land(const FIntVector& Off, bool bWreck = false);

	// schianti e scafo
	float ShipHull = 100.f;
	bool bWrecking = false;
	bool bLastLandWreck = false;
	float FlySpeed = 0.f;          // la velocita' lungo la prua che tiene il pilota (W/S)
	float CrashCooldown = 0.f;
	float WarnTimer = 0.f;
	float WreckTimer = -1.f;
	/** I punti della pelle esterna della nave (coordinate del decollo): toccano il mondo? */
	TArray<FVector> SkinPts;
	int32 CountShipHits(FVector& OutAt) const;
	void StartWreck();
	/** Dopo lo schianto finale: il relitto si spacca e il ragno comincia a ripararlo. */
	void WreckAftermath();
	FVector ShipOffset = FVector::ZeroVector;   // quanto si e' mossa la nave dal cantiere
	FVector ShipVel = FVector::ZeroVector;
	FVector AutoDir = FVector::ZeroVector;
	FIntVector ShipMin = FIntVector::ZeroValue, ShipMax = FIntVector::ZeroValue;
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
