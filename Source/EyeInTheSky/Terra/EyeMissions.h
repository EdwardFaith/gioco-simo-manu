// EYE IN THE SKY - L'INIZIO GUIDATO e LE MISSIONI DI FAZIONE.
// Solo per il giocatore di questo computer. Prima cinque passi che insegnano il gioco (tetto, timone,
// spazio, pirati, un altro pianeta; una volta sola, poi si ricorda), poi missioni a ripetizione per la
// tua fazione: uccisioni, cristalli, rottami, una nave pirata, un pianeta nuovo. Premio: denti d'oro e
// punti della fazione. Le chiama AEyeSurvivor::Tick (Tick) e AEyeTerraHUD (il pannello).
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeMissions
{
	/** Ogni fotogramma, per il giocatore di questo computer. */
	EYEINTHESKY_API void Tick(AEyeSurvivor* P, float Dt);

	/** Cosa scrivere nel pannello: titolo, cosa fare, quanto manca (0..1; < 0 = niente barra). Falso: niente pannello. */
	EYEINTHESKY_API bool GetPanel(FString& OutTitle, FString& OutLine, float& OutProgress);

	/** C'e' ancora l'addestramento; c'e' una missione in corso (non in attesa). */
	EYEINTHESKY_API bool InTraining();
	EYEINTHESKY_API bool IsLive();

	/** Le prove: rifa' l'inizio guidato da capo. */
	EYEINTHESKY_API void Restart();
}
