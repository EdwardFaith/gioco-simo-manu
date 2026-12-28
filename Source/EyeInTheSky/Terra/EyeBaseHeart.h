// EYE IN THE SKY - (Claude delle costruzioni) I CUORI DELLE CASERME (nota 271): il crogiolo della fonderia, vivo. Il posto e i blocchi
// nascosti li da' EyeFactionHalls; qui ci sono i modelli, il movimento e la rottura.
//
// La vita del cuore e' quella in rete di EyeConquest::HeartHP (la decide chi ospita, gli operai la rifanno). Gli stampi invece sono blocchi
// nascosti: rotti quelli, vanno in pezzi. Il movimento segue l'orologio di chi ospita, uguale per tutti. Si vede solo da vicino: lontano non costa niente.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EyeBaseHeart.generated.h"

class AEyeVoxelWorld;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API UEyeBaseHeart : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeBaseHeart, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }

	/** La vita del cuore di una caserma, 0..1 (0: rotto, li' non nasce nessuno). -1: questa caserma non ha un cuore o non e' caricata. */
	static float Life(const UObject* Ctx, int32 Point);
	static inline int32 TrialPoint = -1;   // la caserma delle prove (-EyeFonderiaFoto)

private:
	struct FCradleShow
	{
		TWeakObjectPtr<UStaticMeshComponent> Frame, Press, Body;
		TArray<FIntVector> Cells;
		FTransform X;
		bool bOn = true, bSlam = false;
	};
	/** Una statua del tempio, a pezzi: ogni pezzo ha l'origine nel suo snodo. */
	struct FStatueShow
	{
		enum { Body, Head, Eyes, ArmR, ArmL, WingR, WingL, Crack1, Crack2, Crack3, Soul, NumParts };
		TWeakObjectPtr<UStaticMeshComponent> Part[NumParts];
		TArray<FIntVector> Cells;
		FTransform X;
		bool bOn = true, bLit = false, bGone = false;
	};
	/** Un uovo del nido: la coppa, i quattro petali del guscio, chi nasce. */
	struct FEggShow
	{
		TWeakObjectPtr<UStaticMeshComponent> Base, Petal[4], Born;
		TArray<FIntVector> Cells;
		FTransform X;
		bool bOn = true, bOpen = false, bGone = false;
	};
	/** La regina madre, a pezzi (le braccia: due falci grandi e due piccole, destra e sinistra). */
	enum { QBelly, QChest, QHead, QMandR, QMandL, QArm, QBlade = QArm + 4, QNum = QBlade + 4 };
	struct FShow
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UStaticMeshComponent> Foot, Pot, Melt, Pour;
		TWeakObjectPtr<UPointLightComponent> Lamp;
		TWeakObjectPtr<class UEyeBlockMesh> Shots;   // invisibile, un pelo piu' grande dei blocchi: prende i colpi (AEyeWar::RayBarracks)
		TWeakObjectPtr<class UEyeBlockMesh> ShotsIn[2];   // lo stesso per i due anelli di dentro del tempio: girano con loro
		TArray<FIntVector> Cells;
		TArray<FCradleShow> Cradles;
		TWeakObjectPtr<UStaticMeshComponent> Rings[3];
		float RingK[3] = { 1.f, 1.f, 1.f };
		TArray<FStatueShow> Statues;
		TWeakObjectPtr<UStaticMeshComponent> Queen[QNum];
		TArray<FEggShow> Eggs;
		float Hurt = 0.f;   // appena colpita: si agita
		float BrokeT = 100.f, Drop = 0.f;   // da quanto e' rotto; da quanto in alto scende l'anima
		TArray<FVector> Stacks;   // le bocche delle ciminiere
		FTransform X;
		float K = 1.f, Left = 1.f, SmokeT = 0.f;
		int32 Style = 0, Point = -1;
		bool bOn = true;
	};
	TMap<int32, FShow> Shows;
	float ScanT = 0.f, LookT = 0.f;

	void Scan(AEyeVoxelWorld* W, const FVector& View);
	void Build(AEyeVoxelWorld* W, int32 Point, int32 Style, FShow& S);
	void Look(AEyeVoxelWorld* W, FShow& S);
	void Live(FShow& S, double Time, float Dt);
	void LiveTemple(FShow& S, double Time, float Dt);
	void LiveNest(FShow& S, double Time, float Dt);
	void Gore(const FVector& At, float Size, bool bQueen);
	void Smash(const FVector& At, float Size, bool bHeart);
	/** La prova (-EyeFonderia -EyeFonderiaFoto [-EyeMisura=0..3]): foto da fuori e da dentro, poi il crogiolo salta. */
	void Trial(AEyeVoxelWorld* W, class AEyeSurvivor* Me, float Dt);
	static float Share(const AEyeVoxelWorld* W, const TArray<FIntVector>& Cells);
};
