// EYE IN THE SKY - GLI EFFETTI DI SPARO (Claude di Simo).
//
// Ogni arma spara il SUO colpo: i proiettili un tracciante giallo, i laser un raggio, il plasma una palla
// che viaggia e scoppia, il Fulminatore fulmini a zig-zag, la doppietta a drago fiamme, i Fnord acido,
// spine, sciami e spore... Per ogni tipo: la BOCCA (cosa esce dalla canna), la SCIA (il colpo in volo)
// e l'IMPATTO (cosa succede dove arriva). Solo effetti: danni e gittata restano quelli dell'arma.
#pragma once

#include "CoreMinimal.h"

class AEyeTerraFX;

namespace EyeShotFx
{
	enum EKind : uint8
	{
		Bullet = 0,   // proiettile: tracciante giallo, vampata, fumo, bossolo
		Silenced,     // proiettile silenziato: quasi niente vampata
		Dart,         // freccette bianche
		Pulse,        // colpi di luce che viaggiano (blaster)
		Laser,        // raggio continuo
		Rail,         // raggio di precisione spesso con la spirale
		Plasma,       // palla di plasma che scoppia
		Lightning,    // fulmini a zig-zag con rami
		Fire,         // fiamme e braci
		Acid,         // gocce d'acido che fanno l'arco e friggono
		Thorn,        // spine e pungiglioni
		Swarm,        // larve che ronzano
		Spore,        // nuvola di spore
		Ion,          // palla di ioni con gli anelli
		Halo,         // anelli di luce d'oro
		Rocket,       // razzo con la scia di fumo
		Grenade,      // granata ad arco
		Egg,          // uovo di nido ad arco
		Bolt,         // dardo di balestra
		Antimatter,   // raggio viola-nero che risucchia
		Num
	};
	EYEINTHESKY_API const TCHAR* KindName(uint8 Kind);
	/** Il tipo di colpo: Arsenal = indice dell'arsenale (-1 = l'arma base del posto Slot). */
	EYEINTHESKY_API uint8 KindFor(int32 Arsenal, int32 Slot);
	/** Le armi a energia o organiche non buttano bossoli. */
	EYEINTHESKY_API bool HasCasing(uint8 Kind);
	/** Il colore della luce alla bocca. */
	EYEINTHESKY_API FLinearColor LightColor(uint8 Kind, const FLinearColor& Tint);

	/** Cosa esce dalla canna (Weight 0..1 = quanto e' grossa l'arma). */
	EYEINTHESKY_API void Muzzle(AEyeTerraFX* FX, uint8 Kind, const FVector& At, const FVector& Fwd, const FLinearColor& Tint, float Weight, int32 Pellets);
	/** Il colpo in volo, dalla canna a dove arriva. Pellet = quale pallino (per non esagerare coi pallettoni). */
	EYEINTHESKY_API void Trail(AEyeTerraFX* FX, uint8 Kind, const FVector& From, const FVector& To, const FLinearColor& Tint, int32 Pellet, int32 Pellets, float FireGap);
	/** Dove arriva. */
	EYEINTHESKY_API void Impact(AEyeTerraFX* FX, uint8 Kind, const FVector& At, const FVector& Back, const FLinearColor& Tint, int32 Pellet, int32 Pellets);
}
