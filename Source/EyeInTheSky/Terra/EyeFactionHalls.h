// EYE IN THE SKY - (Claude delle costruzioni) LE FORME DELLE FAZIONI: caserme, poi case e palazzi. Solo i blocchi e dove
// stanno le cose; le regole (scudo, conquista, operai) restano in EyeBarracks*, le citta' in EyeTerraGenCity.
//
// Stesse coordinate di EyeBase::FPlan: in voxel, zero al centro, la porta verso +X, z = 0 il primo blocco sul pavimento.
// Funzioni pure: stesso risultato su tutti i computer, si possono chiamare da qualsiasi thread.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeBarracksPlan.h"

namespace EyeHalls
{
	/** Riempie il progetto della caserma. Falso: per questo stile la forma nuova non c'e' ancora, usare quella di prima. */
	EYEINTHESKY_API bool BuildBarracks(EyeBase::FPlan& P, int32 Style, int32 Size);

	/** Dove sta il cuore (crogiolo, aureola, regina madre): i piedi, in voxel, e quanto e' largo e alto. */
	struct FHeart { FVector3f At = FVector3f::ZeroVector; float Radius = 0.f, HalfWide = 0.f, Height = 0.f, Below = 0.f, Room = 0.f; };   // Below: se il cuore sta in alto, di quanto e' sotto il pavimento della sala; Room: quanto e' larga
	EYEINTHESKY_API FHeart HeartOf(int32 Style, int32 Size);

	/** I posti dove nascono i soldati (gli stampi): a terra, in voxel, e verso dove guardano. */
	struct FCradle { FVector3f At = FVector3f::ZeroVector; float Yaw = 0.f; };
	EYEINTHESKY_API void CradlesOf(int32 Style, int32 Size, TArray<FCradle>& Out);

	/** I blocchi nascosti (HiddenHull) dentro il cuore e dentro uno stampo: rotti quelli, il modello va in pezzi. In voxel del progetto. */
	EYEINTHESKY_API void HeartCells(int32 Style, int32 Size, TArray<FIntVector>& Out);
	EYEINTHESKY_API void CradleCells(int32 Style, const FCradle& C, TArray<FIntVector>& Out);
	/** Vero se questa caserma e' fatta con le forme di qui (e quindi ha il cuore nuovo). */
	EYEINTHESKY_API bool IsNew(int32 Style, int32 Size);
	EYEINTHESKY_API bool AnyNew();
	/** Le bocche da cui esce il fumo (voxel). */
	EYEINTHESKY_API void StacksOf(int32 Style, int32 Size, TArray<FVector>& Out);

	/** Il controllo: si arriva a piedi dappertutto? c'e' qualcosa per aria? qualcosa dentro qualcos'altro? Scrive nel log, torna quanti errori. */
	EYEINTHESKY_API int32 Check(const EyeBase::FPlan& P, int32 Style, int32 Size);
}
