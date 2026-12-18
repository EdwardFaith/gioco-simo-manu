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
	/** EyePoseExtra: sulla nave-casa (Pos e Yaw sono nelle coordinate della nave), in plancia... */
	UPROPERTY() uint8 Extra = 0;
	/** La fazione (EyeFaction): 0 Seguaci dell'Occhio, 1 Fedeli, 2 Fnord. */
	UPROPERTY() uint8 Faction = 0;
	/** Il veicolo che guida (nessuno: a piedi). */
	UPROPERTY() TObjectPtr<AActor> Vehicle = nullptr;
};

namespace EyePoseFlags
{
	enum : uint8 { Dead = 1, Crouch = 2, Reload = 4, Aim = 8, Sprint = 16, Torch = 32, Swim = 64 };
}

/** Le fazioni dei giocatori (si sceglie a inizio partita, nel menu). */
namespace EyeFaction
{
	enum : uint8 { Eye = 0, Faithful = 1, Fnord = 2, Count = 3 };
	inline const TCHAR* Name(int32 F)
	{
		switch (F)
		{
		case Faithful: return TEXT("FEDELI");
		case Fnord: return TEXT("FNORD");
		default: return TEXT("SEGUACI DELL'OCCHIO");
		}
	}
	inline FLinearColor Color(int32 F)
	{
		switch (F)
		{
		case Faithful: return FLinearColor(1.f, 0.85f, 0.35f);
		case Fnord: return FLinearColor(0.35f, 1.f, 0.45f);
		default: return FLinearColor(1.f, 0.2f, 0.15f);
		}
	}
}
namespace EyePoseExtra
{
	enum : uint8 { OnShip = 1, Helm = 2, Cannon = 4 };
}

namespace EyeLimb
{
	enum : uint8 { ArmL = 1, ArmR = 2, LegL = 4, LegR = 8, Arms = ArmL | ArmR, Legs = LegL | LegR, Head = 16 };   // Head: la testa staccata (solo da morti)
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

/** La nave-casa in volo: la muove chi la guida (Owner), gli altri la copiano e ci salgono come equipaggio. */
USTRUCT()
struct FEyeNetShip
{
	GENERATED_BODY()

	UPROPERTY() bool bFlying = false;
	/** Cresce a ogni decollo (chi copia stacca i blocchi una volta sola). */
	UPROPERTY() uint8 Launch = 0;
	UPROPERTY() FVector_NetQuantize10 Offset = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	/** Prua su/giu' e rollio (la nave si guida in 3D). */
	UPROPERTY() float Pitch = 0.f;
	UPROPERTY() float Roll = 0.f;
	UPROPERTY() bool bHyper = false;
	UPROPERTY() FVector_NetQuantize Vel = FVector::ZeroVector;
	/** PlayerId di chi la muove (-1: nessuno). */
	UPROPERTY() int32 Owner = -1;
	UPROPERTY() bool bSeated = false;
	/** All'atterraggio: dove si posa (in blocchi). */
	UPROPERTY() FIntVector LandOff = FIntVector::ZeroValue;
	/** Lo scafo (0..100) e se la nave e' un relitto che precipita (o si e' appena schiantata). */
	UPROPERTY() uint8 Hull = 100;
	UPROPERTY() bool bWreck = false;
	/** SISTEMA: il viaggio fra i pianeti (-1 nessuno; 100 l'Occhio), a che punto e quanto dura. */
	UPROPERTY() int16 Warp = -1;
	UPROPERTY() float WarpT = -1.f;
	UPROPERTY() float WarpLen = 2.6f;
};

/** La nave personale di un giocatore (ognuno ha la sua): dove vola e se e' agganciata alla nave-casa (MEGAZORD). */
USTRUCT()
struct FEyeNetWing
{
	GENERATED_BODY()

	/** PlayerId del padrone. */
	UPROPERTY() int32 Owner = -1;
	/** Chiamata (esiste nel mondo). */
	UPROPERTY() bool bOut = false;
	UPROPERTY() FVector_NetQuantize10 Pos = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() float Pitch = 0.f;
	UPROPERTY() float Roll = 0.f;
	UPROPERTY() FVector_NetQuantize Vel = FVector::ZeroVector;
	UPROPERTY() bool bPiloted = false;
	/** -1 libera; 0..3 il posto nel megazord (fianco sinistro, destro, poi i due esterni). */
	UPROPERTY() int8 Dock = -1;
	/** Posata a terra: i suoi blocchi sono nel mondo (la mesh si nasconde). */
	UPROPERTY() bool bLanded = false;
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

/** (Edward) GUERRA CONDIVISA: una base da conquistare che non e' piu' com'era all'inizio (o che si sta conquistando). */
USTRUCT()
struct FEyeNetWarBase
{
	GENERATED_BODY()

	/** La cella della griglia delle basi (EyeTerra::FGenerator::WarCellOf). */
	UPROPERTY() int32 CX = 0;
	UPROPERTY() int32 CY = 0;
	/** Chi la tiene (EyeFaction). */
	UPROPERTY() int8 Owner = 0;
	/** Chi la sta conquistando (-1 nessuno) e quanto (0..100). */
	UPROPERTY() int8 Capper = -1;
	UPROPERTY() uint8 Progress = 0;
	/** Quanti soldati per fazione ci sono vicino alla bandiera (per lo schermo). */
	UPROPERTY() uint8 Count0 = 0;
	UPROPERTY() uint8 Count1 = 0;
	UPROPERTY() uint8 Count2 = 0;
};
