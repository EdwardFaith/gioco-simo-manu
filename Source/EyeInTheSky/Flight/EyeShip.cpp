#include "Flight/EyeShip.h"
#include "EyeInTheSky.h"
#include "Combat/EyeProjectile.h"
#include "Core/EyeAssets.h"
#include "Core/EyePlayerController.h"
#include "Flight/EyeEnemyFighter.h"
#include "Flight/EyeExplosion.h"
#include "Roguelite/EyeDiscountStation.h"
#include "World/EyeCathedralShip.h"
#include "World/EyePlanet.h"
#include "EngineUtils.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"

AEyeShip::AEyeShip()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
	Hull->SetBoxExtent(FVector(420.f, 420.f, 90.f));
	Hull->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Hull;

	// --- Forma della nave (forme base, misure in uu) ---
	// Fusoliera, muso, cabina
	HullParts.Add(AddPart(TEXT("Fuselage"), TEXT("Cube"), FVector(0, 0, 0), FRotator::ZeroRotator, FVector(6.f, 1.9f, 0.9f)));
	HullParts.Add(AddPart(TEXT("Nose"), TEXT("Cone"), FVector(390, 0, 0), FRotator(-90.f, 0, 0), FVector(1.f, 0.9f, 1.9f)));
	HullParts.Add(AddPart(TEXT("Spine"), TEXT("Cube"), FVector(-80, 0, 60), FRotator::ZeroRotator, FVector(3.5f, 0.9f, 0.5f)));
	Cockpit = AddPart(TEXT("Cockpit"), TEXT("Sphere"), FVector(170, 0, 55), FRotator::ZeroRotator, FVector(1.8f, 1.f, 0.7f));
	// Ali a freccia
	HullParts.Add(AddPart(TEXT("WingL"), TEXT("Cube"), FVector(-120, -330, -10), FRotator(0, 18.f, 0), FVector(3.2f, 4.2f, 0.22f)));
	HullParts.Add(AddPart(TEXT("WingR"), TEXT("Cube"), FVector(-120, 330, -10), FRotator(0, -18.f, 0), FVector(3.2f, 4.2f, 0.22f)));
	// Deriva
	HullParts.Add(AddPart(TEXT("Fin"), TEXT("Cube"), FVector(-260, 0, 120), FRotator(0, 0, 0), FVector(1.6f, 0.12f, 1.4f)));
	// Motori
	HullParts.Add(AddPart(TEXT("EngineL"), TEXT("Cylinder"), FVector(-300, -170, 0), FRotator(90.f, 0, 0), FVector(0.85f, 0.85f, 2.f)));
	HullParts.Add(AddPart(TEXT("EngineR"), TEXT("Cylinder"), FVector(-300, 170, 0), FRotator(90.f, 0, 0), FVector(0.85f, 0.85f, 2.f)));
	// Profili neon: punte delle ali e linea dorsale
	TrimParts.Add(AddPart(TEXT("TrimL"), TEXT("Cube"), FVector(-150, -540, 0), FRotator(0, 18.f, 0), FVector(2.6f, 0.08f, 0.08f)));
	TrimParts.Add(AddPart(TEXT("TrimR"), TEXT("Cube"), FVector(-150, 540, 0), FRotator(0, -18.f, 0), FVector(2.6f, 0.08f, 0.08f)));
	TrimParts.Add(AddPart(TEXT("TrimSpine"), TEXT("Cube"), FVector(-80, 0, 87), FRotator::ZeroRotator, FVector(3.4f, 0.06f, 0.06f)));
	TrimParts.Add(AddPart(TEXT("TrimFin"), TEXT("Cube"), FVector(-260, 0, 192), FRotator::ZeroRotator, FVector(1.6f, 0.14f, 0.05f)));
	// Fiamme dei motori (si allungano con la manetta)
	Flames.Add(AddPart(TEXT("FlameL"), TEXT("Cone"), FVector(-460, -170, 0), FRotator(90.f, 0, 0), FVector(0.7f, 0.7f, 1.f)));
	Flames.Add(AddPart(TEXT("FlameR"), TEXT("Cone"), FVector(-460, 170, 0), FRotator(90.f, 0, 0), FVector(0.7f, 0.7f, 1.f)));
	for (UStaticMeshComponent* F : Flames)
	{
		F->SetCastShadow(false);
	}

	for (int32 i = 0; i < 2; ++i)
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("EngineLight_%d"), i));
		L->SetupAttachment(Hull);
		L->SetRelativeLocation(FVector(-560, i == 0 ? -170 : 170, 0));
		L->SetIntensityUnits(ELightUnits::Unitless);
		L->SetIntensity(20000.f);
		L->SetAttenuationRadius(1500.f);
		L->SetLightColor(FLinearColor(0.1f, 0.8f, 1.f));
		L->SetCastShadows(false);
		EngineLights.Add(L);
	}

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(Hull);
	CameraArm->TargetArmLength = 1700.f;
	CameraArm->SocketOffset = FVector(0.f, 0.f, 380.f);
	CameraArm->bDoCollisionTest = false;
	CameraArm->bEnableCameraLag = true;
	CameraArm->CameraLagSpeed = 12.f;
	CameraArm->bEnableCameraRotationLag = true;
	CameraArm->CameraRotationLagSpeed = 7.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm);
	Camera->SetFieldOfView(95.f);
	Camera->SetRelativeRotation(FRotator(-8.f, 0.f, 0.f));

	// --- Cabina: la visuale di default e' in prima persona ---
	CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
	CockpitCamera->SetupAttachment(Hull);
	CockpitCamera->SetRelativeLocation(CockpitEye);
	CockpitCamera->SetFieldOfView(100.f);

	auto FramePart = [this](const TCHAR* Name, const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale, bool bNeon)
	{
		UStaticMeshComponent* C = AddPart(Name, Shape, Loc, Rot, Scale);
		C->SetCastShadow(false);
		(bNeon ? CockpitNeon : CockpitFrame).Add(C);
	};
	// Montanti del tettuccio (partono dal davanzale e salgono oltre la testa)
	FramePart(TEXT("StrutL"), TEXT("Cube"), FVector(295, -48, 100), FRotator(-48.f, 0, 0), FVector(1.3f, 0.05f, 0.05f), false);
	FramePart(TEXT("StrutR"), TEXT("Cube"), FVector(295, 48, 100), FRotator(-48.f, 0, 0), FVector(1.3f, 0.05f, 0.05f), false);
	FramePart(TEXT("StrutTrimL"), TEXT("Cube"), FVector(295, -45, 100), FRotator(-48.f, 0, 0), FVector(1.3f, 0.012f, 0.012f), true);
	FramePart(TEXT("StrutTrimR"), TEXT("Cube"), FVector(295, 45, 100), FRotator(-48.f, 0, 0), FVector(1.3f, 0.012f, 0.012f), true);
	FramePart(TEXT("Sill"), TEXT("Cube"), FVector(338, 0, 52), FRotator::ZeroRotator, FVector(0.05f, 0.98f, 0.05f), false);
	// Cruscotto con strumenti al neon
	FramePart(TEXT("Dash"), TEXT("Cube"), FVector(290, 0, 49), FRotator(8.f, 0, 0), FVector(0.6f, 1.1f, 0.22f), false);
	FramePart(TEXT("DashStrip"), TEXT("Cube"), FVector(262, 0, 61), FRotator(8.f, 0, 0), FVector(0.02f, 1.0f, 0.015f), true);
	FramePart(TEXT("ScreenL"), TEXT("Cube"), FVector(282, -30, 62), FRotator(8.f, 0, 0), FVector(0.22f, 0.3f, 0.01f), true);
	FramePart(TEXT("ScreenR"), TEXT("Cube"), FVector(282, 30, 62), FRotator(8.f, 0, 0), FVector(0.22f, 0.3f, 0.01f), true);

	// --- Polvere spaziale (posizioni nel mondo, non segue la nave) ---
	Dust = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dust"));
	Dust->SetupAttachment(Hull);
	Dust->SetUsingAbsoluteLocation(true);
	Dust->SetUsingAbsoluteRotation(true);
	Dust->SetUsingAbsoluteScale(true);
	Dust->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dust->SetCastShadow(false);
}

