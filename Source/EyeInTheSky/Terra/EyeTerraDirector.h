// EYE IN THE SKY - TERRA: il regista del pianeta di partenza.
//
// Accende il mondo (cielo malato, nebbia, luce bassa, colori spenti), tiene
// vivi i dintorni (margherite dolenti, predoni, ragni, esseri celestiali
// secondo il bioma), muove i proiettili nemici (traccianti che si schivano),
// lascia cadere munizioni, annuncia i biomi, suona l'ambiente. La guerra in
// cielo e i colossi all'orizzonte sono attori a parte (EyeSkyWar, EyeColossus).
// Nasconde la NAVE: ce ne sono pochissime, lontane, in fondo a un cratere.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraEnemy.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeGiantNet.h"
namespace EyeItems { struct FInventory; struct FStack; }
#include "EyeTerraDirector.generated.h"

class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UVolumetricCloudComponent;
class UAudioComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class AEyeSurvivor;

struct FEyeBullet
{
	FVector Pos;
	FVector Vel;
	float Damage;
	float Life;
	TWeakObjectPtr<AActor> Owner;
	FLinearColor Color = FLinearColor(1.f, 0.45f, 0.12f);
	float Explode = 0.f;   // raggio dell'esplosione all'impatto (0 = niente)
	bool bFriendly = false; // sparato da un tuo alleato: non ti colpisce
	bool bCosmetic = false; // in rete, da chi entra: solo da vedere (il colpo vero lo calcola chi ospita)
	int8 Faction = -1;      // (Manu) sparato da un soldato della folla di questa fazione: non colpisce i suoi (giocatori e soldati)
	uint8 Rite = 0;         // (Claude di Simo) 1 = luce dei Fedeli (buca i muri), 2 = acido degli Fnord (fa l'arco e lascia la pozza)
	float Pierce = 260.f;   // quanti cm di muro puo' ancora bucare
};

/** (Claude di Simo) una pozza d'acido: brucia chi ci sta dentro e mangia i blocchi (Terra/EyeFactionShot.cpp). */
struct FEyeAcidPool
{
	FVector Pos = FVector::ZeroVector, N = FVector::UpVector;
	float R = 100.f, Damage = 0.f, Life = 3.f, Next = 0.12f, Look = 0.f;
	int32 Eat = 3;
	int8 Faction = 2;
	bool bOnlyShow = false;
	TWeakObjectPtr<AActor> By;
};

struct FEyePickup
{
	FVector Pos;
	int32 Type;   // 0 colpi rivoltella, 1 cartucce, 2 colpi mitra, 3 granate, 4 siringa, 10+ risorse (EyeItems)
	int32 Count = 1;
	float Age;
	UStaticMeshComponent* Mesh;
	float FallVel = 0.f;
};

