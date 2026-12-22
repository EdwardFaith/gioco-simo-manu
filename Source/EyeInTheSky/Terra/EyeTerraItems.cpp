#include "Terra/EyeTerraItems.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWar.h"

namespace EyeItems
{
	using namespace EyeTerra;

	static const FItemInfo GItems[Num] = {
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		// (gli altri materiali: solo come misura nei prezzi scritti sotto, si vedono sempre come RISORSE)
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("RISORSE"),   FLinearColor(1.f, 0.72f, 0.25f),  0.f, 1 },
		{ TEXT("SIRINGHE"),  FLinearColor(0.4f, 0.8f, 1.f),     0.3f, 30 },
		{ TEXT("DENTI"),     FLinearColor(1.f, 0.9f, 0.6f),     0.f,  1 },
	};

	const FItemInfo& Info(int32 Item)
	{
		return GItems[FMath::Clamp(Item, 0, Num - 1)];
	}

	int32 GoodsValue(int32 Item)
	{
		switch (Item)
		{
		case Gold: return 4;
		case Circuits: return 3;
		case Crystals: return 5;
		default: return IsMaterial(Item) ? 1 : 0;
		}
	}

	/** Tutti i materiali di un elenco diventano una voce sola: RISORSE. */
	static void Collapse(TArray<FStack>& L)
	{
		int32 G = 0;
		for (int32 i = L.Num() - 1; i >= 0; --i) { if (IsMaterial(L[i].Item)) { G += L[i].Count * GoodsValue(L[i].Item); L.RemoveAt(i); } }
		if (G > 0) { L.Insert({ Scrap, G }, 0); }
	}

	// ------------------------------------------------------------------
	const FRecipe& Recipe(int32 R)
	{
		static TArray<FRecipe> G;
		if (G.Num() == 0)
		{
			G.SetNum(R_Num);
			auto Set = [](FRecipe& X, const TCHAR* N, const TCHAR* D, ERecipeKind K, TArray<FStack> C) { X.Name = N; X.Desc = D; X.Kind = K; X.Cost = MoveTemp(C); Collapse(X.Cost); };
			Set(G[R_PistolAmmo], TEXT("12 COLPI RIVOLTELLA"), TEXT("Bossoli rifatti a mano."), ERecipeKind::Ammo, { { Scrap, 2 }, { Powder, 1 } });
			Set(G[R_Shells], TEXT("8 CARTUCCE"), TEXT("Pallettoni di chiodi."), ERecipeKind::Ammo, { { Scrap, 2 }, { Powder, 2 } });
			Set(G[R_RifleAmmo], TEXT("30 COLPI MITRA"), TEXT("Un caricatore intero."), ERecipeKind::Ammo, { { Scrap, 3 }, { Powder, 2 } });
			Set(G[R_SniperAmmo], TEXT("5 COLPI DI PRECISIONE"), TEXT("Per il fucile lungo."), ERecipeKind::Ammo, { { Scrap, 2 }, { Powder, 2 }, { Gold, 1 } });
			Set(G[R_Grenade], TEXT("GRANATA"), TEXT("Una latta piena di chiodi."), ERecipeKind::Ammo, { { Scrap, 3 }, { Powder, 2 } });
			Set(G[R_Medkit], TEXT("SIRINGA"), TEXT("Spore bollite. +60 vita."), ERecipeKind::Supply, { { Spores, 4 } });
			Set(G[R_PowerEye], TEXT("POTERE: L'OCCHIO"), TEXT("Vedi i vivi attraverso i muri."), ERecipeKind::Power, { { Crystals, 3 }, { Circuits, 2 } });
			Set(G[R_PowerBlink], TEXT("POTERE: SALTO DI LUCE"), TEXT("Ti teletrasporti dove guardi."), ERecipeKind::Power, { { Crystals, 5 }, { Circuits, 3 } });
			Set(G[R_PowerStop], TEXT("POTERE: FERMO TEMPO"), TEXT("Il mondo rallenta, tu no."), ERecipeKind::Power, { { Crystals, 6 }, { Circuits, 4 }, { Gold, 2 } });
			Set(G[R_PowerHack], TEXT("POTERE: HACKING MENTALE"), TEXT("Chi guardi combatte per te."), ERecipeKind::Power, { { Crystals, 8 }, { Circuits, 6 }, { Gold, 4 } });
			Set(G[R_PowerLevel], TEXT("POTENZIA IL POTERE"), TEXT("Piu' lungo, si ricarica prima."), ERecipeKind::Power, { { Crystals, 4 }, { Gold, 3 } });
			Set(G[R_Backpack], TEXT("ZAINO PIU' GRANDE"), TEXT("Il ragno porta 60 kg in piu'."), ERecipeKind::Upgrade, { { Scrap, 20 }, { Wood, 10 } });
			Set(G[R_SpiderLaser], TEXT("LASER DEL RAGNO"), TEXT("Il ragno spara a chi ti spara."), ERecipeKind::Upgrade, { { Circuits, 6 }, { Scrap, 15 }, { Gold, 3 } });
			Set(G[R_Armor], TEXT("CORAZZA DI LAMIERA"), TEXT("Un quarto di danno in meno."), ERecipeKind::Upgrade, { { Scrap, 30 }, { Gold, 5 } });
			Set(G[R_Scanner], TEXT("SCANNER"), TEXT("Il ragno vede le casse lontane."), ERecipeKind::Upgrade, { { Circuits, 4 }, { Scrap, 8 } });
			Set(G[R_Torch], TEXT("TORCIA"), TEXT("Per la notte (tasto L)."), ERecipeKind::Upgrade, { { Circuits, 1 }, { Scrap, 3 } });
		}
		return G[FMath::Clamp(R, 0, (int32)R_Num - 1)];
	}

	const TCHAR* PowerName(int32 P)
	{
		switch (P)
		{
		case P_Eye: return TEXT("L'OCCHIO");
		case P_Blink: return TEXT("SALTO DI LUCE");
		case P_Stop: return TEXT("FERMO TEMPO");
		case P_Hack: return TEXT("HACKING MENTALE");
		case P_Bolt: return TEXT("FULMINE");
		case P_Fire: return TEXT("FIAMMA");
		case P_Push: return TEXT("TELECINESI");
		case P_Swarm: return TEXT("SCIAME");
		case P_Frost: return TEXT("GELO");
		case P_Vortex: return TEXT("VORTICE");
		case P_Shield: return TEXT("SCUDO");
		case P_Drain: return TEXT("SANGUISUGA");
		default: return TEXT("");
		}
	}

	const TCHAR* PowerDesc(int32 P)
	{
		switch (P)
		{
		case P_Eye: return TEXT("vedi i vivi attraverso i muri");
		case P_Blink: return TEXT("ti lanci dove guardi");
		case P_Stop: return TEXT("i nemici rallentano, tu no");
		case P_Hack: return TEXT("chi colpisci combatte per te");
		case P_Bolt: return TEXT("salta da un nemico all'altro, stordisce");
		case P_Fire: return TEXT("palla di fuoco che esplode");
		case P_Push: return TEXT("scagli via chi hai davanti");
		case P_Swarm: return TEXT("insetti che divorano i nemici");
		case P_Frost: return TEXT("un soffio di ghiaccio che li congela");
		case P_Vortex: return TEXT("un buco che li risucchia ed esplode");
		case P_Shield: return TEXT("una bolla che ferma quasi tutti i colpi");
		case P_Drain: return TEXT("succhi la vita di un nemico e la fai tua");
		default: return TEXT("");
		}
	}

	FLinearColor PowerColor(int32 P)
	{
		switch (P)
		{
		case P_Eye: return FLinearColor(1.f, 0.85f, 0.25f);
		case P_Blink: return FLinearColor(0.55f, 0.85f, 1.f);
		case P_Stop: return FLinearColor(0.75f, 0.55f, 1.f);
		case P_Hack: return FLinearColor(0.25f, 1.f, 0.45f);
		case P_Bolt: return FLinearColor(0.45f, 0.75f, 1.f);
		case P_Fire: return FLinearColor(1.f, 0.42f, 0.08f);
		case P_Push: return FLinearColor(0.9f, 0.9f, 1.f);
		case P_Swarm: return FLinearColor(0.75f, 1.f, 0.15f);
		case P_Frost: return FLinearColor(0.6f, 0.95f, 1.f);
		case P_Vortex: return FLinearColor(0.55f, 0.2f, 1.f);
		case P_Shield: return FLinearColor(0.3f, 0.6f, 1.f);
		case P_Drain: return FLinearColor(1.f, 0.1f, 0.25f);
		default: return FLinearColor::White;
		}
	}

	float PowerCost(int32 P)
	{
		static const float Cost[P_Num] = { 15.f, 12.f, 45.f, 40.f, 18.f, 20.f, 15.f, 25.f, 20.f, 35.f, 35.f, 25.f };
		return Cost[FMath::Clamp(P, 0, P_Num - 1)];
	}

	float PowerCooldown(int32 P, int32 Level)
	{
		static const float Base[P_Num] = { 14.f, 6.f, 30.f, 40.f, 5.f, 4.f, 6.f, 12.f, 8.f, 14.f, 24.f, 10.f };
		return Base[FMath::Clamp(P, 0, P_Num - 1)] * FMath::Pow(0.8f, (float)FMath::Max(0, Level - 1));
	}

	// ------------------------------------------------------------------
	const FBlueprint& Blueprint(int32 B)
	{
		static TArray<FBlueprint> G;
		if (G.Num() == 0)
		{
			G.SetNum(B_Num);
			auto Set = [](FBlueprint& X, const TCHAR* N, const TCHAR* D, uint8 Bl, TArray<FStack> C) { X.Name = N; X.Desc = D; X.Block = Bl; X.Cost = MoveTemp(C); Collapse(X.Cost); };
			Set(G[B_StoneBlock], TEXT("BLOCCO DI PIETRA"), TEXT("Muri che reggono."), Concrete, { { Stone, 1 } });
			Set(G[B_PlankBlock], TEXT("ASSE DI LEGNO"), TEXT("Pavimenti, tetti, scale."), Plank, { { Wood, 1 } });
			Set(G[B_MetalBlock], TEXT("LAMIERA"), TEXT("Dura da rompere."), ScrapWall, { { Scrap, 1 } });
			Set(G[B_LampBlock], TEXT("LAMPADA"), TEXT("Un blocco che fa luce."), Lamp, { { Circuits, 1 }, { Scrap, 1 } });
			Set(G[B_GlassBlock], TEXT("VETRO"), TEXT("Finestre."), GlassDark, { { Stone, 2 } });
			Set(G[B_Campfire], TEXT("FALO'"), TEXT("Scalda e cura [F]."), 0, { { Wood, 6 }, { Stone, 4 } });
			Set(G[B_Bed], TEXT("LETTO"), TEXT("Rinasci qui. Dormi fino all'alba [F]."), 0, { { Wood, 10 }, { Scrap, 4 } });
			Set(G[B_Chest], TEXT("CASSA DI MUNIZIONI"), TEXT("Riempie tutte le armi [F]."), 0, { { Wood, 8 } });
			Set(G[B_Turret], TEXT("TORRETTA"), TEXT("Spara a chi si avvicina."), 0, { { Scrap, 25 }, { Circuits, 4 }, { Powder, 5 } });
			Set(G[B_Shipyard], TEXT("CANTIERE DELLA NAVE"), TEXT("Qui costruirai la nave per andartene."), 0, { { Scrap, 40 }, { Stone, 30 }, { Wood, 20 } });
			Set(G[B_ConcreteBlock], TEXT("CEMENTO ARMATO"), TEXT("Muri da bunker: reggono le granate."), ConcreteDark, { { Stone, 2 } });
			Set(G[B_SteelPlate], TEXT("PIASTRA D'ACCIAIO"), TEXT("La cosa piu' dura che sai fare."), Hull, { { Scrap, 4 } });
			Set(G[B_Gate], TEXT("CANCELLO BLINDATO"), TEXT("Due pali e un'anta d'acciaio: [F] apri e chiudi."), 0, { { Scrap, 18 }, { Stone, 6 } });
			Set(G[B_Wire], TEXT("FILO SPINATO"), TEXT("Chi ci passa sanguina."), 0, { { Scrap, 6 }, { Wood, 2 } });
			Set(G[B_Searchlight], TEXT("FARO"), TEXT("Di notte spazza il buio e insegue chi arriva."), 0, { { Scrap, 8 }, { Circuits, 2 } });
			Set(G[B_HeavyTurret], TEXT("MITRAGLIERA PESANTE"), TEXT("Due canne, sacchi di sabbia, tira lontano."), 0, { { Scrap, 45 }, { Circuits, 8 }, { Powder, 10 }, { Gold, 2 } });
		}
		return G[FMath::Clamp(B, 0, (int32)B_Num - 1)];
	}

	// ------------------------------------------------------------------
	const TCHAR* ShipStageName(int32 S)
	{
		static const TCHAR* N[ShipStages] = { TEXT("LA CHIGLIA"), TEXT("LO SCAFO"), TEXT("GLI INTERNI"), TEXT("I MOTORI"), TEXT("IL NUCLEO CELESTE") };
		return N[FMath::Clamp(S, 0, ShipStages - 1)];
	}

	const TArray<FStack>& ShipStageCost(int32 S)
	{
		static TArray<TArray<FStack>> C;
		if (C.Num() == 0)
		{
			C.Add({ { Scrap, 60 }, { Stone, 40 } });
			C.Add({ { Scrap, 90 }, { Wood, 30 } });
			C.Add({ { Circuits, 14 }, { Wood, 25 }, { Scrap, 25 } });
			C.Add({ { Gold, 18 }, { Crystals, 6 }, { Scrap, 35 } });
			C.Add({ { Crystals, 20 } });
			for (TArray<FStack>& L : C) { Collapse(L); }
		}
		return C[FMath::Clamp(S, 0, ShipStages - 1)];
	}

	// ------------------------------------------------------------------
	void RollLoot(ELoot Table, uint32 Seed, TArray<FStack>& Out)
	{
		Out.Reset();
		uint32 S = Seed ? Seed : 1u;
		auto F = [&S]() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S & 0xFFFFFF) / 16777216.f; };
		auto Add = [&Out](int32 Item, int32 N) { if (N > 0) { Out.Add({ Item, N }); } };
		auto Rn = [&F](int32 A, int32 B) { return A + (int32)(F() * (B - A + 1) * 0.9999f); };
		switch (Table)
		{
		case ELoot::Bandit:
			Add(Powder, Rn(2, 6)); Add(Teeth, Rn(5, 25));
			if (F() < 0.5f) { Add(Scrap, Rn(3, 8)); }
			if (F() < 0.35f) { Add(Medkit, 1); }
			if (F() < 0.3f) { Add(Gold, Rn(1, 3)); }
			break;
		case ELoot::Military:
			Add(Powder, Rn(3, 7)); Add(Scrap, Rn(4, 10));
			if (F() < 0.5f) { Add(Circuits, Rn(1, 3)); }
			break;
		case ELoot::Celestial:
			Add(Crystals, Rn(2, 5)); Add(Gold, Rn(2, 6));
			break;
		case ELoot::Civil:
			Add(Wood, Rn(2, 6)); Add(Teeth, Rn(2, 8));
			if (F() < 0.5f) { Add(Spores, Rn(2, 5)); }
			break;
		case ELoot::Metro:
			Add(Circuits, Rn(1, 3)); Add(Scrap, Rn(2, 6)); Add(Teeth, Rn(4, 15));
			if (F() < 0.4f) { Add(Medkit, 1); }
			break;
		default: // la citta'
			if (F() < 0.6f) { Add(Scrap, Rn(2, 6)); }
			if (F() < 0.25f) { Add(Medkit, 1); }
			if (F() < 0.4f) { Add(Powder, Rn(1, 3)); }
			if (F() < 0.3f) { Add(Circuits, 1); }
			if (F() < 0.35f) { Add(Teeth, Rn(2, 10)); }
			if (Out.Num() == 0) { Add(Scrap, 2); }
			break;
		}
		Collapse(Out);   // il bottino va alla fazione
	}

	FString Describe(const TArray<FStack>& Stacks)
	{
		FString S;
		for (const FStack& X : Stacks)
		{
			if (!S.IsEmpty()) { S += TEXT("   "); }
			S += FString::Printf(TEXT("%d %s"), X.Count, Info(X.Item).Name);
		}
		return S;
	}

	// ------------------------------------------------------------------
	float FInventory::Weight() const
	{
		float W = 0.f;
		for (int32 i = 0; i < Num; ++i) { W += Count[i] * Info(i).Weight; }
		return W;
	}

	// LE RISORSE sono della fazione: qui si leggono, si spendono e ci si porta il bottino (senza guerra, le prove: quelle dello zaino)
	static AEyeSurvivor* WithWar(const FInventory& I) { AEyeSurvivor* P = I.Owner.Get(); return P && EyeConquest::IsRunning(P) ? P : nullptr; }

	int32 FInventory::Get(int32 Item) const
	{
		if (Item == Scrap) { if (const AEyeSurvivor* P = WithWar(*this)) { return EyeConquest::GoodsOf(P, P->GetFaction()); } }
		return (Item >= 0 && Item < Num) ? Count[Item] : 0;
	}

	int32 FInventory::Add(int32 Item, int32 N)
	{
		if (IsMaterial(Item) && N > 0)
		{
			const int32 G = N * GoodsValue(Item);
			if (AEyeSurvivor* P = WithWar(*this)) { AEyeWar::AddGoods(P, G); } else { Count[Scrap] += G; }
			return N;
		}
		if (Item < 0 || Item >= Num || N <= 0)
		{
			return 0;
		}
		const float W = Info(Item).Weight;
		int32 Fit = N;
		if (W > 0.f)
		{
			Fit = FMath::Clamp(FMath::FloorToInt((Capacity - Weight()) / W + 0.001f), 0, N);
		}
		Count[Item] += Fit;
		return Fit;
	}

	bool FInventory::Has(const TArray<FStack>& Cost) const
	{
		for (const FStack& S : Cost)
		{
			if (Get(S.Item) < S.Count) { return false; }
		}
		return true;
	}

	FString FInventory::Missing(const TArray<FStack>& Cost) const
	{
		FString S;
		int32 Others = 0;
		for (const FStack& X : Cost)
		{
			const int32 Lack = X.Count - Get(X.Item);
			if (Lack <= 0) { continue; }
			if (S.IsEmpty()) { S = FString::Printf(TEXT("%s %d %s"), Lack == 1 ? TEXT("MANCA") : TEXT("MANCANO"), Lack, Info(X.Item).Name); }
			else { ++Others; }
		}
		if (Others > 0) { S += TEXT(" +ALTRO"); }
		return S;
	}

	bool FInventory::Pay(const TArray<FStack>& Cost)
	{
		if (!Has(Cost))
		{
			return false;
		}
		for (const FStack& S : Cost) { Take(S.Item, S.Count); }
		return true;
	}

	bool FInventory::Take(int32 Item, int32 N)
	{
		if (N <= 0 || Get(Item) < N)
		{
			return false;
		}
		if (Item == Scrap) { if (AEyeSurvivor* P = WithWar(*this)) { AEyeWar::AddGoods(P, -N); return true; } }
		Count[Item] -= N;
		return true;
	}

	void FInventory::LoseHalf()
	{
		for (int32 i = 0; i < Num; ++i) { Count[i] -= Count[i] / 2; }
	}

	// ------------------------------------------------------------------
	const TCHAR* TraderTitle(uint8 K)
	{
		switch (K)
		{
		case 0: return TEXT("BANDITO CHE COMMERCIA");
		case 1: return TEXT("SOPRAVVISSUTO");
		case 2: return TEXT("ARMAIOLO");
		case 3: return TEXT("ELETTRICISTA");
		case 5: return TEXT("MERCANTE SPAZIALE");
		default: return TEXT("BOTTEGAIO");
		}
	}

	int32 SellPrice(int32 Item)
	{
		return FMath::Max(1, Info(Item).Price / 2);
	}

	void TraderOffers(uint8 K, TArray<FOffer>& Out, float Scale)
	{
		Out.Reset();
		auto It = [&Out](int32 Item, int32 N, int32 Price) { Out.Add({ Info(Item).Name, EOffer::Item, Item, N, Price }); };
		auto Sp = [&Out](const TCHAR* Name, EOffer Kind, int32 N, int32 Price) { Out.Add({ Name, Kind, 0, N, Price }); };
		switch (K)
		{
		case 0:   // banditi: armi e polvere, prezzi alti
			Sp(TEXT("12 COLPI RIVOLTELLA"), EOffer::PistolAmmo, 12, 14);
			Sp(TEXT("8 CARTUCCE"), EOffer::Shells, 8, 16);
			Sp(TEXT("30 COLPI MITRA"), EOffer::RifleAmmo, 30, 22);
			Sp(TEXT("2 GRANATE"), EOffer::Grenades, 2, 30);
			Sp(TEXT("FUCILE DI PRECISIONE"), EOffer::Sniper, 1, 260);
			break;
		case 1:   // sopravvissuti: medicine
			It(Medkit, 1, 30);
			break;
		case 2:   // l'armaiolo della metro
			Sp(TEXT("FUCILE DI PRECISIONE"), EOffer::Sniper, 1, 200);
			Sp(TEXT("5 COLPI DI PRECISIONE"), EOffer::SniperAmmo, 5, 20);
			Sp(TEXT("12 COLPI RIVOLTELLA"), EOffer::PistolAmmo, 12, 10);
			Sp(TEXT("8 CARTUCCE"), EOffer::Shells, 8, 12);
			Sp(TEXT("30 COLPI MITRA"), EOffer::RifleAmmo, 30, 16);
			Sp(TEXT("2 GRANATE"), EOffer::Grenades, 2, 22);
			Sp(TEXT("CORAZZA DI LAMIERA"), EOffer::Armor, 1, 150);
			break;
		case 3:   // l'elettricista
			It(Medkit, 1, 28);
			Sp(TEXT("30 COLPI MITRA"), EOffer::RifleAmmo, 30, 18);
			Sp(TEXT("5 COLPI DI PRECISIONE"), EOffer::SniperAmmo, 5, 22);
			Sp(TEXT("2 GRANATE"), EOffer::Grenades, 2, 24);
			break;
		case 5:   // (Claude di Simo) il mercante spaziale delle basi in orbita: ripara la nave-casa, pezzi per la nave
			Sp(TEXT("RIPARA LO SCAFO (+40)"), EOffer::ShipRepair, 40, 35);
			Sp(TEXT("SCAFO COME NUOVO (+100)"), EOffer::ShipRepair, 100, 75);
			Sp(TEXT("30 COLPI MITRA"), EOffer::RifleAmmo, 30, 16);
			Sp(TEXT("2 GRANATE"), EOffer::Grenades, 2, 22);
			break;
		default:  // il bottegaio
			It(Medkit, 1, 26);
			Sp(TEXT("12 COLPI RIVOLTELLA"), EOffer::PistolAmmo, 12, 12);
			Sp(TEXT("8 CARTUCCE"), EOffer::Shells, 8, 14);
			break;
		}
		if (Scale != 1.f)
		{
			for (FOffer& O : Out) { O.Price = FMath::Max(1, FMath::RoundToInt(O.Price * Scale)); }
		}
	}
}
