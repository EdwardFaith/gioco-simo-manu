// EYE IN THE SKY - (Claude di Manu) COME SI PRENDE UNA CITTA', spiegato mentre lo fai.
//
// Prima le fasi dell'assedio c'erano, ma scritte piccole e senza dire dove andare e cosa fare. Ora, in una citta' nemica:
//  - a sinistra i QUATTRO PASSI in fila: quelli fatti, quello di adesso (con scritto come si fa) e quelli che vengono dopo;
//  - sullo schermo il BERSAGLIO giusto, uno per volta: la cornice sul generatore, sulla caserma o sulla piazza, coi metri; se sta
//    fuori dallo schermo, la freccia sul bordo dice da che parte girarsi;
//  - nel mondo un FASCIO DI LUCE sopra ogni bersaglio, che si vede da tutta la citta', e in piazza il cerchio dove stare.
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"

using namespace EyeConquest;

namespace
{
	const FLinearColor GBone(0.9f, 0.87f, 0.78f), GDim(0.58f, 0.55f, 0.48f, 0.9f), GGold(1.f, 0.78f, 0.25f), GGreen(0.35f, 0.95f, 0.5f);

	FLinearColor PhaseColor(int32 Phase)
	{
		return Phase <= 2 ? FLinearColor(0.25f, 0.8f, 1.f) : (Phase == 3 ? FLinearColor(1.f, 0.42f, 0.12f) : FLinearColor(1.f, 0.8f, 0.2f));
	}
}

bool AEyeWar::SiegeTargets(const AEyeSurvivor* Me, FEyeSiegeView& Out) const
{
	Out = FEyeSiegeView();
	const FLayout* L = EyeConquest::Get(this);
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!Me || !L || !NS || !IsRunning(this) || Me->GetFaction() > 2) { return false; }
	const FVector At = Me->GetActorLocation();
	const int32 City = CityAt(this, At, 25000.f), Mine = Me->GetFaction();
	if (City < 0 || CityGovernor(this, City) == Mine) { return false; }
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
		Out.Flag = R.Flag;
	}
	Out.Phase = Siege(this, City, Mine, Out.Done, Out.Total);
	if (Out.Phase <= 0) { return false; }
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		if (!IsSiegeTarget(this, City, Mine, p)) { continue; }
		FEyeSiegeView::FAim A;
		const FPoint& Pt = L->Points[p];
		A.Ground = Out.Phase <= 2 ? GeneratorFeet(p) : (Out.Phase == 3 ? Pt.BarracksFeet() : Pt.Feet());
		A.HP = Out.Phase <= 2 ? GeneratorHP(this, p) : (Out.Phase == 3 ? BarracksHP(this, p) : Out.Flag);
		A.Dist = FVector::Dist(A.Ground, At);
		A.Name = Pt.Name;
		A.Point = p;
		A.Radius = Pt.ZoneRadius();
		Out.Aims.Add(A);
	}
	if (Out.Phase == 4 && Out.Aims.Num() > 0)
	{
		// la stessa conta di chi decide la bandiera (AEyeWar::LiveRound): un giocatore vale tre soldati
		int32 N[4] = { 0, 0, 0, 0 };
		if (const AEyeHorde* H = AEyeHorde::Get(this)) { H->CountAt(Out.Aims[0].Ground, Out.Aims[0].Radius, N); }
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (const AEyeSurvivor* P : All) { if (P && !P->IsDead() && FVector::Dist2D(P->GetActorLocation(), Out.Aims[0].Ground) < Out.Aims[0].Radius) { N[FMath::Clamp((int32)P->GetFaction(), 0, 2)] += 3; } }
		Out.Us = N[FMath::Clamp(Mine, 0, 2)];
		Out.Them = N[FMath::Clamp(CityGovernor(this, City), 0, 3)];
	}
	Out.Aims.Sort([](const FEyeSiegeView::FAim& X, const FEyeSiegeView::FAim& Y) { return X.Dist < Y.Dist; });
	return Out.Aims.Num() > 0;
}

