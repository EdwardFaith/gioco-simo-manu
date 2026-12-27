// EYE IN THE SKY - (Claude di Simo) I PEZZI DEI MEGA ROBOT (rif. 01, 02, 03): modelli fatti in Blender attaccati alle giunture
// di un robot a blocchi (il gundam di ogni fazione in Terra/EyeVehicle.cpp, il gigante in Terra/EyeGiant.cpp).
//  - si muovono da soli: anelli che girano, ali che battono, armi che fluttuano, zampe di ragno che ondeggiano;
//  - TUTTO DISTRUTTIBILE: ogni pezzo ha la sua vita; finita, scoppia, si stacca e cade fumando fino a terra;
//  - in rete chi ospita decide cosa e' saltato (una maschera di bit, come gli incrociatori: Terra/EyeCruiserParts.h).
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;
class AEyeSurvivor;

// la prova -EyeRobotTest (Terra/EyeRobotTest.cpp): amica del gundam e del gigante
void EyeRobotTest(UObject* Ctx, AEyeSurvivor* Me, float Dt);
void EyeCarTest(UObject* Ctx, AEyeSurvivor* Me, float Dt);

namespace EyeRobot
{
	enum class EAnim : uint8 { None, Spin, Flap, Bob, Wave, SpinY, SpinZ };   // Spin gira attorno a X

	struct FPart
	{
		UStaticMeshComponent* C = nullptr;
		USceneComponent* Parent = nullptr;
		FVector Loc = FVector::ZeroVector;
		FRotator Rot = FRotator::ZeroRotator;
		FVector Scale = FVector::OneVector;
		EAnim Anim = EAnim::None, BornAnim = EAnim::None;
		float Speed = 1.f, Amount = 0.f, Phase = 0.f;
		float HP = 1.f, MaxHP = 1.f;
		bool bGone = false;
		bool bFalling = false;
		bool bSoft = false;      // un corpo (la ciurma delle barche): cade senza scoppiare
		FVector Vel = FVector::ZeroVector;
		FRotator Spin = FRotator::ZeroRotator;
		float FallT = 0.f;
		float Flash = 0.f;
	};

	struct FSet
	{
		TArray<FPart> Parts;
		float Time = 0.f;
		float SmokeMax = 1e9f;   // il fumo dei pezzi che cadono non e' piu' grande di cosi' (cm)
	};

	/** Un pezzo: /Game/Modelli/SM_<Mesh> sotto Parent. bLeft: specchiato (Y). Ritorna l'indice (-1 se manca il modello). */
	int32 Add(FSet& S, AActor* Owner, USceneComponent* Parent, const TCHAR* Mesh, const FVector& Loc, const FRotator& Rot, float Scale, float HP,
		EAnim Anim = EAnim::None, float Speed = 1.f, float Amount = 0.f, bool bLeft = false);
	/** Anima e fa cadere i pezzi staccati. */
	void Tick(FSet& S, float Dt, UObject* Ctx);
	/** Tutti i pezzi della cannoniera della fazione F attaccati a Body (Gun: il perno della mitragliera; se manca, ferma). */
	void AddGunship(FSet& S, AActor* Owner, USceneComponent* Body, USceneComponent* Gun, int32 F);
	/** Un colpo (mondo): toglie vita ai pezzi vicini; ritorna quanti ne sono saltati. Solo chi ospita (o da solo). */
	int32 Hit(FSet& S, const FVector& At, float Radius, float Damage);
	void Break(FSet& S, int32 Idx, bool bFx);
	void BreakAll(FSet& S, bool bFx);
	void Restore(FSet& S);
	uint32 GoneMask(const FSet& S);
	void ApplyMask(FSet& S, uint32 Mask);
	int32 Alive(const FSet& S);
}
