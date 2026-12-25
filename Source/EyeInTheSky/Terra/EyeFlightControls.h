// EYE IN THE SKY - LA GUIDA DELLE NAVI, COME IN PLANETSIDE 2.
//
// Il MOUSE e' la prua: dove lo muovi la nave gira (e i cannoni di prua sparano li'). La camera resta sulla prua.
// ALT tenuto: sguardo libero (ti guardi intorno senza girare la nave); lasciato, la vista torna sulla prua.
// W/S spinta avanti/indietro, A/D rollio (virata inclinata) o spostamento di lato (impostazione), SPAZIO/CTRL su
// e giu', SHIFT postbruciatore. Senza tasti la nave resta SOSPESA in aria (come un caccia di PlanetSide 2), a meno
// che nelle impostazioni si scelga "mantieni la velocita'".
//
// Le impostazioni si cambiano nella pagina COMANDI del menu (Net/EyeMenu.cpp) e restano salvate.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeFlight
{
	struct FSettings
	{
		float Sens = 1.f;          // sensibilita' del mouse in volo (0.2 .. 3)
		bool bInvertY = false;     // mouse su = prua giu' (da aviatore)
		bool bStrafeAD = false;    // A/D: false = rollio e virata, true = spostamento di lato
		bool bHover = true;        // senza W la nave si ferma sospesa (false: mantiene la velocita')
	};

	/** Le impostazioni (lette dal file di configurazione, aggiornate subito quando il menu le cambia). */
	EYEINTHESKY_API const FSettings& Get();
	EYEINTHESKY_API void Reload();

	/** Il timone col mouse. HelmYaw/HelmPitch sono la direzione voluta della prua; la vista del pilota viene
	 *  tenuta li' (tranne con lo sguardo libero). bFreeWas: stato interno, uno per nave. */
	EYEINTHESKY_API void SteerWithMouse(AEyeSurvivor* Pilot, bool bFreeLook, float& HelmYaw, float& HelmPitch, float MaxPitch, bool& bFreeWas);
	/** (Claude di Simo) SGUARDO LIBERO alla guida: ALT tenuto, oppure K (acceso/spento). Vale per tutte le navi. */
	EYEINTHESKY_API bool FreeLook(const class APlayerController* PC);
	EYEINTHESKY_API bool IsFreeLookToggled();
	EYEINTHESKY_API void ResetFreeLook();
	/** (Claude di Manu) Girare con PESO: Err = quanti gradi mancano, Spin = la velocita' di rotazione (la ricorda la nave). Parte piano,
	 *  prende velocita' (Accel, fino a Max) e rallenta in tempo per fermarsi giusta. Ritorna di quanti gradi girare adesso. */
	EYEINTHESKY_API float Turn(float Err, float& Spin, float Max, float Accel, float Resp, float Dt);
}

namespace EyeFlight
{
	/** LE NAVI NON ENTRANO NEI PIANETI: controlla tutto il tratto che la nave fara' in questo fotogramma (anche a 3 km/s,
	 *  anche dove il mondo a blocchi non e' ancora caricato: usa il rilievo del generatore, o la sfera nello spazio libero,
	 *  e i blocchi gia' caricati per palazzi e rocce). Se il tratto tocca, la velocita' viene tagliata per fermarsi
	 *  fuori (a Clearance dal suolo) e scivolare lungo il terreno. Ritorna la velocita' dell'urto (0 = nessun urto). */
	EYEINTHESKY_API float SweepGround(const UObject* Ctx, const FVector& From, FVector& InOutVel, float Dt, float Clearance, bool bBlocks);
}
