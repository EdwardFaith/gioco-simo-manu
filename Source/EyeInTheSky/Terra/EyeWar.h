// EYE IN THE SKY - LA GUERRA GALATTICA (prima Claude di Edward: le basi tipo PlanetSide; rifatta da Claude di Manu).
//
// Tre fazioni si contendono i 15 pianeti del sistema dell'Occhio, CITTA' PER CITTA' (Terra/EyeConquest: le citta',
// i loro punti). Questo attore e' IL COMANDO SUPREMO della guerra:
//  - chi ospita (o chi gioca da solo) fa andare la guerra di tutta la galassia: le RISERVE di ogni fazione crescono
//    coi punti che tiene (piu' basi = piu' truppe), le fazioni lanciano OFFENSIVE contro le citta' (prima vicino a
//    casa, poi colonizzano gli altri pianeti), le truppe arrivano nelle citta' e combattono. Dove non c'e' nessun
//    giocatore la battaglia e' calcolata; dove c'e' un giocatore diventa VERA (Terra/EyeHorde: la folla).
//  - CONQUISTA: attorno alla bandiera di un punto conta chi c'e' (soldati, carri, giocatori). Prendi tutti i punti
//    = la citta' e' tua (il governo e le tue armate restano li'); tutte le citta' = il pianeta e' tuo.
//  - su tutti i computer: le bandiere dei punti, le notizie ("FORTEZZA CORVI CADE"), i PUNTI COMANDO del generale e
//    gli ordini (Terra/EyeGeneral.cpp), quello che lo schermo mostra (Terra/EyeWarHUD.cpp).
// Lo stato e' in AEyeNetState::Conquest (replicato). Chi ospita lo salva in Saved/EyeGuerra.sav.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeConquest.h"
#include "EyeWar.generated.h"

class AEyeTerraDirector;
class AEyeSurvivor;
class UStaticMeshComponent;
class UEyeBlockMesh;
class UEyeMesh;
struct FEyeNetConquest;
struct FEyeNetBase;
struct FEyeNetFront;
namespace EyeCityShield { struct FDome; }

/** Quello che lo schermo mostra della citta' dove sei. */
struct FEyeWarHudPoint
{
	TCHAR Letter = TEXT('A');
	FString Name;
	int32 Owner = 3;
	int32 Capper = -1;
	float Progress = 0.f;
	float Dist = 0.f;
	EyeConquest::EPointKind Kind = EyeConquest::EPointKind::District;
	FVector Top = FVector::ZeroVector;
	int32 Count[4] = { 0, 0, 0, 0 };
	// (Manu) la caserma: vita (0 = distrutta), il cantiere (chi la rifa' e quanto), dove sta
	int32 HP = 100;
	int32 Builder = -1;
	float Build = 0.f;
	FVector Barracks = FVector::ZeroVector;
	// (Claude di Manu) il generatore dello scudo: vita (0 = spento), la riparazione degli operai, dove sta
	int32 Gen = 100;
	int32 GenRepair = 0;
};

struct FEyeWarHud
{
	int32 City = -1;
	FString Name;
	FString Planet;
	int32 Owner = -1;        // -1 contesa
	int32 Governor = 3;
	int32 Troops[4] = { 0, 0, 0, 0 };     // le truppe nella citta' (tutte)
	int32 Alive[4] = { 0, 0, 0, 0 };      // quelle in campo adesso (la folla)
	TArray<FEyeWarHudPoint> Points;
	/** La prossima offensiva in arrivo: chi e fra quanti secondi (-1 nessuna). */
	int32 NextFaction = -1;
	float NextIn = 0.f;
	int32 NextTroops = 0;
	bool bBattle = false;
	// (Claude di Simo) la battaglia a tempo della citta' intera
	bool bRound = false;
	float RoundLeft = 0.f;
	int32 Score[4] = { 0, 0, 0, 0 };
	int32 RoundWinner = 3;
	// (Claude di Manu) l'assedio a fasi e la citta'
	int32 Attacker = -1;
	int32 Phase = 0, PhaseDone = 0, PhaseTotal = 0;
	int32 Flag = 0;
	bool bCut = false;
	int32 Walls = 0;
	EyeConquest::EBonus Bonus = EyeConquest::EBonus::None;
	// (Claude di Manu) i generali IA in citta' (e quelli in arrivo) di ogni fazione
	int32 Generals[4] = { 0, 0, 0, 0 };
	int32 GeneralsComing[4] = { 0, 0, 0, 0 };
};

/** (Claude di Manu) L'assalto visto da chi attacca: la fase e i bersagli di adesso, dal piu' vicino (Terra/EyeSiegeGuide.cpp). */
struct FEyeSiegeView
{
	struct FAim
	{
		FVector Ground = FVector::ZeroVector;
		float Dist = 0.f, Radius = 0.f;
		int32 HP = 0;            // quanto l'hai gia' conquistata
		int32 Point = -1;
		bool bShield = false;    // ha lo scudo: da fuori non si colpisce, si entra a piedi
		FString Name;
	};
	int32 City = -1, Phase = 0, Done = 0, Total = 0, Flag = 0;
	int32 Us = 0, Them = 0;  // chi c'e' nel rettangolo del bersaglio piu' vicino
	int32 Other = -1;        // la stanno assediando altri
	float Left = -1.f;       // quanto manca (-1 = l'assedio non e' cominciato)
	bool bInside = false;
	TArray<FAim> Aims;
};

