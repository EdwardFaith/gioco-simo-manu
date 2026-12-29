// EYE IN THE SKY - (Claude di Simo) Il modello delle caserme: vedi Terra/EyeBarracksLook.h.
#include "Terra/EyeBarracksLook.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSkyCraft.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTurretLook.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	constexpr float FileScale = 4.f;   // i file sono a 1/4

	/** Toglie i pezzi e il perno che li muove. */
	void Remove(EyeRobot::FSet& S)
	{
		USceneComponent* Pivot = nullptr;
		for (const EyeRobot::FPart& P : S.Parts) { if (Cast<UEyeTurretLook>(P.Parent)) { Pivot = P.Parent; } }
		EyeSkyCraft::Destroy(S);
		if (Pivot) { Pivot->DestroyComponent(); }
	}
}

void FEyeBarracksLook::Clear()
{
	for (int32 i = 0; i < Num; ++i) { Remove(Set[i]); Style[i] = -1; }
}

void FEyeBarracksLook::Show(AActor* Owner, UEyeBlockMesh* M, EWhat What, int32 InStyle, bool bUp, float Scale)
{
	EyeRobot::FSet& S = Set[What];
	if (!bUp)
	{
		// giu': il modello va in pezzi e sotto si vedono le rovine (o il cantiere) a cubetti
		EyeRobot::BreakAll(S, false);
		M->bGhost = false;
		M->SetHiddenInGame(false);
		M->SetCastShadow(true);
		return;
	}
	if (InStyle != Style[What])
	{
		Remove(S);
		Style[What] = InStyle;
		if (InStyle >= 0 && InStyle <= 2)
		{
			if (What >= Flak) { UEyeTurretLook::Make(Owner, M, InStyle, Scale, S); }   // (costruzioni) le torrette vive, una per fazione
			else
			{
			const TCHAR* F = InStyle == 1 ? TEXT("O") : (InStyle == 2 ? TEXT("V") : TEXT("R"));
			EyeRobot::Add(S, Owner, M, *FString::Printf(TEXT("CAS_%s_%s"), F, TEXT("Generatore")), FVector::ZeroVector, FRotator::ZeroRotator, FileScale * Scale, 1.f);
			}
		}
	}
	else { EyeSkyCraft::Fix(S); }
	const bool bModel = S.Parts.Num() > 0;
	S.SmokeMax = 150.f;   // pezzi grandi: senza limite il fumo copre tutta la caserma
	M->bGhost = bModel;
	M->SetHiddenInGame(bModel);
	M->SetCastShadow(!bModel);
}

void FEyeBarracksLook::Spark(EWhat What, const FVector& At, float Damage)
{
	EyeRobot::FSet& S = Set[What];
	EyeRobot::Hit(S, At, 60.f, 0.f);   // solo il lampo: la vita la decide chi ospita
	if (!S.Parts.Num() || !S.Parts[0].C) { return; }
	for (EyeRobot::FPart& P : S.Parts) { if (!P.bGone) { EyeCarve::Hit(P.C, At, FMath::Clamp(Damage * 0.5f, 12.f, 90.f)); } }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S.Parts[0].C))
	{
		const FLinearColor C = Style[What] == 1 ? FLinearColor(0.6f, 0.57f, 0.5f) : (Style[What] == 2 ? FLinearColor(0.06f, 0.14f, 0.04f) : FLinearColor(0.12f, 0.04f, 0.04f));
		FX->Debris(At, C, Damage > 60.f ? 8 : 3, FVector(0.f, 0.f, 200.f), 500.f, Damage > 60.f ? 22.f : 12.f);
	}
}

void FEyeBarracksLook::Tick(float Dt, UObject* Ctx)
{
	for (EyeRobot::FSet& S : Set) { if (S.Parts.Num()) { EyeRobot::Tick(S, Dt, Ctx); } }
}
