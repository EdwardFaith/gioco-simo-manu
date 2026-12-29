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
	/** (Claude di Simo) che colpo e' e quanto picchia, in centesimi (Terra/EyeImpact). */
	UPROPERTY() uint8 Blow = 0;
	UPROPERTY() uint16 BlowForce = 100;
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
	/** (Claude di Simo) i gusci saltati (EyeLimb, piu' petto e schiena): sotto si vede il corpo rovinato; un altro colpo li' e l'arto si stacca. */
	UPROPERTY() uint8 Bare = 0;
	UPROPERTY() uint8 Health = 100;
	/** EyePoseExtra: sulla nave-casa (Pos e Yaw sono nelle coordinate della nave), in plancia... */
	UPROPERTY() uint8 Extra = 0;
	/** La fazione (EyeFaction): 0 Seguaci dell'Occhio, 1 Fedeli, 2 Fnord. */
	UPROPERTY() uint8 Faction = 0;
	/** (Claude di Simo) come sei vestito: il vestito (EyeOutfits) e il visore (EyeVisors). 255 = non ancora. */
	UPROPERTY() uint8 Outfit = 255;
	UPROPERTY() uint8 Visor = 0;
	/** (Claude di Simo) l'aspetto unico: testa, spalle, schiena, colori, disegno (Net/EyeStyle.h). */
	UPROPERTY() uint32 Style = 0;
	/** (Claude di Simo) la squadra della Conquista (1..4, 0 nessuna) e il suo ultimo richiamo (Terra/EyeSquad.h). */
	UPROPERTY() uint8 Squad = 0;
	UPROPERTY() uint8 PingKind = 0;
	UPROPERTY() uint8 PingN = 0;
	UPROPERTY() FVector_NetQuantize PingAt = FVector::ZeroVector;
	/** (Claude di Manu) i buchi che ha addosso (Net/EyeWounds.cpp): x y z nel corpo, raggio; un byte ognuno. */
	UPROPERTY() TArray<uint32> Holes;
	/** Il veicolo che guida (nessuno: a piedi). */
	UPROPERTY() TObjectPtr<AActor> Vehicle = nullptr;
	/** (Claude di Manu) con OnShip: di chi e' la nave-casa su cui sta (PlayerId). */
	UPROPERTY() int32 ShipOwner = -1;
	/** (Claude di Manu) in che spazio sono le sue coordinate: -1 il mondo a blocchi, altrimenti la sfera di quel pianeta (AEyeTerraSpace::Rebase). */
	UPROPERTY() int8 Space = -1;
	/** (Claude di Manu) la mossa di fazione in corso (0..15: GetFactionMove, 4 rampino, 5 tuffo, 6 salto dello schianto) e 16 = due armi. */
	UPROPERTY() uint8 Move = 0;
	/** Dove e' attaccato il rampino. */
	UPROPERTY() FVector_NetQuantize Hook = FVector::ZeroVector;
};

namespace EyePoseFlags
{
	enum : uint8 { Dead = 1, Crouch = 2, Reload = 4, Aim = 8, Sprint = 16, Torch = 32, Swim = 64, Climbing = 128 };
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
	enum : uint8 { OnShip = 1, Helm = 2, Cannon = 4, Passenger = 8, SeatShift = 4, SeatMask = 48, Airborne = 64, Kicking = 128 };   // (Claude di Simo) Passenger: seduto su un veicolo (Pose.Vehicle), il posto in (Extra & SeatMask) >> SeatShift
}

namespace EyeLimb
{
	enum : uint8 { ArmL = 1, ArmR = 2, LegL = 4, LegR = 8, Arms = ArmL | ArmR, Legs = LegL | LegR, Head = 16, Chest = 32, Back = 64 };   // Head: la testa staccata (solo da morti)
}

/** Uno sparo di un altro giocatore: da dove e fin dove (per i traccianti, la vampata e il suono). */
USTRUCT()
struct FEyeNetShot
{
	GENERATED_BODY()

