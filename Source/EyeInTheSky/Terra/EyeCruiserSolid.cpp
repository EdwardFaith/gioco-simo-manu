// EYE IN THE SKY - (Claude di Simo) I PEZZI DEGLI INCROCIATORI SONO SOLIDI (Manu, nota 160): la forma vera, non una scatola.
//
// Una scatola attorno a una costola o a un anello chiuderebbe tutto lo scafo (interni compresi). Allora ogni modello ha la sua
// forma a cubetti (al massimo 64 per lato, piena dentro): Terra/EyeCruiserShapes.inl, fatta una volta dai modelli veri con
//   UnrealEditor.exe EyeInTheSky.uproject -game -nomenu -EyeCruiserBake      (poi si ricompila)
// Rifarla se si cambiano i modelli SM_INC_*. Qui: Push (chi cammina e le navi), Ray (i colpi), Touch (il danno).
#include "Terra/EyeCruiserParts.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace EyeCruiser
{
	struct FShapeDef { const TCHAR* Name; int32 X, Y, Z; float Cell; float Mx, My, Mz; const uint16* Runs; int32 Num; };
	#include "Terra/EyeCruiserShapes.inl"

	struct FShape
	{
		FIntVector N = FIntVector(0);
		float Cell = 1.f;
		FVector Min = FVector::ZeroVector;
		TBitArray<> Bits;
		int32 At(int32 x, int32 y, int32 z) const { return x + N.X * (y + N.Y * z); }
		bool Solid(int32 x, int32 y, int32 z) const { return x >= 0 && y >= 0 && z >= 0 && x < N.X && y < N.Y && z < N.Z && Bits[At(x, y, z)]; }
	};

	const FShape* FindShape(const UStaticMesh* SM)
	{
		static TMap<FName, FShape> Map;
		static bool bInit = false;
		if (!bInit)
		{
			bInit = true;
			for (const FShapeDef& D : ShapeDefs)
			{
				if (D.X <= 0) { continue; }
				FShape& S = Map.Add(FName(D.Name));
				S.N = FIntVector(D.X, D.Y, D.Z);
				S.Cell = D.Cell;
				S.Min = FVector(D.Mx, D.My, D.Mz);
				S.Bits.Init(false, D.X * D.Y * D.Z);
				int32 I = 0;
				for (int32 r = 0; r < D.Num; ++r)   // vuoti, pieni, vuoti, pieni...
				{
					if (r % 2) { S.Bits.SetRange(I, D.Runs[r], true); }
					I += D.Runs[r];
				}
			}
		}
		return SM ? Map.Find(SM->GetFName()) : nullptr;
	}

	namespace
	{
		/** Il pezzo in cm del mondo ma dritto e non specchiato: cubetti grandi H, il primo angolo in Lo. */
		struct FFrame
		{
			const FShape* Sh = nullptr;
			FVector Loc, H, Lo;
			FQuat Q;
			float Mir = 1.f;
			bool Set(const FPart& P)
			{
				if (P.bGone || !P.C || !P.C->IsVisible()) { return false; }
				Sh = FindShape(P.C->GetStaticMesh());
				if (!Sh) { return false; }
				const FTransform T = P.C->GetComponentTransform();
				const FVector A = T.GetScale3D().GetAbs();
				Mir = T.GetScale3D().Y < 0.f ? -1.f : 1.f;
				Loc = T.GetLocation();
				Q = T.GetRotation();
				H = A * Sh->Cell;
				Lo = Sh->Min * A;
				return true;
			}
			FVector DirIn(const FVector& D) const { FVector L = Q.UnrotateVector(D); L.Y *= Mir; return L; }
			FVector In(const FVector& W) const { return DirIn(W - Loc) - Lo; }
			FVector Out(const FVector& L) const { FVector V = L + Lo; V.Y *= Mir; return Loc + Q.RotateVector(V); }
			FVector Size() const { return FVector(Sh->N) * H; }
		};

		bool PushOne(const FFrame& F, FVector& Center, float Radius)
		{
			FVector L = F.In(Center);
			const FVector Sz = F.Size();
			if (L.X < -Radius || L.Y < -Radius || L.Z < -Radius || L.X > Sz.X + Radius || L.Y > Sz.Y + Radius || L.Z > Sz.Z + Radius) { return false; }
			const FShape& S = *F.Sh;
			bool bAny = false;
			FIntVector K(FMath::FloorToInt(L.X / F.H.X), FMath::FloorToInt(L.Y / F.H.Y), FMath::FloorToInt(L.Z / F.H.Z));
			if (S.Solid(K.X, K.Y, K.Z))
			{
				// il centro e' dentro (il pezzo ti e' venuto addosso): fuori dalla parte piu' corta
				float Best = 1e20f;
				FVector To = L;
				for (int32 a = 0; a < 3; ++a) for (int32 s = -1; s <= 1; s += 2)
				{
					FIntVector C = K;
					while (S.Solid(C.X, C.Y, C.Z)) { C[a] += s; }
					const float Edge = (s > 0 ? C[a] : C[a] + 1) * F.H[a];
					const float D = FMath::Abs(Edge - L[a]);
					if (D < Best) { Best = D; To = L; To[a] = Edge + s * (Radius + 0.1f); }
				}
				L = To;
				bAny = true;
			}
			FIntVector A, B;
			for (int32 a = 0; a < 3; ++a)
			{
				A[a] = FMath::Max(0, FMath::FloorToInt((L[a] - Radius) / F.H[a]));
				B[a] = FMath::Min(S.N[a] - 1, FMath::FloorToInt((L[a] + Radius) / F.H[a]));
			}
			for (int32 z = A.Z; z <= B.Z; ++z) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 x = A.X; x <= B.X; ++x)
			{
				if (!S.Bits[S.At(x, y, z)]) { continue; }
				const FVector C0 = FVector(x, y, z) * F.H, C1 = C0 + F.H;
				const FVector Cl(FMath::Clamp(L.X, C0.X, C1.X), FMath::Clamp(L.Y, C0.Y, C1.Y), FMath::Clamp(L.Z, C0.Z, C1.Z));
				const FVector D = L - Cl;
				const float Dist = D.Size();
				if (Dist >= Radius || Dist < KINDA_SMALL_NUMBER) { continue; }
				L = Cl + D / Dist * Radius;
				bAny = true;
			}
			if (bAny) { Center = F.Out(L); }
			return bAny;
		}
	}

	bool Push(const FSet& S, FVector& Center, float Radius)
	{
		bool bAny = false;
		FFrame F;
		for (const FPart& P : S.Parts)
		{
			if (P.bGone || !P.C) { continue; }
			const FBoxSphereBounds& B = P.C->Bounds;
			if (FVector::DistSquared(B.Origin, Center) > FMath::Square(B.SphereRadius + Radius)) { continue; }
			if (F.Set(P)) { bAny |= PushOne(F, Center, Radius); }
		}
		return bAny;
	}

	bool RayPart(const FPart& P, const FVector& Start, const FVector& Dir, float& Best)
	{
		FFrame F;
		if (!F.Set(P)) { return false; }
		const FVector O = F.In(Start), D = F.DirIn(Dir), Sz = F.Size();
		float T0 = 0.f, T1 = Best;
		for (int32 a = 0; a < 3; ++a)
		{
			if (FMath::Abs(D[a]) < 1e-6f) { if (O[a] < 0.f || O[a] > Sz[a]) { return false; } continue; }
			float X0 = -O[a] / D[a], X1 = (Sz[a] - O[a]) / D[a];
			if (X0 > X1) { Swap(X0, X1); }
			T0 = FMath::Max(T0, X0);
			T1 = FMath::Min(T1, X1);
		}
		if (T0 >= T1) { return false; }
		const float Step = F.H.GetMin() * 0.5f;
		for (float T = T0; T < T1; T += Step)
		{
			const FVector L = O + D * T;
			if (F.Sh->Solid(FMath::FloorToInt(L.X / F.H.X), FMath::FloorToInt(L.Y / F.H.Y), FMath::FloorToInt(L.Z / F.H.Z))) { Best = T; return true; }
		}
		return false;
	}

	float TouchPart(const FPart& P, const FVector& At, float Radius)
	{
		FFrame F;
		if (!F.Set(P)) { return -1.f; }
		const FVector L = F.In(At);
		const FShape& S = *F.Sh;
		FIntVector A, B;
		for (int32 a = 0; a < 3; ++a)
		{
			A[a] = FMath::Max(0, FMath::FloorToInt((L[a] - Radius) / F.H[a]));
			B[a] = FMath::Min(S.N[a] - 1, FMath::FloorToInt((L[a] + Radius) / F.H[a]));
		}
		float Best = Radius * Radius;
		bool bHit = false;
		for (int32 z = A.Z; z <= B.Z; ++z) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 x = A.X; x <= B.X; ++x)
		{
			if (!S.Bits[S.At(x, y, z)]) { continue; }
			const FVector C0 = FVector(x, y, z) * F.H, C1 = C0 + F.H;
			const float D2 = FVector::DistSquared(L, FVector(FMath::Clamp(L.X, C0.X, C1.X), FMath::Clamp(L.Y, C0.Y, C1.Y), FMath::Clamp(L.Z, C0.Z, C1.Z)));
			if (D2 <= Best) { Best = D2; bHit = true; }
		}
		return bHit ? FMath::Sqrt(Best) : -1.f;
	}

	bool HasShape(const FPart& P) { return P.C && FindShape(P.C->GetStaticMesh()) != nullptr; }

	void SolidPoints(const FSet& S, TArray<FVector>& Out)
	{
		for (const FPart& P : S.Parts)
		{
			const FShape* Sh = P.C ? FindShape(P.C->GetStaticMesh()) : nullptr;
			if (!Sh) { continue; }
			const FTransform T(P.FlyRot, P.Fly, P.Scale);
			for (int32 z = 0; z < Sh->N.Z; ++z) for (int32 y = 0; y < Sh->N.Y; ++y) for (int32 x = 0; x < Sh->N.X; ++x)
			{
				if (Sh->Bits[Sh->At(x, y, z)]) { Out.Add(T.TransformPosition(Sh->Min + (FVector(x, y, z) + FVector(0.5f)) * Sh->Cell)); }
			}
		}
	}

