#include "Net/EyeCharPreview.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeArsenal.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AEyeCharPreview::AEyeCharPreview()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
	Turn = CreateDefaultSubobject<USceneComponent>(TEXT("Turn"));
	Turn->SetupAttachment(Base);
	// le luci: una calda davanti, una fredda di taglio dietro, una debole da sotto (la pedana)
	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Key"));
	KeyLight->SetupAttachment(Base);
	KeyLight->SetRelativeLocation(FVector(215.f, -130.f, 235.f));
	KeyLight->SetIntensity(42000.f);
	KeyLight->SetSourceRadius(34.f);
	KeyLight->SetAttenuationRadius(900.f);
	KeyLight->SetLightColor(FLinearColor(0.7f, 0.84f, 1.f));
	KeyLight->SetCastShadows(false);
	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Rim"));
	RimLight->SetupAttachment(Base);
	RimLight->SetRelativeLocation(FVector(-148.f, 148.f, 205.f));
	RimLight->SetIntensity(22000.f);
	RimLight->SetSourceRadius(18.f);
	RimLight->SetAttenuationRadius(800.f);
	RimLight->SetLightColor(FLinearColor(0.55f, 0.7f, 1.f));
	RimLight->SetCastShadows(false);
	FillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Fill"));
	FillLight->SetupAttachment(Base);
	FillLight->SetRelativeLocation(FVector(190.f, 120.f, 90.f));
	FillLight->SetIntensity(1850.f);
	FillLight->SetSourceRadius(26.f);
	FillLight->SetAttenuationRadius(600.f);
	FillLight->SetCastShadows(false);
}

UStaticMeshComponent* AEyeCharPreview::Glow(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, const FLinearColor& Color, float Emissive)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetRelativeLocation(At);
	M->SetRelativeScale3D(SizeCm / 100.f);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, 0.4f);
	M->SetCustomPrimitiveDataFloat(5, 0.3f);
	M->RegisterComponent();
	AddInstanceComponent(M);
	return M;
}

AEyeCharPreview* AEyeCharPreview::Find(UWorld* World)
{
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeCharPreview> It(World); It; ++It) { return *It; }
	return nullptr;
}

AEyeCharPreview* AEyeCharPreview::Ensure(UWorld* World, const FVector& At)
{
	if (AEyeCharPreview* P = Find(World)) { return P; }
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeCharPreview* P = World->SpawnActor<AEyeCharPreview>(AEyeCharPreview::StaticClass(), FTransform(At), SP);
	if (!P) { return nullptr; }
	// la pedana: un disco scuro con l'anello del colore della fazione
	P->PlainOff.Add(P->Glow(P->Base, TEXT("Cylinder"), FVector(0.f, 0.f, -5.f), FVector(170.f, 170.f, 10.f), FLinearColor(0.02f, 0.02f, 0.025f), 0.f));
	P->Ring = P->Glow(P->Base, TEXT("Cylinder"), FVector(0.f, 0.f, -3.f), FVector(178.f, 178.f, 4.f), FLinearColor(1.f, 0.2f, 0.1f), 3.f);
	// le sfere dei 4 poteri
	for (int32 k = 0; k < 4; ++k)
	{
		P->Orbs.Add(P->Glow(P->Base, TEXT("Sphere"), FVector(0.f, 0.f, 120.f), FVector(11.f), FLinearColor::White, 6.f));
	}
	P->PlainOff.Add(P->Ring);
	for (UStaticMeshComponent* O : P->Orbs) { P->PlainOff.Add(O); }
	return P;
}

