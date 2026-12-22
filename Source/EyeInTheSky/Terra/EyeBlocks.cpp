#include "Terra/EyeBlocks.h"
#include "Terra/EyeTerraFX.h"
#include "Core/EyeAssets.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Engine/World.h"

namespace
{
	enum class EShape : uint8 { None, Cube, Sphere, Cylinder, Cone };

	EShape ShapeOf(const UStaticMeshComponent* M)
	{
		const UStaticMesh* SM = M ? M->GetStaticMesh() : nullptr;
		if (!SM) { return EShape::None; }
		const FString N = SM->GetName();
		if (N == TEXT("Cube")) { return EShape::Cube; }
		if (N == TEXT("Sphere")) { return EShape::Sphere; }
		if (N == TEXT("Cylinder")) { return EShape::Cylinder; }
		if (N == TEXT("Cone")) { return EShape::Cone; }
		return EShape::None;
	}

	bool Inside(EShape S, const FVector& Q)
	{
		// le forme di base di Unreal: 100 cm, centrate (il cono: base sotto, punta sopra)
		switch (S)
		{
		case EShape::Cube: return FMath::Abs(Q.X) <= 50.f && FMath::Abs(Q.Y) <= 50.f && FMath::Abs(Q.Z) <= 50.f;
		case EShape::Sphere: return Q.SizeSquared() <= 2500.f;
		case EShape::Cylinder: return FMath::Abs(Q.Z) <= 50.f && (Q.X * Q.X + Q.Y * Q.Y) <= 2500.f;
		case EShape::Cone: return Q.Z >= -50.f && Q.Z <= 50.f && FVector2D(Q.X, Q.Y).Size() <= 50.f * (0.5f - Q.Z / 100.f);
		default: return false;
		}
	}

	const FIntVector GDirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
}

void UEyeBlockMesh::Rebuild()
{
	bStale = false;
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	Verts.Reserve(Cells.Num() * 8);
	Lo = FIntVector(INT32_MAX);
	Hi = FIntVector(INT32_MIN);
	for (const TPair<FIntVector, FCell>& It : Cells)
	{
		const FIntVector C = It.Key;
		Lo = FIntVector(FMath::Min(Lo.X, C.X), FMath::Min(Lo.Y, C.Y), FMath::Min(Lo.Z, C.Z));
		Hi = FIntVector(FMath::Max(Hi.X, C.X), FMath::Max(Hi.Y, C.Y), FMath::Max(Hi.Z, C.Z));
		const FCell& Cell = It.Value;
		for (const FIntVector& D : GDirs)
		{
			if (Cells.Contains(C + D)) { continue; }
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 Sgn = D.X + D.Y + D.Z;
			const int32 V0 = Verts.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = C[d] + (Sgn > 0 ? 1 : 0);
				P[u] = C[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = C[v] + (k >= 2 ? 1 : 0);
				Verts.Add(P * Res);
				Normals.Add(FVector(D));
				FLinearColor VC = Cell.Color;
				// un filo di ombra sugli spigoli in basso: i cubetti si leggono meglio
				VC *= (D.Z < 0) ? 0.7f : ((D.Z > 0) ? 1.05f : 0.9f);
				VC.A = Cell.Emissive;
				Colors.Add(VC);
				UVs.Add(FVector2D(Cell.Pattern, 0.0));
			}
			if (Sgn > 0) { Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
		}
	}
	ClearAllMeshSections();
	if (Verts.Num())
	{
		CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), false, false);
	}
}

