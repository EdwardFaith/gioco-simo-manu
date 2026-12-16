#include "CSBoarding.h"

#include "CSEffects.h"
#include "CSGameMode.h"
#include "CSPlayerShip.h"
#include "CSVisuals.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FLinearColor EnemyGlow(1.f, 0.15f, 0.1f);
	const FLinearColor AllyGlow(0.3f, 0.85f, 1.f);

	// Distanza fra un segmento (es. un proiettile o un raggio) e il "corpo" di un personaggio.
	bool SegmentHitsCharacter(const FVector& A, const FVector& B, const ACharacter* C, float Extra, FVector& OutPoint)
	{
		const FVector Base = C->GetActorLocation();
		const FVector Feet = Base - FVector(0.f, 0.f, 70.f);
		const FVector Head = Base + FVector(0.f, 0.f, 70.f);
		FVector P1, P2;
		FMath::SegmentDistToSegmentSafe(A, B, Feet, Head, P1, P2);
		OutPoint = P1;
		return FVector::DistSquared(P1, P2) < FMath::Square(34.f + Extra);
	}

	bool IsWall(UWorld* World, const FVector& A, const FVector& B, FVector& OutHit)
	{
		FHitResult Hit;
		FCollisionObjectQueryParams Obj;
		Obj.AddObjectTypesToQuery(ECC_WorldStatic);
		Obj.AddObjectTypesToQuery(ECC_WorldDynamic);
		if (World->LineTraceSingleByObjectType(Hit, A, B, Obj))
		{
			OutHit = Hit.ImpactPoint;
			return true;
		}
		return false;
	}
}

void CSApplyMeleeOrShot(AActor* Target, float Amount, const FVector& FromDir)
{
	if (ACSBoarder* B = Cast<ACSBoarder>(Target))
	{
		B->TakeHit(Amount);
	}
	else if (ACSCrewman* C = Cast<ACSCrewman>(Target))
	{
		C->TakeHit(Amount, FromDir);
	}
}

// ================================================================ Capitano

ACSBoarder::ACSBoarder()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	bUseControllerRotationYaw = true;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 480.f;
	Move->JumpZVelocity = 520.f;
	Move->AirControl = 0.35f;
	Move->bOrientRotationToMovement = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(95.f);

	SwordPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SwordPivot"));
	SwordPivot->SetupAttachment(Camera);
	SwordPivot->SetRelativeLocation(FVector(40.f, 30.f, -34.f));

	GunPivot = CreateDefaultSubobject<USceneComponent>(TEXT("GunPivot"));
	GunPivot->SetupAttachment(Camera);
	GunPivot->SetRelativeLocation(FVector(30.f, 15.f, -15.f));
}

ACSGameMode* ACSBoarder::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ACSBoarder::BeginPlay()
{
	Super::BeginPlay();
	using namespace CSVis;
	const FLinearColor Gold(0.9f, 0.65f, 0.2f);
	const FLinearColor Dark(0.06f, 0.06f, 0.07f);

	// Sciabola al plasma.
	AddPart(this, SwordPivot, TEXT("Cylinder"), FVector(0.f, 0.f, -6.f), FRotator::ZeroRotator, FVector(0.03f, 0.03f, 0.13f), FLinearColor(0.25f, 0.12f, 0.05f));
	AddPart(this, SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(0.04f, 0.17f, 0.025f), Gold);
	AddPart(this, SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 30.f), FRotator::ZeroRotator, FVector(0.01f, 0.03f, 0.55f), FLinearColor(0.8f, 0.85f, 0.9f));
	AddPart(this, SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 30.f), FRotator::ZeroRotator, FVector(0.02f, 0.045f, 0.57f), AllyGlow, ECSMat::Additive, 0.6f);

	// Pistola a plasma.
	AddPart(this, GunPivot, TEXT("Cube"), FVector(4.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(0.2f, 0.05f, 0.08f), Dark);
	AddPart(this, GunPivot, TEXT("Cylinder"), FVector(22.f, 0.f, 2.f), FRotator(-90.f, 0.f, 0.f), FVector(0.035f, 0.035f, 0.22f), Gold * 0.7f);
	AddPart(this, GunPivot, TEXT("Cube"), FVector(4.f, 0.f, 5.f), FRotator::ZeroRotator, FVector(0.12f, 0.055f, 0.03f), AllyGlow, ECSMat::Glow, 4.f);
	AddPart(this, GunPivot, TEXT("Cube"), FVector(-3.f, 0.f, -7.f), FRotator(15.f, 0.f, 0.f), FVector(0.05f, 0.045f, 0.13f), FLinearColor(0.25f, 0.12f, 0.05f));

	SelectWeapon(0);
}

