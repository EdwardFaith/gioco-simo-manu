// EYE IN THE SKY - GLI ABITANTI DELLE CITTA' (Claude di Manu).
//
// Ogni citta' ha la gente della fazione che la governa: camminano sui marciapiedi, si fermano a parlare, scappano quando
// si spara. Se la citta' cambia padrone cambiano anche loro.
// QUANDO LA CITTA' E' DISTRUTTA LA RIPARANO (come il ragno con la nave), un giro OGNI 45 MINUTI: portano via le macerie e
// rimettono i blocchi uno a uno, dal basso, com'erano. Se la citta' e' sotto attacco aspettano la fine della battaglia.
//
// Le persone sono disegnate e mosse da ogni computer per conto suo (come il traffico: non passano dalla rete); i BLOCCHI
// li rimette solo chi ospita, e arrivano a tutti come ogni altro blocco cambiato.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeBodies.h"
#include "GameFramework/Actor.h"
#include "EyeCitizens.generated.h"

class AEyeVoxelWorld;
class AEyeSurvivor;
class UEyeHordeISM;
class UEyeBodies;

UCLASS()
class EYEINTHESKY_API AEyeCitizens : public AActor
{
	GENERATED_BODY()

public:
	AEyeCitizens();
	virtual void Tick(float DeltaSeconds) override;
	static AEyeCitizens* Get(const UObject* Ctx, bool bCreate = false);

	/** Da AEyeVoxelWorld::SetVoxel: un blocco e' cambiato (bFalling: macerie di un crollo che si posano). */
	static void OnVoxel(const AEyeVoxelWorld* W, const FIntVector& V, uint8 Old, uint8 New, bool bFalling);
	/** Finche' esiste, i blocchi cambiati non sono "danni" (la nave che decolla, gli scaffali saccheggiati). */
	struct FMute
	{
		FMute() { ++Depth; }
		~FMute() { --Depth; }
		static int32 Depth;
	};

	/** I colpi (chiamati dalla folla): gli Id degli abitanti cominciano da FirstId. */
	static constexpr int32 FirstId = 0x10000;
	bool RayHit(const FVector& Start, const FVector& Dir, float& Best, FVector& OutHit, int32& OutId) const;
	void Hit(int32 Id, const FVector& Point, bool bBlast = false);
	/** Sta rimettendo a posto i blocchi: togliere una maceria non fa partire il controllo dei crolli. */
	static bool IsRestoring();
	void Blast(const FVector& Center, float Radius);
	/** (Claude di Simo) un veicolo li investe: chi sta nella sagoma (coordinate del veicolo) viene travolto. Quanti. */
	int32 RunOver(const FTransform& Vehicle, float HalfLen, float HalfWid, const FVector& Dir);

	/** Per le prove. */
	int32 NumAlive() const;
	int32 NumBuilders() const;
	int32 NumBroken() const;
	/** (Claude di Manu) Quanti blocchi mancano ai palazzi della citta', e l'ordine di rimetterli subito (gli operai, F7). */
	int32 BrokenIn(int32 City) const;
	void OrderRepair(int32 City);
	bool Nearest(const FVector& P, FVector& Out) const;
	/** (Claude di Simo) IN RETE: quando chi e' entrato sta nel mondo caricato da chi ospita, gli abitanti li muove chi ospita
	 *  (Multicast_Citizens, 5 volte al secondo) e chi e' entrato vede le stesse persone; lontano, ognuno ha i suoi. */
	void NetPacket(const TArray<uint8>& Data);
	void NetHit(int32 Id, const FVector& Point, bool bBlast) { Hit(Id, Point, bBlast); }
	void NetBlast(const FVector& Center, float Radius) { Blast(Center, Radius); }
	bool IsNetCopy() const { return bCovered; }

private:
	enum class ETask : uint8 { Walk, Idle, Flee, Build };
	struct FCit
	{
		FVector Pos = FVector::ZeroVector, Goal = FVector::ZeroVector, FallDir = FVector::ForwardVector, Away = FVector::ForwardVector;
		float Yaw = 0.f, Speed = 0.f, MaxSpeed = 150.f, Anim = 0.f, Wait = 0.f, Dead = 0.f, Scale = 1.f, Tool = 0.f, Stuck = 0.f, GroundT = 0.f, GroundZ = 0.f, Lane = 1.5f;
		float Act = 0.f, Hello = 0.f, Run = 0.f;   // (Claude di Simo) quanto e' preso dal suo gesto; saluta (>0) o ha gia' salutato (<0); quanto sta scappando
		FLinearColor Cloth = FLinearColor::White;
		FIntPoint Site = FIntPoint::ZeroValue;
		int8 Side = 3;
		int8 Dir = 1;
		uint8 Axis = 0;
		uint8 Lost = 0;     // i pezzi persi (PHead...)
		uint8 Style = 0;
		ETask Task = ETask::Walk, Painted = ETask::Walk;
		bool bUsed = false, bAlive = false, bDirty = true, bArrived = false;
		int16 Zone = -1;    // (Claude di Simo) la citta' dove cammina (in rete ognuno nella sua)
		uint8 Seed = 0;     // altezza e colore dei vestiti (uguali per tutti)
		FVector NetPos = FVector::ZeroVector, NetVel = FVector::ZeroVector;
		float NetYaw = 0.f;
		EyeImpact::FFlight Fly;   // (Claude di Simo) il corpo che vola via
		TArray<FEyeWound> Wounds; // (Claude di Manu) i buchi a cubetti
		uint8 WoundSend = 0;
	};
	struct FSite
	{
		TMap<FIntVector, uint8> Cells;    // com'era il blocco
		TSet<FIntVector> Rubble;          // macerie da portare via
		TArray<FIntVector> Order;         // dal piu' alto al piu' basso (si prende dal fondo)
		double LastHit = 0.0;
		int32 City = -1;
		bool bOrdered = false;
		bool bForce = false;              // (Claude di Manu) l'ha ordinato un giocatore: anche in battaglia
		bool bDue = false;                // e' arrivato il suo turno di riparazione (ogni 45 minuti)
	};
	struct FZone
	{
		FVector2D Center = FVector2D::ZeroVector;   // voxel
		double R2 = 0.0;
		int32 Ground = 0;
		int32 City = -1;
		bool bCapital = false;
	};

