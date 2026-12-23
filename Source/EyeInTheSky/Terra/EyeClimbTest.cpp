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
