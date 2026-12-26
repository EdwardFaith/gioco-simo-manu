// EYE IN THE SKY - TERRA: le CLASSI e l'ARSENALE di Edward (Terra/EyeArsenal).
// Stessa classe di EyeSurvivor.cpp, file a parte.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeNet.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
	const TCHAR* Section = TEXT("EyeInTheSky");
}

bool AEyeSurvivor::IsAtShip() const
{
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	if (!B || B->GetShipStage() <= 0)
	{
		return false;
	}
	FVector Off;
	if (B->IsFlying())
	{
		return B->IsAboard(GetActorLocation(), Off);
	}
	return FVector::Dist(GetActorLocation(), B->GetShipCenter()) < 2600.f;
}

void AEyeSurvivor::ApplyGunLook(int32 Slot)
{
	if (Slot < 0 || Slot >= NumGuns)
	{
		return;
	}
	const FEyeGun& G = Guns[Slot];
	if (GunAccents.IsValidIndex(Slot) && GunAccents[Slot])
	{
		GunAccents[Slot]->SetHiddenInGame(!G.bGlow);
		GunAccents[Slot]->SetCustomPrimitiveDataVector4(0, FVector4(G.Tracer.R, G.Tracer.G, G.Tracer.B, 14.f));
	}
	if (Slot == EyeArsenal::SMelee)
	{
		// le spade di luce: la lama accesa al posto della testa del piccone
		const bool bBlade = G.bGlow;
		if (Blade)
		{
			Blade->SetHiddenInGame(!bBlade);
			Blade->SetCustomPrimitiveDataVector4(0, FVector4(G.Tracer.R, G.Tracer.G, G.Tracer.B, 30.f));
			Blade->SetRelativeScale3D(FVector(0.026f, 0.026f, FMath::Clamp(G.Reach / 530.f, 0.35f, 0.9f)));
		}
		for (UStaticMeshComponent* H : PickHead)
		{
			if (H) { H->SetHiddenInGame(bBlade); }
		}
	}
	RebuildGunKit(Slot);   // (Claude di Simo) il modello unico dell arma: Terra/EyeGunModels.cpp
}