	/** L'arma; 3 = colpo di piccone, 200 = calcio, 201 = granata lanciata. */
	UPROPERTY() uint8 Gun = 0;
	/** (Claude di Simo) l'arma dell'arsenale in quel posto (-1: quella base): ognuna ha la sua voce. */
	UPROPERTY() int8 Arsenal = -1;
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
/** (Claude di Simo) Un pezzo messo o tolto con l'editor della nave-casa (coordinate della nave; T 0 = tolto), con lo stile del modello. */
USTRUCT()
struct FEyeNetShipEdit
{
	GENERATED_BODY()
	UPROPERTY() int16 X = 0;
	UPROPERTY() int16 Y = 0;
	UPROPERTY() int16 Z = 0;
	UPROPERTY() uint8 T = 0;
	UPROPERTY() uint8 Style = 0;
};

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
	/** (Claude di Simo) lo scudo (0..100): finche' c'e', i colpi non toccano scafo e blocchi. */
	UPROPERTY() uint8 Shield = 100;
	UPROPERTY() bool bWreck = false;
	/** SISTEMA: il viaggio fra i pianeti (-1 nessuno; 100 l'Occhio), a che punto e quanto dura. */
	UPROPERTY() int16 Warp = -1;
	UPROPERTY() float WarpT = -1.f;
	UPROPERTY() float WarpLen = 2.6f;
	// (Claude di Manu) UNA NAVE-CASA PER OGNI GENERALE: tutto quello che serve agli altri per averne la copia, posata o in volo
	/** Quante tappe ha (0: non c'e' ancora). */
	UPROPERTY() uint8 Stage = 0;
	UPROPERTY() uint8 Fac = 0;
	/** Da dove e' decollata (o dove sta posata) e da che parte guarda. Offset si conta da qui. */
	UPROPERTY() FIntVector Origin = FIntVector::ZeroValue;
	UPROPERTY() int8 DirX = 1;
	/** In che spazio vola (come FEyeNetPose::Space). */
	UPROPERTY() int8 Space = -1;
};

/** (Claude di Manu) I BUCHI nella nave-casa di un giocatore mentre vola: un bit per ogni blocco del progetto (1 = manca). */
USTRUCT()
struct FEyeNetShipHoles
{
	GENERATED_BODY()

	UPROPERTY() int32 Owner = -1;
	UPROPERTY() uint8 Seq = 0;
	UPROPERTY() TArray<uint8> Bits;
};

/** (Claude di Manu) I pezzi messi con l'editor nella nave-casa di un giocatore. */
USTRUCT()
struct FEyeNetShipDesign
{
	GENERATED_BODY()

	UPROPERTY() int32 Owner = -1;
	UPROPERTY() TArray<FEyeNetShipEdit> Pieces;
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
	/** (Claude di Manu) la fazione del padrone (il modello) e in che spazio vola (come FEyeNetPose::Space). */
	UPROPERTY() uint8 Fac = 0;
	UPROPERTY() int8 Space = -1;
	/** (Claude di Simo) scafo e scudo della navetta (0..100). */
	UPROPERTY() uint8 Hull = 100;
	UPROPERTY() uint8 Shield = 100;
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
	/** (Claude di Simo) e a ogni colpo del tasto destro (bombe di profondita', siluri che inseguono). */
	UPROPERTY() uint8 Shots2 = 0;
};

/**
 * (Manu) LA GUERRA GALATTICA (Terra/EyeConquest, Terra/EyeWar): un PUNTO conteso, che si sta conquistando o dove si combatte.
 * Point = l'indice del punto nella lista di tutti i punti della galassia (EyeConquest::Layout).
 */
USTRUCT()
struct FEyeNetFront
{
	GENERATED_BODY()

	UPROPERTY() uint16 Point = 0;
	/** Chi lo sta conquistando (-1 nessuno; 0..2 fazioni, 3 predoni) e quanto (0..100). */
	UPROPERTY() int8 Capper = -1;
	UPROPERTY() uint8 Progress = 0;
	/** (Claude di Simo) guerra infinita, terzo momento: quanti secondi bisogna ancora resistere (0 = non ancora). */
	UPROPERTY() uint8 Hold = 0;
	/** (Claude di Manu) Il cantiere degli operai: di chi (-1 nessuno ci lavora) e quanto e' alto (0..100). */
	UPROPERTY() int8 Builder = -1;
	UPROPERTY() uint8 Build = 0;
	/** Quanti ci sono dentro il rettangolo, per parte (lo schermo). */
	UPROPERTY() uint8 Count0 = 0;
	UPROPERTY() uint8 Count1 = 0;
	UPROPERTY() uint8 Count2 = 0;
	UPROPERTY() uint8 Count3 = 0;
};

