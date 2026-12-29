// EYE IN THE SKY - (Claude di Manu) PROVA DEI CORPI NUOVI (-EyeCorpiTest): davanti al giocatore quattro file di soldati
// (rossi, Fedeli, Fnord, predoni: tutti i tipi), tre corpi del giocatore (rosso, oro, Fnord) e foto da vicino e da lontano.
#include "Components/InstancedStaticMeshComponent.h"
#include "Terra/EyeHorde.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif
#include "CollisionQueryParams.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Engine/DamageEvents.h"
#include "Net/EyeAvatar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "UObject/UObjectIterator.h"
#include "Terra/EyeTerraGen.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "EngineUtils.h"
#include "DynamicRHI.h"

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
		static const bool bQuiet = FParse::Param(FCommandLine::Get(), TEXT("EyeMargherite"));
		static bool bMoved = false;
		if (bQuiet && T > 9.f && !bMoved)
		{
			// i banditi in posa: un prato piano lontano dalla capitale, se no i soldati li fanno a pezzi
			bMoved = true;
			if (AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(Ctx))
			{
				FVector Best = Me->GetActorLocation();
				float Flat = 1e9f;
				for (int32 k = 0; k < 160 && Flat > 60.f; ++k)
				{
					const FVector Q = Me->GetActorLocation() + FRotator(0.f, k * 137.5f, 0.f).Vector() * (70000.f + k * 900.f);
					float Lo = 1e9f, Hi = -1e9f;
					for (int32 y = -2; y <= 2; ++y) for (int32 x = -2; x <= 2; ++x) { const float Z = Vw->GroundZ(Q + FVector(x * 400.f, y * 400.f, 0.f)); Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z); }
					if (Lo > EyeTerra::WaterLevel * EyeTerra::VoxelSize + 200.f && Hi - Lo < Flat) { Flat = Hi - Lo; Best = FVector(Q.X, Q.Y, Hi); }
				}
				Me->Teleport(Best + FVector(0.f, 0.f, 120.f));
				UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: in posa a %s, dislivello %.0f cm"), *Best.ToString(), Flat);
			}
		}
		if (T < (bQuiet ? 24.f : 14.f)) { return; }
		AEyeHorde* H = AEyeHorde::Get(Ctx, true);
		if (!H) { return; }
		if (bQuiet)
		{
			// col sole alle spalle di chi fotografa, e senza scritte
			for (TObjectIterator<UDirectionalLightComponent> It; It; ++It) { if (It->GetWorld() == W && It->IsVisible()) { Me->SetView(It->GetForwardVector().Rotation().Yaw, 0.f); Me->SetActorRotation(FRotator(0.f, It->GetForwardVector().Rotation().Yaw, 0.f)); break; } }
			if (APlayerController* Pc = W->GetFirstPlayerController(); Pc && Pc->GetHUD()) { Pc->GetHUD()->bShowHUD = false; }
		}
		P = Me->GetActorLocation() - FVector(0, 0, bQuiet ? 0.f : 90.f);
		F = FRotator(0.f, Me->GetActorRotation().Yaw, 0.f).Vector(); R = FVector::CrossProduct(FVector::UpVector, F);
		static const uint8 Kinds[7] = { EyeHordeKind::Rifle, EyeHordeKind::Heavy, EyeHordeKind::Rocket, EyeHordeKind::Sniper, EyeHordeKind::Officer, EyeHordeKind::Banner, EyeHordeKind::Worker };
		int32 N = 0;
		for (int32 s = FParse::Param(FCommandLine::Get(), TEXT("EyeMargherite")) ? 4 : 0; s < 4; ++s)   // (-EyeMargherite: solo i banditi, in posa)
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
				// -EyeMargherite: i banditi (sagome nere con la testa a margherita): bandito, bruto, predone, tagliatore, dolente
				static const bool bDaisies = FParse::Param(FCommandLine::Get(), TEXT("EyeMargherite"));
				static const EEyeEnemyKind Daisies[5] = { EEyeEnemyKind::Bandit, EEyeEnemyKind::Brute, EEyeEnemyKind::Raider, EEyeEnemyKind::Cutter, EEyeEnemyKind::Mourner };
				AEyeTerraEnemy* E = D->SpawnEnemy(bDaisies ? Daisies[e] : (e == 4 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit), At);
				if (!E) { continue; }
				if (bDaisies) { E->DebugCalm(); E->SetCanBeDamaged(false); }
				else { E->MakeSoldier(e < 3 ? e : 0, false); }
				E->SetPost(At, (F * -1.f).Rotation().Yaw, false);
				E->SetActorRotation((F * -1.f).Rotation());
				if (e == 3 && !bDaisies) { E->DebugTearArm(); }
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
	static const bool bPosing = FParse::Param(FCommandLine::Get(), TEXT("EyeMargherite"));
	if (bPosing) { for (TWeakObjectPtr<AEyeTerraEnemy>& E : Near) { if (E.IsValid()) { E->DebugCalm(); } } }
	// le inquadrature: 0 tutti da lontano, 1-4 ogni fila da vicino, 5 i corpi del giocatore, 6 da 40 m, 7 da 90 m
	struct FShot { FVector From, At; const TCHAR* Name; };
	const FVector Mid = P + F * 500.f + R * 520.f;
	const FShot Posing[3] = { { Mid - F * 640.f + FVector(0, 0, 150.f), Mid + FVector(0, 0, 100.f), TEXT("fila") }, { P + F * 500.f + R * 220.f - F * 210.f + R * 70.f + FVector(0, 0, 175.f), P + F * 500.f + R * 235.f + FVector(0, 0, 135.f), TEXT("bandito") }, { P + F * 500.f + R * 670.f - F * 230.f - R * 60.f + FVector(0, 0, 170.f), P + F * 500.f + R * 660.f + FVector(0, 0, 125.f), TEXT("tagliatore") } };
	auto Row = [](int32 s) { return P + F * (900.f + s * 450.f); };
	static const bool bPortrait = FParse::Param(FCommandLine::Get(), TEXT("EyeRitratto"));   // un soldato solo, contro il cielo
	if (bPortrait && AvActor[0].IsValid()) { AvActor[0]->SetActorLocation(P + FVector(0, 0, 4000.f)); }
	const FVector Sky = P + FVector(0, 0, 4110.f), Sun = -F * 1.f;
	const FShot Portrait[3] = { { Sky + Sun * 330.f + R * 120.f, Sky, TEXT("davanti") }, { Sky + Sun * 120.f - R * 90.f + FVector(0, 0, 45.f), Sky + FVector(0, 0, 35.f), TEXT("vicino") }, { Sky - Sun * 330.f + R * 150.f + FVector(0, 0, 60.f), Sky, TEXT("dietro") } };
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
	// chi si muove a ogni fotogramma (nascosto o no), contato per attore: serve a trovare i pezzi spostati a vuoto
	{
		static TMap<TWeakObjectPtr<USceneComponent>, FVector> Was;
		static int32 Look = 0;
		if (Step == 2 && ShotT > 1.f && Look < 2)
		{
			struct FCount { int32 All = 0, Moved = 0, Hidden = 0, Body = 0; };
			TMap<FString, FCount> By;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				TInlineComponentArray<USceneComponent*> Cs(*It);
				for (USceneComponent* C : Cs)
				{
					const FVector Now = C->GetComponentLocation() + C->GetComponentQuat().GetForwardVector();
					if (Look == 0) { Was.Add(C, Now); continue; }
					FCount& N = By.FindOrAdd(It->GetClass()->GetName() + TEXT(" ") + C->GetClass()->GetName());
					++N.All;
					const FVector* Old = Was.Find(C);
					if (!Old || Old->Equals(Now, 0.0001)) { continue; }
					++N.Moved;
					if (!C->IsVisible()) { ++N.Hidden; }
					if (const UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(C); Pr && Pr->IsQueryCollisionEnabled()) { ++N.Body; }
				}
			}
			++Look;
			By.ValueSort([](const FCount& A, const FCount& B) { return A.Moved > B.Moved; });
			int32 Rows = 0;
			for (const TPair<FString, FCount>& It : By) { if (It.Value.Moved > 0 && Rows++ < 16) { UE_LOG(LogTemp, Display, TEXT("EyeConta: %s: %d, mossi %d, nascosti %d, coi colpi %d"), *It.Key, It.Value.All, It.Value.Moved, It.Value.Hidden, It.Value.Body); } }
		}
	}
	ShotT += Dt; FpsT += Dt; ++Frames;
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid())
	{
		const FShot& S = bPosing ? Posing[FMath::Min(Step, 2)] : bPortrait ? Portrait[FMath::Min(Step, 2)] : Shots[FMath::Min(Step, 8)];
		Cam->SetActorLocationAndRotation(S.From, (S.At - S.From).Rotation());
		PC->SetViewTarget(Cam.Get());
	}
	if (ShotT > 2.5f)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s_%d_%s"), bPosing ? TEXT("Margherite") : bPortrait ? TEXT("Ritratto") : TEXT("Corpi"), Step, bPosing ? Posing[FMath::Min(Step, 2)].Name : bPortrait ? Portrait[FMath::Min(Step, 2)].Name : Shots[FMath::Min(Step, 8)].Name), false, false);
		UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: foto %d %s, %.1f FPS; gioco %.1f ms, disegno %.1f, scheda video %.1f"), Step, Shots[FMath::Min(Step, 8)].Name, Frames / FMath::Max(FpsT, 0.01f),
			FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		if (bPosing && Step == 0 && Cam.IsValid())
		{
			// di che cosa e' fatto quello che si vede in fondo
			if (AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(Ctx)) for (int32 r = 0; r < 5; ++r) for (int32 c = 0; c < 9; ++c)
			{
				const FRotator Cr = Cam->GetActorRotation();
				const FVector Dir = (Cr.Vector() + FRotationMatrix(Cr).GetUnitAxis(EAxis::Y) * ((c - 4) * 0.13f) + FVector(0, 0, r * 0.075f)).GetSafeNormal();
				FIntVector V; FVector Hit, Nr; float Ds = 0.f;
				if (Vw->Raycast(Cam->GetActorLocation(), Dir, 30000.f, V, Hit, Nr, Ds)) { UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: raggio %d %d blocco %d a %.0f m, voxel %d %d %d"), r, c, (int32)Vw->GetVoxel(V), Ds / 100.f, V.X, V.Y, V.Z); }
			}
		}
		// le scatole nude che si vedono vicino alla camera: non ce ne devono essere
		for (TActorIterator<AActor> It(W); It; ++It)
		{
			TInlineComponentArray<UStaticMeshComponent*> Ms(*It);
			for (UStaticMeshComponent* M : Ms)
			{
				if (!M->IsVisible() || M->bHiddenInGame || !M->GetStaticMesh() || M->GetStaticMesh()->GetName() != TEXT("Cube") || M->IsA<UInstancedStaticMeshComponent>()) { continue; }
				if (!Cam.IsValid() || FVector::Dist(M->Bounds.Origin, Cam->GetActorLocation()) > 1200.f || It->IsHidden()) { continue; }
				UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: SCATOLA %s di %s (figlia di %s) grande %s"), *M->GetName(), *It->GetName(), M->GetAttachParent() ? *M->GetAttachParent()->GetName() : TEXT("-"), *M->Bounds.BoxExtent.ToCompactString());
			}
		}
		for (int32 e = 0; e < 5; ++e) { if (Near[e].IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeCorpiTest: vicino %d a %s, modelli %d"), e, *(Near[e]->GetActorLocation() - P).ToString(), Near[e]->DebugModels()); } }
		ShotT = 0.f; FpsT = 0.f; Frames = 0;
		if (++Step >= (bPortrait ? 3 : 9)) { Step = 99; FGenericPlatformMisc::RequestExit(false); }
	}
}

static bool ShadersBusy();

// -EyeBuchiTest: un soldato e un carro prima e dopo i colpi, poi il relitto che si consuma. Foto Buchi_<n>
void EyeBuchiTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = -1, Shots = 0;
	static FVector P, F, R;
	static TWeakObjectPtr<ACameraActor> Cam;
	static TWeakObjectPtr<AEyeTerraEnemy> E;
	static TWeakObjectPtr<AEyeVehicle> V;
	T += Dt;
	if (!Me || Step > 90) { return; }
	Me->bGodMode = true;
	UWorld* W = Ctx->GetWorld();
	if (Step == -1)
	{
		static float Wait = 14.f; static const bool bWait = FParse::Value(FCommandLine::Get(), TEXT("EyeBuchiDopo="), Wait); (void)bWait;
		if (T < Wait || ShadersBusy() || EyeNet::IsClient(Me)) { return; }
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
		AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
		if (!D || !VW) { return; }
		P = Me->GetActorLocation() - FVector(0, 0, 90.f);
		F = FRotator(0.f, Me->GetActorRotation().Yaw, 0.f).Vector(); R = FVector::CrossProduct(FVector::UpVector, F);
		const FVector At = P + F * 500.f - R * 250.f + FVector(0, 0, 4.f);
		static const bool bRaider = FParse::Param(FCommandLine::Get(), TEXT("EyeBuchiAuto"));
		E = D->SpawnEnemy(EEyeEnemyKind::Bandit, At);
		if (E.IsValid()) { if (!bRaider) { E->MakeSoldier(0, false); } E->SetPost(At, (F * -1.f).Rotation().Yaw, false); E->SetActorRotation((F * -1.f).Rotation()); }
		FVector Car = P + F * 1300.f + R * 500.f;
		AEyeVehicle::FindGunshipSpot(Me, Car, Car);
		Car.Z = VW->GroundZ(Car);
		V = AEyeVehicle::Spawn(W, FParse::Param(FCommandLine::Get(), TEXT("EyeBuchiAuto")) ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank, Car, (F * -1.f).Rotation().Yaw + 50.f);
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(55.f); }
		UE_LOG(LogTemp, Display, TEXT("EyeBuchiTest: soldato %d, carro %d"), E.IsValid() ? 1 : 0, V.IsValid() ? 1 : 0);
		Step = 0; T = 0.f;
		return;
	}
	const bool bCar = Step >= 2;
	const FVector Mid = bCar ? (V.IsValid() ? V->GetActorLocation() + FVector(0, 0, 130.f) : P) : (E.IsValid() ? E->GetActorLocation() + FVector(0, 0, 105.f) : P);
	const FVector From = bCar ? Mid - F * 950.f + FVector(0, 0, 230.f) : Mid - F * 330.f + R * 60.f + FVector(0, 0, 20.f);
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (Mid - From).Rotation()); PC->SetViewTarget(Cam.Get()); }
	if (E.IsValid() && Step < 2 && T > 0.6f) { E->SetActorTickEnabled(false); E->SetActorLocationAndRotation(P + F * 500.f - R * 250.f + FVector(0, 0, 3000.f), (F * -1.f).Rotation()); }   // da solo, in alto, fermo
	if (T < (Step >= 4 ? 9.f : 1.5f) || ShadersBusy()) { return; }
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Buchi_%d"), Step), false, false);
	UE_LOG(LogTemp, Display, TEXT("EyeBuchiTest: foto %d, carro vita %.2f, distrutto %d"), Step, V.IsValid() ? V->GetHealth01() : -1.f, V.IsValid() && V->IsWrecked() ? 1 : 0);
	T = 0.f;
	auto Car = [&](const FVector& Local, float D) { if (!V.IsValid()) { return; } FHitResult H; H.ImpactPoint = V->GetActorTransform().TransformPosition(Local); V->TakeDamage(D, FPointDamageEvent(D, H, F, nullptr), nullptr, nullptr); };
	auto Man = [&](const FVector& Off, float D) { if (!E.IsValid()) { return; } FHitResult H; H.ImpactPoint = E->GetActorLocation() + Off + FVector(0, 0, 85.f) - F * 14.f; H.Component = nullptr; E->DebugHole(H.ImpactPoint, D); };
	switch (Step++)
	{
	case 0: Man(R * 8.f + FVector(0, 0, 30.f), 11.f); Man(-R * 9.f + FVector(0, 0, 8.f), 8.f); Man(R * 10.f - FVector(0, 0, 40.f), 7.f); break;
	case 2: Car(FVector(80.f, 150.f, 130.f), 90.f); Car(FVector(-140.f, -150.f, 100.f), 110.f); Car(FVector(200.f, 60.f, 150.f), 120.f); Car(FVector(0.f, -60.f, 230.f), 110.f); break;
	case 3: Car(FVector(200.f, 0.f, 120.f), 9000.f); break;
	case 4: for (int32 i = 0; i < 25; ++i) { Car(FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-140.f, 140.f), FMath::FRandRange(40.f, 240.f)), 90.f); } break;
	case 5: for (int32 i = 0; i < 90; ++i) { Car(FVector(FMath::FRandRange(-280.f, 280.f), FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(20.f, 260.f)), 150.f); } break;
	case 6: Step = 99; FGenericPlatformMisc::RequestExit(false); break;
	default: break;
	}
}

