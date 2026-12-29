// EYE IN THE SKY - (Claude di Manu) LE CITTA' DELLA TRAMA (TRAMA.md): chi c'era prima della guerra, uno strato sull'altro.
//   1  LE ROVINE ANTICHE              la civilta' scomparsa, senza nome (EyeTerraGenRuins.cpp)
//   2  LA CITTA' DEI SERVER (dove ti svegli)  le torri d'archivio, il raffreddamento, l'orecchio, il nucleo spento
//   3  LA FLOTTA DI DIO                   la nave-cattedrale piantata a terra, la mano, il volto, l'ancora
//   4  I SINTETICI (i banditi)            i container, il totem delle teste, il mercato, il colosso abitato
// e I RELITTI nel paese vuoto: il colosso della guerra di prima, la chiglia, il cimitero dei robot, il pozzo, e le rovine immense.
// Stessi blocchi, stessa scultura dei monumenti: tutto si rompe e ci si entra.
#include "Terra/EyeTerraSculpt.h"

namespace EyeTerra
{
	namespace
	{
		FORCEINLINE float Fm(float A, float B) { const float M = FMath::Fmod(A, B); return M < 0.f ? M + B : M; }
		FORCEINLINE float Len2(float A, float B) { return FMath::Sqrt(A * A + B * B); }
		FORCEINLINE float Rough(const FSculptor& S, const V3& L, uint32 K) { return Hash01(Hash((int32)FMath::Floor(L.X) + 300, (int32)FMath::Floor(L.Y) * 7 + (int32)FMath::Floor(L.Z) * 131, S.Seed ^ K)); }

