// EYE IN THE SKY - LA GUERRA GALATTICA (Claude di Manu): LA FOLLA DELLE BATTAGLIE.
//
// Dove c'e' un giocatore, la battaglia per una citta' (Terra/EyeWar) diventa VERA: le truppe di ogni parte scendono in
// campo come una FOLLA di soldati e carri armati (anche 1000 e piu'), disegnati con poche mesh istanziate (cubi, sfere,
// cilindri colorati uno per uno: ogni fazione col suo aspetto). Ogni soldato e' in una SQUADRA (10-12, un ufficiale o un
// portabandiera, un pesante, un lanciarazzi); le squadre marciano in formazione per le strade della citta' (gli incroci
// della griglia dei palazzi), vanno ai punti da conquistare o li difendono, sparano, si riparano accucciandosi, cadono.
// Arrivano a ONDATE (dal bordo della battaglia, dalla parte della loro citta' piu' vicina, o dal cielo con le capsule).
//  - VICINO a un giocatore (40 m) un soldato della folla diventa un NEMICO VERO (AEyeTerraEnemy, con tutta la sua IA,
//    i pezzi che si staccano...) e torna folla quando ti allontani; lo stesso per i carri (AEyeVehicle) entro 80 m.
//  - I colpi dei giocatori colpiscono la folla (RayHit, da AEyeSurvivor::Fire), le esplosioni pure (Blast, da Detonate).
//  - I soldati che sparano ai giocatori o ai nemici veri usano i proiettili veri del regista (si schivano, fanno male).
// RETE: la folla la comanda chi ospita; agli altri arriva a pezzi (Multicast_Horde, 14 byte a soldato) e la muovono da
// soli fra un pacchetto e l'altro. I colpi di chi e' entrato vanno a chi ospita (Server_HordeHit).
#pragma once

#include "Terra/EyeBodies.h"
#include "CoreMinimal.h"
#include "Terra/EyeImpact.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Terra/EyeRobotParts.h"
#include "EyeHorde.generated.h"

class AEyeSurvivor;
class AEyeTerraEnemy;
class AEyeVehicle;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UEyeBodies;

namespace EyeHordeKind
{
	enum : uint8 { Rifle = 0, Heavy, Rocket, Sniper, Officer, Banner, Tank, Worker /* (Manu) l'operaio: non spara, rifa' le caserme */, Num };
}

/**
 * Le istanze della folla coi confini gia' pronti: il motore, per conto suo, li ricalcolava guardando tutti i 14000 pezzi
 * a ogni fotogramma.
 */
UCLASS()
class UEyeHordeISM : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	FBox LocalBox = FBox(ForceInit);
	virtual FBoxSphereBounds CalcBounds(const FTransform& T) const override { return LocalBox.IsValid ? FBoxSphereBounds(LocalBox).TransformBy(T) : FBoxSphereBounds(T.GetLocation(), FVector(100.f), 100.f); }
};

