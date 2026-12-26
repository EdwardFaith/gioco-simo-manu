// EYE IN THE SKY - (Claude di Manu) I GIOCATORI SONO FATTI DI CUBETTI ANCHE LORO.
//
// Dove un colpo prende un giocatore il suo corpo si apre a cubetti, come quello dei soldati (Core/EyeCarve). I buchi li decide il
// computer di chi e' stato colpito (AEyeSurvivor::AddHole) e viaggiano nella posa: li vedono tutti, anche chi arriva dopo.
// Si richiudono da soli, uno alla volta, quando la vita e' tornata; morendo si riparte interi. Prova in due: -EyeFeriteTest.
#include "Net/EyeAvatar.h"

#include "Core/EyeCarve.h"
#include "Net/EyeNet.h"
#include "Terra/EyeSurvivor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

uint32 FEyeAvatar::PackHole(const FVector& L, float R)
{
	auto B = [](double V) { return (uint32)(uint8)FMath::Clamp(FMath::RoundToInt(V), 0, 255); };
	return B(L.X + 128.0) | (B(L.Y + 128.0) << 8) | (B(L.Z) << 16) | (B(R * 8.f) << 24);
}

FVector FEyeAvatar::UnpackHole(uint32 H, float& R)
{
	R = (H >> 24) / 8.f;
	return FVector((double)(H & 255) - 128.0, (double)((H >> 8) & 255) - 128.0, (double)((H >> 16) & 255));
}

void FEyeAvatar::SetHoles(const TArray<uint32>& Holes, const FTransform& Body)
{
	if (!Root || !Owner || Holes == ShownHoles || !Root->IsVisible()) { return; }
	TInlineComponentArray<UStaticMeshComponent*> Skin;
	for (USceneComponent* C : AllComps) { if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) { Skin.Add(M); } }
	// uno si e' richiuso (o sono altri): si torna interi e si rifanno quelli rimasti
	bool bLess = Holes.Num() < ShownHoles.Num();
	for (int32 i = 0; !bLess && i < ShownHoles.Num(); ++i) { bLess = (Holes[i] & 0xFFFFFF) != (ShownHoles[i] & 0xFFFFFF); }
	if (bLess) { SkinBody.Heal(); for (UStaticMeshComponent* M : Skin) { EyeCarve::Heal(M); } ShownHoles.Reset(); }
	for (int32 i = 0; i < Holes.Num(); ++i)
	{
		if (ShownHoles.IsValidIndex(i) && ShownHoles[i] == Holes[i]) { continue; }
		float R;
		const FVector At = Body.TransformPosition(UnpackHole(Holes[i], R));
		int32 N = SkinBody.Hit(At, R) ? 1 : 0;
		UStaticMeshComponent* Near = nullptr;
		float Best = 90.f;
		for (UStaticMeshComponent* M : Skin)
		{
			if (!M->IsVisible() || M->bHiddenInGame || !M->GetStaticMesh()) { continue; }
			if (EyeCarve::Hit(M, At, R)) { ++N; continue; }
			const float D = FMath::Sqrt((float)M->Bounds.GetBox().ComputeSquaredDistanceToPoint(At));
			if (D < Best && M->GetMaterial(0) && M->GetMaterial(0)->GetName().StartsWith(TEXT("M_Corpo"))) { Best = D; Near = M; }
		}
		// il corpo si muove (il colpo ha preso l'aria accanto): il pezzo piu' vicino
		if (!N && Near) { EyeCarve::Hit(Near, Near->Bounds.GetBox().GetClosestPointTo(At), R); }
	}
	ShownHoles = Holes;
}

void AEyeSurvivor::AddHole(const FVector& World, float Damage)
{
	const FTransform T(FRotator(0.f, Yaw, 0.f), GetActorLocation());
	const float R = FMath::Clamp(5.f + Damage * 0.35f, 5.5f, 13.f);
	FVector L = T.InverseTransformPosition(World);
	L = FVector(FMath::Clamp(L.X, -60.0, 60.0), FMath::Clamp(L.Y, -60.0, 60.0), FMath::Clamp(L.Z, 6.0, 200.0));
	HoleCloseIn = 5.f;
	int32 Near = INDEX_NONE;
	float Best = 1e9f;
	for (int32 i = 0; i < Holes.Num(); ++i)
	{
		float Q;
		const float D = FVector::Dist(FEyeAvatar::UnpackHole(Holes[i], Q), L) - Q;
		if (D < Best) { Best = D; Near = i; }
	}
	if (Near != INDEX_NONE && (Best < R * 0.2f || Holes.Num() >= 8))
	{
		// accanto a uno che c'e' gia': si allarga
		float Q;
		const FVector P = FEyeAvatar::UnpackHole(Holes[Near], Q);
		Holes[Near] = FEyeAvatar::PackHole(P, FMath::Min(FMath::Pow(Q * Q * Q + R * R * R, 1.f / 3.f), 20.f));
		return;
	}
	Holes.Add(FEyeAvatar::PackHole(L, R));
}

