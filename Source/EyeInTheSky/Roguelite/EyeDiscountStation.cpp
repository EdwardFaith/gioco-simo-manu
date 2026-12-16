#include "Roguelite/EyeDiscountStation.h"
#include "Roguelite/EyeRunComponent.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"

namespace
{
	const TCHAR* GClerkLines[] =
	{
		TEXT("Benvenuto al Discount Spaziale. Il tempo e' denaro. Il tuo e' quasi finito."),
		TEXT("Edward-Industries: perche' Dio non fa sconti."),
		TEXT("Mi pagano in buoni pasto di un pianeta esploso. Cosa ti serve?"),
		TEXT("Centomila anni di cicli e ancora niente tessera fedelta'? Patetico."),
		TEXT("Il reparto resi e' stato abbattuto dalla flotta di Dio. Niente rimborsi."),
		TEXT("Le siringhe sono garantite. La garanzia decade in caso di morte."),
		TEXT("Offerta del ciclo: compri un potere, l'anima te la scaliamo dallo stipendio."),
		TEXT("Non guardare le sagome che ballano nel parcheggio. Sono ex clienti insoddisfatti."),
		TEXT("Il jingle aziendale lo sento anche quando dormo. Io non dormo."),
		TEXT("Si', i neon tremano. No, non e' un problema. Si', e' un problema."),
	};
}

AEyeDiscountStation::AEyeDiscountStation()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("EyeFreezable"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// Corpo centrale: un cilindro tozzo con cupola e moli d'attracco.
	HullParts.Add(AddPart(TEXT("Hub"), Root, TEXT("Cylinder"), FVector(0, 0, 0), FRotator::ZeroRotator, FVector(30.f, 30.f, 16.f)));
	HullParts.Add(AddPart(TEXT("Dome"), Root, TEXT("Sphere"), FVector(0, 0, 800), FRotator::ZeroRotator, FVector(26.f, 26.f, 12.f)));
	HullParts.Add(AddPart(TEXT("Base"), Root, TEXT("Cone"), FVector(0, 0, -1300), FRotator(180.f, 0, 0), FVector(24.f, 24.f, 10.f)));
	HullParts.Add(AddPart(TEXT("DockArm"), Root, TEXT("Cube"), FVector(2600, 0, -200), FRotator::ZeroRotator, FVector(26.f, 5.f, 3.f)));
	HullParts.Add(AddPart(TEXT("DockPad"), Root, TEXT("Cylinder"), FVector(4000, 0, -300), FRotator::ZeroRotator, FVector(14.f, 14.f, 1.f)));
	HullParts.Add(AddPart(TEXT("Antenna"), Root, TEXT("Cylinder"), FVector(0, 0, 2400), FRotator::ZeroRotator, FVector(0.6f, 0.6f, 20.f)));

	// Anello rotante di container (24 moduli).
	RingPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RingPivot"));
	RingPivot->SetupAttachment(Root);
	const int32 Segments = 24;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float Angle = 360.f * i / Segments;
		const FVector Pos = FRotator(0, Angle, 0).RotateVector(FVector(5200, 0, 0));
		HullParts.Add(AddPart(*FString::Printf(TEXT("Ring_%d"), i), RingPivot, TEXT("Cube"), Pos, FRotator(0, Angle, 0), FVector(6.f, 13.f, 6.f)));
		if (i % 3 == 0)
		{
			NeonParts.Add(AddPart(*FString::Printf(TEXT("RingNeon_%d"), i), RingPivot, TEXT("Cube"), Pos + FVector(0, 0, 330), FRotator(0, Angle, 0), FVector(6.2f, 13.2f, 0.25f)));
		}
	}
	// Raggi dell'anello
	for (int32 i = 0; i < 4; ++i)
	{
		HullParts.Add(AddPart(*FString::Printf(TEXT("Spoke_%d"), i), RingPivot, TEXT("Cube"), FVector::ZeroVector, FRotator(0, 45.f + 90.f * i, 0), FVector(104.f, 1.5f, 1.5f)));
	}

	// Bordi neon del corpo centrale.
	NeonParts.Add(AddPart(TEXT("HubNeonTop"), Root, TEXT("Cylinder"), FVector(0, 0, 790), FRotator::ZeroRotator, FVector(30.4f, 30.4f, 0.3f)));
	NeonParts.Add(AddPart(TEXT("HubNeonBottom"), Root, TEXT("Cylinder"), FVector(0, 0, -790), FRotator::ZeroRotator, FVector(30.4f, 30.4f, 0.3f)));
	NeonParts.Add(AddPart(TEXT("PadNeon"), Root, TEXT("Cylinder"), FVector(4000, 0, -240), FRotator::ZeroRotator, FVector(14.4f, 14.4f, 0.2f)));

	// Logo: l'Occhio nel Cielo che gira sopra la cupola.
	LogoPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LogoPivot"));
	LogoPivot->SetupAttachment(Root);
	LogoPivot->SetRelativeLocation(FVector(0, 0, 4800));
	EyeWhite = AddPart(TEXT("EyeWhite"), LogoPivot, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(6.f, 14.f, 8.f));
	EyeIris = AddPart(TEXT("EyeIris"), LogoPivot, TEXT("Sphere"), FVector(220, 0, 0), FRotator::ZeroRotator, FVector(2.f, 6.f, 6.f));
	EyePupil = AddPart(TEXT("EyePupil"), LogoPivot, TEXT("Sphere"), FVector(330, 0, 0), FRotator::ZeroRotator, FVector(1.f, 2.6f, 2.6f));

	// Insegne (leggibili da +X, cioe' dal lato del molo).
	AddSign(TEXT("SignMain"), TEXT("DISCOUNT SPAZIALE"), FVector(3200, 0, 1700), 900.f, FColor(255, 30, 200));
	AddSign(TEXT("SignSub"), TEXT("EDWARD-INDUSTRIES  -  TUTTO -70%*"), FVector(3200, 0, 1050), 380.f, FColor(40, 230, 255));
	AddSign(TEXT("SignFoot"), TEXT("*su articoli selezionati. Articoli selezionati: nessuno."), FVector(3200, 0, 700), 160.f, FColor(255, 230, 120));
	AddSign(TEXT("SignDock"), TEXT("ATTRACCO  [F]"), FVector(4000, 0, 200), 300.f, FColor(130, 255, 40));

	// Luci che tremolano.
	const FLinearColor LightColors[3] = { {1.f, 0.1f, 0.8f}, {0.1f, 0.9f, 1.f}, {1.f, 0.8f, 0.3f} };
	for (int32 i = 0; i < 3; ++i)
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Light_%d"), i));
		L->SetupAttachment(Root);
		L->SetRelativeLocation(FRotator(0, 120.f * i, 0).RotateVector(FVector(4500, 0, 600)));
		L->SetIntensityUnits(ELightUnits::Unitless);
		L->SetIntensity(400000.f);
		L->SetAttenuationRadius(12000.f);
		L->SetLightColor(LightColors[i]);
		L->SetCastShadows(false);
		Lights.Add(L);
	}
}

