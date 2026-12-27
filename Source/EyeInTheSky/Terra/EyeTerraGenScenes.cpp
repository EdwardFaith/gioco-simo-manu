// EYE IN THE SKY - (Claude di Manu) I GRANDI SCENARI DELLE TRE CIVILTA'.
//
// Certi lotti della citta' (le piazze vuote e qualche palazzo) diventano un monumento: quattro per civilta'.
//   SEGUACI  il Guardiano che regge l'occhio, la torre-ripetitore con l'occhio in cima, la fonderia, l'arco della propaganda
//   FEDELI   l'arcangelo con la spada, la rotonda col lucernario, i giardini pensili, la porta del cielo
//   FNORD    il teschio, l'alveare, la cassa toracica col cuore, il fiore di tentacoli
// Sono blocchi veri come tutto il resto: si rompono, crollano, ci si passa dentro. Ogni forma si scrive solo nella colonna che si sta
// facendo (il ciclo e' gia' tagliato), quindi costa quanto un palazzo. Misure in voxel (50 cm): x avanti verso la strada, y a destra, z su.
#include "Terra/EyeTerraStamp.h"

namespace EyeTerra
{
	namespace
	{
		struct FPalette { uint8 Main, Alt, Trim, Dark, Glow, Floor, Floor2; };

		FPalette PaletteOf(int32 Style, int32 Pl)
		{
			if (Style == 0)
			{
				FPalette P{ ConcreteDark, Concrete, Steel, GlassDark, NeonRed, Concrete, ConcreteDark };
				if (Pl == 1 || Pl == 10) { P.Main = RustMetal; P.Alt = ScrapWall; P.Floor2 = RustMetal; }
				if (Pl == 6) { P.Main = DarkRock; P.Alt = Scorched; P.Glow = Ember; P.Floor = DarkRock; P.Floor2 = Scorched; }
				if (Pl == 12) { P.Main = Hull; P.Alt = Steel; P.Glow = NeonCyan; }
				return P;
			}
			if (Style == 1)
			{
				FPalette P{ Marble, MarbleOld, Gold, MarbleGold, HaloGold, TileWhite, MarbleGold };
				if (Pl == 4 || Pl == 14) { P.Alt = Ice; P.Floor2 = Ice; }
				if (Pl == 11) { P.Alt = Sand; P.Floor = Sand; }
				if (Pl == 9) { P.Alt = Coral; }
				return P;
			}
			FPalette P{ BoneWall, BoneRib, Chitin, FleshDark, EggGlow, DarkRock, Dirt };
			if (Pl == 2) { P.Floor = Moss; P.Glow = FungusGlow; }
			if (Pl == 5) { P.Floor = Moss; P.Floor2 = Dirt; }
			if (Pl == 7) { P.Alt = Bark; P.Floor = Moss; }
			if (Pl == 13) { P.Main = Bone; P.Floor = Ash; P.Floor2 = Scorched; }
			return P;
		}

		FORCEINLINE float Smooth(float E0, float E1, float V) { return SmoothStep(E0, E1, V); }

		/** Lo scultore: forme in coordinate del monumento, scritte nella colonna. */
		struct FSculptor
		{
			FStamp& St;
			FVector3f O;       // il centro del lotto, a terra (voxel)
			int32 Turn;        // quarti di giro
			uint32 Seed;
			TArray<FVector4f, TInlineAllocator<4>> Holes;   // le cannonate (nelle citta' in guerra)

			FVector3f ToWorld(const FVector3f& L) const
			{
				switch (Turn & 3) { case 0: return O + L; case 1: return O + FVector3f(-L.Y, L.X, L.Z); case 2: return O + FVector3f(-L.X, -L.Y, L.Z); default: return O + FVector3f(L.Y, -L.X, L.Z); }
			}
			FVector3f ToLocal(const FVector3f& W) const
			{
				const FVector3f D = W - O;
				switch (Turn & 3) { case 0: return D; case 1: return FVector3f(D.Y, -D.X, D.Z); case 2: return FVector3f(-D.X, -D.Y, D.Z); default: return FVector3f(-D.Y, D.X, D.Z); }
			}
			/** Tutti i blocchi della scatola Lo..Hi che stanno in questa colonna. Fn(punto) = il blocco, 0 = lascia stare, Dig = scava. */
			static constexpr uint8 Dig = 255;
			template <typename F> void Vol(const FVector3f& Lo, const FVector3f& Hi, F&& Fn)
			{
				const FVector3f A = ToWorld(Lo), B = ToWorld(Hi);
				const int32 X0 = FMath::Max(St.X0, FMath::FloorToInt(FMath::Min(A.X, B.X))), X1 = FMath::Min(St.X0 + ChunkSize - 1, FMath::CeilToInt(FMath::Max(A.X, B.X)));
				const int32 Y0 = FMath::Max(St.Y0, FMath::FloorToInt(FMath::Min(A.Y, B.Y))), Y1 = FMath::Min(St.Y0 + ChunkSize - 1, FMath::CeilToInt(FMath::Max(A.Y, B.Y)));
				if (X0 > X1 || Y0 > Y1) { return; }
				const int32 Z0 = FMath::Max(2, FMath::FloorToInt(A.Z)), Z1 = FMath::Min(WorldHeight - 2, FMath::CeilToInt(B.Z));
				for (int32 z = Z0; z <= Z1; ++z) for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x)
				{
					const FVector3f L = ToLocal(FVector3f(x + 0.5f, y + 0.5f, z + 0.5f));
					const uint8 T = Fn(L);
					if (T == 0) { continue; }
					if (T != Dig && L.Z > 1.f)
					{
						bool bHole = false;
						for (const FVector4f& H : Holes) { bHole |= FVector3f::DistSquared(L, FVector3f(H.X, H.Y, H.Z)) < H.W * H.W * (0.75f + 0.5f * Hash01(Hash(x, y * 7 + z * 131, Seed))); }
						if (bHole) { continue; }
					}
					St.Put(x, y, z, T == Dig ? (uint8)Air : T, true);
				}
			}
			/** Capsula che si assottiglia. */
			template <typename F> void CapFn(const FVector3f& A, const FVector3f& B, float Ra, float Rb, F&& Fn)
			{
				const float M = FMath::Max(Ra, Rb);
				const FVector3f D = B - A; const float LL = FMath::Max(D.SizeSquared(), 0.001f);
				Vol(FVector3f::Min(A, B) - FVector3f(M), FVector3f::Max(A, B) + FVector3f(M), [&](const FVector3f& P) -> uint8
				{
					const float T = FMath::Clamp(((P - A) | D) / LL, 0.f, 1.f), R = FMath::Lerp(Ra, Rb, T);
					return FVector3f::DistSquared(P, A + D * T) <= R * R ? Fn(P, T) : (uint8)0;
				});
			}
			void Cap(const FVector3f& A, const FVector3f& B, float Ra, float Rb, uint8 T) { CapFn(A, B, Ra, Rb, [T](const FVector3f&, float) { return T; }); }
			template <typename F> void EllFn(const FVector3f& C, const FVector3f& R, F&& Fn)
			{
				Vol(C - R, C + R, [&](const FVector3f& P) -> uint8 { const FVector3f Q = (P - C) / R; const float K = Q.Size(); return K <= 1.f ? Fn(P, K) : (uint8)0; });
			}
			void Ell(const FVector3f& C, const FVector3f& R, uint8 T) { EllFn(C, R, [T](const FVector3f&, float) { return T; }); }
			template <typename F> void BoxFn(const FVector3f& Lo, const FVector3f& Hi, F&& Fn)
			{
				Vol(Lo, Hi, [&](const FVector3f& P) -> uint8 { return P.X >= Lo.X && P.X <= Hi.X && P.Y >= Lo.Y && P.Y <= Hi.Y && P.Z >= Lo.Z && P.Z <= Hi.Z ? Fn(P) : (uint8)0; });
			}
			void Box(const FVector3f& Lo, const FVector3f& Hi, uint8 T) { BoxFn(Lo, Hi, [T](const FVector3f&) { return T; }); }
			/** Un solido di rotazione: Fn(punto, distanza dall'asse, angolo). */
			template <typename F> void Turned(float Cx, float Cy, float R, float Z0, float Z1, F&& Fn)
			{
				Vol(FVector3f(Cx - R, Cy - R, Z0), FVector3f(Cx + R, Cy + R, Z1), [&](const FVector3f& P) -> uint8
				{
					if (P.Z < Z0 || P.Z > Z1) { return 0; }
					const float Dx = P.X - Cx, Dy = P.Y - Cy, D = FMath::Sqrt(Dx * Dx + Dy * Dy);
					return D <= R ? Fn(P, D, FMath::Atan2(Dy, Dx)) : (uint8)0;
				});
			}
			/** Un anello di raggio R e spessore Th nel piano U,V. Fn(giro 0..1, punto). */
			template <typename F> void RingFn(const FVector3f& C, float R, float Th, const FVector3f& U, const FVector3f& V, F&& Fn)
			{
				const FVector3f N = U ^ V;
				const FVector3f E((FMath::Abs(U.X) + FMath::Abs(V.X)) * R + Th, (FMath::Abs(U.Y) + FMath::Abs(V.Y)) * R + Th, (FMath::Abs(U.Z) + FMath::Abs(V.Z)) * R + Th);
				Vol(C - E, C + E, [&](const FVector3f& P) -> uint8
				{
					const FVector3f D = P - C;
					const float A = D | U, B = D | V, H = D | N, Q = FMath::Sqrt(A * A + B * B) - R;
					if (Q * Q + H * H > Th * Th) { return 0; }
					return Fn(FMath::Atan2(B, A) / (2.f * PI) + 0.5f, P);
				});
			}
			void Ring(const FVector3f& C, float R, float Th, const FVector3f& U, const FVector3f& V, uint8 T) { RingFn(C, R, Th, U, V, [T](float, const FVector3f&) { return T; }); }
			/** Un bulbo oculare che guarda verso Dir. */
			void Eyeball(const FVector3f& C, float R, const FVector3f& Dir, uint8 Glow)
			{
				EllFn(C, FVector3f(R), [&](const FVector3f& P, float K) -> uint8
				{
					const float A = ((P - C).GetSafeNormal() | Dir);
					if (K > 0.6f && A > 0.965f) { return Pupil; }
					if (K > 0.6f && A > 0.80f) { return A > 0.93f || A < 0.835f ? Glow : (uint8)Iris; }
					const float V = FMath::Sin(P.Y * 1.3f + FMath::Sin(P.Z * 0.7f) * 2.f) * FMath::Sin(P.Z * 0.9f);
					return A < 0.35f && V > 0.62f ? Vein : EyeWhite;
				});
			}
			/** Una curva: capsule una dopo l'altra lungo i punti di Bezier. */
			template <typename F> void Curve(const FVector3f& A, const FVector3f& B, const FVector3f& C, float Ra, float Rb, int32 N, F&& Mat)
			{
				FVector3f Prev = A;
				for (int32 i = 1; i <= N; ++i)
				{
					const float T = i / (float)N, U = 1.f - T;
					const FVector3f P = A * (U * U) + B * (2.f * U * T) + C * (T * T);
					Cap(Prev, P, FMath::Lerp(Ra, Rb, (i - 1.f) / N), FMath::Lerp(Ra, Rb, T), Mat(i, T));
					Prev = P;
				}
			}
		};

		using V3 = FVector3f;

