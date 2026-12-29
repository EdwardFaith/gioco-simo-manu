// EYE IN THE SKY - TERRA: l'HUD e i menu (disegnati a mano sul Canvas).
//
// In gioco: bussola (nemici, obiettivo, letto, cantiere, relitto), vita /
// l'ora, il bioma, l'arma, il potere, le parole del ragno e
// l'obiettivo, il segnalino a schermo, cosa puoi usare (F), l'Occhio che
// vede attraverso i muri, il mirino del fucile di precisione, il bagliore.
// Menu (mouse): lo zaino del ragno (ZAINO / FABBRICA / POTERI / COSTRUISCI),
// il mercante (compra / vendi), la mappa dei luoghi conosciuti.
#include "Terra/EyeTraining.h"
#include "Terra/EyeBleeding.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyePad.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeRoad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeMissions.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFriend.h"
#include "Terra/EyeFriendList.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Space/EyeSpaceHazards.h"
#include "Terra/EyePlanetMap.h"
#include "Terra/EyeFactionTrip.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeSkyWar.h"
#include "Camera/PlayerCameraManager.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeWar.h"
#include "Terra/EyePosts.h"
#include "Terra/EyePrizes.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeSpaceStation.h"

using namespace EyeTerra;

namespace
{
	// POTENZIAMENTI: il rango in stelline (vuoto al rango 0)
	const TCHAR* RankTag(int32 R) { static const TCHAR* T[4] = { TEXT(""), TEXT("I"), TEXT("II"), TEXT("III") }; return T[FMath::Clamp(R, 0, 3)]; }
}
namespace
{
	const FLinearColor CBone(0.9f, 0.945f, 0.96f);
	const FLinearColor CBlood(0.75f, 0.05f, 0.03f);
	const FLinearColor CDim(0.54f, 0.67f, 0.72f, 0.94f);
	const FLinearColor CGold(1.f, 0.78f, 0.25f);
	const FLinearColor CSpiderRed(1.f, 0.3f, 0.2f);
	const FLinearColor CPanel(0.03f, 0.025f, 0.02f, 0.96f);   // (Claude di Simo) quasi pieno: il gioco sotto non disturba la lettura

	FLinearColor PlaceColor(EPlace T)
	{
		switch (T)
		{
		case EPlace::BanditOutpost: return FLinearColor(1.f, 0.55f, 0.15f);
		case EPlace::BanditFort: return FLinearColor(1.f, 0.15f, 0.1f);
		case EPlace::CivilOutpost: return FLinearColor(0.35f, 1.f, 0.4f);
		case EPlace::CelestialBase: return FLinearColor(0.85f, 0.9f, 1.f);
		case EPlace::Metro: return FLinearColor(0.4f, 0.7f, 1.f);
		case EPlace::Bunker: return FLinearColor(0.3f, 1.f, 0.75f);
		case EPlace::Skyscraper: return FLinearColor(0.75f, 0.72f, 0.65f);
		case EPlace::Monolith: return FLinearColor(0.75f, 0.2f, 1.f);
		case EPlace::Front: return FLinearColor(0.95f, 0.35f, 0.2f);
		case EPlace::WarBase: return FLinearColor(0.9f, 0.9f, 0.9f);
		case EPlace::MoonBase: return FLinearColor(1.f, 0.85f, 0.4f);
		case EPlace::Prize: return FLinearColor(1.f, 0.55f, 0.1f);
		default: return FLinearColor::White;
		}
	}

	FLinearColor BiomeColor(EBiome B)
	{
		switch (B)
		{
		case EBiome::City: return FLinearColor(0.32f, 0.3f, 0.28f);
		case EBiome::EyeForest: return FLinearColor(0.16f, 0.22f, 0.1f);
		case EBiome::Fungal: return FLinearColor(0.3f, 0.16f, 0.3f);
		case EBiome::Crater: return FLinearColor(0.25f, 0.18f, 0.12f);
		case EBiome::Ashlands: return FLinearColor(0.28f, 0.26f, 0.2f);
		case EBiome::Mountains: return FLinearColor(0.38f, 0.36f, 0.34f);
		case EBiome::Shore: return FLinearColor(0.45f, 0.4f, 0.28f);
		case EBiome::FleshSwamp: return FLinearColor(0.35f, 0.12f, 0.12f);
		case EBiome::GlassDesert: return FLinearColor(0.5f, 0.48f, 0.4f);
		case EBiome::Winter: return FLinearColor(0.6f, 0.63f, 0.68f);
		case EBiome::Sea: return FLinearColor(0.05f, 0.11f, 0.18f);
		case EBiome::Industrial: return FLinearColor(0.42f, 0.33f, 0.12f);
		default: return FLinearColor(0.2f, 0.2f, 0.2f);
		}
	}

	const TCHAR* PlaceLetter(EPlace T)
	{
		switch (T)
		{
		case EPlace::BanditOutpost: return TEXT("B");
		case EPlace::BanditFort: return TEXT("X");
		case EPlace::CivilOutpost: return TEXT("S");
		case EPlace::CelestialBase: return TEXT("+");
		case EPlace::Metro: return TEXT("M");
		case EPlace::Bunker: return TEXT("H");
		case EPlace::Skyscraper: return TEXT("T");
		case EPlace::Monolith: return TEXT("O");
		case EPlace::Front: return TEXT("F");
		case EPlace::WarBase: return TEXT("B");
		case EPlace::MoonBase: return TEXT("L");
		case EPlace::Prize: return TEXT("!");
		default: return TEXT("?");
		}
	}
}

namespace
{
	// (Claude di Simo) LE ICONE DELL'HUD: forme semplici disegnate a righe (niente immagini). Coordinate dell'icona 0..1.
	enum class EIco : uint8 { Heart, Medkit, Tooth, Pack, Shield, Hull, Bolt, Ammo, Grenade, Clock, Star, Target };
	bool IcoTri(float X, float Y, float AX, float AY, float BX, float BY, float CX, float CY)
	{
		const float D1 = (X - BX) * (AY - BY) - (AX - BX) * (Y - BY);
		const float D2 = (X - CX) * (BY - CY) - (BX - CX) * (Y - CY);
		const float D3 = (X - AX) * (CY - AY) - (CX - AX) * (Y - AY);
		const bool bNeg = D1 < 0.f || D2 < 0.f || D3 < 0.f, bPos = D1 > 0.f || D2 > 0.f || D3 > 0.f;
		return !(bNeg && bPos);
	}
	bool IcoCirc(float X, float Y, float CX, float CY, float R) { return FMath::Square(X - CX) + FMath::Square(Y - CY) <= R * R; }
	bool IcoBox(float X, float Y, float X0, float Y0, float X1, float Y1) { return X >= X0 && X <= X1 && Y >= Y0 && Y <= Y1; }
	bool IcoInside(EIco K, float X, float Y)
	{
		const float D = FMath::Sqrt(FMath::Square(X - 0.5f) + FMath::Square(Y - 0.5f));
		switch (K)
		{
		case EIco::Heart: { const float HX = (X - 0.5f) * 2.6f, HY = (0.55f - Y) * 2.6f; const float A = HX * HX + HY * HY - 1.f; return A * A * A - HX * HX * HY * HY * HY <= 0.f; }
		case EIco::Medkit: return IcoBox(X, Y, 0.06f, 0.16f, 0.94f, 0.86f) && !((FMath::Abs(X - 0.5f) < 0.09f && FMath::Abs(Y - 0.51f) < 0.25f) || (FMath::Abs(Y - 0.51f) < 0.09f && FMath::Abs(X - 0.5f) < 0.25f));
		case EIco::Tooth: { const float Root = 0.14f * (1.f - (Y - 0.5f) / 0.5f); return (IcoBox(X, Y, 0.14f, 0.1f, 0.86f, 0.55f) && !(Y < 0.2f && FMath::Abs(X - 0.5f) < 0.07f)) || (Y >= 0.5f && Y < 0.96f && (FMath::Abs(X - 0.31f) < Root || FMath::Abs(X - 0.69f) < Root)); }
		case EIco::Pack: return (IcoBox(X, Y, 0.16f, 0.26f, 0.84f, 0.96f) && !IcoBox(X, Y, 0.3f, 0.58f, 0.7f, 0.63f)) || (IcoBox(X, Y, 0.33f, 0.06f, 0.67f, 0.26f) && !IcoBox(X, Y, 0.43f, 0.14f, 0.57f, 0.26f));
		case EIco::Shield: return Y >= 0.06f && Y <= 0.96f && FMath::Abs(X - 0.5f) <= (Y < 0.5f ? 0.42f : 0.42f * (0.96f - Y) / 0.46f);
		case EIco::Hull: return IcoTri(X, Y, 0.5f, 0.04f, 0.08f, 0.92f, 0.92f, 0.92f) && !IcoTri(X, Y, 0.5f, 0.62f, 0.32f, 0.94f, 0.68f, 0.94f);
		case EIco::Bolt: return IcoTri(X, Y, 0.64f, 0.02f, 0.18f, 0.58f, 0.56f, 0.54f) || IcoTri(X, Y, 0.44f, 0.44f, 0.84f, 0.42f, 0.34f, 0.98f);
		case EIco::Ammo: return (IcoBox(X, Y, 0.34f, 0.38f, 0.66f, 0.96f) && !IcoBox(X, Y, 0.34f, 0.78f, 0.66f, 0.82f)) || (Y < 0.38f && FMath::Square((X - 0.5f) / 0.16f) + FMath::Square((Y - 0.38f) / 0.34f) <= 1.f);
		case EIco::Grenade: return IcoCirc(X, Y, 0.5f, 0.62f, 0.33f) || IcoBox(X, Y, 0.4f, 0.12f, 0.6f, 0.32f) || IcoBox(X, Y, 0.55f, 0.14f, 0.86f, 0.2f);
		case EIco::Clock: return (D > 0.34f && D < 0.47f) || (FMath::Abs(X - 0.5f) < 0.05f && Y > 0.22f && Y < 0.54f) || (FMath::Abs(Y - 0.5f) < 0.05f && X > 0.46f && X < 0.72f);
		case EIco::Star:
		{
			const float A = FMath::Atan2(X - 0.5f, 0.54f - Y);
			const float Kk = 2.f * PI / 5.f;
			const float F = FMath::Fmod(A + 10.f * PI + Kk * 0.5f, Kk) / Kk;   // 0.5 = punta
			return FMath::Sqrt(FMath::Square(X - 0.5f) + FMath::Square(Y - 0.54f)) <= FMath::Lerp(0.2f, 0.5f, 1.f - FMath::Abs(F - 0.5f) * 2.f);
		}
		case EIco::Target: return (D > 0.3f && D < 0.44f) || D < 0.12f || (FMath::Abs(X - 0.5f) < 0.045f && (Y < 0.2f || Y > 0.8f)) || (FMath::Abs(Y - 0.5f) < 0.045f && (X < 0.2f || X > 0.8f));
		default: return false;
		}
	}
	/** Disegna l'icona K nel quadrato (X, Y, S), con l'ombra scura sotto. */
	void DrawIco(UCanvas* Cv, EIco K, float X, float Y, float S, const FLinearColor& C)
	{
		const int32 N = FMath::Clamp(FMath::RoundToInt(S), 8, 64);
		const float Px = S / N;
		// (Claude di Simo) la forma si calcola una volta per grandezza (prima a ogni fotogramma, punto per punto) e si disegna in un colpo solo
		static TMap<int32, TArray<FIntVector4>> Shapes;   // colonna, riga, larghezza, altezza
		TArray<FIntVector4>* Shape = Shapes.Find((int32)K * 100 + N);
		if (!Shape)
		{
			Shape = &Shapes.Add((int32)K * 100 + N);
			for (int32 R = 0; R < N; ++R)
			{
				int32 Start = -1;
				for (int32 Cc = 0; Cc <= N; ++Cc)
				{
					const bool bIn = Cc < N && IcoInside(K, (Cc + 0.5f) / N, (R + 0.5f) / N);
					if (bIn && Start < 0) { Start = Cc; }
					else if (!bIn && Start >= 0)
					{
						FIntVector4* Up = Shape->FindByPredicate([&](const FIntVector4& Q) { return Q.X == Start && Q.Z == Cc - Start && Q.Y + Q.W == R; });
						if (Up) { ++Up->W; } else { Shape->Add(FIntVector4(Start, R, Cc - Start, 1)); }
						Start = -1;
					}
				}
			}
		}
		if (Shape->IsEmpty() || !Cv) { return; }
		TArray<FCanvasUVTri> Tris;
		Tris.Reserve(Shape->Num() * 4);
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const FLinearColor Col = Pass == 0 ? FLinearColor(0.f, 0.f, 0.f, 0.65f * C.A) : C;
			const float Off = Pass == 0 ? FMath::Max(1.f, S * 0.07f) : 0.f;
			for (const FIntVector4& Q : *Shape)
			{
				const FVector2D A(X + Off + Q.X * Px, Y + Off + Q.Y * Px), B = A + FVector2D(Q.Z * Px, Q.W * Px);
				FCanvasUVTri T;
				T.V0_Color = T.V1_Color = T.V2_Color = Col;
				T.V0_UV = T.V1_UV = T.V2_UV = FVector2D::ZeroVector;
				T.V0_Pos = A; T.V1_Pos = FVector2D(B.X, A.Y); T.V2_Pos = B; Tris.Add(T);
				T.V1_Pos = B; T.V2_Pos = FVector2D(A.X, B.Y); Tris.Add(T);
			}
		}
		FCanvasTriangleItem Item(Tris, GWhiteTexture);
		Item.BlendMode = SE_BLEND_Translucent;
		Cv->DrawItem(Item);
	}
}

// ======================================================================
// Strumenti
// ======================================================================
void AEyeTerraHUD::Text(const FString& S, float X, float Y, const FLinearColor& C, float Scale, bool bCenter)
{
	UFont* Font = GEngine->GetLargeFont();
	Scale *= 1.75f;   // (Claude di Simo) prima 1.6: scritte un po' piu' grandi in tutti i menu
	float W = 0.f, H = 0.f;
	if (bCenter)
	{
		GetTextSize(S, W, H, Font, Scale);
		X -= W * 0.5f;
	}
	DrawText(S, FLinearColor(0.f, 0.f, 0.f, C.A * 0.8f), X + 2.f * Scale, Y + 2.f * Scale, Font, Scale);
	DrawText(S, C, X, Y, Font, Scale);
}

float AEyeTerraHUD::TextWidth(const FString& S, float Scale)
{
	float W = 0.f, H = 0.f;
	GetTextSize(S, W, H, GEngine->GetLargeFont(), Scale * 1.75f);
	return W;
}

bool AEyeTerraHUD::Button(float X, float Y, float W, float H, const FString& Label, bool bEnabled, const FLinearColor& Accent)
{
	// (Claude di Simo) PULSANTI CHIARI: quelli che si possono premere sono PIENI del loro colore (col bordo), sotto il
	// mouse si accendono; quelli spenti sono scuri, senza bordo, con la scritta del perche' (es. "MANCANO 3 ROTTAMI")
	const bool bHover = MouseX >= X && MouseX <= X + W && MouseY >= Y && MouseY <= Y + H;
	if (bEnabled)
	{
		// (Claude di Manu) i colori chiari restano pieni: la scritta scura sopra si legge bene
		const float Full = Accent.GetLuminance() * 0.42f > 0.17f ? (bHover ? 1.f : 0.74f) : (bHover ? 0.75f : 0.42f);
		const FLinearColor Fill = Accent * FLinearColor(Full, Full, Full, 1.f);
		{
			const AEyeSurvivor* Who = Cast<AEyeSurvivor>(GetOwningPawn());
			EyeArt::FInk I;
			EyeArt::FrameIn(I, Who ? Who->GetFaction() : 0, X, Y, W, H, U, Fill, Accent, (bHover ? 3.f : 1.8f) * U);   // la forma della tua fazione
			I.Flush(Canvas);
		}
		// su un colore chiaro (oro, azzurro) la scritta e' scura e senza ombra: si legge
		if (Fill.GetLuminance() > 0.17f)
		{
			float LW = 0.f, LH = 0.f;
			UFont* Font = GEngine->GetLargeFont();
			const float Sc = 0.62f * U * 1.75f;
			GetTextSize(Label, LW, LH, Font, Sc);
			DrawText(Label, FLinearColor(0.012f, 0.01f, 0.008f), X + (W - LW) * 0.5f, Y + H * 0.5f - 12.f * U, Font, Sc);
		}
		else { Text(Label, X + W * 0.5f, Y + H * 0.5f - 12.f * U, FLinearColor::White, 0.62f * U, true); }
	}
	else
	{
		DrawRect(FLinearColor(0.05f, 0.045f, 0.04f, 0.95f), X, Y, W, H);
		Text(Label, X + W * 0.5f, Y + H * 0.5f - 10.f * U, FLinearColor(0.62f, 0.56f, 0.48f, 0.9f), 0.5f * U, true);
	}
	return bEnabled && bHover && bClick;
}

float AEyeTerraHUD::CostLine(const EyeItems::FInventory& Inv, const TArray<EyeItems::FStack>& Cost, float X, float Y, float Scale)
{
	const float X0 = X;
	for (const EyeItems::FStack& S : Cost)
	{
		const int32 Have = Inv.Get(S.Item);
		const bool bOk = Have >= S.Count;
		const FString Name = EyeItems::Info(S.Item).Name;
		const FString Num = FString::Printf(TEXT(" %d/%d"), FMath::Min(Have, 999), S.Count);
		DrawRect(EyeItems::Info(S.Item).Color, X, Y + 5.f * Scale, 12.f * Scale, 12.f * Scale);   // il quadratino del colore della roba
		X += 18.f * Scale;
		Text(Name, X, Y, bOk ? CBone : FLinearColor(1.f, 0.45f, 0.38f), Scale);
		X += TextWidth(Name, Scale);
		Text(Num, X, Y, bOk ? FLinearColor(0.45f, 1.f, 0.5f) : FLinearColor(1.f, 0.35f, 0.3f), Scale);
		X += TextWidth(Num, Scale) + 22.f * Scale;
	}
	return X - X0;
}

float AEyeTerraHUD::KeyCap(const FString& Key0, float X, float Y, float Scale)
{
	// (Claude di Simo) col controller in mano si legge il suo pulsante
	const FString Pad = EyePad::Label(Key0);
	const FString& Key = Pad.IsEmpty() ? Key0 : Pad;
	const float TW = TextWidth(Key, Scale);
	const float W = FMath::Max(TW + 20.f * Scale, 40.f * Scale), H = 38.f * Scale;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X + 2.f * Scale, Y + 3.f * Scale, W, H);
	const AEyeSurvivor* Who = Cast<AEyeSurvivor>(GetOwningPawn());
	const FLinearColor Cap = EyeArt::Main(Who ? Who->GetFaction() : 0);
	DrawRect(Cap, X, Y, W, H);
	DrawRect(Cap * FLinearColor(0.3f, 0.3f, 0.3f, 1.f), X, Y + H - 4.f * Scale, W, 4.f * Scale);
	UFont* Font = GEngine->GetLargeFont();
	DrawText(Key, FLinearColor(0.08f, 0.06f, 0.05f), X + (W - TW) * 0.5f, Y + 3.f * Scale, Font, Scale * 1.75f);
	return W;
}

void AEyeTerraHUD::KeyHints(const TArray<TPair<FString, FString>>& Hints, float CX, float Y, float Scale)
{
	float Total = 0.f;
	for (const TPair<FString, FString>& H : Hints) { const FString Pad = EyePad::Label(H.Key); Total += FMath::Max(TextWidth(Pad.IsEmpty() ? H.Key : Pad, Scale) + 20.f * Scale, 40.f * Scale) + 8.f * Scale + TextWidth(H.Value, Scale) + 30.f * Scale; }
	if (Total <= 0.f) { return; }
	// (Astra) mai piu' larghi dello schermo: la riga si stringe, e resta dentro i bordi
	const float Room = FMath::Min(1.9f * FMath::Min(CX, float(Canvas->ClipX) - CX), float(Canvas->ClipX) - 36.f * U);
	if (Room > 0.f && Total > Room) { Scale *= Room / Total; Total = Room; }
	float X = FMath::Clamp(CX - Total * 0.5f, 14.f * U, FMath::Max(14.f * U, float(Canvas->ClipX) - Total - 12.f * U));
	DrawRect(FLinearColor(0.008f, 0.012f, 0.016f, 0.5f), X - 12.f * Scale, Y - 8.f * Scale, Total + 4.f * Scale, 54.f * Scale);
	for (const TPair<FString, FString>& H : Hints)
	{
		X += KeyCap(H.Key, X, Y, Scale) + 8.f * Scale;
		Text(H.Value, X, Y + 5.f * Scale, CBone, Scale);
		X += TextWidth(H.Value, Scale) + 30.f * Scale;
	}
}

