// EYE IN THE SKY - TERRA: la vita di Edward (zaino,
// casse, piccone, menu, costruzione, poteri, risveglio). Stessa classe di
// EyeSurvivor.cpp, file a parte per non farne uno da tremila righe.
#include "Terra/EyeBleeding.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeFireBall.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Character.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeMates.h"
#include "Terra/EyeLiveFront.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeFrontDrop.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeCitizens.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeSpaceHazards.h"
#include "Space/EyeSpacePirates.h"
#include "Net/EyeNet.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeMissions.h"
#include "Net/EyeMenu.h"
#include "Core/EyeAssets.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Terra/EyePrizes.h"
#include "Terra/EyePlanetRules.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "UnrealClient.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeArsenal.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;
using namespace EyeItems;

namespace
{
	void Sfx2D(const UObject* Ctx, const TCHAR* Name, float Vol = 0.8f, float Pitch = 1.f)
	{
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play2D(FName(Name), Vol, Pitch); }
	}
}

// ----------------------------------------------------------------------
// Lo zaino
// ----------------------------------------------------------------------
void AEyeSurvivor::RefillAmmo()
{
	for (int32 g = 0; g < NumGuns; ++g) { if (!Guns[g].bMelee) { Guns[g].Reserve = Guns[g].MaxReserve; } }
}

int32 AEyeSurvivor::GiveItem(int32 Item, int32 N)
{
	Inv.Capacity = 80.f + (HasUpgrade(R_Backpack) ? 60.f : 0.f);
	Inv.Owner = this;   // (Claude di Manu) le risorse sono della sua fazione
	return Inv.Add(Item, N);
}

void AEyeSurvivor::LootCrate(const FIntVector& V, uint8 Type, bool bBroken)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	const FVector At = AEyeVoxelWorld::VoxelCenter(V);
	if (!bBroken)
	{
		const AEyeCitizens::FMute Mute;   // saccheggiata: gli abitanti non la riempiono di nuovo
		W->SetVoxel(V, 0);
	}
	ELoot Table = ELoot::City;
	const uint8 T = Type & 0x7F;
	if (T == CrateMil) { Table = ELoot::Military; }
	else if (T == Reliquary) { Table = ELoot::Celestial; }
	else if (AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(this)) { Table = Pl->LootTableAt(At); }
	TArray<FStack> Loot;
	RollLoot(Table, Hash3(V.X, V.Y, V.Z, 0xC4A7Eu), Loot);
	// le casse militari a volte hanno granate, i reliquiari a volte cristalli in piu'
	if (T == CrateMil && Hash01(Hash3(V.X, V.Y, V.Z, 77u)) < 0.4f) { GiveGrenades(1); }
	FString Got;
	for (const FStack& S : Loot)
	{
		// sfondata a colpi: cade tutto per terra; aperta con le mani: nello zaino
		const int32 Took = bBroken ? 0 : GiveItem(S.Item, S.Count);
		if (Took < S.Count)
		{
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
			{
				D->SpawnItem(At + FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-40.f, 40.f), 10.f), S.Item, S.Count - Took);
			}
		}
	}
	++CratesOpened;
	ShowMessage(FString(bBroken ? TEXT("CASSA SFONDATA: ") : TEXT("CASSA: ")) + Describe(Loot) + (Loot.ContainsByPredicate([](const FStack& X) { return IsMaterial(X.Item); }) ? TEXT("   (LE RISORSE VANNO ALLA FAZIONE)") : TEXT("")), 3.f);
	Sfx2D(this, TEXT("crate_open"), 0.9f, FMath::FRandRange(0.9f, 1.1f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Debris(At, BlockColor(Type), 8, FVector(0, 0, 250.f), 250.f, 10.f);
		if (T == Reliquary) { FX->LightShards(At, 20, FLinearColor(1.f, 0.85f, 0.4f), 500.f); }
	}
}

// ----------------------------------------------------------------------
// Siringhe, torcia (fame e sete tolte: il gioco e' la guerra)
// ----------------------------------------------------------------------
void AEyeSurvivor::UpdateLife(float Dt)
{
	if (bDead)
	{
		return;
	}
	Inv.Capacity = 80.f + (HasUpgrade(R_Backpack) ? 60.f : 0.f);
	Inv.Owner = this;
	if (In.bMedkit) { UseMedkit(); }
	if (In.bTorch)
	{
		if (!HasUpgrade(R_Torch))
		{
			ShowMessage(TEXT("NIENTE TORCIA: LA FABBRICA IL RAGNO"), 1.5f);
		}
		else
		{
			bTorchOn = !bTorchOn;
			Sfx2D(this, TEXT("weapon_switch"), 0.4f, 1.6f);
		}
	}
	if (bTorchOn && !Torch)
	{
		Torch = NewObject<USpotLightComponent>(this);
		Torch->SetupAttachment(Camera);
		Torch->SetRelativeLocation(FVector(10, 12, -8));
		Torch->SetIntensity(60000.f);
		Torch->SetAttenuationRadius(4000.f);
		Torch->SetInnerConeAngle(14.f);
		Torch->SetOuterConeAngle(30.f);
		Torch->SetLightColor(FLinearColor(1.f, 0.9f, 0.75f));
		Torch->SetCastShadows(true);
		Torch->RegisterComponent();
	}
	if (Torch) { Torch->SetVisibility(bTorchOn); }
}

void AEyeSurvivor::UseMedkit()
{
	// (Claude di Manu) la siringa da' solo vita: le parti del corpo ognuno se le rifa' a modo suo (EyeBleeding). I Fnord non ne usano: mangiano
	if (Faction == 2) { ShowMessage(EyeBleeding::HowTo(2), 2.5f); return; }
	if (Health >= 100.f)
	{
		return;
	}
	if (!Inv.Take(Medkit, 1))
	{
		ShowMessage(TEXT("NIENTE SIRINGHE"), 1.5f);
		return;
	}
	Heal(60.f);
	ShowMessage(TEXT("SIRINGA: +60"), 1.5f);
	Sfx2D(this, TEXT("heal"), 0.9f);
}

// ----------------------------------------------------------------------
// Il piccone
// ----------------------------------------------------------------------
void AEyeSurvivor::Swing()
{
	if (SwingTime > 0.f)
	{
		return;
	}
	// (Claude di Manu) i colpi di fila sono quattro diversi (Terra/EyeMelee.cpp); se ti fermi si riparte dal primo
	const float Now = GetWorld()->GetTimeSeconds();
	SwingStyle = Now - SwingLast < 1.05f ? (SwingStyle + 1) % 4 : 0;
	SwingLast = Now; SwingHold = 0.f;
	SwingTime = 0.42f;
	if (bThirdShown) { Avatar.Swing(); }
	bSwingHit = false;
	Lunge();
	FireCooldown = Digs() ? 0.31f : 1.f / Guns[3].Rate;   // (Claude di Simo) il piccone va di fretta
	Sfx2D(this, *EyeArsenal::ShotSound(Guns[3].Arsenal, 3).ToString(), 0.75f, FMath::FRandRange(0.94f, 1.05f));
	SendShot(3, GetEye(), { FVector(2.f, SwingStyle, 0.f) });   // RETE: gli altri vedono il colpo di piccone, proprio questo
}

void AEyeSurvivor::SwingImpact(const FVector& At, const FVector& Fwd, const FLinearColor& Chip, bool bFlesh)
{
	// (Claude di Manu) il peso del colpo: l'arma si ferma un attimo, la vista sobbalza, saltano sangue, schegge e cubetti
	const bool bBig = SwingStyle >= 2;
	SwingHold = bBig ? 0.095f : 0.06f;
	Trauma = FMath::Min(1.f, Trauma + (bBig ? 0.5f : 0.34f));
	if (bFlesh && ExecTime <= 0.f) { MeleeSplash = FMath::Min(0.5f, MeleeSplash + (bBig ? 0.22f : 0.1f)); MeleeSplashKind = 0; if (MeleeSplash < 0.3f) { MeleeSeed = FMath::Rand(); } }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector Way = (Fwd + Camera->GetRightVector() * (SwingStyle == 0 ? -0.7f : (SwingStyle == 1 ? 0.7f : 0.f)) + FVector(0, 0, SwingStyle == 3 ? 0.9f : 0.f)).GetSafeNormal();
		if (bFlesh) { FX->Blood(At, Way + FVector(0, 0, 0.3f), bBig ? 44 : 26, 640.f); FX->Blood(At, -Fwd + FVector(0, 0, 0.5f), bBig ? 16 : 8, 380.f); }
		FX->Debris(At, Chip, bBig ? 14 : 8, Way * 220.f, 330.f, 5.f);
		if (!bFlesh || Guns[3].bGlow) { FX->Sparks(At, -Fwd, 16, Guns[3].bGlow ? Guns[3].Tracer : FLinearColor(1.f, 0.62f, 0.25f), 800.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(bFlesh ? TEXT("gore") : TEXT("hitmarker"), 0.6f, FMath::FRandRange(0.8f, 1.1f)); }
}

/** (Claude di Manu) il colpo ad arco, del piccone o a mani nude (bFist). Il tipo di colpo lo dice chi chiama (EyeImpact::FScope). */
int32 AEyeSurvivor::MeleeSweep(float Dmg, float Reach, float FanK, bool bFist)
{
	const FVector Eye = GetEye();
	const FVector Fwd = Camera->GetForwardVector();
	// prima i corpi
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyePick), false, this);
	// (Claude di Manu) IL COLPO PRENDE TUTTO QUELLO CHE STA NELL'ARCO, anche la folla (operai, soldati, abitanti): prima vedeva solo i
	// nemici veri e i blocchi. Fino a tre bersagli; la mazzata (il terzo colpo di fila) fa molto piu' male
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// (di lato, in giu'): anche piu' in basso del mirino, se no ragni e angeli, che sono bassi, si mancano
	static const float Fan[13] = { 0.f, 7.f, -7.f, 0.f, 15.f, -15.f, 10.f, -10.f, 0.f, 24.f, -24.f, 12.f, -12.f };
	static const float Low[13] = { 0.f, 0.f, 0.f, 13.f, 0.f, 0.f, 13.f, 13.f, 26.f, 8.f, 8.f, 26.f, 26.f };
	TArray<const AActor*> Took;
	TArray<int32> TookId;
	bool bAnyKill = false;
	const AEyeTerraEnemy* Low1 = MeleeAimAt(Reach);   // il primo colpo va dritto addosso a chi si sta colpendo
	for (int32 k = Low1 ? -1 : 0; k < 13 && Took.Num() + TookId.Num() < 3; ++k)
	{
		const FVector Dir = k < 0 ? (Low1->GetCenter() - Eye).GetSafeNormal() : Fwd.RotateAngleAxis(Low[k], Camera->GetRightVector()).RotateAngleAxis(Fan[k] * FanK, Camera->GetUpVector());
		FIntVector Vx; FVector Vp, Vn;
		float Free = Reach;
		if (W && W->Raycast(Eye, Dir, Reach, Vx, Vp, Vn, Free) == false) { Free = Reach; }
		const bool bPawn = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Dir * Free, ECC_Visibility, Q) && Hit.GetActor();
		const float Far = bPawn ? Hit.Distance : Free;
		FVector At = FVector::ZeroVector;
		int32 Id = -1;
		if (AEyeHorde::RayHit(this, Eye, Dir, Far < Reach ? Far + 15.f : Reach + 40.f, At, Id, GetFaction()))
		{
			if (TookId.Contains(Id)) { continue; }
			TookId.Add(Id);
			if (bFist || Guns[3].Explode <= 0.f) { AEyeHorde::HitUnit(this, Id, Dmg, At, this); }
			SwingImpact(At - Dir * 18.f, Dir, FLinearColor(0.3f, 0.05f, 0.04f), true);
			continue;
		}
		if (bPawn)
		{
			AActor* Who = Hit.GetActor();
			if (Took.Contains(Who) || !(Who->IsA<APawn>() || Who->IsA<ACharacter>() || Cast<AEyeTerraEnemy>(Who))) { continue; }
			Took.Add(Who);
			AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who);
			const bool bWasDead = !E || E->IsDead();
			FPointDamageEvent Ev(Dmg, Hit, Dir, nullptr);
			Who->TakeDamage(Dmg, Ev, GetController(), this);
			bAnyKill |= !bWasDead && E->IsDead();
			SwingImpact(Hit.ImpactPoint, Dir, FLinearColor(0.3f, 0.05f, 0.04f), E != nullptr);
			continue;
		}
		if (k != 0) { continue; }
		// solo dove guardi: veicoli e caserme
		float VD = 0.f;
		if (AEyeVehicle* Veh = AEyeVehicle::RayHit(this, Eye, Dir, Far, VD, GetDriving()))
		{
			FHitResult VH; VH.ImpactPoint = VH.Location = At = Eye + Dir * VD;
			FPointDamageEvent VEv(Dmg, VH, Dir, nullptr);
			Veh->TakeDamage(Dmg, VEv, GetController(), this);
			Took.Add(Veh);
			SwingImpact(At, Dir, FLinearColor(0.12f, 0.12f, 0.13f), false);
			continue;
		}
		int32 Pt = -1;
		if (AEyeWar* War = AEyeWar::Get(this); War && War->RayBarracks(Eye, Dir, FMath::Min(Far + 15.f, Reach), At, Pt, (int32)GetFaction()))
		{
			AEyeWar::HitBarracks(this, Pt, Dmg, At, (int32)GetFaction());   // (e sotto si scava anche il blocco)
			SwingImpact(At, Dir, FLinearColor(0.3f, 0.28f, 0.25f), false);
		}
	}
	const int32 Num = Took.Num() + TookId.Num();
	if (Num > 0)
	{
		if (!bFist && Guns[3].Explode > 0.f && W) { W->Detonate(Eye + Fwd * FMath::Min(Reach, 160.f), Guns[3].Explode, Guns[3].Damage * 0.5f, this); }
		HitMarker = 0.18f;
		bHitMarkerKill = bAnyKill;
		HitFeel(EyeImpact::Now().Hit, bFist ? 40.f : Guns[3].Damage, bAnyKill ? 2 : 0);
	}
	return Num;
}

void AEyeSurvivor::UpdateSwing(float Dt)
{
	if (SwingTime <= 0.f)
	{
		return;
	}
	if (SwingHold > 0.f) { SwingHold -= Dt; return; }
	SwingTime = FMath::Max(0.f, SwingTime - Dt * (Digs() ? 1.45f : 1.f));   // (Claude di Simo) chi scava va di fretta
	if (bSwingHit || SwingTime > 0.22f)
	{
		return;
	}
	bSwingHit = true;
	const FVector Eye = GetEye();
	const FVector Fwd = Camera->GetForwardVector();
	const float Reach = Guns[3].Reach;   // le spade laser e la frusta arrivano piu' lontano
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	{
		EyeImpact::FScope Blow(EyeImpact::HitFor(Guns[3].Arsenal, 3), EyeImpact::ForceFor(Guns[3].Damage, 1), Fwd + FVector(0, 0, SwingStyle == 3 ? 0.6f : 0.f));   // (Claude di Simo) la lama taglia, il martello sbalza
		static const float Mul[4] = { 1.35f, 1.35f, 2.2f, 1.9f }, Wide[4] = { 0.7f, 1.f, 0.45f, 0.45f };
		if (MeleeSweep(Guns[3].Damage * Mul[SwingStyle & 3], Reach, Wide[SwingStyle & 3], false) > 0) { return; }
	}
	// poi i blocchi: si scava, e quello che si rompe va nello zaino
	FIntVector V;
	FVector HP, HN;
	float HD = 0.f;
	if (!W || !W->Raycast(Eye, Fwd, Reach, V, HP, HN, HD))
	{
		return;
	}
	const uint8 Before = W->GetVoxel(V);
	Trauma = FMath::Min(1.f, Trauma + 0.12f);
	SwingHold = 0.045f;   // la punta si pianta nel blocco
	if (AEyeTerraFX* BFX = AEyeTerraFX::Get(this)) { BFX->Sparks(HP, HN, 7, Guns[3].bGlow ? Guns[3].Tracer : FLinearColor(1.f, 0.62f, 0.25f), 420.f); }
	if (Digs() && !IsCrate(Before)) { DigCount += DigBlow(HP, HN, Fwd); return; }
	EyePlanetRules::OnBlade(W, HP);   // (Claude di Simo) su Gran Banda e Selva la lama falcia le piante
	if (!W->HitVoxel(V, 3, HP, HN))
	{
		return;
	}
	if (IsCrate(Before))
	{
		LootCrate(V, Before, false);
		return;
	}
}

// ----------------------------------------------------------------------
// Fabbrica, mercanti
// ----------------------------------------------------------------------
FString AEyeSurvivor::CraftProblem(int32 R) const
{
	const FRecipe& Rc = Recipe(R);
	if (Rc.Kind == ERecipeKind::Upgrade && HasUpgrade(R)) { return TEXT("GIA' FATTO"); }
	if (R >= R_PowerEye && R <= R_PowerHack && OwnsPower(R - R_PowerEye)) { return TEXT("GIA' TUO"); }
	if (R == R_PowerLevel && PowerLevel >= 3) { return TEXT("AL MASSIMO"); }
	if (R == R_PowerLevel && PowersOwned == 0) { return TEXT("PRIMA UN POTERE"); }
	if (R == R_SniperAmmo && !Guns[4].bOwned) { return TEXT("SERVE IL FUCILE"); }
	if (!Inv.Has(Rc.Cost)) { return Inv.Missing(Rc.Cost); }   // (Claude di Simo) detto chiaro cosa manca
	return FString();
}

bool AEyeSurvivor::Craft(int32 R)
{
	const FString Why = CraftProblem(R);
	if (!Why.IsEmpty())
	{
		ShowMessage(Why, 1.5f);
		Sfx2D(this, TEXT("empty"), 0.6f);
		return false;
	}
	Inv.Pay(Recipe(R).Cost);
	switch (R)
	{
	case R_PistolAmmo: GiveAmmo(0, 12); break;
	case R_Shells: GiveAmmo(1, 8); break;
	case R_RifleAmmo: GiveAmmo(2, 30); break;
	case R_SniperAmmo: GiveAmmo(4, 5); break;
	case R_Grenade: GiveGrenades(1); break;
	case R_Medkit: Inv.Add(Medkit, 1); break;
	case R_PowerEye: case R_PowerBlink: case R_PowerStop: case R_PowerHack:
		PowersOwned |= 1u << (R - R_PowerEye);
		CurrentPower = R - R_PowerEye;
		break;
	case R_PowerLevel: PowerLevel = FMath::Min(3, PowerLevel + 1); SavePowers(); break;
	default: Upgrades |= 1u << R; break;
	}
	++Crafted;
	ShowMessage(FString::Printf(TEXT("IL RAGNO HA FATTO: %s"), Recipe(R).Name), 2.f);
	Sfx2D(this, TEXT("craft"), 0.9f, FMath::FRandRange(0.95f, 1.05f));
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnCrafted(R); }
	return true;
}

bool AEyeSurvivor::Buy(const FOffer& O)
{
	if (Inv.Get(Teeth) < O.Price)
	{
		ShowMessage(TEXT("NON HAI ABBASTANZA DENTI"), 1.5f);
		Sfx2D(this, TEXT("empty"), 0.6f);
		return false;
	}
	switch (O.Kind)
	{
	case EOffer::Item:
		if (GiveItem(O.Item, O.Count) <= 0) { ShowMessage(TEXT("ZAINO PIENO"), 1.5f); return false; }
		break;
	case EOffer::Sniper:
		if (Guns[4].bOwned) { ShowMessage(TEXT("CE L'HAI GIA'"), 1.5f); return false; }
		Guns[4].bOwned = true;
		SwitchTo(4);
		break;
	case EOffer::Grenades: GiveGrenades(O.Count); break;
	case EOffer::PistolAmmo: GiveAmmo(0, O.Count); break;
	case EOffer::Shells: GiveAmmo(1, O.Count); break;
	case EOffer::RifleAmmo: GiveAmmo(2, O.Count); break;
	case EOffer::SniperAmmo: GiveAmmo(4, O.Count); break;
	case EOffer::Armor:
		if (HasUpgrade(R_Armor)) { ShowMessage(TEXT("CE L'HAI GIA'"), 1.5f); return false; }
		Upgrades |= 1u << R_Armor;
		break;
	case EOffer::ShipRepair:   // (Claude di Simo) il mercante spaziale ripara la nave-casa
	{
		AEyeTerraBase* B = AEyeTerraBase::Get(this);
		if (!B || !B->IsFlying()) { ShowMessage(TEXT("LA NAVE-CASA NON E' IN VOLO"), 1.5f); return false; }
		if (B->GetShipHull() >= 99.5f) { ShowMessage(TEXT("LO SCAFO E' GIA' INTEGRO"), 1.5f); return false; }
		if (B->RepairHull((float)O.Count) <= 0.f) { ShowMessage(TEXT("TROPPO TARDI: LA NAVE STA PRECIPITANDO"), 1.5f); return false; }
		break;
	}
	default: break;
	}
	Inv.Take(Teeth, O.Price);
	ShowMessage(FString::Printf(TEXT("COMPRATO: %s"), O.Name), 1.5f);
	Sfx2D(this, TEXT("coins"), 0.9f);
	return true;
}

bool AEyeSurvivor::Sell(int32 Item, int32 N)
{
	if (Item == Teeth || IsMaterial(Item) || !Inv.Take(Item, N))
	{
		return false;
	}
	Inv.Add(Teeth, SellPrice(Item) * N);
	Sfx2D(this, TEXT("coins"), 0.7f, 1.2f);
	return true;
}

