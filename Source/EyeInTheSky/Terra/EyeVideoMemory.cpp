// (Claude delle costruzioni) LE SCHEDE VIDEO DA 6 GB
//
// Misurato col gioco vero su una scheda da 6 GB: la memoria video si riempiva (5,8 GB), e per piu' di un minuto dopo l'avvio
// il gioco stava fermo ad aspettare che la scheda spostasse roba avanti e indietro (3 fotogrammi al secondo, col processore
// e la scheda quasi a riposo). Sulle schede piccole le due riserve piu' grosse si dimezzano: le pagine delle ombre e la
// geometria per i raggi della luce. Sulle altre non cambia niente. -EyeVideoPieno la spegne, per confrontare.

#include "CoreMinimal.h"
#include "DynamicRHI.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "RHI.h"
#include "RHIStats.h"

namespace
{
	constexpr int64 SmallCard = 7000ll * 1024 * 1024;

	void FitVideoMemory()
	{
		if (!GDynamicRHI || GUsingNullRHI || FParse::Param(FCommandLine::Get(), TEXT("EyeVideoPieno"))) { return; }
		FTextureMemoryStats Mem;
		RHIGetTextureMemoryStats(Mem);
		if (Mem.DedicatedVideoMemory <= 0 || Mem.DedicatedVideoMemory > SmallCard) { return; }
		for (const TPair<const TCHAR*, int32>& Q : { TPair<const TCHAR*, int32>(TEXT("r.Shadow.Virtual.MaxPhysicalPages"), 2048), TPair<const TCHAR*, int32>(TEXT("r.RayTracing.ResidentGeometryMemoryPoolSizeInMB"), 350) })
		{
			if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Q.Key)) { V->Set(Q.Value, ECVF_SetByCode); }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeVideo: scheda da %lld MB, ombre e raggi con meta' memoria"), Mem.DedicatedVideoMemory / (1024 * 1024));
	}

	struct FFitVideoMemory { FFitVideoMemory() { FCoreDelegates::OnPostEngineInit.AddStatic(&FitVideoMemory); } } GFitVideoMemory;
}
