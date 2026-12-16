// EYE IN THE SKY - cielo stellato.
// Migliaia di stelle (istanze di sfere luminose) su una sfera enorme che
// segue la camera: sembrano infinitamente lontane.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeStarfield.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeStarfield : public AActor
{
	GENERATED_BODY()

public:
	AEyeStarfield();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Eye|Stars")
	int32 StarCount = 6000;

	UPROPERTY(EditAnywhere, Category = "Eye|Stars")
	float Distance = 1000000000.f;

	UPROPERTY(EditAnywhere, Category = "Eye|Stars")
	int32 Seed = 1984;

protected:
	TWeakObjectPtr<AActor> Sun;
	bool bStarsVisible = true;

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UInstancedStaticMeshComponent>> StarLayers;
};