void ACSBoarder::SelectWeapon(int32 Index)
{
	Weapon = Index;
	SwordPivot->SetVisibility(Weapon == 0, true);
	GunPivot->SetVisibility(Weapon == 1, true);
	SwingTime = -1.f;
}

FString ACSBoarder::WeaponName() const
{
	return Weapon == 0 ? TEXT("SCIABOLA AL PLASMA") : TEXT("PISTOLA A PLASMA");
}

void ACSBoarder::TakeHit(float Amount)
{
	if (bDead)
	{
		return;
	}
	Health -= Amount;
	HitFlash = 0.35f;
	if (Health <= 0.f)
	{
		Health = 0.f;
		bDead = true;
		if (ACSGameMode* G = GM())
		{
			G->OnBoarderDied();
		}
	}
}

void ACSBoarder::SwingSword()
{
	AttackCooldown = 0.55f;
	SwingTime = 0.f;
	ACSGameMode* G = GM();
	if (!G)
	{
		return;
	}
	const FVector Eye = Camera->GetComponentLocation();
	const FVector View = Camera->GetForwardVector();
	bool bHit = false;
	const TArray<TObjectPtr<ACSCrewman>> Targets = G->Crew;
	for (ACSCrewman* C : Targets)
	{
		if (!IsValid(C) || C->bDead || C->Team == 0)
		{
			continue;
		}
		const FVector To = C->GetActorLocation() - Eye;
		const float Dist = To.Size2D();
		if (Dist < 230.f && FMath::Abs(To.Z) < 160.f && FVector::DotProduct(To.GetSafeNormal2D(), View.GetSafeNormal2D()) > 0.35f)
		{
			C->TakeHit(45.f, To.GetSafeNormal2D());
			ACSFlash::Spawn(GetWorld(), C->GetActorLocation() + FVector(0.f, 0.f, 20.f) - To.GetSafeNormal2D() * 30.f, 10.f, 70.f, 0.2f, AllyGlow, 8.f);
			bHit = true;
		}
	}
	if (!bHit)
	{
		ACSFlash::Spawn(GetWorld(), Eye + View * 120.f, 5.f, 40.f, 0.15f, AllyGlow, 3.f);
	}
}