		void Floor0(FSculptor& S, float Q, uint8 A, uint8 B, uint8 Edge, float Cell)
		{
			S.Vol(V3(-Q, -Q, -12.f), V3(Q, Q, 0.f), [&](const V3& L) -> uint8
			{
				const float M = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)); if (M > Q || L.Z > 0.f) { return 0; }
				if (L.Z < -1.f) { return ConcreteDark; }
				return M > Q - 1.1f ? Edge : (((int32)FMath::Floor(L.X / Cell) + (int32)FMath::Floor(L.Y / Cell)) & 1 ? A : B);
			});
			S.Vol(V3(-Q, -Q, 0.f), V3(Q, Q, 26.f), [&](const V3& L) -> uint8 { return FMath::Abs(L.X) <= Q && FMath::Abs(L.Y) <= Q && L.Z > 0.f ? FSculptor::Dig : (uint8)0; });
		}

		// ================================================================== 2. I SERVER
		void Archive(FSculptor& S, float Q)
		{
			// LE TORRI D'ARCHIVIO: monoliti neri con le file di spie, i corridoi in mezzo, i ponti di cavi
			const float W = Q * 0.42f, C = Q * 0.52f;
			for (int32 k = 0; k < 4; ++k)
			{
				const float X = k & 1 ? C : -C, Y = k & 2 ? C : -C, H = 40.f + Hash01(Hash(k, 3, S.Seed)) * 32.f; const bool bOn = Hash01(Hash(k, 5, S.Seed)) < 0.7f;
				S.BoxFn(V3(X - W, Y - W, 0.f), V3(X + W, Y + W, H), [&](const V3& L) -> uint8
				{
					const float Ax = FMath::Abs(L.X - X), Ay = FMath::Abs(L.Y - Y), M = FMath::Max(Ax, Ay), Al = Ax > Ay ? L.Y - Y : L.X - X, K = Fm(L.Z, 8.f);
					if (M < W - 1.3f) { return K < 1.f && FMath::Min(Ax, Ay) > 1.6f ? (uint8)Steel : (M > W - 3.f && K > 1.f && Fm(Al + 40.f, 2.f) < 1.f ? (uint8)Electronics : (uint8)0); }
					if (L.Z < 7.f && FMath::Min(Ax, Ay) < 1.6f) { return 0; }
					if (K < 1.f || M > W - 0.6f && FMath::Min(Ax, Ay) > W - 1.f) { return Steel; }
					const uint32 Hh = Hash((int32)FMath::Floor(Al) + 50, (int32)FMath::Floor(L.Z), S.Seed + k * 31u);
					if (Fm(L.Z, 2.f) < 1.f && bOn && Hash01(Hh) < 0.34f) { return Hash01(Hh * 3u) < 0.62f ? NeonCyan : (Hash01(Hh * 3u) < 0.86f ? NeonGreen : NeonRed); }
					return Fm(L.Z, 2.f) < 1.f ? (uint8)Electronics : (uint8)GlassDark;
				});
				S.BoxFn(V3(X - W + 2.f, Y - W + 2.f, H), V3(X + W - 2.f, Y + W - 2.f, H + 3.f), [&](const V3& L) -> uint8 { return Fm(L.X + 60.f, 3.f) < 1.f ? Steel : Pipe; });
			}
			FRng Rn(S.Seed ^ 0xCAB1u);
			for (int32 k = 0; k < 12; ++k) { const float Z = Rn.R(12.f, 38.f), Y = Rn.R(-C - 3.f, C + 3.f); const bool bX = Rn.F() < 0.5f; const V3 A = bX ? V3(-C + W, Y, Z) : V3(Y, -C + W, Z), B = bX ? V3(C - W, Y, Z + Rn.R(-4.f, 4.f)) : V3(Y, C - W, Z + Rn.R(-4.f, 4.f)); S.Curve(A, (A + B) * 0.5f - V3(0, 0, Rn.R(3.f, 9.f)), B, 0.6f, 0.6f, 10, [&](int32, float) { return Rn.S & 1 ? Cable : Rebar; }); }
			S.Turned(0, 0, 3.f, 0.f, 6.f, [&](const V3& L, float D, float) -> uint8 { return L.Z < 4.f ? (D < 2.2f ? Steel : (uint8)0) : (D < 2.8f && L.Z < 5.f ? ConsoleLit : (uint8)0); });   // il quadro in mezzo, ancora acceso
		}

		void Cooling(FSculptor& S, float Q)
		{
			// IL RAFFREDDAMENTO: la torre a sella, larga, vuota, spaccata da un lato; i tubi grossi e le pompe
			const float R = Q - 3.f; constexpr float H = 62.f;
			S.Turned(0, 0, R, 0.f, H, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = L.Z / H, Rr = R * FMath::Sqrt(0.36f + 1.0f * FMath::Square(T - 0.68f) * 1.38f); if (D > Rr || D < Rr - 3.1f) { return L.Z < 1.f && D < Rr ? (uint8)(Fm(D, 4.f) < 2.f ? ToxicGoo : ConcreteDark) : (uint8)0; }
				if (L.Z < 9.f) { const float U = Fm(A * 12.f / PI + L.Z * 0.12f, 1.f), V = Fm(A * 12.f / PI - L.Z * 0.12f, 1.f); return U < 0.26f || V < 0.26f || L.Z < 1.f ? (uint8)Concrete : (uint8)0; }   // le gambe a croce
				const float Crack = FMath::Abs(A - 0.9f - 0.16f * FMath::Sin(L.Z * 0.35f)); if (Crack < 0.36f * FMath::Max(0.f, T - 0.45f) + (T > 0.45f ? 0.05f : 0.f)) { return 0; }
				if (T > 0.94f) { return Fm(A * 8.f / PI + 8.f, 1.f) < 0.5f ? NeonRed : Concrete; }
				if (T > 0.72f && T < 0.84f) { return Fm(A * 10.f / PI + 10.f, 1.f) < 0.5f ? GoodsRed : TileWhite; }
				return Fm(L.Z, 11.f) < 1.f || FMath::Sin(A * 9.f + 2.f) * FMath::Sin(L.Z * 0.2f + 1.f) > 0.72f ? ConcreteDark : Concrete;
			});
			for (const float s : { -1.f, 1.f }) { S.CapFn(V3(-Q + 3.f, s * (Q - 3.f), 4.f), V3(Q - 3.f, s * (Q - 3.f), 4.f), 2.4f, 2.4f, [&](const V3& L, float) -> uint8 { return Fm(L.X + 60.f, 7.f) < 1.2f ? Hazard : Pipe; }); S.Curve(V3(0, s * (Q - 3.f), 4.f), V3(0, s * (Q - 6.f), 14.f), V3(0, s * R * 0.72f, 13.f), 2.f, 2.f, 10, [&](int32 i, float) { return i % 4 ? Pipe : Steel; }); }
		}

		void Listening(FSculptor& S, float Q)
		{
			// L'ORECCHIO: la parabola che ascolta il cielo da trecentomila anni. Un bordo e' caduto
			const float R = Q - 2.f; const V3 C(0, 0, 24.f), N = V3(0.62f, 0.12f, 0.77f).GetSafeNormal();
			for (int32 k = 0; k < 3; ++k) { const float A = k * 2.094f + 0.6f; S.CapFn(V3(FMath::Cos(A) * 12.f, FMath::Sin(A) * 12.f, -2.f), C - N * 3.f, 1.7f, 1.3f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 6.f) < 1.f ? Hazard : Steel; }); }
			S.Turned(0, 0, 6.f, 0.f, 8.f, [&](const V3& L, float D, float A) -> uint8 { return D > 4.7f && !(FMath::Abs(A) < 0.4f && L.Z < 6.f) || L.Z > 7.f ? (L.Z > 3.f && L.Z < 5.f && FMath::Abs(A) > 1.f ? GlassDark : Concrete) : (uint8)0; });
			FSculptor::FRound Tondo(S.Round);   // (tutta scolpita: prima era a gradini)
			S.Vol(C - V3(R, R, R), C + V3(R, R, R + 10.f), [&](const V3& L) -> uint8
			{
				const V3 D = L - C; const float H = D | N, Rr = (D - N * H).Size(); if (Rr > R) { return 0; }
				const float Hp = Rr * Rr / (R * 1.55f); if (H < Hp - 2.1f || H > Hp + 0.6f) { return 0; }
				const V3 U = (V3(0, 0, 1) ^ N).GetSafeNormal(), V = N ^ U; const float A = FMath::Atan2(D | V, D | U);
				if (Rr > R * 0.62f && FMath::Abs(A + 2.f) < 0.42f + 0.07f * FMath::Sin(Rr * 1.4f)) { return 0; }
				return Rr > R - 1.2f ? (uint8)(Fm(A * 6.f / PI + 6.f, 1.f) < 0.12f ? NeonRed : CarvedIron) : (FMath::Abs(FMath::Sin(A * 6.f)) < 0.09f || Fm(Rr, 6.f) < 0.9f ? (uint8)Steel : (Rough(S, L, 3u) < 0.06f ? (uint8)0 : (uint8)TileWhite));
			});
			const V3 F = C + N * (R * 0.72f); for (int32 k = 0; k < 3; ++k) { const V3 U = (V3(0, 0, 1) ^ N).GetSafeNormal(), V = N ^ U; const float A = k * 2.094f + 0.5f; S.Cap(C + (U * FMath::Cos(A) + V * FMath::Sin(A)) * R * 0.6f + N * R * 0.25f, F, 0.7f, 0.7f, Steel); }
			S.Eyeball(F, 3.2f, N, NeonRed);
		}

		void DeadCore(FSculptor& S, float Q)
		{
			// IL NUCLEO: il cubo di memoria sospeso nei suoi anelli. E' spento, tranne un punto
			const V3 C(0, 0, 32.f); const float R = Q - 2.f;
			for (int32 k = 0; k < 4; ++k) { const float A = k * PI * 0.5f + PI * 0.25f; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f); S.Curve(D * (R + 1.f) * 1.05f - V3(0, 0, 4.f), D * (R + 3.f) + V3(0, 0, 22.f), C + D * R * 0.94f, 2.7f, 1.5f, 12, [&](int32 i, float) { return i % 4 == 1 ? Hazard : ConcreteDark; }); }
			S.RingFn(C, R * 0.94f, 1.5f, V3(1, 0, 0), V3(0, 1, 0), [&](float T, const V3&) -> uint8 { return Fm(T * 40.f, 5.f) < 1.f ? NeonCyan : Steel; });
			S.Ring(C, R * 0.8f, 1.2f, V3(0.8f, 0, 0.6f), V3(0, 1, 0), RustMetal); S.Ring(C, R * 0.68f, 1.1f, V3(0, 0.6f, 0.8f), V3(1, 0, 0), Steel);
			const V3 X = V3(1, 1, 0.7f).GetSafeNormal(), Y = (V3(0, 0, 1) ^ X).GetSafeNormal(), Zz = X ^ Y;
			const float Hc = R * 0.33f;
			S.Vol(C - V3(R * 0.62f), C + V3(R * 0.62f), [&](const V3& L) -> uint8
			{
				const V3 D = L - C; const float A = FMath::Abs(D | X), B = FMath::Abs(D | Y), E = FMath::Abs(D | Zz), M = FMath::Max3(A, B, E); if (M > Hc) { return 0; }
				if (M < Hc - 1.6f) { return (D | X) > 0.f && D.Size() < 2.6f ? (uint8)NeonCyan : (uint8)0; }
				const float Ed = A + B + E - M - FMath::Min3(A, B, E); if (Ed > Hc - 1.4f) { return Steel; }
				return A > Hc - 1.6f && (D | X) > 0.f && Len2(B, E) < 2.4f ? (Len2(B, E) < 1.2f ? (uint8)NeonCyan : (uint8)0) : (uint8)(Fm(B + 20.f, 3.f) < 0.8f || Fm(E + 20.f, 3.f) < 0.8f ? Electronics : GlassDark);
			});
			S.Turned(0, 0, 8.f, 0.f, 3.f, [&](const V3& L, float D, float) -> uint8 { return D < 8.f - L.Z * 1.5f ? (D < 2.f && L.Z > 2.f ? (uint8)ConsoleLit : (uint8)ConcreteDark) : (uint8)0; });
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.047f; S.Curve(C - V3(0, 0, Hc), C + V3(FMath::Cos(A) * 9.f, FMath::Sin(A) * 9.f, -22.f), V3(FMath::Cos(A) * (R - 2.f), FMath::Sin(A) * (R - 2.f), 0.f), 0.8f, 0.8f, 14, [&](int32, float) { return k & 1 ? Cable : Rebar; }); }
		}

		// ================================================================== 3. LA FLOTTA DI DIO
		void FallenShip(FSculptor& S, float Q)
		{
			// LA NAVE-CATTEDRALE: la prua piantata nella piazza, la poppa in cielo coi motori spenti; il fianco e' aperto e si vede la navata
			const V3 A(6.f, -3.f, -8.f), N = V3(-0.28f, 0.16f, 0.95f).GetSafeNormal(), U = V3(0.96f, 0.f, 0.283f).GetSafeNormal(), V = N ^ U; constexpr float Ln = 92.f; const float W = FMath::Min(9.f, Q * 0.45f);
			S.Vol(V3(-Q - 5.f, -Q, 0.f), V3(Q, Q + 3.f, 84.f), [&](const V3& L) -> uint8
			{
				const V3 D = L - A; const float T = (D | N) / Ln; if (T < 0.f || T > 1.f) { return 0; } const float X = D | U, Y = D | V;
				const float Wt = W * FMath::Pow(FMath::Clamp(T * 1.7f, 0.f, 1.f), 0.6f) * (T > 0.85f ? 1.12f : 1.f), Ax = FMath::Abs(X) / (Wt * 1.25f), Ay = FMath::Abs(Y) / Wt, M = FMath::Max3(Ax, Ay, (Ax + Ay) * 0.72f); if (M > 1.f) { return 0; }
				const float Th = 1.f - 1.8f / FMath::Max(Wt, 2.f), Zl = T * Ln;
				if (X > 0.f && Ay < 0.62f && T > 0.24f && T < 0.62f + 0.05f * FMath::Sin(Y * 2.f)) { return M < Th && Fm(Zl, 11.f) < 1.2f ? (uint8)Plank : (M < Th ? (uint8)0 : (Fm(Zl, 11.f) < 1.6f ? (uint8)CarvedGold : (uint8)0)); }   // lo squarcio: restano le costole d'oro
				if (M < Th) { return Fm(Zl, 11.f) < 1.f && Rough(S, L, 7u) > 0.2f ? (uint8)CarvedMarble : (uint8)0; }
				if (T > 0.95f) { return CarvedGold; }
				if (Fm(Zl, 11.f) < 1.4f || FMath::Abs(Ax - Ay) < 0.05f) { return CarvedGold; }
				if (Ay > 0.8f && FMath::Abs(X) < 2.f && Fm(Zl, 11.f) > 3.f && Fm(Zl, 11.f) < 9.f) { return Hash01(Hash((int32)(Zl / 11.f), Y > 0.f, S.Seed)) < 0.4f ? (uint8)HaloGold : (uint8)GlassDark; }
				return CarvedMarble;   // un guscio solo, levigato (prima le bruciature lo spezzavano a quadretti)
			});
			for (int32 k = 0; k < 3; ++k) { const V3 C = A + N * (Ln + 1.f) + U * ((k - 1) * W * 0.8f); S.CapFn(C - N * 5.f, C + N * 5.f, 2.2f, 3.4f, [&](const V3& L, float T) -> uint8 { return T > 0.6f && FMath::Sqrt(FMath::Max(0.f, (L - C).SizeSquared() - FMath::Square((L - C) | N))) < 2.f ? (uint8)Pupil : (uint8)(T > 0.9f ? Gold : Steel); }); }
			for (const float s : { -1.f, 1.f }) { S.Curve(A + N * 48.f + V * s * W, A + N * 62.f + V * s * (W + 11.f), A + N * 84.f + V * s * (W + 7.f), 2.f, 0.7f, 16, [&](int32 i, float) { return i % 4 ? MarbleOld : Gold; }); }   // le ali-timone
			S.Turned(6.f, -3.f, FMath::Min(Q - 6.f, 14.f), -1.f, 5.f, [&](const V3& L, float D, float An) -> uint8 { const float H = 4.6f * FMath::Exp(-FMath::Square((D - 11.f) / 2.6f)) * (0.6f + 0.4f * FMath::Sin(An * 5.f)); return L.Z < H ? (Rough(S, L, 2u) < 0.3f ? (uint8)MarbleOld : (uint8)Rubble) : (uint8)0; });
		}

		void GodHand(FSculptor& S, float Q)
		{
			// LA MANO: esce da terra e stringe ancora meta' dell'aureola
			auto Skin = [&](const V3& L, float) -> uint8 { const float N = FMath::Sin(L.X * 0.5f + FMath::Sin(L.Z * 0.31f) * 2.f) * FMath::Sin(L.Y * 0.6f + L.Z * 0.22f); return FMath::Abs(N) < 0.045f ? (uint8)Gold : (N > 0.62f ? (uint8)MarbleOld : (uint8)Marble); };
			S.CapFn(V3(-3.f, 0, -8.f), V3(0, 0, 20.f), 8.f, 6.4f, Skin);
			S.Turned(-1.5f, 0, 10.f, 6.f, 14.f, [&](const V3& L, float D, float) -> uint8 { return D < 9.2f && D > 7.f ? (Fm(L.Z, 3.f) < 1.f ? (uint8)HaloGold : (uint8)Gold) : (uint8)0; });   // il bracciale
			S.EllFn(V3(1.f, 0, 30.f), V3(6.2f, 11.f, 13.f), Skin);
			for (int32 f = 0; f < 4; ++f)
			{
				const float Y = (f - 1.5f) * 5.4f, Lf = f == 1 || f == 2 ? 1.f : 0.86f; const V3 A(0.f, Y, 39.f), B(3.f, Y * 1.15f, 39.f + 15.f * Lf), C(12.f, Y * 1.1f, 39.f + 22.f * Lf), D(17.f, Y, 39.f + 13.f * Lf);
				S.CapFn(A, B, 3.f, 2.7f, Skin); S.CapFn(B, C, 2.7f, 2.4f, Skin); if (f != 3) { S.CapFn(C, D, 2.4f, 1.9f, Skin); } else { S.Ell(C, V3(2.1f), Gold); }   // il mignolo e' spezzato: dentro e' d'oro
			}
			S.CapFn(V3(3.f, 9.f, 25.f), V3(10.f, 15.f, 36.f), 3.5f, 3.f, Skin); S.CapFn(V3(10.f, 15.f, 36.f), V3(16.f, 9.f, 45.f), 3.f, 2.3f, Skin);
			S.RingFn(V3(13.f, 0, 50.f), 17.f, 1.5f, V3(0, 1, 0), V3(-0.3f, 0, 0.954f), [&](float T, const V3&) -> uint8 { return T > 0.62f && T < 0.9f ? (uint8)0 : (Fm(T * 36.f, 6.f) < 1.f ? (uint8)Gold : (uint8)HaloGold); });
			S.Turned(-2.f, 0, FMath::Min(17.f, Q - 1.f), 0.f, 5.f, [&](const V3& L, float D, float A) -> uint8 { return L.Z < 4.6f * FMath::Exp(-FMath::Square((D - 11.f) / 3.f)) * (0.6f + 0.4f * FMath::Cos(A * 7.f)) ? (Rough(S, L, 4u) < 0.4f ? (uint8)Rubble : (uint8)Dirt) : (uint8)0; });
			for (int32 k = 0; k < 14; ++k) { const float A = k * 0.449f, D = Q - 3.f; if (FMath::Cos(A) > 0.9f) { continue; } S.Cap(V3(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f), V3(FMath::Cos(A) * D, FMath::Sin(A) * D, 2.f + (k % 3)), 0.6f, 0.5f, MarbleOld); S.Ell(V3(FMath::Cos(A) * D, FMath::Sin(A) * D, 3.6f + (k % 3)), V3(0.8f), k % 2 ? HaloGold : Ember); }   // le candele dei pellegrini
		}

		void GodFace(FSculptor& S, float Q)
		{
			// IL VOLTO: il vecchio condottiero, mezzo sepolto, la barba e' la scalinata. Un occhio piange luce
			const float K = Q / 23.f; const V3 C(-3.f * K, 0, 24.f * K);
			S.EllFn(C, V3(15.f, 14.f, 22.f) * K, [&](const V3& L, float R) -> uint8
			{
				const V3 P = (L - C) / K; if (R < 0.8f) { return R > 0.74f ? (uint8)MarbleOld : (uint8)0; }
				if (P.X > 4.f)
				{
					const float Ey = FMath::Square((FMath::Abs(P.Y) - 5.f) / 3.f) + FMath::Square((P.Z - 4.f) / 1.9f);
					if (Ey < 1.f) { return P.Y > 0.f ? (Ey < 0.35f ? (uint8)HaloGold : (uint8)EyeWhite) : (uint8)Pupil; }
					if (P.Y > 0.f && FMath::Abs(P.Y - 5.f) < 0.8f && P.Z < 3.f && P.Z > -14.f) { return HaloGold; }
					if (FMath::Abs(P.Y) < 4.2f && FMath::Abs(P.Z + 9.f) < 0.9f) { return Pupil; }
				}
				if (P.Y < -1.f && FMath::Abs(P.Y + 6.f + P.Z * 0.35f + FMath::Sin(P.Z) * 0.7f) < 0.6f) { return Gold; }   // la crepa, saldata d'oro
				return FMath::Sin(P.Y * 0.8f) * FMath::Sin(P.Z * 0.5f + 1.f) > 0.75f ? MarbleOld : Marble;
			});
			for (const float s : { -1.f, 1.f }) { S.Curve(C + V3(13.f, s * 1.5f, 8.f) * K, C + V3(14.f, s * 6.f, 9.5f) * K, C + V3(9.f, s * 11.f, 6.f) * K, 1.6f * K, 1.1f * K, 8, [](int32, float) { return MarbleOld; }); }
			S.Cap(C + V3(13.5f, 0, 6.f) * K, C + V3(18.f, 0, -4.f) * K, 1.6f * K, 2.6f * K, Marble);
			// barba e capelli: ciocche che scendono e si aprono sulla piazza
			for (int32 k = 0; k < 15; ++k)
			{
				const float T = (k - 7) / 7.f, Y = T * 13.f; const V3 A = C + V3(12.5f - 7.f * T * T, Y, -7.f - (1.f - T * T) * 5.f) * K;
				S.Curve(A, A + V3(5.f, Y * 0.25f, -7.f) * K, V3((19.f - 9.f * T * T) * K, Y * 1.35f * K, -1.f), 2.3f * K, 1.5f * K, 10, [&](int32 i, float) { return (i + k) % 5 == 0 ? Gold : (k & 1 ? MarbleOld : Marble); });
				S.Curve(C + V3(5.f, T * 9.f, 19.f) * K, C + V3(-6.f, T * 24.f, 20.f) * K, V3(-12.f * K, T * 21.f * K, 0.f), 2.2f * K, 1.6f * K, 12, [&](int32 i, float) { return (i + k) % 6 == 0 ? Gold : (k & 1 ? Marble : MarbleOld); });
			}
			for (int32 k = 0; k < 11; ++k) { const float A = (k - 5) * 0.26f; S.Cap(C + V3(-1.f, FMath::Sin(A) * 13.f, 13.f + FMath::Cos(A) * 7.f) * K, C + V3(-2.f, FMath::Sin(A) * 21.f, 14.f + FMath::Cos(A) * (k & 1 ? 13.f : 18.f)) * K, 1.4f * K, 0.5f, k == 3 || k == 8 ? Rebar : Gold); }   // la corona, due punte perse
		}

		void Anchor(FSculptor& S, float Q)
		{
			// L'ANCORA: quella della nave ammiraglia; la catena sale e finisce nel niente. Attorno le tombe dell'equipaggio
			auto Iron = [&](const V3& L, float) -> uint8 { return Rough(S, L, 6u) < 0.22f ? (uint8)Gold : (Rough(S, L, 8u) < 0.3f ? (uint8)RustMetal : (uint8)Steel); };
			const V3 T(-6.f, 2.f, 50.f), B(3.f, -1.f, 3.f);
			S.CapFn(B, T, 3.4f, 2.6f, Iron); S.CapFn(T + V3(0, -11.f, -6.f), T + V3(0, 11.f, -6.f), 2.f, 2.f, Iron); for (const float s : { -1.f, 1.f }) { S.Ell(T + V3(0, s * 11.f, -6.f), V3(2.8f), Gold); }
			const float W = FMath::Min(17.f, Q - 4.f);
			for (const float s : { -1.f, 1.f }) { S.Curve(B, V3(4.f, s * W, 0.f), V3(1.f, s * W, 19.f), 3.4f, 2.2f, 16, [&](int32 i, float) { return i % 5 == 0 ? Gold : Steel; }); S.Cap(V3(1.f, s * W, 19.f), V3(0.f, s * (W - 7.f), 14.f), 2.6f, 0.6f, Steel); S.Cap(V3(1.f, s * W, 17.f), V3(0.f, s * W, 26.f), 2.4f, 0.6f, Gold); }
			S.Ring(T + V3(-1.f, 0, 5.f), 4.6f, 1.4f, V3(0, 1, 0), V3(0, 0, 1), Gold);
			V3 C = T + V3(-2.f, 0, 11.f); for (int32 k = 0; k < 5; ++k) { S.Ring(C, 3.6f, 1.1f, k & 1 ? V3(0, 1, 0) : V3(1, 0, 0), V3(0, 0, 1), k & 1 ? Steel : RustMetal); C = C + V3(-0.8f, 0.4f, 6.f); }
			for (int32 i = 0; i < 4; ++i) for (int32 j = 0; j < 4; ++j) { const float X = -Q + 4.f + i * (2.f * Q - 8.f) / 3.f, Y = -Q + 4.f + j * (2.f * Q - 8.f) / 3.f; if (Len2(X, Y) < Q * 0.72f) { continue; } S.Box(V3(X - 0.6f, Y - 1.4f, 0.f), V3(X + 0.6f, Y + 1.4f, 4.f), MarbleOld); S.Ring(V3(X, Y, 5.6f), 1.8f, 0.6f, V3(0, 1, 0), V3(0, 0, 1), Gold); }
		}

		// ================================================================== 4. I SINTETICI
		void Containers(FSculptor& S, float Q)
		{
			// LE CASE-CONTAINER: accatastate storte, le passerelle, i panni stesi, le lampadine
			FRng Rn(S.Seed ^ 0xC047u); const uint8 Cols[6] = { GoodsRed, GoodsBlue, GoodsYellow, RustMetal, ScrapWall, Cladding };
			const float Lh = FMath::Min(10.f, Q * 0.46f); float Zt[4] = { 0, 0, 0, 0 };
			for (int32 f = 0; f < 5; ++f) for (int32 k = 0; k < 4; ++k)
			{
				if (f > 1 && Rn.F() < 0.3f * f - 0.2f) { Zt[k] = FMath::Max(Zt[k], f * 8.f); continue; }
				if (Zt[k] > 0.f && f * 8.f > Zt[k]) { continue; }
				const float X = (k & 1 ? 1.f : -1.f) * Q * 0.5f + Rn.R(-1.5f, 1.5f), Y = (k & 2 ? 1.f : -1.f) * Q * 0.5f + Rn.R(-1.5f, 1.5f), Z = f * 8.f; const bool bX = ((f + k) & 1) == 0; const float Hx = bX ? Lh : 4.6f, Hy = bX ? 4.6f : Lh; const uint8 Co = Cols[Rn.I(0, 5)]; const bool bLit = Rn.F() < 0.55f;
				S.BoxFn(V3(X - Hx, Y - Hy, Z), V3(X + Hx, Y + Hy, Z + 8.f), [&](const V3& L) -> uint8
				{
					const float Ax = FMath::Abs(L.X - X), Ay = FMath::Abs(L.Y - Y), Ex = Hx - Ax, Ey = Hy - Ay, Zr = L.Z - Z; const float Ln = bX ? L.X - X : L.Y - Y, En = bX ? Ex : Ey, Sd = bX ? Ey : Ex;
					if (Zr < 1.f) { return Sd < 1.f || En < 1.f ? (uint8)Steel : (uint8)Plank; } if (Zr > 7.f) { return Sd < 1.f || En < 1.f ? (uint8)Steel : Co; }
					if (En < 1.f) { return Sd > 2.f && Zr < 5.6f ? (uint8)0 : Co; }
					if (Sd < 1.f) { return FMath::Abs(Ln) < 2.6f && Zr > 2.6f && Zr < 5.6f ? (bLit ? (uint8)WindowLit : (uint8)0) : (Fm(Ln + 40.f, 2.f) < 1.f ? Co : (uint8)(Co == RustMetal ? ScrapWall : Co)); }
					if (FMath::Abs(Ln - 4.f) < 2.f && Zr < 2.2f && Sd < 3.f) { return Cloth; } if (Zr > 6.f && FMath::Abs(Ln) < 0.8f && Sd > 3.f && bLit) { return Lamp; }
					return 0;
				});
				if (f > 0) { S.Box(V3(X - Hx - 2.f, Y - Hy - 2.f, Z), V3(X + Hx + 2.f, Y - Hy, Z + 0.9f), Rail); }
			}
			for (int32 k = 0; k < 5; ++k) { const float Z = Rn.R(14.f, 34.f), O = Q * 0.6f; const V3 A(Rn.R(-O, O), -O, Z), B(Rn.R(-O, O), O, Z + Rn.R(-6.f, 6.f)); S.Curve(A, (A + B) * 0.5f - V3(0, 0, 4.f), B, 0.45f, 0.45f, 16, [&](int32 i, float) { return i % 3 == 0 ? Lamp : Cable; }); }
			for (int32 i = 0; i < 24; ++i) { S.Box(V3(-2.f, -2.f + (i / 8 % 2 ? 1.f : -1.f) * (i % 8 - 4) * 1.f - 0.6f, i * 1.f), V3(2.f, -2.f + (i / 8 % 2 ? 1.f : -1.f) * (i % 8 - 4) * 1.f + 0.6f, i + 1.f), Plank); }
			S.Cap(V3(0, 0, 0.f), V3(0, 0, 54.f), 1.1f, 0.7f, Steel); S.Box(V3(-0.6f, 0.f, 44.f), V3(0.6f, 10.f, 52.f), GoodsRed); S.EllFn(V3(0.f, 5.f, 48.f), V3(1.2f, 2.6f, 2.6f), [](const V3& L, float K) -> uint8 { return K < 0.55f ? Pupil : TileWhite; });
		}

		void HeadTotem(FSculptor& S, float Q)
		{
			// IL TOTEM DELLE TESTE: una testa per ogni esercito che ha provato a comprarli
			FRng Rn(S.Seed ^ 0x707u); float Z = 6.f;
			for (int32 k = 0; k < 5; ++k)
			{
				const float R = 9.f - k * 1.15f, X = Rn.R(-1.2f, 1.2f), Y = Rn.R(-1.2f, 1.2f), Yaw = Rn.R(-0.7f, 0.7f); const V3 C(X, Y, Z + R * 0.92f), D(FMath::Cos(Yaw), FMath::Sin(Yaw), 0.f), T(-D.Y, D.X, 0.f); const int32 Ty = (k + (int32)(S.Seed & 3)) % 3;
				S.EllFn(C, V3(R, R, R), [&](const V3& L, float K) -> uint8
				{
					const V3 G = (L - C) / R; const float F = G | D, Sd = G | T; if (K < 0.72f) { return 0; }
					if (Ty == 0) { if (F > 0.45f) { const float E = Len2(Sd, G.Z - 0.12f); if (E < 0.36f) { return E < 0.13f ? (uint8)Pupil : (uint8)NeonRed; } if (G.Z < -0.3f && FMath::Abs(Sd) < 0.5f) { return Fm(Sd * R + 40.f, 2.f) < 1.f ? (uint8)Steel : (uint8)Pupil; } } return FMath::Abs(Sd) > 0.86f || Fm(G.Z * R + 40.f, 6.f) < 1.f ? (uint8)Hazard : (uint8)RustMetal; }
					if (Ty == 1) { if (F > 0.5f && FMath::Abs(FMath::Abs(Sd) - 0.36f) < 0.2f && FMath::Abs(G.Z - 0.1f) < 0.11f) { return HaloGold; } if (F > 0.6f && FMath::Abs(Sd) < 0.3f && FMath::Abs(G.Z + 0.42f) < 0.07f) { return Pupil; } return G.Z > 0.5f || FMath::Abs(Sd) < 0.06f ? (uint8)Gold : (uint8)MarbleOld; }
					if (F > 0.3f) { for (int32 e = 0; e < 6; ++e) { if (Len2(FMath::Abs(Sd) - (0.2f + (e % 3) * 0.24f), G.Z - (0.35f - (e % 3) * 0.16f + (e / 3) * 0.25f)) < 0.11f) { return EggGlow; } } if (G.Z < -0.42f) { return Fm(Sd * R + 40.f, 3.f) < 1.4f ? (uint8)Bone : (uint8)FleshDark; } }
					return Chitin;
				});
				Z += R * 1.62f;
			}
			for (int32 k = 0; k < 4; ++k) { const float A = k * 1.571f + 0.785f; S.CapFn(V3(FMath::Cos(A) * (Q - 3.f), FMath::Sin(A) * (Q - 3.f), -2.f), V3(FMath::Cos(A) * 3.f, FMath::Sin(A) * 3.f, Z - 8.f), 1.1f, 0.8f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 9.f) < 1.f ? Hazard : RustMetal; }); }
			S.Turned(0, 0, 11.f, 0.f, 7.f, [&](const V3& L, float D, float A) -> uint8 { return D < 11.f - L.Z * 0.5f && D > 5.f ? (Rough(S, L, 1u) < 0.35f ? (uint8)Steel : (Rough(S, L, 2u) < 0.5f ? (uint8)ScrapWall : (uint8)RustMetal)) : (uint8)0; });
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.047f + 0.3f, D = Q - 5.f; S.Turned(FMath::Cos(A) * D, FMath::Sin(A) * D, 1.8f, 0.f, 5.f, [&](const V3& L, float Dd, float) -> uint8 { return L.Z < 3.f ? (Dd > 1.f ? (uint8)RustMetal : (uint8)Ember) : (Dd < 1.2f && L.Z < 4.2f ? (uint8)Ember : (uint8)0); }); }   // i bidoni col fuoco
		}

		void Bazaar(FSculptor& S, float Q)
		{
			// IL MERCATO: tende a colori su due file, casse, lampade; in mezzo la gru che cala la merce
			const uint8 Cols[5] = { GoodsRed, GoodsYellow, GoodsBlue, NeonPink, Cloth }; const float O = Q * 0.62f;
			for (int32 j = 0; j < 2; ++j) for (int32 k = 0; k < 4; ++k)
			{
				const float X = (j ? 1.f : -1.f) * O, Y = (k - 1.5f) * (2.f * Q - 3.f) / 4.f, W = Q * 0.22f + 0.4f; const uint8 Co = Cols[(k * 2 + j + (S.Seed & 7)) % 5]; const uint32 Hh = Hash(j, k, S.Seed);
				for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f }) { S.Cap(V3(X + sx * W, Y + sy * W, 0.f), V3(X + sx * W, Y + sy * W, 7.f + (sx * X < 0.f ? 0.f : 2.f)), 0.5f, 0.5f, Steel); }
				S.Vol(V3(X - W - 1.f, Y - W - 1.f, 6.f), V3(X + W + 1.f, Y + W + 1.f, 12.f), [&](const V3& L) -> uint8 { const float U = (L.X - X) / (W + 1.f) * (X > 0.f ? 1.f : -1.f), V = FMath::Abs(L.Y - Y) / (W + 1.f); if (FMath::Abs(U) > 1.f || V > 1.f) { return 0; } const float Zt = 8.6f + U * 1.6f + 0.8f * FMath::Cos(V * 3.f); return FMath::Abs(L.Z - Zt) < 0.62f ? (Fm(L.Y + 40.f, 3.f) < 1.5f ? Co : (uint8)TileWhite) : (uint8)0; });
				const float In = X > 0.f ? -1.f : 1.f; S.BoxFn(V3(X + In * W - 1.f, Y - W + 1.f, 0.f), V3(X + In * W + 1.f, Y + W - 1.f, 4.f), [&](const V3& L) -> uint8 { return L.Z < 3.f ? (uint8)Plank : (Rough(S, L, 11u) < 0.55f ? (uint8)(Hash01(Hh + (int32)L.Y) < 0.4f ? Electronics : (Hash01(Hh * 3u) < 0.5f ? GoodsRed : GoodsYellow)) : (uint8)0); });
				if (Hash01(Hh * 7u) < 0.5f) { S.Box(V3(X - 1.f, Y - 1.f, 0.f), V3(X + 1.f, Y + 1.f, 2.f), Hash01(Hh * 9u) < 0.3f ? CrateMil : Crate); }
				S.Ell(V3(FMath::FloorToFloat(X) + 0.5f, FMath::FloorToFloat(Y) + 0.5f, 6.5f), V3(0.6f), Lamp);
			}
			S.CapFn(V3(0, 0, -2.f), V3(0, 0, 46.f), 1.9f, 1.5f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 5.f) < 1.2f ? Hazard : RustMetal; });
			S.Cap(V3(0, -9.f, 45.f), V3(0, Q - 2.f, 49.f), 1.2f, 0.8f, Hazard); S.Cap(V3(0, 0, 45.f), V3(0, 0, 56.f), 1.f, 0.6f, Steel); S.Cap(V3(0, 0, 56.f), V3(0, Q - 3.f, 49.f), 0.45f, 0.45f, Cable); S.Cap(V3(0, 0, 56.f), V3(0, -9.f, 45.f), 0.45f, 0.45f, Cable); S.Box(V3(-2.5f, -12.f, 41.f), V3(2.5f, -7.f, 46.f), ConcreteDark);
			S.Cap(V3(0, Q - 5.f, 48.f), V3(0, Q - 5.f, 28.f), 0.45f, 0.45f, Cable); S.BoxFn(V3(-3.5f, Q - 9.f, 20.f), V3(3.5f, Q - 2.f, 27.f), [&](const V3& L) -> uint8 { return Fm(L.Y + 40.f, 2.f) < 1.f ? RustMetal : GoodsBlue; });
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.047f; const V3 B(FMath::Cos(A) * (Q - 2.f), FMath::Sin(A) * (Q - 2.f), 11.f); S.Curve(V3(0, 0, 26.f), B * 0.5f + V3(0, 0, 10.f), B, 0.45f, 0.45f, 18, [&](int32, float) { return Cable; });
				// (Claude di Manu) le lanterne: una per volta, appese sotto al filo (prima il filo stesso si accendeva a pezzi, dadi grandi e bianchi per aria)
				for (int32 i = 1; i < 6; ++i) { const float T = i / 6.f, U0 = 1.f - T; const V3 Pl = V3(0, 0, 26.f) * (U0 * U0) + (B * 0.5f + V3(0, 0, 10.f)) * (2.f * U0 * T) + B * (T * T) - V3(0, 0, 1.2f); S.Ell(V3(FMath::FloorToFloat(Pl.X) + 0.5f, FMath::FloorToFloat(Pl.Y) + 0.5f, FMath::FloorToFloat(Pl.Z) + 0.5f), V3(0.6f), Lamp); } }
		}

		void ColossusHouse(FSculptor& S, float Q)
		{
			// IL COLOSSO ABITATO: un gigante seduto, spento; nel petto ci hanno fatto le case, dagli occhi esce la luce delle cucine
			auto Iron = [&](const V3& L, float) -> uint8 { const float N = FMath::Sin(L.X * 0.6f + 2.f) * FMath::Sin(L.Z * 0.45f) * FMath::Sin(L.Y * 0.5f + 1.f); return N > 0.42f ? (uint8)Moss : (N < -0.4f ? (uint8)RustMetal : (uint8)(Fm(L.Z, 9.f) < 1.f ? Steel : ScrapWall)); };
			const float K = Q / 23.f;
			S.Vol(V3(-12.f, -14.f, 0.f) * K, V3(9.f, 14.f, 46.f) * K, [&](const V3& W) -> uint8
			{
				const V3 L = W / K; const float T = L.Z / 46.f, Wy = 9.f + 5.f * FMath::Clamp(T * 1.4f, 0.f, 1.f) - FMath::Max(0.f, T - 0.86f) * 30.f, Cx = -4.f + T * 2.f; const float M = FMath::Max(FMath::Abs(L.Y) / Wy, FMath::Abs(L.X - Cx) / 7.5f); if (M > 1.f) { return 0; }
				const float Fl = Fm(L.Z, 10.f);
				if (L.X > Cx + 4.5f && FMath::Abs(L.Y) < Wy - 3.f && L.Z > 1.f && L.Z < 40.f)
				{
					// la facciata delle case dentro il petto
					if (Fl < 1.f) { return Plank; } if (L.X > Cx + 6.f) { return Fl < 2.6f && Fm(L.Y + 40.f, 2.f) < 1.f ? (uint8)Rail : (uint8)0; }
					const float U = Fm(L.Y + 40.f, 6.f); return Fl > 3.f && Fl < 7.f && U > 1.5f && U < 4.5f ? (uint8)(Hash01(Hash((int32)((L.Y + 40.f) / 6.f), (int32)(L.Z / 10.f), S.Seed)) < 0.6f ? WindowLit : 0) : (uint8)((int32)((L.Y + 40.f) / 6.f) & 1 ? Cladding : ScrapWall);
				}
				if (M < 0.8f && L.Z > 1.f) { return Fl < 1.f ? (uint8)Plank : (uint8)0; }
				return Iron(W, 0.f);
			});
			const V3 H = V3(1.f, 0, 52.f) * K;
			S.EllFn(H, V3(7.5f, 7.f, 8.5f) * K, [&](const V3& L, float R) -> uint8 { const V3 P = (L - H) / K; if (R < 0.76f) { return 0; } if (P.X > 3.f && P.Z > -0.5f && P.Z < 2.5f && FMath::Abs(FMath::Abs(P.Y) - 3.f) < 1.7f) { return WindowLit; } if (P.X > 3.f && P.Z < -3.f && FMath::Abs(P.Y) < 4.f) { return Fm(P.Y + 20.f, 2.f) < 1.f ? (uint8)Steel : (uint8)Pupil; } return Iron(L, R); });
			S.Box(H + V3(-2.f, 2.f, 7.f) * K, H + V3(0.f, 4.f, 14.f) * K, FactoryBrick);
			for (const float s : { -1.f, 1.f })
			{
				S.EllFn(V3(-2.f, s * 16.f, 40.f) * K, V3(6.f, 5.f, 6.f) * K, Iron); S.CapFn(V3(-1.f, s * 17.5f, 38.f) * K, V3(4.f, s * 18.f, 20.f) * K, 3.6f * K, 3.2f * K, Iron); S.CapFn(V3(4.f, s * 18.f, 20.f) * K, V3(15.f, s * 14.f, 13.f) * K, 3.4f * K, 3.f * K, Iron);
				S.CapFn(V3(-2.f, s * 8.f, 5.f) * K, V3(15.f, s * 12.f, 9.f) * K, 5.f * K, 4.4f * K, Iron); S.CapFn(V3(15.f, s * 12.f, 9.f) * K, V3(18.f, s * 13.f, -4.f) * K, 4.2f * K, 3.6f * K, Iron);
			}
			for (int32 k = 0; k < 4; ++k) { const V3 A = V3(10.f, -15.f + k * 4.f, 18.f + k * 3.f) * K, B = V3(6.f, 14.f - k * 3.f, 26.f + k * 4.f) * K; S.Curve(A, (A + B) * 0.5f - V3(0, 0, 3.f), B, 0.45f, 0.45f, 16, [&](int32 i, float) { return i % 4 == 0 ? (k & 1 ? Cloth : Lamp) : Cable; }); }
		}

	}

	void StampStory(FSculptor& S, float Q, int32 Theme, int32 K)
	{
		using FMake = void (*)(FSculptor&, float);
		Theme = FMath::Clamp(Theme, 0, 3); K = FMath::Clamp(K, 0, 3);
		if (Theme == 0) { StampOld(S, Q, K); return; }   // le rovine antiche (EyeTerraGenRuins.cpp)
		static const FMake All[3][4] = { { Archive, Cooling, Listening, DeadCore }, { FallenShip, GodHand, GodFace, Anchor }, { Containers, HeadTotem, Bazaar, ColossusHouse } };
		static const uint8 Fl[3][3] = { { ConcreteDark, Steel, Hazard }, { MarbleOld, Dirt, Gold }, { Dirt, Rubble, RustMetal } };
		Floor0(S, Q, Fl[Theme - 1][0], Fl[Theme - 1][1], Fl[Theme - 1][2], 4.f);
		All[Theme - 1][K](S, Q);
	}

	uint8 StoryTheme(int32 LX, int32 LY, int32 N, uint32 S)
	{
		// a macchie rotonde: una citta' della trama ogni tanto, dentro quella infinita
		const int32 Cx = FloorDiv(LX, N), Cy = FloorDiv(LY, N);
		const uint32 H = Hash(Cx, Cy, S ^ 0x7EAA5u);
		if (Hash01(H) > 0.52f) { return 0; }
		const float X = Mod(LX, N) - N * 0.5f + 0.5f, Y = Mod(LY, N) - N * 0.5f + 0.5f;
		if (FMath::Sqrt(X * X + Y * Y) > N * 0.42f) { return 0; }
		return (uint8)(1 + Mod(Cx + 2 * Cy + (int32)((S >> 5) & 7u), 5) % 4);   // 1 le rovine antiche (due volte su cinque), 2 i server, 3 la flotta di Dio, 4 i sintetici
	}

	int32 SceneHeight(uint8 Scene, uint8 Style)
	{
		static const uint8 Home[3][4] = { { 70, 60, 64, 52 }, { 80, 48, 58, 74 }, { 63, 46, 60, 72 } };
		static const uint8 Story[4][4] = { { 92, 86, 52, 24 }, { 66, 62, 46, 50 }, { 84, 66, 58, 86 }, { 46, 52, 54, 62 } };
		if (Scene >= 11) { return Story[FMath::Clamp(Scene / 10 - 1, 0, 3)][FMath::Clamp(Scene % 10 - 1, 0, 3)]; }
		return Scene >= 5 ? FMath::Max<int32>(Home[FMath::Min<int32>(Style, 2)][FMath::Clamp(Scene - 5, 0, 3)], TownHeight(FMath::Min<uint8>(Style, 2), FMath::Clamp(Scene - 5, 0, 3))) : 78;
	}

	// ------------------------------------------------------------------ I RELITTI NEL PAESE VUOTO
	void StampRelic(FStamp& St, float X, float Y, float Z, int32 Kind, uint32 InSeed)
	{
		const float Reach = Kind >= 10 ? 128.f : 46.f;
		if (X + Reach < St.X0 || X - Reach > St.X0 + ChunkSize || Y + Reach < St.Y0 || Y - Reach > St.Y0 + ChunkSize) { return; }
		FRng Rn(InSeed);
		FSculptor S{ St, FVector3f(X, Y, Z), Rn.I(0, 3), InSeed };
		if (Kind >= 10) { StampMega(S, Kind); return; }
		auto Iron = [&](const V3& L, float) -> uint8 { const float N = FMath::Sin(L.X * 0.4f + 2.f) * FMath::Sin(L.Z * 0.35f) * FMath::Sin(L.Y * 0.45f + 1.f); return N > 0.38f ? (uint8)Moss : (N < -0.35f ? (uint8)RustMetal : (uint8)(Fm(L.X + L.Y + 200.f, 9.f) < 1.f ? Steel : Hull)); };
		if (Kind == 1)
		{
			// IL COLOSSO DELLA GUERRA DI PRIMA: caduto sulla schiena, il braccio ancora alzato, l'erba gli e' cresciuta addosso
			S.Vol(V3(-18.f, -14.f, -6.f), V3(12.f, 14.f, 15.f), [&](const V3& L) -> uint8 { const float M = FMath::Max3(FMath::Abs(L.X + 3.f) / 15.f, FMath::Abs(L.Y) / (13.f - 0.18f * (L.X + 18.f)), (L.Z + 2.f) / 15.f); if (M > 1.f) { return 0; } if (M < 0.84f) { return Fm(L.X + 40.f, 7.f) < 1.f ? (uint8)Steel : (uint8)0; } if (L.Z > 8.f && FMath::Abs(L.Y) < 5.f && FMath::Abs(L.X + 6.f) < 5.f) { return Len2(L.Y, L.X + 6.f) < 4.6f ? (uint8)0 : (uint8)Hazard; } return L.Z > 11.f && Rough(S, L, 20u) < 0.5f ? (uint8)Moss : Iron(L, 0.f); });
			S.Ell(V3(-6.f, 0, 4.f), V3(2.6f), Ember);
			S.EllFn(V3(-27.f, 3.f, 5.f), V3(9.f, 8.f, 9.f), [&](const V3& L, float K) -> uint8 { const V3 D = L - V3(-27.f, 3.f, 5.f); if (K < 0.72f) { return 0; } return D.Z > 3.f && FMath::Abs(D.X + 1.f) < 1.6f && FMath::Abs(D.Y) < 6.f ? (D.Y > 0.f ? (uint8)NeonRed : (uint8)Pupil) : Iron(L, K); });
			S.CapFn(V3(-12.f, 16.f, 6.f), V3(-10.f, 20.f, 27.f), 5.f, 4.4f, Iron); S.CapFn(V3(-10.f, 20.f, 27.f), V3(-3.f, 17.f, 47.f), 4.4f, 3.8f, Iron); for (int32 k = 0; k < 4; ++k) { S.CapFn(V3(-3.f, 14.f + k * 2.4f, 48.f), V3(3.f + k, 11.f + k * 4.f, 57.f - k), 1.6f, 1.f, Iron); }
			S.CapFn(V3(-10.f, -16.f, 2.f), V3(6.f, -28.f, 1.f), 4.8f, 4.f, Iron); S.CapFn(V3(6.f, -28.f, 1.f), V3(24.f, -25.f, 0.f), 4.f, 3.6f, Iron);
			S.CapFn(V3(12.f, 7.f, 1.f), V3(26.f, 10.f, 17.f), 5.4f, 5.f, Iron); S.CapFn(V3(26.f, 10.f, 17.f), V3(38.f, 11.f, -3.f), 5.f, 4.4f, Iron); S.CapFn(V3(12.f, -7.f, 0.f), V3(36.f, -9.f, 0.f), 5.4f, 4.6f, Iron);
			S.CapFn(V3(-4.f, -3.f, 12.f), V3(-13.f, -8.f, 52.f), 1.7f, 1.2f, [&](const V3& L, float T) -> uint8 { return T > 0.7f ? Gold : (Fm(L.Z, 8.f) < 1.f ? Gold : Steel); }); S.Cap(V3(-15.f, -16.f, 44.f), V3(-9.f, 0.f, 42.f), 1.6f, 1.6f, Gold);   // la lancia dei Fedeli che l'ha ucciso
		}
		else if (Kind == 2)
		{
			// LA CHIGLIA: l'ossatura dell'ammiraglia di Dio, costole d'oro grandi come archi
			S.Curve(V3(-40.f, 0, 6.f), V3(0, 0, -10.f), V3(40.f, 3.f, 14.f), 3.f, 2.f, 40, [&](int32 i, float) { return i % 6 == 0 ? Gold : MarbleOld; });
			for (int32 k = 0; k < 9; ++k)
			{
				const float Px = -34.f + k * 8.5f, T = k / 8.f, W = 20.f * FMath::Sin((0.12f + T * 0.8f) * PI), H = 26.f + 14.f * FMath::Sin(T * PI);
				for (const float s : { -1.f, 1.f }) { const float Cut = Rn.F() < 0.35f ? Rn.R(0.4f, 0.8f) : 1.f; const V3 A(Px, 0, -2.f), B(Px, s * W * 1.9f, 2.f), D(Px + 3.f, s * W * 0.7f, H); V3 Pr = A; for (int32 i = 1; i <= 16; ++i) { const float F = i / 16.f; if (F > Cut) { break; } const V3 N = A * FMath::Square(1.f - F) + B * (2.f * F * (1.f - F)) + D * (F * F); S.Cap(Pr, N, FMath::Lerp(2.f, 0.9f, F), FMath::Lerp(2.f, 0.9f, F), i % 5 == 0 ? Gold : Marble); Pr = N; } }
			}
			S.CapFn(V3(-36.f, 0, 6.f), V3(-44.f, 0, 44.f), 2.6f, 1.4f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 7.f) < 1.f ? Gold : MarbleOld; }); S.Ring(V3(-44.f, 0, 45.f), 0.1f, 2.4f, V3(0, 1, 0), V3(0, 0, 1), HaloGold); S.Ring(V3(-43.f, 0, 40.f), 8.f, 1.f, V3(0, 1, 0), V3(0, 0, 1), HaloGold);
			for (int32 k = 0; k < 7; ++k) { const V3 P(Rn.R(-28.f, 30.f), Rn.R(-9.f, 9.f), 1.f); S.CapFn(P, P + V3(Rn.R(-3.f, 3.f), Rn.R(-3.f, 3.f), Rn.R(4.f, 9.f)), 1.7f, 1.2f, [](const V3&, float) { return MarbleOld; }); }
		}
		else if (Kind == 3)
		{
			// IL CIMITERO DEI ROBOT: file di fucili piantati con l'elmo sopra; in mezzo uno piu' alto prega
			for (int32 i = -4; i <= 4; ++i) for (int32 j = -4; j <= 4; ++j)
			{
				if (FMath::Abs(i) < 2 && FMath::Abs(j) < 2) { continue; } const float Px = i * 8.f + Rn.R(-0.8f, 0.8f), Py = j * 8.f + Rn.R(-0.8f, 0.8f); const uint32 Hh = Hash(i, j, InSeed); if (Hash01(Hh) < 0.14f) { continue; }
				S.Vol(V3(Px - 2.6f, Py - 1.6f, -3.f), V3(Px + 2.6f, Py + 1.6f, 1.4f), [&](const V3& L) -> uint8 { return L.Z < 1.3f * (1.f - FMath::Square((L.X - Px) / 2.6f)) ? Dirt : (uint8)0; });
				S.Cap(V3(Px - 2.f, Py, 0.f), V3(Px - 2.f + Rn.R(-0.6f, 0.6f), Py, 6.f), 0.5f, 0.5f, Steel); S.EllFn(V3(Px - 2.f, Py, 6.6f), V3(1.4f, 1.4f, 1.3f), [&](const V3& L, float) -> uint8 { return L.X > Px - 1.4f && L.Z < 6.8f && L.Z > 6.f ? (Hash01(Hh * 3u) < 0.12f ? (uint8)NeonRed : (uint8)Pupil) : (uint8)(Hash01(Hh * 5u) < 0.4f ? RustMetal : Hull); });
			}
			S.CapFn(V3(-2.f, -3.f, 0.f), V3(6.f, -3.f, 2.f), 2.4f, 2.f, Iron); S.CapFn(V3(-2.f, 3.f, 0.f), V3(6.f, 3.f, 2.f), 2.4f, 2.f, Iron); S.CapFn(V3(-2.f, 0, 3.f), V3(0, 0, 17.f), 5.f, 5.6f, Iron); S.EllFn(V3(3.f, 0, 25.f), V3(4.f, 3.6f, 4.4f), [&](const V3& L, float K) -> uint8 { return L.X > 5.f && FMath::Abs(L.Z - 24.6f) < 1.f ? (uint8)NeonRed : Iron(L, K); });
			for (const float s : { -1.f, 1.f }) { S.CapFn(V3(0, s * 6.f, 18.f), V3(6.f, s * 5.f, 11.f), 2.f, 1.8f, Iron); S.CapFn(V3(6.f, s * 5.f, 11.f), V3(9.f, s * 0.8f, 18.f), 1.8f, 1.2f, Iron); }
		}
		else
		{
			// IL POZZO: la guerra ha bucato il terreno e sotto c'e' la citta' dei server, ancora accesa
			S.Turned(0, 0, 25.f, -30.f, 20.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float R = 17.f + 2.f * FMath::Sin(A * 5.f) + 1.f * FMath::Sin(A * 11.f + 1.f) - L.Z * -0.06f;
				if (D > R) { return L.Z > -1.f && L.Z < 3.6f * FMath::Exp(-FMath::Square((D - R - 1.f) / 2.6f)) ? (Rough(S, L, 21u) < 0.3f ? (uint8)Rebar : (uint8)Rubble) : (uint8)0; }
				if (D > R - 1.6f && L.Z < 0.f) { const float K = Fm(L.Z + 60.f, 8.f); return K < 1.4f ? (uint8)Concrete : (Hash01(Hash((int32)(A * 9.f) + 40, (int32)FMath::Floor(L.Z), InSeed)) < 0.18f ? (uint8)NeonCyan : (Fm(L.Z + 60.f, 2.f) < 1.f ? (uint8)Electronics : (uint8)GlassDark)); }
				if (L.Z < -28.f) { return Fm(L.X + 60.f, 6.f) < 1.f || Fm(L.Y + 60.f, 6.f) < 1.f ? (uint8)NeonCyan : (uint8)Steel; }
				return FSculptor::Dig;
			});
			for (int32 k = 0; k < 40; ++k) { const float A = k * 0.23f, D = 13.4f, Zz = -k * 0.72f; S.Box(V3(FMath::Cos(A) * D - 2.f, FMath::Sin(A) * D - 2.f, Zz - 1.f), V3(FMath::Cos(A) * D + 2.f, FMath::Sin(A) * D + 2.f, Zz), k % 5 ? Steel : Hazard); }
			S.CapFn(V3(0, 0, -29.f), V3(0, 0, -9.f), 4.f, 3.2f, [&](const V3& L, float) -> uint8 { return Fm(L.Z + 60.f, 4.f) < 1.f ? NeonCyan : Electronics; });
			for (int32 k = 0; k < 7; ++k) { const float A = k * 0.9f; const V3 E(FMath::Cos(A) * 19.f, FMath::Sin(A) * 19.f, 2.f); S.Curve(V3(0, 0, -10.f), E * 0.5f + V3(0, 0, -10.f), E, 0.6f, 0.6f, 16, [&](int32, float) { return k & 1 ? Cable : Rebar; }); }
			S.CapFn(V3(20.f, 8.f, -3.f), V3(4.f, -2.f, 23.f), 1.6f, 1.2f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 5.f) < 1.f ? Hazard : Steel; }); S.Cap(V3(4.f, -2.f, 23.f), V3(2.f, -1.f, 4.f), 0.45f, 0.45f, Cable);
		}
	}
}
