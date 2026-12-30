// EYE IN THE SKY - (Claude delle costruzioni) GLI INCROCIATORI A TERRA: i blocchi della nave atterrata, dentro il generatore del mondo.
//
// Dove una nave e' atterrata (SetLanded) il pianeta ha: il suolo spianato sotto (quello che c'era e' schiacciato), i blocchi della nave
// (Content/Colossi/NaveB_*.eye: ricavati dai modelli, quindi si cammina dove si vede) e quelli delle sue case, fatti dallo scultore delle citta'.
// La pelle della nave sono blocchi nascosti (HiddenHull): si vede il modello. Sotto la pelle i blocchi sono veri, e si vedono quando la si buca.
// La nave atterra girata di un quarto di giro alla volta: cosi' i suoi blocchi cadono giusti in quelli del mondo e non resta nessuna fessura.
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSculpt.h"
#include "Terra/EyeTownDress.h"
#include "Misc/ScopeRWLock.h"

namespace EyeCruiserTown
{
	using namespace EyeTerra;

	bool Unpack(const FString& File, TArray<uint8>& Out);

	namespace
	{
		constexpr float Blk = 50.f;

		/** I blocchi della nave (senza le case): per ogni colonna dei tratti pieni. */
		struct FBulk
		{
			struct FRun { uint16 Z; uint8 Len, Type; };
			int32 X0 = 0, Y0 = 0, Z0 = 0, NX = 0, NY = 0, NZ = 0;
			TArray<int32> First;
			TArray<FRun> Runs;
			float Radius = 0.f;
		};
		/** I blocchi di una casa, in un mondo vuoto: il centro del lotto in mezzo. */
		struct FHut { int32 N = 0, H = 0; TArray<uint8> B; };
		/** Una casa sulla nave a terra, rispetto al centro della nave (blocchi). */
		struct FSpot { FTransform X; const FHut* Hut = nullptr; FBox Box; int32 Slot = 0; };
		struct FBody { bool bOk = false; FBulk Bulk; TArray<FSpot> Spots; float Radius = 0.f, Reach = 0.f; TMap<FString, TArray<FVector3f>> Skin; };

		FRWLock Lock;
		TArray<FLanded> List;
		FCriticalSection Gates[3], HutGate[15];
		TUniquePtr<FBody> Bodies[3];
		TUniquePtr<FHut> Huts[15];

