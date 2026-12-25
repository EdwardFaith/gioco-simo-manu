// EYE IN THE SKY - L'ARSENALE E LE CLASSI (come in PlanetSide 2).
//
// CLASSI: Infiltrato, Assalto leggero, Medico, Ingegnere, Assalto pesante, MAX.
// Ognuna ha la sua resistenza, la sua velocita', un'abilita' (tasto V a piedi)
// e le armi che puo' portare. La classe si cambia SULLA NAVE-CASA (menu del
// ragno, TAB, pagina CLASSE).
//
// ARSENALE: 60 armi nuove (pistole, pompe, fucili, mischia - spade laser
// comprese -, precisione, energia, esplosivi, doppiette). Ogni arma va in uno
// degli 8 posti (1-8, ruota delle armi) al posto di quella che c'era: si
// scelgono dalla pagina ARSENALE, sulla nave. Alcune sono di UNA fazione sola
// (la sua tecnologia): Seguaci laser rossi, Fedeli plasma d'oro che scoppia,
// Fnord acido e sciami.
#pragma once

#include "CoreMinimal.h"

namespace EyeClass
{
	enum : uint8 { Infiltrator = 0, LightAssault, Medic, Engineer, Heavy, Max, Num };
	struct FInfo
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		const TCHAR* Ability;
		float Armor;        // quanto danno prende (1 = normale; 0.4 = prende il 40%)
		float Speed;        // moltiplica la corsa
		float Cooldown;     // secondi fra un'abilita' e l'altra
		float Duration;     // quanto dura l'abilita'
		FLinearColor Color;
	};
	EYEINTHESKY_API const FInfo& Get(int32 Class);
}

namespace EyeArsenal
{
	/** I posti delle armi (sono i tasti 1-8). */
	enum : uint8 { SPistol = 0, SShotgun, SRifle, SMelee, SSniper, SEnergy, SExplosive, SDouble, NumSlots };
	EYEINTHESKY_API const TCHAR* SlotName(int32 Slot);

	struct FWeapon
	{
		const TCHAR* Name = TEXT("");
		uint8 Slot = 0;
		int8 Faction = -1;          // -1 tutti; 0 Seguaci, 1 Fedeli, 2 Fnord
		uint8 Classes = 0x3F;       // bit = EyeClass
		float Damage = 30.f;        // per pallino / per colpo
		float Rate = 2.f;           // colpi al secondo
		int32 Mag = 10;
		int32 Pellets = 1;
		float Spread = 1.f;
		float Recoil = 3.f;
		float Reload = 2.f;
		bool bAuto = false;
		bool bScope = false;
		float Explode = 0.f;        // raggio dell'esplosione (cm)
		FLinearColor Color = FLinearColor(1.f, 0.75f, 0.35f);   // tracciante / lama
		bool bGlow = false;         // la striscia accesa sull'arma (e la lama di luce, nella mischia)
		float Reach = 260.f;        // mischia: quanto arriva
		const TCHAR* Desc = TEXT("");
	};
	EYEINTHESKY_API int32 Num();
	EYEINTHESKY_API const FWeapon& Get(int32 Index);
	/** (Claude di Simo) la voce di quest'arma (Tools/make_weapon_sounds.py); Index < 0: l'arma base del posto Slot. */
	EYEINTHESKY_API FName ShotSound(int32 Index, int32 Slot);
	/** La puo' prendere questa classe, di questa fazione? */
	EYEINTHESKY_API bool CanUse(const FWeapon& W, int32 Class, int32 Faction);
}
