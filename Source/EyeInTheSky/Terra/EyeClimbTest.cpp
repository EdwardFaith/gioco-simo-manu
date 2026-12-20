// EYE IN THE SKY - (Claude di Manu) PROVA DELLA SALITA FINO ALLO SPAZIO.
// -EyeSalitaTest: la navetta parte da terra e sale dritta fino a 9 km (atmosfera, orbita, fascia dei meteoriti),
// poi resta lassu' 25 s. Ogni 2 s il registro scrive quota, scafo, scudo, se cade, se e' esplosa: cosi' si vede
// chi distrugge la nave quando si esce dall'atmosfera.
// -EyeSalitaTest -EyeSalitaCasa: lo stesso con la nave-casa (si alza, poi sale da sola fino a 9 km).
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Space/EyeTerraSpace.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

void EyeClimbTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static float LogT = 0.f;
	static float TopT = 0.f;
	static bool bShot1 = false;
	static TWeakObjectPtr<AEyeWingShip> Ship;
	static const bool bHome = FParse::Param(FCommandLine::Get(), TEXT("EyeSalitaCasa"));
	T += Dt;
	if (!Me || Step >= 99) { return; }
	AEyeTerraBase* Base = AEyeTerraBase::Get(Ctx);
	auto Finish = [&](const TCHAR* Why)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeSalita: fine (%s)"), Why);
		Step = 99;
		FGenericPlatformMisc::RequestExit(false);
	};
	if (Step == 0 && T > 15.f)
	{
		if (bHome)
		{
			FVector Cab; FRotator Look;
			if (Base && Base->GetShipCabin(Cab, Look)) { Me->Teleport(Cab); Base->DebugLaunch(Me); UE_LOG(LogTemp, Display, TEXT("EyeSalita: nave-casa decolla")); Step = 1; }
			else if (T > 40.f) { Finish(TEXT("nessuna nave-casa")); }
		}
		else
		{
			AEyeWingShip* W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
			if (W) { W->SitDownPublic(Me); Ship = W; UE_LOG(LogTemp, Display, TEXT("EyeSalita: navetta pronta")); Step = 1; }
			else if (T > 40.f) { Finish(TEXT("nessuna navetta")); }
		}
		return;
	}
	if (Step != 1) { return; }
	FVector Pos = Me->GetActorLocation();
	float Hull = -1.f, Shield = -1.f;
	bool bFall = false, bOk = true;
	if (bHome)
	{
		if (!Base || !Base->IsFlying()) { bOk = false; }
		else
		{
			Pos = Base->GetShipCenter();
			Hull = Base->GetShipHull();
			bFall = Base->IsWrecking();
			// sale da sola: 150 m/s verso l'alto (dopo i primi 4 s di decollo)
			if (T > 19.f && AEyeTerraSpace::AltitudeOf(Ctx, Pos) < 900000.f) { Base->DebugClimb(15000.f * Dt); }
		}
	}
	else
	{
		AEyeWingShip* W = Ship.Get();
		if (!W) { bOk = false; }
		else
		{
			Pos = W->GetPos();
			Hull = W->GetHull();
			Shield = W->GetShield();
			bFall = W->IsFallingPublic();
			const bool bUp = AEyeTerraSpace::AltitudeOf(Ctx, Pos) < 900000.f;
			if (!bFall) { W->DebugFly(bUp ? FVector(6000.f, 0.f, 12000.f) : FVector(6000.f, 0.f, 0.f)); }
		}
	}
	const float Alt = AEyeTerraSpace::AltitudeOf(Ctx, Pos);
	LogT -= Dt;
	if (LogT <= 0.f || !bOk)
	{
		LogT = 2.f;
		UE_LOG(LogTemp, Display, TEXT("EyeSalita: t %.0f quota %.0f m, orbita %d, scafo %.0f, scudo %.0f, cade %d, nave %d, morto %d, vita %.0f"),
			T, Alt / 100.f, AEyeTerraSpace::InOrbit(Ctx) ? 1 : 0, Hull, Shield, bFall ? 1 : 0, bOk ? 1 : 0, Me->IsDead() ? 1 : 0, Me->GetHealth());
	}
	if (!bShot1 && Alt > 250000.f) { bShot1 = true; FScreenshotRequest::RequestScreenshot(TEXT("Salita_1orbita"), true, false); }
	if (!bOk) { FScreenshotRequest::RequestScreenshot(TEXT("Salita_2persa"), true, false); Finish(TEXT("NAVE PERSA")); return; }
	if (Alt >= 890000.f)
	{
		TopT += Dt;
		if (TopT > 25.f) { FScreenshotRequest::RequestScreenshot(TEXT("Salita_3lassu"), true, false); Finish(TEXT("arrivata a 9 km intera")); }
	}
	if (T > 200.f) { Finish(TEXT("tempo scaduto")); }
}

