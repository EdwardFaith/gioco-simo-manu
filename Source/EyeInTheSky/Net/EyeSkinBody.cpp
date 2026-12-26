// EYE IN THE SKY - (Claude di Manu) il corpo unico con lo scheletro: vedi EyeSkinBody.h.
#include "Net/EyeSkinBody.h"

#include "Core/EyeAssets.h"
#include "Net/EyeStyle.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* Names[FEyeSkinBody::NumBones] = { TEXT("Busto"), TEXT("BraccioS"), TEXT("AvambraccioS"), TEXT("CosciaS"), TEXT("StincoS"), TEXT("BraccioD"), TEXT("AvambraccioD"), TEXT("CosciaD"), TEXT("StincoD") };

	// da Tools/corpo_unico.py (righe TELAIO e PRESA): origine e assi X Y Z di ogni pezzo quando il corpo sta in piedi fermo
	const float Rest[FEyeSkinBody::NumBones][12] = {
		{ 0.00000f, 0.00000f, 96.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f },
		{ -2.19139f, -20.29730f, 146.06617f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99452f, -0.10453f, 0.00000f, 0.10453f, 0.99452f },
		{ -2.19139f, -23.19642f, 118.48290f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99452f, -0.10453f, 0.00000f, 0.10453f, 0.99452f },
		{ 2.68960f, -11.13687f, 97.62393f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99993f, -0.01200f, 0.00000f, 0.01200f, 0.99993f },
		{ 2.68960f, -11.69869f, 50.80609f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f },
		{ -2.19139f, 20.29730f, 146.06617f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99452f, 0.10453f, 0.00000f, -0.10453f, 0.99452f },
		{ -2.19139f, 23.19642f, 118.48290f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99452f, 0.10453f, 0.00000f, -0.10453f, 0.99452f },
		{ 2.68960f, 11.13687f, 97.62393f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 0.99993f, 0.01200f, 0.00000f, -0.01200f, 0.99993f },
		{ 2.68960f, 11.69869f, 50.80609f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f, 0.00000f, 0.00000f, 0.00000f, 1.00000f }
	};
	const float Grip[2][2][12] = {
		{ { -2.20000f, -20.30000f, 0.00000f, 0.53769f, 0.70757f, 0.45852f, -0.66536f, 0.69011f, -0.28470f, -0.51787f, -0.15199f, 0.84185f },
		  { 12.14511f, -16.08974f, -23.31912f, -0.20256f, 0.20017f, 0.95859f, -0.66536f, 0.69011f, -0.28470f, -0.71852f, -0.69547f, -0.00660f } },
		{ { -2.20000f, 20.30000f, 0.00000f, 0.62970f, -0.59570f, -0.49861f, 0.75338f, 0.62484f, 0.20494f, 0.18946f, -0.50470f, 0.84225f },
		  { -7.44817f, 34.28011f, -23.33031f, -0.12275f, -0.17256f, 0.97732f, 0.75338f, 0.62484f, 0.20494f, -0.64603f, 0.76145f, 0.05330f } }
	};

	FTransform Frame(const float (&F)[12])
	{
		return FTransform(FVector(F[3], F[4], F[5]), FVector(F[6], F[7], F[8]), FVector(F[9], F[10], F[11]), FVector(F[0], F[1], F[2]));
	}
	/** Il punto piu' vicino dentro il corpo (posa di partenza), capsula di ogni osso: il colpo si ferma un po' fuori dal modello. */
	struct FCap { FVector A, B; float R; };
	const FCap Caps[FEyeSkinBody::NumBones] = {
		{ { 0, 0, 4 }, { -1, 0, 44 }, 14.f },
		{ { 0, 0, -2 }, { 0, 0, -26 }, 5.f }, { { 0, 0, -2 }, { 0, 0, -36 }, 4.f }, { { 0, 0, -4 }, { 0, 0, -44 }, 7.f }, { { 0, 0, -3 }, { 0, 0, -44 }, 5.f },
		{ { 0, 0, -2 }, { 0, 0, -26 }, 5.f }, { { 0, 0, -2 }, { 0, 0, -36 }, 4.f }, { { 0, 0, -4 }, { 0, 0, -44 }, 7.f }, { { 0, 0, -3 }, { 0, 0, -44 }, 5.f } };
}

UPoseableMeshComponent* FEyeSkinBody::Build(AActor* Owner, USceneComponent* Root)
{
	Reset();
	USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Modelli/SK_R_Corpo.SK_R_Corpo"));
	if (!SK || !Owner || !Root) { return nullptr; }
	const FReferenceSkeleton& Ref = SK->GetRefSkeleton();
	TArray<FTransform> At = Ref.GetRefBonePose();
	for (int32 i = 1; i < At.Num(); ++i) { const int32 P = Ref.GetParentIndex(i); if (P >= 0) { At[i] = At[i] * At[P]; } }
	for (int32 b = 0; b < NumBones; ++b)
	{
		Index[b] = Ref.FindBoneIndex(Names[b]);
		if (Index[b] == INDEX_NONE) { UE_LOG(LogTemp, Warning, TEXT("EyeSkinBody: manca l'osso %s"), Names[b]); return nullptr; }
		Offset[b] = At[Index[b]] * Frame(Rest[b]).Inverse();
		Last[b] = Frame(Rest[b]);
	}
	Mesh = NewObject<UPoseableMeshComponent>(Owner);
	Mesh->SetupAttachment(Root);
	Mesh->SetSkinnedAssetAndUpdate(SK);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(true);
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Mesh->BoundsScale = 1.6f;
	Mesh->RegisterComponent();
	Owner->AddInstanceComponent(Mesh);
	bMine = false;
	LastHide = ~0u;
	Dress();
	return Mesh;
}

