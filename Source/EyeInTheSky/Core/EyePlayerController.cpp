#include "Core/EyePlayerController.h"
#include "Core/EyeCharacter.h"
#include "Core/EyeGameMode.h"
#include "Combat/EyeEncounterDirector.h"
#include "Combat/EyeEnemy.h"
#include "Combat/EyePowersComponent.h"
#include "Flight/EyeEnemyFighter.h"
#include "Flight/EyeShip.h"
#include "Roguelite/EyeDiscountStation.h"
#include "Roguelite/EyeRunCarrier.h"
#include "Roguelite/EyeRunComponent.h"
#include "World/EyeCathedralShip.h"
#include "World/EyePlanet.h"
#include "Misc/App.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EyeInTheSky.h"

#include "Camera/PlayerCameraManager.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"

namespace
{
	// Conversioni tra rotazione "nel mondo" e rotazione "relativa alla gravita'".
	FRotator GravityRelative(const FRotator& Rotation, const FVector& GravityDir)
	{
		if (!GravityDir.Equals(FVector::DownVector))
		{
			return (FQuat::FindBetweenNormals(GravityDir, FVector::DownVector) * Rotation.Quaternion()).Rotator();
		}
		return Rotation;
	}

	FRotator GravityWorld(const FRotator& Rotation, const FVector& GravityDir)
	{
		if (!GravityDir.Equals(FVector::DownVector))
		{
			return (FQuat::FindBetweenNormals(FVector::DownVector, GravityDir) * Rotation.Quaternion()).Rotator();
		}
		return Rotation;
	}

	const TCHAR* GLockedPowerMsg = TEXT("Non hai questo potere. Si compra al Discount Spaziale.");

	void TakeEyeShot(const TCHAR* Name)
	{
		const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/Eye") / FString(Name) + TEXT(".png");
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogEye, Log, TEXT("EyeScreens: %s"), *File);
	}
}

AEyePlayerController::AEyePlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	Powers = CreateDefaultSubobject<UEyePowersComponent>(TEXT("Powers"));
	Run = CreateDefaultSubobject<UEyeRunComponent>(TEXT("Run"));
}

void AEyePlayerController::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this);
	if (Carrier && Carrier->State.bActive)
	{
		// Arrivi da un altro livello della stessa run: riprendi tutto.
		Run->LoadFrom(Carrier->State);
		bBoarding = !Carrier->State.BoardedCathedral.IsEmpty();
		if (bBoarding)
		{
			ShowMessage(TEXT("Infermeria della cattedrale. Ripulisci il piano."), 5.f);
		}
		else if (Carrier->State.bHasShipReturn)
		{
			bPendingShipReturn = true;
			ShipReturnTransform = Carrier->State.ShipTransform;
			Carrier->State.bHasShipReturn = false;
			ShowMessage(TEXT("Di nuovo in nave. La cattedrale tace: e' purificata."), 5.f);
		}
	}
	else
	{
		// Nell'universo i poteri si comprano; nelle stanze di prova li hai subito.
		const AEyeGameMode* GM = GetWorld()->GetAuthGameMode<AEyeGameMode>();
		const bool bShopRun = GM && !GM->bStartWithAllPowers;
		Powers->SetAllUnlocked(!bShopRun);
		Run->BeginRun(bShopRun);
		if (bShopRun)
		{
			ShowMessage(FString::Printf(TEXT("CICLO %d. Di nuovo. Il Discount Spaziale e' aperto."), Run->GetCycle()), 5.f);
		}
	}

	BuildInput();
	if (UEnhancedInputLocalPlayerSubsystem* Sub =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Sub->AddMappingContext(MappingContext, 0);
	}
}

// ------------------------------------------------------------------- Input

void AEyePlayerController::BuildInput()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* A = NewObject<UInputAction>(this, Name);
		A->ValueType = Type;
		return A;
	};

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Eye"));
	MoveAction = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	FireAction = MakeAction(TEXT("IA_Fire"), EInputActionValueType::Boolean);
	TimeStopAction = MakeAction(TEXT("IA_TimeStop"), EInputActionValueType::Boolean);
	MindHackAction = MakeAction(TEXT("IA_MindHack"), EInputActionValueType::Boolean);
	TeleportAction = MakeAction(TEXT("IA_Teleport"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(TEXT("IA_Interact"), EInputActionValueType::Boolean);
	RestartAction = MakeAction(TEXT("IA_Restart"), EInputActionValueType::Boolean);
	ViewAction = MakeAction(TEXT("IA_View"), EInputActionValueType::Boolean);

	// WASD -> vettore 2D (X = destra, Y = avanti)
	auto MapMove = [this](FKey Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& M = MappingContext->MapKey(MoveAction, Key);
		if (bSwizzle)
		{
			M.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));
		}
		if (bNegate)
		{
			M.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
		}
	};
	MapMove(EKeys::W, true, false);
	MapMove(EKeys::S, true, true);
	MapMove(EKeys::D, false, false);
	MapMove(EKeys::A, false, true);

	MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(TimeStopAction, EKeys::Q);
	MappingContext->MapKey(MindHackAction, EKeys::E);
	MappingContext->MapKey(TeleportAction, EKeys::LeftShift);
	MappingContext->MapKey(TeleportAction, EKeys::RightMouseButton);
	MappingContext->MapKey(InteractAction, EKeys::F);
	MappingContext->MapKey(RestartAction, EKeys::R);
	MappingContext->MapKey(ViewAction, EKeys::V);
	MappingContext->MapKey(ViewAction, EKeys::MiddleMouseButton);

	// 1-6: acquisti nello shop; fuori dallo shop 1-3 cambiano arma.
	const FKey NumberKeys[6] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
	for (int32 i = 0; i < 6; ++i)
	{
		UInputAction* A = MakeAction(*FString::Printf(TEXT("IA_Number%d"), i + 1), EInputActionValueType::Boolean);
		MappingContext->MapKey(A, NumberKeys[i]);
		NumberActions.Add(A);
	}
}

void AEyePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BuildInput();

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AEyePlayerController::Move);
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AEyePlayerController::Look);
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &AEyePlayerController::JumpPressed);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &AEyePlayerController::JumpReleased);
		EIC->BindActionValueLambda(FireAction, ETriggerEvent::Started, [this](const FInputActionValue&) { bFireHeld = true; });
		EIC->BindActionValueLambda(FireAction, ETriggerEvent::Completed, [this](const FInputActionValue&) { bFireHeld = false; });
		EIC->BindAction(TimeStopAction, ETriggerEvent::Started, this, &AEyePlayerController::TimeStopPressed);
		EIC->BindAction(MindHackAction, ETriggerEvent::Started, this, &AEyePlayerController::MindHackPressed);
		EIC->BindAction(TeleportAction, ETriggerEvent::Started, this, &AEyePlayerController::TeleportPressed);
		EIC->BindAction(TeleportAction, ETriggerEvent::Completed, this, &AEyePlayerController::TeleportReleased);
		EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &AEyePlayerController::InteractPressed);
		EIC->BindAction(RestartAction, ETriggerEvent::Started, this, &AEyePlayerController::RestartPressed);
		EIC->BindActionValueLambda(ViewAction, ETriggerEvent::Started, [this](const FInputActionValue&)
		{
			if (AEyeShip* Ship = GetPawn<AEyeShip>(); Ship && !Ship->IsDestroyed())
			{
				Ship->ToggleView(); // V in nave: cabina <-> vista esterna
			}
			else if (AEyeCharacter* C = GetPawn<AEyeCharacter>(); C && !ShopStation.IsValid())
			{
				C->MeleeAttack(GetControlRotation()); // V a piedi: fendente di spada
			}
		});
		for (int32 i = 0; i < NumberActions.Num(); ++i)
		{
			EIC->BindActionValueLambda(NumberActions[i], ETriggerEvent::Started, [this, i](const FInputActionValue&) { NumberPressed(i); });
		}
	}
	else
	{
		UE_LOG(LogEye, Error, TEXT("InputComponent non e' Enhanced: controlla Config/DefaultInput.ini"));
	}
}

void AEyePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Il primo corpo posseduto e' quello di Edward.
	if (!PlayerBody.IsValid())
	{
		if (AEyeCharacter* Body = Cast<AEyeCharacter>(InPawn))
		{
			PlayerBody = Body;
			Body->OnDied.AddDynamic(this, &AEyePlayerController::HandleBodyDied);
			Run->ApplyToBody(Body); // consegna cio' che hai comprato prima di atterrare
		}
	}
	LastFrameGravity = FVector::ZeroVector;
}

void AEyePlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	MessageTimeLeft = FMath::Max(0.f, MessageTimeLeft - DeltaSeconds);
	UpdateDebugDogfight(DeltaSeconds);
	UpdateBoarding(DeltaSeconds);

	// Fuoco automatico finche' tieni premuto (la cadenza la decide l'arma).
	if (bFireHeld && !bPlayerDead && !ShopStation.IsValid())
	{
		if (AEyeShip* Ship = GetPawn<AEyeShip>())
		{
			Ship->Fire();
		}
		else if (AEyeCharacter* C = GetPawn<AEyeCharacter>())
		{
			C->FireWeapon(GetControlRotation());
		}
	}
}

void AEyePlayerController::UpdateRotation(float DeltaTime)
{
	ACharacter* C = GetPawn<ACharacter>();
	if (!C)
	{
		Super::UpdateRotation(DeltaTime);
		return;
	}

	// Visuale relativa alla gravita' (schema di Epic per la gravita' personalizzata):
	// quando la gravita' cambia, la camera ruota insieme a lei.
	const FVector GravityDir = C->GetCharacterMovement()->GetGravityDirection();
	FRotator ViewRotation = GetControlRotation();
	if (!LastFrameGravity.IsNearlyZero() && !LastFrameGravity.Equals(GravityDir, 1e-4))
	{
		const FQuat Delta = FQuat::FindBetweenNormals(LastFrameGravity, GravityDir);
		ViewRotation = (Delta * ViewRotation.Quaternion()).Rotator();
	}
	LastFrameGravity = GravityDir;

	ViewRotation = GravityRelative(ViewRotation, GravityDir);
	FRotator DeltaRot(RotationInput);
	if (PlayerCameraManager)
	{
		PlayerCameraManager->ProcessViewRotation(DeltaTime, ViewRotation, DeltaRot);
	}
	ViewRotation.Roll = 0.f;
	SetControlRotation(GravityWorld(ViewRotation, GravityDir));
}

void AEyePlayerController::Move(const FInputActionValue& Value)
{
	if (ShopStation.IsValid())
	{
		return; // attraccato: la nave non si muove
	}
	const FVector2D In = Value.Get<FVector2D>();

	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		Ship->SetFlightInput(In.Y, In.X); // W/S manetta, A/D rollio
		return;
	}

	if (AEyeCharacter* Z = GetPawn<AEyeCharacter>(); Z && Z->IsZeroG())
	{
		// gravita' zero: si spinge dove si guarda (anche in su e in giu')
		const FRotator R = GetControlRotation();
		Z->AddMovementInput(R.Vector(), In.Y);
		Z->AddMovementInput(FRotationMatrix(R).GetUnitAxis(EAxis::Y), In.X);
		return;
	}
	if (ACharacter* C = GetPawn<ACharacter>())
	{
		// Avanti/destra sul piano perpendicolare alla gravita'.
		const FVector Up = -C->GetCharacterMovement()->GetGravityDirection();
		const FVector Forward = FVector::VectorPlaneProject(GetControlRotation().Vector(), Up).GetSafeNormal();
		const FVector Right = FVector::CrossProduct(Up, Forward);
		C->AddMovementInput(Forward, In.Y);
		C->AddMovementInput(Right, In.X);
	}
}

