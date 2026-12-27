// EYE IN THE SKY - (Claude di Manu) LE FOTO DELLO SPAZIO: -EyeFotoSpazio.
// L'Occhio visto da terra, poi in orbita: il pianeta di sotto, l'Occhio, tutti i pianeti uno per uno, un viaggio oltre la luce
// guardando meta' e partenza, il pianeta intero da lontano. Foto in Saved/Screenshots/WindowsEditor/Spazio_*.
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Core/EyeMesh.h"
#include "Space/EyePlanetTex.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"
#include "UnrealClient.h"
#include "DynamicRHI.h"

void EyeSpacePhotos(AEyeTerraSpace* S, float Dt)
{
	static float T = 0.f, ST = 0.f;
	static int32 Step = 0, K = 0, Shots = 0, Asked = -1;
	static TWeakObjectPtr<ACameraActor> Cam;
	static const float WarpAt[] = { 0.18f, 0.4f, 0.6f, 0.75f, 0.88f };
	T += Dt; ST += Dt;
	UWorld* W = S->GetWorld();
	APlayerController* PC = W->GetFirstPlayerController();
	AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeTerraBase* Base = AEyeTerraBase::Get(S);
	const AEyeTerraSky* Sky = AEyeTerraSky::Get(S);
	if (!P || !Base || !Sky || Step >= 99) { return; }
	auto Next = [&](int32 N) { Step = N; ST = 0.f; K = 0; Asked = -1; };
	auto Look = [&](const FVector& At, const FVector& Dir, float Fov)
	{
		if (!Cam.IsValid()) { Cam = W->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->bConstrainAspectRatio = false; }
		Cam->SetActorLocationAndRotation(At, Dir.Rotation());
		Cam->GetCameraComponent()->SetFieldOfView(Fov);
		if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); }
	};
	auto Shot = [&](const FString& N) { UE_LOG(LogTemp, Display, TEXT("EyeFotoSpazio: %s, scheda video %.1f ms"), *N, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Spazio_%02d_%s"), Shots++, *N), false, false); };
	// una posa: si mette la camera, si aspetta un attimo, si scatta. Vero quando e' ora della prossima
	auto Pose = [&](const FVector& At, const FVector& Dir, float Fov, const FString& N)
	{
		Look(At, Dir, Fov);
		if (Asked != K && ST > 0.7f) { Shot(N); Asked = K; }
		if (ST > 1.0f) { ++K; ST = 0.f; return true; }
		return false;
	};
	const FVector Out = Base->GetShipCenter() + FVector(0.f, 0.f, 9000.f);
	switch (Step)
	{
	case 0:
		if (T > 22.f) { Next(1); }
		break;
	case 1:
	{
		const FVector Sun = Sky->GetSunDir();
		const FVector At = P->GetActorLocation() + FVector(0.f, 0.f, 2500.f);
		const FVector Flat = FVector(Sun.X, Sun.Y, 0.f).GetSafeNormal();
		if (K == 0) { Pose(At, Sun, 80.f, TEXT("occhio_da_terra")); }
		else if (K == 1) { Pose(At, Sun, 30.f, TEXT("occhio_da_terra_vicino")); }
		else if (K == 2) { Pose(At, (Flat + FVector(0.f, 0.f, FMath::Clamp(Sun.Z, 0.f, 0.35f))).GetSafeNormal(), 100.f, TEXT("citta_e_occhio")); }
		else
		{
			FVector Cab; FRotator R;
			if (Base->GetShipCabin(Cab, R)) { P->Teleport(Cab); }
			Base->DebugLaunch(P);
			Next(2);
		}
		break;
	}
	case 2:
		if (ST > 6.f) { Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, 420000.f - Base->GetShipCenter().Z)); Next(3); }
		break;
	case 3:
	{
		int32 Ready = 0;
		for (bool B : S->BodyHasTex) { Ready += B ? 1 : 0; }
		if ((ST > 3.f && Ready == S->BodyHasTex.Num() && Ready > 0) || ST > 60.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeFotoSpazio: facce pronte %d/%d dopo %.1f s dal via, in orbita %d, spazio libero %d"), Ready, S->BodyHasTex.Num(), T, AEyeTerraSpace::InOrbit(S) ? 1 : 0, S->bFree ? 1 : 0);
			Next(4);
		}
		break;
	}
	case 4:
	{
		FVector C; double R = 0.0;
		const bool bF = AEyeTerraSpace::GetFreeOrbit(S, C, R);
		const FVector Down = bF ? (C - Out).GetSafeNormal() : FVector(0.f, 0.f, -1.f);
		const FVector Side = FVector::CrossProduct(Down, FVector(0.3f, 1.f, 0.1f)).GetSafeNormal();
		const TArray<AEyeTerraSpace::FPlanetMark>& M = S->GetPlanetMarks();
		if (K == 0) { Pose(Out, (Down * 0.9f + Side).GetSafeNormal(), 85.f, TEXT("pianeta_sotto")); }
		else if (K == 1) { Pose(Out, (Down * 0.35f + Side).GetSafeNormal(), 80.f, TEXT("orizzonte")); }
		else if (K == 2) { Pose(Out, Sky->GetSunDir(), 80.f, TEXT("OCCHIO")); }
		else if (K == 3) { Pose(Out, Sky->GetSunDir(), 26.f, TEXT("OCCHIO_vicino")); }
		else if (K - 4 < M.Num())
		{
			const AEyeTerraSpace::FPlanetMark& Q = M[K - 4];
			const float Ang = FMath::RadiansToDegrees(FMath::Atan(Q.Radius / AEyeTerraSpace::PlanetDistance));
			Pose(Out, Q.Dir, FMath::Clamp(Ang * 6.5f, 0.4f, 70.f), FString::Printf(TEXT("p%02d_%s"), Q.Index, *EyeTerra::BodyName(Q.Index).Replace(TEXT(" "), TEXT(""))));
		}
		else { Next(5); }
		break;
	}
	case 5:
		// il viaggio, come nella foto di Manu: verso Aurora (ha gli anelli)
		if (ST < Dt * 1.5f)
		{
			FVector Cab; FRotator R;
			if (Base->GetShipCabin(Cab, R)) { P->Teleport(Base->FlyPoint(Cab)); }
			Base->DebugWarp(14);
		}
		{
			const float F = Base->IsWarping() ? Base->GetWarpTime() / FMath::Max(0.1f, Base->GetWarpLength()) : 1.f;
			const FVector To = S->PlanetBodies.IsValidIndex(14) ? (S->PlanetBodies[14]->GetComponentLocation() - Out).GetSafeNormal() : FVector::ForwardVector;
			// una foto verso il pianeta, una alla nave da fuori (l'onda di luce sulla prua e la scia)
			const FVector Fw = Base->GetShipForward(), Sd = FVector::CrossProduct(FVector::UpVector, Fw).GetSafeNormal();
			const float Rs = Base->GetShipRadius();
			const FVector FromOut = Base->GetShipCenter() + Fw * Rs * (K == 1 ? 2.2f : -2.6f) + Sd * Rs * 2.4f + FVector(0.f, 0.f, Rs * 0.9f);
			if (K % 2) { Look(FromOut, (Base->GetShipCenter() - FromOut).GetSafeNormal(), 70.f); }
			else { Look(Out, To.IsNearlyZero() ? FVector::ForwardVector : To, 80.f); }
			if (K < UE_ARRAY_COUNT(WarpAt) && F > WarpAt[K] && F < 1.f) { Shot(FString::Printf(TEXT("viaggio_%d"), FMath::RoundToInt(F * 100.f))); ++K; }
			if (!Base->IsWarping() && ST > 3.f) { Next(6); }
		}
		break;
	case 6:
		if (ST > 2.f) { Next(7); }
		break;
	case 7:
	{
		FVector C; double R = 0.0;
		const bool bF = AEyeTerraSpace::GetFreeOrbit(S, C, R);
		if (!bF) { C = FVector(Out.X, Out.Y, -3e6f); }
		const FVector Down = (C - Out).GetSafeNormal();
		const FVector Side = FVector::CrossProduct(Down, FVector(0.3f, 1.f, 0.1f)).GetSafeNormal();
		// piu' su si sposta solo la camera: lontana dal pianeta, che resta una sfera vera
		const FVector Far = Out - Down * (float)(R * 2.2);
		if (K == 0) { Pose(Out, (Down * 0.5f + Side).GetSafeNormal(), 85.f, TEXT("arrivo_orizzonte")); }
		else if (K == 1) { Pose(Far, (C - Far).GetSafeNormal(), 70.f, TEXT("arrivo_intero")); }
		else if (K == 2) { Pose(Far + Side * (float)(R * 1.4), (C - Far - Side * (float)(R * 1.4)).GetSafeNormal(), 70.f, TEXT("arrivo_di_lato")); }
		else { UE_LOG(LogTemp, Display, TEXT("EyeFotoSpazio: FINE, %d foto in %.0f s"), Shots, T); Step = 99; FGenericPlatformMisc::RequestExit(false); }
		break;
	}
	}
	if (T > 170.f && Step < 99) { UE_LOG(LogTemp, Display, TEXT("EyeFotoSpazio: tempo scaduto al passo %d"), Step); Step = 99; FGenericPlatformMisc::RequestExit(false); }
}
