// EYE IN THE SKY - (Claude di Manu) LA MAPPA VERA DEL PIANETA (vedi EyeGroundMap.h).
#include "Space/EyeGroundMap.h"
#include "Terra/EyeCruiserTown.h"

#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

using namespace EyeTerra;

namespace EyeGroundMapImpl
{
	constexpr int32 LP = FGenerator::LotPitch;
	constexpr int32 SW = FGenerator::StreetWidth;
	constexpr int32 MapN = 2048;
	constexpr int32 HalfN = 1024;

	struct FMapData
	{
		TArray<FColor> Px;
		FLinearColor Avg = FLinearColor::Gray;
	};

	TSharedPtr<FMapData> Paint(const FGenerator Gen, int32 Planet)
	{
		const double T0 = FPlatformTime::Seconds();
		TSharedPtr<FMapData> Out = MakeShared<FMapData>();
		const int32 Wide = TileOf(Planet), LotN = Wide / LP;
		const int32 X0 = Planet * PlanetSpacing - Wide / 2, Y0 = -Wide / 2;
		// i lotti della citta' (una volta sola)
		TArray<FSprawlLot> Lots;
		Lots.SetNum(LotN * LotN);
		const int32 AX0 = FloorDiv(X0, LP), AY0 = FloorDiv(Y0, LP);
		ParallelFor(LotN, [&](int32 j) { for (int32 i = 0; i < LotN; ++i) { Lots[i + j * LotN] = Gen.SprawlLot(AX0 + i, AY0 + j); } }, EParallelForFlags::BackgroundPriority);
		// il terreno, un punto ogni 8 m
		TArray<FLinearColor> Col;
		TArray<float> Hgt;
		Col.SetNum(HalfN * HalfN);
		Hgt.SetNum(HalfN * HalfN);
		const double HS = (double)Wide / HalfN;
		ParallelFor(HalfN, [&](int32 j)
		{
			for (int32 i = 0; i < HalfN; ++i)
			{
				const FColumnSample S = Gen.SampleNow(X0 + (int32)((i + 0.5) * HS), Y0 + (int32)((j + 0.5) * HS));
				FLinearColor C = Block(S.Biome == EBiome::City ? (uint8)ConcreteDark : S.Top).Color;
				if (S.Biome == EBiome::City) { C = FMath::Lerp(C, Block(S.Top).Color, 0.5f); }
				if (S.Biome == EBiome::EyeForest) { C = FMath::Lerp(C, Block(Bark).Color, 0.35f); }
				if (S.Biome == EBiome::Fungal) { C = FMath::Lerp(C, Block(FungusCap).Color, 0.3f); }
				Col[i + j * HalfN] = C;
				Hgt[i + j * HalfN] = (float)S.Height;
			}
		}, EParallelForFlags::BackgroundPriority);
		Out->Px.SetNumUninitialized(MapN * MapN);
		const double S = (double)Wide / MapN;
		auto LotAt = [&](int32 X, int32 Y) -> const FSprawlLot& { return Lots[(X / LP) % LotN + ((Y / LP) % LotN) * LotN]; };   // X, Y da 0 a PlanetTile
		TArray<FLinearColor> RowSum;
		RowSum.Init(FLinearColor(0, 0, 0, 0), MapN);
		const FLinearColor Road = Block(Asphalt).Color * 0.8f;
		ParallelFor(MapN, [&](int32 j)
		{
			for (int32 i = 0; i < MapN; ++i)
			{
				const int32 hi = i / 2, hj = j / 2;
				// il terreno (sfumato fra i punti) e il rilievo: i pendii verso il sole piu' chiari
				const float fx = (i & 1) ? 0.25f : -0.25f, fy = (j & 1) ? 0.25f : -0.25f;
				auto W1 = [](int32 V) { return (V + HalfN) % HalfN; };
				const int32 ni = W1(hi + (fx > 0 ? 1 : -1)), nj = W1(hj + (fy > 0 ? 1 : -1));
				const float ax = FMath::Abs(fx), ay = FMath::Abs(fy);
				FLinearColor C = (Col[hi + hj * HalfN] * (1 - ax) + Col[ni + hj * HalfN] * ax) * (1 - ay) + (Col[hi + nj * HalfN] * (1 - ax) + Col[ni + nj * HalfN] * ax) * ay;
				const float H = Hgt[hi + hj * HalfN];
				const float Slope = (H - Hgt[W1(hi + 1) + hj * HalfN]) + (H - Hgt[hi + W1(hj + 1) * HalfN]);
				C *= FMath::Clamp(1.f - Slope * 0.035f, 0.45f, 1.5f);
				const int32 X = (int32)((i + 0.5) * S), Y = (int32)((j + 0.5) * S);
				const FSprawlLot& L = LotAt(X, Y);
				const int32 lx = X % LP, ly = Y % LP;
				if (H < WaterLevel)
				{
					const float D = FMath::Clamp((WaterLevel - H) / 22.f, 0.f, 1.f);
					C = FMath::Lerp(FMath::Lerp(C, FLinearColor(0.035f, 0.09f, 0.085f), 0.7f), FLinearColor(0.008f, 0.022f, 0.032f), FMath::Sqrt(D));
				}
				else if ((L.bStreets || L.bDistrict) && !InImpact(X0 + X, Y0 + Y, 1.12f) && (lx < SW || ly < SW))
				{
					C = FMath::Lerp(Road, C, L.bDistrict ? 0.05f : FMath::Clamp(L.Collapsed * 1.1f, 0.15f, 0.9f));
				}
				// il tetto
				auto In = [&](const FSprawlLot& Q, int32 Px, int32 Py)
				{
					if (!Q.B.bValid) { return false; }
					const int32 Vx = X0 + Px, Vy = Y0 + Py;
					if (InImpact(Vx, Vy, 1.12f)) { return false; }   // (Claude di Simo) sotto una luna caduta niente palazzi
					return Vx >= Q.B.Min.X && Vx <= Q.B.Max.X && Vy >= Q.B.Min.Y && Vy <= Q.B.Max.Y;
				};
				float Top = H;
				if (In(L, X, Y))
				{
					const float N = Hash01(Hash(i / 2, j / 2, L.B.Seed));
					C = Block(L.B.Wall).Color * (0.75f + 0.35f * Hash01(L.B.Seed * 3u));
					if (N < L.B.Ruin * 0.6f) { C *= 0.35f; }   // il tetto bucato
					Top = L.B.Ground + L.B.Height * (1.f - 0.4f * L.B.Ruin);
				}
				// l'ombra dei palazzi (sole basso da un lato)
				for (int32 k = 1; k <= 6; ++k)
				{
					const int32 Px = (X + k * 7) % Wide, Py = (Y + k * 4) % Wide;
					const FSprawlLot& Q = LotAt(Px, Py);
					if (In(Q, Px, Py) && Q.B.Ground + Q.B.Height * (1.f - 0.4f * Q.B.Ruin) > Top + k * 8.f) { C *= 0.42f; break; }
				}
				C.A = 1.f;
				RowSum[j] += C;
				Out->Px[i + j * MapN] = C.ToFColorSRGB();
			}
		}, EParallelForFlags::BackgroundPriority);
		FLinearColor Sum(0, 0, 0, 0);
		for (const FLinearColor& R : RowSum) { Sum += R; }
		Out->Avg = Sum / (float)(MapN * MapN);
		UE_LOG(LogTemp, Display, TEXT("EyeGroundMap: mappa del pianeta %d fatta in %.2f s (colore medio %.3f %.3f %.3f)"), Planet, FPlatformTime::Seconds() - T0, Out->Avg.R, Out->Avg.G, Out->Avg.B);
		return Out;
	}

