// EYE IN THE SKY - TERRA, il pianeta di partenza.
//
// Il mondo e' fatto di blocchi da 50 cm (voxel): tutto si rompe. Questo file
// contiene solo i DATI e il GENERATORE (funzioni pure, usabili da qualunque
// thread): che blocco c'e' in ogni punto, in che bioma siamo, dove stanno le
// citta' in rovina, gli alberi con gli occhi, i funghi, i crateri.
//
// Coordinate: un voxel = 50 uu. Le colonne (chunk) sono 32x32 voxel in pianta
// e alte 256 (128 m), divise in 8 sezioni da 32^3 per la mesh.
#pragma once

#include "CoreMinimal.h"
#include <cmath>

namespace EyeTerra
{
	constexpr int32 VoxelSize = 50;            // uu
	constexpr int32 ChunkSize = 32;            // voxel per lato
	constexpr int32 WorldHeight = 256;         // voxel
	constexpr int32 SectionsPerColumn = WorldHeight / ChunkSize;
	constexpr int32 SectionVolume = ChunkSize * ChunkSize * ChunkSize;
	constexpr int32 ColumnVolume = ChunkSize * ChunkSize * WorldHeight;
	constexpr int32 WaterLevel = 34;           // voxel: sotto c'e' il mare tossico
	constexpr uint8 BloodFlag = 0x80;          // bit alto: blocco sporco di sangue

	// --- I PIANETI: lo stesso mondo infinito, a 60 km l'uno dall'altro lungo X. Ognuno ha i suoi
	// biomi e il suo cielo; ci si va col SALTO della nave-casa (Space/EyeTerraSpace), niente caricamenti.
	// I pianeti sono INFINITI e generati dal numero (0 = Terra; 1, 2, 3... e -1, -2...): piu' esplori,
	// piu' ne trovi. Ognuno ha nome, biomi, flora (il blocco dell'erba e delle foglie) e fauna sue.
	/** (Edward) LA GRAVITA' VERA: 9,8 m/s^2 (in cm/s^2). Tutto cade con questa: giocatori, nemici, veicoli, blocchi che
	 *  crollano, granate, schegge, oggetti a terra, navi che precipitano. Prima ognuno aveva la sua (1500-2000). */
	constexpr float WorldGravity = 980.665f;
	// Velocita' finale e spostamento esatto nello stesso intervallo (cm, s).
	struct FVerticalStep { double Speed, DeltaZ; };
	inline FVerticalStep AirStep(double Vz, double Dt, double Terminal = 5500.0, double G = WorldGravity)
	{
		if (Dt <= 0.0) { return {Vz,0.0}; }
		double Rise = 0.0;
		if (Vz > 0.0)
		{
			if (Vz >= G*Dt) { return {Vz-G*Dt, (Vz-0.5*G*Dt)*Dt}; }
			Rise = 0.5*Vz*Vz/G;
			Dt -= Vz/G;
			Vz = 0.0;
		}
		// Resistenza quadratica solo in caduta. log1p evita cancellazione vicino all'apice.
		const double X = G*Dt/Terminal;
		const double HalfSinh = std::sinh(0.5*X);
		const double Drag = 2.0*HalfSinh*HalfSinh - (Vz/Terminal)*std::sinh(X);
		const double T = std::tanh(X);
		return {(Vz-Terminal*T)/(1.0-Vz*T/Terminal), Rise-Terminal*Terminal/G*std::log1p(Drag)};
	}
	inline double IntegrateAirFall(double Vz, float Dt, double Terminal = 5500.0, double G = WorldGravity)
	{
		return AirStep(Vz,Dt,Terminal,G).Speed;
	}
	constexpr int32 PlanetSpacing = 120000;    // voxel (60 km): in ipervelocita' dall'orbita meno di 30 secondi
	/** Quanto e' grande il pianeta visto dall'orbita (raggio in uu): una sfera sotto la sua fascia di mondo. */
	inline double PlanetVisualRadius(float Size) { return (double)PlanetSpacing * VoxelSize * Size * 2.6; }
	/** Su che pianeta e' questa colonna (0 = Terra). */
	inline int32 PlanetAt(int32 VoxelX)
	{
		const int32 Shifted = VoxelX + PlanetSpacing / 2;
		return Shifted >= 0 ? Shifted / PlanetSpacing : -((-Shifted + PlanetSpacing - 1) / PlanetSpacing);
	}
	inline int32 PlanetAtWorld(double WorldX) { return PlanetAt((int32)FMath::Clamp(FMath::FloorToDouble(WorldX / VoxelSize), -2.0e9, 2.0e9)); }
	/** Il centro del pianeta, in uu (X). */
	inline double PlanetCenterX(int32 Index) { return (double)Index * PlanetSpacing * VoxelSize; }

	// --- PIANETI FINITI CHE SI AVVOLGONO: ogni pianeta e' una mappa di PlanetTile x PlanetTile voxel (8 km,
	// come Skyrim) centrata su (PlanetCenterX, 0), col mare tutto intorno al bordo. Oltre il bordo il mondo
	// si RIPETE (le coordinate si avvolgono), e chi passa il bordo viene portato dall'altra parte: si fa il
	// giro del pianeta come su una palla. Dallo spazio e' una sfera.
	constexpr int32 PlanetTile = 16000;        // voxel (8 km), multiplo di ChunkSize
	constexpr int32 EdgeSea = 700;             // voxel: il mare del bordo (la costa comincia cosi' lontano dal bordo)

