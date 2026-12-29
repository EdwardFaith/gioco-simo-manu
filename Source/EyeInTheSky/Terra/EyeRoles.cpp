// EYE IN THE SKY - (Claude di Simo) I RUOLI DEI SOLDATI (GAME-LOOP.md, punto 13): da vicino si capisce chi hai davanti e dove fa male.
//
//  - SCUDO (i pesanti): una lastra davanti ferma i proiettili. Punti deboli: i piedi, i fianchi, la schiena; le esplosioni la sfasciano.
//  - MEDICO (uno per squadra): cura i suoi e rialza i feriti. Punto debole: lo zaino sulla schiena, che scoppia.
//  - UFFICIALE: chi gli sta vicino spara piu' in fretta. Se cade, i suoi scappano per qualche secondo.
//  - CECCHINO: prima di sparare si vede il filo del mirino (chi ospita) e il luccichio (tutti).
// Il ruolo lo da' la folla (AEyeHorde::Promote) e vale per tutte le parti, anche la tua. Lo decide chi ospita (SoldierRole, replicato);
// l'equipaggiamento sono cubetti e si rompe. Il nome del ruolo si legge solo guardandolo; la prima volta lo spiega la radio.
// Prova: -nomenu -EyeRuoliTest
#include "Terra/EyeTerraEnemy.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeLiveFront.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	constexpr float ShieldFull = 260.f, HealRange = 900.f, OrderRange = 1500.f, PanicFor = 3.5f;
	const FLinearColor HealGreen(0.15f, 1.f, 0.35f), OfficerGold(1.f, 0.7f, 0.15f);
	const TCHAR* RoleNames[AEyeTerraEnemy::RoleNum] = { TEXT(""), TEXT("SCUDO"), TEXT("MEDICO"), TEXT("UFFICIALE"), TEXT("CECCHINO") };
	const TCHAR* RoleWeak[AEyeTerraEnemy::RoleNum] = { TEXT(""), TEXT("COLPISCI I PIEDI O LA SCHIENA"), TEXT("COLPISCI LO ZAINO"), TEXT("SE CADE, I SUOI SCAPPANO"), TEXT("NON STARE FERMO") };
	FLinearColor SideTint(int32 F) { return F == 0 ? FLinearColor(0.42f, 0.03f, 0.03f) : F == 1 ? FLinearColor(0.7f, 0.6f, 0.38f) : F == 2 ? FLinearColor(0.1f, 0.3f, 0.06f) : FLinearColor(0.3f, 0.17f, 0.08f); }
	FVector ChestOf(const AActor* A)
	{
		if (const AEyeSurvivor* P = Cast<AEyeSurvivor>(A)) { return P->GetEye() - FVector(0.f, 0.f, 45.f); }
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A)) { return E->GetCenter(); }
		return A->GetActorLocation();
	}
	FLinearColor SideLight(int32 F) { return F == 0 ? FLinearColor(1.f, 0.1f, 0.05f) : F == 1 ? FLinearColor(1.f, 0.8f, 0.3f) : F == 2 ? FLinearColor(0.4f, 1.f, 0.15f) : FLinearColor(1.f, 0.5f, 0.15f); }
}

const TCHAR* AEyeTerraEnemy::RoleName() const { return RoleNames[FMath::Min<int32>(SoldierRole, RoleNum - 1)]; }

void AEyeTerraEnemy::SetSoldierRole(uint8 InRole)
{
	SoldierRole = InRole < RoleNum ? InRole : (uint8)RoleNone;
}

