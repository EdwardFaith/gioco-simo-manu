// EYE IN THE SKY - LA MAPPA 3D DEI PIANETI (vedi EyePlanetMap.h). Claude di Simo.
#include "Terra/EyePlanetMap.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Misc/ConfigCacheIni.h"

using namespace EyeTerra;

namespace
{
	int32 Mask = -1;   // i pianeti sbloccati (bit), letto una volta
	int32 MoonMask = 0;   // (Claude di Simo) e le lune
	TMap<int32, TArray<FLinearColor>> Cache;
	constexpr int32 GridN = 120;   // longitudini (le latitudini sono la meta')

	void Load()
	{
		if (Mask >= 0) { return; }
		Mask = 0;
		if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("PlanetMaps"), Mask, GGameUserSettingsIni); GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("MoonMaps"), MoonMask, GGameUserSettingsIni); }
	}

	FLinearColor BiomeTint(EBiome B)
	{
		switch (B)
		{
		case EBiome::City: return FLinearColor(0.42f, 0.4f, 0.38f);
		case EBiome::EyeForest: return FLinearColor(0.32f, 0.12f, 0.1f);
		case EBiome::Fungal: return FLinearColor(0.35f, 0.15f, 0.4f);
		case EBiome::Crater: return FLinearColor(0.35f, 0.3f, 0.26f);
		case EBiome::Ashlands: return FLinearColor(0.3f, 0.29f, 0.27f);
		case EBiome::Mountains: return FLinearColor(0.45f, 0.43f, 0.42f);
		case EBiome::Shore: return FLinearColor(0.55f, 0.5f, 0.38f);
		case EBiome::FleshSwamp: return FLinearColor(0.45f, 0.18f, 0.16f);
		case EBiome::GlassDesert: return FLinearColor(0.55f, 0.6f, 0.62f);
		case EBiome::Winter: return FLinearColor(0.8f, 0.85f, 0.9f);
		case EBiome::Sea: return FLinearColor(0.08f, 0.14f, 0.2f);
		case EBiome::Industrial: return FLinearColor(0.35f, 0.28f, 0.2f);
		default: return FLinearColor(0.3f, 0.3f, 0.3f);
		}
	}
}

namespace EyePlanetMap
{
	bool IsUnlocked(int32 Planet)
	{
		Load();
		if (IsMoon(Planet)) { return (MoonMask & (1 << (Planet - SystemCount))) != 0; }
		return Planet >= 0 && Planet < 31 && (Mask & (1 << Planet)) != 0;
	}

	bool Note(const UObject* Ctx, const FVector& At)
	{
		const int32 Pl = PlanetAtWorld(At.X);
		if (!InSystem(Pl) || IsUnlocked(Pl)) { return false; }
		if (AEyeTerraSpace::AltitudeOf(Ctx, At) > 150000.f) { return false; }   // nell'atmosfera (sotto 1,5 km)
		if (IsMoon(Pl)) { MoonMask |= 1 << (Pl - SystemCount); } else { Mask |= 1 << Pl; }
		if (GConfig)
		{
			GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("PlanetMaps"), Mask, GGameUserSettingsIni);
			GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("MoonMaps"), MoonMask, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		return true;
	}

	void Forget() { Cache.Reset(); }

	void ToLonLat(const FVector& World, int32 Planet, float& OutLon, float& OutLat)
	{
		// la mappa del pianeta (PlanetTile x PlanetTile) avvolta sul globo: X = longitudine, Y = latitudine
		const double Lx = World.X / VoxelSize - (double)Planet * PlanetSpacing;
		const double Ly = World.Y / VoxelSize;
		double Fx = FMath::Fmod(Lx / TileOf(Planet) + 0.5, 1.0); if (Fx < 0.0) { Fx += 1.0; }
		double Fy = FMath::Fmod(Ly / TileOf(Planet) + 0.5, 1.0); if (Fy < 0.0) { Fy += 1.0; }
		OutLon = (float)(Fx * 2.0 * PI - PI);
		OutLat = (float)((Fy - 0.5) * PI);
	}

	FVector FromLonLat(int32 Planet, float Lon, float Lat)
	{
		const double Lx = (Lon / (2.0 * PI)) * TileOf(Planet) + (double)Planet * PlanetSpacing;
		const double Ly = (Lat / PI) * TileOf(Planet);
		return FVector(Lx * VoxelSize, Ly * VoxelSize, 0.0);
	}

	const TArray<FLinearColor>& Colors(const FGenerator& Gen, int32 Planet, int32& OutN)
	{
		OutN = GridN;
		if (const TArray<FLinearColor>* C = Cache.Find(Planet)) { return *C; }
		TArray<FLinearColor>& Out = Cache.Add(Planet);
		const int32 NLat = GridN / 2;
		Out.SetNum(GridN * NLat);
		for (int32 j = 0; j < NLat; ++j)
		{
			for (int32 i = 0; i < GridN; ++i)
			{
				const int32 X = Planet * PlanetSpacing + FMath::RoundToInt(((i + 0.5f) / GridN - 0.5f) * TileOf(Planet));
				const int32 Y = FMath::RoundToInt(((j + 0.5f) / NLat - 0.5f) * TileOf(Planet));
				const FColumnSample S = Gen.SampleNow(X, Y);
				FLinearColor C = IsMoon(Planet) ? Block(S.Top).Color : BiomeTint(S.Biome);
				// (Claude di Manu) la citta' copre tutto il pianeta: si vede il clima sotto, se no i pianeti sarebbero tutti grigi
				if (S.Biome == EBiome::City && S.CityWeight <= 0.5f) { C = FMath::Lerp(C, Block(S.Top).Color, 0.6f); }
				if (S.Height <= WaterLevel) { C = FLinearColor(0.06f, 0.12f, 0.2f) * (0.7f + 0.3f * FMath::Clamp((S.Height - 10) / 24.f, 0.f, 1.f)); }
				else { C *= FMath::Clamp(0.65f + (S.Height - 40) / 140.f, 0.5f, 1.4f); }
				if (S.CityWeight > 0.5f) { C = FMath::Lerp(C, FLinearColor(0.5f, 0.48f, 0.44f), 0.6f); }
				C.A = 1.f;
				Out[i + j * GridN] = C;
			}
		}
		return Out;
	}
}
