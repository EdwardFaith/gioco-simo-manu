// EYE IN THE SKY - (Claude di Manu) LE MISURE DELL'INCROCIATORE DA VISITARE (Space/EyeCruiserDeck.cpp), in celle da 50 cm.
// Le usano anche lo scafo (Terra/EyeSkyWar: la terrazza spianata sul dorso), l'HUD e le prove.
#pragma once

#include "CoreMinimal.h"

struct FEyeDeckPlan
{
	static constexpr int32 Len = 160;      // da poppa a prua: 80 m
	static constexpr int32 Wid = 52;       // 26 m
	static constexpr int32 Base = 1;       // la prima cella d'aria del piano piu' basso
	static constexpr int32 Storey = 10;    // da un pavimento all'altro: 5 m (4,5 d'aria)
	static constexpr int32 Roof = 3;       // il livello della pista (0 macchine, 1 alloggi, 2 ponte)
	static constexpr int32 ApronX = 16;    // la terrazza: 8 m a poppa e a prua, 6 sui fianchi
	static constexpr int32 ApronY = 12;
	static constexpr int32 Kerb = 2;       // lo scalino fra la terrazza e il dorso dello scafo
	/** La prima cella d'aria di un piano (i piedi). */
	static constexpr int32 Floor(int32 Level) { return Base + Storey * Level; }

	/** Le piazzole sulla pista: quattro per le navette, una per la nave-casa. */
	struct FPad { int32 X, Y; bool bHome; };
	static constexpr int32 NumPads = 5;
	static FPad Pad(int32 I)
	{
		static const FPad P[NumPads] = { { 80, 26, true }, { 36, 22, false }, { 124, 30, false }, { 16, 40, false }, { 144, 12, false } };
		return P[FMath::Clamp(I, 0, NumPads - 1)];
	}
};
