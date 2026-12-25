// EYE IN THE SKY - (Claude di Manu) I MODELLI REALISTICI SONO FATTI DI CUBI (sotto).
//
// Soldati, veicoli, caccia e pezzi degli incrociatori hanno un guscio liscio con le texture vere (M_CorpoVero). Dove arriva un
// colpo il guscio si apre: i cubetti toccati spariscono e si vede l'interno, a cubetti anche lui (M_CorpoRotto, che scava nel
// disegno del pezzo cubetto per cubetto). Un pezzo ricorda fino a sei buchi: quelli vicini si uniscono e crescono, e quando
// ne resta troppo poco il pezzo si sbriciola. Un pezzo sano non costa niente: il materiale coi buchi arriva col primo colpo.
#pragma once

#include "CoreMinimal.h"

class AActor;
class UStaticMeshComponent;

namespace EyeCarve
{
	/** Scava nel pezzo attorno al punto (mondo, cm). bEat: se ne resta poco si sbriciola (corpi morti, relitti). Vero se l'ha preso. */
	EYEINTHESKY_API bool Hit(UStaticMeshComponent* C, const FVector& At, float Radius, bool bEat = false);
	/** Tutti i pezzi dell'attore attorno al punto. Ritorna quanti ne ha presi. */
	EYEINTHESKY_API int32 HitActor(AActor* Actor, const FVector& At, float Radius, bool bEat = false);
	/** I pezzi sotto questo (un osso, una torretta). */
	EYEINTHESKY_API int32 HitUnder(USceneComponent* Root, const FVector& At, float Radius, bool bEat = false);
	/** Di nuovo intero (riparato). */
	EYEINTHESKY_API void Heal(UStaticMeshComponent* C);
	/** I buchi che ha addosso: xyz nel mondo, w raggio (cm); quelli dello stesso colpo su piu' pezzi contano uno. */
	EYEINTHESKY_API void Collect(const AActor* Actor, TArray<FVector4>& Out);
	/** Quanto e' stato mangiato, 0..1. */
	EYEINTHESKY_API float Eaten(const UStaticMeshComponent* C);
}
