// EYE IN THE SKY - TERRA: i luoghi del pianeta (generatore, funzioni pure).
//
//  - AVAMPOSTO DEI BANDITI: un recinto di lamiere, due torrette, baracche, una
//    bancarella. Commerciano, se non spari per primo.
//  - COVO DEI BANDITI: doppio muro, quattro torri, un bunker pieno di casse.
//    Teste sulle picche al cancello. Ostili.
//  - AVAMPOSTO DEI SOPRAVVISSUTI: palizzata di tronchi, capanne, un orto di
//    funghi, un pozzo d'acqua pulita, lanterne.
//  - BASE CELESTE: una piazza di marmo, otto colonne, una torre bianca cava che
//    sale fino al tetto del mondo (e oltre: il resto lo mette EyeTerraPlaces).
//    Dentro, il nucleo di cristallo.
//  - METRO: una scala che scende sotto l'incrocio, una sala piastrellata, i
//    binari, le bancarelle dei mercanti.
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraStamp.h"
#include "Terra/EyeUnderground.h"
#include "Misc/ScopeRWLock.h"
#include "Misc/Optional.h"
#include <atomic>

namespace EyeTerra
{
	const TCHAR* PlaceName(EPlace P)
	{
		switch (P)
		{
		case EPlace::BanditOutpost: return TEXT("AVAMPOSTO DEI BANDITI");
		case EPlace::BanditFort: return TEXT("COVO DEI BANDITI");
		case EPlace::CivilOutpost: return TEXT("AVAMPOSTO DEI SOPRAVVISSUTI");
		case EPlace::CelestialBase: return TEXT("BASE CELESTE");
		case EPlace::Metro: return TEXT("STAZIONE DELLA METRO");
		case EPlace::Bunker: return TEXT("BASE DI FAZIONE");
		case EPlace::Skyscraper: return TEXT("GRATTACIELO NELLA RADURA");
		case EPlace::Monolith: return TEXT("IL MONOLITO");
		case EPlace::Front: return TEXT("FRONTE DI TRINCEA");
		case EPlace::WarBase: return TEXT("BASE DA CONQUISTARE");
		case EPlace::MoonBase: return TEXT("BASE DELLA LUNA");
		case EPlace::Prize: return TEXT("OBIETTIVO DEL PIANETA");
		default: return TEXT("");
		}
	}

	static uint64 PlaceId(EPlace T, const FIntPoint& C)
	{
		return ((uint64)T << 56) ^ ((uint64)(uint32)C.X << 26) ^ (uint64)(uint32)C.Y;
	}

	bool FGenerator::PlaceOk(int32 X, int32 Y, int32 Radius, int32& OutGround) const
	{
		const FColumnSample C = Sample(X, Y);
		if (C.CityWeight > 0.02f || C.MountainMask > 0.35f || C.Height <= WaterLevel + 3 || C.Height > 110)
		{
			return false;
		}
		int32 Sum = C.Height, N = 1;
		for (int32 i = 0; i < 6; ++i)
		{
			const float A = i * PI / 3.f;
			const FColumnSample S = Sample(X + FMath::RoundToInt(FMath::Cos(A) * Radius), Y + FMath::RoundToInt(FMath::Sin(A) * Radius));
			if (S.CityWeight > 0.02f || S.Height <= WaterLevel + 2 || FMath::Abs(S.Height - C.Height) > 18)
			{
				return false;
			}
			Sum += S.Height;
			++N;
		}
		OutGround = FMath::Max(WaterLevel + 4, Sum / N);
		return true;
	}

	// Cache condivisa fra i thread (ogni colonna chiede le celle vicine)
	static FRWLock GPlaceLock;
	static TMap<uint64, TOptional<FPlace>> GPlaceCache;

	template <typename F>
	static bool Cached(uint64 Key, FPlace& Out, F&& Compute)
	{
		{
			FReadScopeLock R(GPlaceLock);
			if (const TOptional<FPlace>* Hit = GPlaceCache.Find(Key))
			{
				if (Hit->IsSet()) { Out = Hit->GetValue(); return true; }
				return false;
			}
		}
		FPlace P;
		const bool bOk = Compute(P);
		{
			FWriteScopeLock W(GPlaceLock);
			GPlaceCache.Add(Key, bOk ? TOptional<FPlace>(P) : TOptional<FPlace>());
		}
		if (bOk) { Out = P; }
		return bOk;
	}

