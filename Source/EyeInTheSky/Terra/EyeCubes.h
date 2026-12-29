// EYE IN THE SKY - (Claude di Manu) DA UN MODELLO LISCIO AI SUOI CUBETTI.
//
// Regola di Manu: fuori modelli e texture veri, sotto tutto a cubetti che si rompono uno per uno. Colossi, nuclei e sacchi hanno i
// cubetti scritti a mano; qui si ricavano da soli da un modello qualsiasi (basta che sia importato con allow_cpu_access): il guscio
// passa in una griglia, il dentro si riempie. Il risultato si tiene in memoria, uno per modello.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeBlocks.h"

class UStaticMesh;

namespace EyeCubes
{
	struct FModel
	{
		TMap<FIntVector, UEyeBlockMesh::FCell> Cells;
		TSet<FIntVector> Loose;    // staccati gia' in origine (una fiammella): non cadono da soli
		float Res = 8.f;
		bool bHung = false;        // appeso: si regge in alto invece che per terra
		bool bOk = false;
	};
	/** I cubetti del modello (coordinate del modello / Res). Inner, Glow: di che colore e' dentro e quanto brilla. */
	EYEINTHESKY_API const FModel& Of(const UStaticMesh* Model, const FLinearColor& Inner, float Glow, bool bHung);
	EYEINTHESKY_API bool Known(const UStaticMesh* Model);
	/** Un raggio (spazio del modello) fra T0 e T1: il primo cubetto. */
	EYEINTHESKY_API bool Ray(const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, float Res, const FVector& Start, const FVector& Dir, double T0, double T1, double& OutT);
	/** Il modello diventa cubetti veri col suo guscio liscio sopra. */
	EYEINTHESKY_API UEyeBlockMesh* Open(AActor* Owner, UStaticMesh* Model, const FModel& M, const FTransform& X, const FLinearColor& Inner, float Glow);
	/** Cade tutto quello che non e' piu' attaccato alla base (o al gancio; bAfloat: al pezzo piu' grosso). Ritorna quanti cubetti. */
	EYEINTHESKY_API int32 DropLoose(UEyeBlockMesh* B, const FModel& M, bool bAfloat = false);
	/** Va in pezzi: vola una manciata dei suoi cubetti, coi colori veri. */
	EYEINTHESKY_API void Crumble(const UObject* Ctx, const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, float Res, const FTransform& X, const FVector& From, int32 Count);
}
