// EYE IN THE SKY - (Claude di Manu) COME SI PRENDE UNA CITTA', spiegato mentre lo fai.
//
// In una citta' nemica le caserme si prendono UNA PER VOLTA:
//  - a sinistra i TRE PASSI (le caserme, lo scudo del palazzo, il palazzo): quello di adesso dice cosa fare in due mosse, SPEGNI IL
//    GENERATORE e ENTRA NEL RETTANGOLO;
//  - sullo schermo il BERSAGLIO giusto, uno per volta: la cornice sul generatore o sul rettangolo, coi metri; se sta fuori dallo
//    schermo, la freccia sul bordo dice da che parte girarsi;
//  - nel mondo un FASCIO DI LUCE sopra ogni bersaglio, che si vede da tutta la citta' (azzurro il generatore, d'oro il rettangolo).
#include "Camera/PlayerCameraManager.h"
#include "Terra/EyeHudFocus.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"

using namespace EyeConquest;

namespace
{
	const FLinearColor GBone(0.9f, 0.87f, 0.78f), GDim(0.58f, 0.55f, 0.48f, 0.9f), GGold(1.f, 0.78f, 0.25f), GGreen(0.35f, 0.95f, 0.5f);

	FLinearColor AimColor(bool bGen) { return bGen ? FLinearColor(0.25f, 0.8f, 1.f) : FLinearColor(1.f, 0.8f, 0.2f); }
}

bool AEyeWar::SiegeTargets(const AEyeSurvivor* Me, FEyeSiegeView& Out) const
{
	Out = FEyeSiegeView();
	const FLayout* L = EyeConquest::Get(this);
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!Me || !L || !NS || !IsRunning(this) || Me->GetFaction() > 2) { return false; }
	const FVector At = Me->GetActorLocation();
	const int32 City = CityAt(this, At, 25000.f), Mine = Me->GetFaction();
	if (City < 0 || (CityGovernor(this, City) == Mine && !EyeFrontline::On(this))) { return false; }
	const FCityInfo& CI = L->Cities[City];
	Out.City = City;
	Out.Left = -1.f;
	Out.bInside = FVector::Dist2D(At, CI.Center()) < CI.Radius();
	for (const FEyeNetCityRound& R : NS->Conquest.Rounds)
	{
		if (R.City != City) { continue; }
		if (R.Winner != 255) { return false; }               // finito: la notizia la da' il pannello
		if (R.Attacker != Mine) { Out.Other = R.Attacker; }  // la stanno assediando altri
		Out.Left = R.Left;
	}
	Out.Phase = Siege(this, City, Mine, Out.Done, Out.Total);
	if (Out.Phase <= 0) { return false; }
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		if (!IsSiegeTarget(this, City, Mine, p)) { continue; }
		FEyeSiegeView::FAim A;
		const FPoint& Pt = L->Points[p];
		const FEyeNetFront* F = EyeConquest::Front(this, p);
		A.bGen = IsShielded(this, p);
		A.Ground = A.bGen ? GeneratorFeet(p) : Pt.BarracksFeet();
		A.HP = A.bGen ? GeneratorHP(this, p) : (F && F->Capper == Mine ? F->Progress : 0);
		A.Dist = FVector::Dist(A.Ground, At);
		A.Name = Pt.Name;
		A.Point = p;
		A.Radius = Pt.Half;
		// quella che stai gia' prendendo viene prima di tutte
		Out.Aims.Add(A);
	}
	Out.Aims.Sort([](const FEyeSiegeView::FAim& X, const FEyeSiegeView::FAim& Y) { return X.Dist < Y.Dist; });
	if (Out.Aims.Num() == 0) { return false; }
	if (const FEyeNetFront* F = EyeConquest::Front(this, Out.Aims[0].Point))
	{
		const int32 N[4] = { F->Count0, F->Count1, F->Count2, F->Count3 };
		for (int32 s = 0; s < 4; ++s) { (s == Mine ? Out.Us : Out.Them) += N[s]; }
		Out.Flag = F->Capper == Mine ? F->Progress : 0;
	}
	return true;
}