UCLASS()
class EYEINTHESKY_API AEyeTerraDirector : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraDirector();

	static AEyeTerraDirector* Get(const UObject* WorldContext);
	/** Il giocatore e' sotto il terreno naturale (metro, grotte)? */
	bool IsUnderground() const { return bUnderground; }
	/** Casa: entro 110 m dal bunker non arriva nessuno di ostile (ne' ondate, ne' bande, ne' celesti, ne' artiglieria). */
	bool IsSafeZone(const FVector& P, float Extra = 0.f) const;
	/** Il primo minuto: tempo per guardarsi attorno, provare armi, poteri e veicoli. */
	bool IsGrace() const { return Time < 60.f; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void FireBullet(const FVector& Start, const FVector& Vel, float Damage, AActor* Shooter, const FLinearColor& Color = FLinearColor(1.f, 0.45f, 0.12f), float Explode = 0.f, int32 Faction = -1, uint8 Rite = 0);
	/** (Claude di Simo) il soldato di una fazione senza armi: luce (Side 1) o acido (Side 2). */
	void FireRite(const FVector& From, const FVector& At, int32 Side, float Damage, AActor* Shooter, float SpreadDeg, int32 Faction = -1);
	void SpillAcid(const FVector& At, const FVector& N, float R, float Damage, AActor* By, int32 Faction, bool bOnlyShow);
	int32 NumPools() const { return Pools.Num(); }
	void SpawnPickup(const FVector& Pos, int32 Type);
	/** Una risorsa per terra (EyeItems::EItem). */
	void SpawnItem(const FVector& Pos, int32 Item, int32 Count);
	/** Il relitto (la nave caduta): si saccheggia una volta. */
	bool IsWreckLooted() const { return bWreckLooted; }
	AEyeTerraEnemy* SpawnEnemy(EEyeEnemyKind Kind, const FVector& Feet, uint8 WildForm = 0);
	/** In rete, da chi entra: un proiettile nemico sparato dal server, solo da vedere. */
	void FireCosmetic(const FVector& Start, const FVector& Vel, const FLinearColor& Color, float Explode, uint8 Rite = 0);

	/** Il bioma in cui e' il giocatore (per HUD e colori). */
	EyeTerra::EBiome GetBiome() const { return CurrentBiome; }
	FVector GetShipLocation() const { return ShipLocation; }
	bool IsShipFound() const { return bShipFound; }
	int32 CountEnemies(bool bHostileOnly) const;

	/** Prova di scena: niente nemici nuovi. */
	bool bSpawning = true;
	/** Fermo tempo: i proiettili nemici rallentano (secondi che restano). */
	float SlowMo = 0.f;

private:
	void SetupEnvironment();
	void UpdateEnvironment(float Dt, AEyeSurvivor* Player);
	void UpdateSpawns(float Dt, AEyeSurvivor* Player);
	void UpdateBullets(float Dt, AEyeSurvivor* Player);
	void UpdateAcid(float Dt);
	TArray<FEyeAcidPool> Pools;
	float RiteBudget = 8.f;   // quanti buchi al secondo possono fare in tutto
	void UpdatePickups(float Dt, AEyeSurvivor* Player);
	void UpdateShip(float Dt, AEyeSurvivor* Player);
	void BuildShip();
	bool FindSpawnSpot(const FVector& Around, float MinDist, float MaxDist, FVector& Out) const;

	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SunDisc;
	UPROPERTY() TObjectPtr<class UMaterialParameterCollection> PlanetMPC;
	/** (Claude di Manu) L'ORIZZONTE (M_Horizon): dove i blocchi non sono caricati c'e' foschia, non il vuoto. */
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> HorizonMat;
	float HorizonFar = 17600.f, HorizonGoal = 17600.f, HorizonTimer = 0.f, HorizonUp = 0.f;
	void UpdateHorizon(float Dt, const FVector& Cam, const FLinearColor& Haze);
	/** (Claude di Manu) IL FILTRO su tutto il gioco (M_Filtro, Tools/build_filtro_material.py): 0 = niente, poi le prove. */
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> FilterMat;
	int32 FilterOn = 0;
	void UpdateFilter(AEyeSurvivor* Player);
public:
	static constexpr int32 NumFilters = 6;
	static const TCHAR* FilterName(int32 I);
	static int32 GetFilter();
	static void SetFilter(int32 I, bool bSave = false);
private:
	UPROPERTY() TObjectPtr<USceneComponent> Ship;
	UPROPERTY() TObjectPtr<UPointLightComponent> ShipBeacon;

	TArray<FEyeBullet> Bullets;
	TArray<FEyePickup> Pickups;

	EyeTerra::EBiome CurrentBiome = EyeTerra::EBiome::Num;
	float BiomeTimer = 0.f;
	FLinearColor FogColor = FLinearColor(0.3f, 0.25f, 0.15f);
	FLinearColor FogTarget = FogColor;
	float FogDensityTarget = 0.013f;
	float SpawnTimer = 2.f;
	float WildlifeTimer = 6.f;
	float WaveTimer = 70.f;
	float CelestialTimer = 90.f;
	float BellTimer = 30.f;
	float MournTimer = 10.f;
	float SmokeTimer = 0.f;
	float SmokeRefresh = 0.f;
	bool bUnderground = false;   // nella metro, nelle grotte: l'occhio non deve aprirsi troppo
	float ExposureBias = 0.f;
	float NightGrade = 0.f, WetGrade = 0.f, ShadeGrade = 0.f;
	static constexpr float BaseSaturation = 0.86f;
	float SkyRefresh = 0.f;
	FVector ShipLocation = FVector::ZeroVector;
	bool bShipFound = false;
	bool bShipBuilt = false;
	bool bWreckLooted = false;
	float GangTimer = 120.f;
	/** GUERRA DELLE FAZIONI: sui pianeti tenuti da una fazione arrivano squadre che si sparano. */
	float WarTimer = 30.f;
	void UpdateWar(float Dt, AEyeSurvivor* Player);
public:
	void SpawnSquad(int32 Faction, const FVector& At, const FVector& Goal, bool bFriendly, int32 Count);
private:
	float Time = 0.f;
	float CleanTimer = 0.f;
	// in rete: attorno a chi mettere i nemici (a turno fra i giocatori)
	TWeakObjectPtr<AEyeSurvivor> SpawnFor;
	float SpawnTurnTimer = 0.f;
	int32 SpawnTurn = 0;
};