	// --- (Claude di Simo) LE LUNE COME MAPPE: i corpi SystemCount..BodyCount-1 sono le lune dei pianeti, nell'ordine dei
	// pianeti (Luna di Terra = 15, le due di Ruggine = 16 e 17...). Stesso mondo a fasce dei pianeti, ma la mappa e' piu'
	// piccola (MoonTile, 2 km), la gravita' e' bassa e non c'e' aria. Il suolo e la base: Terra/EyeTerraGenMoon.cpp.
	constexpr int32 SystemCount = 15;   // (Manu) 15 pianeti: 3 case delle fazioni + 12 da colonizzare (la guerra galattica, Terra/EyeConquest)
	constexpr uint8 MoonsOf[SystemCount] = { 1, 2, 4, 3, 1, 0, 0, 1, 2, 3, 2, 0, 3, 1, 2 };
	constexpr int32 MoonCount = 25;
	constexpr int32 BodyCount = SystemCount + MoonCount;
	constexpr int32 MoonTile = 4096;           // voxel (2 km), multiplo di ChunkSize e di LotPitch
	inline bool IsMoon(int32 Index) { return Index >= SystemCount && Index < BodyCount; }
	/** La luna numero Moon (0..) del pianeta. */
	inline int32 MoonBody(int32 Planet, int32 Moon) { int32 N = SystemCount + Moon; for (int32 i = 0; i < Planet; ++i) { N += MoonsOf[i]; } return N; }
	/** Il pianeta di una luna (di un pianeta: lui stesso) e che numero e' fra le sue lune. */
	inline int32 MoonParent(int32 Index, int32* OutMoon = nullptr)
	{
		if (!IsMoon(Index)) { if (OutMoon) { *OutMoon = -1; } return Index; }
		int32 N = Index - SystemCount;
		for (int32 i = 0; i < SystemCount; ++i) { if (N < MoonsOf[i]) { if (OutMoon) { *OutMoon = N; } return i; } N -= MoonsOf[i]; }
		return 0;
	}
	/** Quanto e' larga la mappa di questo corpo (voxel). */
	inline int32 TileOf(int32 Index) { return IsMoon(Index) ? MoonTile : PlanetTile; }
	/** La gravita' di un corpo (cm/s2): sulle lune fra un sesto e un terzo di quella vera. */
	inline double GravityOf(int32 Index) { return IsMoon(Index) ? WorldGravity * (0.17 + 0.05 * (Index % 4)) : WorldGravity; }
	inline double GravityAt(double WorldX) { return GravityOf(PlanetAtWorld(WorldX)); }

	inline int32 WrapAround(int32 V, int32 Center, int32 Tile = PlanetTile)
	{
		int32 D = (V - Center + Tile / 2) % Tile;
		if (D < 0) { D += Tile; }
		return Center - Tile / 2 + D;
	}
	/** Il punto della mappa del suo pianeta che corrisponde a (X, Y) voxel (dentro la mappa: uguale). */
	inline void WrapVoxel(int32& X, int32& Y)
	{
		const int32 Pl = PlanetAt(X), T = TileOf(Pl);
		X = WrapAround(X, Pl * PlanetSpacing, T);
		Y = WrapAround(Y, 0, T);
	}
	/** Quanto (voxel) manca al bordo della mappa del pianeta (negativo: oltre). */
	inline int32 EdgeDistance(int32 X, int32 Y)
	{
		const int32 Pl = PlanetAt(X);
		const int32 Lx = FMath::Abs(X - Pl * PlanetSpacing);
		return TileOf(Pl) / 2 - FMath::Max(Lx, FMath::Abs(Y));
	}
	/** Il raggio con cui la mappa si avvolge sulla sfera: un giro intero = PlanetTile (uu). */
	inline double PlanetWrapRadius(int32 Index) { return (double)TileOf(Index) * VoxelSize / (2.0 * PI); }
	struct FPlanetInfo
	{
		FString Name;
		FString Desc;
		FLinearColor Color = FLinearColor::White;   // visto dallo spazio
		FLinearColor Atmo = FLinearColor::White;    // l'aria (cielo e nebbia), l'alone dallo spazio
		float Size = 0.1f;                          // raggio, in unita' del sistema
		bool bRing = false;
		FVector SysPos = FVector::ZeroVector;       // dove sta nel sistema dell'Occhio (unita' del sistema)
		uint16 BiomeMask = 0xFFFF;                  // i biomi che ci sono (bit = EBiome)
		uint8 Grass = 0, Leaf = 0, Wood = 0;        // la flora: 0 = come su Terra
		uint8 Fauna = 0;                            // 0 Terra, 1 sciami, 2 bestie grosse, 3 macchine, 4 niente di vivo (solo fazioni)
		float Hills = 1.f;                          // quanto e' mosso il terreno
		uint8 Owner = 255;                          // la fazione che lo tiene (255 = nessuna): li' si combatte
		// --- IL SISTEMA DELL'OCCHIO (Space/EyeTerraPlanets.cpp): solo i pianeti 0..SystemCount-1 ---
		uint8 Look = 0;                             // EPlanetLook: come e' la sua faccia vista dallo spazio
		double OrbitRadius = 0.0;                   // uu dall'Occhio
		float OrbitDays = 10.f;                     // giorni (del gioco) per fare un giro
		float OrbitPhase = 0.f;                     // radianti al giorno 0
		float Tilt = 0.f;                           // inclinazione dell'asse (gradi)
		uint8 Moons = 0;
	};
	EYEINTHESKY_API const FPlanetInfo& Planet(int32 Index);

