// EYE IN THE SKY - cio' che sopravvive al permadeath.
// La run si perde, ma il ciclo di Edward avanza: centomila anni di guerre
// contro Dio, ricominciando ogni volta. Qui si conta da quanto.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EyeMetaSave.generated.h"

UCLASS()
class EYEINTHESKY_API UEyeMetaSave : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* SlotName = TEXT("EyeMeta");

	/** Il ciclo da cui parte il conteggio: la guerra dura da centomila anni. */
	static constexpr int32 FirstCycle = 100000;

	UPROPERTY() int32 Cycle = FirstCycle;
	UPROPERTY() int32 BestCredits = 0;
	UPROPERTY() int32 TotalKills = 0;
};
