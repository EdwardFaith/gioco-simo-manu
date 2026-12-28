// EYE IN THE SKY - (Claude di Manu) LE CASE DELLE TRE RAZZE: ognuno abita in un posto fatto per il suo corpo e per quello che e' (TRAMA.md).
//   SEGUACI  robot che ripetono la vita degli umani senza sapere perche': la torre delle capsule, la rastrelliera di ricarica,
//            la casa delle bambole (salotti tutti uguali, senza facciata), l'officina dei corpi
//   FEDELI   hanno le ali, non le scale, e sono gli ultimi della flotta di Dio: i nidi sugli steli, il chiostro, la casa-organo, l'arca rovesciata
//   FNORD    ragni: la tana a imbuto, il guscio a spirale, il sacco sulle otto zampe, il termitaio
// Come i monumenti: blocchi veri, si entra e si rompe. Q = quanto spazio c'e' dal centro del lotto (16..23 voxel).
#include "Terra/EyeTerraSculpt.h"

namespace EyeTerra
{
	namespace
	{
		FORCEINLINE float Fm(float A, float B) { const float M = FMath::Fmod(A, B); return M < 0.f ? M + B : M; }

		// ------------------------------------------------------------------ SEGUACI
		void Capsules(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			const float H = 58.f, C = 5.5f;
			// il fusto: cemento, i cavi che salgono, la porta sotto
			S.BoxFn(V3(-C, -C, 0.f), V3(C, C, H + 6.f), [&](const V3& L) -> uint8
			{
				const float Ax = FMath::Abs(L.X), Ay = FMath::Abs(L.Y);
				if (Ax < C - 1.5f && Ay < C - 1.5f) { return Fm(L.Z, 10.f) < 1.f && (Ax > 1.5f || Ay > 1.5f) ? P.Alt : (uint8)0; }
				if (L.Z < 7.f && (Ay < 2.2f || Ax < 2.2f)) { return 0; }
				return Fm(L.Z, 10.f) < 1.f ? P.Trim : (FMath::Abs(Ay - 3.f) < 0.6f ? (uint8)Cable : P.Main);
			});
			// le capsule: cubi appesi, ognuna un occhio di vetro. Dentro si sta in piedi in uno
			FRng Rn(S.Seed ^ 0xCA95u);
			const float W = FMath::Min(9.f, Q - C - 3.f);
			for (int32 f = 0; f < 5; ++f) for (int32 k = 0; k < 4; ++k)
			{
				const float R = Rn.F(), Of = Rn.R(-2.5f, 2.5f), Z = 9.f + f * 10.f + (k & 1) * 4.f + Rn.R(-1.f, 1.f), Out = W * Rn.R(0.8f, 1.f);
				if (R < 0.12f) { continue; }
				const V3 D = k == 0 ? V3(1, 0, 0) : (k == 1 ? V3(0, 1, 0) : (k == 2 ? V3(-1, 0, 0) : V3(0, -1, 0))), T(-D.Y, D.X, 0.f);
				const V3 M = D * (C + Out * 0.5f) + T * Of + V3(0, 0, Z + 4.f), E(FMath::Abs(D.X) * Out * 0.5f + FMath::Abs(T.X) * 4.6f, FMath::Abs(D.Y) * Out * 0.5f + FMath::Abs(T.Y) * 4.6f, 4.2f);
				const bool bLit = bAlive ? Rn.F() < 0.8f : Rn.F() < 0.3f;
				const uint8 Skin = Rn.F() < 0.25f ? P.Main : P.Alt;
				S.BoxFn(M - E, M + E, [&](const V3& L) -> uint8
				{
					const V3 G = L - M; const float Fw = G | D, Sd = G | T, Up = G.Z;
					const float Edge = FMath::Max(FMath::Abs(Sd) / 4.6f, FMath::Abs(Up) / 4.2f);
					if (Fw > Out * 0.5f - 1.f)
					{
						const float Rd = FMath::Sqrt(Sd * Sd + Up * Up);
						return Rd < 1.2f ? (bLit ? P.Glow : (uint8)Pupil) : (Rd < 2.9f ? (bLit ? (uint8)WindowLit : (uint8)GlassDark) : (Rd < 3.7f ? P.Trim : Skin));
					}
					return Edge > 0.78f ? (FMath::Abs(Fw) < 0.6f ? P.Trim : Skin) : FSculptor::Dig;
				});
			}
			// in cima: serbatoio, antenne, la luce rossa
			S.Turned(0, 0, 4.f, H + 6.f, H + 13.f, [&](const V3& L, float D, float) -> uint8 { return D > 3.f || L.Z > H + 12.f ? (Fm(L.Z, 3.f) < 1.f ? P.Trim : (uint8)RustMetal) : (uint8)0; });
			for (const float s : { -1.f, 1.f }) { S.Cap(V3(s * 4.5f, s * 4.5f, H + 5.f), V3(s * 4.5f, s * 4.5f, H + 20.f), 0.6f, 0.45f, P.Trim); S.Ell(V3(s * 4.5f, s * 4.5f, H + 20.f), V3(1.f), NeonRed); }
			S.BoxFn(V3(-C - 4.f, -C - 1.f, 7.f), V3(C + 4.f, C + 1.f, 8.f), [&](const V3&) { return P.Trim; });   // la pensilina
		}

