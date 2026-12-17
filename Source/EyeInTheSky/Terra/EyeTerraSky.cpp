#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Space/EyeTerraSpace.h"   // SPAZIO
#include "Terra/EyeTerraGen.h"     // i pianeti

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float EyeDistance = 2400000.f;   // 24 km: oltre le nuvole e i colossi
	constexpr float EyeRadius = 470000.f;      // ~22 gradi di cielo
	constexpr float NightStart = 0.72f;
	constexpr float MoonDistance = 2000000.f;  // 20 km: davanti all'Occhio, dietro a tutto il resto

	struct FSkyKey
	{
		float T;
		FEyeSkyLook L;
	};

	FEyeSkyLook Make(const TCHAR* Name, FLinearColor Ray, FLinearColor Tint, FLinearColor Sun, float SunI, FLinearColor Fog, float Sky, float Bright)
	{
		FEyeSkyLook L;
		L.Name = Name;
		L.Rayleigh = Ray;
		L.SkyTint = Tint;
		L.SunColor = Sun;
		L.SunIntensity = SunI;
		L.FogTint = Fog;
		L.SkyLight = Sky;
		L.EyeBright = Bright;
		return L;
	}

	const TArray<FSkyKey>& Keys()
	{
		static TArray<FSkyKey> K;
		if (K.Num() == 0)
		{
			K.Add({ 0.00f, Make(TEXT("ALBA"),        FLinearColor(0.55f, 0.18f, 0.12f), FLinearColor(2.4f, 1.4f, 1.2f), FLinearColor(1.f, 0.42f, 0.26f), 4.5f, FLinearColor(1.25f, 0.7f, 0.6f), 1.1f, 0.8f) });
			K.Add({ 0.12f, Make(TEXT("MATTINO"),     FLinearColor(0.42f, 0.32f, 0.12f), FLinearColor(2.4f, 2.0f, 1.3f), FLinearColor(1.f, 0.72f, 0.42f), 6.5f, FLinearColor(1.1f, 0.95f, 0.7f), 1.5f, 1.f) });
			K.Add({ 0.33f, Make(TEXT("MEZZOGIORNO"), FLinearColor(0.16f, 0.46f, 0.30f), FLinearColor(1.7f, 2.4f, 1.6f), FLinearColor(0.92f, 1.f, 0.72f), 8.f, FLinearColor(0.8f, 1.12f, 0.8f), 1.8f, 1.25f) });
			K.Add({ 0.52f, Make(TEXT("POMERIGGIO"),  FLinearColor(0.50f, 0.30f, 0.10f), FLinearColor(2.6f, 1.8f, 1.1f), FLinearColor(1.f, 0.6f, 0.3f), 7.f, FLinearColor(1.15f, 0.9f, 0.65f), 1.6f, 1.1f) });
			K.Add({ 0.64f, Make(TEXT("TRAMONTO"),    FLinearColor(0.42f, 0.12f, 0.50f), FLinearColor(2.4f, 1.2f, 2.4f), FLinearColor(1.f, 0.3f, 0.42f), 4.5f, FLinearColor(1.0f, 0.6f, 1.1f), 1.1f, 0.9f) });
			K.Add({ 0.75f, Make(TEXT("NOTTE"),       FLinearColor(0.05f, 0.06f, 0.22f), FLinearColor(0.6f, 0.5f, 1.2f), FLinearColor(0.7f, 0.2f, 0.35f), 1.3f, FLinearColor(0.35f, 0.32f, 0.6f), 0.55f, 0.3f) });
			K.Add({ 0.90f, Make(TEXT("NOTTE FONDA"), FLinearColor(0.22f, 0.02f, 0.04f), FLinearColor(0.8f, 0.3f, 0.35f), FLinearColor(0.9f, 0.12f, 0.06f), 1.1f, FLinearColor(0.45f, 0.24f, 0.26f), 0.5f, 0.3f) });
			K.Add({ 1.00f, K[0].L });
		}
		return K;
	}

	float Smooth01(float X) { X = FMath::Clamp(X, 0.f, 1.f); return X * X * (3.f - 2.f * X); }
}

