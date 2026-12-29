// EYE IN THE SKY - (Claude di Manu) IL PROGETTO DELLE CASERME: muri, sale, scale, tetti e mobili (vedi EyeBarracksPlan.h).
//
// Lo scheletro e' uno per tutte (cosi' chi le conosce ci si muove a occhi chiusi, e i soldati sanno dove passare):
//   PIANO TERRA  il portone, la sala alta due piani con lo scalone in fondo; a sinistra l'armeria e la sala comando, a destra
//                la mensa e l'infermeria; sotto il ballatoio il magazzino e la porta di dietro;
//   PRIMO PIANO  il ballatoio che gira attorno alla sala, due camerate, l'ufficio del comandante, la sala della fazione;
//   (PALAZZO: un piano in piu' con la sala del trono)   TETTO  la scala di dietro ci porta: parapetti, torri, il segno della fazione.
// Lo stile cambia i materiali, la facciata, le finestre, gli angoli e il tetto.
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeBuildSite.h"
#include "Terra/EyeFactionHalls.h"

#include <atomic>

#include "Misc/ScopeRWLock.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraStamp.h"

using namespace EyeTerra;

namespace EyeBase
{
	namespace
	{
		struct FPal { uint8 Wall, Accent, Trim, Slab, Hall, Carpet, Room, Inner, Glass, Frame, Light, Column, Rail, Stair, Yard; };
		const FPal GPal[4] = {
			{ ConcreteDark, Steel, NeonRed, Concrete, Tile, EyeTerra::Carpet, Concrete, Brick, WindowLit, Steel, Lamp, Steel, Rail, ConcreteDark, Concrete },
			{ Marble, MarbleGold, HaloGold, MarbleOld, TileWhite, EyeTerra::Carpet, Tile, Wallpaper, WindowLit, Gold, Lamp, Marble, Gold, Marble, MarbleOld },
			{ BoneWall, BoneRib, EggGlow, Chitin, ConcreteDark, WebDense, ConcreteDark, BoneWall, EggGlow, BoneRib, EggGlow, BoneRib, Bone, BoneRib, ConcreteDark },
			{ ScrapWall, RustMetal, Hazard, Plank, Plank, Cloth, Plank, ScrapWall, GlassDark, RustMetal, Lamp, EyeTerra::Rail, Rebar, Plank, Rubble },
		};

		const TCHAR* const GPropNames[NumProps] = { TEXT("Branda"), TEXT("Armadio"), TEXT("Tavolo"), TEXT("Rastrelliera"), TEXT("Scaffale"), TEXT("Mappa"),
			TEXT("Console"), TEXT("Scrivania"), TEXT("Trono"), TEXT("Lettino"), TEXT("Medicine"), TEXT("Cucina"), TEXT("Barile"), TEXT("Casse"),
			TEXT("Stendardo"), TEXT("Lampadario"), TEXT("Lampada"), TEXT("Idolo"), TEXT("Divano"),
			TEXT("Uova"), TEXT("Regina"), TEXT("Bozzolo"), TEXT("Nido"), TEXT("Altare"), TEXT("Banco"), TEXT("Candeliere"), TEXT("Fonte"), TEXT("Turibolo"),
			TEXT("BancoLavoro"), TEXT("Culla"), TEXT("Braccio"), TEXT("Motore"), TEXT("Ricarica"), TEXT("Giaciglio") };
		const FVector3f GPropSizes[NumProps] = { { 2.1f, 1.05f, 3.6f }, { 0.6f, 1.0f, 3.8f }, { 1.7f, 2.4f, 1.7f }, { 0.5f, 1.5f, 3.4f }, { 0.5f, 1.6f, 4.2f }, { 1.9f, 2.5f, 2.2f },
			{ 0.8f, 1.5f, 3.2f }, { 1.0f, 2.0f, 1.8f }, { 0.9f, 0.9f, 4.0f }, { 2.1f, 0.9f, 1.8f }, { 0.5f, 1.1f, 3.8f }, { 0.8f, 2.4f, 3.6f }, { 0.6f, 0.6f, 1.9f }, { 1.2f, 1.2f, 2.4f },
			{ 0.2f, 1.0f, 5.f }, { 2.2f, 2.2f, 2.6f }, { 0.4f, 0.4f, 3.8f }, { 1.4f, 1.4f, 5.5f }, { 0.9f, 1.9f, 1.8f },
			{ 1.45f, 1.45f, 2.2f }, { 1.75f, 1.75f, 4.2f }, { 0.6f, 0.6f, 5.2f }, { 2.1f, 1.5f, 1.8f }, { 1.3f, 2.7f, 4.9f }, { 0.95f, 2.2f, 2.1f }, { 0.7f, 0.7f, 4.3f }, { 0.95f, 0.95f, 2.f }, { 0.45f, 0.45f, 4.4f },
			{ 0.9f, 2.f, 3.7f }, { 1.3f, 1.4f, 4.8f }, { 1.3f, 0.9f, 4.3f }, { 1.2f, 0.75f, 4.1f }, { 0.96f, 1.1f, 4.6f },
			{ 0.95f, 1.1f, 4.5f } };

		/** Le misure dello scheletro. */
		struct FDim
		{
			int32 H = 19;        // mezza larghezza dei muri
			int32 Hw = 8;        // mezza larghezza della sala
			int32 G = 4;         // quanto e' largo il ballatoio
			int32 Sw = 3;        // mezza larghezza dello scalone
			int32 Land = -13;    // il bordo del ballatoio in cima allo scalone
			int32 Xf = 16;       // il muro col portone (la facciata e' arretrata: il portico)
			int32 Xm = -1;       // il muro fra la stanza davanti e quella dietro
			int32 Floors = 2;
			int32 Roof = 15;     // la quota del solaio del tetto
			bool bTall = false;  // il portico e' alto due piani (colonne)
			float Round = 0.f;   // quanto sono tondi gli angoli
		};

		struct FBuilder
		{
			FPlan& P;
			FDim D;
			int32 Style;
			FPal C;
			uint32 Seed;
			struct FTaken { FBox2f B; int32 Z0, Z1; };
			TArray<FTaken> Taken;

			FBuilder(FPlan& InP, const FDim& InD, int32 InStyle) : P(InP), D(InD), Style(InStyle), C(GPal[InStyle]), Seed(977u + InStyle * 131u) {}

			void Set(int32 X, int32 Y, int32 Z, uint8 T) { if (P.In(X, Y, Z)) { P.Cells[P.Id(X, Y, Z)] = T; } }
			void Put(int32 X, int32 Y, int32 Z, uint8 T) { if (P.In(X, Y, Z) && P.Cells[P.Id(X, Y, Z)] == 0) { P.Cells[P.Id(X, Y, Z)] = T; } }
			uint8 Get(int32 X, int32 Y, int32 Z) const { return P.Get(X, Y, Z); }
			void Pad(int32 X, int32 Y, uint8 T) { if (P.In(X, Y, 0)) { P.Pad[(X + P.Box) + (Y + P.Box) * P.W()] = T; } }
			void Box(int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T)
			{
				for (int32 z = FMath::Min(Z0, Z1); z <= FMath::Max(Z0, Z1); ++z)
				for (int32 y = FMath::Min(Y0, Y1); y <= FMath::Max(Y0, Y1); ++y)
				for (int32 x = FMath::Min(X0, X1); x <= FMath::Max(X0, X1); ++x) { Set(x, y, z, T); }
			}
			void PadBox(int32 X0, int32 Y0, int32 X1, int32 Y1, uint8 T) { for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x) { Pad(x, y, T); } }
			/** Un cilindro in piedi (tondo): centro, raggio, da z0 a z1; Rin > 0: vuoto dentro (l'aria non si scrive). */
			void Cyl(float Cx, float Cy, float R, int32 Z0, int32 Z1, uint8 T, float Rin = 0.f)
			{
				const int32 Ri = FMath::CeilToInt(R) + 1;
				for (int32 y = FMath::FloorToInt(Cy) - Ri; y <= FMath::FloorToInt(Cy) + Ri; ++y)
				for (int32 x = FMath::FloorToInt(Cx) - Ri; x <= FMath::FloorToInt(Cx) + Ri; ++x)
				{
					const float L = FMath::Sqrt(FMath::Square(x + 0.5f - Cx) + FMath::Square(y + 0.5f - Cy));
					if (L > R || L < Rin) { continue; }
					for (int32 z = Z0; z <= Z1; ++z) { Set(x, y, z, T); }
				}
			}
			template <typename F> void Ball(const FVector3f& O, float R, F Fn)
			{
				const int32 Ri = FMath::CeilToInt(R) + 1;
				for (int32 z = FMath::FloorToInt(O.Z) - Ri; z <= FMath::FloorToInt(O.Z) + Ri; ++z)
				for (int32 y = FMath::FloorToInt(O.Y) - Ri; y <= FMath::FloorToInt(O.Y) + Ri; ++y)
				for (int32 x = FMath::FloorToInt(O.X) - Ri; x <= FMath::FloorToInt(O.X) + Ri; ++x)
				{
					const FVector3f V(x + 0.5f - O.X, y + 0.5f - O.Y, z + 0.5f - O.Z);
					const float L = V.Size();
					if (L > R) { continue; }
					if (const uint8 T = Fn(V, L)) { Set(x, y, z, T); }
				}
			}
			void Line(const FVector3f& A, const FVector3f& B, float R0, float R1, uint8 T)
			{
				const int32 N = FMath::Max(1, FMath::CeilToInt(FVector3f::Dist(A, B) * 2.f));
				for (int32 i = 0; i <= N; ++i)
				{
					const float K = i / (float)N, R = FMath::Lerp(R0, R1, K);
					const FVector3f O = FMath::Lerp(A, B, K);
					if (R < 0.8f) { Set(FMath::FloorToInt(O.X), FMath::FloorToInt(O.Y), FMath::FloorToInt(O.Z), T); }
					else { Ball(O, R, [T](const FVector3f&, float) { return T; }); }
				}
			}
			/** Un anello sdraiato (tondo). */
			void Ring(const FVector3f& O, float R, float Thick, uint8 T)
			{
				const int32 Ri = FMath::CeilToInt(R + Thick) + 1;
				for (int32 z = FMath::FloorToInt(O.Z - Thick) - 1; z <= FMath::CeilToInt(O.Z + Thick); ++z)
				for (int32 y = FMath::FloorToInt(O.Y) - Ri; y <= FMath::FloorToInt(O.Y) + Ri; ++y)
				for (int32 x = FMath::FloorToInt(O.X) - Ri; x <= FMath::FloorToInt(O.X) + Ri; ++x)
				{
					const float L = FMath::Sqrt(FMath::Square(x + 0.5f - O.X) + FMath::Square(y + 0.5f - O.Y)) - R;
					if (FMath::Sqrt(L * L + FMath::Square(z + 0.5f - O.Z)) <= Thick) { Set(x, y, z, T); }
				}
			}
			float Rnd(int32 A, int32 B, int32 K = 0) const { return Hash01(Hash(A * 7 + K * 911, B * 13 - K * 57, Seed)); }

