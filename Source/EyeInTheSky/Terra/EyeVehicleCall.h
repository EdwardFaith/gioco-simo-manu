// EYE IN THE SKY - (Claude di Simo) CHIAMARE I VEICOLI: tieni T e si apre la ruota coi 7 mezzi della tua fazione. Vale per ogni giocatore.
// Decide chi ospita (AEyeTerraController::Server_CallVehicle): cerca il posto, manda via il mezzo di prima se e' vuoto, fa arrivare quello nuovo.
#pragma once
#include "CoreMinimal.h"

namespace EyeCall
{
	constexpr int32 Num = 7;            // 0 veloce, 1 corazzato, 2 assalto aereo, 3 fortezza volante, 4 barca, 5 nave da guerra, 6 sottomarino
	constexpr float Wait = 20.f;        // secondi fra una chiamata e l'altra
	constexpr float ArriveLen = 2.5f;   // quanto dura l'arrivo
	enum ECode : uint8 { Ok, Early, NoRoom, NoSea, Dead, Shield /* (Claude di Manu) dentro lo scudo di una citta' nemica */ };
	struct FInfo { const TCHAR* Name; float Kmh, Life; int32 Seats; };
	FInfo Info(int32 Faction, int32 Ride);
	const TCHAR* RoleName(int32 Ride);
	const TCHAR* Icon(int32 Ride);      // un simbolo per EyeArt::Glyph
	inline bool IsSea(int32 Ride) { return Ride >= 4; }
}