UStaticMeshComponent* AEyeShip::AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	C->SetupAttachment(Hull);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(Loc, Rot);
	C->SetRelativeScale3D(Scale);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return C;
}

void AEyeShip::BeginPlay()
{
	Super::BeginPlay();

	for (UStaticMeshComponent* P : HullParts)
	{
		EyeAssets::ApplySurface(P, FLinearColor(0.035f, 0.035f, 0.045f), 0.3f, 0.85f);
	}
	for (UStaticMeshComponent* P : TrimParts)
	{
		EyeAssets::ApplyNeon(P, FLinearColor(1.f, 0.08f, 0.75f), 15.f);
	}
	EyeAssets::ApplyNeon(Cockpit, FLinearColor(0.05f, 0.7f, 1.f), 1.5f);
	for (UStaticMeshComponent* F : Flames)
	{
		EyeAssets::ApplyNeon(F, FLinearColor(0.1f, 0.8f, 1.f), 25.f);
	}
	for (UStaticMeshComponent* P : CockpitFrame)
	{
		EyeAssets::ApplySurface(P, FLinearColor(0.02f, 0.02f, 0.025f), 0.4f, 0.7f);
	}
	for (int32 i = 0; i < CockpitNeon.Num(); ++i)
	{
		EyeAssets::ApplyNeon(CockpitNeon[i], i % 2 ? FLinearColor(0.05f, 0.8f, 1.f) : FLinearColor(1.f, 0.1f, 0.8f), 6.f);
	}

	HullPoints = MaxHullPoints;

	// Polvere: puntini sparsi attorno alla nave che diventano scie con la velocita'.
	Dust->SetWorldLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	Dust->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	EyeAssets::ApplyNeon(Dust, FLinearColor(0.6f, 0.75f, 1.f), 1.5f);
	for (int32 i = 0; i < DustCount; ++i)
	{
		DustPoints.Add(GetActorLocation() + FMath::VRand() * FMath::FRandRange(500.f, DustRadius));
		Dust->AddInstance(FTransform(DustPoints.Last()), true);
	}

	ApplyView();
}

