#include "Terra/EyeVehicle.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeConvoy.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyePad.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Core/EyeCarve.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCitizens.h"
#include "Net/EyeNet.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeConquest.h"
#include "Net/EyeNet.h"
#include "Net/UnrealNetwork.h"

#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

using namespace EyeTerra;

AEyeVehicle::AEyeVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = true;
	SetReplicateMovement(false);
	SetNetUpdateFrequency(20.f);
	SetNetCullDistanceSquared(50000.f * 50000.f);
}

bool AEyeVehicle::IsNetRelevantFor(const AActor* RealViewer, const AActor* ViewTarget, const FVector& SrcLocation) const
{
	return IsWithinNetRelevancyDistance(SrcLocation);
}

AEyeVehicle* AEyeVehicle::Spawn(UWorld* World, EEyeVehicleKind InKind, const FVector& Ground, float InYaw)
{
	if (!World) { return nullptr; }
	// in rete i veicoli li mette chi ospita (e arrivano a tutti)
	if (World->GetNetMode() == NM_Client) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeVehicle* V = World->SpawnActor<AEyeVehicle>(AEyeVehicle::StaticClass(), Ground, FRotator(0.f, InYaw, 0.f), SP);
	if (!V) { return nullptr; }
	V->Kind = InKind;
	if (const AEyeSurvivor* Me = EyeNet::LocalSurvivor(World)) { V->MechFaction = (uint8)FMath::Clamp((int32)Me->GetFaction(), 0, 2); }   // il modello di casa (arriva a tutti con la rete)
	V->Pos = Ground;
	V->Yaw = InYaw;
	V->Build();
	EyeBlocks::BlockifyActor(V, V->BlockRes(), true);   // TUTTO A BLOCCHI: la carrozzeria diventa cubetti da 7 cm (il gundam da 16)
	V->bBuilt = true;
	V->Net.Pos = Ground;
	V->Net.Yaw = InYaw;
	return V;
}

AEyeVehicle* AEyeVehicle::SpawnMech(UWorld* World, int32 Faction, const FVector& Ground, float InYaw)
{
	if (!World || World->GetNetMode() == NM_Client) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SP.bDeferConstruction = false;
	AEyeVehicle* V = World->SpawnActor<AEyeVehicle>(AEyeVehicle::StaticClass(), Ground, FRotator(0.f, InYaw, 0.f), SP);
	if (!V) { return nullptr; }
	V->Kind = EEyeVehicleKind::Mech;
	V->MechFaction = (uint8)FMath::Clamp(Faction, 0, 2);
	V->Pos = Ground;
	V->Yaw = InYaw;
	V->Build();
	EyeBlocks::BlockifyActor(V, V->BlockRes(), true);
	V->bBuilt = true;
	V->Net.Pos = Ground;
	V->Net.Yaw = InYaw;
	return V;
}

const TCHAR* AEyeVehicle::GetKindName() const
{
	if (IsLand()) { return LandName(); }
	if (bBig) { return BigName(); }
	switch (Kind)
	{
	case EEyeVehicleKind::Jeep: return TEXT("JEEP");
	case EEyeVehicleKind::Sedan: return TEXT("AUTO");
	case EEyeVehicleKind::Gunship: return MechFaction == 1 ? TEXT("IL TRONO ALATO") : (MechFaction == 2 ? TEXT("LA LIBELLULA") : TEXT("IL TRITACARNE"));
	case EEyeVehicleKind::Boat: return MechFaction == 3 ? TEXT("SQUALO DEI PIRATI") : MechFaction == 1 ? TEXT("LA MANO") : (MechFaction == 2 ? TEXT("IL PATTINATORE") : TEXT("LO SQUALO SEGA"));
	case EEyeVehicleKind::Sub: return MechFaction == 1 ? TEXT("LA MANTA DI VETRATE") : (MechFaction == 2 ? TEXT("L'ABISSALE") : TEXT("IL PALOMBARO"));
	case EEyeVehicleKind::Mech: return MechFaction == 1 ? TEXT("GUNDAM ARCANGELO") : (MechFaction == 2 ? TEXT("GUNDAM SPETTRO") : TEXT("GUNDAM CICLOPE"));
	default: return TEXT("CARRO ARMATO");
	}
}

UStaticMeshComponent* AEyeVehicle::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetGenerateOverlapEvents(false);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->RegisterComponent();
	return M;
}

void AEyeVehicle::AddWheel(const FVector& At, float Radius, float Width, bool bFront, const FLinearColor& Tire)
{
	FWheel W;
	W.Radius = Radius;
	W.bFront = bFront;
	W.Pivot = NewObject<USceneComponent>(this);
	W.Pivot->SetupAttachment(Body);
	W.Pivot->SetRelativeLocation(At);
	W.Pivot->RegisterComponent();
	W.Spin = NewObject<USceneComponent>(this);
	W.Spin->SetupAttachment(W.Pivot);
	W.Spin->RegisterComponent();
	// la gomma (l'asse del cilindro di traverso), il cerchione, i bulloni: si vede girare
	Box(W.Spin, FVector::ZeroVector, FVector(Radius * 2.f, Radius * 2.f, Width), Tire, 0.92f, 0.f, 0.f, FRotator(0.f, 0.f, 90.f), TEXT("Cylinder"));
	const float Side = At.Y > 0.f ? 1.f : -1.f;
	Box(W.Spin, FVector(0.f, Side * (Width * 0.5f + 0.5f), 0.f), FVector(Radius * 1.1f, Radius * 1.1f, 2.f), FLinearColor(0.32f, 0.31f, 0.28f), 0.4f, 0.8f, 0.f, FRotator(0.f, 0.f, 90.f), TEXT("Cylinder"));
	for (int32 i = 0; i < 4; ++i)
	{
		const float A = i * HALF_PI;
		Box(W.Spin, FVector(FMath::Cos(A) * Radius * 0.35f, Side * (Width * 0.5f + 1.5f), FMath::Sin(A) * Radius * 0.35f), FVector(4, 3, 4), FLinearColor(0.15f, 0.15f, 0.15f), 0.4f, 0.9f);
	}
	Wheels.Add(W);
}

void AEyeVehicle::Build()
{
	Body = NewObject<USceneComponent>(this);
	Body->SetupAttachment(RootComponent);
	Body->RegisterComponent();
	const FLinearColor Iron(0.1f, 0.1f, 0.11f), Tire(0.035f, 0.033f, 0.03f), Dark(0.05f, 0.05f, 0.055f);
	auto Light = [this](const FVector& At, float Yaw)
	{
		USpotLightComponent* L = NewObject<USpotLightComponent>(this);
		L->SetupAttachment(Body);
		L->SetRelativeLocationAndRotation(At, FRotator(-6.f, Yaw, 0.f));
		L->SetIntensity(0.f);
		L->SetAttenuationRadius(4500.f);
		L->SetInnerConeAngle(14.f);
		L->SetOuterConeAngle(32.f);
		L->SetLightColor(FLinearColor(1.f, 0.9f, 0.72f));
		L->SetCastShadows(false);
		L->RegisterComponent();
		Headlights.Add(L);
	};
	if (bBig) { BuildBig(); SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f)); SetActorTickInterval(IsNaval() ? 0.f : 0.2f); return; }
	if (IsNaval()) { BuildNaval(); return; }
	switch (Kind)
	{
	case EEyeVehicleKind::Jeep:
	{
		HalfLen = 200.f; HalfWid = 90.f; MaxSpeed = 2600.f; Accel = 1000.f; StepUp = 62.f; WheelBase = 250.f; MaxHealth = Health = 600.f;
		Seat = FVector(-15.f, -40.f, 152.f);
		DoorLocal = FVector(-15.f, -95.f, 90.f);
		const FLinearColor Olive(0.14f, 0.16f, 0.08f), Olive2(0.11f, 0.13f, 0.06f);
		Box(Body, FVector(0, 0, 52), FVector(390, 150, 22), Iron, 0.6f, 0.7f);                // il telaio
		Box(Body, FVector(-40, 0, 78), FVector(300, 168, 36), Olive, 0.7f, 0.15f);            // la vasca
		Box(Body, FVector(140, 0, 86), FVector(110, 150, 34), Olive2, 0.65f, 0.15f);          // il cofano
		Box(Body, FVector(140, 0, 104), FVector(104, 140, 3), Olive, 0.6f, 0.2f);
		Box(Body, FVector(197, 0, 80), FVector(8, 140, 50), Dark, 0.6f, 0.5f);                // la griglia
		for (int32 g = -3; g <= 3; ++g) { Box(Body, FVector(202, g * 17.f, 80), FVector(2, 5, 40), Iron, 0.4f, 0.8f); }
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(Body, FVector(140, s * 82.f, 84), FVector(115, 26, 10), Olive2, 0.7f, 0.15f, 0.f, FRotator(0.f, 0.f, s * 8.f));   // i parafanghi
			Box(Body, FVector(-125, s * 82.f, 98), FVector(90, 26, 8), Olive2, 0.7f, 0.15f);
			UStaticMeshComponent* Lamp = Box(Body, FVector(199, s * 55.f, 98), FVector(18, 18, 6), FLinearColor(1.f, 0.92f, 0.75f), 0.2f, 0.f, 0.5f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));
			Lamps.Add(Lamp);
			Lamp->ComponentTags.Add(TEXT("EyeNoBlock"));   // i fari restano scatole (si accendono)
			Light(FVector(205, s * 55.f, 98), 0.f);
			Box(Body, FVector(-196, s * 62.f, 88), FVector(4, 14, 8), FLinearColor(0.8f, 0.05f, 0.03f), 0.3f, 0.f, 3.f);   // i fanali dietro
			// il parabrezza: solo il telaio (il vetro e' rotto), i montanti
			Box(Body, FVector(80, s * 78.f, 130), FVector(5, 5, 56), Iron, 0.5f, 0.8f, 0.f, FRotator(-12.f, 0.f, 0.f));
			// il roll-bar
			Box(Body, FVector(-75, s * 78.f, 128), FVector(6, 6, 64), Iron, 0.5f, 0.8f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			// i sedili
			Box(Body, FVector(-15, s * 40.f, 92), FVector(52, 50, 14), FLinearColor(0.12f, 0.08f, 0.05f), 0.85f);
			Box(Body, FVector(-42, s * 40.f, 120), FVector(10, 48, 52), FLinearColor(0.12f, 0.08f, 0.05f), 0.85f, 0.f, 0.f, FRotator(-10.f, 0.f, 0.f));
		}
		Box(Body, FVector(86, 0, 157), FVector(5, 165, 5), Iron, 0.5f, 0.8f);
		Box(Body, FVector(-75, 0, 160), FVector(6, 162, 6), Iron, 0.5f, 0.8f, 0.f, FRotator(0.f, 0.f, 90.f), TEXT("Cylinder"));
		Box(Body, FVector(62, 0, 110), FVector(24, 160, 22), Olive2 * 0.8f, 0.7f, 0.2f);      // il cruscotto
		Box(Body, FVector(54, -40, 116), FVector(3, 26, 12), FLinearColor(0.02f, 0.02f, 0.02f), 0.3f);   // il quadrante
		Box(Body, FVector(53, -40, 116), FVector(1, 4, 4), FLinearColor(1.f, 0.6f, 0.15f), 0.3f, 0.f, 6.f);
		// il volante: piantone e corona, inclinati verso di te
		SteerWheel = NewObject<USceneComponent>(this);
		SteerWheel->SetupAttachment(Body);
		SteerWheel->SetRelativeLocationAndRotation(FVector(40, -40, 116), FRotator(-55.f, 0.f, 0.f));
		SteerWheel->RegisterComponent();
		Box(Body, FVector(52, -40, 110), FVector(4, 4, 26), Iron, 0.5f, 0.8f, 0.f, FRotator(-55.f, 0.f, 0.f), TEXT("Cylinder"));
		// la corona (un anello: bordo scuro, centro vuoto color sabbia) e le razze
		Box(SteerWheel, FVector::ZeroVector, FVector(34, 34, 3), Dark, 0.5f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(SteerWheel, FVector(0, 0, 0.6f), FVector(27, 27, 3), FLinearColor(0.14f, 0.16f, 0.08f), 0.7f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(SteerWheel, FVector(0, 0, 2), FVector(30, 3, 2), Dark, 0.5f);
		Box(SteerWheel, FVector(0, 0, 2), FVector(8, 8, 3), Iron, 0.4f, 0.7f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		// la ruota di scorta e la tanica dietro
		Box(Body, FVector(-205, 0, 92), FVector(70, 70, 22), Tire, 0.92f, 0.f, 0.f, FRotator(90.f, 0.f, 0.f), TEXT("Cylinder"));
		Box(Body, FVector(-196, 55, 85), FVector(12, 26, 36), FLinearColor(0.25f, 0.3f, 0.12f), 0.6f, 0.3f);
		AddWheel(FVector(125, -84, 38), 38.f, 26.f, true, Tire);
		AddWheel(FVector(125, 84, 38), 38.f, 26.f, true, Tire);
		AddWheel(FVector(-125, -84, 38), 38.f, 26.f, false, Tire);
		AddWheel(FVector(-125, 84, 38), 38.f, 26.f, false, Tire);
		break;
	}
	case EEyeVehicleKind::Sedan:
	{
		HalfLen = 220.f; HalfWid = 92.f; MaxSpeed = 2300.f; Accel = 850.f; StepUp = 52.f; WheelBase = 270.f; MaxHealth = Health = 450.f;
		Seat = FVector(-25.f, -40.f, 140.f);
		DoorLocal = FVector(-20.f, -100.f, 90.f);
		FRandomStream Rs((int32)(GetActorLocation().X + GetActorLocation().Y));
		static const FLinearColor Paints[] = { FLinearColor(0.32f, 0.06f, 0.04f), FLinearColor(0.12f, 0.2f, 0.28f), FLinearColor(0.42f, 0.38f, 0.3f), FLinearColor(0.08f, 0.14f, 0.1f) };
		const FLinearColor Paint = Paints[Rs.RandRange(0, 3)];
		const FLinearColor Rust(0.25f, 0.1f, 0.04f);
		Box(Body, FVector(0, 0, 62), FVector(440, 178, 52), Paint, 0.55f, 0.35f);              // la fiancata
		Box(Body, FVector(0, 0, 36), FVector(430, 170, 8), Rust, 0.9f, 0.3f);
		Box(Body, FVector(150, 0, 92), FVector(140, 174, 10), Paint * 1.08f, 0.5f, 0.35f, 0.f, FRotator(-3.f, 0.f, 0.f));   // il cofano
		Box(Body, FVector(-178, 0, 92), FVector(84, 174, 10), Paint * 1.08f, 0.5f, 0.35f);      // il baule
		Box(Body, FVector(-25, 0, 156), FVector(200, 158, 8), Paint * 0.95f, 0.5f, 0.35f);      // il tetto
		Box(Body, FVector(-10, 30, 160.5f), FVector(80, 60, 1), Rust, 0.9f, 0.3f);             // ruggine sul tetto
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(Body, FVector(92, s * 76.f, 125), FVector(6, 6, 72), Paint * 0.9f, 0.5f, 0.35f, 0.f, FRotator(-38.f, 0.f, 0.f));   // montante A
			Box(Body, FVector(-35, s * 80.f, 124), FVector(10, 6, 64), Paint * 0.9f, 0.5f, 0.35f);                                 // montante B
			Box(Body, FVector(-118, s * 76.f, 124), FVector(6, 6, 70), Paint * 0.9f, 0.5f, 0.35f, 0.f, FRotator(35.f, 0.f, 0.f));  // montante C
			UStaticMeshComponent* Lamp = Box(Body, FVector(221, s * 60.f, 78), FVector(4, 34, 14), FLinearColor(1.f, 0.92f, 0.75f), 0.2f, 0.f, 0.5f);
			Lamps.Add(Lamp);
			Lamp->ComponentTags.Add(TEXT("EyeNoBlock"));   // i fari restano scatole (si accendono)
			Light(FVector(226, s * 60.f, 78), 0.f);
			Box(Body, FVector(-221, s * 62.f, 80), FVector(4, 30, 12), FLinearColor(0.8f, 0.05f, 0.03f), 0.3f, 0.f, 3.f);
			Box(Body, FVector(-20, s * 40.f, 82), FVector(56, 52, 16), FLinearColor(0.2f, 0.16f, 0.12f), 0.85f);            // sedili
			Box(Body, FVector(-50, s * 40.f, 110), FVector(12, 50, 56), FLinearColor(0.2f, 0.16f, 0.12f), 0.85f, 0.f, 0.f, FRotator(-12.f, 0.f, 0.f));
			Box(Body, FVector(80, s * 92.f, 100), FVector(14, 4, 8), Dark, 0.4f, 0.6f);       // gli specchietti
		}
		Box(Body, FVector(-110, 0, 92), FVector(50, 150, 20), FLinearColor(0.2f, 0.16f, 0.12f), 0.85f);     // il divano dietro
		Box(Body, FVector(222, 0, 60), FVector(6, 176, 14), FLinearColor(0.5f, 0.5f, 0.48f), 0.3f, 0.9f);  // i paraurti
		Box(Body, FVector(-222, 0, 60), FVector(6, 176, 14), FLinearColor(0.5f, 0.5f, 0.48f), 0.3f, 0.9f);
		Box(Body, FVector(70, 0, 102), FVector(30, 170, 18), FLinearColor(0.08f, 0.07f, 0.06f), 0.6f);     // il cruscotto
		Box(Body, FVector(57, -40, 108), FVector(2, 30, 10), FLinearColor(0.02f, 0.02f, 0.02f), 0.3f);
		Box(Body, FVector(56, -46, 108), FVector(1, 3, 3), FLinearColor(0.3f, 0.9f, 0.6f), 0.3f, 0.f, 6.f);
		SteerWheel = NewObject<USceneComponent>(this);
		SteerWheel->SetupAttachment(Body);
		SteerWheel->SetRelativeLocationAndRotation(FVector(30, -40, 112), FRotator(-62.f, 0.f, 0.f));
		SteerWheel->RegisterComponent();
		Box(SteerWheel, FVector::ZeroVector, FVector(38, 38, 3), Dark, 0.4f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(SteerWheel, FVector(0, 0, 1), FVector(28, 28, 3), Paint * 0.6f, 0.6f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(SteerWheel, FVector(0, 0, 2), FVector(34, 4, 2), Dark, 0.5f);
		AddWheel(FVector(140, -86, 34), 34.f, 24.f, true, Tire);
		AddWheel(FVector(140, 86, 34), 34.f, 24.f, true, Tire);
		AddWheel(FVector(-140, -86, 34), 34.f, 24.f, false, Tire);
		AddWheel(FVector(-140, 86, 34), 34.f, 24.f, false, Tire);
		break;
	}
	case EEyeVehicleKind::Tank:
	{
		HalfLen = 340.f; HalfWid = 165.f; MaxSpeed = 950.f; Accel = 500.f; StepUp = 110.f; WheelBase = 400.f; MaxHealth = Health = 1600.f;   // (Claude di Simo) meno forte (era 4000)
		Seat = FVector(-40.f, 0.f, 150.f);   // (sulla torretta: il capocarro fuori dal portello)
		DoorLocal = FVector(0.f, -175.f, 120.f);
		const FLinearColor Green(0.12f, 0.14f, 0.08f), Green2(0.095f, 0.11f, 0.06f), Mud(0.12f, 0.09f, 0.06f);
		Box(Body, FVector(-20, 0, 92), FVector(600, 250, 80), Green, 0.75f, 0.3f);                       // lo scafo
		Box(Body, FVector(300, 0, 96), FVector(90, 250, 52), Green2, 0.75f, 0.3f, 0.f, FRotator(-28.f, 0.f, 0.f));   // la piastra davanti, inclinata
		Box(Body, FVector(-270, 0, 115), FVector(110, 230, 14), Green2, 0.7f, 0.3f);                   // la grata del motore
		for (int32 g = -4; g <= 4; ++g) { Box(Body, FVector(-270, g * 24.f, 123), FVector(100, 4, 3), Iron, 0.5f, 0.7f); }
		for (int32 s = -1; s <= 1; s += 2)
		{
			// i cingoli: la cinghia, i parafanghi, le ruote portanti
			Box(Body, FVector(0, s * 150.f, 46), FVector(680, 64, 76), Tire, 0.95f, 0.2f);
			for (int32 t = -16; t <= 16; ++t) { Box(Body, FVector(t * 21.f, s * 150.f, 85), FVector(9, 66, 3), FLinearColor(0.07f, 0.065f, 0.06f), 0.9f, 0.4f); }
			Box(Body, FVector(0, s * 150.f, 92), FVector(690, 72, 6), Green2, 0.75f, 0.3f);
			Box(Body, FVector(-60, s * 148.f, 104), FVector(120, 40, 22), Mud * 1.4f, 0.9f);         // casse e attrezzi sul parafango
			UStaticMeshComponent* Lamp = Box(Body, FVector(330, s * 105.f, 118), FVector(14, 14, 8), FLinearColor(1.f, 0.92f, 0.75f), 0.2f, 0.f, 0.5f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));
			Lamps.Add(Lamp);
			Lamp->ComponentTags.Add(TEXT("EyeNoBlock"));   // i fari restano scatole (si accendono)
			Light(FVector(338, s * 105.f, 118), 0.f);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			AddWheel(FVector(-250.f + i * 100.f, -186.f, 38.f), 32.f, 10.f, false, FLinearColor(0.09f, 0.1f, 0.07f));
			AddWheel(FVector(-250.f + i * 100.f, 186.f, 38.f), 32.f, 10.f, false, FLinearColor(0.09f, 0.1f, 0.07f));
		}
		// la torretta: gira da sola, segue dove guardi
		Turret = NewObject<USceneComponent>(this);
		Turret->SetupAttachment(Body);
		Turret->SetRelativeLocation(FVector(10, 0, 132));
		Turret->RegisterComponent();
		Box(Turret, FVector(-10, 0, 0), FVector(200, 200, 26), Green, 0.75f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(Turret, FVector(-10, 0, 38), FVector(240, 200, 58), Green, 0.75f, 0.3f);
		Box(Turret, FVector(118, 0, 36), FVector(40, 200, 50), Green2, 0.75f, 0.3f, 0.f, FRotator(-30.f, 0.f, 0.f));
		Box(Turret, FVector(-150, 0, 44), FVector(60, 190, 46), Green2, 0.75f, 0.3f);           // il cesto dietro
		Box(Turret, FVector(-40, 0, 72), FVector(56, 56, 12), Iron, 0.5f, 0.6f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // la cupola
		Box(Turret, FVector(-40, 34, 84), FVector(46, 46, 5), Green2, 0.6f, 0.4f, 0.f, FRotator(0.f, 0.f, -70.f), TEXT("Cylinder"));   // il portello aperto
		Box(Turret, FVector(40, 62, 78), FVector(4, 4, 90), Iron, 0.5f, 0.8f, 0.f, FRotator(0.f, 0.f, 0.f), TEXT("Cylinder"));   // l'antenna
		// il mantelletto e la canna (si alza con lo sguardo)
		USceneComponent* Gun = NewObject<USceneComponent>(this);
		Gun->SetupAttachment(Turret);
		Gun->SetRelativeLocation(FVector(128, 0, 38));
		Gun->RegisterComponent();
		Gun->ComponentTags.Add(TEXT("Gun"));
		Box(Gun, FVector(10, 0, 0), FVector(40, 70, 46), Green2, 0.7f, 0.35f);
		Box(Gun, FVector(220, 0, 0), FVector(18, 18, 400), Iron, 0.45f, 0.8f, 0.f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));
		Box(Gun, FVector(150, 0, 0), FVector(26, 26, 60), Iron, 0.5f, 0.75f, 0.f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));   // l'evacuatore
		Box(Gun, FVector(415, 0, 0), FVector(26, 26, 22), Iron * 0.8f, 0.5f, 0.8f, 0.f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));   // il freno di bocca
		break;
	}
	case EEyeVehicleKind::Mech:
		BuildMech();
		break;
	case EEyeVehicleKind::Gunship:
		BuildGunship();
		break;
	}
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	SetActorTickInterval(0.2f);
}

