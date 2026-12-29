// EYE IN THE SKY - (Claude delle costruzioni) IL TEMPIO DELL'AUREOLA DEI FEDELI (scelto da Simo: tre anelli con gli occhi).
//
//   AGLI ANGOLI  quattro colonne altissime; sui capitelli stanno le torrette
//   DAVANTI      la scalinata larga: sale dentro la sala
//   IN ALTO      la sala rotonda con le statue vuote sui piedistalli, la cupola, e fuori il ballatoio che porta ai capitelli
//   A TERRA      la piazza coperta e, dietro, la cella tonda: branda, armeria, infermeria
//   IL CUORE     i tre anelli attorno alla cupola (modelli, EyeBaseHeart): stesso centro e raggi diversi, girando non si toccano mai
#include "Terra/EyeHallKit.h"

namespace EyeHalls
{
	using namespace EyeTerra;
	using EyeBase::FPlan;

	FTempleDim::FTempleDim(int32 Size)
	{
		using namespace EyeBase;
		const bool bFort = Size == SmallFort, bBig = Size == Palace;
		H = bFort ? 15 : (bBig ? 26 : 19);
		Fl = bFort ? 14 : (bBig ? 20 : (Size == SmallPalace ? 18 : 16));
		High = bFort ? 8 : (bBig ? 12 : 9);
		Sw = bFort ? 4 : (bBig ? 8 : 6);
		Xt = H - 1 - Fl;
		Cap = bBig ? 6 : 4;
		R = bFort ? 9.6f : (bBig ? 19.6f : 13.f);
		Rc = bFort ? 5.6f : (bBig ? 10.f : 7.f);
		Xc = -H + 3.f + Rc;
		Bays = 12;
	}

	void TempleCradles(int32 Size, TArray<FCradle>& Out)
	{
		Out.Reset();
		const FTempleDim D(Size);
		const bool bBig = Size == EyeBase::Palace;
		const TArray<float> At = Size == EyeBase::SmallFort ? TArray<float>{ 115.f, 180.f, 245.f } : (bBig ? TArray<float>{ 66.f, 90.f, 114.f, 163.f, 197.f, 246.f, 270.f, 294.f } : TArray<float>{ 97.f, 166.f, 194.f, 263.f });   // mai davanti alle porte del ballatoio (45, 135, 225, 315)
		for (float A : At)
		{
			const float T = FMath::DegreesToRadians(A), L = D.R - 4.6f;
			Out.Add({ FVector3f(FMath::RoundToFloat(L * FMath::Cos(T)), FMath::RoundToFloat(L * FMath::Sin(T)), (float)(D.Fl + 1)), (float)FRotator::NormalizeAxis(A + 180.f) });
		}
	}

	namespace
	{
		struct FTemple : FKit
		{
			const FTempleDim D;
			FTemple(FPlan& In, int32 Size) : FKit(In), D(Size) {}