UCLASS()
class EYEINTHESKY_API AEyeHorde : public AActor
{
	GENERATED_BODY()

public:
	AEyeHorde();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AEyeHorde* Get(const UObject* Ctx, bool bCreate = false);
	/** (Claude di Manu) per le prove (-EyeCorpiTest): un soldato qui, senza squadra. */
	/** (prove) i soldati feriti: dove sono e quanti buchi hanno */
	int32 DebugWounds(TArray<FVector>* Where = nullptr) const;
	/** (Claude di Simo) i soldati vivi della folla, per la minimappa (quelli diventati nemici veri no: li conta gia'). */
	void MapUnits(TFunctionRef<void(uint16 Id, const FVector& Pos, const FVector& Vel, uint8 Side, uint8 Kind, bool bFires)> Each) const
	{
		for (const FUnit& X : Units) { if (X.bUsed && X.bAlive && !X.bRealFlag && !X.Real.IsValid() && !X.RealTank.IsValid()) { Each(X.Id, X.Pos, X.Vel, X.Side, X.Kind, X.bFiring); } }
	}
	/** (Claude di Manu) un caduto a terra entro R da P, non della parte NotSide e non gia' preso: i circuiti degli umani (EyeBleeding). */
	bool FallenNear(const FVector& P, float R, int32 NotSide, TFunctionRef<bool(uint16 Id)> Skip, uint16& OutId, FVector& OutAt) const
	{
		for (const FUnit& X : Units)
		{
			if (!X.bUsed || X.bAlive || X.bRealFlag || X.Side == NotSide || X.DeadTime < 0.4f || X.RealTank.IsValid()) { continue; }
			if (FVector::DistSquared(X.Pos, P) > R * R || Skip(X.Id)) { continue; }
			OutId = X.Id; OutAt = X.Pos;
			return true;
		}
		return false;
	}
	/** (Claude di Manu) mangiato da un Fnord: il corpo affonda e sparisce. */
	void Eaten(uint16 Id);
	/** (prove) un caduto della folla. */
	void DebugCorpse(uint8 Side, const FVector& At) { const int32 I = NewUnit(Side, 0, At, -1, -1); if (Units.IsValidIndex(I)) { Units[I].bAlive = false; Units[I].HP = 0.f; Units[I].DeadTime = 0.5f; } }
	int32 DebugUnit(uint8 Side, uint8 Kind, const FVector& At) { return NewUnit(Side, Kind, At, -1, -1); }
	/** (Claude di Manu) i MANICHINI di -EyePassoTest: soldati fermi al loro posto che camminano, corrono, si accucciano, cadono. */
	struct FPuppet { int32 I = -1; FVector At = FVector::ZeroVector; float Yaw = 0.f; };
	TArray<FPuppet> Puppets;
	float PuppetSpeed = 0.f, PuppetCrouch = 0.f;
	bool bPuppetAim = false, bPuppetHurt = false;
	bool bPuppetFar = false;             // (prova dei buchi) nessuno diventa un nemico vero
	bool IsPuppet(int32 I) const { return Puppets.ContainsByPredicate([I](const FPuppet& P) { return P.I == I; }); }
	void DebugPuppets(bool bHit, bool bKill);
	FString DebugSay(int32 I) const;

	// --- server ---
	/** Le citta' dove la battaglia e' vera (dal comando supremo, ogni secondo). */
	void SetLive(const TArray<int32>& Cities);
	/** Quanti soldati per parte entro R da P (vivi, anche quelli diventati veri; i carri contano 3). */
	void CountAt(const FVector& P, float R, int32 Out[4]) const;
	/** Quanti soldati per parte sono in campo in una citta'. */
	void AliveIn(int32 City, int32 Out[4]) const;
	/** Un punto e' cambiato di mano: le squadre scelgono il prossimo. */
	void OnPointCaptured(int32 Point, int32 Side);
	/** Un ordine del generale alle squadre della sua fazione. Ritorna quante squadre hanno obbedito. */
	int32 Command(AEyeSurvivor* By, int32 Faction, uint8 Order, const FVector& At);
	/** Rinforzi dal cielo (capsule) vicino a At: Count soldati (Tanks carri) della parte, nella citta' City (-1: liberi, ti seguono). */
	void DropIn(int32 City, int32 Side, int32 Count, int32 Tanks, const FVector& At, AEyeSurvivor* Leader);
	/** Le tue squadre: quante e quanti soldati (sul server; agli altri lo dice il numero nel pacchetto). */
	void LedBy(const AEyeSurvivor* P, int32& OutSquads, int32& OutSoldiers) const;
	/**
	 * (Manu) GLI OPERAI: Count operai della parte vanno a rifare la caserma distrutta del punto Point (Terra/EyeBarracks.cpp).
	 * bDrop: scendono in capsula a From; se no escono a piedi da From.
	 */
	void SendWorkers(int32 City, int32 Side, int32 Point, int32 Count, const FVector& From, bool bDrop, bool bEscort = false);   // bEscort: con loro scende una squadra che tiene il rettangolo
	/** (Manu) Entro R da P: quanti combattenti (i carri 3) e quanti operai per parte. */
	/** (Claude di Manu) una squadra che tiene un posto (una trincea); con GoTo ci va da At. */
	bool PostSquad(int32 City, int32 Side, int32 Count, const FVector& At, const FVector& Toward, const FVector* GoTo = nullptr, const TArray<FVector>* Where = nullptr);   // (costruzioni) Where: ognuno nasce proprio li' (le statue nella sala del tempio), non in fila per strada
	void FightersAndWorkersAt(const FVector& P, float R, int32 OutFighters[4], int32 OutWorkers[4], float Up = 1e9f) const;   // Up: (costruzioni) quanto al massimo piu' su o piu' giu'
	/** (Claude di Manu) Quanti combattenti per parte dentro il rettangolo di una caserma (a qualsiasi piano). */
	void CountInRect(const FVector& Feet, float Half, int32 Out[4]) const;
	/** (Claude di Manu, prove) Cadono tutti quelli che non sono di Keep attorno a P, come sotto i colpi di chi gioca: i muri restano. */
	int32 ClearFoes(const FVector& P, float Half, int32 Keep);
	/** Le squadre di operai: ce n'e' una per quel punto? quante in citta'? e spostane una li'. */
	bool HasWorkersFor(int32 Point, int32 Side) const;
	bool HasGuardFor(int32 Point, int32 Side) const;   // una squadra di guardia (o la scorta che scende) per quel punto
	int32 CrewsIn(int32 City, int32 Side) const;
	bool RedirectWorkers(int32 City, int32 Side, int32 Point);