	// ------------------------------------------------------------------
	// IL SISTEMA DELL'OCCHIO: l'Occhio al centro (e' lui la stella) e SystemCount pianeti che gli
	// girano intorno, ognuno con la sua orbita, le sue lune e la sua faccia. Le superfici restano
	// le fasce del mondo a blocchi (PlanetCenterX): nello spazio la nave vola nel sistema, e
	// scendendo su un pianeta entra nella sua fascia (vedi Space/EyeTerraPlanets.cpp).
	// ------------------------------------------------------------------
	enum class EPlanetLook : uint8 { Terra, Rust, Bands, Ringed, Ice, Toxic, Lava, Moon, MoonSulfur, MoonIce };
	/** Un corpo dove si puo' andare: i pianeti e (Claude di Simo) le lune. Solo i pianeti: Index < SystemCount. */
	inline bool InSystem(int32 Index) { return Index >= 0 && Index < BodyCount; }
	/** "Il pianeta" numero EyeBody e' l'Occhio stesso (si puo' puntare, ma avvicinarsi brucia). */
	constexpr int32 EyeBody = 100;
	inline FString BodyName(int32 Index) { return Index == EyeBody ? FString(TEXT("L'OCCHIO")) : Planet(Index).Name; }
	/** Il raggio dell'Occhio (uu, nel sistema). */
	EYEINTHESKY_API double EyeSysRadius();
	/** Il raggio vero (uu) di un pianeta del sistema. */
	inline double PlanetRadius(int32 Index) { return PlanetVisualRadius(Planet(Index).Size); }
	/** Dove sta un pianeta del sistema (uu, l'Occhio nell'origine, orbite nel piano XY), al giorno Days. */
	EYEINTHESKY_API FVector3d SystemPos(int32 Index, double Days);
	/** Le lune: posizione nel sistema, raggio e faccia. */
	EYEINTHESKY_API FVector3d MoonPos(int32 Index, int32 Moon, double Days);
	EYEINTHESKY_API double MoonRadius(int32 Index, int32 Moon);
	EYEINTHESKY_API EPlanetLook MoonLook(int32 Index, int32 Moon);

	/** I blocchi. 0 = aria. Il bit 7 e' il sangue. */
	enum EBlock : uint8
	{
		Air = 0, Bedrock, Dirt, AshGrass, RedGrass, Rock, DarkRock, Ash, Concrete, ConcreteDark,
		Brick, Asphalt, RustMetal, Bark, LeafDark, FungusCap, FungusGlow, EyeWhite, Iris, Pupil,
		Gold, ToxicGoo, AshSnow, Bone, Flesh, Steel, WindowLit, Ember, Coral, JellyGlow,
		Moss, Rubble, GlassDark, Scorched, Tile, PaleCap, IrisGold,
		// --- sopravvivenza, basi, biomi nuovi ---
		Plank, Marble, HaloGold, Crystal, Ice, FleshDark, Vein, NeonRed, NeonGreen,
		GoodsRed, GoodsYellow, GoodsBlue, Electronics, ConsoleLit, Cloth, Lamp, Sand, FusedGlass,
		ScrapWall, Hull, TileWhite, Rail,
		// --- le casse: [F] per aprirle (o spaccale) ---
		Crate, CrateMil, Reliquary,
		// --- il mare, le fabbriche ---
		Hazard, Pipe, Cladding, FactoryBrick, Oil, Seaweed, Pebbles,
		// --- la casa nella nave ---
		Carpet, Wallpaper, Sofa, LampShade, Hob,
		// --- (Claude di Manu) LE CITTA' INFINITE: neon, schermi rotti, ferri d'armatura, ossa dei palazzi, ragnatele ---
		NeonPink, NeonCyan, ScreenBlue, ScreenPink, Rebar, BoneWall, Web, EggGlow, Cable, MarbleOld, LeafGold,
		// --- (Claude di Simo) LE CAPITALI DELLE FAZIONI: osso a costole, ragnatela fitta, marmo con l'oro, chitina verde, carne rossa ---
		BoneRib, WebDense, MarbleGold, Chitin, FleshRed,
		// --- (Claude di Manu) lo scafo della navetta posata: solido e si rompe, ma lo disegna il suo modello (EyeShuttleBody) ---
		HiddenHull,
		// --- (Claude di Manu) LE COSE SCOLPITE (statue, colonne, archi): pelle liscia, i cubi si vedono solo quando si rompono ---
		CarvedMarble, CarvedGold, CarvedStone, CarvedIron, CarvedBone,
		NumBlocks
	};

