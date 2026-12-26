// EYE IN THE SKY - L'ARSENALE E L'ABILITA' DELLA FAZIONE.
//
// Le CLASSI non ci sono piu' (chiesto da Simo): quello che cambia fra un giocatore e l'altro e' la FAZIONE.
// Ogni fazione ha la sua abilita' (tasto P a piedi): EyeFactionSkill.
//
// ARSENALE: 60 armi (pistole, pompe, fucili, mischia - spade laser comprese -, precisione, energia,
// esplosivi, doppiette). Ogni arma va in uno degli 8 posti (1-8, ruota delle armi) al posto di quella
// che c'era: si scelgono dalla pagina ARSENALE, sulla nave.
#pragma once

#include "CoreMinimal.h"

namespace EyeFactionSkill
{
	struct FInfo
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		float Cooldown;     // secondi fra una volta e l'altra
		float Duration;     // quanto dura
	};
	EYEINTHESKY_API const FInfo& Get(int32 Faction);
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
}
