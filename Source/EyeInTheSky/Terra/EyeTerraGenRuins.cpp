// EYE IN THE SKY - (Claude di Manu) LE ROVINE ANTICHE: quello che resta di una civilta' scomparsa. Costruzioni immense di cemento e
// ferro, senza insegne e senza nomi: nessuno ricorda piu' a che cosa servivano (Manu: "i residui di una civilta' scomparsa").
//   nel paese vuoto e in mezzo alla citta' infinita, larghe fino a 120 metri (StampMega):
//      10 la diga spezzata   11 la cupola sepolta   12 il viadotto caduto   13 le torri di raffreddamento   14 la cittadella   15 il gigante caduto
//   sul lotto di una citta', le stesse in piccolo (StampOld): torre, cittadella, viadotto, cupola
// Tutto poggia a terra: quello che manca e' tagliato dall'alto (una quota per ogni punto), cosi' niente resta appeso per aria.
#include "Terra/EyeTerraSculpt.h"

namespace EyeTerra
{
	namespace
	{
		FORCEINLINE float FmR(float A, float B) { const float M = FMath::Fmod(A, B); return M < 0.f ? M + B : M; }
		FORCEINLINE float LenR(float A, float B) { return FMath::Sqrt(A * A + B * B); }
		/** 0 lontano, 1 in mezzo: il taglio di un crollo attorno alla direzione Ab, largo W radianti. */
		FORCEINLINE float Gap(float A, float Ab, float W) { const float D = FMath::Abs(FMath::Atan2(FMath::Sin(A - Ab), FMath::Cos(A - Ab))); return 1.f - SmoothV(W * 0.45f, W, D); }

		/** Il cemento vecchio di secoli. */
		struct FOld
		{
			FSculptor& S;
			float P0, P1;
			explicit FOld(FSculptor& In) : S(In), P0(Hash01(In.Seed * 7u + 1u) * 40.f), P1(Hash01(In.Seed * 11u + 3u) * 40.f) {}
			/** -1..1, a chiazze di qualche metro */
			float Blot(const V3& L) const { return (FMath::Sin(L.X * 0.17f + P0) * FMath::Sin(L.Y * 0.15f + P1) + FMath::Sin(L.Z * 0.21f + L.X * 0.07f + P1) * FMath::Sin(L.Y * 0.19f - L.Z * 0.05f + P0)) * 0.62f; }
			float Grain(const V3& L, uint32 K) const { return Hash01(Hash((int32)FMath::Floor(L.X) + 300, (int32)FMath::Floor(L.Y) * 7 + (int32)FMath::Floor(L.Z) * 131, S.Seed ^ K)); }
			/** I denti del taglio (voxel): grossi pezzi e schegge */
			float Jag(float U, float V) const { return 5.5f * FMath::Sin(U * 0.31f + P0) * FMath::Sin(V * 0.27f + P1) + 2.6f * FMath::Sin(U * 0.93f + P1) + 2.f * FMath::Sin(V * 1.1f + P0); }
			/** Il blocco in L; Left = quanto manca al taglio sopra (sotto 0 non c'e' piu' niente) */
			uint8 Skin(const V3& L, float Left = 99.f) const
			{
				if (Left < 0.f) { return 0; }
				const float R = Grain(L, 0x01Du), B = Blot(L);
				if (Left < 1.6f) { return R < 0.22f ? Rebar : (R < 0.6f ? Rubble : ConcreteDark); }
				if (L.Z < 5.f + 7.f * B && R < 0.75f) { return Moss; }                              // l'umido che sale da terra
				if (B > 0.52f) { return R < 0.8f ? Moss : ConcreteDark; }
				if (B < -0.56f) { return R < 0.5f ? Rubble : ConcreteDark; }                        // l'intonaco e' venuto via
				if (FmR(L.Z, 11.f) < 1.f) { return ConcreteDark; }                                  // le riprese del getto
				const float Drip = Hash01(Hash((int32)FMath::Floor(L.X * 0.5f) + 90, (int32)FMath::Floor(L.Y * 0.5f), S.Seed));
				if (Drip < 0.16f && FmR(L.Z + Drip * 200.f, 44.f) < 26.f) { return Drip < 0.05f ? RustMetal : ConcreteDark; }   // le colate
				return R < 0.03f ? Rubble : Concrete;
			}
			uint8 Iron(const V3& L) const { const float B = Blot(L); return B > 0.45f ? Moss : (Grain(L, 0x1E0u) < 0.16f ? Steel : RustMetal); }
		};

