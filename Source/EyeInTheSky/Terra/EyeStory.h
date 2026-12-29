// EYE IN THE SKY - (Claude di Manu) LA CAMPAGNA: la trama di TRAMA.md, a capitoli. Solo giocando da soli, mai nella Conquista.
// Chi sei: una coscienza del 2026 che si risveglia nei server di una citta' sepolta, trecentomila anni dopo, e prende il corpo di un
// rottame. Il corpo (Tools/protagonista_blender.py) si vede solo qui: nel multigiocatore non c'e'.
//   1 ACCENSIONE  il risveglio (Terra/EyeAwakening.cpp): lo schermo nero, le telecamere, il corpo, la sala, NOVE, la piazza sepolta, l'ascensore
//   2 SOLDATO     la guerra eterna: l'Occhio ti crede uno dei suoi e ti manda a prendere un avamposto
//   3 DISERTORE   ti ordina di lasciarlo. Tu resti: due robot hackerati, il primo NODO, il primo posto che la guerra non riprende
//   4..7          Il nido, La flotta, Gli archivi, La porta: nella tabella ci sono gia', si costruiscono dopo
// Si ricorda capitolo, passo e registrazioni (impostazioni EyeInTheSky: StoriaCapitolo...); NUOVA CAMPAGNA ricomincia.
// Aggancio: EyeTraining (Tick, Active, GetGoal, GetPanel passano di qui), AEyeSurvivor (Input), AEyeTerraHUD::DrawStory.
// Prova: -EyeRisveglioTest (gioca da sola i tre capitoli, foto EyeRisveglio_*), -EyeStoriaDa=<capitolo*100+passo>.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AActor;
struct FEyeSurvivorInput;

namespace EyeStory
{
	/** Ogni fotogramma, dal giocatore di questo computer. */
	void Tick(AEyeSurvivor* P, float Dt);
	/** La storia tiene il gioco: niente altre missioni, niente ragno che parla. */
	bool Active();
	/** Questo corpo e' quello del protagonista (campagna da soli, Seguaci, modelli presenti). */
	bool Hero(const AActor* Owner);
	/** Dove andare adesso, e il riquadro. */
	bool GetGoal(FVector& Out);
	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar);
	/** I comandi passano di qui prima di arrivare al corpo: nelle scene il corpo sta fermo, senza arma c'e' solo il piccone. */
	void Input(const AEyeSurvivor* P, FEyeSurvivorInput& In);
	/** Il tasto F adesso e' della storia (una registrazione, una mente da aprire): niente altre scritte. */
	bool OwnsUse();
	/** Nuova campagna: da capo. */
	void Forget();
}
