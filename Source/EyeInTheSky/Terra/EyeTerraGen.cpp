#include "Terra/EyeTerraGen.h"
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeTerraStamp.h"
#include "Math/RandomStream.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeTerraSculpt.h"
#include "Misc/ScopeRWLock.h"
#include "Misc/Optional.h"

namespace EyeTerra
{
	// ------------------------------------------------------------------
	// I blocchi: colore (lineare), luce propria, resistenza, suono.
	// Palette post-atomica: tutto spento e polveroso, tranne le cose vive
	// (funghi, meduse, occhi) che brillano.
	// ------------------------------------------------------------------
	static const FBlockInfo GBlocks[NumBlocks] = {
		/* Air          */ { FLinearColor(0, 0, 0), 0.f, 0, ESurface::Soft },
		/* Bedrock      */ { FLinearColor(0.03f, 0.03f, 0.03f), 0.f, 255, ESurface::Stone },
		/* Dirt         */ { FLinearColor(0.115f, 0.075f, 0.045f), 0.f, 2, ESurface::Soft },
		/* AshGrass     */ { FLinearColor(0.15f, 0.15f, 0.085f), 0.f, 2, ESurface::Soft },
		/* RedGrass     */ { FLinearColor(0.20f, 0.078f, 0.050f), 0.f, 2, ESurface::Soft },
		/* Rock         */ { FLinearColor(0.19f, 0.18f, 0.17f), 0.f, 8, ESurface::Stone },
		/* DarkRock     */ { FLinearColor(0.07f, 0.065f, 0.06f), 0.f, 10, ESurface::Stone },
		/* Ash          */ { FLinearColor(0.36f, 0.34f, 0.30f), 0.f, 1, ESurface::Soft },
		/* Concrete     */ { FLinearColor(0.33f, 0.32f, 0.30f), 0.f, 5, ESurface::Stone },
		/* ConcreteDark */ { FLinearColor(0.15f, 0.15f, 0.14f), 0.f, 6, ESurface::Stone },
		/* Brick        */ { FLinearColor(0.26f, 0.09f, 0.055f), 0.f, 4, ESurface::Stone },
		/* Asphalt      */ { FLinearColor(0.045f, 0.045f, 0.05f), 0.f, 4, ESurface::Stone },
		/* RustMetal    */ { FLinearColor(0.22f, 0.085f, 0.035f), 0.f, 10, ESurface::Metal },
		/* Bark         */ { FLinearColor(0.03f, 0.025f, 0.025f), 0.f, 3, ESurface::Wood },
		/* LeafDark     */ { FLinearColor(0.035f, 0.06f, 0.025f), 0.f, 1, ESurface::Soft },
		/* FungusCap    */ { FLinearColor(0.30f, 0.07f, 0.34f), 0.f, 1, ESurface::Flesh },
		/* FungusGlow   */ { FLinearColor(0.55f, 1.0f, 0.35f), 0.3f, 1, ESurface::Flesh },
		/* EyeWhite     */ { FLinearColor(0.75f, 0.72f, 0.62f), 0.f, 1, ESurface::Flesh },
		/* Iris         */ { FLinearColor(0.22f, 0.05f, 0.5f), 0.25f, 1, ESurface::Flesh },
		/* Pupil        */ { FLinearColor(0.005f, 0.005f, 0.005f), 0.f, 1, ESurface::Flesh },
		/* Gold         */ { FLinearColor(0.72f, 0.46f, 0.1f), 0.f, 12, ESurface::Metal },
		/* ToxicGoo     */ { FLinearColor(0.25f, 0.75f, 0.06f), 0.8f, 1, ESurface::Flesh },
		/* AshSnow      */ { FLinearColor(0.62f, 0.62f, 0.6f), 0.f, 1, ESurface::Soft },
		/* Bone         */ { FLinearColor(0.68f, 0.62f, 0.5f), 0.f, 2, ESurface::Stone },
		/* Flesh        */ { FLinearColor(0.35f, 0.05f, 0.05f), 0.f, 1, ESurface::Flesh },
		/* Steel        */ { FLinearColor(0.16f, 0.17f, 0.19f), 0.f, 14, ESurface::Metal },
		/* WindowLit    */ { FLinearColor(1.0f, 0.55f, 0.18f), 0.3f, 1, ESurface::Glass },
		/* Ember        */ { FLinearColor(1.0f, 0.25f, 0.03f), 1.f, 3, ESurface::Stone },
		/* Coral        */ { FLinearColor(0.55f, 0.12f, 0.06f), 0.f, 2, ESurface::Stone },
		/* JellyGlow    */ { FLinearColor(0.25f, 0.75f, 1.0f), 0.3f, 1, ESurface::Flesh },
		/* Moss         */ { FLinearColor(0.07f, 0.12f, 0.035f), 0.f, 2, ESurface::Soft },
		/* Rubble       */ { FLinearColor(0.23f, 0.22f, 0.2f), 0.f, 3, ESurface::Stone },
		/* GlassDark    */ { FLinearColor(0.03f, 0.045f, 0.05f), 0.f, 1, ESurface::Glass },
		/* Scorched     */ { FLinearColor(0.035f, 0.03f, 0.028f), 0.f, 4, ESurface::Stone },
		/* Tile         */ { FLinearColor(0.28f, 0.26f, 0.22f), 0.f, 4, ESurface::Stone },
		/* PaleCap      */ { FLinearColor(0.6f, 0.55f, 0.45f), 0.f, 1, ESurface::Flesh },
		/* IrisGold     */ { FLinearColor(0.8f, 0.5f, 0.05f), 0.35f, 1, ESurface::Flesh },
		/* Plank        */ { FLinearColor(0.2f, 0.11f, 0.05f), 0.f, 3, ESurface::Wood },
		/* Marble       */ { FLinearColor(0.78f, 0.77f, 0.74f), 0.f, 12, ESurface::Stone },
		/* HaloGold     */ { FLinearColor(0.92f, 0.56f, 0.13f), 0.f, 14, ESurface::Metal },
		/* Crystal      */ { FLinearColor(0.55f, 0.85f, 1.0f), 1.f, 4, ESurface::Glass },
		/* Ice          */ { FLinearColor(0.45f, 0.58f, 0.66f), 0.f, 2, ESurface::Glass },
		/* FleshDark    */ { FLinearColor(0.16f, 0.02f, 0.025f), 0.f, 1, ESurface::Flesh },
		/* Vein         */ { FLinearColor(0.72f, 0.05f, 0.035f), 0.10f, 1, ESurface::Flesh },
		/* NeonRed      */ { FLinearColor(1.0f, 0.08f, 0.06f), 1.f, 1, ESurface::Glass },
		/* NeonGreen    */ { FLinearColor(0.2f, 1.0f, 0.3f), 1.f, 1, ESurface::Glass },
		/* GoodsRed     */ { FLinearColor(0.38f, 0.065f, 0.045f), 0.f, 1, ESurface::Soft },
		/* GoodsYellow  */ { FLinearColor(0.46f, 0.34f, 0.10f), 0.f, 1, ESurface::Soft },
		/* GoodsBlue    */ { FLinearColor(0.10f, 0.20f, 0.36f), 0.f, 1, ESurface::Glass },
		/* Electronics  */ { FLinearColor(0.06f, 0.18f, 0.1f), 0.12f, 3, ESurface::Metal },
		/* ConsoleLit   */ { FLinearColor(0.2f, 0.9f, 0.75f), 1.f, 3, ESurface::Glass },
		/* Cloth        */ { FLinearColor(0.42f, 0.32f, 0.22f), 0.f, 1, ESurface::Soft },
		/* Lamp         */ { FLinearColor(1.0f, 0.82f, 0.55f), 1.f, 1, ESurface::Glass },
		/* Sand         */ { FLinearColor(0.66f, 0.62f, 0.52f), 0.f, 1, ESurface::Soft },
		/* FusedGlass   */ { FLinearColor(0.18f, 0.42f, 0.36f), 0.12f, 3, ESurface::Glass },
		/* ScrapWall    */ { FLinearColor(0.16f, 0.1f, 0.07f), 0.f, 8, ESurface::Metal },
		/* Hull         */ { FLinearColor(0.32f, 0.33f, 0.34f), 0.f, 16, ESurface::Metal },
		/* TileWhite    */ { FLinearColor(0.55f, 0.56f, 0.5f), 0.f, 4, ESurface::Stone },
		/* Rail         */ { FLinearColor(0.12f, 0.08f, 0.06f), 0.f, 14, ESurface::Metal },
		/* Crate        */ { FLinearColor(0.27f, 0.17f, 0.080f), 0.020f, 4, ESurface::Wood },
		/* CrateMil     */ { FLinearColor(0.10f, 0.135f, 0.055f), 0.015f, 6, ESurface::Metal },
		/* Reliquary    */ { FLinearColor(0.95f, 0.75f, 0.3f), 0.6f, 8, ESurface::Metal },
		/* Hazard       */ { FLinearColor(0.78f, 0.56f, 0.04f), 0.f, 10, ESurface::Metal },
		/* Pipe         */ { FLinearColor(0.36f, 0.37f, 0.38f), 0.f, 12, ESurface::Metal },
		/* Cladding     */ { FLinearColor(0.11f, 0.19f, 0.25f), 0.f, 10, ESurface::Metal },
		/* FactoryBrick */ { FLinearColor(0.21f, 0.065f, 0.04f), 0.f, 6, ESurface::Stone },
		/* Oil          */ { FLinearColor(0.012f, 0.012f, 0.016f), 0.f, 1, ESurface::Soft },
		/* Seaweed      */ { FLinearColor(0.05f, 0.17f, 0.08f), 0.f, 1, ESurface::Soft },
		/* Pebbles      */ { FLinearColor(0.31f, 0.3f, 0.28f), 0.f, 3, ESurface::Stone },
		/* Carpet       */ { FLinearColor(0.32f, 0.045f, 0.035f), 0.f, 1, ESurface::Soft },
		/* Wallpaper    */ { FLinearColor(0.5f, 0.42f, 0.3f), 0.f, 3, ESurface::Wood },
		/* Sofa         */ { FLinearColor(0.09f, 0.2f, 0.19f), 0.f, 1, ESurface::Soft },
		/* LampShade    */ { FLinearColor(0.9f, 0.62f, 0.34f), 0.07f, 1, ESurface::Glass },
		/* Hob          */ { FLinearColor(0.7f, 0.1f, 0.03f), 0.07f, 4, ESurface::Metal },
		/* NeonPink     */ { FLinearColor(1.0f, 0.04f, 0.4f), 0.28f, 1, ESurface::Glass },
		/* NeonCyan     */ { FLinearColor(0.02f, 0.6f, 1.0f), 0.28f, 1, ESurface::Glass },
		/* ScreenBlue   */ { FLinearColor(0.05f, 0.25f, 0.46f), 0.040f, 1, ESurface::Glass },
		/* ScreenPink   */ { FLinearColor(0.42f, 0.07f, 0.31f), 0.035f, 1, ESurface::Glass },
		/* Rebar        */ { FLinearColor(0.085f, 0.045f, 0.032f), 0.f, 3, ESurface::Metal },
		/* BoneWall     */ { FLinearColor(0.42f, 0.36f, 0.26f), 0.f, 5, ESurface::Stone },
		/* Web          */ { FLinearColor(0.42f, 0.5f, 0.4f), 0.f, 1, ESurface::Soft },
		/* EggGlow      */ { FLinearColor(0.12f, 0.8f, 0.05f), 0.12f, 1, ESurface::Flesh },
		/* Cable        */ { FLinearColor(0.012f, 0.012f, 0.014f), 0.f, 1, ESurface::Metal },
		/* MarbleOld    */ { FLinearColor(0.5f, 0.48f, 0.43f), 0.f, 9, ESurface::Stone },
		/* LeafGold     */ { FLinearColor(0.55f, 0.32f, 0.05f), 0.f, 1, ESurface::Soft },
		/* BoneRib      */ { FLinearColor(0.55f, 0.48f, 0.34f), 0.f, 6, ESurface::Stone },
		/* WebDense     */ { FLinearColor(0.6f, 0.68f, 0.56f), 0.f, 2, ESurface::Soft },
		/* MarbleGold   */ { FLinearColor(0.72f, 0.62f, 0.38f), 0.f, 9, ESurface::Stone },
		/* Chitin       */ { FLinearColor(0.080f, 0.122f, 0.052f), 0.f, 7, ESurface::Metal },
		/* FleshRed     */ { FLinearColor(0.32f, 0.025f, 0.02f), 0.f, 4, ESurface::Flesh },
		/* HiddenHull   */ { FLinearColor(0.2f, 0.2f, 0.21f), 0.f, 6, ESurface::Metal },
		/* CarvedMarble */ { FLinearColor(0.70f, 0.68f, 0.63f), 0.f, 8, ESurface::Stone },
		/* CarvedGold   */ { FLinearColor(0.78f, 0.50f, 0.14f), 0.f, 7, ESurface::Metal },
		/* CarvedStone  */ { FLinearColor(0.25f, 0.245f, 0.24f), 0.f, 7, ESurface::Stone },
		/* CarvedIron   */ { FLinearColor(0.20f, 0.18f, 0.165f), 0.f, 9, ESurface::Metal },
		/* CarvedBone   */ { FLinearColor(0.50f, 0.43f, 0.31f), 0.f, 5, ESurface::Stone },
	};
	static_assert(UE_ARRAY_COUNT(GBlocks) == NumBlocks, "Ogni blocco ha la sua riga");

	const FBlockInfo& Block(uint8 Type)
	{
		const uint8 T = Type & ~BloodFlag;
		return GBlocks[T < NumBlocks ? T : 0];
	}

	FLinearColor BlockColor(uint8 TypeWithFlags)
	{
		const FBlockInfo& B = Block(TypeWithFlags);
		if (TypeWithFlags & BloodFlag)
		{
			return FMath::Lerp(B.Color, FLinearColor(0.11f, 0.0f, 0.004f), 0.85f);
		}
		return B.Color;
	}

	uint8 BlockPattern(uint8 Type)
	{
		// 0 grana, 1 mattoni, 2 assi, 3 lamiera, 4 piastrelle, 5 roccia, 6 erba, 7 sabbia,
		// 8 cemento, 9 vetro, 10 cassa, 11 strisce di pericolo, 12 carne, 13 ruggine,
		// 14 neve e ghiaccio, 15 asfalto, 16 foglie, 17 circuiti, 18 tessuto, 19 carta da parati
		switch (Type & 0x7F)
		{
		case Brick: case FactoryBrick: return 1;
		case BoneWall: case BoneRib: return 23;   // (Claude di Manu) osso vero, un pezzo solo: coi mattoni e il cemento le case dei Fnord sembravano muri
		case CarvedMarble: case CarvedStone: case CarvedBone: return 23;   // (Claude di Manu) senza fughe: e' un pezzo solo
		case CarvedGold: case CarvedIron: return 24;
		case MarbleOld: return 4;
		case Web: return 18;
		case LeafGold: return 16;
		case ScreenBlue: case ScreenPink: return 17;
		case Plank: return 2;
		case Bark: return 22;   // (Claude di Manu) la corteccia vera
		case Steel: case Hull: case Rail: case Pipe: case Cladding: case Gold: case HaloGold: return 3;
		case Tile: case TileWhite: case Marble: return 4;
		case Rock: case DarkRock: case Bedrock: case Pebbles: case Rubble: return 5;
		case AshGrass: case RedGrass: case Moss: case Dirt: case Seaweed: return 6;
		case Sand: case Ash: return 7;
		case Concrete: case ConcreteDark: case Scorched: return 8;
		case GlassDark: case WindowLit: return 9;
		case Crate: case CrateMil: case Reliquary: return 10;
		case Hazard: return 11;
		case Flesh: case FleshDark: case Vein: case FungusCap: case PaleCap: return 12;
		case RustMetal: case ScrapWall: return 13;
		case AshSnow: case Ice: case Crystal: case FusedGlass: return 14;   // (Claude di Manu) il vetro fuso e' una roccia di vetro: con le lastre e le fughe nere sembrava un muro di piastrelle
		case Asphalt: case Oil: return 15;
		case LeafDark: return 16;
		case Electronics: case ConsoleLit: return 17;
		case Cloth: case Carpet: case Sofa: return 18;
		case Wallpaper: return 19;
		case Hob: return 3;
		case LampShade: return 18;
		case WebDense: return 18;
		case MarbleGold: return 4;
		case Chitin: return 12;      // guscio d'insetto: placche tonde lucide (con la lamiera aveva viti e griglie)
		case FleshRed: return 12;
		case FungusGlow: case JellyGlow: case ToxicGoo: case EyeWhite: case Iris: case IrisGold: case EggGlow: return 12;   // vivi: pelle, non pannelli di luce
		default: return 0;
		}
	}

	const TCHAR* BiomeName(EBiome B)
	{
		switch (B)
		{
		case EBiome::City: return TEXT("LA CITTA' MORTA");
		case EBiome::EyeForest: return TEXT("IL BOSCO DEGLI OCCHI");
		case EBiome::Fungal: return TEXT("LE LANDE FUNGINE");
		case EBiome::Crater: return TEXT("IL CAMPO DEI CRATERI");
		case EBiome::Ashlands: return TEXT("LA PIANURA DI CENERE");
		case EBiome::Mountains: return TEXT("I MONTI SPEZZATI");
		case EBiome::Shore: return TEXT("LA RIVA TOSSICA");
		case EBiome::FleshSwamp: return TEXT("LA PALUDE DI CARNE");
		case EBiome::GlassDesert: return TEXT("IL DESERTO DI VETRO");
		case EBiome::Winter: return TEXT("L'INVERNO ATOMICO");
		case EBiome::Sea: return TEXT("IL MARE");
		case EBiome::Industrial: return TEXT("LE ROVINE ANTICHE");
		default: return TEXT("");
		}
	}

