// EYE IN THE SKY - RETE: il multiplayer vero.
//
// Uno ospita (server "listen": gioca e fa da server), gli altri entrano: via Steam
// (lobby, passa anche dietro i router di casa) o con l'indirizzo IP.
// Il mondo e' generato uguale su ogni computer (stesso seme): in rete passano solo
// le differenze (blocchi rotti e costruiti, nemici, giocatori, veicoli, esplosioni).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeGiantNet.h"
#include "Terra/EyeBeastNet.h"   // (Claude di Simo) i giganti in rete
#include "EyeNet.generated.h"

class AEyeSurvivor;
class AEyeTerraController;
class FOnlineSessionSearch;

namespace EyeNet
{
	/** In rete (ospite o server)? */
	EYEINTHESKY_API bool IsNet(const UObject* Ctx);
	/** Sei entrato nella partita di un altro (non comandi il mondo)? */
	EYEINTHESKY_API bool IsClient(const UObject* Ctx);
	/** Comandi il mondo (da solo o server)? */
	inline bool IsAuthority(const UObject* Ctx) { return !IsClient(Ctx); }
	/** Il giocatore di questo computer. */
	EYEINTHESKY_API AEyeSurvivor* LocalSurvivor(const UObject* Ctx);
	EYEINTHESKY_API AEyeTerraController* LocalController(const UObject* Ctx);
	/** Il numero (PlayerId) del giocatore di questo computer (-1: nessuno). */
	EYEINTHESKY_API int32 LocalPlayerId(const UObject* Ctx);
	/** Tutti i giocatori (vivi e morti). */
	EYEINTHESKY_API void Survivors(const UObject* Ctx, TArray<AEyeSurvivor*>& Out);
	/** Il giocatore vivo piu' vicino a P (nessuno: nullptr). */
	EYEINTHESKY_API AEyeSurvivor* NearestSurvivor(const UObject* Ctx, const FVector& P, float* OutDist = nullptr);

	/** Vero mentre si applica una cosa arrivata dalla rete (non va rispedita). */
	EYEINTHESKY_API bool IsApplying();
	/** Il colpo e' la parte che il veicolo passa a chi guida (non va rimandato al veicolo). */
	EYEINTHESKY_API bool IsVehiclePass();
	struct FApplyScope
	{
		FApplyScope();
		~FApplyScope();
	};

	/** (Claude di Simo) Di chi e' l'esplosione che arriva dalla rete (danni ai mostri, premi). Nullo: non si sa. */
	EYEINTHESKY_API AActor* BoomBy();
	struct FBoomScope { FBoomScope(AActor* By); ~FBoomScope(); AActor* Was; };
	/** Spawna sul computer le parti del mondo che non viaggiano in rete (voxel, cielo, regista...). */
	EYEINTHESKY_API void SpawnWorld(UWorld* World);

	/**
	 * Un danno a un bersaglio che non comandiamo: lo spediamo a chi lo comanda.
	 * Vero = spedito (o scartato perche' non e' nostro): chi chiama non deve applicarlo.
	 */
	EYEINTHESKY_API bool ForwardHit(AActor* Target, float Damage, const FDamageEvent& Event, AActor* Causer, int32 Part = -1);
	/** Un comando (calcio, esecuzione, recluta...) a un nemico che non comandiamo. */
	EYEINTHESKY_API bool ForwardCommand(AActor* Target, uint8 Kind, float Amount, AActor* Causer, const FVector& Dir = FVector::ForwardVector);
	/** Il pacchetto di un colpo / di un comando. */
	EYEINTHESKY_API FEyeNetHit MakeHit(AActor* Target, float Damage, const FDamageEvent& Event, AActor* Causer, int32 Part = -1);
	EYEINTHESKY_API FEyeNetHit MakeCommand(AActor* Target, uint8 Kind, float Amount, AActor* Causer, const FVector& Dir = FVector::ForwardVector);
	/** Applica un colpo arrivato dalla rete. */
	EYEINTHESKY_API void ApplyHit(AActor* Target, const FEyeNetHit& Hit);
	/** Sul server: consegna un colpo a chi comanda il bersaglio (se e' un giocatore, al suo computer). */
	EYEINTHESKY_API void DeliverHit(AActor* Target, const FEyeNetHit& Hit);
	/** Il nome del giocatore (Steam o "GIOCATORE n"). */
	EYEINTHESKY_API FString NameOf(const AActor* Pawn);

