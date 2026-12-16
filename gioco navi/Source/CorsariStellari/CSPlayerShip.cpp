#include "CSPlayerShip.h"

#include "CSGameMode.h"
#include "CSPirateShip.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

ACSPlayerShip::ACSPlayerShip()
{
	Team = 0;
	MaxHealth = Health = 100.f;
	MaxSpeed = 3200.f;
	TurnRate = 80.f;
	CannonDamage = 12.f;

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(ShipRoot);
	Arm->TargetArmLength = 3600.f;
	Arm->SetRelativeRotation(FRotator(-14.f, 0.f, 0.f));
	Arm->SocketOffset = FVector(0.f, 0.f, 600.f);
	Arm->bDoCollisionTest = false;
	Arm->bUsePawnControlRotation = false;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 5.f;
	Arm->bEnableCameraRotationLag = true;
	Arm->CameraRotationLagSpeed = 4.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(80.f);

	// Il capitano al timone: occhi a ~1,7 m sopra il ponte, dietro la ruota.
	HelmCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("HelmCamera"));
	HelmCamera->SetupAttachment(Body);
	HelmCamera->SetRelativeLocation(FVector(-85.f, -28.f, DeckHeight + 57.f));
	HelmCamera->SetFieldOfView(90.f);
	HelmCamera->SetAutoActivate(false);
}

void ACSPlayerShip::SetFirstPerson(bool bEnable)
{
	bFirstPerson = bEnable;
	Camera->SetActive(!bEnable);
	HelmCamera->SetActive(bEnable);
	HelmYaw = 0.f;
	HelmPitch = 0.f;
	HelmCamera->SetRelativeRotation(FRotator::ZeroRotator);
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
	float TargetSpeed = 0.f;
	bBoosting = false;

	if (bCanPlay)
	{
		auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
		auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

		// Vele: W/S regolano la spinta (resta impostata), come la manetta di una nave.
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
		else
		{
			Energy = FMath::Min(MaxEnergy, Energy + 9.f * DeltaSeconds);
		}
		TargetSpeed = bBoosting ? MaxSpeed * 1.75f : Throttle * MaxSpeed;

		if (Down(EKeys::SpaceBar) || Down(EKeys::LeftMouseButton) || Down(EKeys::Gamepad_FaceButton_Bottom))
		{
			FireBow();
		}
		if (Pressed(EKeys::Q) || Pressed(EKeys::Gamepad_LeftShoulder))
		{
			FireBroadside(false);
		}
		if (Pressed(EKeys::E) || Pressed(EKeys::Gamepad_RightShoulder))
		{
			FireBroadside(true);
		}

		// Visuale: V alterna terza persona / prima persona al timone.
		if (Pressed(EKeys::V) || Pressed(EKeys::Gamepad_RightThumbstick))
		{
			SetFirstPerson(!bFirstPerson);
		}

		// Abbordaggio.
		if (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top))
		{
			if (ACSPirateShip* Target = G->FindBoardTarget())
			{
				G->StartBoarding(Target);
				return;
			}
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
				HelmPitch = FMath::FInterpTo(HelmPitch, 0.f, DeltaSeconds, 6.f);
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

	Steer(DeltaSeconds, Turn, TargetSpeed);

	// Telecamera esterna: piu' larga e lontana quando si va veloci.
	const float SpeedFrac = FMath::Clamp(Speed / MaxSpeed, 0.f, 1.8f);
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, bBoosting ? 96.f : 80.f, DeltaSeconds, 3.f));
	HelmCamera->SetFieldOfView(FMath::FInterpTo(HelmCamera->FieldOfView, bBoosting ? 104.f : 90.f, DeltaSeconds, 3.f));
	Arm->TargetArmLength = FMath::FInterpTo(Arm->TargetArmLength, 3400.f + 900.f * SpeedFrac, DeltaSeconds, 2.f);
	Arm->SetRelativeRotation(FRotator(-14.f, CameraYawOffset, 0.f));
}
