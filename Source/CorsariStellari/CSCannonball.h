#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CSCannonball.generated.h"

class ACSShip;

// Palla di cannone al plasma.
UCLASS()
class CORSARISTELLARI_API ACSCannonball : public AActor
{
	GENERATED_BODY()

public:
	ACSCannonball();
	virtual void Tick(float DeltaSeconds) override;

	void Init(ACSShip* InShooter, int32 InTeam, const FVector& InVelocity, float InDamage, const FLinearColor& InColor);

private:
	void Explode(float Size);

	TWeakObjectPtr<ACSShip> Shooter;
	int32 Team = 0;
	FVector Velocity = FVector::ZeroVector;
	float Damage = 10.f;
	float Life = 2.5f;
	FLinearColor Color = FLinearColor::White;
	bool bReady = false;
};
