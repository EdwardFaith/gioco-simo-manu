// EYE IN THE SKY - (Claude delle costruzioni) CASE E PALAZZI DELLE TRE FAZIONI, la forma a blocchi (quella vera: si entra, si rompe, crolla).
//   SEGUACI  la citta' macchina: case come caldaie col camino, l'ingranaggio e la finestra rossa. Palazzo: la centrale con l'Occhio e la fornace accesa
//   FEDELI   la citta' sospesa: campane di marmo appese alle catene, su isole in aria; si sale con le scale di luce. Palazzo: l'angelo che regge l'aureola
//   FNORD    la citta' termitaio: coni di terra e resina coi buchi luminosi. Palazzo: il termitaio enorme con la porta a bocca dentata
// Le misure sono fisse (non dipendono dal lotto): sopra ci vanno i modelli scolpiti (Terra/EyeTownDress), che devono combaciare. La strada e' verso +X.
#include "Terra/EyeTerraSculpt.h"

/** La veste (Terra/EyeTownDress.cpp) si segna dove c'e' una casa. Si puo' chiamare da ogni thread. */
namespace EyeTown { void Mark(uint8 Style, int32 K, const FVector3f& O, int32 Turn); }

namespace EyeTerra
{
	namespace
	{
		FORCEINLINE float Fm(float A, float B) { const float M = FMath::Fmod(A, B); return M < 0.f ? M + B : M; }
		FORCEINLINE float Wrap(float A) { return FMath::Abs(FMath::Atan2(FMath::Sin(A), FMath::Cos(A))); }
		FORCEINLINE float Turn01(float A) { return Fm(A, 2.f * PI); }

		/** Una casa tonda: muro spesso Th, piani, una scala a chiocciola addossata al muro, la porta. */
		constexpr float StairArc = 3.7f;   // radianti per piano
		struct FDrum
		{
			float Cx = 0.f, Cy = 0.f, R = 10.f, Z0 = 0.f, Z1 = 20.f, Th = 2.f;
			TArray<float, TInlineAllocator<6>> Floors;      // la quota (il primo blocco) di ogni pavimento, dal basso
			float DoorA = 0.f, DoorHalf = 2.6f, DoorH = 7.5f;   // porta: dove guarda, mezza larghezza, altezza sopra il primo pavimento
			float DoorB = -1.f;   // la seconda porta, uguale (-1: non c'e')
			float StairA = 2.2f, StairW = 3.6f, Arc = StairArc;   // dove comincia la prima rampa, quanto e' larga, quanto gira
			uint8 Floor = Concrete, Step = Steel;
		};

		/** 1 = gradino, 2 = vuoto per la testa di chi sale, 0 = niente. */
		template <typename FR> int32 StairAt(const FDrum& Dr, const V3& L, float D, float A, FR&& Rad)
		{
			for (int32 f = 0; f + 1 < Dr.Floors.Num(); ++f)
			{
				const float Lo = Dr.Floors[f] + 1.f, Hi = Dr.Floors[f + 1] + 1.f;
				if (L.Z < Lo - 1.f || L.Z > Hi + 0.01f) { continue; }
				const float Rin = Rad(FMath::Min(Hi + 5.f, Dr.Z1 - 1.f), A) - Dr.Th;   // il punto piu' stretto della rampa, testa compresa
				if (D < Rin - Dr.StairW) { continue; }
				const float T = Turn01(A - Dr.StairA - f * Dr.Arc) / Dr.Arc;
				if (T > 1.f || L.Z < Lo - 0.01f || L.Z > Hi + 0.01f) { continue; }
				const float Top = Lo + FMath::CeilToFloat(T * (Hi - Lo));
				if (L.Z < Top) { return L.Z > Top - 2.f ? 1 : 0; }
				if (Hi - Top < 6.5f) { return 2; }
			}
			return 0;
		}

