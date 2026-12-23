#pragma once
// EYE IN THE SKY - (Claude di Simo) LA MODALITA' FOTO: Z a piedi o alla guida, o dal menu di pausa.
// Da soli il mondo si ferma; in rete no (gli altri giocano). La finestra trasparente prende TUTTI i tasti: niente passi, niente colpi.

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyePhoto
{
	/** Apre la modalita' foto per il giocatore di questo computer (vero = aperta). */
	EYEINTHESKY_API bool Open(AEyeSurvivor* Me);
	EYEINTHESKY_API void Close();
	EYEINTHESKY_API bool IsOpen();
	/** Dove finiscono le foto. */
	EYEINTHESKY_API FString Folder();
	/** Le prove -EyeFotoTest e -EyeFotoDuoTest. */
	void TickTest(AEyeSurvivor* Me, float Dt);
}