			/** Marmo venato: chiaro sopra, piu' scuro negli zoccoli. */
			static uint8 Stone(int32 U, int32 Z) { return Rnd(FMath::FloorToInt(U / 3.f), Z / 2, 7) < 0.1f ? (uint8)MarbleGold : (uint8)Marble; }
			static float Len(int32 X, int32 Y) { return FMath::Sqrt(FMath::Square(X + 0.5f) + FMath::Square(Y + 0.5f)); }
			/** Dove siamo dentro la campata, -15..15 gradi: 0 in mezzo. */
			static float Bay(int32 X, int32 Y, int32& K)
			{
				const float A = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Y + 0.5f, X + 0.5f)) + 360.f, 360.f);
				K = FMath::FloorToInt(A / 30.f);
				return A - K * 30.f - 15.f;
			}
			/** Le campate con la porta sul ballatoio: quelle verso i quattro angoli. Le statue stanno alla larga (TempleCradles). */
			static bool Door(int32 K) { return K % 3 == 1; }
			bool Well(int32 X, int32 Y) const { return X > D.Xt && X < D.Xt + 9 && Y >= -D.Sw && Y < D.Sw; }

			void Ground()
			{
				for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
				{
					const float L = Len(x, y);
					uint8 T = ((FloorDiv(x, 3) + FloorDiv(y, 3)) & 1) ? Marble : Concrete;
					if (FMath::Abs(L - D.R) < 0.6f || FMath::Abs(L - D.R * 0.5f) < 0.6f) { T = MarbleGold; }
					if (FMath::Max(FMath::Abs(x + 0.5f), FMath::Abs(y + 0.5f)) > D.H) { T = Concrete; }
					Pad(x, y, T);
				}
			}

			void Columns()
			{
				const int32 C = D.H - D.Cap, Top = D.Fl - 1;
				const float Rb = D.Cap * 0.8f;   // (in proporzione: sotto la colonna scolpita di EyeHallDress)
				for (int32 Sx : { -1, 1 }) for (int32 Sy : { -1, 1 })
				for (int32 y = Sy * C - D.Cap; y < Sy * C + D.Cap; ++y) for (int32 x = Sx * C - D.Cap; x < Sx * C + D.Cap; ++x)
				{
					const float Dx = x + 0.5f - Sx * C, Dy = y + 0.5f - Sy * C, L = FMath::Sqrt(Dx * Dx + Dy * Dy), Sq = FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy));
					for (int32 z = 0; z <= Top; ++z)
					{
						const float T = z / (float)Top;
						const bool bShaft = L < Rb * (1.f - 0.14f * T);
						const bool bFoot = z == 0 ? Sq < D.Cap : (z <= 2 && L < D.Cap);
						const bool bHead = z >= Top - 3 && z < Top && L < Rb * 0.9f;
						if (z == Top) { Set(x, y, z, Marble); }
						else if (bFoot) { Set(x, y, z, z == 0 ? Marble : MarbleGold); }
						else if (bHead) { Set(x, y, z, z == Top - 1 ? HaloGold : MarbleGold); }
						else if (bShaft) { Set(x, y, z, z % 9 == 8 ? (uint8)MarbleGold : (uint8)Marble); }
					}
				}
			}

			void Stairs()
			{
				for (int32 i = 0; i < D.Fl; ++i)
				{
					const int32 x = D.H - 1 - i;
					Box(x, -D.Sw, FMath::Max(0, i - 1), x, D.Sw - 1, i, i % 4 == 3 ? (uint8)MarbleGold : (uint8)Marble);
					for (int32 S : { -1, 1 })
					{
						// le spalle: piene in basso, a mensola in alto, col bordo d'oro
						Box(x, Side(S, D.Sw), FMath::Max(0, i - 5), x, Side(S, D.Sw), FMath::Min(i + 1, D.Fl - 1), Marble);
						if (i + 2 < D.Fl - 1) { Set(x, Side(S, D.Sw), i + 2, HaloGold); }
					}
				}
				for (int32 S : { -1, 1 }) { Box(D.H - 2, Side(S, D.Sw), 0, D.H - 1, Side(S, D.Sw), 5, Marble); }   // i pilastrini in fondo
				Taken.Add({ FBox2f(FVector2f(D.Xt - 1, -D.Sw - 1), FVector2f(D.H, D.Sw + 1)), 0, D.Fl + 5 });
			}

			void Hall()
			{
				const int32 F = D.Fl, W = D.H + 1;
				const float Out = D.R + 2.3f;
				for (int32 y = -W; y < W; ++y) for (int32 x = -W; x < W; ++x)
				{
					const float L = Len(x, y);
					int32 K = 0;
					const float A = Bay(x, y, K);
					if (L < Out && !Well(x, y))
					{
						const bool bLine = FMath::Abs(L - (D.R - 4.6f)) < 0.5f || FMath::Abs(L - 2.6f) < 0.5f;
						Set(x, y, F - 1, bLine ? (uint8)MarbleGold : (L < D.R - 1.5f ? (((FloorDiv(x, 2) + FloorDiv(y, 2)) & 1) ? (uint8)MarbleOld : (uint8)ConcreteDark) : (uint8)Marble));
						if (L < Out - 0.9f && P.Get(x, y, F - 2) == 0 && !(x >= D.Xt && x < D.H && y >= -D.Sw - 1 && y <= D.Sw)) { Set(x, y, F - 2, L > Out - 2.f ? (uint8)HaloGold : (uint8)Marble); }
					}
					// il parapetto del ballatoio, aperto verso i capitelli
					if (L >= Out - 1.f && L < Out && FMath::Abs(FMath::Abs(FMath::Abs(x + 0.5f) - FMath::Abs(y + 0.5f))) > D.Cap) { Set(x, y, F, HiddenHull); Set(x, y, F + 1, HiddenHull); }   // (si vede la balaustra scolpita di EyeHallDress; questi fermano e si rompono)
					// il muro con le finestre alte; verso gli angoli, le porte
					if (L >= D.R - 1.5f && L < D.R)
					{
						for (int32 z = F; z < F + D.High; ++z)
						{
							const int32 q = z - F;
							const float Open = L * FMath::Sin(FMath::DegreesToRadians(FMath::Abs(A)));   // quanto siamo lontani dal centro della campata
							uint8 T = Stone(K * 40 + FMath::RoundToInt(A), z);
							if (Door(K))
							{
								// il buco e' quello dell'arco scolpito (VT_BaiaPorta), che cresce con la sala
								const float Ko = FMath::Max(1.f, D.R / 13.f), Oy = Open / Ko, Qz = (q + 0.5f) * 10.f / (D.High + 1);
								if (Oy < 1.7f && Qz < 3.9f + FMath::Sqrt(FMath::Max(0.f, 2.9f - Oy * Oy))) { T = 0; }
								else if (Oy < 2.6f && Qz < 6.f) { T = MarbleGold; }
							}
							else if (q >= 2 && q < D.High - 2 && Open < 1.6f) { T = WindowLit; }
							if (q == D.High - 1) { T = MarbleGold; }
							if (T == MarbleGold && q < D.High - 1 && L < D.R - 0.75f) { T = MarbleOld; }
							if (T == Marble && L < D.R - 0.75f) { T = q < 2 ? (uint8)ConcreteDark : (uint8)MarbleOld; }   // dentro, marmo antico: piu' scuro
							Set(x, y, z, T);
						}
					}
					// le lesene
					if (L >= D.R && L < D.R + 0.25f && FMath::Abs(A) > 15.f - FMath::RadiansToDegrees(0.9f / D.R)) { for (int32 z = F; z < F + D.High; ++z) { Set(x, y, z, z >= F + D.High - 2 ? HaloGold : Marble); } }
					// il cornicione
					if (L >= D.R - 2.5f && L < D.R + 0.3f) { Set(x, y, F + D.High, L > D.R + 0.2f ? HaloGold : Marble); }
					// la cupola: un guscio, con le costole d'oro e la lanterna
					const float Rd = D.R - 0.4f, Kz = 0.56f;
					for (int32 z = 0; z <= FMath::CeilToInt(Rd * Kz); ++z)
					{
						const float Zk = (z + 0.5f) / Kz, S = FMath::Sqrt(L * L + Zk * Zk);
						if (S < Rd && S >= Rd - 2.1f) { Set(x, y, F + D.High + 1 + z, FMath::Abs(FMath::Abs(A) - 15.f) * L < 40.f && L > 2.5f ? (uint8)HaloGold : (S < Rd - 1.05f ? (uint8)MarbleOld : (uint8)Marble)); }
					}
					const int32 Zt = F + D.High + 1 + FMath::FloorToInt(Rd * Kz);
					if (L < 2.6f) { for (int32 z = Zt - 1; z <= Zt + 1; ++z) { Set(x, y, z, z == Zt + 1 ? HaloGold : Marble); } }
				}
				for (const FCradle& C : Cr()) { const int32 Cx = FMath::RoundToInt(C.At.X), Cy = FMath::RoundToInt(C.At.Y); Box(Cx - 2, Cy - 2, F, Cx + 1, Cy + 1, F, ConcreteDark); Taken.Add({ FBox2f(FVector2f(Cx - 2, Cy - 2), FVector2f(Cx + 2, Cy + 2)), F, F + 6 }); }
				// la balaustra attorno al pozzo della scala: sui fianchi e dietro no (si sale da li')
				for (int32 x = D.Xt + 2; x < D.Xt + 10; ++x) { for (int32 S : { -1, 1 }) { if (Len(x, Side(S, D.Sw)) < D.R - 2.f) { Set(x, Side(S, D.Sw), F, Marble); Set(x, Side(S, D.Sw), F + 1, HaloGold); } } }
				for (int32 y = -D.Sw - 1; y <= D.Sw; ++y) { if (Len(D.Xt + 9, y) < D.R - 2.f) { Set(D.Xt + 9, y, F, Marble); Set(D.Xt + 9, y, F + 1, HaloGold); } }
				for (int32 k = 0; k < 4; ++k) { const float T = FMath::DegreesToRadians(45.f + 90.f * k); P.Lights.Add(FVector3f(FMath::Cos(T) * D.R * 0.55f, FMath::Sin(T) * D.R * 0.55f, F + D.High - 1.5f)); }
				P.Lights.Add(FVector3f(D.H * 0.45f, D.Sw + 3.f, D.Fl - 5.f));
				P.Lights.Add(FVector3f(D.H * 0.45f, -D.Sw - 3.f, D.Fl - 5.f));
			}
			TArray<FCradle> Cr() const { TArray<FCradle> Out; TempleCradles(EyeSize, Out); return Out; }
			int32 EyeSize = 0;

			/** La cella a terra: tonda, fino al pavimento della sala (la regge). La porta guarda la piazza. */
			void Cell()
			{
				const int32 R = FMath::CeilToInt(D.Rc) + 1, C = FMath::FloorToInt(D.Xc);
				for (int32 y = -R; y <= R; ++y) for (int32 x = C - R; x <= C + R; ++x)
				{
					const float Dx = x + 0.5f - D.Xc, Dy = y + 0.5f, L = FMath::Sqrt(Dx * Dx + Dy * Dy);
					if (L >= D.Rc) { continue; }
					Pad(x, y, L > D.Rc - 2.2f ? MarbleGold : Marble);
					for (int32 z = 0; z < D.Fl - 1; ++z)
					{
						if (P.Get(x, y, z) == HaloGold && z == D.Fl - 2) { continue; }
						if (L < D.Rc - 1.3f) { if (z < D.Fl - 2) { Set(x, y, z, z == 7 ? (uint8)Marble : (uint8)0); } continue; }
						const bool bDoor = Dx > 0.f && FMath::Abs(Dy) < 2.f;
						const float A = FMath::Abs(FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Dy, Dx)) + 360.f, 45.f) - 22.5f);
						uint8 T = z == 7 ? (uint8)MarbleGold : Stone(x * 3 + y * 5, z);
						if (bDoor && z < 5) { T = 0; }
						else if (bDoor && z == 5) { T = HaloGold; }
						else if (!bDoor && z >= 3 && z < 6 && A < 7.f && !(Dx > 0.f && FMath::Abs(Dy) < 4.5f)) { T = WindowLit; }
						Set(x, y, z, T);
					}
				}
				P.Lights.Add(FVector3f(D.Xc, 0.f, 4.2f));   // (non troppo vicina alla volta: la luce radente la faceva sembrare di pelle)
			}

			void Furnish()
			{
				using namespace EyeBase;
				// attorno al muro della cella, a giro, girati verso il centro; il dietro sta appena davanti al muro scolpito (VT_CellaDentro)
				const float Rin = D.Rc - 2.1f;
				auto Wall = [&](uint8 Kind, float Deg)
				{
					const FVector3f E = PropSize(Kind);
					const float T = FMath::DegreesToRadians(Deg), Yaw = FRotator::NormalizeAxis(Deg + 180.f);
					for (float In = 0.05f; In < 1.2f; In += 0.15f) { const float L = FMath::Sqrt(FMath::Max(0.f, Rin * Rin - E.Y * E.Y)) - E.X - In; if (Prop(Kind, D.Xc + L * FMath::Cos(T), L * FMath::Sin(T), 0, Yaw)) { return; } }
				};
				if (D.Rc > 6.f) { Prop(MedBed, D.Xc - (D.Rc > 8.f ? 0.f : 0.3f), 0.f, 0, 0.f); }   // l'altare che risana, in mezzo
				Wall(Rack, 90.f); Wall(Rack, -90.f);
				for (const float A : { 180.f, 135.f, -135.f }) { Wall(Sleep, A); }
				if (D.Rc > 8.f) { for (const float A : { 157.5f, -157.5f, 112.5f, -112.5f }) { Wall(Sleep, A); } }
				Wall(Sleep, 45.f); Wall(Sleep, -45.f);
				// la piazza: panche ai piedi della cella, casse sotto la scala
				Prop(Crates, D.Xt + 1.5f, 0.f, 0, 0.f);
				for (int32 S : { -1, 1 }) { Prop(EyeBase::Sofa, 0.f, S * (D.R - 1.f), 0, S > 0 ? -90.f : 90.f); }
			}
		};
	}

	void BuildTemple(FPlan& P, int32 Size)
	{
		FTemple T(P, Size);
		T.EyeSize = Size;
		const FTempleDim& D = T.D;
		T.Start(D.H, D.Fl + D.High + FMath::CeilToInt(D.R * 0.56f) + 12, Size == EyeBase::Palace || Size == EyeBase::SmallPalace ? 3 : 2);
		T.Ground();
		T.Columns();
		T.Stairs();
		T.Hall();
		T.Cell();
		T.Furnish();
		for (const FCradle& C : T.Cr()) { TArray<FIntVector> In; CradleCells(1, C, In); for (const FIntVector& V : In) { T.Set(V.X, V.Y, V.Z, HiddenHull); } }
		EyeBase::PlaceTurrets(P, 1, Size, Marble, Marble);
		const int32 Cut = T.Prune();
		// chi difende si raduna ai piedi della scalinata e ne scende: la "sala" per la folla e' la piazza
		P.HallHalf = D.Sw;
		P.HallX0 = D.Xt + 7;
		P.HallX1 = D.H - 2;
		UE_LOG(LogTemp, Display, TEXT("EyeTempio: misura %d, blocchi %d, tolti perche' per aria %d, mobili %d, statue %d"), Size, P.Solid.Num(), Cut, P.Props.Num(), T.Cr().Num());
	}

	int32 CheckTemple(const FPlan& P, int32 Size, const TBitArray<>& Seen)
	{
		int32 Bad = 0;
		auto Say = [&](bool bOk, const FString& M) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeTempio: misura %d %s %s"), Size, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
		const FTempleDim D(Size);
		auto Reached = [&](float X, float Y, int32 Z, int32 R) { for (int32 y = -R; y <= R; ++y) for (int32 x = -R; x <= R; ++x) { const FIntVector C(FMath::FloorToInt(X) + x, FMath::FloorToInt(Y) + y, Z); if (P.In(C.X, C.Y, C.Z) && Seen[P.Id(C.X, C.Y, C.Z)]) { return true; } } return false; };
		Say(Reached(D.Xc, 0.f, 0, 1), TEXT("si entra nella cella a terra"));
		Say(Reached(D.Xt - 2.f, 0.f, D.Fl, 1), TEXT("la scalinata porta nella sala"));
		TArray<FCradle> Cr;
		TempleCradles(Size, Cr);
		for (const FCradle& C : Cr) { const FVector2f N = FVector2f(C.At.X, C.At.Y).GetSafeNormal() * -3.5f; Say(Reached(C.At.X + N.X, C.At.Y + N.Y, D.Fl, 1), FString::Printf(TEXT("si arriva davanti alla statua %.0f %.0f"), C.At.X, C.At.Y)); }
		for (int32 Sx : { -1, 1 }) for (int32 Sy : { -1, 1 }) { const float C = (D.R + 1.f) * 0.707f; Say(Reached(Sx * C, Sy * C, D.Fl, 1), FString::Printf(TEXT("ballatoio verso il capitello %d %d"), Sx, Sy)); }
		// gli anelli: stesso centro, quindi basta che il raggio di ognuno stia fuori da tutti i blocchi che puo' incontrare
		const float In = D.HaloR() - 3.1f;   // il bordo di dentro dell'anello piu' piccolo
		int32 Hit = 0;
		for (int32 I : P.Solid)
		{
			const FIntVector V = P.Cell(I);
			const FVector3f Q(V.X + 0.5f, V.Y + 0.5f, V.Z + 0.5f - D.HaloZ());
			const float L = Q.Size();
			// i due di dentro sono inclinati al massimo di 16 gradi, quello di fuori e' piatto (con gli occhi)
			const bool bBand = FMath::Abs(Q.Z) < L * 0.28f + 0.5f;
			Hit += (bBand && L > In && L < D.HaloR() - 0.8f) || (FMath::Abs(Q.Z) < 1.4f && L > D.HaloR() - 1.2f && L < D.HaloR() + 1.6f);
		}
		Say(Hit == 0, FString::Printf(TEXT("gli anelli girano senza toccare niente: %d blocchi in mezzo"), Hit));
		// e stanno dentro lo scudo
		const FVector2D Sz = EyeBase::ShieldOf(Size);
		Say((D.HaloR() + 1.6f) * EyeTerra::VoxelSize < Sz.X, FString::Printf(TEXT("anello largo %.0f, scudo %.0f"), (D.HaloR() + 1.6f) * EyeTerra::VoxelSize, Sz.X));
		return Bad;
	}
}
