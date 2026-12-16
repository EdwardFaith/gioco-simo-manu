// EYE IN THE SKY - il Discount Spaziale di Edward-Industries.
// Stazione orbitale squallida: neon che tremolano, insegne con offerte
// truffaldine, un anello che gira cigolando. Avvicinati in nave e premi F.
// Ogni visita ha un'offerta speciale diversa.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeDiscountStation.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;

UCLASS()
class EYEINTHESKY_API AEyeDiscountStation : public AActor
{
	GENERATED_BODY()

public:
	AEyeDiscountStation();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Distanza entro cui la nave puo' attraccare. */
	UPROPERTY(EditAnywhere, Category = "Eye|Shop")
	float DockRange = 7000.f;

	/** Stazione abbastanza vicina per attraccare, se c'e'. */
	static AEyeDiscountStation* FindDockable(const UWorld* World, const FVector& Location);

	/** Nuova offerta speciale e nuova frase del commesso (a ogni attracco). */
	void RollDeal();

	int32 GetDealItem() const { return DealItem; }
	int32 GetDealPercent() const { return DealPercent; }
	const FString& GetClerkLine() const { return ClerkLine; }

protected:
	UStaticMeshComponent* AddPart(const TCHAR* Name, USceneComponent* Parent, const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale);
	UTextRenderComponent* AddSign(const TCHAR* Name, const FString& Text, const FVector& Loc, float Size, const FColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> RingPivot;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> LogoPivot;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> HullParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> NeonParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UTextRenderComponent>> Signs;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UPointLightComponent>> Lights;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> EyeWhite;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> EyeIris;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> EyePupil;

	int32 DealItem = 0;
	int32 DealPercent = 30;
	FString ClerkLine;
	float FlickerTimer = 0.f;
	TArray<FColor> SignColors;
};