// GRAFICHE DEI POTERI (Claude di Simo): ogni potere ha il suo riquadro disegnato e animato.
// Tutto fatto a rettangoli e linee dentro il riquadro: niente immagini, niente asset nuovi.
void AEyeTerraHUD::PowerFrame(int32 Pw, float X, float Y, float W, float H, bool bHot, float Alpha)
{
	const float T = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.f;
	const FLinearColor PC = EyeItems::PowerColor(Pw);
	const float Hot = bHot ? 1.f : 0.8f;
	const float Glow = 0.5f + 0.5f * FMath::Sin(T * 2.6f + Pw);   // il respiro del riquadro
	auto Rnd = [](float S) { return FMath::Frac(FMath::Sin(S * 12.9898f + 78.233f) * 43758.5453f); };
	auto Col = [Alpha](float R, float G, float B, float A) { return FLinearColor(R, G, B, FMath::Clamp(A * Alpha, 0.f, 1.f)); };
	auto Box = [this, X, Y, W, H](float BX, float BY, float BW, float BH, const FLinearColor& C)
	{
		// rettangolo tagliato al riquadro
		const float X0 = FMath::Max(BX, X), Y0 = FMath::Max(BY, Y), X1 = FMath::Min(BX + BW, X + W), Y1 = FMath::Min(BY + BH, Y + H);
		if (X1 > X0 && Y1 > Y0) { DrawRect(C, X0, Y0, X1 - X0, Y1 - Y0); }
	};
	auto Ln = [this, X, Y, W, H](float AX, float AY, float BX, float BY, const FLinearColor& C, float Th)
	{
		// DrawLine non rispetta la trasparenza: una linea del Canvas in modo traslucido
		FCanvasLineItem Li(FVector2D(FMath::Clamp(AX, X, X + W), FMath::Clamp(AY, Y, Y + H)), FVector2D(FMath::Clamp(BX, X, X + W), FMath::Clamp(BY, Y, Y + H)));
		Li.SetColor(C);
		Li.LineThickness = Th;
		Li.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Li);
	};
	const float CX = X + W * 0.5f, CY = Y + H * 0.5f;
	// il fondo: il colore del potere scurito
	DrawRect(Col(PC.R * (0.16f + 0.08f * Glow) + 0.02f, PC.G * (0.16f + 0.08f * Glow) + 0.02f, PC.B * (0.16f + 0.08f * Glow) + 0.03f, 0.92f), X, Y, W, H);
	DrawRect(Col(PC.R, PC.G, PC.B, (0.10f + 0.12f * Glow) * Hot), X, Y + H * 0.55f, W, H * 0.45f);   // una luce dal basso
	switch (Pw)
	{
	case EyeItems::P_Eye:   // un occhio che guarda in giro, e la riga dello scanner
	{
		const float EW = FMath::Min(W * 0.32f, H * 0.9f), EH = H * 0.32f;
		FVector2D Prev(CX - EW, CY);
		for (int32 i = 1; i <= 16; ++i)
		{
			const float A = i / 16.f * 2.f * UE_PI;
			const FVector2D Pt(CX - FMath::Cos(A) * EW, CY - FMath::Sin(A) * EH);
			Ln(Prev.X, Prev.Y, Pt.X, Pt.Y, Col(PC.R, PC.G, PC.B, 0.7f * Hot), 2.f);
			Prev = Pt;
		}
		const float Look = FMath::Sin(T * 1.7f) * FMath::Cos(T * 0.6f) * EW * 0.45f;
		Box(CX + Look - EH * 0.45f, CY - EH * 0.45f, EH * 0.9f, EH * 0.9f, Col(PC.R, PC.G, PC.B, 0.85f * Hot));
		Box(CX + Look - EH * 0.2f, CY - EH * 0.2f, EH * 0.4f, EH * 0.4f, Col(0.f, 0.f, 0.f, 0.8f));
		const float SY = Y + FMath::Frac(T * 0.8f) * H;
		Box(X, SY, W, 2.f, Col(PC.R, PC.G, PC.B, 0.85f * Hot));
		Box(X, SY - 6.f, W, 6.f, Col(PC.R, PC.G, PC.B, 0.2f * Hot));
		break;
	}
	case EyeItems::P_Blink:   // strisce di luce che scappano verso destra
		for (int32 i = 0; i < 18; ++i)
		{
			const float Sp =  1.2f + Rnd(i) * 1.6f;
			const float LX = X + FMath::Frac(T * Sp + Rnd(i + 20.f)) * (W + 80.f) - 60.f;
			const float LY = Y + (0.1f + 0.8f * Rnd(i + 40.f)) * H;
			Ln(LX, LY, LX + 30.f + 40.f * Rnd(i + 3.f), LY, Col(0.85f, 0.97f, 1.f, (0.45f + 0.5f * Rnd(i + 9.f)) * Hot), 1.5f + Rnd(i + 7.f) * 2.f);
		}
		break;
	case EyeItems::P_Stop:   // un orologio dietro, la lancetta lenta, le tacche sul bordo
	{
		const float R = H * 0.42f, OX = X + W - R - 8.f;
		for (int32 i = 0; i < 12; ++i)
		{
			const float A = i / 12.f * 2.f * UE_PI;
			Ln(OX + FMath::Sin(A) * R * 0.8f, CY - FMath::Cos(A) * R * 0.8f, OX + FMath::Sin(A) * R, CY - FMath::Cos(A) * R, Col(PC.R, PC.G, PC.B, 0.8f * Hot), 2.f);
		}
		const float AH = T * 0.5f, AM = T * 3.2f;
		Ln(OX, CY, OX + FMath::Sin(AH) * R * 0.5f, CY - FMath::Cos(AH) * R * 0.5f, Col(PC.R, PC.G, PC.B, 0.95f * Hot), 3.f);
		Ln(OX, CY, OX + FMath::Sin(AM) * R * 0.85f, CY - FMath::Cos(AM) * R * 0.85f, Col(1.f, 1.f, 1.f, 0.8f * Hot), 1.5f);
		// la sabbia: granelli che cadono piano piano a sinistra
		for (int32 i = 0; i < 20; ++i) { Box(X + 6.f + i * 7.f, Y + FMath::Frac(T * 0.3f + Rnd(i)) * H, 3.f, 3.f, Col(PC.R, PC.G, PC.B, 0.75f * Hot)); }
		break;
	}
	case EyeItems::P_Hack:   // pioggia di codice verde
		for (int32 c = 0; c * 9.f < W; ++c)
		{
			const float Sp = 0.9f + Rnd(c) * 1.4f;
			const float Head = FMath::Frac(T * Sp + Rnd(c + 50.f)) * (H + 40.f) - 20.f;
			for (int32 k = 0; k < 6; ++k)
			{
				const float A = (1.f - k / 6.f) * (Rnd(c * 7.f + k + FMath::FloorToFloat(T * 8.f)) > 0.3f ? 1.f : 0.3f);
				Box(X + c * 9.f + 2.f, Head - k * 6.f, 4.f, 4.f, Col(k == 0 ? 0.8f : 0.3f, 1.f, k == 0 ? 0.85f : 0.45f, A * 0.8f * Hot));
			}
		}
		break;
	case EyeItems::P_Bolt:   // fulmini che cambiano forma a scatti
	{
		const float Seed = FMath::FloorToFloat(T * 15.f);
		const bool bFlash = Rnd(Seed + 3.f) > 0.55f;
		if (bFlash) { DrawRect(Col(0.7f, 0.85f, 1.f, 0.25f * Hot), X, Y, W, H); }
		for (int32 b = 0; b < 3; ++b)
		{
			float PX = X + (0.15f + 0.6f * Rnd(Seed + b * 11.f)) * W, PY = Y;
			const int32 Seg = 6;
			for (int32 s = 0; s < Seg; ++s)
			{
				const float NX = PX + (Rnd(Seed + b * 31.f + s) - 0.5f) * H * 0.7f, NY = PY + H / Seg;
				Ln(PX, PY, NX, NY, Col(0.8f, 0.93f, 1.f, (bFlash ? 1.f : 0.75f) * Hot), b == 0 ? 3.f : 1.5f);
				PX = NX; PY = NY;
			}
		}
		break;
	}
	case EyeItems::P_Fire:   // FIAMME: lingue che salgono dal basso, scintille
	{
		const int32 N = FMath::Max(8, FMath::RoundToInt(W / 7.f));
		const float CW = W / N;
		for (int32 i = 0; i < N; ++i)
		{
			const float Fl = 0.45f + 0.3f * FMath::Sin(T * (9.f + Rnd(i) * 6.f) + i * 1.7f) + 0.2f * Rnd(i + FMath::FloorToFloat(T * 12.f) * 0.01f);
			const float FH = H * FMath::Clamp(Fl, 0.15f, 0.85f) * (bHot ? 1.f : 0.75f);
			Box(X + i * CW, Y + H - FH, CW + 1.f, FH, Col(1.f, 0.2f, 0.03f, 0.8f));
			Box(X + i * CW + CW * 0.15f, Y + H - FH * 0.65f, CW * 0.7f, FH * 0.65f, Col(1.f, 0.6f, 0.08f, 0.85f));
			Box(X + i * CW + CW * 0.3f, Y + H - FH * 0.3f, CW * 0.4f, FH * 0.3f, Col(1.f, 0.95f, 0.5f, 0.9f));
		}
		for (int32 s = 0; s < 22; ++s)   // scintille
		{
			const float Life = FMath::Frac(T * (1.1f + Rnd(s) * 0.9f) + Rnd(s + 9.f));
			Box(X + Rnd(s + 4.f) * W + FMath::Sin(T * 3.f + s) * 4.f, Y + H - Life * H * 1.1f, 3.f, 3.f, Col(1.f, 0.85f, 0.35f, (1.f - Life) * Hot));
		}
		Box(X, Y, W, 3.f, Col(1.f, 0.5f, 0.05f, (0.6f + 0.4f * Glow) * Hot));   // il bordo arroventato
		break;
	}
	case EyeItems::P_Push:   // onde che si allargano da sinistra
		for (int32 k = 0; k < 6; ++k)
		{
			const float F = FMath::Frac(T * 1.2f + k / 6.f);
			const float WX = X + F * W;
			for (int32 s = 0; s < 6; ++s)
			{
				const float Y0 = Y + s * H / 6.f, Y1 = Y + (s + 1) * H / 6.f;
				const float Bend = FMath::Sin((s + 0.5f) / 6.f * UE_PI) * 14.f;
				Ln(WX + Bend * (s / 6.f), Y0, WX + Bend * ((s + 1) / 6.f), Y1, Col(PC.R, PC.G, PC.B, (1.f - F) * 0.95f * Hot), 3.f);
			}
		}
		break;
	case EyeItems::P_Swarm:   // insetti che ronzano in giro
		for (int32 i = 0; i < 34; ++i)
		{
			const float A = T * (2.2f + Rnd(i) * 2.5f) + Rnd(i + 3.f) * 6.28f;
			const float BX = CX + FMath::Sin(A) * W * 0.42f * Rnd(i + 5.f) + FMath::Sin(A * 2.3f) * W * 0.08f;
			const float BY = CY + FMath::Cos(A * 1.3f) * H * 0.4f;
			Box(BX, BY, 4.f, 3.f, Col(PC.R * 0.8f, PC.G, PC.B * 0.4f, 0.95f * Hot));
			Box(BX - 1.f, BY - 1.f, 1.f, 1.f, Col(1.f, 1.f, 1.f, 0.8f * Hot * (FMath::Frac(T * 25.f + i) > 0.5f ? 1.f : 0.f)));   // le ali
		}
		break;
	case EyeItems::P_Frost:   // GELO: brina sul bordo, ghiaccioli che pendono, cristalli
	{
		DrawRect(Col(0.6f, 0.85f, 1.f, 0.14f + 0.08f * Glow), X, Y, W, H);
		for (int32 s = 0; s < 16; ++s)   // la neve che scende
		{
			const float Fa = FMath::Frac(T * (0.35f + 0.3f * Rnd(s + 90.f)) + Rnd(s + 60.f));
			Box(X + Rnd(s + 30.f) * W + FMath::Sin(T * 2.f + s) * 6.f, Y + Fa * H, 2.f, 2.f, Col(1.f, 1.f, 1.f, (1.f - Fa * 0.6f) * 0.9f * Hot));
		}
		Box(X, Y, W, 3.f, Col(0.9f, 0.97f, 1.f, 0.8f * Hot));
		Box(X, Y + H - 2.f, W, 2.f, Col(0.85f, 0.95f, 1.f, 0.5f * Hot));
		Box(X, Y, 2.f, H, Col(0.85f, 0.95f, 1.f, 0.5f * Hot));
		Box(X + W - 2.f, Y, 2.f, H, Col(0.85f, 0.95f, 1.f, 0.5f * Hot));
		for (int32 i = 0; i * 11.f < W; ++i)   // ghiaccioli
		{
			const float L = H * (0.12f + 0.3f * Rnd(i + 2.f));
			const float IX = X + i * 11.f + 5.f;
			Ln(IX - 3.f, Y + 2.f, IX, Y + L, Col(0.9f, 0.97f, 1.f, 0.85f * Hot), 1.5f);
			Ln(IX + 3.f, Y + 2.f, IX, Y + L, Col(0.9f, 0.97f, 1.f, 0.85f * Hot), 1.5f);
			if (Rnd(i + 70.f) > 0.4f)   // una goccia che luccica
			{
				Box(IX - 1.5f, Y + L, 3.f, 3.f, Col(1.f, 1.f, 1.f, FMath::Pow(0.5f + 0.5f * FMath::Sin(T * 6.f + i * 2.1f), 3.f) * Hot));
			}
		}
		for (int32 c = 0; c < 3; ++c)   // fiocchi agli angoli
		{
			const float FX = c == 0 ? X + 12.f : (c == 1 ? X + W - 14.f : X + W * 0.5f), FY = c == 2 ? Y + H - 12.f : Y + H - 14.f, R = 7.f;
			for (int32 a = 0; a < 3; ++a)
			{
				const float A = a / 3.f * UE_PI + T * 0.8f;
				Ln(FX - FMath::Cos(A) * R, FY - FMath::Sin(A) * R, FX + FMath::Cos(A) * R, FY + FMath::Sin(A) * R, Col(0.95f, 1.f, 1.f, 0.9f * Hot), 1.5f);
			}
		}
		const float Sh = FMath::Frac(T * 0.55f) * (W + 60.f) - 30.f;   // il luccichio che passa
		Ln(X + Sh, Y + H, X + Sh + 20.f, Y, Col(1.f, 1.f, 1.f, 0.45f * Hot), 5.f);
		break;
	}
	case EyeItems::P_Vortex:   // una spirale che gira
		for (int32 i = 0; i < 80; ++i)
		{
			const float F = i / 80.f;
			const float A = F * 5.f * UE_PI - T * 4.5f + (i % 2) * UE_PI;   // due bracci
			const float R = F * FMath::Min(W * 0.45f, H * 0.9f);
			Box(CX + FMath::Cos(A) * R - 2.f, CY + FMath::Sin(A) * R * 0.45f - 2.f, 4.f, 4.f, Col(FMath::Lerp(1.f, PC.R, F), FMath::Lerp(1.f, PC.G, F), FMath::Lerp(1.f, PC.B, F), (1.f - F * 0.7f) * Hot));
			Box(CX - 3.f, CY - 3.f, 6.f, 6.f, Col(0.f, 0.f, 0.f, 0.9f));   // il buco al centro
		}
		break;
	case EyeItems::P_Shield:   // esagoni che pulsano
	{
		const float S = 10.f;
		for (int32 r = 0; r * S * 1.5f < H + S; ++r)
		{
			for (int32 c = 0; c * S * 1.73f < W + S; ++c)
			{
				const float HX = X + c * S * 1.73f + (r % 2) * S * 0.87f, HY = Y + r * S * 1.5f;
				const float Pu = 0.2f + 0.7f * FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 4.f - (HX - X) * 0.04f)), 2.f);
				for (int32 e = 0; e < 3; ++e)
				{
					const float A0 = (e * 60.f + 30.f) * UE_PI / 180.f, A1 = (e * 60.f + 90.f) * UE_PI / 180.f;
					Ln(HX + FMath::Cos(A0) * S, HY + FMath::Sin(A0) * S, HX + FMath::Cos(A1) * S, HY + FMath::Sin(A1) * S, Col(FMath::Lerp(PC.R, 1.f, Pu * 0.5f), FMath::Lerp(PC.G, 1.f, Pu * 0.5f), FMath::Lerp(PC.B, 1.f, Pu * 0.5f), Pu * Hot), 1.5f);
				}
			}
		}
		break;
	}
	case EyeItems::P_Drain:   // gocce rosse che colano, un battito
	{
		const float Beat = FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 5.f)), 8.f) + 0.6f * FMath::Pow(FMath::Max(0.f, FMath::Sin(T * 5.f - 0.7f)), 8.f);   // tu-tum
		DrawRect(Col(0.9f, 0.f, 0.05f, 0.3f * Beat), X, Y, W, H);
		for (int32 i = 0; i * 13.f < W; ++i)
		{
			const float L = H * (0.08f + 0.2f * Rnd(i));
			const float DX = X + i * 13.f + 6.f;
			Box(DX - 2.f, Y, 4.f, L * (1.f + 0.25f * Beat), Col(0.85f, 0.02f, 0.06f, 0.9f * Hot));
			const float Fall = FMath::Frac(T * (0.7f + 0.6f * Rnd(i + 5.f)) + Rnd(i + 8.f));
			Box(DX - 1.5f, Y + L + Fall * (H - L), 3.f, 4.f, Col(1.f, 0.08f, 0.1f, (1.f - Fall * 0.7f) * Hot));
		}
		break;
	}
	default:
		break;
	}
	// il bordo del colore del potere (piu' acceso se scelto)
	const float BA = (bHot ? 1.f : 0.5f + 0.35f * Glow) * Alpha;
	DrawRect(FLinearColor(PC.R, PC.G, PC.B, BA), X, Y, 4.f, H);
	DrawRect(FLinearColor(PC.R, PC.G, PC.B, BA * 0.6f), X, Y + H - 1.f, W, 1.f);
}

bool AEyeTerraHUD::PowerButton(int32 Pw, float X, float Y, float W, float H, const FString& Label, bool bEnabled)
{
	const bool bHover = MouseX >= X && MouseX <= X + W && MouseY >= Y && MouseY <= Y + H;
	PowerFrame(Pw, X, Y, W, H, bHover || !bEnabled, 1.f);
	if (!bEnabled) { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.85f), X, Y + H - 3.f * U, W, 3.f * U); }   // gia' qui: la riga bianca
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), X + W * 0.1f, Y + H * 0.5f - 11.f * U, W * 0.8f, 22.f * U);   // per leggere la scritta
	Text(Label, X + W * 0.5f, Y + H * 0.5f - 11.f * U, bHover ? FLinearColor::White : CBone, 0.58f * U, true);
	return bEnabled && bHover && bClick;
}

void AEyeTerraHUD::DrawMarker(AEyeSurvivor* P, const FVector& World, const FString& Label, const FLinearColor& C)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FVector Eye = P->GetEye();
	const FVector Fwd = P->GetView().Vector();
	const FVector To = World - Eye;
	float X, Y;
	bool bEdge = false;
	if (FVector::DotProduct(To, Fwd) > 10.f)
	{
		const FVector S = Project(World);
		X = S.X;
		Y = S.Y;
	}
	else
	{
		// dietro: lo metto sul bordo, dalla parte giusta
		const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - P->GetView().Yaw);
		X = Rel > 0.f ? SW : 0.f;
		Y = SH * 0.5f;
		bEdge = true;
	}
	const float M = 50.f * U;
	if (X < M || X > SW - M || Y < M || Y > SH - M) { bEdge = true; }
	X = FMath::Clamp(X, M, SW - M);
	Y = FMath::Clamp(Y, M + 60.f * U, SH - M - 120.f * U);
	const float T = GetWorld()->GetTimeSeconds();
	const float S = (9.f + FMath::Sin(T * 5.f) * 1.5f) * U;
	// un rombo
	DrawLine(X, Y - S, X + S, Y, C, 2.5f);
	DrawLine(X + S, Y, X, Y + S, C, 2.5f);
	DrawLine(X, Y + S, X - S, Y, C, 2.5f);
	DrawLine(X - S, Y, X, Y - S, C, 2.5f);
	DrawRect(C * FLinearColor(1, 1, 1, 0.6f), X - 2.f * U, Y - 2.f * U, 4.f * U, 4.f * U);
	const float Dist = FVector::Dist(World, P->GetActorLocation()) / 100.f;
	const FString D = Dist > 1000.f ? FString::Printf(TEXT("%.1f km"), Dist / 1000.f) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(Dist));
	Text(Label, X, Y - S - 26.f * U, C, 0.55f * U, true);
	Text(D, X, Y + S + 2.f * U, C * FLinearColor(1, 1, 1, 0.75f), 0.5f * U, true);
	(void)bEdge;
}

// ======================================================================
void AEyeTerraHUD::DrawHUD()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(EyeDrawHUD);
	Super::DrawHUD();
	static const bool bDesignTest = FParse::Param(FCommandLine::Get(),TEXT("EyeOrganics"));
	if (bDesignTest) { return; }
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetOwningPawn());
	if (!P || !Canvas)
	{
		return;
	}
	U = Canvas->ClipY / 1080.f;
	bClick = false;
	if (PlayerOwner)
	{
		PlayerOwner->GetMousePosition(MouseX, MouseY);
		bClick = PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	}
	// MAPPA 3D: entrando nell'atmosfera di un pianeta la sua mappa si sblocca (M)
	if (!P->IsRemoteCopy() && EyePlanetMap::Note(this, P->GetActorLocation()))
	{
		P->ShowMessage(FString::Printf(TEXT("MAPPA 3D DI %s SBLOCCATA: PREMI M"), *EyeTerra::Planet(EyeTerra::PlanetAtWorld(P->GetActorLocation().X)).Name), 4.f, true);
	}
	if (P->IsReady() && !P->IsDead() && !P->IsInMenu() && DrawPodium(P)) { return; }   // (Claude di Simo) i migliori delle tre fazioni: solo loro
	if (P->IsReady() && !P->IsDead() && !P->IsInMenu() && DrawMoon(P)) { return; }   // (Claude di Simo) ai comandi di una luna
	if (P->IsReady() && !P->IsDead() && !P->IsInMenu() && P->IsFatality()) { DrawSplash(P); DrawBars(P); return; }
	DrawGame(P);
	if (!P->IsReady() || P->IsDead())
	{
		return;
	}
	// (Manu) LA GUERRA GALATTICA: la citta', i punti, il generale (Terra/EyeWarHUD.cpp)
	DrawWarGame(P);
    FVector Destination; FLinearColor Signal; FString Activity;
    if (!P->IsInMenu() && !P->IsRiding() && !P->IsInEditor() && EyeRoad::Marker(P,Destination,Activity,Signal) &&
        ((!EyeFrontline::On(this) || EyeHudFocus::Fresh(2, (int32)GetTypeHash(Activity), 7.f)) && !EyeHudFocus::CenterBusy() || EyeHudFocus::ShowAll(PlayerOwner)))   // (Claude di Simo) una scritta sola al centro
    {
        const FVector Delta=Destination-P->GetActorLocation();
        const float Bearing=FRotator::NormalizeAxis(Delta.Rotation().Yaw-P->GetView().Yaw);
        const TCHAR* Turn=FMath::Abs(Bearing)<16?TEXT("^"):Bearing<0?TEXT("<<"):TEXT(">>");
        const FString Line=FString::Printf(TEXT("%s   %s   %.0f m"),Turn,*Activity,Delta.Size2D()/100.);
        const float Width=TextWidth(Line,.68f*U)+38*U;
        const float CX=Canvas->ClipX*.5f, Y=Canvas->ClipY*.175f+(EyeFrontline::On(this)?26*U:0);   // nella Conquista li' c'e' la riga degli eventi
        DrawRect(FLinearColor(.012f,.02f,.03f,.79f),CX-Width*.5f,Y,Width,34*U);
        DrawRect(Signal,CX-Width*.5f,Y,3*U,34*U);
        Text(Line,CX,Y+6*U,Signal,.68f*U,true);
    }
	switch (P->GetMenu())
	{
	case EEyeMenu::Spider: DrawSpiderMenu(P); break;
	case EEyeMenu::Trade: DrawTradeMenu(P); break;
	case EEyeMenu::Map: DrawMap(P); break;
	case EEyeMenu::Phone: DrawPhone(P); break;
	case EEyeMenu::Battles: DrawBattles(P); break;
	case EEyeMenu::Workers: DrawWorkers(P); break;
	default: break;
	}
}

void AEyeTerraHUD::DrawSplash(AEyeSurvivor* P)
{
	const float SW = Canvas ? Canvas->ClipX : 0.f, SH = Canvas ? Canvas->ClipY : 0.f;
	// (Claude di Manu) il sangue schizzato sugli occhi dopo un colpo da vicino: gocce ai bordi, colano e svaniscono
	if (Canvas && P->GetMeleeSplash() > 0.01f)
	{
		static const FLinearColor Bl[3] = { FLinearColor(0.32f, 0.004f, 0.004f), FLinearColor(0.9f, 0.6f, 0.15f), FLinearColor(0.05f, 0.34f, 0.04f) };
		const float Am = P->GetMeleeSplash();
		FRandomStream Rs(P->GetSplashSeed());
		const int32 N = FMath::RoundToInt(5.f + 13.f * FMath::Min(1.f, Am * 1.3f));
		auto Dot = [&](const FVector2D& At, float R, FLinearColor C) { C.A = FMath::Min(1.f, Am * 1.5f) * 0.82f; Canvas->K2_DrawPolygon(nullptr, At, FVector2D(R, R), 12, C); };
		for (int32 i = 0; i < N; ++i)
		{
			// ogni schizzo: una goccia, la coda che si assottiglia verso il bordo e le goccioline attorno; poi cola
			const float An = Rs.FRandRange(0.f, 2.f * PI), Far = Rs.FRandRange(0.74f, 1.02f), R = (4.f + 15.f * FMath::Square(Rs.FRand())) * U;
			const FVector2D Out(FMath::Cos(An), FMath::Sin(An));
			const FVector2D At(SW * (0.5f + 0.5f * Far * Out.X), SH * (0.5f + 0.5f * Far * Out.Y));
			const FLinearColor C = Bl[FMath::Clamp(P->GetSplashKind(), 0, 2)] * Rs.FRandRange(0.35f, 0.8f);
			float Rk = R; FVector2D Pk = At;
			for (int32 k = 0; k < 9; ++k) { Dot(Pk, Rk, C); Pk += Out * Rk * 0.75f; Rk *= 0.8f; }
			const float Drip = (1.f - Am) * 90.f * U * Rs.FRandRange(0.2f, 1.f);
			if (R > 9.f * U && Drip > 4.f) { DrawRect(FLinearColor(C.R, C.G, C.B, FMath::Min(1.f, Am * 1.5f) * 0.7f), At.X - R * 0.16f, At.Y, R * 0.32f, R + Drip); }
			for (int32 k = 0; k < 6; ++k)
			{
				const float A2 = An + Rs.FRandRange(-1.1f, 1.1f), D2 = R * Rs.FRandRange(1.3f, 4.5f);
				Dot(At + FVector2D(FMath::Cos(A2), FMath::Sin(A2)) * D2, R * Rs.FRandRange(0.08f, 0.26f), C);
			}
		}
	}
}

/** (Claude di Manu) la fatality: due strisce nere come al cinema e il suo nome, tutto il resto sparisce. */
void AEyeTerraHUD::DrawBars(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	Bars = FMath::FInterpTo(Bars, P->IsFatality() ? 1.f : 0.f, P->GetWorld()->GetDeltaSeconds(), 9.f);
	if (Bars < 0.01f) { return; }
	const float H = SH * 0.105f * Bars;
	DrawRect(FLinearColor::Black, 0.f, 0.f, SW, H);
	DrawRect(FLinearColor::Black, 0.f, SH - H, SW, H);
	if (!P->IsFatality()) { return; }
	FString Big, Name = P->FatalityName();
	if (!Name.Split(TEXT(": "), &Big, &Name)) { Big.Reset(); }
	const float In = FMath::Clamp(P->FatalityTime() * 4.f, 0.f, 1.f);
	if (!Big.IsEmpty()) { Text(Big, SW * 0.5f, H * 0.2f, FLinearColor(0.85f, 0.03f, 0.02f, In), (1.75f - 0.35f * In) * U, true); }
	Text(Name, SW * 0.5f, SH - H * 0.68f, FLinearColor(0.92f, 0.88f, 0.8f, In), 0.95f * U, true);
}

