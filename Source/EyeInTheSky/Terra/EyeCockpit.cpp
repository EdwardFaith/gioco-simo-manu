// EYE IN THE SKY - LA CABINA DI GUIDA STANDARD (vedi EyeCockpit.h). Claude di Simo.
#include "Terra/EyeCockpit.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

namespace
{
	const TCHAR* CkCube = TEXT("Cube");
	const TCHAR* CkCyl = TEXT("Cylinder");
	const TCHAR* CkBall = TEXT("Sphere");
	constexpr uint32 CkLeather = 0x1c1a1e, CkFrame = 0x2a2c30, CkPanel = 0x202327, CkDark = 0x141517, CkSteel = 0x6a6e72, CkRed = 0xb01818;

	FLinearColor CkHex(uint32 H)
	{
		return FLinearColor(FColor((H >> 16) & 255, (H >> 8) & 255, H & 255));
	}
}

USceneComponent* FEyeCockpit::Joint(USceneComponent* Parent, const FVector& At, const FRotator& Rot)
{
	USceneComponent* J = NewObject<USceneComponent>(Owner);
	J->SetupAttachment(Parent);
	J->SetRelativeLocationAndRotation(At, Rot);
	J->RegisterComponent();
	Owner->AddInstanceComponent(J);
	AllComps.Add(J);
	return J;
}

UStaticMeshComponent* FEyeCockpit::Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough, float Metal, const FRotator& Rot)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::CubeShape(Shape));
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f);   // le forme base sono larghe 100 cm
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(true);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	EyeAssets::ApplySurface(C, CkHex(Hex), Rough, Metal);
	AllComps.Add(C);
	return C;
}

UStaticMeshComponent* FEyeCockpit::Lit(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, const FLinearColor& Color, float InPower, const FRotator& Rot)
{
	UStaticMeshComponent* C = Part(Parent, Shape, At, SizeCm, CkDark, 0.2f, 0.f, Rot);
	C->SetCastShadow(false);
	C->ComponentTags.AddUnique(TEXT("EyeNoBlock"));   // gli schermi e le spie restano luci (si accendono col pilota)
	if (UMaterialInstanceDynamic* M = EyeAssets::ApplyNeon(C, Color, InPower))
	{
		Screens.Add(M);
		ScreenColors.Add(FLinearColor(Color.R, Color.G, Color.B, InPower));   // A = la luce di base
	}
	return C;
}