/** La modalita' del pianeta di partenza: si nasce a piedi, nelle rovine. */
UCLASS()
class EYEINTHESKY_API AEyeTerraGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEyeTerraGameMode();
	virtual void StartPlay() override;
	/** Chi entra a partita iniziata riceve i blocchi gia' cambiati. */
	virtual void PostLogin(APlayerController* NewPlayer) override;
	/** (Claude di Manu) chi esce porta via le sue navi. */
	virtual void Logout(AController* Exiting) override;
};

/** Il controllore: morte e ciclo, la nave, i comandi di prova. */
UCLASS()
class EYEINTHESKY_API AEyeTerraController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyeTerraController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float DeltaTime) override;
	/** (Claude di Simo) il controller passa da qui: Terra/EyePad traduce i pulsanti nei tasti del gioco. */
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	// --- Menu (Net/EyeMenu) ---
	void OpenEyeMenu(bool bPause);
	void CloseEyeMenu();
	bool IsEyeMenuOpen() const { return EyeMenu.IsValid(); }

	// --- Rete (Net/EyeNet.cpp) ---
	/** Un colpo a qualcosa che comanda un altro computer. */
	UFUNCTION(Server, Reliable) void Server_Hit(AActor* Target, const FEyeNetHit& Hit);
	UFUNCTION(Client, Reliable) void Client_Hit(AActor* Target, const FEyeNetHit& Hit);
	/** Blocchi cambiati da chi e' entrato. */
	UFUNCTION(Server, Reliable) void Server_Voxels(const TArray<uint8>& Data);
	/** Blocchi cambiati prima che entrassi. */
	UFUNCTION(Client, Reliable) void Client_Voxels(const TArray<uint8>& Data);
	/** (Claude di Simo) I blocchi arrivati prima che il mondo fosse costruito qui (prima si perdevano). */
	TArray<TArray<uint8>> EarlyVoxels;
	void FlushEarlyVoxels();
	/** Le tane nascoste: What 0 = vicina, 1 = svegliata, 2 = vinta (Terra/EyeHiddenLairs). */
	UFUNCTION(Client, Reliable) void Client_LairNews(uint8 What, uint8 Planet, uint8 Lair);
	/** (Claude di Simo) La folla delle battaglie, dritta a questo giocatore (il multicast ne lasciava passare 2 per aggiornamento). */
	UFUNCTION(Client, Unreliable) void Client_Horde(const TArray<uint8>& Data);
	UFUNCTION(Server, Unreliable) void Server_Boom(FVector_NetQuantize Center, float Radius);
	/** (Claude di Simo) Un pezzo dell'editor della nave-casa (messo o tolto, con lo stile). */
	UFUNCTION(Server, Reliable) void Server_ShipHit(int32 ShipOwner, float Amount, FVector_NetQuantize Local);
	UFUNCTION(Client, Reliable) void Client_ShipHit(float Amount, FVector_NetQuantize Local);
	/** (Claude di Simo) I MODELLI DELLA NAVE: chi e'entrato ha scelto un modello salvato (6-7-8 nell'editor), chi ospita lo monta. */
	UFUNCTION(Server, Reliable) void Server_ShipLayout(const TArray<FEyeNetShipEdit>& InPieces);
	/** Un'uccisione fatta da te (calcolata da chi comanda i nemici). */
	UFUNCTION(Client, Reliable) void Client_AddKill(int32 Points, const FString& How, bool bInnocent);
	/** Sei morto (Killer: chi ti ha ucciso, se e' un giocatore). */
	UFUNCTION(Server, Reliable) void Server_Died(AActor* Killer);
	/** Sali / scendi da un veicolo. */
	/** (Claude di Simo) la ruota dei veicoli: chi ospita fa arrivare il mezzo (Terra/EyeVehicleCall.cpp). */
	UFUNCTION(Server, Reliable) void Server_CallVehicle(uint8 Ride);
	/** (Claude di Simo) la discesa di chi rinasce (Terra/EyeFrontDrop.cpp): la vedono anche gli altri. */
	UFUNCTION(Server, Reliable) void Server_FrontScore(int32 Points);
	UFUNCTION(Server, Reliable) void Server_Drop(FVector_NetQuantize From, FVector_NetQuantize To);
	UFUNCTION(Client, Reliable) void Client_VehicleCalled(uint8 Ride, uint8 Code, float Meters);
	UFUNCTION(Server, Reliable) void Server_Drive(AActor* Vehicle, bool bEnter);
	/** (Claude di Simo) PASSEGGERI: mi siedo (o mi alzo) al posto Seat del veicolo. */
	UFUNCTION(Server, Reliable) void Server_Ride(AActor* Vehicle, int32 Seat, bool bOn);
	/** (Claude di Simo) il cannoniere del carro spara: il server lo gira a chi muove il carro. */
	UFUNCTION(Server, Reliable) void Server_GunnerFire(AActor* Vehicle, FVector_NetQuantizeNormal Dir);
	UFUNCTION(Client, Reliable) void Client_GunnerFire(AActor* Vehicle, FVector_NetQuantizeNormal Dir, AActor* Gunner);
	/** (Claude di Simo) un colpo sulla navetta di un altro giocatore: il server lo passa al suo padrone. */
	UFUNCTION(Server, Reliable) void Server_WingHit(int32 WingOwner, float Amount, FVector_NetQuantize At);
	UFUNCTION(Client, Reliable) void Client_WingHit(float Amount, FVector_NetQuantize At);
	/** Il veicolo che guidi: dove sta. */
	UFUNCTION(Server, Unreliable) void Server_VehicleState(AActor* Vehicle, const FEyeNetVehicle& State);
	/** Hai sparato: gli altri vedono e sentono. */
	UFUNCTION(Server, Unreliable) void Server_Shot(const FEyeNetShot& Shot);
	/** La nave-casa: lo stato di chi la guida. */
	UFUNCTION(Server, Unreliable) void Server_Ship(const FEyeNetShip& S);   // (Claude di Manu) dieci al secondo: Unreliable, ne arriva subito un'altra
	UFUNCTION(Server, Unreliable) void Server_ShipHoles(const FEyeNetShipHoles& H);
	/** La nave personale (una per giocatore): stato e aggancio al megazord. */
	UFUNCTION(Server, Unreliable) void Server_Wing(const FEyeNetWing& W);
	/** (Manu) GUERRA GALATTICA: un colpo a un soldato della folla (Terra/EyeHorde) da chi e' entrato. */
	UFUNCTION(Server, Unreliable) void Server_HordeHit(int32 Id, float Damage, FVector_NetQuantize Point, bool bBlast, float Radius, uint8 Blow, uint16 BlowForce, FVector_NetQuantizeNormal BlowDir);
	/** (Manu) Un ordine del generale (Terra/EyeGeneral: EyeGeneral::EOrder) dove guarda; Arg: la citta' per le offensive. */
	UFUNCTION(Server, Reliable) void Server_General(uint8 Order, FVector_NetQuantize At, FVector_NetQuantize From, int32 Arg, uint8 Faction);
	/** (Claude di Simo) I GIGANTI IN RETE (Terra/EyeGiant.cpp): un colpo, salire/scendere dalla testa, dove lo porti. */
	UFUNCTION(Server, Reliable) void Server_GiantHit(int32 Id, FVector_NetQuantize At, float Radius);
	/** (Claude di Simo) un colpo a un mostro gigante (Terra/EyeBeast.cpp). */
	UFUNCTION(Server, Reliable) void Server_BeastHit(int32 Id, FVector_NetQuantize At, float Damage);
	UFUNCTION(Server, Unreliable) void Server_GiantShot(int32 Id, uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To);   // (Claude di Manu)
	UFUNCTION(Server, Reliable) void Server_GiantPilot(int32 Id, bool bOn);
	UFUNCTION(Server, Unreliable) void Server_GiantMove(int32 Id, FVector_NetQuantize10 Pos, float Heading, float Phase, int8 HeadPitch);
	/** (Claude di Simo) LE NAVI PIRATA IN RETE (Space/EyeSpacePirates.cpp): un colpo (Kind 0 palla di cannone, 1 colpo/esplosione),
	 *  un pirata della ciurma colpito, l'arrembaggio coi rampini. Pos e' nella nave (mondo - Offset). */
	UFUNCTION(Server, Reliable) void Server_PirateHit(int32 Id, uint8 Kind, FVector_NetQuantize10 Local, float Damage, float Radius);
	UFUNCTION(Server, Reliable) void Server_PirateCrewHit(int32 Id, int32 Index, float Damage);
	UFUNCTION(Server, Reliable) void Server_PirateGrapple(int32 Id, int32 Slot);
	/** (Claude di Manu) LA MEMORIA IN DUE (Terra/EyeAdmirals.cpp): chi entra manda la sua storia, se e' piu' recente vince. */
	UFUNCTION(Server, Reliable) void Server_OfferWar(const TArray<uint8>& Data);
	/** (Claude di Simo) I CACCIA DELLE PATTUGLIE (Space/EyeSpaceHazards.cpp): una cannonata di chi e' entrato, un meteorite rotto. */
	UFUNCTION(Server, Reliable) void Server_FighterHit(int32 Id, FVector_NetQuantize At);
	UFUNCTION(Server, Reliable) void Server_RockBroken(int64 Key);
	/** (Claude di Simo) GLI ABITANTI (Terra/EyeCitizens.cpp): un colpo o un'esplosione di chi e' entrato. */
	UFUNCTION(Server, Reliable) void Server_CitizenHit(int32 Id, FVector_NetQuantize Point, bool bBlast, uint8 Blow, uint16 BlowForce, FVector_NetQuantizeNormal BlowDir);
	/** (Claude di Simo) F su un soldato ferito (Terra/EyeLiveFront.cpp). */
	UFUNCTION(Server, Reliable) void Server_Rescue(class AEyeTerraEnemy* E);
	/** (Claude delle costruzioni) pianta o toglie una carica su un generatore (Terra/EyeSabotage.cpp). */
	UFUNCTION(Server, Reliable) void Server_Sabotage(int32 Id, FVector_NetQuantize At, FVector_NetQuantizeNormal N, bool bPlant);
	UFUNCTION(Server, Reliable) void Server_CitizenBlast(FVector_NetQuantize Center, float Radius);
	/** (Claude di Simo) LA GUERRA NEL CIELO (Terra/EyeSkyWar.cpp): un colpo, il reattore che salta, il comando di un incrociatore. */
	UFUNCTION(Server, Reliable) void Server_SkyShot(FVector_NetQuantize At, bool bBig, float Power);
	UFUNCTION(Server, Reliable) void Server_CapBlow(int32 Idx);
	UFUNCTION(Server, Reliable) void Server_CapDispatch(int32 Idx);
	UFUNCTION(Server, Reliable) void Server_DeckImpact(int32 Idx, FVector_NetQuantize10 At, float Damage, float Radius);
	UFUNCTION(Server, Reliable) void Server_CapCommand(int32 Idx, bool bOn);
	UFUNCTION(Server, Unreliable) void Server_BaseMove(FVector_NetQuantize Pos, float Yaw);   // (Claude di Manu) la casa base guidata
	UFUNCTION(Server, Unreliable) void Server_CapMove(int32 Idx, FVector_NetQuantize10 Pos, FRotator Rot);
	/** (Claude di Simo) I BUCHI GIA' FATTI negli incrociatori del cielo (Sys 1), per chi entra. */
	UFUNCTION(Server, Reliable) void Server_WarHoles(uint8 Sys);
	UFUNCTION(Client, Reliable) void Client_WarHoles(uint8 Sys, const TArray<FEyeNetHole>& Holes);

	/** Prova automatica con foto: EyeTerraTest */
	UFUNCTION(Exec) void EyeTerraTest();
	UFUNCTION(Exec) void EyeGod();
	UFUNCTION(Exec) void EyeSpawn(int32 Kind);
	UFUNCTION(Exec) void EyeShip();
	/** Ora del giorno: 0 alba, 0.33 mezzogiorno, 0.64 tramonto, 0.8 notte */
	UFUNCTION(Exec) void EyeTime(float T);
	/** Dai risorse: EyeGive <cosa> <quante> (0 rottami .. 9 denti; -1 un po' di tutto) */
	UFUNCTION(Exec) void EyeGive(int32 Item, int32 Count);
	/** Vai al luogo: 0 avamposto banditi, 1 covo, 2 sopravvissuti, 3 base celeste, 4 metro */
	UFUNCTION(Exec) void EyeGo(int32 Place);
	/** Vai al bioma: 0 il mare, 1 le rovine antiche, 2 le montagne */
	UFUNCTION(Exec) void EyeGoBiome(int32 Kind);