		/** La piazza: fondamenta (il terreno puo' scendere) e pavimento a disegni. */
		void Plaza(FSculptor& S, const FPalette& P, float Q, int32 Style)
		{
			S.Vol(V3(-Q, -Q, -12.f), V3(Q, Q, 0.f), [&](const V3& L) -> uint8
			{
				if (FMath::Abs(L.X) > Q || FMath::Abs(L.Y) > Q || L.Z > 0.f) { return 0; }
				if (L.Z < -1.f) { return P.Alt; }
				const float D = FMath::Sqrt(L.X * L.X + L.Y * L.Y), Ed = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y));
				if (Ed > Q - 1.1f) { return Style == 2 ? P.Alt : P.Trim; }
				if (Style == 0) { return FMath::Abs(FMath::Fmod(Ed, 6.f) - 3.f) < 0.55f ? P.Trim : (((int32)FMath::Floor(L.X / 3.f) + (int32)FMath::Floor(L.Y / 3.f)) & 1 ? P.Floor : P.Floor2); }
				if (Style == 1)
				{
					const float A = FMath::Atan2(L.Y, L.X);
					if (FMath::Abs(FMath::Fmod(D, 7.f) - 3.5f) < 0.6f) { return Gold; }
					return FMath::Cos(A * 12.f) > 0.f ? P.Floor : P.Floor2;
				}
				const float N = FMath::Sin(L.X * 0.55f + FMath::Sin(L.Y * 0.4f) * 1.8f) + FMath::Sin(L.Y * 0.5f + FMath::Sin(L.X * 0.35f) * 1.6f);
				if (FMath::Abs(N) < 0.07f) { return P.Glow; }   // vene accese fra le placche
				return N > 1.3f ? P.Main : (N > 0.f ? P.Floor : P.Floor2);
			});
			// l'aria sopra: niente dune o macerie in mezzo al monumento
			S.Vol(V3(-Q, -Q, 0.f), V3(Q, Q, 26.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.X) <= Q && FMath::Abs(L.Y) <= Q && L.Z > 0.f ? FSculptor::Dig : (uint8)0; });
		}

		// ------------------------------------------------------------------ SEGUACI
		void Guardian(FSculptor& S, const FPalette& P, float Q)
		{
			// il basamento a gradoni, coi fili di neon
			const float B0 = FMath::Min(Q - 3.f, 19.f);
			for (int32 k = 0; k < 4; ++k)
			{
				const float H = B0 - k * 2.4f, Z = k * 3.f;
				S.BoxFn(V3(-H, -H, Z), V3(H, H, Z + 3.f), [&](const V3& L) -> uint8 { const float E = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)); return L.Z > Z + 2.f && E > H - 1.f ? (k == 3 ? P.Glow : P.Trim) : (E > H - 1.f && FMath::Abs(FMath::Fmod(L.X + L.Y + 200.f, 5.f)) < 1.f ? P.Alt : P.Main); });
			}
			// la veste, a pieghe
			S.Turned(0.f, 0.f, 14.f, 12.f, 58.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = (L.Z - 12.f) / 46.f, R = FMath::Lerp(11.8f, 7.2f, FMath::Sqrt(T)) + FMath::Cos(A * 11.f + T * 1.5f) * FMath::Lerp(1.5f, 0.5f, T);
				if (D > R || (D < R - 3.f && T > 0.05f && T < 0.92f)) { return 0; }   // cava: pesa meno, e quando cade si vede
				if (T < 0.05f) { return P.Trim; }
				if (FMath::Abs(A) < 0.16f + 0.05f * T && D > R - 1.6f) { return FMath::Fmod(L.Z, 6.f) < 1.f ? P.Glow : P.Dark; }   // la stola sul davanti
				return FMath::Cos(A * 11.f + T * 1.5f) < -0.55f ? P.Main : P.Alt;
			});
			S.Ell(V3(0.f, 0.f, 60.f), V3(7.5f, 10.5f, 11.f), P.Alt);
			S.Cap(V3(0.f, -10.f, 65.f), V3(0.f, 10.f, 65.f), 5.2f, 5.2f, P.Main);
			for (const float s : { -1.f, 1.f })
			{
				// spallacci di ferro, braccia larghe, mani sotto l'occhio
				S.Ell(V3(0.f, s * 13.f, 67.f), V3(6.f, 5.f, 5.f), P.Trim);
				S.Cap(V3(1.f, s * 13.5f, 64.f), V3(8.f, s * 13.f, 52.f), 4.2f, 3.6f, P.Main);
				S.CapFn(V3(8.f, s * 13.f, 52.f), V3(17.f, s * 6.f, 56.f), 4.6f, 3.4f, [&](const V3&, float T) { return T > 0.8f ? P.Trim : P.Main; });
				for (int32 f = -1; f <= 2; ++f) { S.Curve(V3(17.f, s * 6.f, 56.f), V3(20.f + f * 1.5f, s * 9.f, 57.f), V3(18.f + f * 2.4f, s * 7.6f, 63.f), 1.5f, 1.f, 4, [&](int32, float) { return P.Trim; }); }
			}
			S.Eyeball(V3(19.f, 0.f, 64.f), 7.4f, V3(1.f, 0.f, 0.f), P.Glow);
			S.Ring(V3(19.f, 0.f, 64.f), 9.6f, 0.9f, V3(0.f, 1.f, 0.f), V3(0.f, 0.f, 1.f), P.Trim);
			// il cappuccio, vuoto, con un occhio solo
			S.EllFn(V3(-0.5f, 0.f, 78.f), V3(8.6f, 8.2f, 10.5f), [&](const V3& L, float) -> uint8 { return L.X > 3.f && FMath::Abs(L.Y) < 5.6f - FMath::Max(0.f, L.Z - 80.f) * 0.8f && L.Z > 69.f && L.Z < 86.f ? 0 : (L.X > 1.6f ? P.Trim : P.Main); });
			S.EllFn(V3(0.f, 0.f, 77.f), V3(5.2f, 5.f, 7.5f), [&](const V3& L, float) -> uint8 { const float D = FMath::Sqrt(L.Y * L.Y + FMath::Square(L.Z - 78.f)); return L.X > 2.f && D < 2.8f ? (D < 1.f ? Pupil : P.Glow) : P.Dark; });
			S.Cap(V3(-2.f, 0.f, 87.f), V3(-8.f, 0.f, 92.f), 4.f, 1.f, P.Main);
			// la raggiera di ferro dietro la testa
			S.RingFn(V3(-8.f, 0.f, 76.f), 17.f, 1.2f, V3(0.f, 1.f, 0.f), V3(0.f, 0.f, 1.f), [&](float T, const V3&) { return ((int32)(T * 48.f) % 4) == 0 ? P.Glow : P.Trim; });
			for (int32 k = 0; k < 16; ++k) { const float A = k / 16.f * 2.f * PI, R1 = (k & 1) ? 21.f : 26.f; const V3 D(0.f, FMath::Cos(A), FMath::Sin(A)); if (D.Z < -0.75f) { continue; } S.Cap(V3(-8.f, 0.f, 76.f) + D * 7.f, V3(-8.f, 0.f, 76.f) + D * R1, 1.f, 0.6f, P.Trim); }
			// quattro piloni con gli stendardi e i cavi che tengono la statua
			const float E = Q - 2.5f;
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				S.BoxFn(V3(sx * E - 1.6f, sy * E - 1.6f, 0.f), V3(sx * E + 1.6f, sy * E + 1.6f, 20.f), [&](const V3& L) -> uint8 { return FMath::Fmod(L.Z, 9.f) < 1.f ? P.Trim : P.Main; });
				S.Ell(V3(sx * E, sy * E, 21.5f), V3(1.8f), P.Glow);
				S.BoxFn(V3(sx * E + 1.6f, sy * E - 3.4f, 5.f), V3(sx * E + 2.4f, sy * E + 3.4f, 19.f), [&](const V3& L) -> uint8
				{
					const float Dy = L.Y - sy * E, Dz = L.Z - 13.f;
					if (L.Z < 8.f && FMath::Abs(Dy) > (L.Z - 5.f) + 0.6f) { return 0; }
					const float K = Dy * Dy / 7.f + Dz * Dz / 3.2f;
					return K < 0.25f ? (uint8)Pupil : (K < 1.f ? (uint8)EyeWhite : (uint8)GoodsRed);
				});
				S.Cap(V3(sx * E, sy * E, 20.f), V3(0.f, sy * 12.f, 66.f), 0.45f, 0.45f, Cable);
			}
		}

		void EyeTower(FSculptor& S, const FPalette& P, float Q)
		{
			const float E = FMath::Min(Q - 3.f, 18.f);
			auto Leg = [&](float Z) { const float T = Z / 72.f; return FMath::Lerp(E, 5.f, 1.f - FMath::Square(1.f - T)); };   // si stringe in curva, come le torri vere
			for (int32 k = 0; k < 9; ++k)
			{
				const float Z0 = k * 8.f, Z1 = Z0 + 8.f, A = Leg(Z0), B = Leg(Z1);
				for (int32 q = 0; q < 4; ++q)
				{
					const float X0 = q == 0 || q == 3 ? 1.f : -1.f, Y0 = q < 2 ? 1.f : -1.f, X1 = q < 1 || q > 2 ? (q == 0 ? -1.f : 1.f) : (q == 1 ? -1.f : 1.f), Y1 = q == 0 ? 1.f : (q == 1 ? -1.f : (q == 2 ? -1.f : 1.f));
					S.CapFn(V3(X0 * A, Y0 * A, Z0), V3(X0 * B, Y0 * B, Z1), 1.7f, 1.6f, [&](const V3&, float) { return P.Main; });
					// le croci di ferro
					S.Cap(V3(X0 * A, Y0 * A, Z0), V3(X1 * B, Y1 * B, Z1), 0.7f, 0.7f, P.Trim);
					S.Cap(V3(X1 * A, Y1 * A, Z0), V3(X0 * B, Y0 * B, Z1), 0.7f, 0.7f, P.Trim);
					S.Cap(V3(X0 * B, Y0 * B, Z1), V3(X1 * B, Y1 * B, Z1), 0.9f, 0.9f, P.Trim);
				}
			}
			// il fusto in mezzo, con le strisce accese
			S.Turned(0.f, 0.f, 3.4f, 0.f, 76.f, [&](const V3& L, float D, float A) -> uint8 { return FMath::Cos(A * 4.f) > 0.93f && D > 2.4f ? P.Glow : (FMath::Fmod(L.Z, 12.f) < 1.f ? P.Trim : P.Dark); });
			// le balconate
			for (const float Z : { 32.f, 56.f })
			{
				const float H = Leg(Z) + 4.f;
				S.BoxFn(V3(-H, -H, Z), V3(H, H, Z + 3.f), [&](const V3& L) -> uint8
				{
					const float M = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y));
					if (L.Z < Z + 1.f) { return M > H - 1.f ? P.Glow : (M > 3.f ? (uint8)Rebar : P.Trim); }
					return M > H - 1.f && (L.Z > Z + 2.f || FMath::Fmod(L.X + L.Y + 200.f, 3.f) < 1.f) ? (uint8)Rail : (uint8)0;
				});
			}
			// in cima: la coppa, l'occhio, l'anello delle antenne
			S.Turned(0.f, 0.f, 13.f, 74.f, 82.f, [&](const V3& L, float D, float) -> uint8 { const float R = 4.f + (L.Z - 74.f) * 1.05f; return D < R && D > R - 2.2f ? P.Trim : (uint8)0; });
			S.Cap(V3(0.f, 0.f, 74.f), V3(0.f, 0.f, 82.f), 3.f, 3.f, P.Main);
			S.Eyeball(V3(0.f, 0.f, 91.f), 11.f, V3(0.96f, 0.f, -0.28f), P.Glow);
			S.RingFn(V3(0.f, 0.f, 91.f), 16.f, 1.3f, V3(1.f, 0.f, 0.f), V3(0.f, 1.f, 0.f), [&](float T, const V3&) { return ((int32)(T * 40.f) % 5) == 0 ? P.Glow : P.Main; });
			for (int32 k = 0; k < 4; ++k)
			{
				const float A = PI * 0.25f + k * PI * 0.5f; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f);
				S.Cap(D * 9.f + V3(0, 0, 82.f), D * 16.f + V3(0, 0, 91.f), 1.2f, 1.f, P.Trim);
				S.Cap(D * 16.f + V3(0, 0, 91.f), D * 16.f + V3(0, 0, 91.f + 12.f + 5.f * (k & 1)), 0.8f, 0.4f, P.Trim);
				S.Ell(D * 16.f + V3(0, 0, 104.f + 5.f * (k & 1)), V3(1.1f), P.Glow);
			}
			// sotto: trasformatori a strisce gialle e tubi
			for (int32 k = 0; k < 4; ++k)
			{
				const float Sx = k < 2 ? 1.f : -1.f, Sy = (k & 1) ? 1.f : -1.f;
				S.BoxFn(V3(Sx * 9.f - 3.f, Sy * 9.f - 2.f, 0.f), V3(Sx * 9.f + 3.f, Sy * 9.f + 2.f, 7.f), [&](const V3& L) -> uint8 { return L.Z < 1.2f ? (uint8)Hazard : (FMath::Fmod(L.X + 100.f, 2.f) < 1.f ? P.Dark : P.Main); });
				S.Cap(V3(Sx * 9.f, Sy * 9.f, 7.f), V3(Sx * 9.f, Sy * 9.f, 10.f), 0.8f, 0.8f, P.Glow);
				S.Curve(V3(Sx * 9.f, Sy * 9.f, 10.f), V3(Sx * 5.f, Sy * 5.f, 20.f), V3(0.f, 0.f, 22.f), 0.6f, 0.6f, 8, [](int32, float) { return Cable; });
			}
		}

		void Foundry(FSculptor& S, const FPalette& P, float Q)
		{
			const float Yt = FMath::Min(Q - 11.f, 12.f);
			// due torri di raffreddamento, vuote, col fuoco in fondo
			for (const float s : { -1.f, 1.f })
			{
				const float H = s < 0.f ? 52.f : 44.f;
				S.Turned(-7.f, s * Yt, 12.f, 0.f, H, [&](const V3& L, float D, float A) -> uint8
				{
					const float T = L.Z / H, R = 7.2f + 3.8f * FMath::Square((T - 0.68f) / 0.68f) + (T > 0.68f ? 1.4f * (T - 0.68f) / 0.32f : 0.f);
					if (D > R) { return 0; }
					if (D < R - 1.7f) { return L.Z < 3.f ? (uint8)Ember : (uint8)0; }
					if (L.Z < 6.f && FMath::Cos(A * 10.f) > 0.1f) { return 0; }   // i piedi incrociati: si vede il fuoco
					if (L.Z > H - 3.f) { return FMath::Fmod(A + 10.f, 0.6f) < 0.3f ? (uint8)Hazard : P.Trim; }
					return FMath::Fmod(L.Z, 11.f) < 1.f ? P.Trim : (FMath::Cos(A * 16.f) > 0.9f ? P.Alt : P.Main);
				});
			}
			// la ciminiera
			S.Turned(9.f, -Yt + 1.f, 5.f, 0.f, 84.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float R = FMath::Lerp(4.6f, 2.9f, L.Z / 84.f);
				if (D > R || D < R - 1.6f) { return 0; }
				if (L.Z > 70.f) { return ((int32)(L.Z / 4.f) & 1) ? (uint8)GoodsRed : (uint8)TileWhite; }
				return FMath::Fmod(L.Z, 14.f) < 1.f ? (FMath::Cos(A * 5.f) > 0.6f ? P.Glow : P.Trim) : (uint8)Brick;
			});
			// il capannone dell'altoforno: finestroni rossi, tetto a denti di sega
			const float X0 = 2.f, X1 = FMath::Min(Q - 2.f, 20.f), Y0 = -Yt + 7.f, Y1 = Q - 3.f;
			S.BoxFn(V3(X0, Y0, 0.f), V3(X1, Y1, 26.f), [&](const V3& L) -> uint8
			{
				const float Saw = 17.f + FMath::Fmod(L.Y - Y0, 7.f) * 1.1f;
				if (L.Z > Saw) { return 0; }
				const bool bShell = L.X < X0 + 1.2f || L.X > X1 - 1.2f || L.Y < Y0 + 1.2f || L.Y > Y1 - 1.2f || L.Z > Saw - 1.3f;
				if (!bShell) { return L.Z < 1.f ? P.Dark : (uint8)0; }
				if (L.X > X1 - 1.2f && FMath::Abs(L.Y - (Y0 + Y1) * 0.5f) < 3.f && L.Z < 7.f) { return 0; }   // il portone
				const float U = FMath::Fmod(L.Y - Y0, 6.f) - 3.f;
				if (L.Z > 5.f && L.Z < 14.f - FMath::Square(U) * 0.6f && FMath::Abs(U) < 2.f) { return FMath::Abs(U) < 0.5f ? P.Trim : (uint8)Ember; }
				return FMath::Abs(U) > 2.6f ? P.Trim : (L.Z > Saw - 1.3f ? (uint8)Cladding : (uint8)FactoryBrick);
			});
			// il crogiolo dentro, che cola
			S.EllFn(V3((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, 6.f), V3(4.f, 4.f, 4.5f), [&](const V3& L, float K) -> uint8 { return L.Z > 8.f ? (K < 0.75f ? (uint8)0 : P.Trim) : (K > 0.78f ? P.Trim : (uint8)Ember); });
			S.BoxFn(V3((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f - 1.f, 0.f), V3(Q, (Y0 + Y1) * 0.5f + 1.f, 1.f), [&](const V3&) { return Ember; });
			// i tubi che legano tutto
			for (int32 k = 0; k < 3; ++k)
			{
				const float Z = 13.f + k * 5.f;
				S.Curve(V3(-7.f, -Yt + 6.f, Z), V3(-12.f - k * 2.f, 0.f, Z + 5.f), V3(-7.f, Yt - 6.f, Z), 1.4f, 1.4f, 12, [&](int32 i, float) { return i % 4 == 0 ? P.Trim : (uint8)Pipe; });
				S.Curve(V3(0.f, -Yt + 3.f, Z), V3(5.f, -Yt + 5.f, Z + 8.f), V3(8.f, Y0 + 2.f, 17.f), 1.1f, 1.1f, 8, [&](int32 i, float) { return i % 3 == 0 ? P.Trim : (uint8)Pipe; });
			}
		}

		void PropagandaArch(FSculptor& S, const FPalette& P, float Q)
		{
			const float E = FMath::Min(Q - 7.f, 15.f);
			for (const float s : { -1.f, 1.f })
			{
				// i piloni, piu' larghi in basso, con le lesene e le luci dal basso
				S.BoxFn(V3(-9.f, s * E - 6.5f, 0.f), V3(9.f, s * E + 6.5f, 56.f), [&](const V3& L) -> uint8
				{
					const float T = L.Z / 56.f, Hx = FMath::Lerp(8.6f, 5.4f, FMath::Sqrt(T)), Hy = FMath::Lerp(6.4f, 5.f, T), Dy = L.Y - s * E;
					if (FMath::Abs(L.X) > Hx || FMath::Abs(Dy) > Hy) { return 0; }
					const bool bFace = FMath::Abs(L.X) > Hx - 1.f;
					if (bFace && FMath::Abs(Dy) < 0.8f && L.Z > 6.f) { return P.Glow; }
					if (FMath::Fmod(L.Z, 14.f) < 1.2f) { return P.Trim; }
					return bFace && FMath::Abs(FMath::Fmod(Dy + 20.f, 4.f) - 2.f) > 1.4f ? P.Alt : P.Main;
				});
				// un pugno di ferro in cima a ogni pilone
				const V3 F(0.f, s * E, 66.f);
				S.Cap(V3(0.f, s * E, 56.f), F, 3.6f, 3.f, P.Trim);
				S.Ell(F + V3(0.f, 0.f, 4.f), V3(4.6f, 5.f, 4.4f), P.Trim);
				for (int32 f = 0; f < 4; ++f) { S.Cap(F + V3(3.6f, -3.6f + f * 2.4f, 6.4f), F + V3(4.8f, -3.6f + f * 2.4f, 2.4f), 1.2f, 1.1f, P.Alt); }
				S.Cap(F + V3(4.6f, -3.6f, 1.6f), F + V3(5.4f, 1.8f, 3.f), 1.2f, 1.f, P.Alt);
				// i riflettori
				S.Cap(V3(14.f, s * E, 0.f), V3(14.f, s * E, 3.f), 1.4f, 1.4f, P.Trim);
				S.Ell(V3(14.f, s * E, 4.f), V3(1.7f), Lamp);
			}
			// la trave con lo schermo gigante: l'occhio che guarda la strada, da tutte e due le parti
			S.BoxFn(V3(-6.f, -E, 34.f), V3(6.f, E, 58.f), [&](const V3& L) -> uint8
			{
				const float Edge = FMath::Min(L.Z - 34.f, 58.f - L.Z);
				if (L.Z < 38.f && FMath::Square(L.Y / (E - 4.f)) + FMath::Square((L.Z - 33.f) / 4.5f) < 1.f) { return 0; }   // l'arco sotto
				if (FMath::Abs(L.X) < 5.f) { return FMath::Abs(L.X) < 3.f && Edge > 2.f ? (uint8)0 : P.Main; }
				if (Edge < 2.f || FMath::Abs(L.Y) > E - 6.f) { return Edge < 1.f ? P.Glow : P.Trim; }
				const float Dy = L.Y / 8.f, Dz = (L.Z - 46.5f) / 6.f, K = Dy * Dy + Dz * Dz * (1.f + 0.6f * Dy * Dy), I = L.Y * L.Y + FMath::Square(L.Z - 46.5f);
				if (I < 3.f) { return Pupil; }
				if (I < 17.f) { return P.Glow; }
				if (K < 1.f) { return EyeWhite; }
				return FMath::Fmod(L.Z, 3.f) < 1.f ? (uint8)ScreenPink : (uint8)GlassDark;
			});
			// gli stendardi sotto la trave e il tappeto rosso
			for (int32 k = -2; k <= 2; ++k)
			{
				if (FMath::Abs(k * 4.f) > E - 7.f) { continue; }
				S.BoxFn(V3(-0.6f, k * 4.f - 1.4f, 24.f + FMath::Abs(k) * 2.f), V3(0.6f, k * 4.f + 1.4f, 40.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.Y - k * 4.f) < 0.5f ? (uint8)GoodsYellow : (uint8)GoodsRed; });
			}
			S.BoxFn(V3(-Q + 1.f, -4.f, -1.f), V3(Q - 1.f, 4.f, 0.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.Y) > 3.f ? P.Trim : (uint8)Carpet; });
			// file di blocchi di cemento e lampade ai lati del viale
			for (const float s : { -1.f, 1.f }) for (float x = -Q + 4.f; x < Q - 2.f; x += 8.f) { if (FMath::Abs(x) < 11.f) { continue; } S.BoxFn(V3(x - 1.2f, s * 7.f - 1.2f, 0.f), V3(x + 1.2f, s * 7.f + 1.2f, 6.f), [&](const V3& L) -> uint8 { return L.Z > 5.f ? P.Glow : P.Main; }); }
		}

		// ------------------------------------------------------------------ FEDELI
		void RoundSteps(FSculptor& S, const FPalette& P, float R, int32 N, float Rise = 1.f)
		{
			for (int32 k = 0; k < N; ++k)
			{
				const float Rk = R - k * 1.8f, Z = k * Rise;
				S.Turned(0.f, 0.f, Rk, Z, Z + Rise, [&](const V3&, float D, float A) -> uint8 { return D > Rk - 1.f ? (FMath::Cos(A * 24.f) > 0.9f ? P.Trim : P.Main) : P.Alt; });
			}
		}

		void Archangel(FSculptor& S, const FPalette& P, float Q)
		{
			RoundSteps(S, P, FMath::Min(Q - 1.f, 20.f), 5, 1.f);
			S.Turned(0.f, 0.f, 12.f, 5.f, 16.f, [&](const V3& L, float D, float A) -> uint8 { const float R = 10.5f - 1.4f * FMath::Sin((L.Z - 5.f) / 11.f * PI); return D > R ? 0 : (L.Z < 6.5f || L.Z > 14.5f ? P.Trim : (FMath::Cos(A * 18.f) > 0.2f ? P.Main : P.Alt)); });
			// la veste: si allarga verso il basso, mossa dal vento
			S.Turned(0.f, 0.f, 11.f, 16.f, 56.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = (L.Z - 16.f) / 40.f, W = FMath::Cos(A * 9.f + T * 3.f + FMath::Sin(T * 5.f)), R = FMath::Lerp(9.2f, 4.8f, FMath::Pow(T, 0.7f)) + W * FMath::Lerp(1.5f, 0.3f, T);
				return D > R ? 0 : (T < 0.06f ? P.Trim : (W < -0.7f ? P.Alt : P.Main));
			});
			S.Ell(V3(0.f, 0.f, 62.f), V3(5.2f, 7.f, 9.f), P.Dark);          // la corazza
			S.EllFn(V3(3.f, 0.f, 64.f), V3(3.2f, 4.5f, 5.f), [&](const V3& L, float) -> uint8 { return FMath::Abs(L.Y) < 0.8f || FMath::Abs(L.Z - 65.f) < 0.8f ? P.Glow : P.Trim; });
			S.Ring(V3(0.f, 0.f, 55.f), 5.2f, 1.1f, V3(1, 0, 0), V3(0, 1, 0), P.Trim);
			S.Cap(V3(0, 0, 70.f), V3(0, 0, 74.f), 2.4f, 2.f, P.Main);
			S.EllFn(V3(0.4f, 0.f, 78.f), V3(4.f, 3.6f, 5.f), [&](const V3& L, float) -> uint8 { return L.X > 2.6f && FMath::Abs(FMath::Abs(L.Y) - 1.5f) < 0.6f && FMath::Abs(L.Z - 78.5f) < 0.7f ? P.Glow : (L.X < 0.5f || L.Z > 81.f ? P.Trim : P.Main); });
			for (const float s : { -1.f, 1.f })
			{
				// le braccia raccolte sull'elsa
				S.Ell(V3(0.f, s * 7.6f, 68.f), V3(3.6f), P.Trim);
				S.Cap(V3(0.f, s * 8.f, 67.f), V3(5.f, s * 7.5f, 57.f), 2.8f, 2.4f, P.Main);
				S.Cap(V3(5.f, s * 7.5f, 57.f), V3(12.f, s * 1.4f, 55.f), 2.4f, 1.9f, P.Dark);
				// le ali: tre file di penne che si aprono a ventaglio
				const V3 Root(-4.f, s * 4.f, 66.f), Elbow(-8.f, s * 15.f, 82.f), Tip(-10.f, s * 24.f, 92.f);
				S.Curve(Root, V3(-7.f, s * 8.f, 82.f), Tip, 3.2f, 1.4f, 12, [&](int32 i, float) { return i % 4 == 0 ? P.Trim : P.Main; });
				for (int32 r = 0; r < 3; ++r)
				{
					const int32 N = 11 - r * 2;
					for (int32 k = 0; k < N; ++k)
					{
						const float T = (k + 0.5f) / N, U = 1.f - T;
						const V3 A = Root * (U * U) + V3(-7.f, s * 8.f, 82.f) * (2.f * U * T) + Tip * (T * T) + V3(-r * 1.4f, 0.f, 0.f);
						const float L = FMath::Lerp(20.f, 44.f, FMath::Sin(T * 2.4f)) * (1.f - r * 0.27f), An = FMath::Lerp(1.52f, 1.12f, T);
						const V3 B = A + V3(-3.f, s * FMath::Cos(An) * L, -FMath::Sin(An) * L);
						S.CapFn(A, B, 1.7f, 0.7f, [&](const V3&, float K) { return K > 0.86f ? P.Trim : (r == 1 ? P.Alt : P.Main); });
					}
				}
			}
			// la spada piantata davanti
			S.CapFn(V3(12.5f, 0.f, 52.f), V3(12.5f, 0.f, 6.f), 1.7f, 0.9f, [&](const V3& L, float) -> uint8 { return FMath::Abs(L.Y) < 0.6f ? P.Glow : (uint8)Steel; });
			S.Cap(V3(12.5f, -6.f, 52.f), V3(12.5f, 6.f, 52.f), 1.3f, 1.3f, P.Trim);
			S.Cap(V3(12.5f, 0.f, 52.f), V3(12.5f, 0.f, 59.f), 1.1f, 1.1f, P.Dark);
			S.Ell(V3(12.5f, 0.f, 60.f), V3(1.8f), P.Glow);
			// l'aureola a raggi
			const V3 Hc(-3.5f, 0.f, 80.f);
			S.Ring(Hc, 9.5f, 1.f, V3(0, 1, 0), V3(0, 0, 1), P.Glow);
			for (int32 k = 0; k < 20; ++k) { const float A = k / 20.f * 2.f * PI; const V3 D(0.f, FMath::Cos(A), FMath::Sin(A)); S.Cap(Hc + D * 3.f, Hc + D * ((k & 1) ? 12.5f : 16.f), 0.6f, 0.5f, P.Trim); }
		}

		void Rotunda(FSculptor& S, const FPalette& P, float Q)
		{
			const float R = FMath::Min(Q - 4.f, 18.5f);
			RoundSteps(S, P, R + 3.f, 3, 1.f);
			// il pavimento: un sole
			S.Turned(0.f, 0.f, R - 1.f, 2.f, 3.f, [&](const V3&, float D, float A) -> uint8 { return D < 3.f ? P.Glow : (FMath::Fmod(D, 5.f) < 0.9f ? P.Trim : (FMath::Cos(A * 16.f + D * 0.35f) > 0.f ? P.Main : P.Dark)); });
			// le colonne, scanalate, coi capitelli
			constexpr int32 N = 12;
			for (int32 k = 0; k < N; ++k)
			{
				const float A = (k + 0.5f) / N * 2.f * PI, Cx = FMath::Cos(A) * R, Cy = FMath::Sin(A) * R;
				S.Turned(Cx, Cy, 3.2f, 3.f, 32.f, [&](const V3& L, float D, float An) -> uint8
				{
					if (L.Z < 5.f || L.Z > 29.f) { return D < 3.f ? P.Trim : (uint8)0; }
					const float Rr = 2.35f - 0.25f * (L.Z - 5.f) / 24.f;
					return D < Rr ? (FMath::Cos(An * 8.f) < -0.4f ? P.Alt : P.Main) : (uint8)0;
				});
				// le costole della cupola fino al lucernario
				S.Curve(V3(Cx, Cy, 36.f), V3(Cx * 0.95f, Cy * 0.95f, 56.f), V3(Cx * 0.32f, Cy * 0.32f, 60.f), 1.5f, 1.2f, 14, [&](int32 i, float) { return i % 5 == 0 ? P.Trim : P.Main; });
				// statue di angeli sul cornicione: corpo, ali, aureola
				if (k % 2 == 0)
				{
					const V3 B(Cx * 1.06f, Cy * 1.06f, 37.f);
					S.Cap(B, B + V3(0, 0, 5.f), 1.8f, 1.1f, P.Main);
					S.Ell(B + V3(0, 0, 7.4f), V3(1.2f), P.Trim);
					const V3 Tn(-FMath::Sin(A), FMath::Cos(A), 0.f);
					for (const float s : { -1.f, 1.f }) { S.Cap(B + V3(0, 0, 4.5f), B + Tn * (s * 3.6f) + V3(0, 0, 8.5f), 0.9f, 0.6f, P.Alt); }
				}
			}
			// la trabeazione: marmo, fregio d'oro
			S.Turned(0.f, 0.f, R + 3.f, 32.f, 37.f, [&](const V3& L, float D, float A) -> uint8 { if (D < R - 2.6f) { return 0; } return L.Z < 33.f || L.Z > 36.f ? P.Trim : (FMath::Cos(A * 36.f) > 0.3f ? P.Dark : P.Main); });
			// il guscio della cupola fra le costole (meta' e' vetro d'oro)
			S.Turned(0.f, 0.f, R + 1.f, 37.f, 61.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = (L.Z - 36.f) / 25.f, Rr = R * FMath::Sqrt(FMath::Max(0.f, 1.f - T * T * 0.92f));
				if (D > Rr || D < Rr - 1.2f || D < R * 0.3f) { return 0; }
				return FMath::Cos(A * 12.f) > -0.35f ? (FMath::Fmod(L.Z, 7.f) < 1.f ? P.Trim : (uint8)WindowLit) : P.Main;
			});
			S.Ring(V3(0, 0, 60.f), R * 0.32f, 1.5f, V3(1, 0, 0), V3(0, 1, 0), P.Trim);
			// sopra il lucernario: tre anelli storti tenuti da un'asta
			S.Cap(V3(0, 0, 3.f), V3(0, 0, 11.f), 2.4f, 1.6f, P.Main);
			S.Cap(V3(0, 0, 11.f), V3(0, 0, 88.f), 0.9f, 0.7f, P.Glow);
			for (int32 k = 0; k < 3; ++k)
			{
				const float T = 0.35f + k * 1.05f, Rr = 12.f - k * 3.f; const V3 C(0, 0, 76.f), U(FMath::Cos(T), FMath::Sin(T), 0.f), W(-FMath::Sin(T) * 0.8f, FMath::Cos(T) * 0.8f, 0.6f);
				S.RingFn(C, Rr, 1.1f, U, W, [&](float F, const V3&) { return ((int32)(F * 24.f) % 4) == 0 ? P.Glow : P.Trim; });
				S.Cap(C - U * Rr, C + U * Rr, 0.6f, 0.6f, P.Trim);
			}
			// quattro vasche d'acqua tutt'intorno
			for (int32 k = 0; k < 4; ++k) { const float A = k * PI * 0.5f + PI * 0.25f; S.Turned(FMath::Cos(A) * (R + 5.5f), FMath::Sin(A) * (R + 5.5f), 3.4f, 0.f, 2.f, [&](const V3& L, float D, float) -> uint8 { return D > 2.4f ? P.Trim : (L.Z < 1.4f ? (uint8)Crystal : (uint8)0); }); }
		}

		void Gardens(FSculptor& S, const FPalette& P, float Q)
		{
			const float B0 = FMath::Min(Q - 1.5f, 21.f);
			constexpr int32 N = 5; constexpr float Hs = 9.f;
			for (int32 k = 0; k < N; ++k)
			{
				const float H = B0 - k * 3.9f, Z = k * Hs;
				S.BoxFn(V3(-H, -H, Z), V3(H, H, Z + Hs + 1.f), [&](const V3& L) -> uint8
				{
					const float Ax = FMath::Abs(L.X), Ay = FMath::Abs(L.Y), M = FMath::Max(Ax, Ay), Al = Ax > Ay ? L.Y : L.X;
					if (Ax + Ay > H * 1.62f) { return 0; }   // gli spigoli tagliati
					const bool bOut = M > H - 1.2f || Ax + Ay > H * 1.62f - 1.5f;
					if (L.Z > Z + Hs) { return bOut ? P.Trim : (uint8)0; }                       // il parapetto
					if (L.Z > Z + Hs - 1.f) { return M > H - 4.2f ? (uint8)(FMath::Abs(FMath::Fmod(Al + 60.f, 6.f) - 3.f) < 1.6f ? LeafGold : Moss) : P.Main; }
					// le arcate, con la luce calda in fondo
					const float U = FMath::Fmod(Al + 60.f, 6.f) - 3.f, Zr = L.Z - Z;
					if (M > H - 3.4f && Zr < 5.6f - U * U * 0.45f && FMath::Abs(U) < 2.1f) { return M > H - 2.4f ? (uint8)0 : (uint8)WindowLit; }
					return bOut ? (FMath::Abs(U) > 2.4f ? P.Trim : P.Main) : P.Alt;
				});
				// le cascate: scendono da ogni terrazza nel canale di sotto
				if (k > 0) { for (int32 q = 0; q < 3; ++q) { const V3 D = q == 0 ? V3(0, 1, 0) : (q == 1 ? V3(0, -1, 0) : V3(-1, 0, 0)), T(-D.Y, D.X, 0.f); S.CapFn(D * (H + 0.6f) + V3(0, 0, Z + Hs), D * (H + 1.1f) + V3(0, 0, Z), 1.6f, 1.9f, [&](const V3& L, float) -> uint8 { return FMath::Fmod(FMath::Abs(L | T) * 3.f, 2.f) < 1.4f ? (uint8)Crystal : (uint8)Ice; }); } }
			}
			// lo scalone davanti
			for (int32 k = 0; k < N * 9; ++k) { const float Z = (float)k, X = B0 + 0.5f - k * 0.4333f; S.BoxFn(V3(X - 1.6f, -3.f, FMath::Max(0.f, Z - 3.f)), V3(X, 3.f, Z + 1.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.Y) > 2.f ? P.Trim : P.Main; }); S.BoxFn(V3(X - 1.6f, -2.f, Z + 1.f), V3(X + 1.f, 2.f, Z + 6.f), [&](const V3&) { return FSculptor::Dig; }); }
			// gli alberi d'oro sulle terrazze
			FRng Rn(S.Seed ^ 0x6A2Du);
			for (int32 k = 0; k < N; ++k)
			{
				const float H = B0 - k * 3.9f - 2.3f, Z = (k + 1) * Hs;
				for (int32 c = 0; c < 4; ++c) for (const float t : { -0.42f, 0.42f })
				{
					if (c == 0 && k == N - 1) { continue; }
					const V3 A = c == 0 ? V3(H, t * H, Z) : (c == 1 ? V3(-H, t * H, Z) : (c == 2 ? V3(t * H, H, Z) : V3(t * H, -H, Z)));
					const float Ht = Rn.R(4.5f, 7.5f), Rr = Rn.R(2.2f, 3.4f);
					S.Cap(A, A + V3(Rn.R(-1, 1), Rn.R(-1, 1), Ht), 0.8f, 0.6f, Bark);
					S.EllFn(A + V3(0, 0, Ht + 1.f), V3(Rr, Rr, Rr * 0.85f), [&](const V3& L, float K) -> uint8 { return K > 0.5f && Hash01(Hash((int32)(L.X * 2.f + 300), (int32)(L.Y * 2.f + 300) * 91 + (int32)(L.Z * 2.f), S.Seed)) < 0.22f ? (uint8)0 : (uint8)LeafGold; });
				}
			}
			// in cima: il tempietto e la guglia con l'anello
			const float Zt = N * Hs;
			for (int32 k = 0; k < 6; ++k) { const float A = k / 6.f * 2.f * PI; S.Cap(V3(FMath::Cos(A) * 3.8f, FMath::Sin(A) * 3.8f, Zt), V3(FMath::Cos(A) * 3.8f, FMath::Sin(A) * 3.8f, Zt + 10.f), 0.9f, 0.8f, P.Main); }
			S.Ell(V3(0, 0, Zt + 3.f), V3(1.8f, 1.8f, 3.f), P.Glow);
			S.Turned(0.f, 0.f, 5.5f, Zt + 10.f, Zt + 34.f, [&](const V3& L, float D, float) -> uint8 { const float Zr = L.Z - Zt - 10.f, R = Zr < 2.f ? 5.4f : 4.4f * FMath::Pow(1.f - (Zr - 2.f) / 22.f, 1.6f) + 0.5f; return D < R ? (Zr < 2.f || FMath::Fmod(Zr, 6.f) < 1.f ? P.Trim : P.Main) : (uint8)0; });
			S.Ring(V3(0, 0, Zt + 24.f), 7.f, 0.9f, V3(1, 0, 0), V3(0, 0.96f, 0.28f), P.Glow);
			for (const float s : { -1.f, 1.f }) { S.Cap(V3(0, 0, Zt + 24.f), V3(s * 7.f, 0.f, Zt + 24.f), 0.6f, 0.6f, P.Trim); }
		}

		void HeavenGate(FSculptor& S, const FPalette& P, float Q)
		{
			const float R = FMath::Min(Q - 1.f, 21.f);
			const V3 C(0.f, 0.f, R + 6.f), Y(0, 1, 0), Z(0, 0, 1);
			// la scalinata che ci passa sotto
			for (int32 k = 0; k < 6; ++k) { const float X = 18.f - k * 1.6f; S.BoxFn(V3(-X, -R * 0.62f, k * 1.f), V3(X, R * 0.62f, k + 1.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.X) > X - 1.f ? P.Main : (FMath::Abs(L.Y) < 3.f ? P.Dark : P.Alt); }); }
			// l'anello grande, con gli occhi del serafino
			S.RingFn(C, R, 3.f, Y, Z, [&](float T, const V3& L) -> uint8 { if (FMath::Abs(L.X) > 2.2f) { return P.Trim; } return ((int32)(T * 60.f) % 5) == 0 ? P.Trim : P.Main; });
			for (int32 k = 0; k < 14; ++k)
			{
				const float A = k / 14.f * 2.f * PI; const V3 D(0.f, FMath::Cos(A), FMath::Sin(A));
				if (D.Z < -0.8f) { continue; }
				for (const float s : { -1.f, 1.f }) { S.EllFn(C + D * R + V3(s * 2.6f, 0, 0), V3(1.8f, 2.2f, 2.2f), [&](const V3& L, float) -> uint8 { const float E = FVector3f::Dist(V3(0.f, L.Y, L.Z), V3(0.f, C.Y + D.Y * R, C.Z + D.Z * R)); return E < 0.8f ? (uint8)Pupil : (E < 1.6f ? (uint8)IrisGold : (uint8)EyeWhite); }); }
				if ((k & 1) == 0) { S.Cap(C + D * (R + 2.f), C + D * (R + 8.f), 1.3f, 0.5f, P.Trim); }
			}
			// gli anelli di dentro, girati, legati a quello grande
			for (int32 k = 0; k < 2; ++k)
			{
				const float T = 0.55f + k * 0.7f, Rr = R - 5.5f - k * 4.f; const V3 U = k == 0 ? V3(FMath::Sin(T), FMath::Cos(T), 0.f) : V3(0, 1, 0), W = k == 0 ? Z : V3(FMath::Sin(T), 0.f, FMath::Cos(T));
				S.RingFn(C, Rr, 1.2f, U, W, [&](float F, const V3&) { return ((int32)(F * 36.f) % 3) == 0 ? P.Glow : P.Trim; });
				for (const float s : { -1.f, 1.f }) { S.Cap(C + (k == 0 ? W : U) * (s * Rr), C + (k == 0 ? Z : Y) * (s * R), 0.8f, 0.8f, P.Trim); }
			}
			// le ali ai lati, che lo tengono
			for (const float s : { -1.f, 1.f })
			{
				S.Curve(V3(0.f, s * R * 0.7f, 0.f), V3(0.f, s * (R + 4.f), 8.f), V3(0.f, s * R, C.Z), 4.f, 2.6f, 10, [&](int32 i, float) { return i % 4 == 0 ? P.Trim : P.Main; });
				for (int32 f = 0; f < 7; ++f) { const float T = f / 6.f; const V3 A(0.f, s * (R - 1.f), C.Z + T * 12.f); S.CapFn(A, A + V3(-3.f + f, s * FMath::Min(Q - R + 7.f, 9.f) * (1.f - 0.4f * T), 9.f + T * 9.f), 1.7f, 0.7f, [&](const V3&, float K) { return K > 0.8f ? P.Trim : P.Main; }); }
			}
			// gli obelischi agli angoli
			const float E = Q - 3.f;
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				S.BoxFn(V3(sx * E - 2.f, sy * E - 2.f, 0.f), V3(sx * E + 2.f, sy * E + 2.f, 22.f), [&](const V3& L) -> uint8 { const float H = L.Z < 3.f ? 2.f : FMath::Lerp(1.6f, 0.5f, (L.Z - 3.f) / 19.f); return FMath::Abs(L.X - sx * E) < H && FMath::Abs(L.Y - sy * E) < H ? (L.Z > 19.f ? P.Glow : (FMath::Fmod(L.Z, 6.f) < 1.f ? P.Trim : P.Main)) : (uint8)0; });
			}
		}

		// ------------------------------------------------------------------ FNORD
		void Skull(FSculptor& S, const FPalette& P, float Q)
		{
			const float K0 = FMath::Min(1.f, Q / 23.f);
			auto V = [K0](float X, float Y, float Z) { return V3(X, Y, Z) * K0; };
			// la mandibola: due rami che si chiudono davanti; in mezzo si cammina
			for (const float s : { -1.f, 1.f })
			{
				S.Curve(V(-12.f, s * 13.f, 18.f), V(-8.f, s * 15.f, 1.f), V(20.f, s * 5.f, 2.f), 3.4f * K0, 2.6f * K0, 12, [&](int32, float) { return P.Alt; });
				for (int32 k = 0; k < 6; ++k) { const float T = k / 5.f; const V3 A = V(FMath::Lerp(2.f, 19.f, T), s * FMath::Lerp(12.5f, 6.f, T), 3.5f); S.Cap(A, A + V(0.6f, -s * 0.4f, 5.5f - (k % 2) * 1.5f), 1.3f * K0, 0.5f, Bone); }
			}
			// il cranio, vuoto dentro, con le crepe
			S.EllFn(V(-4.f, 0.f, 30.f), V(18.5f, 15.f, 17.f), [&](const V3& L, float K) -> uint8
			{
				if (K < 0.82f) { return L.Z < 16.f * K0 ? P.Dark : FSculptor::Dig; }
				const float C = FMath::Sin(L.X * 0.6f + FMath::Sin(L.Y * 0.8f) * 1.5f) * FMath::Cos(L.Z * 0.45f + L.Y * 0.3f);
				return FMath::Abs(C) < 0.05f ? P.Dark : (FMath::Sin(L.Z * 0.9f + L.Y * 0.2f) > 0.75f ? P.Alt : P.Main);
			});
			// il muso e i denti di sopra
			S.EllFn(V(13.f, 0.f, 20.f), V(11.f, 8.5f, 8.5f), [&](const V3& L, float) -> uint8 { return L.Z < 15.f * K0 ? (uint8)0 : (FMath::Sin(L.X * 0.8f) > 0.7f ? P.Alt : P.Main); });
			for (const float s : { -1.f, 1.f }) for (int32 k = 0; k < 7; ++k) { const float T = k / 6.f; const V3 A = V(FMath::Lerp(1.f, 22.f, T), s * FMath::Lerp(9.5f, 3.f, T * T), 15.5f); S.Cap(A, A + V(1.f, 0.f, k == 4 ? -9.f : -5.f), 1.6f * K0, 0.5f, Bone); }
			for (const float s : { -1.f, 1.f })
			{
				// le orbite, con la luce in fondo, e le arcate
				S.EllFn(V(9.f, s * 7.4f, 32.f), V(7.f, 4.8f, 5.2f), [&](const V3&, float) { return FSculptor::Dig; });
				S.EllFn(V(5.f, s * 7.f, 32.f), V(2.8f, 2.8f, 2.8f), [&](const V3&, float) { return P.Glow; });
				S.Cap(V(3.f, s * 7.f, 32.f), V(-6.f, s * 6.f, 32.f), 1.f, 1.f, P.Dark);
				S.Curve(V(7.f, s * 13.f, 34.f), V(14.f, s * 8.f, 42.f), V(14.f, s * 1.5f, 37.f), 2.f * K0, 1.6f * K0, 8, [&](int32, float) { return P.Alt; });
				S.EllFn(V(23.f, s * 2.4f, 23.f), V(4.f, 1.5f, 2.4f), [&](const V3&, float) { return FSculptor::Dig; });   // le narici
				// le corna: due grandi, a spirale, e due piccole
				V3 Prev = V(-6.f, s * 12.f, 40.f);
				for (int32 k = 1; k <= 16; ++k)
				{
					const float T = k / 16.f, A = T * 3.7f; const V3 N = V(-6.f - FMath::Sin(A) * 13.f, s * (12.f + 9.f * FMath::Sin(T * 2.4f)), 40.f + (1.f - FMath::Cos(A)) * 13.f + T * 5.f);
					S.Cap(Prev, N, FMath::Lerp(4.2f, 1.f, (k - 1) / 16.f) * K0, FMath::Lerp(4.2f, 1.f, T) * K0, k % 3 == 0 ? P.Alt : P.Trim); Prev = N;
				}
				S.Curve(V(4.f, s * 9.f, 42.f), V(6.f, s * 13.f, 52.f), V(13.f, s * 13.f, 56.f), 2.2f * K0, 0.7f, 7, [&](int32, float) { return P.Trim; });
			}
			// funghi luminosi e radici di carne attorno
			FRng Rn(S.Seed ^ 0x5C11u);
			for (int32 k = 0; k < 9; ++k)
			{
				const float A = Rn.R(0.f, 2.f * PI), D = Rn.R(16.f, 21.f) * K0, H = Rn.R(3.f, 8.f), R = Rn.R(1.6f, 3.4f); const V3 B(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
				if (B.X > 8.f && FMath::Abs(B.Y) < 8.f) { continue; }
				S.Cap(B, B + V3(0, 0, H), 0.7f, 0.6f, PaleCap);
				S.EllFn(B + V3(0, 0, H), V3(R, R, R * 0.6f), [&](const V3& L, float) -> uint8 { return L.Z < H ? (uint8)0 : (((int32)(L.X * 2.f + 90) + (int32)(L.Y * 2.f + 90)) % 4 == 0 ? P.Glow : (uint8)FungusCap); });
			}
		}

		void Hive(FSculptor& S, const FPalette& P, float Q)
		{
			const float B0 = FMath::Min(Q - 5.f, 16.f);
			auto Axis = [](float Z) { return V3(FMath::Sin(Z * 0.055f) * 4.f, FMath::Cos(Z * 0.047f) * 4.f - 4.f, Z); };
			auto Rad = [B0](float Z) { const float T = Z / 92.f; return B0 * (1.f - 0.62f * T) * (0.86f + 0.14f * FMath::Cos(Z * 0.42f)); };
			V3 Ax[93]; float Rd[93];
			for (int32 z = 0; z < 93; ++z) { Ax[z] = Axis(z + 0.5f); Rd[z] = Rad(z + 0.5f); }
			// il corpo a rigonfiamenti, storto, cavo, coi nervi a spirale
			S.Vol(V3(-B0 - 6.f, -B0 - 9.f, 0.f), V3(B0 + 6.f, B0 + 6.f, 92.f), [&](const V3& L) -> uint8
			{
				if (L.Z < 0.f || L.Z > 92.f) { return 0; }
				const int32 Zi = FMath::Clamp((int32)L.Z, 0, 92); const V3 C = Ax[Zi]; const float R = Rd[Zi], Dx = L.X - C.X, Dy = L.Y - C.Y, D = FMath::Sqrt(Dx * Dx + Dy * Dy);
				if (D > R + 1.3f) { return 0; }
				if (D < R - 3.f && L.Z > 8.f) { return FMath::Fmod(L.Z, 18.f) < 1.f && D > 3.5f ? P.Trim : FSculptor::Dig; }
				const float A = FMath::Atan2(Dy, Dx);
				const float Rib = FMath::Cos(A * 5.f + L.Z * 0.13f), Re = R + (Rib > 0.86f ? 1.3f : 0.f);
				if (D > Re || L.Z < 0.f || L.Z > 92.f) { return 0; }
				// le celle: buchi ovali in fila sfalsata, con la luce dentro
				const float Row = FMath::Floor(L.Z / 9.f), Cz = (FMath::Fmod(L.Z, 9.f) - 4.5f) / 3.2f, Ca = (FMath::Frac(A / (2.f * PI) * 7.f + ((int32)Row & 1) * 0.5f) - 0.5f) * 2.f * PI * R / 7.f / 2.5f;
				const bool bCell = L.Z > 9.f && L.Z < 86.f && Cz * Cz + Ca * Ca < 1.f && Rib < 0.86f;
				if (D < R - 3.f) { return FMath::Fmod(L.Z, 18.f) < 1.f && D > 3.5f ? P.Trim : FSculptor::Dig; }   // i piani
				if (L.Z < 8.f && Dx > 0.f && FMath::Abs(Dy) < 3.f - FMath::Max(0.f, L.Z - 5.f)) { return FSculptor::Dig; }   // la bocca: si entra
				if (bCell) { return D < R - 2.f ? P.Glow : FSculptor::Dig; }
				return Rib > 0.86f ? P.Alt : (FMath::Sin(L.Z * 0.42f) < -0.8f ? P.Dark : P.Main);
			});
			// la rampa a spirale dentro
			S.Turned(0.f, -1.f, B0 + 4.f, 1.f, 74.f, [&](const V3& L, float, float) -> uint8
			{
				const int32 Zi = FMath::Clamp((int32)L.Z, 0, 92); const V3 C = Ax[Zi]; const float D = FMath::Sqrt(FMath::Square(L.X - C.X) + FMath::Square(L.Y - C.Y)), R = Rd[Zi];
				if (D < R - 5.6f || D > R - 2.4f) { return 0; }
				const float A = FMath::Atan2(L.Y - C.Y, L.X - C.X);
				const float H = FMath::Frac((L.Z - A / (2.f * PI) * 18.f) / 18.f) * 18.f;
				return H < 1.1f ? P.Alt : (H < 6.f ? FSculptor::Dig : (uint8)0);
			});
			// le radici
			for (int32 k = 0; k < 9; ++k)
			{
				const float A = (k + 0.4f) / 9.f * 2.f * PI; if (FMath::Abs(FMath::UnwindRadians(A)) < 0.3f) { continue; }
				const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f);
				S.Curve(D * (B0 - 3.f) + V3(0, 0, 16.f), D * (B0 + 3.f) + V3(0, 0, 9.f), D * FMath::Min(Q - 1.5f, B0 + 7.f) - V3(0, 0, 1.f), 2.8f, 1.3f, 8, [&](int32, float) { return P.Dark; });
			}
			// in cima gli artigli che si chiudono sull'uovo
			const V3 Top = Axis(92.f);
			for (int32 k = 0; k < 6; ++k) { const float A = k / 6.f * 2.f * PI; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f); S.Curve(Top + D * 5.f - V3(0, 0, 3.f), Top + D * 14.f + V3(0, 0, 8.f), Top + D * 3.f + V3(0, 0, 22.f), 1.9f, 0.6f, 10, [&](int32 i, float) { return i % 4 == 0 ? P.Alt : P.Trim; }); }
			S.EllFn(Top + V3(0, 0, 6.f), V3(4.6f, 4.6f, 7.f), [&](const V3& L, float) -> uint8 { return FMath::Sin(L.Z * 1.1f + L.X) > 0.7f ? P.Dark : P.Glow; });
			S.Cap(Top - V3(0, 0, 5.f), Top + V3(0, 0, 2.f), 4.f, 3.f, P.Alt);
		}

		void Ribcage(FSculptor& S, const FPalette& P, float Q)
		{
			const float L0 = Q - 1.f, W0 = FMath::Min(Q - 3.f, 19.f);
			auto Spine = [L0](float T) { return V3(FMath::Lerp(-L0, L0 * 0.8f, T), 0.f, 26.f + 14.f * FMath::Sin(FMath::Clamp(T * 1.05f, 0.f, 1.f) * PI)); };
			// la schiena: vertebre con le spine
			for (int32 k = 0; k < 14; ++k)
			{
				const V3 A = Spine(k / 13.f), B = Spine(FMath::Min(1.f, (k + 0.7f) / 13.f));
				S.Cap(A, B, 2.8f, 2.5f, P.Main);
				S.Cap(A, A + V3(-3.f, 0.f, 8.f + 3.f * FMath::Sin(k / 13.f * PI)), 1.5f, 0.5f, P.Trim);
				for (const float s : { -1.f, 1.f }) { S.Cap(A, A + V3(0.f, s * 5.f, 2.f), 1.3f, 0.8f, P.Alt); }
			}
			// le costole: sei coppie, piantate per terra
			for (int32 k = 0; k < 6; ++k)
			{
				const float T = 0.1f + k * 0.145f; const V3 A = Spine(T); const float W = W0 * (0.78f + 0.22f * FMath::Sin(T * PI));
				for (const float s : { -1.f, 1.f })
				{
					S.Curve(A, V3(A.X + 1.f, s * W * 1.75f, A.Z + 1.f), V3(A.X + 3.f, s * W * 0.62f, -2.f), 2.2f, 1.2f, 18, [&](int32 i, float) { return i % 6 == 0 ? P.Alt : P.Main; });
				}
				// membrane di ragnatela fra una costola e l'altra, in alto
				if (k < 5) { for (const float s : { -1.f, 1.f }) for (int32 w = 0; w < 3; ++w) { const float Z = A.Z - 4.f - w * 6.f; S.Cap(V3(A.X + 1.f, s * W * (0.72f + 0.08f * w), Z), V3(A.X + L0 * 0.26f, s * W * (0.72f + 0.08f * w), Z - 2.f), 0.45f, 0.45f, WebDense); } }
			}
			// il cuore appeso alle vene
			const V3 H(0.f, 0.f, 20.f);
			S.EllFn(H, V3(6.f, 6.8f, 8.f), [&](const V3& L, float K) -> uint8 { const float N = FMath::Sin(L.X * 0.9f + FMath::Sin(L.Z * 0.6f) * 2.f) + FMath::Sin(L.Y * 0.8f + L.Z * 0.4f); return K > 0.7f && N > 1.2f ? P.Glow : (N < -1.f ? (uint8)Vein : (uint8)FleshRed); });
			S.Ell(H + V3(1.f, -4.f, 6.f), V3(3.6f, 3.4f, 3.6f), FleshRed); S.Ell(H + V3(0.f, 4.f, 6.5f), V3(3.2f), FleshDark);
			for (int32 k = 0; k < 5; ++k) { const float A = k * 1.3f; S.Curve(H + V3(FMath::Cos(A) * 3.f, FMath::Sin(A) * 3.f, 6.f), H + V3(FMath::Cos(A) * 7.f, FMath::Sin(A) * 7.f, 13.f), Spine(0.42f + k * 0.05f), 1.4f, 0.9f, 8, [](int32 i, float) { return i % 2 ? Vein : FleshDark; }); }
			for (int32 k = 0; k < 4; ++k) { const float A = k * PI * 0.5f + 0.7f; S.Curve(H - V3(0, 0, 6.f), H + V3(FMath::Cos(A) * 5.f, FMath::Sin(A) * 5.f, -12.f), V3(FMath::Cos(A) * 12.f, FMath::Sin(A) * 9.f, -1.f), 1.3f, 1.f, 8, [](int32, float) { return Vein; }); }
			// le pozze verdi e le uova
			FRng Rn(S.Seed ^ 0x71Bu);
			for (int32 k = 0; k < 4; ++k) { const float Cx = Rn.R(-14.f, 14.f), Cy = Rn.R(-9.f, 9.f), R = Rn.R(2.5f, 4.5f); S.Turned(Cx, Cy, R, -2.f, 0.f, [&](const V3&, float D, float) -> uint8 { return D > R - 1.f ? P.Alt : (uint8)ToxicGoo; }); }
			for (int32 k = 0; k < 8; ++k) { const float A = Rn.R(0.f, 2.f * PI), R = Rn.R(1.2f, 2.4f); const V3 B(FMath::Cos(A) * Rn.R(9.f, 15.f), FMath::Sin(A) * 9.f, R * 0.6f); S.EllFn(B, V3(R, R, R * 1.3f), [&](const V3& L, float) -> uint8 { return ((int32)(L.X * 2.f + 90) + (int32)(L.Z * 2.f + 90)) % 5 == 0 ? (uint8)WebDense : P.Glow; }); }
		}

		void Tentacles(FSculptor& S, const FPalette& P, float Q)
		{
			const float R0 = FMath::Min(Q - 11.f, 11.f);
			// la fossa coi denti e il liquido
			S.Turned(0.f, 0.f, R0 + 3.f, -5.f, 4.f, [&](const V3& L, float D, float A) -> uint8
			{
				if (D < R0) { return L.Z < -2.f ? (uint8)ToxicGoo : FSculptor::Dig; }
				const float H = 1.5f + 2.f * FMath::Cos((D - R0 - 1.5f) / 1.5f * 1.2f);
				return L.Z < H ? (FMath::Cos(A * 14.f) > 0.6f ? P.Alt : (uint8)FleshRed) : (uint8)0;
			});
			for (int32 k = 0; k < 18; ++k) { const float A = k / 18.f * 2.f * PI; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f); S.Cap(D * (R0 + 0.6f) + V3(0, 0, 2.f), D * (R0 - 4.f - (k & 1) * 1.5f) + V3(0, 0, 5.f), 1.3f, 0.5f, Bone); }
			// i tentacoli: si alzano, si aprono, si arricciano; ventose accese
			constexpr int32 N = 7;
			FRng Rn(S.Seed ^ 0x7E4u);
			for (int32 k = 0; k < N; ++k)
			{
				const float A0 = (k + Rn.R(-0.15f, 0.15f)) / N * 2.f * PI, H = Rn.R(38.f, 66.f), Tw = Rn.R(-0.9f, 0.9f), Out = FMath::Min(Q - R0 - 4.f, 9.f);
				const V3 B(FMath::Cos(A0) * (R0 + 4.f), FMath::Sin(A0) * (R0 + 4.f), -1.f);
				V3 Prev = B; constexpr int32 M = 26;
				for (int32 i = 1; i <= M; ++i)
				{
					const float T = i / (float)M, Curl = FMath::Max(0.f, T - 0.72f) / 0.28f, An = A0 + Tw * T;
					const float Rr = R0 + 4.f + Out * FMath::Sin(T * 2.6f) - Curl * Curl * 12.f, Z = H * FMath::Sin(FMath::Min(T, 0.86f) / 0.86f * 1.45f) - Curl * Curl * 9.f;
					const V3 Pn(FMath::Cos(An) * Rr, FMath::Sin(An) * Rr, Z);
					const float Ra = FMath::Lerp(3.6f, 0.9f, (i - 1) / (float)M), Rb = FMath::Lerp(3.6f, 0.9f, T);
					S.CapFn(Prev, Pn, Ra, Rb, [&](const V3& L, float) -> uint8 { const float D = (L.X * FMath::Cos(An) + L.Y * FMath::Sin(An)) - Rr; return D < -0.35f * Rb ? P.Alt : (T > 0.8f || FMath::Fmod(L.Z + 40.f, 7.f) < 1.f ? P.Trim : P.Dark); });   // il ventre chiaro, il dorso scuro
					// le ventose, dalla parte di dentro
					if (i % 2 == 0 && i < M - 1) { const V3 In = V3(-FMath::Cos(An), -FMath::Sin(An), 0.15f); S.Ell(Pn + In * (Rb * 0.85f), V3(FMath::Max(0.9f, Rb * 0.45f)), P.Glow); }
					Prev = Pn;
				}
				S.Ell(Prev, V3(1.6f), P.Glow);
			}
			// il bulbo in mezzo
			S.Cap(V3(0, 0, -4.f), V3(0, 0, 6.f), 2.6f, 2.f, FleshRed);
			S.Eyeball(V3(0, 0, 11.f), 5.5f, V3(0.8f, 0.f, 0.6f), P.Glow);
		}
	}

	// ------------------------------------------------------------------ GLI INCROCI
	void StampCrossing(FStamp& St, int32 X, int32 Y, int32 Ground, uint8 Style, int32 Pl, uint32 InSeed, bool bAlive)
	{
		if (X + 16 < St.X0 || X - 16 > St.X0 + ChunkSize || Y + 16 < St.Y0 || Y - 16 > St.Y0 + ChunkSize) { return; }
		FRng Rn(InSeed);
		FSculptor S{ St, FVector3f(X, Y, Ground), Rn.I(0, 3), InSeed };
		const FPalette P = PaletteOf(Style, Pl);
		constexpr float E = 8.5f;
		if (Style == 0)
		{
			// UN DADO DI SCHERMI appeso in mezzo all'incrocio: quattro pali, le travi, i cavi. Ogni faccia ha il suo cartellone
			const float Z0 = 15.f, Z1 = 27.f, H = 6.f;
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				S.BoxFn(V3(sx * E - 1.f, sy * E - 1.f, -8.f), V3(sx * E + 1.f, sy * E + 1.f, 30.f), [&](const V3& L) -> uint8 { return L.Z < 3.f ? (uint8)Hazard : (FMath::Fmod(L.Z, 7.f) < 1.f ? P.Main : P.Trim); });
				S.Cap(V3(sx * E, sy * E, 29.f), V3(sx * 4.f, sy * 4.f, 29.f), 0.8f, 0.8f, P.Trim);
				S.Cap(V3(sx * 4.f, sy * 4.f, 29.f), V3(sx * 4.f, sy * 4.f, Z1), 0.45f, 0.45f, Cable);
				S.Curve(V3(sx * E, sy * E, 28.f), V3(sx * E, 0.f, 20.f), V3(sx * E, -sy * E, 28.f), 0.45f, 0.45f, 14, [](int32, float) { return Cable; });
				S.Ell(V3(sx * E, sy * E, 31.f), V3(1.2f), P.Glow);
			}
			const int32 Dead = bAlive ? -1 : Rn.I(0, 5);
			S.BoxFn(V3(-H, -H, Z0), V3(H, H, Z1), [&](const V3& L) -> uint8
			{
				const float Ax = FMath::Abs(L.X), Ay = FMath::Abs(L.Y);
				if (Ax < H - 1.f && Ay < H - 1.f) { return L.Z < Z0 + 1.f ? P.Main : (uint8)0; }
				const int32 Face = Ax > Ay ? (L.X > 0.f ? 0 : 1) : (L.Y > 0.f ? 2 : 3);
				const float U = Ax > Ay ? L.Y : L.X, W = L.Z - (Z0 + Z1) * 0.5f;
				if (L.Z < Z0 + 1.f || L.Z > Z1 - 1.f) { return P.Glow; }
				if (FMath::Abs(U) > H - 1.f) { return P.Trim; }
				if (Face == Dead) { return Hash01(Hash((int32)(U * 2.f + 90.f), (int32)(L.Z * 2.f), InSeed)) < 0.25f ? (uint8)Rebar : (uint8)GlassDark; }
				if (((Face + (InSeed >> 4)) & 1) == 0)
				{
					const float K = U * U / 20.f + W * W / 9.f;   // l'occhio
					return K < 0.06f ? (uint8)Pupil : (K < 0.3f ? P.Glow : (K < 1.f ? (uint8)EyeWhite : (uint8)GlassDark));
				}
				const uint32 G = Hash((int32)FMath::Floor(FMath::Abs(U) / 1.f), (int32)FMath::Floor(L.Z), InSeed + Face * 77u);   // le scritte: segni a specchio
				return Hash01(G) < 0.42f ? (uint8)(Face & 1 ? NeonCyan : NeonPink) : (uint8)(FMath::Fmod(L.Z, 4.f) < 1.f ? ScreenBlue : GlassDark);
			});
		}
		else if (Style == 1)
		{
			// LA CROCIERA DI MARMO: quattro archi che si incontrano sopra l'incrocio, il lampadario d'oro, le vasche coi fiori
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				S.Cap(V3(sx * E, sy * E, -8.f), V3(sx * E, sy * E, 9.f), 1.9f, 1.5f, P.Main);
				S.Turned(sx * E, sy * E, 2.7f, 8.f, 11.f, [&](const V3&, float, float) { return P.Trim; });
				S.Curve(V3(sx * E, sy * E, 10.f), V3(sx * E, sy * E, 25.f), V3(0.f, 0.f, 25.f), 1.5f, 1.2f, 16, [&](int32 i, float) { return i % 5 == 0 ? P.Trim : P.Main; });
				S.Cap(V3(sx * E, sy * E, 11.f), V3(sx * E, sy * E, 20.f), 1.2f, 0.4f, P.Trim);
				S.Ell(V3(sx * E, sy * E, 20.5f), V3(1.1f), P.Glow);
				S.Turned(sx * E, sy * E, 3.6f, -2.f, 2.f, [&](const V3& L, float D, float A) -> uint8 { return D > 2.6f ? P.Main : (L.Z < 1.f ? (uint8)Moss : (FMath::Cos(A * 5.f) > 0.3f ? (uint8)LeafGold : (uint8)0)); });
			}
			S.Turned(0.f, 0.f, 4.6f, 24.f, 38.f, [&](const V3& L, float D, float) -> uint8 { const float R = L.Z < 26.f ? 4.5f : 3.4f * (1.f - (L.Z - 26.f) / 12.f) + 0.4f; return D < R ? (L.Z < 26.f || FMath::Fmod(L.Z, 4.f) < 1.f ? P.Trim : P.Main) : (uint8)0; });
			S.Cap(V3(0, 0, 24.f), V3(0, 0, 16.f), 0.5f, 0.5f, P.Trim);
			S.Ring(V3(0, 0, 16.f), 5.f, 0.8f, V3(1, 0, 0), V3(0, 1, 0), P.Trim);
			S.Ring(V3(0, 0, 16.f), 3.2f, 0.7f, V3(0.8f, 0, 0.6f), V3(0, 1, 0), P.Glow);
			S.Cap(V3(-5.f, 0, 16.f), V3(5.f, 0, 16.f), 0.5f, 0.5f, P.Trim); S.Cap(V3(0, -5.f, 16.f), V3(0, 5.f, 16.f), 0.5f, 0.5f, P.Trim);
			S.Ell(V3(0, 0, 16.f), V3(1.6f), P.Glow);
		}
		else
		{
			// LA TELA DEL RAGNO: quattro zanne d'osso, la tela tonda tesa in alto, il bozzolo grande appeso in mezzo
			const float Zt = 23.f;
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				S.Curve(V3(sx * E, sy * E, -8.f), V3(sx * 10.f, sy * 10.f, 18.f), V3(sx * 6.5f, sy * 6.5f, 32.f), 2.1f, 0.6f, 18, [&](int32 i, float T) { return T > 0.8f ? P.Trim : (i % 4 == 0 ? P.Alt : P.Main); });
				S.Cap(V3(sx * 9.f, sy * 9.f, 10.f), V3(sx * 11.f, sy * 11.f, 15.f), 1.f, 0.4f, P.Trim);
				S.Ell(V3(sx * E + sx, sy * E, 1.f), V3(2.f, 1.8f, 2.4f), P.Glow);
			}
			S.Vol(V3(-11.f, -11.f, Zt - 5.f), V3(11.f, 11.f, Zt + 1.f), [&](const V3& L) -> uint8
			{
				const float D = FMath::Sqrt(L.X * L.X + L.Y * L.Y), Zw = Zt - 4.f * FMath::Square(1.f - FMath::Min(1.f, D / 11.f));
				if (FMath::Abs(L.Z - Zw) > 0.5f || D > 13.5f) { return 0; }
				const float A = FMath::Atan2(L.Y, L.X), Sp = FMath::Abs(FMath::Frac(A / (2.f * PI) * 12.f + 0.5f) - 0.5f) * 2.f * PI * D / 12.f;
				return Sp < 0.55f || FMath::Fmod(D + 0.6f * FMath::Cos(A * 12.f), 3.2f) < 0.8f ? (uint8)WebDense : (uint8)0;
			});
			S.Cap(V3(0, 0, Zt - 4.f), V3(0, 0, 16.f), 0.6f, 0.6f, WebDense);
			S.EllFn(V3(0, 0, 12.f), V3(3.f, 3.f, 4.6f), [&](const V3& L, float K) -> uint8 { return FMath::Fmod(L.Z * 1.2f + FMath::Atan2(L.Y, L.X) * 1.3f + 20.f, 3.f) < 1.5f && K > 0.7f ? (uint8)WebDense : P.Glow; });
			for (int32 k = 0; k < 4; ++k) { const float A = Rn.R(0.f, 6.28f), D = Rn.R(4.f, 8.f), L0 = Rn.R(3.f, 8.f); const V3 T(FMath::Cos(A) * D, FMath::Sin(A) * D, Zt - 1.5f); S.Cap(T, T - V3(0, 0, L0), 0.45f, 0.45f, WebDense); S.Ell(T - V3(0, 0, L0 + 1.2f), V3(1.2f, 1.2f, 1.8f), P.Glow); }
		}
	}

	// ------------------------------------------------------------------ LE ISOLE SOSPESE DEI FEDELI
	void StampGoldIsland(FStamp& St, float X, float Y, float Z, float R, int32 Pl, uint32 InSeed)
	{
		if (X + R + 4.f < St.X0 || X - R - 4.f > St.X0 + ChunkSize || Y + R + 4.f < St.Y0 || Y - R - 4.f > St.Y0 + ChunkSize) { return; }
		FRng Rn(InSeed);
		FSculptor S{ St, FVector3f(X, Y, Z), Rn.I(0, 3), InSeed };
		const FPalette P = PaletteOf(1, Pl);
		const float K0 = R / 20.f;
		// la roccia: un cono rovesciato a denti, sopra il prato col bordo di marmo
		S.Vol(V3(-R, -R, -R * 1.5f), V3(R, R, 1.f), [&](const V3& L) -> uint8
		{
			const float D = FMath::Sqrt(L.X * L.X + L.Y * L.Y), A = FMath::Atan2(L.Y, L.X), Re = R * (0.93f + 0.07f * FMath::Cos(A * 5.f + 1.f));
			if (D > Re) { return 0; }
			if (L.Z > 0.f) { return D > Re - 1.4f ? P.Trim : (uint8)0; }
			if (L.Z > -1.f) { return D > Re - 3.f ? P.Main : (FMath::Abs(L.Y) < 1.8f || FMath::Abs(D - R * 0.45f) < 1.f ? P.Alt : (uint8)Moss); }
			if (L.Z > -3.f && D > Re - 3.f) { return P.Main; }
			const float T = D / Re, N = FMath::Sin(L.X * 0.7f + FMath::Sin(L.Y * 0.5f) * 1.7f) * FMath::Cos(L.Y * 0.6f), Low = -R * (1.f - T) * (1.05f + 0.35f * N) - 3.f * (1.f - T);
			return L.Z > Low ? (L.Z > -4.f ? (uint8)Dirt : (N > 0.55f ? P.Alt : (uint8)Rock)) : (uint8)0;
		});
		// in mezzo la guglia, con l'anello largo; attorno guglie piccole
		auto Spire = [&](float Cx, float Cy, float H, float B)
		{
			S.Turned(Cx, Cy, B + 1.f, -1.f, H, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = FMath::Max(0.f, L.Z) / H, Rr = B * FMath::Pow(1.f - T, 0.75f) * (1.f + 0.25f * FMath::Sin(T * 7.f)) + 0.4f;
				if (D > Rr) { return 0; }
				return FMath::Cos(A * 2.f) > 0.93f && T > 0.12f && T < 0.7f ? P.Glow : (FMath::Fmod(L.Z, H * 0.22f) < 1.f ? P.Trim : P.Main);
			});
		};
		Spire(0.f, 0.f, 34.f * K0, 5.2f * K0);
		S.RingFn(V3(0, 0, 19.f * K0), 11.f * K0, 1.1f, V3(1, 0, 0), V3(0, 0.97f, 0.24f), [&](float T, const V3&) { return ((int32)(T * 30.f) % 5) == 0 ? P.Glow : P.Trim; });
		for (const float s : { -1.f, 1.f }) { S.Cap(V3(0, 0, 19.f * K0), V3(s * 11.f * K0, 0, 19.f * K0), 0.7f, 0.7f, P.Trim); }
		for (int32 k = 0; k < 4; ++k) { const float A = k * 1.57f + 0.8f, D = R * 0.66f; Spire(FMath::Cos(A) * D, FMath::Sin(A) * D, Rn.R(9.f, 17.f) * K0, 1.9f * K0); }
		for (int32 k = 0; k < 7; ++k)
		{
			const float A = Rn.R(0.f, 6.28f), D = Rn.R(0.34f, 0.82f) * R, H = Rn.R(3.f, 5.f), Rr = Rn.R(1.8f, 2.8f); const V3 B(FMath::Cos(A) * D, FMath::Sin(A) * D, -1.f);
			S.Cap(B, B + V3(0, 0, H), 0.7f, 0.6f, Bark); S.Ell(B + V3(0, 0, H + 1.f), V3(Rr, Rr, Rr * 0.8f), LeafGold);
		}
		// le cascate: escono dal bordo e si sfilacciano nel vuoto
		for (int32 k = 0; k < 3; ++k)
		{
			const float A = k * 2.1f + Rn.R(0.f, 0.8f), L0 = Rn.R(16.f, 26.f) * K0; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f), T(-D.Y, D.X, 0.f);
			S.CapFn(D * (R * 0.5f) + V3(0, 0, -0.6f), D * (R + 0.6f) + V3(0, 0, -0.6f), 1.5f, 1.5f, [&](const V3& L, float) -> uint8 { return L.Z < 0.f ? (uint8)Crystal : FSculptor::Dig; });
			S.CapFn(D * (R + 0.8f), D * (R + 1.8f) - V3(0, 0, L0), 1.9f, 1.3f, [&](const V3& L, float F) -> uint8
			{
				const uint32 G = Hash((int32)FMath::Floor((L | T) * 1.f) + 50, 3, InSeed + k);
				return F > 0.45f + 0.5f * Hash01(G) ? (uint8)0 : (uint8)(Hash01(G * 7u) < 0.3f ? Ice : Crystal);
			});
		}
	}

	uint8 SceneAt(int32 LX, int32 LY, int32 N, uint32 S)
	{
		const int32 Cx = FloorDiv(LX, N), Cy = FloorDiv(LY, N);
		const uint32 H = Hash(Cx, Cy, S ^ 0x5CE0E5u);
		if (Mod(LX, N) != (int32)(H % (uint32)N) || Mod(LY, N) != (int32)((H >> 8) % (uint32)N)) { return 0; }
		return (uint8)(1 + Mod(Cx + 2 * Cy + (int32)((S >> 3) & 3u), 4));
	}

	void StampScene(FStamp& St, const FBuilding& B, int32 LotX, int32 LotY, int32 Sx, int32 Sy, int32 Pl, bool bAlive)
	{
		// lo spazio: il lotto meno la strada e il marciapiede (sui viali e' piu' stretto)
		const float Q = (64.f - FMath::Max(Sx, Sy)) * 0.5f - 1.5f;
		const FVector3f O(LotX + Sx + (64.f - Sx) * 0.5f, LotY + Sy + (64.f - Sy) * 0.5f, (float)B.Ground);
		if (O.X + 34.f < St.X0 || O.X - 34.f > St.X0 + ChunkSize || O.Y + 34.f < St.Y0 || O.Y - 34.f > St.Y0 + ChunkSize) { return; }
		FRng Rn(B.Seed * 31u + 7u);
		FSculptor S{ St, O, Rn.F() < 0.5f ? 2 : 3, B.Seed };   // guarda una delle due strade del suo lotto
		const FPalette P = PaletteOf(B.Style, Pl);
		Plaza(S, P, Q, B.Style);
		if (!bAlive)
		{
			// la guerra: qualche cannonata (mai in basso: resterebbe tutto per aria)
			for (int32 k = Rn.I(0, 3); k > 0; --k) { const float A = Rn.R(0.f, 2.f * PI); S.Holes.Add(FVector4f(FMath::Cos(A) * Rn.R(8.f, 18.f), FMath::Sin(A) * Rn.R(8.f, 18.f), Rn.R(22.f, 70.f), Rn.R(3.f, 6.5f))); }
		}
		const int32 K = FMath::Clamp((int32)B.Scene - 1, 0, 3);
		if (B.Style == 0) { switch (K) { case 0: Guardian(S, P, Q); break; case 1: EyeTower(S, P, Q); break; case 2: Foundry(S, P, Q); break; default: PropagandaArch(S, P, Q); break; } }
		else if (B.Style == 1) { switch (K) { case 0: Archangel(S, P, Q); break; case 1: Rotunda(S, P, Q); break; case 2: Gardens(S, P, Q); break; default: HeavenGate(S, P, Q); break; } }
		else { switch (K) { case 0: Skull(S, P, Q); break; case 1: Hive(S, P, Q); break; case 2: Ribcage(S, P, Q); break; default: Tentacles(S, P, Q); break; } }
	}
}
