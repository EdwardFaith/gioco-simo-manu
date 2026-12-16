#include "CSBoarding.h"

#include "CSEffects.h"
#include "CSGameMode.h"
#include "CSPirateShip.h"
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
	const FLinearColor Gold(0.9f, 0.65f, 0.2f);
	const FLinearColor Dark(0.06f, 0.06f, 0.07f);
	const FLinearColor Steel(0.8f, 0.85f, 0.9f);
	const FLinearColor Grip(0.25f, 0.12f, 0.05f);
	constexpr float HalfHeight = 88.f;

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

	bool IsWall(UWorld* World, const FVector& A, const FVector& B, FVector& OutHit, const AActor* Ignore = nullptr)
	{
		FHitResult Hit;
		FCollisionObjectQueryParams Obj;
		Obj.AddObjectTypesToQuery(ECC_WorldStatic);
		Obj.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Params;
		if (Ignore)
		{
			Params.AddIgnoredActor(Ignore);
		}
		if (World->LineTraceSingleByObjectType(Hit, A, B, Obj, Params))
		{
			OutHit = Hit.ImpactPoint;
			return true;
		}
		return false;
	}

	void SetupWalker(ACharacter* C)
	{
		C->GetCapsuleComponent()->InitCapsuleSize(34.f, HalfHeight);
		UCharacterMovementComponent* Move = C->GetCharacterMovement();
		// Le navi si muovono veloci: chi sta a bordo le segue senza "sweep".
		Move->bFastAttachedMove = true;
		Move->bOrientRotationToMovement = false;
		Move->MaxStepHeight = 50.f;
		Move->SetWalkableFloorAngle(50.f);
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
	SetupWalker(this);
	bUseControllerRotationYaw = true;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 620.f;
	Move->JumpZVelocity = 560.f;
	Move->AirControl = 0.4f;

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

	BallPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BallPivot"));
	BallPivot->SetupAttachment(Camera);
	BallPivot->SetRelativeLocation(FVector(55.f, -6.f, -34.f));
}

ACSGameMode* ACSBoarder::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

ACSPlayerShip* ACSBoarder::Ship() const
{
	ACSGameMode* G = GM();
	return G ? G->GetPlayerShip() : nullptr;
}

void ACSBoarder::BeginPlay()
{
	Super::BeginPlay();
	RebuildGear();
	SelectWeapon(0);
}

