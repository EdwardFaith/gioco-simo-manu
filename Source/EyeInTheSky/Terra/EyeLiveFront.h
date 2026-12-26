// EYE IN THE SKY - (Claude di Simo) IL FRONTE VIVO (GAME-LOOP.md, punto 7).
//
//  - LA RADIO: il comando della tua fazione racconta quello che fai TU (nemici, generatori, caserme, feriti salvati). Tutta locale.
//  - I FERITI: un soldato della tua fazione colpito vicino a te a volte non muore: resta a terra e chiede aiuto. F lo rimette in
//    piedi e torna a combattere; dopo mezzo minuto muore. Decide chi ospita, chi entra lo vede e lo aiuta (Server_Rescue).
//  - LE BANDIERE: sul tetto di ogni caserma vicina una bandiera vera, che si muove al vento. Se la caserma cambia padrone la vecchia
//    scende e sale la nuova. L'asta e' di cubetti: si abbatte, e cade se le togli il tetto da sotto. Solo disegno, ogni computer la sua.
//  - I CIVILI scappano se chi gioca spara vicino a loro (AEyeCitizens::Blast senza raggio).
// Prova: -nomenu -EyeFronteTest
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AEyeTerraEnemy;

namespace EyeLiveFront
{
	enum EEvent : uint8 { Arrive = 0, Streak, Breaks, Taken, TakenFar, Lost, City, Monster, Saved, Left, Report, Fallen, SeeShield, SeeMedic, SeeOfficer, SeeSniper, EventNum };

	void Tick(AEyeSurvivor* Me, float Dt);
	/** Una notizia per la radio. Name = il posto o il mostro. */
	void Tell(const UObject* Ctx, EEvent What, const FString& Name = FString());
	/** Un punto ha cambiato padrone (tutti i computer). */
	void Point(const UObject* Ctx, int32 Point, int32 Now, int32 Was);
	/** F su un ferito. */
	void Rescue(AEyeSurvivor* Me, AEyeTerraEnemy* E);
	/** Uno sparo di chi gioca: i civili attorno scappano. */
	void Shot(const AEyeSurvivor* Me);
	bool Line(const UObject* Ctx, FString& Who, FString& Text, float& Alpha);
}
