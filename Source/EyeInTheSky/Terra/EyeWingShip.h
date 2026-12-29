// EYE IN THE SKY - LA NAVE PERSONALE e IL MEGAZORD.
//
// Ogni giocatore ha la sua nave (lo stesso veliero delle stelle, in piccolo equipaggio: uno):
//  - U a piedi: la tua nave scende dal cielo e si ferma accanto a te; F vicino: sali al timone;
//  - al timone: MOUSE prua, W/S, SHIFT spinta, SPAZIO/CTRL su e giu', J ipervelocita', CLIC i cannoni;
//  - F al timone (sul pianeta, non in orbita): ATTERRA DAVVERO. Si raddrizza, scende dritta, schiaccia quello che
//    trova (alberi, palazzi, massi) fino al suolo vero e si posa: i suoi blocchi entrano nel mondo, ci si cammina.
//    F vicino alla nave posata: al timone, i blocchi tornano nave e si riparte (vedi Terra/EyeShipLanding.*);
//  - U al timone vicino alla nave-casa in volo (o U a bordo della nave-casa): la tua nave si AGGANCIA al fianco
//    della nave-casa. I blocchi si uniscono davvero: nasce una nave sola, piu' grande, con le passerelle fra
//    i ponti, che si cammina tutta (MEGAZORD). Piu' navi agganciate: piu' veloce, piu' resistente, piu' cannoni;
//  - U di nuovo (agganciata): ti sganci e riparti al timone della tua nave;
//  - quando la nave-casa del megazord si posa, le navi agganciate si posano accanto a lei, nello stesso modo.
// La nave-casa resta quella di chi ospita (K la chiama); le navi personali viaggiano in rete (AEyeNetState::Wings).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeCockpit.h"
#include "EyeWingShip.generated.h"

class AEyeSurvivor;
class AEyeTerraBase;
class UEyeMesh;
class UPointLightComponent;
namespace EyeLanding { struct FColumn; }

UCLASS()
class EYEINTHESKY_API AEyeWingShip : public AActor
{
	GENERATED_BODY()

public:
	AEyeWingShip();
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override { LeaveDeck(); Super::EndPlay(Reason); }

	/** La nave personale di questo computer (nullptr: mai chiamata). */
	static AEyeWingShip* Mine(const UObject* Ctx);
	/** La nave personale che guida questo giocatore (per la camera da fuori). */
	static AEyeWingShip* PilotedBy(const AEyeSurvivor* S);
	bool IsHyper() const { return bHyper; }
	/** Il pilota si siede (anche dall'arrembaggio: Edward). */
	void SitDownPublic(AEyeSurvivor* By) { SitDown(By); }
	/** (Claude di Manu) LA CAMPAGNA: la navetta che trovi posata sulla pista (Terra/EyeStory.cpp). */
	static AEyeWingShip* ParkForStory(AEyeSurvivor* By, const FVector& Feet, float Yaw);
	/** (Claude di Simo) il richiamo alla capitale: si lasciano i comandi li' dov'e' (il giocatore lo sposta chi chiama). */
	void StandUpPublic(AEyeSurvivor* By);
	/** (Claude di Simo) per la prova -EyeStationTest: il pilota si alza (come col tasto F). */
	void DebugStandUp(AEyeSurvivor* By) { StandUp(By); }
	/** Ogni giorno (dalla nave-casa): i tasti U/F della tua nave e le navi degli altri arrivate dalla rete. */
	static void UpdateAll(AEyeTerraBase* Base);

