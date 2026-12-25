// EYE IN THE SKY - LE TANE NASCOSTE dei pianeti-base delle fazioni (Terra, Corona, Ossario). Claude di Simo.
//
// Il pianeta della tua fazione e' sicuro (pochi nemici, niente ondate ne' guerra), ma ha cinque tane nascoste,
// lontane dalla base e su nessuna mappa: un GIGANTE (boss), un NIDO di ragni con il loro bruto, un CORO celeste
// (la Ruota e i Serafini), un CAMPO MINATO
// e il BOSS di quel pianeta (Terra/EyeBeast: Mastino di Ferro, Scorpione d'Oro, Millepiedi d'Ossa). Avvicinandoti senti un avviso; a 60 m la tana si sveglia.
// Vinta la tana: ricompensa. Le tane degli altri pianeti-base si svegliano anche per chi e' di passaggio.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeLairs
{
	/** Ogni fotogramma (da AEyeTerraDirector::UpdateSpawns). */
	EYEINTHESKY_API void Update(UObject* Ctx, AEyeSurvivor* Player, float Dt, bool bHomePlanet);
	/** Per le prove: dove sta la tana I del pianeta (false se il pianeta non ne ha). */
	EYEINTHESKY_API bool LairSpot(const UObject* Ctx, int32 Planet, int32 I, FVector& Out);
	/** Quante tane sono gia' state svegliate (per le prove). */
	EYEINTHESKY_API int32 NumWoken();
}
