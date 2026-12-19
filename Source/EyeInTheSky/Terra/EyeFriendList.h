// EYE IN THE SKY - (Claude di Simo) LA LISTA AMICI: i giocatori in partita (e "l'amico" di amico.txt).
// F10 apre la lista; frecce su/giu' scelgono, INVIO accende o spegne il SEGNO SEMPRE VISIBILE di quell'amico
// (anche se e' di un'altra fazione). I segni si ricordano fra una partita e l'altra (Saved/amici-segnati.txt).
#pragma once

#include "CoreMinimal.h"

namespace EyeFriendList
{
	EYEINTHESKY_API bool IsMarked(const FString& Name);
	EYEINTHESKY_API void Toggle(const FString& Name);
	EYEINTHESKY_API bool IsOpen();
	EYEINTHESKY_API void SetOpen(bool bOpen);
	EYEINTHESKY_API int32& Selected();
}