	/** Che suono fa un blocco quando lo colpisci o ci cammini sopra. */
	enum class ESurface : uint8 { Soft, Stone, Metal, Wood, Flesh, Glass };

	struct FBlockInfo
	{
		FLinearColor Color;
		float Emissive;     // 0..1
		uint8 Hits;         // colpi di pistola per romperlo (255 = indistruttibile)
		ESurface Surface;
	};

	EYEINTHESKY_API const FBlockInfo& Block(uint8 Type);
	EYEINTHESKY_API FLinearColor BlockColor(uint8 TypeWithFlags);
	/** Il disegno della faccia (per il materiale dei blocchi: mattoni, assi, lamiera...). */
	EYEINTHESKY_API uint8 BlockPattern(uint8 Type);
	inline bool IsCarved(uint8 T) { T &= 0x7F; return T >= CarvedMarble && T <= CarvedBone; }
	/** Lo stesso materiale, ma scolpito. Le luci e il vetro restano come sono. */
	inline uint8 Carved(uint8 T)
	{
		switch (T)
		{
		case Marble: case MarbleOld: case TileWhite: return CarvedMarble;
		case Gold: case HaloGold: case MarbleGold: return CarvedGold;
		case Concrete: case ConcreteDark: case Tile: return CarvedStone;
		case Steel: case RustMetal: case ScrapWall: case Pipe: return CarvedIron;
		case BoneWall: case BoneRib: return CarvedBone;
		default: return T;
		}
	}
	inline bool IsCrate(uint8 T) { T &= 0x7F; return T == Crate || T == CrateMil || T == Reliquary; }

	enum class EBiome : uint8 { City, EyeForest, Fungal, Crater, Ashlands, Mountains, Shore, FleshSwamp, GlassDesert, Winter, Sea, Industrial, Num };
	EYEINTHESKY_API const TCHAR* BiomeName(EBiome B);

	/** Tutto quello che serve sapere di una colonna di terreno (senza strutture). */
	struct FColumnSample
	{
		int32 Height = 0;          // primo voxel d'aria sopra il terreno
		EBiome Biome = EBiome::Ashlands;
		uint8 Top = AshGrass;
		uint8 Sub = Dirt;
		float CityWeight = 0.f;    // 0..1, 1 = dentro una citta'
		int32 CityGround = 0;      // quota delle strade
		uint8 CityKind = 0;        // 1 = fabbriche
		FIntPoint CityCenter = FIntPoint::ZeroValue;
		float CityRadius = 0.f;
		float MountainMask = 0.f;
		// --- (Claude di Manu) LA CITTA' INFINITA: copre tutto il pianeta fra un distretto e l'altro ---
		float Urban = 0.f;         // 0..1, oltre 0.5 qui c'era la citta' (0 sui monti e nel mare del bordo)
		float Sprawl = 0.f;        // 0..1, oltre 0.5 le strade si vedono ancora (0 anche dove la citta' e' crollata)
		float Collapsed = 0.f;     // 0..1, quanto qui la citta' e' crollata: sabbia, neve, bosco, crateri sopra le strade
		int32 StreetZ = 0;         // la quota della strada (anche quando e' sepolta o sott'acqua)
		uint8 Feature = 0;         // il segno del pianeta in questo punto (1 lava, 2 geyser, 3 oasi, 4 canyon)
	};

	/** Una citta' in rovina (centro e raggio in voxel). */
	struct FCity
	{
		FIntPoint Center;
		float Radius;
		int32 Ground;
		uint32 Seed;
		uint8 Kind = 0;   // 0 citta' morta, 1 le rovine antiche
		uint8 Capital = 255;   // (Manu) LA CAPITALE di una fazione (0 Seguaci, 1 Fedeli, 2 Fnord): intatta, illuminata, col porto spaziale
	};

	/** (Claude di Manu) Una rovina immensa vista da lontano: i suoi pezzi grossi (voxel, dal suo centro). */
	struct FMegaPart { FVector2f At, Size; float H; bool bRound; };
	EYEINTHESKY_API void MegaShape(int32 Kind, uint32 InSeed, TArray<FMegaPart>& Out);

	/** Un palazzo (per i lotti di una citta'): usato anche per le sagome lontane. */
	struct FBuilding
	{
		bool bValid = false;
		FIntPoint Min, Max;        // impronta in voxel (inclusi)
		int32 Ground = 0;
		int32 Height = 0;          // in voxel
		float Ruin = 0.f;          // 0 intatto .. 1 crollato
		uint8 Wall = Concrete;
		uint32 Seed = 0;
		uint8 Kind = 0;            // 0 palazzo, 2 capannone, 3 ciminiera, 4 serbatoi
		uint8 Style = 0;           // la civilta' che l'ha costruito (CityStyle)
		uint8 Scene = 0;           // (Claude di Manu) 1..4: non un palazzo ma un GRANDE SCENARIO (Terra/EyeTerraGenScenes.cpp)
	};