	/** -1 libera, 0..3 il posto nel megazord. */
	int32 GetDock() const { return Dock; }
	/** PlayerId del padrone (FASE C: "NAVE DI ..." nel telefono). */
	int32 GetOwnerId() const { return OwnerId; }
	bool IsLocalShip() const { return bLocal; }
	bool IsPiloted() const { return bPiloted; }
	FVector GetVelocity() const { return Vel; }
	FVector GetPos() const { return Pos; }
	/** Dove punta il muso (beccheggio, imbardata, rollio): la visuale del pilota ci resta agganciata. */
	FRotator GetRot() const { return Rot; }
	/** (Claude di Simo) V: vista dalla cabina (come la plancia della nave-casa) invece che da fuori. */
	/** (Claude di Simo) posata a terra (per la rinascita accanto alla nave). */
	bool IsLanded() const { return bLanded; }
	/** (Claude di Simo) SCUDO e SCAFO (0..100): lo scudo prende i colpi finche' regge, poi lo scafo; a zero esplode. */
	/** La sagoma per l'HUD (Terra/EyeVehicleHud.cpp). */
	void FillRide(struct FEyeRideInfo& I) const;
	float GetHull() const { return bLocal ? Hull : (float)NetLast.Hull; }
	float GetShield() const { return bLocal ? Shield : (float)NetLast.Shield; }
	/** Si puo' colpire (non agganciata alla nave-casa, non posata: li' i blocchi sono nel mondo). */
	bool CanBeHit() const;
	/** Il punto (mondo) e' dentro i suoi blocchi? */
	bool HitsHull(const FVector& At) const;
	/** Un colpo: se e' di un altro giocatore lo manda al suo computer (rete). */
	void TakeHit(float Amount, const FVector& At);
	/** Il colpo sulla nave di questo computer. */
	void ApplyHit(float Amount, const FVector& At);
	/** (Claude di Simo) la cabina di guida standard: gli occhi del pilota seduto e il sedile (pavimento, orientamento). */
	FVector GetCockpitEye() const;
	const FEyeCockpit& GetCockpit() const { return Cockpit; }
	void GetSeat(FVector& OutFloor, FQuat& OutRot) const;
	bool IsCockpitView() const { return bCockpitView && bPiloted; }
	bool IsNoseCam() const { return bNoseCam; }
	bool WantsCockpitView() const { return bCockpitView; }
	void SetCockpitView(bool b) { bCockpitView = b; }   // (Claude di Simo) la modalita' foto guarda da fuori
	/** (Claude di Simo) il viaggio fra i pianeti della navetta: in corso? (per le prove) */
	bool IsJumping() const { return JumpTime >= 0.f; }
	/** (Claude di Simo) il viaggio della navetta: quanto ne e' passato (0..1; -1 se non viaggia o e' gia' arrivata) e verso dove. */
	float JumpLength = 4.f;   // (Claude di Manu) come la nave-casa: dipende da quanto e' lontano
	float JumpDone() const { return JumpTime >= 0.f ? FMath::Clamp(JumpTime / JumpLength, 0.f, 1.f) : -1.f; }
	/** (Claude di Manu) la rotta presa con J: la meta (-1 nessuna) e quanto sono carichi i motori (0..1). */
	int32 GetRoute() const { return JumpHint; }
	float GetRouteCharge() const { return JumpHint >= 0 ? JumpHold : 0.f; }
	bool TakeRoute(AEyeSurvivor* By);
	int32 GetJumpTarget() const { return JumpTarget; }
	/** (Claude di Simo) prove: comandi come i tasti (V, P, Q/E, viaggio verso un pianeta). */
	void DebugKey(TCHAR Key, AEyeSurvivor* By);
	void DebugJump(int32 Target, AEyeSurvivor* By) { StartJump(Target, By); }
	/** SPAZIO (Space/EyeSpaceHazards): l'urto con un meteorite, la nave rimbalza via lungo Normal. */
	void SpaceImpact(const FVector& Normal, float Push);