bool AEyeSurvivor::EquipArsenal(int32 Weapon, int32 Slot)
{
	if (Weapon < 0)
	{
		// di nuovo l'arma di base di quel posto
		if (Slot < 0 || Slot >= NumGuns) { return false; }
		FEyeGun& G = Guns[Slot];
		const bool bWasOwned = G.bOwned && G.Arsenal < 0;
		const FEyeGun& B = BaseGuns[Slot];
		G.Name = B.Name; G.Mag = B.Mag; G.Ammo = FMath::Min(G.Ammo, B.Mag); G.Reserve = FMath::Min(G.Reserve, B.MaxReserve); G.MaxReserve = B.MaxReserve;
		G.Rate = B.Rate; G.Pellets = B.Pellets; G.Damage = B.Damage; G.Spread = B.Spread; G.BlockDamage = B.BlockDamage; G.Recoil = B.Recoil;
		G.ReloadTime = B.ReloadTime; G.bAuto = B.bAuto; G.bPump = B.bPump; G.bShellByShell = B.bShellByShell; G.bScope = B.bScope;
		G.Explode = B.Explode; G.Tracer = B.Tracer; G.Sound = B.Sound; G.Reach = B.Reach;
		G.bOwned = B.bOwned || bWasOwned;
		G.Arsenal = -1; G.bGlow = false; G.bSilent = false;
		ApplyGunLook(Slot);
		SaveLoadout();   // (Claude di Simo) anche "rimetti quella di base" resta alla partita dopo
		return true;
	}
	if (Weapon >= EyeArsenal::Num())
	{
		return false;
	}
	const EyeArsenal::FWeapon& W = EyeArsenal::Get(Weapon);
	if (!EyeArsenal::CanUse(W, Class, Faction))
	{
		ShowMessage(W.Faction >= 0 && W.Faction != Faction ? FString::Printf(TEXT("SOLO PER I %s"), EyeFaction::Name(W.Faction)) : FString::Printf(TEXT("LA CLASSE %s NON LA PUO' PORTARE"), EyeClass::Get(Class).Name), 2.f);
		return false;
	}
	FEyeGun& G = Guns[W.Slot];
	G.Name = W.Name;
	G.Arsenal = Weapon;
	G.bOwned = true;
	G.Rate = W.Rate; G.Pellets = W.Pellets; G.Damage = W.Damage; G.Spread = W.Spread; G.Recoil = W.Recoil;
	G.ReloadTime = W.Reload; G.bAuto = W.bAuto; G.Explode = W.Explode; G.Tracer = W.Color; G.bGlow = W.bGlow;
	G.bSilent = FString(W.Name).Contains(TEXT("SILENZ")) || FString(W.Name).Contains(TEXT("BALESTRA"));
	G.Reach = W.Reach;
	G.BlockDamage = FMath::Clamp(FMath::RoundToInt(W.Damage * W.Pellets / 60.f), 1, 6);
	G.bScope = W.bScope && W.Slot == EyeArsenal::SSniper;
	if (!G.bMelee)
	{
		G.Mag = FMath::Max(1, W.Mag);
		G.Ammo = G.Mag;
		G.MaxReserve = G.Mag * 6;
		G.Reserve = G.Mag * 3;
		// pompa e colpo per colpo solo dove ha senso (le armi piccole a caricatore si ricaricano in un colpo)
		G.bPump = BaseGuns[W.Slot].bPump && !W.bAuto && W.Rate < 2.f;
		G.bShellByShell = BaseGuns[W.Slot].bShellByShell && G.Mag <= 8;
	}
	G.Sound = EyeArsenal::ShotSound(Weapon, W.Slot);   // (Claude di Simo) ogni arma ha il suo suono
	ApplyGunLook(W.Slot);
	if (W.Slot == Current) { RefreshViewModel(); }
	SaveLoadout();
	return true;
}

void AEyeSurvivor::ApplyStartChoices()
{
	// le scelte del menu NUOVA PARTITA (EyeMenu.cpp): classe, vestito, l'editor della nave all'inizio
	if (!GConfig || bRemote)
	{
		return;
	}
	int32 C = Class, O = Outfit, Ed = 1;
	GConfig->GetInt(Section, TEXT("Class"), C, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Outfit"), O, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("StartEditor"), Ed, GGameUserSettingsIni);
	C = FMath::Clamp(C, 0, (int32)EyeClass::Num - 1);
	if (C != Class)
	{
		bForceClass = true;
		SetClass(C);
		bForceClass = false;
	}
	O = FMath::Clamp(O, 0, (int32)EyeOutfits::Num - 1);
	OutfitsOwned |= 1u << O;   // nell'editor del personaggio i vestiti sono tutti tuoi
	if (O != Outfit) { WearOutfit(O); }
	LoadPowers();
	ApplyStartPowers();   // (Claude di Simo) i 4 poteri iniziali dell'editor del personaggio
	// (Claude di Simo) il visore da pilota; nelle prove (-nomenu) c'e' sempre, per poter guidare
	int32 Vz = 2;   // mai scelto: il casco da volo (come mostra l'editor)
	GConfig->GetInt(Section, TEXT("Visor"), Vz, GGameUserSettingsIni);
	if (Vz <= 0 && FParse::Param(FCommandLine::Get(), TEXT("nomenu")) && !FParse::Param(FCommandLine::Get(), TEXT("EyeNoVisor"))) { Vz = 2; }
	Visor = FMath::Clamp(Vz, 0, EyeVisors::Num - 1);
	{ int32 Mk = 0; GConfig->GetInt(Section, TEXT("Mark"), Mk, GGameUserSettingsIni); Mark = FMath::Clamp(Mk, 0, EyeMarks::Num - 1); }   // (Claude di Simo) il segno della fazione
	{ int32 St = 0; GConfig->GetInt(Section, TEXT("Style"), St, GGameUserSettingsIni); Style = (uint32)St; }
	if (FString Cmd; FParse::Value(FCommandLine::Get(), TEXT("EyeStyle="), Cmd)) { Style = (uint32)FCString::Strtoui64(*Cmd, nullptr, 10); }   // prove: un aspetto deciso da riga di comando
	const bool bTestRun = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) || bScripted;
	if (Ed != 0 && !bTestRun && !bStartEditorDone) { StartEditorTimer = 3.f; }
}

