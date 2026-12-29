// EYE IN THE SKY - (Claude di Manu) LE CASERME DENTRO IL MONDO A BLOCCHI: rase al suolo, riscritte, ricostruite dagli operai.
//
// Il progetto sta in EyeBarracksPlan, la guerra in EyeBarracks.cpp. Qui c'e' il lavoro sui blocchi: chi ospita decide
// (SetBase, CrumbleBase, BuildBase) e gli altri computer ricevono gli stessi blocchi, piu' il segno BaseMark quando una
// caserma cambia tutta insieme.
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeVoxelWorld.h"

#include "Net/EyeNet.h"

using namespace EyeTerra;

namespace
{
	/** Un ragnatela, un cavo, un ferro: dalla pioggia non riparano (come in EyeVoxelWorld.cpp). */
	bool IsThinBlock(uint8 T) { T &= 0x7F; return T == 0 || T == Web || T == Cable || T == Rebar; }
}

bool AEyeVoxelWorld::IsBaseLocked(const FIntVector& V) const
{
	const int32 P = EyeBase::PointAt(Gen, V.X, V.Y);
	if (P < 0) { return false; }
	return V.Z < EyeBase::Sites(Gen)[P].Ground || EyeConquest::IsShielded(this, P);
}

void AEyeVoxelWorld::SetBase(int32 Point, int32 Style, bool bRazed)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(Gen);
	if (!Sites.IsValidIndex(Point)) { return; }
	EyeBase::SetState(Point, { (uint8)FMath::Clamp(Style, 0, 3), bRazed });
	RestampBase(Point);
	if (bNetSync)
	{
		const EyeBase::FSite& S = Sites[Point];
		if (AEyeNetState* NS = AEyeNetState::Get(this))
		{
			NS->OnBaseMark(FIntVector(S.At.X, S.At.Y, S.Ground), (uint8)(BaseMark + FMath::Clamp(Style, 0, 3) + (bRazed ? 4 : 0)), EyeBase::Plan(Style, S.Size).Box);
		}
	}
}

void AEyeVoxelWorld::RestampBase(int32 Point)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(Gen);
	if (!Sites.IsValidIndex(Point)) { return; }
	const EyeBase::FSite& S = Sites[Point];
	const EyeBase::FState St = EyeBase::StateOf(S, Point);
	const EyeBase::FPlan& P = EyeBase::Plan(St.Style, S.Size);
	const int32 Ax = S.At.X - P.Box, Bx = S.At.X + P.Box, Ay = S.At.Y - P.Box, By = S.At.Y + P.Box;
	for (int32 cy = FloorDiv(Ay, ChunkSize); cy <= FloorDiv(By - 1, ChunkSize); ++cy)
	for (int32 cx = FloorDiv(Ax, ChunkSize); cx <= FloorDiv(Bx - 1, ChunkSize); ++cx)
	{
		const FIntPoint K(cx, cy);
		PendingRemote.Remove(K);
		FEyeVoxColumn* C = FindColumn(K);
		if (!C || !C->bGenerated) { continue; }
		uint8 Mask = 0;
		for (int32 y = FMath::Max(Ay, cy * ChunkSize); y < FMath::Min(By, (cy + 1) * ChunkSize); ++y)
		for (int32 x = FMath::Max(Ax, cx * ChunkSize); x < FMath::Min(Bx, (cx + 1) * ChunkSize); ++x)
		{
			const FIntPoint L = S.ToLocal(x, y);
			const int32 Lx = x - cx * ChunkSize, Ly = y - cy * ChunkSize;
			int32 Roof = S.Ground - 1;
			for (int32 z = S.Ground - 1; z < WorldHeight; ++z)
			{
				const uint8 T = z < S.Ground ? P.Pad[(L.X + P.Box) + (L.Y + P.Box) * P.W()] : (St.bRazed ? 0 : P.Get(L.X, L.Y, z - S.Ground));
				if (!IsThinBlock(T)) { Roof = z; }
				FEyeVoxSection& Sec = C->Sections[z >> 5];
				const int32 I = Idx(Lx, Ly, z & 31);
				if (Sec.Get(I) == T) { continue; }
				Sec.Edit()[I] = T;
				Mask |= 1 << (z >> 5);
				if ((z & 31) == 0 && z > 0) { Mask |= 1 << ((z >> 5) - 1); }
				if ((z & 31) == 31 && z < WorldHeight - 1) { Mask |= 1 << ((z >> 5) + 1); }
			}
			if (C->Roof.Num()) { C->Roof[Lx + ChunkSize * Ly] = (uint8)FMath::Clamp(Roof, 0, 255); }
		}
		if (!Mask) { continue; }
		// da ridisegnare: questa e i bordi di quelle accanto
		for (int32 dy = -1; dy <= 1; ++dy) for (int32 dx = -1; dx <= 1; ++dx)
		{
			const FIntPoint N = K + FIntPoint(dx, dy);
			if (FEyeVoxColumn* Nc = FindColumn(N))
			{
				const uint8 M = Mask & (Nc->MeshedMask | Nc->PendingMask);
				if (M) { Nc->DirtyMask |= M; DirtyColumns.Add(N); }
			}
		}
	}
	auto InBox = [&](const FIntVector& V) { return V.X >= Ax && V.X < Bx && V.Y >= Ay && V.Y < By; };
	for (auto It = BlockDamage.CreateIterator(); It; ++It) { if (InBox(It.Key())) { It.RemoveCurrent(); } }
	for (auto It = PendingCollapse.CreateIterator(); It; ++It) { if (InBox(*It)) { It.RemoveCurrent(); } }
	for (auto It = Broken.CreateIterator(); It; ++It) { if (InBox(*It)) { It.RemoveCurrent(); } }
	LoadSeeds.RemoveAll(InBox);
	BaseTouched.Add(Point);
}

