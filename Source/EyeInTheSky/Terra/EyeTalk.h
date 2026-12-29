// EYE IN THE SKY - (Claude di Manu) I DIALOGHI DELLA CAMPAGNA, come in Fallout: la camera va su chi parla, le frasi si scrivono,
// poi scegli cosa dire (1-5, W/S e F, il mouse). Le domande gia' fatte si spengono, quello che scegli si ricorda (Did).
// I testi stanno tutti in Terra/EyeTalk.cpp, a nodi: chi parla, cosa dice e con che faccia, le risposte e dove portano.
#pragma once

#include "CoreMinimal.h"

class AActor;
class AEyeSurvivor;
class AEyeTerraEnemy;

namespace EyeTalk
{
	/** I dialoghi: da dove cominciano. */
	enum EStart : int32 { Wake = 100, Chat = 200, Sergeant = 300, Sentry = 400, Enlist = 600 };
	/** Cosa e' stato scelto. */
	enum EFlag : int32 { None = 0, Standing, NameNone, NameOne, NameBoss, LiedSergeant, ToldSergeant, Refused, Enlisted, Pass, Alarm, Later };

	/** Comincia. Other: con chi si parla se non e' B-E-P-E. bZoom: la camera si avvicina (falso: resta dov'e' e guarda solo). */
	void Start(int32 Node, AActor* Other = nullptr, bool bZoom = true);
	bool On();
	void Stop();
	/** Ogni fotogramma, mentre si parla: tasti, frasi, camera. CamFrom: da dove si guarda se non ci si avvicina. */
	void Tick(AEyeSurvivor* P, float Dt, const FVector* CamFrom = nullptr);
	bool Did(EFlag F);
	void Forget();
	/** Il nome che hai scelto (SENZA NOME finche' non lo scegli). */
	const FString& Name();
	void SetName(int32 K);
	int32 NameIndex();

	/** Per lo schermo. */
	struct FRow { FString Tag, Text; bool bAsked = false; };
	struct FView { FString Who, Text; FLinearColor C = FLinearColor::White; int32 Shown = 0; TArray<FRow> Rows; int32 Pick = 0; float Bars = 0.f, RowsT = 0.f; bool bWait = false, bNear = true; };
	const FView& View();
	/** Per la prova: sceglie da solo (prima tutte le domande, poi l'uscita). */
	extern bool GAuto;
}