void ACSBoarder::RebuildGear()
{
	using namespace CSVis;
	for (UStaticMeshComponent* C : GearParts)
	{
		if (C)
		{
			C->DestroyComponent();
		}
	}
	GearParts.Reset();
	ACSPlayerShip* P = Ship();
	if (!P)
	{
		return;
	}
	const FCSInventory& Inv = P->Inv;
	const FCSMeleeType& M = Inv.GetMelee();
	const FCSRangedType& R = Inv.GetRanged();
	const FCSOutfitType& O = Inv.GetOutfit();
	const FRotator Zero = FRotator::ZeroRotator;
	auto Add = [&](USceneComponent* Parent, const TCHAR* Shape, const FVector& L, const FRotator& Rot, const FVector& S, const FLinearColor& C,
		ECSMat Mat = ECSMat::Lit, float Glow = 1.f)
	{
		if (UStaticMeshComponent* Part = AddPart(this, Parent, Shape, L, Rot, S, C, Mat, Glow))
		{
			Part->SetCastShadow(false);
			GearParts.Add(Part);
		}
	};

	// --- Arma bianca.
	switch (Inv.Melee)
	{
	case 1: // ascia
		Add(SwordPivot, TEXT("Cylinder"), FVector(0.f, 0.f, 8.f), Zero, FVector(0.03f, 0.03f, 0.42f), Grip);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 4.f, 26.f), Zero, FVector(0.025f, 0.1f, 0.12f), Steel * 0.6f);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 9.f, 26.f), Zero, FVector(0.03f, 0.02f, 0.14f), M.Glow, ECSMat::Additive, 1.f);
		break;
	case 2: // stocco
		Add(SwordPivot, TEXT("Cylinder"), FVector(0.f, 0.f, -6.f), Zero, FVector(0.028f, 0.028f, 0.13f), Grip);
		Add(SwordPivot, TEXT("Sphere"), FVector(0.f, 0.f, 2.f), Zero, FVector(0.07f, 0.07f, 0.04f), Gold);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 38.f), Zero, FVector(0.006f, 0.012f, 0.7f), Steel);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 38.f), Zero, FVector(0.014f, 0.025f, 0.72f), M.Glow, ECSMat::Additive, 0.7f);
		break;
	default: // sciabola
		Add(SwordPivot, TEXT("Cylinder"), FVector(0.f, 0.f, -6.f), Zero, FVector(0.03f, 0.03f, 0.13f), Grip);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 2.f), Zero, FVector(0.04f, 0.17f, 0.025f), Gold);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 30.f), Zero, FVector(0.01f, 0.03f, 0.55f), Steel);
		Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, 30.f), Zero, FVector(0.02f, 0.045f, 0.57f), M.Glow, ECSMat::Additive, 0.6f);
		break;
	}
	// Manica del vestito sul braccio della spada.
	Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, -27.f), Zero, FVector(0.09f, 0.09f, 0.28f), O.Main);
	Add(SwordPivot, TEXT("Cube"), FVector(0.f, 0.f, -14.f), Zero, FVector(0.1f, 0.1f, 0.04f), O.Trim);

	// --- Arma da fuoco.
	const FRotator AlongX(-90.f, 0.f, 0.f);
	switch (Inv.Ranged)
	{
	case 1: // trombone
		Add(GunPivot, TEXT("Cube"), FVector(4.f, 0.f, 0.f), Zero, FVector(0.22f, 0.06f, 0.09f), Grip);
		Add(GunPivot, TEXT("Cylinder"), FVector(24.f, 0.f, 2.f), AlongX, FVector(0.05f, 0.05f, 0.26f), Gold * 0.7f);
		Add(GunPivot, TEXT("Cone"), FVector(38.f, 0.f, 2.f), FRotator(90.f, 0.f, 0.f), FVector(0.1f, 0.1f, 0.08f), Gold * 0.7f);
		Add(GunPivot, TEXT("Cube"), FVector(10.f, 0.f, 5.f), Zero, FVector(0.12f, 0.065f, 0.02f), R.Glow, ECSMat::Glow, 4.f);
		MuzzleX = 42.f;
		break;
	case 2: // moschetto
		Add(GunPivot, TEXT("Cube"), FVector(-8.f, 0.f, -3.f), Zero, FVector(0.3f, 0.05f, 0.09f), Grip);
		Add(GunPivot, TEXT("Cylinder"), FVector(32.f, 0.f, 2.f), AlongX, FVector(0.03f, 0.03f, 0.6f), Dark);
		Add(GunPivot, TEXT("Cube"), FVector(22.f, 0.f, 5.f), Zero, FVector(0.3f, 0.02f, 0.015f), R.Glow, ECSMat::Glow, 4.f);
		MuzzleX = 62.f;
		break;
	default: // pistola
		Add(GunPivot, TEXT("Cube"), FVector(4.f, 0.f, 0.f), Zero, FVector(0.2f, 0.05f, 0.08f), Dark);
		Add(GunPivot, TEXT("Cylinder"), FVector(22.f, 0.f, 2.f), AlongX, FVector(0.035f, 0.035f, 0.22f), Gold * 0.7f);
		Add(GunPivot, TEXT("Cube"), FVector(4.f, 0.f, 5.f), Zero, FVector(0.12f, 0.055f, 0.03f), R.Glow, ECSMat::Glow, 4.f);
		Add(GunPivot, TEXT("Cube"), FVector(-3.f, 0.f, -7.f), FRotator(15.f, 0.f, 0.f), FVector(0.05f, 0.045f, 0.13f), Grip);
		MuzzleX = 36.f;
		break;
	}
	Add(GunPivot, TEXT("Cube"), FVector(-22.f, 0.f, -12.f), FRotator(20.f, 0.f, 0.f), FVector(0.28f, 0.09f, 0.09f), O.Main);
	Add(GunPivot, TEXT("Cube"), FVector(-8.f, 0.f, -8.f), FRotator(20.f, 0.f, 0.f), FVector(0.04f, 0.1f, 0.1f), O.Trim);

	// --- Palla di cannone tenuta con due mani.
	Add(BallPivot, TEXT("Sphere"), FVector::ZeroVector, Zero, FVector(0.5f), FLinearColor(0.12f, 0.11f, 0.1f));
	Add(BallPivot, TEXT("Sphere"), FVector(-4.f, 0.f, 18.f), Zero, FVector(0.12f), FLinearColor(1.f, 0.55f, 0.2f), ECSMat::Glow, 3.f);
	Add(BallPivot, TEXT("Cube"), FVector(-20.f, 24.f, -14.f), FRotator(25.f, 0.f, 0.f), FVector(0.3f, 0.09f, 0.09f), O.Main);
	Add(BallPivot, TEXT("Cube"), FVector(-20.f, -24.f, -14.f), FRotator(25.f, 0.f, 0.f), FVector(0.3f, 0.09f, 0.09f), O.Main);

	SwingLength = FMath::Clamp(M.Cooldown * 0.6f, 0.2f, 0.5f);
	UpdateGearVisibility();
}

void ACSBoarder::UpdateGearVisibility()
{
	const bool bHands = !bCarryBall && MannedCannon < 0;
	SwordPivot->SetVisibility(bHands && Weapon == 0, true);
	GunPivot->SetVisibility(bHands && Weapon == 1, true);
	BallPivot->SetVisibility(bCarryBall, true);
}

void ACSBoarder::SelectWeapon(int32 Index)
{
	Weapon = Index;
	SwingTime = -1.f;
	UpdateGearVisibility();
}