void AEyePlayerController::Look(const FInputActionValue& Value)
{
	if (ShopStation.IsValid())
	{
		return;
	}
	const FVector2D In = Value.Get<FVector2D>() * LookSensitivity;
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		Ship->AddSteer(FVector2D(In.X, In.Y));
		return;
	}
	AddYawInput(In.X);
	AddPitchInput(-In.Y);
}

void AEyePlayerController::JumpPressed()
{
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		if (!ShopStation.IsValid() && !bPlayerDead)
		{
			Ship->TogglePulse();
		}
		return;
	}
	if (AEyeCharacter* Z = GetPawn<AEyeCharacter>(); Z && Z->IsZeroG())
	{
		// gravita' zero: lo zaino a razzo da' una spinta verso l'alto della testa
		Z->LaunchCharacter(FRotationMatrix(GetControlRotation()).GetUnitAxis(EAxis::Z) * 350.f, false, false);
		return;
	}
	if (ACharacter* C = GetPawn<ACharacter>())
	{
		C->Jump();
	}
}

void AEyePlayerController::JumpReleased()
{
	if (ACharacter* C = GetPawn<ACharacter>())
	{
		C->StopJumping();
	}
}

void AEyePlayerController::TimeStopPressed()
{
	if (bPlayerDead || !GetPawn<AEyeCharacter>())
	{
		return;
	}
	if (!Powers->IsUnlocked(EEyePower::TimeStop))
	{
		ShowMessage(GLockedPowerMsg);
		return;
	}
	Powers->TryTimeStop();
}

void AEyePlayerController::MindHackPressed()
{
	if (bPlayerDead || !GetPawn<AEyeCharacter>())
	{
		return;
	}
	if (!Powers->IsUnlocked(EEyePower::MindHack))
	{
		ShowMessage(GLockedPowerMsg);
		return;
	}
	Powers->TryMindHack();
}

void AEyePlayerController::TeleportPressed()
{
	if (bPlayerDead)
	{
		return;
	}
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		Ship->SetBoost(true); // in nave Shift = postbruciatore
		return;
	}
	if (!Powers->IsUnlocked(EEyePower::Teleport))
	{
		ShowMessage(GLockedPowerMsg);
		return;
	}
	Powers->TryTeleport();
}

void AEyePlayerController::TeleportReleased()
{
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		Ship->SetBoost(false);
	}
}

void AEyePlayerController::InteractPressed()
{
	if (bPlayerDead)
	{
		return;
	}
	if (ShopStation.IsValid())
	{
		CloseShop();
		return;
	}
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		if (AEyeDiscountStation* Station = AEyeDiscountStation::FindDockable(GetWorld(), Ship->GetActorLocation()))
		{
			OpenShop(Station);
		}
		else if (AEyeCathedralShip* Cathedral = FindBoardableCathedral())
		{
			BoardCathedral(Cathedral);
		}
		else
		{
			ExitShip(Ship);
		}
	}
	else if (GetPawn() && GetPawn() == PlayerBody.Get())
	{
		const float ExitDist = GetExitDistance();
		if (bBoarding && ExitDist >= 0.f && ExitDist < ExitRadius)
		{
			if (bCleared)
			{
				ReturnToShip();
			}
			else
			{
				ShowMessage(TEXT("La porta e' sigillata finche' il piano non e' purificato."));
			}
		}
		else if (AEyeShip* Near = FindBoardableShip())
		{
			EnterShip(Near);
		}
	}
}

void AEyePlayerController::NumberPressed(int32 Index)
{
	if (bPlayerDead)
	{
		return;
	}

	if (AEyeDiscountStation* Station = ShopStation.Get())
	{
		ShowMessage(Run->Buy(Index, Station->GetDealItem(), Station->GetDealPercent()), 3.f);
		return;
	}

	// Fuori dallo shop: 1 pistola, 2 Spaccacattedrali, 3 Eresia.
	AEyeCharacter* Body = PlayerBody.Get();
	if (Index <= 2 && Body && GetPawn() == Body)
	{
		if (Run->HasWeapon(Index))
		{
			Body->SetWeapon(static_cast<EEyeWeapon>(Index));
		}
		else
		{
			ShowMessage(TEXT("Arma non posseduta. Il Discount Spaziale ne ha di illegalissime."));
		}
	}
}

// -------------------------------------------------------------------- Nave

AEyeShip* AEyePlayerController::FindBoardableShip() const
{
	const AEyeCharacter* Body = PlayerBody.Get();
	if (!Body || GetPawn() != Body)
	{
		return nullptr;
	}
	for (TActorIterator<AEyeShip> It(GetWorld()); It; ++It)
	{
		if (FVector::DistSquared(It->GetActorLocation(), Body->GetActorLocation()) < FMath::Square(BoardDistance))
		{
			return *It;
		}
	}
	return nullptr;
}

void AEyePlayerController::EnterShip(AEyeShip* Ship)
{
	AEyeCharacter* Body = PlayerBody.Get();
	Powers->ForceEndAll();
	if (Body)
	{
		// Il corpo "sale a bordo": sparisce finche' non scendi.
		Body->GetCharacterMovement()->DisableMovement();
		Body->SetActorHiddenInGame(true);
		Body->SetActorEnableCollision(false);
	}
	Possess(Ship);
	SetControlRotation(Ship->GetActorRotation());
	ShowMessage(TEXT("W/S manetta  -  A/D rollio  -  SHIFT postbruciatore  -  SPAZIO impulso  -  F atterra"), 4.f);
}

