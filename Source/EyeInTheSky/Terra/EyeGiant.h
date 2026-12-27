// EYE IN THE SKY - I COLOSSI DELLE TRE FAZIONI (boss grandi come palazzi).
//
// (Claude di Simo) Uno per fazione: il TITANO DELL'OCCHIO (rossi, rif. 03), l'ANGELO COLOSSALE (oro, rif. 02) e il RAGNO
// TITANO (Fnord, rif. 01). Il corpo e' fatto di cubetti da 30-40 cm presi dai modelli di Blender (Tools/colossi_blender.py ->
// Content/Colossi/*.col): ogni colpo stacca i cubetti che tocca. Ali, anelli, fucili sono pezzi (Terra/EyeRobotParts.h).
// Gli occhi sono il punto debole: spenti, si ferma e ci si sale. Un braccio o una zampa rovinati a meta' si staccano interi e
// cadono; senza una gamba (il ragno: senza tre zampe da un lato o quattro in tutto) o con mezzo corpo in meno crolla.
// Le ossa, i pezzi e la posa: Terra/EyeGiantBody.cpp. In rete li muove chi ospita: vedi Terra/EyeGiantNet.h.
// Ne arriva uno ogni tanto (AEyeGiant::UpdateSpawner, chiamato da AEyeColossi::Tick).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeCockpit.h"
#include "Terra/EyeRobotParts.h"
#include "EyeGiant.generated.h"

class UEyeBlockMesh;

UCLASS()
class EYEINTHESKY_API AEyeGiant : public AActor
{
	GENERATED_BODY()

public:
	AEyeGiant();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Ne fa arrivare uno ogni tanto vicino al giocatore (e toglie quelli rimasti troppo lontano). */
	static void UpdateSpawner(UObject* Ctx, float Dt);
	/** InFaction: 0 rossi, 1 oro, 2 verdi; -1 una fazione nemica di chi gioca, a caso. */
	static AEyeGiant* SpawnAt(UWorld* World, const FVector& Feet, float Yaw, int32 InFaction = -1);
	/** Un'esplosione (AEyeVoxelWorld::DetonateFX): stacca i blocchi dei giganti che tocca. */
	static void OnExplosion(const UObject* Ctx, const FVector& Center, float Radius);

	bool IsDead() const { return bDead; }
	/** 1 intero, 0 crollato. */
	float GetHealth() const;
	static const TCHAR* NameOf(int32 F) { return F == 0 ? TEXT("TITANO DELL'OCCHIO") : (F == 1 ? TEXT("ANGELO COLOSSALE") : TEXT("RAGNO TITANO")); }
	FString GetGiantName() const { return NameOf(Faction); }
	int32 GetFaction() const { return Faction; }
	/** Un modo sicuro di mirargli: dov'e' l'occhio (il punto debole) nel mondo. */
	FVector GetEyePoint() const;
	/** A che distanza dai piedi si sale (F). */
	float GetReach() const { return Faction == 2 ? 3200.f : 2600.f; }
	int32 GetCellCount() const { return CellsNow; }
	/** (Claude di Simo) spento (gli occhi distrutti, le gambe intere): sta fermo e ci si sale (F ai piedi). */
	bool IsOff() const { return bOff; }
	bool IsPiloted() const { return Pilot.IsValid(); }
	/** Il colosso guidato da P (o niente). */
	static void DebugThird(bool b) { GThirdView = b; }   // le prove
	void DebugPilot(class AEyeSurvivor* P);
	static AEyeGiant* PilotedBy(const UObject* Ctx, const class AEyeSurvivor* P);
	/** La sagoma per l'HUD (Terra/EyeVehicleHud.cpp). */
	void FillRide(struct FEyeRideInfo& I) const;
	bool IsPilotedBy(const UObject* O) const { return O && (const UObject*)Pilot.Get() == O; }
	/** (Claude di Simo) TUTTO IL CORPO e' solido: spinge fuori una sfera dai blocchi (gambe, busto, braccia, testa). */
	bool PushBody(FVector& Center, float Radius) const;

