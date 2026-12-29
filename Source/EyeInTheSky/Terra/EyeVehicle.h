// EYE IN THE SKY - TERRA: i veicoli che guidi, sempre in prima persona.
//
//  - JEEP: aperta, col roll-bar; veloce, salta i dossi. La tua e' fuori dal bunker.
//  - AUTO: una berlina arrugginita senza vetri; nelle citta', agli avamposti.
//  - CARRO ARMATO: lento, gira su se stesso, sfonda i muri (i blocchi teneri li schiaccia),
//    la torretta segue il tuo sguardo e il cannone [clic] fa saltare tutto. Uno e' parcheggiato
//    accanto al bunker, altri nei covi dei banditi.
//
// [F] guardandolo: sali al posto di guida. W/S gas e freno (e retromarcia), A/D sterza,
// SPAZIO freno a mano, SHIFT spinge, clic spara (carro), F scendi.
// Si muove sui voxel: appoggia le quattro ruote, si inclina sulle salite, cade dai gradini,
// sbatte contro i muri (si ferma e rimbalza), investe chi gli e' ostile.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeRobotParts.h"
#include "EyeVehicle.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;
class USpotLightComponent;

UENUM()
enum class EEyeVehicleKind : uint8 { Jeep, Sedan, Tank, Mech, Gunship, Boat, Sub };   // (Claude di Manu) Mech: il GUNDAM a blocchi di ogni fazione

UCLASS()
class EYEINTHESKY_API AEyeVehicle : public AActor
{
	GENERATED_BODY()

public:
	AEyeVehicle();
	static AEyeVehicle* Spawn(UWorld* World, EEyeVehicleKind Kind, const FVector& Ground, float Yaw);
	/** (Claude di Manu) IL GUNDAM DELLA FAZIONE: un robot di blocchi alto 8 m. Lo guida solo chi e' della sua fazione (W/S cammina,
	 *  A/D gira, il busto segue lo sguardo, CLIC il cannone del braccio, SPAZIO il salto a reazione, F scendi). Senza pilota fa la
	 *  guardia alla capitale e spara agli stranieri (come i carri degli eserciti). */
	static AEyeVehicle* SpawnMech(UWorld* World, int32 Faction, const FVector& Ground, float Yaw);
	/** (Claude di Simo) LA CANNONIERA DELLA FAZIONE: vola (Terra/EyeVehicleGunship.cpp). La guida e ci sale solo chi e' della sua fazione. */
	static AEyeVehicle* SpawnGunship(UWorld* World, int32 Faction, const FVector& Ground, float Yaw, bool bInBig = false);
	/** Un posto all'aperto e piano (13 m) attorno a Near, a cerchi sempre piu' larghi. Falso se non c'e' o il mondo non e' pronto. */
	static bool FindGunshipSpot(const UObject* Ctx, const FVector& Near, FVector& OutGround, bool bWide = false);
	/** (Claude di Simo) I MEZZI PESANTI di cielo e di mare (Terra/EyeVehicleHeavy.cpp): Gunship o Boat col segno bBig. */
	bool IsBig() const { return bBig; }
	/** Un mezzo di terra nella stiva di un volante pesante. */
	bool IsCarried() const { return Carrier != nullptr; }
	bool IsGunship() const { return Kind == EEyeVehicleKind::Gunship; }