	// --- i supporti (tutti i computer vedono; i danni li fa chi ospita) ---
	void PlaySupport(uint8 Kind, const FVector& From, const FVector& To, int32 Faction, bool bVisual = true);

	// --- i colpi ---
	/** Un colpo del giocatore di questo computer: colpisce un soldato della folla? (OutHit dove, OutId chi). */
	static bool RayHit(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit, int32& OutId, int32 IgnoreSide = -1);
	/** Danno a un soldato della folla (Id). Su chi e' entrato lo spedisce a chi ospita. */
	static void HitUnit(const UObject* Ctx, int32 Id, float Damage, const FVector& Point, AActor* By);
	/** Un'esplosione: i soldati della folla attorno prendono danno (chiamata da AEyeVoxelWorld::Detonate). */
	static void Blast(const UObject* Ctx, const FVector& Center, float Radius, float Damage, AActor* By);
	/** (Claude di Simo) le pozze d'acido non bruciano questa parte (-1: tutti). */
	static inline int32 SpareSide = -1;
	/** Sul server: applica (anche quelli arrivati dalla rete). */
	/** (Claude di Simo) Gli oggetti da campo: cura (Heal) o stordisce (Daze secondi) i soldati attorno. OnlySide / Spare: -1 = tutti / nessuno. */
	void FieldTouch(const FVector& At, float R, int32 OnlySide, int32 Spare, float Heal, float Daze, bool bOnlyTanks);
	void NetHit(int32 Id, float Damage, const FVector& Point) { ServerHit(Id, Damage * HitMul(Id), Point, false, 0.f); }
	void ServerHit(int32 Id, float Damage, const FVector& Point, bool bBlast, float Radius);

	// --- rete ---
	void ReceivePacket(const TArray<uint8>& Data);

