// EYE IN THE SKY - (Claude delle costruzioni) LE TORRETTE DEI TETTI, una per fazione (Tools/torrette_blender.py):
//   Seguaci: l'occhio con due mitragliere a sei canne che girano e rinculano;
//   Fedeli: l'occhio alato sospeso sulla coppa di luce, tre anelli con occhi che girano uno dentro l'altro;
//   Fnord: il fiore coi denti, i petali che respirano e si spalancano quando sputa.
// Questo componente E' il perno della testa: sta attaccato ai cubetti nascosti della torretta (che prendono i colpi e girano di lato),
// alza la mira e muove i pezzi. I pezzi stanno in EyeRobot::FSet (Terra/EyeBarracksLook), che li fa saltare. Solo aspetto: niente rete.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "Terra/EyeRobotParts.h"
#include "EyeTurretLook.generated.h"

class UEyeBlockMesh;
class UStaticMeshComponent;

UCLASS()
class UEyeTurretLook : public USceneComponent
{
	GENERATED_BODY()
public:
	UEyeTurretLook() { PrimaryComponentTick.bCanEverTick = true; }
	/** Monta la torretta della fazione su M; i pezzi finiscono in Set. */
	static void Make(AActor* Owner, UEyeBlockMesh* M, int32 InStyle, float InScale, EyeRobot::FSet& Set);
	/** La torretta montata su questi cubetti (nullptr: non c'e'). */
	static UEyeTurretLook* Of(const USceneComponent* M);
	/** Fin dove arriva il modello girando (cm, scala 1): la quota piu' bassa occupata a quella distanza dall'asse. bFront: dalla parte delle canne. */
	static float LowZ(int32 InStyle, float R, bool bFront);
	static float HighZ(int32 InStyle) { return InStyle == 1 ? 700.f : (InStyle == 2 ? 610.f : 480.f); }

	void AimAt(const FVector& Target);
	void Rest() { bAim = false; }
	/** Un colpo: rinculo, canne che girano, petali spalancati. Ritorna la bocca (mondo). */
	FVector Fire();
	FLinearColor Glow() const;

	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;

private:
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Part;   // R: base, corpo, testa, canna sinistra, destra. O: base, occhio, tre anelli, due ali. V: base, gambo, testa, sette petali
	void Place(int32 I, const FQuat& Q, const FVector& L);
	int32 Style = 0, Barrel = 0;
	float Scale = 1.f, Up = 8.f, WantUp = 8.f, Kick = 0.f, Hot = 0.f, SpinA = 0.f, T = 0.f;
	float Back[2] = { 0.f, 0.f };
	bool bAim = false;
};
