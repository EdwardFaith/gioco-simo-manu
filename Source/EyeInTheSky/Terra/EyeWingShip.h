// EYE IN THE SKY - LA NAVE PERSONALE e IL MEGAZORD.
//
// Ogni giocatore ha la sua nave (lo stesso veliero delle stelle, in piccolo equipaggio: uno):
//  - U a piedi: la tua nave scende dal cielo e si ferma accanto a te; F vicino: sali al timone;
//  - al timone: MOUSE prua, W/S, SHIFT spinta, SPAZIO/CTRL su e giu', J ipervelocita', CLIC i cannoni, F scendi;
//  - U al timone vicino alla nave-casa in volo (o U a bordo della nave-casa): la tua nave si AGGANCIA al fianco
//    della nave-casa. I blocchi si uniscono davvero: nasce una nave sola, piu' grande, con le passerelle fra
//    i ponti, che si cammina tutta (MEGAZORD). Piu' navi agganciate: piu' veloce, piu' resistente, piu' cannoni;
//  - U di nuovo (agganciata): ti sganci e riparti al timone della tua nave.
// La nave-casa resta quella di chi ospita (K la chiama); le navi personali viaggiano in rete (AEyeNetState::Wings).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeNetTypes.h"
#include "EyeWingShip.generated.h"

class AEyeSurvivor;
class AEyeTerraBase;
class UProceduralMeshComponent;
class UPointLightComponent;

UCLASS()
class EYEINTHESKY_API AEyeWingShip : public AActor
{
	GENERATED_BODY()

public:
	AEyeWingShip();
	virtual void Tick(float Dt) override;

	/** La nave personale di questo computer (nullptr: mai chiamata). */
	static AEyeWingShip* Mine(const UObject* Ctx);
	/** La nave personale che guida questo giocatore (per la camera da fuori). */
	static AEyeWingShip* PilotedBy(const AEyeSurvivor* S);
	/** Ogni giorno (dalla nave-casa): i tasti U/F della tua nave e le navi degli altri arrivate dalla rete. */
	static void UpdateAll(AEyeTerraBase* Base);

	/** -1 libera, 0..3 il posto nel megazord. */
	int32 GetDock() const { return Dock; }
	bool IsPiloted() const { return bPiloted; }
	FVector GetVelocity() const { return Vel; }

	// le prove (EyeSpaceTest)
	static AEyeWingShip* DebugCall(AEyeSurvivor* By, const FVector& At);
	void DebugDock();
	void DebugUndock();

	/** I voxel della nave: il centro (dove sta l'attore) e il timone, in voxel della nave. */
	static FVector CenterLocal();
	static FVector HelmLocal() { return FVector(7.5f, 9.5f, 21.05f); }

private:
	static AEyeWingShip* Spawn(UWorld* World, const FVector& At, float Yaw, bool bInLocal, int32 InOwner);
	void BuildMesh();
	void TickLocal(float Dt);
	void TickRemote(float Dt);
	void FlyPiloted(float Dt, AEyeSurvivor* Me);
	void SitDown(AEyeSurvivor* By);
	void StandUp(AEyeSurvivor* By);
	void StartDocking(AEyeSurvivor* By);
	void Undock(AEyeSurvivor* By);
	void FireGuns(AEyeSurvivor* Me);
	void SendNet(float Dt, bool bForce);
	FVector LocalToWorld(const FVector& U) const;
	void ApplyTransform();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UPointLightComponent> Engine;

	bool bLocal = false;
	int32 OwnerId = -1;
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
	float Time = 0.f;
	float PilotTime = 0.f;
	float GunReady = 0.f;
	int32 GunSide = 0;
	float NetClock = 0.f;
	float NetAge = 0.f;
	FEyeNetWing NetLast;
	bool bMeshHidden = false;
};
