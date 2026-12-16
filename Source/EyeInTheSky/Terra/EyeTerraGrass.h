// EYE IN THE SKY - TERRA: i dettagli del suolo attorno a te.
//
// Ciuffi d'erba (verdi sul muschio, rossi sull'erba rossa, cenere-oliva sull'erba grigia),
// margherite e fiorellini, sassi sulle rocce e sulla sabbia. Tutti cubetti in un'unica
// InstancedStaticMesh (M_TerraParticle: colore per istanza), a celle di 5 m entro ~35 m:
// le celle nuove si riempiono poche per fotogramma, quelle lontane si svuotano.
// Ogni ciuffo ricorda il blocco su cui sta: se il blocco salta (esplosione, piccone) o ci
// costruisci sopra, sparisce.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeTerraGrass.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeTerraGrass : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraGrass();
	virtual void Tick(float DeltaSeconds) override;
	int32 GetInstanceCount() const { return Used; }

private:
	struct FSpot
	{
		FIntVector Voxel;            // il blocco sotto
		int32 Begin = 0, End = 0;    // le sue istanze: FCell::Slots[Begin..End)
	};
	struct FCell
	{
		TArray<FSpot> Spots;
		TArray<int32> Slots;         // tutte le istanze della cella
	};
	void Init();
	bool BuildCell(const FIntPoint& C, float FromZ);
	void FreeCell(FCell& Cell);
	int32 Alloc(const FTransform& Xf, const FLinearColor& Color, float Glow);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ISM;
	TMap<FIntPoint, FCell> Cells;
	TArray<int32> Free;
	int32 Used = 0;
	bool bInit = false;
	bool bDirty = false;
	int32 CheckCursor = 0;
	TArray<FIntPoint> CheckOrder;

	static constexpr int32 Capacity = 32000;
	static constexpr float CellSize = 500.f;
	static constexpr int32 RadiusCells = 7;
};