void AEyeTerraHUD::DrawGame(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float T = GetWorld()->GetTimeSeconds();

	if (!P->IsReady())
	{
		// (Edward) nel menu principale dietro si vede la scena (la telecamera gira intorno alla nave): niente nero
		if (const UEyeSessions* Ses = UEyeSessions::Get(this); Ses && !Ses->bMenuDone && !FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { return; }
		DrawRect(FLinearColor::Black, 0, 0, SW, SH);
		Text(TEXT("EYE IN THE SKY"), SW * 0.5f, SH * 0.43f, CBone, 1.45f * U, true);
		const float Rail = FMath::Min(SW * 0.65f, 420.f * U);
		const float Scan = 0.5f - 0.5f * FMath::Cos(T * 3.f);
		DrawRect(FLinearColor(0.03f,0.12f,0.16f), (SW - Rail) * 0.5f, SH * 0.5f, Rail, 4.f * U);
		DrawRect(FLinearColor(0.13f,0.95f,0.84f), (SW - Rail) * 0.5f + Scan * Rail * 0.8f, SH * 0.5f, Rail * 0.2f, 4.f * U);
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			const int32 Left = EyeAssets::WarmLeft();
			Text(Left > 0 ? FString::Printf(TEXT("PREPARO MODELLI E TEXTURE    /    NE MANCANO %d"), Left) : FString::Printf(TEXT("GENERAZIONE TERRENO    /    %d COLONNE"), W->GetColumnCount()), SW * 0.5f, SH * 0.52f, CDim, 0.8f * U, true);
		}
		return;
	}
	const bool bMenu = P->IsInMenu();
	AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this);
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);

	// Il mirino del fucile di precisione: il mondo in un cerchio
	const FEyeGun& G = P->GetGun();
	const bool bScoped = G.bScope && P->GetAimAlpha() > 0.85f && !bMenu;
	if (bScoped)
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f, R = SH * 0.44f;
		const int32 Bands = 220;
		for (int32 i = 0; i < Bands; ++i)
		{
			const float Y0 = CY - R + (2.f * R) * i / Bands;
			const float Yc = Y0 + R / Bands - CY;
			const float Half = FMath::Sqrt(FMath::Max(0.f, R * R - Yc * Yc));
			DrawRect(FLinearColor::Black, 0, Y0, CX - Half, 2.f * R / Bands + 1.f);
			DrawRect(FLinearColor::Black, CX + Half, Y0, SW - (CX + Half), 2.f * R / Bands + 1.f);
		}
		DrawRect(FLinearColor::Black, 0, 0, SW, CY - R);
		DrawRect(FLinearColor::Black, 0, CY + R, SW, SH - (CY + R));
		if (G.bRite)
		{
			// (Claude di Simo) L'OCCHIO DEL FALCO: il cannocchiale del Falconiere. Reticolo rosso, distanza, i nemici con gli angoli
			const FLinearColor Red(1.f, 0.16f, 0.07f, 0.95f), Dim(1.f, 0.16f, 0.07f, 0.45f);
			auto Ring = [&](float Rr, float A0, float A1, const FLinearColor& C, float Th) { const int32 N = 48; for (int32 i = 0; i < N; ++i) { const float A = FMath::DegreesToRadians(FMath::Lerp(A0, A1, float(i) / N)), B = FMath::DegreesToRadians(FMath::Lerp(A0, A1, float(i + 1) / N)); DrawLine(CX + FMath::Cos(A) * Rr, CY + FMath::Sin(A) * Rr, CX + FMath::Cos(B) * Rr, CY + FMath::Sin(B) * Rr, C, Th); } };
			for (int32 k = 0; k < 4; ++k) { Ring(R * 0.985f, 90.f * k + 8.f, 90.f * k + 82.f, Red, 3.f * U); Ring(R * 0.5f, 90.f * k + 20.f, 90.f * k + 70.f, Dim, 1.5f * U); }
			for (const FVector2D& Dr : { FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f) })
			{
				DrawLine(CX + Dr.X * 16.f * U, CY + Dr.Y * 16.f * U, CX + Dr.X * R * 0.42f, CY + Dr.Y * R * 0.42f, Red, 1.6f * U);
				DrawLine(CX + Dr.X * R * 0.72f, CY + Dr.Y * R * 0.72f, CX + Dr.X * R * 0.97f, CY + Dr.Y * R * 0.97f, Red, 4.f * U);
				for (int32 k = 1; k <= 5; ++k) { const FVector2D M(CX + Dr.X * R * 0.07f * k + 0.f, CY + Dr.Y * R * 0.07f * k); DrawLine(M.X - Dr.Y * 5.f * U, M.Y - Dr.X * 5.f * U, M.X + Dr.Y * 5.f * U, M.Y + Dr.X * 5.f * U, Dim, 1.4f * U); }
			}
			DrawRect(FLinearColor(0.35f, 0.75f, 1.f), CX - 2.f * U, CY - 2.f * U, 4.f * U, 4.f * U);
			FVector Cam; FRotator CamR;
			PlayerOwner->GetPlayerViewPoint(Cam, CamR);
			const FVector Fd = CamR.Vector();
			float Far = 30000.f;
			FIntVector V; FVector Vh, Vn;
			if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(this)) { if (!Vw->Raycast(Cam, Fd, 30000.f, V, Vh, Vn, Far)) { Far = 30000.f; } }
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeScopeHud), false, P);
			if (GetWorld()->LineTraceSingleByChannel(Hit, Cam, Cam + Fd * Far, ECC_Visibility, Q)) { Far = Hit.Distance; }
			Text(Far >= 29900.f ? FString(TEXT("--- m")) : FString::Printf(TEXT("%.0f m"), Far / 100.f), CX + R * 0.52f, CY + R * 0.1f, Red, 0.9f * U);
			int32 Seen = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It && Seen < 14; ++It)
			{
				if (It->IsDead() || !It->IsHostileTo(P)) { continue; }
				const FVector C3 = It->GetCenter(), To = C3 - Cam;
				const float L = To.Size();
				if (L < 300.f || L > 30000.f || FVector::DotProduct(To / L, Fd) < 0.94f) { continue; }
				FVector2D A2, B2;
				if (!PlayerOwner->ProjectWorldLocationToScreen(C3 + FVector(0.f, 0.f, 95.f), A2) || !PlayerOwner->ProjectWorldLocationToScreen(C3 - FVector(0.f, 0.f, 95.f), B2)) { continue; }
				const FVector2D M = (A2 + B2) * 0.5f;
				if (FVector2D::Distance(M, FVector2D(CX, CY)) > R * 0.9f) { continue; }
				float Vd = L;
				if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(this); Vw && Vw->Raycast(Cam, To / L, L - 60.f, V, Vh, Vn, Vd)) { continue; }   // non attraverso i muri
				++Seen;
				const float Hh = FMath::Max(9.f * U, 0.5f * FMath::Abs(B2.Y - A2.Y)), Ww = Hh * 0.62f, Lc = Hh * 0.35f;
				for (const float X : { -1.f, 1.f }) { for (const float Y : { -1.f, 1.f }) { DrawLine(M.X + X * Ww, M.Y + Y * Hh, M.X + X * (Ww - Lc), M.Y + Y * Hh, Red, 2.f * U); DrawLine(M.X + X * Ww, M.Y + Y * Hh, M.X + X * Ww, M.Y + Y * (Hh - Lc), Red, 2.f * U); } }
			}
		}
		else
		{
		DrawLine(CX - R, CY, CX + R, CY, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		DrawLine(CX, CY - R, CX, CY + R, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		for (int32 k = 1; k <= 4; ++k)
		{
			DrawLine(CX - 8.f * U, CY + k * 30.f * U, CX + 8.f * U, CY + k * 30.f * U, FLinearColor(0, 0, 0, 0.9f), 1.5f);
		}
		DrawRect(FLinearColor(1.f, 0.1f, 0.05f), CX - 2.f, CY - 2.f, 4.f, 4.f);
		}
	}

	// Il bagliore dell'Occhio (lo hai fissato)
	if (P->GetGlare() > 0.01f)
	{
		DrawRect(FLinearColor(1.f, 0.95f, 0.8f, FMath::Clamp(P->GetGlare(), 0.f, 0.95f)), 0, 0, SW, SH);
	}
	DrawSplash(P);
	// Danno: rosso
	if (P->GetDamageFlash() > 0.f)
	{
		DrawRect(FLinearColor(0.5f, 0.f, 0.f, P->GetDamageFlash() * 0.35f), 0, 0, SW, SH);
	}
	if (P->GetHealth() < 35.f && !P->IsDead())
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(T * 7.f);
		DrawRect(FLinearColor(0.3f, 0.f, 0.f, 0.12f + Pulse * 0.1f), 0, 0, SW, SH);
	}
	if (P->IsDead() && DrawReplay(P)) { Fade = 0.f; return; }   // (Claude di Simo) prima si rivede chi ti ha colpito
	if (P->IsDead())
	{
		const float A = FMath::Clamp(Fade, 0.f, 1.f);
		Fade += GetWorld()->GetDeltaSeconds() * 0.4f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, A * 0.7f), 0, 0, SW, SH);
		if (EyeFrontline::On(this)) { const AEyeTerraController* DC = Cast<AEyeTerraController>(PlayerOwner); DrawFrontDeath(P, DC ? DC->GetDeadWait() : 0.f); return; }   // (Claude di Simo)
		Text(TEXT("SEI MORTO"), SW * 0.5f, SH * 0.38f, CBlood, 3.f * U, true);
		FVector Bed;
		const bool bBed = Base && Base->GetBed(Bed);
		Text(bBed ? TEXT("TI RISVEGLI NEL TUO LETTO") : TEXT("TI RISVEGLI DOVE SEI NATO"), SW * 0.5f, SH * 0.5f, CBone * FLinearColor(1, 1, 1, A), 1.2f * U, true);
		Text(TEXT("META' DELLO ZAINO E' PERSA"), SW * 0.5f, SH * 0.56f, CDim, 0.8f * U, true);
		Text(FString::Printf(TEXT("%d uccisi    %d punti"), P->GetKills(), P->GetScore()), SW * 0.5f, SH * 0.61f, CDim, 0.8f * U, true);
		return;
	}
	Fade = 0.f;

	// (Claude di Simo) IL VISORE DELLA FAZIONE: il bordo sottile del casco, sotto a tutto (Terra/EyeArt)
	const int32 Fac = P->GetFaction();
	auto Panel = [&](float X, float Y, float W, float H) { EyeArt::Panel(Canvas, Fac, X, Y, W, H, U); };
	if (!bMenu && !bScoped && !P->IsInEditor())
	{
		EyeArt::FInk Rim;
		EyeArt::Rim(Rim, Fac, SW, SH, U, T, P->GetHealth() < 35.f ? 1.f : 0.f);
		Rim.Flush(Canvas);
	}

	// L'Occhio: i nemici attraverso i muri
	if (P->GetEyeVision() > 0.f)
	{
		DrawRect(FLinearColor(0.15f, 0.f, 0.05f, 0.12f), 0, 0, SW, SH);
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			AEyeTerraEnemy* E = *It;
			if (E->IsDead()) { continue; }
			const FVector C = E->GetCenter();
			const FVector To = C - P->GetEye();
			if (To.Size() > 9000.f || FVector::DotProduct(To, P->GetView().Vector()) < 0.f) { continue; }
			const FVector S = Project(C);
			const float Sz = FMath::Clamp(9000.f / FMath::Max(To.Size(), 1.f), 0.4f, 6.f) * 14.f * U;
			const FLinearColor Col = E->IsAlly() || E->IsHacked() ? FLinearColor(0.3f, 1.f, 0.4f) : (E->IsHostile() ? FLinearColor(1.f, 0.15f, 0.1f) : FLinearColor(1.f, 0.85f, 0.3f));
			DrawLine(S.X - Sz, S.Y - Sz * 1.6f, S.X + Sz, S.Y - Sz * 1.6f, Col, 2.f);
			DrawLine(S.X + Sz, S.Y - Sz * 1.6f, S.X + Sz, S.Y + Sz * 1.6f, Col, 2.f);
			DrawLine(S.X + Sz, S.Y + Sz * 1.6f, S.X - Sz, S.Y + Sz * 1.6f, Col, 2.f);
			DrawLine(S.X - Sz, S.Y + Sz * 1.6f, S.X - Sz, S.Y - Sz * 1.6f, Col, 2.f);
		}
	}

	if (!bMenu && !bScoped) { DrawScanner(P); DrawMiniMap(P); }
	const float Drop = bScoped ? 0.f : MiniDrop();   // l'ora, i punti e le combo stanno sotto la minimappa
	// Segnalini a schermo. (Manu) Niente piu' scritte dei luoghi (METRO, CASSA...): restano solo quelli
	// che scegli tu (la meta del telefono, il puntino della mappa) e gli alleati. L'obiettivo del ragno e' sulla mappa (M)
	if (!bMenu && !bScoped)
	{
		// FASE C: la meta del telefono (per un pianeta: il segno nel cielo, dove lo vedi)
		EyePhone::FDest Goal;
		if (EyePhone::Resolve(P, (EyePhone::EKind)P->GetPhoneKind(), P->GetPhoneId(), Goal))
		{
			const FLinearColor GC(0.3f, 1.f, 0.9f);
			if (Goal.bWhere)
			{
				DrawMarker(P, Goal.Where + FVector(0, 0, 150.f), FString::Printf(TEXT("META: %s"), *Goal.Name), GC);
			}
			else if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
			{
				for (const AEyeTerraSpace::FPlanetMark& Mk : Sp->GetPlanetMarks())
				{
					if (Mk.Index == Goal.Id && PlayerOwner && PlayerOwner->PlayerCameraManager)
					{
						DrawMarker(P, PlayerOwner->PlayerCameraManager->GetCameraLocation() + Mk.Dir * 200000.f, FString::Printf(TEXT("META: %s - %s"), *Goal.Name, AEyeTerraSpace::InOrbit(this) ? TEXT("TIENI J IN PLANCIA") : TEXT("SALI IN ORBITA (2,5 KM)")), GC);
					}
				}
			}
		}
		{
			TArray<EyePrizes::FMark> PzM;
			EyePrizes::Marks(P, PzM);   // (Claude di Simo) l'obiettivo del pianeta e i suoi comandi
			for (const EyePrizes::FMark& M : PzM) { DrawMarker(P, M.At, M.Label, M.Color); }
		}
		DrawPin(P);
		// RETE: il nome sopra gli altri giocatori (rosso se morti)
		for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
		{
			// (Claude di Simo) LISTA AMICI: chi hai segnato (F10) si vede sempre, anche se e' di un'altra fazione
			if (*It == P || !It->IsRemoteCopy()) { continue; }
			const FString FName = EyeNet::NameOf(*It);
			const bool bMarked = EyeFriendList::IsMarked(FName);
			// (Claude di Manu) gli altri GENERALI si vedono sempre, amici o nemici: nome, distanza e il colore della loro fazione
			const FLinearColor FC = It->IsDead() ? FLinearColor(1.f, 0.3f, 0.25f) : (bMarked ? FLinearColor(1.f, 0.85f, 0.25f) : EyeFaction::Color(It->GetFaction()));
			if (EyeFrontline::On(this) && EyeSquad::IsMate(P, *It)) { DrawMarker(P, It->GetNameAnchor(), FName, It->IsDead() ? FC : FLinearColor(0.45f, 1.f, 0.5f)); continue; }   // (Claude di Simo) la squadra: verde
			DrawMarker(P, It->GetNameAnchor(), bMarked ? FString::Printf(TEXT("AMICO: %s (%s)"), *FName, EyeFaction::Name(It->GetFaction())) : FName, FC);
		}
		for (TActorIterator<AEyeFriend> It(GetWorld()); It; ++It)
		{
			if (It->IsHere() && EyeFriendList::IsMarked(TEXT("L'AMICO"))) { DrawMarker(P, It->GetActorLocation() + FVector(0, 0, 200.f), TEXT("AMICO: L'AMICO"), FLinearColor(1.f, 0.85f, 0.25f)); }
		}
		DrawFriendList(P);
	}

	// La ruota delle armi (tenendo la rotella del mouse o Y): otto spicchi intorno al mirino
	if (P->IsWheelOpen() && !bMenu)
	{
		const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f, R = 230.f * U, RX = 340.f * U;   // un ovale: gli spicchi non si toccano
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		for (int32 g = 0; g < AEyeSurvivor::NumGuns; ++g)
		{
			const float A = FMath::DegreesToRadians(g * 45.f);
			const float X = CX + FMath::Sin(A) * RX, Y = CY - FMath::Cos(A) * R;
			const bool bPick = P->GetWheelPick() == g;
			const bool bOwned = P->GetGunAt(g).bOwned;
			if (!bOwned && P->KitKind() > 0) { continue; }   // le classi hanno tre armi
			const float W = 240.f * U, H = 62.f * U;
			DrawRect(bPick ? FLinearColor(0.45f, 0.06f, 0.04f, 0.92f) : FLinearColor(0.06f, 0.05f, 0.045f, 0.85f), X - W * 0.5f, Y - H * 0.5f, W, H);
			if (g == P->GetGunIndex()) { DrawRect(FLinearColor(0.9f, 0.75f, 0.4f, 0.9f), X - W * 0.5f, Y + H * 0.5f - 4.f * U, W, 4.f * U); }
			Text(FString::Printf(TEXT("%d  %s"), g + 1, *P->GetGunAt(g).Name), X, Y - 22.f * U, bOwned ? (bPick ? FLinearColor::White : CBone) : CDim, 0.55f * U, true);
			const FEyeGun& WG = P->GetGunAt(g);
			int32 FamI = 1, FamN = 1;
			P->GetFamilyInfo(g, FamI, FamN);
			const FString Ammo = WG.bMelee ? FString(TEXT("MISCHIA")) : (WG.bRite ? FString::Printf(TEXT("%d"), WG.Ammo) : FString::Printf(TEXT("%d / %d"), WG.Ammo, WG.Reserve));
			Text(FamN > 1 ? FString::Printf(TEXT("%s   MODELLO %d/%d"), *Ammo, FamI, FamN) : Ammo, X, Y + 4.f * U, bPick && FamN > 1 ? CGold : CDim, 0.45f * U, true);
		}
		Text(TEXT("MUOVI IL MOUSE E LASCIA"), CX, CY - 10.f * U, CDim, 0.5f * U, true);
		if (P->GetFaction() == 0 && P->GetKind() == 0) Text(TEXT("CLIC SINISTRO / DESTRO: CAMBIA MODELLO DELLA FAMIGLIA"), CX, CY + 16.f * U, CGold, 0.45f * U, true);
	}

	// ATTERRAGGIO: il nome del pianeta in grande, fra due righe sottili, che appare e svanisce
	if (const float TA = P->GetTitleAlpha(); TA > 0.f && !bMenu)
	{
		const float TY = SH * 0.27f;
		const float LW = 420.f * U * FMath::Min(1.f, TA * 1.4f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f * TA), SW * 0.5f - 460.f * U, TY - 34.f * U, 920.f * U, 128.f * U);
		DrawRect(FLinearColor(1.f, 0.85f, 0.5f, 0.8f * TA), SW * 0.5f - LW, TY - 30.f * U, LW * 2.f, 2.f * U);
		DrawRect(FLinearColor(1.f, 0.85f, 0.5f, 0.8f * TA), SW * 0.5f - LW, TY + 88.f * U, LW * 2.f, 2.f * U);
		Text(TEXT("ATTERRATO SU"), SW * 0.5f, TY - 20.f * U, FLinearColor(0.85f, 0.8f, 0.7f, TA), 0.55f * U, true);
		Text(P->GetTitleName(), SW * 0.5f, TY + 2.f * U, FLinearColor(1.f, 0.95f, 0.85f, TA), 2.2f * U, true);
		Text(P->GetTitleSub(), SW * 0.5f, TY + 62.f * U, FLinearColor(0.85f, 0.8f, 0.7f, TA), 0.55f * U, true);
	}

	// AGGANCIO DEI BERSAGLI IN VOLO: davanti a ogni nave nemica un rombo dice DOVE MIRARE perche' la cannonata
	// (7 km/s, piu' la tua velocita') la prenda mentre si muove; quella piu' vicina al mirino e' AGGANCIATA
	{
		const AEyeTerraBase* LB = AEyeTerraBase::Get(this);
		const AEyeWingShip* LW = AEyeWingShip::PilotedBy(P);
		const bool bHelm = LW || (LB && LB->IsFlying() && LB->GetPilot() == P);
		if (bHelm && !bMenu)
		{
			const FVector From = LW ? LW->GetActorLocation() : LB->GetShipCenter();
			const FVector MyVel = LW ? LW->GetVelocity() : LB->GetShipVelocity();
			TArray<TPair<FVector, FVector>> Tg;
			for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It) { if (!It->IsSinking() && !It->IsCapital()) { Tg.Add(TPair<FVector, FVector>(It->GetCenter(), It->GetVel())); } }
			if (const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->GetFighterMotion(Tg); }
			int32 Best = -1;
			float BestD = 1e9f;
			TArray<FVector2D> Scr;
			TArray<float> Dist;
			for (int32 i = 0; i < Tg.Num(); ++i)
			{
				const float TD = FVector::Dist(Tg[i].Key, From);
				FVector Lead = Tg[i].Key;
				if (TD < 60000.f)
				{
					const float Fly = TD / 7000.f;
					Lead = Tg[i].Key + (Tg[i].Value - MyVel) * Fly;
				}
				const FVector Sp = Project(Lead);
				Scr.Add(FVector2D(Sp.X, Sp.Y));
				Dist.Add(TD);
				if (Sp.Z <= 0.f || TD > 80000.f) { continue; }
				const float CD = FVector2D::Distance(FVector2D(Sp.X, Sp.Y), FVector2D(SW * 0.5f, SH * 0.5f));
				if (CD < BestD) { BestD = CD; Best = i; }
			}
			// LOCK ON: il bersaglio agganciato ha un riquadro rosso che pulsa, il rombo grande e la distanza
			FVector LP, LV;
			if (P->GetLockTarget(LP, LV))
			{
				const FVector Sp = Project(LP);
				FVector AimP;
				P->LockAim(From, MyVel, 16000.f, AimP);
				const FVector Ap = Project(AimP);
				const float Pul = 0.75f + 0.25f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 10.f);
				const FLinearColor KC(1.f, 0.15f, 0.1f, Pul);
				if (Sp.Z > 0.f)
				{
					const float B = 34.f * U, K = 12.f * U;
					for (int32 c = 0; c < 4; ++c)
					{
						const float SX = (c % 2) ? 1.f : -1.f, SY = (c / 2) ? 1.f : -1.f;
						DrawLine(Sp.X + SX * B, Sp.Y + SY * B, Sp.X + SX * (B - K), Sp.Y + SY * B, KC, 3.f);
						DrawLine(Sp.X + SX * B, Sp.Y + SY * B, Sp.X + SX * B, Sp.Y + SY * (B - K), KC, 3.f);
					}
					Text(FString::Printf(TEXT("AGGANCIATO  %.1f KM"), FVector::Dist(LP, From) / 100000.f), Sp.X, Sp.Y - B - 20.f * U, KC, 0.5f * U, true);
					if (Ap.Z > 0.f)
					{
						FVector2D A2(Ap.X, Ap.Y);
						const FVector2D D2 = A2 - FVector2D(Sp.X, Sp.Y);
						if (D2.Size() > 220.f * U) { A2 = FVector2D(Sp.X, Sp.Y) + D2.GetSafeNormal() * 220.f * U; }
						const float R = 16.f * U;
						DrawLine(A2.X - R, A2.Y, A2.X, A2.Y - R, KC, 3.f); DrawLine(A2.X, A2.Y - R, A2.X + R, A2.Y, KC, 3.f);
						DrawLine(A2.X + R, A2.Y, A2.X, A2.Y + R, KC, 3.f); DrawLine(A2.X, A2.Y + R, A2.X - R, A2.Y, KC, 3.f);
					}
				}
				else
				{
					// dietro di te: una freccia sul bordo verso il bersaglio
					Text(TEXT("BERSAGLIO DIETRO DI TE"), SW * 0.5f, SH * 0.72f, KC, 0.55f * U, true);
				}
				Text(TEXT("TASTO DESTRO: SGANCIA"), SW * 0.5f, SH * 0.76f, FLinearColor(1.f, 0.6f, 0.5f, 0.8f), 0.42f * U, true);
			}
			for (int32 i = 0; i < Tg.Num(); ++i)
			{
				if (Dist[i] > 80000.f) { continue; }
				const FVector Sp = Project(Tg[i].Key);
				if (Sp.Z <= 0.f) { continue; }
				const bool bLock = i == Best && BestD < 260.f * U;
				const FLinearColor LC = bLock ? FLinearColor(1.f, 0.3f, 0.2f, 0.95f) : FLinearColor(1.f, 0.5f, 0.3f, 0.6f);
				const float R = (bLock ? 13.f : 9.f) * U;
				FVector2D L = Scr[i];
				// il rombo non scappa lontano dal bersaglio (vicinissimi e veloci la proiezione impazzisce)
				const FVector2D ToL = L - FVector2D(Sp.X, Sp.Y);
				if (ToL.Size() > 220.f * U || L.ContainsNaN()) { L = FVector2D(Sp.X, Sp.Y) + (L.ContainsNaN() ? FVector2D::ZeroVector : ToL.GetSafeNormal() * 220.f * U); }
				// il rombo dove mirare, e una linea sottile dalla nave al rombo
				DrawLine(L.X - R, L.Y, L.X, L.Y - R, LC, 2.f); DrawLine(L.X, L.Y - R, L.X + R, L.Y, LC, 2.f);
				DrawLine(L.X + R, L.Y, L.X, L.Y + R, LC, 2.f); DrawLine(L.X, L.Y + R, L.X - R, L.Y, LC, 2.f);
				DrawLine(Sp.X, Sp.Y, L.X, L.Y, FLinearColor(LC.R, LC.G, LC.B, 0.3f), 1.f);
				if (bLock)
				{
					if (!P->IsLockedOn()) { Text(FString::Printf(TEXT("TASTO DESTRO: AGGANCIA  (%.1f KM)"), Dist[i] / 100000.f), L.X, L.Y + 16.f * U, LC, 0.42f * U, true); }
				}
			}
		}
	}

	// COMBINAZIONI: la scritta grande sotto il mirino (cresce e sfuma)
	if (!bMenu && P->GetPowerComboTime() > 0.f)
	{
		const float CT = P->GetPowerComboTime();
		const float A = FMath::Clamp(CT / 0.5f, 0.f, 1.f);
		const float Pop = 1.f + FMath::Clamp((CT - 1.5f) / 0.3f, 0.f, 1.f) * 0.5f;
		const FLinearColor C = P->GetPowerComboColor();
		Text(P->GetPowerComboText(), SW * 0.5f + 2.f * U, SH * 0.36f + 2.f * U, FLinearColor(0.f, 0.f, 0.f, 0.7f * A), 1.1f * Pop * U, true);
		Text(P->GetPowerComboText(), SW * 0.5f, SH * 0.36f, FLinearColor(C.R, C.G, C.B, A), 1.1f * Pop * U, true);
		Text(TEXT("+15 ENERGIA"), SW * 0.5f, SH * 0.36f + 38.f * U, FLinearColor(1.f, 1.f, 1.f, 0.8f * A), 0.5f * U, true);
	}

	// POTENZIAMENTI: "GELO SALE AL RANGO II", in alto, con tre stelline
	if (!bMenu && P->GetRankUpTime() > 0.f)
	{
		const float RT = P->GetRankUpTime();
		const float A = FMath::Clamp(RT / 0.6f, 0.f, 1.f);
		const float Pop = 1.f + FMath::Clamp((RT - 3.1f) / 0.4f, 0.f, 1.f) * 0.6f;
		const FLinearColor C = P->GetRankUpColor();
		const float RY = SH * 0.3f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * A), SW * 0.5f - 330.f * U, RY - 30.f * U, 660.f * U, 84.f * U);
		DrawRect(FLinearColor(C.R, C.G, C.B, 0.9f * A), SW * 0.5f - 330.f * U, RY - 30.f * U, 660.f * U, 3.f * U);
		Text(P->GetRankUpText(), SW * 0.5f, RY, FLinearColor(C.R, C.G, C.B, A), 1.f * Pop * U, true);
		Text(TEXT("ENERGIA PIENA"), SW * 0.5f, RY + 34.f * U, FLinearColor(1.f, 1.f, 1.f, 0.8f * A), 0.45f * U, true);
	}

	// POTERI: il bordo dello schermo si accende del colore del potere appena lanciato; lo SCUDO lascia una cornice blu
	if (!bMenu && (P->GetCastFlash() > 0.f || P->GetShieldTime() > 0.f))
	{
		const bool bSh = P->GetShieldTime() > 0.f;
		const FLinearColor PC = EyeItems::PowerColor(bSh && P->GetCastFlash() <= 0.f ? EyeItems::P_Shield : P->GetPower());
		const float A = FMath::Max(P->GetCastFlash() * 0.35f, bSh ? 0.12f + 0.05f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 4.f) : 0.f);
		const float B = 60.f * U;
		for (int32 k = 0; k < 6; ++k)
		{
			const float Ak = A * (1.f - k / 6.f);
			const float O = k * B / 6.f;
			const FLinearColor C(PC.R, PC.G, PC.B, Ak * 0.5f);
			DrawRect(C, 0.f, O, SW, B / 6.f);
			DrawRect(C, 0.f, SH - O - B / 6.f, SW, B / 6.f);
			DrawRect(C, O, 0.f, B / 6.f, SH);
			DrawRect(C, SW - O - B / 6.f, 0.f, B / 6.f, SH);
		}
		if (bSh) { Text(FString::Printf(TEXT("SCUDO  %.0f S"), P->GetShieldTime()), SW * 0.5f, SH * 0.82f, FLinearColor(0.5f, 0.75f, 1.f, 0.9f), 0.5f * U, true); }
	}

	if (P->IsCarWheelOpen() && !bMenu) { DrawCarWheel(P); }

	// La ruota dei POTERI (tenendo Q): i 4 equipaggiati, uno per lato, del colore del potere
	if (P->IsPowerWheelOpen() && !P->IsCarWheelOpen() && !bMenu)
	{
		const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f, R = 200.f * U, RX = 330.f * U;   // un ovale: gli spicchi non si toccano
		DrawRect(FLinearColor(0.f, 0.f, 0.03f, 0.45f), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
		for (int32 Sl = 0; Sl < AEyeSurvivor::NumEquip; ++Sl)
		{
			const int32 Pw = P->GetEquipped(Sl);
			const float A = FMath::DegreesToRadians(Sl * 360.f / AEyeSurvivor::NumEquip);
			const float X = CX + FMath::Sin(A) * RX, Y = CY - FMath::Cos(A) * R;
			const bool bPick = P->GetPowerWheelPick() == Pw;
			const FLinearColor PC = EyeItems::PowerColor(Pw);
			const float W = 280.f * U, H = 70.f * U;
			PowerFrame(Pw, X - W * 0.5f, Y - H * 0.5f, W, H, bPick);   // il riquadro animato del potere
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.4f), X - W * 0.5f + 10.f * U, Y - 28.f * U, W - 20.f * U, 58.f * U);   // per leggere le scritte
			if (Pw == P->GetPower()) { DrawRect(FLinearColor(PC.R, PC.G, PC.B, 0.9f), X - W * 0.5f, Y + H * 0.5f - 4.f * U, W, 4.f * U); }
			// POTENZIAMENTI: quanto manca al prossimo rango
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - W * 0.5f + 8.f * U, Y + H * 0.5f - 9.f * U, W - 16.f * U, 3.f * U);
			DrawRect(FLinearColor(1.f, 0.85f, 0.4f, 0.9f), X - W * 0.5f + 8.f * U, Y + H * 0.5f - 9.f * U, (W - 16.f * U) * P->GetRankProgress(Pw), 3.f * U);
			Text(FString::Printf(TEXT("%d  %s"), Sl + 1, EyeItems::PowerName(Pw)), X, Y - 26.f * U, bPick ? FLinearColor::White : PC, 0.55f * U, true);
			Text(EyeItems::PowerDesc(Pw), X, Y - 2.f * U, FLinearColor(0.8f, 0.8f, 0.85f), 0.4f * U, true);
			Text(FString::Printf(TEXT("ENERGIA %.0f   %s"), P->CastCost(Pw), RankTag(P->GetPowerRank(Pw))), X, Y + 16.f * U, P->CanAffordPower(Pw) ? CGold : FLinearColor(1.f, 0.35f, 0.3f), 0.4f * U, true);
		}
		Text(TEXT("POTERI: MUOVI IL MOUSE E LASCIA Q"), CX, CY - 22.f * U, CBone, 0.5f * U, true);
		Text(FString::Printf(TEXT("ENERGIA %.0f / 100"), P->GetPowerEnergy()), CX, CY + 2.f * U, CBone, 0.45f * U, true);
		Text(TEXT("POI TASTO DESTRO PER LANCIARLO"), CX, CY + 26.f * U, CGold, 0.45f * U, true);
		{
			const int32 Pk = P->GetPowerWheelPick();
			if (Pk >= 0 && Pk < EyeItems::P_Num)
			{
				const int32 Rk = P->GetPowerRank(Pk);
				const FString RL = Rk >= AEyeSurvivor::MaxPowerRank ? FString::Printf(TEXT("RANGO III: %s"), AEyeSurvivor::RankPerk(Pk)) : FString::Printf(TEXT("RANGO %s  -  al III: %s"), RankTag(Rk), AEyeSurvivor::RankPerk(Pk));
				Text(RL, CX, CY + 52.f * U, EyeItems::PowerColor(Pk), 0.42f * U, true);
			}
		}
	}

	// Bussola in alto
	{
		const float CX = SW * 0.5f, CY = 34.f * U, HalfW = 340.f * U;
		const float Yaw = P->GetView().Yaw;
		static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SO"), TEXT("O"), TEXT("NO") };
		for (int32 i = 0; i < 72; ++i)
		{
			const float A = i * 5.f;
			const float Rel = FRotator::NormalizeAxis(A - Yaw);
			if (FMath::Abs(Rel) > 60.f) { continue; }
			const float X = CX + Rel / 60.f * HalfW;
			if (i % 9 == 0)
			{
				Text(Names[i / 9], X, CY - 2.f * U, CBone, 0.7f * U, true);
			}
			else
			{
				DrawRect(CDim, X - 1.f, CY + (i % 3 == 0 ? 8.f : 14.f) * U, 2.f, (i % 3 == 0 ? 12.f : 6.f) * U);
			}
		}
		auto Pin = [&](const FVector& World, const TCHAR* Sym, const FLinearColor& C)
		{
			const FVector To = World - P->GetActorLocation();
			const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw);
			const float X = CX + FMath::Clamp(Rel / 60.f, -1.f, 1.f) * HalfW;
			Text(Sym, X, CY + 16.f * U, C, 0.7f * U, true);
		};
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !It->IsHostile() || !It->IsAlerted()) { continue; }
			const FVector To = It->GetActorLocation() - P->GetActorLocation();
			if (To.Size() > 9000.f) { continue; }
			const float Rel = FRotator::NormalizeAxis(To.Rotation().Yaw - Yaw);
			const float X = CX + FMath::Clamp(Rel / 60.f, -1.f, 1.f) * HalfW;
			DrawRect(CBlood, X - 3.f * U, CY + 22.f * U, 6.f * U, 6.f * U);
		}
		if (D && !D->IsWreckLooted() && D->IsShipFound()) { Pin(D->GetShipLocation(), TEXT("^"), FLinearColor(0.4f, 0.8f, 1.f)); }
		FVector Bed, Yard;
		if (Base && Base->GetBed(Bed)) { Pin(Bed, TEXT("L"), CBone); }
		if (Base && Base->GetObjectLocation(EyeItems::B_Shipyard, Yard)) { Pin(Yard, TEXT("N"), FLinearColor(0.4f, 1.f, 0.5f)); }
		FVector Wp;
		FString WpLabel;
		if (EyeTraining::Active()) { if (EyeTraining::GetGoal(Wp)) { Pin(Wp, TEXT("V"), CGold); } }
		else if (Bot && Bot->GetWaypoint(Wp, WpLabel)) { Pin(Wp, TEXT("V"), CGold); }   // l'obiettivo: solo il segno, senza scritta
	}

	// L'ora e il bioma (in alto a destra della bussola)
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this))
	{
		// (Claude di Simo) nell'angolo in alto a destra, con l'orologio (prima toccava la bussola); sotto i punti con la stella
		const FString Clock = FString::Printf(TEXT("%s  %s"), *Sky->GetClock(), Sky->GetHourName());
		const float CW = TextWidth(Clock, 0.6f * U);
		Text(Clock, SW - 30.f * U - CW, 22.f * U + Drop, CBone, 0.6f * U);
		DrawIco(Canvas, EIco::Clock, SW - 30.f * U - CW - 34.f * U, 24.f * U + Drop, 26.f * U, CBone);
	}
	{
		const FString Sc = FString::Printf(TEXT("%d"), P->GetScore());
		const float ScW = TextWidth(Sc, 0.6f * U);
		Text(Sc, SW - 30.f * U - ScW, 58.f * U + Drop, CGold, 0.6f * U);
		DrawIco(Canvas, EIco::Star, SW - 30.f * U - ScW - 34.f * U, 60.f * U + Drop, 26.f * U, CGold);
	}

	// L'obiettivo del ragno (in alto a sinistra)
	const bool bFrontline = EyeFrontline::On(this);   // (Claude di Simo) nella Conquista un obiettivo solo, il suo
	// (Claude di Simo) UNA scheda sola (Terra/EyeHudFocus.h); con ALT GR tutte e due
	FString MTitle, MLine;
	float MProg = -1.f;
	bool bCardBot = false, bCardMis = false;
	if (!bMenu && !bFrontline && !EyeTraining::Active())
	{
		const bool bMis = EyeMissions::GetPanel(MTitle, MLine, MProg);
		FVector To;
		FString ToLabel;
		const bool bNearGoal = Bot && Bot->GetWaypoint(To, ToLabel) && FVector::DistSquared2D(To, P->GetActorLocation()) < FMath::Square(60000.f);
		const EyeHudFocus::ECard Card = EyeHudFocus::Pick(Bot ? Bot->GetObjective() : FString(), bNearGoal, bMis, EyeMissions::InTraining(), EyeMissions::IsLive(), MLine);
		const bool bAll = EyeHudFocus::ShowAll(PlayerOwner) && Card != EyeHudFocus::Siege;
		bCardBot = Bot && !Bot->GetObjective().IsEmpty() && (bAll || Card == EyeHudFocus::Spider);
		bCardMis = bMis && (bAll || Card == EyeHudFocus::Mission || Card == EyeHudFocus::Training);
	}
	if (bCardBot)
	{
		const FString& Obj = Bot->GetObjective();
		const float X = 30.f * U, Y = 24.f * U;
		const float W = FMath::Max(260.f * U, TextWidth(Obj, 0.6f * U) + 30.f * U);
		Panel(X, Y, W, 62.f * U);
		DrawIco(Canvas, EIco::Target, X + 14.f * U, Y + 6.f * U, 20.f * U, CSpiderRed);
		Text(TEXT("OBIETTIVO"), X + 42.f * U, Y + 6.f * U, CSpiderRed, 0.5f * U);
		Text(Obj, X + 14.f * U, Y + 28.f * U, CBone, 0.6f * U);
	}

	// L'inizio guidato e le missioni della fazione (sotto l'obiettivo del ragno)
	{
		if (bCardMis)
		{
			const float X = 30.f * U, Y = (bCardBot ? 94.f : 24.f) * U;
			const float W = FMath::Max(300.f * U, TextWidth(MLine, 0.55f * U) + 30.f * U);
			const FLinearColor CM(0.95f, 0.75f, 0.25f);
			Panel(X, Y, W, 62.f * U);
			Text(MTitle, X + 14.f * U, Y + 6.f * U, CM, 0.5f * U);
			Text(MLine, X + 14.f * U, Y + 28.f * U, CBone, 0.55f * U);
			if (MProg >= 0.f)
			{
				DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X + 14.f * U, Y + 52.f * U, W - 28.f * U, 4.f * U);
				DrawRect(CM, X + 14.f * U, Y + 52.f * U, (W - 28.f * U) * MProg, 4.f * U);
			}
		}
	}

	// (Claude di Manu) il campo d'addestramento, e le ferite: cosa manca, il sangue, come ci si cura (Terra/EyeTraining, EyeBleeding)
	if (!bMenu)
	{
		auto Lines = [&](const FString& Title, const TArray<FString>& L, float Bar, float X, float Y, const FLinearColor& C, float Sc)
		{
			float W = Title.IsEmpty() ? 0.f : TextWidth(Title, 0.5f * U);
			for (const FString& Q : L) { W = FMath::Max(W, TextWidth(Q, Sc * U)); }
			W += 28.f * U;
			const float Row = 44.f * Sc * U, H = (Title.IsEmpty() ? 8.f : 28.f) * U + Row * L.Num() + (Bar >= 0.f ? 16.f : 6.f) * U;
			Panel(X, Y, W, H);
			float Ty = Y + 6.f * U;
			if (!Title.IsEmpty()) { Text(Title, X + 14.f * U, Ty, C, 0.5f * U); Ty += 22.f * U; }
			for (int32 i = 0; i < L.Num(); ++i) { Text(L[i], X + 14.f * U, Ty, i == 0 ? (Title.IsEmpty() ? C : CGold) : CBone, Sc * U); Ty += Row; }
			if (Bar >= 0.f)
			{
				DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X + 14.f * U, Ty + 4.f * U, W - 28.f * U, 5.f * U);
				DrawRect(C, X + 14.f * U, Ty + 4.f * U, (W - 28.f * U) * FMath::Clamp(Bar, 0.f, 1.f), 5.f * U);
			}
			return Y + H;
		};
		FString TTitle;
		TArray<FString> TLines;
		float TBar = -1.f, Low = 390.f * U;   // sotto i messaggi al centro
		if (EyeTraining::GetPanel(P, TTitle, TLines, TBar)) { Low = FMath::Max(Low, Lines(TTitle, TLines, TBar, 30.f * U, 24.f * U, FLinearColor(0.95f, 0.75f, 0.25f), 0.78f) + 16.f * U); }
		if (EyeBleeding::GetPanel(P, TLines, TBar)) { Lines(FString(), TLines, TBar, 30.f * U, EyeFrontline::On(this) ? FMath::Max(float(Low), 552.f * U) : float(Low), EyeBleeding::IsBleeding() ? CBlood : CGold, 0.75f); }
	}

	// (Claude di Manu) il luogo della conquista dove sei: avamposto o torre (Terra/EyePosts.cpp)
	if (!bMenu)
	{
		FString PT, PL;
		float PProg = -1.f;
		int32 POwn = -1;
		if (EyePosts::GetPanel(P, PT, PL, PProg, POwn))
		{
			const float W = FMath::Max(TextWidth(PT, 0.6f * U), TextWidth(PL, 0.5f * U)) + 40.f * U, X = (SW - W) * 0.5f, Y = 176.f * U;
			const FLinearColor PC = POwn >= 0 ? EyeConquest::SideColor(POwn) : CBone;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Y, W, 56.f * U);
			DrawRect(PC, X, Y, W, 3.f * U);
			Text(PT, (SW - TextWidth(PT, 0.6f * U)) * 0.5f, Y + 6.f * U, PC, 0.6f * U);
			Text(PL, (SW - TextWidth(PL, 0.5f * U)) * 0.5f, Y + 29.f * U, CBone, 0.5f * U);
			if (PProg >= 0.f) { DrawRect(EyeConquest::SideColor(P->GetFaction()), X, Y + 51.f * U, W * PProg, 5.f * U); }
		}
	}

	// Le parole del ragno (sottotitolo)
	if (Bot && Bot->GetLineAlpha() > 0.f && !Bot->GetLine().IsEmpty())
	{
		const float A = Bot->GetLineAlpha();
		const FString L = AEyeSpiderBot::RenameText(P, Bot->GetLine());
		// (Claude di Simo) piu' su quando ci sono le barre della nave (prima ci finiva sopra)
		const AEyeWingShip* SubW = AEyeWingShip::PilotedBy(P);
		const bool bBars = SubW || (Base && Base->IsFlying() && !Base->IsWrecking());
		const float Y = SH - (bBars ? 262.f : 225.f) * U;
		// (Claude di Manu) le frasi lunghe vanno a capo: prima finivano sopra i poteri
		TArray<FString> Rows, Words;
		L.ParseIntoArray(Words, TEXT(" "));
		for (const FString& Word : Words)
		{
			const float Room = SW - 780.f * U - (Rows.Num() <= 1 ? 150.f * U : 0.f);
			if (Rows.Num() == 0 || TextWidth(Rows.Last() + TEXT(" ") + Word, 0.75f * U) > Room) { Rows.Add(Word); }
			else { Rows.Last() += TEXT(" ") + Word; }
		}
		if (Rows.Num() == 0) { Rows.Add(L); }
		const FString BotName = FString(AEyeSpiderBot::FormName(P)) + TEXT(":");   // (Claude di Simo) il nome della forma che ha
		const float NameW = TextWidth(BotName + TEXT("  "), 0.75f * U);
		const float Top = Y - (Rows.Num() - 1) * 32.f * U;
		float TotalW = NameW + TextWidth(Rows[0], 0.75f * U);
		for (int32 r = 1; r < Rows.Num(); ++r) { TotalW = FMath::Max(TotalW, TextWidth(Rows[r], 0.75f * U)); }
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f * A), SW * 0.5f - TotalW * 0.5f - 24.f * U, Top - 8.f * U, TotalW + 48.f * U, (44.f + (Rows.Num() - 1) * 32.f) * U);
		for (int32 r = 0; r < Rows.Num(); ++r)
		{
			const float RowW = TextWidth(Rows[r], 0.75f * U) + (r == 0 ? NameW : 0.f), X = SW * 0.5f - RowW * 0.5f, RY = Top + r * 32.f * U;
			if (r == 0) { Text(BotName, X, RY, CSpiderRed * FLinearColor(1, 1, 1, A), 0.75f * U); }
			Text(Rows[r], X + (r == 0 ? NameW : 0.f), RY, CBone * FLinearColor(1, 1, 1, A), 0.75f * U);
		}
	}

	DrawVisor(P);   // la vita, l'energia, l'arma, i poteri: a simboli (Terra/EyeVisor.cpp)

	// Le regole dei pianeti, solo a piedi
	const AEyeTerraBase* HomeB = AEyeTerraBase::Get(this);
	const bool bHomePilot = HomeB && HomeB->IsFlying() && HomeB->GetPilot() == P;
	if (!P->GetDriving() && !P->IsTankGunner() && !AEyeGiant::PilotedBy(this, P) && !bHomePilot && !AEyeWingShip::PilotedBy(P))
	{
		// (Claude di Simo) LE REGOLE DEI PIANETI: calore, filtri, fresco, ossigeno, la foresta che guarda
		{
			FString RL; FLinearColor RC; float RV = 0.f;
			if (!bMenu && EyePlanetRules::Meter(P, RL, RC, RV))
			{
				const float RX0 = 28.f * U, RY0 = SH - 196.f * U, RW = 300.f * U;
				const float Beat = RV < 0.25f && !RL.StartsWith(TEXT("LA FORESTA")) ? 0.6f + 0.4f * FMath::Sin(T * 9.f) : 1.f;
				Text(RL, RX0, RY0 - 24.f * U, FLinearColor(RC.R, RC.G, RC.B, Beat), 0.5f * U);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), RX0, RY0, RW, 11.f * U);
				DrawRect(FLinearColor(RC.R, RC.G, RC.B, Beat), RX0, RY0, RW * RV, 11.f * U);
			}
		}
	}

	if (bMenu)
	{
		return;
	}

	// Incoming cruiser fire: point towards the most urgent sight line.
	if (const AEyeSkyWar* Battle=AEyeSkyWar::Get(this); Battle && Battle->LocalThreats>0 && !P->IsDead())
	{
		const float Danger=Battle->LocalLock;
		const float Angle=FMath::DegreesToRadians(float(FRotator::NormalizeAxis((Battle->ThreatOrigin-P->GetActorLocation()).Rotation().Yaw-P->GetView().Yaw)));
		const FVector2D Axis(FMath::Sin(Angle),-FMath::Cos(Angle)), Side(-Axis.Y,Axis.X);
		const FVector2D Tip=FVector2D(SW*.5,SH*.5)+Axis*(86.*U);
		const FLinearColor Signal(1.f,0.68f-0.55f*Danger,0.1f,0.95f);
		for (int32 Sign : {-1,1})
		{
			const FVector2D Edge=Tip-Axis*(11.*U)+Side*(9.*U*Sign);
			DrawLine(Tip.X,Tip.Y,Edge.X,Edge.Y,Signal,3.f*U);
		}
		const float X=SW*0.5f-112.f*U, Y=SH*0.28f;
		DrawRect(FLinearColor(.018f,.019f,.035f,.88f),X,Y,224.f*U,32.f*U);
		DrawRect(Signal,X,Y+29.f*U,224.f*U*Danger,3.f*U);
		Text(FString::Printf(TEXT("SOTTO MIRA   /   %d"),Battle->LocalThreats),SW*.5f,Y+5.f*U,Signal,.52f*U,true);
	}

	// Al volante: tachimetro e comandi; il mirino solo sul carro (il cannone)
	const AEyeVehicle* Veh = P->GetDriving() ? P->GetDriving() : (P->IsTankGunner() ? P->GetPassengerOf() : nullptr);
	const bool bRide = DrawRide(P);   // (Claude di Simo) la sagoma del mezzo, le sue armi, i tasti
	if (Veh)
	{
		const bool bTank = Veh->GetKind() == EEyeVehicleKind::Tank;
		if (Veh->IsGunship() || Veh->IsNaval())
		{
			// (Claude di Simo) la cannoniera: il mirino (il resto lo dice la sagoma)
			const float CX = SW * 0.5f, CY = SH * 0.5f;
			const FLinearColor C = EyeConquest::SideColor(Veh->GetMechFaction()).CopyWithNewOpacity(0.95f);
			for (const float Sg : { -1.f, 1.f })
			{
				DrawLine(CX + Sg * 9.f * U, CY, CX + Sg * 24.f * U, CY, C, 2.f);
				DrawLine(CX + Sg * 34.f * U, CY - 14.f * U, CX + Sg * 34.f * U, CY + 14.f * U, C, 2.f);
			}
			DrawRect(C, CX - 1.5f, CY - 1.5f, 3.f, 3.f);
		}
		if (bTank || Veh->IsMech())
		{
			const float CX = SW * 0.5f, CY = SH * 0.5f;
			const FLinearColor C(1.f, 0.6f, 0.2f, 0.9f);
			DrawLine(CX - 22.f * U, CY, CX - 8.f * U, CY, C, 2.f);
			DrawLine(CX + 8.f * U, CY, CX + 22.f * U, CY, C, 2.f);
			DrawLine(CX, CY + 8.f * U, CX, CY + 22.f * U, C, 2.f);
			for (int32 k = 1; k <= 3; ++k) { DrawLine(CX - 5.f * U, CY + (8.f + k * 10.f) * U, CX + 5.f * U, CY + (8.f + k * 10.f) * U, C, 1.f); }
			const float R = Veh->GetReload01();
			if (R > 0.f) { DrawRect(C, CX - 30.f * U, CY + 50.f * U, 60.f * U * (1.f - R), 4.f * U); }
		}
	}

	// Mirino
	if (!bScoped && !Veh)
	{
		const float CX = SW * 0.5f, CY = SH * 0.5f;
		const FLinearColor C(0.95f, 0.92f, 0.85f, 0.85f);
		if (P->IsBuilding())
		{
			DrawRect(C, CX - 2.f, CY - 2.f, 4.f, 4.f);
		}
		else if (G.bMelee)
		{
			DrawLine(CX - 6.f * U, CY - 6.f * U, CX + 6.f * U, CY + 6.f * U, C, 2.f);
			DrawLine(CX + 6.f * U, CY - 6.f * U, CX - 6.f * U, CY + 6.f * U, C, 2.f);
		}
		else
		{
			DrawSight(P, CX, CY);   // (Claude di Simo) una forma per famiglia di armi (Terra/EyeGunFeel)
		}
	}
	DrawBars(P);

	{
		const float CX = SW * 0.5f, CY = SH * 0.5f;
		if (P->GetHitMarker() > 0.f)
		{
			const float Pulse = FMath::Clamp(P->GetHitMarker() / (P->GetHitMarkerKill() ? 0.45f : 0.25f), 0.f, 1.f);
			FLinearColor HC = P->GetHitMarkerKill() ? FLinearColor(1.f,0.17f,0.07f) : FLinearColor::White;
			HC.A = FMath::Min(1.f, Pulse * 3.f);
			const float S = (11.f + 9.f * Pulse * Pulse) * U;
			for (int32 i = 0; i < 4; ++i)
			{
				const float SX = (i % 2) ? 1.f : -1.f, SY = (i / 2) ? 1.f : -1.f;
				DrawLine(CX + SX * S * 0.5f, CY + SY * S * 0.5f, CX + SX * S * 1.3f, CY + SY * S * 1.3f, HC, 2.5f);
			}
		}
		if (P->GetExecuteTarget() && !P->IsExecuting())
		{
			Text(P->GetFaction() == 2 ? TEXT("[E] ESECUZIONE   TIENI PREMUTO: LO MANGI VIVO") : TEXT("[E] ESECUZIONE   TIENI PREMUTO: FATALITY"), CX, CY + 90.f * U, CBlood, (0.95f + 0.08f * FMath::Sin(P->GetWorld()->GetTimeSeconds() * 9.f)) * U, true);
		}
		else if (P->HasMealNear())
		{
			Text(TEXT("TIENI [E]: MANGIA IL CORPO E TI CURI"), CX, CY + 90.f * U, CBlood, (0.95f + 0.08f * FMath::Sin(P->GetWorld()->GetTimeSeconds() * 9.f)) * U, true);
		}
		else if (!P->GetUsePrompt().IsEmpty())
		{
			// (Claude di Simo) "[F] RAGNO: ZAINO..." diventa un tasto F disegnato e la frase su una striscia scura,
			// piu' sotto il mirino (non copre quello che guardi) e piu' grande
			FString Key, Rest = AEyeSpiderBot::RenameText(P, P->GetUsePrompt());
			if (Rest.StartsWith(TEXT("[")))
			{
				int32 Close = INDEX_NONE;
				if (Rest.FindChar(TEXT(']'), Close) && Close > 1 && Close < 12)
				{
					Key = Rest.Mid(1, Close - 1);
					Rest = Rest.Mid(Close + 1).TrimStart();
				}
			}
			const float S = 0.62f * U;
			const float KW = Key.IsEmpty() ? 0.f : FMath::Max(TextWidth(Key, S) + 20.f * S, 40.f * S) + 12.f * S;
			const float TW = TextWidth(Rest, S);
			const float W = KW + TW + 36.f * S, H = 54.f * S;
			const float X = CX - W * 0.5f, Y = CY + 90.f * U;
			Panel(X, Y, W, H);
			if (!Key.IsEmpty()) { KeyCap(Key, X + 18.f * S, Y + 8.f * S, S); }
			Text(Rest, X + 18.f * S + KW, Y + 13.f * S, FLinearColor::White, S);
		}
	}

	// (Claude di Simo) SCUDO e SCAFO della nave che guidi (la navetta, o la nave-casa in volo): due barre in basso
	{
		const AEyeSurvivor* BarMe = Cast<AEyeSurvivor>(GetOwningPawn());
		const AEyeWingShip* BarW = AEyeWingShip::Mine(this);
		const AEyeTerraBase* BarB = AEyeTerraBase::Get(this);
		float Sh = -1.f, Hu = -1.f;
		if (BarW && BarMe && AEyeWingShip::PilotedBy(BarMe) == BarW) { Sh = BarW->GetShield(); Hu = BarW->GetHull(); }
		else if (BarB && BarB->IsFlying() && !BarB->IsWrecking()) { Sh = BarB->GetShipShield(); Hu = BarB->GetShipHull(); }
		if (Hu >= 0.f && !bRide)
		{
			// (Claude di Simo) HUD RIFATTO: lo scudo e la nave disegnati a sinistra, il numero a destra
			const float BW = 360.f * U, BX = SW * 0.5f - BW * 0.5f;
			const float Y1 = SH - 206.f * U, Y2 = SH - 182.f * U;
			const FLinearColor ShC(0.3f, 0.7f, 1.f), HuC = Hu < 25.f ? FLinearColor(1.f, 0.15f, 0.1f) : FLinearColor(0.9f, 0.85f, 0.8f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), BX, Y1, BW, 12.f * U);
			DrawRect(ShC, BX, Y1, BW * FMath::Clamp(Sh / 100.f, 0.f, 1.f), 12.f * U);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), BX, Y2, BW, 12.f * U);
			DrawRect(HuC, BX, Y2, BW * FMath::Clamp(Hu / 100.f, 0.f, 1.f), 12.f * U);
			DrawIco(Canvas, EIco::Shield, BX - 30.f * U, Y1 - 5.f * U, 21.f * U, ShC);
			DrawIco(Canvas, EIco::Hull, BX - 30.f * U, Y2 - 5.f * U, 21.f * U, HuC);
			Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(Sh)), BX + BW + 10.f * U, Y1 - 6.f * U, ShC, 0.5f * U);
			Text(FString::Printf(TEXT("%d"), FMath::RoundToInt(Hu)), BX + BW + 10.f * U, Y2 - 6.f * U, HuC, 0.5f * U);
		}
	}
	// La nave-casa in volo: quota, velocita', autopilota
	if (const AEyeTerraBase* SB = AEyeTerraBase::Get(this); SB && SB->IsFlying())
	{
		const int32 Hull = FMath::RoundToInt(SB->GetShipHull());
		const FString L1 = SB->IsWrecking()
			? FString(TEXT("NAVE-CASA DISTRUTTA: PRECIPITA!"))
			: FString::Printf(TEXT("NAVE-CASA   QUOTA %d m   %d km/h   SCAFO %d%%   MOTORI %d%%   %s"), FMath::RoundToInt(SB->GetShipAltitude() / 100.f), FMath::RoundToInt(SB->GetShipSpeed() * 0.036f), Hull, FMath::RoundToInt(SB->GetEngineHealth() * 100.f), SB->IsLanding() ? TEXT("ATTERRAGGIO") : (SB->IsAutopilot() ? TEXT("AUTOPILOTA") : (SB->IsHyper() ? TEXT("IPERVELOCITA'") : TEXT("MANUALE"))));
		const FLinearColor C1 = (SB->IsWrecking() || Hull < 25) ? FLinearColor(1.f, 0.15f, 0.1f) : (SB->IsAutopilot() ? CBone : FLinearColor(1.f, 0.55f, 0.2f));
		// (Claude di Simo) HUD RIFATTO: lo stato su una riga, sotto i comandi con i tasti disegnati (prima una riga lunghissima)
		const bool bMine = SB->GetPilot() == P;   // chi guida ha la sagoma
		if (!bMine) { Text(L1, SW * 0.5f, SH - 122.f * U, C1, 0.65f * U, true); }
		if (bMine) {}
		else if (SB->IsPiloting())
		{
			if (PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::RightAlt))
			{
				KeyHints({ { TEXT("MOUSE"), TEXT("PRUA") }, { TEXT("A/D"), TEXT("VIRATA") }, { TEXT("W/S"), TEXT("VELOCITA'") }, { TEXT("SHIFT"), TEXT("SPINTA") }, { TEXT("J"), TEXT("IPERVELOCITA' / SALTO") } }, SW * 0.5f, SH - 86.f * U, 0.48f * U);
			KeyHints({ { TEXT("CLIC"), TEXT("CANNONI") }, { TEXT("V"), TEXT("VISTA") }, { TEXT("L"), TEXT("ATTERRA") }, { TEXT("F"), TEXT("ALZATI") } }, SW * 0.5f, SH - 50.f * U, 0.48f * U);
			}
			else
			{
				KeyHints({ { TEXT("CLIC"), TEXT("FUOCO") }, { TEXT("L"), TEXT("ATTERRA") }, { TEXT("B"), TEXT("BATTAGLIE") }, { TEXT("F"), TEXT("ALZATI") }, { TEXT("ALT GR"), TEXT("TIENI PER I COMANDI") } }, SW*0.5f, SH-50.f*U, 0.54f*U);
			}
		}
		else
		{
			KeyHints({ { TEXT("F"), TEXT("IN PLANCIA: GUIDA") }, { TEXT("F"), TEXT("AI FIANCHI: CANNONI") }, { TEXT("P"), TEXT("AUTOPILOTA") } }, SW * 0.5f, SH - 50.f * U, 0.48f * U);
		}
		// l'energia stellare raccolta dalle vele
		if (!bMine)
		{
		const FLinearColor EC(1.f, 0.8f, 0.35f);
		const float BW = 360.f * U, BX = SW * 0.5f - BW * 0.5f, BY = SH - 158.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), BX, BY, BW, 12.f * U);
		DrawRect(SB->GetEnergy() >= 30.f ? EC : CBlood, BX, BY, BW * SB->GetEnergy() / 100.f, 12.f * U);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.6f), BX + BW * 0.3f, BY - 3.f * U, 2.f * U, 18.f * U);   // il segno del salto (30)
		DrawIco(Canvas, EIco::Bolt, BX - 30.f * U, BY - 5.f * U, 21.f * U, EC);   // (Claude di Simo) l'energia stellare: il fulmine e il numero
		Text(FString::Printf(TEXT("%d"), FMath::FloorToInt(SB->GetEnergy())), BX + BW + 10.f * U, BY - 6.f * U, EC, 0.5f * U);
		// (Claude di Simo) le vele sono alla luce?
		if (!SB->IsWarping() && SB->GetEnergy() < 99.5f)
		{
			const float Lt = SB->GetSailLight();
			Text(Lt > 1.25f ? TEXT("VELE IN PIENA LUCE") : Lt > 0.3f ? TEXT("VELE ALLA LUCE") : TEXT("VELE IN OMBRA: CERCA L'OCCHIO"), BX + BW + 52.f * U, BY - 5.f * U, Lt > 0.3f ? EC : FLinearColor(0.55f, 0.65f, 0.85f), 0.45f * U);
		}
		}
		// il salto: la carica (J tenuto) e il tunnel
		if (SB->GetWarpCharge() > 0.f || SB->IsWarping())
		{
			// SISTEMA: nel viaggio la barra e' il cammino fatto
			const float C = SB->IsWarping() ? (SB->IsVoyage() ? SB->GetWarpTime() / SB->GetWarpLength() : 1.f) : SB->GetWarpCharge();
			DrawRect(FLinearColor(0.6f, 0.8f, 1.f, 0.9f), SW * 0.5f - 200.f * U, SH * 0.5f + 70.f * U, 400.f * U * C, 6.f * U);
			const FString WarpText = !SB->IsWarping() ? FString(TEXT("CARICA DEL VIAGGIO..."))
				: SB->IsVoyage() ? FString::Printf(TEXT("OLTRE LA LUCE: %s  -  %d s"), *EyeTerra::BodyName(SB->GetWarpTarget()), FMath::CeilToInt(SB->GetWarpLength() - SB->GetWarpTime()))
				: FString::Printf(TEXT("OLTRE LA LUCE: %s"), *EyeTerra::BodyName(SB->GetWarpTarget()));
			Text(WarpText, SW * 0.5f, SH * 0.5f + 84.f * U, FLinearColor(0.7f, 0.85f, 1.f), 0.8f * U, true);
		}
		// i pianeti nel cielo dello spazio: nome, che cosa sono, J su quello che guardi
		if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this); Sp && !SB->IsWarping())
		{
			const APlayerController* PC = GetOwningPlayerController();
			const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
			for (const AEyeTerraSpace::FPlanetMark& M : Sp->GetPlanetMarks())
			{
				const FVector S = Canvas->Project(Cam + M.Dir * AEyeTerraSpace::PlanetDistance);
				if (S.Z <= 0.f) { continue; }
				const EyeTerra::FPlanetInfo& PI2 = EyeTerra::Planet(M.Index);
				const bool bAim = Sp->GetAimedPlanet() == M.Index;
				const FLinearColor C = bAim ? FLinearColor(0.7f, 0.9f, 1.f) : FLinearColor(PI2.Atmo.R, PI2.Atmo.G, PI2.Atmo.B, 0.7f);
				const FString Eta = FString::Printf(TEXT("  VIAGGIO %d s"), FMath::RoundToInt(Sp->VoyageSeconds(EyeTerra::PlanetAtWorld(Cam.X), M.Index)));
				if (!bAim) { continue; }   // (Manu) il nome solo del pianeta che guardi, non di tutti
				Text(FString::Printf(TEXT("%s  %.0f km%s"), *PI2.Name, (float)(M.Distance / 100000.0), *Eta), S.X, S.Y - 30.f * U, C, (bAim ? 0.8f : 0.55f) * U, true);
				if (bAim)
				{
					Text(PI2.Desc, S.X, S.Y + 4.f * U, CBone, 0.5f * U, true);
					Text(SB->IsPiloting() ? (AEyeTerraSpace::InOrbit(this) ? TEXT("TIENI J: VIAGGIO FRA I PIANETI (30 ENERGIA)") : TEXT("SALI IN ORBITA (2,5 KM) PER IL VIAGGIO")) : TEXT("IN PLANCIA: J PER IL VIAGGIO"), S.X, S.Y + 30.f * U, FLinearColor(0.7f, 0.9f, 1.f), 0.55f * U, true);
				}
			}
			// SISTEMA: l'Occhio puntato
			if (Sp->GetAimedPlanet() == EyeTerra::EyeBody)
			{
				Text(TEXT("L'OCCHIO  -  LA STELLA DEL SISTEMA. AVVICINARSI BRUCIA LA NAVE"), SW * 0.5f, SH * 0.5f - 60.f * U, FLinearColor(1.f, 0.65f, 0.3f), 0.7f * U, true);
			}
		}
		if (SB->IsPiloting())
		{
			// il mirino dei cannoni di prua
			const float CX = SW * 0.5f, CY = SH * 0.5f;
			for (int32 i = 0; i < 4; ++i)
			{
				const float A = i * HALF_PI + PI * 0.25f;
				DrawLine(CX + FMath::Cos(A) * 10.f * U, CY + FMath::Sin(A) * 10.f * U, CX + FMath::Cos(A) * 22.f * U, CY + FMath::Sin(A) * 22.f * U, FLinearColor(1.f, 0.6f, 0.25f, 0.8f), 2.f);
			}
		}
	}
	// la nave in arrivo (K)
	if (const AEyeTerraBase* CB = AEyeTerraBase::Get(this); CB && CB->IsComing() && CB->IsFlying())
	{
		const FVector Sc = Canvas->Project(CB->GetShipCenter());
		if (Sc.Z > 0.f)
		{
			Text(FString::Printf(TEXT("LA NAVE  %d m"), FMath::RoundToInt(FVector::Dist(CB->GetShipCenter(), P->GetActorLocation()) / 100.f)), Sc.X, Sc.Y, FLinearColor(1.f, 0.8f, 0.35f), 0.6f * U, true);
		}
	}
	// L'EDITOR DELLA NAVE: catalogo per categorie a sinistra, la scheda della nave a destra, i tasti in basso
	if (const AEyeTerraBase* EB = AEyeTerraBase::Get(this); EB && EB->IsEditing())
	{
		const FLinearColor CatCol[] = { FLinearColor(0.3f, 1.f, 0.4f), FLinearColor(0.35f, 0.6f, 1.f), FLinearColor(1.f, 0.35f, 0.2f), FLinearColor(1.f, 0.65f, 0.1f), FLinearColor(0.9f, 0.5f, 1.f) };
		const FLinearColor CPanelE(0.015f, 0.02f, 0.03f, 0.86f), CLine(0.35f, 0.5f, 0.6f, 0.6f);
		const int32 Cat = EB->GetEditCategory();
		const FLinearColor Acc = CatCol[FMath::Clamp(Cat, 0, 4)];
		// --- il titolo ---
		DrawRect(CPanelE, SW * 0.5f - 300.f * U, 20.f * U, 600.f * U, 58.f * U);
		DrawRect(Acc, SW * 0.5f - 300.f * U, 68.f * U, 600.f * U, 2.f * U);
		Text(TEXT("HANGAR  -  EDITOR DELLA NAVE"), SW * 0.5f, 26.f * U, CBone, 0.8f * U, true);
		Text(TEXT("QUI NESSUNO TI ATTACCA   -   N PER USCIRE"), SW * 0.5f, 52.f * U, FLinearColor(0.45f, 1.f, 0.55f), 0.55f * U, true);
		// --- il catalogo ---
		const float PX = 30.f * U, PW = 470.f * U;
		float Y = SH * 0.2f;
		const int32 NC = AEyeTerraBase::NumEditCategories();
		TArray<FString> Names, Desc;
		TArray<uint8> Blocks;
		EB->GetEditPieces(Cat, Names, Desc, Blocks);
		const float PH = (112.f + Names.Num() * 64.f + 70.f) * U;
		DrawRect(CPanelE, PX, Y, PW, PH);
		DrawRect(Acc, PX, Y, 4.f * U, PH);
		Text(TEXT("CATALOGO"), PX + 18.f * U, Y + 10.f * U, CDim, 0.5f * U);
		// le schede delle categorie (1-5)
		const float TW = (PW - 24.f * U) / NC;
		for (int32 c = 0; c < NC; ++c)
		{
			const float TX = PX + 12.f * U + c * TW;
			const bool bOn = c == Cat;
			DrawRect(bOn ? CatCol[c] * FLinearColor(1, 1, 1, 0.3f) : FLinearColor(1.f, 1.f, 1.f, 0.05f), TX + 2.f * U, Y + 40.f * U, TW - 4.f * U, 52.f * U);
			if (bOn) { DrawRect(CatCol[c], TX + 2.f * U, Y + 90.f * U, TW - 4.f * U, 3.f * U); }
			Text(FString::Printf(TEXT("%d"), c + 1), TX + TW * 0.5f, Y + 43.f * U, bOn ? CatCol[c] : CDim, 0.5f * U, true);
			FString N = AEyeTerraBase::EditCategoryName(c);
			if (N.Len() > 7) { N = N.Left(6) + TEXT("."); }
			Text(N, TX + TW * 0.5f, Y + 66.f * U, bOn ? CBone : CDim, 0.5f * U, true);
		}
		// i pezzi: il colore del blocco, il nome, a cosa serve
		float RY = Y + 108.f * U;
		for (int32 i = 0; i < Names.Num(); ++i)
		{
			// (Claude di Simo) come l'ARSENALE: una riga per pezzo, la striscia del colore, nome e uso, a destra "IN MANO"
			const bool bSel = i == EB->GetEditPickInCat();
			FLinearColor BC = EyeTerra::Block(Blocks[i]).Color;
			BC = BC.GetClamped() * 1.6f + FLinearColor(0.05f, 0.05f, 0.05f, 0.f);
			BC.A = 1.f;
			DrawRect(bSel ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), PX + 10.f * U, RY, PW - 20.f * U, 58.f * U);
			DrawRect(BC, PX + 10.f * U, RY, 6.f * U, 58.f * U);
			if (bSel) { DrawRect(Acc, PX + 10.f * U, RY + 56.f * U, PW - 20.f * U, 2.f * U); }
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), PX + 26.f * U, RY + 12.f * U, 34.f * U, 34.f * U);
			DrawRect(BC, PX + 29.f * U, RY + 15.f * U, 28.f * U, 28.f * U);
			Text(Names[i], PX + 74.f * U, RY + 4.f * U, bSel ? CGold : CBone, 0.6f * U);
			Text(Desc[i], PX + 74.f * U, RY + 32.f * U, bSel ? Acc : CDim, 0.46f * U);
			const FString Tag = bSel ? FString(TEXT("IN MANO")) : FString::Printf(TEXT("%d"), i + 1);
			Text(Tag, PX + PW - 22.f * U - TextWidth(Tag, 0.5f * U), RY + 6.f * U, bSel ? CGold : CDim, 0.5f * U);
			RY += 64.f * U;
		}
		Text(TEXT("1-5 categoria   ROTELLA / Q-E pezzo"), PX + PW * 0.5f, RY + 18.f * U, CDim, 0.5f * U, true);
		// (Claude di Simo) lo stile di cannoni, laser e propulsori
		Text(FString::Printf(TEXT("[R] STILE DI ARMI E MOTORI:  %s"), *(EB->GetEditStyle() == 0 ? FString::Printf(TEXT("DELLA NAVE (%s)"), *AEyeTerraBase::MountStyleName(EB->GetAutoStyle())) : AEyeTerraBase::MountStyleName(EB->GetEditStyle()))), PX + PW * 0.5f, RY + 44.f * U, Acc, 0.55f * U, true);
		// --- la scheda della nave ---
		const FEyeShipStats St = EB->GetShipStats();
		const float SX = SW - 30.f * U - 400.f * U, SWd = 400.f * U;
		const float SY = SH * 0.2f;
		DrawRect(CPanelE, SX, SY, SWd, 425.f * U);
		DrawRect(CLine, SX, SY, SWd, 2.f * U);
		Text(TEXT("LA TUA NAVE"), SX + 18.f * U, SY + 10.f * U, CDim, 0.5f * U);
		auto Row = [&](int32 R, const TCHAR* Label, const FString& Val, const FLinearColor& C, float Bar)
		{
			const float RY2 = SY + (52.f + R * 54.f) * U;
			Text(Label, SX + 18.f * U, RY2, CBone, 0.56f * U);
			Text(Val, SX + SWd - 18.f * U - TextWidth(Val, 0.56f * U), RY2, C, 0.56f * U);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.07f), SX + 18.f * U, RY2 + 28.f * U, SWd - 36.f * U, 5.f * U);
			DrawRect(C, SX + 18.f * U, RY2 + 28.f * U, (SWd - 36.f * U) * FMath::Clamp(Bar, 0.f, 1.f), 5.f * U);
		};
		Row(0, TEXT("BLOCCHI AGGIUNTI"), FString::FromInt(St.Blocks), CatCol[0], St.Blocks / 300.f);
		Row(1, TEXT("CORAZZA"), FString::Printf(TEXT("%d + %d pesante"), St.Armor, St.HeavyArmor), CatCol[1], (St.Armor + St.HeavyArmor * 2.f) / 120.f);
		Row(2, TEXT("CANNONI"), FString::FromInt(St.Cannons), CatCol[2], St.Cannons / 6.f);
		Row(3, TEXT("TORRETTE LASER"), FString::FromInt(St.Lasers), CatCol[2], St.Lasers / 4.f);
		Row(4, TEXT("PROPULSORI"), FString::FromInt(St.Thrusters), CatCol[3], St.Thrusters / 10.f);
		Row(5, TEXT("VELOCITA'"), FString::Printf(TEXT("+%d%%"), FMath::RoundToInt(St.SpeedBonus * 100.f)), CatCol[3], St.SpeedBonus / 0.6f);
		Text(St.Cannons + St.Lasers > 0 ? TEXT("In plancia LMB: sparano le TUE armi") : TEXT("Senza armi: sparano i cannoni di prua"), SX + SWd * 0.5f, SY + 388.f * U, CDim, 0.46f * U, true);
		// --- i tasti ---
		const float BY = SH - 70.f * U;
		// (Claude di Simo) i tasti disegnati, e G SALVA: la nave diventa quella predefinita (torna anche dopo "nuova partita")
		DrawRect(CPanelE, SW * 0.5f - 680.f * U, BY - 6.f * U, 1360.f * U, 50.f * U);
		KeyHints({ { TEXT("WASD"), TEXT("VOLA") }, { TEXT("SHIFT"), TEXT("VELOCE") }, { TEXT("CLIC"), TEXT("METTI") }, { TEXT("DESTRO"), TEXT("TOGLI") }, { TEXT("G"), TEXT("SALVA") }, { TEXT("6 7 8"), TEXT("MODELLO") }, { TEXT("N"), TEXT("ESCI") } }, SW * 0.5f, BY, 0.5f * U);
		const float Ago = EB->GetDefaultSavedAgo();
		if (Ago >= 0.f && Ago < 3.f)
		{
			const float SA = FMath::Clamp((3.f - Ago) / 0.5f, 0.f, 1.f);
			const FLinearColor GC(0.4f, 1.f, 0.5f, SA);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f * SA), SW * 0.5f - 300.f * U, BY - 66.f * U, 600.f * U, 48.f * U);
			DrawRect(GC, SW * 0.5f - 300.f * U, BY - 66.f * U, 600.f * U, 3.f * U);
			Text(FString::Printf(TEXT("SALVATA NEL MODELLO %d: ORA E' LA TUA NAVE PREDEFINITA"), EB->GetShipSlot() + 1), SW * 0.5f, BY - 56.f * U, GC, 0.6f * U, true);
		}
		// (Claude di Simo) I MODELLI: tre caselle, quello montato acceso; cambiandolo, un avviso
		{
			const float MW = 150.f * U, MH = 40.f * U, MY = BY - 124.f * U;
			for (int32 m = 0; m < 3; ++m)
			{
				const float MX = SW * 0.5f + (m - 1) * (MW + 12.f * U) - MW * 0.5f;
				const bool bOn = EB->GetShipSlot() == m;
				const bool bUsed = EB->IsShipSlotUsed(m);
				DrawRect(bOn ? FLinearColor(0.1f, 0.25f, 0.15f, 0.85f) : CPanelE, MX, MY, MW, MH);
				DrawRect(bOn ? FLinearColor(0.4f, 1.f, 0.5f) : FLinearColor(1.f, 1.f, 1.f, 0.15f), MX, MY + MH - 3.f * U, MW, 3.f * U);
				Text(FString::Printf(TEXT("%d  MODELLO %d"), m + 6, m + 1), MX + MW * 0.5f, MY + 4.f * U, bOn ? FLinearColor(0.6f, 1.f, 0.7f) : (bUsed ? CBone : CDim), 0.42f * U, true);
				Text(bUsed ? TEXT("salvato") : TEXT("vuoto"), MX + MW * 0.5f, MY + 21.f * U, CDim, 0.34f * U, true);
			}
			const float SAgo = EB->GetSlotChangedAgo();
			if (SAgo >= 0.f && SAgo < 3.f && !(Ago >= 0.f && Ago < 3.f))
			{
				const float SA = FMath::Clamp((3.f - SAgo) / 0.5f, 0.f, 1.f);
				const FLinearColor MC(0.5f, 0.85f, 1.f, SA);
				const FString MT = EB->WasSlotEmpty() ? FString::Printf(TEXT("MODELLO %d VUOTO: LA NAVE DI BASE. COSTRUISCI E PREMI G"), EB->GetShipSlot() + 1) : FString::Printf(TEXT("MODELLO %d MONTATO: ORA E' LA TUA NAVE PREDEFINITA"), EB->GetShipSlot() + 1);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f * SA), SW * 0.5f - 380.f * U, BY - 66.f * U, 760.f * U, 48.f * U);
				DrawRect(MC, SW * 0.5f - 380.f * U, BY - 66.f * U, 760.f * U, 3.f * U);
				Text(MT, SW * 0.5f, BY - 56.f * U, MC, 0.56f * U, true);
			}
		}
		// il mirino del cantiere
		DrawRect(Acc, SW * 0.5f - 10.f * U, SH * 0.5f - 1.f * U, 20.f * U, 2.f * U);
		DrawRect(Acc, SW * 0.5f - 1.f * U, SH * 0.5f - 10.f * U, 2.f * U, 20.f * U);
	}
	if (!bRide && P->IsCloaked()) { DrawRect(FLinearColor(0.1f, 0.5f, 0.15f, 0.1f), 0, 0, SW, SH); }   // MIMETISMO

	// Costruzione: cosa stai piazzando
	if (P->IsBuilding())
	{
		const EyeItems::FBlueprint& BP = EyeItems::Blueprint(P->GetBlueprint());
		const bool bHave = P->GetInv().Has(BP.Cost);
		const float Y = 262.f * U;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f), SW * 0.5f - 300.f * U, Y, 600.f * U, 104.f * U);
		Text(TEXT("L'ARMA NON SPARA:  TASTO DESTRO o B  la riprende"), SW * 0.5f, Y + 70.f * U, FLinearColor(1.f, 0.75f, 0.2f), 0.55f * U, true);
		Text(FString::Printf(TEXT("COSTRUISCI: %s"), BP.Name), SW * 0.5f, Y + 6.f * U, FLinearColor(0.4f, 1.f, 0.5f), 0.75f * U, true);
		Text(FString::Printf(TEXT("%s   -   rotella cambia, clic piazza, B esce"), *EyeItems::Describe(BP.Cost)), SW * 0.5f, Y + 40.f * U, bHave ? CBone : CBlood, 0.5f * U, true);
	}

	// Combo e punti
	if (P->GetCombo() > 1 && P->GetComboTime() > 0.f)   // (Claude di Simo) guardava il tempo delle combinazioni dei poteri: non si vedeva quasi mai
	
	{
		const float Shake = FMath::Sin(T * 40.f) * 2.f * U;
		const float X = SW - 60.f * U, Y = 120.f * U + Drop;
		const FString C = FString::Printf(TEXT("COMBO x%d"), P->GetCombo());
		Text(C, X - TextWidth(C, 1.8f * U) + Shake, Y, FLinearColor(1.f, 0.85f, 0.2f), 1.8f * U);
		const FString& Word = P->GetComboWord();
		Text(Word, X - TextWidth(Word, 1.1f * U), Y + 54.f * U, CBlood, 1.1f * U);
		DrawRect(FLinearColor(1.f, 0.85f, 0.2f, 0.8f), X - 200.f * U, Y + 96.f * U, 200.f * U * FMath::Clamp(P->GetComboTime() / 4.f, 0.f, 1.f), 4.f * U);
	}
	// (Claude di Simo) i tasti dei menu: in basso al centro, coi tasti disegnati (solo a piedi: alla guida ci sono i comandi)
	const bool bShowExtra=PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
	if (!bHomePilot && (!bRide || AEyeWingShip::PilotedBy(P)))
	{
		const float RowY=SH-47.f*U;
		if (const AEyeWingShip* Shuttle=AEyeWingShip::PilotedBy(P))
		{
			const AEyeSkyWar* Battle=AEyeSkyWar::Get(this);
			const int32 Nearby=Battle ? Battle->FindCapitalNear(Shuttle->GetPos(),45000.f) : INDEX_NONE;
			if (bShowExtra)
			{
				KeyHints({ { TEXT("W/S"),TEXT("SPINTA") }, { TEXT("A/D"),TEXT("ROLLIO") }, { TEXT("SHIFT"),TEXT("TURBO") }, { TEXT("X"),TEXT("FRENA") }, { TEXT("J"),TEXT("SALTO") } },SW*.5f,RowY-38.f*U,.48f*U);
				KeyHints({ { TEXT("CLIC"),TEXT("FUOCO") }, { TEXT("Q/E"),TEXT("BORDATE") }, { TEXT("V"),TEXT("VISTA") }, { TEXT("P"),TEXT("AUTOPILOTA") }, { TEXT("L"),TEXT("ATTERRA") } },SW*.5f,RowY,.48f*U);
			}
			else if (Nearby!=INDEX_NONE && Battle && !Battle->IsCapitalSinking(Nearby))
			{
				const bool Friend=Battle->GetCapitalSide(Nearby)==P->GetFaction();
				if (Shuttle->IsDeckBusy()) { KeyHints({ { TEXT("X"),TEXT("ANNULLA L'ATTERRAGGIO") } },SW*.5f,RowY,.52f*U); }
				else { KeyHints({ { TEXT("F"),Friend ? TEXT("ATTERRA SULLA PISTA") : TEXT("ATTERRA E ABBORDA") }, { TEXT("X"),TEXT("FRENA") } },SW*.5f,RowY,.58f*U); }
			}
			else if ((!Battle || Battle->LocalThreats==0) && GetWorld()->GetTimeSeconds() - RideSince < 8.f)
			{
				KeyHints({ { TEXT("V"),TEXT("CAMBIA VISTA") }, { TEXT("L"),TEXT("ATTERRA") }, { TEXT("B"),TEXT("BATTAGLIE") }, { TEXT("ALT GR"),TEXT("COMANDI") } },SW*.5f,RowY,.49f*U);
			}
		}
		else if (!(HomeB && HomeB->IsFlying()))
		{
			if (bShowExtra)
			{
				if (EyeFrontline::On(this)) { KeyHints({ { TEXT("Q"),EyeFrontline::On(this) ? TEXT("ABILITA'") : TEXT("POTERI") }, { TEXT("M"),TEXT("MAPPA") }, { TEXT("B"),TEXT("COSTRUISCI") }, { TEXT("F7"),TEXT("OPERAI") }, { TEXT("ESC"),TEXT("MENU") } },SW*.5f,RowY,.5f*U); }
				else { KeyHints({ { TEXT("TAB"),AEyeSpiderBot::FormName(P) }, { TEXT("Q"),EyeFrontline::On(this) ? TEXT("ABILITA'") : TEXT("POTERI") }, { TEXT("M"),TEXT("MAPPA") }, { TEXT("B"),TEXT("COSTRUISCI") }, { TEXT("F7"),TEXT("OPERAI") }, { TEXT("ESC"),TEXT("MENU") } },SW*.5f,RowY,.5f*U); }
			}
			else if (!P->IsReloading() && P->GetDamageFlash()<=0.f && P->GetMessageTime()<=0.f && P->GetPowerComboTime()<=0.f)
			{
				KeyHints({ { TEXT("M"),TEXT("MAPPA") }, { TEXT("ALT GR"),TEXT("COMANDI") } },SW*.5f,RowY,.45f*U);
			}
		}
	}

	if (P->IsCarWheelOpen()) { return; }   // (Claude di Simo) niente scritte sopra la ruota dei veicoli: restano in coda e tornano quando si chiude
	if (!P->IsInMenu()) { DrawMates(P); DrawLiveFront(P); DrawRoles(P); }
	const float RewardEnd = DrawReward(P);
	// Messaggi
	if (RewardEnd <= 0.f && P->GetMessageTime() > 0.f && !P->GetMessage().IsEmpty())   // (Claude di Simo) sotto al cartello del premio aspetta il suo turno
	{
		const float A = FMath::Clamp(P->GetMessageTime() * 2.f, 0.f, 1.f);
		if (P->IsMessageBig())
		{
			EyeHudFocus::NoteMessage();
			// (Claude di Simo) rimpicciolita se e' lunga: sta sempre fra i riquadri di sinistra e di destra
			const float MaxW = SW - 2.f * 420.f * U;
			const float MS = 0.84f * U * FMath::Min(1.f, MaxW / FMath::Max(1.f, TextWidth(P->GetMessage(), 0.84f * U)));
			const float Width = TextWidth(P->GetMessage(),MS) + 32.f * U;
			const float Top = FMath::Max(SH * 0.285f, RewardEnd + 8.f * U);
			DrawRect(FLinearColor(0.008f,0.015f,0.022f,A*0.8f),(SW-Width)*0.5f,Top,Width,42.f*U);
			DrawRect(FLinearColor(1.f,0.24f,0.105f,A),(SW-Width)*0.5f,Top,3.f*U,42.f*U);
			Text(P->GetMessage(), SW * 0.5f, Top + 6.f*U, CBone * FLinearColor(1, 1, 1, A), MS, true);
		}
		else
		{
			const float MaxW = SW - 2.f * 420.f * U;
			const float MS = 0.9f * U * FMath::Min(1.f, MaxW / FMath::Max(1.f, TextWidth(P->GetMessage(), 0.9f * U)));
			Text(P->GetMessage(), SW * 0.5f, SH * 0.66f, CBone * FLinearColor(1, 1, 1, A), MS, true);
		}
	}
}