private:
	TSharedPtr<class SEyeMenu> EyeMenu;
	TSharedPtr<class SWidget> MenuOverlay;
	void RunTest(float Dt);
	void GoToPlace(int32 Type, FRotator* OutLook = nullptr);
	bool GoToBiome(int32 Kind, FRotator& OutLook);
	void Shot(const FString& Name);
	bool bTest = false;
	float TestTime = 0.f;
	int32 TestStep = 0;
	int32 TestColossus = 0;
	FRotator TestLook = FRotator::ZeroRotator;
	FVector TestSpot = FVector::ZeroVector;
	int32 TestSub = 0;
	float LandStart = 0.f;
	/** -EyeWalkTest: la prova vera, senza teletrasporti: dal letto al garage, su per la rampa, fuori; poi su per lo scalone fino alla nave. */
	void RunWalk(float Dt);
	bool bWalk = false;
	int32 WalkIdx = -1, WalkFails = 0, ShipIdx = 0;
	float ShipT = 0.f;
	float WalkTime = 0.f, WalkStill = 0.f, WalkTotal = 0.f, WalkPause = 0.f;
	FVector WalkLast = FVector::ZeroVector;
	TArray<TWeakObjectPtr<class AEyeTerraEnemy>> TestLineup;
public:
	float GetDeadWait() const { return DeadWait; }
	/** (Claude di Manu) come in Battlefield: finito il conto si rinasce quando hai scelto (un clic su un posto, INVIO o SPAZIO); se non fai niente, da soli dopo un po'. */
	void SpawnNow() { bSpawnNow = true; }
	static float SpawnIdle();
