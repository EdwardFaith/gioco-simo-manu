// EYE IN THE SKY - (Claude di Simo) GLI INTERNI DEGLI INCROCIATORI nello stile della fazione (rif. 24, 25, 26).
//
// Lo scafo a cubetti e' vuoto dentro (AEyeSkyWar::HollowCapital: un pavimento ogni tre cubetti). Qui:
//  - le pareti, i soffitti e i pavimenti di dentro prendono i colori della fazione: rossi = ferro scuro con le vene rosse
//    accese; oro = marmo bianco con le fasce d'oro e le lampade; verdi = osso e chitina con le sacche verdi che brillano;
//  - gli ARREDI fatti in Blender (Tools/interni_blender.py, /Game/Modelli/SM_INT_<F>_*): appesi al soffitto (occhi,
//    lampadari ad anelli, ragni coi fili, ragnatele, stendardi), alle pareti (vasche coi cloni, pilastri gotici, colonne,
//    archi d'osso) e in mezzo alle sale grandi (carri rossi, caccia d'avorio, nidi di uova);
//  - TUTTO DISTRUTTIBILE: ogni arredo sta attaccato a un cubetto (il pavimento sotto o il soffitto sopra). Se quel cubetto
//    salta (colpi, granate, cannonate: i buchi vanno gia' in rete) l'arredo scoppia e sparisce, per tutti uguale.
//    Quando l'incrociatore torna intero (Restore) tornano anche gli arredi.
#pragma once

#include "CoreMinimal.h"

class AActor;
class UEyeBlockMesh;
class UInstancedStaticMeshComponent;
class AEyeSurvivor;

namespace EyeCruiserInside
{
	struct FProp
	{
		int32 Type = 0;
		int32 Inst = 0;
		FIntVector Anchor = FIntVector(0);
		FTransform Xf;
		bool bGone = false;
		bool bHang = false;      // appeso al soffitto
		bool bTurret = false;    // una torretta che difende (spara a chi entra di un'altra fazione)
		FVector Tip = FVector::ZeroVector;
	};

	struct FSet
	{
		TArray<UInstancedStaticMeshComponent*> Ism;
		TArray<FProp> Props;
		int32 Next = 0;
		int32 Side = 0;
		float FireT = 0.f;
		int32 Shots = 0;   // quanti colpi (per le prove)
	};

	/** Colora l'interno e mette gli arredi. Air: i cubetti tolti da HollowCapital; Seat: la poltrona (li' niente arredi). */
	void Build(AActor* Owner, UEyeBlockMesh* M, int32 Side, const TSet<FIntVector>& Air, const FIntVector& Seat, FSet& Out);
	/** Controlla (un po' per giro) se i cubetti degli arredi ci sono ancora: se no l'arredo scoppia; se tornano, torna. */
	void Tick(FSet& S, const UEyeBlockMesh* M, UObject* Ctx);
	/** LE DIFESE: le torrette appese sparano al giocatore di QUESTO computer se e' dentro e non e' della fazione (ognuno vede
	 *  le sue; i buchi e quindi le torrette rotte sono uguali per tutti). Owner: chi fa il danno. */
	void Defend(FSet& S, const UEyeBlockMesh* M, float Dt, AActor* Owner, AEyeSurvivor* Me, const FVector* TestTarget = nullptr);
	int32 Turrets(const FSet& S);
	int32 Alive(const FSet& S);
}