void AEyePlayerController::ExitShip(AEyeShip* Ship)
{
	float Altitude = 0.f;
	AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), Ship->GetActorLocation(), &Altitude);
	const bool bOpenSpace = !Planet || FVector::Dist(Planet->GetActorLocation(), Ship->GetActorLocation()) > Planet->GetGravityRange();
	if (bOpenSpace)
	{
		// spazio aperto: si esce a fluttuare accanto alla nave (gravita' zero), la nave resta li'
		const FVector Side = Ship->GetActorRightVector();
		const FVector BodyPos = Ship->GetActorLocation() + Side * 650.f;
		const FRotator BodyRot = Ship->GetActorRotation();
		AEyeCharacter* Body = PlayerBody.Get();
		if (!Body)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			Body = GetWorld()->SpawnActor<AEyeCharacter>(AEyeCharacter::StaticClass(), BodyPos, BodyRot, Params);
		}
		else
		{
			Body->SetActorHiddenInGame(false);
			Body->SetActorEnableCollision(true);
			Body->SetActorLocationAndRotation(BodyPos, BodyRot, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (!Body) { return; }
		Ship->SetFlightInput(0.f, 0.f);
		Possess(Body);
		SetControlRotation(BodyRot);
		ShowMessage(TEXT("Fuori, nel vuoto: niente gravita'. WASD spinge dove guardi, SPAZIO in su, F per rientrare"));
		return;
	}
	if (Altitude > MaxLandingAltitude)
	{
		ShowMessage(TEXT("Troppo in alto: scendi vicino alla superficie di un pianeta"));
		return;
	}

	// Atterraggio automatico: la nave si appoggia al suolo.
	const FVector Up = Planet->GetUp(Ship->GetActorLocation());
	Ship->LandAt(Planet->GetSurfacePoint(Up), Up);

	// Il corpo scende accanto alla nave.
	const FVector Side = FVector::VectorPlaneProject(Ship->GetActorRightVector(), Up).GetSafeNormal();
	const FVector BodyDir = Planet->GetUp(Ship->GetActorLocation() + Side * 700.f);
	const FVector BodyPos = Planet->GetSurfacePoint(BodyDir) + BodyDir * 140.f;
	const FVector Forward = FVector::VectorPlaneProject(Ship->GetActorForwardVector(), BodyDir).GetSafeNormal();
	const FRotator BodyRot = FRotationMatrix::MakeFromXZ(Forward.IsNearlyZero() ? Side : Forward, BodyDir).Rotator();

	AEyeCharacter* Body = PlayerBody.Get();
	if (!Body)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		Body = GetWorld()->SpawnActor<AEyeCharacter>(AEyeCharacter::StaticClass(), BodyPos, BodyRot, Params);
	}
	else
	{
		Body->SetActorHiddenInGame(false);
		Body->SetActorEnableCollision(true);
		Body->SetActorLocationAndRotation(BodyPos, BodyRot, false, nullptr, ETeleportType::TeleportPhysics);
	}
	if (!Body)
	{
		return;
	}

	Body->GetCharacterMovement()->SetGravityDirection(-BodyDir);
	Body->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Possess(Body);
	SetControlRotation(BodyRot);
	LastFrameGravity = -BodyDir;
	ShowMessage(FString::Printf(TEXT("%s  -  F vicino alla nave per ripartire"), *Planet->PlanetName), 4.f);
}

// ------------------------------------------------------- Discount Spaziale

void AEyePlayerController::OpenShop(AEyeDiscountStation* Station)
{
	if (AEyeShip* Ship = GetPawn<AEyeShip>())
	{
		Ship->Halt();
	}
	Station->RollDeal();
	ShopStation = Station;
	bFireHeld = false;
}

void AEyePlayerController::CloseShop()
{
	ShopStation.Reset();
	ShowMessage(TEXT("Il commesso: \"Torna presto. O non tornare. Lo stipendio e' uguale.\""), 3.f);
}

// ----------------------------------------------------------- Run e morte

void AEyePlayerController::ShowMessage(const FString& Text, float Seconds)
{
	Message = Text;
	MessageTimeLeft = Seconds;
}

void AEyePlayerController::RestartPressed()
{
	RestartRun();
}

void AEyePlayerController::HandleBodyDied(AEyeCharacter* Victim)
{
	// Permadeath: il ciclo di Edward ricomincia.
	bPlayerDead = true;
	bFireHeld = false;
	ShopStation.Reset();
	Powers->ForceEndAll();
	GetWorldTimerManager().SetTimer(RestartTimer, this, &AEyePlayerController::RestartRun, RestartDelay, false);
}

void AEyePlayerController::HandleShipDestroyed()
{
	bPlayerDead = true;
	bFireHeld = false;
	bDebugAutopilot = false;
	ShopStation.Reset();
	GetWorldTimerManager().SetTimer(RestartTimer, this, &AEyePlayerController::RestartRun, RestartDelay + 1.f, false);
}

void AEyePlayerController::RestartRun()
{
	// Morte durante una run vera: il ciclo ricomincia nell'Universo, a mani vuote.
	if (Run->IsInRun())
	{
		if (UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this))
		{
			Carrier->Reset();
		}
		UGameplayStatics::OpenLevel(this, FName(UEyeRunCarrier::UniverseMap));
		return;
	}
	// Stanze di prova: ricarica la stessa mappa.
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

// ------------------------------------------------------------ Abbordaggio

AEyeCathedralShip* AEyePlayerController::FindBoardableCathedral() const
{
	// Versione pubblicata: senza il livello Ospedale le cattedrali non si abbordano.
	return nullptr;
}

float AEyePlayerController::GetExitDistance() const
{
	const AEyeEncounterDirector* Director = bBoarding ? AEyeEncounterDirector::Find(GetWorld()) : nullptr;
	const AEyeCharacter* Body = PlayerBody.Get();
	if (!Director || !Director->HasEntrance() || !Body)
	{
		return -1.f;
	}
	return FVector::Dist2D(Director->GetEntrance(), Body->GetActorLocation());
}

