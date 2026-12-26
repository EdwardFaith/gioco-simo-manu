// EYE IN THE SKY - (Claude di Manu) UEyeMesh: LE MESH FATTE DAL GIOCO (il mondo a blocchi, le navi, gli incrociatori, i pianeti).
//
// Prende il posto di UProceduralMeshComponent, con le stesse funzioni. Quello di Unreal rifaceva da capo ogni pezzo a ogni
// fotogramma (e tutte le sue ombre), teneva 200 byte di memoria per vertice e a ogni sezione nuova ricaricava anche le altre:
// era il motivo per cui il mondo compariva a cubi e il processore non stava dietro. Qui invece:
//  - i dati si preparano su un altro thread (Prepare), si mandano UNA volta alla scheda video e la copia in memoria si butta;
//  - si disegna dalla strada delle mesh fisse: i comandi restano pronti, le ombre restano in cache;
//  - cambiare un pezzo non tocca gli altri (Set: tanti pezzi, un colpo solo).
#pragma once

#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "Interfaces/Interface_CollisionDataProvider.h"
#include "EyeMesh.generated.h"

class FEyeMeshPart;
typedef TSharedPtr<FEyeMeshPart, ESPMode::ThreadSafe> FEyeMeshPartPtr;

UCLASS()
class EYEINTHESKY_API UEyeMesh : public UMeshComponent, public IInterface_CollisionDataProvider
{
	GENERATED_BODY()

public:
	UEyeMesh();

	/** Prepara un pezzo (da qualsiasi thread). Vuoto se non c'e' niente da disegnare. */
	static FEyeMeshPartPtr Prepare(const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FLinearColor>& C, bool bSRGB);
	/** Mette i pezzi preparati, tutti insieme (un pezzo vuoto toglie quello che c'era). First: il numero del primo. */
	void Set(int32 First, TArrayView<const FEyeMeshPartPtr> In);

	// --- come UProceduralMeshComponent ---
	void CreateMeshSection_LinearColor(int32 Section, const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FLinearColor>& C, bool bCollision = false, bool bSRGB = false);
	void CreateMeshSection(int32 Section, const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FColor>& C, bool bCollision = false);
	/** (Claude di Manu) Solo i colpi, senza disegnare: la forma piena sotto un guscio (UEyeBlockMesh::SetShell). */
	void SetSolid(const TArray<FVector>& V, const TArray<int32>& T);
	void ClearMeshSection(int32 Section);
	void ClearAllMeshSections();
	int32 GetNumSections() const { return Parts.Num(); }
	bool HasAny() const { for (const FEyeMeshPartPtr& P : Parts) { if (P.IsValid()) { return true; } } return false; }
	/** Chi si sposta di rado (il mondo): si toglie, si mette nel posto nuovo e si riaccende. */
	void PlaceStatic(const FVector& At);

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual int32 GetNumMaterials() const override { return FMath::Max(1, Parts.Num()); }
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	virtual void CollectPSOPrecacheData(const FPSOPrecacheParams& Base, FMaterialInterfacePSOPrecacheParamsList& Out) override;
	virtual class UBodySetup* GetBodySetup() override { return Body; }
	// i colpi (solo per i giganti: bCollision)
	virtual bool GetPhysicsTriMeshData(struct FTriMeshCollisionData* Data, bool bAll) override;
	virtual bool ContainsPhysicsTriMeshData(bool bAll) const override { return Solid.IsValid() && Solid->I.Num() >= 3; }
	virtual bool WantsNegXTriMesh() override { return false; }

	const TArray<FEyeMeshPartPtr>& GetParts() const { return Parts; }
	const FBox& GetLocalBox() const { return LocalBox; }

private:
	void Changed();
	void Cook();
	struct FSolid { TArray<FVector3f> V; TArray<int32> I; };
	TSharedPtr<FSolid> Solid;
	TArray<FEyeMeshPartPtr> Parts;
	FBox LocalBox = FBox(ForceInit);
	UPROPERTY(Transient) TObjectPtr<class UBodySetup> Body;
};
