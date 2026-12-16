// EYE IN THE SKY - controller del giocatore (Edward).
// Gestisce input e poteri e comanda qualunque cosa stia possedendo:
// il suo corpo, un nemico (Hacking Mentale) o la nave.
// Gestisce anche la visuale con gravita' sferica sui pianeti.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EyePlayerController.generated.h"

class AEyeCharacter;
class AEyeShip;
class AEyeDiscountStation;
class AEyeCathedralShip;
class UEyeRunComponent;
class UEyePowersComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class EYEINTHESKY_API AEyePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyePlayerController();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye")
	TObjectPtr<UEyePowersComponent> Powers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Eye")
	TObjectPtr<UEyeRunComponent> Run;

	/** Stazione a cui sei attraccato (menu dello shop aperto), se c'e'. */
	AEyeDiscountStation* GetShopStation() const { return ShopStation.Get(); }

	/** Debug (console): EyeCredits 500 */
	UFUNCTION(Exec)
	void EyeCredits(int32 Amount);

	/** Debug (console): porta la nave al Discount Spaziale e apre lo shop. */
	UFUNCTION(Exec)
	void EyeShop();

	/** Il corpo originale di Edward. Se muore lui, la run finisce. */
	AEyeCharacter* GetPlayerBody() const { return PlayerBody.Get(); }

	bool IsPlayerDead() const { return bPlayerDead; }

	/** La nave e' esplosa con te dentro: la run finisce. */
	void HandleShipDestroyed();

	/** Debug (console): EyeDogfight 1 = 3 Cherubini davanti e autopilota che combatte; 0 = senza autopilota. */
	UFUNCTION(Exec)
	void EyeDogfight(int32 Autopilot);

	/** Debug: scatta una serie di screenshot (cabina, esterno, negozio, pianeta) in Saved/Screenshots/Eye e chiude il gioco. */
	UFUNCTION(Exec)
	void EyeScreens();

	/** Messaggio temporaneo al centro dello schermo. */
	void ShowMessage(const FString& Text, float Seconds = 2.5f);
	const FString& GetMessage() const { return Message; }
	float GetMessageTimeLeft() const { return MessageTimeLeft; }

	/** Debug (console: EyeLand): porta la nave sul pianeta piu' vicino e scende. */
	UFUNCTION(Exec)
	void EyeLand();

	/** La nave piu' vicina al corpo entro la distanza per salire, se c'e'. */
	AEyeShip* FindBoardableShip() const;

	// --- Abbordaggio delle cattedrali (Universo <-> Ospedale) ---

	/** In nave: la cattedrale che puoi abbordare con F, se c'e'. */
	AEyeCathedralShip* FindBoardableCathedral() const;
	/** Sei dentro una cattedrale abbordata. */
	bool IsBoarding() const { return bBoarding; }
	/** Tutti i nemici del piano sono morti. */
	bool IsFloorCleared() const { return bCleared; }
	/** Distanza dall'ingresso (da cui si torna alla nave); < 0 se non noto. */
	float GetExitDistance() const;

	/** Debug: EyeBoard 1 = porta la nave alla cattedrale piu' vicina e abborda; con 1 il giro si gioca da solo (test). */
	UFUNCTION(Exec)
	void EyeBoard(int32 AutoLoop);

	/** Debug: giro dei pianeti giganti (orbita, volo basso, atterraggio, villaggio, impulso verso Parvax) con foto e statistiche. */
	UFUNCTION(Exec)
	void EyePlanetTest();

	/** Debug: uccide tutti i nemici del piano. */
	UFUNCTION(Exec)
	void EyeClear();

	/** Debug: torna all'ingresso e riparte con la nave. */
	UFUNCTION(Exec)
	void EyeExit();

	/** Entro questa distanza dall'ingresso F riporta alla nave. */
	UPROPERTY(EditAnywhere, Category = "Eye|Boarding")
	float ExitRadius = 400.f;

	UPROPERTY(EditAnywhere, Category = "Eye|Boarding")
	int32 ClearReward = 100;

	UPROPERTY(EditAnywhere, Category = "Eye|Input")
	float LookSensitivity = 1.f;

	UPROPERTY(EditAnywhere, Category = "Eye")
	float RestartDelay = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Eye|Ship")
	float BoardDistance = 1200.f;

	/** Sotto questa quota (uu) si puo' scendere dalla nave. */
	UPROPERTY(EditAnywhere, Category = "Eye|Ship")
	float MaxLandingAltitude = 8000.f;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void UpdateRotation(float DeltaTime) override;

	void BuildInput();

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void JumpPressed();
	void JumpReleased();
	void TimeStopPressed();
	void MindHackPressed();
	void TeleportPressed();
	void TeleportReleased();
	void InteractPressed();
	void NumberPressed(int32 Index);
	void OpenShop(AEyeDiscountStation* Station);
	void CloseShop();
	void RestartPressed();

	void EnterShip(AEyeShip* Ship);
	void BoardCathedral(AEyeCathedralShip* Cathedral);
	void ReturnToShip();
	void UpdateBoarding(float DeltaSeconds);
	void ScheduleDebug(float Delay, TFunction<void()> Action);
	void ExitShip(AEyeShip* Ship);

	UFUNCTION()
	void HandleBodyDied(AEyeCharacter* Victim);

	void RestartRun();

	TWeakObjectPtr<AEyeCharacter> PlayerBody;
	TWeakObjectPtr<AEyeDiscountStation> ShopStation;
	bool bPlayerDead = false;
	bool bFireHeld = false;
	FTimerHandle RestartTimer;
	FVector LastFrameGravity = FVector::ZeroVector;

	FString Message;
	float MessageTimeLeft = 0.f;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> FireAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> TimeStopAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MindHackAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> TeleportAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> RestartAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ViewAction;

	bool bBoarding = false;
	bool bCleared = false;
	bool bPendingShipReturn = false;
	bool bAutoClearScheduled = false;
	FTransform ShipReturnTransform;

	bool bDebugAutopilot = false;
	float DebugLogUntil = 0.f;
	float DebugNextLog = 0.f;
	void UpdateDebugDogfight(float DeltaSeconds);
	UPROPERTY(Transient) TArray<TObjectPtr<UInputAction>> NumberActions;
};