// gli shader appena cambiati si preparano in sottofondo (materiale a scacchi): le foto aspettano
static bool ShadersBusy()
{
#if WITH_EDITOR
	return GShaderCompilingManager && GShaderCompilingManager->IsCompiling();
#else
	return false;
#endif
}

// -EyeFollaBuchi: i buchi nei soldati lontani. Cinque della folla in cielo, colpiti col raggio vero: foto Folla_<n> a 12, 35 e 80 m, poi
// un'esplosione, poi scendono (diventano nemici veri), risalgono (tornano folla), cadono. In due: -EyeFollaBuchi a tutti e due,
// a chi ospita anche -EyeFollaRete (colpisce e aspetta); chi entra fotografa quello che gli arriva.
// -EyeFollaBuchi -EyeFollaCarri: tre carri lontani al posto dei soldati, uno per fazione.
void EyeFollaBuchi(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = -1;
	static FVector P, F, R, Mid;
	static float Dist = 1200.f, Fov = 48.f;
	static TWeakObjectPtr<ACameraActor> Cam;
	static const bool bNet = FParse::Param(FCommandLine::Get(), TEXT("EyeFollaRete")), bCar = FParse::Param(FCommandLine::Get(), TEXT("EyeFollaCarri"));
	T += Dt;
	UWorld* W = Ctx->GetWorld();
	AEyeHorde* H = AEyeHorde::Get(Ctx, true);
	if (!Me || !H || Step > 90) { return; }
	Me->bGodMode = true;
	const bool bClient = EyeNet::IsClient(Me);
	if (Step == -1)
	{
		if (T < (bNet ? 75.f : 14.f) || ShadersBusy()) { return; }
		TArray<FVector> Where;
		if (bClient)
		{
			const int32 N = H->DebugWounds(&Where);
			Where.RemoveAll([Me](const FVector& X) { return X.Z < Me->GetActorLocation().Z + 3000.f; });   // solo quelli in cielo, della prova
			if (Where.Num() < 5) { T = FMath::Min(T, 200.f); return; }
			Mid = FVector::ZeroVector;
			for (const FVector& X : Where) { Mid += X / Where.Num(); }
			F = FRotator(0.f, 0.f, 0.f).Vector();
			UE_LOG(LogTemp, Display, TEXT("EyeFollaBuchi: chi entra vede %d feriti, %d buchi"), Where.Num(), N);
		}
		P = Me->GetActorLocation() - FVector(0, 0, 90.f);
		if (!bClient) { F = FRotator(0.f, bNet ? 0.f : Me->GetActorRotation().Yaw, 0.f).Vector(); }
		R = FVector::CrossProduct(FVector::UpVector, F);
		if (!bClient)
		{
			Mid = P + F * 620.f + FVector(0, 0, 6000.f);
			const uint8 Side[5] = { 0, 1, 2, 3, 0 }, Kind[5] = { EyeHordeKind::Rifle, EyeHordeKind::Rifle, EyeHordeKind::Rifle, EyeHordeKind::Rifle, EyeHordeKind::Heavy };
			if (bCar) { Dist = 3200.f; Mid += F * 1500.f; }
			for (int32 k = 0; k < (bCar ? 3 : 5); ++k)
			{
				AEyeHorde::FPuppet Pu;
				Pu.At = Mid + (bCar ? R * (k - 1) * 950.f : R * (k - 2) * 210.f); Pu.Yaw = (F * -1.f).Rotation().Yaw + (bCar ? 40.f : 0.f);
				Pu.I = H->DebugUnit(Side[k], bCar ? (uint8)EyeHordeKind::Tank : Kind[k], Pu.At);
				if (Pu.I >= 0) { H->Puppets.Add(Pu); }
			}
			H->PuppetSpeed = 0.f; H->PuppetCrouch = 0.f; H->bPuppetAim = true; H->bPuppetFar = true;
		}
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); }
		Step = bClient ? 50 : 0; T = 0.f;
	}
	const FVector Look = Mid + FVector(0, 0, 105.f), From = Look - F * Dist + FVector(0, 0, 20.f);
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid())
	{
		Cam->GetCameraComponent()->SetFieldOfView(Fov); Cam->SetActorLocationAndRotation(From, (Look - From).Rotation());
		PC->SetViewTarget(Cam.Get()); if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; }
	}
	if (T < (Step == 6 || Step == 7 ? 4.f : 1.6f) || ShadersBusy()) { return; }
	static bool bShot = false;
	if (!bShot)
	{
		TArray<FVector> Who;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Folla_%d"), Step), false, false);
		const int32 N = H->DebugWounds(Step < 40 ? &Who : nullptr);
		UE_LOG(LogTemp, Display, TEXT("EyeFollaBuchi: foto %d a %.0f m, buchi %d"), Step, Dist / 100.f, N);
		bShot = true;
		return;   // la foto si prende a fine fotogramma: quello che succede dopo, al prossimo
	}
	bShot = false;
	T = 0.f;
	auto To = [&](float Z) { for (AEyeHorde::FPuppet& Pu : H->Puppets) { Pu.At.Z = Z; } Mid.Z = Z; };
	switch (Step++)
	{
	case 0:
		// tre colpi a testa, col raggio e coi danni veri
		for (const AEyeHorde::FPuppet& Pu : H->Puppets)
		{
			for (int32 s = 0; s < 3; ++s)
			{
				const FVector At = Pu.At + (bCar ? R * (s - 1) * 150.f : FVector::ZeroVector) + R * (s == 0 ? 9.f : (s == 1 ? -11.f : 4.f)) + FVector(0, 0, s == 0 ? 128.f : (s == 1 ? 104.f : 152.f)), Dir = (At - From).GetSafeNormal();
				FVector Hit; int32 Id = 0;
				if (AEyeHorde::RayHit(Ctx, From, Dir, 20000.f, Hit, Id)) { EyeImpact::FScope Blow(EyeImpact::Rifle, 1.f, Dir); AEyeHorde::HitUnit(Ctx, Id, 38.f, FMath::ClosestPointOnLine(From, From + Dir * 20000.f, Hit), Me); }
			}
		}
		if (bNet) { Step = 40; }
		break;
	case 1: Dist = bCar ? 8000.f : 3500.f; Fov = bCar ? 20.f : 17.5f; if (bCar) { Step = 8; } break;
	case 2: Dist = 8000.f; Fov = 7.7f; break;
	case 3: Dist = 3500.f; Fov = 70.f; break;
	case 4: Dist = 1200.f; Fov = 48.f; AEyeHorde::Blast(Ctx, Mid - F * 260.f + FVector(0, 0, 60.f), 260.f, 60.f, Me); break;
	case 5: H->bPuppetFar = false; To(P.Z); break;             // a terra: diventano nemici veri coi loro buchi
	case 6: To(P.Z + 6000.f); break;    // di nuovo lontani: tornano folla
	case 7: H->DebugPuppets(false, true); break;
	case 8: Step = 99; FGenericPlatformMisc::RequestExit(false); break;
	case 40: Step = 40; break;          // chi ospita resta li' per chi entra
	case 50: Dist = 3500.f; Fov = 17.5f; break;
	case 51: Step = 99; FGenericPlatformMisc::RequestExit(false); break;
	default: break;
	}
}