namespace EyeGeneral
{
	/** Gli ordini del generale (F1-F4 e la ruota, BLOC MAIUSC) e le chiamate di supporto. */
	enum EOrder : uint8
	{
		Follow = 0,      // F1: le squadre vicine ti seguono
		Attack,          // F2: attaccano dove guardi
		Hold,            // F3: tengono la posizione qui
		Free,            // F4: tornano a combattere da sole
		Reinforce,       // rinforzi: due squadre arrivano dal cielo vicino a te
		Tanks,           // due carri armati
		Barrage,         // bombardamento orbitale dove guardi
		Gunship,         // la cannoniera mitraglia la linea dove guardi
		Assault,         // ordina l'ASSALTO alla citta' dove sei (offensiva della tua fazione)
		Workers,         // (Manu) F7: gli OPERAI scendono in capsula e rifanno quello che scegli (Terra/EyeWorkers.cpp)
		Cruiser,         // (Manu) chiama l'INCROCIATORE della tua fazione sopra la citta' (uno ogni 20 minuti, se ne tieni piu' di meta')
		Call,            // (Manu) LA CHIAMATA DELLA FAZIONE: Seguaci = sciame di ragni, Fedeli = angeli col laser, Fnord = i morti risorgono
		Offensive,       // dalla mappa: offensiva su una citta' (Arg)
		// (Claude di Manu) il turno, dalla mappa (Arg = la citta', Terra/EyeRisiko.cpp)
		PlaceMen,        // mette 50 armate della riserva in una citta' vostra
		Walls,           // alza le mura
		Guns,            // rimette a nuovo torrette e generatori
		Stock,           // risorse: bottino o spesa (Arg)
		Hire,            // assolda l'avamposto dove sei
		MoonGo,          // (Claude di Simo) la luna Arg cade sul suo pianeta nel punto At (voxel dal centro), o lo corregge mentre cade
		BaseFly, BaseLand, BaseBack,   // (Claude di Manu) la casa base si guida: sale, si posa li' (At), torna dov'era (Arg = citta' * 2 + quale)
		BaseDown,        // (Claude di Manu) da chi e' entrato: l'incrociatore a terra che vede lui e' abbattuto (Arg = citta' * 2 + quale)
		Num
	};
	/** Gli ordini dei tasti e della ruota (tutti tranne l'offensiva dalla mappa). */
	constexpr int32 WheelOrders = (int32)Offensive;
	/** Quanto costa in punti comando. */
	EYEINTHESKY_API float Cost(uint8 Order);
	/** (Claude di Manu) E in risorse di guerra della fazione (coi bonus: fabbrica, hangar). */
	EYEINTHESKY_API int32 GoodsCost(const UObject* Ctx, uint8 Order, int32 Faction);
	EYEINTHESKY_API const TCHAR* Name(uint8 Order);
	/** (Manu) il nome della chiamata della fazione (per la ruota). */
	EYEINTHESKY_API const TCHAR* CallName(int32 Faction);
	/** (Manu) gli ordini che si danno su un punto scelto (clic sinistro dopo la ruota). */
	inline bool NeedsPlace(uint8 O) { return O == Attack || O == Reinforce || O == Tanks || O == Barrage || O == Gunship || O == Assault || O == Cruiser || O == Call; }
}

UCLASS()
class EYEINTHESKY_API AEyeWar : public AActor
{
	GENERATED_BODY()

public:
	AEyeWar();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Dal regista, su tutti i computer: crea la guerra la prima volta. */
	static void UpdateAll(AEyeTerraDirector* D, AEyeSurvivor* LocalPlayer, float Dt);
	static AEyeWar* Get(const UObject* Ctx);

	// --- per lo schermo ---
	/** La citta' dove sei (o vicina, entro la battaglia): falso se non sei in nessuna. */
	bool GetHud(const FVector& At, FEyeWarHud& Out) const;
	/** I punti comando del generale di questo computer (0..MaxCP). */
	float GetCP() const { return CP; }
	float GetMaxCP() const;
	/** Quanto ricarica al secondo (piu' punti tiene la tua fazione, piu' veloce). */
	float GetCPRate() const;
	bool IsWheelOpen() const { return bWheel; }
	int32 GetWheelPick() const { return WheelPick; }
	/** (Manu) l'ordine che aspetta il punto (clic sinistro), -1 se nessuno, e dove cade adesso. */
	int32 GetAimOrder() const { return AimOrder; }
	FVector GetAimAt() const { return AimAt; }
	/** (Manu) l'assalto aspetta la citta' sulla mappa. */
	bool IsPickingAssault() const { return bPickAssault; }
	void StopPickingAssault() { bPickAssault = false; }
	/** Si sta scegliendo il punto di un ordine: EyeSurvivor non spara col clic. */
	static bool IsGeneralAiming(const UObject* Ctx);
	/** Le tue squadre (quelle che seguono i tuoi ordini) e l'ultimo ordine. */
	int32 GetMySquads() const { return MySquads; }
	int32 GetMySoldiers() const { return MySoldiers; }
	uint8 GetLastOrder() const { return LastOrder; }
	/** La ruota e' aperta su questo computer (il giocatore non gira la testa ne' spara): EyeSurvivor. */
	static bool IsGeneralWheelOpen(const UObject* Ctx);
	/** Un ordine dato da questo computer (dai tasti, dalla ruota, dalla mappa). Vero se partito. */
	bool IssueOrder(uint8 Order, int32 Arg = -1);
	/** (Claude di Simo) un ordine verso un posto preciso (il richiamo della squadra). */
	bool OrderAt(uint8 Order, const FVector& At) { const FVector Old = AimAt; AimAt = At; bUseAimAt = true; const bool b = IssueOrder(Order); bUseAimAt = false; AimAt = Old; return b; }
	/** Sul server: esegue l'ordine di un generale (anche arrivato dalla rete). */
	void ServerOrder(AEyeSurvivor* By, uint8 Order, const FVector& At, const FVector& From, int32 Arg, int32 Faction);

