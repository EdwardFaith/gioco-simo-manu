// EYE IN THE SKY - (Claude di Manu) LA CITTA' SOTTO (EyeDeepCity.h): la caverna, la citta', la sala del risveglio, il pozzo, la base in cima.
// Tutto e' funzione del posto: ogni colonna si scrive da sola, su qualunque thread, e viene sempre uguale.
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraStamp.h"
#include "Terra/EyeTerraSculpt.h"
#include "Terra/EyeVoxelWorld.h"
#include "Misc/ScopeRWLock.h"
#include <atomic>

using namespace EyeTerra;

namespace EyeDeep
{
	namespace
	{
		FRWLock DeepLock;
		FSite DeepSite;
		std::atomic<bool> bDeepOn{ false }, bDeepPower{ false };
		thread_local bool bDeepIn = false;   // questo thread sta scrivendo la citta' di sotto: i lotti sono i suoi

		FORCEINLINE float Ns(float X, float Y) { return FMath::PerlinNoise2D(FVector2D(X, Y)); }
		/** 0 in mezzo, 1 sulla parete. */
		float Rim(float U, float V)
		{
			const float A = FMath::Abs(U) / HalfU, B = FMath::Abs(V) / HalfV;
			return FMath::Pow(FMath::Pow(A, 2.7f) + FMath::Pow(B, 2.7f), 1.f / 2.7f) * (1.f + 0.05f * Ns(U / 34.f + 7.f, V / 34.f));
		}
		float FromWell(float U, float V) { return FVector2f(U - WellU, V - WellV).Size(); }
		bool LiftHole(int32 U, int32 V) { return FMath::Abs(U - LiftU) <= 5 && FMath::Abs(V - LiftV) <= 5; }

		/** I lotti della torre e gli altri speciali: 0 un palazzo qualunque, 255 vuoto, 254 la torre, se no lo scenario. */
		uint8 Special(int32 I, int32 J)
		{
			struct FOne { int8 I, J; uint8 K; };
			static const FOne L[] = { { 1, -1, 254 }, { 2, -1, 21 }, { -1, -1, 43 }, { 1, 1, 22 }, { -3, 1, 41 }, { 0, -2, 23 }, { -2, 1, 255 }, { -2, -2, 255 }, { 2, 1, 255 }, { 1, -2, 255 }, { 3, -1, 255 }, { 3, 0, 255 }, { 2, 0, 255 }, { -1, 2, 255 }, { -4, 0, 255 }, { -4, -1, 255 }, { 0, 0, 255 } };
			for (const FOne& Q : L) { if (Q.I == I && Q.J == J) { return Q.K; } }
			return 0;
		}
		/** La torre che buca la volta (blocchi da U0, V0). */
		constexpr int32 TowU0 = 82, TowU1 = 123, TowV0 = -46, TowV1 = -5, TowH = 120;
		bool InTower(int32 U, int32 V, int32 M = 0) { return U >= TowU0 - M && U <= TowU1 + M && V >= TowV0 - M && V <= TowV1 + M; }

		/** Gli strati della parete: roccia, e a fasce le citta' schiacciate dal tempo. */
		uint8 Stratum(float U, float V, int32 Z)
		{
			const float K = (Z - Floor) / High + 0.05f * Ns(U / 40.f, V / 40.f) + 0.015f * Ns(U / 7.f, V / 7.f);
			const int32 Row = Mod(Z, 5);
			if (K < 0.07f) { return Row == 3 ? Cladding : ConcreteDark; }
			if (K > 0.24f && K < 0.32f) { return Row == 0 ? Concrete : Brick; }
			if (K > 0.45f && K < 0.50f) { return Row == 2 ? BoneRib : Dirt; }
			if (K > 0.64f && K < 0.70f) { return Row == 2 ? MarbleGold : MarbleOld; }
			if (K > 0.86f && K < 0.95f) { return Row < 2 ? RustMetal : (Row == 2 ? Steel : ScrapWall); }
			return Row == 1 ? Pebbles : (Ns(U / 19.f, Z / 9.f + V / 23.f) > 0.1f ? Rock : DarkRock);
		}

		/** Le fondamenta di sopra che pendono dalla volta: di quanto scendono, e di che cosa sono. */
		int32 HangDown(int32 U, int32 V, float R, uint8& T)
		{
			constexpr int32 Cell = 27;
			const int32 Cx = FloorDiv(U, Cell), Cy = FloorDiv(V, Cell);
			const uint32 H = Hash(Cx, Cy, 0xDEE9u);
			if (R > 0.84f || Hash01(H) > 0.46f) { return 0; }
			if (FromWell(Cx * Cell + 13.f, Cy * Cell + 13.f) < 34.f || FVector2f(Cx * Cell + 13.f - 14.f, Cy * Cell + 13.f - 14.f).Size() < 38.f || InTower(Cx * Cell + 13, Cy * Cell + 13, 16)) { return 0; }
			const int32 Hx = 5 + (int32)(Hash01(H * 3u) * 8.f), Hy = 5 + (int32)(Hash01(H * 5u) * 8.f), Dx = FMath::Abs(Mod(U, Cell) - 13), Dy = FMath::Abs(Mod(V, Cell) - 13);
			if (Dx > Hx || Dy > Hy) { return 0; }
			const int32 Dn = 4 + (int32)(Hash01(H * 7u) * 13.f);
			const bool bEdge = Dx == Hx || Dy == Hy;
			T = Hash01(H * 11u) < 0.3f ? (uint8)Brick : (uint8)ConcreteDark;
			if (Dx % 4 == 0 && Dy % 4 == 0) { T = Rebar; return Dn + 1 + (int32)(Hash01(Hash(U, V, H)) * 5.f); }   // i ferri che escono
			return bEdge ? Dn : Dn - 2;   // cave dentro: cantine rovesciate
		}

		uint8 Dim(uint8 T)
		{
			switch (T)
			{
			case Lamp: case WindowLit: case NeonRed: case NeonGreen: case NeonPink: case NeonCyan: case ScreenBlue: case ScreenPink: case Hob: return GlassDark;
			case LampShade: return Steel;
			case ConsoleLit: return Electronics;
			default: return T;
			}
		}