/** (Claude di Simo) LA BATTAGLIA A TEMPO di una citta' intera: chi fa piu' punti entro la fine prende la citta'. */
USTRUCT()
struct FEyeNetCityRound
{
	GENERATED_BODY()

	UPROPERTY() int16 City = -1;
	/** Secondi alla fine (sotto zero: la pausa dopo la battaglia, poi si toglie). */
	UPROPERTY() float Left = 0.f;
	UPROPERTY() int32 Score0 = 0;
	UPROPERTY() int32 Score1 = 0;
	UPROPERTY() int32 Score2 = 0;
	UPROPERTY() int32 Score3 = 0;
	/** Chi ha vinto l'ultima (255 nessuno ancora). */
	UPROPERTY() uint8 Winner = 255;
	/** (Claude di Manu) L'ASSEDIO A FASI (Terra/EyeRisiko.cpp): chi attacca, la fase (1 generatori, 2 scudo, 3 caserme, 4 bandiera), la bandiera 0..100. */
	UPROPERTY() uint8 Attacker = 255;
	UPROPERTY() uint8 Phase = 0;
	UPROPERTY() uint8 Flag = 0;

	int32& Score(int32 S) { return S == 0 ? Score0 : (S == 1 ? Score1 : (S == 2 ? Score2 : Score3)); }
	int32 GetScore(int32 S) const { return S == 0 ? Score0 : (S == 1 ? Score1 : (S == 2 ? Score2 : Score3)); }
};

/** (Manu) Un'OFFENSIVA in viaggio: una fazione manda truppe e carri contro una citta' (arrivano a Arrive, orologio della guerra). */
USTRUCT()
struct FEyeNetOffensive
{
	GENERATED_BODY()

	UPROPERTY() uint8 Faction = 0;
	UPROPERTY() uint16 City = 0;
	UPROPERTY() uint16 Troops = 0;
	UPROPERTY() float Arrive = 0.f;
	/** L'hanno ordinata i generali (i giocatori) dalla mappa della guerra. */
	UPROPERTY() bool bOrdered = false;
};

/** (Claude di Manu) UN GENERALE IA: un "giocatore" del computer con la sua flotta. 60 per fazione (Id/60 = la fazione).
 *  Sono numeri sulla mappa della guerra (li muove chi ospita); dove si combatte davvero diventano navi vere (al massimo 6). */
USTRUCT()
struct FEyeNetGeneral
{
	GENERATED_BODY()

	/** La citta' dove sta (o da cui e' partito). */
	UPROPERTY() int16 City = -1;
	/** Dove va (-1: e' fermo). */
	UPROPERTY() int16 To = -1;
	/** Il viaggio 0..100. */
	UPROPERTY() uint8 Travel = 0;
	/** La flotta 0..100 (0: sconfitto, si rifa' nella capitale). */
	UPROPERTY() uint8 Fleet = 100;
	/** Le vittorie. */
	UPROPERTY() uint16 Wins = 0;
};

/** (Claude di Manu) L'ultimo lancio di dadi di una battaglia calcolata (la mappa della guerra lo mostra). */
USTRUCT()
struct FEyeNetDice
{
	GENERATED_BODY()

	UPROPERTY() int16 City = -1;
	UPROPERTY() uint8 Att = 0;
	UPROPERTY() uint8 Def = 0;
	UPROPERTY() TArray<uint8> A;
	UPROPERTY() TArray<uint8> D;
};

/** (Claude di Manu) UN LUOGO DELLA CONQUISTA (Terra/EyePosts.cpp): avamposto (Kind 1) o torre (2), di chi e' (255 nessuno), chi lo sta prendendo. */
USTRUCT()
struct FEyeNetPost
{
	GENERATED_BODY()

	UPROPERTY() int64 Id = 0;
	UPROPERTY() int16 City = -1;
	UPROPERTY() uint8 Kind = 0;
	UPROPERTY() uint8 Owner = 255;
	UPROPERTY() uint8 Capper = 255;
	UPROPERTY() uint8 Progress = 0;
	/** (Claude di Simo) gli obiettivi dei pianeti: i comandi gia' accesi da Capper (tre bit). */
	UPROPERTY() uint8 Lit = 0;
};