#if WITH_EDITOR
	void Bake(const TArray<UStaticMesh*>& Meshes)
	{
		FString Runs, Defs;
		for (UStaticMesh* SM : Meshes)
		{
			const FStaticMeshRenderData* RD = SM ? SM->GetRenderData() : nullptr;
			if (!RD || RD->LODResources.Num() == 0) { continue; }
			const FStaticMeshLODResources& Lod = RD->LODResources[0];
			const FPositionVertexBuffer& VB = Lod.VertexBuffers.PositionVertexBuffer;
			TArray<uint32> Idx;
			Lod.IndexBuffer.GetCopy(Idx);
			FBox Bx(ForceInit);
			for (uint32 v = 0; v < VB.GetNumVertices(); ++v) { Bx += FVector(VB.VertexPosition(v)); }
			const float Cell = Bx.GetSize().GetMax() / 64.f;
			const FIntVector N(FMath::Clamp(FMath::CeilToInt(Bx.GetSize().X / Cell), 1, 64), FMath::Clamp(FMath::CeilToInt(Bx.GetSize().Y / Cell), 1, 64), FMath::Clamp(FMath::CeilToInt(Bx.GetSize().Z / Cell), 1, 64));
			TArray<uint8> G;   // 0 vuoto (o dentro, da scoprire), 1 superficie, 2 fuori
			G.SetNumZeroed(N.X * N.Y * N.Z);
			auto At = [&N](int32 x, int32 y, int32 z) { return x + N.X * (y + N.Y * z); };
			for (int32 t = 0; t + 2 < Idx.Num(); t += 3)
			{
				const FVector A(VB.VertexPosition(Idx[t])), B(VB.VertexPosition(Idx[t + 1])), C(VB.VertexPosition(Idx[t + 2]));
				const int32 M = FMath::Max(1, FMath::CeilToInt(FMath::Max3(FVector::Dist(A, B), FVector::Dist(B, C), FVector::Dist(A, C)) / (Cell * 0.4f)));
				for (int32 i = 0; i <= M; ++i) for (int32 j = 0; j <= M - i; ++j)
				{
					const FVector P = (A + (B - A) * (float(i) / M) + (C - A) * (float(j) / M) - Bx.Min) / Cell;
					G[At(FMath::Clamp(FMath::FloorToInt(P.X), 0, N.X - 1), FMath::Clamp(FMath::FloorToInt(P.Y), 0, N.Y - 1), FMath::Clamp(FMath::FloorToInt(P.Z), 0, N.Z - 1))] = 1;
				}
			}
			// il fuori si allaga dai bordi: quello che resta vuoto e' dentro, quindi pieno
			TArray<FIntVector> Q;
			auto Flood = [&](int32 x, int32 y, int32 z) { if (x < 0 || y < 0 || z < 0 || x >= N.X || y >= N.Y || z >= N.Z) { return; } uint8& V = G[At(x, y, z)]; if (V == 0) { V = 2; Q.Add(FIntVector(x, y, z)); } };
			for (int32 z = 0; z < N.Z; ++z) for (int32 y = 0; y < N.Y; ++y) for (int32 x = 0; x < N.X; ++x)
			{
				if (x == 0 || y == 0 || z == 0 || x == N.X - 1 || y == N.Y - 1 || z == N.Z - 1) { Flood(x, y, z); }
			}
			while (Q.Num())
			{
				const FIntVector K = Q.Pop(EAllowShrinking::No);
				Flood(K.X + 1, K.Y, K.Z); Flood(K.X - 1, K.Y, K.Z); Flood(K.X, K.Y + 1, K.Z); Flood(K.X, K.Y - 1, K.Z); Flood(K.X, K.Y, K.Z + 1); Flood(K.X, K.Y, K.Z - 1);
			}
			TArray<int32> R;
			bool bCur = false;
			int32 Len = 0, Full = 0;
			for (const uint8 V : G)
			{
				const bool bS = V != 2;
				Full += bS;
				if (bS != bCur || Len >= 65535) { R.Add(Len); if (bS == bCur) { R.Add(0); } Len = 0; bCur = bS; }
				++Len;
			}
			R.Add(Len);
			const FString Name = SM->GetName();
			Runs += FString::Printf(TEXT("static const uint16 ShapeRuns_%s[] = {"), *Name);
			for (int32 i = 0; i < R.Num(); ++i) { Runs += (i % 40 == 0 ? TEXT("\n") : TEXT("")) + FString::FromInt(R[i]) + TEXT(","); }
			Runs += TEXT(" };\n");
			Defs += FString::Printf(TEXT("\t{ TEXT(\"%s\"), %d, %d, %d, %.5ff, %.4ff, %.4ff, %.4ff, ShapeRuns_%s, %d },\n"), *Name, N.X, N.Y, N.Z, Cell, Bx.Min.X, Bx.Min.Y, Bx.Min.Z, *Name, R.Num());
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserBake: %s %dx%dx%d, cubetto %.1f, pieni %d, tratti %d, misure %s .. %s"), *Name, N.X, N.Y, N.Z, Cell, Full, R.Num(), *Bx.Min.ToCompactString(), *Bx.Max.ToCompactString());
		}
		const FString Text = TEXT("// FATTO DA SOLO (gioco dall'editor con -EyeCruiserBake): le forme solide dei pezzi degli incrociatori. Non toccare a mano.\n") + Runs + TEXT("static const FShapeDef ShapeDefs[] = {\n") + Defs + TEXT("};\n");
		const FString File = FPaths::ProjectDir() / TEXT("Source/EyeInTheSky/Terra/EyeCruiserShapes.inl");
		UE_LOG(LogTemp, Display, TEXT("EyeCruiserBake: scritto %d in %s"), FFileHelper::SaveStringToFile(Text, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ? 1 : 0, *File);
	}
#endif
}