float AEyeVoxelWorld::MeasureBase(int32 Point, int32 Style) const
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(Gen);
	if (!Sites.IsValidIndex(Point)) { return -1.f; }
	const EyeBase::FSite& S = Sites[Point];
	const EyeBase::FPlan& P = EyeBase::Plan(Style, S.Size);
	int32 Have = 0;
	for (int32 I : P.Solid)
	{
		const uint8 T = GetVoxel(S.ToWorld(P.Cell(I)));
		if (T == 255) { return -1.f; }
		Have += T != 0 ? 1 : 0;
	}
	return P.Solid.Num() ? Have / (float)P.Solid.Num() : 0.f;
}

void AEyeVoxelWorld::CrumbleBase(int32 Point)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(Gen);
	if (!Sites.IsValidIndex(Point)) { return; }
	const EyeBase::FSite& S = Sites[Point];
	const EyeBase::FPlan& P = EyeBase::Plan(EyeBase::StateOf(S, Point).Style, S.Size);
	// a lastre di otto strati, divise in quattro: cadono una dopo l'altra come un palazzo vero
	TMap<int32, TArray<FIntVector>> Bands;
	for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x)
	for (int32 z = 0; z < P.Top; ++z)
	{
		const FIntVector V = S.ToWorld(FIntVector(x, y, z));
		const uint8 T = GetVoxel(V);
		if (T != 0 && T != 255) { Bands.FindOrAdd((z / 8) * 4 + (x < 0 ? 1 : 0) + (y < 0 ? 2 : 0)).Add(V); }
	}
	TArray<int32> Keys;
	Bands.GetKeys(Keys);
	Keys.Sort();
	TGuardValue<bool> Guard(bLoadFalling, true);
	TGuardValue<bool> Edit(bBaseEdit, true);
	for (int32 k : Keys) { SpawnFalling(Bands[k]); }
}

void AEyeVoxelWorld::ShowHulls(const TArray<FIntVector>& Cells, bool bOn)
{
	TGuardValue<bool> Edit(bBaseEdit, true);
	TGuardValue<bool> Quiet(bNetSync, false);
	const uint8 From = bOn ? (uint8)EyeTerra::Air : (uint8)EyeTerra::HiddenHull, To = bOn ? (uint8)EyeTerra::HiddenHull : (uint8)EyeTerra::Air;
	for (const FIntVector& V : Cells) { if ((GetVoxel(V) & 0x7F) == From) { SetVoxel(V, To); } }
}

int32 AEyeVoxelWorld::BuildBase(int32 Point, int32 Style, int32 Num, FVector* OutAt)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(Gen);
	if (!Sites.IsValidIndex(Point)) { return 0; }
	const EyeBase::FSite& S = Sites[Point];
	const EyeBase::FPlan& P = EyeBase::Plan(Style, S.Size);
	TGuardValue<bool> Edit(bBaseEdit, true);
	int32 Left = 0, Done = 0;
	const bool bNoHeart = EyeHalls::IsNew(Style, S.Size) && EyeConquest::HeartHP(this, Point) == 0 && EyeConquest::BarracksHP(this, Point) > 0;   // il cuore si rifa' a parte
	// (solo i blocchi del cuore: scale, parapetti e labbra hanno anche loro blocchi nascosti, e quelli si rifanno)
	TSet<int32> Heart;
	if (bNoHeart) { TArray<FIntVector> In; EyeHalls::HeartCells(Style, S.Size, In); for (const FIntVector& V : In) { if (P.In(V.X, V.Y, V.Z)) { Heart.Add(P.Id(V.X, V.Y, V.Z)); } } }
	for (int32 I : P.Solid)
	{
		if (Heart.Contains(I)) { continue; }
		const FIntVector V = S.ToWorld(P.Cell(I));
		const uint8 T = GetVoxel(V);
		if (T == 255) { return -1; }
		if ((T & 0x7F) == P.Cells[I]) { continue; }
		++Left;
		if (Done >= Num) { continue; }
		// niente mattoni addosso a un giocatore: quel posto si fa dopo
		bool bBusy = false;
		for (const FVector& F : BuildKeepOut) { bBusy |= FMath::Abs(F.X - (V.X + 0.5) * VoxelSize) < 75.f && FMath::Abs(F.Y - (V.Y + 0.5) * VoxelSize) < 75.f && (V.Z + 1) * VoxelSize > F.Z - 10.f && V.Z * VoxelSize < F.Z + 200.f; }
		if (bBusy) { continue; }
		SetVoxel(V, P.Cells[I]);
		if (OutAt) { *OutAt = VoxelCenter(V); }
		++Done;
	}
	return Left;
}
