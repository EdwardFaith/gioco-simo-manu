// EYE IN THE SKY - (Claude di Simo) IL CORPO A SCIAME DEI FNORD: qualche centinaio di insetti che volano insieme.
// Lo vede chi lo usa (intorno agli occhi) e lo vedono gli altri (al posto del corpo). Lo muove Terra/EyeFnordFlight.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EyeSwarmBody.generated.h"

UCLASS()
class UEyeSwarmBody : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()
public:
	static UEyeSwarmBody* Make(AActor* Owner);
	/** Center: il cuore dello sciame; Vel: verso dove corre (si allunga); Open 0..1: chiuso (il corpo) - aperto; bOwn: lo guardi da dentro. */
	void Fly(const FVector& Center, const FVector& Vel, float Open, bool bOwn, float Dt);
private:
	struct FBug { FVector Home, Pos, Spin; float Phase, Size; };
	TArray<FBug> Bugs;
	float Age = 0.f;
	bool bPlaced = false;
};
