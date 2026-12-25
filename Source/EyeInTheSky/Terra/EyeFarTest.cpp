// (Claude di Simo) -EyeLontanoTest: gli stessi corpi e lo stesso mezzo, nel cielo, con lo stesso ritaglio (lo zoom) da 5 a 150 metri:
// se un modello cambia colore con la distanza si vede subito (foto Lontano_*).
#include "Terra/EyeSurvivor.h"
#include "Net/EyeAvatar.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void EyeFarTest(AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = -1;
	static FEyeAvatar Av[3];
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector P;
	UWorld* W = Me->GetWorld();
	T += Dt;
	Me->bGodMode = true;
	if (Step == -1)
	{
		if (T < 14.f) { return; }
		P = Me->GetActorLocation() + FVector(0.f, 0.f, 4500.f);
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 a = 0; a < 4; ++a)
		{
			AActor* A = W->SpawnActor<AActor>(AActor::StaticClass(), FTransform(P), SP);
			USceneComponent* Root = NewObject<USceneComponent>(A, TEXT("Root"));
			A->SetRootComponent(Root); Root->RegisterComponent();
			A->SetActorLocationAndRotation(P + FVector(0.f, (a - 1.5f) * 190.f, 0.f), FRotator(0.f, 180.f, 0.f));
			if (a < 3) { Av[a].Build(A, Root, a); continue; }
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_VOL_V_Capsula.SM_VOL_V_Capsula")))
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
				C->SetupAttachment(Root);
				C->SetStaticMesh(M);
				C->SetMaterial(0, EyeAssets::Material(TEXT("M_CorpoVero")));
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetRelativeScale3D(FVector(180.f / FMath::Max(1.0, M->GetBounds().SphereRadius * 2.0)));
				C->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
				C->RegisterComponent();
			}
		}
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
		Step = 0; T = 0.f;
		return;
	}
	for (int32 a = 0; a < 3; ++a) { FEyeAvatarIn In; In.Gun = 1; Av[a].Tick(Dt, In); }
	static const float Dist[] = { 600.f, 1400.f, 2500.f, 6000.f, 10000.f, 15000.f };
	if (Step >= UE_ARRAY_COUNT(Dist)) { return; }
	const float D = Dist[Step];
	const FVector At = P + FVector(0.f, 0.f, 95.f);
	const bool bZoom = !FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaZoom"));
	Cam->SetActorLocationAndRotation(At - FVector(D, 0.f, 0.f), FRotator::ZeroRotator);
	Cam->GetCameraComponent()->SetFieldOfView(bZoom ? FMath::RadiansToDegrees(2.f * FMath::Atan(420.f / D)) : 90.f);
	if (APlayerController* PC = W->GetFirstPlayerController()) { PC->SetViewTarget(Cam.Get()); }
	if (T < 4.f) { return; }
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%d_%.0fm"), bZoom ? TEXT("Lontano") : TEXT("LontanoVero"), Step, D / 100.f), false, false);
	T = 0.f;
	if (++Step >= UE_ARRAY_COUNT(Dist)) { UE_LOG(LogTemp, Display, TEXT("EyeLontanoTest: fine")); FPlatformMisc::RequestExit(false); }
}
