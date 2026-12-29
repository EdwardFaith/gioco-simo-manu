// EYE IN THE SKY - (Claude di Simo) LE LUNE COME MAPPE e LE LUNE CADUTE.
//
// Una luna e' una mappa piccola (MoonTile, 2 km) che si avvolge come quella dei pianeti: colline, tanti crateri uno
// sull'altro, massi, cristalli, niente aria e niente mare. Al centro c'e' la sua base coi quattro motori: chi la tiene
// (Terra/EyeMoons.cpp) ha il bonus della luna e puo' guidarla fino a farla schiantare sul suo pianeta.
// Dove una luna e' caduta (SetImpacts) il pianeta ha un cratere vero: conca, argine, palazzi rasi al suolo, terra bruciata.
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeTerraStamp.h"

namespace EyeTerra
{
	// ------------------------------------------------------------------
	// Le lune cadute
	// ------------------------------------------------------------------
	static FRWLock GImpactLock;
	static TArray<FMoonImpact> GImpacts;

	void SetImpacts(const TArray<FMoonImpact>& In) { FWriteScopeLock L(GImpactLock); GImpacts = In; }
	void GetImpacts(TArray<FMoonImpact>& Out) { FReadScopeLock L(GImpactLock); Out = GImpacts; }
	bool IsMoonGone(int32 Body)
	{
		if (!IsMoon(Body)) { return false; }
		FReadScopeLock L(GImpactLock);
		return GImpacts.ContainsByPredicate([Body](const FMoonImpact& K) { return K.Body == Body; });
	}

	/** Quanto e' lontano (in raggi della conca) il punto dal centro dello schianto, sulla mappa che si avvolge. */
	static float ImpactDist(const FMoonImpact& K, int32 X, int32 Y)
	{
		const int32 T = TileOf(K.Planet());
		const float Dx = (float)WrapAround(X - K.X, 0, T), Dy = (float)WrapAround(Y - K.Y, 0, T);
		return FMath::Sqrt(Dx * Dx + Dy * Dy) / ImpactRadius;
	}

	bool InImpact(int32 X, int32 Y, float Scale)
	{
		FReadScopeLock L(GImpactLock);
		if (GImpacts.Num() == 0) { return false; }
		const int32 Pl = PlanetAt(X);
		for (const FMoonImpact& K : GImpacts) { if (K.Planet() == Pl && ImpactDist(K, X, Y) < Scale) { return true; } }
		return false;
	}

	/** Il terreno nuovo attorno a uno schianto: la conca col picco in mezzo, e l'argine. D in raggi della conca. */
	static float ImpactHeight(float D, float Ground, float H)
	{
		if (D >= 1.4f) { return H; }
		float Floor = FMath::Max((float)WaterLevel + 3.f, Ground - ImpactRadius * 0.12f * (1.f - D * D));
		if (D < 0.16f) { Floor += 20.f * FMath::Square(1.f - D / 0.16f) + 3.f; }
		const float Up = 24.f * FMath::Max(0.f, 1.f - FMath::Abs(D - 1.04f) / 0.34f);
		return FMath::Lerp(Floor, H, SmoothStep(0.85f, 1.1f, D)) + Up;
	}

	/** I posti delle caserme e dei forti: sono corazzati, attorno a loro il suolo resta dov'era (la guerra continua li'). */
	static float KeepWeight(const TArray<FIntPoint>& Keep, int32 X, int32 Y)
	{
		float W = 0.f;
		for (const FIntPoint& P : Keep) { W = FMath::Max(W, 1.f - SmoothStep(30.f, 62.f, FVector2f(X - P.X, Y - P.Y).Size())); }
		return W;
	}