// ----------------------------------------------------------------------
// Menu
// ----------------------------------------------------------------------
void AEyeSurvivor::OpenMenu(EEyeMenu M, AEyeTerraEnemy* Trader)
{
	if (M == EEyeMenu::Spider && EyeFrontline::On(this)) { return; }   // (Claude di Simo) nella guerra infinita il menu del compagno non c'e' (chiesto da Simo): armi e abilita' le da' la classe
	Menu = M;
	TradePartner = Trader;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		int32 SX = 0, SY = 0;
		PC->GetViewportSize(SX, SY);
		PC->SetMouseLocation(SX / 2, SY / 2);
	}
	Sfx2D(this, M == EEyeMenu::Trade ? TEXT("trader_greet") : TEXT("bot_talk"), 0.6f, 1.2f);
}

void AEyeSurvivor::CloseMenu()
{
	if (Menu == EEyeMenu::None)
	{
		return;
	}
	Menu = EEyeMenu::None;
	TradePartner = nullptr;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
}

void AEyeSurvivor::UpdateMenus(float Dt)
{
	if (bDead)
	{
		return;
	}
	if (In.bEscape && Menu != EEyeMenu::None) { CloseMenu(); return; }
	if (In.bMenuSpider && !EyeFrontline::On(this))
	{
		if (Menu == EEyeMenu::Spider) { CloseMenu(); }
		else { CloseMenu(); OpenMenu(EEyeMenu::Spider); }
		return;
	}
	if (In.bMenuPhone)
	{
		if (Menu == EEyeMenu::Phone) { CloseMenu(); }
		else { CloseMenu(); OpenMenu(EEyeMenu::Phone); }
		return;
	}
	if (In.bMenuMap)
	{
		if (Menu == EEyeMenu::Map) { CloseMenu(); }
		else { CloseMenu(); OpenMenu(EEyeMenu::Map); }
		return;
	}
	if (Menu == EEyeMenu::Trade)
	{
		AEyeTerraEnemy* T = TradePartner.Get();
		if (In.bUse || !T || T->IsDead() || T->IsHostile() || FVector::Dist(T->GetActorLocation(), GetActorLocation()) > 600.f)
		{
			CloseMenu();
		}
	}
}

// ----------------------------------------------------------------------
// Costruire
// ----------------------------------------------------------------------
void AEyeSurvivor::SetBlueprint(int32 B)
{
	Blueprint = FMath::Clamp(B, 0, (int32)B_Num - 1);
}

void AEyeSurvivor::StartBuilding(int32 B)
{
	SetBlueprint(B);
	bBuildMode = true;
	CloseMenu();
	ShowMessage(FString::Printf(TEXT("COSTRUISCI: %s   (clic piazza, rotella cambia, B esce)"), EyeItems::Blueprint(Blueprint).Name), 2.5f);
	Sfx2D(this, TEXT("weapon_switch"), 0.5f, 0.8f);
}

void AEyeSurvivor::SelectPower(int32 P)
{
	if (OwnsPower(P))
	{
		if (!IsEquipped(P)) { EquipPower(MenuEquipSlot, P); }   // un potere in mano e' sempre fra i 4
		CurrentPower = P;
		Sfx2D(this, TEXT("weapon_switch"), 0.5f, 1.3f);
	}
}

// ----------------------------------------------------------------------
// AL SICURO DAI NEMICI (Claude di Simo): negli editor e sul pianeta di casa della tua fazione
// ----------------------------------------------------------------------
bool AEyeSurvivor::IsInEditor() const
{
	if (bShipEditing) { return true; }   // l'hangar e l'editor della nave
	if (bRemote) { return false; }        // la copia di un altro giocatore: il suo menu non lo vediamo
	// il menu iniziale (dove c'e' l'editor del personaggio): il gioco non e' ancora cominciato
	const UEyeSessions* Ses = UEyeSessions::Get(this);
	static const bool bNoMenu = FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSafeTest"));
	return (Ses && !Ses->bMenuDone && !bNoMenu) || (bTest && bSafeTestEditor);
}

bool AEyeSurvivor::IsOnHomePlanet() const
{
	// le CASE delle fazioni (PIANETI.md): Terra (0) = Seguaci, Corona (3) = Fedeli, Ossario (8) = Fnord
	static const int32 Home[3] = { 0, 3, 8 };
	if (bSafeTestAway) { return false; }
	return EyeTerra::PlanetAtWorld(GetActorLocation().X) == Home[FMath::Clamp((int32)Faction, 0, 2)];
}

void AEyeSurvivor::UpdateEditorView(float Dt)
{
	// negli editor i nemici vicini non coprono la visuale: spariscono (solo su questo schermo), poi tornano
	const bool bEditor = IsInEditor();
	EditorHideWait -= Dt;
	if (!bEditor)
	{
		if (EditorHidden.Num() > 0)
		{
			for (const TWeakObjectPtr<UPrimitiveComponent>& C : EditorHidden) { if (C.IsValid()) { C->SetRenderInMainPass(true); C->SetRenderInDepthPass(true); } }
			EditorHidden.Reset();
		}
		return;
	}
	if (EditorHideWait > 0.f) { return; }
	EditorHideWait = 0.3f;
	// si ricomincia da capo: chi non e' piu' ostile (o e' morto) torna visibile
	for (const TWeakObjectPtr<UPrimitiveComponent>& C : EditorHidden) { if (C.IsValid()) { C->SetRenderInMainPass(true); C->SetRenderInDepthPass(true); } }
	EditorHidden.Reset();
	const FVector Eye = Camera ? Camera->GetComponentLocation() : GetActorLocation();
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), Eye) > 9000.f && FVector::Dist(It->GetActorLocation(), GetActorLocation()) > 9000.f) { continue; }
		if (!It->IsHostile()) { continue; }   // solo i nemici ostili: alleati e civili restano visibili
		TArray<UPrimitiveComponent*> Prims;
		It->GetComponents<UPrimitiveComponent>(Prims);
		for (UPrimitiveComponent* C : Prims)
		{
			if (C && C->bRenderInMainPass) { C->SetRenderInMainPass(false); C->SetRenderInDepthPass(false); EditorHidden.Add(C); }
		}
	}
}

void AEyeSurvivor::ApplyStartPowers()
{
	// stessi controlli del menu (SEyeMenu::GetStartPowers): validi e diversi fra loro, altrimenti restano quelli di base
	if (!GConfig || bRemote) { return; }
	int32 P[NumEquip];
	uint32 Used = 0;
	for (int32 k = 0; k < NumEquip; ++k)
	{
		P[k] = Equipped[k];
		GConfig->GetInt(TEXT("EyeInTheSky"), *FString::Printf(TEXT("StartPower%d"), k), P[k], GGameUserSettingsIni);
		if (P[k] < 0 || P[k] >= P_Num || (Used & (1u << P[k]))) { return; }
		Used |= 1u << P[k];
	}
	for (int32 k = 0; k < NumEquip; ++k) { Equipped[k] = P[k]; }
	CurrentPower = Equipped[0];
	UE_LOG(LogTemp, Display, TEXT("EyeStartPowers: %s | %s | %s | %s"), PowerName(Equipped[0]), PowerName(Equipped[1]), PowerName(Equipped[2]), PowerName(Equipped[3]));
}

int32 AEyeSurvivor::EquipSlotOf(int32 Pw) const
{
	for (int32 S = 0; S < NumEquip; ++S)
	{
		if (Equipped[S] == Pw) { return S; }
	}
	return -1;
}

void AEyeSurvivor::EquipPower(int32 Slot, int32 Pw)
{
	if (Slot < 0 || Slot >= NumEquip || Pw < 0 || Pw >= EyeItems::P_Num || !OwnsPower(Pw)) { return; }
	const int32 Old = Equipped[Slot];
	const int32 Was = EquipSlotOf(Pw);
	if (Was == Slot) { return; }
	if (Was >= 0) { Equipped[Was] = Old; }   // era gia' in un altro posto: si scambiano
	Equipped[Slot] = Pw;
	// il potere in mano non e' piu' fra i 4: in mano va quello nuovo
	if (!IsEquipped(CurrentPower)) { CurrentPower = Pw; }
	SavePowers();   // la scelta resta
	Sfx2D(this, TEXT("weapon_switch"), 0.5f, 1.1f);
	UE_LOG(LogTemp, Display, TEXT("EyeLoadout: posto %d = %s (prima %s)  ->  %s | %s | %s | %s"), Slot + 1, EyeItems::PowerName(Pw), EyeItems::PowerName(Old),
		EyeItems::PowerName(Equipped[0]), EyeItems::PowerName(Equipped[1]), EyeItems::PowerName(Equipped[2]), EyeItems::PowerName(Equipped[3]));
}

bool AEyeSurvivor::GetBuildGhost(FVector& OutPos, FVector& OutSize, bool& bOutOk) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || !bBuildMode)
	{
		return false;
	}
	FIntVector V;
	FVector HP, HN;
	float HD = 0.f;
	if (!W->Raycast(GetEye(), Camera->GetForwardVector(), 900.f, V, HP, HN, HD))
	{
		return false;
	}
	const FBlueprint& BP = EyeItems::Blueprint(Blueprint);
	if (BP.Block)
	{
		const FIntVector P = V + FIntVector(FMath::RoundToInt(HN.X), FMath::RoundToInt(HN.Y), FMath::RoundToInt(HN.Z));
		OutPos = AEyeVoxelWorld::VoxelCenter(P);
		OutSize = FVector(VoxelSize);
		// non dentro di me
		const FVector Feet = GetActorLocation();
		const bool bInMe = FMath::Abs(OutPos.X - Feet.X) < 25.f + 28.f && FMath::Abs(OutPos.Y - Feet.Y) < 25.f + 28.f && OutPos.Z + 25.f > Feet.Z && OutPos.Z - 25.f < Feet.Z + 176.f;
		bOutOk = !W->IsSolid(P) && !bInMe && Inv.Has(BP.Cost);
		return true;
	}
	// gli oggetti stanno per terra, sopra il blocco colpito
	if (HN.Z < 0.5f)
	{
		return false;
	}
	OutPos = HP;
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	OutSize = B ? B->ObjectSize(Blueprint) : FVector(100.f);
	bOutOk = Inv.Has(BP.Cost) && B && B->CanPlace(Blueprint, HP);
	return true;
}

void AEyeSurvivor::UpdateBuild(float Dt)
{
	// (Claude di Simo) ai comandi B e' l'elenco delle battaglie: non deve accendere di nascosto la costruzione (poi, sceso, non sparavi piu')
	const bool bHandsBusy = bRiding || Driving.IsValid() || PassengerOf.IsValid() || AEyeWingShip::PilotedBy(this) != nullptr;
	if (bHandsBusy) { bBuildMode = false; In.bBuild = false; }
	// tasto destro, 1-8 o R: si riprende l'arma
	if (bBuildMode && !In.bBuild && (In.bAim || In.bCastPower || In.SelectWeapon >= 0 || In.bReload))
	{
		bBuildMode = false;
		ShowMessage(TEXT("ARMA IN MANO"), 1.2f);
		Sfx2D(this, TEXT("weapon_switch"), 0.5f, 1.f);
	}
	if (In.bBuild && !bDead)
	{
		bBuildMode = !bBuildMode;
		ShowMessage(bBuildMode ? FString::Printf(TEXT("COSTRUISCI: %s   (rotella cambia, clic piazza, B esce)"), EyeItems::Blueprint(Blueprint).Name) : FString(TEXT("BASTA COSTRUIRE")), 2.f);
		Sfx2D(this, TEXT("weapon_switch"), 0.5f, 0.8f);
	}
	if (!Ghost)
	{
		Ghost = NewObject<UStaticMeshComponent>(this);
		Ghost->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		Ghost->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle")));
		Ghost->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ghost->SetAbsolute(true, true, true);
		Ghost->SetCastShadow(false);
		Ghost->RegisterComponent();
	}
	FVector Pos = FVector::ZeroVector, Size = FVector(100.f);
	bool bOk = false;
	const bool bShow = bBuildMode && !IsInMenu() && GetBuildGhost(Pos, Size, bOk);
	Ghost->SetVisibility(bShow);
	if (!bShow)
	{
		// clic nel vuoto: di sicuro volevi sparare
		if (bBuildMode && In.bFirePressed && !IsInMenu()) { ShowMessage(TEXT("STAI COSTRUENDO: TASTO DESTRO O B PER SPARARE"), 2.f); Sfx2D(this, TEXT("empty"), 0.6f); }
		return;
	}
	const FLinearColor C = bOk ? FLinearColor(0.2f, 1.f, 0.35f) : FLinearColor(1.f, 0.15f, 0.1f);
	const float Pulse = 0.25f + 0.1f * FMath::Sin(Time * 6.f);
	Ghost->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Pulse));
	Ghost->SetWorldLocationAndRotation(Pos + FVector(0, 0, EyeItems::Blueprint(Blueprint).Block ? 0.f : Size.Z * 0.5f), FRotator(0.f, Yaw, 0.f));
	Ghost->SetWorldScale3D(Size / 100.f);
	if (In.Scroll != 0)
	{
		SetBlueprint((Blueprint + In.Scroll + B_Num) % B_Num);
		ShowMessage(FString::Printf(TEXT("%s: %s"), EyeItems::Blueprint(Blueprint).Name, *Describe(EyeItems::Blueprint(Blueprint).Cost)), 2.f);
	}
	if (In.bFirePressed)
	{
		const FBlueprint& BP = EyeItems::Blueprint(Blueprint);
		if (!bOk)
		{
			ShowMessage(Inv.Has(BP.Cost) ? FString(TEXT("NON QUI")) : FString::Printf(TEXT("SERVE: %s"), *Describe(BP.Cost)), 1.5f);
			Sfx2D(this, TEXT("empty"), 0.6f);
			return;
		}
		bool bPlaced = false;
		if (BP.Block)
		{
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
			{
				W->SetVoxel(AEyeVoxelWorld::ToVoxel(Pos), BP.Block);
				bPlaced = true;
			}
		}
		else if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
		{
			bPlaced = B->Place(Blueprint, Pos, Yaw + 180.f);
		}
		if (bPlaced)
		{
			Inv.Pay(BP.Cost);
			Sfx2D(this, TEXT("build"), 0.8f, FMath::FRandRange(0.9f, 1.1f));
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos, 3, 30.f, FLinearColor(0.4f, 0.38f, 0.35f), 1.f, 60.f); }
		}
	}
}

// ----------------------------------------------------------------------
// Poteri
// ----------------------------------------------------------------------
void AEyeSurvivor::SetPowerHand(bool bOn)
{
	bOn = bOn && !(LostLimbs & EyeLimb::ArmR) && !(!bRemote && EyeFrontline::On(this));   // i poteri sono solo della campagna
	if (bOn == bPowerHand) { return; }
	bPowerHand = bOn;
	HandRaise = 0.f;
	SwitchTimer = 0.f;
	Sfx2D(this, bOn ? TEXT("power_eye") : TEXT("weapon_switch"), bOn ? 0.35f : 0.5f, bOn ? 1.6f : 1.f);
	RefreshViewModel();
}

void AEyeSurvivor::HitStop(float Seconds)
{
	if (GetNetMode() != NM_Standalone || bRemote) { return; }
	if (AWorldSettings* WS = GetWorldSettings())
	{
		WS->SetTimeDilation(0.12f);
		HitStopUntil = FPlatformTime::Seconds() + Seconds;
	}
}

void AEyeSurvivor::DiaryAdd(const TCHAR* Key, int32 Add)
{
	// stessi conti che legge la pagina DIARIO del menu (GameUserSettings, sezione EyeInTheSky)
	if (!GConfig) { return; }
	int32 V = 0;
	GConfig->GetInt(TEXT("EyeInTheSky"), Key, V, GGameUserSettingsIni);
	GConfig->SetInt(TEXT("EyeInTheSky"), Key, V + Add, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEyeSurvivor::EyeNotice()
{
	if (bRemote) { return; }
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this)) { Sky->Widen(7.f); }
	Sfx2D(this, TEXT("eye_whisper"), 0.8f, 0.7f);
	Trauma = FMath::Min(1.f, Trauma + 0.3f);
}

// ----------------------------------------------------------------------
// RETE: un potere lanciato da un altro giocatore. Tutti vedono il lampo, il raggio e sentono il suono;
// chi ospita (i nemici sono suoi) applica rallentamenti, spinte, hacking e il risucchio del vortice.
// I danni no: quelli arrivano gia' da soli (EyeNet::ForwardHit).
// ----------------------------------------------------------------------
void AEyeSurvivor::PlayRemotePower(int32 Pw, const FVector& From, const FVector& At)
{
	if (Pw < 0 || Pw >= P_Num) { return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const FLinearColor PC = PowerColor(Pw);
	const bool bHost = GetWorld()->GetNetMode() != NM_Client;
	const FVector Dir = (At - From).GetSafeNormal();
	// la mano dell'altro si accende
	if (FX) { FX->Flash(From, PC, 6.f, 500.f, 0.25f); FX->LightShards(From, 10, PC, 300.f); }
	static const TCHAR* Snd[P_Num] = { TEXT("power_eye"), TEXT("power_blink"), TEXT("power_stop"), TEXT("power_hack"), TEXT("bolt"), TEXT("explosion_far"),
		TEXT("kick_hit"), TEXT("spider_chitter"), TEXT("glass_hit"), TEXT("celestial_charge"), TEXT("celestial_choir"), TEXT("heartbeat") };
	if (S) { S->Play(Snd[Pw], From, 0.9f, 1.f, 6000.f); }
	// i nemici vicini a dove e' arrivato
	int32 NearN = 0;
	auto Near = [&](const FVector& C, float R, TFunctionRef<void(AEyeTerraEnemy*)> Fn)
	{
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && !It->IsAlly() && FVector::Dist(It->GetCenter(), C) < R) { Fn(*It); ++NearN; }
		}
	};
	switch (Pw)
	{
	case P_Blink:
		if (FX) { FX->LightShards(At, 30, PC, 600.f); }
		break;
	case P_Stop:
		if (FX) { FX->LightShards(From, 40, PC, 900.f); }
		if (bHost) { Near(From, 6000.f, [](AEyeTerraEnemy* E) { E->SetSlowed(4.f); }); }
		break;
	case P_Hack:
		if (FX) { FX->Beam(From, At, PC, 6.f, 0.4f); FX->LightShards(At, 16, PC, 400.f); }
		if (bHost)
		{
			AEyeTerraEnemy* Best = nullptr;
			float BD = 400.f;
			Near(At, 400.f, [&](AEyeTerraEnemy* E) { const float D = FVector::Dist(E->GetCenter(), At); if (D < BD && E->GetKind() != EEyeEnemyKind::Mourner) { BD = D; Best = E; } });
			if (Best) { Best->Hack(10.f); }
		}
		break;
	case P_Bolt:
		if (FX) { FX->Beam(From, At, PC, 7.f, 0.22f); FX->Sparks(At, FVector(0, 0, 1), 26, PC, 1100.f); }
		Near(At, 500.f, [bHost](AEyeTerraEnemy* E) { if (bHost) { E->SetSlowed(2.5f); } E->PowerReact(AEyeTerraEnemy::R_Shock, 1.2f); });
		break;
	case P_Fire:
		if (FX) { FX->Tracer(From, At, PC, 9000.f, 10.f); }
		break;
	case P_Push:
		if (FX) { FX->LightShards(From + Dir * 300.f, 30, PC, 1200.f); }
		if (bHost) { Near(At, 800.f, [&](AEyeTerraEnemy* E) { E->Kicked(Dir, this); }); }
		break;
	case P_Swarm: case P_Drain:
		if (FX) { FX->Beam(From, At, PC, 3.f, 0.5f); FX->LightShards(At, 20, PC, 300.f); }
		Near(At, 300.f, [bHost, Pw](AEyeTerraEnemy* E) { if (bHost) { E->SetSlowed(2.5f); } E->PowerReact(Pw == P_Drain ? AEyeTerraEnemy::R_Drain : AEyeTerraEnemy::R_Swarm, 2.5f); });
		break;
	case P_Frost:
		if (FX) { for (int32 k = 1; k <= 6; ++k) { FX->Smoke(From + Dir * (k * 160.f), 1, 40.f + k * 12.f, FLinearColor(0.8f, 0.93f, 1.f, 0.5f), 0.9f, 0.f); } }
		Near(At, 900.f, [bHost](AEyeTerraEnemy* E) { if (bHost) { E->SetSlowed(5.f); } E->PowerReact(AEyeTerraEnemy::R_Frozen, 4.f); });
		break;
	case P_Vortex:
		if (FX) { FX->Tracer(From, At, PC, 9000.f, 10.f); }
		VortexPos = At;
		VortexTime = 2.5f;   // UpdateSwarm (anche per chi e' lontano) tira i nemici; l'esplosione la fa chi l'ha lanciato
		break;
	case P_Shield:
		ShieldTime = 6.f;
		if (FX) { FX->LightShards(GetActorLocation() + FVector(0, 0, 100.f), 40, PC, 600.f); }
		break;
	default:
		if (FX) { FX->LightShards(From, 20, PC, 500.f); }
		break;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeRemotePower: %s da un altro giocatore, chi ospita %d, nemici toccati %d"), PowerName(Pw), bHost ? 1 : 0, NearN);
}

// ----------------------------------------------------------------------
// COMBINAZIONI DEI POTERI
//  FRANTUMATO       Gelo, poi Telecinesi o Fulmine: il nemico congelato va in pezzi
//  SCIOLTO          Gelo, poi Fiamma: il ghiaccio esplode in vapore bollente
//  TEMPESTA         Fulmine mentre c'e' un Vortice: la scarica colpisce tutti quelli risucchiati
//  TORNADO DI FUOCO Fiamma dentro il Vortice: il vortice brucia ed esplode molto piu' forte
//  SCIAME IN FIAMME Fiamma su chi ha lo Sciame addosso: gli insetti bruciano e il fuoco salta ai vicini
// ----------------------------------------------------------------------
void AEyeSurvivor::MarkEnemy(AEyeTerraEnemy* E, int32 Kind, float Secs)
{
	if (!E || Kind < 0 || Kind > 2) { return; }
	for (FEyePowerMark& M : PowerMarks)
	{
		if (M.E.Get() == E) { M.T[Kind] = FMath::Max(M.T[Kind], Secs); return; }
	}
	FEyePowerMark M;
	M.E = E;
	M.T[Kind] = Secs;
	PowerMarks.Add(M);
}

