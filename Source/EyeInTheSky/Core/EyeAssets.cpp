#include "Core/EyeAssets.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace EyeAssets
{
	UStaticMesh* Shape(const TCHAR* Name)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
	}

	UMaterialInterface* Material(const TCHAR* Name)
	{
		UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name));
		if (!M)
		{
			M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		}
		return M;
	}

	static UMaterialInstanceDynamic* MakeMID(UPrimitiveComponent* Comp, const TCHAR* MaterialName)
	{
		if (!Comp)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Material(MaterialName), Comp);
		for (int32 i = 0; i < FMath::Max(1, Comp->GetNumMaterials()); ++i)
		{
			Comp->SetMaterial(i, MID);
		}
		return MID;
	}

	UMaterialInstanceDynamic* ApplyNeon(UPrimitiveComponent* Comp, const FLinearColor& Color, float Intensity)
	{
		UMaterialInstanceDynamic* MID = MakeMID(Comp, TEXT("M_Neon"));
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
		}
		return MID;
	}

	UMaterialInstanceDynamic* ApplySurface(UPrimitiveComponent* Comp, const FLinearColor& Color, float Roughness, float Metallic)
	{
		UMaterialInstanceDynamic* MID = MakeMID(Comp, TEXT("M_Surface"));
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
			MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		}
		return MID;
	}
}
