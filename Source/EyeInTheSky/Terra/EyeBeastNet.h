// EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI IN RETE (Terra/EyeBeast.h): li muove chi ospita, chi e' entrato ne ha una copia.
#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "EyeBeastNet.generated.h"

USTRUCT()
struct FEyeNetBeast
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	UPROPERTY() uint8 Kind = 0;
	/** Cosa sta facendo (AEyeBeast::EState) e il numero della mossa: se cambia, la mossa ricomincia da capo. */
	UPROPERTY() uint8 State = 0;
	UPROPERTY() uint16 Move = 0;
	UPROPERTY() FVector_NetQuantize10 Pos = FVector::ZeroVector;
	/** Dove mira (o dove si rituffa il verme). */
	UPROPERTY() FVector_NetQuantize Aim = FVector::ZeroVector;
	UPROPERTY() float Heading = 0.f;
	UPROPERTY() float Phase = 0.f;
	/** Le parti perse (un bit ognuna). */
	UPROPERTY() int32 Gone = 0;
};