	// ------------------------------------------------------------------
	// I pianeti: generati dal loro numero (sempre uguali, per tutti i giocatori)
	// ------------------------------------------------------------------
	namespace
	{
		FRWLock GPlanetLock;
		TMap<int32, TUniquePtr<FPlanetInfo>> GPlanets;

		FPlanetInfo MakePlanet(int32 I)
		{
			FPlanetInfo P;
			P.SysPos = FVector(I * 1.0f, FMath::Sin(I * 1.7f) * 0.8f, FMath::Cos(I * 2.3f) * 0.3f);
			if (I == 0)
			{
				P.Name = TEXT("TERRA");
				P.Desc = TEXT("CASA. CENERE, OCCHI E CITTA' MORTE");
				P.Color = FLinearColor(0.32f, 0.28f, 0.22f);
				P.Atmo = FLinearColor(1.f, 0.75f, 0.55f);
				P.Size = 0.12f;
				return P;
			}
			const uint32 H = Hash(I, 0x5EED, 0x91A7E7u);
			FRandomStream R((int32)(H & 0x7FFFFFFF));
			// il nome: due o tre sillabe
			static const TCHAR* Syl[] = { TEXT("KA"), TEXT("VOR"), TEXT("ZEL"), TEXT("THU"), TEXT("MIR"), TEXT("OSS"), TEXT("NEX"), TEXT("ARI"), TEXT("DRU"), TEXT("YLL"),
				TEXT("QUA"), TEXT("SEB"), TEXT("ORM"), TEXT("ILU"), TEXT("GAR"), TEXT("PHE"), TEXT("TOK"), TEXT("UNA"), TEXT("REX"), TEXT("LIO"), TEXT("CAR"), TEXT("NEB") };
			const int32 NS = UE_ARRAY_COUNT(Syl);
			P.Name = FString(Syl[R.RandRange(0, NS - 1)]) + Syl[R.RandRange(0, NS - 1)];
			if (R.FRand() < 0.4f) { P.Name += Syl[R.RandRange(0, NS - 1)]; }
			P.Name += FString::Printf(TEXT("-%d"), FMath::Abs(I) * 7 + R.RandRange(1, 6));
			// i biomi: due o tre
			static const EBiome Wild[] = { EBiome::EyeForest, EBiome::Fungal, EBiome::Crater, EBiome::Ashlands, EBiome::Mountains, EBiome::FleshSwamp, EBiome::GlassDesert, EBiome::Winter };
			const int32 NB = R.RandRange(2, 3);
			P.BiomeMask = (1u << (uint32)EBiome::Sea) | (1u << (uint32)EBiome::Shore) | (1u << (uint32)EBiome::City) | (1u << (uint32)EBiome::Industrial);
			FString BiomeText;
			for (int32 k = 0; k < NB; ++k)
			{
				const EBiome B = Wild[R.RandRange(0, UE_ARRAY_COUNT(Wild) - 1)];
				if (!(P.BiomeMask & (1u << (uint32)B)))
				{
					P.BiomeMask |= 1u << (uint32)B;
					BiomeText += (BiomeText.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(BiomeName(B));
				}
			}
			// la flora: l'erba, le foglie e i tronchi di un altro mondo
			static const uint8 Grasses[] = { Moss, RedGrass, Ice, Moss, Coral, AshGrass, PaleCap, Ice, Sand, FleshDark, AshGrass, Pebbles, FusedGlass };   // (Claude di Manu) niente prati interi di blocchi che fanno luce
			static const uint8 Leaves[] = { LeafDark, FungusGlow, Crystal, Coral, JellyGlow, Coral, Iris, IrisGold, LeafGold, Vein, FungusGlow, PaleCap };
			static const uint8 Woods[] = { Bark, Bone, Marble, FleshDark, PaleCap, DarkRock, Coral, RustMetal };
			P.Grass = Grasses[R.RandRange(0, UE_ARRAY_COUNT(Grasses) - 1)];
			P.Leaf = Leaves[R.RandRange(0, UE_ARRAY_COUNT(Leaves) - 1)];
			P.Wood = Woods[R.RandRange(0, UE_ARRAY_COUNT(Woods) - 1)];
			P.Fauna = (uint8)R.RandRange(1, 4);
			P.Hills = R.FRandRange(0.45f, 1.9f);
			P.Owner = R.FRand() < 0.6f ? (uint8)R.RandRange(0, 2) : 255;
			P.Size = R.FRandRange(0.06f, 0.16f);
			P.bRing = R.FRand() < 0.3f;
			const FLinearColor G = Block(P.Grass).Color;
			P.Atmo = FLinearColor::MakeFromHSV8((uint8)R.RandRange(0, 255), (uint8)R.RandRange(60, 200), 255);
			P.Color = FLinearColor::LerpUsingHSV(G, P.Atmo, 0.25f);
			static const TCHAR* FaunaText[] = { TEXT(""), TEXT("SCIAMI"), TEXT("BESTIE GIGANTI"), TEXT("MACCHINE SELVATICHE"), TEXT("NIENTE DI VIVO") };
			static const TCHAR* Owners[] = { TEXT("SEGUACI DELL'OCCHIO"), TEXT("FEDELI"), TEXT("FNORD") };
			P.Desc = FString::Printf(TEXT("%s. FAUNA: %s. %s"), *BiomeText, FaunaText[P.Fauna],
				P.Owner == 255 ? TEXT("NESSUNA FAZIONE") : *FString::Printf(TEXT("GUERRA: LO TENGONO I %s"), Owners[P.Owner]));
			return P;
		}
	}

	namespace
	{
		constexpr uint16 Bio(EBiome B) { return (uint16)(1u << (uint32)B); }

		// I SETTE PIANETI DEL SISTEMA DELL'OCCHIO: ognuno con la sua faccia, la sua orbita e un suolo
		// che le somiglia (Ruggine e' rossa e piena di crateri, Gelo e' ghiaccio, Brace e' lava...).
		FPlanetInfo MakeSystem(int32 I, FPlanetInfo P)
		{
			if (I < 0 || I >= SystemCount) { return P; }
			const uint16 Base = Bio(EBiome::Sea) | Bio(EBiome::Shore) | Bio(EBiome::City) | Bio(EBiome::Industrial);
			auto Set = [&P](EPlanetLook L, float Size, double Orbit, float Days, float Phase, float Tilt, uint8 Moons)
			{
				P.Look = (uint8)L; P.Size = Size; P.OrbitRadius = Orbit; P.OrbitDays = Days; P.OrbitPhase = Phase; P.Tilt = Tilt; P.Moons = Moons;
			};
			switch (I)
			{
			case 0:   // Terra: terza dall'Occhio, una luna
				Set(EPlanetLook::Terra, 0.12f, 6.5e7, 8.f, 0.f, 23.f, 1);
				P.BiomeMask = Base | Bio(EBiome::EyeForest) | Bio(EBiome::Fungal) | Bio(EBiome::Ashlands);   // citta' ribelli, foreste e colline
				P.Color = FLinearColor(0.18f, 0.3f, 0.45f);
				break;
			case 1:
				Set(EPlanetLook::Rust, 0.075f, 9.2e7, 13.f, 2.1f, 25.f, 2);
				P.Name = TEXT("RUGGINE");
				P.BiomeMask = Base | Bio(EBiome::Crater) | Bio(EBiome::Ashlands);   // crateri e canyon rossi
				P.Grass = RedGrass; P.Leaf = NeonRed; P.Wood = RustMetal; P.Fauna = 3; P.Hills = 1.4f;
				P.Color = FLinearColor(0.7f, 0.3f, 0.15f); P.Atmo = FLinearColor(1.f, 0.55f, 0.35f); P.bRing = false;
				P.Desc = TEXT("IL PIANETA ROSSO. CRATERI, DESERTI DI VETRO, MACCHINE SELVATICHE");
				break;
			case 2:
				Set(EPlanetLook::Bands, 0.55f, 1.5e8, 30.f, 4.f, 3.f, 4);
				P.Name = TEXT("GRAN BANDA");
				P.BiomeMask = Base | Bio(EBiome::Fungal) | Bio(EBiome::EyeForest);   // giungla luminosa sotto le nubi
				P.Grass = Moss; P.Leaf = FungusGlow; P.Wood = PaleCap; P.Fauna = 2; P.Hills = 0.6f;   // (Claude di Manu) il suolo era TUTTO JellyGlow: un tappeto di neon. Adesso muschio, e brilla solo a chiazze
				P.Color = FLinearColor(0.8f, 0.6f, 0.4f); P.Atmo = FLinearColor(1.f, 0.75f, 0.5f); P.bRing = false;
				P.Desc = TEXT("GIGANTE A BANDE. SOTTO LE NUBI: PALUDI, FUNGHI E BESTIE GIGANTI");
				break;
			case 3:
				Set(EPlanetLook::Ringed, 0.45f, 2.2e8, 50.f, 1.f, 26.f, 3);
				P.Name = TEXT("CORONA");
				P.BiomeMask = Base | Bio(EBiome::GlassDesert) | Bio(EBiome::Crater);   // deserti e miniere d'oro
				P.Grass = Sand; P.Leaf = HaloGold; P.Wood = Marble; P.Fauna = 4; P.Hills = 1.2f;
				P.Color = FLinearColor(0.85f, 0.75f, 0.5f); P.Atmo = FLinearColor(1.f, 0.9f, 0.6f); P.bRing = true;
				P.Desc = TEXT("IL GIGANTE CON GLI ANELLI. DESERTI D'ORO, NIENTE DI VIVO");
				break;
			case 4:
				Set(EPlanetLook::Ice, 0.25f, 3.0e8, 80.f, 5.2f, 60.f, 1);
				P.Name = TEXT("GELO");
				P.BiomeMask = Base | Bio(EBiome::Winter) | Bio(EBiome::Mountains);   // distese di ghiaccio
				P.Grass = Ice; P.Leaf = Crystal; P.Wood = Bone; P.Fauna = 1; P.Hills = 1.1f;
				P.Color = FLinearColor(0.55f, 0.8f, 0.9f); P.Atmo = FLinearColor(0.6f, 0.85f, 1.f); P.bRing = false;
				P.Desc = TEXT("L'ULTIMO, IL PIU' FREDDO. GHIACCIO, CRISTALLI, SCIAMI");
				break;
			case 5:
				Set(EPlanetLook::Toxic, 0.11f, 4.5e7, 5.f, 3.f, 2.f, 0);
				P.Name = TEXT("VELO");
				P.BiomeMask = Base | Bio(EBiome::FleshSwamp) | Bio(EBiome::Fungal);   // paludi gialle
				P.Grass = Moss; P.Leaf = FungusGlow; P.Wood = FleshDark; P.Fauna = 1; P.Hills = 0.8f;
				P.Color = FLinearColor(0.9f, 0.8f, 0.45f); P.Atmo = FLinearColor(0.95f, 0.9f, 0.4f); P.bRing = false;
				P.Desc = TEXT("SEMPRE COPERTO DA NUBI GIALLE. SOTTO: PALUDI E SCIAMI");
				break;
			case 6:
				Set(EPlanetLook::Lava, 0.07f, 3.0e7, 3.f, 0.7f, 0.f, 0);
				P.Name = TEXT("BRACE");
				P.BiomeMask = Base | Bio(EBiome::Ashlands) | Bio(EBiome::Crater) | Bio(EBiome::Mountains);   // cenere, lava, vulcani
				P.Grass = Scorched; P.Leaf = Ember; P.Wood = DarkRock; P.Fauna = 4; P.Hills = 1.6f;
				P.Color = FLinearColor(0.3f, 0.12f, 0.08f); P.Atmo = FLinearColor(1.f, 0.45f, 0.2f); P.bRing = false;
				P.Desc = TEXT("IL PIU' VICINO ALL'OCCHIO. LAVA E CENERE");
				break;
			// --- I TRE NUOVI (8, 9, 10): segnaposto, le loro caratteristiche le decidiamo con l'utente ---
			case 7:
				Set(EPlanetLook::Terra, 0.1f, 1.15e8, 18.f, 5.6f, 12.f, 1);
				P.Name = TEXT("SELVA");
				P.BiomeMask = Base | Bio(EBiome::EyeForest);   // foreste di occhi e alberi-mondo
				P.Grass = Moss; P.Leaf = LeafDark; P.Wood = Bark; P.Fauna = 2; P.Hills = 1.3f;
				P.Color = FLinearColor(0.15f, 0.42f, 0.2f); P.Atmo = FLinearColor(0.55f, 0.9f, 0.6f); P.bRing = false;
				P.Desc = TEXT("FORESTE DI OCCHI SOTTO PIOGGE CONTINUE. BESTIE GROSSE");
				break;
			case 8:
				Set(EPlanetLook::Rust, 0.09f, 2.6e8, 60.f, 2.8f, 40.f, 2);
				P.Name = TEXT("OSSARIO");
				P.BiomeMask = Base | Bio(EBiome::FleshSwamp) | Bio(EBiome::Ashlands);   // mari di carne e pianure d'ossa
				P.Grass = Bone; P.Leaf = Flesh; P.Wood = Bone; P.Fauna = 1; P.Hills = 0.9f;
				P.Color = FLinearColor(0.75f, 0.68f, 0.55f); P.Atmo = FLinearColor(0.9f, 0.7f, 0.6f); P.bRing = false;
				P.Desc = TEXT("UN CIMITERO DI GIGANTI. OSSA, CARNE E SCIAMI");
				break;
			case 9:
				Set(EPlanetLook::Ice, 0.16f, 3.6e8, 100.f, 0.3f, 8.f, 3);
				P.Name = TEXT("ABISSO");
				P.BiomeMask = Base | Bio(EBiome::Fungal);   // isole di corallo
				P.Grass = Coral; P.Leaf = JellyGlow; P.Wood = Seaweed; P.Fauna = 3; P.Hills = 0.5f;
				P.Color = FLinearColor(0.1f, 0.25f, 0.55f); P.Atmo = FLinearColor(0.4f, 0.6f, 1.f); P.bRing = true;
				P.Desc = TEXT("UN MARE QUASI SENZA FINE, ISOLE DI CORALLO E MACCHINE SOMMERSE");
				break;
			// --- (Manu) I CINQUE NUOVI DELLA GUERRA GALATTICA (10-14): mondi da colonizzare ---
			case 10:
				Set(EPlanetLook::Rust, 0.13f, 7.8e7, 10.f, 4.4f, 18.f, 2);
				P.Name = TEXT("FORGIA");
				P.BiomeMask = Base | Bio(EBiome::Ashlands) | Bio(EBiome::Crater);   // fabbriche, scorie, crateri
				P.Grass = Ash; P.Leaf = Ember; P.Wood = RustMetal; P.Fauna = 3; P.Hills = 0.9f;
				P.Color = FLinearColor(0.45f, 0.35f, 0.3f); P.Atmo = FLinearColor(1.f, 0.6f, 0.4f); P.bRing = false;
				P.Desc = TEXT("UN MONDO-FABBRICA. CIMINIERE, SCORIE, MACCHINE");
				break;
			case 11:
				Set(EPlanetLook::Moon, 0.09f, 1.3e8, 22.f, 1.6f, 6.f, 0);
				P.Name = TEXT("MIRAGGIO");
				P.BiomeMask = Base | Bio(EBiome::GlassDesert) | Bio(EBiome::Crater);   // deserti di vetro
				P.Grass = Sand; P.Leaf = Crystal; P.Wood = FusedGlass; P.Fauna = 3; P.Hills = 0.7f;
				P.Color = FLinearColor(0.85f, 0.7f, 0.5f); P.Atmo = FLinearColor(1.f, 0.85f, 0.6f); P.bRing = false;
				P.Desc = TEXT("DESERTI DI VETRO E CITTA' SEPOLTE DALLA SABBIA");
				break;
			case 12:
				Set(EPlanetLook::Bands, 0.35f, 1.8e8, 38.f, 5.9f, 15.f, 3);
				P.Name = TEXT("TEMPESTA");
				P.BiomeMask = Base | Bio(EBiome::Mountains) | Bio(EBiome::GlassDesert);   // altipiani sferzati dai fulmini
				P.Grass = AshSnow; P.Leaf = FungusGlow; P.Wood = Steel; P.Fauna = 4; P.Hills = 1.5f;
				P.Color = FLinearColor(0.35f, 0.4f, 0.6f); P.Atmo = FLinearColor(0.6f, 0.7f, 1.f); P.bRing = false;
				P.Desc = TEXT("UN GIGANTE DI FULMINI. ALTIPIANI E TORRI DI METALLO");
				break;
			case 13:
				Set(EPlanetLook::MoonSulfur, 0.08f, 3.3e8, 90.f, 3.7f, 30.f, 1);
				P.Name = TEXT("CINERARIA");
				P.BiomeMask = Base | Bio(EBiome::Ashlands) | Bio(EBiome::Fungal);   // cenere e funghi
				P.Grass = AshGrass; P.Leaf = FungusGlow; P.Wood = DarkRock; P.Fauna = 1; P.Hills = 1.2f;
				P.Color = FLinearColor(0.5f, 0.45f, 0.25f); P.Atmo = FLinearColor(0.9f, 0.85f, 0.45f); P.bRing = false;
				P.Desc = TEXT("CENERE GIALLA E FUNGHI CHE BRILLANO. SCIAMI");
				break;
			case 14:
				Set(EPlanetLook::Ringed, 0.2f, 4.2e8, 130.f, 0.9f, 50.f, 2);
				P.Name = TEXT("AURORA");
				P.BiomeMask = Base | Bio(EBiome::Winter) | Bio(EBiome::EyeForest);   // foreste gelate sotto le aurore
				P.Grass = Ice; P.Leaf = Iris; P.Wood = Bone; P.Fauna = 2; P.Hills = 1.f;
				P.Color = FLinearColor(0.5f, 0.6f, 0.85f); P.Atmo = FLinearColor(0.6f, 1.f, 0.85f); P.bRing = true;
				P.Desc = TEXT("L'ULTIMO PIANETA: GHIACCI E AURORE SENZA FINE");
				break;
			default: break;
			}
			// (Manu) LA GUERRA GALATTICA: all'inizio ogni fazione tiene solo il suo pianeta-casa; gli altri si colonizzano
			// (chi tiene cosa durante la partita: EyeConquest::PlanetOwner)
			P.Owner = I == 0 ? 0 : (I == 3 ? 1 : (I == 8 ? 2 : 255));
			if (I != 0)
			{
				static const TCHAR* Owners[] = { TEXT("SEGUACI DELL'OCCHIO"), TEXT("FEDELI"), TEXT("FNORD") };
				P.Desc += P.Owner == 255 ? FString(TEXT(". DA COLONIZZARE")) : FString::Printf(TEXT(". CASA DEI %s"), Owners[P.Owner % 3]);
			}
			return P;
		}
	}

