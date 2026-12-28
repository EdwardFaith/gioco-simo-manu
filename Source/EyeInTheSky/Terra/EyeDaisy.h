#pragma once
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/EyeAssets.h"

// The corolla is a single detachable head. Decorative petals never enlarge the hit volume.
namespace EyeDaisy
{
    struct FSurface
    {
        TArray<FVector> P,N;
        TArray<int32> I;
        TArray<FVector2D> UV;
        void Lobe(FVector C,FVector Radial,FVector Size,float Curl,int Rings,int Sides)
        {
            const FVector Side=FVector::CrossProduct(Radial,FVector::ForwardVector);
            const int Start=P.Num();
            for(int j=0;j<=Rings;++j)
            {
                const double t=PI*(double(j)/Rings-0.5), u=FMath::Sin(t), r=FMath::Cos(t);
                for(int k=0;k<Sides;++k)
                {
                    const double a=2*PI*k/Sides, x=r*FMath::Cos(a), y=r*FMath::Sin(a);
                    const double Width=Size.Y*(1.+0.19*u);
                    P.Add(C+FVector::ForwardVector*(x*Size.X+Curl*(u*u-0.5*y*y))+Side*(Width*y)+Radial*(Size.Z*u));
                    N.Add((FVector::ForwardVector*(x/Size.X)+Side*(y/Width)+Radial*((u-2*Curl*u*x/Size.X)/Size.Z)).GetSafeNormal());
                    UV.Add(FVector2D(double(k)/Sides,double(j)/Rings));
                    if(j)
                    {
                        const int A=Start+(j-1)*Sides+k,B=Start+(j-1)*Sides+(k+1)%Sides;
                        I.Append({A,A+Sides,B,B,A+Sides,B+Sides});
                    }
                }
            }
        }
    };
    struct FFlower
    {
        FSurface Mat[3];
        FFlower()
        {
            Mat[0].Lobe(FVector(-2,0,6),FVector::UpVector,FVector(10,9,13),0,12,16);
            for(int i=0;i<18;++i)
            {
                const float A=i*2.f*PI/18.f;
                const FVector D(0,FMath::Sin(A),FMath::Cos(A));
                const float Len=i%2 ? 6.4f : 7.5f;
                Mat[1].Lobe(FVector(i%2?7:9,0,8)+D*(Len+4.f),D,FVector(0.95,2.52,Len),i%2?-1.4f:1.55f,8,6);
            }
            Mat[2].Lobe(FVector(10,0,8),FVector::UpVector,FVector(3.2,6.6,6.6),0,10,14);
            for(int i=1;i<=38;++i)
            {
                float R=0.93f*FMath::Sqrt(float(i)),A=2.39996f*i;
                Mat[2].Lobe(FVector(13.3f-0.042f*R*R,R*FMath::Cos(A),8+R*FMath::Sin(A)),FVector::UpVector,FVector(0.74,0.73,0.73),0,4,5);
            }
        }
    };
    inline void Bloom(AActor* Owner,USceneComponent* Parent,bool Big)
    {
        if(!Parent) return;
        static const FFlower Flower;
        auto* M=NewObject<UProceduralMeshComponent>(Owner);
        M->SetupAttachment(Parent);
        M->SetRelativeScale3D(FVector(Big?1.14:1.));
        M->ComponentTags.Add(TEXT("EyeModel"));
        M->ComponentTags.Add(TEXT("EyeNoBlock"));
        M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        M->SetGenerateOverlapEvents(false);
        M->SetCanEverAffectNavigation(false);
        for(int i=0;i<3;++i)
        {
            const auto& S=Flower.Mat[i];
            M->CreateMeshSection(i,S.P,S.I,S.N,S.UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        }
        auto* Petal=EyeAssets::ApplySurface(M,FLinearColor(0.92f,0.87f,0.72f),0.62f,0.f);
        auto* Heart=EyeAssets::ApplyNeon(M,FLinearColor(1.f,0.44f,0.025f),1.25f);
        EyeAssets::ApplySurface(M,FLinearColor(0.006f,0.008f,0.013f),0.52f,0.1f);
        M->SetMaterial(1,Petal);
        M->SetMaterial(2,Heart);
        M->RegisterComponent();
    }
}
