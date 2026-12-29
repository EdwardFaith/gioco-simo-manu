// EYE IN THE SKY - (Claude delle costruzioni) LA FONDERIA DEI SEGUACI (scelta da Simo: la torre-forno). Vedi EyeFactionHalls.h.
//
//   DIETRO    la torre-forno: dentro c'e' il crogiolo, ci si gira attorno; una porta di servizio sul retro
//   IN MEZZO  la navata alta col canale di metallo fuso e gli stampi ai lati, sotto il tetto a denti di sega
//   AI FIANCHI le ali: sotto armeria, mensa e infermeria, sopra le camerate; le scale portano fino al tetto piano
//   FUORI     due ciminiere legate alla torre dai tubi, la porta a bocca di forno
#include "Terra/EyeFactionHalls.h"

#include <atomic>

#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Terra/EyeHallDress.h"
#include "Terra/EyeHallKit.h"

namespace EyeHalls
{
	using namespace EyeTerra;
	using EyeBase::FPlan;

	void FKit::Start(int32 Half, int32 Top, int32 Floors)
	{
		P.Half = Half;
		P.Box = Half + 2;
		P.Top = Top;
		P.Floors = Floors;
		P.Cells.SetNumZeroed(P.W() * P.W() * P.Top);
		P.Pad.SetNumZeroed(P.W() * P.W());
	}
	void FKit::Box(int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T)
	{
		for (int32 z = FMath::Min(Z0, Z1); z <= FMath::Max(Z0, Z1); ++z)
		for (int32 y = FMath::Min(Y0, Y1); y <= FMath::Max(Y0, Y1); ++y)
		for (int32 x = FMath::Min(X0, X1); x <= FMath::Max(X0, X1); ++x) { Set(x, y, z, T); }
	}
	float FKit::Rnd(int32 A, int32 B, int32 K) { return Hash01(Hash(A * 7 + K * 911, B * 13 - K * 57, 4177u)); }
	bool FKit::Prop(uint8 Kind, float X, float Y, int32 Z, float Yaw)
	{
		const FVector3f S = EyeBase::PropSize(Kind);
		const bool bTurn = FMath::Abs(FMath::Fmod(FMath::Abs(Yaw), 180.f) - 90.f) < 1.f;
		const float Co = FMath::Cos(FMath::DegreesToRadians(Yaw)), Si = FMath::Sin(FMath::DegreesToRadians(Yaw));
		const bool bSkew = Kind == EyeBase::Sleep && FMath::Abs(Co) > 0.01f && FMath::Abs(Si) > 0.01f;   // le nicchie nelle sale tonde guardano il centro: contano solo i blocchi sotto la loro sagoma
		const FVector2f E = bSkew ? FVector2f(FMath::Abs(Co) * S.X + FMath::Abs(Si) * S.Y, FMath::Abs(Si) * S.X + FMath::Abs(Co) * S.Y) : FVector2f(bTurn ? S.Y : S.X, bTurn ? S.X : S.Y);
		const FBox2f B(FVector2f(X, Y) - E, FVector2f(X, Y) + E);
		const int32 Z1 = Z + FMath::CeilToInt(S.Z) - 1;
		for (const FTaken& T : Taken) { if (T.Z0 <= Z1 && T.Z1 >= Z && T.B.Intersect(B)) { return false; } }
		for (int32 y = FMath::FloorToInt(B.Min.Y + 0.02f); y <= FMath::FloorToInt(B.Max.Y - 0.02f); ++y)
		for (int32 x = FMath::FloorToInt(B.Min.X + 0.02f); x <= FMath::FloorToInt(B.Max.X - 0.02f); ++x)
		{
			const FVector2f Q(x + 0.5f - X, y + 0.5f - Y);
			if (bSkew && (FMath::Abs(Q.X * Co + Q.Y * Si) > S.X + 0.4f || FMath::Abs(Q.Y * Co - Q.X * Si) > S.Y + 0.4f)) { continue; }
			if (Z > 0 && P.Get(x, y, Z - 1) == 0) { return false; }
			for (int32 z = Z; z <= Z1; ++z) { if (P.Get(x, y, z) != 0) { return false; } }
		}
		Taken.Add({ FBox2f(B.Min - FVector2f(0.05f), B.Max + FVector2f(0.05f)), Z, Z1 });
		P.Props.Add({ Kind, FVector3f(X, Y, (float)Z), Yaw });
		return true;
	}
	int32 FKit::Prune()
	{
		const int32 W = P.W(), Num = P.Cells.Num();
		TBitArray<> Seen(false, Num);
		TArray<int32> Stack;
		for (int32 i = 0; i < W * W; ++i) { if (P.Cells[i]) { Seen[i] = true; Stack.Add(i); } }
		while (Stack.Num())
		{
			const FIntVector V = P.Cell(Stack.Pop(EAllowShrinking::No));
			for (const FIntVector& O : { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) })
			{
				const FIntVector M = V + O;
				if (!P.In(M.X, M.Y, M.Z)) { continue; }
				const int32 J = P.Id(M.X, M.Y, M.Z);
				if (P.Cells[J] && !Seen[J]) { Seen[J] = true; Stack.Add(J); }
			}
		}
		int32 Cut = 0;
		for (int32 i = 0; i < Num; ++i) { if (P.Cells[i]) { if (Seen[i]) { P.Solid.Add(i); } else { P.Cells[i] = 0; ++Cut; } } }
		return Cut;
	}

	FForgeDim::FForgeDim(int32 Size)
		{
			using namespace EyeBase;
			H = Size == SmallFort ? 15 : (Size == Palace ? 26 : 19);
			Nave = Size == SmallFort ? 7 : (Size == Palace ? 13 : 10);
			Floors = Size == Palace || Size == SmallPalace ? 3 : 2;
			Roof = Floors * 8 - 1;
			Rt = Size == SmallFort ? 9.f : (Size == Palace ? 13.f : 10.f);
			Rc = Size == SmallFort ? 2.7f : (Size == Palace ? 4.2f : 3.3f);
			Tx = -H + Rt;
			Xa = -H + FMath::CeilToInt(Rc * 2.f) + 1;      // dove finiscono le ali, davanti alle ciminiere
			Xs = FMath::RoundToInt(Tx + Rt * 0.55f);       // dove comincia la navata
			Edge = FMath::CeilToInt(Tx + Rt);              // il bordo della torre verso la navata
			Door = Size == SmallFort ? 3 : 4;
			DoorHigh = 6;
			Top = Roof + FMath::RoundToInt(H * 0.85f);     // la bocca della torre
		}

	struct FForge : FKit
	{
		const FForgeDim D;
		FForge(FPlan& In, int32 Size) : FKit(In), D(Size) {}
		void SideBox(int32 S, int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T) { Box(X0, Side(S, Y0), Z0, X1, Side(S, Y1), Z1, T); }
		float ToTower(int32 X, int32 Y) const { return FMath::Sqrt(FMath::Square(X + 0.5f - D.Tx) + FMath::Square(Y + 0.5f)); }

		uint8 Wall(int32 U, int32 Z) const
		{
			const int32 K = ((U % 6) + 6) % 6;
			if (K == 0) { return Steel; }
			if (Z % 8 == 7) { return RustMetal; }
			if (Z < 5) { return FactoryBrick; }
			return Rnd(U / 2, Z / 2, 3) < 0.14f ? RustMetal : (Rnd(U, Z / 2, 5) < 0.18f ? (uint8)FactoryBrick : (uint8)ConcreteDark);
		}
		/** I vetri a riquadri interi (larghi 4, alti 4): qualcuno acceso, gli altri scuri. */
		uint8 Lit(int32 U, int32 Z) const { return Rnd(U + 65, Z + 40, 9) < 0.35f ? NeonRed : GlassDark; }   // una finestra: o tutta accesa o tutta spenta
		uint8 Pane(int32 U, int32 Z) const { return Rnd(FMath::FloorToInt((U + 65) / 4.f), FMath::FloorToInt(Z / 8.f), 9) < 0.3f ? NeonRed : GlassDark; }

		void Line(const FVector3f& A, const FVector3f& B, float R, uint8 T)
		{
			const int32 N = FMath::Max(1, FMath::CeilToInt(FVector3f::Dist(A, B) * 2.f)), Ri = FMath::CeilToInt(R) + 1;
			for (int32 i = 0; i <= N; ++i)
			{
				const FVector3f O = FMath::Lerp(A, B, i / (float)N);
				const FIntVector C(FMath::FloorToInt(O.X), FMath::FloorToInt(O.Y), FMath::FloorToInt(O.Z));
				for (int32 z = -Ri; z <= Ri; ++z) for (int32 y = -Ri; y <= Ri; ++y) for (int32 x = -Ri; x <= Ri; ++x)
				{
					if ((FVector3f(C.X + x + 0.5f, C.Y + y + 0.5f, C.Z + z + 0.5f) - O).Size() <= R && P.Get(C.X + x, C.Y + y, C.Z + z) == 0) { Set(C.X + x, C.Y + y, C.Z + z, i % 9 == 4 ? (uint8)Steel : T); }
				}
			}
		}

		// --- il pavimento ---
		void Floor()
		{
			for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
			{
				const bool bNave = x >= D.Xs && x < D.H && FMath::Abs(y + 0.5f) < D.Nave;
				uint8 T = Rnd(x, y, 21) < 0.2f ? Asphalt : ConcreteDark;
				if (ToTower(x, y) < D.Rt) { T = ((x + 64) % 4 == 0 || (y + 64) % 4 == 0) ? Steel : Scorched; }
				else if (bNave) { T = FMath::Abs(y + 0.5f) < 3.f ? (uint8)Scorched : (((x + 64) % 5 == 0) ? (uint8)Steel : (uint8)ConcreteDark); }
				else if (x >= D.Xa && x < D.H && FMath::Abs(y + 0.5f) < D.H) { T = Concrete; }
				Pad(x, y, T);
			}
		}

		// --- le ali: due piani (tre nei palazzi) col tetto piano ---
		void Wings()
		{
			const int32 H = D.H, N = D.Nave;
			for (int32 S : { -1, 1 })
			{
				for (int32 z = 0; z <= D.Roof; ++z)
				{
					for (int32 x = D.Xa; x < H; ++x) { Set(x, Side(S, H - 1), z, Wall(x, z)); }
					for (int32 y = N; y < H; ++y) { Set(D.Xa, Side(S, y), z, Wall(y, z)); Set(H - 1, Side(S, y), z, Wall(y, z)); }
					// verso la navata: pilastri; dietro, dove c'e' la torre, un muro pieno
					for (int32 x = D.Xa; x < H; ++x)
					{
						const bool bPillar = (H - 1 - x) % 6 == 0, bBack = x <= D.Xs;
						if (bPillar || bBack) { Set(x, Side(S, N), z, bPillar ? (uint8)Steel : Wall(x, z)); }
					}
				}
				for (int32 f = 1; f <= D.Floors; ++f)
				{
					const int32 z = f * 8 - 1;
					SideBox(S, D.Xa + 1, N, z, H - 2, H - 2, z, f == D.Floors ? ConcreteDark : Steel);
					for (int32 x = D.Xa + 1; x < H - 1; ++x) { Set(x, Side(S, N), z, RustMetal); }
					if (f < D.Floors) { for (int32 x = D.Xs + 1; x < H - 1; ++x) { Set(x, Side(S, N), z + 1, Rail); if ((x + 64) % 3 == 0) { Set(x, Side(S, N), z + 2, Rail); } } }
				}
				// le scale, contro il muro di fuori: un piano verso il fondo, quello dopo verso la porta
				for (int32 f = 0; f < D.Floors; ++f)
				{
					const int32 Z0 = f * 8, Dir = (f & 1) ? 1 : -1, X0 = (f & 1) ? (D.Floors == 2 ? (H < 16 ? -3 : -1) : D.Xa + 4) : H - 5;   // (coi due piani sta in mezzo: agli angoli del tetto vanno le torrette)
					for (int32 i = 0; i < 7; ++i)
					{
						const int32 x = X0 + Dir * i;
						SideBox(S, x, H - 4, Z0 + FMath::Max(0, i - 1), x, H - 2, Z0 + i, HiddenHull);   // (si vede la rampa di ferro: VF_Scala)
						if (i > 0) { SideBox(S, x, H - 4, Z0 + 7, x, H - 2, Z0 + 7, 0); if (i < 5) { Set(x, Side(S, H - 5), Z0 + 8, Rail); } }   // (in cima si esce anche di lato)
					}
					Taken.Add({ BoxOf(S, X0 - (Dir > 0 ? 2 : 8), H - 5, X0 + (Dir > 0 ? 9 : 3), H - 1), Z0, Z0 + 9 });
				}
				// il parapetto
				for (int32 x = D.Xa; x < H; ++x) { Set(x, Side(S, H - 1), D.Roof + 1, ConcreteDark); if ((x + 64) % 4 < 2) { Set(x, Side(S, H - 1), D.Roof + 2, Steel); } }
				for (int32 y = N; y < H; ++y) { for (int32 x : { D.Xa, H - 1 }) { Set(x, Side(S, y), D.Roof + 1, ConcreteDark); if ((y & 3) < 2) { Set(x, Side(S, y), D.Roof + 2, Steel); } } }
				// contrafforti a gradoni e finestre
				for (int32 x = H - 1; x >= D.Xa; x -= 6)
				{
					SideBox(S, x, H, 0, x, H, D.Roof - 3, Steel);
					SideBox(S, x, H + 1, 0, x, H + 1, 5, ConcreteDark);
				}
				for (int32 f = 0; f < D.Floors; ++f)
				{
					for (int32 x = H - 5; x > D.Xa + 2; x -= 6) { for (int32 k = 0; k < 3; ++k) for (int32 z = 2; z < 6; ++z) { Set(x + k, Side(S, H - 1), f * 8 + z, z == 4 ? (uint8)Steel : Lit(x, f * 8 + S)); } }
					const int32 Yc = (N + H) / 2;
					if (f > 0) { for (int32 k = -1; k <= 1; ++k) for (int32 z = 2; z < 6; ++z) { for (int32 x : { H - 1, D.Xa }) { Set(x, Side(S, Yc + k), f * 8 + z, z == 4 ? (uint8)Steel : Lit(x + S, f * 8)); } } }
				}
				// la porta di dietro dell'ala, fra la torre e la ciminiera
				SideBox(S, D.Xa, N + 1, 0, D.Xa, N + 2, 4, 0);
				SideBox(S, D.Xa, N + 1, 5, D.Xa, N + 2, 5, Steel);
				P.Lights.Add(FVector3f((D.Xa + H) * 0.5f, Side(S, (N + H) / 2) + 0.5f, 5.5f));
				P.Lights.Add(FVector3f((D.Xa + H) * 0.5f, Side(S, (N + H) / 2) + 0.5f, 13.5f));
			}
		}
		static FBox2f BoxOf(int32 S, float X0, float Y0, float X1, float Y1) { return S > 0 ? FBox2f(FVector2f(X0, Y0), FVector2f(X1, Y1)) : FBox2f(FVector2f(X0, -Y1), FVector2f(X1, -Y0)); }

		// --- la navata: la facciata, il tetto a denti di sega, il ballatoio sopra la porta ---
		void Nave()
		{
			const int32 H = D.H, N = D.Nave, Step = 6, Hh = 5;
			for (int32 y = -N; y < N; ++y) for (int32 z = 0; z <= D.Roof; ++z) { Set(H - 1, y, z, Wall(y, z)); }
			if (D.Roof > 20)   // nei palazzi la facciata ha una fila di finestre in piu' (sotto i VF_Pannello)
			{
				const int32 M = FMath::RoundToInt(N / 3.f), Z0 = D.Roof - 14;
				for (int32 i = 0; i < M; ++i) { const float Yc = -N + 2.f * N * (i + 0.5f) / M; for (int32 y = -N; y < N; ++y) { if (FMath::Abs(y + 0.5f - Yc) < 1.6f) { for (int32 z = Z0 + 2; z < Z0 + 6; ++z) { Set(H - 1, y, z, z == Z0 + 4 ? (uint8)Steel : Lit(i, Z0)); } } } }
			}
			for (int32 f = 1; f < D.Floors; ++f)
			{
				const int32 z = f * 8 - 1;
				Box(H - 5, -N, z, H - 2, N - 1, z, Steel);
				Box(H - 5, -N, z + 1, H - 5, N - 1, z + 1, Rail);
				for (int32 y = -N; y < N; ++y) { if ((y & 3) == 0) { Set(H - 5, y, z + 2, Rail); } }
			}
			for (int32 x = D.Xs; x < H; ++x)
			{
				const int32 K = (H - 1 - x) % Step, Up = FMath::RoundToInt((Step - 1 - K) * Hh / (float)(Step - 1));   // il dente sale verso la porta
				const bool bGlass = K == 0;
				for (int32 y = -N - 1; y <= N; ++y)
				{
					if (ToTower(x, y) < D.TowerR(D.Roof) - 0.5f) { continue; }
					const bool bEnd = y == -N - 1 || y == N;
					const int32 Z = D.Roof + 1 + Up;
					Set(x, y, Z, (y + 65) % 5 == 0 ? (uint8)Steel : (Rnd(x, y, 31) < 0.3f ? (uint8)RustMetal : (uint8)ConcreteDark));
					if (Up > 0) { Set(x, y, Z - 1, Steel); }
					if (bGlass || bEnd) { for (int32 z = D.Roof; z < Z; ++z) { Set(x, y, z, bEnd ? Wall(x, z) : ((y + 65) % 4 == 0 || z == D.Roof ? (uint8)Steel : Pane(y, z))); } }
				}
			}
		}

		// --- la torre-forno ---
		void Tower()
		{
			const int32 Arch = FMath::Max(4, D.Nave - 4);
			const int32 Rb = FMath::CeilToInt(D.Rt) + 2;
			const int32 Cx = FMath::FloorToInt(D.Tx);
			for (int32 y = -Rb; y <= Rb; ++y) for (int32 x = Cx - Rb; x <= Cx + Rb; ++x)
			{
				const float L = ToTower(x, y);
				const float A = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(y + 0.5f, x + 0.5f - D.Tx)) + 360.f, 30.f);
				for (int32 z = 0; z <= D.Top; ++z)
				{
					const float R = D.TowerR(z);
					if (L > R) { continue; }
					if (L < R - FForgeDim::Thick(z)) { Set(x, y, z, 0); continue; }
					uint8 T = A < 5.f ? (uint8)Steel : (z % 8 == 0 ? (uint8)Steel : (z % 8 == 5 ? (uint8)RustMetal : (z < 8 ? (uint8)FactoryBrick : (Rnd(x + y, z / 2, 41) < 0.15f ? (uint8)RustMetal : (uint8)ConcreteDark))));
					const int32 Zw = D.Roof + 7;
					if (z >= Zw && z < Zw + 4 && A > 10.f && A < 24.f) { T = z == Zw || z == Zw + 3 ? (uint8)Scorched : (uint8)NeonRed; }   // le bocche dell'aria: si vede il fuoco
					Set(x, y, z, T);
				}
				// il collare in cima, coi merli, e il fuoco che si vede solo da sopra
				const float Rk = D.TowerR(D.Top);
				if (L <= Rk + 1.2f && L > Rk - 2.f) { for (int32 z = D.Top; z <= D.Top + 1; ++z) { Set(x, y, z, Steel); } if (A < 14.f) { Set(x, y, D.Top + 2, ConcreteDark); } }
				if (L <= Rk - 2.f + 0.9f && L <= Rk) { Set(x, y, D.Top - 2, Ember); }
			}
			// l'arco verso la navata
			for (int32 y = -Arch; y < Arch; ++y)
			{
				const float K = FMath::Abs(y + 0.5f) / Arch;
				const int32 Zh = FMath::RoundToInt(6.f + 5.f * FMath::Sqrt(FMath::Max(0.f, 1.f - K * K)));
				for (int32 x = Cx; x <= D.Edge + 1; ++x) for (int32 z = 0; z <= Zh; ++z)
				{
					if (ToTower(x, y) < D.TowerR(z) - FForgeDim::Thick(z)) { continue; }
					Set(x, y, z, z == Zh && ToTower(x, y) <= D.TowerR(z) ? RustMetal : 0);   // (fuori dal muro della torre niente: c'e' l'arco della veste)
				}
			}
			// la porta di servizio dietro
			for (int32 y = -3; y < 3; ++y) for (int32 x = -D.H - 1; x < Cx - 3; ++x) for (int32 z = 0; z <= 5; ++z)
			{
				if (P.Get(x, y, z) == 0) { continue; }
				Set(x, y, z, (y == -3 || y == 2 || z == 5) ? Steel : 0);
			}
			// il tubo dell'aria che gira attorno alla torre (fuori dalla navata)
			const int32 Zp = D.Roof + 5;
			for (int32 y = -Rb; y <= Rb; ++y) for (int32 x = Cx - Rb; x <= Cx + Rb; ++x)
			{
				const float L = ToTower(x, y) - D.TowerR(Zp);
				if (L <= 0.f || L > 1.f || (x >= D.Xs && FMath::Abs(y + 0.5f) < D.Nave + 1)) { continue; }
				for (int32 z = Zp; z <= Zp + 1; ++z) { if (P.Get(x, y, z) == 0) { Set(x, y, z, RustMetal); } }
			}
			P.Lights.Add(FVector3f(D.Tx + D.Rt * 0.55f, 0.f, 8.f));
			P.Lights.Add(FVector3f(D.Tx - D.Rt * 0.55f, 0.f, 6.f));
		}

		void Chimneys()
		{
			const int32 Hc = D.Roof + FMath::RoundToInt(D.H * 1.1f);
			for (int32 S : { -1, 1 })
			{
				const float Cx = -D.H + D.Rc, Cy = S * (D.H - D.Rc);
				const int32 Ri = FMath::CeilToInt(D.Rc) + 2;
				for (int32 y = FMath::FloorToInt(Cy) - Ri; y <= FMath::FloorToInt(Cy) + Ri; ++y) for (int32 x = FMath::FloorToInt(Cx) - Ri; x <= FMath::FloorToInt(Cx) + Ri; ++x)
				{
					const float L = FMath::Sqrt(FMath::Square(x + 0.5f - Cx) + FMath::Square(y + 0.5f - Cy));
					for (int32 z = 0; z <= Hc; ++z)
					{
						const float R = D.Rc + (z < 3 ? 0.8f : 0.f) + (z >= Hc - 1 ? 0.9f : 0.f) - (z > Hc / 2 && z < Hc - 1 ? 0.35f : 0.f);
						if (L > R || (L < R - 1.7f && z > 2)) { continue; }
						if (P.Get(x, y, z)) { continue; }
						Set(x, y, z, z < 3 ? (uint8)Concrete : (z % 9 == 0 || z >= Hc - 1 ? (uint8)Steel : (z > Hc * 0.7f ? (uint8)Scorched : (uint8)FactoryBrick)));
					}
				}
				// il tubo dei fumi: dalla torre alla ciminiera
				const float R = D.TowerR(D.Top - 5);
				Line(FVector3f(D.Tx - R * 0.35f, S * (R * 0.9f), D.Top - 5.f), FVector3f(Cx, Cy - S * (D.Rc * 0.5f), D.Top - 9.f), 1.35f, RustMetal);
			}
		}

		// --- la porta: la bocca del forno ---
		void Mouth()
		{
			const int32 X = D.H - 1, W = D.Door, Hh = D.DoorHigh;
			for (int32 y = -W - 3; y < W + 3; ++y) for (int32 z = 0; z <= Hh + 4; ++z)
			{
				const float Dy = FMath::Abs(y + 0.5f) - W;
				const float Out = FMath::Max(Dy, (float)(z - Hh));
				if (Dy < 0.f && z <= Hh) { Box(X - 1, y, z, X + 2, y, z, 0); continue; }
				if (Out > 3.f) { continue; }
				const uint8 T = Out <= 1.f ? (uint8)Scorched : ((y + z * 2 + 64) % 5 == 0 ? (uint8)RustMetal : (uint8)Steel);
				Box(X, y, z, X + (Out <= 2.f ? 2 : 1), y, z, T);
			}
			// la brace negli stipiti e i denti di ferro sotto l'architrave
			for (int32 S : { -1, 1 }) { for (int32 z = 2; z < Hh; z += 4) { Set(X + 2, Side(S, W), z, NeonRed); } }
			for (int32 y = -W; y < W; ++y) { if ((y & 1) == 0) { Set(X + 1, y, Hh, Steel); } }
			for (int32 y = -W; y < W; ++y) { Set(X + 2, y, Hh + 2, (y & 3) == 1 ? NeonRed : Steel); }
			Taken.Add({ FBox2f(FVector2f(X - 9.f, -W - 1.f), FVector2f(X + 3.f, W + 1.f)), 0, Hh });
		}

		// --- il canale del metallo e le basi degli stampi ---
		void Channel(const TArray<FCradle>& Cr, const FHeart& Heart)
		{
			const int32 X0 = FMath::CeilToInt(Heart.At.X + Heart.Radius) + 1;
			int32 X1 = X0;
			for (const FCradle& C : Cr) { X1 = FMath::Max(X1, FMath::FloorToInt(C.At.X)); }
			Box(X0, -2, 0, X1 + 1, 1, 0, Steel);
			Box(X0, -1, 0, X1, 0, 0, Ember);
			for (const FCradle& C : Cr)
			{
				const int32 Cx = FMath::RoundToInt(C.At.X), Cy = FMath::RoundToInt(C.At.Y), S = Cy > 0 ? 1 : -1;
				Box(Cx - 2, Cy - 2, 0, Cx + 1, Cy + 1, 0, Steel);
				Box(Cx - 1, Cy - 1, 0, Cx, Cy, 0, Ember);
				for (int32 y = 1; y < FMath::Abs(Cy) - 1; ++y) { Set(Cx - 1, Side(S, y), 0, Ember); }
				Taken.Add({ FBox2f(FVector2f(Cx - 2.f, Cy - 2.f), FVector2f(Cx + 2.f, Cy + 2.f)), 0, 7 });
				P.Lights.Add(FVector3f(Cx, Cy, 3.f));
			}
			Taken.Add({ FBox2f(FVector2f(X0, -2.f), FVector2f(X1 + 2.f, 2.f)), 0, 1 });
			P.Lights.Add(FVector3f((D.Edge + D.H) * 0.5f, 0.f, 11.f));
		}

		/** Dentro i modelli del cuore e degli stampi ci sono blocchi veri che non si vedono: fermano corpi e colpi e si rompono. */
		void Hulls(int32 Style, int32 Size)
		{
			TArray<FIntVector> In;
			HeartCells(Style, Size, In);
			for (const FIntVector& V : In) { Set(V.X, V.Y, V.Z, HiddenHull); }
			TArray<FCradle> Cr;
			CradlesOf(Style, Size, Cr);
			for (const FCradle& C : Cr) { CradleCells(Style, C, In); for (const FIntVector& V : In) { Set(V.X, V.Y, V.Z, HiddenHull); } }
		}

		// --- i mobili ---
		/** Una fila contro il muro di fuori dell'ala (bIn: contro il lato della navata). */
		void Row(int32 S, int32 Floor, uint8 Kind, float X0, float X1, float Step, bool bIn = false)
		{
			const FVector3f E = EyeBase::PropSize(Kind);
			const float Y = bIn ? D.Nave + 1.f + E.X + 0.05f : D.H - 1.f - E.X - 0.05f;
			const float Yaw = (S > 0) != bIn ? -90.f : 90.f;
			for (float x = X0; x <= X1; x += Step) { Prop(Kind, x, S * Y, Floor * 8, Yaw); }
		}
		void Furnish()
		{
			using namespace EyeBase;
			const float Xb = D.Xa + 1.f, Xf = D.H - 1.f, Xm = (Xb + Xf) * 0.5f, Ym = (D.Nave + D.H) * 0.5f;
			// sotto: a sinistra l'armeria, a destra la mensa e l'infermeria
			Row(-1, 0, Rack, Xb + 4.f, Xm, 3.4f);
			Row(-1, 0, Locker, Xb + 2.f, D.Xs - 0.5f, 2.4f, true);
			Prop(Crates, Xm + 2.f, -Ym, 0, 0.f);
			Row(1, 0, Cabinet, Xb + 3.f, Xm - 1.6f, 2.6f);   // (i robot non mangiano: pezzi di ricambio e olio)
			Row(1, 0, MedBed, Xm + 1.f, Xm + 5.f, 3.f);
			Row(1, 0, Cabinet, Xb + 2.f, D.Xs - 0.5f, 2.6f, true);
			for (int32 S : { -1, 1 }) { Prop(Barrel, Xf - 1.f, S * (D.Nave + 2.f), 0, 0.f); Prop(Barrel, Xf - 1.f, S * (D.Nave + 3.4f), 0, 30.f); }
			// sopra: le camerate
			for (int32 S : { -1, 1 })
			{
				Row(S, 1, Sleep, Xb + 0.2f, Xf - 1.4f, 2.5f);
				Row(S, 1, Locker, Xb + 2.f, D.Xs - 0.5f, 2.4f, true);
				if (D.Floors > 2) { Row(S, 2, S < 0 ? Console : Shelf, Xb + 2.f, Xm - 1.f, 3.6f); Prop(MapTable, Xb + 4.f, S * Ym, 16, 90.f); Prop(EyeBase::Sofa, Xf - 1.2f, S * Ym, 16, 180.f); }
			}
			if (D.Floors > 2) { Prop(Throne, D.H - 2.2f, 0.f, 16, 180.f); }
		}

	};

	FHeart HeartOf(int32 Style, int32 Size)
	{
		FHeart Out;
		if (Style == 1)
		{
			const FTempleDim D(Size);
			Out.At = FVector3f(0.f, 0.f, D.HaloZ());
			Out.Radius = Out.HalfWide = D.HaloR();
			Out.Height = 2.f;
			Out.Below = D.HaloZ() - D.Fl;
			Out.Room = D.R;
			return Out;
		}
		if (Style == 2)
		{
			const FNestDim D(Size);
			Out.At = FVector3f(D.Qx, 0.f, (float)D.Rise);
			Out.Radius = 4.2f * D.K;
			Out.HalfWide = 4.4f * D.K;
			Out.Height = 9.5f * D.K;
			return Out;
		}
		if (Style != 0) { return Out; }
		const FForgeDim D(Size);
		Out.At = FVector3f(D.Tx, 0.f, 0.f);
		Out.Radius = D.Rt * (Size == EyeBase::SmallFort ? 0.28f : 0.34f);
		Out.HalfWide = Out.Radius * 1.5f;
		Out.Height = Out.Radius * 2.4f;
		return Out;
	}

	void CradlesOf(int32 Style, int32 Size, TArray<FCradle>& Out)
	{
		Out.Reset();
		if (Style == 1) { TempleCradles(Size, Out); return; }
		if (Style == 2) { NestCradles(Size, Out); return; }
		if (Style != 0) { return; }
		const FForgeDim D(Size);
		const float Y = Size == EyeBase::SmallFort ? 4.f : (Size == EyeBase::Palace ? 7.f : 5.f);
		for (int32 x = D.Edge + 4; x <= D.H - 8; x += 5) { for (int32 S : { -1, 1 }) { Out.Add({ FVector3f(x, S * Y, 0.f), S * 90.f }); } }
	}

	void HeartCells(int32 Style, int32 Size, TArray<FIntVector>& Out)
	{
		Out.Reset();
		const FHeart H = HeartOf(Style, Size);
		if (H.Radius <= 0.f) { return; }
		if (Style == 2) { QueenCells(Size, Out); return; }
		if (Style == 1)
		{
			// l'anello di fuori: solo i cubetti che prendono i colpi, niente blocchi nel mondo (sta sospeso: li' cadrebbero)
			const int32 Rr = FMath::CeilToInt(H.Radius) + 2, Z = FMath::RoundToInt(H.At.Z);
			for (int32 z = -2; z < 2; ++z) for (int32 y = -Rr; y < Rr; ++y) for (int32 x = -Rr; x < Rr; ++x)
			{
				const float Dl = FMath::Sqrt(FMath::Square(x + 0.5f) + FMath::Square(y + 0.5f)) - H.Radius;
				if (Dl * Dl + FMath::Square(z + 0.5f) < 1.3f) { Out.Add(FIntVector(x, y, Z + z)); }
			}
			return;
		}
		const float K = H.Radius / 4.2f;   // il modello e' fatto per 4,2 blocchi di raggio
		const int32 R = FMath::CeilToInt(H.HalfWide) + 1, Cx = FMath::FloorToInt(H.At.X);
		for (int32 z = 0; z < FMath::RoundToInt(9.6f * K); ++z) for (int32 y = -R; y <= R; ++y) for (int32 x = Cx - R; x <= Cx + R; ++x)
		{
			const float Dx = x + 0.5f - H.At.X, Dy = y + 0.5f, L = FMath::Sqrt(Dx * Dx + Dy * Dy), Zm = (z + 0.5f) / K;
			const bool bPot = Zm > 2.6f ? L < K * FMath::Lerp(2.6f, 4.f, FMath::Clamp((Zm - 2.6f) / 3.f, 0.f, 1.f)) : L < K * 2.1f;
			const float Foot = K * FMath::Lerp(2.3f, 0.8f, FMath::Clamp(Zm / 7.f, 0.f, 1.f));   // le spalle: larghe sotto, strette sopra
			const bool bLeg = Zm < 7.8f && FMath::Abs(FMath::Abs(Dy) - 5.05f * K) < 0.55f && FMath::Abs(Dx) < Foot + 0.3f;
			if (bPot || bLeg) { Out.Add(FIntVector(x, y, z)); }
		}
	}

	void CradleCells(int32 Style, const FCradle& C, TArray<FIntVector>& Out)
	{
		Out.Reset();
		const int32 Cx = FMath::RoundToInt(C.At.X), Cy = FMath::RoundToInt(C.At.Y), Cz = FMath::RoundToInt(C.At.Z);
		if (Style == 1) { for (int32 z = 0; z < 4; ++z) for (int32 y = Cy - 1; y < Cy + 1; ++y) for (int32 x = Cx - 1; x < Cx + 1; ++x) { Out.Add(FIntVector(x, y, Cz + z)); } return; }   // la statua
		if (Style == 2) { for (int32 z = 0; z < 3; ++z) for (int32 y = Cy - 1; y < Cy + 1; ++y) for (int32 x = Cx - 1; x < Cx + 1; ++x) { Out.Add(FIntVector(x, y, Cz + z)); } return; }   // l'uovo
		for (int32 y = Cy - 2; y < Cy + 2; ++y) for (int32 x = Cx - 2; x < Cx + 2; ++x)
		{
			const bool bPost = (x == Cx - 2 || x == Cx + 1) && (y == Cy - 2 || y == Cy + 1);
			if (bPost) { for (int32 z = 1; z < 6; ++z) { Out.Add(FIntVector(x, y, z)); } }
			Out.Add(FIntVector(x, y, 6));
		}
	}

	static std::atomic<uint32> GNew{ 0 };
	bool IsNew(int32 Style, int32 Size) { return (GNew.load() >> (Style * 4 + Size)) & 1; }
	bool AnyNew() { return GNew.load() != 0; }

	void StacksOf(int32 Style, int32 Size, TArray<FVector>& Out)
	{
		Out.Reset();
		if (Style != 0) { return; }
		const FForgeDim D(Size);
		for (int32 S : { -1, 1 }) { Out.Add(FVector(-D.H + D.Rc, S * (D.H - D.Rc), D.Roof + FMath::RoundToInt(D.H * 1.1f) + 2)); }
	}

	bool BuildBarracks(FPlan& P, int32 Style, int32 Size)
	{
		if (Style < 0 || Style > 2) { return false; }
		static const bool bOld = FParse::Param(FCommandLine::Get(), TEXT("EyeCaserneVecchie"));   // solo per misurare quanto pesavano quelle di prima
		if (bOld) { return false; }
		Size = FMath::Clamp(Size, 0, (int32)EyeBase::NumSizes - 1);
		P = FPlan();
		if (Style == 1) { BuildTemple(P, Size); GNew.fetch_or(1u << (Style * 4 + Size)); return true; }
		if (Style == 2) { BuildNest(P, Size); GNew.fetch_or(1u << (Style * 4 + Size)); return true; }
		FForge F(P, Size);
		const FForgeDim& D = F.D;
		P.Half = D.H;
		P.Box = D.H + 2;
		P.Top = D.Roof + FMath::RoundToInt(D.H * 1.1f) + 14;   // (spazio sopra per le torrette)
		P.Floors = D.Floors;
		P.Cells.SetNumZeroed(P.W() * P.W() * P.Top);
		P.Pad.SetNumZeroed(P.W() * P.W());
		TArray<FCradle> Cr;
		CradlesOf(Style, Size, Cr);
		const FHeart Heart = HeartOf(Style, Size);
		F.Taken.Add({ FBox2f(FVector2f(D.Tx - D.Rt, -D.Rt), FVector2f(D.Tx + D.Rt, D.Rt)), 0, D.Top });
		F.Floor();
		F.Wings();
		F.Nave();
		F.Tower();
		F.Chimneys();
		F.Mouth();
		F.Channel(Cr, Heart);
		F.Furnish();
		F.Hulls(Style, Size);
		EyeBase::PlaceTurrets(P, Style, Size, Steel, Steel);
		const int32 Cut = F.Prune();
		GNew.fetch_or(1u << (Style * 4 + Size));
		P.HallHalf = D.Nave;
		P.HallX0 = D.Edge + 2;
		P.HallX1 = D.H - 3;
		UE_LOG(LogTemp, Display, TEXT("EyeFonderia: misura %d, blocchi %d, tolti perche' per aria %d, mobili %d, stampi %d"), Size, P.Solid.Num(), Cut, P.Props.Num(), Cr.Num());
		return true;
	}

	int32 Check(const FPlan& P, int32 Style, int32 Size)
	{
		int32 Bad = 0;
		auto Say = [&](bool bOk, const FString& M) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("%s: misura %d %s %s"), Style == 2 ? TEXT("EyeNido") : (Style == 1 ? TEXT("EyeTempio") : TEXT("EyeFonderia")), Size, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
		const FForgeDim D(Size);
		const FHeart Heart = HeartOf(Style, Size);
		TArray<FCradle> Cr;
		CradlesOf(Style, Size, Cr);
		// quello che non e' un blocco ma occupa posto: il cuore, gli stampi, i mobili
		TArray<TPair<FBox, FString>> Solid;
		TArray<TPair<FBox, FString>> Legs;
		if (Style == 1)
		{
			for (const FCradle& C : Cr) { Solid.Add({ FBox(FVector(C.At.X - 0.9f, C.At.Y - 0.9f, C.At.Z), FVector(C.At.X + 0.9f, C.At.Y + 0.9f, C.At.Z + 4.f)), TEXT("statua") }); }
		}
		else if (Style == 2)
		{
			const FNestDim N(Size);
			const float K = N.K, X = N.Qx, Z = (float)N.Rise;
			Solid.Add({ FBox(FVector(X - 13.2f * K, -4.3f * K, Z), FVector(X - 1.1f * K, 4.3f * K, Z + 8.6f * K)), TEXT("ventre della regina") });
			Solid.Add({ FBox(FVector(X - 1.1f * K, -2.2f * K, Z), FVector(X + 2.2f * K, 2.2f * K, Z + 11.f * K)), TEXT("regina") });
			for (const FCradle& C : Cr) { Solid.Add({ FBox(FVector(C.At.X - 1.f, C.At.Y - 1.f, 0.f), FVector(C.At.X + 1.f, C.At.Y + 1.f, 2.5f)), TEXT("uovo") }); }
		}
		else
		{
			Solid.Add({ FBox(FVector(Heart.At.X - Heart.Radius, -Heart.Radius, 0.f), FVector(Heart.At.X + Heart.Radius, Heart.Radius, Heart.Height)), TEXT("cuore") });
			const float Leg = Heart.Radius * 0.7f;   // le due spalle del cavalletto
			for (float S : { -1.f, 1.f }) { const float A = S * Heart.Radius, B = S * Heart.HalfWide; Legs.Add({ FBox(FVector(Heart.At.X - Leg, FMath::Min(A, B), 0.f), FVector(Heart.At.X + Leg, FMath::Max(A, B), Heart.Height)), TEXT("cavalletto") }); }
			for (const FCradle& C : Cr) { Solid.Add({ FBox(FVector(C.At.X - 1.9f, C.At.Y - 1.9f, 1.f), FVector(C.At.X + 1.9f, C.At.Y + 1.9f, 7.f)), TEXT("stampo") }); }
		}
		TMap<int32, EyeBase::FProp> Skew;   // i mobili messi di sbieco nelle sale tonde: si misura la loro sagoma vera, non il quadrato che la contiene
		for (const EyeBase::FProp& Pr : P.Props)
		{
			const FVector3f S = EyeBase::PropSize(Pr.Kind);
			if (FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Pr.Yaw * 2.f))) > 0.01f) { Skew.Add(Solid.Num(), Pr); }
			const float A = FMath::DegreesToRadians(Pr.Yaw), C = FMath::Abs(FMath::Cos(A)), N = FMath::Abs(FMath::Sin(A));
			const FVector E(S.X * C + S.Y * N, S.X * N + S.Y * C, 0.f), At(Pr.At);
			Solid.Add({ FBox(At - E, At + E + FVector(0.f, 0.f, S.Z)), EyeBase::PropName(Pr.Kind) });
		}
		Solid.Append(Legs);
		int32 Mixed = 0;
		// gli angoli della sagoma in pianta, e se due sagome si toccano (assi separatori)
		auto Shape = [&](int32 I, FVector2D* Q)
		{
			if (const EyeBase::FProp* Pr = Skew.Find(I))
			{
				const FVector3f S = EyeBase::PropSize(Pr->Kind); const float A = FMath::DegreesToRadians(Pr->Yaw); const FVector2D U(FMath::Cos(A), FMath::Sin(A)), N(-U.Y, U.X), M(Pr->At.X, Pr->At.Y);
				const double X = S.X - 0.12, Y = S.Y - 0.12; Q[0] = M + U * X + N * Y; Q[1] = M - U * X + N * Y; Q[2] = M - U * X - N * Y; Q[3] = M + U * X - N * Y;
				return;
			}
			const FBox B = Solid[I].Key.ExpandBy(-0.12); Q[0] = FVector2D(B.Max.X, B.Max.Y); Q[1] = FVector2D(B.Min.X, B.Max.Y); Q[2] = FVector2D(B.Min.X, B.Min.Y); Q[3] = FVector2D(B.Max.X, B.Min.Y);
		};
		auto Touch = [](const FVector2D* Q, const FVector2D* W)
		{
			for (int32 k = 0; k < 4; ++k)
			{
				const FVector2D E = k < 2 ? Q[k + 1] - Q[k] : W[k - 1] - W[k - 2], N(-E.Y, E.X);
				double A0 = 1e9, A1 = -1e9, B0 = 1e9, B1 = -1e9;
				for (int32 i = 0; i < 4; ++i) { const double A = Q[i] | N, B = W[i] | N; A0 = FMath::Min(A0, A); A1 = FMath::Max(A1, A); B0 = FMath::Min(B0, B); B1 = FMath::Max(B1, B); }
				if (A1 <= B0 || B1 <= A0) { return false; }
			}
			return true;
		};
		for (int32 a = 0; a < Solid.Num(); ++a)
		{
			FVector2D Qa[4]; Shape(a, Qa);
			const FBox B = Solid[a].Key.ExpandBy(-0.12);
			for (int32 b = a + 1; b < Solid.Num(); ++b) { FVector2D Qb[4]; Shape(b, Qb); if (B.Intersect(Solid[b].Key.ExpandBy(-0.12)) && Touch(Qa, Qb)) { ++Mixed; UE_LOG(LogTemp, Display, TEXT("EyeFonderia:   %s dentro %s"), *Solid[a].Value, *Solid[b].Value); } }
			int32 In = 0;
			for (int32 z = FMath::FloorToInt(B.Min.Z); z <= FMath::FloorToInt(B.Max.Z); ++z) for (int32 y = FMath::FloorToInt(B.Min.Y); y <= FMath::FloorToInt(B.Max.Y); ++y) for (int32 x = FMath::FloorToInt(B.Min.X); x <= FMath::FloorToInt(B.Max.X); ++x) { if (Skew.Contains(a)) { const FVector2D Qc[4] = { FVector2D(x + 1, y + 1), FVector2D(x, y + 1), FVector2D(x, y), FVector2D(x + 1, y) }; if (!Touch(Qa, Qc)) { continue; } } const uint8 T = P.Get(x, y, z); In += T != 0 && T != HiddenHull; }
			if (In) { ++Mixed; UE_LOG(LogTemp, Display, TEXT("EyeFonderia:   %s a %s dentro %d blocchi"), *Solid[a].Value, *B.GetCenter().ToCompactString(), In); }
		}
		Say(Mixed == 0, FString::Printf(TEXT("niente dentro niente: %d scontri"), Mixed));

		// si cammina: un corpo largo due blocchi e alto quattro, che sale un blocco alla volta e puo' cadere
		const int32 W = P.W();
		TBitArray<> Full(false, P.Cells.Num());
		for (int32 i = 0; i < P.Cells.Num(); ++i) { Full[i] = P.Cells[i] != 0; }
		for (const TPair<FBox, FString>& S : Solid)
		{
			for (int32 z = FMath::FloorToInt(S.Key.Min.Z + 0.1); z < S.Key.Max.Z - 0.1; ++z) for (int32 y = FMath::FloorToInt(S.Key.Min.Y + 0.3); y < S.Key.Max.Y - 0.3; ++y) for (int32 x = FMath::FloorToInt(S.Key.Min.X + 0.3); x < S.Key.Max.X - 0.3; ++x) { if (P.In(x, y, z)) { Full[P.Id(x, y, z)] = true; } }
		}
		auto Is = [&](int32 X, int32 Y, int32 Z) { return Z < 0 || (P.In(X, Y, Z) && Full[P.Id(X, Y, Z)]); };
		auto Free = [&](int32 X, int32 Y, int32 Z) { for (int32 k = 0; k < 4; ++k) { if (Is(X, Y, Z + k) || Is(X + 1, Y, Z + k) || Is(X, Y + 1, Z + k) || Is(X + 1, Y + 1, Z + k)) { return false; } } return true; };
		auto Stand = [&](int32 X, int32 Y, int32 Z) { return Is(X, Y, Z - 1) || Is(X + 1, Y, Z - 1) || Is(X, Y + 1, Z - 1) || Is(X + 1, Y + 1, Z - 1); };
		TBitArray<> Seen(false, P.Cells.Num());
		TArray<FIntVector> Open;
		auto Go = [&](int32 X, int32 Y, int32 Z)
		{
			if (X < -P.Box || X >= P.Box - 1 || Y < -P.Box || Y >= P.Box - 1 || Z < 0 || Z >= P.Top - 1 || !Free(X, Y, Z)) { return false; }
			while (Z > 0 && !Stand(X, Y, Z)) { --Z; }
			const int32 I = P.Id(X, Y, Z);
			if (!Seen[I]) { Seen[I] = true; Open.Add(FIntVector(X, Y, Z)); }
			return true;
		};
		Go(P.Box - 2, -1, 0);
		while (Open.Num())
		{
			const FIntVector V = Open.Pop(EAllowShrinking::No);
			for (const FIntPoint& O : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
			{
				if (!Go(V.X + O.X, V.Y + O.Y, V.Z) && Free(V.X, V.Y, V.Z + 1)) { Go(V.X + O.X, V.Y + O.Y, V.Z + 1); }
			}
		}
		auto Reached = [&](float X, float Y, int32 Z, int32 R) { for (int32 y = -R; y <= R; ++y) for (int32 x = -R; x <= R; ++x) { const FIntVector C(FMath::FloorToInt(X) + x, FMath::FloorToInt(Y) + y, Z); if (P.In(C.X, C.Y, C.Z) && Seen[P.Id(C.X, C.Y, C.Z)]) { return true; } } return false; };
		Bad += CheckDress(P, Style, Size, Seen);
		if (Style == 1) { Bad += CheckTemple(P, Size, Seen); }
		else if (Style == 2) { Bad += CheckNest(P, Size, Seen); }
		else
		{
			const float Ym = (D.Nave + D.H) * 0.5f;
			Say(Reached(D.H - 6.f, 0.f, 0, 1), TEXT("si entra dalla bocca del forno"));
			Say(Reached(D.Tx, Heart.HalfWide + 1.f, 0, 1) && Reached(D.Tx, -Heart.HalfWide - 2.f, 0, 1), TEXT("si gira attorno al crogiolo"));
			Say(Reached(D.Tx - Heart.Radius - 2.f, 0.f, 0, 1), TEXT("si arriva alla porta di servizio"));
			for (int32 S : { -1, 1 })
			{
				for (int32 f = 0; f <= D.Floors; ++f) { Say(Reached(D.H - 14.f, S * Ym, f * 8, 3), FString::Printf(TEXT("ala %s, piano %d%s"), S < 0 ? TEXT("sinistra") : TEXT("destra"), f, f == D.Floors ? TEXT(" (tetto)") : TEXT(""))); }
			}
			for (const FCradle& C : Cr) { Say(Reached(C.At.X, C.At.Y + (C.At.Y > 0 ? 3.f : -4.f), 0, 1), FString::Printf(TEXT("si passa dietro lo stampo %.0f %.0f"), C.At.X, C.At.Y)); }
		}
		int32 High = 0;
		for (int32 I : P.Solid) { High = FMath::Max(High, P.Cell(I).Z); }
		Say(P.Solid.Num() > 3000 && P.Flak.Num() == 4, FString::Printf(TEXT("blocchi %d, piu' alto %d, torrette %d"), P.Solid.Num(), High, P.Flak.Num()));
		return Bad;
	}
}

