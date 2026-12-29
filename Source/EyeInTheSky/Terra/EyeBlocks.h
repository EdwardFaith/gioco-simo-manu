// EYE IN THE SKY - TERRA: TUTTO A BLOCCHI.
//
// Le macchine, i carri, i soldati erano fatti di scatole (cubi, cilindri, sfere di Unreal). Qui diventano
// BLOCCHI veri, come la nave e il mondo: ogni gruppo di scatole (un pezzo che si muove insieme: la scocca, la
// torretta, una ruota, un braccio) diventa UNA mesh di cubetti da Res cm coi colori delle scatole, fatta col
// materiale dei voxel (M_Voxel). Le scatole restano nascoste solo per prendere i colpi.
// Un colpo stacca i cubetti attorno al punto (UEyeBlockMesh::Blast): si rompono a pezzi.
#pragma once

#include "CoreMinimal.h"
#include "Core/EyeMesh.h"
#include "EyeBlocks.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API UEyeBlockMesh : public UEyeMesh
{
	GENERATED_BODY()

public:
	struct FCell { FLinearColor Color; float Emissive = 0.f; uint8 Pattern = 0; };
	/** I cubetti (coordinate in cubetti, nello spazio del componente padre). */
	TMap<FIntVector, FCell> Cells;
	float Res = 5.f;
	/** (Claude di Simo) Non si disegna (sopra c'e' un modello di Blender) ma prende i colpi lo stesso. */
	bool bGhost = false;
	/** (Claude di Simo) SI TOCCA: anche i raggi dei fucili (ECC_Visibility) la colpiscono, cubetto per cubetto (i colossi). */
	bool bSolidShots = false;
	/** (Claude di Manu) LA GRANA FINE: con 4 ogni cubetto e' fatto di 4x4x4 pezzi che si staccano uno per uno (gli
	 *  incrociatori: cubetti da 4 m, pezzi da 1 m). Cells resta la mappa grossa (piani, porte, urti); un cubetto sparisce da
	 *  Cells quando ha perso tutti i pezzi. Left: i pezzi rimasti, solo dei cubetti gia' rotti (un bit ognuno, x + 4y + 16z). */
	int32 Fine = 1;
	TMap<FIntVector, uint64> Left;
	/** Leva i pezzi sugli spigoli vivi: lo scafo da vicino non e' piu' a scatoloni. */
	void Bevel();
	/** (Claude di Manu) IL GUSCIO: un modello liscio e realistico sopra i cubetti (colossi, mostri). I cubetti restano per i colpi e
	 *  gli urti; dove ne manca uno il guscio si apre (M_CorpoScavo) e dentro si vedono i cubetti veri. bMirror: il lato sinistro.
	 *  Inner: di che colore e' dentro; Glow: quanto brilla qualche cubetto la' in fondo. Da chiamare coi Cells gia' messi. */
	void SetShell(UStaticMesh* Model, bool bMirror, const FLinearColor& Inner, float Glow);
	UStaticMeshComponent* GetShell() const { return Shell; }
	/** (Claude di Manu) LA PELLE (gli incrociatori): le facce di fuori non stanno piu' sulla griglia, i loro angoli vanno su una superficie
	 *  liscia e portano il materiale M_Scafo (Style: 0 lamiera rossa, 1 marmo e oro, 2 chitina). Costa come i cubetti di prima. Dove un colpo
	 *  toglie qualcosa gli angoli li' attorno tornano sulla griglia e si vedono i cubetti veri. Pin: gli angoli qui dentro non si muovono.
	 *  Da chiamare coi Cells gia' messi, dopo Remember. */
	void SetSkin(UMaterialInterface* Mat, int32 Style, const FBox& Pin);
	/** Quanto e' grande quello che si stacca. */
	float PieceSize() const { return Res / Fine; }
	/** C'e' un pezzo in questo punto (spazio della mesh, cm)? */
	bool SolidAt(const FVector& Local) const;
	/** Rifa' tutta la mesh dai cubetti. */
	void Rebuild();
	/** Stacca i cubetti entro Radius cm da WorldPoint (li fa volare se Fx). Ritorna quanti. */
	int32 Blast(const FVector& WorldPoint, float Radius, bool bFx = true);
	/** (Claude di Manu) BLOCCO PER BLOCCO: un proiettile consuma SOLO il cubetto che colpisce; quando ha preso Tough
	 *  danni si stacca. Ritorna -1 nessun cubetto li', 0 rovinato, 1 staccato. OutCenter: il centro del cubetto (mondo). */
	int32 HitCell(const FVector& WorldPoint, float Damage, float Tough, bool bFx, FVector& OutCenter);
	/** Quanti danni regge un cubetto, secondo la sua grandezza (4 m: 720; 1 m: 180; 60 cm: 108). */
	float CellTough() const { return FMath::Max(40.f, PieceSize() * 1.8f); }
	/** Rifa' la mesh al prossimo giro (una rosa di pallini: una volta sola, non una per pallino). */
	void RebuildSoon();
	/** (Claude di Manu) Toglie (Out li tiene) e rimette dei cubetti: si rifanno solo i tasselli toccati. */
	void Take(const TArray<FIntVector>& What, TMap<FIntVector, FCell>& Out);
	void Give(const TMap<FIntVector, FCell>& What);
	/** Tutti i colori un po' piu' scuri e bruciati (il relitto). */
	void Scorch(float Amount);
	int32 NumCells() const { return Cells.Num(); }
	/** (Edward) Quanti cubetti c'erano appena fatta (per sapere quanto e' rotta: NumCells / StartCells). */
	int32 StartCells = 0;
	/** I cubetti di quando era intera: Restore() la rimette a nuovo (la nave che rientra in battaglia). */
	TMap<FIntVector, FCell> Original;
	TMap<FIntVector, uint64> OriginalLeft;
	void Remember() { Original = Cells; OriginalLeft = Left; StartCells = Cells.Num(); }
	void Restore() { if (Original.Num()) { Cells = Original; Left = OriginalLeft; Worn.Reset(); BuildLater(); } }
	/** Schiarisce i colori (Color * Mul, almeno Floor): le navi scure in cielo, viste da sotto, erano sagome nere. */
	void Brighten(float Mul, float Floor, float GlowFloor = 0.f);
	/** Quanto ne resta, 0..1. */
	float Intact() const { return StartCells > 0 ? float(Cells.Num()) / StartCells : 1.f; }
	/** Un raggio (spazio del mondo) colpisce un cubetto? OutDist: a che distanza da Start. */
	bool Ray(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist) const;
	/** Rifa' la mesh al prossimo fotogramma, e solo se si vede (chi e' nascosto la rifa' quando torna visibile). */
	void BuildLater();
	virtual void OnVisibilityChanged() override;
	virtual void OnHiddenInGameChanged() override;
	virtual void DestroyComponent(bool bPromoteChildren = false) override;
	virtual void SetMaterial(int32 Index, UMaterialInterface* Mat) override;
private:
	TMap<FIntVector, float> Worn;   // i danni gia' presi dai cubetti rovinati
	bool bStale = false;
	bool bAll = false;    // da rifare tutta, non solo i tasselli toccati
	bool bLate = false;   // cambiata mentre era nascosta
	void Measure();
	void RestTiles();
	// UNA MESH GRANDE A PEZZI: lo scafo (decine di migliaia di cubetti) e' diviso in tasselli di 16 cubetti, un componente
	// ognuno. Quando si stacca un pezzo si rifa' solo il suo tassello, non la nave intera.
	static constexpr int32 TileCells = 16;
	static constexpr int32 TiledFrom = 4000;
	UPROPERTY() TArray<TObjectPtr<UEyeMesh>> Tiles;
	TMap<FIntVector, int32> TileAt;
	TSet<FIntVector> Dirty;
	bool bTiled = false;
	static FIntVector TileOf(const FIntVector& C) { return FIntVector(C.X >> 4, C.Y >> 4, C.Z >> 4); }
	void Touch(const FIntVector& C);
	void RebuildDirty(double Budget = 0.0);   // Budget in secondi: quello che avanza al prossimo fotogramma (0 = tutto subito)
	bool bMore = false;   // (Claude di Simo) c'e' ancora un pezzo della ricostruzione di prima
	int32 HolesAt = -1;   // quanti pezzi c'erano quando si sono fatti i buchi nel guscio
	void Follow(UEyeMesh* T) const;
	void Touchable(UEyeMesh* T, bool bAny) const;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Shell;
	UPROPERTY() TObjectPtr<class UVolumeTexture> Bitten;   // un punto per cubetto: 255 = tolto
	bool bShellMirror = false;
	FLinearColor Inner = FLinearColor(0.2f, 0.2f, 0.2f);
	float InnerGlow = 0.f, ShellSoot = 0.f;
	FIntVector ShLo = FIntVector(0), ShDim = FIntVector(0);
	void ShellHoles();   // aggiorna Bitten
	struct FSkinPoint { FVector3f P, N; FLinearColor C; };
	TMap<FIntVector, FSkinPoint> SkinAt;   // un angolo della griglia -> dove sta sulla pelle
	UPROPERTY() TObjectPtr<UMaterialInterface> SkinMat;
	int32 SkinStyle = 0;
	bool bSkin = false;
	bool Hurt(const FIntVector& C) const { return Left.Contains(C) || (!Cells.Contains(C) && Original.Contains(C)); }
	struct FBuild { TArray<FVector> V; TArray<int32> T; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> C; };
	/** Full: tutte le facce (i colpi); se c'e' il guscio in B vanno solo quelle scoperte da un colpo. */
	void Emit(const FIntVector& C, const FCell& Cell, FBuild& B, FBuild& Full) const;
	void Fill(UEyeMesh* M, const FBuild& B, const FBuild& Full) const;
	uint64 MaskOf(const FIntVector& C) const { const uint64* M = Left.Find(C); return M ? *M : ~0ull; }
	/** Leva un pezzo (coordinate fini). false se non c'era. */
	bool TakePiece(const FIntVector& F);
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
	/** (Claude di Manu) DORME: un pezzo nascosto che non prende colpi smette di seguire il corpo (il motore salta i figli in
	 *  posizione assoluta: ce n'erano 6600 spostati a vuoto a ogni fotogramma). La sua posizione relativa resta. */
	EYEINTHESKY_API void Sleep(USceneComponent* C);
	EYEINTHESKY_API void Wake(USceneComponent* C);
	/** Dov'e' davvero nel mondo, anche se dorme. */
	EYEINTHESKY_API FTransform Where(const USceneComponent* C);
	/** La mesh a blocchi figlia diretta di Root (quella fatta da Blockify), o nessuna. */
	EYEINTHESKY_API UEyeBlockMesh* MeshOf(const USceneComponent* Root);
	/** Una mesh a blocchi vuota, sotto Parent (bAbsolute: si muove da sola nel mondo). */
	EYEINTHESKY_API UEyeBlockMesh* NewMesh(AActor* Owner, USceneComponent* Parent, float Res, bool bAbsolute);
	/** Riempie di cubetti la scatola Center +- Size/2 (spazio della mesh, cm); almeno uno strato anche se sottile. */
	EYEINTHESKY_API void FillBox(UEyeBlockMesh* M, const FVector& Center, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, uint8 Pattern = 0);
}
