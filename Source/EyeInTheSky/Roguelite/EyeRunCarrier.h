// EYE IN THE SKY - porta la run da un livello all'altro.
// I livelli (Universo, Ospedale...) si caricano con OpenLevel, che distrugge
// PlayerController e componenti. Questo sottosistema vive nel GameInstance e
// sopravvive: prima di cambiare livello la run ci si salva dentro, dopo si ripristina.
// La morte lo svuota (permadeath: il ciclo ricomincia nell'Universo).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EyeRunCarrier.generated.h"

USTRUCT()
struct FEyeRunState
{
	GENERATED_BODY()

	/** true = c'e' una run in corso da riprendere. */
	UPROPERTY() bool bActive = false;

	UPROPERTY() int32 Credits = 0;
	UPROPERTY() int32 Cycle = 0;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() int32 Syringes = 0;
	UPROPERTY() int32 Weapon = 0;
	UPROPERTY() TArray<bool> OwnedWeapons;
	UPROPERTY() TArray<bool> Powers;

	/** Dove riprendere la nave tornando nell'Universo. */
	UPROPERTY() bool bHasShipReturn = false;
	UPROPERTY() FTransform ShipTransform;

	/** Cattedrale che stai abbordando ("" = nessuna). */
	UPROPERTY() FString BoardedCathedral;

	/** Cattedrali gia' ripulite in questa run: spente, non lanciano piu' Cherubini. */
	UPROPERTY() TArray<FString> PurifiedCathedrals;

	/** Debug: nel livello abbordato ripulisci ed esci da solo (test automatico del giro). */
	UPROPERTY() bool bDebugAutoLoop = false;
};

UCLASS()
class EYEINTHESKY_API UEyeRunCarrier : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	FEyeRunState State;

	/** Permadeath: dimentica tutto. */
	void Reset() { State = FEyeRunState(); }

	static UEyeRunCarrier* Get(const UObject* WorldContext);

	/** Mappe del giro. */
	static constexpr const TCHAR* UniverseMap = TEXT("/Game/Maps/Universe");
	static constexpr const TCHAR* BoardingMap = TEXT("/Game/Maps/Ospedale");
};