	// le prove (EyeSpaceTest)
	static AEyeWingShip* DebugCall(AEyeSurvivor* By, const FVector& At);
	void DebugDock();
	void DebugUndock();
	/** (Claude di Simo) Per le prove: lanciata a questa velocita' (prua nella stessa direzione). */
	FVector GetVelPublic() const { return Vel; }
	bool IsFallingPublic() const { return bFalling; }
	/** (Claude di Manu) ATTERRA sulla pista dell'incrociatore Cap: ci va da sola. false se il ponte non c'e' (ancora). */
	bool StartDeckLanding(int32 Cap, AEyeSurvivor* By);
	/** Su quale incrociatore e' posata (-1 nessuno). */
	int32 GetDeckCap() const { return DeckPhase == 2 ? DeckCap : -1; }
	bool IsDeckBusy() const { return DeckPhase == 1 || DeckPhase == 3; }
	FString DebugDeck() const { return FString::Printf(TEXT("pista %d fase %d da %.1f s, attesa %d, hangar %d, aggancio %d/%d, cade %d, arriva %d, pilotata %d, z %.0f"), DeckCap, DeckPhase, DeckT, AlignCap, HangarPhase, Dock, DockGoal, bFalling ? 1 : 0, bComing ? 1 : 0, bPiloted ? 1 : 0, Pos.Z); }
	/** (Claude di Manu) Posata ferma qui (la pista sul dorso di un incrociatore): niente spinta, aspetta il pilota. */
	void ParkAt(const FVector& P, float Yaw) { Pos = P; Vel = FVector::ZeroVector; Throttle = 0.f; bHyper = false; bAutopilot = false; Rot = FRotator(0.f, Yaw, 0.f); HelmYaw = Yaw; HelmPitch = 0.f; bHelmInit = true; ApplyTransform(); SendNet(0.f, true); }
	/** (Claude di Manu) Il salto nella battaglia: qui, con questa prua e questa velocita', al comando di chi e' seduto. */
	void JumpTo(const FVector& P, float Yaw, float Speed) { Pos = P; Rot = FRotator(0.f, Yaw, 0.f); Vel = Rot.Vector() * Speed; Throttle = Speed; bHyper = bAutopilot = bComing = false; HelmYaw = Yaw; HelmPitch = 0.f; bHelmInit = true; ApplyTransform(); SendNet(0.f, true); }
	void Heal() { Hull = 100.f; Shield = 100.f; }
	/** (Claude di Manu) il filmato del decollo della campagna: la nave sta qui, girata cosi', coi motori che spingono. */
	void StoryPose(const FVector& P, const FRotator& R, const FVector& V) { if (bLanded) { TakeOff(); } Pos = P; Rot = R; Vel = V; Throttle = V.Size(); bHyper = bAutopilot = bComing = false; HelmYaw = R.Yaw; HelmPitch = R.Pitch; bHelmInit = true; ApplyTransform(); }
	void DebugFly(const FVector& V) { Vel = V; Throttle = V.Size(); Rot = V.Rotation(); HelmYaw = Rot.Yaw; HelmPitch = Rot.Pitch; bHelmInit = true; bAutopilot = true; ApplyTransform(); }
	/** -EyeLandTest: la nave personale atterra su una torre (la schiaccia), riparte; poi il megazord si posa. */
	static void UpdateLandTest(AEyeTerraBase* Base);
	/** -EyeBaseTest: le basi delle fazioni, due navi su piazzole diverse, si cammina sulla nave posata. */
	static void UpdateBaseTest(AEyeTerraBase* Base);
	/** -EyeHelmTest: il timone col mouse (stile PlanetSide 2) e la pagina COMANDI, con le foto. */
	static void UpdateHelmTest(AEyeTerraBase* Base);
	/** -EyeHazardTest: nella fascia di meteoriti con una pattuglia (foto dello scanner), poi uno schianto a 300 m/s. */
	static void UpdateHazardTest(AEyeTerraBase* Base);
	/** (Claude di Simo) -EyeWingKeysTest: i comandi della navetta come la nave-casa (V, P, Q/E, viaggio, L). */
	static void UpdateKeysTest(AEyeTerraBase* Base);
	/** (Claude di Simo) -EyeCockpitTest: la cabina standard (nave-casa e navetta), il pilota seduto col visore, con le foto. */
	static void UpdateCockpitTest(AEyeTerraBase* Base);
	/** BASI DELLE FAZIONI: la tua nave nasce posata su una piazzola libera della base di casa (mai una dentro l'altra). */
	static AEyeWingShip* ParkAtHomeBase(AEyeSurvivor* By);
	/** Un posto libero (centro della nave, sul suolo) vicino a Want: una piazzola della base se sei li', se no accanto. */
	static FVector FreeSpot(const UObject* Ctx, const AEyeWingShip* Self, const FVector& Want, float& InOutYaw);

