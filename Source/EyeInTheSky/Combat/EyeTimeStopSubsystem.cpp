#include "Combat/EyeTimeStopSubsystem.h"
#include "Combat/EyeProjectile.h"

#include "AIController.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

void UEyeTimeStopSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	SpawnHandle = InWorld.AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(this, &UEyeTimeStopSubsystem::HandleActorSpawned));
}

void UEyeTimeStopSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandle);
	}
	Super::Deinitialize();
}

bool UEyeTimeStopSubsystem::ShouldFreeze(const AActor* Actor)
{
	return Actor && (Actor->IsA<APawn>() || Actor->IsA<AAIController>() || Actor->IsA<AEyeProjectile>()
		|| Actor->ActorHasTag(TEXT("EyeFreezable")));
}

void UEyeTimeStopSubsystem::Freeze(AActor* Actor)
{
	if (!ShouldFreeze(Actor) || Actor == ExemptActor.Get())
	{
		return;
	}
	Actor->CustomTimeDilation = 0.f;
	Frozen.Add(Actor);
}

void UEyeTimeStopSubsystem::UnfreezeAll()
{
	for (const TWeakObjectPtr<AActor>& Weak : Frozen)
	{
		if (AActor* Actor = Weak.Get())
		{
			Actor->CustomTimeDilation = 1.f;
		}
	}
	Frozen.Reset();
}

void UEyeTimeStopSubsystem::SetTimeStopped(bool bStop, AActor* Exempt)
{
	UnfreezeAll();
	bStopped = bStop;
	ExemptActor = Exempt;

	if (bStopped)
	{
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			Freeze(*It);
		}
	}
}

void UEyeTimeStopSubsystem::HandleActorSpawned(AActor* Actor)
{
	if (bStopped)
	{
		Freeze(Actor);
	}
}