	// --- (Claude di Simo) IN RETE (Terra/EyeGiantNet.h): li muove chi ospita, chi entra ha dei "pupazzi" ---
	int32 GetNetId() const { return NetId; }
	/** Chi ospita: scrive lo stato di tutti i giganti in AEyeNetState::Giants. */
	static void PublishNet(UObject* Ctx);
	/** Chi e' entrato: fa nascere, muove e toglie i pupazzi come dice chi ospita. */
	static void ClientSync(UObject* Ctx);
	static AEyeGiant* FindByNetId(const UObject* Ctx, int32 Id);
	/** (Claude di Simo) il richiamo alla capitale: chi guida un gigante scende. */
	static void ReleasePilot(const UObject* Ctx, const class AEyeSurvivor* P);
	/** Chi ospita: un colpo (anche da chi e' entrato) stacca i blocchi e lo dice a tutti. */
	void NetHit(const FVector& At, float Radius, AActor* By);
	/** Chi e' entrato: lo stesso buco fatto da chi ospita. */
	void NetBlastFromHost(const FVector& At, const TArray<uint8>& Hits);
	/** Chi ospita: chi e' entrato sale (PlayerId) o scende (bOn falso). */
	bool SetRemotePilot(int32 PlayerId, bool bOn);
	int32 GetRemotePilot() const { return RemotePilotId; }
	void SetNetMove(const FVector& Pos, float H, float Ph, float Pitch) { NetPos = Pos; NetHeading = H; NetPhase = Ph; NetPitch = Pitch; }
	/** Un colpo arrivato dalla rete: bReal da chi lo guida a chi ospita, se no solo da vedere. */
	void NetShot(uint8 Kind, const FVector& From, const FVector& To, AActor* By, bool bReal);
	static void DuoTest(UObject* Ctx);   // prova -EyeGiantDuoTest

private:
	/** Le parti con le ossa: bipedi (rossi, oro) e ragno. Le destre (+Y) e le sinistre usano lo stesso modello, specchiato. */
	struct FPart
	{
		USceneComponent* Pivot = nullptr;
		UEyeBlockMesh* Mesh = nullptr;
		int32 Parent = -1;        // se la madre si stacca, si stacca anche lei
		bool bLeg = false;
		TSet<FIntVector> Eyes;    // i cubetti degli occhi ancora interi
		FBox Box = FBox(ForceInit);   // l'ingombro da intera (cm, attorno al perno)
		int32 Start = 0;
		bool bGone = false;       // staccata (cade, poi resta a terra)
		int32 FallState = 0;      // 0 attaccata, 1 cade, 2 a terra, 3 sparita, 4 segue la parte madre che cade
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float FallT = 0.f;
		mutable TSet<FIntVector> Coarse;   // cubetti a gruppi di 4x4x4: per le sfere grandi (le navi)
		mutable int32 CoarseAt = -1;
	};
	// gli indici (EyeGiantBody.cpp): 0 il corpo, 1 il busto (ragno: la pancia), 2 la testa
	enum EPart : int32 { Body = 0, Chest = 1, Head = 2, BLeg = 3, BArm = 6, BSide = 5, SLeg = 3, SArm = 19, SPalp = 23 };

