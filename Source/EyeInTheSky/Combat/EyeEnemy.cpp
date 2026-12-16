#include "Combat/EyeEnemy.h"
#include "Combat/EyeEnemyAI.h"

#include "GameFramework/CharacterMovementComponent.h"

AEyeEnemy::AEyeEnemy()
{
	bPlayerTeam = false;
	BodyColor = FLinearColor(0.9f, 0.8f, 0.5f);   // bianco-oro sacrale
	TracerColor = FLinearColor(1.f, 0.55f, 0.05f); // proiettili arancio
	ProjectileSpeed = 3500.f; // abbastanza lenti da poterli schivare
	FireInterval = 0.9f;
	Bounty = 20;

	GetCharacterMovement()->MaxWalkSpeed = 450.f;

	AIControllerClass = AEyeEnemyAI::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