FVector AEyeVehicle::GetDoor() const
{
	return GetActorTransform().TransformPosition(DoorLocal);
}

bool AEyeVehicle::IsAimedBy(const FVector& Eye, const FVector& Dir, float MaxDist) const
{
	if (FVector::DistSquared(Eye, GetActorLocation()) > FMath::Square(MaxDist + HalfLen)) { return false; }
	const FTransform T = GetActorTransform();
	const FVector A = T.InverseTransformPosition(Eye);
	const FVector B = T.InverseTransformPosition(Eye + Dir * MaxDist);
	const FBox Hull(FVector(-HalfLen - 15.f, -HalfWid - 15.f, BodyLow()), FVector(HalfLen + 15.f, HalfWid + 15.f, BodyTop() + 20.f));
	return FMath::LineBoxIntersection(Hull, A, B, B - A);
}

float AEyeVehicle::GroundAt(const FVector& XY, float FromZ, bool& bHit) const
{
	bHit = false;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return Pos.Z; }
	FIntVector V;
	FVector HP, HN;
	float HD = 0.f;
	if (W->Raycast(FVector(XY.X, XY.Y, FromZ), FVector(0, 0, -1), 900.f, V, HP, HN, HD))
	{
		bHit = true;
		return HP.Z;
	}
	return FromZ - 900.f;
}

// (Claude di Simo) PRIMA E TERZA PERSONA: jeep, auto e carro partono da dentro, gundam e cannoniera da fuori; V cambia
bool AEyeVehicle::GThird[7] = { false, false, false, true, true, true, true };

void AEyeVehicle::ToggleView(AEyeSurvivor* P)
{
	bool& b = GThird[(int32)Kind];
	b = !b;
	bCabin = !b;
	if (P) { P->ShowMessage(b ? TEXT("TERZA PERSONA") : TEXT("PRIMA PERSONA"), 1.2f); }
}

FVector AEyeVehicle::ChaseEye(const FRotator& View) const
{
	if (Carrier) { return Carrier->BigChase(View); }
	if (bBig) { return BigChase(View); }
	if (IsLand() && Rig)
	{
		static const FVector2D C[2][3] = { { FVector2D(300, 760), FVector2D(300, 820), FVector2D(250, 820) }, { FVector2D(520, 1350), FVector2D(780, 1650), FVector2D(380, 1250) } };
		return ChaseFrom((float)C[IsLight() ? 0 : 1][Fz()].X, (float)C[IsLight() ? 0 : 1][Fz()].Y, 0.f, View);
	}
	float Up = 420.f, D = 1500.f, Side = 0.f;
	switch (Kind)
	{
	case EEyeVehicleKind::Jeep: Up = 270.f; D = 640.f; break;
	case EEyeVehicleKind::Sedan: Up = 250.f; D = 640.f; break;
	case EEyeVehicleKind::Tank: Up = 400.f; D = 950.f; break;
	case EEyeVehicleKind::Mech: Up = 880.f; D = 1150.f; Side = 260.f; break;   // sopra la spalla destra: il busto non copre il mirino
	case EEyeVehicleKind::Gunship: Up = 340.f; D = 980.f; break;
	case EEyeVehicleKind::Boat: Up = 330.f; D = 1000.f; break;
	case EEyeVehicleKind::Sub: Up = 430.f; D = 1250.f; break;
	default: break;
	}
	return ChaseFrom(Up, D, Side, View);
}

FVector AEyeVehicle::ChaseFrom(float Up, float D, float Side, const FRotator& View) const
{
	FVector Pivot = Pos + FVector(0.f, 0.f, Up);
	const FVector Back = -FRotator(FMath::Clamp(View.Pitch, -70.f, 35.f), View.Yaw, 0.f).Vector();
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V; FVector H, N; float Hd = 0.f;
		if (Side > 0.f)
		{
			const FVector Rt = FRotationMatrix(FRotator(0.f, View.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
			if (W->Raycast(Pivot, Rt, Side, V, H, N, Hd)) { Side = FMath::Max(0.f, Hd - 60.f); }
			Pivot += Rt * Side;
		}
		if (W->IsGeneratedAt(Pivot + Back * D) && W->Raycast(Pivot, Back, D, V, H, N, Hd)) { D = FMath::Max(IsGunship() || IsNaval() ? 250.f : 120.f, Hd - 60.f); }
	}
	return Pivot + Back * D;
}

FVector AEyeVehicle::AimDir(const AEyeSurvivor* P) const
{
	if (!P) { return GetActorForwardVector(); }
	const FVector Look = P->GetView().Vector();
	const FVector Eye = P->GetEye();
	const FVector Muzzle = GetMuzzle();
	// il raggio parte oltre il mezzo: da fuori la telecamera sta dietro
	const FVector Start = Eye + Look * FMath::Max(100.f, FVector::DotProduct(Pos - Eye, Look) + HalfLen + 80.f);
	const FVector Aim = Start + Look * GunshipRay(Start, Look, 20000.f, (int32)P->GetFaction());
	const FVector To = Aim - Muzzle;
	// il bersaglio addosso alla bocca del cannone: si spara dritto
	return To.Size() > 400.f && FVector::DotProduct(To.GetSafeNormal(), Look) > 0.35f ? To.GetSafeNormal() : Look;
}

// il danno per zone: solo per la sagoma dell'HUD (la vita del mezzo resta una)
void AEyeVehicle::AddZone(const FVector& At, float Damage)
{
	const FVector L = GetActorTransform().InverseTransformPosition(At);
	int32 Z = ZFront;
	if (Kind == EEyeVehicleKind::Mech) { Z = L.Z < 440.f ? ZBack : (L.Z > 690.f ? ZTop : (FMath::Abs(L.Y) > 130.f ? (L.Y < 0.f ? ZLeft : ZRight) : ZFront)); }
	else if (Kind == EEyeVehicleKind::Tank && L.Z > 132.f) { Z = ZTop; }
	else if (FMath::Abs(L.X) / FMath::Max(1.f, HalfLen) > FMath::Abs(L.Y) / FMath::Max(1.f, HalfWid)) { Z = L.X > 0.f ? ZFront : ZBack; }
	else { Z = L.Y < 0.f ? ZLeft : ZRight; }
	SyncZones();
	Zone[Z] += Damage;
}

void AEyeVehicle::SyncZones() const
{
	// riparato: scendono tutte insieme; colpi arrivati dalla rete (si sa solo la vita): divisi fra tutte
	const float Lost = FMath::Max(0.f, MaxHealth - Health);
	float Sum = 0.f;
	for (const float Z : Zone) { Sum += Z; }
	if (Sum > Lost + 0.5f) { for (float& Z : Zone) { Z *= Lost / Sum; } }
	else if (Sum < Lost - 0.5f) { for (float& Z : Zone) { Z += (Lost - Sum) / ZNum; } }
}

float AEyeVehicle::GetZone(int32 Z) const
{
	return FMath::Clamp(FMath::Max(Zone[Z] / FMath::Max(1.f, MaxHealth * 0.38f), (1.f - GetHealth01()) * 0.85f - 0.15f), 0.f, 1.f);
}

int32 AEyeVehicle::OwnerSide() const
{
	if (IsPirate()) { return -1; }
	if (EyeTeam::IsFaction(ArmyTeam)) { return (int32)ArmyTeam - (int32)EyeTeam::FactionFirst; }
	if (Kind == EEyeVehicleKind::Mech || IsGunship() || IsNaval()) { return (int32)MechFaction; }
	return IsLand() && Rig ? Fz() : -1;
}

bool AEyeVehicle::MayUse(const AEyeSurvivor* P) const
{
	const int32 Side = OwnerSide();
	return P && (Side < 0 || Side > 2 || EyeStory::SideOf(P) == Side);
}

void AEyeVehicle::Enter(AEyeSurvivor* P)
{
	if (!P || bWrecked || Carrier || IsArriving()) { return; }
	// (Claude di Manu) I VEICOLI DEI NEMICI NON SI GUIDANO: una regola sola per tutti (quelli di nessuno li prende chiunque)
	if (IsPirate() && CrewAlive() > 0) { P->ShowMessage(TEXT("A BORDO CI SONO ANCORA I PIRATI"), 3.f, true); return; }
	if (!MayUse(P))
	{
		P->ShowMessage(FString::Printf(TEXT("E' DEI %s: CI SALE SOLO CHI E' DELLA SUA FAZIONE"), EyeConquest::SideName(OwnerSide())), 3.f, true);
		return;
	}
	// (Claude di Simo) c'e' gia' chi guida: si sale come PASSEGGERO (jeep e auto: si spara dal finestrino; carro: cannoniere)
	if ((Driver.IsValid() && Driver.Get() != P) || (NetDriverPawn && NetDriverPawn != P))
	{
		const int32 S = FreePassengerSeat();
		if (S <= 0) { P->ShowMessage(TEXT("NON C'E' PIU' POSTO"), 2.f); return; }
		P->SetPassenger(this, S);
		return;
	}
	if (Driver.IsValid()) { return; }
	if (EyeNet::IsNet(this))
	{
		if (HasAuthority()) { NetDriverPawn = P; }
		else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_Drive(this, true); }
	}
	Driver = P;
	EyeHeight = FMath::Max(80.f, P->GetEye().Z - P->GetActorLocation().Z);
	P->SetDriving(this);
	P->SetView(Yaw, -4.f);
	SetActorTickInterval(0.f);
	IdleTime = 0.f;
	HitTimer = 0.4f;   // la F che ti ha fatto salire non ti fa scendere
	bCabin = !GThird[(int32)EEyeVehicleKind::Gunship];   // i comandi li dice la riga in basso (Terra/EyeVehicleHud.cpp)
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("impact_metal"), GetActorLocation(), 0.5f, 0.6f, 2000.f);
		S->Play2D(TEXT("factory_hum"), 0.4f, Kind == EEyeVehicleKind::Tank ? 0.4f : 0.6f);
	}
}

void AEyeVehicle::Exit()
{
	AEyeSurvivor* P = Driver.Get();
	Driver = nullptr;
	bScriptDrive = false;
	if (EyeNet::IsNet(this) && P)
	{
		if (HasAuthority()) { NetDriverPawn = nullptr; }
		else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { SendNet(1.f); PC->Server_Drive(this, false); }
	}
	if (!P) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Right = GetActorRightVector();
	if (IsNaval())
	{
		const FVector Side = NavalExit();
		P->SetDriving(nullptr);
		P->Teleport(Side);
		SetActorTickInterval(0.f);
		return;
	}
	// scendi dalla portiera; se c'e' un muro, dall'altra parte; se no sul tetto
	FVector Out = Pos + FVector(0, 0, 300.f);
	for (const float Side : { -1.f, 1.f })
	{
		const FVector Try = Pos + Right * Side * (HalfWid + 75.f);
		bool bHit = false;
		const float G = GroundAt(Try, Pos.Z + 150.f, bHit);
		if (bHit && G < Pos.Z + 120.f && W && !W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Try.X, Try.Y, G + 100.f))))
		{
			Out = FVector(Try.X, Try.Y, G + 4.f);
			break;
		}
	}
	P->SetDriving(nullptr);
	P->Teleport(Out);
	P->SetView(Yaw - 90.f, 0.f);
	SetActorTickInterval(0.1f);
}

// ----------------------------------------------------------------------
// (Claude di Simo) I PASSEGGERI
// ----------------------------------------------------------------------
int32 AEyeVehicle::FreePassengerSeat() const
{
	for (int32 s = 1; s <= GetPassengerSeats(); ++s)
	{
		const AEyeSurvivor* O = GetPassenger(s);
		if (!O || O->IsDead()) { return s; }
	}
	return 0;
}