		template <typename FR, typename FM> void Drum(FSculptor& S, const FDrum& Dr, FR&& Rad, FM&& Mat)
		{
			S.Turned(Dr.Cx, Dr.Cy, Dr.R, Dr.Z0, Dr.Z1, [&](const V3& L, float D, float A) -> uint8
			{
				const float Rr = Rad(L.Z, A);
				if (D > Rr) { return 0; }
				const float Rin = Rr - Dr.Th, F0 = Dr.Floors.Num() ? Dr.Floors[0] : Dr.Z0;
				if (D > Rin)
				{
					const float Side = FMath::Min(Wrap(A - Dr.DoorA), Dr.DoorB >= 0.f ? Wrap(A - Dr.DoorB) : 9.f) * D, Up = L.Z - F0 - 1.f;
					if (Up > 0.f && Up < Dr.DoorH && Side < Dr.DoorHalf * (Up < Dr.DoorH - 2.f ? 1.f : FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Up - Dr.DoorH + 2.f) / 2.f))))) { return FSculptor::Dig; }
					return Mat(L, D, A);
				}
				const int32 St = StairAt(Dr, L, D, A, Rad);
				if (St == 1) { return Dr.Step; }
				for (const float F : Dr.Floors) { if (L.Z >= F && L.Z < F + 1.f) { return St == 2 ? FSculptor::Dig : Dr.Floor; } }
				return FSculptor::Dig;
			});
		}
		/** Una finestra tonda nel muro di una casa tonda (o un oblo'). */
		FORCEINLINE float Round2(float Side, float Up) { return FMath::Sqrt(Side * Side + Up * Up); }

		// ------------------------------------------------------------------ SEGUACI: LE CALDAIE
		uint8 Plate(const FPalette& P, const V3& L, float A, float R)
		{
			// lamiere imbullonate: una fascia ogni sei blocchi, le giunte in verticale
			if (Fm(L.Z, 6.f) < 1.f) { return P.Trim; }
			return Fm(A * R + (((int32)(L.Z / 6.f)) & 1) * 4.f, 8.f) < 0.9f ? P.Alt : (uint8)RustMetal;
		}
		void Chimney(FSculptor& S, const FPalette& P, float X, float Y, float R, float Z0, float Z1, bool bAlive)
		{
			S.Turned(X, Y, R + 1.6f, Z0, Z1, [&](const V3& L, float D, float) -> uint8
			{
				const float Up = Z1 - L.Z, Rr = R + (Up < 3.f ? 1.4f : (Fm(L.Z, 9.f) < 1.f ? 0.8f : 0.f));
				if (D > Rr) { return 0; }
				if (D < R - 1.6f) { return Up > 2.f && Up < 4.f && bAlive ? (uint8)Ember : (Up < 4.f ? FSculptor::Dig : (uint8)0); }
				return Up < 3.f || Rr > R ? P.Trim : (uint8)FactoryBrick;
			});
		}
		void Gear(FSculptor& S, const FPalette& P, const V3& C, float R, const V3& N, float Axle = 4.f)
		{
			// l'ingranaggio, piatto contro il muro: N e' la direzione in cui guarda
			const V3 U = FMath::Abs(N.Z) > 0.9f ? V3(1, 0, 0) : V3(0, 0, 1), T = N ^ U;
			S.Cap(C + N * 0.4f, C - N * Axle, 1.3f, 1.3f, (uint8)HiddenHull);   // solido, ma si vede il perno scolpito
			S.Vol(C - V3(R + 2.f), C + V3(R + 2.f), [&](const V3& L) -> uint8
			{
				const V3 G = L - C; const float H = G | N, X = G | T, Y = G | U, D = FMath::Sqrt(X * X + Y * Y), A = FMath::Atan2(Y, X);
				if (FMath::Abs(H) > 0.5f || D > R + 1.4f) { return 0; }
				if (D > R) { return FMath::Cos(A * (R < 3.5f ? 6.f : 10.f)) > 0.1f ? (uint8)HiddenHull : (uint8)0; }   // denti e raggi: solidi, ma si vedono quelli scolpiti, che girano
				if (D > R - 1.6f || D < 1.7f) { return (uint8)HiddenHull; }
				return FMath::Abs(FMath::Sin(A * 2.5f)) * D < 2.f ? (uint8)HiddenHull : (uint8)0;
			});
		}
		/** bSunk = il primo strato del muro: li' il vetro rientra (davanti ci sta quello scolpito). */
		uint8 RedWindow(float D, float R, bool bLit, bool bSunk = false) { return bSunk && D < R - 0.6f ? FSculptor::Dig : D < R - 1.f ? (bLit ? (uint8)NeonRed : (uint8)GlassDark) : (uint8)Steel; }

		void Boiler(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// LA CALDAIA: alta, col duomo sopra. Due piani e il sottotetto col serbatoio
			FDrum D; D.R = 14.5f; D.Z0 = 0.f; D.Z1 = 34.f; D.Floors = { 0.f, 13.f }; D.Step = Steel; D.Floor = P.Floor2;
			Drum(S, D, [](float Z, float) { return Z < 2.f ? 14.4f : (Z < 26.f ? 13.f + (Fm(Z, 12.f) < 1.f ? 0.8f : 0.f) : FMath::Max(3.f, 13.f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Z - 26.f) / 8.4f))))); }, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float W = Round2(Wrap(A) * 13.f, L.Z - 19.f);   // il finestrone rosso sopra la porta
				if (W < 4.4f) { return RedWindow(W, 4.4f, bAlive, Ds > 12.f); }
				for (const float B : { 2.f, -2.f }) { const float O = Round2(Wrap(A - B) * 13.f, L.Z - 7.f); if (O < 2.4f) { return RedWindow(O, 2.4f, bAlive && (S.Seed & 4) != 0, Ds > 12.f); } }
				return Plate(P, L, A, 13.f);
			});
			Chimney(S, P, -13.5f, -11.5f, 3.f, 0.f, 52.f, bAlive);
			S.Curve(V3(-6.f, -5.f, 30.f), V3(-13.5f, -11.5f, 38.f), V3(-13.5f, -11.5f, 42.f), 1.6f, 1.6f, 8, [&](int32, float) { return (uint8)Pipe; });
			S.Turned(0.f, 0.f, 8.4f, 32.f, 33.f, [&](const V3&, float, float) -> uint8 { return P.Trim; });   // lo sfiato poggia qui
			Gear(S, P, V3(0.f, 15.5f, 14.f), 6.f, V3(0, 1, 0), 5.f);
			S.Curve(V3(2.f, -13.f, 6.f), V3(4.f, -19.f, 14.f), V3(2.f, -13.f, 23.f), 1.1f, 1.1f, 10, [&](int32, float) { return (uint8)Pipe; });
			S.Box(V3(13.f, -4.f, 9.f), V3(17.f, 4.f, 10.f), P.Trim);   // la pensilina
		}

		void Locomotive(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// LA CALDAIA SDRAIATA: su tre selle, due camini, un occhio rosso a ogni capo; si entra di lato
			constexpr float R = 11.f, Cz = 13.f, Hy = 20.f;
			S.Vol(V3(-R - 1.f, -Hy, Cz - R - 1.f), V3(R + 1.f, Hy, Cz + R + 1.f), [&](const V3& L) -> uint8
			{
				const float Ay = FMath::Abs(L.Y), Rr = Ay > Hy ? 0.f : R + (Fm(L.Y + 100.f, 10.f) < 1.f ? 0.8f : 0.f), D = FMath::Sqrt(L.X * L.X + FMath::Square(L.Z - Cz));
				if (D > Rr) { return 0; }
				if (L.X > 0.f && FMath::Abs(L.Y) < 2.6f && L.Z > 6.f && L.Z < 13.5f) { return FSculptor::Dig; }   // la porta sul fianco
				if (Ay > Hy - 2.f) { return D < 5.f ? RedWindow(D, 5.f, bAlive, Ay > Hy - 1.f) : (FMath::Abs(D - 8.f) < 0.6f ? P.Trim : (uint8)RustMetal); }
				if (D > R - 2.f)
				{
					for (const float Y : { -12.f, 12.f }) { const float W = Round2(L.Y - Y, L.Z - 14.f); if (FMath::Abs(L.X) > 6.f && W < 2.8f) { return RedWindow(W, 2.8f, bAlive, D > R - 1.f); } }
					return Plate(P, V3(L.X, L.Z, L.Y + 60.f), FMath::Atan2(L.Z - Cz, L.X), R);
				}
				if (L.Z < 6.f) { return L.Z > 5.f ? P.Floor2 : (uint8)RustMetal; }
				return FSculptor::Dig;
			});
			for (const float Y : { -13.f, 0.f, 13.f }) { S.BoxFn(V3(-9.f, Y - 1.6f, 0.f), V3(9.f, Y + 1.6f, 7.f), [&](const V3& L) -> uint8 { return FMath::Sqrt(L.X * L.X + FMath::Square(L.Z - Cz)) > R - 0.4f ? P.Trim : (uint8)0; }); }
			for (int32 i = 0; i < 6; ++i) { S.Box(V3(10.f + (5 - i) * 1.4f, -3.f, 0.f), V3(11.5f + (5 - i) * 1.4f, 3.f, i + 1.f), P.Trim); }   // i gradini
			Chimney(S, P, 0.f, -8.f, 2.6f, Cz + R - 2.f, 42.f, bAlive); Chimney(S, P, 0.f, 8.f, 2.2f, Cz + R - 2.f, 36.f, bAlive);
			Gear(S, P, V3(-13.5f, 0.f, 13.f), 6.5f, V3(-1, 0, 0), 5.f);
		}

		void Stack(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// DUE CALDAIE UNA SULL'ALTRA: tre piani, un tubo che sale a spirale
			FDrum D; D.R = 13.5f; D.Z1 = 46.f; D.Floors = { 0.f, 11.f, 22.f, 33.f }; D.Step = Steel; D.Floor = P.Floor2; D.StairW = 3.2f;
			Drum(S, D, [](float Z, float) { return Z < 20.f ? 12.f + (Fm(Z, 10.f) < 1.f ? 0.8f : 0.f) : (Z < 23.f ? 13.f : (Z < 39.f ? 9.5f : FMath::Max(3.f, 9.5f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Z - 39.f) / 7.2f)))))); }, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float W = Round2(Wrap(A) * 9.5f, L.Z - 30.f), V = Round2(Wrap(A) * 12.f, L.Z - 15.f);
				if (W < 3.6f) { return RedWindow(W, 3.6f, bAlive, Ds > 8.5f); }
				if (V < 2.8f) { return RedWindow(V, 2.8f, bAlive, Ds > 11.f); }
				return Plate(P, L, A, L.Z < 22.f ? 12.f : 9.5f);
			});
			for (int32 i = 0; i < 11; ++i)
			{
				const float A0 = 1.2f + i * 0.24f, A1 = A0 + 0.24f, Rr = 14.2f, Z = 2.f + i * 0.7f;
				S.Cap(V3(FMath::Cos(A0) * Rr, FMath::Sin(A0) * Rr, Z), V3(FMath::Cos(A1) * Rr, FMath::Sin(A1) * Rr, Z + 0.7f), 1.f, 1.f, Pipe);
			}
			S.Cap(V3(FMath::Cos(3.9f) * 14.2f, FMath::Sin(3.9f) * 14.2f, 9.8f), V3(FMath::Cos(4.02f) * 11.4f, FMath::Sin(4.02f) * 11.4f, 11.f), 1.f, 1.f, Pipe);
			Chimney(S, P, -11.f, 8.f, 2.6f, 20.f, 58.f, bAlive);
			S.Turned(0.f, 0.f, 6.4f, 44.f, 45.f, [&](const V3&, float, float) -> uint8 { return P.Trim; });
			Gear(S, P, V3(3.f, -14.5f, 12.f), 5.5f, V3(0, -1, 0)); Gear(S, P, V3(10.25f, -14.5f, 19.25f), 3.f, V3(0, -1, 0), 8.f);   // si ingranano: dieci denti e sei
		}

		void Row(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// LA SCHIERA: tre caldaie strette in fila, un camino solo per tutte
			const float H[3] = { 24.f, 31.f, 27.f };
			for (int32 k = 0; k < 3; ++k)
			{
				FDrum D; D.Cy = (k - 1) * 17.f; D.Cx = 2.f; D.R = 9.8f; D.Z1 = H[k] + 5.f; D.Floors = { 0.f, 12.f }; D.StairW = 3.8f; D.DoorHalf = 2.1f; D.Step = Steel; D.Floor = P.Floor2; D.Th = 1.2f; D.StairA = 1.2f;
				const float Hk = H[k];
				Drum(S, D, [Hk](float Z, float) { return Z < Hk ? 8.8f + (Fm(Z, 8.f) < 1.f ? 0.8f : 0.f) : FMath::Max(2.6f, 8.8f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((Z - Hk) / 5.2f)))); }, [&](const V3& L, float, float A) -> uint8
				{
					const float W = Round2(Wrap(A) * 8.8f, L.Z - 18.f);
					return W < 2.9f ? RedWindow(W, 2.9f, bAlive && ((S.Seed >> k) & 1) == 0) : Plate(P, L, A, 8.8f);
				});
				S.Turned(2.f, (k - 1) * 17.f, 6.6f, H[k] + 3.f, H[k] + 4.f, [&](const V3&, float, float) -> uint8 { return P.Trim; });
				S.Curve(V3(0.f, (k - 1) * 17.f, H[k] + 4.f), V3(-8.f, (k - 1) * 13.f, H[k] + 8.f), V3(-12.f, 0.f, 38.f), 1.3f, 1.3f, 12, [&](int32, float) { return (uint8)Pipe; });
			}
			Chimney(S, P, -13.f, 0.f, 3.6f, 0.f, 54.f, bAlive);
			Gear(S, P, V3(13.5f, -8.5f, 20.f), 4.2f, V3(1, 0, 0), 11.f); Gear(S, P, V3(12.5f, 8.5f, 24.f), 3.6f, V3(1, 0, 0), 10.f);
		}

		void PowerPalace(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// LA CENTRALE: la fornace accesa davanti, l'Occhio sopra nella sua culla, quattro torri di raffreddamento, le sale delle turbine
			S.Vol(V3(-52.f, -52.f, -12.f), V3(52.f, 52.f, 1.f), [&](const V3& L) -> uint8 { return FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)) > 52.f || L.Z > 1.f ? (uint8)0 : (L.Z > 0.f && Fm(L.X + L.Y, 9.f) < 1.f ? P.Trim : P.Floor2); });
			// le sale delle turbine, a botte, ai due lati: si passa dalla fornace
			for (const float s : { -1.f, 1.f })
			{
				S.Vol(V3(-24.f, FMath::Min(s * 22.f, s * 48.f), 1.f), V3(20.f, FMath::Max(s * 22.f, s * 48.f), 24.f), [&](const V3& L) -> uint8
				{
					const float Y = L.Y - s * 36.f, D = FMath::Sqrt(Y * Y + FMath::Square(FMath::Max(0.f, L.Z - 11.f))), Ex = FMath::Max(L.X - 20.f, -24.f - L.X);
					if (Ex > 0.f || D > 12.f) { return 0; }
					if (L.Z < 2.f) { return P.Floor; }
					if (D > 10.4f || Ex > -1.6f)
					{
						if (s * L.Y < 27.f && FMath::Abs(L.X + 2.f) < 3.f && L.Z < 10.f) { return FSculptor::Dig; }                    // verso la fornace
						if (L.X > 18.f && FMath::Abs(Y) < 3.f && L.Z < 10.f) { return FSculptor::Dig; }                                  // verso la strada
						if (Fm(L.X + 24.f, 11.f) > 3.f && Fm(L.X + 24.f, 11.f) < 8.f && L.Z > 6.f && L.Z < 12.f && s * Y > 0.f) { return bAlive ? (uint8)NeonRed : (uint8)GlassDark; }
						return Fm(L.X + 24.f, 11.f) < 1.f ? P.Trim : (uint8)FactoryBrick;
					}
					// le turbine: tre tamburi sdraiati
					const float Tx = Fm(L.X + 24.f, 14.f) - 7.f, Td = FMath::Sqrt(Y * Y + FMath::Square(L.Z - 5.f));
					if (L.X > -20.f && L.X < 14.f && FMath::Abs(Tx) < 4.f && Td < 3.8f) { return Td < 1.2f ? P.Glow : (FMath::Abs(Tx) > 3.f ? P.Trim : (uint8)RustMetal); }
					return FSculptor::Dig;
				});
			}
			// la fornace: un tamburo enorme a gradoni, il ballatoio tutto attorno, la bocca verso la strada
			FDrum D; D.R = 28.f; D.Z0 = 0.f; D.Z1 = 46.f; D.Th = 3.f; D.Floors = { 0.f, 17.f, 33.f }; D.DoorHalf = 7.f; D.DoorH = 15.f; D.StairW = 5.f; D.StairA = 2.4f; D.Step = Steel; D.Floor = P.Floor2;
			const auto RadF = [](float Z, float) { return Z < 18.f ? 27.f : (Z < 34.f ? 23.f : 23.f - (Z - 34.f) * 0.9f); };
			S.Turned(0.f, 0.f, 28.f, 0.f, 46.f, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float Rr = RadF(L.Z, A), Rib = Fm(A * 27.f, 10.6f) < 1.6f ? 1.f : 0.f;
				if (Ds > Rr + Rib) { return 0; }
				if (Ds > Rr - 3.f)
				{
					const float Side = Wrap(A) * Ds;
					if (L.Z > 1.f && L.Z < 16.f && Side < 7.f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(FMath::Max(0.f, L.Z - 9.f) / 7.f)))) { return FSculptor::Dig; }
					if (L.Z > 1.f && L.Z < 18.f && Side < 9.f && L.X > 0.f) { return bAlive ? (uint8)Ember : P.Trim; }                    // il labbro della bocca, acceso
					if (L.Z > 1.f && L.Z < 10.f && FMath::Abs(L.X + 2.f) < 3.f && FMath::Abs(L.Y) > 20.f) { return FSculptor::Dig; }       // le porte delle turbine
					const float W = Round2(Fm(A * 23.f, 18.f) - 9.f, L.Z - 25.f);
					if (L.Z > 19.f && W < 3.6f) { return RedWindow(W, 3.6f, bAlive, Ds > Rr - 1.f); }
					return Rib > 0.f ? P.Trim : Plate(P, L, A, 27.f);
				}
				const int32 St = StairAt(D, L, Ds, A, RadF);
				if (St == 1) { return Steel; }
				// il pozzo in mezzo resta aperto fin sotto il tetto: attorno corre il ballatoio
				if (L.Z < 1.f) { return Ds < 7.f ? (uint8)(bAlive ? Ember : Scorched) : (Ds < 8.6f ? P.Trim : P.Floor); }
				if (L.Z >= 1.f && L.Z < 3.f && Ds > 7.f && Ds < 8.6f) { return P.Trim; }   // il bordo del crogiolo: non ci si cade dentro
				for (const float F : { 17.f, 33.f })
				{
					if (L.Z >= F && L.Z < F + 1.f && Ds > (F < 20.f ? 12.f : 9.f)) { return St == 2 ? FSculptor::Dig : (uint8)Steel; }
					if (L.Z >= F + 1.f && L.Z < F + 3.f && FMath::Abs(Ds - (F < 20.f ? 12.6f : 9.6f)) < 0.6f && Fm(A * 12.f, 3.f) < 1.f + (L.Z > F + 2.f ? 2.f : 0.f)) { return P.Trim; }
				}
				return FSculptor::Dig;
			});
			// la culla e l'Occhio
			for (int32 k = 0; k < 4; ++k) { const float A = k * PI * 0.5f + PI * 0.25f; S.Curve(V3(FMath::Cos(A) * 13.f, FMath::Sin(A) * 13.f, 42.f), V3(FMath::Cos(A) * 21.f, FMath::Sin(A) * 21.f, 54.f), V3(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, 66.f), 2.2f, 1.2f, 12, [&](int32 i, float) { return i % 4 ? (uint8)RustMetal : P.Trim; }); }
			S.Eyeball(V3(0.f, 0.f, 58.f), 12.f, V3(1, 0, 0), P.Glow);
			S.Ring(V3(0.f, 0.f, 58.f), 13.6f, 1.2f, V3(0, 1, 0), V3(0, 0, 1), P.Trim);
			// le torri di raffreddamento, agli angoli
			for (const float sx : { -1.f, 1.f }) for (const float sy : { -1.f, 1.f })
			{
				const float H = sx < 0.f ? 78.f : 58.f;
				S.Turned(sx * 40.f, sy * (sx < 0.f ? 38.f : 41.f), 11.f, 1.f, H, [&](const V3& L, float Ds, float A) -> uint8
				{
					const float T = L.Z / H, Rr = 6.2f + 4.2f * FMath::Square(T * 1.5f - 1.f) + (H - L.Z < 2.f ? 0.7f : 0.f);
					if (Ds > Rr) { return 0; }
					if (Ds > Rr - 1.8f) { return L.Z < 9.f && Fm(A * 9.f, 5.65f) > 2.6f ? FSculptor::Dig : (Fm(L.Z, 13.f) < 1.f ? P.Trim : (Fm(L.Z, 13.f) < 3.f ? (uint8)NeonRed : (uint8)FactoryBrick)); }
					return L.Z < 2.f ? P.Floor2 : FSculptor::Dig;
				});
			}
			for (const float s : { -1.f, 1.f }) { S.Curve(V3(-20.f, s * 12.f, 38.f), V3(-34.f, s * 22.f, 52.f), V3(-38.f, s * 32.f, 40.f), 2.2f, 2.2f, 14, [&](int32 i, float) { return i % 5 ? (uint8)Pipe : P.Trim; }); }
			Gear(S, P, V3(24.5f, -15.f, 28.f), 6.f, V3(1, 0, 0), 9.f); Gear(S, P, V3(24.5f, 15.f, 28.f), 6.f, V3(1, 0, 0), 9.f);
		}

		// ------------------------------------------------------------------ FEDELI: LE CAMPANE SOSPESE
		constexpr float Isle = 14.f;      // la quota del prato delle isole piccole
		constexpr float IsleR = 18.5f;    // il loro raggio
		constexpr float GateA = 5.85f;    // dove il parapetto si apre: li' arriva la scala
		void Island(FSculptor& S, const FPalette& P)
		{
			constexpr float R = IsleR, Top = Isle, Deep = 11.f;
			S.Turned(0.f, 0.f, R + 0.8f, Top - Deep, Top, [&](const V3& L, float D, float A) -> uint8
			{
				const float K = (Top - L.Z) / Deep, Rr = R * FMath::Pow(1.f - FMath::Pow(K, 1.7f), 0.62f) * (1.f + (0.09f * FMath::Sin(A * 4.f + 1.f) * K + 0.06f * FMath::Sin(A * 11.f + L.Z)) * FMath::SmoothStep(0.12f, 0.35f, K));
				if (D > Rr) { return 0; }
				if (Top - L.Z < 1.f) { return D > R - 1.2f ? P.Trim : (FMath::Cos(A * 12.f) > 0.f ? P.Floor : P.Floor2); }
				return Fm(L.Z + FMath::Sin(A * 3.f), 5.f) < 0.9f ? P.Dark : (K > 0.75f ? P.Trim : P.Alt);
			});
			S.Turned(0.f, 0.f, R, Top, Top + 2.f, [&](const V3&, float D, float A) -> uint8 { return D > R - 1.f && Wrap(A - GateA) * R > 3.4f ? (uint8)HiddenHull : (uint8)0; });   // il parapetto (si vede la balaustra scolpita)
		}
		/** La scala di luce: gira attorno all'isola da terra al prato. Lastre accese che si toccano: regge finche' qualcuno non la rompe. */
		void LightStair(FSculptor& S)
		{
			S.Turned(0.f, 0.f, IsleR + 5.f, 0.f, Isle + 1.f, [&](const V3& L, float D, float A) -> uint8
			{
				const float T = Turn01(A - (GateA - 4.f)) / 4.f; if (T > 1.f || D < IsleR + (T < 0.78f ? 0.75f : 0.f)) { return 0; }
				const float St = FMath::CeilToFloat(T * Isle);
				if (L.Z > St || L.Z < St - 2.f) { return 0; }
				return D > IsleR + 4.1f || D < IsleR + 1.4f ? (uint8)HaloGold : (uint8)Crystal;
			});
			// i pilastrini coi lumi: due a terra, due al varco
			const auto Post = [&](float A, float R, float Z) { S.Cap(V3(FMath::Cos(A) * R, FMath::Sin(A) * R, Z), V3(FMath::Cos(A) * R, FMath::Sin(A) * R, Z + 3.4f), 0.75f, 0.75f, HiddenHull); };
			for (const float R : { IsleR + 0.3f, IsleR + 6.2f }) { Post(GateA - 4.056f, R, 0.4f); }
			for (const float s : { -1.f, 1.f }) { Post(GateA + s * 0.157f, IsleR - 0.5f, Isle + 0.4f); }
		}
		float BellR(float K, float Rim) { return Rim * (K < 0.12f ? 1.f - K * 0.9f : (K < 0.7f ? FMath::Lerp(0.892f, 0.62f, FMath::Pow((K - 0.12f) / 0.58f, 0.75f)) : 0.62f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((K - 0.7f) / 0.3f))))); }
		void Bell(FSculptor& S, const FPalette& P, float X, float Y, float Z, float H, float Rim, const TArray<float, TInlineAllocator<6>>& Floors, float DoorA, bool bAlive)
		{
			FDrum D; D.Cx = X; D.Cy = Y; D.R = Rim + 0.8f; D.Z0 = Z; D.Z1 = Z + H; D.Floors = Floors; D.DoorA = DoorA; D.DoorHalf = 2.4f; D.Th = 2.f; D.StairW = 3.f; D.Step = P.Dark; D.Floor = P.Floor;
			D.StairA = DoorA + 1.6f;
			Drum(S, D, [=](float Zz, float) { return BellR((Zz - Z) / H, Rim); }, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float K = (L.Z - Z) / H, W = Fm((A - DoorA) * 6.f / (2.f * PI) + 0.5f, 1.f) - 0.5f, Side = W * 2.f * PI / 6.f * Ds, Up = L.Z - (Z + H * 0.36f);
				if (Up > 0.f && Up < H * 0.24f && (H > 20.f || Wrap(A - DoorA) > 0.5f) && FMath::Abs(Side) < 1.7f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(FMath::Max(0.f, Up - H * 0.13f) / (H * 0.11f))))) { return Ds > BellR(K, Rim) - 1.f ? FSculptor::Dig : (bAlive ? (uint8)WindowLit : (uint8)GlassDark); }
				return K < 0.07f || FMath::Abs(K - 0.3f) < 0.022f || FMath::Abs(K - 0.68f) < 0.03f ? P.Trim : P.Main;
			});
			S.Ell(V3(X, Y, Z + H - 1.f), V3(2.f, 2.f, 1.2f), P.Trim);   // la corona dove si attacca la catena
		}
		/** Le catene: blocchi veri che non si vedono (si vedono le maglie scolpite). */
		void Chain(FSculptor& S, const V3& A, const V3& B) { S.Cap(A, B, 0.75f, 0.75f, HiddenHull); }
		/** Le due ali che reggono la campana: si chiudono in alto sotto l'aureola. */
		void Arms(FSculptor& S, const FPalette& P)
		{
			for (const float s : { -1.f, 1.f }) { S.Curve(V3(0.f, s * 17.3f, Isle - 1.f), V3(0.f, s * 21.f, Isle + 28.5f), V3(0.f, 0.f, Isle + 38.f), 2.1f, 1.3f, 18, [&](int32 i, float) { return i % 6 == 0 ? P.Trim : P.Main; }); }
			S.Ring(V3(0.f, 0.f, 56.f), 3.4f, 0.75f, V3(0, 1, 0), V3(0, 0, 1), HaloGold);
		}

		void BellHouse(FSculptor& S, const FPalette& P, bool bAlive)
		{
			Island(S, P); LightStair(S); Arms(S, P);
			Bell(S, P, 0.f, 0.f, Isle, 27.f, 11.5f, { Isle - 1.f, Isle + 10.f }, 0.f, bAlive);
			Chain(S, V3(0.f, 0.f, Isle + 26.5f), V3(0.f, 0.f, 51.5f));
		}
		void ThreeBells(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// tre campane piu' piccole appese attorno a un pilastro
			Island(S, P); LightStair(S);
			S.Turned(0.f, 0.f, 3.4f, Isle, 50.f, [&](const V3& L, float D, float A) -> uint8 { const float Rr = 2.2f + (Fm(L.Z, 8.f) < 1.f ? 0.8f : 0.f); return D < Rr ? (Rr > 2.4f ? P.Trim : (FMath::Cos(A * 6.f) > 0.f ? P.Main : P.Alt)) : (uint8)0; });
			for (int32 k = 0; k < 3; ++k)
			{
				const float A = 0.5f + k * 2.094f, Cx = FMath::Cos(A), Cy = FMath::Sin(A);
				Bell(S, P, Cx * 10.4f, Cy * 10.4f, Isle, 17.f, 6.2f, { Isle - 1.f }, A + 1.3f, bAlive);   // la porta da' sullo spiazzo fra una campana e l'altra
				S.Cap(V3(0.f, 0.f, 46.3f), V3(Cx * 11.7f, Cy * 11.7f, 46.3f), 1.2f, 1.f, P.Trim);
				Chain(S, V3(Cx * 10.4f, Cy * 10.4f, Isle + 16.5f), V3(Cx * 11.2f, Cy * 11.2f, 45.6f));
			}
			S.Ring(V3(0.f, 0.f, 52.5f), 7.f, 0.75f, V3(1, 0, 0), V3(0, 1, 0), HaloGold);
			for (int32 k = 0; k < 4; ++k) { const float A = k * PI * 0.5f; S.Cap(V3(0.f, 0.f, 49.4f), V3(FMath::Cos(A) * 7.f, FMath::Sin(A) * 7.f, 52.4f), 0.95f, 0.9f, P.Trim); }
		}
		void ChaliceHouse(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// LA CAMPANA COL GIARDINO: sopra la cupola un calice con l'acqua e l'albero d'oro
			Island(S, P); LightStair(S);
			Bell(S, P, 0.f, 0.f, Isle, 22.f, 12.5f, { Isle - 1.f, Isle + 10.f }, 0.f, bAlive);
			S.Turned(0.f, 0.f, 11.f, Isle + 20.f, Isle + 30.f, [&](const V3& L, float D, float) -> uint8
			{
				const float K = (L.Z - Isle - 20.f) / 10.f, Rr = 3.f + 7.6f * FMath::Pow(K, 1.7f);
				return D > Rr ? (uint8)0 : (D > Rr - 1.4f || K < 0.55f ? (K > 0.88f ? P.Trim : P.Main) : (K < 0.7f ? (uint8)Moss : FSculptor::Dig));
			});
			S.Cap(V3(0.f, 0.f, Isle + 26.f), V3(0.8f, 0.f, Isle + 36.f), 1.1f, 0.8f, Bark);
			static const float Up[6] = { 1.1f, -0.6f, 1.8f, 0.2f, -1.2f, 1.4f };
			for (int32 k = 0; k < 6; ++k) { const float A = k * 1.05f; S.Ell(V3(FMath::Cos(A) * 3.4f, FMath::Sin(A) * 3.4f, Isle + 37.f + Up[k]), V3(3.f, 3.f, 2.3f), LeafGold); }
			for (int32 k = 0; k < 4; ++k) { const float A = 0.39f + k * PI * 0.5f; Chain(S, V3(FMath::Cos(A) * 18.f, FMath::Sin(A) * 18.f, Isle + 1.f), V3(FMath::Cos(A) * 11.f, FMath::Sin(A) * 11.f, Isle + 29.4f)); }
		}
		void Campanile(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// IL CAMPANILE: due campane una sopra l'altra dentro quattro colonne; la scala di luce sale fino al rosone di mezzo
			Island(S, P); LightStair(S);
			for (int32 k = 0; k < 4; ++k)
			{
				const float A = PI * 0.25f + k * PI * 0.5f, X = FMath::Cos(A) * 16.6f, Y = FMath::Sin(A) * 16.6f;
				S.Turned(X, Y, 2.6f, Isle, 58.f, [&](const V3& L, float D, float) -> uint8 { const float Rr = L.Z < Isle + 2.f || L.Z > 56.f || Fm(L.Z - Isle, 14.f) < 1.f ? 2.f : 1.5f; return D < Rr ? (Rr > 1.8f ? P.Trim : P.Main) : (uint8)0; });
				S.Curve(V3(X, Y, 57.f), V3(X * 0.8f, Y * 0.8f, 66.f), V3(0.f, 0.f, 69.f), 1.4f, 1.f, 10, [&](int32 i, float) { return i & 1 ? P.Main : P.Trim; });
			}
			Bell(S, P, 0.f, 0.f, Isle, 22.f, 9.2f, { Isle - 1.f, Isle + 10.f }, 0.f, bAlive);
			S.Turned(0.f, 0.f, 16.f, Isle + 23.f, Isle + 24.f, [&](const V3&, float D, float A) -> uint8 { return D < 15.4f && (D < 9.6f || Turn01(A - 0.9f) > 5.2f) ? (D > 14.4f || D < 5.f ? (uint8)HaloGold : (uint8)Crystal) : (uint8)0; });
			S.Turned(0.f, 0.f, 9.f, 46.f, 62.f, [&](const V3& L, float D, float) -> uint8 { const float K = (L.Z - 46.f) / 16.f, Rr = FMath::Max(1.6f, BellR(K, 8.6f)); return D < Rr && (D > Rr - 1.8f || K > 0.86f) ? (K < 0.08f || FMath::Abs(K - 0.66f) < 0.05f ? P.Trim : P.Main) : (uint8)0; });
			Chain(S, V3(0.f, 0.f, 61.f), V3(0.f, 0.f, 69.f)); S.Cap(V3(0.f, 0.f, 46.f), V3(0.f, 0.f, 61.f), 0.8f, 0.8f, HiddenHull); S.Ell(V3(0.f, 0.f, 45.f), V3(2.f), HiddenHull);   // il battaglio: dondola quello scolpito
			S.Ring(V3(0.f, 0.f, 74.f), 4.f, 0.75f, V3(1, 0, 0), V3(0, 1, 0), HaloGold); S.Cap(V3(0.f, 0.f, 69.f), V3(0.f, 0.f, 74.f), 0.75f, 0.75f, P.Trim); S.Cap(V3(-4.f, 0.f, 74.f), V3(4.f, 0.f, 74.f), 0.6f, 0.6f, P.Trim); S.Cap(V3(0.f, -4.f, 74.f), V3(0.f, 4.f, 74.f), 0.6f, 0.6f, P.Trim);
			// la scala di luce dal prato al rosone, fuori dalla campana
			S.Turned(0.f, 0.f, 13.7f, Isle, Isle + 24.f, [&](const V3& L, float D, float A) -> uint8 { if (D < 10.4f) { return 0; } const float T = Turn01(A - 0.9f) / 5.2f; if (T > 1.f) { return 0; } const float St = Isle + FMath::CeilToFloat(T * 24.f); return L.Z > St || L.Z < St - 2.f ? (uint8)0 : (D > 13.2f || D < 11.2f ? (uint8)HaloGold : (uint8)Crystal); });
		}

		// La statua dell'angelo (busto, testa velata, braccia) fatta a cubi dal modello vero: Tools/case_fedeli_blender.py -- cubi. { z, y, x0, quanti }
		constexpr int8 AngelRows[][4] = {
#include "Terra/EyeTownAngel.inl"
		};
		float RobeR(float K) { return K < 0.92f ? FMath::Lerp(21.f, 9.f, FMath::Pow(FMath::Clamp(K / 0.92f, 0.f, 1.f), 0.72f)) : 9.f - (K - 0.92f) / 0.08f * 2.f; }
		void AngelPalace(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// L'ANGELO: velato, in piedi su un'isola grande, le ali aperte, le braccia alte che reggono l'aureola. La veste e' la sala del trono, con due piani sopra
			constexpr float T0 = 18.f, Hv = 47.f, Ir = 45.f;
			S.Turned(0.f, 0.f, Ir + 1.f, 2.f, T0, [&](const V3& L, float D, float A) -> uint8
			{
				const float K = (T0 - L.Z) / 16.f, Rr = Ir * FMath::Pow(1.f - FMath::Pow(K, 1.7f), 0.5f) * (1.f + 0.05f * FMath::Sin(A * 8.f + 1.f) * K * FMath::SmoothStep(0.12f, 0.35f, K));
				if (D > Rr) { return 0; }
				if (T0 - L.Z < 1.f) { return D > 43.6f || FMath::Abs(D - 27.f) < 0.7f ? P.Trim : (FMath::Cos(A * 24.f) > 0.f ? P.Floor : P.Floor2); }
				return Fm(L.Z + 2.f * FMath::Sin(A * 4.f), 6.f) < 1.f ? P.Dark : (K > 0.8f ? P.Trim : P.Alt);
			});
			S.Turned(0.f, 0.f, Ir, T0, T0 + 2.f, [&](const V3&, float D, float A) -> uint8 { return D > Ir - 1.f && Wrap(A) > 0.2094f && Wrap(A - PI) > 0.2094f ? (uint8)HiddenHull : (uint8)0; });
			// lo scalone di luce, dritto verso la strada e incassato nell'isola: diciotto gradini larghi. Uno davanti, uno dietro: chi difende la sala ha due porte da guardare
			FSculptor Rear{ S.St, S.O, (S.Turn + 2) & 3, S.Seed, S.Round, S.Holes };
			for (FSculptor* Q : { &S, &Rear }) { Q->BoxFn(V3(38.f, -8.f, 0.f), V3(56.f, 8.f, T0), [&](const V3& L) -> uint8 { const float St = FMath::Clamp(FMath::CeilToFloat(56.f - L.X), 1.f, T0); if (L.Z > St) { return FSculptor::Dig; } return L.Z > St - 2.f ? (FMath::Abs(L.Y) > 7.f ? (uint8)HaloGold : (uint8)Crystal) : (uint8)0; }); }
			FDrum D; D.DoorB = 3.5904f; D.StairA = 0.32f; D.Arc = 3.f; D.R = 23.f; D.Z0 = T0; D.Z1 = T0 + Hv; D.Th = 2.6f; D.Floors = { T0 - 1.f, T0 + 17.f, T0 + 31.f }; D.DoorHalf = 5.f; D.DoorH = 13.f; D.StairW = 4.f; D.Step = P.Dark; D.Floor = P.Floor;
			const auto RadF = [=](float Z, float A) { const float K = (Z - T0) / Hv; return RobeR(K) + 1.4f * (1.f - K) * FMath::Sin(A * 14.f + 1.5f * FMath::Sin((Z - T0) * 0.12f)); };
			Drum(S, D, RadF, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float K = (L.Z - T0) / Hv, Side = (Fm(A * 7.f / (2.f * PI), 1.f) - 0.5f) * 2.f * PI / 7.f * Ds;
				for (const float Zw : { 27.f, 44.f })      // le finestre alte: sette per piano
				{
					const float Up = L.Z - Zw; if (Up < -4.f || Up > 4.f) { continue; }
					if (FMath::Abs(Side) < 1.4f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(FMath::Max(0.f, Up - 1.2f) / 2.8f)))) { return Ds > RadF(L.Z, A) - 1.f ? FSculptor::Dig : (bAlive ? (uint8)WindowLit : (uint8)GlassDark); }
				}
				if (FMath::Abs(K - 0.93f) < 0.03f || K < 0.04f) { return P.Trim; }   // la cintura e l'orlo
				return FMath::Sin(A * 14.f + 1.5f * FMath::Sin((L.Z - T0) * 0.12f)) < -0.8f ? P.Alt : P.Main;
			});
			S.Turned(0.f, 0.f, 8.6f, T0 + 44.f, T0 + 45.f, [&](const V3&, float, float) -> uint8 { return P.Trim; });   // qui poggia il busto
			for (const int8 (&R)[4] : AngelRows) { S.Box(V3((float)R[2], (float)R[1], (float)R[0]), V3((float)(R[2] + R[3]), R[1] + 1.f, R[0] + 1.f), P.Main); }
			for (const float s : { -1.f, 1.f })
			{
				// le braccia, dentro il marmo, fino all'aureola
				const V3 Sh(-0.9f, s * 7.7f, 88.f), El(2.f, s * 18.6f, 95.2f); S.Cap(Sh, El, 1.f, 0.9f, P.Main); S.Cap(El, V3(0.4f, s * 19.6f, 112.f), 0.9f, 0.75f, P.Main);
				// le ali: penne lunghe a ventaglio, tre file, e l'osso che le tiene
				for (int32 r = 0; r < 3; ++r) for (int32 i = 0; i < 9 - r; ++i)
				{
					const float F = i / 8.f, An = FMath::Lerp(1.25f, -0.35f, F), Ln = (r == 0 ? 33.f : (r == 1 ? 24.f : 15.f)) * (1.f - 0.25f * FMath::Abs(F - 0.35f));
					const V3 B0(-10.4f + r * 1.5f - (i & 1) * 0.9f, s * (6.f + F * 7.f), 86.f - F * 8.f), E0 = B0 + V3(-5.f, s * FMath::Cos(An) * Ln, FMath::Sin(An) * Ln);
					S.Cap(B0, E0, 1.f, 0.85f, r == 0 ? (i & 1 ? P.Main : P.Alt) : (r == 1 ? P.Main : P.Trim));
				}
				S.Cap(V3(-6.f, s * 3.f, 88.f), V3(-7.4f, s * 14.5f, 77.f), 1.9f, 1.5f, P.Main);
			}
			S.Ring(V3(1.5f, 0.f, 113.4f), 18.f, 1.7f, V3(1, 0, 0), V3(0, 1, 0), HaloGold);
			for (int32 k = 0; k < 12; ++k) { const float A = k * PI / 6.f; const V3 Ha(1.5f, 0.f, 113.4f), D0(FMath::Cos(A), FMath::Sin(A), 0.f); S.Cap(Ha + D0 * 18.f, Ha + D0 * 24.f, 1.f, 0.7f, P.Trim); }
			// quattro campane piccole attorno: le celle dei custodi
			for (int32 k = 0; k < 4; ++k) { const float A = PI * 0.25f + k * PI * 0.5f; Bell(S, P, FMath::Cos(A) * 35.f, FMath::Sin(A) * 35.f, T0, 17.f, 6.6f, { T0 - 1.f }, A + PI, bAlive); }
		}

		// ------------------------------------------------------------------ FNORD: I CONI
		// Le stesse misure di Tools/case_fnord_blender.py (cono_r, sacche, CASE): se cambi un numero qui, cambialo anche la'.
		struct FCone { float X, Y, R, H, G = 0.f; uint8 Open = 1, High = 0; bool bSpiral = false; };   // G: dove guarda; Open/High: gli spicchi (da 60 gradi) aperti a terra e in aria
		float ConeR(const FCone& C, float Z, float A)
		{
			const float T = FMath::Clamp(Z / C.H, 0.f, 1.f), L = A - C.G;
			return C.R * ((1.f - 0.80f * FMath::Pow(T, 0.86f)) * (1.f + 0.075f * FMath::Sin(L * 6.f + 1.8f * FMath::Sin(T * 4.5f))) + 0.041f * FMath::Sin(T * 31.f) * (1.f - T));
		}
		/** La sacca luminosa K del cono: quota e angolo (dal davanti). Falso se li' non c'e'. */
		bool SacAt(const FCone& C, int32 K, float& Hz, float& Ha)
		{
			if (C.bSpiral) { Ha = 1.7f + K * 1.35f; Hz = 3.f * (Ha - 0.8f) + 9.8f; return K < 8; }   // lungo la salita, sopra le teste
			Hz = 11.f + K * (C.H - 17.f) / 9.f; Ha = 0.6f + K * 2.4f; if (K > 8 || Hz > C.H - 5.f) { return false; }
			for (int32 i = 0; i < 6; ++i)
			{
				const float W = Wrap(Ha - i * PI / 3.f);
				if (((C.High >> i) & 1) && W < 1.05f && Hz < 26.f) { return false; }
				if (((C.Open >> i) & 1) && W * C.R < 5.f && Hz < 14.f) { return false; }
			}
			return true;
		}
		uint8 ConeSkin(const FPalette& P, const FCone& C, const V3& L, float A, bool bAlive)
		{
			for (int32 k = 0; k < 9; ++k)
			{
				float Hz, Ha; if (!SacAt(C, k, Hz, Ha)) { continue; }
				const float W = Round2(Wrap(A - C.G - Ha) * ConeR(C, Hz, C.G + Ha), (L.Z - Hz) * 0.9f), R = FMath::Lerp(2.1f, 1.2f, Hz / C.H) * FMath::Clamp(C.R / 14.f, 0.75f, 1.5f);
				if (W < R) { return bAlive || (k & 1) ? P.Glow : (uint8)GlassDark; }
				if (W < R + 1.1f) { return P.Trim; }
			}
			const float T = L.Z / C.H, V = FMath::Sin((A - C.G) * 6.f + 1.8f * FMath::Sin(T * 4.5f));
			return V < -0.72f ? P.Alt : (V > 0.5f && Fm(L.Z, 4.f) < 2.4f ? P.Trim : P.Main);
		}
		void Mound(FSculptor& S, const FPalette& P, const FCone& C, const TArray<float, TInlineAllocator<6>>& Floors, bool bAlive, float StairOff = 1.4f, float Arc = StairArc)
		{
			FDrum D; D.Cx = C.X; D.Cy = C.Y; D.R = C.R * 1.12f + 1.f; D.Z0 = -2.f; D.Z1 = C.H; D.Th = 2.1f; D.Floors = Floors; D.DoorA = C.G; D.DoorHalf = 2.8f; D.DoorH = 7.f; D.StairA = C.G + StairOff; D.Arc = Arc; D.StairW = 3.2f; D.Step = P.Alt; D.Floor = P.Floor2;
			Drum(S, D, [&](float Z, float A) { return ConeR(C, FMath::Max(Z, 0.f), A); }, [&](const V3& L, float, float A) { return ConeSkin(P, C, L, A, bAlive); });
			// il labbro attorno alla porta
			const float Rd = ConeR(C, 3.f, C.G);
			S.Turned(C.X, C.Y, Rd + 2.f, 0.f, 11.f, [&](const V3& L, float Ds, float A) -> uint8
			{
				const float W = Wrap(A - C.G); if (W > 1.2f) { return 0; }
				const float X = Ds * FMath::Cos(W), Y = Ds * FMath::Sin(W), Up = FMath::Max(0.f, L.Z - 3.f); if (X < Rd - 1.6f || X > Rd + 0.5f) { return 0; }
				const float In = Round2(Y / 2.8f, Up / 5.f), Ou = Round2(Y / 5.f, Up / 7.f);
				return In < 1.f ? (L.Z > 1.f ? FSculptor::Dig : (uint8)0) : (Ou < 1.f ? P.Trim : (uint8)0);
			});
			// la punta: tre camini storti
			for (int32 k = 0; k < 3; ++k) { const float A = C.G + k * 2.09f; S.Cap(V3(C.X, C.Y, C.H * 0.92f), V3(C.X + FMath::Cos(A) * C.R * 0.24f, C.Y + FMath::Sin(A) * C.R * 0.24f, C.H * (1.10f + 0.04f * k)), FMath::Max(0.8f, C.R * 0.10f), 0.8f, k & 1 ? P.Alt : P.Trim); }
		}

		void ConeHouse(FSculptor& S, const FPalette& P, bool bAlive)
		{
			Mound(S, P, FCone{ 0.f, 0.f, 17.f, 50.f }, { 0.f, 12.f, 24.f }, bAlive);
			for (const float A : { 1.3f, 2.35f, 3.65f, 4.5f, 5.3f }) { S.Curve(V3(FMath::Cos(A) * 13.f, FMath::Sin(A) * 13.f, 9.f), V3(FMath::Cos(A) * 20.f, FMath::Sin(A) * 20.f, 7.f), V3(FMath::Cos(A) * 21.f, FMath::Sin(A) * 21.f, -1.f), 1.7f, 1.2f, 8, [&](int32 i, float) { return i % 3 ? P.Main : P.Trim; }); }   // le radici
		}
		void ThreeCones(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// tre coni che non si toccano: uno grande e due ai lati, uniti a terra da due cunicoli di carne. In diagonale, per stare nel lotto: le porte guardano l'incrocio
			constexpr float G = PI * 0.25f, Dist = 23.5f, Ax = -8.3f;
			const FCone A{ Ax, Ax, 12.2f, 44.f, G, 1 | 2 | 32 };
			Mound(S, P, A, { 0.f, 12.f }, bAlive, 1.5f);
			for (const float e : { 1.f, -1.f })
			{
				const float An = G + e * PI / 3.f, Dx = FMath::Cos(An), Dy = FMath::Sin(An);
				Mound(S, P, FCone{ Ax + Dx * Dist, Ax + Dy * Dist, 8.4f, e > 0.f ? 30.f : 36.f, G, (uint8)(e > 0.f ? 1 | 16 : 1 | 4) }, { 0.f }, bAlive);
				const V3 M(Ax + Dx * 13.5f, Ax + Dy * 13.5f, 0.f);
				S.Vol(M - V3(9.f, 9.f, 0.f), M + V3(9.f, 9.f, 7.f), [&](const V3& L) -> uint8
				{
					const float Rx = L.X - Ax, Ry = L.Y - Ax, U = Rx * Dx + Ry * Dy, W = Ry * Dx - Rx * Dy, Rr = Round2(W, L.Z - 1.f);
					if (U < 7.8f || U > Dist - 4.4f || L.Z < 0.f) { return 0; }
					if (L.Z < 1.f) { return FMath::Abs(W) < 4.4f ? P.Floor2 : (uint8)0; }
					if (Rr < 3.3f) { return FSculptor::Dig; }
					return Rr < 4.6f && U > 10.6f && U < Dist - 7.f ? (Fm(U, 3.f) < 1.f ? P.Trim : (uint8)FleshRed) : (uint8)0;
				});
			}
		}
		void Terraced(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// IL CONO A MENSOLE: trentadue funghi di resina che girano attorno; da fuori si sale fino alla porta alta, e piu' su
			FCone C{ -2.f, 0.f, 13.5f, 54.f, 0.f, 1, 32 }; C.bSpiral = true;
			constexpr float StepA = 3.4f * PI / 32.f;
			Mound(S, P, C, { 0.f, 13.f, 26.f }, bAlive, 0.5f, 2.8f);   // la rampa sta lontana dalle due porte
			S.Turned(C.X, C.Y, 20.5f, 0.f, 33.f, [&](const V3& L, float D, float A) -> uint8
			{
				for (int32 g = 0; g < 2; ++g)
				{
					const int32 K = FMath::FloorToInt((Turn01(A - 0.8f) + g * 2.f * PI) / StepA); if (K > 31) { continue; }
					const float Zt = K + 1.f, Ri = ConeR(C, L.Z, A), Ro = ConeR(C, K + 0.3f, 0.8f + (K + 0.5f) * StepA) + 5.2f;
					if (D > Ri - 0.6f && D < Ro && L.Z <= Zt && L.Z > Zt - 2.f) { return D > Ro - 1.1f ? (uint8)FleshRed : (L.Z > Zt - 1.f ? P.Floor2 : P.Alt); }
				}
				return 0;
			});
			// la porta alta: dal tredicesimo gradino si entra al primo piano
			S.Turned(C.X, C.Y, 16.f, 14.f, 21.f, [&](const V3& L, float D, float A) -> uint8 { const float Rr = ConeR(C, L.Z, A), W = Wrap(A - 5.236f) * D; return D > Rr - 2.8f && D < Rr + 1.5f && Round2(W / 2.6f, FMath::Max(0.f, L.Z - 17.2f) / 3.6f) < 1.f ? FSculptor::Dig : (uint8)0; });
		}
		void TwinTunnel(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// DUE CONI E LA GALLERIA: il passaggio sta in aria, sotto ci si passa
			const FCone A{ -6.1f, -10.6f, 10.3f, 40.f, 0.f, 1, 2 }, B{ 6.1f, 10.6f, 10.3f, 40.f, 0.f, 1, 16 };
			Mound(S, P, A, { 0.f, 12.f }, bAlive, 1.8f); Mound(S, P, B, { 0.f, 12.f }, bAlive, 0.5f, 2.8f);
			S.Vol(V3(-10.f, -13.f, 10.f), V3(10.f, 13.f, 22.f), [&](const V3& L) -> uint8
			{
				const float U = L.X * 0.5f + L.Y * 0.8660254f, W = L.X * 0.8660254f - L.Y * 0.5f, Rr = Round2(W, L.Z - 16.2f);
				if (FMath::Abs(U) > 8.6f || Rr > 5.f) { return 0; }
				if (L.Z < 13.f) { return FMath::Abs(U) < 6.8f ? (L.Z >= 12.f ? P.Floor2 : P.Alt) : (uint8)0; }
				if (Rr < 3.8f) { return FSculptor::Dig; }
				return FMath::Abs(U) < 6.8f ? (Fm(U + 7.2f, 3.6f) < 1.3f ? P.Trim : (uint8)FleshRed) : (uint8)0;
			});
		}

		V3 Spline(const V3* Q, int32 N, float T)      // passa per tutti i punti (come `spline` dei modelli)
		{
			const int32 i = FMath::Clamp(FMath::FloorToInt(T), 0, N - 2); const float t = T - i; const V3 A = Q[FMath::Max(i - 1, 0)], B = Q[i], C = Q[i + 1], D = Q[FMath::Min(i + 2, N - 1)];
			return (B * 2.f + (C - A) * t + (A * 2.f - B * 5.f + C * 4.f - D) * (t * t) + (B * 3.f - A - C * 3.f + D) * (t * t * t)) * 0.5f;
		}
		void MouthPalace(FSculptor& S, const FPalette& P, bool bAlive)
		{
			// IL TERMITAIO: un cono enorme fra altri otto, la porta e' una bocca coi denti, dentro la sala della covata
			S.Turned(0.f, 0.f, 52.f, -12.f, 1.f, [&](const V3& L, float D, float A) -> uint8 { return D > 50.f + 1.8f * FMath::Sin(A * 9.f) ? (uint8)0 : (FMath::Abs(FMath::Sin(A * 5.f + D * 0.16f)) < 0.05f && L.Z > 0.f ? P.Glow : (L.Z > 0.f ? P.Floor2 : P.Alt)); });
			for (int32 k = 0; k < 6; ++k)      // tre per lato: davanti e dietro si passa
			{
				const float A = 0.84f + (k % 3) * (PI - 1.68f) * 0.5f + (k > 2 ? PI : 0.f);
				Mound(S, P, FCone{ FMath::Cos(A) * 41.4f, FMath::Sin(A) * 41.4f, 8.8f + (k % 3) * 0.2f, 30.f + 6.f * ((k * 5) % 4), A }, { 0.f }, bAlive);
			}
			const FCone C{ 0.f, 0.f, 26.f, 98.f };
			FDrum D; D.R = 30.f; D.Z0 = -2.f; D.Z1 = C.H; D.Th = 3.f; D.Floors = { 0.f, 27.f, 43.f, 58.f }; D.DoorHalf = 8.5f; D.DoorH = 15.f; D.DoorB = PI; D.StairW = 4.2f; D.StairA = 0.36f; D.Arc = 3.f; D.Step = P.Alt; D.Floor = P.Floor2;
			Drum(S, D, [&](float Z, float A) { return ConeR(C, FMath::Max(Z, 0.f), A); }, [&](const V3& L, float, float A) { return ConeSkin(P, C, L, A, bAlive); });
			for (int32 k = 0; k < 3; ++k) { const float A = k * 2.09f; S.Cap(V3(0.f, 0.f, C.H * 0.92f), V3(FMath::Cos(A) * C.R * 0.24f, FMath::Sin(A) * C.R * 0.24f, C.H * (1.10f + 0.04f * k)), 2.4f, 1.1f, k & 1 ? P.Alt : P.Trim); }
			// la bocca: le labbra che si stringono in avanti. Due, una davanti e una dietro
			FSculptor Rear{ S.St, S.O, (S.Turn + 2) & 3, S.Seed, S.Round, S.Holes };
			for (FSculptor* Face : { &S, &Rear })
			{
			FSculptor& M = *Face;
			M.Vol(V3(20.f, -14.f, 0.f), V3(35.f, 14.f, 24.f), [&](const V3& L) -> uint8
			{
				if (L.Z < 1.f || L.X > 34.2f) { return 0; }
				const float F = FMath::Clamp((L.X - 27.f) / 5.6f, 0.f, 1.f), G = FMath::Clamp((L.X - 32.6f) / 2.f, 0.f, 1.f), Oy = 12.7f - 2.5f * F - 1.5f * G, Oz = 20.7f - 3.f * F - 1.9f * G;
				if (Round2(L.Y / 8.5f, (L.Z - 1.f) / 15.5f) < 1.f) { return FSculptor::Dig; }
				const float K = Round2(L.Y / Oy, (L.Z - 1.f) / Oz);
				return K < 1.f ? (K < 0.82f || L.X > 32.f ? (uint8)FleshRed : P.Trim) : (uint8)0;
			});
			for (int32 f = 0; f < 3; ++f)      // tre file di denti: quelli di mezzo restano sopra le teste
			{
				const int32 Nt = 13 - f; const float X = 32.6f - 3.3f * f, L0 = f == 0 ? 5.f : (f == 1 ? 3.9f : 3.f), K0 = f == 0 ? 1.02f : 1.f;
				for (int32 i = 0; i < Nt; ++i)
				{
					const float A = 0.1570796f + (PI - 0.3141593f) * (i + (f == 1 ? 0.5f : 0.f)) / (Nt - 1.f + (f == 1 ? 1.f : 0.f)); const V3 O(X, 8.4f * K0 * FMath::Cos(A), 1.f + 15.4f * K0 * FMath::Sin(A)), Q(0.16f, -FMath::Cos(A), -0.25f - 1.1f * FMath::Sin(A)), Dd = Q * (1.f / Q.Size());
					const float Lim = FMath::Abs(O.Y) < 6.6f ? (O.Z - 6.4f) / FMath::Max(0.2f, -Dd.Z) : 2.f, Ln = FMath::Min(L0 * ((i + f) % 2 ? 0.70f : 1.f), FMath::Max(0.8f, Lim));
					M.Cap(O - Dd * 0.8f, O + Dd * (Ln * 0.72f), 0.85f, 0.7f, Bone);
				}
			}
			for (const float s : { -1.f, 1.f })      // le mandibole
			{
				const V3 J[5] = { V3(25.f, s * 15.4f, 0.f), V3(33.f, s * 17.f, 6.f), V3(39.f, s * 15.6f, 13.f), V3(41.f, s * 10.6f, 18.5f), V3(39.5f, s * 5.2f, 20.2f) };
				for (int32 i = 0; i < 16; ++i) { const float T = i * 0.25f; M.Cap(Spline(J, 5, T), Spline(J, 5, T + 0.25f), T < 2.f ? 1.7f : 1.7f - (T - 2.f) * 0.5f, T < 2.f ? 1.7f : 1.6f - (T - 2.f) * 0.5f, i % 4 == 3 ? P.Alt : (uint8)Chitin); }
			}
			}
			for (int32 i = 0; i < 6; ++i) { const float Y = (i - 2.5f) * 4.2f; const V3 E(24.4f - FMath::Abs(Y) * 0.25f, Y, 26.2f - FMath::Abs(Y) * 0.35f); S.Cap(E - V3(9.f, 0.f, 0.f), E - V3(1.2f, 0.f, 0.f), 2.2f, 2.3f, P.Trim); S.Ell(E, V3(2.f, 2.f, 2.f), P.Glow); }
			// la sala: colonne di resina e la vasca della covata in fondo
			for (const float A : { -1.75f, -0.85f, 0.85f, 1.75f }) { S.CapFn(V3(FMath::Cos(A) * 8.4f, FMath::Sin(A) * 8.4f, 0.f), V3(FMath::Cos(A) * 7.8f, FMath::Sin(A) * 7.8f, 28.f), 1.6f, 1.6f, [&](const V3& L, float) { return Fm(L.Z, 7.f) < 1.4f ? P.Trim : P.Alt; }); }
			S.Turned(-5.f, 0.f, 5.4f, 0.f, 3.f, [&](const V3& L, float Ds, float) -> uint8 { return Ds > 4.2f ? P.Trim : (L.Z < 2.f ? P.Glow : (uint8)0); });
		}
	}

	/** I Fnord costruiscono con terra impastata e resina, non con le ossa: scuro, e la chitina solo sui labbri. */
	static FPalette TownPalette(FPalette P, uint8 Style)
	{
		if (Style == 2) { P.Main = Dirt; P.Alt = DarkRock; P.Trim = Chitin; P.Floor = Bark; P.Floor2 = Bark; }
		if (Style == 0) { P.Main = RustMetal; P.Alt = ScrapWall; P.Trim = Steel; }
		return P;
	}

	void TownBlocks(FSculptor& S, const FPalette& InP, uint8 Style, int32 K, bool bAlive)
	{
		const FPalette P = TownPalette(InP, Style);
		if (Style == 0) { switch (K) { case -1: PowerPalace(S, P, bAlive); break; case 0: Boiler(S, P, bAlive); break; case 1: Locomotive(S, P, bAlive); break; case 2: Stack(S, P, bAlive); break; default: Row(S, P, bAlive); break; } }
		else if (Style == 1) { switch (K) { case -1: AngelPalace(S, P, bAlive); break; case 0: BellHouse(S, P, bAlive); break; case 1: ThreeBells(S, P, bAlive); break; case 2: ChaliceHouse(S, P, bAlive); break; default: Campanile(S, P, bAlive); break; } }
		else { switch (K) { case -1: MouthPalace(S, P, bAlive); break; case 0: ConeHouse(S, P, bAlive); break; case 1: ThreeCones(S, P, bAlive); break; case 2: Terraced(S, P, bAlive); break; default: TwinTunnel(S, P, bAlive); break; } }
	}
	/** La casa K (0..3) dello stile: al centro del lotto, la porta verso +X. */
	void StampTownHouse(FSculptor& S, const FPalette& P, float, uint8 Style, int32 K, bool bAlive)
	{
		EyeTown::Mark(Style, FMath::Clamp(K, 0, 3), S.O, S.Turn);
		TownBlocks(S, P, Style, FMath::Clamp(K, 0, 3), bAlive);
	}
	/** Il palazzo dello stile: due lotti per due (raggio 53 blocchi), la porta verso +X. */
	void StampPalace(FSculptor& S, const FPalette& P, float, uint8 Style, bool bAlive)
	{
		EyeTown::Mark(Style, -1, S.O, S.Turn);
		TownBlocks(S, P, Style, -1, bAlive);
	}
	/** Quanto e' alto (blocchi): la casa K, o il palazzo (K = -1). */
	int32 TownHeight(uint8 Style, int32 K)
	{
		static const int32 H[3][5] = { { 79, 53, 43, 59, 55 }, { 116, 61, 54, 56, 76 }, { 119, 62, 55, 67, 51 } };
		return H[FMath::Min<int32>(Style, 2)][FMath::Clamp(K + 1, 0, 4)];
	}
}