FEyeSkyLook FEyeSkyLook::Lerp(const FEyeSkyLook& A, const FEyeSkyLook& B, float T)
{
	FEyeSkyLook L;
	L.Rayleigh = FMath::Lerp(A.Rayleigh, B.Rayleigh, T);
	L.SkyTint = FMath::Lerp(A.SkyTint, B.SkyTint, T);
	L.SunColor = FMath::Lerp(A.SunColor, B.SunColor, T);
	L.SunIntensity = FMath::Lerp(A.SunIntensity, B.SunIntensity, T);
	L.FogTint = FMath::Lerp(A.FogTint, B.FogTint, T);
	L.SkyLight = FMath::Lerp(A.SkyLight, B.SkyLight, T);
	L.EyeBright = FMath::Lerp(A.EyeBright, B.EyeBright, T);
	L.Name = (T < 0.5f) ? A.Name : B.Name;
	return L;
}

AEyeTerraSky::AEyeTerraSky()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeTerraSky* AEyeTerraSky::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeTerraSky> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeTerraSky> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

void AEyeTerraSky::BeginPlay()
{
	Super::BeginPlay();
	EyeBall = NewObject<UStaticMeshComponent>(this);
	EyeBall->SetupAttachment(RootComponent);
	EyeBall->SetAbsolute(true, true, true);
	EyeBall->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
	EyeBall->SetMaterial(0, EyeAssets::Material(TEXT("M_EyeSun")));
	EyeBall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EyeBall->SetCastShadow(false);
	EyeBall->bNeverDistanceCull = true;
	EyeBall->SetVisibleInRayTracing(false);
	EyeBall->SetWorldScale3D(FVector(EyeRadius / 50.f));
	EyeBall->RegisterComponent();
	// le lune: una ferita arrugginita bassa a sud-ovest, una pallida alta a nord, e il Pozzo, un
	// mondo morto enorme che spunta per meta' dall'orizzonte a est
	struct FMoonDef { float Az, El, AngR; FLinearColor Tint; float Seed; };
	const FMoonDef Defs[] = {
		{ 215.f, 9.f, 15.f, FLinearColor(0.95f, 0.45f, 0.22f), 1.f },
		{ 338.f, 21.f, 6.5f, FLinearColor(0.85f, 0.85f, 0.8f), 2.f },
		{ 58.f, -9.f, 27.f, FLinearColor(0.55f, 0.48f, 0.62f), 3.f },
	};
	for (const FMoonDef& D : Defs)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(RootComponent);
		M->SetAbsolute(true, true, true);
		M->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_Moon")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->bNeverDistanceCull = true;
		M->SetVisibleInRayTracing(false);
		M->SetWorldScale3D(FVector(MoonDistance * FMath::Tan(FMath::DegreesToRadians(D.AngR)) / 50.f));
		M->SetCustomPrimitiveDataFloat(4, D.Tint.R);
		M->SetCustomPrimitiveDataFloat(5, D.Tint.G);
		M->SetCustomPrimitiveDataFloat(6, D.Tint.B);
		M->SetCustomPrimitiveDataFloat(7, D.Seed);
		M->SetTranslucentSortPriority(-1);
		M->RegisterComponent();
		Moons.Add(M);
		MoonDirs.Add(FRotator(D.El, D.Az, 0.f).Vector());
	}
	Evaluate();
}

FString AEyeTerraSky::GetClock() const
{
	// l'alba e' alle 6
	const float Hours = FMath::Fmod(6.f + DayTime * 24.f, 24.f);
	const int32 H = FMath::FloorToInt(Hours);
	const int32 M = FMath::FloorToInt((Hours - H) * 60.f);
	return FString::Printf(TEXT("%02d:%02d"), H, M);
}

void AEyeTerraSky::Widen(float Seconds)
{
	WidenTime = FMath::Max(WidenTime, Seconds);
}

