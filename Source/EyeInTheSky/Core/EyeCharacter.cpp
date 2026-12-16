#include "Core/EyeCharacter.h"
#include "EyeInTheSky.h"
#include "Combat/EyeProjectile.h"
#include "Combat/EyeEnemyAI.h"
#include "World/EyePlanet.h"
#include "World/EyeCathedralShip.h"
#include "Roguelite/EyeDiscountStation.h"
#include "Core/EyePlayerController.h"
#include "Roguelite/EyeRunComponent.h"

#include "AIController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"

namespace EyeCollision
{
	// Canale "Projectile" definito in Config/DefaultEngine.ini
	static constexpr ECollisionChannel Projectile = ECC_GameTraceChannel1;
}

AEyeCharacter::AEyeCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(40.f, 92.f);
	BaseEyeHeight = 64.f;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->SetFieldOfView(BaseFOV);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	GibMesh = CubeMesh.Object;

	// Corpo: cilindro alto 150 (da -92 a +58 rispetto al centro capsula)
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetStaticMesh(CylinderMesh.Object);
	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, -17.f));
	BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.5f));
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetOwnerNoSee(true);

	// Testa: sfera da 34 cm sopra il corpo
	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(GetCapsuleComponent());
	HeadMesh->SetStaticMesh(SphereMesh.Object);
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	HeadMesh->SetRelativeScale3D(FVector(0.34f));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetOwnerNoSee(true);

	// Nessun modello importato: restano cilindro e sfera.
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -92.f), FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	GunMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunMesh"));
	GunMesh->SetupAttachment(GetMesh());
	GunMesh->SetStaticMesh(CubeMesh.Object);
	GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GunMesh->SetOwnerNoSee(true);
	GunMesh->SetVisibility(false);

	// --- Armi in prima persona ---
	ViewModel = CreateDefaultSubobject<USceneComponent>(TEXT("ViewModel"));
	ViewModel->SetupAttachment(FirstPersonCamera);
	auto ViewPart = [this](const TCHAR* Name, UStaticMesh* PartMesh, const FVector& Loc, const FRotator& Rot, const FVector& Scale)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(ViewModel);
		C->SetStaticMesh(PartMesh);
		C->SetRelativeLocationAndRotation(Loc, Rot);
		C->SetRelativeScale3D(Scale);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetOnlyOwnerSee(true);
		return C;
	};
	// Pistola: carrello + impugnatura inclinata + linea al neon sul carrello.
	// Il gruppo pistola e' girato un po' verso il centro: se ne vede il fianco.
	ViewGunPivot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewGunPivot"));
	ViewGunPivot->SetupAttachment(ViewModel);
	ViewGunPivot->SetRelativeLocationAndRotation(FVector(48.f, 17.f, -16.f), FRotator(2.f, -9.f, 0.f));
	ViewGun = ViewPart(TEXT("ViewGun"), CubeMesh.Object, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.19f, 0.03f, 0.04f));
	ViewGunGrip = ViewPart(TEXT("ViewGunGrip"), CubeMesh.Object, FVector(-6.f, 0.f, -5.f), FRotator(-15.f, 0.f, 0.f), FVector(0.045f, 0.028f, 0.09f));
	ViewGunTrim = ViewPart(TEXT("ViewGunTrim"), CubeMesh.Object, FVector(1.f, -1.6f, 0.5f), FRotator::ZeroRotator, FVector(0.17f, 0.004f, 0.006f));
	for (UStaticMeshComponent* C : { ViewGun.Get(), ViewGunGrip.Get(), ViewGunTrim.Get() })
	{
		C->SetupAttachment(ViewGunPivot);
	}
	ViewSword = ViewPart(TEXT("ViewSword"), CubeMesh.Object, FVector(30.f, -20.f, -22.f), FRotator(70.f, 0.f, 0.f), FVector(0.9f, 0.04f, 0.012f));

	// Movimento rapido e secco, stile arena: accelera e frena subito.
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 900.f;
	Move->MaxAcceleration = 6000.f;
	Move->BrakingDecelerationWalking = 6000.f;
	Move->GroundFriction = 10.f;
	Move->JumpZVelocity = 520.f;
	Move->AirControl = 0.6f;

	// Il corpo ruota verso dove guarda il controller, relativo alla gravita':
	// funziona sia nelle stanze (gravita' verso il basso) sia sui pianeti sferici.
	bUseControllerRotationYaw = false;
	Move->bUseControllerDesiredRotation = true;
	Move->RotationRate = FRotator(0.f, 1440.f, 0.f);

	ProjectileClass = AEyeProjectile::StaticClass();
}