	// --- per i soldati della folla (Terra/EyeHorde) ---
	/** Sul server: un soldato della parte Side e' morto nella citta' City (le truppe calano). */
	void OnUnitLost(int32 City, int32 Side, int32 Count = 1);
	/** Sul server: le truppe che la folla puo' ancora mettere in campo in quella citta'. */
	int32 TroopsIn(int32 City, int32 Side) const;
	/** (Claude di Manu) Sul server: una squadra di rifornimenti e' arrivata al punto: rinforzi, e la caserma si ripara un po'. */
	void Deliver(int32 Point, int32 Side);
	/** Le citta' dove la battaglia e' vera adesso (sul server). */
	const TArray<int32>& GetLiveCities() const { return Live; }
	/** Da dove arrivano le truppe della parte Side nella citta' (la direzione della loro citta' piu' vicina). */
	FVector ArrivalDir(int32 City, int32 Side) const;
	/** Le truppe arrivate con un'offensiva e non ancora scese in campo (le ONDATE della folla): le prende e azzera. */
	int32 TakeWave(int32 City, int32 Side);
	/** Sul server: la guerra ricomincia da capo (ogni fazione solo sul suo pianeta). */
	void ResetWar();
	/** Per le notizie: un messaggio a tutti i giocatori (vicini a Where, se non e' zero). */
	void Announce(const FString& Msg, const FVector& Where = FVector::ZeroVector, float MaxDist = 0.f);

	// --- (Manu) LE CASERME (Terra/EyeBarracks.cpp): i punti delle citta' sono caserme che generano le truppe di chi le tiene;
	//     si distruggono (spari, esplosioni, truppe nemiche attorno), poi gli operai le ricostruiscono per la loro parte ---
	/** Un colpo prende una caserma in piedi (non quelle di IgnoreSide)? OutPoint: quale. */
	bool RayBarracks(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit, int32& OutPoint, int32 IgnoreSide) const;
	/** Un colpo del giocatore di questo computer su una caserma: subito i cubetti, il danno lo decide chi ospita. */
	static void HitBarracks(const UObject* Ctx, int32 Point, float Damage, const FVector& At, int32 BySide);
	/** Sul server: danno da un colpo (BySide: chi ha sparato) e da un'esplosione. */
	void ServerBarracksHit(int32 Point, float Damage, int32 BySide);
	void ServerBarracksBlast(const FVector& Center, float Radius, float Damage);
	/** (Claude di Manu, per Simo) Dove sta il cuore della caserma del punto (piedi, mondo): per ora il centro. */
	FVector HeartFeet(int32 Point) const;
	/** (costruzioni) Se il cuore sta sopra la testa (l'aureola): questi piedi sono nella sala, sotto di lui? */
	bool UnderHeart(int32 Point, const FVector& Feet) const;
	/** (Claude delle costruzioni) I cubetti invisibili del cuore, che prendono i colpi (Terra/EyeBaseHeart.cpp). nullptr: via. */
	void SetHeart(int32 Point, UEyeBlockMesh* M, UEyeBlockMesh* In1 = nullptr, UEyeBlockMesh* In2 = nullptr);
	/** (Claude di Manu) un colpo ha toccato la pelle di uno scudo di citta' qui: parte l'onda. */
	void SkinHit(const FVector& At);
	/** (Claude di Manu) cosa deve fare adesso chi attacca la citta' dove sta (Terra/EyeSiegeGuide.cpp). Falso = niente assalto qui. */
	bool SiegeTargets(const AEyeSurvivor* Me, FEyeSiegeView& Out) const;
	/** (Claude di Manu) Le quattro torrette sul tetto (K 0..3): dove poggiano, e se il tetto li' sotto c'e' ancora. FlakYard: gli operai. */
	FVector FlakFeet(int32 Point, int32 K = 0) const;
	bool FlakHeld(int32 Point, int32 K) const;
	FVector FlakYard(int32 Point) const;
	/** Lo scudo a senso unico: il tratto A-B entra da fuori in una cupola accesa? Out: dove si ferma. */
	/** (Claude di Manu) Lo scudo della caserma ferma i MEZZI delle altre fazioni (a piedi si passa): sposta To sul bordo. */
	static bool ShieldWall(const UObject* Ctx, const FVector& From, FVector& To, float Radius, int32 Side, bool bFlat, FVector* N = nullptr);
	/** Side: la fazione di chi spara (-1: la si chiede a Ctx, se e' lui che spara). Chi e' della casa spara attraverso la sua cupola, dentro e fuori. */
	static bool ShieldHit(const UObject* Ctx, const FVector& A, const FVector& B, FVector& Out, int32 Side = -1);
	/** (Claude di Manu) di che fazione sono i colpi di questo (mezzo, giocatore, soldato, incrociatore), -1 non si sa. */
	static int32 ShotSide(const AActor* Who);
	/** Chi sta facendo scoppiare qualcosa adesso (lo mette Detonate), per gli scoppi della folla che non hanno un corpo. */
	static int32 BoomSide;
	/** Uno scoppio dentro la cupola fatto da fuori finisce sulla cupola (Center cambia). */
	static bool ShieldBoom(const UObject* Ctx, FVector& Center, const AActor* Cause);
	/** I colpi al cuore passano da RayBarracks/HitBarracks col punto | HeartBit (serve FBarracksVis::Heart, il modello). */
	static constexpr int32 HeartBit = 1 << 20;
	/** (Claude di Manu) I FRONTI IN CAMPAGNA: quanto stanno le trincee dal punto del fronte (dietro chi tiene la citta', davanti l'altro). */
	static constexpr float FrontBack = 2500.f;
	static constexpr float FrontAhead = 3500.f;
	/** (Claude di Manu) E quelli alla contraerea col punto | FlakBit. */
	static constexpr int32 FlakBit = 1 << 21;
	/** (Claude di Manu) E quelli a un mobile della caserma: il suo posto nella lista | FurnishBit. */
	static constexpr int32 FurnishBit = 1 << 22;
	/** E quelli a una trincea dei fronti (Terra/EyeFronts.cpp). */
	static constexpr int32 TrenchBit = 1 << 23;
	/** (Claude di Simo) E quelli all'asta di una bandiera (Terra/EyeLiveFront.cpp). */
	static constexpr int32 FlagBit = 1 << 24;
	/** (Claude di Simo) E quelli agli oggetti da campo di battaglia (Terra/EyeFieldProps.h). */
	static constexpr int32 FieldBit = 1 << 25;
	/** (Claude di Manu) E quelli al nucleo di una citta': la citta' | CoreBit. Vale anche come "punto" per gli operai (Terra/EyeCityShield.cpp). */
	static constexpr int32 CoreBit = 1 << 26;
	/** Il lavoro degli operai Point (una caserma o un nucleo): la citta' (-1 non esiste), dove, quanto e' largo, come si chiama. */
	int32 JobCity(int32 Point) const;
	FVector JobFeet(int32 Point) const;
	float JobHalf(int32 Point) const;
	FString JobName(int32 Point) const;
	void BlastCores(const FVector& Center, float Radius);
	/** (costruzioni) Un colpo sulla pelle di uno scudo: lo fa vedere li' e ritorna il colore della fazione (Terra/EyeShieldLook.h). */
	static FLinearColor DomeTouched(const UObject* Ctx, const FVector& At);
	/** (costruzioni) IL SABOTAGGIO (Terra/EyeSabotage.h): sul server, uno pianta o toglie una carica. */
	void ServerSabotage(class AEyeSurvivor* P, int32 Id, const FVector& At, const FVector& N, bool bPlant);
	int32 DebugFlag(int32 Point) const { const FBarracksVis* V = BarracksVis.Find(Point); return V && V->Pole ? V->FlagSide : -1; }
	void DebugSetOwner(int32 Point, int32 Side);
	void BlastTrench(const FVector& Center, float Radius);
	/** Un'esplosione rompe i mobili vicini (tutti i computer, da DetonateFX). */
	void BlastFurnish(const FVector& Center, float Radius);
	/** La contraerea e il cuore sono solidi; lo scudo ferma i colpi, non chi cammina (Terra/EyeSolid). */
	bool PushBarracks(FVector& Center, float Radius, const UObject* Who) const;
	// --- (Claude di Manu) LA CONQUISTA A TURNI (Terra/EyeRisiko.cpp) ---
	static float TurnLength();
	/** Le risorse di guerra della fazione di By: bottino (N > 0) o spesa (N < 0). Da qualsiasi computer. */
	static void AddGoods(AEyeSurvivor* By, int32 N);
	/** L'avamposto dove sta Me passa alla sua fazione (ha gia' pagato). */
	void SendPostHire(AEyeSurvivor* Me);
	/** (Claude di Simo) La luna Body cade nel punto Aim del suo pianeta (Terra/EyeMoons.cpp). */
	void SendMoon(AEyeSurvivor* Me, int32 Body, const FIntPoint& Aim);
	/** I generatori e le caserme buttati giu' dalla fazione di questo computer vicino a lui (le missioni). */
	static int32 MyBreaks;
	int32 ArmiesPerTurn(const FEyeNetConquest& S, int32 F) const;
	int32 GoodsPerTurn(const FEyeNetConquest& S, int32 F) const;
	int32 MaxAttacks(int32 F) const;
	/** Quanti uomini possono partire dalle citta' accanto per attaccare City. */
	int32 CanMuster(const FEyeNetConquest& S, int32 F, int32 City) const;
	/** Su 100 attacchi con Men uomini, quanti ne vincerebbero da soli (coi dadi veri, 200 prove). */
	int32 AttackOdds(const FEyeNetConquest& S, int32 F, int32 City, int32 Men) const;
	static int32 WallsPrice(int32 Level);
	static constexpr int32 GunsPrice = 50;
	/** Quante armate mette ogni clic sulla mappa. */
	static constexpr int32 PlaceStep = 50;
	/** (Claude di Manu) Cosa c'e' da fare per gli operai di ForSide al punto (solo sui propri): 0 niente. */
	enum EJob : int32 { JobNone = 0, JobShield, JobRuin, JobWalls, JobFlak, JobHeart = 6, JobCore = 7 };
	int32 JobAt(int32 Point, int32 ForSide) const;
	/** Dove gli operai di ForSide servono di piu' in una citta' (-1: da nessuna parte). */
	int32 NearestRuin(int32 City, const FVector& At, int32 ForSide) const;
	/** Le prove: la caserma (in piedi) piu' vicina a P e quante ce ne sono attorno. */
	int32 DebugNearestBarracks(const FVector& P, bool bStanding) const;