bool AEyeVehicle::RiderSeat(int32 S, int32 Fac, bool bLean, FTransform& Out, uint8& OutKind, float& OutScale) const
{
	if (IsLand() && Rig)
	{
		FTransform Fr; FVector E;
		if (!LandSeat(S, Fr, E, OutKind)) { return false; }
		const int32 Fc = FMath::Clamp(Fac, 0, 2);
		static const float Sit[3] = { 45.f, 14.f, 30.f }, Stand[3] = { 72.f, 40.f, 40.f }, Ks[3] = { 0.86f, 0.6f, 0.66f }, Kd[3] = { 0.95f, 0.8f, 0.75f };
		OutScale = OutKind == 3 ? Kd[Fc] : Ks[Fc];
		Out = FTransform(Fr.GetRotation(), Fr.TransformPosition(E - FVector(8.f, 0.f, OutKind == 3 ? Stand[Fc] : Sit[Fc])));
		return true;
	}
	if (!Body || Kind == EEyeVehicleKind::Mech || IsSub() || bBig) { return false; }   // nei pesanti si sta dentro: non si vede
	const int32 F = Fac == 1 ? 1 : (Fac == 2 ? 2 : 0);   // umano, angelo, ragno
	const USceneComponent* Frame = Body.Get();
	FVector L; FRotator R = FRotator::ZeroRotator;
	float Down, K;   // quanto sotto gli occhi sta il bacino (o il centro), e quanto si rimpicciolisce per starci dentro
	if (Kind == EEyeVehicleKind::Tank)
	{
		if (Turret) { Frame = Turret.Get(); }
		const float Top = Robot.Parts.Num() > 0 ? 168.f : 118.f;
		static const float D[3] = { 72.f, 4.f, 26.f }, Kt[3] = { 0.92f, 0.55f, 0.62f };
		L = S == 0 ? FVector(-40.f, 0.f, Top) : FVector(-10.f, 62.f, Top - 6.f);
		Down = D[F]; K = Kt[F]; OutKind = 3;
	}
	else if (IsGunship())
	{
		static const float D[3] = { 58.f, 20.f, 38.f }, Kg[3] = { 0.9f, 0.6f, 0.7f };
		L = AirEye(S);
		Down = D[F]; K = Kg[F]; OutKind = 1;
	}
	else
	{
		const bool bRoof = Kind == EEyeVehicleKind::Sedan;
		static const float Open[3] = { 45.f, 14.f, 30.f }, Roof[3] = { 63.f, 36.f, 40.f }, Ko[3] = { 0.86f, 0.52f, 0.66f }, Kr[3] = { 0.72f, 0.38f, 0.48f };
		if (S == 0) { L = Seat; }
		else if (IsBoat()) { L = SeaEye(S); }
		else { L = FVector(S == 1 ? Seat.X : Seat.X - 105.f, (S == 2 ? -1.f : 1.f) * FMath::Abs(Seat.Y), Seat.Z); }
		if (bLean) { L.Y += FMath::Sign(L.Y) * 22.f; L.Z += 6.f; }
		L.X -= 8.f;
		if (bRoof && F == 2) { L.X += 26.f; }   // il ragno e' lungo: piu' avanti, se no la pancia buca lo schienale
		Down = bRoof ? Roof[F] : Open[F]; K = bRoof ? Kr[F] : Ko[F]; OutKind = bRoof ? 2 : 1;
	}
	static float Try[3] = { 0.f, 0.f, 1.f };   // -EyePosto=giu_avanti_scala: per provare le misure
	static const bool bTry = [] { FString V; TArray<FString> P; if (!FParse::Value(FCommandLine::Get(), TEXT("EyePosto="), V)) { return false; } V.ParseIntoArray(P, TEXT("_")); for (int32 i = 0; i < 3 && i < P.Num(); ++i) { Try[i] = FCString::Atof(*P[i]); } return true; }();
	if (bTry) { Down += Try[0]; L.X += Try[1]; K *= Try[2]; }
	OutScale = K;
	const FTransform X = Frame->GetComponentTransform();
	Out = FTransform(X.GetRotation() * R.Quaternion(), X.TransformPosition(L - FVector(0.f, 0.f, Down)));
	return true;
}

bool AEyeVehicle::WheelGrips(FVector Out[2]) const
{
	if (IsLand() && Rig)   // il manubrio della Mola (gli altri non hanno volante)
	{
		if (Fz() != 0 || !IsLight()) { return false; }
		for (int32 s = 0; s < 2; ++s) { Out[s] = Rig->GetComponentTransform().TransformPosition(FVector(57.f, s == 0 ? -31.f : 31.f, 136.f)); }
		return true;
	}
	if (!SteerWheel) { return false; }
	const FTransform X = SteerWheel->GetComponentTransform();
	for (int32 s = 0; s < 2; ++s) { Out[s] = X.TransformPosition(FVector(2.f, s == 0 ? -15.f : 15.f, 3.f)); }
	return true;
}

FVector AEyeVehicle::GetPassengerEye(int32 S, bool bLean) const
{
	if (IsLand() && Rig) { FTransform Fr; FVector E; uint8 K = 0; if (LandSeat(S, Fr, E, K)) { return Fr.TransformPosition(E); } }
	if (bBig) { return (Body ? Body->GetComponentTransform() : GetActorTransform()).TransformPosition(BigEye(S)); }
	if (Kind == EEyeVehicleKind::Tank)
	{
		// il cannoniere: dal secondo portello della torretta, accanto al capocarro
		const USceneComponent* Frame = Turret ? Turret.Get() : Body.Get();
		return Frame ? Frame->GetComponentTransform().TransformPosition(FVector(-10.f, 62.f, 120.f)) : GetActorLocation();
	}
	if (IsGunship())
	{
		const FVector G = AirEye(S) + FVector(0.f, bLean ? 34.f : 0.f, bLean ? 10.f : 0.f);
		return Body ? Body->GetComponentTransform().TransformPosition(G) : GetActorTransform().TransformPosition(G);
	}
	if (IsNaval())
	{
		FVector N = Seat;
		if (IsBoat()) { N = SeaEye(S); if (bLean) { N.Y += 40.f; N.Z += 12.f; } }
		return Body ? Body->GetComponentTransform().TransformPosition(N) : GetActorTransform().TransformPosition(N);
	}
	// jeep e auto: chi guida sta a sinistra davanti (Seat). 1 = davanti a destra, 2 = dietro a sinistra, 3 = dietro a destra
	const float DY = FMath::Abs(Seat.Y);
	FVector L(S == 1 ? Seat.X : Seat.X - 105.f, S == 2 ? -DY : DY, Seat.Z + (S == 1 ? 0.f : 6.f));
	if (bLean)
	{
		// sporto dal finestrino del suo lato
		L.Y += FMath::Sign(L.Y) * (HalfWid - DY + 30.f);
		L.Z += 12.f;
	}
	return Body ? Body->GetComponentTransform().TransformPosition(L) : GetActorTransform().TransformPosition(L);
}

void AEyeVehicle::ServerSetPassenger(AEyeSurvivor* S, int32 InSeat, bool bOn)
{
	if (!S) { return; }
	if (NetPassengers.Num() < GetPassengerSeats()) { NetPassengers.SetNum(GetPassengerSeats()); }
	// chi si alza (o cambia posto) lascia libero il suo
	for (TObjectPtr<AEyeSurvivor>& O : NetPassengers) { if (O == S) { O = nullptr; } }
	if (!bOn || bWrecked || !MayUse(S) || !NetPassengers.IsValidIndex(InSeat - 1)) { return; }
	AEyeSurvivor* Was = NetPassengers[InSeat - 1];
	if (Was && Was != S && !Was->IsDead()) { return; }   // occupato: chi arriva dopo restera' in piedi (lo vede da se')
	NetPassengers[InSeat - 1] = S;
	SetActorTickInterval(0.f);
}

void AEyeVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	// oltre il mondo caricato non c'e' la strada: un veicolo laggiu' sembrerebbe sospeso nel vuoto
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	const bool bShow = !VW || VW->IsShownAt(GetActorLocation()) || HasDriver();   // (Claude di Simo) la cannoniera in volo si vede anche lontano
	// (Claude di Manu) quello che guida o porta un giocatore arriva a tutti, da qualunque distanza (prima a 500 m spariva)
	if (HasAuthority())
	{
		bool bPeople = NetDriverPawn != nullptr;
		for (const TObjectPtr<AEyeSurvivor>& O : NetPassengers) { bPeople |= O != nullptr; }
		bAlwaysRelevant = bPeople;
	}
	if (bEaten) { SetActorHiddenInGame(true); return; }
	if ((Carrier || bCarried) && RideCarrier()) { if (EyeNet::IsNet(this) && IsSimulating()) { SendNet(Dt); } return; }
	if (IsHidden() == bShow) { SetActorHiddenInGame(!bShow); }
	// (Claude di Manu) un attimo dopo: se e' di un esercito il suo modello l'ha gia' messo PaintArmy
	if (bBuilt && LookWait >= 0.f && (LookWait += Dt) > (HasAuthority() ? 0.6f : 1.5f)) { LookWait = -1.f; if (!bArmyPainted) { BuildCivilLook(); } }
	if (!ArriveDone && !bWrecked && TickArrive(Dt)) { return; }   // (Claude di Simo) chiamato con la ruota: sta arrivando
	if (IsNaval()) { TickShots(Dt); }   // siluri e bombe in viaggio, su tutti i computer
	if (bBig) { TickBig(Dt); }
	// in rete: chi non lo guida lo vede muoversi coi dati che arrivano
	if (EyeNet::IsNet(this))
	{
		if (!IsSimulating()) { FollowNet(Dt); return; }
		SendNet(Dt);
	}
	AEyeSurvivor* P = Driver.Get();
	if (P && (P->IsDead() || P->GetDriving() != this)) { Exit(); P = nullptr; }
	HitTimer = FMath::Max(0.f, HitTimer - Dt);
	Reload = FMath::Max(0.f, Reload - Dt);
	// ferito fuma, rottame brucia
	if (bWrecked || Health < MaxHealth * 0.35f)
	{
		SmokeTimer -= Dt;
		if (SmokeTimer <= 0.f)
		{
			SmokeTimer = bWrecked ? 0.35f : 0.6f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
			{
				const FVector Hood = Pos + GetActorForwardVector() * HalfLen * 0.5f + FVector(0, 0, Kind == EEyeVehicleKind::Tank ? 230.f : 140.f);
				FX->Smoke(Hood, bWrecked ? 3 : 1, bWrecked ? 130.f : 70.f, bWrecked ? FLinearColor(0.03f, 0.03f, 0.03f) : FLinearColor(0.12f, 0.12f, 0.12f), bWrecked ? 6.f : 3.f, 160.f);
			}
		}
	}
	if (bWrecked)
	{
		if (IsNaval()) { SettleNaval(Dt); } else if (IsGunship()) { SettleGunship(Dt); } else { Settle(Dt); }
		if (Robot.Parts.Num() > 0) { TickLook(Dt); }   // i pezzi saltati finiscono di cadere, e chi e in rete li vede mancare
		return;
	}
	if (IsNaval()) { DriveNaval(Dt); SettleNaval(Dt); RunOver(Dt); return; }
	if (IsGunship()) { DriveGunship(Dt); SettleGunship(Dt); }
	else
	{
		Drive(Dt);
		Settle(Dt);
	}
	RunOver(Dt);
	// da fermo e senza nessuno: basta pensarci spesso
	if (!P && !bArmy && FMath::Abs(Speed) < 5.f && bGrounded)
	{
		IdleTime += Dt;
		if (IdleTime > 2.f) { SetActorTickInterval(0.5f); }
	}
	else
	{
		IdleTime = 0.f;
	}
}

