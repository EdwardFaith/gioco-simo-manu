// EYE IN THE SKY - (Claude di Simo) UN OBIETTIVO SOLO ALLA VOLTA. In alto a sinistra c'e' una scheda sola, la piu' importante adesso:
//   1. l'assedio dove sei (EyeSiegeGuide)   2. l'addestramento   3. fra il consiglio del ragno e la missione: quello appena cambiato (12 s),
//   poi il consiglio se il posto e' vicino, senno' la missione. Le altre schede e i pannelli fissi tornano tenendo ALT GR.
#pragma once

#include "CoreMinimal.h"

class APlayerController;

namespace EyeHudFocus
{
	enum ECard : uint8 { None, Siege, Training, Spider, Mission };

	/** ALT GR tenuto: si vede tutto. */
	bool ShowAll(const APlayerController* PC);
	/** La guida dell'assedio e' sullo schermo (lo dice lei a ogni disegno). */
	void NoteSiege();
	bool SiegeOn();
	/** La scheda da mostrare. bNear: il posto del consiglio e' vicino. */
	ECard Pick(const FString& Advice, bool bNear, bool bMission, bool bTraining, bool bMissionLive, const FString& MissionLine);
	/** Vero per qualche secondo da quando Key cambia (si entra in un posto nuovo). Slot: chi lo chiede. */
	bool Fresh(int32 Slot, int32 Key, float Seconds = 9.f);

	// (Claude di Simo) UNA SCRITTA SOLA AL CENTRO, scelto da Simo: prima il cartello del premio (i messaggi aspettano, il loro tempo si ferma),
	// poi il messaggio; le righe che ci sono sempre (la strada, l'evento) si leggono quando cambiano e lasciano il posto alle altre due.
	void NoteCard();
	bool CardOn();
	void NoteMessage();
	/** C'e' gia' una scritta importante al centro. */
	bool CenterBusy();
}
