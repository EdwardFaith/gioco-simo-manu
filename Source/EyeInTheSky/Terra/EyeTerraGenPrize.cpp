// EYE IN THE SKY - (Claude di Simo) I LUOGHI DEGLI OBIETTIVI UNICI: sette costruzioni, una per pianeta di battaglia (PIANETI.md).
// Dove stanno: FGenerator::PrizeOf (EyeTerraGenPlaces.cpp). Come si prendono e che cosa danno: Terra/EyePrizes.cpp.
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraStamp.h"

namespace EyeTerra
{
	namespace
	{
		/** Fn(x, y) su ogni colonna del pezzo di mondo che cade nel quadrato di lato 2R attorno al centro (x, y dal centro). */
		template <typename F>
		void Columns(const FStamp& St, const FPlace& P, int32 R, F Fn)
		{
			for (int32 Y = FMath::Max(St.Y0, P.Center.Y - R); Y <= FMath::Min(St.Y0 + ChunkSize - 1, P.Center.Y + R); ++Y)
			for (int32 X = FMath::Max(St.X0, P.Center.X - R); X <= FMath::Min(St.X0 + ChunkSize - 1, P.Center.X + R); ++X) { Fn(X - P.Center.X, Y - P.Center.Y); }
		}
		/** Un cilindro (vuoto dentro se Wall > 0). */
		void Tube(FStamp& St, float CX, float CY, float R, int32 Z0, int32 Z1, uint8 T, float Wall = 0.f, uint8 Band = 0, int32 Every = 6)
		{
			for (int32 Y = FMath::Max(St.Y0, FMath::FloorToInt(CY - R)); Y <= FMath::Min(St.Y0 + ChunkSize - 1, FMath::CeilToInt(CY + R)); ++Y)
			for (int32 X = FMath::Max(St.X0, FMath::FloorToInt(CX - R)); X <= FMath::Min(St.X0 + ChunkSize - 1, FMath::CeilToInt(CX + R)); ++X)
			{
				const float D = FVector2f(X - CX, Y - CY).Size();
				if (D > R || (Wall > 0.f && D < R - Wall)) { continue; }
				for (int32 z = Z0; z <= Z1; ++z) { St.Put(X, Y, z, Band && (z - Z0) % Every == Every - 1 ? Band : T, true); }
			}
		}
		void Block(FStamp& St, int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T)
		{
			for (int32 y = FMath::Max(Y0, St.Y0); y <= FMath::Min(Y1, St.Y0 + ChunkSize - 1); ++y)
			for (int32 x = FMath::Max(X0, St.X0); x <= FMath::Min(X1, St.X0 + ChunkSize - 1); ++x)
			for (int32 z = Z0; z <= Z1; ++z) { St.Put(x, y, z, T, true); }
		}
		void Ball(FStamp& St, const FVector& C, float R, uint8 A, uint8 B, uint32 Seed)
		{
			St.Sphere(C, R, [A, B, Seed](const FVector& D, float) { return Hash01(Hash((int32)(D.X * 2.f), (int32)(D.Y * 2.f + D.Z * 9.f), Seed)) < 0.18f ? B : A; }, true);
		}

