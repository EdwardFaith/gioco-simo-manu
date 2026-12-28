// EYE IN THE SKY - (Claude di Simo) i migliori delle tre fazioni: vedi EyeFrontPodium.h
#include "Terra/EyeFrontPodium.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	TWeakObjectPtr<AEyeFrontPodium> GPodium;
	constexpr float PodiumLen = 12.f;
	const float PodiumY[3] = { 0.f, -230.f, 230.f }, PodiumUp[3] = { 95.f, 45.f, 20.f };
}

AEyeFrontPodium::AEyeFrontPodium()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
	for (int32 k = 0; k < 3; ++k)
	{
		Stand[k] = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Posto%d"), k));
		Stand[k]->SetupAttachment(Base);
		Stand[k]->SetRelativeLocation(FVector(k ? -60.f : 0.f, PodiumY[k], PodiumUp[k]));
	}
}

const AEyeFrontPodium* AEyeFrontPodium::Live(const UObject* Ctx)
{
	const AEyeFrontPodium* A = GPodium.Get();
	return A && Ctx && A->GetWorld() == Ctx->GetWorld() && !A->IsActorBeingDestroyed() ? A : nullptr;
}

FVector AEyeFrontPodium::HeadOf(int32 K) const { return Stand[K]->GetComponentLocation() + FVector(0.f, 0.f, 270.f); }

void AEyeFrontPodium::Open(AEyeSurvivor* P)
{
	const FEyeNetFrontline* S = P ? EyeFrontline::State(P) : nullptr;
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (!S || !PC || S->Winner > 2 || Live(P) || !P->IsReady() || P->IsDead() || P->IsInMenu()) { return; }
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector At = P->GetActorLocation() + FVector(0.f, 0.f, 14000.f);
	AEyeFrontPodium* A = P->GetWorld()->SpawnActor<AEyeFrontPodium>(AEyeFrontPodium::StaticClass(), FTransform(At), SP);
	if (!A) { return; }
	GPodium = A;
	A->Hero = P;
	A->Order[0] = S->Winner; A->Order[1] = (S->Winner + 1) % 3; A->Order[2] = (S->Winner + 2) % 3;
	auto Box = [A](USceneComponent* On, const TCHAR* Shape, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Glow)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A);
		M->SetupAttachment(On);
		EyeAssets::PutShape(M, Shape);
		M->SetRelativeLocation(Loc);
		M->SetRelativeScale3D(Size / 100.f);
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Glow));
		M->SetCustomPrimitiveDataFloat(4, 0.4f);
		M->SetCustomPrimitiveDataFloat(5, 0.3f);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->RegisterComponent();
	};
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 F = A->Order[k];
		const FEyeNetBest& B = F == 0 ? S->Best0 : (F == 1 ? S->Best1 : S->Best2);
		const FLinearColor C = EyeConquest::SideColor(F);
		Box(A->Stand[k], TEXT("Cylinder"), FVector(0.f, 0.f, -PodiumUp[k] * 0.5f - 5.f), FVector(190.f, 190.f, PodiumUp[k] + 10.f), FLinearColor(0.03f, 0.03f, 0.035f), 0.f);
		Box(A->Stand[k], TEXT("Cylinder"), FVector(0.f, 0.f, -4.f), FVector(196.f, 196.f, 4.f), C, k == 0 ? 5.f : 2.f);
		A->Body[k].Build(A, A->Stand[k], F, 0, EyeMarks::Pack(FMath::Clamp((int32)B.Kind, 1, 3), 0), 0);
		UPointLightComponent* L = NewObject<UPointLightComponent>(A);
		L->SetupAttachment(A->Stand[k]);
		L->SetRelativeLocation(FVector(220.f, 60.f, 260.f));
		L->SetLightColor(FMath::Lerp(FLinearColor::White, C, 0.35f));
		L->SetIntensity(k == 0 ? 15000.f : 8000.f);
		L->SetAttenuationRadius(900.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
	Box(A->Base, TEXT("Cylinder"), FVector(0.f, 0.f, -12.f), FVector(900.f, 900.f, 14.f), FLinearColor(0.02f, 0.02f, 0.025f), 0.f);
	A->Cam = P->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(At), SP);
	if (A->Cam) { A->Cam->GetCameraComponent()->bConstrainAspectRatio = false; A->Cam->GetCameraComponent()->SetFieldOfView(62.f); PC->SetViewTarget(A->Cam); }
	UE_LOG(LogTemp, Display, TEXT("EyePodio: vincono i %s; %s %d, %s %d, %s %d"), EyeConquest::SideName(S->Winner), *S->Best0.Name, S->Best0.Points, *S->Best1.Name, S->Best1.Points, *S->Best2.Name, S->Best2.Points);
}

void AEyeFrontPodium::Tick(float Dt)
{
	Super::Tick(Dt);
	T += Dt;
	AEyeSurvivor* P = Hero.Get();
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	const FEyeNetFrontline* S = P ? EyeFrontline::State(P) : nullptr;
	if (!PC || !S || S->Stage != EyeFrontline::Pause || T > PodiumLen || P->IsDead() || P->IsInMenu()
		|| (T > 1.f && (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)))) { Destroy(); return; }
	for (int32 k = 0; k < 3; ++k)
	{
		FEyeAvatarIn In;
		In.Gun = 0;
		// il vincitore alza lo sguardo, gli altri lo guardano
		In.Pitch = k == 0 ? 12.f * FMath::Sin(T * 0.9f) : 0.f;
		Stand[k]->SetRelativeRotation(FRotator(0.f, k == 0 ? 6.f * FMath::Sin(T * 0.6f) : (k == 1 ? 24.f : -24.f), 0.f));
		Body[k].Tick(Dt, In);
	}
	if (Cam)
	{
		const float A = FMath::DegreesToRadians(-16.f + 32.f * T / PodiumLen), R = FMath::Lerp(860.f, 700.f, T / PodiumLen);
		const FVector C = GetActorLocation() + FVector(0.f, 0.f, 165.f), At = C + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 20.f);
		Cam->SetActorLocationAndRotation(At, (C + FVector(0.f, 0.f, 20.f) - At).Rotation());
	}
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSvoltaTest"));
	if (bTest) { static int32 Ph = 0; if (Ph < 2 && T > 2.f + Ph * 5.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Podio_%d"), Ph++), true, false); } }
}

void AEyeFrontPodium::EndPlay(const EEndPlayReason::Type Why)
{
	AEyeSurvivor* P = Hero.Get();
	if (APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr; PC && Cam && PC->GetViewTarget() == Cam) { PC->SetViewTarget(P); }
	if (Cam) { Cam->Destroy(); }
	Super::EndPlay(Why);
}
