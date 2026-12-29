// EYE IN THE SKY - (Claude di Simo) IL VISORE DELLA FAZIONE: simboli al posto delle scritte (scelto da Simo dagli esempi).
//
// SEGUACI: vita ed energia a tacche nelle tasche in basso, un proiettile per ogni colpo. FEDELI: vita ed energia sono due archi
// attorno al mirino, che si fanno leggeri quando sei a posto. FNORD: anelli negli angoli. Al centro, per tutti: l'abilita' della
// fazione (P) e i 4 poteri. Tenendo ALT GR tornano i nomi, i tasti, i denti e lo zaino.
// Prova: -EyeVisoreTest (foto Visore_1..4 della fazione di -EyeFaction=).
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyePad.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeWingShip.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	/** PROVA -EyeVisoreTest: a posto, coi nomi spenti; ferito e senza energia; scarico; il menu; in macchina. */
	void VisorTest(AEyeSurvivor* P)
	{
		static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeVisoreTest"));
		if (!bOn || !P->IsReady() || P->IsDead()) { return; }
		static float T = 0.f;
		static int32 Step = 0;
		T += P->GetWorld()->GetDeltaSeconds();
		auto At = [&](float Sec) { if (T > Sec) { ++Step; return true; } return false; };
		auto Shot = [P](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Visore_%d_%s"), P->GetFaction(), N), true, false); };
		switch (Step)
		{
		case 0: if (At(8.f)) { P->bGodMode = true; Shot(TEXT("1_posto")); } break;
		case 1: if (At(9.f)) { P->Heal(-72.f); P->AddPowerEnergy(-85.f); } break;
		case 2: if (At(9.4f)) { Shot(TEXT("2_ferito")); } break;
		case 3: if (At(10.4f)) { P->Heal(100.f); P->AddPowerEnergy(100.f); P->OpenMenu(EEyeMenu::Spider); P->MenuTab = EyeTab::Arsenal; } break;
		case 4: if (At(11.4f)) { Shot(TEXT("3_menu")); } break;
		case 5: if (At(12.4f)) { P->CloseMenu(); if (AEyeVehicle* V = AEyeVehicle::Spawn(P->GetWorld(), EEyeVehicleKind::Jeep, P->GetActorLocation() + FRotator(0.f, P->GetView().Yaw, 0.f).RotateVector(FVector(500.f, 0.f, 20.f)), P->GetView().Yaw)) { V->Enter(P); } } break;
		case 6: if (At(15.4f)) { Shot(TEXT("4_mezzo")); } break;
		case 7: if (At(17.f)) { FGenericPlatformMisc::RequestExit(false); } break;
		default: break;
		}
	}
}

