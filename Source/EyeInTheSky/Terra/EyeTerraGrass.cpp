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
	for (const TCHAR* Name : { TEXT("Grass"), TEXT("Leaves"), TEXT("Stones") })
	{
		UInstancedStaticMeshComponent* I = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		I->SetVisibleInRayTracing(false);   // (Claude di Manu) fuori dai raggi della luce
		I->SetupAttachment(RootComponent);
		I->SetMobility(EComponentMobility::Movable);
		I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetCastShadow(false);
		I->bAffectDistanceFieldLighting = false;
		I->NumCustomDataFloats = 4;
		I->bUseDefaultCollision = false;
		I->SetCanEverAffectNavigation(false);
		ISM.Add(I);
	}
}

void AEyeTerraGrass::Init()
{
	bInit = true;
	for (int32 k = 0; k < 3; ++k)
	{
		UInstancedStaticMeshComponent* I = ISM[k];
		I->SetStaticMesh(EyeAssets::Ground(k));
		I->SetMaterial(0, EyeAssets::Material(k == 2 ? TEXT("M_TerraParticle") : TEXT("M_Erba")));
		I->SetCullDistances(0, (int32)(CellSize * (RadiusCells + 0.5f)));
		TArray<FTransform> Xf;
		Xf.Init(Hidden, Capacity[k]);
		I->AddInstances(Xf, false, true, false);
		const float Zero[4] = { 0, 0, 0, 0 };
		for (int32 i = 0; i < Capacity[k]; ++i) { I->SetCustomData(i, MakeArrayView(Zero, 4), false); }
		Free[k].Reserve(Capacity[k]);
		for (int32 i = Capacity[k] - 1; i >= 0; --i) { Free[k].Add(i); }
		I->MarkRenderStateDirty();
	}
}

void AEyeTerraGrass::Hide(int32 Slot) { ISM[Slot & 3]->UpdateInstanceTransform(Slot >> 2, Hidden, true, false, true); }

int32 AEyeTerraGrass::Alloc(int32 Kind, const FTransform& Xf, const FLinearColor& Color, float Glow)
{
	if (Free[Kind].Num() == 0) { return INDEX_NONE; }
	const int32 I = Free[Kind].Pop(EAllowShrinking::No);
	ISM[Kind]->UpdateInstanceTransform(I, Xf, true, false, true);
	const float D[4] = { Color.R, Color.G, Color.B, Glow };
	ISM[Kind]->SetCustomData(I, MakeArrayView(D, 4), false);
	++Used;
	bDirty = true;
	return I << 2 | Kind;
}

void AEyeTerraGrass::FreeCell(FCell& Cell)
{
	for (const int32 I : Cell.Slots)
	{
		Hide(I);
		Free[I & 3].Add(I >> 2);
		--Used;
	}
	Cell.Slots.Reset();
	Cell.Spots.Reset();
	bDirty = true;
}

