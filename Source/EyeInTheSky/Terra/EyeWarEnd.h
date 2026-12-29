// EYE IN THE SKY - (Claude di Manu) LA FINE DELLA GUERRA INFINITA: ultimo pianeta, sconfitta, vittoria e guerra nuova (Terra/EyeWarEnd.cpp).
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeWarEnd
{
	/** La sorte di una fazione: 0 in guerra, 1 le resta un solo pianeta (assedio finale), 2 sconfitta. */
	int32 Fate(const UObject* Ctx, int32 Side);
	/** La citta' dove si decide l'ultimo assedio di Side. */
	int32 LastCity(const UObject* Ctx, int32 Side);
	/** Il prossimo fronte e' un assedio finale? La citta', o -1. */
	int32 SiegeFront(const UObject* Ctx, int32 After, int32 Round);
	/** Dove puo' andare chi ha perso la fazione (-1: da nessuna parte), e il passaggio (il grado resta). */
	int32 Refuge(const AEyeSurvivor* P);
	bool Join(AEyeSurvivor* P, int32 Side);
	float Holding(const UObject* Ctx);
	void Local(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