	/** (Claude di Simo) Le lune: un nome, la faccia che hanno gia' nel cielo, niente aria. */
	static FPlanetInfo MakeMoon(int32 I, const FPlanetInfo& Parent)
	{
		static const TCHAR* Names[MoonCount] = {
			TEXT("LUNA"), TEXT("CHIODO"), TEXT("LIMATURA"), TEXT("ZOLFO"), TEXT("BRINA"), TEXT("SASSO"), TEXT("VETRO"),
			TEXT("PERLA"), TEXT("CHIERICA"), TEXT("INCENSO"), TEXT("GHIACCIOLO"), TEXT("NIDO"), TEXT("TESCHIO"), TEXT("COSTOLA"),
			TEXT("ANCORA"), TEXT("NAUFRAGO"), TEXT("MAREA"), TEXT("INCUDINE"), TEXT("MARTELLO"),
			TEXT("TUONO"), TEXT("LAMPO"), TEXT("GRANDINE"), TEXT("URNA"), TEXT("ALBA"), TEXT("VESPRO") };
		int32 Moon = 0;
		const int32 Pa = MoonParent(I, &Moon);
		FPlanetInfo P;
		P.Name = Names[I - SystemCount];
		P.Desc = FString::Printf(TEXT("LUNA DI %s. MAPPA PICCOLA, GRAVITA' BASSA, NIENTE ARIA"), *Parent.Name);
		const EPlanetLook L = MoonLook(Pa, Moon);
		P.Look = (uint8)L;
		P.Color = L == EPlanetLook::MoonSulfur ? FLinearColor(0.62f, 0.52f, 0.22f) : (L == EPlanetLook::MoonIce ? FLinearColor(0.6f, 0.75f, 0.85f) : FLinearColor(0.45f, 0.44f, 0.42f));
		P.Atmo = P.Color;
		P.BiomeMask = 0;
		P.Fauna = 4;
		P.Size = (float)(FMath::Max(PlanetVisualRadius(Parent.Size) * (Pa == 0 ? 0.27 : 0.07 + 0.04 * (Moon % 3)), 3.0e5) / PlanetVisualRadius(1.f));   // almeno 3 km: ci si deve poter girare intorno
		P.OrbitRadius = Parent.OrbitRadius;
		P.OrbitDays = Parent.OrbitDays;
		P.OrbitPhase = Parent.OrbitPhase;
		P.Tilt = 5.f;
		return P;
	}

	const FPlanetInfo& Planet(int32 Index)
	{
		{
			FReadScopeLock Lock(GPlanetLock);
			if (const TUniquePtr<FPlanetInfo>* Found = GPlanets.Find(Index)) { return **Found; }
		}
		if (IsMoon(Index))
		{
			const FPlanetInfo& Pa = Planet(MoonParent(Index));   // (prima di prendere il lucchetto)
			FWriteScopeLock Lock(GPlanetLock);
			if (const TUniquePtr<FPlanetInfo>* Found = GPlanets.Find(Index)) { return **Found; }
			return *GPlanets.Add(Index, MakeUnique<FPlanetInfo>(MakeMoon(Index, Pa)));
		}
		FWriteScopeLock Lock(GPlanetLock);
		if (const TUniquePtr<FPlanetInfo>* Found = GPlanets.Find(Index)) { return **Found; }
		return *GPlanets.Add(Index, MakeUnique<FPlanetInfo>(MakeSystem(Index, MakePlanet(Index))));
	}

	double EyeSysRadius() { return 1.3e7; }

	FVector3d SystemPos(int32 Index, double Days)
	{
		if (IsMoon(Index)) { int32 M = 0; const int32 Pa = MoonParent(Index, &M); return MoonPos(Pa, M, Days); }
		const FPlanetInfo& P = Planet(Index);
		const double A = P.OrbitPhase + 2.0 * PI * Days / FMath::Max(0.1f, P.OrbitDays);
		return FVector3d(FMath::Cos(A) * P.OrbitRadius, FMath::Sin(A) * P.OrbitRadius, FMath::Sin(A + Index) * P.OrbitRadius * 0.02);
	}

	FVector3d MoonPos(int32 Index, int32 Moon, double Days)
	{
		const double R = PlanetRadius(Index);
		const double Orbit = R * (Index == 0 ? 4.5 : 2.4 + 1.3 * Moon);
		const double A = Moon * 2.3 + Index + 2.0 * PI * Days / (0.7 + 0.9 * Moon);
		const double Inc = FMath::DegreesToRadians(4.0 + Moon * 3.0);
		const FVector3d Local(FMath::Cos(A) * Orbit, FMath::Sin(A) * Orbit * FMath::Cos(Inc), FMath::Sin(A) * Orbit * FMath::Sin(Inc));
		return SystemPos(Index, Days) + Local;
	}

	double MoonRadius(int32 Index, int32 Moon)
	{
		return PlanetRadius(MoonBody(Index, Moon));
	}

	EPlanetLook MoonLook(int32 Index, int32 Moon)
	{
		if (Index == 2) { static const EPlanetLook L[] = { EPlanetLook::MoonSulfur, EPlanetLook::MoonIce, EPlanetLook::Moon, EPlanetLook::MoonIce }; return L[Moon % 4]; }
		if (Index == 3) { static const EPlanetLook L[] = { EPlanetLook::MoonIce, EPlanetLook::Moon, EPlanetLook::MoonSulfur }; return L[Moon % 3]; }
		return EPlanetLook::Moon;
	}

	// ------------------------------------------------------------------
	// Rumore
	// ------------------------------------------------------------------
	static FORCEINLINE float P2(float X, float Y) { return FMath::PerlinNoise2D(FVector2D(X, Y)); }
	static FORCEINLINE float P3(float X, float Y, float Z) { return FMath::PerlinNoise3D(FVector(X, Y, Z)); }
	static FORCEINLINE float Smooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	float FGenerator::Fbm(float X, float Y, int32 Oct, float Off) const
	{
		const float S = (Seed % 997) * 0.131f + Off;
		float Sum = 0.f, Amp = 1.f, Norm = 0.f, F = 1.f;
		for (int32 i = 0; i < Oct; ++i)
		{
			Sum += P2(X * F + S + i * 17.3f, Y * F - S + i * 9.1f) * Amp;
			Norm += Amp;
			Amp *= 0.5f;
			F *= 2.03f;
		}
		return Sum / Norm * 1.6f;
	}

	float FGenerator::Ridged(float X, float Y, int32 Oct, float Off) const
	{
		const float S = (Seed % 997) * 0.173f + Off;
		float Sum = 0.f, Amp = 1.f, Norm = 0.f, F = 1.f, Prev = 1.f;
		for (int32 i = 0; i < Oct; ++i)
		{
			float N = 1.f - FMath::Abs(P2(X * F + S + i * 31.7f, Y * F + S * 0.7f - i * 13.3f) * 1.4f);
			N = FMath::Clamp(N, 0.f, 1.f);
			N *= N;
			Sum += N * Amp * Prev;
			Prev = N;
			Norm += Amp;
			Amp *= 0.5f;
			F *= 2.1f;
		}
		return Sum / Norm;
	}

	void FGenerator::RawHeight(int32 X, int32 Y, float& OutH, float& OutMountain, float* OutFlat) const
	{
		const float C = Fbm(X / 2400.f, Y / 2400.f, 4, 11.3f);
		const float Hills = Fbm(X / 320.f, Y / 320.f, 4, 57.1f);
		const float Detail = Fbm(X / 55.f, Y / 55.f, 2, 5.5f);
		const float MM = Fbm(X / 3000.f, Y / 3000.f, 3, 91.7f);
		OutMountain = Smooth(-0.02f, 0.32f, MM);
		const float R = Ridged(X / 850.f, Y / 850.f, 5, 23.9f);
		// le montagne: creste affilate, e qua e la' un picco che buca le nuvole
		const float Peak = Ridged(X / 260.f, Y / 260.f, 3, 61.3f);
		OutH = 47.f + C * 22.f + Hills * 8.f + Detail * 1.3f + (R * R * 165.f + Peak * Peak * Peak * 45.f * R) * OutMountain;
		// (Claude di Manu) la quota delle STRADE della citta' infinita: la terra senza creste ne' gobbe (pendenze dolci)
		float Flat = 47.f + C * 22.f + Hills * 5.f;
		// il mare: grandi bacini profondi
		const float Ocean = Smooth(0.16f, 0.32f, Fbm(X / 4600.f, Y / 4600.f, 3, 444.4f)) * (1.f - OutMountain);
		if (Ocean > 0.f)
		{
			const float Floor = WaterLevel - 17.f + Fbm(X / 140.f, Y / 140.f, 3, 8.8f) * 6.f;
			OutH = FMath::Lerp(OutH, FMath::Min(OutH, Floor), Ocean);
			Flat = FMath::Lerp(Flat, FMath::Min(Flat, Floor), Ocean);
		}
		// Attorno al punto di partenza niente mare ne' montagne a picco
		const float D0 = FMath::Sqrt((float)X * X + (float)Y * Y);
		const float Keep = 1.f - Smooth(900.f, 1900.f, D0);
		OutH = FMath::Lerp(OutH, FMath::Clamp(OutH, (float)WaterLevel + 8.f, 75.f), Keep);
		if (OutFlat) { *OutFlat = FMath::Lerp(Flat, FMath::Clamp(Flat, (float)WaterLevel + 8.f, 75.f), Keep); }
	}

	// Le citta' si chiedono di continuo (ogni colonna, ogni vertice lontano): cache condivisa fra i thread
	static FRWLock GCityLock;
	static TMap<uint64, TOptional<FCity>> GCityCache;

	bool FGenerator::CityInCell(int32 CellX, int32 CellY, FCity& Out) const
	{
		const uint64 Key = ((uint64)(uint32)CellX << 40) ^ ((uint64)(uint32)CellY << 16) ^ (uint64)(Seed & 0xFFFF);
		{
			FReadScopeLock R(GCityLock);
			if (const TOptional<FCity>* Hit = GCityCache.Find(Key))
			{
				if (Hit->IsSet()) { Out = Hit->GetValue(); return true; }
				return false;
			}
		}
		FCity C;
		const bool bOk = CityInCellUncached(CellX, CellY, C);
		{
			FWriteScopeLock W(GCityLock);
			GCityCache.Add(Key, bOk ? TOptional<FCity>(C) : TOptional<FCity>());
		}
		if (bOk) { Out = C; }
		return bOk;
	}

	bool FGenerator::CityInCellUncached(int32 CellX, int32 CellY, FCity& Out) const
	{
		if (CellX == 0 && CellY == 0)
		{
			// la capitale dei Seguaci (Terra), sempre uguale
			Out = WarCities(0)[0];
			return true;
		}
		// (Manu) LA GUERRA GALATTICA: le citta' sono solo quelle da conquistare del pianeta (grandi e poche)
		const int32 Pl = PlanetAt(CellX * CityCell + CityCell / 2);
		for (const FCity& C : WarCities(Pl))
		{
			if (FloorDiv(C.Center.X, CityCell) == CellX && FloorDiv(C.Center.Y, CityCell) == CellY && C.Center != FIntPoint(0, 0))
			{
				Out = C;
				return true;
			}
		}
		return false;
	}

	// (Manu) LE CITTA' DA CONQUISTARE: scelte una volta per pianeta (fra le celle della griglia delle citta'), lontane fra loro
	// e dalle basi-casa delle fazioni. Cache condivisa fra i thread (le chiede ogni colonna generata).
	static FRWLock GWarCityLock;
	static TMap<uint64, TUniquePtr<TArray<FCity>>> GWarCities;   // puntatori: l'array non si sposta quando la mappa cresce

	/** (Claude di Manu) I distretti stanno sulla stessa griglia di strade della citta' infinita: i viali continuano dritti. */
	static FIntPoint OnStreetGrid(const FIntPoint& P)
	{
		constexpr int32 L = FGenerator::LotPitch;
		return FIntPoint(FloorDiv(P.X + L / 2, L) * L, FloorDiv(P.Y + L / 2, L) * L);
	}

	const TArray<FCity>& FGenerator::WarCities(int32 Pl) const
	{
		const uint64 Key = ((uint64)(uint32)Pl << 32) | (uint64)Seed;
		{
			FReadScopeLock R(GWarCityLock);
			if (const TUniquePtr<TArray<FCity>>* Hit = GWarCities.Find(Key)) { return **Hit; }
		}
		TArray<FCity> Out;
		if (IsMoon(Pl))
		{
			FWriteScopeLock Wl(GWarCityLock);   // (Claude di Simo) sulle lune niente citta'
			if (const TUniquePtr<TArray<FCity>>* Hit = GWarCities.Find(Key)) { return **Hit; }
			return *GWarCities.Add(Key, MakeUnique<TArray<FCity>>());
		}
		const int32 PCX = Pl * PlanetSpacing;
		const int32 CapFac = Pl == 0 ? 0 : (Pl == 3 ? 1 : (Pl == 8 ? 2 : -1));
		if (CapFac >= 0)
		{
			// LA CAPITALE della fazione: la prima citta' del suo pianeta, dove nascono i giocatori. Terra: al centro del mondo;
			// Corona e Ossario: vicino al centro, dove la terra e' piu' piana e asciutta
			FCity Home;
			Home.Seed = Hash(CapFac, 0, Seed ^ 0xC17C17u);
			Home.Center = FIntPoint(PCX, 0);
			Home.Radius = CapitalRadius;
			Home.Capital = (uint8)CapFac;
			float CH, CM;
			if (Pl != 0)
			{
				int32 BestBad = 999;
				for (int32 Ring = 0; Ring < 8 && BestBad > 0; ++Ring)
				for (int32 a = 0; a < (Ring ? 12 : 1) && BestBad > 0; ++a)
				{
					const FIntPoint C(PCX + 900 + FMath::RoundToInt(FMath::Cos(a * PI / 6.f) * Ring * 260.f), -700 + FMath::RoundToInt(FMath::Sin(a * PI / 6.f) * Ring * 260.f));
					int32 Bad = 0;
					for (int32 k = 0; k < 24; ++k)
					{
						const float R = k < 12 ? CapitalRadius : CapitalRadius * 0.5f;
						RawHeight(C.X + FMath::RoundToInt(FMath::Cos(k * PI / 6.f) * R), C.Y + FMath::RoundToInt(FMath::Sin(k * PI / 6.f) * R), CH, CM);
						Bad += (CH < WaterLevel + 4 || CH > 95.f || CM > 0.35f) ? 1 : 0;
					}
					if (Bad < BestBad) { BestBad = Bad; Home.Center = C; }
				}
			}
			RawHeight(Home.Center.X, Home.Center.Y, CH, CM);
			Home.Center = OnStreetGrid(Home.Center);
			Home.Ground = FMath::Clamp(FMath::RoundToInt(CH), WaterLevel + 16, 82);   // (sotto c'e' il bunker: sopra il mare)
			Out.Add(Home);
		}
		// quante: dipende dal pianeta (i giganti ne hanno di piu')
		const float Size = Planet(Pl).Size;
		const int32 Want = FMath::Clamp(3 + FMath::RoundToInt(Size / 0.55f * 6.f), 3, 9);
		// le zone delle basi-casa delle fazioni: niente citta' sopra (Terra: attorno alla citta' di casa; Corona e Ossario: la base)
		TArray<FVector2f> NoGo;
		TArray<float> NoGoR;
		if (CapFac >= 0) { NoGo.Add(FVector2f(Out[0].Center.X, Out[0].Center.Y)); NoGoR.Add(CapitalRadius + 560.f); }
		struct FCand { FCity C; float Score; bool bWet; };
		TArray<FCand> Cands;
		const int32 Half = PlanetTile / 2 / CityCell + 1;
		const int32 C0 = FloorDiv(PCX, CityCell);
		for (int32 cy = -Half; cy <= Half; ++cy)
		for (int32 cx = C0 - Half; cx <= C0 + Half; ++cx)
		{
			if (cx == 0 && cy == 0) { continue; }
			const uint32 H = Hash(cx, cy, Seed ^ 0xC17C17u);
			FCity C;
			C.Seed = H;
			C.Center = FIntPoint(cx * CityCell + 300 + (int32)(Hash01(H * 7u + 1u) * 680.f), cy * CityCell + 300 + (int32)(Hash01(H * 13u + 5u) * 680.f));
			C.Center = OnStreetGrid(C.Center);
			C.Radius = 420.f + Hash01(H * 3u + 9u) * 380.f;
			if (PlanetAt(C.Center.X) != Pl) { continue; }
			if (EdgeDistance(C.Center.X, C.Center.Y) < (int32)C.Radius + EdgeSea + 200) { continue; }
			bool bFree = true;
			for (int32 k = 0; k < NoGo.Num(); ++k) { bFree &= FVector2f(C.Center.X - NoGo[k].X, C.Center.Y - NoGo[k].Y).Size() > NoGoR[k] + C.Radius; }
			if (!bFree) { continue; }
			float CH, CM;
			RawHeight(C.Center.X, C.Center.Y, CH, CM);
			if (CM > 0.55f) { continue; }
			C.Ground = FMath::Clamp(FMath::RoundToInt(CH), WaterLevel + 5, 82);
			// una citta' su quattro e' un distretto industriale (fabbriche, ciminiere)
			C.Kind = Hash01(H * 41u + 3u) < 0.25f ? 1 : 0;
			const bool bWet = CH < WaterLevel + 3;
			Cands.Add({ C, Hash01(H * 97u + 11u) - (CM > 0.35f ? 0.4f : 0.f), bWet });
		}
		Cands.Sort([](const FCand& A, const FCand& B) { return A.Score > B.Score; });
		// prima solo sulla terra asciutta, poi (pianeti di mare) anche sulle isole
		for (int32 Pass = 0; Pass < 2 && Out.Num() < Want; ++Pass)
		{
			for (const FCand& K : Cands)
			{
				if (Out.Num() >= Want) { break; }
				if (K.bWet && Pass == 0) { continue; }
				bool bOk = true;
				for (const FCity& O : Out) { bOk &= FVector2f(K.C.Center.X - O.Center.X, K.C.Center.Y - O.Center.Y).Size() > K.C.Radius + O.Radius + 520.f; }
				if (bOk) { Out.Add(K.C); }
			}
		}
		FWriteScopeLock W(GWarCityLock);
		if (const TUniquePtr<TArray<FCity>>* Hit = GWarCities.Find(Key)) { return **Hit; }
		return *GWarCities.Add(Key, MakeUnique<TArray<FCity>>(MoveTemp(Out)));
	}

