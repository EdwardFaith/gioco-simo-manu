// EYE IN THE SKY - (Claude di Manu) IL CORPO DELLA NAVETTA (Tools/navetta_blender.py): il modello liscio di Blender, uno per fazione,
// e sotto i suoi cubi veri da 12,5 cm (Content/Colossi/N.col). Dove prende un colpo il guscio si apre e i cubi si staccano.
#pragma once

#include "CoreMinimal.h"

class UEyeBlockMesh;

namespace EyeShuttle
{
	/** La navetta (origine all'angolo basso, muso a +X, 600 x 400 x 300 cm). */
	UEyeBlockMesh* Make(AActor* Owner, USceneComponent* Parent, int32 Fac);
	/** I suoi blocchi da mezzo metro, per gli urti e per quando e' posata (HiddenHull: solidi ma non disegnati). */
	void Coarse(TMap<FIntVector, uint8>& Out, int32 Fac);
	/** Questi blocchi da mezzo metro non ci sono piu': si rompe anche il corpo che si vede. */
	void Break(UEyeBlockMesh* M, const TArray<FIntVector>& Gone, bool bFx);
}
