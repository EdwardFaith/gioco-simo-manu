// EYE IN THE SKY - (Claude di Simo) Caccia, navi da sbarco e capsule delle fazioni: vedi Terra/EyeSkyCraft.h.
#include "Terra/EyeSkyCraft.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSurvivor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace EyeSkyCraft
{
	using EyeRobot::EAnim;

	const TCHAR* Letter(int32 Side) { return Side == 1 ? TEXT("O") : (Side == 2 ? TEXT("V") : TEXT("R")); }

	/** Le navi del cielo si vedono da lontano e non fanno ombra (come i cubetti di prima). */
	void Sky(EyeRobot::FSet& S)
	{
		for (EyeRobot::FPart& P : S.Parts) { if (P.C) { P.C->SetCastShadow(false); P.C->bNeverDistanceCull = true; P.C->MarkRenderStateDirty(); } }
	}

	bool Fighter(AActor* Owner, USceneComponent* Root, int32 Side, float K, EyeRobot::FSet& Out)
	{
		const FString F = Letter(Side);
		auto Add = [&](const FString& N, const FVector& L, float S, float HP, EAnim An = EAnim::None, float Sp = 1.f, float Am = 0.f, bool bLeft = false)
		{
			return EyeRobot::Add(Out, Owner, Root, *N, L * K, FRotator::ZeroRotator, S * K, HP, An, Sp, Am, bLeft);
		};
		if (Add(FString::Printf(TEXT("VOL_%s_Caccia"), *F), FVector::ZeroVector, 1.f, 1e9f) < 0) { return false; }
		for (int32 s = 0; s < 2; ++s)
		{
			const bool bL = s == 0;
			if (Side == 1)
			{
				Add(TEXT("INC_O_Ala"), FVector(-60.f, 130.f, 20.f), 0.42f, 2.f, EAnim::Flap, 3.f, 9.f, bL);
				continue;
			}
			if (Side == 2) { Add(TEXT("VOL_V_Ala"), FVector(-20.f, 118.f, 118.f), 1.f, 2.f, EAnim::Flap, 34.f, 15.f, bL); }
			else { Add(TEXT("VOL_R_Ala"), FVector(-20.f, 118.f, 10.f), 1.f, 2.f, EAnim::Flap, 1.3f, 2.f, bL); }
			Add(FString::Printf(TEXT("VOL_%s_Motore"), *F), FVector(-190.f, 210.f, -20.f), 1.f, 2.5f, EAnim::None, 1.f, 0.f, bL);
		}
		if (Side == 1)
		{
			Add(TEXT("INC_O_Anello"), FVector(-20.f, 0.f, 0.f), 0.42f, 3.f, EAnim::Spin, 0.9f);
			Add(TEXT("INC_O_Anello"), FVector(-70.f, 0.f, 0.f), 0.32f, 3.f, EAnim::Spin, -1.4f);
		}
		// battono insieme, non una su e una giu'
		for (EyeRobot::FPart& P : Out.Parts) { P.Phase = 0.f; }
		Sky(Out);
		return true;
	}

	bool Lander(AActor* Owner, USceneComponent* Root, int32 Side, EyeRobot::FSet& Out)
	{
		const FString F = Letter(Side);
		if (EyeRobot::Add(Out, Owner, Root, *FString::Printf(TEXT("VOL_%s_Sbarco"), *F), FVector::ZeroVector, FRotator::ZeroRotator, 10.f, 1e9f) < 0) { return false; }
		for (int32 s = 0; s < 2; ++s)
		{
			for (int32 k = -1; k <= 1; k += 2)
			{
				EyeRobot::Add(Out, Owner, Root, *FString::Printf(TEXT("VOL_%s_Gondola"), *F), FVector(k * 3600.f, 3900.f, 0.f), FRotator::ZeroRotator, 10.f, 3.f, EAnim::None, 1.f, 0.f, s == 0);
			}
			if (Side == 1) { EyeRobot::Add(Out, Owner, Root, TEXT("INC_O_Ala"), FVector(-600.f, 2100.f, 900.f), FRotator::ZeroRotator, 3.6f, 3.f, EAnim::Flap, 1.1f, 6.f, s == 0); }
		}
		for (EyeRobot::FPart& P : Out.Parts) { P.Phase = 0.f; }
		Sky(Out);
		return true;
	}

	bool Pod(AActor* Owner, USceneComponent* Parent, int32 Side, UStaticMeshComponent* (&Out)[2])
	{
		EyeRobot::FSet S;
		for (int32 k = 0; k < 2; ++k)
		{
			if (EyeRobot::Add(S, Owner, Parent, *FString::Printf(TEXT("VOL_%s_%s"), Letter(Side), k ? TEXT("Cassa") : TEXT("Capsula")), FVector::ZeroVector, FRotator::ZeroRotator, 1.f, 1.f) < 0) { return false; }
			Out[k] = S.Parts.Last().C;
			Out[k]->bNeverDistanceCull = true;
		}
		return true;
	}

	void HideBlocks(UEyeBlockMesh* M)
	{
		if (!M) { return; }
		M->bGhost = true;
		M->SetHiddenInGame(true);
		M->SetCastShadow(false);
	}

	int32 Hit(EyeRobot::FSet& S, UEyeBlockMesh* M, const FVector& At, float Radius, const FVector& Carrier, float Damage)
	{
		if (!S.Parts.Num()) { return 0; }
		for (EyeRobot::FPart& P : S.Parts) { if (!P.bGone) { EyeCarve::Hit(P.C, At, FMath::Clamp(Radius * 0.35f, 20.f, 400.f)); } }   // (Claude di Manu) i buchi a cubi
		const uint32 Was = EyeRobot::GoneMask(S);
		const int32 N = EyeRobot::Hit(S, At, Radius * 0.5f, Damage > 0.f ? Damage : (Radius >= 500.f ? 3.f : 1.f));
		const uint32 Now = EyeRobot::GoneMask(S);
		for (int32 i = 0; i < S.Parts.Num(); ++i)
		{
			if (!((Now & ~Was) & (1u << i)) || !S.Parts[i].C) { continue; }
			S.Parts[i].Vel += Carrier;
			const FBoxSphereBounds& B = S.Parts[i].C->Bounds;
			if (M) { M->Blast(B.Origin, B.SphereRadius * 0.5f, false); }
		}
		return N;
	}

	void Fix(EyeRobot::FSet& S)
	{
		EyeRobot::Restore(S);
		for (EyeRobot::FPart& P : S.Parts) { P.HP = P.MaxHP; }
	}

	void Destroy(EyeRobot::FSet& S)
	{
		for (EyeRobot::FPart& P : S.Parts) { if (P.C) { P.C->DestroyComponent(); } }
		S.Parts.Reset();
	}
}