// ----------------------------------------------------------------------
// La prova: -EyeFonderia rifa' il controllo all'avvio; -EyeFonderiaCheck fa solo quello ed esce.
// ----------------------------------------------------------------------
namespace
{
	struct FEyeHallsTrial
	{
		FEyeHallsTrial()
		{
			FCoreDelegates::GetOnPostEngineInit().AddLambda([]()
			{
				const bool bCheck = FParse::Param(FCommandLine::Get(), TEXT("EyeFonderiaCheck"));
				if (!bCheck && !FParse::Param(FCommandLine::Get(), TEXT("EyeFonderia"))) { return; }
				int32 Bad = 0;
				for (int32 s = 0; s < EyeBase::NumSizes; ++s)
				{
					EyeBase::FPlan New;
					EyeHalls::BuildBarracks(New, 0, s);
					Bad += EyeHalls::Check(New, 0, s);
					EyeBase::FPlan Holy;
					EyeHalls::BuildBarracks(Holy, 1, s);
					Bad += EyeHalls::Check(Holy, 1, s);
					EyeBase::FPlan Nest;
					EyeHalls::BuildBarracks(Nest, 2, s);
					Bad += EyeHalls::Check(Nest, 2, s);
				}
				UE_LOG(LogTemp, Display, TEXT("EyeFonderia: controllo finito, errori %d"), Bad);
				if (bCheck) { FPlatformMisc::RequestExit(false); }
			});
		}
	};
	FEyeHallsTrial GEyeHallsTrial;
}
