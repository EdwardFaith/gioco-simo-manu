// EYE IN THE SKY - (Claude di Simo) gli attacchi di fazione: vedi EyeFactionShot.h
//   -EyeRitiTest [-EyeFz=1|2]: ogni attacco contro un muro spesso con un soldato dietro, poi i soldati delle due fazioni; foto Riti_...
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeClassKit.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraGen.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace EyeFactionShot
{
	FLinearColor ArmColor(uint8 Act)
	{
		static const FLinearColor Gd(1.f, 0.8f, 0.3f), Bg(0.4f, 1.f, 0.1f);
		static const FLinearColor C[NumAct] = { FLinearColor(1.f, 0.75f, 0.35f), FLinearColor(1.f, 0.6f, 0.25f), FLinearColor(1.f, 0.36f, 0.05f), FLinearColor(1.f, 0.55f, 0.15f),
			FLinearColor(0.75f, 0.85f, 1.f), FLinearColor(0.15f, 0.5f, 1.f), FLinearColor(1.f, 0.42f, 0.1f), FLinearColor(1.f, 0.62f, 0.12f), Gd, Gd, Gd, Gd, Gd, Gd, Gd, Gd, Gd, Bg, Bg, FLinearColor(0.92f, 0.95f, 0.88f), Bg, Bg, Bg, Bg, Bg, FLinearColor(1.f, 0.38f, 0.08f), FLinearColor(1.f, 0.72f, 0.3f) };
		return C[Act < NumAct ? Act : 0];
	}

	uint8 ArmBlow(uint8 Act)
	{
		static const uint8 B[NumAct] = { EyeImpact::Heavy, EyeImpact::Blunt, EyeImpact::Fire, EyeImpact::Shell, EyeImpact::Ion, EyeImpact::Rail, EyeImpact::Claw, EyeImpact::Beam,
			EyeImpact::Holy, EyeImpact::Beam, EyeImpact::Holy, EyeImpact::Blade, EyeImpact::Blade, EyeImpact::Blast, EyeImpact::Holy, EyeImpact::Holy, EyeImpact::Holy, EyeImpact::Claw, EyeImpact::Acid, EyeImpact::Thorn, EyeImpact::Blade, EyeImpact::Thorn, EyeImpact::Acid, EyeImpact::Swarm, EyeImpact::Acid, EyeImpact::Heavy, EyeImpact::Rifle };
		return B[Act < NumAct ? Act : 0];
	}

	const FAttack* Get(int32 Faction, int32 Slot, int32 Kind)
	{
		using namespace EyeShotFx;
		//  nome                          colpi/s  n  danno disp. auto  car. ric. rinc. buca  buco  veloc. pozza esplode zoom
		static const FAttack Holy[AEyeSurvivor::NumGuns] = {
			{ TEXT("DARDO DI LUCE"),        3.0f, 1, 100.f, 0.4f, false, 10, 1.1f, 3.0f, 300.f,  80.f, 0.f, 0.f,   0.f,  0.f, Halo,   TEXT("arm_dardo_sole") },
			{ TEXT("VENTAGLIO SACRO"),      1.3f, 7,  44.f, 6.0f, false,  6, 1.3f, 5.0f, 200.f,  70.f, 0.f, 0.f,   0.f,  0.f, Pulse,  TEXT("arm_doppia_croce") },
			{ TEXT("ROSARIO"),              8.0f, 1,  30.f, 1.4f, true,  33, 1.5f, 1.1f, 200.f,  62.f, 0.f, 0.f,   0.f,  0.f, Pulse,  TEXT("arm_lacrima") },
			{ TEXT("MANI SACRE"),           2.4f, 1,  75.f, 0.0f, false,  0, 0.0f, 0.0f,   0.f,   0.f, 0.f, 0.f,   0.f,  0.f, Halo,   TEXT("swing") },
			{ TEXT("RAGGIO DEL GIUDIZIO"),  0.8f, 1, 260.f, 0.1f, false,  4, 1.8f, 7.0f, 1200.f, 110.f, 0.f, 0.f,  0.f, 34.f, Rail,   TEXT("arm_occhio_giudizio") },
			{ TEXT("SALMO ARDENTE"),        6.0f, 1,  38.f, 0.6f, true,  28, 1.6f, 0.8f, 400.f,  75.f, 0.f, 0.f,   0.f,  0.f, Laser,  TEXT("arm_raggi") },
			{ TEXT("SOLE CADENTE"),         0.7f, 1, 320.f, 0.4f, false,  2, 2.2f, 8.0f,   0.f,   0.f, 0.f, 0.f, 420.f,  0.f, Plasma, TEXT("arm_sole_tascabile") },
			{ TEXT("DOPPIA BENEDIZIONE"),   1.6f, 2, 105.f, 1.2f, false,  6, 1.3f, 4.5f, 300.f,  85.f, 0.f, 0.f,   0.f,  0.f, Halo,   TEXT("arm_aureola") } };
		static const FAttack Bug[AEyeSurvivor::NumGuns] = {
			{ TEXT("SPUTO"),                2.6f, 1,  95.f, 0.5f, false,  8, 1.1f, 2.5f, 0.f, 0.f, 5200.f, 115.f,  0.f,  0.f, Acid,   TEXT("arm_sputa_acido") },
			{ TEXT("SPRUZZO"),              1.3f, 8,  36.f, 7.0f, false,  5, 1.4f, 5.0f, 0.f, 0.f, 3600.f,  80.f,  0.f,  0.f, Acid,   TEXT("arm_spore") },
			{ TEXT("GETTO"),                9.0f, 1,  26.f, 1.6f, true,  40, 1.6f, 0.9f, 0.f, 0.f, 4600.f,  70.f,  0.f,  0.f, Acid,   TEXT("arm_sputa_acido") },
			{ TEXT("FALCI"),                2.4f, 1,  90.f, 0.0f, false,  0, 0.0f, 0.0f, 0.f, 0.f,    0.f,   0.f,  0.f,  0.f, Thorn,  TEXT("swing") },
			{ TEXT("SPUTO LUNGO"),          0.8f, 1, 240.f, 0.1f, false,  4, 1.8f, 6.0f, 0.f, 0.f, 12000.f, 140.f, 0.f, 34.f, Acid,   TEXT("arm_spina_nido") },
			{ TEXT("BAVA CORROSIVA"),       4.0f, 1,  34.f, 1.0f, true,  16, 1.6f, 1.5f, 0.f, 0.f, 3000.f, 190.f,  0.f,  0.f, Acid,   TEXT("arm_spore") },
			{ TEXT("BOLLA ACIDA"),          0.6f, 1, 180.f, 0.4f, false,  3, 2.2f, 7.0f, 0.f, 0.f, 2800.f, 400.f,  0.f,  0.f, Acid,   TEXT("arm_uovo") },
			{ TEXT("DOPPIO SPUTO"),         1.6f, 2, 105.f, 1.6f, false,  6, 1.3f, 4.0f, 0.f, 0.f, 5000.f, 125.f,  0.f,  0.f, Acid,   TEXT("arm_mozze_nido") } };
		// LE NOVE CLASSI: tre armi ciascuna (decise da Simo il 27/12/2026). Quelle che volano stanno in Terra/EyeClassKit.cpp, i colpi dritti in EyeRobotArms.cpp
		static const FAttack Arm[9][3] = {
			// SEGUACI: Fonditore, Artigliere, Falconiere
			{ { TEXT("MAGLIO"),        1.8f, 1, 240.f, 0.0f, false,  1, 0.0f, 2.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Bullet, TEXT("land"),        Hammer },
			  { TEXT("RIVETTATRICE"),  7.0f, 1,  34.f, 1.1f, true,  28, 1.5f, 1.4f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Bullet, TEXT("arm_pesante"),   Rivet },
			  { TEXT("COLATA"),       13.0f, 1,  24.f, 3.0f, true,  80, 1.8f, 0.2f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Fire,   TEXT("arm_drago"), Pour } },
			{ { TEXT("OBICE"),         1.1f, 1, 260.f, 0.3f, false,  4, 2.4f, 8.0f, 0.f, 0.f, 4200.f, 0.f, 400.f,  0.f, Bullet, TEXT("arm_mortaio"), Lob },
			  { TEXT("ROTANTE"),      18.0f, 1,  20.f, 2.4f, true, 130, 2.6f, 0.5f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Bullet, TEXT("arm_gatling"),   Gatling },
			  { TEXT("CONTRACCOLPO"),  1.3f, 1, 110.f, 0.0f, false,  2, 1.6f, 7.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Pulse,  TEXT("arm_bordata"), Push } },
			{ { TEXT("IMPULSO"),       2.2f, 1, 150.f, 0.1f, false,  9, 1.4f, 3.0f, 160.f, 45.f,    0.f, 0.f,   0.f, 34.f, Rail,   TEXT("arm_precisione_raggi"),   Tag },
			  { TEXT("ARTIGLIO A RAZZO"), 1.3f, 1, 110.f, 0.0f, false, 2, 1.5f, 4.0f, 0.f, 0.f,   0.f, 0.f,   0.f,  0.f, Bolt,   TEXT("arm_balestra"), Claw },
			  { TEXT("FASCIO"),       12.0f, 1,  24.f, 0.0f, true,  60, 1.6f, 0.2f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Laser,  TEXT("arm_raggio_continuo"), Mend } },
			// FEDELI: Giudice, Arcangelo, Cantore
			{ { TEXT("LANCIA"),        2.0f, 1, 300.f, 0.0f, false,  1, 2.6f, 6.0f, 300.f, 75.f, 0.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_doppia_croce"), LanceThrow },
			  { TEXT("BILANCIA"),     12.0f, 1,  20.f, 0.0f, true,  70, 1.6f, 0.2f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Laser,  TEXT("arm_raggi"), Scale },
			  { TEXT("CATENE"),        1.4f, 1,  80.f, 0.0f, false,  3, 2.0f, 2.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_dardo_sole"), Chains } },
			{ { TEXT("PIUME LAMA"),    6.0f, 1,  48.f, 0.5f, true,  26, 1.4f, 1.0f, 0.f, 0.f, 11000.f, 0.f,  0.f, 40.f, EyeShotFx::Halo, TEXT("arm_lacrima"), Feather },
			  { TEXT("AUREOLA TAGLIENTE"), 1.5f, 1, 190.f, 0.0f, false, 1, 4.0f, 4.0f, 0.f, 0.f, 0.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_aureola"), HaloBlade },
			  { TEXT("STELLA CADENTE"), 0.8f, 1, 400.f, 0.0f, false, 2, 3.4f, 2.0f, 0.f, 0.f,    0.f, 0.f, 500.f, 34.f, EyeShotFx::Halo, TEXT("arm_occhio_giudizio"), StarFall } },
			{ { TEXT("VOCE"),          2.6f, 1,  90.f, 0.0f, false, 14, 1.4f, 2.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_tromba"), Voice },
			  { TEXT("CAMPANA"),       1.6f, 1, 150.f, 0.0f, false,  3, 1.9f, 4.0f, 0.f, 0.f, 2300.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_doppia_croce"), Bell },
			  { TEXT("ORGANO"),        1.5f, 5,  50.f, 0.0f, false,  5, 1.8f, 3.0f, 0.f, 0.f, 2600.f, 0.f,   0.f,  0.f, EyeShotFx::Halo, TEXT("arm_sole_tascabile"), Organ } },
			// FNORD: Regina, Vedova, Parassita
			{ { TEXT("FALCI REALI"),   2.0f, 1, 140.f, 0.0f, true,   0, 0.0f, 0.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Thorn,  TEXT("swing"), Blades },
			  { TEXT("LARVE"),         1.6f, 2, 120.f, 0.0f, false,  4, 2.0f, 2.5f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Acid,   TEXT("arm_uovo"), LarvaRun },
			  { TEXT("AGO ACIDO"),     1.6f, 1, 290.f, 0.0f, false,  4, 1.7f, 5.0f, 500.f, 65.f,  0.f, 0.f,   0.f, 34.f, Acid,   TEXT("arm_spina_nido"), Needle } },
			{ { TEXT("DOPPIE FALCI"),  4.0f, 1,  80.f, 0.0f, true,   0, 0.0f, 0.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Thorn,  TEXT("swing"), Blades },
			  { TEXT("FILO TAGLIENTE"), 1.8f, 1, 260.f, 0.0f, false, 3, 2.4f, 1.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Thorn,  TEXT("arm_balestra"), Wire },
			  { TEXT("DARDO VELENOSO"), 1.5f, 1, 120.f, 0.0f, false, 6, 1.5f, 3.0f, 0.f, 0.f, 16000.f, 0.f,  0.f, 34.f, Thorn,  TEXT("arm_spina_nido"), Dart } },
			{ { TEXT("FALCE UNCINATA"), 2.4f, 1, 105.f, 0.0f, true,   0, 0.0f, 0.0f, 0.f, 0.f,    0.f, 0.f,   0.f,  0.f, Thorn,  TEXT("swing"), Blades },
			  { TEXT("BAVA ACIDA"),    4.0f, 1,  42.f, 1.0f, true,  18, 1.6f, 1.5f, 0.f, 0.f, 3300.f, 200.f, 0.f,  0.f, Acid,   TEXT("arm_spore"), Spit },
			  { TEXT("ZECCHE"),        2.4f, 1,  35.f, 0.8f, false,  6, 1.6f, 2.0f, 0.f, 0.f, 4200.f, 0.f,   0.f,  0.f, Swarm,  TEXT("arm_mozze_nido"), TickBug } } };
		if (Slot < 0 || Slot >= AEyeSurvivor::NumGuns) { return nullptr; }
		if (Kind >= 1 && Kind <= 3 && Faction >= 0 && Faction <= 2) { return Slot < 3 ? &Arm[Faction * 3 + Kind - 1][Slot] : nullptr; }
		return Faction == EyeFaction::Faithful ? &Holy[Slot] : (Faction == EyeFaction::Fnord ? &Bug[Slot] : nullptr);
	}

	FLinearColor Color(int32 Faction)
	{
		return Faction == EyeFaction::Faithful ? FLinearColor(1.f, 0.8f, 0.3f) : (Faction == EyeFaction::Fnord ? FLinearColor(0.4f, 1.f, 0.1f) : FLinearColor(1.f, 0.08f, 0.05f));
	}

	float Bore(AEyeVoxelWorld* W, const FVector& At, const FVector& Dir, float Max, float Radius)
	{
		if (!W) { return -1.f; }
		bool bWall = false;
		for (float D = 25.f; D <= Max + 25.f; D += 50.f)
		{
			const FVector P = At + Dir * D;
			if (!W->IsSolid(AEyeVoxelWorld::ToVoxel(P)))
			{
				if (bWall || D > 120.f) { return D; }
				continue;
			}
			bWall = true;
			W->Carve(P, Radius, false, 5);
			if (W->IsSolid(AEyeVoxelWorld::ToVoxel(P))) { return -1.f; }   // roccia che non si rompe, o una caserma con lo scudo
		}
		return -1.f;
	}

	/** Il contorno del buco resta acceso un attimo. */
	static void HotRim(AEyeTerraFX* FX, const FVector& At, const FVector& Dir, float R)
	{
		if (!FX) { return; }
		FVector X, Y;
		Dir.FindBestAxisVectors(X, Y);
		for (int32 i = 0; i < 14; ++i)
		{
			const float A = 2.f * PI * i / 14 + FMath::FRandRange(-0.15f, 0.15f);
			FEyeParticle P;
			P.Pos = At + (X * FMath::Cos(A) + Y * FMath::Sin(A)) * R * FMath::FRandRange(0.8f, 1.1f);
			P.Vel = -Dir * FMath::FRandRange(10.f, 60.f);
			P.Size = FVector(FMath::FRandRange(4.f, 9.f));
			P.Life = FMath::FRandRange(0.35f, 0.9f);
			P.Gravity = 0.f; P.Drag = 1.5f;
			P.Color = FLinearColor(1.f, 0.72f, 0.25f); P.Emissive = 9.f; P.Flags = EyeFX::Shrink;
			FX->Spawn(P, true);
		}
	}
}

// ----------------------------------------------------------------------
// I posti 1-8 diventano gli attacchi della fazione; tornando Seguaci si riprendono le armi di prima
// ----------------------------------------------------------------------
void AEyeSurvivor::TakeAttacks(int32 F)
{
	if (bRemote) { return; }
	const int32 Kd = KitKind();
	KitSeen = Kd;
	if (!EyeFactionShot::Get(F, 0, Kd))
	{
		if (bRites) { for (int32 i = 0; i < NumGuns; ++i) { Guns[i] = GunsKept[i]; } }
		bRites = false;
		DressRobot();
		return;
	}
	if (!bRites) { for (int32 i = 0; i < NumGuns; ++i) { GunsKept[i] = Guns[i]; } }
	bRites = true;
	for (int32 i = 0; i < NumGuns; ++i)
	{
		const EyeFactionShot::FAttack* Has = EyeFactionShot::Get(F, i, Kd);
		FEyeGun& G = Guns[i];
		if (!Has)
		{
			// le classi hanno tre armi: gli altri posti restano vuoti
			G.bOwned = G.bMelee = G.bRite = G.bAuto = G.bScope = false; G.Name = FString(); G.Ammo = G.Reserve = G.Mag = 0; G.Arsenal = -1; G.Explode = 0.f;
			continue;
		}
		const EyeFactionShot::FAttack& A = *Has;
		G.Name = A.Name; G.Rate = A.Rate; G.Pellets = A.Pellets; G.Damage = A.Damage; G.Spread = A.Spread; G.bAuto = A.bAuto;
		G.Mag = G.Ammo = A.Mag; G.Reserve = G.MaxReserve = 999; G.ReloadTime = A.Reload; G.Recoil = A.Recoil; G.Explode = A.Explode;
		G.BlockDamage = 0; G.bPump = G.bShellByShell = G.bScope = G.bGlow = G.bSilent = false; G.bRite = i != 3; G.bMelee = i == 3; G.bOwned = true;
		G.Arsenal = -1; G.Tracer = EyeFactionShot::Color(F); G.Sound = A.Sound; G.Reach = 290.f;
	}
	ReloadTimer = PumpTimer = 0.f;
	NextGun = -1; NeedleT = FireBuf = 0.f;
	if (Kd > 0)
	{
		for (int32 i = 0; i < 3; ++i) { Guns[i].ReloadTime *= 0.72f; GunAway[i] = 0.f; }   // (Claude di Simo) meno legnose: si ricarica piu' in fretta
		for (int32 i = 0; i < 3; ++i) { Guns[i].bMelee = EyeFactionShot::Get(F, i, Kd)->Act == EyeFactionShot::Blades; Guns[i].bRite = !Guns[i].bMelee; Guns[i].bScope = EyeFactionShot::Get(F, i, Kd)->Act == EyeFactionShot::Tag;   // l'Impulso ha il cannocchiale
			 Guns[i].BlockDamage = EyeFactionShot::Get(F, i, Kd)->Act >= EyeFactionShot::Rivet ? 1 : 2; Guns[i].Tracer = EyeFactionShot::ArmColor(EyeFactionShot::Get(F, i, Kd)->Act); }
	}
	Current = F == EyeFaction::Fnord && Kd <= 0 ? 3 : 0;   // gli Fnord partono con le falci
	DressRobot();
}

FVector AEyeSurvivor::RiteMuzzle() const
{
	const FVector Eye = Camera->GetComponentLocation(), Fwd = Camera->GetForwardVector();
	if (bScopeHid) { return Eye + Fwd * 90.f - Camera->GetUpVector() * 12.f; }   // dentro il cannocchiale il braccio non si vede
	if (IsRobot())
	{
		// dalla bocca dell'arma che ha in mano
		if (FVector Mz; !bThirdShown && Morph.Muzzle(Current, 0, Mz)) { return GunToView(Mz); }
		if (!bThirdShown && Guns[Current].Muzzle && Guns[Current].Model->IsVisible()) { return GunToView(Guns[Current].Muzzle->GetComponentLocation()); }
		return Eye + Fwd * 70.f + Camera->GetRightVector() * 22.f - Camera->GetUpVector() * 22.f;
	}
	if (Faction == EyeFaction::Fnord)
	{
		// (Claude di Manu) dalla punta delle due braccia davanti, una volta a destra e una a sinistra: si vede da dove esce
		const USceneComponent* Claw = Extra[RiteHand ? 0 : 1];
		if (!bThirdShown && Claw && Claw->IsVisible()) { return GunToView(Claw->GetComponentLocation()); }
		return Eye + Fwd * 60.f + Camera->GetRightVector() * (RiteHand ? 22.f : -22.f) - Camera->GetUpVector() * 24.f;
	}
	if (FVector Mz; !bThirdShown && Morph.Muzzle(Current, 0, Mz)) { return GunToView(Mz); }
	const float Side = RiteHand ? 1.f : -1.f;
	if (!bThirdShown && MeleeHand[RiteHand ? 3 : 1] && MeleeHand[RiteHand ? 3 : 1]->IsVisible()) { return GunToView(MeleeHand[RiteHand ? 3 : 1]->GetComponentLocation() + Fwd * 12.f); }
	return Eye + Fwd * 60.f + Camera->GetRightVector() * Side * 24.f - Camera->GetUpVector() * 20.f;
}

void AEyeSurvivor::CastPellet(const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& NetEnds, bool& bHit, bool& bKill)
{
	const EyeFactionShot::FAttack* Mine = EyeFactionShot::Get(Faction, Current, KitKind());
	if (!Mine) { return; }
	const EyeFactionShot::FAttack& A = *Mine;
	if (KitKind() > 0 && FEyeClassKit::Mine(A.Act)) { FEyeClassKit::Shoot(this, A, G, Muzzle, Eye, Dir, Pellet, NetEnds, bHit, bKill); return; }
	if (IsRobot()) { CastArm(G, Muzzle, Eye, Dir, Pellet, NetEnds, bHit, bKill); return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (Faction == EyeFaction::Fnord)
	{
		// L'ACIDO: parte dalla bocca e arriva dove guardi, ad arco
		FIntVector V; FVector H, N; float D = 9000.f;
		if (!W || !W->Raycast(Eye, Dir, 9000.f, V, H, N, D)) { D = 9000.f; }
		FHitResult PH;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeSpit), false, this);
		if (GetWorld()->LineTraceSingleByChannel(PH, Eye, Eye + Dir * D, ECC_Visibility, Q)) { D = FMath::Max(120.f, PH.Distance); }
		const FVector To = Eye + Dir * D - Muzzle;
		const float T = FMath::Min(To.Size() / A.Throw, 1.1f);
		FAcidBlob B;
		B.Pos = Muzzle;
		B.Vel = To.GetSafeNormal() * A.Throw + FVector(0.f, 0.f, 0.5f * EyeFactionShot::AcidGravity * T);
		B.Damage = A.Damage; B.Pool = A.Pool; B.bOnlyShow = false;
		if (Blobs.Num() > 60) { Blobs.RemoveAt(0); }
		Blobs.Add(B);
		NetEnds.Add(B.Vel);
		return;
	}
	// LA LUCE: colpisce, attraversa fino a tre corpi e buca i muri finche' ne ha la forza
	FVector From = Eye, End = Eye + Dir * 22000.f, N = -Dir;
	float Far = 22000.f, Left = A.Pierce;
	int32 Bodies = 0;
	bool bBarracks = false;
	TArray<AActor*> Skip;
	for (int32 k = 0; k < 12 && Far > 50.f; ++k)
	{
		AActor* Who = nullptr;
		const int32 What = StrikeRay(From, Dir, Far, G, false, Skip, End, N, bKill, Who);
		if (What == 0) { break; }
		if (What >= 2) { bHit = true; }
		if (FX) { EyeShotFx::Impact(FX, A.Kind, End, -Dir, G.Tracer, Pellet, G.Pellets); }
		if (What == 3 || G.Explode > 0.f) { break; }
		float Pass = 70.f;
		if (What == 2)
		{
			if (++Bodies >= 3) { break; }
			if (Who) { Skip.Add(Who); }
		}
		else
		{
			if (What == 4 && bBarracks) { break; }
			bBarracks |= What == 4;
			const float Thick = EyeFactionShot::Bore(W, End, Dir, Left, A.Hole);
			EyeFactionShot::HotRim(FX, End, Dir, A.Hole);
			if (Thick < 0.f) { break; }
			Left -= Thick; Pass = Thick;
			EyeFactionShot::HotRim(FX, End + Dir * Thick, -Dir, A.Hole);
			if (UEyeSfx* S = UEyeSfx::Get(this); S && Pellet == 0) { S->Play(TEXT("block_break"), End, 0.7f, FMath::FRandRange(1.1f, 1.3f), 4000.f); }
			if (Left < 40.f) { End += Dir * Thick; break; }
		}
		Far -= float(FVector::Dist(From, End)) + Pass;
		From = End + Dir * Pass;
		End = From + Dir * FMath::Max(0.f, Far);
	}
	if (FX) { EyeShotFx::Trail(FX, A.Kind, Muzzle, End, G.Tracer, Pellet, G.Pellets, 1.f / FMath::Max(G.Rate, 0.1f)); }
	if (G.Explode > 0.f && W) { W->Detonate(End - Dir * 30.f, G.Explode, G.Damage, this); }
	NetEnds.Add(End);
}

/** Gli altri vedono lo stesso attacco: i buchi e i danni arrivano gia' dal mondo. */
void AEyeSurvivor::RiteHeard(const FEyeNetShot& Shot)
{
	const bool bAcid = Shot.Gun == EyeFactionShot::NetAcid;
	const bool bArm = Shot.Gun == EyeFactionShot::NetArm;
	const EyeFactionShot::FAttack* A = EyeFactionShot::Get(bArm ? (int32)Faction : (bAcid ? 2 : 1), Shot.Arsenal, bArm ? FMath::Clamp(Pose.Visor & 15, 1, 3) : 0);
	if (!A) { return; }
	Avatar.Shot(0);
	if (bArm)
	{
		RiteHand = !RiteHand;
		if (FEyeClassKit::Mine(A->Act))
		{
			TArray<FVector> Far;
			for (const FVector_NetQuantize& E : Shot.Ends) { Far.Add(E); }
			FEyeClassKit::Heard(this, *A, Shot.Muzzle, Far);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(A->Sound, Shot.Muzzle, 1.f, FMath::FRandRange(0.95f, 1.05f), 20000.f); }
			return;
		}
		int32 k = 0;
		for (const FVector_NetQuantize& E : Shot.Ends)
		{
			if (A->Act == EyeFactionShot::Mend || A->Act == EyeFactionShot::Gatling) { GunHeat = FMath::Min(1.f, GunHeat + (A->Act == EyeFactionShot::Mend ? 0.09f : 0.03f)); }
			if (A->Act == EyeFactionShot::Spit)
			{
				FAcidBlob B;
				B.Pos = Shot.Muzzle; B.Vel = E; B.Pool = A->Pool; B.bOnlyShow = true;
				if (Blobs.Num() < 60) { Blobs.Add(B); }
			}
			else { ArmLook(*A, Shot.Muzzle, E, k); if (A->Act == EyeFactionShot::Rivet) { FEyeClassKit::PinRivet(this, nullptr, E, (E - FVector(Shot.Muzzle)).GetSafeNormal(), false); } }
			++k;
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(A->Sound, Shot.Muzzle, 1.f, FMath::FRandRange(0.95f, 1.05f), 20000.f); }
		return;
	}
	RiteHand = !RiteHand;
	const FVector Muzzle = Shot.Muzzle;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FLinearColor C = EyeFactionShot::Color(bAcid ? 2 : 1);
	int32 p = 0;
	for (const FVector_NetQuantize& E : Shot.Ends)
	{
		if (bAcid)
		{
			FAcidBlob B;
			B.Pos = Muzzle; B.Vel = E; B.Damage = 0.f; B.Pool = A->Pool; B.bOnlyShow = true;
			if (Blobs.Num() < 60) { Blobs.Add(B); }
		}
		else if (FX)
		{
			EyeShotFx::Trail(FX, A->Kind, Muzzle, E, C, p, Shot.Ends.Num(), 1.f / A->Rate);
			EyeShotFx::Impact(FX, A->Kind, E, (Muzzle - FVector(E)).GetSafeNormal(), C, p, Shot.Ends.Num());
		}
		++p;
	}
	if (FX && Shot.Ends.Num() > 0) { EyeShotFx::Muzzle(FX, A->Kind, Muzzle, bAcid ? FVector(Shot.Ends[0]).GetSafeNormal() : (FVector(Shot.Ends[0]) - Muzzle).GetSafeNormal(), C, 0.5f, Shot.Ends.Num()); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(A->Sound, Muzzle, 1.f, FMath::FRandRange(0.95f, 1.05f), 20000.f); }
}

void AEyeSurvivor::UpdateBlobs(float Dt)
{
	RiteKick[0] *= FMath::Exp(-7.f * Dt); RiteKick[1] *= FMath::Exp(-7.f * Dt);
	UpdateFpDrum(Dt); UpdateTags(Dt);
	if (Blobs.Num() == 0) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const TArray<AActor*> None;
	for (int32 i = Blobs.Num() - 1; i >= 0; --i)
	{
		FAcidBlob& B = Blobs[i];
		B.Life -= Dt;
		B.Vel.Z -= EyeFactionShot::AcidGravity * Dt;
		const FVector Step = B.Vel * Dt;
		const float Len = Step.Size();
		const FVector Dir = Step / FMath::Max(Len, 0.01f);
		FVector End = B.Pos + Step, N = FVector::UpVector;
		int32 What = 0;
		if (FVector Skin; AEyeWar::ShieldHit(this, B.Pos, End, Skin)) { What = 1; End = Skin; N = -Dir; }   // (Claude di Simo) lo scudo acceso vale anche per le classi
		else if (B.bOnlyShow)
		{
			FIntVector V; FVector H; float Hd = 0.f;
			FHitResult PH;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeSpit), false, this);
			if (W && W->Raycast(B.Pos, Dir, Len, V, H, N, Hd)) { What = 1; End = H; }
			else if (GetWorld()->LineTraceSingleByChannel(PH, B.Pos, End, ECC_Visibility, Q)) { What = 2; End = PH.ImpactPoint; }
		}
		else
		{
			FEyeGun G;
			G.Damage = B.Damage; G.BlockDamage = 2;
			EyeImpact::FScope Blow(B.Boom > 0.f ? EyeImpact::Shell : EyeImpact::Acid, EyeImpact::ForceFor(B.Damage, 1), Dir);
			AActor* Who = nullptr;
			bool bKill = false;
			What = StrikeRay(B.Pos, Dir, Len, G, false, None, End, N, bKill, Who);
			if (What >= 2)
			{
				HitMarker = 0.18f; bHitMarkerKill = bKill;
				HitFeel(EyeImpact::Now().Hit, B.Damage, bKill ? 2 : 0);
				if (bKill) { DiaryAdd(TEXT("Diario.Uccisioni")); AddPowerEnergy(10.f); }
			}
		}
		if (FX)
		{
			// la goccia e quello che perde per strada
			const float Sz = FMath::Clamp(B.Pool * 0.13f, 8.f, 34.f);
			FEyeParticle P;
			P.Pos = What ? End : B.Pos + Step * 0.5f;
			P.Rot = Dir.ToOrientationQuat();
			P.Size = FVector(FMath::Max(Sz * 1.8f, Len * 0.7f), Sz, Sz);
			P.Life = Dt * 1.6f; P.Gravity = 0.f;
			P.Color = FLinearColor(0.25f, 0.75f, 0.05f); P.Emissive = 1.3f;
			if (B.Boom > 0.f) { P.Size = FVector(34.f, 15.f, 15.f); P.Color = FLinearColor(0.12f, 0.11f, 0.1f); P.Emissive = 0.f; }
			const float Fresh = B.bOnlyShow ? 1.f : FMath::Clamp(float(FVector::Dist(P.Pos, Camera->GetComponentLocation())) / 700.f, 0.12f, 1.f);   // davanti agli occhi e' piccola
			P.Size *= Fresh;
			FX->Spawn(P, true);
			if (FMath::FRand() < Dt * 45.f)
			{
				if (B.Boom > 0.f) { P.Color = FLinearColor(1.f, 0.45f, 0.08f); P.Emissive = 5.f; }
				P.Pos = B.Pos; P.Vel = B.Vel * 0.25f + FMath::VRand() * 60.f; P.Size = FVector(Sz * FMath::FRandRange(0.15f, 0.35f) * Fresh); P.Life = 0.5f; P.Gravity = 700.f; P.Flags = EyeFX::Shrink;
				FX->Spawn(P, true);
			}
		}
		B.Pos = End;
		if (What && B.Boom > 0.f)
		{
			// la granata dell'obice (chi guarda e basta: lo scoppio arriva dal mondo)
			if (W && !B.bOnlyShow) { W->Detonate(End - Dir * 30.f, B.Boom, B.Damage, this); }
		}
		else if (What)
		{
			if (FX) { EyeShotFx::Impact(FX, EyeShotFx::Acid, End, What == 1 ? N : -Dir, EyeFactionShot::Color(2), 0, 1); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("hit_acido"), End, 0.8f, FMath::FRandRange(0.9f, 1.15f), 4000.f); }
			if (D)
			{
				// addosso a qualcuno: cola a terra sotto di lui
				FIntVector V; FVector H, Hn; float Hd = 0.f;
				if (What >= 2 && W && W->Raycast(End, FVector(0.f, 0.f, -1.f), 350.f, V, H, Hn, Hd)) { End = H; N = Hn; }
				D->SpillAcid(End, N.IsNearlyZero() ? FVector::UpVector : N, B.Pool, B.Damage * 0.3f, this, 2, B.bOnlyShow);
			}
		}
		if (What || B.Life <= 0.f) { Blobs.RemoveAtSwap(i); }
	}
}

/** Le due mani dei Fedeli: aperte e pronte, spingono avanti lanciando, si uniscono in preghiera per ricaricare. */
void AEyeSurvivor::RitePose(int32 s, FVector& At, FRotator& Rot) const
{
	const float T = GetWorld()->GetTimeSeconds(), Side = s ? 1.f : -1.f, K = RiteKick[s];
	const bool bLow = Current == 3;
	const float Walk = FMath::Sin(BobPhase + s * PI) * BobAmount;
	// (Claude di Manu) piu' in alto e piu' vicine: si devono vedere sempre tutte e due
	At = FVector(33.f + 1.4f * Walk, Side * (14.5f + 0.4f * FMath::Sin(T * 0.9f + s)), (bLow ? -18.f : -11.5f) + 0.5f * FMath::Sin(T * 1.5f + s * 1.3f) - FMath::Abs(Walk) * 0.8f);
	Rot = FRotator(bLow ? 18.f : 44.f + 2.f * FMath::Sin(T * 1.2f + s * 2.f), -Side * 10.f, Side * 14.f);
	At += FVector(15.f, -Side * 5.f, 6.f) * K;
	Rot.Pitch += 26.f * K;
	if (s == 1 && Morph.IsOn() && Current < 3)
	{
		// (Claude di Simo) la destra porta l'arma: distesa in avanti, piu' di lato, e la spinge quando colpisce
		At = FVector(35.f + 1.4f * Walk + 9.f * K, 17.f + 0.4f * FMath::Sin(T * 0.9f), -17.f + 0.5f * FMath::Sin(T * 1.5f) - FMath::Abs(Walk) * 0.8f + 2.f * K);
		Rot = FRotator(7.f + 1.5f * FMath::Sin(T * 1.2f) - 9.f * K, -6.f, 5.f * FMath::Sin(T * 0.7f));
		const float B = Morph.Busy(); At += FVector(-3.f, -3.f, 3.f) * B; Rot.Pitch += 16.f * B;
	}
	At += FVector(6.f, -Side * 5.f, 2.f) * AimAlpha;
	if (ReloadTimer > 0.f)
	{
		const float Pray = FMath::Sin(PI * FMath::Clamp(1.f - ReloadTimer / FMath::Max(0.1f, Guns[Current].ReloadTime), 0.f, 1.f));
		const float P = FMath::Min(1.f, Pray * 1.7f);
		At = FMath::Lerp(At, FVector(33.f, Side * 2.8f, -11.f), P);
		Rot = FMath::Lerp(Rot, FRotator(66.f, 0.f, Side * 78.f), P);
	}
	At.Y += SwayLag.X * 0.7f; At.Z += SwayLag.Y * 0.7f - LandDip * 0.08f;
}

// ----------------------------------------------------------------------
// I SOLDATI e le pozze d'acido (in AEyeTerraDirector: valgono per tutti)
// ----------------------------------------------------------------------
void AEyeTerraDirector::FireRite(const FVector& From, const FVector& At, int32 Side, float Damage, AActor* Shooter, float SpreadDeg, int32 Faction)
{
	const FVector To = At - From;
	const float Dist = To.Size();
	const float Speed = Side == EyeFaction::Fnord ? FMath::Clamp(Dist * 1.1f, 2600.f, 5200.f) : 6500.f;
	FVector Vel = FMath::VRandCone(To.GetSafeNormal(), FMath::DegreesToRadians(SpreadDeg)) * Speed;
	if (Side == EyeFaction::Fnord) { Vel.Z += 0.5f * EyeFactionShot::AcidGravity * Dist / Speed; }
	FireBullet(From, Vel, Damage, Shooter, EyeFactionShot::Color(Side), 0.f, Faction, Side == EyeFaction::Fnord ? 2 : 1);
}

void AEyeTerraDirector::SpillAcid(const FVector& At, const FVector& N, float R, float Damage, AActor* By, int32 Faction, bool bOnlyShow)
{
	// tante gocce vicine fanno una pozza sola, un po' piu' grande
	for (FEyeAcidPool& P : Pools)
	{
		if (P.bOnlyShow == bOnlyShow && P.Faction == Faction && FVector::DistSquared(P.Pos, At) < FMath::Square(FMath::Max(P.R, R) * 0.7f))
		{
			P.R = FMath::Min(FMath::Max(P.R, R) * 1.06f, 420.f);
			P.Life = FMath::Max(P.Life, 2.6f);
			P.Damage = FMath::Max(P.Damage, Damage);
			P.Eat = FMath::Min(P.Eat + 1, 5);
			return;
		}
	}
	if (Pools.Num() >= 24) { Pools.RemoveAt(0); }
	FEyeAcidPool P;
	P.Pos = At; P.N = N; P.R = R; P.Damage = Damage; P.By = By; P.Faction = (int8)Faction; P.bOnlyShow = bOnlyShow;
	P.Life = 2.6f + R / 150.f; P.Eat = R > 300.f ? 5 : (R > 150.f ? 4 : 3);
	Pools.Add(P);
}

void AEyeTerraDirector::UpdateAcid(float Dt)
{
	RiteBudget = FMath::Min(RiteBudget + Dt * 6.f, 8.f);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = Pools.Num() - 1; i >= 0; --i)
	{
		FEyeAcidPool& P = Pools[i];
		P.Life -= Dt;
		if (P.Life <= 0.f) { Pools.RemoveAt(i); continue; }
		const float Fade = FMath::Min(1.f, P.Life);
		if (FX && (P.Look -= Dt) <= 0.f)
		{
			// la pozza: chiazze piatte che si rinnovano, bollicine e fumo verde
			P.Look = 0.14f;
			FVector X, Y;
			P.N.FindBestAxisVectors(X, Y);
			const int32 Num = FMath::Clamp(FMath::RoundToInt(P.R / 26.f), 3, 12);
			for (int32 k = 0; k < Num; ++k)
			{
				const float A = FMath::FRandRange(0.f, 2.f * PI), L = P.R * 0.62f * FMath::Sqrt(FMath::FRand());
				FEyeParticle Q;
				Q.Pos = P.Pos + (X * FMath::Cos(A) + Y * FMath::Sin(A)) * L + P.N * 2.f;
				Q.Rot = FRotationMatrix::MakeFromZX(P.N, X.RotateAngleAxis(FMath::FRandRange(0.f, 360.f), P.N)).ToQuat();
				const float Sz = P.R * FMath::FRandRange(0.16f, 0.32f) * Fade;
				Q.Size = FVector(Sz, Sz * FMath::FRandRange(0.6f, 1.f), 2.5f);
				Q.Life = FMath::FRandRange(0.35f, 0.6f); Q.Gravity = 0.f;
				Q.Color = FLinearColor(0.22f, 0.62f, 0.05f); Q.Emissive = 1.1f; Q.Flags = EyeFX::Shrink;
				FX->Spawn(Q, true);
			}
			EyeShotFx::Impact(FX, EyeShotFx::Acid, P.Pos + (X * FMath::FRandRange(-1.f, 1.f) + Y * FMath::FRandRange(-1.f, 1.f)) * P.R * 0.45f, P.N, FLinearColor(0.4f, 1.f, 0.1f), 0, 1);
		}
		if ((P.Next -= Dt) > 0.f) { continue; }
		P.Next = 0.42f;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("hit_acido"), P.Pos, 0.35f, FMath::FRandRange(0.7f, 0.9f), 2500.f); }
		// mangia i blocchi: sempre piu' a fondo (chi guarda e basta riceve i buchi dal mondo)
		if (W && P.Eat > 0 && !P.bOnlyShow && RiteBudget >= 1.f)
		{
			--P.Eat; RiteBudget -= 1.f;
			W->Carve(P.Pos - P.N * 35.f, FMath::Clamp(P.R * 0.6f, 62.f, 260.f), false, 4);
		}
		if (W)
		{
			// il fondo e' sceso: la pozza ci cola dentro
			FIntVector V; FVector H, Hn; float Hd = 0.f;
			if (!W->IsSolid(AEyeVoxelWorld::ToVoxel(P.Pos - P.N * 20.f)) && W->Raycast(P.Pos + P.N * 10.f, P.N.Z > 0.5f ? -P.N : FVector(0.f, 0.f, -1.f), 600.f, V, H, Hn, Hd)) { P.Pos = H; P.N = Hn; }
		}
		if (P.bOnlyShow || P.Damage <= 0.f) { continue; }
		// brucia chi ci sta dentro, meno i suoi
		AActor* By = P.By.Get();
		EyeImpact::FScope Blow(EyeImpact::Acid, 0.25f, FVector::UpVector);
		AEyeHorde::SpareSide = P.Faction;
		AEyeHorde::Blast(this, P.Pos, P.R / 1.7f, P.Damage * 0.7f, By);
		AEyeHorde::SpareSide = -1;
		auto Burn = [&](AActor* A, const FVector& Feet, float Mul)
		{
			if (FVector::DistSquared2D(Feet, P.Pos) > FMath::Square(P.R + 35.f) || FMath::Abs(Feet.Z - P.Pos.Z) > 170.f) { return; }
			FPointDamageEvent Ev;
			Ev.Damage = P.Damage * Mul; Ev.ShotDirection = FVector::UpVector; Ev.HitInfo.ImpactPoint = Feet;
			A->TakeDamage(Ev.Damage, Ev, By ? By->GetInstigatorController() : nullptr, By);
		};
		TArray<AEyeTerraEnemy*> Foes;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && *It != By && It->GetSoldierFaction() != P.Faction) { Foes.Add(*It); } }
		const AEyeSurvivor* Mine = Cast<AEyeSurvivor>(By);
		for (AEyeTerraEnemy* E : Foes)
		{
			if (Mine && !E->IsHostileTo(Mine)) { continue; }
			Burn(E, E->GetActorLocation() - FVector(0.f, 0.f, E->GetSimpleCollisionHalfHeight()), 1.f);
		}
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (AEyeSurvivor* O : All) { if (O && O != By && !O->IsDead() && O->GetFaction() != P.Faction) { Burn(O, O->GetActorLocation(), 0.5f); } }
		TArray<AEyeVehicle*> Rides;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && (!Mine || Mine->GetDriving() != *It)) { Rides.Add(*It); } }
		for (AEyeVehicle* V : Rides) { if (FVector::DistSquared(V->GetActorLocation(), P.Pos) < FMath::Square(P.R + 260.f)) { FPointDamageEvent Ev; Ev.Damage = P.Damage; Ev.HitInfo.ImpactPoint = P.Pos; V->TakeDamage(P.Damage, Ev, nullptr, By); } }
	}
}