bool AEyeWar::AimClear(const FVector& Eye, const FEyeSiegeView::FAim& A, int32 Phase) const
{
	const FVector To = A.Ground + FVector(0.f, 0.f, Phase == 3 ? 500.f : 230.f) - Eye;
	const float Far = To.Size();
	const FVector Dir = To.GetSafeNormal();
	FVector Hit, N;
	int32 Got = -1;
	if (!RayBarracks(Eye, Dir, Far + 600.f, Hit, Got, -1) || Got != (Phase <= 2 ? (A.Point | GenBit) : A.Point)) { return false; }
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FIntVector Vx;
	float D = 0.f;
	return !W || !W->Raycast(Eye, Dir, FVector::Dist(Eye, Hit) - 20.f, Vx, Hit, N, D);
}

// ---------------------------------------------------------------------------
// Nel mondo: i fasci di luce e il cerchio della bandiera (su ogni computer per conto suo)
// ---------------------------------------------------------------------------
void AEyeWar::UpdateSiegeLights(AEyeSurvivor* Me)
{
	constexpr int32 NumBeams = 5, NumRing = 40;
	constexpr float Tall = 22000.f;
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
		for (int32 i = 0; i < NumRing; ++i) { SiegeRing.Add(Make(TEXT("Cube"))); }
	}
	const FLinearColor C = PhaseColor(V.Phase);
	for (int32 i = 0; i < SiegeBeams.Num(); ++i)
	{
		UStaticMeshComponent* B = SiegeBeams[i];
		const bool bShow = bOn && V.Aims.IsValidIndex(i);
		if (B->IsVisible() != bShow) { B->SetVisibility(bShow); }
		if (!bShow) { continue; }
		const FEyeSiegeView::FAim& A = V.Aims[i];
		// da lontano piu' largo (si deve vedere), da vicino sottile e tenue (non deve coprire il bersaglio)
		const float Wide = FMath::Clamp(A.Dist * 0.012f, 120.f, 700.f);
		B->SetWorldLocation(A.Ground + FVector(0.f, 0.f, Tall * 0.5f));
		B->SetWorldScale3D(FVector(Wide / 100.f, Wide / 100.f, Tall / 100.f));
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B->GetMaterial(0)))
		{
			M->SetVectorParameterValue(TEXT("Colore"), C);
			M->SetScalarParameterValue(TEXT("Alto"), Tall);
			M->SetScalarParameterValue(TEXT("Forza"), (i == 0 ? 1.5f : 0.7f) * FMath::GetMappedRangeValueClamped(FVector2f(900.f, 5000.f), FVector2f(0.12f, 1.f), A.Dist));
		}
	}
	// i generatori da spegnere brillano d'azzurro: coi colori della fazione si perdevano fra i muri
	const bool bGen = bOn && (V.Phase == 1 || V.Phase == 2);
	for (TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		if (!It.Value.Look) { continue; }
		const bool bGlow = bGen && It.Value.GenMode == 0 && V.Aims.ContainsByPredicate([&It](const FEyeSiegeView::FAim& A) { return A.Point == It.Key; });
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
				M->SetVectorParameterValue(TEXT("Colore"), C);
				M->SetScalarParameterValue(TEXT("Alto"), 4000.f);
				P.C->SetOverlayMaterial(M);
			}
			M->SetScalarParameterValue(TEXT("Forza"), 3.2f + 1.2f * FMath::Sin(Time * 4.f));
		}
	}
	const bool bRing = bOn && V.Phase == 4;
	for (int32 i = 0; i < SiegeRing.Num(); ++i)
	{
		UStaticMeshComponent* B = SiegeRing[i];
		if (B->IsVisible() != bRing) { B->SetVisibility(bRing); }
		if (!bRing) { continue; }
		const float A = i * 2.f * PI / SiegeRing.Num() + Time * 0.08f;
		B->SetWorldLocationAndRotation(V.Aims[0].Ground + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * V.Aims[0].Radius + FVector(0.f, 0.f, 45.f), FRotator(0.f, FMath::RadiansToDegrees(A), 0.f));
		B->SetWorldScale3D(FVector(0.35f, 1.1f, 0.9f));
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B->GetMaterial(0)))
		{
			M->SetVectorParameterValue(TEXT("Colore"), C);
			M->SetScalarParameterValue(TEXT("Alto"), 90.f);
			M->SetScalarParameterValue(TEXT("Forza"), 3.f);
		}
	}
}

