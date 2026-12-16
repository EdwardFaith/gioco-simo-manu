#pragma once

#include "CoreMinimal.h"

// Tipi di bottino che si trovano nelle stive delle navi pirata.
struct FCSLootType
{
	FString Name;
	int32 Value = 0;      // valore in dobloni per unita'
	FLinearColor Color = FLinearColor::White;
};

struct FCSHoldItem
{
	int32 Type = 0;
	int32 Count = 0;
};

// Inventario del capitano e stiva della Cometa Errante.
struct CORSARISTELLARI_API FCSInventory
{
	TArray<FCSHoldItem> Hold;
	int32 HoldCapacity = 30;   // unita' di carico
	int32 Medkits = 2;
	int32 Ammo = 30;
	int32 MaxAmmo = 60;
	int32 Crew = 3;            // pirati della tua ciurma che vengono all'arrembaggio
	int32 MaxCrew = 8;

	int32 HoldUsed() const;
	int32 HoldValue() const;
	// Ritorna quante unita' sono entrate davvero (la stiva puo' essere piena).
	int32 AddLoot(int32 Type, int32 Count);

	static const TArray<FCSLootType>& LootTypes();
};
