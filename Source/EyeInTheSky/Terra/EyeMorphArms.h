// EYE IN THE SKY - (Claude di Simo) LE 27 ARMI DELLE CLASSI CHE SI TRASFORMANO, scelte da Simo il 28/12/2026 sugli esempi:
//   SEGUACI "si ricompone": le quattro piastre dell'avambraccio si aprono, il cuore dell'arma scorre fuori, le piastre si richiudono;
//   FEDELI  "frammenti":    l'arma arriva a schegge di marmo e oro che girano attorno alla mano e si incastrano;
//   FNORD   "muta":         la pelle vecchia si spacca in due, cade, e sotto c'e' la zampa nuova ancora umida.
// I modelli (SM_AW_<classe><arma>_<N M A B C D>) li fa Tools/armi_classi_blender.py: N il cuore, M il pezzo che si muove, A-D piastre, schegge
// o meta' della pelle. Gli stessi pezzi valgono in prima persona (AEyeSurvivor) e sul corpo visto da fuori (FEyeAvatar).
#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;
class UStaticMesh;

struct FEyeMorphIn
{
	int32 Pick = 0;
	float Kick[2] = { 0.f, 0.f };   // 0 sinistra, 1 destra: va a 1 allo sparo e scende
	float Reload = -1.f;            // 0..1, -1 = no
	int32 Ammo = 1;                 // finita: le armi che si lanciano non sono piu' in mano
	float Aim = 0.f, Charge = 0.f;
};

struct FEyeMorphArms
{
	/** Fa i pezzi: Make mette il modello sulla giuntura giusta (Side 0 destra, 1 sinistra: solo i Fnord ne hanno due) e dice dove sta l'arma. */
	bool Build(int32 InFaction, int32 InKind, TFunctionRef<UStaticMeshComponent*(int32 Weapon, int32 Side, const TCHAR* Mesh, FTransform& Base)> Make);
	void Tick(float Dt, const FEyeMorphIn& In);
	void Reset() { *this = FEyeMorphArms(); }
	bool IsOn() const { return Parts.Num() > 0; }
	/** La bocca dell'arma, nel mondo. */
	bool Muzzle(int32 Weapon, int32 Side, FVector& Out) const;
	/** 0..1: quanto e' a meta' della trasformazione (per i gesti della mano). */
	float Busy() const;
	static bool Has(int32 Faction, int32 Kind);
	/** Dove sta l'arma dei Fedeli rispetto alla mano: galleggia, non ci passa attraverso. */
	static FVector Float(int32 Kind, int32 Weapon, const TCHAR* Mesh = nullptr);
	/** Prima persona dei Fnord: quanto la zampa viene avanti (X), verso il centro (Y) e in alto (Z) perche' si veda l'organo che spara. */
	static FVector Reach(int32 Kind, int32 Weapon);

private:
	struct FPart { TWeakObjectPtr<UStaticMeshComponent> C; uint8 Weapon = 0, Side = 0, Bit = 0; FTransform Base; FVector Mid = FVector::ZeroVector; bool bHidden = false; };
	TArray<FPart> Parts;
	FTransform At[3][2];
	FVector Tip[3] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	float Out[3] = { 0.f, 0.f, 0.f };
	bool bGrow[3] = { true, true, true };
	float Spin = 0.f, Speed = 0.f, Time = 0.f;
	int32 Faction = 0, Kind = 0, Shown = -1;
};