// ======================================================================
// Lo zaino del ragno
// ======================================================================
void AEyeTerraHUD::DrawSpiderMenu(AEyeSurvivor* P)
{
	using namespace EyeItems;
	const FLinearColor Signal = EyeArt::Main(P->GetFaction());   // il colore della tua fazione
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.75f), 0, 0, SW, SH);
	const float PW = 1240.f * U, PH = 880.f * U;
	const float PX = (SW - PW) * 0.5f, PY = (SH - PH) * 0.5f;
	EyeArt::Panel(Canvas, P->GetFaction(), PX, PY, PW, PH, U, 0.97f, true);
	Text(FString(TEXT("IL ")) + AEyeSpiderBot::FormName(P), PX + 30.f * U, PY + 18.f * U, Signal, 1.1f * U);
	FInventory& Inv = P->GetInv();
	Text(FString::Printf(TEXT("ZAINO %d / %d kg      DENTI %d"), FMath::RoundToInt(Inv.Weight()), FMath::RoundToInt(Inv.Capacity), Inv.Get(Teeth)), PX + PW - 30.f * U - TextWidth(FString::Printf(TEXT("ZAINO %d / %d kg      DENTI %d"), FMath::RoundToInt(Inv.Weight()), FMath::RoundToInt(Inv.Capacity), Inv.Get(Teeth)), 0.6f * U), PY + 26.f * U, CBone, 0.6f * U);

	static const TCHAR* Tabs[] = { TEXT("ZAINO"), TEXT("FABBRICA"), TEXT("POTERI"), TEXT("COSTRUISCI"), TEXT("ARMADIO"), TEXT("ARSENALE") };
	static_assert(UE_ARRAY_COUNT(Tabs) == EyeTab::Num, "una scheda per ogni EyeTab");
	const bool bNoPowers = EyeFrontline::On(this);   // guerra eterna: la scheda POTERI non c'e'
	if (bNoPowers && P->MenuTab == EyeTab::Powers) { P->MenuTab = EyeTab::Craft; }
	for (int32 i = 0; i < EyeTab::Num; ++i)
	{
		if (bNoPowers && i == EyeTab::Powers) { continue; }
		const float BX = PX + 30.f * U + (i - (bNoPowers && i > EyeTab::Powers ? 1 : 0)) * 168.f * U;
		const bool bSel = P->MenuTab == i;
		if (Button(BX, PY + 80.f * U, 160.f * U, 44.f * U, Tabs[i], true, bSel ? Signal : EyeArt::Deep(P->GetFaction()))) { P->MenuTab = i; }
		if (bSel) { DrawRect(Signal, BX, PY + 80.f * U, 160.f * U, 3.f * U); }
	}
	// (Claude di Simo) Q / E (o le frecce) cambiano scheda; sotto le schede una riga dice a cosa serve quella aperta
	if (PlayerOwner)
	{
		const int32 Step = (PlayerOwner->WasInputKeyJustPressed(EKeys::E) || PlayerOwner->WasInputKeyJustPressed(EKeys::Right)) ? 1
			: (PlayerOwner->WasInputKeyJustPressed(EKeys::Q) || PlayerOwner->WasInputKeyJustPressed(EKeys::Left)) ? -1 : 0;
		if (Step != 0) { P->MenuTab = (P->MenuTab + Step + EyeTab::Num) % EyeTab::Num; if (bNoPowers && P->MenuTab == EyeTab::Powers) { P->MenuTab = (P->MenuTab + Step + EyeTab::Num) % EyeTab::Num; } }
	}
	static const TCHAR* TabHelp[] = {
		TEXT("Quello che hai. Le risorse di guerra sono di tutta la fazione: le danno le citta' a ogni turno, e il bottino."),
		TEXT("Munizioni, cure e potenziamenti, pagati con le risorse della fazione. VERDE bastano, ROSSO no."),
		TEXT("Compra i poteri e scegli i 4 che porti con te (Q usa il potere, T o la rotella lo cambia)."),
		TEXT("Scegli un progetto: poi clic per piazzarlo, rotella per cambiarlo, B per uscire. Striscia gialla = difese."),
		TEXT("Vestiti e VISORE DA PILOTA: senza visore non si guidano le navi."),
		TEXT("Le tue armi: guardale da vicino e scegli quali portare."),
	};
	static_assert(UE_ARRAY_COUNT(TabHelp) == EyeTab::Num, "una riga di aiuto per ogni EyeTab");
	Text(TabHelp[FMath::Clamp(P->MenuTab, 0, EyeTab::Num - 1)], PX + 30.f * U, PY + 136.f * U, FLinearColor(1.f, 0.8f, 0.55f), 0.52f * U);
	DrawRect(FLinearColor(1.f, 0.3f, 0.2f, 0.35f), PX + 30.f * U, PY + 168.f * U, PW - 60.f * U, 1.5f * U);
	const float CX = PX + 30.f * U, CY = PY + 182.f * U;
	Tooltip.Reset();

	switch (P->MenuTab)
	{
	case EyeTab::Pack:
	{
		// (Claude di Manu) quello che conta: le risorse della fazione, le siringhe, i denti
		static const int32 Pack[] = { Scrap, Medkit, Teeth };
		for (int32 k = 0; k < UE_ARRAY_COUNT(Pack); ++k)
		{
			const int32 i = Pack[k];
			const EyeItems::FItemInfo& I = Info(i);
			const int32 Col = k % 3, Row = k / 3;
			const float X = CX + Col * 395.f * U, Y = CY + Row * 76.f * U;
			const int32 N = Inv.Get(i);
			DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), X, Y, 380.f * U, 66.f * U);
			DrawRect(I.Color * FLinearColor(1, 1, 1, N ? 1.f : 0.25f), X + 10.f * U, Y + 13.f * U, 40.f * U, 40.f * U);
			Text(i == Scrap ? TEXT("RISORSE DELLA FAZIONE") : I.Name, X + 64.f * U, Y + 8.f * U, N ? CBone : CDim, 0.62f * U);
			Text(FString::Printf(TEXT("x%d"), N), X + 64.f * U, Y + 36.f * U, CDim, 0.5f * U);
		}
		// le armi e i potenziamenti
		float Y = CY + 1 * 76.f * U + 20.f * U;
		FString Guns, Ups;
		for (int32 g = 0; g < AEyeSurvivor::NumGuns; ++g)
		{
			if (P->GetGunAt(g).bOwned) { Guns += P->GetGunAt(g).Name.ToUpper() + TEXT("   "); }
		}
		for (int32 r = R_Backpack; r <= R_Torch; ++r)
		{
			if (P->HasUpgrade(r)) { Ups += FString(Recipe(r).Name) + TEXT("   "); }
		}
		Text(TEXT("ARMI"), CX, Y, Signal, 0.55f * U);
		Text(Guns, CX + 140.f * U, Y, CBone, 0.55f * U);
		Text(TEXT("POTENZIAMENTI"), CX, Y + 34.f * U, Signal, 0.55f * U);
		Text(Ups.IsEmpty() ? FString(TEXT("nessuno: FABBRICA")) : Ups, CX + 250.f * U, Y + 34.f * U, Ups.IsEmpty() ? CDim : CBone, 0.55f * U);
		Text(TEXT("H siringa   L torcia   1-8 armi   ROTELLA PREMUTA (o Y): RUOTA DELLE ARMI"), CX, Y + 80.f * U, CDim, 0.5f * U);
		break;
	}
	case EyeTab::Craft:
	case EyeTab::Powers:
	{
		TArray<int32> List;
		for (int32 r = 0; r < R_Num; ++r)
		{
			const bool bPower = Recipe(r).Kind == ERecipeKind::Power;
			if (bPower == (P->MenuTab == EyeTab::Powers)) { List.Add(r); }
		}
		const float RowH = P->MenuTab == EyeTab::Powers ? 72.f * U : 47.f * U;
		for (int32 k = 0; k < List.Num(); ++k)
		{
			const int32 r = List[k];
			const FRecipe& Rc = Recipe(r);
			const float Y = CY + k * RowH;
			const FString Why = P->CraftProblem(r);
			const bool bHover = MouseY >= Y && MouseY < Y + RowH - 4.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, RowH - 4.f * U);
			Text(Rc.Name, CX + 14.f * U, Y + 6.f * U, Why.IsEmpty() ? CBone : CDim, 0.6f * U);
			CostLine(Inv, Rc.Cost, CX + 360.f * U, Y + 7.f * U, 0.58f * U);
			if (P->MenuTab == EyeTab::Powers)
			{
				Text(Rc.Desc, CX + 14.f * U, Y + 40.f * U, CDim, 0.48f * U);
			}
			else if (bHover)
			{
				Tooltip = Rc.Desc;
			}
			const float BX = PX + PW - 30.f * U - 250.f * U;
			if (Button(BX, Y + 4.f * U, 240.f * U, 36.f * U, Why.IsEmpty() ? FString(TEXT("FABBRICA")) : Why, Why.IsEmpty(), Signal))
			{
				P->Craft(r);
			}
			// i poteri gia' tuoi: sceglilo
			if (r >= R_PowerEye && r <= R_PowerHack && P->OwnsPower(r - R_PowerEye))
			{
				const bool bCur = P->GetPower() == r - R_PowerEye;
				if (Button(BX - 180.f * U, Y + 4.f * U, 170.f * U, 36.f * U, bCur ? TEXT("IN USO (Q)") : TEXT("USA CON Q"), !bCur, FLinearColor(0.5f, 0.75f, 1.f)))
				{
					P->SelectPower(r - R_PowerEye);
				}
			}
		}
		if (P->MenuTab == EyeTab::Powers)
		{
			// I 4 POTERI EQUIPAGGIATI: clicca un posto (1-4), poi il potere da metterci
			const float EY = CY + List.Num() * RowH + 12.f * U;
			const int32 ES = FMath::Clamp(P->MenuEquipSlot, 0, AEyeSurvivor::NumEquip - 1);
			Text(FString::Printf(TEXT("POTERI EQUIPAGGIATI (tastierino 1-4, ruota con Q):  scegli un posto, poi il potere da metterci  -  ora cambi il posto %d"), ES + 1), CX, EY, FLinearColor(0.6f, 0.8f, 1.f), 0.5f * U);
			const float SlW = (PW - 60.f * U - 3.f * 10.f * U) / AEyeSurvivor::NumEquip;
			for (int32 Sl = 0; Sl < AEyeSurvivor::NumEquip; ++Sl)
			{
				const int32 Pw = P->GetEquipped(Sl);
				const float SX = CX + Sl * (SlW + 10.f * U), SY = EY + 30.f * U;
				if (Sl == ES) { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.9f), SX - 3.f * U, SY - 3.f * U, SlW + 6.f * U, 46.f * U); }
				if (PowerButton(Pw, SX, SY, SlW, 40.f * U, FString::Printf(TEXT("%d  %s %s"), Sl + 1, EyeItems::PowerName(Pw), RankTag(P->GetPowerRank(Pw))), true))
				{
					P->MenuEquipSlot = Sl;
				}
			}
			// tutti e dodici: quelli gia' equipaggiati hanno il numero del posto
			const int32 PerRow = 6;
			const float BW = (PW - 60.f * U - (PerRow - 1) * 8.f * U) / PerRow;
			for (int32 Pw = 0; Pw < EyeItems::P_Num; ++Pw)
			{
				if (!P->OwnsPower(Pw)) { continue; }
				const float BX2 = CX + (Pw % PerRow) * (BW + 8.f * U), BY2 = EY + 84.f * U + (Pw / PerRow) * 42.f * U;
				const int32 At = P->EquipSlotOf(Pw);
				const FString L = At >= 0 ? FString::Printf(TEXT("[%d] %s"), At + 1, EyeItems::PowerName(Pw)) : FString(EyeItems::PowerName(Pw));
				if (PowerButton(Pw, BX2, BY2, BW, 36.f * U, L, At != ES))
				{
					P->EquipPower(ES, Pw);
				}
			}
			Text(FString::Printf(TEXT("LIVELLO DEI POTERI: %d / 4"), P->GetPowerLevel() + 1), CX, PY + PH - 50.f * U, FLinearColor(0.6f, 0.8f, 1.f), 0.6f * U);
		}
		break;
	}
	case EyeTab::Build:
	{
		// due colonne: a sinistra la casa, a destra (dalla meta' in poi) blocchi e fortificazioni
		const int32 Rows = (B_Num + 1) / 2;
		const float ColW = (PW - 60.f * U - 16.f * U) * 0.5f;
		for (int32 b = 0; b < B_Num; ++b)
		{
			const FBlueprint& BP = Blueprint(b);
			const int32 Col = b / Rows, Row = b % Rows;
			const float X = CX + Col * (ColW + 16.f * U);
			const float Y = CY + Row * 56.f * U;
			const bool bHave = Inv.Has(BP.Cost);
			const bool bHover = MouseY >= Y && MouseY < Y + 52.f * U && MouseX >= X && MouseX < X + ColW;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), X, Y, ColW, 52.f * U);
			if (b >= B_ConcreteBlock) { DrawRect(FLinearColor(0.78f, 0.56f, 0.04f, 0.8f), X, Y, 4.f * U, 52.f * U); }   // le difese: la striscia gialla
			Text(BP.Name, X + 14.f * U, Y + 5.f * U, bHave ? CBone : CDim, 0.52f * U);
			CostLine(Inv, BP.Cost, X + 14.f * U, Y + 27.f * U, 0.48f * U);
			if (bHover) { Tooltip = BP.Desc; }
			if (Button(X + ColW - 150.f * U, Y + 8.f * U, 140.f * U, 36.f * U, bHave ? FString(TEXT("COSTRUISCI")) : FString(TEXT("MANCA ROBA")), bHave, FLinearColor(0.4f, 1.f, 0.5f)))
			{
				P->StartBuilding(b);
				return;
			}
		}
		// la nave
		if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
		{
			const int32 S = Base->GetShipStage();
			const float Y = CY + Rows * 56.f * U + 10.f * U;
			FString Line = !Base->Has(B_Shipyard) ? FString(TEXT("NAVE: prima costruisci il CANTIERE")) :
				(S >= ShipStages ? FString(TEXT("NAVE: PRONTA. Sali in cabina e premi F.")) :
				S >= ShipFlyStage ? FString::Printf(TEXT("NAVE: vola sul pianeta (F in plancia, L atterra). Per lo spazio: %s (%s) al cantiere"), ShipStageName(S), *Describe(ShipStageCost(S))) :
				FString::Printf(TEXT("NAVE %d/%d - prossima tappa: %s (%s) - al cantiere, F"), S, ShipStages, ShipStageName(S), *Describe(ShipStageCost(S))));
			Text(Line, CX, Y, FLinearColor(0.4f, 1.f, 0.5f), 0.55f * U);
		}
		break;
	}
	case EyeTab::Wardrobe:
	{
		// l'armadio: il ragno tiene i vestiti e ne cuce di nuovi per qualche dente
		for (int32 o = 0; o < EyeOutfits::Num; ++o)
		{
			const EyeOutfits::FOutfit& O = EyeOutfits::Get(o);
			const float Y = CY + o * 104.f * U;
			const bool bMine = P->OwnsOutfit(o);
			const bool bOn = P->GetOutfit() == o;
			const bool bHover = MouseY >= Y && MouseY < Y + 96.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 96.f * U);
			if (bOn) { DrawRect(Signal, CX, Y, 4.f * U, 96.f * U); }
			// il campione di stoffa: manica e guanto
			const FLinearColor Sl = (O.Sleeve * 3.f).GetClamped(0.f, 1.f), Gl = (O.Glove * 3.f).GetClamped(0.f, 1.f);
			DrawRect(FLinearColor(Sl.R, Sl.G, Sl.B, 1.f), CX + 16.f * U, Y + 14.f * U, 54.f * U, 68.f * U);
			DrawRect(FLinearColor(Gl.R, Gl.G, Gl.B, 1.f), CX + 74.f * U, Y + 38.f * U, 26.f * U, 30.f * U);
			Text(O.Name, CX + 120.f * U, Y + 10.f * U, bMine ? CBone : CDim, 0.62f * U);
			Text(O.Desc, CX + 120.f * U, Y + 46.f * U, CDim, 0.48f * U);
			FString Bonus;
			if (O.Armor > 0.f) { Bonus += FString::Printf(TEXT("-%d%% danni   "), FMath::RoundToInt(O.Armor * 100.f)); }
			if (O.Speed != 1.f) { Bonus += FString::Printf(TEXT("%+d%% velocita'   "), FMath::RoundToInt((O.Speed - 1.f) * 100.f)); }
			Text(Bonus, CX + 620.f * U, Y + 12.f * U, Signal, 0.48f * U);
			const bool bCan = !bOn && (bMine || Inv.Get(Teeth) >= O.Teeth);
			const FString Label = bOn ? FString(TEXT("INDOSSATO")) : (bMine ? FString(TEXT("INDOSSA")) : FString::Printf(TEXT("CUCI: %d DENTI"), O.Teeth));
			if (Button(PX + PW - 250.f * U, Y + 28.f * U, 210.f * U, 40.f * U, Label, bCan, Signal))
			{
				P->WearOutfit(o);
			}
		}
		Text(TEXT("TESTA, SPALLE, SCHIENA, COLORI E DISEGNI: ESC > PERSONAGGIO"), CX, CY + EyeOutfits::Num * 104.f * U + 92.f * U, Signal, 0.5f * U);
		break;
	}
	case EyeTab::Arsenal:
	{
		if (const int32 Fa = P->GetFaction(); EyeFactionShot::Get(Fa, 0, P->KitKind()))
		{
			// (Claude di Simo) Fedeli e Fnord non hanno armi: qui leggono i loro attacchi
			Text(Fa == 0 ? TEXT("LE ARMI STANNO NEL TUO BRACCIO DESTRO: CAMBIANDO ARMA IL TAMBURO GIRA") : Fa == 1 ? TEXT("LE MAGIE DEI FEDELI: LA LUCE BUCA I MURI E COLPISCE CHI C'E' DIETRO") : TEXT("GLI FNORD: FALCI DA VICINO, ACIDO DA LONTANO. LE POZZE BRUCIANO E MANGIANO I BLOCCHI"), CX, CY, Signal, 0.55f * U);
			for (int32 s = 0; s < AEyeSurvivor::NumGuns; ++s)
			{
				const EyeFactionShot::FAttack* Has = EyeFactionShot::Get(Fa, s, P->KitKind());
				if (!Has) { break; }
				const EyeFactionShot::FAttack& A = *Has;
				const float Y = CY + 44.f * U + s * 62.f * U;
				DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 56.f * U);
				DrawRect(EyeFactionShot::Color(Fa), CX, Y, 5.f * U, 56.f * U);
				Text(FString::Printf(TEXT("%d   %s"), s + 1, A.Name), CX + 18.f * U, Y + 14.f * U, s == P->GetGunIndex() ? Signal : CBone, 0.6f * U);
				FString St = FString::Printf(TEXT("DANNO %d%s   COLPI/S %.1f"), FMath::RoundToInt(A.Damage), A.Pellets > 1 ? *FString::Printf(TEXT("x%d"), A.Pellets) : TEXT(""), A.Rate);
				if (A.Mag > 0) { St += FString::Printf(TEXT("   CARICA %d"), A.Mag); }
				if (A.Pierce > 0.f) { St += FString::Printf(TEXT("   BUCA %.0f m DI MURO"), A.Pierce / 100.f); }
				if (A.Pool > 0.f) { St += FString::Printf(TEXT("   POZZA %.1f m"), A.Pool / 100.f); }
				if (A.Explode > 0.f) { St += TEXT("   ESPLODE"); }
				Text(St, CX + 430.f * U, Y + 17.f * U, CBone, 0.45f * U);
			}
			break;
		}
		// l'arsenale: 60 armi, divise per posto (1-8). Quelle di un'altra fazione si vedono ma non si prendono.
		for (int32 s = 0; s < EyeArsenal::NumSlots; ++s)
		{
			const bool bSel = ArsenalSlot == s;
			if (Button(CX + s * 147.f * U, CY, 140.f * U, 34.f * U, FString::Printf(TEXT("%d %s"), s + 1, EyeArsenal::SlotName(s)), true, bSel ? Signal : EyeArt::Deep(P->GetFaction()))) { ArsenalSlot = s; }
		}
		const bool bShip = P->IsAtShip();
		const FEyeGun& Cur = P->GetGunAt(ArsenalSlot);
		float Y = CY + 46.f * U;
		Text(FString::Printf(TEXT("IN MANO NEL POSTO %d: %s"), ArsenalSlot + 1, *Cur.Name), CX, Y, Signal, 0.55f * U);
		if (Cur.Arsenal >= 0 && Button(PX + PW - 300.f * U, Y - 6.f * U, 260.f * U, 34.f * U, TEXT("RIMETTI QUELLA DI BASE"), bShip, CDim))
		{
			P->EquipArsenal(-1, ArsenalSlot);
		}
		Y += 40.f * U;
		for (int32 w = 0; w < EyeArsenal::Num(); ++w)
		{
			const EyeArsenal::FWeapon& Wd = EyeArsenal::Get(w);
			if (Wd.Slot != ArsenalSlot) { continue; }
			const bool bCan = true;   // tutto sbloccato (chiesto da Simo)
			const bool bOn = Cur.Arsenal == w;
			const bool bHover = MouseY >= Y && MouseY < Y + 50.f * U && MouseX >= CX && MouseX < PX + PW - 30.f * U;
			DrawRect(bHover ? FLinearColor(0.16f, 0.12f, 0.1f, 0.95f) : FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), CX, Y, PW - 60.f * U, 50.f * U);
			DrawRect(FLinearColor(Wd.Color.R, Wd.Color.G, Wd.Color.B, 1.f), CX, Y, 5.f * U, 50.f * U);
			Text(Wd.Name, CX + 16.f * U, Y + 4.f * U, bCan ? (bOn ? Signal : CBone) : CDim, 0.52f * U);
			Text(Wd.Desc, CX + 16.f * U, Y + 28.f * U, CDim, 0.4f * U);
			const FString Stats = Wd.Slot == EyeArsenal::SMelee
				? FString::Printf(TEXT("DANNO %d   COLPI/S %.1f   PORTATA %.1f m"), FMath::RoundToInt(Wd.Damage), Wd.Rate, Wd.Reach / 100.f)
				: FString::Printf(TEXT("DANNO %d%s   COLPI/S %.1f   CARICATORE %d%s%s"), FMath::RoundToInt(Wd.Damage), Wd.Pellets > 1 ? *FString::Printf(TEXT("x%d"), Wd.Pellets) : TEXT(""), Wd.Rate, Wd.Mag, Wd.bAuto ? TEXT("   AUTO") : TEXT(""), Wd.Explode > 0.f ? TEXT("   ESPLODE") : TEXT(""));
			Text(Stats, CX + 470.f * U, Y + 6.f * U, bCan ? CBone : CDim, 0.42f * U);
			FString Who;
			if (Wd.Faction >= 0) { Who = FString::Printf(TEXT("SOLO %s   "), EyeFaction::Name(Wd.Faction)); }
			Text(Who, CX + 470.f * U, Y + 28.f * U, Wd.Faction >= 0 ? EyeFaction::Color(Wd.Faction) : CDim, 0.36f * U);
			const FString Label = bOn ? FString(TEXT("IN MANO")) : (!bCan ? FString(TEXT("NON PER TE")) : (bShip ? FString(TEXT("PRENDI")) : FString(TEXT("SULLA NAVE"))));
			if (Button(PX + PW - 200.f * U, Y + 7.f * U, 160.f * U, 36.f * U, Label, bCan && !bOn && bShip, Signal))
			{
				P->EquipArsenal(w);
			}
			Y += 54.f * U;
		}
		Text(TEXT("Le armi si prendono sulla nave-casa. Quelle colorate di una fazione sono la sua tecnologia."), CX, PY + PH - 34.f * U, CDim, 0.45f * U);
		break;
	}
	default:
		break;
	}
	if (!Tooltip.IsEmpty())
	{
		const float W = TextWidth(Tooltip, 0.6f * U) + 28.f * U;   // (Claude di Simo) piu' grande e col bordo
		const float X = FMath::Min(MouseX + 18.f * U, SW - W - 10.f * U);
		DrawRect(Signal, X - 2.f * U, MouseY + 16.f * U, W + 4.f * U, 46.f * U);
		DrawRect(FLinearColor(0.02f, 0.015f, 0.01f, 1.f), X, MouseY + 18.f * U, W, 42.f * U);
		Text(Tooltip, X + 14.f * U, MouseY + 24.f * U, FLinearColor::White, 0.6f * U);
	}
	KeyHints({ { TEXT("Q  E"), TEXT("cambia scheda") }, { TEXT("CLIC"), TEXT("scegli") }, { TEXT("TAB"), TEXT("chiudi") }, { TEXT("ESC"), TEXT("chiudi") } }, SW * 0.5f, PY + PH + 14.f * U, 0.55f * U);
}