/** (Claude di Simo) UNA LUNA CADUTA (Terra/EyeMoons.cpp): quale, e dove (voxel dal centro del suo pianeta). */
USTRUCT()
struct FEyeNetImpact
{
	GENERATED_BODY()

	UPROPERTY() int16 Body = -1;
	UPROPERTY() int32 X = 0;
	UPROPERTY() int32 Y = 0;
};

/** (Claude di Simo) La luna che sta cadendo adesso (Body -1: nessuna): dove, di chi e', da quando (orologio della guerra). */
USTRUCT()
struct FEyeNetMoonFall
{
	GENERATED_BODY()

	UPROPERTY() int16 Body = -1;
	UPROPERTY() uint8 Side = 3;
	UPROPERTY() int32 X = 0;
	UPROPERTY() int32 Y = 0;
	UPROPERTY() float Start = 0.f;
	/** Quanto dura (0: la durata normale; quelle lanciate dai nemici danno piu' preavviso). */
	UPROPERTY() float Length = 0.f;
};

/** (Claude di Simo) il migliore di una fazione alla fine dell'allerta (Terra/EyeFrontPodium). */
USTRUCT()
struct FEyeNetBest
{
	GENERATED_BODY()

	UPROPERTY() FString Name;
	UPROPERTY() int32 Points = 0;
	UPROPERTY() uint8 Kind = 1;
	UPROPERTY() bool bBot = true;
};

/** (Claude di Simo) LA CONQUISTA MULTIGIOCATORE (Terra/EyeFrontline.h): il fronte di adesso e l'allerta. */
USTRUCT()
struct FEyeNetFrontline
{
	GENERATED_BODY()

	/** La citta' del fronte (-1: non si gioca la Conquista). */
	UPROPERTY() int16 City = -1;
	/** 0 guerra, 1 allerta, 2 pausa prima del fronte nuovo; e quanto manca (secondi). */
	UPROPERTY() uint8 Stage = 0;
	UPROPERTY() float Left = 0.f;
	/** Chi ha vinto l'ultima allerta (255 nessuno). */
	UPROPERTY() uint8 Winner = 255;
	UPROPERTY() int32 Round = 0;
	/** Punti tenuti durante l'allerta, e allerte vinte, per fazione. */
	UPROPERTY() int32 Score0 = 0;
	UPROPERTY() int32 Score1 = 0;
	UPROPERTY() int32 Score2 = 0;
	UPROPERTY() int32 Win0 = 0;
	UPROPERTY() int32 Win1 = 0;
	UPROPERTY() int32 Win2 = 0;
	/** (Claude di Manu) il corridoio: quante trincee ha preso ogni fazione (0..3), e a che punto e' la prossima (sotto zero: sta perdendo l'ultima). */
	UPROPERTY() uint8 Line0 = 0;
	UPROPERTY() uint8 Line1 = 0;
	UPROPERTY() uint8 Line2 = 0;
	UPROPERTY() int16 LineP0 = 0;
	UPROPERTY() int16 LineP1 = 0;
	UPROPERTY() int16 LineP2 = 0;
	/** (Claude di Manu) LA FINE DELLA GUERRA (Terra/EyeWarEnd.cpp): la sorte di ogni fazione (0 in guerra, 1 un solo pianeta, 2 sconfitta), quanti
	 *  pianeti ha avuto al massimo, le guerre vinte; di chi era la citta' del fronte quando e' cominciato; la guerra che si combatte, chi l'ha vinta. */
	UPROPERTY() uint8 Fate0 = 0;
	UPROPERTY() uint8 Fate1 = 0;
	UPROPERTY() uint8 Fate2 = 0;
	UPROPERTY() uint8 Peak0 = 0;
	UPROPERTY() uint8 Peak1 = 0;
	UPROPERTY() uint8 Peak2 = 0;
	UPROPERTY() uint8 Held = 3;
	UPROPERTY() uint8 WarWinner = 255;
	UPROPERTY() int32 WarNo = 1;
	UPROPERTY() int32 Wars0 = 0;
	UPROPERTY() int32 Wars1 = 0;
	UPROPERTY() int32 Wars2 = 0;
	UPROPERTY() float WarBorn = 0.f;
	UPROPERTY() float WarTime = 0.f;
	/** (Claude di Manu) quando scende da solo l'incrociatore di chi non ha scelto dove (orologio della guerra). */
	UPROPERTY() float Land0 = 0.f;
	UPROPERTY() float Land1 = 0.f;
	UPROPERTY() float Land2 = 0.f;
	/** L'evento in corso (EyeFrontline::EEvent), su che punto, dove, quanto manca; quanti ne sono finiti e chi ha vinto l'ultimo (255 nessuno). */
	UPROPERTY() uint8 Event = 0;
	UPROPERTY() uint8 EventKind = 0;
	UPROPERTY() int16 EventPoint = -1;
	UPROPERTY() FVector_NetQuantize EventAt = FVector::ZeroVector;
	UPROPERTY() float EventLeft = 0.f;
	UPROPERTY() uint8 EventN = 0;
	UPROPERTY() uint8 EventWinner = 255;
	/** La svolta (Terra/EyeFrontTurn.cpp): quanto e' piena la barra di chi perde (0..100); di chi e' quella in corso (255 nessuno), dove, quanto manca. */
	UPROPERTY() uint8 Turn0 = 0;
	UPROPERTY() uint8 Turn1 = 0;
	UPROPERTY() uint8 Turn2 = 0;
	UPROPERTY() uint8 TurnSide = 255;
	UPROPERTY() int16 TurnPoint = -1;
	UPROPERTY() FVector_NetQuantize TurnAt = FVector::ZeroVector;
	UPROPERTY() float TurnLeft = 0.f;
	/** I migliori delle tre fazioni, alla fine. */
	UPROPERTY() FEyeNetBest Best0;
	UPROPERTY() FEyeNetBest Best1;
	UPROPERTY() FEyeNetBest Best2;
};