void AEyePlayerController::BoardCathedral(AEyeCathedralShip* Cathedral)
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this);
	if (!Ship || !Cathedral || !Carrier)
	{
		return;
	}
	FEyeRunState& State = Carrier->State;
	Run->SaveTo(State);

	// Al ritorno la nave ti aspetta poco piu' in la', ferma, rivolta alla cattedrale.
	const FVector Away = (Ship->GetActorLocation() - Cathedral->GetActorLocation()).GetSafeNormal();
	const FVector Loc = Ship->GetActorLocation() + Away * 6000.f;
	State.bHasShipReturn = true;
	State.ShipTransform = FTransform((Cathedral->GetActorLocation() - Loc).Rotation(), Loc);
	State.BoardedCathedral = Cathedral->GetName();

	UE_LOG(LogEye, Log, TEXT("Abbordaggio di %s: crediti %d, siringhe %d."), *State.BoardedCathedral, State.Credits, State.Syringes);
	UGameplayStatics::OpenLevel(this, FName(UEyeRunCarrier::BoardingMap));
}

void AEyePlayerController::ReturnToShip()
{
	UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this);
	if (!Carrier)
	{
		return;
	}
	Powers->ForceEndAll();
	FEyeRunState& State = Carrier->State;
	Run->SaveTo(State);
	State.PurifiedCathedrals.AddUnique(State.BoardedCathedral);
	UE_LOG(LogEye, Log, TEXT("Ritorno alla nave da %s: crediti %d, cattedrali purificate %d."),
		*State.BoardedCathedral, State.Credits, State.PurifiedCathedrals.Num());
	State.BoardedCathedral.Reset();
	UGameplayStatics::OpenLevel(this, FName(UEyeRunCarrier::UniverseMap));
}

void AEyePlayerController::ScheduleDebug(float Delay, TFunction<void()> Action)
{
	FTimerHandle H;
	GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, MoveTemp(Action)), Delay, false);
}

void AEyePlayerController::UpdateBoarding(float DeltaSeconds)
{
	UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this);
	const bool bAuto = Carrier && Carrier->State.bDebugAutoLoop;

	// Di ritorno nell'Universo: rimetti la nave dove l'avevi lasciata.
	if (bPendingShipReturn)
	{
		if (AEyeShip* Ship = GetPawn<AEyeShip>())
		{
			bPendingShipReturn = false;
			Ship->SetActorTransform(ShipReturnTransform, false, nullptr, ETeleportType::TeleportPhysics);
			Ship->Halt();
			SetControlRotation(ShipReturnTransform.Rotator());
			UE_LOG(LogEye, Log, TEXT("Nave ripresa in %s."), *ShipReturnTransform.GetLocation().ToString());

			if (bAuto)
			{
				// Test automatico: foto della cattedrale spenta, poi la nave esplode (permadeath -> nuovo ciclo).
				ScheduleDebug(2.5f, []() { TakeEyeShot(TEXT("21_ritorno")); });
				ScheduleDebug(4.f, [this]()
				{
					UE_LOG(LogEye, Log, TEXT("Giro completo: crediti %d, uccisioni %d. Ora la morte."), Run->GetCredits(), Run->GetKills());
					if (AEyeShip* S = GetPawn<AEyeShip>())
					{
						S->Explode(nullptr);
					}
				});
			}
		}
	}

	if (!bBoarding || bCleared || bPlayerDead || AEyeEncounterDirector::IsPending(GetWorld()) || !AEyeEncounterDirector::Find(GetWorld()))
	{
		return;
	}

	if (bAuto && !bAutoClearScheduled)
	{
		bAutoClearScheduled = true;
		ScheduleDebug(3.f, [this]() { EyeClear(); });
	}

	for (TActorIterator<AEyeEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && *It != GetPawn())
		{
			return; // qualcuno respira ancora
		}
	}

	// Piano purificato: premio, e la porta d'ingresso si accende.
	bCleared = true;
	Run->AddCredits(ClearReward, TEXT("PIANO PURIFICATO"));
	ShowMessage(FString::Printf(TEXT("PIANO PURIFICATO  +%d crediti  -  torna all'ingresso, segui il faro verde"), ClearReward), 6.f);
	if (AEyeEncounterDirector* Director = AEyeEncounterDirector::Find(GetWorld()))
	{
		Director->ShowExitBeacon();
	}
	UE_LOG(LogEye, Log, TEXT("Piano purificato: crediti %d, uccisioni %d."), Run->GetCredits(), Run->GetKills());

	if (bAuto)
	{
		ScheduleDebug(1.f, [this]()
		{
			// Foto: il faro dell'uscita visto da qualche metro.
			const AEyeEncounterDirector* Director = AEyeEncounterDirector::Find(GetWorld());
			AEyeCharacter* Body = PlayerBody.Get();
			if (Director && Body)
			{
				const FVector Exit = Director->GetEntrance();
				const FVector Dir = -Director->EntranceDirection.GetSafeNormal2D(); // verso l'interno, dove c'e' pavimento
				const FVector Spot = Exit + Dir * 700.f + FVector(0.f, 0.f, 95.f);
				Body->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
				SetControlRotation((Exit + FVector(0.f, 0.f, 150.f) - Spot).Rotation());
			}
		});
		ScheduleDebug(2.f, []() { TakeEyeShot(TEXT("20_uscita")); });
		ScheduleDebug(3.f, [this]() { EyeExit(); });
	}
}

