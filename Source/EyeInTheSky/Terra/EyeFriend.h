// EYE IN THE SKY - "l'amico": vedersi nello stesso punto di Terra, da case diverse.
// Non e' un multiplayer: ognuno gioca il suo mondo (il seme e' lo stesso, quindi
// e' identico) e si scambia solo posizione e direzione.
// Nemici, blocchi, veicoli e nave NON sono condivisi.
//
// Nessun programma da installare e nessuna porta da aprire: i due giochi si
// collegano a un server pubblico di messaggi (MQTT su WebSocket) e si parlano in
// una "stanza". Chi ha la stessa stanza in amico.txt si vede.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeFriend.generated.h"

class IWebSocket;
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
	void Connect();
	void Disconnect();
	/** Un pacchetto MQTT: tipo + lunghezza + contenuto. */
	void SendPacket(uint8 Type, const TArray<uint8>& Body);
	void OnBytes(const uint8* Data, int32 Size);
	void HandlePacket(uint8 Type, const uint8* Body, int32 Size);
	void SendPosition();
	void Say(const TCHAR* Text);
	void BuildBody();
	void Animate(float Dt);

	/** Perno: un punto di rotazione (anca, ginocchio, spalla...). */
	USceneComponent* Joint(USceneComponent* Parent, const FVector& At);
	UStaticMeshComponent* Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough = 0.9f, float Metal = 0.f, const FRotator& Rot = FRotator::ZeroRotator);

	TSharedPtr<IWebSocket> Socket;
	TArray<uint8> Inbox;
	FString ServerUrl;
	FString Topic;
	uint32 MyId = 0;
	uint32 FriendId = 0;
	bool bJoined = false; // iscritto alla stanza
	bool bHere = false;
	float RetryClock = 0.f;
	float SendClock = 0.f;
	float PingClock = 0.f;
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
