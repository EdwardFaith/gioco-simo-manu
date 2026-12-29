// EYE IN THE SKY - (Claude di Manu) l'aria della citta' di sotto (campagna): luce, nebbia ed esposizione della caverna.
// Il regista (EyeTerraDirector) la chiama per ultima: fuori dalla caverna non tocca niente, quindi la guerra online non cambia.
#pragma once

#include "CoreMinimal.h"

class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
struct FPostProcessSettings;

namespace EyeDeepAir
{
	/** Quanto sei dentro: 0 fuori, 1 nella caverna. */
	float K();
	void Apply(const UObject* Ctx, const FVector& Eye, UExponentialHeightFogComponent* Fog, FPostProcessSettings& PS, UMaterialInstanceDynamic* Horizon, float Dt);
	/** Un numero che si puo' cambiare a gioco aperto con -EyeVivo (Terra/EyeVivo.cpp). Nel gioco vero vale sempre Def. */
	float Tune(const TCHAR* Name, float Def);
	void SetTune(const FString& Name, float V);
}