		// ------------------------------------------------------------ LE COSE DELLA CITTA' (nella copia di lavoro, prima della volta)
		void CityThings(FStamp& St, const FSite& S)
		{
			FSculptor K{ St, FVector3f(S.O.X, S.O.Y, 0.f), 0, 77u };
			const int32 U0 = St.X0 - S.O.X, V0 = St.Y0 - S.O.Y;
			auto At = [&](int32 U, int32 V, int32 Z, uint8 T) { St.Put(S.O.X + U, S.O.Y + V, Z, T, true); };
			for (int32 ly = 0; ly < ChunkSize; ++ly) for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				const int32 U = U0 + lx, V = V0 + ly;
				const float R = Rim(U + 0.5f, V + 0.5f);
				if (R > 1.02f) { continue; }
				// --- il canale, in mezzo al viale di traverso; sulle strade ci passano i ponti
				if (U >= 6 && U <= 21)
				{
					const bool bBridge = V >= 0 ? (V < 28 || Mod(V, 64) < 14) : Mod(V, 64) < 14;
					const bool bWater = U >= 8 && U <= 19;
					if (!bBridge)
					{
						for (int32 z = 28; z < Floor + 12; ++z) { At(U, V, z, bWater ? (z < 31 ? (uint8)DarkRock : (z == 31 ? (Ns(U / 5.f, V / 5.f) > 0.f ? (uint8)Pebbles : (uint8)Moss) : (uint8)0)) : (z < Floor ? (uint8)ConcreteDark : (uint8)0)); }
						if (!bWater && (U == 7 || U == 20)) { At(U, V, Floor, Hash01(Hash(U, V / 7, 5u)) < 0.8f ? (uint8)Rail : (uint8)0); if (Mod(V, 12) == 3) { At(U, V, Floor, Steel); At(U, V, Floor + 1, Lamp); } }
					}
					else if (bWater) { for (int32 z = 31; z < Floor - 2; ++z) { At(U, V, z, z == 31 ? (uint8)Pebbles : (uint8)0); } if (Mod(V, 64) == 0 || Mod(V, 64) == 13 || V == 27) { At(U, V, Floor, CarvedStone); if (U % 4 == 0) { At(U, V, Floor + 1, Lamp); } } }
				}
				// --- la ferrovia sospesa: attraversa il viale, e li' e' caduta
				if (U >= -127 && U <= -115 && R < 0.99f)
				{
					const int32 Dz = Floor + 18, C = U + 121;
					const float Gap = FMath::Abs(V - 15.f) - 11.f + 2.5f * Ns(U / 3.f, V / 3.f + 4.f);
					const int32 Pier = Mod(V + 10, 34);
					if (Pier <= 3 && FMath::Abs(C) <= 3 && Gap > -2.f) { for (int32 z = Floor; z < Dz - 1; ++z) { At(U, V, z, FMath::Abs(C) == 3 && z % 6 == 0 ? (uint8)Steel : (uint8)Concrete); } }
					if (Gap > 0.f)
					{
						if (Pier <= 3) { At(U, V, Dz - 1, ConcreteDark); }
						At(U, V, Dz, FMath::Abs(C) == 6 ? (uint8)Steel : (uint8)ConcreteDark);
						if (FMath::Abs(C) == 2) { At(U, V, Dz + 1, Rail); }
						else if (Mod(V, 4) == 0 && FMath::Abs(C) < 4) { At(U, V, Dz + 1, Plank); }
						else if (FMath::Abs(C) == 6) { At(U, V, Dz + 1, Steel); if (Mod(V, 6) == 0) { At(U, V, Dz + 2, Mod(V, 18) == 0 ? (uint8)Lamp : (uint8)Steel); } }
					}
					else if (Gap > -4.f && Mod(C, 3) == 0) { At(U, V, Dz, Rebar); }
				}
				// --- le macerie, l'erba e gli alberi sotto il pozzo: l'unico posto dove e' cresciuto qualcosa
				if (const float Dm = FVector2f(U - 204.f, V - 17.f).Size(); Dm < 24.f && !LiftHole(U, V))
				{
					const int32 H = FMath::RoundToInt(6.5f * FMath::Square(FMath::Max(0.f, 1.f - Dm / 21.f)) * 1.6f + 1.2f * Ns(U / 4.f, V / 4.f));
					for (int32 z = Floor - 1; z < Floor + H; ++z) { At(U, V, z, z == Floor + H - 1 ? (Ns(U / 6.f, V / 6.f) > -0.25f ? (uint8)Moss : (uint8)Rubble) : (z % 3 ? (uint8)Dirt : (uint8)Rubble)); }
				}
				// --- il parcheggio murato dalla frana, e il selciato attorno al gasometro
				if (U >= RampU - 13 && U <= RampU + 13 && V >= 150 && V < 168)
				{
					const int32 C = FMath::Abs(U - RampU);
					for (int32 z = Floor - 1; z < Floor + 13; ++z)
					{
						const bool bGate = C <= 5 && z >= Floor && z < Floor + 7;
						uint8 T = bGate ? (uint8)0 : (z == Floor + 12 || C == 13 ? (uint8)Concrete : (V == 150 && z > Floor + 7 && z < Floor + 11 && C < 11 ? (uint8)Cladding : (uint8)ConcreteDark));
						if (z == Floor - 1) { T = V < 152 || C > 5 ? (uint8)Concrete : (uint8)Asphalt; }
						if (V == 150 && (C == 6 || z == Floor + 7) && C <= 6 && z >= Floor && z <= Floor + 7) { T = Hazard; }
						At(U, V, z, T);
					}
				}
			}
			// --- la carrozza che pende sul viale, col muso per terra, e le due rimaste sul binario
			{
				auto Car = [&](const V3& A, const V3& B)   // la linea del pavimento, da un capo all'altro
				{
					const V3 X = (B - A).GetSafeNormal(), Y(1.f, 0.f, 0.f), Z = X ^ Y;
					const float Ln = (B - A).Size();
					const V3 Zu = Z.Z < 0.f ? -Z : Z;
					K.Vol(V3::Min(A, B) - V3(5.f, 8.f, 8.f), V3::Max(A, B) + V3(5.f, 8.f, 9.f), [&](const V3& P) -> uint8
					{
						const V3 D = P - A;
						const float a = D | X, w = FMath::Abs(D | Y), h = D | Zu;
						if (a < 0.f || a > Ln || w > 3.4f || h < 0.f || h > 6.4f) { return 0; }
						const bool bSkin = a < 1.1f || a > Ln - 1.1f || w > 2.4f || h < 1.1f || h > 5.4f;
						if (!bSkin) { return FSculptor::Dig; }
						if (h > 5.4f) { return w > 2.6f ? (uint8)0 : (uint8)Steel; }
						if (h < 1.1f) { return RustMetal; }
						const int32 Bay = (int32)FMath::Floor(a / 1.f) % 8;
						if (h > 2.6f && h < 4.7f && Bay != 0 && Bay != 4) { return w > 2.4f ? (Bay == 2 || Bay == 6 ? (uint8)GlassDark : (uint8)WindowLit) : (uint8)GlassDark; }
						if (w > 2.4f && (Bay == 4) && h > 1.1f && h < 4.7f && a > 9.f && a < 14.f) { return FSculptor::Dig; }   // la porta
						return h > 1.6f && h < 2.6f ? (uint8)ScrapWall : (uint8)Hull;
					});
				};
				Car(V3(-120.5f, 30.f, Floor + 20.f), V3(-120.5f, 7.f, Floor + 1.f));
				Car(V3(-120.5f, 33.f, Floor + 20.f), V3(-120.5f, 60.f, Floor + 20.f));
				Car(V3(-120.5f, 63.f, Floor + 20.f), V3(-120.5f, 90.f, Floor + 20.f));
				Car(V3(-120.5f, -30.f, Floor + 20.f), V3(-120.5f, -57.f, Floor + 20.f));
			}
			// --- i piloni: quattro colonne immense, dal selciato alla volta
			for (const FIntPoint& P : { FIntPoint(-89, 103), FIntPoint(-89, -89), FIntPoint(167, 103), FIntPoint(103, -89) })
			{
				const float Zt = Ceil(P.X, P.Y) + 3.f;
				K.Turned(P.X + 0.5f, P.Y + 0.5f, 15.f, (float)Floor - 1.f, Zt, [&](const V3& L, float D, float A) -> uint8
				{
					const float Up = (L.Z - Floor) / (Zt - Floor), Rr = 7.2f + 7.f * FMath::Pow(FMath::Max(0.f, Up - 0.72f) / 0.28f, 2.2f) + 3.f * FMath::Square(FMath::Max(0.f, 1.f - (L.Z - Floor) / 7.f));
					if (D > Rr) { return 0; }
					const int32 Z = FMath::FloorToInt(L.Z) - Floor;
					if (D > Rr - 1.2f && (Z == 12 || Z == 40)) { return FMath::Fmod(A + 7.f, 0.52f) < 0.26f ? (uint8)Lamp : (uint8)Steel; }
					if (D > Rr - 1.2f && Z % 14 == 0) { return Steel; }
					if (D > Rr - 1.2f && FMath::Abs(FMath::Fmod(A + 7.f, 0.785f) - 0.39f) < 0.07f) { return ConcreteDark; }
					return D > Rr - 2.2f ? (uint8)Concrete : (uint8)ConcreteDark;
				});
			}
			// --- IL SOLE FINTO: l'anello di lampade appeso sopra l'incrocio
			{
				const V3 C(14.f, 14.f, Floor + 72.f);
				K.RingFn(C, 21.f, 1.9f, V3(1, 0, 0), V3(0, 1, 0), [&](float F, const V3& P) -> uint8 { return P.Z < C.Z - 0.4f ? (FMath::Fmod(F * 24.f, 1.f) < 0.72f ? (uint8)Lamp : (uint8)Steel) : (uint8)Steel; });
				K.RingFn(C, 11.f, 1.1f, V3(1, 0, 0), V3(0, 1, 0), [&](float F, const V3& P) -> uint8 { return P.Z < C.Z ? (uint8)Lamp : (uint8)Steel; });
				for (int32 a = 0; a < 6; ++a) { const float A = a * PI / 3.f; const V3 E(FMath::Cos(A) * 21.f, FMath::Sin(A) * 21.f, 0.f); K.Cap(C + E, C + E * 0.5f, 0.8f, 0.8f, Steel); K.Cap(C + E, C + E * 0.35f + V3(0, 0, 30.f), 0.72f, 0.72f, Cable); }
			}
			// --- le luminarie del viale: due pali e il filo coi lampioncini, com'era la sera prima
			for (int32 i = -6; i <= 5; ++i)
			{
				const int32 U = i * 32 + 6;
				if (FMath::Abs(U - 14) < 16 || FMath::Abs(U + 121) < 12 || FMath::Abs(U - LiftU) < 30) { continue; }
				if (S.O.X + U < St.X0 || S.O.X + U >= St.X0 + ChunkSize) { continue; }
				for (int32 V : { 1, 26 }) { for (int32 z = Floor; z < Floor + 15; ++z) { At(U, V, z, CarvedIron); } At(U, V, Floor + 15, Lamp); }
				for (int32 V = 2; V < 26; ++V)
				{
					const float F = (V - 1.f) / 25.f;
					const int32 Z = Floor + 14 - FMath::RoundToInt(4.5f * 4.f * F * (1.f - F));
					At(U, V, Z, Cable);
					if (V % 5 == 3) { At(U, V, Z - 1, i % 3 == 0 ? (uint8)Lamp : (V % 2 ? (uint8)NeonPink : (uint8)NeonCyan)); }
				}
			}
			// --- il gasometro
			K.EllFn(V3(GasU, GasV, Floor + 10.f), V3(7.f, 7.f, 7.f), [&](const V3& P, float Q) -> uint8 { return Q < 0.82f ? FSculptor::Dig : (FMath::Abs(P.Z - Floor - 10.f) < 1.f ? (uint8)Hazard : (FMath::Abs(P.X - GasU) < 0.8f || FMath::Abs(P.Y - GasV) < 0.8f ? (uint8)Steel : (uint8)RustMetal)); });
			for (int32 k = 0; k < 6; ++k) { const float A = k * PI / 3.f; K.Cap(V3(GasU + FMath::Cos(A) * 7.5f, GasV + FMath::Sin(A) * 7.5f, Floor - 1.f), V3(GasU + FMath::Cos(A) * 6.6f, GasV + FMath::Sin(A) * 6.6f, Floor + 10.f), 0.8f, 0.8f, Steel); }
			K.Box(V3(RampU + 6.f, 151.f, Floor + 1.f), V3(GasU - 5.f, 152.f, Floor + 2.f), Pipe);
			// --- gli alberi sotto il pozzo
			for (const V3& T : { V3(206.f, 20.f, 9.f), V3(212.f, 9.f, 7.f), V3(200.f, 28.f, 6.f) })
			{
				const V3 B(T.X, T.Y, Floor + 2.f);
				K.Cap(B, B + V3(0.8f, 0.5f, T.Z), 1.1f, 0.8f, Bark);
				for (int32 k = 0; k < 4; ++k) { const float A = k * 1.7f + T.X; K.EllFn(B + V3(FMath::Cos(A) * 2.8f, FMath::Sin(A) * 2.8f, T.Z + 1.f + (k % 2)), V3(3.f, 3.f, 2.2f), [&](const V3& P, float Q) -> uint8 { return Hash01(Hash3((int32)P.X, (int32)P.Y, (int32)P.Z, 91u)) < 0.72f ? (uint8)LeafDark : (uint8)0; }); }
			}
		}

