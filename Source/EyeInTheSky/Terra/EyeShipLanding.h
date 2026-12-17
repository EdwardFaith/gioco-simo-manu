// EYE IN THE SKY - L'ATTERRAGGIO VERO (nave-casa e nave personale).
//
// Una nave che si posa non si ferma sul primo albero o sul primo tetto: sceglie la "piazzola"
// (la quota del suolo vero sotto di lei, la mediana delle colonne: alberi, palazzi e massi non contano),
// poi scende dritta e SCHIACCIA tutto quello che sta sopra la piazzola nella sua impronta
// (blocchi via con SetVoxel, cosi' in rete lo vedono tutti; chi ci sta sotto, nemici e bestie, muore).
#pragma once

#include "CoreMinimal.h"

class AActor;

namespace EyeLanding
{
	/** Una colonna dell'impronta della nave, in voxel del mondo: XY e da che quota parte la pancia. */
	struct FColumn
	{
		FIntPoint XY;
		int32 Bottom = 0;
	};

	/** La quota della piazzola (l'ultimo voxel pieno del suolo, si appoggia a Pad + 1). Cerca dalla pancia in giu'.
	 *  Falso se sotto c'e' soprattutto mare. */
	bool FindPad(const UObject* Ctx, const TArray<FColumn>& Cols, int32& OutPad);

	/** Si puo' schiacciare (non e' aria, non e' indistruttibile)? */
	bool Crushable(uint8 T);

	/** Schiaccia in ogni colonna i blocchi da Bottom - Below a Bottom + Above (compresi) che stanno sopra la
	 *  piazzola. Ritorna quanti ne ha tolti; i detriti volano via da Center. */
	int32 CrushSlab(UObject* Ctx, const TArray<FColumn>& Cols, int32 Below, int32 Above, int32 Pad, const FVector& Center, int32 MaxDebris = 24);

	/** Il colpo dell'atterraggio: polvere, botto, tremore. */
	void Touchdown(UObject* Ctx, const FVector& At, float Size);

	/** Chi resta sotto (nemici, bestie: non i giocatori) muore schiacciato. InBox: il punto e' nell'impronta? */
	void CrushPawns(AActor* Ship, const FVector& Center, float Radius, TFunctionRef<bool(const FVector&)> InBox);
}
