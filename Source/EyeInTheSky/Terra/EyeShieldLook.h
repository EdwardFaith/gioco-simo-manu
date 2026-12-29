// EYE IN THE SKY - (Claude delle costruzioni) L'ASPETTO DEGLI SCUDI DI FORZA E DEI LORO GENERATORI, unici per fazione (scelti da Simo il 29 dicembre 2026):
//   Seguaci: la torre del fulmine, e una gabbia di saette;
//   Fedeli: la campana dell'anima retta da due angeli, e aureole alate con un velo di piume di luce;
//   Fnord: l'alveare su cinque zampe, e uno sciame di locuste nella foschia verde.
// Solo aspetto: vita, danni e rete restano dove stavano (Terra/EyeCityShield.cpp, Terra/EyeBarracks.cpp). I modelli: Tools/generatori_blender.py,
// generatori_rotti_blender.py, scudi_pezzi_blender.py; i materiali: Tools/scudi_materiali.py.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Terra/EyeRobotParts.h"
#include "EyeShieldLook.generated.h"

class UEyeBlockMesh;
class UEyeMesh;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

/** Il generatore: pezzi scolpiti che si muovono, montati su cubetti che non si vedono e prendono i colpi. */
UCLASS()
class UEyeGenerator : public USceneComponent
{
	GENERATED_BODY()
public:
	UEyeGenerator() { PrimaryComponentTick.bCanEverTick = true; }
	/** Riempie M coi cubetti del modello (intero o rotto) e ci monta i pezzi. Chi buttava via M continua a farlo e basta: i pezzi lo seguono. */
	static void Mount(UEyeBlockMesh* M, int32 InStyle, bool bInBroken);
	static UEyeGenerator* Of(const USceneComponent* M);
	/** 0..1: ferito annerisce, le saette zoppicano, la campana stona. */
	void SetLife(float K) { Life = FMath::Clamp(K, 0.f, 1.f); }
	/** Un colpo: lampo, schegge e un buco nel modello. */
	void Spark(const FVector& At, float Damage);
	/** Sta per essere tolto perche' l'hanno rotto: i pezzi sospesi volano via invece di sparire. */
	void Shatter();
	/** (il sabotaggio) una carica attaccata: 0 niente, 0..1 quanto manca allo scoppio. */
	FVector ChargeSpot(int32 K) const;

	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;

private:
	EyeRobot::FSet Set;
	TWeakObjectPtr<UEyeBlockMesh> Block;
	TWeakObjectPtr<UPointLightComponent> Lamp;
	int32 Style = 0, Bolt = 0;
	float Life = 1.f, Shown = 1.f, T = 0.f, BoltT = 0.f, Bell = 0.f, Yaw = 0.f, Pitch = 0.f, WantYaw = 0.f, WantPitch = 0.f, LookT = 0.f, HumT = 0.f;
	bool bBroken = false, bFlying = false;
	int32 Add(const TCHAR* Name, const FVector& At);
	void Turn(int32 I, const FQuat& Q, float Grow = 1.f);
	void Clear();
};

/** La pelle dello scudo: veste la cupola che c'e' gia' (caserma o citta') col suo materiale e i suoi pezzi volanti. */
UCLASS()
class UEyeShieldSkin : public USceneComponent
{
	GENERATED_BODY()
public:
	UEyeShieldSkin() { PrimaryComponentTick.bCanEverTick = true; }
	/** R, H: raggio e altezza (cm); Square: 5 la pianta quadra delle caserme, 2 tonda; Big: quanto e' tutto piu' grosso. */
	static UEyeShieldSkin* Wear(UEyeMesh* InDome, double InR, double InH, float InSquare, float Big);
	static UEyeShieldSkin* Of(const USceneComponent* InDome);
	void SetStyle(int32 InStyle);
	/** A ogni fotogramma: quanto si vede, e quanto e' salita dal suolo. bOn: accesa (i pezzi volanti se ne vanno piano per conto loro). */
	void Show(float Forza, float Sale, bool bInOn);
	/** Un colpo sulla pelle (mondo): l'anello che si allarga. */
	void Hit(const FVector& At);
	/** Il colore dello scudo di questa fazione (scintille e lampi). */
	static FLinearColor Color(int32 InStyle);
	int32 GetStyle() const { return Style; }
	/** La cupola a esagoni di Manu (predoni e nessuno), null per le tre fazioni. */
	UMaterialInstanceDynamic* Plain() const { return Style < 0 || Style > 2 ? Skin.Get() : nullptr; }

	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;

private:
	TWeakObjectPtr<UEyeMesh> Dome;
	TWeakObjectPtr<UStaticMeshComponent> Fly;     // aureole o sciame
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Skin;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Wings;
	FVector4f Hits[4] = { FVector4f(0, 0, 0, 9), FVector4f(0, 0, 0, 9), FVector4f(0, 0, 0, 9), FVector4f(0, 0, 0, 9) };
	double R = 2000.0, H = 1500.0;
	float Square = 5.f, Big = 1.f, Up = 0.f, Force = 1.f, SwapT = 0.f;
	int32 Style = -1, NextHit = 0;
	bool bOn = false, bNear = false, bLive = false;
};