		// RUGGINE: il capannone enorme e spento, coi denti di sega, tre ciminiere e la catena di montaggio dentro
		void LostFactory(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
			Columns(St, P, 24, [&](int32 x, int32 y)
			{
				if (FMath::Abs(y) > 18) { return; }
				const bool bWall = FMath::Abs(x) == 24 || FMath::Abs(y) == 18;
				const bool bGate = (FMath::Abs(x) == 24 && FMath::Abs(y) <= 5) || (FMath::Abs(y) == 18 && FMath::Abs(x) <= 5);
				const int32 Roof = 15 + Mod(x + 24, 12) / 2;
				const uint32 H = Hash(x, y, P.Seed);
				if (bWall)
				{
					for (int32 z = 0; z < Roof; ++z)
					{
						if (bGate && z < 9) { continue; }
						const bool bWin = z >= 9 && z <= 12 && Mod(x + y, 6) < 4 && !bGate;
						St.Put(CX + x, CY + y, G + z, bGate && z == 9 ? Hazard : (bWin ? (Hash01(H + z) < 0.3f ? (uint8)Air : (uint8)GlassDark) : (z < 3 ? FactoryBrick : (Hash01(H + z) < 0.35f ? RustMetal : Cladding))), true);
					}
				}
				// il tetto, coi buchi
				if (Hash01(Hash(FloorDiv(x, 5), FloorDiv(y, 5), P.Seed + 3u)) > 0.16f) { St.Put(CX + x, CY + y, G + Roof, Mod(x + 24, 12) == 11 ? GlassDark : RustMetal, true); }
				if (bWall) { return; }
				St.Put(CX + x, CY + y, G - 1, FMath::Abs(y) == 8 ? Hazard : Concrete, true);
				// i due nastri con le armi da finire
				if (FMath::Abs(FMath::Abs(y) - 11) <= 1 && FMath::Abs(x) <= 17)
				{
					St.Put(CX + x, CY + y, G, Steel, true);
					if (Mod(x, 6) == 0 && FMath::Abs(y) == 11) { St.Put(CX + x, CY + y, G + 1, Mod(x, 12) == 0 ? CrateMil : Electronics, true); }
				}
			});
			for (int32 k = -1; k <= 1; ++k)
			{
				const float Tx = CX + (k == 0 ? -39.f : k * 35.f), Ty = CY + (k == 0 ? 0.f : 13.f);
				Tube(St, Tx, Ty, 4.6f, G, G + 5, FactoryBrick);
				Tube(St, Tx, Ty, 3.6f, G + 6, G + 46 - FMath::Abs(k) * 9, FactoryBrick, 1.4f, RustMetal, 9);
				St.Line(FVector(Tx, Ty, G + 11), FVector(CX + (k == 1 ? 24 : -24), Ty, G + 11), 1.2f, Pipe);
			}
			// la pressa al centro
			Tube(St, CX, CY, 5.f, G, G + 1, Hazard);
			Tube(St, CX, CY, 3.6f, G + 2, G + 5, Steel, 0.f, NeonRed, 3);
		}

		// GRAN BANDA: tre torri con la sfera del gas in cima, i tubi e il serbatoio in mezzo
		void GasTowers(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground;
			const FVector C(P.Center.X, P.Center.Y, G);
			Tube(St, C.X, C.Y, 9.f, G, G + 9, Hull, 0.f, NeonGreen, 5);
			Ball(St, C + FVector(0, 0, 11), 9.f, Hull, Steel, P.Seed);
			for (int32 k = 0; k < 3; ++k)
			{
				const FIntPoint N = PrizeNode(k);
				const FVector T = C + FVector(N.X, N.Y, 0) * 1.3f;
				const int32 H = 44 + k * 8;
				for (int32 a = 0; a < 4; ++a)
				{
					const float An = a * PI / 2.f + PI / 4.f;
					const FVector Leg(FMath::Cos(An), FMath::Sin(An), 0);
					St.Line(T + Leg * 6.f, T + Leg * 3.f + FVector(0, 0, H), 0.9f, Steel, true);
				}
				for (int32 z = 8; z < H; z += 9) { Tube(St, T.X, T.Y, 6.4f - 2.6f * z / H, G + z, G + z, z % 2 ? Hazard : Steel, 1.3f); }
				Tube(St, T.X, T.Y, 1.6f, G, G + H, Pipe, 0.f, NeonGreen, 8);
				Ball(St, T + FVector(0, 0, H + 7), 8.5f, Hull, NeonGreen, P.Seed + k);
				Tube(St, T.X, T.Y, 9.3f, G + H + 7, G + H + 7, Hazard, 1.2f);
				St.Line(T + FVector(0, 0, 14), C + FVector(0, 0, 12), 1.1f, Pipe);
			}
		}