		const FHut* HutOf(int32 Style, int32 K)
		{
			const int32 I = Style * 5 + FMath::Clamp(K, -1, 3) + 1;
			FScopeLock L(&HutGate[I]);
			if (Huts[I]) { return Huts[I].Get(); }
			TUniquePtr<FHut> T = MakeUnique<FHut>();
			T->N = K < 0 ? 128 : 64;
			T->H = FMath::Min(TownHeight((uint8)Style, K) + 4, WorldHeight - 24);
			T->B.SetNumZeroed(T->N * T->N * T->H);
			TArray<uint8> Out;
			const FPalette Pal = PaletteOf(Style, 0);
			for (int32 cy = 0; cy < T->N; cy += ChunkSize) for (int32 cx = 0; cx < T->N; cx += ChunkSize)
			{
				Out.Reset(); Out.SetNumZeroed(ColumnVolume);
				FStamp St{ Out.GetData(), cx, cy };
				FSculptor Sc{ St, FVector3f(T->N / 2, T->N / 2, 4.f), 0, 1u };
				TownBlocks(Sc, Pal, (uint8)Style, K, true);
				for (int32 z = 0; z < T->H; ++z) for (int32 y = 0; y < ChunkSize; ++y) { FMemory::Memcpy(&T->B[(z * T->N + cy + y) * T->N + cx], &Out[Idx(0, y, z + 4)], ChunkSize); }
			}
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("EyeNaveCase"))) { TArray<uint8> F; const int32 Hd[2] = { T->N, T->H }; F.Append((const uint8*)Hd, 8); F.Append(T->B); FFileHelper::SaveArrayToFile(F, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Casa_%d_%d.bin"), Style, K))); }   // per Tools/cammino.py: la casa a blocchi
#endif
			Huts[I] = MoveTemp(T);
			return Huts[I].Get();
		}

		const FBody* BodyOf(int32 Style)
		{
			if (Style < 0 || Style > 2) { return nullptr; }
			FScopeLock L(&Gates[Style]);
			if (Bodies[Style]) { return Bodies[Style]->bOk ? Bodies[Style].Get() : nullptr; }
			Bodies[Style] = MakeUnique<FBody>();
			FBody& B = *Bodies[Style];
			static const TCHAR* const Files[] = { TEXT("NaveB_R.eye"), TEXT("NaveB_O.eye"), TEXT("NaveB_V.eye") };
			TArray<uint8> D;
			const FShip* Ship = Get(Style);
			if (!Ship || !Unpack(Files[Style], D) || D.Num() < 28) { return nullptr; }
			FBulk& K = B.Bulk;
			int32 Head[7];
			FMemory::Memcpy(Head, D.GetData(), 28);
			K.X0 = Head[0]; K.Y0 = Head[1]; K.Z0 = Head[2]; K.NX = Head[3]; K.NY = Head[4]; K.NZ = Head[5];
			if (K.NX < 1 || K.NY < 1 || K.NX > 2048 || K.NY > 2048) { return nullptr; }
			K.First.SetNumUninitialized(K.NX * K.NY + 1);
			int32 At = 28; double Far = 0.0, Low = 0.0;
			for (int32 i = 0; i < K.NX * K.NY; ++i)
			{
				K.First[i] = K.Runs.Num();
				const int32 N = At < D.Num() ? D[At++] : 0;
				if (At + N * 4 > D.Num()) { return nullptr; }
				for (int32 r = 0; r < N; ++r, At += 4) { FBulk::FRun R; FMemory::Memcpy(&R.Z, D.GetData() + At, 2); R.Len = D[At + 2]; R.Type = D[At + 3]; K.Runs.Add(R); }
				if (!N) { continue; }
				const double D2 = FMath::Square(K.X0 + i % K.NX + 0.5) + FMath::Square(K.Y0 + i / K.NX + 0.5);
				Far = FMath::Max(Far, D2);
				if (K.Z0 + K.Runs[K.First[i]].Z < 24) { Low = FMath::Max(Low, D2); }   // il cerchio lo fa solo quello che tocca terra, o quasi
			}
			K.First.Last() = K.Runs.Num();
			K.Radius = (float)FMath::Sqrt(Far);
			// i punti della pelle di ogni modello (ogni 25 cm di griglia): per la sagoma in volo
			auto Int = [&]() { int32 V = 0; if (At + 4 <= D.Num()) { FMemory::Memcpy(&V, D.GetData() + At, 4); } At += 4; return V; };
			for (int32 n = Int(); n > 0 && At < D.Num(); --n)
			{
				FString Name;
				for (int32 c = Int(); c > 0 && At < D.Num(); --c) { Name.AppendChar((TCHAR)D[At++]); }
				TArray<FVector3f>& P = B.Skin.Add(Name);
				const int32 Num = Int();
				if (Num < 0 || (int64)At + Num * 6ll > D.Num()) { break; }
				P.Reserve(Num / 3 + 1);
				for (int32 q = 0; q < Num; ++q, At += 6) { if (q % 3) { continue; } int16 V[3]; FMemory::Memcpy(V, D.GetData() + At, 6); P.Add(FVector3f(V[0], V[1], V[2]) * 25.f); }
			}
			// dove stanno le case quando la nave e' aperta
			TArray<FTransform> Pose;
			Ship->Pose(0.f, 1.f, 1.f, Pose);
			for (const FHouse& H : Ship->Houses)
			{
				FTransform X(FQuat(H.Q), FVector(H.P), FVector(H.S));
				for (int32 n = H.Node; n >= 0; n = Ship->Nodes[n].Parent) { X = X * Pose[n]; }
				if (X.GetScale3D().GetAbsMin() < 0.05) { continue; }
				FSpot& S = B.Spots.AddDefaulted_GetRef();
				S.X = FTransform(X.GetRotation(), X.GetLocation() / Blk, X.GetScale3D());
				S.Hut = HutOf(FMath::Min<int32>(H.Style, 2), H.K);
				const double R = S.Hut->N * 0.5;
				S.Box = FBox(FVector(-R, -R, 0.0), FVector(R, R, (double)S.Hut->H)).TransformBy(S.X);
			}
			B.Radius = (float)FMath::Sqrt(Low) + 6.f;
			B.Reach = K.Radius + 2.f;
			B.bOk = true;
			UE_LOG(LogTemp, Display, TEXT("EyeNave: %s: %d x %d x %d blocchi, %d tratti, cerchio %.0f, sporge fino a %.0f, %d case"), Files[Style], K.NX, K.NY, K.NZ, K.Runs.Num(), B.Radius, B.Reach, B.Spots.Num());
			return &B;
		}

		/** Quarti di giro, attorno al centro della nave. */
		FORCEINLINE FIntPoint Back(int32 Turn, int32 X, int32 Y)   // la colonna del mondo (dal centro) -> la colonna della nave
		{
			switch (Turn & 3) { case 0: return FIntPoint(X, Y); case 1: return FIntPoint(Y, -X - 1); case 2: return FIntPoint(-X - 1, -Y - 1); default: return FIntPoint(-Y - 1, X); }
		}
		constexpr float Slope = 26.f;   // fuori dal cerchio spianato il terreno risale dolce

		uint8 Inner(int32 Style, int32 X, int32 Y, int32 Z)
		{
			const uint32 H = Hash(X >> 1, (Y >> 1) * 31 + (Z >> 1) * 977, 0x6E617665u);
			const float U = Hash01(H);
			if (Style == 0) { return U < 0.55f ? (uint8)RustMetal : (U < 0.8f ? (uint8)ScrapWall : (uint8)Steel); }
			if (Style == 1) { return U < 0.62f ? (uint8)MarbleOld : (U < 0.93f ? (uint8)Marble : (uint8)MarbleGold); }
			return U < 0.5f ? (uint8)FleshDark : (U < 0.8f ? (uint8)Chitin : (uint8)FleshRed);
		}
	}

