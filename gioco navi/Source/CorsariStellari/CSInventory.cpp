#include "CSInventory.h"

const TArray<FCSLootType>& FCSInventory::LootTypes()
{
	static const TArray<FCSLootType> Types = {
		{ TEXT("Dobloni stellari"),     50,  FLinearColor(1.f, 0.8f, 0.3f) },
		{ TEXT("Cristalli di plasma"),  120, FLinearColor(0.4f, 0.9f, 1.f) },
		{ TEXT("Spezie di Vulcania"),   80,  FLinearColor(1.f, 0.45f, 0.2f) },
		{ TEXT("Sete di nebulosa"),     60,  FLinearColor(0.85f, 0.5f, 1.f) },
		{ TEXT("Rum di cometa"),        40,  FLinearColor(0.75f, 0.5f, 0.3f) },
		{ TEXT("Bussola antica"),       250, FLinearColor(0.9f, 0.9f, 0.6f) },
	};
	return Types;
}

int32 FCSInventory::HoldUsed() const
{
	int32 Used = 0;
	for (const FCSHoldItem& Item : Hold)
	{
		Used += Item.Count;
	}
	return Used;
}

int32 FCSInventory::HoldValue() const
{
	int32 Value = 0;
	for (const FCSHoldItem& Item : Hold)
	{
		if (LootTypes().IsValidIndex(Item.Type))
		{
			Value += LootTypes()[Item.Type].Value * Item.Count;
		}
	}
	return Value;
}

int32 FCSInventory::AddLoot(int32 Type, int32 Count)
{
	const int32 Added = FMath::Clamp(Count, 0, HoldCapacity - HoldUsed());
	if (Added <= 0)
	{
		return 0;
	}
	for (FCSHoldItem& Item : Hold)
	{
		if (Item.Type == Type)
		{
			Item.Count += Added;
			return Added;
		}
	}
	Hold.Add({ Type, Added });
	return Added;
}
