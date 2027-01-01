#include "CSPlayerShip.h"

#include "CSGameMode.h"
#include "CSPirateShip.h"
#include "CSVisuals.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

namespace
{
	const FLinearColor Wood(0.42f, 0.24f, 0.11f);
	const FLinearColor DarkWood(0.2f, 0.11f, 0.05f);
	const FLinearColor GoldTrim(0.9f, 0.65f, 0.2f);
	const FLinearColor LampColor(1.f, 0.62f, 0.25f);
}

ACSPlayerShip::ACSPlayerShip()
{
	Team = 0;
	MaxHealth = Health = 100.f;
	MaxSpeed = 3200.f * CSWorld;
	TurnRate = 70.f;
	CannonDamage = 12.f;
	Radius = 6200.f;

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(ShipRoot);
	Arm->TargetArmLength = 34000.f;
	Arm->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));
	Arm->SocketOffset = FVector(0.f, 0.f, 6000.f);
	Arm->bDoCollisionTest = false;
	Arm->bUsePawnControlRotation = false;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 5.f;
	Arm->bEnableCameraRotationLag = true;
	Arm->CameraRotationLagSpeed = 4.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(80.f);

	// Il capitano al timone: in piedi dietro la ruota, guarda oltre la ruota.
	HelmCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HelmCamera"));
	HelmCamera->SetupAttachment(Body);
	HelmCamera->SetRelativeLocation(HelmStand + FVector(-1.f, 0.f, 9.5f));
	HelmCamera->SetFieldOfView(90.f);
	HelmCamera->SetAutoActivate(false);
}

void ACSPlayerShip::SetFirstPerson(bool bEnable)
{
	bFirstPerson = bEnable;
	Camera->SetActive(!bEnable);
	HelmCamera->SetActive(bEnable);
	HelmYaw = 0.f;
	HelmPitch = -8.f;
	HelmCamera->SetRelativeRotation(FRotator(HelmPitch, 0.f, 0.f));
}

float ACSPlayerShip::GetAutoReloadTime() const
{
	// Senza ciurma nessuno ricarica: tocca al capitano.
	return Inv.Crew <= 0 ? 1e6f : 16.f / (1.f + 0.35f * Inv.Crew);
}

bool ACSPlayerShip::ConsumeCannonball()
{
	if (Inv.Crew <= 0 || Inv.Cannonballs <= 0)
	{
		return false;
	}
	--Inv.Cannonballs;
	return true;
}

void ACSPlayerShip::AddLamp(const FVector& ModelLoc, float LightRadius, float Intensity)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetMobility(EComponentMobility::Movable);
	L->SetupAttachment(Body);
	L->SetRelativeLocation(ModelLoc);
	L->SetCastShadows(false);
	L->RegisterComponent();
	AddInstanceComponent(L);
	L->SetIntensityUnits(ELightUnits::Unitless);
	L->SetIntensity(Intensity);
	L->SetAttenuationRadius(LightRadius);
	L->SetLightColor(LampColor);
}

void ACSPlayerShip::AddDynPart(const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale, const FLinearColor& Color, float Glow)
{
	if (UStaticMeshComponent* P = CSVis::AddPart(this, Body, Shape, Loc, Rot, Scale, Color, Glow > 0.f ? ECSMat::Glow : ECSMat::Lit, Glow))
	{
		DynParts.Add(P);
	}
}

void ACSPlayerShip::AddDynBox(const FVector& Center, const FVector& Extent)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Movable);
	Box->SetupAttachment(Body);
	Box->SetRelativeLocation(Center);
	Box->SetBoxExtent(Extent);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->RegisterComponent();
	AddInstanceComponent(Box);
	DynParts.Add(Box);
}