void AEyeShip::ToggleView()
{
	bFirstPerson = !bFirstPerson;
	ApplyView();
}

void AEyeShip::ApplyView()
{
	Camera->SetActive(!bFirstPerson);
	CockpitCamera->SetActive(bFirstPerson);
	Cockpit->SetVisibility(!bFirstPerson);
	for (UStaticMeshComponent* P : CockpitFrame) { P->SetVisibility(bFirstPerson); }
	for (UStaticMeshComponent* P : CockpitNeon)  { P->SetVisibility(bFirstPerson); }
}

void AEyeShip::UpdateDust()
{
	const FVector Center = (bFirstPerson ? CockpitCamera : Camera)->GetComponentLocation();
	const float Speed = Velocity.Size();
	const FVector Dir = Speed > 100.f ? Velocity / Speed : GetActorForwardVector();
	const FQuat Rot = Dir.ToOrientationQuat();
	const FVector Scale(0.03f + Speed / 30000.f * 1.2f, 0.03f, 0.03f);

	TArray<FTransform> Transforms;
	Transforms.Reserve(DustPoints.Num());
	for (FVector& P : DustPoints)
	{
		if (FVector::DistSquared(P, Center) > FMath::Square(DustRadius))
		{
			// Rinasce davanti, cosi' ti viene incontro.
			P = Center + Dir * DustRadius * 0.85f + FMath::VRand() * DustRadius * 0.5f;
		}
		Transforms.Add(FTransform(Rot, P, Scale));
	}
	Dust->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
}

