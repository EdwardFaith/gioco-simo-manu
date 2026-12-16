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
};

struct FEyePickup
{
	FVector Pos;
	int32 Type;   // 0 colpi rivoltella, 1 cartucce, 2 colpi mitra, 3 granate, 4 siringa, 10+ risorse (EyeItems)
	int32 Count = 1;
	float Age;
	UStaticMeshComponent* Mesh;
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
	/** I primi 7 minuti: tempo per guardarsi attorno, provare armi, poteri e veicoli. */
	bool IsGrace() const { return Time < 420.f; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void FireBullet(const FVector& Start, const FVector& Vel, float Damage, AActor* Shooter, const FLinearColor& Color = FLinearColor(1.f, 0.45f, 0.12f), float Explode = 0.f);
	void SpawnPickup(const FVector& Pos, int32 Type);
	/** Una risorsa per terra (EyeItems::EItem). */
	void SpawnItem(const FVector& Pos, int32 Item, int32 Count);
	/** Il relitto (la nave caduta): si saccheggia una volta. */
	bool IsWreckLooted() const { return bWreckLooted; }
	AEyeTerraEnemy* SpawnEnemy(EEyeEnemyKind Kind, const FVector& Feet);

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
	UPROPERTY() TObjectPtr<UAudioComponent> WindLoop;
	UPROPERTY() TObjectPtr<UAudioComponent> DroneLoop;
	UPROPERTY() TObjectPtr<UAudioComponent> WarLoop;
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
	float WaveTimer = 70.f;
	float CelestialTimer = 90.f;
	float BellTimer = 30.f;
	float MournTimer = 10.f;
	float SmokeTimer = 0.f;
	float SmokeRefresh = 0.f;
	bool bUnderground = false;   // nella metro, nelle grotte: l'occhio non deve aprirsi troppo
	float ExposureBias = 0.f;
	static constexpr float BaseSaturation = 0.86f;
	float SkyRefresh = 0.f;
	FVector ShipLocation = FVector::ZeroVector;
	bool bShipFound = false;
	bool bShipBuilt = false;
	bool bWreckLooted = false;
	float GangTimer = 120.f;
	float Time = 0.f;
	float CleanTimer = 0.f;
};

/** La modalita' del pianeta di partenza: si nasce a piedi, nelle rovine. */
UCLASS()
class EYEINTHESKY_API AEyeTerraGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEyeTerraGameMode();
	virtual void StartPlay() override;
};

/** Il controllore: morte e ciclo, la nave, i comandi di prova. */
UCLASS()
class EYEINTHESKY_API AEyeTerraController : public APlayerController
{
	GENERATED_BODY()

public:
	AEyeTerraController();
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Prova automatica con foto: EyeTerraTest */
	UFUNCTION(Exec) void EyeTerraTest();
	UFUNCTION(Exec) void EyeGod();
	UFUNCTION(Exec) void EyeSpawn(int32 Kind);
	UFUNCTION(Exec) void EyeShip();
	/** Ora del giorno: 0 alba, 0.33 mezzogiorno, 0.64 tramonto, 0.8 notte */
	UFUNCTION(Exec) void EyeTime(float T);
	/** Dai risorse: EyeGive <cosa> <quante> (0 rottami .. 12 denti; -1 un po' di tutto) */
	UFUNCTION(Exec) void EyeGive(int32 Item, int32 Count);
	/** Vai al luogo: 0 avamposto banditi, 1 covo, 2 sopravvissuti, 3 base celeste, 4 supermercato, 5 metro */
	UFUNCTION(Exec) void EyeGo(int32 Place);
	/** Vai al bioma: 0 il mare (e la battaglia navale), 1 le fabbriche della Edward, 2 le montagne */
	UFUNCTION(Exec) void EyeGoBiome(int32 Kind);

private:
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
	float DeadWait = 0.f;
};

/**
 * L'HUD: bussola in alto, vita/fame/sete in basso a sinistra, colpi in basso a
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
	float TextWidth(const FString& S, float Scale);
	/** Un bottone: ritorna true se cliccato questo fotogramma. */
	bool Button(float X, float Y, float W, float H, const FString& Label, bool bEnabled, const FLinearColor& Accent);
	void DrawGame(class AEyeSurvivor* P);
	void DrawSpiderMenu(class AEyeSurvivor* P);
	void DrawTradeMenu(class AEyeSurvivor* P);
	void DrawMap(class AEyeSurvivor* P);
	void DrawMarker(class AEyeSurvivor* P, const FVector& World, const FString& Label, const FLinearColor& C);
	void BuildMap(class AEyeSurvivor* P);
	float Fade = 1.f;
	float U = 1.f;
	float MouseX = 0.f, MouseY = 0.f;
	bool bClick = false;
	FString Tooltip;
	TArray<FLinearColor> MapColors;
	FVector MapCenter = FVector(1e12);
	float MapScale = 0.f;
};
