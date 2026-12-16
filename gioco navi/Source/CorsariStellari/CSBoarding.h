#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "CSBoarding.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class ACSGameMode;

// Applica danno a un combattente a piedi (capitano o pirata).
void CSApplyMeleeOrShot(AActor* Target, float Amount, const FVector& FromDir);

// Il capitano in prima persona durante l'arrembaggio.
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

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	float Health = 100.f;
	float MaxHealth = 100.f;
	int32 Weapon = 0;            // 0 = sciabola, 1 = pistola
	float HitFlash = 0.f;
	bool bDead = false;
	FVector SafeSpot = FVector::ZeroVector;

private:
	ACSGameMode* GM() const;
	void SwingSword();
	void ShootPistol();
	void SelectWeapon(int32 Index);

	UPROPERTY()
	TObjectPtr<USceneComponent> SwordPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> GunPivot;

	float AttackCooldown = 0.f;
	float SwingTime = -1.f;
	float Recoil = 0.f;
};

// Pirata a piedi: nemico (Team 1) o della tua ciurma (Team 0).
UCLASS()
class CORSARISTELLARI_API ACSCrewman : public ACharacter
{
	GENERATED_BODY()

public:
	ACSCrewman();
	virtual void Tick(float DeltaSeconds) override;

	void Setup(int32 InTeam, bool bInGunner, bool bInTough);
	void TakeHit(float Amount, const FVector& FromDir);

	int32 Team = 1;
	bool bGunner = false;
	bool bTough = false;
	float Health = 60.f;
	float MaxHealth = 60.f;
	bool bDead = false;
	float DeckZ = 0.f;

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

// Raggio luminoso istantaneo (colpo della pistola del capitano).
UCLASS()
class CORSARISTELLARI_API ACSBeam : public AActor
{
	GENERATED_BODY()

public:
	ACSBeam();
	virtual void Tick(float DeltaSeconds) override;
	static void Spawn(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width);

private:
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Mat;

	float Age = 0.f;
	float Glow = 6.f;
};