UStaticMeshComponent* AEyeDiscountStation::AddPart(const TCHAR* Name, USceneComponent* Parent, const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(Loc, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionProfileName(TEXT("BlockAll"));
	return C;
}

UTextRenderComponent* AEyeDiscountStation::AddSign(const TCHAR* Name, const FString& Text, const FVector& Loc, float Size, const FColor& Color)
{
	UTextRenderComponent* T = CreateDefaultSubobject<UTextRenderComponent>(Name);
	T->SetupAttachment(Root);
	T->SetRelativeLocation(Loc);
	T->SetText(FText::FromString(Text));
	T->SetWorldSize(Size);
	T->SetHorizontalAlignment(EHTA_Center);
	T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetTextRenderColor(Color);
	Signs.Add(T);
	SignColors.Add(Color);
	return T;
}

void AEyeDiscountStation::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* P : HullParts)
	{
		EyeAssets::ApplySurface(P, FLinearColor(0.08f, 0.07f, 0.09f), 0.6f, 0.6f);
	}
	const FLinearColor NeonColors[3] = { {1.f, 0.08f, 0.75f}, {0.05f, 0.85f, 1.f}, {0.5f, 1.f, 0.1f} };
	for (int32 i = 0; i < NeonParts.Num(); ++i)
	{
		EyeAssets::ApplyNeon(NeonParts[i], NeonColors[i % 3], 12.f);
	}
	EyeAssets::ApplyNeon(EyeWhite, FLinearColor(1.f, 1.f, 1.f), 3.f);
	EyeAssets::ApplyNeon(EyeIris, FLinearColor(0.05f, 0.8f, 1.f), 10.f);
	EyeAssets::ApplySurface(EyePupil, FLinearColor(0.f, 0.f, 0.f), 0.2f);

	RollDeal();
}

void AEyeDiscountStation::RollDeal()
{
	DealItem = FMath::RandRange(0, UEyeRunComponent::GetCatalog().Num() - 1);
	DealPercent = FMath::RandRange(2, 7) * 10;
	ClerkLine = GClerkLines[FMath::RandRange(0, UE_ARRAY_COUNT(GClerkLines) - 1)];
}

void AEyeDiscountStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	RingPivot->AddLocalRotation(FRotator(0.f, 6.f * DeltaSeconds, 0.f));
	LogoPivot->AddLocalRotation(FRotator(0.f, 25.f * DeltaSeconds, 0.f));

	// Neon difettosi: ogni tanto un'insegna o una luce si spegne per un attimo.
	FlickerTimer -= DeltaSeconds;
	if (FlickerTimer <= 0.f)
	{
		FlickerTimer = FMath::FRandRange(0.05f, 0.6f);
		for (int32 i = 0; i < Signs.Num(); ++i)
		{
			const bool bOff = FMath::FRand() < 0.12f;
			Signs[i]->SetTextRenderColor(bOff ? FColor(20, 20, 20) : SignColors[i]);
		}
		for (UPointLightComponent* L : Lights)
		{
			L->SetIntensity(FMath::FRand() < 0.15f ? 20000.f : 400000.f);
		}
	}
}

AEyeDiscountStation* AEyeDiscountStation::FindDockable(const UWorld* World, const FVector& Location)
{
	if (World)
	{
		for (TActorIterator<AEyeDiscountStation> It(World); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Location) < FMath::Square(It->DockRange + 5200.f))
			{
				return *It;
			}
		}
	}
	return nullptr;
}
