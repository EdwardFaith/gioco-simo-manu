#include "Roguelite/EyeRunComponent.h"
#include "Roguelite/EyeMetaSave.h"
#include "Roguelite/EyeRunCarrier.h"
#include "Core/EyeCharacter.h"
#include "Core/EyePlayerController.h"
#include "Combat/EyePowersComponent.h"
#include "EyeInTheSky.h"

#include "Kismet/GameplayStatics.h"

namespace
{
	const FEyeShopEntry GCatalog[] =
	{
		{ EEyeShopItem::Teleport, TEXT("Teletrasporto"),
		  TEXT("Scatto quantistico. Nessuno si e' mai lamentato degli effetti collaterali. Nessuno."), 60, false },
		{ EEyeShopItem::TimeStop, TEXT("Fermo Tempo"),
		  TEXT("Ferma tutto per 4 secondi. Il conto no."), 120, false },
		{ EEyeShopItem::MindHack, TEXT("Hacking Mentale"),
		  TEXT("Entra nella testa del nemico. Uscita non garantita (per lui)."), 150, false },
		{ EEyeShopItem::Syringe, TEXT("Siringa di Upronio"),
		  TEXT("Sopravvivi a un colpo. Da non assumere ne' a stomaco pieno ne' vuoto."), 40, true },
		{ EEyeShopItem::Shotgun, TEXT("Spaccacattedrali (illegale)"),
		  TEXT("Fucile a pompa, 8 pallettoni. Vietato in 400 sistemi, consigliato in 401."), 90, false },
		{ EEyeShopItem::Smg, TEXT("Eresia (illegale)"),
		  TEXT("Mitra a raffica. Benedetto da nessuno, temuto da tutti."), 110, false },
	};
}

UEyeRunComponent::UEyeRunComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AEyePlayerController* UEyeRunComponent::GetPC() const
{
	return Cast<AEyePlayerController>(GetOwner());
}

TConstArrayView<FEyeShopEntry> UEyeRunComponent::GetCatalog()
{
	return MakeArrayView(GCatalog);
}

void UEyeRunComponent::BeginRun(bool bShopRun)
{
	Credits = StartingCredits;
	Kills = 0;

	if (!bShopRun)
	{
		return; // stanze di prova: niente cicli, niente economia
	}

	// Il ciclo avanza a ogni run e sopravvive alla morte.
	UEyeMetaSave* Save = Cast<UEyeMetaSave>(UGameplayStatics::LoadGameFromSlot(UEyeMetaSave::SlotName, 0));
	if (!Save)
	{
		Save = Cast<UEyeMetaSave>(UGameplayStatics::CreateSaveGameObject(UEyeMetaSave::StaticClass()));
	}
	Save->Cycle += 1;
	Cycle = Save->Cycle;
	UGameplayStatics::SaveGameToSlot(Save, UEyeMetaSave::SlotName, 0);
	UE_LOG(LogEye, Log, TEXT("Inizia il ciclo %d."), Cycle);
}

void UEyeRunComponent::AddCredits(int32 Amount, const FString& Reason, bool bKill)
{
	Credits += Amount;
	if (bKill)
	{
		++Kills;
	}
	if (AEyePlayerController* PC = GetPC())
	{
		PC->ShowMessage(FString::Printf(TEXT("+%d crediti  -  %s"), Amount, *Reason), 1.5f);
	}
}

int32 UEyeRunComponent::GetPrice(int32 Index, int32 DiscountItem, int32 DiscountPercent)
{
	const int32 Base = GCatalog[Index].Price;
	return (Index == DiscountItem) ? FMath::RoundToInt(Base * (100 - DiscountPercent) / 100.f) : Base;
}

bool UEyeRunComponent::IsOwned(int32 Index) const
{
	const AEyePlayerController* PC = GetPC();
	switch (GCatalog[Index].Item)
	{
	case EEyeShopItem::Teleport: return PC && PC->Powers->IsUnlocked(EEyePower::Teleport);
	case EEyeShopItem::TimeStop: return PC && PC->Powers->IsUnlocked(EEyePower::TimeStop);
	case EEyeShopItem::MindHack: return PC && PC->Powers->IsUnlocked(EEyePower::MindHack);
	case EEyeShopItem::Syringe:  return GetSyringes() >= MaxSyringes;
	case EEyeShopItem::Shotgun:  return OwnedWeapons[1];
	case EEyeShopItem::Smg:      return OwnedWeapons[2];
	default: return false;
	}
}

