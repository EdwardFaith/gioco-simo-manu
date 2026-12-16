#include "Core/EyeGameMode.h"
#include "Core/EyeCharacter.h"
#include "Core/EyeHUD.h"
#include "Core/EyePlayerController.h"
#include "Flight/EyeShip.h"

AEyeGameMode::AEyeGameMode()
{
	DefaultPawnClass = AEyeCharacter::StaticClass();
	PlayerControllerClass = AEyePlayerController::StaticClass();
	HUDClass = AEyeHUD::StaticClass();
}

AEyeUniverseGameMode::AEyeUniverseGameMode()
{
	DefaultPawnClass = AEyeShip::StaticClass();
	bStartWithAllPowers = false;
}