void AEyeShip::DebugTurnTowards(const FVector& Direction, float DeltaSeconds)
{
	const FVector Want = Direction.GetSafeNormal();
	const FVector Fwd = GetActorForwardVector();
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd, Want), -1.f, 1.f));
	const float Step = FMath::DegreesToRadians(150.f) * DeltaSeconds;
	FVector NewFwd = Want;
	if (Angle > Step)
	{
		FVector Axis = FVector::CrossProduct(Fwd, Want).GetSafeNormal();
		NewFwd = FQuat(Axis.IsNearlyZero() ? GetActorUpVector() : Axis, Step).RotateVector(Fwd);
	}
	SetActorRotation(FRotationMatrix::MakeFromXZ(NewFwd, GetActorUpVector()).Rotator());
}

void AEyeShip::TakeHit(const FVector& Direction, AActor* By)
{
	if (bDestroyed || LocalTime - LastHitTime < 0.12f)
	{
		return;
	}
	LastHitTime = LocalTime;
	--HullPoints;
	Velocity += Direction * 2500.f; // il colpo ti sposta
	AEyeExplosion::Spawn(GetWorld(), GetActorLocation() - Direction * 250.f, Velocity, FLinearColor(1.f, 0.4f, 0.1f), 220.f, 3, FLinearColor(0.05f, 0.05f, 0.06f));
	UE_LOG(LogEye, Log, TEXT("Nave colpita da %s: scafo %d/%d"), By ? *By->GetName() : TEXT("?"), HullPoints, MaxHullPoints);

	if (HullPoints <= 0)
	{
		Explode(By);
	}
	else if (AEyePlayerController* PC = Cast<AEyePlayerController>(GetController()))
	{
		PC->ShowMessage(HullPoints == 1 ? TEXT("SCAFO CRITICO - scappa!") : TEXT("Colpito!"), 1.f);
	}
}

void AEyeShip::Explode(AActor* By)
{
	bDestroyed = true;
	HullPoints = 0;
	AEyeExplosion::Spawn(GetWorld(), GetActorLocation(), Velocity, FLinearColor(1.f, 0.15f, 0.7f), 1600.f, 22, FLinearColor(0.04f, 0.04f, 0.05f));
	UE_LOG(LogEye, Log, TEXT("Nave di Edward distrutta da %s."), By ? *By->GetName() : TEXT("?"));

	// Nasconde la nave e guarda l'esplosione da fuori.
	for (UActorComponent* C : GetComponents())
	{
		if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C))
		{
			M->SetVisibility(false);
		}
	}
	for (UPointLightComponent* L : EngineLights)
	{
		L->SetVisibility(false);
	}
	SetActorEnableCollision(false);
	bFirstPerson = false;
	Camera->SetActive(true);
	CockpitCamera->SetActive(false);
	Velocity *= 0.2f;

	if (AEyePlayerController* PC = Cast<AEyePlayerController>(GetController()))
	{
		PC->HandleShipDestroyed();
	}
}

void AEyeShip::AddSteer(const FVector2D& MouseDelta)
{
	PendingSteer += MouseDelta;
}

void AEyeShip::SetFlightInput(float InThrottle, float InRoll)
{
	ThrottleInput = InThrottle;
	RollInput = InRoll;
}

void AEyeShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	LocalTime += DeltaSeconds;

	if (bDestroyed)
	{
		AddActorWorldOffset(Velocity * DeltaSeconds);
		return;
	}

	// Lo scafo si ripara da solo se resti un po' senza essere colpito.
	if (HullPoints < MaxHullPoints && GetTimeSinceHit() > RepairDelay && LocalTime - LastRepairTime > RepairInterval)
	{
		++HullPoints;
		LastRepairTime = LocalTime;
	}

	if (IsPlayerControlled())
	{
		// Manetta e rotazione.
		Throttle = FMath::Clamp(Throttle + ThrottleInput * ThrottleRate * DeltaSeconds, 0.f, 1.f);
		const FRotator Turn(PendingSteer.Y * MouseTurn, PendingSteer.X * MouseTurn, RollInput * RollRate * DeltaSeconds);
		AddActorLocalRotation(Turn.Quaternion());
	}
	ThrottleInput = 0.f;
	RollInput = 0.f;
	PendingSteer = FVector2D::ZeroVector;

	if (bPulse)
	{
		// Impulso: velocita' pari alla distanza dall'ostacolo (al secondo), al massimo PulseSpeed.
		// Avvicinandosi rallenta da sola e non si schianta mai.
		bool bInterdicted = false;
		const float Clearance = GetPulseClearance(&bInterdicted);
		if (bInterdicted)
		{
			StopPulse(TEXT("INTERDIZIONE: Cherubini in arrivo"));
		}
		else if (Clearance < PulseMinClearance)
		{
			StopPulse(TEXT("Impulso spento: sei arrivato"));
		}
		else
		{
			const float Target = FMath::Min(PulseSpeed, Clearance);
			if (Target < Velocity.Size())
			{
				Velocity = GetActorForwardVector() * Target;
			}
			else
			{
				Velocity = FMath::VInterpTo(Velocity, GetActorForwardVector() * Target, DeltaSeconds, 1.5f);
			}
		}
	}
	if (!bPulse)
	{
		// Velocita': tende alla direzione del muso (volo arcade, niente derapate lunghe).
		const float TargetSpeed = Throttle * (bBoost ? BoostSpeed : MaxSpeed);
		const float Rate = Velocity.Size() > BoostSpeed * 1.2f ? 3.f : (bBoost ? 0.8f : Responsiveness);
		Velocity = FMath::VInterpTo(Velocity, GetActorForwardVector() * TargetSpeed, DeltaSeconds, Rate);
	}

	if (!Velocity.IsNearlyZero())
	{
		FHitResult Hit;
		AddActorWorldOffset(Velocity * DeltaSeconds, true, &Hit);
		if (AEyeProjectile* Bullet = Cast<AEyeProjectile>(Hit.GetActor()))
		{
			// Colpo nemico preso "di muso": danno, poi prosegui.
			TakeHit(Velocity.GetSafeNormal(), Bullet->GetOwner());
			Bullet->Destroy();
			AddActorWorldOffset(Velocity * DeltaSeconds * (1.f - Hit.Time));
		}
		else if (Hit.bBlockingHit)
		{
			// Strisci sul terreno invece di fermarti di colpo.
			Velocity = FVector::VectorPlaneProject(Velocity, Hit.Normal) * 0.3f;
			Throttle = FMath::Min(Throttle, 0.15f);
		}
	}

	// Suolo dei pianeti: la nave non entra mai nel terreno (anche se la tessera di collisione non e' ancora pronta).
	float Altitude = 0.f;
	if (AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), GetActorLocation(), &Altitude); Planet && Altitude < 150.f)
	{
		const FVector Up = Planet->GetUp(GetActorLocation());
		SetActorLocation(Planet->GetSurfacePoint(Up) + Up * 150.f);
		if (FVector::DotProduct(Velocity, Up) < 0.f)
		{
			Velocity = FVector::VectorPlaneProject(Velocity, Up) * 0.5f;
			Throttle = FMath::Min(Throttle, 0.3f);
		}
	}

	// Fiamme e luci dei motori seguono la manetta.
	const float Power = bPulse ? 3.f : Throttle * (bBoost ? 2.2f : 1.f);
	for (UStaticMeshComponent* F : Flames)
	{
		F->SetRelativeScale3D(FVector(0.7f, 0.7f, 0.2f + Power * 2.5f + FMath::FRandRange(0.f, 0.15f)));
		F->SetRelativeLocation(FVector(-420.f - Power * 125.f, F->GetRelativeLocation().Y, 0.f));
	}
	for (UPointLightComponent* L : EngineLights)
	{
		L->SetIntensity(4000.f + Power * 40000.f);
	}

	// Cabina che trema quando ti colpiscono o col postbruciatore.
	const float Shake = FMath::Max(0.f, 0.35f - GetTimeSinceHit()) * 40.f + (IsBoosting() ? 1.5f : 0.f);
	CockpitCamera->SetRelativeLocation(CockpitEye + FMath::VRand() * Shake);

	UpdateDust();
}

