// EYE IN THE SKY - (Claude di Simo) IL CONTROLLER. I pulsanti del controller diventano i tasti che il gioco conosce gia',
// secondo quello che stai facendo: a piedi, alla guida, in aria, al timone, nei menu, nell'editor della nave.
// Tre configurazioni a piedi (OPZIONI): A CLASSICA, B POLLICI SULLE LEVETTE, C POTERI IN MANO. Ogni pulsante si puo' scambiare.
//   Le levette restano analogiche: Axis() al posto di W/S e A/D, Look() al posto del mouse.
//   -EyePadTest: preme da solo i pulsanti e scrive nel log che tasti escono, per tutte le configurazioni.
#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;
class AEyeSurvivor;
struct FInputKeyEventArgs;

namespace EyePad
{
	enum EBtn : uint8 { A, B, X, Y, LB, RB, LT, RT, L3, R3, Up, Down, Left, Right, View, Num };
	enum ECtx : uint8 { Foot, Drive, Air, Fly, Edit, Dead, Menus, CtxNum };
	enum EOpt : uint8 { Layout, SensLook, SensFly, InvertY, Dead0, Swap, Rumble, Aim, OptNum };

	/** Dal controller del giocatore: un evento di tastiera, mouse o controller. */
	void OnKey(const FInputKeyEventArgs& Args);
	/** Una volta per fotogramma, prima che il gioco legga i tasti. */
	void Tick(APlayerController* PC, float Dt);

	/** Sta usando il controller (l'ultimo tocco viene da li')? I suggerimenti a schermo cambiano. */
	bool IsActive();
	/** +1 / -1 fra due tasti; con la levetta torna il valore vero (mezzo gas, sterzo leggero). */
	float Axis(const APlayerController* PC, const FKey& Pos, const FKey& Neg);
	/** Quanto gira la vista in questo fotogramma, in gradi (aiuto alla mira compreso). */
	FVector2D LookDegrees(AEyeSurvivor* Me, float Dt, float Zoom);
	/** La levetta piu' spinta: per le ruote (armi, poteri, veicoli). Zero se ferma. */
	FVector2D WheelStick();
	/** Il pulsante LANCIA IL POTERE e' stato premuto? (si consuma leggendolo) */
	bool TakeCast();

	/** Il pulsante che fa quel tasto adesso ("LB", "TIENI X"), vuoto se non c'e'. */
	FString Label(const FString& Key);
	/** Il pulsante che lancia l'abilita' della classe. */
	FString CastLabel();
	void Buzz(float Strong, float Seconds);

	// --- OPZIONI e scheda dei comandi ---
	int32 Get(EOpt O);
	void Step(EOpt O, int32 D);
	const TCHAR* OptName(EOpt O);
	FString OptValue(EOpt O);
	const TCHAR* LayoutName(int32 L);
	const TCHAR* LayoutDesc(int32 L);
	const TCHAR* BtnName(int32 B);
	/** Cosa fa un pulsante, a parole ("salta  /  tieni: ..."). */
	FString What(ECtx C, int32 B);
	/** Scambia due pulsanti a piedi, alla guida o in volo; Reset rimette tutto a posto. */
	void SwapButtons(ECtx C, int32 B1, int32 B2);
	void ResetButtons();
	/** Un pulsante del controller da un FKey, -1 se non lo e'. */
	int32 BtnOf(const FKey& K);
}
