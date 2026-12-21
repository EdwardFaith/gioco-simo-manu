#include "Terra/EyeTerraGrass.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	const FTransform Hidden(FQuat::Identity, FVector(0.f, 0.f, -100000.f), FVector::ZeroVector);
}

AEyeTerraGrass::AEyeTerraGrass()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Grass"));
	ISM->SetupAttachment(RootComponent);
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetCastShadow(false);
	ISM->bAffectDistanceFieldLighting = false;
	ISM->NumCustomDataFloats = 4;
	ISM->bUseDefaultCollision = false;
	ISM->SetCanEverAffectNavigation(false);
}

void AEyeTerraGrass::Init()
{
	bInit = true;
	ISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	ISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraParticle")));
	ISM->SetCullDistances(0, (int32)(CellSize * (RadiusCells + 0.5f)));
	TArray<FTransform> Xf;
	Xf.Init(Hidden, Capacity);
	ISM->AddInstances(Xf, false, true, false);
	const float Zero[4] = { 0, 0, 0, 0 };
	for (int32 i = 0; i < Capacity; ++i) { ISM->SetCustomData(i, MakeArrayView(Zero, 4), false); }
	Free.Reserve(Capacity);
	for (int32 i = Capacity - 1; i >= 0; --i) { Free.Add(i); }
	ISM->MarkRenderStateDirty();
}

int32 AEyeTerraGrass::Alloc(const FTransform& Xf, const FLinearColor& Color, float Glow)
{
	if (Free.Num() == 0) { return INDEX_NONE; }
	const int32 I = Free.Pop(EAllowShrinking::No);
	ISM->UpdateInstanceTransform(I, Xf, true, false, true);
	const float D[4] = { Color.R, Color.G, Color.B, Glow };
	ISM->SetCustomData(I, MakeArrayView(D, 4), false);
	++Used;
	bDirty = true;
	return I;
}

void AEyeTerraGrass::FreeCell(FCell& Cell)
{
	for (const int32 I : Cell.Slots)
	{
		ISM->UpdateInstanceTransform(I, Hidden, true, false, true);
		Free.Add(I);
		--Used;
	}
	Cell.Slots.Reset();
	Cell.Spots.Reset();
	bDirty = true;
}

