// EYE IN THE SKY - (Claude di Manu) le mesh fatte dal gioco (vedi EyeMesh.h)
#include "Core/EyeMesh.h"
#include "DynamicMeshBuilder.h"
#include "Interfaces/Interface_CollisionDataProvider.h"
#include "LocalVertexFactory.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "PhysicsEngine/BodySetup.h"
#include "PrimitiveSceneProxy.h"
#include "PSOPrecache.h"
#include "RenderingThread.h"
#include "SceneInterface.h"
#include "StaticMeshResources.h"
#include "MeshCardBuild.h"
#include "MeshCardRepresentation.h"
#include "RayTracingGeometry.h"
#include "RayTracingGeometryManagerInterface.h"
#include "RayTracingInstance.h"

/** Un pezzo di mesh, pronto per la scheda video. Lo usano anche piu' "proxy" di fila (materiale cambiato, nascosto e rimesso):
 *  i dati si caricano una volta sola, e si liberano quando non lo tiene piu' nessuno. */
class FEyeMeshPart
{
public:
	FPositionVertexBuffer Pos;
	FStaticMeshVertexBuffer Vtx;
	FColorVertexBuffer Col;
	FDynamicMeshIndexBuffer16 I16;
	FDynamicMeshIndexBuffer32 I32;
	FLocalVertexFactory VF;
	FBox Box = FBox(ForceInit);
	int32 NumV = 0, NumT = 0;
	bool bWide = false, bUp = false;

	FEyeMeshPart() : VF(GMaxRHIFeatureLevel, "FEyeMeshPart") {}

	const FIndexBuffer* Indices() const { return bWide ? static_cast<const FIndexBuffer*>(&I32) : static_cast<const FIndexBuffer*>(&I16); }

	void Upload(FRHICommandListBase& Cmd)
	{
		if (bUp) { return; }
		bUp = true;
		Pos.InitResource(Cmd);
		Vtx.InitResource(Cmd);
		Col.InitResource(Cmd);
		FLocalVertexFactory::FDataType D;
		Pos.BindPositionVertexBuffer(&VF, D);
		Vtx.BindTangentVertexBuffer(&VF, D);
		Vtx.BindPackedTexCoordVertexBuffer(&VF, D);
		Vtx.BindLightMapVertexBuffer(&VF, D, 0);
		Col.BindColorVertexBuffer(&VF, D);
		VF.SetData(Cmd, D);
		VF.InitResource(Cmd);
		if (bWide) { I32.InitResource(Cmd); I32.Indices.Empty(); }
		else { I16.InitResource(Cmd); I16.Indices.Empty(); }
	}

	static void Free(FEyeMeshPart* P)
	{
		if (!P->bUp) { delete P; return; }
		ENQUEUE_RENDER_COMMAND(EyeMeshFree)([P](FRHICommandListImmediate&)
		{
			P->VF.ReleaseResource();
			P->Pos.ReleaseResource();
			P->Vtx.ReleaseResource();
			P->Col.ReleaseResource();
			P->I16.ReleaseResource();
			P->I32.ReleaseResource();
			delete P;
		});
	}
};