bool AEyeSurvivor::HasMark(const AEyeTerraEnemy* E, int32 Kind) const
{
	if (!E || Kind < 0 || Kind > 2) { return false; }
	for (const FEyePowerMark& M : PowerMarks)
	{
		if (M.E.Get() == E) { return M.T[Kind] > 0.f; }
	}
	return false;
}

void AEyeSurvivor::ClearMark(const AEyeTerraEnemy* E, int32 Kind)
{
	for (FEyePowerMark& M : PowerMarks)
	{
		if (M.E.Get() == E && Kind >= 0 && Kind <= 2) { M.T[Kind] = 0.f; }
	}
}

void AEyeSurvivor::PowerCombo(const TCHAR* Name, const FVector& At, const FLinearColor& C)
{
	PowerComboText = FString::Printf(TEXT("COMBO: %s!"), Name);
	PowerComboTime = 1.8f;
	PowerComboColor = C;
	AddPowerEnergy(15.f);   // il premio: un po' di energia
	HitStop(0.08f);
	Trauma = FMath::Min(1.f, Trauma + 0.4f);
	HitMarker = 0.3f;
	DiaryAdd(TEXT("Diario.Combo"));
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bell"), 0.7f, 1.5f); S->Play(TEXT("explosion_near"), At, 0.6f, 1.3f, 8000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(At, C, 14.f, 1400.f, 0.3f); }
	UE_LOG(LogTemp, Display, TEXT("EyeCombo: %s"), Name);
}

void AEyeSurvivor::Shatter(AEyeTerraEnemy* E)
{
	if (!E || E->IsDead()) { return; }
	const FVector C = E->GetCenter();
	ClearMark(E, PM_Frozen);
	FDamageEvent Ev;
	E->TakeDamage(120.f + PowerLv(P_Frost) * 40.f, Ev, GetController(), this);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FLinearColor Ice(0.7f, 0.95f, 1.f);
		FX->LightShards(C, 30, Ice, 800.f);
		FX->Debris(C, FLinearColor(0.75f, 0.9f, 1.f), 24, FVector(0, 0, 300.f), 900.f, 4.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("glass_hit"), C, 1.f, 0.6f, 6000.f); }
	PowerCombo(TEXT("FRANTUMATO"), C, FLinearColor(0.7f, 0.95f, 1.f));
}

// i segni passano col tempo; chi brucia prende danno, chi e' congelato fuma di freddo
void AEyeSurvivor::UpdatePowerMarks(float Dt)
{
	PowerComboTime = FMath::Max(0.f, PowerComboTime - Dt);
	RankUpTime = FMath::Max(0.f, RankUpTime - Dt);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = PowerMarks.Num() - 1; i >= 0; --i)
	{
		FEyePowerMark& M = PowerMarks[i];
		AEyeTerraEnemy* E = M.E.Get();
		if (!E || E->IsDead()) { PowerMarks.RemoveAtSwap(i); continue; }
		const FVector C = E->GetCenter();
		if (M.T[PM_Frozen] > 0.f)
		{
			E->SetSlowed(0.3f);
			E->PowerReact(AEyeTerraEnemy::R_Frozen, 0.25f);   // REAZIONE: azzurro e fermo
			if (FX && FMath::FRand() < Dt * 6.f) { FX->LightShards(C + FMath::VRand() * 40.f, 2, FLinearColor(0.7f, 0.95f, 1.f), 80.f); }
		}
		if (M.T[PM_Burning] > 0.f) { E->PowerReact(AEyeTerraEnemy::R_Burning, 0.25f); }
		if (M.T[PM_Swarmed] > 0.f) { E->PowerReact(AEyeTerraEnemy::R_Swarm, 0.25f); }
		if (M.T[PM_Burning] > 0.f && !bRemote)
		{
			FDamageEvent Ev;
			E->TakeDamage((12.f + PowerLv(P_Fire) * 4.f) * Dt, Ev, GetController(), this);
			if (FX && FMath::FRand() < Dt * 10.f) { FX->Sparks(C + FMath::VRand() * 30.f, FVector(0, 0, 1), 4, PowerColor(P_Fire), 300.f); }
			if (FX && FMath::FRand() < Dt * 3.f) { FX->Smoke(C, 1, 50.f, FLinearColor(0.1f, 0.08f, 0.06f, 0.6f), 1.5f, 80.f); }
		}
		bool bAny = false;
		for (float& T : M.T) { T = FMath::Max(0.f, T - Dt); bAny |= T > 0.f; }
		if (!bAny) { PowerMarks.RemoveAtSwap(i); }
	}
}

// una fiamma e' esplosa in At (raggio Rad): cerca le combinazioni
void AEyeSurvivor::FireCombos(const FVector& At, float Rad)
{
	// TORNADO DI FUOCO
	if (VortexTime > 0.f && !bVortexFire && FVector::Dist(At, VortexPos) < 1000.f)
	{
		bVortexFire = true;
		PowerCombo(TEXT("TORNADO DI FUOCO"), VortexPos, PowerColor(P_Fire));
	}
	bool bMelt = false, bBees = false;
	FVector MeltAt = At, SwarmAt = At;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsAlly()) { continue; }
		const float D = FVector::Dist(It->GetCenter(), At);
		if (D > FMath::Max(Rad * 1.6f + 150.f, 500.f)) { continue; }   // anche se vicino a te l'esplosione e' piccola
		FDamageEvent Ev;
		if (HasMark(*It, PM_Frozen))
		{
			// SCIOLTO: il ghiaccio diventa vapore bollente
			ClearMark(*It, PM_Frozen);
			It->TakeDamage(80.f + PowerLevel * 25.f, Ev, GetController(), this);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(It->GetCenter(), 6, 120.f, FLinearColor(0.9f, 0.9f, 0.95f, 0.6f), 2.5f, 120.f); }
			bMelt = true;
			MeltAt = It->GetCenter();
		}
		if (HasMark(*It, PM_Swarmed))
		{
			// SCIAME IN FIAMME: chi ha gli insetti addosso prende fuoco, e il fuoco salta ai vicini
			ClearMark(*It, PM_Swarmed);
			It->TakeDamage(50.f + PowerLevel * 15.f, Ev, GetController(), this);
			for (TActorIterator<AEyeTerraEnemy> J(GetWorld()); J; ++J)
			{
				if (!J->IsDead() && !J->IsAlly() && FVector::Dist(J->GetCenter(), It->GetCenter()) < 700.f) { MarkEnemy(*J, PM_Burning, 5.f); }
			}
			bBees = true;
			SwarmAt = It->GetCenter();
		}
		else
		{
			MarkEnemy(*It, PM_Burning, 2.5f);   // la fiamma lascia bruciare un po'
		}
	}
	if (bMelt) { PowerCombo(TEXT("SCIOLTO"), MeltAt, FLinearColor(1.f, 0.85f, 0.7f)); }
	if (bBees) { PowerCombo(TEXT("SCIAME IN FIAMME"), SwarmAt, FLinearColor(1.f, 0.6f, 0.1f)); }
}

// ----------------------------------------------------------------------
// LOCK ON: alla guida (nave-casa o navetta) il tasto destro aggancia la nave nemica piu' vicina al mirino;
// un altro tocco la sgancia. Agganciata: i cannoni mirano dove SARA' e la nave la segue piano.
// ----------------------------------------------------------------------
bool AEyeSurvivor::LockAim(const FVector& From, const FVector& ShooterVel, float ProjSpeed, FVector& OutPoint) const
{
	if (!bLockOn || ProjSpeed <= 0.f) { return false; }
	// due passi bastano: il tempo di volo dipende da dove sara'
	FVector P = LockPos;
	for (int32 k = 0; k < 2; ++k)
	{
		const float T = FVector::Dist(From, P) / ProjSpeed;
		P = LockPos + (LockVel - ShooterVel) * T;
	}
	OutPoint = P;
	return true;
}

void AEyeSurvivor::UpdateLockOn(float Dt)
{
	if (bRemote) { return; }
	// -EyeLockTest: navetta nello spazio, una pattuglia, aggancio col "tasto destro", foto, sgancio
	static const bool bLockTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLockTest"));
	bool bTestPress = false;
	if (bLockTest)
	{
		static int32 LS = 0;
		const float Tm = GetWorld()->GetTimeSeconds();
		AEyeSpaceHazards* LHz = AEyeSpaceHazards::Get(this);
		AEyeTerraBase* LB = AEyeTerraBase::Get(this);
		if (LS == 0 && Tm > 20.f && LB) { LB->DebugLaunch(this); LS = 1; }
		else if (LS == 1 && Tm > 23.f && LB) { LB->DebugSetShipOffset(FVector(0.f, 0.f, 2500000.f)); LS = 10; }
		else if (LS == 10 && Tm > 26.f) { if (LHz) { LHz->SpawnPatrol((Faction + 1) % 3, false); } LS = 2; }
		else if (LS == 2 && Tm > 29.f)
		{
			TArray<TPair<FVector, FVector>> F;
			if (LHz) { LHz->GetFighterMotion(F); }
			const AEyeTerraBase* LW = LB && LB->IsFlying() ? LB : nullptr;
			if (F.Num() > 0 && LW) { const FRotator R = (F[0].Key - LW->GetShipCenter()).Rotation(); Yaw = R.Yaw; Pitch = R.Pitch; }
			UE_LOG(LogTemp, Display, TEXT("EyeLockTest: caccia %d, in volo %d"), F.Num(), LW ? 1 : 0);
			LS = 3;
		}
		else if (LS == 3 && Tm > 30.5f) { bTestPress = true; LS = 4; }
		else if (LS == 4 && Tm > 33.f)
		{
			FVector AimP = FVector::ZeroVector;
			const AEyeTerraBase* LW = LB && LB->IsFlying() ? LB : nullptr;
			const bool bAim = LW && LockAim(LW->GetShipCenter(), LW->GetShipVelocity(), 16000.f, AimP);
			UE_LOG(LogTemp, Display, TEXT("EyeLockTest: agganciato %d, distanza %.0f m, mira calcolata %d"), bLockOn ? 1 : 0, LW ? FVector::Dist(LockPos, LW->GetShipCenter()) / 100.f : -1.f, bAim ? 1 : 0);
			FScreenshotRequest::RequestScreenshot(TEXT("EyeLockOn"), true, false);
			LS = 5;
		}
		else if (LS == 5 && Tm > 34.f) { bTestPress = bLockOn; LS = 6; }
		else if (LS == 6 && Tm > 35.f) { UE_LOG(LogTemp, Display, TEXT("EyeLockTest: dopo il secondo tocco agganciato %d"), bLockOn ? 1 : 0); FGenericPlatformMisc::RequestExit(false); LS = 7; }
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	const AEyeWingShip* WS = AEyeWingShip::PilotedBy(this);
	const bool bHelm = !bDead && (WS || (B && B->IsFlying() && B->GetPilot() == this));
	if (!bHelm || !PC)
	{
		if (bLockOn) { bLockOn = false; LockActor.Reset(); }
		return;
	}
	const FVector ShipPos = WS ? WS->GetActorLocation() : B->GetShipCenter();
	// i bersagli: navi pirata e caccia delle pattuglie
	TArray<TPair<FVector, FVector>> Tg;
	TArray<AActor*> TgActor;
	for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
	{
		if (It->IsSinking()) { continue; }
		Tg.Add(TPair<FVector, FVector>(It->GetCenter(), It->GetVel()));
		TgActor.Add(*It);
	}
	if (const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this))
	{
		const int32 N0 = Tg.Num();
		Hz->GetFighterMotion(Tg);
		for (int32 i = N0; i < Tg.Num(); ++i) { TgActor.Add(nullptr); }
	}
	const bool bPress = bTestPress || (!IsInMenu() && PC->WasInputKeyJustPressed(EKeys::RightMouseButton));
	if (bPress && bLockOn)
	{
		bLockOn = false;
		LockActor.Reset();
		Sfx2D(this, TEXT("weapon_switch"), 0.5f, 0.8f);
		ShowMessage(TEXT("BERSAGLIO SGANCIATO"), 1.f);
		return;
	}
	if (bPress && !bLockOn)
	{
		// il piu' vicino al centro del mirino, entro 25 gradi e 1,2 km
		const FVector Eye = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : ShipPos;
		const FVector Look = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Vector() : FRotator(Pitch, Yaw, 0.f).Vector();
		int32 Best = -1;
		float BestDot = FMath::Cos(FMath::DegreesToRadians(25.f));
		for (int32 i = 0; i < Tg.Num(); ++i)
		{
			if (FVector::Dist(Tg[i].Key, ShipPos) > 120000.f) { continue; }
			const float Dot = FVector::DotProduct((Tg[i].Key - Eye).GetSafeNormal(), Look);
			if (Dot > BestDot) { BestDot = Dot; Best = i; }
		}
		if (Best < 0)
		{
			ShowMessage(TEXT("NESSUNA NAVE NEMICA NEL MIRINO"), 1.f);
			Sfx2D(this, TEXT("empty"), 0.5f, 1.f);
			return;
		}
		bLockOn = true;
		LockPos = Tg[Best].Key;
		LockVel = Tg[Best].Value;
		LockActor = TgActor[Best];
		Sfx2D(this, TEXT("pin"), 0.7f, 1.4f);
		ShowMessage(TEXT("BERSAGLIO AGGANCIATO  -  I CANNONI MIRANO DA SOLI"), 1.5f);
		return;
	}
	if (!bLockOn) { return; }
	// seguire il bersaglio: la nave pirata per nome, il caccia per dove doveva essere
	if (AActor* A = LockActor.Get())
	{
		const AEyeSpacePirateShip* Pi = Cast<AEyeSpacePirateShip>(A);
		if (!Pi || Pi->IsSinking()) { bLockOn = false; }
		else { LockPos = Pi->GetCenter(); LockVel = Pi->GetVel(); }
	}
	else if (LockActor.IsStale() || LockActor.IsValid())
	{
		bLockOn = false;   // la nave pirata non c'e' piu'
	}
	else
	{
		const FVector Want = LockPos + LockVel * Dt;
		int32 Best = -1;
		float BestD = 4000.f;
		for (int32 i = 0; i < Tg.Num(); ++i)
		{
			if (TgActor[i]) { continue; }
			const float D = FVector::Dist(Tg[i].Key, Want);
			if (D < BestD) { BestD = D; Best = i; }
		}
		if (Best < 0) { bLockOn = false; }
		else { LockPos = Tg[Best].Key; LockVel = Tg[Best].Value; }
	}
	if (bLockOn && FVector::Dist(LockPos, ShipPos) > 160000.f) { bLockOn = false; }
	if (!bLockOn)
	{
		ShowMessage(TEXT("BERSAGLIO PERSO"), 1.f);
		Sfx2D(this, TEXT("weapon_switch"), 0.5f, 0.7f);
		return;
	}
	// la nave lo segue piano (se muovi il mouse comandi tu)
	if (In.Look.Size() < 2.f)
	{
		const FRotator To = (LockPos - ShipPos).Rotation();
		Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(To.Yaw - Yaw), Dt, 1.6f);
		Pitch = FMath::FInterpTo(Pitch, FMath::Clamp(To.Pitch, -80.f, 80.f), Dt, 1.6f);
	}
}

void AEyeSurvivor::ShowPlanetTitle()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastTitle < 20.f || bRemote) { return; }
	LastTitle = Now;
	const int32 PIdx = EyeTerra::PlanetAtWorld(GetActorLocation().X);
	const EyeTerra::FPlanetInfo& PInfo = EyeTerra::Planet(PIdx);
	TitleName = PInfo.Name.ToUpper();
	TitleSub = PInfo.Desc;
	TitleTime = 0.f;
	Sfx2D(this, TEXT("power_stop"), 0.45f, 0.55f);
	// il diario: un atterraggio in piu', e questo mondo segnato
	DiaryAdd(TEXT("Diario.Atterraggi"));
	if (PIdx >= 0 && PIdx < EyeTerra::SystemCount)
	{
		int32 Seen = 0;
		if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Diario.Pianeti"), Seen, GGameUserSettingsIni); }
		if ((Seen & (1 << PIdx)) == 0) { DiaryAdd(TEXT("Diario.Pianeti"), 1 << PIdx); }
	}
	// IL RAGNO COMPAGNO: una frase sua per ogni pianeta
	static const TCHAR* Lines[] = {
		TEXT("Casa. Cenere, occhi e citta' morte. Mi era mancata, quasi."),
		TEXT("Ruggine. Se si alza la sabbia, stammi vicino: io vedo coi sensori, tu no."),
		TEXT("Gran Banda. Le isole volano e le bestie sono grosse come la nave. Non toccare niente che respira."),
		TEXT("Corona. Qui comandano i Fedeli. Sorridi e tieni il dito sul grilletto."),
		TEXT("Gelo. I miei giunti odiano il freddo. Muoviti, che se ti fermi ti fermi per sempre."),
		TEXT("Velo. L'aria e' gialla e fa male. Respira poco e spara tanto."),
		TEXT("Brace. Lava a destra, lava a sinistra. Io le zampe non me le brucio, tu fai come vuoi."),
		TEXT("Selva. La foresta ci guarda. Non e' un modo di dire."),
		TEXT("Ossario. La terra si muove da sola: sotto c'e' la regina. Che schifo."),
		TEXT("Abisso. Qui finisce la mappa. Non so cosa ci aspetta, e non mi piace non saperlo."),
	};
	// (Claude di Simo) sulle lune: la gravita' bassa
	if (EyeTerra::IsMoon(PIdx))
	{
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(FString::Printf(TEXT("%s. Qui pesi un quarto: salta piano, o ti riprendo in orbita. La base e' al centro."), *PInfo.Name)); }
		return;
	}
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		Bot->Say(PIdx >= 0 && PIdx < (int32)UE_ARRAY_COUNT(Lines) ? FString(Lines[PIdx]) : FString::Printf(TEXT("%s. Mai visto. Scendo io per primo? No, scendi tu."), *PInfo.Name));
	}
}

// i nemici davanti: il piu' vicino al centro del mirino, entro un cono
static AEyeTerraEnemy* PowerTargetIn(UWorld* World, const FVector& Eye, const FVector& Fwd, float Range, float MinDot, const TArray<AEyeTerraEnemy*>* Skip)
{
	AEyeTerraEnemy* Best = nullptr;
	float BestScore = -1.f;
	for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It)
	{
		if (It->IsDead() || It->IsAlly() || (Skip && Skip->Contains(*It))) { continue; }
		const FVector To = It->GetCenter() - Eye;
		const float D = To.Size();
		if (D > Range || D < 1.f) { continue; }
		const float Dot = FVector::DotProduct(To / D, Fwd);
		if (Dot < MinDot) { continue; }
		const float Score = Dot - D / Range * 0.05f;
		if (Score > BestScore) { BestScore = Score; Best = *It; }
	}
	return Best;
}

// AIUTO ALLA MIRA: se nel mirino stretto non c'e' nessuno, si prova piu' largo (e un po' piu' lontano)
static AEyeTerraEnemy* PowerTarget(UWorld* World, const FVector& Eye, const FVector& Fwd, float Range, float MinDot, const TArray<AEyeTerraEnemy*>* Skip = nullptr)
{
	if (AEyeTerraEnemy* T = PowerTargetIn(World, Eye, Fwd, Range, MinDot, Skip)) { return T; }
	return PowerTargetIn(World, Eye, Fwd, Range * 1.25f, FMath::Min(MinDot, 0.8f), Skip);
}

static AEyeTerraEnemy* NearestEnemy(UWorld* World, const FVector& From, float Range, const TArray<AEyeTerraEnemy*>& Skip)
{
	AEyeTerraEnemy* Best = nullptr;
	float BestD = Range;
	for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It)
	{
		if (It->IsDead() || It->IsAlly() || Skip.Contains(*It)) { continue; }
		const float D = FVector::Dist(It->GetCenter(), From);
		if (D < BestD) { BestD = D; Best = *It; }
	}
	return Best;
}

