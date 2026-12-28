// EYE IN THE SKY - (Claude di Manu) LE MANI CHE LAVORANO SULL'ARMA, in prima persona (stessa classe di EyeSurvivor.cpp).
// Prima la mano sinistra restava incollata alla canna e il caricatore usciva da solo. Adesso:
//  - armi col caricatore: la mano scende, prende il caricatore, lo tira via, ne porta su un altro, lo spinge dentro con un colpo,
//    e tira l'otturatore (a destra) prima di tornare a reggere l'arma;
//  - armi a colpi singoli: la mano va e viene dalla cintura e a ogni giro infila una cartuccia;
//  - pompa: la mano scorre insieme alla pompa.
// Solo posa: munizioni, tempi e traiettorie restano quelli di sempre.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeArsenal.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

namespace
{
	struct FHandKey { float T; FVector At; FRotator Rot; };
	/** La posa fra due momenti, partenza e arrivo morbidi. */
	void Sample(const FHandKey* K, int32 N, float T, FVector& At, FRotator& Rot)
	{
		int32 i = 0;
		while (i < N - 2 && T > K[i + 1].T) { ++i; }
		const float A = EyeMotion::Ease((T - K[i].T) / FMath::Max(K[i + 1].T - K[i].T, 0.001f));
		At = FMath::Lerp(K[i].At, K[i + 1].At, A);
		Rot = FQuat::Slerp(K[i].Rot.Quaternion(), K[i + 1].Rot.Quaternion(), A).Rotator();
	}
}

