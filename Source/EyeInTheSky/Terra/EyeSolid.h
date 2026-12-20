// EYE IN THE SKY - (Claude di Simo) LE COSE GRANDI SONO SOLIDE: giganti e corazzate non si attraversano.
//
// Chi cammina, la navetta e la nave-casa sono "sfere" che vengono spinte fuori da:
//  - il CORPO dei giganti (gambe, busto, braccia, testa: blocco per blocco, anche quando ne mancano pezzi);
//  - lo SCAFO delle corazzate del cielo (le scatole, i cilindri, i coni e le sfere di cui sono fatte).
// Dentro una corazzata (l'interno da esplorare) lo scafo di quella corazzata non spinge.
#pragma once

#include "CoreMinimal.h"

class UEyeBlockMesh;
class UStaticMeshComponent;

namespace EyeSolid
{
	/** Spinge fuori la sfera (Center, Radius). Ignore: un gigante da non contare (quello che guidi). OutNormal: verso dove e' stata spinta.
	 *  Ritorna se e' stata spinta. */
	EYEINTHESKY_API bool PushOut(const UObject* Ctx, FVector& Center, float Radius, const AActor* Ignore = nullptr, FVector* OutNormal = nullptr, AActor** OutWho = nullptr);
	/** Spinge fuori una sfera da una forma base (Cube, Cylinder, Cone, Sphere del motore) messa come la componente. */
	bool PushFromShape(const UStaticMeshComponent* M, FVector& Center, float Radius);
	/** Spinge fuori una sfera dai cubetti di una mesh a blocchi (le corazzate: anche i buchi dei colpi restano buchi). */
	bool PushFromBlocks(const UEyeBlockMesh* M, FVector& Center, float Radius);
	/** (Claude di Simo) Come PushOut ma lungo tutto il tratto Move (a passi corti): chi va veloce non passa piu' attraverso le pareti.
	 *  Pos alla fine e' dove si e' fermata (al primo urto) o Pos+Move. */
	EYEINTHESKY_API bool Sweep(const UObject* Ctx, FVector& Pos, const FVector& Move, float Radius, FVector* OutNormal = nullptr);
}
