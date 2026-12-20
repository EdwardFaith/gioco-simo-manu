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

// (Claude di Simo) I CACCIA DELLE PATTUGLIE IN RETE (Space/EyeSpaceHazards.cpp): li fa nascere e muovere chi ospita, e
// inseguono la nave di chiunque sia nello spazio. Chi e' entrato li copia; i colpi li vedono tutti (Multicast_FighterFire)
// e ognuno controlla se colpiscono la SUA nave. Le cannonate di chi e' entrato vanno a chi ospita (Server_FighterHit).
USTRUCT()
struct FEyeNetFighter
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	UPROPERTY() uint8 Faction = 0;
	/** 1 arrabbiato (spara). */
	UPROPERTY() uint8 Flags = 0;
	/** PlayerId della nave che inseguono. */
	UPROPERTY() int32 Target = -1;
	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize Vel = FVector::ZeroVector;
};

// (Claude di Simo) LA BATTAGLIA SUL MARE IN RETE (Terra/EyeSeaWar.cpp): la muove chi ospita; chi e' entrato e sta vicino
// allo stesso mare vede le stesse navi (le costruisce da fazione e misura), le salve (Multicast_SeaSalvo) e i buchi (Multicast_SeaHit).
USTRUCT()
struct FEyeNetWarship
{
	GENERATED_BODY()

	/** Cambia quando al suo posto arriva una nave nuova. */
	UPROPERTY() uint8 Gen = 0;
	UPROPERTY() uint8 Side = 0;
	/** Misura * 100. */
	UPROPERTY() uint8 Size = 100;
	/** 1 affonda, 2 non c'e' (ne arriva un'altra). */
	UPROPERTY() uint8 Flags = 0;
	UPROPERTY() int8 Target = -1;
	/** Vita 0..255 (di MaxHP). */
	UPROPERTY() uint8 HP = 255;
	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() float Speed = 0.f;
	UPROPERTY() float SinkTime = 0.f;
};

USTRUCT()
struct FEyeNetSea
{
	GENERATED_BODY()

	UPROPERTY() bool bActive = false;
	UPROPERTY() FVector_NetQuantize Center = FVector::ZeroVector;
	UPROPERTY() TArray<FEyeNetWarship> Ships;
};

// (Claude di Simo) LA GUERRA NEL CIELO IN RETE (Terra/EyeSkyWar.cpp): incrociatori, caccia e navi da sbarco li muove chi
// ospita; chi e' entrato, entro 10 km dal centro della battaglia, li copia. I buchi arrivano con Multicast_SkyHit.
USTRUCT()
struct FEyeNetSkyCap
{
	GENERATED_BODY()
	UPROPERTY() FVector_NetQuantize10 Pos = FVector::ZeroVector;
	UPROPERTY() FRotator Rot = FRotator::ZeroRotator;
	/** 1 precipita, 2 schiantata. */
	UPROPERTY() uint8 Flags = 0;
	UPROPERTY() float SinkT = 0.f;
	/** PlayerId di chi la guida (-1 nessuno). */
	UPROPERTY() int32 Commander = -1;
};

USTRUCT()
struct FEyeNetSkyFighter
{
	GENERATED_BODY()
	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantize Vel = FVector::ZeroVector;
	/** 1 cade, 2 non c'e' (rientra fra un po'). */
	UPROPERTY() uint8 Flags = 0;
	UPROPERTY() int8 Roll = 0;
};

USTRUCT()
struct FEyeNetSkyLander
{
	GENERATED_BODY()
	UPROPERTY() uint8 State = 0;
	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() float Tilt = 0.f;
};

USTRUCT()
struct FEyeNetSky
{
	GENERATED_BODY()
	UPROPERTY() bool bOn = false;
	UPROPERTY() FVector_NetQuantize Center = FVector::ZeroVector;
	UPROPERTY() TArray<FEyeNetSkyCap> Caps;
	UPROPERTY() TArray<FEyeNetSkyFighter> Fighters;
	UPROPERTY() TArray<FEyeNetSkyLander> Landers;
};

// (Claude di Simo) I FRONTI DI TRINCEA IN RETE (Terra/EyeArmy.cpp): chi ospita scrive quelli accesi; chi e' entrato ne accende
// una copia (bandiere, messaggi, assalti) senza soldati suoi: i soldati sono gia' quelli di chi ospita.
USTRUCT()
struct FEyeNetTrench
{
	GENERATED_BODY()
	UPROPERTY() int32 CX = 0;
	UPROPERTY() int32 CY = 0;
	UPROPERTY() uint8 A0 = 0;
	UPROPERTY() uint8 A1 = 3;
	UPROPERTY() int8 Assault = -1;
};

// (Claude di Simo) I BUCHI GIA' FATTI (battaglia sul mare e nel cielo): chi entra li chiede a chi ospita (Server_WarHoles)
// e li riceve tutti insieme (Client_WarHoles). Sys 0 mare (Idx nave, Gen la sua generazione), 1 cielo (Idx incrociatore).
USTRUCT()
struct FEyeNetHole
{
	GENERATED_BODY()
	UPROPERTY() int16 Idx = 0;
	UPROPERTY() uint8 Gen = 0;
	UPROPERTY() uint16 Radius = 0;
	UPROPERTY() FVector_NetQuantize10 Local = FVector::ZeroVector;
};
