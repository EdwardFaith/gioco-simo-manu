// EYE IN THE SKY - (Claude di Simo) GLI OGGETTI DA CAMPO DI BATTAGLIA (scelti da Simo il 28/12/2026): cinque per fazione, all'aperto attorno ai punti
// di guerra di chi li tiene. Sono solidi per tutti, si rompono un pezzo alla volta e ognuno fa qualcosa:
//   Seguaci: barricata | generatore a occhio (rotto: le torrette vicine si spengono) | braccio riparatore (ripara i mezzi) | bobina (scoppia e da'
//            la scossa) | gru dei corpi (i robot appesi cadono addosso).
//   Fedeli:  muro d'ali | braciere sacro (cura piano i Fedeli) | campana caduta (se la colpisci suona e stordisce i nemici) | angelo spezzato |
//            reliquiario (rotto: acceca chi e' vicino).
//   Fnord:   costole (gli Fnord ci sparano attraverso) | sacche d'acido (scoppiano, resta la pozza) | bozzolo (rotto: larve amiche di chi lo ha
//            rotto) | colonna di seta (i fili rallentano i nemici) | funghi luminosi (si chiudono se passa qualcuno).
// Dove stanno, chi li ha rotti e quando ricrescono lo decide chi ospita (Items, in rete); i modelli (Tools/campo_blender.py) li mette ogni computer.
// Si posano solo dove il terreno e' piano e tutto il loro spazio e' vuoto: non si compenetrano con niente.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "EyeFieldProps.generated.h"

class AEyeSurvivor;
class AEyeVoxelWorld;
class UPointLightComponent;
class UStaticMeshComponent;

USTRUCT()
struct FEyeFieldItem
{
	GENERATED_BODY()
	UPROPERTY() uint16 Id = 0;
	UPROPERTY() int16 Point = -1;
	UPROPERTY() uint8 Kind = 0;       // 0..14: fazione * 5 + oggetto
	UPROPERTY() uint8 Turn = 0;       // quarti di giro
	UPROPERTY() uint8 Broken = 0;     // un bit per pezzo
	UPROPERTY() uint8 Beat = 0;       // quante volte ha suonato (la campana)
	UPROPERTY() int32 By = -1;        // il giocatore a cui obbediscono le larve
	UPROPERTY() FVector_NetQuantize At = FVector::ZeroVector;
	int32 Side() const { return Kind / 5; }
};

UCLASS()
class EYEINTHESKY_API AEyeFieldProps : public AActor
{
	GENERATED_BODY()
public:
	AEyeFieldProps();
	enum EKind : uint8 { Barricade, Generator, Arm, Coil, Crane, Wings, Brazier, Bell, Angel, Shrine, Ribs, Sacs, Cocoon, Silk, Shrooms, NumKinds };
	static constexpr int32 MaxParts = 5;

	/** Chi ospita: lo crea se manca. */
	static void Ensure(UObject* Ctx);
	static AEyeFieldProps* Get(const UObject* Ctx);
	/** (costruzioni) dove sono, per non camminarci sopra (Terra/EyeBuildSite). */
	const TArray<FEyeFieldItem>& All() const { return Items; }
	/** Il pezzo colpito (Id * 8 + pezzo), -1 nessuno. Le costole non fermano i colpi degli Fnord. */
	static int32 Ray(const UObject* Ctx, const FVector& Start, const FVector& Dir, float& Best, int32 Side);
	/** Il colpo su un pezzo: schegge qui, il danno da chi ospita (Terra/EyeBarracks: HitBarracks). */
	static void Chip(const UObject* Ctx, int32 Code, float Damage, const FVector& At);
	static void ServerHurt(const UObject* Ctx, int32 Code, float Damage, int32 BySide);
	static void ServerBlast(const UObject* Ctx, const FVector& Center, float Radius, float Damage);
	static bool Push(const UObject* Ctx, FVector& Center, float Radius);
	/** Quanto va piano S adesso (fili di seta, campana): 1 = come sempre. */
	static float Drag(const AEyeSurvivor* S);
	static float DragAt(const UObject* Ctx, const FVector& At, int32 Side);
	/** La corrente e' saltata (il generatore a occhio qui vicino e' rotto)? */
	static bool PowerCut(const UObject* Ctx, const FVector& At, int32 Side);

	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

private:
	struct FSolid { FBox Box; uint8 Part = 0; };
	struct FBody2 { TArray<FSolid> Solids; };
	struct FShow
	{
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts, Threads;
		TWeakObjectPtr<UPointLightComponent> Lamp;
		uint8 Broken = 0, Beat = 0;
		float Shut = 0.f, Ring = 0.f, Next = 0.f;
	};
	struct FFall { TWeakObjectPtr<UStaticMeshComponent> C; FVector Vel; FRotator Spin; float Floor = 0.f; uint8 Side = 0; float Size = 100.f; };
	struct FDrop { FVector At; float T; };
	struct FKeep { float HP[MaxParts]; double Last = 0.0; };

	static void Shapes(uint8 Kind, int32 Part, TArray<FBox>& Out);
	static int32 PartsOf(uint8 Kind);
	static float Tough(uint8 Kind, int32 Part);
	static FTransform Frame(const FEyeFieldItem& I);
	const FBody2& Body(const FEyeFieldItem& I);
	void ServerTick(float Dt);
	bool Place(int32 Point, int32 Side, uint8 Kind, int32 Try, bool& bWait);
	bool Clear(const FEyeFieldItem& I, float Street, bool& bWait);
	uint8 VoxelNow(const FIntVector& V, bool& bWait);
	void Hurt(FEyeFieldItem& I, int32 Part, float Damage, int32 BySide);
	void Break(FEyeFieldItem& I, uint8 Mask, int32 BySide);
	void Zap(const FVector& At);
	void Build(const FEyeFieldItem& I, FShow& S);
	void Wipe(FShow& S);
	void Snap(const FEyeFieldItem& I, FShow& S, uint8 Mask);
	void Live(const FEyeFieldItem& I, FShow& S, AEyeSurvivor* Me, float Dt);
	void Falling(float Dt);
	void Test(AEyeSurvivor* Me, float Dt);

	UPROPERTY(Replicated) TArray<FEyeFieldItem> Items;
	UPROPERTY() TObjectPtr<USceneComponent> Base;
	TMap<uint16, FBody2> Bodies;
	TMap<uint16, FShow> Shows;
	TMap<uint16, FKeep> Keeps;
	TMap<int32, int32> Tries;            // chi ospita: a che tentativo e' ogni (punto, posto)
	TMap<FIntPoint, TArray<uint8>> Far;  // il mondo com'e' nato, dove chi ospita non c'e'
	TArray<FFall> Falls;
	TArray<FDrop> Drops;
	uint16 NextId = 1;
	int32 FarLeft = 0;
	float ScanT = 0.f, WorkT = 0.f, Dizzy = 0.f;
};
