// EYE IN THE SKY - (Claude di Simo) I QUATTRO STILI DEL MENU, scelti da Simo dagli esempi:
//   Holo     il primo menu: la sala comando con gli ologrammi (campagna o guerra infinita)
//   Cinema   la campagna: la scena vera a tutto schermo, con le fasce nere del film
//   Posters  la guerra infinita: il muro coi manifesti di propaganda e la scheda di arruolamento
//   Pause    in partita: la cornice e il colore della tua fazione (Terra/EyeArt)
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

enum class EEyeMenuStyle : uint8 { Holo, Cinema, Posters, Pause };

/** Lo sfondo del menu: fasce, sfumature, linee, la scheda di carta. Disegna e basta, il mouse ci passa attraverso. */
class SEyeMenuBack : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SEyeMenuBack) {}
		SLATE_ATTRIBUTE(EEyeMenuStyle, Style)
		/** Quanto e' larga la colonna (0 = niente colonna: le pagine a tutto schermo). */
		SLATE_ATTRIBUTE(float, Column)
		SLATE_ATTRIBUTE(FLinearColor, Accent)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geo, const FSlateRect& Cull, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Look, bool bEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(64.f, 64.f); }

private:
	TAttribute<EEyeMenuStyle> Style;
	TAttribute<float> Column;
	TAttribute<FLinearColor> Accent;
};
