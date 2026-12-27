// EYE IN THE SKY - (Claude di Simo) LA GRAFICA DELLE FAZIONI: un disegnatore solo per il visore, la minimappa e i menu.
//
// SEGUACI: militare, angoli tagliati, tacche, linee dritte. FEDELI: archi, cerchi, raggi, doppia riga d'oro.
// FNORD: guscio che ondeggia, spine, celle. I simboli sono scritti come nei disegni SVG (M L H V Q Z, e O x y r = cerchio),
// larghi circa 20, col centro in 0 0: per cambiarne uno basta cambiare la riga in EyeArt.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Engine/Canvas.h"

namespace EyeArt
{
	/** Tutto in una lista sola di triangoli: una chiamata di disegno invece di migliaia. */
	struct FInk
	{
		TArray<FCanvasUVTri> T;
		void Tri(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FLinearColor& Ca, const FLinearColor& Cb, const FLinearColor& Cc)
		{
			FCanvasUVTri& X = T.AddDefaulted_GetRef();
			X.V0_Pos = A; X.V1_Pos = B; X.V2_Pos = C;
			X.V0_Color = Ca; X.V1_Color = Cb; X.V2_Color = Cc;
		}
		void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Ink) { Tri(A, B, C, Ink, Ink, Ink); Tri(A, C, D, Ink, Ink, Ink); }
		void Line(const FVector2D& A, const FVector2D& B, const FLinearColor& Ink, float Th)
		{
			const FVector2D N = FVector2D(A.Y - B.Y, B.X - A.X).GetSafeNormal() * (Th * 0.5f);
			Quad(A + N, B + N, B - N, A - N, Ink);
		}
		/** Come Line, ma coi bordi sfumati di un punto: le linee storte non fanno le scalette. */
		void Soft(const FVector2D& A, const FVector2D& B, const FLinearColor& Ink, float Th);
		void Poly(const TArray<FVector2D>& P, const FLinearColor& Ink, float Th, bool bClose = false);
		void Path(const FVector2D& At, float K, std::initializer_list<FVector2D> P, const FLinearColor& Ink, float Th, bool bClose)
		{
			const FVector2D* D = P.begin();
			const int32 N = (int32)P.size();
			for (int32 i = 0; i + 1 < N; ++i) { Line(At + D[i] * K, At + D[i + 1] * K, Ink, Th); }
			if (bClose) { Line(At + D[N - 1] * K, At + D[0] * K, Ink, Th); }
		}
		void Disc(const FVector2D& At, float Rx, float Ry, const FLinearColor& Mid, const FLinearColor& Rim, int32 N = 14)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const float A = i * 2.f * PI / N, B = (i + 1) * 2.f * PI / N;
				Tri(At, At + FVector2D(FMath::Cos(A) * Rx, FMath::Sin(A) * Ry), At + FVector2D(FMath::Cos(B) * Rx, FMath::Sin(B) * Ry), Mid, Rim, Rim);
			}
		}
		void Ring(const FVector2D& At, float Rx, float Ry, const FLinearColor& Ink, float Th, int32 N)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const float A = i * 2.f * PI / N, B = (i + 1) * 2.f * PI / N;
				Line(At + FVector2D(FMath::Cos(A) * Rx, FMath::Sin(A) * Ry), At + FVector2D(FMath::Cos(B) * Rx, FMath::Sin(B) * Ry), Ink, Th);
			}
		}
		/** Un arco, in gradi: 0 = a destra, 90 = in basso. */
		void Arc(const FVector2D& At, float R, float From, float To, const FLinearColor& Ink, float Th);
		/** Raggi corti e lunghi, uno si' e uno no. */
		void Rays(const FVector2D& At, float R0, float R1, int32 N, const FLinearColor& Ink, float Th);
		void Flush(UCanvas* Canvas);
	};

	EYEINTHESKY_API FLinearColor Main(int32 F);   // il colore della fazione
	EYEINTHESKY_API FLinearColor Dark(int32 F);   // il fondo
	EYEINTHESKY_API FLinearColor Deep(int32 F);   // il fondo di cio' che e' scelto

	/** Un simbolo SVG: K = grandezza (il disegno e' largo circa 20 * K). */
	void Glyph(FInk& I, const TCHAR* Path, const FVector2D& At, float K, const FLinearColor& C, float Th);
	/** Le righe di un simbolo, per chi non disegna sul Canvas (i menu). */
	const TArray<TArray<FVector2D>>& Strokes(const TCHAR* Path);

	enum ESmall : uint8 { Heart, Bolt, Grenade, Medkit, Shield, Tooth, Pack };
	const TCHAR* SmallPath(uint8 S);
	const TCHAR* PowerPath(int32 Power);     // EyeItems::P_*
	const TCHAR* GunPath(int32 Slot);
	/** (Claude di Simo) gli attacchi di Fedeli (1) e Fnord (2), posto per posto. */
	const TCHAR* RitePath(int32 F, int32 Slot);        // EyeArsenal::S*
	const TCHAR* SkillPath(int32 F);         // l'abilita' della fazione (P)
	const TCHAR* LogoPath(int32 F);

	/** La cornice di un riquadro: Fill il fondo (a ventaglio dal centro), Lines le righe, Bold quelle spesse, Faint quelle leggere. */
	struct FShape { TArray<FVector2D> Fill; TArray<TArray<FVector2D>> Lines, Bold, Faint; };
	EYEINTHESKY_API FShape FrameShape(int32 F, float X, float Y, float W, float H, float U);
	void Frame(FInk& I, int32 F, float X, float Y, float W, float H, float U, bool bHot = false, float Alpha = 0.72f);
	/** Lo stesso, coi colori decisi da chi chiama (i pulsanti). */
	void FrameIn(FInk& I, int32 F, float X, float Y, float W, float H, float U, const FLinearColor& Bg, const FLinearColor& Edge, float Th);
	/** Una cornice sola, subito sul Canvas. */
	void Panel(UCanvas* Canvas, int32 F, float X, float Y, float W, float H, float U, float Alpha = 0.6f, bool bPattern = false);
	/** Il posto di un potere. State: 0 pronto, 1 scelto, 2 non basta (Fill01 = quanto manca). */
	void Slot(FInk& I, int32 F, const FVector2D& At, float R, float U, int32 State, float Fill01, const FLinearColor& Tint);
	/** (Claude di Simo) LE ICONE DELLE CLASSI, stile emblema (Tools/icone_abilita.py). Row: 0-8 abilita', 9-17 doti, 18-44 armi (18 + classe*3 + posto). */
	void Badge(FInk& I, int32 F, int32 Row, const FVector2D& At, float K, bool bShield, bool bGrey = false, float Alpha = 1.f);
	/** Il bordo del casco. Hurt 0..1 = quanto sei ferito. */
	void Rim(FInk& I, int32 F, float SW, float SH, float U, float Time, float Hurt);
}