void AEyeVehicle::Drive(float Dt)
{
	AEyeSurvivor* P = Driver.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	float Thr = 0.f, St = 0.f;
	bool bHand = false, bBoost = false;
	if (P && PC && !P->IsInMenu())
	{
		auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
		Thr = EyePad::Axis(PC, EKeys::W, EKeys::S);
		St = EyePad::Axis(PC, EKeys::D, EKeys::A);
		bHand = Down(EKeys::SpaceBar);
		bBoost = Down(EKeys::LeftShift);
		if (HitTimer <= 0.f && PC->WasInputKeyJustPressed(EKeys::F)) { Exit(); return; }
		if (PC->WasInputKeyJustPressed(EKeys::V)) { ToggleView(P); }
		if (IsLight() && Rig && PC->IsInputKeyDown(EKeys::LeftMouseButton) && !GetPassenger(1)) { LightFire(AimDir(P), P); }
		if (Kind == EEyeVehicleKind::Tank && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) { if (GetPassenger(1)) { P->ShowMessage(TEXT("IL CANNONE LO USA IL CANNONIERE"), 1.5f); } else { FireCannon(); } }
		// (Claude di Manu) il gundam: il cannone del braccio tenendo premuto, il salto a reazione
		if (Kind == EEyeVehicleKind::Mech)
		{
			bHand = false;
			if (PC->IsInputKeyDown(EKeys::LeftMouseButton)) { FireCannon(); }
			if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) && bGrounded)
			{
				VertVel = 1500.f;
				Pos.Z += 20.f;
				bGrounded = false;
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(Pos + FVector(0, 0, 40.f), 260.f); FX->Smoke(Pos, 8, 160.f, FLinearColor(0.3f, 0.28f, 0.26f), 2.f, 60.f); }
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_far"), Pos, 0.7f, 1.4f, 6000.f); }
			}
		}
	}
	if (bScriptDrive && P) { Thr = ScriptThrottle; St = ScriptSteer; }
	if (!P && bArmy) { ArmyDrive(Dt, Thr, St); if (ArmyPace > 0.f && Speed > ArmyPace) { Thr = Speed > ArmyPace * 1.15f ? -0.35f : 0.f; } }   // (Claude di Manu) nei convogli si va al passo

	const bool bMech = Kind == EEyeVehicleKind::Mech;
	if (bMech && MechFallen()) { Thr = St = 0.f; Speed = 0.f; bGrounded = true; }   // (Claude di Manu) cade: non cammina piu'
	const bool bTank = Kind == EEyeVehicleKind::Tank || bMech;   // (Claude di Manu) il gundam gira su se stesso e sfonda come il carro
	const float Max = MaxSpeed * (bBoost && !bTank ? 1.3f : 1.f);
	if (bGrounded)
	{
		if (Thr > 0.f) { Speed += (Speed < 0.f ? 2400.f : Accel * (1.f - 0.55f * FMath::Clamp(Speed / Max, 0.f, 1.f))) * Thr * Dt; }
		else if (Thr < 0.f) { Speed += (Speed > 0.f ? -2400.f : -Accel * 0.6f) * -Thr * Dt; }
		else { Speed -= FMath::Sign(Speed) * FMath::Min(FMath::Abs(Speed), (bTank ? 900.f : 320.f) * Dt); }
		if (bHand) { Speed -= FMath::Sign(Speed) * FMath::Min(FMath::Abs(Speed), 2000.f * Dt); }
		Speed = FMath::Clamp(Speed, -Max * 0.35f, Max);
	}

	// lo sterzo (il carro gira su se stesso, cingolo contro cingolo)
	float YawRate = 0.f;
	if (bTank)
	{
		YawRate = St * (bMech ? 70.f : 42.f) * (Speed < -10.f ? -1.f : 1.f);
	}
	else
	{
		const float MaxSteer = 33.f * FMath::Lerp(1.f, 0.35f, FMath::Clamp(FMath::Abs(Speed) / MaxSpeed, 0.f, 1.f));
		Steer = FMath::FInterpTo(Steer, St * MaxSteer, Dt, 6.f);
		YawRate = FMath::RadiansToDegrees(Speed / WheelBase * FMath::Tan(FMath::DegreesToRadians(Steer)));
		if (bHand && FMath::Abs(Speed) > 600.f) { YawRate *= 1.7f; }   // il freno a mano: la coda scappa
	}
	if (!bGrounded) { YawRate *= bMech ? 0.7f : 0.2f; }
	const float DYaw = YawRate * Dt;
	Yaw += DYaw;
	if (bTank) { TrackTravel += FMath::DegreesToRadians(DYaw)*HalfWid; }
	if (P)
	{
		// lo sguardo gira con il veicolo
		const FRotator V = P->GetView();
		P->SetView(V.Yaw + DYaw, V.Pitch);
	}

	// avanti: prima guarda se il muso sbatte (un gradino troppo alto, un muro, una trave)
	const FRotator R(0.f, Yaw, 0.f);
	const FVector Fwd = R.Vector(), Right = FRotationMatrix(R).GetUnitAxis(EAxis::Y);
	const FVector Next = Pos + Fwd * Speed * Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	bool bBlocked = false;
	FVector BumpAt = FVector::ZeroVector;
	if (W && FMath::Abs(Speed) > 1.f)
	{
		const float Dir = Speed > 0.f ? 1.f : -1.f;
		for (const float Side : { -0.85f, 0.f, 0.85f })
		{
			const FVector Probe = Next + Fwd * Dir * HalfLen + Right * Side * HalfWid;
			bool bHit = false;
			// il gradino si misura dal terreno sotto il muso adesso (non dal centro): una rampa non e' un muro
			bool bHitBack = false;
			const float GBack = GroundAt(Pos + Fwd * Dir * HalfLen + Right * Side * HalfWid, Pos.Z + StepUp + 90.f, bHitBack);
			const float Base = FMath::Max(Pos.Z, bHitBack ? FMath::Min(GBack, Pos.Z + StepUp) : Pos.Z);
			const float G = GroundAt(Probe, Base + StepUp + 40.f, bHit);
			const bool bWall = W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Probe.X, Probe.Y, Base + StepUp + 30.f))) || W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Probe.X, Probe.Y, Base + 150.f)));
			if (bWall || (bHit && G - Base > StepUp))
			{
				// la roba molle (funghi, foglie, carne, stoffa) la macchina la sfonda, se va
				const FIntVector V1 = AEyeVoxelWorld::ToVoxel(FVector(Probe.X, Probe.Y, Base + StepUp + 30.f));
				const FIntVector V2 = AEyeVoxelWorld::ToVoxel(FVector(Probe.X, Probe.Y, Base + 150.f));
				auto Soft = [W](const FIntVector& V)
				{
					switch (W->GetVoxel(V) & 0x7F)
					{
					case Air: case PaleCap: case FungusCap: case FungusGlow: case LeafDark: case JellyGlow: case Flesh: case FleshDark: case Vein: case Cloth: case Coral: return true;
					default: return false;
					}
				};
				if (FMath::Abs(Speed) > 250.f && Soft(V1) && Soft(V2) && !(bHit && G - Pos.Z > StepUp && !Soft(AEyeVoxelWorld::ToVoxel(FVector(Probe.X, Probe.Y, G - 20.f)))))
				{
					W->Carve(FVector(Probe.X, Probe.Y, Pos.Z + 110.f), 95.f, false, 10);
					Speed *= 0.82f;
					if (HitTimer <= 0.f)
					{
						HitTimer = 0.3f;
						if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("gib"), Probe, 0.6f, 0.9f, 2500.f); }
						AEyeSurvivor::Shake(this, Probe, 0.2f, 1500.f);
					}
					continue;
				}
				bBlocked = true;
				BumpAt = FVector(Probe.X, Probe.Y, Pos.Z + 80.f);
				break;
			}
		}
	}
	// poi chi c'e' davanti: nemici, altri veicoli, le cose della tua base. Nessuno si attraversa.
	bool bActorStop = false, bPushing = false;
	if (!bBlocked && FMath::Abs(Speed) > 1.f)
	{
		AActor* Who = nullptr;
		FVector At;
		if (ActorBlocks(Next, At, Who))
		{
			const float Impact = FMath::Abs(Speed);
			AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who);
			AEyeVehicle* O = Cast<AEyeVehicle>(Who);
			if (E)
			{
				// lo investi: se va forte lo travolge (danno a lui, il veicolo si ammacca); se resta in piedi ti fermi contro
				if (Impact > 300.f && !E->IsAlly() && RunTimer <= 0.f)
				{
					RunTimer = 0.15f;
					E->TakeDamage(Impact * (bTank ? 0.3f : 0.08f), FDamageEvent(), P ? P->GetController() : nullptr, this);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, Fwd, 10, FLinearColor(0.6f, 0.04f, 0.03f), 600.f); }
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_flesh"), At, 0.9f, 0.8f, 3000.f); }
					if (!bTank) { TakeDamage(Impact * 0.01f, FDamageEvent(), nullptr, nullptr); }
				}
				bActorStop = !E->IsDead();
			}
			else if (O && bTank && O->Kind != EEyeVehicleKind::Tank)
			{
				// il carro spinge le macchine (e le ammacca)
				bPushing = true;
				if (Impact > 300.f && HitTimer <= 0.f)
				{
					HitTimer = 0.4f;
					O->TakeDamage(Impact * 0.1f, FDamageEvent(), nullptr, this);
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), At, 0.8f, 0.6f, 4000.f); }
				}
				const FVector Push = Fwd * Speed * Dt * 0.85f;
				O->Pos.X += Push.X;
				O->Pos.Y += Push.Y;
				O->SetActorTickInterval(0.f);
				O->IdleTime = 0.f;
				Speed *= FMath::Pow(0.4f, Dt);
				Pos.X += Push.X;
				Pos.Y += Push.Y;
			}
			else
			{
				// un altro veicolo, un oggetto della base: ci si ferma contro (anche il carro: la tua base non la schiaccia)
				if (O && Impact > 400.f && HitTimer <= 0.f)
				{
					O->TakeDamage(Impact * (bTank ? 0.15f : 0.05f), FDamageEvent(), nullptr, this);
					TakeDamage(Impact * (O->Kind == EEyeVehicleKind::Tank ? 0.12f : 0.04f), FDamageEvent(), nullptr, nullptr);
				}
				bActorStop = true;
			}
			if (bActorStop)
			{
				Speed = bTank ? 0.f : -Speed * 0.2f;
				if (Impact > 300.f && HitTimer <= 0.f)
				{
					HitTimer = 0.5f;
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), At, FMath::Min(1.f, Impact / 1500.f), 0.7f, 4000.f); }
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, -Fwd, 14, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
					AEyeSurvivor::Shake(this, At, FMath::Min(0.8f, Impact / 1800.f), 2000.f);
				}
			}
		}
	}
	// (Claude di Manu) lo scudo della citta': i mezzi nemici restano fuori
	if (FVector Q = Next; EyeCityShield::Wall(this, Pos, Q, HalfLen, SideNow(), true))
	{
		if (!bBlocked) { Pos.X = Q.X; Pos.Y = Q.Y; }
		EyeCityShield::Touch(this, Pos + (Next - Pos).GetSafeNormal2D() * HalfLen + FVector(0.f, 0.f, 150.f), Driver.Get(), TEXT("I MEZZI"));
		bActorStop = true;
		Speed *= FMath::Max(0.f, 1.f - 6.f * Dt);
	}
	// (Claude di Manu) giganti, navi, generatori e contraeree sono solidi anche per i mezzi
	if (!bBlocked && !bActorStop && !bPushing && FMath::Abs(Speed) > 1.f)
	{
		const FVector From = Next + FVector(0.f, 0.f, 160.f);
		FVector C = From;
		if (EyeSolid::PushOut(this, C, FMath::Min(HalfWid, 140.f), this))
		{
			const FVector Off = (C - From).GetSafeNormal2D();
			if (!Off.IsNearlyZero())
			{
				bActorStop = true;
				const FVector Out = Off * FMath::Min(FVector::Dist2D(C, From), 900.f * Dt);
				Pos.X += Out.X;
				Pos.Y += Out.Y;
				if (FVector::DotProduct(Off, Fwd * Speed) < 0.f)
				{
					if (FMath::Abs(Speed) > 500.f && HitTimer <= 0.f)
					{
						HitTimer = 0.5f;
						TakeDamage(FMath::Abs(Speed) * 0.05f, FDamageEvent(), nullptr, nullptr);
						if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), C, 0.9f, 0.6f, 4000.f); }
					}
					Speed *= -0.2f;
				}
			}
		}
	}
	if (bActorStop || bPushing)
	{
		// fermo (o gia' spostato spingendo): non avanza
	}
	else if (bBlocked)
	{
		const float Impact = FMath::Abs(Speed);
		// (Manu) un carro dell'esercito senza nemici davanti non sfonda i palazzi della sua citta': si ferma, arretra e gira
		const bool bPeace = bArmy && !P && !ArmyTarget.IsValid() && ArmyPace <= 0.f;   // (Claude di Manu) i mezzi dei convogli si aprono la strada
		if (bPeace) { ArmyBack = 1.6f; }
		if ((bTank || (ArmyPace > 0.f && !P)) && Impact > 40.f && !bPeace)
		{
			// il carro sfonda: i blocchi davanti al muso saltano, lui rallenta e passa
			W->Carve(BumpAt + Fwd * (Speed > 0.f ? 40.f : -40.f), 120.f, false, 16);
			Speed *= 0.7f;
			if (HitTimer <= 0.f)
			{
				HitTimer = 0.35f;
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("block_break"), BumpAt, 1.f, 0.7f, 5000.f); }
				AEyeSurvivor::Shake(this, BumpAt, 0.35f, 2500.f);
			}
		}
		else
		{
			// la macchina sbatte: si ferma e rimbalza indietro un poco
			Speed = -Speed * 0.25f;
			if (Impact > 600.f && HitTimer <= 0.f)
			{
				HitTimer = 0.5f;
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), BumpAt, FMath::Min(1.f, Impact / 2000.f), 0.7f, 4000.f); S->Play(TEXT("glass_hit"), BumpAt, 0.4f, 0.8f, 3000.f); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(BumpAt, -Fwd, 18, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
				AEyeSurvivor::Shake(this, BumpAt, FMath::Min(1.f, Impact / 1800.f), 2000.f);
				if (Impact > 1500.f) { TakeDamage((Impact - 1500.f) * 0.12f, FDamageEvent(), nullptr, nullptr); }
			}
		}
	}
	else
	{
		Pos.X = Next.X;
		Pos.Y = Next.Y;
	}

	// le ruote girano, quelle davanti sterzano, il volante pure
	Spin += Speed * Dt;
	for (FWheel& Wh : Wheels)
	{
		float S = Spin;
		if (bTank) { S += (Wh.Pivot->GetRelativeLocation().Y > 0.f ? -1.f : 1.f) * TrackTravel; }
		Wh.Spin->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(S / Wh.Radius), 0.f, 0.f));
		if (Wh.bFront) { Wh.Pivot->SetRelativeRotation(FRotator(0.f, Steer, 0.f)); }
	}
	if (SteerWheel)
	{
		// il volante: gira attorno al suo asse (la Z del cilindro, inclinata)
		const FQuat Tilt = FQuat(FRotator(Kind == EEyeVehicleKind::Sedan ? -62.f : -55.f, 0.f, 0.f));
		SteerWheel->SetRelativeRotation(Tilt * FQuat(FVector::UpVector, FMath::DegreesToRadians(-Steer * 4.f)));
	}

	// la torretta segue lo sguardo; la canna si alza e si abbassa
	if (Turret)
	{
		// (Claude di Simo) col cannoniere a bordo la torretta segue lui, non chi guida
		const AEyeSurvivor* Gunner = GetPassenger(1);
		float WantYaw = Gunner ? FRotator::NormalizeAxis(Gunner->GetAnyView().Yaw - Yaw) : P ? FRotator::NormalizeAxis(P->GetView().Yaw - Yaw) : (bArmy ? FRotator::NormalizeAxis(ArmyAimYaw - Yaw) : TurretYaw);
		if (bMech) { WantYaw = FMath::Clamp(WantYaw, -100.f, 100.f); }   // il busto del gundam gira, ma non tutto attorno
		{
			// la massa della torretta: parte piano, corre, e frena prima di arrivare sul bersaglio
			const float Err = FRotator::NormalizeAxis(WantYaw - TurretYaw), Top = bMech ? 130.f : 62.f, Acc = bMech ? 420.f : 150.f;
			const float WantSpin = FMath::Clamp(FMath::Sign(Err) * FMath::Sqrt(2.f * Acc * 0.7f * FMath::Abs(Err)), -Top, Top);
			TurretSpin = FMath::FInterpConstantTo(TurretSpin, FMath::Abs(Err) < 0.4f ? 0.f : WantSpin, Dt, Acc);
			const float Move = TurretSpin * Dt;
			if (FMath::Abs(Err) < 0.4f || (Move * Err > 0.f && FMath::Abs(Move) > FMath::Abs(Err))) { TurretYaw = FRotator::NormalizeAxis(TurretYaw + Err * EyeMotion::Blend(12.f, Dt)); TurretSpin *= 0.6f; }
			else { TurretYaw = FRotator::NormalizeAxis(TurretYaw + Move); }
		}
		EyeMotion::Spring(GunBack, GunBackV, 0.f, 9.f, Dt);
		Turret->SetRelativeRotation(FRotator(0.f, TurretYaw, 0.f));
		TArray<USceneComponent*> Kids;
		Turret->GetChildrenComponents(false, Kids);
		for (USceneComponent* K : Kids)
		{
			if (K->ComponentHasTag(TEXT("Gun")))
			{
				const float WantPitch = P ? FMath::Clamp(P->GetView().Pitch, bMech ? -40.f : -8.f, bMech ? 40.f : 18.f) : 0.f;
				const FRotator Cur = K->GetRelativeRotation();
				K->SetRelativeRotation(FRotator(FMath::FInterpTo(Cur.Pitch, WantPitch, Dt, 4.f), 0.f, 0.f));
				if (Kind == EEyeVehicleKind::Tank)
				{
					// il rinculo: la canna rientra nella torretta e torna fuori piano
					FVector GL = K->GetRelativeLocation();
					if (GunRestX < -1.e5f) { GunRestX = GL.X; }
					GL.X = GunRestX - FMath::Max(GunBack, 0.f) * FMath::Cos(FMath::DegreesToRadians(Cur.Pitch));
					K->SetRelativeLocation(GL);
				}
			}
		}
	}

	if (bMech) { AnimateMech(Dt); } else if (Robot.Parts.Num() > 0) { TickLook(Dt); }
	// i fari: di notte, o sottoterra
	const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	const bool bLights = P && Sky && Sky->IsNight();
	for (USpotLightComponent* L : Headlights)
	{
		if (L) { L->SetIntensity(bLights ? 90000.f : 0.f); }
	}
	for (UStaticMeshComponent* L : Lamps)
	{
		if (L) { L->SetCustomPrimitiveDataFloat(3, bLights ? 30.f : 0.5f); }
	}

	// il motore: un ronzio che sale con i giri
	if (P)
	{
		HumTimer -= Dt;
		if (HumTimer <= 0.f)
		{
			const float F = FMath::Clamp(FMath::Abs(Speed) / MaxSpeed, 0.f, 1.f);
			HumTimer = 0.75f;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("factory_hum"), 0.12f + 0.18f * F, (bTank ? 0.35f : 0.5f) + 0.6f * F); }
		}
	}
}

// La scocca risponde al trasferimento di peso. Il telaio fisico resta invariato.
void AEyeVehicle::AnimateSuspension(float Dt)
{
	if (!Body) { return; }
	const float GravityLoad = FMath::Clamp((Speed-LastRoadSpeed)/FMath::Max(0.001f,Dt)/1450.f,-1.f,1.f);
	LastRoadSpeed = Speed;
	const bool bCar = Kind==EEyeVehicleKind::Jeep || Kind==EEyeVehicleKind::Sedan;
	const float Weight = bCar ? 1.f : (Kind==EEyeVehicleKind::Tank?0.35f:0.f);
	const float Bend = FMath::Clamp(Steer/20.f,-1.f,1.f)*EyeMotion::Unit(FMath::Square(Speed/1250.f));
	EyeMotion::Spring(LoadPitch,LoadPitchRate,GravityLoad*Weight*2.8f,12.f,Dt);
	EyeMotion::Spring(LoadRoll,LoadRollRate,-4.2f*Bend*Weight,10.f,Dt);
	// il motore acceso fa tremare la scocca, di piu' a giri alti
	const bool bOn = Driver.IsValid() || bArmy;
	EngineT += Dt * (26.f + 30.f * FMath::Clamp(FMath::Abs(Speed) / MaxSpeed, 0.f, 1.f));
	const float Shiver = bOn && Kind != EEyeVehicleKind::Mech ? (bCar ? 0.09f : 0.13f) : 0.f;
	if (MechFall <= 0.f) Body->SetRelativeRotation(FRotator(Pitch+LoadPitch+Shiver*FMath::Sin(EngineT),0.f,Roll+LoadRoll+Shiver*1.4f*FMath::Sin(EngineT*0.77f+1.f)));
	if (bCar) { AnimateWheels(Dt); }
	// la polvere dietro le ruote e i cingoli quando si va forte
	DustT -= Dt;
	if (bGrounded && DustT <= 0.f && FMath::Abs(Speed) > 750.f && Kind != EEyeVehicleKind::Mech && !IsNaval())
	{
		DustT = 0.13f;
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC && PC->PlayerCameraManager && FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), Pos) < FMath::Square(9000.f))
		{
			const FRotationMatrix M(FRotator(0.f, Yaw, 0.f));
			const float Back = Speed > 0.f ? -1.f : 1.f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { for (const float s : { -1.f, 1.f }) { FX->Smoke(Pos + M.GetUnitAxis(EAxis::X) * Back * HalfLen * 0.85f + M.GetUnitAxis(EAxis::Y) * s * HalfWid * 0.75f + FVector(0.f, 0.f, 20.f), 1, 38.f + FMath::Abs(Speed) * 0.02f, FLinearColor(0.34f, 0.30f, 0.25f), 1.1f, 45.f); } }
		}
	}
}

// (Claude di Manu) ogni ruota cerca la sua terra: scende nelle buche e sale sui sassi, la scocca resta sulle molle
void AEyeVehicle::AnimateWheels(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bNear = PC && PC->PlayerCameraManager && FVector::DistSquared(PC->PlayerCameraManager->GetCameraLocation(), Pos) < FMath::Square(6000.f);
	for (FWheel& Wh : Wheels)
	{
		if (!Wh.Pivot) { continue; }
		FVector L = Wh.Pivot->GetRelativeLocation();
		if (Wh.RestZ < -1.e5f) { Wh.RestZ = L.Z; }
		float Want = 0.f;
		if (bNear)
		{
			L.Z = Wh.RestZ;
			const FTransform T = Wh.Pivot->GetAttachParent() ? Wh.Pivot->GetAttachParent()->GetComponentTransform() : GetActorTransform();
			const FVector At = T.TransformPosition(L);
			bool bHit = false;
			const float G = GroundAt(At, At.Z + 45.f, bHit);
			Want = bHit ? FMath::Clamp(G + Wh.Radius - At.Z, bGrounded ? -15.f : -18.f, 13.f) : -18.f;
		}
		Wh.Drop = FMath::FInterpTo(Wh.Drop, Want, Dt, 18.f);
		L.Z = Wh.RestZ + Wh.Drop;
		Wh.Pivot->SetRelativeLocation(L);
	}
}

