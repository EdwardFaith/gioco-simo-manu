// EYE IN THE SKY - (Claude di Manu) IL NUCLEO E LO SCUDO DELLA CITTA' (GUERRA.md, passo 2).
//
// Sul bordo di ogni citta', fra i due forti, c'e' il NUCLEO di chi la governa. Finche' vive, una cupola copre tutte le case:
//  - si fermano sulla pelle, da fuori verso dentro, i mezzi, le navette e le navi nemiche, e i loro colpi (anche quelli degli incrociatori);
//  - a piedi si passa sempre, e passano le capsule coi soldati; chi governa la citta' passa con tutto; da dentro si esce e si spara fuori.
// Rotto il nucleo la cupola cade. Se la citta' resta a chi difende, i suoi operai lo rifanno (90 secondi in otto) e lo scudo torna.
// La vita del nucleo sta in FEyeNetConquest::Cores, uguale su tutti i computer. Nella "guerra infinita" di Simo per ora e' spento.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;

class UEyeBlockMesh;

namespace EyeCityShield
{
	/** Una cupola accesa. */
	struct FDome
	{
		int32 City = -1, Owner = -1;
		FVector C = FVector::ZeroVector;   // il centro, al livello delle strade
		double R = 0.0, H = 0.0;
	};
	/** Quanto e' larga e alta la cupola di questa citta' (accesa o no). */
	EYEINTHESKY_API FDome Shape(const UObject* Ctx, int32 City);
	/** Le cupole accese adesso (si rifanno una volta per fotogramma). */
	const TArray<FDome>& Domes(const UObject* Ctx);
	/** Quanto si sta dentro: < 1 dentro, > 1 fuori (Pad: allarga la cupola). */
	double Depth(const FDome& D, const FVector& P, double Pad = 0.0);
	/** La cupola nemica di Side in cui sta P (nullptr nessuna). */
	EYEINTHESKY_API const FDome* Over(const UObject* Ctx, const FVector& P, int32 Side);

	/** Il nucleo a cubetti col suo guscio (il generatore delle caserme e' lo stesso, piccolo). */
	void Paint(UEyeBlockMesh* M, int32 Owner, bool bBroken);
	/** Il passo From -> To di un mezzo largo Radius della parte Side: se entra da fuori in una cupola nemica To si sposta sulla pelle
	 *  (ci scivola sopra). bFlat: si sposta solo di lato (chi va per terra). N: la spinta, verso fuori. */
	EYEINTHESKY_API bool Wall(const UObject* Ctx, const FVector& From, FVector& To, float Radius, int32 Side, bool bFlat, FVector* N = nullptr);
	/** Un colpo pesante A -> B della parte Side (-1 non si sa) entra da fuori? Out: dove si ferma. */
	EYEINTHESKY_API bool Shot(const UObject* Ctx, const FVector& A, const FVector& B, int32 Side, FVector& Out);
	/** Un colpo che cade dal cielo su At: se c'e' la cupola nemica At diventa il punto sulla pelle. */
	EYEINTHESKY_API bool FromSky(const UObject* Ctx, FVector& At, int32 Side);
	/** Chi ha sparato e' un mezzo o una nave (o ci sta dentro)? Da dove e di che parte. */
	bool Heavy(const UObject* Ctx, const AActor* Who, FVector& From, int32& Side);
	/** Uno scoppio dentro la cupola fatto da un mezzo o da una nave che sta fuori finisce sulla pelle. */
	bool Boom(const UObject* Ctx, FVector& Center, const AActor* Cause);
	/** Il lampo dove si tocca la pelle, e a chi guida (se gioca qui) si dice cosa fare. */
	void Touch(const UObject* Ctx, const FVector& At, const AEyeSurvivor* Who, const TCHAR* What);
}