void AEyeCharPreview::SetLook(int32 InFaction, int32 InOutfit, const int32 InPowers[4], int32 InVisor, uint32 InStyle)
{
	for (int32 k = 0; k < 4; ++k)
	{
		Powers[k] = InPowers[k];
		if (Orbs.IsValidIndex(k) && Orbs[k])
		{
			const FLinearColor C = EyeItems::PowerColor(FMath::Clamp(Powers[k], 0, (int32)EyeItems::P_Num - 1));
			Orbs[k]->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.85f));
		}
	}
	BuildStage(FMath::Clamp(InFaction, 0, (int32)EyeFaction::Count - 1));   // (Claude di Simo) la scena della fazione
	if (Ring)
	{
		const FLinearColor F = EyeFaction::Color(FMath::Clamp(InFaction, 0, (int32)EyeFaction::Count - 1));
		Ring->SetCustomPrimitiveDataVector4(0, FVector4(F.R, F.G, F.B, 1.65f));
	}
	if (Chosen >= 0)
	{
		if (bRankUp && InFaction == Faction && InStyle == Style) { Visor = InVisor; return; }
		Avatar.Destroy();
		Faction = InFaction; Style = InStyle; Outfit = InOutfit; Visor = InVisor;
		const int32 Mk = InVisor;
		for (int32 k = 0; k < 3; ++k)
		{
			if (!Spots.IsValidIndex(k))
			{
				USceneComponent* C = NewObject<USceneComponent>(this);
				C->SetupAttachment(Base);
				C->RegisterComponent();
				AddInstanceComponent(C);
				Spots.Add(C);
			}
			Rank[k].Destroy();
			Rank[k].Build(this, Spots[k], Faction, Outfit, EyeMarks::Pack(k + 1, (Mk >> 4) & 15), Style);
			Ahead[k] = k == Chosen ? 1.f : 0.f;
		}
		bRankUp = true;
		return;
	}
	if (InFaction == Faction && InOutfit == Outfit && InVisor == Visor && InStyle == Style && Avatar.IsBuilt())
	{
		return;
	}
	Faction = InFaction;
	Outfit = InOutfit;
	Visor = InVisor;
	Style = InStyle;
	Avatar.Destroy();
	Avatar.Build(this, Turn, Faction, Outfit, Visor, Style);
	UE_LOG(LogTemp, Display, TEXT("EyeCharPreview: fazione %d, vestito %d"), Faction, Outfit);
}

void AEyeCharPreview::SetLineup(int32 InChosen)
{
	if (InChosen < 0 && bRankUp)
	{
		for (FEyeAvatar& A : Rank) { A.Destroy(); }
		bRankUp = false;
		Faction = -1;   // SetLook rifa' quello solo
	}
	Chosen = InChosen;
}

FVector AEyeCharPreview::GetHead(int32 K) const { return Spots.IsValidIndex(K) && Spots[K] ? Spots[K]->GetComponentLocation() + FVector(0.f, 0.f, Faction == 1 && K == 0 ? 264.f : 224.f) : GetFocus(); }

void AEyeCharPreview::SetPlain(bool bIn)
{
	if (bPlain == bIn) { return; }
	bPlain = bIn;
	// niente pedana ne' sfere: sta coi piedi per terra sul suo pianeta
	for (int32 k = 0; k < PlainOff.Num(); ++k) { if (PlainOff[k]) { PlainOff[k]->SetVisibility(!bPlain); } }
	StageFac = -1;   // tolta la scena, SetLook la rifa' se serve
	if (bPlain && StageRoot)
	{
		TArray<USceneComponent*> Kids;
		StageRoot->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) { if (K) { K->DestroyComponent(); } }
	}
}

void AEyeCharPreview::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	const float Pulse = FMath::Pow(FMath::Max(0.f,FMath::Sin(Age*2.7f)),6.f);
	RimLight->SetIntensity(19200.f+4200.f*Pulse);
	FillLight->SetIntensity(6500.f+900.f*Pulse);
	if (Turn)
	{
		static const bool bProfileShot=FParse::Param(FCommandLine::Get(),TEXT("EyeProfileShot"));
		Turn->SetRelativeRotation(FRotator(0.f,bProfileShot ? 82.f : 22.f*FMath::Sin(Age*0.35f)+Spin,0.f));
	}
	if (Avatar.IsBuilt())
	{
		// l'arma della classe in mano (0 rivoltella, 1 pompa, 2 mitra, 3 piccone, 4 precisione)
		static const int32 FactionGun[3] = { 2, 4, 1 };
		FEyeAvatarIn In;
		In.Gun = (Visor & 15) > 0 ? 0 : FactionGun[FMath::Clamp(Faction, 0, 2)];   // le classi hanno i loro tre posti
		In.Pitch = -6.f + FMath::Sin(Age * 0.7f) * 4.f;   // si guarda intorno, piano
		Avatar.Tick(Dt, In);
	}
	if (bRankUp)
	{
		for (int32 k = 0; k < 3 && k < Spots.Num(); ++k)
		{
			Ahead[k] = FMath::FInterpTo(Ahead[k], k == Chosen ? 1.f : 0.f, Dt, 6.f);
			Spots[k]->SetRelativeLocationAndRotation(FVector(-45.f + 105.f * Ahead[k], (1 - k) * 140.f, 0.f), FRotator(0.f, (k - 1) * -9.f + 7.f * FMath::Sin(Age * 0.5f + k * 2.f) * (0.4f + Ahead[k]), 0.f));
			FEyeAvatarIn In;
			In.Gun = 0;
			In.Pitch = -4.f + FMath::Sin(Age * 0.7f + k) * 3.f;
			Rank[k].Tick(Dt, In);
		}
	}
	for (UStaticMeshComponent* O : Orbs) { if (O && !bPlain && O->IsVisible() == bRankUp) { O->SetVisibility(!bRankUp); } }
	// i 4 poteri: sfere che gli girano intorno a altezze diverse, ognuna col suo ritmo
	for (int32 k = 0; k < Orbs.Num(); ++k)
	{
		if (!Orbs[k]) { continue; }
		const float A = Age * 0.56f + k * UE_HALF_PI;
		const float R = 84.f + 6.f * FMath::Sin(Age * 1.7f + k);
		Orbs[k]->SetRelativeLocation(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 35.f + k * 14.f + FMath::Sin(Age * 2.1f + k * 1.3f) * 8.f));
		Orbs[k]->SetRelativeScale3D(FVector((3.f + 0.8f * FMath::Sin(Age * 2.f + k)) / 100.f));
	}
}

