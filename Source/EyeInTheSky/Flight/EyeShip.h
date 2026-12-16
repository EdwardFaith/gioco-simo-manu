// EYE IN THE SKY - nave di Edward. Volo arcade a 6 gradi di liberta'.
// Comandi (gestiti dal PlayerController):
//   Mouse = beccheggio/imbardata, A/D = rollio, W/S = manetta,
//   Shift = postbruciatore, tasto sinistro = cannoni, F = atterra e scendi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "EyeShip.generated.h"

class UBoxComponent;
class UCameraComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeShip : public APawn
{
	GENERATED_BODY()

public:
	AEyeShip();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- Comandi ---
	void AddSteer(const FVector2D& MouseDelta);
	void SetFlightInput(float InThrottle, float InRoll);
	void SetBoost(bool bOn) { bBoost = bOn; }
	void Fire();

	/** Atterraggio automatico: appoggia la nave sulla superficie. */
	void LandAt(const FVector& GroundPoint, const FVector& Up);

	float GetSpeed() const { return Velocity.Size(); }
	float GetThrottle() const { return Throttle; }
	bool IsBoosting() const { return bBoost && Throttle > 0.f; }

	/** Ferma la nave (attracco). */
	void Halt() { Velocity = FVector::ZeroVector; Throttle = 0.f; bBoost = false; bPulse = false; }

	// --- Motore a impulso: velocita' interplanetaria (Spazio). Rallenta da solo
	// avvicinandosi a qualcosa e si spegne vicino a pianeti, stazioni, cattedrali o Cherubini. ---
	void TogglePulse();
	void StopPulse(const TCHAR* Reason = nullptr);
	bool IsPulsing() const { return bPulse; }
	/** Distanza dall'ostacolo piu' vicino (superficie di un pianeta, stazione, cattedrale, nemico). */
	float GetPulseClearance(bool* bOutInterdicted = nullptr) const;

	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float PulseSpeed = 2000000.f;
	/** Sotto questa distanza da un ostacolo l'impulso si spegne. */
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float PulseMinClearance = 300000.f;
	/** Cherubini entro questa distanza bloccano l'impulso (interdizione). */
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float InterdictionRange = 150000.f;

	virtual FVector GetVelocity() const override { return Velocity; }

	// --- Scafo: la nave regge qualche colpo (il corpo di Edward no) ---
	void TakeHit(const FVector& Direction, AActor* By);

	/** La nave esplode (scafo a zero, o debug). */
	void Explode(AActor* By);
	bool IsDestroyed() const { return bDestroyed; }
	int32 GetHullPoints() const { return HullPoints; }
	float GetTimeSinceHit() const { return LocalTime - LastHitTime; }

	// --- Visuale: prima persona (cabina) o esterna ---
	void ToggleView();
	bool IsFirstPerson() const { return bFirstPerson; }

	/** Debug: punta la nave in una direzione (autopilota dei test). */
	void DebugTurnTowards(const FVector& Direction, float DeltaSeconds);

	UPROPERTY(EditAnywhere, Category = "Eye|Hull") int32 MaxHullPoints = 5;
	/** Secondi senza essere colpiti prima che lo scafo si ripari. */
	UPROPERTY(EditAnywhere, Category = "Eye|Hull") float RepairDelay = 7.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Hull") float RepairInterval = 3.f;

	// --- Regolazioni ---
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float MaxSpeed = 30000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float BoostSpeed = 140000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float MouseTurn = 0.35f;
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float RollRate = 120.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float ThrottleRate = 0.8f;
	UPROPERTY(EditAnywhere, Category = "Eye|Flight") float Responsiveness = 1.4f;
	UPROPERTY(EditAnywhere, Category = "Eye|Weapon") float FireInterval = 0.09f;
	UPROPERTY(EditAnywhere, Category = "Eye|Weapon") float BulletSpeed = 60000.f;

protected:
	UStaticMeshComponent* AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale);

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UBoxComponent> Hull;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USpringArmComponent> CameraArm;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UCameraComponent> Camera;
	/** Camera in cabina (prima persona, la visuale di default). */
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UCameraComponent> CockpitCamera;
	/** Montanti e cruscotto: si vedono solo dalla cabina. */
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> CockpitFrame;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> CockpitNeon;
	/** Polvere spaziale attorno alla camera: fa sentire la velocita'. */
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UInstancedStaticMeshComponent> Dust;

	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> HullParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> TrimParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Cockpit;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> Flames;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UPointLightComponent>> EngineLights;

	FVector Velocity = FVector::ZeroVector;
	float Throttle = 0.f;
	float ThrottleInput = 0.f;
	float RollInput = 0.f;
	FVector2D PendingSteer = FVector2D::ZeroVector;
	bool bBoost = false;
	float LocalTime = 0.f;
	float LastFireTime = -100.f;
	bool bLeftGun = false;

	void ApplyView();
	void UpdateDust();

	static inline const FVector CockpitEye = FVector(215.f, 0.f, 82.f);
	static constexpr int32 DustCount = 260;
	static constexpr float DustRadius = 7000.f;

	bool bFirstPerson = true;
	bool bDestroyed = false;
	bool bPulse = false;
	int32 HullPoints = 5;
	float LastHitTime = -100.f;
	float LastRepairTime = 0.f;
	TArray<FVector> DustPoints;
};
