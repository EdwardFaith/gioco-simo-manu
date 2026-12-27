// EYE IN THE SKY - (Claude di Simo) I SOLDATI VIVI (scelti da Simo il 27/12/2026: soldato vero, istinto di fazione e corpo fisico, tutti insieme).
// Uno strato sopra le pose che c'erano gia', uguale per giocatori e nemici: respiro, peso che si sposta, sguardo, zoppia, il corpo che si
// piega dove arriva il colpo; ogni fazione si muove a modo suo (i Seguaci a scatti come telecamere, i Fedeli ondeggiano, gli Fnord sono
// nervosi). In piu' i pezzetti che pendono (cavi, nastri, antenne, piume, schegge d'aureola): molleggiano e un colpo puo' staccarli.
#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

struct FEyeAlive
{
	// quello che va sommato alla posa
	FRotator Body = FRotator::ZeroRotator, Head = FRotator::ZeroRotator;
	FVector Shift = FVector::ZeroVector;
	float Arm[2] = { 0.f, 0.f }, Leg[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	float Swell = 0.f, Jaw = 0.f, Focus = 0.f;
	bool bShut = false;          // palpebra o otturatore chiuso

	/** Un colpo: Front + se spinge in avanti, Side + verso destra, Power 0..1. */
	void Hit(float Front, float Side, float Power);
	/** Ogni colpo fa muovere a modo suo (EyeImpact::EHit): il maglio schiaccia, i rivetti fanno sussultare, la campana stordisce, il fuoco
	 *  fa agitare le braccia, l'acido piega in due, la scossa fa tremare, le lame fanno girare. Power 0..1. */
	void React(uint8 Blow, float Side, float Power);
	void Tick(float Dt, int32 Faction, uint32 Seed, float Move01, float Hurt01, bool bAlert, float WalkPhase);
	/** Un giro di testa a scatti, ripetibile: per la folla, che non ha memoria. -1..1 */
	static float Snap(float T, uint32 Seed, float Sharp = 6.f);

private:
	enum EAct : uint8 { None = 0, Crush, Jerk, Daze, Flail, Fold, Shiver, Twist, Pierce };
	uint8 Act = None;
	float ActT = 0.f, ActLen = 1.f, ActPow = 0.f, ActSide = 1.f;
	float Clock = 0.f, P = 0.f, PV = 0.f, R = 0.f, RV = 0.f, D = 0.f, DV = 0.f;
	friend struct FEyeLoose;
};

struct FEyeLoose
{
	/** Dove va appeso un pezzo. Le coordinate sono quelle del modello della classe. */
	enum EWhere : uint8 { Chest, Head, HandR, HandL, WingR, WingL, Belly };
	typedef TFunctionRef<UStaticMeshComponent*(uint8 Where, const TCHAR* Mesh, const FVector& At, const FRotator& Rot, float Scale)> FPut;

	void Build(int32 Faction, int32 Kind, FPut Put);
	/** Vel: la velocita' nel mondo; Turn: come e' girato il corpo; bHead: la testa si vede. */
	void Tick(float Dt, const FEyeAlive& A, const FVector& Vel, const FQuat& Turn, bool bHead, float Time);
	void Hit(const FVector& LocalDir, float Power);
	/** Un pezzo a caso che si stacca (nullptr = non ce ne sono piu'). Chi chiama lo fa volare o lo nasconde. */
	UStaticMeshComponent* Break();
	void Mend();
	/** Il ventre che pompa. */
	void Pump(UStaticMeshComponent* C) { if (C) { FBit& B = L.AddDefaulted_GetRef(); B.C = C; B.Type = Belly2; } }
	void Reset() { L.Reset(); }
	bool Any() const { return L.Num() > 0; }

private:
	enum EType : uint8 { Hang, Stand, Iris, Lid, JawL, JawR, Belly2 };
	struct FBit { TWeakObjectPtr<UStaticMeshComponent> C; FQuat Rest = FQuat::Identity; float X = 0.f, XV = 0.f, Y = 0.f, YV = 0.f, Soft = 1.f, Scale = 1.f; uint8 Type = Hang, Where = Chest; bool bOff = false; };
	TArray<FBit> L;
};