void ACSBoarder::ShootPistol()
{
	ACSGameMode* G = GM();
	ACSPlayerShip* Ship = G ? G->GetPlayerShip() : nullptr;
	if (!Ship)
	{
		return;
	}
	if (Ship->Inv.Ammo <= 0)
	{
		AttackCooldown = 0.4f;
		G->ShowMessage(TEXT("Munizioni finite! Usa la sciabola (tasto 1)"), 2.f);
		return;
	}
	--Ship->Inv.Ammo;
	AttackCooldown = 0.28f;
	Recoil = 1.f;

	const FVector Eye = Camera->GetComponentLocation();
	const FVector Dir = Camera->GetForwardVector();
	FVector End = Eye + Dir * 6000.f;
	FVector WallHit;
	if (IsWall(GetWorld(), Eye, End, WallHit))
	{
		End = WallHit;
	}

	ACSCrewman* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	FVector BestPoint = End;
	for (ACSCrewman* C : G->Crew)
	{
		if (!IsValid(C) || C->bDead || C->Team == 0)
		{
			continue;
		}
		FVector P;
		if (SegmentHitsCharacter(Eye, End, C, 6.f, P))
		{
			const float D = FVector::DistSquared(Eye, P);
			if (D < BestDist)
			{
				BestDist = D;
				Best = C;
				BestPoint = P;
			}
		}
	}
	const FVector Muzzle = GunPivot->GetComponentTransform().TransformPosition(FVector(36.f, 0.f, 2.f));
	ACSBeam::Spawn(GetWorld(), Muzzle, BestPoint, AllyGlow, 0.06f);
	ACSFlash::Spawn(GetWorld(), Muzzle, 5.f, 30.f, 0.08f, AllyGlow, 10.f);
	ACSFlash::Spawn(GetWorld(), BestPoint, 10.f, 80.f, 0.2f, AllyGlow, 8.f, Best ? 0.f : 400.f);
	if (Best)
	{
		Best->TakeHit(34.f, Dir.GetSafeNormal2D());
	}
}

void ACSBoarder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AttackCooldown -= DeltaSeconds;
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);
	Recoil = FMath::Max(0.f, Recoil - DeltaSeconds * 8.f);

	// Animazioni delle armi.
	if (SwingTime >= 0.f)
	{
		SwingTime += DeltaSeconds;
		const float T = FMath::Clamp(SwingTime / 0.32f, 0.f, 1.f);
		const float Slash = FMath::Sin(T * PI);
		SwordPivot->SetRelativeRotation(FRotator(-45.f - 60.f * Slash, -60.f * Slash, 20.f - 50.f * Slash));
		if (T >= 1.f) SwingTime = -1.f;
	}
	else
	{
		SwordPivot->SetRelativeRotation(FRotator(-45.f, 0.f, 20.f));
	}
	GunPivot->SetRelativeRotation(FRotator(Recoil * 12.f, 0.f, 0.f));

	ACSGameMode* G = GM();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (bDead || !G || !PC || G->Phase != ECSPhase::Playing)
	{
		return;
	}
	auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
	auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

	// Guardarsi intorno.
	float DX = 0.f, DY = 0.f;
	PC->GetInputMouseDelta(DX, DY);
	DX += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 3.f;
	DY += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY) * 3.f;
	FRotator CR = PC->GetControlRotation();
	CR.Yaw += DX * 0.2f;
	CR.Pitch = FMath::ClampAngle(CR.Pitch + DY * 0.2f, -80.f, 80.f);
	CR.Roll = 0.f;
	PC->SetControlRotation(CR);

	// Camminare, correre, saltare.
	const FRotator YawRot(0.f, CR.Yaw, 0.f);
	float Fwd = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	float Side = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	if (Down(EKeys::W) || Down(EKeys::Up)) Fwd += 1.f;
	if (Down(EKeys::S) || Down(EKeys::Down)) Fwd -= 1.f;
	if (Down(EKeys::D) || Down(EKeys::Right)) Side += 1.f;
	if (Down(EKeys::A) || Down(EKeys::Left)) Side -= 1.f;
	AddMovementInput(YawRot.Vector(), FMath::Clamp(Fwd, -1.f, 1.f));
	AddMovementInput(FRotationMatrix(YawRot).GetScaledAxis(EAxis::Y), FMath::Clamp(Side, -1.f, 1.f));
	GetCharacterMovement()->MaxWalkSpeed = (Down(EKeys::LeftShift) || Down(EKeys::Gamepad_LeftThumbstick)) ? 760.f : 480.f;
	if (Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		Jump();
	}

	// Armi.
	if (Pressed(EKeys::One)) SelectWeapon(0);
	if (Pressed(EKeys::Two)) SelectWeapon(1);
	if (Pressed(EKeys::MouseScrollUp) || Pressed(EKeys::MouseScrollDown) || Pressed(EKeys::Gamepad_FaceButton_Left))
	{
		SelectWeapon(1 - Weapon);
	}
	if (AttackCooldown <= 0.f)
	{
		const bool bAttack = (Weapon == 1)
			? (Down(EKeys::LeftMouseButton) || Down(EKeys::Gamepad_RightTrigger))
			: (Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_RightTrigger));
		if (bAttack)
		{
			Weapon == 0 ? SwingSword() : ShootPistol();
		}
	}

	// Medikit.
	if (Pressed(EKeys::H) || Pressed(EKeys::Gamepad_DPad_Up))
	{
		ACSPlayerShip* Ship = G->GetPlayerShip();
		if (Ship && Ship->Inv.Medkits > 0 && Health < MaxHealth)
		{
			--Ship->Inv.Medkits;
			Health = FMath::Min(MaxHealth, Health + 45.f);
			G->ShowMessage(TEXT("Medikit usato (+45 vita)"), 2.f);
		}
	}

	// Torna a bordo della Cometa.
	if ((Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top)) && G->BoardingCooldown <= 0.f)
	{
		G->EndBoarding();
		return;
	}

	// Caduto nel vuoto: la ciurma ti ripesca, ma fa male.
	if (GetActorLocation().Z < SafeSpot.Z - 1500.f)
	{
		SetActorLocation(SafeSpot);
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
		G->ShowMessage(TEXT("Sei caduto nel vuoto! La ciurma ti ha ripescato con una cima."), 3.f);
		TakeHit(20.f);
	}
}

