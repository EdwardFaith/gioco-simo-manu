// EYE IN THE SKY - TERRA: TUTTO A BLOCCHI.
//
// Le macchine, i carri, i soldati erano fatti di scatole (cubi, cilindri, sfere di Unreal). Qui diventano
// BLOCCHI veri, come la nave e il mondo: ogni gruppo di scatole (un pezzo che si muove insieme: la scocca, la
// torretta, una ruota, un braccio) diventa UNA mesh di cubetti da Res cm coi colori delle scatole, fatta col
// materiale dei voxel (M_Voxel). Le scatole restano nascoste solo per prendere i colpi.
// Un colpo stacca i cubetti attorno al punto (UEyeBlockMesh::Blast): si rompono a pezzi.
#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "EyeBlocks.generated.h"

UCLASS()
class EYEINTHESKY_API UEyeBlockMesh : public UProceduralMeshComponent
{
	GENERATED_BODY()

public:
	struct FCell { FLinearColor Color; float Emissive = 0.f; uint8 Pattern = 0; };
	/** I cubetti (coordinate in cubetti, nello spazio del componente padre). */
	TMap<FIntVector, FCell> Cells;
	float Res = 5.f;
	/** Rifa' la mesh dai cubetti. */
	void Rebuild();
	/** Stacca i cubetti entro Radius cm da WorldPoint (li fa volare se Fx). Ritorna quanti. */
	int32 Blast(const FVector& WorldPoint, float Radius, bool bFx = true);
	/** Tutti i colori un po' piu' scuri e bruciati (il relitto). */
	void Scorch(float Amount);
	int32 NumCells() const { return Cells.Num(); }
};

namespace EyeBlocks
{
	/** Fa a blocchi le scatole figlie DIRETTE di Root (una mesh). bKeepBoxes: restano nascoste per i colpi. */
	EYEINTHESKY_API UEyeBlockMesh* Blockify(USceneComponent* Root, float Res, bool bKeepBoxes);
	/** Tutto l'attore: ogni componente che ha scatole figlie diventa una mesh di blocchi. Ritorna quante. */
	EYEINTHESKY_API int32 BlockifyActor(AActor* Actor, float Res, bool bKeepBoxes);
	/** Stacca i cubetti di tutte le mesh a blocchi dell'attore entro Radius da WorldPoint. */
	EYEINTHESKY_API int32 BlastActor(AActor* Actor, const FVector& WorldPoint, float Radius, bool bFx = true);
	/** Scurisce tutte le mesh a blocchi dell'attore (relitto, cadavere bruciato). */
	EYEINTHESKY_API void ScorchActor(AActor* Actor, float Amount);
}
