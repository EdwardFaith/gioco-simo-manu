#pragma once

#include "CoreMinimal.h"
#include "CSShip.h"
#include "CSPirateShip.generated.h"

// Nave pirata nemica con una semplice IA: pattuglia, insegue e spara di bordata.
UCLASS()
class CORSARISTELLARI_API ACSPirateShip : public ACSShip
{
	GENERATED_BODY()

public:
	ACSPirateShip();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Ammiraglia: piu' grande, piu' resistente, guarda il tesoro.
	void MakeFlagship();

	bool bFlagship = false;
	bool bAggro = false;
	float AggroRange = 12000.f;

protected:
	virtual void Die() override;

private:
	FVector Home = FVector::ZeroVector;
	FVector Waypoint = FVector::ZeroVector;
	float WaypointTimer = 0.f;
	float Side = 1.f;
	float SideTimer = 0.f;
	float Reaction = 0.f;
};