FString ACSBoarder::WeaponName() const
{
	const ACSPlayerShip* P = Ship();
	if (!P)
	{
		return FString();
	}
	return (Weapon == 0 ? P->Inv.GetMelee().Name : P->Inv.GetRanged().Name).ToUpper();
}

void ACSBoarder::PlaceCaptain(const FVector& FeetLocation, float Yaw)
{
	SetActorLocation(FeetLocation + FVector(0.f, 0.f, HalfHeight + 6.f), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	if (AController* C = GetController())
	{
		C->SetControlRotation(FRotator(0.f, Yaw, 0.f));
	}
}

void ACSBoarder::TakeHit(float Amount)
{
	if (bDead)
	{
		return;
	}
	const ACSPlayerShip* P = Ship();
	const float Armor = P ? P->Inv.GetOutfit().Armor : 0.f;
	Health -= Amount * (1.f - Armor);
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

// ---------------------------------------------------------------- Interazioni

ECSUse ACSBoarder::FindUse(int32& OutIndex) const
{
	OutIndex = -1;
	const ACSPlayerShip* P = Ship();
	if (!P || P->bDead || MannedCannon >= 0)
	{
		return ECSUse::None;
	}
	const FVector Feet = GetActorLocation() - FVector(0.f, 0.f, HalfHeight);
	const float K = P->GetModelScale();
	ECSUse Best = ECSUse::None;
	float BestDist = TNumericLimits<float>::Max();
	auto Try = [&](ECSUse What, const FVector& ModelSpot, float Range, int32 Index)
	{
		const FVector W = P->DeckPoint(ModelSpot);
		if (FMath::Abs(W.Z - Feet.Z) > 4.f * K)
		{
			return;
		}
		const float D = FVector::Dist2D(W, Feet);
		if (D < Range && D < BestDist)
		{
			BestDist = D;
			Best = What;
			OutIndex = Index;
		}
	};
	Try(ECSUse::Helm, ACSShip::HelmStand, 300.f, -1);
	for (int32 i = 0; i < P->Cannons.Num(); ++i)
	{
		Try(ECSUse::Cannon, P->Cannons[i].Stand, 260.f, i);
	}
	Try(ECSUse::Stash, ACSShip::StashSpot, 300.f, -1);
	Try(ECSUse::Ammo, ACSShip::AmmoSpot, 300.f, -1);
	Try(ECSUse::Chest, ACSShip::ChestSpot, 330.f, -1);
	Try(ECSUse::Wardrobe, ACSShip::WardrobeSpot, 380.f, -1);
	if (Best == ECSUse::Helm)
	{
		OutIndex = -1;
	}
	return Best;
}

FString ACSBoarder::GetPrompt() const
{
	const ACSPlayerShip* P = Ship();
	if (!P)
	{
		return FString();
	}
	if (MannedCannon >= 0 && P->Cannons.IsValidIndex(MannedCannon))
	{
		const bool bLoaded = P->Cannons[MannedCannon].bLoaded;
		if (bLoaded) return TEXT("CLICK  FUOCO!      F  lascia il cannone");
		if (bCarryBall) return TEXT("R  carica la palla      F  lascia il cannone");
		return TEXT("Cannone scarico: prendi una palla in stiva      F  lascia il cannone");
	}
	int32 Index = -1;
	switch (FindUse(Index))
	{
	case ECSUse::Helm:
		return TEXT("F  prendi il timone");
	case ECSUse::Cannon:
		if (!P->Cannons[Index].bLoaded && bCarryBall) return TEXT("F  carica il cannone");
		return P->Cannons[Index].bLoaded ? TEXT("F  usa il cannone (carico)") : TEXT("F  usa il cannone (scarico)");
	case ECSUse::Stash:
		if (bCarryBall) return TEXT("F  rimetti a posto la palla");
		return P->Inv.Cannonballs > 0
			? FString::Printf(TEXT("F  prendi una palla di cannone   (%d in stiva)"), P->Inv.Cannonballs)
			: FString(TEXT("Palle di cannone finite! Catturane altre ai pirati"));
	case ECSUse::Ammo:
		return FString::Printf(TEXT("F  rifornisci le munizioni   (%d / %d)"), P->Inv.Ammo, P->Inv.MaxAmmo);
	case ECSUse::Chest:
		return TEXT("F  apri il forziere (inventario e stiva)");
	case ECSUse::Wardrobe:
		return TEXT("F  armadio del capitano: cambia armi e vestiario");
	default:
		return FString();
	}
}

void ACSBoarder::LoadCannon(int32 Index)
{
	ACSPlayerShip* P = Ship();
	ACSGameMode* G = GM();
	if (!P || !G || !bCarryBall || !P->Cannons.IsValidIndex(Index) || P->Cannons[Index].bLoaded)
	{
		return;
	}
	bCarryBall = false;
	P->Cannons[Index].bLoaded = true;
	P->Cannons[Index].AutoTimer = 0.f;
	UseLock = 0.6f;
	ACSFlash::Spawn(GetWorld(), P->CannonMuzzle(Index), 20.f, 160.f, 0.3f, FLinearColor(1.f, 0.6f, 0.2f), 4.f);
	G->ShowMessage(TEXT("Cannone caricato!"), 1.5f);
	UpdateGearVisibility();
}

void ACSBoarder::ManCannon(int32 Index)
{
	ACSPlayerShip* P = Ship();
	if (!P || !P->Cannons.IsValidIndex(Index))
	{
		return;
	}
	MannedCannon = Index;
	const FCSCannon& C = P->Cannons[Index];
	const float Yaw = P->GetActorRotation().Yaw + C.Side * 90.f;
	PlaceCaptain(P->DeckPoint(C.Stand), Yaw);
	UseLock = 0.3f;
	UpdateGearVisibility();
}

void ACSBoarder::LeaveCannon()
{
	if (MannedCannon >= 0)
	{
		if (ACSPlayerShip* P = Ship())
		{
			P->ResetCannonAim(MannedCannon);
		}
	}
	MannedCannon = -1;
	UseLock = 0.3f;
	UpdateGearVisibility();
}

void ACSBoarder::Use(ECSUse What, int32 Index)
{
	ACSPlayerShip* P = Ship();
	ACSGameMode* G = GM();
	if (!P || !G)
	{
		return;
	}
	UseLock = 0.3f;
	switch (What)
	{
	case ECSUse::Helm:
		if (bCarryBall)
		{
			++P->Inv.Cannonballs;
			bCarryBall = false;
		}
		G->TakeHelm();
		return;
	case ECSUse::Cannon:
		if (bCarryBall && !P->Cannons[Index].bLoaded)
		{
			LoadCannon(Index);
		}
		else
		{
			ManCannon(Index);
		}
		return;
	case ECSUse::Stash:
		if (bCarryBall)
		{
			bCarryBall = false;
			++P->Inv.Cannonballs;
		}
		else if (P->Inv.Cannonballs > 0)
		{
			--P->Inv.Cannonballs;
			bCarryBall = true;
			G->ShowMessage(TEXT("Hai una palla di cannone: portala a un cannone scarico (F)"), 3.f);
		}
		UpdateGearVisibility();
		return;
	case ECSUse::Ammo:
		P->Inv.Ammo = P->Inv.MaxAmmo;
		G->ShowMessage(TEXT("Munizioni al completo!"), 2.f);
		return;
	case ECSUse::Chest:
		G->bShowInventory = !G->bShowInventory;
		return;
	case ECSUse::Wardrobe:
		G->bShowEquip = true;
		G->EquipCol = 0;
		G->EquipRow = P->Inv.Melee;
		return;
	default:
		return;
	}
}

void ACSBoarder::HandleEquipMenu(APlayerController* PC)
{
	ACSGameMode* G = GM();
	ACSPlayerShip* P = Ship();
	if (!G || !P)
	{
		return;
	}
	auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	FCSInventory& Inv = P->Inv;
	const int32 Rows[3] = { Inv.OwnedMelee.Num(), Inv.OwnedRanged.Num(), Inv.OwnedOutfit.Num() };

	if (Pressed(EKeys::A) || Pressed(EKeys::Left) || Pressed(EKeys::Gamepad_DPad_Left)) G->EquipCol = (G->EquipCol + 2) % 3;
	if (Pressed(EKeys::D) || Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Right)) G->EquipCol = (G->EquipCol + 1) % 3;
	G->EquipRow = FMath::Clamp(G->EquipRow, 0, Rows[G->EquipCol] - 1);
	if (Pressed(EKeys::W) || Pressed(EKeys::Up) || Pressed(EKeys::Gamepad_DPad_Up) || Pressed(EKeys::MouseScrollUp))
	{
		G->EquipRow = (G->EquipRow + Rows[G->EquipCol] - 1) % Rows[G->EquipCol];
	}
	if (Pressed(EKeys::S) || Pressed(EKeys::Down) || Pressed(EKeys::Gamepad_DPad_Down) || Pressed(EKeys::MouseScrollDown))
	{
		G->EquipRow = (G->EquipRow + 1) % Rows[G->EquipCol];
	}
	if (Pressed(EKeys::SpaceBar) || Pressed(EKeys::Enter) || Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		const int32 R = G->EquipRow;
		TArray<bool>& Owned = G->EquipCol == 0 ? Inv.OwnedMelee : (G->EquipCol == 1 ? Inv.OwnedRanged : Inv.OwnedOutfit);
		if (!Owned[R])
		{
			G->ShowMessage(TEXT("Non lo possiedi ancora: cercalo nelle stive dei pirati!"), 2.5f);
		}
		else
		{
			if (G->EquipCol == 0) { Inv.Melee = R; SelectWeapon(0); }
			else if (G->EquipCol == 1) { Inv.Ranged = R; SelectWeapon(1); }
			else { Inv.Outfit = R; }
			RebuildGear();
			P->RefreshInterior();
			G->ShowMessage(TEXT("Equipaggiamento cambiato!"), 1.5f);
		}
	}
	if (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Right) || Pressed(EKeys::Gamepad_FaceButton_Top))
	{
		G->bShowEquip = false;
		UseLock = 0.3f;
	}
}

