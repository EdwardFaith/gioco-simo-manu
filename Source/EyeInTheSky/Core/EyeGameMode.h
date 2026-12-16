// EYE IN THE SKY - modalita' di gioco.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EyeGameMode.generated.h"

/** Stanze di combattimento: si nasce a piedi. */
UCLASS()
class EYEINTHESKY_API AEyeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEyeGameMode();

	/** true = i 3 poteri subito (stanze di prova). false = si comprano al Discount. */
	UPROPERTY(EditAnywhere, Category = "Eye")
	bool bStartWithAllPowers = true;
};

/** Universo aperto: si nasce in nave, in orbita. */
UCLASS()
class EYEINTHESKY_API AEyeUniverseGameMode : public AEyeGameMode
{
	GENERATED_BODY()

public:
	AEyeUniverseGameMode();
};
