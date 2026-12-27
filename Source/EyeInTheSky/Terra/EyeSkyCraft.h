// EYE IN THE SKY - (Claude di Simo) CACCIA, NAVI DA SBARCO E CAPSULE DELLE FAZIONI (modelli: Tools/velivoli_blender.py).
//
// Lo scafo a cubetti di prima resta, NASCOSTO: prende i colpi, spinge fuori chi ci sbatte e conta quanto e' rotta la nave
// (Terra/EyeSkyWar.cpp). Al suo posto si vedono i pezzi di Blender (Terra/EyeRobotParts: ali che battono, anelli che girano),
// che hanno la loro vita: colpiti si staccano, cadono fumando e scoppiano a terra.
// In rete non serve altro: i colpi (Multicast_SkyHit) arrivano uguali a tutti e rompono gli stessi pezzi.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeRobotParts.h"

class UEyeBlockMesh;

namespace EyeSkyCraft
{
	/** Il caccia della fazione (0 Tritacarne, 1 Trono alato, 2 Libellula) su Root. Scale: 4 in cielo (36 m), 1 nelle pattuglie.
	 *  Root nullo: i pezzi aspettano Attach (prima se ne ricava la forma per i colpi con Hull). */
	bool Fighter(AActor* Owner, USceneComponent* Root, int32 Side, float Scale, EyeRobot::FSet& Out);
	bool Lander(AActor* Owner, USceneComponent* Root, int32 Side, EyeRobot::FSet& Out);
	void Attach(EyeRobot::FSet& S, USceneComponent* Root);
	/** La forma per i colpi, ricavata dai modelli: palla o scatola, nello spazio di chi terra' i pezzi. */
	void Hull(const EyeRobot::FSet& S, TFunctionRef<void(const FVector& At, const FVector& Size, const FRotator& R, bool bRound)> Put);
	/** Capsula del soldato (0) e cassa del mezzo (1) sotto Pod. Falso se mancano i modelli. */
	bool Pod(AActor* Owner, USceneComponent* Pod, int32 Side, UStaticMeshComponent* (&Out)[2]);
	/** I cubetti non si disegnano piu' (restano per i colpi). */
	void HideBlocks(UEyeBlockMesh* M);
	/** Un colpo di raggio Radius: toglie vita ai pezzi vicini; quelli saltati partono con la velocita' Carrier e i cubetti che
	 *  avevano sotto spariscono (li' non si colpisce piu' niente). Ritorna quanti. */
	int32 Hit(EyeRobot::FSet& S, UEyeBlockMesh* M, const FVector& At, float Radius, const FVector& Carrier, float Damage = 0.f);   // Damage 0: secondo il raggio
	/** Torna nuovo (anche i pezzi solo ammaccati). */
	void Fix(EyeRobot::FSet& S);
	void Destroy(EyeRobot::FSet& S);
}