/** Quello che ha addosso: cubetti veri, sul corpo. */
void AEyeTerraEnemy::BuildGear()
{
	GearShown = SoldierRole;
	if (RoleGear) { RoleGear->DestroyComponent(); RoleGear = nullptr; }
	if (SoldierRole == RoleNone || SoldierRole == RoleSniper || !IsHuman() || !Body) { return; }
	const int32 F = GetSoldierFaction();
	const FLinearColor Tint = SideTint(F), Light = SideLight(F), Steel(0.13f, 0.13f, 0.14f);
	RoleGear = EyeBlocks::NewMesh(this, Body, SoldierRole == RoleShield ? 5.f : 4.f, false);
	if (!RoleGear) { return; }
	UEyeBlockMesh* M = RoleGear;
	if (SoldierRole == RoleShield)
	{
		ShieldHP = ShieldFull;
		EyeBlocks::FillBox(M, FVector(68.f, 0.f, 108.f), FVector(8.f, 74.f, 126.f), Tint, 0.f, 0);
		for (const float s : { -1.f, 1.f })
		{
			EyeBlocks::FillBox(M, FVector(62.f, s * 42.f, 106.f), FVector(8.f, 14.f, 112.f), Tint * 0.7f, 0.f, 0);
			EyeBlocks::FillBox(M, FVector(73.f, s * 33.f, 108.f), FVector(4.f, 6.f, 118.f), Steel, 0.f, 0);
		}
		EyeBlocks::FillBox(M, FVector(74.f, 0.f, 48.f), FVector(4.f, 74.f, 8.f), Steel, 0.f, 0);
		EyeBlocks::FillBox(M, FVector(74.f, 0.f, 168.f), FVector(4.f, 74.f, 8.f), Steel, 0.f, 0);
		EyeBlocks::FillBox(M, FVector(74.f, 0.f, 146.f), FVector(4.f, 44.f, 8.f), Light, 6.f, 0);   // la feritoia accesa
		EyeBlocks::FillBox(M, FVector(74.f, 0.f, 100.f), FVector(4.f, 22.f, 22.f), Light * 0.6f, 1.5f, 0);
	}
	else if (SoldierRole == RoleMedic)
	{
		const FLinearColor White(0.82f, 0.82f, 0.8f);
		EyeBlocks::FillBox(M, FVector(-36.f, 0.f, 132.f), FVector(24.f, 44.f, 52.f), White, 0.f, 0);
		EyeBlocks::FillBox(M, FVector(-50.f, 0.f, 132.f), FVector(4.f, 8.f, 28.f), HealGreen, 3.f, 0);
		EyeBlocks::FillBox(M, FVector(-50.f, 0.f, 132.f), FVector(4.f, 28.f, 8.f), HealGreen, 3.f, 0);
		EyeBlocks::FillBox(M, FVector(-36.f, 16.f, 186.f), FVector(4.f, 4.f, 56.f), Steel, 0.f, 0);        // l'antenna con la croce: si vede anche da davanti
		// (Claude di Manu) una targa vera: piastra scura e la croce accesa sottile, davanti e dietro (da vicino era un blocco verde grosso come la testa)
		EyeBlocks::FillBox(M, FVector(-36.f, 16.f, 226.f), FVector(4.f, 28.f, 28.f), Steel * 0.35f, 0.f, 0);
		for (const float s : { -4.f, 4.f })
		{
			EyeBlocks::FillBox(M, FVector(-36.f + s, 16.f, 226.f), FVector(4.f, 4.f, 20.f), HealGreen, 3.f, 0);
			EyeBlocks::FillBox(M, FVector(-36.f + s, 16.f, 226.f), FVector(4.f, 20.f, 4.f), HealGreen, 3.f, 0);
		}
	}
	else if (SoldierRole == RoleOfficer)
	{
		EyeBlocks::FillBox(M, FVector(-30.f, 0.f, 178.f), FVector(4.f, 4.f, 120.f), Steel, 0.f, 0);
		EyeBlocks::FillBox(M, FVector(-30.f, 22.f, 214.f), FVector(4.f, 40.f, 40.f), Tint, 0.4f, 0);
		EyeBlocks::FillBox(M, FVector(-33.f, 22.f, 214.f), FVector(4.f, 16.f, 16.f), OfficerGold, 5.f, 0);
		EyeBlocks::FillBox(M, FVector(-27.f, 22.f, 214.f), FVector(4.f, 16.f, 16.f), OfficerGold, 5.f, 0);
		EyeBlocks::FillBox(M, FVector(-30.f, 0.f, 242.f), FVector(12.f, 12.f, 12.f), OfficerGold, 5.f, 0);
	}
	M->Rebuild();
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEyeTerraEnemy::BreakGear(const FLinearColor& Color)
{
	if (!RoleGear) { return; }
	const FVector At = RoleGear->GetComponentTransform().TransformPosition(SoldierRole == RoleShield ? FVector(65.f, 0.f, 105.f) : FVector(-36.f, 0.f, 135.f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Debris(At, Color, 22, FVector(0.f, 0.f, 220.f), 420.f, 11.f);
		FX->Sparks(At, FVector::UpVector, 16, FLinearColor(1.f, 0.75f, 0.35f), 900.f);
	}
	if (UEyeSfx* X = UEyeSfx::Get(this)) { X->Play(TEXT("metal_break"), At, 1.f, 0.85f, 6000.f); }
	RoleGear->DestroyComponent();
	RoleGear = nullptr;
}

/** Il colpo arriva all'equipaggiamento? Vero = fermato (Damage puo' cambiare se passa). */
bool AEyeTerraEnemy::RoleBlocks(float& Damage, const FVector& Point, const FVector& Dir, bool bExplosive)
{
	if (bDead || !RoleGear) { return false; }
	const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
	const float Front = -FVector::DotProduct(Dir.GetSafeNormal2D(), Fw), High = Point.Z - GetActorLocation().Z;
	if (SoldierRole == RoleShield && ShieldHP > 0.f && DownTime <= 0.f)
	{
		const bool bFront = Front > 0.45f && (bExplosive || High > 42.f);   // sotto la lastra ci sono i piedi
		if (!bFront) { return false; }
		const uint8 By = EyeImpact::Now().Hit;
		ShieldHP -= Damage * (bExplosive || By == EyeImpact::Acid || By == EyeImpact::Spore ? 2.5f : 1.f);   // l'acido la scioglie
		const FVector At = bExplosive ? RoleGear->GetComponentTransform().TransformPosition(FVector(72.f, 0.f, 105.f)) : Point;
		RoleGear->Blast(At, FMath::Clamp(Damage * 0.16f, 5.f, 18.f), true);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, -Dir, 6, FLinearColor(1.f, 0.8f, 0.4f), 700.f); }
		if (UEyeSfx* X = UEyeSfx::Get(this)) { X->Play(TEXT("impact_metal"), At, 0.9f, FMath::FRandRange(0.9f, 1.1f), 4500.f); }
		if (ShieldHP <= 0.f)
		{
			BreakGear(SideTint(GetSoldierFaction()));
			SoldierRole = GearShown = RoleNone;
			DownTime = FMath::Max(DownTime, 1.6f);   // la lastra che salta lo butta a terra
			SetFall(Dir);
		}
		if (bExplosive) { Damage *= 0.35f; return false; }
		return true;
	}
	if (SoldierRole == RoleMedic && !bExplosive && Front < -0.35f && High > 95.f && High < 170.f)
	{
		// lo zaino scoppia
		const FVector At = RoleGear->GetComponentTransform().TransformPosition(FVector(-36.f, 0.f, 132.f));
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->LightShards(At, 26, HealGreen, 800.f);
			FX->Flash(At, HealGreen, 30000.f, 1200.f, 0.25f);
			FX->Smoke(At, 5, 110.f, FLinearColor(0.12f, 0.45f, 0.18f), 2.5f, 90.f);
		}
		BreakGear(FLinearColor(0.8f, 0.8f, 0.78f));
		SoldierRole = GearShown = RoleNone;
		Damage = FMath::Max(Damage * 3.f, 90.f);
	}
	return false;
}

