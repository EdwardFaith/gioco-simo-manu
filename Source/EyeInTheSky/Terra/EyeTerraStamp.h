// EYE IN THE SKY - TERRA: attrezzi per scrivere voxel in una colonna (solo per
// il generatore: EyeTerraGen.cpp e EyeTerraGenPlaces.cpp).
#pragma once

#include "Terra/EyeTerraGen.h"

namespace EyeTerra
{
	// ------------------------------------------------------------------
	// Strutture: chi scrive voxel nella colonna (taglia fuori dai bordi)
	// ------------------------------------------------------------------
	struct FStamp
	{
		uint8* Out;
		int32 X0, Y0;

		FORCEINLINE bool In(int32 X, int32 Y, int32 Z) const
		{
			return X >= X0 && X < X0 + ChunkSize && Y >= Y0 && Y < Y0 + ChunkSize && Z >= 1 && Z < WorldHeight;
		}
		FORCEINLINE uint8 Get(int32 X, int32 Y, int32 Z) const
		{
			return In(X, Y, Z) ? Out[Idx(X - X0, Y - Y0, Z)] : 0;
		}
		FORCEINLINE void Put(int32 X, int32 Y, int32 Z, uint8 T, bool bOverwrite = false)
		{
			if (!In(X, Y, Z)) { return; }
			uint8& V = Out[Idx(X - X0, Y - Y0, Z)];
			if (bOverwrite || V == 0) { V = T; }
		}
		/** Una sfera; Fn(dx,dy,dz,d) ritorna il blocco (0 = salta). */
		template <typename F>
		void Sphere(const FVector& C, float R, F Fn, bool bOverwrite = false)
		{
			const int32 Ri = FMath::CeilToInt(R);
			const int32 CX = FMath::FloorToInt(C.X), CY = FMath::FloorToInt(C.Y), CZ = FMath::FloorToInt(C.Z);
			if (CX + Ri < X0 || CX - Ri >= X0 + ChunkSize || CY + Ri < Y0 || CY - Ri >= Y0 + ChunkSize) { return; }
			for (int32 z = CZ - Ri; z <= CZ + Ri; ++z)
			for (int32 y = CY - Ri; y <= CY + Ri; ++y)
			for (int32 x = CX - Ri; x <= CX + Ri; ++x)
			{
				const FVector D(x + 0.5f - C.X, y + 0.5f - C.Y, z + 0.5f - C.Z);
				const float L = D.Size();
				if (L <= R)
				{
					const uint8 T = Fn(D, L);
					if (T) { Put(x, y, z, T, bOverwrite); }
				}
			}
		}
		void Line(const FVector& A, const FVector& B, float R, uint8 T, bool bOverwrite = false)
		{
			const float Len = FVector::Dist(A, B);
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(Len * 2.f));
			for (int32 i = 0; i <= Steps; ++i)
			{
				const FVector P = FMath::Lerp(A, B, i / (float)Steps);
				if (R < 0.75f)
				{
					Put(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z), T, bOverwrite);
				}
				else
				{
					Sphere(P, R, [T](const FVector&, float) { return T; }, bOverwrite);
				}
			}
		}
	};

	struct FRng
	{
		uint32 S;
		explicit FRng(uint32 InS) : S(InS ? InS : 1u) {}
		float F() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S & 0xFFFFFF) / 16777216.f; }
		float R(float A, float B) { return A + (B - A) * F(); }
		int32 I(int32 A, int32 B) { return A + (int32)(F() * (B - A + 1) * 0.9999f); }
	};


	inline float SmoothStep(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Stampa le strutture dei luoghi (avamposti, covi, basi celesti, metro) che toccano la colonna. */
	void StampPlace(FStamp& St, const FPlace& P);
	/** Le fabbriche della Edward Industries: capannone, ciminiera, serbatoi. */
	void StampFactoryColumn(uint8* Col, const FBuilding& B, int32 X, int32 Y, uint32 Seed);

	// ------------------------------------------------------------------
	// (Claude di Manu) LE ROVINE (Terra/EyeTerraGenCity.cpp): che cosa la guerra ha tolto a un palazzo
	// ------------------------------------------------------------------
	struct FRuin
	{
		/** Un morso: piano inclinato (spezzato a meta'), scatola (angolo o facciata aperti), sfera (cannonata, cratere). */
		struct FBite { uint8 Type = 0; FVector3f C = FVector3f::ZeroVector; FVector3f E = FVector3f::ZeroVector; };
		FBite Bites[8];
		int32 Num = 0;
		/** I mucchi di macerie ai piedi (x, y, raggio, altezza). */
		FVector4f Mounds[4];
		int32 NumMounds = 0;
		/** Quanto quel punto e' lontano dal taglio: sopra 0 e' ancora in piedi, sotto e' crollato (voxel). */
		float Keep(float X, float Y, float Z) const;
	};
	FRuin MakeRuin(const FBuilding& B);
	/** Una colonna del palazzo, nello stile della sua civilta'. bAlive: intatto, finestre accese, bordo del tetto Accent. */
	/** (Claude di Manu) Un grande scenario (B.Scene) sul lotto che comincia a LotX, LotY; Sx, Sy: quanto sono larghe le sue strade. */
	void StampScene(FStamp& St, const FBuilding& B, int32 LotX, int32 LotY, int32 Sx, int32 Sy, int32 Pl, bool bAlive);
	/** (Claude di Manu) Le citta' della trama: quale (1..5, 0 nessuna) copre il lotto LX, LY; macchie rotonde dentro celle di N lotti. */
	uint8 StoryTheme(int32 LX, int32 LY, int32 N, uint32 S);
	/** Quanto e' alto, circa, un lotto-scenario (per le sagome viste in volo e per le isole che ci passano sopra). */
	int32 SceneHeight(uint8 Scene, uint8 Style);
	/** Un relitto grande nel paese vuoto: 0 la porta, 1 il colosso caduto, 2 la chiglia, 3 il cimitero dei robot, 4 il pozzo dei server. */
	void StampRelic(FStamp& St, float X, float Y, float Z, int32 Kind, uint32 InSeed);
	/** Il pezzo grande in mezzo a un incrocio: dado di schermi (0), crociera di marmo (1), tela con le zanne (2). Sotto ci si passa. */
	void StampCrossing(FStamp& St, int32 X, int32 Y, int32 Ground, uint8 Style, int32 Pl, uint32 InSeed, bool bAlive);
	/** Un'isola che galleggia sopra le citta' dei Fedeli: guglia, anello, cascate. Z = il prato. */
	void StampGoldIsland(FStamp& St, float X, float Y, float Z, float R, int32 Pl, uint32 InSeed);
	/** Quale scenario sta sul lotto LX, LY (0 = nessuno): uno ogni quadrato di N lotti, mai due uguali vicini. */
	uint8 SceneAt(int32 LX, int32 LY, int32 N, uint32 S);
	void StampBuildingColumn(uint8* Col, const FBuilding& B, const FRuin& R, int32 X, int32 Y, uint32 Seed, bool bAlive, uint8 Accent);
}
