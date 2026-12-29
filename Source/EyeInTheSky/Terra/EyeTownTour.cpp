// EYE IN THE SKY - (Claude delle costruzioni) PROVA: IL GIRO DELLE CITTA' DELLE FAZIONI (Terra/EyeTerraGenTown.cpp, Terra/EyeTownDress.cpp).
// -EyeCitta=0,3,8: su quei pianeti (0 Seguaci, 3 Fedeli, 8 Fnord) va nella capitale, fotografa le quattro case e il palazzo, misura i fotogrammi e conta i pezzi montati. -EyeCittaRompi: dopo le foto una bomba. -EyeCityHour=0.4: l'ora. -EyeCittaSolo=P,0,3: solo quelli. -EyeCittaPeso: a ogni strada pesa la veste (intera, senza ombre, nascosta, ferma).
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraSculpt.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTownDress.h"
#include "Terra/EyeVoxelWorld.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace EyeTown
{
	static bool TestList(TArray<int32>& Out)
	{
		FString L;
		if (!FParse::Value(FCommandLine::Get(), TEXT("EyeCitta="), L, false)) { return false; }
		TArray<FString> Bits; L.ParseIntoArray(Bits, TEXT(","));
		for (const FString& B : Bits) { Out.Add(FCString::Atoi(*B)); }
		return Out.Num() > 0;
	}

	/** Il palazzo della capitale di quel pianeta. */
	static bool TestSite(const FGenerator& Gen, int32 Pl, FIntVector& At, uint8& Style, int32& Turn)
	{
		for (const FCity& C : Gen.WarCities(Pl))
		{
			FIntPoint P;
			if (PalaceSpot(C, P, Turn)) { At = FIntVector(P.X, P.Y, C.Ground); Style = (uint8)C.Capital; return true; }
		}
		return false;
	}
}