// IL FONDALE: praterie di posidonia, nastri di kelp che salgono verso la luce, anemoni che brillano, ventagli di corallo, sassi.
// A macchie larghe (rumore in coordinate mondo): una prateria, una radura di sabbia, un bosco di kelp.
void AEyeTerraGrass::SeaSpot(FCell& Cell, const FVector& Base, uint8 T, FRandomStream& Rn)
{
	switch (T) { case Sand: case Pebbles: case DarkRock: case Rock: case Ash: case Dirt: case Coral: case Moss: case Rubble: break; default: return; }
	const int32 Planet = PlanetAtWorld(Base.X);
	if (Planet == 6) { return; }   // Brace: li' sotto c'e' la lava
	const float Deep = WaterLevel * VoxelSize - Base.Z;   // quanta acqua c'e' sopra
	if (Deep < 60.f) { return; }
	auto Add = [&](int32 Kind, const FTransform& Xf, const FLinearColor& Col, float Glow)
	{
		const int32 I = Alloc(Kind, Xf, Col, Glow);
		if (I != INDEX_NONE) { Cell.Slots.Add(I); }
	};
	auto Tint = [&Rn](const FLinearColor& B) { const float K = Rn.FRandRange(0.7f, 1.35f); return FLinearColor(B.R * K, B.G * K * Rn.FRandRange(0.92f, 1.08f), B.B * K, 1.f); };
	// i colori della vita sott'acqua, un paio per pianeta
	static const FLinearColor Lights[4] = { FLinearColor(0.1f, 0.75f, 0.62f), FLinearColor(0.62f, 0.2f, 0.75f), FLinearColor(0.95f, 0.36f, 0.14f), FLinearColor(0.2f, 0.45f, 0.95f) };
	const FLinearColor Leaf = (Planet % 3 == 0) ? FLinearColor(0.045f, 0.13f, 0.055f) : (Planet % 3 == 1) ? FLinearColor(0.10f, 0.095f, 0.035f) : FLinearColor(0.03f, 0.10f, 0.09f);
	const float Meadow = FMath::PerlinNoise2D(FVector2D(Base.X, Base.Y) * 0.0011) + 0.1f, Forest = FMath::PerlinNoise2D(FVector2D(Base.X + 9100.f, Base.Y - 4300.f) * 0.0008);
	const float R = Rn.FRand();
	if (Forest > 0.12f && Deep > 260.f && R < 0.13f)
	{
		// il kelp: sette nastri lunghi e stretti dalla stessa radice, piegati dalla corrente, mai fuori dall'acqua
		const float H = FMath::Min(Deep - 60.f, Rn.FRandRange(260.f, 620.f)), Yaw = Rn.FRandRange(0.f, 360.f);
		for (int32 k = 0; k < 7; ++k)
		{
			const float L = H * Rn.FRandRange(0.4f, 1.f);
			Add(1, FTransform(FRotator(Rn.FRandRange(-7.f, 7.f), Yaw + k * 51.4f + Rn.FRandRange(-25.f, 25.f), Rn.FRandRange(-7.f, 7.f)), Base + FVector(Rn.FRandRange(-24.f, 24.f), Rn.FRandRange(-24.f, 24.f), -6.f), FVector(L * Rn.FRandRange(0.008f, 0.022f), Rn.FRandRange(0.26f, 0.46f), L / 82.f)), Tint(Leaf * 1.7f), 0.02f);
		}
		return;
	}
	if (Meadow > 0.02f && R < FMath::Clamp(0.25f + Meadow * 1.9f, 0.f, 0.9f))
	{
		const float H = FMath::Min(Deep - 25.f, Rn.FRandRange(38.f, 95.f) * (1.f + Meadow)), Wd = Rn.FRandRange(1.1f, 1.8f);
		Add(0, FTransform(FRotator(Rn.FRandRange(-8.f, 8.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-8.f, 8.f)), Base - FVector(0, 0, 4.f), FVector(Wd, Wd, H / 84.f)), Tint(Leaf), 0.f);
		return;
	}
	if (R > 0.958f)
	{
		// un anemone: una corona di tentacoli con la punta che brilla
		const FLinearColor C = Lights[(Planet + (Rn.FRand() < 0.3f ? 1 : 0)) & 3];
		const float Z = Rn.FRandRange(22.f, 58.f);
		for (int32 k = 0; k < 9; ++k)
		{
			const FRotator Out(-Rn.FRandRange(18.f, 52.f), k * 40.f + Rn.FRandRange(-12.f, 12.f), 0.f);
			Add(1, FTransform(Out, Base - FVector(0, 0, 2.f), FVector(0.12f, 0.11f, Z / 82.f)), C * 0.55f, 0.3f);
			Add(2, FTransform(Out, Base + Out.RotateVector(FVector(0.f, 0.f, Z * 0.95f)), FVector(Z * 0.0014f)), C, 1.4f);
		}
		return;
	}
	if (R > 0.93f)
	{
		// un ventaglio di corallo: foglie larghe tutte sullo stesso piano
		const FLinearColor C = Rn.FRand() < 0.6f ? FLinearColor(0.42f, 0.07f, 0.05f) : FLinearColor(0.45f, 0.25f, 0.10f);
		const float Yaw = Rn.FRandRange(0.f, 360.f), H = FMath::Min(Deep - 25.f, Rn.FRandRange(35.f, 95.f));
		for (int32 k = 0; k < 7; ++k) { Add(1, FTransform(FQuat(FRotator(0.f, Yaw, 0.f)) * FQuat(FRotator(0.f, 0.f, (k - 3) * 17.f + Rn.FRandRange(-4.f, 4.f))), Base - FVector(0, 0, 3.f), FVector(0.25f, 0.42f, H * (1.f - FMath::Abs(k - 3) * 0.11f) / 82.f)), Tint(C), 0.01f); }
		return;
	}
	if (R > 0.78f)
	{
		const float Sz = Rn.FRandRange(7.f, 34.f);
		const FVector Sc(Sz / 100.f, Sz * Rn.FRandRange(0.6f, 1.f) / 100.f, Sz * Rn.FRandRange(0.35f, 0.7f) / 100.f);
		Add(2, FTransform(FRotator(Rn.FRandRange(-20.f, 20.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-20.f, 20.f)), Base + FVector(0, 0, Sc.Z * 20.f), Sc), Tint(FLinearColor(0.11f, 0.12f, 0.11f)), 0.f);
	}
}

