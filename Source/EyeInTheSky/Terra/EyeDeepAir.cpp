// EYE IN THE SKY - (Claude di Manu) l'aria della citta' di sotto: vedi EyeDeepAir.h.
#include "Terra/EyeDeepAir.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

namespace EyeDeepAir
{
	namespace
	{
		float In = 0.f;
		// quello che il regista non riscrive a ogni fotogramma: si ricorda com'era fuori
		float Ext0 = 1.f, Dir0 = 0.6f, Sec0 = 0.f, Fall0 = 1.4f;
		FLinearColor Sun0 = FLinearColor::Black;
		TMap<FString, float> Tuned;
	}

	float K() { return In; }
	float Tune(const TCHAR* Name, float Def) { if (!Tuned.Num()) { return Def; } const float* V = Tuned.Find(Name); return V ? *V : Def; }
	void SetTune(const FString& Name, float V) { Tuned.Add(Name, V); }

	void Apply(const UObject* Ctx, const FVector& Eye, UExponentialHeightFogComponent* Fog, FPostProcessSettings& PS, UMaterialInstanceDynamic* Horizon, float Dt)
	{
		EyeDeep::FSite S;
		float Want = 0.f;
		if (EyeDeep::Get(S))
		{
			const FIntVector V = AEyeVoxelWorld::ToVoxel(Eye);
			// salendo nel Pozzo l'aria di sotto lascia il posto a quella di fuori
			if (EyeDeep::Inside(V)) { Want = 1.f - FMath::SmoothStep((float)EyeDeep::Top - 46.f, (float)EyeDeep::Top - 4.f, (float)(Eye.Z / EyeTerra::VoxelSize)); }
		}
		const float Was = In;
		In = FMath::Abs(Want - In) > 0.6f ? Want : FMath::FInterpTo(In, Want, Dt, 3.f);
		if (!Fog || (In < 0.002f && Want <= 0.f)) { In = 0.f; if (Was <= 0.f || !Fog) { return; } }   // l'ultimo giro rimette tutto com'era
		if (Was <= 0.f) { Ext0 = Fog->VolumetricFogExtinctionScale; Dir0 = Fog->VolumetricFogScatteringDistribution; Sec0 = Fog->SecondFogData.FogDensity; Fall0 = Fog->SecondFogData.FogHeightFalloff; Sun0 = Fog->DirectionalInscatteringLuminance; }
		const bool bLit = EyeDeep::Power();
		static float Lit = 0.f;
		Lit = FMath::FInterpConstantTo(Lit, bLit ? 1.f : 0.f, Dt, 0.12f);
		if (Horizon) { Horizon->SetScalarParameterValue(TEXT("Amount"), FMath::Max(0.f, 1.f - In * 3.f)); }   // la' in fondo c'e' roccia, non la foschia del mondo
		// ---- la nebbia: poggia sul fondo e lascia vedere da una parete all'altra
		const FLinearColor Air = FMath::Lerp(FLinearColor(0.010f, 0.016f, 0.024f), FLinearColor(0.030f, 0.036f, 0.042f), Lit) * Tune(TEXT("aria"), 1.4f);
		const float Z = EyeDeep::Floor * EyeTerra::VoxelSize;
		if (In > 0.5f && FMath::Abs(Fog->GetComponentLocation().Z - Z) > 1.f) { Fog->SetWorldLocation(FVector(0.f, 0.f, Z)); }
		Fog->SetFogDensity(FMath::Lerp(Fog->FogDensity, Tune(TEXT("nebbia"), 0.05f), In));
		Fog->SetFogHeightFalloff(FMath::Lerp(Fog->FogHeightFalloff, Tune(TEXT("cala"), 0.08f), In));
		Fog->SetSecondFogDensity(FMath::Lerp(Sec0, Tune(TEXT("bassa"), 0.02f), In));
		Fog->SetSecondFogHeightFalloff(FMath::Lerp(Fall0, Tune(TEXT("bassacala"), 1.6f), In));
		if (In > 0.5f) { Fog->SetSecondFogHeightOffset(80.f); }
		Fog->SetFogInscatteringColor(FMath::Lerp(Fog->FogInscatteringLuminance, Air, In));
		Fog->SetDirectionalInscatteringColor(FMath::Lerp(Sun0, FLinearColor::Black, In));
		Fog->SetStartDistance(FMath::Lerp(Fog->StartDistance, 200.f, In));
		Fog->SetVolumetricFogEmissive(FMath::Lerp(Fog->VolumetricFogEmissive, Air * Tune(TEXT("volemi"), 0.02f), In));
		Fog->SetVolumetricFogExtinctionScale(FMath::Lerp(Ext0, Tune(TEXT("volest"), 2.2f), In));
		Fog->SetVolumetricFogScatteringDistribution(FMath::Lerp(Dir0, Tune(TEXT("voldir"), 0.35f), In));
		Fog->SetVolumetricFogDistance(FMath::Lerp(13000.f, Tune(TEXT("voldist"), 24000.f), In));
		// ---- da millenni ci piove dentro: l'asfalto e' bagnato, e i neon ci si specchiano
		static TWeakObjectPtr<UMaterialParameterCollection> Mpc;
		if (!Mpc.IsValid()) { Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/MPC_Planet.MPC_Planet")); }
		if (UMaterialParameterCollectionInstance* MPI = Mpc.IsValid() ? Ctx->GetWorld()->GetParameterCollectionInstance(Mpc.Get()) : nullptr)
		{
			float Wet0 = 0.f, Rain0 = 0.f;
			MPI->GetScalarParameterValue(TEXT("Wet"), Wet0); MPI->GetScalarParameterValue(TEXT("Rain"), Rain0);
			MPI->SetScalarParameterValue(TEXT("Wet"), FMath::Lerp(Wet0, Tune(TEXT("bagnato"), 0.75f), In));
			MPI->SetScalarParameterValue(TEXT("Rain"), FMath::Lerp(Rain0, Tune(TEXT("piove"), 0.f), In));
		}
		// ---- l'occhio
		PS.AutoExposureBias = FMath::Lerp(PS.AutoExposureBias, Tune(TEXT("esp"), 0.3f), In);
		PS.LumenSkylightLeaking = FMath::Lerp(PS.LumenSkylightLeaking, Tune(TEXT("cielo"), 0.04f), In);
		PS.LocalExposureShadowContrastScale = FMath::Lerp(PS.LocalExposureShadowContrastScale, Tune(TEXT("ombre"), 0.66f), In);
		PS.LocalExposureHighlightContrastScale = FMath::Lerp(PS.LocalExposureHighlightContrastScale, Tune(TEXT("chiari"), 0.72f), In);
		PS.BloomIntensity = FMath::Lerp(PS.BloomIntensity, Tune(TEXT("alone"), 0.62f), In);
		PS.BloomThreshold = FMath::Lerp(PS.BloomThreshold, Tune(TEXT("alonesoglia"), 1.1f), In);
		const float Sat = Tune(TEXT("sat"), 1.04f);
		PS.ColorSaturation = FMath::Lerp(PS.ColorSaturation, FVector4(Sat, Sat, Sat, 1.f), In * 0.8);
		PS.ColorContrast = FMath::Lerp(PS.ColorContrast, FVector4(1.06f, 1.06f, 1.06f, 1.f), In);
	}
}
