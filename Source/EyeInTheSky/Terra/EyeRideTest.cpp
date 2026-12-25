// (Claude di Simo) -EyeMezziTest=1 (jeep, auto, carro) o =2 (gundam, cannoniera, colosso): si sale, si guarda in prima e in terza
// persona, si spara e si prende un colpo su un fianco. Foto Mezzo_<nome>_<vista>: camera, sagoma, armi.
#include "Terra/EyeSurvivor.h"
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
	static const TCHAR* Names[6] = { TEXT("jeep"), TEXT("auto"), TEXT("carro"), TEXT("gundam"), TEXT("cannoniera"), TEXT("colosso") };
	UWorld* W = Me->GetWorld();
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Me);
	Me->bGodMode = true;
	T += Dt;
	if (Set < 0)
	{
		if (T < 12.f || !VW) { return; }
		Set = 1; FParse::Value(FCommandLine::Get(), TEXT("EyeMezziTest="), Set);
		Step = Set == 2 ? 3 : 0;
		Home = Me->GetActorLocation();
		T = 0.f;
	}
	if (Step >= (Set == 2 ? 6 : 3)) { if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: fine")); FPlatformMisc::RequestExit(false); } return; }
	auto Shot = [&](const TCHAR* K) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mezzo_%d_%s_%s"), Step, Names[Step], K), true, false); };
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
			V = Step == 3 ? AEyeVehicle::SpawnMech(W, F, At, 0.f) : Step == 4 ? AEyeVehicle::SpawnGunship(W, F, At, 0.f) : AEyeVehicle::Spawn(W, Step == 0 ? EEyeVehicleKind::Jeep : Step == 1 ? EEyeVehicleKind::Sedan : EEyeVehicleKind::Tank, At, 0.f);
			if (V.IsValid()) { V->Enter(Me); if (V->IsThirdView()) { V->ToggleView(Me); } }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeMezziTest: %s, guida %d"), Names[Step], Me->IsRiding() ? 1 : 0);
		Phase = 1; T = 0.f;
		break;
	}
	case 1:   // prima persona
		Me->SetView(Step == 2 ? 25.f : 0.f, Step == 5 ? -15.f : -5.f);
		if (V.IsValid() && Step != 4) { V->SetScripted(0.25f, 0.f); }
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
		if (T > 2.2f) { if (V.IsValid()) { V->DebugFire(Step == 4); } Phase = 4; T = 0.f; }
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
