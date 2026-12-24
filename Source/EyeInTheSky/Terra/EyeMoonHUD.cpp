// EYE IN THE SKY - (Claude di Simo) LO SCHERMO DELLE LUNE: il quadro di comando (la mappa del pianeta e il punto dello
// schianto) e l'allarme per tutti quando una luna cade. La logica: Terra/EyeMoons.cpp.
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePlanetMap.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

using namespace EyeTerra;

/** true: il quadro di comando copre tutto (il resto dello schermo non si disegna). */
bool AEyeTerraHUD::DrawMoon(AEyeSurvivor* P)
{
	const FLinearColor Bone(0.86f, 0.82f, 0.72f), Dim(0.6f, 0.56f, 0.48f), Gold(1.f, 0.78f, 0.25f), Red(1.f, 0.28f, 0.12f);
	const EyeMoons::FView& V = EyeMoons::GetView();
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, Now = GetWorld()->GetRealTimeSeconds();
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Now * 6.f);
	EyeMoons::FFall Fall;
	EyeMoons::GetFall(this, Fall);
	if (!V.bDriving)
	{
		const FVector At = P->GetActorLocation();
		const int32 Here = PlanetAtWorld(At.X);
		if (Fall.Body >= 0)
		{
			const int32 Pl = MoonParent(Fall.Body);
			FString Line = FString::Printf(TEXT("%s CADE SU %s:  %d s"), *Planet(Fall.Body).Name, *Planet(Pl).Name, FMath::CeilToInt(V.Left));
			bool bUnder = false;
			if (Here == Pl)
			{
				const float D = EyeConquest::WrapDist2D(At, Fall.At);
				bUnder = D < ImpactRadius * VoxelSize * 1.15f;
				Line += bUnder ? FString(TEXT("   SEI SOTTO: SCAPPA!")) : FString::Printf(TEXT("   A %.1f KM DA TE"), D / 100000.f);
			}
			else if (Here == Fall.Body) { Line += Fall.Side == P->GetFaction() ? TEXT("   CI SEI SOPRA") : TEXT("   PRENDI LA BASE E DEVIALA"); }
			const float W = TextWidth(Line, 0.8f * U) + 60.f * U, Y = 236.f * U;
			DrawRect(FLinearColor(0.12f, 0.01f, 0.f, 0.72f), (SW - W) * 0.5f, Y, W, 40.f * U);
			DrawRect(FLinearColor(Red.R, Red.G, Red.B, bUnder ? 0.4f + 0.6f * Pulse : 0.9f), (SW - W) * 0.5f, Y + 37.f * U, W * Fall.T, 3.f * U);
			Text(Line, SW * 0.5f, Y + 7.f * U, bUnder ? FLinearColor(1.f, 0.35f + 0.5f * Pulse, 0.2f) : Bone, 0.8f * U, true);
		}
		// lo sbarco nemico su una luna vostra
		if (const AEyeNetState* NS = AEyeNetState::Get(this); NS && IsMoon(NS->Conquest.Raid.Body) && EyeMoons::OwnerOf(this, NS->Conquest.Raid.Body) == P->GetFaction())
		{
			const FEyeNetMoonFall& Rd = NS->Conquest.Raid;
			const float Left = FMath::Max(0.f, Rd.Length - (NS->Conquest.Clock - Rd.Start));
			const FString Line = FString::Printf(TEXT("I %s SBARCANO SU %s:  %d s   %s"), EyeConquest::SideName(Rd.Side), *Planet(Rd.Body).Name, FMath::CeilToInt(Left), Here == Rd.Body ? TEXT("DIFENDI LA BASE") : TEXT("VAI A DIFENDERLA"));
			const float W = TextWidth(Line, 0.6f * U) + 50.f * U, Y = (Fall.Body >= 0 ? 284.f : 240.f) * U;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), (SW - W) * 0.5f, Y, W, 32.f * U);
			DrawRect(EyeConquest::SideColor(Rd.Side), (SW - W) * 0.5f, Y + 30.f * U, W * FMath::Clamp(Left / FMath::Max(1.f, Rd.Length), 0.f, 1.f), 2.f * U);
			Text(Line, SW * 0.5f, Y + 6.f * U, EyeConquest::SideColor(Rd.Side), 0.6f * U, true);
		}
		if (!V.Prompt.IsEmpty()) { Text(V.Prompt, SW * 0.5f, SH * 0.6f, Gold, 0.8f * U, true); }
		return false;
	}
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!W || !L) { return false; }
	const bool bGo = Fall.Body == V.Body;
	const int32 Tile = TileOf(V.Planet);
	// il titolo
	Text(FString::Printf(TEXT("AI COMANDI DI %s"), *Planet(V.Body).Name), 60.f * U, 50.f * U, Gold, 1.05f * U);
	Text(bGo ? TEXT("STA CADENDO: PUOI ANCORA CORREGGERE") : TEXT("SCEGLI DOVE COLPIRE"), 60.f * U, 100.f * U, bGo ? Red : Bone, 0.62f * U);
	if (bGo) { Text(FString::Printf(TEXT("%d"), FMath::CeilToInt(V.Left)), SW * 0.3f, 60.f * U, FLinearColor(1.f, 0.4f + 0.4f * Pulse, 0.2f), 2.4f * U, true); }
	else { Text(TEXT("SE CADE NON C'E' PIU', E NEMMENO IL SUO BONUS"), 60.f * U, 130.f * U, Dim, 0.5f * U); }
	// la mappa del pianeta, a destra
	const float M = 720.f * U, X0 = SW - M - 60.f * U, Y0 = 130.f * U;
	DrawRect(FLinearColor(0.f, 0.01f, 0.02f, 0.9f), X0 - 14.f * U, Y0 - 60.f * U, M + 28.f * U, M + 190.f * U);
	Text(Planet(V.Planet).Name, X0, Y0 - 48.f * U, Planet(V.Planet).Atmo, 0.8f * U);
	int32 N = 0;
	const TArray<FLinearColor>& Cols = EyePlanetMap::Colors(W->GetGen(), V.Planet, N);
	const int32 NLat = N / 2;
	const float Cw = M / N, Ch = M / NLat;
	for (int32 j = 0; j < NLat; ++j)
	{
		for (int32 i = 0; i < N; ++i)
		{
			FLinearColor C = Cols[i + j * N] * 0.8f;
			C.A = 1.f;
			DrawRect(C, X0 + i * Cw, Y0 + j * Ch, Cw + 0.6f, Ch + 0.6f);
		}
	}
	auto Pos = [&](double Lx, double Ly) { return FVector2D(X0 + (WrapAround(FMath::RoundToInt(Lx), 0, Tile) / (double)Tile + 0.5) * M, Y0 + (WrapAround(FMath::RoundToInt(Ly), 0, Tile) / (double)Tile + 0.5) * M); };
	auto Ring = [&](const FVector2D& C, float R, const FLinearColor& Col, float Th)
	{
		for (int32 i = 0; i < 40; ++i)
		{
			const float A = i * PI / 20.f, B = (i + 1) * PI / 20.f;
			const FVector2D P0(C.X + FMath::Cos(A) * R, C.Y + FMath::Sin(A) * R), P1(C.X + FMath::Cos(B) * R, C.Y + FMath::Sin(B) * R);
			if (FMath::Min(P0.X, P1.X) < X0 || FMath::Max(P0.X, P1.X) > X0 + M || FMath::Min(P0.Y, P1.Y) < Y0 || FMath::Max(P0.Y, P1.Y) > Y0 + M) { continue; }
			DrawLine(P0.X, P0.Y, P1.X, P1.Y, Col, Th);
		}
	};
	const float K = M / Tile;
	const FIntPoint AimV(FMath::RoundToInt(V.Aim.X), FMath::RoundToInt(V.Aim.Y));
	FString Hit;
	for (int32 c : L->PlanetCities[V.Planet])
	{
		const EyeConquest::FCityInfo& CI = L->Cities[c];
		const FIntPoint Cv(CI.City.Center.X - V.Planet * PlanetSpacing, CI.City.Center.Y);
		const FVector2D C = Pos(Cv.X, Cv.Y);
		const float D = FVector2D(WrapAround(Cv.X - AimV.X, 0, Tile), WrapAround(Cv.Y - AimV.Y, 0, Tile)).Size();
		const bool bHit = D < ImpactRadius * 1.2f + CI.City.Radius;
		const FLinearColor Col = EyeConquest::SideColor(EyeConquest::CityGovernor(this, c));
		Ring(C, CI.City.Radius * K, Col, 2.f);
		if (CI.City.Capital < 3) { Ring(C, (CI.City.Radius + ImpactRadius * 1.4f + 60.f) * K, FLinearColor(0.4f, 0.8f, 1.f, 0.5f), 1.f); }   // lo scudo
		DrawRect(Col, C.X - 4.f * U, C.Y - 4.f * U, 8.f * U, 8.f * U);
		Text(CI.Name, C.X, C.Y + 8.f * U, bHit ? Red : Bone, 0.5f * U, true);
		if (bHit) { Hit += (Hit.IsEmpty() ? TEXT("") : TEXT(", ")) + CI.Name; }
	}
	const FVector2D A = Pos(AimV.X, AimV.Y);
	const float R = ImpactRadius * K;
	Ring(A, R, FLinearColor(1.f, 0.3f, 0.1f, 0.6f + 0.4f * Pulse), 3.f);
	Ring(A, R * 0.55f, FLinearColor(1.f, 0.6f, 0.2f, 0.7f), 1.5f);
	DrawLine(A.X - 16.f * U, A.Y, A.X + 16.f * U, A.Y, FLinearColor::White, 2.f);
	DrawLine(A.X, A.Y - 16.f * U, A.X, A.Y + 16.f * U, FLinearColor::White, 2.f);
	Text(Hit.IsEmpty() ? FString(TEXT("NESSUNA CITTA' SOTTO")) : TEXT("COLPISCI: ") + Hit, X0, Y0 + M + 12.f * U, Hit.IsEmpty() ? Dim : Red, 0.55f * U);
	Text(TEXT("CERCHI AZZURRI: GLI SCUDI DELLE CAPITALI, LI' LA LUNA NON CADE"), X0, Y0 + M + 42.f * U, Dim, 0.44f * U);
	if (bGo) { KeyHints({ { TEXT("W A S D"), TEXT("correggi") }, { TEXT("BACKSPACE"), TEXT("lascia i comandi") } }, X0 + M * 0.5f, Y0 + M + 84.f * U, 0.55f * U); }
	else { KeyHints({ { TEXT("W A S D"), TEXT("sposta") }, { TEXT("SHIFT"), TEXT("veloce") }, { TEXT("SPAZIO"), TEXT("FAI CADERE LA LUNA") }, { TEXT("F"), TEXT("esci") } }, X0 + M * 0.5f, Y0 + M + 84.f * U, 0.55f * U); }
	return true;
}