void ACSBoarder::TickCannon(APlayerController* PC, float DeltaSeconds)
{
	ACSPlayerShip* P = Ship();
	ACSGameMode* G = GM();
	if (!P || !G || !P->Cannons.IsValidIndex(MannedCannon))
	{
		MannedCannon = -1;
		return;
	}
	auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	const FCSCannon& C = P->Cannons[MannedCannon];

	// Mira: il cannone ruota di +-40 gradi rispetto al fianco della nave.
	FRotator CR = PC->GetControlRotation();
	const float BaseYaw = P->GetActorRotation().Yaw + C.Side * 90.f;
	CR.Yaw = BaseYaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(BaseYaw, CR.Yaw), -40.f, 40.f);
	CR.Pitch = FMath::ClampAngle(CR.Pitch, -8.f, 25.f);
	PC->SetControlRotation(CR);
	P->AimCannon(MannedCannon, CR.Vector());

	// Resta al suo posto dietro il cannone.
	const FVector Stand = P->DeckPoint(C.Stand) + FVector(0.f, 0.f, HalfHeight + 6.f);
	if (FVector::Dist2D(Stand, GetActorLocation()) > 40.f)
	{
		SetActorLocation(FVector(Stand.X, Stand.Y, GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (UseLock > 0.f)
	{
		return;
	}
	if (Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_RightTrigger) || Pressed(EKeys::SpaceBar))
	{
		if (P->bGrappled)
		{
			G->ShowMessage(TEXT("Siamo agganciati: niente cannonate durante l'arrembaggio!"), 2.f);
		}
		else if (P->FireCannon(MannedCannon))
		{
			CR.Pitch += 4.f;
			PC->SetControlRotation(CR);
			UseLock = 0.25f;
		}
		else
		{
			G->ShowMessage(bCarryBall ? TEXT("Cannone scarico: premi R per caricarlo") : TEXT("Cannone scarico! Prendi una palla nella stiva"), 2.f);
		}
	}
	if (Pressed(EKeys::R) || Pressed(EKeys::Gamepad_FaceButton_Left))
	{
		LoadCannon(MannedCannon);
	}
	if (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top) || Pressed(EKeys::Gamepad_FaceButton_Right))
	{
		LeaveCannon();
	}
}

