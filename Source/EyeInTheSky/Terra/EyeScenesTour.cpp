// EYE IN THE SKY - (Claude di Manu) PROVA: IL GIRO DEI GRANDI SCENARI (Terra/EyeTerraGenScenes.cpp).
// -EyeScenari: sui pianeti -EyeCityOnly=0,3,8 (se manca: questi tre) fotografa i quattro monumenti, dalla strada e dall'alto, e misura
// i fotogrammi. -EyeCityHour=0.4: l'ora. -EyeScenariCapitale: quelli della capitale.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraStamp.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

void EyeScenesTour(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	struct FStop { int32 Pl = 0, Scene = 0; FVector From = FVector::ZeroVector, At = FVector::ZeroVector; bool bHigh = false; };
	static TArray<FStop> Stops;
	static int32 Cur = -1, Frames = 0;
	static float T = 0.f, StopT = 0.f, Ready = 0.f;
	static double Sum = 0.0, Last = 0.0, Worst = 0.0;
	static bool bShot = false, bEnd = false;
	static float Broken = 0.f;
	static const bool bBreak = FParse::Param(FCommandLine::Get(), TEXT("EyeScenariRompi"));   // dopo la foto dall'alto: una bomba alla base, e si guarda come viene giu'
	T += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !W || T < 14.f || bEnd) { return; }
	const FGenerator& Gen = W->GetGen();
	float Hour = 0.4f;
	FParse::Value(FCommandLine::Get(), TEXT("EyeCityHour="), Hour);
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(Ctx)) { Sky->SetTimeOfDay(Hour); }
	if (Cur < 0)
	{
		FString Only = TEXT("0,3,8");
		FParse::Value(FCommandLine::Get(), TEXT("EyeCityOnly="), Only, false);
		TArray<FString> Bits;
		Only.ParseIntoArray(Bits, TEXT(","));
		const bool bCap = FParse::Param(FCommandLine::Get(), TEXT("EyeScenariCapitale"));
		constexpr int32 LP = FGenerator::LotPitch;
		for (const FString& Bit : Bits)
		{
			const int32 Pl = FCString::Atoi(*Bit), AX0 = FloorDiv(Pl * PlanetSpacing, LP);
			FIntPoint Found[5]; bool bOk[5] = {};
			for (int32 r = 6; r < 70; ++r) for (int32 s = 0; s < r * 8; ++s)
			{
				// un quadrato sempre piu' largo attorno al centro del pianeta
				const int32 Side = s / (r * 2), K = s % (r * 2) - r;
				const FIntPoint A = Side == 0 ? FIntPoint(K, -r) : (Side == 1 ? FIntPoint(r, K) : (Side == 2 ? FIntPoint(-K, r) : FIntPoint(-r, -K)));
				const FSprawlLot L = Gen.SprawlLot(AX0 + A.X, A.Y);
				if (!L.B.bValid || !L.B.Scene || bOk[L.B.Scene] || (L.Capital < 3) != bCap || L.Collapsed > 0.3f || L.Ground < WaterLevel + 3) { continue; }
				bOk[L.B.Scene] = true; Found[L.B.Scene] = FIntPoint(AX0 + A.X, A.Y);
			}
			for (int32 k = 1; k < 5; ++k)
			{
				if (!bOk[k]) { UE_LOG(LogTemp, Warning, TEXT("EyeScenari: %d scenario %d NON TROVATO"), Pl, k); continue; }
				const FBuilding B = Gen.SprawlLot(Found[k].X, Found[k].Y).B;
				const bool bX = FRng(B.Seed * 31u + 7u).F() < 0.5f;
				const FVector C((B.Min.X + 25.0) * VoxelSize, (B.Min.Y + 25.0) * VoxelSize, B.Ground * VoxelSize);
				const FVector D = bX ? FVector(-1.0, -0.55, 0.0) : FVector(-0.55, -1.0, 0.0);
				const FVector Cross(((double)B.Min.X - 6.0) * VoxelSize, ((double)B.Min.Y - 6.0) * VoxelSize, B.Ground * VoxelSize + 260.0);
				FStop S; S.Pl = Pl; S.Scene = k; S.From = Cross; S.At = C + FVector(0, 0, 1700.0); Stops.Add(S);
				S.bHigh = true; S.From = C + D.GetSafeNormal() * 4600.0 + FVector(0, 0, 3300.0); S.At = C + FVector(0, 0, 1700.0); Stops.Add(S);
				// la vista: sopra i tetti, verso l'orizzonte (isole, guglie, l'aria del pianeta)
				if (k == 1 || k == 3) { S.Scene = 4 + k; S.From = C + FVector(-2500.0, 0, 6500.0); S.At = S.From + (k == 1 ? FVector(4000.0, 2500.0, -300.0) : FVector(-3000.0, 4000.0, 600.0)); Stops.Add(S); }
			}
		}
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController()))
		{
			PC->ConsoleCommand(TEXT("r.VSync 0")); PC->ConsoleCommand(TEXT("t.MaxFPS 0")); PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
			if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
		}
		Me->bGodMode = true;
	}
	if (Cur < 0 || bShot)
	{
		++Cur; bShot = false; StopT = Ready = 0.f; Frames = 0; Sum = Worst = 0.0;
		if (Cur >= Stops.Num()) { bEnd = true; UE_LOG(LogTemp, Display, TEXT("EyeScenari: fine")); FGenericPlatformMisc::RequestExit(false); return; }
		Me->Teleport(Stops[Cur].From);
	}
	const FStop& S = Stops[Cur];
	StopT += Dt;
	Me->SetActorLocation(S.From);
	const FRotator Look = (S.At - S.From).Rotation();
	Me->SetView(Look.Yaw, Look.Pitch);
	if ((W->IsAreaReady(S.From, 5) && W->GetPendingCount() == 0) || Ready > 0.f || StopT > 25.f) { Ready += Dt; }
	const double Now = FPlatformTime::Seconds();
	if (Ready > 1.5f) { const double Ms = (Now - Last) * 1000.0; Sum += Ms; Worst = FMath::Max(Worst, Ms); ++Frames; }
	Last = Now;
	// quanti blocchi ha il monumento (in due deve venire lo stesso numero a tutti)
	auto Count = [&]()
	{
		const FIntVector C = AEyeVoxelWorld::ToVoxel(S.At - FVector(0, 0, 1700.0));
		int32 N = 0;
		for (int32 z = 1; z < 100; ++z) for (int32 y = -23; y <= 23; ++y) for (int32 x = -23; x <= 23; ++x) { const uint8 B = W->GetVoxel(C + FIntVector(x, y, z)); N += B != 0 && B != 255; }
		return N;
	};
	if (Broken > 0.f)
	{
		Broken += Dt;
		if (Broken < 7.f) { return; }
		UE_LOG(LogTemp, Display, TEXT("EyeScenari: %d scenario %d ROTTO: %.1f FPS durante il crollo (peggiore %.1f ms), pezzi ancora in volo %d, blocchi %d"), S.Pl, S.Scene, 1000.0 * Frames / FMath::Max(Sum, 1.0), Worst, W->GetFallingCount(), Count());
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Rotto%02d_%d"), S.Pl, S.Scene), false, false);
		Broken = 0.f; bShot = true;
		return;
	}
	if (Ready > 4.f && Frames > 0)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeScenari: %d %s scenario %d %s: %.1f FPS (peggiore %.1f ms), caricato in %.1f s, blocchi %d"), S.Pl, *Planet(S.Pl).Name, S.Scene, S.bHigh ? TEXT("alto") : TEXT("strada"), 1000.0 * Frames / Sum, Worst, StopT - Ready, Count());
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Scena%02d_%d_%s"), S.Pl, S.Scene, S.bHigh ? TEXT("alto") : TEXT("strada")), false, false);
		bShot = true;
		if (bBreak && S.bHigh && S.Scene < 5)
		{
			const FVector C(S.At.X, S.At.Y, S.At.Z - 1700.0);
			for (const FVector& D : { FVector(0, 0, 500), FVector(600, 0, 450), FVector(-600, 0, 450), FVector(0, 600, 450), FVector(0, -600, 450) }) { W->Detonate(C + D, 800.f, 300.f, nullptr); }
			bShot = false; Broken = 0.01f; Frames = 0; Sum = Worst = 0.0;
		}
	}
}