	/** Per lo schermo e le prove. */
	int32 NumAlive() const { return AliveCount; }
	float LastPacket = -100.f;   // (Claude di Simo) l'ultimo pacchetto della folla arrivato (chi entra)
	float GetTime() const { return Time; }
	int32 CountUsed() const { int32 N = 0; for (const FUnit& U : Units) { N += U.bUsed ? 1 : 0; } return N; }
	/** (Claude di Simo) Le prove in rete: quanti soldati vivi entro R da P (e quanti per fazione). */
	/** Per le prove: scrive nel log le squadre di una parte e quanto sono lontane da At. */
	void DumpSquads(int32 Side, const FVector& At) const;
	/** (prove) dove stanno, uno per uno, quelli mandati verso At. */
	FString WhereAre(int32 Side, const FVector& At) const;
	/** Quanti soldati di Side sono dentro la cupola della citta' (anche a scudo spento). */
	int32 CountInside(int32 City, int32 Side, bool bTanks = false) const;
	int32 CountNear(const FVector& P, float R, int32 OutSides[4]) const
	{
		int32 N = 0;
		for (int32 s = 0; s < 4; ++s) { OutSides[s] = 0; }
		for (const FUnit& U : Units) { if (U.bUsed && U.bAlive && FVector::DistSquared(U.Pos, P) < R * R) { ++N; ++OutSides[U.Side & 3]; } }
		return N;
	}
	int32 NumReal() const { return RealCount; }
	/** Il soldato della folla piu' vicino a P di una parte (per le prove): falso se nessuno. */
	bool NearestUnit(const FVector& P, int32 Side, FVector& Out) const;
	/** Per le prove: colpi sparati, a segno e caduti per parte. */
	FString DebugStats() const;
	/** Per le prove: quanti stanno piu' in alto della strada (sui lampioni, sui tetti). */
	FString DebugFloating() const;
	/** Per le prove: quante squadre e soldati per compito, e quante senza. */
	FString DebugDuties() const;
	/** Per le prove: a che punto sono gli attacchi. */
	FString DebugPlan() const;
	/** La caserma che una parte sta attaccando in citta', e da dove (falso: nessuna). */
	bool AttackOn(int32 City, int32 Side, int32& OutPoint, FVector& OutRally) const;

private:
	struct FUnit
	{
		FVector Pos = FVector::ZeroVector;
		FVector Vel = FVector::ZeroVector;
		FVector Want = FVector::ZeroVector;   // dove vuole andare (il suo posto nella formazione)
		FVector FallDir = FVector::ForwardVector;
		float Yaw = 0.f;
		float AimPitch = 0.f;
		float GroundZ = 0.f;
		float GroundTimer = 0.f;
		float HP = 100.f;
		float MaxHP = 100.f;
		float FireCD = 0.f;
		float ThinkCD = 0.f;
		float Anim = 0.f;
		float FlightPhase = 0.f;
		float SightTime = 0.f;
		float Crouch = 0.f;
		float Recoil = 0.f;
		float DeadTime = 0.f;
		float NetAge = 0.f;
		float Flash = 0.f;
		EyeImpact::FFlight Fly;             // (Claude di Simo) il corpo che vola via
		// (Claude di Manu) solo per gli occhi (Render): la posa insegue i numeri veri, cosi' niente scatta
		FVector2f ShowVel = FVector2f::ZeroVector, Tilt = FVector2f::ZeroVector;   // velocita' vista dal corpo; quanto si butta (parte, frena, scarta)
		float ShowYaw = 0.f, ShowAim = 0.f, ShowHP = -1.f, Flinch = 0.f, Rest = 0.f, Turn = 0.f, Reload = 0.f, Hurt = 0.f;   // Rest: 1 = fucile basso, nessuno da mirare
		int32 Squad = -1;
		int32 City = -1;
		int32 Target = -1;                  // un altro soldato della folla
		TWeakObjectPtr<AActor> TargetActor; // un giocatore o un nemico vero
		TWeakObjectPtr<AEyeTerraEnemy> Real;
		TWeakObjectPtr<AEyeVehicle> RealTank;
		uint16 Id = 0;
		uint8 Side = 0;
		uint8 Kind = 0;
		uint8 Slot = 0;                     // il posto nella squadra
		bool bAlive = false;
		bool bUsed = false;
		bool bFiring = false;
		bool bRealFlag = false;             // (chi e' entrato) e' diventato un nemico vero: non lo si disegna
		bool bDirty = true;                 // i colori vanno rimessi
		// (Claude di Manu) attorno alle caserme (Terra/EyeHordeTactics.cpp)
		int16 Base = -1;                    // la caserma vicina
		int16 Dome = -1;                    // e' dentro lo scudo acceso di questa
		bool bHold = false;                 // resta al suo posto anche sotto il fuoco
		float Stuck = 0.f, Ghost = 0.f;
		// (Claude di Manu) i buchi a cubetti (Terra/EyeHordeWounds.cpp)
		TArray<FEyeWound> Wounds;
		uint8 WoundSend = 0;                // quante volte ancora va detto subito agli altri
		FTransform LaidRoot;                // il corpo a terra: dov'e' (per colpirlo ancora)
		bool bLaid = false;
		float Torn = 0.f;                   // quanto e' gia' stato fatto a pezzi da morto
		bool bGiven = false;                // gia' passati al nemico vero
		float GiveIn = 0.f;
	};
	struct FSquad
	{
		int32 City = -1;
		uint8 Side = 0;
		uint8 Mode = 0;                     // ESquadMode
		int32 GoalPoint = -1;
		FVector Goal = FVector::ZeroVector;
		FVector Anchor = FVector::ZeroVector;
		FVector Heading = FVector::ForwardVector;
		TArray<FVector> Path;
		int32 PathI = 0;
		float Repath = 0.f;
		float Contact = 0.f;                // da quanto vede il nemico (si ferma a sparare)
		float Rush = 0.f;                   // ondata d'assalto: corre avanti sotto il fuoco
		int32 Members = 0;
		int32 Start = 0;
		TWeakObjectPtr<AEyeSurvivor> Leader;
		bool bUsed = false;
		bool bTanks = false;
		// (Claude di Manu) IL COMPITO: nessuna squadra sta ferma o gira a caso, nemmeno nelle capitali in pace
		uint8 Duty = 0;                     // EDuty
		int32 Leg = 0;                      // la tappa (ronda) o il viaggio (rifornimenti: pari carica, dispari consegna)
		float Wait = 0.f;                   // la sosta alla tappa
		uint8 Role = 0;                     // ERole: cosa fa nell'assalto
		uint8 Order = 0;                    // la prima, la seconda... con lo stesso ruolo
		bool bRaid = false;                 // (Claude di Manu) gli incursori: vanno a rompere il nucleo della citta'
	};
	enum EDuty : uint8 { DutyNone = 0, DutyGuard /* tiene un punto, faccia fuori */, DutyPatrol /* gira fra i punti, corre dove attaccano */, DutySupply /* porta casse e operai da una caserma all'altra */ };
	enum ESquadMode : uint8 { Attack = 0, Defend, Follow, HoldPos, MoveTo, Retreat, Build /* (Manu) operai al cantiere */ };