bool AEyeWar::AimClear(const FVector& Eye, const FEyeSiegeView::FAim& A) const
{
	if (!A.bGen) { return true; }
	const FVector To = A.Ground + FVector(0.f, 0.f, 230.f) - Eye;
	const float Far = To.Size();
	const FVector Dir = To.GetSafeNormal();
	FVector Hit, N;
	int32 Got = -1;
	if (!RayBarracks(Eye, Dir, Far + 600.f, Hit, Got, -1) || Got != (A.Point | GenBit)) { return false; }
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FIntVector Vx;
	float D = 0.f;
	return !W || !W->Raycast(Eye, Dir, FVector::Dist(Eye, Hit) - 20.f, Vx, Hit, N, D);
}

// ---------------------------------------------------------------------------
// Nel mondo: i fasci di luce (su ogni computer per conto suo)
// ---------------------------------------------------------------------------
void AEyeWar::UpdateSiegeLights(AEyeSurvivor* Me)
{
	constexpr int32 NumBeams = 5;
	constexpr float Tall = 1400.f;   // (regola di Manu) niente raggi fino al cielo: una luce bassa sul bersaglio, da lontano ci pensa il segno sullo schermo
	FEyeSiegeView V;
	const bool bOn = SiegeTargets(Me, V) && V.Other < 0 && (V.bInside || V.Left > 0.f);
	if (!bOn && SiegeBeams.Num() == 0) { return; }
	if (SiegeBeams.Num() == 0)
	{
		auto Make = [this](const TCHAR* Shape)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetAbsolute(true, true, true);
			C->SetStaticMesh(EyeAssets::Shape(Shape));
			C->SetMaterial(0, UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Faro")), this));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->bNeverDistanceCull = true;
			C->SetVisibleInRayTracing(false);
			C->RegisterComponent();
			C->SetVisibility(false);
			return C;
		};
		for (int32 i = 0; i < NumBeams; ++i) { SiegeBeams.Add(Make(TEXT("Cylinder"))); }
	}
	for (int32 i = 0; i < SiegeBeams.Num(); ++i)
	{
		UStaticMeshComponent* B = SiegeBeams[i];
		const bool bShow = bOn && V.Aims.IsValidIndex(i);
		if (B->IsVisible() != bShow) { B->SetVisibility(bShow); }
		if (!bShow) { continue; }
		const FEyeSiegeView::FAim& A = V.Aims[i];
		// da lontano piu' largo (si deve vedere), da vicino sottile e tenue (non deve coprire il bersaglio)
		const float Wide = FMath::Clamp(A.Dist * 0.012f, 120.f, 260.f);
		B->SetWorldLocation(A.Ground + FVector(0.f, 0.f, Tall * 0.5f));
		B->SetWorldScale3D(FVector(Wide / 100.f, Wide / 100.f, Tall / 100.f));
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B->GetMaterial(0)))
		{
			M->SetVectorParameterValue(TEXT("Colore"), AimColor(A.bGen));
			M->SetScalarParameterValue(TEXT("Alto"), Tall);
			M->SetScalarParameterValue(TEXT("Forza"), (i == 0 ? 1.5f : 0.7f) * FMath::GetMappedRangeValueClamped(FVector2f(900.f, 5000.f), FVector2f(0.12f, 1.f), A.Dist));
		}
	}
	// i generatori da spegnere brillano d'azzurro: coi colori della fazione si perdevano fra i muri
	for (TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		if (!It.Value.Look) { continue; }
		const bool bGlow = bOn && It.Value.GenMode == 0 && V.Aims.ContainsByPredicate([&It](const FEyeSiegeView::FAim& A) { return A.bGen && A.Point == It.Key; });
		for (EyeRobot::FPart& P : It.Value.Look->Set[FEyeBarracksLook::Generator].Parts)
		{
			if (!P.C) { continue; }
			UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(P.C->GetOverlayMaterial());
			if (!bGlow || P.bGone)
			{
				if (M) { P.C->SetOverlayMaterial(nullptr); }
				continue;
			}
			if (!M)
			{
				M = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Faro")), this);
				M->SetVectorParameterValue(TEXT("Colore"), AimColor(true));
				M->SetScalarParameterValue(TEXT("Alto"), 4000.f);
				P.C->SetOverlayMaterial(M);
			}
			M->SetScalarParameterValue(TEXT("Forza"), 3.2f + 1.2f * FMath::Sin(Time * 4.f));
		}
	}
}