void AEyeSurvivor::TickHoles(float Dt)
{
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeFeriteTest"));
	if (bTest && !bRemote) { HolesTest(Dt); }
	if (Holes.Num() == 0 || bDead || Health < 99.f || (HoleCloseIn -= Dt) > 0.f) { return; }
	HoleCloseIn = 2.5f;
	Holes.RemoveAt(0);
}

// -EyeFeriteTest (su tutti e due): chi ospita va davanti all'altro e lo colpisce sei volte; foto Ferite_<n>. I buchi contati devono
// essere gli stessi, poi si richiudono.
void AEyeSurvivor::HolesTest(float Dt)
{
	static float T = 0.f, Tell = 0.f;
	static int32 Step = 0;
	if (!IsReady()) { return; }
	T += Dt;
	AEyeSurvivor* O = nullptr;
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It) { if (It->IsRemoteCopy()) { O = *It; } }
	if ((Tell += Dt) > 2.f)
	{
		Tell = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeFerite %s: miei buchi %d, buchi dell'altro %d (vita %.0f), aspetto mio %08X, dell'altro %08X"), HasAuthority() ? TEXT("OSPITE") : TEXT("CLIENTE"), Holes.Num(), O ? O->Pose.Holes.Num() : -1, Health, Style, O ? O->Pose.Style : 0u);
	}
	if (!HasAuthority())
	{
		// chi viene fotografato si gira dove c'e' piu' spazio davanti
		if (Step == 0 && T > 4.f)
		{
			Step = 1;
			float Best = -1.f, BestYaw = 0.f;
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector A = GetActorLocation() + FVector(0, 0, 105.f), B = A + FRotator(0.f, k * 22.5f, 0.f).Vector() * 600.f;
				FHitResult H; FCollisionQueryParams Q; Q.AddIgnoredActor(this);
				const float D = GetWorld()->LineTraceSingleByChannel(H, A, B, ECC_Visibility, Q) ? H.Distance : 600.f;
				if (D > Best) { Best = D; BestYaw = k * 22.5f; }
			}
			SetView(BestYaw, 0.f);
		}
		// dopo le ferite cammina in tondo: chi ospita fotografa il corpo che si muove
		if (T > 30.f) { bTestWalk = true; SetView(Yaw + Dt * 70.f, 0.f); }
		return;
	}
	Health = 100.f;
	if (!O) { T = FMath::Min(T, -10.f); return; }   // l'altro deve aver finito di caricare il mondo: prima e' protetto
	auto Look = [&](float Dist, float Side)
	{
		const FVector F = FRotator(0.f, O->Yaw, 0.f).RotateVector(FVector(Dist, Side, 0.f));
		Teleport(O->GetActorLocation() + F + FVector(0, 0, 5.f));
		const FRotator V = (O->GetActorLocation() + FVector(0, 0, 105.f) - GetEye()).Rotation();
		SetView(V.Yaw, V.Pitch);
	};
	if (T > 14.f && Step == 0) { Look(260.f, 0.f); Step = 1; T = 14.f; }
	if (Step == 1 && T > 15.f) { FScreenshotRequest::RequestScreenshot(TEXT("Ferite_0"), false, false); Step = 2; T = 0.f; }
	if (Step >= 2 && Step < 8 && T > 0.25f)
	{
		static const FVector At[6] = { FVector(16, 0, 128), FVector(14, 16, 108), FVector(12, -12, 60), FVector(14, -22, 118), FVector(14, 4, 96), FVector(16, 5, 172) };
		FPointDamageEvent Ev;
		Ev.HitInfo.ImpactPoint = O->GetActorLocation() + FRotator(0.f, O->Yaw, 0.f).RotateVector(At[Step - 2]);
		Ev.ShotDirection = (O->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		O->TakeDamage(18.f, Ev, nullptr, nullptr);
		++Step; T = 0.f;
	}
	if (Step == 8 && T > 1.f) { Look(220.f, 40.f); }
	if (Step == 8 && T > 1.6f) { FScreenshotRequest::RequestScreenshot(TEXT("Ferite_1"), false, false); Step = 9; T = 0.f; }
	if (Step == 9 && T > 0.5f && T < 1.2f) { Look(130.f, -30.f); }
	if (Step == 9 && T > 1.6f) { FScreenshotRequest::RequestScreenshot(TEXT("Ferite_2"), false, false); Step = 10; T = 0.f; }
	if (Step == 10)
	{
		static int32 Shot = 0;
		if (O->Pose.Holes.Num() == 0 || T > 12.f) { Look(230.f, Shot == 1 ? 170.f : (Shot == 2 ? -170.f : 0.f)); }
		if (Shot < 5 && T > 18.f + Shot * 1.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Ferite_passo%d"), Shot++), false, false); }
	}
	if (Step == 10 && T > 26.f) { UE_LOG(LogTemp, Display, TEXT("EyeFerite: FINITO, buchi rimasti all'altro %d"), O->Pose.Holes.Num()); Step = 11; FPlatformMisc::RequestExit(false); }
}
