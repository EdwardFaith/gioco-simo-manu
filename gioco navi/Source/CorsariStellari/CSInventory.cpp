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

const TArray<FCSMeleeType>& FCSInventory::MeleeTypes()
{
	static const TArray<FCSMeleeType> Types = {
		{ TEXT("Sciabola al plasma"),   45.f, 0.55f, 230.f, FLinearColor(0.3f, 0.85f, 1.f) },
		{ TEXT("Ascia del nostromo"),   80.f, 1.00f, 250.f, FLinearColor(1.f, 0.45f, 0.15f) },
		{ TEXT("Stocco di cometa"),     30.f, 0.30f, 270.f, FLinearColor(0.8f, 0.5f, 1.f) },
	};
	return Types;
}

const TArray<FCSRangedType>& FCSInventory::RangedTypes()
{
	static const TArray<FCSRangedType> Types = {
		{ TEXT("Pistola a plasma"),     34.f, 0.28f, 1, 0.f, true,  FLinearColor(0.3f, 0.85f, 1.f) },
		{ TEXT("Trombone stellare"),    16.f, 0.90f, 7, 7.f, false, FLinearColor(1.f, 0.6f, 0.2f) },
		{ TEXT("Moschetto a raggio"),   95.f, 1.20f, 1, 0.f, false, FLinearColor(0.5f, 1.f, 0.4f) },
	};
	return Types;
}

const TArray<FCSOutfitType>& FCSInventory::OutfitTypes()
{
	static const TArray<FCSOutfitType> Types = {
		{ TEXT("Giacca da capitano"),   0.00f, 1.00f, FLinearColor(0.08f, 0.12f, 0.35f), FLinearColor(0.9f, 0.65f, 0.2f) },
		{ TEXT("Cappotto corazzato"),   0.35f, 0.88f, FLinearColor(0.12f, 0.12f, 0.13f), FLinearColor(0.6f, 0.6f, 0.65f) },
		{ TEXT("Mantello di nebulosa"), 0.15f, 1.15f, FLinearColor(0.3f, 0.08f, 0.4f),   FLinearColor(0.8f, 0.5f, 1.f) },
		{ TEXT("Tenuta da corsaro"),    0.10f, 1.06f, FLinearColor(0.45f, 0.05f, 0.05f), FLinearColor(0.95f, 0.9f, 0.8f) },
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

FString FCSInventory::UnlockRandomGear(FRandomStream& Rng)
{
	struct FSlot { TArray<bool>* Owned; int32 Index; FString Name; };
	TArray<FSlot> Locked;
	for (int32 i = 0; i < OwnedMelee.Num(); ++i) if (!OwnedMelee[i]) Locked.Add({ &OwnedMelee, i, MeleeTypes()[i].Name });
	for (int32 i = 0; i < OwnedRanged.Num(); ++i) if (!OwnedRanged[i]) Locked.Add({ &OwnedRanged, i, RangedTypes()[i].Name });
	for (int32 i = 0; i < OwnedOutfit.Num(); ++i) if (!OwnedOutfit[i]) Locked.Add({ &OwnedOutfit, i, OutfitTypes()[i].Name });
	if (Locked.Num() == 0)
	{
		return FString();
	}
	const FSlot& Pick = Locked[Rng.RandRange(0, Locked.Num() - 1)];
	(*Pick.Owned)[Pick.Index] = true;
	return Pick.Name;
}