void AEyeSurvivor::UpdatePowers(float Dt)
{
	for (float& Cd : PowerCD) { Cd = FMath::Max(0.f, Cd - Dt); }
	TickPowerSave(Dt);
	UpdateEditorView(Dt);   // (Claude di Simo) negli editor i nemici vicini non coprono la visuale
	UpdateGunKits(Dt);   // (Claude di Simo) il modello base resta nascosto sotto quello dell arma
	// ENERGIA: dopo un attimo risale da sola (piu' in fretta col livello dei poteri)
	if (EnergyWait > 0.f) { EnergyWait -= Dt; }
	else if (PowerEnergy < 100.f) { PowerEnergy = FMath::Min(100.f, PowerEnergy + (9.f + 2.f * PowerLevel) * Dt * (EyePrizes::Has(this, GetFaction(), EyePrizes::Crystals) ? 1.8f : 1.f)); /* i Cristalli di Gelo */ }
	EyeVision = FMath::Max(0.f, EyeVision - Dt);
	CastAnim = FMath::Max(0.f, CastAnim - Dt);
	if (TitleTime >= 0.f) { TitleTime += Dt; if (TitleTime > 6.f) { TitleTime = -1.f; } }
	UpdateSwarm(Dt);
	// -EyeNetPowerTest: chi ENTRA lancia quattro poteri; chi ospita scrive cosa riceve (EyeRemotePower)
	static const bool bNetPowTest = FParse::Param(FCommandLine::Get(), TEXT("EyeNetPowerTest"));
	if (bNetPowTest && !bRemote && GetWorld()->GetNetMode() == NM_Client)
	{
		static int32 NS = 0;
		static float NNext = 35.f;
		const float Tm = GetWorld()->GetTimeSeconds();
		static const int32 Seq[4] = { P_Stop, P_Push, P_Frost, P_Vortex };
		if (NS < 4 && Tm > NNext)
		{
			CurrentPower = Seq[NS];
			PowerCD[CurrentPower] = 0.f;
			PowerEnergy = 100.f;
			SetPowerHand(true);
			UsePower();
			UE_LOG(LogTemp, Display, TEXT("EyeNetPowerTest: lanciato %s"), PowerName(CurrentPower));
			++NS;
			NNext = Tm + 1.5f;
		}
		else if (NS == 4 && Tm > NNext + 4.f) { FGenericPlatformMisc::RequestExit(false); NS = 5; }
	}
	// -EyeHandTest: la mano dei poteri delle tre fazioni, una foto ciascuna (a meta' lancio)
	static const bool bHandTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHandTest"));
	if (bHandTest && !bRemote)
	{
		static int32 HS = 0;
		static float HNext = 20.f;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > HNext)
		{
			// (Claude di Manu) per fazione: la mano aperta, il pugno (Sanguisuga), poi l'arma in mano
			const int32 Fz = HS / 6, Sub = HS % 6;
			// (Claude di Manu) e poi le gambe: guardando in basso, una foto per fazione
			if (HS >= 18 && HS < 24)
			{
				const int32 Gz = (HS - 18) / 2;
				if ((HS - 18) % 2 == 0) { ApplyFactionLook(Gz); SetPowerHand(false); Pitch = -72.f; HNext = Tm + 1.6f; }
				else { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeHand_%d_gambe"), Gz), true, false); HNext = Tm + 0.6f; }
				++HS;
				return;
			}
			if (HS >= 24) { FGenericPlatformMisc::RequestExit(false); }
			else if (Sub == 0) { ApplyFactionLook(Fz); CurrentPower = (Fz == 0) ? P_Bolt : (Fz == 1 ? P_Fire : P_Swarm); SetPowerHand(true); Pitch = -10.f; HNext = Tm + 1.6f; }
			else if (Sub == 2) { CurrentPower = P_Drain; HNext = Tm + 1.2f; }
			else if (Sub == 4) { SetPowerHand(false); Pitch = -4.f; HNext = Tm + 1.6f; }
			else { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeHand_%d_%s"), Fz, Sub == 1 ? TEXT("aperta") : (Sub == 3 ? TEXT("pugno") : TEXT("arma"))), true, false); HNext = Tm + 0.6f; }
			++HS;
		}
	}
	// PROVA (Claude di Manu) -EyeCorpoMioTest: per fazione il piccone in mano (fermo, alzato, colpo) e il proprio corpo guardando in basso
	static const bool bMyBody = FParse::Param(FCommandLine::Get(), TEXT("EyeCorpoMioTest"));
	if (bMyBody && !bRemote)
	{
		static int32 Only = -1;   // -EyeFz=n: una fazione sola
		static int32 BS = FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Only) ? Only * 28 : 0;
		static float BNext = 20.f;
		static bool bDown = false;
		static FString Tag;
		static const bool bPickOnly = FParse::Param(FCommandLine::Get(), TEXT("EyeSoloPiccone"));
		static UPointLightComponent* Lamp = nullptr;
		if (!Lamp && Camera)
		{
			// una lampada solo per la prova: si parte in un posto buio
			FParse::Value(FCommandLine::Get(), TEXT("EyeTag="), Tag);
			Lamp = NewObject<UPointLightComponent>(this);
			Lamp->SetupAttachment(Camera); Lamp->SetRelativeLocation(FVector(2.f, -6.f, 14.f)); Lamp->SetCastShadows(false);
			Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetIntensity(6.f); Lamp->SetAttenuationRadius(700.f);
			Lamp->RegisterComponent();
		}
		const float Tm = GetWorld()->GetTimeSeconds();
		const int32 Fz = BS / 28, Sub = BS % 28;
		bTestCrouch = bDown;
		Health = 100.f;
		if (Fz < 3) { if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { if (TS->GetFaction() != Fz) { TS->SetFaction(Fz); } } }
		if (Tm > BNext)
		{
			static const TCHAR* Names[14] = { TEXT("piccone"), TEXT("alzato"), TEXT("colpo"), TEXT("giu"), TEXT("sotto"), TEXT("piedi"), TEXT("chino"), TEXT("cammina"), TEXT("cammina2"), TEXT("ferito"), TEXT("arma"), TEXT("fuori"), TEXT("fuoricorre"), TEXT("fuoriferito") };
			if (Fz >= 3 || (Only >= 0 && Fz > Only)) { UE_LOG(LogTemp, Display, TEXT("EyeCorpoMioTest: fine")); FGenericPlatformMisc::RequestExit(false); BNext = Tm + 99.f; return; }
			BNext = Tm + 0.5f;
			if (Sub % 2)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mio%s_%d_%d_%s"), *Tag, Fz, Sub / 2, Names[Sub / 2]), true, false);
				if (Sub == 9)
				{
					TInlineComponentArray<UStaticMeshComponent*> Mine(this);
					for (UStaticMeshComponent* M : Mine) { if (M->IsVisible() && !M->bHiddenInGame && !M->bOwnerNoSee && M->GetStaticMesh()) { UE_LOG(LogTemp, Display, TEXT("EyeMiei: %s sotto %s, %s dagli occhi, grande %.0f"), *M->GetStaticMesh()->GetName(), M->GetAttachParent() ? *M->GetAttachParent()->GetName() : TEXT("-"), *Camera->GetComponentTransform().InverseTransformPosition(M->Bounds.Origin).ToCompactString(), M->Bounds.SphereRadius); } }
				}
				UE_LOG(LogTemp, Display, TEXT("EyeCorpoMioTest: %d %s, occhi a %.0f, colpo %.2f"), Fz, Names[Sub / 2], EyeHeight, SwingTime);
			}
			else if (Sub == 0) { bDown = false; SetPowerHand(false); SwitchTo(3); Pitch = -8.f; BNext = Tm + 2.5f; }
			else if (Sub == 2) { SwingTime = 0.42f; BNext = Tm + 0.07f; }
			else if (Sub == 4) { SwingTime = 0.42f; BNext = Tm + 0.24f; }
			else if (Sub == 6) { SwitchTo(1); Pitch = -45.f; BNext = Tm + 1.4f; }
			else if (Sub == 8) { Pitch = -66.f; BNext = Tm + 1.f; }
			else if (Sub == 10) { Pitch = -88.f; BNext = Tm + 1.f; }
			else if (Sub == 12) { bDown = true; Pitch = -70.f; BNext = Tm + 1.4f; }
			else if (Sub == 14) { bDown = false; bTestWalk = true; Pitch = -74.f; BNext = Tm + 0.9f;
				float Far = -1.f;
				const float Y0 = Yaw;
				for (int32 q = 0; q < 16; ++q)
				{
					FHitResult Ht; FCollisionQueryParams Qp; Qp.AddIgnoredActor(this);
					const FVector A0 = GetActorLocation() + FVector(0, 0, 60.f);
					const float Dq = GetWorld()->LineTraceSingleByChannel(Ht, A0, A0 + FRotator(0.f, Y0 + q * 22.5f, 0.f).Vector() * 900.f, ECC_Visibility, Qp) ? Ht.Distance : 900.f;
					if (Dq > Far) { Far = Dq; Yaw = Y0 + q * 22.5f; }
				}
			 }
			else if (Sub == 16) { BNext = Tm + 0.22f; }
			else if (Sub == 18)
			{
				bTestWalk = false; Pitch = -84.f; BNext = Tm + 1.2f;
				const FTransform Me(FRotator(0.f, Yaw, 0.f), GetActorLocation());
				for (const FVector& P : { FVector(12.f, 8.f, 70.f), FVector(14.f, -11.f, 40.f), FVector(14.f, 4.f, 104.f) }) { AddHole(Me.TransformPosition(P), 14.f); }
			}
			else if (Sub == 20) { Holes.Reset(); Pitch = -12.f; BNext = Tm + 1.f; }
			else if (Sub == 22) { bThirdPerson = true; Yaw += 150.f; Pitch = -8.f; BNext = Tm + 1.8f; }
			else if (Sub == 24) { bTestWalk = true; BNext = Tm + 1.4f; }
			else
			{
				bTestWalk = false; BNext = Tm + 1.f;
				const FTransform Me(FRotator(0.f, Yaw, 0.f), GetActorLocation());
				for (const FVector& P : { FVector(-12.f, 11.f, 70.f), FVector(-14.f, -6.f, 118.f), FVector(2.f, 28.f, 120.f) }) { AddHole(Me.TransformPosition(P), 14.f); }
			}
			if (Sub == 27) { bThirdPerson = false; Holes.Reset(); }
			++BS;
			if (bPickOnly && BS % 28 == 6) { BS += 22; }
		}
	}
	// PROVA (Claude di Manu) -EyePicconeTest [-EyeFz=n]: tre operai nemici davanti (due Fedeli, uno Fnord o rosso), i tre colpi uno dopo l'altro, poi sui corpi a terra
	static const bool bPickTest = FParse::Param(FCommandLine::Get(), TEXT("EyePicconeTest"));
	if (bPickTest && !bRemote)
	{
		static int32 PS = 0;
		static float PNext = 20.f;
		static FVector Spot;
		AEyeHorde* H = AEyeHorde::Get(this);
		const float Tm = GetWorld()->GetTimeSeconds();
		Health = 100.f;
		int32 Fz = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz);
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { if (TS->GetFaction() != Fz) { TS->SetFaction(Fz); } }
		if (H && Tm > PNext)
		{
			auto Shot = [Fz](const TCHAR* Nm) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Picc%d_%s"), Fz, Nm), true, false); };
			auto Tell = [H](const TCHAR* Nm)
			{
				for (const AEyeHorde::FPuppet& P : H->Puppets) { UE_LOG(LogTemp, Display, TEXT("EyePicconeTest %s: %s"), Nm, *H->DebugSay(P.I)); }
			};
			static const TCHAR* Phase[3] = { TEXT("a"), TEXT("b"), TEXT("c") };
			if (PS == 0)
			{
				SetPowerHand(false); SwitchTo(3); Pitch = -14.f;
				UPointLightComponent* Lp = NewObject<UPointLightComponent>(this);
				Lp->SetupAttachment(Camera); Lp->SetRelativeLocation(FVector(2.f, -6.f, 14.f)); Lp->SetCastShadows(false);
				Lp->SetIntensityUnits(ELightUnits::Candelas); Lp->SetIntensity(9.f); Lp->SetAttenuationRadius(900.f); Lp->RegisterComponent();
				float Far = -1.f; const float Y0 = Yaw;
				for (int32 q = 0; q < 16; ++q)
				{
					FHitResult Ht; FCollisionQueryParams Qp; Qp.AddIgnoredActor(this);
					const FVector A0 = GetActorLocation();
					const float Dq = GetWorld()->LineTraceSingleByChannel(Ht, A0, A0 + FRotator(0.f, Y0 + q * 22.5f, 0.f).Vector() * 900.f, ECC_Visibility, Qp) ? Ht.Distance : 900.f;
					if (Dq > Far) { Far = Dq; Yaw = Y0 + q * 22.5f; }
				}
				PNext = Tm + 1.f; ++PS;
			}
			else if (PS == 1)
			{
				const FVector F = FRotator(0.f, Yaw, 0.f).Vector(), Rt = FVector::CrossProduct(FVector::UpVector, F);
				const uint8 Sd[3] = { (uint8)(Fz == 1 ? 0 : 1), (uint8)(Fz == 2 ? 0 : 2), 0 };
				Spot = GetActorLocation() - FVector(0, 0, 90.f) + F * 165.f;
				for (int32 k = 0; k < (Fz == 0 ? 2 : 3); ++k)
				{
					AEyeHorde::FPuppet P; P.At = Spot + Rt * (k == 0 ? 0.f : (k == 1 ? 95.f : -95.f)); P.Yaw = Yaw + 180.f;
					P.I = H->DebugUnit(k == 0 ? (Fz == 0 ? 2 : 0) : Sd[k == 1 ? 0 : 1], EyeHordeKind::Worker, P.At);
					if (P.I >= 0) { H->Puppets.Add(P); }
				}
				H->bPuppetFar = true; H->bPuppetHurt = true; H->PuppetSpeed = 0.f;
				PNext = Tm + 2.f; ++PS;
			}
			else if (PS == 2) { Shot(TEXT("0_prima")); Tell(TEXT("prima")); PNext = Tm + 0.8f; ++PS; }
			else if (PS < 3 + 9)
			{
				// un colpo per volta: caricato, preso, finito
				const int32 k = (PS - 3) / 3, Ph = (PS - 3) % 3;
				if (Ph == 0) { if (k > 0) { SwingLast = Tm - 0.5f; } SwingTime = 0.f; Swing(); PNext = Tm + 0.08f; ++PS; return; }
				if (Ph == 1) { Shot(*FString::Printf(TEXT("%d_alza"), k + 1)); PNext = Tm + 0.13f; ++PS; return; }
				Shot(*FString::Printf(TEXT("%d_prende"), k + 1)); Tell(Phase[k]); PNext = Tm + 0.8f; ++PS;
			}
			else if (PS == 12) { Pitch = -40.f; PNext = Tm + 1.4f; ++PS; }
			else if (PS == 13) { Shot(TEXT("4_a_terra")); Tell(TEXT("a terra")); PNext = Tm + 0.5f; ++PS; }
			else if (PS < 20) { SwingTime = 0.f; Yaw += PS % 2 ? 9.f : -9.f; Swing(); PNext = Tm + 0.55f; ++PS; }
			else if (PS == 20) { Shot(TEXT("5_corpi")); Tell(TEXT("corpi")); PNext = Tm + 0.8f; ++PS; }
			else if (PS == 21) { bThirdPerson = true; Yaw += 120.f; Pitch = -8.f; PNext = Tm + 1.5f; ++PS; }
			else if (PS < 22 + 9)
			{
				const int32 k = (PS - 22) / 3, Ph = (PS - 22) % 3;
				if (Ph == 0) { if (k > 0) { SwingLast = Tm - 0.5f; } SwingTime = 0.f; Swing(); PNext = Tm + 0.1f; ++PS; return; }
				Shot(*FString::Printf(TEXT("6_fuori%d%s"), k + 1, Ph == 1 ? TEXT("_alza") : TEXT("_cala"))); PNext = Tm + (Ph == 1 ? 0.12f : 0.5f); ++PS;
			}
			else { UE_LOG(LogTemp, Display, TEXT("EyePicconeTest: fine")); FGenericPlatformMisc::RequestExit(false); PNext = Tm + 99.f; }
		}
	}
	// -EyeSafeTest: al sicuro dai nemici sul pianeta di casa e negli editor (banditi vicini, colpi finti, nemici nascosti)
	static const bool bSafeTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSafeTest"));
	if (bSafeTest && !bRemote)
	{
		static int32 SS = 0;
		static float SNext = 20.f;
		static float H0 = 0.f;
		static TArray<TWeakObjectPtr<AEyeTerraEnemy>> SFoes;
		static TWeakObjectPtr<AEyeTerraEnemy> SCiv;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > SNext)
		{
			AEyeTerraEnemy* Foe = SFoes.Num() > 0 && SFoes[0].IsValid() ? SFoes[0].Get() : nullptr;
			if (SS == 0)
			{
				const FVector Fw = FRotator(0.f, Camera->GetComponentRotation().Yaw, 0.f).Vector();
				if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
				{
					for (int32 k = -1; k <= 1; ++k) { if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, GetActorLocation() + Fw * 500.f + FVector(0.f, k * 150.f, -90.f))) { SFoes.Add(E); } }
					if (AEyeTerraEnemy* Civ = D->SpawnEnemy(EEyeEnemyKind::Civilian, GetActorLocation() + Fw * 350.f + FVector(0.f, 250.f, -90.f))) { SCiv = Civ; }
				}
				H0 = Health;
				UE_LOG(LogTemp, Display, TEXT("EyeSafeTest: pianeta casa %d, al sicuro %d, banditi %d, vita %.0f"), IsOnHomePlanet() ? 1 : 0, IsSafeFromEnemies() ? 1 : 0, SFoes.Num(), Health);
				SNext = Tm + 8.f;
			}
			else if (SS == 1)
			{
				const float H1 = Health;
				TakeDamage(40.f, FDamageEvent(), nullptr, Foe);
				UE_LOG(LogTemp, Display, TEXT("EyeSafeTest: CASA dopo 8 s coi banditi vita %.0f -> %.0f; colpo finto -> %.0f (deve restare uguale)"), H0, H1, Health);
				bSafeTestAway = true;   // come se fossi su un pianeta non tuo
				bSafeTestEditor = true;
				SNext = Tm + 1.f;
			}
			else if (SS == 2)
			{
				const float H1 = Health;
				TakeDamage(40.f, FDamageEvent(), nullptr, Foe);
				UE_LOG(LogTemp, Display, TEXT("EyeSafeTest: EDITOR casa %d, al sicuro %d, pezzi di nemici nascosti %d, civile visibile %d (ostile %d), colpo finto %.0f -> %.0f"), IsOnHomePlanet() ? 1 : 0, IsSafeFromEnemies() ? 1 : 0, EditorHidden.Num(), !SCiv.IsValid() ? -1 : (EditorHidden.ContainsByPredicate([&](const TWeakObjectPtr<UPrimitiveComponent>& C) { return C.IsValid() && C->GetOwner() == SCiv.Get(); }) ? 0 : 1), SCiv.IsValid() && SCiv->IsHostile() ? 1 : 0, H1, Health);
				FScreenshotRequest::RequestScreenshot(TEXT("EyeSafe_Editor"), true, false);
				bSafeTestEditor = false;
				SNext = Tm + 1.f;
			}
			else if (SS == 3)
			{
				const float H1 = Health;
				TakeDamage(40.f, FDamageEvent(), nullptr, Foe);
				UE_LOG(LogTemp, Display, TEXT("EyeSafeTest: FUORI (non casa, niente editor) al sicuro %d, pezzi nascosti %d, colpo finto %.0f -> %.0f (deve scendere)"), IsSafeFromEnemies() ? 1 : 0, EditorHidden.Num(), H1, Health);
				bSafeTestAway = false;
				Health = 100.f;
				SNext = Tm + 0.5f;
			}
			else { UE_LOG(LogTemp, Display, TEXT("EyeSafeTest: fine")); FGenericPlatformMisc::RequestExit(false); }
			++SS;
		}
	}
	// -EyeShotFxTest: un'arma per ogni TIPO di colpo (Terra/EyeShotFx), spara e fa la foto mentre il colpo vola.
	// Danni, esplosioni e danni ai blocchi a zero; alla fine le armi tornano quelle di prima.
	static const bool bShotFxTest = FParse::Param(FCommandLine::Get(), TEXT("EyeShotFxTest"));
	if (bShotFxTest && !bRemote)
	{
		static int32 FS = -1;
		static float FNext = 20.f;
		static int32 Orig[NumGuns];
		static TArray<int32> Picks;   // arsenale (o -1-posto per le armi base), uno per tipo
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > FNext)
		{
			if (FS < 0)
			{
				for (int32 s = 0; s < NumGuns; ++s) { Orig[s] = Guns[s].Arsenal; }
				for (int32 K = 0; K < EyeShotFx::Num; ++K)
				{
					int32 Found = INDEX_NONE;
					for (int32 i = 0; i < EyeArsenal::Num() && Found == INDEX_NONE; ++i) { if (EyeArsenal::Get(i).Slot != EyeArsenal::SMelee && EyeShotFx::KindFor(i, 0) == K) { Found = i; } }
					if (Found != INDEX_NONE) { Picks.Add(Found); }
				}
				UE_LOG(LogTemp, Display, TEXT("EyeShotFxTest: %d tipi di colpo da provare"), Picks.Num());
				FS = 0;
				FNext = Tm + 0.5f;
			}
			else if (FS < Picks.Num() * 2)
			{
				const int32 Wi = Picks[FS / 2];
				const EyeArsenal::FWeapon& Wd = EyeArsenal::Get(Wi);
				if (FS % 2 == 0)
				{
					EquipArsenal(Wi, Wd.Slot);
					SwitchTo(Wd.Slot);
					Pitch = 4.f;   // sopra il ragno, verso il muro in fondo
					FNext = Tm + 1.2f;
				}
				else
				{
					FEyeGun& G = Guns[Wd.Slot];
					G.Damage = 0.f; G.Explode = 0.f; G.BlockDamage = 0; G.Ammo = G.Mag; G.Recoil = 0.f;   // niente rinculo: la foto non viene mossa
					Fire();
					const uint8 K = EyeShotFx::KindFor(Wi, Wd.Slot);
					FString Nm = EyeShotFx::KindName(K);
					Nm.ReplaceInline(TEXT(" "), TEXT("_"));
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeShot_%02d_%s"), (int32)K, *Nm), true, false);
					UE_LOG(LogTemp, Display, TEXT("EyeShotFxTest: %s spara %s (posto %d, in mano %d)"), Wd.Name, EyeShotFx::KindName(K), (int32)Wd.Slot, Current);
					FNext = Tm + 0.7f;
				}
			}
			else
			{
				for (int32 s = 0; s < NumGuns; ++s) { EquipArsenal(Orig[s] >= 0 ? Orig[s] : -1, s); } 
				SaveLoadout();   // anche i posti tornati all'arma base
				UE_LOG(LogTemp, Display, TEXT("EyeShotFxTest: fine, armi rimesse com'erano"));
				FGenericPlatformMisc::RequestExit(false);
			}
			++FS;
		}
	}
	// -EyeGunModelTest: tutte le armi dell'arsenale in mano una dopo l'altra (Terra/EyeGunModels), una foto ciascuna.
	// Alla fine le armi tornano quelle di prima.
	static const bool bGunModelTest = FParse::Param(FCommandLine::Get(), TEXT("EyeGunModelTest"));
	if (bGunModelTest && !bRemote)
	{
		static int32 MS = -1;
		static float MNext = 20.f;
		static int32 MOrig[NumGuns];
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > MNext)
		{
			if (MS < 0)
			{
				for (int32 s = 0; s < NumGuns; ++s) { MOrig[s] = Guns[s].Arsenal; }
				MS = 0;
				MNext = Tm + 0.5f;
				UE_LOG(LogTemp, Display, TEXT("EyeGunModelTest: %d armi"), EyeArsenal::Num());
			}
			else if (MS < EyeArsenal::Num() * 4)
			{
				const int32 Wi = MS / 4;
				const EyeArsenal::FWeapon& Wd = EyeArsenal::Get(Wi);
				if (MS % 4 == 0)
				{
					GunShowcaseYaw = 0.f;
					EquipArsenal(Wi, Wd.Slot);
					SwitchTo(Wd.Slot);
					Pitch = 4.f;
					MNext = Tm + 1.1f;
				}
				else if (MS % 4 == 2) { GunShowcaseYaw = 90.f; MNext = Tm + 0.4f; }
				else if (MS % 4 == 3) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeSide_%02d"), Wi), true, false); MNext = Tm + 0.3f; }
				else
				{
					int32 Parts = 0;
					if (GunKits.IsValidIndex(Wd.Slot) && GunKits[Wd.Slot]) { TArray<USceneComponent*> K; GunKits[Wd.Slot]->GetChildrenComponents(true, K); Parts = K.Num(); }
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeGun_%02d"), Wi), true, false);
					UE_LOG(LogTemp, Display, TEXT("EyeGunModelTest: %02d %s (posto %d, in mano %d) pezzi %d, base nascosti %d"), Wi, Wd.Name, (int32)Wd.Slot, Current, Parts, KitHidden.IsValidIndex(Wd.Slot) ? KitHidden[Wd.Slot].Num() : -1);
					MNext = Tm + 0.35f;
				}
			}
			else
			{
				GunShowcaseYaw = 0.f;
				for (int32 s = 0; s < NumGuns; ++s) { EquipArsenal(MOrig[s] >= 0 ? MOrig[s] : -1, s); } 
				SaveLoadout();   // anche i posti tornati all'arma base
				int32 Left = 0;
				for (int32 s = 0; s < GunKits.Num(); ++s) { if (GunKits[s] && Guns[s].Arsenal < 0) { ++Left; } }
				UE_LOG(LogTemp, Display, TEXT("EyeGunModelTest: fine, armi rimesse com'erano, modelli rimasti su armi base %d"), Left);
				FGenericPlatformMisc::RequestExit(false);
			}
			++MS;
		}
	}
	// -EyeGunMoveTest: i pezzi che si muovono sui modelli nuovi (tamburo, canne della Gatling, tamburo delle granate, pompa)
	static const bool bGunMoveTest = FParse::Param(FCommandLine::Get(), TEXT("EyeGunMoveTest"));
	if (bGunMoveTest && !bRemote)
	{
		static int32 VS = -1;
		static float VNext = 20.f;
		static int32 VOrig[NumGuns];
		static TArray<int32> VPicks;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > VNext)
		{
			if (VS < 0)
			{
				for (int32 s = 0; s < NumGuns; ++s) { VOrig[s] = Guns[s].Arsenal; }
				for (int32 i = 0; i < EyeArsenal::Num(); ++i)
				{
					const FString N(EyeArsenal::Get(i).Name);
					if (N.Contains(TEXT("MAGNUM")) || N.Contains(TEXT("GATLING")) || N == TEXT("LANCIAGRANATE") || N.Contains(TEXT("CANNONE A PALLETTONI"))) { VPicks.Add(i); }
				}
				VS = 0;
				VNext = Tm + 4.f;
			}
			else if (VS < VPicks.Num() * 10)
			{
				const int32 Wi = VPicks[VS / 10];
				const EyeArsenal::FWeapon& Wd = EyeArsenal::Get(Wi);
				const int32 St = VS % 10;
				FEyeGun& G = Guns[Wd.Slot];
				if (St == 0) { GunShowcaseYaw = 0.f; EquipArsenal(Wi, Wd.Slot); SwitchTo(Wd.Slot); Pitch = 4.f; VNext = Tm + 1.2f; }
				else if (St < 9)
				{
					if (Current != Wd.Slot || G.Arsenal != Wi) { if (G.Arsenal != Wi) { EquipArsenal(Wi, Wd.Slot); } SwitchTo(Wd.Slot); VNext = Tm + 1.f; return; }
					G.Damage = 0.f; G.Explode = 0.f; G.BlockDamage = 0; G.Recoil = 0.f; if (G.Ammo < 2) { G.Ammo = G.Mag; }
					FireCooldown = 0.f; PumpTimer = (St == 5 && KitSlide.IsValidIndex(Wd.Slot) && KitSlide[Wd.Slot].IsValid()) ? 0.3f : PumpTimer;
					if (St != 5) { Fire(); }
					GunShowcaseYaw = 90.f;
					USceneComponent* Sp = KitSpin.IsValidIndex(Wd.Slot) ? KitSpin[Wd.Slot].Get() : nullptr;
					USceneComponent* Sl = KitSlide.IsValidIndex(Wd.Slot) ? KitSlide[Wd.Slot].Get() : nullptr;
					UE_LOG(LogTemp, Display, TEXT("EyeGunMoveTest: %s passo %d arsenale %d kit %d munizioni %d giro %.0f pompa %.1f"), Wd.Name, St, G.Arsenal, GunKits.IsValidIndex(Wd.Slot) && GunKits[Wd.Slot] ? 1 : 0, G.Ammo, Sp ? Sp->GetRelativeRotation().Roll : -999.f, Sl ? Sl->GetRelativeLocation().X - KitSlideAt[Wd.Slot].X : -999.f);
					if (St == 5) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeMove_%02d"), Wi), true, false); }
					VNext = Tm + 0.12f;
				}
				else { VNext = Tm + 0.2f; }
			}
			else
			{
				GunShowcaseYaw = 0.f;
				for (int32 s = 0; s < NumGuns; ++s) { EquipArsenal(VOrig[s] >= 0 ? VOrig[s] : -1, s); } 
				SaveLoadout();   // anche i posti tornati all'arma base
				UE_LOG(LogTemp, Display, TEXT("EyeGunMoveTest: fine"));
				FGenericPlatformMisc::RequestExit(false);
			}
			++VS;
		}
	}
	// -EyeHandAnimTest: le animazioni della mano (particelle di Fiamma, Gelo, Fulmine, Sanguisuga; Fiamma a meta' lancio; il cambio potere)
	static const bool bHandAnimTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHandAnimTest"));
	if (bHandAnimTest && !bRemote)
	{
		static int32 AS = 0;
		static float ANext = 20.f;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > ANext)
		{
			static const int32 Pws[4] = { P_Fire, P_Frost, P_Bolt, P_Drain };
			static const TCHAR* Names[4] = { TEXT("Fiamma"), TEXT("Gelo"), TEXT("Fulmine"), TEXT("Sanguisuga") };
			if (AS < 8)
			{
				const int32 Ix = AS / 2;
				if (AS % 2 == 0) { CurrentPower = Pws[Ix]; HandShownPower = Pws[Ix]; HandSwap = 0.f; PowerEnergy = 100.f; SetPowerHand(true); Pitch = -12.f; ANext = Tm + 1.5f; }
				else { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeHandAnim_%s"), Names[Ix]), true, false); UE_LOG(LogTemp, Display, TEXT("EyeHandAnimTest: %s, particelle %d"), Names[Ix], PowerMotes.Num()); ANext = Tm + 0.5f; }
			}
			else if (AS == 8) { CurrentPower = P_Fire; HandShownPower = P_Fire; CastLen = 0.5f; CastAnim = 0.27f; FScreenshotRequest::RequestScreenshot(TEXT("EyeHandAnim_Lancio"), true, false); ANext = Tm + 1.2f; }
			else if (AS == 9) { CurrentPower = P_Frost; ANext = Tm + 0.28f; }   // il cambio: a meta' la mano si riapre col lampo
			else if (AS == 10) { FScreenshotRequest::RequestScreenshot(TEXT("EyeHandAnim_Cambio"), true, false); UE_LOG(LogTemp, Display, TEXT("EyeHandAnimTest: cambio, HandSwap %.2f"), HandSwap); ANext = Tm + 1.f; }
			else { UE_LOG(LogTemp, Display, TEXT("EyeHandAnimTest: fine")); FGenericPlatformMisc::RequestExit(false); }
			++AS;
		}
	}
	// -EyeComboTest: le cinque combinazioni, ognuna davanti al nemico piu' vicino (log EyeCombo, foto del frantumato)
	static const bool bComboTest = FParse::Param(FCommandLine::Get(), TEXT("EyeComboTest"));
	if (bComboTest && !bRemote)
	{
		static int32 CS = 0;
		static float CNext = 20.f;
		const float Tm = GetWorld()->GetTimeSeconds();
		auto GoNear = [this]()
		{
			AEyeTerraEnemy* Near = nullptr;
			float ND = 1e12f;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly()) { const float D = FVector::DistSquared(It->GetCenter(), GetActorLocation()); if (D < ND) { ND = D; Near = *It; } } }
			if (!Near) { return (AEyeTerraEnemy*)nullptr; }
			const FVector C = Near->GetCenter();
			Teleport(C + FVector(450.f, 0.f, 500.f));   // sopra e un po' di lato: niente muri fra me e lui
			const FRotator Look = (C - (C + FVector(450.f, 0.f, 710.f))).Rotation();
			SetView(Look.Yaw, Look.Pitch);
			return Near;
		};
		auto Cast = [this](int32 Pw) { CurrentPower = Pw; PowerCD[Pw] = 0.f; PowerEnergy = 100.f; SetPowerHand(true); UsePower(); };
		static TWeakObjectPtr<AEyeTerraEnemy> CT;
		if (Tm > CNext)
		{
			switch (CS)
			{
			case 0: CT = GoNear(); CNext = Tm + 0.5f; break;
			case 1: Cast(P_Frost); CNext = Tm + 0.5f; break;
			case 2: Cast(P_Push); CNext = Tm + 0.05f; break;
			case 3: FScreenshotRequest::RequestScreenshot(TEXT("EyeComboShatter"), true, false); CNext = Tm + 1.5f; break;
			case 4: CT = GoNear(); CNext = Tm + 0.5f; break;
			case 5: Cast(P_Frost); CNext = Tm + 0.4f; break;
			case 6: Cast(P_Fire); CNext = Tm + 2.f; break;
			case 7: CT = GoNear(); CNext = Tm + 0.5f; break;
			case 8: Cast(P_Vortex); if (CT.IsValid()) { VortexPos = CT->GetCenter(); } CNext = Tm + 0.5f; break;
			case 9: Cast(P_Bolt); CNext = Tm + 3.f; break;
			case 10: CT = GoNear(); CNext = Tm + 0.5f; break;
			case 11: Cast(P_Vortex); if (CT.IsValid()) { VortexPos = CT->GetCenter(); } CNext = Tm + 0.3f; break;
			case 12: Cast(P_Fire); CNext = Tm + 0.6f; break;
			case 13: FScreenshotRequest::RequestScreenshot(TEXT("EyeComboTornado"), true, false); CNext = Tm + 3.f; break;
			case 14: CT = GoNear(); CNext = Tm + 0.5f; break;
			case 15: Cast(P_Swarm); CNext = Tm + 0.4f; break;
			case 16: if (AEyeTerraEnemy* SW = SwarmTarget.Get()) { const FVector SC = SW->GetCenter(); Teleport(SC + FVector(450.f, 0.f, 500.f)); const FRotator L2 = (SC - (SC + FVector(450.f, 0.f, 710.f))).Rotation(); SetView(L2.Yaw, L2.Pitch); UE_LOG(LogTemp, Display, TEXT("EyeComboTest: sciame su un nemico, segnato %d"), HasMark(SW, PM_Swarmed) ? 1 : 0); } CNext = Tm + 0.1f; break;
			case 17: Cast(P_Fire); CNext = Tm + 2.5f; break;
			case 18: UE_LOG(LogTemp, Display, TEXT("EyeComboTest: fine, energia %.0f"), PowerEnergy); FGenericPlatformMisc::RequestExit(false); break;
			default: break;
			}
			++CS;
		}
	}
	// -EyeRankTest: i ranghi dei poteri (foto della scritta e della ruota, poi tutti i poteri al rango III su banditi veri)
	static const bool bRankTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRankTest"));
	if (bRankTest && !bRemote)
	{
		static int32 KS = 0;
		static float KNext = 20.f;
		static TArray<TWeakObjectPtr<AEyeTerraEnemy>> KFoes;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (KS == 3) { bPowerWheelOpen = true; PowerWheelPick = P_Fire; }   // la ruota resta aperta per la foto
		if (Tm > KNext)
		{
			if (KS == 0) { GainPowerXP(P_Frost, 9.f); KNext = Tm + 0.4f; }
			else if (KS == 1) { FScreenshotRequest::RequestScreenshot(TEXT("EyeRank_Scritta"), true, false); KNext = Tm + 1.f; }
			else if (KS == 2) { for (int32 p = 0; p < P_Num; ++p) { GainPowerXP(p, 60.f); } RankUpTime = 0.f; KNext = Tm + 0.6f; }
			else if (KS == 3) { FScreenshotRequest::RequestScreenshot(TEXT("EyeRank_Ruota"), true, false); KNext = Tm + 0.6f; }
			else if (KS >= 4 && KS < 4 + 2 * P_Num)
			{
				bPowerWheelOpen = false;
				const int32 Pw = (KS - 4) / 2;
				if ((KS - 4) % 2 == 0)
				{
					// tre banditi davanti, fermi
					for (TWeakObjectPtr<AEyeTerraEnemy>& F : KFoes) { if (F.IsValid() && !F->IsDead()) { F->Destroy(); } }
					KFoes.Reset();
					const FVector Fw = FRotator(0.f, Camera->GetComponentRotation().Yaw, 0.f).Vector();
					const FVector Rt = FRotator(0.f, Camera->GetComponentRotation().Yaw + 90.f, 0.f).Vector();
					if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
					{
						for (int32 k = -1; k <= 1; ++k) { if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, GetActorLocation() + Fw * 600.f + Rt * (k * 160.f) - FVector(0, 0, 90.f))) { E->SetSlowed(30.f); KFoes.Add(E); } }
					}
					if (KFoes.Num() > 0 && KFoes[0].IsValid()) { const FRotator L = (KFoes[0]->GetCenter() + Rt * 160.f - GetEye()).Rotation(); SetView(L.Yaw, L.Pitch); }
					KNext = Tm + 0.5f;
				}
				else
				{
					CurrentPower = Pw; PowerCD[Pw] = 0.f; PowerEnergy = 100.f; SetPowerHand(true);
					const float E0 = PowerEnergy;
					UsePower();
					if (Pw == P_Vortex) { VortexPos = KFoes.Num() > 0 && KFoes[0].IsValid() ? KFoes[0]->GetCenter() : VortexPos; }
					UE_LOG(LogTemp, Display, TEXT("EyeRankTest: %s rango %d, costo %.1f (energia %.0f -> %.0f)"), PowerName(Pw), GetPowerRank(Pw), CastCost(Pw), E0, PowerEnergy);
					KNext = Tm + (Pw == P_Vortex || Pw == P_Drain || Pw == P_Swarm ? 3.f : 1.2f);
				}
			}
			else if (KS == 4 + 2 * P_Num) { FGenericPlatformMisc::RequestExit(false); }
			++KS;
		}
	}
	// -EyeLoadoutTest: i 4 poteri equipaggiati (scambi, tastierino, T, foto del menu POTERI e della ruota)
	static const bool bLoadoutTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLoadoutTest"));
	if (bLoadoutTest && !bRemote)
	{
		static int32 LS = 0;
		static float LNext = 20.f;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (LS == 7 || LS == 8) { bPowerWheelOpen = true; PowerWheelPick = Equipped[1]; }   // la ruota resta aperta per la foto
		if (Tm > LNext)
		{
			auto Show = [this](const TCHAR* What)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeLoadoutTest: %s  ->  %s | %s | %s | %s, in mano %s"), What, PowerName(Equipped[0]), PowerName(Equipped[1]), PowerName(Equipped[2]), PowerName(Equipped[3]), PowerName(CurrentPower));
			};
			if (LS == 0) { Show(TEXT("inizio")); LNext = Tm + 0.3f; }
			else if (LS == 1) { EquipPower(0, P_Swarm); EquipPower(3, P_Shield); Show(TEXT("posto 1 = Sciame, posto 4 = Scudo")); LNext = Tm + 0.3f; }
			else if (LS == 2) { EquipPower(1, P_Swarm); Show(TEXT("Sciame nel posto 2 (scambio)")); LNext = Tm + 0.3f; }
			else if (LS == 3)
			{
				// T cinque volte (come fa il tasto): deve girare solo fra i 4
				FString Seq;
				for (int32 k = 0; k < 5; ++k) { CurrentPower = Equipped[(FMath::Max(EquipSlotOf(CurrentPower), 0) + 1) % NumEquip]; Seq += FString(PowerName(CurrentPower)) + TEXT(" > "); }
				UE_LOG(LogTemp, Display, TEXT("EyeLoadoutTest: T in giro: %s (tutti equipaggiati: %d)"), *Seq, IsEquipped(CurrentPower) ? 1 : 0);
				EquipPower(EquipSlotOf(CurrentPower), P_Drain);
				Show(TEXT("tolto quello in mano, messa la Sanguisuga"));
				LNext = Tm + 0.3f;
			}
			else if (LS == 4) { OpenMenu(EEyeMenu::Spider); MenuTab = EyeTab::Powers; MenuEquipSlot = 2; LNext = Tm + 1.2f; }
			else if (LS == 5) { FScreenshotRequest::RequestScreenshot(TEXT("EyeLoadout_Menu"), true, false); LNext = Tm + 0.8f; }
			else if (LS == 6) { CloseMenu(); EquipPower(0, P_Fire); EquipPower(1, P_Frost); LNext = Tm + 0.8f; }
			else if (LS == 7) { FScreenshotRequest::RequestScreenshot(TEXT("EyeLoadout_Ruota"), true, false); LNext = Tm + 0.8f; }
			else if (LS == 8) { bPowerWheelOpen = false; Show(TEXT("fine")); LNext = Tm + 0.5f; }
			else if (LS == 9) { FGenericPlatformMisc::RequestExit(false); }
			++LS;
		}
	}
	// -EyeReactTest: come reagiscono i nemici (foto: gelo, fulmine, fuoco, vortice, sanguisuga)
	static const bool bReactTest = FParse::Param(FCommandLine::Get(), TEXT("EyeReactTest"));
	if (bReactTest && !bRemote)
	{
		static int32 RS = 0;
		static float RNext = 20.f;
		static TWeakObjectPtr<AEyeTerraEnemy> ReactTarget;
		static const bool bReactDirect = FParse::Param(FCommandLine::Get(), TEXT("EyeReactDirect"));
		const float Tm = GetWorld()->GetTimeSeconds();
		auto GoNear = [this, &ReactTarget = ReactTarget]()
		{
			AEyeTerraEnemy* Near = nullptr;
			float ND = 1e12f;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly() && !It->IsCelestial() && It->IsHostile() && It->GetKind() != EEyeEnemyKind::Mourner) { const float D = FVector::DistSquared(It->GetCenter(), GetActorLocation()); if (D < ND) { ND = D; Near = *It; } } }
			if (!Near) { return; }
			ReactTarget = Near;
			const FVector C = Near->GetCenter();
			// da dove si vede: otto direzioni, la prima senza blocchi in mezzo
			FVector Best = C + FVector(380.f, 0.f, -60.f);
			if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this))
			{
				for (int32 a = 0; a < 8; ++a)
				{
					const FVector Dir(FMath::Cos(a * PI / 4.f), FMath::Sin(a * PI / 4.f), 0.f);
					const FVector Feet = C + Dir * 380.f + FVector(0.f, 0.f, -60.f);
					const FVector EyeP = Feet + FVector(0.f, 0.f, 210.f);
					FIntVector V; FVector HP, HN; float HD = 0.f;
					if (!VW->Raycast(EyeP, (C - EyeP).GetSafeNormal(), FVector::Dist(C, EyeP) - 40.f, V, HP, HN, HD)) { Best = Feet; break; }
				}
			}
			Teleport(Best);
			const FRotator Look = (C - (Best + FVector(0.f, 0.f, 210.f))).Rotation();
			SetView(Look.Yaw, Look.Pitch);
		};
		auto CastP = [this](int32 Pw) { CurrentPower = Pw; PowerCD[Pw] = 0.f; PowerEnergy = 100.f; SetPowerHand(true); UsePower(); };
		static const int32 Seq[5] = { P_Frost, P_Bolt, P_Fire, P_Vortex, P_Drain };
		static const TCHAR* Names[5] = { TEXT("EyeReact_Gelo"), TEXT("EyeReact_Fulmine"), TEXT("EyeReact_Fuoco"), TEXT("EyeReact_Vortice"), TEXT("EyeReact_Sanguisuga") };
		if (Tm > RNext && RS < 15)
		{
			const int32 K = RS / 3, Step = RS % 3;
			if (Step == 0 && bReactDirect)
			{
				// un bandito davanti, fermo: si vede solo la reazione
				if (!ReactTarget.IsValid() || ReactTarget->IsDead())
				{
					const FVector F = FRotator(0.f, Camera->GetComponentRotation().Yaw, 0.f).Vector();
					if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { ReactTarget = D->SpawnEnemy(EEyeEnemyKind::Bandit, GetActorLocation() + F * 400.f - FVector(0.f, 0.f, 90.f)); }
				}
				if (ReactTarget.IsValid()) { const FRotator L = (ReactTarget->GetCenter() - GetEye()).Rotation(); SetView(L.Yaw, L.Pitch); ReactTarget->SetActorLocation(GetActorLocation() + FRotator(0.f, L.Yaw, 0.f).Vector() * 400.f - FVector(0.f, 0.f, 90.f)); }
				if (ReactTarget.IsValid()) { ReactTarget->SetSlowed(30.f); }
				if (K == 0) { FScreenshotRequest::RequestScreenshot(TEXT("EyeReact_Prima"), true, false); }
				RNext = Tm + 0.8f;
			}
			else 			if (Step == 0) { GoNear(); if (K == 0) { FScreenshotRequest::RequestScreenshot(TEXT("EyeReact_Prima"), true, false); } RNext = Tm + 0.5f; }
			else if (Step == 1 && bReactDirect) { static const int32 RK[5] = { AEyeTerraEnemy::R_Frozen, AEyeTerraEnemy::R_Shock, AEyeTerraEnemy::R_Burning, AEyeTerraEnemy::R_Vortex, AEyeTerraEnemy::R_Drain }; if (ReactTarget.IsValid()) { ReactTarget->PowerReact(RK[K], 1.6f); } RNext = Tm + 0.5f; }
			else if (Step == 1) { CastP(Seq[K]); if (Seq[K] == P_Vortex) { VortexPos = GetEye() + Camera->GetForwardVector() * 380.f + FVector(0.f, 0.f, 100.f); VortexTime = 1.4f; } RNext = Tm + (Seq[K] == P_Fire ? 0.7f : 0.6f); }
			else
			{
				int32 NR = 0;
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { for (int32 r = 0; r < AEyeTerraEnemy::R_Num; ++r) { if (It->IsReacting(r)) { ++NR; break; } } }
				UE_LOG(LogTemp, Display, TEXT("EyeReactTest: %s, nemici che reagiscono %d"), Names[K], NR);
				FScreenshotRequest::RequestScreenshot(Names[K], true, false);
				RNext = Tm + 1.2f;
			}
			++RS;
		}
		else if (RS == 15 && Tm > RNext) { FGenericPlatformMisc::RequestExit(false); ++RS; }
	}
	// -EyePowerTest: mano del potere, ruota dei poteri, gli otto poteri lanciati uno dopo l'altro (con le foto)
	static const bool bPowerTest = FParse::Param(FCommandLine::Get(), TEXT("EyePowerTest"));
	if (bPowerTest && !bRemote)
	{
		static int32 St = 0;
		static float Next = 20.f;
		static int32 PhotoPw = 0, ResumeSt = 0;
		const float Tm = GetWorld()->GetTimeSeconds();
		if (Tm > Next)
		{
			if (St == 0) { CurrentPower = P_Fire; SetPowerHand(true); Pitch = -5.f; Next = Tm + 1.5f; }
			else if (St == 1) { FScreenshotRequest::RequestScreenshot(TEXT("EyePowerHand"), true, false); Next = Tm + 0.5f; }
			else if (St == 2) { bPowerWheelOpen = true; PowerWheelPick = 4; Next = Tm + 0.8f; }
			else if (St == 3) { FScreenshotRequest::RequestScreenshot(TEXT("EyePowerWheel"), true, false); Next = Tm + 0.5f; }
			else if (St == 4)
			{
				bPowerWheelOpen = false;
				// davanti al nemico piu' vicino, per vedere i poteri colpire davvero
				AEyeTerraEnemy* Near = nullptr;
				float ND = 1e12f;
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly()) { const float D = FVector::DistSquared(It->GetCenter(), GetActorLocation()); if (D < ND) { ND = D; Near = *It; } } }
				if (Near)
				{
					const FVector C = Near->GetCenter();
					Teleport(C + FVector(900.f, 0.f, 200.f));
					const FRotator Look = (C - (C + FVector(900.f, 0.f, 300.f))).Rotation();
					SetView(Look.Yaw, Look.Pitch);
					UE_LOG(LogTemp, Display, TEXT("EyePowerTest: davanti a un nemico (%s)"), *Near->GetName());
				}
				Next = Tm + 0.6f;
			}
			else if (St >= 5 && St < 5 + P_Num)
			{
				const int32 Pw = (St - 5 + 8) % P_Num;   // prima i nuovi
				CurrentPower = Pw;
				PowerCD[Pw] = 0.f;
				PowerEnergy = 100.f;
				SetPowerHand(true);
				UsePower();
				int32 NE = 0;
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead()) { ++NE; } }
				UE_LOG(LogTemp, Display, TEXT("EyePowerTest: %s lanciato, energia %.0f, mano %d, nemici vivi %d, colpito %d"), PowerName(Pw), PowerEnergy, bPowerHand ? 1 : 0, NE, HitMarker > 0.f ? 1 : 0);
				Next = Tm + (Pw == P_Fire ? 0.25f : Pw == P_Vortex ? 1.2f : Pw == P_Drain ? 1.f : 0.9f);
				if (Pw == P_Fire || Pw == P_Vortex || Pw == P_Drain) { PhotoPw = Pw; ResumeSt = St; St = 100; return; }
			}
			else if (St == 100) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyePower_%s"), PowerName(PhotoPw)), true, false); St = ResumeSt + 1; Next = Tm + 0.8f; return; }
			else if (St == 5 + P_Num) { SetPowerHand(false); UE_LOG(LogTemp, Display, TEXT("EyePowerTest: fine, mano %d, arma visibile %d"), bPowerHand ? 1 : 0, Guns[Current].Model && Guns[Current].Model->IsVisible() ? 1 : 0); Next = Tm + 1.f; }
			else if (St == 6 + P_Num) { FGenericPlatformMisc::RequestExit(false); }
			++St;
		}
	}
	if (bDead)
	{
		if (bPowerHand) { SetPowerHand(false); }
		return;
	}
	// T: il potere dopo (e la mano si alza)
	if (In.bNextPower)
	{
		In.PowerKey = Equipped[(FMath::Max(EquipSlotOf(CurrentPower), 0) + 1) % NumEquip];
	}
	// tastierino 1..4, la ruota dei poteri, la rotella con la mano alzata: quel potere in mano
	if (In.PowerKey >= 0 && In.PowerKey < P_Num)
	{
		if (OwnsPower(In.PowerKey))
		{
			const bool bChanged = CurrentPower != In.PowerKey;
			CurrentPower = In.PowerKey;
			if (bChanged || !bPowerHand) { ShowMessage(FString::Printf(TEXT("%s  -  TASTO DESTRO PER LANCIARLO"), PowerName(CurrentPower)), 1.6f); }
			if (bChanged) { Sfx2D(this, TEXT("weapon_switch"), 0.45f, 1.5f); CastAnim = 0.f; }
			SetPowerHand(true);
		}
	}
	// Q (un tocco): su la mano del potere / giu', torna l'arma
	else if (In.bPower)
	{
		SetPowerHand(!bPowerHand);
		if (bPowerHand) { ShowMessage(FString::Printf(TEXT("%s  -  TASTO DESTRO PER LANCIARLO"), PowerName(CurrentPower)), 1.6f); }
	}
	if (In.bCastPower && bPowerHand) { UsePower(); }
}