// -EyePassoTest (con -benchmark -fps=30, circa 40 s): cinque soldati di profilo, una foto ogni decimo di secondo mentre camminano,
// corrono, stanno fermi, si accucciano, prendono un colpo, cadono. Le foto si mettono in fila: si vede il passo.
void EyePassoTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, In = 0.f;
	static int32 Phase = -1, Shot = 0, Frames = 0;
	static FVector P, F, R;
	static TWeakObjectPtr<ACameraActor> Cam;
	T += Dt;
	UWorld* W = Ctx->GetWorld();
	AEyeHorde* H = AEyeHorde::Get(Ctx, true);
	if (!Me || !H || Phase > 90 || T < 14.f) { return; }
	if (Phase == -1 && ShadersBusy()) { return; }
	Me->bGodMode = true;
	struct FAct { const TCHAR* Name; float Speed, Crouch; bool bAim; float Settle; int32 Shots; };
	static const FAct Acts[] = { { TEXT("cammina"), 150.f, 0.f, false, 1.2f, 6 }, { TEXT("corre"), 380.f, 0.f, false, 1.2f, 6 }, { TEXT("frena"), 0.f, 0.f, true, 0.03f, 4 },
		{ TEXT("mira"), 0.f, 0.f, true, 1.f, 1 }, { TEXT("accucciato"), 0.f, 1.f, true, 0.6f, 1 }, { TEXT("colpito"), 0.f, 0.f, true, 0.6f, 4 }, { TEXT("cade"), 0.f, 0.f, true, 0.4f, 8 } };
	if (Phase == -1)
	{
		P = Me->GetActorLocation() - FVector(0, 0, 90.f);
		F = FRotator(0.f, Me->GetActorRotation().Yaw, 0.f).Vector(); R = FVector::CrossProduct(FVector::UpVector, F);
		const uint8 Side[5] = { 0, 3, 0, 1, 2 }, Kind[5] = { EyeHordeKind::Rifle, EyeHordeKind::Rifle, EyeHordeKind::Worker, EyeHordeKind::Rifle, EyeHordeKind::Rifle };
		for (int32 k = 0; k < 5; ++k)
		{
			AEyeHorde::FPuppet Pu;
			Pu.At = P + F * 620.f + R * (k - 2) * 165.f + FVector(0, 0, 4200.f);   // in cielo: niente davanti ai piedi, e la battaglia sotto non li tocca
			Pu.Yaw = R.Rotation().Yaw;
			Pu.I = H->DebugUnit(Side[k], Kind[k], Pu.At);
			if (Pu.I >= 0) { H->Puppets.Add(Pu); }
		}
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector From = P + FVector(0, 0, 4310.f);
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(F.Rotation(), From), SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(66.f); }
		UE_LOG(LogTemp, Display, TEXT("EyePassoTest: %d manichini"), H->Puppets.Num());
		Phase = 0;
	}
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid()) { PC->SetViewTarget(Cam.Get()); if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; } }
	if (Phase >= UE_ARRAY_COUNT(Acts)) { UE_LOG(LogTemp, Display, TEXT("EyePassoTest: fine")); Phase = 99; FGenericPlatformMisc::RequestExit(false); return; }
	const FAct& A = Acts[Phase];
	H->PuppetSpeed = A.Speed; H->PuppetCrouch = A.Crouch; H->bPuppetAim = A.bAim;
	In += Dt;
	if (In < A.Settle) { return; }
	if (Shot == 0 && Frames == 0) { H->DebugPuppets(Phase == 5, Phase == 6); }
	if (Frames++ % 3 == 0)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Passo_%d_%s_%d"), Phase, A.Name, Shot), false, false);
		if (++Shot >= A.Shots) { ++Phase; Shot = 0; Frames = 0; In = 0.f; }
	}
}

