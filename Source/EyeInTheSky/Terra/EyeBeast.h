// EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI DEI PIANETI: uno per pianeta, scelti da Simo (PIANETI.md).
//
//   VERME DELLE SABBIE (Ruggine): viaggia sotto terra e sente i PASSI (fermo o accovacciato non ti trova). Salta fuori e si rituffa, o si alza e
//     sputa massi: con la bocca aperta la gola accesa e' il punto debole.
//   YETI (Gelo): pugni a terra, massi di ghiaccio, la carica (se sbatte in un palazzo resta stordito). Punto debole: il cuore di ghiaccio, gli occhi.
//   SALAMANDRA (Brace): il soffio di fuoco (poi riprende fiato a bocca aperta), la frustata di coda, le palle di lava. Punto debole: la gola, la
//     bocca di lava sulla schiena, gli occhi.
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
	enum EKind : uint8 { Worm = 0, Yeti, Salamander, NumKinds };
	/** Walk: gira e cerca (il verme: sotto terra). Warn: l'avviso prima della mossa. A, B, C: le mosse. Tired: scoperto, punto debole aperto. */
	enum EState : uint8 { Walk = 0, Warn, MoveA, MoveB, MoveC, Tired, Roar, Dead };

	AEyeBeast();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Ogni fotogramma (AEyeColossi::Tick): li fa arrivare, li copia in rete, le prove. */
	static void UpdateSpawner(UObject* Ctx, float Dt);
	static AEyeBeast* SpawnAt(UWorld* World, const FVector& Feet, float Yaw, uint8 InKind);
	/** Il mostro di quel pianeta (-1: nessuno). */
	static int32 KindOf(int32 Planet) { return Planet == 1 ? Worm : (Planet == 4 ? Yeti : (Planet == 6 ? Salamander : -1)); }
	static const TCHAR* NameOf(uint8 K) { return K == Worm ? TEXT("VERME DELLE SABBIE") : (K == Yeti ? TEXT("YETI") : TEXT("SALAMANDRA")); }
	FString GetBeastName() const { return NameOf(Kind); }
	static void OnExplosion(const UObject* Ctx, const FVector& Center, float Radius);
	bool IsDead() const { return State == Dead; }
	/** Sotto terra non si vede, non si tocca e non si segna. */
	bool IsHiddenUnder() const { return Kind == Worm && (State == Walk || State == Warn); }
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
		bool bGone = false;
		bool bFalling = false;
		FBox Box = FBox(ForceInit);
		int32 Start = 0;
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float FallT = 0.f;
	};
	struct FWeak { int32 Part; FVector At; float R; };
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
	/** Tutti: quello che si vede (e, chi ospita, i colpi) nel momento Beat della mossa: vero una volta sola quando ci passa. */
	bool Beat(float At) const { return StateT >= At && PrevT < At; }
	void Act(float Dt);
	void PoseWorm(float Dt);
	void PoseYeti(float Dt);
	void PoseSalamander(float Dt);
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
	bool bRage = false, bSeen = false, bBuilt = false, bSlammed = false, bTold = false;
	float Joint[24] = {};
	bool bEased = false;
	float FootZ[4] = {}, FootNext[4] = {}, FootGoal[4] = {};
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