		void ChargeRack(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// una rastrelliera aperta alta quattro piani: i robot appesi alla presa, in fila, con la spia accesa
			const float Hx = 8.f, Hy = Q - 3.f, Fl = 11.f;
			for (int32 f = 0; f <= 4; ++f)
			{
				const float Z = f * Fl;
				S.BoxFn(V3(-Hx, -Hy, Z), V3(Hx, Hy, Z + 1.f), [&](const V3& L) -> uint8 { if (f > 0 && f < 4 && FMath::Abs(L.X) < 2.f && L.Y > Hy - 7.f && L.Y < Hy - 2.f) { return 0; } return FMath::Max(FMath::Abs(L.X) / Hx, FMath::Abs(L.Y) / Hy) > 0.93f ? P.Trim : P.Alt; });
				if (f == 4) { break; }
				S.BoxFn(V3(-1.f, -Hy + 2.f, Z + 1.f), V3(0.f, Hy - 8.f, Z + Fl), [&](const V3& L) -> uint8 { const float V = Fm(L.Y + Hy, 6.f); return V < 1.f ? P.Trim : (L.Z - Z > 9.f ? (uint8)Electronics : P.Main); });
				for (const float s : { -1.f, 1.f }) for (float y = -Hy + 6.f; y < Hy - 9.f; y += 6.f)
				{
					const uint32 Hh = Hash((int32)(y * 2.f) + 100, f * 2 + (s > 0.f ? 1 : 0), S.Seed);
					const float X = s * 2.6f;
					if (Hash01(Hh) < 0.18f) { S.Cap(V3(X - s, y, Z + 9.f), V3(X, y, Z + 5.f), 0.45f, 0.45f, Cable); continue; }   // posto vuoto: il cavo penzola
					// un robot che dorme: testa, spalle, busto, gambe
					const uint8 Arm = Hash01(Hh * 3u) < 0.5f ? (uint8)Steel : P.Main;
					S.Box(V3(X - 1.f, y - 1.f, Z + 1.f), V3(X + 1.f, y - 0.2f, Z + 4.f), Arm); S.Box(V3(X - 1.f, y + 0.2f, Z + 1.f), V3(X + 1.f, y + 1.f, Z + 4.f), Arm);
					S.Box(V3(X - 1.f, y - 1.6f, Z + 4.f), V3(X + 1.f, y + 1.6f, Z + 7.f), Arm);
					S.BoxFn(V3(X - 1.f, y - 1.f, Z + 7.f), V3(X + 1.f, y + 1.f, Z + 9.f), [&](const V3& L) -> uint8 { return s * (L.X - X) > 0.f && L.Z < Z + 8.f ? (bAlive || Hash01(Hh * 5u) < 0.4f ? P.Glow : (uint8)Pupil) : (uint8)Steel; });
				}
			}
			for (const float sx : { -1.f, 1.f }) for (int32 k = 0; k <= 3; ++k)
			{
				const float Y = FMath::Lerp(-Hy + 0.8f, Hy - 0.8f, k / 3.f);
				S.Box(V3(sx * Hx - 1.f, Y - 1.f, 0.f), V3(sx * Hx + 1.f, Y + 1.f, 4.f * Fl), P.Main);
				if (k < 3) { const float Y2 = FMath::Lerp(-Hy + 0.8f, Hy - 0.8f, (k + 1) / 3.f); for (int32 f = 0; f < 4; f += 2) { S.Cap(V3(sx * Hx, Y, f * Fl + 11.f), V3(sx * Hx, Y2, f * Fl + 22.f), 0.6f, 0.6f, P.Trim); } }
			}
			// le scale di servizio nel buco
			for (int32 f = 0; f < 3; ++f) for (int32 i = 0; i < 11; ++i) { const float Y = Hy - 7.f + (f % 2 ? 5.f - i * 0.45f : i * 0.45f); S.Box(V3(-2.f, Y - 0.6f, f * Fl + 1.f + i), V3(2.f, Y + 0.6f, f * Fl + 1.6f + i), Rail); }
			// sul tetto i trasformatori: colonne a dischi, e l'arco acceso
			for (const float s : { -1.f, 0.f, 1.f })
			{
				S.Turned(0.f, s * (Hy - 6.f), 4.f, 45.f, 58.f, [&](const V3& L, float D, float) -> uint8 { const float R = Fm(L.Z, 3.f) < 1.f ? 3.6f : 2.f; return D < R ? (R > 3.f ? P.Alt : (uint8)RustMetal) : (uint8)0; });
				S.Ell(V3(0.f, s * (Hy - 6.f), 59.f), V3(2.4f), P.Glow);
			}
			S.Curve(V3(0, -Hy + 6.f, 59.f), V3(0, 0, 70.f), V3(0, Hy - 6.f, 59.f), 0.7f, 0.7f, 20, [&](int32 i, float) { return i % 3 ? (uint8)Cable : (uint8)NeonCyan; });
		}