	FIntPoint FGenerator::CityFortSpot(const FCity& City, int32 K)
	{
		const float A = Hash01(City.Seed * 59u + 17u) * 2.f * PI + K * (PI + 0.7f);
		const float D = City.Radius + 150.f;
		return FIntPoint(City.Center.X + FMath::RoundToInt(FMath::Cos(A) * D), City.Center.Y + FMath::RoundToInt(FMath::Sin(A) * D));
	}

	bool FGenerator::FindCity(int32 X, int32 Y, FCity& Out, float Margin) const
	{
		const int32 CX = FloorDiv(X, CityCell), CY = FloorDiv(Y, CityCell);
		float Best = 1e9f;
		bool bFound = false;
		for (int32 dy = -1; dy <= 1; ++dy)
		{
			for (int32 dx = -1; dx <= 1; ++dx)
			{
				FCity C;
				if (!CityInCell(CX + dx, CY + dy, C))
				{
					continue;
				}
				const float D = FVector2f(X - C.Center.X, Y - C.Center.Y).Size() - C.Radius;
				if (D < Margin && D < Best)
				{
					Best = D;
					Out = C;
					bFound = true;
				}
			}
		}
		return bFound;
	}

	FColumnSample FGenerator::Sample(int32 X, int32 Y) const
	{
		FColumnSample S;
		float H, MM, Flat;
		WrapVoxel(X, Y);   // PIANETI FINITI: oltre il bordo la mappa si ripete
		if (IsMoon(PlanetAt(X))) { return SampleMoon(X, Y); }
		RawHeight(X, Y, H, MM, &Flat);
		// --- GLI AMBIENTI DEI PIANETI (PIANETI.md): il rilievo che ognuno ha solo lui ---
		uint8 Feature = 0;   // 1 lava, 2 ghiaccio (cono), 3 oasi, 4 canyon
		const int32 Pl0 = PlanetAt(X);
		// un cono (vulcano) nella sua cella: alto Hgt, raggio R, con la bocca in cima
		auto Cone = [&](int32 Cell, float R, float Hgt, uint32 Salt, uint8 MouthFeature)
		{
			const int32 Cx = FloorDiv(X, Cell), Cy = FloorDiv(Y, Cell);
			const uint32 Hc = Hash(Cx, Cy, Seed ^ Salt);
			if (Hash01(Hc) > 0.6f) { return; }
			const float Px = Cx * Cell + Cell * 0.3f + Hash01(Hc * 3u) * Cell * 0.4f;
			const float Py = Cy * Cell + Cell * 0.3f + Hash01(Hc * 5u) * Cell * 0.4f;
			const float D = FVector2f(X - Px, Y - Py).Size();
			if (D >= R) { return; }
			const float K = 1.f - D / R;
			float Up = K * K * (3.f - 2.f * K) * Hgt;
			if (D < R * 0.16f) { Up -= (R * 0.16f - D) * 1.2f; Feature = MouthFeature; }   // la bocca
			H += Up;
			Flat += Up;
			MM = FMath::Max(MM, K);
		};
		switch (Pl0)
		{
		case 1:   // RUGGINE: canyon rossi, gole strette e profonde
		{
			const float Cn = FMath::Abs(Fbm(X / 650.f, Y / 650.f, 3, 911.f));
			if (Cn < 0.07f) { const float Dn = FMath::Sqrt(1.f - Cn / 0.07f) * 30.f; H -= Dn; Flat -= Dn; Feature = 4; }
			break;
		}
		case 3:   // CORONA: le oasi nel deserto d'oro (un laghetto, il verde intorno)
		{
			const int32 Cell = 900;
			const int32 Cx = FloorDiv(X, Cell), Cy = FloorDiv(Y, Cell);
			const uint32 Hc = Hash(Cx, Cy, Seed ^ 0x0A515u);
			const float Px = Cx * Cell + 250.f + Hash01(Hc * 3u) * 400.f, Py = Cy * Cell + 250.f + Hash01(Hc * 5u) * 400.f;
			const float D = FVector2f(X - Px, Y - Py).Size();
			if (Hash01(Hc) < 0.55f && D < 70.f)
			{
				H = FMath::Lerp(H, WaterLevel + 3.f, 1.f - Smooth(40.f, 70.f, D));
				Flat = FMath::Lerp(Flat, WaterLevel + 3.f, 1.f - Smooth(40.f, 70.f, D));
				if (D < 18.f) { H = Flat = WaterLevel - 2.f; }
				Feature = 3;
			}
			break;
		}
		case 4:   // GELO: vulcani di ghiaccio (geyser)
			Cone(800, 70.f, 34.f, 0x6E15u, 2);
			break;
		case 5:   // VELO: paludi gialle, quasi tutto basso e bagnato
			H = FMath::Lerp(H, WaterLevel + 1.5f, 0.55f);
			Flat = FMath::Lerp(Flat, WaterLevel + 1.5f, 0.5f);
			break;
		case 6:   // BRACE: fiumi di lava e vulcani attivi
		{
			const float Lr = FMath::Abs(Fbm(X / 900.f, Y / 900.f, 3, 577.f));
			if (Lr < 0.03f)
			{
				H = FMath::Lerp(H, WaterLevel + 4.f, 1.f - (Lr / 0.03f) * 0.6f);
				Flat = FMath::Lerp(Flat, WaterLevel + 4.f, 1.f - (Lr / 0.03f) * 0.6f);
				if (Lr < 0.018f) { Feature = 1; }
			}
			Cone(1400, 380.f, 110.f, 0x7011Cu, 1);
			break;
		}
		case 9:   // ABISSO: il mare quasi senza fine, solo isole
			H -= 12.f;
			Flat -= 12.f;
			break;
		default: break;
		}
		// il mare del bordo: la terra finisce prima del bordo, cosi' il giro del pianeta non ha cuciture
		const int32 Edge = EdgeDistance(X, Y);
		if (Edge < EdgeSea)
		{
			const float K = 1.f - Smooth(40.f, (float)EdgeSea, (float)Edge);
			H = FMath::Lerp(H, WaterLevel - 16.f, K);
			Flat = FMath::Lerp(Flat, WaterLevel - 16.f, K);
			MM *= 1.f - K;
		}
		const int32 PlanetIdx = PlanetAt(X);
		const FPlanetInfo* PInfo = &Planet(PlanetIdx);   // anche Terra ha i suoi biomi (PIANETI.md)
		if (PInfo)
		{
			// ogni pianeta ha il suo rilievo (piatto, mosso, montagne altissime)
			H = WaterLevel + 6.f + (H - WaterLevel - 6.f) * PInfo->Hills;
			Flat = WaterLevel + 6.f + (Flat - WaterLevel - 6.f) * FMath::Min(PInfo->Hills, 1.f);
		}
		S.MountainMask = MM;
		const float Temp = Fbm(X / 2600.f, Y / 2600.f, 3, 100.f);
		const float Moist = Fbm(X / 2100.f, Y / 2100.f, 3, -50.f);
		// i biomi strani: palude di carne (umido), deserto di vetro (secco)
		const float Weird = Fbm(X / 3200.f, Y / 3200.f, 2, 313.f);
		const float WeirdW = Smooth(0.28f, 0.4f, Weird) * (1.f - MM);
		const float SwampW = WeirdW * Smooth(-0.14f, 0.0f, Moist);
		const float DesertW = WeirdW * (1.f - Smooth(-0.14f, 0.0f, Moist));
		H = FMath::Lerp(H, WaterLevel + 2.5f + Fbm(X / 40.f, Y / 40.f, 2, 7.7f) * 3.f, SwampW * 0.85f);
		H += DesertW * (FMath::Sin(X / 23.f + Fbm(X / 90.f, Y / 90.f, 2, 3.3f) * 4.f) * 3.5f + 3.f);

		if (EyeDeep::Lift(X, Y, H, Flat, MM) > 0.f) { S.MountainMask = MM; }   // (Claude di Manu) la montagna sopra la citta' sepolta (solo in campagna)
		// --- (Claude di Manu) LA CITTA' INFINITA: strade e palazzi dappertutto, tranne sulle montagne vere, nel mare del bordo e
		// dove la lava passa. Nelle zone CROLLATE il terreno del pianeta (dune, neve, bosco, crateri) ha sepolto le strade.
		{
			const float Urban = (1.f - Smooth(0.6f, 0.9f, MM)) * Smooth(EdgeSea * 0.35f, EdgeSea * 0.6f, (float)Edge);
			const float Fall = Smooth(0.2f, 0.34f, Fbm(X / 850.f, Y / 850.f, 2, 777.7f));
			S.Collapsed = Fall;
			S.Urban = (Feature == 0) ? Urban : 0.f;   // niente strade dentro la lava, i canyon, le oasi
			S.Sprawl = S.Urban * (1.f - Fall);
			S.Feature = Feature;
			const float Buried = FMath::Max(H, Flat + 2.f + 5.f * Fall);   // le zone crollate stanno un po' sopra le strade sepolte
			H = FMath::Lerp(H, FMath::Lerp(Flat, FMath::Min(Buried, Flat + 26.f), Fall), Urban);
		}
		// (Claude di Simo) ABISSO, le FOSSE: canali di mare profondi 14 metri che girano fra le isole e i quartieri affondati. Ci si naviga
		// in barca e ci si va sotto col sottomarino (Terra/EyeSea). Li' niente strade ne' palazzi; le citta' restano com'erano.
		if (PlanetIdx == 9)
		{
			const float Cn = FMath::Abs(Fbm(X / 1300.f, Y / 1300.f, 3, 1234.f));
			const float K = 1.f - Smooth(0.065f, 0.125f, Cn);
			if (K > 0.f)
			{
				const float Bed = WaterLevel - 28.f + 3.f * P2(X / 21.f, Y / 21.f);
				H = FMath::Lerp(H, FMath::Min(H, Bed), K);
				Flat = FMath::Lerp(Flat, FMath::Min(Flat, Bed), K);
				if (K > 0.03f) { S.Urban = S.Sprawl = 0.f; }
			}
		}
		FCity City;
		float CoreD = 1e6f;
		if (FindCity(X, Y, City))
		{
			const float D = FVector2f(X - City.Center.X, Y - City.Center.Y).Size();
			S.CityWeight = 1.f - Smooth(City.Radius, City.Radius + 85.f, D);
			S.CityGround = City.Ground;
			S.CityCenter = City.Center;
			S.CityRadius = City.Radius;
			S.CityKind = City.Kind;
			// (Claude di Manu) la piazza del nucleo: un isolato dentro la citta', pavimentato
			const float Even = S.CityWeight;
			if (D < City.Radius) { const FIntPoint Core = CityCoreSpot(City); CoreD = FVector2f(X - Core.X, Y - Core.Y).Size(); }
			H = FMath::Lerp(H, (float)City.Ground, Even);
			Flat = FMath::Lerp(Flat, (float)City.Ground, Even);
		}
		S.Height = FMath::Clamp(FMath::RoundToInt(H), 4, WorldHeight - 4);
		S.StreetZ = FMath::Clamp(FMath::RoundToInt(Flat), 4, WorldHeight - 4);

		if (S.CityWeight > 0.5f)
		{
			S.Biome = (S.CityKind == 1) ? EBiome::Industrial : EBiome::City;
			S.Top = (S.CityKind == 1) ? Concrete : Rubble;
			S.Sub = Dirt;
		}
		else if (S.Height <= WaterLevel - 6)
		{
			S.Biome = EBiome::Sea;
			S.Top = (P2(X / 17.f, Y / 17.f) > 0.2f) ? Pebbles : Sand;
			S.Sub = Sand;
		}
		else if (S.Height <= WaterLevel + 1)
		{
			S.Biome = EBiome::Shore;
			S.Top = (S.Height <= WaterLevel - 2) ? DarkRock : Ash;
			S.Sub = Dirt;
		}
		else if (S.MountainMask > 0.4f && S.Height > 76)
		{
			S.Biome = EBiome::Mountains;
			S.Top = (S.Height > 150 + P2(X / 30.f, Y / 30.f) * 12.f) ? AshSnow : Rock;
			S.Sub = Rock;
		}
		else if (Moist > 0.12f)
		{
			S.Biome = (Temp > 0.f) ? EBiome::Fungal : EBiome::EyeForest;
			S.Top = (S.Biome == EBiome::Fungal) ? Moss : RedGrass;
			S.Sub = Dirt;
		}
		else if (Temp > 0.1f)
		{
			S.Biome = EBiome::Crater;
			S.Top = Ash;
			S.Sub = Dirt;
		}
		else
		{
			S.Biome = EBiome::Ashlands;
			S.Top = AshGrass;
			S.Sub = Dirt;
		}
		if (S.CityWeight < 0.05f && S.Biome != EBiome::Mountains && S.Biome != EBiome::Sea)
		{
			if (SwampW > 0.5f && S.Height > WaterLevel - 3)
			{
				S.Biome = EBiome::FleshSwamp;
				S.Top = FleshDark;
				S.Sub = Flesh;
			}
			else if (DesertW > 0.5f && S.Biome != EBiome::Shore)
			{
				S.Biome = EBiome::GlassDesert;
				S.Top = Sand;
				S.Sub = Sand;
			}
			else if (Temp < -0.3f && S.Biome != EBiome::Shore && S.Biome != EBiome::Fungal)
			{
				S.Biome = EBiome::Winter;
				S.Top = AshSnow;
				S.Sub = Dirt;
			}
		}
		// gli altri pianeti: solo i loro biomi (gli altri diventano uno dei loro, scelto dal clima)
		if (PInfo && S.Biome != EBiome::City && S.Biome != EBiome::Industrial && S.Biome != EBiome::Sea && S.Biome != EBiome::Shore
			&& !(PInfo->BiomeMask & (1u << (uint32)S.Biome)))
		{
			EBiome Allowed[16];
			int32 N = 0;
			for (int32 b = 0; b < (int32)EBiome::Num; ++b)
			{
				const EBiome B = (EBiome)b;
				if ((PInfo->BiomeMask & (1u << b)) && B != EBiome::City && B != EBiome::Industrial && B != EBiome::Sea && B != EBiome::Shore) { Allowed[N++] = B; }
			}
			if (N > 0)
			{
				const float Pick = FMath::Clamp((Temp + Moist) * 0.5f + 0.5f, 0.f, 0.999f);
				S.Biome = Allowed[FMath::Clamp((int32)(Pick * N), 0, N - 1)];
				switch (S.Biome)
				{
				case EBiome::EyeForest: S.Top = RedGrass; S.Sub = Dirt; break;
				case EBiome::Fungal: S.Top = Moss; S.Sub = Dirt; break;
				case EBiome::Crater: S.Top = Ash; S.Sub = Dirt; break;
				case EBiome::Mountains: S.Top = Rock; S.Sub = Rock; break;
				case EBiome::FleshSwamp: S.Top = FleshDark; S.Sub = Flesh; break;
				case EBiome::GlassDesert: S.Top = Sand; S.Sub = Sand; break;
				case EBiome::Winter: S.Top = AshSnow; S.Sub = Dirt; break;
				default: S.Top = AshGrass; S.Sub = Dirt; break;
				}
			}
		}
		// Chiazze: il suolo non e' mai uniforme
		const float Patch = P2(X / 13.f + 3.3f, Y / 13.f - 7.1f);
		if (S.Biome == EBiome::Ashlands && Patch > 0.35f) { S.Top = Ash; }
		if (S.Biome == EBiome::EyeForest && Patch > 0.45f) { S.Top = Dirt; }
		if (S.Biome == EBiome::Fungal && Patch > 0.4f) { S.Top = PaleCap; }
		if (S.Biome == EBiome::Crater && Patch > 0.3f) { S.Top = Scorched; }
		if (S.Biome == EBiome::Mountains && Patch > 0.45f && S.Height < 140) { S.Top = DarkRock; }
		if (S.Biome == EBiome::FleshSwamp && Patch > 0.35f) { S.Top = (Patch > 0.6f) ? Vein : Flesh; }
		if (S.Biome == EBiome::GlassDesert && Patch > 0.42f) { S.Top = FusedGlass; }
		if (S.Biome == EBiome::Winter && Patch > 0.45f) { S.Top = Ice; }
		if (S.CityWeight > 0.05f && S.CityWeight <= 0.5f) { S.Top = (Patch > 0.f) ? Rubble : AshGrass; }
		if (S.Biome == EBiome::Industrial && Patch > 0.5f) { S.Top = Oil; }
		// --- IL SUOLO DI OGNI PIANETA (PIANETI.md) ---
		const bool bWild = S.CityWeight < 0.3f && S.Biome != EBiome::Sea;
		if (bWild)
		{
			switch (PlanetIdx)
			{
			case 1:   // RUGGINE: terra rossa e bruciata, i canyon di roccia scura
				S.Top = (Feature == 4) ? ((Patch > 0.1f) ? DarkRock : Scorched) : ((Patch > 0.25f) ? Scorched : RedGrass);
				if (Feature == 4) { S.Sub = Rock; }
				break;
			case 2:   // GRAN BANDA: la giungla che brilla
				if (S.Biome != EBiome::Shore) { S.Top = (Patch > 0.88f) ? JellyGlow : Moss; }   // qua e la' il suolo brilla (non tutto: acceca)
				break;
			case 3:   // CORONA: sabbia d'oro (qua e la' oro vero), le oasi verdi
				if (Feature == 3 && S.Height > WaterLevel) { S.Biome = EBiome::EyeForest; S.Top = Moss; }
				else if (S.Biome == EBiome::GlassDesert) { S.Top = (Patch > 0.62f) ? HaloGold : Sand; }
				break;
			case 4:   // GELO: i laghi sono ghiacciati, i geyser di ghiaccio
				if (S.Height <= WaterLevel + 1 && Edge >= EdgeSea) { S.Sprawl = 0.f; S.Height = WaterLevel + 1; S.Top = Ice; S.Biome = EBiome::Winter; }
				if (Feature == 2) { S.Top = Ice; S.Sub = Ice; }
				break;
			case 5:   // VELO: paludi gialle
				if (S.Biome == EBiome::FleshSwamp || S.Biome == EBiome::Shore) { S.Top = (Patch > 0.3f) ? Sand : Moss; S.Sub = Dirt; }
				break;
			case 6:   // BRACE: la lava (fiumi e bocche dei vulcani) e la cenere
				if (Feature == 1) { S.Top = Ember; S.Sub = DarkRock; S.Biome = EBiome::Ashlands; }
				else if (S.Biome == EBiome::Ashlands) { S.Top = (Patch > 0.2f) ? Ash : Scorched; }
				break;
			case 7:   // SELVA: muschio sotto gli alberi
				if (S.Biome == EBiome::EyeForest && Patch < 0.45f) { S.Top = Moss; }
				break;
			case 8:   // OSSARIO: le pianure d'ossa
				if (S.Biome == EBiome::Ashlands) { S.Top = (Patch > 0.3f) ? Pebbles : Bone; S.Sub = Bone; }
				break;
			case 9:   // ABISSO: coralli sulle coste
				if (S.Biome == EBiome::Shore) { S.Top = Coral; }
				break;
			default: break;
			}
		}
		// (Claude di Manu) il nome del posto: dove ci sono le strade sei in citta' (S.Top resta quello del clima: la neve, la sabbia
		// e il muschio che coprono l'asfalto qua e la', vedi PaveSprawl)
		if (S.Sprawl > 0.5f && S.CityWeight <= 0.5f && S.Height > WaterLevel + 1) { S.Biome = EBiome::City; }
		if (CoreD < 24.f) { S.Top = Concrete; }
		return S;
	}