void AEyeTerraHUD::DrawVisor(AEyeSurvivor* P)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(EyeDrawVisor);
	VisorTest(P);
	if (P->IsInMenu()) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, Now = GetWorld()->GetTimeSeconds();
	const int32 F = P->GetFaction();
	const bool bNames = PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
	const float HP = FMath::Clamp(P->GetHealth() / 100.f, 0.f, 1.f), 
		// guerra eterna: niente poteri, la seconda barra e' il carburante (jetpack, ali, sciame)
		En = FMath::Clamp(!EyeFrontline::On(P) ? P->GetPowerEnergy() / 100.f : P->GetFaction() == 0 ? P->GetJetFuel() : P->GetFaction() == 1 ? P->GetFloatFuel() : P->GetSwarmFuel(), 0.f, 1.f);
	const FEyeGun& G = P->GetGun();
	const AEyeTerraBase* Home = AEyeTerraBase::Get(this);
	const bool bPilot = (Home && Home->IsFlying() && Home->GetPilot() == P) || AEyeWingShip::PilotedBy(P);
	const bool bFoot = !P->GetDriving() && !P->IsTankGunner() && !AEyeGiant::PilotedBy(this, P) && !bPilot;
	const float Ammo01 = G.bMelee ? 1.f : FMath::Clamp(float(G.Ammo) / FMath::Max(1, G.Mag), 0.f, 1.f);
	const float Blink = 0.6f + 0.4f * FMath::Sin(Now * 8.f);

	const FLinearColor C = EyeArt::Main(F), White(0.92f, 0.92f, 0.9f), Off(0.09f, 0.09f, 0.09f, 0.75f), Grey(0.45f, 0.45f, 0.45f), Shield(0.3f, 0.62f, 1.f);
	FLinearColor Life(1.f, 0.13f, 0.11f), Power = FMath::Lerp(FLinearColor(0.25f, 0.85f, 1.f), FLinearColor(1.f, 0.1f, 0.1f), P->GetEnergyFlash());
	if (HP < 0.35f) { Life.A = Blink; }
	if (F == 1) { Power = FMath::Lerp(C, FLinearColor(1.f, 0.1f, 0.1f), P->GetEnergyFlash()); }
	const FLinearColor Shot = G.Ammo == 0 && !G.bMelee ? FLinearColor(1.f, 0.12f, 0.08f, Blink) : C;

	EyeArt::FInk I;
	I.T.Reserve(6000);
	struct FSay { FString S; float X, Y, Sz; FLinearColor C; uint8 Side; };   // 0 a sinistra, 1 al centro, 2 a destra
	TArray<FSay> Say;
	auto Small = [&](uint8 S, float X, float Y, float K, const FLinearColor& Ink) { EyeArt::Glyph(I, EyeArt::SmallPath(S), FVector2D(X, Y), K * U, Ink, 2.f * U); };
	auto Count = [&](uint8 S, float X, float Y, int32 N) { Small(S, X, Y, 1.25f, N > 0 ? C : Grey); Say.Add({ FString::FromInt(N), X + 20.f * U, Y - 13.f * U, 0.6f, N > 0 ? White : Grey, 0 }); };
	const FString Shots = G.bMelee ? FString() : (G.bRite ? FString::FromInt(G.Ammo) : FString::Printf(TEXT("%d / %d"), G.Ammo, G.Reserve));   // (Claude di Simo) gli attacchi di fazione non finiscono mai: si ricaricano da soli
	const TCHAR* Gun = F == 0 ? EyeArt::GunPath(P->GetGunSlot()) : EyeArt::RitePath(F, P->GetGunSlot());
	const int32 KitRow = P->KitKind() > 0 && P->GetGunSlot() < 3 ? 18 + (F * 3 + P->KitKind() - 1) * 3 + P->GetGunSlot() : -1;   // (Claude di Simo) l'icona dell'arma della classe
	auto GunIcon = [&](const FVector2D& At, float K) { if (KitRow >= 0) { EyeArt::Badge(I, F, KitRow, At, K * 0.52f, false); } else { EyeArt::Glyph(I, Gun, At, K, White, 2.3f * U); } };
	// (Claude di Simo) la carica dell'abilita': due bande scure
	if (const float Br = FEyeClassWork::Bars(P); Br > 0.f) { const float H = SH * 0.075f * Br; const FLinearColor Bk(0.f, 0.f, 0.f, 0.92f); I.Quad(FVector2D(0, 0), FVector2D(SW, 0), FVector2D(SW, H), FVector2D(0, H), Bk); I.Quad(FVector2D(0, SH - H), FVector2D(SW, SH - H), FVector2D(SW, SH), FVector2D(0, SH), Bk); }
	// IL RITMO DEL CANTORE: il cerchio si chiude sul mirino a ogni battuta; quando lo tocca, spara
	float BPh = 0.f, BFl = 0.f; int32 BCo = 0; bool bCh = false;
	if (bFoot && FEyeClassWork::Beat(P, BPh, BFl, BCo, bCh))
	{
		const FVector2D O(SW * 0.5f, SH * 0.5f);
		const bool bNow = BPh > 0.79f || BPh < 0.21f;
		const float R0 = 20.f * U, R = FMath::Lerp(78.f * U, R0, BPh), A = (bCh ? 0.95f : 0.5f) * (0.35f + 0.65f * BPh);
		I.Arc(O, R0, 0.f, 360.f, FLinearColor(1.f, 0.85f, 0.4f, bNow ? 0.95f : 0.35f), (bNow ? 4.f : 1.6f) * U);
		I.Arc(O, R, 0.f, 360.f, FLinearColor(1.f, 0.72f, 0.22f, A), (bCh ? 4.f : 2.6f) * U);
		if (BFl > 0.f) { I.Arc(O, R0 + 46.f * U * (1.f - BFl), 0.f, 360.f, FLinearColor(0.35f, 1.f, 0.45f, BFl), 5.f * U); }
		if (BCo > 0) { Say.Add({ FString::Printf(TEXT("A TEMPO x%d"), BCo), float(O.X), float(O.Y) - 128.f * U, 0.7f + 0.12f * BFl, FMath::Lerp(FLinearColor(1.f, 0.85f, 0.4f), FLinearColor(0.35f, 1.f, 0.45f), BFl), 1 }); }
		if (bCh) { Say.Add({ TEXT("CORO: SPARA QUANDO IL CERCHIO TOCCA IL MIRINO"), float(O.X), float(O.Y) + 162.f * U, 0.66f, FLinearColor(1.f, 0.85f, 0.4f), 1 }); }
	}
	const int32 Meds = P->GetInv().Get(EyeItems::Medkit);

	// ------------------------------------------------------------------ la vita, l'energia, le medicine
	if (F == 1)
	{
		const FVector2D O(SW * 0.5f, SH * 0.5f);
		const float R = 215.f * U;
		const bool bCalm = HP > 0.99f && En > 0.99f && P->GetShieldTime() <= 0.f;
		const float A = bCalm ? 0.35f : 0.95f;
		I.Arc(O, R, 130.f, 230.f, Off.CopyWithNewOpacity(0.5f * A), 7.f * U);
		I.Arc(O, R, 130.f, 130.f + 100.f * HP, Life * FLinearColor(1, 1, 1, A), 6.f * U);
		I.Arc(O, R, 50.f, -50.f, Off.CopyWithNewOpacity(0.5f * A), 7.f * U);
		I.Arc(O, R, 50.f, 50.f - 100.f * En, Power * FLinearColor(1, 1, 1, A), 6.f * U);
		if (P->GetShieldTime() > 0.f) { I.Arc(O, R + 14.f * U, 130.f, 230.f, Shield, 3.5f * U); }
		for (int32 k = 0; k <= 10; ++k)   // i raggi dell'aureola
		{
			const float D = FMath::DegreesToRadians(130.f + k * 10.f), E = FMath::DegreesToRadians(-50.f + k * 10.f), L = (k % 5 == 0 ? 15.f : 8.f) * U;
			for (const float T : { D, E }) { const FVector2D V(FMath::Cos(T), FMath::Sin(T)); I.Soft(O + V * (R - 9.f * U), O + V * (R - 9.f * U - L), C.CopyWithNewOpacity(0.4f * A), 1.4f * U); }
		}
		const float Dx = FMath::Cos(FMath::DegreesToRadians(125.f)) * R, Dy = FMath::Sin(FMath::DegreesToRadians(122.f)) * R;
		Small(EyeArt::Heart, O.X + Dx, O.Y + Dy, 0.9f, Life * FLinearColor(1, 1, 1, A));
		EyeArt::Glyph(I, EyeArt::LogoPath(1), FVector2D(O.X - Dx, O.Y + Dy), 1.f * U, Power * FLinearColor(1, 1, 1, A), 1.8f * U);
		Count(EyeArt::Medkit, 46.f * U, SH - 58.f * U, Meds);
	}
	else if (F == 2)
	{
		const FVector2D O(98.f * U, SH - 96.f * U);
		const float Pulse = HP < 0.35f ? 3.f * U * Blink : 0.f;
		I.Disc(O, 60.f * U, 60.f * U, EyeArt::Dark(2).CopyWithNewOpacity(0.55f), EyeArt::Dark(2).CopyWithNewOpacity(0.55f), 28);
		I.Arc(O, 56.f * U + Pulse, -220.f, 40.f, Off, 13.f * U);
		I.Arc(O, 56.f * U + Pulse, -220.f, -220.f + 260.f * HP, Life, 12.f * U);
		I.Arc(O, 40.f * U, -220.f, 40.f, Off, 8.f * U);
		I.Arc(O, 40.f * U, -220.f, -220.f + 260.f * En, Power, 7.f * U);
		if (P->GetShieldTime() > 0.f) { I.Arc(O, 68.f * U, -220.f, 40.f, Shield, 3.f * U); }
		for (int32 k = 0; k < 6; ++k) { const float T = FMath::DegreesToRadians(-200.f + k * 44.f); const FVector2D V(FMath::Cos(T), FMath::Sin(T)); I.Soft(O + V * 64.f * U, O + V * 76.f * U + FVector2D(-V.Y, V.X) * 6.f * U, C.CopyWithNewOpacity(0.8f), 3.f * U); }
		Small(EyeArt::Heart, O.X, O.Y, 1.5f, Life);
	}
	else
	{
		const float X0 = 72.f * U, Step = 25.f * U;
		for (int32 k = 0; k < 16; ++k)
		{
			auto Tick = [&](float Y, float H, float V, const FLinearColor& Ink)
			{
				const float X = X0 + k * Step, L = Step - 5.f * U, Sk = 7.f * U;
				const bool bOn = V > (k + 0.02f) / 16.f;
				I.Quad(FVector2D(X + Sk, Y), FVector2D(X + Sk + L, Y), FVector2D(X + L, Y + H), FVector2D(X, Y + H), bOn ? Ink : Off);
			};
			Tick(SH - 97.f * U, 24.f * U, HP, Life);
			Tick(SH - 63.f * U, 12.f * U, En, Power);
		}
		Small(EyeArt::Heart, 38.f * U, SH - 85.f * U, 1.5f, Life);
		Small(EyeArt::Bolt, 38.f * U, SH - 56.f * U, 1.f, Power);
		if (P->GetShieldTime() > 0.f) { I.Soft(FVector2D(X0, SH - 104.f * U), FVector2D(X0 + 16.f * Step, SH - 104.f * U), Shield, 4.f * U); }
		Count(EyeArt::Medkit, 38.f * U, SH - 24.f * U, Meds);
	}
	if (bNames)
	{
		const float X = (F == 2 ? 290.f : 140.f) * U, Y = SH - (F == 0 ? 24.f : 58.f) * U;
		Count(EyeArt::Tooth, X, Y, P->GetInv().Get(EyeItems::Teeth));
		Small(EyeArt::Pack, X + 110.f * U, Y, 1.25f, C);
		Say.Add({ FString::Printf(TEXT("%d/%d kg"), FMath::RoundToInt(P->GetInv().Weight()), FMath::RoundToInt(P->GetInv().Capacity)), X + 130.f * U, Y - 13.f * U, 0.55f, White, 0 });
	}

	if (bFoot)
	{
		// -------------------------------------------------------------- l'arma e i colpi
		const int32 Mag = FMath::Clamp(G.Mag, 1, 30), Full = FMath::CeilToInt(Ammo01 * Mag - 0.001f);
		if (F == 0)
		{
			const float Step = FMath::Min(22.f * U, 420.f * U / Mag), X0 = SW - 545.f * U, W = FMath::Max(3.f * U, Step - 4.f * U), Y = SH - 72.f * U, H = 26.f * U;
			for (int32 k = 0; k < Mag && !G.bMelee; ++k)
			{
				const float X = X0 + k * Step;
				const FLinearColor B = k < Full ? Shot : Off;
				I.Quad(FVector2D(X, Y - H * 0.65f), FVector2D(X + W, Y - H * 0.65f), FVector2D(X + W, Y), FVector2D(X, Y), B);
				I.Tri(FVector2D(X, Y - H * 0.65f), FVector2D(X + W * 0.5f, Y - H), FVector2D(X + W, Y - H * 0.65f), B, B, B);
			}
			GunIcon(FVector2D(SW - 66.f * U, SH - 82.f * U), 3.4f * U);
			Say.Add({ Shots, X0, SH - 60.f * U, 0.95f, G.Ammo == 0 ? Shot : White, 0 });
			Count(EyeArt::Grenade, SW - 330.f * U, SH - 40.f * U, P->GetGrenades());
		}
		else if (F == 1)
		{
			const float X1 = SW - 118.f * U, Step = FMath::Min(17.f * U, 330.f * U / Mag), Y = SH - 92.f * U;
			if (!G.bMelee)
			{
				I.Soft(FVector2D(X1 - Step * (Mag - 1), Y), FVector2D(X1, Y), C.CopyWithNewOpacity(0.45f), 1.4f * U);
				for (int32 k = 0; k < Mag; ++k) { const float R = (k % 5 == 0 ? 6.f : 4.2f) * U; const FLinearColor B = k < Full ? Shot : EyeArt::Dark(1); I.Disc(FVector2D(X1 - k * Step, Y), R, R, B, B, 10); if (k >= Full) { I.Ring(FVector2D(X1 - k * Step, Y), R, R, C.CopyWithNewOpacity(0.5f), 1.f * U, 10); } }
			}
			GunIcon(FVector2D(SW - 58.f * U, SH - 88.f * U), 3.f * U);
			Say.Add({ Shots, X1 + 4.f * U, SH - 74.f * U, 0.85f, G.Ammo == 0 ? Shot : White, 2 });
			Count(EyeArt::Grenade, SW - 64.f * U, SH - 34.f * U, P->GetGrenades());
		}
		else
		{
			const FVector2D O(SW - 98.f * U, SH - 96.f * U);
			I.Disc(O, 60.f * U, 60.f * U, EyeArt::Dark(2).CopyWithNewOpacity(0.55f), EyeArt::Dark(2).CopyWithNewOpacity(0.55f), 28);
			I.Arc(O, 56.f * U, -220.f, 40.f, Off, 13.f * U);
			I.Arc(O, 56.f * U, 40.f, 40.f - 260.f * Ammo01, Shot, 12.f * U);
			for (int32 k = 0; k < 6; ++k) { const float T = FMath::DegreesToRadians(20.f - k * 44.f); const FVector2D V(FMath::Cos(T), FMath::Sin(T)); I.Soft(O + V * 64.f * U, O + V * 76.f * U + FVector2D(V.Y, -V.X) * 6.f * U, C.CopyWithNewOpacity(0.8f), 3.f * U); }
			GunIcon(O, 3.1f * U);
			Say.Add({ Shots, float(O.X) - 84.f * U, SH - 104.f * U, 0.95f, G.Ammo == 0 ? Shot : White, 2 });
			Count(EyeArt::Grenade, O.X - 132.f * U, SH - 46.f * U, P->GetGrenades());
		}
		// il nome dell'arma: solo appena cambiata, o con ALT GR
		static FString LastGun;
		static float GunAt = -10.f;
		if (LastGun != G.Name) { LastGun = G.Name; GunAt = Now; }
		if (bNames || (Now - GunAt < 2.f && Now >= GunAt)) { Say.Add({ G.Name.ToUpper(), SW - 34.f * U, SH - (F == 0 ? 150.f : 212.f) * U, 0.5f, White, 2 }); }

		// -------------------------------------------------------------- l'abilita' della fazione e i 4 poteri
		if (!P->IsRiding())
		{
			const bool bWar = EyeFrontline::On(P);
			const float R = 30.f * U, Gap = 82.f * U, Y = SH - 116.f * U, X0 = bWar ? SW * 0.5f + 0.5f * Gap : SW * 0.5f - 2.f * Gap - 8.f * U;
			{
				const EyeFactionSkill::FInfo& K = EyeFactionSkill::Get(F);
				if (P->GetKind() > 0)
				{
					// (Claude di Simo) l'abilita' della classe (Q, nella campagna P) e, piu' piccola, la dote che lavora da sola
					const int32 Code = F * 3 + FMath::Clamp(P->GetKind(), 1, 3) - 1;
					const FEyeClassWork::FInfo& W = FEyeClassWork::Get(F, P->GetKind());
					const float Left = FEyeClassWork::Cooldown(P), On = FEyeClassWork::Duration(P);
					const FVector2D Pt(X0, Y), Pg(X0 - Gap, Y + 8.f * U);
					EyeArt::Badge(I, F, Code, Pt, 1.62f * U, true, Left > 0.f && On <= 0.f);
					if (On > 0.f) { I.Arc(Pt, 46.f * U, -90.f, -90.f + 360.f * On, FLinearColor(1.f, 0.96f, 0.8f), 4.5f * U); }
					else if (Left > 0.f) { I.Arc(Pt, 46.f * U, -90.f, -90.f + 360.f * (1.f - Left / FMath::Max(1.f, W.Cooldown)), C, 3.5f * U); Say.Add({ FString::FromInt(FMath::CeilToInt(Left)), float(Pt.X), Y - 14.f * U, 0.62f, White, 1 }); }
					EyeArt::Badge(I, F, 9 + Code, Pg, 1.05f * U, true, false, 0.9f);
					// (Claude di Simo) il tasto SOTTO l'icona, in un tasto disegnato: prima ci finiva coperto
					auto Cap = [&](const FString& Key, const FVector2D& At, const FLinearColor& Ink)
					{
						const float W2 = (Key.Len() > 2 ? 9.f + 5.5f * Key.Len() : 14.f) * U, H2 = 12.f * U;
						I.Quad(At + FVector2D(-W2, -H2), At + FVector2D(W2, -H2), At + FVector2D(W2, H2), At + FVector2D(-W2, H2), FLinearColor(0.01f, 0.01f, 0.01f, 0.8f));
						I.Poly({ At + FVector2D(-W2, -H2), At + FVector2D(W2, -H2), At + FVector2D(W2, H2), At + FVector2D(-W2, H2), At + FVector2D(-W2, -H2) }, Ink, 1.8f * U);
						Say.Add({ Key, float(At.X), float(At.Y) - 11.f * U, 0.46f, White, 1 });
					};
					FString KeyQ(bWar ? TEXT("Q") : TEXT("P"));
					if (EyePad::IsActive()) { if (const FString L = EyePad::CastLabel(); !L.IsEmpty()) { KeyQ = L; } }
					Cap(KeyQ, FVector2D(Pt.X, Y + 64.f * U), C);
					if (F == 2)
					{
						// la ragnatela di tutti gli Fnord, col suo tasto
						const FVector2D Pw(X0 + Gap, Y + 8.f * U);
						const float Wt = P->GetWebWait();
						EyeArt::Badge(I, F, 45, Pw, 1.05f * U, true, Wt > 0.f && P->GetWebWait() > 0.f);
						if (Wt > 0.f) { I.Arc(Pw, 31.f * U, -90.f, -90.f + 360.f * (1.f - Wt), C, 3.f * U); }
						FString KeyX(TEXT("X"));
						if (EyePad::IsActive()) { if (const FString L = EyePad::Label(TEXT("K")); !L.IsEmpty()) { KeyX = L; } }
						Cap(KeyX, FVector2D(Pw.X, Y + 64.f * U), C);
						if (bNames) { Say.Add({ TEXT("RAGNATELA"), float(Pw.X), Y - 50.f * U, 0.3f, C, 1 }); }
					}
					if (bNames) { Say.Add({ FString(W.Name), float(Pt.X), Y - 76.f * U, 0.34f, C, 1 }); Say.Add({ FString(FEyeClassWork::Gift(F, P->GetKind()).Name), float(Pg.X), Y - 50.f * U, 0.3f, C, 1 }); }
				}
				const bool bClass = P->GetKind() > 0;
				const float CD = P->GetAbilityCooldown();
				const FVector2D At(X0, Y);
				if (!bClass) EyeArt::Slot(I, F, At, R, U, P->GetAbilityTime() > 0.f ? 1 : CD > 0.f ? 2 : 0, 1.f - CD / FMath::Max(1.f, K.Cooldown), C);
				if (!bClass) EyeArt::Glyph(I, EyeArt::SkillPath(F), At, 1.75f * U, CD > 0.f && P->GetAbilityTime() <= 0.f ? Grey : White, 2.2f * U);
				const float Breath = F == 0 ? P->GetJetFuel() : F == 1 ? P->GetFloatFuel() : P->GetSwarmFuel();   // jetpack, ali, sciame
				if (Breath < 0.999f)
				{
					I.Soft(At + FVector2D(-R - 10.f * U, R), At + FVector2D(-R - 10.f * U, -R), Off, 6.f * U);
					I.Soft(At + FVector2D(-R - 10.f * U, R), At + FVector2D(-R - 10.f * U, R - 2.f * R * Breath), C, 5.f * U);
				}
				if (bNames && !bClass) { Say.Add({ FString::Printf(TEXT("%s  %s"), bWar ? TEXT("Q") : TEXT("P"), K.Name), float(At.X), Y - 66.f * U, 0.34f, C, 1 }); }
			}
			for (int32 k = 0; k < AEyeSurvivor::NumEquip && !bWar; ++k)
			{
				const int32 Pw = P->GetEquipped(k);
				const FVector2D At(X0 + 16.f * U + (k + 1) * Gap, Y);
				const bool bCan = P->CanAffordPower(Pw), bCur = Pw == P->GetPower();
				const FLinearColor PC = EyeItems::PowerColor(Pw);
				EyeArt::Slot(I, F, At, R, U, !bCan ? 2 : bCur ? 1 : 0, P->GetPowerEnergy() / FMath::Max(1.f, P->CastCost(Pw)), PC);
				if (bCur && P->IsPowerHand()) { I.Arc(At, R + 21.f * U, 0.f, 360.f, PC.CopyWithNewOpacity(0.35f + 0.4f * Blink), 2.5f * U); }
				EyeArt::Glyph(I, EyeArt::PowerPath(Pw), At, 1.75f * U, bCan ? FMath::Lerp(PC, FLinearColor::White, 0.25f) : Grey, 2.2f * U);
				if (bNames) { Say.Add({ FString::Printf(TEXT("%d  %s"), k + 1, EyeItems::PowerName(Pw)), float(At.X), Y - (k & 1 ? 66.f : 88.f) * U, 0.34f, PC, 1 }); }
			}
		}

		// -------------------------------------------------------------- attorno al mirino
		const FVector2D O(SW * 0.5f, SH * 0.5f);
		const bool bWheel = P->IsWheelOpen() || P->IsPowerWheelOpen();
		if (!bWheel && P->GetAimAlpha() >= 0.35f && G.bRite && !G.bScope && !P->IsBuilding())
		{
			// (Claude di Simo) mirando con le armi delle classi resta un puntino coi quattro segni
			I.Arc(O, 2.2f * U, 0.f, 360.f, White, 2.2f * U);
			for (const FVector2D& X : { FVector2D(1.f, 0.f), FVector2D(-1.f, 0.f), FVector2D(0.f, 1.f), FVector2D(0.f, -1.f) }) { I.Soft(O + X * 9.f * U, O + X * 17.f * U, C, 2.2f * U); }
		}
		if (!bWheel && P->GetAimAlpha() < 0.35f && !P->IsBuilding())
		{
			const FLinearColor D = C.CopyWithNewOpacity(0.5f);
			if (F == 0)
			{
				const float A = 46.f * U, B = 34.f * U, L = 11.f * U;
				for (const float X : { -1.f, 1.f }) { for (const float Y : { -1.f, 1.f }) { I.Poly({ O + FVector2D(X * (A - L), Y * B), O + FVector2D(X * A, Y * B), O + FVector2D(X * A, Y * (B - L)) }, D, 2.f * U); } }
			}
			else if (F == 1) { I.Arc(O, 36.f * U, 0.f, 360.f, D, 1.5f * U); I.Rays(O, 40.f * U, 52.f * U, 12, D, 1.4f * U); }
			else
			{
				for (const float X : { -1.f, 1.f })   // le mandibole: si chiudono un po' quando spari
				{
					const float W = (38.f + 4.f * FMath::Min(2.f, P->GetSpread())) * U;
					I.Poly({ O + FVector2D(X * W * 0.62f, 36.f * U), O + FVector2D(X * W, 18.f * U), O + FVector2D(X * W * 1.1f, -4.f * U), O + FVector2D(X * W * 0.85f, -26.f * U), O + FVector2D(X * W * 0.36f, -40.f * U) }, D, 3.f * U);
					I.Soft(O + FVector2D(X * W * 1.07f, 4.f * U), O + FVector2D(X * W * 0.82f, 8.f * U), D, 2.6f * U);
				}
			}
		}
		if (P->GetNeedle() > 0.f && !bWheel)
		{
			const float V = P->GetNeedle();
			I.Arc(O, 30.f * U, 0.f, 360.f, Off, 5.f * U); I.Arc(O, 30.f * U, -90.f, -90.f + 360.f * V, V >= 1.f ? White : Shot, (V >= 1.f ? 6.f : 4.5f) * U);
		}
		if (P->IsReloading() && !bWheel)
		{
			const float V = P->ReloadProgress();
			if (F == 0) { for (int32 k = 0; k < 12; ++k) { const float X = O.X + (k - 6) * 15.f * U; I.Quad(FVector2D(X + 5.f * U, O.Y + 66.f * U), FVector2D(X + 16.f * U, O.Y + 66.f * U), FVector2D(X + 11.f * U, O.Y + 76.f * U), FVector2D(X, O.Y + 76.f * U), V * 12.f > k ? C : Off); } }
			else { I.Arc(O, 64.f * U, 0.f, 360.f, Off, 5.f * U); I.Arc(O, 64.f * U, -90.f, -90.f + 360.f * V, C, 4.5f * U); }
		}
		else if (G.Ammo == 0 && !G.bMelee && !bWheel)
		{
			EyeArt::Glyph(I, Gun, O + FVector2D(G.Reserve > 0 ? 24.f * U : 0.f, 76.f * U), 1.8f * U, Shot, 2.2f * U);
			if (G.Reserve <= 0) { I.Soft(O + FVector2D(-24.f, 90.f) * U, O + FVector2D(24.f, 62.f) * U, Shot, 3.f * U); }
		}
	}
	I.Flush(Canvas);
	for (const FSay& S : Say) { Text(S.S, S.Side == 2 ? S.X - TextWidth(S.S, S.Sz * U) : S.X, S.Y, S.C, S.Sz * U, S.Side == 1); }
	if (bFoot && G.Ammo == 0 && G.Reserve > 0 && !G.bMelee && !P->IsReloading() && !P->IsWheelOpen() && !P->IsPowerWheelOpen()) { KeyCap(TEXT("R"), SW * 0.5f - 34.f * U, SH * 0.5f + 64.f * U, 0.55f * U); }

}
