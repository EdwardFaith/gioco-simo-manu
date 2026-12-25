#include "Core/EyeAssets.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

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

	// --- GLI SPIGOLI VERI: un cubo (o un cilindro) con gli spigoli smussati, fatto per quelle proporzioni -----------------------------
	// Ogni faccia tiene la sua normale fino al bordo e la smussatura sfuma da una faccia all'altra: la luce corre sullo spigolo come
	// sul metallo tornito. La forma e' sempre grande 100 (come quelle del motore): si scala, e le normali sono gia' contate per quella scala.
	struct FSoftMesh
	{
		FMeshDescription D; FStaticMeshAttributes At{ D }; FPolygonGroupID Gr; FVector3f S;
		TArray<FVertexInstanceID> Vi; TArray<FVector3f> Ps, Ns;
		FSoftMesh(const FVector3f& InS) : S(InS) { At.Register(); Gr = D.CreatePolygonGroup(); At.GetPolygonGroupMaterialSlotNames()[Gr] = TEXT("M"); }
		int32 V(const FVector3f& P, const FVector3f& N)   // P in centimetri veri, N la normale vera
		{
			const FVertexID Vx = D.CreateVertex();
			const FVector3f L = P / S * 100.f, Nl = (N * S).GetSafeNormal();
			At.GetVertexPositions()[Vx] = L;
			const FVertexInstanceID I = D.CreateVertexInstance(Vx);
			const FVector3f T = FVector3f::CrossProduct(FMath::Abs(Nl.Z) < 0.9f ? FVector3f(0, 0, 1) : FVector3f(1, 0, 0), Nl).GetSafeNormal();
			At.GetVertexInstanceNormals()[I] = Nl; At.GetVertexInstanceTangents()[I] = T; At.GetVertexInstanceBinormalSigns()[I] = 1.f;
			At.GetVertexInstanceColors()[I] = FVector4f(1, 1, 1, 1);
			const FVector3f A(FMath::Abs(N.X), FMath::Abs(N.Y), FMath::Abs(N.Z));
			const FVector2f Uv = A.X > A.Y && A.X > A.Z ? FVector2f(L.Y, L.Z) : (A.Y > A.Z ? FVector2f(L.X, L.Z) : FVector2f(L.X, L.Y));
			At.GetVertexInstanceUVs().Set(I, 0, Uv * 0.01f + FVector2f(0.5f, 0.5f));
			Ps.Add(P); Ns.Add(N); return Vi.Add(I);
		}
		void T(int32 A, int32 B, int32 C)
		{
			// il verso giusto si trova da solo: la faccia guarda dalla parte delle sue normali (il motore vuole il giro orario)
			const FVector3f G = FVector3f::CrossProduct(Ps[B] - Ps[A], Ps[C] - Ps[A]);
			if (G.SizeSquared() < 1e-12f) { return; }
			if (FVector3f::DotProduct(G, Ns[A] + Ns[B] + Ns[C]) > 0.f) { Swap(B, C); }
			D.CreateTriangle(Gr, { Vi[A], Vi[B], Vi[C] });
		}
		void Q(int32 A, int32 B, int32 C, int32 E) { T(A, B, C); T(A, C, E); }
		UStaticMesh* Make(const TCHAR* Kind)
		{
			UStaticMesh* M = NewObject<UStaticMesh>(GetTransientPackage(), MakeUniqueObjectName(GetTransientPackage(), UStaticMesh::StaticClass(), Kind));
			M->GetStaticMaterials().Add(FStaticMaterial(Material(TEXT("M_TerraBody")), TEXT("M")));
			M->NeverStream = true;
			UStaticMesh::FBuildMeshDescriptionsParams Pa;
			Pa.bMarkPackageDirty = false; Pa.bCommitMeshDescription = false; Pa.bFastBuild = true;
			M->BuildFromMeshDescriptions({ &D }, Pa);
			return M;
		}
	};

	static UStaticMesh* SoftCube(const FVector3f& S, float E)
	{
		FSoftMesh B(S);
		const FVector3f H = S * 0.5f;
		int32 Id[8][3];
		auto Sg = [](int32 c, int32 a) { return (c >> a) & 1 ? 1.f : -1.f; };
		for (int32 c = 0; c < 8; ++c)
		{
			for (int32 a = 0; a < 3; ++a)
			{
				FVector3f P, N(0.f);
				for (int32 k = 0; k < 3; ++k) { P[k] = Sg(c, k) * (H[k] - (k == a ? 0.f : E)); }
				N[a] = Sg(c, a);
				Id[c][a] = B.V(P, N);
			}
			B.T(Id[c][0], Id[c][1], Id[c][2]);
		}
		for (int32 a = 0; a < 3; ++a)
		{
			const int32 u = 1 << ((a + 1) % 3), v = 1 << ((a + 2) % 3);
			for (int32 s : { 0, 1 << a }) { B.Q(Id[s][a], Id[s | u][a], Id[s | u | v][a], Id[s | v][a]); }   // la faccia
			const int32 b = (a + 1) % 3, w = 1 << ((a + 2) % 3);                                              // lo spigolo fra la faccia a e la b, lungo la terza
			for (int32 s : { 0, 1 << a, 1 << b, (1 << a) | (1 << b) }) { B.Q(Id[s][a], Id[s][b], Id[s | w][b], Id[s | w][a]); }
		}
		return B.Make(TEXT("EyeSoftCube"));
	}

	static UStaticMesh* SoftCylinder(const FVector3f& S, float E)
	{
		FSoftMesh B(S);
		const int32 Seg = 28;
		const FVector3f H = S * 0.5f;
		TArray<int32> R[4];   // coperchio sotto, fianco sotto, fianco sopra, coperchio sopra
		for (int32 i = 0; i <= Seg; ++i)
		{
			const float A = i * 2.f * PI / Seg, Co = FMath::Cos(A), Si = FMath::Sin(A);
			const FVector3f N = FVector3f(Co / H.X, Si / H.Y, 0.f).GetSafeNormal();
			R[0].Add(B.V(FVector3f(Co * (H.X - E), Si * (H.Y - E), -H.Z), FVector3f(0, 0, -1)));
			R[1].Add(B.V(FVector3f(Co * H.X, Si * H.Y, -H.Z + E), N));
			R[2].Add(B.V(FVector3f(Co * H.X, Si * H.Y, H.Z - E), N));
			R[3].Add(B.V(FVector3f(Co * (H.X - E), Si * (H.Y - E), H.Z), FVector3f(0, 0, 1)));
		}
		const int32 C0 = B.V(FVector3f(0, 0, -H.Z), FVector3f(0, 0, -1)), C1 = B.V(FVector3f(0, 0, H.Z), FVector3f(0, 0, 1));
		for (int32 i = 0; i < Seg; ++i)
		{
			for (int32 k = 0; k < 3; ++k) { B.Q(R[k][i], R[k][i + 1], R[k + 1][i + 1], R[k + 1][i]); }
			B.T(C0, R[0][i], R[0][i + 1]); B.T(C1, R[3][i], R[3][i + 1]);
		}
		return B.Make(TEXT("EyeSoftCylinder"));
	}

	void Smooth(UStaticMeshComponent* C, float Edge)
	{
		if (!C || !C->GetStaticMesh()) { return; }
		const bool bCube = C->GetStaticMesh() == Shape(TEXT("Cube")), bCyl = C->GetStaticMesh() == Shape(TEXT("Cylinder"));
		if (!bCube && !bCyl) { return; }
		// la misura vera, a passi (un sedicesimo per volta): pezzi quasi uguali usano la stessa forma
		const FVector Sc = C->GetRelativeScale3D().GetAbs() * 100.0;
		if (Sc.GetMin() < 0.001) { return; }
		auto Step = [](double X) { return FMath::Pow(2.f, FMath::RoundToFloat(FMath::Log2((float)X) * 6.f) / 6.f); };
		const FVector3f S(Step(Sc.X), Step(Sc.Y), Step(Sc.Z));
		const float Mn = S.GetMin(), Mx = S.GetMax();
		const float E = FMath::Min(Edge > 0.f ? Edge : FMath::Clamp(Mn * 0.16f, 0.02f, FMath::Max(0.45f, Mx * 0.03f)), Mn * 0.42f);
		static TMap<FString, UStaticMesh*> Known;
		const FString Key = FString::Printf(TEXT("%d_%.3f_%.3f_%.3f_%.3f"), bCyl ? 1 : 0, S.X, S.Y, S.Z, E);
		UStaticMesh*& M = Known.FindOrAdd(Key);
		if (!M) { M = bCyl ? SoftCylinder(S, E) : SoftCube(S, E); M->AddToRoot(); }
		TArray<UMaterialInterface*> Old = C->GetMaterials();
		C->SetStaticMesh(M);
		if (Old.Num() && Old[0]) { C->SetMaterial(0, Old[0]); }
		C->SetCustomPrimitiveDataFloat(10, -1.f);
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