		/** Radici e cavi che pendono dalla volta. */
		void Hangers(FStamp& St, const FSite& S)
		{
			constexpr int32 Cell = 15;
			const int32 U0 = St.X0 - S.O.X, V0 = St.Y0 - S.O.Y;
			for (int32 cy = FloorDiv(V0 - 8, Cell); cy <= FloorDiv(V0 + ChunkSize + 8, Cell); ++cy) for (int32 cx = FloorDiv(U0 - 8, Cell); cx <= FloorDiv(U0 + ChunkSize + 8, Cell); ++cx)
			{
				const uint32 H = Hash(cx, cy, 0x4007u);
				if (Hash01(H) > 0.42f) { continue; }
				const float U = cx * Cell + 2.f + Hash01(H * 3u) * 11.f, V = cy * Cell + 2.f + Hash01(H * 5u) * 11.f;
				if (Rim(U, V) > 0.9f || FromWell(U, V) < 20.f || InTower((int32)U, (int32)V, 6)) { continue; }
				const float Z = Ceil(U, V) + 1.f, L = 7.f + Hash01(H * 7u) * 20.f;
				const FVector A(S.O.X + U, S.O.Y + V, Z);
				if (Hash01(H * 11u) < 0.55f)
				{
					const FVector B = A + FVector((Hash01(H * 13u) - 0.5f) * 6.f, (Hash01(H * 17u) - 0.5f) * 6.f, -L);
					St.Line(A, B, 0.5f, Bark); St.Line(FMath::Lerp(A, B, 0.45f), FMath::Lerp(A, B, 0.45f) + FVector((Hash01(H * 19u) - 0.5f) * 8.f, (Hash01(H * 23u) - 0.5f) * 8.f, -L * 0.4f), 0.4f, Bark);
				}
				else { St.Line(A, A - FVector(0.f, 0.f, L), 0.4f, Cable); if (Hash01(H * 29u) < 0.4f) { St.Put((int32)A.X, (int32)A.Y, (int32)(A.Z - L) - 1, Lamp, true); } }
			}
		}

