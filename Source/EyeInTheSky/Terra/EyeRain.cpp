#include "Terra/EyeRain.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Space/EyeTerraSpace.h"

#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	constexpr float BoxR = 1500.f;      // le gocce stanno entro 15 m dalla camera: piu' in la' fa la nebbia
	constexpr float BoxUp = 1100.f;
	constexpr float BoxDown = 900.f;
	constexpr float FallSpeed = 1900.f;
	constexpr float ColCell = 13000.f;  // un incendio possibile ogni 130 m

	uint32 Mix(int32 X, int32 Y) { return HashCombineFast(GetTypeHash(X * 73856093), GetTypeHash(Y * 19349663 + 7)); }
	float Frac01(uint32 H) { return (H & 0xFFFFFF) / 16777216.f; }
}

AEyeRain::AEyeRain()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	auto Make = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		C->SetVisibleInRayTracing(false);   // (Claude di Manu) fuori dai raggi della luce
		C->SetupAttachment(RootComponent);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->NumCustomDataFloats = 4;
		C->bUseDefaultCollision = false;
		C->SetCanEverAffectNavigation(false);
		return C;
	};
	RainISM = Make(TEXT("Rain"));
	SmokeISM = Make(TEXT("SmokeCols"));
}

AEyeRain* AEyeRain::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	static TWeakObjectPtr<AEyeRain> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World) { return Cached.Get(); }
	for (TActorIterator<AEyeRain> It(World); It; ++It) { Cached = *It; return *It; }
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeRain* R = World->SpawnActor<AEyeRain>(FVector::ZeroVector, FRotator::ZeroRotator, P);
	Cached = R;
	return R;
}

void AEyeRain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const int32 Pl = PlanetAtWorld(Cam.X);
	const float Alt = AEyeTerraSpace::AltitudeOf(this, Cam);
	const bool bAir = InSystem(Pl) && !IsMoon(Pl) && AEyeTerraSpace::SpaceAlpha(this) < 0.2f;
	const float Want = bAir && Alt < 60000.f ? EyeClimate::Rain(this, Pl) : 0.f;
	Rain = FMath::FInterpTo(Rain, Want, Dt, 0.8f);
	UpdateRain(Dt, Cam, Rain);
	UpdateSmoke(Dt, Cam, bAir ? Alt : 1e9f);
	UpdateStorm(Dt, Cam, Pl, bAir && Alt < 60000.f);
}