void AEyeTerraSky::Evaluate()
{
	// --- Dove sta l'Occhio ---
	// Giorno: da est (azimut 100) a ovest (280), alto fino a 48 gradi.
	// Notte: chiuso, torna verso est passando a nord, piu' basso.
	float Azimuth, Elevation;
	if (DayTime < NightStart)
	{
		const float U = DayTime / NightStart;
		Azimuth = 100.f + U * 180.f;
		Elevation = 5.f + FMath::Sin(U * PI) * 43.f;
	}
	else
	{
		const float U = (DayTime - NightStart) / (1.f - NightStart);
		Azimuth = 280.f + U * 180.f;
		Elevation = 5.f + FMath::Sin(U * PI) * 26.f;
	}
	SunDir = FRotator(Elevation, Azimuth, 0.f).Vector();

	// --- La tavolozza ---
	const TArray<FSkyKey>& K = Keys();
	for (int32 i = 0; i < K.Num() - 1; ++i)
	{
		if (DayTime >= K[i].T && DayTime <= K[i + 1].T)
		{
			const float T = (DayTime - K[i].T) / FMath::Max(0.0001f, K[i + 1].T - K[i].T);
			Look = FEyeSkyLook::Lerp(K[i].L, K[i + 1].L, Smooth01(T));
			break;
		}
	}
	// giorno pieno 0.04..0.66, notte piena 0.76..0.96
	if (DayTime < 0.04f) { Daylight = Smooth01(0.5f + DayTime / 0.08f); }
	else if (DayTime < 0.66f) { Daylight = 1.f; }
	else if (DayTime < 0.76f) { Daylight = 1.f - Smooth01((DayTime - 0.66f) / 0.1f); }
	else if (DayTime < 0.96f) { Daylight = 0.f; }
	else { Daylight = Smooth01((DayTime - 0.96f) / 0.08f); }
}

void AEyeTerraSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	Time += Dt;
	if (!bFrozen)
	{
		const float Before = DayTime;
		DayTime = FMath::Frac(DayTime + Dt / FMath::Max(10.f, DayLength));
		if (DayTime < Before) { ++Day; }
	}
	Evaluate();

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Player = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	FVector Cam = FVector::ZeroVector;
	FVector CamFwd = FVector::ForwardVector;
	if (PC && PC->PlayerCameraManager)
	{
		Cam = PC->PlayerCameraManager->GetCameraLocation();
		CamFwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	}

	// --- La palpebra ---
	const float WantOpen = (WidenTime > 0.f ? 1.22f : 1.f) * Daylight + (1.f - Daylight) * 0.035f;
	WidenTime = FMath::Max(0.f, WidenTime - Dt);
	float BlinkMul = 1.f;
	BlinkTimer -= Dt;
	if (BlinkTimer <= 0.f && Daylight > 0.9f && BlinkT < 0.f)
	{
		BlinkT = 0.f;
		BlinkTimer = FMath::FRandRange(18.f, 55.f);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("eye_blink"), 0.5f, FMath::FRandRange(0.8f, 1.f)); }
	}
	if (BlinkT >= 0.f)
	{
		BlinkT += Dt;
		// chiude in 0.14 s, resta 0.1, riapre in 0.25
		if (BlinkT < 0.14f) { BlinkMul = 1.f - BlinkT / 0.14f; }
		else if (BlinkT < 0.24f) { BlinkMul = 0.f; }
		else if (BlinkT < 0.49f) { BlinkMul = (BlinkT - 0.24f) / 0.25f; }
		else { BlinkT = -1.f; }
	}
	Open = FMath::FInterpTo(Open, WantOpen, Dt, 1.5f) * 1.f;
	const float ShownOpen = Open * BlinkMul;

	// --- Lo sguardo: ti guarda, ogni tanto cerca altrove ---
	const float Facing = FVector::DotProduct(CamFwd, SunDir);
	const bool bStaring = Facing > 0.985f && Daylight > 0.5f;
	Stare = FMath::FInterpTo(Stare, bStaring ? 1.f : 0.f, Dt, bStaring ? 0.8f : 2.5f);
	SaccadeTimer -= Dt;
	if (SaccadeTimer <= 0.f)
	{
		SaccadeTimer = FMath::FRandRange(0.6f, 4.f);
		if (FMath::FRand() < 0.25f && Stare < 0.2f && WidenTime <= 0.f)
		{
			GazeTarget = FRotator(FMath::FRandRange(-20.f, 10.f), FMath::FRandRange(-28.f, 28.f), 0.f); // cerca qualcun altro
			SaccadeTimer = FMath::FRandRange(3.f, 8.f);
		}
		else
		{
			GazeTarget = FRotator(FMath::FRandRange(-3.f, 3.f), FMath::FRandRange(-4.f, 4.f), 0.f);
		}
		DilationTarget = FMath::FRandRange(0.25f, 0.7f);
	}
	if (Stare > 0.3f || WidenTime > 0.f)
	{
		GazeTarget = FRotator::ZeroRotator;
		DilationTarget = WidenTime > 0.f ? 0.95f : 0.05f;
	}
	// le saccadi sono scatti, non scivolate
	Gaze = FMath::RInterpTo(Gaze, GazeTarget, Dt, 9.f);
	Dilation = FMath::FInterpTo(Dilation, DilationTarget, Dt, 1.2f);

	if (Stare > 0.6f)
	{
		WhisperTimer -= Dt;
		if (WhisperTimer <= 0.f)
		{
			WhisperTimer = 4.f;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("eye_whisper"), 0.6f, FMath::FRandRange(0.85f, 1.f)); }
		}
	}

	// --- Il bulbo: segue la camera (niente parallasse, come un sole) ---
	if (EyeBall)
	{
		const FQuat Face = FRotationMatrix::MakeFromXZ(-SunDir, FVector::UpVector).ToQuat();
		EyeBall->SetWorldLocationAndRotation(Cam + SunDir * EyeDistance, Face * Gaze.Quaternion());
		EyeBall->SetCustomPrimitiveDataFloat(0, ShownOpen);
		EyeBall->SetCustomPrimitiveDataFloat(1, Dilation);
		EyeBall->SetCustomPrimitiveDataFloat(2, Look.EyeBright * (1.f + Stare * 0.6f));
		EyeBall->SetCustomPrimitiveDataFloat(3, 1.f - Daylight);
	}
	// le lune seguono la camera; la luce arriva dall'Occhio, di notte splendono di piu'
	for (int32 i = 0; i < Moons.Num(); ++i)
	{
		if (!Moons[i]) { continue; }
		Moons[i]->SetWorldLocation(Cam + MoonDirs[i] * MoonDistance);
		Moons[i]->SetCustomPrimitiveDataFloat(0, SunDir.X);
		Moons[i]->SetCustomPrimitiveDataFloat(1, SunDir.Y);
		Moons[i]->SetCustomPrimitiveDataFloat(2, SunDir.Z);
		Moons[i]->SetCustomPrimitiveDataFloat(3, FMath::Lerp(2.2f, 1.1f, Daylight));
	}
	// gli altri pianeti: un'altra aria (cielo e nebbia del loro colore)
	if (const int32 Pl = EyeTerra::PlanetAtWorld(Cam.X); Pl != 0)
	{
		const FLinearColor A = EyeTerra::Planet(Pl).Atmo;
		Look.Rayleigh = FLinearColor(Look.Rayleigh.R * A.R, Look.Rayleigh.G * A.G, Look.Rayleigh.B * A.B) * 1.4f;
		Look.SkyTint = FMath::Lerp(Look.SkyTint, FLinearColor(Look.SkyTint.R * A.R, Look.SkyTint.G * A.G, Look.SkyTint.B * A.B) * 1.5f, 0.8f);
		Look.FogTint = FMath::Lerp(Look.FogTint, FLinearColor(A.R, A.G, A.B) * (Look.FogTint.R + Look.FogTint.G + Look.FogTint.B) * 0.5f, 0.75f);
	}
	// SPAZIO: salendo con la nave-casa il cielo diventa spazio nero (Space/EyeTerraSpace)
	if (const float SpaceA = AEyeTerraSpace::SpaceAlpha(this); SpaceA > 0.f)
	{
		Look = FEyeSkyLook::Lerp(Look, AEyeTerraSpace::SpaceLook(), SpaceA);
	}
	// la luce del mondo sbatte con la palpebra
	Look.SunIntensity *= FMath::Lerp(0.12f, 1.f, BlinkMul);
	Look.SkyLight *= FMath::Lerp(0.4f, 1.f, BlinkMul);
	// fissarlo fa male
	if (Player && Stare > 0.85f && !Player->IsDead())
	{
		Player->Glare(Dt);
	}
}