	// --- (Claude di Simo) BARCHE E SOTTOMARINI (Terra/EyeVehicleBoat.cpp; chi li mette in mare: Terra/EyeSea.cpp) ---
	/** InKind Boat o Sub; Faction 0..2, 3 = i pirati del mare (solo barca). Sea: un punto di mare (la quota la mette lui). */
	static AEyeVehicle* SpawnNaval(UWorld* World, EEyeVehicleKind InKind, int32 Faction, const FVector& Sea, float Yaw, bool bInBig = false);
	/** Un tratto di mare fondo Depth fra MinR e MaxR da Near, gia' caricato. bShore: accanto alla riva. */
	static bool FindSea(const UObject* Ctx, const FVector& Near, float MinR, float MaxR, float Depth, bool bShore, FVector& Out, float& OutYaw);
	bool IsBoat() const { return Kind == EEyeVehicleKind::Boat; }
	bool IsSub() const { return Kind == EEyeVehicleKind::Sub; }
	bool IsNaval() const { return IsBoat() || IsSub(); }
	bool IsPirate() const { return IsBoat() && MechFaction == 3; }
	/** Quanti pirati ci sono ancora a bordo (0..2). */
	int32 CrewAlive() const;
	/** Quanto e' sotto (cm; 0 a galla). */
	float GetDepth() const;
	/** Il pelo dell'acqua adesso, con la marea. */
	float SeaZ() const;
	bool IsAfloat() const { return bAfloat; }
	bool IsAground() const { return bGrounded; }
	/** Il passeggero spara l'arma del mezzo (carro e sottomarino), non la sua. */
	bool HasGunnerSeat() const { return IsLand() || IsSub() || bBig; }
	/** (Claude di Simo) I MEZZI DI TERRA DELLE FAZIONI (Terra/EyeVehicleModels.cpp): Jeep = il veloce, Tank = il pesante. */
	bool IsLand() const { return Kind == EEyeVehicleKind::Jeep || Kind == EEyeVehicleKind::Tank; }
	bool IsLight() const { return Kind == EEyeVehicleKind::Jeep; }
	/** La prima persona della barca. */
	FVector BowEye() const { return (Body ? Body->GetComponentTransform() : GetActorTransform()).TransformPosition(bBig ? BigEye(0) : FVector(70.f, 0.f, 262.f)); }
	/** Dove si scende: in acqua di fianco, o sulla riva. */
	FVector ExitSpot() const { return NavalExit(); }
	bool NavalSolid(const FVector& At, FVector* OutHit = nullptr) const;
	void NavalFire(bool bSecond, const FVector& Dir, AActor* Who);
	int32 DebugShots() const { return Shots.Num(); }
	/** Metri dal suolo (fino a 9 m: piu' su, 9 m). */
	float GetAltitude() const;
	/** Quanta mitragliera e quanti razzi e motori restano (per l'HUD). */
	bool GunPart(int32 I) const;
	bool IsCabin() const { return bCabin; }
	void GunshipFire(bool bRocket);
	bool GunshipSolid(const FVector& At, FVector* OutHit = nullptr) const;
	void SetScriptUp(float U) { ScriptUp = U; }
	bool DebugReady(bool bRocket) const { return (bRocket ? RocketT : Reload) <= 0.f; }
	void DebugPlace(const FVector& At) { Pos = At; GVel = FVector::ZeroVector; bGrounded = false; SetActorLocation(At); }
	void DebugCabin(bool b) { bCabin = b; }
	int32 DebugParts() const { return Robot.Parts.Num(); }
	FVector DebugPartAt(int32 k) const { for (const auto& P : Robot.Parts) { if (P.C && !P.bGone && P.MaxHP < 1e8f && k-- <= 0) { return P.C->Bounds.Origin; } } return GetActorLocation(); }
	int32 DebugAlive() const { int32 N = 0; for (const EyeRobot::FPart& P : Robot.Parts) { N += P.bGone ? 0 : 1; } return N; }
	bool IsMech() const { return Kind == EEyeVehicleKind::Mech; }
	int32 GetMechFaction() const { return MechFaction; }
	/** (Claude di Manu) Di che parte e' adesso: chi guida, poi l'esercito che l'ha mandato, poi il suo aspetto. */
	int32 SideNow() const;
	/** (Claude di Manu) di che fazione e' (-1 di nessuno), e se P ci puo' salire: i veicoli dei nemici no. */
	int32 OwnerSide() const;
	bool MayUse(const class AEyeSurvivor* P) const;
	/** Il gundam con una gamba spezzata: sta cadendo. */
	bool MechLegGone(int32 S) const;
	bool MechFallen() const { return MechLegGone(0) || MechLegGone(1); }
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** (Claude di Simo) in rete: chi ospita nasconde i veicoli lontani DA LUI, ma chi entra li deve vedere lo stesso (di base un attore
	 *  nascosto non viene mandato a nessuno). Conta solo la distanza da chi guarda. */
	virtual bool IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	// --- Rete: lo comanda chi guida (fermo: chi ospita) ---
	bool IsDrivenLocally() const;
	/** Chi guida (anche da un altro computer). */
	AEyeSurvivor* GetNetDriver() const { return NetDriverPawn; }
	/** Su chi ospita: qualcuno sale o scende. */
	void ServerSetDriver(AEyeSurvivor* S, AController* By);
	/** Su chi ospita: dove sta il veicolo guidato da un altro. */
	void ReceiveState(const FEyeNetVehicle& S);