void ACSPlayerShip::BuildExtras()
{
	using namespace CSVis;
	const FRotator Zero = FRotator::ZeroRotator;
	auto Solid = [&](const FVector& C, const FVector& Size, const FLinearColor& Col)
	{
		AddPart(this, Body, TEXT("Cube"), C, Zero, Size / 100.f, Col);
		AddDeckBox(C, Size * 0.5f);
	};
	auto Box = [&](const FVector& C, const FVector& Size, const FLinearColor& Col, ECSMat Mat = ECSMat::Lit, float Glow = 1.f)
	{
		AddPart(this, Body, TEXT("Cube"), C, Zero, Size / 100.f, Col, Mat, Glow);
	};

	// ---------------- Cabina del capitano
	Box(FVector(-182.f, 0.f, 35.03f), FVector(20.f, 30.f, 0.06f), FLinearColor(0.45f, 0.05f, 0.06f));
	Box(FVector(-182.f, 0.f, 35.05f), FVector(16.f, 26.f, 0.06f), FLinearColor(0.7f, 0.5f, 0.15f));
	// Scrivania con la Carta Astrale.
	Solid(FVector(-187.f, -28.f, 36.25f), FVector(6.f, 11.f, 2.5f), Wood);
	Box(FVector(-187.f, -28.f, 37.55f), FVector(4.5f, 8.f, 0.05f), FLinearColor(0.3f, 0.85f, 1.f), ECSMat::Glow, 1.5f);
	Solid(FVector(-182.f, -28.f, 36.f), FVector(2.f, 2.2f, 2.f), DarkWood);
	Box(FVector(-181.f, -28.f, 38.f), FVector(0.4f, 2.2f, 2.5f), DarkWood);
	// Letto.
	Solid(FVector(-193.f, -53.f, 36.f), FVector(11.f, 7.f, 2.f), DarkWood);
	Box(FVector(-192.5f, -53.f, 37.1f), FVector(10.f, 6.5f, 0.4f), FLinearColor(0.5f, 0.06f, 0.08f));
	Box(FVector(-197.f, -53.f, 37.5f), FVector(2.f, 5.f, 0.8f), FLinearColor(0.85f, 0.8f, 0.7f));
	// Tavolo col globo stellare.
	Solid(FVector(-178.f, 12.f, 36.25f), FVector(5.f, 5.f, 2.5f), Wood);
	AddPart(this, Body, TEXT("Sphere"), FVector(-178.f, 12.f, 39.f), Zero, FVector(0.03f), GoldTrim, ECSMat::Glow, 2.f);
	// Armadio: rastrelliera delle armi e attaccapanni.
	Box(FVector(-198.7f, 18.f, 41.f), FVector(0.6f, 10.f, 7.5f), DarkWood);
	Box(FVector(-198.5f, 18.f, 44.9f), FVector(0.6f, 10.f, 0.4f), GoldTrim);
	Solid(FVector(-196.f, 28.5f, 41.f), FVector(6.f, 0.5f, 12.f), DarkWood);
	Solid(FVector(-196.f, 51.5f, 41.f), FVector(6.f, 0.5f, 12.f), DarkWood);
	Box(FVector(-196.f, 40.f, 46.7f), FVector(6.f, 23.5f, 0.5f), DarkWood);
	Box(FVector(-199.f, 40.f, 41.f), FVector(0.4f, 23.f, 12.f), Wood * 0.7f);
	AddPart(this, Body, TEXT("Cylinder"), FVector(-196.5f, 40.f, 45.5f), FRotator(0.f, 0.f, 90.f), FVector(0.006f, 0.006f, 0.22f), GoldTrim);
	Box(FVector(-198.9f, 9.f, 41.f), FVector(0.2f, 4.f, 7.f), FLinearColor(0.6f, 0.75f, 0.85f), ECSMat::Glow, 0.35f);
	AddPart(this, Body, TEXT("Sphere"), FVector(-182.f, 0.f, 45.2f), Zero, FVector(0.02f), LampColor, ECSMat::Glow, 10.f);
	AddLamp(FVector(-182.f, 0.f, 44.5f), 3800.f, 9000.f);
	AddLamp(FVector(-192.f, 30.f, 44.f), 1600.f, 3500.f);

	// ---------------- Stiva
	// Forziere del capitano.
	Solid(FVector(-118.f, 0.f, 23.25f), FVector(5.f, 8.f, 2.5f), Wood);
	Box(FVector(-118.f, 0.f, 24.6f), FVector(5.2f, 8.2f, 0.4f), GoldTrim);
	Box(FVector(-115.4f, 0.f, 23.6f), FVector(0.2f, 1.2f, 1.f), GoldTrim, ECSMat::Glow, 2.f);
	// Rastrelliera delle palle di cannone.
	Solid(FVector(30.f, 19.f, 22.5f), FVector(6.f, 6.f, 1.f), DarkWood);
	for (float DX : { -1.f, 1.f })
	{
		for (float DY : { -1.f, 1.f })
		{
			AddPart(this, Body, TEXT("Sphere"), FVector(30.f + DX * 1.f, 19.f + DY * 1.f, 23.9f), Zero, FVector(0.018f), FLinearColor(0.15f, 0.14f, 0.13f));
		}
	}
	AddPart(this, Body, TEXT("Sphere"), FVector(30.f, 19.f, 25.3f), Zero, FVector(0.018f), FLinearColor(1.f, 0.55f, 0.2f), ECSMat::Glow, 2.f);
	// Cassa delle munizioni della pistola.
	Solid(FVector(30.f, -19.f, 23.25f), FVector(4.f, 4.f, 2.5f), Wood);
	Box(FVector(30.f, -19.f, 24.55f), FVector(4.1f, 0.6f, 0.1f), FLinearColor(0.3f, 0.85f, 1.f), ECSMat::Glow, 3.f);
	// Barili e casse.
	for (const FVector& L : { FVector(160.f, 45.f, 22.f), FVector(164.f, 49.f, 22.f), FVector(160.f, -45.f, 22.f), FVector(-60.f, 50.f, 22.f), FVector(-56.f, 54.f, 22.f) })
	{
		AddPart(this, Body, TEXT("Cylinder"), L + FVector(0.f, 0.f, 2.f), Zero, FVector(0.03f, 0.03f, 0.04f), Wood * 0.9f);
		AddDeckBox(L + FVector(0.f, 0.f, 2.f), FVector(1.5f, 1.5f, 2.f));
	}
	for (float X : { -130.f, -40.f, 70.f, 150.f })
	{
		AddLamp(FVector(X, 0.f, 30.5f), 5200.f, 22000.f);
	}
	// Una luce sul ponte vicino al timone, per la notte eterna dello spazio.
	AddLamp(FVector(-150.f, 0.f, 48.f), 3000.f, 3000.f);

	RefreshInterior();
}

