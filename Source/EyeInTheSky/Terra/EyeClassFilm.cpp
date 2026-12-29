// EYE IN THE SKY - (Claude di Simo) IL FILM DELLE CLASSI, per giudicare le animazioni e le mosse nuove. Solo prove.
//   -EyeFilmTest -EyeFz=n -EyeKind=k -EyeConquista: la classe di profilo mentre sta ferma, cammina, corre, va di lato, indietro, salta, si abbassa,
//   mira, spara le tre armi, ricarica, picchia; gli Fnord si arrampicano. Foto Film<f><k>_<mossa>_<0|1>.
//   Per gli Fnord anche i numeri: quanto salgono, se la ragnatela tiene il nemico, quanti ne passa l'ago.
#include "Terra/EyeClassWork.h"
#include "Terra/EyeClassKit.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void FEyeClassWork::Film(AEyeSurvivor* S, float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeFilmTest"));
	if (!bOn || S->bRemote || !S->bWorldReady) { return; }
	static float T = 0.f, Yaw0 = 0.f, WallYaw = 0.f, Z0 = 0.f;
	static int32 Act = -1, Shot = 0, Fz = 0;
	static FVector Spot, WallAt = FVector::ZeroVector;
	static bool bWall = false;
	static TWeakObjectPtr<ACameraActor> Cam;
	static TWeakObjectPtr<AEyeTerraEnemy> Foe;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(S);
	UWorld* World = S->GetWorld();
	T += Dt;
	S->bGodMode = S->bScripted = true;
	S->Scripted = FEyeSurvivorInput();
	FEyeSurvivorInput& In = S->Scripted;
	if (Act == -1)
	{
		if (T < 20.f || !W) { return; }
		FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz);
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(S))) { TS->SetFaction(Fz); }
		float Far = -1.f;
		const FVector Eye = S->GetActorLocation() + FVector(0.f, 0.f, 90.f);
		for (int32 q = 0; q < 32; ++q)
		{
			FIntVector V; FVector H, N; float L = 2500.f;
			const FVector Dir = FRotator(0.f, q * 11.25f, 0.f).Vector();
			if (!W->Raycast(Eye, Dir, 2500.f, V, H, N, L)) { L = 2500.f; }
			if (L > Far) { Far = L; Yaw0 = q * 11.25f; }
		}
		// un muro alto almeno sei metri, entro 60 metri
		for (int32 q = 0; q < 64 && !bWall; ++q)
		{
			const FVector Dir = FRotator(0.f, q * 5.625f, 0.f).Vector();
			FIntVector V; FVector H, N, H2; float L = 0.f;
			if (!W->Raycast(Eye, Dir, 6000.f, V, H, N, L) || FMath::Abs(N.Z) > 0.3f || L < 200.f) { continue; }
			if (!W->Raycast(Eye + FVector(0.f, 0.f, 550.f), Dir, L + 60.f, V, H2, N, L)) { continue; }
			WallYaw = (-N).Rotation().Yaw;
			const FVector At = H + N * 60.f;
			WallAt = FVector(At.X, At.Y, W->GroundNear(FVector(At.X, At.Y, S->GetActorLocation().Z), 300.f) + 4.f);
			bWall = !W->BoxBlocked(WallAt, FVector(34.f, 34.f, 170.f));
		}
		Spot = S->GetActorLocation();
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Spot), SP);
		if (Cam.IsValid()) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(50.f); }
		UE_LOG(LogTemp, Display, TEXT("EyeFilm: F%d K%d, libero %.0f cm, muro %d"), Fz, S->GetKind(), Far, bWall ? 1 : 0);
		Act = 0; T = 0.f;
		return;
	}
	static const bool bArms = FParse::Param(FCommandLine::Get(), TEXT("EyeFilmArmi"));
	if (bArms)
	{
		// LE ARMI CHE SI TRASFORMANO (-EyeFilmTest -EyeFilmArmi): le nove della fazione in una partita sola, dagli occhi e da fuori
		static int32 Step = 0, Snap = 0;
		static float Q = -2.5f;
		const int32 K = Step / 3 + 1, Wp = Step % 3;
		APlayerController* Pc = World->GetFirstPlayerController();
		if (Step >= 9) { if (Q > 0.6f) { UE_LOG(LogTemp, Display, TEXT("EyeFilm: fine")); FGenericPlatformMisc::RequestExit(false); } Q += Dt; return; }
		const float Was = Q; Q += Dt;
		auto On = [&](float At) { return Was < At && Q >= At; };
		if (S->Visor != K) { S->Visor = K; S->Teleport(Spot); }
		if (On(-2.4f)) { S->Teleport(Spot); S->SwitchTimer = 0.f; S->SwitchTo((Wp + 2) % 3); }
		S->SetView(Yaw0, 0.f);
		const bool bOut = Q >= 2.1f;
		S->bThirdPerson = bOut;
		if (On(0.f) || On(2.8f)) { S->SwitchTimer = 0.f; S->SwitchTo(Wp); }
		if (On(2.1f)) { for (int32 g = 0; g < 3; ++g) { S->Guns[g].Ammo = S->Guns[g].Mag; } S->ReloadTimer = 0.f; S->SwitchTimer = 0.f; S->SwitchTo((Wp + 2) % 3); }
		In.bFire = (Q > 1.2f && Q < 1.36f) || (Q > 3.8f && Q < 3.96f); In.bFirePressed = On(1.2f) || On(3.8f);
		if (Pc && Cam.IsValid())
		{
			const FVector Fd = FRotator(0.f, Yaw0, 0.f).Vector(), Rg(-Fd.Y, Fd.X, 0.f), Mid = S->GetActorLocation() + FVector(0.f, 0.f, Fz == 1 ? 215.f : 110.f) + Fd * 25.f, At = Mid + (Rg * (Q > 3.78f ? 0.35f : 1.f) + Fd * 0.8f).GetSafeNormal() * 330.f + FVector(0.f, 0.f, 40.f);
			Cam->SetActorLocationAndRotation(At, (Mid - At).Rotation());
			AActor* Want = bOut ? (AActor*)Cam.Get() : (AActor*)S;
			if (Pc->GetViewTarget() != Want) { Pc->SetViewTarget(Want); }
			if (Pc->GetHUD()) { Pc->GetHUD()->bShowHUD = false; }
		}
		static const float When[7] = { 0.26f, 0.42f, 1.1f, 1.27f, 3.12f, 3.7f, 3.87f };
		if (Snap < 7 && Q >= When[Snap]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Armi%d%d%d_%d"), Fz, K, Wp + 1, Snap), false, false); ++Snap; }
		if (Q > 4.1f) { Q = Step % 3 == 2 ? -2.5f : -0.3f; ++Step; Snap = 0; if (Step < 9) { S->SwitchTimer = 0.f; S->SwitchTo((Step % 3 + 2) % 3); } }
		return;
	}
	struct FAct { const TCHAR* Name; float A, B; };
	static const FAct Acts[] = { { TEXT("fermo"), 1.6f, 2.4f }, { TEXT("cammina"), 0.75f, 0.92f }, { TEXT("corre"), 0.75f, 0.88f }, { TEXT("lato"), 0.75f, 0.92f }, { TEXT("indietro"), 0.75f, 0.92f },
		{ TEXT("salta"), 0.22f, 0.55f }, { TEXT("abbassato"), 0.8f, 1.05f }, { TEXT("mira"), 0.7f, 0.9f }, { TEXT("arma1"), 0.62f, 0.78f }, { TEXT("arma2"), 0.62f, 0.78f }, { TEXT("arma3"), 0.62f, 1.5f },
		{ TEXT("ricarica"), 0.35f, 0.75f }, { TEXT("mischia"), 0.12f, 0.24f }, { TEXT("scala"), 0.7f, 1.0f }, { TEXT("scende"), 1.3f, 1.6f }, { TEXT("tela"), 0.35f, 1.2f }, { TEXT("ago"), 0.8f, 1.12f } };
	const int32 Last = Fz == 2 ? UE_ARRAY_COUNT(Acts) : 13;
	if (Act >= Last) { if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeFilm: fine")); FGenericPlatformMisc::RequestExit(false); } return; }
	if (Act >= 13 && Act <= 14 && !bWall) { ++Act; return; }
	const FAct& A = Acts[Act];
	const bool bClimb = Act == 13 || Act == 14;
	const FVector F = FRotator(0.f, Yaw0, 0.f).Vector(), R(-F.Y, F.X, 0.f);
	const bool bFirst = T <= Dt * 1.5f;
	if (bFirst)
	{
		S->bThirdPerson = true;
		S->Teleport(bClimb ? WallAt : Spot); S->Vel = FVector::ZeroVector;
		S->SetView(bClimb ? WallYaw : Yaw0, 0.f);
		Z0 = float(S->GetActorLocation().Z);
		if (Act >= 7 && Act <= 10) { S->SwitchTimer = 0.f; S->SwitchTo(FMath::Clamp(Act - 8, 0, 2)); }
		if (Act == 11) { S->SwitchTimer = 0.f; S->SwitchTo(1); }
		if (Act == 15 || Act == 16)
		{
			for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (It->PlaceId == -7) { It->Destroy(); } }
			for (int32 i = 0; i < 3 && D; ++i)
			{
				if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Spot + F * (700.f + 180.f * i) + FVector(0.f, 0.f, 30.f))) { E->MakeSoldier(0, false); E->DebugCalm(); E->PlaceId = -7; if (i == 0) { Foe = E; } }
			}
			if (Act == 16) { S->SwitchTimer = 0.f; S->SwitchTo(2); }
		}
	}
	const bool bWas = T - Dt < 0.45f && T >= 0.45f;
	switch (Act)
	{
	case 1: In.Move.X = 1.f; break;
	case 2: In.Move.X = 1.f; In.bSprint = true; break;
	case 3: In.Move.Y = 1.f; break;
	case 4: In.Move.X = -1.f; break;
	case 5: In.bJump = T < 0.1f; In.bJumpPressed = bFirst; In.Move.X = 0.6f; break;
	case 6: In.bCrouch = true; In.Move.X = 0.8f; break;
	case 7: In.bAim = true; break;
	case 8: case 9: case 10: In.bFire = T > 0.4f && T < 1.4f; In.bFirePressed = bWas; break;
	case 11: if (bFirst && S->Guns[1].Mag > 1) { S->Guns[1].Ammo = 1; } In.bReload = T > 0.2f && T - Dt <= 0.2f; break;
	case 12: In.bKick = bFirst; break;
	case 13: In.bJump = true; In.bJumpPressed = bFirst; break;
	case 14: In.bJump = true; In.bJumpPressed = bFirst; if (T > 1.f) { In.Move.X = -1.f; } break;
	case 15: case 16:
		if (AEyeTerraEnemy* E = Foe.Get(); E && !E->IsDead()) { const FRotator L = (E->GetCenter() - S->GetEye()).Rotation(); S->SetView(L.Yaw, L.Pitch); }
		if (Act == 15) { In.bFactionKey = T > 0.3f && T - Dt <= 0.3f; } else { In.bFire = T > 0.15f && T < 1.05f; In.bFirePressed = In.bFire && T - Dt <= 0.15f; }
		break;
	default: break;
	}
	if (APlayerController* PC = World->GetFirstPlayerController(); PC && Cam.IsValid())
	{
		const FVector Fw = bClimb ? FRotator(0.f, WallYaw, 0.f).Vector() : F, Rt(-Fw.Y, Fw.X, 0.f);
		const FVector Mid = S->GetActorLocation() + FVector(0.f, 0.f, 95.f), At = Mid + (Rt * 0.9f + Fw * (bClimb ? -0.5f : 0.45f)).GetSafeNormal() * 430.f + FVector(0.f, 0.f, 45.f);
		Cam->SetActorLocationAndRotation(At, (Mid - At).Rotation());
		PC->SetViewTarget(Cam.Get());
		if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; }
	}
	if ((Shot == 0 && T >= A.A) || (Shot == 1 && T >= A.B))
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Film%d%d_%02d_%d"), Fz, S->GetKind(), Act, Shot), false, false);
		if (Act >= 13)
		{
			int32 Alive = 0; float Life = 0.f;
			for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It) { if (It->PlaceId == -7 && !It->IsDead()) { ++Alive; Life += It->GetHealth(); } }
			UE_LOG(LogTemp, Display, TEXT("EyeFilm: %s %d, sale di %.0f cm, mossa %d, vivi %d vita %.0f, attesa tela %.2f, carica %.2f, in volo %d"), A.Name, Shot, float(S->GetActorLocation().Z) - Z0, S->FactionMove, Alive, Life, S->WebWait, S->NeedleT, FEyeClassKit::Flying(S));
		}
		++Shot;
	}
	if (Shot > 1 && T > A.B + 0.12f) { ++Act; Shot = 0; T = 0.f; }
}
