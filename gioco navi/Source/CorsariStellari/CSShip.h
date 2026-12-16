#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CSShip.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UBoxComponent;
class ACSGameMode;

// Veliero solare: base comune per la nave del giocatore e per i pirati.
// Avanti = +X, destra = +Y. Le navi navigano su un "mare" piatto (Z ~ 0).
// Il modello e' costruito in coordinate "piccole" dentro Body e poi scalato
// di ShipScale, cosi' il ponte e' abbastanza grande da camminarci sopra.
UCLASS(Abstract)
class CORSARISTELLARI_API ACSShip : public APawn
{
	GENERATED_BODY()

public:
	static constexpr float ShipScale = 3.f;
	static constexpr float DeckHeight = 35.f;   // altezza del ponte in coordinate del modello

	ACSShip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override { return CurrentVelocity; }

	void FireBow();
	void FireBroadside(bool bRight);
	void TakeCannonHit(float Amount);

	// Muove la nave: TurnInput in [-1,1], TargetSpeed in unita'/s.
	void Steer(float DeltaSeconds, float TurnInput, float TargetSpeed);

	// Nave agganciata durante un abbordaggio: ferma e senza dondolio.
	void SetGrappled(bool bInGrappled);

	// Punto del modello (coordinate di Body) in coordinate del mondo.
	FVector DeckPoint(const FVector& ModelLocal) const;
	float GetModelScale() const;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> ShipRoot;

	// Parte visiva (si inclina e ondeggia, la telecamera esterna no).
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Body;

	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> DeckColliders;

	int32 Team = 0;                // 0 = giocatore, 1 = pirati
	float Health = 100.f;
	float MaxHealth = 100.f;
	float Speed = 0.f;
	float MaxSpeed = 3200.f;
	float TurnRate = 75.f;
	float Acceleration = 1.4f;
	float Radius = 780.f;
	FVector Drift = FVector::ZeroVector;

	float BowCooldown = 0.f;
	float LeftCooldown = 0.f;
	float RightCooldown = 0.f;
	float BowReload = 0.45f;
	float BroadsideReload = 1.6f;
	float CannonDamage = 10.f;
	float HitCooldown = 0.f;
	float HitFlash = 0.f;
	bool bDead = false;
	bool bGrappled = false;

	float GetLeftReload() const { return FMath::Clamp(1.f - LeftCooldown / BroadsideReload, 0.f, 1.f); }
	float GetRightReload() const { return FMath::Clamp(1.f - RightCooldown / BroadsideReload, 0.f, 1.f); }

protected:
	virtual void Die();
	ACSGameMode* GM() const;
	void BuildModel();
	void AddDeckBox(const FVector& Center, const FVector& Extent);
	void SpawnBall(const FVector& Loc, const FVector& Dir);
	void ResolveObstacles();

	FLinearColor HullColor;
	FLinearColor SailColor;
	FLinearColor TrimColor;
	FLinearColor EngineColor;
	float SailGlow = 0.7f;

	FVector CurrentVelocity = FVector::ZeroVector;
	float Bank = 0.f;
	float BobTime = 0.f;
	float SparkTimer = 0.f;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlumeMat;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plume;
};