			/** Quanto dentro il muro di fuori sta la cella (0 sul filo esterno, cresce verso l'interno; sotto 0 fuori). Angoli tondi. */
			float Inside(int32 X, int32 Y) const
			{
				const float Ax = FMath::Abs(X + 0.5f), Ay = FMath::Abs(Y + 0.5f), R = D.Round;
				const float Qx = Ax - (D.H - R), Qy = Ay - (D.H - R);
				if (R > 0.f && Qx > 0.f && Qy > 0.f) { return R - FMath::Sqrt(Qx * Qx + Qy * Qy); }
				return D.H - FMath::Max(Ax, Ay);
			}

			// ------------------------------------------------------------------
			// Il muro di fuori: che blocco ci va (u: la posizione lungo il muro)
			// ------------------------------------------------------------------
			uint8 WallBlock(int32 U, int32 Z) const
			{
				const int32 Zf = Z % 8;
				switch (Style)
				{
				case 0:
					if (Z == 0) { return Steel; }
					if (Zf == 7) { return Steel; }
					return ConcreteDark;
				case 1:
					if (Z == 0 || Zf == 7) { return MarbleGold; }
					return Marble;
				case 2:
				{
					const int32 K = ((U % 6) + 6) % 6;
					if (K == 0) { return BoneRib; }
					if (Z <= 1) { return BoneRib; }
					return Zf >= 5 && Zf <= 6 ? Chitin : ((K == 1 || K == 5) ? BoneWall : (Rnd(U, Z) < 0.3f ? Chitin : BoneWall));
				}
				default:
				{
					// lamiere raccattate: riquadri di materiali diversi, saldati storti
					const int32 Pu = FMath::DivideAndRoundDown(U + (Z / 4) * 2, 4), Pz = Z / 3;
					const float R = Rnd(Pu, Pz, 3);
					if (Zf == 7) { return EyeTerra::Rail; }
					return R < 0.34f ? ScrapWall : (R < 0.6f ? RustMetal : (R < 0.78f ? Plank : (R < 0.9f ? Cladding : ConcreteDark)));
				}
				}
			}

			/** Una finestra nel muro (bAlongX: il muro corre lungo x). */
			void Window(bool bAlongX, int32 Fixed, int32 U, int32 Z0)
			{
				auto W = [&](int32 Du, int32 Dz, uint8 T) { bAlongX ? Set(U + Du, Fixed, Z0 + Dz, T) : Set(Fixed, U + Du, Z0 + Dz, T); };
				switch (Style)
				{
				case 0:   // feritoie
					for (int32 dz = 1; dz <= 5; ++dz) { W(-1, dz, dz == 1 || dz == 5 ? Steel : WindowLit); W(0, dz, dz == 1 || dz == 5 ? Steel : WindowLit); W(-2, dz, Steel); W(1, dz, Steel); }
					break;
				case 1:   // arco
					for (int32 dz = 1; dz <= 4; ++dz) { for (int32 du = -1; du <= 1; ++du) { W(du, dz, WindowLit); } W(-2, dz, MarbleGold); W(2, dz, MarbleGold); }
					W(0, 5, WindowLit); W(-1, 5, MarbleGold); W(1, 5, MarbleGold); W(0, 6, HaloGold);
					for (int32 du = -2; du <= 2; ++du) { W(du, 0 + (Z0 == 0 ? 1 : 0), MarbleGold); }
					break;
				case 2:   // oblo' tondo di uova che brillano
					for (int32 du = -2; du <= 2; ++du) for (int32 dz = 1; dz <= 5; ++dz)
					{
						const float L = FMath::Sqrt((float)(du * du + (dz - 3) * (dz - 3)));
						if (L <= 1.5f) { W(du, dz, EggGlow); }
						else if (L <= 2.5f) { W(du, dz, BoneRib); }
					}
					break;
				default:
					for (int32 du = -1; du <= 1; ++du) for (int32 dz = 2; dz <= 4; ++dz) { W(du, dz, Rnd(U + du, Z0 + dz, 9) < 0.35f ? WindowLit : GlassDark); }
					W(0, 5, Plank); W(-1, 1, RustMetal); W(0, 1, RustMetal); W(1, 1, RustMetal);
					if (Rnd(U, Z0, 11) < 0.5f) { W(-1, 3, Plank); W(0, 4, Plank); }   // assi inchiodate
					break;
				}
			}

			/** Un'apertura nel muro (porta): vuota, con la cornice. */
			void Door(bool bAlongX, int32 Fixed, int32 U0, int32 U1, int32 Z0, int32 High)
			{
				for (int32 u = U0 - 1; u <= U1 + 1; ++u)
				for (int32 z = 0; z <= High; ++z)
				{
					const bool bFrame = u < U0 || u > U1 || z == High;
					const uint8 T = bFrame ? C.Accent : 0;
					bAlongX ? Set(u, Fixed, Z0 + z, T) : Set(Fixed, u, Z0 + z, T);
				}
				// davanti alle porte niente mobili
				const float A = U0 - 0.5f, B = U1 + 1.5f;
				const FBox2f K = bAlongX ? FBox2f(FVector2f(A, Fixed - 3.f), FVector2f(B, Fixed + 4.f)) : FBox2f(FVector2f(Fixed - 3.f, A), FVector2f(Fixed + 4.f, B));
				Taken.Add({ K, Z0, Z0 + High });
			}

