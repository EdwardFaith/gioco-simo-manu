// EYE IN THE SKY - (Claude di Manu) LA PROVA DELL'ASSALTO: -EyeAssaltoTest.
// Un giocatore vero entra a piedi nella citta' nemica piu' vicina, spara davvero al generatore che la guida gli indica, e poi una
// caserma dopo l'altra fino al palazzo, entrando a piedi nel rettangolo. Foto Assalto_* e nel registro cosa dice la guida a ogni passo.
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "EngineUtils.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::AssaultTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f;
	static int32 Step = 0, City = -1, Shots = 0, Last = -1, Hp0 = 0, Aim0 = -1;
	T += Dt; ST += Dt;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!L || !NS || !PC || Step >= 99) { return; }
	auto Next = [&](int32 S) { Step = S; ST = 0.f; };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Assalto_%02d_%s"), Shots++, N), true, false); };
	auto Fire = [&](bool bDown) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::LeftMouseButton, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	Me->Heal(100.f);
	FEyeSiegeView V;
	const bool bGuide = SiegeTargets(Me, V);
	if (bGuide && V.Phase != Last)
	{
		Last = V.Phase;
		UE_LOG(LogTemp, Display, TEXT("EyeAssalto: la guida dice fase %d (%d su %d), %d bersagli, il piu' vicino a %.0f m (%s), assedio %s"), V.Phase, V.Done, V.Total, V.Aims.Num(), V.Aims[0].Dist / 100.f, *V.Aims[0].Name, V.Left > 0.f ? TEXT("in corso") : TEXT("non cominciato"));
	}
	auto Stand = [&](float Away)
	{
		// davanti al bersaglio, dalla parte del centro citta', guardandolo
		const FVector G = V.Aims[0].Ground;
		FVector D = (L->Cities[City].Center() - G).GetSafeNormal2D();
		// come chi gioca: gira attorno finche' il bersaglio si vede
		for (int32 k = 0; k < 24 && V.Aims[0].bGen; ++k)
		{
			const FVector Dk = D.RotateAngleAxis(15.f * (k % 2 ? -(k + 1) / 2 : k / 2), FVector::UpVector);
			if (AimClear(G + Dk * Away + FVector(0.f, 0.f, 320.f), V.Aims[0])) { D = Dk; UE_LOG(LogTemp, Display, TEXT("EyeAssalto: si vede girando di %d passi"), k); break; }
		}
		FVector To = G + (D.IsNearlyZero() ? FVector(1.f, 0.f, 0.f) : D) * Away + FVector(0.f, 0.f, 150.f);
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { To.Z = FMath::Max<double>(To.Z, W->GroundNear(To, 900.f) + 20.f); }   // non sotto terra
		Me->Teleport(To);
	};
	auto Face = [&](float Up) { const FVector E = Me->GetEye(); const FRotator R = (V.Aims[0].Ground + FVector(0.f, 0.f, Up) - E).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	const int32 F = Me->GetFaction();
	switch (Step)
	{
	case 0:
		if (T < 22.f || NS->Conquest.Owners.Num() == 0) { return; }
		{
			float Best = 1e18f;
			const FVector At = Me->GetActorLocation();
			for (int32 c = 0; c < L->Cities.Num(); ++c)
			{
				if (IsFriendly(this, c, F) || EyeTerra::PlanetAtWorld(L->Cities[c].Center().X) != EyeTerra::PlanetAtWorld(At.X)) { continue; }
				const float D = FVector::DistSquared2D(At, L->Cities[c].Center());
				if (D < Best) { Best = D; City = c; }
			}
			if (City < 0) { for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (!IsFriendly(this, c, F)) { City = c; } } }
			if (City < 0) { UE_LOG(LogTemp, Display, TEXT("EyeAssalto: BLOCCATO, nessuna citta' nemica")); Step = 99; FGenericPlatformMisc::RequestExit(false); return; }
			const FCityInfo& CI = L->Cities[City];
			UE_LOG(LogTemp, Display, TEXT("EyeAssalto: si va a %s, dei %s"), *CI.Name, SideName(CityGovernor(this, City)));
			Me->Teleport(L->Points[CI.FirstPoint].Feet() + FVector(3500.f, 0.f, 300.f));
			Next(1);
		}
		break;
	case 1:
		if (bGuide && ST > 2.f) { Face(300.f); }
		if (ST > 14.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeAssalto: %s l'assedio comincia da solo entrando (guida %d, tempo %.0f)"), bGuide && V.Left > 0.f ? TEXT("OK") : TEXT("BLOCCATO"), bGuide ? 1 : 0, V.Left);
			if (!bGuide) { Step = 99; FGenericPlatformMisc::RequestExit(false); return; }
			Shot(TEXT("entrato"));
			Next(2);
		}
		break;
	case 2:
		if (!bGuide) { return; }
		if (ST > 1.f && ST - Dt <= 1.f) { Me->SetView((V.Aims[0].Ground - Me->GetActorLocation()).Rotation().Yaw + 150.f, 0.f); }
		if (ST > 2.f && ST - Dt <= 2.f) { Shot(TEXT("freccia")); }
		if (ST > 2.6f) { Stand(2600.f); Next(3); }
		break;
	case 3:
		if (!bGuide) { return; }
		Face(230.f);
		if (ST > 4.f && ST - Dt <= 4.f) { Shot(TEXT("fase1_generatore")); Hp0 = V.Aims[0].HP; }
		if (ST > 2.f && ST - Dt <= 2.f) { Shot(TEXT("fase1_arrivo")); }
		if (ST > 4.8f && ST < 11.f) { static float Tap = 0.f; Tap -= Dt; if (Tap <= 0.f) { Fire(true); Tap = 0.24f; } else if (Tap < 0.12f) { Fire(false); } }
		if (ST > 9.f && ST - Dt <= 9.f) { Shot(TEXT("fase1_sparo")); }
		if (ST > 11.5f)
		{
			Fire(false);
			UE_LOG(LogTemp, Display, TEXT("EyeAssalto: %s sparando al generatore scende: %d%% -> %d%% (%s)"), V.Aims[0].HP < Hp0 || !V.Aims[0].bGen ? TEXT("OK") : TEXT("BLOCCATO"), Hp0, V.Aims[0].HP, V.Aims[0].bGen ? TEXT("ancora acceso") : TEXT("spento"));
			Aim0 = V.Aims[0].Point;
			DamageGenerator(NS->Conquest, Aim0, 1e6f, F);
			Next(4);
		}
		break;
	case 4:
	case 6:
	{
		// scudo giu': dalla porta si entra A PIEDI e si resta nel rettangolo (4 una caserma, 6 il palazzo)
		const FPoint& Pt = L->Points[Aim0];
		const FVector Out = (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D();
		if (ST > 1.f && ST - Dt <= 1.f) { Me->Teleport(Pt.BarracksDoor() + Out * 900.f + FVector(0.f, 0.f, 150.f)); }
		if (ST > 1.2f && ST < 9.f) { const FRotator R = (Pt.BarracksFeet() + FVector(0.f, 0.f, 200.f) - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); }
		if (ST > 3.5f && ST - Dt <= 3.5f) { Shot(Step == 4 ? TEXT("scudo_giu") : TEXT("palazzo_scudo_giu")); PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f)); }
		if (ST > 8.f && ST - Dt <= 8.f)
		{
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 0.f));
			UE_LOG(LogTemp, Display, TEXT("EyeAssalto: %s entrato a piedi dalla porta (%s)"), Pt.Contains(Me->GetActorLocation()) ? TEXT("OK") : TEXT("BLOCCATO"), *Pt.Name);
			if (!Pt.Contains(Me->GetActorLocation())) { Me->Teleport(Pt.BarracksFeet() + FVector(0.f, 0.f, 150.f)); }
		}
		if (ST > 14.f && ST - Dt <= 14.f) { Shot(Step == 4 ? TEXT("nel_rettangolo") : TEXT("nel_palazzo")); }
		if (FMath::FloorToInt(ST / 6.f) != FMath::FloorToInt((ST - Dt) / 6.f))
		{
			const FEyeNetFront* Fr = EyeConquest::Front(this, Aim0);
			if (Fr) { UE_LOG(LogTemp, Display, TEXT("EyeAssalto: da %.0f s, dentro %d %d %d %d, presa al %d%% da %d"), ST, Fr->Count0, Fr->Count1, Fr->Count2, Fr->Count3, Fr->Progress, Fr->Capper); }
			// i nemici dentro cadono, come sotto i colpi di chi gioca e delle sue squadre
			// (non un'esplosione: farebbe crollare il palazzo addosso a chi e' dentro)
			if (AEyeHorde* H = AEyeHorde::Get(this); H && ST > 15.f) { H->ClearFoes(Pt.BarracksFeet(), Pt.Half + 300.f, F); }
		}
		if (PointOwner(this, Aim0) == F || ST > 120.f)
		{
			const bool bOk = PointOwner(this, Aim0) == F;
			UE_LOG(LogTemp, Display, TEXT("EyeAssalto: %s %s presa in %.0f s"), bOk ? TEXT("OK") : TEXT("BLOCCATO"), *Pt.Name, ST);
			Shot(Step == 4 ? TEXT("presa_una") : TEXT("presa"));
			Next(Step == 4 ? 5 : 8);
		}
		break;
	}
	case 5:
		// le altre fino a meta' (qui si danno per prese), poi il generatore del palazzo
		if (ST > 2.f && ST - Dt <= 2.f)
		{
			int32 Done = 0, Total = 0;
			Siege(this, City, F, Done, Total);
			const FCityInfo& CI = L->Cities[City];
			for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints && Done < Total; ++p) { if (PointOwner(this, p) != F) { CapturePoint(NS->Conquest, p, F); ++Done; } }
		}
		if (ST < 4.f) { return; }
		if (!bGuide || V.Phase < 2) { if (ST > 14.f) { UE_LOG(LogTemp, Display, TEXT("EyeAssalto: BLOCCATO alla fase %d"), V.Phase); Step = 99; FGenericPlatformMisc::RequestExit(false); } return; }
		// il gigante di guardia ci ha seguito fin qui: nella prova si toglie, se no si finisce dentro le sue gambe
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { It->Destroy(); }
		if (ST > 4.5f && ST - Dt <= 4.5f) { Stand(2600.f); }
		if (ST > 4.7f) { Face(230.f); }
		if (ST > 8.f)
		{
			Shot(TEXT("fase2_palazzo"));
			Aim0 = L->Cities[City].FirstPoint;
			DamageGenerator(NS->Conquest, Aim0, 1e6f, F);
			Next(6);
		}
		break;
	case 8:
		if (ST > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeAssalto: FINE")); Step = 99; FGenericPlatformMisc::RequestExit(false); }
		break;
	}
}
