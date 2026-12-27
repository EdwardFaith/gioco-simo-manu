// EYE IN THE SKY - (Claude di Simo) LA RUOTA DEI VEICOLI (tieni T): sette spicchi attorno al mirino, disegnati con lo stile della fazione.
// Seguaci: lamiere dritte coi bulloni. Fedeli: rosone sottile col filo d'oro. Fnord: petali di guscio con le spine.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVehicleCall.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArt.h"
#include "Engine/Canvas.h"

void AEyeTerraHUD::DrawCarWheel(AEyeSurvivor* P)
{
	const int32 F = P->GetFaction(), Pick = P->GetCarPick();
	const FVector2D O(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const float R0 = 165.f * U, R1 = 385.f * U, Step = 360.f / EyeCall::Num;
	const FLinearColor C = EyeArt::Main(F), White(0.94f, 0.93f, 0.9f), Grey(0.5f, 0.5f, 0.5f);
	const FLinearColor Gold = F == 1 ? FLinearColor(1.f, 0.72f, 0.25f) : C;
	const float Wait = P->GetCarWait();
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.38f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
	EyeArt::FInk I;
	I.T.Reserve(3000);
	auto Dir = [](float Deg) { const float A = FMath::DegreesToRadians(Deg); return FVector2D(FMath::Sin(A), -FMath::Cos(A)); };
	I.Disc(O, R0 * 0.94f, R0 * 0.94f, EyeArt::Dark(F).CopyWithNewOpacity(0.86f), EyeArt::Dark(F).CopyWithNewOpacity(0.86f), F == 0 ? EyeCall::Num : 36);
	for (int32 r = 0; r < EyeCall::Num; ++r)
	{
		const bool bOn = Pick == r;
		const float Mid = r * Step, Half = Step * 0.5f - (F == 1 ? 1.f : 1.6f), Push = bOn ? 14.f * U : 0.f;
		const FLinearColor Fill = (bOn ? EyeArt::Deep(F) * 1.5f : EyeArt::Dark(F)).CopyWithNewOpacity(bOn ? 0.95f : 0.8f);
		const int32 N = F == 0 ? 1 : 12;
		auto Edge = [&](float K, bool bOut)
		{
			// K da -1 a 1 lungo lo spicchio
			float R = bOut ? R1 + Push : R0 + Push * 0.4f;
			if (F == 2 && bOut) { R += 26.f * U * (FMath::Sqrt(FMath::Max(0.f, 1.f - K * K)) - 0.6f); }
			return O + Dir(Mid + K * Half) * R;
		};
		for (int32 i = 0; i < N; ++i)
		{
			const float A = -1.f + 2.f * i / N, B = -1.f + 2.f * (i + 1) / N;
			I.Quad(Edge(A, false), Edge(A, true), Edge(B, true), Edge(B, false), Fill);
			I.Soft(Edge(A, true), Edge(B, true), (bOn ? Gold : C).CopyWithNewOpacity(bOn ? 1.f : 0.55f), (bOn ? 3.5f : 1.8f) * U);
			if (F != 2) { I.Soft(Edge(A, false), Edge(B, false), C.CopyWithNewOpacity(0.4f), 1.4f * U); }
			if (F == 1) { const float In = 12.f * U; I.Soft(Edge(A, true) - Dir(Mid + A * Half) * In, Edge(B, true) - Dir(Mid + B * Half) * In, Gold.CopyWithNewOpacity(0.45f), 1.2f * U); }
		}
		I.Soft(Edge(-1.f, false), Edge(-1.f, true), C.CopyWithNewOpacity(0.35f), 1.3f * U);
		I.Soft(Edge(1.f, false), Edge(1.f, true), C.CopyWithNewOpacity(0.35f), 1.3f * U);
		if (F == 0) { for (const float K : { -0.86f, 0.86f }) { const FVector2D B = O + Dir(Mid + K * Half) * (R1 - 22.f * U + Push); I.Disc(B, 4.f * U, 4.f * U, C.CopyWithNewOpacity(0.7f), C.CopyWithNewOpacity(0.7f), 6); } }
		if (F == 1) { I.Ring(O + Dir(Mid + Step * 0.5f) * (R1 + 6.f * U), 5.f * U, 5.f * U, Gold.CopyWithNewOpacity(0.8f), 1.5f * U, 12); }
		if (F == 2) { const FVector2D T = Dir(Mid), Sd(-T.Y, T.X); const FVector2D B = Edge(0.f, true); I.Tri(B - Sd * 7.f * U, B + T * 22.f * U, B + Sd * 7.f * U, C, C, C); }
		const FVector2D At = O + Dir(Mid) * ((R0 + R1) * 0.5f + Push);
		EyeArt::Glyph(I, EyeCall::Icon(r), At - FVector2D(0.f, 20.f * U), 4.4f * U, bOn ? White : C, 3.2f * U);
	}
	// quanto manca alla prossima chiamata
	if (Wait > 0.f) { I.Arc(O, R0 * 0.86f, -90.f, -90.f + 360.f * (1.f - Wait / EyeCall::Wait), Gold, 6.f * U); }
	const EyeCall::FInfo Sel = EyeCall::Info(F, FMath::Max(0, Pick));
	if (Pick >= 0)
	{
		// velocita' e corazza vere
		const float X = O.X - 100.f * U, W = 200.f * U;
		const float V[2] = { FMath::Clamp(Sel.Kmh / 151.f, 0.05f, 1.f), FMath::Clamp(FMath::Sqrt(Sel.Life / 10000.f), 0.05f, 1.f) };
		for (int32 k = 0; k < 2; ++k)
		{
			const float Y = O.Y + (14.f + k * 56.f) * U;
			I.Quad(FVector2D(X, Y), FVector2D(X + W, Y), FVector2D(X + W, Y + 9.f * U), FVector2D(X, Y + 9.f * U), FLinearColor(1.f, 1.f, 1.f, 0.12f));
			I.Quad(FVector2D(X, Y), FVector2D(X + W * V[k], Y), FVector2D(X + W * V[k], Y + 9.f * U), FVector2D(X, Y + 9.f * U), Gold);
		}
	}
	I.Flush(Canvas);
	for (int32 r = 0; r < EyeCall::Num; ++r)
	{
		const FVector2D At = O + Dir(r * Step) * ((R0 + R1) * 0.5f + (Pick == r ? 14.f * U : 0.f));
		Text(EyeCall::RoleName(r), At.X, At.Y + 34.f * U, Pick == r ? White : FLinearColor(0.82f, 0.82f, 0.8f), 0.62f * U, true);
	}
	if (Pick < 0)
	{
		Text(TEXT("CHIAMA UN MEZZO"), O.X, O.Y - 34.f * U, White, 0.72f * U, true);
		Text(TEXT("MUOVI IL MOUSE E LASCIA T"), O.X, O.Y + 9.f * U, Grey, 0.5f * U, true);
	}
	else
	{
		Text(FString::Printf(TEXT("%d POSTI"), Sel.Seats), O.X, O.Y - 66.f * U, White, 0.72f * U, true);
		Text(FString::Printf(TEXT("VELOCITA' %.0f km/h"), Sel.Kmh), O.X, O.Y - 22.f * U, White, 0.54f * U, true);
		Text(TEXT("CORAZZA"), O.X, O.Y + 34.f * U, White, 0.54f * U, true);
		Text(Sel.Name, O.X, O.Y - R1 - 96.f * U, Gold, 1.15f * U, true);
		if (EyeCall::IsSea(Pick)) { Text(TEXT("SOLO VICINO ALL'ACQUA"), O.X, O.Y - R1 - 46.f * U, White, 0.6f * U, true); }
	}
	if (Wait > 0.f) { Text(FString::Printf(TEXT("PRONTO FRA %.0f S"), FMath::CeilToFloat(Wait)), O.X, O.Y + 98.f * U, Gold, 0.56f * U, true); }
}