// ----------------------------------------------------------------------
// PROVA -EyeRitiTest [-EyeFz=1|2] [-EyeRitiFuori]: i posti 1-8 contro un muro di due metri con un soldato dietro (Fedeli) o davanti
// (Fnord), poi un soldato dei Fedeli e uno Fnord che attaccano me. Foto Riti<fazione>_<posto>_<n>
// ----------------------------------------------------------------------
void AEyeSurvivor::RiteTest()
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeRitiTest"));
	if (!bOn || bRemote) { return; }
	static const bool bOut = FParse::Param(FCommandLine::Get(), TEXT("EyeRitiFuori"));
	static int32 Fz = 0, Step = -1, Sub = 0, Holes0 = 0;
	static float Wait = 20.f, Yaw0 = 0.f, Hp0 = 0.f, MyHp = 0.f;
	static FVector Spot;
	static TWeakObjectPtr<AEyeTerraEnemy> Foe;
	const float Tm = GetWorld()->GetTimeSeconds();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (!W || !D) { return; }
	Health = 100.f; bGodMode = Step < 8;
	Pitch = Step >= 8 ? -4.f : Pitch;
	if (Tm < Wait) { if (Step >= 0 && Step < 8 && Sub == 2) { const bool bAuto = Guns[Current].bAuto; FireCooldown -= 0.f; if (bAuto && FireCooldown <= 0.f && ReloadTimer <= 0.f) { Fire(); } } return; }
	const FVector F = FRotator(0.f, Yaw0, 0.f).Vector(), Rt(-F.Y, F.X, 0.f);
	auto Foto = [](const FString& N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Riti%d_%s"), Fz, *N), true, false); };
	auto Solid = [&]() { int32 N = 0; for (int32 y = -4; y <= 4; ++y) { for (int32 z = 0; z < 4; ++z) { for (int32 x = 0; x < 2; ++x) { if (W->IsSolid(AEyeVoxelWorld::ToVoxel(Spot + F * (820.f + x * 100.f) + Rt * (y * 100.f) + FVector(0, 0, 50.f + z * 100.f)))) { ++N; } } } } return N; };
	if (Step == -1)
	{
		Fz = 1; FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz);
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { TS->SetFaction(Fz); }
		float Far = -1.f; const float Y0 = Yaw;
		for (int32 q = 0; q < 16; ++q)
		{
			FIntVector Vx; FVector H, N; float L = 2500.f;
			if (!W->Raycast(GetActorLocation() + FVector(0, 0, 90), FRotator(0.f, Y0 + q * 22.5f, 0.f).Vector(), 2500.f, Vx, H, N, L)) { L = 2500.f; }
			if (L > Far) { Far = L; Yaw0 = Y0 + q * 22.5f; }
		}
		Spot = GetActorLocation(); Step = 0; Sub = 0; Wait = Tm + 2.f;
		FParse::Value(FCommandLine::Get(), TEXT("EyeRitiDa="), Step);
		UE_LOG(LogTemp, Display, TEXT("EyeRiti: fazione %d, spazio %.0f"), Fz, Far);
		return;
	}
	if (KitKind() > 0 && Step == 3) { UE_LOG(LogTemp, Display, TEXT("EyeRitiTest: fine, classe %d"), GetKind()); FGenericPlatformMisc::RequestExit(false); Wait = Tm + 99.f; return; }   // i robot hanno tre armi
	if (Step < 8)
	{
		if (Sub == 0)
		{
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (FVector::Dist(It->GetActorLocation(), Spot) < 3000.f) { It->Destroy(); } }
			SetActorLocation(Spot); Vel = FVector::ZeroVector; Yaw = Yaw0; Pitch = 0.f; bThirdPerson = bOut;
			SetPowerHand(false); SwitchTimer = 0.f; SwitchTo(Step); SwitchTimer = 0.f; ReloadTimer = 0.f; Guns[Step].Ammo = Guns[Step].Mag;
			for (int32 y = -4; y <= 4; ++y) { for (int32 z = 0; z < 4; ++z) { for (int32 x = 0; x < 2; ++x) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(Spot + F * (820.f + x * 100.f) + Rt * (y * 100.f) + FVector(0, 0, 50.f + z * 100.f)), EyeTerra::Concrete); } } }
			// Fedeli: dietro al muro. Fnord: davanti (con le falci: addosso)
			const float At = Step == 3 || (Fz == 0 && GetKind() == 1 && Step == 0) ? 190.f : (Fz == 1 ? 1250.f : 640.f);
			if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Spot + F * At + FVector(0, 0, 30.f))) { E->MakeSoldier(0, false); E->DebugCalm(); E->Grabbed(9.f, this, true); E->PlaceId = -7; Foe = E; Hp0 = E->GetHealth(); }
			Holes0 = Solid(); Sub = 1; Wait = Tm + 1.2f;
			return;
		}
		if (Sub == 1)
		{
			Foto(FString::Printf(TEXT("%d_0"), Step)); Sub = 5; Wait = Tm + 0.15f; return;
		}
		if (Sub == 5)
		{
			FireCooldown = 0.f; Fire(); Sub = 6; Wait = Tm + 0.09f; return;
		}
		if (Sub == 6) { Foto(FString::Printf(TEXT("%d_1"), Step)); Sub = 2; Wait = Tm + 0.8f; return; }
		if (Sub == 2) { FireCooldown = 0.f; if (Step == 3) { MeleeTime = 0.f; } Fire(); Sub = 3; Wait = Tm + 0.5f; return; }
		if (Sub == 3) { Foto(FString::Printf(TEXT("%d_2"), Step)); Sub = 4; Wait = Tm + 1.6f; return; }
		Foto(FString::Printf(TEXT("%d_3"), Step));
		UE_LOG(LogTemp, Display, TEXT("EyeRiti: %d posto %d %s: muro %d -> %d blocchi, soldato %.0f -> %.0f%s, pozze %d, in mano %d arma visibile %d"), Fz, Step, *Guns[Step].Name, Holes0, Solid(), Hp0, Foe.IsValid() ? Foe->GetHealth() : -1.f, !Foe.IsValid() || Foe->IsDead() ? TEXT(" MORTO") : TEXT(""), D->NumPools(), Current, Guns[Current].Model && Guns[Current].Model->IsVisible() ? 1 : 0);
		++Step; Sub = 0; Wait = Tm + 0.4f;
		return;
	}
	// i soldati: prima un Fedele, poi uno Fnord, contro di me (che sono dell'altra fazione)
	const int32 Who = Step - 8;   // 0 Fedele, 1 Fnord
	if (Who > 1) { UE_LOG(LogTemp, Display, TEXT("EyeRitiTest: fine")); FGenericPlatformMisc::RequestExit(false); Wait = Tm + 99.f; return; }
	if (Sub == 0)
	{
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { TS->SetFaction(0); }
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (FVector::Dist(It->GetActorLocation(), Spot) < 3000.f) { It->Destroy(); } }
		for (int32 y = -4; y <= 4; ++y) { for (int32 z = 0; z < 4; ++z) { for (int32 x = 0; x < 2; ++x) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(Spot + F * (x ? 520.f : 870.f) + Rt * (y * 100.f) + FVector(0, 0, 50.f + z * 100.f)), 0); } } }
		SetActorLocation(Spot); Vel = FVector::ZeroVector; Yaw = Yaw0; bThirdPerson = false;
		if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Spot + F * 1900.f + FVector(0, 0, 40.f))) { E->MakeSoldier(Who + 1, false); E->PlaceId = -7; E->Alert(GetActorLocation()); Foe = E; }
		MyHp = Health; Sub = 1; Wait = Tm + 1.5f;
		return;
	}
	if (AEyeTerraEnemy* E = Foe.Get()) { Yaw = (E->GetActorLocation() - GetActorLocation()).Rotation().Yaw; }
	Foto(FString::Printf(TEXT("soldato%d_%02d"), Who + 1, Sub));
	UE_LOG(LogTemp, Display, TEXT("EyeRiti: soldato %d a %.0f cm, colpi %d, pozze %d, ultima ferita %.1f s fa"), Who + 1, Foe.IsValid() ? FVector::Dist(Foe->GetActorLocation(), GetActorLocation()) : -1.f, Foe.IsValid() ? Foe->GetShotsFired() : -1, D->NumPools(), Tm - LastHurt);
	if (Who == 0 && Sub == 5)
	{
		// un muro fra me e il Fedele: deve bucarlo
		for (int32 y = -4; y <= 4; ++y) { for (int32 z = 0; z < 4; ++z) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(Spot + F * 520.f + Rt * (y * 100.f) + FVector(0, 0, 50.f + z * 100.f)), EyeTerra::Concrete); } }
	}
	if (++Sub > 12) { ++Step; Sub = 0; Wait = Tm + 0.5f; } else { Wait = Tm + 0.8f; }
}
