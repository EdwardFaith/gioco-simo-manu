// EYE IN THE SKY - (Claude di Simo) LA CONQUISTA MULTIGIOCATORE: guerra senza fine a tre fazioni (GAME-LOOP.md).
//
// E' un MODO A PARTE (menu MULTIGIOCATORE, oppure -EyeConquista): la guerra a turni non cambia, e il salvataggio e' un altro.
//  - IL FRONTE: una citta' grande di un pianeta di battaglia, con i suoi punti veri (palazzo, quartieri, forti: caserme e generatori di Manu).
//  - I COLLEGAMENTI: si prende solo un punto collegato al proprio campo base (attraverso punti propri).
//  - I CAMPI BASE: uno per fazione ai bordi della citta'. Non si prendono; dentro il proprio nessuno ti fa male, in quello degli altri si muore.
//  - I PREMI: ogni punto da' qualcosa a chi lo tiene (carri, cannoniera, radar, ospedale, risorse; il palazzo vale doppio).
//  - GLI EVENTI: ogni tanto il mostro del pianeta entra in citta' (premio alla fazione che gli fa piu' male), o pezzi di luna cadono su
//    un punto e lo liberano (premio a chi lo riprende per primo).
//  - L'ALLERTA: ogni tanto, per un po', si gioca per il pianeta: alla fine chi vale di piu' lo vince, e il fronte cambia pianeta.
// Decide chi ospita (AEyeWar::FrontTick); lo stato e' AEyeNetState::Frontline.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
struct FEyeNetFrontline;

namespace EyeFrontline
{
	enum EStage : uint8 { War = 0, Alert, Pause };
	enum EEvent : uint8 { NoEvent = 0, Beast, MoonComing, MoonFell };
	enum class EGift : uint8 { Double, Tanks, Gunship, Radar, Hospital, Goods };

	/** (Claude di Manu) il corridoio: tre trincee per fazione, dal campo alla cupola (Terra/EyeFrontTrench.cpp). Rinascere alla trincea k: LineBase - k. */
	constexpr int32 NumLines = 3, LineBase = -100;

	/** I collegamenti del fronte: gli indici sono locali (0 = il palazzo). */
	struct FGraph
	{
		int32 City = -1, First = 0, Num = 0;
		TArray<TArray<int32>> Links;
		TArray<EGift> Gifts;
		FVector Camp[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
		FVector Line[3][NumLines];
		float CampYaw[3] = { 0.f, 0.f, 0.f };
		int32 Home[3] = { -1, -1, -1 };
	};

	/** La prossima partita aperta da questo computer e' una Conquista? (menu o -EyeConquista) */
	bool Wanted();
	void SetWanted(bool b);
	/** Il mondo aperto adesso e' nato come Conquista? Si decide una volta per mondo (Latch, primo giro della guerra): il menu non lo cambia piu',
	    cosi' la Conquista e la guerra normale non scrivono mai l'una sul salvataggio dell'altra. */
	void Latch(const UObject* Ctx);
	bool Playing();
	/** Si sta giocando la Conquista (vale su tutti i computer)? */
	bool On(const UObject* Ctx);
	const FEyeNetFrontline* State(const UObject* Ctx);
	/** (Claude di Manu) in questa citta' nucleo e scudo contano? Fuori dalla guerra infinita sempre; li' solo nella citta' del fronte. */
	bool Fights(const UObject* Ctx, int32 City);
	/** I collegamenti del fronte di adesso (nullptr se non c'e'). */
	const FGraph* Graph(const UObject* Ctx);
	/** Il punto e' del fronte di adesso? */
	bool IsFrontPoint(const UObject* Ctx, int32 Point);
	/** Il punto e' collegato al campo di Side: passando da punti suoi (un punto suo tagliato fuori non vale). */
	bool Linked(const UObject* Ctx, int32 Point, int32 Side);
	/** Side lo puo' prendere adesso? */
	bool CanTake(const UObject* Ctx, int32 Point, int32 Side);
	int32 Worth(const UObject* Ctx, int32 Side);
	const TCHAR* GiftName(EGift G);
	/** (Claude di Simo) il gran finale: gli ultimi due minuti dell'allerta, tutto sul palazzo (Terra/EyeFrontTurn.cpp). */
	constexpr float FinaleTime = 120.f;
	bool Finale(const UObject* Ctx);
	/** La svolta di chi perde: come si chiama. */
	const TCHAR* TurnName(int32 Side);
	/** Per la musica: 0 calma, 1 si prende un punto qui vicino, 2 si resiste (o e' il finale). */
	int32 Heat(const AEyeSurvivor* P);
	/** I migliori di chi non ha giocatori: soldati dell'IA. */
	void FillBest(FEyeNetFrontline& F);

	/** (Claude di Manu) Il giocatore di questo computer e' ancora nella sua capitale: ci si nasce, e in guerra ci va quando vuole lui (INVIO: guerra veloce). */
	bool AtHome(const AEyeSurvivor* P);
	/** Quante trincee ha preso Side, a che punto e' la prossima (sotto zero: perde l'ultima); assedia una citta' con lo scudo; il posto suo piu' avanti. */
	int32 Lines(const UObject* Ctx, int32 Side);
	int32 LineProgress(const UObject* Ctx, int32 Side);
	bool Besieging(const UObject* Ctx, int32 Side);
	FVector ForwardBase(const UObject* Ctx, int32 Side);
	void TrenchLocal(UObject* Ctx, AEyeSurvivor* Me);
	void TrenchTest(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	/** Guerra veloce: si scende al proprio campo del fronte di adesso. */
	void GoToWar(AEyeSurvivor* P);
	/** Dentro il campo della propria fazione (niente danni dagli altri). */
	bool InOwnCamp(const AEyeSurvivor* P);
	/** Dove si rinasce (falso: non e' Conquista). */
	bool SpawnSpot(AEyeSurvivor* P, FVector& Feet, float& Yaw, FString& Name);
	/** Da morti: i posti dove rinascere, quello scelto, e lo si cambia. */
	void SpawnChoices(const AEyeSurvivor* P, TArray<int32>& Out);
	int32 SpawnPick(const AEyeSurvivor* P);
	void MovePick(const AEyeSurvivor* P, int32 Step);
	FString SpawnName(const UObject* Ctx, int32 Pick);
	float RespawnTime(const AEyeSurvivor* P);
	/** Il punto da prendere piu' vicino (o da difendere, se bDefend); -1 nessuno. */
	int32 Suggest(const AEyeSurvivor* P, bool& bDefend);

	/** Il grado (solo un titolo: nessun vantaggio). */
	int32 Honor();
	void GiveHonor(int32 N);
	/** Il grado, 0 (recluta) .. 8 (generale): ogni grado sblocca una decorazione dell'aspetto (FEyeStyle::Deco). */
	int32 Rank();
	const TCHAR* RankName(int32 R = -1);
	/** Onore che serve per un grado. */
	int32 RankAt(int32 R);

	/** Tutti i computer, dal giro della guerra. */
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