/** (Manu) Lo stato della guerra galattica: lo decide chi ospita, tutti lo copiano. */
/** (Claude delle costruzioni) UNA CARICA SU UN GENERATORE (Terra/EyeSabotage.h): scoppia quando Left arriva a zero, se chi difende non la toglie prima. */
USTRUCT()
struct FEyeNetSabotage
{
	GENERATED_BODY()

	/** Citta' | AEyeWar::CoreBit, oppure punto | AEyeWar::HeartBit. */
	UPROPERTY() int32 Id = -1;
	UPROPERTY() uint8 Side = 0;
	/** Secondi allo scoppio. */
	UPROPERTY() uint8 Left = 20;
	/** Un difensore ci sta mettendo le mani. */
	UPROPERTY() bool bPulled = false;
	UPROPERTY() FVector_NetQuantize At = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal N = FVector::UpVector;
	// solo chi ospita (bLive: piantata in questa partita, non riletta da un salvataggio)
	float Fuse = 0.f, Pull = 0.f;
	bool bLive = false;
};

/** (Claude delle costruzioni) Il costruttore di una fazione al lavoro in un posto (Terra/EyeBuildSite): la gru, il coro, la larva. */
USTRUCT()
struct FEyeNetRig
{
	GENERATED_BODY()

	/** Il punto della caserma, oppure citta' | AEyeWar::CoreBit. */
	UPROPERTY() int32 Place = -1;
	UPROPERTY() uint8 Side = 0;
	/** I pezzi rotti (un bit ciascuno). */
	UPROPERTY() uint16 Gone = 0;
	/** Ha finito, se ne sta andando. */
	UPROPERTY() bool bAway = false;
	/** Quando e' arrivato (FEyeNetConquest::Clock): da qui ogni computer sa dov'e' e cosa fa. */
	UPROPERTY() float Born = 0.f;
	/** Dove puo' muoversi, misurato da chi ospita (il mondo degli altri puo' non essere ancora caricato): 0 non ancora, 1 tutto il giro, 2 solo un arco. */
	UPROPERTY() uint8 Way = 0;
	UPROPERTY() float ArcFrom = 0.f;
	UPROPERTY() float ArcLen = 0.f;
	/** I posti dei cantori: dove nel giro e quanto in fuori (-1: dall'alto). */
	UPROPERTY() TArray<FVector2f> Spots;
	bool bLive = false;      // solo chi ospita: arrivato in questa partita, non riletto da un salvataggio
};

/** (Claude di Manu) L'INCROCIATORE A TERRA: la casa base di una fazione su un pianeta (Terra/EyeCruiserBase.cpp). */
USTRUCT()
struct FEyeNetBase
{
	GENERATED_BODY()