	bool HullCells(int32 Style, float Res, TArray<FIntVector>& Out)
	{
		const FBody* B = BodyOf(Style);
		const FShip* Ship = Get(Style);
		if (!B || !Ship) { return false; }
		TArray<FTransform> P;
		Ship->Pose(0.f, 0.f, 0.f, P);
		TSet<FIntVector> Set;
		for (const FPiece& X : Ship->Pieces)
		{
			const TArray<FVector3f>* S = B->Skin.Find(Ship->Names[X.Name]);
			if (!S) { continue; }
			FMatrix M = X.X.ToMatrixWithScale();
			for (int32 n = X.Node; n >= 0; n = Ship->Nodes[n].Parent) { M = M * P[n].ToMatrixWithScale(); }
			if (FMath::Abs(M.Determinant()) < 1e-6) { continue; }
			for (const FVector3f& Q : *S) { const FVector W = (FVector(M.TransformPosition(FVector(Q))) - Ship->Heart) / Res; Set.Add(FIntVector(FMath::FloorToInt(W.X), FMath::FloorToInt(W.Y), FMath::FloorToInt(W.Z))); }
		}
		// le case: una scatola ognuna
		for (const FHouse& H : Ship->Houses)
		{
			FTransform X(FQuat(H.Q), FVector(H.P), FVector(H.S));
			for (int32 n = H.Node; n >= 0; n = Ship->Nodes[n].Parent) { X = X * P[n]; }
			if (X.GetScale3D().GetAbsMin() < 0.05) { continue; }
			const double R = H.K < 0 ? 1600.0 : 500.0, Hi = TownHeight(FMath::Min<uint8>(H.Style, 2), H.K) * Blk * 0.85;
			for (double z = 100.0; z < Hi; z += Res * 0.8) for (double y = -R; y <= R; y += Res * 0.8) for (double x = -R; x <= R; x += Res * 0.8) { const FVector W = (X.TransformPosition(FVector(x, y, z)) - Ship->Heart) / Res; Set.Add(FIntVector(FMath::FloorToInt(W.X), FMath::FloorToInt(W.Y), FMath::FloorToInt(W.Z))); }
		}
		Out = Set.Array();
		return Out.Num() > 0;
	}

	void SetLanded(const TArray<FLanded>& In) { FWriteScopeLock L(Lock); List = In; }
	void GetLanded(TArray<FLanded>& Out) { FReadScopeLock L(Lock); Out = List; }
	float Radius(int32 Style) { const FBody* B = BodyOf(Style); return B ? B->Radius : 0.f; }
	float Reach(int32 Style) { const FBody* B = BodyOf(Style); return B ? B->Reach : 0.f; }
	float RedoRadius(int32 Style) { return FMath::Max(Radius(Style) + Slope, Reach(Style)); }

	/** Quanto conta il suolo spianato in quel punto (1 sotto la nave), e a che quota. */
	static float FlatAt(const FLanded& S, float R, double Dx, double Dy)
	{
		const float D = (float)FMath::Sqrt(Dx * Dx + Dy * Dy);
		return 1.f - SmoothStep(R, R + Slope, D);
	}