			// ------------------------------------------------------------------
			// Lo scheletro
			// ------------------------------------------------------------------
			void Skeleton()
			{
				const int32 H = D.H, Hw = D.Hw, Xb = -H + 1;
				// il pavimento
				for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
				{
					const float In = Inside(x, y);
					uint8 T = C.Yard;
					if (In >= 0.f) { T = FMath::Abs(y + 0.5f) < Hw ? C.Hall : C.Room; }
					if (In >= 0.f && Style == 1) { T = FMath::Abs(y + 0.5f) < Hw ? (((x + y) & 3) < 2 ? TileWhite : Marble) : Tile; }
					if (In >= 0.f && Style == 2 && Rnd(x, y, 22) < 0.12f) { T = Moss; }
					Pad(x, y, T);
				}
				// la passatoia dal portone allo scalone, e il tondo in mezzo alla sala
				PadBox(D.Land + 8, -2, P.Box - 1, 1, C.Carpet);
				const float Mx = (D.Land + 8 + D.Xf) * 0.5f;
				for (int32 y = -6; y < 6; ++y) for (int32 x = FMath::FloorToInt(Mx) - 6; x <= FMath::FloorToInt(Mx) + 6; ++x)
				{
					const float L = FMath::Sqrt(FMath::Square(x + 0.5f - Mx) + FMath::Square(y + 0.5f));
					if (L < 5.f) { Pad(x, y, L > 4.f ? C.Accent : (L < 1.6f ? C.Accent : C.Carpet)); }
				}
				for (int32 f = 0; f < D.Floors; ++f)
				{
					const int32 Z0 = f * 8;
					for (int32 y = -H; y < H; ++y) for (int32 x = -H; x < H; ++x)
					{
						const float In = Inside(x, y);
						if (In < 0.f) { continue; }
						const bool bOut = In < 1.f;
						const int32 U = FMath::Abs(x + 0.5f) > FMath::Abs(y + 0.5f) ? y : x;
						if (bOut) { for (int32 z = 0; z < 7; ++z) { Set(x, y, Z0 + z, WallBlock(U, Z0 + z)); } }
						Set(x, y, Z0 + 7, bOut ? WallBlock(U, Z0 + 7) : (FMath::Abs(y + 0.5f) < Hw ? C.Slab : (f == D.Floors - 1 ? C.Slab : C.Room)));
					}
					// i muri della sala e quelli in mezzo alle ali
					for (int32 x = Xb; x < H - 1; ++x) for (int32 z = 0; z < 7; ++z)
					{
						const uint8 T = z == 0 ? C.Accent : C.Inner;
						if (Inside(x, -Hw - 1) >= 1.f) { Set(x, -Hw - 1, Z0 + z, T); }
						if (Inside(x, Hw) >= 1.f) { Set(x, Hw, Z0 + z, T); }
					}
					for (int32 y = -H + 1; y < H - 1; ++y)
					{
						if (y >= -Hw - 1 && y <= Hw) { continue; }
						for (int32 z = 0; z < 7; ++z) { Set(D.Xm, y, Z0 + z, z == 0 ? C.Accent : C.Inner); }
					}
				}
				// il portico: la facciata della sala arretrata
				const int32 PorchZ = D.bTall ? 14 : 6;
				Box(D.Xf + 1, -Hw, 0, H - 1, Hw - 1, PorchZ, 0);
				for (int32 y = -Hw; y < Hw; ++y) for (int32 z = 0; z <= PorchZ; ++z) { Set(D.Xf, y, z, WallBlock(y, z)); }
				// (il solaio sopra il portico basso c'e' gia')

				// i vuoti: la sala alta due piani
				Box(D.Land + 1, -Hw + D.G, 7, D.Xf - 5, Hw - 1 - D.G, 7, 0);
				if (D.bTall) { Box(D.Xf + 1, -Hw, 7, H - 1, Hw - 1, 7, 0); }

				// lo scalone
				for (int32 i = 0; i < 7; ++i)
				{
					const int32 x = D.Land + 7 - i;
					Box(x, -D.Sw - 1, 0, x, D.Sw, i, C.Stair);
					Box(x, -1, i, x, 0, i, C.Carpet == WebDense ? C.Stair : C.Carpet);
					for (int32 s : { -D.Sw - 1, D.Sw }) { Set(x, s, i + 1, C.Rail); if ((i & 1) == 0) { Set(x, s, i + 2, C.Rail); } }
				}
				Taken.Add({ FBox2f(FVector2f(D.Land + 1, -D.Sw - 1), FVector2f(D.Land + 11, D.Sw + 1)), 0, 12 });
				// la ringhiera del ballatoio
				for (int32 x = D.Land + 1; x <= D.Xf - 5; ++x)
				{
					for (int32 y : { -Hw + D.G - 1, Hw - D.G }) { Set(x, y, 8, C.Rail); if (((x + 64) % 4) == 0) { Set(x, y, 9, C.Rail); } }
				}
				for (int32 y = -Hw + D.G - 1; y <= Hw - D.G; ++y) { Set(D.Xf - 4, y, 8, C.Rail); if ((y & 3) == 0) { Set(D.Xf - 4, y, 9, C.Rail); } }
				// le colonne della sala: tonde dove si puo'
				for (int32 x = D.Land + 9; x <= D.Xf - 4; x += 6)
				{
					for (int32 s : { -1, 1 })
					{
						const int32 y = s < 0 ? -Hw + D.G - 1 : Hw - D.G;
						Box(x, y, 0, x, y, 6, C.Column);
						Set(x, y, 0, C.Accent); Set(x, y, 6, C.Accent);
						Set(x, y, 8, C.Column); Set(x, y, 9, C.Column); Set(x, y, 10, C.Light);
					}
				}

				// le porte
				Door(false, D.Xf, -3, 2, 0, 6);                       // il portone
				Door(false, -H, -2, 1, 0, 5);                         // la porta di dietro
				const int32 Df = FMath::Clamp((D.Xm + D.Xf) / 2, D.Land + 9, D.Xf - 4), Db = FMath::Max(D.Land - 1, Xb + 2);
				for (int32 f = 0; f < D.Floors; ++f)
				{
					for (int32 y : { -Hw - 1, Hw })
					{
						Door(true, y, Df - 1, Df + 2, f * 8, 5);
						Door(true, y, Db, Db + 3, f * 8, 5);
					}
					for (int32 s : { -1, 1 })
					{
						const int32 Ym = s < 0 ? -Hw - 5 : Hw + 2;
						Door(false, D.Xm, Ym, Ym + 2, f * 8, 5);
					}
				}

				// la scala di dietro: dal primo piano in su (e dal secondo al tetto, girata)
				for (int32 f = 1; f < D.Floors; ++f)
				{
					const int32 Z0 = f * 8, S = (f & 1) ? 1 : -1;
					const int32 Y0 = S > 0 ? -Hw : Hw - 1;
					for (int32 i = 0; i < 7; ++i)
					{
						const int32 y = Y0 + S * i;
						Box(Xb, y, Z0 + FMath::Max(0, i - 1), Xb + 2, y, Z0 + i, C.Stair);
						if (i > 0) { Box(Xb, y, Z0 + 7, Xb + 2, y, Z0 + 7, 0); }
						if (i > 0) { Set(Xb + 3, y, Z0 + 8, C.Rail); }
					}
					Taken.Add({ FBox2f(FVector2f(Xb, FMath::Min(Y0, Y0 + S * 8)), FVector2f(Xb + 5, FMath::Max(Y0, Y0 + S * 8) + 1)), Z0, Z0 + 9 });
				}

				// le finestre: ali (fianchi, davanti e dietro), tutti i piani
				for (int32 f = 0; f < D.Floors; ++f)
				{
					const int32 Z0 = f * 8;
					for (int32 u = -H + 5; u <= H - 5; u += 6)
					{
						Window(true, -H, u, Z0);
						Window(true, H - 1, u, Z0);
					}
					const int32 Yc = (Hw + H) / 2;
					for (int32 s : { -Yc, Yc - 1 }) { Window(false, H - 1, s, Z0); Window(false, -H, s, Z0); }
					if (f > 0) { Window(false, -H, 0, Z0); if (!D.bTall || f > 1) { Window(false, H - 1, -Hw + 2, Z0); Window(false, H - 1, Hw - 3, Z0); } }
				}

				// i lumi nei soffitti
				for (int32 f = 0; f < D.Floors; ++f)
				{
					const int32 Zc = f * 8 + 7;
					for (int32 s : { -1, 1 })
					{
						const int32 Yc = s < 0 ? -(Hw + H) / 2 : (Hw + H) / 2 - 1;
						for (int32 Xc : { (D.Xm + H) / 2, (D.Xm - H) / 2 })
						{
							Box(Xc, Yc, Zc, Xc + 1, Yc + 1, Zc, C.Light);
							P.Lights.Add(FVector3f(Xc + 1.f, Yc + 1.f, Zc - 1.5f));
						}
					}
				}
				P.Lights.Add(FVector3f(Mx, 0.f, 11.f));
				P.Lights.Add(FVector3f(D.Land - 2.f, 0.f, 5.f));
				if (D.Floors > 2) { P.Lights.Add(FVector3f(Mx, 0.f, 21.f)); P.Lights.Add(FVector3f(D.Land + 3.f, 0.f, 21.f)); }
				P.HallHalf = Hw;
				P.HallX0 = D.Land + 9;
				P.HallX1 = D.Xf - 2;
			}

			// ------------------------------------------------------------------
			// I quattro stili: facciata, angoli, tetto
			// ------------------------------------------------------------------
			/** Un occhio che guarda verso +X. */
			void Eye(const FVector3f& O, float R, bool bFrontOnly)
			{
				Ball(O, R, [&](const FVector3f& V, float L) -> uint8
				{
					if (bFrontOnly && O.X + V.X < D.H - 1) { return 0; }
					if (L < R - 1.8f) { return bFrontOnly ? 0 : FleshDark; }
					const FVector3f N = V / FMath::Max(L, 0.01f);
					const float A = FMath::Acos(FMath::Clamp(N.X, -1.f, 1.f));
					if (A < 0.62f) { return FMath::Abs(N.Y) < 0.2f ? Pupil : NeonRed; }
					if (A < 0.8f) { return Iris; }
					return Rnd(FMath::RoundToInt(V.Y * 2.f), FMath::RoundToInt(V.Z), 31) < 0.12f ? Vein : EyeWhite;
				});
			}

