// EYE IN THE SKY - TERRA: la guerra sul mare.
//
// Quando sei vicino al mare (il bioma IL MARE DELLE CORAZZATE) due flotte si
// combattono sull'acqua: la Marina della Edward Industries (grigio azzurro,
// fasce gialle) contro la Flotta delle Ossa (ruggine e osso). Corazzate e
// cacciatorpediniere a blocchi, torrette che girano e sparano salve con la
// parabola vera, colonne d'acqua dove mancano, fiamme e fumo dove colpiscono;
// le navi colpite a morte si piegano e affondano. Qualche colpo vagante cade
// sulla costa: stai lontano dalla riva.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeSeaWar.generated.h"

class UStaticMeshComponent;

struct FEyeWarship
{
	USceneComponent* Root = nullptr;
	TArray<USceneComponent*> Turrets;
	TArray<USceneComponent*> Funnels;
	FVector Pos = FVector::ZeroVector;
	float Yaw = 0.f;
	float Speed = 400.f;
	float Size = 1.f;          // 1 cacciatorpediniere .. 1.6 corazzata
	int32 Side = 0;            // 0 Edward, 1 Ossa
	float HP = 100.f;
	float MaxHP = 100.f;
	float FireTimer = 3.f;
	int32 Target = INDEX_NONE;
	bool bSinking = false;
	float SinkTime = 0.f;
	float Respawn = 0.f;       // > 0: affondata, ne arriva un'altra fra un po'
	float SmokeTimer = 0.f;
	float Burning = 0.f;
	float Phase = 0.f;
};

struct FEyeNavalShell
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	int32 Side = 0;
	float Damage = 20.f;
	float Life = 12.f;
	UStaticMeshComponent* Mesh = nullptr;
};

UCLASS()
class EYEINTHESKY_API AEyeSeaWar : public AActor
{
	GENERATED_BODY()

public:
	AEyeSeaWar();
	static AEyeSeaWar* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaSeconds) override;

	bool IsActive() const { return bActive; }
	FVector GetSeaCenter() const { return SeaCenter; }
	int32 CountShips() const;
	/** Le prove: la flotta subito, attorno a questo punto di mare. */
	void DebugStartAt(const FVector& Sea);

private:
	bool FindSea(const FVector& Around, FVector& Out) const;
	bool IsDeep(const FVector& P, int32 Margin = 0) const;
	void Activate(const FVector& Center);
	void Deactivate();
	void SpawnShip(FEyeWarship& S, int32 Side, const FVector& Near);
	USceneComponent* BuildShip(FEyeWarship& S);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"), float Metal = 0.5f);
	void UpdateShips(float Dt, const FVector& PlayerPos);
	void UpdateShells(float Dt, const FVector& PlayerPos);
	void FireSalvo(FEyeWarship& S, const FVector& PlayerPos);
	void Splash(const FVector& At, float Size);

	TArray<FEyeWarship> Ships;
	TArray<FEyeNavalShell> Shells;
	TArray<UStaticMeshComponent*> ShellPool;
	FVector SeaCenter = FVector::ZeroVector;
	bool bActive = false;
	float CheckTimer = 0.f;
	float HornTimer = 20.f;
	float Time = 0.f;
};
