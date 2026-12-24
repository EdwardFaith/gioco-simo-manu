// EYE IN THE SKY - (Claude di Manu) LO STILE: come sono disegnati i cubetti di tutto il gioco.
//   0 RUVIDO    ogni cubetto scolpito, storto e di un tono suo, coi solchi neri (com'era fino alla nota 172)
//   1 LEVIGATO  facce pulite, spigoli tondi, solchi leggeri, riflessi, ombre e raggi piu' morbidi
//   2 PIATTO    solo il disegno a quadretti, senza rilievo (alla Minecraft)
// I materiali lo leggono da MPC_Planet "Liscio" (Tools/build_cubetti_mondo.py, Tools/materiale_corpo.py). Si cambia dal menu o con F9.
#pragma once

#include "CoreMinimal.h"

class UDirectionalLightComponent;
class UMaterialParameterCollection;

namespace EyeLook
{
	constexpr int32 Num = 3;
	EYEINTHESKY_API int32 Get();
	EYEINTHESKY_API void Set(int32 I, bool bSave = false);
	EYEINTHESKY_API const TCHAR* Name(int32 I);
	/** Quanto si vedono i raggi dell'Occhio fra i palazzi (li mette il Director insieme al tempo che fa). */
	EYEINTHESKY_API float Shafts();
	/** I blocchi vicini hanno gli spigoli tagliati e tondi davvero (solo nello stile LEVIGATO; Terra/EyeVoxelWorld.cpp). */
	EYEINTHESKY_API bool Bevels();
	/** A ogni fotogramma: costa solo quando qualcosa cambia. */
	EYEINTHESKY_API void Apply(UObject* Ctx, UMaterialParameterCollection* MPC, UDirectionalLightComponent* Sun, bool bSpace);
}