void AEyePlayerController::EyeBoard(int32 AutoLoop)
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	AEyeCathedralShip* Best = nullptr;
	for (TActorIterator<AEyeCathedralShip> It(GetWorld()); It; ++It)
	{
		if (Ship && !It->IsPurified() && (!Best || FVector::Dist(It->GetActorLocation(), Ship->GetActorLocation()) < FVector::Dist(Best->GetActorLocation(), Ship->GetActorLocation())))
		{
			Best = *It;
		}
	}
	if (!Best)
	{
		UE_LOG(LogEye, Warning, TEXT("EyeBoard: nessuna nave o cattedrale."));
		return;
	}
	// Di fianco alla navata, fuori dal transetto.
	Ship->SetActorLocation(Best->GetActorLocation() + Best->GetActorRightVector() * Best->Unit * 12.f, false, nullptr, ETeleportType::TeleportPhysics);
	if (UEyeRunCarrier* Carrier = UEyeRunCarrier::Get(this))
	{
		Carrier->State.bDebugAutoLoop = AutoLoop != 0;
	}
	BoardCathedral(Best);
}

void AEyePlayerController::EyePlanetTest()
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	if (!Ship)
	{
		return;
	}
	auto Stats = [this](const TCHAR* Label)
	{
		const FVector Cam = PlayerCameraManager ? PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
		float Alt = 0.f;
		AEyePlanet* P = AEyePlanet::FindNearest(GetWorld(), Cam, &Alt);
		UE_LOG(LogEye, Log, TEXT("PlanetTest [%s]: %s quota %.2f km, pezzi %d, collisioni %d, in calcolo %d, %.0f fps"),
			Label, P ? *P->PlanetName : TEXT("-"), Alt / 100000.f, P ? P->GetVisibleChunkCount() : 0, P ? P->GetColliderCount() : 0,
			P ? P->GetPendingCount() : 0, 1.f / FMath::Max(FApp::GetDeltaTime(), 0.001));
	};
	AEyePlanet* Home = AEyePlanet::FindNearest(GetWorld(), Ship->GetActorLocation());
	AEyePlanet* Target = nullptr;
	for (TActorIterator<AEyePlanet> It(GetWorld()); It; ++It)
	{
		if (It->PlanetName.Contains(TEXT("Parvax")))
		{
			Target = *It;
		}
	}
	if (!Home || !Target)
	{
		return;
	}
	// Test automatico: la tastiera non deve interferire (la finestra prende il fuoco).
	DisableInput(this);

	ScheduleDebug(4.f, [Stats]() { Stats(TEXT("orbita")); TakeEyeShot(TEXT("30_orbita")); });
	ScheduleDebug(5.f, [this, Home]()
	{
		// Volo basso: 1,5 km sopra il lato illuminato (sole a ~55 gradi), guardando l'orizzonte.
		AEyeShip* S = GetPawn<AEyeShip>();
		FVector ToSun = FVector::UpVector;
		for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		{
			if (It->GetLightComponent() && It->GetLightComponent()->IsUsedAsAtmosphereSunLight())
			{
				ToSun = -It->GetActorForwardVector();
			}
		}
		FVector T1, T2;
		ToSun.FindBestAxisVectors(T1, T2);
		const FVector Dir = (ToSun + T1 * 0.7f).GetSafeNormal();
		const FVector Pos = Home->GetSurfacePoint(Dir) + Dir * 150000.f;
		const FVector Fwd = FVector::VectorPlaneProject(T2, Dir).GetSafeNormal();
		const FRotator Rot = FRotationMatrix::MakeFromXZ(Fwd - Dir * 0.15f, Dir).Rotator();
		S->SetActorLocationAndRotation(Pos, Rot, false, nullptr, ETeleportType::TeleportPhysics);
		S->Halt();
		SetControlRotation(Rot);
	});
	ScheduleDebug(12.f, [Stats]() { Stats(TEXT("volo basso")); TakeEyeShot(TEXT("31_volo")); });
	ScheduleDebug(13.f, [this]() { EyeLand(); });
	ScheduleDebug(19.f, [this, Home, Stats]()
	{
		// A terra: guarda l'orizzonte.
		if (APawn* Body = GetPawn())
		{
			const FVector Up = Home->GetUp(Body->GetActorLocation());
			FVector T1, T2;
			Up.FindBestAxisVectors(T1, T2);
			SetControlRotation(FRotationMatrix::MakeFromXZ(T1 + Up * 0.05f, Up).Rotator());
		}
		Stats(TEXT("a terra"));
	});
	ScheduleDebug(20.f, []() { TakeEyeShot(TEXT("32_terra")); });
	ScheduleDebug(21.f, [this, Home]()
	{
		// Al villaggio: davanti ai ballerini (con un po' di siringhe: le guardie sparano).
		if (APawn* Body = GetPawn())
		{
			if (AEyeCharacter* C = Cast<AEyeCharacter>(Body))
			{
				C->Shields = 50;
			}
			// Guardie ferme per la foto.
			for (TActorIterator<AEyeEnemy> It(GetWorld()); It; ++It)
			{
				if (AController* AI = It->GetController())
				{
					AI->SetActorTickEnabled(false);
				}
			}
			const FVector Village = Home->GetVillageLocation();
			const FVector Up = Home->GetUp(Village);
			FVector T1, T2;
			Up.FindBestAxisVectors(T1, T2);
			const FVector Spot = Home->GetSurfacePoint((Up * Home->Radius + T1 * 2600.f).GetSafeNormal()) + Up * 200.f;
			Body->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
		}
	});
	ScheduleDebug(23.f, [this, Home]()
	{
		// Dopo il teletrasporto la gravita' e' cambiata: ora si puo' puntare la vista.
		if (APawn* Body = GetPawn())
		{
			const FVector Up = Home->GetUp(Body->GetActorLocation());
			const FVector Look = FVector::VectorPlaneProject(Home->GetVillageLocation() - Body->GetActorLocation(), Up).GetSafeNormal();
			SetControlRotation(FRotationMatrix::MakeFromXZ(Look - Up * 0.08f, Up).Rotator());
		}
	});
	ScheduleDebug(25.f, [Stats]() { Stats(TEXT("villaggio")); TakeEyeShot(TEXT("33_villaggio")); });
	ScheduleDebug(26.f, [this, Home, Target]()
	{
		// Di nuovo in nave, fuori dall'atmosfera, impulso verso Parvax (senza Cherubini attorno).
		for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It)
		{
			It->Destroy();
		}
		for (TActorIterator<AEyeShip> It(GetWorld()); It; ++It)
		{
			EnterShip(*It);
			const FVector Up = Home->GetUp(It->GetActorLocation());
			const FVector Pos = Home->GetActorLocation() + Up * (Home->Radius + 2500000.f);
			const FRotator Rot = (Target->GetActorLocation() - Pos).Rotation();
			It->SetActorLocationAndRotation(Pos, Rot, false, nullptr, ETeleportType::TeleportPhysics);
			SetControlRotation(Rot);
			break;
		}
	});
	ScheduleDebug(27.5f, [this]()
	{
		// La pattuglia arriva appena risali in nave: via anche quella, poi impulso.
		for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It)
		{
			It->Destroy();
		}
		if (AEyeShip* S = GetPawn<AEyeShip>())
		{
			S->TogglePulse();
		}
	});
	for (int32 i = 0; i < 32; ++i)
	{
		ScheduleDebug(28.f + i, [this]()
		{
			if (AEyeShip* S = GetPawn<AEyeShip>())
			{
				UE_LOG(LogEye, Log, TEXT("PlanetTest impulso: %.2f km/s, ostacolo a %.1f km, impulso %s"),
					S->GetSpeed() / 100000.f, S->GetPulseClearance() / 100000.f, S->IsPulsing() ? TEXT("acceso") : TEXT("spento"));
			}
		});
	}
	ScheduleDebug(58.f, [Stats]() { Stats(TEXT("Parvax")); TakeEyeShot(TEXT("34_parvax")); });
	ScheduleDebug(61.f, [this]() { ConsoleCommand(TEXT("quit")); });
}