// -------------------------------------------------------------------------------------------------------------------
// PROVA -EyeVelivoliTest (circa 25 s): i tre caccia, le tre navi da sbarco e le capsule in fila davanti alla telecamera; da ogni
// lato si spara verso ogni pezzo (il colpo deve prendere lo scafo), poi colpi veri finche' i pezzi saltano.
// -------------------------------------------------------------------------------------------------------------------
void AEyeSkyWar::CraftTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector O = FVector::ZeroVector;
	const float Was = T;
	T += Dt;
	auto At = [&](float S) { return Was < S && T >= S; };
	auto Look = [&](const FVector& From, const FVector& To)
	{
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (Cam.IsValid() && PC) { Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } }
	};
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	if (T < 2.f) { return; }
	if (O.IsZero()) { O = Me->GetActorLocation() + FVector(0.f, 0.f, 30000.f); }
	// i primi tre caccia fermi in fila
	for (int32 i = 0; i < 3 && i < Fighters.Num() && T < 12.f; ++i)
	{
		FEyeFighter& F = Fighters[i];
		if (F.bFalling || F.Respawn > 0.f) { continue; }
		F.Pos = O + FVector(0.f, (i - 1) * 6200.f, 0.f);
		F.Dir = FVector(1.f, 0.f, 0.f);
		F.Root->SetWorldLocationAndRotation(F.Pos, FRotator::ZeroRotator);
	}
	const FVector OL = O + FVector(0.f, 60000.f, 0.f);
	if (At(2.1f)) { for (int32 s = 0; s < 3; ++s) { ForceLander(OL + FVector(0.f, (s - 1) * 14000.f, -4200.f), s); } }
	for (FEyeLander& L : Landers) { if (L.State) { L.Yaw = 0.f; L.T = 1.f; } }
	if (T < 5.f) { Look(O + FVector(9500.f, -5200.f, 3400.f), O + FVector(0.f, 200.f, 0.f)); }
	else if (T < 8.f)
	{
		const FVector L = OL + FVector(0.f, (FMath::Clamp(FMath::FloorToInt(T - 5.f), 0, 2) - 1) * 14000.f, 0.f);   // una per volta, da vicino (c'e' foschia)
		Look(L + FVector(11500.f, -6500.f, 3200.f), L);
	}
	else if (T < 11.f)
	{
		const FVector P = O + FVector(0.f, -40000.f, 0.f);
		for (int32 i = 0; i < Capitals.Num(); ++i)
		{
			const uint8 Keep = Capitals[i].Sent;
			Capitals[i].Sent = T < 9.5f ? 0 : 5;
			ShowCapsule(Capitals[i], true, P + FVector(0.f, (i - 1) * (T < 9.5f ? 330.f : 900.f), 0.f));
			Capitals[i].Sent = Keep;
		}
		Look(P + (T < 9.5f ? FVector(750.f, -260.f, 330.f) : FVector(1800.f, -700.f, 800.f)), P + FVector(0.f, 0.f, 140.f));
	}
	else if (T < 14.f) { Look(O + FVector(9500.f, -5200.f, 3400.f), O + FVector(0.f, 200.f, 0.f)); }
	else { Look(OL + FVector(17000.f, -11000.f, 5200.f), OL + FVector(0.f, 500.f, -400.f)); }
	if (At(4.4f)) { Shot(TEXT("EyeVelivoli_1caccia")); }
	if (At(5.8f)) { Shot(TEXT("EyeVelivoli_2sbarcoR")); }
	if (At(6.8f)) { Shot(TEXT("EyeVelivoli_2sbarcoS")); }
	if (At(7.6f)) { Shot(TEXT("EyeVelivoli_2sbarcoV")); }
	if (At(9.2f)) { Shot(TEXT("EyeVelivoli_3capsule")); }
	if (At(10.6f)) { Shot(TEXT("EyeVelivoli_4casse")); }
	if (At(8.2f))
	{
		// il colpo prende davvero ogni pezzo che si vede?
		auto Count = [&](const TCHAR* Name, const EyeRobot::FSet& S, float Far)
		{
			int32 Ok = 0, N = 0;
			FString Bad;
			for (int32 i = 0; i < S.Parts.Num(); ++i)
			{
				if (!S.Parts[i].C) { continue; }
				const FBoxSphereBounds& B = S.Parts[i].C->Bounds;
				for (const FVector& D : { FVector(1.f, 0.3f, 0.2f), FVector(0.2f, 0.4f, -1.f), FVector(0.3f, 0.1f, 1.f) })
				{
					const FVector From = B.Origin + D.GetSafeNormal() * Far;
					FVector H;
					++N;
					if (RayHit(From, -D.GetSafeNormal(), Far * 1.4f, H)) { ++Ok; } else { Bad += FString::Printf(TEXT(" %d"), i); }
				}
			}
			UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: %s, pezzi %d, colpi a segno %d/%d%s%s"), Name, S.Parts.Num(), Ok, N, Bad.IsEmpty() ? TEXT("") : TEXT(", a vuoto sui pezzi"), *Bad);
		};
		for (int32 i = 0; i < 3 && i < Fighters.Num(); ++i) { Count(*FString::Printf(TEXT("caccia %d"), Fighters[i].Side), Fighters[i].Craft, 9000.f); }
		for (const FEyeLander& L : Landers) { Count(*FString::Printf(TEXT("sbarco %d"), L.Side), L.Craft, 20000.f); }
		for (const FEyeLander& L : Landers)
		{
			// chi cammina o vola contro lo scafo e i reattori viene spinto fuori
			int32 Ok = 0;
			for (const FVector& Q : { FVector(0.f, 1900.f, 0.f), FVector(3600.f, 3900.f, 0.f), FVector(-3600.f, -3900.f, 300.f) }) { FVector P = L.Root->GetComponentTransform().TransformPosition(Q); Ok += PushHull(P, 100.f, -1) ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: sbarco %d solido %d/3"), L.Side, Ok);
		}
	}
	if (At(11.2f))
	{
		for (int32 i = 0; i < 3 && i < Fighters.Num(); ++i)
		{
			// fucilate sull'ala destra: deve staccarsi prima che cada il caccia
			FEyeFighter& F = Fighters[i];
			int32 N = 0;
			while (N < 12 && EyeRobot::GoneMask(F.Craft) == 0 && !F.bFalling && F.Craft.Parts.Num() > 2) { TakeShot(F.Craft.Parts[2].C->Bounds.Origin, false, 110.f); ++N; }
			const bool bFirst = !F.bFalling;
			const uint32 Mask = EyeRobot::GoneMask(F.Craft);
			UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: caccia %d, pezzi staccati %x dopo %d colpi, ancora in volo %d"), F.Side, Mask, N, bFirst ? 1 : 0);
		}
		for (FEyeLander& L : Landers)
		{
			if (L.Craft.Parts.Num() < 2) { continue; }
			for (int32 k = 0; k < 2; ++k) { TakeShot(L.Craft.Parts[1].C->Bounds.Origin, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: sbarco %d, pezzi staccati %x, vita %.1f"), L.Side, EyeRobot::GoneMask(L.Craft), L.HP);
		}
		// una capsula abbattuta non sbarca nessuno
		if (Capitals.Num())
		{
			FEyeCapital& C = Capitals[0];
			const uint8 Before = C.Sent;
			ShowCapsule(C, true, O + FVector(0.f, -40000.f, 0.f));
			for (int32 k = 0; k < 4 && C.Sent == Before; ++k) { TakeShot(C.Capsule->GetComponentLocation() + FVector(0.f, 0.f, 140.f), false, 110.f); }
			UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: capsula abbattuta %d"), C.Sent == Before + 1 ? 1 : 0);
		}
	}
	if (At(11.6f)) { Shot(TEXT("EyeVelivoli_5colpiti")); }
	if (At(14.2f)) { for (int32 k = 0; k < 12 && Landers.Num() && Landers[0].State; ++k) { TakeShot(Landers[0].Pos, true); } UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: nave da sbarco 0 distrutta %d"), Landers.Num() && Landers[0].State == 0 ? 1 : 0); }
	if (At(15.f)) { Shot(TEXT("EyeVelivoli_6distrutta")); }
	if (At(16.f))
	{
		if (Landers.Num()) { ForceLander(OL, 0); UE_LOG(LogTemp, Display, TEXT("EyeVelivoliTest: rinasce intera %d"), EyeRobot::GoneMask(Landers[0].Craft) == 0 ? 1 : 0); }
		FPlatformMisc::RequestExit(false);
	}
}