	FIntPoint FGenerator::CityCoreSpot(const FCity& C)
	{
		// DENTRO LA CITTA' (Manu): in mezzo a un isolato, a meta' strada fra due quartieri (gli stessi angoli di WarCrossings),
		// fuori dalla piazza del governo e dal porto spaziale delle capitali
		const int32 ND = FMath::Clamp(FMath::RoundToInt(C.Radius / 150.f), 2, 5);
		const float A0 = Hash01(C.Seed * 71u + 3u) * 2.f * PI;
		FIntPoint Best = C.Center;
		for (int32 k = 0; k < ND * 2; ++k)
		{
			const float A = A0 + (k % ND + 0.5f) * 2.f * PI / ND, R = C.Radius * (k < ND ? 0.62f : 0.45f);
			const int32 LX = FMath::FloorToInt(FMath::Cos(A) * R / LotPitch), LY = FMath::FloorToInt(FMath::Sin(A) * R / LotPitch);
			Best = FIntPoint(C.Center.X + LX * LotPitch + StreetWidth + (LotPitch - StreetWidth) / 2, C.Center.Y + LY * LotPitch + StreetWidth + (LotPitch - StreetWidth) / 2);
			if (!IsCityPlaza(C, LX, LY) && !IsCapitalBase(C, LX, LY)) { break; }
		}
		return Best;
	}

	bool FGenerator::CoreNear(int32 X, int32 Y, float Dist) const
	{
		FCity C;
		if (!FindCity(X, Y, C)) { return false; }
		const FIntPoint P = CityCoreSpot(C);
		return FVector2f(X - P.X, Y - P.Y).Size() < Dist;
	}

	void FGenerator::WarCrossings(const FCity& C, FIntPoint& OutGov, TArray<FIntPoint>& OutDistricts)
	{
		// gli incroci delle strade: ogni LotPitch voxel dal centro, larghi StreetWidth (la stessa regola di EyeConquest::Layout)
		auto Snap = [&C](float X, float Y)
		{
			const int32 IX = FMath::RoundToInt((X - C.Center.X - StreetWidth * 0.5f) / LotPitch);
			const int32 IY = FMath::RoundToInt((Y - C.Center.Y - StreetWidth * 0.5f) / LotPitch);
			return FIntPoint(C.Center.X + IX * LotPitch + StreetWidth / 2, C.Center.Y + IY * LotPitch + StreetWidth / 2);
		};
		OutGov = C.Radius > 380.f ? C.Center : Snap(C.Center.X, C.Center.Y);
		OutDistricts.Reset();
		const int32 ND = FMath::Clamp(FMath::RoundToInt(C.Radius / 150.f), 2, 5);
		const float A0 = Hash01(C.Seed * 71u + 3u) * 2.f * PI;
		for (int32 d = 0; d < ND; ++d)
		{
			const float A = A0 + d * 2.f * PI / ND;
			const float R = C.Radius * (0.55f + 0.12f * Hash01(C.Seed * 13u + d * 7u));
			const FIntPoint At = Snap(C.Center.X + FMath::Cos(A) * R, C.Center.Y + FMath::Sin(A) * R);
			if (At == OutGov || OutDistricts.Contains(At)) { continue; }
			OutDistricts.Add(At);
		}
	}

	bool FGenerator::IsBarracksLot(const FCity& City, int32 LotX, int32 LotY)
	{
		FIntPoint Gov;
		TArray<FIntPoint> D;
		WarCrossings(City, Gov, D);
		if (City.Radius <= 380.f) { D.Add(Gov); }
		for (const FIntPoint& P : D)
		{
			// l'incrocio sta nell'angolo basso del suo lotto: (P - centro - meta' strada) e' un multiplo esatto del passo
			if ((P.X - City.Center.X - StreetWidth / 2) / LotPitch == LotX && (P.Y - City.Center.Y - StreetWidth / 2) / LotPitch == LotY) { return true; }
		}
		return false;
	}

	FBuilding FGenerator::BuildingAt(const FCity& City, int32 LotX, int32 LotY) const
	{
		FBuilding B;
		const int32 BaseX = City.Center.X + LotX * LotPitch, BaseY = City.Center.Y + LotY * LotPitch;
		const float Cx = BaseX + LotPitch * 0.5f - City.Center.X, Cy = BaseY + LotPitch * 0.5f - City.Center.Y;
		const float D = FMath::Sqrt(Cx * Cx + Cy * Cy);
		if (D > City.Radius - 20.f)
		{
			return B;
		}
		if (EyeTown::PalaceLot(City, LotX, LotY, B)) { return B; }   // (Claude delle costruzioni) il palazzo della capitale
		const uint32 H = Hash(LotX, LotY, City.Seed ^ 0xB111Du);
		if (Hash01(H) < 0.1f && !(City.Center == FIntPoint(0, 0) && LotX == 1 && LotY == -3))
		{
			return B; // lotto vuoto: una piazza di macerie
		}
		// (Manu) la piazza del governo, in mezzo alle citta' grandi: li' c'e' la caserma del governo; e il porto spaziale;
		// e i lotti delle caserme dei quartieri (Terra/EyeWar, EyeBarracks.cpp)
		if (IsCityPlaza(City, LotX, LotY) || IsCapitalBase(City, LotX, LotY) || IsBarracksLot(City, LotX, LotY))
		{
			return B;
		}
		if (const FIntPoint Core = CityCoreSpot(City); Core.X >= BaseX && Core.X < BaseX + LotPitch && Core.Y >= BaseY && Core.Y < BaseY + LotPitch)
		{
			return B;   // (Claude di Manu) la piazza del nucleo
		}
		B.bValid = true;
		B.Seed = H;
		// (Claude di Manu) lo stile: la civilta' che ha costruito il pianeta; le capitali quello della loro fazione
		B.Style = City.Capital < 3 ? (uint8)City.Capital : CityStyle(PlanetAt(City.Center.X));
		const int32 Inner = LotPitch - StreetWidth;
		int32 W = 22 + (int32)(Hash01(H * 3u) * (Inner - 26));
		int32 L = 22 + (int32)(Hash01(H * 5u) * (Inner - 26));
		if (B.Style != 0) { W = L = FMath::Max3(W, L, 30); }   // guglie e torri d'ossa hanno la pianta quadrata
		const int32 OX = StreetWidth + 2 + (int32)(Hash01(H * 7u) * FMath::Max(0, Inner - 4 - W));
		const int32 OY = StreetWidth + 2 + (int32)(Hash01(H * 11u) * FMath::Max(0, Inner - 4 - L));
		B.Min = FIntPoint(BaseX + OX, BaseY + OY);
		B.Max = FIntPoint(B.Min.X + W - 1, B.Min.Y + L - 1);
		B.Ground = City.Ground;
		const float Central = 1.f - FMath::Clamp(D / City.Radius, 0.f, 1.f);
		const float Tall = 14.f + Central * Central * 120.f + Hash01(H * 17u) * (20.f + Central * 30.f);
		B.Height = FMath::Clamp((int32)Tall / 7 * 7 + 1, 8, WorldHeight - City.Ground - 6);
		B.Ruin = FMath::Clamp(Hash01(H * 19u) * 1.15f, 0.f, 1.f);
		const float M = Hash01(H * 23u);
		B.Wall = (M < 0.5f) ? Concrete : (M < 0.8f ? Brick : ConcreteDark);
		// (Manu) LE CITTA' DEI PIANETI: ognuna fatta della roba del suo mondo (Corona bianca e oro, Ossario d'ossa, Gelo di ghiaccio...)
		switch (PlanetAt(City.Center.X))
		{
		case 1: case 10: B.Wall = (M < 0.45f) ? RustMetal : (M < 0.8f ? Brick : ScrapWall); break;          // Ruggine, Forgia
		case 2: B.Wall = (M < 0.5f) ? PaleCap : (M < 0.8f ? Coral : TileWhite); break;                     // Gran Banda
		case 3: B.Wall = (M < 0.55f) ? Marble : (M < 0.85f ? TileWhite : Gold); break;                     // Corona: la citta'-cattedrale
		case 4: case 14: B.Wall = (M < 0.4f) ? Ice : (M < 0.75f ? TileWhite : Steel); break;              // Gelo, Aurora
		case 5: B.Wall = (M < 0.5f) ? Moss : (M < 0.8f ? ConcreteDark : Tile); break;                      // Velo
		case 6: case 13: B.Wall = (M < 0.5f) ? DarkRock : (M < 0.8f ? Scorched : ConcreteDark); break;    // Brace, Cineraria
		case 7: B.Wall = (M < 0.5f) ? Plank : (M < 0.8f ? Bark : Brick); break;                           // Selva
		case 8: B.Wall = (M < 0.5f) ? Bone : (M < 0.8f ? FleshDark : Vein); break;                        // Ossario: l'alveare
		case 9: B.Wall = (M < 0.5f) ? Coral : (M < 0.8f ? Hull : TileWhite); break;                       // Abisso
		case 11: B.Wall = (M < 0.5f) ? Sand : (M < 0.8f ? FusedGlass : Marble); break;                    // Miraggio
		case 12: B.Wall = (M < 0.5f) ? Steel : (M < 0.8f ? GlassDark : Hull); break;                      // Tempesta
		default: break;
		}
		// LE CAPITALI: intatte, coi materiali della fazione (i Seguaci cemento e acciaio, i Fedeli marmo, gli Fnord ossa e carne)
		if (City.Capital < 3)
		{
			B.Ruin = 0.f;
			switch (City.Capital)
			{
			case 0: B.Wall = (M < 0.4f) ? FleshRed : (M < 0.75f ? RustMetal : Steel); break;   // (Claude di Simo) carne e metallo rosso
			case 1: B.Wall = (M < 0.55f) ? Marble : (M < 0.85f ? MarbleGold : TileWhite); break;
			default: B.Wall = (M < 0.45f) ? BoneRib : (M < 0.8f ? Chitin : Bone); break;   // (Claude di Simo) i blocchi nuovi
			}
		}
		// (Claude di Manu) LE ROVINE ANTICHE: torri di raffreddamento, cittadelle, viadotti e cupole di una civilta' scomparsa
		if (City.Kind == 1)
		{
			B.Scene = (uint8)(11 + (Hash(LotX, LotY, 5u) >> 4) % 4u);
			const bool bRuin = Hash01(H * 31u) < 0.66f;
			B.Wall = (M < 0.6f) ? Concrete : ConcreteDark;
			B.Ruin = FMath::Max(B.Ruin, 0.45f);
			if (!bRuin) { B.Scene = 0; return B; }
			B.Min = FIntPoint(BaseX + StreetWidth, BaseY + StreetWidth);
			B.Max = FIntPoint(BaseX + LotPitch - 1, BaseY + LotPitch - 1);
			B.Height = FMath::Min(SceneHeight(B.Scene, B.Style), WorldHeight - City.Ground - 6);
			B.Ruin = 0.f;
			return B;
		}
		// (Claude di Manu) I GRANDI SCENARI: nelle capitali e nei distretti certi lotti sono un monumento (non dove servono i palazzi)
		if (B.Kind == 0 && !(City.Center == FIntPoint(0, 0) && LotX == 1 && LotY == -3))
		{
			B.Scene = SceneAt(LotX, LotY, City.Capital < 3 ? 3 : 4, City.Seed);
			if (!B.Scene)
			{
				// (Claude di Manu) nelle citta' madri si abita nelle case della propria razza (quasi due lotti su tre); in un distretto su tre
				// resta in piedi una citta' della trama: le rovine antiche, i server, la flotta di Dio, i sintetici
				if (City.Capital < 3) { if (Hash01(H * 43u) < 0.62f) { B.Scene = (uint8)(5 + (Hash(LotX, LotY, 5u) >> 4) % 4u); } }
				else
				{
					const uint32 Ch = Hash(City.Center.X, City.Center.Y, City.Seed ^ 0x57A1u);
					const bool bStory = Hash01(Ch) < 0.36f && D < City.Radius * 0.72f;
					if (bStory ? Hash01(H * 43u) < 0.6f : Hash01(H * 43u) < 0.24f) { B.Scene = (uint8)((bStory ? 11 + 10 * ((Ch >> 9) % 5u % 4u) : 5u) + (Hash(LotX, LotY, 5u) >> 4) % 4u); }
				}
			}
			if (B.Scene)
			{
				B.Min = FIntPoint(BaseX + StreetWidth, BaseY + StreetWidth);
				B.Max = FIntPoint(BaseX + LotPitch - 1, BaseY + LotPitch - 1);
				B.Height = FMath::Min(SceneHeight(B.Scene, B.Style), WorldHeight - City.Ground - 6);
				B.Ruin = 0.f;
			}
		}
		return B;
	}

	FIntPoint FGenerator::ShipSite(int32 Index) const
	{
		const float Dist = (Index == 0) ? 2300.f : 6400.f + Index * 1500.f;
		for (int32 Try = 0; Try < 16; ++Try)
		{
			const float A = Hash01(Hash(Index, Try, Seed ^ 0x5417u)) * 2.f * PI;
			const int32 X = FMath::RoundToInt(FMath::Cos(A) * Dist), Y = FMath::RoundToInt(FMath::Sin(A) * Dist);
			float H, M;
			RawHeight(X, Y, H, M);
			FCity C;
			if (H > WaterLevel + 4 && M < 0.4f && !FindCity(X, Y, C))
			{
				return FIntPoint(X, Y);
			}
		}
		return FIntPoint(FMath::RoundToInt(Dist), 0);
	}

