// EYE IN THE SKY - (Claude di Simo) I GIGANTI IN RETE.
//
// I giganti li fa nascere e muovere solo chi ospita (o chi gioca da solo); in AEyeNetState::Giants c'e' lo stato di
// ognuno e chi e' entrato lo copia (i suoi giganti sono "pupazzi"). I colpi di chi e' entrato vanno a chi ospita
// (Server_GiantHit), che stacca i blocchi e lo dice a tutti (Multicast_GiantBlast): tutti vedono gli stessi buchi.
// Chi guida un gigante lo muove lui e manda dove sta (Server_GiantMove).
#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "EyeGiantNet.generated.h"

USTRUCT()
struct FEyeNetGiant
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	UPROPERTY() FVector_NetQuantize10 Pos = FVector::ZeroVector;
	UPROPERTY() float Heading = 0.f;
	UPROPERTY() float Phase = 0.f;
	UPROPERTY() int8 HeadPitch = 0;
	/** 1 crollato, 2 spento, 4 guidato. */
	UPROPERTY() uint8 Flags = 0;
	/** PlayerId di chi lo guida (-1 nessuno). */
	UPROPERTY() int32 PilotId = -1;
};
