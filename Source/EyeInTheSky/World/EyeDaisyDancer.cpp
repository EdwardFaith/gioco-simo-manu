#include "World/EyeDaisyDancer.h"
#include "Core/EyeAssets.h"

#include "Components/StaticMeshComponent.h"

namespace
{
	UStaticMeshComponent* MakePart(AActor* Owner, const TCHAR* Name, USceneComponent* Parent, const TCHAR* Shape,
		const FVector& Loc, const FRotator& Rot, const FVector& Scale)
	{
		UStaticMeshComponent* C = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		C->SetStaticMesh(EyeAssets::Shape(Shape));
		C->SetRelativeLocationAndRotation(Loc, Rot);
		C->SetRelativeScale3D(Scale);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return C;
	}
}

AEyeDaisyDancer::AEyeDaisyDancer()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("EyeFreezable"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	DancePivot = CreateDefaultSubobject<USceneComponent>(TEXT("DancePivot"));
	DancePivot->SetupAttachment(Root);

	// Sagoma nera: corpo, braccia a T.
	Body = MakePart(this, TEXT("Body"), DancePivot, TEXT("Cylinder"), FVector(0, 0, 75), FRotator::ZeroRotator, FVector(0.38f, 0.38f, 1.5f));
	Arms = MakePart(this, TEXT("Arms"), DancePivot, TEXT("Cube"), FVector(0, 0, 125), FRotator::ZeroRotator, FVector(0.12f, 1.4f, 0.12f));

	// Testa a margherita: bottone giallo + petali bianchi, rivolta in avanti (+X).
	HeadPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HeadPivot"));
	HeadPivot->SetupAttachment(DancePivot);
	HeadPivot->SetRelativeLocation(FVector(0, 0, 185));
	FlowerCenter = MakePart(this, TEXT("FlowerCenter"), HeadPivot, TEXT("Sphere"), FVector(6, 0, 0), FRotator::ZeroRotator, FVector(0.18f, 0.26f, 0.26f));

	const int32 NumPetals = 12;
	for (int32 i = 0; i < NumPetals; ++i)
	{
		const float AngleDeg = 360.f * i / NumPetals;
		const FRotator Rot(0.f, 0.f, AngleDeg);
		const FVector Loc = FVector(0, 0, 0) + Rot.RotateVector(FVector(0, 0, 28));
		Petals.Add(MakePart(this, *FString::Printf(TEXT("Petal_%d"), i), HeadPivot, TEXT("Sphere"), Loc, Rot, FVector(0.04f, 0.13f, 0.32f)));
	}
}

void AEyeDaisyDancer::BeginPlay()
{
	Super::BeginPlay();

	const FLinearColor Black(0.003f, 0.003f, 0.003f);
	EyeAssets::ApplySurface(Body, Black, 0.35f);
	EyeAssets::ApplySurface(Arms, Black, 0.35f);
	EyeAssets::ApplyNeon(FlowerCenter, FLinearColor(1.f, 0.75f, 0.05f), 4.f);
	for (UStaticMeshComponent* P : Petals)
	{
		EyeAssets::ApplyNeon(P, FLinearColor(1.f, 1.f, 1.f), 2.f);
	}
}

void AEyeDaisyDancer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;

	// Un battito = un rimbalzo. Ballo meccanico, senza gioia.
	const float Beat = (Time * BPM / 60.f + Phase) * 2.f * PI;
	DancePivot->SetRelativeLocation(FVector(0, 0, FMath::Abs(FMath::Sin(Beat * 0.5f)) * 22.f));
	DancePivot->SetRelativeRotation(FRotator(0.f, FMath::Sin(Beat * 0.25f) * 25.f, FMath::Sin(Beat * 0.5f) * 10.f));
	Arms->SetRelativeRotation(FRotator(0.f, 0.f, FMath::Sin(Beat) * 35.f));
	HeadPivot->SetRelativeRotation(FRotator(FMath::Sin(Beat * 0.5f) * 12.f, 0.f, Time * 40.f));
}
