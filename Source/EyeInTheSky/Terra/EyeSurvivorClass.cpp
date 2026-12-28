// EYE IN THE SKY - TERRA: l'ABILITA' DELLA FAZIONE e l'ARSENALE (Terra/EyeArsenal).
// Stessa classe di EyeSurvivor.cpp, file a parte.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFactionTrip.h"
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
	if (GunAccents.IsValidIndex(G.Body) && GunAccents[G.Body])
	{
		GunAccents[G.Body]->SetHiddenInGame(!G.bGlow);
		GunAccents[G.Body]->SetCustomPrimitiveDataVector4(0, FVector4(G.Tracer.R, G.Tracer.G, G.Tracer.B, 14.f));
	}
	if (G.Body == EyeArsenal::SMelee)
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
	if (bRites)
	{
		// (Claude di Simo) con Fnord e Fedeli le armi restano da parte: si cambia quella che ritrovano i Seguaci
		for (int32 i = 0; i < NumGuns; ++i) { Swap(Guns[i], GunsKept[i]); }
		bRites = false;
		const bool b = EquipArsenal(Weapon, Slot);
		bRites = true;
		for (int32 i = 0; i < NumGuns; ++i) { Swap(Guns[i], GunsKept[i]); }
		if (bRobotGuns) { for (int32 i = 0; i < NumGuns; ++i) { ApplyGunLook(i); } }   // le armi dei robot riprendono il loro aspetto
		return b;
	}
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
	// le scelte del menu NUOVA PARTITA (EyeMenu.cpp): vestito, l'editor della nave all'inizio
	if (!GConfig || bRemote)
	{
		return;
	}
	int32 O = Outfit, Ed = 1;
	GConfig->GetInt(Section, TEXT("Outfit"), O, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("StartEditor"), Ed, GGameUserSettingsIni);
	O = FMath::Clamp(O, 0, (int32)EyeOutfits::Num - 1);
	OutfitsOwned |= 1u << O;   // nell'editor del personaggio i vestiti sono tutti tuoi
	if (O != Outfit) { WearOutfit(O); }
	LoadPowers();
	ApplyStartPowers();   // (Claude di Simo) i 4 poteri iniziali dell'editor del personaggio
	// (Claude di Simo) il visore da pilota; nelle prove (-nomenu) c'e' sempre, per poter guidare
	int32 Vz = 0;   // (il visore non c'e' piu': al suo posto viaggia LA CLASSE, 1..3. Net/EyeAvatarClass.cpp)
	GConfig->GetInt(Section, TEXT("Kind"), Vz, GGameUserSettingsIni);
	FParse::Value(FCommandLine::Get(), TEXT("EyeKind="), Vz);
	Visor = FMath::Clamp(Vz, 0, 2) + 1;
	{ int32 Mk = 0; GConfig->GetInt(Section, TEXT("Mark"), Mk, GGameUserSettingsIni); Mark = FMath::Clamp(Mk, 0, EyeMarks::Num - 1); }   // (Claude di Simo) il segno della fazione
	FEyeStyle::Upgrade();
	{ int32 St = 0; GConfig->GetInt(Section, TEXT("Style"), St, GGameUserSettingsIni); Style = (uint32)St; }
	if (FString Cmd; FParse::Value(FCommandLine::Get(), TEXT("EyeStyle="), Cmd)) { Style = (uint32)FCString::Strtoui64(*Cmd, nullptr, 10); }   // prove: un aspetto deciso da riga di comando
	const bool bTestRun = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) || bScripted;
	if (Ed != 0 && !bTestRun && !bStartEditorDone) { StartEditorTimer = 3.f; }
}

void AEyeSurvivor::ReloadLook()
{
	if (!GConfig || bRemote) { return; }
	int32 O = Outfit, Vz = Visor - 1, Mk = Mark, St = (int32)Style;
	GConfig->GetInt(Section, TEXT("Outfit"), O, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Kind"), Vz, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Mark"), Mk, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Style"), St, GGameUserSettingsIni);
	O = FMath::Clamp(O, 0, (int32)EyeOutfits::Num - 1);
	OutfitsOwned |= 1u << O;
	if (O != Outfit) { WearOutfit(O); }
	Visor = FMath::Clamp(Vz, 0, 2) + 1;
	Mark = FMath::Clamp(Mk, 0, EyeMarks::Num - 1);
	if ((uint32)St != Style) { Style = (uint32)St; ApplyFactionLook(Faction); }   // mani e gambe in prima persona rifatte coi colori nuovi
}

