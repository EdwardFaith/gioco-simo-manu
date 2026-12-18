#include "Terra/EyeFlightControls.h"
#include "Terra/EyeSurvivor.h"
#include "Misc/ConfigCacheIni.h"

namespace EyeFlight
{
	static FSettings GSettings;
	static bool bLoaded = false;

	static int32 ReadInt(const TCHAR* Key, int32 Default)
	{
		int32 V = Default;
		if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), Key, V, GGameUserSettingsIni); }
		return V;
	}

	void Reload()
	{
		GSettings.Sens = FMath::Clamp(ReadInt(TEXT("FlySens"), 100), 20, 300) / 100.f;
		GSettings.bInvertY = ReadInt(TEXT("FlyInvert"), 0) != 0;
		GSettings.bStrafeAD = ReadInt(TEXT("FlyStrafe"), 0) != 0;
		GSettings.bHover = ReadInt(TEXT("FlyHover"), 1) != 0;
		bLoaded = true;
	}

	const FSettings& Get()
	{
		if (!bLoaded) { Reload(); }
		return GSettings;
	}

	void SteerWithMouse(AEyeSurvivor* Pilot, bool bFreeLook, float& HelmYaw, float& HelmPitch, float MaxPitch, bool& bFreeWas)
	{
		if (!Pilot) { return; }
		if (bFreeLook)
		{
			// sguardo libero: la prua resta dov'e', il mouse muove solo gli occhi
			bFreeWas = true;
			return;
		}
		if (bFreeWas)
		{
			// lasciato ALT: la vista torna sulla prua
			bFreeWas = false;
			Pilot->SetView(HelmYaw, HelmPitch);
			return;
		}
		// quanto si e' mosso il mouse dall'ultima volta (la vista era stata messa sulla prua)
		const FRotator View = Pilot->GetView();
		const FSettings& S = Get();
		const float DY = FMath::FindDeltaAngleDegrees(HelmYaw, View.Yaw);
		const float DP = FMath::FindDeltaAngleDegrees(HelmPitch, View.Pitch);
		HelmYaw = FRotator::NormalizeAxis(HelmYaw + DY * S.Sens);
		HelmPitch = FMath::Clamp(HelmPitch + DP * S.Sens * (S.bInvertY ? -1.f : 1.f), -MaxPitch, MaxPitch);
		Pilot->SetView(HelmYaw, HelmPitch);
	}
}