		// ------------------------------------------------------------ LA SALA DEL RISVEGLIO, il controllo, la terrazza, la scala
		void HallColumn(uint8* Col, int32 X, int32 Y)
		{
			auto Put = [Col](int32 Z, uint8 T) { Col[(StoryZ + Z) * ChunkSize * ChunkSize] = T; };
			const int32 Ay = FMath::Abs(Y);
			const uint32 Hc = Hash(X, Y, 0x5A1Au);
			if (X >= -2 && X <= HallX + 2 && Ay <= HallY + 2)
			{
				const bool bIn = X >= 0 && X <= HallX && Ay <= HallY;
				if (!bIn)
				{
					const int32 Along = X < 0 || X > HallX ? Y : X;
					for (int32 z = -2; z <= NaveH + 1; ++z)
					{
						uint8 T = Mod(Along, 8) == 4 ? (uint8)Steel : (z == AisleH || z == NaveH - 1 ? (uint8)Steel : (z == 0 || z == 1 ? (uint8)ConcreteDark : (Mod(z, 4) == 3 ? (uint8)Concrete : (uint8)Cladding)));
						// la porta: crollata
						if (X > HallX && Ay <= DoorY && z >= 0 && z < DoorH) { T = Hash01(Hash3(X, Y / 2, z / 2, 9u)) < 0.55f ? (uint8)Rubble : (Hash01(Hash3(X, Y, z, 10u)) < 0.18f ? (uint8)Rebar : (uint8)ConcreteDark); }
						else if (X > HallX && Ay <= DoorY + 1 && z >= -1 && z <= DoorH) { T = Hazard; }
						Put(z, T);
					}
				}
				else
				{
					const bool bNave = Ay <= NaveY;
					Put(-2, Concrete);
					Put(-1, bNave && Ay <= 1 ? (Mod(X, 4) == 0 ? (uint8)Steel : (uint8)ConcreteDark) : (Ay == 2 ? (uint8)Tile : (Hash01(Hc) < 0.07f ? (uint8)Concrete : (uint8)TileWhite)));
					for (int32 z = 0; z < NaveH; ++z) { Put(z, 0); }
					Put(NaveH, ConcreteDark); Put(NaveH + 1, ConcreteDark);
					if (!bNave)
					{
						const bool bStair = Y >= 12 && Y <= 13 && X >= 1 && X <= 8;
						Put(AisleH, bStair ? (uint8)0 : (Ay == NaveY + 1 ? (uint8)Steel : (Mod(X, 3) == 0 ? (uint8)RustMetal : (uint8)Steel)));
						if (Ay == NaveY + 1) { Put(AisleH + 1, Mod(X, 11) == 6 ? (uint8)0 : (uint8)Rail); }
						if (bStair && X <= 7) { Put(X - 1, RustMetal); if (X > 2) { Put(X - 2, Steel); } }
						Put(NaveH - 1, Mod(X, 6) == 5 ? (uint8)Steel : (uint8)ConcreteDark);
						if (Ay == HallY) { Put(AisleH - 1, Pipe); Put(NaveH - 2, Pipe); if (Mod(X, 8) == 0) { Put(3, NeonRed); Put(AisleH + 4, NeonRed); } }
					}
					else
					{
						if (Mod(X, 6) == 5) { Put(NaveH - 1, Steel); if (Ay >= 5) { Put(NaveH - 2, Steel); } if (Ay == 6) { Put(NaveH - 3, Steel); } }   // le capriate
						if (Ay == NaveY && Mod(X, 6) != 5) { Put(NaveH - 2, Pipe); }
						if (Y == 0 && Mod(X, 6) != 5) { Put(NaveH - 1, Cable); }
						// i cavi strappati che pendono
						if (Hash01(Hc * 3u) < 0.05f) { const int32 N = 2 + (int32)(Hash01(Hc * 7u) * 5.f); for (int32 z = 0; z < N; ++z) { Put(NaveH - 1 - z, Cable); } }
					}
					if (Ay == NaveY + 1 && Mod(X, 8) == 4) { for (int32 z = 0; z < NaveH; ++z) { Put(z, z == 3 || z == AisleH + 4 ? (uint8)Hazard : (uint8)Steel); } }
					if (X == HallX && Ay <= DoorY && Hash01(Hc) < 0.6f) { Put(0, Rubble); if (Ay == 0 && Hash01(Hc * 5u) < 0.5f) { Put(1, ConcreteDark); } }
				}
			}
			else if (X >= CtrX0 && X <= TerX0 - 1 && Ay <= CtrY + 2)
			{
				const bool bIn = X <= CtrX1 && Ay <= CtrY;
				for (int32 z = -2; z <= CtrH + 1; ++z)
				{
					uint8 T;
					if (bIn && z >= 0 && z < CtrH) { T = 0; }
					else if (z < 0) { T = z == -1 ? (Mod(X, 5) == 0 || Mod(Y, 5) == 0 ? (uint8)ConcreteDark : (uint8)Tile) : (uint8)Concrete; }
					else if (z >= CtrH) { T = Mod(X, 4) == 0 ? (uint8)Steel : (uint8)ConcreteDark; if (z == CtrH && bIn && Mod(X, 5) == 2 && (Ay == 3 || Ay == 4)) { T = GlassDark; } }
					else { T = Mod(X > CtrX1 ? Y : X, 6) == 0 ? (uint8)Steel : (uint8)ConcreteDark; }
					// il finestrone sulla citta': le serrande sono giu' finche' non torna la corrente (le alza la storia)
					if (X > CtrX1 && Ay <= CtrY - 1 && z >= 0 && z < CtrH - 1) { T = X == CtrX1 + 1 ? (z == 0 && Ay > 1 ? (uint8)ConcreteDark : (z % 2 ? (uint8)RustMetal : (uint8)Steel)) : (uint8)0; }
					Put(z, T);
				}
				if (bIn)
				{
					// il muro degli schermi morti, i banchi, gli armadi del quadro
					if (Y == -CtrY && X >= CtrX0 + 2 && X <= CtrX1 - 2) { for (int32 z = 2; z <= 5; ++z) { Put(z, X % 5 == 0 ? (uint8)Steel : (uint8)GlassDark); } Put(0, Steel); Put(1, Electronics); }
					if (X == 53 && Ay >= 3 && Ay <= 8) { Put(0, Steel); Put(1, Ay % 3 == 0 ? (uint8)Electronics : (uint8)Steel); }
					if (X == 48 && Ay >= 4 && Ay <= 7) { Put(0, Steel); Put(1, Electronics); }
					if (Y == CtrY && (X == 45 || X == 46 || X == 54 || X == 55)) { for (int32 z = 0; z < 4; ++z) { Put(z, z == 2 ? (uint8)Electronics : (uint8)Steel); } }
				}
			}
			else if (X >= TerX0 && X <= TerX1 && Ay <= TerY)
			{
				const bool bEdge = X == TerX1 || Ay == TerY;
				for (int32 z = 0; z < 7; ++z) { Put(z, 0); }
				Put(-1, bEdge ? (uint8)Steel : (Mod(X, 6) == 0 || Mod(Y, 6) == 0 ? (uint8)ConcreteDark : (uint8)Concrete)); Put(-2, Mod(X, 6) == 0 || bEdge ? (uint8)Steel : (uint8)ConcreteDark);
				if (bEdge && !(Y == TerY && X >= StairX - 1 && X <= StairX + 1) && !(X == TerX1 && Y >= -5 && Y <= -3)) { Put(0, Steel); if (Mod(X + Y, 4) == 0) { Put(1, Steel); } else { Put(1, Rail); } }
				if ((X == TerX1 - 2 || X == TerX1 - 1) && (Ay == TerY - 2 || Ay == TerY - 1)) { for (int32 z = -24; z < -2; ++z) { Put(z, Mod(z, 6) == 0 ? (uint8)Steel : (uint8)Concrete); } }
			}
			if (X >= StairX && X < StairX + 24 && Y >= StairY && Y <= StairY + 3)
			{
				const int32 K = X - StairX;
				if (Y == StairY + 3) { Put(-1 - K, Steel); Put(-K, Rail); for (int32 z = 1; z < 6; ++z) { Put(z - K, 0); } if (Mod(X, 6) == 0) { Put(-K, Steel); Put(1 - K, Steel); } }
				else { Put(-2 - K, Steel); Put(-1 - K, RustMetal); for (int32 z = 0; z < 7; ++z) { Put(z - K, 0); } }
				if (Mod(X, 8) == 7) { for (int32 z = -24; z < -2 - K; ++z) { if (Y == StairY || Y == StairY + 3) { Put(z, Steel); } } }
			}
		}