	EEyeVehicleKind GetKind() const { return Kind; }
	const TCHAR* GetKindName() const;
	/** Il punto dove guardare per salire (la portiera del guidatore). */
	FVector GetDoor() const;
	bool IsDriven() const { return Driver.IsValid(); }
	float GetSpeedKmh() const { return FMath::Abs(Speed) * 0.036f; }
	/** Il cannone del carro: 1 appena sparato, 0 carico. */
	/** (Claude di Simo) VISTA: V cambia fra prima e terza persona, si ricorda per ogni tipo di mezzo (Terra/EyeVehicleHud). */
	bool IsThirdView() const { return GThird[(int32)Kind]; }
	void ToggleView(AEyeSurvivor* P);
	void DebugFire(bool bSecond);   // le prove (Terra/EyeVehicleBoat.cpp)
	/** La telecamera da fuori: sopra e dietro il mezzo lungo lo sguardo, mai dentro i muri. */
	FVector ChaseEye(const FRotator& View) const;
	FVector ChaseFrom(float Up, float D, float Side, const FRotator& View) const;
	/** Verso dove parte il colpo perche' arrivi sotto il mirino di P (in prima e in terza persona). */
	FVector AimDir(const AEyeSurvivor* P) const;
	/** Il corpo di chi guida si vede da fuori (jeep, carro col portello aperto; nell'auto le ali bucavano il tetto)? */
	bool ShowsRiders() const { return Kind == EEyeVehicleKind::Jeep || Kind == EEyeVehicleKind::Sedan || Kind == EEyeVehicleKind::Tank || ((IsBoat() || IsGunship()) && !bBig); }   // i volanti nuovi hanno il posto aperto
	/** La sagoma e le armi per l'HUD (Terra/EyeVehicleHud.cpp). */
	void FillRide(struct FEyeRideInfo& I) const;
	/** Il danno di una zona: 0 nuova, 1 distrutta. */
	enum EZone : int32 { ZFront, ZBack, ZLeft, ZRight, ZTop, ZNum };
	float GetZone(int32 Z) const;
	float GetReload01() const { return FMath::Clamp(Reload / (Kind == EEyeVehicleKind::Mech ? 1.2f : 2.2f), 0.f, 1.f); }
	/** Lo sguardo (da Eye lungo Dir) tocca la carrozzeria entro MaxDist? */
	bool IsAimedBy(const FVector& Eye, const FVector& Dir, float MaxDist) const;
	void Enter(AEyeSurvivor* P);
	void Exit();

	// --- (Claude di Simo) PASSEGGERI: uno guida, gli altri sparano ---
	/** Posti oltre a chi guida: jeep e auto 3 (sparano sporgendosi), carro 1 (il cannoniere: torretta e cannone). */
	int32 GetPassengerSeats() const { return bBig ? 3 : IsSub() || IsBoat() || IsGunship() || Kind == EEyeVehicleKind::Jeep ? 1 : (Kind == EEyeVehicleKind::Mech ? 0 : 3); }
	/** Chi siede al posto Seat (1..), come lo sa il server. */
	AEyeSurvivor* GetPassenger(int32 S) const { return NetPassengers.IsValidIndex(S - 1) ? NetPassengers[S - 1].Get() : nullptr; }
	/** Il primo posto libero (1..), o 0 se e' pieno. */
	int32 FreePassengerSeat() const;
	/** Gli occhi del passeggero al posto Seat, nel mondo; bLean: sporto dal finestrino per sparare. */
	FVector GetPassengerEye(int32 S, bool bLean) const;
	/** Il suo pavimento e il verso (per chi lo vede da un altro computer). */
	/** (Claude di Manu) DOVE SIEDE IL CORPO al posto S (0 = chi guida) per ogni fazione: il bacino dell'umano, il centro degli anelli
	 *  dell'angelo o il ventre del ragno, girato col veicolo. OutKind: 1 posto aperto, 2 sotto un tetto, 3 in piedi nel portello. */
	bool RiderSeat(int32 S, int32 Fac, bool bLean, FTransform& Out, uint8& OutKind, float& OutScale) const;
	/** Le due impugnature del volante, nel mondo (false: non ha un volante). */
	bool WheelGrips(FVector Out[2]) const;
	FRotator GetSeatRot() const { return FRotator(0.f, Yaw, 0.f); }
	/** Su chi ospita: qualcuno si siede o si alza. */
	void ServerSetPassenger(AEyeSurvivor* S, int32 InSeat, bool bOn);
	/** C'e' qualcuno alla guida (qui o da un altro computer)? */
	bool HasDriver() const { return Driver.IsValid() || NetDriverPawn != nullptr; }
	/** Il cannoniere del carro spara: lo fa chi muove il carro. */
	void GunnerFire(const FVector& Dir, AActor* Who) { FireCannonDir(Dir, Who); }
	/** Per le prove: guida da solo (gas e sterzo). */
	void SetScripted(float InThrottle, float InSteer) { ScriptThrottle = InThrottle; ScriptSteer = InSteer; bScriptDrive = true; }
	/** Il cannone del carro (clic; o dalle prove). */
	void FireCannon();