	/** Impacchetta i blocchi cambiati (X, Y int32; Z uint16; tipo uint8). */
	EYEINTHESKY_API void PackVoxels(const TArray<FIntVector>& V, const TArray<uint8>& T, int32 From, int32 Count, TArray<uint8>& Out);
	EYEINTHESKY_API void ApplyVoxels(const UObject* Ctx, const TArray<uint8>& Data);
}

/**
 * Lo stato della partita, uguale per tutti: l'ora del giorno, e il canale per le
 * cose che tutti devono sapere (blocchi, esplosioni, proiettili nemici, chi ha ucciso chi).
 */
UCLASS()
class EYEINTHESKY_API AEyeNetState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AEyeNetState();
	static AEyeNetState* Get(const UObject* Ctx);

	virtual void OnRep_ReplicatedHasBegunPlay() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	UFUNCTION(NetMulticast, Unreliable) void Multicast_Boom(FVector_NetQuantize Center, float Radius, int32 Origin);
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Bullet(FVector_NetQuantize Start, FVector_NetQuantize Vel, FColor Color, float Explode, uint8 Rite);
	UFUNCTION(NetMulticast, Reliable) void Multicast_Feed(const FString& Text, AActor* Killer, AActor* Victim);

	/** Un blocco e' cambiato qui (chiamato dal mondo voxel). */
	void OnLocalVoxel(const FIntVector& V, uint8 Type);
	/** (Claude di Manu) Chi ospita: la caserma attorno a V e' stata riscritta (Mark: AEyeVoxelWorld::BaseMark + stato). I blocchi
	 *  cambiati li' dentro prima non contano piu'. Half: mezza larghezza (voxel). */
	void OnBaseMark(const FIntVector& V, uint8 Mark, int32 Half);
	/** Esplosione qui: gli altri la vedono e sentono (i danni li fa chi l'ha causata). */
	void OnLocalBoom(const FVector& Center, float Radius);
	/** Sul server: blocchi arrivati da un giocatore. */
	void ServerVoxels(const TArray<uint8>& Data, int32 Origin);
	void ServerBoom(const FVector& Center, float Radius, int32 Origin);
	/** Sul server: un nuovo giocatore deve ricevere tutti i blocchi cambiati finora. */
	void SendHistoryTo(AEyeTerraController* PC);
	/** Il numero di questo computer per le cose spedite (chi le ha mandate non le riapplica). */
	static int32 LocalOrigin(const UObject* Ctx);

	/** Ora del giorno decisa da chi ospita. */
	UPROPERTY(Replicated) float DayTime = -1.f;
	/** (Claude di Manu) LE NAVI-CASA: una per giocatore (la manda il suo padrone; Owner = PlayerId). */
	UPROPERTY(Replicated) TArray<FEyeNetShip> Ships;
	const FEyeNetShip* FindShip(int32 PlayerId) const { return Ships.FindByPredicate([PlayerId](const FEyeNetShip& S) { return S.Owner == PlayerId; }); }
	void SetShip(const FEyeNetShip& S);
	void SetDesign(int32 PlayerId, const TArray<FEyeNetShipEdit>& Pieces);
	/** (Claude di Manu) i blocchi che mancano alle navi in volo: li dice il padrone, tutti vedono gli stessi buchi. */
	UPROPERTY(Replicated) TArray<FEyeNetShipHoles> Holes;
	void SetHoles(const FEyeNetShipHoles& H);
	/** Sul server: un giocatore e' uscito, le sue navi con lui. */
	void ForgetPlayer(int32 PlayerId);
	/** Le navi personali dei giocatori (una per giocatore). */
	UPROPERTY(Replicated) TArray<FEyeNetWing> Wings;
	/** (Claude di Simo) L'EDITOR DELLA NAVE-CASA: i pezzi messi o tolti e lo stile dei modelli (Claude di Manu: uno per ogni nave). */
	UPROPERTY(Replicated) TArray<FEyeNetShipDesign> Designs;
	/** La fazione di chi ospita (-1: non ancora): chi entra sa dove sta la nave-casa (base 0 di quella fazione). */
	UPROPERTY(Replicated) int8 HostFaction = -1;
	/** (Manu) LA GUERRA GALATTICA: chi tiene i punti, le truppe, le offensive (le decide chi ospita, vedi Terra/EyeWar). */
	UPROPERTY(Replicated) FEyeNetConquest Conquest;
	/** (Claude di Simo) La Conquista multigiocatore (Terra/EyeFrontline.h). */
	UPROPERTY(Replicated) FEyeNetFrontline Frontline;
	/** (Manu) LA FOLLA DELLE BATTAGLIE: un pezzo dei soldati (chi ospita lo manda di continuo, vedi Terra/EyeHorde). */
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Horde(const TArray<uint8>& Data);
	/** (Manu) Un supporto chiamato da un generale (bombardamento, cannoniera...): tutti lo vedono. */
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Drop(FVector_NetQuantize From, FVector_NetQuantize To, uint8 Faction, int32 Who);   // (Claude di Simo) Terra/EyeFrontDrop
	UFUNCTION(NetMulticast, Reliable) void Multicast_Support(uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To, uint8 Faction);
	/** (Claude di Simo) I GIGANTI: lo stato di ognuno (li muove chi ospita, vedi Terra/EyeGiantNet.h). */
	UPROPERTY(Replicated) TArray<FEyeNetGiant> Giants;
	/** (Claude di Simo) Chi ospita ha staccato blocchi a un gigante: tutti fanno lo stesso buco. */
	UFUNCTION(NetMulticast, Unreliable) void Multicast_GiantShot(int32 Id, uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To);   // (Claude di Manu)
	UFUNCTION(NetMulticast, Reliable) void Multicast_GiantBlast(int32 Id, FVector_NetQuantize At, const TArray<uint8>& Cells);
	/** (Claude di Simo) I MOSTRI GIGANTI dei pianeti (vedi Terra/EyeBeastNet.h): lo stato, e i cubetti staccati. */
	UPROPERTY(Replicated) TArray<FEyeNetBeast> Beasts;
	UFUNCTION(NetMulticast, Reliable) void Multicast_BeastBlast(int32 Id, const TArray<uint8>& Hits);
	/** (Claude di Simo) LE NAVI PIRATA (vedi Terra/EyeGiantNet.h): lo stato, i blocchi tolti, le bordate. */
	UPROPERTY(Replicated) TArray<FEyeNetPirate> Pirates;
	UFUNCTION(NetMulticast, Reliable) void Multicast_PirateCells(int32 Id, const TArray<int16>& Cells);
	UFUNCTION(NetMulticast, Unreliable) void Multicast_PirateFire(int32 Id, FVector_NetQuantize From, FVector_NetQuantize Vel);
	/** (Claude di Simo) I COLOSSI all'orizzonte (Terra/EyeColossus.cpp): x, y, direzione, passo di ognuno, li muove chi ospita. */
	UPROPERTY(Replicated) TArray<float> Colossi;
	/** (Claude di Simo) I CACCIA DELLE PATTUGLIE (Space/EyeSpaceHazards.cpp): stato, colpi sparati, colpi presi, meteoriti rotti. */
	UPROPERTY(Replicated) TArray<FEyeNetFighter> Fighters;
	UFUNCTION(NetMulticast, Unreliable) void Multicast_FighterFire(FVector_NetQuantize From, FVector_NetQuantize Vel, uint8 Faction);
	UFUNCTION(NetMulticast, Reliable) void Multicast_FighterHit(int32 Id, FVector_NetQuantize At, bool bKill);
	UFUNCTION(NetMulticast, Reliable) void Multicast_RockBroken(int64 Key);
	/** (Claude di Simo) GLI ABITANTI DELLE CITTA' (Terra/EyeCitizens.cpp): chi ospita li manda a chi gli sta vicino. */
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Citizens(const TArray<uint8>& Data);
	/** (Claude di Simo) LA GUERRA NEL CIELO (Terra/EyeSkyWar.cpp): lo stato e i buchi (Kind 0 caccia, 1 incrociatore, 2 nave da sbarco). */
	UPROPERTY(Replicated) FEyeNetSky Sky;
	/** (Claude di Simo) I FRONTI DI TRINCEA accesi da chi ospita (Terra/EyeArmy.cpp). */
	UPROPERTY(Replicated) TArray<FEyeNetTrench> Trenches;
	UFUNCTION(NetMulticast, Reliable) void Multicast_SkyHit(uint8 Kind, int32 Idx, FVector_NetQuantize10 Local, float Radius);
	/** Sul server: lo stato della nave personale di un giocatore. */
	void SetWing(const FEyeNetWing& W);