	bool GroundAt(int32 X, int32 Y, FColumnSample& S)
	{
		TArray<FLanded, TInlineAllocator<8>> L;
		{ FReadScopeLock G(Lock); if (List.Num() == 0) { return false; } L.Append(List); }
		const int32 Pl = PlanetAt(X), T = TileOf(Pl);
		bool bAny = false;
		for (const FLanded& E : L)
		{
			if (PlanetAt(E.O.X) != Pl) { continue; }
			const double Dx = WrapAround(X - E.O.X, 0, T) + 0.5, Dy = WrapAround(Y - E.O.Y, 0, T) + 0.5;
			const float W = FlatAt(E, Radius(E.Style), Dx, Dy);
			if (W <= 0.f) { continue; }
			S.Height = FMath::Clamp(FMath::RoundToInt(FMath::Lerp((float)S.Height, (float)E.O.Z, W)), 4, WorldHeight - 4);
			if (W > 0.5f) { S.CityWeight = 0.f; S.Urban = S.Sprawl = 0.f; }
			bAny = true;
		}
		return bAny;
	}

	bool Covers(int32 X, int32 Y)
	{
		TArray<FLanded, TInlineAllocator<8>> L;
		{ FReadScopeLock G(Lock); if (List.Num() == 0) { return false; } L.Append(List); }
		const int32 Pl = PlanetAt(X), T = TileOf(Pl);
		for (const FLanded& E : L) { if (PlanetAt(E.O.X) == Pl && FlatAt(E, Radius(E.Style), WrapAround(X - E.O.X, 0, T) + 0.5, WrapAround(Y - E.O.Y, 0, T) + 0.5) > 0.35f) { return true; } }
		return false;
	}

