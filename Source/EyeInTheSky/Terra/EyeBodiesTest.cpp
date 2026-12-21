// EYE IN THE SKY - (Claude di Manu) PROVA DEI CORPI NUOVI (-EyeCorpiTest): davanti al giocatore quattro file di soldati
// (rossi, Fedeli, Fnord, predoni: tutti i tipi), tre corpi del giocatore (rosso, oro, Fnord) e foto da vicino e da lontano.
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Net/EyeAvatar.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void EyeBodiesTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, ShotT = 0.f, FpsT = 0.f;
	static int32 Step = -1, Frames = 0;
	static FVector P, F, R;
	static TWeakObjectPtr<ACameraActor> Cam;
	static FEyeAvatar Av[3];
	static TWeakObjectPtr<AActor> AvActor[3];
	static TWeakObjectPtr<AEyeTerraEnemy> Near[5];
	T += Dt;
	if (Step >= 99 || !Me) { return; }
	UWorld* W = Ctx->GetWorld();
	if (Step == -1)
	{
		if (T < 14.f) { return; }
		AEyeHorde* H = AEyeHorde::Get(Ctx, true);
		if (!H) { return; }
		P = Me->GetActorLocation() - FVector(0, 0, 90.f);
		F = FRotator(0.f, Me->GetActorRotation().Yaw, 0.f).Vector(); R = FVector::CrossProduct(FVector::UpVector, F);
		static const uint8 Kinds[7] = { EyeHordeKind::Rifle, EyeHordeKind::Heavy, EyeHordeKind::Rocket, EyeHordeKind::Sniper, EyeHordeKind::Officer, EyeHordeKind::Banner, EyeHordeKind::Worker };
		int32 N = 0;
		for (int32 s = 0; s < 4; ++s)
		{
			for (int32 k = 0; k < 7; ++k) { N += H->DebugUnit((uint8)s, Kinds[k], P + F * (900.f + s * 450.f) + R * (k - 3) * 120.f) >= 0 ? 1 : 0; }
		}
		// i corpi del giocatore, a sinistra vicino
		for (int32 a = 0; a < 3; ++a)
		{
			FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AActor* A = W->SpawnActor<AActor>(AActor::StaticClass(), FTransform(F.Rotation() + FRotator(0, 180.f, 0), P + F * 500.f - R * (380.f + a * 130.f)), SP);
			if (!A) { continue; }
			USceneComponent* Root = NewObject<USceneComponent>(A, TEXT("Root"));
			A->SetRootComponent(Root); Root->RegisterComponent();
			A->SetActorLocationAndRotation(P + F * 500.f - R * (380.f + a * 130.f), (F * -1.f).Rotation());
			Av[a].Build(A, Root, a);
			AvActor[a] = A;
		}
		// i soldati VICINI (quelli veri, che si possono fare a pezzi): rosso, Fedele, Fnord, rosso senza braccio, rosso grosso
		if (AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx))
		{
			for (int32 e = 0; e < 5; ++e)
			{
				const FVector At = P + F * 500.f + R * (220.f + e * 150.f) + FVector(0, 0, 4.f);
				AEyeTerraEnemy* E = D->SpawnEnemy(e == 4 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, At);
				if (!E) { continue; }
				E->MakeSoldier(e < 3 ? e : 0, false);
				E->SetPost(At, (F * -1.f).Rotation().Yaw, false);
				E->SetActorRotation((F * -1.f).Rotation());
				if (e == 3) { E->DebugTearArm(); }
				Near[e] = E;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: %d soldati, giocatore a %s"), N, *P.ToString());
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(60.f); }
		Step = 0; ShotT = 0.f;
		return;
	}
	for (int32 a = 0; a < 3; ++a)
	{
		if (!AvActor[a].IsValid()) { continue; }
		FEyeAvatarIn In; In.Gun = a == 0 ? 1 : (a == 1 ? 2 : 4); In.Speed = (Step % 2) ? 300.f : 0.f; In.Pitch = 5.f;
		Av[a].Tick(Dt, In);
	}
	// le inquadrature: 0 tutti da lontano, 1-4 ogni fila da vicino, 5 i corpi del giocatore, 6 da 40 m, 7 da 90 m
	struct FShot { FVector From, At; const TCHAR* Name; };
	auto Row = [](int32 s) { return P + F * (900.f + s * 450.f); };
	const FShot Shots[9] = {
		{ P + F * 60.f + R * 520.f + FVector(0, 0, 170.f), P + F * 500.f + R * 520.f + FVector(0, 0, 90.f), TEXT("vicini") },
		{ P - F * 150.f + FVector(0, 0, 420.f), P + F * 1500.f, TEXT("tutti") },
		{ Row(0) - F * 420.f + FVector(0, 0, 160.f), Row(0) + FVector(0, 0, 110.f), TEXT("rossi") },
		{ Row(1) - F * 420.f + FVector(0, 0, 160.f), Row(1) + FVector(0, 0, 110.f), TEXT("fedeli") },
		{ Row(2) - F * 420.f + FVector(0, 0, 160.f), Row(2) + FVector(0, 0, 80.f), TEXT("fnord") },
		{ Row(3) - F * 420.f + FVector(0, 0, 160.f), Row(3) + FVector(0, 0, 110.f), TEXT("predoni") },
		{ P + F * 120.f - R * 510.f + FVector(0, 0, 150.f), P + F * 500.f - R * 510.f + FVector(0, 0, 110.f), TEXT("giocatore") },
		{ P - F * 3200.f + FVector(0, 0, 700.f), P + F * 1500.f, TEXT("40m") },
		{ P - F * 8000.f + FVector(0, 0, 1500.f), P + F * 1500.f, TEXT("90m") } };
	ShotT += Dt; FpsT += Dt; ++Frames;
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid())
	{
		const FShot& S = Shots[FMath::Min(Step, 8)];
		Cam->SetActorLocationAndRotation(S.From, (S.At - S.From).Rotation());
		PC->SetViewTarget(Cam.Get());
	}
	if (ShotT > 2.5f)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Corpi_%d_%s"), Step, Shots[FMath::Min(Step, 8)].Name), false, false);
		UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: foto %d %s, %.1f FPS"), Step, Shots[FMath::Min(Step, 8)].Name, Frames / FMath::Max(FpsT, 0.01f));
		for (int32 e = 0; e < 5; ++e) { if (Near[e].IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: vicino %d a %s, modelli %d"), e, *(Near[e]->GetActorLocation() - P).ToString(), Near[e]->DebugModels()); } }
		ShotT = 0.f; FpsT = 0.f; Frames = 0;
		if (++Step >= 9) { Step = 99; FGenericPlatformMisc::RequestExit(false); }
	}
}
