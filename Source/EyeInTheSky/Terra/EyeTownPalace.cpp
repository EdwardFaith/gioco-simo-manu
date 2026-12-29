// EYE IN THE SKY - (Claude delle costruzioni) DOVE STANNO I PALAZZI DELLE CAPITALI.
// La piazza del governo resta com'e' (li' c'e' la caserma grande, il punto da conquistare): il palazzo le sorge di fronte, su quattro lotti con
// l'incrocio in mezzo, la porta verso la piazza. Il posto esce dal seme della citta', quindi e' uguale su tutti i computer.
#include "Terra/EyeTerraSculpt.h"
#include "Misc/ScopeRWLock.h"

using namespace EyeTerra;

namespace EyeTown
{
	bool PalaceSpot(const FCity& C, FIntPoint& OutAt, int32& OutTurn)
	{
		if (C.Capital > 2 || C.Kind != 0) { return false; }
		struct FSpot { FIntPoint At = FIntPoint::ZeroValue; int32 Turn = -1; };
		static FRWLock Gate;
		static TMap<FIntVector, FSpot> Known;
		const FIntVector Key(C.Center.X, C.Center.Y, (int32)C.Seed);
		{
			FReadScopeLock R(Gate);
			if (const FSpot* F = Known.Find(Key)) { OutAt = F->At; OutTurn = F->Turn; return F->Turn >= 0; }
		}
		constexpr int32 LP = FGenerator::LotPitch;
		const FIntPoint Core = FGenerator::CityCoreSpot(C);
		const FIntPoint CoreLot(FloorDiv(Core.X - C.Center.X, LP), FloorDiv(Core.Y - C.Center.Y, LP));
		auto Free = [&](int32 X, int32 Y)
		{
			const float Dx = (X + 0.5f) * LP, Dy = (Y + 0.5f) * LP;
			if (FMath::Sqrt(Dx * Dx + Dy * Dy) > C.Radius - 40.f || FIntPoint(X, Y) == CoreLot) { return false; }
			if (C.Center == FIntPoint(0, 0) && X == 1 && Y == -3) { return false; }   // il lotto dell'addestramento
			return !FGenerator::IsCityPlaza(C, X, Y) && !FGenerator::IsCapitalBase(C, X, Y) && !FGenerator::IsBarracksLot(C, X, Y);
		};
		FSpot Best;
		int32 BestKey = MAX_int32;
		for (int32 j = -7; j <= 7; ++j) for (int32 i = -7; i <= 7; ++i)
		{
			const int32 Rank = (i * i + j * j) * 16 + (int32)(Hash(i, j, C.Seed ^ 0x9A1Au) & 15u);   // il piu' vicino alla piazza
			if (Rank >= BestKey || !Free(i - 1, j - 1) || !Free(i, j - 1) || !Free(i - 1, j) || !Free(i, j)) { continue; }
			BestKey = Rank;
			Best.At = FIntPoint(C.Center.X + i * LP + FGenerator::StreetWidth / 2, C.Center.Y + j * LP + FGenerator::StreetWidth / 2);
			Best.Turn = FMath::Abs(i) >= FMath::Abs(j) ? (i > 0 ? 2 : 0) : (j > 0 ? 3 : 1);
		}
		{ FWriteScopeLock W(Gate); Known.Add(Key, Best); }
		OutAt = Best.At; OutTurn = Best.Turn;
		return Best.Turn >= 0;
	}

	bool PalaceLot(const FCity& C, int32 LotX, int32 LotY, FBuilding& B)
	{
		FIntPoint At; int32 Turn;
		if (!PalaceSpot(C, At, Turn)) { return false; }
		const int32 X = FloorDiv(At.X - C.Center.X, FGenerator::LotPitch), Y = FloorDiv(At.Y - C.Center.Y, FGenerator::LotPitch);
		if (LotX < X - 1 || LotX > X || LotY < Y - 1 || LotY > Y) { return false; }
		if (LotX != X || LotY != Y) { return true; }   // gli altri tre: liberi
		B.bValid = true;
		B.Scene = 9;
		B.Seed = Hash(X, Y, C.Seed ^ 0x9A1Bu);
		B.Style = (uint8)C.Capital;
		B.Wall = C.Capital == 0 ? RustMetal : (C.Capital == 1 ? Marble : Dirt);
		B.Ground = C.Ground;
		B.Min = At - FIntPoint(38, 38);   // da lontano si vede il corpo di mezzo, non tutta la base
		B.Max = At + FIntPoint(38, 38);
		B.Height = FMath::Min(TownHeight(B.Style, -1), WorldHeight - C.Ground - 6);
		return true;
	}

	void StampPalaces(const FGenerator& Gen, FStamp& St)
	{
		int32 Cx = St.X0 + ChunkSize / 2, Cy = St.Y0 + ChunkSize / 2;
		const int32 Ox = Cx, Oy = Cy;
		WrapVoxel(Cx, Cy);
		FCity C; FIntPoint At; int32 Turn;
		if (!Gen.FindCity(Cx, Cy, C) || !PalaceSpot(C, At, Turn)) { return; }
		At += FIntPoint(Ox - Cx, Oy - Cy);   // oltre il bordo del mondo: la copia
		if (At.X + 58 < St.X0 || At.X - 58 > St.X0 + ChunkSize || At.Y + 58 < St.Y0 || At.Y - 58 > St.Y0 + ChunkSize) { return; }
		FSculptor S{ St, FVector3f((float)At.X, (float)At.Y, (float)C.Ground), Turn, C.Seed };
		const FPalette P = PaletteOf((uint8)C.Capital, PlanetAt(Cx));
		S.Vol(FVector3f(-57.f, -57.f, 0.f), FVector3f(57.f, 57.f, 124.f), [](const FVector3f& L) -> uint8 { return L.Z > 0.f && FMath::Max(FMath::Abs(L.X), FMath::Abs(L.Y)) < 57.f ? FSculptor::Dig : (uint8)0; });
		Plaza(S, P, 56.f, (uint8)C.Capital);
		StampPalace(S, P, 56.f, (uint8)C.Capital, true);
	}
}