bool AEyeTerraGrass::BuildCell(const FIntPoint& C, float FromZ)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Origin(C.X * CellSize, C.Y * CellSize, 0.f);
	if (!W || !W->IsGeneratedAt(Origin + FVector(CellSize * 0.5f, CellSize * 0.5f, 0.f))) { return false; }
	FCell& Cell = Cells.Add(C);
	FRandomStream Rn(HashCombine(GetTypeHash(C.X * 7919), GetTypeHash(C.Y * 104729)));
	constexpr int32 Grid = 8;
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
		if (HN.Z < 0.7f) { continue; }
		const uint8 T = W->GetVoxel(V) & 0x7F;
		if (HP.Z < (WaterLevel + 0.5f) * VoxelSize)
		{
			FSpot S;
			S.Voxel = V;
			S.Begin = Cell.Slots.Num();
			SeaSpot(Cell, FVector(X, Y, HP.Z), T, Rn);
			S.End = Cell.Slots.Num();
			if (S.End > S.Begin) { Cell.Spots.Add(S); }
			continue;
		}
		FLinearColor Blade, Petal(1.f, 1.f, 1.f), Heart(0.9f, 0.7f, 0.1f), Stone;
		float PTuft = 0.f, PFlower = 0.f, PPebble = 0.f, HMin = 22.f, HMax = 58.f, PetalGlow = 0.f;
		switch (T)
		{
		case Moss: Blade = FLinearColor(0.09f, 0.2f, 0.04f); PTuft = 0.85f; PFlower = 0.07f; Petal = FLinearColor(0.35f, 0.4f, 1.f); Heart = FLinearColor(0.9f, 0.9f, 0.6f); PetalGlow = 0.4f; break;
		case AshGrass: Blade = FLinearColor(0.21f, 0.22f, 0.11f); PTuft = 0.7f; PFlower = 0.1f; break;
		case RedGrass: Blade = FLinearColor(0.27f, 0.105f, 0.06f); PTuft = 0.8f; PFlower = 0.04f; Petal = FLinearColor(0.85f, 0.8f, 0.7f); Heart = FLinearColor(0.15f, 0.02f, 0.02f); break;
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
		auto Add = [&](int32 Kind, const FTransform& Xf, const FLinearColor& Col, float Glow)
		{
			const int32 I = Alloc(Kind, Xf, Col, Glow);
			if (I != INDEX_NONE) { Cell.Slots.Add(I); }
		};
		const FVector Base(X, Y, HP.Z);
		const float Pick = Rn.FRand();
		if (Pick < PFlower)
		{
			// un fiore: lo stelo, sette petali aperti, il cuore
			const float H = Rn.FRandRange(22.f, 40.f);
			const FRotator Lean(Rn.FRandRange(-8.f, 8.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-8.f, 8.f));
			Add(1, FTransform(Lean, Base, FVector(0.03f, 0.03f, H / 82.f)), Var(FLinearColor(0.08f, 0.16f, 0.04f), 0.9f, 1.2f), 0.f);
			const FVector Head = Base + Lean.RotateVector(FVector(0.3f, 0, H));
			const float PS = Rn.FRandRange(0.8f, 1.25f);
			for (int32 k = 0; k < 7; ++k)
			{
				const FRotator R(-68.f + Rn.FRandRange(-7.f, 7.f), Lean.Yaw + k * 51.4f, 0.f);
				Add(1, FTransform(R, Head, FVector(0.07f, 0.075f, 0.065f) * PS), Var(Petal, 0.85f, 1.1f), PetalGlow);
			}
			Add(2, FTransform(Lean, Head + FVector(0, 0, 0.6f), FVector(0.03f * PS, 0.03f * PS, 0.02f)), Heart, PetalGlow * 0.5f);
		}
		else if (Pick < PFlower + PTuft)
		{
			// un ciuffo: undici fili piegati in fuori
			const float H = Rn.FRandRange(HMin, HMax), Wd = Rn.FRandRange(0.75f, 1.35f) * (0.6f + H / 120.f);
			Add(0, FTransform(FRotator(Rn.FRandRange(-7.f, 7.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-7.f, 7.f)), Base - FVector(0, 0, 3.f), FVector(Wd, Wd, H / 84.f)), Var(Blade, 1.05f, 1.6f), 0.f);
		}
		else if (Rn.FRand() < PPebble)
		{
			// un sasso, mezzo affondato
			const float Sz = Rn.FRandRange(5.f, 16.f);
			const FRotator R(Rn.FRandRange(-25.f, 25.f), Rn.FRandRange(0.f, 360.f), Rn.FRandRange(-25.f, 25.f));
			const FVector Sc(Sz / 100.f, Sz * Rn.FRandRange(0.6f, 1.f) / 100.f, Sz * Rn.FRandRange(0.35f, 0.65f) / 100.f);
			Add(2, FTransform(R, Base + FVector(0, 0, Sc.Z * 25.f), Sc), Var(Stone, 0.7f, 1.4f), 0.f);
			if (Rn.FRand() < 0.3f)
			{
				const float S2 = Sz * 0.5f;
				Add(2, FTransform(FRotator(0.f, Rn.FRandRange(0.f, 360.f), 0.f), Base + FVector(Rn.FRandRange(-14.f, 14.f), Rn.FRandRange(-14.f, 14.f), S2 * 0.15f), FVector(S2, S2 * 0.8f, S2 * 0.5f) / 100.f), Var(Stone, 0.7f, 1.3f), 0.f);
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
				for (int32 k = S.Begin; k < S.End; ++k) { Hide(Cell->Slots[k]); }
				S.End = S.Begin;
				bDirty = true;
			}
		}
	}
	if (bDirty)
	{
		bDirty = false;
		for (UInstancedStaticMeshComponent* I : ISM) { I->MarkRenderStateDirty(); }
	}
}
