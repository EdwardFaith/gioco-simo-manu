// EYE IN THE SKY - (Claude di Manu) IL CIELO E IL MARE DI OGNI PIANETA: una riga per pianeta (Manu: "ogni pianeta ha il suo cielo").
// Il cielo lo disegna M_CieloPianeta (Terra/EyeTerraSky.cpp), il mare M_Acqua (Terra/EyeVoxelWorld.cpp); materiali in Tools/build_cielo_acqua.py.
#pragma once

#include "CoreMinimal.h"

struct FEyePlanetSky
{
	// l'aria: quanto pende verso ogni colore (1,1,1 = grigia), e quanta luce
	FLinearColor Air, Haze, Sun;
	float AirMul, HazeMul, SunMul, Amb;
	// le nuvole: quante (0..1), quanto stirate lungo e di traverso, il vento; il chiaro (A = veli alti), lo scuro (A = quanto coprono)
	FLinearColor Clouds, Light, Dark;
	// l'arco degli anelli: la sua asse, quanto si vede; il colore, quanto e' largo
	FLinearColor Ring, RingCol;
	// due lune: dove (azimut, altezza in gradi), raggio in gradi, tipo (0 roccia, 1 gas, 2 lava, 3 spezzata) e colore
	struct FMoon { float Az, El, R; int32 Type; FLinearColor Col; } A, B;
	FLinearColor Aurora, AuroraB;     // A = quanto
	FLinearColor Stars;               // la nebulosa; A = quanto si vede anche di giorno
	// il mare: quanto diffonde e quanto assorbe (1/10 di metro), le onde, la schiuma, le vene di luce (A = quanto)
	FLinearColor Scatter, Absorb, Glow;
	float Wave, Foam;
	bool bRealClouds;                 // le nuvole volumetriche di Unreal (solo dove il cielo e' tutto nuvole)
};

namespace EyePlanetSky
{
	/** Il pianeta Pl (0..14); le lune e gli altri: la riga della Terra. */
	const FEyePlanetSky& Of(int32 Pl);
}