	/** FASE F: un carro DEGLI ESERCITI. Senza nessuno dentro si guida da solo: va verso Goal (poi ci gira
	 *  attorno), la torretta segue il nemico piu' vicino e il cannone spara. Team come i soldati (EyeTeam).
	 *  bHostile: spara anche a te. La carrozzeria prende il colore dell'esercito. */
	/** (Claude di Simo) Carro o jeep di quella fazione, libero: ci sale chi vuole. */
	void SetFactionLook(int32 F) { MechFaction = (uint8)FMath::Clamp(F, 0, 2); LookWait = -1.f; BuildFactionLook(MechFaction); }
	void MakeArmy(uint8 InTeam, bool bInHostile, const FVector& InGoal, const FLinearColor& Tint);
	void SetArmyGoal(const FVector& InGoal) { ArmyGoal = InGoal; }
	/** (Claude di Manu) nei convogli (Terra/EyeConvoy.cpp): la velocita' massima (0 = come vuole), dove mira, dove sta il gancio, chi l'ha colpito per ultimo. */
	float ArmyPace = 0.f;
	void AimArmy(float InYaw) { ArmyAimYaw = InYaw; }
	float GetRear() const { return HalfLen; }
	int32 GetHitSide() const { return HitSide; }
	bool IsArmy() const { return bArmy; }
	uint8 GetArmyTeam() const { return ArmyTeam; }
	/** E' un nemico di quel soldato? (per i bersagli dei soldati e dei carri) */
	bool IsArmyEnemyOf(uint8 OtherTeam, bool bOtherHostileToPlayer) const;