		// GELO: la miniera dei cristalli, lame di luce alte come palazzi e i ponteggi degli scavi
		void CrystalMine(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground;
			const FVector C(P.Center.X, P.Center.Y, G - 2);
			FRng Rn(P.Seed);
			for (int32 i = 0; i < 26; ++i)
			{
				const float A = Rn.R(0.f, 2.f * PI), D = i < 9 ? Rn.R(0.f, 8.f) : Rn.R(14.f, 47.f);
				const float L = i < 9 ? Rn.R(26.f, 56.f) : Rn.R(7.f, 22.f), W = i < 9 ? Rn.R(2.2f, 3.8f) : Rn.R(1.f, 2.2f), Lean = i < 9 ? Rn.R(0.05f, 0.5f) : Rn.R(0.f, 0.7f);
				const FVector O(FMath::Cos(A), FMath::Sin(A), 0);
				bool bFree = true;
				for (int32 k = 0; k < 3; ++k) { const FIntPoint N = PrizeNode(k); bFree &= i < 9 || FVector2D::Distance(FVector2D(O * D), FVector2D(N.X, N.Y)) > 10.f; }
				if (!bFree) { continue; }
				const FVector B = C + O * D, E = B + (O * Lean + FVector(0, 0, 1)).GetSafeNormal() * L;
				const int32 Steps = FMath::CeilToInt(L);
				for (int32 s = 0; s <= Steps; ++s)
				{
					const float u = s / (float)Steps, R = W * (u < 0.75f ? 1.f : FMath::Max(0.3f, (1.f - u) * 4.f));
					St.Sphere(FMath::Lerp(B, E, u), FMath::Max(0.8f, R), [i, s](const FVector& Dv, float) { return (uint8)((i + s / 7) % 4 == 0 ? NeonCyan : (Dv.X > 0.f ? Crystal : Ice)); }, true);
				}
			}
			for (int32 k = 0; k < 3; ++k)
			{
				const FIntPoint N = PrizeNode(k);
				const int32 X = P.Center.X + N.X * 13 / 10, Y = P.Center.Y + N.Y * 13 / 10;
				for (int32 c = 0; c < 4; ++c) { Block(St, X + (c & 1 ? 4 : -4), Y + (c & 2 ? 4 : -4), G, X + (c & 1 ? 4 : -4), Y + (c & 2 ? 4 : -4), G + 13, Steel); }
				Block(St, X - 5, Y - 5, G + 14, X + 5, Y + 5, G + 14, Plank);
				Block(St, X - 1, Y - 1, G + 15, X + 1, Y + 1, G + 16, CrateMil);
				St.Line(FVector(X, Y, G + 15), C + FVector(0, 0, 24), 0.5f, Cable);
			}
		}

		// VELO: il porto dei rifornimenti, la piazzola in mezzo, le gru e le pile di container
		void SupplyPort(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
			Columns(St, P, 16, [&](int32 x, int32 y)
			{
				const float D = FVector2f(x, y).Size();
				if (D > 15.5f) { return; }
				St.Put(CX + x, CY + y, G, D > 14.f ? Hazard : (D > 9.f && D < 10.4f ? NeonGreen : (FMath::Abs(x) < 2 || FMath::Abs(y) < 2 ? TileWhite : ConcreteDark)), true);
			});
			static const uint8 Cols[5] = { GoodsRed, GoodsYellow, GoodsBlue, RustMetal, Hull };
			for (int32 i = 0; i < 18; ++i)
			{
				const float A = (i + 0.5f) * 2.f * PI / 18.f;
				const FVector2f O(FMath::Cos(A) * 44.f, FMath::Sin(A) * 44.f);
				bool bFree = true;
				for (int32 k = 0; k < 3; ++k) { const FIntPoint N = PrizeNode(k); bFree &= FVector2f(O.X - N.X, O.Y - N.Y).Size() > 13.f; }
				if (!bFree) { continue; }
				const uint32 H = Hash(i, 3, P.Seed);
				const bool bLong = (H & 1) != 0;
				const int32 Wx = bLong ? 6 : 3, Wy = bLong ? 3 : 6, N = 1 + (H >> 3) % 4;
				for (int32 s = 0; s < N; ++s)
				{
					const int32 X = CX + (int32)O.X, Y = CY + (int32)O.Y, Z = G + s * 6;
					Block(St, X - Wx, Y - Wy, Z, X + Wx, Y + Wy, Z + 5, Cols[(H >> (5 + s * 2)) % 5]);
					Block(St, X - Wx, Y - Wy, Z + 5, X + Wx, Y + Wy, Z + 5, Steel);
				}
			}
			for (int32 k = -1; k <= 1; k += 2)
			{
				const FVector B(CX + k * 24, CY - k * 6, G);
				St.Line(B, B + FVector(0, 0, 36), 1.5f, GoodsYellow, true);
				St.Line(B + FVector(k * 12, 0, 34), B + FVector(-k * 27, 0, 34), 1.2f, GoodsYellow, true);
				St.Line(B + FVector(0, 0, 42), B + FVector(-k * 26, 0, 35), 0.5f, Cable);
				St.Line(B + FVector(0, 0, 36), B + FVector(0, 0, 42), 0.8f, GoodsYellow);
				St.Line(B + FVector(-k * 20, 0, 33), B + FVector(-k * 20, 0, 17), 0.5f, Cable);
				Block(St, CX + k * 4 - 4, (int32)B.Y - 2, G + 12, CX + k * 4 + 4, (int32)B.Y + 2, G + 16, GoodsRed);
			}
		}