	enum ERole : uint8 { RoleAssault = 0 /* entra nel rettangolo */, RoleFire /* copre da lontano */ };
	// (Claude di Manu) LA TESTA DEI SOLDATI (Terra/EyeHordeTactics.cpp)
	/** L'attacco di una parte in una citta': una caserma alla volta, prima il raduno e poi tutti insieme. */
	struct FAttack { int32 Target = -1; uint8 Stage = 0; float T = 0.f; int32 Peak = 0; FVector Rally = FVector::ZeroVector, Dir = FVector::ForwardVector; };
	TMap<int32, FAttack> Attacks;       // citta' * 4 + parte
	void PlanAttack(int32 City, int32 Side);
	/** Una squadra che uscira' dal portone della caserma Point, per tenere Post o per l'attacco. */
	struct FMuster { int32 City = -1, Point = -1, Post = -1; uint8 Side = 0; bool bAttack = false; float At = 0.f; };
	TArray<FMuster> Musters;
	bool CanMuster(int32 Point, int32 Side) const;
	void Muster(int32 City, int32 Side, int32 Point, int32 Post, bool bAttack);
	void MusterTick();
	bool PostOf(const FUnit& U, const FSquad& Q, FVector& Out, bool& bHold) const;
	void NearBase(FUnit& U) const;
	/** Il prossimo passo per arrivare a To girando attorno alla caserma vicina, o passando dal portone. */
	FVector Route(const FUnit& U, const FVector& To) const;
	bool Walled(const FVector& P, float FeetZ) const;
	void StepUnit(FUnit& U, float Dt);
	/** (Claude di Manu) nessuno entra dentro a nessuno (Terra/EyeHordeApart.cpp). */
	void KeepApart(float Dt);

	// --- server ---
	void ServerTick(float Dt);
	void Commander(int32 City, float Dt);
	int32 SpawnSquad(int32 City, uint8 Side, int32 Count, const FVector& At, const FVector& Toward, bool bTanks, bool bDrop, float Step = 200.f);
	int32 NewUnit(uint8 Side, uint8 Kind, const FVector& At, int32 Squad, int32 City);
	int32 SpawnWorkerSquad(int32 City, uint8 Side, int32 Point, int32 Count, const FVector& At);
	/** (Claude di Simo) quanto morde su questo soldato (carne, corazza, insetto) il colpo di adesso. */
	float HitMul(int32 Id) const;
	void FlyDead(FUnit& U, float Dt);
	void KillUnit(int32 I, const FVector& Dir, bool bCount);
	void FreeUnit(int32 I);
	void ThinkSquad(int32 S, float Dt);
	void ThinkUnit(int32 I, float Dt);
	/** (Claude di Manu) da' un compito a ogni squadra che difende la citta' (ogni 3 s, dal comandante). */
	void AssignDuties(int32 City);
	/** Il compito della squadra: la prossima tappa, la consegna. */
	void ThinkDuty(int32 SI, float Dt);
	/** Dove guarda chi e' fermo al suo posto: fuori dal punto che difende. */
	float WatchYaw(const FUnit& U) const;
	void MoveUnit(FUnit& U, float Dt, bool bAuthority);
	void Fire(int32 I);
	/** (Claude di Manu) Il nucleo che la squadra di U e' venuta a rompere: true se ce l'ha a tiro (OutAt: dove mirare). */
	/** La guardia del nucleo: una squadra di chi governa sta li' davanti. */
	void GuardCore(int32 City);
	bool CoreInFront(const FUnit& U, FVector& OutAt) const;
	/** Un colpo a vista sul nucleo (il danno lo conta AEyeWar::CoreTick, uomo per uomo). */
	/** Il generatore della caserma che sta assaltando, se e' nella sala e lo scudo e' su. */
	int32 HeartInFront(const FUnit& U, FVector& OutAt) const;
	void ShootCore(FUnit& U, const FVector& At);
	void Promote(float Dt);
	void SendNet(float Dt);
	void PlanPath(FSquad& Q, const FVector& To);
	int32 ChoosePoint(const FSquad& Q) const;
	/** (Claude di Manu) L'assedio a fasi: la fase in corso (0 nessuna), e se quel punto e' il bersaglio della fase. */
	int32 SiegePhase(int32 City) const;
	bool IsSiegeTarget(const FSquad& Q, int32 Point) const;
	bool LineBlocked(int32 City, const FVector& A, const FVector& B) const;
	float Ground(const FVector& P) const;
	/** Il suolo sotto i piedi (non la cima di cio' che sta sopra la testa). */
	float Below(const FVector& P) const;
	void BuildGrid();
	int32 FindTarget(const FUnit& U, float Range, AActor*& OutActor) const;
	bool IsHostile(int32 SideA, int32 SideB) const { return SideA != SideB; }

