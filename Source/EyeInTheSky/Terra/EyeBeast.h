// EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI DEI PIANETI: uno per pianeta, scelti da Simo (PIANETI.md).
//
//   VERME DELLE SABBIE (Ruggine): viaggia sotto terra e sente i PASSI (fermo o accovacciato non ti trova). Salta fuori e si rituffa, o si alza e
//     sputa massi: con la bocca aperta la gola accesa e' il punto debole.
//   YETI (Gelo): pugni a terra, massi di ghiaccio, la carica (se sbatte in un palazzo resta stordito). Punto debole: il cuore di ghiaccio, gli occhi.
//   SALAMANDRA (Brace): il soffio di fuoco (poi riprende fiato a bocca aperta), la frustata di coda, le palle di lava. Punto debole: la gola, la
//     bocca di lava sulla schiena, gli occhi.
//   LEVIATANO (Abisso): il corpo del verme, ma vive in MARE: salta da un'acqua all'altra e spazza la riva con un getto. Punto debole: la gola.
//   GUARDIANO DEL TEMPIO (Selva): le ossa dello yeti; il raggio dell'occhio (poi resta accecato), le radici sotto i piedi. Punto debole: l'occhio.
//   MANTA DEL CIELO (Gran Banda): vola; la picchiata, la pioggia di spore, poi si posa a riprendere fiato. Senza un'ala cade e non si rialza piu'.
//     Punto debole: la sacca di spore sotto la pancia, gli occhi.
//   I TRE BOSS DEI PIANETI-CASA non arrivano da soli: dormono in una tana (EyeHiddenLairs), perche' a casa si sta tranquilli.
//   MASTINO DI FERRO (Terra): le ossa della salamandra; il faro che brucia, la mazza sulla coda, le bombe dalle ciminiere. Punto debole: la fornace, il faro.
//   SCORPIONE D'ORO (Corona): otto zampe; le chele e il pungiglione, il raggio, si seppellisce e ti esce sotto. Punto debole: la gemma sul dorso, il pungiglione.
//   MILLEPIEDI D'OSSA (Ossario): la strada del verme; sputa sacche da cui nascono le larve. Punto debole: la gola.
//   REGINA DELL'ALVEARE (Velo): sei zampe, le falci, la pioggia d'acido che lascia nubi, il balzo. Punto debole: le uova accese nell'addome.
//
// (Claude di Manu, 27/12/2026) I NOMI NUOVI, dalla trama: verme = IL TARLO DELLA GUERRA, yeti = PAZIENTE ZERO, salamandra = LA FEBBRE, leviatano = IL DILUVIO,
// guardiano = IL CUSTODE DELL'EDEN, regina = LA MADRE DI TUTTI I NIDI, manta = IL SUDARIO DI DIO, mastino = CERBERO 2030, scorpione = IL RELIQUIARIO,
// millepiedi = LA SPINA DI DIO. E cinque nuovi: LA CATENA INFINITA (Forgia), IL FALSO PROFETA (Miraggio), SERAFINO SENZA DIO (Tempesta), L'OBSOLETO (Cineraria),
// LA VEDOVA DI DIO (Aurora).
//
// Il corpo e' di cubetti come i colossi (Content/Colossi/M1, M4, M6.col, da Tools/mostri_blender.py): ogni colpo ne stacca. La vita e' un numero
// (nel punto debole un colpo vale tre). In rete muove e decide chi ospita (EyeBeastNet.h); la posa si ricava da mossa + tempo, uguale per tutti.
// Un mostro nuovo: il file .col, una riga in Spec(), il suo Build, le sue mosse in Think e la sua posa.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeBeast.generated.h"

class UEyeBlockMesh;
class AEyeSurvivor;

UCLASS()
class EYEINTHESKY_API AEyeBeast : public AActor
{
	GENERATED_BODY()

public:
	enum EKind : uint8 { Worm = 0, Yeti, Salamander, Leviathan, Guardian, Queen, Manta, Hound, Scorpion, Boneworm,
		// (Claude di Manu) i cinque usciti dalla trama (Tools/mostri_trama.py): ossa e mosse di uno di quelli di prima (BaseOf), corpo e luci loro
		Chain, Prophet, Fallen, Obsolete, Widow, NumKinds };
	/** Walk: gira e cerca (il verme: sotto terra). Warn: l'avviso prima della mossa. A, B, C: le mosse. Tired: scoperto, punto debole aperto. */
	enum EState : uint8 { Walk = 0, Warn, MoveA, MoveB, MoveC, Tired, Roar, Dead };