void AEyeVehicle::Settle(float Dt)
{
	const FRotator R(0.f, Yaw, 0.f);
	const FVector Fwd = R.Vector(), Right = FRotationMatrix(R).GetUnitAxis(EAxis::Y);
	const float From = Pos.Z + StepUp + 30.f;
	// LE MACCHINE CHE FLUTTUAVANO: dove il mondo non e' caricato ogni blocco conta come pieno, e il veicolo "saliva" su quel
	// pieno un pezzo alla volta, all'infinito. Se sotto una ruota il suolo non c'e' ancora, si sta fermi ad aspettarlo
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		bool bReady = W->IsGeneratedAt(Pos);
		for (int32 i = 0; i < 4 && bReady; ++i) { bReady = W->IsGeneratedAt(Pos + Fwd * ((i < 2) ? HalfLen : -HalfLen) + Right * ((i % 2) ? HalfWid : -HalfWid)); }
		if (!bReady) { VertVel = 0.f; SetActorLocationAndRotation(Pos, R); return; }
	}
	// quattro angoli, ognuno la media di due punti (davanti/dietro piu' vicino al centro): i gradini dei voxel si sentono meno
	float G[4];
	int32 Hits = 0;
	for (int32 i = 0; i < 4; ++i)
	{
		const float Sx = (i < 2) ? 1.f : -1.f, Sy = (i % 2) ? 1.f : -1.f;
		float Sum = 0.f;
		for (const float Along : { 0.8f, 0.45f })
		{
			const FVector C = Pos + Fwd * Sx * HalfLen * Along + Right * Sy * HalfWid * 0.85f;
			bool bHit = false;
			Sum += GroundAt(C, From, bHit);
			Hits += bHit ? 1 : 0;
		}
		G[i] = Sum * 0.5f;
	}
	if (Hits == 0)
	{
		// il terreno sotto non c'e' ancora (non generato): aspetta, non cadere nel vuoto
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if (!W || !W->IsAreaReady(Pos, 1)) { SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f)); return; }
	}
	const float Front = (G[0] + G[1]) * 0.5f, Rear = (G[2] + G[3]) * 0.5f;
	const float Left = (G[0] + G[2]) * 0.5f, RightZ = (G[1] + G[3]) * 0.5f;
	// le ruote poggiano sui punti piu' alti: niente sprofondare in un buco di un blocco
	const float Target = FMath::Max((Front + Rear) * 0.5f, FMath::Max(FMath::Max(G[0], G[1]), FMath::Max(G[2], G[3])) - StepUp * 0.6f);
	const float OldZ = Pos.Z;
	if (Pos.Z > Target + 8.f || VertVel > 50.f)
	{
		// in aria: cade (e vola dai dossi, se andava forte)
		const auto Fall = EyeTerra::AirStep(VertVel,Dt,8500.0,EyeTerra::GravityAt(Pos.X));
		VertVel = float(Fall.Speed);
		Pos.Z += Fall.DeltaZ;
		if (Pos.Z <= Target)
		{
			if (VertVel < -500.f)
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("land"), Pos, FMath::Min(1.f, -VertVel / 1500.f), 0.6f, 3000.f); }
				AEyeSurvivor::Shake(this, Pos, FMath::Min(0.8f, -VertVel / 2000.f), 1500.f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos, 4, 60.f, FLinearColor(0.3f, 0.27f, 0.23f), 1.5f, 40.f); }
			}
			Pos.Z = Target;
			VertVel = 0.f;
			bGrounded = true;
		}
		else
		{
			bGrounded = false;
		}
	}
	else
	{
		Pos.Z = FMath::FInterpTo(Pos.Z, Target, Dt, 16.f);
		// la velocita' in salita resta: dalla cresta di un dosso, se vai forte, si salta
		VertVel = FMath::Clamp((Pos.Z - OldZ) / FMath::Max(Dt, 0.001f), -200.f, 900.f) * (FMath::Abs(Speed) > 1200.f ? 0.8f : 0.f);
		bGrounded = true;
	}
	if (Hits > 0 && bGrounded)
	{
		const float WantPitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front - Rear, HalfLen * 1.25f)), -28.f, 28.f);
		const float WantRoll = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Left - RightZ, HalfWid * 1.7f)), -20.f, 20.f);
		Pitch = FMath::FInterpTo(Pitch, WantPitch, Dt, 9.f);
		Roll = FMath::FInterpTo(Roll, WantRoll, Dt, 9.f);
	}
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	AnimateSuspension(Dt);
	if (AEyeSurvivor* P = Driver.Get())
	{
		const bool bTurretSeat = (Kind == EEyeVehicleKind::Tank || Kind == EEyeVehicleKind::Mech) && Turret;
		const USceneComponent* Frame = bTurretSeat ? Turret.Get() : Body.Get();
		const FVector SeatLocal = (Kind == EEyeVehicleKind::Tank) ? FVector(-40.f, 0.f, Robot.Parts.Num() > 0 ? 168.f : 118.f) : (Kind == EEyeVehicleKind::Mech ? FVector(125.f, 0.f, 270.f) : Seat);   // (Claude di Simo) il gundam: gli occhi della testa (da fuori: ChaseEye)
		FVector Eye = Frame->GetComponentTransform().TransformPosition(SeatLocal);
		if (IsLand() && Rig) { FTransform Fr; FVector E; uint8 K = 0; if (LandSeat(0, Fr, E, K)) { Eye = Fr.TransformPosition(E); } }
		P->Teleport(Eye - FVector(0.f, 0.f, P->GetEyeHeight()));
	}
}

void AEyeVehicle::FireCannon()
{
	AEyeSurvivor* P = Driver.Get();
	if (!P) { return; }
	FireCannonDir(AimDir(P), P);
}

void AEyeVehicle::FireCannonDir(const FVector& Dir, AActor* Who)
{
	if (IsLand() && Rig)
	{
		const int32 St = SeatOf(Who);
		if (St >= 2) { SideFire(St, Dir, Who); return; }
		if (IsLight()) { LightFire(Dir, Who); return; }
		GunBite = 1.f;
	}
	if (bBig) { const int32 St = SeatOf(Who); if (St >= 1) { SideFire(St, Dir, Who); } else { BigFire(false, Dir, Who); } return; }
	if (IsNaval()) { NavalFire(false, Dir, Who); return; }
	if (Reload > 0.f || !Turret) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* P = Driver.Get();
	if (!W) { return; }
	const bool bMechGun = Kind == EEyeVehicleKind::Mech;
	ShotAt[0] = GetWorld()->GetTimeSeconds();
	Reload = bMechGun ? ((P || Cast<AEyeSurvivor>(Who)) ? 1.2f : 3.f) : ((P || Cast<AEyeSurvivor>(Who)) ? 2.2f : 6.f);
	++Net.Shots;
	SeenShots = Net.Shots;
	FVector Muzzle = GetMuzzle();
	FIntVector V;
	FVector HP, HN;
	float HD = 0.f;
	FVector Impact = Muzzle + Dir * 9000.f;
	if (W->Raycast(Muzzle, Dir, 9000.f, V, HP, HN, HD)) { Impact = HP; }
	// chi e' sulla linea di tiro (piu' vicino del muro) prende il colpo in pieno
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) { continue; }
		const FVector C = It->GetCenter();
		const float T = FVector::DotProduct(C - Muzzle, Dir);
		if (T > 0.f && T < FVector::Dist(Muzzle, Impact) && FVector::Dist(Muzzle + Dir * T, C) < 90.f) { Impact = Muzzle + Dir * T; break; }
	}
	if (FVector Skin; EyeCityShield::Shot(this, Muzzle, Impact, SideNow(), Skin)) { Impact = Skin; EyeCityShield::Touch(this, Skin, P, TEXT("I COLPI")); }   // (Claude di Manu) lo scudo della citta'
	const int32 GunSide = EyeTeam::IsFaction(ArmyTeam) ? (int32)ArmyTeam - (int32)EyeTeam::FactionFirst : (int32)MechFaction;
	const uint8 ShellHit = EyeImpact::VehicleHit(GunSide, EyeImpact::Shell);   // (Claude di Simo) acciaio, luce o acido, secondo la fazione
	EyeImpact::FScope Blow(ShellHit, EyeImpact::VehicleForce(ShellHit, bMechGun ? 190.f : 160.f));
	const FName GunVoice = EyeImpact::VehicleShot(bMechGun ? TEXT("vei_gundam") : TEXT("vei_carro"), GunSide);
	W->Detonate(Impact, bMechGun ? 380.f : 320.f, P ? (bMechGun ? 190.f : 160.f) : 70.f, Who ? Who : this);
	if (bMechGun)
	{
		// il colpo del gundam: una scia di luce del colore della fazione fino al bersaglio
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { for (int32 i = 1; i <= 6; ++i) { FX->Flash(FMath::Lerp(Muzzle, Impact, i / 6.f), EyeConquest::SideColor(MechFaction), 8.f, 900.f, 0.12f); } }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(Muzzle, FLinearColor(1.f, 0.65f, 0.3f), 200000.f, 2500.f, 0.08f);
		FX->Fireball(Muzzle, 80.f);
		FX->Smoke(Muzzle, 8, 90.f, FLinearColor(0.35f, 0.33f, 0.3f), 2.5f, 40.f);
		FX->Smoke(Pos, 6, 120.f, FLinearColor(0.3f, 0.27f, 0.23f), 2.f, 30.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		if (P) { S->Play2D(GunVoice, 1.f); }
		else { S->Play(GunVoice, Muzzle, 1.f, FMath::FRandRange(0.95f, 1.03f), 30000.f); }
	}
	AEyeSurvivor::Shake(this, Muzzle, 0.9f, 3000.f);
	// (Claude di Manu) il rinculo: la canna arretra e lo scafo si impenna dalla parte opposta al colpo, poi si riassesta sulle sospensioni
	GunBackV += bMechGun ? 0.f : 1150.f;
	const float ShotYaw = FMath::DegreesToRadians(TurretYaw), Push = bMechGun ? 25.f : 78.f;
	LoadPitchRate += Push * FMath::Cos(ShotYaw); LoadRollRate -= Push * 0.8f * FMath::Sin(ShotYaw);
}

void AEyeVehicle::RunOver(float Dt)
{
	RunTimer -= Dt;
	if (RunTimer > 0.f || FMath::Abs(Speed) < 350.f) { return; }
	RunTimer = 0.1f;
	const FVector Fwd = GetActorForwardVector();
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsAlly()) { continue; }
		const FVector L = GetActorTransform().InverseTransformPosition(It->GetActorLocation());
		if (FMath::Abs(L.X) < HalfLen + 30.f && FMath::Abs(L.Y) < HalfWid + 20.f && L.Z > -80.f && L.Z < 220.f)
		{
			// (Claude di Simo) travolto: vola davanti al muso, quanto si andava forte
			EyeImpact::FScope Blow(EyeImpact::Ram, FMath::Abs(Speed) / 800.f, Fwd * FMath::Sign(Speed));
			It->TakeDamage(FMath::Abs(Speed) * (Kind == EEyeVehicleKind::Tank ? 0.25f : 0.07f), FDamageEvent(), Driver.IsValid() ? Driver->GetController() : nullptr, this);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(It->GetCenter(), Fwd, 10, FLinearColor(0.6f, 0.04f, 0.03f), 600.f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_flesh"), It->GetCenter(), 0.9f, 0.8f, 3000.f); }
			if (Kind != EEyeVehicleKind::Tank) { Speed *= 0.85f; }
		}
	}
	// (Claude di Simo) INVESTIRE LA GENTE: anche i civili per strada vengono travolti
	if (AEyeCitizens* Cit = AEyeCitizens::Get(this))
	{
		EyeImpact::FScope Blow(EyeImpact::Ram, FMath::Abs(Speed) / 800.f, Fwd * FMath::Sign(Speed));
		const int32 N = Cit->RunOver(GetActorTransform(), HalfLen, HalfWid, Fwd * FMath::Sign(Speed));
		if (N > 0)
		{
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_flesh"), GetActorLocation() + Fwd * HalfLen, 0.9f, 0.8f, 3000.f); }
			AEyeSurvivor::Shake(this, GetActorLocation(), 0.15f, 1200.f);
			if (Kind != EEyeVehicleKind::Tank) { Speed *= 0.92f; }
		}
	}
}

// ----------------------------------------------------------------------
// Vita, rottame, urti con chi e cosa sta in giro
// ----------------------------------------------------------------------
bool AEyeVehicle::bPassing = false;

float AEyeVehicle::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (Damage <= 0.f || DamageCauser == this) { return 0.f; }
	// la vita del veicolo la tiene chi ospita
	if (const AEyeSurvivor* By = Cast<AEyeSurvivor>(DamageCauser); By && EyeImpact::Now().Hit != EyeImpact::Mend) { Damage *= FEyeClassWork::Hit(const_cast<AEyeSurvivor*>(By), this, Damage); }
	if (EyeNet::ForwardHit(this, Damage, Event, DamageCauser)) { return Damage; }
	if (const AEyeSurvivor* A = Cast<AEyeSurvivor>(DamageCauser)) { HitSide = FMath::Clamp((int32)A->GetFaction(), 0, 2); } else if (const AEyeVehicle* A2 = Cast<AEyeVehicle>(DamageCauser)) { HitSide = A2->SideNow(); }
	if (EyeImpact::Now().Hit == EyeImpact::Mend)
	{
		// (Claude di Simo) riparato: torna la vita e si spengono le zone ferite sulla sagoma
		if (bWrecked) { return 0.f; }
		Health = FMath::Min(MaxHealth, Health + Damage);
		for (float& Z : Zone) { Z = FMath::Max(0.f, Z - Damage); }
		return 0.f;
	}
	if (bWrecked)
	{
		// (Claude di Manu) il relitto si puo' ancora sparare: si consuma cubo per cubo
		if (Event.IsOfType(FPointDamageEvent::ClassID)) { Carve(static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint, FMath::Clamp(Damage * 0.7f, 14.f, 110.f)); }
		else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { Carve(static_cast<const FRadialDamageEvent&>(Event).Origin, FMath::Clamp(Damage * 1.2f, 40.f, 160.f)); }
		return 0.f;
	}
	// (Claude di Simo) i danni per tipo: sulla corazza le pallottole rimbalzano, razzi, scosse e acido mordono (jeep e auto: lamiera)
	if (EyeImpact::Now().Hit != EyeImpact::None)
	{
		const float Bite = EyeImpact::Style(EyeImpact::Now().Hit).Armor;
		const bool bPlate = Kind == EEyeVehicleKind::Tank || Kind == EEyeVehicleKind::Mech || Kind == EEyeVehicleKind::Gunship || IsSub();
		Damage *= bPlate ? Bite : FMath::Lerp(1.f, Bite, 0.4f);
	}
	Health -= Damage;
	FVector At = Pos + FVector(0, 0, 120.f);
	FVector Dir = FVector::UpVector;
	{
		// (Claude di Simo) dove ha fatto male (la sagoma dell'HUD); senza un punto: dappertutto
		FVector ZAt = FVector::ZeroVector;
		if (Event.IsOfType(FPointDamageEvent::ClassID)) { ZAt = static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint; }
		else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { ZAt = static_cast<const FRadialDamageEvent&>(Event).Origin; }
		if (!ZAt.IsNearlyZero()) { Health += Damage; AddZone(ZAt, Damage); Health -= Damage; }
	}
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PE = static_cast<const FPointDamageEvent&>(Event);
		Dir = -PE.ShotDirection;
		if (!PE.HitInfo.ImpactPoint.IsNearlyZero()) { At = PE.HitInfo.ImpactPoint; }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, Dir, FMath::Clamp(FMath::RoundToInt(Damage / 6.f), 4, 24), FLinearColor(1.f, 0.75f, 0.35f), 700.f); }
	// i blocchi della carrozzeria saltano dove colpisci
	if (Event.IsOfType(FPointDamageEvent::ClassID) || Event.IsOfType(FRadialDamageEvent::ClassID)) { EyeBlocks::BlastActor(this, At, FMath::Clamp(Damage * 0.5f, 9.f, 70.f)); Carve(At, FMath::Clamp(Damage * 0.5f, 9.f, 70.f)); }
	if (Robot.Parts.Num() > 0) { EyeRobot::Hit(Robot, At, Event.IsOfType(FRadialDamageEvent::ClassID) ? 400.f : 120.f, Damage / 40.f); }   // (Claude di Simo) ali, anelli, zampe, armi
	if (Kind == EEyeVehicleKind::Mech)   // (Claude di Simo) col poco di vita gli saltano il braccio sinistro e poi la testa
	{
		const float Fr = Health / FMath::Max(1.f, MaxHealth);
		if (Fr < 0.5f) { EyeRobot::Break(Robot, MechCut[0], true); }
		if (Fr < 0.3f) { EyeRobot::Break(Robot, MechCut[1], true); }
		if (Fr < 0.15f) { EyeRobot::Break(Robot, MechCut[2], true); }
		// (Claude di Manu) le gambe hanno la loro vita: spezzata una, il gundam cade (AnimateMech)
		const FVector L = GetActorTransform().InverseTransformPosition(At);
		if (L.Z < 440.f && At != Pos + FVector(0, 0, 120.f))
		{
			const bool bWide = Event.IsOfType(FRadialDamageEvent::ClassID);
			for (int32 s = 0; s < 2; ++s)
			{
				if (!bWide && (L.Y < 0.f) != (s == 0)) { continue; }
				MechLegHit[s] += Damage * (bWide ? 0.6f : 1.f);
				if (MechLegHit[s] < MaxHealth * 0.22f || MechFallen()) { continue; }
				for (int32 k = L.Z > 230.f ? 0 : 1; k < 3; ++k) { EyeRobot::Break(Robot, MechLegPart[s][k], true); }
			}
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(Damage > 60.f ? TEXT("hit_corazza") : TEXT("impact_metal"), At, FMath::Clamp(Damage / 60.f, 0.3f, 1.f), FMath::FRandRange(0.9f, 1.08f), 3500.f); }
	// a chi guida arriva poco: la jeep e' aperta, l'auto ha le lamiere, il carro la corazza
	if (AEyeSurvivor* P = Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get())
	{
		const float Share = Kind == EEyeVehicleKind::Jeep ? 0.12f : (Kind == EEyeVehicleKind::Sedan || IsBoat() ? 0.05f : 0.f);
		if (Share > 0.f)
		{
			bPassing = true;
			P->TakeDamage(Damage * Share, Event, EventInstigator, DamageCauser);
			bPassing = false;
		}
		AEyeSurvivor::Shake(this, At, FMath::Clamp(Damage / 150.f, 0.05f, 0.5f), 800.f);
	}
	if (Health <= 0.f) { Wreck(); }
	return Damage;
}