void AEyeSurvivor::UpdateSwarm(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UpdatePowerMarks(Dt);   // COMBINAZIONI: i segni sui nemici
	// SCUDO: il tempo scorre; GELO/VORTICE/SANGUISUGA lavorano per qualche secondo
	ShieldTime = FMath::Max(0.f, ShieldTime - Dt);
	CastFlash = FMath::Max(0.f, CastFlash - Dt * 2.5f);
	EnergyFlash = FMath::Max(0.f, EnergyFlash - Dt * 2.f);
	if (ShieldTime > 0.f && FX && FMath::FRand() < Dt * 6.f)
	{
		FX->LightShards(GetActorLocation() + FVector(0, 0, 90.f) + FMath::VRand() * 80.f, 2, PowerColor(P_Shield), 120.f);
	}
	if (VortexTime > 0.f)
	{
		VortexTime -= Dt;
		const float Lv = PowerLv(P_Vortex);
		const float R3 = GetPowerRank(P_Vortex) >= MaxPowerRank ? 1.4f : 1.f;   // RANGO III: esplosione piu' grande
		// i nemici vicini vengono tirati dentro
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->IsAlly()) { continue; }
			const FVector To = VortexPos - It->GetActorLocation();
			const float D = To.Size();
			if (D > 1400.f + Lv * 200.f || D < 60.f) { continue; }
			It->SetSlowed(0.3f);
			It->PowerReact(AEyeTerraEnemy::R_Vortex, 0.3f);   // REAZIONE: gira nel vortice
			It->SetActorLocation(It->GetActorLocation() + To.GetSafeNormal() * FMath::Min(D - 50.f, (500.f + 900.f * (1.f - D / 1600.f)) * Dt), true);
		}
		if (FX)
		{
			// un anello che gira e si stringe
			const float Tm = GetWorld()->GetTimeSeconds();
			for (int32 k = 0; k < 3; ++k)
			{
				const float A = Tm * 9.f + k * 2.094f;
				const float R = 120.f + 60.f * VortexTime;
				FX->LightShards(VortexPos + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, FMath::Sin(A * 0.5f) * 40.f), 1, PowerColor(P_Vortex), 60.f);
			}
			if (FMath::FRand() < Dt * 8.f) { FX->Smoke(VortexPos, 1, 70.f, FLinearColor(0.1f, 0.02f, 0.2f, 0.7f), 0.8f, 0.f); }
		}
		if (VortexTime <= 0.f && !bRemote)   // l'esplosione: solo chi l'ha lanciato (arriva agli altri da sola)
		{
			const float VR = (260.f + Lv * 30.f) * (bVortexFire ? 1.6f : 1.f) * R3, VD = ((160.f + Lv * 40.f) + (bVortexFire ? 100.f : 0.f)) * R3;
			int32 NV = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly() && FVector::Dist(It->GetCenter(), VortexPos) < VR * 1.8f) { ++NV; } }
			GainPowerXP(P_Vortex, NV * 2.f);
			if (bVortexFire) { FireCombos(VortexPos, VR); }   // e chi era li' brucia
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(VortexPos, VR, VD, this); }
			if (bVortexFire && FX) { FX->Fireball(VortexPos, VR * 1.3f); FX->Smoke(VortexPos, 10, 200.f, FLinearColor(0.08f, 0.06f, 0.05f), 5.f, 120.f); }
			bVortexFire = false;
			if (FX) { FX->Flash(VortexPos, PowerColor(P_Vortex), 14.f, 2200.f, 0.5f); FX->LightShards(VortexPos, 60, PowerColor(P_Vortex), 1800.f); }
			if (UEyeSfx* VS = UEyeSfx::Get(this)) { VS->Play(TEXT("explosion_near"), VortexPos, 1.f, 0.7f, 9000.f); }
			Shake(this, VortexPos, 0.6f, 4000.f);
			HitMarker = 0.25f;
		}
	}
	if (DrainTime > 0.f)
	{
		DrainTime -= Dt;
		AEyeTerraEnemy* T = DrainTarget.Get();
		if (!T || T->IsDead() || FVector::Dist(T->GetCenter(), GetEye()) > 3500.f)
		{
			// RANGO III: se e' morto, il filo passa al prossimo
			AEyeTerraEnemy* Next = nullptr;
			if (T && T->IsDead() && GetPowerRank(P_Drain) >= MaxPowerRank)
			{
				TArray<AEyeTerraEnemy*> DSkip;
				DSkip.Add(T);
				Next = NearestEnemy(GetWorld(), T->GetCenter(), 1500.f, DSkip);
			}
			if (Next) { DrainTarget = Next; DrainTime = FMath::Max(DrainTime, 1.5f); }
			else
			{
				DrainTime = 0.f;
				DrainTarget.Reset();
			}
		}
		else
		{
			const float Lv = PowerLv(P_Drain);
			const float Dmg = (30.f + Lv * 10.f) * Dt;
			GainPowerXP(P_Drain, 2.f * Dt);
			FDamageEvent Ev;
			T->TakeDamage(Dmg, Ev, GetController(), this);
			Heal(Dmg * 0.8f);
			T->SetSlowed(0.3f);
			T->PowerReact(AEyeTerraEnemy::R_Drain, 0.3f);   // REAZIONE: rosso, piegato
			if (FX)
			{
				// il filo rosso: gocce che vanno dal nemico alla mano
				const FVector HandW = GetEye() + Camera->GetForwardVector() * 45.f + Camera->GetRightVector() * 16.f - Camera->GetUpVector() * 14.f;
				const float Ph = FMath::Frac(GetWorld()->GetTimeSeconds() * 2.f);
				for (int32 k = 0; k < 4; ++k)
				{
					const float A = FMath::Frac(Ph + k * 0.25f);
					FX->LightShards(FMath::Lerp(T->GetCenter(), HandW, A), 1, PowerColor(P_Drain), 40.f);
				}
			}
			if (T->IsDead()) { HitMarker = 0.25f; bHitMarkerKill = true; }
			else { HitMarker = FMath::Max(HitMarker, 0.05f); }
		}
	}
	// le palle di fuoco in volo: esplodono quando arrivano
	for (int32 i = FireBalls.Num() - 1; i >= 0; --i)
	{
		FireBalls[i].W -= Dt;
		if (FireBalls[i].W > 0.f) { continue; }
		const FVector At(FireBalls[i].X, FireBalls[i].Y, FireBalls[i].Z);
		FireBalls.RemoveAt(i);
		const float Lv = PowerLv(P_Fire);
		// la fiamma non brucia chi la lancia: vicino a te esplode piu' piccola
		const float Dist = FVector::Dist(At, GetEye());
		const float Rad = FMath::Min(220.f + Lv * 30.f, FMath::Max(60.f, Dist - 200.f));
		FireCombos(At, Rad);   // COMBINAZIONI: sciolto, sciame in fiamme, tornado di fuoco
		{
			int32 NF = 0;
			const bool bBurn = GetPowerRank(P_Fire) >= MaxPowerRank;   // RANGO III: chi e' preso continua a bruciare
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead() || It->IsAlly() || FVector::Dist(It->GetCenter(), At) > FMath::Max(Rad * 1.6f + 150.f, 500.f)) { continue; }
				++NF;
				if (bBurn) { MarkEnemy(*It, PM_Burning, 5.f); }
			}
			GainPowerXP(P_Fire, NF * 2.f);
		}
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(At, Rad, 140.f + Lv * 40.f, this); }
		if (FX)
		{
			FX->Fireball(At, Rad * 1.2f);
			FX->Smoke(At, 8, 160.f, FLinearColor(0.08f, 0.06f, 0.05f), 5.f, 90.f);
			FX->Sparks(At, FVector(0, 0, 1), 30, PowerColor(P_Fire), 1400.f);
		}
		HitMarker = 0.25f;
	}
	if (SwarmTime <= 0.f) { return; }
	SwarmTime -= Dt;
	AEyeTerraEnemy* T = SwarmTarget.Get();
	if (!T || T->IsDead())
	{
		// lo sciame passa al prossimo
		TArray<AEyeTerraEnemy*> Skip;
		if (T) { Skip.Add(T); }
		AEyeTerraEnemy* N = NearestEnemy(GetWorld(), T ? T->GetCenter() : GetActorLocation(), 1400.f, Skip);
		if (N && FX) { FX->Debris(N->GetCenter(), FLinearColor(0.15f, 0.2f, 0.02f), 12, FVector::ZeroVector, 500.f, 5.f); }
		SwarmTarget = N;
		if (!N) { SwarmTime = 0.f; }
		return;
	}
	static float Bite = 0.f;
	Bite -= Dt;
	if (Bite <= 0.f)
	{
		Bite = 0.25f;
		const float Dmg = 7.f + PowerLv(P_Swarm) * 3.f;
		GainPowerXP(P_Swarm, 0.5f);
		if (GetPowerRank(P_Swarm) >= MaxPowerRank) { Heal(2.f); }   // RANGO III: ogni morso ti cura
		FDamageEvent Ev;
		T->TakeDamage(Dmg, Ev, GetController(), this);
		MarkEnemy(T, PM_Swarmed, 3.f);   // COMBINAZIONI: con lo sciame addosso
		T->SetSlowed(0.4f);
		if (FX)
		{
			FX->Debris(T->GetCenter() + FMath::VRand() * 40.f, FLinearColor(0.1f, 0.14f, 0.02f), 6, FVector(0, 0, 60), 380.f, 3.f);
			FX->Blood(T->GetCenter(), FMath::VRand(), 3, 200.f);
		}
	}
}