// ======================================================================
// Il mercante
// ======================================================================
void AEyeTerraHUD::DrawTradeMenu(AEyeSurvivor* P)
{
	using namespace EyeItems;
	AEyeTerraEnemy* Tr = P->GetTrader();
	if (!Tr)
	{
		return;
	}
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), 0, 0, SW, SH);
	const float PW = 1240.f * U, PH = 800.f * U;
	const float PX = (SW - PW) * 0.5f, PY = (SH - PH) * 0.5f;
	EyeArt::Panel(Canvas, P->GetFaction(), PX, PY, PW, PH, U, 0.97f, true);
	DrawRect(CGold, PX, PY, PW, 4.f * U);
	Text(FString::Printf(TEXT("%s  -  %s"), TraderTitle(Tr->TraderKind), *Tr->NpcName.ToUpper()), PX + 30.f * U, PY + 18.f * U, CGold, 1.f * U);
	FInventory& Inv = P->GetInv();
	const FString Money = FString::Printf(TEXT("DENTI %d"), Inv.Get(Teeth));
	Text(Money, PX + PW - 30.f * U - TextWidth(Money, 0.8f * U), PY + 22.f * U, CGold, 0.8f * U);

	// compra
	const float LX = PX + 30.f * U, Y0 = PY + 90.f * U;
	Text(TEXT("COMPRA"), LX, Y0, CBone, 0.7f * U);
	TArray<FOffer> Offers;
	// (Claude di Simo) i mercanti delle basi spaziali: i prezzi cambiano da pianeta a pianeta
	const float PriceK = AEyeSpaceStation::TraderPriceScale(Tr);
	if (PriceK != 1.f)
	{
		const FString PL = FString::Printf(TEXT("PREZZI DI QUESTO PIANETA: %d%%"), FMath::RoundToInt(PriceK * 100.f));
		Text(PL, LX + 200.f * U, Y0 + 6.f * U, PriceK < 1.f ? FLinearColor(0.4f, 1.f, 0.5f) : FLinearColor(1.f, 0.5f, 0.4f), 0.5f * U);
	}
	TraderOffers(Tr->TraderKind, Offers, PriceK);
	for (int32 i = 0; i < Offers.Num(); ++i)
	{
		const FOffer& O = Offers[i];
		const float Y = Y0 + 44.f * U + i * 50.f * U;
		const bool bCan = Inv.Get(Teeth) >= O.Price;
		DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), LX, Y, 580.f * U, 46.f * U);
		Text(O.Count > 1 && O.Kind != EOffer::ShipRepair ? FString::Printf(TEXT("%s x%d"), O.Name, O.Count) : FString(O.Name), LX + 12.f * U, Y + 9.f * U, bCan ? CBone : CDim, 0.58f * U);
		if (Button(LX + 400.f * U, Y + 5.f * U, 170.f * U, 36.f * U, FString::Printf(TEXT("%d DENTI"), O.Price), bCan, CGold))
		{
			P->Buy(O);
		}
	}
	// vendi
	const float RX = PX + PW * 0.5f + 20.f * U;
	Text(TEXT("VENDI"), RX, Y0, CBone, 0.7f * U);
	int32 Row = 0;
	for (int32 i = 0; i < Num; ++i)
	{
		if (i == Teeth || IsMaterial(i)) { continue; }
		const int32 N = Inv.Get(i);
		const float Y = Y0 + 44.f * U + Row * 50.f * U;
		++Row;
		DrawRect(FLinearColor(0.1f, 0.08f, 0.07f, 0.9f), RX, Y, 570.f * U, 46.f * U);
		DrawRect(Info(i).Color * FLinearColor(1, 1, 1, N ? 1.f : 0.25f), RX + 8.f * U, Y + 11.f * U, 24.f * U, 24.f * U);
		Text(FString::Printf(TEXT("%s x%d"), Info(i).Name, N), RX + 44.f * U, Y + 9.f * U, N ? CBone : CDim, 0.55f * U);
		if (Button(RX + 270.f * U, Y + 5.f * U, 140.f * U, 36.f * U, FString::Printf(TEXT("1 = %d"), SellPrice(i)), N > 0, CGold)) { P->Sell(i, 1); }
		if (Button(RX + 420.f * U, Y + 5.f * U, 140.f * U, 36.f * U, TEXT("TUTTI"), N > 1, CGold)) { P->Sell(i, N); }
	}
	// (Claude di Manu) LA CONQUISTA: gli avamposti si assoldano, dalla metro si va nella citta' accanto (Terra/EyePosts.cpp)
	{
		float Y = Y0 + 44.f * U + (Row + 1) * 50.f * U;
		if (EyePosts::CanHire(P))
		{
			Text(TEXT("ASSOLDALI"), RX, Y, CBone, 0.7f * U);
			Text(TEXT("L'avamposto passa alla tua fazione: armate a ogni turno, uomini quando attacchi qui vicino."), RX, Y + 34.f * U, CDim, 0.45f * U);
			if (Button(RX, Y + 60.f * U, 570.f * U, 42.f * U, FString::Printf(TEXT("ASSOLDA TUTTI   %d DENTI"), EyePosts::HirePrice), Inv.Get(Teeth) >= EyePosts::HirePrice, CGold)) { EyePosts::Hire(P); P->CloseMenu(); }
		}
		else if (Tr->TraderKind >= 2 && Tr->TraderKind <= 4)
		{
			static TArray<EyePosts::FLine> Lines;   // (si rifa' ogni due secondi: cercare le stazioni costa)
			static double Next = 0.0;
			const double Now = FPlatformTime::Seconds();
			if (Now > Next) { Next = Now + 2.0; EyePosts::MetroLines(P, Lines); }
			if (Lines.Num()) { Text(TEXT("LA METRO: PASSAGGI SOTTERRANEI"), RX, Y, CBone, 0.7f * U); }
			for (int32 i = 0; i < Lines.Num() && i < 6; ++i)
			{
				const bool bEnemy = Lines[i].Owner != P->GetFaction();
				const FString Lb = FString::Printf(TEXT("%s   (%s)"), *Lines[i].Name, bEnemy ? *FString::Printf(TEXT("DIETRO LE LINEE DEI %s"), EyeConquest::SideName(Lines[i].Owner)) : TEXT("VOSTRA"));
				if (Button(RX, Y + (40.f + i * 46.f) * U, 570.f * U, 40.f * U, Lb, true, EyeConquest::SideColor(Lines[i].Owner))) { const EyePosts::FLine To = Lines[i]; EyePosts::Ride(P, To); return; }
			}
		}
	}
	KeyHints({ { TEXT("CLIC"), TEXT("compra / vendi") }, { TEXT("F"), TEXT("chiudi") }, { TEXT("ESC"), TEXT("chiudi") } }, SW * 0.5f, PY + PH + 14.f * U, 0.55f * U);
}