// -EyeLuceTest [-EyeSereno] (circa 55 s): la stessa piazza alle ore diverse, da vicino e da lontano, senza scritte: per giudicare
// ombre, luce e cubetti. La telecamera e' libera; i muri vicini li cerca da sola.
void EyeLuceTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Shot = 0;
	static FVector P;
	static TWeakObjectPtr<ACameraActor> Cam;
	static TArray<FTransform> Views;
	T += Dt;
	UWorld* W = Ctx->GetWorld();
	AEyeTerraSky* Sky = nullptr;
	for (TActorIterator<AEyeTerraSky> It(W); It; ++It) { Sky = *It; break; }
	if (!Me || !Sky || Shot > 900 || T < 14.f || ShadersBusy()) { return; }
	Me->bGodMode = true;
	if (Views.IsEmpty())
	{
		P = Me->GetActorLocation();
		const float Y0 = Me->GetActorRotation().Yaw;
		// il muro piu' vicino in faccia, e di sbieco: li' si vedono i cubetti
		AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
		float Best = 1e9f; FVector Hit = P, Nw = FVector::ForwardVector;
		for (int32 k = 0; VW && k < 32; ++k)
		{
			const FVector D = FRotator(0.f, k * 11.25f, 0.f).Vector(), O = P + FVector(0, 0, 180.f);
			for (float d = 500.f; d < 7000.f && d < Best; d += 20.f)
			{
				// un muro vero: pieno anche piu' in alto
				if (VW->IsSolid(VW->ToVoxel(O + D * d)) && VW->IsSolid(VW->ToVoxel(O + D * d + FVector(0, 0, 250.f))))
				{
					Best = d; Hit = O + D * d;
					Nw = FMath::Abs(D.X) > FMath::Abs(D.Y) ? FVector(-FMath::Sign(D.X), 0, 0) : FVector(0, -FMath::Sign(D.Y), 0);
				}
			}
		}
		if (Best < 1e8f)
		{
			const FVector Side = FVector::CrossProduct(FVector::UpVector, Nw);
			const FVector A = Hit + Nw * 260.f + Side * 220.f, B = Hit + Nw * 1100.f + Side * 700.f;
			Views.Add(FTransform((Hit - A).Rotation(), A));
			Views.Add(FTransform((Hit + FVector(0, 0, 250.f) - B).Rotation(), B));
		}
		Views.Add(FTransform(FRotator(-4.f, Y0 + 35.f, 0.f), P + FVector(0, 0, 220.f)));
		Views.Add(FTransform(FRotator(-4.f, Y0 + 215.f, 0.f), P + FVector(0, 0, 220.f)));
		Views.Add(FTransform(FRotator(-22.f, Y0 + 125.f, 0.f), P + FVector(0, 0, 2600.f)));
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Views[0], SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(82.f); }
	}
	if (APlayerController* PC = W->GetFirstPlayerController(); PC && Cam.IsValid()) { PC->SetViewTarget(Cam.Get()); if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; } }
	static const float Hours[4] = { 0.13f, 0.33f, 0.62f, 0.80f };
	static const TCHAR* Names[4] = { TEXT("mattina"), TEXT("mezzogiorno"), TEXT("sera"), TEXT("notte") };
	if (Shot < 900) { Me->SetActorHiddenInGame(true); }   // il tuo corpo starebbe davanti alla telecamera
	static const bool bOnlyShade = FParse::Param(FCommandLine::Get(), TEXT("EyeOmbra"));   // solo la tua ombra (20 s)
	const int32 H = bOnlyShade ? 4 : Shot / Views.Num(), V = Shot % Views.Num();
	static int32 Boom = -1; static float BoomT = 0.f;
	if (H >= 4 && Boom < 8 && !bOnlyShade)
	{
		// di giorno e di notte: scoppio a 14 metri, quattro foto
		const int32 B = FMath::Max(Boom, 0);
		Sky->SetTimeOfDay(B < 4 ? 0.13f : 0.80f);
		if (Cam.IsValid()) { Cam->SetActorTransform(FTransform(FRotator(2.f, Me->GetActorRotation().Yaw + 35.f, 0.f), P + FVector(0, 0, 90.f))); }
		BoomT += Dt;
		if (Boom < 0 ? BoomT > 2.f : (B % 4 == 0 && BoomT > 1.5f))
		{
			if (Boom < 0) { Boom = 0; }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx)) { FX->Fireball(P + FRotator(0.f, Me->GetActorRotation().Yaw + 35.f, 0.f).Vector() * 1400.f + FVector(0, 0, 60.f), 300.f); }
			BoomT = -10.f;
		}
		static const float When[4] = { -9.92f, -9.65f, -9.f, -7.2f };
		if (Boom >= 0 && BoomT < 0.f && BoomT >= When[B % 4])
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Luce_9_scoppio_%d"), Boom), false, false);
			if (++Boom % 4 == 0) { BoomT = 0.f; }
		}
		return;
	}
	if (H >= 4)
	{
		// per ultima la TUA ombra: due volte coi tuoi occhi (il sole alle spalle, lo sguardo a terra), una da fuori
		static float Wait = 0.f; static int32 K = 0;
		Me->SetActorHiddenInGame(false);
		Sky->SetTimeOfDay(0.20f);
		const FVector SD = Sky->GetSunDir();
		Me->SetView((-FVector(SD.X, SD.Y, 0.f)).Rotation().Yaw, K == 0 ? -25.f : -50.f);
		const FVector Fw = -FVector(SD.X, SD.Y, 0.f).GetSafeNormal(), From = Me->GetActorLocation() - Fw * 250.f + FVector(Fw.Y, -Fw.X, 0.f) * 520.f + FVector(0, 0, 330.f);
		if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (Me->GetActorLocation() + Fw * 200.f - From).Rotation()); }
		if (APlayerController* PC = W->GetFirstPlayerController()) { PC->SetViewTarget(K < 2 ? (AActor*)Me : (AActor*)Cam.Get()); }
		Wait += Dt;
		if (Wait < 3.f) { return; }
		Wait = 0.f;
		if (K < 3)
		{
			int32 All = 0, Seen = 0, Cast = 0, NoSee = 0, Hidden = 0;
			TInlineComponentArray<UPrimitiveComponent*> Cs(Me);
			for (UPrimitiveComponent* C : Cs) { ++All; Seen += C->IsVisible() ? 1 : 0; Hidden += C->bHiddenInGame ? 1 : 0; NoSee += C->bOwnerNoSee ? 1 : 0; Cast += (C->CastShadow && C->bCastHiddenShadow && C->bOwnerNoSee) ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeLuceTest: ombra %d, sole %s, pezzi %d, visibili %d, spenti %d, non visti da me %d, ombra nascosta %d"), K, *SD.ToString(), All, Seen, Hidden, NoSee, Cast);
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Luce_A_ombra_%d"), K++), false, false);
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("EyeLuceTest: fine")); Shot = 999; FGenericPlatformMisc::RequestExit(false);
		return;
	}
	Sky->SetTimeOfDay(Hours[H]);
	if (Cam.IsValid()) { Cam->SetActorTransform(Views[V]); }
	static float Hold = 0.f;
	Hold += Dt;
	if (Hold < (V == 0 ? 4.f : 1.8f)) { return; }
	Hold = 0.f;
	UE_LOG(LogTemp, Display, TEXT("EyeLuceTest: %s %d, ore %s"), Names[H], V, *Sky->GetClock());
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Luce_%d_%s_%d"), H, Names[H], V), false, false);
	++Shot;
}

