// EYE IN THE SKY - TERRA: le cose che si raccolgono, si fabbricano, si costruiscono.
//
// Solo DATI (nessun UObject): le risorse dello zaino, cosa lascia ogni blocco
// rotto, cosa c'e' nelle casse, le ricette che il ragno rosso sa fabbricare,
// i poteri, i progetti da costruire (blocchi, falo', letto, torretta, il
// cantiere della nave) e le tappe della nave. Prezzi in DENTI (la moneta del
// pianeta: denti d'oro, raccolti dai morti).
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeItems
{
	enum EItem : uint8
	{
		Scrap,      // (Claude di Manu) LE RISORSE DI GUERRA della fazione: tutti i materiali valgono in queste (FInventory)
		Wood,       // legno
		Stone,      // pietra
		Gold,       // oro
		Circuits,   // circuiti
		Powder,     // polvere da sparo
		Spores,     // spore (funghi: medicine)
		Crystals,   // cristalli celesti (poteri, nucleo della nave)
		Medkit,     // siringhe
		Teeth,      // denti d'oro: la moneta
		Num
	};

	struct FItemInfo
	{
		const TCHAR* Name;
		FLinearColor Color;
		float Weight;     // kg nello zaino del ragno
		int32 Price;      // denti (vendere rende la meta')
	};

	EYEINTHESKY_API const FItemInfo& Info(int32 Item);
	/** (Claude di Manu) I materiali di una volta (rottami, legno, cristalli...) non si raccolgono piu' a mano: ogni prezzo e ogni
	 *  bottino e' in RISORSE DI GUERRA, il mucchio comune della fazione (Terra/EyeRisiko.cpp). Quante ne vale uno. */
	inline bool IsMaterial(int32 Item) { return Item >= 0 && Item <= Crystals; }
	EYEINTHESKY_API int32 GoodsValue(int32 Item);

	/** Una quantita' di una cosa. */
	struct FStack
	{
		int32 Item;
		int32 Count;
	};

	// ------------------------------------------------------------------
	// Ricette del ragno (Tab)
	// ------------------------------------------------------------------
	enum class ERecipeKind : uint8 { Ammo, Supply, Power, Upgrade };

	enum ERecipe : uint8
	{
		R_PistolAmmo, R_Shells, R_RifleAmmo, R_SniperAmmo, R_Grenade, R_Medkit,
		R_PowerEye, R_PowerBlink, R_PowerStop, R_PowerHack, R_PowerLevel,
		R_Backpack, R_SpiderLaser, R_Armor, R_Scanner, R_Torch,
		R_Num
	};

	struct FRecipe
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		ERecipeKind Kind;
		TArray<FStack> Cost;
	};

	EYEINTHESKY_API const FRecipe& Recipe(int32 R);

	// ------------------------------------------------------------------
	// Poteri (Q usa, T cambia): li costruisce il ragno coi cristalli
	// ------------------------------------------------------------------
	enum EPower : uint8 { P_Eye, P_Blink, P_Stop, P_Hack, P_Bolt, P_Fire, P_Push, P_Swarm, P_Frost, P_Vortex, P_Shield, P_Drain, P_Num };
	/** Il colore del potere (la mano, la ruota, la scia). */
	EYEINTHESKY_API FLinearColor PowerColor(int32 P);
	/** Cosa fa, in una riga (ruota dei poteri). */
	EYEINTHESKY_API const TCHAR* PowerDesc(int32 P);
	EYEINTHESKY_API const TCHAR* PowerName(int32 P);
	EYEINTHESKY_API float PowerCooldown(int32 P, int32 Level);
	/** ENERGIA (come l'EVE): quanto della barra unica consuma il potere. */
	EYEINTHESKY_API float PowerCost(int32 P);

	// ------------------------------------------------------------------
	// Progetti da costruire (B)
	// ------------------------------------------------------------------
	enum EBlueprint : uint8
	{
		B_StoneBlock, B_PlankBlock, B_MetalBlock, B_LampBlock, B_GlassBlock,
		B_Campfire, B_Bed, B_Chest, B_Turret, B_Shipyard,
		// --- fortificare la base ---
		B_ConcreteBlock, B_SteelPlate, B_Gate, B_Wire, B_Searchlight, B_HeavyTurret,
		B_Num
	};

	struct FBlueprint
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		uint8 Block;        // 0 = oggetto, non blocco
		TArray<FStack> Cost;
	};

	EYEINTHESKY_API const FBlueprint& Blueprint(int32 B);

	// ------------------------------------------------------------------
	// La nave: si costruisce al cantiere, a tappe
	// ------------------------------------------------------------------
	constexpr int32 ShipStages = 5;
	/** Con chiglia, scafo, interni e motori la nave-casa vola sul pianeta; per lo spazio serve anche il nucleo celeste. */
	constexpr int32 ShipFlyStage = 4;
	EYEINTHESKY_API const TCHAR* ShipStageName(int32 S);
	EYEINTHESKY_API const TArray<FStack>& ShipStageCost(int32 S);

	// ------------------------------------------------------------------
	// Le casse
	// ------------------------------------------------------------------
	enum class ELoot : uint8 { City, Bandit, Military, Celestial, Civil, Metro };
	EYEINTHESKY_API void RollLoot(ELoot Table, uint32 Seed, TArray<FStack>& Out);

	/** "3 ROTTAMI, 2 LEGNO" */
	EYEINTHESKY_API FString Describe(const TArray<FStack>& Stacks);

	// ------------------------------------------------------------------
	// Lo zaino (lo porta il ragno rosso)
	// ------------------------------------------------------------------
	struct EYEINTHESKY_API FInventory
	{
		int32 Count[Num] = {};
		float Capacity = 80.f;   // kg

		/** Di chi e' lo zaino: le risorse sono quelle della sua fazione. */
		TWeakObjectPtr<AEyeSurvivor> Owner;
		int32 Get(int32 Item) const;
		float Weight() const;
		/** Aggiunge quanto ci sta: ritorna quanti ne ha presi. */
		int32 Add(int32 Item, int32 N);
		bool Has(const TArray<FStack>& Cost) const;
		/** (Claude di Simo) cosa manca, detto chiaro: "MANCANO 3 ROTTAMI" (o "" se c'e' tutto). */
		FString Missing(const TArray<FStack>& Cost) const;
		bool Pay(const TArray<FStack>& Cost);
		bool Take(int32 Item, int32 N);
		/** Alla morte: perdi meta' di tutto (i denti restano a meta'). */
		void LoseHalf();
	};

	// ------------------------------------------------------------------
	// I mercanti
	// ------------------------------------------------------------------
	enum class EOffer : uint8 { Item, Sniper, Grenades, PistolAmmo, Shells, RifleAmmo, SniperAmmo, Armor, Blueprint, ShipRepair };
	struct FOffer
	{
		const TCHAR* Name;
		EOffer Kind;
		int32 Item;     // per Item: la cosa
		int32 Count;
		int32 Price;    // denti
	};
	/** 0 banditi, 1 sopravvissuti, 2 armaiolo, 3 elettricista, 4 bottegaio, 5 mercante spaziale (le basi in orbita). Scale: i prezzi del pianeta */
	EYEINTHESKY_API void TraderOffers(uint8 TraderKind, TArray<FOffer>& Out, float Scale = 1.f);
	EYEINTHESKY_API const TCHAR* TraderTitle(uint8 TraderKind);
	/** Quanto ti danno per una cosa (la meta' del prezzo, almeno 1). */
	EYEINTHESKY_API int32 SellPrice(int32 Item);
}