// ---------------------------------------------------------------- Combattimento

void ACSBoarder::Attack()
{
	Weapon == 0 ? SwingMelee() : ShootRanged();
}

void ACSBoarder::SwingMelee()
{
	ACSGameMode* G = GM();
	ACSPlayerShip* P = Ship();
	if (!G || !P)
	{
		return;
	}
	const FCSMeleeType& M = P->Inv.GetMelee();
	AttackCooldown = M.Cooldown;
	SwingTime = 0.f;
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
		if (Dist < M.Reach && FMath::Abs(To.Z) < 160.f && FVector::DotProduct(To.GetSafeNormal2D(), View.GetSafeNormal2D()) > 0.35f)
		{
			C->TakeHit(M.Damage, To.GetSafeNormal2D());
			ACSFlash::Spawn(GetWorld(), C->GetActorLocation() + FVector(0.f, 0.f, 20.f) - To.GetSafeNormal2D() * 30.f, 10.f, 70.f, 0.2f, M.Glow, 8.f);
			bHit = true;
		}
	}
	if (!bHit)
	{
		ACSFlash::Spawn(GetWorld(), Eye + View * 120.f, 5.f, 40.f, 0.15f, M.Glow, 3.f);
	}
}

void ACSBoarder::ShootRanged()
{
	ACSGameMode* G = GM();
	ACSPlayerShip* P = Ship();
	if (!G || !P)
	{
		return;
	}
	const FCSRangedType& R = P->Inv.GetRanged();
	if (P->Inv.Ammo <= 0)
	{
		AttackCooldown = 0.4f;
		G->ShowMessage(TEXT("Munizioni finite! Usa l'arma bianca (1) o rifornisciti in stiva"), 2.f);
		return;
	}
	--P->Inv.Ammo;
	AttackCooldown = R.Cooldown;
	Recoil = 1.f;

	const FVector Eye = Camera->GetComponentLocation();
	const FVector Muzzle = GunPivot->GetComponentTransform().TransformPosition(FVector(MuzzleX, 0.f, 2.f));
	ACSFlash::Spawn(GetWorld(), Muzzle, 5.f, 30.f + 10.f * R.Pellets, 0.08f, R.Glow, 10.f);
	for (int32 Shot = 0; Shot < R.Pellets; ++Shot)
	{
		FVector Dir = Camera->GetForwardVector();
		if (R.Spread > 0.f)
		{
			Dir = FMath::VRandCone(Dir, FMath::DegreesToRadians(R.Spread));
		}
		FVector End = Eye + Dir * 8000.f;
		FVector WallHit;
		if (IsWall(GetWorld(), Eye, End, WallHit, this))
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
			FVector Pt;
			if (SegmentHitsCharacter(Eye, End, C, 6.f, Pt))
			{
				const float D = FVector::DistSquared(Eye, Pt);
				if (D < BestDist)
				{
					BestDist = D;
					Best = C;
					BestPoint = Pt;
				}
			}
		}
		ACSBeam::Spawn(GetWorld(), Muzzle, BestPoint, R.Glow, R.Pellets > 1 ? 0.03f : 0.06f);
		ACSFlash::Spawn(GetWorld(), BestPoint, 10.f, 80.f, 0.2f, R.Glow, 8.f, (Best || Shot > 0) ? 0.f : 400.f);
		if (Best)
		{
			Best->TakeHit(R.Damage, Dir.GetSafeNormal2D());
		}
	}
}