void FEyeCockpit::Build(AActor* InOwner, USceneComponent* Parent, EStyle InStyle, const FLinearColor& InAccent)
{
	if (Root || !InOwner || !Parent) { return; }
	Owner = InOwner;
	Style = InStyle;
	Accent = InAccent;
	Root = NewObject<USceneComponent>(Owner);
	Root->ComponentTags.AddUnique(TEXT("EyeSeatFrame"));
	Root->SetupAttachment(Parent);
	Root->SetUsingAbsoluteLocation(true);
	Root->SetUsingAbsoluteRotation(true);
	Root->SetUsingAbsoluteScale(true);
	Root->RegisterComponent();
	Owner->AddInstanceComponent(Root);
	AllComps.Add(Root);

	const FLinearColor Cyan(0.2f, 0.85f, 1.f), Green(0.3f, 1.f, 0.45f);

	// IL SEDILE: colonna, seduta, fianchi imbottiti, schienale inclinato all'indietro, poggiatesta, braccioli
	Part(Root, CkCyl, FVector(-2, 0, 20), FVector(26, 26, 40), CkFrame, 0.4f, 0.7f);
	Part(Root, CkCube, FVector(-2, 0, 46), FVector(52, 50, 12), CkLeather, 0.75f);
	for (const float S : { -1.f, 1.f }) { Part(Root, CkCube, FVector(-2, S * 24.f, 53), FVector(50, 6, 8), CkLeather, 0.75f); }
	{
		USceneComponent* Back = Joint(Root, FVector(-24, 0, 50), FRotator(12, 0, 0));   // pitch +: la cima va indietro
		Part(Back, CkCube, FVector(-4, 0, 40), FVector(10, 50, 80), CkLeather, 0.75f);
		for (const float S : { -1.f, 1.f }) { Part(Back, CkCube, FVector(1, S * 23.f, 36), FVector(8, 7, 64), CkLeather, 0.75f); }
		Part(Back, CkCube, FVector(-4, 0, 92), FVector(11, 30, 22), CkLeather, 0.75f);
		Part(Back, CkCube, FVector(-10.5f, 0, 40), FVector(3, 30, 50), CkFrame, 0.4f, 0.7f);
		Lit(Back, CkCube, FVector(-1, 0, 104), FVector(12, 20, 1.2f), Accent, 1.2f);   // la striscia sul poggiatesta (si vede da dietro)
	}
	for (const float S : { -1.f, 1.f })
	{
		Part(Root, CkCube, FVector(8, S * 32.f, 66), FVector(46, 9, 7), CkFrame, 0.45f, 0.6f);
		Part(Root, CkCube, FVector(-10, S * 32.f, 56), FVector(6, 6, 20), CkFrame, 0.45f, 0.6f);
	}
	// LA CLOCHE (a destra) e LA MANETTA (a sinistra), in fondo ai braccioli
	StickJoint = Joint(Root, FVector(27, 32, 70));
	Part(StickJoint, CkCyl, FVector(0, 0, 9), FVector(3.5f, 3.5f, 18), CkSteel, 0.3f, 0.9f);
	Part(StickJoint, CkCube, FVector(0, 0, 21), FVector(5.5f, 6.5f, 11), CkDark, 0.6f);
	Lit(StickJoint, CkCyl, FVector(1.5f, 0, 27), FVector(2.2f, 2.2f, 1.5f), FLinearColor(1.f, 0.1f, 0.05f), 4.f);
	Part(Root, CkCube, FVector(27, 32, 70), FVector(10, 10, 4), CkDark, 0.5f);
	ThrottleJoint = Joint(Root, FVector(24, -32, 70));
	Part(ThrottleJoint, CkCyl, FVector(0, 0, 9), FVector(3, 3, 18), CkSteel, 0.3f, 0.9f);
	Part(ThrottleJoint, CkCube, FVector(0, 0, 19), FVector(6, 10, 5), CkDark, 0.6f);
	Lit(ThrottleJoint, CkCube, FVector(3.1f, 0, 19), FVector(0.4f, 8, 1.2f), Accent, 3.f);
	Part(Root, CkCube, FVector(24, -32, 70), FVector(14, 8, 4), CkDark, 0.5f);

	// IL CRUSCOTTO: basso (sotto la linea degli occhi: la vista davanti resta libera), tre schermi inclinati verso il pilota
	Part(Root, CkCube, FVector(100, 0, 32), FVector(36, 136, 64), CkPanel, 0.55f, 0.3f);
	{
		USceneComponent* Top = Joint(Root, FVector(90, 0, 68), FRotator(38, 0, 0));
		Part(Top, CkCube, FVector(0, 0, 0), FVector(40, 136, 4), CkDark, 0.5f, 0.3f);
		Lit(Top, CkCube, FVector(0, 0, 3.f), FVector(26, 40, 1), Cyan, 0.8f);
		Lit(Top, CkCube, FVector(0, -46, 3.f), FVector(24, 34, 1), Accent, 0.7f);
		Lit(Top, CkCube, FVector(0, 46, 3.f), FVector(24, 34, 1), Green, 0.7f);
		// le righe sugli schermi
		for (int32 k = 0; k < 3; ++k) { Lit(Top, CkCube, FVector(-6.f + k * 6.f, 0, 3.6f), FVector(1.2f, 30, 0.4f), FLinearColor(0.8f, 1.f, 1.f), 1.2f); }
	}
	Part(Root, CkCube, FVector(116, 0, 74), FVector(8, 140, 8), CkFrame, 0.4f, 0.6f);   // il bordo del cruscotto
	// LE CONSOLLE LATERALI con i tasti
	for (const float S : { -1.f, 1.f })
	{
		Part(Root, CkCube, FVector(44, S * 64.f, 30), FVector(60, 18, 60), CkPanel, 0.55f, 0.3f);
		for (int32 k = 0; k < 4; ++k)
		{
			Lit(Root, CkCube, FVector(26.f + k * 12.f, S * 62.f, 60.6f), FVector(6, 9, 1), (k % 2) ? Green : Accent, 1.5f);
		}
		Lit(Root, CkCube, FVector(44, S * 72.5f, 42), FVector(40, 0.8f, 3), Cyan, 1.f);
	}
	// IL MIRINO: quattro angoli luminosi davanti agli occhi (leggeri, non coprono niente)
	{
		const FVector C(64, 0, 124);
		const FLinearColor Hud(0.35f, 1.f, 0.55f);
		for (const float Sy : { -1.f, 1.f }) for (const float Sz : { -1.f, 1.f })
		{
			Lit(Root, CkCube, C + FVector(0, Sy * 13.f, Sz * 9.f), FVector(0.3f, 5, 0.5f), Hud, 0.7f);
			Lit(Root, CkCube, C + FVector(0, Sy * 15.2f, Sz * 7.f), FVector(0.3f, 0.5f, 4.5f), Hud, 0.7f);
		}
	}
	// (Claude di Manu) A CUBETTI come il resto: sedile, cruscotto e consolle erano scatole lisce. Un disegno per snodo, le luci restano fuori
	TArray<USceneComponent*> Joints;
	for (USceneComponent* C : AllComps) { if (C && !Cast<UStaticMeshComponent>(C)) { Joints.Add(C); } }
	const double T0 = FPlatformTime::Seconds();
	for (USceneComponent* J : Joints) { if (UEyeBlockMesh* M = EyeBlocks::Blockify(J, 2.5f, false)) { AllComps.Add(M); } }
	AllComps.RemoveAll([](const USceneComponent* C) { return !IsValid(C); });
	UE_LOG(LogTemp, Display, TEXT("EyeCockpit: cabina a cubetti in %.1f ms"), (FPlatformTime::Seconds() - T0) * 1000.0);
	Power = 0.f;
	bVisible = true;
}