void AEyeShip::Fire()
{
	if (LocalTime - LastFireTime < FireInterval)
	{
		return;
	}
	LastFireTime = LocalTime;
	bLeftGun = !bLeftGun;

	const FVector Muzzle = GetActorTransform().TransformPosition(FVector(150.f, bLeftGun ? -420.f : 420.f, -10.f));
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AEyeProjectile* P = GetWorld()->SpawnActor<AEyeProjectile>(Muzzle, GetActorRotation(), Params))
	{
		P->SetActorScale3D(FVector(8.f));
		P->Launch(this, Velocity + GetActorForwardVector() * BulletSpeed, FLinearColor(1.f, 0.1f, 0.8f));
		Hull->IgnoreActorWhenMoving(P, true); // non rallentare sui tuoi stessi colpi
	}
}

void AEyeShip::TogglePulse()
{
	if (bPulse)
	{
		StopPulse(TEXT("Impulso spento"));
		return;
	}
	bool bInterdicted = false;
	const float Clearance = GetPulseClearance(&bInterdicted);
	AEyePlayerController* PC = Cast<AEyePlayerController>(GetController());
	if (bInterdicted)
	{
		if (PC) { PC->ShowMessage(TEXT("Impulso bloccato: ci sono Cherubini vicini")); }
		return;
	}
	if (Clearance < PulseMinClearance)
	{
		if (PC) { PC->ShowMessage(TEXT("Troppo vicino a qualcosa per l'impulso: allontanati")); }
		return;
	}
	bPulse = true;
	Throttle = 1.f;
	if (PC) { PC->ShowMessage(TEXT("IMPULSO"), 1.5f); }
}

void AEyeShip::StopPulse(const TCHAR* Reason)
{
	if (!bPulse)
	{
		return;
	}
	bPulse = false;
	Velocity = Velocity.GetClampedToMaxSize(BoostSpeed);
	if (AEyePlayerController* PC = Cast<AEyePlayerController>(GetController()); PC && Reason)
	{
		PC->ShowMessage(Reason, 2.f);
	}
}

float AEyeShip::GetPulseClearance(bool* bOutInterdicted) const
{
	const FVector Loc = GetActorLocation();
	float Clearance = TNumericLimits<float>::Max();
	float Altitude = 0.f;
	if (AEyePlanet::FindNearest(GetWorld(), Loc, &Altitude))
	{
		Clearance = Altitude;
	}
	for (TActorIterator<AEyeDiscountStation> It(GetWorld()); It; ++It)
	{
		Clearance = FMath::Min(Clearance, (float)FVector::Dist(Loc, It->GetActorLocation()) - 30000.f);
	}
	for (TActorIterator<AEyeCathedralShip> It(GetWorld()); It; ++It)
	{
		Clearance = FMath::Min(Clearance, (float)FVector::Dist(Loc, It->GetActorLocation()) - It->Unit * (It->Bays + 8));
	}
	bool bInterdicted = false;
	for (TActorIterator<AEyeEnemyFighter> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && FVector::DistSquared(Loc, It->GetActorLocation()) < FMath::Square(InterdictionRange))
		{
			bInterdicted = true;
		}
	}
	if (bOutInterdicted)
	{
		*bOutInterdicted = bInterdicted;
	}
	return Clearance;
}

void AEyeShip::LandAt(const FVector& GroundPoint, const FVector& Up)
{
	FVector Forward = FVector::VectorPlaneProject(GetActorForwardVector(), Up).GetSafeNormal();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::VectorPlaneProject(GetActorUpVector(), Up).GetSafeNormal();
	}
	SetActorLocationAndRotation(GroundPoint + Up * 160.f, FRotationMatrix::MakeFromXZ(Forward, Up).Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	Velocity = FVector::ZeroVector;
	Throttle = 0.f;
	bBoost = false;
}