bool AEyeTerraGrass::BuildCell(const FIntPoint& C, float FromZ)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Origin(C.X * CellSize, C.Y * CellSize, 0.f);
	if (!W || !W->IsGeneratedAt(Origin + FVector(CellSize * 0.5f, CellSize * 0.5f, 0.f))) { return false; }
	FCell& Cell = Cells.Add(C);
	FRandomStream Rn(HashCombine(GetTypeHash(C.X * 7919), GetTypeHash(C.Y * 104729)));
	constexpr int32 Grid = 6;
	const float Step = CellSize / Grid;
	auto Var = [&Rn](const FLinearColor& B, float Lo, float Hi)
	{
		const float K = Rn.FRandRange(Lo, Hi);
		return FLinearColor(B.R * K * Rn.FRandRange(0.9f, 1.1f), B.G * K * Rn.FRandRange(0.9f, 1.1f), B.B * K, 1.f);
	};
	for (int32 gy = 0; gy < Grid; ++gy)
	for (int32 gx = 0; gx < Grid; ++gx)
	{
		const float X = Origin.X + (gx + Rn.FRand()) * Step, Y = Origin.Y + (gy + Rn.FRand()) * Step;
		FIntVector V;
		FVector HP, HN;
		float HD = 0.f;
		if (!W->Raycast(FVector(X, Y, FromZ), FVector(0, 0, -1), 2600.f, V, HP, HN, HD)) { continue; }
		if (HN.Z < 0.7f || HP.Z < (WaterLevel + 0.5f) * VoxelSize) { continue; }
		const uint8 T = W->GetVoxel(V) & 0x7F;
		FLinearColor Blade, Petal(1.f, 1.f, 1.f), Heart(0.9f, 0.7f, 0.1f), Stone;
		float PTuft = 0.f, PFlower = 0.f, PPebble = 0.f, HMin = 22.f, HMax = 58.f, PetalGlow = 0.f;
		switch (T)
		{
		case Moss: Blade = FLinearColor(0.09f, 0.2f, 0.04f); PTuft = 0.85f; PFlower = 0.07f; Petal = FLinearColor(0.35f, 0.4f, 1.f); Heart = FLinearColor(0.9f, 0.9f, 0.6f); PetalGlow = 0.4f; break;
		case AshGrass: Blade = FLinearColor(0.21f, 0.22f, 0.11f); PTuft = 0.7f; PFlower = 0.1f; break;
		case RedGrass: Blade = FLinearColor(0.5f, 0.05f, 0.03f); PTuft = 0.8f; PFlower = 0.04f; Petal = FLinearColor(0.85f, 0.8f, 0.7f); Heart = FLinearColor(0.15f, 0.02f, 0.02f); break;
		case Dirt: Blade = FLinearColor(0.24f, 0.19f, 0.09f); PTuft = 0.22f; PPebble = 0.1f; HMin = 10.f; HMax = 26.f; Stone = FLinearColor(0.2f, 0.15f, 0.1f); break;
		case Rock: case Rubble: PPebble = 0.35f; Stone = FLinearColor(0.22f, 0.21f, 0.2f); break;
		case DarkRock: case Scorched: PPebble = 0.3f; Stone = FLinearColor(0.08f, 0.075f, 0.07f); break;
		case Sand: PPebble = 0.12f; Stone = FLinearColor(0.5f, 0.45f, 0.36f); break;
		case Ash: case AshSnow: PPebble = 0.1f; Stone = FLinearColor(0.3f, 0.29f, 0.27f); break;
		default: continue;
		}
		// Chiazze continue in coordinate mondo, anche ai confini dei chunk.
		const float Patch=FMath::PerlinNoise2D(FVector2D(X,Y)*0.00092);
		const int32 PlanetId=PlanetAtWorld(X);
		if (PTuft>0.f)
		{
			PTuft=FMath::Clamp(PTuft+Patch*0.43f,0.04f,0.96f);
			HMax*=1.f+Patch*0.44f;
			Blade*=1.f+Patch*0.38f;
			if (CityStyle(PlanetId)==2)
			{
				Petal=FLinearColor(0.12f,0.91f,0.62f);
				Heart=FLinearColor(0.79f,1.f,0.16f);
				PetalGlow=0.76f;
				PFlower*=1.35f;
			}
			else if (PlanetId==4 || PlanetId==14) { Blade*=FLinearColor(0.58f,0.85f,1.35f); HMax*=0.74f; }
		}
		else if (PPebble>0.f) { Stone*=1.f+Patch*0.55f; PPebble*=1.f+Patch*0.68f; }
		FSpot S;
		S.Voxel = V;
		S.Begin = Cell.Slots.Num();
		auto Add = [&](const FTransform& Xf, const FLinearColor& Col, float Glow)
		{
			const int32 I = Alloc(Xf, Col, Glow);
			if (I != INDEX_NONE) { Cell.Slots.Add(I); }
		};
		const FVector Base(X, Y, HP.Z);
		const float Pick = Rn.FRand();
		if (Pick < PFlower)
		{
			// un fiore: lo stelo, otto petali a stella, il cuore
			const float H = Rn.FRandRange(22.f, 40.f);
			const FRotator Lean(Rn.FRandRange(-8.f, 8.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-8.f, 8.f));
			Add(FTransform(Lean, Base + Lean.RotateVector(FVector(0, 0, H * 0.5f)), FVector(0.012f, 0.012f, H / 100.f)), Var(FLinearColor(0.08f, 0.16f, 0.04f), 0.9f, 1.2f), 0.f);
			const FVector Head = Base + Lean.RotateVector(FVector(0, 0, H));
			const float PS = Rn.FRandRange(0.8f, 1.25f);
			for (int32 k = 0; k < 4; ++k)
			{
				const FRotator R(Lean.Pitch * 0.5f, Lean.Yaw + k * 45.f, Lean.Roll * 0.5f);
				Add(FTransform(R, Head, FVector(0.11f * PS, 0.03f * PS, 0.012f)), Var(Petal, 0.85f, 1.1f), PetalGlow);
			}
			Add(FTransform(Lean, Head + FVector(0, 0, 1.f), FVector(0.035f * PS, 0.035f * PS, 0.022f)), Heart, PetalGlow * 0.5f);
		}
		else if (Pick < PFlower + PTuft)
		{
			// un ciuffo: tre-cinque fili piegati in fuori
			const int32 N = Rn.RandRange(4, 6);
			const float Yaw0 = Rn.FRandRange(0.f, 360.f);
			for (int32 k = 0; k < N; ++k)
			{
				const float H = Rn.FRandRange(HMin, HMax);
				const float Ya = Yaw0 + k * (360.f / N) + Rn.FRandRange(-20.f, 20.f);
				const FRotator R(Rn.FRandRange(-6.f, 6.f), Ya, Rn.FRandRange(8.f, 30.f));
				const FVector At = Base + FVector(Rn.FRandRange(-9.f, 9.f), Rn.FRandRange(-9.f, 9.f), 0.f);
				// le punte piu' chiare: i fili alti prendono la luce
				Add(FTransform(R, At + R.RotateVector(FVector(0, 0, H * 0.5f)), FVector(Rn.FRandRange(0.025f, 0.045f), 0.008f, H / 100.f)), Var(Blade, 0.85f + H / 120.f, 1.3f + H / 80.f), 0.f);
			}
		}
		else if (Rn.FRand() < PPebble)
		{
			// un sasso, mezzo affondato
			const float Sz = Rn.FRandRange(5.f, 16.f);
			const FRotator R(Rn.FRandRange(-25.f, 25.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-25.f, 25.f));
			const FVector Sc(Sz / 100.f, Sz * Rn.FRandRange(0.6f, 1.f) / 100.f, Sz * Rn.FRandRange(0.35f, 0.65f) / 100.f);
			Add(FTransform(R, Base + FVector(0, 0, Sc.Z * 25.f), Sc), Var(Stone, 0.7f, 1.4f), 0.f);
			if (Rn.FRand() < 0.3f)
			{
				const float S2 = Sz * 0.5f;
				Add(FTransform(FRotator(0.f, Rn.FRandRange(0.f, 360.f), 0.f), Base + FVector(Rn.FRandRange(-14.f, 14.f), Rn.FRandRange(-14.f, 14.f), S2 * 0.15f), FVector(S2, S2 * 0.8f, S2 * 0.5f) / 100.f), Var(Stone, 0.7f, 1.3f), 0.f);
			}
		}
		S.End = Cell.Slots.Num();
		if (S.End > S.Begin) { Cell.Spots.Add(S); }
	}
	return true;
}