namespace
{
	template<class TGetColor>
	FEyeMeshPartPtr Build(const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, TGetColor Color)
	{
		const int32 NV = V.Num();
		if (NV < 3 || T.Num() < 3) { return nullptr; }
		FEyeMeshPartPtr Out(new FEyeMeshPart, [](FEyeMeshPart* P) { FEyeMeshPart::Free(P); });
		FEyeMeshPart& P = *Out;
		P.NumV = NV;
		P.Pos.Init(NV, false);
		P.Vtx.Init(NV, 1, false);
		P.Col.Init(NV, false);
		const bool bN = N.Num() == NV, bUV = UV.Num() == NV;
		for (int32 i = 0; i < NV; ++i)
		{
			P.Box += V[i];
			P.Pos.VertexPosition(i) = FVector3f(V[i]);
			const FVector3f Z = bN ? FVector3f(N[i]) : FVector3f(0.f, 0.f, 1.f), X(1.f, 0.f, 0.f);
			P.Vtx.SetVertexTangents(i, X, FVector3f::CrossProduct(Z, X), Z);
			P.Vtx.SetVertexUV(i, 0, bUV ? FVector2f(UV[i]) : FVector2f::ZeroVector);
			P.Col.VertexColor(i) = Color(i);
		}
		P.bWide = NV > 65535;
		const int32 NI = T.Num() / 3 * 3;
		auto Fill = [&](auto& Ix)
		{
			Ix.Reserve(NI);
			for (int32 i = 0; i < NI; i += 3)
			{
				const int32 a = FMath::Min(T[i], NV - 1), b = FMath::Min(T[i + 1], NV - 1), c = FMath::Min(T[i + 2], NV - 1);
				if (a == b || a == c || b == c) { continue; }
				Ix.Add(a); Ix.Add(b); Ix.Add(c);
			}
			P.NumT = Ix.Num() / 3;
		};
		if (P.bWide) { Fill(P.I32.Indices); } else { Fill(P.I16.Indices); }
		return P.NumT > 0 ? Out : nullptr;
	}

	class FEyeMeshProxy final : public FPrimitiveSceneProxy
	{
	public:
		struct FPiece { FEyeMeshPartPtr Part; UMaterialInterface* Mat = nullptr; };

		virtual SIZE_T GetTypeHash() const override { static size_t Unique; return reinterpret_cast<size_t>(&Unique); }

		FEyeMeshProxy(UEyeMesh* C)
			: FPrimitiveSceneProxy(C)
			, Relevance(C->GetMaterialRelevance(GetScene().GetShaderPlatform()))
		{
			bHasDeformableMesh = false;   // la forma non cambia: le ombre restano in cache
			bStaticElementsAlwaysUseProxyPrimitiveUniformBuffer = true;   // chi si sposta non rifa' i comandi di disegno (senza: 500 a fotogramma)
			EnableGPUSceneSupportFlags();
			const TArray<FEyeMeshPartPtr>& All = C->GetParts();
			for (int32 i = 0; i < All.Num(); ++i)
			{
				if (!All[i].IsValid()) { continue; }
				UMaterialInterface* M = C->GetMaterial(i);
				Pieces.Add({ All[i], M ? M : UMaterial::GetDefaultMaterial(MD_Surface) });
			}
			// (Claude di Manu) LA LUCE CHE RIMBALZA (Lumen): il pezzo visto dai sei lati. Solo le cose piene e grandi: i raggi vedono
			// anche il resto, ma non gli serve una copia della luce
			bRays = IsVisibleInRayTracing() && Relevance.bOpaque;
			const FBox Box = C->GetLocalBox();
			UpdateVisibleInLumenScene();
			if (bRays && bVisibleInLumenScene && Box.IsValid && Box.GetExtent().GetMax() * C->GetComponentScale().GetAbsMax() > 60.f)
			{
				Cards = MakeUnique<FCardRepresentationData>();
				Cards->MeshCardsBuildData.Bounds = Box;
				Cards->MeshCardsBuildData.bMostlyTwoSided = false;
				MeshCardRepresentation::SetCardsFromBounds(Cards->MeshCardsBuildData);
			}
		}

		virtual const FCardRepresentationData* GetMeshCardRepresentation() const override { return Cards.Get(); }