// ================================================================ Pirati a piedi

ACSCrewman::ACSCrewman()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->MaxWalkSpeed = 380.f;
	Move->bOrientRotationToMovement = false;

	WeaponPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponPivot"));
	WeaponPivot->SetupAttachment(GetCapsuleComponent());
	WeaponPivot->SetRelativeLocation(FVector(18.f, 28.f, 8.f));
}

ACSGameMode* ACSCrewman::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ACSCrewman::Setup(int32 InTeam, bool bInGunner, bool bInTough)
{
	using namespace CSVis;
	Team = InTeam;
	bGunner = bInGunner;
	bTough = bInTough;
	MaxHealth = Health = bTough ? 130.f : (Team == 0 ? 80.f : 60.f);
	DeckZ = GetActorLocation().Z;
	AttackCooldown = FMath::FRandRange(0.8f, 2.f);
	GetCharacterMovement()->MaxWalkSpeed = bGunner ? 330.f : 400.f;

	USceneComponent* R = GetCapsuleComponent();
	const bool bEnemy = Team == 1;
	const FLinearColor Glow = bEnemy ? EnemyGlow : AllyGlow;
	FLinearColor Coat = bEnemy ? FLinearColor(0.32f, 0.04f, 0.05f) : FLinearColor(0.08f, 0.14f, 0.4f);
	if (bTough) Coat = FLinearColor(0.04f, 0.04f, 0.05f);
	const FLinearColor Skin = bEnemy ? FLinearColor(0.32f, 0.48f, 0.3f)
		: (FMath::RandBool() ? FLinearColor(0.72f, 0.52f, 0.38f) : FLinearColor(0.4f, 0.55f, 0.85f));
	const FLinearColor Dark(0.06f, 0.05f, 0.05f);
	const float Big = bTough ? 1.15f : 1.f;

	AddPart(this, R, TEXT("Cylinder"), FVector(0.f, 12.f, -60.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.55f), Dark);
	AddPart(this, R, TEXT("Cylinder"), FVector(0.f, -12.f, -60.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.55f), Dark);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(0.3f, 0.46f, 0.62f) * Big, Coat);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 0.f, -24.f), FRotator::ZeroRotator, FVector(0.33f, 0.48f, 0.06f) * Big, bEnemy ? Dark : FLinearColor(0.8f, 0.6f, 0.2f));
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 29.f, 6.f), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.5f), Coat * 0.8f);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, -29.f, 6.f), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.5f), Coat * 0.8f);
	AddPart(this, R, TEXT("Sphere"), FVector(0.f, 0.f, 54.f), FRotator::ZeroRotator, FVector(0.38f, 0.36f, 0.4f), Skin);
	AddPart(this, R, TEXT("Sphere"), FVector(15.f, 8.f, 58.f), FRotator::ZeroRotator, FVector(0.07f), Glow, ECSMat::Glow, 6.f);
	AddPart(this, R, TEXT("Sphere"), FVector(15.f, -8.f, 58.f), FRotator::ZeroRotator, FVector(0.07f), Glow, ECSMat::Glow, 6.f);
	if (bEnemy)
	{
		// Tricorno scuro.
		AddPart(this, R, TEXT("Cylinder"), FVector(0.f, 0.f, 72.f), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.03f), Dark);
		AddPart(this, R, TEXT("Cone"), FVector(0.f, 0.f, 86.f), FRotator::ZeroRotator, FVector(0.4f, 0.4f, 0.3f), Dark);
	}
	else
	{
		// Bandana colorata.
		AddPart(this, R, TEXT("Sphere"), FVector(-2.f, 0.f, 64.f), FRotator::ZeroRotator, FVector(0.4f, 0.38f, 0.22f), FLinearColor(0.9f, 0.55f, 0.1f));
	}

	if (bGunner)
	{
		AddPart(this, WeaponPivot, TEXT("Cylinder"), FVector(14.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f), FVector(0.04f, 0.04f, 0.3f), Dark);
		AddPart(this, WeaponPivot, TEXT("Cube"), FVector(4.f, 0.f, 3.f), FRotator::ZeroRotator, FVector(0.1f, 0.05f, 0.03f), Glow, ECSMat::Glow, 4.f);
	}
	else
	{
		AddPart(this, WeaponPivot, TEXT("Cube"), FVector(0.f, 0.f, 32.f), FRotator::ZeroRotator, FVector(0.015f, 0.045f, 0.62f), FLinearColor(0.7f, 0.7f, 0.75f));
		AddPart(this, WeaponPivot, TEXT("Cube"), FVector(0.f, 0.f, 32.f), FRotator::ZeroRotator, FVector(0.03f, 0.065f, 0.64f), Glow, ECSMat::Additive, 1.f);
		AddPart(this, WeaponPivot, TEXT("Cube"), FVector(0.f, 0.f, 1.f), FRotator::ZeroRotator, FVector(0.04f, 0.15f, 0.025f), FLinearColor(0.6f, 0.5f, 0.3f));
	}
	WeaponPivot->SetRelativeRotation(bGunner ? FRotator::ZeroRotator : FRotator(-30.f, 0.f, 0.f));
}