/** Quando cade un ufficiale: i suoi, li' attorno, scappano (chi ospita). */
void AEyeTerraEnemy::OfficerDown()
{
	if (SoldierRole != RoleOfficer || !HasAuthority()) { return; }
	int32 N = 0;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->bDead || It->MateSlot >= 0 || It->Team != Team || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) > FMath::Square(OrderRange)) { continue; }
		It->PanicTime = PanicFor * FMath::FRandRange(0.7f, 1.2f);
		It->PanicFrom = GetActorLocation();
		++N;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeRuoli: cade un ufficiale, %d dei suoi scappano"), N);
}

/** Tutti i computer: l'equipaggiamento, la cura, gli ordini, il luccichio. */
void AEyeTerraEnemy::TickRole(float Dt)
{
	if (GearShown != SoldierRole)
	{
		// chi e' collegato vede solo il ruolo che cambia: lo scudo o lo zaino si sono rotti
		if (SoldierRole == RoleNone && RoleGear) { BreakGear(SideTint(GetSoldierFaction())); }
		BuildGear();
	}
	if (bDead)
	{
		if (RoleGear && DeadTime < 0.5f) { BreakGear(SoldierRole == RoleMedic ? FLinearColor(0.8f, 0.8f, 0.78f) : SideTint(GetSoldierFaction())); }
		return;
	}
	PanicTime = FMath::Max(0.f, PanicTime - Dt);
	Spurred = FMath::Max(0.f, Spurred - Dt);
	if (SoldierRole == RoleNone || DownTime > 0.f || IsWounded()) { return; }
	if (!HasAuthority() && SoldierRole == RoleSniper && !Net.BeamAim.IsZero() && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)   // chi e' entrato: il filo del mirino
	{
		SightT -= Dt;
		if (SightT <= 0.f)
		{
			SightT = 0.05f;
			static bool bSaid = false;
			if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("EyeRuoli: chi entra vede il filo di un cecchino")); }
			SightAt = SightAt.IsZero() || FVector::Dist(SightAt, FVector(Net.BeamAim)) > 900.f ? FVector(Net.BeamAim) : FMath::Lerp(SightAt, FVector(Net.BeamAim), 0.35f);
			if (AEyeTerraFX* Fx = AEyeTerraFX::Get(this)) { Fx->Beam(Parts[Weapon].Pivot->GetComponentTransform().TransformPosition(FVector(52.f, 0.f, 2.f)), SightAt, SideLight(GetSoldierFaction()), 1.1f, 0.07f); }
		}
	}
	RoleT -= Dt;
	if (RoleT > 0.f) { return; }
	RoleT = 0.6f;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (SoldierRole == RoleSniper && bAlerted && FX && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)
	{
		FX->Flash(Parts[Weapon].Pivot->GetComponentTransform().TransformPosition(FVector(30.f, 0.f, 10.f)), FLinearColor(1.f, 0.85f, 0.6f), 26000.f, 500.f, 0.14f);
	}
	if (!HasAuthority()) { return; }
	if (SoldierRole == RoleOfficer)
	{
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (*It != this && !It->bDead && It->Team == Team && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < FMath::Square(OrderRange)) { It->Spurred = 1.f; }
		}
	}
	else if (SoldierRole == RoleMedic)
	{
		// il piu' malconcio dei suoi, li' vicino; chi gioca per la stessa parte conta anche lui
		AEyeTerraEnemy* Best = nullptr;
		float Low = 0.92f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (*It == this || It->bDead || It->Team != Team || FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) > FMath::Square(HealRange)) { continue; }
			const float H = It->IsWounded() ? 0.f : It->Health / FMath::Max(1.f, It->StartHealth);
			if (H < Low) { Low = H; Best = *It; }
		}
		const FVector From = GetHeadLocation() - FVector(0.f, 0.f, 30.f);
		if (Best)
		{
			if (Best->IsWounded()) { if ((Best->CareTime += 0.6f) > 5.f) { Best->CareTime = 0.f; Best->Rescued(); } }
			else { Best->Health = FMath::Min(Best->StartHealth, Best->Health + Best->StartHealth * 0.05f); }
			if (FX) { FX->Beam(From, Best->GetCenter(), HealGreen, 3.f, 0.55f); }
		}
		else
		{
			TArray<AEyeSurvivor*> All;
			EyeNet::Survivors(this, All);
			for (AEyeSurvivor* P : All)
			{
				if (!P || P->IsDead() || P->IsRemoteCopy() || P->GetFaction() != GetSoldierFaction() || P->GetHealth() >= 99.f || FVector::DistSquared(P->GetActorLocation(), GetActorLocation()) > FMath::Square(HealRange)) { continue; }
				P->Heal(2.5f);
				if (FX) { FX->Beam(From, P->GetActorLocation(), HealGreen, 3.f, 0.55f); }
				break;
			}
		}
	}
}

