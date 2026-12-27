// EYE IN THE SKY - (Claude di Simo) GLI ANGELI SELVATICI coi modelli veri (Tools/angeli_blender.py, disegni approvati da Simo il 2026-12-27).
// Le vecchie forme restano nascoste per prendere i colpi; i modelli stanno sui perni dei pezzi e volano via quando il pezzo si stacca.
//   Campana celeste: medusa di vetro e marmo, i tentacoli finiscono in mani.   Serafino: a meta' vita la maschera si rompe.
//   Ruota: tre anelli, ogni occhio e' un pezzo: accecato, la ruota spara meno.
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeBlocks.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

using namespace EyeTerra;

void AEyeTerraEnemy::ApplyCelestialModel()
{
	if (Torso == INDEX_NONE) { return; }
	auto Side = [](UStaticMeshComponent* C, float S) { if (C && S < 0.f) { C->SetRelativeScale3D(FVector(1.f, -1.f, 1.f)); } };
	bool bOk = false;
	if (Kind == EEyeEnemyKind::Celestial)
	{
		bOk = ModelOn(Torso, TEXT("AN_C_Campana"), FVector::ZeroVector) != nullptr;
		if (!bOk) { return; }
		ModelOn(Eye, TEXT("AN_C_Occhio"), FVector::ZeroVector);
		ModelOn(Head, TEXT("AN_C_Aureola"), FVector::ZeroVector);
		for (int32 i = 0; i < Arms.Num(); ++i) { Side(ModelOn(Arms[i], TEXT("AN_C_Ala"), FVector::ZeroVector), i == 0 ? -1.f : 1.f); }
		for (int32 i = 0; i < Legs.Num(); ++i) { ModelOn(Legs[i], i % 4 == 3 ? TEXT("AN_C_Mano") : TEXT("AN_C_Tent"), FVector::ZeroVector); }
	}
	else if (Kind == EEyeEnemyKind::Seraph)
	{
		bOk = ModelOn(Torso, TEXT("AN_S_Nucleo"), FVector::ZeroVector) != nullptr;
		if (!bOk) { return; }
		MaskModel = ModelOn(Head, TEXT("AN_S_Maschera"), FVector::ZeroVector);
		for (int32 i = 0; i < Wings.Num(); ++i) { Side(ModelOn(Wings[i], TEXT("AN_S_Ala"), FVector::ZeroVector), i % 2 ? 1.f : -1.f); }
	}
	else if (Kind == EEyeEnemyKind::Wheel)
	{
		bOk = ModelOn(Torso, TEXT("AN_R_Cuore"), FVector::ZeroVector) != nullptr;
		if (!bOk) { return; }
		static const TCHAR* Ring[3] = { TEXT("AN_R_Anello1"), TEXT("AN_R_Anello2"), TEXT("AN_R_Anello3") };
		for (int32 r = 0; r < Rings.Num() && r < 3; ++r) { ModelOn(Rings[r], Ring[r], FVector::ZeroVector); }
		for (int32 k = 0; k < 4 && Rings.Num(); ++k)
		{
			const float A = PI * (0.25f + 0.5f * k);
			const FVector Out(FMath::Cos(A), 0.f, FMath::Sin(A));
			ModelOn(Rings[0], TEXT("AN_R_Ala"), Out * 314.f, FRotationMatrix::MakeFromYX(Out, FVector::YAxisVector).Rotator());
		}
		for (const int32 I : WheelEyes)
		{
			ModelOn(I, TEXT("AN_R_Occhio"), FVector(0.f, 17.f, 0.f));
			ModelOn(I, TEXT("AN_R_Occhio"), FVector(0.f, -17.f, 0.f), FRotator(0.f, 180.f, 0.f));
		}
	}
	if (!bOk) { return; }
	bModelBody = true;
	for (const FEyeBodyPart& P : Parts)
	{
		if (!P.Pivot) { continue; }
		for (USceneComponent* Ch : P.Pivot->GetAttachChildren()) { if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Ch)) { B->SetVisibility(false); EyeBlocks::Sleep(B); } }
	}
}

// Quanti occhi le restano: 1 = tutti, 0 = cieca.
float AEyeTerraEnemy::WheelSight() const
{
	if (WheelEyes.IsEmpty()) { return 1.f; }
	int32 N = 0;
	for (const int32 I : WheelEyes) { N += Parts.IsValidIndex(I) && !Parts[I].bDetached ? 1 : 0; }
	return float(N) / WheelEyes.Num();
}

// La maschera del serafino: si crepa del tutto quando e' a poco piu' di meta' vita, e sotto si vede il fuoco.
void AEyeTerraEnemy::TickCelestialModel()
{
	UStaticMeshComponent* M = MaskModel.Get();
	if (!M || bMaskBroken || !Parts.IsValidIndex(Head) || Parts[Head].bDetached) { return; }
	if (Health > 1100.f * 0.6f && Parts[Head].HP > 420.f * 0.6f) { return; }
	bMaskBroken = true;
	if (UStaticMesh* R = EyeAssets::CloseBody(TEXT("AN_S_MascheraR"))) { M->SetStaticMesh(R); }
	const FVector At = M->GetComponentLocation(), Fw = GetActorForwardVector();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At + Fw * 40.f, FLinearColor(0.8f, 0.78f, 0.72f), 22, Fw * 500.f, 500.f, 14.f); FX->Sparks(At + Fw * 40.f, Fw, 30, FLinearColor(1.f, 0.6f, 0.2f)); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("celestial_choir"), At, 0.8f, 1.8f, 12000.f); }
}