		void DollHouse(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// LA CASA DELLE BAMBOLE: sette salotti tutti uguali, senza la parete davanti. I robot ci recitano la vita degli umani
			const float Hx = 8.f, Hy = FMath::Min(Q - 2.f, 20.f), Fl = 11.f; const int32 Nf = 5;
			const float Rw = 2.f * Hy / 3.f;
			S.BoxFn(V3(-Hx, -Hy, 0.f), V3(Hx, Hy, Nf * Fl + 1.f), [&](const V3& L) -> uint8
			{
				const int32 F = FMath::Clamp((int32)(L.Z / Fl), 0, Nf); const float Z = L.Z - F * Fl, U = L.Y + Hy; const int32 R = FMath::Clamp((int32)(U / Rw), 0, 2); const float V = U - R * Rw;
				const bool bShell = Z < 1.f || V < 1.f || L.Y > Hy - 1.f || L.X < -Hx + 1.f;
				const uint32 Hr = Hash(R, F, S.Seed ^ 0xD011u);
				if (bShell)
				{
					if (L.X > Hx - 1.f) { return Z < 1.f || V < 1.f ? P.Trim : P.Main; }
					if (L.X < -Hx + 1.f && V > 1.f && Z >= 1.f)
					{
						// la carta da parati; in mezzo la finestra finta, col paesaggio dipinto
						if (V > Rw * 0.35f && V < Rw * 0.75f && Z > 4.f && Z < 8.f) { return Z < 5.5f ? (uint8)Moss : (uint8)ScreenBlue; }
						return Fm(V, 2.f) < 1.f ? Wallpaper : (uint8)(Hr & 1 ? Cloth : Wallpaper);
					}
					if (Z < 1.f && F > 0 && F < Nf && FMath::Abs(L.X + Hx - 4.f) < 2.f && R == 1 && V > 3.f && V < 7.f) { return 0; }   // il buco della scala a pioli
					if (V < 1.f && R > 0 && Z >= 1.f && Z < 7.f && L.X > -4.f && L.X < 0.f) { return 0; }   // la porta fra le stanze
					return Z < 1.f ? (uint8)(F == Nf ? P.Main : Plank) : P.Alt;
				}
				if (F >= Nf) { return 0; }
				// i mobili, sempre gli stessi: tappeto, divano, tavolino, televisore, lampada
				if (Z < 1.6f && FMath::Abs(L.X) < 5.f && V > 3.f && V < Rw - 3.f) { return Carpet; }
				if (Z < 3.f && L.X < -3.f && L.X > -6.f && V > 3.f && V < Rw - 4.f && R != 1) { return Sofa; }
				if (Z < 4.6f && L.X < -5.f && V > 3.f && V < Rw - 4.f && R != 1) { return Sofa; }
				if (L.X > 3.f && L.X < 4.6f && V > Rw * 0.4f && V < Rw * 0.8f && Z < 5.f) { return Z < 2.6f ? (uint8)Plank : (L.X < 4.f ? (uint8)(bAlive || (Hr & 3) == 0 ? ScreenBlue : GlassDark) : (uint8)Electronics); }
				if (Z > Fl - 2.f && FMath::Abs(L.X + 1.f) < 1.2f && FMath::Abs(V - Rw * 0.5f) < 1.2f) { return bAlive || (Hr & 3) != 2 ? LampShade : GlassDark; }
				// il robot seduto (o a terra)
				if (R != 1 && FMath::Abs(V - Rw * 0.45f) < 1.f && L.X > -4.6f && L.X < -2.6f && Z >= 3.f && Z < 7.2f) { return Z > 5.4f ? (L.X > -3.4f && Z < 6.4f ? P.Glow : (uint8)Steel) : (uint8)((Hr >> 4) % 3u == 0 ? GoodsRed : ((Hr >> 4) % 3u == 1 ? GoodsBlue : Cloth)); }
				if (R == 1 && FMath::Abs(L.X + Hx - 4.f) < 2.f && V > 3.f && V < 7.f && L.X < -Hx + 3.2f && FMath::Fmod(L.Z, 2.f) < 1.f) { return Rail; }
				return 0;
			});
			// il tetto spiovente di una casetta, l'antenna, il cartellone con la famiglia
			S.Vol(V3(-Hx - 1.f, -Hy - 1.f, Nf * Fl + 1.f), V3(Hx + 1.f, Hy + 1.f, Nf * Fl + 11.f), [&](const V3& L) -> uint8
			{
				const float T = Nf * Fl + 1.f + (Hx + 1.f - FMath::Abs(L.X)) * 1.05f; if (FMath::Abs(L.Y) > Hy + 1.f) { return 0; }
				return L.Z < T && (L.Z > T - 1.7f || FMath::Abs(L.Y) > Hy) ? (L.Z > T - 1.7f ? (uint8)(Fm(L.Y, 5.f) < 1.f ? P.Trim : FactoryBrick) : P.Alt) : (uint8)0;
			});
			S.Cap(V3(0, -Hy + 5.f, 62.f), V3(0, -Hy + 5.f, 76.f), 0.6f, 0.45f, P.Trim); for (int32 k = 0; k < 4; ++k) { S.Cap(V3(0, -Hy + 5.f - 4.f + k * 0.7f, 68.f + k * 2.f), V3(0, -Hy + 5.f + 4.f - k * 0.7f, 68.f + k * 2.f), 0.45f, 0.45f, P.Trim); }
			S.Box(V3(-3.f, Hy * 0.3f, 60.f), V3(-1.f, Hy * 0.3f + 2.f, 70.f), P.Trim);
			S.Eyeball(V3(-2.f, Hy * 0.3f + 1.f, 72.f), 4.6f, V3(1, 0, 0), P.Glow);
		}