bool AEyeSurvivor::SetClass(int32 InClass)
{
	InClass = FMath::Clamp(InClass, 0, (int32)EyeClass::Num - 1);
	if (!IsAtShip() && !bForceClass)
	{
		ShowMessage(TEXT("LA CLASSE SI CAMBIA SULLA NAVE-CASA"), 2.f);
		return false;
	}
	Class = InClass;
	AbilityTime = 0.f;
	AbilityCD = 0.f;
	// le armi che la nuova classe non puo' portare tornano quelle di base
	for (int32 s = 0; s < NumGuns; ++s)
	{
		if (Guns[s].Arsenal >= 0 && !EyeArsenal::CanUse(EyeArsenal::Get(Guns[s].Arsenal), Class, Faction))
		{
			EquipArsenal(-1, s);
		}
	}
	ShowMessage(FString::Printf(TEXT("CLASSE: %s.  P: %s"), EyeClass::Get(Class).Name, EyeClass::Get(Class).Ability), 4.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("build"), 0.7f, 1.2f); }
	SaveLoadout();
	return true;
}

void AEyeSurvivor::ReloadLook()
{
	if (!GConfig || bRemote) { return; }
	int32 O = Outfit, Vz = Visor, Mk = Mark, St = (int32)Style;
	GConfig->GetInt(Section, TEXT("Outfit"), O, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Visor"), Vz, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Mark"), Mk, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Style"), St, GGameUserSettingsIni);
	O = FMath::Clamp(O, 0, (int32)EyeOutfits::Num - 1);
	OutfitsOwned |= 1u << O;
	if (O != Outfit) { WearOutfit(O); }
	Visor = FMath::Clamp(Vz, 0, EyeVisors::Num - 1);
	Mark = FMath::Clamp(Mk, 0, EyeMarks::Num - 1);
	if ((uint32)St != Style) { Style = (uint32)St; ApplyFactionLook(Faction); }   // mani e gambe in prima persona rifatte coi colori nuovi
}

void AEyeSurvivor::SetVisor(int32 V)
{
	Visor = FMath::Clamp(V, 0, EyeVisors::Num - 1);
	if (GConfig && !bRemote)
	{
		GConfig->SetInt(Section, TEXT("Visor"), Visor, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	if (Visor > 0) { ShowMessage(FString::Printf(TEXT("VISORE: %s. ORA PUOI GUIDARE LE NAVI"), EyeVisors::Get(Visor).Name), 2.5f, true); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("build"), 0.6f, 1.4f); }
}

bool AEyeSurvivor::CheckPilotVisor()
{
	if (Visor > 0 || bRemote) { return true; }
	ShowMessage(TEXT("SENZA VISORE NON SI GUIDA: TAB > ARMADIO > VISORE DA PILOTA (O NELL'EDITOR DEL PERSONAGGIO A INIZIO PARTITA)"), 5.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("empty"), 0.9f, 0.7f); }
	return false;
}

