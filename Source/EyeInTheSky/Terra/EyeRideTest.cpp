// (Claude di Simo) -EyeMezziTest=1 -EyeFz=n (i cinque mezzi leggeri di quella fazione) o =2 (il colosso): si sale, si guarda in prima e in terza
// persona, si spara e si prende un colpo su un fianco. Foto Mezzo_<nome>_<vista>: camera, sagoma, armi.
#include "Terra/EyeSurvivor.h"
#include "Net/EyeNet.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeVoxelWorld.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void EyeRideViewTest(AEyeSurvivor* Me, float Dt)
{
	static int32 Set = -1, Step = 0, Phase = 0;
	static float T = 0.f;
	static TWeakObjectPtr<AEyeVehicle> V;
	static TWeakObjectPtr<AEyeGiant> G;
	static FVector Home;
	static const TCHAR* Names[8] = { TEXT("terra"), TEXT("pesante"), TEXT("volante"), TEXT("mare"), TEXT("sott"), TEXT("colosso"), TEXT("volapesante"), TEXT("nave") };
	UWorld* W = Me->GetWorld();
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Me);
	Me->bGodMode = true;
	T += Dt;
	if (Set < 0)
	{
		if (T < 12.f || !VW) { return; }
		Set = 1; FParse::Value(FCommandLine::Get(), TEXT("EyeMezziTest="), Set);
		Step = Set == 3 ? 6 : Set == 2 ? 5 : 0; int32 Fq = -1; if (FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fq)) { if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(Me))) { if (TS->GetFaction() != Fq) { TS->SetFaction(Fq); } } }
		Home = Me->GetActorLocation();
		T = 0.f;
	}
	if (Step >= (Set == 3 ? 8 : Set == 2 ? 6 : 5)) { if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: fine")); FPlatformMisc::RequestExit(false); } return; }
	auto Shot = [&](const TCHAR* K) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mezzo%d_%s_%s"), (int32)Me->GetFaction(), Names[Step], K), true, false); };
	const int32 F = (int32)Me->GetFaction();
	switch (Phase)
	{
	case 0:
	{
		FVector At = Home + FVector(1500.f, 0.f, 0.f);
		if (!AEyeVehicle::FindGunshipSpot(Me, Home + FVector(2500.f, 0.f, 0.f), At)) { At.Z = VW->GroundZ(At); UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: nessun posto piano")); }
		if (Step == 5) { G = AEyeGiant::SpawnAt(W, At, 0.f, F); if (G.IsValid()) { G->DebugPilot(Me); } }
		else
		{
			V = Step == 6 ? AEyeVehicle::SpawnGunship(W, F, At, 0.f, true) : Step == 7 ? AEyeVehicle::SpawnNaval(W, EEyeVehicleKind::Boat, F, At, 0.f, true) : Step == 2 ? AEyeVehicle::SpawnGunship(W, F, At, 0.f) : Step >= 3 ? AEyeVehicle::SpawnNaval(W, Step == 3 ? EEyeVehicleKind::Boat : EEyeVehicleKind::Sub, F, At, 0.f) : AEyeVehicle::Spawn(W, Step == 0 ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank, At, 0.f);
			if (V.IsValid() && Step < 2) { V->SetFactionLook(F); }
			if (V.IsValid() && Step >= 3 && Step != 6) { V->DebugPlace(At + FVector(0.f, 0.f, Step == 7 ? 340.f : 0.f)); }
			if (V.IsValid()) { V->Enter(Me); if (V->IsThirdView()) { V->ToggleView(Me); } }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: %s, guida %d"), Names[Step], Me->IsRiding() ? 1 : 0);
		Phase = 1; T = 0.f;
		break;
	}
	case 1:   // prima persona
		Me->SetView(Step == 1 ? 25.f : 0.f, Step == 5 ? -15.f : -5.f);
		if (V.IsValid() && Step < 2) { V->SetScripted(Step == 1 ? 0.6f : 0.25f, Step == 1 ? 0.5f : 0.f); }
		if (T > 3.f) { if (V.IsValid()) { V->DebugFire(false); } Phase = 2; T = 0.f; }
		break;
	case 2:
		if (T > 0.1f)
		{
			Shot(TEXT("prima"));
			Phase = 6; T = 0.f;
		}
		break;
	case 6:
		if (T > 0.3f)
		{
			if (V.IsValid())
			{
				V->ToggleView(Me);
				// una botta sul fianco sinistro
				FHitResult H; H.ImpactPoint = V->GetActorTransform().TransformPosition(FVector(0.f, -160.f, 90.f));
				V->TakeDamage(Step < 2 ? 150.f : 900.f, FPointDamageEvent(100.f, H, FVector::RightVector, nullptr), nullptr, nullptr);
			}
			if (Step == 5) { AEyeGiant::DebugThird(true); }
			Phase = 3; T = 0.f;
		}
		break;
	case 3:   // terza persona
		if (T > 2.2f) { if (V.IsValid()) { V->DebugFire(Step == 2); } Phase = 4; T = 0.f; }
		break;
	case 4:
		if (T > 0.1f)
		{
			const FVector Cam = Me->GetEye();
			const FVector Ref = V.IsValid() ? V->GetActorLocation() : (G.IsValid() ? G->GetActorLocation() : Cam);
			UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: %s da fuori, telecamera a %.1f m, vita %.2f"), Names[Step], FVector::Dist(Cam, Ref) / 100.f, V.IsValid() ? V->GetHealth01() : 1.f);
			Shot(TEXT("terza"));
			Phase = 5; T = 0.f;
		}
		break;
	default:
		if (T > 0.6f)
		{
			if (V.IsValid()) { V->Exit(); V->Destroy(); }
			V = nullptr;
			UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: sceso, telecamera a %.1f m dai piedi"), FVector::Dist(Me->GetEye(), Me->GetActorLocation()) / 100.f);
			++Step; Phase = 0; T = 0.f;
		}
		break;
	}
}

// (Claude di Manu) -EyePostiTest -EyeFz=n: chi e' di quella fazione al volante e da passeggero di ogni veicolo, fotografato da vicino.
// Foto Posto<fazione>_<veicolo>_<vista>. Circa 40 s.
extern int32 GEyeSeatTest;
void EyeSeatTest(AEyeSurvivor* Me, float Dt)
{
	static int32 Step = -1, Phase = 0, Fz = 0;
	static float T = 0.f;
	static TWeakObjectPtr<AEyeVehicle> V;
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Home;
	static const TCHAR* Names[5] = { TEXT("terra"), TEXT("sott"), TEXT("pesante"), TEXT("volante"), TEXT("mare") };
	UWorld* W = Me->GetWorld();
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Me);
	Me->bGodMode = true;
	GEyeSeatTest = 1;
	T += Dt;
	if (Step < 0)
	{
		FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz);
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(Me))) { if (TS->GetFaction() != Fz) { TS->SetFaction(Fz); } }
		if (T < 14.f || !VW) { return; }
		Home = Me->GetActorLocation(); Step = 0; T = 0.f;
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(50.f);
		UPointLightComponent* L = NewObject<UPointLightComponent>(Cam.Get());
		L->SetupAttachment(Cam->GetRootComponent()); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(40.f); L->SetAttenuationRadius(1500.f); L->SetCastShadows(false); L->RegisterComponent();
	}
	if (Step >= 5) { if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyePostiTest: fine")); FPlatformMisc::RequestExit(false); T = -99.f; } return; }
	if (V.IsValid() && Cam.IsValid())
	{
		const int32 S = Phase >= 3 ? 1 : 0;
		FTransform H; uint8 K; float Sc;
		if (V->RiderSeat(S, Fz, false, H, K, Sc))
		{
			const FTransform X = V->GetActorTransform();
			const FVector At = H.GetLocation() + FVector(0, 0, 14.f), Way = Phase == 1 ? FVector(330.f, -230.f, 110.f) : (Phase == 2 ? FVector(20.f, -400.f, 60.f) : (Step == 3 ? FVector(120.f, 420.f, 60.f) : FVector(300.f, 260.f, 130.f)));
			const FVector From = At + X.TransformVectorNoScale(Way);
			Cam->SetActorLocationAndRotation(From, (At - From).Rotation());
		}
		if (APlayerController* PC = W->GetFirstPlayerController()) { PC->SetViewTarget(Cam.Get()); if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; } }
		Me->SetView(V->GetActorRotation().Yaw + (Phase == 2 ? 25.f : 0.f), -4.f);
	}
	auto Shot = [&](const TCHAR* K) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Posto%d_%s_%s"), Fz, Names[Step], K), false, false); };
	switch (Phase)
	{
	case 0:
	{
		FVector At = Home + FVector(1500.f, 0.f, 0.f);
		if (!AEyeVehicle::FindGunshipSpot(Me, Home + FVector(2500.f, 0.f, 0.f), At)) { At.Z = VW->GroundZ(At); }
		if (Step == 3) { V = AEyeVehicle::SpawnGunship(W, Fz, At, 0.f); }
		else if (Step == 4) { V = AEyeVehicle::SpawnNaval(W, EEyeVehicleKind::Boat, Fz, At, 0.f); }
		else if (Step == 1) { V = AEyeVehicle::SpawnNaval(W, EEyeVehicleKind::Sub, Fz, At, 0.f); }
		else { V = AEyeVehicle::Spawn(W, Step == 0 ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank, At, 0.f); }
		if (V.IsValid()) { V->Enter(Me); }
		Phase = 1; T = 0.f;
		break;
	}
	case 1: if (T > 3.f) { Shot(TEXT("davanti")); Phase = 11; T = 0.f; } break;
	case 11: if (T > 0.15f) { Phase = 2; T = 0.f; } break;
	case 2: if (T > 0.8f) { Shot(TEXT("lato")); Phase = 12; T = 0.f; } break;
	case 12: if (T > 0.15f) { if (V.IsValid()) { V->Exit(); Me->SetPassenger(V.Get(), 1); } Phase = 3; T = 0.f; } break;
	case 3: if (T > 1.2f) { Shot(TEXT("passeggero")); Phase = 13; T = 0.f; } break;
	default:
		if (T > 0.3f) { Me->SetPassenger(nullptr, 0); if (V.IsValid()) { V->Destroy(); } V = nullptr; ++Step; Phase = 0; T = 0.f; }
		break;
	}
}
