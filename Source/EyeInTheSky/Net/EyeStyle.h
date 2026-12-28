// EYE IN THE SKY - (Claude di Simo) L'ASPETTO UNICO DEL PERSONAGGIO: testa, spalle, schiena, tre colori, disegno, finitura, corporatura.
// Sta tutto in un numero (Pack): lo salvano le impostazioni ("Style") e viaggia nella posa, cosi' lo vedono tutti. E' solo estetica:
// vita, velocita' e sagoma dei colpi non cambiano. 0 = di serie. I pezzi: /Game/Modelli/SM_PZ_* (Tools/pezzi_blender.py);
// i colori li mette M_CorpoMio (Tools/materiale_vero.py, dati per pezzo 5..8).
#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

struct FEyeStyle
{
	enum EPart : uint8 { Head, Pauldron, Back, Pattern, Finish, Build, ColorA, ColorB, Glow, Deco, Num };
	uint8 V[Num] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

	uint32 Pack() const;
	static FEyeStyle Unpack(uint32 P);
	/** Una volta sola: porta l'aspetto salvato con le scelte vecchie nell'ordine nuovo. */
	static void Upgrade();
	/** Una scelta a caso per ogni parte (la decorazione del grado resta 0: si guadagna nella Conquista, EyeFrontline::Rank). */
	static FEyeStyle Random();
	/** Quante scelte ha una parte (la 0 e' "di serie"). */
	static int32 Count(int32 Part);
	/** Il titolo della parte e il nome della scelta (testa, spalle e schiena cambiano con la fazione). */
	static const TCHAR* Title(int32 Part);
	static const TCHAR* Name(int32 Part, int32 Choice, int32 Faction);
	/** Il colore di una casella (ColorA, ColorB, Glow). */
	static FLinearColor Swatch(int32 Choice);

	/** Le proporzioni del corpo. */
	FVector Scale() const;
	bool HasPaint() const { return V[ColorA] || V[ColorB] || V[Glow] || V[Pattern] || V[Finish]; }
	/** Mette i colori su un pezzo del corpo (solo se ha il materiale dei corpi). */
	void Paint(UStaticMeshComponent* C) const;
	/** Solo i dati dei colori (il corpo unico, Net/EyeSkinBody, ha i materiali suoi). */
	void PaintData(class UPrimitiveComponent* C) const;
};
