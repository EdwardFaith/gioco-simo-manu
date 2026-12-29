#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Space/EyeTerraSpace.h"   // SPAZIO
#include "Terra/EyeTerraGen.h"     // i pianeti

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/EyeMesh.h"
#include "Terra/EyePlanetSky.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float EyeDistance = 2400000.f;   // 24 km: oltre le nuvole e i colossi
	constexpr float EyeRadius = 470000.f;      // ~22 gradi di cielo
	constexpr float CoronaSize = 4.5f;         // quanto arriva lontano la corona (in raggi dell'Occhio)
	constexpr float NightStart = 0.72f;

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
			K.Add({ 0.12f, Make(TEXT("MATTINO"),     FLinearColor(0.17f, 0.36f, 0.66f), FLinearColor(1.7f, 2.0f, 2.5f), FLinearColor(1.f, 0.83f, 0.60f), 7.5f, FLinearColor(0.80f, 0.96f, 1.16f), 1.5f, 1.f) });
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
	EyeBall = NewObject<UEyeMesh>(this);
	EyeBall->SetupAttachment(RootComponent);
	EyeBall->SetAbsolute(true, true, true);
	{
		constexpr int32 Lon = 160, Lat = 80;
		TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV;
		for (int32 y = 0; y <= Lat; ++y)
		{
			for (int32 x = 0; x <= Lon; ++x)
			{
				const float La = HALF_PI - PI * y / Lat, Lo = 2.f * PI * x / Lon;
				const FVector D(FMath::Cos(La) * FMath::Cos(Lo), FMath::Cos(La) * FMath::Sin(Lo), FMath::Sin(La));
				V.Add(D * 50.f); N.Add(D); UV.Add(FVector2D((float)x / Lon, (float)y / Lat));
				if (x < Lon && y < Lat) { const int32 A = y * (Lon + 1) + x, C = A + Lon + 1; T.Append({ A, A + 1, C, A + 1, C + 1, C }); }   // (Claude di Manu) girati in fuori: erano al rovescio, si vedeva l'interno della meta' di dietro (niente iride, e da terra un disco grigio)
			}
		}
		EyeBall->CreateMeshSection(0, V, T, N, UV, TArray<FColor>(), false);
	}
	EyeMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_OcchioSole")), this);
	EyeBall->SetMaterial(0, EyeMat);
	EyeBall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EyeBall->SetCastShadow(false);
	EyeBall->bNeverDistanceCull = true;
	EyeBall->SetVisibleInRayTracing(false);
	EyeBall->SetWorldScale3D(FVector(EyeRadius / 50.f));
	EyeBall->RegisterComponent();
	EyeCorona = NewObject<UStaticMeshComponent>(this);
	EyeCorona->SetupAttachment(RootComponent);
	EyeCorona->SetAbsolute(true, true, true);
	EyeCorona->SetStaticMesh(EyeAssets::Shape(TEXT("Plane")));
	CoronaMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_OcchioCorona")), this);
	CoronaMat->SetScalarParameterValue(TEXT("Estensione"), CoronaSize);
	EyeCorona->SetMaterial(0, CoronaMat);
	EyeCorona->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EyeCorona->SetCastShadow(false);
	EyeCorona->bNeverDistanceCull = true;
	EyeCorona->SetVisibleInRayTracing(false);
	EyeCorona->SetTranslucentSortPriority(-5);
	EyeCorona->RegisterComponent();
	// (Claude di Manu) il cielo del pianeta: una sfera attorno alla telecamera, oltre l'Occhio (M_CieloPianeta)
	Dome = NewObject<UStaticMeshComponent>(this);
	Dome->SetupAttachment(RootComponent);
	Dome->SetAbsolute(true, true, true);
	Dome->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
	DomeMat = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_CieloPianeta")), this);
	Dome->SetMaterial(0, DomeMat);
	Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dome->SetCastShadow(false);
	Dome->bNeverDistanceCull = true;
	Dome->SetVisibleInRayTracing(false);
	Dome->SetTranslucentSortPriority(-10);
	Dome->SetWorldScale3D(FVector(3200000.f / 50.f));
	Dome->RegisterComponent();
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
	// (Claude di Manu) -EyeOra=0.86: ogni prova parte a quell'ora e ci resta (0.13 mattina, 0.33 mezzogiorno, 0.64 tramonto, 0.86 notte)
	static const float TestHour = [] { float V = -1.f; FParse::Value(FCommandLine::Get(), TEXT("EyeOra="), V); return V; }();
	if (TestHour >= 0.f) { DayTime = FMath::Frac(TestHour); }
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
	bool bStaring = Facing > 0.985f && Daylight > 0.5f;
	if (bStaring)
	{
		// (Claude di Manu) lo si fissa solo se lo si vede: attraverso un soffitto o sottoterra bruciava lo stesso (e nella campagna si moriva sdraiati)
		const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(this);
		bStaring = !Vw || Vw->LineOfSight(Cam, Cam + SunDir * 12000.f);
	}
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
		// SISTEMA: piu' vicino all'Occhio (Brace) e' enorme, lontano (Gelo) e' piccolo (Space/EyeTerraPlanets.cpp)
		const float Rad = EyeRadius * AEyeTerraSpace::EyeScale(this);
		EyeBall->SetWorldScale3D(FVector(Rad / 50.f));
		const float Bright = Look.EyeBright * (1.f + Stare * 0.6f);
		EyeMat->SetScalarParameterValue(TEXT("Apre"), ShownOpen);
		EyeMat->SetScalarParameterValue(TEXT("Pupilla"), Dilation);
		EyeMat->SetScalarParameterValue(TEXT("Luce"), Bright);
		EyeMat->SetScalarParameterValue(TEXT("Notte"), 1.f - Daylight);
		// la corona: un disco dietro il bulbo, piu' debole quando chiude la palpebra e di notte
		EyeCorona->SetWorldLocationAndRotation(Cam + SunDir * EyeDistance, FRotationMatrix::MakeFromZX(-SunDir, FVector::UpVector).ToQuat());
		EyeCorona->SetWorldScale3D(FVector(Rad * CoronaSize * 2.f / 100.f));
		const float Space = AEyeTerraSpace::SkyAlpha(this);
		CoronaMat->SetScalarParameterValue(TEXT("Luce"), Bright * FMath::Lerp(0.3f, 1.f, ShownOpen) * FMath::Lerp(FMath::Lerp(0.35f, 0.8f, Daylight), 1.3f, Space));
	}
	// gli altri pianeti: un'altra aria (cielo e nebbia del loro colore)
	if (const int32 Pl = EyeTerra::PlanetAtWorld(Cam.X); Pl != 0)
	{
		const FLinearColor A = EyeTerra::Planet(Pl).Atmo;
		Look.Rayleigh = FLinearColor(Look.Rayleigh.R * A.R, Look.Rayleigh.G * A.G, Look.Rayleigh.B * A.B) * 1.4f;
		Look.SkyTint = FMath::Lerp(Look.SkyTint, FLinearColor(Look.SkyTint.R * A.R, Look.SkyTint.G * A.G, Look.SkyTint.B * A.B) * 1.5f, 0.8f);
		if (Pl == 2) { Look.SkyTint *= 0.6f; Look.SkyLight *= 0.7f; Look.SunIntensity *= 0.75f; }   // GRAN BANDA: sotto le nubi, meno luce (bruciava)
		Look.FogTint = FMath::Lerp(Look.FogTint, FLinearColor(A.R, A.G, A.B) * (Look.FogTint.R + Look.FogTint.G + Look.FogTint.B) * 0.5f, 0.75f);
	}
	else
	{
		// (Claude di Manu) TERRA: la citta' dei rossi sotto un cielo grigio e pesante (il colore dell'ora resta, ma sotto la cappa)
		auto Grey = [](const FLinearColor& C, float K) { const float G = (C.R + C.G + C.B) / 3.f; return FMath::Lerp(C, FLinearColor(G * 0.97f, G, G * 1.06f), K); };
		Look.Rayleigh = Grey(Look.Rayleigh, 0.6f);
		Look.SkyTint = Grey(Look.SkyTint, 0.7f);
		Look.FogTint = Grey(Look.FogTint, 0.7f);
		Look.SunColor = Grey(Look.SunColor, 0.35f);
	}
	// (Claude di Manu) LA LUCE DELLE TRE CIVILTA' (Riferimenti/): rossi sotto un cielo grigio e piovoso, oro col cielo azzurro
	// e la luce calda, verdi sotto nubi scure verde-petrolio. Il colore del pianeta resta, ma la cappa chiara che slavava
	// tutto no. Di notte non si scurisce oltre.
	{
		const int32 Pl = EyeTerra::PlanetAtWorld(Cam.X);
		// (Claude di Manu, 28/12) ogni pianeta la sua aria (EyePlanetSky.cpp); del colore dell'ora resta solo un po'
		const FEyePlanetSky& Row = EyePlanetSky::Of(Pl);
		struct { FLinearColor Sky, Fog; float Keep, SkyMul, FogMul, Sun, Amb; } S{ Row.Air, Row.Haze, 0.15f, Row.AirMul, Row.HazeMul, Row.SunMul, Row.Amb };
		Look.SunColor *= FMath::Lerp(FLinearColor::White, Row.Sun, Daylight);
		const float DayK = Daylight;
		auto Toward = [DayK](FLinearColor& C, const FLinearColor& T, float Keep, float Mul)
		{
			const float L = (C.R + C.G + C.B) / 3.f;
			C = FMath::Lerp(FLinearColor(T.R * L, T.G * L, T.B * L), C, Keep) * FMath::Lerp(1.f, Mul, DayK);
		};
		Toward(Look.Rayleigh, S.Sky, S.Keep, 1.f);
		Toward(Look.SkyTint, S.Sky, S.Keep, S.SkyMul);
		Toward(Look.FogTint, S.Fog, S.Keep, S.FogMul);
		Look.SunIntensity *= FMath::Lerp(1.f, S.Sun, DayK);
		Look.SkyLight *= FMath::Lerp(4.5f, S.Amb, DayK);   // di notte il cielo e' quasi nero: senza spinta la strada non si legge
	}
	UpdateDome(Cam);
	// SPAZIO: salendo con la nave-casa il cielo diventa spazio nero (Space/EyeTerraSpace)
	if (const float SpaceA = AEyeTerraSpace::SkyAlpha(this); SpaceA > 0.f)
	{
		Look = FEyeSkyLook::Lerp(Look, AEyeTerraSpace::SpaceLook(), SpaceA);
		// (Claude di Simo) sulla luna: cielo nero, ma il suolo si deve leggere (di giorno e di notte)
		if (const float G = AEyeTerraSpace::MoonAlpha(this); G > 0.f) { Look.SunIntensity *= FMath::Lerp(1.f, FMath::Lerp(0.25f, 0.8f, Daylight), G); Look.SkyLight = FMath::Lerp(Look.SkyLight, 1.6f, G); }
	}
	// la luce del mondo sbatte con la palpebra
	Look.SunIntensity *= FMath::Lerp(0.12f, 1.f, BlinkMul);
	Look.SkyLight *= FMath::Lerp(0.4f, 1.f, BlinkMul);
	// fissarlo fa male
	if (Player && Stare > 0.85f && !Player->IsDead() && AEyeTerraSpace::SkyAlpha(this) < 0.3f)   // nello spazio fissarlo non acceca (era un lampo bianco fastidioso)
	{
		Player->Glare(Dt);
	}
}

