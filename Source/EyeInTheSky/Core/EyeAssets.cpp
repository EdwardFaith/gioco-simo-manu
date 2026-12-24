#include "Core/EyeAssets.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "PipelineStateCache.h"
#include "PSOPrecache.h"
#include "RHI.h"
#include "VertexFactory.h"

namespace EyeAssets
{
	// (Claude di Manu) chi e' gia' stato caricato si ricorda qui: LoadObject cercava per nome una ventina di volte a fotogramma
	template<class T> static T* Remember(const TCHAR* Folder, const TCHAR* Name)
	{
		static TMap<FName, T*> Known;
		const FName Key(Name);
		if (T** K = Known.Find(Key)) { return *K; }
		T* Obj = LoadObject<T>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), Folder, Name, Name));
		if (Obj) { Obj->AddToRoot(); Known.Add(Key, Obj); }
		return Obj;
	}

	static TSharedPtr<FStreamableHandle> Models;
	static int32 WarmStep = 0;

	bool Warm()
	{
		if (WarmStep == 0)
		{
			WarmStep = 1;
			if (IsRunningDedicatedServer() || !FApp::CanEverRender()) { WarmStep = 3; return true; }
			TArray<FAssetData> Found;
			FAssetRegistryModule::GetRegistry().GetAssetsByPaths({ FName(TEXT("/Game/Materials")), FName(TEXT("/Game/Modelli")) }, Found, true);
			TArray<FSoftObjectPath> Paths;
			for (const FAssetData& A : Found) { Paths.Add(A.GetSoftObjectPath()); }
			Models = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths, FStreamableDelegate(), FStreamableManager::DefaultAsyncLoadPriority, true);
			UE_LOG(LogTemp, Display, TEXT("EyeCarica: %d modelli e materiali"), Paths.Num());
		}
		if (WarmStep == 1 && (!Models.IsValid() || Models->HasLoadCompleted()))
		{
			WarmStep = 2;
			TArray<UObject*> All;
			if (Models.IsValid()) { Models->GetLoadedAssets(All); }
			TArray<const FVertexFactoryType*> VFs;
			for (const TCHAR* N : { TEXT("FLocalVertexFactory"), TEXT("FInstancedStaticMeshVertexFactory") }) { if (const FVertexFactoryType* V = FindVertexFactoryType(FHashedName(N))) { VFs.Add(V); } }
			int32 Asked = 0;
			for (UObject* O : All)
			{
				UMaterialInterface* M = Cast<UMaterialInterface>(O);
				if (!M) { continue; }
				for (int32 i = 0; i < 4; ++i)   // fermo o mobile, con o senza ombra
				{
					FPSOPrecacheParams P;
					P.bStaticLighting = false;
					P.SetMobility((i & 1) ? EComponentMobility::Movable : EComponentMobility::Static);
					P.bCastShadow = (i & 2) == 0;
					P.bAnyMaterialHasWorldPositionOffset = M->IsUsingWorldPositionOffset_Concurrent(GMaxRHIShaderPlatform);
					M->PrecachePSOs(MakeArrayView(VFs), P);
					++Asked;
				}
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCarica: modelli in memoria a %.1f s, %d richieste di shader (%u in lavorazione)"), FPlatformTime::Seconds() - GStartTime, Asked, PipelineStateCache::NumActivePrecacheRequests());
			return false;
		}
		if (WarmStep == 2 && PipelineStateCache::NumActivePrecacheRequests() == 0)
		{
			WarmStep = 3;
			UE_LOG(LogTemp, Display, TEXT("EyeCarica: tutto pronto a %.1f s dall'avvio"), FPlatformTime::Seconds() - GStartTime);
		}
		return WarmStep == 3;
	}

	int32 WarmLeft()
	{
		if (WarmStep >= 3) { return 0; }
		int32 Loaded = 0, Asked = 0;
		if (WarmStep == 1 && Models.IsValid()) { Models->GetLoadedCount(Loaded, Asked); }
		return FMath::Max(1, Asked - Loaded + (int32)PipelineStateCache::NumActivePrecacheRequests());
	}

	UStaticMesh* Shape(const TCHAR* Name)
	{
		return Remember<UStaticMesh>(TEXT("/Engine/BasicShapes"), Name);
	}

	UStaticMesh* CubeShape(const TCHAR* Name)
	{
		const FString N = Name;
		const TCHAR* C = N == TEXT("Sphere") ? TEXT("SM_FORMA_Palla") : (N == TEXT("Cylinder") ? TEXT("SM_FORMA_Cilindro") : (N == TEXT("Cone") ? TEXT("SM_FORMA_Cono") : nullptr));
		UStaticMesh* M = C ? Remember<UStaticMesh>(TEXT("/Game/Modelli"), C) : nullptr;
		return M ? M : Shape(Name);
	}

	void PutShape(UStaticMeshComponent* C, const TCHAR* Name)
	{
		if (!C) { return; }
		const bool bRound = FCString::Stricmp(Name, TEXT("Sphere")) == 0 || FCString::Stricmp(Name, TEXT("Cylinder")) == 0 || FCString::Stricmp(Name, TEXT("Cone")) == 0;
		C->SetStaticMesh(Shape(Name));
		if (bRound) { C->SetCustomPrimitiveDataFloat(10, -1.f); }   // niente cubetti disegnati sopra (Tools/build_cubetti_mondo.py, FACCIA_PEZZO)
	}

	UMaterialInterface* Material(const TCHAR* Name)
	{
		UMaterialInterface* M = Remember<UMaterialInterface>(TEXT("/Game/Materials"), Name);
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