void AEyeSurvivor::UsePower()
{
	if (!bRemote && EyeFrontline::On(this)) { return; }   // solo nella campagna
	if (!OwnsPower(CurrentPower))
	{
		ShowMessage(TEXT("NESSUN POTERE"), 2.f);
		return;
	}
	if (PowerCD[CurrentPower] > 0.f) { return; }   // mezzo secondo fra un lancio e l'altro
	if (PowerEnergy < CastCost(CurrentPower))
	{
		ShowMessage(FString::Printf(TEXT("ENERGIA SCARSA: %s ne vuole %.0f"), PowerName(CurrentPower), CastCost(CurrentPower)), 1.f);
		EnergyFlash = 1.f;
		Sfx2D(this, TEXT("weapon_switch"), 0.3f, 0.6f);
		return;
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const FVector Eye = GetEye();
	const FVector Fwd = Camera->GetForwardVector();
	const FVector Right = Camera->GetRightVector();
	const FVector Up = Camera->GetUpVector();
	// la mano: da li' parte il potere
	const FVector Hand = Eye + Fwd * 45.f + Right * 16.f - Up * 14.f;
	const FLinearColor PC = PowerColor(CurrentPower);
	const float Lv = PowerLv(CurrentPower);   // POTENZIAMENTI: il livello di base piu' il rango di questo potere
	const bool bR3 = GetPowerRank(CurrentPower) >= MaxPowerRank;   // rango III: l'effetto in piu'
	const int32 CastPw = CurrentPower;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// dove arriva lo sguardo (muro o lontano)
	auto AimPoint = [&](float Range) -> FVector
	{
		FIntVector V;
		FVector HP, HN;
		float HD = Range;
		if (W && W->Raycast(Eye + Fwd * 40.f, Fwd, Range, V, HP, HN, HD)) { return HP; }   // un po' avanti: la testa contro un blocco non ferma il potere
		return Eye + Fwd * Range;
	};
	FVector NetAt = AimPoint(3000.f);   // RETE: dove gli altri vedono arrivare il potere
	switch (CurrentPower)
	{
	case P_Eye:
		EyeVision = 7.f + Lv * 4.f;
		if (FX) { FX->LightShards(Hand, 24, PC, 500.f); FX->Flash(Hand, PC, 6.f, 600.f, 0.4f); }
		if (S) { S->Play2D(TEXT("power_eye"), 0.9f); }
		break;
	case P_Blink:
	{
		const float Range = 1200.f + Lv * 400.f;
		FIntVector V;
		FVector HP, HN;
		float HD = Range;
		FVector To = Eye + Fwd * Range;
		if (W && W->Raycast(Eye, Fwd, Range, V, HP, HN, HD)) { To = HP + HN * 60.f; }
		FVector Feet = To - FVector(0, 0, 150.f);
		// se c'e' un muro: un po' indietro, finche' c'e' posto
		for (int32 k = 0; k < 12 && W && W->BoxBlocked(Feet, FVector(28.f, 28.f, 176.f)); ++k)
		{
			Feet -= Fwd * 60.f;
			Feet.Z += 25.f;
		}
		if (FX)
		{
			FX->LightShards(Eye, 30, PC, 700.f);
			FX->Beam(Hand, Feet + FVector(0, 0, 100), PC, 20.f, 0.3f);
		}
		SetActorLocation(Feet);
		Vel = Fwd * 400.f;
		if (bR3)
		{
			// RANGO III: dove arrivi esplode di luce e scaglia via chi e' vicino
			int32 NB = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead() || It->IsAlly()) { continue; }
				const FVector BTo = It->GetCenter() - Feet;
				if (BTo.Size() > 550.f) { continue; }
				It->Kicked((BTo.GetSafeNormal2D() + FVector(0, 0, 0.6f)).GetSafeNormal(), this);
				FDamageEvent BEv;
				It->TakeDamage(40.f + Lv * 10.f, BEv, GetController(), this);
				It->PowerReact(AEyeTerraEnemy::R_Shock, 1.f);
				++NB;
			}
			if (FX) { FX->Flash(Feet + FVector(0, 0, 100), PC, 12.f, 900.f, 0.4f); FX->LightShards(Feet + FVector(0, 0, 100), 50, PC, 1000.f); }
			if (NB > 0) { HitMarker = 0.25f; GainPowerXP(P_Blink, NB * 1.f); }
		}
		if (FX) { FX->LightShards(Feet + FVector(0, 0, 100), 30, PC, 700.f); }
		if (S) { S->Play2D(TEXT("power_blink"), 0.9f); }
		break;
	}
	case P_Stop:
	{
		const float Dur = 3.f + Lv * 1.5f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsAlly() || It->IsDead()) { continue; }
			It->SetSlowed(Dur);
			if (FVector::Dist(It->GetCenter(), Eye) < 3000.f)
			{
				if (bR3) { MarkEnemy(*It, PM_Frozen, Dur); }   // RANGO III: fermi e congelati (si frantumano)
				GainPowerXP(P_Stop, 0.5f);
			}
		}
		if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { D->SlowMo = Dur; }
		if (FX) { FX->Flash(Hand, PC, 10.f, 1500.f, 0.6f); FX->LightShards(Hand, 40, PC, 900.f); }
		if (S) { S->Play2D(TEXT("power_stop"), 1.f); }
		break;
	}
	case P_Hack:
	{
		AEyeTerraEnemy* Best = PowerTarget(GetWorld(), Eye, Fwd, 6000.f, 0.9f);
		if (Best && Best->GetKind() == EEyeEnemyKind::Mourner) { Best = nullptr; }
		if (!Best)
		{
			ShowMessage(TEXT("GUARDA QUALCUNO"), 1.f);
			return;
		}
		Best->Hack(8.f + Lv * 6.f);
		GainPowerXP(P_Hack, 3.f);
		if (bR3)
		{
			// RANGO III: anche i due piu' vicini
			TArray<AEyeTerraEnemy*> HSkip;
			HSkip.Add(Best);
			for (int32 k = 0; k < 2; ++k)
			{
				AEyeTerraEnemy* H2 = NearestEnemy(GetWorld(), Best->GetCenter(), 1500.f, HSkip);
				if (!H2 || H2->GetKind() == EEyeEnemyKind::Mourner) { break; }
				H2->Hack(8.f + Lv * 6.f);
				HSkip.Add(H2);
				if (FX) { FX->Beam(Best->GetHeadLocation(), H2->GetHeadLocation(), PC, 4.f, 0.4f); }
			}
		}
		NetAt = Best->GetCenter();
		if (FX) { FX->Beam(Hand, Best->GetHeadLocation(), PC, 6.f, 0.4f); FX->LightShards(Best->GetHeadLocation(), 16, PC, 400.f); }
		ShowMessage(TEXT("E' TUO, PER UN PO'"), 1.5f);
		if (S) { S->Play2D(TEXT("power_hack"), 0.9f); }
		break;
	}
	case P_Bolt:
	{
		// FULMINE: la scarica salta fino a 3 nemici e li stordisce
		// COMBINAZIONI: TEMPESTA, un fulmine mentre c'e' un vortice colpisce tutti quelli risucchiati
		if (VortexTime > 0.f)
		{
			int32 NT = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead() || It->IsAlly() || FVector::Dist(It->GetCenter(), VortexPos) > 1300.f) { continue; }
				if (FX) { FX->Beam(VortexPos, It->GetCenter(), PC, 6.f, 0.35f); FX->Sparks(It->GetCenter(), FVector(0, 0, 1), 16, PC, 900.f); }
				FDamageEvent TEv;
				It->TakeDamage(60.f + Lv * 20.f, TEv, GetController(), this);
				It->SetSlowed(2.5f);
				It->PowerReact(AEyeTerraEnemy::R_Shock, 1.2f);
				++NT;
			}
			if (FX) { FX->Beam(Hand, VortexPos, PC, 8.f, 0.3f); }
			if (NT > 0) { PowerCombo(TEXT("TEMPESTA"), VortexPos, PC); }
		}
		TArray<AEyeTerraEnemy*> Hit;
		AEyeTerraEnemy* T = PowerTarget(GetWorld(), Eye, Fwd, 3500.f, 0.93f);
		FVector From = Hand;
		const float Dmg = 55.f + Lv * 20.f;
		for (int32 k = 0; k < (bR3 ? 6 : 3) && T; ++k)   // RANGO III: fino a 6
		{
			const FVector C = T->GetCenter();
			if (FX)
			{
				// un lampo spezzato in tre tratti
				const FVector M1 = FMath::Lerp(From, C, 0.33f) + FMath::VRand() * 40.f, M2 = FMath::Lerp(From, C, 0.66f) + FMath::VRand() * 40.f;
				FX->Beam(From, M1, PC, 7.f, 0.22f); FX->Beam(M1, M2, PC, 7.f, 0.22f); FX->Beam(M2, C, PC, 7.f, 0.22f);
				FX->Sparks(C, FVector(0, 0, 1), 26, PC, 1100.f);
				FX->Flash(C, PC, 8.f, 500.f, 0.25f);
			}
			FDamageEvent Ev;
			T->TakeDamage(k == 0 ? Dmg : Dmg * 0.7f, Ev, GetController(), this);
			if (HasMark(T, PM_Frozen)) { Shatter(T); }   // COMBINAZIONI: congelato + fulmine = frantumato
			T->SetSlowed(2.f + Lv * 0.5f);
			T->PowerReact(AEyeTerraEnemy::R_Shock, 1.f + Lv * 0.3f);   // REAZIONE: trema e brilla
			Hit.Add(T);
			if (k == 0) { NetAt = C; }
			From = C;
			T = NearestEnemy(GetWorld(), C, 1100.f, Hit);
		}
		if (Hit.Num() == 0 && FX)
		{
			const FVector To = AimPoint(2500.f);
			FX->Beam(Hand, To, PC, 7.f, 0.2f);
			FX->Sparks(To, -Fwd, 20, PC, 900.f);
		}
		if (Hit.Num() > 0) { HitMarker = 0.25f; }
		GainPowerXP(P_Bolt, Hit.Num() * 2.f);
		if (S) { S->Play2D(TEXT("laser"), 0.9f, 0.55f); S->Play2D(TEXT("power_hack"), 0.5f, 1.6f); }
		break;
	}
	case P_Fire:
	{
		// FIAMMA: una palla di fuoco che vola dove guardi ed esplode
		FVector To = AimPoint(5000.f);
		if (AEyeTerraEnemy* T = PowerTarget(GetWorld(), Eye, Fwd, FMath::Max(FVector::Dist(Eye, To), 700.f), 0.985f)) { To = T->GetCenter(); }
		const float Dist = FVector::Dist(Hand, To);
		// (Claude di Manu) la palla si vede volare (Terra/EyeFireBall): prima era una riga di luce
		AEyeFireBall::Launch(this, Hand, To, Dist / 3600.f);
		if (FX) { FX->Flash(Hand, PC, 6.f, 400.f, 0.2f); }
		FireBalls.Add(FVector4(To.X, To.Y, To.Z, Dist / 3600.f));
		if (S) { S->Play2D(TEXT("power_blink"), 0.8f, 0.6f); }
		break;
	}
	case P_Push:
	{
		// TELECINESI: un'onda che scaglia via chi ti sta davanti
		int32 N = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->IsAlly()) { continue; }
			const FVector To = It->GetCenter() - Eye;
			const float D = To.Size();
			if (D > 1800.f + Lv * 300.f || FVector::DotProduct(To.GetSafeNormal(), Fwd) < 0.6f) { continue; }
			if (HasMark(*It, PM_Frozen)) { Shatter(*It); }   // COMBINAZIONI: congelato + telecinesi = frantumato
			It->Kicked((To.GetSafeNormal() + FVector(0, 0, 0.45f)).GetSafeNormal(), this);
			FDamageEvent Ev;
			It->TakeDamage(20.f + Lv * 10.f, Ev, GetController(), this);
			if (bR3) { It->SetSlowed(2.5f); It->PowerReact(AEyeTerraEnemy::R_Vortex, 2.f); }   // RANGO III: stordito
			if (FX) { FX->LightShards(It->GetCenter(), 10, PC, 500.f); }
			++N;
		}
		if (FX)
		{
			for (int32 k = 1; k <= 5; ++k) { FX->Flash(Eye + Fwd * (k * 250.f), PC, 3.f, 250.f + k * 40.f, 0.15f + k * 0.04f); }
			FX->Smoke(Eye + Fwd * 300.f, 6, 90.f, FLinearColor(0.5f, 0.5f, 0.55f, 0.4f), 1.2f, 20.f);
		}
		Vel -= Fwd * 250.f;   // il rinculo dell'onda
		GainPowerXP(P_Push, N * 2.f);
		if (N > 0) { HitMarker = 0.25f; }
		if (S) { S->Play2D(TEXT("power_blink"), 1.f, 0.45f); }
		break;
	}
	case P_Swarm:
	{
		// SCIAME: insetti che divorano un nemico e poi passano al prossimo
		AEyeTerraEnemy* T = PowerTarget(GetWorld(), Eye, Fwd, 4500.f, 0.9f);
		if (!T)
		{
			ShowMessage(TEXT("GUARDA UN NEMICO"), 1.f);
			return;
		}
		SwarmTarget = T;
		NetAt = T->GetCenter();
		SwarmTime = 6.f + Lv * 2.f;
		if (FX)
		{
			for (int32 k = 0; k < 6; ++k) { FX->Debris(FMath::Lerp(Hand, T->GetCenter(), k / 5.f), FLinearColor(0.12f, 0.16f, 0.02f), 6, FVector::ZeroVector, 300.f, 3.f); }
		}
		ShowMessage(TEXT("LO SCIAME LO DIVORA"), 1.2f);
		if (S) { S->Play2D(TEXT("power_hack"), 0.7f, 0.5f); }
		break;
	}
	case P_Frost:
	{
		// GELO: un soffio a cono, chi ci sta dentro resta quasi fermo e prende freddo
		int32 N = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->IsAlly()) { continue; }
			const FVector To = It->GetCenter() - Eye;
			const float D = To.Size();
			if (D > 1600.f + Lv * 300.f || FVector::DotProduct(To.GetSafeNormal(), Fwd) < (bR3 ? 0.6f : 0.75f)) { continue; }   // RANGO III: cono piu' largo
			const float FrT = (4.f + Lv * 1.5f) * (bR3 ? 2.f : 1.f);   // e ghiaccio doppio
			It->SetSlowed(FrT);
			MarkEnemy(*It, PM_Frozen, FrT);   // COMBINAZIONI: congelato
			FDamageEvent Ev;
			It->TakeDamage(25.f + Lv * 10.f, Ev, GetController(), this);
			if (FX) { FX->LightShards(It->GetCenter(), 18, PC, 300.f); FX->Smoke(It->GetCenter(), 2, 80.f, FLinearColor(0.75f, 0.9f, 1.f, 0.6f), 2.5f, 10.f); }
			++N;
		}
		if (FX)
		{
			for (int32 k = 1; k <= 8; ++k)
			{
				const FVector At = Hand + Fwd * (250.f + k * 180.f) + FMath::VRand() * (k * 25.f);   // non davanti agli occhi
				FX->Smoke(At, 1, 40.f + k * 12.f, FLinearColor(0.8f, 0.93f, 1.f, 0.5f), 0.9f, 0.f);
			}
			FX->LightShards(Hand + Fwd * 800.f, 16, PC, 700.f);
		}
		GainPowerXP(P_Frost, N * 2.f);
		if (N > 0) { HitMarker = 0.25f; }
		if (S) { S->Play2D(TEXT("amb_wind"), 0.9f, 1.6f); S->Play2D(TEXT("glass_hit"), 0.7f, 0.7f); }
		break;
	}
	case P_Vortex:
	{
		// VORTICE: un buco nero dove guardi; risucchia per 2,5 secondi e poi esplode
		VortexPos = AimPoint(3500.f) - Fwd * 100.f;
		VortexTime = 2.5f;
		NetAt = VortexPos;
		if (FX) { FX->Tracer(Hand, VortexPos, PC, 9000.f, 10.f); FX->Flash(VortexPos, PC, 10.f, 800.f, 0.4f); }
		if (S) { S->Play2D(TEXT("celestial_charge"), 0.9f, 0.7f); }
		break;
	}
	case P_Shield:
	{
		// SCUDO: per qualche secondo i colpi passano appena
		ShieldTime = 6.f + Lv * 2.f + (bR3 ? 2.f : 0.f);
		if (FX) { FX->LightShards(GetActorLocation() + FVector(0, 0, 100.f), 50, PC, 600.f); FX->Flash(GetActorLocation() + FVector(0, 0, 100.f), PC, 8.f, 900.f, 0.4f); }
		ShowMessage(TEXT("SCUDO ALZATO"), 1.2f);
		if (S) { S->Play2D(TEXT("celestial_choir"), 0.6f, 1.3f); }
		break;
	}
	case P_Drain:
	{
		// SANGUISUGA: un filo rosso fra la mano e il nemico; la sua vita passa a te
		AEyeTerraEnemy* T = PowerTarget(GetWorld(), Eye, Fwd, 3000.f, 0.9f);
		if (!T)
		{
			ShowMessage(TEXT("GUARDA UN NEMICO"), 1.f);
			return;
		}
		DrainTarget = T;
		NetAt = T->GetCenter();
		DrainTime = 2.5f + Lv * 0.5f;
		if (S) { S->Play2D(TEXT("heartbeat"), 1.f, 1.2f); }
		break;
	}
	default:
		break;
	}
	PowerCD[CurrentPower] = 0.5f;
	PowerEnergy = FMath::Max(0.f, PowerEnergy - CastCost(CastPw));
	if (CastPw == P_Eye && bR3) { PowerEnergy = 100.f; EnergyFlash = 0.f; }   // RANGO III: l'Occhio ricarica tutto
	GainPowerXP(CastPw, 1.f);   // POTENZIAMENTI: ogni lancio insegna qualcosa
	EnergyWait = 1.2f;
	// ogni potere il suo gesto, e la sua durata (Claude di Simo)
	{
		static const float Len[12] = { 0.55f, 0.3f, 0.6f, 0.4f, 0.4f, 0.5f, 0.45f, 0.5f, 0.55f, 0.6f, 0.55f, 0.6f };
		CastLen = Len[FMath::Clamp(CastPw, 0, 11)];
		CastAnim = CastLen;
	}
	CastFlash = 1.f;
	if (CurrentPower == P_Push || CurrentPower == P_Frost) { NetAt = Eye + Fwd * 900.f; }
	{
		TArray<FVector> NE;
		NE.Add(NetAt);
		SendShot((uint8)(PowerNetBase + CurrentPower), Hand, NE);   // RETE: gli altri vedono il potere (e chi ospita lo applica)
	}
	DiaryAdd(TEXT("Diario.Poteri"));
	Trauma = FMath::Min(1.f, Trauma + 0.2f);
}