	/** Le copie sempre piu' piccole (mip), gia' nel formato giusto: si fanno nell'altro thread. */
	UTexture2D* MakeTexture(const TArray<FColor>& Px, int32 W, int32 H)
	{
		UTexture2D* T = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
		if (!T) { return nullptr; }
		T->SRGB = true;
		T->AddressX = TA_Wrap;
		T->AddressY = TA_Wrap;
		T->Filter = TF_Trilinear;
		FTexturePlatformData* PD = T->GetPlatformData();
		void* Data = PD->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Data, Px.GetData(), (int64)W * H * 4);
		PD->Mips[0].BulkData.Unlock();
		const FColor* Prev = Px.GetData();
		TArray<FColor> Keep;
		while (W >= 8)
		{
			const int32 MW = W / 2, MH = H / 2;
			TArray<FColor> Mip;
			Mip.SetNumUninitialized(MW * MH);
			const FColor* Src = Prev;
			const int32 PW = W;
			ParallelFor(MH, [&Mip, Src, PW, MW](int32 y)
			{
				for (int32 x = 0; x < MW; ++x)
				{
					const FColor& A = Src[(y * 2) * PW + x * 2];
					const FColor& B = Src[(y * 2) * PW + x * 2 + 1];
					const FColor& C = Src[(y * 2 + 1) * PW + x * 2];
					const FColor& D = Src[(y * 2 + 1) * PW + x * 2 + 1];
					Mip[y * MW + x] = FColor((A.R + B.R + C.R + D.R) / 4, (A.G + B.G + C.G + D.G) / 4, (A.B + B.B + C.B + D.B) / 4, 255);
				}
			});
			FTexture2DMipMap* M = new FTexture2DMipMap(MW, MH, 1);
			PD->Mips.Add(M);
			M->BulkData.Lock(LOCK_READ_WRITE);
			FMemory::Memcpy(M->BulkData.Realloc((int64)MW * MH * 4), Mip.GetData(), (int64)MW * MH * 4);
			M->BulkData.Unlock();
			Keep = MoveTemp(Mip);
			Prev = Keep.GetData();
			W = MW;
			H = MH;
		}
		T->UpdateResource();
		return T;
	}

	struct FEntry
	{
		int32 Planet = -1;
		TFuture<TSharedPtr<FMapData>> Job;
		TStrongObjectPtr<UTexture2D> Tex;
		FLinearColor Avg = FLinearColor::Gray;
		double Used = 0.0;
	};
}