	// --- tutti ---
	void Render(float Dt);
	void InitMeshes();
	void PaintUnit(int32 I);
	void UpdateSupports(float Dt);
	void ClientTick(float Dt);
	void Tracer(const FVector& From, const FVector& To, int32 Side, uint8 Kind);

	TArray<FUnit> Units;
	TArray<FSquad> Squads;
	TArray<int32> FreeUnits;
	int32 DbgShots[4] = { 0, 0, 0, 0 }, DbgHits[4] = { 0, 0, 0, 0 }, DbgDead[4] = { 0, 0, 0, 0 }, DbgAtPlayer[4] = { 0, 0, 0, 0 };
	TMap<uint16, int32> ById;
	uint16 NextId = 1;
	TArray<int32> LiveCities;
	TMap<int32, float> CityTimers;      // le ondate di ogni citta' (citta' * 4 + parte)
	TMap<FIntPoint, TArray<int32>> Grid;
	struct FLot { FIntPoint Min = FIntPoint::ZeroValue, Max = FIntPoint::ZeroValue; float Top = 0.f; bool bValid = false; };
	mutable TMap<uint64, FLot> LotCache;
	/** Il palazzo del lotto dove cade P (nella citta' City), se c'e'. */
	const FLot* LotAt(int32 City, const FVector& P) const;
	/** Se P e' dentro un palazzo, lo sposta sulla strada piu' vicina. */
	FVector StreetSnap(int32 City, const FVector& P) const;
	int32 AliveCount = 0;
	int32 RealCount = 0;
	int32 RealTanks = 0;
	float GridTimer = 0.f;
	float PromoteTimer = 0.f;
	float NetTimer = 0.f;
	int32 NetCursor = 0;
	TArray<int32> NetCursors;     // uno per ogni gruppo di giocatori lontani fra loro
	uint32 NetTurn = 0;
	float DbgSecAt = 0.f; int32 DbgSent = 0, DbgNotReady = 0, DbgNoOrigin = 0;   // (Claude di Simo) prove -EyeHordeNet
	float SoundBudget = 0.f;
	float BoomBudget = 0.f;       // le esplosioni VERE (che scavano i blocchi) della folla: poche al secondo
	int32 DbgBooms = 0, DbgSpawns = 0, DbgDespawns = 0;
	float Time = 0.f;
	int32 Frame = 0;