	/** I voxel della nave: il centro (dove sta l'attore) e il timone, in voxel della nave. */
	static FVector CenterLocal();
	static FVector HelmLocal() { return FVector(7.f, 4.f, 1.05f); }   // (Claude di Manu) la navetta a cubetti: il sedile nella cabina col tetto di vetro
	/** (Claude di Manu) F sulla navetta dell'hangar: nasce li', ti siedi e il pilota automatico la porta fuori dal portellone di destra. */
	static void LaunchFromHangar(AEyeSurvivor* By);
	/** La navetta in volo e' solida: spinge fuori la sfera (i suoi cubetti; posata i cubetti sono gia' nel mondo). */
	bool PushSolid(FVector& Center, float Radius) const;

private:
	static AEyeWingShip* Spawn(UWorld* World, const FVector& At, float Yaw, bool bInLocal, int32 InOwner, int32 InFac = -1);
	void BuildMesh();
	void RefreshHull();
	void TickLocal(float Dt);
	void TickRemote(float Dt);
	void FlyPiloted(float Dt, AEyeSurvivor* Me);
	void SitDown(AEyeSurvivor* By);
	void StandUp(AEyeSurvivor* By);
	void StartDocking(AEyeSurvivor* By);
	void Undock(AEyeSurvivor* By);
	void FireGuns(AEyeSurvivor* Me);
	// (Claude di Simo) gli stessi comandi della nave-casa: bordate, pilota automatico, viaggio fra i pianeti
	void FireBroadside(int32 Side, AEyeSurvivor* Me);
	void StartJump(int32 Target, AEyeSurvivor* By);
	void UpdateJump(float Dt, AEyeSurvivor* Me);
	// ATTERRAGGIO VERO
	void StartLanding(AEyeSurvivor* By);
	void UpdateLanding(float Dt, AEyeSurvivor* Me);
	void Settle(AEyeSurvivor* Me);     // posata: schiaccia quello che resta dentro e mette i blocchi nel mondo
	void TakeOff();                    // i blocchi tornano nave
	void Footprint(TArray<EyeLanding::FColumn>& Out) const;   // le colonne (mondo) dove sta adesso
	// (Claude di Manu) LA PISTA DEGLI INCROCIATORI (Terra/EyeDeckLanding.cpp): 0 no, 1 scende, 2 posata, 3 risale
	int32 DeckPhase = 0, DeckCap = -1, DeckPad = -1;
	float DeckT = 0.f, DeckHint = -10.f;
	FVector DeckLocal = FVector::ZeroVector;      // dove sta rispetto allo scafo (se l'incrociatore se ne va, la porta con se')
	FQuat DeckLocalQ = FQuat::Identity;
	FVector DeckRest(const class AEyeSpacePirateShip& D) const;
	void DeckCenters(TArray<FVector>& Out) const;
	bool UpdateDeck(float Dt, AEyeSurvivor* Me);
	void StampRemote(float Dt);
	void LeaveDeck();
	void SendNet(float Dt, bool bForce);
	FVector LocalToWorld(const FVector& U) const;
	void ApplyTransform();
public:
	/** SPAZIO LIBERO: riscendendo la nave va dal punto della sfera al suo posto nel mondo a blocchi. */
	void OrbitShift(const FVector& Pivot, const FVector& NewPivot, const FQuat& Q);
private:

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<class UEyeBlockMesh> Mesh;   // il modello liscio coi cubi sotto (EyeShuttleBody)
	TSet<FIntVector> Shown;                              // i blocchi da mezzo metro che il corpo mostra ancora
	float LandedLook = 0.f, LandedFor = 0.f;
	FVector StepOut() const;
	UPROPERTY() TObjectPtr<UPointLightComponent> Engine;

