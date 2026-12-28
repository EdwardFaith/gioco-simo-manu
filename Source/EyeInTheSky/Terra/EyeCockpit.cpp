// EYE IN THE SKY - LA CABINA DI GUIDA STANDARD (vedi EyeCockpit.h). Claude di Simo.
#include "Terra/EyeCockpit.h"
#include "Components/PointLightComponent.h"
#include "Terra/EyeMotion.h"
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
	EyeAssets::PutShape(C, Shape);
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f);   // le forme base sono larghe 100 cm
	EyeAssets::Smooth(C);   // (Claude di Manu) spigoli smussati veri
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

void FEyeCockpit::Build(AActor* InOwner, USceneComponent* Parent, EStyle InStyle, const FLinearColor& InAccent, int32 InFac)
{
	if (Root || !InOwner || !Parent) { return; }
	Owner = InOwner;
	Style = InStyle;
	Accent = InAccent;
	Fac = FMath::Clamp(InFac, 0, 2);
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

	// (Claude di Manu) il modello vero (Tools/cabina_blender.py): sedile coi cuscini, cruscotto, consolle, cloche, manetta
	auto Model = [&](USceneComponent* To, const TCHAR* Name) -> bool
	{
		UStaticMesh* SM = EyeAssets::CloseBody(*FString::Printf(TEXT("CAB_%c_%s"), TEXT("ROV")[Fac], Name));
		if (!SM) { return false; }
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner);
		M->SetupAttachment(To);
		M->SetStaticMesh(SM);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->ComponentTags.AddUnique(TEXT("EyeNoBlock"));
		M->RegisterComponent();
		Owner->AddInstanceComponent(M);
		AllComps.Add(M);
		return true;
	};
	{
		// (Claude di Manu) la luce di cabina, sopra i comandi: nello spazio e di notte le mani e le leve erano nere
		UPointLightComponent* L = NewObject<UPointLightComponent>(Owner);
		L->SetupAttachment(Root);
		L->SetRelativeLocation(FVector(26.f, 0.f, 146.f));
		L->SetMobility(EComponentMobility::Movable);
		L->SetCastShadows(false);
		L->SetAttenuationRadius(190.f);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f);
		L->SetLightColor(Fac == 0 ? FLinearColor(1.f, 0.72f, 0.55f) : (Fac == 1 ? FLinearColor(1.f, 0.9f, 0.68f) : FLinearColor(0.72f, 1.f, 0.66f)));
		L->RegisterComponent();
		Owner->AddInstanceComponent(L);
		AllComps.Add(L);
	}
	const bool bModel = Model(Root, TEXT("Base"));
	if (bModel)
	{
		StickJoint = Joint(Root, JointAt(1));
		Model(StickJoint, TEXT("Cloche"));
		if (Fac != 2) Lit(StickJoint, CkCyl, FVector(1.6f, 0, 28.6f), FVector(1.6f, 1.6f, 1.2f), FLinearColor(1.f, 0.1f, 0.05f), 4.f);
		ThrottleJoint = Joint(Root, JointAt(0));
		Model(ThrottleJoint, TEXT("Manetta"));
		if (Fac != 2) Lit(ThrottleJoint, CkCube, FVector(3.f, 0, 19), FVector(0.5f, 8, 0.9f), Accent, 3.f);
		if (Style == Wing) { Model(Root, TEXT("Telaio")); }
		// GLI STRUMENTI: l'orizzonte che resta dritto, il motore a tacche, il radar che gira
		USceneComponent* Top = Joint(Root, FVector(90, 0, 68), FRotator(38, 0, 0));
		Lit(Top, CkCube, FVector(0, 0, 2.6f), FVector(26, 40, 0.6f), Cyan, 0.05f);
		Lit(Top, CkCube, FVector(0, -46, 2.6f), FVector(24, 34, 0.6f), Accent, 0.05f);
		Lit(Top, CkCube, FVector(0, 46, 2.6f), FVector(24, 34, 0.6f), Green, 0.04f);
		Horizon = Joint(Top, FVector(0, 0, 3.1f));
		Lit(Horizon, CkCube, FVector(0, 0, 0), FVector(0.7f, 30, 0.2f), Cyan, 1.8f);
		for (int32 k = 1; k <= 2; ++k) for (const float S : { -1.f, 1.f }) { Lit(Horizon, CkCube, FVector(S * k * 3.6f, 0, 0), FVector(0.35f, 13.f - k * 3.f, 0.2f), Cyan, 0.9f); }
		for (const float S : { -1.f, 1.f }) { Lit(Top, CkCube, FVector(0, S * 5.f, 3.4f), FVector(0.8f, 5, 0.2f), FLinearColor(1.f, 0.75f, 0.2f), 2.2f); }
		Lit(Top, CkCube, FVector(0, 0, 3.4f), FVector(0.9f, 0.9f, 0.2f), FLinearColor(1.f, 0.75f, 0.2f), 2.2f);
		for (int32 k = 0; k < 10; ++k) { Bars.Add(Lit(Top, CkCube, FVector(-9.5f + k * 2.1f, -46, 3.1f), FVector(1.3f, 9.f + k * 1.9f, 0.2f), k > 7 ? FLinearColor(1.f, 0.12f, 0.05f) : Accent, 1.5f)); }
		for (int32 k = 0; k < 28; ++k)
		{
			const float A = k * 2.f * PI / 28.f;
			for (const float Rr : { 5.f, 10.5f }) { Lit(Top, CkCube, FVector(FMath::Cos(A) * Rr, 46.f + FMath::Sin(A) * Rr, 3.1f), FVector(0.3f, Rr * 0.2f, 0.2f), Green, 0.7f, FRotator(0, FMath::RadiansToDegrees(A), 0)); }
		}
		Sweep = Joint(Top, FVector(0, 46, 3.3f));
		Lit(Sweep, CkCube, FVector(5.2f, 0, 0), FVector(10.4f, 0.5f, 0.2f), Green, 2.f);
		for (const float S : { -1.f, 1.f })
		{
			for (int32 k = 0; k < 4; ++k) { Lit(Root, CkCube, FVector(26.f + k * 12.f, S * 62.f, 60.9f), FVector(5.6f, 8.6f, 0.8f), (k % 2) ? Green : Accent, k == 1 ? 1.4f : 0.5f); }
		}
	}
	else
	{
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
	StickJoint = Joint(Root, JointAt(1));
	Part(StickJoint, CkCyl, FVector(0, 0, 9), FVector(3.5f, 3.5f, 18), CkSteel, 0.3f, 0.9f);
	Part(StickJoint, CkCube, FVector(0, 0, 21), FVector(5.5f, 6.5f, 11), CkDark, 0.6f);
	Lit(StickJoint, CkCyl, FVector(1.5f, 0, 27), FVector(2.2f, 2.2f, 1.5f), FLinearColor(1.f, 0.1f, 0.05f), 4.f);
	Part(Root, CkCube, JointAt(1), FVector(10, 10, 4), CkDark, 0.5f);
	ThrottleJoint = Joint(Root, JointAt(0));
	Part(ThrottleJoint, CkCyl, FVector(0, 0, 9), FVector(3, 3, 18), CkSteel, 0.3f, 0.9f);
	Part(ThrottleJoint, CkCube, FVector(0, 0, 19), FVector(6, 10, 5), CkDark, 0.6f);
	Lit(ThrottleJoint, CkCube, FVector(3.1f, 0, 19), FVector(0.4f, 8, 1.2f), Accent, 3.f);
	Part(Root, CkCube, JointAt(0), FVector(14, 8, 4), CkDark, 0.5f);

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
	if (bModel) { Power = 0.f; bVisible = true; return; }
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

void FEyeCockpit::SolveLeg(const FVector& Hip, const FVector& Tip, const FVector& Pole, float S, FTransform& OutFemur, FTransform& OutTibia)
{
	// le misure dei modelli (Tools/cacciatrice_blender.py): anca (0,0), ginocchio (48,52), punta (85,-73)
	const float L1 = 70.8f * S, L2 = 130.4f * S;
	const FVector To = Tip - Hip;
	const float D = FMath::Clamp((float)To.Size(), FMath::Abs(L2 - L1) * 1.02f, (L1 + L2) * 0.995f);
	const FVector X = To.GetSafeNormal();
	const FVector P = (Pole - X * FVector::DotProduct(Pole, X)).GetSafeNormal();
	const float Along = (L1 * L1 - L2 * L2 + D * D) / (2.f * D);
	const FVector Knee = Hip + X * Along + P * FMath::Sqrt(FMath::Max(0.f, L1 * L1 - Along * Along));
	const FVector N = FVector::CrossProduct(P, X).GetSafeNormal();
	auto Lay = [&](const FVector& Dir, float Pitch) { return FRotationMatrix::MakeFromXY(Dir, N).ToQuat() * FRotator(Pitch, 0.f, 0.f).Quaternion().Inverse(); };
	OutFemur = FTransform(Lay((Knee - Hip).GetSafeNormal(), 47.3f), Hip, FVector(S));
	OutTibia = FTransform(Lay((Tip - Knee).GetSafeNormal(), -73.5f), Knee, FVector(S));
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
	Bars.Reset();
	Root = StickJoint = ThrottleJoint = Horizon = Sweep = nullptr;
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
	for (USceneComponent* C : Root->GetAttachChildren()) { if (UPointLightComponent* L = Cast<UPointLightComponent>(C)) { L->SetIntensity(5.f * FMath::Max(0.f, Power - 0.3f) / 0.7f); break; } }
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		if (!Screens[i]) { continue; }
		const float Flicker = 0.92f + 0.08f * FMath::Sin(Time * (3.f + i * 0.7f) + i);
		Screens[i]->SetScalarParameterValue(TEXT("Intensity"), ScreenColors[i].A * Power * Flicker);
	}
	if (StickJoint)
	{
		// pitch negativo = la leva verso il cruscotto (prua giu'), verso il pilota tira su; il motore la fa vibrare appena
		float X = StickAt.X, Y = StickAt.Y, VX = StickV.X, VY = StickV.Y;
		EyeMotion::Spring(X, VX, Stick.X, 16.f, Dt);
		EyeMotion::Spring(Y, VY, Stick.Y, 16.f, Dt);
		StickAt = FVector2D(X, Y); StickV = FVector2D(VX, VY);
		const float Buzz = bPiloted ? 0.35f * (0.3f + Throttle) : 0.f;
		StickJoint->SetRelativeRotation(FRotator(X * 20.f + Buzz * FMath::Sin(Time * 47.f), 0.f, Y * 20.f + Buzz * FMath::Sin(Time * 39.f + 1.f)));
	}
	if (Horizon)
	{
		// l'orizzonte resta fermo col cielo mentre la nave si piega
		const FRotator At = Root->GetComponentRotation();
		Horizon->SetRelativeLocationAndRotation(FVector(FMath::Clamp(-At.Pitch * 0.14f, -5.f, 5.f), 0.f, 3.1f), FRotator(0.f, -At.Roll, 0.f));
	}
	if (Sweep) { Sweep->SetRelativeRotation(FRotator(0.f, FMath::Fmod(Time * 110.f, 360.f), 0.f)); }
	for (int32 k = 0; k < Bars.Num(); ++k)
	{
		const bool bOn = bPiloted && ThrAt * Bars.Num() + 0.6f * FMath::Sin(Time * 9.f + k) * (ThrAt > 0.05f ? 0.4f : 0.f) > k;
		if (Bars[k] && Bars[k]->IsVisible() != bOn) { Bars[k]->SetVisibility(bOn); }
	}
	if (ThrottleJoint)
	{
		// avanti = piu' gas (prima era al contrario: verso il pilota)
		EyeMotion::Spring(ThrAt, ThrV, FMath::Clamp(Throttle, 0.f, 1.f), 7.f, Dt);
		ThrottleJoint->SetRelativeRotation(FRotator(FMath::Lerp(24.f, -30.f, ThrAt), 0.f, 0.f));
	}
}