	/** Di chi e'; 0 il primo su questo pianeta, 1 il secondo; 0 scende, 1 a terra, 2 abbattuto. */
	UPROPERTY() uint8 Side = 0;
	UPROPERTY() uint8 Slot = 0;
	UPROPERTY() uint8 State = 0;
	/** La citta' che assedia, il campo davanti alla prua, da quando (orologio della guerra). */
	UPROPERTY() int16 City = -1;
	UPROPERTY() FVector_NetQuantize At = FVector::ZeroVector;
	UPROPERTY() float Born = 0.f;
	/** Il suo corridoio, sui pianeti dove non c'e' il fronte: trincee prese e a che punto e' la prossima. */
	UPROPERTY() uint8 Lines = 0;
	UPROPERTY() int16 LineP = 0;
	/** Stato 3: IN VOLO, la guida Pilot (Terra/EyeCruiserDrive.cpp). Dov'e' lo scafo e dove guarda; bHop: si posa da li', non dall'orbita. */
	UPROPERTY() int32 Pilot = -1;
	UPROPERTY() FVector_NetQuantize Fly = FVector::ZeroVector;
	UPROPERTY() float Yaw = 0.f;
	UPROPERTY() uint8 bHop = 0;
};

/** (Claude di Manu) UN ANGELO ANTICO (Terra/EyeAncients.cpp): di nessuna fazione, tre per pianeta, nelle rovine. */
USTRUCT()
struct FEyeNetAncient
{
	GENERATED_BODY()

	/** Pianeta * 3 + quale; chi l'ha abbattuto (0..2); quando torna (orologio della guerra). */
	UPROPERTY() int16 Id = -1;
	UPROPERTY() uint8 By = 255;
	UPROPERTY() float Back = 0.f;
};

/** (Claude di Manu) UN CONVOGLIO (Terra/EyeConvoy.cpp): le risorse di una fazione in viaggio dalla casa base alla trincea piu' avanzata. */
USTRUCT()
struct FEyeNetConvoy
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;
	/** Di chi e'; 0 in viaggio, 1 arrivato, 2 distrutto (By: da chi, 0..2 fazioni, 3 predoni). */
	UPROPERTY() uint8 Side = 0;
	UPROPERTY() uint8 State = 0;
	UPROPERTY() uint8 By = 255;
	/** La citta', la trincea (0..2) dove va, le risorse che porta, quanto ne resta e quanta strada ha fatto (0..100). */
	UPROPERTY() int16 City = -1;
	UPROPERTY() uint8 Line = 0;
	UPROPERTY() int16 Cargo = 0;
	UPROPERTY() uint8 Left = 100;
	UPROPERTY() uint8 Way = 0;
	UPROPERTY() FVector_NetQuantize At = FVector::ZeroVector;
	UPROPERTY() float Born = 0.f;
	UPROPERTY() float End = 0.f;
};

USTRUCT()
struct FEyeNetConquest
{
	GENERATED_BODY()

