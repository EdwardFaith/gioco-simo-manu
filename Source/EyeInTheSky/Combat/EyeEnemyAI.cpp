#include "Combat/EyeEnemyAI.h"
#include "Core/EyeCharacter.h"

#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

AEyeEnemyAI::AEyeEnemyAI()
{
	PrimaryActorTick.bCanEverTick = true;
}

AEyeCharacter* AEyeEnemyAI::FindTarget(AEyeCharacter* Me) const
{
	// Il bersaglio piu' vicino della squadra del giocatore: il corpo di Edward
	// oppure un nemico che il giocatore sta controllando con l'Hacking Mentale.
	AEyeCharacter* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
	{
		AEyeCharacter* C = *It;
		if (C == Me || C->IsDead() || !C->bPlayerTeam || C->IsHidden())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(C->GetActorLocation(), Me->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = C;
		}
	}
	return Best;
}

void AEyeEnemyAI::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AEyeCharacter* Me = GetPawn<AEyeCharacter>();
	if (!Me || Me->IsDead() || DeltaSeconds <= 0.f)
	{
		return; // morto, oppure congelato dal Fermo Tempo
	}

	AliveTime += DeltaSeconds;
	if (AliveTime < SpawnGrace)
	{
		return;
	}

	AEyeCharacter* Target = FindTarget(Me);
	const float Dist = Target ? FVector::Dist(Target->GetActorLocation(), Me->GetActorLocation()) : 0.f;
	if (!Target || Dist > ChaseRange)
	{
		ClearFocus(EAIFocusPriority::Gameplay);
		return; // nessuno da cacciare qui vicino
	}

	if (Dist <= SightRange && LineOfSightTo(Target))
	{
		bChasingDirectly = false;
		StopMovement();
		SetFocus(Target, EAIFocusPriority::Gameplay);
		SeenTime += DeltaSeconds;

		if (SeenTime >= ReactionTime + (bAlerted ? 0.f : UnawareExtraReaction))
		{
			const FVector AimPoint = Target->GetActorLocation() + Target->GetActorUpVector() * 40.f;
			FRotator Aim = (AimPoint - Me->GetMuzzleLocation(Me->GetActorRotation())).Rotation();
			Aim.Yaw += FMath::FRandRange(-AimSpreadDegrees, AimSpreadDegrees);
			Aim.Pitch += FMath::FRandRange(-AimSpreadDegrees, AimSpreadDegrees);
			Me->FireWeapon(Aim);
			bAlerted = true;
		}
		return;
	}

	if (!bAlerted)
	{
		SeenTime = 0.f;
		return; // ignaro: resta di guardia
	}

	// Non lo vedo: lo inseguo.
	SeenTime = FMath::Max(0.f, SeenTime - DeltaSeconds);
	ClearFocus(EAIFocusPriority::Gameplay);

	if (!bChasingDirectly && GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const EPathFollowingRequestResult::Type Result =
			MoveToActor(Target, 150.f, true, true, /*bCanStrafe*/ false);
		bChasingDirectly = (Result == EPathFollowingRequestResult::Failed);
	}

	if (bChasingDirectly)
	{
		// Niente navmesh (es. sui pianeti): cammina dritto sul piano locale.
		const FVector Up = -Me->GetCharacterMovement()->GetGravityDirection();
		const FVector ToTarget = FVector::VectorPlaneProject(Target->GetActorLocation() - Me->GetActorLocation(), Up).GetSafeNormal();
		SetControlRotation(FRotationMatrix::MakeFromXZ(ToTarget, Up).Rotator());
		Me->AddMovementInput(ToTarget, 1.f);
	}
}

void AEyeEnemyAI::AlertNear(const UWorld* World, const FVector& Location, float Radius)
{
	for (TActorIterator<AEyeEnemyAI> It(World); It; ++It)
	{
		if (const APawn* P = It->GetPawn(); P && FVector::DistSquared(P->GetActorLocation(), Location) < FMath::Square(Radius))
		{
			It->bAlerted = true;
		}
	}
}