	/** Il veicolo ha la sua vita: colpi ed esplosioni li prende la carrozzeria, a chi guida ne arriva poco
	 *  (jeep aperta un po', auto quasi niente, carro niente). A zero esplode e ti butta fuori. */
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;
	float GetHealth01() const { return FMath::Clamp(Health / MaxHealth, 0.f, 1.f); }
	/** (Claude di Manu) il carro lontano che diventa vero arriva coi suoi danni e coi suoi buchi (Hole: punto nel mondo e raggio). */
	void CarryDamage(float K, const TArray<FVector4>& Hole) { Health = MaxHealth * FMath::Clamp(K, 0.05f, 1.f); for (const FVector4& H : Hole) { Carve(FVector(H), (float)H.W); } }
	/** (Claude di Simo) il primo veicolo colpito da un raggio (i proiettili non lo attraversano piu'). */
	static AEyeVehicle* RayHit(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist, const AActor* Ignore);
	bool IsWrecked() const { return bWrecked; }
	/** (Claude di Simo) CHIAMATO da un giocatore con la ruota (Terra/EyeVehicleCall.cpp, solo chi ospita). Torna un EyeCall::ECode. */
	static uint8 CallFor(AEyeSurvivor* P, int32 Ride, float& OutMeters);
	bool IsArriving() const { return (Arrive != 0 || ArriveT >= 0.f) && !ArriveDone; }
	/** Vero mentre il veicolo passa a chi guida la sua parte del danno (non va rimandata al veicolo). */
	static bool IsPassingDamage() { return bPassing; }
	/** Chi sta in piedi in Feet (largo Radius) e compenetra un veicolo viene spinto fuori. Vero se spinto. */
	static bool PushOut(const UObject* Ctx, FVector& Feet, float Radius, const AEyeVehicle* Ignore = nullptr);

private:
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough = 0.6f, float Metal = 0.f, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void Build();
	void AddWheel(const FVector& At, float Radius, float Width, bool bFront, const FLinearColor& Tire);
	float GroundAt(const FVector& XY, float FromZ, bool& bHit) const;
	void Drive(float Dt);
	void AnimateSuspension(float Dt);
	float LastRoadSpeed = 0.f, LoadPitch = 0.f, LoadPitchRate = 0.f;
	float LoadRoll = 0.f, LoadRollRate = 0.f;
	// (Claude di Manu) il peso dei mezzi: la torretta prende velocita' e frena, la canna arretra al colpo, il motore fa vibrare la scocca
	float TurretSpin = 0.f, GunBack = 0.f, GunBackV = 0.f, GunRestX = -1.e6f, EngineT = 0.f, DustT = 0.f;
	void AnimateWheels(float Dt);
	float TrackTravel = 0.f;
	void Settle(float Dt);
	void RunOver(float Dt);
	/** Al posto NextPos la carrozzeria urta qualcuno o qualcosa (nemici vivi, altri veicoli, gli oggetti della base)? */
	bool ActorBlocks(const FVector& NextPos, FVector& At, AActor*& Who) const;
	void Wreck();
	static bool bPassing;