	AEyeBeast();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Ogni fotogramma (AEyeColossi::Tick): li fa arrivare, li copia in rete, le prove. */
	static void UpdateSpawner(UObject* Ctx, float Dt);
	static AEyeBeast* SpawnAt(UWorld* World, const FVector& Feet, float Yaw, uint8 InKind);
	/** Il mostro di quel pianeta (-1: nessuno). */
	static int32 KindOf(int32 Planet) { for (int32 k = 0; k < NumKinds; ++k) { if (PlanetOf(k) == Planet) { return k; } } return -1; }
	static int32 PlanetOf(int32 K) { static const int32 P[NumKinds] = { 1, 4, 6, 9, 7, 5, 2, 0, 3, 8, 10, 11, 12, 13, 14 }; return P[K]; }
	/** Le ossa: il leviatano si muove come il verme, il guardiano come lo yeti. */
	static uint8 BaseOf(int32 K) { static const uint8 B[5] = { Boneworm, Scorpion, Manta, Guardian, Queen }; return K >= Chain ? B[FMath::Min(K - Chain, 4)] : (uint8)K; }
	/** Di chi ha le mosse. */
	uint8 Like() const { return BaseOf(Kind); }
	static uint8 RigOf(int32 K0) { const int32 K = BaseOf(K0); return K == Leviathan || K == Boneworm ? Worm : (K == Guardian ? Yeti : (K == Hound ? Salamander : (uint8)K)); }
	/** I boss dei pianeti-casa: solo nella loro tana. */
	static bool IsLairBoss(int32 K) { return K == Hound || K == Scorpion || K == Boneworm; }
	/** Sveglia il boss della tana vicino a Near (nullptr: nessun posto). */
	static AEyeBeast* WakeLair(UWorld* World, const FVector& Near, const FVector& Look, uint8 InKind);
	/** Il mostro del pianeta arriva vicino a questo giocatore (nullptr: nessun posto). */
	static AEyeBeast* BringNear(AEyeSurvivor* S, float From);
	/** La fazione che gli ha fatto piu' male (-1 nessuna). */
	int32 TopFaction() const;
	uint8 GetKind() const { return Kind; }
	/** Le prove: la sua vita diventa V. */
	void SetLifeForTest(float V) { HP = V; }
	uint8 Rig() const { return RigOf(Kind); }
	static const TCHAR* NameOf(uint8 K)
	{
		// (Claude di Manu) i nomi vengono dalla trama (TRAMA.md)
		static const TCHAR* N[NumKinds] = { TEXT("IL TARLO DELLA GUERRA"), TEXT("PAZIENTE ZERO"), TEXT("LA FEBBRE"), TEXT("IL DILUVIO"), TEXT("IL CUSTODE DELL'EDEN"), TEXT("LA MADRE DI TUTTI I NIDI"), TEXT("IL SUDARIO DI DIO"),
			TEXT("CERBERO 2030"), TEXT("IL RELIQUIARIO"), TEXT("LA SPINA DI DIO"), TEXT("LA CATENA INFINITA"), TEXT("IL FALSO PROFETA"), TEXT("SERAFINO SENZA DIO"), TEXT("L'OBSOLETO"), TEXT("LA VEDOVA DI DIO") };
		static_assert(UE_ARRAY_COUNT(N) == NumKinds, "un nome per mostro");
		return N[FMath::Min<int32>(K, NumKinds - 1)];
	}
	FString GetBeastName() const { return NameOf(Kind); }
	static void OnExplosion(const UObject* Ctx, const FVector& Center, float Radius);
	bool IsDead() const { return State == Dead; }
	/** Sotto terra non si vede, non si tocca e non si segna. */
	bool IsHiddenUnder() const { return (Rig() == Worm && (State == Walk || State == Warn)) || (Like() == Scorpion && State == MoveC && StateT > 0.9f && StateT < 2.2f); }
	/** Solido: spinge fuori una sfera dal corpo. */
	bool PushBody(FVector& Center, float Radius) const;
	static AEyeBeast* FindByNetId(const UObject* Ctx, int32 Id);
	/** Chi ospita: un colpo (anche di chi e' entrato). */
	void NetHit(const FVector& At, float Damage, AActor* By, bool bBlast);
	void NetBlastFromHost(const TArray<uint8>& Hits);

private:
	struct FPart
	{
		USceneComponent* Pivot = nullptr;
		UEyeBlockMesh* Mesh = nullptr;
		int32 Parent = -1;
		bool bCanLose = false;   // si stacca quando e' rovinata a meta'
		float Hold = 0.55f;      // si stacca quando i cubetti rimasti sono meno di questa parte
		bool bGone = false;
		bool bFalling = false;
		FBox Box = FBox(ForceInit);
		int32 Start = 0;
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float FallT = 0.f;
	};
	struct FWeak { int32 Part; FVector At; float R; };
	struct FCloud { FVector At; float T; float Hurt; };
	struct FRock { UEyeBlockMesh* Mesh = nullptr; bool bOn = false; FVector From, To, Last; float T = 0.f, Len = 1.f, High = 0.f; };

