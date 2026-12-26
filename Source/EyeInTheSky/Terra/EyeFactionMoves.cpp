// EYE IN THE SKY - (Claude di Manu) LE MOSSE DI FAZIONE COL TASTO J.
//   Fnord:   IL RAMPINO. Il filo di tela vola (fino a 80 m, con un poco di mira automatica) su muri, veicoli, giganti e nemici; poi ti
//            tira, sempre piu' forte. Mentre voli sterzi con WASD; CTRL blocca il filo e dondoli; SPAZIO ti stacca tenendo la
//            velocita'; J di nuovo lancia un altro filo. Su un nemico arrivi con un calcio.
//   Seguaci: LO SCHIANTO. Le ali ti lanciano in alto, un attimo fermo, poi giu' come un sasso DOVE GUARDI: cratere, onda d'urto
//            e danno tanto piu' grandi quanto piu' in alto sei partito. (Anche con CTRL in aria.)
//   Fedeli:  le due armi stanno in EyeSurvivor.cpp (BuildDualGun, UpdateWeapon).
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Camera/CameraComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"

namespace
{
	constexpr float WebRange = 8000.f, WebSpeed = 16000.f;
	const FLinearColor Silk(0.92f, 0.95f, 0.88f);
}

void AEyeSurvivor::WebLine(const FVector& From, const FVector& To, float Tight, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	// teso e' una riga; appena lanciato, o lento, fa le onde
	const FVector D = To - From;
	const FVector Side = FVector::CrossProduct(D.GetSafeNormal(), FVector::UpVector).GetSafeNormal();
	const int32 N = Tight > 0.95f ? 1 : 7;
	FVector A = From;
	for (int32 i = 1; i <= N; ++i)
	{
		const float U = float(i) / N;
		const float Wave = FMath::Sin(U * PI) * (1.f - Tight) * FMath::Min(60.f, D.Size() * 0.05f);
		const FVector B = From + D * U + Side * FMath::Sin(U * 14.f + GetWorld()->GetTimeSeconds() * 30.f) * Wave - FVector(0, 0, Wave);
		FX->Beam(A, B, Silk, IsRemoteCopy() ? 4.f : 1.9f, FMath::Max(Dt, 0.01f) * 1.6f);
		A = B;
	}
}

bool AEyeSurvivor::ThrowWeb()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FVector Eye = Camera->GetComponentLocation();
	const FQuat View = Camera->GetComponentQuat();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeWeb), false, this);
	FVector Hit = FVector::ZeroVector, N = FVector::UpVector;
	AActor* On = nullptr;
	bool bHit = false;
	// dritto davanti; se li' c'e' solo cielo, poco intorno (3 e 6 gradi)
	for (int32 i = 0; i < 17 && !bHit; ++i)
	{
		const float Off = i == 0 ? 0.f : (i <= 8 ? 3.f : 6.f), An = i * PI / 4.f;
		const FVector Dir = View.RotateVector(FRotator(Off * FMath::Sin(An), Off * FMath::Cos(An), 0.f).Vector());
		FIntVector Vx; FVector VH, VN; float VD = WebRange;
		const bool bV = W->Raycast(Eye, Dir, WebRange, Vx, VH, VN, VD);
		FHitResult H;
		const bool bA = GetWorld()->LineTraceSingleByChannel(H, Eye, Eye + Dir * (bV ? VD : WebRange), ECC_Visibility, Q) && H.GetActor() && !H.GetActor()->IsA<AEyeVoxelWorld>();
		if (bA) { Hit = H.ImpactPoint; N = H.ImpactNormal; On = H.GetActor(); bHit = true; }
		else if (bV) { Hit = VH; N = VN; bHit = true; }
	}
	if (!bHit) { return false; }
	bGrapple = true;
	GrapplePt = Hit;
	GrappleOn = On;
	if (On) { GrappleLocal = On->GetActorTransform().InverseTransformPosition(Hit); }
	GrappleT = GrappleStuck = 0.f;
	GrappleLen = FVector::Dist(Eye, Hit);
	GrappleFly = GrappleLen / WebSpeed;
	GrappleRope = GrappleLen;
	GrappleVel = Vel;
	UE_LOG(LogTemp, Display, TEXT("EyeMossa: rampino verso %s a %.0f cm"), On ? *On->GetName() : TEXT("un muro"), GrappleLen);
	// la tela si apre sul muro: 8 raggi e due giri, come una ragnatela
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && !On)
	{
		const FVector Nn = N.IsNearlyZero() ? -View.GetForwardVector() : N.GetSafeNormal();
		const FVector A = FVector::CrossProduct(Nn, FMath::Abs(Nn.Z) > 0.9f ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal();
		const FVector B = FVector::CrossProduct(Nn, A);
		const FVector C = Hit + Nn * 4.f;
		auto At = [&](int32 K, float R) { const float Ang = K * PI / 4.f; return C + (A * FMath::Cos(Ang) + B * FMath::Sin(Ang)) * R; };
		for (int32 K = 0; K < 8; ++K)
		{
			FX->Beam(C, At(K, 80.f), Silk, 0.8f, 3.6f);
			FX->Beam(At(K, 30.f), At(K + 1, 30.f), Silk, 0.6f, 3.6f);
			FX->Beam(At(K, 62.f), At(K + 1, 62.f), Silk, 0.6f, 3.6f);
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), GetActorLocation(), 0.9f, 1.5f, 2500.f); }
	return true;
}