void AEyeSurvivor::SaveLoadout() const
{
	static const bool bTesting = FParse::Param(FCommandLine::Get(), TEXT("EyeArmiTest"));   // la prova non tocca le armi di chi gioca
	if (!GConfig || bRemote || bTesting)
	{
		return;
	}
	FString L;
	for (int32 s = 0; s < NumGuns; ++s) { L += FString::Printf(TEXT("%d,"), Guns[s].Arsenal); }
	GConfig->SetInt(Section, TEXT("Class"), Class, GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("Loadout"), *L, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEyeSurvivor::LoadLoadout()
{
	if (!GConfig)
	{
		return;
	}
	int32 C = Class;
	if (GConfig->GetInt(Section, TEXT("Class"), C, GGameUserSettingsIni)) { Class = FMath::Clamp(C, 0, (int32)EyeClass::Num - 1); }
	FString L;
	if (GConfig->GetString(Section, TEXT("Loadout"), L, GGameUserSettingsIni))
	{
		TArray<FString> Parts;
		L.ParseIntoArray(Parts, TEXT(","));
		for (const FString& P : Parts)
		{
			const int32 W = FCString::Atoi(*P);
			if (W >= 0 && W < EyeArsenal::Num() && EyeArsenal::CanUse(EyeArsenal::Get(W), Class, Faction))
			{
				EquipArsenal(W);
			}
		}
	}
}

void AEyeSurvivor::UseAbility()
{
	const EyeClass::FInfo& CI = EyeClass::Get(Class);
	if (AbilityCD > 0.f)
	{
		ShowMessage(FString::Printf(TEXT("%s: ANCORA %.0f S"), CI.Ability, AbilityCD), 0.8f);
		return;
	}
	AbilityCD = CI.Cooldown;
	AbilityTime = CI.Duration;
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector Feet = GetActorLocation();
	switch (Class)
	{
	case EyeClass::Infiltrator:
		ShowMessage(TEXT("MIMETICA: NON TI VEDONO"), 1.5f);
		if (S) { S->Play2D(TEXT("eye_whisper"), 0.6f, 1.5f); }
		break;
	case EyeClass::LightAssault:
	{
		const FVector Dir = FRotator(FMath::Max(Pitch, 10.f), Yaw, 0.f).Vector();
		Vel += Dir * 1500.f + FVector(0, 0, 500.f);
		JetFuel = 1.f;
		if (FX) { FX->Smoke(Feet + FVector(0, 0, 40.f), 6, 40.f, FLinearColor(0.6f, 0.5f, 0.4f), 1.2f, 0.f); FX->Fireball(Feet + FVector(0, 0, 50.f), 60.f); }
		if (S) { S->Play2D(TEXT("jump"), 1.f, 0.6f); }
		break;
	}
	case EyeClass::Medic:
		Heal(60.f);
		RestoreLimbs();
		if (FX) { FX->Flash(Feet + FVector(0, 0, 100.f), FLinearColor(0.3f, 1.f, 0.4f), 20.f, 900.f, 0.4f); FX->Sparks(Feet + FVector(0, 0, 90.f), FVector::UpVector, 30, FLinearColor(0.3f, 1.f, 0.4f), 500.f); }
		ShowMessage(TEXT("CURA: +60"), 1.2f);
		if (S) { S->Play2D(TEXT("heal"), 0.9f, 1.f); }
		break;
	case EyeClass::Engineer:
		RefillAmmo();
		GiveGrenades(2);
		ShowMessage(TEXT("CASSA DI MUNIZIONI: TUTTO PIENO"), 1.5f);
		if (S) { S->Play2D(TEXT("reload_mag"), 1.f, 0.8f); }
		break;
	case EyeClass::Heavy:
		ShowMessage(TEXT("SCUDO ACCESO"), 1.2f);
		if (FX) { FX->Flash(Feet + FVector(0, 0, 100.f), FLinearColor(1.f, 0.3f, 0.25f), 20.f, 600.f, 0.3f); }
		if (S) { S->Play2D(TEXT("impact_metal"), 0.8f, 0.6f); }
		break;
	case EyeClass::Max:
		ShowMessage(TEXT("CARICA!"), 1.f);
		Trauma = FMath::Min(1.f, Trauma + 0.4f);
		if (S) { S->Play2D(TEXT("ship_launch"), 0.5f, 1.6f); }
		break;
	default:
		break;
	}
}

void AEyeSurvivor::UpdateAbility(float Dt)
{
	AbilityCD = FMath::Max(0.f, AbilityCD - Dt);
	AbilityTime = FMath::Max(0.f, AbilityTime - Dt);
	// chiuso il menu iniziale: classe e vestito scelti, poi l'editor della nave (una volta)
	const UEyeSessions* Ses = UEyeSessions::Get(this);
	const bool bMenuClosed = !Ses || Ses->bMenuDone || FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	if (!bChoicesApplied && bMenuClosed && bWorldReady)
	{
		bChoicesApplied = true;
		ApplyStartChoices();
	}
	if (StartEditorTimer > 0.f && bMenuClosed && !IsInMenu())
	{
		StartEditorTimer -= Dt;
		if (StartEditorTimer <= 0.f)
		{
			bStartEditorDone = true;
			AEyeTerraBase* B = AEyeTerraBase::Get(this);
			if (B && !B->IsFlying() && !B->IsEditing())
			{
				B->ToggleEditor(this);
				ShowMessage(TEXT("CANTIERE: SISTEMA LA NAVE COME VUOI (N PER USCIRE)"), 4.f);
			}
		}
	}
	// il cannocchiale: si apre piano, si chiude muovendosi o con F
	if (bSpyglass && (In.Move.SizeSquared() > 0.1f || bDead || IsInMenu())) { bSpyglass = false; }
	Spyglass = FMath::FInterpTo(Spyglass, bSpyglass ? 1.f : 0.f, Dt, 8.f);
	if (In.bAbility && !bDead && !IsInMenu())
	{
		UseAbility();
	}
	// K: la nave vola da te; N: l'editor della nave (posata, vicino)
	if (!bDead && !IsInMenu() && (In.bCallShip || In.bShipEditor))
	{
		if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
		{
			if (In.bCallShip) { B->CallShip(this); }
			else { B->ToggleEditor(this); }
		}
	}
	// il MAX in carica travolge chi trova davanti
	if (Class == EyeClass::Max && AbilityTime > 0.f)
	{
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && It->IsHostile() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 180.f)
			{
				It->Kicked(FRotator(0.f, Yaw, 0.f).Vector(), this);
			}
		}
	}
}