void AEyeSurvivor::SetVisor(int32 V)
{
	Visor = FMath::Clamp(V, 1, 3);
	if (GConfig && !bRemote)
	{
		GConfig->SetInt(Section, TEXT("Kind"), Visor - 1, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	ShowMessage(FEyeAvatar::KindName(Faction, Visor), 2.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("build"), 0.6f, 1.4f); }
}

bool AEyeSurvivor::CheckPilotVisor() { return true; }   // (Claude di Simo) il casco da pilota non c'e' piu': guidano tutti

void AEyeSurvivor::SaveLoadout() const
{
	static const bool bTesting = FParse::Param(FCommandLine::Get(), TEXT("EyeArmiTest"));   // la prova non tocca le armi di chi gioca
	if (!GConfig || bRemote || bTesting || bRites)
	{
		return;
	}
	FString L;
	for (int32 s = 0; s < NumGuns; ++s) { L += FString::Printf(TEXT("%d,"), Guns[s].Arsenal); }
	GConfig->SetString(Section, TEXT("Loadout"), *L, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEyeSurvivor::LoadLoadout()
{
	if (!GConfig)
	{
		return;
	}
	FString L;
	if (GConfig->GetString(Section, TEXT("Loadout"), L, GGameUserSettingsIni))
	{
		TArray<FString> Parts;
		L.ParseIntoArray(Parts, TEXT(","));
		for (const FString& P : Parts)
		{
			const int32 W = FCString::Atoi(*P);
			if (W >= 0 && W < EyeArsenal::Num())
			{
				EquipArsenal(W);
			}
		}
	}
}

void AEyeSurvivor::UseAbility()
{
	const EyeFactionSkill::FInfo& CI = EyeFactionSkill::Get(Faction);
	if (AbilityCD > 0.f)
	{
		ShowMessage(FString::Printf(TEXT("%s: ANCORA %.0f S"), CI.Name, AbilityCD), 0.8f);
		return;
	}
	AbilityCD = CI.Cooldown;
	AbilityTime = CI.Duration;
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector Feet = GetActorLocation();
	switch (Faction)
	{
	case 0:   // SEGUACI: il rifornimento
		RefillAmmo();
		GiveGrenades(2);
		ShowMessage(TEXT("RIFORNIMENTO: TUTTO PIENO"), 1.5f);
		if (S) { S->Play2D(TEXT("reload_mag"), 1.f, 0.8f); }
		break;
	case 1:   // FEDELI: la guarigione
		Heal(60.f);
		RestoreLimbs();
		if (FX) { FX->Flash(Feet + FVector(0, 0, 100.f), FLinearColor(1.f, 0.8f, 0.35f), 20.f, 900.f, 0.4f); FX->Sparks(Feet + FVector(0, 0, 90.f), FVector::UpVector, 30, FLinearColor(1.f, 0.8f, 0.35f), 500.f); }
		ShowMessage(TEXT("GUARIGIONE: +60"), 1.2f);
		if (S) { S->Play2D(TEXT("heal"), 0.9f, 1.f); }
		break;
	case 2:   // FNORD: il mimetismo
		ShowMessage(TEXT("MIMETISMO: NON TI VEDONO"), 1.5f);
		if (S) { S->Play2D(TEXT("eye_whisper"), 0.6f, 1.5f); }
		break;
	default:
		break;
	}
}

void AEyeSurvivor::UpdateAbility(float Dt)
{
	AbilityCD = FMath::Max(0.f, AbilityCD - Dt);
	AbilityTime = FMath::Max(0.f, AbilityTime - Dt);
	// chiuso il menu iniziale: vestito scelti, poi l'editor della nave (una volta)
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
	FEyeTrip::Tick(this, Dt);        // (Claude di Simo) i viaggi nello spazio delle fazioni
	FEyeClassWork::Tick(this, Dt);   // (Claude di Simo) le abilita' delle nove classi
	if (In.bAbility && !bDead && !IsInMenu() && GetKind() <= 0)
	{
		UseAbility();
	}
	// K: la nave vola da te; N: l'editor della nave (posata, vicino)
	if (!bDead && !IsInMenu() && (In.bCallShip || In.bShipEditor))
	{
		if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
		{
			if (In.bCallShip && FEyeTrip::Allowed(this)) { ShowMessage(TEXT("NELLA CONQUISTA SI VIAGGIA DALLA MAPPA (M)"), 2.5f, true); }   // la nave madre resta alla campagna
			else if (In.bCallShip) { B->CallShip(this); }
			else { B->ToggleEditor(this); }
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
	if (bRites) { return; }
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
	OutCount = bRites ? 1 : L.Num();
	OutIndex = FMath::Max(0, L.IndexOfByKey(Guns[FMath::Clamp(Slot, 0, NumGuns - 1)].Arsenal)) + 1;
}
