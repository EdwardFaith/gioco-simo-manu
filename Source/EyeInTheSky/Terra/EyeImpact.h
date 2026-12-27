// EYE IN THE SKY - (Claude di Simo) L'IMPATTO DEI COLPI: cosa fa un colpo a chi lo prende.
//
// Ogni arma, dei soldati, dei mezzi o in mano, ha un TIPO DI COLPO (EHit). La tabella (EyeImpact.cpp) dice per ognuno: quanto spinge,
// quanto alza da terra, se fa girare in aria, se butta giu' chi resta vivo, quanto fa male alla carne, alle corazze e agli insetti, e cosa
// lascia addosso (fuoco, scossa, acido, vuoto). Il volo segue la gravita' vera del posto: sulle lune si vola lontano.
//
// Come viaggia: chi spara apre un FScope prima di TakeDamage / HitUnit / Detonate; chi prende il colpo legge Now(). In rete viaggia
// dentro FEyeNetHit e Server_HordeHit. Senza FScope (nemici, vecchio codice): un proiettile leggero o un'esplosione, secondo il danno.
#pragma once

#include "CoreMinimal.h"

class AEyeVoxelWorld;

namespace EyeImpact
{
	enum EHit : uint8
	{
		None = 0, Light, Rifle, Heavy, Buckshot, Sniper, Dart, Beam, Rail, Plasma, Holy, Shock, Fire, Acid, Thorn, Swarm, Spore, Ion, Bolt, Void,
		Blast, Shell, Blade, Claw, Blunt, Ram, Mend, Num   // Mend non ferisce: ripara veicoli e compagni
	};
	/** Cosa resta addosso. */
	enum EMark : uint8 { MNone = 0, MBurn, MShock, MAcid, MSwarm, MVoid };

	struct FStyle
	{
		const TCHAR* Name;
		float Push;      // cm/s all'indietro, su chi muore (negativo: risucchia)
		float Lift;      // cm/s in su
		float Spin;      // gradi al secondo, in aria
		float Stagger;   // quanta di quella spinta prende chi resta vivo
		float Down;      // secondi a terra per chi resta vivo (colpi pieni)
		float Flesh, Armor, Bug;   // moltiplicano il danno: persone, corazze (carri, gundam, cannoniere), Fnord e ragni
		uint8 Mark;
		bool bGib;       // puo' fare a pezzi
		const TCHAR* Sound;
	};
	EYEINTHESKY_API const FStyle& Style(uint8 Hit);

	struct FNow { uint8 Hit = None; float Force = 1.f; FVector Dir = FVector::ZeroVector; };
	EYEINTHESKY_API FNow& Now();
	struct FScope
	{
		FNow Old;
		FScope(uint8 Hit, float Force, const FVector& Dir = FVector::ZeroVector) : Old(Now()) { FNow& N = Now(); N.Hit = Hit; N.Force = Force; N.Dir = Dir; }
		~FScope() { Now() = Old; }
	};
	/** Il colpo di adesso; se nessuno l'ha detto, uno normale per quel danno. */
	EYEINTHESKY_API FNow Read(float Damage, bool bExplosive);

	/** Il tipo di colpo di un'arma dell'arsenale (Arsenal < 0: l'arma base del posto Slot) e quanto picchia (circa 0.6 - 1.4). */
	EYEINTHESKY_API uint8 HitFor(int32 Arsenal, int32 Slot);
	EYEINTHESKY_API float ForceFor(float Damage, int32 Pellets);

	/** Il colpo dei soldati della guerra (parte 0 Seguaci, 1 Fedeli, 2 Fnord; Kind = EyeHordeKind) e dei mezzi (Shell / Heavy / Blast). */
	EYEINTHESKY_API uint8 SoldierHit(int32 Side, int32 Kind);
	EYEINTHESKY_API uint8 VehicleHit(int32 Side, uint8 Plain);
	EYEINTHESKY_API float VehicleForce(uint8 Hit, float Damage);
	/** Le voci: Base (vei_carro, vei_gundam, vei_mitragliera) nella versione della fazione; il cannone di una nave; un soldato. */
	EYEINTHESKY_API FName VehicleShot(const TCHAR* Base, int32 Side);
	EYEINTHESKY_API FName ShipShot(int32 Side, bool bBig = false);
	EYEINTHESKY_API FName SoldierShot(int32 Side, int32 Kind);

	/** La velocita' che prende un corpo colpito a morte: Dir da dove arriva il colpo, Mass 1 = un uomo. */
	EYEINTHESKY_API FVector Launch(const FNow& N, const FVector& Dir, double WorldX, float Mass = 1.f);
	/** Porta Vel almeno a quella velocita' in quella direzione (dieci pallini insieme non sommano dieci spinte). */
	EYEINTHESKY_API void Shove(FVector& Vel, const FVector& Want);

	/** Il volo di un corpo della folla (soldati lontani, abitanti): i nemici veri lo fanno da soli. */
	struct FFlight
	{
		FVector Vel = FVector::ZeroVector;
		float Spin = 0.f, Turn = 0.f, Air = 0.f, Time = 0.f;
		uint8 Hit = None, Bounces = 0;
		bool bOn = false;
	};
	EYEINTHESKY_API void Throw(FFlight& F, const FNow& N, const FVector& Dir, double WorldX, float Mass = 1.f);
	EYEINTHESKY_API void Fly(const UObject* Ctx, FVector& Feet, FFlight& F, float Dt);
	/** Girato in aria attorno al centro: da mettere prima della rotazione del corpo, e quanto spostare i piedi. */
	EYEINTHESKY_API FQuat Tumble(const FFlight& F, const FVector& FallDir);

	/** Tocca terra o un muro: tonfo, polvere, sangue. Speed = quanto forte. */
	EYEINTHESKY_API void Thud(const UObject* Ctx, const FVector& At, const FVector& N, float Speed, bool bBlood);
	/** Cosa si vede addosso a un corpo colpito cosi' da Age secondi (fiamme, scintille, acido, vuoto). */
	EYEINTHESKY_API void Smoulder(const UObject* Ctx, uint8 Hit, const FVector& At, float Age, float Dt);
	/** Quanto e' rimasto del corpo: 1 = intero; l'acido lo scioglie, il vuoto se lo mangia. */
	EYEINTHESKY_API float Left(uint8 Hit, float Age);
}