	/** L'arrivo: la fazione + 1 mentre arriva, poi 0. */
	bool TickArrive(float Dt);
	UPROPERTY(Replicated) uint8 Arrive = 0;
	uint8 ArriveWas = 0;
	bool ArriveDone = false;
	float ArriveT = -1.f;
	TArray<FVector> ArriveScale;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ArriveEgg;
	UPROPERTY() TObjectPtr<USceneComponent> ArriveRig;
	UPROPERTY(Replicated) EEyeVehicleKind Kind = EEyeVehicleKind::Jeep;
	/** (Claude di Manu) il Gundam: di quale fazione (0..2), le gambe che camminano, il braccio col cannone. */
	UPROPERTY(Replicated) uint8 MechFaction = 0;
	UPROPERTY(Replicated) uint32 RobotGone = 0;   // (Claude di Simo) i pezzi dei disegni saltati (EyeRobotParts)
	EyeRobot::FSet Robot;
	friend void ::EyeRobotTest(UObject*, AEyeSurvivor*, float);
	friend void ::EyeCarTest(UObject*, AEyeSurvivor*, float);
	void BuildRobotParts();
	/** (Claude di Manu) anche i mezzi di nessun esercito hanno il modello realistico: l'auto della gente, la jeep e il carro della fazione. */
	void BuildCivilLook();
	void SmoothWheels();
	float LookWait = 0.f;
	bool bEaten = false;   // il relitto consumato del tutto: non si vede piu'
	void BuildFactionLook(int32 F);   // (Claude di Simo) carro e jeep della fazione (Tools/veicoli_blender.py)
	void TickLook(float Dt);
	// (Claude di Simo) i mezzi di terra delle fazioni
	int32 Fz() const;
	const TCHAR* LandName() const;
	float LandTop() const;
	void MountLand();
	void AnimateLand(float Dt);
	void TickStations(float Dt);
	void ResetTail();
	bool CarGone(const USceneComponent* C) const;
	bool LandSeat(int32 S, FTransform& Frame, FVector& OutEye, uint8& OutKind) const;
	FVector LandMuzzle() const;
	int32 SeatOf(const AActor* Who) const;
	void LandShot(const FVector& From, const FVector& InDir, float Radius, float Damage, AActor* Who, float Spread);
	void LightFire(const FVector& Dir, AActor* Who);
	void SideFire(int32 S, const FVector& Dir, AActor* Who);
	int32 SolidBoxes(FTransform Out[5], FVector OutHalf[5]) const;
	void FillLand(struct FEyeRideInfo& I) const;
	void FillAir(struct FEyeRideInfo& I) const;
	struct FStride { int32 Part = -1; float Phase = 0.f; bool bLeft = false; };
	struct FStation { USceneComponent* Pivot = nullptr; FVector Muzzle = FVector::ZeroVector; int32 Part = -1; float Wait = 0.f, Think = 0.f, Yaw = 0.f; bool bStill = false; TWeakObjectPtr<class AEyeTerraEnemy> Prey; };
	UPROPERTY() TObjectPtr<USceneComponent> Rig;         // il corpo che respira e si piega (sotto Body)
	UPROPERTY() TObjectPtr<USceneComponent> GunJoint;
	UPROPERTY() TObjectPtr<USceneComponent> FirstRing;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Tail;   // vagoni e anelli che seguono
	TArray<FVector> TailAt;
	TArray<FStride> Strides;
	TArray<FStation> Stations;
	int32 WheelPart = -1, GunPartIdx = -1, Lids[2] = { -1, -1 };
	FVector LandLast = FVector::ZeroVector;
	float LandYaw = 0.f, LandGo = 0.f, LandWalk = 0.f, LandRoll = 0.f, LandLean = 0.f, LidOpen = 0.f, GunBite = 0.f, DrillSpin = 0.f, DrillAngle = 0.f;
	USceneComponent* MechLeg[2] = { nullptr, nullptr };
	USceneComponent* MechGun = nullptr;
	float MechStep = 0.f;
	// (Claude di Simo) le giunture del corpo vero (BuildMech) e il passo (AnimateMech)
	USceneComponent* MechPelvis = nullptr;
	USceneComponent* MechKnee[2] = { nullptr, nullptr };
	int32 MechLegPart[2][3] = { { -1, -1, -1 }, { -1, -1, -1 } };   // coscia, stinco, piede (sinistra, destra)
	float MechLegHit[2] = { 0.f, 0.f }, MechFall = 0.f;
	USceneComponent* MechAnkle[2] = { nullptr, nullptr };
	USceneComponent* MechElbow[2] = { nullptr, nullptr };
	USceneComponent* MechArm = nullptr;
	USceneComponent* MechHead = nullptr;
	int32 MechCut[3] = { -1, -1, -1 };   // avambraccio e braccio sinistri, testa: saltano quando la vita scende
	float MechWalk = 0.f;
	float MechClock = 0.f;
	float JetFx = 0.f;
	void BuildMech();
	// (Claude di Simo) la cannoniera
	void BuildGunship();
	enum class ESeaPart : uint8 { PushA, PushB, GunA, GunB };
	int32 SeaPart(ESeaPart What) const;
	FVector SeaMuzzle(bool bRight) const;
	const TCHAR* SeaGunName(bool bSecond) const;
	FVector SeaEye(int32 S) const;
	void AnimateSea(float Dt);
	void FillSea(struct FEyeRideInfo& I) const;
	float SeaT = 0.f;
	void DriveGunship(float Dt);
	// (Claude di Simo) i mezzi pesanti (Terra/EyeVehicleHeavy.cpp)
	const TCHAR* BigName() const;
	const TCHAR* BigGunName(bool bSecond) const;
	float BigTop() const;
	float BigLow() const;
	FVector BigChase(const FRotator& View) const;
	FVector BigEye(int32 S) const;
	int32 BigPart(bool bSecond, bool bOther) const;
	FVector BigMuzzle(bool bSecond, int32 Part) const;
	void BuildBig();
	void TickBig(float Dt);
	void BigFire(bool bSecond, const FVector& Dir, AActor* Who);
	void TickCargo(float Dt);
	bool RideCarrier();
	void FillBig(struct FEyeRideInfo& I) const;
	UPROPERTY(Replicated) bool bBig = false;
	UPROPERTY(Replicated) TObjectPtr<AEyeVehicle> Carrier;
	UPROPERTY(Replicated) uint8 CarrySlot = 0;
	TArray<FVector4> Blasts;   // gli scoppi della salva in arrivo (dove, fra quanto)
	FVector LastDrop = FVector::ZeroVector;
	float LastDropT = -1.f, CargoT = 0.f;
	bool bAirborne = false, bCarried = false;
	FVector AirEye(int32 S) const;
	int32 AirGun(bool bRocket, bool bOther) const;
	const TCHAR* AirGunName(bool bRocket) const;
	void AirCut(float Dt);
	float CutT = 0.f;
	void SettleGunship(float Dt);
	void GunshipBump(const FVector& At, float Lost, float Impact);
	void UpdateGunshipSound(float Dt, float Thr);
	FVector GunshipEye(const FRotator& View) const;
	float GunshipRay(const FVector& From, const FVector& Dir, float MaxD, int32 Side) const;
	FVector GVel = FVector::ZeroVector;
	float RocketT = 0.f, GunPitch = 0.f, FlyFx = 0.f, ScriptUp = 0.f;
	bool RocketSide = false, GunBarrel = false, bCabin = false, bCrashed = false;
	// (Claude di Simo) barche e sottomarini
	void BuildNaval();
	void DriveNaval(float Dt);
	void SettleNaval(float Dt);
	void NavalBump(const FVector& At, float Lost);
	void NavalNoise(float Dt, float Thr);
	void NavalWake(float Dt);
	void NavalGunFx(const FVector& From, const FVector& End, bool bMine);
	void DropCharge(bool bReal, AActor* Who);
	void Launch(const FVector& From, const FVector& Vel, bool bCharge, bool bReal, AActor* Who, AActor* Chase);
	void TickShots(float Dt);
	void FollowShots();
	void TickCrew();
	void ThinkPirate(float Dt, float& Thr, float& St, FVector& Aim);
	bool OverSea(const FVector& At) const;
	bool SeaFree(const FVector& At) const;
	float NavalRest(const FVector& At) const;
	FVector NavalExit() const;
	AActor* SeaTarget(const FVector& From, const FVector& Dir, int32 Side) const;
	struct FSeaShot { FVector At = FVector::ZeroVector, Vel = FVector::ZeroVector; float Age = 0.f, WetT = 0.f; bool bCharge = false, bReal = false, bWet = false; TWeakObjectPtr<AActor> Who, Chase; TWeakObjectPtr<UStaticMeshComponent> C; };
	TArray<FSeaShot> Shots;
	FVector SeaHome = FVector::ZeroVector;
	float SeaCheckT = 0.f, SinkT = 0.f, PirateThink = 0.f, PirateYaw = 0.f, PirateBack = 0.f, PirateStop = 0.f, StuckT = 0.f, BurstT = 0.f;
	bool bAfloat = true, bPirateStuck = false;
	int32 Crew[2] = { -1, -1 };
	TWeakObjectPtr<AEyeSurvivor> Prey;
	uint8 SeenShots2 = 0;
	/** Il fondo della scatola dei colpi: lo scafo della barca sta anche sotto il pelo dell'acqua. */
	float BodyLow() const { return bBig ? BigLow() : IsBoat() ? -60.f : 0.f; }
	void AnimateMech(float Dt);
	/** Alto quanto (la scatola dei colpi e delle spinte). */
	float BodyTop() const { return bBig ? BigTop() : Kind == EEyeVehicleKind::Mech ? 830.f : Kind == EEyeVehicleKind::Gunship ? (MechFaction == 0 ? 300.f : (MechFaction == 1 ? 390.f : 200.f)) : IsSub() ? (Fz() == 1 ? 210.f : 370.f) : IsBoat() ? 190.f : Rig ? LandTop() : (Kind == EEyeVehicleKind::Tank ? 260.f : 180.f); }
	/** I cubetti della carrozzeria: il gundam e' grande, cubetti piu' grossi. */
	float BlockRes() const { return Kind == EEyeVehicleKind::Mech || bBig ? 16.f : 7.f; }
	FVector GetMuzzle() const;
	UPROPERTY(Replicated) FEyeNetVehicle Net;
	UPROPERTY(Replicated) TObjectPtr<AEyeSurvivor> NetDriverPawn;
	/** (Claude di Simo) i passeggeri, posto per posto (1.. = indice 0..) */
	UPROPERTY(Replicated) TArray<TObjectPtr<AEyeSurvivor>> NetPassengers;
	UFUNCTION() void OnRep_Wrecked();
	/** (Edward) GUERRA CONDIVISA: chi entra vede il carro dell'esercito col suo colore. */
	UFUNCTION() void OnRep_ArmyLook();
	/** Lo simula questo computer (chi guida, o chi ospita se nessuno guida)? */
	bool IsSimulating() const;
	void SendNet(float Dt);
	void FollowNet(float Dt);
	void WreckLook();
	/** (Claude di Manu) i buchi a cubi nel guscio (Core/EyeCarve.h): chi ospita li dice a tutti. Un relitto si consuma fino a sparire. */
	void Carve(const FVector& At, float Radius);
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Carve(FVector_NetQuantize10 Local, float Radius);
	void CannonFX(const FVector& Muzzle);
	float NetClock = 0.f;
	uint8 SeenShots = 0;
	bool bBuilt = false;
	UPROPERTY() TObjectPtr<USceneComponent> Body;        // scocca: si inclina
	UPROPERTY() TObjectPtr<USceneComponent> Turret;      // carro: segue lo sguardo
	UPROPERTY() TObjectPtr<USceneComponent> SteerWheel;  // il volante (gira con lo sterzo)
	struct FWheel { USceneComponent* Pivot = nullptr; USceneComponent* Spin = nullptr; float Radius = 35.f; bool bFront = false; float RestZ = -1.e6f, Drop = 0.f; };
	TArray<FWheel> Wheels;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Headlights;
	TArray<UStaticMeshComponent*> Lamps;

