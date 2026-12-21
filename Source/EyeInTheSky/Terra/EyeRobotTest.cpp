// EYE IN THE SKY - (Claude di Simo) -EyeRobotTest: i tre gundam (rossi, oro, verdi) e il gigante con i pezzi dei disegni
// (Terra/EyeRobotParts.h): una foto per ognuno, poi si spara ai pezzi e devono saltare e cadere. Si chiude da solo.
#include "Terra/EyeRobotParts.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Engine/World.h"

void EyeRobotTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static TWeakObjectPtr<AEyeVehicle> Mech[3];
	static TWeakObjectPtr<AEyeGiant> Giant;
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Base, Fwd, Right;
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || !Me) { return; }
	T += Dt;
	APlayerController* PC = W->GetFirstPlayerController();
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
	auto Ground = [VW](FVector P) { if (VW) { P.Z = VW->GroundZ(P); } return P; };
	if (Step == 0 && T > 8.f)
	{
		Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
		Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		Base = Me->GetActorLocation() + Fwd * 3000.f;
		const float Yaw = (-Fwd).Rotation().Yaw;
		for (int32 f = 0; f < 3; ++f) { Mech[f] = AEyeVehicle::SpawnMech(W, f, Ground(Base + Right * (f - 1) * 2200.f), Yaw); }
		Giant = AEyeGiant::SpawnAt(W, Ground(Base + Fwd * 9000.f), Yaw);
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (PC) { PC->DisableInput(PC); }
		for (int32 f = 0; f < 3; ++f) { UE_LOG(LogTemp, Display, TEXT("EyeRobotTest: gundam %d pezzi %d"), f, Mech[f].IsValid() ? Mech[f]->Robot.Parts.Num() : -1); }
		UE_LOG(LogTemp, Display, TEXT("EyeRobotTest: gigante pezzi %d"), Giant.IsValid() ? Giant->Robot.Parts.Num() : -1);
		Step = 1;
		return;
	}
	if (Step == 0 || !Cam.IsValid()) { return; }
	auto Look = [&](const FVector& From, const FVector& At) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC && PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } };
	auto Shot = [&](const TCHAR* Name, float When) { if (T > When) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeRobot_%s"), Name), true, false); ++Step; } };
	// 1..3: i gundam da davanti (un po' di lato); 4: il gigante; 5: si spara ai pezzi; 6: la foto dei pezzi che cadono
	if (Step >= 1 && Step <= 3)
	{
		AEyeVehicle* V = Mech[Step - 1].Get();
		if (!V) { ++Step; return; }
		V->Speed = 330.f;   // cammina verso il giocatore: la foto lo prende a meta' passo
		const FVector P = V->GetActorLocation() + FVector(0, 0, 520.f);
		Look(P - Fwd * 1500.f + Right * 1300.f + FVector(0, 0, 100.f), P);
		static const TCHAR* N[3] = { TEXT("gundam_rossi"), TEXT("gundam_oro"), TEXT("gundam_verdi") };
		Shot(N[Step - 1], 10.f + Step * 3.f);
	}
	else if (Step == 4)
	{
		AEyeGiant* G = Giant.Get();
		if (!G) { ++Step; return; }
		const FVector P = G->GetActorLocation() + FVector(0, 0, 2600.f);
		Look(P - Fwd * 7500.f + Right * 3500.f + FVector(0, 0, 800.f), P);
		Shot(TEXT("gigante"), 24.f);
	}
	else if (Step == 5 && T > 26.f)
	{
		for (int32 f = 0; f < 3; ++f)
		{
			AEyeVehicle* V = Mech[f].Get();
			if (!V) { continue; }
			const int32 Before = EyeRobot::Alive(V->Robot);
			for (int32 i = 0; i < V->Robot.Parts.Num(); i += 2) { if (V->Robot.Parts[i].C) { EyeRobot::Hit(V->Robot, V->Robot.Parts[i].C->Bounds.Origin, 50.f, 100.f); } }
			UE_LOG(LogTemp, Display, TEXT("EyeRobotTest: gundam %d pezzi vivi %d -> %d"), f, Before, EyeRobot::Alive(V->Robot));
		}
		if (AEyeGiant* G = Giant.Get())
		{
			const int32 Before = EyeRobot::Alive(G->Robot);
			if (G->Robot.Parts.Num() > 0 && G->Robot.Parts[0].C) { G->Blast(G->Robot.Parts[0].C->Bounds.Origin, 900.f, nullptr); G->Blast(G->Robot.Parts[0].C->Bounds.Origin, 900.f, nullptr); }
			UE_LOG(LogTemp, Display, TEXT("EyeRobotTest: gigante pezzi vivi %d -> %d"), Before, EyeRobot::Alive(G->Robot));
		}
		++Step;
	}
	else if (Step == 6)
	{
		if (AEyeVehicle* V = Mech[1].Get())
		{
			const FVector P = V->GetActorLocation() + FVector(0, 0, 400.f);
			Look(P - Fwd * 2600.f + Right * 1200.f + FVector(0, 0, 300.f), P);
		}
		Shot(TEXT("gundam_oro_rotto"), 27.2f);
	}
	else if (Step == 7 && T > 31.f)
	{
		for (int32 f = 0; f < 3; ++f) { if (Mech[f].IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeRobotTest: gundam %d maschera %u"), f, Mech[f]->RobotGone); } }
		FPlatformMisc::RequestExit(false);
	}
}

// (Claude di Simo) -EyeCarriTest: un carro e una jeep per fazione (esercito della fazione), una foto per carro, una delle jeep,
// poi si spara ai pezzi in piu' (ali, anelli, cannoni sospesi, zampe). Si chiude da solo.
#include "Terra/EyeTerraEnemy.h"
void EyeCarTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static TWeakObjectPtr<AEyeVehicle> Car[6];
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Fwd, Right;
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || !Me) { return; }
	T += Dt;
	APlayerController* PC = W->GetFirstPlayerController();
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
	auto Ground = [VW](FVector P) { if (VW) { P.Z = VW->GroundZ(P); } return P; };
	if (Step == 0 && T > 8.f)
	{
		Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
		Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		const FVector Base = Me->GetActorLocation() + Fwd * 7000.f;
		const float Yaw = Right.Rotation().Yaw;   // di fianco alla telecamera
		for (int32 f = 0; f < 3; ++f)
		{
			if (AEyeVehicle* V = AEyeVehicle::Spawn(W, EEyeVehicleKind::Tank, Ground(Base + Right * (f - 1) * 1300.f), Yaw)) { V->MakeArmy(EyeTeam::FactionFirst + f, false, V->GetActorLocation(), FLinearColor::White); Car[f] = V; }
			if (AEyeVehicle* V = AEyeVehicle::Spawn(W, EEyeVehicleKind::Jeep, Ground(Base + Fwd * 900.f + Right * (f - 1) * 700.f), Yaw)) { V->MakeArmy(EyeTeam::FactionFirst + f, false, V->GetActorLocation(), FLinearColor::White); Car[3 + f] = V; }
		}
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (PC) { PC->DisableInput(PC); }
		for (int32 f = 0; f < 6; ++f) { UE_LOG(LogTemp, Display, TEXT("EyeCarriTest: veicolo %d pezzi %d"), f, Car[f].IsValid() ? Car[f]->Robot.Parts.Num() : -1); }
		Step = 1;
		return;
	}
	if (Step == 0 || !Cam.IsValid()) { return; }
	auto Look = [&](const FVector& From, const FVector& At) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC && PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } };
	auto Shot = [&](const TCHAR* Name, float When) { if (T > When) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCarri_%s"), Name), true, false); ++Step; } };
	if (Step >= 1 && Step <= 3)
	{
		AEyeVehicle* V = Car[Step - 1].Get();
		if (!V) { ++Step; return; }
		const FVector P = V->GetActorLocation() + FVector(0, 0, 180.f);
		Look(P + V->GetActorForwardVector() * 950.f - Fwd * 750.f + FVector(0, 0, 420.f), P);
		static const TCHAR* N[3] = { TEXT("carro_rossi"), TEXT("carro_oro"), TEXT("carro_verdi") };
		Shot(N[Step - 1], 10.f + Step * 2.5f);
	}
	else if (Step == 4)
	{
		if (AEyeVehicle* V = Car[4].Get())
		{
			const FVector P = V->GetActorLocation() + FVector(0, 0, 100.f);
			Look(P + V->GetActorForwardVector() * 700.f - Fwd * 500.f + FVector(0, 0, 300.f), P);
		}
		Shot(TEXT("jeep"), 21.f);
	}
	else if (Step == 5 && T > 22.f)
	{
		for (int32 f = 0; f < 6; ++f)
		{
			AEyeVehicle* V = Car[f].Get();
			if (!V) { continue; }
			const int32 Before = EyeRobot::Alive(V->Robot);
			for (int32 i = 0; i < V->Robot.Parts.Num(); ++i) { if (V->Robot.Parts[i].C && V->Robot.Parts[i].MaxHP < 1e8f) { EyeRobot::Hit(V->Robot, V->Robot.Parts[i].C->Bounds.Origin, 30.f, 100.f); } }
			UE_LOG(LogTemp, Display, TEXT("EyeCarriTest: veicolo %d pezzi vivi %d -> %d"), f, Before, EyeRobot::Alive(V->Robot));
		}
		++Step;
	}
	else if (Step == 6 && T > 26.f)
	{
		FPlatformMisc::RequestExit(false);
	}
}