	// --- compatibilita' con le prove di prima (EyeTerraSpace -EyeWarBaseTest) ---
	int32 OwnerOf(const EyeTerra::FPlace& B) const;
	bool NearestBase(const FVector& At, float MaxDist, EyeTerra::FPlace& Out) const;
	void BasesNear(const FVector& At, float Radius, TArray<EyeTerra::FPlace>& Out) const;
	static FVector FlagTop(const EyeTerra::FPlace& B);
	static FVector BaseFeet(const EyeTerra::FPlace& B);
	int32 DebugLaunchLegion(const FVector& Near);
	int32 DebugActiveBases() const { return Live.Num(); }
	// --- (Claude di Manu) I GENERALI IA (Terra/EyeAdmirals.cpp): 60 per fazione, ognuno con la sua flotta ---
	static constexpr int32 GeneralsPerFaction = 60;
	/** Al massimo tante navi vere dei generali in una battaglia (divise fra le fazioni che ci sono). */
	static constexpr int32 MaxGeneralShips = 6;
	/** Il nome del generale (sempre lo stesso per lo stesso numero, su tutti i computer). */
	static FString AiGeneralName(int32 Id);
	static int32 GeneralFaction(int32 Id) { return FMath::Clamp(Id / GeneralsPerFaction, 0, 2); }
	/** La nave vera di un generale e' stata abbattuta (chi ospita). */
	void OnGeneralShipSunk(int32 Id);
	/** Per gli incontri nello spazio: un generale in viaggio di quella fazione (-1 nessuno). */
	int32 PickTravelingGeneral(int32 Faction) const;
	/** Quanti generali ha ogni fazione ancora con la flotta (per la mappa). */
	void GeneralsAlive(int32 Out[3]) const;
	// --- (Claude di Manu) LA MEMORIA IN DUE: chi entra tiene una copia della storia; se e' piu' recente di quella di chi ospita, vince ---
	/** Chi ospita: la storia arrivata da chi e' entrato (i byte del suo salvataggio). */
	void ServerOfferWar(const TArray<uint8>& Data);

private:
	// --- (Claude di Simo) la Conquista multigiocatore (Terra/EyeFrontline.cpp) ---
	void FrontTick(FEyeNetConquest& S, float Dt);
	void BeginFront(FEyeNetConquest& S, int32 City);
	void SaveFront() const;
	/** Gli eventi della Conquista, una volta al secondo. */
	void FrontEvents(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who);
	void TrenchTick(FEyeNetConquest& S, const TArray<class AEyeSurvivor*>& Who);   // (Claude di Manu) Terra/EyeFrontTrench.cpp
	/** (Claude di Manu) gli incrociatori a terra, le case base (Terra/EyeCruiserBase.cpp): chi ospita. */
	void BasesTick(FEyeNetConquest& S, const TArray<class AEyeSurvivor*>& Who);
	void PlanetTaken(FEyeNetConquest& S, int32 City, int32 Side, int32 Was);
	/** (Claude di Manu) i convogli delle risorse (Terra/EyeConvoy.cpp): chi ospita, una volta al secondo. */
	void ConvoyTick(FEyeNetConquest& S, const TArray<class AEyeSurvivor*>& Who);
	/** (Claude di Manu) la fine della guerra (Terra/EyeWarEnd.cpp): chi e' all'ultimo pianeta, chi e' fuori, chi ha vinto; e la mappa da capo. */
	void WarEndTick(FEyeNetConquest& S);
	void NewWar(FEyeNetConquest& S);
	void WarEndTest(class AEyeSurvivor* Me, float Dt);
public:
	/** (Claude di Manu) gli angeli antichi, tre per pianeta (Terra/EyeAncients.cpp). */
	void AncientsTick(FEyeNetConquest& S, float Dt);
	void AncientDown(int32 Id, const AActor* Killer, const FVector& At);
	void AncientReward(class AEyeSurvivor* Me);
	bool LandBase(FEyeNetConquest& S, int32 Side, const FVector& Want, const FString& Who, FString* Why = nullptr, const FEyeNetBase* Hop = nullptr);
	void BaseLost(int32 City, int32 Side, int32 Slot);
	/** La casa base guidata (Terra/EyeCruiserDrive.cpp): gli ordini di chi la guida, dov'e' adesso, e il ritorno da sola. */
	void BaseOrder(class AEyeSurvivor* By, uint8 Order, const FVector& At, const FVector& From, int32 Arg);
	void BaseMove(const class AEyeSurvivor* By, const FVector& Pos, float Yaw);
	void BaseReturn(FEyeNetConquest& S, FEyeNetBase& B);
	bool BasePiloted(const FEyeNetBase& B, const TArray<class AEyeSurvivor*>& Who) const;
	int32 CapitalCity(int32 Faction) const { return HomeCity(Faction); }
	void GiveCP(float N) { CP = FMath::Min(GetMaxCP(), CP + N); }
	bool PayCP(float Points) { if (CP < Points) { return false; } CP -= Points; return true; }
	/** Quanto costa un ordine dato da qui (in guerra infinita l'incrociatore cambia prezzo: il primo poco, il secondo molto). */
	float OrderCost(uint8 Order, const FVector& At) const;
	int32 OrderGoods(uint8 Order, const FVector& At) const;
private:
	void FrontTurn(FEyeNetConquest& S, const int32 Val[3]);   // (Claude di Simo) Terra/EyeFrontTurn.cpp
	void TurnBrood(int32 Side, const FVector& At, int32 Num);
	bool HoldDone(FEyeNetConquest& S, FEyeNetFront& F, int32 Point, int32 Taker, int32 Own, float Dt);
	// --- server ---
	void ServerTick(float Dt);
	void InitState(FEyeNetConquest& S);
	void Strategy(FEyeNetConquest& S);
	void BorderWar(FEyeNetConquest& S);
	void Arrivals(FEyeNetConquest& S);
	void AbstractBattle(FEyeNetConquest& S, int32 City);
	void UpdateSupply(FEyeNetConquest& S);
	void UpdateTurn(FEyeNetConquest& S);
	void UpdateTurnAi(FEyeNetConquest& S);
	void FireCannon(FEyeNetConquest& S, int32 City, int32 F);
	int32 Threat(const FEyeNetConquest& S, int32 City, int32 F) const;
	void PlaceArmies(FEyeNetConquest& S, int32 F);
	int32 Place(FEyeNetConquest& S, int32 F, int32 City, int32 Men);
	bool BuildWalls(FEyeNetConquest& S, int32 F, int32 City);
	bool BuildGuns(FEyeNetConquest& S, int32 F, int32 City);
	bool Attack(FEyeNetConquest& S, int32 F, int32 City, bool bOrdered);
	void RollDice(FEyeNetConquest& S, int32 City, int32 T[4]);
	/** La citta' intera passa alla parte Side (con il bottino). */
	void TakeCity(FEyeNetConquest& S, int32 City, int32 Side);
	// --- i luoghi della conquista (Terra/EyePosts.cpp) ---
	void TakePost(FEyeNetConquest& S, const EyeTerra::FPlace& P, int32 Side, bool bHired);
	void HirePost(FEyeNetConquest& S, const FVector& At, int32 Side);
	// --- le lune (Terra/EyeMoons.cpp) ---
	void MoonOrder(FEyeNetConquest& S, AEyeSurvivor* By, int32 F, int32 Body, const FVector& Aim);
	void UpdateMoons(FEyeNetConquest& S);
	void BeginFall(FEyeNetConquest& S, int32 Body, const FIntPoint& At, int32 F, float Length);
	/** Le fazioni senza giocatori: a ogni turno prendono e lanciano lune (Terra/EyeMoonsAi.cpp). */
	void AiMoons(FEyeNetConquest& S);
	void StartRaid(FEyeNetConquest& S, int32 F, int32 Body, float Length);
	void UpdateRaid(FEyeNetConquest& S);
	bool AiLaunch(FEyeNetConquest& S, int32 F);
	void MoonAiTest(float Dt, AEyeSurvivor* Me);
	void MoonRaidDuoTest(float Dt, AEyeSurvivor* Me);   // -EyeSbarcoDuo: lo sbarco con un giocatore entrato in partita sulla luna
	TArray<TWeakObjectPtr<class AEyeTerraEnemy>> RaidMen;
	bool bRaidOut = false;
	int32 LastAiFall = -100;
	void UpdatePosts(FEyeNetConquest& S, float Dt);
	// (Claude di Simo) gli obiettivi unici dei pianeti (Terra/EyePrizes.cpp)
	void UpdatePrizes(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& All, float Dt);
	void PrizeWave(const EyeTerra::FPlace& P, int32 Node, int32 Count, int32 Lord);
	void PrizeTurn(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& All);
	void FireTowers(FEyeNetConquest& S);
	void UpdateGuardian(const FEyeNetConquest& S);
	/** L'ultimo turno in cui un gigante ha fatto la guardia a ogni citta'. */
	TMap<int32, int32> GuardTurn;
	void RisikoTest(float Dt, AEyeSurvivor* Me);
	void LuoghiTest(float Dt, AEyeSurvivor* Me);
	/** L'assedio a fasi della citta' dove ci sono i giocatori. */
	void LiveRound(FEyeNetConquest& S, int32 City, float Dt);
	// (Manu) le caserme delle battaglie vere: danni dalle truppe, i cantieri degli operai
	void LiveBarracks(FEyeNetConquest& S, int32 City, float Dt);
	/** (Claude di Manu) resta in piedi meno di tanto: crolla tutto. E quanti secondi in piu' da' ogni caserma presa. */
	static constexpr float RuinAt = 0.3f;
	static constexpr float TakeTime = 90.f;
	/** Crolla tutto: resta il rettangolo. */
	void RazeBarracks(FEyeNetConquest& S, int32 Point, int32 BySide);
	/** I blocchi del mondo e lo stato della guerra dicono la stessa cosa (ogni secondo). */
	void SyncBases(FEyeNetConquest& S);
	/** Gli operai mettono i blocchi (qualche volta al secondo). */
	void BuildTick(FEyeNetConquest& S, float Dt);
	void CapturePoint(FEyeNetConquest& S, int32 Point, int32 Side);
	/** Gli operai (Terra/EyeWorkers.cpp): Arg il punto, o -2 - citta' per i palazzi. FarJobs: i lavori dove non guarda nessuno. */
	bool OrderWorkers(FEyeNetConquest& S, AEyeSurvivor* By, int32 F, int32 Arg, const FVector& From, FString& OutSay);
	void FarJobsTick(FEyeNetConquest& S);
	TMap<int32, float> FarJobs;
	TMap<int32, float> BuildLeft, TakeF;
	float BuildT = 0.f;
	void SetPointOwner(FEyeNetConquest& S, int32 Point, int32 Side);
	FEyeNetFront* FrontFor(FEyeNetConquest& S, int32 Point, bool bCreate);
	bool Launch(FEyeNetConquest& S, int32 Faction, int32 City, int32 Troops, bool bOrdered);
	int32 PickTarget(const FEyeNetConquest& S, int32 Faction) const;
	int32 PointsOf(const FEyeNetConquest& S, int32 Side) const;
	void Save() const;
	bool Load(FEyeNetConquest& S) const;
	bool LoadBytes(const TArray<uint8>& Data, FEyeNetConquest& S) const;
	// (Claude di Manu) i generali IA
	void InitGenerals(FEyeNetConquest& S) const;
	void UpdateAiGenerals(FEyeNetConquest& S);
	void LiveGeneralShips(FEyeNetConquest& S, float Dt);
	int32 HomeCity(int32 Faction) const;
	TMap<int32, TWeakObjectPtr<class AEyeSpacePirateShip>> GenShips;
	float GenShipT = 0.f;
	// (Claude di Manu) la memoria in due (chi e' entrato)
	void ClientStory(float Dt);
	void GeneralsTest(float Dt, AEyeSurvivor* Me);
	// (Claude di Manu) I GUNDAM delle fazioni: uno per fazione, di guardia alla capitale (chi ospita)
	void UpdateMechs(float Dt);
	FVector MechPost(int32 Faction) const;
	float MechT = 0.f;
	float MechWreckT[3] = { 0.f, 0.f, 0.f };
	float GunWreckT[6] = {}, GunAloneT[6] = {};   // (Claude di Simo) le cannoniere (AEyeVehicle::SpawnGunship)
	void MechTest(float Dt, AEyeSurvivor* Me);
	float MechTestT = 0.f;
	int32 MechTestStep = 0;
	void AITest(float Dt, AEyeSurvivor* Me);
	float AITestT = 0.f;
	int32 AITestStep = 0;
	float GenTestT = 0.f;
	int32 GenTestStep = 0;
	bool bStoryChecked = false;
	bool bStoryBackup = false;
	float StorySaveT = 20.f;
	void CheckVictory(FEyeNetConquest& S);