void AEyeSurvivor::AnimateGunHands(float Dt)
{
	if (Current < 0 || Current >= NumGuns) { return; }
	// PROVA -EyeRicaricaTest: cinque armi, quattro foto della ricarica per ognuna, poi l'arma rigirata fra le mani
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRicaricaTest"));
	if (bTest && !bRemote)
	{
		static float T = -16.f; static int32 Gun = 0, Shot = 0;
		static const int32 Slots[5] = { 2, 4, 1, 0, 6 };
		static const float At4[4] = { 0.16f, 0.30f, 0.62f, 0.88f };
		T += Dt;
		if (T > 0.f && Gun < 5)
		{
			FEyeGun& Gt = Guns[Slots[Gun]];
			if (Shot == 0 && T < 0.1f) { Gt.bOwned = true; SwitchTimer = 0.f; SwitchTo(Slots[Gun]); Pitch = 0.f; }
			if (Shot == 0 && T > 1.1f && ReloadTimer <= 0.f) { Gt.Ammo = 0; Gt.Reserve = 30; ReloadTimer = 0.f; StartReload(); }
			if (ReloadTimer > 0.f && Shot < 4 && ReloadProgress() >= At4[Shot] && ReloadProgress() < At4[Shot] + 0.2f)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Ricarica_%d_%d"), Gun, Shot), true, false);
				UE_LOG(LogTemp, Display, TEXT("EyeRicaricaTest: arma %d foto %d a %.2f, tempo %.2f"), Slots[Gun], Shot, ReloadProgress(), ReloadPhaseDuration);
				++Shot;
			}
			if (Shot >= 4 || T > 12.f) { ++Gun; Shot = 0; T = -0.6f; }
		}
		else if (Gun == 5 && T > 1.f && ReloadTimer <= 0.f) { InspectTime = 3.4f; Gun = 6; T = 0.f; }
		else if (Gun == 6 && T > 0.9f) { FScreenshotRequest::RequestScreenshot(TEXT("Ricarica_9_0"), true, false); Gun = 7; }
		else if (Gun == 7 && T > 2.4f) { FScreenshotRequest::RequestScreenshot(TEXT("Ricarica_9_1"), true, false); Gun = 8; T = 0.f; }
		else if (Gun == 8 && T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeRicaricaTest: fine")); FGenericPlatformMisc::RequestExit(false); Gun = 9; }
	}
	const FEyeGun& G = Guns[Current];
	if (!G.Model || G.bMelee || G.Body == 3) { return; }
	USceneComponent* L = nullptr;
	for (const TPair<TWeakObjectPtr<USceneComponent>, uint8>& HB : HandBones)
	{
		if (HB.Value == 2 && HB.Key.IsValid() && HB.Key->GetAttachParent() == G.Model) { L = HB.Key.Get(); break; }
	}
	if (!L) { return; }
	const FTransform Home = HandHome.FindOrAdd(L, L->GetRelativeTransform());
	const FVector Fore = Home.GetLocation();
	FVector At = Fore;
	FRotator Rot = FRotator::ZeroRotator;

	// il caricatore di quest'arma: quello del modello dell'arsenale, o quello del mitra di base
	const int32 Bd = G.Body;   // il posto del modello che ho in mano
	const bool bKit = GunKits.IsValidIndex(Bd) && GunKits[Bd];
	USceneComponent* Mag = bKit ? (KitMag.IsValidIndex(Bd) ? KitMag[Bd].Get() : nullptr) : (Bd == 2 ? G.Moving : nullptr);
	const FVector MagHome = bKit ? (KitMagAt.IsValidIndex(Bd) ? KitMagAt[Bd] : FVector::ZeroVector) : FVector(4.f, 0.f, -3.5f);
	FVector MagOff = FVector::ZeroVector;
	FRotator MagRot = FRotator::ZeroRotator;
	bool bShell = false;
	FVector ShellAt = FVector::ZeroVector;

	if (ReloadTimer > 0.f && !bPowerHand && !G.bShellByShell)
	{
		const float P = ReloadProgress();
		const FVector M = Mag ? MagHome + FVector(0.f, -0.8f, bKit ? -2.f : -8.f) : FVector(2.f, -2.f, -7.f);
		const FVector Belt(-6.f, -10.f, -32.f);
		const FVector Bolt(2.f, 4.6f, 3.4f);
		const FHandKey K[] = {
			{ 0.00f, Fore, FRotator::ZeroRotator },
			{ 0.13f, M, FRotator(0.f, 20.f, 25.f) },
			{ 0.17f, M + FVector(0.f, 0.f, 0.6f), FRotator(0.f, 20.f, 25.f) },
			{ 0.32f, M + FVector(-4.f, -6.f, -26.f), FRotator(-20.f, 35.f, 40.f) },
			{ 0.42f, Belt, FRotator(-30.f, 40.f, 45.f) },
			{ 0.60f, M + FVector(1.2f, -0.6f, -7.f), FRotator(6.f, 20.f, 25.f) },
			{ 0.67f, M, FRotator(0.f, 20.f, 25.f) },
			{ 0.72f, M + FVector(0.f, 0.f, -3.f), FRotator(0.f, 20.f, 25.f) },
			{ 0.76f, M + FVector(0.f, 0.f, 0.9f), FRotator(0.f, 20.f, 25.f) },      // il colpo col palmo
			{ 0.84f, Bolt, FRotator(20.f, -30.f, -50.f) },
			{ 0.89f, Bolt + FVector(-6.f, 0.4f, 0.f), FRotator(20.f, -34.f, -50.f) },   // tira l'otturatore
			{ 1.00f, Fore, FRotator::ZeroRotator } };
		Sample(K, UE_ARRAY_COUNT(K), P, At, Rot);
		// il caricatore segue la mano da quando lo afferra a quando lo rimette
		if (P > 0.17f && P < 0.67f) { MagOff = At - M; MagRot = FRotator(Rot.Pitch * 0.6f, 0.f, (Rot.Roll - 25.f) * 0.6f); }
	}
	else if (ReloadTimer > 0.f && !bPowerHand)
	{
		// una cartuccia alla volta: dalla cintura al fianco dell'arma
		const float P = ReloadProgress();
		const FVector Port = Bd == 0 ? FVector(1.f, -4.2f, 0.5f) : (Bd == 6 ? FVector(8.f, -3.f, 1.f) : FVector(3.f, -2.6f, -4.2f));
		const FHandKey K[] = {
			{ 0.00f, Port, FRotator(0.f, 12.f, 35.f) },
			{ 0.38f, FVector(-8.f, -12.f, -26.f), FRotator(-25.f, 30.f, 50.f) },
			{ 0.78f, Port + FVector(-3.f, -2.f, -3.f), FRotator(4.f, 10.f, 35.f) },
			{ 1.00f, Port, FRotator(0.f, 12.f, 35.f) } };
		Sample(K, UE_ARRAY_COUNT(K), P, At, Rot);
		bShell = P > 0.40f && P < 0.97f;
		ShellAt = At + FVector(3.4f, 1.2f, 2.2f);
		// la prima volta si parte dalla canna, all'ultima ci si torna
		const float In01 = EyeMotion::Ease((ReloadPhaseDuration > G.ReloadTime + 0.1f) ? P * 2.2f : 1.f);
		At = FMath::Lerp(Fore, At, In01);
	}
	else if (G.bPump && PumpTimer > 0.f && PumpTimer < 0.5f)
	{
		At.X -= FMath::Sin((0.5f - PumpTimer) / 0.5f * PI) * 9.f;
	}
	// fine ricarica o interruzione: la mano torna con un gesto, non di scatto
	const FTransform Want(FQuat(Rot.Quaternion()) * Home.GetRotation(), At);
	FTransform Now = L->GetRelativeTransform();
	const float B = EyeMotion::Blend(ReloadTimer > 0.f ? 38.f : 16.f, Dt);
	const bool bPumping = G.bPump && PumpTimer > 0.f;
	L->SetRelativeLocationAndRotation(bPumping ? Want.GetLocation() : FMath::Lerp(Now.GetLocation(), Want.GetLocation(), B), FQuat::Slerp(Now.GetRotation(), Want.GetRotation(), B));
	if (Mag) { Mag->SetRelativeLocationAndRotation(MagHome + MagOff, MagRot); }

	// la cartuccia fra le dita
	UStaticMeshComponent* S = HandShell.Get();
	if (bShell && G.Model->IsVisible())
	{
		if (!S || S->GetAttachParent() != G.Model)
		{
			if (S) { S->DestroyComponent(); }
			const uint8 Old = BuildTag; BuildTag = 0;
			const bool bBig = Bd == 1 || Bd == 7;
			S = Bd == 6 ? Cyl(G.Model, ShellAt, 16.f, 4.2f, FLinearColor(0.11f, 0.12f, 0.06f), 0.6f, 0.2f)
				: Cyl(G.Model, ShellAt, bBig ? 5.2f : 2.8f, bBig ? 1.7f : 0.95f, bBig ? FLinearColor(0.45f, 0.03f, 0.02f) : FLinearColor(0.62f, 0.42f, 0.16f), 0.35f, bBig ? 0.f : 1.f);
			BuildTag = Old;
			S->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
			HandShell = S;
		}
		S->SetRelativeLocation(ShellAt);
		if (!S->IsVisible()) { S->SetVisibility(true); }
	}
	else if (S && S->IsVisible()) { S->SetVisibility(false); }
}
