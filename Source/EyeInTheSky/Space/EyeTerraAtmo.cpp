// EYE IN THE SKY - L'ATMOSFERA (stessa classe di EyeTerraSpace.cpp).
//
// Salendo: a 750 m il cielo si scurisce, fra 0,7 e 2 km si passano i VELI DELL'ARIA (colore del pianeta), sopra 2,5 km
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
	// --- L'ARIA: non piu' cumuli a quadrati ma STRATI CONTINUI e semitrasparenti del colore dell'atmosfera del
	// pianeta. Quattro veli uno sopra l'altro: salendo con la nave li attraversi e il mondo sotto si tinge piano.
	// Ogni velo segue la camera e sfuma ai bordi, vicino alla camera e dove tocca il terreno (M_AtmoLayer). ---
	static const float LayerZ[] = { 70000.f, 115000.f, 160000.f, 205000.f };
	static const float LayerA[] = { 0.08f, 0.10f, 0.12f, 0.10f };
	constexpr int32 NumLayers = UE_ARRAY_COUNT(LayerZ);
	constexpr float LayerR = 700000.f;   // 7 km: oltre si sfuma
	if (AtmoLayers.Num() == 0)
	{
		UMaterialInterface* Mat = EyeAssets::Material(TEXT("M_AtmoLayer"));
		for (int32 i = 0; i < NumLayers; ++i)
		{
			UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(this);
			L->SetupAttachment(RootComponent);
			L->SetAbsolute(true, true, true);
			L->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
			L->SetMaterial(0, Mat ? Mat : EyeAssets::Material(TEXT("M_TerraGlowParticle")));
			L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			L->SetCastShadow(false);
			L->bNeverDistanceCull = true;
			L->SetWorldScale3D(FVector(LayerR * 2.f / 100.f, LayerR * 2.f / 100.f, 0.02f));
			L->SetCustomPrimitiveDataFloat(4, LayerR);
			L->SetTranslucentSortPriority(-1);
			L->RegisterComponent();
			L->SetVisibility(false);
			AtmoLayers.Add(L);
		}
	}
	if (Clouds) { Clouds->SetVisibility(false); }
	// dal suolo non si vedono (resta il cielo dell'Occhio); in orbita e in viaggio nemmeno
	const float Show = Smooth(45000.f, 90000.f, Cam.Z) * (bVoyage || InOrbit(this) ? 0.f : 1.f);
	const FLinearColor A = Planet(PlanetAtWorld(Cam.X)).Atmo;
	for (int32 i = 0; i < AtmoLayers.Num(); ++i)
	{
		UStaticMeshComponent* L = AtmoLayers[i];
		if (!L) { continue; }
		const bool bOn = Show > 0.01f;
		if (L->IsVisible() != bOn) { L->SetVisibility(bOn); }
		if (!bOn) { continue; }
		// segue la camera in pianta (e' uniforme: non si vede scivolare)
		L->SetWorldLocation(FVector(Cam.X, Cam.Y, LayerZ[i]));
		// piu' in alto il velo e' piu' chiaro e piu' colorato
		const float K = (float)i / (float)FMath::Max(1, NumLayers - 1);
		const FLinearColor C = FMath::Lerp(A * 0.9f, FMath::Lerp(A, FLinearColor::White, 0.25f) * 1.2f, K);
		L->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, LayerA[i] * Show));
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
	// --- LE STRISCE DI VELOCITA': polvere e puntini che scorrono intorno alla nave (si capisce quanto vai forte
	// anche nello spazio vuoto); nel SALTO oltre la luce diventano le stelle allungate in strisce azzurre ---
	if (bShip)
	{
		const AEyeTerraBase* HB = AEyeTerraBase::Get(this);
		const bool bWarpNow = HB && HB->IsWarping() && !AEyeWingShip::PilotedBy(P);
		const float Spd = ShipV.Size();
		const float Rate = bWarpNow ? 110.f : FMath::Clamp((Spd - 2500.f) / 15000.f, 0.f, 1.f) * 40.f;
		const FVector Dir = bWarpNow ? HB->GetShipForward() : ShipV.GetSafeNormal();
		StreakAcc = FMath::Min(StreakAcc + Rate * Dt, 12.f);
		AEyeTerraFX* FX = AEyeTerraFX::Get(this);
		while (FX && StreakAcc >= 1.f && !Dir.IsNearlyZero())
		{
			StreakAcc -= 1.f;
			const FVector Side = FVector::CrossProduct(Dir, FMath::VRand()).GetSafeNormal();
			const FVector From = Cam + Dir * FMath::FRandRange(3000.f, 14000.f) + Side * FMath::FRandRange(1500.f, 6000.f);
			const float Len = bWarpNow ? 12000.f : 500.f + Spd * 0.06f;
			const FLinearColor SC = bWarpNow ? FLinearColor(0.6f, 0.8f, 1.f) : (InOrbit(this) ? FLinearColor(0.8f, 0.85f, 1.f) : FMath::Lerp(FLinearColor(0.85f, 0.85f, 0.85f), Planet(PlanetAtWorld(Cam.X)).Atmo, 0.4f));
			FX->Tracer(From, From - Dir * Len, SC, bWarpNow ? 150000.f : Spd * 2.5f + 20000.f, bWarpNow ? 7.f : 2.5f);
		}
	}
	else { StreakAcc = 0.f; }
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
