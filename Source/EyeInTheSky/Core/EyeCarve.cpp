// EYE IN THE SKY - (Claude di Manu) i buchi a cubetti nei modelli realistici: vedi EyeCarve.h. Il disegno: Tools/materiale_vero.py (BUCHI).
#include "Core/EyeCarve.h"

#include "Core/EyeAssets.h"
#include "Terra/EyeTerraFX.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr int32 NumHoles = 6, FirstData = 12;   // dati per pezzo 12..35: x y z raggio, nello spazio del modello

	struct FHoles { FVector4 H[NumHoles]; int32 N = 0; };
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FHoles> Known;

	UMaterialInterface* Whole() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoVero")); return M; }
	UMaterialInterface* Broken() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoRotto")); return M; }

	// (Claude di Simo) il personaggio dipinto nell'editor (Net/EyeStyle): stesso guscio, coi colori suoi
	UMaterialInterface* Mine() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoMio")); return M; }
	UMaterialInterface* MineBroken() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoMioRotto")); return M; }

	// (Claude di Simo) i modelli nuovi (Tools/materiale_ricco.py): ruggine, venature del marmo, chitina
	UMaterialInterface* Rich() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoRicco")); return M; }
	UMaterialInterface* RichBroken() { static UMaterialInterface* M = EyeAssets::Material(TEXT("M_CorpoRiccoRotto")); return M; }

	float Volume(const FHoles& S)
	{
		double V = 0.0;
		for (int32 i = 0; i < S.N; ++i) { V += 4.19 * S.H[i].W * S.H[i].W * S.H[i].W; }
		return (float)V;
	}
}

namespace EyeCarve
{
	float Eaten(const UStaticMeshComponent* C)
	{
		const FHoles* S = Known.Find(const_cast<UStaticMeshComponent*>(C));
		if (!S || !C->GetStaticMesh()) { return 0.f; }
		const FVector Sz = C->GetStaticMesh()->GetBoundingBox().GetSize();
		return FMath::Clamp(Volume(*S) / FMath::Max(1.f, float(Sz.X * Sz.Y * Sz.Z) * 0.45f), 0.f, 1.f);
	}

