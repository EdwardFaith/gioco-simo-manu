#include "Net/EyeCharPreview.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeArsenal.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AEyeCharPreview::AEyeCharPreview()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
	Turn = CreateDefaultSubobject<USceneComponent>(TEXT("Turn"));
	Turn->SetupAttachment(Base);
	// le luci: una calda davanti, una fredda di taglio dietro, una debole da sotto (la pedana)
	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Key"));
	KeyLight->SetupAttachment(Base);
	KeyLight->SetRelativeLocation(FVector(260.f, -140.f, 260.f));
	KeyLight->SetIntensity(60000.f);
	KeyLight->SetAttenuationRadius(900.f);
	KeyLight->SetLightColor(FLinearColor(1.f, 0.88f, 0.75f));
	KeyLight->SetCastShadows(false);
	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Rim"));
	RimLight->SetupAttachment(Base);
	RimLight->SetRelativeLocation(FVector(-220.f, 120.f, 230.f));
	RimLight->SetIntensity(45000.f);
	RimLight->SetAttenuationRadius(800.f);
	RimLight->SetLightColor(FLinearColor(0.55f, 0.7f, 1.f));
	RimLight->SetCastShadows(false);
	FillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Fill"));
	FillLight->SetupAttachment(Base);
	FillLight->SetRelativeLocation(FVector(140.f, 60.f, 20.f));
	FillLight->SetIntensity(12000.f);
	FillLight->SetAttenuationRadius(600.f);
	FillLight->SetCastShadows(false);
}

UStaticMeshComponent* AEyeCharPreview::Glow(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, const FLinearColor& Color, float Emissive)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::Shape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetRelativeLocation(At);
	M->SetRelativeScale3D(SizeCm / 100.f);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, 0.4f);
	M->SetCustomPrimitiveDataFloat(5, 0.3f);
	M->RegisterComponent();
	AddInstanceComponent(M);
	return M;
}

AEyeCharPreview* AEyeCharPreview::Find(UWorld* World)
{
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeCharPreview> It(World); It; ++It) { return *It; }
	return nullptr;
}

AEyeCharPreview* AEyeCharPreview::Ensure(UWorld* World, const FVector& At)
{
	if (AEyeCharPreview* P = Find(World)) { return P; }
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeCharPreview* P = World->SpawnActor<AEyeCharPreview>(AEyeCharPreview::StaticClass(), FTransform(At), SP);
	if (!P) { return nullptr; }
	// la pedana: un disco scuro con l'anello del colore della fazione
	P->Glow(P->Base, TEXT("Cylinder"), FVector(0.f, 0.f, -5.f), FVector(170.f, 170.f, 10.f), FLinearColor(0.02f, 0.02f, 0.025f), 0.f);
	P->Ring = P->Glow(P->Base, TEXT("Cylinder"), FVector(0.f, 0.f, -3.f), FVector(178.f, 178.f, 4.f), FLinearColor(1.f, 0.2f, 0.1f), 3.f);
	// le sfere dei 4 poteri
	for (int32 k = 0; k < 4; ++k)
	{
		P->Orbs.Add(P->Glow(P->Base, TEXT("Sphere"), FVector(0.f, 0.f, 120.f), FVector(11.f), FLinearColor::White, 6.f));
	}
	return P;
}

void AEyeCharPreview::SetLook(int32 InFaction, int32 InOutfit, int32 InClass, const int32 InPowers[4], int32 InVisor)
{
	for (int32 k = 0; k < 4; ++k)
	{
		Powers[k] = InPowers[k];
		if (Orbs.IsValidIndex(k) && Orbs[k])
		{
			const FLinearColor C = EyeItems::PowerColor(FMath::Clamp(Powers[k], 0, (int32)EyeItems::P_Num - 1));
			Orbs[k]->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 2.2f));
		}
	}
	if (Ring)
	{
		const FLinearColor F = EyeFaction::Color(FMath::Clamp(InFaction, 0, (int32)EyeFaction::Count - 1));
		Ring->SetCustomPrimitiveDataVector4(0, FVector4(F.R, F.G, F.B, 4.f));
	}
	if (InFaction == Faction && InOutfit == Outfit && InClass == Class && InVisor == Visor && Avatar.IsBuilt())
	{
		return;
	}
	Faction = InFaction;
	Outfit = InOutfit;
	Class = InClass;
	Visor = InVisor;
	Avatar.Destroy();
	Avatar.Build(this, Turn, Faction, Outfit, Class, Visor);
	UE_LOG(LogTemp, Display, TEXT("EyeCharPreview: fazione %d, vestito %d, classe %d"), Faction, Outfit, Class);
}

void AEyeCharPreview::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	if (Turn)
	{
		Turn->SetRelativeRotation(FRotator(0.f, Age * 22.f + Spin, 0.f));
	}
	if (Avatar.IsBuilt())
	{
		// l'arma della classe in mano (0 rivoltella, 1 pompa, 2 mitra, 3 piccone, 4 precisione)
		static const int32 ClassGun[6] = { 4, 2, 2, 1, 2, 1 };
		FEyeAvatarIn In;
		In.Gun = ClassGun[FMath::Clamp(Class, 0, 5)];
		In.Pitch = -6.f + FMath::Sin(Age * 0.7f) * 4.f;   // si guarda intorno, piano
		Avatar.Tick(Dt, In);
	}
	// i 4 poteri: sfere che gli girano intorno a altezze diverse, ognuna col suo ritmo
	for (int32 k = 0; k < Orbs.Num(); ++k)
	{
		if (!Orbs[k]) { continue; }
		const float A = Age * 0.9f + k * UE_HALF_PI;
		const float R = 62.f + 6.f * FMath::Sin(Age * 1.7f + k);
		Orbs[k]->SetRelativeLocation(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 70.f + k * 28.f + FMath::Sin(Age * 2.1f + k * 1.3f) * 8.f));
		Orbs[k]->SetRelativeScale3D(FVector((10.f + 2.f * FMath::Sin(Age * 4.f + k)) / 100.f));
	}
}