		// ------------------------------------------------------------ IL POZZO, la gru, la base in cima
		void WellColumn(uint8* Col, int32 U, int32 V)
		{
			auto Put = [Col](int32 Z, uint8 T) { Col[Z * ChunkSize * ChunkSize] = T; };
			const float D = FromWell(U + 0.5f, V + 0.5f);
			const bool bLift = LiftHole(U, V);
			const int32 Zc = FMath::FloorToInt(Ceil(U + 0.5f, V + 0.5f)) - 3;
			if (D < WellR || bLift) { for (int32 z = Zc; z < WorldHeight - 1; ++z) { Put(z, 0); } }
			else if (D < WellR + 2.4f || (FMath::Abs(U - LiftU) <= 7 && FMath::Abs(V - LiftV) <= 7 && D < WellR + 8.f))
			{
				for (int32 z = Zc - 2; z < Top; ++z) { Put(z, Mod(z, 9) == 0 ? (uint8)Steel : ((U == WellU || V == WellV) && Mod(z, 18) == 6 ? (uint8)NeonRed : (uint8)Concrete)); }
				if (D < WellR + 2.4f) { Put(Top - 1, Hazard); }
			}
			// il traliccio dell'ascensore, dal selciato fin sopra la base
			const int32 Lx = U - LiftU, Ly = V - LiftV;
			if (FMath::Abs(Lx) == 4 && FMath::Abs(Ly) == 4) { for (int32 z = Floor - 1; z < Top + 11; ++z) { Put(z, Steel); } if (Lx < 0) { for (int32 z = Floor + 12; z < Top; z += 24) { Put(z, NeonRed); } } }
			else if (FMath::Max(FMath::Abs(Lx), FMath::Abs(Ly)) == 4)
			{
				const int32 A = FMath::Abs(Lx) == 4 ? Ly : Lx;
				for (int32 z = Floor + 7; z < Top - 1; ++z) { const int32 K = Mod(z, 9); if (K == 0 || (K < 8 && FMath::Abs(A) <= 3 && (((z / 9) & 1) ? A : -A) == K - 4)) { Put(z, K == 0 ? (uint8)Steel : (uint8)RustMetal); } }
				Put(Top + 10, Steel);
			}
			else if (FMath::Max(FMath::Abs(Lx), FMath::Abs(Ly)) < 4) { for (int32 z = Floor; z < Top + 10; ++z) { Put(z, 0); } Put(Floor - 1, Steel); Put(Top + 10, Lx == 0 || Ly == 0 ? (uint8)Steel : (uint8)0); }
		}

		void BaseColumn(uint8* Col, int32 U, int32 V)
		{
			auto Get = [Col](int32 Z) -> uint8& { return Col[Z * ChunkSize * ChunkSize]; };
			auto Put = [Col](int32 Z, uint8 T) { Col[(Top + Z) * ChunkSize * ChunkSize] = T; };
			const uint32 H = Hash(U, V, 0xBA5Eu);
			const bool bHole = FromWell(U + 0.5f, V + 0.5f) < WellR || LiftHole(U, V);
			const float Dp = FVector2f(U + 0.5f - PadU, V + 0.5f - PadV).Size(), Ns2 = Ns(U / 9.f, V / 9.f);
			if (!bHole)
			{
				for (int32 z = Top - 16; z < Top; ++z) { if (!Get(z)) { Get(z) = Dirt; } }
				for (int32 z = 0; z < 34; ++z) { Put(z, 0); }
				uint8 T = Ns2 > 0.32f ? (uint8)AshSnow : (Ns2 > 0.22f ? (uint8)Rubble : (Mod(U, 8) == 0 || Mod(V, 8) == 0 ? (uint8)ConcreteDark : (uint8)Concrete));
				if (FromWell(U + 0.5f, V + 0.5f) < WellR + 2.4f) { T = Hazard; }
				if (Dp < 12.f) { T = Dp > 10.6f ? (uint8)Hazard : (Dp > 7.f && Dp < 8.f ? (uint8)Marble : (uint8)ConcreteDark); if (Dp > 9.f && Dp < 10.2f && (FMath::Abs(U - PadU) < 1 || FMath::Abs(V - PadV) < 1 || FMath::Abs(FMath::Abs(U - PadU) - FMath::Abs(V - PadV)) < 1)) { T = Lamp; } }
				Put(-1, T);
			}
			// il muro di cinta, coi varchi
			const bool bX = U == BaseU0 || U == BaseU1, bY = V == BaseV0 || V == BaseV1;
			if (bX || bY)
			{
				const int32 A = bX ? V : U;
				const bool bGate = (bX && FMath::Abs(V - WellV) <= (U == BaseU0 ? 3 : 7)) || (V == BaseV1 && U >= 224 && U <= 230);
				if (!bGate)
				{
					const bool bPost = Mod(A, 8) == 0;
					for (int32 z = 0; z < (bPost ? 6 : 4); ++z) { Put(z, bPost ? (z == 5 ? (uint8)(Mod(A, 24) == 0 ? NeonRed : Steel) : (uint8)ConcreteDark) : (Hash01(Hash(A / 3, z / 2, bX ? 3u : 4u)) < 0.6f ? (uint8)ScrapWall : (uint8)RustMetal)); }
				}
				else if (bX && U == BaseU0 && FMath::Abs(V - WellV) == 3) { for (int32 z = 0; z < 8; ++z) { Put(z, z == 7 ? (uint8)Lamp : (uint8)Steel); } }
				if (bX && U == BaseU0 && FMath::Abs(V - WellV) <= 3) { Put(6, Hazard); }
			}
			// le due torrette di guardia
			for (const FIntPoint& C : { FIntPoint(BaseU0 + 6, BaseV0 + 6), FIntPoint(BaseU1 - 7, BaseV1 - 7) })
			{
				const int32 X = U - C.X, Y = V - C.Y, M = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
				if (M > 3) { continue; }
				if (FMath::Abs(X) == 2 && FMath::Abs(Y) == 2) { for (int32 z = 0; z < 8; ++z) { Put(z, Steel); } }
				Put(8, ConcreteDark); Put(13, RustMetal);
				if (M == 3) { Put(9, ScrapWall); for (int32 z = 10; z < 13; ++z) { Put(z, FMath::Abs(X) == 3 && FMath::Abs(Y) == 3 ? (uint8)Steel : (uint8)0); } }
				if (X == 0 && Y == 0) { Put(12, Lamp); for (int32 z = 14; z < 18; ++z) { Put(z, z == 17 ? (uint8)NeonRed : (uint8)Steel); } }
				if (X == -3 && Y == 0) { for (int32 z = 0; z < 9; ++z) { if (z % 2 == 0) { Put(z, Steel); } } }
			}
			// il generatore: il bunker, la porta verso il pozzo, il cuore acceso
			{
				const int32 X = U - GenU, Y = V - GenV, M = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
				if (M <= 6)
				{
					for (int32 z = 0; z < 7; ++z) { const bool bDoor = Y == -6 && FMath::Abs(X) <= 1 && z < 4; if (M == 6 && !bDoor) { Put(z, FMath::Abs(X) == 6 && FMath::Abs(Y) == 6 ? (uint8)Steel : (z == 5 && Mod(X + Y, 3) == 0 ? (uint8)GlassDark : (z < 2 ? (uint8)Concrete : (uint8)ConcreteDark))); } }
					Put(7, M == 6 ? (uint8)Hazard : (uint8)Steel); if (M == 4 && X == Y) { Put(6, Lamp); }
					if (M <= 1) { for (int32 z = 0; z < 7; ++z) { Put(z, M == 0 ? (uint8)NeonRed : (z % 2 ? (uint8)NeonRed : (uint8)Electronics)); } }
					if (M == 3 && (X == 0 || Y == 0)) { Put(0, Steel); Put(1, ConsoleLit); }
					if (M == 2 && (FMath::Abs(X) == 2 && FMath::Abs(Y) == 2)) { for (int32 z = 0; z < 7; ++z) { Put(z, Pipe); } }
				}
			}
			// l'antenna: quattro gambe e il traliccio che si stringe
			{
				const int32 X = FMath::Abs(U - AntU), Y = FMath::Abs(V - AntV);
				for (int32 z = 0; z < 32; ++z)
				{
					const int32 W = z < 10 ? 3 : (z < 20 ? 2 : (z < 28 ? 1 : 0));
					if (X > W || Y > W) { continue; }
					if (X == W && Y == W) { Put(z, z == 31 ? (uint8)NeonRed : (uint8)Steel); }
					else if ((X == W || Y == W) && Mod(z, 5) == 4) { Put(z, RustMetal); }
				}
				if (FMath::Max(X, Y) <= 1) { Put(0, Electronics); Put(1, ConsoleLit); }
			}
			// il serbatoio sdraiato
			if (U >= TankU - 7 && U <= TankU + 7)
			{
				const float Y = V + 0.5f - TankV;
				for (int32 z = 0; z < 8; ++z) { if (FVector2f(Y, z + 0.5f - 4.f).Size() < 3.6f) { Put(z, FMath::Abs(U - TankU) == 7 ? (uint8)Hazard : (Mod(U, 4) == 0 ? (uint8)Steel : (uint8)RustMetal)); } }
				if (FMath::Abs(U - TankU) == 5 && FMath::Abs(Y) < 4.f && Get(Top) == 0) { Put(0, Steel); }
			}
			// le baracche: due container coi letti
			for (int32 k = 0; k < 2; ++k)
			{
				const int32 X = U - 163, Y = V - (-24 + k * 12);
				if (X < 0 || X > 14 || Y < 0 || Y > 7) { continue; }
				const bool bW = X == 0 || X == 14 || Y == 0 || Y == 7;
				for (int32 z = 0; z < 5; ++z) { const bool bDoor = X == 14 && (Y == 3 || Y == 4) && z < 4, bWin = (Y == 0 || Y == 7) && Mod(X, 5) == 2 && (z == 2 || z == 3); if (bW && !bDoor) { Put(z, bWin ? (uint8)WindowLit : (Mod(X + Y, 4) == 0 ? (uint8)RustMetal : (uint8)ScrapWall)); } }
				Put(5, RustMetal); if (!bW && X % 4 == 2 && (Y == 1 || Y == 6)) { Put(0, Cloth); } if (X == 7 && Y == 3) { Put(4, Lamp); }
			}
			// i sacchi attorno al pozzo, i pali della luce
			if (const float Dw = FromWell(U + 0.5f, V + 0.5f); Dw > WellR + 5.f && Dw < WellR + 6.2f && V > WellV + 8 && !LiftHole(U, V)) { Put(0, Cloth); if (Mod(U + V, 3)) { Put(1, Cloth); } }
			for (const FIntPoint& C : { FIntPoint(180, 34), FIntPoint(226, -6), FIntPoint(230, 38), FIntPoint(188, -14) }) { if (U == C.X && V == C.Y) { for (int32 z = 0; z < 9; ++z) { Put(z, z == 8 ? (uint8)Lamp : (uint8)Steel); } } }
		}

