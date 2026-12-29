// EYE IN THE SKY - (Claude di Manu) LA PALLA DI FUOCO: un cuore bianco, la fiamma attorno, la coda che si raffredda e la luce sui muri.
#include "Terra/EyeFireBall.h"
#include "Terra/EyeTerraFX.h"
#include "Core/EyeAssets.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

AEyeFireBall::AEyeFireBall()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void AEyeFireBall::Launch(const UObject* Ctx, const FVector& From, const FVector& To, float Time)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeFireBall* F = W ? W->SpawnActor<AEyeFireBall>(From, FRotator::ZeroRotator) : nullptr;
	if (!F) { return; }
	F->A = From; F->Z = To; F->Long = FMath::Max(0.05f, Time);
	auto Ball = [F](float Size, const FLinearColor& C, float Power)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(F);
		M->SetupAttachment(F->Root);
		M->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetRelativeScale3D(FVector(Size / 100.f));
		M->RegisterComponent();
		EyeAssets::ApplyNeon(M, C, Power);
		return M;
	};
	F->Core = Ball(15.f, FLinearColor(1.f, 0.62f, 0.22f), 34.f);
	F->Lamp = NewObject<UPointLightComponent>(F);
	F->Lamp->SetupAttachment(F->Root);
	F->Lamp->SetLightColor(FLinearColor(1.f, 0.45f, 0.13f));
	F->Lamp->SetIntensity(60000.f);
	F->Lamp->SetAttenuationRadius(1300.f);
	F->Lamp->SetCastShadows(false);
	F->Lamp->RegisterComponent();
}

void AEyeFireBall::Tick(float Dt)
{
	Super::Tick(Dt);
	T += Dt;
	const float K = FMath::Clamp(T / Long, 0.f, 1.f);
	const FVector Was = GetActorLocation(), At = FMath::Lerp(A, Z, K) + FVector(0.f, 0.f, FMath::Sin(K * PI) * FMath::Min(30.f, FVector::Dist(A, Z) * 0.03f));
	SetActorLocation(At);
	Core->SetRelativeScale3D(FVector(0.15f * FMath::FRandRange(0.85f, 1.2f)));
	Lamp->SetIntensity(60000.f * FMath::FRandRange(0.7f, 1.15f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		// la coda: riempie il tratto fatto in questo fotogramma, cosi' non si vedono i buchi
		const int32 N = FMath::Clamp(FMath::CeilToInt(FVector::Dist(Was, At) / 14.f), 1, 8);
		for (int32 i = 0; i < N; ++i)
		{
			FEyeParticle P;
			P.Pos = FMath::Lerp(Was, At, (i + FMath::FRand()) / N) + FMath::VRand() * 5.f;
			P.Vel = (At - Was).GetSafeNormal() * 260.f + FMath::VRand() * 55.f + FVector(0.f, 0.f, 40.f);
			P.Size = FVector(FMath::FRandRange(20.f, 38.f));
			P.Life = FMath::FRandRange(0.22f, 0.55f);
			P.Gravity = -120.f; P.Drag = 2.5f;
			P.Color = FLinearColor(0.5f, 0.46f, 0.42f);
			P.Emissive = 0.7f; P.Heat = 1.f;
			P.Flags = EyeFX::Haze;
			FX->Spawn(P, false);
		}
		Puff -= Dt;
		if (Puff < 0.f) { Puff = 0.03f; FX->Sparks(At, (Was - At).GetSafeNormal(), 2, FLinearColor(1.f, 0.55f, 0.15f), 260.f); }
	}
	if (K >= 1.f) { Destroy(); }
}