/** Dopo aver pensato (chi ospita): cambia come si muove e quando spara. */
void AEyeTerraEnemy::RoleAfterThink(float Dt)
{
	Net.BeamAim = FVector::ZeroVector;
	if (HaltTime > 0.f || PinTime > 0.f)   // (Terra/EyeGunFeel) fulminato o inchiodato
	{
		WishSpeed *= HaltTime > 0.f ? 0.1f : 0.35f;
		if (HaltTime > 0.f) { BurstLeft = 0; FireTimer = FMath::Max(FireTimer, 0.25f); return; }
	}
	if (PanicTime > 0.f && !bCrawling)
	{
		WishDir = (GetActorLocation() - PanicFrom).GetSafeNormal2D();
		WishSpeed = 460.f;
		BurstLeft = 0;
		FireTimer = FMath::Max(FireTimer, 0.8f);
		return;
	}
	if (Spurred > 0.f && bAlerted && SoldierRole != RoleSniper) { FireTimer -= Dt * 0.45f; }
	AActor* T = Target.Get();
	if (SoldierRole == RoleShield && RoleGear)
	{
		WishSpeed = FMath::Min(WishSpeed, 230.f);
		if (T && bAlerted && FVector::Dist2D(T->GetActorLocation(), GetActorLocation()) > 750.f) { WishDir = (T->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(); WishSpeed = 200.f; }   // avanza piano, gli altri dietro
	}
	else if (SoldierRole == RoleSniper && T && ScopeTime > 0.15f && FireTimer < 1.3f && Weapon != INDEX_NONE && !Parts[Weapon].bDetached)
	{
		Net.BeamAim = ChestOf(T);
		SightT -= Dt;
		if (SightT <= 0.f)
		{
			SightT = 0.05f;
			const FVector From = Parts[Weapon].Pivot->GetComponentTransform().TransformPosition(FVector(52.f, 0.f, 2.f));
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Beam(From, ChestOf(T), SideLight(GetSoldierFaction()), 1.1f, 0.07f); }
		}
	}
}