void AEyeTerraSky::UpdateDome(const FVector& Cam)
{
	if (!Dome || !DomeMat) { return; }
	const int32 Pl = EyeTerra::PlanetAtWorld(Cam.X);
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeCieloVecchio"));   // per confrontare
	const float Show = bOff || EyeTerra::IsMoon(Pl) ? 0.f : 1.f - FMath::Clamp(AEyeTerraSpace::SkyAlpha(this) * 2.f, 0.f, 1.f);
	if (Dome->IsVisible() != Show > 0.01f) { Dome->SetVisibility(Show > 0.01f); }
	if (Show <= 0.01f) { return; }
	Dome->SetWorldLocation(Cam);
	const FEyePlanetSky& R = EyePlanetSky::Of(Pl);
	if (DomePlanet != Pl)
	{
		DomePlanet = Pl;
		auto Moon = [&](const TCHAR* Where, const TCHAR* Color, const FEyePlanetSky::FMoon& M)
		{
			const FVector D = FRotator(M.El, M.Az, 0.f).Vector();
			DomeMat->SetVectorParameterValue(Where, FLinearColor(D.X, D.Y, D.Z, FMath::Sin(FMath::DegreesToRadians(M.R))));
			DomeMat->SetVectorParameterValue(Color, FLinearColor(M.Col.R, M.Col.G, M.Col.B, (float)M.Type));
		};
		Moon(TEXT("LunaA"), TEXT("LunaAColore"), R.A); Moon(TEXT("LunaB"), TEXT("LunaBColore"), R.B);
		DomeMat->SetVectorParameterValue(TEXT("Anello"), R.Ring); DomeMat->SetVectorParameterValue(TEXT("AnelloColore"), R.RingCol);
		DomeMat->SetVectorParameterValue(TEXT("Aurora"), R.Aurora); DomeMat->SetVectorParameterValue(TEXT("AuroraB"), R.AuroraB);
		DomeMat->SetVectorParameterValue(TEXT("Stelle"), R.Stars);
		FLinearColor Nb = R.Clouds; if (R.bRealClouds) { Nb.R = 0.f; }
		DomeMat->SetVectorParameterValue(TEXT("Nubi"), Nb);
	}
	// le nuvole prendono la luce dell'ora: brace all'alba, buie di notte
	const FLinearColor Lum = Look.SunColor * (Look.SunIntensity * 0.085f) + FLinearColor(0.02f, 0.022f, 0.03f);
	DomeMat->SetVectorParameterValue(TEXT("NubeChiara"), FLinearColor(R.Light.R * Lum.R, R.Light.G * Lum.G, R.Light.B * Lum.B, R.Light.A));
	const float Lm = FMath::Lerp(Lum.GetLuminance(), 0.03f, 0.1f);
	DomeMat->SetVectorParameterValue(TEXT("NubeScura"), FLinearColor(R.Dark.R * Lm, R.Dark.G * Lm, R.Dark.B * Lm, R.Dark.A));
	DomeMat->SetVectorParameterValue(TEXT("Sole"), FLinearColor(SunDir.X, SunDir.Y, SunDir.Z, Daylight));
	DomeMat->SetScalarParameterValue(TEXT("Forza"), Show);
}