// ======================================================================
// La mappa
// ======================================================================
// ----------------------------------------------------------------------
// LA MAPPA 3D (M): il pianeta come un globo (Terra/EyePlanetMap). Si sblocca entrando nella sua atmosfera.
// Trascina col mouse (o frecce / A D) per girarlo, rotella per lo zoom, Q / E per gli altri pianeti sbloccati.
// ----------------------------------------------------------------------
// (Manu) IL PUNTINO DELLA MAPPA: il posto scelto sul globo, visto in gioco come un segno con la distanza
void AEyeTerraHUD::SetPin(const FVector& World, const FString& Name)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	PinPos = World;
	PinName = Name.Left(28);
	// l'altezza: il terreno li' (o il mare)
	const int32 X = FMath::FloorToInt(World.X / VoxelSize), Y = FMath::FloorToInt(World.Y / VoxelSize);
	const float Gz = FMath::Max(W->GetGen().Sample(X, Y).Height, EyeTerra::WaterLevel) * VoxelSize;
	PinPos.Z = FMath::Max((float)World.Z, Gz);
	bPin = true;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("weapon_switch"), 0.7f, 1.2f); }
	UE_LOG(LogTemp, Display, TEXT("EyePin: puntino a %s (pianeta %d) %s"), *PinPos.ToCompactString(), EyeTerra::PlanetAtWorld(PinPos.X), *PinName);
}

