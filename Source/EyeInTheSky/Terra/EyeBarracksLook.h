// EYE IN THE SKY - (Claude di Simo) IL MODELLO DELLE CASERME, DELLA CONTRAEREA E DEI GENERATORI (Tools/caserme_blender.py).
//
// La logica resta in Terra/EyeBarracks.cpp (vita, scudo, operai). I cubetti in piedi restano ma NASCOSTI: prendono i colpi e
// fermano chi ci sbatte. Al loro posto si vedono i pezzi di Blender, che cadono man mano che la caserma perde vita (il primo e'
// quello piu' vicino all'ultimo colpo); distrutta, crolla tutto e tornano a vedersi le rovine a cubetti. I predoni: solo cubetti.
// In rete non serve altro: i pezzi seguono la vita, che arriva gia' da FEyeNetConquest.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeRobotParts.h"

class UEyeBlockMesh;

struct FEyeBarracksLook
{
	enum EWhat { House, Generator, Flak, Shield, Num };
	EyeRobot::FSet Set[Num];
	int32 Style[Num] = { -1, -1, -1, -1 };
	FVector LastHit = FVector::ZeroVector;   // l'ultimo colpo sulla caserma (mondo)

	/** Toglie tutto (la caserma non si disegna piu'). */
	void Clear();
	/** I cubetti M sono stati ridisegnati: bUp in piedi (modello intero, cubetti nascosti), se no il modello crolla e si vedono i cubetti. */
	void Show(AActor* Owner, UEyeBlockMesh* M, EWhat What, int32 InStyle, float Scale, bool bUp);
	/** C'e' il modello in piedi? */
	bool Has(EWhat What) const { return Set[What].Parts.Num() > 0 && !Set[What].Parts[0].bGone; }
	/** I pezzi che devono essere caduti con questa vita (0-100). bFx: falso la prima volta (era gia' rotta). */
	void Damage(UEyeBlockMesh* M, int32 HP, float Scale, bool bFx);
	/** Un colpo: schegge e lampo sul pezzo. */
	void Spark(EWhat What, const FVector& At, float Damage);
	void Tick(float Dt, UObject* Ctx);
};