		// BRACE: il vulcano aperto; tre spacchi portano al cuore che batte dentro
		void VolcanoHeart(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
			Columns(St, P, 28, [&](int32 x, int32 y)
			{
				const float D = FVector2f(x, y).Size(), A = FMath::Atan2((float)y, (float)x);
				if (D > 27.5f) { return; }
				const uint32 Hh = Hash(x, y, P.Seed);
				if (D < 12.f)
				{
					St.Put(CX + x, CY + y, G - 1, D > 10.5f ? Scorched : (Hash01(Hh) < 0.7f ? Ember : Scorched), true);
					return;
				}
				// gli spacchi verso i tre comandi
				for (int32 k = 0; k < 3; ++k)
				{
					const FIntPoint N = PrizeNode(k);
					if (FMath::Abs(FMath::FindDeltaAngleRadians(A, FMath::Atan2((float)N.Y, (float)N.X))) * D < 4.5f) { St.Put(CX + x, CY + y, G - 1, Hash01(Hh) < 0.3f ? Ember : Scorched, true); return; }
				}
				const float Rough = FMath::PerlinNoise2D(FVector2D((P.Center.X + x) / 5.f, (P.Center.Y + y) / 5.f)) * 5.f;
				const int32 H = FMath::RoundToInt(46.f * FMath::Pow(1.f - (D - 12.f) / 16.f, 0.8f) + Rough);
				for (int32 z = 0; z < H; ++z)
				{
					const bool bVein = FMath::Abs(FMath::PerlinNoise3D(FVector((P.Center.X + x) / 9.f, (P.Center.Y + y) / 9.f, z / 11.f))) < 0.035f;
					St.Put(CX + x, CY + y, G + z, bVein ? Ember : (Hash01(Hh + z) < 0.25f ? Scorched : DarkRock), true);
				}
			});
			// il cuore: una sfera di brace nella pietra, appesa a tre catene
			St.Sphere(FVector(CX, CY, G + 17), 6.5f, [](const FVector& D, float L) { return (uint8)(L < 5.2f || FMath::Abs(FMath::PerlinNoise3D(D / 3.3f)) < 0.12f ? Ember : DarkRock); }, true);
			for (int32 k = 0; k < 3; ++k)
			{
				const FIntPoint N = PrizeNode(k);
				const float A = FMath::Atan2((float)N.Y, (float)N.X) + PI / 3.f;
				St.Line(FVector(CX + FMath::Cos(A) * 13.f, CY + FMath::Sin(A) * 13.f, G + 32), FVector(CX + FMath::Cos(A) * 4.f, CY + FMath::Sin(A) * 4.f, G + 20), 0.8f, Steel);
			}
		}

		// SELVA: la piramide a gradoni col muschio, le scale sui quattro lati e l'Occhio in cima
		void EyeTemple(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
			Columns(St, P, 24, [&](int32 x, int32 y)
			{
				const int32 M = FMath::Max(FMath::Abs(x), FMath::Abs(y));
				const uint32 Hh = Hash(x, y, P.Seed);
				int32 H = M > 23 ? 0 : FMath::Min(7, (23 - M) / 2) * 4;
				// la scala: un blocco alla volta
				const int32 Side = FMath::Min(FMath::Abs(x), FMath::Abs(y));
				const bool bStair = Side <= 3 && M > 8;
				if (bStair) { H = FMath::Min(28, FMath::Max(H, (24 - M) * 2 - 1)); }
				for (int32 z = 0; z < H; ++z)
				{
					const bool bEdge = z % 4 == 3;
					St.Put(CX + x, CY + y, G + z, z == H - 1 && Hash01(Hh) < 0.45f && !bStair ? Moss : (bEdge && !bStair ? MarbleGold : (Hash01(Hh + z) < 0.3f ? MarbleOld : Rock)), true);
				}
			});
			// l'Occhio, sopra quattro colonne
			for (int32 c = 0; c < 4; ++c) { Block(St, CX + (c & 1 ? 6 : -7), CY + (c & 2 ? 6 : -7), G + 28, CX + (c & 1 ? 7 : -6), CY + (c & 2 ? 7 : -6), G + 38, MarbleGold); }
			St.Sphere(FVector(CX + 0.5f, CY + 0.5f, G + 45), 8.6f, [](const FVector& D, float L)
			{
				const float A = FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) / FMath::Max(L, 0.1f);   // guarda dai quattro lati
				return (uint8)(A > 0.975f ? Pupil : (A > 0.88f ? IrisGold : EyeWhite));
			}, true);
			for (int32 k = 0; k < 8; ++k)
			{
				const float A = (k + 0.5f) * PI / 4.f;
				const int32 X = CX + (int32)(FMath::Cos(A) * 46.f), Y = CY + (int32)(FMath::Sin(A) * 46.f), H = 7 + (int32)(Hash(k, 9, P.Seed) % 9u);
				Block(St, X - 1, Y - 1, G, X + 1, Y + 1, G + H, k % 2 ? MarbleOld : Rock);
				St.Put(X, Y, G + H + 1, IrisGold, true);
			}
		}

