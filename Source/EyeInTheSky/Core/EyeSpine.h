#pragma once
#include "CoreMinimal.h"

// Local presentation only. Angles in degrees, planar velocity in cm/s.
struct FEyeSpine
{
    FVector2D Filtered = FVector2D::ZeroVector;
    float PreviousYaw = 0.f, Turn = 0.f, Lead = 0.f, Bank = 0.f, Pitch = 0.f;
    bool bReady = false;

    FRotator Advance(float Dt, float Facing, const FVector& Local, float Phase,
                      float Weight, float Focus, float Sight, float TargetDelta)
    {
        if (Weight <= 0.001f || Dt > 0.3f || !FMath::IsFinite(Facing) || Local.ContainsNaN())
        {
            *this = FEyeSpine();
            return FRotator::ZeroRotator;
        }
        const FVector2D V(FMath::Clamp(Local.X,-900.,900.), FMath::Clamp(Local.Y,-900.,900.));
        if (!bReady) { PreviousYaw=Facing; Filtered=V; bReady=true; }
        const float Delta=FRotator::NormalizeAxis(Facing-PreviousYaw);
        PreviousYaw=Facing;
        const float Rate=FMath::Abs(Delta)>85.f ? 0.f : FMath::Clamp(Delta/FMath::Max(Dt,0.001f),-260.f,260.f);
        const float Fast=1.f-FMath::Exp(-14.f*Dt), Soft=1.f-FMath::Exp(-8.f*Dt);
        Filtered+=(V-Filtered)*Soft;
        const float Load=FMath::Clamp(float(Filtered.Size())/450.f,0.f,1.f);
        const float Strafe=FMath::Clamp(float(Filtered.Y)/350.f,-1.f,1.f);
        const float Step=FMath::Sin(Phase)*Load;
        Turn+=(Rate*0.047f-Turn)*Fast;
        Lead+=(FMath::Clamp(TargetDelta*0.6f,-28.f,28.f)+Turn*0.52f-Strafe*12.f+Step*4.f-Lead)*Fast;
        Bank+=(Strafe*5.f+Turn*0.32f+Step*1.6f-Bank)*Soft;
        Pitch+=(FMath::Clamp(Sight,-60.f,60.f)*0.27f-FMath::Clamp(float(V.X-Filtered.X)*0.014f,-4.f,5.f)-Pitch)*Fast;
        const float W=FMath::Clamp(Weight,0.f,1.f);
        return FRotator(Pitch*W, FMath::Clamp(Lead,-32.f,32.f)*W,Bank*W*(1.f-0.65f*Focus));
    }
};