void AEyePlayerController::EyeClear()
{
	int32 Count = 0;
	for (TActorIterator<AEyeEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && *It != GetPawn())
		{
			It->Die(FMath::VRand(), PlayerBody.Get(), true);
			++Count;
		}
	}
	UE_LOG(LogEye, Log, TEXT("EyeClear: %d nemici eliminati."), Count);
}

void AEyePlayerController::EyeExit()
{
	if (!bBoarding)
	{
		return;
	}
	if (!bCleared)
	{
		EyeClear();
		UpdateBoarding(0.f);
	}
	ReturnToShip();
}

// ------------------------------------------------------------------ Debug

void AEyePlayerController::EyeLand()
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	AEyePlanet* Planet = Ship ? AEyePlanet::FindNearest(GetWorld(), Ship->GetActorLocation()) : nullptr;
	if (!Ship || !Planet)
	{
		return;
	}
	const FVector Up = Planet->GetUp(Ship->GetActorLocation());
	Ship->LandAt(Planet->GetSurfacePoint(Up), Up);
	ExitShip(Ship);

	// Dopo qualche secondo controlla che il corpo sia ancora in piedi sul pianeta.
	FTimerHandle Check;
	GetWorldTimerManager().SetTimer(Check, FTimerDelegate::CreateWeakLambda(this, [this, Planet]()
	{
		if (AEyeCharacter* Body = PlayerBody.Get())
		{
			const FVector BodyUp = Planet->GetUp(Body->GetActorLocation());
			UE_LOG(LogEye, Log, TEXT("EyeLand: quota %.0f uu, allineamento su/corpo %.3f, modalita' %d (1 = cammina)"),
				Planet->GetAltitude(Body->GetActorLocation()),
				FVector::DotProduct(BodyUp, Body->GetActorUpVector()),
				(int32)Body->GetCharacterMovement()->MovementMode);
		}
	}), 3.f, false);
}

void AEyePlayerController::EyeCredits(int32 Amount)
{
	Run->AddCredits(Amount, TEXT("debug"));
}

void AEyePlayerController::EyeShop()
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	TActorIterator<AEyeDiscountStation> It(GetWorld());
	if (!Ship || !It)
	{
		return;
	}
	Ship->SetActorLocation(It->GetActorTransform().TransformPosition(FVector(9000.f, 0.f, 0.f)));
	OpenShop(*It);

	// Autotest: prova a comprare tutto e registra l'esito nel log.
	for (int32 i = 0; i < UEyeRunComponent::GetCatalog().Num(); ++i)
	{
		const FString Result = Run->Buy(i, It->GetDealItem(), It->GetDealPercent());
		UE_LOG(LogEye, Log, TEXT("EyeShop [%d]: %s  -> crediti rimasti %d"), i + 1, *Result, Run->GetCredits());
	}
}

void AEyePlayerController::EyeDogfight(int32 Autopilot)
{
	AEyeShip* Ship = GetPawn<AEyeShip>();
	if (!Ship)
	{
		return;
	}
	const FVector Ahead = Ship->GetActorLocation() + Ship->GetActorForwardVector() * 25000.f;
	AEyeEnemyFighter::SpawnSquad(GetWorld(), Ahead, Ship->GetActorLocation(), 3, 15000.f);
	bDebugAutopilot = Autopilot != 0;
	DebugLogUntil = GetWorld()->GetTimeSeconds() + 40.f;
	DebugNextLog = 0.f;
	UE_LOG(LogEye, Log, TEXT("EyeDogfight: 3 Cherubini, autopilota %s"), bDebugAutopilot ? TEXT("si") : TEXT("no"));
}

