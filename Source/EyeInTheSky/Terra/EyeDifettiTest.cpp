// EYE IN THE SKY - (Claude di Manu) LA PROVA DEI DIFETTI: -EyeDifettiTest. Si chiude da sola ("EyeDifetti: FINE").
//  1 chi perde uno stinco cade   2 i mezzi dei nemici non si guidano, il gundam senza una gamba si rovescia
//  3 torrette sul tetto e scudo a senso unico   4 tre colossi nemici in citta': sparano, si fanno male, abbattono i palazzi
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

void EyeDefectsTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0, Pt = -1, Shots = 0;
	static FVector At, Fw;
	static TWeakObjectPtr<AEyeTerraEnemy> Man[4];
	static TWeakObjectPtr<AEyeVehicle> Foe, Own;
	static TWeakObjectPtr<AEyeGiant> G[3];
	static TWeakObjectPtr<ACameraActor> Cam;
	static int32 Cells[3];
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
	AEyeWar* War = AEyeWar::Get(Ctx);
	const EyeConquest::FLayout* L = EyeConquest::Get(Ctx);
	if (!World || !Me || !W || !D || !War || !L || !Me->IsReady() || Step >= 99) { return; }
	T += Dt;
	Me->bGodMode = true;
	APlayerController* PC = World->GetFirstPlayerController();
	auto Say = [](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeDifetti: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Shot = [](const FString& N) { FScreenshotRequest::RequestScreenshot(TEXT("Difetti_") + N, false, false); };
	auto Next = [&](int32 N) { Step = N; T = 0.f; };
	auto Past = [&](float X) { return T > X && T - Dt <= X; };
	auto Look = [&](const FVector& From, const FVector& To)
	{
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		Cam->SetActorLocationAndRotation(From, (To - From).Rotation());
		if (PC && PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); }
	};
	const int32 F = Me->GetFaction();
	switch (Step)
	{
	case 0:
		if (T < 12.f) { return; }
		Fw = Me->GetActorForwardVector().GetSafeNormal2D();
		At = Me->GetActorLocation() + Fw * 1500.f;
		for (int32 i = 0; i < 4; ++i)
		{
			FVector P = At + FVector(-Fw.Y, Fw.X, 0.f) * (i - 1.5f) * 250.f;
			P.Z = W->GroundZ(P) + 5.f;
			Man[i] = D->SpawnEnemy(i == 3 ? EEyeEnemyKind::Spider : EEyeEnemyKind::Bandit, P);
		}
		Next(1);
		break;
	case 1:
		if (Past(1.5f))
		{
			for (int32 i = 0; i < 4; ++i)
			{
				AEyeTerraEnemy* E = Man[i].Get();
				if (!E) { continue; }
				// il pezzo piu' basso che si vede: lo stinco (al ragno: tanti colpi alle zampe)
				for (int32 n = 0; n < (i == 3 ? 40 : 6) && !E->IsDead(); ++n)
				{
					TArray<UStaticMeshComponent*> Ms;
					E->GetComponents<UStaticMeshComponent>(Ms);
					UStaticMeshComponent* Low = nullptr;
					for (UStaticMeshComponent* M : Ms) { if (M->IsCollisionEnabled() && (!Low || M->Bounds.Origin.Z < Low->Bounds.Origin.Z)) { Low = M; } }
					if (!Low || E->IsCrawling()) { break; }
					FHitResult H; H.ImpactPoint = Low->Bounds.Origin; H.Component = Low;
					E->TakeDamage(22.f, FPointDamageEvent(22.f, H, Fw, nullptr), nullptr, Me);
				}
			}
		}
		if (Past(1.9f)) { Look(At - Fw * 700.f + FVector(0.f, 0.f, 260.f), At); }
		if (Past(3.2f))
		{
			for (int32 i = 0; i < 4; ++i) { const AEyeTerraEnemy* E = Man[i].Get(); Say(E && (E->IsDead() || E->IsCrawling() || i == 3), FString::Printf(TEXT("soldato %d colpito allo stinco: morto %d, a terra %d"), i, E && E->IsDead() ? 1 : 0, E && E->IsCrawling() ? 1 : 0)); }
			Shot(TEXT("1_stinco"));
		}
		if (T > 4.2f)
		{
			for (TWeakObjectPtr<AEyeTerraEnemy>& E : Man) { if (E.IsValid()) { E->Destroy(); } }
			const FVector Side(-Fw.Y, Fw.X, 0.f);
			FVector A = At + Fw * 1500.f + Side * 900.f, B = At + Fw * 1500.f - Side * 900.f;
			A.Z = W->GroundZ(A); B.Z = W->GroundZ(B);
			Foe = AEyeVehicle::SpawnMech(World, (F + 1) % 3, A, (-Fw).Rotation().Yaw);
			Own = AEyeVehicle::SpawnMech(World, F, B, (-Fw).Rotation().Yaw);
			Next(2);
		}
		break;
	case 2:
	{
		AEyeVehicle* V = Foe.Get();
		if (!V) { Say(false, TEXT("il gundam nemico non c'e'")); Next(3); return; }
		Look(At - Fw * 1300.f + FVector(0.f, 0.f, 700.f), V->GetActorLocation() + FVector(0.f, 0.f, 350.f));
		if (Past(1.5f))
		{
			V->Enter(Me);
			Say(Me->GetDriving() == nullptr, TEXT("sul gundam dei nemici non si sale"));
			if (Own.IsValid()) { Own->Enter(Me); Say(Me->GetDriving() == Own.Get(), TEXT("sul gundam dei miei si sale")); if (Me->GetDriving()) { Own->Exit(); } }
			if (PC && Cam.IsValid()) { PC->SetViewTarget(Cam.Get()); }
		}
		if (Past(2.5f))
		{
			int32 n = 0;
			for (; n < 60 && !V->MechFallen() && !V->IsWrecked(); ++n)
			{
				FHitResult H; H.ImpactPoint = V->GetActorTransform().TransformPosition(FVector(30.f, 95.f, 180.f));
				V->TakeDamage(60.f, FPointDamageEvent(60.f, H, Fw, nullptr), nullptr, Me);
			}
			Say(V->MechFallen() && !V->IsWrecked(), FString::Printf(TEXT("gundam: gamba spezzata dopo %d colpi da 60"), n));
		}
		if (Past(3.3f)) { Shot(TEXT("2_gundam_cade")); }
		// su un PC lento la caduta dura di piu': si aspetta che tocchi terra
		static float Down = 0.f;
		if (Down <= 0.f && T > 3.5f && (V->IsWrecked() || T > 20.f)) { Down = T; Say(V->IsWrecked(), TEXT("il gundam e' caduto e si e' sfasciato")); Shot(TEXT("2_gundam_a_terra")); }
		if (Down > 0.f && T > Down + 1.f) { Next(3); }
		break;
	}
	case 3:
		if (Pt < 0)
		{
			float Best = 1e18f;
			for (int32 p = 0; p < L->Points.Num(); ++p)
			{
				if (EyeConquest::PointOwner(Ctx, p) < 0 || EyeConquest::PointOwner(Ctx, p) > 2 || !EyeConquest::IsShielded(Ctx, p)) { continue; }
				const float Q = FVector::DistSquared2D(L->Points[p].BarracksFeet(), Me->GetActorLocation());
				if (Q < Best) { Best = Q; Pt = p; }
			}
			if (Pt < 0) { Say(false, TEXT("nessuna caserma con lo scudo")); Next(4); return; }
			Me->Teleport(L->Points[Pt].BarracksDoor() + FVector(0.f, 0.f, 200.f));
			T = 0.f;
		}
		{
			const FVector Feet = L->Points[Pt].BarracksFeet(), Out = (L->Points[Pt].BarracksDoor() - Feet).GetSafeNormal2D(), Side(-Out.Y, Out.X, 0.f);
			const float H = L->Points[Pt].Half;
			if (T > 5.f && T < 12.f) { Look(Feet + Out * (H + 1900.f) + Side * 1500.f + FVector(0.f, 0.f, 2700.f), Feet + FVector(0.f, 0.f, 700.f)); }
			if (Past(10.f))
			{
				int32 Roof = 0;
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector Q = War->FlakFeet(Pt, k);
					const bool bIn = FMath::Abs((Q - Feet) | Out) < H && FMath::Abs((Q - Feet) | Side) < H;
					Roof += bIn && Q.Z - Feet.Z > 350.f && War->FlakHeld(Pt, k) ? 1 : 0;
					UE_LOG(LogTemp, Display, TEXT("EyeDifetti: torretta %d a %.1f m dal centro, alta %.1f m, tetto sotto %d"), k, FVector::Dist2D(Q, Feet) / 100.f, (Q.Z - Feet.Z) / 100.f, War->FlakHeld(Pt, k) ? 1 : 0);
				}
				Say(Roof == 4, FString::Printf(TEXT("torrette sul tetto: %d di 4"), Roof));
				const FVector In = Feet + FVector(0.f, 0.f, 500.f), Ex = Feet + Out * (H + 3000.f) + FVector(0.f, 0.f, 500.f);
				FVector Hit;
				const bool bStop = AEyeWar::ShieldHit(Ctx, Ex, In, Hit);
				Say(bStop, FString::Printf(TEXT("da fuori lo scudo ferma il colpo (a %.0f m dal centro)"), FVector::Dist2D(Hit, Feet) / 100.f));
				Say(!AEyeWar::ShieldHit(Ctx, In, Ex, Hit), TEXT("da dentro si spara fuori"));
				Shot(TEXT("3_torrette"));
			}
			if (Past(12.f)) { Look(Feet - Out * (H + 1300.f) - Side * 1300.f + FVector(0.f, 0.f, 1900.f), Feet + FVector(0.f, 0.f, 900.f)); }
			if (Past(12.5f)) { Shot(TEXT("3_torrette_dietro")); }
			if (T > 13.5f)
			{
				// i colossi attorno alla stessa citta': i palazzi stanno in mezzo
				for (int32 f = 0; f < 3; ++f) { FVector P = Feet + FRotator(0.f, f * 120.f, 0.f).RotateVector(Out) * 14000.f; P.Z = W->GroundZ(P); G[f] = AEyeGiant::SpawnAt(World, P, (Feet - P).Rotation().Yaw, f); Cells[f] = -1; }
				Next(4);
			}
		}
		break;
	case 4:
	{
		const int32 k = (int32)(T / 6.f) % 3;
		if (AEyeGiant* Gi = G[k].Get())
		{
			const FVector C = Gi->GetActorLocation() + FVector(0.f, 0.f, k == 2 ? 1500.f : 2600.f);
			Look(C - Gi->GetActorForwardVector() * 6500.f + Gi->GetActorRightVector() * 3500.f + FVector(0.f, 0.f, 1700.f), C + Gi->GetActorForwardVector() * 2500.f);
		}
		for (int32 f = 0; f < 3; ++f) { if (G[f].IsValid() && Cells[f] < 0 && T > 2.f) { Cells[f] = G[f]->GetCellCount(); } }
		if (T > 4.f + Shots * 6.f && Shots < 9) { Shot(FString::Printf(TEXT("4_colosso%d_%d"), k, Shots)); ++Shots; }
		if (T > 58.f)
		{
			for (int32 f = 0; f < 3; ++f) { Say(!G[f].IsValid() || G[f]->GetCellCount() < Cells[f], FString::Printf(TEXT("%s: blocchi del corpo da %d a %d"), AEyeGiant::NameOf(f), Cells[f], G[f].IsValid() ? G[f]->GetCellCount() : 0)); }
			UE_LOG(LogTemp, Display, TEXT("EyeDifetti: FINE"));
			Step = 99;
			FPlatformMisc::RequestExit(false);
		}
		break;
	}
	default: break;
	}
}
