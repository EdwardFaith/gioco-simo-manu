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

// Armi da mischia.
struct FCSMeleeType
{
	FString Name;
	float Damage = 45.f;
	float Cooldown = 0.55f;
	float Reach = 230.f;
	FLinearColor Glow = FLinearColor::White;
};

// Armi da fuoco.
struct FCSRangedType
{
	FString Name;
	float Damage = 34.f;
	float Cooldown = 0.28f;
	int32 Pellets = 1;         // >1 = rosa di colpi (trombone)
	float Spread = 0.f;        // gradi
	bool bAuto = true;         // si puo' tenere premuto
	FLinearColor Glow = FLinearColor::White;
};

// Vestiario del capitano.
struct FCSOutfitType
{
	FString Name;
	float Armor = 0.f;         // frazione di danno assorbita
	float SpeedMult = 1.f;
	FLinearColor Main = FLinearColor::White;
	FLinearColor Trim = FLinearColor::White;
};

// Inventario del capitano, equipaggiamento e stiva della Cometa Errante.
struct CORSARISTELLARI_API FCSInventory
{
	TArray<FCSHoldItem> Hold;
	int32 HoldCapacity = 30;   // unita' di carico
	int32 Medkits = 2;
	int32 Ammo = 30;
	int32 MaxAmmo = 60;
	int32 Cannonballs = 24;    // palle per caricare i cannoni
	int32 MaxCannonballs = 60;
	int32 Crew = 3;            // pirati della tua ciurma
	int32 MaxCrew = 8;

	// Equipaggiamento: cosa possiedi e cosa indossi.
	TArray<bool> OwnedMelee = { true, true, false };
	TArray<bool> OwnedRanged = { true, false, false };
	TArray<bool> OwnedOutfit = { true, false, false, true };
	int32 Melee = 0;
	int32 Ranged = 0;
	int32 Outfit = 0;

	int32 HoldUsed() const;
	int32 HoldValue() const;
	// Ritorna quante unita' sono entrate davvero (la stiva puo' essere piena).
	int32 AddLoot(int32 Type, int32 Count);
	// Sblocca un pezzo di equipaggiamento a caso non ancora posseduto. Ritorna il nome o "".
	FString UnlockRandomGear(FRandomStream& Rng);

	const FCSMeleeType& GetMelee() const { return MeleeTypes()[Melee]; }
	const FCSRangedType& GetRanged() const { return RangedTypes()[Ranged]; }
	const FCSOutfitType& GetOutfit() const { return OutfitTypes()[Outfit]; }

	static const TArray<FCSLootType>& LootTypes();
	static const TArray<FCSMeleeType>& MeleeTypes();
	static const TArray<FCSRangedType>& RangedTypes();
	static const TArray<FCSOutfitType>& OutfitTypes();
};
