#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "CSBoarding.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class ACSGameMode;
class ACSShip;
class ACSPlayerShip;

// Applica danno a un combattente a piedi (capitano o pirata).
void CSApplyMeleeOrShot(AActor* Target, float Amount, const FVector& FromDir);

// Cose con cui il capitano puo' interagire (tasto F) sulla sua nave.
enum class ECSUse : uint8
{
	None,
	Helm,
	Cannon,
	Stash,
	Ammo,
	Chest,
	Wardrobe
};

// Il capitano a piedi, in prima persona: cammina sulla Cometa (ponte, stiva,
// cabina), carica e spara i cannoni a mano, e combatte negli arrembaggi.
UCLASS()
class CORSARISTELLARI_API ACSBoarder : public ACharacter
{
	GENERATED_BODY()

public:
	ACSBoarder();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void TakeHit(float Amount);
	FString WeaponName() const;
	// Ricostruisce armi e maniche secondo l'equipaggiamento scelto.
	void RebuildGear();
	void PlaceCaptain(const FVector& FeetLocation, float Yaw);
	void ManCannon(int32 Index);
	void LeaveCannon();
	// Testo dell'azione disponibile (per l'HUD); vuoto se non c'e' niente.
	FString GetPrompt() const;
	ECSUse FindUse(int32& OutIndex) const;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	float Health = 100.f;
	float MaxHealth = 100.f;
	int32 Weapon = 0;            // 0 = arma bianca, 1 = arma da fuoco
	float HitFlash = 0.f;
	bool bDead = false;
	bool bCarryBall = false;     // palla di cannone in mano
	int32 MannedCannon = -1;     // cannone che si sta usando

private:
	ACSGameMode* GM() const;
	ACSPlayerShip* Ship() const;
	void Attack();
	void SwingMelee();
	void ShootRanged();
	void SelectWeapon(int32 Index);
	void UpdateGearVisibility();
	void HandleEquipMenu(class APlayerController* PC);
	void TickCannon(class APlayerController* PC, float DeltaSeconds);
	void Use(ECSUse What, int32 Index);
	void LoadCannon(int32 Index);

	UPROPERTY()
	TObjectPtr<USceneComponent> SwordPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> GunPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> BallPivot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> GearParts;

	float AttackCooldown = 0.f;
	float SwingTime = -1.f;
	float SwingLength = 0.32f;
	float Recoil = 0.f;
	float MuzzleX = 36.f;
	float UseLock = 0.f;
};

// Pirata a piedi: nemico (Team 1) o della tua ciurma (Team 0).
// La ciurma sta ai cannoni della Cometa e ti segue negli arrembaggi.
UCLASS()
class CORSARISTELLARI_API ACSCrewman : public ACharacter
{
	GENERATED_BODY()

public:
	ACSCrewman();
	virtual void Tick(float DeltaSeconds) override;

	void Setup(int32 InTeam, bool bInGunner, bool bInTough);
	void TakeHit(float Amount, const FVector& FromDir);
	void PlaceAt(const FVector& FeetLocation, float Yaw);

	int32 Team = 1;
	bool bGunner = false;
	bool bTough = false;
	bool bBoarding = false;      // sta combattendo su una nave nemica
	float Health = 60.f;
	float MaxHealth = 60.f;
	bool bDead = false;
	float DeckZ = 0.f;

	// Posto a bordo della Cometa (solo per la tua ciurma).
	TWeakObjectPtr<ACSShip> HomeShip;
	FVector HomeLocal = FVector::ZeroVector;
	float HomeYaw = 0.f;

private:
	ACSGameMode* GM() const;
	AActor* FindTarget() const;
	void Die();

	UPROPERTY()
	TObjectPtr<USceneComponent> WeaponPivot;

	float AttackCooldown = 1.f;
	float SwingTime = -1.f;
	float StrafeDir = 1.f;
	float StrafeTimer = 0.f;
};

// Colpo di pistola al plasma sparato dai pirati (lento: si puo' schivare).
UCLASS()
class CORSARISTELLARI_API ACSBolt : public AActor
{
	GENERATED_BODY()

public:
	ACSBolt();
	virtual void Tick(float DeltaSeconds) override;
	void Init(int32 InTeam, const FVector& InVelocity, float InDamage, const FLinearColor& Color);

private:
	int32 Team = 1;
	FVector Velocity = FVector::ZeroVector;
	float Damage = 8.f;
	float Life = 2.5f;
	FLinearColor BoltColor = FLinearColor::Red;
	bool bReady = false;
};

// Raggio luminoso istantaneo (colpo dell'arma del capitano, rampini).
UCLASS()
class CORSARISTELLARI_API ACSBeam : public AActor
{
	GENERATED_BODY()

public:
	ACSBeam();
	virtual void Tick(float DeltaSeconds) override;
	static void Spawn(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float Life = 0.12f);

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Mat;

	float Age = 0.f;
	float Life = 0.12f;
	float Glow = 6.f;
};
