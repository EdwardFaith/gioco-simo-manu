#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CSShip.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UBoxComponent;
class ACSGameMode;

// Un cannone di bordata: si carica (a mano o dalla ciurma) e spara una volta.
// Le coordinate sono "del modello" (dentro Body, 1 unita' = 30 cm).
struct FCSCannon
{
	FVector Pivot = FVector::ZeroVector;    // perno della canna
	FVector Stand = FVector::ZeroVector;    // dove sta chi lo usa (sul ponte)
	float Side = 1.f;                       // +1 destra, -1 sinistra
	bool bLoaded = true;
	float AutoTimer = 0.f;
};

// Veliero solare: base comune per la nave del giocatore e per i pirati.
// Avanti = +X, destra = +Y. Le navi navigano su un "mare" piatto (Z ~ 0).
// Il modello e' costruito dentro Body e scalato di ShipScale: lo scafo e'
// lungo ~120 m, con ponte, stiva (sotto la botola) e cabina del capitano
// a poppa, tutti calpestabili.
UCLASS(Abstract)
class CORSARISTELLARI_API ACSShip : public APawn
{
	GENERATED_BODY()

public:
	static constexpr float ShipScale = 30.f;
	static constexpr float DeckHeight = 35.f;   // ponte principale (coordinate del modello)
	static constexpr float HoldFloor = 22.f;    // pavimento della stiva
	static constexpr float RailTop = 38.5f;     // parapetto

	// Punti speciali (coordinate del modello, a livello del pavimento).
	static const FVector HelmStand;     // dietro la ruota del timone
	static const FVector WardrobeSpot;  // armadio e rastrelliera nella cabina
	static const FVector ChestSpot;     // forziere nella stiva
	static const FVector StashSpot;     // palle di cannone nella stiva
	static const FVector AmmoSpot;      // cassa delle munizioni nella stiva
	static const FVector BoardSpot;     // dove si sale a bordo

	ACSShip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override { return CurrentVelocity; }

	void FireBow();
	// Spara tutti i cannoni carichi di un lato. Ritorna quanti hanno sparato.
	int32 FireBroadside(bool bRight);
	// Spara un singolo cannone nella direzione in cui punta la canna (se carico).
	bool FireCannon(int32 Index);
	// Punta la canna (direzione nel mondo); i limiti sono applicati qui.
	void AimCannon(int32 Index, const FVector& WorldDir);
	void ResetCannonAim(int32 Index);
	FVector CannonMuzzle(int32 Index) const;
	FVector CannonForward(int32 Index) const;
	int32 CountLoaded(bool bRight) const;
	void TakeCannonHit(float Amount);

	// Muove la nave: TurnInput in [-1,1], TargetSpeed in unita'/s.
	void Steer(float DeltaSeconds, float TurnInput, float TargetSpeed);

	// Nave agganciata durante un abbordaggio: ferma e senza dondolio.
	void SetGrappled(bool bInGrappled);

	// Punto del modello (coordinate di Body) in coordinate del mondo.
	FVector DeckPoint(const FVector& ModelLocal) const;
	FVector DeckDir(const FVector& ModelDir) const;
	float GetModelScale() const;
	// Mezza larghezza esterna dello scafo, nel mondo.
	float GetHalfBeam() const { return 65.f * GetModelScale(); }

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> ShipRoot;

	// Parte visiva (si inclina e ondeggia, la telecamera esterna no).
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Body;

	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> DeckColliders;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> CannonPivots;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CannonFuses;

	TArray<FCSCannon> Cannons;

	int32 Team = 0;                // 0 = giocatore, 1 = pirati
	float Health = 100.f;
	float MaxHealth = 100.f;
	float Speed = 0.f;
	float MaxSpeed = 30000.f;
	float TurnRate = 60.f;
	float Acceleration = 1.2f;
	float Radius = 6200.f;
	FVector Drift = FVector::ZeroVector;

	float BowCooldown = 0.f;
	float BroadsideCooldown = 0.f;
	float BowReload = 0.5f;
	float BroadsideReload = 2.f;   // tempo di ricarica automatica di un cannone
	float CannonDamage = 10.f;
	float HitCooldown = 0.f;
	float HitFlash = 0.f;
	bool bDead = false;
	bool bGrappled = false;

protected:
	virtual void Die();
	virtual void BuildExtras() {}
	// Ricarica automatica della ciurma: tempo per cannone e consumo delle palle.
	virtual float GetAutoReloadTime() const { return BroadsideReload; }
	virtual bool ConsumeCannonball() { return true; }

	ACSGameMode* GM() const;
	void BuildModel();
	void BuildCannon(int32 Index);
	void AddDeckBox(const FVector& Center, const FVector& Extent, const FRotator& Rot = FRotator::ZeroRotator);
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
	float WheelAngle = 0.f;

	UPROPERTY()
	TObjectPtr<USceneComponent> WheelPivot;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlumeMat;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plume;
};