	void StampShips(uint8* Out, int32 X0, int32 Y0, FColumnSample* Samples)
	{
		TArray<FLanded, TInlineAllocator<8>> L;
		{ FReadScopeLock G(Lock); if (List.Num() == 0) { return; } L.Append(List); }
		const int32 Pl = PlanetAt(X0 + ChunkSize / 2), T = TileOf(Pl);
		for (const FLanded& E : L)
		{
			if (PlanetAt(E.O.X) != Pl) { continue; }
			const FBody* B = BodyOf(E.Style);
			if (!B) { continue; }
			// l'angolo di questa colonna, dal centro della nave
			const int32 Ax = WrapAround(X0 - E.O.X, 0, T), Ay = WrapAround(Y0 - E.O.Y, 0, T);
			const double Cx = FMath::Clamp(0.0, (double)Ax, Ax + 32.0), Cy = FMath::Clamp(0.0, (double)Ay, Ay + 32.0);
			if (Cx * Cx + Cy * Cy > FMath::Square(FMath::Max(B->Radius + Slope, B->Reach) + 1.0)) { continue; }
			for (int32 ly = 0; ly < ChunkSize; ++ly) for (int32 lx = 0; lx < ChunkSize; ++lx)
			{
				const int32 Dx = Ax + lx, Dy = Ay + ly;
				const float W = FlatAt(E, B->Radius, Dx + 0.5, Dy + 0.5);
				uint8* Col = Out + lx + ly * ChunkSize;
				auto At = [Col](int32 Z) -> uint8& { return Col[Z * ChunkSize * ChunkSize]; };
				FColumnSample& S = Samples[lx + ly * ChunkSize];
				if (W > 0.f)
				{
				const uint32 H = Hash(X0 + lx, Y0 + ly, 0x73706961u);
				const int32 Old = S.Height, New = FMath::Clamp(FMath::RoundToInt(FMath::Lerp((float)Old, (float)E.O.Z, W)), 4, WorldHeight - 4);
				for (int32 z = 1; z < New - 1; ++z) { uint8& V = At(z); if (!V || z >= Old - 1) { V = z > New - 4 ? S.Sub : (uint8)Rock; } }
				if (W > 0.35f || New < Old) { for (int32 z = New; z < WorldHeight; ++z) { At(z) = 0; } }   // schiacciato
				if (W > 0.35f || New != Old)
				{
					const float N = FMath::PerlinNoise2D(FVector2D((X0 + lx) / 13.f, (Y0 + ly) / 13.f)) + (Hash01(H) - 0.5f) * 0.5f;
					uint8& Skin = At(New - 1);
					Skin = N > 0.42f ? (uint8)Rubble : (N > 0.25f ? S.Sub : S.Top);
					// sotto la nave niente prato: cresceva l'erba dentro le sale. Terra bruciata, carne scura, marmo vecchio (fuori dagli anelli dei Fedeli resta il giardino)
					if (W > 0.98f && E.Style == 0) { Skin = N > 0.1f ? (uint8)Scorched : (uint8)Ash; }
					else if (W > 0.98f && E.bHull && E.Style == 2) { Skin = N > 0.3f ? (uint8)Chitin : (uint8)FleshDark; }
					else if (E.bHull && E.Style == 1 && Dx * Dx + Dy * Dy < 330 * 330) { Skin = (uint8)MarbleOld; }
				}
				S.Height = New;
				if (W > 0.5f) { S.CityWeight = 0.f; S.Urban = S.Sprawl = 0.f; S.CityKind = 0; }
				}
				if (!E.bHull) { continue; }
				const FIntPoint C = Back(E.Turn, Dx, Dy) - FIntPoint(B->Bulk.X0, B->Bulk.Y0);
				if (C.X < 0 || C.Y < 0 || C.X >= B->Bulk.NX || C.Y >= B->Bulk.NY) { continue; }
				const int32 I = C.X + C.Y * B->Bulk.NX;
				for (int32 r = B->Bulk.First[I]; r < B->Bulk.First[I + 1]; ++r)
				{
					const FBulk::FRun& R = B->Bulk.Runs[r];
					const int32 Lo = E.O.Z + B->Bulk.Z0 + R.Z, Hi = FMath::Min(Lo + R.Len, WorldHeight - 1);
					for (int32 z = FMath::Max(Lo, E.O.Z); z < Hi; ++z) { At(z) = R.Type == 2 ? Inner(E.Style, C.X, C.Y, z - E.O.Z) : (uint8)HiddenHull; }
				}
			}
			if (!E.bHull) { continue; }
			// le case: ogni blocco guarda otto punti dentro di se'. Cosi' una parete resta chiusa anche se la casa e' girata di traverso o piu' piccola
			const FTransform Turn(FRotator(0.f, 90.f * E.Turn, 0.f), FVector(-Ax, -Ay, E.O.Z));
			for (const FSpot& Sp : B->Spots)
			{
				const FTransform X = Sp.X * Turn;
				const FBox Bx = FBox(FVector(-Sp.Hut->N * 0.5, -Sp.Hut->N * 0.5, 0.0), FVector(Sp.Hut->N * 0.5, Sp.Hut->N * 0.5, (double)Sp.Hut->H)).TransformBy(X);
				const int32 Lx = FMath::Max(0, FMath::FloorToInt(Bx.Min.X)), Hx = FMath::Min(ChunkSize - 1, FMath::CeilToInt(Bx.Max.X)), Ly = FMath::Max(0, FMath::FloorToInt(Bx.Min.Y)), Hy = FMath::Min(ChunkSize - 1, FMath::CeilToInt(Bx.Max.Y));
				if (Lx > Hx || Ly > Hy) { continue; }
				const int32 Lz = FMath::Max(E.O.Z, FMath::FloorToInt(Bx.Min.Z)), Hz = FMath::Min(WorldHeight - 2, FMath::CeilToInt(Bx.Max.Z));
				const FMatrix44f M(X.ToInverseMatrixWithScale());
				const FHut& Hu = *Sp.Hut;
				const float Hn = Hu.N * 0.5f;
				const FVector3f Ex(M.M[0][0], M.M[0][1], M.M[0][2]), Ey(M.M[1][0], M.M[1][1], M.M[1][2]), Ez(M.M[2][0], M.M[2][1], M.M[2][2]);
				auto Look = [&](const FVector3f& P) -> uint8
				{
					const int32 a = FMath::FloorToInt(P.X + Hn), b = FMath::FloorToInt(P.Y + Hn), c = FMath::FloorToInt(P.Z);
					return a >= 0 && b >= 0 && c >= 0 && a < Hu.N && b < Hu.N && c < Hu.H ? Hu.B[(c * Hu.N + b) * Hu.N + a] : (uint8)0;
				};
				for (int32 z = Lz; z <= Hz; ++z) for (int32 y = Ly; y <= Hy; ++y) for (int32 x = Lx; x <= Hx; ++x)
				{
					const FVector3f P(M.TransformPosition(FVector3f(x + 0.5f, y + 0.5f, z + 0.5f)));
					if (FMath::Abs(P.X) > Hn + 1.f || FMath::Abs(P.Y) > Hn + 1.f || P.Z < -1.f || P.Z > Hu.H + 1.f) { continue; }
					int32 Full = 0; uint8 Kind = 0;
					for (int32 k = 0; k < 8; ++k)
					{
						const uint8 V = Look(P + Ex * (k & 1 ? 0.25f : -0.25f) + Ey * (k & 2 ? 0.25f : -0.25f) + Ez * (k & 4 ? 0.25f : -0.25f));
						if (V) { ++Full; if (!Kind || (Kind & 0x7F) == HiddenHull) { Kind = V; } }
					}
					if (Full >= 4) { Out[Idx(x, y, z)] = Kind; }
				}
			}
		}
	}
}