void ACSPlayerShip::RefreshInterior()
{
	for (USceneComponent* C : DynParts)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	DynParts.Reset();
	const FRotator Zero = FRotator::ZeroRotator;

	// Casse del bottino in stiva: una per unita' di carico, impilate su due piani.
	TArray<FVector> Slots;
	for (float Side : { -1.f, 1.f })
	{
		for (int32 Col = 0; Col < 5; ++Col)
		{
			for (int32 Row = 0; Row < 3; ++Row)
			{
				Slots.Add(FVector(-160.f + Col * 5.f, Side * (49.f - Row * 5.f), 0.f));
			}
		}
	}
	const TArray<FCSLootType>& Types = FCSInventory::LootTypes();
	int32 Unit = 0;
	TArray<int32> StackHeight;
	StackHeight.Init(0, Slots.Num());
	for (const FCSHoldItem& Item : Inv.Hold)
	{
		if (!Types.IsValidIndex(Item.Type))
		{
			continue;
		}
		const FLinearColor TypeColor = Types[Item.Type].Color;
		for (int32 n = 0; n < Item.Count && Unit < Slots.Num() * 2; ++n, ++Unit)
		{
			const int32 SlotIndex = Unit % Slots.Num();
			const int32 Layer = StackHeight[SlotIndex]++;
			const FVector Base = Slots[SlotIndex] + FVector(0.f, 0.f, HoldFloor + 2.f + Layer * 4.f);
			AddDynPart(TEXT("Cube"), Base, Zero, FVector(0.04f), FMath::Lerp(Wood, TypeColor, 0.35f));
			AddDynPart(TEXT("Cube"), Base + FVector(0.f, 0.f, 2.02f), Zero, FVector(0.036f, 0.008f, 0.001f), TypeColor, 3.f);
		}
	}
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		if (StackHeight[i] > 0)
		{
			AddDynBox(Slots[i] + FVector(0.f, 0.f, HoldFloor + StackHeight[i] * 2.f), FVector(2.f, 2.f, StackHeight[i] * 2.f));
		}
	}

	// Armi possedute sulla rastrelliera della cabina (quella in mano non c'e').
	for (int32 i = 0; i < Inv.OwnedMelee.Num(); ++i)
	{
		if (!Inv.OwnedMelee[i] || i == Inv.Melee)
		{
			continue;
		}
		const FCSMeleeType& T = FCSInventory::MeleeTypes()[i];
		const float Y = 14.5f + i * 3.5f;
		AddDynPart(TEXT("Cube"), FVector(-198.f, Y, 38.9f), Zero, FVector(0.004f, 0.005f, 0.012f), DarkWood);
		AddDynPart(TEXT("Cube"), FVector(-198.f, Y, 39.6f), Zero, FVector(0.004f, 0.016f, 0.002f), GoldTrim);
		AddDynPart(TEXT("Cube"), FVector(-198.f, Y, 42.f), Zero, FVector(0.002f, i == 1 ? 0.012f : 0.005f, 0.045f), T.Glow, 3.f);
	}
	for (int32 i = 0; i < Inv.OwnedRanged.Num(); ++i)
	{
		if (!Inv.OwnedRanged[i] || i == Inv.Ranged)
		{
			continue;
		}
		const FCSRangedType& T = FCSInventory::RangedTypes()[i];
		const float Len = i == 2 ? 0.06f : 0.03f;
		AddDynPart(TEXT("Cube"), FVector(-198.f, 18.f, 37.8f + i * 1.1f), Zero, FVector(0.006f, Len, 0.006f), DarkWood);
		AddDynPart(TEXT("Cube"), FVector(-197.9f, 18.f, 38.15f + i * 1.1f), Zero, FVector(0.004f, Len * 0.8f, 0.002f), T.Glow, 3.f);
	}
	// Vestiti appesi (quello indossato non c'e').
	for (int32 j = 0; j < Inv.OwnedOutfit.Num(); ++j)
	{
		if (!Inv.OwnedOutfit[j] || j == Inv.Outfit)
		{
			continue;
		}
		const FCSOutfitType& O = FCSInventory::OutfitTypes()[j];
		const float Y = 32.f + j * 5.f;
		AddDynPart(TEXT("Cube"), FVector(-196.5f, Y, 42.2f), Zero, FVector(0.02f, 0.035f, 0.055f), O.Main);
		AddDynPart(TEXT("Cube"), FVector(-196.5f, Y, 44.7f), Zero, FVector(0.021f, 0.04f, 0.006f), O.Trim);
		AddDynPart(TEXT("Cube"), FVector(-196.5f, Y, 40.f), Zero, FVector(0.021f, 0.036f, 0.004f), O.Trim);
	}
}

void ACSPlayerShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead)
	{
		return;
	}

	ACSGameMode* G = GM();
	APlayerController* PC = Cast<APlayerController>(GetController());
	const bool bCanPlay = PC && G && G->Phase == ECSPhase::Playing && !bGrappled;

	float Turn = 0.f;
	bBoosting = false;

	if (bCanPlay)
	{
		auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
		auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

		// Vele: W/S regolano la spinta (resta impostata anche lasciando il timone).
		float ThrottleInput = 0.f;
		if (Down(EKeys::W) || Down(EKeys::Up)) ThrottleInput += 1.f;
		if (Down(EKeys::S) || Down(EKeys::Down)) ThrottleInput -= 1.f;
		ThrottleInput += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
		ThrottleInput -= PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
		Throttle = FMath::Clamp(Throttle + ThrottleInput * 0.9f * DeltaSeconds, -0.3f, 1.f);

		if (Down(EKeys::D) || Down(EKeys::Right)) Turn += 1.f;
		if (Down(EKeys::A) || Down(EKeys::Left)) Turn -= 1.f;
		Turn = FMath::Clamp(Turn + PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX), -1.f, 1.f);

		// Vento solare (turbo).
		const bool bWantBoost = Down(EKeys::LeftShift) || Down(EKeys::Gamepad_FaceButton_Right);
		if (bWantBoost && Energy > 1.f)
		{
			bBoosting = true;
			Energy = FMath::Max(0.f, Energy - 28.f * DeltaSeconds);
		}

		if (Down(EKeys::SpaceBar) || Down(EKeys::LeftMouseButton) || Down(EKeys::Gamepad_FaceButton_Bottom))
		{
			FireBow();
		}
		if (Pressed(EKeys::Q) || Pressed(EKeys::Gamepad_LeftShoulder))
		{
			if (FireBroadside(false) == 0) G->ShowMessage(TEXT("Cannoni di sinistra scarichi!"), 1.5f);
		}
		if (Pressed(EKeys::E) || Pressed(EKeys::Gamepad_RightShoulder))
		{
			if (FireBroadside(true) == 0) G->ShowMessage(TEXT("Cannoni di destra scarichi!"), 1.5f);
		}

		// Visuale: V alterna terza persona / prima persona al timone.
		if (Pressed(EKeys::V) || Pressed(EKeys::Gamepad_RightThumbstick))
		{
			SetFirstPerson(!bFirstPerson);
		}

		// Abbordaggio.
		if (Pressed(EKeys::B) || Pressed(EKeys::Gamepad_DPad_Down))
		{
			if (ACSPirateShip* Target = G->FindBoardTarget())
			{
				G->StartBoarding(Target);
				return;
			}
			G->ShowMessage(TEXT("Nessuna nave pirata abbastanza vicina da abbordare."), 2.f);
		}

		// Lascia il timone e cammina sulla nave.
		if (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top))
		{
			G->LeaveHelm();
			return;
		}

		if (bFirstPerson)
		{
			// Col mouse ci si guarda intorno dal timone.
			float DX = 0.f, DY = 0.f;
			PC->GetInputMouseDelta(DX, DY);
			DX += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 2.f;
			DY += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY) * 2.f;
			HelmYaw = FMath::Clamp(HelmYaw + DX * 0.2f, -150.f, 150.f);
			HelmPitch = FMath::Clamp(HelmPitch + DY * 0.2f, -50.f, 60.f);
			if (Down(EKeys::MiddleMouseButton) || Down(EKeys::C))
			{
				HelmYaw = FMath::FInterpTo(HelmYaw, 0.f, DeltaSeconds, 6.f);
				HelmPitch = FMath::FInterpTo(HelmPitch, -8.f, DeltaSeconds, 6.f);
			}
			HelmCamera->SetRelativeRotation(FRotator(HelmPitch, HelmYaw, 0.f));
		}
		else
		{
			// Guardarsi intorno: tieni premuto il tasto destro o C per guardare di lato.
			float LookTarget = 0.f;
			if (Down(EKeys::RightMouseButton) || Down(EKeys::C))
			{
				LookTarget = (Turn >= 0.f) ? 70.f : -70.f;
			}
			CameraYawOffset = FMath::FInterpTo(CameraYawOffset, LookTarget, DeltaSeconds, 3.f);
		}
	}
	if (!bBoosting)
	{
		Energy = FMath::Min(MaxEnergy, Energy + 9.f * DeltaSeconds);
	}

	// Senza nessuno al timone la nave tiene le vele com'erano e va dritta.
	const float TargetSpeed = bBoosting ? MaxSpeed * 1.75f : Throttle * MaxSpeed;
	Steer(DeltaSeconds, Turn, TargetSpeed);

	// Telecamera esterna: piu' larga e lontana quando si va veloci.
	const float SpeedFrac = FMath::Clamp(Speed / MaxSpeed, 0.f, 1.8f);
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, bBoosting ? 96.f : 80.f, DeltaSeconds, 3.f));
	HelmCamera->SetFieldOfView(FMath::FInterpTo(HelmCamera->FieldOfView, bBoosting ? 104.f : 90.f, DeltaSeconds, 3.f));
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, 34000.f + 9000.f * SpeedFrac, DeltaSeconds, 2.f);
	Arm->SetRelativeRotation(FRotator(-14.f, CameraYawOffset, 0.f));
}
