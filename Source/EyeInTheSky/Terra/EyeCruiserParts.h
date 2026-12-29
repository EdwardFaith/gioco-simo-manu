// EYE IN THE SKY - (Claude di Simo) I PEZZI DEGLI INCROCIATORI (modelli fatti in Blender: Tools/incrociatori_blender.py).
//
// Lo scafo dell'incrociatore resta a cubetti (Terra/EyeSkyWar.cpp: si buca, ci si entra, va in rete); sopra ci sono i
// pezzi della sua fazione: torrette, motori, il ponte di comando, le ali, gli anelli, l'occhio, le costole, le uova; e quelli
// del CARRO ARMATO IMMENSO (cingoli per rossi e oro, zampe di ragno per i verdi).
//  - ogni pezzo ha la sua vita: colpito lampeggia, finita la vita SALTA: esplode, si stacca e cade fumando fino a terra
//    (dove scoppia); le torrette rotte non sparano piu', tutti i motori rotti = l'incrociatore precipita;
//  - LA TRASFORMAZIONE: quando scende vicino al suolo (Ground da 0 a 1) i cingoli / le zampe escono dallo scafo,
//    le ali si ripiegano, gli anelli dei Fedeli salgono sopra e girano (rif. 04); a terra le zampe camminano;
//  - in rete: chi ospita decide cosa e' rotto (una maschera di bit in FEyeNetSkyCap::Parts), la trasformazione viene
//    dalla quota (uguale per tutti).
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

namespace EyeCruiser
{
	enum class EPart : uint8 { Turret, Engine, Bridge, Wing, Ring, Eye, Track, Leg, Rib, Eggs };

	struct FPart
	{
		UStaticMeshComponent* C = nullptr;
		EPart Kind = EPart::Turret;
		FVector Fly = FVector::ZeroVector, Land = FVector::ZeroVector;   // dove sta (locale allo scafo) in volo / da carro
		FRotator FlyRot = FRotator::ZeroRotator, LandRot = FRotator::ZeroRotator;
		FVector Scale = FVector::OneVector;   // Y negativa: il pezzo di sinistra (specchiato)
		FVector Tip = FVector::ZeroVector;    // la bocca del cannone (nelle misure del modello), per le torrette
		int32 Index = 0;                      // per le zampe: quale (il passo)
		float HP = 1.f, MaxHP = 1.f;
		bool bGone = false;
		// il pezzo staccato che cade
		bool bFalling = false;
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		// (Astra) la torretta segue davvero il bersaglio (abbordatori e caccia), con l'allarme di aggancio e il rinculo
		FRotator Aim = FRotator::ZeroRotator;   // dove guarda, rispetto allo scafo
		float ReloadAA = 0.f, Lock = 0.f, Kick = 0.f;
		TWeakObjectPtr<AActor> Tracked;
		float FallT = 0.f;
		float Flash = 0.f;
	};

	struct FSet
	{
		TArray<FPart> Parts;
		int32 Side = 0;
		/** Quanto sotto il centro dello scafo arrivano cingoli o zampe da carro (cm): li' c'e' il suolo. */
		float GroundOff = 8000.f;
		/** 0 nave, 1 carro armato. */
		float Ground = 0.f;
		float Open = 0.f;   // (Claude di Manu) le porte: 0 chiuse, 1 aperte (solo la casa base a terra; Terra/EyeCruiserDrive.cpp)
		float Walk = 0.f;   // il passo delle zampe (cresce quando si muove a terra)
		bool bModels = false;
	};

	/** Monta i pezzi della fazione su Root (dopo Blockify: i pezzi non diventano cubetti). Falso se mancano i modelli. */
	bool Build(AActor* Owner, USceneComponent* Root, int32 Side, FSet& Out);
	/** La trasformazione e le animazioni (anelli che girano, zampe che camminano): Moved = cm fatti a terra in questo giro. */
	void Pose(FSet& S, float Ground, float Moved, float Time);
	/** Un colpo in At (mondo): toglie vita ai pezzi vicini. Ritorna i pezzi saltati (indici). Solo chi ospita. */
	TArray<int32> Hit(FSet& S, USceneComponent* Root, const FVector& At, float Radius, float Damage);
	/** Il pezzo salta (esplosione, si stacca, cade). bHost: quando arriva a terra scava il suolo. */
	void Break(FSet& S, int32 Idx, USceneComponent* Root, bool bFx);
	/** I pezzi che cadono, i lampi dei colpi. bHost: chi ospita scava dove cadono. */
	void Tick(FSet& S, float Dt, UObject* Ctx, bool bHost);
	/** Torna tutto intero (l'incrociatore rinasce). */
	void Restore(FSet& S, USceneComponent* Root);
	int32 EnginesLeft(const FSet& S);
	int32 Count(const FSet& S, EPart K, bool bAlive);
	/** In rete: quali pezzi sono saltati (bit i = pezzo i). */
	uint32 GoneMask(const FSet& S);
	void ApplyMask(FSet& S, uint32 Mask, USceneComponent* Root);
	/** Le bocche delle torrette vive (e dell'occhio), locali allo scafo. */
	void Guns(const FSet& S, TArray<FVector>& Out);
	// --- LA FORMA SOLIDA (Terra/EyeCruiserSolid.cpp): cubetti fatti dal modello vero ---
	/** Spinge la sfera fuori dai pezzi interi (chi cammina, le navi). */
	bool Push(const FSet& S, FVector& Center, float Radius);
	bool RayPart(const FPart& P, const FVector& Start, const FVector& Dir, float& Best);
	/** Quanto e' lontano At dalla superficie del pezzo, -1 se piu' di Radius. */
	float TouchPart(const FPart& P, const FVector& At, float Radius);
	bool HasShape(const FPart& P);
	/** I punti pieni di tutti i pezzi in volo (locali allo scafo): per scegliere dove mettere pista e porte. */
	void SolidPoints(const FSet& S, TArray<FVector>& Out);
#if WITH_EDITOR
	/** -EyeCruiserBake: rifa' Terra/EyeCruiserShapes.inl dai modelli. */
	void Bake(const TArray<class UStaticMesh*>& Meshes);
#endif
	/** Il raggio prende un pezzo? (la sua forma vera) Best: la distanza piu' vicina finora. */
	bool Ray(const FSet& S, const FVector& Start, const FVector& Dir, float& Best);
	/** Quanto e' lontano P dal pezzo piu' vicino (0 dentro). */
	float Dist(const FSet& S, const FVector& P);
	const TCHAR* PartName(EPart K);
}
