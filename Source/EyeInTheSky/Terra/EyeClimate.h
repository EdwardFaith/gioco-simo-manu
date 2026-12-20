// EYE IN THE SKY - I CLIMI DEI 10 PIANETI (PIANETI.md).
//
// Ogni pianeta ha il suo tempo: la cenere che piove su Terra, le tempeste di sabbia di Ruggine (solo
// visibilita'), le spore che brillano sotto le nubi di Gran Banda, la polvere d'oro di Corona, la neve
// di Gelo, la foschia gialla di Velo, i lapilli di Brace, il polline di Selva, l'aria pesante di Ossario,
// le tempeste marine di Abisso. Le tempeste vanno e vengono (un ciclo di qualche minuto).
//
// E i PERICOLI: su Gelo il freddo fa male lontano dal fuoco, su Velo l'aria e' tossica, su Brace il
// caldo brucia e la lava ustiona. Dentro una nave o su un veicolo si e' al riparo. Per ora i pericoli
// non uccidono (si scende al massimo a 20 di vita): il gioco e' ancora da provare.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeClimate
{
	/** Dal Director, dove si calcolano nebbia e cenere del momento: il clima del pianeta le cambia,
	 *  muove le particelle (vento, caduta, luce) e fa i pericoli al giocatore di questo computer. */
	EYEINTHESKY_API void Adjust(const UObject* Ctx, AEyeSurvivor* Player, float Dt, float& InOutFogDensity, float& InOutAsh, FLinearColor& InOutAshColor);
	/** Quanta tempesta c'e' adesso sul pianeta (0..1). */
	EYEINTHESKY_API float Storm(const UObject* Ctx, int32 Planet);
	/** Il nome del tempo che fa (per l'HUD e i log): "PIOGGIA DI CENERE", "TEMPESTA DI SABBIA"... */
	EYEINTHESKY_API FString WeatherName(int32 Planet, float StormK);
	/** (Claude di Manu) PIOGGIA: quanta ne cade adesso (0..1), quanto e' bagnato il suolo anche quando smette, e se ci sono i lampi. */
	EYEINTHESKY_API float Rain(const UObject* Ctx, int32 Planet);
	EYEINTHESKY_API float Wetness(const UObject* Ctx, int32 Planet);
	EYEINTHESKY_API bool Lightning(int32 Planet);
	/** La luce del pianeta: quanto chiudere l'esposizione (negativo = piu' scuro) dove sta il giocatore.
	 *  GRAN BANDA ha suolo e foglie che brillano: senza questo l'immagine brucia. */
	EYEINTHESKY_API float ExposureBias(const UObject* Ctx, const FVector& At);
}
