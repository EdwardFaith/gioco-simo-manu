// EYE IN THE SKY - (Claude di Simo) il disegnatore delle fazioni (Terra/EyeArt) dentro i menu: si riempie I (triangoli) e le scritte, poi Flush.
#pragma once

#include "Terra/EyeArt.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

struct FEyeMenuInk
{
	EyeArt::FInk I;
	struct FSay { FString S; FVector2D At; int32 Size; FLinearColor C; uint8 Side; };
	TArray<FSay> Say;
	float U = 1.f;

	/** Side: 0 la scritta comincia dal punto, 1 e' al centro, 2 finisce li'. */
	void Text(const FString& S, float X, float Y, float Size, const FLinearColor& C, uint8 Side = 0) { Say.Add({ S, FVector2D(X, Y), FMath::Max(8, FMath::RoundToInt(Size * U)), C, Side }); }
	void Box(float X, float Y, float W, float H, const FLinearColor& C) { I.Quad(FVector2D(X, Y), FVector2D(X + W, Y), FVector2D(X + W, Y + H), FVector2D(X, Y + H), C); }
	int32 Flush(const FGeometry& Geo, FSlateWindowElementList& Out, int32 Layer) const
	{
		if (I.T.Num())
		{
			const FSlateRenderTransform& X = Geo.GetAccumulatedRenderTransform();
			TArray<FSlateVertex> V;
			TArray<SlateIndex> N;
			V.Reserve(I.T.Num() * 3); N.Reserve(I.T.Num() * 3);
			auto Put = [&](const FVector2D& A, const FLinearColor& C) { N.Add((SlateIndex)V.Num()); V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(X, FVector2f(A), FVector2f(0.5f, 0.5f), C.ToFColor(true))); };
			for (const FCanvasUVTri& T : I.T) { Put(T.V0_Pos, T.V0_Color); Put(T.V1_Pos, T.V1_Color); Put(T.V2_Pos, T.V2_Color); }
			const FSlateResourceHandle Hd = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
			FSlateDrawElement::MakeCustomVerts(Out, Layer, Hd, V, N, nullptr, 0, 0);
		}
		const TSharedRef<FSlateFontMeasure> Ms = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		for (const FSay& Q : Say)
		{
			const FSlateFontInfo Fn = FCoreStyle::GetDefaultFontStyle("Bold", Q.Size);
			const FVector2D Z = Ms->Measure(Q.S, Fn);
			const FVector2f A(Q.At.X - (Q.Side == 2 ? Z.X : Q.Side == 1 ? Z.X * 0.5f : 0.f), Q.At.Y);
			FSlateDrawElement::MakeText(Out, Layer + 1, Geo.ToPaintGeometry(FVector2f(Z), FSlateLayoutTransform(A + FVector2f(1.5f, 1.5f))), Q.S, Fn, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.75f));
			FSlateDrawElement::MakeText(Out, Layer + 2, Geo.ToPaintGeometry(FVector2f(Z), FSlateLayoutTransform(A)), Q.S, Fn, ESlateDrawEffect::None, Q.C);
		}
		return Layer + 2;
	}
};