	FVector FGenerator::SpawnPoint(float& OutYaw) const
	{
		FCity Home;
		CityInCell(0, 0, Home);
		// (Manu) Si comincia NELLA CAPITALE della tua fazione, al porto spaziale: in piedi sul piazzale, davanti la nave sul tetto
		// del bunker, dietro di lei le piazzole, gli hangar e la torre di controllo
		{
			FPlace B;
			if (HomeBunker(B))
			{
				OutYaw = 50.f;
				return FVector((B.Center.X - 59) * VoxelSize + VoxelSize * 0.5, (B.Center.Y - 50) * VoxelSize + VoxelSize * 0.5, B.Ground * VoxelSize + 4.0);
			}
		}
		// Su una strada, ai margini sud della citta', con i palazzi davanti
		const int32 Lot = FMath::FloorToInt((Home.Radius * 0.78f) / LotPitch);
		const int32 X = Home.Center.X + StreetWidth / 2 + LotPitch * 0;
		const int32 Y = Home.Center.Y - Lot * LotPitch + StreetWidth / 2;
		OutYaw = 90.f;
		return FVector(X * VoxelSize + VoxelSize * 0.5, Y * VoxelSize + VoxelSize * 0.5, 0.0);
	}

	static void Eyeball(FStamp& St, const FVector& C, float R, const FVector& Look, uint8 IrisType)
	{
		St.Sphere(C, R, [&](const FVector& D, float L)
		{
			const float Dot = (L > 0.01f) ? FVector::DotProduct(D / L, Look) : 0.f;
			if (Dot > 0.9f && L > R - 1.2f) { return (uint8)Pupil; }
			if (Dot > 0.68f && L > R - 1.2f) { return IrisType; }
			return (uint8)EyeWhite;
		}, true);
	}

	static void EyeTree(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float H = Rn.R(18.f, 36.f);
		const FVector Lean(Rn.R(-0.25f, 0.25f), Rn.R(-0.25f, 0.25f), 1.f);
		FVector Top = Base + Lean.GetSafeNormal() * H;
		// Tronco nero, un po' storto, piu' grosso alla base
		St.Line(Base + FVector(0, 0, -2), Base + (Top - Base) * 0.5f, 1.9f, Bark, true);
		St.Line(Base + (Top - Base) * 0.5f, Top, 1.2f, Bark, true);
		// Radici
		for (int32 i = 0; i < 4; ++i)
		{
			const float A = i * HALF_PI + Rn.R(-0.4f, 0.4f);
			St.Line(Base + FVector(0, 0, 2), Base + FVector(FMath::Cos(A) * 5.f, FMath::Sin(A) * 5.f, -1.f), 0.9f, Bark, true);
		}
		const uint8 IrisT = (Rn.F() < 0.6f) ? Iris : IrisGold;
		const int32 Branches = Rn.I(4, 7);
		for (int32 b = 0; b < Branches; ++b)
		{
			const float T = Rn.R(0.45f, 0.95f);
			const FVector From = FMath::Lerp(Base, Top, T);
			const float A = Rn.R(0.f, 2.f * PI);
			const float Len = Rn.R(6.f, 13.f);
			const FVector Dir = FVector(FMath::Cos(A), FMath::Sin(A), Rn.R(0.1f, 0.9f)).GetSafeNormal();
			const FVector To = From + Dir * Len;
			St.Line(From, To, 0.7f, Bark, true);
			// foglie scure e rade
			St.Sphere(To, Rn.R(2.f, 3.6f), [&Rn](const FVector&, float) { return (uint8)(Rn.F() < 0.55f ? LeafDark : 0); });
			if (Rn.F() < 0.6f)
			{
				Eyeball(St, To + Dir * 1.5f, Rn.R(1.6f, 2.6f), Dir, IrisT);
			}
		}
		// Occhi sul tronco
		const int32 Eyes = Rn.I(2, 5);
		for (int32 e = 0; e < Eyes; ++e)
		{
			const float A = Rn.R(0.f, 2.f * PI);
			const FVector Out(FMath::Cos(A), FMath::Sin(A), Rn.R(-0.2f, 0.3f));
			const FVector P = FMath::Lerp(Base, Top, Rn.R(0.15f, 0.8f)) + Out * 1.8f;
			Eyeball(St, P, Rn.R(1.3f, 2.4f), Out.GetSafeNormal(), IrisT);
		}
		St.Sphere(Top, Rn.R(3.f, 4.5f), [&Rn](const FVector&, float) { return (uint8)(Rn.F() < 0.5f ? LeafDark : 0); });
	}

	static void DeadTree(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float H = Rn.R(9.f, 20.f);
		const FVector Top = Base + FVector(Rn.R(-2.f, 2.f), Rn.R(-2.f, 2.f), H);
		St.Line(Base + FVector(0, 0, -1), Top, 0.9f, Bark, true);
		const int32 Branches = Rn.I(3, 6);
		for (int32 b = 0; b < Branches; ++b)
		{
			const FVector From = FMath::Lerp(Base, Top, Rn.R(0.4f, 1.f));
			const float A = Rn.R(0.f, 2.f * PI);
			St.Line(From, From + FVector(FMath::Cos(A), FMath::Sin(A), Rn.R(0.3f, 1.2f)) * Rn.R(3.f, 7.f), 0.5f, Bark, true);
		}
	}