void AEyeSurvivor::DropWeb(bool bLeap)
{
	if (!bGrapple) { return; }
	bGrapple = false;
	GrappleOn.Reset();
	GrappleSafe = Time + 2.5f;   // un ragno atterra morbido
	Vel = GrappleVel.GetClampedToMaxSize(3000.f);
	if (bLeap) { Vel.Z = FMath::Max(Vel.Z + 450.f, 750.f); }
}

void AEyeSurvivor::UpdateFactionJump(float Dt, bool bGround, bool bLocked, bool bDeck)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FVector Feet = GetActorLocation();
	const bool bCan = !bLocked && !bInWater && !bDeck && !bDead;
	SlamCD = FMath::Max(0.f, SlamCD - Dt);

	// ---------------- FNORD: IL RAMPINO ----------------
	if (Faction == 2 && In.bFactionKey && bCan)
	{
		if (!ThrowWeb())
		{
			if (bGrapple) { DropWeb(false); }
			else
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("empty"), 0.5f); }
				ShowMessage(TEXT("NIENTE A CUI AGGANCIARSI ENTRO 80 METRI"), 1.2f);
			}
		}
	}
	if (bGrapple && (Faction != 2 || !bCan)) { DropWeb(false); }
	if (bGrapple)
	{
		if (const AActor* On = GrappleOn.Get()) { GrapplePt = On->GetActorTransform().TransformPosition(GrappleLocal); }
		GrappleT += Dt;
		const FVector Chest = Feet + FVector(0.f, 0.f, 100.f);
		const FVector Hand = Camera->GetComponentLocation() + Camera->GetRightVector() * 18.f - FVector(0.f, 0.f, 22.f);
		if (GrappleT < GrappleFly)
		{
			// il filo e' ancora in volo: si vede la punta che corre
			WebLine(Hand, FMath::Lerp(Hand, GrapplePt, GrappleT / GrappleFly), 0.f, Dt);
			GrappleVel = Vel;
			FactionMove = 4;
		}
		else
		{
			const float Pull = GrappleT - GrappleFly;
			if (Pull - Dt <= 0.f)
			{
				// attaccato: lo strappo
				GrappleVel = Vel;
				if (bGround) { GrappleVel.Z = FMath::Max(GrappleVel.Z, 420.f); }
				Trauma = FMath::Max(Trauma, 0.15f);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("jump"), Feet, 0.8f, 0.6f, 2500.f); }
			}
			const FVector To = GrapplePt - Chest;
			const float L = To.Size();
			const FVector Dir = To / FMath::Max(L, 1.f);
			const bool bHang = In.bCrouch;
			// il filo: si accorcia sempre piu' svelto; con CTRL resta lungo cosi' e si dondola
			const float Want = bHang ? 0.f : FMath::Lerp(1100.f, 2900.f, FMath::Min(1.f, Pull / 0.55f));
			GrappleVel.Z -= (bHang ? 980.f : 420.f) * Dt;
			const FVector Fl = FRotator(0.f, Yaw, 0.f).Vector(), Rt = FRotationMatrix(FRotator(0.f, Yaw, 0.f)).GetUnitAxis(EAxis::Y);
			FVector Steer = Fl * In.Move.X + Rt * In.Move.Y;
			Steer -= Dir * FVector::DotProduct(Steer, Dir);   // solo di traverso al filo
			GrappleVel += Steer * (bHang ? 900.f : 1500.f) * Dt;
			const float Vin = FVector::DotProduct(GrappleVel, Dir);
			if (!bHang) { GrappleVel += Dir * (Want - Vin) * FMath::Min(1.f, Dt * 7.f); }
			else if (L >= GrappleRope - 5.f && Vin < 0.f) { GrappleVel -= Dir * Vin; }
			GrappleRope = bHang ? GrappleRope : FMath::Min(GrappleRope, L);
			if (!bHang) { GrappleVel = GrappleVel.GetClampedToMaxSize(3400.f); }
			Vel = GrappleVel;
			FactionMove = 4;
			WebLine(Hand, GrapplePt, bHang ? 1.f : FMath::Min(1.f, 0.4f + Pull * 4.f), Dt);
			GrappleStuck = (!bHang && Vel.Size() < 200.f && Pull > 0.3f) ? GrappleStuck + Dt : 0.f;
			if (In.bJumpPressed) { DropWeb(true); }
			else if (L < (GrappleOn.IsValid() ? 230.f : 150.f))
			{
				AActor* On = GrappleOn.Get();
				if (On && Cast<AEyeTerraEnemy>(On))
				{
					// il calcio in arrivo, e un rimbalzo all'indietro
					EyeImpact::FScope Blow(EyeImpact::Blunt, 1.4f, Dir);
					FPointDamageEvent Ev;
					Ev.Damage = 110.f;
					Ev.ShotDirection = Dir;
					Ev.HitInfo.ImpactPoint = GrapplePt;
					On->TakeDamage(Ev.Damage, Ev, GetController(), this);
					MarkHit(false);
					KickTime = 0.55f;
					Trauma = FMath::Max(Trauma, 0.4f);
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("land"), Feet, 1.f, 0.8f, 3000.f); }
					DropWeb(false);
					Vel = -Dir * 380.f + FVector(0.f, 0.f, 520.f);
				}
				else
				{
					// al muro: uno slancio in su, cosi' si passa l'orlo; se il muro continua, il ragno ci si arrampica
					DropWeb(false);
					Vel = FVector(Dir.X, Dir.Y, 0.f) * 320.f + FVector(0.f, 0.f, 760.f);
				}
			}
			else if (GrappleStuck > 0.35f) { DropWeb(true); }
			else if (Pull > (bHang ? 20.f : 7.f)) { DropWeb(false); }
		}
	}

	// ---------------- SEGUACI: LO SCHIANTO ----------------
	const float Up = Feet.Z - W->GroundNear(Feet, 10.f);
	if (Faction == 0 && bCan && !bDiving && !bSlamLeap)
	{
		if (In.bFactionKey)
		{
			if (SlamCD > 0.f)
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("empty"), 0.5f); }
				ShowMessage(FString::Printf(TEXT("SCHIANTO PRONTO FRA %d SECONDI"), FMath::CeilToInt(SlamCD)), 1.f);
			}
			else
			{
				bSlamLeap = true;
				SlamT = 0.f;
				// da terra le ali ti lanciano su; gia' in alto basta un colpo d'ali
				Vel = FVector(Vel.X, Vel.Y, 0.f) * 0.6f + FRotator(0.f, Yaw, 0.f).Vector() * 350.f + FVector(0.f, 0.f, Up < 500.f ? 1750.f : 500.f);
				Trauma = FMath::Max(Trauma, 0.2f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
				{
					for (int32 i = 0; i < 10 && bGround; ++i) { const float A = i * 2.f * PI / 10.f; FX->Smoke(Feet + FVector(FMath::Cos(A), FMath::Sin(A), 0.1f) * 90.f, 1, 45.f, FLinearColor(0.4f, 0.36f, 0.32f), 1.1f, 30.f); }
				}
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("jump"), Feet, 1.f, 0.55f, 4000.f); }
			}
		}
		else if (!bGround && In.bCrouchPressed && AirTime > 0.2f && Up > 300.f)
		{
			bSlamLeap = true;
			SlamT = 10.f;   // CTRL in aria: subito giu'
		}
	}
	if (bSlamLeap)
	{
		SlamT += Dt;
		FactionMove = 6;
		if (!bCan || Faction != 0) { bSlamLeap = false; }
		else
		{
			// in cima un attimo fermi, con le ali aperte: si sceglie dove cadere
			if (Vel.Z < 260.f && SlamT < 5.f) { Vel.Z = FMath::Max(Vel.Z, 0.f); Vel.X *= FMath::Exp(-5.f * Dt); Vel.Y *= FMath::Exp(-5.f * Dt); SlamT += Dt * 2.f; }
			if (SlamT > 0.95f)
			{
				bSlamLeap = false;
				bDiving = true;
				SlamT = 0.f;
				SlamTop = Feet.Z;
				FIntVector Vx; FVector Hit, N; float D = 0.f;
				FVector Aim = Camera->GetForwardVector();
				if (W->Raycast(Camera->GetComponentLocation(), Aim, 7000.f, Vx, Hit, N, D)) { Aim = (Hit - Feet).GetSafeNormal(); }
				// mai piu' piatto di 35 gradi: e' uno schianto, non un volo
				const FVector Flat = FVector(Aim.X, Aim.Y, 0.f).GetClampedToMaxSize(0.82f);
				SlamDir = FVector(Flat.X, Flat.Y, -FMath::Sqrt(FMath::Max(0.05f, 1.f - Flat.SizeSquared())));
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), Feet, 1.f, 0.5f, 4000.f); }
			}
		}
	}
	if (bDiving)
	{
		SlamT += Dt;
		Vel = SlamDir * FMath::Lerp(1600.f, 5000.f, FMath::Min(1.f, SlamT / 0.35f));
		FactionMove = 5;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			// l'aria che si strappa intorno
			const FVector V = FMath::VRand();
			const FVector At = Feet + FVector(0.f, 0.f, 100.f) + (V - SlamDir * FVector::DotProduct(V, SlamDir)).GetSafeNormal() * 110.f + SlamDir * 320.f;
			FX->Beam(At, At - SlamDir * 260.f, FLinearColor(0.75f, 0.72f, 0.7f), 0.7f, 0.07f);
		}
		if (bInWater || bDead || bLocked || bDeck || SlamT > 4.f) { bDiving = false; }
		else if (bGround) { SlamLand(Feet); }   // parte gia' appoggiato
	}
}

