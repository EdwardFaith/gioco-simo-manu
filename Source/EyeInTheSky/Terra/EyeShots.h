// EYE IN THE SKY - (Claude di Manu) LA REGIA DELLA CAMPAGNA: un filmato e' una fila di inquadrature, ogni inquadratura una curva
// di punti (dove sta la camera, cosa guarda, che obiettivo). Mano che trema, fuoco sul soggetto, bande nere, SPAZIO tenuto per saltare.
// Non e' un video: si gira nel mondo vero, coi blocchi che ci sono in quel momento.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeShots
{
	/** Un punto della curva. T: secondi dall'inizio dell'inquadratura. At, Look: nel mondo. */
	struct FKey { float T; FVector At, Look; float Fov = 62.f, Roll = 0.f; };
	struct FShot
	{
		TArray<FKey> Keys;
		float Shake = 0.35f;                       // la mano di chi riprende (0: cavalletto)
		float Fstop = 0.f;                         // 0: tutto a fuoco; 2 molto sfocato
		TFunction<FVector()> Follow;               // cosa guarda, se si muove (al posto di Look)
		TFunction<void(float, float)> Act;         // ogni fotogramma: secondi dentro l'inquadratura, Dt
	};
	/** Comincia. bSkip: tenendo SPAZIO si va alla fine (le Act delle inquadrature saltate ricevono il loro ultimo secondo). */
	void Play(AEyeSurvivor* P, TArray<FShot>&& Film, bool bSkip = true);
	bool On();
	/** Quale inquadratura, e da quanto. */
	int32 Shot();
	float Time();
	/** Ogni fotogramma, mentre c'e' un filmato: vero finche' dura. */
	bool Tick(AEyeSurvivor* P, float Dt);
	void Stop(AEyeSurvivor* P);
	/** Un tremito che si aggiunge alla mano (un botto, un crollo). */
	void Jolt(float Power);
	/** Rumore di mano, per le camere tenute a mano fuori dai filmati. */
	FRotator Hand(float Clock, float Power);
	/** Il fuoco su un punto, anche fuori dai filmati (Fstop 0: si spegne). */
	void Focus(AEyeSurvivor* P, float Dist, float Fstop);
}