static bool bForgetMaps = false;
void EyeGroundMap::Forget() { bForgetMaps = true; }

UTexture2D* EyeGroundMap::Get(const FGenerator& Gen, int32 Planet, FLinearColor& OutAvg)
{
	using namespace EyeGroundMapImpl;
	check(IsInGameThread());
	static FEntry Entries[2];
	const double Now = FPlatformTime::Seconds();
	if (bForgetMaps)
	{
		bool bBusy = false;   // quella che si sta facendo e' gia' vecchia: si aspetta che finisca
		for (FEntry& K : Entries) { if (K.Job.IsValid() && !K.Job.IsReady()) { bBusy = true; continue; } K.Job = TFuture<TSharedPtr<FMapData>>(); K.Planet = -1; K.Used = 0.0; }
		bForgetMaps = bBusy;
	}
	FEntry* E = nullptr;
	for (FEntry& K : Entries) { if (K.Planet == Planet) { E = &K; } }
	if (!E)
	{
		// al posto di quella usata meno di recente (se non la si sta ancora facendo)
		for (FEntry& K : Entries)
		{
			if (K.Job.IsValid() && !K.Job.IsReady()) { continue; }
			if (!E || K.Used < E->Used) { E = &K; }
		}
		if (!E) { return nullptr; }
		E->Planet = Planet;
		E->Tex.Reset();
		const FGenerator G = Gen;
		E->Job = Async(EAsyncExecution::Thread, [G, Planet]() { return Paint(G, Planet); });
	}
	E->Used = Now;
	if (!E->Tex.IsValid() && E->Job.IsValid() && E->Job.IsReady())
	{
		const TSharedPtr<FMapData> D = E->Job.Get();
		E->Job = TFuture<TSharedPtr<FMapData>>();
		E->Avg = D->Avg;
		E->Tex.Reset(MakeTexture(D->Px, MapN, MapN));
	}
	OutAvg = E->Avg;
	return E->Tex.Get();
}

