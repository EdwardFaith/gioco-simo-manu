// EYE IN THE SKY - (Claude di Simo) la grafica delle fazioni: vedi EyeArt.h.
#include "Terra/EyeArt.h"
#include "Terra/EyeStory.h"
#include "CanvasItem.h"
#include "RenderUtils.h"

namespace EyeArt
{
	// (Fedeli: bianco perla, non oro: "troppo giallo mi da noia")
	// (Claude di Manu) in campagna non sei di nessuna fazione: il visore e' ghiaccio, non il rosso dei Seguaci
	static bool Loner(int32 F) { return F == 0 && EyeStory::Active(); }
	FLinearColor Main(int32 F) { return Loner(F) ? FLinearColor(0.56f, 0.88f, 0.96f) : F == 1 ? FLinearColor(0.88f, 0.87f, 0.82f) : F == 2 ? FLinearColor(0.38f, 0.86f, 0.2f) : FLinearColor(1.f, 0.33f, 0.16f); }
	FLinearColor Dark(int32 F) { return Loner(F) ? FLinearColor(0.007f, 0.013f, 0.017f) : F == 1 ? FLinearColor(0.014f, 0.015f, 0.018f) : F == 2 ? FLinearColor(0.006f, 0.02f, 0.008f) : FLinearColor(0.022f, 0.01f, 0.008f); }
	FLinearColor Deep(int32 F) { return Loner(F) ? FLinearColor(0.03f, 0.10f, 0.13f) : F == 1 ? FLinearColor(0.13f, 0.135f, 0.15f) : F == 2 ? FLinearColor(0.035f, 0.15f, 0.02f) : FLinearColor(0.24f, 0.035f, 0.015f); }

	void FInk::Soft(const FVector2D& A, const FVector2D& B, const FLinearColor& Ink, float Th)
	{
		const FVector2D N = FVector2D(A.Y - B.Y, B.X - A.X).GetSafeNormal();
		const FVector2D In = N * FMath::Max(0.f, Th * 0.5f - 0.5f), Out = N * (Th * 0.5f + 0.5f);
		const FLinearColor Z(Ink.R, Ink.G, Ink.B, 0.f);
		if (Th > 1.f) { Quad(A + In, B + In, B - In, A - In, Ink); }
		for (const float S : { 1.f, -1.f })
		{
			Tri(A + In * S, B + In * S, B + Out * S, Ink, Ink, Z);
			Tri(A + In * S, B + Out * S, A + Out * S, Ink, Z, Z);
		}
	}

	void FInk::Poly(const TArray<FVector2D>& P, const FLinearColor& Ink, float Th, bool bClose)
	{
		for (int32 i = 0; i + 1 < P.Num(); ++i) { Soft(P[i], P[i + 1], Ink, Th); }
		if (bClose && P.Num() > 2) { Soft(P.Last(), P[0], Ink, Th); }
	}

	void FInk::Arc(const FVector2D& At, float R, float From, float To, const FLinearColor& Ink, float Th)
	{
		const int32 N = FMath::Clamp(FMath::CeilToInt(FMath::Abs(To - From) / 7.f), 1, 60);
		FVector2D Was;
		for (int32 i = 0; i <= N; ++i)
		{
			const float A = FMath::DegreesToRadians(FMath::Lerp(From, To, float(i) / N));
			const FVector2D Now = At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			if (i > 0) { Soft(Was, Now, Ink, Th); }
			Was = Now;
		}
	}