void AEyePlayerController::UpdateDebugDogfight(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds();
	AEyeShip* Ship = GetPawn<AEyeShip>();
	if (!Ship || Now > DebugLogUntil)
	{
		return;
	}

	if (bDebugAutopilot && !Ship->IsDestroyed())
	{
		// Insegue il Cherubino piu' vicino e spara quando l'ha nel mirino.
		AEyeEnemyFighter* Best = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It)
		{
			const float D = FVector::Dist(It->GetActorLocation(), Ship->GetActorLocation());
			if (!It->IsDead() && D < BestDist)
			{
				Best = *It;
				BestDist = D;
			}
		}
		if (Best)
		{
			const FVector Aim = Best->GetActorLocation() + (Best->GetVelocity() - Ship->GetVelocity()) * (BestDist / Ship->BulletSpeed);
			const FVector ToAim = Aim - Ship->GetActorLocation();
			Ship->DebugTurnTowards(ToAim, DeltaSeconds);
			if (Ship->GetThrottle() < 0.45f)
			{
				Ship->SetFlightInput(1.f, 0.f);
			}
			if (BestDist < 30000.f && FVector::DotProduct(Ship->GetActorForwardVector(), ToAim.GetSafeNormal()) > FMath::Cos(FMath::DegreesToRadians(3.f)))
			{
				Ship->Fire();
			}
		}
	}

	if (Now >= DebugNextLog)
	{
		DebugNextLog = Now + 3.f;
		UE_LOG(LogEye, Log, TEXT("EyeDogfight: cherubini vivi %d, scafo %d/%d, crediti %d"),
			AEyeEnemyFighter::CountAlive(GetWorld()), Ship->GetHullPoints(), Ship->MaxHullPoints, Run->GetCredits());
	}
}

void AEyePlayerController::EyeScreens()
{
	struct FStep { float Time; TFunction<void()> Action; };
	auto Shot = [](const TCHAR* Name)
	{
		const FString File = FPaths::ProjectSavedDir() / TEXT("Screenshots/Eye") / FString(Name) + TEXT(".png");
		FScreenshotRequest::RequestScreenshot(File, true, false);
		UE_LOG(LogEye, Log, TEXT("EyeScreens: %s"), *File);
	};
	TArray<FStep> Steps;
	if (GetPawn<AEyeCharacter>())
	{
		// Livello a piedi (Ospedale, arena): armi, spada, nemico da vicino, ragdoll.
		auto NearestEnemy = [this]() -> AEyeCharacter*
		{
			AEyeCharacter* Best = nullptr;
			const APawn* Me = GetPawn();
			for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
			{
				if (*It != Me && !It->IsDead() && (!Best || FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) < FVector::Dist(Best->GetActorLocation(), Me->GetActorLocation())))
				{
					Best = *It;
				}
			}
			return Best;
		};
		Steps.Add({ 5.0f, [Shot]() { Shot(TEXT("10_fps")); } });
		Steps.Add({ 6.0f, [this]() { if (AEyeCharacter* C = GetPawn<AEyeCharacter>()) { C->MeleeAttack(GetControlRotation()); } } });
		Steps.Add({ 6.1f, [Shot]() { Shot(TEXT("11_spada")); } });
		Steps.Add({ 8.0f, [this, NearestEnemy]()
		{
			AEyeCharacter* E = NearestEnemy();
			APawn* Me = GetPawn();
			if (E && Me)
			{
				if (AController* AI = E->GetController())
				{
					AI->SetActorTickEnabled(false); // fermo per la foto
				}
				const FVector Spot = E->GetActorLocation() + E->GetActorForwardVector() * 350.f;
				Me->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
				SetControlRotation((E->GetActorLocation() - Spot).Rotation());
			}
		} });
		Steps.Add({ 8.6f, [Shot]() { Shot(TEXT("12_nemico")); } });
		Steps.Add({ 9.0f, [this, NearestEnemy]() { if (AEyeCharacter* E = NearestEnemy()) { E->Die(GetControlRotation().Vector(), GetPawn()); } } });
		Steps.Add({ 9.8f, [Shot]() { Shot(TEXT("13_ragdoll")); } });
		Steps.Add({ 11.0f, [this]() { ConsoleCommand(TEXT("quit")); } });
	}
	else
	{
	Steps.Add({ 1.0f, [this]()
	{
		if (AEyeShip* Ship = GetPawn<AEyeShip>())
		{
			Ship->SetFlightInput(1.f, 0.f);
			AEyeEnemyFighter::SpawnSquad(GetWorld(), Ship->GetActorLocation() + Ship->GetActorForwardVector() * 30000.f + Ship->GetActorUpVector() * 3000.f,
				Ship->GetActorLocation(), 3, 2000.f);
		}
	} });
	Steps.Add({ 2.2f, [Shot]() { Shot(TEXT("01_cabina")); } });
	Steps.Add({ 3.5f, [this]() { if (AEyeShip* Ship = GetPawn<AEyeShip>()) { Ship->ToggleView(); } } });
	Steps.Add({ 4.5f, [Shot]() { Shot(TEXT("02_esterna")); } });
	Steps.Add({ 5.5f, [this]() { if (AEyeShip* Ship = GetPawn<AEyeShip>()) { Ship->ToggleView(); } EyeShop(); } });
	Steps.Add({ 7.0f, [Shot]() { Shot(TEXT("03_negozio")); } });
	Steps.Add({ 8.0f, [this]() { CloseShop(); for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It) { It->Destroy(); } EyeLand(); } });
	Steps.Add({ 11.0f, [Shot]() { Shot(TEXT("04_pianeta")); } });
	Steps.Add({ 12.5f, [this]()
	{
		// guarda verso l'orizzonte
		SetControlRotation(GetControlRotation() + FRotator(15.f, 120.f, 0.f));
	} });
	Steps.Add({ 13.5f, [Shot]() { Shot(TEXT("05_pianeta_orizzonte")); } });
	Steps.Add({ 15.0f, [this]() { ConsoleCommand(TEXT("quit")); } });
	}

	for (FStep& S : Steps)
	{
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, MoveTemp(S.Action)), S.Time, false);
	}
}