	bool FGenerator::PlaceInCell(int32 CellX, int32 CellY, FPlace& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 32) ^ (uint64)(uint32)CellY ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0x1ull * 0x9E3779B97F4A7C15ull);   // il tipo sparso su tutti i bit: prima le chiavi dei tipi diversi si scambiavano
		return Cached(Key, Out, [this, CellX, CellY](FPlace& P)
		{
			const uint32 H = Hash(CellX, CellY, Seed ^ 0x9147u);
			// due luoghi sicuri vicino a dove nasci: banditi a sud, sopravvissuti a sud-est
			const bool bHomeBandit = (CellX == 0 && CellY == -3);
			const bool bHomeCivil = (CellX == 2 && CellY == -2);
			if (!bHomeBandit && !bHomeCivil && Hash01(H) > 0.5f)
			{
				return false;
			}
			const int32 X = CellX * PlaceCell + 50 + (int32)(Hash01(H * 3u) * (PlaceCell - 100));
			const int32 Y = CellY * PlaceCell + 50 + (int32)(Hash01(H * 5u) * (PlaceCell - 100));
			const FColumnSample S = Sample(X, Y);
			EPlace T;
			const float R = Hash01(H * 7u);
			if (bHomeBandit) { T = EPlace::BanditOutpost; }
			else if (bHomeCivil) { T = EPlace::CivilOutpost; }
			else if (S.Biome == EBiome::EyeForest || S.Biome == EBiome::Fungal || S.Biome == EBiome::FleshSwamp)
			{
				T = (R < 0.5f) ? EPlace::CivilOutpost : (R < 0.8f ? EPlace::BanditOutpost : EPlace::BanditFort);
			}
			else
			{
				T = (R < 0.42f) ? EPlace::BanditOutpost : (R < 0.75f ? EPlace::BanditFort : EPlace::CivilOutpost);
			}
			const int32 Radius = (T == EPlace::BanditFort) ? 30 : (T == EPlace::CivilOutpost ? 22 : 20);
			int32 Ground = 0;
			if (!PlaceOk(X, Y, Radius + 6, Ground))
			{
				return false;
			}
			P.Type = T;
			P.Center = FIntPoint(X, Y);
			P.Ground = Ground;
			P.Radius = Radius;
			P.Seed = H;
			P.Id = PlaceId(T, P.Center);
			return true;
		});
	}

	bool FGenerator::CelestialInCell(int32 CellX, int32 CellY, FPlace& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 32) ^ (uint64)(uint32)CellY ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0x2ull * 0x9E3779B97F4A7C15ull);   // il tipo sparso su tutti i bit: prima le chiavi dei tipi diversi si scambiavano
		return Cached(Key, Out, [this, CellX, CellY](FPlace& P)
		{
			if (CellX == 0 && CellY == 0) { return false; }
			const uint32 H = Hash(CellX, CellY, Seed ^ 0xCE1Eu);
			// la prima e' sempre la': a nord-est, una torre che si vede dall'inizio
			const bool bFirst = (CellX == 1 && CellY == 0);
			if (!bFirst && Hash01(H) > 0.3f)
			{
				return false;
			}
			const int32 Radius = 44;
			for (int32 Try = 0; Try < 4; ++Try)
			{
				const uint32 H2 = H * (Try + 3u) + 11u;
				const int32 X = CellX * CelestialCell + 200 + (int32)(Hash01(H2 * 3u) * (CelestialCell - 400));
				const int32 Y = CellY * CelestialCell + 200 + (int32)(Hash01(H2 * 5u) * (CelestialCell - 400));
				int32 Ground = 0;
				if (PlaceOk(X, Y, Radius + 8, Ground))
				{
					P.Type = EPlace::CelestialBase;
					P.Center = FIntPoint(X, Y);
					P.Ground = Ground;
					P.Radius = Radius;
					P.Seed = H2;
					P.Id = PlaceId(P.Type, P.Center);
					return true;
				}
			}
			return false;
		});
	}

	bool FGenerator::WonderInCell(int32 CellX, int32 CellY, FPlace& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 32) ^ (uint64)(uint32)CellY ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0x3ull * 0x9E3779B97F4A7C15ull);   // il tipo sparso su tutti i bit: prima le chiavi dei tipi diversi si scambiavano
		return Cached(Key, Out, [this, CellX, CellY](FPlace& P)
		{
			const uint32 H = Hash(CellX, CellY, Seed ^ 0x5C7Au);
			const float R0 = Hash01(H);
			if (R0 > 0.82f) { return false; }
			const bool bTower = R0 < 0.58f;
			const int32 Radius = bTower ? 34 : 30;
			TArray<FPlace> Homes;
			FactionBases(Homes);
			for (int32 Try = 0; Try < 4; ++Try)
			{
				const uint32 H2 = H * (Try * 7u + 3u) + 101u;
				const int32 X = CellX * WonderCell + 70 + (int32)(Hash01(H2 * 3u) * (WonderCell - 140));
				const int32 Y = CellY * WonderCell + 70 + (int32)(Hash01(H2 * 5u) * (WonderCell - 140));
				int32 Ground = 0;
				if (!PlaceOk(X, Y, Radius + 6, Ground)) { continue; }
				// non sopra casa (la zona sicura resta vuota) e non addosso agli altri luoghi
				bool bNearHome = false;
				for (const FPlace& Home : Homes) { bNearHome |= FVector2f(Home.Center.X - X, Home.Center.Y - Y).Size() < Home.Radius + Radius + 150.f; }
				if (bNearHome) { continue; }
				bool bClear = true;
				for (int32 cy = FloorDiv(Y, PlaceCell) - 1; cy <= FloorDiv(Y, PlaceCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, PlaceCell) - 1; cx <= FloorDiv(X, PlaceCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (PlaceInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 30.f) { bClear = false; }
				}
				{
					FPlace O;
					if (CelestialInCell(FloorDiv(X, CelestialCell), FloorDiv(Y, CelestialCell), O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 40.f) { bClear = false; }
				}
				if (!bClear) { continue; }
				P.Type = bTower ? EPlace::Skyscraper : EPlace::Monolith;
				P.Center = FIntPoint(X, Y);
				P.Ground = Ground;
				P.Radius = Radius;
				P.Seed = H2;
				// il grattacielo: quanti voxel di altezza (piani da 8), sotto il tetto del mondo
				P.Floor = bTower ? FMath::Min(8 * (8 + (int32)(Hash01(H2 * 11u) * 11.f)), ((WorldHeight - 14 - Ground) / 8) * 8) : 0;
				if (bTower && P.Floor < 40) { continue; }
				P.Id = PlaceId(P.Type, P.Center);
				return true;
			}
			return false;
		});
	}

	bool FGenerator::FrontInCell(int32 CellX, int32 CellY, FPlace& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 32) ^ (uint64)(uint32)CellY ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0x7ull * 0x9E3779B97F4A7C15ull);   // il tipo sparso su tutti i bit: prima le chiavi dei tipi diversi si scambiavano
		return Cached(Key, Out, [this, CellX, CellY](FPlace& P)
		{
			const uint32 H = Hash(CellX, CellY, Seed ^ 0xF707u);
			if (Hash01(H) > 0.55f) { return false; }
			const int32 Radius = 84;
			TArray<FPlace> Homes;
			FactionBases(Homes);
			for (int32 Try = 0; Try < 5; ++Try)
			{
				const uint32 H2 = H * (Try * 11u + 5u) + 977u;
				const int32 X = CellX * FrontCell + 110 + (int32)(Hash01(H2 * 3u) * (FrontCell - 220));
				const int32 Y = CellY * FrontCell + 110 + (int32)(Hash01(H2 * 5u) * (FrontCell - 220));
				int32 Ground = 0;
				if (!PlaceOk(X, Y, Radius + 4, Ground)) { continue; }
				bool bClear = true;
				for (const FPlace& Home : Homes) { bClear &= FVector2f(Home.Center.X - X, Home.Center.Y - Y).Size() > Home.Radius + Radius + 260.f; }
				for (int32 cy = FloorDiv(Y, PlaceCell) - 1; cy <= FloorDiv(Y, PlaceCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, PlaceCell) - 1; cx <= FloorDiv(X, PlaceCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (PlaceInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 40.f) { bClear = false; }
				}
				for (int32 cy = FloorDiv(Y, WonderCell) - 1; cy <= FloorDiv(Y, WonderCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, WonderCell) - 1; cx <= FloorDiv(X, WonderCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (WonderInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 40.f) { bClear = false; }
				}
				{
					FPlace O;
					if (CelestialInCell(FloorDiv(X, CelestialCell), FloorDiv(Y, CelestialCell), O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 40.f) { bClear = false; }
				}
				if (!bClear) { continue; }
				P.Type = EPlace::Front;
				P.Center = FIntPoint(X, Y);
				P.Ground = Ground;
				P.Radius = Radius;
				P.Seed = H2;
				P.Id = PlaceId(P.Type, P.Center);
				return true;
			}
			return false;
		});
	}

	bool FGenerator::WarBaseInCell(int32 CellX, int32 CellY, FPlace& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 32) ^ (uint64)(uint32)CellY ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0xBull * 0x9E3779B97F4A7C15ull);
		return Cached(Key, Out, [this, CellX, CellY](FPlace& P)
		{
			const uint32 H = Hash(CellX, CellY, Seed ^ 0xBA5Eu);
			const int32 Radius = WarBaseRadius;
			// (Manu) LA GUERRA GALATTICA: i forti sono i FORTI DI CINTURA delle citta' da conquistare (FortsPerCity per citta'),
			// fuori dalle case, sulla strada; fanno parte dei punti della citta' (Terra/EyeConquest)
			FIntPoint Spot(0, 0);
			bool bSpot = false;
			{
				const int32 Pl0 = PlanetAt(CellX * WarCell + WarCell / 2);
				for (const FCity& C : WarCities(Pl0))
				{
					for (int32 k = 0; k < FortsPerCity && !bSpot; ++k)
					{
						const FIntPoint F = CityFortSpot(C, k);
						if (WarCellOf(F.X, F.Y) == FIntPoint(CellX, CellY)) { Spot = F; bSpot = true; }
					}
				}
			}
			if (!bSpot) { return false; }
			TArray<FPlace> Homes;
			FactionBases(Homes);
			for (int32 Try = 0; Try < 10; ++Try)
			{
				const uint32 H2 = H * (Try * 13u + 7u) + 1291u;
				// vicino al posto del forte (al primo tentativo proprio li'), sempre dentro la sua cella
				const int32 Jit = Try * 14;
				const int32 X = FMath::Clamp(Spot.X + (int32)((Hash01(H2 * 3u) - 0.5f) * 2.f * Jit), CellX * WarCell + 40, CellX * WarCell + WarCell - 40);
				const int32 Y = FMath::Clamp(Spot.Y + (int32)((Hash01(H2 * 5u) - 0.5f) * 2.f * Jit), CellY * WarCell + 40, CellY * WarCell + WarCell - 40);
				int32 Ground = 0;
				if (!PlaceOk(X, Y, Radius + 4, Ground)) { continue; }
				// lontano dalle basi-casa delle fazioni (li' si e' al sicuro) e dagli altri luoghi
				bool bClear = true;
				for (const FPlace& Home : Homes) { bClear &= FVector2f(Home.Center.X - X, Home.Center.Y - Y).Size() > Home.Radius + Radius + (Home.BaseIndex == 0 ? 60.f : 420.f); }
				for (int32 cy = FloorDiv(Y, PlaceCell) - 1; cy <= FloorDiv(Y, PlaceCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, PlaceCell) - 1; cx <= FloorDiv(X, PlaceCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (PlaceInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 30.f) { bClear = false; }
				}
				for (int32 cy = FloorDiv(Y, WonderCell) - 1; cy <= FloorDiv(Y, WonderCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, WonderCell) - 1; cx <= FloorDiv(X, WonderCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (WonderInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 30.f) { bClear = false; }
				}
				for (int32 cy = FloorDiv(Y, FrontCell) - 1; cy <= FloorDiv(Y, FrontCell) + 1 && bClear; ++cy)
				for (int32 cx = FloorDiv(X, FrontCell) - 1; cx <= FloorDiv(X, FrontCell) + 1 && bClear; ++cx)
				{
					FPlace O;
					if (FrontInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 30.f) { bClear = false; }
				}
				{
					FPlace O;
					if (CelestialInCell(FloorDiv(X, CelestialCell), FloorDiv(Y, CelestialCell), O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + Radius + 30.f) { bClear = false; }
				}
				if (!bClear) { continue; }
				// DI CHI E' ALL'INIZIO: della fazione di casa del pianeta, se no di nessuno (3: i predoni del posto).
				// Durante la partita chi la tiene lo dice EyeConquest.
				const int32 Pl = PlanetAt(X);
				const uint8 Home = Planet(Pl).Owner;
				const int32 Owner = Home <= 2 ? (int32)Home : 3;
				P.Type = EPlace::WarBase;
				P.Center = FIntPoint(X, Y);
				P.Ground = Ground;
				P.Radius = Radius;
				P.Seed = H2;
				P.Faction = (uint8)Owner;
				P.Id = PlaceId(P.Type, P.Center);
				return true;
			}
			return false;
		});
	}

	void FGenerator::WarNeighbors(const FPlace& Base, TArray<FPlace>& Out) const
	{
		Out.Reset();
		const FIntPoint C = WarCellOf(Base.Center.X, Base.Center.Y);
		for (int32 dy = -1; dy <= 1; ++dy)
		for (int32 dx = -1; dx <= 1; ++dx)
		{
			FPlace O;
			if ((dx || dy) && WarBaseInCell(C.X + dx, C.Y + dy, O) && PlanetAt(O.Center.X) == PlanetAt(Base.Center.X)) { Out.Add(O); }
		}
	}

	bool FGenerator::MetroAt(const FCity& City, int32 LotX, int32 LotY, FPlace& Out) const
	{
		if (City.Ground < 44)
		{
			return false;   // troppo vicino al mare: la sala sarebbe allagata
		}
		const uint32 H = Hash(LotX, LotY, City.Seed ^ 0x3E7u);
		if (City.Capital < 3 && LotX >= -4 && LotX <= 4 && LotY >= 0 && LotY <= 6) { return false; }   // niente scavi sotto il porto spaziale
		const bool bHome = (City.Center == FIntPoint(0, 0) && LotX == 0 && LotY == -2);
		if (!bHome && Hash01(H) > 0.13f)
		{
			return false;
		}
		const FIntPoint O(City.Center.X + LotX * LotPitch, City.Center.Y + LotY * LotPitch);
		const float D = FVector2f(O.X + 7 - City.Center.X, O.Y + 7 - City.Center.Y).Size();
		if (D > City.Radius - 60.f)
		{
			return false;
		}
		Out.Type = EPlace::Metro;
		Out.Center = O + FIntPoint(7, 7);
		Out.Ground = City.Ground;
		// piu' gradini possibile: piu' si scende, piu' la volta e' alta (in citta' il sottosuolo non e' mai mare: EyePlanetRules::IsSea)
		const int32 Steps = FMath::Clamp(City.Ground - 28, 16, 20);
		Out.Floor = City.Ground - Steps - 1;
		Out.Radius = 50;   // fin qui arriva la navata
		Out.Seed = H;
		Out.Id = PlaceId(EPlace::Metro, Out.Center);
		return true;
	}

	// (Claude di Simo) L'OBIETTIVO UNICO DEL PIANETA: a 1-3 km dal centro, lontano dalle citta' e dai forti. Su Abisso sta in mezzo al mare.
	bool FGenerator::PrizeOf(int32 Pl, FPlace& Out) const
	{
		if (PrizeIndex(Pl) < 0) { return false; }
		const uint64 Key = ((uint64)(uint32)Pl << 32) ^ ((uint64)(Seed & 0xFFFF) << 48) ^ (0x11ull * 0x9E3779B97F4A7C15ull);
		return Cached(Key, Out, [this, Pl](FPlace& P)
		{
			const int32 Radius = 52, CX = Pl * PlanetSpacing;
			const bool bSea = Pl == 9;
			for (int32 Try = 0; Try < 700; ++Try)
			{
				const uint32 H = Hash(Pl, Try, Seed ^ 0x9A17u);
				const float A = Hash01(H) * 2.f * PI, D = 2000.f + 4400.f * Hash01(H * 3u) * FMath::Min(1.f, 0.4f + Try / 200.f);
				const int32 X = CX + FMath::RoundToInt(FMath::Cos(A) * D), Y = FMath::RoundToInt(FMath::Sin(A) * D);
				int32 Ground = 0;
				if (bSea && Try < 500)
				{
					const FColumnSample S = Sample(X, Y);
					if (S.CityWeight > 0.f || S.Height > WaterLevel - 4 || S.Height < WaterLevel - 26) { continue; }
					Ground = WaterLevel + 4;
				}
				else if (!PlaceOk(X, Y, Radius + (Try < 350 ? 8 : 0), Ground)) { continue; }
				bool bClear = true;
				for (const FCity& C : WarCities(Pl))
				{
					bClear &= FVector2f(C.Center.X - X, C.Center.Y - Y).Size() > C.Radius + Radius + 160.f;
					for (int32 k = 0; k < FortsPerCity && bClear; ++k) { const FIntPoint F = CityFortSpot(C, k); bClear &= FVector2f(F.X - X, F.Y - Y).Size() > WarBaseRadius + Radius + 240.f; }
				}
				if (!bClear) { continue; }
				P.Type = EPlace::Prize;
				P.Center = FIntPoint(X, Y);
				P.Ground = Ground;
				P.Radius = Radius;
				P.Seed = H;
				P.BaseIndex = (uint8)PrizeIndex(Pl);
				P.Id = ((uint64)0x50 << 56) | (uint64)Pl;
				return true;
			}
			return false;
		});
	}

	void FGenerator::PlacesNear(int32 X, int32 Y, int32 Radius, TArray<FPlace>& Out) const
	{
		Out.Reset();
		auto Near = [X, Y, Radius](const FPlace& P) { return FVector2f(P.Center.X - X, P.Center.Y - Y).Size() < Radius + P.Radius; };
		if (IsMoon(PlanetAt(X)))
		{
			const FPlace B = MoonBaseOf(PlanetAt(X));   // (Claude di Simo) sulle lune c'e' solo la loro base
			if (Near(B)) { Out.Add(B); }
			return;
		}
		{
			TArray<FPlace> Bases;
			FactionBases(Bases);
			// (piu' largo: la radura attorno alle basi tiene lontani gli alberi delle colonne vicine)
			for (const FPlace& B : Bases) { if (FVector2f(B.Center.X - X, B.Center.Y - Y).Size() < Radius + B.Radius + 90) { Out.Add(B); } }
		}
		{
			const int32 C0x = FloorDiv(X - Radius, PlaceCell), C1x = FloorDiv(X + Radius, PlaceCell);
			const int32 C0y = FloorDiv(Y - Radius, PlaceCell), C1y = FloorDiv(Y + Radius, PlaceCell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				FPlace P;
				if (PlaceInCell(cx, cy, P) && Near(P)) { Out.Add(P); }
			}
		}
		{
			const int32 C0x = FloorDiv(X - Radius, CelestialCell), C1x = FloorDiv(X + Radius, CelestialCell);
			const int32 C0y = FloorDiv(Y - Radius, CelestialCell), C1y = FloorDiv(Y + Radius, CelestialCell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				FPlace P;
				if (CelestialInCell(cx, cy, P) && Near(P)) { Out.Add(P); }
			}
		}
		{
			const int32 C0x = FloorDiv(X - Radius, WonderCell), C1x = FloorDiv(X + Radius, WonderCell);
			const int32 C0y = FloorDiv(Y - Radius, WonderCell), C1y = FloorDiv(Y + Radius, WonderCell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				FPlace P;
				if (WonderInCell(cx, cy, P) && Near(P)) { Out.Add(P); }
			}
		}
		{
			const int32 C0x = FloorDiv(X - Radius - 100, FrontCell), C1x = FloorDiv(X + Radius + 100, FrontCell);
			const int32 C0y = FloorDiv(Y - Radius - 100, FrontCell), C1y = FloorDiv(Y + Radius + 100, FrontCell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				FPlace P;
				if (FrontInCell(cx, cy, P) && Near(P)) { Out.Add(P); }
			}
		}
		{
			const int32 C0x = FloorDiv(X - Radius - 100, WarCell), C1x = FloorDiv(X + Radius + 100, WarCell);
			const int32 C0y = FloorDiv(Y - Radius - 100, WarCell), C1y = FloorDiv(Y + Radius + 100, WarCell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				FPlace P;
				if (WarBaseInCell(cx, cy, P) && Near(P)) { Out.Add(P); }
			}
		}
		// in citta': le stazioni della metro (la navata esce dal suo lotto: si guarda un po' piu' largo)
		const int32 Reach = Radius + 56;
		const int32 C0x = FloorDiv(X - Reach, CityCell) - 1, C1x = FloorDiv(X + Reach, CityCell) + 1;
		const int32 C0y = FloorDiv(Y - Reach, CityCell) - 1, C1y = FloorDiv(Y + Reach, CityCell) + 1;
		for (int32 cy = C0y; cy <= C1y; ++cy)
		for (int32 cx = C0x; cx <= C1x; ++cx)
		{
			FCity City;
			if (!CityInCell(cx, cy, City))
			{
				continue;
			}
			const float D = FVector2f(City.Center.X - X, City.Center.Y - Y).Size();
			if (D > City.Radius + Reach)
			{
				continue;
			}
			const int32 L0x = FloorDiv(FMath::Max(X - Reach, City.Center.X - (int32)City.Radius) - City.Center.X, LotPitch);
			const int32 L1x = FloorDiv(FMath::Min(X + Reach, City.Center.X + (int32)City.Radius) - City.Center.X, LotPitch);
			const int32 L0y = FloorDiv(FMath::Max(Y - Reach, City.Center.Y - (int32)City.Radius) - City.Center.Y, LotPitch);
			const int32 L1y = FloorDiv(FMath::Min(Y + Reach, City.Center.Y + (int32)City.Radius) - City.Center.Y, LotPitch);
			for (int32 ly = L0y; ly <= L1y; ++ly)
			for (int32 lx = L0x; lx <= L1x; ++lx)
			{
				FPlace M;
				if (MetroAt(City, lx, ly, M) && Near(M)) { Out.Add(M); }
			}
		}
		// (Claude di Simo) l'obiettivo del pianeta: attorno non c'e' altro
		if (FPlace Pz; PrizeOf(PlanetAt(X), Pz) && Near(Pz))
		{
			Out.RemoveAll([&Pz](const FPlace& P) { return P.Type != EPlace::Bunker && P.Type != EPlace::WarBase && FVector2f(P.Center.X - Pz.Center.X, P.Center.Y - Pz.Center.Y).Size() < P.Radius + Pz.Radius + 26.f; });
			Out.Add(Pz);
		}
		// (Claude di Simo) sotto una luna caduta restano solo le basi e i forti
		Out.RemoveAll([](const FPlace& P) { return P.Type != EPlace::Bunker && P.Type != EPlace::WarBase && InImpact(P.Center.X, P.Center.Y, 1.15f); });
	}

	// ==================================================================
	// Le strutture
	// ==================================================================
	namespace
	{
		/** Un parallelepipedo pieno (estremi inclusi). */
		void Fill(FStamp& St, int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T)
		{
			if (X1 < St.X0 || X0 >= St.X0 + ChunkSize || Y1 < St.Y0 || Y0 >= St.Y0 + ChunkSize) { return; }
			for (int32 z = Z0; z <= Z1; ++z)
			for (int32 y = FMath::Max(Y0, St.Y0); y <= FMath::Min(Y1, St.Y0 + ChunkSize - 1); ++y)
			for (int32 x = FMath::Max(X0, St.X0); x <= FMath::Min(X1, St.X0 + ChunkSize - 1); ++x)
			{
				St.Put(x, y, z, T, true);
			}
		}

		/** Una baracca: muri, porta, tetto. Dir 0..3 = lato della porta. */
		void Shack(FStamp& St, int32 X, int32 Y, int32 G, int32 W, int32 L, int32 H, uint8 Wall, uint8 Roof, int32 Dir, uint32 Seed)
		{
			Fill(St, X, Y, G, X + W - 1, Y + L - 1, G + H - 1, Wall);
			Fill(St, X + 1, Y + 1, G, X + W - 2, Y + L - 2, G + H - 1, Air);
			Fill(St, X - 1, Y - 1, G + H, X + W, Y + L, G + H, Roof);
			const int32 MX = X + W / 2, MY = Y + L / 2;
			switch (Dir & 3)
			{
			case 0: Fill(St, MX, Y, G, MX + 1, Y, G + 2, Air); break;
			case 1: Fill(St, MX, Y + L - 1, G, MX + 1, Y + L - 1, G + 2, Air); break;
			case 2: Fill(St, X, MY, G, X, MY + 1, G + 2, Air); break;
			default: Fill(St, X + W - 1, MY, G, X + W - 1, MY + 1, G + 2, Air); break;
			}
			// una finestra
			if (Hash01(Seed) < 0.7f) { Fill(St, X + 1, Y, G + 1, X + 1, Y, G + 2, Air); }
			// una cassa nell'angolo
			if (Hash01(Seed * 31u + 7u) < 0.65f) { St.Put(X + 1, Y + L - 2, G, Crate, true); }
		}

		/** Anello di muro attorno al centro, con il cancello verso GateAngle. */
		void Ring(FStamp& St, const FPlace& P, float R, int32 H, uint8 A, uint8 B, float GateAngle, float GateHalf, bool bSpikes)
		{
			const int32 Steps = FMath::CeilToInt(2.f * PI * R * 2.5f);
			for (int32 i = 0; i < Steps; ++i)
			{
				const float Ang = i * 2.f * PI / Steps;
				const float Rel = FMath::Abs(FMath::FindDeltaAngleRadians(Ang, GateAngle));
				if (Rel < GateHalf / R) { continue; }
				const int32 X = P.Center.X + FMath::RoundToInt(FMath::Cos(Ang) * R);
				const int32 Y = P.Center.Y + FMath::RoundToInt(FMath::Sin(Ang) * R);
				const uint32 HH = Hash(X, Y, P.Seed);
				const int32 HT = H + ((bSpikes && (HH & 3) == 0) ? 1 : 0);
				for (int32 z = P.Ground - 1; z < P.Ground + HT; ++z)
				{
					St.Put(X, Y, z, (Hash01(HH + z) < 0.3f) ? B : A, true);
				}
			}
		}

		void Tower(FStamp& St, int32 X, int32 Y, int32 G, int32 H, uint8 Post, uint8 Floor, uint8 Rail)
		{
			for (int32 dx = 0; dx <= 3; dx += 3)
			for (int32 dy = 0; dy <= 3; dy += 3)
			{
				Fill(St, X + dx, Y + dy, G, X + dx, Y + dy, G + H, Post);
			}
			Fill(St, X - 1, Y - 1, G + H, X + 4, Y + 4, G + H, Floor);
			Fill(St, X - 1, Y - 1, G + H + 1, X + 4, Y - 1, G + H + 1, Rail);
			Fill(St, X - 1, Y + 4, G + H + 1, X + 4, Y + 4, G + H + 1, Rail);
			Fill(St, X - 1, Y - 1, G + H + 1, X - 1, Y + 4, G + H + 1, Rail);
			Fill(St, X + 4, Y - 1, G + H + 1, X + 4, Y + 4, G + H + 1, Rail);
			// la scala
			for (int32 z = G; z < G + H; ++z) { St.Put(X + 1, Y - 1, z, (z % 2) ? Floor : Air, true); }
		}

		void Bonfire(FStamp& St, int32 X, int32 Y, int32 G)
		{
			for (int32 dx = -1; dx <= 2; ++dx)
			for (int32 dy = -1; dy <= 2; ++dy)
			{
				const bool bIn = dx >= 0 && dx <= 1 && dy >= 0 && dy <= 1;
				St.Put(X + dx, Y + dy, G - 1, bIn ? Ember : Rock, true);
				if (!bIn) { St.Put(X + dx, Y + dy, G, Rock, true); }
			}
		}

		FIntPoint Polar(const FPlace& P, float Ang, float R)
		{
			return FIntPoint(P.Center.X + FMath::RoundToInt(FMath::Cos(Ang) * R), P.Center.Y + FMath::RoundToInt(FMath::Sin(Ang) * R));
		}

		void BanditOutpost(FStamp& St, const FPlace& P)
		{
			FRng Rn(P.Seed);
			const int32 G = P.Ground;
			const float Gate = Rn.R(0.f, 2.f * PI);
			Ring(St, P, (float)P.Radius, 4, ScrapWall, RustMetal, Gate, 2.6f, true);
			for (int32 t = 0; t < 2; ++t)
			{
				const FIntPoint T = Polar(P, Gate + (t ? 0.45f : -0.45f), P.Radius - 3.f);
				Tower(St, T.X - 1, T.Y - 1, G, 8, Steel, Plank, ScrapWall);
			}
			for (int32 s = 0; s < 3; ++s)
			{
				const FIntPoint S = Polar(P, Gate + PI + (s - 1) * 0.9f, P.Radius - 9.f);
				Shack(St, S.X - 3, S.Y - 2, G, 6, 5, 4, RustMetal, ScrapWall, Rn.I(0, 3), P.Seed + s);
			}
			// la bancarella del mercante (vicino al centro)
			Fill(St, P.Center.X - 2, P.Center.Y + 2, G, P.Center.X + 2, P.Center.Y + 2, G, Plank);
			Fill(St, P.Center.X - 2, P.Center.Y + 2, G + 1, P.Center.X - 2, P.Center.Y + 2, G + 3, Plank);
			Fill(St, P.Center.X + 2, P.Center.Y + 2, G + 1, P.Center.X + 2, P.Center.Y + 2, G + 3, Plank);
			Fill(St, P.Center.X - 3, P.Center.Y + 1, G + 4, P.Center.X + 3, P.Center.Y + 4, G + 4, Cloth);
			St.Put(P.Center.X, P.Center.Y + 2, G + 3, Lamp, true);
			St.Put(P.Center.X - 3, P.Center.Y + 3, G, Crate, true);
			St.Put(P.Center.X + 3, P.Center.Y + 3, G, CrateMil, true);
			Bonfire(St, P.Center.X - 1, P.Center.Y - 5, G);
		}

		void BanditFort(FStamp& St, const FPlace& P)
		{
			FRng Rn(P.Seed);
			const int32 G = P.Ground;
			const float Gate = Rn.R(0.f, 2.f * PI);
			Ring(St, P, (float)P.Radius, 6, ScrapWall, Steel, Gate, 3.2f, true);
			Ring(St, P, P.Radius - 3.f, 4, RustMetal, ScrapWall, Gate + 0.6f, 2.6f, false);
			for (int32 t = 0; t < 4; ++t)
			{
				const FIntPoint T = Polar(P, Gate + PI * 0.25f + t * PI * 0.5f, P.Radius - 1.f);
				Tower(St, T.X - 1, T.Y - 1, G, 11, Steel, Plank, ScrapWall);
			}
			// il bunker
			const int32 BX = P.Center.X - 6, BY = P.Center.Y - 5;
			Fill(St, BX, BY, G, BX + 11, BY + 9, G + 4, Concrete);
			Fill(St, BX + 1, BY + 1, G, BX + 10, BY + 8, G + 4, Air);
			Fill(St, BX - 1, BY - 1, G + 5, BX + 12, BY + 10, G + 5, ConcreteDark);
			Fill(St, BX + 5, BY, G, BX + 6, BY, G + 2, Air);
			Fill(St, BX + 2, BY + 9, G + 2, BX + 9, BY + 9, G + 2, Air); // feritoie
			St.Put(BX + 5, BY + 4, G + 4, Lamp, true);
			// il bunker e' pieno di casse
			for (int32 c = 0; c < 7; ++c)
			{
				St.Put(BX + 1 + (c % 4) * 3, BY + 1 + (c / 4) * 6, G, (c % 3 == 0) ? Crate : CrateMil, true);
			}
			// sacchi di sabbia
			for (int32 i = 0; i < 5; ++i)
			{
				const FIntPoint S = Polar(P, Rn.R(0.f, 2.f * PI), Rn.R(10.f, P.Radius - 6.f));
				Fill(St, S.X, S.Y, G, S.X + Rn.I(2, 4), S.Y, G + 1, Cloth);
			}
			// le teste sulle picche, al cancello
			for (int32 k = -1; k <= 1; k += 2)
			{
				const FIntPoint S = Polar(P, Gate + k * (4.5f / P.Radius), P.Radius + 1.5f);
				Fill(St, S.X, S.Y, G, S.X, S.Y, G + 4, Steel);
				St.Put(S.X, S.Y, G + 5, Bone, true);
				St.Put(S.X, S.Y, G + 6, FleshDark, true);
			}
			Bonfire(St, P.Center.X + 8, P.Center.Y + 8, G);
		}

		void CivilOutpost(FStamp& St, const FPlace& P)
		{
			FRng Rn(P.Seed);
			const int32 G = P.Ground;
			const float Gate = Rn.R(0.f, 2.f * PI);
			Ring(St, P, (float)P.Radius, 5, Bark, Bark, Gate, 2.6f, true);
			for (int32 h = 0; h < 4; ++h)
			{
				const FIntPoint S = Polar(P, Gate + PI * 0.6f + h * PI * 0.32f, P.Radius - 8.f);
				Shack(St, S.X - 2, S.Y - 2, G, 5, 5, 3, Plank, (h % 2) ? Cloth : LeafDark, Rn.I(0, 3), P.Seed + h * 7u);
			}
			// l'orto
			const FIntPoint O = Polar(P, Gate + PI * 1.55f, P.Radius * 0.45f);
			for (int32 r = 0; r < 4; ++r)
			{
				Fill(St, O.X - 4, O.Y + r * 2, G - 1, O.X + 4, O.Y + r * 2, G - 1, Dirt);
				for (int32 x = -4; x <= 4; x += 2)
				{
					St.Put(O.X + x, O.Y + r * 2, G, (Hash01(Hash(x, r, P.Seed)) < 0.3f) ? FungusGlow : Moss, true);
				}
			}
			// il pozzo
			Fill(St, P.Center.X - 1, P.Center.Y - 1, G, P.Center.X + 1, P.Center.Y + 1, G, Rock);
			St.Put(P.Center.X, P.Center.Y, G, Air, true);
			St.Put(P.Center.X, P.Center.Y, G - 1, Ice, true);
			Fill(St, P.Center.X - 1, P.Center.Y - 1, G + 1, P.Center.X - 1, P.Center.Y - 1, G + 3, Bark);
			Fill(St, P.Center.X + 1, P.Center.Y + 1, G + 1, P.Center.X + 1, P.Center.Y + 1, G + 3, Bark);
			Fill(St, P.Center.X - 1, P.Center.Y - 1, G + 4, P.Center.X + 1, P.Center.Y + 1, G + 4, Plank);
			// lanterne sui pali
			for (int32 l = 0; l < 6; ++l)
			{
				const FIntPoint L = Polar(P, l * PI / 3.f + 0.3f, P.Radius * 0.6f);
				Fill(St, L.X, L.Y, G, L.X, L.Y, G + 2, Bark);
				St.Put(L.X, L.Y, G + 3, Lamp, true);
			}
			// la bancarella
			Fill(St, P.Center.X + 4, P.Center.Y - 2, G, P.Center.X + 4, P.Center.Y + 2, G, Plank);
			Fill(St, P.Center.X + 3, P.Center.Y - 3, G + 3, P.Center.X + 6, P.Center.Y + 3, G + 3, Cloth);
			St.Put(P.Center.X + 5, P.Center.Y - 2, G, Crate, true);
		}

		void CelestialBase(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground;
			const int32 Top = WorldHeight - 2;
			// otto colonne
			for (int32 i = 0; i < 8; ++i)
			{
				const FIntPoint C = Polar(P, i * PI / 4.f, 31.f);
				Fill(St, C.X - 1, C.Y - 1, G, C.X + 1, C.Y + 1, G + 26, Marble);
				Fill(St, C.X - 2, C.Y - 2, G + 27, C.X + 2, C.Y + 2, G + 28, HaloGold);
			}
			// la torre: un guscio quadrato che si stringe, cavo
			for (int32 z = G; z <= Top; ++z)
			{
				const float T = (z - G) / (float)FMath::Max(1, Top - G);
				const int32 HW = FMath::RoundToInt(FMath::Lerp(9.f, 4.f, T));
				const int32 X0 = P.Center.X - HW, X1 = P.Center.X + HW, Y0 = P.Center.Y - HW, Y1 = P.Center.Y + HW;
				if (X1 < St.X0 || X0 >= St.X0 + ChunkSize || Y1 < St.Y0 || Y0 >= St.Y0 + ChunkSize) { continue; }
				for (int32 y = Y0; y <= Y1; ++y)
				for (int32 x = X0; x <= X1; ++x)
				{
					const bool bEdge = x == X0 || x == X1 || y == Y0 || y == Y1;
					if (!bEdge) { St.Put(x, y, z, Air, true); continue; }
					const bool bCorner = (x == X0 || x == X1) && (y == Y0 || y == Y1);
					uint8 B = bCorner ? HaloGold : Marble;
					// le porte del nucleo, una per lato
					const bool bDoor = z < G + 6 && (FMath::Abs(x - P.Center.X) <= 1 || FMath::Abs(y - P.Center.Y) <= 1);
					if (bDoor && !bCorner) { B = Air; }
					// finestre di luce lungo la salita
					if (!bCorner && (z - G) % 12 == 6 && (FMath::Abs(x - P.Center.X) <= 0 || FMath::Abs(y - P.Center.Y) <= 0)) { B = Crystal; }
					St.Put(x, y, z, B, true);
				}
			}
			// gli anelli d'oro attorno alla torre
			for (int32 k = 0; k < 3; ++k)
			{
				const int32 Z = G + 40 + k * 50;
				if (Z >= Top - 2) { break; }
				const float R = 15.f - k * 2.f;
				const int32 Steps = FMath::CeilToInt(2.f * PI * R * 2.5f);
				for (int32 i = 0; i < Steps; ++i)
				{
					const float A = i * 2.f * PI / Steps;
					St.Put(P.Center.X + FMath::RoundToInt(FMath::Cos(A) * R), P.Center.Y + FMath::RoundToInt(FMath::Sin(A) * R), Z, HaloGold, true);
				}
			}
			// il nucleo: cristalli su un piedistallo d'oro
			Fill(St, P.Center.X - 2, P.Center.Y - 2, G, P.Center.X + 2, P.Center.Y + 2, G, HaloGold);
			St.Sphere(FVector(P.Center.X + 0.5f, P.Center.Y + 0.5f, G + 3.f), 2.3f, [](const FVector&, float) { return (uint8)Crystal; }, true);
			// i reliquiari attorno al nucleo
			for (int32 r = 0; r < 4; ++r)
			{
				const FIntPoint C = Polar(P, r * PI * 0.5f + PI * 0.25f, 6.f);
				St.Put(C.X, C.Y, G, Reliquary, true);
			}
		}

		// (Claude di Manu) LA STAZIONE GRANDE: lo scalone scende in una navata lunga 34 m e larga 15, alta fino a 7: due banchine, in
		// mezzo quattro binari, le gallerie che se ne vanno ai due capi. Muri, archi, luci e insegne sono della fazione del pianeta.
		void Metro(FStamp& St, const FPlace& P)
		{
			const FIntPoint O = P.Center - FIntPoint(7, 7);
			const int32 G = P.Ground, Hf = P.Floor, Style = CityStyle(PlanetAt(P.Center.X));
			const int32 Steps = G - Hf - 1;
			const EyeUnder::FPalette& Q = EyeUnder::Metro(Style);
			const int32 X0 = O.X - 27, X1 = O.X + 40, Y0 = O.Y + Steps + 1, Y1 = Y0 + 29;
			const int32 High = FMath::Min(Steps - 3, 15);
			for (int32 x = FMath::Max(X0 - 7, St.X0); x <= FMath::Min(X1 + 7, St.X0 + ChunkSize - 1); ++x)
			for (int32 y = FMath::Max(Y0 - 1, St.Y0); y <= FMath::Min(Y1 + 1, St.Y0 + ChunkSize - 1); ++y)
			{
				const int32 T = y - Y0, Al = x - O.X;
				const float Mid = FMath::Abs(T - 14.5f);
				const int32 Top = High - FMath::RoundToInt((High - 7) * FMath::Square(FMath::Min(1.f, Mid / 15.f)));
				const bool bPit = T >= 10 && T <= 19, bHall = x >= X0 && x <= X1;
				const int32 Rb = Mod(Al, 12);
				for (int32 z = -3; z <= Top + 1; ++z)
				{
					uint8 B = Air;
					if (!bHall)
					{
						// i capi della navata: il muro, l'occhio della fazione e le bocche delle gallerie
						const bool bIn = x < X0 - 6 || x > X1 + 6;   // il fondo buio
						const bool bMouth = bPit && z >= -1 && z <= 6;
						B = bMouth ? (bIn ? Cable : Air) : ((bPit && z == -2) ? Rubble : EyeUnder::Tiled(Q, Style, y - Y0 + 1, Al, z, P.Seed));
						if (!bMouth && (x == X0 - 1 || x == X1 + 1))
						{
							if (bPit && z == 7) { B = Q.Glow; }
							if ((T == 9 || T == 20) && z >= 0 && z <= 7) { B = Q.Rib; }
							if (const uint8 E = EyeUnder::Eye(Mid, z - 10.5f, Style); E && High >= 14) { B = E; }
						}
					}
					else if (T < 0 || T > 29 || z >= Top)
					{
						B = EyeUnder::Tiled(Q, Style, Al, T, z, P.Seed);
						if (z == Top && (T == 5 || T == 6 || T == 23 || T == 24) && Rb >= 3 && Rb <= 9) { B = Q.Light; }
						if (z == Top && (T == 14 || T == 15) && Rb >= 5 && Rb <= 7) { B = Q.Light; }
						if ((T < 0 || T > 29) && z == 6) { B = Q.Glow; }
						if (T > 29 && z > 0 && z < 7) { if (const uint8 E = EyeUnder::Eye(Mod(Al, 24) - 12.f, z - 3.f, Style)) { B = E; } }
					}
					else if (bPit)
					{
						if (z == -3) { B = Q.Wall2; }
						else if (z == -2) { B = Mod(Al, 3) == 0 ? (Style == 2 ? Bone : (Style == 1 ? MarbleOld : Plank)) : Rubble; }
						else if (z == -1) { B = (T == 11 || T == 13 || T == 16 || T == 18) ? Rail : Air; }
						else if (Rb == 0 && z == Top - 1) { B = Q.Rib; }
					}
					else if (z < 0) { B = Q.Wall2; }
					else if (z == 0) { continue; }   // (il pavimento e' a Hf - 1: qui sotto)
					else if (Rb == 0 && z == Top - 1) { B = Q.Rib; }
					St.Put(x, y, Hf + z, B, true);
				}
				if (!bHall || bPit || T < 0 || T > 29) { continue; }
				// le banchine: il pavimento, il bordo, le colonne, le panchine
				St.Put(x, y, Hf - 1, (T == 9 || T == 20) ? Q.Edge : (Style == 1 && ((Al ^ T) & 1) ? Tile : (Style == 0 && Mod(Al, 6) == 0 ? ConcreteDark : Q.Floor)), true);
				St.Put(x, y, Hf, Air, true);
				if (Rb == 0 && (T == 8 || T == 21))
				{
					for (int32 z = 0; z < Top; ++z) { St.Put(x, y, Hf + z, (z == 0 || z >= Top - 2) ? Q.Cap : (z == 5 ? Q.Glow : Q.Column), true); }
				}
				if ((T == 28 || T == 1) && Mod(Al, 12) >= 5 && Mod(Al, 12) <= 8 && !(T == 1 && Al >= 0 && Al <= 9)) { St.Put(x, y, Hf, Style == 2 ? BoneWall : (Style == 1 ? MarbleOld : Plank), true); }
				if (Style == 2 && (T <= 1 || T >= 28) && Hash01(Hash(FloorDiv(Al, 5), T > 9 ? 1 : 2, P.Seed)) < 0.3f)
				{
					const float R = Hash01(Hash(x, y, P.Seed ^ 0x51u));
					if (R < 0.6f && !(T <= 1 && Al >= 0 && Al <= 9)) { St.Put(x, y, Hf, R < 0.25f ? EggGlow : WebDense, true); }
				}
			}
			// lo scalone, largo 3 m, verso +Y (dopo la navata: la porta la taglia lui)
			for (int32 k = 0; k <= Steps; ++k)
			{
				const int32 Y = O.Y + 1 + k, Zs = FMath::Max(G - k - 3, Hf - 1);
				const int32 Zt = k < Steps - 6 ? G + 2 : Zs + 8;   // in fondo c'e' il soffitto
				Fill(St, O.X + 2, Y, Zs + 1, O.X + 7, Y, Zt, Air);
				Fill(St, O.X + 2, Y, Zs - 1, O.X + 7, Y, Zs, Q.Step);
				if (k == Steps) { continue; }
				Fill(St, O.X + 1, Y, Zs, O.X + 1, Y, G - 1, Q.Wall);
				Fill(St, O.X + 8, Y, Zs, O.X + 8, Y, G - 1, Q.Wall);
				if (Zs + 5 < G) { St.Put(O.X + 1, Y, Zs + 5, Q.Glow, true); St.Put(O.X + 8, Y, Zs + 5, Q.Glow, true); }
				if (k < Steps - 6) { St.Put(O.X + 1, Y, G, Q.Rib, true); St.Put(O.X + 8, Y, G, Q.Rib, true); }
			}
			// l'ingresso in strada: due pilastri, l'architrave acceso e l'occhio
			for (const int32 X : { O.X + 1, O.X + 8 }) { Fill(St, X, O.Y, G, X, O.Y, G + 6, Q.Column); }
			Fill(St, O.X + 1, O.Y, G + 6, O.X + 8, O.Y, G + 6, Q.Rib);
			Fill(St, O.X + 2, O.Y, G + 7, O.X + 7, O.Y, G + 7, Q.Glow);
			for (int32 z = -3; z <= 3; ++z) for (int32 x = -3; x <= 4; ++x) { if (const uint8 E = EyeUnder::Eye(x - 0.5f, (float)z, Style)) { St.Put(O.X + 4 + x, O.Y, G + 11 + z, E, true); } }
			// le bancarelle dei mercanti
			for (int32 s = 0; s < 3; ++s)
			{
				const int32 SX = O.X - 9 + s * 13;
				Fill(St, SX, Y0 + 4, Hf, SX + 3, Y0 + 4, Hf, Plank);
				Fill(St, SX, Y0 + 3, Hf + 3, SX + 3, Y0 + 5, Hf + 3, Cloth);
				St.Put(SX + 1, Y0 + 4, Hf + 2, Lamp, true);
				St.Put(SX + 3, Y0 + 4, Hf + 1, (s % 2) ? Electronics : GoodsYellow, true);
				St.Put(SX - 1, Y0 + 1, Hf, Crate, true);
			}
		}
	}

	namespace
	{
		/**
		 * (Manu) IL PORTO SPAZIALE DELLA CAPITALE, attorno al bunker della base principale (BaseIndex 0). Coordinate relative al
		 * centro della base, G = primo voxel d'aria:
		 *   - a nord le 9 piazzole (Bunker, FGenerator::BasePad); ai lati 6 HANGAR (3 a ovest, 3 a est) aperti verso le piazzole,
		 *     con gli attrezzi e le luci; in fondo la TORRE DI CONTROLLO
		 *   - a sud-ovest l'OSPEDALE e le CASERME, a sud-est il MERCATO e il DEPOSITO dei carri
		 *   - a sud il viale verso la piazza del governo, coi monumenti della fazione
		 */
		void CapitalPort(FStamp& St, const FPlace& P)
		{
			const int32 CX = P.Center.X, CY = P.Center.Y, G = P.Ground, F = P.Faction;
			if (CX + 190 < St.X0 || CX - 190 >= St.X0 + ChunkSize || CY + 150 < St.Y0 || CY - 110 >= St.Y0 + ChunkSize) { return; }
			auto B = [&](int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 Ty) { Fill(St, CX + FMath::Min(X0, X1), CY + FMath::Min(Y0, Y1), Z0, CX + FMath::Max(X0, X1), CY + FMath::Max(Y0, Y1), Z1, Ty); };
			auto Pt = [&](int32 X, int32 Y, int32 Z, uint8 Ty) { St.Put(CX + X, CY + Y, Z, Ty, true); };
			const uint8 Acc = F == 1 ? HaloGold : (F == 2 ? NeonGreen : NeonRed);
			const uint8 WA = F == 1 ? Marble : (F == 2 ? Bone : Cladding);          // i muri
			const uint8 WB = F == 1 ? TileWhite : (F == 2 ? FleshDark : Steel);     // le costole e i tetti
			const uint8 Fl = F == 1 ? Tile : (F == 2 ? Bone : ConcreteDark);        // i pavimenti

			// --- GLI HANGAR: S = -1 ovest, +1 est; si aprono verso le piazzole (|x| = 110) ---
			for (const int32 S : { -1, 1 })
			for (int32 h = 0; h < 3; ++h)
			{
				const int32 Yc = 49 + h * 28, Near = 110, Far = 180;
				for (int32 dy = -13; dy <= 13; ++dy)
				{
					// il tetto ad arco
					const int32 Top = 12 + FMath::RoundToInt(8.f * FMath::Cos(dy / 13.f * HALF_PI * 0.95f));
					B(S * Near, Yc + dy, G - 1, S * Far, Yc + dy, G - 1, Fl);
					for (int32 x = Near; x <= Far; ++x)
					{
						const bool bRib = (x - Near) % 10 == 0;
						const bool bEdge = FMath::Abs(dy) == 13;
						if (bEdge) { B(S * x, Yc + dy, G, S * x, Yc + dy, G + Top, bRib ? WB : WA); }
						else
						{
							Pt(S * x, Yc + dy, G + Top, bRib ? WB : ((FMath::Abs(dy) == 6 && (x % 10) > 2 && (x % 10) < 8) ? GlassDark : WA));
							if (bRib) { Pt(S * x, Yc + dy, G + Top - 1, WB); }
						}
						if (dy == 0 && (x - Near) % 10 == 5) { Pt(S * x, Yc, G + Top - 1, Lamp); }
						if (FMath::Abs(dy) == 12 && (x - Near) % 10 == 5) { Pt(S * x, Yc + dy, G + 9, Lamp); }
					}
					// la parete di fondo e l'arco della porta, col colore della fazione
					B(S * Far, Yc + dy, G, S * Far, Yc + dy, G + Top, WA);
					Pt(S * Near, Yc + dy, G + Top, Acc);
					Pt(S * (Near - 1), Yc + dy, G - 1, Hazard);
				}
				B(S * Near, Yc - 13, G, S * Near, Yc - 13, G + 12, Acc);
				B(S * Near, Yc + 13, G, S * Near, Yc + 13, G + 12, Acc);
				// il numero dell'hangar sulla soglia: 1, 2, 3 strisce
				for (int32 k = 0; k <= h; ++k) { B(S * (Near + 3 + k * 3), Yc - 8, G - 1, S * (Near + 3 + k * 3), Yc + 8, G - 1, Acc); }
				// il banco degli attrezzi, i bidoni, le casse e il carrello delle bombe
				B(S * 178, Yc - 9, G, S * 179, Yc + 9, G + 1, Plank);
				for (int32 k = -8; k <= 8; k += 2) { Pt(S * 179, Yc + k, G + 2, (k % 4) ? Electronics : ConsoleLit); }
				for (int32 k = 0; k < 4; ++k) { B(S * (166 + k * 2), Yc + 11, G, S * (166 + k * 2), Yc + 11, G + 1, (k % 2) ? Hazard : RustMetal); }
				B(S * 164, Yc - 12, G, S * 170, Yc - 11, G + 1, (h % 2) ? CrateMil : Crate);
				B(S * 116, Yc + 10, G, S * 122, Yc + 11, G, Steel);
				B(S * 116, Yc + 10, G + 1, S * 121, Yc + 11, G + 1, Hull);
			}

			// --- LA TORRE DI CONTROLLO, in fondo al piazzale ---
			B(-5, 127, G - 3, 5, 137, G + 40, WA);
			for (const int32 X : { -5, 5 }) for (const int32 Y : { 127, 137 }) { B(X, Y, G, X, Y, G + 40, Acc); }
			for (int32 z = G + 8; z < G + 38; z += 8) { B(-5, 127, z, 5, 137, z, WB); B(-3, 127, z + 3, 3, 127, z + 4, WindowLit); }
			B(-9, 123, G + 41, 9, 141, G + 41, WB);
			B(-9, 123, G + 42, 9, 141, G + 46, GlassDark);
			B(-8, 124, G + 42, 8, 140, G + 46, Air);
			for (int32 X = -7; X <= 7; X += 2) { Pt(X, 124, G + 42, ConsoleLit); }
			B(-3, 130, G + 46, 3, 134, G + 46, Lamp);
			B(-10, 122, G + 47, 10, 142, G + 47, Acc);
			B(-9, 123, G + 48, 9, 141, G + 48, WB);
			B(0, 132, G + 49, 0, 132, G + 62, Steel);
			B(-3, 132, G + 55, 3, 132, G + 55, Steel);
			Pt(0, 132, G + 63, Lamp);

			// una casa lunga: muri, finestre accese, tetto piatto, porta verso Sy (il lato y0 o y1)
			auto Hall = [&](int32 X0, int32 Y0, int32 X1, int32 Y1, int32 H, uint8 Wall, uint8 Trim, uint8 Floor, bool bDoorNorth)
			{
				B(X0, Y0, G - 1, X1, Y1, G - 1, Floor);
				B(X0, Y0, G, X1, Y1, G + H, Wall);
				B(X0 + 1, Y0 + 1, G, X1 - 1, Y1 - 1, G + H - 1, Air);
				B(X0, Y0, G + H, X1, Y1, G + H, WB);
				for (int32 x = X0; x <= X1; ++x) { Pt(x, Y0, G + H, Trim); Pt(x, Y1, G + H, Trim); if ((x - X0) % 6 > 2) { for (const int32 y : { Y0, Y1 }) { B(x, y, G + 3, x, y, G + 5, WindowLit); } } }
				for (int32 y = Y0; y <= Y1; ++y) { Pt(X0, y, G + H, Trim); Pt(X1, y, G + H, Trim); if ((y - Y0) % 6 > 2) { for (const int32 x : { X0, X1 }) { B(x, y, G + 3, x, y, G + 5, GlassDark); } } }
				const int32 Dx = (X0 + X1) / 2, Dy = bDoorNorth ? Y1 : Y0;
				B(Dx - 3, Dy, G, Dx + 3, Dy, G + 6, Air);
				B(Dx - 4, Dy, G, Dx - 4, Dy, G + 7, Trim);
				B(Dx + 4, Dy, G, Dx + 4, Dy, G + 7, Trim);
				B(Dx - 4, Dy, G + 7, Dx + 4, Dy, G + 7, Trim);
				for (int32 x = X0 + 5; x < X1 - 2; x += 8) for (int32 y = Y0 + 5; y < Y1 - 2; y += 8) { Pt(x, y, G + H - 1, Lamp); }
			};
			// --- L'OSPEDALE: bianco, la croce rossa sul tetto e sulla porta, due file di letti ---
			Hall(-118, -34, -66, 4, 11, TileWhite, Acc, Tile, true);
			B(-94, -17, G + 12, -90, -13, G + 12, NeonRed);
			B(-100, -17, G + 12, -84, -13, G + 12, NeonRed);
			B(-94, -23, G + 12, -90, -7, G + 12, NeonRed);
			B(-93, 5, G + 8, -91, 5, G + 12, NeonRed);
			B(-94, 5, G + 9, -90, 5, G + 11, NeonRed);
			for (int32 x = -114; x <= -70; x += 6) { B(x, -32, G, x + 2, -28, G, TileWhite); B(x, -32, G + 1, x + 2, -28, G + 1, Cloth); Pt(x + 4, -32, G, Electronics); Pt(x + 4, -32, G + 1, ConsoleLit); }
			// --- LE CASERME: due camerate coi letti a castello ---
			for (const int32 X0 : { -180, -152 })
			{
				Hall(X0, -84, X0 + 23, 18, 9, WA, Acc, Fl, true);
				for (int32 y = -80; y <= 8; y += 5)
				{
					for (const int32 X : { X0 + 2, X0 + 18 }) { B(X, y, G, X + 3, y + 1, G, Plank); B(X, y, G + 1, X + 3, y + 1, G + 1, Cloth); B(X, y, G + 3, X + 3, y + 1, G + 3, Cloth); }
				}
			}
			// --- IL MERCATO: le bancarelle sotto le tende, la merce e le lampade ---
			B(62, -40, G - 1, 120, 10, G - 1, Tile);
			for (int32 r = 0; r < 3; ++r)
			for (int32 c = 0; c < 4; ++c)
			{
				const int32 X = 66 + c * 14, Y = -34 + r * 16;
				const uint8 Good = (uint8)(GoodsRed + (r * 4 + c) % 3);
				B(X, Y, G, X + 8, Y, G, Plank);
				for (int32 k = 0; k <= 8; k += 2) { Pt(X + k, Y, G + 1, (k % 4) ? Good : Crate); }
				for (const int32 Px : { X, X + 8 }) for (const int32 Py : { Y - 2, Y + 4 }) { B(Px, Py, G, Px, Py, G + 5, Plank); }
				for (int32 k = 0; k <= 8; ++k) { B(X + k, Y - 2, G + 6, X + k, Y + 4, G + 6, (k / 2) % 2 ? Cloth : Acc); }
				Pt(X + 4, Y + 1, G + 5, Lamp);
			}
			// --- IL DEPOSITO: la tettoia e i posti dei carri (i mezzi veri li mette MakeStartCamp) ---
			B(126, -84, G - 1, 180, 18, G - 1, ConcreteDark);
			for (int32 y = -84; y <= 18; y += 17)
			{
				B(128, y, G - 1, 178, y, G - 1, Hazard);
				for (const int32 X : { 128, 153, 178 }) { B(X, y, G, X, y, G + 9, Steel); Pt(X, y, G + 4, Acc); }
			}
			B(127, -85, G + 10, 179, 19, G + 10, WB);
			for (int32 y = -76; y <= 12; y += 17) for (const int32 X : { 140, 166 }) { B(X - 2, y, G + 9, X + 2, y, G + 9, Lamp); }
			// --- IL VIALE verso la piazza del governo: le aste con le bandiere e i due monumenti ---
			for (int32 y = -98; y <= -62; ++y) { B(-14, y, G - 1, 14, y, G - 1, (y % 4) ? Fl : WA); Pt(-15, y, G - 1, Acc); Pt(15, y, G - 1, Acc); }
			for (int32 y = -96; y <= -64; y += 8)
			for (const int32 S : { -1, 1 })
			{
				B(S * 18, y, G, S * 18, y, G + 14, Steel);
				B(S * 19, y, G + 9, S * 22, y, G + 14, WB);
				B(S * 19, y, G + 11, S * 22, y, G + 12, Acc);   // la fascia del colore della fazione
			}
			for (const int32 S : { -1, 1 })
			{
				const int32 X = S * 40, Y = -80;
				B(X - 7, Y - 7, G, X + 7, Y + 7, G + 1, WB);
				B(X - 5, Y - 5, G + 2, X + 5, Y + 5, G + 3, WA);
				const FVector C(CX + X + 0.5f, CY + Y + 0.5f, G + 24.f);
				if (F == 0)
				{
					// l'Occhio sul pilastro, che guarda la piazza
					B(X - 2, Y - 2, G + 4, X + 2, Y + 2, G + 16, Steel);
					St.Sphere(C, 8.f, [](const FVector& D, float L) -> uint8
					{
						const float Dot = L > 0.1f ? -D.Y / L : 0.f;
						if (L < 5.f) { return 0; }
						return Dot > 0.93f ? Pupil : (Dot > 0.72f ? NeonRed : EyeWhite);
					}, true);
				}
				else if (F == 1)
				{
					// la croce d'oro con l'aureola
					B(X - 1, Y - 1, G + 4, X + 1, Y + 1, G + 32, Gold);
					B(X - 8, Y - 1, G + 22, X + 8, Y + 1, G + 24, Gold);
					for (int32 i = 0; i < 48; ++i) { const float A = i * 2.f * PI / 48.f; Pt(X + FMath::RoundToInt(FMath::Cos(A) * 7.f), Y, G + 24 + FMath::RoundToInt(FMath::Sin(A) * 7.f), HaloGold); }
				}
				else
				{
					// l'uovo della regina, stretto fra gli artigli d'osso
					St.Sphere(C - FVector(0, 0, 8.f), 7.f, [](const FVector& D, float L) -> uint8 { return L < 5.f ? 0 : ((FMath::Abs(FMath::RoundToInt(D.Z)) % 4 == 0) ? NeonGreen : Flesh); }, true);
					for (int32 a = 0; a < 6; ++a)
					{
						const float A = a * PI / 3.f;
						const FVector Dr(FMath::Cos(A), FMath::Sin(A), 0.f), Bs(CX + X + 0.5f, CY + Y + 0.5f, (float)G + 2.f);
						St.Line(Bs + Dr * 5.f, Bs + Dr * 10.f + FVector(0, 0, 14.f), 1.2f, Bone, true);
						St.Line(Bs + Dr * 10.f + FVector(0, 0, 14.f), Bs + Dr * 4.f + FVector(0, 0, 26.f), 0.9f, Bone, true);
					}
				}
			}
		}
	}

	namespace
	{
		/**
		 * IL TUO BUNKER: cemento armato sepolto, grande (circa 45 x 30 m), il tetto a filo del suolo
		 * (sopra ci sta la nave). Stanze alte 5 m, porte di 3 m: ci si cammina comodi.
		 *   - al centro la SALA COMANDO (tavolo-mappa, consolle, schermo, divani)
		 *   - a ovest il DORMITORIO (nord) e la MENSA con la cucina (sud)
		 *   - a est l'ARMERIA (nord) e il POLIGONO DI TIRO (sud): sagome da colpire, per provare armi e poteri
		 *   - a sud il GARAGE: la jeep e il carro escono da una rampa larga che sale al suolo
		 *   - a nord la SALA MACCHINE con lo scalone che sale sul tetto, dentro una casetta, accanto alla nave
		 * Coordinate relative al centro; z assolute (F = primo voxel d'aria, T = ultimo).
		 */
		void Bunker(FStamp& St, const FPlace& P)
		{
			const int32 CX = P.Center.X, CY = P.Center.Y, G = P.Ground;
			const int32 F = P.Floor;        // G - 13
			const int32 T = F + 9;          // 5 m d'aria
			auto B = [&](int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 Ty) { Fill(St, CX + X0, CY + Y0, Z0, CX + X1, CY + Y1, Z1, Ty); };
			auto Pt = [&](int32 X, int32 Y, int32 Z, uint8 Ty) { St.Put(CX + X, CY + Y, Z, Ty, true); };

			// il guscio (due blocchi), il tetto a filo del suolo, l'aria dentro
			B(-47, -31, F - 2, 47, 31, G - 2, Concrete);
			B(-47, -31, G - 1, 47, 31, G - 1, ConcreteDark);
			B(-45, -29, F, 45, 29, T, Air);

			// pavimenti, soffitti e pareti esterne di ogni stanza
			auto Room = [&](int32 X0, int32 Y0, int32 X1, int32 Y1, uint8 Fa, uint8 Fb, uint8 Skirt, uint8 Wall, uint8 Band, uint8 Ceil)
			{
				for (int32 x = X0 - 1; x <= X1 + 1; ++x)
				for (int32 y = Y0 - 1; y <= Y1 + 1; ++y)
				{
					const bool bIn = x >= X0 && x <= X1 && y >= Y0 && y <= Y1;
					if (bIn)
					{
						Pt(x, y, F - 1, (((x + 100) / 2 + (y + 100) / 2) % 2) ? Fa : Fb);
						Pt(x, y, T + 1, Ceil);
						continue;
					}
					if (x != -46 && x != 46 && y != -30 && y != 30) { continue; }   // solo i muri del guscio
					for (int32 z = F; z <= T; ++z) { Pt(x, y, z, z == F ? Skirt : ((z == T || z == F + 6) ? Band : Wall)); }
				}
			};
			Room(-14, -14, 14, 14, Steel, Hull, ConcreteDark, Cladding, Hazard, Steel);          // sala comando
			Room(-45, 1, -16, 29, Carpet, Carpet, Plank, Wallpaper, Plank, Plank);              // dormitorio
			Room(-45, -29, -16, -1, Tile, TileWhite, Tile, TileWhite, Plank, Plank);           // mensa
			Room(16, 1, 45, 29, Steel, Steel, Steel, Cladding, Hazard, Steel);                  // armeria
			Room(16, -29, 45, -1, ConcreteDark, Concrete, ConcreteDark, Concrete, Hazard, Concrete);   // poligono
			Room(-14, -29, 14, -16, ConcreteDark, ConcreteDark, Hazard, Concrete, Hazard, Steel);      // garage
			Room(-14, 16, 14, 29, Steel, Steel, ConcreteDark, Cladding, Hazard, Steel);         // sala macchine

			// i muri interni (cemento) e le porte: 4 blocchi di larghezza, 6 di altezza (2 x 3 m)
			B(-15, -29, F, -15, 29, T, Concrete);
			B(15, -29, F, 15, 29, T, Concrete);
			B(-45, 0, F, -16, 0, T, Concrete);
			B(16, 0, F, 45, 0, T, Concrete);
			B(-14, -15, F, 14, -15, T, Concrete);
			B(-14, 15, F, 14, 15, T, Concrete);
			auto DoorX = [&](int32 X, int32 Y0, int32 Y1, int32 H)   // porta in un muro lungo Y (a x = X)
			{
				B(X, Y0, F, X, Y1, F + H - 1, Air);
				B(X, Y0 - 1, F, X, Y0 - 1, F + H, Steel);
				B(X, Y1 + 1, F, X, Y1 + 1, F + H, Steel);
				B(X, Y0, F + H, X, Y1, F + H, Hazard);
			};
			auto DoorY = [&](int32 Y, int32 X0, int32 X1, int32 H)   // porta in un muro lungo X (a y = Y)
			{
				B(X0, Y, F, X1, Y, F + H - 1, Air);
				B(X0 - 1, Y, F, X0 - 1, Y, F + H, Steel);
				B(X1 + 1, Y, F, X1 + 1, Y, F + H, Steel);
				B(X0, Y, F + H, X1, Y, F + H, Hazard);
			};
			DoorX(-15, 6, 9, 6);     // sala - dormitorio
			DoorX(-15, -9, -6, 6);   // sala - mensa
			DoorX(15, 6, 9, 6);      // sala - armeria
			DoorX(15, -9, -6, 6);    // sala - poligono
			DoorY(0, -33, -30, 6);   // dormitorio - mensa
			DoorY(0, 29, 32, 6);     // armeria - poligono
			DoorY(-15, -10, 10, 8);    // sala - garage (largo: ci passa il carro)
			DoorY(15, -3, 0, 6);     // sala - sala macchine

			// le luci al soffitto, a griglia (non sopra i muri)
			for (int32 x = -42; x <= 42; x += 6)
			for (int32 y = -26; y <= 26; y += 6)
			{
				if (FMath::Abs(FMath::Abs(x) - 15) <= 1 || FMath::Abs(y) <= 1 || FMath::Abs(FMath::Abs(y) - 15) <= 1) { continue; }
				Pt(x, y, T + 1, Lamp);
			}

			// --- LA SALA COMANDO ---
			for (const int32 PX : { -9, 9 })
			for (const int32 PY : { -9, 9 })
			{
				B(PX, PY, F, PX + 1, PY + 1, T, Steel);
				B(PX, PY, F, PX + 1, PY + 1, F, Hazard);
				B(PX, PY, T, PX + 1, PY + 1, T, Pipe);
			}
			B(-6, -5, F - 1, 6, 5, F - 1, Carpet);
			// il tavolo-mappa: gambe, piano, la mappa accesa
			for (const int32 LX : { -3, 3 }) for (const int32 LY : { -2, 2 }) { Pt(LX, LY, F, Steel); }
			B(-3, -2, F + 1, 3, 2, F + 1, Hull);
			B(-2, -1, F + 1, 2, 1, F + 1, ConsoleLit);
			// le consolle lungo la parete nord, gli schermi sopra (lo schermo video e' un oggetto, vedi Places)
			for (int32 x = -12; x <= 12; ++x)
			{
				if (x >= -5 && x <= 2) { continue; }   // il passaggio per la sala macchine
				Pt(x, 13, F, Electronics);
				Pt(x, 13, F + 1, (x % 3 == 0) ? ConsoleLit : Electronics);
				Pt(x, 14, F + 2, (x % 2) ? ConsoleLit : GlassDark);
				Pt(x, 14, F + 3, GlassDark);
			}
			// i divani a ovest e a est, verso il tavolo, con le lampade
			for (const int32 SX : { -12, 12 })
			{
				B(SX, -4, F, SX, 4, F + 1, Sofa);
				B(SX + (SX < 0 ? 1 : -1), -4, F, SX + (SX < 0 ? 1 : -1), 4, F, Sofa);
				Pt(SX, 6, F, Plank);
				Pt(SX, 6, F + 1, LampShade);
			}

			// --- IL DORMITORIO ---
			for (const int32 BX : { -43, -37, -31, -25 })
			{
				for (const int32 C : { BX, BX + 3 }) { B(C, 26, F, C, 26, F + 5, Steel); B(C, 29, F, C, 29, F + 5, Steel); }
				B(BX, 26, F, BX + 3, 29, F, Plank);
				B(BX, 26, F + 1, BX + 3, 29, F + 1, Cloth);
				B(BX, 26, F + 3, BX + 3, 29, F + 3, Plank);
				B(BX, 26, F + 4, BX + 3, 29, F + 4, Cloth);
			}
			for (int32 y = 3; y <= 20; ++y) { B(-45, y, F, -45, y, F + 4, (y % 2) ? Steel : RustMetal); }
			B(-24, 3, F, -20, 4, F, Plank);
			Pt(-22, 3, F + 1, LampShade);
			Pt(-21, 3, F + 1, Electronics);
			B(-36, 10, F - 1, -26, 18, F - 1, Cloth);   // il tappeto

			// --- LA MENSA ---
			B(-45, -27, F, -45, -5, F, TileWhite);       // il bancone lungo la parete ovest
			for (int32 y = -25; y <= -7; y += 6) { Pt(-45, y, F, Hob); }
			B(-45, -27, F + 3, -45, -5, F + 3, Plank);   // le mensole
			for (int32 y = -27; y <= -5; y += 2) { Pt(-45, y, F + 4, (y % 4 == 1) ? GoodsRed : ((y % 3) ? GoodsYellow : GoodsBlue)); }
			B(-44, -28, F, -43, -28, F + 4, TileWhite);  // il frigo
			for (const int32 TY : { -20, -10 })          // due tavoloni con le panche
			{
				B(-36, TY - 1, F, -24, TY + 1, F, Plank);
				B(-36, TY - 1, F + 1, -24, TY + 1, F + 1, Plank);
				B(-36, TY - 3, F, -24, TY - 3, F, Plank);
				B(-36, TY + 3, F, -24, TY + 3, F, Plank);
			}

			// --- L'ARMERIA ---
			for (int32 y = 3; y <= 26; ++y)
			{
				Pt(45, y, F + 1, (y % 2) ? RustMetal : Steel);
				Pt(45, y, F + 2, (y % 3) ? Steel : RustMetal);
				Pt(45, y, F + 3, RustMetal);
			}
			for (int32 i = 0; i < 6; ++i) { Pt(40 - i, 3, F, (i % 2) ? Crate : CrateMil); }
			Pt(40, 3, F + 1, CrateMil);
			Pt(38, 3, F + 1, Crate);
			B(20, 29, F, 30, 29, F, Plank);              // il banco da lavoro
			for (int32 x = 21; x <= 29; x += 2) { Pt(x, 29, F + 1, (x % 4 == 1) ? Electronics : ConsoleLit); }
			B(20, 29, F + 4, 30, 29, F + 4, Pipe);
			B(34, 22, F, 40, 27, F + 2, Hull);          // il generatore
			B(34, 22, F + 2, 40, 27, F + 2, Hazard);
			B(37, 25, F + 3, 37, 25, T, Pipe);
			Pt(34, 24, F + 1, NeonGreen);
			Pt(34, 23, F + 1, NeonRed);

			// --- IL POLIGONO DI TIRO ---
			B(20, -27, F, 20, -3, F + 1, Plank);         // il bancone da cui si spara
			for (int32 y = -27; y <= -3; y += 4) { B(20, y, F + 2, 20, y, F + 3, Steel); }
			B(44, -28, F, 45, -2, F + 3, Sand);         // i sacchi dietro le sagome
			for (int32 i = 0; i < 5; ++i)                // le sagome: un cartellone con il centro rosso
			{
				const int32 Y = -25 + i * 5, X = 34 + (i % 2) * 6;
				B(X, Y - 1, F, X, Y + 1, F + 4, Plank);
				B(X, Y, F + 2, X, Y, F + 3, NeonRed);
				Pt(X, Y - 1, F + 5, Hazard);
			}
			B(24, -2, F, 26, -2, F, CrateMil);           // munizioni

			// --- IL GARAGE ---
			for (int32 x = -12; x <= 12; x += 6) { B(x, -29, F - 1, x, -16, F - 1, Hazard); }   // le righe dei posti
			for (int32 y = -28; y <= -18; y += 2) { Pt(-14, y, F + 2, (y % 4) ? Pipe : Steel); }
			B(10, -18, F - 1, 11, -17, F - 1, Oil);
			// il portone e la rampa che sale verso sud, in trincea, fino al suolo
			B(-10, -31, F, 10, -30, F + 7, Air);
			B(-11, -31, F, -11, -30, F + 8, Steel);
			B(11, -31, F, 11, -30, F + 8, Steel);
			B(-10, -30, F + 8, 10, -30, F + 8, Hazard);
			for (int32 j = 0; j <= 28; ++j)
			{
				const int32 Y = -32 - j;
				const int32 Fl = FMath::Min(F - 1 + (j + 1) / 2, G - 1);
				B(-12, Y, F - 2, -11, Y, G, Concrete);
				B(11, Y, F - 2, 12, Y, G, Concrete);
				Pt(-11, Y, G, Hazard);
				Pt(11, Y, G, Hazard);
				B(-10, Y, F - 2, 10, Y, Fl, Concrete);
				B(-10, Y, Fl, 10, Y, Fl, (FMath::Abs(Y) % 2) ? ConcreteDark : Concrete);
				Pt(-10, Y, Fl, Hazard);
				Pt(10, Y, Fl, Hazard);
				B(-10, Y, Fl + 1, 10, Y, G + 14, Air);
				if (j % 6 == 3) { Pt(-11, Y, (Fl + G) / 2 + 2, Lamp); Pt(11, Y, (Fl + G) / 2 + 2, Lamp); }
			}

			// --- LA SALA MACCHINE E LO SCALONE PER IL TETTO ---
			B(-12, 17, F, -6, 21, F + 3, Hull);          // il gruppo elettrogeno
			B(-12, 17, F + 3, -6, 21, F + 3, Hazard);
			for (int32 x = -11; x <= -7; x += 2) { Pt(x, 17, F + 1, (x % 4 == 1) ? NeonGreen : ConsoleLit); }
			B(-9, 19, F + 4, -9, 19, T, Pipe);
			B(-4, 17, F, 12, 17, F, Pipe);
			// il buco nel solaio sopra la parte alta dello scalone (prima dei gradini: non li deve mangiare)
			B(-4, 26, T + 1, 13, 29, G - 1, Air);
			// lo scalone: 13 gradini larghi 4, profondi 2, da F a G-1 lungo +X
			for (int32 k = 0; k <= 12; ++k)
			{
				const int32 X0 = -12 + 2 * k;
				B(X0, 26, F - 1, X0 + 1, 29, F + k, Concrete);
				B(X0, 26, F + k, X0 + 1, 29, F + k, (k % 2) ? Steel : Hazard);
				Pt(X0, 25, F + k + 1, Steel);                 // il corrimano
			}
			B(14, 26, F - 1, 14, 29, G - 1, Concrete);       // il pianerottolo, gia' al livello del tetto
			// la casetta sul tetto che copre lo scalone; la porta a sud, verso la nave
			B(-5, 24, G, 16, 31, G + 6, Concrete);
			B(-4, 25, G, 15, 30, G + 5, Air);
			B(-5, 24, G + 6, 16, 31, G + 6, ConcreteDark);
			B(10, 24, G, 14, 24, G + 4, Air);
			B(9, 24, G, 9, 24, G + 5, Steel);
			B(15, 24, G, 15, 24, G + 5, Steel);
			B(10, 24, G + 5, 14, 24, G + 5, Hazard);
			Pt(12, 25, G + 5, Lamp);
			Pt(2, 28, G + 5, Lamp);

			// sul tetto: prese d'aria e l'antenna, agli angoli (fuori dalla piattaforma della nave)
			for (const int32 VX : { -42, -36, 36, 42 }) { B(VX, -26, G, VX + 1, -25, G + 1, Pipe); Pt(VX, -26, G + 2, RustMetal); }
			B(42, 26, G, 42, 26, G + 18, Steel);
			for (int32 z = G + 6; z <= G + 16; z += 4) { B(41, 26, z, 43, 26, z, RustMetal); }
			Pt(42, 26, G + 19, NeonRed);

			// --- LA FAZIONE: il colore sul bordo del tetto, sulle piazzole e sulle torri ---
			const uint8 Acc = P.Faction == 1 ? HaloGold : (P.Faction == 2 ? NeonGreen : NeonRed);
			const uint8 Acc2 = P.Faction == 1 ? Marble : (P.Faction == 2 ? Moss : ConcreteDark);
			B(-47, -31, G - 1, 47, -31, G - 1, Acc);
			B(-47, 31, G - 1, 47, 31, G - 1, Acc);
			B(-47, -31, G - 1, -47, 31, G - 1, Acc);
			B(47, -31, G - 1, 47, 31, G - 1, Acc);

			// --- IL PIAZZALE DELLE NAVI, a nord: 9 piazzole (FGenerator::BasePad), ogni nave al suo posto ---
			B(-101, 34, G - 5, 101, 121, G - 2, Concrete);
			B(-101, 34, G - 1, 101, 121, G - 1, Concrete);
			B(-101, 34, G, 101, 121, G + 26, Air);
			for (int32 Pad = 0; Pad < FGenerator::NumBasePads; ++Pad)
			{
				const FIntPoint C = FGenerator::BasePad(P, Pad) - P.Center;
				const int32 X0 = C.X - 32, X1 = C.X + 31, Y0 = C.Y - 12, Y1 = C.Y + 11;
				B(X0 + 1, Y0 + 1, G - 1, X1 - 1, Y1 - 1, G - 1, Acc2);
				B(X0, Y0, G - 1, X1, Y0, G - 1, Acc);
				B(X0, Y1, G - 1, X1, Y1, G - 1, Acc);
				B(X0, Y0, G - 1, X0, Y1, G - 1, Acc);
				B(X1, Y0, G - 1, X1, Y1, G - 1, Acc);
				for (const int32 LX : { X0, X1 }) for (const int32 LY : { Y0, Y1 }) { Pt(LX, LY, G, Lamp); }
				// il numero della piazzola: tanti puntini quante e' (1..9), a ovest
				for (int32 k = 0; k <= Pad; ++k) { Pt(X0 + 3 + (k % 3) * 2, Y0 + 4 + (k / 3) * 2, G - 1, Hazard); }
				// la linea gialla al centro, dove si posa la chiglia
				for (int32 x = X0 + 6; x <= X1 - 6; x += 4) { Pt(x, C.Y, G - 1, Hazard); }
			}
			// le torri della fazione agli angoli del piazzale, e quella grande in fondo
			for (const int32 TX : { -101, 101 })
			for (const int32 TY : { 34, 121 })
			{
				B(TX, TY, G, TX, TY, G + 12, Steel);
				Pt(TX, TY, G + 13, Acc);
				Pt(TX, TY, G + 14, Lamp);
			}
			if (P.BaseIndex == 0) { CapitalPort(St, P); }   // (Manu) la base principale sta nella capitale: hangar, torre, ospedale, mercato
			else
			{
				B(-4, 124, G - 3, 4, 127, G + 30, Cladding);
				B(-3, 125, G + 24, 3, 126, G + 28, Acc);
				B(-4, 124, G + 31, 4, 127, G + 31, Acc);
				Pt(0, 125, G + 32, Lamp);
			}
		}
	}

	static std::atomic<int32> GHomeFaction{ 0 };
	void FGenerator::SetHomeFaction(int32 F) { GHomeFaction = FMath::Clamp(F, 0, 2); }
	int32 FGenerator::GetHomeFaction() { return GHomeFaction; }

	FIntPoint FGenerator::BasePad(const FPlace& Base, int32 Pad)
	{
		// il piazzale a nord del bunker: 3 file da 3 piazzole (64 x 24 voxel), la nave lunga X
		Pad = ((Pad % NumBasePads) + NumBasePads) % NumBasePads;
		return FIntPoint(Base.Center.X + (Pad % 3 - 1) * 66, Base.Center.Y + 52 + (Pad / 3) * 26);
	}

	bool FGenerator::HomeBunker(FPlace& Out) const
	{
		TArray<FPlace> All;
		FactionBases(All);
		const int32 F = GHomeFaction;
		for (const FPlace& B : All) { if (B.Faction == F && B.BaseIndex == 0) { Out = B; return true; } }
		for (const FPlace& B : All) { if (B.BaseIndex == 0) { Out = B; return true; } }
		return false;
	}

	void FGenerator::FactionBases(TArray<FPlace>& Out) const
	{
		static FRWLock Lock;
		static TMap<uint32, TArray<FPlace>> Cache;
		{
			FReadScopeLock R(Lock);
			if (const TArray<FPlace>* Hit = Cache.Find(Seed)) { Out = *Hit; return; }
		}
		TArray<FPlace> Found;
		FCity Home;
		if (CityInCell(0, 0, Home))
		{
			const FIntPoint S = ShipSite(0);
			// (Manu) LA BASE PRINCIPALE STA NELLA CAPITALE della fazione, accanto alla piazza del governo
			for (int32 Fac = 0; Fac < 3; ++Fac)
			{
				const FCity& Cap = WarCities(Fac == 1 ? 3 : (Fac == 2 ? 8 : 0))[0];
				FPlace P;
				P.Type = EPlace::Bunker;
				P.Center = CapitalBaseCenter(Cap);
				P.Ground = Cap.Ground;
				P.Floor = P.Ground - 13;
				P.Radius = 150;
				P.Seed = Hash(P.Center.X, P.Center.Y, Seed ^ 0xB0Bu);
				P.Id = PlaceId(EPlace::Bunker, P.Center);
				P.bStart = true;
				P.Faction = (uint8)Fac;
				P.BaseIndex = 0;
				Found.Add(P);
			}
			// la seconda base molto piu' lontano
			for (int32 Base = 1; Base < 2; ++Base)
			for (int32 Fac = 0; Fac < 3; ++Fac)
			{
				bool bDone = false;
				for (int32 Ring = 0; Ring < 12 && !bDone; ++Ring)
				for (int32 a = 0; a < 16 && !bDone; ++a)
				{
					// PIANETI DI FAZIONE (PIANETI.md): i Seguaci attorno alla citta' di Terra, i Fedeli su CORONA, gli Fnord su OSSARIO
					const int32 HomePl = Fac == 1 ? 3 : (Fac == 2 ? 8 : 0);
					const int32 HX = HomePl == 0 ? Home.Center.X : (int32)(PlanetCenterX(HomePl) / VoxelSize) + 900;
					const int32 HY = HomePl == 0 ? Home.Center.Y : -700;
					const float Ang = (HomePl == 0 ? -HALF_PI + Fac * (2.f * PI / 3.f) : 0.f) + Base * 0.5f + ((a % 2) ? 1.f : -1.f) * ((a + 1) / 2) * (PI / 8.f);
					const float D = (HomePl == 0 ? Home.Radius + 110.f : 120.f) + Ring * 45.f + Base * 1100.f;
					const int32 X = HX + FMath::RoundToInt(FMath::Cos(Ang) * D);
					const int32 Y = HY + FMath::RoundToInt(FMath::Sin(Ang) * D);
					int32 G = 0;
					if (!PlaceOk(X, Y, 62, G)) { continue; }
					bool bClear = true;
					for (int32 cy = FloorDiv(Y, PlaceCell) - 1; cy <= FloorDiv(Y, PlaceCell) + 1 && bClear; ++cy)
					for (int32 cx = FloorDiv(X, PlaceCell) - 1; cx <= FloorDiv(X, PlaceCell) + 1 && bClear; ++cx)
					{
						FPlace O;
						if (PlaceInCell(cx, cy, O) && FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < O.Radius + ((O.Type == EPlace::BanditOutpost || O.Type == EPlace::BanditFort || O.Type == EPlace::CelestialBase) ? 300.f : 170.f)) { bClear = false; }   // i covi ostili ben oltre la zona sicura
					}
					for (const FPlace& O : Found) { if (FVector2f(O.Center.X - X, O.Center.Y - Y).Size() < 450.f) { bClear = false; } }
					if (!bClear || FVector2f(S.X - X, S.Y - Y).Size() < 220.f) { continue; }
					FPlace P;
					P.Type = EPlace::Bunker;
					P.Center = FIntPoint(X, Y);
					P.Ground = FMath::Max(G, WaterLevel + 16);
					P.Floor = P.Ground - 13;
					P.Radius = 150;   // il bunker e, a nord, il piazzale delle navi: tutto spianato
					P.Seed = Hash(X, Y, Seed ^ 0xB0Bu);
					P.Id = PlaceId(EPlace::Bunker, P.Center);
					P.bStart = true;
					P.Faction = (uint8)Fac;
					P.BaseIndex = (uint8)Base;
					Found.Add(P);
					bDone = true;
				}
			}
		}
		{
			FWriteScopeLock W(Lock);
			Cache.Add(Seed, Found);
		}
		Out = Found;
	}

	// ------------------------------------------------------------------
	// Il grattacielo nella radura: piani di 4 m, una scala a rampe che sale fino al tetto,
	// finestre rotte e qualcuna ancora accesa, un angolo crollato, rampicanti, casse ai piani
	// ------------------------------------------------------------------
	static void Skyscraper(FStamp& St, const FPlace& P)
	{
		const int32 W = 18 + (int32)(P.Seed % 3u) * 2;   // 18..22 voxel di lato
		const int32 X0 = P.Center.X - W / 2, Y0 = P.Center.Y - W / 2;
		if (X0 + W + 3 < St.X0 || X0 - 3 >= St.X0 + ChunkSize || Y0 + W + 3 < St.Y0 || Y0 - 3 >= St.Y0 + ChunkSize) { return; }
		const int32 G = P.Ground;
		constexpr int32 Fl = 8;
		const int32 NF = FMath::Max(3, P.Floor / Fl);
		const uint8 Wall = ((P.Seed >> 4) % 3u == 0) ? ConcreteDark : Concrete;
		const uint8 Trim = ((P.Seed >> 6) % 2u) ? Steel : RustMetal;
		const int32 Door = (int32)((P.Seed >> 9) % 4u);   // il lato dell'ingresso
		// l'angolo crollato: dalla parte opposta alla scala (che sta all'angolo x0,y0)
		auto Cut = [&](int32 lx, int32 ly) -> int32
		{
			const float Over = FMath::Max(0.f, (lx + ly) - W * 1.05f);
			const float N = Hash01(Hash(X0 + lx / 2, Y0 + ly / 2, P.Seed ^ 0xC07u));
			return Over > 0.f ? FMath::RoundToInt(Over * (2.2f + N * 1.6f) + N * 3.f) : 0;
		};
		for (int32 y = Y0 - 2; y <= Y0 + W + 1; ++y)
		for (int32 x = X0 - 2; x <= X0 + W + 1; ++x)
		{
			if (x < St.X0 || x >= St.X0 + ChunkSize || y < St.Y0 || y >= St.Y0 + ChunkSize) { continue; }
			const int32 lx = x - X0, ly = y - Y0;
			const bool bIn = lx >= 0 && ly >= 0 && lx < W && ly < W;
			// il marciapiede attorno, crepato
			if (!bIn)
			{
				St.Put(x, y, G - 1, Hash01(Hash(x, y, P.Seed)) < 0.2f ? Rubble : Wall, true);
				continue;
			}
			const bool bEdge = lx == 0 || ly == 0 || lx == W - 1 || ly == W - 1;
			const bool bCorner = (lx == 0 || lx == W - 1) && (ly == 0 || ly == W - 1);
			const bool bCol = bCorner || (bEdge && (((ly == 0 || ly == W - 1) && lx % 4 == 0) || ((lx == 0 || lx == W - 1) && ly % 4 == 0)));
			const int32 Top = NF * Fl - Cut(lx, ly) + (bCol ? 3 : 0);
			// i rampicanti: salgono dalla radura lungo la facciata
			const float VineN = Hash01(Hash(x / 2, y / 2, P.Seed ^ 0x77u));
			const int32 VineTop = VineN < 0.45f ? FMath::RoundToInt(6.f + VineN * 60.f) : -1;
			St.Put(x, y, G - 1, Wall, true);
			for (int32 rz = 0; rz <= Top && G + rz < WorldHeight - 1; ++rz)
			{
				const int32 z = G + rz;
				const int32 fz = rz % Fl;
				uint8 T = Air;
				if (fz == Fl - 1) { T = (bEdge && fz == Fl - 1) ? Trim : Wall; }   // i solai, bordati di ferro
				else if (bEdge)
				{
					if (bCol) { T = Wall; }
					else if (fz == 0) { T = Wall; }
					else
					{
						// le finestre: vetro scuro, qualcuna rotta (aria), qualcuna ancora accesa
						const float R = Hash01(Hash3(x, y, z / 2, P.Seed));
						T = R < 0.45f ? Air : (R < 0.58f ? WindowLit : GlassDark);
						if (fz == 6) { T = Wall; }
					}
					if (T == Wall && rz < VineTop && Hash01(Hash3(x, y, z, P.Seed ^ 0x51u)) < 0.7f) { T = (rz % 3 == 0) ? LeafDark : Moss; }
				}
				else
				{
					// le colonne interne
					const bool bInnerCol = (lx == W / 2 + 2 || lx == W - 5) && (ly == W / 2 + 2 || ly == W - 5);
					if (bInnerCol) { T = Wall; }
				}
				St.Put(x, y, z, T, true);
			}
			// l'ingresso al piano terra: largo 4, alto 5
			const int32 Mid = W / 2;
			const bool bDoor = (Door == 0 && ly == 0 && FMath::Abs(lx - Mid) <= 2) || (Door == 1 && ly == W - 1 && FMath::Abs(lx - Mid) <= 2)
				|| (Door == 2 && lx == W - 1 && FMath::Abs(ly - Mid) <= 2) || (Door == 3 && ly == 0 && lx >= W - 7 && lx <= W - 3);
			if (bDoor) { for (int32 rz = 0; rz <= 4; ++rz) { St.Put(x, y, G + rz, Air, true); } }
		}
		// la scala a rampe nell'angolo (x0, y0): rampa A lungo +x (y 1..2), pianerottolo (x 10), rampa B lungo -x (y 4..5),
		// pianerottolo (x 1) al piano dopo. Il solaio sopra la scala e' aperto.
		for (int32 k = 0; k < NF; ++k)
		{
			const int32 S = G + k * Fl;   // dove si cammina al piano k
			// il buco nel solaio sopra le rampe
			Fill(St, X0 + 2, Y0 + 1, S + Fl - 1, X0 + 10, Y0 + 5, S + Fl - 1, Air);
			for (int32 j = 0; j < 8; ++j)
			{
				const int32 HA = S + 1 + j / 2;              // in piedi sulla rampa A
				const int32 HB = S + 5 + j / 2;              // in piedi sulla rampa B
				const int32 XA = X0 + 2 + j, XB = X0 + 9 - j;
				Fill(St, XA, Y0 + 1, HA - 2, XA, Y0 + 2, HA - 1, Wall);
				Fill(St, XA, Y0 + 1, HA, XA, Y0 + 2, FMath::Min(HA + 4, S + Fl + 3), Air);
				Fill(St, XB, Y0 + 4, HB - 2, XB, Y0 + 5, HB - 1, (j % 2) ? Wall : ConcreteDark);
				Fill(St, XB, Y0 + 4, HB, XB, Y0 + 5, HB + 4, Air);
			}
			// il pianerottolo a meta' (x 10) e il muretto fra le due rampe
			Fill(St, X0 + 10, Y0 + 1, S + 3, X0 + 10, Y0 + 5, S + 4, Wall);
			Fill(St, X0 + 10, Y0 + 1, S + 5, X0 + 10, Y0 + 5, S + 9, Air);
			Fill(St, X0 + 2, Y0 + 3, S, X0 + 9, Y0 + 3, S + Fl - 2, Trim);
			// la parete della scala, con la porta sul piano
			Fill(St, X0 + 1, Y0 + 6, S, X0 + 11, Y0 + 6, S + Fl - 2, Wall);
			Fill(St, X0 + 11, Y0 + 1, S, X0 + 11, Y0 + 5, S + Fl - 2, Wall);
			Fill(St, X0 + 1, Y0 + 6, S, X0 + 3, Y0 + 6, S + 4, Air);
			// le casse e qualche mobile d'ufficio sul piano
			const uint32 HF = Hash(k, (int32)P.Seed, 0xF100u);
			for (int32 c = 0; c < 2; ++c)
			{
				const int32 cx = X0 + 3 + (int32)(Hash01(HF * (c + 3u)) * (W - 6));
				const int32 cy = Y0 + 8 + (int32)(Hash01(HF * (c + 7u)) * (W - 10));
				if (Hash01(HF * (c + 11u)) < 0.75f) { St.Put(cx, cy, S, c == 0 ? Crate : CrateMil, true); }
			}
			for (int32 d = 0; d < 3; ++d)
			{
				const int32 dx = X0 + 13 + d * 2, dy = Y0 + 3 + (int32)(Hash01(HF * (d + 17u)) * 3.f);
				if (dx < X0 + W - 1) { St.Put(dx, dy, S, Hash01(HF * (d + 23u)) < 0.5f ? Plank : Electronics, true); }
			}
			// un pezzo di solaio crollato (lontano dalla scala)
			if (k > 0 && Hash01(HF * 29u) < 0.35f)
			{
				const FVector C(X0 + W - 6 + Hash01(HF * 31u) * 3.f, Y0 + W - 6 + Hash01(HF * 37u) * 3.f, S - 1);
				St.Sphere(C, 2.5f + Hash01(HF * 41u) * 2.f, [](const FVector&, float) { return (uint8)Air; }, true);
			}
		}
		// il tetto: il parapetto, l'antenna con la luce rossa
		const int32 Roof = G + NF * Fl;
		for (int32 i = 0; i < W; ++i)
		{
			for (const FIntPoint& E : { FIntPoint(X0 + i, Y0), FIntPoint(X0 + i, Y0 + W - 1), FIntPoint(X0, Y0 + i), FIntPoint(X0 + W - 1, Y0 + i) })
			{
				const int32 lx = E.X - X0, ly = E.Y - Y0;
				if (Cut(lx, ly) == 0) { St.Put(E.X, E.Y, Roof, Trim, true); }
			}
		}
		const int32 AX = X0 + 5, AY = Y0 + W - 5;
		if (Cut(5, W - 5) == 0)
		{
			for (int32 z = Roof; z < FMath::Min(Roof + 14, WorldHeight - 2); ++z) { St.Put(AX, AY, z, z == Roof + 13 ? NeonRed : RustMetal, true); }
		}
		// le travi scoperte nell'angolo crollato e le macerie ai piedi
		for (int32 i = 0; i < 6; ++i)
		{
			const uint32 HH = Hash(i, (int32)P.Seed, 0xBEA4u);
			const int32 bx = X0 + W - 1 - (int32)(Hash01(HH) * 5.f), by = Y0 + W - 1 - (int32)(Hash01(HH * 3u) * 5.f);
			const int32 bz = G + Fl * (2 + (int32)(Hash01(HH * 5u) * (NF - 2)));
			for (int32 d = 0; d < 4; ++d) { St.Put(bx + d, by, bz, RustMetal, false); }
		}
		for (int32 i = 0; i < 10; ++i)
		{
			const uint32 HH = Hash(i, (int32)P.Seed, 0xD3B7u);
			const FVector C(X0 + W + Hash01(HH) * 6.f - 2.f, Y0 + W + Hash01(HH * 3u) * 6.f - 2.f, G);
			St.Sphere(C, 1.5f + Hash01(HH * 5u) * 2.f, [Wall](const FVector& D, float) { return (uint8)(D.Z >= 0.f ? (D.X > 0 ? Rubble : Wall) : 0); });
		}
	}

	// ------------------------------------------------------------------
	// Il monolito: una piazza nera ad anelli e, sopra, una geometria che non ha senso
	// (i solidi sospesi li aggiunge AEyeTerraPlaces: qui c'e' la pietra)
	// ------------------------------------------------------------------
	static void Monolith(FStamp& St, const FPlace& P)
	{
		const int32 R = P.Radius;
		if (P.Center.X + R < St.X0 || P.Center.X - R >= St.X0 + ChunkSize || P.Center.Y + R < St.Y0 || P.Center.Y - R >= St.Y0 + ChunkSize) { return; }
		const int32 G = P.Ground;
		const int32 Kind = (int32)(P.Seed % 3u);
		// la piazza: anelli di vetro fuso nel basalto, il pozzo di cristallo al centro
		for (int32 y = P.Center.Y - R; y <= P.Center.Y + R; ++y)
		for (int32 x = P.Center.X - R; x <= P.Center.X + R; ++x)
		{
			const float D = FVector2f(x - P.Center.X, y - P.Center.Y).Size();
			if (D > R - 4) { continue; }
			const bool bRing = FMath::Abs(FMath::Fmod(D, 5.f) - 2.5f) < 0.55f;
			St.Put(x, y, G - 1, D < 2.5f ? Crystal : (bRing ? FusedGlass : DarkRock), true);
			if (D < 9.f && D >= 2.5f) { St.Put(x, y, G, DarkRock, true); }
		}
		// gli obelischi: neri, storti, ognuno pende in un verso diverso, la cima d'oro
		const int32 NO = 5 + (int32)((P.Seed >> 5) % 4u);
		for (int32 i = 0; i < NO; ++i)
		{
			const uint32 HH = Hash(i, (int32)P.Seed, 0x0BE1u);
			const float Ang = (i + Hash01(HH) * 0.4f) * 2.f * PI / NO;
			const float Rad = 15.f + Hash01(HH * 3u) * 8.f;
			const int32 OH = 16 + (int32)(Hash01(HH * 5u) * (Kind == 1 ? 34.f : 24.f));
			const float TX = (Hash01(HH * 7u) - 0.5f) * 0.5f, TY = (Hash01(HH * 11u) - 0.5f) * 0.5f;
			const int32 S = (i % 2) ? 2 : 3;
			const float BX = P.Center.X + FMath::Cos(Ang) * Rad, BY = P.Center.Y + FMath::Sin(Ang) * Rad;
			for (int32 rz = 0; rz < OH; ++rz)
			{
				const int32 OX = FMath::FloorToInt(BX + TX * rz), OY = FMath::FloorToInt(BY + TY * rz);
				const int32 Sz = rz > OH - 4 ? 1 : S;
				for (int32 dy = 0; dy < Sz; ++dy)
				for (int32 dx = 0; dx < Sz; ++dx)
				{
					const bool bSeam = (dx == 0 && dy == 0 && rz % 5 == 2);
					St.Put(OX + dx, OY + dy, G + rz, rz >= OH - 1 ? IrisGold : (bSeam ? NeonRed : Pupil), true);
				}
			}
		}
		switch (Kind)
		{
		case 0:
		{
			// un cubo nero sospeso a 8 m, perfetto, che non cade (finche' non lo colpisci)
			const int32 C = 4;
			Fill(St, P.Center.X - C, P.Center.Y - C, G + 16, P.Center.X + C - 1, P.Center.Y + C - 1, G + 16 + 2 * C - 1, Pupil);
			Fill(St, P.Center.X - C + 1, P.Center.Y - C, G + 16 + C - 1, P.Center.X + C - 2, P.Center.Y - C, G + 16 + C, NeonRed);
			break;
		}
		case 1:
		{
			// l'anello: un cerchio in piedi, alto 22 m, che non porta da nessuna parte
			const float RR = 11.f;
			for (int32 i = 0; i < 160; ++i)
			{
				const float A = i * 2.f * PI / 160.f;
				const int32 X = P.Center.X + FMath::RoundToInt(FMath::Cos(A) * RR);
				const int32 Z = G + 13 + FMath::RoundToInt(FMath::Sin(A) * RR);
				for (int32 t = -1; t <= 1; ++t) { St.Put(X, P.Center.Y + t, Z, (i % 20 == 0) ? IrisGold : Marble, true); }
			}
			break;
		}
		default:
		{
			// la piramide rovesciata: sta in piedi sulla punta, sopra il pozzo
			for (int32 L = 0; L < 9; ++L)
			{
				const int32 Hf = L;
				Fill(St, P.Center.X - Hf, P.Center.Y - Hf, G + 2 + L, P.Center.X + Hf, P.Center.Y + Hf, G + 2 + L, (L % 3 == 2) ? FusedGlass : Pupil);
			}
			break;
		}
		}
	}

	// ------------------------------------------------------------------
	// IL FRONTE DI TRINCEA: due trincee a zig-zag, i sacchetti, i reticolati, i crateri, i fortini
	// ------------------------------------------------------------------
	static void Front(FStamp& St, const FPlace& P)
	{
		using namespace FrontShape;
		const int32 G = P.Ground;   // il primo voxel d'aria sopra il terreno spianato
		const int32 R = P.Radius;
		const int32 XA = FMath::Max(P.Center.X - R, St.X0), XB = FMath::Min(P.Center.X + R, St.X0 + ChunkSize - 1);
		const int32 YA = FMath::Max(P.Center.Y - R, St.Y0), YB = FMath::Min(P.Center.Y + R, St.Y0 + ChunkSize - 1);
		if (XA > XB || YA > YB) { return; }
		static const float Comms[] = { -44.f, 0.f, 44.f };
		for (int32 y = YA; y <= YB; ++y)
		for (int32 x = XA; x <= XB; ++x)
		{
			float U, V;
			ToLocal(P, x + 0.5f, y + 0.5f, U, V);
			if (FMath::Abs(U) > R || FMath::Abs(V) > R) { continue; }
			const uint32 HH = Hash(x, y, P.Seed ^ 0x7E1u);
			// la terra di nessuno: fango bruciato, reticolati, ossa
			if (FMath::Abs(V) < LineOff - 6 && FMath::Abs(U) < HalfLen + 6)
			{
				if (Hash01(HH) < 0.4f) { St.Put(x, y, G - 1, Hash01(HH * 7u) < 0.5f ? Scorched : Ash, true); }
				const float WireD = FMath::Abs(FMath::Abs(V) - 17.f);
				if (WireD < 0.6f && FMath::Abs(U) < HalfLen)
				{
					const bool bPost = FMath::Abs(FMath::Fmod(U + 400.f, 6.f) - 3.f) < 0.55f;
					if (bPost) { St.Put(x, y, G, RustMetal, true); St.Put(x, y, G + 1, RustMetal, true); }
					else if (Hash01(HH * 3u) < 0.75f) { St.Put(x, y, G + (Hash01(HH * 11u) < 0.5f ? 1 : 0), Rail, true); }
				}
				else if (Hash01(HH * 5u) < 0.012f) { St.Put(x, y, G, Bone, true); }
				else if (Hash01(HH * 9u) < 0.004f)
				{
					// un tronco bruciato
					const int32 Hh = 2 + (int32)(Hash01(HH * 13u) * 5.f);
					for (int32 z = G; z < G + Hh; ++z) { St.Put(x, y, z, Bark, true); }
				}
			}
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const float Sg = Side == 0 ? -1.f : 1.f;
				const float D = (V - LineV(U, Side)) * Sg;   // > 0 dietro la trincea, < 0 verso il nemico
				const bool bRun = FMath::Abs(U) <= HalfLen;
				// i camminamenti: dalla trincea all'indietro, larghi 3
				bool bComm = false, bCommWall = false;
				for (float C : Comms)
				{
					bComm |= FMath::Abs(U - C) <= 1.2f && D >= 0.f && D <= 26.f;
					bCommWall |= FMath::Abs(U - C) <= 2.2f && D >= 0.f && D <= 27.f;
				}
				// il fortino di cemento dietro la trincea
				const float PU = U - PillboxU(Side);
				if (FMath::Abs(PU) <= 4.5f && D >= 5.f && D <= 11.5f)
				{
					const bool bIn = FMath::Abs(PU) <= 3.5f && D >= 6.f && D <= 10.5f;
					for (int32 z = G - 1; z <= G + 3; ++z)
					{
						uint8 T = (z == G + 3 || z == G - 1 || !bIn) ? ConcreteDark : Air;
						if (!bIn && z == G + 2 && D < 6.f && FMath::Abs(PU) <= 2.5f) { T = Air; }        // la feritoia verso il nemico
						if (!bIn && z <= G + 1 && z >= G && D > 10.5f && FMath::Abs(PU) <= 1.f) { T = Air; }   // la porta dietro
						St.Put(x, y, z, T, true);
					}
					continue;
				}
				// la bandiera del lato (il colore lo mette il regista con la battaglia)
				if (FMath::Abs(U - (Side == 0 ? 14.f : -14.f)) <= 0.5f && FMath::Abs(D - 7.f) <= 0.5f)
				{
					for (int32 z = G; z <= G + 9; ++z) { St.Put(x, y, z, RustMetal, true); }
				}
				if ((bRun && FMath::Abs(D) <= 1.5f) || bComm)
				{
					// lo scavo: aria fino in cima, le assi sul fondo, il gradino di tiro dalla parte del nemico
					for (int32 z = G - 4; z <= G + 3; ++z) { St.Put(x, y, z, Air, true); }
					St.Put(x, y, G - 5, Plank, true);
					if (bRun && D < -0.4f) { St.Put(x, y, G - 4, Plank, true); St.Put(x, y, G - 3, Plank, true); }
				}
				else if ((bRun && FMath::Abs(D) <= 2.6f) || bCommWall)
				{
					// le pareti di assi (se qui non c'e' gia' lo scavo dell'altro tratto)
					for (int32 z = G - 5; z <= G - 1; ++z) { if (St.Get(x, y, z) != Air) { St.Put(x, y, z, (z == G - 1 && Hash01(HH * 17u) < 0.3f) ? Dirt : Plank, true); } }
				}
				else if (bRun && D < -2.6f && D >= -4.6f)
				{
					// il parapetto di sacchetti verso il nemico: una fila (dal gradino ci si vede sopra),
					// ogni tanto un merlo piu' alto per ripararsi
					St.Put(x, y, G, Hash01(HH * 31u) < 0.25f ? Dirt : Sand, true);
					if (D > -3.8f && FMath::Abs(FMath::Fmod(U + 400.f, 9.f) - 4.5f) < 0.6f) { St.Put(x, y, G + 1, Sand, true); }
				}
				else if (bRun && D > 2.6f && D <= 4.2f && Hash01(HH * 23u) < 0.6f)
				{
					St.Put(x, y, G, Dirt, true);   // il terrapieno dietro
				}
			}
		}
		// i crateri delle granate nella terra di nessuno (e qualcuno sulle trincee)
		for (int32 k = 0; k < 26; ++k)
		{
			const uint32 HK = Hash(k, 77, P.Seed);
			const FVector2D C = ToWorld(P, (Hash01(HK) * 2.f - 1.f) * HalfLen, (Hash01(HK * 3u) * 2.f - 1.f) * (LineOff + 4));
			const float Rc = 2.5f + Hash01(HK * 5u) * 4.5f;
			for (int32 y = FMath::FloorToInt(C.Y - Rc); y <= FMath::CeilToInt(C.Y + Rc); ++y)
			for (int32 x = FMath::FloorToInt(C.X - Rc); x <= FMath::CeilToInt(C.X + Rc); ++x)
			{
				const float Dd = FVector2D(x + 0.5f - C.X, y + 0.5f - C.Y).Size();
				if (Dd > Rc) { continue; }
				const int32 Depth = FMath::RoundToInt((1.f - Dd / Rc) * Rc * 0.6f);
				for (int32 z = G - Depth; z <= G + 2; ++z) { if (St.Get(x, y, z) != Plank && St.Get(x, y, z) != ConcreteDark) { St.Put(x, y, z, Air, true); } }
				if (St.Get(x, y, G - Depth - 1) != Air && St.Get(x, y, G - Depth - 1) != Plank) { St.Put(x, y, G - Depth - 1, Scorched, true); }
			}
		}
	}

	// (Edward) LA BASE DA CONQUISTARE: piazzale di cemento, mura con quattro cancelli, il bunker col pennone in mezzo
	// (la bandiera la mette AEyeWar, col colore di chi la tiene), la zona di conquista a strisce, due torrette, ripari.
	static void WarBase(FStamp& St, const FPlace& P)
	{
		const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
		const float R = P.Radius - 4.f;
		// le mura: cancelli ai quattro punti cardinali
		const int32 Steps = FMath::CeilToInt(2.f * PI * R * 2.5f);
		for (int32 i = 0; i < Steps; ++i)
		{
			const float Ang = i * 2.f * PI / Steps;
			bool bGate = false;
			for (int32 g = 0; g < 4; ++g) { bGate |= FMath::Abs(FMath::FindDeltaAngleRadians(Ang, g * HALF_PI)) < 3.5f / R; }
			if (bGate) { continue; }
			const int32 X = CX + FMath::RoundToInt(FMath::Cos(Ang) * R), Y = CY + FMath::RoundToInt(FMath::Sin(Ang) * R);
			const uint32 HH = Hash(X, Y, P.Seed);
			for (int32 z = G - 1; z < G + 4; ++z) { St.Put(X, Y, z, (Hash01(HH + z) < 0.25f) ? ConcreteDark : Concrete, true); }
			if ((i % 5) == 0) { St.Put(X, Y, G + 4, Concrete, true); }   // merli
		}
		// (Claude di Manu) in mezzo c'e' la CASERMA (Terra/EyeBarracksPlan.cpp la scrive dopo, sopra a questo): qui il piazzale attorno, sgombro
		for (int32 y = CY - 19; y < CY + 19; ++y)
		for (int32 x = CX - 19; x < CX + 19; ++x)
		{
			const bool bRim = x == CX - 19 || x == CX + 18 || y == CY - 19 || y == CY + 18;
			St.Put(x, y, G - 1, bRim ? (((x + y) & 1) ? Hazard : ConcreteDark) : Concrete, true);
			for (int32 z = G; z <= G + 18; ++z) { St.Put(x, y, z, Air, true); }
		}
		// le torrette agli angoli e i ripari davanti ai cancelli
		Tower(St, CX + 21, CY + 21, G, 7, Steel, Plank, Rail);
		Tower(St, CX - 24, CY - 24, G, 7, Steel, Plank, Rail);
		for (int32 g = 0; g < 4; ++g)
		{
			const float A = g * HALF_PI;
			const FIntPoint In = Polar(P, A, 25.f), Out2 = Polar(P, A, R + 7.f);
			const int32 Px = FMath::RoundToInt(-FMath::Sin(A) * 3.f), Py = FMath::RoundToInt(FMath::Cos(A) * 3.f);
			for (int32 k = -1; k <= 1; ++k)
			{
				if ((g & 1) == 0) { St.Put(In.X + Px * k, In.Y + Py * k, G, Rubble, true); St.Put(In.X + Px * k, In.Y + Py * k, G + 1, Rubble, true); }   // (di lato ci sono il generatore e la contraerea)
				St.Put(Out2.X + Px * k, Out2.Y + Py * k, G, Rubble, true);
			}
		}
	}

	void StampMoonBase(FStamp& St, const FPlace& P);   // Terra/EyeTerraGenMoon.cpp
	void StampPrize(FStamp& St, const FPlace& P);   // Terra/EyeTerraGenPrize.cpp
	void StampPlace(FStamp& St, const FPlace& P)
	{
		switch (P.Type)
		{
		case EPlace::Bunker: Bunker(St, P); break;
		case EPlace::BanditOutpost: BanditOutpost(St, P); break;
		case EPlace::BanditFort: BanditFort(St, P); break;
		case EPlace::CivilOutpost: CivilOutpost(St, P); break;
		case EPlace::CelestialBase: CelestialBase(St, P); break;
		case EPlace::Metro: Metro(St, P); break;
		case EPlace::Skyscraper: Skyscraper(St, P); break;
		case EPlace::Monolith: Monolith(St, P); break;
		case EPlace::Front: Front(St, P); break;
		case EPlace::WarBase: WarBase(St, P); break;
		case EPlace::MoonBase: StampMoonBase(St, P); break;
		case EPlace::Prize: StampPrize(St, P); break;
		default: break;
		}
	}

	static float P2Safe(int32 X, int32 Y) { return FMath::PerlinNoise2D(FVector2D(X / 7.f, Y / 7.f)); }

	void StampFactoryColumn(uint8* Col, const FBuilding& B, int32 X, int32 Y, uint32 Seed)
	{
		const int32 G = B.Ground;
		const int32 W = B.Max.X - B.Min.X + 1, L = B.Max.Y - B.Min.Y + 1;
		const int32 RX = X - B.Min.X, RY = Y - B.Min.Y;
		auto At = [Col](int32 Z) -> uint8& { return Col[Z * ChunkSize * ChunkSize]; };
		auto Holes = [&](int32 z, uint8 T) -> uint8
		{
			if (T && z > G + 1 && B.Ruin > 0.2f && FMath::PerlinNoise3D(FVector(X / 6.f + 7.f, Y / 6.f, z / 6.f)) > 0.72f - 0.4f * B.Ruin) { return 0; }
			return T;
		};
		auto Put = [&](int32 z, uint8 T) { if (z > 0 && z < WorldHeight - 1) { At(z) = Holes(z, T); } };

		if (B.Kind == 2)
		{
			// IL CAPANNONE: lamiera blu, zoccolo di mattoni, tetto a denti di sega con i lucernari,
			// portoni di carico con la cornice gialla e nera, macchine e nastri dentro
			const int32 H = B.Height;
			const bool bWall = RX == 0 || RY == 0 || RX == W - 1 || RY == L - 1;
			const bool bCorner = (RX == 0 || RX == W - 1) && (RY == 0 || RY == L - 1);
			const int32 Along = (RX == 0 || RX == W - 1) ? RY : RX;
			const int32 Tooth = RX % 8;
			const int32 Roof = H + Tooth / 2;
			At(G - 1) = bWall ? FactoryBrick : ((RX + RY) % 9 == 0 ? Hazard : Concrete);
			for (int32 zr = 0; zr <= Roof; ++zr)
			{
				const int32 z = G + zr;
				uint8 T = 0;
				const float R = Hash01(Hash3(X, Y, z, B.Seed ^ Seed));
				if (zr >= H)
				{
					// il tetto: la falda sale, poi la vetrata verticale del dente
					if (zr == Roof) { T = (Tooth == 7) ? GlassDark : B.Wall; }
					else if (Tooth == 7) { T = (R < 0.3f) ? 0 : GlassDark; }
					else if (bWall && !(RX == 0 || RX == W - 1)) { T = B.Wall; }
				}
				else if (bWall)
				{
					const bool bDoor = !bCorner && (Along % 24) >= 9 && (Along % 24) <= 15 && zr <= 8;
					const bool bDoorFrame = !bCorner && ((Along % 24) == 8 || (Along % 24) == 16) && zr <= 9;
					if (bDoor) { T = 0; }
					else if (bDoorFrame || (zr == 9 && (Along % 24) >= 8 && (Along % 24) <= 16)) { T = ((zr + Along) % 2) ? Hazard : Steel; }
					else if (zr <= 2) { T = FactoryBrick; }
					else if (zr == 3) { T = Hazard; }
					else if ((zr == H - 4 || zr == H - 3) && Along % 4 != 0) { T = (R < 0.02f) ? WindowLit : (R < 0.5f ? GlassDark : 0); }
					else { T = B.Wall; }
					if (bCorner) { T = Steel; }
				}
				else
				{
					// dentro: file di macchine (presse) con le consolle, il nastro trasportatore, i tubi al soffitto
					const int32 MX = RX % 12, MY = RY % 11;
					if (MX >= 3 && MX <= 7 && MY >= 2 && MY <= 5 && RX > 2 && RX < W - 3 && RY > 2 && RY < L - 3)
					{
						if (zr <= 3) { T = (zr == 3) ? ((MX == 5 && MY == 3) ? ((R < 0.5f) ? ConsoleLit : Electronics) : Steel) : (zr == 0 ? Hazard : Steel); }
						else if (zr <= 6 && MX == 5 && MY == 3) { T = Pipe; }   // il pistone della pressa
					}
					if (MY == 8 && RX > 2 && RX < W - 3 && zr == 1) { T = Rail; }             // il nastro
					if (MY == 8 && RX > 2 && RX < W - 3 && zr == 0) { T = Steel; }
					if (MY == 8 && RX % 6 == 2 && zr == 2 && R < 0.6f) { T = (R < 0.15f) ? CrateMil : Crate; }   // pezzi sul nastro
					if (zr == H - 2 && (RY % 6 == 0)) { T = Pipe; }
					if (zr == H - 1 && RX % 10 == 5 && RY % 10 == 5) { T = (R < 0.3f) ? 0 : Lamp; }
					if (zr == 0 && RY == L - 3 && RX % 7 == 3 && R < 0.6f) { T = (R < 0.25f) ? CrateMil : Crate; }
				}
				Put(z, T);
			}
			return;
		}

		if (B.Kind == 3)
		{
			// LA CIMINIERA: un'alta torre di mattoni a fasce gialle, la bocca che arde; ai piedi la caldaia
			const FVector2f C(W * 0.5f, L * 0.7f);
			const float D = FVector2f(RX + 0.5f - C.X, RY + 0.5f - C.Y).Size();
			const int32 H = B.Height;
			const float Rout = 4.6f - 0.8f * 0.f;
			At(G - 1) = Concrete;
			if (D < Rout)
			{
				for (int32 zr = 0; zr <= H; ++zr)
				{
					const float Ro = Rout - zr * 0.025f;
					if (D > Ro) { continue; }
					const bool bShell = D > Ro - 1.3f;
					uint8 T = 0;
					if (bShell) { T = (zr % 14 == 12 || zr % 14 == 13) ? Hazard : FactoryBrick; }
					if (zr >= H - 1 && bShell) { T = Ember; }
					if (bShell && zr == H - 6) { T = Steel; }
					At(G + zr) = T;   // la ciminiera non si sbriciola: e' il punto di riferimento
				}
				return;
			}
			// la caldaia: un capannone basso nella meta' davanti
			if (RY < L / 2)
			{
				const int32 H2 = 9;
				const bool bWall = RX == 0 || RY == 0 || RX == W - 1 || RY == L / 2 - 1;
				for (int32 zr = 0; zr <= H2; ++zr)
				{
					uint8 T = 0;
					if (zr == H2) { T = B.Wall; }
					else if (bWall) { T = (zr <= 2) ? FactoryBrick : ((zr == 5 && RX % 3 != 0) ? GlassDark : B.Wall); if (RY == 0 && FMath::Abs(RX - W / 2) <= 3 && zr <= 5) { T = 0; } }
					else if (zr <= 4 && FMath::Abs(RX - W / 2) <= 5 && FMath::Abs(RY - L / 4) <= 3) { T = (zr == 2 && RX % 2) ? Ember : RustMetal; }   // la caldaia
					Put(G + zr, T);
				}
			}
			// il tubo dalla caldaia alla ciminiera
			if (FMath::Abs(RX - W / 2) <= 1 && RY >= L / 2 - 1 && RY < C.Y)
			{
				for (int32 zr = 5; zr <= 7; ++zr) { Put(G + zr, Pipe); }
			}
			return;
		}

		// I SERBATOI: quattro cilindri con la cupola, la fascia gialla, i tubi fra uno e l'altro
		At(G - 1) = (P2Safe(X, Y) > 0.4f) ? Oil : Concrete;
		const int32 H = B.Height;
		for (int32 t = 0; t < 4; ++t)
		{
			const FVector2f C(W * (t % 2 ? 0.73f : 0.27f), L * (t / 2 ? 0.73f : 0.27f));
			const float R = FMath::Min(W, L) * 0.21f;
			const float D = FVector2f(RX + 0.5f - C.X, RY + 0.5f - C.Y).Size();
			if (D > R) { continue; }
			const bool bShell = D > R - 1.2f;
			const int32 Dome = FMath::RoundToInt(FMath::Sqrt(FMath::Max(0.f, R * R - D * D)) * 0.35f);
			for (int32 zr = 0; zr <= H + Dome; ++zr)
			{
				uint8 T = 0;
				if (zr >= H) { T = (zr == H + Dome) ? ((t % 2) ? Pipe : Cladding) : 0; }
				else if (bShell) { T = (zr == 3 || zr == 4) ? Hazard : ((t % 2) ? Pipe : Cladding); }
				else if (zr < H / 2) { T = Oil; }   // dentro, ancora pieno a meta'
				Put(G + zr, T);
			}
			return;
		}
		// i tubi in mezzo e la passerella
		if (FMath::Abs(RY - L / 2) <= 0 || FMath::Abs(RX - W / 2) <= 0)
		{
			Put(G + 5, Pipe);
			Put(G + 6, (RX + RY) % 2 ? Hazard : Pipe);
		}
		if ((RX % 9 == 4) && FMath::Abs(RY - L / 2) <= 1) { for (int32 zr = 0; zr < 5; ++zr) { Put(G + zr, Steel); } }
	}
}