	static void KeepSpots(const FGenerator& G, int32 X, int32 Y, TArray<FIntPoint>& Out)
	{
		for (const FCity& C : G.WarCities(PlanetAt(X)))
		{
			if (FVector2f(C.Center.X - X, C.Center.Y - Y).Size() > C.Radius + 400.f) { continue; }
			FIntPoint Gov;
			TArray<FIntPoint> D;
			FGenerator::WarCrossings(C, Gov, D);
			Out.Add(Gov);
			for (const FIntPoint& P : D) { Out.Add(FGenerator::BarracksOfCrossing(P)); }
			for (int32 k = 0; k < FGenerator::FortsPerCity; ++k) { Out.Add(FGenerator::CityFortSpot(C, k)); }
			Out.Add(FGenerator::CityCoreSpot(C));   // (Claude di Manu) e il nucleo
		}
		Out.RemoveAll([X, Y](const FIntPoint& P) { return FMath::Abs(P.X - X) > 110 || FMath::Abs(P.Y - Y) > 110; });
	}

	FColumnSample FGenerator::SampleNow(int32 X, int32 Y) const
	{
		FColumnSample S = Sample(X, Y);
		TArray<FMoonImpact> All;
		GetImpacts(All);
		if (All.Num() == 0) { EyeCruiserTown::GroundAt(X, Y, S); return S; }   // (Claude delle costruzioni) sotto un incrociatore il suolo e' spianato
		WrapVoxel(X, Y);
		const int32 Pl = PlanetAt(X);
		for (const FMoonImpact& K : All)
		{
			if (K.Planet() != Pl) { continue; }
			const float D = ImpactDist(K, X, Y);
			if (D >= 1.4f) { continue; }
			S.Height = FMath::Clamp(FMath::RoundToInt(ImpactHeight(D, (float)FMath::Max(Sample(K.X, K.Y).Height, WaterLevel + 6), (float)S.Height)), 4, WorldHeight - 4);
			S.Top = D < 0.3f ? Ember : (D < 1.05f ? Scorched : Rubble);
			S.Biome = EBiome::Crater;
			if (D < 1.15f) { S.CityWeight = 0.f; S.Urban = S.Sprawl = 0.f; }
		}
		EyeCruiserTown::GroundAt(X, Y, S);
		return S;
	}

