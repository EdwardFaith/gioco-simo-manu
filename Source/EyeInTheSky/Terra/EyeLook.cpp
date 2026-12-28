#include "Terra/EyeLook.h"

#include "Components/DirectionalLightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

static int32 GEyeLook = -1;

int32 EyeLook::Get()
{
	if (GEyeLook < 0)
	{
		GEyeLook = 1;
		if (!FParse::Value(FCommandLine::Get(), TEXT("EyeStile="), GEyeLook) && GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Stile"), GEyeLook, GGameUserSettingsIni); }
		GEyeLook = FMath::Clamp(GEyeLook, 0, Num - 1);
	}
	return GEyeLook;
}

void EyeLook::Set(int32 I, bool bSave)
{
	GEyeLook = ((I % Num) + Num) % Num;
	if (bSave && GConfig) { GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Stile"), GEyeLook, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
}

const TCHAR* EyeLook::Name(int32 I)
{
	static const TCHAR* N[Num] = { TEXT("CUBETTI RUVIDI"), TEXT("LEVIGATO"), TEXT("PIATTO A QUADRETTI") };
	return N[FMath::Clamp(I, 0, Num - 1)];
}

bool EyeLook::Bevels()
{
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaSmussi"));   // per confrontare
	return GEyeLook == 1 && !bOff;
}

float EyeLook::Shafts() { return Get() == 1 ? 0.065f : 0.05f; }

void EyeLook::Apply(UObject* Ctx, UMaterialParameterCollection* MPC, UDirectionalLightComponent* Sun, bool bSpace)
{
	const int32 L = Get();
	if (MPC) { UKismetMaterialLibrary::SetScalarParameterValue(Ctx, MPC, TEXT("Liscio"), (float)L); }
	if (!Sun) { return; }
	const bool bSoft = L == 1;
	// la luce si tocca solo quando cambia (rifarla costa)
	const float Angle = bSoft ? 1.5f : 0.78f;
	const bool bOcc = bSoft && !bSpace;
	// Keep the shadow under boots and armour local, independent of camera distance.
    const float Contact = bOcc ? 12.f : 0.03f;
    if (Sun->ContactShadowLength != Contact || bool(Sun->ContactShadowLengthInWS) != bOcc || Sun->LightSourceAngle != Angle || (Sun->bEnableLightShaftOcclusion != 0) != bOcc)
	{
		Sun->ContactShadowLengthInWS = bOcc;
        Sun->ContactShadowLength = Contact;
        Sun->ContactShadowCastingIntensity = bOcc ? 0.78f : 1.f;
        Sun->LightSourceAngle = Angle;            // ombre piu' morbide lontano da chi le fa
		Sun->bEnableLightShaftOcclusion = bOcc;   // e l'ombra dei palazzi dentro la foschia
		Sun->OcclusionMaskDarkness = 0.6f;
		Sun->MarkRenderStateDirty();
		// la nitidezza forzata faceva formicolare ogni spigolo
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Tonemapper.Sharpen"))) { V->Set(bSoft ? 0.2f : 0.6f, ECVF_SetByCode); }
	}
}
