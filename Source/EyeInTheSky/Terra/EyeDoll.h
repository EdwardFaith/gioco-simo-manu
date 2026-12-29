// EYE IN THE SKY - (Claude di Manu) IL CORPO DEL PROTAGONISTA NELLE SCENE: gli stessi pezzi (SM_KP_*, Tools/protagonista_blender.py),
// mossi da giunture vere. Bacino, busto e testa si dicono; mani e piedi hanno un punto da toccare e gomiti e ginocchia si piegano da soli.
// Serve nelle inquadrature da fuori (ti alzi con la stampella, cammini nella citta' che si accende) e, zoppicando, come corpo che
// ti vedi addosso quando guardi in giu'. Le pose si fondono: niente scatti.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeDoll.generated.h"

class UStaticMeshComponent;

/** Tutto nel riferimento del corpo: X avanti, Y destra, Z in su, zero a terra sotto il bacino in piedi. */
struct FEyeDollPose
{
	FVector Pelvis = FVector::ZeroVector;                        // quanto si sposta il bacino (in piedi: zero)
	FRotator Hips = FRotator::ZeroRotator, Chest = FRotator::ZeroRotator, Neck = FRotator::ZeroRotator;
	FVector Hand[2] = { FVector(8.f, -24.f, 82.f), FVector(8.f, 24.f, 82.f) };   // i polsi: sinistro, destro
	FVector Foot[2] = { FVector(0.f, -11.f, 4.f), FVector(0.f, 11.f, 4.f) };     // le caviglie
	FVector Knee[2] = { FVector(1.f, -0.12f, 0.f), FVector(1.f, 0.12f, 0.f) };   // da che parte punta il ginocchio
	float ElbowOut = 0.6f;
	static FEyeDollPose Mix(const FEyeDollPose& A, const FEyeDollPose& B, float K);
};

UCLASS(NotPlaceable, Transient)
class AEyeDoll : public AActor
{
	GENERATED_BODY()
public:
	AEyeDoll();
	virtual void Tick(float Dt) override;

	void Place(const FVector& Feet, float Yaw) { At = Feet; Face = Yaw; }
	FVector Feet() const { return At; }
	float Yaw() const { return Face; }
	/** Ci va in Sec secondi (0: subito). */
	void Pose(const FEyeDollPose& P, float Sec = 0.f);
	/** Zoppica: Phase va avanti coi passi, Speed 0..1. La mano destra sta sulla stampella (Cane: dove tocca terra, uscita). */
	FEyeDollPose Limp(float Phase, float Speed, float Lame, FVector& Cane) const;
	/** Seduto contro il muro, come il rottame della sala. */
	static FEyeDollPose Slumped();
	/** Senza il braccio sinistro (finche' non lo monta B-E-P-E), senza testa (quando sei tu a guardare da li'). */
	void HasArm(bool b) { bArmL = b; }
	void HasHead(bool b) { bHead = b; }
	void HasHandR(bool b) { bArmR = b; }
	FVector HeadAt() const;
	FVector HandAt(int32 Side) const { return Wrist[Side]; }
	FVector ToWorld(const FVector& Local) const { return At + FRotator(0.f, Face, 0.f).RotateVector(Local); }

private:
	void Solve();
	UStaticMeshComponent* Piece(const TCHAR* Name);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	struct FBone { int32 First = 0, Num = 0; };
	FBone Trunk, Scarf, Skull, Up[2], Fore[2], Thigh[2], Shin[2], Rag[2];
	void Set(const FBone& B, const FVector& L, const FQuat& Q, bool bShow = true);
	FEyeDollPose Now, From, Want;
	float BlendT = 1.f, BlendSec = 0.f;
	FVector At = FVector::ZeroVector, Wrist[2] = { FVector::ZeroVector, FVector::ZeroVector }, HeadP = FVector::ZeroVector;
	float Face = 0.f, Clock = 0.f;
	bool bArmL = false, bArmR = true, bHead = true;
};