	/**
	 * (Claude di Manu) LE TRE CIVILTA': chi ha costruito la citta' infinita del pianeta (PIANETI.md). Non cambia con la guerra.
	 * 0 = ROSSI (Seguaci: cemento, neon, cavi), 1 = ORO (Fedeli: marmo e anelli), 2 = VERDI (Fnord: torri d'ossa e ragnatele).
	 */
	EYEINTHESKY_API uint8 CityStyle(int32 Planet);
	/** (Claude di Manu) Quanto e' largo il palazzo (mezza larghezza, in voxel) a quella quota: serve a disegnarlo uguale da lontano. */
	EYEINTHESKY_API float TowerHalf(const FBuilding& B, int32 Zr);
	/** Sotto questa altezza non e' una torre: un padiglione (oro) o una cupola (verdi). */
	constexpr int32 TowerFrom = 36;

	/** (Claude di Manu) Un lotto della citta' infinita (la griglia delle strade e' una sola per tutto il pianeta, passo LotPitch). */
	struct FSprawlLot
	{
		bool bStreets = false;     // qui c'e' la citta' infinita (se no: monti, mare aperto, un luogo, un distretto di guerra)
		bool bDistrict = false;    // lo riempie un distretto di guerra (BuildingAt)
		float Collapsed = 0.f;
		int32 Ground = 0;
		uint32 Seed = 0;
		FVector2f Crater = FVector2f::ZeroVector;   // il cratere di una bomba (raggio 0: niente)
		float CraterR = 0.f;
		uint8 Capital = 255;       // la capitale di una fazione: palazzi sani (0 rossi, 1 oro, 2 verdi)
		FBuilding B;               // il palazzo (nei distretti e' quello di BuildingAt)
	};

	/** I luoghi: dove si commercia, si saccheggia, si muore. */
	enum class EPlace : uint8
	{
		BanditOutpost,   // banditi che commerciano (non sparare per primo)
		BanditFort,      // il covo dei banditi: ostile, pieno di roba
		CivilOutpost,    // sopravvissuti: commercio, reclute, un pozzo
		CelestialBase,   // una torre bianca che sale oltre il cielo
		Metro,           // sotto la citta': i mercanti
		Bunker,          // il TUO bunker segreto: qui si comincia, la nave e' sul tetto
		Skyscraper,      // un grattacielo solo, in una radura: si sale fino in cima
		Monolith,        // forme che non dovrebbero esserci: obelischi storti, cubi sospesi, anelli
		Front,           // FRONTE DI TRINCEA: due linee di trincee una davanti all'altra, la battaglia campale
		WarBase,         // (Edward) BASE DA CONQUISTARE (tipo PlanetSide): una ogni WarCell, collegate alle vicine; Faction = chi la tiene all'inizio
		MoonBase,        // (Claude di Simo) LA BASE DELLA LUNA: una per luna, al centro; chi la prende tiene la luna (Terra/EyeMoons)
		Prize,           // (Claude di Simo) L'OBIETTIVO UNICO DEL PIANETA: uno su ogni pianeta di battaglia; BaseIndex = quale (Terra/EyePrizes)
		Num
	};
	EYEINTHESKY_API const TCHAR* PlaceName(EPlace P);

	struct FPlace
	{
		EPlace Type = EPlace::Num;
		FIntPoint Center = FIntPoint::ZeroValue;   // voxel
		int32 Ground = 0;                          // quota del suolo (voxel)
		int32 Radius = 0;                          // voxel
		uint32 Seed = 0;
		uint64 Id = 0;
		/** Metro: il pavimento della sala (voxel). */
		int32 Floor = 0;
		/** Il bunker di casa: qui si comincia. */
		bool bStart = false;
		/** Le basi delle fazioni (Type Bunker): di chi e' (EyeFaction) e quale (0 = la principale). */
		uint8 Faction = 0;
		uint8 BaseIndex = 0;
	};

	/** (Claude di Simo) L'obiettivo di un pianeta: quale (EyePrizes::EPrize), -1 se non ne ha; e i suoi tre comandi (voxel dal centro). */
	inline int32 PrizeIndex(int32 Pl)
	{
		switch (Pl) { case 1: return 0; case 2: return 1; case 4: return 2; case 5: return 3; case 6: return 4; case 7: return 5; case 9: return 6; default: return -1; }
	}
	inline FIntPoint PrizeNode(int32 K) { return K == 0 ? FIntPoint(0, 34) : (K == 1 ? FIntPoint(-29, -17) : FIntPoint(29, -17)); }

	/** (Claude di Simo) UNA LUNA CADUTA: dove ha colpito il pianeta (voxel del mondo) e quale luna era. Le stesse per tutti (le dice chi ospita). */
	struct FMoonImpact
	{
		int32 Body = -1;
		int32 X = 0, Y = 0;
		int32 Planet() const { return PlanetAt(X); }
		bool operator==(const FMoonImpact& O) const { return Body == O.Body && X == O.X && Y == O.Y; }
	};
	constexpr int32 ImpactRadius = 420;        // voxel (210 m): la conca; l'argine arriva a 1.4 volte
	EYEINTHESKY_API void SetImpacts(const TArray<FMoonImpact>& In);
	EYEINTHESKY_API void GetImpacts(TArray<FMoonImpact>& Out);
	/** La luna e' caduta: non c'e' piu'. */
	EYEINTHESKY_API bool IsMoonGone(int32 Body);
	/** Il punto sta nella conca di una luna caduta (Scale volte il raggio)? */
	EYEINTHESKY_API bool InImpact(int32 X, int32 Y, float Scale = 1.f);

