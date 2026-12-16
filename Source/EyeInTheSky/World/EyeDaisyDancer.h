// EYE IN THE SKY - narrazione ambientale.
// I dissidenti puniti da Edward White: sagome completamente nere con la testa
// a margherita, costrette a ballare a tempo di musica per sempre.
// Non e' una meccanica: e' scenografia. Si congelano col Fermo Tempo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeDaisyDancer.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeDaisyDancer : public AActor
{
	GENERATED_BODY()

public:
	AEyeDaisyDancer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Battiti al minuto della musica a cui sono condannati. */
	UPROPERTY(EditAnywhere, Category = "Eye|Dancer")
	float BPM = 124.f;

	void SetPhase(float InPhase) { Phase = InPhase; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> DancePivot;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> HeadPivot;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> FlowerCenter;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> Petals;

	float Time = 0.f;
	float Phase = 0.f;
};