// ----------------------------------------------------------------------
// LA RUOTA DELLE ARMI: un posto per tipo, e dentro il posto tutta la famiglia (l'arma di base + quelle
// dell'arsenale dello stesso tipo). Con la ruota aperta: clic sinistro il modello dopo, destro quello prima.
// ----------------------------------------------------------------------
namespace
{
	void FamilyList(int32 Slot, TArray<int32>& Out)
	{
		Out.Reset();
		Out.Add(-1);   // l'arma di base del posto
		for (int32 i = 0; i < EyeArsenal::Num(); ++i)
		{
			if (EyeArsenal::Get(i).Slot == Slot) { Out.Add(i); }
		}
	}
}

void AEyeSurvivor::CycleFamily(int32 Slot, int32 Dir)
{
	if (Slot < 0 || Slot >= NumGuns)
	{
		return;
	}
	TArray<int32> L;
	FamilyList(Slot, L);
	if (L.Num() < 2)
	{
		ShowMessage(TEXT("NESSUN ALTRO MODELLO DI QUESTO TIPO"), 1.2f);
		return;
	}
	const int32 Cur = FMath::Max(0, L.IndexOfByKey(Guns[Slot].Arsenal));
	const int32 Next = L[(Cur + Dir + L.Num()) % L.Num()];
	EquipArsenal(Next, Slot);
	Guns[Slot].bOwned = true;   // tutto sbloccato
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("reload_mag"), 0.6f, 1.3f); }
}

void AEyeSurvivor::GetFamilyInfo(int32 Slot, int32& OutIndex, int32& OutCount) const
{
	TArray<int32> L;
	FamilyList(FMath::Clamp(Slot, 0, NumGuns - 1), L);
	OutCount = L.Num();
	OutIndex = FMath::Max(0, L.IndexOfByKey(Guns[FMath::Clamp(Slot, 0, NumGuns - 1)].Arsenal)) + 1;
}
