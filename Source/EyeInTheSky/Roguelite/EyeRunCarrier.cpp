#include "Roguelite/EyeRunCarrier.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

UEyeRunCarrier* UEyeRunCarrier::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UEyeRunCarrier>() : nullptr;
}