void AEyeVehicle::Wreck()
{
	if (bWrecked) { return; }
	bWrecked = true;
	for (int32 i = 0; i < Robot.Parts.Num(); ++i) { if (Kind == EEyeVehicleKind::Mech || Robot.Parts[i].MaxHP < 1e8f) { EyeRobot::Break(Robot, i, true); } }   // (Claude di Simo) i pezzi dei disegni saltano (il carro resta, bruciato)
	Health = 0.f;
	Speed = 0.f;
	AEyeSurvivor* P = Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get();
	Exit();
	NetDriverPawn = nullptr;
	if (P)
	{
		// sbalzato fuori: fa male, ma si sopravvive
		bPassing = true;
		P->TakeDamage(Kind == EEyeVehicleKind::Tank || Kind == EEyeVehicleKind::Mech ? 15.f : 25.f, FDamageEvent(), nullptr, this);
		bPassing = false;
	}
	WreckLook();
	EyeImpact::FScope Boom(EyeImpact::Blast, 1.1f);
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(Pos + FVector(0, 0, 100.f), Kind == EEyeVehicleKind::Tank ? 260.f : 200.f, 35.f, this); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(Pos + FVector(0, 0, 120.f), FLinearColor(0.05f, 0.04f, 0.035f), 30, FVector(0, 0, 500.f), 900.f, 25.f); }
	if (Kind == EEyeVehicleKind::Tank) { if (AEyeTerraFX* FX2 = AEyeTerraFX::Get(this)) { for (int32 i = 0; i < 3; ++i) { FX2->Fireball(Pos + FVector(0, 0, 150.f) + FMath::VRand() * 150.f, 420.f); } } }   // (Claude di Simo) il carro salta in aria
	if (Kind == EEyeVehicleKind::Mech)
	{
		// (Claude di Manu) il gundam crolla: esplosioni su tutto il corpo
		if (AEyeTerraFX* FX2 = AEyeTerraFX::Get(this)) { for (int32 i = 0; i < 6; ++i) { FX2->Fireball(Pos + FVector(0, 0, 150.f + i * 110.f) + FMath::VRand() * 120.f, 380.f); } }
		AEyeSurvivor::Shake(this, Pos, 1.f, 9000.f);
	}
	SmokeTimer = 0.f;
	SetActorTickInterval(0.f);
}

bool AEyeVehicle::ActorBlocks(const FVector& NextPos, FVector& At, AActor*& Who) const
{
	Who = nullptr;
	const FTransform T(FRotator(0.f, Yaw, 0.f), NextPos);
	auto Inside = [&](const FVector& WP, float R, float ZLo, float ZHi)
	{
		const FVector L = T.InverseTransformPosition(WP);
		return FMath::Abs(L.X) < HalfLen + R && FMath::Abs(L.Y) < HalfWid + R && L.Z > ZLo && L.Z < ZHi;
	};
	auto Ahead = [&](const FVector& WP)
	{
		// solo cio' che sta dalla parte verso cui si va (cosi' ci si stacca, una volta fermi)
		const FVector L = FTransform(FRotator(0.f, Yaw, 0.f), Pos).InverseTransformPosition(WP);
		return Speed >= 0.f ? L.X > 0.f : L.X < 0.f;
	};
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) { continue; }
		const FVector C = It->GetActorLocation();
		if (FVector::DistSquared2D(C, NextPos) > FMath::Square(HalfLen + 400.f)) { continue; }
		if (Inside(C, 35.f, -150.f, 260.f) && Ahead(C)) { At = It->GetCenter(); Who = *It; return true; }
	}
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->Carrier) { continue; }
		const AEyeVehicle* O = *It;
		if (FVector::DistSquared2D(O->Pos, NextPos) > FMath::Square(HalfLen + O->HalfLen + 100.f)) { continue; }
		// i quattro angoli e il centro dell'altro dentro di noi, o il nostro muso dentro l'altro
		if ((IsNaval() || O->IsNaval()) && (O->Pos.Z + O->BodyLow() > NextPos.Z + BodyTop() || O->Pos.Z + O->BodyTop() < NextPos.Z + BodyLow())) { continue; }   // uno passa sopra, l'altro sotto
		const FTransform OT(FRotator(0.f, O->Yaw, 0.f), O->Pos);
		bool bHit = Inside(O->Pos, 0.f, -200.f, 300.f);
		for (int32 i = 0; i < 4 && !bHit; ++i)
		{
			const FVector Cn = OT.TransformPosition(FVector((i < 2 ? 1.f : -1.f) * O->HalfLen, (i % 2 ? 1.f : -1.f) * O->HalfWid, 50.f));
			bHit = Inside(Cn, 0.f, -200.f, 300.f);
		}
		for (int32 i = 0; i < 4 && !bHit; ++i)
		{
			const FVector Cn = T.TransformPosition(FVector((i < 2 ? 1.f : -1.f) * HalfLen, (i % 2 ? 1.f : -1.f) * HalfWid, 50.f));
			const FVector L = OT.InverseTransformPosition(Cn);
			bHit = FMath::Abs(L.X) < O->HalfLen && FMath::Abs(L.Y) < O->HalfWid && FMath::Abs(L.Z) < 250.f;
		}
		if (bHit && Ahead(O->Pos)) { At = (O->Pos + NextPos) * 0.5f + FVector(0, 0, 80.f); Who = It->bWrecked ? nullptr : const_cast<AEyeVehicle*>(O); return true; }
	}
	if (AEyeConvoyCart* Q = AEyeConvoyCart::Touching(this, T, HalfLen, HalfWid, this)) { if (Ahead(Q->GetActorLocation())) { At = Q->GetActorLocation() + FVector(0, 0, 80.f); return true; } }   // (Claude di Manu) i rimorchi dei convogli
	if (const AEyeTerraBase* Base = AEyeTerraBase::Get(this))
	{
		for (const FEyeBaseObject& O : Base->GetObjects())
		{
			if (FVector::DistSquared2D(O.Pos, NextPos) > FMath::Square(HalfLen + 300.f)) { continue; }
			if (Inside(O.Pos, 55.f, -150.f, 260.f) && Ahead(O.Pos)) { At = O.Pos + FVector(0, 0, 60.f); return true; }
		}
	}
	return false;
}

bool AEyeVehicle::PushOut(const UObject* Ctx, FVector& Feet, float Radius, const AEyeVehicle* Ignore)
{
	const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return false; }
	bool bPushed = AEyeConvoyCart::PushOut(Ctx, Feet, Radius);   // (Claude di Manu) e i rimorchi dei convogli
	for (TActorIterator<AEyeVehicle> It(World); It; ++It)
	{
		const AEyeVehicle* V = *It;
		if (V == Ignore || V->Driver.Get() == Ctx) { continue; }
		FTransform Cars[5]; FVector Half[5];
		for (int32 c = V->SolidBoxes(Cars, Half) - 1; c >= 0; --c)   // i vagoni e gli anelli in fila
		{
			FVector Q = Cars[c].InverseTransformPosition(Feet);
			const double QX = Half[c].X + Radius - FMath::Abs(Q.X), QY = Half[c].Y + Radius - FMath::Abs(Q.Y);
			if (QX <= 0.0 || QY <= 0.0 || Q.Z < -100.0 || Q.Z > Half[c].Z - 20.0) { continue; }
			if (QX < QY) { Q.X += FMath::Sign(Q.X == 0.0 ? 1.0 : Q.X) * (QX + 1.0); } else { Q.Y += FMath::Sign(Q.Y == 0.0 ? 1.0 : Q.Y) * (QY + 1.0); }
			const FVector Out = Cars[c].TransformPosition(Q);
			Feet.X = Out.X; Feet.Y = Out.Y;
			bPushed = true;
		}
		if (V->Carrier) { continue; }
		if (FVector::DistSquared2D(V->Pos, Feet) > FMath::Square(V->HalfLen + Radius + 50.f)) { continue; }
		const FTransform T(FRotator(0.f, V->Yaw, 0.f), V->Pos);
		FVector L = T.InverseTransformPosition(Feet);
		const float Top = V->Kind == EEyeVehicleKind::Mech || V->IsGunship() || V->IsNaval() ? V->BodyTop() : (V->Rig ? V->LandTop() : (V->Kind == EEyeVehicleKind::Tank ? 260.f : 170.f));
		if (L.Z < -100.f || L.Z > Top - 20.f) { continue; }   // sopra il tetto ci si puo' stare
		const float EX = V->HalfLen + Radius, EY = V->HalfWid + Radius;
		if (FMath::Abs(L.X) >= EX || FMath::Abs(L.Y) >= EY) { continue; }
		// fuori dal lato piu' vicino
		const float DX = EX - FMath::Abs(L.X), DY = EY - FMath::Abs(L.Y);
		if (DX < DY) { L.X = FMath::Sign(L.X == 0.f ? 1.f : L.X) * (EX + 1.f); }
		else { L.Y = FMath::Sign(L.Y == 0.f ? 1.f : L.Y) * (EY + 1.f); }
		const FVector Out = T.TransformPosition(L);
		Feet.X = Out.X;
		Feet.Y = Out.Y;
		bPushed = true;
	}
	return bPushed;
}

// ======================================================================
// Rete: lo comanda chi guida; fermo, chi ospita. Gli altri lo seguono.
// ======================================================================
void AEyeVehicle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEyeVehicle, Kind);
	DOREPLIFETIME(AEyeVehicle, Arrive);
	DOREPLIFETIME(AEyeVehicle, MechFaction);
	DOREPLIFETIME(AEyeVehicle, bBig);
	DOREPLIFETIME(AEyeVehicle, Carrier);
	DOREPLIFETIME(AEyeVehicle, CarrySlot);
	DOREPLIFETIME(AEyeVehicle, RobotGone);
	DOREPLIFETIME(AEyeVehicle, Net);
	DOREPLIFETIME(AEyeVehicle, NetDriverPawn);
	DOREPLIFETIME(AEyeVehicle, NetPassengers);
	DOREPLIFETIME(AEyeVehicle, Health);
	DOREPLIFETIME(AEyeVehicle, bWrecked);
	DOREPLIFETIME(AEyeVehicle, NetArmyTeam);
	DOREPLIFETIME(AEyeVehicle, NetArmyTint);
}

void AEyeVehicle::BeginPlay()
{
	Super::BeginPlay();
	// chi entra: il veicolo arriva dalla rete e si costruisce qui (il tipo e' gia' arrivato)
	if (!HasAuthority() && !bBuilt)
	{
		Pos = Net.Pos.IsZero() ? GetActorLocation() : FVector(Net.Pos);
		Yaw = Net.Pos.IsZero() ? GetActorRotation().Yaw : Net.Yaw;
		Build();
		EyeBlocks::BlockifyActor(this, BlockRes(), true);
		bBuilt = true;
		SeenShots = Net.Shots;
		SeenShots2 = Net.Shots2;
		if (NetArmyTeam != 0 && !bArmyPainted) { bArmy = true; ArmyTeam = NetArmyTeam; PaintArmy(NetArmyTint); }
		if (bWrecked) { WreckLook(); }
	}
}

bool AEyeVehicle::IsDrivenLocally() const
{
	const AEyeSurvivor* P = Driver.Get();
	return P && P->IsLocallyControlled();
}

bool AEyeVehicle::IsSimulating() const
{
	if (Driver.IsValid()) { return true; }
	return HasAuthority() && !NetDriverPawn;
}

int32 AEyeVehicle::SideNow() const
{
	const AEyeSurvivor* By = Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get();
	if (By) { return (int32)By->GetFaction(); }
	return EyeTeam::IsFaction(ArmyTeam) ? (int32)ArmyTeam - (int32)EyeTeam::FactionFirst : (int32)MechFaction;
}

void AEyeVehicle::ServerSetDriver(AEyeSurvivor* S, AController* By)
{
	if (bWrecked) { return; }
	if (S)
	{
		if (!MayUse(S)) { return; }
		if (NetDriverPawn && NetDriverPawn != S) { return; }
		// se lo guidavo io (chi ospita) non lo puo' prendere un altro
		if (Driver.IsValid() && Driver.Get() != S) { return; }
		NetDriverPawn = S;
		SetActorTickInterval(0.f);
	}
	else if (By && NetDriverPawn && NetDriverPawn->GetController() == By)
	{
		NetDriverPawn = nullptr;
		Speed = Net.Speed;
	}
}

void AEyeVehicle::ReceiveState(const FEyeNetVehicle& S)
{
	Net = S;
}

void AEyeVehicle::SendNet(float Dt)
{
	Net.Pos = Pos;
	Net.Yaw = Yaw;
	Net.Pitch = Pitch;
	Net.Roll = Roll;
	Net.Speed = Speed;
	Net.Steer = IsGunship() || IsNaval() ? GunPitch : Steer;   // la cannoniera non ha ruote: qui viaggia l'alzo della mitragliera
	Net.TurretYaw = TurretYaw;
	if (HasAuthority()) { return; }   // chi ospita: Net viaggia da solo
	NetClock -= Dt;
	if (NetClock > 0.f) { return; }
	NetClock = 0.05f;
	if (AEyeTerraController* PC = EyeNet::LocalController(this))
	{
		PC->Server_VehicleState(this, Net);
	}
}

void AEyeVehicle::FollowNet(float Dt)
{
	if (NetDriverPawn && PrimaryActorTick.TickInterval > 0.f) { SetActorTickInterval(0.f); }
	if (Net.Pos.IsZero()) { return; }
	const float PrevYaw = Yaw;
	const FVector Target = Net.Pos;
	Pos = FVector::Dist(Pos, Target) > 1500.f ? Target : FMath::VInterpTo(Pos, Target, Dt, 12.f);
	Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(Net.Yaw - Yaw), Dt, 12.f);
	Pitch = FMath::FInterpTo(Pitch, Net.Pitch, Dt, 10.f);
	Roll = FMath::FInterpTo(Roll, Net.Roll, Dt, 10.f);
	Speed = Net.Speed;
	Steer = Net.Steer;
	TurretYaw = FMath::FInterpTo(TurretYaw, TurretYaw + FRotator::NormalizeAxis(Net.TurretYaw - TurretYaw), Dt, 10.f);
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	if (IsNaval())
	{
		if (Body) { Body->SetRelativeRotation(FRotator(Pitch, 0.f, Roll)); }
		if (Turret) { Turret->SetRelativeRotation(FRotator(Net.Steer, TurretYaw, 0.f)); }
		FollowShots();
		NavalWake(Dt);
		if (IsSub() && Fz() == 0 && Robot.Parts.IsValidIndex(1)) { Robot.Parts[1].Phase += Speed / 90.f * Dt; }
		TickLook(Dt);
		if (!bWrecked && (HasDriver() || (IsPirate() && CrewAlive() > 0))) { NavalNoise(Dt, 1.f); }
		for (USpotLightComponent* L : Headlights) { if (L) { L->SetIntensity(HasDriver() && GetDepth() > 60.f ? 160000.f : 0.f); } }
		return;
	}
	AnimateSuspension(Dt);
	if (Turret) { Turret->SetRelativeRotation(FRotator(IsGunship() ? Net.Steer : 0.f, TurretYaw, 0.f)); }
	if (Kind==EEyeVehicleKind::Tank) { TrackTravel += FMath::DegreesToRadians(FRotator::NormalizeAxis(Yaw-PrevYaw))*HalfWid; }
	// le ruote girano con la velocita'
	Spin += Speed * Dt;
	for (FWheel& Wh : Wheels)
	{
		if (!Wh.Spin) { continue; }
		const float Track = Kind==EEyeVehicleKind::Tank && Wh.Pivot ? (Wh.Pivot->GetRelativeLocation().Y>0.f ? -TrackTravel : TrackTravel) : 0.f;
		Wh.Spin->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees((Spin+Track)/Wh.Radius),0.f,0.f));
		if (Wh.bFront && Wh.Pivot) { Wh.Pivot->SetRelativeRotation(FRotator(0.f, Steer, 0.f)); }
	}
	// un colpo di cannone di chi guida
	if (Net.Shots != SeenShots)
	{
		SeenShots = Net.Shots;
		ShotAt[0] = GetWorld()->GetTimeSeconds();
		if (IsGunship())
		{
			// la raffica della cannoniera di un altro: lampo e scia (le esplosioni arrivano dalla rete)
			if (Turret)
			{
				const FVector M = Turret->GetComponentTransform().TransformPosition(FVector(235.f, 0.f, -34.f));
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(M, EyeConquest::SideColor(MechFaction), 10.f, 700.f, 0.05f); FX->Tracer(M, M + Turret->GetForwardVector() * 12000.f, EyeConquest::SideColor(MechFaction), 45000.f, 6.f); }
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::VehicleShot(TEXT("vei_mitragliera"), MechFaction), M, 0.6f, FMath::FRandRange(0.97f, 1.04f), 12000.f); }
			}
		}
		else if (Turret) { CannonFX(GetMuzzle()); }
	}
	if (Kind == EEyeVehicleKind::Mech) { AnimateMech(Dt); } else if (Robot.Parts.Num() > 0) { TickLook(Dt); }
	if (bWrecked && Health <= 0.f)
	{
		SmokeTimer -= Dt;
		if (SmokeTimer <= 0.f)
		{
			SmokeTimer = 0.35f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos + FVector(0, 0, 140.f), 3, 130.f, FLinearColor(0.03f, 0.03f, 0.03f), 6.f, 160.f); }
		}
	}
}

void AEyeVehicle::CannonFX(const FVector& Muzzle)
{
	if (IsLight())   // la raffica del veloce: un lampo e il suo colpo, niente palla di fuoco
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Muzzle, EyeConquest::SideColor(Fz()), 14.f, 800.f, 0.06f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::VehicleShot(TEXT("vei_mitragliera"), Fz()), Muzzle, 0.6f, 1.f, 14000.f); }
		return;
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(Muzzle, FLinearColor(1.f, 0.65f, 0.3f), 200000.f, 2500.f, 0.08f);
		FX->Fireball(Muzzle, 80.f);
		FX->Smoke(Muzzle, 8, 90.f, FLinearColor(0.35f, 0.33f, 0.3f), 2.5f, 40.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::VehicleShot(Kind == EEyeVehicleKind::Mech ? TEXT("vei_gundam") : TEXT("vei_carro"), EyeTeam::IsFaction(ArmyTeam) ? (int32)ArmyTeam - (int32)EyeTeam::FactionFirst : (int32)MechFaction), Muzzle, 1.f, 1.f, 30000.f); }
}

void AEyeVehicle::Carve(const FVector& At, float Radius)
{
	if (At.IsNearlyZero()) { return; }
	if (HasAuthority() && EyeNet::IsNet(this)) { Multicast_Carve(GetActorTransform().InverseTransformPosition(At), Radius); return; }
	Multicast_Carve_Implementation(GetActorTransform().InverseTransformPosition(At), Radius);
}