private:
	float DeadWait = 0.f;
	bool bSpawnNow = false;
	bool bDeathMouse = false;   // (Claude di Manu) da morti si sceglie dove rinascere anche col mouse
};

/**
 * L'HUD: bussola in alto, vita in basso a sinistra, colpi in basso a
 * destra, combo, le parole del ragno, l'obiettivo, il segnalino. E i menu
 * (EyeTerraHUD.cpp): lo zaino del ragno con la fabbrica, i poteri e i
 * progetti (Tab), il mercante (F), la mappa (M).
 */
UCLASS()
class EYEINTHESKY_API AEyeTerraHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Text(const FString& S, float X, float Y, const FLinearColor& C, float Scale, bool bCenter = false);
	void DrawCarWheel(class AEyeSurvivor* P);   // (Claude di Simo) la ruota dei veicoli (Terra/EyeVehicleWheel.cpp)
	float TextWidth(const FString& S, float Scale);
	/** Un bottone: ritorna true se cliccato questo fotogramma. */
	bool Button(float X, float Y, float W, float H, const FString& Label, bool bEnabled, const FLinearColor& Accent);
	/** (Claude di Simo) i costi pezzo per pezzo: "ROTTAMI 2/3" verde se li hai, rosso se mancano. Ritorna la larghezza. */
	float CostLine(const EyeItems::FInventory& Inv, const TArray<EyeItems::FStack>& Cost, float X, float Y, float Scale);
	/** (Claude di Simo) un tasto disegnato come un tasto vero (riquadro chiaro, lettera scura). Ritorna la larghezza. */
	float KeyCap(const FString& Key, float X, float Y, float Scale);
	/** (Claude di Simo) una riga di aiuti "TASTO cosa  TASTO cosa", centrata in X. */
	void KeyHints(const TArray<TPair<FString, FString>>& Hints, float CX, float Y, float Scale);
	/** GRAFICHE DEI POTERI (Claude di Simo): il riquadro animato di ogni potere (Fiamma in fiamme, Gelo congelato...). bHot = scelto / sotto il mouse. */
	void PowerFrame(int32 Pw, float X, float Y, float W, float H, bool bHot, float Alpha = 1.f);
	/** Un bottone col riquadro del potere: true se cliccato. */
	bool PowerButton(int32 Pw, float X, float Y, float W, float H, const FString& Label, bool bEnabled);
	void DrawSplash(class AEyeSurvivor* P);
	void DrawBars(class AEyeSurvivor* P);
	float Bars = 0.f;
	void DrawGame(class AEyeSurvivor* P);
	void DrawSpiderMenu(class AEyeSurvivor* P);
	/** (Claude di Simo) il mezzo che guidi: la SAGOMA coi danni, le armi, i tasti (Terra/EyeVehicleHud.cpp). Vero = ne guidi uno. */
	bool DrawRide(class AEyeSurvivor* P);
	const AActor* RideOf = nullptr;   // solo per confronto
	float RideSince = 0.f;
	void DrawTradeMenu(class AEyeSurvivor* P);
	void DrawMap(class AEyeSurvivor* P);
	/** (Claude di Simo) Il quadro di comando di una luna e l'allarme quando cade (Terra/EyeMoonHUD.cpp). */
	bool DrawMoon(class AEyeSurvivor* P);
	/** FASE C: il telefono (O), le mete (Terra/EyePhone). */
	void DrawPhone(class AEyeSurvivor* P);
	/** (Claude di Manu) il computer di bordo: gli scontri di adesso (Terra/EyeBattleJump.cpp) */
	void DrawBattles(class AEyeSurvivor* P);
	/** (Claude di Manu) F7: gli operai, cosa ricostruire (Terra/EyeWorkers.cpp) */
	void DrawWorkers(class AEyeSurvivor* P);
	void DrawMarker(class AEyeSurvivor* P, const FVector& World, const FString& Label, const FLinearColor& C);
	/** Lo SCANNER della nave in volo (Claude di Simo): nemici, alleati, pericoli, obiettivi e pianeti. */
	void DrawScanner(class AEyeSurvivor* P);
	/** (Claude di Simo) LA MINIMAPPA a ologramma, in alto a destra (Terra/EyeMiniMap.cpp). MiniDrop: quanto scende cio' che stava li'. */
	void DrawMiniMap(class AEyeSurvivor* P);
	/** (Claude di Simo) IL VISORE DELLA FAZIONE: simboli al posto delle scritte (Terra/EyeVisor.cpp). */
	void DrawVisor(class AEyeSurvivor* P);
	void MiniMapTest(class AEyeSurvivor* P);
	float MiniDrop() const;
	// --- (Manu) LA GUERRA GALATTICA (Terra/EyeWarHUD.cpp) ---
