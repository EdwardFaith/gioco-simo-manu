// EYE IN THE SKY - (Claude di Manu) B-E-P-E: il robottino della campagna (modelli SM_BEP_*, Tools/bepe_blender.py).
// Una ruota, due braccia, un faro per occhio. Ti sveglia, ti ripara, ti segue, parla (Terra/EyeTalk) e non combatte.
// Tutto si muove da codice: sta in equilibrio sulla ruota, si inclina quando accelera, guarda chi parla, sbatte le palpebre, salda.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeBepe.generated.h"

class AEyeSurvivor;
class USpotLightComponent;
class UPointLightComponent;
class UStaticMeshComponent;

enum class EBepeMood : uint8 { Calm, Happy, Worried, Surprised, Sad, Proud, Scared };
enum class EBepeArms : uint8 { Idle, Wave, Weld, Cover, Point, Cheer, Hold };

UCLASS(NotPlaceable, Transient)
class AEyeBepe : public AActor
{
	GENERATED_BODY()
public:
	AEyeBepe();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	/** Come si sente (la faccia), e cosa fanno le braccia per Sec secondi (0: finche' non si cambia). */
	void Feel(EBepeMood M) { Mood = M; }
	void Arms(EBepeArms A, float Sec = 0.f) { ArmPose = A; ArmLeft = Sec; }
	/** Salda questo punto (mondo): le braccia ci arrivano, scintille e luce azzurra. */
	void Weld(const FVector& At, float Sec) { WeldAt = At; Arms(EBepeArms::Weld, Sec); }
	bool IsWelding() const { return ArmPose == EBepeArms::Weld; }
	/** Sta parlando adesso: la testa segue le parole, l'altoparlante fa i suoi versi. */
	void Speak(bool b) { bSpeak = b; }
	void Beep();
	void Hop(float Speed = 170.f) { if (Lift <= 0.01f) { LiftV = Speed; } }

	/** Segue il giocatore, di fianco. Go: va in un punto e ci resta. Place: messo li' (scene, ascensore). */
	void Follow(AEyeSurvivor* P) { Boss = P; bFollow = true; }
	void Go(const FVector& Feet, float FaceYaw) { Goal = Feet; GoalYaw = FaceYaw; bFollow = false; }
	void Place(const FVector& Feet, float Yaw);
	/** Portato da qualcosa che si muove (la piattaforma): sta li' ma resta vivo. */
	void Carry(const FVector& Feet) { Pos = Feet; Goal = Feet; bCarried = true; }
	bool Arrived(float R = 60.f) const { return FVector::Dist2D(Pos, Goal) < R; }
	/** Cosa guarda; senza, guarda il giocatore e ogni tanto in giro. */
	void Look(const FVector& At) { LookAt = At; bLook = true; }
	void LookFree() { bLook = false; }
	/** Nei dialoghi: resta dov'e' e si gira verso At (poi riprende quello che faceva). */
	void Attend(const FVector& At) { AttendAt = At; bAttend = true; }
	void AttendFree() { bAttend = false; }
	void Hide(bool b);
	bool IsAway() const { return IsHidden(); }
	FVector Head() const;
	FVector Feet() const { return Pos; }

private:
	UStaticMeshComponent* Piece(const TCHAR* Model, USceneComponent* To, const FVector& At, float Mirror = 1.f);
	void Drive(float Dt);
	void Pose(float Dt);
	void Arm(int32 i, const FVector& Hand, float Dt);
	bool Free(const FVector& At, float& OutZ) const;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> Frame;
	UPROPERTY() TObjectPtr<USceneComponent> Neck;
	UPROPERTY() TObjectPtr<USceneComponent> EyeC;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Glow;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Pupil;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LidUp;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LidDown;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Aerial;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Ears;     // 0 sinistra, 1 destra
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Limb;     // braccio, avambraccio, mano: sinistra e poi destra
	UPROPERTY() TObjectPtr<USpotLightComponent> Beam;
	UPROPERTY() TObjectPtr<UPointLightComponent> Arc;

	TWeakObjectPtr<AEyeSurvivor> Boss;
	FVector AttendAt = FVector::ZeroVector;
	bool bAttend = false;
	bool bFollow = false, bCarried = false, bLook = false, bSpeak = false;
	FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector, Goal = FVector::ZeroVector, LookAt = FVector::ZeroVector, WeldAt = FVector::ZeroVector;
	float Yaw = 0.f, GoalYaw = 0.f, YawV = 0.f, Spin = 0.f, Side = 1.f, Stuck = 0.f, Fall = 0.f;
	float Lift = 0.f, LiftV = 0.f, Squash = 0.f, SquashV = 0.f;
	float LeanP = 0.f, LeanPV = 0.f, LeanR = 0.f, LeanRV = 0.f;
	float HeadY = 0.f, HeadP = 0.f, HeadR = 0.f, EyeY = 0.f, EyeP = 0.f, Ear[2] = { 0.f, 0.f }, EarV[2] = { 0.f, 0.f }, AerialA = 0.f, AerialV = 0.f;
	float Up = 70.f, Down = 66.f, Blink = 0.f, NextBlink = 2.f, Glance = 0.f, NextGlance = 3.f, Time = 0.f, Blip = 0.f, Beat = 0.f, WeldT = 0.f;
	FVector2D GlanceTo = FVector2D::ZeroVector;
	EBepeMood Mood = EBepeMood::Calm;
	EBepeArms ArmPose = EBepeArms::Idle;
	float ArmLeft = 0.f;
	FVector HandNow[2] = { FVector(14.f, -18.f, 11.f), FVector(14.f, 18.f, 11.f) };
};
