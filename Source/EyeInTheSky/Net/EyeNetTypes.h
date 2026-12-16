// EYE IN THE SKY - RETE: i pacchetti che i giocatori si scambiano.
//
// Chi comanda cosa (una cosa sola e' "vera", gli altri la copiano):
//  - il proprio corpo, la vita, braccia e gambe: il computer di chi gioca;
//  - i nemici e gli abitanti: chi ospita la partita (il server);
//  - i blocchi: chi li rompe li rompe subito da se', poi lo dice a tutti;
//  - un veicolo: chi lo guida (fermo: il server).
// Un danno fatto a una cosa che non e' "tua" viene spedito a chi la comanda.
#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "EyeNetTypes.generated.h"

/** Un colpo spedito a chi comanda il bersaglio. */
USTRUCT()
struct FEyeNetHit
{
	GENERATED_BODY()

	/** 0 colpo, 1 calcio, 2 esecuzione, 3 recluta, 4 hackera (Amount secondi), 5 rallenta (Amount secondi), 6 aspetta/seguimi */
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() float Damage = 0.f;
	UPROPERTY() FVector_NetQuantize Point = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal Dir = FVector::ForwardVector;
	/** Il pezzo del nemico colpito (-1: nessuno, colpo "ad area"). */
	UPROPERTY() int32 Part = -1;
	/** Vero: colpo puntuale (ha un punto d'impatto); falso: esplosione o generico. */
	UPROPERTY() bool bPoint = false;
	UPROPERTY() TObjectPtr<AActor> Causer = nullptr;
};

/** Dove sta e cosa fa un giocatore (20 volte al secondo). */
USTRUCT()
struct FEyeNetPose
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize10 Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() float Pitch = 0.f;
	/** L'arma in mano (0 rivoltella, 1 pompa, 2 mitra, 3 piccone, 4 precisione). */
	UPROPERTY() uint8 Gun = 1;
	/** EyePoseFlags */
	UPROPERTY() uint8 Flags = 0;
	/** Braccia e gambe perse: 1 braccio sx, 2 braccio dx, 4 gamba sx, 8 gamba dx. */
	UPROPERTY() uint8 Lost = 0;
	UPROPERTY() uint8 Health = 100;
	/** Il veicolo che guida (nessuno: a piedi). */
	UPROPERTY() TObjectPtr<AActor> Vehicle = nullptr;
};

namespace EyePoseFlags
{
	enum : uint8 { Dead = 1, Crouch = 2, Reload = 4, Aim = 8, Sprint = 16, Torch = 32, Swim = 64 };
}

namespace EyeLimb
{
	enum : uint8 { ArmL = 1, ArmR = 2, LegL = 4, LegR = 8, Arms = ArmL | ArmR, Legs = LegL | LegR };
}

/** Uno sparo di un altro giocatore: da dove e fin dove (per i traccianti, la vampata e il suono). */
USTRUCT()
struct FEyeNetShot
{
	GENERATED_BODY()

	/** L'arma; 3 = colpo di piccone, 200 = calcio, 201 = granata lanciata. */
	UPROPERTY() uint8 Gun = 0;
	UPROPERTY() FVector_NetQuantize Muzzle = FVector::ZeroVector;
	UPROPERTY() TArray<FVector_NetQuantize> Ends;
};

/** Lo stato di un nemico, come lo vede chi non lo comanda. */
USTRUCT()
struct FEyeNetEnemy
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	/** 1 morto, 2 a terra, 4 striscia, 8 si arrampica, 16 in allerta, 32/64 il raggio dei celesti (fase) */
	UPROPERTY() uint8 Flags = 0;
	/** Sta attaccando (colpo di mannaia, salto): si alza quando parte un attacco. */
	UPROPERTY() uint8 Attack = 0;
	UPROPERTY() FVector_NetQuantize BeamAim = FVector::ZeroVector;
};

/** Lo stato di un veicolo, come lo vede chi non lo guida. */
USTRUCT()
struct FEyeNetVehicle
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() float Pitch = 0.f;
	UPROPERTY() float Roll = 0.f;
	UPROPERTY() float Speed = 0.f;
	UPROPERTY() float Steer = 0.f;
	UPROPERTY() float TurretYaw = 0.f;
	/** Cresce a ogni colpo di cannone (gli altri sentono e vedono lo sparo). */
	UPROPERTY() uint8 Shots = 0;
};