// -EyePonteTest: la navetta va sopra l'incrociatore piu' vicino, si posa sulla pista del dorso (foto), si scende
// nell'hangar (foto), si esce dal portellone di poppa sul dorso (foto, e se si sta in piedi), lo si guarda da fuori
// (foto), una granata sull'incrociatore nemico (vita prima/dopo), poi 70 s di battaglia fra incrociatori (vita di tutti).
#include "Terra/EyeSkyWar.h"
#include "Space/EyeSpacePirates.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"

void EyeDeckTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, StepT = 0.f;
	static int32 Step = 0, Cap = -1;
	static TWeakObjectPtr<AEyeWingShip> Ship;
	static TWeakObjectPtr<ACameraActor> Cam;
	static float LogT = 0.f;
	T += Dt; StepT += Dt;
	if (!Me || Step >= 99) { return; }
	AEyeSkyWar* SW = AEyeSkyWar::Get(Ctx);
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(Ctx);
	UWorld* World = Ctx->GetWorld();
	auto Next = [&](int32 S) { Step = S; StepT = 0.f; };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); UE_LOG(LogTemp, Display, TEXT("EyePonte: foto %s"), N); };
	auto Finish = [&](const TCHAR* Why) { UE_LOG(LogTemp, Display, TEXT("EyePonte: fine (%s)"), Why); Step = 99; FGenericPlatformMisc::RequestExit(false); };
	auto Deck = [&]() -> AEyeSpacePirateShip* { for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It) { if (It->IsCapital() && It->GetCapitalIndex() == Cap && !It->IsSinking()) { return *It; } } return nullptr; };
	auto View = [&](const FVector& From, const FVector& At)
	{
		APlayerController* PC = World->GetFirstPlayerController();
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		if (Cam.IsValid() && PC) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); PC->SetViewTarget(Cam.Get()); }
	};
	if (!SW || !Sp) { if (T > 60.f) { Finish(TEXT("manca la guerra del cielo")); } return; }
	switch (Step)
	{
	case 0:
		if (T > 15.f)
		{
			AEyeWingShip* W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
			if (W) { W->SitDownPublic(Me); Ship = W; }
			Cap = SW->FindCapitalNear(Me->GetActorLocation(), 1e9f);
			UE_LOG(LogTemp, Display, TEXT("EyePonte: navetta %d, incrociatore %d (%s)"), W ? 1 : 0, Cap, Cap >= 0 ? AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap)) : TEXT("-"));
			if (!W || Cap < 0) { Finish(TEXT("niente navetta o incrociatore")); break; }
			Next(1);
		}
		break;
	case 1:
		// la navetta ferma 250 m sopra l'incrociatore: lui si ferma e si raddrizza, poi nasce la sovrastruttura
		if (AEyeWingShip* W = Ship.Get()) { W->ParkAt(SW->GetCapitalCenter(Cap) + FVector(0.f, 0.f, 11000.f), 0.f); }
		if (Deck())
		{
			UE_LOG(LogTemp, Display, TEXT("EyePonte: sovrastruttura pronta dopo %.0f s"), StepT);
			if (AEyeWingShip* W = Ship.Get()) { W->DebugStandUp(Me); }
			Next(2);
		}
		else if (StepT > 40.f) { Finish(TEXT("SOVRASTRUTTURA MAI NATA")); }
		break;
	case 2:
		if (StepT > 3.f)
		{
			AEyeSpacePirateShip* D = Deck();
			UE_LOG(LogTemp, Display, TEXT("EyePonte: sulla pista: piedi a %.0f cm dal tetto, a bordo %d, vita %.0f"), D ? Me->GetActorLocation().Z - D->GetRoofPoint(14.5f, 24.f).Z : -1.f, D && D->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, Me->GetHealth());
			Me->SetView(0.f, -15.f);
			Shot(TEXT("Ponte_1pista"));
			Next(3);
		}
		break;
	case 3:
		if (StepT > 2.f)
		{
			if (AEyeSpacePirateShip* D = Deck()) { Me->Teleport(D->GetHangarPoint() + FVector(0, 0, 5.f)); Me->SetView(0.f, 0.f); }
			Next(4);
		}
		break;
	case 4:
		if (StepT > 3.f)
		{
			AEyeSpacePirateShip* D = Deck();
			UE_LOG(LogTemp, Display, TEXT("EyePonte: nell'hangar: piedi a %.0f cm dal pavimento, ciurma %d, amica %d"), D ? Me->GetActorLocation().Z - D->GetHangarPoint().Z : -1.f, D ? D->CrewAlive() : -1, D && D->IsFriendly() ? 1 : 0);
			Shot(TEXT("Ponte_2hangar"));
			if (D) { Me->Teleport(D->GetHangarPoint() - FVector(1500.f, 0.f, 0.f) + FVector(0, 0, 60.f)); Me->SetView(0.f, -5.f); }
			Next(5);
		}
		break;
	case 5:
		if (StepT > 3.f)
		{
			AEyeSpacePirateShip* D = Deck();
			UE_LOG(LogTemp, Display, TEXT("EyePonte: fuori dal portellone: piedi a %.0f cm dal pavimento dell'hangar (0 = in piedi sul dorso), vita %.0f"), D ? Me->GetActorLocation().Z - D->GetHangarPoint().Z : -1.f, Me->GetHealth());
			Shot(TEXT("Ponte_3poppa"));
			Next(6);
		}
		break;
	case 6:
		if (StepT > 1.f)
		{
			const FVector C = SW->GetCapitalCenter(Cap);
			const float L = SW->GetCapitalLength(Cap);
			const FVector From = C + FVector(-L * 0.3f, -L * 0.45f, L * 0.2f);
			const FRotator R = (C - From).Rotation();
			Me->Teleport(From);
			Me->SetView(R.Yaw, R.Pitch);
			Next(7);
		}
		break;
	case 7:
		if (StepT > 2.f)
		{
			Shot(TEXT("Ponte_4fuori"));
			if (APlayerController* PC = World->GetFirstPlayerController()) { PC->SetViewTarget(Me); }
			// una granata (esplosione da 300) sullo scafo di un incrociatore NEMICO
			int32 Foe = -1;
			for (int32 i = 0; i < SW->NumCapitals(); ++i) { if (i != Cap && !SW->IsCapitalSinking(i)) { Foe = i; break; } }
			if (Foe >= 0)
			{
				const float H0 = SW->GetCapitalHealth01(Foe);
				FVector Hit;
				const FVector C = SW->GetCapitalCenter(Foe);
				if (SW->RayHit(C + FVector(0.f, 0.f, 60000.f), FVector(0.f, 0.f, -1.f), 120000.f, Hit)) { SW->OnExplosion(Hit, 300.f); }
				UE_LOG(LogTemp, Display, TEXT("EyePonte: granata su %s: vita %.3f -> %.3f"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Foe)), H0, SW->GetCapitalHealth01(Foe));
			}
			Next(8);
		}
		break;
	case 8:
		LogT -= Dt;
		if (LogT <= 0.f)
		{
			LogT = 10.f;
			FString S;
			for (int32 i = 0; i < SW->NumCapitals(); ++i) { S += FString::Printf(TEXT(" %s %.2f%s;"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(i)), SW->GetCapitalHealth01(i), SW->IsCapitalSinking(i) ? TEXT(" PRECIPITA") : TEXT("")); }
			UE_LOG(LogTemp, Display, TEXT("EyePonte: t %.0f vita:%s"), StepT, *S);
		}
		if (StepT > 70.f)
		{
			if (Sp) { Sp->ReturnHome(Me); }
			UE_LOG(LogTemp, Display, TEXT("EyePonte: tornato in navetta %d"), AEyeWingShip::PilotedBy(Me) ? 1 : 0);
			Finish(TEXT("fatto"));
		}
		break;
	}
}
