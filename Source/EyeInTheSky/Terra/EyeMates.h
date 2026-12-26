// EYE IN THE SKY - (Claude di Simo) I COMPAGNI DI SQUADRA CON UN NOME (GAME-LOOP.md, punto 6): solo nel gioco da soli.
//
//  - Tre per fazione: un fuciliere, un tiratore, un pesante. Scendono con te a piedi su ogni pianeta, risalgono quando parti.
//  - Non muoiono: finita la vita cadono A TERRA. Con F li rialzi subito; da soli si rialzano dopo 40 secondi.
//  - ORDINI col tasto X: un tocco su un nemico = ATTACCATE, un tocco sul terreno = DIFENDETE li', tenuto = CON ME.
//    F su uno di loro: aspetta qui / seguimi, solo lui.
//  - Imparano: le uccisioni restano salvate (GameUserSettings.ini, Mates0..2) e li fanno salire: recluta, soldato, veterano, eroe.
//  - Parlano (sottotitoli): ognuno ha il suo carattere.
// Prova: -nomenu -EyeCompagniTest. Nelle altre prove (-nomenu) non ci sono, se non con -EyeCompagni.
#pragma once

#include "CoreMinimal.h"

class AActor;
class AEyeSurvivor;
class AEyeTerraEnemy;

namespace EyeMates
{
	constexpr int32 MateNum = 3;
	enum EOrder : uint8 { Follow = 0, Defend, Attack };
	enum EEvent : uint8 { Hello = 0, Back, OnMyWay, Holding, Charging, Spotted, KillOne, Hurt, Down, Risen, YouHurt, Cheer, Friendly, Idle, Promoted, EventNum };

	const TCHAR* Name(int32 Faction, int32 Slot);
	const TCHAR* Role(int32 Slot);
	const TCHAR* Grade(int32 Kills);

	void Tick(AEyeSurvivor* Me, float Dt);
	/** Il tasto X: guarda cosa hai davanti e da' l'ordine. */
	EOrder Command(AEyeSurvivor* Me);
	void CallBack(AEyeSurvivor* Me);
	/** F su uno di loro. */
	void Use(AEyeSurvivor* Me, AEyeTerraEnemy* E);
	FString UsePrompt(const AEyeTerraEnemy* E);
	/** Da AEyeTerraEnemy. */
	void Tell(const AEyeTerraEnemy* E, EEvent What);
	void OnKill(const AEyeTerraEnemy* By);
	/** Una vittoria (dal cartello delle ricompense). */
	void Celebrate(const UObject* Ctx);
	/** NUOVA PARTITA. */
	void Forget();

	struct FView { const AEyeTerraEnemy* E = nullptr; int32 Kills = 0; FString Name; };
	/** Per lo schermo. */
	bool Views(const UObject* Ctx, TArray<FView>& Out, EOrder& Order, FVector& At, float& SinceOrder);
	bool Line(const UObject* Ctx, FString& Who, FString& Text, float& Alpha);
}