FString UEyeRunComponent::Buy(int32 Index, int32 DiscountItem, int32 DiscountPercent)
{
	AEyePlayerController* PC = GetPC();
	if (!PC || Index < 0 || Index >= UE_ARRAY_COUNT(GCatalog))
	{
		return FString();
	}
	const FEyeShopEntry& Entry = GCatalog[Index];

	if (IsOwned(Index))
	{
		return Entry.bConsumable ? TEXT("Il commesso: \"Di piu' non ne reggi. Fidati, l'ho visto succedere.\"")
		                         : TEXT("Il commesso: \"Ce l'hai gia'. Niente resi, niente doppioni.\"");
	}

	const int32 Price = GetPrice(Index, DiscountItem, DiscountPercent);
	if (Credits < Price)
	{
		return FString::Printf(TEXT("Il commesso: \"Ti mancano %d crediti. Qui non si fa credito. Ironico, vero?\""), Price - Credits);
	}
	Credits -= Price;

	AEyeCharacter* Body = PC->GetPlayerBody();
	switch (Entry.Item)
	{
	case EEyeShopItem::Teleport: PC->Powers->SetUnlocked(EEyePower::Teleport, true); break;
	case EEyeShopItem::TimeStop: PC->Powers->SetUnlocked(EEyePower::TimeStop, true); break;
	case EEyeShopItem::MindHack: PC->Powers->SetUnlocked(EEyePower::MindHack, true); break;
	case EEyeShopItem::Syringe:
		if (Body) { ++Body->Shields; } else { ++PendingSyringes; }
		break;
	case EEyeShopItem::Shotgun:
		OwnedWeapons[1] = true;
		PendingWeapon = 1;
		if (Body) { Body->SetWeapon(EEyeWeapon::Shotgun); }
		break;
	case EEyeShopItem::Smg:
		OwnedWeapons[2] = true;
		PendingWeapon = 2;
		if (Body) { Body->SetWeapon(EEyeWeapon::Smg); }
		break;
	default: break;
	}

	UE_LOG(LogEye, Log, TEXT("Comprato %s per %d crediti."), Entry.Name, Price);
	return FString::Printf(TEXT("Comprato: %s. Grazie per aver scelto Edward-Industries."), Entry.Name);
}

int32 UEyeRunComponent::GetSyringes() const
{
	const AEyePlayerController* PC = GetPC();
	const AEyeCharacter* Body = PC ? PC->GetPlayerBody() : nullptr;
	return (Body ? Body->Shields : 0) + PendingSyringes;
}

void UEyeRunComponent::ApplyToBody(AEyeCharacter* Body)
{
	if (!Body)
	{
		return;
	}
	Body->Shields += PendingSyringes;
	PendingSyringes = 0;
	Body->SetWeapon(static_cast<EEyeWeapon>(PendingWeapon));
}

void UEyeRunComponent::SaveTo(FEyeRunState& Out) const
{
	const AEyePlayerController* PC = GetPC();
	const AEyeCharacter* Body = PC ? PC->GetPlayerBody() : nullptr;
	Out.bActive = true;
	Out.Credits = Credits;
	Out.Cycle = Cycle;
	Out.Kills = Kills;
	Out.Syringes = GetSyringes();
	Out.Weapon = Body ? static_cast<int32>(Body->Weapon) : PendingWeapon;
	Out.OwnedWeapons = { OwnedWeapons[0], OwnedWeapons[1], OwnedWeapons[2] };
	Out.Powers.Reset();
	for (const EEyePower P : { EEyePower::TimeStop, EEyePower::MindHack, EEyePower::Teleport })
	{
		Out.Powers.Add(PC && PC->Powers->IsUnlocked(P));
	}
}

void UEyeRunComponent::LoadFrom(const FEyeRunState& In)
{
	Credits = In.Credits;
	Cycle = In.Cycle;
	Kills = In.Kills;
	PendingSyringes = In.Syringes;
	PendingWeapon = In.Weapon;
	for (int32 i = 0; i < 3 && i < In.OwnedWeapons.Num(); ++i)
	{
		OwnedWeapons[i] = In.OwnedWeapons[i];
	}
	if (AEyePlayerController* PC = GetPC())
	{
		const EEyePower Order[3] = { EEyePower::TimeStop, EEyePower::MindHack, EEyePower::Teleport };
		for (int32 i = 0; i < 3; ++i)
		{
			PC->Powers->SetUnlocked(Order[i], In.Powers.IsValidIndex(i) && In.Powers[i]);
		}
		// Il corpo puo' essere gia' stato posseduto prima di BeginPlay: consegna subito.
		if (AEyeCharacter* Body = PC->GetPlayerBody())
		{
			ApplyToBody(Body);
		}
	}
	UE_LOG(LogEye, Log, TEXT("Run ripresa: ciclo %d, crediti %d, siringhe %d."), Cycle, Credits, PendingSyringes);
}
