// EYE IN THE SKY - (Claude di Simo) I GIGANTI (e le navi pirata, in fondo) IN RETE.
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

// (Claude di Simo) LE NAVI PIRATA IN RETE (Space/EyeSpacePirates.cpp): come i giganti. Chi ospita le fa nascere e le muove;
// chi e' entrato costruisce la stessa nave (stesso Seed) e la mette dove dice la rete. I blocchi tolti li manda chi ospita
// (Multicast_PirateCells), le bordate anche (Multicast_PirateFire); i colpi di chi e' entrato vanno a chi ospita.
USTRUCT()
struct FEyeNetPirate
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	UPROPERTY() int32 Seed = 0;
	UPROPERTY() int8 Dir = 1;
	UPROPERTY() int8 Side = 1;
	UPROPERTY() bool bCruiser = false;
	UPROPERTY() int8 Faction = 0;
	/** Dove sta (Offset della nave). */
	UPROPERTY() FVector_NetQuantize10 Offset = FVector::ZeroVector;
	/** 1 in avaria, 2 affonda, 4 conquistata, 8 rampini, 16 agganciata, 32 provocata. */
	UPROPERTY() uint8 Flags = 0;
	UPROPERTY() int8 DockSlot = -1;
	/** Vita 0..255 (di MaxHealth); sotto zero conta l'affondare. */
	UPROPERTY() uint8 Health = 255;
	/** (Claude di Manu) la nave di un generale IA (-1 no): chi entra ci scrive il nome sopra. */
	UPROPERTY() int16 General = -1;
	/** La ciurma: 3 numeri ognuno (x*20, y*20 sul ponte, yaw); x = -32768 morto. */
	UPROPERTY() TArray<int16> Crew;
};