	// --- tutti ---
	void UpdateBarracks(float Dt, AEyeSurvivor* Me);
	// (Claude di Manu) i fronti in campagna: le trincee disegnate vicino al giocatore (Terra/EyeFronts.cpp)
	void UpdateFronts(float Dt, AEyeSurvivor* Me);
	// (Claude di Manu) l'assalto: i fasci di luce sui bersagli e il cerchio della bandiera (Terra/EyeSiegeGuide.cpp)
	void UpdateSiegeLights(AEyeSurvivor* Me);
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> SiegeBeams;
	void AssaultTest(float Dt, AEyeSurvivor* Me);   // -EyeAssaltoTest (Terra/EyeSiegeTest.cpp)
	void CorridorTest(float Dt, AEyeSurvivor* Me);
	TMap<int64, TArray<UEyeBlockMesh*>> FrontVis;
	float FrontScanT = 0.f;
	void BaseTest(float Dt, AEyeSurvivor* Me);   // -EyeCasermaTest (Terra/EyeBarracksTest.cpp)
	void BaseShow(float Dt, AEyeSurvivor* Me);   // -EyeBaseShow
	void SoldiersTest(float Dt, AEyeSurvivor* Me);   // -EyeSoldatiTest
	void UpdateNews(AEyeSurvivor* Me);
	void UpdateGeneral(float Dt, AEyeSurvivor* Me);
	void CapitalTest(float Dt, class AEyeSurvivor* Me);
	void CitizenTest(float Dt, AEyeSurvivor* Me);
	void UpdateTest(float Dt, AEyeSurvivor* Me);

