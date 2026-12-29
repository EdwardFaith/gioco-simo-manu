#pragma once

#include "CoreMinimal.h"

class UObject;

/**
 * EYE IN THE SKY - (Claude di Manu) LO SCOPPIO VICINO.
 * Ogni esplosione alza una colonna di terra del colore del posto, e le zolle ricadono. Se scoppia vicino a chi gioca la testa va indietro,
 * le orecchie fischiano e i suoni si chiudono per un attimo, la vista si sdoppia. Al coperto cade polvere dal soffitto.
 * E' tutto di questo computer: AEyeTerraFX::Fireball gira gia' su ognuno, qui non passa niente in rete.
 * Lo legge: la camera (AEyeSurvivor), la pellicola (AEyeTerraDirector), l'orecchio (UEyeSfx). -EyeNienteScoppio lo spegne.
 */
namespace EyeBlast
{
	void Boom(const UObject* Ctx, const FVector& Pos, float Radius);
	/** Una volta a fotogramma (AEyeTerraFX::Tick). */
	void Tick(const UObject* Ctx, float Dt);
	/** 0..1: quanto si e' ancora storditi. */
	float Shock();
	/** Un colpo che vola da From a To: se ti sfiora lo senti fischiare dalla parte giusta e la testa scatta via. bBig: una cannonata. */
	EYEINTHESKY_API void Whizz(const UObject* Ctx, const FVector& From, const FVector& To, float Speed, bool bBig);
	/** Quanto sei sotto tiro (0..1): i bordi si scuriscono, poi passa. */
	EYEINTHESKY_API float Press();
	/** Lo strattone della testa, in gradi. */
	FRotator Head();
}