void AEyeRain::UpdateRain(float Dt, const FVector& Cam, float Rate)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// il suono: forte all'aperto, ovattato sotto un tetto
	if (!RainLoop && Rate > 0.02f)
	{
		if (UEyeSfx* S = UEyeSfx::Get(this)) { RainLoop = S->Loop(TEXT("amb_rain"), 0.01f); }
	}
	const bool bRoof = W->GroundZ(Cam) > Cam.Z + 60.f;
	Indoor = FMath::FInterpTo(Indoor, bRoof ? 1.f : 0.f, Dt, 3.f);
	if (RainLoop)
	{
		const float Deep = FMath::Clamp((W->GroundZ(Cam) - Cam.Z - 600.f) / 1500.f, 0.f, 1.f);
		RainLoop->SetVolumeMultiplier(FMath::Max(0.001f, Rate * FMath::Lerp(0.55f, 0.2f, Indoor) * (1.f - 0.85f * Deep)));
		RainLoop->SetPitchMultiplier(FMath::Lerp(1.f, 0.86f, Indoor));
		// (Claude di Simo) sotto un tetto la pioggia perde gli acuti: si sente battere, non scrosciare
		RainLoop->SetLowPassFilterEnabled(Indoor > 0.05f);
		if (Indoor > 0.05f) { RainLoop->SetLowPassFilterFrequency(FMath::Lerp(9000.f, 900.f, Indoor)); }
	}
	const int32 Live = FMath::RoundToInt(MaxDrops * FMath::Clamp(Rate, 0.f, 1.f));
	if (Live == 0)
	{
		if (!bRainHidden) { RainISM->SetVisibility(false); bRainHidden = true; }
		return;
	}
	if (Drops.Num() == 0)
	{
		RainISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		RainISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraSmoke")));
		Drops.SetNum(MaxDrops);
		Xf.Init(FTransform(FQuat::Identity, Cam, FVector::ZeroVector), MaxDrops);
		RainISM->AddInstances(Xf, false, false, false);
		for (int32 i = 0; i < MaxDrops; ++i)
		{
			const float Data[4] = { 0.62f, 0.68f, 0.75f, FMath::FRandRange(0.16f, 0.34f) };
			RainISM->SetCustomData(i, MakeArrayView(Data, 4), false);
			Drops[i].Wait = FMath::FRandRange(0.f, 1.f);
			Drops[i].Len = FMath::FRandRange(38.f, 95.f);
		}
		RainISM->MarkRenderStateDirty();
	}
	if (bRainHidden) { RainISM->SetVisibility(true); bRainHidden = false; }
	const int32 Pl = PlanetAtWorld(Cam.X);
	const float Storm = EyeClimate::Storm(this, Pl);
	const FVector Vel(220.f + 520.f * Storm, 90.f + 160.f * Storm, -FallSpeed);
	const FQuat Tilt = Vel.ToOrientationQuat();
	const float Water = WaterLevel * VoxelSize;
	const FVector Nowhere(Cam.X, Cam.Y, Cam.Z - 50000.f);
	for (int32 i = 0; i < MaxDrops; ++i)
	{
		FDrop& D = Drops[i];
		FTransform& X = Xf[i];
		if (D.Splash >= 0.f)
		{
			// lo schizzo: una crepa d'acqua che si allarga e sparisce
			D.Splash += Dt;
			const float K = D.Splash / 0.16f;
			if (K < 1.f) { const float S = FMath::Lerp(0.026f,0.16f,FMath::Sqrt(K)); X = FTransform(FQuat::Identity,D.P+FVector(0,0,0.6f+7.f*K*(1.f-K)),FVector(S,S,0.018f*(1.f-K))); continue; }
			D.Splash = -1.f;
			D.Wait = 0.f;
		}
		if (D.Wait >= 0.f)
		{
			D.Wait -= Dt;
			X = FTransform(FQuat::Identity, Nowhere, FVector::ZeroVector);
			if (D.Wait >= 0.f || i >= Live) { if (i >= Live) { D.Wait = FMath::FRandRange(0.f, 0.5f); } continue; }
			// rinasce in alto; piu' fitte vicino alla camera
			const float A = FMath::FRandRange(0.f, 2.f * PI), R = BoxR * FMath::Pow(FMath::FRand(), 0.75f);
			const FVector Land(Cam.X + FMath::Cos(A) * R, Cam.Y + FMath::Sin(A) * R, 0.f);
			D.Floor = FMath::Max(W->GroundZ(Land), Water);
			const float Top = Cam.Z + BoxUp * FMath::FRandRange(0.6f, 1.f);
			if (D.Floor > Top) { D.Wait = FMath::FRandRange(0.1f, 0.4f); continue; }   // qui sopra c'e' un tetto
			const float Fly = (Top - D.Floor) / FallSpeed;
			D.P = FVector(Land.X - Vel.X * Fly, Land.Y - Vel.Y * Fly, Top);
		}
		D.P += Vel * Dt;
		if (D.P.Z - D.Len * 0.5f <= D.Floor)
		{
			const bool bNear = FVector::DistSquared(D.P, Cam) < FMath::Square(1100.f);
			D.P.Z = D.Floor;
			if (bNear) { D.Splash = 0.f; } else { D.Wait = 0.f; }
			continue;
		}
		if (D.P.Z < Cam.Z - BoxDown) { D.Wait = 0.f; continue; }
		// righe sottili; proprio davanti agli occhi niente (sembrerebbero sbarre)
		const float DD = FVector::Dist2D(D.P, Cam);
		const float Th = DD < 90.f ? 0.f : 0.006f + 0.010f * FMath::Min(1.f, DD / 1200.f);
		X = FTransform(Tilt, D.P, FVector(D.Len / 100.f, Th, Th));
	}
	RainISM->BatchUpdateInstancesTransforms(0, Xf, true, false, true);
}

void AEyeRain::Chimney(const FVector& Mouth, float Wide)
{
	FChimney* Slot = nullptr;
	for (FChimney& C : Chims) { if (FVector::DistSquared(C.Mouth, Mouth) < 2500.f) { Slot = &C; break; } }
	if (!Slot) { for (FChimney& C : Chims) { if (C.Until < Time) { Slot = &C; Slot->Born = Time; break; } } }
	if (!Slot) { if (Chims.Num() >= MaxChims) { return; } Slot = &Chims.AddDefaulted_GetRef(); Slot->Born = Time; }
	Slot->Mouth = Mouth;
	Slot->Wide = Wide;
	Slot->Until = Time + 2.f;
}