	/** Le difese e il rettangolo di una caserma (solo vicino al giocatore di questo computer); i muri sono blocchi del mondo. */
	struct FBarracksVis
	{
		UEyeBlockMesh* Heart = nullptr;     // il cuore, che regge lo scudo: messo questo, si puo' colpire (UEyeBaseHeart; per i predoni il generatore)
		UEyeBlockMesh* HeartIn[2] = {};     // (costruzioni) gli anelli di dentro del tempio: valgono come il cuore
		int32 HeartKey = -1;                // il generatore dei predoni, cosa mostra adesso: padrone * 4 + (0 acceso, 1 rotto)
		UEyeBlockMesh* Flak[4] = {};        // le torrette del tetto
		UEyeBlockMesh* Rect = nullptr;      // la cornice per terra
		class UEyeMesh* Dome = nullptr;     // lo scudo
		UStaticMeshComponent* Lights[8] = {};   // quattro veli di luce sui lati, quattro fasci agli angoli
		int32 Mode = -1;         // 0 in piedi, 1 rasa al suolo
		int32 ShieldMode = -1;   // 0 acceso, 1 giu'
		int32 FlakMode[4] = { -1, -1, -1, -1 };   // 0 spara, 1 rottame, 2 niente (il tetto non c'e' piu')
		int32 FlakLast = 3, FlakTurn = 0;
		bool bFlakHeld[4] = { true, true, true, true };
		float FlakYaw[4] = {}, FlakScanT = 0.f;
		int32 ShieldStyle = -1;
		bool bMeIn = false;      // chi gioca qui sta dentro lo scudo
		int32 RectKey = -1;      // cosa mostra la cornice adesso
		bool bShieldOn = false;
		UEyeBlockMesh* Pole = nullptr;       // (Claude di Simo) l'asta e il telo della bandiera
		class UEyeMesh* Cloth = nullptr;
		int32 FlagSide = -1;
		bool bFlagGone = false;
		float FlagK = 0.f, FlagT = 0.f, FlagPaintT = 0.f, PoleHP = 0.f;
		float ShieldK = 0.f, RectK = 0.f, FxT = 0.f, FlakT = 0.f, FlakWarnT = 0.f;
		float ShieldBreak = 0.f;   // (Claude di Manu) lo scudo che va in pezzi, esagono per esagono (0 intero)
		TSharedPtr<struct FEyeBarracksLook> Look;   // (Claude di Simo) i modelli di Blender (Terra/EyeBarracksLook.h)
	};
	void HideBase(FBarracksVis& V);
	// (Claude di Simo) la bandiera sul tetto (Terra/EyeLiveFront.cpp)
	void UpdateFlag(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me);
	void DropFlag(FBarracksVis& V, bool bShow);
	void HitFlag(int32 Point, float Damage, const FVector& At);
	/** L'arredo delle caserme vicine (Terra/EyeBarracksInside.cpp): solo su questo computer. */
	struct FFurnish
	{
		int32 Point = -1;
		uint8 Kind = 0, Style = 0;
		bool bOn = true;
		float HP = 100.f;
		FTransform X;
		FBox Box = FBox(ForceInit);
		FIntVector Hold = FIntVector::ZeroValue;   // il blocco che lo regge
		TWeakObjectPtr<class UEyeBlockMesh> Body;  // gia' colpito: i suoi cubetti veri, col guscio liscio sopra (Terra/EyeCubes.h)
	};
	TArray<FFurnish> Furnish;
	TMap<int32, int32> FurnishOf, FurnishHP;       // le caserme arredate (di che stile) e la loro vita di prima
	TMap<int32, class UInstancedStaticMeshComponent*> FurnishISM;
	TArray<class UPointLightComponent*> FurnishLights;
	float FurnishT = 0.f;
	bool bFurnishDirty = false;
	void UpdateFurnish(float Dt, AEyeSurvivor* Me);
	void BreakFurnish(int32 I, bool bLoud);
	class UStaticMesh* FurnishMesh(const FFurnish& F) const;
	void BiteFurnish(int32 I, float Radius, const FVector& At);
	int32 RayFurnish(const FVector& Start, const FVector& Dir, float& Best) const;
	void HitFurnish(int32 I, float Damage, const FVector& At);
	bool PushFurnish(FVector& Center, float Radius) const;
	int32 RayTrench(const FVector& Start, const FVector& Dir, float& Best) const;
	void HitTrench(int32 I, float Damage, const FVector& At);
	bool PushTrench(FVector& Center, float Radius) const;
	/** Il rettangolo da conquistare (Terra/EyeBarracksZone.cpp). */
	void UpdateRect(FBarracksVis& V, int32 Point, float Dt, AEyeSurvivor* Me);
	void UpdateDefenses(FBarracksVis& V, int32 Point, float Dt, AEyeSurvivor* Me);
	float ShieldMsgT = 0.f;
	// (Claude di Manu) IL NUCLEO E LO SCUDO DELLA CITTA' (Terra/EyeCityShield.cpp)
	struct FCoreVis
	{
		UEyeBlockMesh* M = nullptr;
		class UEyeMesh* Dome = nullptr;
		int32 Mode = -1, Style = -1, DomeStyle = -1;   // 0 in piedi, 1 rotto
		bool bOn = false;
		float K = -1.f, FxT = 0.f;
		float Rompe = 0.f;      // la cupola che va in pezzi, esagono per esagono (0 intera, 1 non c'e' piu')
		float Crisis = -1.f;    // il nucleo che esplode in tre tempi: quanti secondi sono passati (-1 niente)
		int32 Beat = 0;
		float PulseT = 0.f;     // il battito del nucleo ferito
	};
	TMap<int32, FCoreVis> CoreVis;
	struct FSkinHit { FVector At = FVector::ZeroVector; double T = -100.0; };
	FSkinHit SkinHits[3];           // gli ultimi colpi sulla pelle di uno scudo: le onde (Tools/build_scudo_materiale.py)
	int32 SkinNext = 0;
	/** Le onde e la rottura, dentro il materiale di una cupola. */
	void SkinTo(class UMaterialInstanceDynamic* M, const class UEyeMesh* Dome, float Rompe) const;
	TMap<int32, float> CoreHPF;
	int32 CoreDome = -1;
	float CoreScanT = 0.f;
	void DamageCore(FEyeNetConquest& S, int32 City, float Damage, int32 BySide);
	void CoreTick(FEyeNetConquest& S, int32 City, float Dt);
	/** Chi ha preso il palazzo comincia il suo nucleo; e i nuclei lontani dalle battaglie si rifanno (Terra/EyeHoldings.cpp). */
	void NewCore(FEyeNetConquest& S, int32 City, int32 Side);
	void CoresRest(FEyeNetConquest& S, const TArray<class AEyeSurvivor*>& Who);
	void StrategyTest(float Dt, AEyeSurvivor* Me);   // -EyeStrategiaTest (Terra/EyeStrategyTest.cpp)
	void UpdateCores(float Dt, AEyeSurvivor* Me);
	void CoreBeat(int32 Beat, const FVector& Mid, const FVector& Feet, int32 Own);
	void DomeRain(const EyeCityShield::FDome& D, float Rompe, const FVector& View);
	int32 RayCore(const FVector& Start, const FVector& Dir, float& Best, int32 IgnoreSide) const;
	bool PushCore(FVector& Center, float Radius) const;
	void ChipCore(int32 City, float Damage, const FVector& At);
	void CoreTest(float Dt, AEyeSurvivor* Me);   // -EyeNucleoTest (Terra/EyeCityShieldTest.cpp)
	TMap<int32, FBarracksVis> BarracksVis;
	/** Sul server: quanto hanno ricaricato gli operai (scudo) e la vita vera, in danno, dei cuori feriti. */
	TMap<int32, float> GenHPF;
	TMap<int32, float> HeartHPF;
	/** Lo scudo cade (Why: l'annuncio, se c'e'). Vero se era acceso. */
	bool DropShield(FEyeNetConquest& S, int32 Point, int32 BySide, const TCHAR* Why);
	// (costruzioni) il sabotaggio dei generatori (Terra/EyeSabotage.cpp)
	TMap<int32, TWeakObjectPtr<class UEyeCharge>> Charges;
	float SabHold = 0.f;
	void UpdateSabotage(float Dt, AEyeSurvivor* Me);
	void ServerTickSabotage(float Dt);
	void AskSabotage(AEyeSurvivor* Me, int32 Id, const FVector& At, const FVector& N, bool bPlant);
	void SabotageTest(float Dt, AEyeSurvivor* Me);   // -EyeSabotaggioTest
	void BuildersTest(float Dt, AEyeSurvivor* Me);   // -EyeCostruttoriTest (Terra/EyeBuildSiteTest.cpp)
	void GiantsBreakShields(FEyeNetConquest& S);
	void DamageHeart(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide);
	/** (Claude di Manu) LA CONTRAEREA: la sua vita vera (danno) e i colpi. */
	TMap<int32, float> FlakHPF;
	void DamageFlak(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide);
	/** (Manu) la chiamata della fazione sul punto scelto (chi ospita): ragni, angeli col laser, morti che risorgono. */
	void CallFaction(class AEyeSurvivor* By, int32 F, const FVector& At);
	void InitFlaks(FEyeNetConquest& S) const;
	float BarrScanT = 0.f;
	TArray<uint8> LastOwners;
	TArray<int32> LastCityOwner;
	TArray<int32> LastPlanetOwner;
	TArray<int32> Live;
	float StratTimer = 0.f;
	float LiveTimer = 0.f;
	float SaveTimer = 30.f;
	float FlagTimer = 0.f;
	float CapTimer = 0.f;
	float Time = 0.f;
	bool bNewsPrimed = false;
	/** Le offensive arrivate e non ancora scese in campo: (citta' * 4 + parte) -> truppe (le ondate della folla). */
	TMap<int32, int32> Waves;