// ----------------------------------------------------------------------
// F: cosa c'e' davanti
// ----------------------------------------------------------------------
EEyeUse AEyeSurvivor::FindUse(AActor*& OutActor, FIntVector& OutVoxel) const
{
	OutActor = nullptr;
	if (AEyeTerraSpace::OwnsUseKey(this)) { return EEyeUse::None; }   // a bordo di un incrociatore F e' della postazione
	const FVector Eye = GetEye();
	const FVector Fwd = Camera->GetForwardVector();
	// il ragno: lo guardi (o gli premi sopra col mirino) e si apre il suo menu
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this); Bot && Bot->IsOut() && !EyeFrontline::On(this))   // (Claude di Simo) solo se c'e' davvero
	{
		const FVector To = Bot->GetBodyCenter() - Eye;
		const float D = To.Size();
		if (D < 650.f && FVector::DotProduct(To.GetSafeNormal(), Fwd) > 0.93f)
		{
			OutActor = Bot;
			return EEyeUse::Spider;
		}
	}
	// le persone
	AEyeTerraEnemy* Best = nullptr;
	float BestD = 320.f;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsHostile() || !It->IsHuman() || (EyeStory::Active() && It->ActorHasTag(TEXT("Tregua")))) { continue; }   // (Claude di Manu) con quelli della campagna parla la storia
		const FVector To = It->GetCenter() + FVector(0, 0, 40) - Eye;
		const float D = To.Size();
		if (D < BestD && FVector::DotProduct(To.GetSafeNormal(), Fwd) > 0.8f)
		{
			BestD = D;
			Best = *It;
		}
	}
	if (Best)
	{
		OutActor = Best;
		if (Best->IsTrader()) { return EEyeUse::Trade; }
		if (Best->IsAlly()) { return EEyeUse::Talk; }
		return Best->GetTeam() == EyeTeam::Civilians ? EEyeUse::Recruit : EEyeUse::Talk;
	}
	// gli oggetti della base (falo', letto, cassa, torretta, cantiere, nave)
	if (const AEyeTerraBase* B = AEyeTerraBase::Get(this))
	{
		FString Dummy;
		if (B->FindUsable(Eye, Fwd, Dummy) != INDEX_NONE)
		{
			OutActor = const_cast<AEyeTerraBase*>(B);
			return EEyeUse::Object;
		}
	}
	// i veicoli: guardi la carrozzeria da vicino
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
	{
		if (!It->IsDriven() && !It->IsWrecked() && It->IsAimedBy(Eye, Fwd, 420.f))
		{
			OutActor = *It;
			return EEyeUse::Vehicle;
		}
	}
	// i blocchi: casse, ghiaccio da sciogliere
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V;
		FVector HP, HN;
		float HD = 0.f;
		if (W->Raycast(Eye, Fwd, 280.f, V, HP, HN, HD))
		{
			const uint8 T = W->GetVoxel(V) & 0x7F;
			OutVoxel = V;
			if (IsCrate(T)) { return EEyeUse::Crate; }
		}
	}
	return EEyeUse::None;
}

void AEyeSurvivor::UpdateUse(float Dt)
{
	UsePrompt.Reset();
	UseKind = EEyeUse::None;
	if (bDead || IsInMenu() || bBuildMode || EyeStory::OwnsUse())   // (Claude di Manu) la F della storia
	{
		return;
	}
	AActor* A = nullptr;
	FIntVector V;
	UseKind = FindUse(A, V);
	UseActor = A;
	UseVoxel = V;
	AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A);
	switch (UseKind)
	{
	case EEyeUse::Spider: UsePrompt = TEXT("[F] RAGNO: ZAINO, ARMADIO, FABBRICA, COSTRUISCI"); break;
	case EEyeUse::Trade: UsePrompt =FString::Printf(TEXT("[F] COMMERCIA CON %s (%s)"), *E->NpcName.ToUpper(), TraderTitle(E->TraderKind)); break;
	case EEyeUse::Recruit: UsePrompt = FString::Printf(TEXT("[F] RECLUTA %s  (30 DENTI)"), *E->NpcName.ToUpper()); break;
	case EEyeUse::Talk: UsePrompt = E->IsWounded() ? FString(TEXT("[F] CURA IL FERITO")) : E->GetMateSlot() >= 0 ? EyeMates::UsePrompt(E) : E->IsAlly() ? FString::Printf(TEXT("[F] %s: %s"), *E->NpcName.ToUpper(), E->IsHacked() ? TEXT("(IPNOTIZZATO)") : TEXT("ASPETTA QUI / SEGUIMI")) : FString::Printf(TEXT("[F] PARLA CON %s"), *E->NpcName.ToUpper()); break;
	case EEyeUse::Crate: UsePrompt = TEXT("[F] APRI LA CASSA"); break;
	case EEyeUse::Object:
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(this)) { B->FindUsable(GetEye(), Camera->GetForwardVector(), UsePrompt); }
		break;
	case EEyeUse::Vehicle:
		if (const AEyeVehicle* Veh = Cast<AEyeVehicle>(A))
		{
			// (Claude di Simo) ogni mezzo col suo nome
			if (Veh->IsWrecked()) { UsePrompt = TEXT("DISTRUTTO"); }
			else if (Veh->IsPirate() && Veh->CrewAlive() > 0) { UsePrompt = TEXT("I PIRATI SONO A BORDO: SPARAGLI"); }
			else if (Veh->HasDriver() && Veh->FreePassengerSeat() <= 0) { UsePrompt = TEXT("PIENO"); }
			else { UsePrompt = FString::Printf(TEXT("[F] %s: %s"), Veh->HasDriver() ? TEXT("SALI A BORDO") : TEXT("GUIDA"), Veh->GetKindName()); }
		}
		break;
	default: break;
	}
}

void AEyeSurvivor::DoUse()
{
	AActor* A = UseActor.Get();
	AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A);
	switch (UseKind)
	{
	case EEyeUse::Spider:
		OpenMenu(EEyeMenu::Spider);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Dimmi. Zaino, fabbrica, armadio, o costruisco io.")); }
		break;
	case EEyeUse::Trade:
		if (E) { OpenMenu(EEyeMenu::Trade, E); }
		break;
	case EEyeUse::Recruit:
	{
		if (!E) { break; }
		int32 Allies = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { Allies += (It->IsAlly() && !It->IsDead() && !It->IsHacked() && It->GetMateSlot() < 0) ? 1 : 0; }
		if (Allies >= 3) { ShowMessage(TEXT("HAI GIA' TRE COMPAGNI"), 1.5f); break; }
		const TArray<FStack> Cost = { { Teeth, 30 } };
		if (!Inv.Pay(Cost)) { ShowMessage(FString::Printf(TEXT("%s: \"PORTAMI 30 DENTI\""), *E->NpcName.ToUpper()), 2.5f); break; }
		E->Recruit();
		ShowMessage(FString::Printf(TEXT("%s VIENE CON TE"), *E->NpcName.ToUpper()), 2.5f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnRecruited(E); }
		break;
	}
	case EEyeUse::Talk:
		if (E && E->IsWounded()) { EyeLiveFront::Rescue(this, E); }
		else if (E && E->GetMateSlot() >= 0) { EyeMates::Use(this, E); }
		else if (E && E->IsAlly() && !E->IsHacked())
		{
			E->ToggleWait();
			ShowMessage(FString::Printf(TEXT("%s: \"%s\""), *E->NpcName.ToUpper(), E->IsWaiting() ? TEXT("ASPETTO QUI") : TEXT("TI SEGUO")), 2.f);
		}
		else if (E)
		{
			static const TCHAR* Lines[] = {
				TEXT("NON GUARDARE L'OCCHIO. MAI."), TEXT("DI NOTTE SCENDONO GLI ANGELI."), TEXT("I BANDITI ACCETTANO I DENTI. TUTTI LI ACCETTANO."),
				TEXT("SOTTO LA CITTA' C'E' LA METRO. LI' SI COMPRA DI TUTTO."), TEXT("I GIGANTI CAMMINANO DA SEMPRE. NON SI FERMANO."),
				TEXT("LA TORRE BIANCA SALE FINO AL CIELO. DENTRO CI SONO I CRISTALLI."), TEXT("HO VISTO UNA NAVE CADUTA, IN UN CRATERE.") };
			ShowMessage(FString::Printf(TEXT("%s: \"%s\""), *E->NpcName.ToUpper(), Lines[(E->GetUniqueID() + (uint32)Time / 7) % UE_ARRAY_COUNT(Lines)]), 4.f);
		}
		break;
	case EEyeUse::Crate:
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			const uint8 T = W->GetVoxel(UseVoxel);
			if (IsCrate(T)) { LootCrate(UseVoxel, T, false); }
		}
		break;
	case EEyeUse::Object:
		if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
		{
			FString Dummy;
			const int32 I = B->FindUsable(GetEye(), Camera->GetForwardVector(), Dummy);
			if (I != INDEX_NONE) { B->Use(I, this); }
		}
		break;
	case EEyeUse::Vehicle:
		if (AEyeVehicle* Veh = Cast<AEyeVehicle>(A)) { Veh->Enter(this); }
		break;
	default:
		break;
	}
}