		void BodyShop(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// L'OFFICINA DEI CORPI: il capannone a botte, il braccio che regge un busto enorme, le vasche
			const float R = FMath::Min(Q - 3.f, 17.f), Hy = Q - 1.5f;
			S.Vol(V3(-R, -Hy, 0.f), V3(R, Hy, R * 1.25f + 1.f), [&](const V3& L) -> uint8
			{
				if (FMath::Abs(L.Y) > Hy) { return 0; }
				const float D = FMath::Sqrt(L.X * L.X + FMath::Square(L.Z / 1.25f));
				if (D > R) { return 0; }
				const float A = FMath::Atan2(L.Z / 1.25f, L.X);
				if (D > R - 1.5f)
				{
					if (FMath::Abs(A - PI * 0.5f) < 0.42f && Fm(L.Y, 9.f) > 1.5f) { return Fm(L.Y, 3.f) < 1.f ? P.Trim : (uint8)0; }   // il tetto e' aperto
					return Fm(L.Y + 50.f, 9.f) < 1.5f ? P.Trim : (Fm(A * 9.f, 1.f) < 0.15f ? P.Main : (uint8)Cladding);
				}
				if (FMath::Abs(L.Y) > Hy - 1.5f && !(FMath::Abs(L.X) < 6.5f && L.Z < 12.f)) { return L.Z > 13.f && L.Z < 14.5f && FMath::Abs(L.X) < 8.f ? P.Glow : P.Main; }
				if (L.Z < 1.f) { return FMath::Abs(L.X) < 1.f ? (uint8)Hazard : P.Floor2; }
				return 0;
			});
			S.BoxFn(V3(R - 3.f, -5.f, 0.f), V3(R + 1.f, 5.f, 10.f), [&](const V3&) { return FSculptor::Dig; });   // la porta sulla strada
			// il braccio a tre ossa che esce dal tetto e tiene il busto
			const V3 A(-6.f, 0.f, 1.f), B(-8.f, 0.f, 34.f), C(4.f, 0.f, 50.f), D(7.f, 0.f, 41.f);
			S.Turned(-6.f, 0.f, 5.f, 0.f, 4.f, [&](const V3&, float Dd, float) -> uint8 { return Dd > 4.f ? (uint8)Hazard : P.Trim; });
			S.CapFn(A, B, 3.f, 2.4f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 8.f) < 1.5f ? (uint8)Hazard : P.Trim; }); S.Ell(B, V3(3.8f), P.Main);
			S.Cap(B, C, 2.4f, 2.f, P.Trim); S.Ell(C, V3(3.f), P.Main); S.Cap(C, D, 1.8f, 1.6f, P.Trim);
			S.Cap(V3(-10.f, 0, 30.f), V3(-1.f, 0, 45.f), 0.8f, 0.8f, Cable);
			S.EllFn(V3(7.f, 0, 33.f), V3(5.f, 8.f, 6.f), [&](const V3& L, float K) -> uint8 { return L.X > 10.f && FMath::Abs(L.Y) < 2.f ? P.Glow : (K < 0.7f ? (uint8)Electronics : (Fm(L.Z, 4.f) < 1.f ? P.Trim : P.Main)); });
			S.Eyeball(V3(8.f, 0, 41.f), 2.8f, V3(1, 0, 0), P.Glow);
			for (const float s : { -1.f, 1.f }) { S.Cap(V3(7.f, s * 8.f, 35.f), V3(7.f, s * 9.5f, 26.f), 1.7f, 1.3f, P.Trim); for (int32 k = 0; k < 3; ++k) { S.Cap(V3(6.f + k, s * 9.f, 25.f), V3(6.f + k, s * 9.6f, 21.f - k * 2.f), 0.45f, 0.45f, Cable); } }
			// le vasche con dentro la pelle finta
			for (const float s : { -1.f, 1.f }) for (int32 k = 0; k < 2; ++k)
			{
				const float Y = s * (7.f + k * 6.5f), X = 5.f;
				S.Turned(X, Y, 2.8f, 0.f, 9.f, [&](const V3& L, float Dd, float) -> uint8 { return L.Z < 1.6f || L.Z > 8.f ? P.Trim : (Dd > 1.9f ? (uint8)(bAlive ? ScreenPink : GlassDark) : (uint8)Flesh); });
			}
		}

		// ------------------------------------------------------------------ FEDELI
		void AngelNests(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// I NIDI SUGLI STELI: chi vola non ha scale. Calici di marmo a quote diverse, il letto di foglie d'oro, un filo di luce
			FRng Rn(S.Seed ^ 0xA9E1u);
			const float Rm = Q - 9.f;
			for (int32 k = 0; k < 5; ++k)
			{
				const float A = k * 1.2566f + 0.4f, D = k == 0 ? 0.f : Rm * Rn.R(0.85f, 1.f), H = k == 0 ? 62.f : 26.f + k * 6.5f + Rn.R(-3.f, 3.f), R = k == 0 ? 10.f : Rn.R(6.5f, 8.5f);
				const float X = FMath::Cos(A) * D, Y = FMath::Sin(A) * D;
				S.CapFn(V3(X * 0.8f, Y * 0.8f, -4.f), V3(X, Y, H), 2.6f, 1.6f, [&](const V3& L, float T) -> uint8 { return Fm(L.Z + FMath::Atan2(L.Y - Y, L.X - X) * 2.f, 9.f) < 1.f ? P.Trim : P.Main; });
				S.Turned(X * 0.8f, Y * 0.8f, 5.f, 0.f, 5.f, [&](const V3& L, float Dd, float An) -> uint8 { return Dd < 5.f - L.Z + 0.6f * FMath::Cos(An * 6.f) ? P.Alt : (uint8)0; });
				// il calice a petali
				S.Turned(X, Y, R + 1.f, H - 3.f, H + 10.f, [&](const V3& L, float Dd, float An) -> uint8
				{
					const float T = (L.Z - H + 3.f) / 13.f, Pe = FMath::Abs(FMath::Cos(An * 4.f)), Rr = R * FMath::Sqrt(FMath::Clamp(T * 1.5f, 0.f, 1.f)) + 0.4f;
					if (T > 0.5f + 0.5f * Pe) { return 0; }
					if (Dd < Rr && Dd > Rr - 1.6f) { return T > 0.38f + 0.5f * Pe || Pe < 0.12f ? P.Trim : P.Main; }
					if (Dd < Rr && L.Z < H) { return L.Z > H - 1.f ? (uint8)(Fm(Dd, 3.f) < 1.f ? LeafGold : Cloth) : P.Alt; }
					return 0;
				});
				if (bAlive || Rn.F() < 0.5f) { S.Ell(V3(X, Y, H + 4.f), V3(1.6f), P.Glow); }
				// il baldacchino: tre costole e la punta
				for (int32 r = 0; r < 3; ++r) { const float B = r * 2.094f + A; S.Curve(V3(X + FMath::Cos(B) * R * 0.9f, Y + FMath::Sin(B) * R * 0.9f, H + 5.f), V3(X + FMath::Cos(B) * R, Y + FMath::Sin(B) * R, H + 17.f), V3(X, Y, H + 18.f), 0.8f, 0.6f, 12, [&](int32, float) { return P.Trim; }); }
				S.Cap(V3(X, Y, H + 17.f), V3(X, Y, H + 25.f), 1.2f, 0.4f, P.Trim);
			}
			S.Turned(0, 0, 6.f, 0.f, 2.f, [&](const V3& L, float D, float) -> uint8 { return D > 4.8f ? P.Trim : (L.Z < 1.f ? (uint8)Crystal : (uint8)0); });
		}

		void Cloister(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// IL CHIOSTRO: portico a due ordini attorno a un giardino, l'albero d'oro in mezzo, quattro torrette
			const float E = Q - 1.5f, In = E - 8.f;
			S.Vol(V3(-E, -E, 0.f), V3(E, E, 29.f), [&](const V3& L) -> uint8
			{
				const float M = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)); if (M > E) { return 0; }
				const float Al = FMath::Abs(L.X) > FMath::Abs(L.Y) ? L.Y : L.X;
				if (M < In) { return L.Z < 1.f ? (uint8)(FMath::Abs(L.X) < 1.5f || FMath::Abs(L.Y) < 1.5f ? P.Alt : Moss) : (uint8)0; }
				const float Z = Fm(L.Z, 14.f); const int32 F = (int32)(L.Z / 14.f);
				if (F >= 2) { return M > E - 1.f || M < In + 1.f ? (Fm(Al + 60.f, 3.f) < 1.f ? P.Trim : (uint8)0) : (uint8)0; }   // i merli
				if (Z > 12.f) { return (M > E - 1.f || M < In + 1.f) ? P.Trim : P.Main; }
				if (M < In + 1.6f || M > E - 1.6f)
				{
					const float U = FMath::Abs(Fm(Al + 60.f, 6.f) - 3.f);   // 0 in mezzo all'arco, 3 sulla colonna
					if (M > E - 1.6f && F == 0 && FMath::Abs(Al) < 4.f && Z < 10.f) { return 0; }
					if (M > E - 1.6f && F == 0 && Z < 4.f) { return P.Main; }
					return U < 2.1f && Z < 7.5f + FMath::Sqrt(FMath::Max(0.f, 4.4f - U * U)) ? (uint8)0 : (U > 2.6f && Z > 6.f && Z < 7.2f ? P.Trim : P.Main);
				}
				return L.Z < 1.f ? ((int32)(FMath::Floor(L.X / 2.f) + FMath::Floor(L.Y / 2.f)) & 1 ? P.Floor : P.Floor2) : (uint8)0;
			});
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				const float X = sx * (E - 4.f), Y = sy * (E - 4.f);
				S.Turned(X, Y, 5.f, 28.f, 50.f, [&](const V3& L, float D, float A) -> uint8
				{
					if (L.Z < 38.f) { return D < 4.2f && D > 2.8f ? (FMath::Cos(A * 4.f) > 0.4f && L.Z > 30.f && L.Z < 36.f ? (uint8)0 : (L.Z > 37.f ? P.Trim : P.Main)) : (uint8)0; }
					const float R = 4.9f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((L.Z - 38.f) / 7.f))); return L.Z < 45.f ? (D < R && D > R - 1.5f ? P.Trim : (uint8)0) : (D < 0.7f ? P.Trim : (uint8)0);
				});
				if (bAlive) { S.Ell(V3(X, Y, 32.f), V3(1.5f), P.Glow); }
			}
			S.CapFn(V3(0, 0, -1.f), V3(0, 0, 16.f), 2.4f, 1.4f, [](const V3&, float) { return Bark; });
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.047f; const V3 T(FMath::Cos(A) * 7.f, FMath::Sin(A) * 7.f, 20.f + (k & 1) * 4.f); S.Cap(V3(0, 0, 12.f), T, 1.2f, 0.6f, Bark); S.EllFn(T, V3(4.6f, 4.6f, 3.6f), [&](const V3& L, float K) -> uint8 { return K > 0.55f || Hash01(Hash((int32)L.X + 90, (int32)L.Y * 7 + (int32)L.Z * 31, S.Seed)) < 0.5f ? LeafGold : (uint8)0; }); }
			S.Ell(V3(0, 0, 27.f), V3(5.5f, 5.5f, 4.5f), LeafGold);
		}

		void OrganHouse(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// LA CASA-ORGANO: la facciata sono canne d'oro e di marmo, il rosone, dietro la navata
			const float Hy = Q - 2.f;
			S.Vol(V3(-Q + 2.f, -9.f, 0.f), V3(7.f, 9.f, 34.f), [&](const V3& L) -> uint8
			{
				const float Ay = FMath::Abs(L.Y); if (L.X < -Q + 2.f || L.X > 7.f || Ay > 9.f) { return 0; }
				const float Top = 20.f + (9.f - Ay) * 1.4f; if (L.Z > Top) { return 0; }
				if (Ay > 7.5f || L.Z > Top - 1.8f || L.X < -Q + 3.5f) { return Fm(L.X + 60.f, 7.f) < 1.2f ? P.Trim : (L.Z > 7.f && L.Z < 16.f && Fm(L.X + 60.f, 7.f) > 3.f && Fm(L.X + 60.f, 7.f) < 5.4f ? (uint8)(bAlive ? HaloGold : GlassDark) : P.Main); }
				return L.Z < 1.f ? (Ay < 2.f ? (uint8)Carpet : P.Floor) : (Ay > 3.f && Ay < 6.5f && L.Z < 2.6f && Fm(L.X + 60.f, 4.f) < 1.5f && L.X < 2.f ? (uint8)Plank : (uint8)0);
			});
			for (int32 k = -7; k <= 7; ++k)
			{
				const float Y = k * Hy / 7.4f, A = FMath::Abs((float)k), H = 60.f - A * A * 0.62f - (k & 1) * 7.f, R = FMath::Min(1.75f, Hy / 13.f);
				if (A < 2.f) { continue; }
				S.Turned(7.f + (k & 1), Y, R, A < 3.f ? 14.f : 0.f, H, [&](const V3& L, float D, float) -> uint8
				{
					if (L.Z > H - 3.f && D < R - 0.8f) { return 0; }
					const float Zb = L.Z - (A < 3.f ? 14.f : 0.f);
					if (Zb > 6.f && Zb < 9.f && L.X > 7.f) { return Pupil; }   // la bocca della canna
					return Fm(L.Z, 13.f) < 1.f || (k & 1) ? P.Trim : P.Main;
				});
			}
			S.BoxFn(V3(6.f, -6.5f, 0.f), V3(9.f, 6.5f, 34.f), [&](const V3& L) -> uint8
			{
				const float Ay = FMath::Abs(L.Y); if (L.Z < 8.f && Ay < 3.2f) { return FSculptor::Dig; } if (L.Z < 11.5f && Ay * Ay + FMath::Square(L.Z - 8.f) < 10.f) { return FSculptor::Dig; }
				const float D = FMath::Sqrt(L.Y * L.Y + FMath::Square(L.Z - 21.f)), An = FMath::Atan2(L.Z - 21.f, L.Y);
				if (D < 5.4f) { return D < 1.4f ? P.Glow : (FMath::Cos(An * 8.f) > 0.75f || D > 4.6f ? P.Trim : (uint8)(FMath::Cos(An * 4.f) > 0.f ? ScreenBlue : HaloGold)); }
				return L.Z > 32.f || Ay > 5.5f ? P.Trim : P.Main;
			});
			for (const float s : { -1.f, 1.f }) { S.Cap(V3(6.f, s * 12.f, 0.f), V3(-6.f, s * 9.f, 20.f), 1.2f, 1.f, P.Alt); S.Cap(V3(-10.f, s * 14.f, 0.f), V3(-12.f, s * 9.f, 20.f), 1.4f, 1.f, P.Alt); }
			S.Ring(V3(7.f, 0, 45.f), 7.f, 0.9f, V3(0, 1, 0), V3(0, 0, 1), P.Trim); S.Ell(V3(7.f, 0, 45.f), V3(2.f), P.Glow); S.Cap(V3(7.f, 0, 33.f), V3(7.f, 0, 58.f), 0.7f, 0.5f, P.Trim);
		}

		void ArkHouse(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// L'ARCA ROVESCIATA: lo scafo di una scialuppa della flotta di Dio, capovolto su archi, fa da tetto a chi e' rimasto
			const float Lh = Q - 1.f, W = FMath::Min(12.f, Q * 0.55f), Z0 = 13.f, Hh = 17.f;
			S.Vol(V3(-W - 1.f, -Lh, Z0), V3(W + 1.f, Lh, Z0 + Hh + 1.f), [&](const V3& L) -> uint8
			{
				const float T = L.Y / Lh; if (FMath::Abs(T) > 1.f) { return 0; }
				const float Wt = W * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Pow(FMath::Abs(T), 3.f))), Ht = Hh * (0.72f + 0.28f * T * T), U = FMath::Abs(L.X) / FMath::Max(Wt, 0.5f), V = (L.Z - Z0) / Ht;
				const float D = FMath::Pow(U, 2.4f) + FMath::Pow(FMath::Max(V, 0.f), 2.f); if (D > 1.f) { return 0; }
				const float Di = FMath::Pow(FMath::Abs(L.X) / FMath::Max(Wt - 1.6f, 0.3f), 2.4f) + FMath::Pow(FMath::Max(L.Z - Z0, 0.f) / FMath::Max(Ht - 1.6f, 0.3f), 2.f);
				if (Di < 1.f) { return 0; }
				if (FMath::Abs(L.X) < 1.f && V > 0.6f) { return P.Trim; }   // la chiglia
				if (V > 0.32f && V < 0.5f && Fm(L.Y + 60.f, 6.f) < 2.2f) { return bAlive || Fm(L.Y + 60.f, 18.f) < 6.f ? (uint8)HaloGold : (uint8)GlassDark; }   // gli oblo'
				return L.Z < Z0 + 1.4f || Fm(L.Y + 60.f, 9.f) < 1.f ? P.Trim : (Fm(L.Z, 3.f) < 1.f ? P.Alt : P.Main);
			});
			for (int32 k = 0; k < 4; ++k)
			{
				const float Y = FMath::Lerp(-Lh * 0.78f, Lh * 0.78f, k / 3.f), Wk = W * (k == 0 || k == 3 ? 0.72f : 0.95f);
				for (const float s : { -1.f, 1.f }) { S.CapFn(V3(s * Wk, Y, -3.f), V3(s * Wk, Y, Z0 + 1.f), 1.9f, 1.4f, [&](const V3& L, float T) -> uint8 { return T > 0.85f || (T > 0.2f && T < 0.28f) ? P.Trim : P.Main; }); S.Curve(V3(s * Wk, Y, 8.f), V3(s * Wk * 0.7f, Y, Z0 + 1.f), V3(0, Y, Z0 + 1.f), 0.9f, 0.9f, 8, [&](int32, float) { return P.Alt; }); }
			}
			S.BoxFn(V3(-W + 2.f, -Lh * 0.8f, Z0 - 0.5f), V3(W - 2.f, Lh * 0.8f, Z0 + 0.6f), [&](const V3& L) -> uint8 { return FMath::Abs(L.Y) < 4.f && FMath::Abs(L.X) < 4.f ? (uint8)0 : (uint8)Plank; });
			S.Turned(0, 0, 3.6f, 0.f, 2.f, [&](const V3&, float D, float) -> uint8 { return D > 2.4f ? P.Trim : P.Glow; });
			// il timone alzato come un altare e le vele di marmo
			for (const float s : { -1.f, 1.f })
			{
				S.Vol(V3(-0.9f, s > 0 ? 2.f : -15.f, Z0 + 12.f), V3(0.9f, s > 0 ? 15.f : -2.f, 62.f), [&](const V3& L) -> uint8 { const float Y = FMath::Abs(L.Y) - 2.f, T = (L.Z - Z0 - 12.f) / 36.f; if (T < 0.f || T > 1.f || FMath::Abs(L.X) > 0.9f) { return 0; } const float We = 12.5f * FMath::Sin(FMath::Pow(1.f - T, 0.7f) * 1.7f); return Y < We ? (Y > We - 1.4f || Fm(L.Z, 8.f) < 1.f ? P.Trim : P.Main) : (uint8)0; });
			}
			S.CapFn(V3(0, 0, Z0 + 14.f), V3(0, 0, 68.f), 1.3f, 0.7f, [&](const V3&, float) { return P.Trim; });
			S.Ring(V3(0, 0, 70.f), 4.f, 0.8f, V3(0, 1, 0), V3(0, 0, 1), P.Glow);
		}

		// ------------------------------------------------------------------ FNORD
		void FunnelDen(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// LA TANA A IMBUTO: un collo storto di terra e ossa, la bocca in alto larga coi fili tesi, i cunicoli ai piedi
			const float R0 = Q - 4.f; constexpr float H = 50.f;
			auto Ax = [&](float Z) { const float T = Z / H; return V3(FMath::Sin(T * 2.4f) * 5.f, FMath::Sin(T * 1.7f + 0.6f) * 4.f - 2.2f, Z); };
			S.Vol(V3(-Q, -Q, 0.f), V3(Q, Q, H), [&](const V3& L) -> uint8
			{
				const V3 C = Ax(L.Z); const float T = L.Z / H, Dx = L.X - C.X, Dy = L.Y - C.Y, D = FMath::Sqrt(Dx * Dx + Dy * Dy), A = FMath::Atan2(Dy, Dx);
				const float Sp = FMath::Frac(A / (2.f * PI) + L.Z / 13.f), R = R0 * (0.36f + 0.62f * FMath::Square(1.f - T) + 0.42f * FMath::Pow(T, 5.f)) + (Sp < 0.22f ? 1.4f : 0.f);
				if (D > R) { return 0; }
				if (D < R - 2.6f) { return L.Z < 1.f ? (uint8)(Fm(D, 4.f) < 1.f ? P.Glow : P.Floor) : (FMath::Abs(L.Z - 24.f) < 0.6f && Fm(D, 3.f) < 1.f ? (uint8)WebDense : (uint8)0); }
				if (L.Z < 8.f && FMath::Cos(A * 3.f) > 0.62f + 0.04f * L.Z) { return 0; }
				if (Sp < 0.22f) { return P.Main; }
				if (FMath::Sin(A * 7.f + L.Z * 0.5f) * FMath::Sin(L.Z * 0.55f + 1.f) > 0.86f) { return bAlive ? P.Glow : (uint8)0; }
				return FMath::Sin(A * 5.f + L.Z * 0.3f) > 0.4f ? P.Floor2 : P.Alt;
			});
			const V3 M = Ax(H);
			for (int32 k = 0; k < 9; ++k)
			{
				const float A = k * 0.698f, R = R0 * 0.78f; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f);
				S.Curve(M + D * (R - 1.f) - V3(0, 0, 2.f), M + D * (R + 3.f) + V3(0, 0, 6.f), M + D * (R - 2.f) + V3(0, 0, 13.f), 1.7f, 0.5f, 10, [&](int32, float T) { return T > 0.7f ? P.Trim : P.Main; });
				if (k % 3 == 0) { S.Cap(M + D * R, V3(D.X * Q, D.Y * Q, 1.f), 0.45f, 0.45f, WebDense); }
				S.Cap(M + D * R, M - V3(0, 0, 9.f), 0.45f, 0.45f, WebDense);
			}
			S.Ell(M - V3(0, 0, 9.f), V3(3.f, 3.f, 4.f), P.Glow);
		}

		void ShellHouse(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// IL GUSCIO: una spirale di chitina e osso; si entra dalla bocca, la camera delle uova e' in fondo
			const float R = Q - 3.f; const V3 C(0.f, 0.f, R * 0.95f);
			S.Vol(V3(-R * 0.62f, -R - 1.f, 0.f), V3(R * 0.62f, R + 1.f, R * 2.f), [&](const V3& L) -> uint8
			{
				const float Dy = L.Y - C.Y, Dz = L.Z - C.Z, D = FMath::Sqrt(Dy * Dy + Dz * Dz); if (D > R) { return 0; }
				float A = FMath::Atan2(Dz, -Dy) + 1.1f; if (A < 0.f) { A += 2.f * PI; }   // 0 alla bocca (in basso davanti)
				// spirale logaritmica: a ogni giro il raggio va a 0.42
				const float Tu = A / (2.f * PI), Lk = FMath::Loge(FMath::Max(D, 0.6f) / R) / FMath::Loge(0.42f), Fr = Lk + Tu * 1.f, Wd = Fr - FMath::FloorToFloat(Fr), Rm = R * FMath::Pow(0.42f, Lk - Wd + 0.5f), Tb = Rm * 0.62f;
				const float V = (Wd - 0.5f) * 2.f, U = L.X / FMath::Max(Tb, 1.f), K = U * U + V * V;
				if (K > 1.f) { return 0; }
				const float Th = FMath::Clamp(1.8f / FMath::Max(Tb, 2.f), 0.12f, 0.7f);
				if (K < FMath::Square(1.f - Th)) { return D < R * 0.2f ? P.Glow : (uint8)0; }
				const float Rb = Fm(A * 7.f + Lk * 5.f, 2.f);
				if (Rb < 0.35f) { return P.Main; }
				if (FMath::Abs(FMath::Abs(U) - 0.62f) < 0.09f) { return bAlive ? P.Glow : P.Alt; }
				return Rb < 1.f ? P.Trim : P.Alt;
			});
			// la bocca: davanti, larga; i denti attorno e il gocciolio
			S.EllFn(V3(0, -R * 0.62f, 6.f), V3(7.f, 9.f, 8.f), [&](const V3& L, float) -> uint8 { return L.Z > 0.f ? FSculptor::Dig : (uint8)0; });
			for (int32 k = 0; k < 9; ++k) { const float A = FMath::Lerp(0.15f, PI - 0.15f, k / 8.f); const V3 B(FMath::Cos(A) * 8.f, -R * 0.82f, 1.f + FMath::Sin(A) * 12.f); S.Cap(B, B * 0.9f + V3(0, -4.f, -FMath::Sin(A) * 3.f), 1.4f, 0.4f, P.Main); }
			FRng Rn(S.Seed ^ 0x6C0u);
			for (int32 k = 0; k < 12; ++k) { const float A = k / 12.f * PI * 1.6f + 0.6f; S.Cap(C + V3(0, -FMath::Cos(A) * R, FMath::Sin(A) * R), C + V3(Rn.R(-2.f, 2.f), -FMath::Cos(A) * (R + 4.f), FMath::Sin(A) * (R + 5.f)), 1.6f, 0.4f, P.Main); }
			for (const float s : { -1.f, 1.f }) for (int32 k = 0; k < 3; ++k) { S.Curve(V3(s * R * 0.45f, (k - 1) * 9.f, 9.f), V3(s * (R * 0.75f), (k - 1) * 11.f, 14.f), V3(s * (Q - 2.f), (k - 1) * 13.f, -2.f), 1.8f, 0.7f, 10, [&](int32 i, float) { return i % 4 ? P.Trim : P.Main; }); }   // le zampe che lo tengono
		}

		void LegSac(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// IL SACCO SULLE OTTO ZAMPE: la casa sta in alto, gonfia, e sotto ci passa la strada
			const V3 C(0, 0, 38.f);
			for (int32 k = 0; k < 8; ++k)
			{
				const float A = (k + 0.5f) * 0.7854f; const V3 D(FMath::Cos(A), FMath::Sin(A), 0.f); const float O = Q - 2.f;
				const V3 K0 = C + D * 8.f, K1 = D * (O * 0.92f) + V3(0, 0, 56.f + (k & 1) * 5.f), K2 = D * O + V3(0, 0, 24.f), K3 = D * (O * 0.88f) - V3(0, 0, 5.f);
				S.Cap(K0, K1, 1.9f, 1.5f, P.Trim); S.Ell(K1, V3(2.2f), P.Main); S.Cap(K1, K2, 1.6f, 1.4f, P.Trim); S.Ell(K2, V3(1.9f), P.Main); S.CapFn(K2, K3, 1.5f, 0.8f, [&](const V3& L, float) -> uint8 { return Fm(L.Z, 6.f) < 1.f ? P.Main : P.Trim; });
				S.Cap(K1, C + D * 4.f + V3(0, 0, 16.f), 0.45f, 0.45f, WebDense);
			}
			S.EllFn(C, V3(13.f, 13.f, 17.f), [&](const V3& L, float K) -> uint8
			{
				if (K < 0.84f) { return FMath::Abs(L.Z - C.Z + 7.f) < 0.6f && (FMath::Abs(L.X) > 3.f || FMath::Abs(L.Y) > 3.f) ? (uint8)WebDense : (uint8)0; }
				const float A = FMath::Atan2(L.Y, L.X), N = FMath::Sin(A * 4.f + FMath::Sin(L.Z * 0.35f) * 1.5f);
				if (L.Z < C.Z - 12.f && FMath::Sqrt(L.X * L.X + L.Y * L.Y) < 4.f) { return 0; }   // il buco da cui si scende
				if (N > 0.82f) { return P.Trim; }
				if (FMath::Sin(A * 7.f + 1.f) * FMath::Sin(L.Z * 0.6f) > 0.72f) { return bAlive ? P.Glow : P.Alt; }
				return N < -0.5f ? (uint8)WebDense : P.Main;
			});
			S.Eyeball(C + V3(11.f, -4.f, 5.f), 3.f, V3(0.9f, -0.3f, 0.2f).GetSafeNormal(), P.Glow); S.Eyeball(C + V3(11.f, 4.f, 5.f), 3.f, V3(0.9f, 0.3f, 0.2f).GetSafeNormal(), P.Glow);
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.047f; const V3 T = C + V3(FMath::Cos(A) * 8.f, FMath::Sin(A) * 8.f, -13.f); const float Lk = 5.f + (k * 5) % 9; S.Cap(T, T - V3(0, 0, Lk), 0.45f, 0.45f, WebDense); S.EllFn(T - V3(0, 0, Lk + 2.f), V3(1.7f, 1.7f, 2.6f), [&](const V3& L, float K) -> uint8 { return K > 0.7f && Fm(L.Z, 2.f) < 1.f ? (uint8)WebDense : P.Glow; }); }
			S.Cap(V3(0, 0, 25.f), V3(0, 0, 0.f), 0.8f, 0.8f, WebDense);   // il filo per salire
			S.Turned(0, 0, 7.f, -2.f, 0.f, [&](const V3&, float D, float) -> uint8 { return D > 5.6f ? P.Main : (uint8)ToxicGoo; });
		}

		void Termitary(FSculptor& S, const FPalette& P, float Q, bool bAlive)
		{
			// IL TERMITAIO: camini di terra impastata, bucati, uniti da passerelle; dentro sono vuoti
			FRng Rn(S.Seed ^ 0x7E41u);
			V3 Top[6];
			for (int32 k = 0; k < 6; ++k)
			{
				const float A = k * 1.2566f + Rn.R(-0.2f, 0.2f), D = k == 5 ? 0.f : Q - 8.f, H = k == 5 ? 66.f : Rn.R(28.f, 50.f), R = k == 5 ? 9.f : Rn.R(5.5f, 7.f), X = FMath::Cos(A) * D, Y = FMath::Sin(A) * D, Ph = Rn.R(0.f, 6.f);
				Top[k] = V3(X, Y, H);
				S.Turned(X, Y, R + 1.6f, 0.f, H, [&](const V3& L, float Dd, float An) -> uint8
				{
					const float T = L.Z / H, Rr = R * (1.f - 0.62f * FMath::Pow(T, 1.3f)) * (1.f + 0.13f * FMath::Sin(An * 5.f + L.Z * 0.22f + Ph)) + (Fm(L.Z + Ph, 9.f) < 2.f ? 0.9f : 0.f);
					if (Dd > Rr || Dd < Rr - 1.9f) { return Dd < Rr && Fm(L.Z, 11.f) < 1.f && L.Z > 2.f && FMath::Abs(An) > 0.9f ? P.Floor2 : (uint8)0; }
					if (L.Z < 7.f && FMath::Cos(An - Ph) > 0.6f) { return 0; }
					const float Ho = FMath::Sin(An * 3.f + FMath::Floor(L.Z / 8.f) * 1.7f + Ph) * FMath::Sin(Fm(L.Z, 8.f) / 8.f * PI);
					if (Ho > 0.8f && L.Z > 9.f) { return bAlive && Ho > 0.93f ? P.Glow : (uint8)0; }
					return Ho > 0.62f && L.Z > 9.f ? P.Main : (Fm(L.Z + Ph, 9.f) < 2.f ? P.Alt : (FMath::Sin(An * 9.f + L.Z) > 0.5f ? P.Floor2 : P.Floor));
				});
				for (int32 h = 0; h < 3; ++h) { const float B = h * 2.094f + Ph; S.Cap(V3(X, Y, H - 2.f), V3(X + FMath::Cos(B) * 3.f, Y + FMath::Sin(B) * 3.f, H + 6.f), 1.2f, 0.4f, P.Trim); }
			}
			for (int32 k = 0; k < 5; ++k)
			{
				const V3 A(Top[k].X, Top[k].Y, FMath::Min(Top[k].Z, 34.f) * 0.7f), B = k & 1 ? V3(0, 0, A.Z + 6.f) : V3(Top[(k + 1) % 5].X, Top[(k + 1) % 5].Y, FMath::Min(Top[(k + 1) % 5].Z, 34.f) * 0.7f);
				S.Curve(A, (A + B) * 0.5f - V3(0, 0, 4.f), B, 1.5f, 1.5f, 12, [&](int32 i, float) { return i % 3 ? P.Alt : P.Main; });
			}
		}
	}

	void StampHome(FSculptor& S, const FPalette& P, float Q, uint8 Style, int32 K, bool bAlive)
	{
		if (Style == 0) { switch (K) { case 0: Capsules(S, P, Q, bAlive); break; case 1: ChargeRack(S, P, Q, bAlive); break; case 2: DollHouse(S, P, Q, bAlive); break; default: BodyShop(S, P, Q, bAlive); break; } }
		else if (Style == 1) { switch (K) { case 0: AngelNests(S, P, Q, bAlive); break; case 1: Cloister(S, P, Q, bAlive); break; case 2: OrganHouse(S, P, Q, bAlive); break; default: ArkHouse(S, P, Q, bAlive); break; } }
		else { switch (K) { case 0: FunnelDen(S, P, Q, bAlive); break; case 1: ShellHouse(S, P, Q, bAlive); break; case 2: LegSac(S, P, Q, bAlive); break; default: Termitary(S, P, Q, bAlive); break; } }
	}
}
