// EYE IN THE SKY - (Claude di Manu) LA CAMPAGNA: la trama di TRAMA.md. Solo giocando da soli, mai nella Conquista.
// Chi sei: una coscienza del 2026, spenta nel 2031, che si risveglia nei server di una citta' sepolta e prende il corpo di un rottame. NON hai una classe e
// NON stai con nessuna fazione: tutte ti sparano. Con te c'e' solo B-E-P-E (Terra/EyeBepe), che ti sveglia, ti ripara, ti segue e parla.
// Per adesso c'e' il risveglio fino alla navetta rubata (Terra/EyeAwakening.cpp): dialoghi con le risposte (Terra/EyeTalk), il braccio con la
// palla di fuoco, il fucile che fa da stampella, la citta' sepolta coi Seguaci, la basetta (Terra/EyeDescent.cpp). L'esercito tuo viene dopo.
// Si ricorda passo, registrazioni e nome scelto (impostazioni EyeInTheSky: StoriaCapitolo...); NUOVA CAMPAGNA ricomincia.
// Aggancio: EyeTraining (Tick, Active, GetGoal, GetPanel passano di qui), AEyeSurvivor (Input, StoryKit), AEyeTerraHUD::DrawStory,
// AEyeTerraEnemy::IsHostileTo e i controlli "stessa fazione" (SideOf). Prova: -EyeFaction=0 -EyeRisveglioTest (foto EyeRisveglio_*), -EyeStoriaDa=<100+passo>.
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
	/** C'e' una campagna cominciata (con questa versione: quelle vecchie ricominciano dal risveglio)? Per il menu. */
	bool HasSave();
	/** La musica della scena (Terra/EyeMusic). Off: non c'e' la campagna, sceglie lui come sempre. */
	enum class EMusic : uint8 { Off, Hush, Under, Rise, Huge, Fly };
	EMusic Music();
	/** Questo corpo e' quello del protagonista (campagna da soli). */
	bool Hero(const AActor* Owner);
	/** Dove andare adesso, e il riquadro. */
	bool GetGoal(FVector& Out);
	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar);
	/** I comandi passano di qui prima di arrivare al corpo: nelle scene sta fermo, e ha solo quello che ha trovato. */
	void Input(AEyeSurvivor* P, FEyeSurvivorInput& In);
	/** Cosa c'e' nelle mani: ancora niente; solo il pugno di fuoco. Quanti poteri mostrare. */
	bool Bare();
	bool HandOnly();
	int32 Slots(int32 Normal);
	/** La navetta: -1 non e' la storia, 0 non ce l'hai ancora, 1 quella rubata (e nessun'altra nave). */
	int32 Ship();
	/** Le bombe della guerra di sopra non scavano il percorso finche' non hai rubato la navetta (i colpi vicini, tuoi e loro, si'). */
	bool Guarded(const FVector& Center, float Radius);
	/** Stai scappando con la navetta: la colpiscono, ma non te la buttano giu'. */
	bool Escaping();
	/** L'obiettivo della camera: nei dialoghi si stringe sul viso. */
	float Lens(float Fov);
	/** In campagna non sei di nessuno: la fazione per chi deve decidere se spararti (-1 di nessuno). */
	bool Loner(const AEyeSurvivor* P);
	int32 SideOf(const AEyeSurvivor* P);
	/** Dove ci si risveglia dopo morti. */
	bool SpawnSpot(FVector& OutAt, float& OutYaw);
	/** Il tasto F adesso e' della storia (una registrazione, una mente da aprire): niente altre scritte. */
	bool OwnsUse();
	/** Nuova campagna: da capo. */
	void Forget();
}
