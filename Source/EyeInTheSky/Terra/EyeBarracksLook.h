// EYE IN THE SKY - (Claude di Simo) IL MODELLO DELLA CONTRAEREA E DEI GENERATORI (Tools/caserme_blender.py).
//
// La logica resta in Terra/EyeBarracks.cpp (vita, scudo, operai). I cubetti in piedi restano ma NASCOSTI: prendono i colpi e
// fermano chi ci sbatte. Al loro posto si vede il modello; rotto, va in pezzi e tornano a vedersi i rottami a cubetti. I predoni:
// solo cubetti. (Le caserme adesso sono blocchi del mondo: Terra/EyeBarracksPlan.)
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeRobotParts.h"

class UEyeBlockMesh;

struct FEyeBarracksLook
{
	enum EWhat { Generator, Flak, Flak1, Flak2, Flak3, Num };   // (Claude di Manu) quattro torrette sul tetto
	EyeRobot::FSet Set[Num];
	int32 Style[Num] = { -1, -1, -1, -1, -1 };

	/** Toglie tutto (la caserma non si disegna piu'). */
	void Clear();
	/** I cubetti M sono stati ridisegnati: bUp in piedi (modello intero, cubetti nascosti), se no il modello crolla e si vedono i cubetti. */
	void Show(AActor* Owner, UEyeBlockMesh* M, EWhat What, int32 InStyle, bool bUp, float Scale = 1.f);
	/** C'e' il modello in piedi? */
	bool Has(EWhat What) const { return Set[What].Parts.Num() > 0 && !Set[What].Parts[0].bGone; }
	/** Un colpo: schegge e lampo sul pezzo. */
	void Spark(EWhat What, const FVector& At, float Damage);
	void Tick(float Dt, UObject* Ctx);
};
