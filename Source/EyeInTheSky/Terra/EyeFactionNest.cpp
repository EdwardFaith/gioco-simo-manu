// EYE IN THE SKY - (Claude delle costruzioni) IL NIDO DEI FNORD (scelto da Simo: il grande insetto).
//
//   LA CASERMA E' UN INSETTO accucciato: pancia di carne ad anelli di chitina, sei zampe piantate a terra, aculei sul dorso
//   DAVANTI   si entra dalla bocca, sotto i denti; dentro c'e' la gola, con le uova ai lati
//   IN FONDO  nella pancia, su un rialzo di carne, la regina madre: e' il cuore (modello, EyeBaseHeart)
//   SOPRA     due rampe ai fianchi della regina portano al soppalco dove dormono i soldati (non nel fortino, che e' basso)
//   ANGOLI    quattro steli di carne con le torrette
#include "Terra/EyeHallKit.h"

namespace EyeHalls
{
	using namespace EyeTerra;
	using EyeBase::FPlan;

	FNestDim::FNestDim(int32 Size)
	{
		using namespace EyeBase;
		const bool bFort = Size == SmallFort, bBig = Size == Palace;
		H = bFort ? 15 : (bBig ? 26 : 19);
		High = bFort ? 17.f : (bBig ? 29.f : (Size == SmallPalace ? 24.f : 23.f));
		Wm = H * 0.72f;
		Door = bFort ? 3 : (bBig ? 5 : 4);
		K = bFort ? 0.55f : (bBig ? 1.05f : (Size == SmallPalace ? 0.8f : 0.75f));
		Rise = bFort ? 3 : (bBig ? 1 : 2);
		Xb = -H + 1.f;
		Xf = H - 2.f;
		Qx = Xb + 3.f + 13.2f * K;
		Egg = bFort ? 4.f : (bBig ? 7.f : 5.f);
		Loft = bFort ? 0 : 8;
		X2 = FMath::RoundToInt(Qx + 11.f * K) + 1;
		Ramp = FMath::CeilToInt(4.4f * K) + (bBig ? 5 : 3);
	}
	float FNestDim::Wide(float X) const
	{
		const float S = FMath::Clamp((X - Xb) / (Xf - Xb), 0.f, 1.f);
		return S < 0.35f ? FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((0.35f - S) / 0.35f))) : 1.f - 0.42f * FMath::Pow((S - 0.35f) / 0.65f, 1.6f);
	}
	bool FNestDim::Within(float X, float Y, float Z, float In) const
	{
		if (X < Xb + In || X > Xf - FMath::Max(0.f, In)) { return false; }
		const float F = Wide(In > 0.f ? FMath::Max(Xb, X - In * 0.5f) : X), W = Wm * F - In, T = High * F - In;
		return W > 0.5f && T > 0.5f && FMath::Pow(FMath::Abs(Y) / W, 2.9f) + FMath::Pow(FMath::Max(0.f, Z) / T, 2.9f) < 1.f;
	}

	void NestCradles(int32 Size, TArray<FCradle>& Out)
	{
		Out.Reset();
		const FNestDim D(Size);
		for (int32 x = FMath::CeilToInt(D.Qx + 6.2f * D.K) + 1; x <= D.H - 7; x += 4) { for (int32 S : { -1, 1 }) { Out.Add({ FVector3f(x, S * D.Egg, 0.f), S * -90.f }); } }
	}

	void QueenCells(int32 Size, TArray<FIntVector>& Out)
	{
		const FNestDim D(Size);
		// la forma del modello (Tools/nido_blender.py), in centimetri del modello
		static const float Px[] = { -645.f, -555.f, -385.f, -205.f, -55.f }, Pz[] = { 62.f, 112.f, 200.f, 232.f, 262.f }, Pr[] = { 70.f, 118.f, 196.f, 172.f, 60.f };
		const int32 R = FMath::CeilToInt(4.6f * D.K) + 1, X0 = FMath::FloorToInt(D.Qx - 13.4f * D.K), X1 = FMath::CeilToInt(D.Qx + 4.f * D.K);
		for (int32 z = 0; z < FMath::CeilToInt(11.f * D.K); ++z) for (int32 y = -R; y < R; ++y) for (int32 x = X0; x <= X1; ++x)
		{
			const FVector3f Q = FVector3f(x + 0.5f - D.Qx, y + 0.5f, z + 0.5f) * (50.f / D.K);
			bool bIn = false;
			if (Q.X > Px[0] - 20.f && Q.X < Px[4])
			{
				int32 k = 0;
				while (k < 3 && Q.X > Px[k + 1]) { ++k; }
				const float T = FMath::Clamp((Q.X - Px[k]) / (Px[k + 1] - Px[k]), 0.f, 1.f), Cz = FMath::Lerp(Pz[k], Pz[k + 1], T), Rr = FMath::Lerp(Pr[k], Pr[k + 1], T);
				bIn = FMath::Square(Q.Y) + FMath::Square(Q.Z - Cz) < FMath::Square(Rr) || (Q.Z < Cz && Q.X > -560.f && FMath::Abs(Q.Y) < Rr * 0.45f);
			}
			bIn |= Q.Z < 270.f && FMath::Sqrt(Q.X * Q.X + Q.Y * Q.Y) < 98.f;
			bIn |= FVector3f((Q.X + 4.f) / 96.f, Q.Y / 100.f, (Q.Z - 318.f) / 104.f).SizeSquared() < 1.f;
			bIn |= FVector3f((Q.X - 85.f) / 105.f, Q.Y / 60.f, (Q.Z - 470.f) / 72.f).SizeSquared() < 1.f;
			if (bIn) { Out.Add(FIntVector(x, y, z + D.Rise)); }
		}
	}

	namespace
	{
		struct FNest : FKit
		{
			const FNestDim D;
			const int32 Size;
			FNest(FPlan& In, int32 InSize) : FKit(In), D(InSize), Size(InSize) {}

			static uint8 Meat(int32 X, int32 Y, int32 Z) { return Rnd(FMath::FloorToInt(X / 3.f) + Z / 2 * 31, FMath::FloorToInt(Y / 3.f), 11) < 0.22f ? (uint8)Flesh : (uint8)FleshRed; }   // (niente FleshDark sparso: da solo diventa un ramo tondo che buca la veste)
			bool Inside(int32 X, int32 Y, int32 Z) const { return D.Within(X + 0.5f, Y + 0.5f, Z + 0.5f, 2.f); }
			int32 Phase(int32 X) const { return ((X + D.H) % 6 + 6) % 6; }
			void Line(const FVector3f& A, const FVector3f& B, float R0, float R1, uint8 T)
			{
				const int32 N = FMath::Max(1, FMath::CeilToInt(FVector3f::Dist(A, B) * 2.f)), Ri = FMath::CeilToInt(FMath::Max(R0, R1)) + 1;
				for (int32 i = 0; i <= N; ++i)
				{
					const FVector3f O = FMath::Lerp(A, B, i / (float)N);
					const float R = FMath::Lerp(R0, R1, i / (float)N);
					const FIntVector C(FMath::FloorToInt(O.X), FMath::FloorToInt(O.Y), FMath::FloorToInt(O.Z));
					for (int32 z = -Ri; z <= Ri; ++z) for (int32 y = -Ri; y <= Ri; ++y) for (int32 x = -Ri; x <= Ri; ++x)
					{
						const int32 X = C.X + x, Y = C.Y + y, Z = C.Z + z;
						if ((FVector3f(X + 0.5f, Y + 0.5f, Z + 0.5f) - O).Size() <= R && P.Get(X, Y, Z) == 0 && !Inside(X, Y, Z)) { Set(X, Y, Z, T); }
					}
				}
			}

			void Ground()
			{
				for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
				{
					const bool bIn = D.Within(x + 0.5f, y + 0.5f, 0.5f, 0.f), bWay = x > 0 && FMath::Abs(y + 0.5f) < D.Door;
					Pad(x, y, bIn ? (bWay ? (uint8)FleshRed : (uint8)FleshDark) : (bWay ? (uint8)FleshDark : (Rnd(x / 2, y / 2, 5) < 0.3f ? (uint8)FleshDark : (uint8)Dirt)));
				}
			}

			void Body()
			{
				const int32 W = D.H;
				for (int32 z = 0; z < FMath::CeilToInt(D.High) + 2; ++z) for (int32 y = -W; y < W; ++y) for (int32 x = -W; x < W; ++x)
				{
					if (Inside(x, y, z)) { continue; }
					const float X = x + 0.5f, Y = y + 0.5f, Z = z + 0.5f, Up = Z / (D.High * FMath::Max(0.2f, D.Wide(X)));
					const int32 Ph = Phase(x);
					const bool bRib = Ph < 2 && Up > 0.2f && X < D.Xf - 1.f;
					if (!D.Within(X, Y, Z, 0.f)) { continue; }
					uint8 T = Meat(x, y, z);
					if (bRib) { T = D.Within(X, Y, Z, 1.f) ? Meat(x, y, z) : (uint8)Chitin; }   // fuori l'anello lucido (la costola di dentro e' della veste)
					else if ((Ph == 3 || Ph == 4) && Up < 0.72f && X < D.Xf - 3.f && X > D.Xb + 5.f && ((z >= 4 && z < 6) || (D.Loft && z >= D.Loft + 3 && z < D.Loft + 5))) { T = EggGlow; }
					Set(x, y, z, T);
				}
				// gli aculei sul dorso, uno per anello
				for (int32 x = -D.H + 6; x < D.H - 6; ++x)
				{
					if (Phase(x) != 0) { continue; }
					const float T = D.High * D.Wide(x + 1.f);
					Line(FVector3f(x + 1.f, 0.f, T - 0.5f), FVector3f(x - 1.5f, 0.f, T + 4.f), 0.9f, 0.45f, BoneWall);
				}
			}

			void Legs()
			{
				for (int32 S : { -1, 1 }) for (int32 i = -1; i <= 1; ++i)
				{
					const float X = i * D.H * 0.34f - 1.f, F = D.Wide(X);
					const FVector3f A(X, S * D.Wm * F * 0.86f, D.High * F * 0.5f), Knee(X + i * 1.5f, S * (D.H - 2.6f), D.High * 0.80f), Foot(X + i * 2.5f, S * (D.H - 1.6f), 0.f);
					Line(A, Knee, 1.1f, 1.f, Chitin);
					Line(Knee, Foot, 1.15f, 0.95f, Chitin);
					Line(Knee, Knee + FVector3f(0.f, S * 0.6f, 3.f), 0.8f, 0.45f, BoneWall);
				}
			}

			void Stalks()
			{
				const int32 Cs = Size == EyeBase::Palace ? 5 : 4, C = D.H - Cs, Top = FMath::RoundToInt(D.High * 0.6f);
				for (int32 Sx : { -1, 1 }) for (int32 Sy : { -1, 1 })
				for (int32 y = Sy * C - Cs; y < Sy * C + Cs; ++y) for (int32 x = Sx * C - Cs; x < Sx * C + Cs; ++x)
				{
					const float Dx = x + 0.5f - Sx * C, Dy = y + 0.5f - Sy * C, L = FMath::Sqrt(Dx * Dx + Dy * Dy);
					for (int32 z = 0; z <= Top; ++z)
					{
						const float R = FMath::Min(z >= Top - 3 ? 2.7f + 0.5f * (z - Top + 4) : 2.8f + 0.3f * FMath::Sin(z * 1.05f) + (z == 0 ? 0.9f : 0.f), 4.f) * Cs / 4.f;
						if (z == Top ? L < Cs * 1.25f : L < R) { if (P.Get(x, y, z) == 0 && !Inside(x, y, z)) { Set(x, y, z, z == Top || z % 6 == 5 ? (uint8)Chitin : Meat(x, y, z)); } }
					}
				}
			}

			void Mouth()
			{
				const int32 Xf = FMath::FloorToInt(D.Xf);
				const float W = D.Door + 0.5f, T = 7.5f;
				// il varco
				for (int32 x = Xf - 3; x <= Xf + 1; ++x) for (int32 y = -D.H; y < D.H; ++y) for (int32 z = 0; z < 12; ++z)
				{
					const float E = FMath::Square((y + 0.5f) / W) + FMath::Square((z + 0.5f) / T);
					if (E < 1.f) { Set(x, y, z, 0); }
					else if (x >= Xf - 1 && E < 1.75f) { Set(x, y, z, x > Xf ? (uint8)FleshRed : Meat(x, y, z)); }   // il labbro
				}
				// i denti: pendono, ma sotto ci si passa in piedi
				for (int32 y = -D.Door; y < D.Door; ++y)
				{
					const int32 Top = FMath::FloorToInt(T * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square((y + 0.5f) / W))));
					if (y & 1) { for (int32 z = 5; z <= Top; ++z) { if (P.Get(Xf, y, z) == 0) { Set(Xf, y, z, HiddenHull); } } }
				}
				const float Km = W / 4.5f;   // (largo come la bocca della veste)
				for (int32 S : { -1, 1 })
				{
					Line(FVector3f(D.Xf, S * 7.8f * Km, 0.f), FVector3f(D.H - 0.6f, S * 7.9f * Km, 5.f), 0.8f, 0.7f, HiddenHull);   // (si vedono le mandibole della veste)
					Line(FVector3f(D.H - 0.6f, S * 7.9f * Km, 5.f), FVector3f(D.H + 0.6f, S * 5.4f * Km, 9.f), 0.7f, 0.45f, HiddenHull);
					// gli occhi, sopra la bocca
					for (int32 i = 0; i < 3; ++i) { const int32 Y = Side(S, 1 + 2 * i), Z = 11 - i; for (int32 x = D.H; x > 0; --x) { if (P.Get(x, Y, Z) != 0) { Set(x, Y, Z, EggGlow); Set(x, Y, Z - 1, EggGlow); break; } } }
				}
			}

			/** Il rialzo della regina: carne, con un gradino tutto attorno. */
			void Dais()
			{
				const float W = 4.4f * D.K + 1.f;
				for (int32 z = 0; z < D.Rise; ++z)
				{
					const float M = D.Rise - 1 - z;
					for (int32 y = -D.H; y < D.H; ++y) for (int32 x = -D.H; x <= FMath::CeilToInt(D.Qx + 2.8f * D.K + M); ++x) { if (Inside(x, y, z) && FMath::Abs(y + 0.5f) < W + M && x + 0.5f < D.Qx + 2.8f * D.K + M) { Set(x, y, z, Meat(x, y, z)); } }
				}
			}

			void LoftFloor()
			{
				if (!D.Loft) { return; }
				const int32 Z = D.Loft;
				int32 X3 = D.X2;
				while (Inside(X3 + 1, 4, Z + 4)) { ++X3; }
				for (int32 y = -D.H; y < D.H; ++y) for (int32 x = D.X2; x <= X3; ++x)
				{
					if (!Inside(x, y, Z - 1)) { continue; }
					Set(x, y, Z - 1, FleshDark);
					const bool bRamp = y >= Side(-1, D.Ramp + 2) && (y >= D.Ramp - 1 || y <= Side(-1, D.Ramp - 1));
					if ((x == X3 || (x == D.X2 && !bRamp)) && Inside(x, y, Z)) { Set(x, y, Z, BoneWall); if (y & 1) { Set(x, y, Z + 1, HiddenHull); } }
				}
				for (int32 i = 0; i < Z; ++i) for (int32 S : { -1, 1 }) for (int32 k = 0; k < 3; ++k)
				{
					const int32 x = D.X2 - Z + i, y = Side(S, D.Ramp + k);
					for (int32 z = FMath::Max(0, i - 3); z <= i; ++z) { if (Inside(x, y, z)) { Set(x, y, z, z == i ? (uint8)Chitin : Meat(x, y, z)); } }
				}
				for (int32 S : { -1, 1 }) { const float A = S * D.Ramp, B = S * (D.Ramp + 3.f); Taken.Add({ FBox2f(FVector2f(D.X2 - Z - 3.f, FMath::Min(A, B)), FVector2f(D.X2 + 3.5f, FMath::Max(A, B))), 0, Z + 5 }); }
				Taken.Add({ FBox2f(FVector2f((float)D.X2, (float)-D.H), FVector2f(D.X2 + 3.5f, (float)D.H)), Z, Z + 5 });   // in cima alle rampe si passa
			}

			void Furnish()
			{
				using namespace EyeBase;
				TArray<FCradle> Cr;
				NestCradles(Size, Cr);
				for (const FCradle& C : Cr) { Taken.Add({ FBox2f(FVector2f(C.At.X - 2.2f, FMath::Min(0.f, C.At.Y - 2.2f)), FVector2f(C.At.X + 2.2f, FMath::Max(0.f, C.At.Y + 2.2f))), 0, 5 }); }   // l'uovo aperto, e davanti chi ne esce
				Taken.Add({ FBox2f(FVector2f(-D.H, -4.4f * D.K - 1.5f), FVector2f(D.Qx + 6.f * D.K, 4.4f * D.K + 1.5f)), 0, 40 });   // la regina e le sue braccia
				Taken.Add({ FBox2f(FVector2f(D.Qx, -2.6f), FVector2f((float)D.H, 2.6f)), 0, 6 });                                       // la gola resta libera
				// contro la parete curva: si prova da fuori verso dentro finche' entra
				auto Wall = [&](uint8 Kind, float X, int32 S, int32 Z)
				{
					const FVector3f E = PropSize(Kind);
					// (a terra, se li' non c'e' posto, si cerca un po' piu' avanti o piu' indietro lungo la parete)
					for (int32 k = 0; k < (Z ? 1 : 25); ++k)
					{
						const float Xk = X + (k & 1 ? 1 : -1) * ((k + 1) / 2);
						for (float Y = D.Wm - 2.f - E.X; Y > (Z ? 2.6f : D.Wm * 0.45f) + E.X; Y -= 0.25f) { if (Prop(Kind, Xk, S * Y, Z, S > 0 ? -90.f : 90.f)) { return; } }
					}
				};
				const float Xe = Cr.Num() ? Cr[0].At.X : 0.f;
				Wall(Rack, Xe + 2.f, -1, 0); Wall(MedBed, Xe + 2.f, 1, 0); Wall(Rack, Xe + 6.f, -1, 0); Wall(Cabinet, Xe + 6.f, 1, 0);
				if (!D.Loft) { Wall(Locker, Xe - 2.f, 1, 0); Wall(Sleep, D.Qx - 2.f, 1, 0); Wall(Sleep, D.Qx - 2.f, -1, 0); return; }
				for (float x = D.X2 + 4.8f; x < D.H - 3.f; x += 2.3f) { for (int32 S : { -1, 1 }) { Wall(Sleep, x, S, D.Loft); } }   // celle una accanto all'altra: un favo
				for (int32 S : { -1, 1 }) { Wall(Locker, Xe - 3.f, S, 0); }
			}

			void Lamps()
			{
				const float Y = 4.4f * D.K + 1.6f;
				for (int32 S : { -1, 1 }) { P.Lights.Add(FVector3f(D.Qx - 3.f, S * Y, 6.5f)); }
				P.Lights.Add(FVector3f(D.H - 7.f, 0.f, 5.8f));
				P.Lights.Add(FVector3f(D.Qx + 8.f * D.K, 0.f, 5.8f));
				if (D.Loft) { P.Lights.Add(FVector3f(D.X2 + 4.f, 0.f, D.Loft + 4.5f)); }
			}
		};
	}

	void BuildNest(FPlan& P, int32 Size)
	{
		FNest T(P, Size);
		const FNestDim& D = T.D;
		T.Start(D.H, FMath::CeilToInt(D.High) + 14, 2);
		T.Ground();
		T.Body();
		T.Stalks();
		T.Legs();
		T.Mouth();
		T.Dais();
		T.LoftFloor();
		T.Furnish();
		TArray<FIntVector> In;
		QueenCells(Size, In);
		for (const FIntVector& V : In) { if (P.Get(V.X, V.Y, V.Z) == 0) { T.Set(V.X, V.Y, V.Z, HiddenHull); } }
		TArray<FCradle> Cr;
		NestCradles(Size, Cr);
		for (const FCradle& C : Cr) { CradleCells(2, C, In); for (const FIntVector& V : In) { T.Set(V.X, V.Y, V.Z, HiddenHull); } }
		T.Lamps();
		EyeBase::PlaceTurrets(P, 2, Size, Chitin, BoneWall);
		const int32 Cut = T.Prune();
		P.HallHalf = 3;
		P.HallX0 = FMath::CeilToInt(D.Qx + 6.f * D.K);
		P.HallX1 = D.H - 3;
		UE_LOG(LogTemp, Display, TEXT("EyeNido: misura %d, blocchi %d, tolti perche' per aria %d, mobili %d, uova %d"), Size, P.Solid.Num(), Cut, P.Props.Num(), Cr.Num());
	}

	int32 CheckNest(const FPlan& P, int32 Size, const TBitArray<>& Seen)
	{
		int32 Bad = 0;
		auto Say = [&](bool bOk, const FString& M) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeNido: misura %d %s %s"), Size, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
		const FNestDim D(Size);
		auto Reached = [&](float X, float Y, int32 Z, int32 R) { for (int32 y = -R; y <= R; ++y) for (int32 x = -R; x <= R; ++x) { const FIntVector C(FMath::FloorToInt(X) + x, FMath::FloorToInt(Y) + y, Z); if (P.In(C.X, C.Y, C.Z) && Seen[P.Id(C.X, C.Y, C.Z)]) { return true; } } return false; };
		Say(Reached(D.H - 6.f, -1.f, 0, 1), TEXT("si entra dalla bocca"));
		Say(Reached(D.Qx + 6.5f * D.K, -1.f, 0, 1), TEXT("si arriva davanti alla regina"));
		for (int32 S : { -1, 1 })
		{
			bool bSide = false;
			for (int32 z = 0; z <= D.Rise; ++z) { bSide |= Reached(D.Qx - 5.f * D.K, S * (4.4f * D.K + 2.5f), z, 2); }
			Say(bSide, FString::Printf(TEXT("si passa di fianco alla regina, lato %d"), S));
			if (D.Loft) { Say(Reached(D.X2 + 2.f, S * (D.Ramp + 1.f), D.Loft, 1), FString::Printf(TEXT("la rampa porta al soppalco, lato %d"), S)); }
		}
		TArray<FCradle> Cr;
		NestCradles(Size, Cr);
		for (const FCradle& C : Cr) { Say(Reached(C.At.X, C.At.Y - FMath::Sign(C.At.Y) * 3.f, 0, 1), FString::Printf(TEXT("si arriva davanti all'uovo %.0f %.0f"), C.At.X, C.At.Y)); }
		// le braccia e la corona della regina si muovono: li' non ci devono essere blocchi
		int32 Hit = 0;
		for (int32 I : P.Solid)
		{
			if (P.Cells[I] == HiddenHull) { continue; }
			const FIntVector V = P.Cell(I);
			const FVector3f Q = (FVector3f(V.X + 0.5f, V.Y + 0.5f, V.Z + 0.5f) - FVector3f(D.Qx, 0.f, (float)D.Rise)) / D.K;
			Hit += Q.X > -4.5f && Q.X < 6.f && FMath::Abs(Q.Y) < 5.4f && Q.Z > 6.f && Q.Z < 12.f && Q.X + FMath::Abs(Q.Y) * 0.6f < 7.f;
			Hit += Q.X > -3.8f && Q.X < 1.f && FMath::Abs(Q.Y) < 1.6f && Q.Z >= 12.f && Q.Z < 15.f;
		}
		Say(Hit == 0, FString::Printf(TEXT("la regina si muove senza toccare niente: %d blocchi in mezzo"), Hit));
		return Bad;
	}
}
