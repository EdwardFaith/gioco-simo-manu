// EYE IN THE SKY - (Claude di Manu) PROVA DEL VOLO: la nave-casa esce dall'atmosfera e si guarda giu'.
// -EyeVoloTest=<pianeta> [-EyeVoloY=<metri>]: la nave sale a scalini partendo lontano dal centro della mappa (li' in orbita la Z
// e' negativa: prima la nave risultava dentro la roccia e si disintegrava), poi gira la prua verso il pianeta, torna giu'
// e scrive se e' intera. A ogni quota una foto verso il basso e una verso l'orizzonte.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void EyeFlyTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, StepT = 0.f, Spin = 0.f;
	static int32 Step = -2, Shots = 0, Lost = 0, Frames = 0;
	static float FrameT = 0.f;
	static TWeakObjectPtr<ACameraActor> Cam;
	static const FString Nome = [] { FString N(TEXT("x")); FParse::Value(FCommandLine::Get(), TEXT("EyeVoloNome="), N); return N; }();   // il nome delle foto
	// -EyeVoloQuote=700,1500: solo queste quote (per guardare una cosa sola in fretta)
	static const TArray<float> H = []
	{
		TArray<float> Out;
		FString Q;
		if (FParse::Value(FCommandLine::Get(), TEXT("EyeVoloQuote="), Q, false))
		{
			TArray<FString> L; Q.ParseIntoArray(L, TEXT(","));
			for (const FString& E : L) { Out.Add(FCString::Atof(*E)); }
		}
		if (Out.Num() == 0) { Out = { 90.f, 250.f, 700.f, 1500.f, 2300.f, 2900.f, 4000.f, 9000.f, 30000.f, 120000.f, 6000.f, 1800.f, 400.f }; }
		return Out;
	}();
	T += Dt; StepT += Dt;
	AEyeTerraBase* Base = AEyeTerraBase::Get(Ctx);
	if (!Me || !Base || Step >= 99) { return; }
	int32 Pl = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeVoloTest="), Pl);
	float Y0 = 2600.f; FParse::Value(FCommandLine::Get(), TEXT("EyeVoloY="), Y0);
	if (Step == -2)
	{
		if (T < 12.f) { return; }
		FVector Cab; FRotator Look;
		if (!Base->GetShipCabin(Cab, Look)) { if (T > 40.f) { UE_LOG(LogTemp, Display, TEXT("EyeVoloTest: nessuna nave-casa")); Step = 99; FGenericPlatformMisc::RequestExit(false); } return; }
		Me->Teleport(Cab);
		Base->DebugLaunch(Me);
		Step = -1; StepT = 0.f;
		return;
	}
	if (Step == -1)
	{
		if (StepT < 4.f) { return; }
		Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(EyeTerra::PlanetCenterX(Pl) + 40000.f, Y0 * 100.f, 30000.f) - Base->GetShipCenter());
		Step = 0; StepT = 0.f;
		return;
	}
	if (!Base->IsFlying() || Base->IsWrecking())
	{
		if (++Lost == 1) { UE_LOG(LogTemp, Display, TEXT("EyeVoloTest: NAVE ROTTA allo scalino %d (in volo %d, cade %d)"), Step, Base->IsFlying() ? 1 : 0, Base->IsWrecking() ? 1 : 0); FScreenshotRequest::RequestScreenshot(TEXT("Volo_rotta"), true, false); }
		if (Lost > 90) { Step = 99; FGenericPlatformMisc::RequestExit(false); }
		return;
	}
	// la nave sta a questa quota, e gira piano su se stessa col muso in giu' e in su
	FVector C = Base->GetShipCenter(), Up = FVector::UpVector, FC;
	double FR = 0.0;
	if (AEyeTerraSpace::GetFreeOrbit(Ctx, FC, FR)) { Up = (C - FC).GetSafeNormal(); }
	const float Alt = AEyeTerraSpace::AltitudeOf(Ctx, C);
	const float Want = H[FMath::Min(Step, H.Num() - 1)] * 100.f;
	Base->DebugSetShipOffset(Base->GetShipOffset() + Up * (Want - Alt) * FMath::Min(1.f, Dt * 3.f));
	C = Base->GetShipCenter();
	APlayerController* PC = Ctx->GetWorld()->GetFirstPlayerController();
	if (!Cam.IsValid())
	{
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = Ctx->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(90.f); }
	}
	const FVector Side = FVector::CrossProduct(Up, FMath::Abs(Up.X) < 0.9f ? FVector::ForwardVector : FVector::RightVector).GetSafeNormal();
	const FVector Fwd = FVector::CrossProduct(Side, Up);
	const float P = Shots == 0 ? (Want > 2000000.f ? -78.f : -42.f) : -9.f;   // da lontano si guarda dritto il pianeta
	const FVector Dir = Fwd * FMath::Cos(FMath::DegreesToRadians(P)) + Up * FMath::Sin(FMath::DegreesToRadians(P));
	if (Cam.IsValid() && PC)
	{
		Cam->SetActorLocationAndRotation(C - Up * 3500.f + Fwd * 3000.f, FRotationMatrix::MakeFromXZ(Dir, Up).Rotator());
		PC->SetViewTarget(Cam.Get());
	}
	if (StepT > 3.f) { ++Frames; FrameT += Dt; }
	const float Wait = Step == 0 ? 16.f : 5.5f;
	if (Shots == 0 && StepT > Wait)
	{
		Shots = 1;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Volo_%s_%02d_%05dm_giu"), *Nome, Step, (int32)H[Step]), false, false);
		UE_LOG(LogTemp, Display, TEXT("EyeVoloTest: scalino %d, quota %.0f m, Z %.0f m, scafo %.0f, orbita %d, libero %d, %.1f FPS"), Step, Alt / 100.f, C.Z / 100.f, Base->GetShipHull(), AEyeTerraSpace::InOrbit(Ctx) ? 1 : 0, FR > 0.0 ? 1 : 0, Frames / FMath::Max(FrameT, 0.01f));
	}
	if (Shots == 1 && StepT > Wait + 0.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Volo_%s_%02d_%05dm_oriz"), *Nome, Step, (int32)H[Step]), false, false); Shots = 2; }
	if (Shots == 2 && StepT > Wait + 0.8f)
	{
		Shots = 0; StepT = 0.f; Frames = 0; FrameT = 0.f;
		if (++Step >= H.Num()) { UE_LOG(LogTemp, Display, TEXT("EyeVoloTest: fine, nave intera (scafo %.0f)"), Base->GetShipHull()); Step = 99; FGenericPlatformMisc::RequestExit(false); }
	}
}
