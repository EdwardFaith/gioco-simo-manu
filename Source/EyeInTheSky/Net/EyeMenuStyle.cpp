// EYE IN THE SKY - (Claude di Simo) lo sfondo del menu: vedi EyeMenuStyle.h
#include "Net/EyeMenuStyle.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "HAL/PlatformTime.h"

void SEyeMenuBack::Construct(const FArguments& InArgs)
{
	Style = InArgs._Style;
	Column = InArgs._Column;
	Accent = InArgs._Accent;
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SEyeMenuBack::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const FVector2D Sz = Geo.GetLocalSize();
	const float W = Sz.X, H = Sz.Y, Col = Column.Get(0.f), T = float(FMath::Fmod(FPlatformTime::Seconds(), 1000.0));
	const FLinearColor A = Accent.Get(FLinearColor::White);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	auto Rect = [&](float X, float Y, float RW, float RH, const FLinearColor& C)
	{
		if (RW > 0.f && RH > 0.f) { FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(FVector2f(RW, RH), FSlateLayoutTransform(FVector2f(X, Y))), White, ESlateDrawEffect::None, C); }
	};
	auto Fade = [&](float X, float Y, float RW, float RH, const FLinearColor& From, const FLinearColor& To, bool bSide)   // da sinistra a destra, o dall'alto in basso
	{
		TArray<FSlateGradientStop> G;
		G.Add(FSlateGradientStop(FVector2f(0.f, 0.f), From));
		G.Add(FSlateGradientStop(FVector2f(RW, RH), To));
		FSlateDrawElement::MakeGradient(Out, Layer, Geo.ToPaintGeometry(FVector2f(RW, RH), FSlateLayoutTransform(FVector2f(X, Y))), G, bSide ? Orient_Vertical : Orient_Horizontal, ESlateDrawEffect::None);
	};
	auto Line = [&](const TArray<FVector2f>& P, const FLinearColor& C, float Th) { FSlateDrawElement::MakeLines(Out, Layer + 1, Geo.ToPaintGeometry(), P, ESlateDrawEffect::None, C, true, Th); };
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);

	switch (Style.Get(EEyeMenuStyle::Pause))
	{
	case EEyeMenuStyle::Holo:
	{
		Fade(0.f, 0.f, W, H * 0.2f, FLinearColor(0.f, 0.004f, 0.01f, 0.75f), Clear, false);
		Fade(0.f, H * 0.68f, W, H * 0.32f, Clear, FLinearColor(0.f, 0.004f, 0.01f, 0.88f), false);
		if (Col > 0.f) { Rect(0.f, 0.f, Col, H, FLinearColor(0.002f, 0.009f, 0.016f, 0.84f)); Rect(Col, 0.f, 2.f, H, A * FLinearColor(1, 1, 1, 0.6f)); }
		// gli angoli del proiettore e la riga che scorre
		const float M = 26.f, L = 46.f;
		for (const float X : { 0.f, 1.f }) { for (const float Y : { 0.f, 1.f })
		{
			const float Px = X > 0.f ? W - M : M, Py = Y > 0.f ? H - M : M, Dx = X > 0.f ? -L : L, Dy = Y > 0.f ? -L : L;
			Line({ FVector2f(Px + Dx, Py), FVector2f(Px, Py), FVector2f(Px, Py + Dy) }, A * FLinearColor(1, 1, 1, 0.7f), 2.f);
		} }
		Rect(0.f, FMath::Fmod(T * 60.f, H), W, 1.5f, A * FLinearColor(1, 1, 1, 0.07f));
		break;
	}
	case EEyeMenuStyle::Cinema:
	{
		const float B = Col > 0.f ? 0.f : FMath::RoundToFloat(H * 0.105f);   // le fasce solo sulle pagine corte
		if (Col > 0.f) { Rect(0.f, 0.f, Col * 0.86f, H, FLinearColor(0.f, 0.f, 0.f, 0.82f)); Fade(Col * 0.86f, 0.f, Col * 0.5f, H, FLinearColor(0.f, 0.f, 0.f, 0.82f), Clear, true); }
		else { Fade(0.f, B, W * 0.55f, H - 2.f * B, FLinearColor(0.f, 0.f, 0.f, 0.62f), Clear, true); }
		Rect(0.f, 0.f, W, B, FLinearColor::Black);
		Rect(0.f, H - B, W, B, FLinearColor::Black);
		break;
	}
	case EEyeMenuStyle::Posters:
	{
		Fade(0.f, 0.f, W, H * 0.17f, FLinearColor(0.f, 0.f, 0.f, Col > 0.f ? 0.4f : 0.8f), Clear, false);
		Fade(0.f, H * 0.8f, W, H * 0.2f, Clear, FLinearColor(0.f, 0.f, 0.f, Col > 0.f ? 0.45f : 0.85f), false);
		if (Col > 0.f)   // la scheda: un foglio scuro con la striscia di carta chiara in alto e il bordo a dentini
		{
			Rect(28.f, 0.f, Col * 0.55f - 28.f, H, FLinearColor(0.006f, 0.006f, 0.007f, 0.56f));   // si intravede il pianeta
			Fade(Col * 0.55f, 0.f, Col * 0.45f, H, FLinearColor(0.006f, 0.006f, 0.007f, 0.56f), FLinearColor(0.006f, 0.006f, 0.007f, 0.f), true);
			Rect(28.f, 0.f, 10.f, H, A * FLinearColor(0.8f, 0.8f, 0.8f, 1.f));
			for (float Y = 6.f; Y < H; Y += 22.f) { Rect(Col - 7.f, Y, 7.f, 10.f, FLinearColor(0.55f, 0.55f, 0.55f, 0.35f)); }
		}
		break;
	}
	default:
		Rect(0.f, 0.f, W, H, FLinearColor(0.f, 0.f, 0.f, Col > 0.f ? 0.55f : 0.12f));
		if (Col <= 0.f)   // (Claude di Simo) la pausa a tutto schermo: scuro solo dove si legge
		{
			Fade(0.f, 0.f, W * 0.52f, H, FLinearColor(0.f, 0.f, 0.f, 0.78f), Clear, true);
			Fade(W * 0.76f, 0.f, W * 0.24f, H, Clear, FLinearColor(0.f, 0.f, 0.f, 0.72f), true);
			Fade(0.f, H * 0.78f, W, H * 0.22f, Clear, FLinearColor(0.f, 0.f, 0.f, 0.8f), false);
		}
		if (Col > 0.f)
		{
			Rect(0.f, 0.f, Col, H, FLinearColor(0.008f, 0.009f, 0.012f, 0.86f));
			Fade(0.f, 0.f, Col, H * 0.4f, A * FLinearColor(1, 1, 1, 0.09f), A * FLinearColor(1, 1, 1, 0.f), false);
			Rect(Col, 0.f, 2.5f, H, A * FLinearColor(1, 1, 1, 0.8f));
			Line({ FVector2f(Col - 60.f, 24.f), FVector2f(Col - 22.f, 24.f), FVector2f(Col - 22.f, 62.f) }, A, 2.f);
			Line({ FVector2f(Col - 60.f, H - 24.f), FVector2f(Col - 22.f, H - 24.f), FVector2f(Col - 22.f, H - 62.f) }, A, 2.f);
		}
		break;
	}
	return Layer + 1;
}