AActor* ACSCrewman::FindTarget() const
{
	ACSGameMode* G = GM();
	if (!G)
	{
		return nullptr;
	}
	AActor* Best = nullptr;
	float BestDist = TNumericLimits<float>::Max();
	auto Consider = [&](AActor* A)
	{
		const float D = FVector::DistSquared(A->GetActorLocation(), GetActorLocation());
		if (D < BestDist)
		{
			BestDist = D;
			Best = A;
		}
	};
	if (Team == 1 && IsValid(G->Boarder) && !G->Boarder->bDead)
	{
		Consider(G->Boarder);
	}
	for (ACSCrewman* C : G->Crew)
	{
		if (IsValid(C) && !C->bDead && C->Team != Team)
		{
			Consider(C);
		}
	}
	return Best;
}

void ACSCrewman::TakeHit(float Amount, const FVector& FromDir)
{
	if (bDead)
	{
		return;
	}
	Health -= Amount;
	LaunchCharacter(FromDir * 350.f + FVector(0.f, 0.f, 120.f), true, false);
	if (Health <= 0.f)
	{
		Die();
	}
}

void ACSCrewman::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	const FLinearColor Glow = Team == 1 ? EnemyGlow : AllyGlow;
	ACSFlash::Spawn(GetWorld(), GetActorLocation(), 40.f, 260.f, 0.4f, Glow, 6.f, 800.f);
	ACSDebris::Burst(GetWorld(), GetActorLocation(), FVector(0.f, 0.f, 200.f), 4, FLinearColor(0.2f, 0.1f, 0.08f), Glow);
	if (ACSGameMode* G = GM())
	{
		G->OnCrewmanDied(this);
	}
	Destroy();
}

