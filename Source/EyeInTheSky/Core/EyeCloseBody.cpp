#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace EyeAssets
{
	// Le parti di primo piano sono condivise tra avatar e soldati.
	// La folla mantiene le mesh con quattro LOD e le collisioni restano sui pivot.
	static UStaticMesh* BuildCloseBody(const TCHAR* Name)
	{
		const FString Path = FPaths::ProjectContentDir() / TEXT("Detail") / (FString(Name) + TEXT(".eye"));
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<8 || FMemory::Memcmp(Bytes.GetData(),"EYE1",4)) { return nullptr; }
		uint32 Count;
		FMemory::Memcpy(&Count,Bytes.GetData()+4,4);
		if (!Count || Count>25000 || Bytes.Num()!=int32(8+168*Count)) { return nullptr; }

		FMeshDescription Desc;
		FStaticMeshAttributes Attr(Desc);
		Attr.Register();
		auto Pos = Attr.GetVertexPositions();
		auto Normal = Attr.GetVertexInstanceNormals();
		auto Tangent = Attr.GetVertexInstanceTangents();
		auto Sign = Attr.GetVertexInstanceBinormalSigns();
		auto Color = Attr.GetVertexInstanceColors();
		auto UV = Attr.GetVertexInstanceUVs();
		UV.SetNumChannels(2);
		Desc.ReserveNewVertices(Count*3);
		Desc.ReserveNewVertexInstances(Count*3);
		Desc.ReserveNewTriangles(Count);
		const FPolygonGroupID Group = Desc.CreatePolygonGroup();
		Attr.GetPolygonGroupMaterialSlotNames()[Group] = FName(TEXT("Body"));
		for (uint32 Face=0; Face<Count; ++Face)
		{
			FVertexInstanceID Corners[3];
			for (uint32 J=0; J<3; ++J)
			{
				float V[14];
				FMemory::Memcpy(V,Bytes.GetData()+8+56*(Face*3+J),sizeof(V));
				for (float X : V) { if (!FMath::IsFinite(X) || FMath::Abs(X)>1000.f) { return nullptr; } }
				const FVertexID Id = Desc.CreateVertex();
				Pos[Id] = FVector3f(V[0],V[1],V[2]);
				const FVertexInstanceID C = Desc.CreateVertexInstance(Id);
				Corners[J] = C;
				const FVector3f N = FVector3f(V[3],V[4],V[5]).GetSafeNormal();
				Normal[C] = N;
				Tangent[C] = FVector3f::CrossProduct(FMath::Abs(N.Z)<0.98f ? FVector3f::UpVector : FVector3f::RightVector,N).GetSafeNormal();
				Sign[C] = 1.f;
				Color[C] = FVector4f(V[6],V[7],V[8],V[9]);
				UV.Set(C,0,FVector2f(V[10],V[11]));
				UV.Set(C,1,FVector2f(V[12],V[13]));
			}
			Desc.CreateTriangle(Group,MakeArrayView(Corners));
		}
		UStaticMesh* Mesh = NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
		Mesh->GetStaticMaterials().Add(FStaticMaterial(Material(TEXT("M_Corpo")),FName(TEXT("Body"))));
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bBuildSimpleCollision = false;
		Params.bAllowCpuAccess = false;
		return Mesh->BuildFromMeshDescriptions({&Desc},Params) ? Mesh : nullptr;
	}

	UStaticMesh* CloseBody(const TCHAR* Name)
	{
		const FName Key(Name);
		static const TSet<FName> Detailed = {
			TEXT("V_PalpoD"), TEXT("V_PalpoS"), TEXT("AN_Pistola"), TEXT("AN_Razzo"), TEXT("AO_Pistola"), TEXT("AO_Razzo"), TEXT("AV_Pistola"), TEXT("AV_Razzo"),
			TEXT("AN_Cecchino"), TEXT("AN_Fucile"), TEXT("AN_Mitra"), TEXT("AO_Cecchino"), TEXT("AO_Fucile"),
			TEXT("AO_Mitra"), TEXT("AV_Cecchino"), TEXT("AV_Fucile"), TEXT("AV_Mitra"), TEXT("O_AlaD"),
			TEXT("O_AlaS"), TEXT("O_Cerchio"), TEXT("O_Nucleo"), TEXT("P_Busto"), TEXT("P_Testa"),
			TEXT("R_AlaD"), TEXT("R_AlaS"), TEXT("R_Avambraccio"), TEXT("R_AvambraccioS"), TEXT("R_Braccia"),
			TEXT("R_Braccio"), TEXT("R_BraccioS"), TEXT("R_Busto"), TEXT("R_Stinco"), TEXT("R_StincoS"),
			TEXT("R_Testa"), TEXT("V_Addome"), TEXT("V_Corpo"), TEXT("V_Testa")
		};
		static TMap<FName,TWeakObjectPtr<UStaticMesh>> Cache;
		if (const auto* Found=Cache.Find(Key)) { if (Found->IsValid()) { return Found->Get(); } }
		UStaticMesh* Mesh = nullptr;
		if (Detailed.Contains(Key) && !IsRunningDedicatedServer() && !FParse::Param(FCommandLine::Get(),TEXT("EyeLegacyModels")))
		{
			Mesh = BuildCloseBody(Name);
			if (!Mesh) { UE_LOG(LogTemp,Warning,TEXT("Dettaglio %s non disponibile, uso il modello base"),Name); }
		}
		if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"),Name,Name)); }
		Cache.Add(Key,Mesh);
		return Mesh;
	}
}
