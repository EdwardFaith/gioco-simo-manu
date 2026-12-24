// EYE IN THE SKY - LA MAPPA 3D DEI PIANETI (M). Claude di Simo.
//
// Ogni pianeta e' una mappa che si avvolge (8 km): la mappa lo mostra come un GLOBO che si gira col mouse.
// Si sblocca la prima volta che entri nella sua atmosfera (sotto 1,5 km), e resta sbloccata (GameUserSettings).
// I colori vengono dal terreno vero (il generatore): mare, biomi, montagne, citta'.
#pragma once

#include "CoreMinimal.h"

namespace EyeTerra { struct FGenerator; }

namespace EyePlanetMap
{
	/** Ogni fotogramma (dall'HUD): se sei nell'aria di un pianeta, la sua mappa si sblocca. true = appena sbloccata. */
	EYEINTHESKY_API bool Note(const UObject* Ctx, const FVector& At);
	EYEINTHESKY_API bool IsUnlocked(int32 Planet);
	/** (Claude di Simo) Una luna e' caduta: i globi si ricolorano. */
	EYEINTHESKY_API void Forget();
	/** Le celle del globo: N longitudini x N/2 latitudini, colore del terreno (si calcolano una volta per pianeta). */
	EYEINTHESKY_API const TArray<FLinearColor>& Colors(const EyeTerra::FGenerator& Gen, int32 Planet, int32& OutN);
	/** Punto del mondo -> longitudine/latitudine (radianti) sul globo del suo pianeta. */
	EYEINTHESKY_API void ToLonLat(const FVector& World, int32 Planet, float& OutLon, float& OutLat);
	/** (Manu) Il contrario: da lon/lat al punto del mondo (Z = 0). Per il puntino messo sulla mappa. */
	EYEINTHESKY_API FVector FromLonLat(int32 Planet, float Lon, float Lat);
}
