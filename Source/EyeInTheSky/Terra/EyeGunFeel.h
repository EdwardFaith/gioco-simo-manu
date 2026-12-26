// EYE IN THE SKY - (Claude di Simo) IL CARATTERE DELLE ARMI (GAME-LOOP.md, punto 11): ogni arma si riconosce a occhi chiusi.
//
// Suono, scia e spinta c'erano gia' (EyeArsenal::ShotSound, EyeShotFx, EyeImpact). Qui sta quello che era uguale per tutte:
//  - il RINCULO: dove sale la mira colpo dopo colpo (sempre allo stesso modo: si impara), e quanto torna da sola;
//  - la RICARICA: come si muovono le mani e che suono fa;
//  - il MIRINO: una forma per famiglia;
//  - cosa resta addosso a chi SOPRAVVIVE (AEyeTerraEnemy::Afflict): fuoco, scossa che salta, acido che scioglie la corazza, spine che inchiodano.
// Tutto dal nome e dal tipo di colpo (EyeShotFx::KindFor): un'arma nuova dell'arsenale prende da sola la famiglia giusta.
// Prova: -nomenu -EyeArmiTest
#pragma once

#include "CoreMinimal.h"

namespace EyeGunFeel
{
	enum EReload : uint8 { RMag = 0, RBreak, RBelt, RCell, RGland, RFloat, RTube, RString, RNum };
	enum ESight : uint8 { SCross = 0, SDot, SWide, SDouble, SCorner, SRing, SPrecise, SChevron, SClaw, SHalo, SNum };
	enum EPath : uint8 { PUp = 0, PRight, PLeft, PSnake, PTremble, PNone };

	struct FFeel
	{
		const TCHAR* Name;
		float Up;        // quanto sale la mira
		float Side;      // quanto va di lato
		uint8 Path;      // la strada che fa
		float Back;      // quanto l'arma viene verso il viso (cm)
		float Twist;     // quanto si gira nelle mani
		float Stiff;     // quanto in fretta torna a posto l'arma (molla)
		float Return;    // quanto in fretta torna la mira
		float Shake;     // scossa della vista
		uint8 Sight;
	};
	EYEINTHESKY_API const FFeel& Get(int32 Arsenal, int32 Slot);
	EYEINTHESKY_API uint8 ReloadFor(int32 Arsenal, int32 Slot);
	/** Il colpo numero Shot della raffica: X di lato, Y in su (circa 1). */
	EYEINTHESKY_API FVector2D Path(uint8 Path, int32 Shot);
	/** Le mani mentre ricarica (Phase 0..1). */
	EYEINTHESKY_API void ReloadPose(uint8 Style, float Phase, FVector& Off, FRotator& Rot);
	EYEINTHESKY_API const TCHAR* ReloadSound(uint8 Style);
	EYEINTHESKY_API const TCHAR* ReadySound(uint8 Style);
}
