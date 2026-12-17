// EYE IN THE SKY - LO SPAZIO: gli altri pianeti nel cielo e il tunnel del salto oltre la luce.
//
// I pianeti sono regioni dello stesso mondo infinito, a 60 km l'uno dall'altro
// (EyeTerra::PlanetAt). Nello spazio si vedono come sfere lontane, ognuna col
// suo colore, l'alone dell'atmosfera e a volte l'anello. Guardandone uno, in
// plancia, J (tenuto) carica il SALTO: la nave-casa lo raggiunge in due secondi
// (AEyeTerraBase::UpdateWarp). Stessa mappa, niente caricamenti.
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 PlanetsShown = 6;       // tre per parte, piu' quello sotto di te (in orbita)
	constexpr int32 NumStreaks = 160;
}

void AEyeTerraSpace::UpdatePlanets(const FVector& Cam, float A, float Dt)
{
	// le sfere si creano una volta sola, poi si spostano
	if (PlanetBodies.Num() == 0)
	{
		for (int32 i = 0; i <= PlanetsShown; ++i)
		{
			UStaticMeshComponent* Halo = Box(FVector(100.f), FLinearColor::White, 3.f, TEXT("Sphere"));
			UStaticMeshComponent* Body = Box(FVector(100.f), FLinearColor::White, 0.f, TEXT("Sphere"));
			UStaticMeshComponent* Ring = Box(FVector(100.f), FLinearColor::White, 0.6f, TEXT("Cylinder"));
			for (UStaticMeshComponent* M : { Halo, Body, Ring })
			{
				M->bNeverDistanceCull = true;
				M->SetCastShadow(false);
				M->SetVisibility(false);
			}
			Body->SetCustomPrimitiveDataFloat(4, 0.85f);
			Body->SetCustomPrimitiveDataFloat(5, 0.f);
			PlanetHalos.Add(Halo);
			PlanetBodies.Add(Body);
			PlanetRings.Add(Ring);
		}
		Streaks = NewObject<UInstancedStaticMeshComponent>(this);
		Streaks->SetupAttachment(RootComponent);
		Streaks->SetAbsolute(true, true, true);
		Streaks->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		Streaks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Streaks->SetCastShadow(false);
		Streaks->bNeverDistanceCull = true;
		Streaks->RegisterComponent();
		EyeAssets::ApplyNeon(Streaks, FLinearColor(0.6f, 0.8f, 1.f), 0.f);
		FRandomStream R(777);
		for (int32 i = 0; i < NumStreaks; ++i)
		{
			const float Ang = R.FRandRange(0.f, 2.f * PI);
			const float Rad = R.FRandRange(900.f, 7000.f);
			StreakPos.Add(FVector(R.FRandRange(-30000.f, 30000.f), FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad));
			Streaks->AddInstance(FTransform::Identity, false);
		}
		Streaks->SetVisibility(false);
	}

	Marks.Reset();
	AimedPlanet = -1;
	// I pianeti stanno DAVVERO dove sono: ognuno e' una sfera sotto la sua fascia di mondo (centro a
	// PlanetCenterX, sotto il suolo di un raggio). Volando verso una sfera ci arrivi: la sua fascia e'
	// li' sotto. Si disegnano a 14 km dalla camera, grandi quanto si vedrebbero da dove sei.
	const bool bOrbitNow = InOrbit(this);
	const bool bShow = A > 0.05f || bOrbitNow;
	const int32 Here = PlanetAtWorld(Cam.X);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Look = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Vector() : FVector::ForwardVector;
	float BestAng = 1e9f;
	int32 k = 0;
	for (int32 d = -PlanetsShown / 2; d <= PlanetsShown / 2; ++d)
	{
		const int32 Idx = Here + d;
		UStaticMeshComponent* Body = PlanetBodies[k];
		UStaticMeshComponent* Halo = PlanetHalos[k];
		UStaticMeshComponent* Ring = PlanetRings[k];
		++k;
		const FPlanetInfo& P = Planet(Idx);
		const double R = PlanetVisualRadius(P.Size);
		const FVector Center(PlanetCenterX(Idx), Cam.Y, -R);
		const FVector V = Center - Cam;
		const double Dist = V.Size();
		// quello sotto di te si vede come sfera solo in orbita (piu' in basso c'e' il mondo a blocchi)
		if (!bShow || Dist < R * 1.001 || (d == 0 && !bOrbitNow))
		{
			Body->SetVisibility(false); Halo->SetVisibility(false); Ring->SetVisibility(false);
			continue;
		}
		const FVector Dir = V / Dist;
		const float Radius = (float)(PlanetDistance * R / Dist);   // stesso angolo visto da qui
		const FVector At = Cam + Dir * PlanetDistance;
		const bool bBig = Radius > PlanetDistance * 0.3f;
		Body->SetVisibility(true);
		Halo->SetVisibility(!bBig);
		Body->SetWorldLocation(At);
		Body->SetWorldScale3D(FVector(Radius * 2.f / 100.f));
		const float Em = d == 0 ? 0.04f : 0.15f * FMath::Max(A, 0.5f);
		Body->SetCustomPrimitiveDataVector4(0, FVector4(P.Color.R, P.Color.G, P.Color.B, Em));
		// l'alone: una sfera un poco piu' grande, dietro, accesa del colore dell'aria
		Halo->SetWorldLocation(Cam + Dir * (PlanetDistance + Radius * 1.2f));
		Halo->SetWorldScale3D(FVector(Radius * 2.25f / 100.f));
		Halo->SetCustomPrimitiveDataVector4(0, FVector4(P.Atmo.R, P.Atmo.G, P.Atmo.B, 2.5f * FMath::Max(A, 0.5f)));
		Ring->SetVisibility(P.bRing && !bBig);
		if (P.bRing && !bBig)
		{
			Ring->SetWorldLocation(At);
			Ring->SetWorldRotation(FRotator(18.f + (Idx % 5) * 9.f, Idx * 47.f, 12.f));
			Ring->SetWorldScale3D(FVector(Radius * 4.4f / 100.f, Radius * 4.4f / 100.f, Radius * 0.02f / 100.f));
			Ring->SetCustomPrimitiveDataVector4(0, FVector4(P.Atmo.R * 0.8f, P.Atmo.G * 0.75f, P.Atmo.B * 0.7f, 0.5f * FMath::Max(A, 0.5f)));
		}
		if (d == 0)
		{
			continue;   // il tuo: niente segno ne' salto
		}
		FPlanetMark M;
		M.Index = Idx;
		M.Dir = Dir;
		M.Radius = Radius;
		M.Distance = Dist - R;
		Marks.Add(M);
		// quello che guardi: il piu' vicino al centro della vista (entro il suo bordo + qualche grado)
		const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Look, Dir), -1.f, 1.f)));
		const float Edge = FMath::RadiansToDegrees(FMath::Atan(Radius / PlanetDistance)) + 6.f;
		if (Ang < Edge && Ang < BestAng)
		{
			BestAng = Ang;
			AimedPlanet = Idx;
		}
	}

	// il tunnel del salto: strisce di luce che corrono all'indietro attorno alla nave
	const AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	float Tunnel = 0.f;
	if (Base && Base->IsFlying())
	{
		if (Base->IsWarping())
		{
			const float T = Base->GetWarpTime();
			Tunnel = FMath::Clamp(T / 0.4f, 0.f, 1.f) * FMath::Clamp((2.6f - T) / 0.6f, 0.f, 1.f);
		}
		else
		{
			Tunnel = Base->GetWarpCharge() * 0.35f;
		}
	}
	if (Streaks)
	{
		const bool bOn = Tunnel > 0.01f;
		if (Streaks->IsVisible() != bOn) { Streaks->SetVisibility(bOn); }
		if (bOn)
		{
			const FVector F = Base->GetShipForward();
			const FQuat Q = F.Rotation().Quaternion();
			const float Speed = 30000.f + Tunnel * 220000.f;
			for (int32 i = 0; i < StreakPos.Num(); ++i)
			{
				FVector& S = StreakPos[i];
				S.X -= Speed * Dt;
				if (S.X < -30000.f) { S.X += 60000.f; }
				const FVector Pos = Cam + Q.RotateVector(S);
				Streaks->UpdateInstanceTransform(i, FTransform(Q, Pos, FVector(20.f + Tunnel * 90.f, 0.25f, 0.25f)), true, false, true);
			}
			Streaks->MarkRenderStateDirty();
			if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Streaks->GetMaterial(0)))
			{
				MID->SetScalarParameterValue(TEXT("Intensity"), 40.f * Tunnel);
			}
		}
	}
}