		virtual void CreateRenderThreadResources(FRHICommandListBase& Cmd) override
		{
			for (FPiece& P : Pieces) { P.Part->Upload(Cmd); }
#if RHI_RAYTRACING
			if (!IsRayTracingEnabled() || !bRays || !Pieces.Num()) { return; }
			// (Claude di Manu) nel ray tracing: una geometria per pezzo, tutte nello stesso gruppo. Resta in cache finche' il pezzo non cambia
			Group = GRayTracingGeometryManager->RegisterRayTracingGeometryGroup(1);
			for (int32 i = 0; i < Pieces.Num(); ++i)
			{
				FEyeMeshPart& P = *Pieces[i].Part;
				FRayTracingGeometryInitializer I;
				I.DebugName = TEXT("UEyeMesh");
				I.IndexBuffer = P.Indices()->IndexBufferRHI;
				I.TotalPrimitiveCount = P.NumT;
				I.GeometryType = RTGT_Triangles;
				I.bFastBuild = false;
				I.bAllowUpdate = false;
				FRayTracingGeometrySegment S;
				S.VertexBuffer = P.Pos.VertexBufferRHI;
				S.MaxVertices = P.NumV;
				S.NumPrimitives = P.NumT;
				I.Segments.Add(S);
				TUniquePtr<FRayTracingGeometry>& G = Rays.Add_GetRef(MakeUnique<FRayTracingGeometry>());
				G->GroupHandle = Group;
				G->LODIndex = i == 0 ? 0 : FRayTracingGeometry::AdditionalGeometryLODIndex;
				G->SetInitializer(I);
				G->InitResource(Cmd);
			}
#endif
		}

		virtual void DestroyRenderThreadResources() override
		{
			FPrimitiveSceneProxy::DestroyRenderThreadResources();
#if RHI_RAYTRACING
			for (TUniquePtr<FRayTracingGeometry>& G : Rays) { G->ReleaseResource(); }
			Rays.Empty();
			if (!Group.IsNull()) { GRayTracingGeometryManager->ReleaseRayTracingGeometryGroup(Group); Group = {}; }
#endif
		}

#if RHI_RAYTRACING
		virtual bool IsRayTracingRelevant() const override { return true; }
		virtual bool IsRayTracingStaticRelevant() const override { return true; }
		virtual bool HasRayTracingRepresentation() const override { return bRays; }
		virtual RayTracing::FGeometryGroupHandle GetRayTracingGeometryGroupHandle() const override { return Group; }
		virtual TArray<FRayTracingGeometry*> GetStaticRayTracingGeometries() const override
		{
			TArray<FRayTracingGeometry*> Out;
			for (const TUniquePtr<FRayTracingGeometry>& G : Rays) { Out.Add(G.Get()); }
			return Out;
		}
		virtual void GetStaticRayTracingInstances(FStaticRayTracingInstances& Out) override
		{
			Out.LODs.SetNum(1);
			for (int32 i = 0; i < Rays.Num(); ++i)
			{
				FMeshBatch B;
				Make(B, Pieces[i], i);
				B.SegmentIndex = 0;            // ogni pezzo e' una geometria con un segmento solo
				B.ReverseCulling = false;      // il ray tracing conta da solo le scale negative
				B.CastRayTracedShadow = CastsDynamicShadow();
				FRayTracingInstance& I = Out.LODs[0].Instances.AddDefaulted_GetRef();
				I.Geometry = Rays[i].Get();
				I.Materials.Add(B);
			}
		}
#endif

		void Make(FMeshBatch& B, const FPiece& P, int32 i) const
		{
			B.VertexFactory = &P.Part->VF;
			B.MaterialRenderProxy = P.Mat->GetRenderProxy();
			B.ReverseCulling = IsLocalToWorldDeterminantNegative();
			B.Type = PT_TriangleList;
			B.DepthPriorityGroup = SDPG_World;
			B.CastShadow = CastsDynamicShadow();
			B.LODIndex = 0;
			B.SegmentIndex = i;
			B.MeshIdInPrimitive = i;
			FMeshBatchElement& E = B.Elements[0];
			E.VertexFactoryUserData = P.Part->VF.GetUniformBuffer();
			E.IndexBuffer = P.Part->Indices();
			E.FirstIndex = 0;
			E.NumPrimitives = P.Part->NumT;
			E.MinVertexIndex = 0;
			E.MaxVertexIndex = P.Part->NumV - 1;
		}