	/** Il generatore: stesso seme = stesso pianeta. Copiabile, nessun UObject. */
	struct EYEINTHESKY_API FGenerator
	{
		uint32 Seed = 1337;

		FColumnSample Sample(int32 X, int32 Y) const;
		/** (Claude di Manu) la quota della strada per metro e fogne: presa ogni 16 m e raccordata in mezzo, cosi' le gallerie salgono piano. Base: dove comincia la strada.
		 *  I punti cadono in cima alle scale: li' la quota e' quella vera e si esce in strada in piano. */
		int32 UnderZ(bool bAlongY, int32 Base, int32 Width, int32 Al) const;
		/** (Claude di Simo) Come Sample, ma coi crateri delle lune cadute: per le viste da lontano e la quota del suolo. */
		FColumnSample SampleNow(int32 X, int32 Y) const;
		/** (Claude di Simo) La base di una luna (Body = SystemCount..BodyCount-1). */
		static FPlace MoonBaseOf(int32 Body);
		/** (Claude di Simo) L'obiettivo unico del pianeta (Terra/EyePrizes); false se non ne ha. */
		bool PrizeOf(int32 PlanetIndex, FPlace& Out) const;
		/** La citta' piu' vicina (se esiste) che tocca questo punto. */
		bool FindCity(int32 X, int32 Y, FCity& Out, float Margin = 90.f) const;   // Margin: fin dove oltre le case (voxel)
		/** Il palazzo del lotto che contiene (X,Y), se c'e'. */
		FBuilding BuildingAt(const FCity& City, int32 LotX, int32 LotY) const;
		/** (Claude di Manu) Il lotto della citta' infinita: X = AX * LotPitch .. + LotPitch - 1 (la strada e' nei primi StreetWidth). */
		FSprawlLot SprawlLot(int32 AX, int32 AY) const;
		/** (Claude di Manu) I relitti della trama: al massimo uno per cella, dove non c'e' niente (sempre lo stesso posto). */
		struct FRelic { float X = 0.f, Y = 0.f, Z = 0.f; int32 Kind = -1; uint32 Seed = 0; };
		static constexpr int32 RelicCell = 288;
		bool RelicIn(int32 CellX, int32 CellY, FRelic& Out) const;
		bool RelicNear(int32 X, int32 Y, float Dist) const;
		/** (Claude di Manu) Le rovine immense dentro la citta' infinita: al massimo una per cella di 12 lotti; attorno i lotti restano vuoti. */
		static constexpr int32 MegaCell = 768;
		bool MegaIn(int32 CellX, int32 CellY, FRelic& Out) const;
		bool MegaNear(int32 X, int32 Y, float Dist) const;
		/** Riempie una colonna intera (ColumnVolume byte, indice x + 32*(y + 32*z)). */
		void GenerateColumn(int32 CX, int32 CY, uint8* Out, FColumnSample* OutSamples = nullptr) const;
		/** La citta' di una cella della griglia delle citta' (se c'e'). */
		bool CityInCell(int32 CellX, int32 CellY, FCity& Out) const;
		/** Dove nasce Edward: ai margini della prima citta', guardando i palazzi. */
		FVector SpawnPoint(float& OutYaw) const;
		/** Il punto (in voxel) dove giace la nave rara n-esima. */
		FIntPoint ShipSite(int32 Index) const;

