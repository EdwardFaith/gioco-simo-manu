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
	/** (Claude di Simo) Non si disegna (sopra c'e' un modello di Blender) ma prende i colpi lo stesso. */
	bool bGhost = false;
	/** Rifa' la mesh dai cubetti. */
	void Rebuild();
	/** Stacca i cubetti entro Radius cm da WorldPoint (li fa volare se Fx). Ritorna quanti. */
	int32 Blast(const FVector& WorldPoint, float Radius, bool bFx = true);
	/** (Claude di Manu) BLOCCO PER BLOCCO: un proiettile consuma SOLO il cubetto che colpisce; quando ha preso Tough
	 *  danni si stacca. Ritorna -1 nessun cubetto li', 0 rovinato, 1 staccato. OutCenter: il centro del cubetto (mondo). */
	int32 HitCell(const FVector& WorldPoint, float Damage, float Tough, bool bFx, FVector& OutCenter);
	/** Quanti danni regge un cubetto, secondo la sua grandezza (4 m: 720; 1 m: 180; 60 cm: 108). */
	float CellTough() const { return FMath::Max(40.f, Res * 1.8f); }
	/** Rifa' la mesh al prossimo giro (una rosa di pallini: una volta sola, non una per pallino). */
	void RebuildSoon();
	/** Tutti i colori un po' piu' scuri e bruciati (il relitto). */
	void Scorch(float Amount);
	int32 NumCells() const { return Cells.Num(); }
	/** (Edward) Quanti cubetti c'erano appena fatta (per sapere quanto e' rotta: NumCells / StartCells). */
	int32 StartCells = 0;
	/** I cubetti di quando era intera: Restore() la rimette a nuovo (la nave che rientra in battaglia). */
	TMap<FIntVector, FCell> Original;
	void Remember() { Original = Cells; StartCells = Cells.Num(); }
	void Restore() { if (Original.Num()) { Cells = Original; Worn.Reset(); Rebuild(); } }
	/** Schiarisce i colori (Color * Mul, almeno Floor): le navi scure in cielo, viste da sotto, erano sagome nere. */
	void Brighten(float Mul, float Floor, float GlowFloor = 0.f);
	/** Quanto ne resta, 0..1. */
	float Intact() const { return StartCells > 0 ? float(Cells.Num()) / StartCells : 1.f; }
	/** Un raggio (spazio del mondo) colpisce un cubetto? OutDist: a che distanza da Start. */
	bool Ray(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist) const;
private:
	TMap<FIntVector, float> Worn;   // i danni gia' presi dai cubetti rovinati
	bool bStale = false;
	FIntVector Lo = FIntVector(0), Hi = FIntVector(-1);   // l'ingombro dei cubetti (Rebuild)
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
	/** La mesh a blocchi figlia diretta di Root (quella fatta da Blockify), o nessuna. */
	EYEINTHESKY_API UEyeBlockMesh* MeshOf(const USceneComponent* Root);
	/** Una mesh a blocchi vuota, sotto Parent (bAbsolute: si muove da sola nel mondo). */
	EYEINTHESKY_API UEyeBlockMesh* NewMesh(AActor* Owner, USceneComponent* Parent, float Res, bool bAbsolute);
	/** Riempie di cubetti la scatola Center +- Size/2 (spazio della mesh, cm); almeno uno strato anche se sottile. */
	EYEINTHESKY_API void FillBox(UEyeBlockMesh* M, const FVector& Center, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, uint8 Pattern = 0);
}
