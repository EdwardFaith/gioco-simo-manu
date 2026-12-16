// EYE IN THE SKY - RETE: il corpo degli altri giocatori, come lo vedi tu.
// Il modello e' quello del sito portfolio (spolverino, cartucce in cintura), a pezzi
// con le giunture: cammina, punta l'arma dove guarda, rinculo, ricarica, piccone,
// accovacciato, seduto alla guida, morto per terra. Braccia e gambe si possono perdere.
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

struct FEyeAvatarIn
{
	float Pitch = 0.f;
	/** cm/s sul piano */
	float Speed = 0.f;
	bool bAir = false;
	int32 Gun = 1;
	/** EyePoseFlags */
	uint8 Flags = 0;
	/** EyeLimb */
	uint8 Lost = 0;
	bool bDriving = false;
	bool bHidden = false;   // dentro il carro armato
};

class EYEINTHESKY_API FEyeAvatar
{
public:
	void Build(AActor* InOwner, USceneComponent* Parent);
	bool IsBuilt() const { return Root != nullptr; }
	void Tick(float Dt, const FEyeAvatarIn& In);
	/** Ha sparato (rinculo). */
	void Shot(int32 Gun);
	/** Colpo di piccone / calcio. */
	void Swing();
	/** La bocca dell'arma in mano (per i traccianti). */
	FVector GetMuzzle() const;
	/** La testa (per il nome sopra). */
	FVector GetHead() const;

private:
	USceneComponent* Joint(USceneComponent* Parent, const FVector& At);
	UStaticMeshComponent* Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough = 0.85f, float Metal = 0.f, const FRotator& Rot = FRotator::ZeroRotator);
	void BuildGuns();
	void LoseFX(USceneComponent* Limb, bool bArm);

	AActor* Owner = nullptr;
	USceneComponent* Root = nullptr;     // ai piedi: si accovaccia, cade
	USceneComponent* Neck = nullptr;
	USceneComponent* AimRoot = nullptr;  // alle spalle: segue lo sguardo
	USceneComponent* Shoulder[2] = { nullptr, nullptr };   // 0 sinistra, 1 destra
	USceneComponent* Hip[2] = { nullptr, nullptr };
	USceneComponent* Knee[2] = { nullptr, nullptr };
	USceneComponent* Tail[2] = { nullptr, nullptr };
	USceneComponent* Gun[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
	USceneComponent* Muzzle[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
	int32 ShownGun = -1;
	uint8 ShownLost = 0;
	bool bShownHidden = false;
	float WalkPhase = 0.f, WalkAmount = 0.f;
	float Kick = 0.f, SwingT = 0.f;
	float DeadAlpha = 0.f, CrouchAlpha = 0.f, ReloadAlpha = 0.f, SitAlpha = 0.f;
	float Time = 0.f;
};