	void Build();
	int32 AddPart(const TCHAR* Model, int32 Parent = -1, bool bLeft = false, bool bCanLose = false);
	void AddRocks();
	/** Una mossa nuova. */
	void Go(uint8 NewState);
	/** Chi ospita: decide e si muove. */
	void Think(float Dt);
	void ThinkWorm(float Dt);
	void ThinkYeti(float Dt);
	void ThinkSalamander(float Dt);
	void ThinkLeviathan(float Dt);
	void ThinkQueen(float Dt);
	void ThinkManta(float Dt);
	void ThinkScorpion(float Dt);
	void ActScorpion(float Dt);
	/** La manta ha perso un'ala: resta a terra. */
	bool IsDowned() const { return Like() == Manta && Parts.Num() > 6 && (Parts[3].bGone || Parts[5].bGone); }
	/** Un posto per farlo arrivare (il leviatano: in mare). */
	static bool FindPlace(const class AEyeVoxelWorld* W, uint8 K, const FVector& Near, float From, float Step, int32 N, FVector& Out);
	/** Un raggio continuo (occhio del guardiano, getto del leviatano) da M verso Aim. */
	void Ray(const FVector& M, float Width, float Hurt, const FLinearColor& Col, float Dt);
	void TickClouds(float Dt);
	/** Tutti: quello che si vede (e, chi ospita, i colpi) nel momento Beat della mossa: vero una volta sola quando ci passa. */
	bool Beat(float At) const { return StateT >= At && PrevT < At; }
	void Act(float Dt);
	void PoseWorm(float Dt);
	void PoseYeti(float Dt);
	void PoseSalamander(float Dt);
	void PoseQueen(float Dt);
	void PoseManta(float Dt);
	void PoseScorpion(float Dt);
	void Place(int32 P, const FVector& L, const FQuat& Q);
	/** Il valore Joint[I] va piano verso Want. */
	float Ease(int32 I, float Want, float Rate = 9.f);
	float FootGround(int32 Foot, const FVector& World, float Dt);
	AEyeSurvivor* FindPrey();
	/** Cammina verso Yaw girando attorno ai palazzi, o li sfonda. false: era bloccato. */
	bool Stride(float Dt, float WantYaw, float Speed, float Turn, bool bCharge);
	void Boom(const FVector& At, float Radius, float Damage);
	/** Ferisce chi e' vicino (una volta per mossa a testa). */
	void Touch(const FVector& At, float Radius, float Damage);
	void Throw(const FVector& From, const FVector& To, float Len, float High);
	void TickRocks(float Dt);
	void TickFalling(float Dt);
	int32 Blast(const FVector& World, float Radius, TArray<uint8>* Out);
	int32 BlastPart(int32 P, const FVector& Local, float Radius);
	void CheckParts();
	void Sever(int32 P);
	uint32 GoneMask() const;
	void Die();
	void Cry(float Pitch, float Volume = 1.f);
	void Dust(const FVector& At, int32 N, float Size) const;
	/** Il verme: la strada del corpo per questa mossa e quanto e' avanti la testa. */
	void WormCurve();
	FVector OnCurve(float S) const;
	static void PublishNet(UObject* Ctx);
	static void ClientSync(UObject* Ctx);
	static void Test(UObject* Ctx, float Dt);      // -EyeMostriTest
	static void DuoTest(UObject* Ctx, float Dt);   // -EyeMostriDuo

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	uint8 Kind = Worm;
	uint8 State = Walk;
	uint16 MoveId = 0;
	float StateT = 0.f, PrevT = -1.f;
	float Heading = 0.f, Phase = 0.f, Gait = 0.f, Clock = 0.f, FrameDt = 0.016f;
	FVector Aim = FVector::ZeroVector;
	TArray<FPart> Parts;
	TArray<FWeak> Weak;
	TArray<FRock> Rocks;
	int32 NextRock = 0;
	float HP = 1.f, MaxHP = 1.f;
	float HurtBy[3] = { 0.f, 0.f, 0.f };
	bool bRage = false, bSeen = false, bBuilt = false, bSlammed = false, bTold = false;
	float Joint[24] = {};
	bool bEased = false;
	float FootZ[8] = {}, FootNext[8] = {}, FootGoal[8] = {};
	TArray<FCloud> Clouds;
	TArray<TWeakObjectPtr<AActor>> Larvae;
	FVector RayAt = FVector::ZeroVector, JumpFrom = FVector::ZeroVector;
	int32 RayN = 0;
	FVector LastAt = FVector::ZeroVector;
	float LastHeading = 0.f, FlapT = 0.f;
	TWeakObjectPtr<AEyeSurvivor> Prey;
	float PreyT = 0.f, MoveCool = 5.f, Quiet = 0.f, SmashCool = 0.f, SteerCool = 0.f, SteerOff = 0.f, HurtT = 0.f, NoiseT = 0.f;
	int32 LastMove = 0, LastStep = 0;
	bool bWall = false;
	FVector Heard = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> Touched;
	TArray<FVector> Curve;
	TArray<float> CurveL;
	FVector CurveSide = FVector::RightVector;
	float HeadS = 0.f;
	int32 NetId = 0;
	bool bPuppet = false;
	FVector NetPos = FVector::ZeroVector;
	float NetHeading = 0.f;
	static const AEyeBeast* Mine;
};