// -EyeLisci (insieme a qualunque altra prova): quali forme lisce (palle, cilindri, coni) si vedono ancora, contate per attore.
// Tutto deve essere a cubetti: quello che esce qui e' da convertire.
void EyeSmoothCount(UObject* Ctx, float Dt)
{
	static float T = 0.f, Next = 40.f;
	T += Dt;
	if (T < Next) { return; }
	Next += 45.f;
	TMap<FString, int32> By;
	for (TActorIterator<AActor> It(Ctx->GetWorld()); It; ++It)
	{
		TInlineComponentArray<UStaticMeshComponent*> Cs(*It);
		for (UStaticMeshComponent* C : Cs)
		{
			if (!C->GetStaticMesh() || !C->IsVisible() || C->bHiddenInGame || It->IsHidden() || C->Bounds.SphereRadius < 0.5f) { continue; }
			const FString N = C->GetStaticMesh()->GetName();
			if (N != TEXT("Sphere") && N != TEXT("Cylinder") && N != TEXT("Cone")) { continue; }
			const USceneComponent* Pa = C->GetAttachParent();
			++By.FindOrAdd(FString::Printf(TEXT("%s | %s | %s | %s"), *It->GetClass()->GetName(), Pa ? *Pa->GetName().Left(14) : TEXT("-"), *N, C->GetMaterial(0) ? *C->GetMaterial(0)->GetName() : TEXT("-")));
		}
	}
	By.ValueSort([](int32 A, int32 B) { return A > B; });
	int32 Rows = 0;
	for (const TPair<FString, int32>& It : By) { if (Rows++ < 45) { UE_LOG(LogTemp, Display, TEXT("EyeLisci: %d x %s"), It.Value, *It.Key); } }
	UE_LOG(LogTemp, Display, TEXT("EyeLisci: %d tipi di forme lisce ancora in vista"), By.Num());
}