	// i supporti in volo (bombardamento, cannoniera, capsule)
	struct FSupport
	{
		uint8 Kind = 0;
		FVector From = FVector::ZeroVector, To = FVector::ZeroVector;
		float T = 0.f;
		float Len = 1.f;
		int32 Faction = 0;
		int32 Done = 0;     // capsule: 1 se la squadra seguira' chi l'ha chiamata
		int32 Build = -1;   // (Manu) capsule degli operai: la caserma da rifare
		int32 Workers = 0;  // e quanti
		bool bEscort = false;   // (Claude di Manu) con la scorta
		int32 Count = 0;    // i colpi gia' sparati
		float Next = 0.f;
		bool bVisual = false;   // solo da vedere (chi ospita ha gia' il suo)
		float ShotAt = -1.f;    // (Claude di Manu) abbattuta dalla contraerea a questo punto del volo (0..1); -1 no
	};
	TArray<FSupport> Supports;
	TArray<TWeakObjectPtr<AEyeSurvivor>> PendingLeaders;   // chi aspetta le sue capsule (le squadre lo seguiranno)
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> GunRoot;   // (Claude di Simo) la cannoniera del supporto col modello della sua fazione
	EyeRobot::FSet GunLook[3];

	// --- il disegno: un pezzo per soldato in ogni mesh istanziata ---
	static constexpr int32 MaxUnits = 700;   // (Claude di Manu) 280 vivi piu' i caduti ancora a terra
	static constexpr int32 CubesPer = 9;
	static constexpr int32 SpheresPer = 1;
	static constexpr int32 CylsPer = 2;
	static constexpr int32 GlowsPer = 1;
	UPROPERTY() TObjectPtr<UEyeHordeISM> CubeISM;
	UPROPERTY() TObjectPtr<UEyeHordeISM> SphereISM;
	UPROPERTY() TObjectPtr<UEyeHordeISM> CylISM;
	UPROPERTY() TObjectPtr<UEyeHordeISM> GlowISM;
	TArray<FTransform> CubeXf, SphereXf, CylXf, GlowXf;
	bool bMeshes = false;
	int32 UploadUnits = 0;        // quanti posti (dall'inizio) mandare alla scheda video
	double DbgServerMs = 0.0, DbgRenderMs = 0.0;
	int32 DbgFrames = 0;
	bool bColorsDirty = false;
	// (Claude di Manu) i corpi fatti in Blender (Terra/EyeBodies): se ci sono, i soldati si disegnano con quelli
	UPROPERTY() TObjectPtr<UEyeBodies> Bodies;
	struct FBodyIds
	{
		int32 R[9], P[7], RO[4], PO[3], Legs[4], O[9], V[9], Gun[3][5], Arm[8], Hammer = -1, Banner = -1, Crate[3];
		// (Claude di Simo) i corpi nuovi: [0] interi, [1] col guscio saltato
		int32 CI[3][2][10], CF[3][2][5], CQ[3][2][4], CLeg[3], CShin[3];
		int32 MG[5], MGLegs[4], MGArm[4];   // (Claude di Manu) i banditi: busto, tre fiori, braccia   // le nove classi (Tools/folla_classi_blender.py): [classe][intero, rotto]
		int32 I[2][7], IArm[2][4], Coat[2], Pod[2], S[2][5], Soul = -1, W[2][4], WLeg[2], WShin[2];   // (Claude di Manu) femore e tibia
		bool bKnees = false;
		int32 Tank[3][6];   // i pezzi del mezzo corazzato di ogni fazione
		bool bTanks = false;
		bool bInit = false;
	} BI;
	/** Per gli occhi: la posa di un soldato insegue i suoi numeri veri (giro, mira, slancio, colpo preso). */
	void Pose(FUnit& U, float Dt);
	// (Claude di Manu) le ferite (Terra/EyeHordeWounds.cpp)
	static constexpr int32 MaxWounds = 6;
	void AddWound(FUnit& U, const FVector& World, const FVector& Dir, float Radius, float Cap = 0.f);
	void HitCorpse(FUnit& U, const FVector& Point, const FVector& Dir, float Damage);   // anche i caduti si rompono
	void Chips(const FUnit& U, const FVector& Point, const FVector& Dir, int32 Count) const;   // i cubetti che saltano via
	void BlastWounds(FUnit& U, const FVector& Center, float F);
	void TakeWounds(FUnit& U, const AActor* From);     // il nemico vero torna folla: si tiene i suoi buchi
	void GiveWounds(float Dt);                         // la folla diventa un nemico vero: i buchi passano a lui
	void WriteWounds(FUnit& U, TArray<uint8>& Tail);
	void ReadWounds(const TArray<uint8>& Data, int32 At);
	void BodyTank(FUnit& U, const FTransform& Root);   // (Claude di Manu) il carro lontano col modello vero
	void BodyUnit(int32 I, const FUnit& U, const FTransform& Root, const EyeBody::FStance& St, float Big, float Aim, float Kick);
};
