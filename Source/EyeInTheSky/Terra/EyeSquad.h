// EYE IN THE SKY - (Claude di Simo) LE SQUADRE DELLA CONQUISTA (GAME-LOOP.md): fino a 5 giocatori, 4 squadre per fazione.
//
//  - Si entra da soli nella squadra piu' piena che ha posto (gli amici finiscono insieme); da caduti W e S la cambiano.
//  - Il CAPO e' chi e' in partita da piu' tempo (il numero piu' basso).
//  - X (un tocco) = RICHIAMO: un punto del fronte, un nemico, o "andiamo qui". Lo vede solo la squadra.
//    Se il capo segna un punto e' un ORDINE: diventa l'obiettivo di tutti, e vale onore. I soldati del gioco che ti seguono ci vanno.
//  - X tenuto = CON ME: i soldati del gioco vicini ti seguono (il "seguitemi" del generale).
//  - Da caduti si puo' rinascere accanto a un compagno, se non ha nemici addosso.
// Tutto viaggia nella posa di ogni giocatore (FEyeNetPose): niente messaggi che si perdono.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
struct FEyeNetPose;

namespace EyeSquad
{
	constexpr int32 Size = 5, Count = 4;
	enum EPing : uint8 { None = 0, Go, Foe, Take, Defend };
	/** Dove rinascere: da qui in giu' il posto e' un compagno (MateBase - numero del giocatore). */
	constexpr int32 MateBase = -1000;

	struct FPing
	{
		FVector At = FVector::ZeroVector;
		uint8 Kind = 0;
		bool bLeader = false, bMine = false;
		int32 Point = -1;
		float Age = 0.f;
		FString Who;
	};

	const TCHAR* Name(int32 Squad);
	/** La squadra di un giocatore (-1 nessuna). */
	int32 Of(const AEyeSurvivor* P);
	bool IsMate(const AEyeSurvivor* A, const AEyeSurvivor* B);
	/** Tutti quelli della squadra di P, il capo per primo. */
	void Members(const AEyeSurvivor* P, TArray<AEyeSurvivor*>& Out);
	int32 IdOf(const AEyeSurvivor* P);
	AEyeSurvivor* ById(const UObject* Ctx, int32 Id);
	void Change(AEyeSurvivor* Me, int32 Step);
	/** I richiami accesi della mia squadra. */
	void Pings(const AEyeSurvivor* Me, TArray<FPing>& Out);
	/** L'ordine del capo (-1 nessuno). */
	int32 OrderPoint(const AEyeSurvivor* Me, bool& bDefend);
	/** Si puo' rinascere accanto a lui? */
	bool CanJoin(const AEyeSurvivor* Me, const AEyeSurvivor* Mate);
	/** Quello che mando agli altri. */
	void Fill(const AEyeSurvivor* Me, FEyeNetPose& P);
	/** Il richiamo dove guardo (come il tasto X). */
	uint8 Ping(AEyeSurvivor* Me);
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
