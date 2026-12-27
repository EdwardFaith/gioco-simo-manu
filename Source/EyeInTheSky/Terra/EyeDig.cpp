// EYE IN THE SKY - (Claude di Simo) IL PICCONE DEI SEGUACI, chiesto da Simo: "deve rompere piu' blocchi, piu' velocemente e con
// animazioni migliori". Ogni colpo apre una buca vera (una galleria in cui si cammina), il terzo di fila e' la mazzata che sfonda.
// Vale solo per il piccone (l'arma di base del posto 4) e solo per i Seguaci: le altre lame tagliano come prima.
//   -EyeScavoTest: dieci secondi di scavo dritto davanti e poi in giu', quanti blocchi al secondo, foto Scavo_1..4
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSfx.h"
#include "Net/EyeNet.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

bool AEyeSurvivor::Digs() const
{
	return GetFaction() == EyeFaction::Eye && Guns[3].bMelee && Guns[3].Arsenal < 0;
}

int32 AEyeSurvivor::DigBlow(const FVector& At, const FVector& Normal, const FVector& Fwd)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return 0; }
	const bool bHeavy = SwingStyle == 2;
	const float R = bHeavy ? 285.f : 205.f;
	// la buca si apre in avanti, nel verso del colpo: cosi' scavando dritto viene una galleria alta quanto te
	const FVector C = At + Fwd * R * 0.5f - Normal * 20.f;
	const FLinearColor Col = EyeTerra::BlockColor(W->GetVoxel(AEyeVoxelWorld::ToVoxel(At - Normal * 30.f)));
	int32 N = W->Carve(C, R, false, bHeavy ? 34 : 16);
	// scavando dritto si apre anche davanti ai piedi (senza bucare il pavimento): se no resta uno scalino e ci si blocca
	if (FMath::Abs(Fwd.Z) < 0.4f)
	{
		const FVector Flat = Fwd.GetSafeNormal2D();
		const float Feet = float(GetActorLocation().Z);
		for (const float Ahead : { 0.f, 110.f }) { N += W->Carve(FVector(At.X, At.Y, Feet + 90.f) + Flat * (Ahead + 40.f), 108.f, false, 0); }
	}
	SwingHold = bHeavy ? 0.06f : 0.03f;
	Trauma = FMath::Min(1.f, Trauma + (bHeavy ? 0.42f : 0.2f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector Back = (Normal - Fwd * 0.6f).GetSafeNormal();
		// le schegge ti vengono addosso, la polvere esce dalla buca, il ferro fa scintille
		FX->Debris(At, Col, bHeavy ? 26 : 14, Back * 330.f + FVector(0.f, 0.f, 160.f), 420.f, bHeavy ? 15.f : 11.f);
		FX->Smoke(At + Back * 40.f, bHeavy ? 5 : 2, bHeavy ? 120.f : 75.f, Col * 0.8f + FLinearColor(0.06f, 0.055f, 0.05f), bHeavy ? 1.7f : 1.1f, 45.f);
		FX->Sparks(At, Back, bHeavy ? 34 : 18, FLinearColor(1.f, 0.62f, 0.25f), bHeavy ? 1200.f : 800.f);
		FX->Flash(At + Back * 30.f, FLinearColor(1.f, 0.66f, 0.34f), bHeavy ? 14.f : 6.f, bHeavy ? 700.f : 420.f, 0.07f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("block_break"), At, bHeavy ? 1.f : 0.8f, FMath::FRandRange(0.75f, 0.95f) * (bHeavy ? 0.75f : 1.f), 5000.f);
		S->Play(TEXT("impact_stone"), At, 0.8f, FMath::FRandRange(0.7f, 0.9f), 4000.f);
		if (bHeavy) { S->Play(TEXT("naval_gun"), At, 0.25f, 1.7f, 4000.f); }
	}
	return N;
}

void AEyeSurvivor::DigTest(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeScavoTest"));
	static float T = 0.f, Next = 12.f;
	static int32 Step = 0;
	static FVector From;
	if (!bOn || bRemote || !bWorldReady) { return; }
	T += Dt;
	bScripted = bGodMode = true;
	In = FEyeSurvivorInput();
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Scavo_%s"), N), true, false); };
	if (Step == 0 && T > 9.f) { SetPowerHand(false); SwitchTo(3); SetView(GetActorRotation().Yaw, -52.f); From = GetActorLocation(); DigCount = 0; Step = 1; Next = T + 1.f; UE_LOG(LogTemp, Display, TEXT("EyeScavo: %s"), Digs() ? TEXT("il piccone scava") : TEXT("NO, non scava")); }
	else if (Step == 1 && T > Next) { DigSecs = 0.f; Step = 2; Next = T + 5.f; }
	else if (Step == 2)
	{
		In.bFire = true; In.bFirePressed = SwingTime <= 0.f;
		DigSecs += Dt;
		if (T > Next - 4.2f && T - Dt <= Next - 4.2f) { Shot(TEXT("1_buca")); }
		if (T > Next) { UE_LOG(LogTemp, Display, TEXT("EyeScavo: in giu' %d blocchi in %.1f s = %.0f al secondo"), DigCount, DigSecs, DigCount / FMath::Max(0.1f, DigSecs)); Shot(TEXT("2_giu")); DigCount = 0; DigSecs = 0.f; SetView(GetActorRotation().Yaw, 0.f); Step = 3; Next = T + 6.f; }
	}
	else if (Step == 3)
	{
		// la galleria: si cammina scavando
		In.bFire = true; In.bFirePressed = SwingTime <= 0.f;
		In.Move.X = 1.f;
		DigSecs += Dt;
		if (T > Next - 3.f && T - Dt <= Next - 3.f) { Shot(TEXT("3_galleria")); From = GetActorLocation(); }
		if (T > Next) { UE_LOG(LogTemp, Display, TEXT("EyeScavo: galleria %d blocchi in %.1f s = %.0f al secondo, %.1f m negli ultimi 3 s"), DigCount, DigSecs, DigCount / FMath::Max(0.1f, DigSecs), FVector::Dist(From, GetActorLocation()) / 100.f); SetView(GetActorRotation().Yaw + 180.f, 0.f); Step = 4; Next = T + 0.6f; }
	}
	else if (Step == 4 && T > Next) { Shot(TEXT("4_indietro")); Step = 5; Next = T + 1.f; }
	else if (Step == 5 && T > Next) { UE_LOG(LogTemp, Display, TEXT("EyeScavo: FINE")); FGenericPlatformMisc::RequestExit(false); Step = 6; }
}