void AEyeVehicle::Multicast_Carve_Implementation(FVector_NetQuantize10 Local, float Radius)
{
	const FVector At = GetActorTransform().TransformPosition(Local);
	const int32 Got = EyeCarve::HitActor(this, At, Radius, bWrecked);
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("EyeApartLog"));
	if (bLog) { UE_LOG(LogTemp, Display, TEXT("EyeBuchi: %s, mezzo colpito, pezzi presi %d, relitto %d"), HasAuthority() ? TEXT("ospite") : TEXT("chi entra"), Got, bWrecked ? 1 : 0); }
	if (!Got || !bWrecked) { return; }
	EyeBlocks::BlastActor(this, At, Radius);
	// consumato quasi tutto: quel che resta si sbriciola e non blocca piu' nessuno
	TInlineComponentArray<UStaticMeshComponent*> All(this);
	float Left = 0.f, Was = 0.f;
	for (UStaticMeshComponent* C : All)
	{
		if (!C->GetStaticMesh() || !C->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Modelli"))) { continue; }
		const float V = C->Bounds.BoxExtent.X * C->Bounds.BoxExtent.Y * C->Bounds.BoxExtent.Z;
		Was += V;
		if (C->IsVisible()) { Left += V * (1.f - EyeCarve::Eaten(C)); }
	}
	if (Was <= 0.f || Left > Was * 0.3f || IsHidden()) { return; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(Pos + FVector(0, 0, 90.f), FLinearColor(0.07f, 0.06f, 0.055f), 34, FVector(0, 0, 320.f), 650.f, 20.f); }
	bEaten = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (HasAuthority()) { SetLifeSpan(3.f); }
}

void AEyeVehicle::WreckLook()
{
	// l'esplosione apre la carrozzeria: tre squarci, uguali per tutti (il caso viene dal posto)
	{
		FRandomStream Rnd(FMath::RoundToInt(Pos.X / 500.f) * 31 + FMath::RoundToInt(Pos.Y / 500.f));
		for (int32 i = 0; i < 3; ++i) { EyeCarve::HitActor(this, GetActorTransform().TransformPosition(FVector(Rnd.FRandRange(-0.7f, 0.7f) * HalfLen, (i & 1 ? 1.f : -1.f) * HalfWid * 0.8f, Rnd.FRandRange(60.f, 190.f))), Rnd.FRandRange(45.f, 75.f)); }
	}
	// tutto nero e bruciato, le luci spente
	TArray<UStaticMeshComponent*> Ms;
	GetComponents<UStaticMeshComponent>(Ms);
	for (UStaticMeshComponent* M : Ms)
	{
		const float V = FMath::FRandRange(0.025f, 0.06f);
		M->SetCustomPrimitiveDataVector3(0, FVector(V * 1.1f, V * 0.9f, V * 0.8f));
		M->SetCustomPrimitiveDataFloat(3, 0.f);
		M->SetCustomPrimitiveDataFloat(4, 0.95f);
	}
	for (USpotLightComponent* L : Headlights) { if (L) { L->SetVisibility(false); } }
	EyeBlocks::ScorchActor(this, 0.92f);
}

void AEyeVehicle::OnRep_Wrecked()
{
	if (!bWrecked || !bBuilt) { return; }
	// distrutto da chi ospita: qui si annerisce e chi guida viene sbalzato fuori
	// (l'esplosione vera, coi blocchi, arriva dalla rete)
	WreckLook();
	if (Driver.IsValid()) { Exit(); }
	Speed = 0.f;
}

// ----------------------------------------------------------------------
// FASE F: i carri degli eserciti
// ----------------------------------------------------------------------
void AEyeVehicle::MakeArmy(uint8 InTeam, bool bInHostile, const FVector& InGoal, const FLinearColor& Tint)
{
	bArmy = true;
	ArmyTeam = InTeam;
	bArmyHostile = bInHostile;
	ArmyGoal = InGoal;
	ArmyAimYaw = Yaw;
	ArmyPatrol = FMath::FRandRange(0.f, 10.f);
	MaxHealth = Health = (Kind == EEyeVehicleKind::Mech) ? 2600.f : ((Kind == EEyeVehicleKind::Tank) ? 500.f : 300.f);   // (Claude di Simo) il carro degli eserciti: meno forte (era 900); (Claude di Manu) il gundam
	NetArmyTeam = InTeam;
	NetArmyTint = Tint;
	PaintArmy(Tint);
	SetActorTickInterval(0.f);
}

void AEyeVehicle::OnRep_ArmyLook()
{
	if (NetArmyTeam == 0) { return; }
	bArmy = true;
	ArmyTeam = NetArmyTeam;
	if (bBuilt && !bArmyPainted) { PaintArmy(NetArmyTint); }
}

void AEyeVehicle::PaintArmy(const FLinearColor& Tint)
{
	bArmyPainted = true;
	if (Kind == EEyeVehicleKind::Mech) { return; }   // (Claude di Manu) il gundam ha gia' i colori della sua fazione
	// la vernice dell'esercito sulle lamiere (poi di nuovo a blocchi)
	TArray<UStaticMeshComponent*> Ms;
	GetComponents<UStaticMeshComponent>(Ms);
	for (UStaticMeshComponent* M : Ms)
	{
		if (M->ComponentHasTag(TEXT("EyeNoBlock"))) { continue; }
		const TArray<float>& D = M->GetCustomPrimitiveData().Data;
		if (D.Num() < 3) { continue; }
		const FLinearColor C(D[0], D[1], D[2]);
		if (C.GetLuminance() < 0.03f) { continue; }   // le parti nere (cingoli, gomme) restano
		const FLinearColor N = FMath::Lerp(C, Tint * FMath::Max(0.25f, C.GetLuminance() * 2.2f), 0.55f);
		M->SetCustomPrimitiveDataVector3(0, FVector(N.R, N.G, N.B));
	}
	EyeBlocks::BlockifyActor(this, BlockRes(), true);
	if (EyeTeam::IsFaction(ArmyTeam)) { BuildFactionLook((int32)ArmyTeam - (int32)EyeTeam::FactionFirst); }   // (Claude di Simo) il modello della fazione
}

bool AEyeVehicle::IsArmyEnemyOf(uint8 OtherTeam, bool bOtherHostileToPlayer) const
{
	if (!bArmy || bWrecked || OtherTeam == ArmyTeam) { return false; }
	if (ArmyTeam == EyeTeam::Allies) { return bOtherHostileToPlayer; }
	if (OtherTeam == EyeTeam::Allies)
	{
		// i tuoi reclutati: nemici del carro se il carro e' di un'altra fazione (o ostile a tutti)
		if (EyeTeam::IsFaction(ArmyTeam))
		{
			const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
			return bArmyHostile && (!Me || EyeStory::SideOf(Me) != ArmyTeam - EyeTeam::FactionFirst);
		}
		return bArmyHostile;
	}
	return EyeTeam::IsFaction(OtherTeam) || OtherTeam == EyeTeam::Skulls || OtherTeam == EyeTeam::Monsters || OtherTeam == EyeTeam::Celestials;
}

void AEyeVehicle::ArmyDrive(float Dt, float& OutThr, float& OutSteer)
{
	if (bWrecked) { return; }
	ArmyThink -= Dt;
	ArmyPatrol += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (ArmyThink <= 0.f)
	{
		ArmyThink = FMath::FRandRange(0.8f, 1.4f);
		// il bersaglio: il nemico piu' vicino (anche te, se ti odia)
		AActor* Best = nullptr;
		float BestD = 9000.f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !IsArmyEnemyOf(It->GetTeam(), It->IsHostile())) { continue; }
			const float D = FVector::Dist(It->GetActorLocation(), Pos);
			if (D < BestD) { BestD = D; Best = *It; }
		}
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			if (*It == this || !It->IsArmy() || It->IsWrecked() || !IsArmyEnemyOf(It->GetArmyTeam(), It->bArmyHostile)) { continue; }
			const float D = FVector::Dist(It->Pos, Pos) * 0.8f;   // un carro nemico prima di tutto
			if (D < BestD) { BestD = D; Best = *It; }
		}
		// (Edward) GUERRA CONDIVISA: i giocatori, ognuno con la sua fazione. Il carro di una fazione spara a chi
		// non e' della sua (bArmyHostile = "ostile agli stranieri"); gli altri carri ostili a tutti i giocatori.
		TArray<AEyeSurvivor*> Players;
		EyeNet::Survivors(this, Players);
		for (AEyeSurvivor* Pl : Players)
		{
			if (!Pl || Pl->IsDead()) { continue; }
			const bool bFoe = EyeTeam::IsFaction(ArmyTeam) ? (bArmyHostile && EyeStory::SideOf(Pl) != ArmyTeam - EyeTeam::FactionFirst) : bArmyHostile;
			if (!bFoe) { continue; }
			const float D = FVector::Dist(Pl->GetActorLocation(), Pos) * 1.1f;
			if (D < BestD) { BestD = D; Best = Pl; }
		}
		ArmyTarget = Best;
	}
	AActor* T = ArmyTarget.Get();
	if (T)
	{
		const FVector TP = T->GetActorLocation() + FVector(0, 0, 90.f);
		ArmyAimYaw = (TP - Pos).Rotation().Yaw;
		const FVector Muzzle = Turret ? GetMuzzle() : Pos + FVector(0, 0, 220.f);
		const float Aligned = FMath::Abs(FRotator::NormalizeAxis(Yaw + TurretYaw - ArmyAimYaw));
		if (Reload <= 0.f && Aligned < 4.f && W)
		{
			// la linea di tiro: niente muro in mezzo (o il muro e' vicino al bersaglio)
			FVector Dir = (TP - Muzzle).GetSafeNormal();
			FIntVector V;
			FVector HP, HN;
			float HD = 0.f;
			const float Dist = FVector::Dist(TP, Muzzle);
			const bool bBlocked = W->Raycast(Muzzle, Dir, Dist, V, HP, HN, HD) && HD < Dist - 600.f;
			if (!bBlocked || FMath::FRand() < 0.15f)
			{
				// non sono cecchini: un po' di dispersione
				Dir = (Dir + FMath::VRand() * 0.025f).GetSafeNormal();
				FireCannonDir(Dir, this);
			}
		}
	}
	// la guida: verso la meta; arrivato, avanti e indietro lungo la linea (non si sta fermi sotto il tiro)
	FVector Goal = ArmyGoal;
	const FVector Side = FVector::CrossProduct((ArmyGoal - Pos).GetSafeNormal2D(), FVector::UpVector);
	ArmyBack -= Dt;
	if (!T && FVector::Dist2D(Pos, ArmyGoal) < 900.f) { OutThr = OutSteer = 0.f; return; }   // arrivato e nessuno da combattere: di guardia, fermo
	if (!T && ArmyBack > 0.f) { OutThr = -0.6f; OutSteer = 0.5f; return; }                  // contro un muro: indietro e gira
	if (FVector::Dist2D(Pos, ArmyGoal) < 900.f)
	{
		Goal = ArmyGoal + FRotator(0.f, FMath::RadiansToDegrees(ArmyPatrol * 0.15f), 0.f).Vector() * 700.f;
	}
	const FVector To = Goal - Pos;
	const float D = To.Size2D();
	const float Err = FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw);
	OutSteer = FMath::Clamp(Err / 30.f, -1.f, 1.f);
	OutThr = D > 250.f ? (FMath::Abs(Err) > 70.f ? 0.f : 0.55f) : 0.f;
	(void)Side;
}

// (Claude di Simo) I PROIETTILI COLPISCONO I VEICOLI: una scatola attorno a ognuno (la mesh non ha collisione)
AEyeVehicle* AEyeVehicle::RayHit(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist, const AActor* Ignore)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	AEyeVehicle* Best = nullptr;
	OutDist = MaxDist;
	for (TActorIterator<AEyeVehicle> It(World); It; ++It)
	{
		AEyeVehicle* V = *It;
		if (V == Ignore || V->bWrecked || V->Carrier) { continue; }
		const FTransform T(FRotator(0.f, V->Yaw, 0.f), V->Pos);
		const FVector O = T.InverseTransformPosition(Start);
		const FVector D = T.InverseTransformVector(Dir);
		const float H = V->BodyTop();
		const FVector Lo(-V->HalfLen, -V->HalfWid, V->BodyLow()), Hi(V->HalfLen, V->HalfWid, H);
		float TMin = 0.f, TMax = OutDist;
		bool bMiss = false;
		for (int32 a = 0; a < 3 && !bMiss; ++a)
		{
			if (FMath::Abs(D[a]) < 1e-6f) { if (O[a] < Lo[a] || O[a] > Hi[a]) { bMiss = true; } continue; }
			float T1 = (Lo[a] - O[a]) / D[a], T2 = (Hi[a] - O[a]) / D[a];
			if (T1 > T2) { Swap(T1, T2); }
			TMin = FMath::Max(TMin, T1);
			TMax = FMath::Min(TMax, T2);
			if (TMin > TMax) { bMiss = true; }
		}
		if (!bMiss && TMin < OutDist) { OutDist = TMin; Best = V; }
		FTransform Cars[5]; FVector Half[5];
		for (int32 c = V->SolidBoxes(Cars, Half) - 1; c >= 0; --c)
		{
			const FVector A = Cars[c].InverseTransformPosition(Start), B = Cars[c].InverseTransformVector(Dir), H2 = Half[c];
			double N = 0.0, X = OutDist;
			for (int32 a = 0; a < 3 && N <= X; ++a)
			{
				const double L2 = a == 2 ? 0.0 : -H2[a];
				if (FMath::Abs(B[a]) < 1e-6) { if (A[a] < L2 || A[a] > H2[a]) { X = -1.0; } continue; }
				const double Q1 = (L2 - A[a]) / B[a], Q2 = (H2[a] - A[a]) / B[a];
				N = FMath::Max(N, FMath::Min(Q1, Q2)); X = FMath::Min(X, FMath::Max(Q1, Q2));
			}
			if (N <= X && N < OutDist) { OutDist = (float)N; Best = V; }
		}
	}
	return Best;
}

// ----------------------------------------------------------------------
// (Claude di Manu) I GUNDAM DELLE FAZIONI: robot di blocchi alti 8 m, uno per fazione, ognuno col suo carattere
// (spunto, solo l'idea, dai robot giganti dei cartoni e dei giochi di mech; forme e nomi nostri):
//  - CICLOPE (Seguaci dell'Occhio): ferro scuro e ruggine, un solo occhio rosso, lo scudo con l'Occhio dipinto
//  - ARCANGELO (Fedeli): marmo bianco e oro, le ali, l'aureola, la spada di luce
//  - SPETTRO (Fnord): nero e verde acido, magro, gli artigli, le prese d'aria che brillano
// ----------------------------------------------------------------------
void AEyeVehicle::BuildMech()
{
	HalfLen = 170.f; HalfWid = 170.f; MaxSpeed = 750.f; Accel = 700.f; StepUp = 230.f; WheelBase = 300.f;
	MaxHealth = Health = 2600.f;
	Seat = FVector(-60.f, 0.f, 870.f);
	DoorLocal = FVector(210.f, 0.f, 60.f);
	const int32 F = MechFaction;
	const FLinearColor Glow = F == 1 ? FLinearColor(1.f, 0.78f, 0.3f) : (F == 2 ? FLinearColor(0.3f, 1.f, 0.2f) : FLinearColor(1.f, 0.12f, 0.06f));
	// (Claude di Simo) IL CORPO VERO (Tools/gundam_blender.py): un modello per pezzo, uno stile per fazione (rif. 01-03), con le
	// giunture snodate (anca, ginocchio, caviglia, spalla, gomito, collo) che AnimateMech muove come un passo vero.
	const TCHAR* FN = F == 1 ? TEXT("O") : (F == 2 ? TEXT("V") : TEXT("R"));
	auto Pivot = [this](USceneComponent* Par, const FVector& L) { USceneComponent* C = NewObject<USceneComponent>(this); C->SetupAttachment(Par); C->SetRelativeLocation(L); C->RegisterComponent(); return C; };
	auto Piece = [this, FN](USceneComponent* Par, const TCHAR* N, bool bLeft) { return EyeRobot::Add(Robot, this, Par, *FString::Printf(TEXT("GUN_%s_%s"), FN, N), FVector::ZeroVector, FRotator::ZeroRotator, 1.f, 1e9f, EyeRobot::EAnim::None, 1.f, 0.f, bLeft); };
	MechPelvis = Pivot(Body, FVector(0.f, 0.f, 440.f));
	Piece(MechPelvis, TEXT("Bacino"), false);
	for (int32 s = 0; s < 2; ++s)
	{
		const bool bL = s == 0;
		MechLeg[s] = Pivot(MechPelvis, FVector(0.f, bL ? -95.f : 95.f, -10.f));
		MechLegPart[s][0] = Piece(MechLeg[s], TEXT("Coscia"), bL);
		MechKnee[s] = Pivot(MechLeg[s], FVector(0.f, 0.f, -210.f));
		MechLegPart[s][1] = Piece(MechKnee[s], TEXT("Stinco"), bL);
		MechAnkle[s] = Pivot(MechKnee[s], FVector(0.f, 0.f, -180.f));
		MechLegPart[s][2] = Piece(MechAnkle[s], TEXT("Piede"), bL);
	}
	// IL BUSTO (gira con lo sguardo: la "torretta")
	Turret = Pivot(MechPelvis, FVector(0.f, 0.f, 40.f));
	Piece(Turret, TEXT("Busto"), false);
	MechHead = Pivot(Turret, FVector(10.f, 0.f, 235.f));
	MechCut[2] = Piece(MechHead, TEXT("Testa"), false);
	// IL BRACCIO DESTRO tiene l'arma (si alza e si abbassa con lo sguardo); il sinistro cammina
	MechGun = Pivot(Turret, FVector(0.f, 180.f, 175.f));
	MechGun->ComponentTags.Add(TEXT("Gun"));
	Piece(MechGun, TEXT("Braccio"), false);
	MechElbow[1] = Pivot(MechGun, FVector(0.f, 0.f, -150.f));
	MechElbow[1]->SetRelativeRotation(FRotator(80.f, 0.f, 0.f));
	Piece(MechElbow[1], TEXT("Avambraccio"), false);
	MechArm = Pivot(Turret, FVector(0.f, -180.f, 175.f));
	MechCut[1] = Piece(MechArm, TEXT("Braccio"), true);
	MechElbow[0] = Pivot(MechArm, FVector(0.f, 0.f, -150.f));
	MechCut[0] = Piece(MechElbow[0], TEXT("Avambraccio"), true);
	if (F == 1) { Box(MechElbow[0], FVector(30.f, 0.f, -330.f), FVector(16, 34, 300), Glow, 0.2f, 0.f, 5.f); }   // LA SPADA DI LUCE nella mano sinistra
	TurretYaw = 0.f;
	BuildRobotParts();
}

