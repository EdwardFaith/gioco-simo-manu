// EYE IN THE SKY - (Claude delle costruzioni) La prova degli incrociatori che diventano citta' (-EyeNave=0,1,2): vedi EyeCruiserTownTour.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Subsystems/WorldSubsystem.h"
#include "Terra/EyeCruiserTown.h"
#include "EyeCruiserTownTour.generated.h"

class AEyeVoxelWorld;

UCLASS()
class UEyeCruiserTownTour : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { FString L; return Super::ShouldCreateSubsystem(Outer) && FParse::Value(FCommandLine::Get(), TEXT("EyeNave="), L, false); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeCruiserTownTour, STATGROUP_Tickables); }
	virtual void Tick(float Dt) override;
private:
	struct FView { float T; FVector From, At; };
	TArray<int32> Styles;
	TArray<FString> Times;
	int32 Cur = -1, Shot = -1, Frames = 0, Step = 0;
	float Clock = 0.f, ShotT = 0.f;
	double Sum = 0.0, Last = 0.0, Worst = 0.0, PoseMs = 0.0, BuildMs = 0.0, BuildWorst = 0.0;
	TArray<float> Ms[3];
	FTransform Ground = FTransform::Identity;
	EyeCruiserTown::FLanded Site;
	float LandT = -1.f, BiteT = 0.f;
	bool bBombed = false;
	void Walk(const AEyeVoxelWorld* W, int32 Style) const;
	EyeCruiserTown::FRig Rig;
	TWeakObjectPtr<AActor> Holder;
	bool bBuilt = false, bEnd = false;
	FVector FindFlat(const AEyeVoxelWorld* W, const FVector& Near, float Radius) const;
};