public:
	/** Il puntino messo sulla mappa (falso = non c'e'). */
	bool GetPin(FVector& Out) const { Out = PinPos; return bPin; }
private:
	/** In gioco: la citta' contesa, i suoi punti, l'ondata, i punti comando, la ruota del generale. */
	void DrawWarGame(class AEyeSurvivor* P);
	/** (Claude di Manu) L'assalto spiegato: i quattro passi, il bersaglio, la freccia (Terra/EyeSiegeGuide.cpp). Vero = l'ha disegnato. */
	bool DrawSiegeGuide(class AEyeSurvivor* P);
	void DrawRectangle(class AEyeSurvivor* P);
	// (Claude di Simo) la Conquista multigiocatore (Terra/EyeFrontlineHud.cpp)
	void DrawFrontline(class AEyeSurvivor* P);
	void DrawFrontMap(class AEyeSurvivor* P, float X, float Y, float Size, int32 Pick);
	void DrawSquad(class AEyeSurvivor* P, float X, float Y, float W);
	/** (Claude di Simo) i compagni con un nome (Terra/EyeMates.cpp). */
	void DrawMates(class AEyeSurvivor* P);
	void DrawLiveFront(class AEyeSurvivor* P);
	void DrawRoles(class AEyeSurvivor* P);
	void DrawSight(class AEyeSurvivor* P, float CX, float CY);
	void DrawFrontDeath(class AEyeSurvivor* P, float Wait);
	/** Nella mappa 3D: le citta' e i punti sul globo (Proj: lon/lat -> schermo, profondita'). */
	void DrawWarGlobe(class AEyeSurvivor* P, int32 Planet, TFunctionRef<void(const FVector&, const FLinearColor&, const FString&, float)> Mark);
	/** Nella mappa: il pannello della GUERRA GALATTICA (pianeti, citta', offensive, ordini). Vero = occupa lo schermo. */
	bool DrawWarPanel(class AEyeSurvivor* P, int32 Planet);
	/** (Claude di Manu) Il tabellone della conquista (Terra/EyeWarMap.cpp). */
	bool DrawWarMap(class AEyeSurvivor* P, int32 Planet);
	int32 WarMapPage = 0;      // 0 il globo, 1 la galassia
	int32 WarMapCity = -1;     // la citta' scelta sulla mappa della guerra
	// la mappa 3D (Terra/EyePlanetMap)
	int32 MapPlanet = -1;
	float MapYaw = 0.f, MapPitch = 0.f, MapZoom = 1.f, MapLastTime = -10.f;
	bool bMapDrag = false;
	float MapDragX = 0.f, MapDragY = 0.f;
	// (Manu) IL PUNTINO: un clic sul globo lo mette, il tasto destro lo toglie; in gioco e' un segno con la distanza
	bool bPin = false;
	FVector PinPos = FVector::ZeroVector;
	FString PinName;
	float MapPressX = 0.f, MapPressY = 0.f, MapPressTime = -10.f;
	void SetPin(const FVector& World, const FString& Name);
	void DrawPin(class AEyeSurvivor* P);
	/** (Claude di Simo) la lista amici (F10): chi segni si vede sempre. */
	void DrawFriendList(class AEyeSurvivor* P);
	/** (Claude di Simo) il cartello delle ricompense (Terra/EyeReward). */
	bool DrawPodium(class AEyeSurvivor* P);
	bool DrawStory(class AEyeSurvivor* P);   // (Claude di Manu) la campagna: avvio, telecamere, sottotitoli (Terra/EyeStory.cpp)
	bool DrawWarEnd(class AEyeSurvivor* P);   // (Claude di Manu) la classifica della guerra finita, e chi e' sconfitto (Terra/EyeWarEnd.cpp)
	bool DrawReplay(class AEyeSurvivor* P);   // (Claude di Simo) il film della tua morte (Terra/EyeFrontlineHud.cpp)
	float DrawReward(class AEyeSurvivor* P);   // fin dove arriva (0 = niente cartello): i messaggi stanno sotto
	float Fade = 1.f;
	float U = 1.f;
	float MouseX = 0.f, MouseY = 0.f;
	bool bClick = false;
	FString Tooltip;
	int32 ArsenalSlot = 0;   // la pagina ARSENALE: quale posto (1-8) si guarda
};
