// EYE IN THE SKY - (Claude di Manu) LA CITTA' SOTTO: la citta' sepolta dove comincia la campagna (Terra/EyeStory.h).
// Una caverna di 235 x 165 metri con dentro un pezzo di citta' vera (strade, palazzi in cui si entra, insegne, un canale, una ferrovia
// sospesa, i piloni che tengono su la terra) e sopra una montagna. In fondo c'e' il POZZO: un buco nella volta, l'unica luce del giorno,
// con la gru dei Seguaci dentro; in superficie, attorno al buco, la loro piccola base.
// La fa il generatore, colonna per colonna, SOLO quando la campagna accende il posto (Set): il mondo della guerra non cambia.
// Coordinate della citta': U, V = blocchi dall'incrocio dei due viali (FSite::O). Il viale grande e' V 0..28, si guarda verso +U.
#pragma once

#include "CoreMinimal.h"

class AEyeVoxelWorld;
namespace EyeTerra { struct FGenerator; struct FColumnSample; struct FSprawlLot; struct FBuilding; }

namespace EyeDeep
{
	constexpr int32 Floor = 37;         // la quota delle strade di sotto (sopra l'acqua del canale, che sta a 34)
	constexpr int32 Top = 160;          // la quota della cima, dove sta la base
	constexpr float HalfU = 235.f, HalfV = 165.f, High = 98.f;   // la caverna
	// il posto del risveglio, scavato nella parete ovest: X, Y, Z della storia (EyeStoryKit) = U + StoryU, V - StoryV, quota - StoryZ
	constexpr int32 StoryU = 292, StoryV = 14, StoryZ = Floor + 24;
	constexpr int32 HallX = 40, NaveY = 6, HallY = 14, NaveH = 15, AisleH = 6, DoorY = 2, DoorH = 5;   // la sala dei server
	constexpr int32 CtrX0 = 43, CtrX1 = 57, CtrY = 9, CtrH = 7;       // la sala di controllo
	constexpr int32 TerX0 = 60, TerX1 = 76, TerY = 9;                 // la terrazza
	constexpr int32 StairX = 62, StairY = 10;                         // la scala che scende al viale (24 gradini verso +X, larga 3)
	// il pozzo, l'ascensore (il centro della cabina), la rampa del parcheggio, la torre, la base
	constexpr int32 WellU = 196, WellV = 14, WellR = 13;
	constexpr int32 LiftU = 187, LiftV = 14;
	constexpr int32 RampU = -46, RampV = 178, RampR = 15;
	constexpr int32 GasU = -20, GasV = 146;                           // il gasometro, davanti alla frana che chiude la rampa
	constexpr int32 PadU = 246, PadV = 14;                            // la piazzola della nave
	constexpr int32 GenU = 211, GenV = 47, AntU = 210, AntV = -20, TankU = 172, TankV = 48;   // il generatore, l'antenna, il serbatoio
	constexpr int32 BaseU0 = 158, BaseU1 = 264, BaseV0 = -32, BaseV1 = 60;

	struct FSite { FIntPoint O = FIntPoint::ZeroValue; bool bOn = false; };

	bool Get(FSite& Out);
	/** Accende il posto (O: multiplo di 320, l'incrocio di due viali). Poi si rifanno le colonne. */
	void Set(const FIntPoint& O);
	void Clear();
	/** La corrente: spenta la citta' e' nera; accesa tornano lampioni, insegne e finestre (Relight rifa' le colonne, dalle piu' vicine). */
	void SetPower(bool bOn);
	bool Power();
	/** Rida' la corrente e fa riaccendere la citta', dalle strade piu' vicine a chi guarda in poi. */
	void Relight(AEyeVoxelWorld* W);
	/** Un posto buono: lontano dalle citta' della guerra e dal bordo del pianeta. */
	bool Find(const EyeTerra::FGenerator& G, const FIntPoint& Home, FIntPoint& Out);

	/** Dentro la zona della citta' (piu' Margin blocchi). Coordinate del mondo, in blocchi. */
	bool Covers(int32 X, int32 Y, float Margin = 0.f);
	/** Il punto e' dentro la caverna, la sala o il pozzo (cioe' sotto la montagna). */
	bool Inside(const FIntVector& V);
	/** Da dove caricare il mondo: dentro la caverna un po' piu' verso il centro, cosi' si vede tutta da una parete all'altra. */
	FVector Pull(const FVector& Focus);
	/** La quota della volta sopra (U, V), senza le cose appese. Floor: li' e' roccia. */
	float Ceil(float U, float V);

	// ------- per il generatore
	/** La montagna sopra: alza il terreno. Quanto (0..1). */
	float Lift(int32 X, int32 Y, float& H, float& Flat, float& Mountain);
	/** I lotti della citta' di sotto: solo mentre il generatore la sta scrivendo. */
	bool Lot(int32 AX, int32 AY, EyeTerra::FSprawlLot& Out);
	bool Building();
	void Stamp(const EyeTerra::FGenerator& G, uint8* Out, int32 X0, int32 Y0);
}