		/** Le lastre cadute, mezze affondate: piani storti che scendono fin sottoterra. */
		void Slabs(FSculptor& S, const FOld& O, FRng& Rn, float R0, float R1, int32 N, float Big)
		{
			for (int32 k = 0; k < N; ++k)
			{
				const float A = Rn.R(0.f, 2.f * PI), D = Rn.R(R0, R1), Hx = Rn.R(0.4f, 1.f) * Big, Hy = Rn.R(0.3f, 0.8f) * Big, Tx = Rn.R(-0.55f, 0.55f), Ty = Rn.R(-0.45f, 0.45f), Hh = Rn.R(1.f, 0.35f * Big);
				const V3 C(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
				S.Vol(C + V3(-Hx, -Hy, -6.f), C + V3(Hx, Hy, Hh + (FMath::Abs(Tx) * Hx + FMath::Abs(Ty) * Hy)), [&](const V3& L) -> uint8
				{
					const V3 P = L - C; if (FMath::Abs(P.X) > Hx || FMath::Abs(P.Y) > Hy) { return 0; }
					const float Top = Hh + P.X * Tx + P.Y * Ty; return P.Z < Top ? O.Skin(L, FMath::Min3(Top - P.Z + 1.f, Hx - FMath::Abs(P.X) + 0.7f, 9.f)) : (uint8)0;
				});
			}
		}

		// ---------------------------------------------------------------- la torre di raffreddamento: un guscio vuoto, aperto sopra
		void Tower(FSculptor& S, const FOld& O, float Cx, float Cy, float R, float H, float Ab, float Amt)
		{
			const float Th = 1.7f + R * 0.03f, Leg = H * 0.11f; const int32 NLeg = FMath::Max(8, FMath::RoundToInt(R * 0.42f));
			S.Turned(Cx, Cy, R + 3.f, -8.f, H + 1.f, [&](const V3& L, float D, float A) -> uint8
			{
				if (L.Z < 0.f) { return D < R + 2.f ? (uint8)(D > R - 4.f ? ConcreteDark : (L.Z > -2.f && O.Blot(L) > 0.f ? Moss : Dirt)) : (uint8)0; }
				const float T = L.Z / H, Rr = R * (0.61f + 0.39f * FMath::Square((T - 0.74f) / 0.74f));
				if (D < Rr - Th)
				{
					// dentro: le vecchie vasche in cerchio, piene di macerie
					const float Pool = FMath::Abs(D - Rr * 0.5f); if (Pool < 1.2f && L.Z < 4.f + O.Blot(L) * 3.f) { return O.Skin(L); }
					return L.Z < 1.6f + 2.4f * O.Blot(L) ? (uint8)Rubble : FSculptor::Dig;
				}
				if (D > Rr + (T > 0.985f || (L.Z > Leg && L.Z < Leg + 3.f) ? 1.6f : 0.f)) { return 0; }
				const float Top = H * (1.f - Amt * Gap(A, Ab, 1.5f)) + (Amt > 0.f ? O.Jag(A * R, A * R * 0.7f + 9.f) - 3.f : 0.f);
				if (L.Z > Top) { return 0; }
				if (L.Z < Leg)
				{
					// le gambe a X: da lontano sembra che non pesi niente
					const float U = A * NLeg / (2.f * PI), Z = L.Z / Leg; const float X0 = FmR(U + Z * 0.5f, 1.f), X1 = FmR(U - Z * 0.5f, 1.f), W = 1.5f * NLeg / (2.f * PI * R);
					return FMath::Min(FMath::Min(X0, 1.f - X0), FMath::Min(X1, 1.f - X1)) < W ? O.Skin(L) : FSculptor::Dig;
				}
				// due squarci, dove il cemento e' caduto e si vede il cielo
				const float Hole = FMath::Sin(A * 2.f + O.P0) * FMath::Sin(L.Z * 0.075f + O.P1) + 0.12f * FMath::Sin(L.Z * 0.6f + A * 9.f);
				if (Hole > 0.93f && L.Z > Leg + 6.f && L.Z < Top - 10.f) { return 0; }
				return Hole > 0.89f && L.Z > Leg + 6.f && L.Z < Top - 10.f ? (uint8)Rebar : O.Skin(L, Top - L.Z);
			});
		}

		// ---------------------------------------------------------------- la cupola sepolta
		void Dome(FSculptor& S, const FOld& O, float R, float H, float Ab, float Amt)
		{
			const float Th = 1.6f + R * 0.045f, DoorW = FMath::Max(3.f, R * 0.13f), DoorH = FMath::Max(8.f, R * 0.3f), Pit = R * 0.42f, Deep = FMath::Min(14.f, R * 0.2f);
			auto Cut = [&](float D, float A) { return H * (1.f - Amt * Gap(A, Ab, 1.35f) * SmoothV(R * 0.05f, R * 0.5f, D)) + (Gap(A, Ab, 1.6f) > 0.02f ? O.Jag(D * FMath::Cos(A), D * FMath::Sin(A)) - 4.f : 40.f); };
			S.Turned(0, 0, R + 3.f, -Deep - 3.f, H + 2.f, [&](const V3& L, float D, float A) -> uint8
			{
				if (L.Z < 0.f)
				{
					// la gradinata che scende al centro
					const float Fl = D < Pit ? -FMath::Min(Deep, FMath::Floor((Pit - D) / 2.f) + 1.f) : 0.f;
					return L.Z > Fl ? FSculptor::Dig : (D < R + 1.f ? O.Skin(V3(L.X, L.Y, L.Z + 30.f), Fl - L.Z < 1.f ? 1.f + 2.f * O.Grain(L, 5u) : 9.f) : (uint8)0);
				}
				const float Rr = FMath::Sqrt(D * D + FMath::Square(L.Z * R / H)), Rib = FMath::Abs(FMath::Sin(A * 9.f)) < 0.1f || FMath::Abs(L.Z - H * 0.42f) < 1.6f ? 2.2f : 0.f;
				if (Rr > R + Rib) { return 0; }
				const float Top = Cut(D, A); const bool bDoor = L.X > 0.f && FMath::Abs(L.Y) < DoorW && L.Z < DoorH - FMath::Square(L.Y / DoorW) * DoorW * 0.8f;
				if (Rr > R - Th) { if (bDoor) { return FSculptor::Dig; } return D < R * 0.13f ? (uint8)0 : (L.Z > Top ? (uint8)0 : O.Skin(L, FMath::Min(Top - L.Z, D - R * 0.13f + 1.f))); }
				// i pilastri della sala: interi dove la volta c'e' ancora, mozzi dove e' caduta
				const float N = 12.f, U = FmR(A * N / (2.f * PI) + 0.5f, 1.f) - 0.5f, Rc = R * 0.62f, Pd = LenR(U * 2.f * PI * Rc / N, D - Rc), Pr = FMath::Max(1.3f, R * 0.045f) * (L.Z < 3.f ? 1.5f : 1.f);
				if (Pd < Pr) { const float PTop = Gap(A, Ab, 1.5f) > 0.05f ? H * (0.12f + 0.4f * Hash01(Hash((int32)FMath::Floor(A * N / (2.f * PI) + 0.5f), 3, S.Seed))) : 999.f; return L.Z > PTop ? FSculptor::Dig : O.Skin(L, PTop - L.Z); }
				const float Pile = Gap(A, Ab, 1.3f) * R * 0.14f * (0.6f + 0.5f * O.Blot(L)) * SmoothV(Pit, Pit + 8.f, D); return L.Z < Pile ? (O.Grain(L, 9u) < 0.15f ? (uint8)Rebar : (uint8)Rubble) : FSculptor::Dig;
			});
			// l'androne: due mura e un architrave, consumati
			const float X0 = R * 0.93f, X1 = R + R * 0.26f;
			S.BoxFn(V3(X0, -DoorW - 4.f, -4.f), V3(X1, DoorW + 4.f, DoorH + 5.f), [&](const V3& L) -> uint8
			{
				if (FMath::Abs(L.Y) < DoorW && L.Z > 0.f && L.Z < DoorH) { return FSculptor::Dig; }
				if (L.X < R && LenR(L.X, L.Z * R / H) < R - Th) { return 0; }
				const float Top = DoorH + 5.f - FMath::Max(0.f, (L.X - X0) / (X1 - X0) - 0.45f) * DoorH * (L.Y > 0.f ? 1.2f : 0.4f) + 0.25f * O.Jag(L.X, L.Y); return O.Skin(L, Top - L.Z);
			});
			if (R > 40.f)
			{
				// il portone tondo, tolto dai cardini e lasciato li' davanti
				const V3 C(R * 1.38f, -DoorW * 1.5f, 0.f); const float Rd = DoorW * 1.25f;
				S.Turned(C.X, C.Y, Rd, -3.f, Rd * 0.8f, [&](const V3& L, float D, float A) -> uint8
				{
					const float Top = 3.4f + (L.X - C.X) * 0.42f + (D > Rd - 2.f ? 1.f : (D < Rd * 0.3f ? 1.8f : 0.f)); return L.Z < Top ? (D > Rd * 0.3f && D < Rd - 2.f && FMath::Abs(FMath::Sin(A * 4.f)) < 0.2f && L.Z > Top - 1.f ? (uint8)Steel : O.Iron(L)) : (uint8)0;
				});
			}
		}

		// ---------------------------------------------------------------- il viadotto: una campata manca, quella dopo e' crollata da un lato
		void Viaduct(FSculptor& S, const FOld& O, float Len, float H, float W, float P)
		{
			const float X0 = -Len * 0.5f; const int32 N = FMath::Max(1, FMath::RoundToInt(Len / P)); const int32 Lost = N / 2, Fell = N > 1 ? (Lost + 1) % N : -1; const float Hw = W * 0.5f, Pt = FMath::Max(1.6f, W * 0.1f);
			for (int32 i = 0; i <= N; ++i)
			{
				const float Px = X0 + i * P; 
				S.BoxFn(V3(Px - Pt * 1.8f, -Hw, -10.f), V3(Px + Pt * 1.8f, Hw, H), [&](const V3& L) -> uint8
				{
					const float Ax = FMath::Abs(L.X - Px), Ay = FMath::Abs(L.Y), Up = FMath::Max(0.f, (L.Z - H + W * 0.42f) / (W * 0.42f)), Half = Hw * FMath::Max(L.Z < 5.f ? 0.56f : 0.4f, 0.4f + 0.6f * Up * Up);
					if (Ay > Half || Ax > (L.Z < 5.f ? Pt * 1.8f : Pt)) { return 0; }
					if (L.Z > 8.f && Up <= 0.f && Ay < Hw * 0.13f) { return 0; }                    // la fessura in mezzo al pilone
					return O.Skin(L);
				});
			}
			S.BoxFn(V3(X0 - P * 0.35f, -Hw, -4.f), V3(X0 + N * P + P * 0.35f, Hw, H + 8.f), [&](const V3& L) -> uint8
			{
				const float U = (L.X - X0) / P; const int32 i = FMath::FloorToInt(U); const float T = U - i, Ay = FMath::Abs(L.Y); float Base = H, Left = 99.f;
				if (i < 0 || i >= N) { Left = P * 0.3f - (i < 0 ? -U : U - N) * P + 0.35f * O.Jag(L.Y, L.Z * 0.3f); }
				else if (i == Lost) { Left = P * 0.2f - FMath::Min(T, 1.f - T) * P + 0.4f * O.Jag(L.Y * 1.3f, 4.f); }
				else if (i == Fell) { Base = FMath::Lerp(1.f, H, FMath::Clamp((T - 0.06f) / 0.86f, 0.f, 1.f)); Left = T * P + 0.3f * O.Jag(L.Y, 2.f); }
				if (Left < 0.f) { return 0; }
				const float Z = L.Z - Base; if (Z < -1.f || Z > 6.5f) { return 0; }
				if (Z < 3.f && (Z > 0.f || Ay < Hw * 0.55f)) { return Z > 2.f ? (O.Blot(L) > 0.2f ? (uint8)Moss : (FMath::Abs(Ay - Hw * 0.5f) < 0.6f && FmR(L.X, 8.f) < 4.f ? (uint8)Concrete : (uint8)Asphalt)) : O.Skin(V3(L.X, L.Y, L.Z + 20.f), Left); }
				if (Z >= 3.f && Ay > Hw - 1.4f && Z < 6.f) { return O.Blot(L) < -0.35f ? (uint8)0 : O.Skin(V3(L.X, L.Y, L.Z + 20.f), Left); }   // il parapetto
				return 0;
			});
			// i carri lasciati li' il giorno che tutto si e' fermato, e i rampicanti che pendono dal bordo
			for (int32 k = 0; k < N * 4; ++k)
			{
				const uint32 Hh = Hash(k, 41, S.Seed); const float U = Hash01(Hh) * N; const int32 i = (int32)U; const float T = U - i; if (i == Lost || i == Fell || T < 0.12f || T > 0.88f) { continue; }
				const V3 C(X0 + U * P, (Hash01(Hh * 3u) - 0.5f) * W * 0.6f, H + 3.f); const float Lx = Hash01(Hh * 5u) < 0.3f ? 7.f : 4.f;
				S.BoxFn(C - V3(Lx, 2.f, 0.f), C + V3(Lx, 2.f, 3.6f), [&](const V3& L) -> uint8 { const V3 D = L - C; if (D.Z < 1.f) { return FMath::Abs(FMath::Abs(D.X) - Lx * 0.66f) < 1.f ? (uint8)Pupil : (uint8)0; } if (D.Z > 2.4f && FMath::Abs(D.X) > Lx * 0.6f) { return 0; } return O.Iron(L); });
			}
			S.BoxFn(V3(X0, -Hw - 1.f, H - 18.f), V3(X0 + N * P, Hw + 1.f, H + 1.f), [&](const V3& L) -> uint8
			{
				const int32 i = FMath::FloorToInt((L.X - X0) / P); if (i == Lost || i == Fell || FMath::Abs(L.Y) < Hw) { return 0; }
				const uint32 Hh = Hash((int32)FMath::Floor(L.X), L.Y > 0.f, S.Seed ^ 0x7Eu); return Hash01(Hh) < 0.3f && L.Z > H + 1.f - 3.f - 15.f * Hash01(Hh * 3u) ? (uint8)LeafDark : (uint8)0;
			});
		}

		// ---------------------------------------------------------------- la cittadella: gradoni di cemento, costole alte come palazzi, una navata
		void Citadel(FSculptor& S, const FOld& O, float Hx, float Hy, float H, float Ab, float Amt)
		{
			const float Ca = FMath::Cos(Ab), Sa = FMath::Sin(Ab), Nave = Hy * 0.26f, NaveH = H * 0.58f, Fl = 9.f, Fin = FMath::Max(8.f, Hx * 0.16f);
			S.Vol(V3(-Hx, -Hy, -8.f), V3(Hx, Hy, H), [&](const V3& L) -> uint8
			{
				if (L.Z < 0.f) { return FMath::Abs(L.X) < Hx && FMath::Abs(L.Y) < Hy ? (uint8)ConcreteDark : (uint8)0; }
				const int32 Ti = FMath::Clamp((int32)(L.Z / (H * 0.25f)), 0, 3); const float K = 1.f - 0.17f * Ti, Fx = Hx * K - FMath::Abs(L.X), Fy = Hy * K - FMath::Abs(L.Y), M = FMath::Min(Fx, Fy); if (M < 0.f) { return 0; }
				const float Side = (L.X / Hx * Ca + L.Y / Hy * Sa), Top = H - FMath::Max(0.f, Side - 0.12f) * H * Amt * 1.25f + (Side > 0.08f ? O.Jag(L.X, L.Y) : 20.f);
				if (L.Z > Top) { return L.Z < 2.f ? FSculptor::Dig : (uint8)0; }
				// la navata: da parte a parte, coi pilastri; la luce entra dal fronte e dalle crepe
				const float Ay = FMath::Abs(L.Y);
				if (Ay < Nave && L.Z < NaveH && L.X > -Hx * 0.7f)
				{
					const bool bFront = Fx < 5.f; if (bFront && (Ay > Nave * 0.62f || L.Z > NaveH * 0.8f)) { return O.Skin(L, Top - L.Z); }
					const float Pil = FMath::Abs(FmR(L.X + 200.f, 15.f) - 7.5f); if (FMath::Abs(Ay - Nave * 0.72f) < 1.8f && Pil < 1.8f) { return O.Skin(L, Top - L.Z); }
					const float Pile = 2.5f + 5.f * O.Blot(L); return L.Z < Pile && !bFront && Ay > 2.f ? (uint8)Rubble : (L.Z < 1.f ? (uint8)(FmR(L.X, 8.f) < 1.f ? ConcreteDark : Tile) : FSculptor::Dig);
				}
				// la pelle: costole che sporgono e, in mezzo, feritoie nere
				if (M < 3.f)
				{
					const float Al = Fx < Fy ? L.Y : L.X, U = FmR(Al + 300.f, Fin); const float ZT = FmR(L.Z, H * 0.25f);
					if (ZT > H * 0.25f - 3.f || U < Fin * 0.36f) { return O.Skin(L, Top - L.Z); }
					if (M < 1.6f) { return 0; }
					return U > Fin * 0.5f && U < Fin * 0.86f && FmR(L.Z, Fl) > 3.f && FmR(L.Z, Fl) < 7.f && L.Z > 6.f ? (O.Grain(L, 7u) < 0.3f ? (uint8)GlassDark : (uint8)0) : O.Skin(L, Top - L.Z);
				}
				// dentro: i piani, i muri, le stanze vuote. Dove l'angolo e' crollato si vedono tutti, uno sull'altro
				if (FmR(L.Z, Fl) < 1.4f || L.Z > H * 0.25f * (Ti + 1) - 2.f) { return O.Skin(V3(L.X, L.Y, L.Z + 14.f), Top - L.Z); }
				if ((Ay < Nave + 2.f && L.Z < NaveH + 2.f && L.X > -Hx * 0.7f - 2.f)) { return O.Skin(L, Top - L.Z); }
				const float Rx = FmR(L.X + 300.f, 19.f), Ry = FmR(L.Y + 300.f, 19.f); const bool bGap = FMath::Abs(Rx - 9.f) < 2.f || FMath::Abs(Ry - 9.f) < 2.f;
				return (Rx < 1.3f || Ry < 1.3f) && !(bGap && FmR(L.Z, Fl) < 6.6f) ? O.Skin(V3(L.X, L.Y, L.Z + 14.f), Top - L.Z) : FSculptor::Dig;
			});
			// la scalinata
			const float St = FMath::Min(16.f, Hx * 0.3f);
			S.BoxFn(V3(Hx, -Nave * 1.3f, -8.f), V3(Hx + St, Nave * 1.3f, 1.f), [&](const V3& L) -> uint8 { return L.Z < 0.6f - FMath::Floor((L.X - Hx) / 3.f) * 0.7f ? O.Skin(V3(L.X, L.Y, L.Z + 20.f)) : (uint8)0; });
		}

		// ---------------------------------------------------------------- la diga: un muro ad arco lungo 110 metri, sfondato
		void Dam(FSculptor& S, const FOld& O, float Hy, float H)
		{
			const float G0 = -Hy * 0.24f;
			S.Vol(V3(-44.f, -Hy, -12.f), V3(46.f, Hy, H + 5.f), [&](const V3& L) -> uint8
			{
				if (FMath::Abs(L.Y) > Hy) { return 0; }
				const float Xc = 22.f - L.Y * L.Y / (Hy * 2.6f), X = L.X - Xc, T = FMath::Clamp(L.Z / H, 0.f, 1.f), Fr = FMath::Lerp(17.f, 5.f, FMath::Sqrt(T)), Bk = -6.f;
				const float Bu = FmR(L.Y + 300.f, 23.f), Butt = Bu < 5.f && L.Z < H * 0.86f ? 7.f * (1.f - T) + 2.f : 0.f;
				const float Open = FMath::Abs(L.Y - G0 - 3.f * FMath::Sin(L.Z * 0.12f)), Top = FMath::Min(H + (X < Bk + 1.6f || X > Fr - 1.6f ? 4.f : 0.f), (Open - 10.f) * 2.9f + O.Jag(L.Y, L.X) + 3.f) - FMath::Max(0.f, FMath::Abs(L.Y) - Hy * 0.8f) * 1.7f;
				if (X < Bk || X > Fr + Butt || L.Z > Top) { return 0; }
				if (L.Z < 0.f) { return ConcreteDark; }
				// le bocche in basso (ci passa un carro) e la galleria dentro il muro, con le finestre
				const float Ao = FMath::Abs(FmR(L.Y + 300.f, 23.f) - 14.f);
				if (Ao < 5.f && L.Z < 11.f - FMath::Square(Ao) * 0.16f) { return FSculptor::Dig; }
				if (Ao < 6.4f && L.Z < 13.f && X > Fr - 1.5f) { return O.Iron(L); }
				if (X > 0.f && X < 5.f && L.Z > H * 0.5f && L.Z < H * 0.5f + 7.f) { return FSculptor::Dig; }
				if (X >= 5.f && Ao < 2.2f && L.Z > H * 0.5f + 1.5f && L.Z < H * 0.5f + 5.5f) { return 0; }
				return O.Skin(L, Top - L.Z);
			});
		}

		// ---------------------------------------------------------------- il gigante caduto: restano le gambe sul piedistallo
		void Giant(FSculptor& S, const FOld& O, FRng& Rn)
		{
			auto Rock = [&](const V3& L, float Left) -> uint8 { if (Left < 0.f) { return 0; } const float B = O.Blot(L), R = O.Grain(L, 0x61u); return Left < 1.5f && R < 0.5f ? (uint8)Rubble : (L.Z < 4.f + 6.f * B || B > 0.5f ? (uint8)Moss : (B < -0.45f ? (uint8)ConcreteDark : (R < 0.12f ? (uint8)Concrete : (uint8)MarbleOld))); };
			for (int32 k = 0; k < 3; ++k) { const float Hh = 34.f - k * 5.f; S.BoxFn(V3(-Hh, -Hh, k ? k * 7.f : -10.f), V3(Hh, Hh, k * 7.f + 7.f), [&](const V3& L) -> uint8 { const float C = FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)); return C > Hh - 1.6f && L.Z < k * 7.f + 5.f && L.Z > k * 7.f + 1.5f && FmR(L.X + L.Y + 300.f, 9.f) < 1.4f ? (uint8)0 : O.Skin(L, (L.X + L.Y > Hh * 1.55f ? -1.f : 9.f) + 0.25f * O.Jag(L.X, L.Y)); }); }
			for (const float s : { -1.f, 1.f })
			{
				const float Cut = s > 0 ? 92.f : 66.f; const V3 Foot(3.f, s * 11.f, 21.f), Knee(5.f, s * 11.f, 55.f), Hip(0.f, s * 9.f, 98.f);
				S.EllFn(Foot + V3(5.f, 0, 2.f), V3(14.f, 7.5f, 7.f), [&](const V3& L, float) -> uint8 { return L.Z < 21.f ? (uint8)0 : Rock(L, 9.f); });
				auto Leg = [&](const V3& L, float) -> uint8 { const float Top = Cut + O.Jag(L.X * 1.6f, L.Y * 1.6f); return FMath::Abs(FMath::Sin((L.Y - s * 11.f) * 0.8f + L.Z * 0.03f)) < 0.12f && L.X < 0.f ? (L.Z < Top ? (uint8)ConcreteDark : (uint8)0) : Rock(L, Top - L.Z); };
				S.CapFn(Foot + V3(-2.f, 0, 0), Knee, 8.f, 8.5f, Leg); S.CapFn(Knee, Hip, 8.5f, 10.f, Leg);
			}
			// il busto, le spalle, un braccio che esce ancora dal terreno, la testa affondata fino alla guancia
			const V3 B0(-46.f, -16.f, 5.f), B1(-88.f, -34.f, 6.f);
			S.CapFn(B0, B1, 15.f, 20.f, [&](const V3& L, float T) -> uint8 { return Rock(L, T < 0.06f ? 1.f : 9.f); });
			S.CapFn(B1 + V3(-4.f, 20.f, 0.f), B1 + V3(-16.f, 34.f, 27.f), 8.f, 6.5f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); }); S.CapFn(B1 + V3(-16.f, 34.f, 27.f), B1 + V3(0.f, 44.f, 52.f), 6.5f, 5.f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); });
			const V3 Hd = B1 + V3(2.f, 46.f, 57.f); S.EllFn(Hd, V3(5.5f, 6.5f, 6.f), [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); });
			for (int32 k = 0; k < 4; ++k) { const V3 F = Hd + V3(2.f, -4.5f + k * 3.f, 4.f), F1 = F + V3(4.f, 0.f, 6.f - FMath::Abs(k - 1.5f)); S.CapFn(F, F1, 1.6f, 1.4f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); }); if (k != 2) { S.CapFn(F1, F1 + V3(5.f, 0.f, 1.f), 1.4f, 1.1f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); }); } }
			const V3 C(58.f, 50.f, 9.f);
			S.EllFn(C, V3(17.f, 15.f, 20.f), [&](const V3& L, float K) -> uint8
			{
				const V3 D = L - C; if (D.X > 6.f) { const float Ey = FMath::Abs(FMath::Abs(D.Y) - 6.f); if (LenR(Ey, D.Z - 5.f) < 3.4f && K > 0.72f) { return 0; } if (FMath::Abs(D.Y) < 6.f && FMath::Abs(D.Z + 9.f) < 1.f && K > 0.8f) { return ConcreteDark; } }
				return D.Y < -9.f && D.Z > 9.f && O.Jag(L.X, L.Z) > -4.f ? (uint8)0 : Rock(L, 9.f);
			});
			S.CapFn(C + V3(15.f, 0, 7.f), C + V3(20.f, 0, -3.f), 1.8f, 3.f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); });
			for (const float s : { -1.f, 1.f }) { S.CapFn(C + V3(14.f, s * 2.5f, 9.5f), C + V3(12.f, s * 10.f, 9.f), 2.f, 1.6f, [&](const V3& L, float) -> uint8 { return Rock(L, 9.f); }); }
		}
	}

	void StampOld(FSculptor& S, float Q, int32 K)
	{
		const FOld O(S); FRng Rn(S.Seed * 13u + 5u); const float Ab = Rn.R(0.f, 2.f * PI);
		S.Vol(V3(-Q, -Q, -10.f), V3(Q, Q, 26.f), [&](const V3& L) -> uint8 { if (FMath::Abs(L.X) > Q || FMath::Abs(L.Y) > Q) { return 0; } if (L.Z > 0.f) { return FSculptor::Dig; } const float B = O.Blot(L); return L.Z > -1.f && B > 0.2f ? Moss : (B < -0.4f ? Rubble : ConcreteDark); });
		switch (K)
		{
		case 0: Tower(S, O, 0, 0, Q - 3.f, 92.f, Ab, 0.5f); break;
		case 1: Citadel(S, O, Q - 2.f, Q - 2.f, 86.f, Ab, 0.75f); break;
		case 2: Viaduct(S, O, Q * 1.55f, 44.f, 24.f, Q * 0.775f); break;
		default: Dome(S, O, Q - 6.f, Q * 0.95f, Ab, 0.85f); break;
		}
	}

	void StampMega(FSculptor& S, int32 Kind)
	{
		const FOld O(S); FRng Rn(S.Seed * 13u + 5u); const float Ab = Rn.R(0.6f, 2.f * PI - 0.6f);
		switch (Kind)
		{
		case 10: Dam(S, O, 112.f, 92.f); Slabs(S, O, Rn, 20.f, 62.f, 14, 11.f); break;
		case 11: Dome(S, O, 82.f, 66.f, Ab, 0.9f); Slabs(S, O, Rn, 96.f, 114.f, 10, 9.f); break;
		case 12: Viaduct(S, O, 228.f, 62.f, 30.f, 38.f); Slabs(S, O, Rn, 8.f, 46.f, 11, 10.f); break;
		case 13: Tower(S, O, -12.f, -56.f, 46.f, 118.f, Ab, 0.f); Tower(S, O, 10.f, 54.f, 46.f, 118.f, Ab + 1.f, 0.72f); Slabs(S, O, Rn, 100.f, 114.f, 9, 9.f); break;
		case 14: Citadel(S, O, 88.f, 72.f, 112.f, Rn.R(1.3f, 5.f), 0.85f); Slabs(S, O, Rn, 104.f, 116.f, 12, 10.f); break;
		default: Giant(S, O, Rn); Slabs(S, O, Rn, 50.f, 100.f, 12, 8.f); break;
		}
	}

	void MegaShape(int32 Kind, uint32 InSeed, TArray<FMegaPart>& Out)
	{
		FRng Turn(InSeed); const int32 T = Turn.I(0, 3);
		auto Add = [&](float X, float Y, float Wx, float Wy, float H, bool bRound = false) { FVector2f C(X, Y); if (T == 1) { C = FVector2f(-Y, X); } else if (T == 2) { C = FVector2f(-X, -Y); } else if (T == 3) { C = FVector2f(Y, -X); } Out.Add({ C, (T & 1) ? FVector2f(Wy, Wx) : FVector2f(Wx, Wy), H, bRound }); };
		switch (Kind)
		{
		case 10: Add(20.f, 40.f, 16.f, 96.f, 84.f); Add(0.f, -80.f, 16.f, 50.f, 76.f); break;
		case 11: Add(0, 0, 150.f, 150.f, 26.f, true); Add(0, 0, 110.f, 110.f, 46.f, true); break;
		case 12: for (int32 i = 0; i <= 6; ++i) { Add(-114.f + i * 38.f, 0.f, 6.f, 13.f, 62.f); } break;
		case 13: Add(-12.f, -56.f, 62.f, 62.f, 117.f, true); Add(10.f, 54.f, 62.f, 62.f, 40.f, true); break;
		case 14: Add(0, 0, 172.f, 140.f, 27.f); Add(0, 0, 144.f, 118.f, 55.f); Add(-14.f, 0, 90.f, 80.f, 100.f); break;
		default: Add(0, 0, 62.f, 62.f, 20.f); Add(2.f, 11.f, 17.f, 17.f, 90.f); Add(2.f, -11.f, 17.f, 17.f, 64.f); break;
		}
	}
}