void AEyeCharacter::BeginPlay()
{
	Super::BeginPlay();
	SetupBodyModel();
	ApplyColor(BodyColor);

	EyeAssets::ApplySurface(ViewGun, FLinearColor(0.025f, 0.025f, 0.03f), 0.3f, 0.9f);
	EyeAssets::ApplySurface(ViewGunGrip, FLinearColor(0.012f, 0.012f, 0.014f), 0.6f, 0.2f);
	EyeAssets::ApplyNeon(ViewGunTrim, TracerColor, 8.f);
	EyeAssets::ApplyNeon(ViewSword, FLinearColor(1.f, 0.1f, 0.8f), 10.f);
}

void AEyeCharacter::SetupBodyModel()
{
	USkeletalMesh* Model = BodyModel.LoadSynchronous();
	if (!Model)
	{
		return; // pacchetto non importato: restano cilindro e sfera
	}
	GetMesh()->SetSkeletalMeshAsset(Model);
	if (UClass* Anim = BodyAnim.LoadSynchronous())
	{
		GetMesh()->SetAnimInstanceClass(Anim);
	}
	BodyMesh->SetVisibility(false);
	HeadMesh->SetVisibility(false);
	bHasModel = true;

	// Pistola nella mano destra: un blocco scuro con la canna al neon.
	GunMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	GunMesh->SetRelativeLocationAndRotation(FVector(-2.f, 10.f, 2.f), FRotator(0.f, 90.f, 0.f));
	GunMesh->SetRelativeScale3D(FVector(0.26f, 0.05f, 0.1f));
	GunMesh->SetVisibility(true);
	EyeAssets::ApplySurface(GunMesh, FLinearColor(0.03f, 0.03f, 0.035f), 0.3f, 0.9f);
}

