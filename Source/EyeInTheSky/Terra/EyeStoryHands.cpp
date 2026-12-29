// EYE IN THE SKY - (Claude di Manu) LE MANI DELLE SCENE IN PRIMA PERSONA (EyeStoryHands.h).
#include "Terra/EyeStoryHands.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	enum : int32 { HPalm, HFore, HUpper, HThumb, HThumbTip, HFinger, HPieces = HFinger + 8 };
	// quanto si chiudono pollice e dita (gradi), per gesto
	const float GCurl[5][5] = { { 14.f, 18.f, 22.f, 26.f, 10.f }, { -6.f, -4.f, -4.f, -2.f, -12.f }, { 58.f, 62.f, 64.f, 66.f, 48.f }, { 82.f, 84.f, 84.f, 82.f, 62.f }, { 2.f, 70.f, 76.f, 78.f, 44.f } };
}

AEyeStoryHands::AEyeStoryHands()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // dopo la camera: niente mani in ritardo di un fotogramma
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

void AEyeStoryHands::Build()
{
	bBuilt = true;
	for (int32 s = 0; s < 2; ++s)
	{
		Arm[s].First = Parts.Num();
		auto Mk = [&](const TCHAR* N)
		{
			const FString K = FString::Printf(TEXT("SM_FP%s_%s"), s ? TEXT("KPD") : TEXT("KP"), N);
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetAbsolute(true, true, true);
			C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/%s.%s"), *K, *K)));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetVisibility(false);
			C->RegisterComponent();
			Parts.Add(C);
		};
		Mk(TEXT("Palmo")); Mk(TEXT("Braccio")); Mk(TEXT("Omero")); Mk(TEXT("Pollice")); Mk(TEXT("Punta"));
		for (int32 f = 0; f < 4; ++f) { Mk(TEXT("Dito")); Mk(TEXT("Punta")); }
	}
}

void AEyeStoryHands::Reach(int32 Side, const FVector& At, const FQuat& Rot, EEyeGrip Grip, float Speed)
{
	FArm& A = Arm[Side ? 1 : 0];
	A.Want = At; A.WantRot = Rot; A.Grip = Grip; A.Speed = Speed;
	if (Speed <= 0.f || A.bNew) { A.At = At; A.Rot = Rot; }
	A.bNew = false;
}

void AEyeStoryHands::ReachView(int32 Side, const FVector& Local, const FRotator& Rot, EEyeGrip Grip, float Speed)
{
	Reach(Side, EyeAt + EyeRot.RotateVector(Local), EyeRot.Quaternion() * Rot.Quaternion(), Grip, Speed);
}

void AEyeStoryHands::Show(int32 Side, bool b)
{
	FArm& A = Arm[Side ? 1 : 0];
	if (A.bOn == b) { return; }
	A.bOn = b; A.bNew = b;
	if (b)
	{
		// sale da sotto lo schermo
		A.At = EyeAt + EyeRot.RotateVector(FVector(14.f, Side ? 24.f : -24.f, -46.f)); A.Rot = EyeRot.Quaternion() * FRotator(35.f, 0.f, 0.f).Quaternion(); A.bNew = false;
		A.Want = A.At; A.WantRot = A.Rot;
	}
}