int32 UEyeBlockMesh::Blast(const FVector& WorldPoint, float Radius, bool bFx)
{
	const FTransform& Xf = GetComponentTransform();
	const FVector L = Xf.InverseTransformPosition(WorldPoint) / Res;
	const float Sc = FMath::Max(Xf.GetScale3D().GetMax(), 0.01f);
	const float R = FMath::Max(Radius / (Res * Sc), 0.8f);
	TArray<FIntVector> Gone;
	const int32 Ri = FMath::CeilToInt(R);
	const FIntVector C(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
	for (int32 z = -Ri; z <= Ri; ++z)
	for (int32 y = -Ri; y <= Ri; ++y)
	for (int32 x = -Ri; x <= Ri; ++x)
	{
		const FIntVector K = C + FIntVector(x, y, z);
		if (FVector(K.X + 0.5f - L.X, K.Y + 0.5f - L.Y, K.Z + 0.5f - L.Z).SizeSquared() <= R * R && Cells.Contains(K)) { Gone.Add(K); }
	}
	if (Gone.IsEmpty())
	{
		return 0;
	}
	AEyeTerraFX* FX = bFx ? AEyeTerraFX::Get(this) : nullptr;
	int32 Shown = 0;
	for (const FIntVector& K : Gone)
	{
		if (FX && Shown < 10 && (Shown == 0 || FMath::FRand() < 0.35f))
		{
			++Shown;
			const FVector W = Xf.TransformPosition((FVector(K) + 0.5f) * Res);
			FX->Gib(W, (W - WorldPoint).GetSafeNormal() * FMath::FRandRange(250.f, 600.f) + FVector(0, 0, 300.f), FVector(Res * Sc * 1.5f), Cells[K].Color, FQuat(FMath::VRand(), FMath::FRand()), 6.f);
		}
		Cells.Remove(K);
		Worn.Remove(K);
	}
	RebuildSoon();
	return Gone.Num();
}

void UEyeBlockMesh::RebuildSoon()
{
	if (bStale) { return; }
	UWorld* W = GetWorld();
	if (!W) { Rebuild(); return; }
	bStale = true;
	W->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { if (bStale) { Rebuild(); } }));
}