		virtual void DrawStaticElements(FStaticPrimitiveDrawInterface* PDI) override
		{
			PDI->ReserveMemoryForMeshes(Pieces.Num());
			for (int32 i = 0; i < Pieces.Num(); ++i)
			{
				FMeshBatch B;
				Make(B, Pieces[i], i);
				PDI->DrawMesh(B, FLT_MAX);
			}
		}

		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) const override
		{
			FPrimitiveViewRelevance R;
			R.bDrawRelevance = IsShown(View);
			R.bShadowRelevance = IsShadowCast(View);
			R.bStaticRelevance = true;
			R.bDynamicRelevance = false;
			R.bRenderInMainPass = ShouldRenderInMainPass();
			R.bRenderInDepthPass = ShouldRenderInDepthPass();
			R.bUsesLightingChannels = GetLightingChannelMask() != GetDefaultLightingChannelMask();
			R.bRenderCustomDepth = ShouldRenderCustomDepth();
			R.bTranslucentSelfShadow = bCastVolumetricTranslucentShadow;
			Relevance.SetPrimitiveViewRelevance(R);
			R.bVelocityRelevance = DrawsVelocity() && R.bOpaque && R.bRenderInMainPass;
			return R;
		}

		virtual bool CanBeOccluded() const override { return !Relevance.bDisableDepthTest; }
		virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + GetAllocatedSize(); }

	private:
		TArray<FPiece> Pieces;
		FMaterialRelevance Relevance;
		TUniquePtr<FCardRepresentationData> Cards;
		bool bRays = false;
#if RHI_RAYTRACING
		TArray<TUniquePtr<FRayTracingGeometry>> Rays;
		RayTracing::FGeometryGroupHandle Group;
#endif
	};
}

UEyeMesh::UEyeMesh()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetGenerateOverlapEvents(false);
	// la curva del pianeta (spostamento nel materiale) cambia pianissimo: le ombre non si rifanno per quella
	ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
}

FEyeMeshPartPtr UEyeMesh::Prepare(const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FLinearColor>& C, bool bSRGB)
{
	const bool bC = C.Num() == V.Num();
	return Build(V, T, N, UV, [&C, bC, bSRGB](int32 i) { return bC ? C[i].ToFColor(bSRGB) : FColor::White; });
}

void UEyeMesh::Changed()
{
	LocalBox = FBox(ForceInit);
	for (const FEyeMeshPartPtr& P : Parts) { if (P.IsValid()) { LocalBox += P->Box; } }
	UpdateBounds();
	MarkRenderStateDirty();
}

void UEyeMesh::Set(int32 First, TArrayView<const FEyeMeshPartPtr> In)
{
	if (Parts.Num() < First + In.Num()) { Parts.SetNum(First + In.Num()); }
	bool bNew = false;
	for (int32 i = 0; i < In.Num(); ++i)
	{
		bNew |= Parts[First + i] != In[i];
		Parts[First + i] = In[i];
	}
	if (bNew) { Changed(); }
}

void UEyeMesh::CreateMeshSection_LinearColor(int32 Section, const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FLinearColor>& C, bool bCollision, bool bSRGB)
{
	const FEyeMeshPartPtr P = Prepare(V, T, N, UV, C, bSRGB);
	Set(Section, MakeArrayView(&P, 1));
	if (bCollision) { SetSolid(V, T); }
}

void UEyeMesh::SetSolid(const TArray<FVector>& V, const TArray<int32>& T)
{
	Solid = MakeShared<FSolid>();
	Solid->V.Reserve(V.Num());
	for (const FVector& X : V) { Solid->V.Add(FVector3f(X)); }
	Solid->I = T;
	Cook();
}

void UEyeMesh::CreateMeshSection(int32 Section, const TArray<FVector>& V, const TArray<int32>& T, const TArray<FVector>& N, const TArray<FVector2D>& UV, const TArray<FColor>& C, bool bCollision)
{
	const bool bC = C.Num() == V.Num();
	const FEyeMeshPartPtr P = Build(V, T, N, UV, [&C, bC](int32 i) { return bC ? C[i] : FColor::White; });
	Set(Section, MakeArrayView(&P, 1));
}