void FEyeCockpit::Destroy()
{
	for (int32 i = AllComps.Num() - 1; i >= 0; --i)
	{
		if (AllComps[i]) { AllComps[i]->DestroyComponent(); }
	}
	AllComps.Reset();
	Screens.Reset();
	ScreenColors.Reset();
	Root = StickJoint = ThrottleJoint = nullptr;
}

void FEyeCockpit::SetVisible(bool bOn)
{
	if (!Root || bOn == bVisible) { return; }
	bVisible = bOn;
	Root->SetVisibility(bOn, true);
}

void FEyeCockpit::Place(const FVector& Floor, const FQuat& Rot)
{
	if (Root) { Root->SetWorldLocationAndRotation(Floor, Rot); }
}

FVector FEyeCockpit::GetEye() const
{
	return Root ? Root->GetComponentTransform().TransformPosition(EyeLocal()) : FVector::ZeroVector;
}

void FEyeCockpit::Tick(float Dt, const FVector2D& Stick, float Throttle, bool bPiloted)
{
	if (!Root || !bVisible) { return; }
	Time += Dt;
	// col pilota seduto la cabina si accende (all'avvio un lampo e poi la luce piena); vuota resta in penombra
	Power = FMath::FInterpTo(Power, bPiloted ? 1.f : 0.3f, Dt, bPiloted ? 2.5f : 1.f);
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		if (!Screens[i]) { continue; }
		const float Flicker = 0.92f + 0.08f * FMath::Sin(Time * (3.f + i * 0.7f) + i);
		Screens[i]->SetScalarParameterValue(TEXT("Intensity"), ScreenColors[i].A * Power * Flicker);
	}
	if (StickJoint)
	{
		const FRotator Want(-Stick.X * 16.f, 0.f, Stick.Y * 16.f);
		StickJoint->SetRelativeRotation(FMath::RInterpTo(StickJoint->GetRelativeRotation(), Want, Dt, 10.f));
	}
	if (ThrottleJoint)
	{
		const FRotator Want(FMath::Lerp(-22.f, 28.f, FMath::Clamp(Throttle, 0.f, 1.f)), 0.f, 0.f);
		ThrottleJoint->SetRelativeRotation(FMath::RInterpTo(ThrottleJoint->GetRelativeRotation(), Want, Dt, 6.f));
	}
}