		/** Gli squarci della rampa verso la citta': ai primi tre piani il muro e' venuto giu', e si guarda dall'alto. */
		void RampView(uint8* Col, int32 U, int32 V)
		{
			const float X = U + 0.5f - RampU;
			if (V >= RampV - 8 || V < RampV - RampR - 13 || FMath::Abs(X) > 9.f) { return; }
			for (int32 k = 1; k <= 3; ++k)
			{
				const float Wd = 5.6f - k * 0.3f + 1.6f * Ns(V / 3.f + k * 9.f, k * 5.f), Mid = Floor + 16.f * k + 3.6f + 0.6f * Ns(U / 3.f, V / 4.f + k), Hh = 3.3f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(X / Wd)));
				if (Hh <= 0.f) { continue; }
				for (int32 z = FMath::CeilToInt(Mid - Hh); z <= FMath::FloorToInt(Mid + Hh); ++z)
				{
					if (z < Floor + 16 * k + 1) { continue; }   // resta un muretto
					const bool bIron = z >= FMath::FloorToInt(Mid + Hh) - 1 && Mod(U, 3) == 0 && V > RampV - RampR - 4;
					Col[z * ChunkSize * ChunkSize] = bIron ? (uint8)Rebar : (uint8)0;
				}
			}
		}

		/** La rampa del parcheggio: una chiocciola larga cinque metri che sale per 60 metri nella roccia. */
		void RampColumn(uint8* Col, int32 U, int32 V)
		{
			auto Put = [Col](int32 Z, uint8 T) { if (Z > 1 && Z < WorldHeight - 1) { Col[Z * ChunkSize * ChunkSize] = T; } };
			const float X = U + 0.5f - RampU, Y = V + 0.5f - RampV, D = FMath::Sqrt(X * X + Y * Y);
			constexpr float Rise = 16.f;
			// il corridoio d'entrata, dalla citta' alla chiocciola; in mezzo la frana
			if (FMath::Abs(X) <= 5.5f && V >= 151 && Y < 0.f && D > 6.f)
			{
				for (int32 z = Floor; z < Floor + 7; ++z)
				{
					uint8 T = 0;
					if (V >= 153 && V <= 160) { const uint32 Q = Hash3(U / 2, V / 2, z / 2, 0xF4A4u); const float Hh = 7.5f - FMath::Abs(V - 156.5f) * 0.7f + Ns(U / 3.f, V / 3.f); if (z - Floor < Hh) { T = Hash01(Q) < 0.5f ? (uint8)Rubble : (Hash01(Q * 3u) < 0.4f ? (uint8)ConcreteDark : (Hash01(Q * 5u) < 0.2f ? (uint8)Rebar : (uint8)Dirt)); } }
					Put(z, T);
				}
				Put(Floor - 1, Asphalt);
			}
			if (D > RampR + 2.f) { RampView(Col, U, V); return; }
			const float A = FMath::Frac(FMath::Atan2(X, -Y) / (2.f * PI) + 1.f);   // 0 all'entrata, poi in tondo
			if (D > RampR)
			{
				// una linea di luce sale con la rampa e cambia colore a ogni piano; a pezzi, perche' da allora non l'ha cambiata nessuno
				static const uint8 Line[] = { Lamp, NeonCyan, NeonPink, Lamp, NeonGreen, NeonRed, NeonCyan, Lamp };
				for (int32 z = Floor - 2; z < Top; ++z)
				{
					if (FMath::Abs(X) <= 5.5f && Y < 0.f && z >= Floor && z < Floor + 7) { continue; }
					uint8 T = Mod(z, 8) == 0 ? (uint8)ConcreteDark : (uint8)Concrete;
					if (z >= Floor && D < RampR + 1.2f)
					{
						const float Tn = (z - Floor) / Rise - A; const int32 k = FMath::FloorToInt(Tn), Rel = FMath::FloorToInt((Tn - k) * Rise);
						if (k >= 0 && k < 8 && Rel == 5) { T = Hash01(Hash(FMath::FloorToInt(A * 22.f), k, 0x11AEu)) < 0.62f ? Line[k] : (uint8)Steel; }
						else if (k >= 0 && k < 8 && Rel <= 1) { T = Mod(FMath::FloorToInt(A * 94.f), 6) < 3 ? (uint8)Hazard : (uint8)ConcreteDark; }
					}
					Put(z, T);
				}
				RampView(Col, U, V);
				return;
			}
			if (D < 4.5f) { for (int32 z = Floor - 2; z < Top + 3; ++z) { Put(z, D > 3.3f && Mod(z, 8) == 5 ? (uint8)Lamp : (uint8)ConcreteDark); } return; }
			for (int32 z = Floor - 1; z < Top + 14; ++z) { Put(z, 0); }
			for (int32 k = 0; k < 8; ++k)   // l'ultimo giro esce all'aperto: un nono farebbe da coperchio
			{
				const int32 H = FMath::Min(Floor + FMath::FloorToInt(Rise * (k + A)), Top);
				const uint8 T = D > RampR - 1.2f || D < 5.7f ? (uint8)Hazard : (Mod(FMath::FloorToInt(A * 48.f), 4) == 0 && D > 9.4f && D < 10.6f ? (uint8)Concrete : (uint8)Asphalt);
				Put(H - 1, T); if (H - 2 > Floor - 1) { Put(H - 2, ConcreteDark); } if (H - 3 > Floor) { Put(H - 3, ConcreteDark); }
				if (H >= Top) { break; }
			}
		}
	}

	// ------------------------------------------------------------------------------------------------------------------------------
	bool Get(FSite& Out) { if (!bDeepOn.load()) { return false; } FReadScopeLock L(DeepLock); Out = DeepSite; return Out.bOn; }
	void Set(const FIntPoint& O) { FWriteScopeLock L(DeepLock); DeepSite.O = O; DeepSite.bOn = true; bDeepPower = false; bDeepOn = true; }
	void Clear() { if (!bDeepOn.load()) { return; } FWriteScopeLock L(DeepLock); DeepSite = FSite(); bDeepOn = false; bDeepPower = false; }
	void SetPower(bool bOn) { bDeepPower = bOn; }
	bool Power() { return bDeepPower.load(); }
	bool Building() { return bDeepIn; }

	void Relight(AEyeVoxelWorld* W)
	{
		FSite S;
		if (!W || !Get(S)) { return; }
		SetPower(true);
		for (const FVector2D& C : { FVector2D(-10.0, 0.0), FVector2D(95.0, 0.0) }) { W->RenewArea(FVector((S.O.X + C.X) * VoxelSize, (S.O.Y + C.Y) * VoxelSize, 0.0), 178.0 * VoxelSize); }
	}
	bool Find(const FGenerator& G, const FIntPoint& Home, FIntPoint& Out)
	{
		constexpr int32 Step = FGenerator::LotPitch * 5;   // l'incrocio di due viali
		const FIntPoint K(FloorDiv(Home.X, Step), FloorDiv(Home.Y, Step));
		const int32 Pl = PlanetAt(Home.X);
		float Best = 1e12f;
		for (int32 j = -11; j <= 11; ++j) for (int32 i = -11; i <= 11; ++i)
		{
			const FIntPoint O = (K + FIntPoint(i, j)) * Step;
			const float D = FVector2D(O - Home).Size();
			if (D < 1050.f || D > 3400.f || D >= Best || PlanetAt(O.X - 900) != Pl || PlanetAt(O.X + 900) != Pl) { continue; }
			bool bOk = true;
			for (int32 v = -480; v <= 480 && bOk; v += 120) for (int32 u = -540; u <= 660 && bOk; u += 120)
			{
				const FColumnSample Q = G.Sample(O.X + u, O.Y + v);
				bOk = Q.CityWeight <= 0.f && Q.Height > WaterLevel - 8;
			}
			if (bOk) { Best = D; Out = O; }
		}
		return Best < 1e11f;
	}

	bool Covers(int32 X, int32 Y, float Margin)
	{
		FSite S;
		if (!Get(S)) { return false; }
		return X > S.O.X - StoryU - 8 - Margin && X < S.O.X + BaseU1 + 8 + Margin && FMath::Abs(Y - S.O.Y) < HalfV + 34.f + Margin;
	}
	float Ceil(float U, float V)
	{
		const float R = Rim(U, V);
		if (R >= 1.f) { return (float)Floor; }
		return Floor + High * FMath::Pow(1.f - FMath::Pow(R, 6.f), 0.45f) + 5.f * Ns(U / 31.f + 3.f, V / 31.f) + 2.f * Ns(U / 8.f, V / 8.f);
	}
	bool Inside(const FIntVector& P)
	{
		FSite S;
		return Get(S) && Covers(P.X, P.Y) && P.Z < Top - 1;
	}

	FVector Pull(const FVector& Focus)
	{
		FSite S;
		if (!Get(S) || !Covers(FMath::FloorToInt(Focus.X / VoxelSize), FMath::FloorToInt(Focus.Y / VoxelSize), 60.f)) { return Focus; }
		const float U = (float)(Focus.X / VoxelSize) - S.O.X, K = 1.f - FMath::SmoothStep(Floor + High, (float)Top, (float)(Focus.Z / VoxelSize));
		return FVector((S.O.X + FMath::Lerp(U, FMath::Clamp(U, -130.f, 110.f), K)) * VoxelSize, Focus.Y, Focus.Z);
	}

	float Lift(int32 X, int32 Y, float& H, float& Flat, float& Mountain)
	{
		FSite S;
		if (!Get(S)) { return 0.f; }
		const float U = X - S.O.X, V = Y - S.O.Y, D = FMath::Sqrt(FMath::Square((U + 4.f) / 330.f) + FMath::Square(V / 262.f));
		if (D >= 2.1f) { return 0.f; }
		const float W = 1.f - SmoothStep(1.f, 2.1f, D + 0.10f * Ns(X / 70.f, Y / 70.f) * FMath::Clamp((D - 0.95f) * 8.f, 0.f, 1.f));
		// in piano attorno alla base e all'uscita della rampa e della torre; piu' in la' dossi e creste
		const float Bd = FMath::Max3(FMath::Max(BaseU0 - U, U - BaseU1), FMath::Max(BaseV0 - V, V - BaseV1), 0.f);
		const float Rd = FMath::Max(0.f, FVector2f(U - RampU, V - RampV).Size() - 22.f), Td = FMath::Max(0.f, FVector2f(U - 102.f, V + 25.f).Size() - 30.f);
		const float Free = FMath::Clamp((FMath::Min3(Bd, Rd, Td) - 6.f) / 40.f, 0.f, 1.f);
		const float Peak = Top + Free * (5.f + 11.f * Ns(X / 46.f, Y / 46.f) + 5.f * Ns(X / 15.f, Y / 15.f));
		H = FMath::Lerp(H, Peak, W); Flat = FMath::Lerp(Flat, Peak, W);
		Mountain = FMath::Max(Mountain, W);
		return W;
	}

	bool Lot(int32 AX, int32 AY, FSprawlLot& L)
	{
		FSite S;
		if (!bDeepIn || !Get(S)) { return false; }
		constexpr int32 LP = FGenerator::LotPitch;
		const int32 I = AX - FloorDiv(S.O.X, LP), J = AY - FloorDiv(S.O.Y, LP), BX = AX * LP, BY = AY * LP;
		const float Cu = I * LP + 39.f, Cv = J * LP + 39.f, R = Rim(Cu, Cv);
		const uint32 H = Hash(I, J, 0xC177Au);
		L = FSprawlLot();
		L.Seed = H; L.Ground = Floor; L.bStreets = R < 1.4f;
		if (!L.bStreets) { return true; }
		const uint8 K = Special(I, J);
		if (K == 255 || R > 1.06f) { return true; }
		const int32 SWx = FGenerator::StreetW(AX), SWy = FGenerator::StreetW(AY);
		FBuilding& B = L.B;
		B.bValid = true; B.Style = 0; B.Ground = Floor; B.Seed = H * 2654435761u + 91u;
		static const uint8 Walls[6] = { Concrete, Brick, TileWhite, FactoryBrick, ConcreteDark, Cladding };
		B.Wall = Walls[(H >> 7) % 6u];
		if (K == 254)
		{
			// la torre: arriva fin sotto la cima della montagna, ci si sale a piedi
			B.Min = S.O + FIntPoint(TowU0, TowV0); B.Max = S.O + FIntPoint(TowU1, TowV1);
			B.Height = TowH; B.Ruin = 0.f; B.Wall = ConcreteDark; B.Seed = (B.Seed & ~3u) | 2u;
			return true;
		}
		if (K)
		{
			B.Scene = K;
			B.Min = FIntPoint(BX + SWx, BY + SWy); B.Max = FIntPoint(BX + LP - 1, BY + LP - 1);
			B.Height = SceneHeight(K, 0);
			return true;
		}
		const int32 W = FMath::Min(30 + (int32)(Hash01(H * 5u) * 17.f), LP - SWx - 3), D = FMath::Min(30 + (int32)(Hash01(H * 7u) * 17.f), LP - SWy - 3);
		const int32 OX = SWx + 2 + (int32)(Hash01(H * 11u) * FMath::Max(0, LP - SWx - 3 - W)), OY = SWy + 2 + (int32)(Hash01(H * 19u) * FMath::Max(0, LP - SWy - 3 - D));
		B.Min = FIntPoint(BX + OX, BY + OY); B.Max = FIntPoint(B.Min.X + W - 1, B.Min.Y + D - 1);
		// bassi lungo il bordo, alti verso il centro; qualcuno arriva nella volta e la tiene su
		const float Mid = FMath::Clamp(1.1f - R, 0.f, 1.f), Tall = 22.f + Mid * 58.f + Hash01(H * 31u) * (14.f + Mid * 40.f);
		B.Height = FMath::Clamp((int32)Tall / 7 * 7 + 1, 15, (int32)High + 14);
		B.Ruin = Hash01(H * 41u) < 0.12f ? 0.75f : 0.05f + Hash01(H * 43u) * 0.42f;
		if (Hash01(H * 13u) < 0.10f) { L.CraterR = 7.f + Hash01(H * 17u) * 7.f; L.Crater = FVector2f(BX + 8.f + Hash01(H * 23u) * 50.f, BY + 34.f + Hash01(H * 29u) * 20.f); }
		return true;
	}

	void Stamp(const FGenerator& G, uint8* Out, int32 X0, int32 Y0)
	{
		FSite S;
		if (!Get(S) || !Covers(X0 + ChunkSize / 2, Y0 + ChunkSize / 2, (float)ChunkSize)) { return; }
		const int32 U0 = X0 - S.O.X, V0 = Y0 - S.O.Y;
		constexpr int32 Layer = ChunkSize * ChunkSize;
		// --- 1: la citta', nella sua copia: la scrive lo stesso scultore della citta' di sopra
		if (U0 < HalfU + 14 && U0 + ChunkSize > -HalfU - 14)
		{
			TArray<uint8> Buf;
			Buf.SetNumUninitialized(ColumnVolume);
			FMemory::Memset(Buf.GetData(), DarkRock, Layer * (Floor - 4));
			FMemory::Memset(Buf.GetData() + Layer * (Floor - 4), Dirt, Layer * 4);
			FMemory::Memzero(Buf.GetData() + Layer * Floor, ColumnVolume - Layer * Floor);
			TArray<FColumnSample> Smp;
			Smp.SetNum(Layer);
			for (FColumnSample& Q : Smp) { Q.Height = Q.StreetZ = Floor; Q.Biome = EBiome::City; Q.Top = Concrete; Q.Sub = Dirt; Q.Urban = Q.Sprawl = 1.f; }
			{
				TGuardValue<bool> In(bDeepIn, true);
				G.DeepStreets(Buf.GetData(), X0, Y0, Smp.GetData());
			}
			FStamp Sb{ Buf.GetData(), X0, Y0 };
			CityThings(Sb, S);
			Hangers(Sb, S);
			const bool bLit = Power();
			uint8* B = Buf.GetData();
			for (int32 z = Floor; z < Top; ++z) for (int32 i = 0; i < Layer; ++i)
			{
				uint8& T = B[z * Layer + i];
				if (!T) { continue; }
				if (!bLit) { T = Dim(T); continue; }
				if (T == GlassDark)   // le finestre tornano accese a gruppi, qualche piano si' e molti no
				{
					const int32 U = U0 + i % ChunkSize, V = V0 + i / ChunkSize;
					if (Hash01(Hash3(FloorDiv(U, 3), FloorDiv(V, 3), z / 7, 0x11F3u)) < 0.13f && Hash01(Hash(FloorDiv(U, 64), FloorDiv(V, 64), 77u)) < 0.72f) { T = WindowLit; }
				}
			}
			// --- 2: la volta e le pareti
			for (int32 ly = 0; ly < ChunkSize; ++ly) for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				const int32 U = U0 + lx, V = V0 + ly, i = lx + ly * ChunkSize;
				const float R = Rim(U + 0.5f, V + 0.5f);
				if (R > 1.08f) { continue; }
				const int32 Zc = R < 1.f ? FMath::FloorToInt(Ceil(U + 0.5f, V + 0.5f)) : Floor;
				if (R < 1.f)
				{
					for (int32 z = Floor - 9; z < FMath::Min(Zc, Top - 8); ++z) { Out[z * Layer + i] = B[z * Layer + i]; }
					uint8 Th = 0;
					const int32 Dn = HangDown(U, V, R, Th);
					for (int32 z = Zc - Dn; z < Zc; ++z) { if (!B[z * Layer + i] || z >= Zc - 2) { Out[z * Layer + i] = Th; } }
				}
				const int32 Skin = R > 0.8f ? 34 : 4;
				for (int32 z = FMath::Max(Zc, Floor - 1); z < FMath::Min(Zc + Skin, Top - 6); ++z) { const uint8 T = B[z * Layer + i]; Out[z * Layer + i] = T && (R < 1.f || T != Bark) && z < Zc + 8 ? T : Stratum(U, V, z); }
				if (InTower(U, V)) { for (int32 z = Zc; z < Floor + TowH; ++z) { Out[z * Layer + i] = B[z * Layer + i]; } }
			}
		}
		// --- 3: quello che sta nella roccia: la sala, il pozzo, la rampa, la base in cima
		for (int32 ly = 0; ly < ChunkSize; ++ly) for (int32 lx = 0; lx < ChunkSize; ++lx)
		{
			const int32 U = U0 + lx, V = V0 + ly;
			uint8* Col = Out + lx + ly * ChunkSize;
			if (U >= -StoryU - 3 && U <= -StoryU + 90 && FMath::Abs(V - StoryV) <= HallY + 3) { HallColumn(Col, U + StoryU, V - StoryV); }
			if (FMath::Abs(U - RampU) <= RampR + 3 && FMath::Abs(V - RampV) <= RampR + 13) { RampColumn(Col, U, V); }
			if (U >= BaseU0 && U <= BaseU1 && V >= BaseV0 && V <= BaseV1) { BaseColumn(Col, U, V); }
			if (FMath::Abs(U - WellU) <= WellR + 14 && FMath::Abs(V - WellV) <= WellR + 6) { WellColumn(Col, U, V); }
		}
	}
}
