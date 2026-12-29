// EYE IN THE SKY - (Claude di Manu) I DIALOGHI DELLA CAMPAGNA, come in Fallout: la camera va su chi parla, le frasi si scrivono,
// poi scegli cosa dire (1-6, W/S e F, il mouse). Le domande gia' fatte si spengono, quello che scegli si ricorda (Did).
// I testi stanno tutti in Terra/EyeTalk.cpp, a nodi: chi parla, cosa dice e con che faccia, le risposte, quando ci sono e dove portano.
// Via radio (Call) la camera resta dov'e' e si continua a giocare: si risponde solo coi numeri.
#pragma once

#include "CoreMinimal.h"

class AActor;
class AEyeSurvivor;
class AEyeTerraEnemy;

namespace EyeTalk
{
	/** I dialoghi: da dove cominciano. */
	enum EStart : int32 { Wake = 100, Chat = 200, Offer = 250, Patrol = 300, Camp = 400, Lesson = 500, Radio = 600 };
	/** Cosa e' stato scelto. Da Fight in poi: come finisce coi Seguaci (si azzerano a ogni dialogo nuovo). */
	enum EFlag : int32 { None = 0, Standing, NameNone, NameOne, NameBoss, ArmYes, Sent, Back, WayWell, WayTower, WayRamp, WayMine, Told, Liar, Honest, Fight, Early, OneLess, Broken, Pass };

	/** Comincia. Other: con chi si parla se non e' B-E-P-E. bZoom: la camera si avvicina (falso: resta dov'e' e guarda solo). */
	void Start(int32 Node, AActor* Other = nullptr, bool bZoom = true);
	/** Via radio: niente camera, niente comandi fermi. */
	void Call(int32 Node);
	bool On();
	bool OnRadio();
	void Stop();
	/** Ogni fotogramma, mentre si parla: tasti, frasi, camera. CamFrom: da dove si guarda se non ci si avvicina. */
	void Tick(AEyeSurvivor* P, float Dt, const FVector* CamFrom = nullptr);
	bool Did(EFlag F);
	/** Come Did, ma poi lo dimentica: per le cose che succedono una volta. */
	bool Take(EFlag F);
	void Forget();
	/** Il nome che hai scelto (SENZA NOME finche' non lo scegli). */
	const FString& Name();
	void SetName(int32 K);
	int32 NameIndex();

	/** Per lo schermo. */
	struct FRow { FString Tag, Text; bool bAsked = false; int32 Of = 0; };
	struct FView { FString Who, Text; FLinearColor C = FLinearColor::White; int32 Shown = 0; TArray<FRow> Rows; int32 Pick = 0; float Bars = 0.f, RowsT = 0.f; bool bWait = false, bNear = true, bRadio = false; };
	const FView& View();
	/** Per la prova: sceglie da solo (prima le domande, poi la risposta col segno GPrefer, o quella che porta a GWant). */
	extern bool GAuto;
	extern FString GPrefer;
	extern int32 GWant;
}