		// ABISSO: qualcosa di enorme dorme: l'occhio chiuso che esce dalla piattaforma e i tentacoli piegati attorno
		void TheSleeper(FStamp& St, const FPlace& P)
		{
			const int32 G = P.Ground;
			const FVector C(P.Center.X, P.Center.Y, G);
			St.Sphere(C + FVector(0, 0, -3), 17.f, [](const FVector& D, float L)
			{
				const float Lid = FMath::Abs(D.Z - 9.f - FMath::Abs(D.Y) * -0.15f);
				if (Lid < 1.2f && D.Z > 0.f) { return (uint8)JellyGlow; }   // la fessura della palpebra
				return (uint8)(FMath::PerlinNoise3D(D / 4.f) > -0.1f ? FleshDark : DarkRock);
			}, true);
			for (int32 k = 0; k < 9; ++k)
			{
				const float A = (k + 0.5f) * 2.f * PI / 9.f, Bend = Hash01(Hash(k, 1, P.Seed)) * 0.9f - 0.45f, Tall = 26.f + 22.f * Hash01(Hash(k, 2, P.Seed));
				for (int32 s = 0; s <= 60; ++s)
				{
					const float u = s / 60.f, An = A + Bend * u * u, R = 24.f + 19.f * FMath::Sin(u * PI * 0.62f) - 25.f * u * u * u;
					const float W = FMath::Lerp(3.4f, 0.9f, u);
					const FVector At = C + FVector(FMath::Cos(An) * R, FMath::Sin(An) * R, Tall * FMath::Sin(u * PI * 0.72f) - 1.f);
					St.Sphere(At, W, [s, W](const FVector& D, float) { return (uint8)(s % 10 == 0 && D.Z < -W * 0.3f ? JellyGlow : (s % 5 ? FleshDark : Vein)); }, true);
				}
			}
		}
	}

	void StampPrize(FStamp& St, const FPlace& P)
	{
		static const uint8 FloorA[7] = { Concrete, ConcreteDark, Ice, Concrete, Scorched, MarbleOld, DarkRock };
		static const uint8 FloorB[7] = { ConcreteDark, Hull, AshSnow, Tile, DarkRock, Moss, FleshDark };
		static const uint8 Stand[7] = { Steel, Hull, Steel, Steel, Steel, MarbleGold, Bone };
		static const uint8 Glow[7] = { NeonRed, NeonGreen, NeonCyan, NeonGreen, Ember, IrisGold, JellyGlow };
		const int32 I = P.BaseIndex;
		if (I > 6) { return; }
		const int32 R = P.Radius;
		Columns(St, P, R, [&](int32 x, int32 y)
		{
			const float D = FVector2f(x, y).Size();
			if (D > R) { return; }
			const int32 X = P.Center.X + x, Y = P.Center.Y + y;
			const uint32 H = Hash(X, Y, P.Seed);
			for (int32 z = P.Ground; z < WorldHeight - 2; ++z) { if (St.Get(X, Y, z)) { St.Put(X, Y, z, 0, true); } }
			St.Put(X, Y, P.Ground - 1, D > R - 1.5f ? Stand[I] : (Hash01(H) < 0.3f ? FloorB[I] : FloorA[I]), true);
			St.Put(X, Y, P.Ground - 2, FloorB[I], true);
		});
		switch (I)
		{
		case 0: LostFactory(St, P); break;
		case 1: GasTowers(St, P); break;
		case 2: CrystalMine(St, P); break;
		case 3: SupplyPort(St, P); break;
		case 4: VolcanoHeart(St, P); break;
		case 5: EyeTemple(St, P); break;
		default: TheSleeper(St, P); break;
		}
		// i tre comandi: lo spazio attorno libero, la pedana e il piedistallo
		for (int32 k = 0; k < 3; ++k)
		{
			const FIntPoint N = P.Center + PrizeNode(k);
			Tube(St, N.X, N.Y, 6.5f, P.Ground, P.Ground + 7, Air);
			Tube(St, N.X, N.Y, 6.5f, P.Ground - 1, P.Ground - 1, Stand[I]);
			Tube(St, N.X, N.Y, 6.5f, P.Ground - 1, P.Ground - 1, Glow[I], 1.1f);
			Tube(St, N.X, N.Y, 1.5f, P.Ground, P.Ground + 1, Stand[I]);
			St.Put(N.X, N.Y, P.Ground + 2, Glow[I], true);
		}
	}
}
