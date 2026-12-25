// EYE IN THE SKY - (Claude di Simo) IL MARE DI ABISSO: chi mette in acqua barche e sottomarini (Terra/EyeVehicleBoat.cpp).
//  - LA TUA BARCA E IL TUO SOTTOMARINO: uno per fazione, ormeggiati nel mare piu' vicino a chi gioca (anche sul telefono, O).
//    Affondati o lasciati soli lontano, ne arrivano di nuovi vicino a te.
//  - I PIRATI DEL MARE: una barca veloce ogni tanto quando stai vicino all'acqua (al massimo due se sei in mare). Affondata, o uccisa
//    la ciurma, ci sono i denti d'oro per chi e' li'; la barca vuota si puo' prendere.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeSea
{
	/** Ogni fotogramma (AEyeWar::Tick): chi ospita mette in mare, tutti ricevono avvisi e premi. */
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	/** -EyeBarcheTest (circa 70 s, con -EyePianeta=9 -RenderOffscreen). */
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