void ACSBoarder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AttackCooldown -= DeltaSeconds;
	UseLock -= DeltaSeconds;
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds);
	Recoil = FMath::Max(0.f, Recoil - DeltaSeconds * 8.f);

	// Animazioni delle armi.
	if (SwingTime >= 0.f)
	{
		SwingTime += DeltaSeconds;
		const float T = FMath::Clamp(SwingTime / SwingLength, 0.f, 1.f);
		const float Slash = FMath::Sin(T * PI);
		SwordPivot->SetRelativeRotation(FRotator(-45.f - 60.f * Slash, -60.f * Slash, 20.f - 50.f * Slash));
		if (T >= 1.f) SwingTime = -1.f;
	}
	else
	{
		SwordPivot->SetRelativeRotation(FRotator(-45.f, 0.f, 20.f));
	}
	GunPivot->SetRelativeRotation(FRotator(Recoil * 12.f, 0.f, 0.f));
	BallPivot->SetRelativeLocation(FVector(55.f, -6.f, -34.f + FMath::Sin(GetWorld()->GetTimeSeconds() * 3.f) * 1.5f));
	// Al cannone ci si alza un po' per guardare oltre la canna.
	const float EyeZ = FMath::FInterpTo(Camera->GetRelativeLocation().Z, MannedCannon >= 0 ? 150.f : 64.f, DeltaSeconds, 8.f);
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeZ));

	ACSGameMode* G = GM();
	ACSPlayerShip* P = Ship();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (bDead || !G || !P || !PC || G->Phase != ECSPhase::Playing)
	{
		return;
	}
	auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
	auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

	// Armadio aperto: il menu ha la precedenza.
	if (G->bShowEquip)
	{
		HandleEquipMenu(PC);
		return;
	}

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

	if (MannedCannon >= 0)
	{
		TickCannon(PC, DeltaSeconds);
		return;
	}

	// Camminare, correre, saltare. Il vestiario cambia la velocita'.
	const FRotator YawRot(0.f, CR.Yaw, 0.f);
	float Fwd = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	float Side = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	if (Down(EKeys::W) || Down(EKeys::Up)) Fwd += 1.f;
	if (Down(EKeys::S) || Down(EKeys::Down)) Fwd -= 1.f;
	if (Down(EKeys::D) || Down(EKeys::Right)) Side += 1.f;
	if (Down(EKeys::A) || Down(EKeys::Left)) Side -= 1.f;
	AddMovementInput(YawRot.Vector(), FMath::Clamp(Fwd, -1.f, 1.f));
	AddMovementInput(FRotationMatrix(YawRot).GetScaledAxis(EAxis::Y), FMath::Clamp(Side, -1.f, 1.f));
	const float SpeedMult = P->Inv.GetOutfit().SpeedMult * (bCarryBall ? 0.8f : 1.f);
	const bool bRun = Down(EKeys::LeftShift) || Down(EKeys::Gamepad_LeftThumbstick);
	GetCharacterMovement()->MaxWalkSpeed = (bRun ? 1050.f : 620.f) * SpeedMult;
	if (Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		Jump();
	}

	// Interazioni (tasto F).
	if (UseLock <= 0.f && (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top)))
	{
		int32 Index = -1;
		const ECSUse What = FindUse(Index);
		if (What != ECSUse::None)
		{
			Use(What, Index);
			if (What == ECSUse::Helm)
			{
				return;   // questo personaggio e' stato distrutto
			}
		}
	}

	// Armi (non con una palla di cannone in mano).
	if (!bCarryBall)
	{
		if (Pressed(EKeys::One)) SelectWeapon(0);
		if (Pressed(EKeys::Two)) SelectWeapon(1);
		if (Pressed(EKeys::MouseScrollUp) || Pressed(EKeys::MouseScrollDown) || Pressed(EKeys::Gamepad_FaceButton_Left))
		{
			SelectWeapon(1 - Weapon);
		}
		if (AttackCooldown <= 0.f && !G->bShowInventory)
		{
			const bool bAuto = Weapon == 1 && P->Inv.GetRanged().bAuto;
			const bool bAttack = bAuto
				? (Down(EKeys::LeftMouseButton) || Down(EKeys::Gamepad_RightTrigger))
				: (Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_RightTrigger));
			if (bAttack)
			{
				Attack();
			}
		}
	}
	else if (Pressed(EKeys::G))
	{
		// Getta la palla (torna magicamente nella rastrelliera).
		bCarryBall = false;
		++P->Inv.Cannonballs;
		UpdateGearVisibility();
	}

	// Medikit.
	if (Pressed(EKeys::H) || Pressed(EKeys::Gamepad_DPad_Up))
	{
		if (P->Inv.Medkits > 0 && Health < MaxHealth)
		{
			--P->Inv.Medkits;
			Health = FMath::Min(MaxHealth, Health + 45.f);
			G->ShowMessage(TEXT("Medikit usato (+45 vita)"), 2.f);
		}
	}

	// Arrembaggio: B per lanciare i rampini o per tornare sulla Cometa.
	if ((Pressed(EKeys::B) || Pressed(EKeys::Gamepad_DPad_Down)) && G->BoardingCooldown <= 0.f)
	{
		if (G->IsBoarding())
		{
			G->EndBoarding();
			return;
		}
		if (ACSPirateShip* Target = G->FindBoardTarget())
		{
			G->StartBoarding(Target);
			return;
		}
		G->ShowMessage(TEXT("Nessuna nave pirata abbastanza vicina da abbordare."), 2.f);
	}

	// Caduto nel vuoto: la ciurma ti ripesca, ma fa male.
	ACSShip* Ref = G->IsBoarding() ? static_cast<ACSShip*>(G->BoardedShip) : static_cast<ACSShip*>(P);
	if (Ref && GetActorLocation().Z < Ref->GetActorLocation().Z - 70.f * Ref->GetModelScale())
	{
		PlaceCaptain(Ref->DeckPoint(ACSShip::BoardSpot), Ref->GetActorRotation().Yaw);
		G->ShowMessage(TEXT("Sei caduto nel vuoto! La ciurma ti ha ripescato con una cima."), 3.f);
		TakeHit(20.f);
	}
}

