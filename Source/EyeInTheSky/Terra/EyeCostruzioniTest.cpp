// EYE IN THE SKY - (Claude di Simo) -EyeCostruzioniTest (circa 35 s): i pezzi della base coi modelli nuovi, le torrette nelle tre fazioni,
// se sono solidi, e letto, cassa e torretta rotti e riparati. Non salva niente.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

void AEyeTerraBase::CostruzioniTest(float Dt)
{
	static float T = 0.f;
	static int32 Step = 0, First = 0;
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Base, Fwd, Right;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W) { return; }
	T += Dt;
	auto Ground = [W](FVector P) { P.Z = W->GroundZ(P); return P; };
	const float Yaw = (-Fwd).Rotation().Yaw;
	if (Step == 0)
	{
		if (T < 12.f) { return; }
		Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
		Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		Base = Me->GetActorLocation() + Fwd * 1100.f;
		First = Objects.Num();
		const float Y0 = (-Fwd).Rotation().Yaw;
		const int32 What[8] = { EyeItems::B_Turret, EyeItems::B_HeavyTurret, EyeItems::B_Searchlight, EyeItems::B_Wire, EyeItems::B_Chest, EyeItems::B_Bed, EyeItems::B_Campfire, EyeItems::B_Turret };
		for (int32 i = 0; i < 8; ++i) { PlaceFree(What[i], Ground(Base + Right * ((i % 4) * 300.f - 450.f) - Fwd * ((i / 4) * 330.f)), Y0 + (i == 5 ? 60.f : (i == 4 ? 30.f : 0.f))); }
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		int32 Empty = 0;
		for (int32 i = First; i < Objects.Num(); ++i)
		{
			TArray<USceneComponent*> Ch;
			Objects[i].Root->GetChildrenComponents(true, Ch);
			for (USceneComponent* C : Ch) { if (const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) { Empty += M->GetStaticMesh() ? 0 : 1; } }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeCostruzioniTest: messi %d pezzi, modelli mancanti %d"), Objects.Num() - First, Empty);
		Step = 1;
		return;
	}
	if (!Cam.IsValid()) { return; }
	const FVector Mid = Base - Fwd * 160.f + FVector(0, 0, 60.f);
	const FVector From = Mid - Fwd * 780.f + Right * 160.f + FVector(0, 0, 330.f);
	Cam->SetActorLocationAndRotation(From, (Mid - From).Rotation());
	if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); }
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCos_%s"), Name), true, false); };
	if (Step >= 1 && Step <= 3)
	{
		// le tre fazioni: le torrette devono cambiare da sole
		ShipFac = Step - 1;
		static const TCHAR* N[3] = { TEXT("rossi"), TEXT("oro"), TEXT("verdi") };
		if (T > 12.f + Step * 3.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCostruzioniTest: %s, fazione %d, torretta vestita %d"), N[Step - 1], GetShipFaction(), Objects[First].LookFac);
			Shot(N[Step - 1]);
			++Step;
		}
	}
	else if (Step == 4 && T > 22.5f)
	{
		for (int32 i = First; i < Objects.Num(); ++i)
		{
			FVector C = Objects[i].Pos + FVector(12.f, 5.f, 45.f);
			const FVector C0 = C;
			const bool bHit = EyeSolid::PushOut(Me, C, 40.f);
			UE_LOG(LogTemp, Display, TEXT("EyeCostruzioniTest: pezzo %d solido %d (spinto di %.0f cm)"), Objects[i].Type, bHit ? 1 : 0, FVector::Dist(C, C0));
		}
		for (int32 i = First; i < Objects.Num(); ++i) { BlastObjects(Objects[i].Pos, 100.f, 900.f); }
		int32 Br = 0;
		for (int32 i = First; i < Objects.Num(); ++i) { Br += Objects[i].bBroken ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeCostruzioniTest: rotti %d di %d"), Br, Objects.Num() - First);
		Step = 5;
	}
	else if (Step == 5 && T > 25.f)
	{
		Shot(TEXT("rotti"));
		Step = 6;
	}
	else if (Step == 6 && T > 26.f)
	{
		int32 Br = 0;
		for (int32 i = First; i < Objects.Num(); ++i) { RepairObject(Objects[i]); Br += Objects[i].bBroken ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeCostruzioniTest: dopo la riparazione rotti %d"), Br);
		FPlatformMisc::RequestExit(false);
		Step = 7;
	}
}
