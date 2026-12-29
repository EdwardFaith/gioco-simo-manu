// EYE IN THE SKY - (Claude delle costruzioni) LA VESTE DELLE CASERME: colonne scolpite, vetrate, lamiere, chitina sopra i blocchi.
//
// Sotto restano i cubi, che fermano, si rompono e vanno in rete come sempre. Sopra, ogni pezzo di architettura (Tools/veste_*_blender.py)
// copre un gruppo di blocchi e lo tiene d'occhio: rotto un blocco, nel pezzo si apre il buco (EyeCarve) e sotto si vedono i cubi; rotti
// troppi, il pezzo crolla. Quando gli operai rifanno i blocchi il pezzo torna. Solo aspetto: ognuno lo disegna sul suo computer, dai blocchi.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Terra/EyeBarracksPlan.h"
#include "EyeHallDress.generated.h"

class AEyeVoxelWorld;
class UStaticMeshComponent;

namespace EyeHalls
{
	/** Un pezzo della veste: il modello (/Game/Modelli/SM_<Mesh>) e dove sta, in cm, nello spazio della caserma. */
	struct FDress { FString Mesh; FTransform X; bool Inner() const { return Mesh.Contains(TEXT("_Dentro")) || Mesh.Contains(TEXT("_Carne")) || Mesh.Contains(TEXT("CupolaDentro")) || Mesh.Contains(TEXT("_Trave")) || Mesh.Contains(TEXT("_Pilastro")) || Mesh.Contains(TEXT("_Volta")) || Mesh.Contains(TEXT("_Soffitto")) || Mesh.Contains(TEXT("_Fondo")) || Mesh.Contains(TEXT("VN_Gola")) || Mesh.Contains(TEXT("VF_Scala")) || Mesh.Contains(TEXT("_Zanna")); } bool OnHidden() const { return Mesh.Contains(TEXT("Balaustra")) || Mesh.Contains(TEXT("VN_Bocca")) || Mesh.Contains(TEXT("_Zanna")) || Mesh.Contains(TEXT("VF_Scala")); } };
	/** Tutti i pezzi di questa caserma (vuoto: per questo stile non c'e' ancora). */
	void DressOf(const EyeBase::FPlan& P, int32 Style, int32 Size, TArray<FDress>& Out);
	/** Il controllo: quanto la veste entra dove si cammina. Torna gli errori. */
	int32 CheckDress(const EyeBase::FPlan& P, int32 Style, int32 Size, const TBitArray<>& Walk);
}

UCLASS()
class UEyeHallDress : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeHallDress, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }

private:
	struct FPiece
	{
		TWeakObjectPtr<UStaticMeshComponent> C;
		TArray<FIntVector> Cells;      // i blocchi (mondo) che copre
		TBitArray<> Lost;              // quali mancano gia' (i buchi fatti)
		int32 NumLost = 0;
		bool bOn = false;
	};
	struct FSuit
	{
		TWeakObjectPtr<AActor> Actor;
		TArray<EyeHalls::FDress> List;
		TArray<FPiece> Pieces;         // in ordine come List; si montano pochi per volta
		int32 Style = -1, Next = 0;
	};
	TMap<int32, FSuit> Suits;
	float ScanT = 0.f;

	void Scan(AEyeVoxelWorld* W, const FVector& View);
	void Mount(const EyeBase::FSite& Si, FSuit& S);
	void Watch(AEyeVoxelWorld* W, FSuit& S, FPiece& P);
};
