#include "CSVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UStaticMesh* CSVis::Mesh(const TCHAR* Shape)
{
	const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape);
	return LoadObject<UStaticMesh>(nullptr, *Path);
}

UMaterialInterface* CSVis::Material(ECSMat Mat)
{
	static const TCHAR* LitPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const TCHAR* Path = LitPath;
	switch (Mat)
	{
	case ECSMat::Glow:     Path = TEXT("/Game/Materials/M_GlowSolid.M_GlowSolid"); break;
	case ECSMat::Additive: Path = TEXT("/Game/Materials/M_GlowAdd.M_GlowAdd"); break;
	case ECSMat::Halo:     Path = TEXT("/Game/Materials/M_Halo.M_Halo"); break;
	default: break;
	}
	UMaterialInterface* Result = LoadObject<UMaterialInterface>(nullptr, Path);
	if (!Result)
	{
		Result = LoadObject<UMaterialInterface>(nullptr, LitPath);
	}
	return Result;
}

UStaticMeshComponent* CSVis::AddPart(AActor* Owner, USceneComponent* Parent, const TCHAR* Shape,
	const FVector& Loc, const FRotator& Rot, const FVector& Scale,
	const FLinearColor& Color, ECSMat Mat, float Intensity)
{
	if (!Owner)
	{
		return nullptr;
	}

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Owner);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetStaticMesh(Mesh(Shape));
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	if (Parent)
	{
		Part->SetupAttachment(Parent);
	}
	Part->SetRelativeLocation(Loc);
	Part->SetRelativeRotation(Rot);
	Part->SetRelativeScale3D(Scale);
	Part->SetCastShadow(Mat == ECSMat::Lit);
	Part->RegisterComponent();
	Owner->AddInstanceComponent(Part);

	if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Material(Mat), Part))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
		Part->SetMaterial(0, MID);
	}
	return Part;
}