// ---------------------------------------------------------------------------
// Sullo schermo: i quattro passi e il bersaglio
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
	float Y = 178.f * U;
	if (V.Other >= 0)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, Y, W, 58.f * U);
		DrawRect(SideColor(V.Other), X, Y, 4.f * U, 58.f * U);
		Text(FString::Printf(TEXT("I %s ASSEDIANO %s"), SideName(V.Other), *CI.Name), X + 16.f * U, Y + 7.f * U, SideColor(V.Other), 0.56f * U);
		Text(TEXT("QUESTO ASSEDIO NON E' VOSTRO: SE CI RESTI, QUANDO CEDONO TOCCA A VOI"), X + 16.f * U, Y + 33.f * U, GBone, 0.4f * U);
		return true;
	}
	struct FStep { const TCHAR* Do; const TCHAR* How[2]; };
	static const FStep Steps[] = {
		{ TEXT("SPEGNI I GENERATORI"), { TEXT("SONO LE MACCHINE CHE BRILLANO D'AZZURRO, SOTTO I FASCI DI LUCE."), TEXT("SPARACI CON QUALSIASI ARMA FINCHE' SI SPENGONO.") } },
		{ TEXT("SPEGNI IL GENERATORE DEL PALAZZO"), { TEXT("E' ACCANTO AL PALAZZO, IN CENTRO. SPENTO QUELLO"), TEXT("CADE LO SCUDO DI TUTTA LA CITTA'.") } },
		{ TEXT("DISTRUGGI LE CASERME"), { TEXT("SPARA AI MURI: RAZZI E GRANATE FANNO PRIMA."), TEXT("BLOC MAIUSC: CHIAMA IL BOMBARDAMENTO.") } },
		{ TEXT("ALZA LA BANDIERA"), { TEXT("STAI NEL CERCHIO D'ORO DAVANTI AL PALAZZO"), TEXT("FINCHE' ARRIVA AL 100%. PIU' SIETE, PRIMA SALE.") } } };
	const float H = (54.f + 3 * 31.f + 102.f) * U;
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
	for (int32 k = 1; k <= 4; ++k)
	{
		const bool bNow = k == V.Phase, bDone = k < V.Phase;
		const FLinearColor C = bNow ? PhaseColor(k) : (bDone ? GGreen : GDim);
		const float RowH = (bNow ? 102.f : 31.f) * U;
		if (bNow) { DrawRect(FLinearColor(C.R, C.G, C.B, 0.13f + 0.05f * FMath::Sin(Now * 4.f)), X + 8.f * U, Y - 3.f * U, W - 16.f * U, RowH - 3.f * U); }
		// la casella col numero (piena quando e' fatta)
		const float Q = 20.f * U;
		DrawRect(C, X + 16.f * U, Y, Q, Q);
		if (!bDone && !bNow) { DrawRect(FLinearColor(0.01f, 0.015f, 0.02f, 1.f), X + 18.f * U, Y + 2.f * U, Q - 4.f * U, Q - 4.f * U); }
		Text(bDone ? FString(TEXT("OK")) : FString::FromInt(k), X + 26.f * U, Y + 2.f * U, bDone || bNow ? FLinearColor::Black : GDim, bDone ? 0.4f * U : 0.5f * U, true);
		FString Line = Steps[k - 1].Do;
		if (bNow)
		{
			if (k == 1 || k == 3) { Line += FString::Printf(TEXT("  %d SU %d"), V.Done, V.Total); }
			else { Line += FString::Printf(TEXT("  %d%%"), k == 4 ? V.Flag : V.Done); }
		}
		Text(Line, X + 46.f * U, Y - 1.f * U, bNow ? FLinearColor::White : C, (bNow ? 0.68f : 0.55f) * U);
		if (bNow)
		{
			Text(Steps[k - 1].How[0], X + 46.f * U, Y + 30.f * U, GBone, 0.54f * U);
			if (k == 4 && V.Aims[0].Dist < V.Aims[0].Radius)
			{
				// nel cerchio: la bandiera sale solo se siete piu' di loro, e si vede quanti mancano
				const bool bUp = V.Us > V.Them;
				Text(bUp ? FString::Printf(TEXT("SALE! NEL CERCHIO VOI %d, NEMICI %d"), V.Us, V.Them) : FString::Printf(TEXT("FERMA: NEMICI NEL CERCHIO %d, VOI %d. ELIMINALI"), V.Them, V.Us), X + 46.f * U, Y + 53.f * U, bUp ? GGreen : FLinearColor(1.f, 0.4f, 0.25f), 0.54f * U);
			}
			else { Text(Steps[k - 1].How[1], X + 46.f * U, Y + 53.f * U, GBone, 0.54f * U); }
			const float Full = k == 4 ? V.Flag / 100.f : V.Done / FMath::Max(1.f, (float)V.Total);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.14f), X + 46.f * U, Y + 81.f * U, W - 70.f * U, 7.f * U);
			DrawRect(C, X + 46.f * U, Y + 81.f * U, (W - 70.f * U) * FMath::Clamp(Full, 0.f, 1.f), 6.f * U);
		}
		Y += RowH;
	}

	// IL BERSAGLIO: il piu' vicino in grande, gli altri piccoli
	const APlayerCameraManager* CM = PlayerOwner ? PlayerOwner->PlayerCameraManager.Get() : nullptr;
	if (!CM) { return true; }
	static const TCHAR* What[] = { TEXT(""), TEXT("GENERATORE"), TEXT("GENERATORE DEL PALAZZO"), TEXT("CASERMA"), TEXT("LA PIAZZA DELLA BANDIERA") };
	static const TCHAR* Verb[] = { TEXT(""), TEXT("SPARA QUI"), TEXT("SPARA QUI"), TEXT("DISTRUGGILA"), TEXT("STAI NEL CERCHIO") };
	const FLinearColor C = PhaseColor(V.Phase);
	for (int32 i = V.Aims.Num() - 1; i >= 0; --i)
	{
		const FEyeSiegeView::FAim& A = V.Aims[i];
		if (V.Phase == 4 && A.Dist < A.Radius) { continue; }     // sei gia' nel cerchio
		const FVector At = A.Ground + FVector(0.f, 0.f, V.Phase == 3 ? 700.f : (V.Phase == 4 ? 300.f : 260.f));
		const FVector Loc = CM->GetCameraRotation().UnrotateVector(At - CM->GetCameraLocation());
		const FVector Sc = Canvas->Project(At);
		const float Mx = 90.f * U, Top = 215.f * U, Bot = 170.f * U;
		const bool bSeen = Loc.X > 50.f && Sc.X > Mx && Sc.X < SW - Mx && Sc.Y > Top && Sc.Y < SH - Bot;
		const bool bMain = i == 0;
		if (bSeen)
		{
			// la cornice: quattro angoli, grande quanto il bersaglio
			const float Real = (V.Phase == 3 ? 900.f : (V.Phase == 4 ? 900.f : 330.f)) / Loc.X * SW * 0.5f / FMath::Tan(FMath::DegreesToRadians(CM->GetFOVAngle() * 0.5f));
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
				const TCHAR* Say = Verb[V.Phase];
				if (V.Phase < 4 && A.Dist > 9000.f) { Say = TEXT("VAI QUI"); }
				else if (V.Phase < 4 && !War->AimClear(CM->GetCameraLocation(), A, V.Phase)) { Say = TEXT("E' DIETRO: GIRACI ATTORNO"); }
				Text(Say, Sc.X, Ty, FLinearColor::White, 0.66f * U, true);
			}
			Text(FString::Printf(TEXT("%s  %.0f m"), What[V.Phase], A.Dist / 100.f), Sc.X, Ty + (bMain ? 29.f : 0.f) * U, K, (bMain ? 0.48f : 0.4f) * U, true);
			if (V.Phase < 4)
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
			Text(FString::Printf(TEXT("%s  %.0f m"), What[V.Phase], A.Dist / 100.f), E.X, E.Y + 24.f * U, FLinearColor::White, 0.5f * U, true);
		}
	}
	return true;
}