bool AEyeVehicle::MechLegGone(int32 S) const
{
	return Kind == EEyeVehicleKind::Mech && Robot.Parts.IsValidIndex(MechLegPart[S][1]) && Robot.Parts[MechLegPart[S][1]].bGone;
}

void AEyeVehicle::AnimateMech(float Dt)
{
	if (Body && !bWrecked && MechFallen())
	{
		// (Claude di Manu) SENZA UNA GAMBA CADE: si rovescia tutto dalla parte che non regge, e a terra si sfascia
		if (MechFall == 0.f)
		{
			if (AEyeSurvivor* Me = Driver.Get()) { Me->ShowMessage(TEXT("GAMBA SPEZZATA: IL GUNDAM CADE!"), 3.f, true); }
			if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(TEXT("metal_break"), Pos + FVector(0.f, 0.f, 300.f), 1.f, 0.5f, 9000.f); }
		}
		MechFall += Dt;
		Speed = 0.f;
		const float A = FMath::Min(86.f, MechFall * MechFall * 52.f), Sg = MechLegGone(0) ? -1.f : 1.f;
		const float Up = FMath::Sin(FMath::DegreesToRadians(A));
		Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Up * 130.f), FRotator(-A * 0.55f, 0.f, Sg * A * 0.85f));
		if (A >= 86.f)
		{
			AEyeSurvivor::Shake(this, Pos, 0.9f, 8000.f);
			if (HasAuthority()) { Wreck(); }
		}
	}
	EyeRobot::Tick(Robot, Dt, this);
	if (HasAuthority()) { RobotGone = EyeRobot::GoneMask(Robot); } else if (RobotGone != EyeRobot::GoneMask(Robot)) { EyeRobot::ApplyMask(Robot, RobotGone); }
	// (Claude di Simo) IL PASSO: l'anca porta avanti la gamba, il ginocchio si piega mentre la gamba torna avanti, la caviglia
	// tiene il piede piatto; il bacino scende e ondeggia sul piede che regge, il busto si piega in avanti, il braccio libero oscilla.
	MechClock += Dt;
	const float Spd = FMath::Abs(Speed);
	MechWalk = FMath::FInterpTo(MechWalk, bGrounded && Spd > 30.f ? 1.f : 0.f, Dt, 4.f);
	const float Swing = FMath::Clamp(Spd / 280.f, 0.25f, 1.f) * 28.f * MechWalk;
	const float Stride = 2.f * 390.f * FMath::Sin(FMath::DegreesToRadians(FMath::Max(Swing, 8.f)));
	const float Prev = MechStep;
	if (bGrounded) { MechStep += Speed * Dt * PI / Stride; }
	const float Ease = EyeMotion::Blend(16.f,Dt);
	auto Set = [Ease](USceneComponent* C, const FRotator& R) { if (C) { C->SetRelativeRotation(FMath::Lerp(C->GetRelativeRotation(), R, Ease)); } };
	float HipL = 0.f;
	for (int32 s = 0; s < 2; ++s)
	{
		const float Ph = MechStep + (s == 0 ? 0.f : PI);
		float Hip, Knee, Ankle;
		if (bGrounded)
		{
			const EyeMotion::FStep Foot = EyeMotion::Step(Ph);
			const float Extension = 390.f*FMath::Sin(FMath::DegreesToRadians(Swing));
			const float Contact = Extension*EyeMotion::Support(MechStep);
			const float Height = FMath::Sqrt(384.f*384.f-Contact*Contact);
			const EyeMotion::FLeg Leg = EyeMotion::Solve(Extension*Foot.Reach,Height-Foot.Lift*64.f*MechWalk,210.f,180.f);
			Hip = Leg.Hip; Knee = Leg.Knee; Ankle = Leg.Ankle;
		}
		else
		{
			Hip = s == 0 ? -10.f : -26.f; Knee = s == 0 ? -40.f : -22.f; Ankle = 18.f;   // in volo: le gambe raccolte
		}
		if (s == 0) { HipL = Hip; }
		Set(MechLeg[s], FRotator(Hip, 0.f, 0.f));
		Set(MechKnee[s], FRotator(Knee, 0.f, 0.f));
		Set(MechAnkle[s], FRotator(Ankle, 0.f, 0.f));
	}
	if (MechPelvis)
	{
		const float Contact = 390.f*FMath::Sin(FMath::DegreesToRadians(Swing))*EyeMotion::Support(MechStep);
		const float Bob = 390.f-FMath::Sqrt(384.f*384.f-Contact*Contact)-(1.f-MechWalk)*3.f*FMath::Sin(MechClock*1.6f);
		MechPelvis->SetRelativeLocation(FVector(0.f, 0.f, 440.f - Bob));
		MechPelvis->SetRelativeRotation(FRotator(0.f, 0.f, 3.f * MechWalk * FMath::Sin(MechStep)));
	}
	if (Turret)
	{
		const float Lean = bGrounded ? -7.f * MechWalk * FMath::Clamp(Speed / 400.f, -1.f, 1.f) : -14.f;
		Turret->SetRelativeRotation(FRotator(Lean + (1.f - MechWalk) * 1.2f * FMath::Sin(MechClock * 1.6f), TurretYaw, -3.f * MechWalk * FMath::Sin(MechStep)));
	}
	// il braccio sinistro: oscilla al contrario della gamba sinistra; in volo va indietro
	const float ArmP = bGrounded ? -HipL * 0.8f + (1.f - MechWalk) * 2.f * FMath::Sin(MechClock * 1.3f) : -30.f;
	Set(MechArm, FRotator(ArmP, 0.f, bGrounded ? -4.f : -14.f));
	Set(MechElbow[0], FRotator(18.f + FMath::Max(0.f, ArmP) * 0.9f, 0.f, 0.f));
	Set(MechHead, FRotator(2.5f * MechWalk * FMath::Sin(MechStep * 2.f), 0.f, 0.f));
	// i passi: il terreno trema sotto il piede che appoggia
	if (bGrounded && Spd > 60.f && FMath::Sign(FMath::Cos(Prev)) != FMath::Sign(FMath::Cos(MechStep)))
	{
		const float Side = FMath::Sin(MechStep)*Speed>0.f ? -95.f : 95.f;
		const FVector Foot = Pos + GetActorRightVector() * Side + GetActorForwardVector() * (Speed > 0.f ? 120.f : -120.f);
		AEyeSurvivor::Shake(this, Foot, 0.25f, 3500.f);
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(TEXT("land"), Foot, 0.8f, 0.45f, 5000.f); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Foot, 3, 110.f, FLinearColor(0.3f, 0.27f, 0.23f), 1.2f, 30.f); }
	}
	// in volo: i razzi dei talloni e dello zaino
	if (!bGrounded)
	{
		JetFx -= Dt;
		if (JetFx <= 0.f)
		{
			JetFx = 0.05f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
			{
				FX->Flash(Pos + FVector(0, 0, 20.f), EyeConquest::SideColor(MechFaction), 6.f, 600.f, 0.08f);
				FX->Smoke(Pos, 1, 120.f, FLinearColor(0.25f, 0.24f, 0.22f), 1.5f, -40.f);
			}
		}
	}
}

FVector AEyeVehicle::GetMuzzle() const
{
	if (bBig) { return BigMuzzle(false, BigPart(false, !GunBarrel)); }
	if (IsLand() && Rig) { return LandMuzzle(); }
	if (Kind == EEyeVehicleKind::Mech && MechGun) { return MechGun->GetComponentTransform().TransformPosition(FVector(450.f, 0.f, -172.f)); }
	return Turret ? Turret->GetComponentTransform().TransformPosition(FVector(560.f, 0.f, 38.f)) : Pos + FVector(0, 0, 220.f);
}

// (Claude di Simo) I PEZZI DEI DISEGNI sul gundam (Terra/EyeRobotParts.h): rif. 02 angelo d'oro, rif. 03 cyborg rosso,
// rif. 01 ragno verde. Si muovono da soli e saltano a pezzi (in rete: RobotGone, lo decide chi ospita).
void AEyeVehicle::BuildRobotParts()
{
	using EyeRobot::EAnim;
	if (!Turret) { return; }
	const int32 F = MechFaction;
	for (int32 s = 0; s < 2; ++s)
	{
		const bool bL = s == 1;
		if (F == 1)
		{
			// ALI DI LUCE, gli ANELLI attorno al busto, i FUCILI CHE FLUTTUANO
			EyeRobot::Add(Robot, this, Turret, TEXT("INC_O_Ala"), FVector(-120.f, 90.f, 230.f), FRotator(0.f, -10.f, 0.f), 0.7f, 6.f, EAnim::Flap, 1.6f, 9.f, bL);
			EyeRobot::Add(Robot, this, Turret, TEXT("AO_Fucile"), FVector(-30.f, 300.f, 260.f), FRotator(0.f, -4.f, 0.f), 3.4f, 3.f, EAnim::Bob, 2.f, 25.f, bL);
			EyeRobot::Add(Robot, this, Turret, TEXT("AO_Fucile"), FVector(-50.f, 340.f, 60.f), FRotator(-6.f, 4.f, 0.f), 3.4f, 3.f, EAnim::Bob, 1.7f, 30.f, bL);
		}
		else if (F == 0)
		{
			// ALI DI PIUME NERE (rif. 03)
			EyeRobot::Add(Robot, this, Turret, TEXT("ROB_R_AlaPiume"), FVector(-110.f, 80.f, 220.f), FRotator(0.f, -15.f, 0.f), 0.62f, 6.f, EAnim::Flap, 1.3f, 7.f, bL);
		}
		else
		{
			// ZAMPE DI RAGNO sulla schiena (rif. 01): due per lato
			EyeRobot::Add(Robot, this, Turret, TEXT("INC_V_Zampa"), FVector(-110.f, 70.f, 230.f), FRotator(25.f, -30.f, -25.f), 0.5f, 5.f, EAnim::Wave, 1.4f, 10.f, bL);
			EyeRobot::Add(Robot, this, Turret, TEXT("INC_V_Zampa"), FVector(-110.f, 80.f, 90.f), FRotator(0.f, -55.f, 0.f), 0.45f, 5.f, EAnim::Wave, 1.1f, 8.f, bL);
		}
	}
	if (F == 1)
	{
		EyeRobot::Add(Robot, this, Turret, TEXT("INC_O_Anello"), FVector(0.f, 0.f, 150.f), FRotator(90.f, 0.f, 0.f), 0.27f, 4.f, EAnim::Spin, 0.9f);
		EyeRobot::Add(Robot, this, Turret, TEXT("INC_O_Anello"), FVector(0.f, 0.f, 150.f), FRotator(55.f, 0.f, 35.f), 0.24f, 4.f, EAnim::Spin, -1.3f);
		EyeRobot::Add(Robot, this, Turret, TEXT("INC_O_Anello"), FVector(10.f, 0.f, 335.f), FRotator(90.f, 0.f, 0.f), 0.085f, 2.f, EAnim::Spin, 2.f);   // l'aureola
		if (MechGun) { EyeRobot::Add(Robot, this, MechGun, TEXT("AO_Fucile"), FVector(165.f, 0.f, -185.f), FRotator::ZeroRotator, 4.f, 4.f); }   // il fucile d'avorio in mano
	}
	else if (F == 0)
	{
		EyeRobot::Add(Robot, this, Turret, TEXT("INC_R_Occhio"), FVector(100.f, 0.f, 150.f), FRotator::ZeroRotator, 0.27f, 5.f);   // L'OCCHIO NEL PETTO
		if (MechGun) { EyeRobot::Add(Robot, this, MechGun, TEXT("AN_Fucile"), FVector(165.f, 0.f, -185.f), FRotator::ZeroRotator, 4.2f, 4.f); }
	}
	else if (MechGun)
	{
		EyeRobot::Add(Robot, this, MechGun, TEXT("AV_Mitra"), FVector(165.f, 0.f, -185.f), FRotator::ZeroRotator, 4.f, 4.f);   // la mitragliatrice rotante
	}
}

// (Claude di Simo) I VEICOLI DELLE FAZIONI (Tools/veicoli_blender.py, rif. 04-05): il carro e la jeep di un esercito di fazione
// nascondono la carrozzeria a cubi (resta per i colpi) e montano il modello della fazione; i pezzi in piu' si muovono e saltano
// (in rete con RobotGone, come il gundam). Rossi: carne a scaglie, occhio, cannone doppio. Oro: marmo e oro, ALI DI LUCE,
// ASTROLABIO di anelli con l'occhio, CANNONI SOSPESI. Verdi: chitina, otto occhi, ZAMPE DI RAGNO, mitragliatrice che gira.
void AEyeVehicle::BuildFactionLook(int32 F)
{
	if (Robot.Parts.Num() > 0 || (Kind != EEyeVehicleKind::Tank && Kind != EEyeVehicleKind::Jeep) || !Body) { return; }
	LookWait = -1.f;
	// la carrozzeria a cubi sparisce (la jeep tiene le sue ruote e il volante)
	TArray<UPrimitiveComponent*> Prims;
	GetComponents<UPrimitiveComponent>(Prims);
	for (UPrimitiveComponent* P : Prims)
	{
		P->SetVisibility(false);
		P->SetCastShadow(false);
		if (P->IsA<UEyeBlockMesh>()) { EyeBlocks::Sleep(P); }
	}
	MechFaction = (uint8)FMath::Clamp(F, 0, 2);
	MountLand();
}

// (Claude di Manu) le ruote col modello (Tools/veicoli_blender.py Ruota): i cubetti sotto si nascondono
void AEyeVehicle::SmoothWheels()
{
	if (SteerWheel)
	{
		TArray<USceneComponent*> Old;
		SteerWheel->GetChildrenComponents(true, Old);
		if (EyeRobot::Add(Robot, this, SteerWheel, TEXT("CAR_C_Volante"), FVector::ZeroVector, FRotator::ZeroRotator, 1.f, 1e9f) >= 0)
		{
			for (USceneComponent* K : Old) { if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(K)) { P->SetVisibility(false); P->SetCastShadow(false); if (P->IsA<UEyeBlockMesh>()) { EyeBlocks::Sleep(P); } } }
		}
	}
	for (const FWheel& W : Wheels)
	{
		if (!W.Spin) { continue; }
		TArray<USceneComponent*> Kids;
		W.Spin->GetChildrenComponents(true, Kids);
		if (EyeRobot::Add(Robot, this, W.Spin, TEXT("CAR_C_Ruota"), FVector::ZeroVector, FRotator::ZeroRotator, W.Radius / 38.f, 1e9f) < 0) { continue; }
		for (USceneComponent* K : Kids)
		{
			UPrimitiveComponent* P = Cast<UPrimitiveComponent>(K);
			if (!P) { continue; }
			P->SetVisibility(false); P->SetCastShadow(false);
			if (P->IsA<UEyeBlockMesh>()) { EyeBlocks::Sleep(P); }
		}
	}
}

void AEyeVehicle::BuildCivilLook()
{
	if (Robot.Parts.Num() > 0 || !Body || bWrecked) { return; }
	// la fazione si sceglie dopo che i mezzi di casa sono gia' li': vale quella di adesso
	if (HasAuthority()) { if (const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { MechFaction = (uint8)FMath::Clamp((int32)Me->GetFaction(), 0, 2); } }
	if (Kind == EEyeVehicleKind::Tank || Kind == EEyeVehicleKind::Jeep) { BuildFactionLook(MechFaction); return; }
	if (Kind != EEyeVehicleKind::Sedan) { return; }
	TArray<UPrimitiveComponent*> Prims;
	GetComponents<UPrimitiveComponent>(Prims);
	const int32 I = EyeRobot::Add(Robot, this, Body, TEXT("CAR_C_Auto"), FVector::ZeroVector, FRotator::ZeroRotator, 1.f, 1e9f);
	if (I < 0) { return; }
	for (UPrimitiveComponent* P : Prims)
	{
		if (P->GetAttachParent() != Body || P->ComponentHasTag(TEXT("EyeNoBlock"))) { continue; }   // i fari e il volante restano
		P->SetVisibility(false); P->SetCastShadow(false);
		if (P->IsA<UEyeBlockMesh>()) { EyeBlocks::Sleep(P); }
	}
	static const FLinearColor Paints[] = { FLinearColor(0.42f, 0.03f, 0.025f), FLinearColor(0.07f, 0.16f, 0.3f), FLinearColor(0.55f, 0.5f, 0.4f), FLinearColor(0.05f, 0.14f, 0.08f), FLinearColor(0.04f, 0.04f, 0.045f) };
	const FVector At = HasAuthority() ? Pos : FVector(Net.Pos);
	const FLinearColor C = Paints[FMath::Abs(FMath::RoundToInt(At.X / 100.f) * 7 + FMath::RoundToInt(At.Y / 100.f)) % 5];
	Robot.Parts[I].C->SetCustomPrimitiveDataVector3(0, FVector(C.R, C.G, C.B));
	SmoothWheels();
}

void AEyeVehicle::TickLook(float Dt)
{
	EyeRobot::Tick(Robot, Dt, this);
	if (Rig && !bWrecked) { AnimateLand(Dt); }
	AnimateSea(Dt);
	if (HasAuthority()) { RobotGone = EyeRobot::GoneMask(Robot); } else if (RobotGone != EyeRobot::GoneMask(Robot)) { EyeRobot::ApplyMask(Robot, RobotGone); }
}