private:
	void FlushVoxels();
	void SendBlocks(float Dt);
	void HostTests(float Dt);
	void NetTests(class AEyeSurvivor* Me, float Dt);
	TArray<FIntVector> OutV;
	TArray<uint8> OutT;
	TArray<FVector> OutBoom;
	TArray<float> OutBoomR;
	float OutWait = 0.f, WatchT = 0.f;
	/** Sul server: ogni blocco cambiato nella partita (per chi entra dopo). */
	TMap<FIntVector, uint8> History;
	/** (Claude di Simo) Una coda per giocatore: prima la storia, poi quello che si rompe, sempre in ordine. Aspetta chi sta caricando. */
	struct FHistorySend
	{
		float Wait = 0.f;
		TWeakObjectPtr<AEyeTerraController> PC;
		TArray<FIntVector> V;
		TArray<uint8> T;
		int32 Next = 0;
	};
	TArray<FHistorySend> HistorySends;
	float TimeClock = 0.f;
	bool bWorldSpawned = false;
};

/**
 * Le partite: ospitare, cercare, entrare. Vive per tutto il gioco (anche fra un
 * livello e l'altro).
 */
UCLASS()
class EYEINTHESKY_API UEyeSessions : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UEyeSessions* Get(const UObject* Ctx);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Steam e' aperto e funziona? */
	bool HasSteam() const;
	FString GetMyName() const;

	/** Ospita: la partita riparte aperta agli altri. */
	void Host();
	/** (Claude di Simo) La Conquista da soli, coi soldati del gioco. */
	void PlayConquestAlone();
	/** Cerca le partite (Steam). */
	void Find();
	/** Entra nella partita trovata numero i. */
	void JoinFound(int32 Index);
	/** Entra con l'indirizzo (IP o IP:porta). */
	void JoinAddress(const FString& Address);
	/** Esce dalla partita e torna al menu. */
	void LeaveToMenu();
	/** Apre la finestra di Steam per invitare gli amici. */
	void InviteFriends();

	struct FFound { FString Host; int32 Players = 0; int32 MaxPlayers = 0; int32 Ping = 0; };
	const TArray<FFound>& GetFound() const { return Found; }
	bool IsSearching() const { return bSearching; }
	bool IsBusy() const { return bBusy; }

	/** Il menu iniziale e' gia' stato chiuso (si gioca). */
	bool bMenuDone = false;
	/** La fazione scelta nel menu (EyeFaction); resta salvata per la prossima volta. */
	int32 GetFaction() const;
	void SetFaction(int32 F);
	/** Messaggio da mostrare nel menu (errori, stato). */
	FString Status;
	/** (Claude di Manu) LA MEMORIA IN DUE: chi ospitava e' uscito; chi resta riapre subito la partita da solo con la sua
	 *  copia della storia (e l'altro rientra da lui). */
	bool bContinueAsHost = false;
	/** (Claude di Simo) RIENTRO: la linea e' caduta, si riprova da soli a rientrare nella stessa partita. */
	bool bRejoining = false;
	void ScheduleRejoin(float After);
	/** Chi e' entrato (di nuovo) nella partita: basta provare. */
	void RejoinDone();
	/** Dove si era prima che cadesse la linea (una volta sola). */
	bool TakeBackSpot(FVector& Out);
	/** Da dire nel gioco appena riaperta la partita. */
	bool bTellContinued = false;

private:
	void OnCreateDone(FName Name, bool bOk);
	void OnFindDone(bool bOk);
	void OnJoinDone(FName Name, EOnJoinSessionCompleteResult::Type Result);
	void OnInviteAccepted(bool bOk, int32 User, FUniqueNetIdPtr Who, const FOnlineSessionSearchResult& Result);
	void OnDestroyThenHost(FName Name, bool bOk);
	void OnNetworkFailure(UWorld* World, class UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error);
	void OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);
	void CreateNow();
	void TryRejoin();
	FString LastAddress;
	double RejoinUntil = 0.0;
	int32 RejoinTurn = 0;
	FVector BackSpot = FVector::ZeroVector;
	bool bBackSpot = false;
	IOnlineSessionPtr Sessions() const;

	TSharedPtr<FOnlineSessionSearch> Search;
	TArray<FFound> Found;
	bool bSearching = false;
	bool bBusy = false;
	FDelegateHandle CreateHandle, FindHandle, JoinHandle, InviteHandle, DestroyHandle;
};