	void FGenerator::CarveImpacts(uint8* Out, int32 X0, int32 Y0, FColumnSample* Samples) const
	{
		TArray<FMoonImpact> All;
		GetImpacts(All);
		const int32 Pl = PlanetAt(X0);
		for (const FMoonImpact& K : All)
		{
			if (K.Planet() != Pl || ImpactDist(K, X0 + 16, Y0 + 16) > 2.f) { continue; }
			const float G0 = (float)FMath::Max(Sample(K.X, K.Y).Height, WaterLevel + 6);
			TArray<FIntPoint> Keep;
			KeepSpots(*this, X0 + 16, Y0 + 16, Keep);
			for (int32 ly = 0; ly < ChunkSize; ++ly)
			for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				const int32 X = X0 + lx, Y = Y0 + ly;
				const float N = FMath::PerlinNoise2D(FVector2D(X / 37.f, Y / 37.f)) * 0.045f + FMath::PerlinNoise2D(FVector2D(X / 9.f, Y / 9.f)) * 0.012f;
				const float D = ImpactDist(K, X, Y) + N;
				if (D >= 1.9f) { continue; }
				uint8* Col = Out + lx + ly * ChunkSize;
				auto At = [Col](int32 Z) -> uint8& { return Col[Z * ChunkSize * ChunkSize]; };
				FColumnSample& S = Samples[lx + ly * ChunkSize];
				const float Kw = KeepWeight(Keep, X, Y);
				const uint32 H = Hash(X, Y, Seed ^ 0x4C554E41u);
				const int32 Old = S.Height;
				const int32 New = FMath::Clamp(FMath::RoundToInt(FMath::Lerp(ImpactHeight(D, G0, (float)Old), (float)Old, Kw)), 4, WorldHeight - 4);
				if (D < 1.4f)
				{
					// il suolo nuovo: sotto roccia, sopra tutto quello che c'era non c'e' piu' (fin dentro l'argine)
					for (int32 z = 1; z < New - 1; ++z) { uint8& V = At(z); if (!V || z >= Old - 1) { V = z > New - 5 ? (uint8)Scorched : (uint8)Rock; } }
					if (D < 1.15f && Kw < 0.95f) { for (int32 z = New; z < WorldHeight; ++z) { At(z) = 0; } }
					// le crepe di lava nella conca, vetro fuso, blocchi di luna
					const float Crack = FMath::Abs(FMath::PerlinNoise2D(FVector2D(X / 23.f + 5.f, Y / 23.f)));
					uint8 T = Hash01(H) < 0.4f ? Rubble : Scorched;
					if (D < 0.8f && Crack < 0.035f * (1.f - D)) { T = Ember; }
					else if (D < 0.5f && Hash01(H * 3u) < 0.3f) { T = FusedGlass; }
					else if (Hash01(H * 5u) < 0.15f) { T = Ash; }
					if (New != Old || Kw < 0.5f) { At(New - 1) = T; }
					S.Height = New;
					S.Top = T;
					S.Biome = EBiome::Crater;
					// i massi della luna, sparsi
					const int32 Bx = FloorDiv(X, 26), By = FloorDiv(Y, 26);
					const uint32 Bh = Hash(Bx, By, Seed ^ 0x3A551u);
					if (Kw < 0.05f && Hash01(Bh) < 0.4f)
					{
						const float R = 2.f + Hash01(Bh * 7u) * 5.f;
						const float Bd = FVector2f(X - (Bx * 26 + 8 + Hash01(Bh * 3u) * 10.f), Y - (By * 26 + 8 + Hash01(Bh * 5u) * 10.f)).Size();
						if (Bd < R) { const int32 Up = FMath::RoundToInt(FMath::Sqrt(R * R - Bd * Bd) * 1.2f); for (int32 z = New; z < FMath::Min(New + Up, WorldHeight - 1); ++z) { At(z) = Hash01(H + z) < 0.3f ? Ash : DarkRock; } }
					}
				}
				if (D >= 1.05f)
				{
					// fuori dall'argine: quello che resta in piedi e' bruciato, sempre meno
					const float Burn = 0.75f * (1.f - (D - 1.05f) / 0.85f);
					for (int32 z = FMath::Max(2, New - 1); z < FMath::Min(New + 90, WorldHeight - 1); ++z)
					{
						uint8& V = At(z);
						// (a chiazze grandi, col bordo sfrangiato: un cubo si' e uno no faceva una scacchiera)
						if (V && !IsCrate(V) && FMath::PerlinNoise3D(FVector(X / 6.3f, Y / 6.3f, z / 7.9f)) + Hash01(H * 7u + z * 131u) * 0.16f < (Burn - 0.5f) * 0.9f + 0.04f) { V = Hash01(H + z * 17u) < Burn * 0.4f && z > New ? 0 : (uint8)Scorched; }
					}
				}
			}
		}
	}

	// ------------------------------------------------------------------
	// Il suolo della luna
	// ------------------------------------------------------------------
	constexpr int32 MoonGround = 78;      // la quota della base

	/** Rumore liscio che si ripete col bordo della mappa: Cell voxel per punto (divide MoonTile). X e Y da 0 a MoonTile. */
	static float MoonNoise(int32 X, int32 Y, int32 Cell, uint32 S)
	{
		const int32 N = MoonTile / Cell;
		const int32 Cx = FloorDiv(X, Cell), Cy = FloorDiv(Y, Cell);
		const float Fx = SmoothStep(0.f, 1.f, (X - Cx * Cell) / (float)Cell), Fy = SmoothStep(0.f, 1.f, (Y - Cy * Cell) / (float)Cell);
		auto V = [&](int32 I, int32 J) { return Hash01(Hash(Mod(I, N), Mod(J, N), S)) * 2.f - 1.f; };
		return FMath::Lerp(FMath::Lerp(V(Cx, Cy), V(Cx + 1, Cy), Fx), FMath::Lerp(V(Cx, Cy + 1), V(Cx + 1, Cy + 1), Fx), Fy);
	}

	FPlace FGenerator::MoonBaseOf(int32 Body)
	{
		FPlace P;
		P.Type = EPlace::MoonBase;
		P.Center = FIntPoint(Body * PlanetSpacing, 0);
		P.Ground = MoonGround;
		P.Radius = 34;
		P.Seed = Hash(Body, 77, 0x10A0u);
		P.Id = ((uint64)0x4D << 56) | (uint64)Body;
		return P;
	}

	FColumnSample FGenerator::SampleMoon(int32 X, int32 Y) const
	{
		const int32 Body = PlanetAt(X);
		const int32 Lx = X - Body * PlanetSpacing, Ly = Y;            // dal centro
		const int32 Px = Mod(Lx + MoonTile / 2, MoonTile), Py = Mod(Ly + MoonTile / 2, MoonTile);
		const uint32 S0 = Hash(Body, 5, Seed ^ 0x10ACu);
		FColumnSample S;
		S.Biome = EBiome::Ashlands;
		float H = 88.f + MoonNoise(Px, Py, 1024, S0) * 24.f + MoonNoise(Px, Py, 512, S0 + 1) * 15.f + MoonNoise(Px, Py, 128, S0 + 2) * 6.f
			+ MoonNoise(Px, Py, 32, S0 + 3) * 1.8f + MoonNoise(Px, Py, 8, S0 + 4) * 0.5f;
		float In = 9.f;        // la conca piu' vicina (in raggi)
		// tre misure di crateri: enormi, medi, piccoli
		static const struct { int32 Cell; float R0, R1, P, Deep; } Kinds[] = { { 1024, 190.f, 330.f, 0.6f, 0.16f }, { 256, 34.f, 96.f, 0.6f, 0.24f }, { 64, 7.f, 23.f, 0.42f, 0.3f } };
		for (int32 q = 0; q < 3; ++q)
		{
			const int32 Cell = Kinds[q].Cell, N = MoonTile / Cell;
			const int32 Cx = Px / Cell, Cy = Py / Cell;
			for (int32 j = Cy - 1; j <= Cy + 1; ++j)
			for (int32 i = Cx - 1; i <= Cx + 1; ++i)
			{
				const uint32 Hh = Hash(Mod(i, N), Mod(j, N), S0 + 100 + q);
				if (Hash01(Hh) > Kinds[q].P) { continue; }
				const float R = FMath::Lerp(Kinds[q].R0, Kinds[q].R1, FMath::Square(Hash01(Hh * 3u)));
				const float D = FVector2f(Px - (i + 0.2f + 0.6f * Hash01(Hh * 5u)) * Cell, Py - (j + 0.2f + 0.6f * Hash01(Hh * 7u)) * Cell).Size() / R;
				if (D >= 1.6f) { continue; }
				const float Deep = R * Kinds[q].Deep;
				if (D < 1.f) { H -= Deep * (1.f - FMath::Pow(D, 2.6f)); if (q == 0 && D < 0.14f) { H += Deep * 0.55f * (1.f - D / 0.14f); } }
				H += Deep * 0.28f * FMath::Max(0.f, 1.f - FMath::Abs(D - 1.f) / (D < 1.f ? 0.28f : 0.6f));
				In = FMath::Min(In, D);
			}
		}
		// la piana della base
		const float Rb = FVector2f(Lx, Ly).Size();
		H = FMath::Lerp((float)MoonGround, H, SmoothStep(70.f, 190.f, Rb));
		S.Height = FMath::Clamp(FMath::RoundToInt(H), WaterLevel + 4, 215);
		// di che cosa e' fatta
		const EPlanetLook L = (EPlanetLook)Planet(Body).Look;
		const uint32 Hc = Hash(X, Y, S0);
		const float Patch = MoonNoise(Px, Py, 64, S0 + 9) + 0.5f * MoonNoise(Px, Py, 16, S0 + 10);
		if (L == EPlanetLook::MoonIce) { S.Top = In < 0.8f ? (Hash01(Hc) < 0.8f ? Ice : AshSnow) : (Patch > 0.25f ? AshSnow : (Hash01(Hc) < 0.25f ? Ice : AshSnow)); S.Sub = Ice; }
		else if (L == EPlanetLook::MoonSulfur) { S.Top = In < 0.35f ? (Hash01(Hc) < 0.12f ? Ember : Scorched) : (Patch > 0.3f ? (uint8)DarkRock : (uint8)Sand); S.Sub = Patch > 0.3f ? DarkRock : Sand; }
		else { S.Top = In < 0.8f ? (Hash01(Hc) < 0.7f ? Ash : DarkRock) : (Patch > 0.35f ? (uint8)Rock : (Hash01(Hc) < 0.1f ? (uint8)Pebbles : (uint8)Ash)); S.Sub = Rock; }
		return S;
	}

	void FGenerator::GenerateMoon(int32 X0, int32 Y0, uint8* Out, FColumnSample* OutSamples) const
	{
		FStamp St{ Out, X0, Y0 };
		const int32 Body = PlanetAt(X0);
		const EPlanetLook L = (EPlanetLook)Planet(Body).Look;
		const FPlace Base = MoonBaseOf(Body);
		for (int32 ly = 0; ly < ChunkSize; ++ly)
		for (int32 lx = 0; lx < ChunkSize; ++lx)
		{
			const FColumnSample S = SampleMoon(X0 + lx, Y0 + ly);
			uint8* Col = Out + lx + ly * ChunkSize;
			Col[0] = Bedrock;
			for (int32 z = 1; z < S.Height; ++z)
			{
				Col[z * ChunkSize * ChunkSize] = z == S.Height - 1 ? S.Top : (z >= S.Height - 5 ? S.Sub : (z < S.Height - 18 ? DarkRock : Rock));
			}
			if (OutSamples) { OutSamples[lx + ly * ChunkSize] = S; }
		}
		// i massi e, piu' rari, i cristalli (celle da 32 voxel: la mappa si ripete giusta)
		constexpr int32 Cell = 32;
		const int32 C0x = FloorDiv(X0, Cell), C0y = FloorDiv(Y0, Cell), N = MoonTile / Cell;
		for (int32 cy = C0y - 1; cy <= C0y + 1; ++cy)
		for (int32 cx = C0x - 1; cx <= C0x + 1; ++cx)
		{
			const uint32 H = Hash(Mod(cx - Body * PlanetSpacing / Cell, N), Mod(cy, N), Seed ^ (0xB011u + Body));
			const float K = Hash01(H);
			if (K > 0.34f) { continue; }
			const int32 Bx = cx * Cell + 5 + (int32)(Hash01(H * 3u) * 22.f), By = cy * Cell + 5 + (int32)(Hash01(H * 5u) * 22.f);
			if (FVector2f(Bx - Base.Center.X, By - Base.Center.Y).Size() < Base.Radius + 22) { continue; }
			const int32 G = Sample(Bx, By).Height;
			if (K < 0.26f)
			{
				const float R = 1.2f + 3.4f * FMath::Square(Hash01(H * 7u));
				const uint8 A = L == EPlanetLook::MoonIce ? Ice : DarkRock, B = L == EPlanetLook::MoonSulfur ? Sand : Rock;
				St.Sphere(FVector(Bx, By, G + R * 0.35f), R, [A, B, H](const FVector& D, float) { return Hash01(Hash((int32)(D.X * 2.f), (int32)(D.Y * 2.f + D.Z * 7.f), H)) < 0.35f ? B : A; });
			}
			else
			{
				FRng Rn(H);
				for (int32 i = 0; i < 5; ++i)
				{
					const FVector A(Bx, By, G - 1);
					St.Line(A, A + FVector(Rn.R(-4.f, 4.f), Rn.R(-4.f, 4.f), Rn.R(4.f, 11.f)), i == 0 ? 1.1f : 0.5f, L == EPlanetLook::MoonSulfur ? HaloGold : Ice);
				}
			}
		}
		if (FMath::Abs(X0 + 16 - Base.Center.X) < 80 && FMath::Abs(Y0 + 16 - Base.Center.Y) < 80) { StampPlace(St, Base); }
	}

	// ------------------------------------------------------------------
	// LA BASE DELLA LUNA: il recinto, la sala di comando aperta al centro, i quattro motori che spingono la luna
	// ------------------------------------------------------------------
	void StampMoonBase(FStamp& St, const FPlace& P)
	{
		const int32 G = P.Ground, CX = P.Center.X, CY = P.Center.Y;
		for (int32 y = -34; y <= 34; ++y)
		for (int32 x = -34; x <= 34; ++x)
		{
			const float R = FVector2f((float)x, (float)y).Size();
			if (R > 34.f) { continue; }
			const bool bRoad = FMath::Abs(x) <= 3 || FMath::Abs(y) <= 3;
			St.Put(CX + x, CY + y, G - 1, R > 32.5f ? Hazard : (bRoad ? ((x + y) % 6 == 0 ? NeonCyan : Hull) : ((FloorDiv(x, 4) + FloorDiv(y, 4)) % 2 ? Concrete : ConcreteDark)), true);
			St.Put(CX + x, CY + y, G - 2, ConcreteDark, true);
			for (int32 z = G; z < G + 40; ++z) { if (St.Get(CX + x, CY + y, z)) { St.Put(CX + x, CY + y, z, 0, true); } }
			// il muro, con quattro porte sulle strade
			if (R > 30.5f && R <= 32.5f && FMath::Min(FMath::Abs(x), FMath::Abs(y)) > 4)
			{
				for (int32 z = 0; z < 6; ++z) { St.Put(CX + x, CY + y, G + z, z == 4 ? NeonCyan : (z == 5 ? Hazard : Hull)); }
			}
		}
		// la sala di comando: pedana, colonne, tetto ad anello, l'antenna
		for (int32 y = -7; y <= 7; ++y)
		for (int32 x = -7; x <= 7; ++x)
		{
			const float R = FVector2f((float)x, (float)y).Size();
			if (R <= 7.4f) { St.Put(CX + x, CY + y, G, R > 6.4f ? Hazard : Hull); }
			if (R <= 7.4f && R > 3.2f) { St.Put(CX + x, CY + y, G + 11, R > 6.4f ? NeonCyan : Steel); }
		}
		for (int32 sx = -1; sx <= 1; sx += 2)
		for (int32 sy = -1; sy <= 1; sy += 2)
		{
			St.Line(FVector(CX + sx * 4.5f, CY + sy * 4.5f, G + 1), FVector(CX + sx * 4.5f, CY + sy * 4.5f, G + 11), 0.9f, Steel);
			St.Line(FVector(CX + sx * 4.f, CY + sy * 4.f, G + 12), FVector(CX, CY, G + 22), 0.5f, Steel);
			// il motore: un ugello alto, col fuoco dentro, e il tubo che lo collega alla sala
			const int32 Ex = CX + sx * 18, Ey = CY + sy * 18;
			for (int32 z = 0; z < 20; ++z)
			{
				const float Ro = z < 4 ? 6.5f : (z < 11 ? 5.f : 5.f + (z - 11) * 0.33f);
				for (int32 y = -9; y <= 9; ++y)
				for (int32 x = -9; x <= 9; ++x)
				{
					const float R = FVector2f((float)x, (float)y).Size();
					if (R > Ro) { continue; }
					uint8 T = 0;
					if (z < 5) { T = R > Ro - 1.f ? Hull : (z == 4 && R < 3.5f ? Ember : Steel); }
					else if (R > Ro - 1.6f) { T = z == 11 || z == 19 ? Hazard : (z % 4 == 0 ? Steel : Hull); }
					if (T) { St.Put(Ex + x, Ey + y, G + z, T); }
				}
			}
			St.Line(FVector(CX + sx * 13.f, CY + sy * 13.f, G + 1), FVector(CX + sx * 6.f, CY + sy * 6.f, G + 1), 0.9f, Pipe);
			// casse e fari
			St.Put(CX + sx * 9, CY + sy * 24, G, CrateMil);
			St.Put(CX + sx * 10, CY + sy * 24, G, sx == sy ? CrateMil : Crate);
			St.Line(FVector(CX + sx * 27, CY + sy * 9, G), FVector(CX + sx * 27, CY + sy * 9, G + 7), 0.5f, Steel);
			St.Put(CX + sx * 27, CY + sy * 9, G + 8, Lamp);
		}
		St.Line(FVector(CX, CY, G + 22), FVector(CX, CY, G + 34), 0.5f, Steel);
		St.Put(CX, CY, G + 35, NeonRed);
		// il quadro di comando (F: Terra/EyeMoons.cpp)
		for (int32 x = -1; x <= 1; ++x) { St.Put(CX + x, CY, G + 1, Hull); St.Put(CX + x, CY, G + 2, ConsoleLit); }
	}
}
