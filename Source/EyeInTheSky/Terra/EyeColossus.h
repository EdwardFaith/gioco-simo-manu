// EYE IN THE SKY - TERRA: i colossi all'orizzonte.
//
// Cose piu' grandi delle montagne camminano lontano, sempre lontano
// (cinque-tredici chilometri): alte da mezzo chilometro a piu' di uno. Non ti
// cercano. Sono la' come il tempo.
//  - IL PASTORE: una sagoma nera alta quattrocento metri, la testa a
//    margherita appena accesa.
//  - LA CITTA' CHE CAMMINA: palazzi con le finestre accese sopra quattro
//    gambe lunghissime.
//  - LA MADRE D'ORO: un ragno grande come una montagna.
//  - IL CORO: un celeste alto un chilometro e mezzo, l'aureola accesa, otto
//    occhi che guardano in giu', veli lunghi fino a terra.
// Ogni passo si sente in ritardo (il suono viaggia) e fa tremare un poco.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeColossus.generated.h"

class UStaticMeshComponent;

struct FEyeColossusLeg
{
	USceneComponent* Hip = nullptr;
	USceneComponent* Knee = nullptr;
	float Phase = 0.f;
	float Length = 0.f;     // lunghezza totale (per trovare il piede)
	bool bWasDown = true;
	float Side = 1.f;
};

struct FEyeColossus
{
	USceneComponent* Root = nullptr;
	USceneComponent* Body = nullptr;
	USceneComponent* HeadPivot = nullptr;
	TArray<FEyeColossusLeg> Legs;
	int32 Kind = 0;
	FVector Pos = FVector::ZeroVector;
	float Heading = 0.f;
	float Speed = 800.f;
	float StepRate = 0.08f;   // cicli al secondo
	float Phase = 0.f;
	float HipHeight = 0.f;
	float CallTimer = 30.f;
	float GroundZ = 0.f;
	float Scale = 1.f;
};

UCLASS()
class EYEINTHESKY_API AEyeColossi : public AActor
{
	GENERATED_BODY()

public:
	AEyeColossi();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	int32 Num() const { return Colossi.Num(); }
	/** Il punto da guardare (a meta' altezza). */
	FVector GetLookPoint(int32 i) const { return Colossi[i].Root->GetComponentLocation() + FVector(0, 0, Colossi[i].HipHeight * Colossi[i].Scale); }

	/** Sempre fra questi due raggi dal giocatore (uu). */
	static constexpr float MinDist = 700000.f;
	static constexpr float MaxDist = 1700000.f;

private:
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"), float Metal = 0.f);
	USceneComponent* Pivot(USceneComponent* Parent, const FVector& Loc);
	void BuildShepherd(FEyeColossus& C);
	void BuildWalkingCity(FEyeColossus& C);
	void BuildGoldMother(FEyeColossus& C);
	void BuildChoir(FEyeColossus& C);
	void Step(FEyeColossus& C, const FVector& Foot);

	TArray<FEyeColossus> Colossi;
	/** I colossi lontani di prima: spenti (FASE E, richiesta dell'utente). */
	static constexpr bool bOldColossi = false;
	float Time = 0.f;
};