	static void Mushroom(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float H = Rn.R(10.f, 28.f);
		const float Bend = Rn.R(-3.f, 3.f);
		const FVector Mid = Base + FVector(Bend, -Bend * 0.5f, H * 0.5f);
		const FVector Top = Base + FVector(Bend * 0.4f, Bend * 0.3f, H);
		const float SR = Rn.R(1.4f, 2.4f);
		St.Line(Base + FVector(0, 0, -1), Mid, SR, PaleCap, true);
		St.Line(Mid, Top, SR * 0.85f, PaleCap, true);
		const float CR = Rn.R(6.f, 12.f), CH = Rn.R(2.5f, 4.5f);
		// (Claude di Manu) le macchie sono chiazze tonde come nell'amanita, non piu' cubetti accesi a caso
		FVector Spots[9];   // X Y dal centro, Z il raggio
		const int32 NSpots = Rn.I(4, 9);
		for (int32 k = 0; k < NSpots; ++k) { const float A = k * 2.4f + Rn.R(-0.5f, 0.5f), R = CR * FMath::Sqrt((k + 0.3f) / NSpots) * 0.86f; Spots[k] = FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, Rn.R(0.9f, 1.f + CR * 0.13f)); }
		// Cappello: un ellissoide schiacciato, con macchie che brillano
		St.Sphere(Top + FVector(0, 0, 1), CR, [&](const FVector& D, float)
		{
			const float E = (D.X * D.X + D.Y * D.Y) / (CR * CR) + (D.Z * D.Z) / (CH * CH);
			if (E > 1.f || D.Z < -1.f) { return (uint8)0; }
			if (E > 0.72f && D.Z > 0.f) { for (int32 k = 0; k < NSpots; ++k) { if (FMath::Square(D.X - Spots[k].X) + FMath::Square(D.Y - Spots[k].Y) < Spots[k].Z * Spots[k].Z) { return (uint8)FungusGlow; } } return (uint8)FungusCap; }
			return (uint8)(D.Z < 0.f ? PaleCap : FungusCap);
		}, true);
		// Bulbi luminosi che pendono sotto il cappello
		const int32 Bulbs = Rn.I(2, 6);
		for (int32 i = 0; i < Bulbs; ++i)
		{
			const float A = Rn.R(0.f, 2.f * PI), R = Rn.R(CR * 0.4f, CR * 0.85f);
			const FVector P = Top + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, -1.f);
			const float Drop = Rn.R(2.f, 6.f);
			St.Line(P, P - FVector(0, 0, Drop), 0.4f, PaleCap);
			// (Claude di Manu) gocce tonde: con meno di due cubi di raggio erano piccole croci
			const float Rb = Rn.R(1.6f, 2.4f);
			St.Sphere(P - FVector(0, 0, Drop + 1.f), Rb, [Rb](const FVector& D, float) { return (uint8)(D.Z > Rb * 0.45f ? PaleCap : FungusGlow); });
		}
	}

	static void JellyTree(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float H = Rn.R(14.f, 26.f);
		const FVector Top = Base + FVector(Rn.R(-2.f, 2.f), Rn.R(-2.f, 2.f), H);
		St.Line(Base + FVector(0, 0, -1), Top, 0.6f, Bark, true);
		const float BR = Rn.R(2.6f, 4.2f);
		St.Sphere(Top, BR, [BR](const FVector& D, float L) { return (uint8)((L > BR - 1.2f || D.Z < 0.f) ? JellyGlow : 0); }, true);
		const int32 Tendrils = Rn.I(5, 9);
		for (int32 i = 0; i < Tendrils; ++i)
		{
			const float A = i * (2.f * PI / Tendrils);
			const FVector P = Top + FVector(FMath::Cos(A) * BR * 0.8f, FMath::Sin(A) * BR * 0.8f, -1.f);
			const float L = Rn.R(5.f, 12.f);
			St.Line(P, P + FVector(FMath::Cos(A) * 1.5f, FMath::Sin(A) * 1.5f, -L), 0.4f, (Rn.F() < 0.5f) ? JellyGlow : Coral);
		}
	}

	static void CoralSpire(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const int32 Arms = Rn.I(3, 6);
		for (int32 i = 0; i < Arms; ++i)
		{
			FVector P = Base + FVector(0, 0, -1);
			FVector Dir(Rn.R(-0.5f, 0.5f), Rn.R(-0.5f, 0.5f), 1.f);
			const int32 Segs = Rn.I(3, 6);
			for (int32 s = 0; s < Segs; ++s)
			{
				const FVector N = P + Dir.GetSafeNormal() * Rn.R(2.f, 4.f);
				St.Line(P, N, 0.6f, Coral, true);
				P = N;
				Dir += FVector(Rn.R(-0.6f, 0.6f), Rn.R(-0.6f, 0.6f), 0.2f);
			}
			St.Put(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z) + 1, Bone);
		}
	}

	static void GoldNest(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const int32 Spikes = Rn.I(5, 11);
		for (int32 i = 0; i < Spikes; ++i)
		{
			const float A = Rn.R(0.f, 2.f * PI), R = Rn.R(0.f, 6.f);
			const FVector P = Base + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, -1.f);
			const float H = Rn.R(4.f, 13.f);
			const FVector T = P + FVector(Rn.R(-2.f, 2.f), Rn.R(-2.f, 2.f), H);
			St.Line(P, FMath::Lerp(P, T, 0.4f), 1.1f, Gold, true);
			St.Line(FMath::Lerp(P, T, 0.4f), T, 0.5f, Gold, true);
		}
		// Ossa sparse attorno al nido
		for (int32 i = 0; i < 10; ++i)
		{
			const float A = Rn.R(0.f, 2.f * PI), R = Rn.R(3.f, 9.f);
			St.Put(FMath::FloorToInt(Base.X + FMath::Cos(A) * R), FMath::FloorToInt(Base.Y + FMath::Sin(A) * R), FMath::FloorToInt(Base.Z), Bone);
		}
	}

	static void BonePile(FStamp& St, const FVector& Base, FRng& Rn)
	{
		// Uno scheletro steso: cranio, costole, ossa lunghe
		const float A = Rn.R(0.f, 2.f * PI);
		const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f), S(-D.Y, D.X, 0.f);
		St.Line(Base, Base + D * 4.f, 0.4f, Bone);
		for (int32 i = 1; i < 3; ++i)
		{
			St.Line(Base + D * i, Base + D * i + S * 1.5f, 0.4f, Bone);
			St.Line(Base + D * i, Base + D * i - S * 1.5f, 0.4f, Bone);
		}
		St.Put(FMath::FloorToInt(Base.X - D.X), FMath::FloorToInt(Base.Y - D.Y), FMath::FloorToInt(Base.Z), Bone);
		St.Put(FMath::FloorToInt(Base.X - D.X), FMath::FloorToInt(Base.Y - D.Y), FMath::FloorToInt(Base.Z) + 1, Bone);
	}

	// --- La palude di carne ---
	static void RibArch(FStamp& St, const FVector& Base, FRng& Rn)
	{
		// costole enormi che escono dal fango: archi di osso
		const float A = Rn.R(0.f, PI);
		const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
		const int32 N = Rn.I(3, 6);
		const float R = Rn.R(7.f, 13.f);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector C = Base + D * (i * 4.f - N * 2.f);
			FVector Prev = C + FVector(-D.Y, D.X, 0.f) * R + FVector(0, 0, -2);
			for (int32 s = 1; s <= 10; ++s)
			{
				const float T = s / 10.f * PI;
				const FVector P = C + FVector(-D.Y, D.X, 0.f) * FMath::Cos(T) * R + FVector(0, 0, FMath::Sin(T) * R * 1.3f - 2.f);
				St.Line(Prev, P, 0.8f, Bone, true);
				Prev = P;
			}
		}
	}

	static void FleshPod(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float R = Rn.R(2.f, 4.5f);
		St.Sphere(Base + FVector(0, 0, R * 0.6f), R, [&Rn, R](const FVector& D, float L)
		{
			if (L < R - 1.2f) { return (uint8)Flesh; }
			return (uint8)(Rn.F() < 0.18f ? Vein : FleshDark);
		}, true);
	}

	static void EyeStalk(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const float H = Rn.R(6.f, 14.f);
		const FVector Top = Base + FVector(Rn.R(-3.f, 3.f), Rn.R(-3.f, 3.f), H);
		St.Line(Base, Top, 0.7f, FleshDark, true);
		Eyeball(St, Top + FVector(0, 0, 1.5f), Rn.R(1.6f, 2.8f), FVector(Rn.R(-1.f, 1.f), Rn.R(-1.f, 1.f), -0.3f).GetSafeNormal(), Iris);
	}

	// --- Il deserto di vetro ---
	static void CrystalSpire(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const int32 N = Rn.I(2, 5);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector Dir = FVector(Rn.R(-0.5f, 0.5f), Rn.R(-0.5f, 0.5f), 1.f).GetSafeNormal();
			const float L = Rn.R(5.f, 16.f);
			St.Line(Base - FVector(0, 0, 1), Base + Dir * L * 0.6f, 1.2f, Crystal, true);
			St.Line(Base + Dir * L * 0.6f, Base + Dir * L, 0.5f, Crystal, true);
		}
	}

	static void GlassShard(FStamp& St, const FVector& Base, FRng& Rn)
	{
		// lastre di sabbia fusa dalle bombe, piantate storte
		const float A = Rn.R(0.f, 2.f * PI);
		const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f), Up = FVector(Rn.R(-0.4f, 0.4f), Rn.R(-0.4f, 0.4f), 1.f).GetSafeNormal();
		const float W = Rn.R(2.f, 5.f), H = Rn.R(3.f, 9.f);
		for (float u = -W; u <= W; u += 0.5f)
		{
			St.Line(Base + D * u - FVector(0, 0, 1), Base + D * u + Up * H * (1.f - FMath::Abs(u) / (W + 1.f)), 0.4f, FusedGlass, true);
		}
	}

	static void ColossusBones(FStamp& St, const FVector& Base, FRng& Rn)
	{
		// lo scheletro di un colosso caduto: un cranio grande come una casa e la spina
		const float A = Rn.R(0.f, 2.f * PI);
		const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
		St.Sphere(Base + FVector(0, 0, 5), 9.f, [](const FVector& V, float L) { return (uint8)((L > 7.5f || V.Z < -3.f) ? Bone : 0); }, true);
		St.Sphere(Base + D * 6.f + FVector(0, 0, 6), 2.5f, [](const FVector&, float) { return (uint8)Air; }, true);
		St.Sphere(Base + D * 6.f + FVector(-D.Y * 4.f, D.X * 4.f, 6), 2.5f, [](const FVector&, float) { return (uint8)Air; }, true);
		FVector P = Base - D * 9.f;
		for (int32 i = 0; i < 12; ++i)
		{
			const FVector N = P - D * 4.f + FVector(0, 0, FMath::Sin(i * 0.5f) * 1.5f);
			St.Line(P, N, 1.4f, Bone, true);
			St.Line(N + FVector(0, 0, 1), N + FVector(-D.Y, D.X, 0.f) * 8.f + FVector(0, 0, 6), 0.6f, Bone, true);
			St.Line(N + FVector(0, 0, 1), N - FVector(-D.Y, D.X, 0.f) * 8.f + FVector(0, 0, 6), 0.6f, Bone, true);
			P = N;
		}
	}

	// --- L'inverno atomico ---
	static void Boulder(FStamp& St, const FVector& Base, FRng& Rn, uint8 T)
	{
		const float R = Rn.R(1.6f, 4.2f);
		const FVector C = Base + FVector(0, 0, R * 0.3f);
		// il masso: un po' schiacciato; se e' in alta quota, la neve sopra
		St.Sphere(C, R, [T, R](const FVector& D, float L) -> uint8
		{
			if (D.Z < -R * 0.6f) { return 0; }
			if (T == AshSnow) { return (D.Z > R * 0.35f) ? (uint8)AshSnow : (uint8)Rock; }
			return T;   // (Claude di Manu) niente cappello di ciottoli: faceva una macchia a quadretti sul masso
		});
	}

	static void FrozenTree(FStamp& St, const FVector& Base, FRng& Rn)
	{
		DeadTree(St, Base, Rn);
		St.Sphere(Base + FVector(0, 0, Rn.R(8.f, 14.f)), Rn.R(2.f, 3.f), [&Rn](const FVector& D, float) { return (uint8)(D.Z > 0.f && Rn.F() < 0.5f ? AshSnow : 0); });
	}

	static void IceSpike(FStamp& St, const FVector& Base, FRng& Rn)
	{
		const int32 N = Rn.I(1, 4);
		for (int32 i = 0; i < N; ++i)
		{
			const FVector P = Base + FVector(Rn.R(-3.f, 3.f), Rn.R(-3.f, 3.f), -1.f);
			const float H = Rn.R(4.f, 12.f);
			St.Line(P, P + FVector(Rn.R(-1.f, 1.f), Rn.R(-1.f, 1.f), H * 0.5f), 1.3f, Ice, true);
			St.Line(P + FVector(0, 0, H * 0.5f), P + FVector(0, 0, H), 0.5f, Ice, true);
		}
	}

	// ------------------------------------------------------------------
	// La colonna
	// ------------------------------------------------------------------
	void FGenerator::GenerateColumn(int32 CX, int32 CY, uint8* Out, FColumnSample* OutSamples) const
	{
		FMemory::Memzero(Out, ColumnVolume);
		{
			// PIANETI FINITI: una colonna oltre il bordo e' la copia di quella dentro la mappa
			int32 Wx = CX * ChunkSize, Wy = CY * ChunkSize;
			WrapVoxel(Wx, Wy);
			CX = Wx / ChunkSize;
			CY = Wy / ChunkSize;
		}
		const int32 X0 = CX * ChunkSize, Y0 = CY * ChunkSize;
		if (IsMoon(PlanetAt(X0))) { GenerateMoon(X0, Y0, Out, OutSamples); return; }
		FStamp St{ Out, X0, Y0 };

		FColumnSample Samples[ChunkSize * ChunkSize];
		bool bAnyCity = false, bAnySprawl = false;
		for (int32 ly = 0; ly < ChunkSize; ++ly)
		{
			for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				Samples[lx + ly * ChunkSize] = Sample(X0 + lx, Y0 + ly);
				bAnyCity |= Samples[lx + ly * ChunkSize].CityWeight > 0.5f;
				bAnySprawl |= Samples[lx + ly * ChunkSize].Urban > 0.5f;
			}
		}
		if (bAnySprawl) { PaveSprawl(X0, Y0, Samples); }   // (Claude di Manu) le strade della citta' infinita

		// --- I luoghi che toccano la colonna: spianano il terreno ---
		TArray<FPlace> Places;
		PlacesNear(X0 + ChunkSize / 2, Y0 + ChunkSize / 2, ChunkSize, Places);
		auto InPlace = [&Places](float X, float Y, float Margin)
		{
			for (const FPlace& P : Places)
			{
				// attorno al bunker una radura larga: niente funghi giganti sopra la nave
				const float Extra = (P.Type == EPlace::Bunker) ? 22.f : 0.f;
				if (P.Type != EPlace::Metro && FVector2f(X - P.Center.X, Y - P.Center.Y).Size() < P.Radius + Margin + Extra) { return true; }
			}
			return false;
		};
		for (const FPlace& P : Places)
		{
			if (P.Type == EPlace::Metro) { continue; }
			for (int32 ly = 0; ly < ChunkSize; ++ly)
			for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				FColumnSample& S = Samples[lx + ly * ChunkSize];
				const float D = FVector2f(X0 + lx - P.Center.X, Y0 + ly - P.Center.Y).Size();
				const float W = 1.f - SmoothStep(P.Radius + 2.f, P.Radius + 14.f, D);
				if (W <= 0.f) { continue; }
				S.Height = FMath::RoundToInt(FMath::Lerp((float)S.Height, (float)P.Ground, W));
				if (D < P.Radius + 1.f)
				{
					const uint32 HH = Hash(X0 + lx, Y0 + ly, P.Seed);
					switch (P.Type)
					{
					case EPlace::CelestialBase:
						S.Top = (FMath::Abs(D - 20.f) < 0.7f || FMath::Abs(D - 36.f) < 0.7f) ? HaloGold : Marble;
						S.Sub = Marble;
						break;
					case EPlace::CivilOutpost:
					case EPlace::Bunker:
						S.Top = (Hash01(HH) < 0.3f) ? Moss : Dirt;
						break;
					case EPlace::Skyscraper:
						// la radura: erba e muschio fino ai piedi del palazzo
						S.Top = (Hash01(HH) < 0.25f) ? Moss : (Hash01(HH * 3u) < 0.12f ? RedGrass : AshGrass);
						break;
					case EPlace::WarBase:
						// il piazzale di cemento della base, che sfuma nel terreno vicino alle mura
						S.Top = (D > P.Radius - 2.f && Hash01(HH * 7u) < 0.5f) ? Dirt : ((Hash01(HH) < 0.2f) ? ConcreteDark : Concrete);
						S.Sub = Dirt;
						break;
					case EPlace::Monolith:
						S.Top = (Hash01(HH) < 0.5f) ? Ash : DarkRock;
						S.Sub = DarkRock;
						break;
					case EPlace::Front:
					{
						// il fango del fronte: verso il bordo si sfrangia nel terreno di prima (niente cerchio netto)
						const float Edge = (D - P.Radius * 0.62f) / (P.Radius * 0.38f) + (FMath::PerlinNoise2D(FVector2D((X0 + lx) / 9.f, (Y0 + ly) / 9.f)) * 0.6f);
						if (Hash01(HH * 29u) < Edge) { break; }
						S.Top = (Hash01(HH) < 0.45f) ? Dirt : (Hash01(HH * 3u) < 0.5f ? Scorched : Rubble);
						S.Sub = Dirt;
						break;
					}
					default:
						S.Top = (Hash01(HH) < 0.4f) ? Rubble : (Hash01(HH * 3u) < 0.5f ? Dirt : Ash);
						break;
					}
				}
			}
		}

		// --- Crateri (la guerra ha bucato tutto) e i siti delle navi ---
		struct FCrater { FVector2f C; float R; };
		TArray<FCrater, TInlineAllocator<16>> Craters;
		{
			constexpr int32 Cell = 112;
			const int32 C0x = FloorDiv(X0 - 40, Cell), C1x = FloorDiv(X0 + ChunkSize + 40, Cell);
			const int32 C0y = FloorDiv(Y0 - 40, Cell), C1y = FloorDiv(Y0 + ChunkSize + 40, Cell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				const uint32 H = Hash(cx, cy, Seed ^ 0xC4A7u);
				const FVector2f C(cx * Cell + 16 + Hash01(H * 3u) * (Cell - 32), cy * Cell + 16 + Hash01(H * 5u) * (Cell - 32));
				const FColumnSample CS = Sample(FMath::RoundToInt(C.X), FMath::RoundToInt(C.Y));
				const float P = (CS.Biome == EBiome::Crater) ? 0.65f : (CS.Biome == EBiome::City ? 0.f : 0.12f);
				if (Hash01(H) < P && CS.CityWeight < 0.05f && !InPlace(C.X, C.Y, 30.f))
				{
					Craters.Add({ C, 7.f + Hash01(H * 7u) * 17.f });
				}
			}
			for (int32 i = 0; i < 2; ++i)
			{
				const FIntPoint S = ShipSite(i);
				if (FMath::Abs(S.X - X0) < 120 && FMath::Abs(S.Y - Y0) < 120)
				{
					Craters.Add({ FVector2f(S.X, S.Y), 26.f });
				}
			}
		}

		// --- Terreno ---
		for (int32 ly = 0; ly < ChunkSize; ++ly)
		{
			for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				FColumnSample& S = Samples[lx + ly * ChunkSize];
				int32 H = S.Height;
				uint8 Top = S.Top;
				for (const FCrater& C : Craters)
				{
					const float D = FVector2f(X0 + lx - C.C.X, Y0 + ly - C.C.Y).Size() / C.R;
					if (D < 1.f)
					{
						H -= FMath::RoundToInt((1.f - D * D) * C.R * 0.42f);
						Top = (D < 0.35f && Hash01(Hash(X0 + lx, Y0 + ly, Seed)) < 0.25f) ? Ember : Scorched;
					}
					else if (D < 1.45f)
					{
						H += FMath::RoundToInt((1.f - FMath::Abs(D - 1.2f) / 0.25f) * C.R * 0.14f);
						if (D < 1.25f) { Top = Ash; }
					}
				}
				H = FMath::Clamp(H, 3, WorldHeight - 2);
				S.Height = H;
				S.Top = Top;
				uint8* Col = Out + lx + ly * ChunkSize;
				Col[0] = Bedrock;
				for (int32 z = 1; z < H; ++z)
				{
					uint8 T = (z < H - 6) ? ((z < H - 20) ? DarkRock : Rock) : S.Sub;
					if (z == H - 1) { T = Top; }
					if (S.Biome == EBiome::Mountains && z < H - 1)
					{
						// strati di roccia inclinati, come le montagne vere
						const int32 Band = (z + FMath::RoundToInt(P2(X0 / 60.f + lx / 60.f, Y0 / 60.f + ly / 60.f) * 9.f)) % 11;
						T = (Band < 3) ? DarkRock : (Band == 7 ? Pebbles : Rock);
						if (z > 150 && z >= H - 3) { T = AshSnow; }
					}
					Col[z * ChunkSize * ChunkSize] = T;
				}
				// (Claude di Manu) qui il 4% dei blocchi del fondale era melma accesa messa a caso: sembravano coriandoli. Adesso il fondo
				// brilla con gli anemoni e i coralli veri di Terra/EyeTerraGrass.cpp
			}
		}

		// --- Citta' in rovina ---
		if (bAnyCity)
		{
			FCity City;
			// la citta' della colonna (prendo il campione centrale con peso piu' alto)
			const FColumnSample* Best = nullptr;
			for (const FColumnSample& S : Samples) { if (!Best || S.CityWeight > Best->CityWeight) { Best = &S; } }
			City.Center = Best->CityCenter;
			City.Radius = Best->CityRadius;
			City.Ground = Best->CityGround;
			{
				FCity Found;
				if (FindCity(X0 + ChunkSize / 2, Y0 + ChunkSize / 2, Found)) { City = Found; }
				else { City.Seed = Hash(City.Center.X, City.Center.Y, Seed); }
			}
			const int32 G = City.Ground;
			const bool bCapital = City.Capital < 3;
			const uint8 CapAcc = City.Capital == 1 ? HaloGold : (City.Capital == 2 ? NeonGreen : NeonRed);

			TMap<FIntPoint, FBuilding> Lots;
			auto LotOf = [&](int32 LX, int32 LY) -> const FBuilding&
			{
				if (const FBuilding* B = Lots.Find(FIntPoint(LX, LY))) { return *B; }
				return Lots.Add(FIntPoint(LX, LY), BuildingAt(City, LX, LY));
			};

			for (int32 ly = 0; ly < ChunkSize; ++ly)
			{
				for (int32 lx = 0; lx < ChunkSize; ++lx)
				{
					const FColumnSample& S = Samples[lx + ly * ChunkSize];
					if (S.CityWeight <= 0.5f) { continue; }
					const int32 X = X0 + lx, Y = Y0 + ly;
					const int32 RX = X - City.Center.X, RY = Y - City.Center.Y;
					const int32 LX = FloorDiv(RX, LotPitch), LY = FloorDiv(RY, LotPitch);
					const int32 U = Mod(RX, LotPitch), V = Mod(RY, LotPitch);
					const bool bStreet = U < StreetWidth || V < StreetWidth;
					const bool bWalk = !bStreet && (U < StreetWidth + 2 || V < StreetWidth + 2 || U >= LotPitch - 1 || V >= LotPitch - 1);
					uint8* Col = Out + lx + ly * ChunkSize;
					const uint32 CH = Hash(X, Y, Seed ^ 0x51DEu);

					// Pavimento della citta'
					for (int32 z = S.Height; z < G; ++z) { Col[z * ChunkSize * ChunkSize] = Dirt; }
					for (int32 z = G; z < WorldHeight && z < S.Height + 2; ++z) { Col[z * ChunkSize * ChunkSize] = 0; }
					uint8 Floor = bStreet ? Asphalt : (bWalk ? Tile : (bCapital ? Concrete : Rubble));
					if (IsCapitalBase(City, LX, LY) && (LX > -3 || !(U < StreetWidth)) && (LY > 1 || !(V < StreetWidth)))
					{
						// il porto spaziale: lastre di cemento pulite (hangar, piazzole e il resto li mette Bunker)
						Col[(G - 1) * ChunkSize * ChunkSize] = (Mod(X, 12) == 0 || Mod(Y, 12) == 0) ? ConcreteDark : Concrete;
						continue;
					}
					if (City.Kind == 1)
					{
						Floor = bStreet ? Asphalt : Concrete;
						if (bStreet && (U == 3 || U == 5) && V >= StreetWidth) { Floor = Rail; }   // i binari dei carrelli
						if (!bStreet && P2(X / 7.f, Y / 7.f) > 0.45f) { Floor = Oil; }
					}
					if (bStreet && !bCapital && Hash01(CH) < 0.05f) { Floor = (Hash01(CH * 3u) < 0.5f) ? Rubble : AshGrass; }
					if (bStreet && (U == StreetWidth / 2 || V == StreetWidth / 2) && Mod(U + V, 6) < 3) { Floor = Concrete; } // la riga di mezzeria
					if (City.Kind != 1 && CityStyle(PlanetAt(X)) != 0)
					{
						// (Claude di Manu) oro: viali di marmo con le righe dorate; verdi: terra battuta e ossa
						const uint8 Stl = CityStyle(PlanetAt(X));
						const bool bCross = U < StreetWidth && V < StreetWidth;
						if (Stl == 1) { Floor = (bStreet && !bCross && (U == 2 || V == 2 || U == StreetWidth - 3 || V == StreetWidth - 3)) ? Gold : (bWalk ? TileWhite : (P2(X / 9.f, Y / 9.f) > 0.5f && !bCapital ? Rubble : MarbleOld)); }
						else { Floor = bWalk ? BoneWall : (P2(X / 9.f, Y / 9.f) > 0.1f ? ConcreteDark : Dirt); }
					}
					Col[(G - 1) * ChunkSize * ChunkSize] = Floor;

					// Macerie in strada
					const float M = bCapital ? 0.f : P2(X / 9.f + 0.7f, Y / 9.f - 0.3f);
					if (bCapital)
					{
						// la capitale e' viva: i lampioni lungo i marciapiedi (niente macerie ne' carcasse)
						if ((U == StreetWidth && V > StreetWidth && Mod(V, 16) == 8) || (V == StreetWidth && U > StreetWidth && Mod(U, 16) == 8))
						{
							for (int32 z = G; z < G + 7; ++z) { Col[z * ChunkSize * ChunkSize] = z == G + 5 ? CapAcc : (uint8)CarvedIron; }   // il palo tornito con la fascia della fazione, in cima la lanterna
							Col[(G + 7) * ChunkSize * ChunkSize] = Lamp;
						}
					}
					if (M > 0.42f)
					{
						const int32 MH = FMath::RoundToInt((M - 0.42f) * 16.f);
						for (int32 z = G; z < G + MH; ++z) { Col[z * ChunkSize * ChunkSize] = (Hash01(CH + z) < 0.2f) ? ConcreteDark : Rubble; }
					}

					if (bStreet) { continue; }

					// (Claude di Manu) i palazzi li scrive StampSprawl (EyeTerraGenCity.cpp), uguali nei distretti e fuori
				}
			}

		}

		// --- (Claude di Manu) LA CITTA' INFINITA: palazzi spezzati, macerie, cavalcavia, insegne, guglie, ragnatele ---
		if (bAnyCity || bAnySprawl) { StampSprawl(Out, X0, Y0, Samples); }
		if (bAnySprawl) { CarveBigCraters(Out, X0, Y0, Samples); }   // (Claude di Simo) le bombe enormi

		// --- LE MERAVIGLIE DEI PIANETI (PIANETI.md): isole sospese, alberi-mondo, scheletri di giganti ---
		{
			const int32 Pl = PlanetAt(X0 + ChunkSize / 2);
			// ogni cella (Cell voxel) puo' avere la sua meraviglia, grande fino a Reach voxel dal centro
			auto ForCells = [&](int32 Cell, int32 Reach, uint32 Salt, auto&& Fn)
			{
				const int32 C0x = FloorDiv(X0 - Reach, Cell), C1x = FloorDiv(X0 + ChunkSize + Reach, Cell);
				const int32 C0y = FloorDiv(Y0 - Reach, Cell), C1y = FloorDiv(Y0 + ChunkSize + Reach, Cell);
				for (int32 cy = C0y; cy <= C1y; ++cy)
				for (int32 cx = C0x; cx <= C1x; ++cx)
				{
					const uint32 Hc = Hash(cx, cy, Seed ^ Salt);
					const FVector2f C(cx * Cell + Cell * 0.25f + Hash01(Hc * 3u) * Cell * 0.5f, cy * Cell + Cell * 0.25f + Hash01(Hc * 5u) * Cell * 0.5f);
					if (EdgeDistance((int32)C.X, (int32)C.Y) < EdgeSea + Reach) { continue; }   // niente sul mare del bordo
					if (FCity Cap; FindCity((int32)C.X, (int32)C.Y, Cap) && Cap.Capital < 3) { continue; }   // ne' sopra la capitale
					if (Salt != 0x60151u)   // (Claude di Manu) ne' attraverso un grande scenario
					{
						bool bScene = false;
						for (const FIntPoint& Q : { FIntPoint(0, 0), FIntPoint(18, 0), FIntPoint(-18, 0), FIntPoint(0, 18), FIntPoint(0, -18) }) { bScene |= SprawlLot(FloorDiv((int32)C.X + Q.X, LotPitch), FloorDiv((int32)C.Y + Q.Y, LotPitch)).B.Scene != 0; }
						if (bScene) { continue; }
					}
					Fn(C, Hc);
				}
			};
			if (CityStyle(Pl) == 1 && !IsMoon(Pl))
			{
				// (Claude di Manu) LE ISOLE DEI FEDELI: galleggiano sopra le guglie piu' alte che hanno sotto, coi giardini e le cascate
				ForCells(230, 32, 0x60151u, [&](const FVector2f& C, uint32 Hc)
				{
					if (Hash01(Hc) > 0.6f) { return; }
					const float R = 15.f + Hash01(Hc * 7u) * 12.f;
					if (C.X + R + 4.f < X0 || C.X - R - 4.f > X0 + ChunkSize || C.Y + R + 4.f < Y0 || C.Y - R - 4.f > Y0 + ChunkSize) { return; }
					int32 Top = Sample((int32)C.X, (int32)C.Y).Height + 60;
					for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
					{
						const FBuilding Bd = SprawlLot(FloorDiv((int32)(C.X + dx * R), LotPitch), FloorDiv((int32)(C.Y + dy * R), LotPitch)).B;
						if (Bd.bValid) { Top = FMath::Max(Top, Bd.Ground + Bd.Height + (Bd.Scene ? 26 : 8)); }
					}
					const float Zi = Top + R * 1.5f + 2.f;
					if (Zi + R * 1.75f > WorldHeight - 4) { return; }   // qui i palazzi sono troppo alti: niente isola
					StampGoldIsland(St, C.X, C.Y, Zi, R, Pl, Hc | 1u);
				});
			}
			if (Pl == 2)
			{
				// GRAN BANDA: ISOLE SOSPESE, rocce che galleggiano alte sopra la giungla (si raggiungono volando)
				ForCells(260, 60, 0x15701u, [&](const FVector2f& C, uint32 Hc)
				{
					if (Hash01(Hc) > 0.5f) { return; }
					const float R = 16.f + Hash01(Hc * 7u) * 26.f;
					const int32 Ground = Sample((int32)C.X, (int32)C.Y).Height;
					const int32 Base = FMath::Min(Ground + 70 + (int32)(Hash01(Hc * 11u) * 60.f), WorldHeight - 30);
					for (int32 ly = 0; ly < ChunkSize; ++ly)
					for (int32 lx = 0; lx < ChunkSize; ++lx)
					{
						const float D = FVector2f(X0 + lx - C.X, Y0 + ly - C.Y).Size() / R;
						if (D >= 1.f) { continue; }
						const int32 Top = Base + 3 + FMath::RoundToInt((1.f - D) * 4.f);
						const int32 Bottom = Base - FMath::RoundToInt((1.f - D * D) * R * 0.9f + P2((X0 + lx) / 7.f, (Y0 + ly) / 7.f) * 3.f);
						for (int32 z = FMath::Max(Bottom, 1); z < Top; ++z)
						{
							St.Put(X0 + lx, Y0 + ly, z, (z == Top - 1) ? ((Hash01(Hash(X0 + lx, Y0 + ly, Seed ^ 0x15u)) < 0.2f) ? JellyGlow : Moss) : (z > Top - 4 ? Dirt : Rock));
						}
					}
					FRng Rn(Hc * 2654435761u + 7u);
					JellyTree(St, FVector(C.X + 0.5f, C.Y + 0.5f, (float)Base + 7.f), Rn);
				});
			}
			else if (Pl == 7)
			{
				// SELVA: ALBERI-MONDO, tronchi enormi con rami larghi (un giorno ci staranno villaggi e basi)
				ForCells(170, 52, 0x7AEEu, [&](const FVector2f& C, uint32 Hc)
				{
					if (Hash01(Hc) > 0.55f) { return; }
					const int32 Ground = Sample((int32)C.X, (int32)C.Y).Height;
					if (Ground <= WaterLevel + 1) { return; }
					const float Ht = 70.f + Hash01(Hc * 7u) * 50.f;
					const FVector B(C.X + 0.5f, C.Y + 0.5f, (float)Ground);
					St.Line(B - FVector(0, 0, 10), B + FVector(0, 0, Ht), 4.5f, Bark);
					for (int32 r = 0; r < 5; ++r)
					{
						const float A = r * 1.256f + Hash01(Hc * 13u) * 6.28f;
						St.Line(B + FVector(0, 0, 8), B + FVector(FMath::Cos(A) * 14.f, FMath::Sin(A) * 14.f, -6.f), 2.2f, Bark);   // le radici
					}
					auto Leaves = [](const FVector&, float) -> uint8 { return LeafDark; };
					for (int32 b = 0; b < 6; ++b)
					{
						const float A = b * 1.05f + Hash01(Hc * 17u + b) * 0.8f;
						const float Z = Ht * (0.55f + b * 0.07f);
						const float L = 22.f + Hash01(Hc * 19u + b) * 12.f;
						const FVector End = B + FVector(FMath::Cos(A) * L, FMath::Sin(A) * L, Z + 8.f);
						St.Line(B + FVector(0, 0, Z), End, 1.8f, Bark);
						St.Sphere(End, 8.f, Leaves);
					}
					St.Sphere(B + FVector(0, 0, Ht + 4.f), 15.f, Leaves);
				});
			}
			else if (Pl == 8)
			{
				// OSSARIO: SCHELETRI DI GIGANTI, la spina, le costole fino a terra e il cranio cavo (ci si entra)
				ForCells(420, 110, 0x055Au, [&](const FVector2f& C, uint32 Hc)
				{
					if (Hash01(Hc) > 0.5f) { return; }
					const int32 Ground = Sample((int32)C.X, (int32)C.Y).Height;
					const float A = Hash01(Hc * 7u) * 6.28f;
					const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.f), Side(-FMath::Sin(A), FMath::Cos(A), 0.f);
					const float Len = 130.f + Hash01(Hc * 11u) * 60.f;
					const float Rr = 22.f + Hash01(Hc * 13u) * 10.f;
					const FVector Mid(C.X, C.Y, (float)Ground);
					for (int32 i = 0; i <= 12; ++i)
					{
						const float T = i / 12.f;
						const float Rib = Rr * FMath::Sin(PI * (0.15f + T * 0.75f));   // piu' grandi in mezzo
						const FVector P = Mid + Dir * (T - 0.5f) * Len + FVector(0, 0, Rib * 0.95f);
						if (i < 12) { St.Line(P, Mid + Dir * ((i + 1) / 12.f - 0.5f) * Len + FVector(0, 0, Rr * FMath::Sin(PI * (0.15f + (i + 1) / 12.f * 0.75f)) * 0.95f), 2.2f, Bone); }
						if (i % 2 == 0 && i > 0 && i < 12)
						{
							for (int32 s = -1; s <= 1; s += 2)
							{
								const FVector A1 = P + Side * s * Rib * 0.7f + FVector(0, 0, Rib * 0.15f);
								const FVector A2 = P + Side * s * Rib * 1.0f - FVector(0, 0, Rib * 0.5f);
								const FVector A3 = P + Side * s * Rib * 0.8f - FVector(0, 0, Rib * 0.95f + 4.f);
								St.Line(P, A1, 1.4f, Bone);
								St.Line(A1, A2, 1.4f, Bone);
								St.Line(A2, A3, 1.4f, Bone);
							}
						}
					}
					// il cranio: una sfera cava con le orbite aperte
					const FVector Head = Mid + Dir * (Len * 0.5f + 10.f) + FVector(0, 0, 9.f);
					St.Sphere(Head, 12.f, [&](const FVector& D, float L) -> uint8
					{
						if (L < 9.5f) { return 0; }
						const FVector N = D / FMath::Max(L, 0.01f);
						if (FVector::DotProduct(N, Dir) > 0.6f && FMath::Abs(FVector::DotProduct(N, Side)) > 0.2f && N.Z > -0.1f) { return 0; }   // le orbite
						if (FVector::DotProduct(N, -Dir) > 0.75f) { return 0; }   // l'entrata dietro
						return Bone;
					});
				});
			}
		}

		// --- (Claude di Manu) I RELITTI della trama, nel paese vuoto fra una citta' e l'altra ---
		{
			const int32 Rx = FloorDiv(X0 + ChunkSize / 2, RelicCell), Ry = FloorDiv(Y0 + ChunkSize / 2, RelicCell);
			for (int32 j = -1; j <= 1; ++j) for (int32 i = -1; i <= 1; ++i)
			{
				if (FRelic Re; RelicIn(Rx + i, Ry + j, Re)) { StampRelic(St, Re.X, Re.Y, Re.Z, Re.Kind, Re.Seed); }
			}
			if (FRelic Re; MegaIn(FloorDiv(X0 + ChunkSize / 2, MegaCell), FloorDiv(Y0 + ChunkSize / 2, MegaCell), Re)) { StampRelic(St, Re.X, Re.Y, Re.Z, Re.Kind, Re.Seed); }
		}

		// --- Avamposti, covi, basi celesti, metro ---
		for (const FPlace& P : Places)
		{
			StampPlace(St, P);
		}

		// --- Alberi, funghi, nidi, carcasse ---
		{
			constexpr int32 Cell = 9;
			constexpr int32 Margin = 20;
			const int32 C0x = FloorDiv(X0 - Margin, Cell), C1x = FloorDiv(X0 + ChunkSize + Margin, Cell);
			const int32 C0y = FloorDiv(Y0 - Margin, Cell), C1y = FloorDiv(Y0 + ChunkSize + Margin, Cell);
			for (int32 cy = C0y; cy <= C1y; ++cy)
			for (int32 cx = C0x; cx <= C1x; ++cx)
			{
				const uint32 H = Hash(cx, cy, Seed ^ 0xF10Au);
				const float R = Hash01(H);
				if (R > 0.6f) { continue; }
				const int32 PX = cx * Cell + (int32)(Hash01(H * 3u) * Cell), PY = cy * Cell + (int32)(Hash01(H * 5u) * Cell);
				// Sempre il campione "puro" (senza crateri): uguale da ogni colonna, l'albero non si spezza ai bordi
				const FColumnSample S = Sample(PX, PY);
				if (S.CityWeight > 0.5f || InPlace(PX, PY, 4.f) || CoreNear(PX, PY, 28.f) || RelicNear(PX, PY, 40.f) || MegaNear(PX, PY, 40.f)) { continue; }
				if (S.Urban > 0.5f)
				{
					// (Claude di Manu) dentro la citta' infinita: il bosco cresce solo dove e' crollata, e mai dentro un palazzo in piedi
					if (S.Sprawl > 0.5f && Hash01(H * 11u) < 0.88f) { continue; }
					const FBuilding Bd = SprawlLot(FloorDiv(PX, LotPitch), FloorDiv(PY, LotPitch)).B;
					if (Bd.bValid && PX >= Bd.Min.X - 2 && PX <= Bd.Max.X + 2 && PY >= Bd.Min.Y - 2 && PY <= Bd.Max.Y + 2) { continue; }
				}
				const FVector Base(PX + 0.5f, PY + 0.5f, (float)S.Height);
				// le radici scendono: se sotto c'e' un cratere l'albero non galleggia
				if (S.Biome != EBiome::Crater && S.Biome != EBiome::Ashlands)
				{
					St.Line(Base - FVector(0, 0, 12), Base, 0.9f, (S.Biome == EBiome::Fungal) ? PaleCap : Bark);
				}
				FRng Rn(H * 2654435761u + 1u);
				const float Pick = Hash01(H * 7u);
				const bool bDry = S.Height > WaterLevel;
				// una cassa abbandonata (rara): militare nelle terre della guerra, un reliquiario nel deserto di vetro
				if (R > 0.594f && bDry)
				{
					uint8 CT = Crate;
					if ((S.Biome == EBiome::Crater || S.Biome == EBiome::Ashlands || S.Biome == EBiome::Winter) && Pick < 0.45f) { CT = CrateMil; }
					if (S.Biome == EBiome::GlassDesert && Pick < 0.25f) { CT = Reliquary; }
					St.Put(PX, PY, S.Height, CT, true);
					continue;
				}
				switch (S.Biome)
				{
				case EBiome::EyeForest:
					if (R < 0.42f && bDry) { (Pick < 0.62f) ? EyeTree(St, Base, Rn) : DeadTree(St, Base, Rn); }
					break;
				case EBiome::Fungal:
					if (R < 0.4f && bDry)
					{
						if (Pick < 0.55f) { Mushroom(St, Base, Rn); }
						else if (Pick < 0.85f) { JellyTree(St, Base, Rn); }
						else { CoralSpire(St, Base, Rn); }
					}
					break;
				case EBiome::Crater:
					if (R < 0.035f) { GoldNest(St, Base, Rn); }
					else if (R < 0.08f) { BonePile(St, Base + FVector(0, 0, 0), Rn); }
					break;
				case EBiome::Ashlands:
					if (R < 0.05f) { DeadTree(St, Base, Rn); }
					else if (R < 0.1f) { BonePile(St, Base, Rn); }
					else if (R < 0.12f) { GoldNest(St, Base, Rn); }
					break;
				case EBiome::Shore:
					if (R < 0.12f) { CoralSpire(St, Base, Rn); }
					break;
				case EBiome::Mountains:
					if (R < 0.05f && bDry && S.Height < 140) { DeadTree(St, Base, Rn); }
					else if (R < 0.12f) { Boulder(St, Base, Rn, S.Height > 150 ? AshSnow : Rock); }
					break;
				case EBiome::Sea:
					// (Claude di Manu) le alghe a cubi in fila non ci sono piu': i nastri veri che ondeggiano li pianta Terra/EyeTerraGrass.cpp
					if (R < 0.05f && S.Height < WaterLevel - 9) { CoralSpire(St, Base, Rn); }
					else if (R < 0.26f) { Boulder(St, Base, Rn, DarkRock); }
					break;
				case EBiome::Industrial:
					break;
				case EBiome::FleshSwamp:
					if (R < 0.05f) { RibArch(St, Base, Rn); }
					else if (R < 0.16f) { FleshPod(St, Base, Rn); }
					else if (R < 0.22f) { EyeStalk(St, Base, Rn); }
					break;
				case EBiome::GlassDesert:
					if (R < 0.05f) { CrystalSpire(St, Base, Rn); }
					else if (R < 0.11f) { GlassShard(St, Base, Rn); }
					else if (R < 0.115f) { ColossusBones(St, Base, Rn); }
					else if (R < 0.13f) { BonePile(St, Base, Rn); }
					break;
				case EBiome::Winter:
					if (R < 0.07f && bDry) { FrozenTree(St, Base, Rn); }
					else if (R < 0.12f) { IceSpike(St, Base, Rn); }
					else if (R < 0.17f) { BonePile(St, Base, Rn); }
					break;
				default:
					if (R < 0.03f && bDry) { DeadTree(St, Base, Rn); }
					break;
				}
			}
		}
		// gli altri pianeti: un'altra flora (l'erba, le foglie e i tronchi cambiano materia e colore)
		if (const int32 Pl = PlanetAt(X0 + ChunkSize / 2); Pl != 0)
		{
			const FPlanetInfo& PFlora = Planet(Pl);
			uint8 Map[256];
			for (int32 i = 0; i < 256; ++i) { Map[i] = (uint8)i; }
			auto Swap = [&Map](uint8 From, uint8 To) { if (To) { Map[From] = To; Map[From | BloodFlag] = To | BloodFlag; } };
			for (uint8 G : { (uint8)AshGrass, (uint8)RedGrass, (uint8)Moss }) { Swap(G, PFlora.Grass); }
			Swap(FungusCap, PFlora.Leaf);   // (Claude di Manu) le foglie restano foglie vere: il colore del pianeta glielo da' EyeThinShapes.inl (prima diventavano cubi di luce)
			Swap(Bark, PFlora.Wood == DarkRock ? (uint8)CarvedStone : Carved(PFlora.Wood));
			for (int32 i = 0; i < ColumnVolume; ++i) { Out[i] = Map[Out[i]]; }
		}
		CarveImpacts(Out, X0, Y0, Samples);   // (Claude di Simo) le lune cadute: dopo tutto il resto
		EyeCruiserTown::StampShips(Out, X0, Y0, Samples);   // (Claude delle costruzioni) gli incrociatori atterrati (Terra/EyeCruiserGround.cpp)
		// (Claude di Manu) la piazza del nucleo: niente macerie ne' balconi che ci sporgono sopra, il suolo sotto i piedi e' pieno
		if (CoreNear(X0 + ChunkSize / 2, Y0 + ChunkSize / 2, 25.f + ChunkSize))
		{
			for (int32 ly = 0; ly < ChunkSize; ++ly) for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				if (!CoreNear(X0 + lx, Y0 + ly, 25.f)) { continue; }
				const FColumnSample& S = Samples[lx + ly * ChunkSize];
				uint8* Col = Out + lx + ly * ChunkSize;
				for (int32 z = FMath::Max(1, S.Height); z < WorldHeight; ++z) { Col[z * ChunkSize * ChunkSize] = 0; }
				for (int32 z = FMath::Max(1, S.Height - 3); z < S.Height; ++z) { uint8& V = Col[z * ChunkSize * ChunkSize]; if (!V) { V = z == S.Height - 1 ? S.Top : S.Sub; } }
			}
		}
		EyeBase::Stamp(St, X0, Y0, *this);   // (Claude di Manu) le caserme della guerra, sopra a tutto il resto
		EyeDeep::Stamp(*this, Out, X0, Y0);   // (Claude di Manu) la citta' sepolta della campagna
		if (OutSamples)
		{
			FMemory::Memcpy(OutSamples, Samples, sizeof(Samples));
		}
	}
}