void AEyeTerraGrass::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W || !P->IsReady()) { return; }
	if (!bInit) { Init(); }
	const FVector Feet = P->GetActorLocation();
	const FIntPoint Mid(FMath::FloorToInt(Feet.X / CellSize), FMath::FloorToInt(Feet.Y / CellSize));

	// via le celle lontane
	for (auto It = Cells.CreateIterator(); It; ++It)
	{
		const FIntPoint D = It.Key() - Mid;
		if (D.X * D.X + D.Y * D.Y > (RadiusCells + 1) * (RadiusCells + 1))
		{
			FreeCell(It.Value());
			It.RemoveCurrent();
		}
	}
	// le nuove, dalle piu' vicine: poche per fotogramma
	int32 Budget = 3;
	for (int32 R = 0; R <= RadiusCells && Budget > 0; ++R)
	{
		for (int32 dy = -R; dy <= R && Budget > 0; ++dy)
		for (int32 dx = -R; dx <= R && Budget > 0; ++dx)
		{
			if (FMath::Max(FMath::Abs(dx), FMath::Abs(dy)) != R || dx * dx + dy * dy > RadiusCells * RadiusCells) { continue; }
			const FIntPoint C = Mid + FIntPoint(dx, dy);
			if (Cells.Contains(C)) { continue; }
			if (BuildCell(C, Feet.Z + 900.f)) { --Budget; }
		}
	}
	// il suolo cambia (esplosioni, scavi, costruzioni): ogni fotogramma ricontrolla due celle
	if (CheckOrder.Num() == 0) { Cells.GetKeys(CheckOrder); CheckCursor = 0; }
	for (int32 n = 0; n < 2 && CheckOrder.Num() > 0; ++n)
	{
		const FIntPoint Key = CheckOrder.Pop(EAllowShrinking::No);
		FCell* Cell = Cells.Find(Key);
		if (!Cell) { continue; }
		for (FSpot& S : Cell->Spots)
		{
			if (S.End <= S.Begin) { continue; }
			if (!W->IsSolid(S.Voxel) || W->IsSolid(S.Voxel + FIntVector(0, 0, 1)))
			{
				for (int32 k = S.Begin; k < S.End; ++k) { ISM->UpdateInstanceTransform(Cell->Slots[k], Hidden, true, false, true); }
				S.End = S.Begin;
				bDirty = true;
			}
		}
	}
	if (bDirty)
	{
		bDirty = false;
		ISM->MarkRenderStateDirty();
	}
}