void UEyeMesh::ClearMeshSection(int32 Section)
{
	if (Parts.IsValidIndex(Section) && Parts[Section].IsValid()) { Parts[Section] = nullptr; Changed(); }
}

void UEyeMesh::ClearAllMeshSections()
{
	const bool bAny = HasAny();
	Parts.Reset();
	if (Solid.IsValid()) { Solid.Reset(); Cook(); }
	if (bAny) { Changed(); }
}

void UEyeMesh::PlaceStatic(const FVector& At)
{
	if (IsRegistered()) { UnregisterComponent(); }
	SetMobility(EComponentMobility::Static);
	SetRelativeLocation_Direct(At);
	RegisterComponent();
}

FPrimitiveSceneProxy* UEyeMesh::CreateSceneProxy()
{
	return HasAny() ? new FEyeMeshProxy(this) : nullptr;
}

FBoxSphereBounds UEyeMesh::CalcBounds(const FTransform& LocalToWorld) const
{
	FBoxSphereBounds B = (LocalBox.IsValid ? FBoxSphereBounds(LocalBox) : FBoxSphereBounds(FVector::ZeroVector, FVector::ZeroVector, 0.0)).TransformBy(LocalToWorld);
	B.BoxExtent *= BoundsScale;
	B.SphereRadius *= BoundsScale;
	return B;
}

void UEyeMesh::CollectPSOPrecacheData(const FPSOPrecacheParams& Base, FMaterialInterfacePSOPrecacheParamsList& Out)
{
	for (int32 i = 0; i < GetNumMaterials(); ++i)
	{
		FMaterialInterfacePSOPrecacheParams P;
		P.MaterialInterface = GetMaterial(i) ? GetMaterial(i) : UMaterial::GetDefaultMaterial(MD_Surface);
		P.VertexFactoryDataList.Add(FPSOPrecacheVertexFactoryData(&FLocalVertexFactory::StaticType));
		P.PSOPrecacheParams = Base;
		P.PSOPrecacheParams.PrimitiveType = (uint8)PT_TriangleList;
		AddMaterialInterfacePSOPrecacheParamsToList(P, Out);
	}
}

bool UEyeMesh::GetPhysicsTriMeshData(FTriMeshCollisionData* Data, bool bAll)
{
	if (!Solid.IsValid()) { return false; }
	Data->Vertices = Solid->V;
	for (int32 i = 0; i + 2 < Solid->I.Num(); i += 3)
	{
		FTriIndices T;
		T.v0 = Solid->I[i]; T.v1 = Solid->I[i + 1]; T.v2 = Solid->I[i + 2];
		Data->Indices.Add(T);
		Data->MaterialIndices.Add(0);
	}
	Data->bFlipNormals = true;
	Data->bDeformableMesh = true;
	Data->bFastCook = true;
	return true;
}

void UEyeMesh::Cook()
{
	// un corpo solido nuovo, preparato su un altro thread; finche' non e' pronto resta quello di prima
	UBodySetup* B = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
	B->BodySetupGuid = FGuid::NewGuid();
	B->bGenerateMirroredCollision = false;
	B->bDoubleSidedGeometry = true;
	B->CollisionTraceFlag = CTF_UseComplexAsSimple;
	TWeakObjectPtr<UEyeMesh> Me(this);
	TStrongObjectPtr<UBodySetup> Keep(B);
	if (!Solid.IsValid()) { Body = B; RecreatePhysicsState(); return; }
	B->CreatePhysicsMeshesAsync(FOnAsyncPhysicsCookFinished::CreateLambda([Me, Keep](bool bOk)
	{
		if (UEyeMesh* M = Me.Get(); M && bOk) { M->Body = Keep.Get(); M->RecreatePhysicsState(); }
	}));
}