	void FInk::Rays(const FVector2D& At, float R0, float R1, int32 N, const FLinearColor& Ink, float Th)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const float A = i * 2.f * PI / N;
			const FVector2D D(FMath::Cos(A), FMath::Sin(A));
			Soft(At + D * R0, At + D * ((i & 1) ? (R0 + R1) * 0.5f : R1), Ink, Th);
		}
	}

	void FInk::Flush(UCanvas* Canvas)
	{
		if (T.Num() > 0 && Canvas)
		{
			FCanvasTriangleItem Item(T, GWhiteTexture);
			Item.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(Item);
		}
		T.Reset();
	}

	// ------------------------------------------------------------------
	// I simboli
	// ------------------------------------------------------------------
	const TArray<TArray<FVector2D>>& Strokes(const TCHAR* Path)
	{
		static TMap<const void*, TUniquePtr<TArray<TArray<FVector2D>>>> Known;   // la chiave e' l'indirizzo: i disegni sono scritti qui sotto
		if (const TUniquePtr<TArray<TArray<FVector2D>>>* Old = Known.Find(Path)) { return **Old; }
		TArray<TArray<FVector2D>>& Out = *Known.Add(Path, MakeUnique<TArray<TArray<FVector2D>>>());
		const TCHAR* S = Path;
		TCHAR Cmd = TEXT('M');
		FVector2D Pen(0.f, 0.f), Start(0.f, 0.f);
		auto Num = [&S]()
		{
			while (*S == TEXT(' ') || *S == TEXT(',')) { ++S; }
			const TCHAR* From = S;
			if (*S == TEXT('-')) { ++S; }
			while (FChar::IsDigit(*S) || *S == TEXT('.')) { ++S; }
			return FCString::Atof(*FString::ConstructFromPtrSize(From, UE_PTRDIFF_TO_INT32(S - From)));
		};
		while (*S)
		{
			if (*S == TEXT(' ')) { ++S; continue; }
			if (FChar::IsAlpha(*S)) { Cmd = *S++; }
			if (Cmd == TEXT('Z')) { if (Out.Num()) { Out.Last().Add(Start); } Pen = Start; Cmd = TEXT('?'); continue; }
			const TCHAR* Before = S;
			if (Cmd == TEXT('M')) { Pen.X = Num(); Pen.Y = Num(); Start = Pen; Out.AddDefaulted_GetRef().Add(Pen); Cmd = TEXT('L'); }
			else if (Cmd == TEXT('L')) { Pen.X = Num(); Pen.Y = Num(); Out.Last().Add(Pen); }
			else if (Cmd == TEXT('H')) { Pen.X = Num(); Out.Last().Add(Pen); }
			else if (Cmd == TEXT('V')) { Pen.Y = Num(); Out.Last().Add(Pen); }
			else if (Cmd == TEXT('Q'))
			{
				FVector2D C, E;
				C.X = Num(); C.Y = Num(); E.X = Num(); E.Y = Num();
				for (int32 k = 1; k <= 6; ++k) { const float A = k / 6.f; Out.Last().Add(Pen * FMath::Square(1.f - A) + C * (2.f * A * (1.f - A)) + E * (A * A)); }
				Pen = E;
			}
			else if (Cmd == TEXT('O'))
			{
				FVector2D C;
				C.X = Num(); C.Y = Num();
				const float R = Num();
				TArray<FVector2D>& L = Out.AddDefaulted_GetRef();
				for (int32 k = 0; k <= 14; ++k) { L.Add(C + FVector2D(FMath::Cos(k * PI / 7.f), FMath::Sin(k * PI / 7.f)) * R); }
			}
			if (S == Before) { ++S; }   // una lettera che non conosco: avanti, mai fermi qui
		}
		return Out;
	}

	void Glyph(FInk& I, const TCHAR* Path, const FVector2D& At, float K, const FLinearColor& C, float Th)
	{
		const FLinearColor Shade(0.f, 0.f, 0.f, 0.55f * C.A);
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (const TArray<FVector2D>& L : Strokes(Path))
			{
				for (int32 i = 0; i + 1 < L.Num(); ++i)
				{
					if (Pass == 0) { I.Line(At + L[i] * K, At + L[i + 1] * K, Shade, Th + 2.f); }
					else { I.Soft(At + L[i] * K, At + L[i + 1] * K, C, Th); }
				}
			}
		}
	}

	const TCHAR* SmallPath(uint8 S)
	{
		static const TCHAR* P[] = {
			TEXT("M0 8 L-7 1 Q-11 -4 -7 -7 Q-3 -9 0 -4 Q3 -9 7 -7 Q11 -4 7 1 Z"),
			TEXT("M2 -9 L-6 2 H-1 L-2 9 L6 -2 H1 Z"),
			TEXT("O0 2 6 M-3 -4 V-8 H3 L7 -4"),
			TEXT("M-8 -5 H8 V7 H-8 Z M-3 -5 V-8 H3 V-5 M0 -2 V4 M-3 1 H3"),
			TEXT("M0 -9 L8 -6 V0 Q7 6 0 9 Q-7 6 -8 0 V-6 Z"),
			TEXT("M-6 -8 Q0 -5 6 -8 Q9 -2 5 3 L3 9 L0 3 L-3 9 L-5 3 Q-9 -2 -6 -8 Z"),
			TEXT("M-6 -5 H6 V8 H-6 Z M-3 -5 V-8 H3 V-5 M-3 1 H3") };
		return P[FMath::Min<int32>(S, UE_ARRAY_COUNT(P) - 1)];
	}

	const TCHAR* PowerPath(int32 Power)
	{
		static const TCHAR* P[] = {
			TEXT("M-9 0 Q0 -9 9 0 Q0 9 -9 0 Z O0 0 2.5"),                                             // l'occhio
			TEXT("M-8 7 L5 -6 M-1 -7 H6 V0 M-8 1 L-4 -3 M-2 8 L2 4"),                                 // salto di luce
			TEXT("M-6 -8 H6 M-6 8 H6 M-5 -8 Q-5 -2 0 0 Q5 -2 5 -8 M-5 8 Q-5 2 0 0 Q5 2 5 8"),         // fermo tempo
			TEXT("O0 -2 6 M-3 4 V8 H3 V4 M-3 -2 H0 V-5 M0 -2 H3"),                                    // hacking mentale
			TEXT("M2 -9 L-6 2 H-1 L-2 9 L6 -2 H1 Z"),                                                 // fulmine
			TEXT("M0 -9 Q7 -2 6 3 Q5 9 0 9 Q-5 9 -6 3 Q-6 -1 -2 -3 Q-1 -5 0 -9 Z"),                   // fiamma
			TEXT("M-8 -6 Q-3 0 -8 6 M-3 -7 Q3 0 -3 7 M2 0 H9 M6 -3 L9 0 L6 3"),                       // telecinesi
			TEXT("O-4 -3 2.4 O4 -5 2.4 O1 4 2.4 M-7 -7 L-4 -5 L-1 -7 M1 -9 L4 -7 L7 -9 M-2 0 L1 2 L4 0"),   // sciame
			TEXT("M0 -9 V9 M-8 -4.5 L8 4.5 M-8 4.5 L8 -4.5 M-2 -7 L0 -5 L2 -7 M-2 7 L0 5 L2 7"),      // gelo
			TEXT("M0 0 Q3 -3 5 1 Q5 6 -1 6 Q-8 5 -7 -2 Q-5 -9 3 -8 Q9 -6 9 0"),                       // vortice
			TEXT("M-8 6 Q-8 -6 0 -6 Q8 -6 8 6 M-4 6 Q-4 -1 0 -1 Q4 -1 4 6 M-9 8 H9"),                 // scudo
			TEXT("M0 -9 Q7 0 6 3 Q5 9 0 9 Q-5 9 -6 3 Q-7 0 0 -9 Z M-2 4 Q-1 6 1 5") };                // sanguisuga
		return P[FMath::Clamp(Power, 0, (int32)UE_ARRAY_COUNT(P) - 1)];
	}

	const TCHAR* GunPath(int32 Slot)
	{
		static const TCHAR* P[] = {
			TEXT("M-9 -5 H8 V-1 H-2 L-3 6 H-8 L-7 -1 H-9 Z"),
			TEXT("M-11 0 L-6 -3 H11 V-1 H-4 L-9 4 Z M0 1 H7"),
			TEXT("M-11 -2 H-5 V-4 H4 V-3 H11 V-1 H4 L3 0 V6 H0 V0 H-4 L-5 4 H-8 L-7 0 H-11 Z"),
			TEXT("M-8 8 L6 -6 L9 -9 L8 -4 L-6 9 Z M-7 3 L-2 8"),
			TEXT("M-11 1 L-6 -2 H11 M-6 0 H4 L-5 1 L-9 4 Z M-3 -5 H4 V-3 H-3 Z"),
			TEXT("M-9 -4 H2 L6 -1 H11 M-9 -4 V0 H-6 L-7 6 H-3 L-2 0 H3 L6 -1 O-2 -2 1.2"),
			TEXT("M-11 -3 H7 L11 -5 V3 L7 1 H-11 Z M-4 1 V6 M2 1 V4"),
			TEXT("M-11 4 L-6 -2 H11 V0 H-5 M-5 2 H11 V0 M-5 2 L-9 6 Z") };
		return P[FMath::Clamp(Slot, 0, (int32)UE_ARRAY_COUNT(P) - 1)];
	}

	const TCHAR* RitePath(int32 F, int32 Slot)
	{
		static const TCHAR* H[] = {
			TEXT("M-10 0 H4 M10 0 L3 -4 V4 Z M-6 -3 V3"),                                   // dardo
			TEXT("M-9 0 L8 -8 M-9 0 L10 -3 M-9 0 L10 3 M-9 0 L8 8"),                        // ventaglio
			TEXT("O0 -2 6 M0 4 V11 M-3 7 H3 O0 -8 1.5 O-6 -2 1.5 O6 -2 1.5"),              // rosario
			TEXT("M-1 9 V-3 L-4 -9 L-8 3 V9 Z M1 9 V-3 L4 -9 L8 3 V9 Z"),                   // mani
			TEXT("M-10 0 Q0 -8 10 0 Q0 8 -10 0 Z O0 0 2.5 M0 -11 V-7 M0 7 V11"),           // giudizio
			TEXT("M-10 -4 Q-5 -8 0 -4 Q5 0 10 -4 M-10 4 Q-5 0 0 4 Q5 8 10 4"),             // salmo
			TEXT("O0 0 4.5 M0 -11 V-7 M0 7 V11 M-11 0 H-7 M7 0 H11 M-8 -8 L-5 -5 M8 -8 L5 -5 M-8 8 L-5 5 M8 8 L5 5"),   // sole
			TEXT("M-10 -4 H6 M10 -4 L5 -7 V-1 Z M-10 4 H6 M10 4 L5 1 V7 Z") };              // doppia
		static const TCHAR* B[] = {
			TEXT("M10 -6 Q0 -7 -3 0 Q-5 7 1 7 Q7 6 5 0 Q4 -4 10 -6 Z"),                    // sputo
			TEXT("O-6 0 2.5 O1 -5 2 O2 3 2 O8 -7 1.5 O9 0 1.5 O8 7 1.5"),                  // spruzzo
			TEXT("M-10 3 Q-3 -8 4 -3 Q8 0 10 7 M-10 7 Q-3 -3 3 1 Q6 3 7 8"),               // getto
			TEXT("M-9 9 Q-10 -6 3 -10 Q-4 -3 -5 9 Z M9 9 Q10 -3 1 -4 Q5 1 5 9 Z"),         // falci
			TEXT("M-11 0 H3 M11 0 Q5 -5 2 0 Q5 5 11 0 Z"),                                 // sputo lungo
			TEXT("M-10 -6 H10 M-7 -6 V4 M-2 -6 V9 M3 -6 V2 M8 -6 V6"),                     // bava
			TEXT("O0 0 8 O-3 -3 2 O3 3 1.5"),                                              // bolla
			TEXT("M-2 -9 Q-9 0 -6 3 Q-2 5 0 1 Q1 -2 -2 -9 Z M6 -5 Q0 4 3 7 Q7 9 9 5 Q10 2 6 -5 Z") };   // doppio
		const int32 I = FMath::Clamp(Slot, 0, 7);
		return F == 1 ? H[I] : B[I];
	}

	const TCHAR* SkillPath(int32 F)
	{
		static const TCHAR* P[] = {
			TEXT("M-9 -3 H9 V8 H-9 Z M-9 1 H9 M-4 -3 V-7 H4 V-3 M-3 4 H3"),                            // la cassa di munizioni
			TEXT("O0 0 4 M0 -10 V-7 M0 7 V10 M-10 0 H-7 M7 0 H10 M-7 -7 L-5 -5 M7 -7 L5 -5 M-7 7 L-5 5 M7 7 L5 5"),   // la guarigione
			TEXT("M-9 0 Q0 -9 9 0 Q0 9 -9 0 Z M-9 8 L9 -8") };                                          // il mimetismo
		return P[FMath::Clamp(F, 0, 2)];
	}

	const TCHAR* LogoPath(int32 F)
	{
		static const TCHAR* P[] = {
			TEXT("M-9 0 Q0 -9 9 0 Q0 9 -9 0 Z O0 0 3"),
			TEXT("O0 -6 4 M0 -2 V9 M0 2 L-9 -3 L-5 8 M0 2 L9 -3 L5 8"),
			TEXT("M0 -5 L5 1 L0 9 L-5 1 Z M-1 -5 L-6 -10 M1 -5 L6 -10 M-4 0 L-10 -3 M4 0 L10 -3 M-3 5 L-9 7 M3 5 L9 7") };
		return P[FMath::Clamp(F, 0, 2)];
	}

	// ------------------------------------------------------------------
	// Le cornici
	// ------------------------------------------------------------------
	namespace
	{
		void Bend(TArray<FVector2D>& Out, const FVector2D& C, const FVector2D& E, int32 N = 8)
		{
			const FVector2D S = Out.Last();
			for (int32 k = 1; k <= N; ++k) { const float A = float(k) / N; Out.Add(S * FMath::Square(1.f - A) + C * (2.f * A * (1.f - A)) + E * (A * A)); }
		}

		/** La stessa sagoma rimpicciolita di D su ogni lato. */
		TArray<FVector2D> Arch(float X, float Y, float W, float H, float A, float D)
		{
			TArray<FVector2D> P;
			P.Add(FVector2D(X + D, Y + H - D));
			P.Add(FVector2D(X + D, Y + A + D));
			Bend(P, FVector2D(X + W * 0.32f, Y + A * 0.6f + D), FVector2D(X + W * 0.5f, Y - A * 0.7f + D));
			Bend(P, FVector2D(X + W * 0.68f, Y + A * 0.6f + D), FVector2D(X + W - D, Y + A + D));
			P.Add(FVector2D(X + W - D, Y + H - D));
			P.Add(FVector2D(X + D, Y + H - D));
			return P;
		}

		/** Un rettangolo morbido che ondeggia: il guscio dei Fnord. */
		TArray<FVector2D> Shell(float X, float Y, float W, float H, float Wave)
		{
			TArray<FVector2D> P;
			const int32 N = 56;
			for (int32 i = 0; i <= N; ++i)
			{
				const float A = i * 2.f * PI / N, C = FMath::Cos(A), S = FMath::Sin(A);
				const float Pw = 0.24f;
				const FVector2D D(FMath::Sign(C) * FMath::Pow(FMath::Abs(C), Pw), FMath::Sign(S) * FMath::Pow(FMath::Abs(S), Pw));
				const float Off = FMath::Sin(A * 7.f + X * 0.01f) * Wave;
				P.Add(FVector2D(X + W * 0.5f + D.X * (W * 0.5f + Off), Y + H * 0.5f + D.Y * (H * 0.5f + Off * 0.8f)));
			}
			return P;
		}
	}

	FShape FrameShape(int32 F, float X, float Y, float W, float H, float U)
	{
		FShape S;
		if (F == 1)
		{
			const float A = FMath::Min3(14.f * U, H * 0.22f, W * 0.12f);
			S.Lines.Add(Arch(X, Y, W, H, A, 0.f));
			if (H > 30.f * U) { S.Faint.Add(Arch(X, Y, W, H, A, 5.f * U)); }
			S.Fill = S.Lines[0];
			TArray<FVector2D>& O = S.Lines.AddDefaulted_GetRef();
			for (int32 k = 0; k <= 10; ++k) { O.Add(FVector2D(X + W * 0.5f, Y - A * 0.7f - 4.f * U) + FVector2D(FMath::Cos(k * PI / 5.f), FMath::Sin(k * PI / 5.f)) * 4.f * U); }
		}
		else if (F == 2)
		{
			S.Lines.Add(Shell(X, Y, W, H, FMath::Min(3.5f * U, H * 0.06f)));
			S.Fill = S.Lines[0];
			const float K = FMath::Min(13.f * U, H * 0.28f);
			S.Bold.Add({ FVector2D(X + W - 6.f * U, Y + 4.f * U), FVector2D(X + W + K * 0.5f, Y - K * 0.8f) });
			S.Bold.Add({ FVector2D(X + 6.f * U, Y + 4.f * U), FVector2D(X - K * 0.4f, Y - K * 0.7f) });
			S.Bold.Add({ FVector2D(X + 8.f * U, Y + H - 4.f * U), FVector2D(X - K * 0.5f, Y + H + K * 0.7f) });
		}
		else
		{
			const float C = FMath::Min3(16.f * U, H * 0.32f, W * 0.2f), Tk = FMath::Min(46.f * U, W * 0.22f);
			TArray<FVector2D> P = { FVector2D(X + C, Y), FVector2D(X + W, Y), FVector2D(X + W, Y + H - C), FVector2D(X + W - C, Y + H), FVector2D(X, Y + H), FVector2D(X, Y + C), FVector2D(X + C, Y) };
			S.Fill = P;
			S.Lines.Add(P);
			S.Bold.Add({ FVector2D(X + C + 4.f * U, Y + 4.f * U), FVector2D(X + C + 4.f * U + Tk, Y + 4.f * U) });
			S.Bold.Add({ FVector2D(X + W - C - 4.f * U - Tk, Y + H - 4.f * U), FVector2D(X + W - C - 4.f * U, Y + H - 4.f * U) });
		}
		return S;
	}

	void FrameIn(FInk& I, int32 F, float X, float Y, float W, float H, float U, const FLinearColor& Bg, const FLinearColor& Edge, float Th)
	{
		const FShape S = FrameShape(F, X, Y, W, H, U);
		const FVector2D Mid(X + W * 0.5f, Y + H * 0.5f);
		for (int32 i = 0; i + 1 < S.Fill.Num(); ++i) { I.Tri(Mid, S.Fill[i], S.Fill[i + 1], Bg, Bg, Bg); }
		for (const TArray<FVector2D>& L : S.Lines) { I.Poly(L, Edge, Th); }
		for (const TArray<FVector2D>& L : S.Faint) { I.Poly(L, Edge * FLinearColor(1, 1, 1, 0.45f), 1.f * U); }
		for (const TArray<FVector2D>& L : S.Bold) { I.Poly(L, Edge, 3.f * U); }
	}

	void Frame(FInk& I, int32 F, float X, float Y, float W, float H, float U, bool bHot, float Alpha)
	{
		FrameIn(I, F, X, Y, W, H, U, (bHot ? Deep(F) : Dark(F)).CopyWithNewOpacity(Alpha), Main(F).CopyWithNewOpacity(bHot ? 1.f : 0.75f), (bHot ? 2.4f : 1.6f) * U);
	}

	void Panel(UCanvas* Canvas, int32 F, float X, float Y, float W, float H, float U, float Alpha, bool bPattern)
	{
		FInk I;
		Frame(I, F, X, Y, W, H, U, false, Alpha);
		if (bPattern)   // il disegno di fondo dei menu: griglia, raggi, celle
		{
			const FLinearColor C = Main(F).CopyWithNewOpacity(0.05f);
			const float M = 22.f * U;
			if (F == 0)
			{
				for (float A = X + 80.f * U; A < X + W - M; A += 80.f * U) { I.Line(FVector2D(A, Y + M), FVector2D(A, Y + H - M), C, 1.f); }
				for (float B = Y + 80.f * U; B < Y + H - M; B += 80.f * U) { I.Line(FVector2D(X + M, B), FVector2D(X + W - M, B), C, 1.f); }
			}
			else if (F == 1)
			{
				const FVector2D O(X + W * 0.5f, Y + H * 0.5f);
				for (int32 k = 1; k <= 4; ++k) { I.Arc(O, H * 0.115f * k, 0.f, 360.f, C, 1.5f * U); }
				I.Rays(O, H * 0.12f, H * 0.46f, 36, C, 1.5f * U);
			}
			else
			{
				const float R = 46.f * U;
				int32 Row = 0;
				for (float B = Y + R; B < Y + H - R; B += R * 1.5f, ++Row)
				{
					for (float A = X + R * (Row & 1 ? 1.87f : 1.f); A < X + W - R; A += R * 1.73f) { TArray<FVector2D> P; for (int32 k = 0; k <= 6; ++k) { const float T = FMath::DegreesToRadians(30.f + k * 60.f); P.Add(FVector2D(A, B) + FVector2D(FMath::Cos(T), FMath::Sin(T)) * R * 0.94f); } I.Poly(P, C, 1.5f * U); }
				}
			}
		}
		I.Flush(Canvas);
	}

	void Slot(FInk& I, int32 F, const FVector2D& At, float R, float U, int32 State, float Fill01, const FLinearColor& Tint)
	{
		const FLinearColor C = State == 2 ? FLinearColor(0.28f, 0.28f, 0.28f) : Main(F);
		const FLinearColor Bg = (State == 1 ? Deep(F) : Dark(F)).CopyWithNewOpacity(0.78f);
		const float Th = (State == 1 ? 3.2f : 1.7f) * U;
		TArray<FVector2D> P;
		if (F == 1) { for (int32 k = 0; k <= 26; ++k) { const float A = k * 2.f * PI / 26.f; P.Add(At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R); } }
		else if (F == 2) { for (int32 k = 0; k <= 36; ++k) { const float A = k * 2.f * PI / 36.f; P.Add(At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R * (1.04f + 0.09f * FMath::Cos(6.f * (A - PI / 6.f)))); } }
		else { const float Cc = R * 0.42f; P = { At + FVector2D(-R + Cc, -R), At + FVector2D(R, -R), At + FVector2D(R, R - Cc), At + FVector2D(R - Cc, R), At + FVector2D(-R, R), At + FVector2D(-R, -R + Cc), At + FVector2D(-R + Cc, -R) }; }
		for (int32 i = 0; i + 1 < P.Num(); ++i) { I.Tri(At, P[i], P[i + 1], Bg, Bg, Bg); }
		I.Poly(P, C, Th);
		if (State == 1)
		{
			if (F == 1) { I.Rays(At, R + 5.f * U, R + 17.f * U, 16, C, 1.8f * U); }
			else if (F == 2) { for (const float A : { 30.f, 150.f, 270.f }) { const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))); I.Soft(At + D * R * 1.12f, At + D * R * 1.5f, C, 3.2f * U); } }
			else { for (const float Sg : { -1.f, 1.f }) { I.Soft(At + FVector2D(-R * 0.5f, Sg * (R + 6.f * U)), At + FVector2D(R * 0.5f, Sg * (R + 6.f * U)), C, 3.f * U); } }
		}
		else if (F == 1) { I.Arc(At, R - 6.f * U, 0.f, 360.f, C.CopyWithNewOpacity(0.35f), 1.f * U); }
		if (State == 2 && Fill01 > 0.f)
		{
			if (F == 0) { I.Soft(At + FVector2D(-R + 5.f * U, R - 6.f * U), At + FVector2D(FMath::Lerp(-R + 5.f * U, R * 0.6f, FMath::Min(Fill01, 1.f)), R - 6.f * U), Tint, 4.f * U); }
			else { I.Arc(At, R, -90.f, -90.f + 360.f * FMath::Min(Fill01, 1.f), Tint, 3.6f * U); }
		}
	}

	void Badge(FInk& I, int32 F, int32 Row, const FVector2D& At, float K, bool bShield, bool bGrey, float Alpha)
	{
#include "Terra/EyeClassIcons.inl"
		F = FMath::Clamp(F, 0, 2);
		if (Row < 0 || Row + 1 >= (int32)UE_ARRAY_COUNT(IconMainAt)) { return; }
		static const TCHAR* const Hex[3][3] = { { TEXT("5a2413"), TEXT("ff8a3c"), TEXT("b5502c") }, { TEXT("5b4417"), TEXT("f3cf6a"), TEXT("d8d2c4") }, { TEXT("28431a"), TEXT("8fe05a"), TEXT("a8453a") } };
		auto Tone = [&](const TCHAR* H, float A) { FLinearColor C(FColor::FromHex(H)); if (bGrey) { const float G = C.GetLuminance() * 0.75f; C = FLinearColor(G, G, G); } C.A = A * Alpha; return C; };
		const FLinearColor Fill = Tone(Hex[F][0], 0.86f), Edge = Tone(Hex[F][1], 1.f), Mid = Tone(Hex[F][2], 1.f), Cream = Tone(TEXT("fff4d8"), 0.95f), Dim(0.02f, 0.015f, 0.01f, 0.85f * Alpha);
		auto P = [&](const float* D, int32 i) { return At + FVector2D(D[i], D[i + 1]) * K; };
		if (bShield)
		{
			const int32 A0 = IconBackAt[F], A1 = IconBackAt[F + 1];
			for (int32 i = A0; i + 3 < A1; i += 2) { I.Tri(At, P(IconBack, i), P(IconBack, i + 2), Fill, Fill, Fill); }
			for (int32 i = A0; i + 3 < A1; i += 2) { I.Soft(P(IconBack, i), P(IconBack, i + 2), Edge, 2.f * K); }
		}
		const float In = bShield ? 0.72f : 1.f;   // dentro lo scudo il disegno e' piu' piccolo
		auto Q = [&](const float* D, int32 i) { return At + FVector2D(D[i], D[i + 1]) * (K * In); };
		for (int32 i = IconMainAt[Row]; i + 5 < IconMainAt[Row + 1]; i += 6) { I.Tri(Q(IconMain, i), Q(IconMain, i + 2), Q(IconMain, i + 4), Mid, Mid, Mid); }
		for (int32 i = IconEdgeAt[Row]; i + 3 < IconEdgeAt[Row + 1]; i += 4) { I.Soft(Q(IconEdge, i), Q(IconEdge, i + 2), Dim, 1.4f * K); }
		for (int32 i = IconAccAt[Row]; i + 5 < IconAccAt[Row + 1]; i += 6) { I.Tri(Q(IconAcc, i), Q(IconAcc, i + 2), Q(IconAcc, i + 4), Edge, Edge, Edge); }
		for (int32 i = IconLineAt[Row]; i + 3 < IconLineAt[Row + 1]; i += 4) { I.Soft(Q(IconLine, i), Q(IconLine, i + 2), Cream, 1.8f * K); }
	}

	// ------------------------------------------------------------------
	// Il bordo del casco: per Fedeli e Fnord solo una riga sottile (chiesto da Simo: non devono coprire)
	// ------------------------------------------------------------------
	void Rim(FInk& I, int32 F, float SW, float SH, float U, float Time, float Hurt)
	{
		const float Beat = Hurt > 0.f ? 0.5f + 0.5f * FMath::Sin(Time * 6.f) : 0.f;
		const FLinearColor C = FMath::Lerp(Main(F), FLinearColor(1.f, 0.06f, 0.04f), Hurt * Beat);
		if (F == 1)
		{
			const FLinearColor Thin = C.CopyWithNewOpacity(0.55f), Faint = C.CopyWithNewOpacity(0.22f);
			for (const float S : { -1.f, 1.f })
			{
				const float X0 = S < 0.f ? 0.f : SW, Mid = SW * 0.5f;
				TArray<FVector2D> A = { FVector2D(X0, 10.f * U) }, B = { FVector2D(X0, SH - 8.f * U) };
				Bend(A, FVector2D(Mid + S * 620.f * U, 6.f * U), FVector2D(Mid + S * 360.f * U, 14.f * U));
				I.Poly(A, Thin, 1.6f * U);
				for (FVector2D& P : A) { P.Y += 6.f * U; }
				I.Poly(A, Faint, 1.f * U);
				Bend(B, FVector2D(Mid + S * 560.f * U, SH - 6.f * U), FVector2D(Mid + S * 380.f * U, SH - 16.f * U));
				I.Poly(B, Thin, 1.6f * U);
				// l'ala chiusa ai lati
				TArray<FVector2D> W1 = { FVector2D(X0, SH * 0.32f) };
				Bend(W1, FVector2D(X0 - S * 26.f * U, SH * 0.45f), FVector2D(X0, SH * 0.62f), 14);
				I.Poly(W1, Faint, 1.4f * U);
			}
		}
		else if (F == 2)
		{
			const FLinearColor Thin = C.CopyWithNewOpacity(0.5f + 0.4f * Hurt * Beat);
			const float Breath = FMath::Sin(Time * 1.3f) * 2.f * U;
			for (const float S : { -1.f, 1.f })   // -1 sopra, 1 sotto
			{
				const float Y0 = S < 0.f ? 0.f : SH;
				FVector2D Was;
				const int32 N = 110;
				for (int32 i = 0; i <= N; ++i)
				{
					const float X = SW * i / N, Q = FMath::Abs(X - SW * 0.5f) / (SW * 0.5f);
					const float In = (9.f + 4.f * FMath::Sin(X / U * 0.021f + S)) * U + Breath * 0.5f + FMath::Pow(Q, 9.f) * 70.f * U;
					const FVector2D P(X, Y0 - S * In);
					if (i > 0) { I.Soft(Was, P, Thin, 2.2f * U); }
					if (i % 10 == 5 && Q > 0.45f) { I.Soft(P, P + FVector2D(X < SW * 0.5f ? 5.f : -5.f, -S * 15.f) * U, Thin, 2.2f * U); }   // le spine
					Was = P;
				}
			}
		}
		else
		{
			// SEGUACI: due tasche in basso agli angoli e una barra spezzata in alto
			const FLinearColor Bg = Dark(0).CopyWithNewOpacity(0.5f), Line = C.CopyWithNewOpacity(0.75f);
			for (const float S : { -1.f, 1.f })
			{
				const float X0 = S < 0.f ? 0.f : SW, D = -S;
				const FVector2D A(X0, SH - 118.f * U), B(X0 + D * 520.f * U, SH - 118.f * U), E(X0 + D * 580.f * U, SH - 58.f * U), G(X0 + D * 580.f * U, SH), H(X0, SH);
				I.Quad(A, B, E, G, Bg);
				I.Tri(A, G, H, Bg, Bg, Bg);
				I.Poly({ A, B, E, G }, Line, 1.8f * U);
				I.Soft(FVector2D(X0 + D * 30.f * U, SH - 113.f * U), FVector2D(X0 + D * 130.f * U, SH - 113.f * U), Line, 4.f * U);
				const float M = SW * 0.5f + S * 360.f * U;
				I.Poly({ FVector2D(M, 62.f * U), FVector2D(M + S * 44.f * U, 18.f * U), FVector2D(X0, 18.f * U) }, Line, 1.6f * U);
				I.Soft(FVector2D(M + S * 70.f * U, 23.f * U), FVector2D(M + S * 170.f * U, 23.f * U), Line, 4.f * U);
			}
		}
	}
}
