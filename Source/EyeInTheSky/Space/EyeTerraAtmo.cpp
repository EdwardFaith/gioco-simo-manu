// EYE IN THE SKY - L'ATMOSFERA (stessa classe di EyeTerraSpace.cpp).
//
// Salendo: a 750 m il cielo si scurisce, fra 1,6 e 1,9 km si passa uno STRATO DI NUVOLE, sopra 2,5 km
// sei in ORBITA: il mondo a blocchi sotto si spegne e il pianeta e' una sfera (le nuvole coprono il cambio).
// Andando veloci dentro l'aria (fra 0,6 e 3 km) la nave prende FUOCO DAVANTI (il rientro): un guscio di
// plasma arancione, scintille, la camera trema, il vento urla. Passando la soglia: "USCITA DALL'ATMOSFERA"
// o "INGRESSO NELL'ATMOSFERA".
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace EyeTerra;

namespace
{
	constexpr float CloudCellSize = 4500.f;
	constexpr int32 CloudCells = 7;          // celle per lato attorno alla camera (15x15)
	constexpr float CloudShowFrom = 100000.f;   // sotto 1 km non si vedono (dal suolo resta il cielo dell'Occhio)
	constexpr float CloudShowTo = 900000.f;

	uint32 CellHash(int32 X, int32 Y, int32 K)
	{
		uint32 H = (uint32)X * 73856093u ^ (uint32)Y * 19349663u ^ (uint32)K * 83492791u;
		H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15;
		return H;
	}
	float Rand01(uint32 H) { return (H & 0xFFFF) / 65535.f; }