int32 UEyeBlockMesh::HitCell(const FVector& WorldPoint, float Damage, float Tough, bool bFx, FVector& OutCenter)
{
	const FTransform& Xf = GetComponentTransform();
	const FVector L = Xf.InverseTransformPosition(WorldPoint) / Res;
	FIntVector K(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
	if (!Cells.Contains(K))
	{
		// il colpo e' sul bordo: il cubetto piu' vicino, se tocca quasi
		const FIntVector C = K;
		float Best = 0.75f;
		bool bFound = false;
		for (int32 z = -1; z <= 1; ++z)
		for (int32 y = -1; y <= 1; ++y)
		for (int32 x = -1; x <= 1; ++x)
		{
			const FIntVector N = C + FIntVector(x, y, z);
			if (!Cells.Contains(N)) { continue; }
			const float D = FMath::Max3(FMath::Abs(N.X + 0.5f - L.X), FMath::Abs(N.Y + 0.5f - L.Y), FMath::Abs(N.Z + 0.5f - L.Z));
			if (D < Best) { Best = D; K = N; bFound = true; }
		}
		if (!bFound) { return -1; }
	}
	OutCenter = Xf.TransformPosition((FVector(K) + 0.5f) * Res);
	const float Sc = FMath::Max(Xf.GetScale3D().GetMax(), 0.01f);
	const FLinearColor Col = Cells[K].Color;
	AEyeTerraFX* FX = bFx ? AEyeTerraFX::Get(this) : nullptr;
	float& W = Worn.FindOrAdd(K);
	W += Damage;
	if (W < Tough)
	{
		// regge: schegge del suo colore, tante quanto e' rovinato
		if (FX) { FX->Debris(WorldPoint, Col, 2 + FMath::RoundToInt(4.f * W / Tough), (WorldPoint - OutCenter).GetSafeNormal() * 400.f, 350.f, FMath::Clamp(Res * Sc * 0.05f, 4.f, 22.f)); }
		return 0;
	}
	Worn.Remove(K);
	Cells.Remove(K);
	if (FX)
	{
		// si stacca UN cubetto: cade intero, con le sue briciole
		FX->Gib(OutCenter, (WorldPoint - OutCenter).GetSafeNormal() * FMath::FRandRange(250.f, 500.f) + FVector(0, 0, 200.f), FVector(Res * Sc * 0.9f), Col, FQuat(FMath::VRand(), FMath::FRand()), 6.f);
		FX->Debris(WorldPoint, Col, 8, FVector::ZeroVector, 700.f, FMath::Clamp(Res * Sc * 0.08f, 6.f, 34.f));
	}
	RebuildSoon();
	return 1;
}

bool UEyeBlockMesh::Ray(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist) const
{
	if (Cells.IsEmpty() || Hi.X < Lo.X || !(bGhost ? GetVisibleFlag() : IsVisible()))
	{
		return false;
	}
	// nello spazio della mesh, in cubetti
	const FTransform& Xf = GetComponentTransform();
	const FVector S = Xf.InverseTransformPosition(Start) / Res;
	const FVector E = Xf.InverseTransformPosition(Start + Dir * MaxDist) / Res;
	const FVector D = E - S;
	const float Len = D.Size();
	if (Len < KINDA_SMALL_NUMBER)
	{
		return false;
	}
	// prima: tocca l'ingombro?
	float T0 = 0.f, T1 = 1.f;
	for (int32 a = 0; a < 3; ++a)
	{
		const float L = Lo[a] - 0.5f, H = Hi[a] + 1.5f;
		if (FMath::Abs(D[a]) < 1e-6f) { if (S[a] < L || S[a] > H) { return false; } continue; }
		float Ta = (L - S[a]) / D[a], Tb = (H - S[a]) / D[a];
		if (Ta > Tb) { Swap(Ta, Tb); }
		T0 = FMath::Max(T0, Ta);
		T1 = FMath::Min(T1, Tb);
		if (T0 > T1) { return false; }
	}
	// poi a passetti di mezzo cubetto (al massimo 600)
	const float Step = FMath::Max(0.45f / Len, (T1 - T0) / 600.f);
	for (float T = T0; T <= T1; T += Step)
	{
		const FVector Q = S + D * T;
		if (Cells.Contains(FIntVector(FMath::FloorToInt(Q.X), FMath::FloorToInt(Q.Y), FMath::FloorToInt(Q.Z))))
		{
			OutDist = T * MaxDist;
			return true;
		}
	}
	return false;
}

void UEyeBlockMesh::Brighten(float Mul, float Floor, float GlowFloor)
{
	// GlowFloor: un filo di luce propria (in cielo, controluce, il materiale dei voxel le lasciava nere)
	auto Fix = [Mul, Floor, GlowFloor](TMap<FIntVector, FCell>& M)
	{
		for (TPair<FIntVector, FCell>& It : M)
		{
			FLinearColor& C = It.Value.Color;
			It.Value.Emissive = FMath::Max(It.Value.Emissive, GlowFloor);
			C = FLinearColor(FMath::Clamp(FMath::Max(C.R * Mul, Floor), 0.f, 1.f), FMath::Clamp(FMath::Max(C.G * Mul, Floor), 0.f, 1.f), FMath::Clamp(FMath::Max(C.B * Mul, Floor), 0.f, 1.f));
		}
	};
	Fix(Cells);
	Fix(Original);
	Rebuild();
}

void UEyeBlockMesh::Scorch(float Amount)
{
	for (TPair<FIntVector, FCell>& It : Cells)
	{
		const float N = 0.5f + 0.5f * FMath::Frac(FMath::Sin(It.Key.X * 12.9898f + It.Key.Y * 78.233f + It.Key.Z * 37.719f) * 43758.5453f);
		It.Value.Color = FMath::Lerp(It.Value.Color, FLinearColor(0.025f, 0.022f, 0.02f) * N, Amount);
		It.Value.Emissive *= (1.f - Amount);
	}
	Rebuild();
}

namespace EyeBlocks
{
	UEyeBlockMesh* Blockify(USceneComponent* Root, float Res, bool bKeepBoxes)
	{
		if (!Root || Res <= 0.f)
		{
			return nullptr;
		}
		// la mesh di prima (se si rifa': il relitto, la divisa nuova) si butta
		UEyeBlockMesh* Old = nullptr;
		TArray<UStaticMeshComponent*> Boxes;
		for (USceneComponent* Ch : Root->GetAttachChildren())
		{
			if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { Old = B; continue; }
			UStaticMeshComponent* M = Cast<UStaticMeshComponent>(Ch);
			if (M && ShapeOf(M) != EShape::None && !M->ComponentHasTag(TEXT("EyeNoBlock")) && (M->IsVisible() || M->ComponentHasTag(TEXT("EyeBoxed")))) { Boxes.Add(M); }
		}
		if (Boxes.IsEmpty())
		{
			return nullptr;
		}
		TMap<FIntVector, UEyeBlockMesh::FCell> Cells;
		const FTransform RootXf = Root->GetComponentTransform();
		for (UStaticMeshComponent* M : Boxes)
		{
			const EShape S = ShapeOf(M);
			// la scatola nello spazio di Root (le prime cose sono il corpo, i dettagli vengono dopo e vincono)
			const FTransform T = M->GetComponentTransform().GetRelativeTransform(RootXf);
			FBox B(ForceInit);
			for (int32 c = 0; c < 8; ++c) { B += T.TransformPosition(FVector((c & 1) ? 50.f : -50.f, (c & 2) ? 50.f : -50.f, (c & 4) ? 50.f : -50.f)); }
			UEyeBlockMesh::FCell Cell;
			const TArray<float>& D = M->GetCustomPrimitiveData().Data;
			Cell.Color = D.Num() >= 3 ? FLinearColor(D[0], D[1], D[2]) : FLinearColor(0.5f, 0.5f, 0.5f);
			Cell.Emissive = D.Num() >= 4 ? FMath::Clamp(D[3] * 0.15f, 0.f, 1.f) : 0.f;
			Cell.Pattern = (D.Num() >= 6 && D[5] > 0.55f) ? 3 : 0;   // il metallo: lamiera
			const FIntVector Lo(FMath::FloorToInt(B.Min.X / Res), FMath::FloorToInt(B.Min.Y / Res), FMath::FloorToInt(B.Min.Z / Res));
			const FIntVector Hi(FMath::FloorToInt(B.Max.X / Res), FMath::FloorToInt(B.Max.Y / Res), FMath::FloorToInt(B.Max.Z / Res));
			bool bAny = false;
			for (int32 z = Lo.Z; z <= Hi.Z; ++z)
			for (int32 y = Lo.Y; y <= Hi.Y; ++y)
			for (int32 x = Lo.X; x <= Hi.X; ++x)
			{
				const FVector Q = T.InverseTransformPosition(FVector(x + 0.5f, y + 0.5f, z + 0.5f) * Res);
				if (Inside(S, Q)) { Cells.Add(FIntVector(x, y, z), Cell); bAny = true; }
			}
			if (!bAny)
			{
				// piu' piccola di un cubetto (un occhio, un bottone): almeno un cubetto
				const FVector Ctr = T.GetLocation() / Res;
				Cells.Add(FIntVector(FMath::FloorToInt(Ctr.X), FMath::FloorToInt(Ctr.Y), FMath::FloorToInt(Ctr.Z)), Cell);
			}
			if (bKeepBoxes)
			{
				// la scatola resta "viva" (colpi, pezzi che si staccano) ma non si disegna piu'
				M->SetRenderInMainPass(false);
				M->SetRenderInDepthPass(false);
				M->SetCastShadow(false);
				M->SetVisibleInRayTracing(false);
				M->SetHiddenInGame(true);   // (Manu) fuori dalla scena del tutto: prima il motore ne aggiornava centinaia a vuoto a ogni passo
				M->ComponentTags.AddUnique(TEXT("EyeBoxed"));
			}
			else
			{
				M->DestroyComponent();
			}
		}
		if (Old) { Old->DestroyComponent(); }
		UEyeBlockMesh* PM = NewObject<UEyeBlockMesh>(Root->GetOwner());
		PM->SetupAttachment(Root);
		PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PM->SetCastShadow(true);
		PM->bUseAsyncCooking = true;
		PM->RegisterComponent();
		PM->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // (Claude di Simo) disegno locale: non scorre quando si muove
		PM->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta
		PM->bNeverDistanceCull = true;             // le navi in cielo si vedono anche da lontano
		PM->Res = Res;
		PM->Cells = MoveTemp(Cells);
		PM->Remember();
		PM->Rebuild();
		return PM;
	}

	UEyeBlockMesh* MeshOf(const USceneComponent* Root)
	{
		if (!Root) { return nullptr; }
		for (USceneComponent* Ch : Root->GetAttachChildren()) { if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { return B; } }
		return nullptr;
	}

	UEyeBlockMesh* NewMesh(AActor* Owner, USceneComponent* Parent, float Res, bool bAbsolute)
	{
		UEyeBlockMesh* PM = NewObject<UEyeBlockMesh>(Owner);
		PM->SetupAttachment(Parent);
		if (bAbsolute) { PM->SetAbsolute(true, true, true); }
		PM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PM->SetCastShadow(true);
		PM->bUseAsyncCooking = true;
		PM->bNeverDistanceCull = true;
		PM->RegisterComponent();
		PM->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // (Claude di Simo) disegno locale: non scorre quando si muove
		PM->SetCustomPrimitiveDataFloat(9, 1.f);
		PM->Res = Res;
		return PM;
	}

	void FillBox(UEyeBlockMesh* M, const FVector& Center, const FVector& Size, const FLinearColor& Color, float Emissive, uint8 Pattern)
	{
		if (!M) { return; }
		const float R = M->Res;
		UEyeBlockMesh::FCell Cell;
		Cell.Color = Color;
		Cell.Emissive = Emissive;
		Cell.Pattern = Pattern;
		FIntVector A, B;
		for (int32 a = 0; a < 3; ++a)
		{
			const float L = (Center[a] - Size[a] * 0.5f) / R, H = (Center[a] + Size[a] * 0.5f) / R;
			A[a] = FMath::RoundToInt(L);
			B[a] = FMath::Max(A[a], FMath::RoundToInt(H) - 1);   // sottile: uno strato
		}
		for (int32 z = A.Z; z <= B.Z; ++z)
		for (int32 y = A.Y; y <= B.Y; ++y)
		for (int32 x = A.X; x <= B.X; ++x)
		{
			M->Cells.Add(FIntVector(x, y, z), Cell);
		}
	}

	int32 BlockifyActor(AActor* Actor, float Res, bool bKeepBoxes)
	{
		if (!Actor)
		{
			return 0;
		}
		TArray<USceneComponent*> All;
		Actor->GetComponents<USceneComponent>(All);
		TSet<USceneComponent*> Roots;
		for (USceneComponent* C : All)
		{
			UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C);
			if (M && M->GetAttachParent() && ShapeOf(M) != EShape::None && !M->ComponentHasTag(TEXT("EyeNoBlock")) && (M->IsVisible() || M->ComponentHasTag(TEXT("EyeBoxed")))) { Roots.Add(M->GetAttachParent()); }
		}
		int32 N = 0;
		for (USceneComponent* R : Roots) { N += Blockify(R, Res, bKeepBoxes) ? 1 : 0; }
		return N;
	}

	int32 BlastActor(AActor* Actor, const FVector& WorldPoint, float Radius, bool bFx)
	{
		if (!Actor)
		{
			return 0;
		}
		TArray<UEyeBlockMesh*> All;
		Actor->GetComponents<UEyeBlockMesh>(All);
		int32 N = 0;
		for (UEyeBlockMesh* B : All) { N += B->Blast(WorldPoint, Radius, bFx); }
		return N;
	}

	void ScorchActor(AActor* Actor, float Amount)
	{
		if (!Actor)
		{
			return;
		}
		TArray<UEyeBlockMesh*> All;
		Actor->GetComponents<UEyeBlockMesh>(All);
		for (UEyeBlockMesh* B : All) { B->Scorch(Amount); }
	}
}
