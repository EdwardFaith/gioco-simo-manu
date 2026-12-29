// EYE IN THE SKY - (Claude di Simo) I POTERI SALVATI: esperienza e ranghi dei dodici poteri, il livello, e i 4 poteri scelti.
// Stanno in GameUserSettings.ini (sezione EyeInTheSky) come la classe e le armi: PowerXP, PowerLevel, e StartPower0..3, gli stessi
// dell'editor del personaggio (cosi' menu e gioco dicono sempre la stessa cosa). NUOVA PARTITA li azzera (SEyeMenu::ResetProgress).
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeTerraItems.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace { const TCHAR* PowerSection = TEXT("EyeInTheSky"); }

bool AEyeSurvivor::PowerSaveOn() const
{
	// le prove (-nomenu) non toccano i poteri veri di chi gioca
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	static const bool bSaveTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSalvaPoteriTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeSalvaPoteriCheck"));
	return GConfig && !bRemote && (!bTest || bSaveTest);
}

void AEyeSurvivor::SavePowers()
{
	bPowersDirty = false;
	PowerSaveTimer = 0.f;
	if (!PowerSaveOn() || !bChoicesApplied || EyeStory::Active()) { return; }   // (Claude di Manu) in campagna c'e' un potere solo: non sono i tuoi scelti. E mai prima di averli letti: si scriverebbero degli zeri
	FString L;
	for (int32 p = 0; p < EyeItems::P_Num; ++p) { L += FString::Printf(TEXT("%.1f,"), PowerXP[p]); }
	GConfig->SetString(PowerSection, TEXT("PowerXP"), *L, GGameUserSettingsIni);
	GConfig->SetInt(PowerSection, TEXT("PowerLevel"), PowerLevel, GGameUserSettingsIni);
	for (int32 k = 0; k < NumEquip; ++k) { GConfig->SetInt(PowerSection, *FString::Printf(TEXT("StartPower%d"), k), Equipped[k], GGameUserSettingsIni); }
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEyeSurvivor::LoadPowers()
{
	if (!PowerSaveOn()) { return; }
	int32 Lv = 1;
	GConfig->GetInt(PowerSection, TEXT("PowerLevel"), Lv, GGameUserSettingsIni);
	PowerLevel = FMath::Clamp(Lv, 1, 3);
	FString L;
	GConfig->GetString(PowerSection, TEXT("PowerXP"), L, GGameUserSettingsIni);
	TArray<FString> Parts;
	L.ParseIntoArray(Parts, TEXT(","));
	FString Say;
	for (int32 p = 0; p < EyeItems::P_Num; ++p)
	{
		const float XP = Parts.IsValidIndex(p) ? FCString::Atof(*Parts[p]) : 0.f;
		PowerXP[p] = FMath::IsFinite(XP) ? FMath::Clamp(XP, 0.f, 1.e6f) : 0.f;
		PowerRank[p] = 0;
		while (PowerRank[p] < MaxPowerRank && PowerXP[p] >= RankXP(PowerRank[p] + 1)) { ++PowerRank[p]; }
		Say += FString::Printf(TEXT("%d "), PowerRank[p]);
	}
	bPowersDirty = false;
	UE_LOG(LogTemp, Display, TEXT("EyePoteri: caricati, livello %d, ranghi %s"), PowerLevel, *Say);
}

void AEyeSurvivor::TickPowerSave(float Dt)
{
	if (bPowersDirty && (PowerSaveTimer += Dt) > 15.f) { SavePowers(); }
	// -EyeSalvaPoteriTest: guadagna, sceglie, esce. Poi -EyeSalvaPoteriCheck: li ritrova, NUOVA PARTITA li azzera.
	static const bool bWrite = FParse::Param(FCommandLine::Get(), TEXT("EyeSalvaPoteriTest"));
	static const bool bCheck = FParse::Param(FCommandLine::Get(), TEXT("EyeSalvaPoteriCheck"));
	if ((!bWrite && !bCheck) || bRemote || GetWorld()->GetTimeSeconds() < 14.f) { return; }
	static int32 Step = 0;
	auto Say = [this](const TCHAR* What)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeSalvaPoteri: %s: livello %d, Fiamma rango %d (%.1f), Fulmine %d (%.1f), Gelo %d (%.1f), scelti %d %d %d %d"), What, PowerLevel,
			PowerRank[EyeItems::P_Fire], PowerXP[EyeItems::P_Fire], PowerRank[EyeItems::P_Bolt], PowerXP[EyeItems::P_Bolt], PowerRank[EyeItems::P_Frost], PowerXP[EyeItems::P_Frost],
			Equipped[0], Equipped[1], Equipped[2], Equipped[3]);
	};
	if (Step == 0 && bWrite)
	{
		GainPowerXP(EyeItems::P_Fire, 60.f);
		GainPowerXP(EyeItems::P_Bolt, 9.f);
		PowerLevel = 2;
		EquipPower(0, EyeItems::P_Swarm);
		EquipPower(3, EyeItems::P_Shield);
		GainPowerXP(EyeItems::P_Frost, 3.f);   // non sale di rango: lo salva solo l'uscita
		Say(TEXT("PRIMA di uscire"));
		FPlatformMisc::RequestExit(false);
	}
	else if (Step == 0)
	{
		Say(TEXT("RIAPERTO"));
		ForgetPowers();
		LoadPowers();
		Say(TEXT("dopo NUOVA PARTITA"));
		FPlatformMisc::RequestExit(false);
	}
	Step = 1;
}

void AEyeSurvivor::ForgetPowers()
{
	for (int32 p = 0; p < EyeItems::P_Num; ++p) { PowerXP[p] = 0.f; PowerRank[p] = 0; }
	PowerLevel = 1;
	bPowersDirty = false;
	if (!PowerSaveOn()) { return; }
	for (const TCHAR* K : { TEXT("PowerXP"), TEXT("PowerLevel") }) { GConfig->RemoveKey(PowerSection, K, GGameUserSettingsIni); }
	GConfig->Flush(false, GGameUserSettingsIni);
}

void AEyeSurvivor::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bPowersDirty) { SavePowers(); }
	Super::EndPlay(Reason);
}