			void StyleRed()
			{
				const int32 H = D.H, R0 = D.Roof + 1, Hw = D.Hw;
				// i contrafforti d'acciaio, piu' larghi in basso
				for (int32 u = -H + 2; u <= H - 3; u += 6)
				{
					for (int32 s : { -1, 1 })
					{
						const int32 A = s < 0 ? -H - 1 : H, B = s < 0 ? -H - 2 : H + 1;
						for (int32 k = 0; k < 1; ++k)
						{
							Box(u + k, A, 0, u + k, A, D.Roof - 1, Steel);
							Box(u + k, B, 0, u + k, B, 5, ConcreteDark);
							Set(u + k, B, 6, NeonRed);
						}
						if (u > -Hw - 2 && u < Hw + 1) { continue; }
						Box(-H - 1, u, 0, -H - 1, u, D.Roof - 1, Steel);
						Box(-H - 2, u, 0, -H - 2, u, 5, ConcreteDark);
					}
				}
				// il parapetto coi merli
				for (int32 u = -H; u < H; ++u)
				{
					const int32 Z1 = R0 + (((u + 64) % 4) < 2 ? 2 : 0);
					for (int32 z = R0; z <= Z1; ++z) { Set(u, -H, z, ConcreteDark); Set(u, H - 1, z, ConcreteDark); Set(-H, u, z, ConcreteDark); Set(H - 1, u, z, ConcreteDark); }
				}
				// le torri tonde agli angoli, col fuoco rosso in cima
				for (int32 sx : { -1, 1 }) for (int32 sy : { -1, 1 })
				{
					const float Cx = sx * (H - 2.f), Cy = sy * (H - 2.f);
					const int32 Tz = R0 + 7;
					for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
					{
						const float L = FMath::Sqrt(FMath::Square(x + 0.5f - Cx) + FMath::Square(y + 0.5f - Cy));
						if (L > 4.1f) { continue; }
						const bool bRoom = x > -H && x < H - 1 && y > -H && y < H - 1;
						for (int32 z = 0; z <= Tz; ++z)
						{
							if (z <= D.Roof && bRoom) { continue; }
							if (z > D.Roof && z < Tz - 1 && L < 3.f) { continue; }   // vuota
							Set(x, y, z, z % 8 == 7 ? Steel : ((z == R0 + 3 && L > 3.f) ? NeonRed : ConcreteDark));
						}
						if (L > 3.f && ((x + y) & 1)) { Set(x, y, Tz + 1, ConcreteDark); Set(x, y, Tz + 2, ConcreteDark); }
					}
					Cyl(Cx, Cy, 1.6f, Tz + 1, Tz + 2, Steel);
					Cyl(Cx, Cy, 1.2f, Tz + 3, Tz + 3, Ember);
					Line(FVector3f(Cx, Cy, Tz + 4.f), FVector3f(Cx, Cy, Tz + 9.f), 0.5f, 0.5f, Rebar);
					// dal tetto si entra nella torre
					Box(FMath::FloorToInt(Cx) - (sx > 0 ? 4 : -3), FMath::FloorToInt(Cy) - 1, R0, FMath::FloorToInt(Cx) - (sx > 0 ? 3 : -4), FMath::FloorToInt(Cy), R0 + 3, 0);
				}
				// la facciata: l'occhio sopra il portone, le ganasce d'acciaio, le lampade
				Eye(FVector3f(H - 2.6f, 0.f, 12.f), 4.6f, true);
				for (int32 s : { -Hw - 1, Hw }) { Box(H, s, 0, H, s, 13, Steel); Box(H + 1, s, 0, H + 1, s, 6, Steel); Set(H + 1, s, 7, NeonRed); }
				Box(H - 1, -Hw, 6, H - 1, Hw - 1, 6, Steel);
				for (int32 y = -Hw; y < Hw; ++y) { Set(H - 1, y, 6, ((y + 64) % 4) < 2 ? Hazard : Steel); }
				for (int32 y = -Hw + 1; y < Hw; y += 3) { Set(H - 1, y, 5, Rebar); }   // i denti della grata
				// sul tetto: la gradinata di cemento, le zampe d'acciaio e l'occhio che veglia
				const float Cx = (D.Land + 6 + D.Xf) * 0.5f;
				const int32 Ic = FMath::FloorToInt(Cx);
				for (int32 k = 0; k < 3; ++k) { Box(Ic - 5 + k, -5 + k, R0 + k, Ic + 4 - k, 4 - k, R0 + k, k == 1 ? Steel : ConcreteDark); }
				const float Ez = R0 + 11.f, Er = D.H > 22 ? 6.2f : (D.H < 17 ? 4.2f : 5.2f);
				Cyl((float)Ic, 0.f, 2.1f, R0 + 3, FMath::FloorToInt(Ez - Er) + 1, Steel);
				Ring(FVector3f(Ic, 0.f, R0 + 4.f), 2.6f, 0.8f, NeonRed);
				for (int32 sx : { -1, 1 }) for (int32 sy : { -1, 1 })
				{
					const FVector3f A(Ic + sx * 4.5f, sy * 4.5f, R0 + 1.f), B(Ic + sx * (Er + 1.5f), sy * (Er + 1.5f), Ez - 1.f), E(Ic + sx * (Er * 0.62f), sy * (Er * 0.62f), Ez + Er * 0.75f);
					Line(A, B, 0.9f, 0.9f, Steel);
					Line(B, E, 0.9f, 0.5f, Steel);
				}
				Eye(FVector3f(Ic, 0.f, Ez), Er, false);
				// i cavi dall'occhio alle torri
				for (int32 sy : { -1, 1 }) { Line(FVector3f(Ic - Er * 0.6f, sy * Er * 0.6f, Ez), FVector3f(-H + 2.f, sy * (H - 2.f), R0 + 8.f), 0.5f, 0.5f, Cable); }
			}