	void Build();
	int32 AddPart(const TCHAR* Model, int32 Parent, bool bLeft, bool bLeg);
	/** Stacca i cubetti entro Radius (uu) da WorldPos: quanti ne ha tolti. OutHits: i colpi (parte, punto, raggio) per la rete. */
	int32 Blast(const FVector& WorldPos, float Radius, TArray<uint8>* OutHits = nullptr);
	/** Lo stesso colpo su una parte sola, nel suo spazio (uguale per tutti i giocatori, qualunque posa abbia). */
	int32 BlastPart(int32 Part, const FVector& Local, float Radius);
	/** Conta i cubetti rimasti. */
	void Count();
	/** La parte si stacca con quelle attaccate a lei (e i pezzi di Terra/EyeRobotParts.h). */
	void Sever(int32 Part);
	void TickFalling(float Dt);
	uint32 LimbMask() const;
	void ApplyLimbs(uint32 Mask);
	void TickDead(float Dt);
	/** Dov'e' il terreno sotto un punto (per i piedi), con calma. */
	float FootGround(int32 Foot, const FVector& World, float Dt);
	void PoseBiped(float Dt, float HeadPitch);
	void PoseSpider(float Dt, float HeadPitch);
	/** Le bocche delle armi ancora attaccate (mondo). */
	void Muzzles(TArray<FVector>& Out) const;
	// --- (Claude di Manu) LE ARMI, diverse per fazione (Terra/EyeGiantGuns.cpp) ---
	struct FGunShot { uint8 Kind = 0; int32 N = 0; FVector From = FVector::ZeroVector, To = FVector::ZeroVector, Last = FVector::ZeroVector; float T = 0.f, Len = 0.f, Arc = 0.f; bool bLive = false, bReal = false, bTrack = false; TWeakObjectPtr<AActor> By; };
	TArray<FGunShot> Shots;
	FVector Mark = FVector::ZeroVector;      // a cosa spara (e verso dove va, senza una preda)
	bool bMark = false, bBeamHot = false;
	float GunCool[2] = { 2.f, 5.f }, BeamHeat = 0.f;
	int32 ShotsFired = 0, Trampled = 0;      // per le prove
	bool FindMark(AActor* Tgt, FVector& Out) const;
	bool GunFrom(uint8 Kind, int32 N, FVector& Out) const;
	void Trigger(int32 W, const FVector& At, AActor* By, bool bTrack);
	void Launch(FGunShot& S, bool bReal);
	void TickShots(float Dt);
	void UpdateGuns(float Dt);
	void PilotGuns(float Dt, class AEyeSurvivor* P, class APlayerController* PC, bool bMenu);
	/** Il suolo vero sotto P (non i tetti). */
	float TrueGround(const FVector& P) const;
	void PlaceCockpit(float Dt);
	void HideHead(bool bHide);
	void Collapse(AActor* By);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	int32 Faction = 2;
	TArray<FPart> Parts;
	int32 EyePart = 0;                         // dove sta l'occhio grande
	FVector EyeLocal = FVector::ZeroVector;
	float FootZ[8] = {}, FootNext[8] = {}, FootGoal[8] = {};
	float Aim = 0.f;         // 0..1 le armi alzate
	bool bAiming = false;
	float Sink = 0.f;        // il ragno che crolla: quanto si e' abbassato (0..1)
	int32 NextMuzzle = 0;
	float PoseDt = 0.016f;
	int32 CellsStart = 0, CellsNow = 0, EyeStart = 0, EyeNow = 0;
	float Phase = 0.f;
	float Heading = 0.f;
	float StompCool = 3.f;
	// se il colosso e' della tua fazione combatte per te, se no viene per te e per gli altri
	TWeakObjectPtr<AActor> Prey;
	float PreyTimer = 0.f, MarkTimer = 0.f;
	AActor* ChoosePrey(class AEyeSurvivor* P, bool bFriendly) const;
	float Flash = 0.f;
	float DeadTime = 0.f;
	bool bSlammed = false;   // (Claude di Simo) il colpo a terra del crollo (una volta)
	uint32 Stance = 0;       // quali piedi sono a terra
	float LastFwd = 1.f;
	float DeadZ = 0.f;
	/** Fa scoppiare qualcosa senza farsi male da solo. */
	void Boom(const FVector& At, float Radius, float Damage, AActor* By);
	static const AEyeGiant* Mine;
	static bool GThirdView;   // (Claude di Simo) V: da fuori
	static bool GTestWalk;
	static bool GTestStill;
	static bool GTestFire;
	float GaitWeight = 0.f;
	bool bDead = false;
	bool bSeen = false;
	// (Claude di Simo) a pezzi: gamba spezzata = cade; occhi spenti = si ferma e si guida
	bool bOff = false;
	FEyeCockpit Cockpit;   // la cabina di guida standard, nella testa
	EyeRobot::FSet Robot;   // (Claude di Simo) i pezzi del ragno titano (rif. 01)
	friend void ::EyeRobotTest(UObject*, AEyeSurvivor*, float);
	TWeakObjectPtr<class AEyeSurvivor> Pilot;
	float PromptCool = 0.f;
	void CheckParts(AActor* By);
	void Pose(float HeadPitch);
	/** Il passo: quanto cammino in un giro di gambe (cm); quale piede tocca terra adesso (trema tutto). */
	float Cycle() const { return Faction == 2 ? 2600.f : 3000.f; }
	void Steps(float Amount);
	/** Da che parte andare per arrivare a Want senza entrare nei palazzi (gradi). Se non c'e' strada: dritto, e bWall. */
	float Steer(float Want, float Dt);
	/** Un palazzo davanti: lo sfonda (chi guida, o chi ospita). */
	void Smash(float Dt, float Fwd, AActor* By);
	/** L'altezza a cui stare: il terreno, non i tetti. */
	float WalkZ(const FVector& Loc, float Dt) const;
	/** Il posto piu' vicino a P dove un colosso sta in piedi senza palazzi addosso. */
	static FVector FindSpot(const class AEyeVoxelWorld* W, const FVector& P, int32 F);
	float SteerCool = 0.f, SteerOff = 0.f, SmashCool = 0.f;
	bool bWall = false;
	void UpdatePilot(float Dt, class AEyeSurvivor* P, class APlayerController* PC);
	void LeavePilot(bool bThrown);
	static void ColossiTest(UObject* Ctx, float Dt);   // prova -EyeColossiTest (anche -EyeGiantPilotTest)
	// (Claude di Simo) in rete
	int32 NetId = 0;
	bool bPuppet = false;          // chi e' entrato: lo muove chi ospita
	int32 RemotePilotId = -1;      // lo guida un altro giocatore (PlayerId)
	FVector NetPos = FVector::ZeroVector;
	float NetHeading = 0.f, NetPhase = 0.f, NetPitch = 0.f, HeadPitchNow = 0.f;
	void TickPuppet(float Dt, class AEyeSurvivor* P, class APlayerController* PC);
};
