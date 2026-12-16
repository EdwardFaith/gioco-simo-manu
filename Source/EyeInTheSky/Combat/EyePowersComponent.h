// EYE IN THE SKY - i 3 poteri di Edward.
// Vive sul PlayerController: i poteri restano tuoi anche quando cambi corpo.
//
//  [Q]           Fermo Tempo     - congela nemici e proiettili per qualche secondo
//  [E]           Hacking Mentale - prendi il corpo del nemico che stai guardando;
//                                  allo scadere (o premendo E) la sua testa esplode
//                                  e torni nel tuo corpo
//  [Shift / RMB] Teletrasporto   - scatto istantaneo dove guardi
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EyePowersComponent.generated.h"

class AEyeCharacter;
class APlayerController;

UENUM(BlueprintType)
enum class EEyePower : uint8
{
	TimeStop,
	MindHack,
	Teleport
};

UCLASS(ClassGroup = (Eye), meta = (BlueprintSpawnableComponent))
class EYEINTHESKY_API UEyePowersComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEyePowersComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void TryTimeStop();
	void TryMindHack();
	void TryTeleport();

	/** I poteri si comprano al Discount Spaziale: finche' non li hai, non funzionano. */
	bool IsUnlocked(EEyePower Power) const { return bUnlocked[(int32)Power]; }
	void SetUnlocked(EEyePower Power, bool bValue) { bUnlocked[(int32)Power] = bValue; }
	void SetAllUnlocked(bool bValue) { for (bool& B : bUnlocked) { B = bValue; } }

	/** Chiude tutto (usato alla morte). */
	void ForceEndAll();

	/** 1 = pronto, 0 = appena usato. */
	float GetReadyFraction(EEyePower Power) const;
	bool IsActive(EEyePower Power) const;
	float GetActiveRemaining(EEyePower Power) const;

	// --- Regolazioni ---
	UPROPERTY(EditAnywhere, Category = "Eye|TimeStop") float TimeStopDuration = 4.f;
	UPROPERTY(EditAnywhere, Category = "Eye|TimeStop") float TimeStopCooldown = 10.f;

	UPROPERTY(EditAnywhere, Category = "Eye|MindHack") float HackDuration = 7.f;
	UPROPERTY(EditAnywhere, Category = "Eye|MindHack") float HackCooldown = 12.f;
	UPROPERTY(EditAnywhere, Category = "Eye|MindHack") float HackRange = 4000.f;
	/** Quanto puoi sbagliare la mira e prendere comunque il nemico. */
	UPROPERTY(EditAnywhere, Category = "Eye|MindHack") float HackAimToleranceDegrees = 10.f;

	UPROPERTY(EditAnywhere, Category = "Eye|Teleport") float TeleportRange = 1400.f;
	UPROPERTY(EditAnywhere, Category = "Eye|Teleport") float TeleportCooldown = 1.5f;

private:
	APlayerController* GetPC() const;
	void EndTimeStop();
	void EndMindHack(bool bKillHost);
	void RefreshTimeStopExempt();
	AEyeCharacter* FindHackTarget() const;

	UFUNCTION()
	void HandleHostDied(AEyeCharacter* Victim);

	// Fermo Tempo
	bool bTimeStopActive = false;
	float TimeStopRemaining = 0.f;
	float TimeStopCooldownLeft = 0.f;

	// Hacking Mentale
	bool bHacking = false;
	float HackRemaining = 0.f;
	float HackCooldownLeft = 0.f;
	TWeakObjectPtr<AEyeCharacter> OriginalBody;
	TWeakObjectPtr<AEyeCharacter> HackedHost;
	FRotator SavedControlRotation;

	// Teletrasporto
	float TeleportCooldownLeft = 0.f;

	bool bUnlocked[3] = { true, true, true };
};