	float Smooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

void AEyeTerraSpace::UpdateAtmosphere(const FVector& Cam, float Dt)
{
	// --- LE NUVOLE: una griglia di cumuli schiacciati che segue la camera a scatti di cella (non scivolano) ---
	if (!Clouds)
	{
		Clouds = NewObject<UInstancedStaticMeshComponent>(this);
		Clouds->SetupAttachment(RootComponent);
		Clouds->SetAbsolute(true, true, true);
		Clouds->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		Clouds->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		Clouds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Clouds->SetCastShadow(false);
		Clouds->bNeverDistanceCull = true;
		Clouds->SetCustomPrimitiveDataFloat(8, 1.f);   // FASE B: le nuvole si curvano col pianeta
		Clouds->SetCustomPrimitiveDataFloat(4, 0.95f);   // ruvide, senza riflessi
		Clouds->SetCustomPrimitiveDataFloat(5, 0.f);
		Clouds->RegisterComponent();
		Clouds->SetVisibility(false);
		const int32 N = (2 * CloudCells + 1) * (2 * CloudCells + 1) * 2;
		for (int32 i = 0; i < N; ++i) { Clouds->AddInstance(FTransform::Identity, false); }
	}
	// in ORBITA niente nuvole: viste dallo spazio erano chiazze di luce bianca sul nero (Claude di Simo)
	const bool bCloudsOn = Cam.Z > CloudShowFrom && Cam.Z < CloudShowTo && !bVoyage && !InOrbit(this);   // SISTEMA: in viaggio il pianeta di sotto si allontana
	if (Clouds->IsVisible() != bCloudsOn) { Clouds->SetVisibility(bCloudsOn); }
	if (bCloudsOn)
	{
		// il colore dell'aria del pianeta, appena accennato
		const FLinearColor A = Planet(PlanetAtWorld(Cam.X)).Atmo;
		const FLinearColor C = FMath::Lerp(FLinearColor(0.82f, 0.82f, 0.85f), A, 0.3f);
		Clouds->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.06f));
		const FIntPoint Cell(FMath::FloorToInt(Cam.X / CloudCellSize), FMath::FloorToInt(Cam.Y / CloudCellSize));
		if (Cell != CloudCell)
		{
			CloudCell = Cell;
			int32 i = 0;
			for (int32 y = -CloudCells; y <= CloudCells; ++y)
			for (int32 x = -CloudCells; x <= CloudCells; ++x)
			for (int32 k = 0; k < 2; ++k)
			{
				const int32 CX = Cell.X + x, CY = Cell.Y + y;
				const uint32 H = CellHash(CX, CY, k);
				const FVector P((CX + Rand01(H)) * CloudCellSize, (CY + Rand01(H >> 7)) * CloudCellSize, CloudZ + Rand01(H >> 11) * 25000.f);
				const float S = 5000.f + Rand01(H >> 3) * 6000.f;
				Clouds->UpdateInstanceTransform(i++, FTransform(FRotator(0.f, Rand01(H >> 5) * 360.f, 0.f), P, FVector(S / 100.f, S * (0.6f + Rand01(H >> 9) * 0.5f) / 100.f, S * 0.18f / 100.f)), true, false, true);
			}
			Clouds->MarkRenderStateDirty();
		}
	}

	// --- IL FUOCO DEL RIENTRO: chi vola veloce nell'aria ---
	AEyeSurvivor* P = GetPlayer();
	FVector ShipC = FVector::ZeroVector, ShipV = FVector::ZeroVector;
	bool bShip = false;
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(P))
	{
		ShipC = WS->GetActorLocation();
		ShipV = WS->GetVelocity();
		bShip = true;
	}
	else if (const AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->IsFlying())
	{
		FVector Off;
		if (P && (B->GetPilot() == P || B->IsAboard(P->GetActorLocation(), Off)))
		{
			ShipC = B->GetShipCenter();
			ShipV = B->GetShipVelocity();
			bShip = true;
		}
	}
	const float Z = ShipC.Z;
	const float Band = bShip ? Smooth(60000.f, 110000.f, Z) * (1.f - Smooth(250000.f, 320000.f, Z)) : 0.f;
	const float Heat = Band * Smooth(5000.f, 20000.f, ShipV.Size());
	if (!Plasma)
	{
		Plasma = NewObject<UStaticMeshComponent>(this);
		Plasma->SetupAttachment(RootComponent);
		Plasma->SetAbsolute(true, true, true);
		Plasma->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
		Plasma->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle")));
		Plasma->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Plasma->SetCastShadow(false);
		Plasma->bNeverDistanceCull = true;
		Plasma->RegisterComponent();
		Plasma->SetVisibility(false);
	}
	const bool bHot = Heat > 0.03f;
	if (Plasma->IsVisible() != bHot) { Plasma->SetVisibility(bHot); }
	if (bHot)
	{
		// un guscio allungato davanti alla nave, nella direzione del moto, che pulsa
		const FVector Dir = ShipV.GetSafeNormal();
		const float Pulse = 0.85f + 0.15f * FMath::Sin(Time * 23.f) + 0.1f * FMath::PerlinNoise1D(Time * 7.f);
		Plasma->SetWorldLocationAndRotation(ShipC + Dir * 900.f, Dir.Rotation());
		Plasma->SetWorldScale3D(FVector(48.f, 30.f, 30.f) * (1.f + 0.08f * Pulse));
		Plasma->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 0.42f + 0.15f * Pulse, 0.12f, 0.28f * Heat * Pulse));
		AEyeSurvivor::Shake(this, ShipC, Dt * 1.6f * Heat, 20000.f);
		AtmoFxTimer -= Dt;
		if (AtmoFxTimer <= 0.f)
		{
			AtmoFxTimer = 0.08f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
			{
				const FVector Front = ShipC + Dir * 1800.f + FMath::VRand() * 700.f;
				FX->Sparks(Front, -Dir, 6, FLinearColor(1.f, 0.5f, 0.15f), 3000.f);
				if (FMath::FRand() < Heat) { FX->Flash(Front, FLinearColor(1.f, 0.45f, 0.15f), 8.f * Heat, 3000.f, 0.1f); }
				FX->Smoke(ShipC - Dir * 1800.f + FMath::VRand() * 500.f, 1, 300.f, FLinearColor(0.35f, 0.3f, 0.28f), 1.2f, 0.f);
			}
		}
	}
	AtmoSfxTimer -= Dt;
	if (Heat > 0.15f && AtmoSfxTimer <= 0.f)
	{
		AtmoSfxTimer = 1.4f;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("amb_wind"), 0.5f + 0.5f * Heat, 0.7f + 0.3f * Heat); }
	}

	// --- LA SOGLIA: fuori e dentro l'atmosfera ---
	const bool bOrbitNow = InOrbit(this);
	if (bOrbitNow != bWasOrbit)
	{
		bWasOrbit = bOrbitNow;
		if (P && Time - AtmoMsgTime > 3.f)
		{
			AtmoMsgTime = Time;
			const FString Name = Planet(PlanetAtWorld(Cam.X)).Name;
			P->ShowMessage(bOrbitNow ? FString::Printf(TEXT("FUORI DALL'ATMOSFERA: %s E' SOTTO DI TE"), *Name) : FString::Printf(TEXT("INGRESSO NELL'ATMOSFERA DI %s"), *Name), 3.5f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(bOrbitNow ? TEXT("power_blink") : TEXT("jet_pass"), 0.9f, bOrbitNow ? 0.6f : 0.8f); }
			AEyeSurvivor::Shake(this, Cam, 0.4f, 1e9f);
		}
	}
}