// (Claude di Simo) LA SCENA DELLA FAZIONE dietro al personaggio (la telecamera sta a +X e guarda verso -X).
// Seguaci: un altare di carne con le vene e un occhio gigante. Fedeli: colonne di marmo bianco, fregi d'oro, un anello
// enorme. Fnord: archi d'ossa, una ragnatela tesa e i bozzoli che brillano.
void AEyeCharPreview::BuildStage(int32 Fac)
{
	if (bPlain || (StageFac == Fac && StageRoot)) { return; }
	StageFac = Fac;
	if (StageRoot)
	{
		TArray<USceneComponent*> Kids;
		StageRoot->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) { if (K) { K->DestroyComponent(); } }
	}
	else
	{
		StageRoot = NewObject<USceneComponent>(this);
		StageRoot->SetupAttachment(Base);
		StageRoot->RegisterComponent();
		AddInstanceComponent(StageRoot);
	}
	USceneComponent* S = StageRoot;
	const FLinearColor Signal = Fac==0 ? FLinearColor(1.f,0.023f,0.012f) :
		(Fac==1 ? FLinearColor(1.f,0.57f,0.18f) : FLinearColor(0.26f,1.f,0.09f));
	const FLinearColor Iron(0.018f,0.023f,0.035f);
	RimLight->SetLightColor(Signal);
	FillLight->SetLightColor(Fac==1 ? FLinearColor(0.3f,0.68f,1.f) : Signal);
	// Camera di contenimento: armatura radiale, denti intarsiati, spie sul basamento.
	for (int32 j=0;j<32;++j)
	{
		const float A = 2.f*PI*j/32.f;
		const FVector Radial(0.f,FMath::Cos(A),FMath::Sin(A));
		const FVector Hub(-205.f,0.f,150.f);
		const FRotator Align = FRotationMatrix::MakeFromZ(Radial).Rotator();
		const bool bMajor = j%4==0;
		const FVector At = Hub+Radial*161.f;
		Glow(S,TEXT("Cube"),At,FVector(25,30,bMajor?49:29),Iron,0.f)->SetRelativeRotation(Align);
		Glow(S,TEXT("Cube"),At+FVector(13,0,0),FVector(2,bMajor?3:1.5,bMajor?36:12),Signal,bMajor?1.8f:0.36f)->SetRelativeRotation(Align);
		const FVector FloorPos(86.f*FMath::Cos(A),86.f*FMath::Sin(A),0.2f);
		Glow(S,TEXT("Cube"),FloorPos,FVector(bMajor?11:5,1.8,0.6),Signal,0.8f)->SetRelativeRotation(FRotator(0,j*11.25f,0));
	}
	switch (Fac)
	{
	case 1:   // FEDELI
		for (const float Y : { -190.f, 190.f })
		{
			Glow(S, TEXT("Cylinder"), FVector(-200.f, Y, 150.f), FVector(48.f, 48.f, 300.f), FLinearColor(0.22f, 0.20f, 0.15f), 0.f);
			for (const float Z : { 40.f, 150.f, 260.f }) { Glow(S, TEXT("Cylinder"), FVector(-200.f, Y, Z), FVector(54.f, 54.f, 6.f), FLinearColor(1.f, 0.75f, 0.3f), 1.5f); }
			Glow(S, TEXT("Cone"), FVector(-200.f, Y, 330.f), FVector(50.f, 50.f, 60.f), FLinearColor(0.8f, 0.78f, 0.72f), 0.f);
		}
		for (int32 k = 0; k < 28; ++k)
		{
			const float A = k * 2.f * PI / 28.f;
			Glow(S, TEXT("Sphere"), FVector(-260.f, FMath::Cos(A) * 150.f, 150.f + FMath::Sin(A) * 150.f), FVector(16.f), FLinearColor(1.f, 0.72f, 0.25f), 2.5f);
		}
		Glow(S, TEXT("Cube"), FVector(-280.f, 0.f, 150.f), FVector(10.f, 2200.f, 1300.f), FLinearColor(0.035f, 0.048f, 0.083f), 0.f);
		break;
	case 2:   // FNORD
		for (const float Y : { -200.f, 200.f })
		{
			for (int32 k = 0; k < 5; ++k)
			{
				Glow(S, TEXT("Cylinder"), FVector(-210.f, Y * (1.f - k * 0.18f), 30.f + k * 62.f), FVector(16.f, 16.f, 80.f), FLinearColor(0.42f, 0.38f, 0.28f), 0.f);
			}
		}
		for (int32 k = 0; k < 8; ++k)   // la ragnatela: fili dal centro
		{
			const float A = k * PI / 4.f;
			UStaticMeshComponent* T = Glow(S, TEXT("Cylinder"), FVector(-250.f, FMath::Cos(A) * 110.f, 170.f + FMath::Sin(A) * 110.f), FVector(2.f, 2.f, 220.f), FLinearColor(0.7f, 0.8f, 0.65f), 0.4f);
			T->SetRelativeRotation(FRotator(0.f, 0.f, -FMath::RadiansToDegrees(A) + 90.f));
		}
		for (int32 r = 1; r <= 3; ++r)
		for (int32 k = 0; k < 16; ++k)
		{
			const float A = k * PI / 8.f;
			Glow(S, TEXT("Sphere"), FVector(-250.f, FMath::Cos(A) * r * 70.f, 170.f + FMath::Sin(A) * r * 70.f), FVector(4.f), FLinearColor(0.7f, 0.8f, 0.65f), 0.4f);
		}
		for (int32 k = 0; k < 6; ++k)
		{
			const FVector P(-170.f - (k % 2) * 40.f, (k - 2.5f) * 60.f, 20.f + (k % 3) * 8.f);
			Glow(S, TEXT("Sphere"), P, FVector(34.f, 30.f, 46.f), FLinearColor(0.6f, 0.65f, 0.55f), 0.f);
			Glow(S, TEXT("Sphere"), P + FVector(14.f, 0.f, 4.f), FVector(16.f, 16.f, 24.f), FLinearColor(0.3f, 1.f, 0.2f), 3.f);
		}
		Glow(S, TEXT("Cube"), FVector(-280.f, 0.f, 150.f), FVector(10.f, 2200.f, 1300.f), FLinearColor(0.02f, 0.06f, 0.02f), 0.f);
		break;
	default:  // SEGUACI
		Glow(S, TEXT("Cube"), FVector(-280.f, 0.f, 150.f), FVector(10.f, 2200.f, 1300.f), FLinearColor(0.024f, 0.005f, 0.009f), 0.f);
		for (int32 k=0;k<18;++k)
		{
			const float A=2.f*PI*k/18.f;
			const FVector Ray(0,FMath::Cos(A),FMath::Sin(A));
			const FVector Center(-256,0,190);
			const FRotator Axis=FRotationMatrix::MakeFromZ(Ray).Rotator();
			Glow(S,TEXT("Cylinder"),Center+Ray*139.f,FVector(13,13,170),Iron,0.f)->SetRelativeRotation(Axis);
			Glow(S,TEXT("Cylinder"),Center+Ray*139.f+FVector(6.5,0,0),FVector(1.7,1.7,119),Signal,0.45f)->SetRelativeRotation(Axis);
		}
		Glow(S, TEXT("Sphere"), FVector(-262.f, 0.f, 190.f), FVector(30.f, 230.f, 140.f), FLinearColor(0.2f, 0.02f, 0.02f), 0.f);   // la palpebra
		Glow(S, TEXT("Sphere"), FVector(-250.f, 0.f, 190.f), FVector(30.f, 190.f, 110.f), FLinearColor(0.17f, 0.026f, 0.024f), 0.12f);  // il bianco
		Glow(S, TEXT("Sphere"), FVector(-238.f, 0.f, 190.f), FVector(30.f, 90.f, 90.f), FLinearColor(1.f, 0.025f, 0.006f), 1.6f);     // l'iride
		Glow(S, TEXT("Sphere"), FVector(-228.f, 0.f, 190.f), FVector(24.f, 34.f, 60.f), FLinearColor(0.f, 0.f, 0.f), 0.f);         // la pupilla
		for (const float Y : { -190.f, 190.f })
		{
			Glow(S, TEXT("Cube"), FVector(-200.f, Y, 130.f), FVector(40.f, 40.f, 260.f), FLinearColor(0.25f, 0.04f, 0.03f), 0.f);
			Glow(S, TEXT("Cone"), FVector(-200.f, Y, 290.f), FVector(40.f, 40.f, 60.f), FLinearColor(0.05f, 0.04f, 0.04f), 0.f);
		}
		break;
	}
}
