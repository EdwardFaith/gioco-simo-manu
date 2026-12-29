// EYE IN THE SKY - (Claude di Manu) i cubetti di un modello liscio: vedi EyeCubes.h.
#include "Terra/EyeCubes.h"

#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Terra/EyeTerraFX.h"

namespace
{
	TMap<TWeakObjectPtr<const UStaticMesh>, TUniquePtr<EyeCubes::FModel>> GModels;
	const FIntVector Six[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	FIntVector CellOf(const FVector& P, float Res) { return FIntVector(FMath::FloorToInt(P.X / Res), FMath::FloorToInt(P.Y / Res), FMath::FloorToInt(P.Z / Res)); }

	/** Da dove si regge, camminando fra cubetti che si toccano anche solo di spigolo. */
	void Held(const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, const TSet<FIntVector>* Also, bool bHung, int32 Edge, TSet<FIntVector>& Out)
	{
		TArray<FIntVector> Stack;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : Cells)
		{
			if ((bHung ? It.Key.Z >= Edge : It.Key.Z <= Edge) || (Also && Also->Contains(It.Key))) { Out.Add(It.Key); Stack.Add(It.Key); }
		}
		while (Stack.Num())
		{
			const FIntVector C = Stack.Pop(EAllowShrinking::No);
			for (int32 z = -1; z <= 1; ++z) for (int32 y = -1; y <= 1; ++y) for (int32 x = -1; x <= 1; ++x)
			{
				const FIntVector N = C + FIntVector(x, y, z);
				if (Cells.Contains(N) && !Out.Contains(N)) { Out.Add(N); Stack.Add(N); }
			}
		}
	}
	int32 EdgeOf(const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, bool bHung)
	{
		int32 Z = bHung ? MIN_int32 : MAX_int32;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : Cells) { Z = bHung ? FMath::Max(Z, It.Key.Z) : FMath::Min(Z, It.Key.Z); }
		return bHung ? Z - 1 : Z + 1;
	}
}

namespace EyeCubes
{
	bool Known(const UStaticMesh* Model) { return !Model || GModels.Contains(Model); }