// ================================================================ Pirati a piedi

ACSCrewman::ACSCrewman()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	SetupWalker(this);
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->MaxWalkSpeed = 380.f;

	WeaponPivot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponPivot"));
	WeaponPivot->SetupAttachment(GetCapsuleComponent());
	WeaponPivot->SetRelativeLocation(FVector(18.f, 28.f, 8.f));
}

ACSGameMode* ACSCrewman::GM() const
{
	return GetWorld() ? Cast<ACSGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
}

void ACSCrewman::PlaceAt(const FVector& FeetLocation, float Yaw)
{
	SetActorLocation(FeetLocation + FVector(0.f, 0.f, HalfHeight + 6.f), false, nullptr, ETeleportType::TeleportPhysics);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	DeckZ = FeetLocation.Z;
}

void ACSCrewman::Setup(int32 InTeam, bool bInGunner, bool bInTough)
{
	using namespace CSVis;
	Team = InTeam;
	bGunner = bInGunner;
	bTough = bInTough;
	MaxHealth = Health = bTough ? 130.f : (Team == 0 ? 80.f : 60.f);
	DeckZ = GetActorLocation().Z - HalfHeight;
	AttackCooldown = FMath::FRandRange(0.8f, 2.f);
	GetCharacterMovement()->MaxWalkSpeed = bGunner ? 360.f : 440.f;

	USceneComponent* R = GetCapsuleComponent();
	const bool bEnemy = Team == 1;
	const FLinearColor Glow = bEnemy ? EnemyGlow : AllyGlow;
	FLinearColor Coat = bEnemy ? FLinearColor(0.32f, 0.04f, 0.05f) : FLinearColor(0.08f, 0.14f, 0.4f);
	if (bTough) Coat = FLinearColor(0.04f, 0.04f, 0.05f);
	const FLinearColor Skin = bEnemy ? FLinearColor(0.32f, 0.48f, 0.3f)
		: (FMath::RandBool() ? FLinearColor(0.72f, 0.52f, 0.38f) : FLinearColor(0.4f, 0.55f, 0.85f));
	const FLinearColor Boots(0.06f, 0.05f, 0.05f);
	const float Big = bTough ? 1.15f : 1.f;

	AddPart(this, R, TEXT("Cylinder"), FVector(0.f, 12.f, -60.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.55f), Boots);
	AddPart(this, R, TEXT("Cylinder"), FVector(0.f, -12.f, -60.f), FRotator::ZeroRotator, FVector(0.13f, 0.13f, 0.55f), Boots);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(0.3f, 0.46f, 0.62f) * Big, Coat);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 0.f, -24.f), FRotator::ZeroRotator, FVector(0.33f, 0.48f, 0.06f) * Big, bEnemy ? Boots : FLinearColor(0.8f, 0.6f, 0.2f));
	AddPart(this, R, TEXT("Cube"), FVector(0.f, 29.f, 6.f), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.5f), Coat * 0.8f);
	AddPart(this, R, TEXT("Cube"), FVector(0.f, -29.f, 6.f), FRotator::ZeroRotator, FVector(0.11f, 0.11f, 0.5f), Coat * 0.8f);
	AddPart(this, R, TEXT("Sphere"), FVector(0.f, 0.f, 54.f), FRotator::ZeroRotator, FVector(0.38f, 0.36f, 0.4f), Skin);
	AddPart(this, R, TEXT("Sphere"), FVector(15.f, 8.f, 58.f), FRotator::ZeroRotator, FVector(0.07f), Glow, ECSMat::Glow, 6.f);
	AddPart(this, R, TEXT("Sphere"), FVector(15.f, -8.f, 58.f), FRotator::ZeroRotator, FVector(0.07f), Glow, ECSMat::Glow, 6.f);
	if (bEnemy)
	{
		// Tricorno scuro.
		AddPart(this, R, TEXT("Cylinder"), FVector(0.f, 0.f, 72.f), FRotator::ZeroRotator, FVector(0.62f, 0.62f, 0.03f), Boots);
		AddPart(this, R, TEXT("Cone"), FVector(0.f, 0.f, 86.f), FRotator::ZeroRotator, FVector(0.4f, 0.4f, 0.3f), Boots);
	}
	else
	{
		// Bandana colorata.
		AddPart(this, R, TEXT("Sphere"), FVector(-2.f, 0.f, 64.f), FRotator::ZeroRotator, FVector(0.4f, 0.38f, 0.22f), FLinearColor(0.9f, 0.55f, 0.1f));
	}

	if (bGunner)
	{
		AddPart(this, WeaponPivot, TEXT("Cylinder"), FVector(14.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f), FVector(0.04f, 0.04f, 0.3f), Boots);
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
	if (!G || !G->IsBoarding())
	{
		return nullptr;
	}
	if (Team == 0 && !bBoarding)
	{
		return nullptr;   // chi e' rimasto ai cannoni non combatte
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
	if (Team == 1 && IsValid(G->Captain) && !G->Captain->bDead)
	{
		Consider(G->Captain);
	}
	for (ACSCrewman* C : G->Crew)
	{
		if (IsValid(C) && !C->bDead && C->Team != Team && (C->Team == 1 || C->bBoarding))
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

	// Caduto fuori bordo.
	if (GetActorLocation().Z < DeckZ - 3000.f)
	{
		if (Team == 0 && HomeShip.IsValid() && !bBoarding)
		{
			PlaceAt(HomeShip->DeckPoint(HomeLocal), HomeShip->GetActorRotation().Yaw + HomeYaw);
		}
		else
		{
			Die();
		}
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
		if (Team == 0 && bBoarding && IsValid(G->Captain))
		{
			// Ponte libero: la ciurma resta vicino al capitano.
			const FVector To = G->Captain->GetActorLocation() - GetActorLocation();
			if (To.Size2D() > 300.f)
			{
				AddMovementInput(To.GetSafeNormal2D(), 1.f);
			}
		}
		else if (Team == 0 && HomeShip.IsValid())
		{
			// Al suo posto vicino ai cannoni, guardando fuori bordo.
			const FVector Home = HomeShip->DeckPoint(HomeLocal);
			const FVector To = Home - (GetActorLocation() - FVector(0.f, 0.f, HalfHeight));
			if (To.Size2D() > 120.f)
			{
				AddMovementInput(To.GetSafeNormal2D(), 0.6f);
			}
			else
			{
				SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, HomeShip->GetActorRotation().Yaw + HomeYaw, 0.f), DeltaSeconds, 3.f));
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

		if (AttackCooldown <= 0.f && Dist < 2600.f)
		{
			AttackCooldown = FMath::FRandRange(1.5f, 2.4f);
			const FVector Muzzle = WeaponPivot->GetComponentTransform().TransformPosition(FVector(30.f, 0.f, 0.f));
			const FVector Aim = Target->GetActorLocation() + FVector(0.f, 0.f, 30.f) + FMath::VRand() * 40.f;
			const FVector Vel = (Aim - Muzzle).GetSafeNormal() * 1700.f;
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
		if (Team == 1 && IsValid(G->Captain) && !G->Captain->bDead && TryHit(G->Captain))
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

void ACSBeam::Spawn(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float InLife)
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
	Beam->Life = FMath::Max(InLife, 0.02f);
	UStaticMeshComponent* C = CSVis::AddPart(Beam, Beam->GetRootComponent(), TEXT("Cylinder"), FVector::ZeroVector, FRotator::ZeroRotator,
		FVector(Width, Width, Len / 100.f), Color, ECSMat::Additive, Beam->Glow);
	Beam->Mat = C ? Cast<UMaterialInstanceDynamic>(C->GetMaterial(0)) : nullptr;
}

void ACSBeam::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float T = FMath::Clamp(Age / Life, 0.f, 1.f);
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Intensity"), Glow * (1.f - T));
	}
	if (T >= 1.f)
	{
		Destroy();
	}
}
