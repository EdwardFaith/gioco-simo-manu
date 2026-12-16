// EYE IN THE SKY - "Cherubino": caccia della flotta di Dio.
// Un occhio dorato con quattro ali bianche e un'aureola al neon.
// Muore con un colpo solo (come tutto in questo gioco), ma e' veloce,
// spara a raffiche e mira dove sarai, non dove sei.
//
// IA (tutta nel Tick, niente AIController):
//   ATTACCO  -> punta il punto di intercetto della nave di Edward e spara
//              quando ce l'ha nel mirino da almeno ReactionTime secondi.
//   DISIMPEGNO -> se passa troppo vicino vira via per qualche secondo,
//              poi torna all'attacco (le classiche "passate" dei duelli).
//   PATTUGLIA -> se Edward e' a piedi o al Discount (zona neutrale)
//              gira attorno al punto di partenza.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "EyeEnemyFighter.generated.h"

class USphereComponent;
class USceneComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AEyeShip;

UCLASS()
class EYEINTHESKY_API AEyeEnemyFighter : public APawn
{
	GENERATED_BODY()

public:
	AEyeEnemyFighter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual FVector GetVelocity() const override { return Velocity; }

	/** Abbattuto. Killer = chi ha sparato (riceve la taglia), nullptr se si e' schiantato. */
	void Die(AActor* Killer);
	bool IsDead() const { return bDead; }

	/** Punto attorno a cui pattuglia quando non ha un bersaglio. */
	void SetHome(const FVector& InHome) { Home = InHome; }

	/** Parte gia' lanciato in avanti (es. dall'hangar della cattedrale). */
	void LaunchForward(float Speed) { Velocity = GetActorForwardVector() * Speed; }

	/** Fa comparire una squadriglia a V (con un lampo di "salto") rivolta verso LookAt. */
	static TArray<AEyeEnemyFighter*> SpawnSquad(UWorld* World, const FVector& Center, const FVector& LookAt, int32 Count, float InitialSpeed);

	/** Quanti Cherubini sono vivi nel mondo. */
	static int32 CountAlive(const UWorld* World);

	// --- Regolazioni ---
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float MaxSpeed = 24000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float TurnRate = 80.f;        // gradi/s
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float BreakOffDistance = 4000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float FireRange = 35000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float FireCone = 6.f;         // gradi
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float ReactionTime = 0.3f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") int32 BurstShots = 4;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float ShotInterval = 0.16f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float BurstCooldown = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") float BulletSpeed = 42000.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Fighter") int32 Bounty = 30;

protected:
	enum class EMode : uint8 { Attack, BreakOff, Patrol };

	UStaticMeshComponent* AddPart(const TCHAR* Name, const TCHAR* Shape, USceneComponent* Parent, const FVector& Loc, const FRotator& Rot, const FVector& Scale);
	AEyeShip* FindTarget() const;
	void Steer(const FVector& DesiredDir, float DeltaSeconds);
	void UpdateWeapons(AEyeShip* Target, const FVector& AimPoint, float DeltaSeconds);
	void FireShot();

	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USphereComponent> Collision;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<USceneComponent> Halo;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<USceneComponent>> WingPivots;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> Wings;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> GoldParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TArray<TObjectPtr<UStaticMeshComponent>> NeonParts;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Pupil;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UStaticMeshComponent> Flame;
	UPROPERTY(VisibleAnywhere, Category = "Eye") TObjectPtr<UPointLightComponent> EngineLight;

	TArray<FRotator> WingBaseRot;

	EMode Mode = EMode::Patrol;
	float ModeTime = 0.f;
	FVector BreakDir = FVector::ForwardVector;
	FVector Velocity = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;
	float LocalTime = 0.f;
	float Phase = 0.f;
	float OnTargetTime = 0.f;
	float NextShotTime = 0.f;
	int32 ShotsLeft = 0;
	bool bLeftGun = false;
	bool bDead = false;
};
