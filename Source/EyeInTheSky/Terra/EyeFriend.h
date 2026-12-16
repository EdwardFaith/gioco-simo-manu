// EYE IN THE SKY - "l'amico": vedersi nello stesso punto di Terra.
// Non e' un multiplayer: ognuno gioca il suo mondo (il seme e' lo stesso, quindi
// e' identico) e i due PC si scambiano solo posizione e direzione via UDP.
// Nemici, blocchi, veicoli e nave NON sono condivisi.
//
// Chi ospita non deve fare niente. Chi si collega scrive l'indirizzo IP di chi
// ospita nel file amico.txt accanto a EyeInTheSky.exe (o -amico=IP). Porta 7777.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeFriend.generated.h"

class FSocket;
class FInternetAddr;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeFriend : public AActor
{
	GENERATED_BODY()

public:
	AEyeFriend();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** true = l'amico e' collegato e lo si vede. */
	bool IsHere() const { return bHere; }

private:
	void OpenSocket();
	void Send();
	void Receive();
	void BuildBody();
	void Animate(float Dt);

	/** Perno: un punto di rotazione (anca, ginocchio, spalla...). */
	USceneComponent* Joint(USceneComponent* Parent, const FVector& At);
	UStaticMeshComponent* Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough = 0.9f, float Metal = 0.f, const FRotator& Rot = FRotator::ZeroRotator);

	FSocket* Socket = nullptr;
	TSharedPtr<FInternetAddr> Peer;
	bool bHost = true;
	bool bHere = false;
	float SendClock = 0.f;
	float Silence = 0.f;
	FVector TargetPos = FVector::ZeroVector;
	float TargetYaw = 0.f;
	float WalkPhase = 0.f;
	float WalkAmount = 0.f;

	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Hips;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Knees;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Shoulders;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Tails;
};