// ----------------------------------------------------------------------
// Chi gioca: il nome del ruolo quando lo guardi, e la radio la prima volta
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawRoles(AEyeSurvivor* P)
{
	static uint8 Told = 0;   // una volta per partita aperta
	const FVector Eye = P->GetEye(), Fwd = P->GetView().Vector();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P);
	const AEyeTerraEnemy* Best = nullptr;
	float BestDot = 0.985f;
	for (TActorIterator<AEyeTerraEnemy> It(P->GetWorld()); It; ++It)
	{
		if (It->GetSoldierRole() == AEyeTerraEnemy::RoleNone || It->IsDead() || !It->IsHostileTo(P)) { continue; }
		const FVector To = It->GetCenter() - Eye;
		const float D = To.Size(), Dot = FVector::DotProduct(To / FMath::Max(1.f, D), Fwd);
		if (D > (It->GetSoldierRole() == AEyeTerraEnemy::RoleSniper ? 9000.f : 5000.f) || Dot < BestDot) { continue; }
		BestDot = Dot;
		Best = *It;
	}
	if (!Best || !W || !W->LineOfSight(Eye, Best->GetHeadLocation())) { return; }
	const int32 R = Best->GetSoldierRole();
	if (!(Told & (1 << R))) { Told |= 1 << R; EyeLiveFront::Tell(P, (EyeLiveFront::EEvent)(EyeLiveFront::SeeShield + R - 1)); }
	const FVector2D S(Project(Best->GetHeadLocation() + FVector(0.f, 0.f, 70.f)));
	const float Sz = 0.6f * U, NW = TextWidth(RoleNames[R], Sz), WW = TextWidth(RoleWeak[R], 0.44f * U), Wd = FMath::Max(NW, WW) + 16.f * U;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), S.X - Wd * 0.5f, S.Y - 44.f * U, Wd, 42.f * U);
	Text(RoleNames[R], S.X - NW * 0.5f, S.Y - 42.f * U, FLinearColor(1.f, 0.45f, 0.25f), Sz);
	Text(RoleWeak[R], S.X - WW * 0.5f, S.Y - 20.f * U, FLinearColor(0.9f, 0.88f, 0.8f), 0.44f * U);
}