	// misure (cm) e carattere
	float HalfLen = 200.f, HalfWid = 90.f, MaxSpeed = 2400.f, Accel = 900.f, StepUp = 60.f, WheelBase = 250.f;
	FVector Seat = FVector::ZeroVector;     // l'occhio del guidatore, in coordinate del veicolo
	FVector DoorLocal = FVector::ZeroVector;

	// stato
	FVector Pos = FVector::ZeroVector;      // il centro, a terra
	float Yaw = 0.f, Pitch = 0.f, Roll = 0.f;
	float Speed = 0.f, Steer = 0.f, VertVel = 0.f, Spin = 0.f;
	float TurretYaw = 0.f;
	float Reload = 0.f, HumTimer = 0.f, HitTimer = 0.f, RunTimer = 0.f;
	float IdleTime = 0.f;
	static bool GThird[7];
	mutable float Zone[ZNum] = {};          // quanta vita ha perso ogni zona (la somma e' MaxHealth - Health)
	void SyncZones() const;
	void AddZone(const FVector& At, float Damage);
	float ShotAt[2] = { -100.f, -100.f };   // l'ultimo colpo: cannone o mitragliera, razzi
	bool bGrounded = false;
	UPROPERTY(Replicated) float Health = 400.f;
	float MaxHealth = 400.f;
	UPROPERTY(ReplicatedUsing = OnRep_Wrecked) bool bWrecked = false;
	float SmokeTimer = 0.f;
	TWeakObjectPtr<AEyeSurvivor> Driver;
	float EyeHeight = 165.f;

	// l'esercito (MakeArmy)
	bool bArmy = false;
	uint8 ArmyTeam = 0;
	/** Per chi entra: la squadra (0 = non e' un carro d'esercito) e la vernice. */
	UPROPERTY(ReplicatedUsing = OnRep_ArmyLook) uint8 NetArmyTeam = 0;
	UPROPERTY(Replicated) FLinearColor NetArmyTint = FLinearColor::Black;
	bool bArmyPainted = false;
	void PaintArmy(const FLinearColor& Tint);
	bool bArmyHostile = false;
	int32 HitSide = -1;
	float ArmyBack = 0.f;   // in retromarcia dopo aver toccato un muro
	FVector ArmyGoal = FVector::ZeroVector;
	TWeakObjectPtr<AActor> ArmyTarget;
	float ArmyThink = 0.f;
	float ArmyAimYaw = 0.f;
	float ArmyPatrol = 0.f;
	void ArmyDrive(float Dt, float& OutThr, float& OutSteer);
	void FireCannonDir(const FVector& Dir, AActor* Who);
	bool bScriptDrive = false;
	float ScriptThrottle = 0.f, ScriptSteer = 0.f;
};