		/** Avamposti e covi (griglia da 288 voxel). */
		bool PlaceInCell(int32 CellX, int32 CellY, FPlace& Out) const;
		/** Basi celesti (griglia da 1600 voxel, rare). */
		bool CelestialInCell(int32 CellX, int32 CellY, FPlace& Out) const;
		/** Grattacieli soli e monoliti (griglia da 520 voxel, fuori dalle citta'). */
		bool WonderInCell(int32 CellX, int32 CellY, FPlace& Out) const;
		/** I FRONTI DI TRINCEA (griglia da FrontCell voxel, uno ogni due celle circa): li' si combatte. */
		bool FrontInCell(int32 CellX, int32 CellY, FPlace& Out) const;
		/**
		 * (Edward) LE BASI DA CONQUISTARE, TIPO PLANETSIDE: una per cella della griglia da WarCell voxel (se il posto va bene),
		 * collegate alle basi delle celle vicine. Ogni pianeta e' diviso fra le tre fazioni: Faction = chi la tiene
		 * all'inizio (la piu' vicina delle tre "capitali" del pianeta). Uguale su tutti i computer (stesso seme).
		 */
		bool WarBaseInCell(int32 CellX, int32 CellY, FPlace& Out) const;
		/** Le basi collegate a questa (le celle attorno, anche in diagonale, se hanno una base). */
		void WarNeighbors(const FPlace& Base, TArray<FPlace>& Out) const;
		/** La cella della griglia delle basi che contiene questo punto (voxel). */
		static FIntPoint WarCellOf(int32 X, int32 Y);
		/** La stazione della metro all'incrocio (LotX, LotY) della citta', se c'e'. */
		bool MetroAt(const FCity& City, int32 LotX, int32 LotY, FPlace& Out) const;
		/** Il tuo bunker segreto, fuori dalla prima citta' (Center = il centro del tetto, Ground = il tetto, Floor = il pavimento). */
		bool HomeBunker(FPlace& Out) const;
		/**
		 * LE BASI DELLE FAZIONI: 2 per fazione, sparse attorno alla prima citta' (ogni fazione dalla sua parte).
		 * Sono bunker coi colori della fazione e un piazzale con NumBasePads piazzole: ogni nave al suo posto.
		 * La base 0 della fazione 0 e' il vecchio bunker di casa. HomeBunker = la base 0 della fazione di casa.
		 */
		void FactionBases(TArray<FPlace>& Out) const;
		static constexpr int32 NumBasePads = 9;
		/** Il centro (voxel) della piazzola Pad della base: la nave ci si posa lunga X (imbardata 0). */
		static FIntPoint BasePad(const FPlace& Base, int32 Pad);
		/** La fazione di chi gioca su questo computer: decide quale base e' "casa" (il mondo e' uguale per tutti). */
		static void SetHomeFaction(int32 F);
		static int32 GetHomeFaction();
		/** Tutti i luoghi entro Radius voxel da (X, Y). */
		void PlacesNear(int32 X, int32 Y, int32 Radius, TArray<FPlace>& Out) const;
		/**
		 * (Manu) LA GUERRA GALATTICA: le CITTA' DA CONQUISTARE del pianeta, enormi (raggio 400-800 voxel), quante dipende dal
		 * pianeta (3-9). Sono le uniche citta' del pianeta (piu' la citta' di casa su Terra, la prima). Uguali su tutti i computer.
		 */
		const TArray<FCity>& WarCities(int32 Planet) const;
		/** Il forte di cintura numero K (0..FortsPerCity-1) della citta': il punto (voxel) dove sorge, fuori dalle case. */
		static FIntPoint CityFortSpot(const FCity& City, int32 K);
		static constexpr int32 FortsPerCity = 2;
		/** La piazza del governo: i lotti attorno al centro della citta' sono vuoti (ci si combatte). */
		static bool IsCityPlaza(const FCity& City, int32 LotX, int32 LotY) { return LotX >= -1 && LotX <= 0 && LotY >= -1 && LotY <= 0 && City.Radius > 380.f; }
		/**
		 * (Manu) LE CASERME della guerra (Terra/EyeConquest): l'incrocio del governo e quelli dei quartieri (voxel, il centro
		 * dell'incrocio). OutGov e' il centro della citta' nelle citta' grandi (la piazza). Uguale su tutti i computer.
		 */
		static void WarCrossings(const FCity& City, FIntPoint& OutGov, TArray<FIntPoint>& OutDistricts);
		/** (Claude di Manu) Dove sta il NUCLEO della citta' (voxel): sul bordo, a meta' strada fra i due forti. Il terreno li' e' spianato. */
		static FIntPoint CityCoreSpot(const FCity& City);
		/** Entro Dist voxel dal nucleo della citta': li' non cresce e non si costruisce niente (si deve vedere, e ci si combatte attorno). */
		bool CoreNear(int32 X, int32 Y, float Dist) const;
		/** Il lotto (LotX, LotY) e' quello di una caserma (ha l'incrocio di un quartiere nell'angolo basso): niente palazzo. */
		static bool IsBarracksLot(const FCity& City, int32 LotX, int32 LotY);
		/** Il centro (voxel) della caserma che sta accanto all'incrocio Crossing: in mezzo al lotto. */
		static FIntPoint BarracksOfCrossing(const FIntPoint& Crossing) { return Crossing + FIntPoint(32, 32); }

		/**
		 * (Manu) IL PORTO SPAZIALE DELLA CAPITALE: i 6 x 4 lotti a nord della piazza del governo non hanno palazzi, li' c'e' la base
		 * della fazione (bunker, piazzole, hangar, torre di controllo, ospedale, mercato): qui nascono i giocatori.
		 */
		static bool IsCapitalBase(const FCity& City, int32 LotX, int32 LotY) { return City.Capital < 3 && LotX >= -3 && LotX <= 2 && LotY >= 1 && LotY <= 4; }
		/** Il centro (voxel) della base della fazione dentro la capitale. */
		static FIntPoint CapitalBaseCenter(const FCity& City) { return City.Center + FIntPoint(StreetWidth / 2, 176); }
		static constexpr float CapitalRadius = 520.f;

		static constexpr int32 PlaceCell = 288;
		static constexpr int32 CelestialCell = 1600;
		static constexpr int32 WonderCell = 520;
		static constexpr int32 FrontCell = 760;
		static constexpr int32 WarCell = 600;
		static constexpr int32 WarBaseRadius = 34;

		static constexpr int32 LotPitch = 64;
		static constexpr int32 StreetWidth = 14;
		/** (Claude di Simo) I VIALI: una strada ogni 5 (in tutte e due le direzioni) e' larga il doppio e attraversa tutta la citta'.
		 *  Line e' il numero del lotto (AX o AY): la strada sta nei primi StreetW(Line) voxel del lotto. */
		static int32 StreetW(int32 Line) { return (((Line % 5) + 5) % 5 == 0) ? StreetWidth * 2 : StreetWidth; }
		/** (Claude di Simo) LE BOMBE ENORMI: al massimo una per cella da BigCraterCell voxel, raggio 50..150 voxel (25..75 m). */
		struct FBigCrater { FVector2f C = FVector2f::ZeroVector; float R = 0.f; int32 Ground = 0; };
		static constexpr int32 BigCraterCell = 640;
		FBigCrater BigCrater(int32 MX, int32 MY) const;
		static constexpr int32 CityCell = 1280;