void ACSCrewman::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDead)
	{
		return;
	}
	ACSGameMode* G = GM();
	if (!G || G->Phase != ECSPhase::Playing)
	{
		return;
	}

	if (GetActorLocation().Z < DeckZ - 1500.f)
	{
		Die();
		return;
	}

	AttackCooldown -= DeltaSeconds;
	if (SwingTime >= 0.f)
	{
		SwingTime += DeltaSeconds;
		const float T = FMath::Clamp(SwingTime / 0.35f, 0.f, 1.f);
		WeaponPivot->SetRelativeRotation(FRotator(-30.f - 80.f * FMath::Sin(T * PI), 0.f, 0.f));
		if (T >= 1.f) SwingTime = -1.f;
	}

	AActor* Target = FindTarget();
	if (!Target)
	{
		// La ciurma resta vicino al capitano quando il ponte e' libero.
		if (Team == 0 && IsValid(G->Boarder))
		{
			const FVector To = G->Boarder->GetActorLocation() - GetActorLocation();
			if (To.Size2D() > 300.f)
			{
				AddMovementInput(To.GetSafeNormal2D(), 1.f);
			}
		}
		return;
	}

	const FVector To = Target->GetActorLocation() - GetActorLocation();
	const float Dist = To.Size2D();
	const FVector Dir = To.GetSafeNormal2D();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), DeltaSeconds, 8.f));

	const bool bTargetIsCaptain = Target->IsA<ACSBoarder>();
	if (bGunner)
	{
		StrafeTimer -= DeltaSeconds;
		if (StrafeTimer <= 0.f)
		{
			StrafeTimer = FMath::FRandRange(1.f, 2.5f);
			StrafeDir = FMath::RandBool() ? 1.f : -1.f;
		}
		FVector Move = FVector::CrossProduct(Dir, FVector::UpVector) * StrafeDir * 0.6f;
		if (Dist > 900.f) Move += Dir;
		else if (Dist < 450.f) Move -= Dir;
		AddMovementInput(Move.GetSafeNormal2D(), 1.f);

		if (AttackCooldown <= 0.f && Dist < 2200.f)
		{
			AttackCooldown = FMath::FRandRange(1.5f, 2.4f);
			const FVector Muzzle = WeaponPivot->GetComponentTransform().TransformPosition(FVector(30.f, 0.f, 0.f));
			const FVector Aim = Target->GetActorLocation() + FVector(0.f, 0.f, 30.f) + FMath::VRand() * 40.f;
			const FVector Vel = (Aim - Muzzle).GetSafeNormal() * 1600.f;
			if (ACSBolt* Bolt = CSVis::SpawnAt<ACSBolt>(GetWorld(), Muzzle, Vel.Rotation()))
			{
				Bolt->Init(Team, Vel, bTargetIsCaptain ? 9.f : 14.f, Team == 1 ? EnemyGlow : AllyGlow);
			}
			ACSFlash::Spawn(GetWorld(), Muzzle, 5.f, 30.f, 0.1f, Team == 1 ? EnemyGlow : AllyGlow, 8.f);
		}
	}
	else
	{
		if (Dist > 140.f)
		{
			AddMovementInput(Dir, 1.f);
		}
		if (AttackCooldown <= 0.f && Dist < 190.f && FMath::Abs(To.Z) < 150.f)
		{
			AttackCooldown = FMath::FRandRange(1.0f, 1.5f);
			SwingTime = 0.f;
			const float Damage = bTargetIsCaptain ? (bTough ? 16.f : 11.f) : 20.f;
			CSApplyMeleeOrShot(Target, Damage, Dir);
			ACSFlash::Spawn(GetWorld(), GetActorLocation() + Dir * 90.f + FVector(0.f, 0.f, 30.f), 10.f, 60.f, 0.15f,
				Team == 1 ? EnemyGlow : AllyGlow, 6.f);
		}
	}
}