void AEyeStoryHands::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!bBuilt) { Build(); }
	Clock += Dt;
	for (int32 s = 0; s < 2; ++s)
	{
		FArm& A = Arm[s];
		for (int32 i = 0; i < HPieces; ++i) { UStaticMeshComponent* C = Parts[A.First + i]; if (C && C->IsVisible() != A.bOn) { C->SetVisibility(A.bOn); } }
		if (!A.bOn) { continue; }
		const float K = A.Speed <= 0.f ? 1.f : 1.f - FMath::Exp(-A.Speed * Dt);
		A.At = FMath::Lerp(A.At, A.Want, K); A.Rot = FQuat::Slerp(A.Rot, A.WantRot, K);
		for (int32 f = 0; f < 5; ++f)
		{
			float W = GCurl[(int32)A.Grip][f];
			if (bRipple && f < 4) { W = FMath::Lerp(-4.f, 78.f, 0.5f - 0.5f * FMath::Cos(Clock * 4.6f - f * 0.75f)); }
			W += Tremor * 9.f * FMath::PerlinNoise1D(Clock * 13.f + f * 7.f + s * 31.f);
			A.Curl[f] += (W - A.Curl[f]) * (1.f - FMath::Exp(-13.f * Dt));
		}
		const FVector Jit = Tremor * 0.7f * FVector(FMath::PerlinNoise1D(Clock * 11.f + s), FMath::PerlinNoise1D(Clock * 12.f + 5.f + s), FMath::PerlinNoise1D(Clock * 10.f + 9.f + s));
		// la mano: la destra e' lo specchio della sinistra (AEyeSurvivor::FpHand)
		const float Sd = s ? 1.f : -1.f, Flip = s ? -1.f : 1.f;
		const FTransform H(A.Rot, A.At + Jit, FVector(1.f, Flip, 1.f));
		auto Set = [&](int32 i, const FTransform& T) { if (UStaticMeshComponent* C = Parts[A.First + i]) { C->SetWorldTransform(T); } };
		auto On = [](const FVector& L, const FRotator& R, const FVector& Sc) { return FTransform(R, L, Sc); };
		Set(HPalm, H);
		for (int32 f = 0; f < 4; ++f)
		{
			const FTransform Fi = On(FVector(5.2f, -2.85f + f * 1.9f, 0.3f), FRotator(A.Curl[f], 0.f, 0.f), FVector(f == 0 || f == 3 ? 0.85f : 1.f)) * H;
			Set(HFinger + f * 2, Fi);
			Set(HFinger + f * 2 + 1, On(FVector(4.4f, 0.f, 0.f), FRotator(A.Curl[f] * 0.95f, 0.f, 0.f), FVector(1.f)) * Fi);
		}
		const float Tb = A.Curl[4];
		const FTransform Th = On(FVector(1.f, -3.6f, 0.6f), FRotator(10.f + Tb * 0.55f, -45.f + Tb * 0.62f, -20.f), FVector(1.f)) * H;
		Set(HThumb, Th);
		Set(HThumbTip, On(FVector(5.0f, 0.f, 0.f), FRotator(Tb * 0.5f, 0.f, 0.f), FVector(1.12f)) * Th);
		// avambraccio e braccio, fino alla spalla (AEyeSurvivor::UpdateFpArms)
		const FVector Wrist = H.TransformPosition(FVector(-3.f, 0.f, 0.f)), Shoulder = EyeAt + EyeRot.RotateVector(FVector(-9.f, Sd * 19.f, -23.f)), To = Wrist - Shoulder;
		const float D = FMath::Max(1.f, (float)To.Size()), Grow = FMath::Max(1.f, D / (52.f * 0.985f)), a = 28.f * Grow, b = 24.f * Grow;
		const FVector X = To / D;
		const float Along = FMath::Clamp((a * a - b * b + D * D) / (2.f * D), -a, a);
		FVector Pole = EyeRot.RotateVector(FVector(-0.25f, Sd * 0.55f, -1.f));
		Pole = (Pole - X * FVector::DotProduct(Pole, X)).GetSafeNormal();
		const FVector Elbow = Shoulder + X * Along + Pole * FMath::Sqrt(FMath::Max(0.f, a * a - Along * Along));
		const FVector FX = (Wrist - Elbow).GetSafeNormal(), Back = A.Rot.GetAxisZ();
		Set(HFore, FTransform(FRotationMatrix::MakeFromXZ(FX, Back).ToQuat(), Elbow + FX * (27.f * b / 24.f), FVector(b / 24.f, Flip, 1.f)));
		Set(HUpper, FTransform(FRotationMatrix::MakeFromXZ((Elbow - Shoulder).GetSafeNormal(), -EyeRot.Quaternion().GetAxisZ()).ToQuat(), Elbow, FVector(a / 28.f, Flip * 0.85f, 0.85f)));
	}
}
