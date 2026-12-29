// EYE IN THE SKY - (Claude di Manu) LE MANI DEL PROTAGONISTA NELLE SCENE IN PRIMA PERSONA: quelle del gioco (SM_FPKP_* di ferro a
// sinistra, SM_FPKPD_* di ceramica a destra), con le dita che si aprono e si chiudono davvero. Si dice dov'e' la mano, com'e' girata
// e che gesto fa; avambraccio e braccio arrivano da soli fino alla spalla, sotto gli occhi. Afferrano: la stampella, la leva, il bordo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeStoryHands.generated.h"

class UStaticMeshComponent;

enum class EEyeGrip : uint8 { Rest, Open, Grab, Fist, Point };

UCLASS(NotPlaceable, Transient)
class AEyeStoryHands : public AActor
{
	GENERATED_BODY()
public:
	AEyeStoryHands();
	virtual void Tick(float Dt) override;

	/** La camera: da qui partono le spalle. */
	void Eye(const FVector& At, const FRotator& Rot) { EyeAt = At; EyeRot = Rot; }
	/** Side 0 sinistra, 1 destra. Mondo: il centro del palmo; Rot: +X verso le dita, +Z fuori dal palmo. Speed: quanto in fretta ci arriva (0 subito). */
	void Reach(int32 Side, const FVector& At, const FQuat& Rot, EEyeGrip Grip, float Speed = 9.f);
	/** Nel riferimento della camera (avanti, destra, su). */
	void ReachView(int32 Side, const FVector& Local, const FRotator& Rot, EEyeGrip Grip, float Speed = 9.f);
	void Show(int32 Side, bool b);
	bool Shown(int32 Side) const { return Side ? Arm[1].bOn : Arm[0].bOn; }
	/** Fa tremare le dita (lo sforzo, il dolore, il braccio nuovo che prova a muoversi). */
	void Tremble(float K) { Tremor = K; }
	/** Un'onda: le dita si muovono una alla volta. */
	void Ripple(bool b) { bRipple = b; }
	FVector Palm(int32 Side) const { return Arm[Side].At; }
	FQuat PalmRot(int32 Side) const { return Arm[Side].Rot; }

private:
	struct FArm
	{
		int32 First = -1;
		bool bOn = false, bNew = true;
		FVector At = FVector::ZeroVector, Want = FVector::ZeroVector;
		FQuat Rot = FQuat::Identity, WantRot = FQuat::Identity;
		float Speed = 0.f, Curl[5] = { 0.f, 0.f, 0.f, 0.f, 0.f };
		EEyeGrip Grip = EEyeGrip::Rest;
	};
	void Build();
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	FArm Arm[2];
	FVector EyeAt = FVector::ZeroVector;
	FRotator EyeRot = FRotator::ZeroRotator;
	float Tremor = 0.f, Clock = 0.f;
	bool bRipple = false, bBuilt = false;
};