void AEyeCharacter::ApplyColor(const FLinearColor& Color)
{
	if (BodyMaterials.Num() == 0 && bHasModel)
	{
		// Corpo in tinta unita: sagome nette, leggibili anche nel caos.
		BodyMaterials.Add(EyeAssets::ApplySurface(GetMesh(), Color, 0.45f, 0.15f));
	}
	if (BodyMaterials.Num() == 0)
	{
		for (UStaticMeshComponent* Part : { BodyMesh.Get(), HeadMesh.Get() })
		{
			if (Part && Part->GetMaterial(0))
			{
				BodyMaterials.Add(Part->CreateDynamicMaterialInstance(0));
			}
		}
	}
	for (UMaterialInstanceDynamic* MID : BodyMaterials)
	{
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

void AEyeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// DeltaSeconds e' gia' scalato dal Fermo Tempo (CustomTimeDilation = 0 -> 0).
	LocalTime += DeltaSeconds;

	UpdatePlanetGravity();

	// Cadaveri sui pianeti: la ragdoll cade verso il centro, non verso -Z.
	if (bDead && !RagdollGravity.IsZero())
	{
		GetMesh()->AddForceToAllBodiesBelow(RagdollGravity * 980.f, NAME_None, true, true);
	}

	UpdateViewModel(DeltaSeconds);

	if (FOVKick > 0.01f)
	{
		FOVKick = FMath::FInterpTo(FOVKick, 0.f, DeltaSeconds, 8.f);
		FirstPersonCamera->SetFieldOfView(BaseFOV + FOVKick);
	}
}

void AEyeCharacter::UpdatePlanetGravity()
{
	if (bDead)
	{
		return;
	}
	// Vicino a un pianeta la gravita' punta al suo centro.
	bool bInField = false;
	if (AEyePlanet* Planet = AEyePlanet::FindNearest(GetWorld(), GetActorLocation()))
	{
		const FVector ToCenter = Planet->GetActorLocation() - GetActorLocation();
		if (ToCenter.SizeSquared() < FMath::Square(Planet->GetGravityRange()))
		{
			GetCharacterMovement()->SetGravityDirection(ToCenter.GetSafeNormal());
			bInField = true;
		}
	}
	// Nello spazio aperto: gravita' zero. Le basi spaziali (stazioni, cattedrali, e le mappe d'interno
	// come l'abbordaggio) hanno la loro gravita' artificiale.
	const bool bSpace = GetWorld()->GetMapName().Contains(TEXT("Universe"));
	const bool bInBase = bSpace && (AEyeDiscountStation::FindDockable(GetWorld(), GetActorLocation()) || AEyeCathedralShip::FindBoardable(GetWorld(), GetActorLocation()));
	const bool bWantZeroG = bSpace && !bInField && !bInBase;
	UCharacterMovementComponent* M = GetCharacterMovement();
	if (bWantZeroG != bZeroG)
	{
		bZeroG = bWantZeroG;
		if (bZeroG)
		{
			M->GravityScale = 0.f;
			M->SetMovementMode(MOVE_Flying);
			M->MaxFlySpeed = 700.f;
			M->BrakingDecelerationFlying = 40.f;    // si scivola: nello spazio niente attrito
			M->MaxAcceleration = 500.f;
		}
		else
		{
			M->GravityScale = 1.f;
			M->MaxAcceleration = 6000.f;
			M->SetGravityDirection(bInField ? M->GetGravityDirection() : FVector::DownVector);
			M->SetMovementMode(MOVE_Falling);
		}
	}
}

FVector AEyeCharacter::GetMuzzleLocation(const FRotator& AimRotation) const
{
	return FirstPersonCamera->GetComponentLocation() + AimRotation.Vector() * 50.f + FVector(0.f, 0.f, -8.f);
}

void AEyeCharacter::SetWeapon(EEyeWeapon NewWeapon)
{
	Weapon = NewWeapon;
	switch (Weapon)
	{
	case EEyeWeapon::Pistol:  FireInterval = 0.2f;  break;
	case EEyeWeapon::Shotgun: FireInterval = 0.75f; break;
	case EEyeWeapon::Smg:     FireInterval = 0.06f; break;
	}
}

bool AEyeCharacter::FireWeapon(const FRotator& AimRotation)
{
	if (bDead || !ProjectileClass || LocalTime - LastFireTime < FireInterval)
	{
		return false;
	}
	LastFireTime = LocalTime;
	GunKick = (Weapon == EEyeWeapon::Shotgun) ? 1.f : 0.5f;
	if (IsPlayerControlled())
	{
		AEyeEnemyAI::AlertNear(GetWorld(), GetActorLocation(), 2000.f); // lo sparo si sente
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const int32 Pellets = (Weapon == EEyeWeapon::Shotgun) ? 8 : 1;
	const float Spread = (Weapon == EEyeWeapon::Shotgun) ? 6.f : (Weapon == EEyeWeapon::Smg ? 2.f : 0.f);
	const FVector Muzzle = GetMuzzleLocation(AimRotation);

	bool bFired = false;
	for (int32 i = 0; i < Pellets; ++i)
	{
		FRotator Rot = AimRotation;
		Rot.Yaw += FMath::FRandRange(-Spread, Spread);
		Rot.Pitch += FMath::FRandRange(-Spread, Spread) * 0.6f;
		if (AEyeProjectile* Projectile = GetWorld()->SpawnActor<AEyeProjectile>(ProjectileClass, Muzzle, Rot, Params))
		{
			Projectile->Launch(this, Rot.Vector() * ProjectileSpeed, TracerColor);
			bFired = true;
		}
	}
	return bFired;
}

void AEyeCharacter::UpdateViewModel(float DeltaSeconds)
{
	if (!IsLocallyControlled() || bDead)
	{
		return;
	}
	// Oscillazione mentre cammini + rinculo dell'arma.
	const float Speed = GetVelocity().Size() / FMath::Max(1.f, GetCharacterMovement()->MaxWalkSpeed);
	BobPhase += DeltaSeconds * (4.f + 8.f * Speed);
	GunKick = FMath::FInterpTo(GunKick, 0.f, DeltaSeconds, 14.f);
	const FVector Bob(0.f, FMath::Sin(BobPhase) * 1.2f * Speed, FMath::Abs(FMath::Cos(BobPhase)) * -1.2f * Speed);
	ViewModel->SetRelativeLocation(Bob + FVector(-GunKick * 6.f, 0.f, 0.f));
	ViewGunPivot->SetRelativeRotation(FRotator(2.f + GunKick * 12.f, -9.f, 0.f));

	// Fendente: la lama passa da sinistra-in-basso a destra in 0,22 s.
	const float T = FMath::Clamp((LocalTime - LastMeleeTime) / 0.22f, 0.f, 1.f);
	const float Swing = (T < 1.f) ? FMath::Sin(T * PI) : 0.f;
	ViewSword->SetRelativeLocationAndRotation(
		FVector(30.f + Swing * 15.f, -20.f + T * 34.f * (T < 1.f), -22.f + Swing * 14.f),
		FRotator(70.f - Swing * 75.f, -Swing * 50.f, -Swing * 30.f));
}

bool AEyeCharacter::MeleeAttack(const FRotator& AimRotation)
{
	if (bDead || LocalTime - LastMeleeTime < MeleeCooldown)
	{
		return false;
	}
	LastMeleeTime = LocalTime;

	const FVector Origin = FirstPersonCamera->GetComponentLocation();
	const FVector Aim = AimRotation.Vector();
	const float CosLimit = FMath::Cos(FMath::DegreesToRadians(MeleeAngle));
	auto InArc = [&](const FVector& Where, float Range)
	{
		const FVector To = Where - Origin;
		return To.SizeSquared() < FMath::Square(Range) && FVector::DotProduct(To.GetSafeNormal(), Aim) > CosLimit;
	};

	// Chi e' davanti muore.
	for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
	{
		if (*It != this && !It->IsDead() && InArc(It->GetActorLocation(), MeleeRange))
		{
			It->Die(Aim, this);
		}
	}
	// I proiettili tagliati tornano indietro, verso chi li ha sparati.
	for (TActorIterator<AEyeProjectile> It(GetWorld()); It; ++It)
	{
		if (It->GetOwner() != this && InArc(It->GetActorLocation(), MeleeRange + 120.f))
		{
			It->Deflect(this, Aim);
		}
	}
	KickFOV(4.f);
	return true;
}

void AEyeCharacter::KickFOV(float ExtraFOV)
{
	FOVKick = FMath::Max(FOVKick, ExtraFOV);
	FirstPersonCamera->SetFieldOfView(BaseFOV + FOVKick);
}

void AEyeCharacter::Die(const FVector& HitDirection, AActor* Killer, bool bIgnoreShields)
{
	if (bDead)
	{
		return;
	}

	AEyePlayerController* MyPC = Cast<AEyePlayerController>(GetController());

	// Siringa di Upronio: il colpo non uccide, ma la siringa si consuma.
	if (!bIgnoreShields && Shields > 0)
	{
		--Shields;
		KickFOV(30.f);
		if (MyPC)
		{
			MyPC->ShowMessage(FString::Printf(TEXT("UPRONIO! Sei ancora vivo (siringhe rimaste: %d)"), Shields), 2.f);
		}
		return;
	}

	bDead = true;
	UE_LOG(LogEye, Log, TEXT("%s e' morto."), *GetName());

	// Taglia a chi ha ucciso, se e' il giocatore (a piedi, in nave o dentro un nemico).
	if (Bounty > 0)
	{
		if (const APawn* KillerPawn = Cast<APawn>(Killer))
		{
			if (AEyePlayerController* KillerPC = Cast<AEyePlayerController>(KillerPawn->GetController()))
			{
				KillerPC->Run->AddCredits(Bounty, TEXT("Apostolo eliminato"), true);
			}
		}
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Il corpo diventa un pezzo di fisica che vola via nella direzione del colpo.
	const FVector Dir = HitDirection.GetSafeNormal();
	if (bHasModel)
	{
		Ragdoll(Dir);
	}
	else for (UStaticMeshComponent* Part : { BodyMesh.Get(), HeadMesh.Get() })
	{
		Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Part->SetOwnerNoSee(false);
		Part->SetCollisionProfileName(TEXT("PhysicsActor"));
		Part->SetCollisionResponseToChannel(EyeCollision::Projectile, ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Part->SetSimulatePhysics(true);
		Part->AddImpulse(Dir * 700.f + FVector(0.f, 0.f, 250.f), NAME_None, true);
	}
	if (!bHasModel)
	{
		HeadMesh->AddImpulse(Dir * 500.f + FVector(0.f, 0.f, 400.f), NAME_None, true);
	}

	ApplyColor(FLinearColor(0.25f, 0.f, 0.f));
	SpawnGibs(Dir);

	OnDied.Broadcast(this);

	// Se era guidato dall'IA, l'IA se ne va con lui.
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->UnPossess();
		AI->Destroy();
	}
}

void AEyeCharacter::Ragdoll(const FVector& Dir)
{
	USkeletalMeshComponent* M = GetMesh();
	M->SetOwnerNoSee(false);
	M->SetCollisionProfileName(TEXT("Ragdoll"));
	M->SetCollisionResponseToChannel(EyeCollision::Projectile, ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	M->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Sui pianeti la gravita' non e' -Z: la applichiamo noi nel Tick.
	const FVector Gravity = GetCharacterMovement()->GetGravityDirection();
	if (!Gravity.Equals(FVector::DownVector, 0.01f))
	{
		RagdollGravity = Gravity;
		M->SetEnableGravity(false);
	}

	M->SetAllBodiesSimulatePhysics(true);
	M->SetSimulatePhysics(true);
	M->WakeAllRigidBodies();
	M->bBlendPhysics = true;
	const FVector Up = -Gravity;
	M->AddImpulseToAllBodiesBelow(Dir * 450.f + Up * 150.f, NAME_None, true, true);
	M->AddImpulse(Dir * 900.f, TEXT("spine_03"), true);

	GunMesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	GunMesh->SetOwnerNoSee(false);
	GunMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	GunMesh->SetCollisionResponseToChannel(EyeCollision::Projectile, ECR_Ignore);
	GunMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GunMesh->SetSimulatePhysics(true);
	GunMesh->AddImpulse(Dir * 300.f + Up * 300.f, NAME_None, true);
}

void AEyeCharacter::SpawnGibs(const FVector& Direction)
{
	if (!GibMesh)
	{
		return;
	}

	const FVector Origin = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	for (int32 i = 0; i < 10; ++i)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* Gib = GetWorld()->SpawnActor<AStaticMeshActor>(
			Origin + FMath::VRand() * 20.f, FMath::VRand().Rotation(), Params);
		if (!Gib)
		{
			continue;
		}

		UStaticMeshComponent* C = Gib->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(GibMesh);
		C->SetWorldScale3D(FVector(FMath::FRandRange(0.04f, 0.1f)));
		if (UMaterialInstanceDynamic* MID = C->CreateDynamicMaterialInstance(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 0.f, 0.f));
		}
		C->SetCollisionProfileName(TEXT("PhysicsActor"));
		C->SetCollisionResponseToChannel(EyeCollision::Projectile, ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		C->SetSimulatePhysics(true);
		C->AddImpulse((Direction + FMath::VRand() * 0.8f + FVector(0.f, 0.f, 0.6f)) * 600.f, NAME_None, true);
		Gib->SetLifeSpan(30.f);
	}
}