// ----------------------------------------------------------------------
// La morte non e' la fine: ci si sveglia
// ----------------------------------------------------------------------
void AEyeSurvivor::Respawn()
{
	// morto nello spazio: si esce dallo spazio libero PRIMA di scendere (se no la discesa ti riporta in cielo)
	if (bSpaceDeath) { AEyeTerraSpace::ForgetFreeOrbit(this); }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FVector At = BirthPoint;
	float NewYaw = BirthYaw;
	bool bBed = false;
	// (Claude di Simo) SI RINASCE SULLA PROPRIA NAVE, se c'e' e non e' distrutta: chi ospita sulla nave-casa,
	// chi entra in rete sulla sua navetta (posata: accanto; in volo: al posto di guida)
	bool bOnShip = false;
	AEyeWingShip* WingSpawn = nullptr;
	// (Claude di Simo) LA CONQUISTA: si rinasce al campo o in un punto collegato, scelto sulla piantina
	FString FrontName;
	FVector FrontAt; float FrontYaw = 0.f;
	const bool bFront = EyeFrontline::SpawnSpot(this, FrontAt, FrontYaw, FrontName) || EyeStory::SpawnSpot(FrontAt, FrontYaw);   // (Claude di Manu) la campagna: vicino a dove sei caduto
	if (bFront) { At = FrontAt; NewYaw = FrontYaw; bSpaceDeath = false; if (W) { W->Focus = At; } }
	if (!bSpaceDeath && !bFront)
	{
		AEyeTerraBase* HB = AEyeTerraBase::Mine(this);
		FVector Spot; float SpotYaw = 0.f;
		if (HB && HB->GetPilot() == this) { HB->DebugStandUp(this); }   // morto al timone: prima ci si alza
		if (HB && HB->GetRespawnSpot(Spot, SpotYaw)) { At = Spot; NewYaw = SpotYaw; bOnShip = true; }
		else if (AEyeWingShip* WS = AEyeWingShip::Mine(this); WS && WS->GetDock() < 0)
		{
			const FVector C = WS->GetActorLocation();
			if (WS->IsLanded())
			{
				const FVector Side = FRotator(0.f, WS->GetRot().Yaw + 90.f, 0.f).Vector();
				At = C + Side * 900.f;
				At.Z = W ? W->GroundZ(At) + 4.f : C.Z;
				NewYaw = WS->GetRot().Yaw - 90.f;
			}
			else
			{
				At = C;
				WingSpawn = WS;   // in volo: ci si siede subito al posto di guida
				NewYaw = WS->GetRot().Yaw;
			}
			bOnShip = true;
		}
	}
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this); B && !bOnShip && !bFront)
	{
		FVector Bed;
		if (!bSpaceDeath && B->GetBed(Bed)) { At = Bed + FVector(0, 0, 60.f); bBed = true; }
		// (Manu) il letto del bunker sta sotto il porto spaziale: ci si risveglia fuori, nella capitale. Un letto tuo altrove vale sempre
		if (bBed && BirthPoint.Z > 0.f && FVector::Dist2D(Bed, BirthPoint) < 110.f * VoxelSize && Bed.Z < BirthPoint.Z) { At = BirthPoint; bBed = false; }
	}
	if (W && !bBed && !bOnShip && At.Z <= 0.f)
	{
		At.Z = W->GroundZ(At) + 4.f;
	}
	Teleport(At);
	Yaw = NewYaw;
	// (Claude di Simo) dopo la morte le armi sono di nuovo cariche, con la riserva piena
	for (int32 g = 0; g < NumGuns; ++g)
	{
		if (Guns[g].bMelee) { continue; }
		Guns[g].Ammo = Guns[g].Mag;
		Guns[g].Reserve = FMath::Max(Guns[g].Reserve, Guns[g].MaxReserve);
	}
	ReloadTimer = 0.f;
	Pitch = 0.f;
	bDead = false;
	Health = 100.f;
	LastHitBy.Reset();
	RestoreLimbs();
	DeadTime = 0.f;
	Lean = 0.f;
	DamageFlash = 0.f;
	Combo = 0;
	RefreshViewModel();
	// FASE C: lo zaino e' rimasto dove sei morto (AEyeGrave): il telefono te lo segna
	const bool bBag = AEyeGrave::Find(this) != nullptr;
	if (bBag) { SetPhoneTarget((uint8)EyePhone::EKind::Bag, -1); }
	if (bSpaceDeath)
	{
		bSpaceDeath = false;
		if (AEyeTerraBase* Ship = AEyeTerraBase::Mine(this)) { Ship->CallShip(this); }   // la nave torna da te
		ShowMessage(TEXT("LA NAVE E' ESPLOSA NELLO SPAZIO. TI SVEGLI NELLA BASE DELLA TUA FAZIONE: LA NAVE TORNA QUI DA SOLA, IL RAGNO LA STA RIPARANDO."), 6.f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Ti ho ripescato. La nave arriva: l'ho rattoppata io.")); }
		return;
	}
	if (bFront)
	{
		if (!AEyeFrontDrop::Begin(this, GetActorLocation())) { ShowMessage(FString::Printf(TEXT("RINATO: %s"), *FrontName), 3.f); }   // (Claude di Simo) si arriva dal cielo
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnRespawn(); }
		return;
	}
	if (WingSpawn && !AEyeWingShip::PilotedBy(this)) { WingSpawn->SitDownPublic(this); }
	UE_LOG(LogTemp, Display, TEXT("EyeRespawn: rinato %s a %s, munizioni piene"), bOnShip ? (WingSpawn ? TEXT("al posto di guida della navetta") : TEXT("sulla nave")) : (bBed ? TEXT("nel letto") : TEXT("alla base")), *At.ToCompactString());
	if (bOnShip)
	{
		ShowMessage(FString(TEXT("TI SVEGLI SULLA TUA NAVE. ARMI CARICHE. ")) + (bBag ? TEXT("IL TUO ZAINO E' RIMASTO DOVE SEI MORTO: SEGUI IL SEGNO (TELEFONO: O)") : TEXT("")), 6.f, false);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnRespawn(); }
		return;
	}
	if (!EyeStory::Active())   // (Claude di Manu) in campagna ti sveglia B-E-P-E
	ShowMessage(FString(bBed ? TEXT("TI SVEGLI NEL TUO LETTO. ") : (BirthPoint.Z > 0.f ? TEXT("TI SVEGLI NELLA TUA CAPITALE. ") : TEXT("TI SVEGLI DOVE SEI NATO. "))) + (bBag ? TEXT("IL TUO ZAINO E' RIMASTO DOVE SEI MORTO: SEGUI IL SEGNO (TELEFONO: O)") : TEXT("")), 6.f, false);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnRespawn(); }
}

bool AEyeSurvivor::RestartAsFaction(bool bKeep)
{
	// (Claude di Manu) CAMBIO DI FAZIONE: come nei giochi di guerra online, chi passa dall'altra parte riparte da recluta.
	// Il mondo (la guerra, le citta', la nave-casa) resta com'e': e' di tutti.
	if (bRemote) { return false; }
	if (AEyeWingShip::PilotedBy(this))
	{
		ShowMessage(TEXT("PRIMA SCENDI DALLA NAVETTA, POI CAMBI FAZIONE"), 3.f, true);
		return false;
	}
	if (AEyeTerraBase* HB = AEyeTerraBase::Mine(this); HB && HB->GetPilot() == this) { HB->DebugStandUp(this); }
	if (AEyeTerraSpace::SpaceAlpha(this) > 0.01f) { AEyeTerraSpace::ForgetFreeOrbit(this); }
	// da zero: punti e missioni della fazione, armi di base in tutti i posti
	if (!bKeep) { EyeMissions::Restart(); }
	for (int32 s = 0; s < NumGuns; ++s) { EquipArsenal(-1, s); }
	if (GConfig && !bKeep)
	{
		for (const TCHAR* K : { TEXT("FactionPoints"), TEXT("Loadout") }) { GConfig->RemoveKey(TEXT("EyeInTheSky"), K, GGameUserSettingsIni); }
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	for (int32 g = 0; g < NumGuns; ++g)
	{
		if (Guns[g].bMelee) { continue; }
		Guns[g].Ammo = Guns[g].Mag;
		Guns[g].Reserve = FMath::Max(Guns[g].Reserve, Guns[g].MaxReserve);
	}
	// la capitale della fazione nuova: si aspetta che il posto sia pronto e si appoggiano i piedi (come alla nascita)
	ChooseBirthPoint();
	bCampMade = false;
	bWorldReady = false;
	ReadyWait = 0.f;
	bDead = false;
	Health = 100.f;
	LastHitBy.Reset();
	RestoreLimbs();
	if (const UEyeSessions* Ses = UEyeSessions::Get(this)) { Faction = (uint8)Ses->GetFaction(); }
	RefreshViewModel();
	ShowMessage(bKeep ? FString::Printf(TEXT("ORA COMBATTI PER I %s. IL TUO GRADO RESTA."), EyeFaction::Name(Faction)) : FString::Printf(TEXT("ORA SEI DEI %s. SI RIPARTE DA RECLUTA NELLA TUA NUOVA CAPITALE."), EyeFaction::Name(Faction)), 6.f, true);
	UE_LOG(LogTemp, Display, TEXT("EyeFactionChange: ora fazione %d, rinato a %s"), (int32)Faction, *GetActorLocation().ToCompactString());
	return true;
}

void AEyeSurvivor::BeginAfterIntro()
{
	// (Claude di Simo) hai preso il corpo del generale: ora sei dei suoi. Si va nella sua capitale (li' il campo, la nave-casa).
	SetRiding(false);
	ChooseBirthPoint();
	bCampMade = false;
	bWorldReady = false;
	ReadyWait = 0.f;
	if (const UEyeSessions* Ses = UEyeSessions::Get(this)) { Faction = (uint8)Ses->GetFaction(); }
	RefreshViewModel();
	ShowMessage(FString::Printf(TEXT("IL CORPO DEL GENERALE E' IL TUO LASCIAPASSARE: ORA SEI DEI %s. TI PORTANO NELLA LORO CAPITALE."), EyeFaction::Name(Faction)), 7.f, true);
	UE_LOG(LogTemp, Display, TEXT("EyeIntro: fazione %d, si rinasce nella capitale"), (int32)Faction);
}

void AEyeSurvivor::MakeStartCamp()
{
	// si comincia nel tuo bunker segreto (BirthPoint.Z > 0): letto, cassa, fuoco; la nave sul tetto, due torrette all'uscita
	if (bCampMade || BirthPoint.Z <= 0.f) { return; }
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	EyeTerra::FPlace B;
	if (!Base || !W || !W->GetGen().HomeBunker(B)) { return; }
	bCampMade = true;
	// (vedi il bunker in EyeTerraGenPlaces.cpp: sala comando al centro, dormitorio e mensa a ovest, armeria e
	// poligono a est, garage e rampa a sud, sala macchine e scalone per il tetto a nord)
	auto At = [&B](float X, float Y, int32 Z) { return FVector((B.Center.X + X) * VoxelSize, (B.Center.Y + Y) * VoxelSize, Z * VoxelSize); };
	Base->PlaceFree(EyeItems::B_Bed, At(-40.f, 16.f, B.Floor), 0.f);
	Base->PlaceFree(EyeItems::B_Chest, At(40.f, 10.f, B.Floor), 90.f);
	Base->PlaceFree(EyeItems::B_Campfire, At(-30.f, -26.f, B.Floor), 0.f);
	// (Claude di Manu) UNA NAVE-CASA PER OGNI GENERALE, finita (vola subito), con la sua navetta nell'hangar. Chi ospita (o gioca
	// da solo): sul tetto del bunker. Chi entra: nella capitale della SUA fazione, ognuno su una piazzola del piazzale
	const bool bClient = EyeNet::IsClient(this);
	Base->SetShipFaction((int32)B.Faction);   // (Claude di Simo) la nave-casa della fazione di questa base
	if (!bClient)
	{
		Base->BuildStartShip(At(0.5f, 0.5f, B.Ground), 0.f, EyeShipAllStages);
		// chi entra deve sapere su quale base sta la nave-casa (per vederla e salirci)
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->HostFaction = (int8)B.Faction; NS->ForceNetUpdate(); }
	}
	else
	{
		int32 Rank = 0;
		const int32 MyId = EyeNet::LocalPlayerId(this);
		if (const AGameStateBase* GS = GetWorld()->GetGameState()) { for (const APlayerState* PS : GS->PlayerArray) { if (PS && PS->GetPlayerId() < MyId) { ++Rank; } } }
		const FIntPoint Pad = EyeTerra::FGenerator::BasePad(B, Rank);
		Base->BuildPadShip(FIntVector(Pad.X, Pad.Y, B.Ground));
	}
	// FACILE (per provare): si parte con le provviste, un po' di medicine e di denti per i mercanti
	GiveItem(Medkit, 4); GiveItem(Teeth, 60);
	// le torrette in cima alla rampa del garage
	Base->PlaceFree(EyeItems::B_Turret, At(-11.f, -60.f, B.Ground), -90.f);
	Base->PlaceFree(EyeItems::B_Turret, At(11.f, -60.f, B.Ground), -90.f);
	// nel garage: la jeep e il carro armato, il muso verso il portone e la rampa
	AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Jeep, At(-5.5f, -22.f, B.Floor), -90.f);
	AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, At(5.5f, -22.5f, B.Floor), -90.f);
	// (Manu) il deposito della capitale, sotto la tettoia a sud-est: altri mezzi pronti
	if (!bClient)
	{
		AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Jeep, At(140.f, -58.5f, B.Ground), 180.f);
		AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, At(140.f, -41.5f, B.Ground), 180.f);
	}
	if (EyeFrontline::Playing() || EyeFrontline::On(this)) { return; }   // (Claude di Simo) nella Conquista si va subito al fronte
	ShowMessage(FString::Printf(TEXT("LA CAPITALE DEI %s. %s GLI HANGAR SONO IN FONDO AL PIAZZALE."), EyeFaction::Name(B.Faction), bClient ? TEXT("LA TUA NAVE E' SUL PIAZZALE, A NORD (U LA CHIAMA).") : TEXT("LA TUA NAVE E' DAVANTI A TE.")), 6.f, false);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Benvenuto nella capitale. A nord gli hangar e la torre, a ovest ospedale e caserme, a est mercato e mezzi, a sud la piazza del governo. Sotto la nave c'e' il tuo bunker: armi, poligono e letto.")); }
}

// ----------------------------------------------------------------------
// POTENZIAMENTI DEI POTERI (Claude di Simo): ogni potere cresce usandolo. Lancio = un po' di esperienza,
// ogni nemico colpito di piu'. Ranghi I, II, III: piu' forza (il livello del potere sale di uno a rango),
// costa il 12% in meno a rango, e al III un effetto tutto suo (RankPerk).
// ----------------------------------------------------------------------
float AEyeSurvivor::RankXP(int32 Rank)
{
	static const float Need[4] = { 0.f, 8.f, 24.f, 50.f };
	return Need[FMath::Clamp(Rank, 0, 3)];
}

float AEyeSurvivor::GetRankProgress(int32 Pw) const
{
	const int32 R = GetPowerRank(Pw);
	if (R >= MaxPowerRank) { return 1.f; }
	const float A = RankXP(R), B = RankXP(R + 1);
	return FMath::Clamp((GetPowerXP(Pw) - A) / (B - A), 0.f, 1.f);
}

const TCHAR* AEyeSurvivor::RankPerk(int32 Pw)
{
	switch (Pw)
	{
	case P_Eye: return TEXT("ti rida' tutta l'energia");
	case P_Blink: return TEXT("dove arrivi esplode e scaglia via chi e' vicino");
	case P_Stop: return TEXT("chi e' fermo nel tempo e' anche congelato");
	case P_Hack: return TEXT("prende anche i due nemici piu' vicini");
	case P_Bolt: return TEXT("salta fino a 6 nemici");
	case P_Fire: return TEXT("chi e' preso dall'esplosione continua a bruciare");
	case P_Push: return TEXT("chi vola resta stordito");
	case P_Swarm: return TEXT("ogni morso ti cura");
	case P_Frost: return TEXT("cono piu' largo, ghiaccio che dura il doppio");
	case P_Vortex: return TEXT("esplosione molto piu' grande");
	case P_Shield: return TEXT("nessun colpo passa");
	case P_Drain: return TEXT("quando uno muore il filo passa al prossimo");
	default: return TEXT("");
	}
}

void AEyeSurvivor::GainPowerXP(int32 Pw, float Amount)
{
	if (bRemote || Pw < 0 || Pw >= P_Num || Amount <= 0.f) { return; }
	PowerXP[Pw] += Amount;
	bPowersDirty = true;   // si scrive ogni 15 s, a ogni rango e all'uscita
	static const TCHAR* Roman[4] = { TEXT(""), TEXT("I"), TEXT("II"), TEXT("III") };
	while (PowerRank[Pw] < MaxPowerRank && PowerXP[Pw] >= RankXP(PowerRank[Pw] + 1))
	{
		++PowerRank[Pw];
		const int32 R = PowerRank[Pw];
		RankUpText = FString::Printf(TEXT("%s SALE AL RANGO %s"), PowerName(Pw), Roman[R]);
		RankUpColor = PowerColor(Pw);
		RankUpTime = 3.5f;
		PowerEnergy = 100.f;   // il premio: energia piena
		CastFlash = 1.f;
		if (R == MaxPowerRank) { ShowMessage(FString::Printf(TEXT("RANGO III: %s"), RankPerk(Pw)), 4.f); }
		else { ShowMessage(FString::Printf(TEXT("piu' forte, costa %.0f"), CastCost(Pw)), 2.5f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("celestial_choir"), 0.7f, 1.1f + 0.1f * R); S->Play2D(TEXT("bell"), 0.6f, 0.9f + 0.15f * R); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			const FVector C = GetActorLocation() + FVector(0, 0, 110.f);
			FX->LightShards(C, 40 + R * 15, RankUpColor, 700.f);
			FX->Flash(C, RankUpColor, 8.f, 900.f, 0.5f);
		}
		Trauma = FMath::Min(1.f, Trauma + 0.25f);
		DiaryAdd(TEXT("Diario.Ranghi"));
		SavePowers();
		UE_LOG(LogTemp, Display, TEXT("EyeRank: %s rango %d (xp %.0f)"), PowerName(Pw), R, PowerXP[Pw]);
	}
}

// ---------------------------------------------------------------------------
// (Claude di Simo) IL RICHIAMO: ogni soldato della fazione porta un segnale nel colletto. Se resti bloccato (nello spazio,
// dentro un relitto, su un pianeta sbagliato) tieni K tre secondi: il Ragno accende il faro di richiamo e il raggio di
// recupero della tua capitale ti tira giu' dal cielo, sulla piazza. La nave non si perde: torna da sola (chi ospita la
// nave-casa, chi e' entrato la sua navetta). Un minuto prima del prossimo richiamo: il faro si ricarica.
// ---------------------------------------------------------------------------
void AEyeSurvivor::RecallToCapital()
{
	if (bDead || bRemote) { return; }
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Now < RecallReadyAt)
	{
		ShowMessage(FString::Printf(TEXT("IL FARO DI RICHIAMO SI STA RICARICANDO: ANCORA %.0f S"), RecallReadyAt - Now), 3.f, true);
		return;
	}
	RecallReadyAt = Now + 60.0;
	// prima giu' da tutto quello che stai guidando
	if (AEyeSkyWar* SW = AEyeSkyWar::Get(this); SW && SW->IsCommanding(this)) { SW->LeaveCommand(); }
	AEyeGiant::ReleasePilot(this, this);
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(this)) { WS->StandUpPublic(this); }
	AEyeTerraBase* HB = AEyeTerraBase::Mine(this);
	if (HB && HB->GetPilot() == this) { HB->DebugStandUp(this); }
	SetRiding(false);
	SetSeatCam(false);
	if (IsInMenu()) { CloseMenu(); }
	// fuori dallo spazio (come quando si muore lassu'), poi la piazza della capitale
	if (AEyeTerraSpace::SpaceAlpha(this) > 0.01f) { AEyeTerraSpace::ForgetFreeOrbit(this); }
	FVector At = BirthPoint;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && At.Z <= 0.f) { At.Z = W->GroundZ(At) + 4.f; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector From = GetActorLocation();
		for (int32 i = 0; i < 8; ++i) { FX->Flash(From + FVector(0.f, 0.f, i * 400.f), FLinearColor(0.5f, 0.85f, 1.f), 12.f, 1500.f, 0.4f); }
	}
	Teleport(At);
	Yaw = BirthYaw;
	Pitch = 0.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = 0; i < 10; ++i) { FX->Flash(At + FVector(0.f, 0.f, i * 600.f), FLinearColor(0.5f, 0.85f, 1.f), 14.f, 2000.f, 0.6f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 0.7f, 1.6f); }
	// la nave torna da sola
	if (HB) { HB->CallShip(this); }
	ShowMessage(TEXT("RICHIAMO! IL RAGGIO DI RECUPERO DELLA TUA FAZIONE TI HA RIPORTATO NELLA CAPITALE. LA NAVE TORNA DA SOLA. (FARO DI NUOVO PRONTO FRA 1 MINUTO)"), 6.f, true);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Ho acceso il faro che hai nel colletto. Quelli della capitale ti hanno tirato giu' col raggio. Alla nave ci penso io: arriva.")); }
	UE_LOG(LogTemp, Display, TEXT("EyeRecall: richiamato nella capitale a %s"), *At.ToCompactString());
}