void EyeGroundMap::Houses(const FGenerator& Gen, const FVector& Center, double Extent, TArray<FFarHouse>& Out)
{
	// (Claude di Manu) le rovine immense: si vedono da lontano, come punti di riferimento
	auto Megas = [&](int32 Cell, double Far, bool bCity)
	{
		const double Cu = Cell * VoxelSize; const int32 N = FMath::CeilToInt(FMath::Min(Far, Extent) / Cu), Mx = FMath::FloorToInt(Center.X / Cu), My = FMath::FloorToInt(Center.Y / Cu);
		TArray<FMegaPart> Parts;
		for (int32 j = -N; j <= N; ++j) for (int32 i = -N; i <= N; ++i)
		{
			FGenerator::FRelic Re; if (!(bCity ? Gen.MegaIn(Mx + i, My + j, Re) : Gen.RelicIn(Mx + i, My + j, Re)) || Re.Kind < 10 || InImpact((int32)Re.X, (int32)Re.Y, 1.12f) || EyeCruiserTown::Covers((int32)Re.X, (int32)Re.Y)) { continue; }
			Parts.Reset(); MegaShape(Re.Kind, Re.Seed, Parts);
			for (const FMegaPart& Pt : Parts)
			{
				FFarHouse H; H.Color = Block(Concrete).Color * 0.9f; H.bRound = Pt.bRound; H.Foot = Re.Z * VoxelSize;
				H.Mid = FVector2D(Re.X * VoxelSize - Center.X, Re.Y * VoxelSize - Center.Y);
				H.Pos = FVector(H.Mid.X + Pt.At.X * VoxelSize, H.Mid.Y + Pt.At.Y * VoxelSize, H.Foot - 100.0); H.Size = FVector(Pt.Size.X * VoxelSize, Pt.Size.Y * VoxelSize, Pt.H * VoxelSize + 100.0);
				Out.Add(H);
			}
		}
	};
	Megas(FGenerator::MegaCell, 320000.0, true);
	Megas(FGenerator::RelicCell, 120000.0, false);
	const double Lot = FGenerator::LotPitch * VoxelSize;
	const int32 R = FMath::CeilToInt(Extent / Lot);
	const int32 CX = FMath::FloorToInt(Center.X / Lot), CY = FMath::FloorToInt(Center.Y / Lot);
	for (int32 j = -R; j <= R; ++j)
	{
		for (int32 i = -R; i <= R; ++i)
		{
			if (i * i + j * j > R * R) { continue; }
			const FSprawlLot Lt = Gen.SprawlLot(CX + i, CY + j);
			const FBuilding& B = Lt.B;
			if (!B.bValid || B.Kind != 0) { continue; }
			if (InImpact(B.Min.X, B.Min.Y, 1.12f)) { continue; }   // (Claude di Simo) rasi al suolo da una luna
			if (EyeCruiserTown::Covers((B.Min.X + B.Max.X) / 2, (B.Min.Y + B.Max.Y) / 2)) { continue; }   // (Claude delle costruzioni) schiacciati da un incrociatore
			// (Claude di Manu) LA STESSA SAGOMA DI QUELLI A BLOCCHI: guglie che si stringono, torri d'ossa a vertebre, padiglioni a
			// terrazze, cupole. Prima erano tutti barili larghi come il lotto: volando si vedevano sgonfiarsi appena arrivavano i blocchi
			const int32 Slim = !B.Scene ? 0 : (B.Scene < 5 || B.Scene / 10 == 3 ? 13 : 9);   // i monumenti: solo la statua, non tutta la piazza
			const FVector2D Mn((B.Min.X + Slim) * VoxelSize, (B.Min.Y + Slim) * VoxelSize), Mx((B.Max.X + 1 - Slim) * VoxelSize, (B.Max.Y + 1 - Slim) * VoxelSize);
			const FVector2D Mid = (Mn + Mx) * 0.5, Sz = Mx - Mn;
			const bool bAlive = Lt.Capital < 3;
			const uint8 Wall = (B.Style == 0 || bAlive || (B.Seed >> 5) % 3u == 0u) ? B.Wall : (B.Style == 1 ? (uint8)(B.Ruin < 0.35f ? Marble : MarbleOld) : (uint8)BoneWall);
			FFarHouse H;
			H.Color = Block(Wall).Color * (0.86f + 0.14f * Hash01(B.Seed * 3u));
			H.Lit = bAlive ? 0.45f : (Hash01(B.Seed * 41u) < 0.3f ? 0.18f : 0.f);
			const bool bNear = i * i + j * j < FMath::Square(100000.0 / Lot);   // entro 1 km dal centro: tutti i pezzi, tondi. Oltre: pochi e squadrati (non si vede e pesa 10 volte meno)
			H.bRound = B.Style != 0 && bNear;
			H.Style = B.Style;
			H.Foot = B.Ground * VoxelSize;
			H.Mid = Mid - FVector2D(Center);
			// un pezzo da Z0 a Z1 (in voxel dal suolo), largo Wx x Wy (uu)
			auto Piece = [&](double Z0, double Z1, double Wx, double Wy, double Ox = 0.0, double Oy = 0.0)
			{
				if (Z1 - Z0 < 0.5) { return; }
				const double Low = Z0 <= 0.0 ? -100.0 : 0.0;
				H.Pos = FVector(H.Mid.X + Ox, H.Mid.Y + Oy, H.Foot + Z0 * VoxelSize + Low);
				H.Size = FVector(Wx, Wy, (Z1 - Z0) * VoxelSize - Low);
				Out.Add(H);
			};
			const double Full = B.Height * (1.0 - 0.6 * B.Ruin), Tip = B.Height * (1.0 - 0.2 * B.Ruin);
			if (B.Style == 0)
			{
				// il corpo, rotto in alto, e il pezzo rimasto in piedi
				Piece(0.0, Full, Sz.X, Sz.Y);
				if (B.Ruin > 0.15f)
				{
					const float A = 0.4f + 0.3f * Hash01(B.Seed * 5u), C = 0.4f + 0.3f * Hash01(B.Seed * 7u);
					const double Sx = Hash01(B.Seed * 11u) < 0.5f ? -1.0 : 1.0, Sy = Hash01(B.Seed * 13u) < 0.5f ? -1.0 : 1.0;
					Piece(0.0, B.Height * (1.0 - 0.15 * B.Ruin), Sz.X * A, Sz.Y * C, Sx * Sz.X * (1.0 - A) * 0.495, Sy * Sz.Y * (1.0 - C) * 0.495);
				}
			}
			else if (B.Height >= TowerFrom)
			{
				// guglia o torre d'ossa: pezzi uno sull'altro, larghi come li' e' largo davvero; dove e' crollata, meta' e poi niente
				const int32 N = bNear ? 7 : 3;
				double Z = 0.0;
				for (int32 k = 0; k < N; ++k)
				{
					// il piede e' corto (si allarga in fretta), poi pezzi uguali
					double Z1 = k == 0 ? FMath::Min(8.0, B.Height * 0.15) : 8.0 + (B.Height - 8.0) * k / (N - 1);
					Z1 = FMath::Min(Z1, Tip);
					if (Z1 <= Z) { break; }
					const double Hw = TowerHalf(B, FMath::RoundToInt((Z + Z1) * 0.5)) * 2.0 * VoxelSize * (!bNear ? 0.93 : (B.Style == 1 ? 1.05 : 1.0));
					const bool bBroken = Z > Full;
					Piece(Z, Z1, Hw * (bBroken ? 0.6 : 1.0), Hw * (bBroken ? 0.6 : 1.0));
					Z = Z1;
				}
			}
			else if (B.Style == 1)
			{
				// il padiglione: terrazze di 10 voxel, ognuna 4 piu' indietro
				H.bRound = false;
				for (int32 k = 0; k * 10 < B.Height; ++k)
				{
					const double In = k * 8.0 * VoxelSize;
					if (Sz.X - In < 200.0 || Sz.Y - In < 200.0 || k * 10 >= Tip) { break; }
					Piece(k * 10, FMath::Min((k + 1) * 10.0, (double)B.Height), Sz.X - In, Sz.Y - In);
				}
			}
			else
			{
				// la cupola: tre fette sempre piu' strette
				for (int32 k = 0; k < 3; ++k)
				{
					const double T0 = k / 3.0, Tm = T0 + 0.12, D = FMath::Min(Sz.X, Sz.Y) * FMath::Sqrt(FMath::Max(0.05, 1.0 - Tm * Tm));
					if (T0 * B.Height >= Tip) { break; }
					Piece(T0 * B.Height, (k + 1) / 3.0 * B.Height, D, D);
				}
			}
		}
	}
}
