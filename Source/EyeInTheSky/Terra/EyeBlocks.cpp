#include "Terra/EyeBlocks.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Terra/EyeTerraFX.h"
#include "Core/EyeAssets.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/VolumeTexture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "TextureResource.h"

namespace
{
	enum class EShape : uint8 { None, Cube, Sphere, Cylinder, Cone };

	EShape ShapeOf(const UStaticMeshComponent* M)
	{
		const UStaticMesh* SM = M ? M->GetStaticMesh() : nullptr;
		if (!SM) { return EShape::None; }
		const FString N = SM->GetName();
		if (N == TEXT("Cube") || N.StartsWith(TEXT("EyeSoftCube"))) { return EShape::Cube; }
		if (N == TEXT("Sphere") || N == TEXT("SM_FORMA_Palla")) { return EShape::Sphere; }
		if (N == TEXT("Cylinder") || N.StartsWith(TEXT("EyeSoftCylinder")) || N == TEXT("SM_FORMA_Cilindro")) { return EShape::Cylinder; }
		if (N == TEXT("Cone") || N == TEXT("SM_FORMA_Cono")) { return EShape::Cone; }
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

// ----------------------------------------------------------------------
// (Claude di Manu) LA MESH: rifatta da zero. Due grane (il cubetto e, se Fine = 4, i suoi 64 pezzi) e, per gli scafi grandi,
// a tasselli. Le facce dei pezzi rotti vicine diventano rettangoli: un cubetto intero costa come prima.
// ----------------------------------------------------------------------
namespace
{
	FORCEINLINE uint64 PieceBit(int32 x, int32 y, int32 z) { return 1ull << (x + 4 * y + 16 * z); }
	FORCEINLINE FIntVector CellOfPiece(const FIntVector& F) { return FIntVector(F.X >> 2, F.Y >> 2, F.Z >> 2); }
	FORCEINLINE uint64 BitOfPiece(const FIntVector& F) { return PieceBit(F.X & 3, F.Y & 3, F.Z & 3); }

	/** Lo strato i (0..3) lungo l'asse d, come 16 bit (u + 4v). */
	uint32 Layer(uint64 M, int32 d, int32 i)
	{
		const int32 u = (d + 1) % 3, v = (d + 2) % 3;
		uint32 Out = 0;
		int32 P[3];
		P[d] = i;
		for (P[v] = 0; P[v] < 4; ++P[v]) for (P[u] = 0; P[u] < 4; ++P[u]) { if (M & PieceBit(P[0], P[1], P[2])) { Out |= 1u << (P[u] + 4 * P[v]); } }
		return Out;
	}
}

void UEyeBlockMesh::SetShell(UStaticMesh* Model, bool bMirror, const FLinearColor& InInner, float Glow)
{
	static const bool bBare = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaGuscio"));   // per confrontare coi soli cubi
	if (!Model || bBare || Fine > 1 || Cells.IsEmpty() || Shell) { return; }
	if (Original.IsEmpty()) { Remember(); }
	bShellMirror = bMirror;
	Inner = InInner;
	InnerGlow = Glow;
	ShLo = FIntVector(INT32_MAX);
	FIntVector H(INT32_MIN);
	for (const TPair<FIntVector, FCell>& It : Original)
	{
		for (int32 a = 0; a < 3; ++a) { ShLo[a] = FMath::Min(ShLo[a], It.Key[a]); H[a] = FMath::Max(H[a], It.Key[a]); }
	}
	ShLo -= FIntVector(2);   // un bordo: il guscio sporge un filo dai cubetti
	ShDim = H - ShLo + FIntVector(3);
	Shell = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Shell->SetupAttachment(this);
	Shell->SetStaticMesh(Model);
	Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shell->SetCastShadow(true);
	Shell->bNeverDistanceCull = true;
	Shell->SetRelativeScale3D(FVector(1.f, bMirror ? -1.f : 1.f, 1.f));
	Shell->SetVisibility(GetVisibleFlag());
	Shell->SetHiddenInGame(bHiddenInGame);
	Shell->RegisterComponent();
	EyeAssets::Material(TEXT("M_CorpoScavo"));   // pronto prima del primo colpo
	SetCustomPrimitiveDataFloat(9, 0.f);   // il guscio segue la curva del pianeta: i cubetti dentro anche
}

void UEyeBlockMesh::ShellHoles()
{
	if (!Shell || Cells.Num() >= Original.Num()) { return; }
	const int32 NX = ShDim.X, NY = ShDim.Y, Num = NX * NY * ShDim.Z;
	TArray<uint8> D;
	D.SetNumZeroed(Num);
	auto At = [&](const FIntVector& C) { const FIntVector Q = C - ShLo; return Q.X + NX * (Q.Y + NY * Q.Z); };
	for (const TPair<FIntVector, FCell>& It : Original)
	{
		if (Cells.Contains(It.Key)) { continue; }
		D[At(It.Key)] = 255;
		// il guscio sporge un filo dai cubetti: attorno a uno tolto cade anche l'aria che non tocca piu' niente
		for (int32 z = -1; z <= 1; ++z) for (int32 y = -1; y <= 1; ++y) for (int32 x = -1; x <= 1; ++x)
		{
			const FIntVector N = It.Key + FIntVector(x, y, z);
			uint8& V = D[At(N)];
			if (V || Original.Contains(N)) { continue; }
			bool bHeld = false;
			for (const FIntVector& G : GDirs) { bHeld |= Cells.Contains(N + G); }
			if (!bHeld) { V = 255; }
		}
	}
	if (!Bitten)
	{
		Bitten = UVolumeTexture::CreateTransient(NX, NY, ShDim.Z, PF_G8);
		if (!Bitten) { return; }
		Bitten->SRGB = false;
		Bitten->Filter = TF_Bilinear;
		Bitten->AddressMode = TA_Clamp;
		Bitten->NeverStream = true;
		FTexture2DMipMap& Mip = Bitten->GetPlatformData()->Mips[0];
		if (void* To = Mip.BulkData.Lock(LOCK_READ_WRITE)) { FMemory::Memcpy(To, D.GetData(), FMath::Min<int64>(Num, Mip.BulkData.GetBulkDataSize())); }
		Mip.BulkData.Unlock();
		Bitten->UpdateResource();
		// (Claude di Simo) i mostri e i colossi hanno M_CorpoMostro (Tools/materiale_ricco.py): bucati restano di quel materiale
		const UMaterialInterface* Was = Shell->GetMaterial(0);
		const bool bBeast = Was && Was->GetFName() == TEXT("M_CorpoMostro");
		if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(EyeAssets::Material(bBeast ? TEXT("M_CorpoMostroScavo") : TEXT("M_CorpoScavo")), this))
		{
			M->SetTextureParameterValue(TEXT("Tolti"), Bitten);
			M->SetVectorParameterValue(TEXT("Angolo"), FLinearColor(ShLo.X, ShLo.Y, ShLo.Z, Res));
			M->SetVectorParameterValue(TEXT("Quanti"), FLinearColor(ShDim.X, ShDim.Y, ShDim.Z, bShellMirror ? -1.f : 1.f));
			for (int32 i = 0; i < Shell->GetNumMaterials(); ++i) { Shell->SetMaterial(i, M); }
		}
		return;
	}
	if (FTextureResource* R = Bitten->GetResource())
	{
		ENQUEUE_RENDER_COMMAND(EyeShellHoles)([R, D = MoveTemp(D), Dim = ShDim](FRHICommandListImmediate& Cmd)
		{
			if (!R->TextureRHI.IsValid()) { return; }
			Cmd.UpdateTexture3D(R->TextureRHI, 0, FUpdateTextureRegion3D(0, 0, 0, 0, 0, 0, Dim.X, Dim.Y, Dim.Z), Dim.X, Dim.X * Dim.Y, D.GetData());
		});
	}
}

void UEyeBlockMesh::Emit(const FIntVector& C, const FCell& Cell, FBuild& Show, FBuild& Full) const
{
	if (Shell)
	{
		// sotto il guscio: tutte le facce per i colpi, e da vedere solo quelle dove un colpo ha tolto il vicino
		const float N = FMath::Frac(FMath::Sin(C.X * 12.9898f + C.Y * 78.233f + C.Z * 37.719f) * 43758.5453f);
		for (const FIntVector& D : GDirs)
		{
			if (Cells.Contains(C + D)) { continue; }
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2), u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 Sgn = D.X + D.Y + D.Z;
			auto Put = [&](FBuild& B, bool bAll)
			{
				const int32 V0 = B.V.Num();
				for (int32 k = 0; k < 4; ++k)
				{
					FVector P;
					P[d] = (C[d] + (Sgn > 0 ? 1 : 0)) * Res;
					P[u] = (C[u] + ((k == 1 || k == 2) ? 1 : 0)) * Res;
					P[v] = (C[v] + (k >= 2 ? 1 : 0)) * Res;
					B.V.Add(P);
					if (!bAll) { continue; }
					FLinearColor VC = FMath::Lerp(Cell.Color * 0.3f, Inner, 0.65f) * (0.55f + 0.75f * N);
					VC.A = N > 0.93f ? InnerGlow : 0.f;
					if (VC.A > 0.f) { VC = FLinearColor(Inner.R * 2.2f + 0.25f, Inner.G * 1.2f + 0.06f, Inner.B * 1.2f, VC.A); }
					B.N.Add(FVector(D));
					B.C.Add(VC);
					B.UV.Add(FVector2D(Cell.Pattern, 0.0));
				}
				if (Sgn > 0) { B.T.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
				else { B.T.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
			};
			if (bSolidShots) { Put(Full, false); }
			if (Original.Contains(C + D)) { Put(Show, true); }
		}
		return;
	}
	FBuild& B = Show;
	// SOTTO LA PELLE: il ferro (o il marmo, o la carne) squarciato, scuro di fumo, con qualche pezzo ancora rovente
	FCell Torn;
	if (bSkin)
	{
		static const FLinearColor Meat[3] = { FLinearColor(0.52f, 0.41f, 0.35f), FLinearColor(0.62f, 0.49f, 0.37f), FLinearColor(0.42f, 0.17f, 0.17f) };
		static const FLinearColor Hot[3] = { FLinearColor(1.f, 0.34f, 0.07f), FLinearColor(1.f, 0.70f, 0.28f), FLinearColor(0.35f, 1.f, 0.28f) };
		static const uint8 Look[3] = { 3, 23, 12 };
		const int32 St = FMath::Clamp(SkinStyle, 0, 2);
		const float N = FMath::Frac(FMath::Abs(FMath::Sin(C.X * 12.9898f + C.Y * 78.233f + C.Z * 37.719f) * 43758.5453f));
		bool bInner = true;
		for (const FIntVector& D : GDirs) { bInner &= Original.Contains(C + D); }
		Torn.Color = bInner ? Meat[St] * (0.7f + 0.6f * N) : FMath::Lerp(Cell.Color * 0.55f, Meat[St] * 0.6f, 0.35f + 0.4f * N);
		Torn.Pattern = Look[St];
		if (bInner && N > 0.84f) { Torn.Color = Hot[St]; Torn.Emissive = 0.55f; Torn.Pattern = 0; }
	}
	const FCell& Paint = bSkin ? Torn : Cell;
	// LA PELLE: una faccia che dava sul vuoto gia' da intera, di un cubetto sano
	const bool bSound = bSkin && !Left.Contains(C);
	const bool bAnyHurt = bSkin && (Left.Num() > 0 || Cells.Num() != Original.Num());
	auto SkinFace = [&](const FIntVector& D)
	{
		const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2), u = (d + 1) % 3, v = (d + 2) % 3;
		const int32 Sgn = D.X + D.Y + D.Z, V0 = Full.V.Num();
		// bruciata (il relitto): quanto si e' scurita da quando era nuova
		const FCell* Was = Original.Find(C);
		const float Burn = Was ? FMath::Clamp((Cell.Color.R + Cell.Color.G + Cell.Color.B) / FMath::Max(0.001f, Was->Color.R + Was->Color.G + Was->Color.B), 0.1f, 1.f) : 1.f;
		for (int32 k = 0; k < 4; ++k)
		{
			FIntVector A = C;
			A[d] += Sgn > 0 ? 1 : 0;
			A[u] += (k == 1 || k == 2) ? 1 : 0;
			A[v] += k >= 2 ? 1 : 0;
			const FSkinPoint* S = SkinAt.Find(A);
			bool bGrid = !S;
			for (int32 q = 0; q < 8 && bAnyHurt && !bGrid; ++q) { bGrid = Hurt(A - FIntVector(q & 1, (q >> 1) & 1, (q >> 2) & 1)); }
			Full.V.Add(bGrid ? FVector(A) * Res : FVector(S->P));
			Full.N.Add(S ? FVector(S->N) : FVector(D));
			FLinearColor VC = S ? S->C : Cell.Color;
			VC.R *= Burn; VC.G *= Burn; VC.B *= Burn; VC.A = (S ? S->C.A : Cell.Emissive) * (Burn < 0.98f ? 0.f : 1.f);
			Full.C.Add(VC);
			Full.UV.Add(FVector2D(SkinStyle, Burn));
		}
		// la diagonale piu' corta: niente spigoli storti
		const bool bOther = FVector::DistSquared(Full.V[V0], Full.V[V0 + 2]) < FVector::DistSquared(Full.V[V0 + 1], Full.V[V0 + 3]);
		if (bOther) { if (Sgn > 0) { Full.T.Append({ V0, V0 + 2, V0 + 1, V0, V0 + 3, V0 + 2 }); } else { Full.T.Append({ V0, V0 + 1, V0 + 2, V0, V0 + 2, V0 + 3 }); } }
		else if (Sgn > 0) { Full.T.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
		else { Full.T.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
	};
	// un rettangolo di pezzi: da (u0,v0) grande (nu,nv), sul piano At (in pezzi) lungo d
	auto Quad = [&](int32 d, int32 Sgn, float At, float u0, float v0, float nu, float nv, float Unit)
	{
		const int32 u = (d + 1) % 3, v = (d + 2) % 3;
		const int32 V0 = B.V.Num();
		FVector N = FVector::ZeroVector;
		N[d] = Sgn;
		// un filo di ombra sulle facce in basso: i cubetti si leggono meglio
		FLinearColor VC = Paint.Color * (N.Z < 0.f ? 0.7f : (N.Z > 0.f ? 1.05f : 0.9f));
		VC.A = Paint.Emissive;
		for (int32 k = 0; k < 4; ++k)
		{
			FVector P;
			P[d] = C[d] * Res + At * Unit;
			P[u] = C[u] * Res + (u0 + ((k == 1 || k == 2) ? nu : 0.f)) * Unit;
			P[v] = C[v] * Res + (v0 + (k >= 2 ? nv : 0.f)) * Unit;
			B.V.Add(P);
			B.N.Add(N);
			B.C.Add(VC);
			B.UV.Add(FVector2D(Paint.Pattern, 0.0));
		}
		if (Sgn > 0) { B.T.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
		else { B.T.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
	};
	auto Rects = [&](int32 d, int32 Sgn, int32 At, uint32 M)
	{
		for (int32 v = 0; v < 4; ++v) for (int32 u = 0; u < 4; ++u)
		{
			if (!(M & (1u << (u + 4 * v)))) { continue; }
			int32 nu = 1, nv = 1;
			while (u + nu < 4 && (M & (1u << (u + nu + 4 * v)))) { ++nu; }
			const uint32 Row = ((1u << nu) - 1) << u;
			while (v + nv < 4 && ((M >> (4 * (v + nv))) & Row) == Row) { ++nv; }
			for (int32 k = 0; k < nv; ++k) { M &= ~(Row << (4 * (v + k))); }
			Quad(d, Sgn, At, u, v, nu, nv, Res * 0.25f);
		}
	};
	const uint64 Mine = Fine > 1 ? MaskOf(C) : ~0ull;
	for (const FIntVector& D : GDirs)
	{
		const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
		const int32 Sgn = D.X + D.Y + D.Z;
		const bool bNext = Cells.Contains(C + D);
		if (bSound && !bNext && !Original.Contains(C + D)) { SkinFace(D); continue; }
		const uint64 His = bNext ? (Fine > 1 ? MaskOf(C + D) : ~0ull) : 0ull;
		if (Mine == ~0ull && His == ~0ull) { continue; }
		if (Mine == ~0ull && His == 0ull) { Quad(d, Sgn, Sgn > 0 ? 1.f : 0.f, 0.f, 0.f, 1.f, 1.f, Res); continue; }
		if (const uint32 M = Layer(Mine, d, Sgn > 0 ? 3 : 0) & ~Layer(His, d, Sgn > 0 ? 0 : 3)) { Rects(d, Sgn, Sgn > 0 ? 4 : 0, M); }
	}
	if (Mine == ~0ull) { return; }
	// le facce dentro al cubetto rotto
	for (int32 d = 0; d < 3; ++d) for (int32 i = 0; i < 3; ++i)
	{
		const uint32 A = Layer(Mine, d, i), Z = Layer(Mine, d, i + 1);
		if (const uint32 M = A & ~Z) { Rects(d, 1, i + 1, M); }
		if (const uint32 M = Z & ~A) { Rects(d, -1, i + 1, M); }
	}
}

void UEyeBlockMesh::Fill(UEyeMesh* M, const FBuild& B, const FBuild& Full) const
{
	M->ClearAllMeshSections();
	if (B.V.Num()) { M->CreateMeshSection_LinearColor(0, B.V, B.T, B.N, B.UV, B.C, bSolidShots && !Shell, false); }
	if (Shell && Full.V.Num()) { M->SetSolid(Full.V, Full.T); }
	if (bSkin && Full.V.Num()) { M->CreateMeshSection_LinearColor(1, Full.V, Full.T, Full.N, Full.UV, Full.C, false, false); M->SetMaterial(1, SkinMat); }
	Touchable(M, B.V.Num() > 0 || Full.V.Num() > 0);
}

void UEyeBlockMesh::Touchable(UEyeMesh* T, bool bAny) const
{
	if (!bSolidShots) { return; }
	T->SetCollisionEnabled(bAny ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	T->SetCollisionResponseToAllChannels(ECR_Ignore);
	T->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void UEyeBlockMesh::Follow(UEyeMesh* T) const
{
	T->SetVisibility(GetVisibleFlag());
	T->SetHiddenInGame(bHiddenInGame);
	T->SetCastShadow(CastShadow);
	T->SetMaterial(0, GetMaterial(0));
	const TArray<float>& D = GetCustomPrimitiveData().Data;
	for (int32 i = 0; i < D.Num(); ++i) { T->SetCustomPrimitiveDataFloat(i, D[i]); }
}

void UEyeBlockMesh::OnVisibilityChanged()
{
	Super::OnVisibilityChanged();
	for (UEyeMesh* T : Tiles) { if (T) { T->SetVisibility(GetVisibleFlag()); } }
	if (Shell) { Shell->SetVisibility(GetVisibleFlag()); }
	RestTiles();
	if (GetVisibleFlag() && bLate) { bLate = false; Rebuild(); }
}

void UEyeBlockMesh::OnHiddenInGameChanged()
{
	Super::OnHiddenInGameChanged();
	for (UEyeMesh* T : Tiles) { if (T) { T->SetHiddenInGame(bHiddenInGame); } }
	if (Shell) { Shell->SetHiddenInGame(bHiddenInGame); }
	RestTiles();
}

void UEyeBlockMesh::RestTiles()
{
	// i tasselli di uno scafo nascosto (le navi coi modelli di Blender tengono i cubetti solo per i colpi) non seguono la nave
	const bool bShown = GetVisibleFlag() && !bHiddenInGame;
	for (UEyeMesh* T : Tiles) { if (T) { if (bShown) { EyeBlocks::Wake(T); } else { EyeBlocks::Sleep(T); } } }
}

void UEyeBlockMesh::SetMaterial(int32 Index, UMaterialInterface* Mat)
{
	Super::SetMaterial(Index, Mat);
	for (UEyeMesh* T : Tiles) { if (T) { T->SetMaterial(Index, Mat); } }
}

void UEyeBlockMesh::DestroyComponent(bool bPromoteChildren)
{
	for (UEyeMesh* T : Tiles) { if (T) { T->DestroyComponent(); } }
	Tiles.Reset();
	TileAt.Reset();
	if (Shell) { Shell->DestroyComponent(); Shell = nullptr; }
	Super::DestroyComponent(bPromoteChildren);
}

void UEyeBlockMesh::Touch(const FIntVector& C)
{
	if (!bTiled) { return; }
	Dirty.Add(TileOf(C));
	if (bSkin) { for (int32 q = 0; q < 8; ++q) { Dirty.Add(TileOf(C + FIntVector((q & 1) ? 1 : -1, (q & 2) ? 1 : -1, (q & 4) ? 1 : -1))); } }   // la pelle si sposta anche di sbieco
	for (const FIntVector& D : GDirs) { Dirty.Add(TileOf(C + D)); }   // sul bordo cambia anche il vicino
}

void UEyeBlockMesh::Measure()
{
	Lo = FIntVector(INT32_MAX);
	Hi = FIntVector(INT32_MIN);
	for (const TPair<FIntVector, FCell>& It : Cells)
	{
		const FIntVector C = It.Key;
		Lo = FIntVector(FMath::Min(Lo.X, C.X), FMath::Min(Lo.Y, C.Y), FMath::Min(Lo.Z, C.Z));
		Hi = FIntVector(FMath::Max(Hi.X, C.X), FMath::Max(Hi.Y, C.Y), FMath::Max(Hi.Z, C.Z));
	}
	// quanto e' grande il cubetto che si vede (M_VoxelShip, Tools/build_cubetti_mondo.py)
	const float Shown = Fine > 1 ? PieceSize() : (Res <= 25.f ? Res : Res / FMath::RoundToFloat(Res / 12.5f));
	SetCustomPrimitiveDataFloat(10, Shown);
	bTiled = Cells.Num() >= TiledFrom || Tiles.Num() > 0;
}

void UEyeBlockMesh::BuildLater()
{
	Measure();
	bAll = true;
	RebuildSoon();
}

void UEyeBlockMesh::Rebuild()
{
	bStale = bAll = false;
	Dirty.Reset();
	Measure();
	ShellHoles();
	if (!bTiled)
	{
		FBuild B, Full;
		(Shell ? Full : B).V.Reserve(Cells.Num() * 8);
		for (const TPair<FIntVector, FCell>& It : Cells) { Emit(It.Key, It.Value, B, Full); }
		Fill(this, B, Full);
		return;
	}
	ClearAllMeshSections();
	struct FTwo { FBuild B, Full; };
	TMap<FIntVector, FTwo> All;
	for (const TPair<FIntVector, FCell>& It : Cells) { FTwo& Two = All.FindOrAdd(TileOf(It.Key)); Emit(It.Key, It.Value, Two.B, Two.Full); }
	for (const TPair<FIntVector, int32>& It : TileAt) { if (!All.Contains(It.Key) && Tiles[It.Value]) { Tiles[It.Value]->ClearAllMeshSections(); } }
	for (const TPair<FIntVector, FTwo>& It : All)
	{
		int32& I = TileAt.FindOrAdd(It.Key, -1);
		if (I < 0)
		{
			UEyeMesh* T = NewObject<UEyeMesh>(GetOwner(), NAME_None, RF_Transient);
			T->SetupAttachment(this);
			T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			T->bNeverDistanceCull = bNeverDistanceCull;
			T->RegisterComponent();
			I = Tiles.Add(T);
		}
		Follow(Tiles[I]);
		Fill(Tiles[I], It.Value.B, It.Value.Full);
	}
	RestTiles();
}

void UEyeBlockMesh::RebuildDirty(double Budget)
{
	if (!bTiled) { Rebuild(); return; }
	const double TS = FPlatformTime::Seconds();
	if (!bMore || HolesAt != Cells.Num()) { ShellHoles(); HolesAt = Cells.Num(); }   // alla seconda rata i buchi del guscio sono gia' fatti
	bMore = false;
	static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeBlocchiTempi"));
	if (bTell && Dirty.Num()) { UE_LOG(LogTemp, Display, TEXT("EyeBlocchi: guscio %.1f ms, riquadri da rifare %d, pezzi %d"), (FPlatformTime::Seconds() - TS) * 1000.0, Dirty.Num(), Original.Num()); }
	bStale = false;
	const TSet<FIntVector> Now = MoveTemp(Dirty);
	Dirty.Reset();
	const double T0 = FPlatformTime::Seconds();
	for (const FIntVector& K : Now)
	{
		// (Claude di Simo) uno scafo lontano colpito da una bomba rifaceva decine di riquadri insieme (24 ms): ora a rate
		if (Budget > 0.0 && FPlatformTime::Seconds() - T0 > Budget) { Dirty.Add(K); continue; }
		const int32* I = TileAt.Find(K);
		if (!I || !Tiles[*I]) { continue; }
		FBuild B, Full;
		const FIntVector O(K.X * TileCells, K.Y * TileCells, K.Z * TileCells);
		for (int32 z = 0; z < TileCells; ++z) for (int32 y = 0; y < TileCells; ++y) for (int32 x = 0; x < TileCells; ++x)
		{
			const FIntVector C = O + FIntVector(x, y, z);
			if (const FCell* Cell = Cells.Find(C)) { Emit(C, *Cell, B, Full); }
		}
		Fill(Tiles[*I], B, Full);
	}
}

void UEyeBlockMesh::Take(const TArray<FIntVector>& What, TMap<FIntVector, FCell>& Out)
{
	for (const FIntVector& C : What)
	{
		if (const FCell* F = Cells.Find(C)) { Out.Add(C, *F); Cells.Remove(C); Touch(C); }
	}
	RebuildDirty();
}

void UEyeBlockMesh::Give(const TMap<FIntVector, FCell>& What)
{
	for (const TPair<FIntVector, FCell>& It : What) { if (!Cells.Contains(It.Key)) { Cells.Add(It.Key, It.Value); Touch(It.Key); } }
	RebuildDirty();
}

void UEyeBlockMesh::RebuildSoon()
{
	if (bStale) { return; }
	UWorld* W = GetWorld();
	if (!W) { Rebuild(); return; }
	bStale = true;
	// uno scafo lontano sotto i colpi: i buchi si rifanno tre volte al secondo, non a ogni colpo (da li' non si vede la differenza)
	float Wait = 0.f;
	if (const APlayerController* PC = W->GetFirstPlayerController(); bTiled && PC && PC->PlayerCameraManager && Hi.X >= Lo.X)
	{
		const FVector Eye = EyeBlocks::Where(this).InverseTransformPosition(PC->PlayerCameraManager->GetCameraLocation());
		if (FBox(FVector(Lo) * Res, FVector(Hi + FIntVector(1)) * Res).ComputeSquaredDistanceToPoint(Eye) > FMath::Square(9000.f)) { Wait = bMore ? 0.001f : 0.33f; }
	}
	const bool bFar = Wait > 0.f;
	auto Again = FTimerDelegate::CreateWeakLambda(this, [this, bFar]()
	{
		if (!bStale) { return; }
		if (!GetVisibleFlag() && !bGhost) { bStale = false; bLate = true; return; }   // nascosta: si rifa' quando torna
		// (Claude di Manu) le mesh nuove a rate: 3 millesimi a fotogramma, il resto al prossimo (i buchi dei colpi invece subito)
		static uint64 Frame = 0;
		static double Spent = 0.0;
		if (Frame != GFrameCounter) { Frame = GFrameCounter; Spent = 0.0; }
		if (bAll && Spent > 0.003) { bStale = false; RebuildSoon(); return; }
		const double T0 = FPlatformTime::Seconds();
		if (bAll) { Rebuild(); } else { RebuildDirty(bFar ? 0.003 : 0.0); }
		if (Dirty.Num() && !bStale) { bMore = true; RebuildSoon(); }
		Spent += FPlatformTime::Seconds() - T0;
	});
	if (Wait > 0.f) { FTimerHandle H; W->GetTimerManager().SetTimer(H, Again, Wait, false); } else { W->GetTimerManager().SetTimerForNextTick(Again); }
}

void UEyeBlockMesh::SetSkin(UMaterialInterface* Mat, int32 Style, const FBox& Pin)
{
	bSkin = Mat != nullptr;
	SkinMat = Mat;
	SkinStyle = Style;
	SkinAt.Reset();
	if (!bSkin) { return; }
	// gli angoli delle facce di fuori, chi e' vicino a chi, il colore medio di chi ci sta attorno
	TMap<FIntVector, int32> At;
	TArray<FIntVector> Grid;
	TArray<FLinearColor> Col;
	TArray<int32> Num;
	TArray<FIntVector4> Quads;
	for (const TPair<FIntVector, FCell>& It : Original)
	{
		for (const FIntVector& D : GDirs)
		{
			if (Original.Contains(It.Key + D)) { continue; }
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2), u = (d + 1) % 3, v = (d + 2) % 3;
			const bool bPlus = D.X + D.Y + D.Z > 0;
			int32 I[4];
			for (int32 k = 0; k < 4; ++k)
			{
				FIntVector A = It.Key;
				A[d] += bPlus ? 1 : 0;
				A[u] += (k == 1 || k == 2) ? 1 : 0;
				A[v] += k >= 2 ? 1 : 0;
				int32& X = At.FindOrAdd(A, -1);
				if (X < 0) { X = Grid.Add(A); Col.Add(FLinearColor(0.f, 0.f, 0.f, 0.f)); Num.Add(0); }
				I[k] = X;
				Col[X] += FLinearColor(It.Value.Color.R, It.Value.Color.G, It.Value.Color.B, It.Value.Emissive);
				++Num[X];
			}
			Quads.Add(bPlus ? FIntVector4(I[0], I[1], I[2], I[3]) : FIntVector4(I[0], I[3], I[2], I[1]));   // girano tutte dallo stesso verso
		}
	}
	TArray<FVector3f> P, Sum;
	TArray<bool> Still;
	P.SetNumUninitialized(Grid.Num());
	Still.SetNumUninitialized(Grid.Num());
	for (int32 i = 0; i < Grid.Num(); ++i) { P[i] = FVector3f(Grid[i]) * Res; Still[i] = Pin.IsValid && Pin.IsInsideOrOn(FVector(P[i])); }
	const TArray<FVector3f> P0 = P;
	TArray<int32> Near;
	// Taubin: un passo che liscia e uno che rigonfia, cosi' lo scafo non si restringe
	for (int32 Step = 0; Step < 24; ++Step)
	{
		Sum.Init(FVector3f::ZeroVector, P.Num());
		Near.Init(0, P.Num());
		for (const FIntVector4& Q : Quads)
		{
			for (int32 k = 0; k < 4; ++k) { const int32 A = Q[k], B = Q[(k + 1) & 3]; Sum[A] += P[B]; Sum[B] += P[A]; ++Near[A]; ++Near[B]; }
		}
		const float F = (Step & 1) ? -0.52f : 0.5f;
		for (int32 i = 0; i < P.Num(); ++i)
		{
			if (Still[i] || !Near[i]) { continue; }
			const FVector3f To = P[i] + (Sum[i] / Near[i] - P[i]) * F;
			P[i] = P0[i] + (To - P0[i]).GetClampedToMaxSize(Res * 0.95f);   // mai lontana dai cubetti: i colpi si prendono li'
		}
	}
	TArray<FVector3f> N;
	N.Init(FVector3f::ZeroVector, P.Num());
	for (const FIntVector4& Q : Quads)
	{
		const FVector3f A = FVector3f::CrossProduct(P[Q[2]] - P[Q[0]], P[Q[3]] - P[Q[1]]);
		for (int32 k = 0; k < 4; ++k) { N[Q[k]] += A; }
	}
	SkinAt.Reserve(Grid.Num());
	for (int32 i = 0; i < Grid.Num(); ++i) { SkinAt.Add(Grid[i], { P[i], N[i].GetSafeNormal(UE_SMALL_NUMBER, FVector3f::UpVector), Col[i] / float(FMath::Max(1, Num[i])) }); }
}

void UEyeBlockMesh::Bevel()
{
	if (Fine != 4) { return; }
	for (const TPair<FIntVector, FCell>& It : Cells)
	{
		const FIntVector C = It.Key;
		uint64 Off = 0;
		for (int32 a = 0; a < 3; ++a)   // lo spigolo corre lungo a
		{
			const int32 b = (a + 1) % 3, c = (a + 2) % 3;
			for (int32 sb = -1; sb <= 1; sb += 2) for (int32 sc = -1; sc <= 1; sc += 2)
			{
				FIntVector B(0), D(0);
				B[b] = sb;
				D[c] = sc;
				if (Cells.Contains(C + B) || Cells.Contains(C + D) || Cells.Contains(C + B + D)) { continue; }
				int32 P[3];
				P[b] = sb > 0 ? 3 : 0;
				P[c] = sc > 0 ? 3 : 0;
				for (P[a] = 0; P[a] < 4; ++P[a]) { Off |= PieceBit(P[0], P[1], P[2]); }
			}
		}
		if (Off) { Left.Add(C, MaskOf(C) & ~Off); }
	}
}

bool UEyeBlockMesh::SolidAt(const FVector& L) const
{
	const float R = PieceSize();
	const FIntVector F(FMath::FloorToInt(L.X / R), FMath::FloorToInt(L.Y / R), FMath::FloorToInt(L.Z / R));
	if (Fine <= 1) { return Cells.Contains(F); }
	const FIntVector C = CellOfPiece(F);
	return Cells.Contains(C) && (MaskOf(C) & BitOfPiece(F)) != 0;
}

bool UEyeBlockMesh::TakePiece(const FIntVector& F)
{
	const FIntVector C = Fine > 1 ? CellOfPiece(F) : F;
	if (!Cells.Contains(C)) { return false; }
	if (Fine > 1)
	{
		uint64 M = MaskOf(C);
		const uint64 Bit = BitOfPiece(F);
		if (!(M & Bit)) { return false; }
		M &= ~Bit;
		if (M) { Left.Add(C, M); } else { Left.Remove(C); Cells.Remove(C); }
	}
	else { Cells.Remove(C); }
	Worn.Remove(F);
	Touch(C);
	return true;
}

int32 UEyeBlockMesh::Blast(const FVector& WorldPoint, float Radius, bool bFx)
{
	const FTransform Xf = EyeBlocks::Where(this);
	const float U = PieceSize();
	const FVector L = Xf.InverseTransformPosition(WorldPoint) / U;   // in pezzi
	const float Sc = FMath::Max(Xf.GetScale3D().GetMax(), 0.01f);
	const float R = FMath::Max(Radius / (U * Sc), 0.8f), R2 = R * R;
	const FIntVector A(FMath::FloorToInt((L.X - R) / Fine), FMath::FloorToInt((L.Y - R) / Fine), FMath::FloorToInt((L.Z - R) / Fine));
	const FIntVector Z(FMath::FloorToInt((L.X + R) / Fine), FMath::FloorToInt((L.Y + R) / Fine), FMath::FloorToInt((L.Z + R) / Fine));
	AEyeTerraFX* FX = bFx ? AEyeTerraFX::Get(this) : nullptr;
	int32 Shown = 0, Gone = 0;
	auto Fly = [&](const FVector& Piece, const FLinearColor& Col)
	{
		if (!FX || Shown >= 14 || (Shown > 0 && FMath::FRand() > 0.35f)) { return; }
		++Shown;
		const FVector W = Xf.TransformPosition((Piece + 0.5f) * U);
		FX->Gib(W, (W - WorldPoint).GetSafeNormal() * FMath::FRandRange(250.f, 600.f) + FVector(0, 0, 300.f), FVector(U * Sc * (Fine > 1 ? 1.f : 1.5f)), Col, FQuat(FMath::VRand(), FMath::FRand()), 6.f);
	};
	for (int32 z = A.Z; z <= Z.Z; ++z) for (int32 y = A.Y; y <= Z.Y; ++y) for (int32 x = A.X; x <= Z.X; ++x)
	{
		const FIntVector C(x, y, z);
		const FCell* Cell = Cells.Find(C);
		if (!Cell) { continue; }
		const FLinearColor Col = Cell->Color;
		if (Fine <= 1)
		{
			if ((FVector(C) + 0.5f - L).SizeSquared() > R2) { continue; }
			Fly(FVector(C), Col);
			Cells.Remove(C);
			Worn.Remove(C);
			Touch(C);
			++Gone;
			continue;
		}
		const uint64 Was = MaskOf(C);
		uint64 M = Was;
		for (int32 k = 0; k < 64; ++k)
		{
			if (!(Was & (1ull << k))) { continue; }
			const FIntVector F(x * 4 + (k & 3), y * 4 + ((k >> 2) & 3), z * 4 + (k >> 4));
			if ((FVector(F) + 0.5f - L).SizeSquared() > R2) { continue; }
			M &= ~(1ull << k);
			Worn.Remove(F);
			++Gone;
			Fly(FVector(F), Col);
		}
		if (M == Was) { continue; }
		if (M) { Left.Add(C, M); } else { Left.Remove(C); Cells.Remove(C); }
		Touch(C);
	}
	if (Gone) { RebuildSoon(); }
	return Gone;
}

int32 UEyeBlockMesh::HitCell(const FVector& WorldPoint, float Damage, float Tough, bool bFx, FVector& OutCenter)
{
	const FTransform Xf = EyeBlocks::Where(this);
	const float U = PieceSize();
	const FVector L = Xf.InverseTransformPosition(WorldPoint) / U;
	FIntVector K(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
	auto Has = [&](const FIntVector& F) { return SolidAt((FVector(F) + 0.5f) * U); };
	if (!Has(K))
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
			if (!Has(N)) { continue; }
			const float D = FMath::Max3(FMath::Abs(N.X + 0.5f - L.X), FMath::Abs(N.Y + 0.5f - L.Y), FMath::Abs(N.Z + 0.5f - L.Z));
			if (D < Best) { Best = D; K = N; bFound = true; }
		}
		if (!bFound) { return -1; }
	}
	OutCenter = Xf.TransformPosition((FVector(K) + 0.5f) * U);
	const float Sc = FMath::Max(Xf.GetScale3D().GetMax(), 0.01f);
	const FLinearColor Col = Cells[Fine > 1 ? CellOfPiece(K) : K].Color;
	AEyeTerraFX* FX = bFx ? AEyeTerraFX::Get(this) : nullptr;
	float& W = Worn.FindOrAdd(K);
	W += Damage;
	if (W < Tough)
	{
		// regge: schegge del suo colore, tante quanto e' rovinato
		if (FX) { FX->Debris(WorldPoint, Col, 2 + FMath::RoundToInt(4.f * W / Tough), (WorldPoint - OutCenter).GetSafeNormal() * 400.f, 350.f, FMath::Clamp(U * Sc * 0.05f, 4.f, 22.f)); }
		return 0;
	}
	TakePiece(K);
	if (FX)
	{
		// si stacca UN cubetto: cade intero, con le sue briciole
		FX->Gib(OutCenter, (WorldPoint - OutCenter).GetSafeNormal() * FMath::FRandRange(250.f, 500.f) + FVector(0, 0, 200.f), FVector(U * Sc * 0.9f), Col, FQuat(FMath::VRand(), FMath::FRand()), 6.f);
		FX->Debris(WorldPoint, Col, 8, FVector::ZeroVector, 700.f, FMath::Clamp(U * Sc * 0.08f, 6.f, 34.f));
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
	const FTransform Xf = EyeBlocks::Where(this);
	const FVector S = Xf.InverseTransformPosition(Start) / Res;
	const FVector D = Xf.InverseTransformPosition(Start + Dir * MaxDist) / Res - S;
	if (D.SizeSquared() < KINDA_SMALL_NUMBER) { return false; }
	// prima: tocca l'ingombro?
	double T0 = 0.0, T1 = 1.0;
	for (int32 a = 0; a < 3; ++a)
	{
		const double L = Lo[a], H = Hi[a] + 1.0;
		if (FMath::Abs(D[a]) < 1e-9) { if (S[a] < L || S[a] > H) { return false; } continue; }
		double Ta = (L - S[a]) / D[a], Tb = (H - S[a]) / D[a];
		if (Ta > Tb) { Swap(Ta, Tb); }
		T0 = FMath::Max(T0, Ta);
		T1 = FMath::Min(T1, Tb);
		if (T0 > T1) { return false; }
	}
	// poi casella per casella, senza saltarne (la griglia e' G caselle per cubetto); ritorna il T del primo pieno
	auto March = [&S, &D](double From, double To, int32 G, int32 MaxSteps, TFunctionRef<bool(const FIntVector&, double, double)> Hit)
	{
		const double Eps = 1e-9;
		FIntVector C;
		double Next[3], Inc[3];
		int32 St[3];
		for (int32 a = 0; a < 3; ++a)
		{
			const double P = (S[a] + D[a] * (From + Eps)) * G, V = D[a] * G;
			C[a] = FMath::FloorToInt(P);
			St[a] = V > 0.0 ? 1 : -1;
			Inc[a] = FMath::Abs(V) < 1e-12 ? 1e30 : 1.0 / FMath::Abs(V);
			Next[a] = FMath::Abs(V) < 1e-12 ? 1e30 : From + (V > 0.0 ? (C[a] + 1 - P) : (P - C[a])) * Inc[a];
		}
		double T = From;
		for (int32 n = 0; n < MaxSteps && T <= To; ++n)
		{
			const int32 a = Next[0] < Next[1] ? (Next[0] < Next[2] ? 0 : 2) : (Next[1] < Next[2] ? 1 : 2);
			if (Hit(C, T, Next[a])) { return true; }
			T = Next[a];
			Next[a] += Inc[a];
			C[a] += St[a];
		}
		return false;
	};
	double Found = -1.0;
	March(T0, T1, 1, 6000, [&](const FIntVector& C, double Ta, double Tb)
	{
		if (!Cells.Contains(C)) { return false; }
		const uint64 M = Fine > 1 ? MaskOf(C) : ~0ull;
		if (M == ~0ull) { Found = Ta; return true; }
		return March(Ta, Tb, 4, 14, [&](const FIntVector& F, double Tp, double)
		{
			if (CellOfPiece(F) != C || !(M & BitOfPiece(F))) { return false; }
			Found = Tp;
			return true;
		});
	});
	if (Found < 0.0) { return false; }
	OutDist = Found * MaxDist;
	return true;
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
	if (Shell) { ShellSoot = FMath::Max(ShellSoot, Amount); Shell->SetCustomPrimitiveDataFloat(3, ShellSoot); }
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
			if (M && ShapeOf(M) != EShape::None && !M->ComponentHasTag(TEXT("EyeNoBlock")) && (M->IsVisible() || M->ComponentHasTag(TEXT("EyeBoxed")) || (M->GetVisibleFlag() && M->ComponentHasTag(TEXT("EyeNasce"))))) { Boxes.Add(M); }
		}
		if (Boxes.IsEmpty())
		{
			return nullptr;
		}
		TMap<FIntVector, UEyeBlockMesh::FCell> Cells;
		for (UStaticMeshComponent* M : Boxes)
		{
			const EShape S = ShapeOf(M);
			// la scatola nello spazio di Root (le prime cose sono il corpo, i dettagli vengono dopo e vincono)
			const FTransform T = M->GetRelativeTransform();   // figlia diretta: vale anche se dorme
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
				if (M->GetCollisionEnabled() == ECollisionEnabled::NoCollision) { Sleep(M); }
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
		PM->RegisterComponent();
		PM->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // (Claude di Simo) disegno locale: non scorre quando si muove
		PM->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta
		PM->bNeverDistanceCull = true;             // le navi in cielo si vedono anche da lontano
		PM->Res = Res;
		PM->Cells = MoveTemp(Cells);
		PM->Remember();
		if (bKeepBoxes) { PM->BuildLater(); } else { PM->Rebuild(); }
		return PM;
	}

	void Sleep(USceneComponent* C)
	{
		if (!C || !C->GetAttachParent() || C->ComponentHasTag(TEXT("EyeDorme"))) { return; }
		C->ComponentTags.Add(TEXT("EyeDorme"));
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
	}

	void Wake(USceneComponent* C)
	{
		if (!C || !C->ComponentTags.Remove(TEXT("EyeDorme"))) { return; }
		C->SetUsingAbsoluteLocation(false);
		C->SetUsingAbsoluteRotation(false);
		C->SetUsingAbsoluteScale(false);
		C->UpdateComponentToWorld();
	}

	FTransform Where(const USceneComponent* C)
	{
		if (!C->ComponentHasTag(TEXT("EyeDorme")) || !C->GetAttachParent()) { return C->GetComponentTransform(); }
		return C->GetRelativeTransform() * C->GetAttachParent()->GetComponentTransform();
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
			if (M && M->GetAttachParent() && ShapeOf(M) != EShape::None && !M->ComponentHasTag(TEXT("EyeNoBlock")) && (M->IsVisible() || M->ComponentHasTag(TEXT("EyeBoxed")) || (M->GetVisibleFlag() && M->ComponentHasTag(TEXT("EyeNasce"))))) { Roots.Add(M->GetAttachParent()); }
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