void AEyeTerraHUD::DrawPin(AEyeSurvivor* P)
{
	if (!bPin) { return; }
	const FLinearColor C(1.f, 0.35f, 0.9f);
	const FString Label = PinName.IsEmpty() ? FString(TEXT("PUNTINO")) : PinName;
	const int32 Pl = EyeTerra::PlanetAtWorld(PinPos.X);
	if (Pl == EyeTerra::PlanetAtWorld(P->GetActorLocation().X))
	{
		DrawMarker(P, PinPos + FVector(0, 0, 200.f), Label, C);
		// arrivato: il puntino ha finito
		if (FVector::Dist2D(PinPos, P->GetActorLocation()) < 1200.f && FMath::Abs(PinPos.Z - P->GetActorLocation().Z) < 6000.f)
		{
			bPin = false;
			P->ShowMessage(TEXT("SEI ARRIVATO AL PUNTINO"), 3.f);
		}
	}
	else if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
	{
		// su un altro pianeta: il segno sta sul pianeta, in cielo
		for (const AEyeTerraSpace::FPlanetMark& Mk : Sp->GetPlanetMarks())
		{
			if (Mk.Index == Pl && PlayerOwner && PlayerOwner->PlayerCameraManager)
			{
				DrawMarker(P, PlayerOwner->PlayerCameraManager->GetCameraLocation() + Mk.Dir * 200000.f, FString::Printf(TEXT("%s SU %s"), *Label, *EyeTerra::Planet(Pl).Name), C);
			}
		}
	}
}

void AEyeTerraHUD::DrawMap(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const float Now = GetWorld()->GetRealTimeSeconds();
	const int32 Here = EyeTerra::PlanetAtWorld(P->GetActorLocation().X);
	const bool bJustOpened = Now - MapLastTime > 0.5f;
	MapLastTime = Now;
	DrawRect(FLinearColor(0.f, 0.01f, 0.02f, WarMapPage == 0 ? 0.9f : 1.f), 0, 0, SW, SH);
	// le stelle dietro
	for (int32 i = 0; i < 140; ++i)
	{
		const uint32 H = (uint32)i * 2654435761u;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f + 0.4f * ((H >> 20) & 7) / 7.f), (H % 1000) / 1000.f * SW, ((H >> 10) % 1000) / 1000.f * SH, 2.f, 2.f);
	}
	// quale pianeta: quello dove sei (se sbloccato), poi Q / E tra gli sbloccati
	TArray<int32> Open;
	for (int32 i = 0; i < EyeTerra::BodyCount; ++i) { if ((EyePlanetMap::IsUnlocked(i) || (i < EyeTerra::SystemCount && FEyeTrip::Allowed(P))) && !EyeTerra::IsMoonGone(i)) { Open.Add(i); } }   // nella Conquista si viaggia dappertutto
	if (bJustOpened)
	{
		MapPlanet = EyePlanetMap::IsUnlocked(Here) ? Here : (Open.Num() ? Open[0] : -1);
		MapZoom = 1.f;
		if (MapPlanet == Here)
		{
			float Lon, Lat;
			EyePlanetMap::ToLonLat(P->GetActorLocation(), Here, Lon, Lat);
			MapYaw = -Lon;
			MapPitch = Lat;
		}
	}
	if (PlayerOwner && Open.Num() > 1)
	{
		const int32 Idx = FMath::Max(0, Open.IndexOfByKey(MapPlanet));
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::E)) { MapPlanet = Open[(Idx + 1) % Open.Num()]; }
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::Q)) { MapPlanet = Open[(Idx + Open.Num() - 1) % Open.Num()]; }
	}
	if (WarMapPage == 0) { Text(TEXT("MAPPA 3D"), 60.f * U, 50.f * U, CBone, 1.f * U); }   // sul tabellone della guerra stava dietro ai riquadri
	KeyHints({ { TEXT("M"), TEXT("chiudi") }, { TEXT("ESC"), TEXT("chiudi") } }, SW - 200.f * U, (WarMapPage == 0 ? 56.f : 22.f) * U, 0.55f * U);
	if (MapPlanet < 0)
	{
		Text(TEXT("NESSUNA MAPPA ANCORA"), SW * 0.5f, SH * 0.42f, CBone, 0.9f * U, true);
		Text(TEXT("Entra nell'atmosfera di un pianeta per sbloccare la sua mappa 3D"), SW * 0.5f, SH * 0.42f + 50.f * U, CDim, 0.55f * U, true);
		DrawWarPanel(P, Here);
		return;
	}
	// girare e zoomare
	if (PlayerOwner)
	{
		const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.05f);
		if (PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton) && bMapDrag)
		{
			MapYaw += (MouseX - MapDragX) * 0.006f / MapZoom;
			MapPitch = FMath::Clamp(MapPitch + (MouseY - MapDragY) * 0.006f / MapZoom, -1.5f, 1.5f);
		}
		bMapDrag = PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
		MapDragX = MouseX;
		MapDragY = MouseY;
		const float Turn = ((PlayerOwner->IsInputKeyDown(EKeys::Right) || PlayerOwner->IsInputKeyDown(EKeys::D)) ? 1.f : 0.f) - ((PlayerOwner->IsInputKeyDown(EKeys::Left) || PlayerOwner->IsInputKeyDown(EKeys::A)) ? 1.f : 0.f);
		const float Tip = (PlayerOwner->IsInputKeyDown(EKeys::Down) || PlayerOwner->IsInputKeyDown(EKeys::S) ? 1.f : 0.f) - (PlayerOwner->IsInputKeyDown(EKeys::Up) || PlayerOwner->IsInputKeyDown(EKeys::W) ? 1.f : 0.f);
		MapYaw -= Turn * 1.4f * Dt / MapZoom;
		MapPitch = FMath::Clamp(MapPitch - Tip * 1.2f * Dt / MapZoom, -1.5f, 1.5f);
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp)) { MapZoom = FMath::Min(3.f, MapZoom * 1.2f); }
		if (PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown)) { MapZoom = FMath::Max(0.6f, MapZoom / 1.2f); }
	}
	const float R = SH * 0.36f * MapZoom;
	const float CX = SW * 0.47f, CY = SH * 0.52f;
	const float CY0 = FMath::Cos(MapYaw), SY0 = FMath::Sin(MapYaw), CP = FMath::Cos(MapPitch), SP = FMath::Sin(MapPitch);
	// lon/lat -> schermo (Depth > 0 = la faccia verso di te)
	auto Proj = [&](float Lon, float Lat, float& OX, float& OY, float& Depth)
	{
		FVector V(FMath::Cos(Lat) * FMath::Cos(Lon), FMath::Cos(Lat) * FMath::Sin(Lon), FMath::Sin(Lat));
		V = FVector(V.X * CY0 - V.Y * SY0, V.X * SY0 + V.Y * CY0, V.Z);   // gira attorno all'asse
		V = FVector(V.X * CP + V.Z * SP, V.Y, -V.X * SP + V.Z * CP);      // inclina
		OX = CX + V.Y * R;
		OY = CY - V.Z * R;
		Depth = V.X;
	};
	const EyeTerra::FPlanetInfo& PI_ = EyeTerra::Planet(MapPlanet);
	// l'alone dell'atmosfera
	// il disco di fondo (niente buchi tra le celle ai bordi)
	for (float Yy = -R; Yy < R; Yy += 2.f)
	{
		const float Hw = FMath::Sqrt(FMath::Max(0.f, R * R - Yy * Yy));
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 1.f), CX - Hw, CY + Yy, Hw * 2.f, 2.5f);
	}
	for (int32 k = 0; k < 3; ++k)
	{
		const float RR = R * (1.006f + k * 0.008f);
		for (int32 i = 0; i < 72; ++i)
		{
			const float A0 = i * 2.f * PI / 72.f, A1 = (i + 1) * 2.f * PI / 72.f;
			DrawLine(CX + FMath::Cos(A0) * RR, CY + FMath::Sin(A0) * RR, CX + FMath::Cos(A1) * RR, CY + FMath::Sin(A1) * RR, PI_.Atmo * FLinearColor(0.6f, 0.75f, 1.f, 0.3f - k * 0.09f), 1.5f);
		}
	}
	// il terreno
	int32 N = 0;
	const TArray<FLinearColor>& Cols = EyePlanetMap::Colors(W->GetGen(), MapPlanet, N);
	const int32 NLat = N / 2;
	const float DLon = 2.f * PI / N, DLat = PI / NLat;
	for (int32 j = 0; j < NLat; ++j)
	{
		const float Lat = -0.5f * PI + (j + 0.5f) * DLat;
		const float CosL = FMath::Cos(Lat);
		for (int32 i = 0; i < N; ++i)
		{
			const float Lon = -PI + (i + 0.5f) * DLon;
			float X, Y, D;
			Proj(Lon, Lat, X, Y, D);
			if (D <= 0.02f) { continue; }
			const float Lit = 0.35f + 0.65f * D;
			const float Sx = FMath::Max(2.f, R * DLon * CosL * 1.35f * FMath::Max(0.5f, D));
			const float Sy = FMath::Max(2.f, R * DLat * 1.35f * FMath::Max(0.5f, D));
			FLinearColor C = Cols[i + j * N] * Lit;
			C.A = 1.f;
			DrawRect(C, X - Sx * 0.5f, Y - Sy * 0.5f, Sx, Sy);
		}
	}
	// i segni sul globo (il piu' vicino al mouse: se ci clicchi vicino il puntino va li')
	FVector SnapPos = FVector::ZeroVector;
	FString SnapName;
	float SnapD = 13.f * U;
	auto Mark = [&](const FVector& Wp, const FLinearColor& C, const FString& Label, float Size)
	{
		if (EyeTerra::PlanetAtWorld(Wp.X) != MapPlanet) { return; }
		float Lon, Lat, X, Y, D;
		EyePlanetMap::ToLonLat(Wp, MapPlanet, Lon, Lat);
		Proj(Lon, Lat, X, Y, D);
		if (D < -0.05f) { return; }   // dietro il pianeta
		const float S = Size * U;
		const float MD = FMath::Sqrt(FMath::Square(X - MouseX) + FMath::Square(Y - MouseY));
		if (D > 0.f && MD < SnapD) { SnapD = MD; SnapPos = Wp; SnapName = Label; }
		DrawRect(FLinearColor::Black, X - S - 2.f * U, Y - S - 2.f * U, 2.f * S + 4.f * U, 2.f * S + 4.f * U);
		DrawRect(C, X - S, Y - S, 2.f * S, 2.f * S);
		if (!Label.IsEmpty()) { Text(Label, X + S + 5.f * U, Y - 9.f * U, C, 0.42f * U); }
	};
	if (AEyeTerraPlaces* Places = AEyeTerraPlaces::Get(this))
	{
		for (const TPair<uint64, FPlace>& It : Places->GetKnown())
		{
			const FPlace& Pl = It.Value;
			if (Pl.Type == EPlace::WarBase) { continue; }   // le basi da conquistare: col colore di chi le tiene (sotto)
			// (Claude di Manu) gli avamposti e le torri conquistati: col colore della fazione, e piu' grandi
			const int32 Own = EyePosts::OwnerOf(this, Pl.Id);
			const FLinearColor C = Own >= 0 ? EyeConquest::SideColor(Own) : PlaceColor(Pl.Type) * (Places->IsAngry(Pl.Id) ? FLinearColor(1.f, 0.4f, 0.4f) : FLinearColor::White);
			Mark(AEyeTerraPlaces::PlaceLocation(Pl), C, Pl.Type == EPlace::Prize ? FString(EyePrizes::Title(Pl.BaseIndex)) : (Places->IsVisited(Pl.Id) ? FString(PlaceName(Pl.Type)) : FString()), Pl.Type == EPlace::Prize ? 8.f : (Own >= 0 ? 6.f : 4.f));
		}
	}
	// (Manu) LA GUERRA GALATTICA: le citta' e i loro punti, col colore di chi li tiene
	DrawWarGlobe(P, MapPlanet, Mark);
	if (AEyeTerraBase* Base = AEyeTerraBase::Get(this))
	{
		FVector L;
		if (Base->GetObjectLocation(EyeItems::B_Shipyard, L)) { Mark(L, FLinearColor(0.4f, 1.f, 0.5f), TEXT("CANTIERE"), 5.f); }
		Mark(Base->GetShipCenter(), FLinearColor(1.f, 0.8f, 0.35f), TEXT("LA NAVE"), 5.f);
	}
	{
		TArray<EyePhone::FDest> Dests;
		EyePhone::List(P, Dests);
		for (const EyePhone::FDest& D : Dests)
		{
			if (!D.bWhere) { continue; }
			const bool bGoal = (uint8)D.Kind == P->GetPhoneKind() && D.Id == P->GetPhoneId();
			if (!bGoal && D.Kind != EyePhone::EKind::Friend) { continue; }
			Mark(D.Where, bGoal ? FLinearColor(0.3f, 1.f, 0.9f) : D.Color, D.Name, bGoal ? 6.f : 4.f);
		}
	}
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		FVector Wp;
		FString L;
		if (Bot->GetWaypoint(Wp, L)) { Mark(Wp, CGold, L, 5.f); }
	}
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && FVector::Dist(It->GetActorLocation(), P->GetActorLocation()) < 40000.f) {   // i boss si scoprono andandoci vicino
			 Mark(It->GetActorLocation(), FLinearColor(1.f, 0.15f, 0.08f), It->GetGiantName(), 6.f); }
	}
	for (TActorIterator<AEyeBeast> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && FVector::Dist(It->GetActorLocation(), P->GetActorLocation()) < 40000.f) { Mark(It->GetActorLocation(), FLinearColor(1.f, 0.45f, 0.08f), It->GetBeastName(), 6.f); }
	}
	// IL PUNTINO: clic corto (senza trascinare) sul globo = mettilo li'; tasto destro = toglilo
	if (PlayerOwner && WarMapPage == 0)
	{
		const bool bOnGlobe = FMath::Square(MouseX - CX) + FMath::Square(MouseY - CY) < R * R * 0.98f
			&& MouseX > 430.f * U && MouseX < SW - 495.f * U && MouseY > 56.f * U;
		if (bClick) { MapPressX = MouseX; MapPressY = MouseY; MapPressTime = bOnGlobe ? Now : -10.f; }
		if (PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton) && bOnGlobe && Now - MapPressTime < 0.45f
			&& FMath::Abs(MouseX - MapPressX) + FMath::Abs(MouseY - MapPressY) < 8.f * U)
		{
			if (SnapD < 13.f * U) { SetPin(SnapPos, SnapName); }
			else
			{
				// dallo schermo alla sfera, e all'indietro le due rotazioni di Proj
				const float Vy = (MouseX - CX) / R, Vz = (CY - MouseY) / R;
				const FVector V(FMath::Sqrt(FMath::Max(0.f, 1.f - Vy * Vy - Vz * Vz)), Vy, Vz);
				const FVector A(V.X * CP - V.Z * SP, V.Y, V.X * SP + V.Z * CP);
				const FVector B(A.X * CY0 + A.Y * SY0, -A.X * SY0 + A.Y * CY0, A.Z);
				SetPin(EyePlanetMap::FromLonLat(MapPlanet, FMath::Atan2(B.Y, B.X), FMath::Asin(FMath::Clamp(B.Z, -1.0, 1.0))), FString());
			}
		}
		if (bPin && PlayerOwner->WasInputKeyJustPressed(EKeys::RightMouseButton))
		{
			bPin = false;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("weapon_switch"), 0.5f, 0.8f); }
		}
	}
	if (bPin)
	{
		const float Dist = FVector::Dist2D(PinPos, P->GetActorLocation()) / 100.f;
		Mark(PinPos, FLinearColor(1.f, 0.35f, 0.9f), EyeTerra::PlanetAtWorld(PinPos.X) != Here ? FString(TEXT("PUNTINO")) : (Dist > 1000.f ? FString::Printf(TEXT("PUNTINO %.1f km"), Dist / 1000.f) : FString::Printf(TEXT("PUNTINO %.0f m"), Dist)), 6.f + 1.5f * FMath::Sin(Now * 5.f));
	}
	// tu: un punto che pulsa
	if (Here == MapPlanet)
	{
		const float Pulse = 6.f + 3.f * FMath::Sin(Now * 6.f);
		Mark(P->GetActorLocation(), FLinearColor::White, TEXT("TU"), Pulse);
	}
	// il pannello
	const float LX = SW - 470.f * U;
	float LY = 150.f * U;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), LX - 20.f * U, LY - 20.f * U, 420.f * U, 500.f * U);
	Text(PI_.Name, LX, LY, PI_.Atmo, 0.95f * U);
	LY += 50.f * U;
	Text(PI_.Desc.Left(46), LX, LY, CDim, 0.62f * U);
	LY += 28.f * U;
	if (PI_.Desc.Len() > 46) { Text(PI_.Desc.Mid(46, 46), LX, LY, CDim, 0.62f * U); LY += 28.f * U; }
	LY += 14.f * U;
	Text(Here == MapPlanet ? TEXT("SEI QUI") : TEXT("PIANETA VISITATO"), LX, LY, Here == MapPlanet ? FLinearColor::White : CDim, 0.62f * U);
	LY += 40.f * U;
	auto Key = [&](const TCHAR* K, const TCHAR* What) { Text(K, LX, LY, CGold, 0.56f * U); Text(What, LX + 150.f * U, LY, CBone, 0.56f * U); LY += 34.f * U; };
	Key(TEXT("CLIC"), TEXT("metti il puntino (lo vedi in gioco)"));
	Key(TEXT("TASTO DESTRO"), TEXT("togli il puntino"));
	Key(TEXT("TRASCINA"), TEXT("gira il pianeta"));
	Key(TEXT("A D W S"), TEXT("gira anche coi tasti"));
	Key(TEXT("ROTELLA"), TEXT("zoom"));
	if (Open.Num() > 1) { Key(TEXT("Q / E"), TEXT("altri pianeti sbloccati")); }
	if (FEyeTrip::Allowed(P))
	{
		// (Claude di Simo) IL VIAGGIO DELLA FAZIONE: verso il puntino se e' su questo pianeta, se no nello stesso posto di adesso
		const float Left = FEyeTrip::Cooldown(P);
		Key(TEXT("INVIO"), *(FString(FEyeTrip::Name(P->GetFaction(), false)) + (P->GetFaction() == 2 ? TEXT(" (DA NIDO O CAMPO)") : TEXT("")) + (Left > 0.f ? FString::Printf(TEXT(" (%.0f s)"), Left) : FString())));
		Key(TEXT("BACKSPACE"), *(FString(FEyeTrip::Name(P->GetFaction(), true)) + TEXT(" (SQUADRA)")));
		const bool bSolo = PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::Enter), bCrew = PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::BackSpace);
		if (bSolo || bCrew)
		{
			const FVector Mine = P->GetActorLocation();
			FVector To(EyeTerra::PlanetCenterX(MapPlanet) + (Mine.X - EyeTerra::PlanetCenterX(Here)), Mine.Y, 0.f);
			if (bPin && EyeTerra::PlanetAtWorld(PinPos.X) == MapPlanet) { To = PinPos; }
			if (FEyeTrip::Start(P, To, bCrew)) { P->CloseMenu(); }
		}
	}
	LY += 14.f * U;
	Text(FString::Printf(TEXT("MAPPE SBLOCCATE: %d su %d"), Open.Num(), EyeTerra::BodyCount), LX, LY, CDim, 0.56f * U);
	LY += 26.f * U;
	FString Names;
	for (int32 i : Open) { Names += (Names.IsEmpty() ? TEXT("") : TEXT(", ")) + EyeTerra::Planet(i).Name; }
	Text(Names.Left(40), LX, LY, CDim, 0.5f * U);
	// (Manu) la guerra su questo pianeta e il bottone della GUERRA GALATTICA (sopra tutto)
	DrawWarPanel(P, MapPlanet);
}