	/** Chi tiene ogni punto della galassia (0..2 fazioni, 3 predoni/nessuno). Vuoto: la guerra non e' ancora partita. */
	UPROPERTY() TArray<uint8> Owners;
	/** Le truppe di ogni parte in ogni citta' (citta' * 4 + parte). */
	UPROPERTY() TArray<uint16> Garrison;
	/** I punti contesi adesso. */
	UPROPERTY() TArray<FEyeNetFront> Fronts;
	/** Le offensive in viaggio. */
	UPROPERTY() TArray<FEyeNetOffensive> Offensives;
	/** Le truppe di riserva di ogni fazione (3): da qui partono offensive e rinforzi. */
	UPROPERTY() TArray<int32> Reserve;
	/** La citta' che i generali di ogni fazione hanno ordinato di attaccare (-1 nessuna). */
	UPROPERTY() TArray<int16> Order;
	/** L'orologio della guerra (secondi). */
	UPROPERTY() float Clock = 0.f;
	/** Chi ha conquistato tutta la galassia (255 nessuno). */
	UPROPERTY() uint8 Winner = 255;
	/** (Claude di Simo) le battaglie a tempo delle citta' dove si combatte davvero. */
	UPROPERTY() TArray<FEyeNetCityRound> Rounds;
	/** (Manu) LE CASERME: la vita della caserma di ogni punto, 0..100 (0 = distrutta). Il cantiere (chi la rifa' e quanto)
	 *  e' nel suo FEyeNetFront: Capper = chi costruisce, Progress = quanto, CountN = gli operai di ogni parte. */
	UPROPERTY() TArray<uint8> Barracks;
	/** (Claude di Manu) LA CARICA DELLO SCUDO di ogni caserma: 1..100 acceso, 0 giu', 101..199 giu' e gli operai lo ricaricano.
	 *  Non c'e' piu' un generatore da rompere: cade quando la caserma cambia padrone, o se un colosso nemico arriva vicino. */
	UPROPERTY() TArray<uint8> Generators;
	/** (Claude di Manu, per Simo) IL CUORE di ogni caserma: 1..100 la sua vita, 0 rotto, 101..199 rotto e in riparazione. */
	UPROPERTY() TArray<uint8> Hearts;
	/** (Claude di Manu) IL NUCLEO di ogni CITTA' (Terra/EyeCityShield.h): 1..100 la sua vita (scudo della citta' acceso), 0 rotto, 101..199 gli operai lo rifanno. */
	UPROPERTY() TArray<uint8> Cores;
	/** (Claude delle costruzioni) le cariche piantate sui generatori. */
	UPROPERTY() TArray<FEyeNetSabotage> Sabotages;
	/** I costruttori al lavoro (Terra/EyeBuildSite). */
	UPROPERTY() TArray<FEyeNetRig> Rigs;
	/** (Claude di Manu) gli incrociatori a terra, le case base; e gli angeli antichi abbattuti. */
	UPROPERTY() TArray<FEyeNetBase> Bases;
	UPROPERTY() TArray<FEyeNetAncient> Ancients;
	/** (Claude di Manu) i convogli in viaggio; il magazzino di ogni fazione (3) e quando parte il prossimo (orologio della guerra, 0 = non puo' partire). */
	UPROPERTY() TArray<FEyeNetConvoy> Convoys;
	UPROPERTY() TArray<int32> Store;
	UPROPERTY() TArray<float> NextConvoy;
	/** (Claude di Manu) LA CONTRAEREA di ogni caserma, 0..100 (0 = distrutta o non c'e': le citta' di sbarco ne hanno una sola).
	 *  Spara a tutto cio' che vola dei nemici di chi la tiene: navi, capsule, cannoniere, incrociatori. */
	UPROPERTY() TArray<uint8> Flaks;
	/** (Claude di Manu) I GENERALI IA: 60 per fazione (Terra/EyeAdmirals.cpp). */
	UPROPERTY() TArray<FEyeNetGeneral> AiGenerals;
	/** (Claude di Manu) LA STORIA: quando e' stata salvata l'ultima volta (secondi Unix). In due vince la piu' recente. */
	UPROPERTY() int64 Story = 0;
	// (Claude di Manu) LA CONQUISTA A TURNI (Terra/EyeRisiko.cpp)
	/** Il turno e quando finisce (orologio della guerra). */
	UPROPERTY() int32 Turn = 0;
	UPROPERTY() float TurnEnd = 0.f;
	/** Le risorse di guerra di ogni fazione (3) e gli attacchi gia' fatti in questo turno. */
	UPROPERTY() TArray<int32> Goods;
	UPROPERTY() TArray<uint8> Attacks;
	/** I bonus (bit 0..15, EyeConquest::EBonus) e i poteri dei pianeti interi (dal bit 16) di ogni fazione. */
	UPROPERTY() TArray<int32> Perks;
	/** Ogni citta': accerchiata (1) e il livello delle mura (0..3). */
	UPROPERTY() TArray<uint8> Cut;
	UPROPERTY() TArray<uint8> Walls;
	UPROPERTY() TArray<FEyeNetDice> Dice;
	/** Gli avamposti e le torri conquistati o contesi (Terra/EyePosts.cpp). */
	UPROPERTY() TArray<FEyeNetPost> Posts;
	/** (Claude di Simo) Le lune cadute e quella che sta cadendo (Terra/EyeMoons.cpp). */
	UPROPERTY() TArray<FEyeNetImpact> Impacts;
	UPROPERTY() FEyeNetMoonFall Fall;
	/** Lo sbarco nemico su una luna dei giocatori (X, Y non servono). */
	UPROPERTY() FEyeNetMoonFall Raid;
};