	void Voxel(const FIntVector& V, uint8 OldT, uint8 NewT, bool bFalling);
	int32 ZoneOf(const FIntVector& V) const;
	bool InBattle(int32 City) const;
	bool IsReady(const FSite& S) const;
	void Repair(AEyeVoxelWorld& W, float Dt);
	void Populate(AEyeVoxelWorld& W, const AEyeSurvivor& Me, float Dt);
	void AssignBuilders(AEyeVoxelWorld& W, const AEyeSurvivor& Me);
	bool WorkSpot(const AEyeVoxelWorld& W, const FSite& S, FVector& Out) const;
	void NextCorner(FCit& C, const FZone& Z) const;
	void Move(AEyeVoxelWorld& W, FCit& C, float Dt);
	void ThrowBlocks(const AEyeSurvivor& Me);
	enum : uint8 { PHead = 1, PArmL = 2, PArmR = 4, PLegL = 8, PLegR = 16, PBody = 32, PAll = 63 };
	/** Stacca quei pezzi: volano via col sangue (come i nemici). */
	void Tear(int32 I, uint8 Bits, const FVector& Dir, float Force);
	void Paint(int32 I);
	/** (Claude di Manu) Dov'e' il corpo (in piedi, steso, in volo); i buchi stanno nel suo spazio. */
	FTransform RootOf(const FCit& C) const;
	void Wound(FCit& C, const FVector& World, float Radius);
	void Render();
	void InitMeshes();

	UPROPERTY() TObjectPtr<UEyeHordeISM> Cubes;
	UPROPERTY() TObjectPtr<UEyeHordeISM> Spheres;
	UPROPERTY() TObjectPtr<UEyeHordeISM> Cyls;
	UPROPERTY() TObjectPtr<UEyeHordeISM> Glows;
	// (Claude di Manu) i corpi fatti in Blender (Terra/EyeBodies): se ci sono, la gente si disegna con quelli
	UPROPERTY() TObjectPtr<UEyeBodies> Bodies;
	TArray<int32> BodyIds;
	void BodyCit(int32 I, const FCit& C, const FTransform& Root, float Walk, float ArmL, float ArmR, float Lean, bool bTool);
	TArray<FTransform> CubeXf, SphereXf, CylXf, GlowXf;
	TArray<FCit> People;
	uint32 HoleTurn = 0;
	TArray<FZone> Zones;
	TMap<FIntPoint, FSite> Sites;
	TSet<FIntVector> Placed;                  // blocchi messi dai giocatori (e dalle navi posate): non sono della citta'
	TArray<TPair<FIntVector, uint8>> Fixed;   // appena rimessi: gli operai ci lanciano sopra il blocco
	mutable int32 LastZone = 0;
	mutable TMap<int32, TPair<double, bool>> BattleCache;
	int32 HereZone = -1;
	double NextRepair = 0.0;                  // chi ospita: il prossimo giro di riparazioni
	float RepairT = 0.f, SpawnT = 0.f, AssignT = 0.f, HereT = 0.f;
	double LastMsg = -1000.0;
	bool bMeshes = false, bRestoring = false;
	// (Claude di Simo) in rete
	struct FHere { int32 Zone = -1; float T = 0.f, Spawn = 0.f; };
	TMap<int32, FHere> Heres;
	bool bCovered = false;
	float SendT = 0.f;
	double LastPacket = 0.0;
	TArray<uint8> GoneOut;   // chi e' andato in mille pezzi (indice, pezzi, direzione)
	void SendNet(float Dt);
	void PuppetTick(float Dt);
	void Dress(FCit& C) const;
};
