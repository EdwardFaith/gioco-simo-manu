// EYE IN THE SKY - (Claude di Manu) IL CORPO UNICO CON LO SCHELETRO, come nei giochi veri: il soldato rosso e' un modello solo
// (Tools/corpo_unico.py -> /Game/Modelli/SK_R_Corpo) che si piega a spalle, gomiti, anche e ginocchia. Le ossa le muovono le giunture
// di FEyeAvatar, che restano com'erano. I buchi a cubetti stanno nella posa di partenza: la pelle si piega e il buco va con lei.
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UPoseableMeshComponent;
struct FEyeStyle;

struct FEyeSkinBody
{
	enum EBone { Chest, ArmL, ForeL, ThighL, ShinL, ArmR, ForeR, ThighR, ShinR, NumBones };

	/** nullptr se manca il modello (restano i pezzi). */
	UPoseableMeshComponent* Build(AActor* Owner, USceneComponent* Root);
	void Reset() { Mesh = nullptr; NumHoles = 0; }
	bool IsOn() const { return Mesh != nullptr; }
	/** Now: dove sta ogni pezzo rispetto ai piedi (Root). Hide: bit per osso, sparito (perso, o le tue braccia in prima persona). */
	void Pose(const FTransform (&Now)[NumBones], uint32 Hide);
	void Paint(const FEyeStyle& Style);
	/** Un buco dove adesso c'e' questo punto (nel mondo). false: non era il corpo (la testa e' un pezzo a parte). */
	bool Hit(const FVector& World, float Radius);
	void Heal();
	/** Le due braccia sull'arma, dall'altezza delle spalle (0 sinistra, 1 destra). */
	static void Holding(int32 Side, FTransform& Arm, FTransform& Fore);

	UPoseableMeshComponent* Mesh = nullptr;

private:
	void Dress();
	int32 Index[NumBones];
	FTransform Offset[NumBones];     // dal pezzo al suo osso, nella posa di partenza
	FTransform Last[NumBones];
	uint32 LastHide = 0;
	FVector4 Holes[6];
	int32 NumHoles = 0;
	bool bMine = false;
};