// ---------------------------------------------------------------------------
// Sullo schermo: i tre passi e il bersaglio
// ---------------------------------------------------------------------------
bool AEyeTerraHUD::DrawSiegeGuide(AEyeSurvivor* P)
{
	const AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	FEyeSiegeView V;
	if (!War || !L || !P || P->IsInMenu() || !War->SiegeTargets(P, V)) { return false; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, Now = GetWorld()->GetTimeSeconds();
	const FCityInfo& CI = L->Cities[V.City];
	const float X = 30.f * U, W = 470.f * U;
	float Y = 24.f * U;   // (Claude di Simo) in cima: durante l'assedio e' l'unica scheda (EyeHudFocus)
	EyeHudFocus::NoteSiege();
	if (V.Other >= 0)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, Y, W, 58.f * U);
		DrawRect(SideColor(V.Other), X, Y, 4.f * U, 58.f * U);
		Text(FString::Printf(TEXT("I %s ASSEDIANO %s"), SideName(V.Other), *CI.Name), X + 16.f * U, Y + 7.f * U, SideColor(V.Other), 0.56f * U);
		Text(TEXT("QUESTO ASSEDIO NON E' VOSTRO: SE CI RESTI, QUANDO CEDONO TOCCA A VOI"), X + 16.f * U, Y + 33.f * U, GBone, 0.4f * U);
		return true;
	}
	static const TCHAR* Steps[] = { TEXT("PRENDI LE CASERME, UNA PER VOLTA"), TEXT("ABBATTI LO SCUDO DEL PALAZZO"), TEXT("ENTRA E PRENDI IL PALAZZO") };
	const FEyeSiegeView::FAim& Near = V.Aims[0];
	const bool bIn = !Near.bGen && L->Points[Near.Point].Contains(P->GetActorLocation());
	const FLinearColor AC = AimColor(Near.bGen);
	const float H = (54.f + 2 * 31.f + 102.f) * U;
	DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.74f), X, Y, W, H);
	DrawRect(SideColor(P->GetFaction()), X, Y, 4.f * U, H);
	Text(FString::Printf(TEXT("PRENDI %s"), *CI.Name), X + 16.f * U, Y + 7.f * U, GGold, 0.72f * U);
	if (V.Left > 0.f)
	{
		const int32 Sec = FMath::CeilToInt(V.Left);
		const FString Tm = FString::Printf(TEXT("%d:%02d"), Sec / 60, Sec % 60);
		Text(Tm, X + W - 16.f * U - TextWidth(Tm, 0.72f * U), Y + 7.f * U, Sec < 60 ? FLinearColor(1.f, 0.35f, 0.2f) : GBone, 0.72f * U);
	}
	else if (!V.bInside) { const FString Go = TEXT("ENTRA IN CITTA'"); Text(Go, X + W - 16.f * U - TextWidth(Go, 0.46f * U), Y + 12.f * U, GBone, 0.46f * U); }
	Y += 44.f * U;
	for (int32 k = 1; k <= 3; ++k)
	{
		const bool bNow = k == V.Phase, bDone = k < V.Phase;
		const FLinearColor C = bNow ? AC : (bDone ? GGreen : GDim);
		const float RowH = (bNow ? 102.f : 31.f) * U;
		if (bNow) { DrawRect(FLinearColor(C.R, C.G, C.B, 0.13f + 0.05f * FMath::Sin(Now * 4.f)), X + 8.f * U, Y - 3.f * U, W - 16.f * U, RowH - 3.f * U); }
		// la casella col numero (piena quando e' fatta)
		const float Q = 20.f * U;
		DrawRect(C, X + 16.f * U, Y, Q, Q);
		if (!bDone && !bNow) { DrawRect(FLinearColor(0.01f, 0.015f, 0.02f, 1.f), X + 18.f * U, Y + 2.f * U, Q - 4.f * U, Q - 4.f * U); }
		Text(bDone ? FString(TEXT("OK")) : FString::FromInt(k), X + 26.f * U, Y + 2.f * U, bDone || bNow ? FLinearColor::Black : GDim, bDone ? 0.4f * U : 0.5f * U, true);
		FString Line = Steps[k - 1];
		if (bNow && k == 1) { Line += FString::Printf(TEXT("  %d SU %d"), V.Done, V.Total); }
		Text(Line, X + 46.f * U, Y - 1.f * U, bNow ? FLinearColor::White : C, (bNow ? 0.62f : 0.55f) * U);
		if (bNow)
		{
			// le due mosse sul bersaglio piu' vicino: quella fatta in verde, quella di adesso accesa
			Text(TEXT("A  SPEGNI IL GENERATORE: SPARA ALLA MACCHINA CHE BRILLA"), X + 46.f * U, Y + 30.f * U, Near.bGen ? GBone : GGreen, 0.5f * U);
			if (!bIn) { Text(TEXT("B  ENTRA NEL RETTANGOLO DI LUCE E RESTACI"), X + 46.f * U, Y + 53.f * U, Near.bGen ? GDim : GBone, 0.5f * U); }
			else
			{
				const bool bUp = V.Them == 0;
				Text(bUp ? FString::Printf(TEXT("B  LA STAI PRENDENDO: %d%%, RESTA DENTRO"), Near.HP) : FString::Printf(TEXT("B  FERMA: %d NEMICI NEL RETTANGOLO"), V.Them), X + 46.f * U, Y + 53.f * U, bUp ? GGreen : FLinearColor(1.f, 0.4f, 0.25f), 0.5f * U);
			}
			const float Full = Near.bGen ? 1.f - Near.HP / 100.f : Near.HP / 100.f;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), X + 46.f * U, Y + 81.f * U, W - 70.f * U, 7.f * U);
			DrawRect(C, X + 46.f * U, Y + 81.f * U, (W - 70.f * U) * FMath::Clamp(Full, 0.f, 1.f), 6.f * U);
		}
		Y += RowH;
	}

	// IL BERSAGLIO: il piu' vicino in grande, gli altri piccoli
	const APlayerCameraManager* CM = PlayerOwner ? PlayerOwner->PlayerCameraManager.Get() : nullptr;
	if (!CM) { return true; }
	for (int32 i = V.Aims.Num() - 1; i >= 0; --i)
	{
		const FEyeSiegeView::FAim& A = V.Aims[i];
		if (i == 0 && bIn) { continue; }     // sei gia' dentro
		const FLinearColor C = AimColor(A.bGen);
		const FString What = A.bGen ? FString::Printf(TEXT("GENERATORE %s"), *A.Name) : A.Name;
		const FVector At = A.Ground + FVector(0.f, 0.f, A.bGen ? 260.f : 300.f);
		const FVector Loc = CM->GetCameraRotation().UnrotateVector(At - CM->GetCameraLocation());
		const FVector Sc = Canvas->Project(At);
		const float Mx = 90.f * U, Top = 215.f * U, Bot = 170.f * U;
		// (sotto il pannello dei passi non si legge: li' si usa la freccia)
		const bool bUnder = Sc.X < X + W + 170.f * U && Sc.Y < Y + 70.f * U;
		const bool bSeen = Loc.X > 50.f && Sc.X > Mx && Sc.X < SW - Mx && Sc.Y > Top && Sc.Y < SH - Bot && !bUnder;
		const bool bMain = i == 0;
		if (bSeen)
		{
			// la cornice: quattro angoli, grande quanto il bersaglio
			const float Real = (A.bGen ? 330.f : 900.f) / Loc.X * SW * 0.5f / FMath::Tan(FMath::DegreesToRadians(CM->GetFOVAngle() * 0.5f));
			const float R = FMath::Clamp(Real, 16.f * U, 190.f * U) * (bMain ? 1.f + 0.06f * FMath::Sin(Now * 6.f) : 0.8f);
			const float T = (bMain ? 3.5f : 2.f) * U, Ln = R * 0.42f;
			const FLinearColor K(C.R, C.G, C.B, bMain ? 1.f : 0.6f);
			for (int32 sx : { -1, 1 }) for (int32 sy : { -1, 1 })
			{
				const float Cx = Sc.X + sx * R, Cy = Sc.Y + sy * R;
				DrawRect(K, sx < 0 ? Cx : Cx - Ln, sy < 0 ? Cy : Cy - T, Ln, T);
				DrawRect(K, sx < 0 ? Cx : Cx - T, sy < 0 ? Cy : Cy - Ln, T, Ln);
			}
			const float Ty = Sc.Y - R - (bMain ? 52.f : 24.f) * U;
			if (bMain)
			{
				// "SPARA QUI" solo se il colpo ci arriva: con un muro in mezzo si diceva di sparare al muro
				const TCHAR* Say = A.bGen ? TEXT("SPARA QUI") : TEXT("ENTRA QUI");
				if (A.Dist > 9000.f) { Say = TEXT("VAI QUI"); }
				else if (!War->AimClear(CM->GetCameraLocation(), A)) { Say = TEXT("E' DIETRO: GIRACI ATTORNO"); }
				Text(Say, Sc.X, Ty, FLinearColor::White, 0.66f * U, true);
			}
			Text(FString::Printf(TEXT("%s  %.0f m"), *What, A.Dist / 100.f), Sc.X, Ty + (bMain ? 29.f : 0.f) * U, K, (bMain ? 0.48f : 0.4f) * U, true);
			if (A.bGen || A.HP > 0)
			{
				const float Bw = FMath::Max(90.f * U, R * 1.4f);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.7f), Sc.X - Bw * 0.5f, Sc.Y + R + 7.f * U, Bw, 7.f * U);
				DrawRect(K, Sc.X - Bw * 0.5f, Sc.Y + R + 7.f * U, Bw * FMath::Clamp(A.HP / 100.f, 0.f, 1.f), 7.f * U);
			}
		}
		else if (bMain)
		{
			// fuori dallo schermo: la freccia sul bordo, dalla parte dove girarsi
			FVector2D D(Loc.Y, -Loc.Z);
			if (Loc.X < 0.f && FMath::Abs(D.X) < FMath::Abs(Loc.X) * 0.3f) { D = FVector2D(D.X >= 0.f ? 1.f : -1.f, 0.f); }
			if (Loc.X < 0.f) { D.Y = 0.f; }
			if (!D.Normalize()) { D = FVector2D(1.f, 0.f); }
			const FVector2D Mid(SW * 0.5f, SH * 0.5f);
			const FVector2D E = Mid + FVector2D(D.X * SW * 0.3f, D.Y * SH * 0.26f);
			for (int32 k = 0; k < 4; ++k)
			{
				const float Sz = (22.f - k * 5.f) * U;
				const FVector2D Pq = E + D * (k * 17.f * U + 6.f * U * FMath::Abs(FMath::Sin(Now * 4.f)));
				DrawRect(C, Pq.X - Sz * 0.5f, Pq.Y - Sz * 0.5f, Sz, Sz);
			}
			Text(FString::Printf(TEXT("%s  %.0f m"), *What, A.Dist / 100.f), E.X, E.Y + 24.f * U, FLinearColor::White, 0.5f * U, true);
		}
	}
	return true;
}
