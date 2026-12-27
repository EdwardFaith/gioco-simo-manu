// EYE IN THE SKY - (Claude di Manu) LE FERITE E LE CURE DI OGNI FAZIONE (deciso da Manu, nota 249).
// Chi perde un braccio o una gamba SANGUINA finche' non si cura, e sullo schermo c'e' scritto cosa gli manca. La vita non
// torna piu' da sola (solo quel tanto che basta a restare in piedi). Come ci si cura:
//  - SEGUACI (umani): i CIRCUITI dei nemici abbattuti, passandoci sopra. Il primo ferma il sangue, il secondo rifa' le parti;
//  - FEDELI (angeli): FERMI 10 secondi: vita, sangue e parti del corpo, tutto insieme;
//  - FNORD: MANGIANO i nemici, vivi (la fatality) o morti: tenere premuto E (EyeMelee.cpp). Niente siringhe.
// Solo per il giocatore di questo computer: la sua vita e le sue membra le decide lui, gli altri le vedono dalla posa.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AEyeTerraEnemy;

namespace EyeBleeding
{
	/** Ogni fotogramma, dal giocatore di questo computer. */
	void Tick(AEyeSurvivor* P, float Dt);
	bool IsBleeding();
	/** Fin dove la vita torna da sola (di piu' solo con la cura della fazione). */
	float SelfHealTo(const AEyeSurvivor* P);
	/** Un corpo da mangiare a portata (Fnord); con bTake e' suo e non si mangia due volte. OutBody: se e' un nemico vero e non della folla. */
	bool FindMeal(const AEyeSurvivor* P, FVector& OutAt, AEyeTerraEnemy** OutBody, bool bTake);
	/** Un morso andato giu': vita, sangue fermo, e a pasto finito le parti del corpo. */
	void Fed(AEyeSurvivor* P, float Life, bool bLimbs);
	/** Come ci si cura, in una riga. */
	FString HowTo(int32 Faction);
	/** Il riquadro sullo schermo: righe e barra (< 0 niente). Falso: sei a posto. */
	bool GetPanel(const AEyeSurvivor* P, TArray<FString>& Out, float& OutBar);
	/** Un rottame coi circuiti ancora buoni (l'addestramento). */
	void AddWreck(const FVector& At);
	void ClearWrecks();
	/** Ti stacca il braccio sinistro come farebbe un colpo vero (l'addestramento e le prove). Vero quando e' andato. */
	bool Maim(AEyeSurvivor* P);
}