	bool Hit(UStaticMeshComponent* C, const FVector& At, float Radius, bool bEat)
	{
		if (!C || !C->IsVisible() || !C->GetStaticMesh() || Radius <= 0.f || C->IsA<UInstancedStaticMeshComponent>()) { return false; }
		UMaterialInterface* Now = C->GetMaterial(0);
		const bool bMine = Now && (Now == Mine() || Now == MineBroken());
		const bool bRich = Now && (Now == Rich() || Now == RichBroken());
		if (!bMine && !bRich && Now != Whole() && Now != Broken()) { return false; }
		const FTransform T = C->GetComponentTransform();
		const float Sc = FMath::Max(T.GetScale3D().GetAbsMax(), 0.001f);
		const FBox B = C->GetStaticMesh()->GetBoundingBox();
		FVector L = T.InverseTransformPosition(At);
		float R = Radius / Sc;
		if (FMath::Sqrt(B.ComputeSquaredDistanceToPoint(L)) > R * 1.3f) { return false; }
		// il colpo si ferma sulle scatole dei colpi, un po' fuori dal modello: si porta appena dentro
		const FVector Mid = B.GetCenter(), Sz = B.GetSize();
		L = B.GetClosestPointTo(L);
		L = Mid + (L - Mid) * 0.88f;
		const float Biggest = FMath::Max(3.f, (float)Sz.GetMax() * 0.4f);
		R = FMath::Clamp(R, (float)Sz.GetMax() * 0.03f, Biggest);

		if (Known.Num() > 400) { for (auto It = Known.CreateIterator(); It; ++It) { if (!It->Key.IsValid()) { It.RemoveCurrent(); } } }
		FHoles& S = Known.FindOrAdd(C);
		int32 Near = INDEX_NONE;
		float Best = 1e9f;
		for (int32 i = 0; i < S.N; ++i) { const float D = FVector::Dist(FVector(S.H[i]), L) - S.H[i].W; if (D < Best) { Best = D; Near = i; } }
		int32 k = S.N;
		if (Near != INDEX_NONE && (Best < R * 0.2f || S.N >= NumHoles))
		{
			// dentro o accanto a un buco che c'e' gia': si allarga verso il colpo
			k = Near;
			const float W = S.H[k].W, Grown = FMath::Min(FMath::Pow(W * W * W + R * R * R, 1.f / 3.f) + FMath::Max(0.f, Best) * 0.5f, Biggest);
			const FVector P = FMath::Lerp(FVector(S.H[k]), L, FMath::Clamp(R / (W + R), 0.1f, 0.5f));
			S.H[k] = FVector4(P, Grown);
		}
		else { S.H[S.N++] = FVector4(L, R); }
		C->SetCustomPrimitiveDataVector4(FirstData + k * 4, S.H[k]);
		if (UMaterialInterface* Open = bMine ? MineBroken() : (bRich ? RichBroken() : Broken()); Now != Open) { C->SetMaterial(0, Open); }
		if (bEat && Eaten(C) > 0.7f)
		{
			// ne resta troppo poco: si sbriciola
			C->SetVisibility(false);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(C))
			{
				const float Big = (float)Sz.GetMax() * Sc;
				FX->Debris(T.TransformPosition(Mid), FLinearColor(0.09f, 0.08f, 0.075f), FMath::Clamp(FMath::RoundToInt(Big / 8.f), 8, 26), FVector(0.f, 0.f, 220.f), 380.f, FMath::Clamp(Big / 22.f, 3.f, 22.f));
			}
			Known.Remove(C);
		}
		return true;
	}

	int32 HitActor(AActor* Actor, const FVector& At, float Radius, bool bEat)
	{
		if (!Actor) { return 0; }
		int32 N = 0;
		TInlineComponentArray<UStaticMeshComponent*> All(Actor);
		for (UStaticMeshComponent* C : All) { N += Hit(C, At, Radius, bEat) ? 1 : 0; }
		return N;
	}

	int32 HitUnder(USceneComponent* Root, const FVector& At, float Radius, bool bEat)
	{
		if (!Root) { return 0; }
		int32 N = 0;
		TArray<USceneComponent*> Ch;
		Root->GetChildrenComponents(true, Ch);
		Ch.Add(Root);
		for (USceneComponent* X : Ch) { N += Hit(Cast<UStaticMeshComponent>(X), At, Radius, bEat) ? 1 : 0; }
		return N;
	}

	void Collect(const AActor* Actor, TArray<FVector4>& Out)
	{
		if (!Actor) { return; }
		for (const TPair<TWeakObjectPtr<UStaticMeshComponent>, FHoles>& K : Known)
		{
			const UStaticMeshComponent* C = K.Key.Get();
			if (!C || C->GetOwner() != Actor || !C->IsVisible()) { continue; }
			const FTransform T = C->GetComponentTransform();
			for (int32 i = 0; i < K.Value.N; ++i)
			{
				const FVector At = T.TransformPosition(FVector(K.Value.H[i]));
				const float R = K.Value.H[i].W * (float)T.GetScale3D().GetAbsMax();
				FVector4* Same = Out.FindByPredicate([&](const FVector4& O) { return FVector::Dist(FVector(O), At) < FMath::Max(6.f, R * 0.7f); });
				if (Same) { Same->W = FMath::Max(Same->W, (double)R); }
				else { Out.Add(FVector4(At, R)); }
			}
		}
		Out.Sort([](const FVector4& A, const FVector4& B) { return A.W > B.W; });
	}

	void Heal(UStaticMeshComponent* C)
	{
		if (!C || !Known.Remove(C)) { return; }
		for (int32 i = 0; i < NumHoles; ++i) { C->SetCustomPrimitiveDataVector4(FirstData + i * 4, FVector4(0, 0, 0, 0)); }
		if (C->GetMaterial(0) == Broken()) { C->SetMaterial(0, Whole()); }
		else if (C->GetMaterial(0) == MineBroken()) { C->SetMaterial(0, Mine()); }
		else if (C->GetMaterial(0) == RichBroken()) { C->SetMaterial(0, Rich()); }
	}
}
