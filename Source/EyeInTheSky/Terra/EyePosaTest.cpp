// EYE IN THE SKY - (Claude di Simo) -EyePosaTest [-EyePosaGente]: quattro soldati veri (Seguace, bandito, Seguace pesante, civile armato) di fianco,
// oppure otto cittadini, uno per gesto, fanno a turno tutto quello che sanno fare. Foto Posa_<azione>_<istante>. Circa 45 s, con -benchmark -fps=30.
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "UnrealClient.h"

int32 GEyePose = -1;             // che cosa fanno adesso (-1 = la prova non c'e')
float GEyePoseTime = 0.f;        // da quanto
FVector GEyePoseAt = FVector::ZeroVector;   // dove si mettono i cittadini
float GEyePoseSpeed = 0.f;

void EyePosaTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static const bool bPeople = FParse::Param(FCommandLine::Get(), TEXT("EyePosaGente"));
	struct FAct { const TCHAR* Name; float Speed, Settle, Step; int32 Shots; };
	// i numeri sono quelli che leggono AEyeTerraEnemy::Tick e AEyeCitizens::Tick
	static const FAct Acts[] = { { TEXT("fermo"), 0.f, 1.5f, 0.8f, 3 }, { TEXT("cammina"), 160.f, 1.f, 0.14f, 4 }, { TEXT("corre"), 480.f, 1.f, 0.1f, 4 }, { TEXT("mira"), 0.f, 1.2f, 0.3f, 2 },
		{ TEXT("inalto"), 0.f, 1.f, 0.3f, 1 }, { TEXT("avanza"), 170.f, 1.f, 0.16f, 3 }, { TEXT("ricarica"), 0.f, 0.25f, 0.28f, 5 }, { TEXT("ferito"), 150.f, 1.2f, 0.16f, 4 }, { TEXT("gira"), 0.f, 0.6f, 0.14f, 3 } };
	static float T = 0.f;
	static int32 Shot = 0, Act = -1;
	static FVector At;
	static TWeakObjectPtr<AEyeTerraEnemy> Men[4];
	static const int32 Fz = [] { int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyePosaFz="), V); return V; }();   // (Claude di Manu) 1 Fedeli, 2 Fnord
	static const bool bSteps = FParse::Param(FCommandLine::Get(), TEXT("EyePosaScale"));   // sui gradini
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
	if (!W || !D || !Me->IsReady() || Act > 90) { return; }
	T += Dt;
	Me->bGodMode = true;
	if (Act == -1)
	{
		if (T < 8.f) { return; }
		// (Claude di Manu) un posto piano: su un pendio la camera finiva dentro la terra e i soldati non si vedevano
		At = FVector(EyeTerra::PlanetCenterX(0) - 60000.0, 42000.0, 0.0);
		double Best = 1e9; const FVector Mid = At;
		const int32 Wide = FParse::Param(FCommandLine::Get(), TEXT("EyePosaQui")) ? 0 : 12;
		for (int32 i = -Wide; i <= Wide; ++i) { for (int32 j = -Wide; j <= Wide; ++j)
		{
			const FVector Q = Mid + FVector(i * 900.0, j * 900.0, 0.0); double Lo = 1e9, Hi = -1e9;
			for (int32 k = 0; k < 12; ++k) { const double Z = W->GroundZ(Q + FVector((k % 4 - 1.5) * 300.0, -(k / 4) * 260.0, 0.0)); Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z); }
			if (Hi - Lo < Best) { Best = Hi - Lo; At = Q; }
		} }
		At.Z = W->GroundZ(At);
		UE_LOG(LogTemp, Display, TEXT("EyePosaTest: posto %s, dislivello %.0f"), *At.ToString(), Best);
		Me->Teleport(At + FVector(0.f, -560.f, 60.f));
		T = 0.f; Act = -2;
	}
	else if (Act == -2)
	{
		if (T < 14.f || !W->IsGeneratedAt(At)) { return; }
		GEyePoseAt = At;
		for (int32 k = 0; k < 4 && !bPeople; ++k)
		{
			FVector P = At + FVector((k - 1.5) * 190.0, 0.0, 0.0);
			if (bSteps)
			{
				// un gradino alto un blocco sotto meta' del corpo
				const float Z0 = W->GroundNear(P, 200.f);
				for (int32 x = -1; x <= 1; ++x) { for (int32 y = -2; y <= 2; ++y) { if ((Fz == 2 ? x : y) >= 1) { W->SetVoxel(FIntVector(FMath::FloorToInt(P.X / EyeTerra::VoxelSize) + x, FMath::FloorToInt(P.Y / EyeTerra::VoxelSize) + y, FMath::FloorToInt(Z0 / EyeTerra::VoxelSize)), 3); } } }
				P.Z = Z0 + 2.f;
			}
			else { P.Z = W->GroundNear(P, 200.f) + 2.f; }
			Men[k] = D->SpawnEnemy(k == 3 ? EEyeEnemyKind::Civilian : EEyeEnemyKind::Bandit, P);
			if (Men[k].IsValid()) { if (Fz) { Men[k]->MakeSoldier(Fz, k == 2); } else if (k % 2 == 0) { Men[k]->MakeSoldier(0, k == 2); } Men[k]->SetActorRotation(FRotator(0.f, 25.f, 0.f)); }
		}
		Act = 0; T = 0.f; GEyePose = 0;
	}
	if (Act < 0) { return; }
	const FAct& A = Acts[Act];
	static const bool bSpy = FParse::Param(FCommandLine::Get(), TEXT("EyePosaSpia"));   // spegne un pezzo di grafica alla volta: si capisce chi disegna cosa
	if (static int32 Spied = -1; bSpy && Spied != Act)
	{
		static const TCHAR* Flags[] = { TEXT(""), TEXT("Translucency"), TEXT("PostProcessing"), TEXT("InstancedStaticMeshes"), TEXT("Particles"), TEXT("Fog"), TEXT("VolumetricFog"), TEXT("DynamicShadows"), TEXT("SkyLighting") };
		for (int32 f = 1; f < UE_ARRAY_COUNT(Flags); ++f) { if (GEngine) { GEngine->Exec(Ctx->GetWorld(), *FString::Printf(TEXT("ShowFlag.%s %d"), Flags[f], f == Act ? 0 : 2)); } }
		Spied = Act;
	}
	GEyePose = Act; GEyePoseTime = T; GEyePoseSpeed = A.Speed;
	FVector Eye = At + FVector(0.f, bPeople ? -520.f : -380.f, 0.f);
	Eye.Z = W->GroundNear(Eye, 100.f) + 5.f;
	Me->Teleport(Eye);
	const FRotator V = (At + FVector(0.f, 0.f, 95.f) - Eye - FVector(0.f, 0.f, 165.f)).Rotation();
	Me->SetView(V.Yaw, V.Pitch);
	if (APlayerController* PC = Cast<APlayerController>(Me->GetController()); PC && PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; }
	Me->SetActorHiddenInGame(true);
	if (T < A.Settle + Shot * A.Step) { return; }
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Posa%s%d_%s_%d"), bPeople ? TEXT("G") : TEXT(""), Act, A.Name, Shot), false, false);
	if (++Shot < A.Shots) { return; }
	Shot = 0; T = 0.f;
	if (++Act >= UE_ARRAY_COUNT(Acts)) { UE_LOG(LogTemp, Display, TEXT("EyePosaTest: fine")); Act = 99; FGenericPlatformMisc::RequestExit(false); }
}