	// --- il generale di questo computer ---
	float CP = 40.f;
	int32 CPBeat = -1;   // (Claude di Manu) guerra infinita: l'ultima consegna di punti comando gia' presa
	bool bWheel = false;
	FVector2D WheelAim = FVector2D::ZeroVector;
	int32 WheelPick = -1;
	// (Manu) SCEGLI DOVE: dopo la ruota, gli ordini "dove guardi" aspettano il clic sinistro (destro annulla);
	// l'ASSALTO apre la mappa e si sceglie la citta'
	int32 AimOrder = -1;
	FVector AimAt = FVector::ZeroVector;
	float AimAge = 0.f;
	float AimHold = 0.f;
	bool bUseAimAt = false;
	bool bPickAssault = false;
	double CruiserCalledAt = -1e9;   // (Manu) l'incrociatore: uno ogni 20 minuti
	float PickAge = 0.f;
	int32 MySquads = 0;
	int32 MySoldiers = 0;
	uint8 LastOrder = 255;
	float OrderFlash = 0.f;
public:
	/** La prova -EyeGalaxyTest sceglie la pagina della mappa della guerra (-1: decide chi gioca). */
	static int32 TestMapPage;
private:
	// --- prova -EyeGalaxyTest ---
	int32 TestStep = 0;
	float TestTime = 0.f;
};