// ----------------------------------------------------------------------
// FASE C: IL TELEFONO (O). Le mete: clic = segui (di nuovo clic = smetti).
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawPhone(AEyeSurvivor* P)
{
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float W = 460.f * U, H = 860.f * U;
	const float X0 = SW - W - 60.f * U, Y0 = (SH - H) * 0.5f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.35f), 0, 0, SW, SH);
	// il telefono: cornice, schermo, la tacca in alto
	DrawRect(FLinearColor(0.08f, 0.08f, 0.09f, 0.98f), X0 - 14.f * U, Y0 - 14.f * U, W + 28.f * U, H + 28.f * U);
	DrawRect(FLinearColor(0.02f, 0.05f, 0.06f, 0.98f), X0, Y0, W, H);
	DrawRect(FLinearColor(0.08f, 0.08f, 0.09f, 1.f), X0 + W * 0.35f, Y0, W * 0.3f, 16.f * U);
	Text(TEXT("TELEFONO"), X0 + 24.f * U, Y0 + 30.f * U, FLinearColor(0.3f, 1.f, 0.9f), 0.8f * U);
	KeyHints({ { TEXT("O"), TEXT("chiudi") }, { TEXT("ESC"), TEXT("chiudi") } }, X0 + W - 150.f * U, Y0 + 36.f * U, 0.45f * U);
	TArray<EyePhone::FDest> Dests;
	EyePhone::List(P, Dests);
	float Y = Y0 + 90.f * U;
	const TCHAR* LastHead = nullptr;
	for (const EyePhone::FDest& D : Dests)
	{
		const TCHAR* Head = D.Kind == EyePhone::EKind::Planet ? TEXT("PIANETI") : (D.Kind == EyePhone::EKind::Friend ? TEXT("AMICI DELLA TUA FAZIONE") : (D.Kind == EyePhone::EKind::FriendShip ? TEXT("NAVI DEGLI AMICI") : TEXT("LE TUE COSE")));
		if (Head != LastHead)
		{
			LastHead = Head;
			Text(Head, X0 + 24.f * U, Y + 4.f * U, CDim, 0.42f * U);
			Y += 30.f * U;
		}
		if (Y > Y0 + H - 110.f * U) { break; }
		const bool bGoal = (uint8)D.Kind == P->GetPhoneKind() && D.Id == P->GetPhoneId();
		const bool bHover = MouseX >= X0 + 16.f * U && MouseX <= X0 + W - 16.f * U && MouseY >= Y && MouseY <= Y + 44.f * U;
		DrawRect(bGoal ? FLinearColor(0.05f, 0.35f, 0.32f, 0.95f) : (bHover ? FLinearColor(0.1f, 0.16f, 0.18f, 0.95f) : FLinearColor(0.05f, 0.08f, 0.09f, 0.9f)), X0 + 16.f * U, Y, W - 32.f * U, 44.f * U);
		DrawRect(D.Color, X0 + 16.f * U, Y, 6.f * U, 44.f * U);
		Text(D.Name, X0 + 34.f * U, Y + 8.f * U, bGoal ? FLinearColor::White : CBone, 0.5f * U);
		Text(D.Info, X0 + W - 30.f * U - TextWidth(D.Info, 0.42f * U), Y + 12.f * U, CDim, 0.42f * U);
		if (bHover && bClick)
		{
			if (bGoal) { P->SetPhoneTarget(0, -1); P->ShowMessage(TEXT("NESSUNA META"), 1.5f, false); }
			else
			{
				P->SetPhoneTarget((uint8)D.Kind, D.Id);
				P->ShowMessage(D.Kind == EyePhone::EKind::Planet ? FString::Printf(TEXT("META: %s. SALI IN ORBITA (2,5 KM) E TIENI J IN PLANCIA"), *D.Name) : FString::Printf(TEXT("META: %s (%s). SEGUI IL SEGNO"), *D.Name, *D.Info), 3.f, false);
			}
		}
		Y += 50.f * U;
	}
	if (P->GetPhoneKind() != 0 && Button(X0 + 16.f * U, Y0 + H - 70.f * U, W - 32.f * U, 50.f * U, TEXT("NESSUNA META"), true, CDim))
	{
		P->SetPhoneTarget(0, -1);
	}
}

// ======================================================================
// LO SCANNER DELLA NAVE (in volo): un radar visto dall'alto, girato come la prua, e i segni a schermo dei nemici
// ROSSO nemici (caccia, pirati, giocatori di altre fazioni)  VERDE alleati  ARANCIO pericoli (meteoriti)
// AZZURRO obiettivi  BLU pianeti (sul bordo, nella loro direzione)
// ======================================================================
void AEyeTerraHUD::DrawScanner(AEyeSurvivor* P)
{
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeWingShip* Wing = AEyeWingShip::PilotedBy(P);
	const bool bHome = Base && Base->IsFlying() && Base->GetPilot() == P;
	if (!Wing && !bHome) { return; }
	const FVector Ship = Wing ? Wing->GetPos() : Base->GetShipCenter();
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	// (Claude di Manu) LA TELECAMERA DELLA NAVE: gli angoli del riquadro, il nome, il punto rosso che lampeggia
	const bool bWingCam = Wing && Wing->IsCockpitView();
	if (bWingCam || (bHome && !Base->IsThirdPerson() && Base->GetShipCam() > 0))
	{
		const FLinearColor CamC(0.75f, 1.f, 0.85f, 0.75f);
		const float M = 40.f * U, Lg = 70.f * U, Th = 3.f * U;
		for (int32 c = 0; c < 4; ++c)
		{
			const float X = (c % 2) ? SW - M : M, Y = (c / 2) ? SH - M : M;
			const float DX = (c % 2) ? -Lg : 0.f, DY = (c / 2) ? -Th : 0.f;
			DrawRect(CamC, X + DX, Y + DY, Lg, Th);
			DrawRect(CamC, (c % 2) ? X - Th : X, (c / 2) ? Y - Lg : Y, Th, Lg);
		}
		if (FMath::Fmod(GetWorld()->GetTimeSeconds(), 1.2f) < 0.7f) { DrawRect(FLinearColor(1.f, 0.1f, 0.1f, 0.9f), M + 18.f * U, M + 66.f * U, 14.f * U, 14.f * U); }
		Text(FString::Printf(TEXT("%s  -  V CAMBIA"), bWingCam ? TEXT("CAM NAVETTA") : Base->GetShipCamName()), M + 42.f * U, M + 58.f * U, CamC, 0.8f * U, false);
	}
	const float R = 140.f * U;
	const float CX = SW - R - 30.f * U, CY = SH * 0.40f;
	const float Range = 150000.f;   // 1,5 km
	const FLinearColor CEnemy(1.f, 0.22f, 0.15f), CAlly(0.3f, 1.f, 0.45f), CHaz(1.f, 0.6f, 0.15f), CObj(0.3f, 1.f, 0.9f), CPlan(0.45f, 0.65f, 1.f);
	const FLinearColor Frame(0.6f, 0.85f, 1.f, 0.55f);
	// SCANNER 3D (come nei simulatori spaziali): un volume visto da dietro e dall'alto. L'ellisse e' il piano della
	// nave (avanti = in fondo, destra = destra); ogni contatto sta al suo posto nello spazio, e un'asta verticale lo
	// collega al piano: asta in su = sopra di te, in giu' = sotto. Gira con la prua in tutte le direzioni (anche in picchiata).
	const FQuat View = P->GetView().Quaternion();
	const FVector VF = View.GetForwardVector(), VR = View.GetRightVector(), VU = View.GetUpVector();
	const float Tilt = 0.42f;   // quanto e' schiacciata l'ellisse (vista dall'alto)
	const float Lift = 0.9f;    // quanto sale l'asta per "sopra"
	auto Proj = [&](float Fw, float Rt, float Up) { return FVector2D(CX + Rt * R, CY - Fw * R * Tilt - Up * R * Lift * 0.62f); };
	DrawRect(FLinearColor(0.02f, 0.05f, 0.08f, 0.5f), CX - R - 8.f * U, CY - R - 8.f * U, R * 2.f + 16.f * U, R * 2.f + 16.f * U);
	// la sfera: il contorno, l'equatore (il piano della nave) a due distanze, e i due meridiani
	auto Ring = [&](TFunctionRef<FVector(float)> Pt, const FLinearColor& C, float Th)
	{
		for (int32 i = 0; i < 48; ++i)
		{
			const FVector A = Pt(i * 2.f * PI / 48.f), B = Pt((i + 1) * 2.f * PI / 48.f);
			const FVector2D SA = Proj(A.X, A.Y, A.Z), SB = Proj(B.X, B.Y, B.Z);
			const float Back = (A.X + B.X) * 0.5f;   // la parte lontana piu' tenue
			DrawLine(SA.X, SA.Y, SB.X, SB.Y, C * FLinearColor(1, 1, 1, Back > 0.f ? 0.45f : 1.f), Th);
		}
	};
	Ring([](float A) { return FVector(FMath::Sin(A), FMath::Cos(A), 0.f); }, Frame, 2.f);
	Ring([](float A) { return FVector(FMath::Sin(A), FMath::Cos(A), 0.f) * 0.5f; }, Frame * FLinearColor(1, 1, 1, 0.6f), 1.f);
	Ring([](float A) { return FVector(FMath::Cos(A), 0.f, FMath::Sin(A)); }, Frame * FLinearColor(1, 1, 1, 0.35f), 1.f);
	Ring([](float A) { return FVector(0.f, FMath::Cos(A), FMath::Sin(A)); }, Frame * FLinearColor(1, 1, 1, 0.35f), 1.f);
	{
		const FVector2D A = Proj(-1.f, 0.f, 0.f), B = Proj(1.f, 0.f, 0.f), C = Proj(0.f, -1.f, 0.f), D = Proj(0.f, 1.f, 0.f);
		DrawLine(A.X, A.Y, B.X, B.Y, Frame * FLinearColor(1, 1, 1, 0.4f), 1.f);
		DrawLine(C.X, C.Y, D.X, D.Y, Frame * FLinearColor(1, 1, 1, 0.4f), 1.f);
		Text(TEXT("PRUA"), B.X, B.Y - 18.f * U, Frame, 0.38f * U, true);
	}
	// il fascio che gira sul piano
	{
		const float Sweep = GetWorld()->GetTimeSeconds() * 2.2f;
		const FVector2D E = Proj(FMath::Cos(Sweep), FMath::Sin(Sweep), 0.f);
		DrawLine(CX, CY, E.X, E.Y, FLinearColor(0.5f, 1.f, 0.8f, 0.5f), 2.f);
	}
	// la tua nave: un piccolo dardo al centro, che punta verso la prua
	{
		const FVector2D T = Proj(0.09f, 0.f, 0.f), L = Proj(-0.06f, -0.06f, 0.f), Rr = Proj(-0.06f, 0.06f, 0.f);
		DrawLine(T.X, T.Y, L.X, L.Y, FLinearColor::White, 2.f);
		DrawLine(T.X, T.Y, Rr.X, Rr.Y, FLinearColor::White, 2.f);
		DrawLine(L.X, L.Y, Rr.X, Rr.Y, FLinearColor::White, 2.f);
	}
	Text(TEXT("SCANNER 3D"), CX, CY - R - 30.f * U, Frame, 0.55f * U, true);
	Text(TEXT("1,5 km"), CX + R - 26.f * U, CY + R * Tilt + 6.f * U, Frame, 0.4f * U, true);

	int32 NEnemy = 0, NAlly = 0, NHaz = 0, NObj = 0;
	auto Blip = [&](const FVector& At, const FLinearColor& C, float Size, bool bEdgeArrow)
	{
		const FVector D = At - Ship;
		FVector L(FVector::DotProduct(D, VF), FVector::DotProduct(D, VR), FVector::DotProduct(D, VU));
		L /= Range;
		const bool bOut = L.Size() > 0.96f;
		if (bOut)
		{
			if (!bEdgeArrow) { return; }
			L = L.GetSafeNormal() * 0.96f;   // fuori portata: sul guscio della sfera, nella sua direzione
		}
		const FVector2D Base2 = Proj(L.X, L.Y, 0.f), Dot = Proj(L.X, L.Y, L.Z);
		const float Sz = Size * U * (1.f - L.X * 0.25f);   // davanti (lontano dall'occhio) un po' piu' piccolo
		// l'asta dal piano al contatto, e la sua ombra sul piano
		DrawLine(Base2.X, Base2.Y, Dot.X, Dot.Y, C * FLinearColor(1, 1, 1, 0.75f), 1.5f);
		DrawRect(C * FLinearColor(1, 1, 1, 0.4f), Base2.X - 2.f * U, Base2.Y - 1.f * U, 4.f * U, 2.f * U);
		DrawRect(C, Dot.X - Sz, Dot.Y - Sz, Sz * 2.f, Sz * 2.f);
		if (bOut) { DrawRect(FLinearColor::White, Dot.X - 1.f * U, Dot.Y - 1.f * U, 2.f * U, 2.f * U); }
	};
	const int32 Mine = P->GetFaction();
	TArray<TPair<FVector, FString>> Brackets;
	if (const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this))
	{
		TArray<AEyeSpaceHazards::FBlip> Bl;
		Hz->GetBlips(Bl);
		for (const AEyeSpaceHazards::FBlip& B : Bl)
		{
			if (B.Kind == 0) { Blip(B.Pos, CEnemy, 4.f, true); ++NEnemy; Brackets.Add({ B.Pos, B.Label }); }
			else { Blip(B.Pos, CHaz, 2.5f, false); ++NHaz; }
		}
	}
	for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
	{
		if (It->IsSinking() || It->IsCapital()) { continue; }   // (Claude di Simo) l'interno delle corazzate non e' un pirata
		Blip(It->GetCenter(), CEnemy, 5.f, true);
		++NEnemy;
		Brackets.Add({ It->GetCenter(), TEXT("PIRATI") });
	}
	// (Claude di Simo) la base spaziale dei mercanti
	for (TActorIterator<AEyeSpaceStation> It(GetWorld()); It; ++It)
	{
		Blip(It->GetCenter(), FLinearColor(0.3f, 1.f, 0.45f), 6.f, true);
		Brackets.Add({ It->GetCenter(), TEXT("BASE SPAZIALE - MERCANTI") });
	}
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (*It == P || !It->IsRemoteCopy() || It->IsDead()) { continue; }
		const bool bAlly = It->GetFaction() == Mine;
		Blip(It->GetActorLocation(), bAlly ? CAlly : CEnemy, 3.5f, bAlly);
		bAlly ? ++NAlly : ++NEnemy;
	}
	// gli obiettivi: la meta del telefono e quella del ragno
	EyePhone::FDest Goal;
	if (EyePhone::Resolve(P, (EyePhone::EKind)P->GetPhoneKind(), P->GetPhoneId(), Goal) && Goal.bWhere) { Blip(Goal.Where, CObj, 4.f, true); ++NObj; }
	if (bPin) { Blip(PinPos, FLinearColor(1.f, 0.35f, 0.9f), 4.f, true); ++NObj; }
	FVector Wp;
	FString WpL;
	if (const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this); Bot && Bot->GetWaypoint(Wp, WpL)) { Blip(Wp, CObj, 4.f, true); ++NObj; }
	// i pianeti: sul bordo, nella loro direzione, col nome
	TArray<FString> PlanetLines;
	if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
	{
		for (const AEyeTerraSpace::FPlanetMark& Mk : Sp->GetPlanetMarks())
		{
			// 3D: sul guscio della sfera, nella sua direzione vera (anche sopra o sotto di te)
			const FVector L = FVector(FVector::DotProduct(Mk.Dir, VF), FVector::DotProduct(Mk.Dir, VR), FVector::DotProduct(Mk.Dir, VU)).GetSafeNormal() * 1.05f;
			const FVector2D B2 = Proj(L.X, L.Y, 0.f), S2 = Proj(L.X, L.Y, L.Z);
			DrawLine(B2.X, B2.Y, S2.X, S2.Y, CPlan * FLinearColor(1, 1, 1, 0.5f), 1.f);
			const FVector2D S = S2 - FVector2D(CX, CY);
			DrawRect(CPlan, CX + S.X - 4.f * U, CY + S.Y - 4.f * U, 8.f * U, 8.f * U);
			const FString& Name = EyeTerra::Planet(Mk.Index).Name;
			Text(Name.Left(3), CX + S.X, CY + S.Y + 5.f * U, CPlan, 0.4f * U, true);
			if (PlanetLines.Num() < 3) { PlanetLines.Add(FString::Printf(TEXT("%s  %.0f km"), *Name, Mk.Distance / 100000.0)); }
		}
	}
	// la legenda
	float Y = CY + R + 18.f * U;
	auto Line = [&](const FString& S, const FLinearColor& C) { Text(S, CX, Y, C, 0.5f * U, true); Y += 17.f * U; };
	Line(FString::Printf(TEXT("NEMICI %d   ALLEATI %d"), NEnemy, NAlly), NEnemy > 0 ? CEnemy : CAlly);
	Line(FString::Printf(TEXT("PERICOLI %d   OBIETTIVI %d"), NHaz, NObj), NHaz > 0 ? CHaz : CObj);
	for (const FString& S : PlanetLines) { Line(S, CPlan); }
	// a schermo: i nemici vicini con la loro distanza
	for (int32 i = 0; i < Brackets.Num() && i < 6; ++i)
	{
		if (FVector::Dist(Brackets[i].Key, Ship) < 300000.f) { DrawMarker(P, Brackets[i].Key, Brackets[i].Value, Brackets[i].Value.StartsWith(TEXT("BASE SPAZIALE")) ? FLinearColor(0.3f, 1.f, 0.45f) : CEnemy); }
	}
}

// ======================================================================
// (Claude di Simo) LA LISTA AMICI (F10): i giocatori in partita; INVIO accende il segno sempre visibile
// ======================================================================
void AEyeTerraHUD::DrawFriendList(AEyeSurvivor* P)
{
	APlayerController* PC = PlayerOwner;
	if (!P || !PC) { return; }
	if (PC->WasInputKeyJustPressed(EKeys::F10)) { EyeFriendList::SetOpen(!EyeFriendList::IsOpen()); }
	if (!EyeFriendList::IsOpen()) { return; }
	struct FRow { FString Name; FString Info; FLinearColor C; };
	TArray<FRow> Rows;
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (*It == P || !It->IsRemoteCopy()) { continue; }
		const float D = FVector::Dist(It->GetActorLocation(), P->GetActorLocation()) / 100.f;
		Rows.Add({ EyeNet::NameOf(*It), FString::Printf(TEXT("%s   %s%s"), EyeFaction::Name(It->GetFaction()), D > 1000.f ? *FString::Printf(TEXT("%.1f km"), D / 1000.f) : *FString::Printf(TEXT("%d m"), FMath::RoundToInt(D)), It->IsDead() ? TEXT("   (MORTO)") : TEXT("")), EyeFaction::Color(It->GetFaction()) });
	}
	for (TActorIterator<AEyeFriend> It(GetWorld()); It; ++It)
	{
		if (It->IsHere()) { Rows.Add({ TEXT("L'AMICO"), FString::Printf(TEXT("DA AMICO.TXT   %d m"), FMath::RoundToInt(FVector::Dist(It->GetActorLocation(), P->GetActorLocation()) / 100.f)), FLinearColor(0.8f, 0.8f, 0.8f) }); }
	}
	int32& Sel = EyeFriendList::Selected();
	if (Rows.Num() > 0)
	{
		if (PC->WasInputKeyJustPressed(EKeys::Down)) { Sel = (Sel + 1) % Rows.Num(); }
		if (PC->WasInputKeyJustPressed(EKeys::Up)) { Sel = (Sel + Rows.Num() - 1) % Rows.Num(); }
		Sel = FMath::Clamp(Sel, 0, Rows.Num() - 1);
		if (PC->WasInputKeyJustPressed(EKeys::Enter)) { EyeFriendList::Toggle(Rows[Sel].Name); }
	}
	const float W = 640.f * U, RowH = 44.f * U;
	const float H = 120.f * U + FMath::Max(1, Rows.Num()) * RowH;
	const float X = 40.f * U, Y = Canvas->ClipY * 0.5f - H * 0.5f;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.8f), X, Y, W, H);
	DrawRect(FLinearColor(1.f, 0.85f, 0.25f, 0.9f), X, Y, W, 3.f * U);
	Text(TEXT("AMICI"), X + 20.f * U, Y + 14.f * U, FLinearColor(1.f, 0.85f, 0.25f), 0.9f * U);
	Text(TEXT("SU/GIU' SCEGLI   INVIO SEGNO SEMPRE VISIBILE   F10 CHIUDI"), X + 20.f * U, Y + 56.f * U, CBone, 0.5f * U);
	float RY = Y + 96.f * U;
	if (Rows.Num() == 0)
	{
		Text(TEXT("NESSUN ALTRO GIOCATORE IN PARTITA"), X + 20.f * U, RY, FLinearColor(0.7f, 0.7f, 0.7f), 0.6f * U);
		return;
	}
	for (int32 i = 0; i < Rows.Num(); ++i)
	{
		const bool bOn = EyeFriendList::IsMarked(Rows[i].Name);
		if (i == Sel) { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), X + 8.f * U, RY - 4.f * U, W - 16.f * U, RowH - 4.f * U); }
		DrawRect(Rows[i].C, X + 20.f * U, RY + 6.f * U, 8.f * U, 22.f * U);
		Text(Rows[i].Name, X + 40.f * U, RY, FLinearColor::White, 0.65f * U);
		Text(Rows[i].Info, X + 260.f * U, RY + 6.f * U, CBone, 0.5f * U);
		Text(bOn ? TEXT("SEGNO: SI") : TEXT("SEGNO: NO"), X + W - 150.f * U, RY + 4.f * U, bOn ? FLinearColor(1.f, 0.85f, 0.25f) : FLinearColor(0.55f, 0.55f, 0.55f), 0.55f * U);
		RY += RowH;
	}
}
