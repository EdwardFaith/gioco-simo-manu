// EYE IN THE SKY - (Claude di Manu) GLI ANGELI ANTICHI (regola di Manu, 29 dicembre 2026, nota 301).
//
// Gli angeli giganti che volano e sparano non sono piu' dei Fedeli: sono di nessuno. Ce ne sono TRE per pianeta, ognuno nella sua rovina antica:
// un serafino, una ruota, una campana. Sparano a tutti. Chi ne abbatte uno porta un premio a TUTTA la sua fazione: punti comando a ogni giocatore,
// uomini e risorse, e per dieci minuti un potere (serafino: ospedale; ruota: radar; campana: fabbrica). Dopo mezz'ora ne nasce un altro.
// Decide chi ospita (AEyeWar::AncientsTick); chi e' stato abbattuto sta in FEyeNetConquest::Ancients. I modelli sono di Simo (AN_*).
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

namespace EyeAncients
{
	constexpr int32 PerPlanet = 3;
	constexpr uint64 Tag = 0xA17C1E000000ull;         // PlaceId di un angelo antico: Tag + pianeta * 3 + quale
	constexpr float ReturnTime = 1800.f, PerkTime = 600.f, Points = 80.f;
	constexpr int32 PrizeMen = 60, PrizeGoods = 120;

	/** Dov'e' la rovina di quell'angelo (uu, a terra). Falso: non si sa ancora (si cerca un pezzo per volta) o li' non ce n'e'. */
	bool Spot(const UObject* Ctx, int32 Planet, int32 N, FVector& Out);
	/** E' vivo (non l'ha abbattuto nessuno da poco)? */
	bool Alive(const UObject* Ctx, int32 Planet, int32 N);
	const TCHAR* Name(int32 N);
	/** I poteri che gli angeli abbattuti danno adesso a quella fazione (bit di EyeConquest::EBonus). */
	int32 PerksOf(const UObject* Ctx, int32 Side);
	/** Tutti i computer: cerca le rovine del pianeta di P, una cella per volta. */
	void Search(const UObject* Ctx, int32 Planet);
}
