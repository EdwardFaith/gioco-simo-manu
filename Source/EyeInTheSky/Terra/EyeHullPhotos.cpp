// EYE IN THE SKY - (Claude di Manu) LE FOTO DEGLI SCAFI: -EyeScafoTest [-EyeCityOnly=0] [-EyeCityHour=0.4].
// I tre incrociatori di fianco, di prua, da 120 m e da 40 m; poi una raffica di razzi sul fianco e il buco da vicino. Esce da solo.
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"

namespace EyeHullPhotos
{
	void Tick(AEyeSkyWar* Sky, AEyeSurvivor* Me, float Dt)
	{
		static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeScafoTest"));
		if (!bOn || !Sky || !Me) { return; }
		static float T = 0.f, ST = 0.f;
		static int32 Step = -1;
		static TWeakObjectPtr<ACameraActor> Cam;
		static FVector Wall = FVector::ZeroVector;
		static bool bShot = false;
		T += Dt; ST += Dt;
		if (T < 14.f) { return; }
		UWorld* W = Sky->GetWorld();
		APlayerController* PC = W->GetFirstPlayerController();
		float Hour = 0.4f;
		FParse::Value(FCommandLine::Get(), TEXT("EyeCityHour="), Hour);
		if (AEyeTerraSky* S = AEyeTerraSky::Get(Sky)) { S->SetTimeOfDay(Hour); }
		if (Step < 0)
		{
			int32 Pl = 0;
			FParse::Value(FCommandLine::Get(), TEXT("EyeCityOnly="), Pl);
			Me->bGodMode = true;
			if (PC) { PC->DisableInput(PC); PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0")); if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; } }
			Me->Teleport(FVector((double)Pl * EyeTerra::PlanetSpacing * EyeTerra::VoxelSize + 9000.0, 9000.0, 9000.0));
			Step = 0; ST = -14.f;   // il pianeta nuovo si carica
			return;
		}
		if (ST < 0.f) { return; }
		constexpr int32 Per = 6;
		const int32 Ci = Step / Per, K = Step % Per;
		if (Ci >= Sky->NumCapitals()) { UE_LOG(LogTemp, Display, TEXT("EyeScafoTest: FINE")); FPlatformMisc::RequestExit(false); T = -1e9f; return; }
		const FTransform X = Sky->GetCapitalTransform(Ci);
		const FVector C = X.GetLocation(), F = X.GetUnitAxis(EAxis::X), R = X.GetUnitAxis(EAxis::Y), U = X.GetUnitAxis(EAxis::Z);
		// il fianco verso il sole
		FVector Side = R;
		if (const AEyeTerraSky* S = AEyeTerraSky::Get(Sky)) { if (FVector::DotProduct(S->GetSunDir(), R) < 0.f) { Side = -R; } }
		if (ST < Dt * 1.5f)
		{
			bShot = false;
			FVector Hit;
			static const FVector2D Spot[3] = { FVector2D(5000.f, 900.f), FVector2D(-3000.f, -400.f), FVector2D(8000.f, -1500.f) };
			const FVector2D& Sp = Spot[FMath::Clamp(Sky->GetCapitalSide(Ci), 0, 2)];
			const FVector From = C + F * Sp.X + Side * 60000.f + U * Sp.Y;
			if (K >= 2 && K < 5) { Wall = Sky->RayHit(From, -Side, 120000.f, Hit) ? Hit : C + Side * 7000.f; Wall = X.InverseTransformPosition(Wall); }
			if (K == 4) { for (int32 i = 0; i < 7; ++i) { const FVector P = X.TransformPosition(Wall) + F * FMath::FRandRange(-700.f, 700.f) + U * FMath::FRandRange(-500.f, 500.f); if (Sky->RayHit(P + Side * 9000.f, -Side, 20000.f, Hit)) { Sky->TakeShot(Hit, true, 700.f); } } }
		}
		if (PC && ST < Dt * 1.5f) { PC->ConsoleCommand(K < 5 ? TEXT("r.Fog 0") : TEXT("r.Fog 1")); }   // (la nebbia segue chi gioca, che sta a terra: dalla telecamera lassu' copre tutto)
		const FVector At = X.TransformPosition(Wall);
		FVector Eye, To;
		switch (K)
		{
		case 0: Eye = C + Side * 33000.f + F * 9000.f - U * 24000.f; To = C; break;
		case 1: Eye = C + F * 40000.f + Side * 15000.f - U * 19000.f; To = C + F * 6000.f; break;
		case 2: Eye = At + Side * 11000.f + F * 5000.f + U * 1500.f; To = At; break;
		case 3: Eye = At + Side * 3300.f + F * 2600.f - U * 300.f; To = At - F * 900.f; break;
		case 4: Eye = At + Side * 5200.f + F * 2400.f + U * 700.f; To = At; break;
		default: Eye = FVector(C.X, C.Y, 0.f) + Side * 30000.f; Eye.Z = FMath::Max(2500.f, C.Z - 60000.f); To = C; break;
		}
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Eye), SP); }
		if (Cam.IsValid() && PC) { Cam->SetActorLocationAndRotation(Eye, (To - Eye).Rotation()); if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } }
		const float Wait = K == 4 ? 5.f : 3.f;
		if (!bShot && ST > Wait)
		{
			bShot = true;
			static const TCHAR* Names[Per] = { TEXT("a_fianco"), TEXT("b_prua"), TEXT("c_120m"), TEXT("d_40m"), TEXT("e_buco"), TEXT("f_sotto") };
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Scafo%d_%s"), Ci, Names[K]), false, false);
			UE_LOG(LogTemp, Display, TEXT("EyeScafoTest: %s %s, scheda video %.1f ms"), AEyeSkyWar::CapitalName(Sky->GetCapitalSide(Ci)), Names[K], FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		}
		if (ST > Wait + 0.5f) { ++Step; ST = 0.f; }
	}
}