			void StyleGold()
			{
				const int32 H = D.H, R0 = D.Roof + 1, Hw = D.Hw;
				// cornici e lesene
				for (int32 f = 1; f <= D.Floors; ++f)
				{
					const int32 z = f * 8 - 1;
					for (int32 u = -H - 1; u <= H; ++u)
					{
						const uint8 T = (u & 1) ? MarbleGold : Marble;
						Set(u, -H - 1, z, T); Set(u, H, z, T); Set(-H - 1, u, z, T);
						if (FMath::Abs(u + 0.5f) > Hw || f == D.Floors) { Set(H, u, z, T); }
					}
				}
				for (int32 u = -H + 2; u <= H - 2; u += 6)
				{
					for (int32 A : { -H - 1, H })
					{
						Box(u, A, 0, u, A, D.Roof - 1, Marble);
						Set(u, A, 0, MarbleGold); Set(u, A, D.Roof - 2, HaloGold); Set(u, A, 6, HaloGold);
						Set(u, A < 0 ? A - 1 : A + 1, 0, MarbleGold);
					}
					if (FMath::Abs(u + 0.5f) > 4) { Box(-H - 1, u, 0, -H - 1, u, D.Roof - 1, Marble); Set(-H - 1, u, 6, HaloGold); }
				}
				// il colonnato: colonne tonde coi capitelli d'oro
				for (float y : { -(Hw - 1.f), -4.8f, 4.8f, Hw - 1.f })
				{
					Cyl(H - 1.f, y, 1.7f, 0, D.Roof - 1, Marble);
					Cyl(H - 1.f, y, 2.2f, 0, 0, MarbleGold);
					Cyl(H - 1.f, y, 2.2f, D.Roof - 2, D.Roof - 1, HaloGold);
				}
				// il gradino e il timpano col disco del sole
				PadBox(H, -Hw - 1, H + 1, Hw, MarbleGold);
				for (int32 y = -Hw - 1; y <= Hw; ++y)
				{
					const int32 Tall = FMath::FloorToInt((Hw + 1.f - FMath::Abs(y + 0.5f)) * 0.62f);
					for (int32 z = 0; z <= Tall; ++z)
					{
						for (int32 x = H - 3; x <= H; ++x) { Set(x, y, R0 + z, z == Tall ? HaloGold : (x == H ? 0 : Marble)); }
					}
				}
				for (int32 y = -4; y < 4; ++y) for (int32 z = 0; z < 6; ++z)
				{
					const float L = FMath::Sqrt(FMath::Square(y + 0.5f) + FMath::Square(z + 0.5f - 2.4f));
					if (L < 2.4f && Get(H - 1, y, R0 + z)) { Set(H - 1, y, R0 + z, L < 1.f ? IrisGold : HaloGold); }
				}
				// la balaustra
				for (int32 u = -H; u < H; ++u)
				{
					const bool bPost = (u & 1) != 0;
					for (int32 z = R0; z <= R0 + 1; ++z)
					{
						if (z == R0 && !bPost) { continue; }
						const uint8 T = z == R0 + 1 ? Marble : MarbleGold;
						Put(u, -H, z, T); Put(u, H - 1, z, T); Put(-H, u, z, T);
						if (FMath::Abs(u + 0.5f) > Hw + 1) { Put(H - 1, u, z, T); }
					}
				}
				// la cupola: il tamburo con le finestre, gli spicchi d'oro, la lanterna e l'aureola. Dalla sala si vede fin lassu'
				const float Rd = FMath::Min(Hw - 0.5f, D.H > 22 ? 10.f : 7.8f);
				const float Cx = FMath::FloorToFloat((D.Land + 7 + D.Xf) * 0.5f);
				for (int32 y = -12; y < 12; ++y) for (int32 x = FMath::FloorToInt(Cx) - 12; x <= FMath::FloorToInt(Cx) + 12; ++x)
				{
					const float L = FMath::Sqrt(FMath::Square(x + 0.5f - Cx) + FMath::Square(y + 0.5f));
					if (L < Rd - 1.4f) { Set(x, y, D.Roof, 0); }
					if (L > Rd || L < Rd - 1.4f) { continue; }
					const float A = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(y + 0.5f, x + 0.5f - Cx)) + 360.f, 45.f);
					const bool bRib = A < 9.f || A > 36.f;
					for (int32 z = 0; z <= 4; ++z) { Set(x, y, R0 + z, z == 0 || z == 4 ? MarbleGold : (bRib ? Marble : WindowLit)); }
				}
				Ball(FVector3f(Cx, 0.f, R0 + 5.f), Rd, [&](const FVector3f& V, float L) -> uint8
				{
					if (V.Z < 0.f || L < Rd - 1.3f) { return 0; }
					const float A = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)) + 360.f + 22.5f, 45.f);
					return FMath::Abs(A - 22.5f) < 6.f + 30.f * V.Z / Rd * 0.35f ? HaloGold : Marble;
				});
				const float Lz = R0 + 5.f + Rd;
				Cyl(Cx, 0.f, 1.7f, FMath::FloorToInt(Lz) - 1, FMath::FloorToInt(Lz) + 1, Marble);
				Cyl(Cx, 0.f, 1.2f, FMath::FloorToInt(Lz) + 2, FMath::FloorToInt(Lz) + 5, HaloGold);
				Ring(FVector3f(Cx, 0.f, Lz + 5.f), Rd * 0.62f, 0.95f, HaloGold);
				Line(FVector3f(Cx - Rd * 0.62f, 0.f, Lz + 4.5f), FVector3f(Cx + Rd * 0.62f, 0.f, Lz + 4.5f), 0.5f, 0.5f, Gold);
				Line(FVector3f(Cx, -Rd * 0.62f, Lz + 4.5f), FVector3f(Cx, Rd * 0.62f, Lz + 4.5f), 0.5f, 0.5f, Gold);
				// le torrette tonde agli angoli, col cono d'oro
				for (int32 sx : { -1, 1 }) for (int32 sy : { -1, 1 })
				{
					const float Tx = sx * (H - 2.f), Ty = sy * (H - 2.f);
					Cyl(Tx, Ty, 2.7f, R0, R0 + 4, Marble);
					Cyl(Tx, Ty, 2.7f, R0 + 2, R0 + 3, WindowLit, 1.8f);
					for (int32 a = 0; a < 4; ++a) { const float An = a * HALF_PI + 0.785f; Set(FMath::FloorToInt(Tx + FMath::Cos(An) * 2.3f), FMath::FloorToInt(Ty + FMath::Sin(An) * 2.3f), R0 + 2, MarbleGold); }
					Cyl(Tx, Ty, 3.2f, R0 + 5, R0 + 5, HaloGold);
					for (int32 k = 0; k < 6; ++k) { Cyl(Tx, Ty, 2.8f - k * 0.45f, R0 + 6 + k, R0 + 6 + k, Gold); }
					Set(FMath::FloorToInt(Tx), FMath::FloorToInt(Ty), R0 + 12, HaloGold);
				}
			}

			void StyleGreen()
			{
				const int32 H = D.H, R0 = D.Roof + 1, Hw = D.Hw;
				// le costole: salgono fuori dal muro, si piegano sopra il tetto e si toccano sulla spina
				const float Peak = R0 + (D.H > 22 ? 17.f : (D.H < 17 ? 11.f : 14.f));
				const int32 X0 = -H + 5, X1 = H - 6;
				for (int32 k = 0, N = D.H > 22 ? 6 : 5; k < N; ++k)
				{
					const float X = FMath::Lerp((float)X0, (float)X1, k / (float)(N - 1)) + 0.5f;
					const float Tall = Peak - FMath::Abs(k - (N - 1) * 0.45f) * 1.6f;
					for (int32 s : { -1, 1 })
					{
						FVector3f Was(X, s * (H + 0.6f), 0.f);
						for (int32 i = 1; i <= 14; ++i)
						{
							const float A = i / 14.f * HALF_PI;
							const FVector3f Now(X, s * (H + 0.6f) * FMath::Cos(A * A / HALF_PI), Tall * FMath::Sin(A));
							Line(Was, Now, i < 7 ? 1.3f : 1.15f, i < 7 ? 1.3f : 1.15f, (i % 4) == 0 ? Bone : BoneRib);
							Was = Now;
						}
					}
				}
				// la spina, con le punte
				Line(FVector3f(X0 - 2.f, 0.f, Peak - 5.f), FVector3f(0.f, 0.f, Peak), 1.2f, 1.5f, Bone);
				Line(FVector3f(0.f, 0.f, Peak), FVector3f(X1 + 3.f, 0.f, Peak - 5.f), 1.5f, 1.f, Bone);
				for (int32 x = X0; x <= X1; x += 5) { const float Zs = Peak - FMath::Abs(x) * 0.32f; Line(FVector3f(x, 0.f, Zs), FVector3f(x - 2.f, 0.f, Zs + 5.f), 0.9f, 0.4f, Bone); }
				// le ragnatele fra le costole (con gli strappi)
				for (int32 x = X0; x <= X1; ++x) for (int32 s : { -1, 1 })
				{
					for (int32 i = 34; i <= 56; ++i)
					{
						const float A = i / 60.f * HALF_PI;
						const float Tall = Peak - 1.5f - FMath::Abs(x) * 0.12f;
						const int32 y = FMath::FloorToInt(s * (H + 0.2f) * FMath::Cos(A * A / HALF_PI)), z = FMath::FloorToInt(Tall * FMath::Sin(A));
						if (z > R0 + 3 && Rnd(x / 3 + s * 40, i / 4, 41) < 0.55f) { Put(x, y, z, Rnd(x, i, 42) < 0.1f ? EggGlow : WebDense); }
					}
				}
				// la sacca delle uova, appesa alla spina
				const float Er = D.H < 17 ? 3.f : 4.2f;
				Line(FVector3f(1.f, 0.f, Peak), FVector3f(1.f, 0.f, Peak - 4.f), 0.9f, 0.9f, WebDense);
				Ball(FVector3f(1.f, 0.f, Peak - 3.5f - Er), Er, [&](const FVector3f& V, float L) -> uint8
				{
					if (L < Er - 1.4f) { return 0; }
					return Rnd(FMath::RoundToInt(V.X * 1.3f), FMath::RoundToInt(V.Y * 1.3f), FMath::RoundToInt(V.Z * 1.3f)) < 0.3f ? EggGlow : WebDense;
				});
				// il bordo del tetto: ossa
				for (int32 y = -H; y < H; ++y) for (int32 x = -H; x < H; ++x)
				{
					const float In = Inside(x, y);
					if (In < 0.f || In >= 1.f) { continue; }
					Put(x, y, R0, BoneRib);
					if (((x + y) & 3) == 0) { Put(x, y, R0 + 1, Bone); Put(x, y, R0 + 2, Bone); }
				}
				// le guglie storte davanti
				for (int32 s : { -1, 1 })
				{
					FVector3f Was(H - 5.f, s * (H - 5.f), (float)R0);
					for (int32 i = 1; i <= 8; ++i)
					{
						const float K = i / 8.f;
						const FVector3f Now(H - 5.f + FMath::Sin(K * 2.6f) * 3.f, s * (H - 5.f - K * K * 3.f), R0 + K * 15.f);
						Line(Was, Now, 2.6f * (1.05f - K), 2.6f * (1.f - K) + 0.5f, i & 1 ? BoneRib : BoneWall);
						Was = Now;
					}
					Ball(FVector3f(H - 5.f + 1.5f, s * (H - 8.f), R0 + 15.f), 1.3f, [](const FVector3f&, float) { return EggGlow; });
				}
				// la bocca: l'arco di chitina tondo, le zanne, gli occhi
				for (int32 y = -Hw - 1; y <= Hw; ++y) for (int32 z = 0; z < 14; ++z)
				{
					const float L = FMath::Sqrt(FMath::Square(y + 0.5f) + FMath::Square((z + 0.5f - 1.f) * 1.05f));
					if (L > Hw - 1.2f && L < Hw + 1.2f) { Set(H - 1, y, z, Chitin); Set(H, y, z, L > Hw ? BoneRib : Chitin); if (L > Hw - 0.2f) { Set(H + 1, y, z, BoneRib); } }
					else if (z >= 6 && L <= Hw - 1.2f && z <= 6) { Set(H - 1, y, z, Chitin); }
				}
				for (int32 y : { -5, -3, 2, 4 }) { Line(FVector3f(H, y + 0.5f, 8.f), FVector3f(H + 0.6f, y + 0.5f, 5.2f), 0.9f, 0.4f, Bone); Box(H - 1, y, 6, H - 1, y, 8, Chitin); }
				for (int32 s : { -1, 1 }) for (int32 k = 0; k < 2; ++k) { Ball(FVector3f(H + 0.2f, s * (2.f + k * 2.6f), 11.f - k * 1.2f), 1.25f, [](const FVector3f&, float L) { return L < 0.8f ? NeonGreen : EggGlow; }); }
			}

			void StyleScrap()
			{
				const int32 H = D.H, R0 = D.Roof + 1, Hw = D.Hw;
				// lamiere storte che sporgono, tubi, puntoni
				for (int32 u = -H + 1; u < H - 3; u += 4)
				{
					for (int32 A : { -H - 1, H })
					{
						const float R = Rnd(u, A, 51);
						const int32 Z0 = (int32)(R * 9.f), Hh = 3 + (int32)(Rnd(u, A, 52) * 4.f);
						if (R < 0.6f) { for (int32 k = 0; k < 3; ++k) { for (int32 z = Z0; z < FMath::Min(D.Roof, Z0 + Hh); ++z) { Put(u + k, A, z, R < 0.2f ? RustMetal : (R < 0.4f ? Cladding : ScrapWall)); } } }
						if (Rnd(u, A, 53) < 0.4f) { Box(u, A, 0, u, A, D.Roof - 1, EyeTerra::Rail); }
					}
					if (FMath::Abs(u) > Hw && Rnd(u, 7, 54) < 0.6f) { Box(-H - 1, u, 0, -H - 1, u + 1, 5, RustMetal); }
				}
				// il parapetto: pezzi alti e bassi, sacchi, spuntoni
				for (int32 u = -H; u < H; ++u)
				{
					for (int32 k = 0; k < 4; ++k)
					{
						const int32 Hh = 1 + (int32)(Rnd(FMath::DivideAndRoundDown(u, 3), k, 55) * 3.5f);
						const uint8 T = Rnd(FMath::DivideAndRoundDown(u, 3), k, 56) < 0.4f ? ScrapWall : (Rnd(FMath::DivideAndRoundDown(u, 3), k, 57) < 0.5f ? RustMetal : Plank);
						for (int32 z = 0; z < Hh; ++z) { k == 0 ? Set(u, -H, R0 + z, T) : (k == 1 ? Set(u, H - 1, R0 + z, T) : (k == 2 ? Set(-H, u, R0 + z, T) : Set(H - 1, u, R0 + z, T))); }
						if ((u & 3) == 0) { const int32 z = R0 + Hh; k == 0 ? Set(u, -H, z, Rebar) : (k == 1 ? Set(u, H - 1, z, Rebar) : (k == 2 ? Set(-H, u, z, Rebar) : Set(H - 1, u, z, Rebar))); }
					}
				}
				// la torretta di guardia sul tetto (dietro a destra): quattro pali, la piattaforma, il telo
				{
					const int32 Tx = -H + 9, Ty = H - 8, Zt = R0 + 9;
					for (int32 sx : { 0, 5 }) for (int32 sy : { 0, 5 }) { Box(Tx + sx, Ty + sy, R0, Tx + sx, Ty + sy, Zt + 5, EyeTerra::Rail); }
					Box(Tx - 1, Ty - 1, Zt, Tx + 6, Ty + 6, Zt, Plank);
					for (int32 k = -1; k <= 6; ++k) { Set(Tx + k, Ty - 1, Zt + 1, ScrapWall); Set(Tx + k, Ty + 6, Zt + 1, RustMetal); Set(Tx - 1, Ty + k, Zt + 1, Plank); if (k < 1 || k > 3) { Set(Tx + 6, Ty + k, Zt + 1, Plank); } }
					Box(Tx - 1, Ty - 1, Zt + 6, Tx + 6, Ty + 6, Zt + 6, Cloth);
					Box(Tx, Ty, Zt + 7, Tx + 5, Ty + 5, Zt + 7, Cloth);
					// la rampa di assi per salirci
					for (int32 i = 0; i < 9; ++i) { Box(Tx + 7 + (8 - i), Ty + 1, R0 + i, Tx + 7 + (8 - i), Ty + 2, R0 + i, Plank); if (i > 1 && (i & 1)) { Box(Tx + 7 + (8 - i), Ty + 1, R0, Tx + 7 + (8 - i), Ty + 1, R0 + i - 1, Rebar); } }
					Set(Tx + 6, Ty + 1, Zt + 1, 0); Set(Tx + 6, Ty + 2, Zt + 1, 0);
				}
				// le cisterne tonde sdraiate, e il traliccio con l'antenna
				for (int32 k = 0; k < 2; ++k)
				{
					const float Cy = -H + 6.f + k * 7.f, Cz = R0 + 3.6f;
					for (int32 x = -H + 7; x <= -H + 17; ++x)
					for (int32 y = FMath::FloorToInt(Cy) - 4; y <= FMath::FloorToInt(Cy) + 4; ++y) for (int32 z = R0; z < R0 + 8; ++z)
					{
						const float L = FMath::Sqrt(FMath::Square(y + 0.5f - Cy) + FMath::Square(z + 0.5f - Cz));
						if (L <= 3.1f && (L > 2.1f || x == -H + 7 || x == -H + 17)) { Set(x, y, z, x % 4 == 0 ? Steel : RustMetal); }
					}
					for (int32 x : { -H + 9, -H + 15 }) { Box(x, FMath::FloorToInt(Cy) - 2, R0, x, FMath::FloorToInt(Cy) + 1, R0, EyeTerra::Rail); }
				}
				{
					const int32 Ax = H - 5, Ay = -H + 4;
					for (int32 z = 0; z < 16; ++z)
					{
						const int32 W = z < 6 ? 2 : (z < 11 ? 1 : 0);
						for (int32 sx : { -W, W }) for (int32 sy : { -W, W }) { Set(Ax + sx, Ay + sy, R0 + z, EyeTerra::Rail); }
						if (z == 5 || z == 10 || z == 2) { Box(Ax - W, Ay - W, R0 + z, Ax + W, Ay + W, R0 + z, EyeTerra::Rail); }
					}
					Set(Ax, Ay, R0 + 16, NeonRed);
					Line(FVector3f(Ax + 0.5f, Ay + 0.5f, R0 + 14.f), FVector3f(-H + 9.f, H - 8.f, R0 + 14.f), 0.5f, 0.5f, Cable);
				}
				// la facciata: il cancello a strisce, il tendone, l'insegna con le lampadine, il teschio di lamiera
				for (int32 s : { -Hw - 1, Hw }) { for (int32 z = 0; z < 12; ++z) { Set(H, s, z, (z & 1) ? Hazard : RustMetal); } Set(H, s, 12, Lamp); }
				for (int32 y = -Hw; y < Hw; ++y) { for (int32 k = 0; k < 3; ++k) { Set(H - 1 + k, y, 7 - (k > 1 ? 1 : 0), ((y + 64) % 4) < 2 ? Cloth : GoodsRed); } Set(H - 1, y, 6, Plank); }
				Ball(FVector3f(H - 0.5f, 0.f, 11.6f), 3.2f, [&](const FVector3f& V, float L) -> uint8
				{
					if (V.X < -0.6f) { return 0; }
					const bool bEye = FMath::Abs(FMath::Abs(V.Y) - 1.5f) < 0.7f && FMath::Abs(V.Z - 0.2f) < 0.8f;
					return bEye ? NeonRed : (V.Z < -1.6f && (FMath::FloorToInt(V.Y + 8.f) & 1) ? GlassDark : Bone);
				});
				for (int32 y = -Hw + 1; y < Hw; y += 2) { if (FMath::Abs(y) > 3) { Set(H, y, 9, Lamp); Set(H - 1, y, 9, Plank); } }
			}

			// ------------------------------------------------------------------
			// I mobili
			// ------------------------------------------------------------------
			bool Prop(uint8 Kind, float X, float Y, int32 Z, float Yaw, bool bForce = false)
			{
				const FVector3f S = GPropSizes[Kind];
				const bool bTurn = FMath::Abs(FMath::Fmod(FMath::Abs(Yaw), 180.f) - 90.f) < 1.f;
				const float Hx = bTurn ? S.Y : S.X, Hy = bTurn ? S.X : S.Y;
				const FBox2f B(FVector2f(X - Hx, Y - Hy), FVector2f(X + Hx, Y + Hy));
				const int32 Z1 = Z + FMath::CeilToInt(S.Z) - 1;
				if (!bForce)
				{
					for (const FTaken& T : Taken) { if (T.Z0 <= Z1 && T.Z1 >= Z && T.B.Intersect(B)) { return false; } }
					// posato sul pavimento, e niente muri in mezzo
					for (int32 y = FMath::FloorToInt(B.Min.Y + 0.15f); y <= FMath::FloorToInt(B.Max.Y - 0.15f); ++y)
					for (int32 x = FMath::FloorToInt(B.Min.X + 0.15f); x <= FMath::FloorToInt(B.Max.X - 0.15f); ++x)
					{
						if (Z > 0 && Get(x, y, Z - 1) == 0) { return false; }
						for (int32 z = Z; z <= Z1; ++z) { if (Get(x, y, z) != 0) { return false; } }
					}
				}
				Taken.Add({ FBox2f(B.Min - FVector2f(0.05f), B.Max + FVector2f(0.05f)), Z, Z1 });
				P.Props.Add({ Kind, FVector3f(X, Y, (float)Z), Yaw });
				return true;
			}
			/** Una cosa appesa (stendardo, lampadario): At e' dove e' attaccata. */
			void Hang(uint8 Kind, float X, float Y, float Z, float Yaw) { P.Props.Add({ Kind, FVector3f(X, Y, Z), Yaw }); }

			/** Una stanza delle ali: X0..X1 (compresi), dalla parete di fuori verso la sala. S: -1 l'ala a sinistra, 1 quella a destra. */
			struct FRoom { int32 X0, X1, S, Z; };
			float WallY(const FRoom& R, float V) const { return R.S < 0 ? -D.H + 1 + V : D.H - 1 - V; }
			float FaceIn(const FRoom& R) const { return R.S < 0 ? 90.f : -90.f; }
			float Deep() const { return D.H - 1.f - (D.Hw + 1.f); }

			void AlongWall(const FRoom& R, uint8 Kind, float From, float To, float Step, bool bInner = false)
			{
				const FVector3f S = GPropSizes[Kind];
				for (float x = From; x <= To; x += Step) { Prop(Kind, x, WallY(R, bInner ? Deep() - S.X - 0.05f : S.X + 0.05f), R.Z, bInner ? -FaceIn(R) : FaceIn(R)); }
			}
			void Banners(const FRoom& R)
			{
				// sul muro in mezzo alle ali, uno per stanza
				const bool bFront = R.X0 > D.Xm;
				Hang(Banner, bFront ? D.Xm + 1.15f : D.Xm - 0.15f, WallY(R, 2.6f), R.Z + 6.6f, bFront ? 0.f : 180.f);
			}
			void Armory(const FRoom& R)
			{
				Prop(Crates, R.X0 + 1.4f, WallY(R, 1.5f), R.Z, 0.f);
				Prop(Crates, R.X1 - 0.4f, WallY(R, 1.5f), R.Z, 90.f);
				AlongWall(R, Rack, R.X0 + 4.6f, R.X1 - 2.5f, 3.3f);
				Prop(Table, (R.X0 + R.X1) * 0.5f, WallY(R, 4.4f), R.Z, 90.f);
				AlongWall(R, Locker, R.X0 + 1.2f, R.X1 - 0.2f, 2.3f, true);
				Prop(Barrel, R.X1 - 0.2f, WallY(R, 4.f), R.Z, 0.f);
				Banners(R);
			}
			void Command(const FRoom& R)
			{
				Prop(MapTable, (R.X0 + R.X1) * 0.5f + 0.5f, WallY(R, Deep() * 0.52f), R.Z, 90.f);
				AlongWall(R, Console, R.X0 + 2.f, R.X1 - 1.f, 3.4f);
				Prop(Shelf, R.X0 + 0.55f, WallY(R, Deep() * 0.5f), R.Z, 0.f);
				AlongWall(R, Cabinet, R.X0 + 1.4f, R.X1, 2.6f, true);
				Banners(R);
			}
			void Mess(const FRoom& R)
			{
				AlongWall(R, Kitchen, R.X0 + 2.6f, R.X1 - 2.f, 5.f);
				for (float x = R.X0 + 3.f; x <= R.X1 - 1.f; x += 4.6f) { Prop(Table, x, WallY(R, Deep() * 0.6f), R.Z, 0.f); }
				Prop(Barrel, R.X1 + 0.3f, WallY(R, 0.7f), R.Z, 0.f);
				Prop(Barrel, R.X1 + 0.3f, WallY(R, 2.1f), R.Z, 40.f);
				Prop(Crates, R.X0 + 1.3f, WallY(R, Deep() - 1.4f), R.Z, 0.f);
				Banners(R);
			}
			void Infirmary(const FRoom& R)
			{
				AlongWall(R, MedBed, R.X0 + 1.4f, R.X1, 2.9f);
				AlongWall(R, Cabinet, R.X0 + 1.4f, R.X1, 2.6f, true);
				Prop(LampPost, R.X1 + 0.4f, WallY(R, Deep() - 0.6f), R.Z, 0.f);
			}
			void Dorm(const FRoom& R)
			{
				AlongWall(R, Bunk, R.X0 + 1.4f, R.X1 - 0.2f, 2.9f);
				AlongWall(R, Locker, R.X0 + 1.2f, R.X1, 2.2f, true);
				Prop(Barrel, R.X1 + 0.3f, WallY(R, Deep() - 0.8f), R.Z, 0.f);
				Banners(R);
			}
			void Commander(const FRoom& R)
			{
				const float Xc = (R.X0 + R.X1) * 0.5f + 0.5f;
				for (int32 x = FMath::FloorToInt(Xc) - 4; x <= FMath::FloorToInt(Xc) + 3; ++x) for (int32 k = 1; k < FMath::FloorToInt(Deep()) - 1; ++k)
				{
					const int32 y = FMath::FloorToInt(WallY(R, k + 0.5f));
					if (Get(x, y, R.Z - 1)) { Set(x, y, R.Z - 1, C.Carpet); }
				}
				Prop(Throne, Xc, WallY(R, 1.1f), R.Z, FaceIn(R));
				Prop(Desk, Xc, WallY(R, 3.6f), R.Z, FaceIn(R));
				AlongWall(R, Shelf, R.X0 + 1.7f, Xc - 2.8f, 3.4f);
				AlongWall(R, Shelf, Xc + 2.9f, R.X1 - 0.6f, 3.4f);
				Prop(Sofa, R.X0 + 1.f, WallY(R, Deep() - 2.4f), R.Z, 0.f);
				Prop(LampPost, R.X1 + 0.3f, WallY(R, Deep() - 0.7f), R.Z, 0.f);
				Banners(R);
			}
			void Shrine(const FRoom& R)
			{
				const float Xc = (R.X0 + R.X1) * 0.5f + 0.5f;
				Prop(Idol, Xc, WallY(R, 1.6f), R.Z, FaceIn(R));
				Prop(LampPost, Xc - 2.6f, WallY(R, 1.f), R.Z, 0.f);
				Prop(LampPost, Xc + 2.6f, WallY(R, 1.f), R.Z, 0.f);
				Hang(Banner, Xc - 4.6f, WallY(R, 0.15f), R.Z + 6.6f, FaceIn(R));
				Hang(Banner, Xc + 4.6f, WallY(R, 0.15f), R.Z + 6.6f, FaceIn(R));
				Prop(Sofa, Xc - 3.4f, WallY(R, Deep() - 2.2f), R.Z, -FaceIn(R) + 180.f);
				Prop(Sofa, Xc + 3.4f, WallY(R, Deep() - 2.2f), R.Z, -FaceIn(R) + 180.f);
				Banners(R);
			}

			void Furnish()
			{
				const int32 Xb = -D.H + 1, X1 = D.H - 2;
				auto Front = [&](int32 S, int32 F) { return FRoom{ D.Xm + 1, X1, S, F * 8 }; };
				auto Back = [&](int32 S, int32 F) { return FRoom{ Xb, D.Xm - 1, S, F * 8 }; };
				Armory(Front(-1, 0)); Command(Back(-1, 0)); Mess(Front(1, 0)); Infirmary(Back(1, 0));
				Dorm(Front(-1, 1)); Dorm(Back(-1, 1)); Commander(Front(1, 1)); Shrine(Back(1, 1));
				const float Mx = (D.Land + 8 + D.Xf) * 0.5f;
				if (D.Floors > 2)
				{
					Command(Front(-1, 2)); Armory(Back(-1, 2)); Shrine(Front(1, 2)); Dorm(Back(1, 2));
					// la sala del trono: il trono in fondo, due file di lampade, gli idoli
					Box(D.Land + 2, -4, 16, D.Land + 5, 3, 16, C.Accent);
					Box(D.Land + 2, -3, 17, D.Land + 4, 2, 17, C.Carpet == WebDense ? C.Accent : C.Carpet);
					Prop(Throne, D.Land + 3.4f, 0.f, 18, 0.f);
					for (int32 x = D.Land + 6; x <= D.Xf - 2; ++x) for (int32 y = -2; y < 2; ++y) { if (Get(x, y, 15)) { Set(x, y, 15, C.Carpet); } }
					for (float x = D.Land + 8.f; x <= D.Xf - 3.f; x += 6.f) { Prop(LampPost, x, -4.5f, 16, 0.f); Prop(LampPost, x, 4.5f, 16, 0.f); }
					for (int32 s : { -1, 1 }) { Prop(Idol, D.Land + 4.f, s * (D.Hw - 2.f), 16, 0.f); Hang(Banner, D.Land + 14.f, s * (D.Hw - 0.15f), 22.4f, s < 0 ? 90.f : -90.f); Hang(Banner, D.Land + 24.f, s * (D.Hw - 0.15f), 22.4f, s < 0 ? 90.f : -90.f); }
					Hang(Chandelier, Mx, 0.f, 23.f, 0.f);
				}
				else if (Style != 1) { Hang(Chandelier, Mx, 0.f, (float)D.Roof, 0.f); }   // (nei Fedeli c'e' la cupola aperta)
				// la sala: gli idoli ai piedi dello scalone, gli stendardi sotto il ballatoio e sopra, le lampade al portone
				for (int32 s : { -1, 1 })
				{
					Prop(Idol, D.Land + 9.6f, s * (D.Sw + 2.6f), 0, 0.f);
					Prop(LampPost, D.Xf - 1.f, s * (D.Hw - 1.f), 0, 0.f);
					Prop(Crates, D.Xf - 1.6f, s * 5.1f, 0, s * 20.f);
					for (int32 x = D.Land + 12; x < D.Xf - 4; x += 6) { Hang(Banner, x, s * (D.Hw - 0.15f), 14.6f, s < 0 ? 90.f : -90.f); }
					Hang(Banner, D.Xf + 1.15f, s * 5.f, 6.6f, 0.f);   // fuori, ai lati del portone
					// il ballatoio: qualche branda di guardia, casse
					Prop(Barrel, D.Xf - 1.f, s * (D.Hw - 1.f), 8, 0.f);
					Prop(Sofa, D.Xf - 1.f, s * 2.2f, 8, 180.f);
				}
				// il magazzino sotto il ballatoio
				for (float y : { -D.Hw + 1.3f, D.Hw - 1.3f }) { for (float x = Xb + 1.3f; x < D.Land; x += 2.6f) { Prop(Crates, x, y, 0, 0.f); } }
				Prop(Barrel, Xb + 0.7f, -3.4f, 0, 0.f); Prop(Barrel, Xb + 0.7f, 3.4f, 0, 0.f);
				Prop(Shelf, D.Land - 0.6f, -D.Sw - 0.2f, 0, 180.f); Prop(Shelf, D.Land - 0.6f, D.Sw + 0.2f, 0, 180.f);
			}

			/** Niente blocchi per aria: tutto deve toccare terra (se no cadrebbe al primo colpo vicino). */
			void Prune()
			{
				const int32 W = P.W(), N = P.Cells.Num();
				TBitArray<> Seen(false, N);
				TArray<int32> Stack;
				for (int32 i = 0; i < W * W; ++i) { if (P.Cells[i]) { Seen[i] = true; Stack.Add(i); } }
				while (Stack.Num())
				{
					const int32 I = Stack.Pop(EAllowShrinking::No);
					const FIntVector V = P.Cell(I);
					for (const FIntVector& O : { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) })
					{
						const FIntVector M = V + O;
						if (!P.In(M.X, M.Y, M.Z)) { continue; }
						const int32 J = P.Id(M.X, M.Y, M.Z);
						if (P.Cells[J] && !Seen[J]) { Seen[J] = true; Stack.Add(J); }
					}
				}
				for (int32 i = 0; i < N; ++i) { if (P.Cells[i]) { if (Seen[i]) { P.Solid.Add(i); } else { P.Cells[i] = 0; } } }
			}
		};

		FCriticalSection GPlanLock;
		TUniquePtr<FPlan> GPlans[4][NumSizes];

		TUniquePtr<FPlan> Make(int32 Style, int32 Size)
		{
			TUniquePtr<FPlan> P = MakeUnique<FPlan>();
			if (EyeHalls::BuildBarracks(*P, Style, Size)) { return P; }   // (Claude delle costruzioni) le forme nuove, una per fazione
			FDim D;
			switch (Size)
			{
			case SmallFort: D.H = 15; D.Hw = 6; D.G = 3; D.Sw = 2; D.Land = -9; D.Xm = 0; break;
			case Palace: D.H = 26; D.Hw = 11; D.G = 5; D.Sw = 5; D.Land = -19; D.Xm = 0; D.Floors = 3; break;
			case SmallPalace: D.H = 19; D.Hw = 8; D.G = 4; D.Sw = 3; D.Land = -13; D.Xm = -1; D.Floors = 3; break;
			default: D.H = 19; D.Hw = 8; D.G = 4; D.Sw = 3; D.Land = -13; D.Xm = -1; break;
			}
			D.Roof = D.Floors * 8 - 1;
			D.bTall = Style == 1;
			D.Round = Style == 2 ? 7.f : 0.f;
			D.Xf = D.H - 1 - (Style == 1 ? 4 : 2);
			P->Half = D.H;
			P->Box = D.H + 2;
			P->Top = D.Roof + 1 + (Size == Palace ? 28 : 25);
			P->Floors = D.Floors;
			P->Cells.SetNumZeroed(P->W() * P->W() * P->Top);
			P->Pad.SetNumZeroed(P->W() * P->W());
			FBuilder B(*P, D, Style);
			B.Skeleton();
			switch (Style) { case 0: B.StyleRed(); break; case 1: B.StyleGold(); break; case 2: B.StyleGreen(); break; default: B.StyleScrap(); break; }
			B.Furnish();
			PlaceTurrets(*P, Style, Size, GPal[Style].Accent, GPal[Style].Column);
			B.Prune();
			return P;
		}

		// dove stanno: per seme del mondo, con una griglia per trovarle in fretta
		struct FSiteMap
		{
			TArray<FSite> Sites;
			TMap<FIntPoint, TArray<int32, TInlineAllocator<2>>> Grid;
		};
		constexpr int32 GridCell = 64;
		FRWLock GSiteLock;
		TMap<uint32, TUniquePtr<FSiteMap>> GSites;

		const FSiteMap& SiteMap(const FGenerator& Gen)
		{
			{
				FReadScopeLock R(GSiteLock);
				if (const TUniquePtr<FSiteMap>* Hit = GSites.Find(Gen.Seed)) { return **Hit; }
			}
			const EyeConquest::FLayout& L = EyeConquest::Layout(Gen);
			TUniquePtr<FSiteMap> M = MakeUnique<FSiteMap>();
			for (int32 p = 0; p < L.Points.Num(); ++p)
			{
				const EyeConquest::FPoint& Pt = L.Points[p];
				FSite S;
				S.At = Pt.Barracks;
				S.Ground = Pt.Ground;
				S.Turn = (uint8)(FMath::RoundToInt(Pt.BarracksYaw / 90.f) % 3);
				S.Size = (uint8)SizeFor(Pt.Kind, L.Cities[Pt.City].City.Radius);
				S.Start = (uint8)L.Cities[Pt.City].StartOwner;
				M->Sites.Add(S);
				const int32 R = 34;
				for (int32 gy = FloorDiv(S.At.Y - R, GridCell); gy <= FloorDiv(S.At.Y + R, GridCell); ++gy)
				for (int32 gx = FloorDiv(S.At.X - R, GridCell); gx <= FloorDiv(S.At.X + R, GridCell); ++gx) { M->Grid.FindOrAdd(FIntPoint(gx, gy)).Add(p); }
			}
			FWriteScopeLock W(GSiteLock);
			if (const TUniquePtr<FSiteMap>* Hit = GSites.Find(Gen.Seed)) { return **Hit; }
			return *GSites.Add(Gen.Seed, MoveTemp(M));
		}

		constexpr int32 MaxPoints = 4096;
		std::atomic<uint8> GState[MaxPoints];   // 0: com'era all'inizio; se no 1 + stile + 8 se e' rasa
		std::atomic<uint32> GSerial{ 1 };
		constexpr int32 HalfOf[NumSizes] = { 15, 19, 26, 19 };
	}

	const TCHAR* PropName(uint8 Kind) { return Kind < NumProps ? GPropNames[Kind] : TEXT(""); }
	FVector3f PropSize(uint8 Kind) { return Kind < NumProps ? GPropSizes[Kind] : FVector3f::OneVector; }

	const FPlan& Plan(int32 Style, int32 Size)
	{
		Style = FMath::Clamp(Style, 0, 3);
		Size = FMath::Clamp(Size, 0, NumSizes - 1);
		FScopeLock L(&GPlanLock);
		if (!GPlans[Style][Size]) { GPlans[Style][Size] = Make(Style, Size); EyeBuildSite::SortSolid(Style, GPlans[Style][Size]->Box, GPlans[Style][Size]->Solid); }   // (costruzioni) l'ordine in cui si costruisce
		return *GPlans[Style][Size];
	}

	const TArray<FSite>& Sites(const FGenerator& Gen) { return SiteMap(Gen).Sites; }

	int32 PointAt(const FGenerator& Gen, int32 X, int32 Y, int32 Extra)
	{
		const FSiteMap& M = SiteMap(Gen);
		const TArray<int32, TInlineAllocator<2>>* In = M.Grid.Find(FIntPoint(FloorDiv(X, GridCell), FloorDiv(Y, GridCell)));
		if (!In) { return -1; }
		for (int32 p : *In)
		{
			const FSite& S = M.Sites[p];
			const int32 B = HalfOf[S.Size] + 2 + Extra;
			if (X >= S.At.X - B && X < S.At.X + B && Y >= S.At.Y - B && Y < S.At.Y + B) { return p; }
		}
		return -1;
	}

	FState StateOf(const FSite& S, int32 Point)
	{
		const uint8 V = (Point >= 0 && Point < MaxPoints) ? GState[Point].load(std::memory_order_relaxed) : 0;
		if (V == 0) { return { S.Start, false }; }
		return { (uint8)((V - 1) & 3), ((V - 1) & 8) != 0 };
	}

	void SetState(int32 Point, const FState& St)
	{
		if (Point < 0 || Point >= MaxPoints) { return; }
		GState[Point].store((uint8)(1 + (St.Style & 3) + (St.bRazed ? 8 : 0)), std::memory_order_relaxed);
		GSerial.fetch_add(1);
	}

	void Reset()
	{
		for (std::atomic<uint8>& V : GState) { V.store(0, std::memory_order_relaxed); }
		GSerial.fetch_add(1);
	}

	uint32 Serial() { return GSerial.load(); }

	uint8 Want(const FSite& S, const FPlan& P, bool bRazed, int32 X, int32 Y, int32 Z)
	{
		const FIntPoint L = S.ToLocal(X, Y);
		const int32 Lz = Z - S.Ground;
		if (!P.In(L.X, L.Y, 0)) { return 0; }
		if (Lz == -1) { return P.Pad[(L.X + P.Box) + (L.Y + P.Box) * P.W()]; }
		return bRazed ? 0 : P.Get(L.X, L.Y, Lz);
	}

	void Stamp(FStamp& St, int32 X0, int32 Y0, const FGenerator& Gen)
	{
		const FSiteMap& M = SiteMap(Gen);
		TArray<int32, TInlineAllocator<4>> Near;
		for (int32 dy : { 0, ChunkSize - 1 }) for (int32 dx : { 0, ChunkSize - 1 })
		{
			if (const TArray<int32, TInlineAllocator<2>>* In = M.Grid.Find(FIntPoint(FloorDiv(X0 + dx, GridCell), FloorDiv(Y0 + dy, GridCell)))) { for (int32 p : *In) { Near.AddUnique(p); } }
		}
		for (int32 p : Near)
		{
			const FSite& S = M.Sites[p];
			const int32 B = HalfOf[S.Size] + 2;
			const int32 Ax = FMath::Max(X0, S.At.X - B), Bx = FMath::Min(X0 + ChunkSize, S.At.X + B);
			const int32 Ay = FMath::Max(Y0, S.At.Y - B), By = FMath::Min(Y0 + ChunkSize, S.At.Y + B);
			if (Ax >= Bx || Ay >= By) { continue; }
			const FState Now = StateOf(S, p);
			const FPlan& P = Plan(Now.Style, S.Size);
			for (int32 y = Ay; y < By; ++y) for (int32 x = Ax; x < Bx; ++x)
			{
				uint8* Col = St.Out + (x - X0) + (y - Y0) * ChunkSize;
				constexpr int32 Up = ChunkSize * ChunkSize;
				const FIntPoint L = S.ToLocal(x, y);
				Col[(S.Ground - 1) * Up] = P.Pad[(L.X + P.Box) + (L.Y + P.Box) * P.W()];
				for (int32 z = S.Ground - 2; z > 0 && Col[z * Up] == 0; --z) { Col[z * Up] = ConcreteDark; }   // sotto e' sempre pieno (anche in un cratere)
				for (int32 z = S.Ground; z < WorldHeight; ++z) { Col[z * Up] = Now.bRazed ? 0 : P.Get(L.X, L.Y, z - S.Ground); }
			}
		}
	}

	int32 SizeFor(EyeConquest::EPointKind Kind, float CityRadius)
	{
		return Kind == EyeConquest::EPointKind::Fort ? SmallFort : (Kind == EyeConquest::EPointKind::District ? Quarter : (CityRadius > 380.f ? Palace : SmallPalace));
	}
	float SideOf(int32 Size) { return Size == SmallFort ? 1200.f : (Size == Palace ? 1800.f : 1420.f); }
	float RectOf(int32 Size) { return (HalfOf[FMath::Clamp(Size, 0, NumSizes - 1)] + 2.5f) * VoxelSize; }
	FVector2D ShieldOf(int32 Size) { return FVector2D((HalfOf[FMath::Clamp(Size, 0, NumSizes - 1)] + 2) * VoxelSize + 40.f, Size == Palace ? 2650.f : (Size == SmallPalace ? 2500.f : 2050.f)); }
}