// ----------------------------------------------------------------------
// La prova: -nomenu -EyeRuoliTest
// ----------------------------------------------------------------------
void AEyeTerraEnemy::RoleTest(AEyeSurvivor* Me, float Dt)
{
	static int32 Step = 0;
	static float T = 0.f, Hp = 0.f;
	static TWeakObjectPtr<AEyeTerraEnemy> E[5];
	static FVector Fw, Rt, Base;
	T += Dt;
	auto Next = [&]() { ++Step; T = 0.f; };
	auto At = [&](float t) { return T >= t && T - Dt < t; };
	auto Verdict = [](bool b, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeRuoliTest: %s %s"), b ? TEXT("OK") : TEXT("BLOCCATO"), What); };
	auto Snap = [Me](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeRuoli_%d_%s"), Me->GetFaction(), N), true, false); };
	auto LookAt = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Hit = [&](AEyeTerraEnemy* X, float Dmg, float Side, float High)   // Side 1 = da davanti
	{
		FPointDamageEvent Ev;
		const FVector F = FRotator(0.f, X->Yaw, 0.f).Vector();
		Ev.Damage = Dmg;
		Ev.ShotDirection = -F * Side;
		Ev.HitInfo.ImpactPoint = X->GetActorLocation() + F * Side * 20.f + FVector(0.f, 0.f, High);
		Ev.HitInfo.Component = Cast<UPrimitiveComponent>(X->DebugTorso());
		X->TakeDamage(Dmg, Ev, nullptr, nullptr);
	};
	if (Me->GetNetMode() == NM_Client)
	{
		// in due: chi entra dice quello che vede
		static int32 Was = -1;
		int32 Now = 0;
		AActor* First = nullptr;
		for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It)
		{
			if (It->SoldierRole == RoleNone || It->bDead || FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) > 6000.f) { continue; }
			Now |= 1 << It->SoldierRole;
			if (It->SoldierRole != RoleSniper && !It->RoleGear) { Now |= 256; }   // ruolo senza equipaggiamento
			if (!First) { First = *It; }
		}
		if (First) { LookAt(First->GetActorLocation() + FVector(0.f, 0.f, 110.f)); }
		if (Now != Was) { UE_LOG(LogTemp, Display, TEXT("EyeRuoliTest: OSPITE vede scudo %d, medico %d, ufficiale %d, cecchino %d, senza equipaggiamento %d"), (Now >> 1) & 1, (Now >> 2) & 1, (Now >> 3) & 1, (Now >> 4) & 1, (Now >> 8) & 1); if (Now) { Snap(*FString::Printf(TEXT("ospite_%d"), Now)); } Was = Now; }
		return;
	}
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
	if (!D) { return; }
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Me)) { Bot->SetActorHiddenInGame(true); }
	for (int32 i = 1; i < 4; ++i) { AEyeTerraEnemy* X = E[i].Get(); if (X && !X->bDead && i != 2 && X->StartHealth > 0.f) { X->Health = X->StartHealth; } }
	switch (Step)
	{
	case 0:
		if (EyeNet::IsNet(Me)) { TArray<AEyeSurvivor*> All; EyeNet::Survivors(Me, All); if (All.Num() < 2) { T = 0.f; break; } }
		if (T < (EyeNet::IsNet(Me) ? 14.f : 9.f)) { break; }
		Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector();
		Rt = FVector::CrossProduct(FVector::UpVector, Fw);
		Base = Me->GetActorLocation();
		for (int32 i = 0; i < 4; ++i)
		{
			E[i] = D->SpawnEnemy(i == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, Base + Fw * 620.f + Rt * (i * 190.f - 285.f) + FVector(0.f, 0.f, 20.f));
			if (!E[i].IsValid()) { continue; }
			E[i]->MakeSoldier((Me->GetFaction() + (FParse::Param(FCommandLine::Get(), TEXT("EyeRuoliAmici")) ? 0 : 2)) % 3, false);
			E[i]->SetMarksman(i == 3);
			E[i]->SetSoldierRole((uint8)(i + 1));
		}
		Next();
		break;
	case 1:   // in posa: guardano chi gioca
		for (const auto& X : E) { if (X.IsValid()) { X->Yaw = (-Fw).Rotation().Yaw + (T > 1.6f && T < 2.1f ? 180.f : 0.f); X->Vel = FVector::ZeroVector; X->DownTime = 0.f; X->FireTimer = 5.f; X->BurstLeft = 0; } }
		LookAt(Base + Fw * 620.f + FVector(0.f, 0.f, 60.f));
		if (At(1.5f)) { Snap(TEXT("1_insieme")); }
		if (At(2.f)) { Snap(TEXT("1_schiena")); }
		if (At(2.2f))
		{
			AEyeTerraEnemy* X = E[0].Get();
			if (!X) { Verdict(false, TEXT("lo scudo c'e'")); Next(); break; }
			Hp = X->Health; Hit(X, 40.f, 1.f, 110.f); Verdict(X->Health == Hp && X->ShieldHP < ShieldFull, TEXT("lo scudo ferma il colpo davanti"));
			Hit(X, 10.f, 1.f, 20.f); Verdict(X->Health < Hp, TEXT("ai piedi passa"));
			Hp = X->Health; Hit(X, 10.f, -1.f, 110.f); Verdict(X->Health < Hp, TEXT("alla schiena passa"));
			for (int32 k = 0; k < 12 && X->SoldierRole == RoleShield; ++k) { Hit(X, 40.f, 1.f, 110.f); }
			Verdict(!X->bDead && X->SoldierRole == RoleNone && !X->RoleGear, TEXT("lo scudo si rompe e lui cade"));
		}
		if (T > 2.6f) { Snap(TEXT("2_scudo_rotto")); if (E[2].IsValid()) { Hp = E[2]->Health = E[2]->StartHealth * 0.4f; } Next(); }
		break;
	case 2:   // il medico cura l'ufficiale; poi lo zaino
		for (const auto& X : E) { if (X.IsValid()) { X->FireTimer = 5.f; X->BurstLeft = 0; } }
		if (E[1].IsValid()) { LookAt(E[1]->GetCenter()); }
		if (At(1.6f)) { Snap(TEXT("3_medico")); }
		if (T > 3.f)
		{
			Verdict(E[2].IsValid() && E[2]->Health > Hp, TEXT("il medico cura"));
			if (E[1].IsValid()) { Hit(E[1].Get(), 15.f, -1.f, 130.f); Verdict(!E[1]->RoleGear, TEXT("lo zaino scoppia")); }
			Next();
		}
		break;
	case 3:   // cade l'ufficiale: il cecchino scappa
		if (At(1.f) && E[2].IsValid()) { Snap(TEXT("4_ufficiale")); Verdict(E[3].IsValid() && E[3]->Spurred > 0.f, TEXT("l'ufficiale sprona i suoi")); }
		if (At(1.4f) && E[2].IsValid()) { E[2]->Die(Fw, Me, 1); Verdict(E[3].IsValid() && E[3]->PanicTime > 0.f, TEXT("morto lui, gli altri scappano")); }
		if (E[3].IsValid()) { LookAt(E[3]->GetCenter()); }
		if (At(3.f)) { Snap(TEXT("5_fuga")); }
		if (T > 12.f) { Snap(TEXT("6_cecchino")); UE_LOG(LogTemp, Display, TEXT("EyeRuoliTest: FINE")); Next(); }
		break;
	default: if (At(1.5f) && !EyeNet::IsNet(Me)) { FPlatformMisc::RequestExit(false); } break;
	}
}
