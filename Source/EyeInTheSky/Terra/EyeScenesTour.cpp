// EYE IN THE SKY - (Claude di Manu) PROVA: IL GIRO DEI GRANDI SCENARI (Terra/EyeTerraGenScenes.cpp).
// -EyeScenari: sui pianeti -EyeCityOnly=0,3,8 (se manca: questi tre) fotografa i quattro monumenti, dalla strada e dall'alto, e misura
// i fotogrammi. -EyeScenariMare: solo la riva piu' vicina di ogni pianeta, da terra e dall'alto. -EyeCityHour=0.4: l'ora. -EyeScenariCapitale: quelli della capitale.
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
			if (FParse::Param(FCommandLine::Get(), TEXT("EyeScenariMare")))
			{
				// la riva: un punto asciutto con tanta acqua fonda davanti
				auto H = [&](int32 X, int32 Y) { return Gen.Sample(Pl * PlanetSpacing + X, Y).Height; };
				bool bGot = false;
				for (int32 r = 4; r < 160 && !bGot; ++r) for (int32 s = 0; s < 32 && !bGot; ++s)
				{
					const double A = s * PI / 16.0; const int32 X = int32(FMath::Cos(A) * r * 100), Y = int32(FMath::Sin(A) * r * 100);
					if (H(X, Y) < WaterLevel + 1 || H(X, Y) > WaterLevel + 14) { continue; }
					for (int32 q = 0; q < 8 && !bGot; ++q)
					{
						const FVector Dv(FMath::Cos(q * PI / 4.0), FMath::Sin(q * PI / 4.0), 0.0);
						bool bSea = true;
						for (int32 d = 30; d <= 150 && bSea; d += 20) { bSea = H(X + int32(Dv.X * d), Y + int32(Dv.Y * d)) < WaterLevel - 3; }
						if (!bSea) { continue; }
						bGot = true;
						const FVector C = FVector(Pl * PlanetSpacing + X, Y, FMath::Max((float)H(X, Y), (float)WaterLevel)) * VoxelSize;
						FStop S; S.Pl = Pl; S.Scene = 95; S.From = C + FVector(0, 0, 260); S.At = S.From + Dv * 3000.0 - FVector(0, 0, 330); Stops.Add(S);
						S.bHigh = true; S.From = C + Dv * 2500.0 + FVector(0, 0, 900); S.At = S.From + Dv * 3000.0 - FVector(0, 0, 900); Stops.Add(S);
					}
				}
				if (!bGot) { UE_LOG(LogTemp, Warning, TEXT("EyeScenari: %d nessun mare"), Pl); }
				continue;
			}
			FIntPoint Found[80]; bool bOk[80] = {};
			int32 First = 1, Until = 4;   // -EyeScenariDa= -EyeScenariA=: 5..8 le case, 11..54 le citta' della trama, 60..64 i relitti
			FParse::Value(FCommandLine::Get(), TEXT("EyeScenariDa="), First); FParse::Value(FCommandLine::Get(), TEXT("EyeScenariA="), Until);
			for (int32 r = 6; r < 70; ++r) for (int32 s = 0; s < r * 8; ++s)
			{
				// un quadrato sempre piu' largo attorno al centro del pianeta
				const int32 Side = s / (r * 2), K = s % (r * 2) - r;
				const FIntPoint A = Side == 0 ? FIntPoint(K, -r) : (Side == 1 ? FIntPoint(r, K) : (Side == 2 ? FIntPoint(-K, r) : FIntPoint(-r, -K)));
				const FSprawlLot L = Gen.SprawlLot(AX0 + A.X, A.Y);
				if (!L.B.bValid || !L.B.Scene || L.B.Scene > 59 || bOk[L.B.Scene] || (L.Capital < 3) != bCap || L.Collapsed > 0.3f || L.Ground < WaterLevel + 3) { continue; }
				bOk[L.B.Scene] = true; Found[L.B.Scene] = FIntPoint(AX0 + A.X, A.Y);
			}
			if (Until >= 60)
			{
				// i relitti: i piu' vicini al centro, uno per tipo
				const int32 Cx = FloorDiv(Pl * PlanetSpacing, FGenerator::RelicCell);
				for (int32 r = 0; r < 14; ++r) for (int32 j = -r; j <= r; ++j) for (int32 i = -r; i <= r; ++i)
				{
					FGenerator::FRelic Re;
					if (FMath::Max(FMath::Abs(i), FMath::Abs(j)) != r || !Gen.RelicIn(Cx + i, j, Re) || bOk[60 + Re.Kind] && Re.Kind != 4) { continue; }
					static bool bPit = false; if (Re.Kind == 4) { if (bPit) { continue; } bPit = true; } else { bOk[60 + Re.Kind] = true; }
					const double Far = Re.Kind >= 10 ? 2.7 : 1.0;   // le rovine immense si guardano da lontano
					const FVector C = FVector(Re.X, Re.Y, Re.Z) * VoxelSize;
					FStop S; S.Pl = Pl; S.Scene = 60 + Re.Kind; S.From = C + FVector(-3300.0 * Far, -1700.0 * Far, 420.0); S.At = C + FVector(0, 0, Far > 1.0 ? 2200.0 : 900.0); Stops.Add(S);
					S.bHigh = true; S.From = C + FVector(-2900.0 * Far, -2900.0 * Far, 2600.0 * Far); S.At = C + FVector(0, 0, Re.Kind == 4 ? 0.0 : 600.0); Stops.Add(S);
				}
			}
			for (int32 k = First; k <= FMath::Min(Until, 54); ++k)
			{
				if (k > 8 && (k < 11 || k % 10 == 0 || k % 10 > 4)) { continue; }
				if (!bOk[k]) { UE_LOG(LogTemp, Warning, TEXT("EyeScenari: %d scenario %d NON TROVATO"), Pl, k); continue; }
				const FBuilding B = Gen.SprawlLot(Found[k].X, Found[k].Y).B;
				const bool bX = FRng(B.Seed * 31u + 7u).F() < 0.5f;
				const FVector C((B.Min.X + 25.0) * VoxelSize, (B.Min.Y + 25.0) * VoxelSize, B.Ground * VoxelSize);
				const FVector D = bX ? FVector(-1.0, -0.55, 0.0) : FVector(-0.55, -1.0, 0.0);
				const FVector Cross(((double)B.Min.X - 6.0) * VoxelSize, ((double)B.Min.Y - 6.0) * VoxelSize, B.Ground * VoxelSize + 260.0);
				FStop S; S.Pl = Pl; S.Scene = k; S.From = Cross; S.At = C + FVector(0, 0, 1700.0); Stops.Add(S);
				S.bHigh = true; S.From = C + D.GetSafeNormal() * 4600.0 + FVector(0, 0, 3300.0); S.At = C + FVector(0, 0, 1700.0); Stops.Add(S);
				// la vista: sopra i tetti, verso l'orizzonte (isole, guglie, l'aria del pianeta)
				if (k == 1 || k == 3) { S.Scene = 90 + k; S.From = C + FVector(-2500.0, 0, 6500.0); S.At = S.From + (k == 1 ? FVector(4000.0, 2500.0, -300.0) : FVector(-3000.0, 4000.0, 600.0)); Stops.Add(S); }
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
		if (bBreak && S.bHigh && S.Scene < 90)
		{
			const FVector C(S.At.X, S.At.Y, S.At.Z - 1700.0);
			for (const FVector& D : { FVector(0, 0, 500), FVector(600, 0, 450), FVector(-600, 0, 450), FVector(0, 600, 450), FVector(0, -600, 450) }) { W->Detonate(C + D, 800.f, 300.f, nullptr); }
			bShot = false; Broken = 0.01f; Frames = 0; Sum = Worst = 0.0;
		}
	}
}