void EyeTownTour(UWorld* World, float Dt)
{
	using namespace EyeTown;
	struct FStop { FString Name; FVector From = FVector::ZeroVector, At = FVector::ZeroVector, C = FVector::ZeroVector, Bomb = FVector::ZeroVector; };
	static TArray<int32> Pls; static const bool bOn = TestList(Pls);
	static TArray<FStop> Stops;
	static int32 Cur = -1, Frames = 0;
	static float T = 0.f, StopT = 0.f, Ready = 0.f, Broken = 0.f;
	static double Sum = 0.0, Last = 0.0, Worst = 0.0;
	static const bool bWeigh = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaPeso"));
	static int32 Step = -1;
	static float StepT = 0.f;
	static TArray<float> Ms4[4];   // fotogramma, gioco, disegno, scheda video
	static bool bNext = false, bEnd = false;
	if (!bOn || bEnd) { return; }
	T += Dt;
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(World);
	if (!Me || !W || T < 14.f) { return; }
	const FGenerator& Gen = W->GetGen();
	float Hour = 0.4f;
	FParse::Value(FCommandLine::Get(), TEXT("EyeCityHour="), Hour);
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(World)) { Sky->SetTimeOfDay(Hour); }
	if (Cur < 0)
	{
		constexpr int32 LP = FGenerator::LotPitch;
		FString Only; FParse::Value(FCommandLine::Get(), TEXT("EyeCittaSolo="), Only, false);
		TArray<FString> Solo; Only.ParseIntoArray(Solo, TEXT(","));
		auto Wants = [&](const TCHAR* N) { return !Solo.Num() || Solo.Contains(FString(N)); };
		const bool bBreak = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaRompi"));
		for (const int32 Pl : Pls)
		{
			FIntVector C; uint8 Style; int32 Turn = 2;
			if (!TestSite(Gen, Pl, C, Style, Turn)) { UE_LOG(LogTemp, Warning, TEXT("EyeCitta: %d nessun posto per il palazzo"), Pl); continue; }
			auto Views = [&](const TCHAR* N, const FVector& O, const FVector& F, float R, float H)
			{
				const FVector Side(-F.Y, F.X, 0.0);
				FStop S; S.C = O;
				S.Name = FString::Printf(TEXT("%d_%s_strada"), Style, N); S.From = O + F * (R + 900.f) + Side * (R * 0.75f + 250.f) + FVector(0, 0, 190); S.At = O + FVector(0, 0, H * 0.46f); Stops.Add(S);
				S.Name = FString::Printf(TEXT("%d_%s_porta"), Style, N); S.From = O + F * (R + 420.f) - Side * 330.f + FVector(0, 0, 210); S.At = O + FVector(0, 0, FMath::Min(700.f, H * 0.25f)); Stops.Add(S);
				if (bBreak) { S.Bomb = O + F * R * 0.45f + FVector(0, 0, 450); }
				if (R > 2000.f) { S.Name = FString::Printf(TEXT("%d_%s_retro"), Style, N); S.From = O - F * (R + 1500.f) + Side * (R * 0.45f) + FVector(0, 0, 420); S.At = O + FVector(0, 0, FMath::Min(1300.f, H * 0.25f)); Stops.Add(S); }   // la seconda porta del palazzo
				S.Name = FString::Printf(TEXT("%d_%s_alto"), Style, N); S.From = O + F * (R * 1.9f + 700.f) - Side * (R * 1.2f + 300.f) + FVector(0, 0, H * 0.72f); S.At = O + FVector(0, 0, H * 0.42f); Stops.Add(S);
			};
			if (Wants(TEXT("P"))) { Views(TEXT("P"), FVector(C) * VoxelSize, FRotator(0.f, 90.f * Turn, 0.f).RotateVector(FVector::ForwardVector), 2650.f, TownHeight(Style, -1) * VoxelSize); }
			// le case: le piu' vicine al palazzo, una per tipo
			bool bGot[4] = {};
			const int32 LX = FloorDiv(C.X, LP), LY = FloorDiv(C.Y, LP);
			for (int32 r = 1; r < 30; ++r) for (int32 j = -r; j <= r; ++j) for (int32 i = -r; i <= r; ++i)
			{
				if (FMath::Max(FMath::Abs(i), FMath::Abs(j)) != r) { continue; }
				const FSprawlLot L = Gen.SprawlLot(LX + i, LY + j);
				const int32 K = (int32)L.B.Scene - 5;
				if (!L.B.bValid || !L.bDistrict || K < 0 || K > 3 || bGot[K] || L.B.Style != Style || (FMath::Abs(i * 2 + 1) < 4 && FMath::Abs(j * 2 + 1) < 4)) { continue; }
				bGot[K] = true;
				const FVector O(((LX + i) * LP + 39.0) * VoxelSize, ((LY + j) * LP + 39.0) * VoxelSize, L.B.Ground * VoxelSize);
				const FVector F = FRng(L.B.Seed * 31u + 7u).F() < 0.5f ? FVector(-1, 0, 0) : FVector(0, -1, 0);
				const TCHAR* Nm[] = { TEXT("0"), TEXT("1"), TEXT("2"), TEXT("3") };
				if (Wants(Nm[K])) { Views(Nm[K], O, F, 1050.f, TownHeight(Style, K) * VoxelSize); }
			}
		}
		PC->ConsoleCommand(TEXT("r.VSync 0")); PC->ConsoleCommand(TEXT("t.MaxFPS 0")); PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
		if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
		Me->bGodMode = true;
		Me->SetShipEditing(true);   // niente arma davanti alla foto
	}
	if (Cur < 0 || bNext)
	{
		++Cur; bNext = false; StopT = Ready = Broken = 0.f; Frames = 0; Sum = Worst = 0.0;
		if (Cur >= Stops.Num()) { bEnd = true; UE_LOG(LogTemp, Display, TEXT("EyeCitta: fine del giro")); FGenericPlatformMisc::RequestExit(false); return; }
		Me->Teleport(Stops[Cur].From);
	}
	const FStop& S = Stops[Cur];
	StopT += Dt;
	Me->SetActorLocation(S.From);
	const FRotator Look = (S.At - S.From).Rotation();
	Me->SetView(Look.Yaw, Look.Pitch);
	if ((StopT > 3.f && W->IsAreaReady(S.From, 5) && W->GetPendingCount() == 0) || Ready > 0.f || StopT > 30.f) { Ready += Dt; }
	const double Now = FPlatformTime::Seconds();
	if (Ready > 3.f) { const double Ms = (Now - Last) * 1000.0; Sum += Ms; Worst = FMath::Max(Worst, Ms); ++Frames; }
	Last = Now;
	if (Ready < 5.f || Frames < 5) { return; }
	UEyeTownDress* D = World->GetSubsystem<UEyeTownDress>();
	// in due: chi entra (-EyeCittaSpia) sta fermo e conta i pezzi; chi ospita (-EyeCittaAspetta=70) aspetta che l'altro sia arrivato
	static const bool bSpy = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaSpia"));
	static float Wait = -1.f, SpyT = 0.f;
	if (Wait < 0.f) { Wait = 0.f; FParse::Value(FCommandLine::Get(), TEXT("EyeCittaAspetta="), Wait); }
	if (bSpy)
	{
		SpyT += Dt;
		if (SpyT > 4.f) { SpyT = 0.f; UE_LOG(LogTemp, Display, TEXT("EyeCitta: spia %s, %s"), *S.Name, D ? *D->Count() : TEXT("")); }
		return;
	}
	if (Cur == 0 && StopT < Wait) { return; }
	if (bWeigh && D && !S.Name.EndsWith(TEXT("strada"))) { bNext = true; return; }
	if (bWeigh && D && Step >= 0)
	{
		const float StepWas = StepT;
		StepT += Dt;
		static const bool bList = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaProfilo"));   // l'elenco della scheda video nel registro
		if (bList && Step < 3 && StepWas < 0.6f && StepT >= 0.6f) { PC->ConsoleCommand(TEXT("r.ProfileGPU.ShowUI 0")); PC->ConsoleCommand(TEXT("ProfileGPU")); }
		if (StepT > 0.9f)
		{
			Ms4[0].Add(Dt * 1000.f); Ms4[1].Add((float)FPlatformTime::ToMilliseconds(GGameThreadTime)); Ms4[2].Add((float)FPlatformTime::ToMilliseconds(GRenderThreadTime)); Ms4[3].Add((float)FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		}
		if (StepT < 2.9f) { return; }
		static const TCHAR* const Names[] = { TEXT("intera"), TEXT("senza ombre"), TEXT("nascosta"), TEXT("nascosta e ferma"), TEXT("intera di nuovo") };
		float M[4];
		for (int32 i = 0; i < 4; ++i) { Ms4[i].Sort(); M[i] = Ms4[i].Num() ? Ms4[i][Ms4[i].Num() / 2] : 0.f; Ms4[i].Reset(); }
		UE_LOG(LogTemp, Display, TEXT("EyeCitta: peso %s %-17s fotogramma %.1f ms, gioco %.1f, disegno %.1f, scheda video %.1f"), *S.Name, Names[Step], M[0], M[1], M[2], M[3]);
		StepT = 0.f;
		if (++Step < 5) { D->Weigh(Step % 4); return; }
		Step = -1; D->Weigh(0); bNext = true;
		return;
	}
	if (Broken <= 0.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCitta: %s %.1f FPS (peggiore %.0f ms) caricato in %.0f s, %s"), *S.Name, 1000.0 * Frames / Sum, Worst, StopT - Ready, D ? *D->Count() : TEXT(""));
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Citta_%s"), *S.Name), false, false);
		if (bWeigh && D) { Step = 0; StepT = 0.f; D->Weigh(0); return; }
		if (S.Bomb.IsZero()) { bNext = true; return; }
		Broken = 0.01f;
		return;
	}
	const float Was = Broken; Broken += Dt;
	if (Was < 0.5f && Broken >= 0.5f) { Frames = 0; Sum = Worst = 0.0; W->Detonate(S.Bomb, 420.f, 300.f, nullptr); }
	if (Broken > 6.5f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCitta: %s ROTTA %.1f FPS nel crollo (peggiore %.0f ms), %s"), *S.Name, 1000.0 * Frames / FMath::Max(Sum, 1.0), Worst, D ? *D->Count() : TEXT(""));
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Citta_%s_rotta"), *S.Name), false, false);
		bNext = true;
	}
}
