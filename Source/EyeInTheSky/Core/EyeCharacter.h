// EYE IN THE SKY - corpo in prima persona.
// Lo usano sia il giocatore sia i nemici: l'Hacking Mentale funziona proprio
// perche' il giocatore puo' possedere qualunque corpo AEyeCharacter.
// L'input NON sta qui ma in AEyePlayerController (i poteri sono di Edward,
// non del corpo che sta usando).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EyeCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UStaticMesh;
class USkeletalMesh;
class UAnimInstance;
class UMaterialInstanceDynamic;
class AEyeProjectile;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEyeDiedSignature, AEyeCharacter*, Victim);

/** Armi a piedi. Quelle illegali si comprano al Discount Spaziale. */
UENUM(BlueprintType)
enum class EEyeWeapon : uint8
{
	Pistol,   // di serie
	Shotgun,  // "Spaccacattedrali": 8 pallettoni
	Smg       // "Eresia": raffica
};

UCLASS()
class EYEINTHESKY_API AEyeCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEyeCharacter();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye|Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	/** Corpo e testa segnaposto (forme base). Invisibili a chi li sta usando. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye|Body")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye|Body")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(EditAnywhere, Category = "Eye|Body")
	FLinearColor BodyColor = FLinearColor(0.02f, 0.02f, 0.02f);

	/**
	 * Modello animato del corpo (opzionale, vuoto in questa versione).
	 * Se il pacchetto non c'e' restano le forme base.
	 */
	UPROPERTY(EditAnywhere, Category = "Eye|Body")
	TSoftObjectPtr<USkeletalMesh> BodyModel;

	UPROPERTY(EditAnywhere, Category = "Eye|Body")
	TSoftClassPtr<UAnimInstance> BodyAnim;

	/** Pistola in mano al modello (si vede negli altri, non in prima persona). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye|Body")
	TObjectPtr<UStaticMeshComponent> GunMesh;

	bool HasBodyModel() const { return bHasModel; }

	/** true = dalla parte del giocatore (i nemici gli sparano). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Eye|Team")
	bool bPlayerTeam = true;

	// --- Arma (un colpo uccide, sempre) ---
	UPROPERTY(EditAnywhere, Category = "Eye|Weapon")
	TSubclassOf<AEyeProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, Category = "Eye|Weapon")
	float ProjectileSpeed = 9000.f;

	UPROPERTY(EditAnywhere, Category = "Eye|Weapon")
	float FireInterval = 0.12f;

	UPROPERTY(EditAnywhere, Category = "Eye|Weapon")
	FLinearColor TracerColor = FLinearColor(0.f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, Category = "Eye|Weapon")
	EEyeWeapon Weapon = EEyeWeapon::Pistol;

	/** Cambia arma e ne imposta la cadenza. */
	void SetWeapon(EEyeWeapon NewWeapon);

	/** Spara se l'arma e' pronta. Il tempo dell'arma rispetta il Fermo Tempo. */
	bool FireWeapon(const FRotator& AimRotation);

	FVector GetMuzzleLocation(const FRotator& AimRotation) const;

	/**
	 * Fendente di spada (stile Hotline Miami): uccide chi e' davanti a te
	 * e rimanda indietro i proiettili che taglia. Ritorna false se in ricarica.
	 */
	bool MeleeAttack(const FRotator& AimRotation);

	UPROPERTY(EditAnywhere, Category = "Eye|Weapon") float MeleeRange = 260.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Weapon") float MeleeAngle = 70.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Weapon") float MeleeCooldown = 0.45f;

	/** Armi viste in prima persona (solo da chi controlla questo corpo). */
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<USceneComponent> ViewModel;
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<USceneComponent> ViewGunPivot;
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<UStaticMeshComponent> ViewGun;
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<UStaticMeshComponent> ViewGunTrim;
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<UStaticMeshComponent> ViewGunGrip;
	UPROPERTY(VisibleAnywhere, Category = "Eye|Weapon") TObjectPtr<UStaticMeshComponent> ViewSword;

	/** Siringhe di Upronio: ognuna assorbe un colpo mortale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Eye|Body")
	int32 Shields = 0;

	/** Crediti che guadagna chi uccide questo corpo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Eye|Body")
	int32 Bounty = 0;

	/**
	 * One-hit kill: chiunque venga colpito muore (a meno di una siringa di Upronio).
	 * Killer = chi ha sparato; se e' guidato dal giocatore, riceve la taglia.
	 */
	void Die(const FVector& HitDirection, AActor* Killer = nullptr, bool bIgnoreShields = false);

	bool IsDead() const { return bDead; }

	/** Allarga per un attimo il campo visivo (feedback del teletrasporto). */
	void KickFOV(float ExtraFOV);

	UPROPERTY(BlueprintAssignable, Category = "Eye")
	FEyeDiedSignature OnDied;

protected:
	virtual void BeginPlay() override;

	void ApplyColor(const FLinearColor& Color);
	void UpdatePlanetGravity();
	bool bZeroG = false;
public:
	/** Nello spazio aperto (lontano da pianeti e basi) si fluttua: niente gravita', si spinge dove si guarda. */
	bool IsZeroG() const { return bZeroG; }
protected:
	void SpawnGibs(const FVector& Direction);
	void SetupBodyModel();
	void Ragdoll(const FVector& Direction);
	void UpdateViewModel(float DeltaSeconds);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterials;

	UPROPERTY()
	TObjectPtr<UStaticMesh> GibMesh;

	bool bDead = false;
	bool bHasModel = false;
	FVector RagdollGravity = FVector::ZeroVector;

	/** Tempo "locale" del corpo: si ferma quando il corpo e' congelato. */
	float LocalTime = 0.f;
	float LastFireTime = -100.f;
	float LastMeleeTime = -100.f;
	float GunKick = 0.f;
	float BobPhase = 0.f;

	float BaseFOV = 100.f;
	float FOVKick = 0.f;
};