	private:
		/** (Claude di Simo) LE LUNE (Terra/EyeTerraGenMoon.cpp). */
		FColumnSample SampleMoon(int32 X, int32 Y) const;
		void GenerateMoon(int32 X0, int32 Y0, uint8* Out, FColumnSample* OutSamples) const;
		void CarveImpacts(uint8* Out, int32 X0, int32 Y0, FColumnSample* Samples) const;
		float Fbm(float X, float Y, int32 Oct, float Off) const;
		float Ridged(float X, float Y, int32 Oct, float Off) const;
		void RawHeight(int32 X, int32 Y, float& OutH, float& OutMountain, float* OutFlat = nullptr) const;
		/** (Claude di Manu) La citta' infinita dentro una colonna (Terra/EyeTerraGenCity.cpp). */
		void PaveSprawl(int32 X0, int32 Y0, FColumnSample* Samples) const;
		void StampSprawl(uint8* Out, int32 X0, int32 Y0, const FColumnSample* Samples) const;
	public:
		/** (Claude di Manu) Le strade e i palazzi della citta' sepolta della campagna (Terra/EyeDeepCity.cpp), nella sua copia di lavoro. */
		void DeepStreets(uint8* Out, int32 X0, int32 Y0, FColumnSample* Samples) const;
		/** Il posto della campagna si e' acceso o spento: i lotti gia' visti si ricalcolano. */
		static void ForgetLots();
	private:
		/** (Claude di Simo) scava le bombe enormi: tutto quello che sta sopra la conca (palazzi compresi) se ne va. */
		void CarveBigCraters(uint8* Out, int32 X0, int32 Y0, const FColumnSample* Samples) const;
		bool CityInCellUncached(int32 CellX, int32 CellY, FCity& Out) const;
		bool PlaceOk(int32 X, int32 Y, int32 Radius, int32& OutGround) const;
	};

	inline int32 Idx(int32 X, int32 Y, int32 Z) { return X + ChunkSize * (Y + ChunkSize * Z); }
	inline uint32 Hash(int32 A, int32 B, uint32 S)
	{
		uint32 H = (uint32)A * 374761393u + (uint32)B * 668265263u + S * 2246822519u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return H ^ (H >> 16);
	}
	inline uint32 Hash3(int32 A, int32 B, int32 C, uint32 S) { return Hash(A, B ^ (C * 0x27d4eb2d), S); }
	inline float Hash01(uint32 H) { return (H & 0xFFFFFF) / 16777216.f; }
	inline int32 FloorDiv(int32 A, int32 B) { return (A >= 0) ? A / B : -((-A + B - 1) / B); }
	inline FIntPoint FGenerator::WarCellOf(int32 X, int32 Y) { return FIntPoint(FloorDiv(X, WarCell), FloorDiv(Y, WarCell)); }
	inline int32 Mod(int32 A, int32 B) { const int32 R = A % B; return R < 0 ? R + B : R; }

	/**
	 * La forma di un FRONTE DI TRINCEA (in voxel, attorno a P.Center): U lungo il fronte, V attraverso.
	 * Due trincee a zig-zag a V = -LineOff (lato 0) e +LineOff (lato 1); in mezzo la terra di nessuno.
	 * La usano il generatore (scava) e il regista (mette i soldati nelle trincee).
	 */
	namespace FrontShape
	{
		constexpr int32 HalfLen = 70;
		constexpr int32 LineOff = 30;
		inline float Angle(const FPlace& P) { return Hash01(P.Seed * 13u + 7u) * 3.14159265f; }
		inline void ToLocal(const FPlace& P, float X, float Y, float& U, float& V)
		{
			const float A = Angle(P), C = FMath::Cos(A), S = FMath::Sin(A);
			const float DX = X - P.Center.X, DY = Y - P.Center.Y;
			U = DX * C + DY * S;
			V = -DX * S + DY * C;
		}
		inline FVector2D ToWorld(const FPlace& P, float U, float V)
		{
			const float A = Angle(P), C = FMath::Cos(A), S = FMath::Sin(A);
			return FVector2D(P.Center.X + U * C - V * S, P.Center.Y + U * S + V * C);
		}
		/** Il centro della trincea del lato Side (0/1) al punto U: zig-zag di 16 voxel, largo 3. */
		inline float LineV(float U, int32 Side)
		{
			const float T = FMath::Fmod(FMath::Abs(U + 400.f), 16.f) / 16.f;
			const float Tri = FMath::Abs(T * 2.f - 1.f) * 2.f - 1.f;
			return (Side == 0 ? -1.f : 1.f) * LineOff + Tri * 3.f;
		}
		/** Il fortino di cemento dietro la trincea del lato Side: centro U. */
		inline float PillboxU(int32 Side) { return Side == 0 ? -56.f : 56.f; }
	}
}
