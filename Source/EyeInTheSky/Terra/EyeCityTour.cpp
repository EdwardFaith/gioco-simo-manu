// EYE IN THE SKY - (Claude di Manu) PROVA: IL GIRO DELLE CITTA' INFINITE.
// -EyeCityTour: su ogni pianeta cinque fermate (una strada, la stessa dall'alto, i quartieri affondati, un distretto di
// guerra, l'asfalto da vicino). Aspetta che il mondo sia caricato, misura i fotogrammi per qualche secondo, fa la foto (Saved/Screenshots).
// -EyeCityOnly=0,3,8: solo quei pianeti.   -EyeCityHour=0.4: a che ora del giorno.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

void EyeCityTour(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Stop = -1;
	static float StopT = 0.f, Ready = 0.f;
	static FVector Hold = FVector::ZeroVector;
	static FRotator Look = FRotator::ZeroRotator;
	static double SumReal = 0.0, LastReal = 0.0, Worst = 0.0;
	static int32 Frames = 0;
	static TArray<int32> Planets;
	T += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !W || T < 14.f) { return; }
	const FGenerator& Gen = W->GetGen();
	constexpr int32 PerPlanet = 5;
	static const TCHAR* Names[PerPlanet] = { TEXT("strada"), TEXT("alto"), TEXT("mare"), TEXT("distretto"), TEXT("asfalto") };
	if (Stop < 0)
	{
		FString Only;
		FParse::Value(FCommandLine::Get(), TEXT("EyeCityOnly="), Only, false);
		TArray<FString> Bits;
		Only.ParseIntoArray(Bits, TEXT(","));
		for (const FString& B : Bits) { Planets.Add(FCString::Atoi(*B)); }
		if (Planets.Num() == 0) { for (int32 i = 0; i < SystemCount; ++i) { Planets.Add(i); } }
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController()))
		{
			PC->ConsoleCommand(TEXT("r.VSync 0"));
			PC->ConsoleCommand(TEXT("t.MaxFPS 0"));
			PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
			if (PC->MyHUD && !FParse::Param(FCommandLine::Get(), TEXT("EyeCityHud"))) { PC->MyHUD->bShowHUD = false; }
		}
		Me->bGodMode = true;
	}
	float Hour = 0.4f;
	FParse::Value(FCommandLine::Get(), TEXT("EyeCityHour="), Hour);
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(Ctx)) { Sky->SetTimeOfDay(Hour); }

	auto Start = [&](int32 S) -> bool
	{
		const int32 Pl = Planets[S / PerPlanet];
		const int32 Kind = S % PerPlanet;
		const int32 CX = Pl * PlanetSpacing;
		const int32 Pitch = FGenerator::LotPitch, Mid = FGenerator::StreetWidth / 2;
		FIntPoint Best(0, 0);
		bool bOk = false;
		if (Kind == 3)
		{
			const TArray<FCity>& Cs = Gen.WarCities(Pl);
			const FCity& C = Cs[Cs.Num() > 1 ? 1 : 0];
			Best = C.Center + FIntPoint(-4 * Pitch + Mid, 2 * Pitch + Mid);
			bOk = true;
		}
		// una strada (passo delle strade: 64 voxel), fuori dai distretti: asciutta, oppure sotto poca acqua
		for (int32 j = 0; j < 60 && !bOk; ++j)
		for (int32 i = 0; i < 60 && !bOk; ++i)
		{
			const int32 X = CX + (i - 30) * Pitch * 3 + Mid, Y = (j - 14) * Pitch * 3 + Mid + Pitch / 2;
			const FColumnSample P = Gen.Sample(X, Y), Q = Gen.Sample(X + 150, Y + 40);
			if (P.CityWeight > 0.f || Q.CityWeight > 0.f) { continue; }
			if (Kind == 2 ? (P.Height < WaterLevel - 8 || P.Height > WaterLevel - 2 || Q.Height > WaterLevel - 1) : (P.Height < WaterLevel + 5 || P.MountainMask > 0.2f || Q.Height < WaterLevel + 3)) { continue; }
			if (Kind != 2 && P.Sprawl < 0.95f) { continue; }
			TArray<FPlace> Near;
			Gen.PlacesNear(X + 60, Y, 110, Near);
			if (Near.Num() > 0) { continue; }
			Best = FIntPoint(X, Y);
			bOk = true;
		}
		if (!bOk) { return false; }
		const int32 G = FMath::Max(Gen.Sample(Best.X, Best.Y).Height, WaterLevel);
		Hold = FVector(Best.X * (double)VoxelSize, Best.Y * (double)VoxelSize, G * (double)VoxelSize + (Kind == 1 ? 5200.0 : (Kind == 2 ? 2200.0 : (Kind == 4 ? 60.0 : 300.0))));
		float UpM = 0.f;   // -EyeCityUp=120: la foto dall'alto a quell'altezza (metri)
		if (Kind == 1 && FParse::Value(FCommandLine::Get(), TEXT("EyeCityUp="), UpM)) { Hold.Z = (G * (double)VoxelSize) + UpM * 100.0; }
		Look = FRotator(Kind == 1 ? -14.f : (Kind == 2 ? -8.f : (Kind == 4 ? -13.f : 11.f)), Kind == 1 ? 30.f : (Kind == 0 ? 86.f : (Kind == 4 ? -82.f : 4.f)), 0.f);
		Me->Teleport(Hold);
		return true;
	};

	if (Stop < 0 || StopT < 0.f)
	{
		++Stop;
		while (Stop < Planets.Num() * PerPlanet && !Start(Stop)) { ++Stop; }
		if (Stop >= Planets.Num() * PerPlanet)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCityTour: fine"));
			StopT = 0.f;
			T = -1e9f;
			FGenericPlatformMisc::RequestExit(false);
			return;
		}
		StopT = 0.f; Ready = 0.f; Frames = 0; SumReal = Worst = 0.0;
	}
	StopT += Dt;
	Me->SetActorLocation(Hold);
	Me->SetView(Look.Yaw, Look.Pitch);
	const bool bLoaded = W->IsAreaReady(Hold, 6) && W->GetPendingCount() == 0;
	if (bLoaded || Ready > 0.f || StopT > 25.f) { Ready += Dt; }
	const double Now = FPlatformTime::Seconds();
	if (Ready > 1.5f && Ready < 4.f)
	{
		const double Ms = (Now - LastReal) * 1000.0;
		SumReal += Ms; Worst = FMath::Max(Worst, Ms); ++Frames;
	}
	LastReal = Now;
	if (Ready > 4.f && Frames > 0)
	{
		const int32 Pl = Planets[Stop / PerPlanet];
		UE_LOG(LogTemp, Display, TEXT("EyeCityTour: %d %s %s: %.1f FPS (%.1f ms, peggiore %.1f), caricato in %.1f s"), Pl, *Planet(Pl).Name, Names[Stop % PerPlanet],
			1000.0 * Frames / SumReal, SumReal / Frames, Worst, StopT - Ready);
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Citta%02d_%d_%s"), Pl, Stop % PerPlanet, Names[Stop % PerPlanet]), false, false);
		Frames = 0;
	}
	if (Ready > 4.5f) { StopT = -1.f; }
}
