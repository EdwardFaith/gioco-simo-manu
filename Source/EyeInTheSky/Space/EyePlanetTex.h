// EYE IN THE SKY - LE FACCE DEI PIANETI: texture fatte dal gioco (niente immagini scaricate).
//
// Ogni pianeta del sistema dell'Occhio ha la sua faccia, disegnata col rumore su una sfera:
//  - TERRA: continenti, oceani, ghiaccio ai poli, nuvole che girano;
//  - RUGGINE: deserto rosso, macchie scure e crateri;
//  - GRAN BANDA e CORONA: bande di nubi, turbolenze, la grande macchia;
//  - GELO: ghiaccio azzurro; VELO: nubi gialle; BRACE: crosta nera con crepe di lava (che si accendono);
//  - le lune: grigie e craterizzate, di zolfo, di ghiaccio.
// Le texture si fanno in un altro thread (la prima volta che servono) e poi restano.
// Il canale alfa e' "quanto brilla da solo" (la lava): il materiale M_PlanetTex lo usa come emissione.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

class UTexture2D;

namespace EyePlanetTex
{
	/** La faccia (nullptr finche' non e' pronta: si chiede di nuovo il fotogramma dopo). */
	EYEINTHESKY_API UTexture2D* Get(EyeTerra::EPlanetLook Look, int32 Seed, bool bSmall = false);
	/** Solo i pixel (per le prove): W x H, BGRA, riga per riga. */
	EYEINTHESKY_API void Paint(EyeTerra::EPlanetLook Look, int32 Seed, int32 W, int32 H, TArray<FColor>& Out);
}