void AEyeRain::UpdateSmoke(float Dt, const FVector& Cam, float Alt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	if (SmokeXf.Num() == 0)
	{
		SmokeISM->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		SmokeISM->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraSmoke")));
		SmokeXf.Init(FTransform(FQuat::Identity, Cam - FVector(0, 0, 50000.f), FVector::ZeroVector), MaxCols * Puffs + MaxChims * ChimPuffs);
		SmokeISM->AddInstances(SmokeXf, false, false, false);
	}
	ColTimer -= Dt;
	if (ColTimer <= 0.f)
	{
		// gli incendi attorno: punti fissi, scelti dal posto (uguali per tutti)
		ColTimer = 1.5f;
		Cols.Reset();
		if (Alt < 120000.f)
		{
			const int32 CX = FMath::FloorToInt(Cam.X / ColCell), CY = FMath::FloorToInt(Cam.Y / ColCell);
			for (int32 y = CY - 3; y <= CY + 3; ++y)
			for (int32 x = CX - 3; x <= CX + 3; ++x)
			{
				const uint32 H = Mix(x, y);
				if (Frac01(H) > 0.3f) { continue; }
				const FVector At((x + 0.15f + 0.7f * Frac01(H * 2654435761u)) * ColCell, (y + 0.15f + 0.7f * Frac01(H * 40503u + 17u)) * ColCell, 0.f);
				const FColumnSample S = W->GetGen().Sample(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize));
				if (S.Urban < 0.5f || S.Height <= WaterLevel + 1) { continue; }
				Cols.Add({ FVector(At.X, At.Y, W->IsGeneratedAt(At) ? W->GroundZ(At) : S.Height * VoxelSize), Frac01(H * 7919u) });
			}
			Cols.Sort([&Cam](const FColumn& A, const FColumn& B) { return FVector::DistSquared2D(A.Base, Cam) < FVector::DistSquared2D(B.Base, Cam); });
			if (Cols.Num() > MaxCols) { Cols.SetNum(MaxCols); }
		}
		SmokeISM->SetVisibility(Cols.Num() > 0 || Chims.Num() > 0);
	}
	// le ciminiere vicine: stessa stoffa, piu' piccole. Spente, l'ultimo fumo sale e si perde
	for (int32 c = 0; c < MaxChims; ++c)
	{
		const FChimney* C = Chims.IsValidIndex(c) ? &Chims[c] : nullptr;
		const float Speed = 0.11f, Off = C ? FMath::Max(0.f, Time - C->Until) * Speed : 2.f, Up = C ? (Time - C->Born) * Speed : 0.f;
		for (int32 k = 0; k < ChimPuffs; ++k)
		{
			const int32 I = MaxCols * Puffs + c * ChimPuffs + k;
			const float A = FMath::Frac(k / (float)ChimPuffs + Time * Speed);
			if (!C || A < Off || A > Up) { SmokeXf[I].SetScale3D(FVector::ZeroVector); continue; }
			const float Ph = k * 2.4f + c * 5.1f, Mw = C->Wide, Bend = FMath::Pow(A, 1.5f);
			const FVector P = C->Mouth + FVector(Bend * Mw * 9.f + FMath::Sin(Ph + A * 5.f) * Mw * 0.55f * A, Bend * Mw * 3.4f + FMath::Cos(Ph * 1.7f + A * 4.f) * Mw * 0.55f * A, FMath::Pow(A, 1.25f) * Mw * 14.f - Mw * 0.45f);
			const float D = FVector::Dist(P, Cam);
			const float S = Mw * 0.01f * FMath::Lerp(1.7f, 7.f, FMath::Pow(A, 0.85f)) * (0.85f + 0.3f * FMath::Frac(k * 0.618f));
			const float Fade = FMath::Clamp((D - S * 70.f) / 500.f, 0.f, 1.f);
			SmokeXf[I] = FTransform(FQuat::Identity, P, FVector(S) * (Fade > 0.f ? 1.f : 0.f));
			const float Dark = FMath::Lerp(0.15f, 0.27f, A);
			const float Data[4] = { Dark * 1.04f, Dark, Dark * 0.97f, 0.42f * FMath::Min(1.f, A * 14.f) * FMath::Pow(1.f - A, 0.9f) * Fade };
			SmokeISM->SetCustomData(I, MakeArrayView(Data, 4), false);
		}
	}
	for (int32 c = Chims.Num() - 1; c >= 0 && Chims[c].Until + 10.f < Time; --c) { Chims.Pop(EAllowShrinking::No); }
	if (Cols.Num() == 0 && Chims.Num() == 0) { return; }
	for (int32 c = 0; c < MaxCols; ++c)
	{
		for (int32 k = 0; k < Puffs; ++k)
		{
			const int32 I = c * Puffs + k;
			if (c >= Cols.Num()) { SmokeXf[I].SetScale3D(FVector::ZeroVector); continue; }
			const FColumn& C = Cols[c];
			const float A = FMath::Frac(k / (float)Puffs + Time * 0.016f + C.Seed);
			const float Ph = k * 2.4f + C.Seed * 40.f;
			const float Bend = FMath::Pow(A, 1.5f);
			const FVector P = C.Base + FVector(Bend * 5200.f + FMath::Sin(Ph + A * 5.f) * 260.f * (0.3f + A), Bend * 1900.f + FMath::Cos(Ph * 1.7f + A * 4.f) * 260.f * (0.3f + A), 100.f + FMath::Pow(A, 1.3f) * 10800.f);   // in basso gli sbuffi sono piccoli: piu' vicini, se no si contavano uno per uno
			// dentro o vicino a una colonna il fumo si apre: non deve accecare
			const float D = FVector::Dist(P, Cam);
			const float S = FMath::Lerp(5.2f, 25.f, FMath::Pow(A, 0.85f)) * (0.85f + 0.3f * FMath::Frac(k * 0.618f));
			const float Fade = FMath::Clamp((D - S * 70.f) / 1500.f, 0.f, 1.f);
			// (Claude di Manu) cubo dritto e uguale sui tre lati: lo vuole M_TerraSmoke. Girato e schiacciato si vedeva a schegge nere
			SmokeXf[I] = FTransform(FQuat::Identity, P, FVector(S) * (Fade > 0.f ? 1.f : 0.f));
			const float Dark = FMath::Lerp(0.16f, 0.32f, A);   // (sotto 0,15 il materiale non scende) nera nera sembrava ritagliata: salendo si schiarisce
			const float Data[4] = { Dark * 1.05f, Dark, Dark * 0.95f, 0.55f * FMath::Min(1.f, A * 10.f) * FMath::Pow(1.f - A, 0.65f) * Fade };
			SmokeISM->SetCustomData(I, MakeArrayView(Data, 4), false);
		}
	}
	SmokeISM->BatchUpdateInstancesTransforms(0, SmokeXf, true, false, true);
	// il fuoco alla base (solo le piu' vicine)
	EmberTimer -= Dt;
	if (EmberTimer <= 0.f)
	{
		EmberTimer = 0.07f;
		AEyeTerraFX* FX = AEyeTerraFX::Get(this);
		for (int32 c = 0; FX && c < FMath::Min(2, Cols.Num()); ++c)
		{
			if (FVector::DistSquared(Cols[c].Base, Cam) > FMath::Square(14000.f)) { continue; }
			FEyeParticle P;
			P.Pos = Cols[c].Base + FVector(FMath::FRandRange(-130.f, 130.f), FMath::FRandRange(-130.f, 130.f), 10.f);
			P.Vel = FVector(FMath::FRandRange(0.f, 90.f), FMath::FRandRange(-20.f, 60.f), FMath::FRandRange(160.f, 380.f));
			P.Size = FVector(FMath::FRandRange(16.f, 46.f));
			P.Rot = FMath::VRand().ToOrientationQuat();
			P.Life = FMath::FRandRange(0.5f, 1.3f);
			P.Gravity = -60.f;
			P.Color = FLinearColor(1.f, FMath::FRandRange(0.16f, 0.38f), 0.04f);
			P.Emissive = 5.f;
			P.Flags = EyeFX::Shrink | EyeFX::Fade;
			FX->Spawn(P, true);
		}
	}
}

void AEyeRain::UpdateStorm(float Dt, const FVector& Cam, int32 Planet, bool bAir)
{
	FlashT += Dt;
	// due colpi di luce ravvicinati
	Flash = FlashT < 0.6f ? FMath::Max(FMath::Exp(-FlashT * 16.f), FlashT > 0.16f ? 0.7f * FMath::Exp(-(FlashT - 0.16f) * 9.f) : 0.f) : 0.f;
	if (!bAir || !EyeClimate::Lightning(Planet) || EyeClimate::Storm(this, Planet) < 0.5f) { return; }
	NextFlash -= Dt;
	if (NextFlash <= 0.f)
	{
		NextFlash = FMath::FRandRange(6.f, 19.f);
		FlashT = 0.f;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayDelayed(TEXT("thunder"), Cam, FMath::FRandRange(0.4f, 2.8f), FMath::FRandRange(0.5f, 0.9f), FMath::FRandRange(0.8f, 1.1f), true); }
	}
}
