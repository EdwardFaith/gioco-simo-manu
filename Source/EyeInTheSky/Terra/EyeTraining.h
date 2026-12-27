// EYE IN THE SKY - (Claude di Manu) LA ZONA INIZIALE DEL MULTIGIOCATORE (deciso da Manu, nota 249): un campo recintato fuori
// dalla capitale dove si impara tutto facendolo: muoversi, sparare, rompere, curarsi come la propria fazione, prendere un
// punto, e come funziona la guerra fra giocatori. SE TE NE VAI sei nel gioco, li' dove sei. SE LO FINISCI ti portano nella
// capitale della tua fazione e il gioco comincia li'. Una volta sola (impostazione "Addestrato"; NUOVA PARTITA la rimette).
// Il campo e' fatto di blocchi veri, sempre nello stesso posto per ogni fazione. Non c'e' nella Conquista (ha il suo campo base).
// Prova: -EyeAddestramentoTest (lo fa da solo; con -EyeFaction=0/1/2; foto Addestra_*), -EyeAddestraVia (se ne va a meta').
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeTraining
{
	/** Ogni fotogramma, dal giocatore di questo computer. */
	void Tick(AEyeSurvivor* P, float Dt);
	/** Sei nel campo (niente altre missioni sullo schermo). */
	bool Active();
	/** Dove andare adesso. */
	bool GetGoal(FVector& Out);
	/** Le righe del riquadro e la barra (< 0 niente). */
	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar);
	/** Nuova partita: si rifa'. */
	void Forget();
}