void FEyeSkinBody::Pose(const FTransform (&Now)[NumBones], uint32 Hide)
{
	if (!Mesh) { return; }
	bool bSame = Hide == LastHide;
	for (int32 b = 0; b < NumBones && bSame; ++b) { bSame = Last[b].Equals(Now[b], 0.002); }
	if (bSame) { return; }
	const USkinnedAsset* SK = Mesh->GetSkinnedAsset();
	if (!SK || Mesh->BoneSpaceTransforms.Num() != SK->GetRefSkeleton().GetNum()) { return; }
	const FReferenceSkeleton& Ref = SK->GetRefSkeleton();
	// le altre ossa (la radice) restano ferme; le nostre vanno dove sta il loro pezzo
	TArray<FTransform, TInlineAllocator<16>> At;
	At.SetNum(Ref.GetNum());
	for (int32 i = 0; i < Ref.GetNum(); ++i)
	{
		const int32 P = Ref.GetParentIndex(i);
		At[i] = P >= 0 ? Ref.GetRefBonePose()[i] * At[P] : Ref.GetRefBonePose()[i];
		for (int32 b = 0; b < NumBones; ++b)
		{
			if (Index[b] != i) { continue; }
			At[i] = Offset[b] * Now[b];
			if (Hide & (1u << b)) { At[i].SetScale3D(At[i].GetScale3D() * 0.001); }
		}
		Mesh->BoneSpaceTransforms[i] = P >= 0 ? At[i].GetRelativeTransform(At[P]) : At[i];
	}
	for (int32 b = 0; b < NumBones; ++b) { Last[b] = Now[b]; }
	LastHide = Hide;
	Mesh->MarkRefreshTransformDirty();
}

void FEyeSkinBody::Dress()
{
	static UMaterialInterface* M[4] = { EyeAssets::Material(TEXT("M_CorpoVivo")), EyeAssets::Material(TEXT("M_CorpoVivoRotto")), EyeAssets::Material(TEXT("M_CorpoVivoMio")), EyeAssets::Material(TEXT("M_CorpoVivoMioRotto")) };
	if (UMaterialInterface* W = M[(NumHoles > 0 ? 1 : 0) + (bMine ? 2 : 0)]) { if (Mesh->GetMaterial(0) != W) { Mesh->SetMaterial(0, W); } }
}

void FEyeSkinBody::Paint(const FEyeStyle& Style)
{
	if (!Mesh) { return; }
	bMine = Style.HasPaint();
	if (bMine) { Style.PaintData(Mesh); }
	Dress();
}

bool FEyeSkinBody::Hit(const FVector& World, float Radius)
{
	if (!Mesh) { return false; }
	const FVector P = Mesh->GetComponentTransform().InverseTransformPosition(World);
	float Best = 1e9f;
	FVector L = FVector::ZeroVector;
	for (int32 b = 0; b < NumBones; ++b)
	{
		if (LastHide & (1u << b)) { continue; }
		const FVector Q = Last[b].InverseTransformPosition(P), On = FMath::ClosestPointOnSegment(Q, Caps[b].A, Caps[b].B);
		const float D = FVector::Dist(Q, On) - Caps[b].R;
		if (D < Best) { Best = D; L = Frame(Rest[b]).TransformPosition(On + (Q - On).GetClampedToMaxSize(Caps[b].R)); }
	}
	if (Best > 11.f) { return false; }
	const float R = FMath::Clamp(Radius, 3.f, 14.f);
	int32 k = INDEX_NONE;
	for (int32 i = 0; i < NumHoles; ++i) { if (FVector::Dist(FVector(Holes[i]), L) < Holes[i].W + R * 0.2f) { k = i; } }
	if (k == INDEX_NONE && NumHoles >= 6) { k = 0; for (int32 i = 1; i < 6; ++i) { if (FVector::DistSquared(FVector(Holes[i]), L) < FVector::DistSquared(FVector(Holes[k]), L)) { k = i; } } }
	if (k == INDEX_NONE) { k = NumHoles++; Holes[k] = FVector4(L, R); }
	else { Holes[k] = FVector4(FMath::Lerp(FVector(Holes[k]), L, 0.3), FMath::Min(FMath::Pow(Holes[k].W * Holes[k].W * Holes[k].W + R * R * R, 1.0 / 3.0), 16.0)); }
	Mesh->SetCustomPrimitiveDataVector4(12 + k * 4, Holes[k]);   // gli stessi dati di Core/EyeCarve
	Dress();
	return true;
}

void FEyeSkinBody::Heal()
{
	if (!Mesh || !NumHoles) { return; }
	for (int32 i = 0; i < 6; ++i) { Mesh->SetCustomPrimitiveDataVector4(12 + i * 4, FVector4(0, 0, 0, 0)); }
	NumHoles = 0;
	Dress();
}

void FEyeSkinBody::Holding(int32 Side, FTransform& Arm, FTransform& Fore) { Arm = Frame(Grip[Side][0]); Fore = Frame(Grip[Side][1]); }
