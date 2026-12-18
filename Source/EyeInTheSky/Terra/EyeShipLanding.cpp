// EYE IN THE SKY - L'ATTERRAGGIO VERO (vedi EyeShipLanding.h).
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Pawn.h"

using namespace EyeTerra;

namespace EyeLanding
{
	bool Crushable(uint8 T)
	{
		return T != 0 && T != 255 && Block(T).Hits != 255;
	}

	bool FindPad(const UObject* Ctx, const TArray<FColumn>& Cols, int32& OutPad)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || Cols.Num() == 0) { return false; }
		TArray<int32> Tops;
		Tops.Reserve(Cols.Num());
		int32 Sea = 0;
		for (const FColumn& Col : Cols)
		{
			const FIntPoint C = Col.XY;
			const FColumnSample S = W->GetGen().Sample(C.X, C.Y);
			if (S.Height <= WaterLevel + 1) { ++Sea; }
			const int32 Ground = FMath::Max(S.Height, WaterLevel) - 1;   // l'ultimo voxel del suolo vero
			int32 Top = Ground;
			for (int32 z = Col.Bottom; z >= FMath::Max(1, Ground - 6); --z)
			{
				if (W->IsSolid(FIntVector(C.X, C.Y, z))) { Top = z; break; }
			}
			// alberi, palazzi, massi (piu' di 4 m sopra il suolo) non sono la piazzola: si schiacciano
			Tops.Add(Top > Ground + 8 ? Ground : Top);
		}
		if (Sea * 2 > Cols.Num()) { return false; }
		Tops.Sort();
		OutPad = Tops[Tops.Num() / 2];
		return true;
	}

	int32 CrushSlab(UObject* Ctx, const TArray<FColumn>& Cols, int32 Below, int32 Above, int32 Pad, const FVector& Center, int32 MaxDebris)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return 0; }
		TArray<TPair<FIntVector, uint8>> Gone;
		for (const FColumn& Col : Cols)
		{
			const FIntPoint C = Col.XY;
			for (int32 z = FMath::Max(Col.Bottom - Below, Pad + 1); z <= Col.Bottom + Above; ++z)
			{
				const FIntVector V(C.X, C.Y, z);
				const uint8 T = W->GetVoxel(V);
				if (!Crushable(T)) { continue; }
				Gone.Add({ V, T });
				W->SetVoxel(V, 0);   // passa dalla rete: gli altri vedono lo stesso schianto
			}
		}
		if (Gone.Num() > 0)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
			{
				const int32 N = FMath::Min(MaxDebris, Gone.Num());
				for (int32 i = 0; i < N; ++i)
				{
					const TPair<FIntVector, uint8>& It = Gone[FMath::RandRange(0, Gone.Num() - 1)];
					const FVector P = AEyeVoxelWorld::VoxelCenter(It.Key);
					FVector Out = (P - Center).GetSafeNormal2D();
					if (Out.IsNearlyZero()) { Out = FMath::VRand().GetSafeNormal2D(); }
					FX->Debris(P, BlockColor(It.Value), 1, Out * 1400.f + FVector(0.f, 0.f, 700.f), 700.f, 22.f);
				}
				if (FMath::FRand() < 0.5f)
				{
					const TPair<FIntVector, uint8>& It = Gone[FMath::RandRange(0, Gone.Num() - 1)];
					FX->Smoke(AEyeVoxelWorld::VoxelCenter(It.Key), 3, 220.f, FLinearColor(0.45f, 0.4f, 0.35f), 3.f, 80.f);
				}
			}
		}
		return Gone.Num();
	}

	void Touchdown(UObject* Ctx, const FVector& At, float Size)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			// l'anello di polvere che scappa da sotto la pancia
			for (int32 i = 0; i < 18; ++i)
			{
				const float A = i * (2.f * PI / 18.f);
				const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
				FX->Smoke(At + D * Size * 0.6f, 2, 300.f, FLinearColor(0.5f, 0.45f, 0.4f), 4.f, 40.f);
				FX->Debris(At + D * Size * 0.5f, FLinearColor(0.35f, 0.3f, 0.25f), 1, D * 1800.f + FVector(0.f, 0.f, 500.f), 600.f, 18.f);
			}
		}
		AEyeSurvivor::Shake(Ctx, At, 1.6f, 9000.f);
		// il nome del pianeta in grande, per chi e' a bordo (o li' vicino)
		if (UWorld* Wd = Ctx ? Ctx->GetWorld() : nullptr)
		{
			if (APlayerController* PC = Wd->GetFirstPlayerController())
			{
				if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn()); Me && FVector::Dist(Me->GetActorLocation(), At) < Size * 3.f + 4000.f) { Me->ShowPlanetTitle(); }
			}
		}
		if (UEyeSfx* S = UEyeSfx::Get(Ctx))
		{
			S->Play(TEXT("metal_break"), At, 1.f, 0.55f, 20000.f);
			S->Play(TEXT("explosion_far"), At, 0.7f, 0.6f, 20000.f);
		}
	}

	void CrushPawns(AActor* Ship, const FVector& Center, float Radius, TFunctionRef<bool(const FVector&)> InBox)
	{
		UWorld* World = Ship ? Ship->GetWorld() : nullptr;
		if (!World) { return; }
		TArray<APawn*> Hit;
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			APawn* P = *It;
			if (!P || P->IsActorBeingDestroyed() || Cast<AEyeSurvivor>(P)) { continue; }   // i giocatori no
			const FVector L = P->GetActorLocation();
			if (FVector::DistSquared2D(L, Center) < Radius * Radius && InBox(L)) { Hit.Add(P); }
		}
		for (APawn* P : Hit)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ship)) { FX->Blood(P->GetActorLocation(), FVector::UpVector, 20, 900.f); }
			P->TakeDamage(5000.f, FDamageEvent(), nullptr, Ship);
		}
	}
}

