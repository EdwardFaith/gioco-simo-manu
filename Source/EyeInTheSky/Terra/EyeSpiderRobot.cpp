// EYE IN THE SKY - (Claude di Simo) I RAGNI ROBOT (rif. 12): il corpo fatto in Blender (Tools/ragni_blender.py) sulle giunture del ragno
// di AEyeTerraEnemy, i propulsori verdi, e la prova -EyeRagniTest. Le scatole di prima restano, nascoste, per i colpi.
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeRobotParts.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Net/EyeNet.h"

void AEyeTerraEnemy::ApplySpiderModel()
{
	if (Torso == INDEX_NONE || !ModelOn(Torso, TEXT("RAG_Corpo"), FVector::ZeroVector)) { return; }
	bModelBody = true;
	ModelOn(Head, TEXT("RAG_Testa"), FVector::ZeroVector);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (!Parts[i].Pivot || Crest.Contains(i)) { continue; }   // le creste dei ragni selvatici restano a cubetti
		if (Parts[i].bLeg) { ModelOn(i, Legs.Contains(i) ? TEXT("RAG_Femore") : TEXT("RAG_Tibia"), FVector::ZeroVector); }
		for (USceneComponent* Ch : Parts[i].Pivot->GetAttachChildren())
		{
			if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { B->SetVisibility(false); EyeBlocks::Sleep(B); }
		}
	}
	// due propulsori sotto, due dietro
	for (int32 k = 0; k < 4; ++k)
	{
		const float Side = (k & 1) ? 1.f : -1.f;
		UStaticMeshComponent* J = k < 2 ? ModelOn(Torso, TEXT("RAG_Fiamma"), FVector(-40.f, Side * 18.f, -20.f))
			: ModelOn(Torso, TEXT("RAG_Fiamma"), FVector(-109.f, Side * 17.f, 9.f), FRotator(-90.f, 0.f, 0.f));
		if (!J) { continue; }
		J->ComponentTags.Remove(TEXT("EyeModel"));   // non vola via come un pezzo del corpo: si spegne
		J->SetCastShadow(false);
		J->SetVisibility(false);
		Jets.Add(J);
	}
}

bool AEyeTerraEnemy::JetsOn() const
{
	if (Kind != EEyeEnemyKind::Spider || bDead || DownTime > 0.f) { return false; }
	return HasAuthority() ? (JetTime > 0.f || (LeapTime > 0.3f && !MoveState.bGround)) : bNetJet;
}

bool AEyeTerraEnemy::StartJet(float Seconds)
{
	if (Kind != EEyeEnemyKind::Spider || bDead || JetRest > 0.f || JetTime > 0.f) { return false; }
	JetTime = Seconds;
	JetRest = Seconds + FMath::FRandRange(5.f, 9.f);
	Vel.Z = FMath::Max((float)Vel.Z, 380.f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("spider_screech"), GetCenter(), 0.8f, 0.8f, 5000.f); }
	return true;
}

void AEyeTerraEnemy::TickSpiderModel(float Dt)
{
	const bool bOn = JetsOn();
	JetGlow = FMath::FInterpTo(JetGlow, bOn ? 1.f : 0.f, Dt, bOn ? 14.f : 7.f);
	const float Run = bDead || DownTime > 0.f || bClimbing ? 0.f : FMath::Clamp((ModelSpeed - 500.f) / 500.f, 0.f, 1.f) * 0.4f;
	const float T = GetWorld()->GetTimeSeconds();
	const bool bBody = Torso != INDEX_NONE && !Parts[Torso].bDetached;
	for (int32 k = 0; k < Jets.Num(); ++k)
	{
		UStaticMeshComponent* J = Jets[k].Get();
		if (!J) { continue; }
		const float A = bBody ? (k < 2 ? JetGlow : FMath::Max(JetGlow, Run)) : 0.f;
		const bool bShow = A > 0.06f;
		if (J->GetVisibleFlag() != bShow) { J->SetVisibility(bShow); }
		if (bShow) { J->SetRelativeScale3D(FVector(0.7f + 0.3f * A, 0.7f + 0.3f * A, A * (1.f + 0.25f * FMath::Sin(T * 47.f + k * 1.9f)))); }
	}
	JetSmoke -= Dt;
	if (JetGlow > 0.6f && JetSmoke <= 0.f)
	{
		JetSmoke = 0.12f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(GetActorLocation() + FVector(0.f, 0.f, 45.f), FVector(0.f, 0.f, -1.f), 3, FLinearColor(0.25f, 1.f, 0.4f), 500.f); }
	}
}