	const FModel& Of(const UStaticMesh* Model, const FLinearColor& Inner, float Glow, bool bHung)
	{
		if (const TUniquePtr<FModel>* Hit = GModels.Find(Model)) { return **Hit; }
		FModel& M = *GModels.Add(Model, MakeUnique<FModel>());
		M.bHung = bHung;
		if (!Model || !Model->GetRenderData() || Model->GetRenderData()->LODResources.IsEmpty()) { return M; }
		const FStaticMeshLODResources& L = Model->GetRenderData()->LODResources[0];
		const FPositionVertexBuffer& Pos = L.VertexBuffers.PositionVertexBuffer;
		const FColorVertexBuffer& Col = L.VertexBuffers.ColorVertexBuffer;
		const int32 NumI = L.IndexBuffer.GetNumIndices();
		if (Pos.GetNumVertices() == 0 || !Pos.GetVertexData() || NumI < 3 || L.IndexBuffer.GetIndexDataSize() == 0) { return M; }
		const FBox B = Model->GetBoundingBox();
		M.Res = FMath::Max(FMath::Clamp((float)B.GetSize().GetMax() / 30.f, 4.f, 10.f), (float)B.GetSize().GetMax() / 70.f);   // i giganti (le meraviglie sospese): cubi piu' grossi
		const bool bCol = Col.GetNumVertices() == Pos.GetNumVertices() && Col.GetVertexData();
		// --- il guscio: ogni triangolo colora i cubetti che attraversa (un filo piu' dentro) ---
		struct FMix { FVector3f C = FVector3f::ZeroVector; int32 N = 0; };
		TMap<FIntVector, FMix> Skin;
		const FIndexArrayView Ix = L.IndexBuffer.GetArrayView();
		for (int32 t = 0; t + 2 < NumI; t += 3)
		{
			const uint32 I[3] = { Ix[t], Ix[t + 1], Ix[t + 2] };
			const FVector A(Pos.VertexPosition(I[0])), P1(Pos.VertexPosition(I[1])), P2(Pos.VertexPosition(I[2]));
			const FVector U = P1 - A, V = P2 - A;
			const FVector N = (V ^ U).GetSafeNormal() * (M.Res * 0.3f);
			FVector3f C(0.3f);
			if (bCol) { C = FVector3f::ZeroVector; for (uint32 k : I) { const FLinearColor X = Col.VertexColor(k).ReinterpretAsLinear(); C += FVector3f(X.R, X.G, X.B) / 3.f; } }
			const int32 S = FMath::Clamp(FMath::CeilToInt(FMath::Sqrt(FMath::Max3(U.SizeSquared(), V.SizeSquared(), (P2 - P1).SizeSquared())) / (M.Res * 0.45f)), 1, 80);
			for (int32 i = 0; i <= S; ++i) for (int32 j = 0; j <= S - i; ++j)
			{
				FMix& X = Skin.FindOrAdd(CellOf(A + U * ((double)i / S) + V * ((double)j / S) - N, M.Res));
				X.C += C; ++X.N;
			}
		}
		// --- il dentro: tutto quello che l'aria di fuori non raggiunge ---
		FIntVector Lo(MAX_int32), Hi(MIN_int32);
		for (const TPair<FIntVector, FMix>& It : Skin) { for (int32 a = 0; a < 3; ++a) { Lo[a] = FMath::Min(Lo[a], It.Key[a] - 1); Hi[a] = FMath::Max(Hi[a], It.Key[a] + 1); } }
		const FIntVector D = Hi - Lo + FIntVector(1);
		if (Skin.IsEmpty() || (int64)D.X * D.Y * D.Z > 400000) { return M; }
		TBitArray<> Air(false, D.X * D.Y * D.Z);
		auto Id = [&](const FIntVector& C) { return (C.X - Lo.X) + D.X * ((C.Y - Lo.Y) + D.Y * (C.Z - Lo.Z)); };
		TArray<FIntVector> Stack = { Lo };
		Air[Id(Lo)] = true;
		while (Stack.Num())
		{
			const FIntVector C = Stack.Pop(EAllowShrinking::No);
			for (const FIntVector& G : Six)
			{
				const FIntVector X = C + G;
				if (X.X < Lo.X || X.Y < Lo.Y || X.Z < Lo.Z || X.X > Hi.X || X.Y > Hi.Y || X.Z > Hi.Z || Air[Id(X)] || Skin.Contains(X)) { continue; }
				Air[Id(X)] = true;
				Stack.Add(X);
			}
		}
		M.Cells.Reserve(Skin.Num() * 2);
		for (int32 z = Lo.Z; z <= Hi.Z; ++z) for (int32 y = Lo.Y; y <= Hi.Y; ++y) for (int32 x = Lo.X; x <= Hi.X; ++x)
		{
			const FIntVector C(x, y, z);
			if (const FMix* X = Skin.Find(C)) { UEyeBlockMesh::FCell& F = M.Cells.Add(C); F.Color = FLinearColor(X->C / (float)X->N); continue; }
			if (Air[Id(C)]) { continue; }
			UEyeBlockMesh::FCell& F = M.Cells.Add(C);
			const uint32 H = GetTypeHash(C) * 2654435761u;
			F.Color = Inner * (0.7f + 0.5f * ((H >> 8) & 255) / 255.f);
			F.Color.A = 1.f;
			F.Emissive = ((H >> 16) & 7) < 3 ? Glow : 0.f;
		}
		TSet<FIntVector> Fast;
		Held(M.Cells, nullptr, bHung, EdgeOf(M.Cells, bHung), Fast);
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M.Cells) { if (!Fast.Contains(It.Key)) { M.Loose.Add(It.Key); } }
		M.bOk = true;
		UE_LOG(LogTemp, Display, TEXT("EyeCubes: %s, %d cubetti da %.1f cm (%d di guscio, %d staccati)"), *Model->GetName(), M.Cells.Num(), M.Res, Skin.Num(), M.Loose.Num());
		return M;
	}

	bool Ray(const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, float Res, const FVector& Start, const FVector& Dir, double T0, double T1, double& OutT)
	{
		for (double T = T0; T <= T1; T += Res * 0.4) { if (Cells.Contains(CellOf(Start + Dir * T, Res))) { OutT = T; return true; } }
		return false;
	}

	UEyeBlockMesh* Open(AActor* Owner, UStaticMesh* Model, const FModel& M, const FTransform& X, const FLinearColor& Inner, float Glow)
	{
		if (!Owner || !M.bOk) { return nullptr; }
		UEyeBlockMesh* B = EyeBlocks::NewMesh(Owner, Owner->GetRootComponent(), M.Res, true);
		if (!B) { return nullptr; }
		B->SetWorldTransform(X);
		B->Cells = M.Cells;
		B->Remember();
		B->SetShell(Model, false, Inner, Glow);
		B->Rebuild();
		return B;
	}

	/** Sospeso: tiene il pezzo piu' grosso (e quelli gia' staccati in origine), il resto cade. Sono decine di migliaia di cubetti: si cammina
	 *  in una griglia piena, non in una mappa (cosi' costa un paio di millesimi). */
	static int32 DropAfloat(UEyeBlockMesh* B, const FModel& M)
	{
		FIntVector Lo(MAX_int32), Hi(MIN_int32);
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { for (int32 a = 0; a < 3; ++a) { Lo[a] = FMath::Min(Lo[a], It.Key[a] - 1); Hi[a] = FMath::Max(Hi[a], It.Key[a] + 1); } }
		const FIntVector D = Hi - Lo + FIntVector(1);
		const int64 Room = (int64)D.X * D.Y * D.Z;
		if (Room > 4000000) { return 0; }
		TArray<int32> Of;                      // 0 aria, -1 un cubetto ancora da guardare, n il pezzo n
		Of.SetNumZeroed((int32)Room);
		auto Id = [&](const FIntVector& C) { return (C.X - Lo.X) + D.X * ((C.Y - Lo.Y) + D.Y * (C.Z - Lo.Z)); };
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { Of[Id(It.Key)] = -1; }
		int32 Near[26], NumN = 0;
		for (int32 z = -1; z <= 1; ++z) for (int32 y = -1; y <= 1; ++y) for (int32 x = -1; x <= 1; ++x) { if (x || y || z) { Near[NumN++] = x + D.X * (y + D.Y * z); } }
		TArray<int32> Stack;
		int32 Pieces = 0, Best = 0, BestN = 0;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells)
		{
			const int32 At = Id(It.Key);
			if (Of[At] != -1) { continue; }
			int32 N = 0;
			Of[At] = ++Pieces;
			Stack.Add(At);
			while (Stack.Num())
			{
				const int32 C = Stack.Pop(EAllowShrinking::No);
				++N;
				for (const int32 G : Near) { if (Of[C + G] == -1) { Of[C + G] = Pieces; Stack.Add(C + G); } }
			}
			if (N > BestN) { BestN = N; Best = Pieces; }
		}
		if (Pieces < 2) { return 0; }
		TSet<int32> Keep = { Best };
		for (const FIntVector& C : M.Loose) { if (B->Cells.Contains(C)) { Keep.Add(Of[Id(C)]); } }
		TArray<FIntVector> Off;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { if (!Keep.Contains(Of[Id(It.Key)])) { Off.Add(It.Key); } }
		if (Off.IsEmpty()) { return 0; }
		TMap<FIntVector, UEyeBlockMesh::FCell> Fall;
		B->Take(Off, Fall);
		Crumble(B, Fall, M.Res, B->GetComponentTransform(), FVector::ZeroVector, FMath::Clamp(Off.Num() / 6, 2, 40));
		return Off.Num();
	}

	int32 DropLoose(UEyeBlockMesh* B, const FModel& M, bool bAfloat)
	{
		if (!B || B->Cells.IsEmpty()) { return 0; }
		if (bAfloat) { return DropAfloat(B, M); }
		TSet<FIntVector> Fast;
		Held(B->Cells, &M.Loose, M.bHung, EdgeOf(M.Cells, M.bHung), Fast);
		if (Fast.Num() == B->Cells.Num()) { return 0; }
		TArray<FIntVector> Off;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { if (!Fast.Contains(It.Key)) { Off.Add(It.Key); } }
		TMap<FIntVector, UEyeBlockMesh::FCell> Fall;
		B->Take(Off, Fall);
		Crumble(B, Fall, M.Res, B->GetComponentTransform(), FVector::ZeroVector, FMath::Clamp(Off.Num() / 6, 2, 22));
		return Off.Num();
	}

	void Crumble(const UObject* Ctx, const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells, float Res, const FTransform& X, const FVector& From, int32 Count)
	{
		AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
		if (!FX || Cells.IsEmpty() || Count <= 0) { return; }
		TArray<FIntVector> K;
		Cells.GetKeys(K);
		const float Big = FMath::Clamp(FMath::Pow((float)Cells.Num() / Count, 1.f / 3.f) * 0.55f, 1.f, 2.6f);   // pochi cubi, ma grossi quanto serve
		for (int32 i = 0; i < Count; ++i)
		{
			const FIntVector C = K[FMath::RandRange(0, K.Num() - 1)];
			const FVector W = X.TransformPosition((FVector(C) + 0.5) * Res);
			const FVector Push = From.IsZero() ? FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 20.f) : (W - From).GetSafeNormal() * FMath::FRandRange(180.f, 420.f) + FVector(0.f, 0.f, 180.f);
			FX->Gib(W, Push, FVector(Res * Big * FMath::FRandRange(0.7f, 1.2f)), Cells[C].Color, FQuat(FMath::VRand(), FMath::FRand() * 3.f), 7.f);
		}
	}
}