	bool bLocal = false;
	int32 OwnerId = -1;
	int32 Fac = 0;         // (Claude di Manu) la fazione del padrone (il modello)
	int32 MySpace = -1;    // in che spazio vola (AEyeTerraSpace::FreePlanet)
	bool bPiloted = false;
	int32 Dock = -1;
	int32 DockGoal = -1;                // in aggancio (pilota automatico verso il fianco)
	TWeakObjectPtr<AEyeSurvivor> Pilot;
	FVector Pos = FVector::ZeroVector;  // il centro della nave
	FRotator Rot = FRotator::ZeroRotator;
	FVector Vel = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector; // dove va quando la chiami
	bool bComing = false;
	bool bHyper = false;
	float Throttle = 0.f;
	float HelmYaw = 0.f;     // la rotta (A/D, frecce; ALT: il mouse)
	float HelmPitch = 0.f;
	float YawSpin = 0.f, PitchSpin = 0.f, RollSpin = 0.f;   // (Claude di Manu) gira con peso (EyeFlight::Turn)
	bool bHelmInit = false;
	bool bHelmFree = false;    // ALT: sguardo libero (Terra/EyeFlightControls)
	bool bHelmMouse = false;   // il pilota guida col mouse: la sua vista e' la prua, non gira con la nave
	bool bCockpitView = true; // (Claude di Simo) V
	bool bNoseCam = false;   // (Claude di Manu) V: la telecamera del muso (senza cabina)
	FEyeCockpit Cockpit;
	bool bAutopilot = false;   // (Claude di Simo) P: tiene rotta e velocita'
	float BroadsideReady = 0.f;
	int32 LastSide = 0;        // l'ultima bordata: -1 sinistra, 1 destra
	float JumpTime = -1.f;     // il viaggio verso un altro pianeta (-1 fermo)
	int32 JumpTarget = -1;
	float JumpHold = 0.f;      // quanto sono carichi i motori (1 = si parte)
	int32 JumpHint = -1;       // la meta presa con J
	float RouteT = 0.f;
	float Time = 0.f;
	float AlignWait = 0.f;
	int32 AlignCap = INDEX_NONE;
	float PilotTime = 0.f;
	float GunReady = 0.f;
	int32 GunSide = 0;
	float NetClock = 0.f;
	float NetAge = 0.f;
	FEyeNetWing NetLast;
	float Hull = 100.f;
	float Shield = 100.f;
	float ShieldDelay = 0.f;
	bool bGone = false;   // esplosa: si manda "non c'e' piu'" e si toglie
	void Explode();
	bool bFalling = false;   // motori abbattuti: precipita e scoppia a terra
	float FallTime = 0.f;
	void UpdateFall(float Dt);
	bool bMeshHidden = false;
	// ATTERRAGGIO VERO
	TMap<FIntVector, uint8> Cells;      // i blocchi della nave (voxel della nave)
	TArray<FIntVector> LocalCols;       // per ogni colonna della nave: X, Y e la pancia (Z piu' basso)
	int32 CellTop = 0;                  // il blocco piu' alto (Z)
	bool bLanding = false;
	bool bLanded = false;
	int32 PadZ = INT_MIN;               // il suolo vero sotto (INT_MIN: non ancora scelto)
	FVector LandXY = FVector::ZeroVector;
	float LandYaw = 0.f;
	float CrushSfx = 0.f;
	TMap<FIntVector, uint8> Placed;     // posata: i blocchi messi nel mondo
	bool bAutoLand = false;             // chiamata: arrivata, atterra da sola (e ci si cammina)
	// (Claude di Manu) L'HANGAR: 0 va davanti al portellone, 1 entra (poi si posa e sparisce), 2 esce; -1 niente
	int32 HangarPhase = -1;
	float HangarDir = 1.f;              // dal portellone di destra (+1) o di sinistra (-1)
	void UpdateHangar(float Dt, AEyeSurvivor* Me);
	void Stow(AEyeSurvivor* Me);
};