// ----------------------------------------------------------------------
// -EyeRagniTest (circa 45 s): tre ragni e il compagno (foto), uno vola coi propulsori, a uno si staccano le zampe, uno muore
// ----------------------------------------------------------------------
void AEyeTerraEnemy::RagniTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, TopZ = 0.f, BaseZ = 0.f;
	static int32 Step = 0, JetFrames = 0;
	static TWeakObjectPtr<AEyeTerraEnemy> R[3];
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Base, Fwd, Right;
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
	if (!W || !Me || !D || !VW) { return; }
	if (EyeNet::IsClient(Ctx))
	{
		// chi e' entrato: gli stessi ragni, coi modelli, le zampe perse e le fiamme
		static float Next = 0.f;
		static int32 Seen = 0;
		T += Dt;
		for (TActorIterator<AEyeTerraEnemy> It(W); It; ++It) { Seen += It->Kind == EEyeEnemyKind::Spider && It->JetsOn() ? 1 : 0; }
		static TMap<FString, int32> Last;
		for (TActorIterator<AEyeTerraEnemy> It(W); It; ++It)
		{
			if (It->Kind != EEyeEnemyKind::Spider) { continue; }
			int32& L = Last.FindOrAdd(It->GetName(), -1);
			if (L != It->Net.Flags) { L = It->Net.Flags; UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: OSPITE %.1f s, %s stato %d a quota %.1f m"), T, *It->GetName(), L, It->GetActorLocation().Z / 100.f); }
		}
		if (T < Next) { return; }
		Next = T + 2.f;
		FString L;
		for (TActorIterator<AEyeTerraEnemy> It(W); It; ++It)
		{
			if (It->Kind != EEyeEnemyKind::Spider) { continue; }
			int32 N = 0;
			for (int32 k : It->Legs) { N += It->Parts[k].bDetached ? 0 : 1; }
			L += FString::Printf(TEXT(" [modelli %d zampe %d morto %d]"), It->bModelBody ? 1 : 0, N, It->bDead ? 1 : 0);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: OSPITE %.0f s, fiamme viste %d:%s"), T, Seen, *L);
		return;
	}
	if (W->GetNetMode() == NM_ListenServer && Step == 0) { TArray<AEyeSurvivor*> Ps; EyeNet::Survivors(Ctx, Ps); if (Ps.Num() < 2) { return; } }
	T += Dt;
	APlayerController* PC = W->GetFirstPlayerController();
	auto Ground = [VW](FVector P) { P.Z = VW->GroundZ(P); return P; };
	if (Step == 0)
	{
		if (T < 9.f) { return; }
		Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
		Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		Base = Ground(Me->GetActorLocation() + Fwd * 1400.f);
		for (int32 i = 0; i < 3; ++i)
		{
			R[i] = D->SpawnEnemy(EEyeEnemyKind::Spider, Ground(Base + Right * (i - 1) * 420.f), i == 2 ? 3 : 0);
			if (!R[i].IsValid()) { continue; }
			R[i]->SetTeam(EyeTeam::Allies, false);
			R[i]->bWaiting = true;
			R[i]->Yaw = (-Fwd).Rotation().Yaw + (i - 1) * 25.f;
		}
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Ctx)) { AEyeSpiderBot::TestForm = 2; Bot->bStay = true; Bot->PlaceAt(Ground(Base - Fwd * 420.f - Right * 420.f), (-Fwd).Rotation().Yaw + 40.f); }
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		Step = 1;
		return;
	}
	if (!Cam.IsValid()) { return; }
	auto Look = [&](const FVector& From, const FVector& At) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC && PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } };
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeRagni_%s"), Name), true, false); };
	auto LegsOf = [](const AEyeTerraEnemy* E) { int32 N = 0; for (int32 L : E->Legs) { N += E->Parts[L].bDetached ? 0 : 1; } return N; };
	AEyeTerraEnemy* A = R[0].Get();
	AEyeTerraEnemy* B = R[1].Get();
	const FVector Up(0.f, 0.f, 1.f);
	if (Step == 1)
	{
		Look(Base - Fwd * 900.f + Right * 260.f + Up * 260.f, Base - Fwd * 100.f - Right * 60.f + Up * 60.f);
		if (T > 13.f)
		{
			int32 Models = 0;
			if (B) { for (UActorComponent* C : B->GetComponents()) { Models += C && C->ComponentHasTag(TEXT("EyeModel")) ? 1 : 0; } }
			UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: ragni %d %d %d, modelli %d (devono essere 18), zampe %d, forma del compagno %d"), A ? 1 : 0, B ? 1 : 0, R[2].IsValid() ? 1 : 0, Models, B ? LegsOf(B) : -1, AEyeSpiderBot::CurrentForm(Ctx));
			Shot(TEXT("gruppo")); Step = 2;
		}
	}
	else if (Step == 2)
	{
		const FVector P = B ? B->GetActorLocation() : Base;
		Look(P - Fwd * 330.f + Right * 190.f + Up * 150.f, P + Up * 70.f);
		if (T > 15.f) { Shot(TEXT("vicino")); Step = 3; }
	}
	else if (Step == 3)
	{
		const FVector P = B ? B->GetActorLocation() : Base;
		Look(P + Fwd * 360.f + Right * 260.f + Up * 240.f, P + Up * 60.f);
		if (T > 17.f)
		{
			Shot(TEXT("dietro"));
			BaseZ = A ? A->GetActorLocation().Z : 0.f;
			TopZ = BaseZ;
			UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: propulsori accesi %d (secondo %.1f)"), A && A->StartJet(2.2f) ? 1 : 0, T);
			Step = 4;
		}
	}
	else if (Step == 4 || Step == 5)
	{
		if (A) { TopZ = FMath::Max(TopZ, (float)A->GetActorLocation().Z); JetFrames += A->JetsOn() ? 1 : 0; }
		const FVector P = A ? A->GetActorLocation() : Base;
		Look(P - Fwd * 420.f + Right * 260.f - Up * 60.f, P + Up * 60.f);
		if (Step == 4 && T > 18.4f) { Shot(TEXT("vola")); Step = 5; }
		if (Step == 5 && T > 22.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: salito di %.1f m, %d fotogrammi coi propulsori, adesso a %.1f m da terra"), (TopZ - BaseZ) / 100.f, JetFrames, A ? (A->GetActorLocation().Z - VW->GroundZ(A->GetActorLocation())) / 100.f : -1.f);
			if (B)
			{
				for (int32 k = 0; k < 2; ++k)
				{
					int32 Hits = 0;
					const int32 Leg = B->Legs[k * 5];
					while (!B->Parts[Leg].bDetached && ++Hits < 20)
					{
						FPointDamageEvent Ev;
						Ev.ShotDirection = Right;
						Ev.HitInfo.ImpactPoint = B->Parts[Leg].Pivot->GetComponentLocation();
						Ev.HitInfo.Component = B->Parts[Leg].Meshes.Num() ? B->Parts[Leg].Meshes[0] : nullptr;
						B->TakeDamage(20.f, Ev, nullptr, nullptr);
					}
					UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: zampa %d staccata con %d colpi da 20, zampe rimaste %d, vita %.0f"), k * 5, Hits, LegsOf(B), B->Health);
				}
			}
			Step = 6;
		}
	}
	else if (Step == 6)
	{
		const FVector P = B ? B->GetActorLocation() : Base;
		Look(P - Fwd * 380.f + Right * 220.f + Up * 200.f, P + Up * 50.f);
		if (T > 23.f) { Shot(TEXT("zampe")); Step = 7; }
	}
	else if (Step == 7 && T > 24.f)
	{
		if (AEyeTerraEnemy* C = R[2].Get()) { FPointDamageEvent Ev; Ev.ShotDirection = Fwd; Ev.HitInfo.ImpactPoint = C->GetCenter(); C->TakeDamage(5000.f, Ev, nullptr, nullptr); }
		if (B) { B->Die(Fwd, nullptr, 0); }
		Step = 8;
	}
	else if (Step == 8)
	{
		Look(Base - Fwd * 600.f + Right * 500.f + Up * 330.f, Base + Right * 200.f + Up * 30.f);
		if (T > 26.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: morti %d %d"), B && B->bDead ? 1 : 0, !R[2].IsValid() || R[2]->bDead ? 1 : 0);
			Shot(TEXT("morti"));
			// un ragno nemico lontano 25 m: deve usare i propulsori da solo e arrivare
			R[2] = D->SpawnEnemy(EEyeEnemyKind::Spider, Ground(Base + Fwd * 1300.f), 0);
			JetFrames = 0;
			T = 26.f;
			Step = 9;
		}
	}
	else if (Step == 9)
	{
		if (T > 26.5f && PC && PC->GetViewTarget() != Me) { PC->SetViewTarget(Me); }
		if (AEyeTerraEnemy* E = R[2].Get())
		{
			static float Near = 1e9f, Said = 0.f;
			Near = FMath::Min(Near, (float)FVector::Dist(E->GetActorLocation(), Me->GetActorLocation()));
			if (T > Said) { Said = T + 2.f; UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: nemico a %.1f m (minimo %.1f), sveglio %d, fazione %d ostile %d"), FVector::Dist(E->GetActorLocation(), Me->GetActorLocation()) / 100.f, Near / 100.f, E->bAlerted ? 1 : 0, E->Team, E->IsHostileTo(Me) ? 1 : 0); }
			JetFrames += E->JetsOn() ? 1 : 0;
			Me->SetView((E->GetActorLocation() - Me->GetActorLocation()).Rotation().Yaw, FMath::Clamp((float)(E->GetCenter() - Me->GetActorLocation() - FVector(0, 0, 150)).Rotation().Pitch, -30.f, 60.f));
			static bool bShot = false;
			if (!bShot && JetFrames > 25) { bShot = true; Shot(TEXT("attacca")); }
		}
		if (T > 37.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeRagniTest: il nemico ha usato i propulsori per %d fotogrammi, e' a %.1f m da me, la mia vita %.0f"), JetFrames, R[2].IsValid() ? FVector::Dist(R[2]->GetActorLocation(), Me->GetActorLocation()) / 100.f : -1.f, Me->GetHealth());
			Step = 10;
		}
	}
	else if (Step == 10 && T > 38.f) { FGenericPlatformMisc::RequestExit(false); Step = 11; }
}