// ================================================================ Proiettili e raggi

ACSBolt::ACSBolt()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSBolt::Init(int32 InTeam, const FVector& InVelocity, float InDamage, const FLinearColor& Color)
{
	Team = InTeam;
	Velocity = InVelocity;
	Damage = InDamage;
	BoltColor = Color;
	SetActorRotation(Velocity.Rotation());
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.14f), Color, ECSMat::Glow, 8.f);
	CSVis::AddPart(this, RootComponent, TEXT("Sphere"), FVector(-25.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(0.7f, 0.18f, 0.18f), Color, ECSMat::Additive, 2.f);
	bReady = true;
}

void ACSBolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady)
	{
		return;
	}
	Life -= DeltaSeconds;
	if (Life <= 0.f)
	{
		Destroy();
		return;
	}
	const FVector Start = GetActorLocation();
	const FVector End = Start + Velocity * DeltaSeconds;
	ACSGameMode* G = Cast<ACSGameMode>(GetWorld()->GetAuthGameMode());

	FVector WallHit;
	const bool bWall = IsWall(GetWorld(), Start, End, WallHit);
	const FVector SegEnd = bWall ? WallHit : End;

	if (G)
	{
		auto TryHit = [&](ACharacter* C) -> bool
		{
			FVector P;
			if (SegmentHitsCharacter(Start, SegEnd, C, 8.f, P))
			{
				CSApplyMeleeOrShot(C, Damage, Velocity.GetSafeNormal2D());
				ACSFlash::Spawn(GetWorld(), P, 10.f, 90.f, 0.2f, BoltColor, 8.f);
				Destroy();
				return true;
			}
			return false;
		};
		if (Team == 1 && IsValid(G->Boarder) && !G->Boarder->bDead && TryHit(G->Boarder))
		{
			return;
		}
		for (ACSCrewman* C : G->Crew)
		{
			if (IsValid(C) && !C->bDead && C->Team != Team && TryHit(C))
			{
				return;
			}
		}
	}
	if (bWall)
	{
		ACSFlash::Spawn(GetWorld(), WallHit, 10.f, 70.f, 0.2f, BoltColor, 6.f);
		Destroy();
		return;
	}
	SetActorLocation(End);
}

ACSBeam::ACSBeam()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACSBeam::Spawn(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width)
{
	const FVector Dir = To - From;
	const float Len = Dir.Size();
	if (Len < 1.f)
	{
		return;
	}
	ACSBeam* Beam = CSVis::SpawnAt<ACSBeam>(World, (From + To) * 0.5f, FRotationMatrix::MakeFromZ(Dir / Len).Rotator());
	if (!Beam)
	{
		return;
	}
	UStaticMeshComponent* C = CSVis::AddPart(Beam, Beam->GetRootComponent(), TEXT("Cylinder"), FVector::ZeroVector, FRotator::ZeroRotator,
		FVector(Width, Width, Len / 100.f), Color, ECSMat::Additive, Beam->Glow);
	Beam->Mat = C ? Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)) : nullptr;
}

void ACSBeam::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / 0.12f, 0.f, 1.f);
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Intensity"), Glow * (1.f - T));
	}
	if (T >= 1.f)
	{
		Destroy();
	}
}