// ======================================================================
// LA NAVE-CASA (stessa classe di EyeTerraBase.cpp): L, o la chiamata K, la fanno posare
// ======================================================================
bool AEyeTerraBase::CrushLanding(const FIntVector& Off)
{
	// l'impronta: per ogni colonna della nave, la sua pancia
	TMap<FIntPoint, int32> Low;
	int32 Top = INT_MIN;
	for (const TPair<FIntVector, uint8>& C : ShipCells)
	{
		const FIntVector V = C.Key + Off;
		int32& B = Low.FindOrAdd(FIntPoint(V.X, V.Y), INT_MAX);
		B = FMath::Min(B, V.Z);
		Top = FMath::Max(Top, V.Z);
	}
	TArray<EyeLanding::FColumn> Cols;
	Cols.Reserve(Low.Num());
	for (const TPair<FIntPoint, int32>& L : Low) { Cols.Add({ L.Key, L.Value }); }
	const FVector Center = GetShipCenter();
	const float Span = FVector(ShipMax - ShipMin).Size2D() * VoxelSize;
	const FIntPoint At(Off.X, Off.Y);
	auto InBox = [&Low, Top, this](const FVector& P)
	{
		const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
		return Low.Contains(FIntPoint(V.X, V.Y)) && V.Z > LandPadZ - 3 && V.Z <= Top + 2;
	};
	if (LandPadZ == INT_MIN || LandPadAt != At)
	{
		// il primo tocco: si sceglie la piazzola (il suolo vero, non il tetto o l'albero toccato)
		if (!EyeLanding::FindPad(this, Cols, LandPadZ))
		{
			LandPadZ = INT_MIN;
			return false;
		}
		LandPadAt = At;
		EyeLanding::CrushPawns(this, Center, Span, InBox);
	}
	// SCHIACCIA: quello che sta sotto la pancia (e sopra la piazzola) salta via mentre la nave scende
	const int32 Gone = EyeLanding::CrushSlab(this, Cols, 3, 1, LandPadZ, Center, 30);
	if (Gone > 0)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now - LastCrushSfx > 0.35f)
		{
			LastCrushSfx = Now;
			AEyeSurvivor::Shake(this, Center, 0.5f, 9000.f);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), Center - FVector(0.f, 0.f, 600.f), 0.9f, FMath::FRandRange(0.5f, 0.75f), 20000.f); }
		}
		return true;
	}
	// toccato il suolo vero: si posa, con il botto e la polvere
	EyeLanding::CrushPawns(this, Center, Span, InBox);
	EyeLanding::Touchdown(this, FVector(Center.X, Center.Y, (LandPadZ + 1) * VoxelSize), Span * 0.6f);
	LandPadZ = INT_MIN;
	return false;
}