void AEyeSurvivor::SlamLand(const FVector& At)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	bDiving = false;
	SlamCD = 5.f;
	// da piu' in alto, piu' forte: 3 m = poco, 25 m = tutto
	const float Power = FMath::Clamp((SlamTop - At.Z - 300.f) / 2200.f, 0.f, 1.f);
	bPoundShield = true;
	{
		EyeImpact::FScope Blow(EyeImpact::Blast, 1.3f + Power, FVector::UpVector);
		if (W) { W->Detonate(At, 340.f + 260.f * Power, 170.f + 170.f * Power, this); }
	}
	bPoundShield = false;
	LandDipVel -= 160.f + 90.f * Power;
	SlamFx(At, Power);
	UE_LOG(LogTemp, Display, TEXT("EyeMossa: schianto da %.0f cm, forza %.2f"), SlamTop - At.Z, Power);
}

void AEyeSurvivor::SlamFx(const FVector& At, float Power)
{
	Shake(this, At, 0.45f + 0.35f * Power, 3500.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		// l'onda d'urto: un anello di polvere e sassi che corre via, e le crepe di brace
		const int32 N = 22;
		for (int32 i = 0; i < N; ++i)
		{
			const float A = i * 2.f * PI / N + FMath::FRand() * 0.15f;
			const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
			const float R = 230.f + 220.f * Power;
			FX->Smoke(At + D * R + FVector(0, 0, 25.f), 1, 70.f + 50.f * Power, FLinearColor(0.34f, 0.3f, 0.27f), 1.6f, 45.f);
			if (i % 2 == 0) { FX->Debris(At + D * 120.f + FVector(0, 0, 30.f), FLinearColor(0.2f, 0.18f, 0.16f), 2, D * (650.f + 500.f * Power) + FVector(0, 0, 420.f), 160.f, 13.f); }
			if (i % 3 == 0) { FX->Beam(At + D * 60.f + FVector(0, 0, 8.f), At + D * (R * 1.5f) + FVector(0, 0, 8.f), FLinearColor(1.f, 0.25f, 0.1f), 2.2f, 0.35f); }
		}
		FX->Flash(At + FVector(0, 0, 60.f), FLinearColor(1.f, 0.4f, 0.2f), 20.f + 20.f * Power, 1800.f, 0.18f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), At, 0.9f, 0.7f, 12000.f); }
}
