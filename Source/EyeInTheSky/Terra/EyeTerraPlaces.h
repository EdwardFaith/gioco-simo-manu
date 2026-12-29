// EYE IN THE SKY - TERRA: i luoghi vivi.
//
// Il generatore scrive i blocchi dei luoghi (avamposti, covi, basi celesti,
// metro: EyeTerraGenPlaces.cpp). Questo attore li fa VIVERE
// quando ti avvicini (entro 220 m; spariscono oltre i 400):
//  - AVAMPOSTO DEI BANDITI: banditi di guardia e un mercante. Non sparano se
//    non spari tu; se li provochi se lo ricordano.
//  - COVO DEI BANDITI: banditi e bruti ostili, il bunker pieno di casse.
//  - AVAMPOSTO DEI SOPRAVVISSUTI: gente da reclutare, un mercante.
//  - BASE CELESTE: guardiani celesti e una Ruota; la guglia bianca che sale
//    oltre il cielo (mesh, visibile da lontano).
//  - METRO: tre mercanti alle bancarelle (armaiolo, elettricista, bottegaio),
//    sopravvissuti sul marciapiede.
// Gli SCHERMI GIGANTI della citta' (all'ingresso della
// metro e nella sala) proiettano i video della cartella dei video
// (I:/portfolio/video gioco, o -EyeVideos="cartella"): due alla volta, i piu'
// vicini, con l'audio.
// Ricorda i luoghi visti (mappa), chi e' arrabbiato con te, chi e' morto.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "EyeTerraPlaces.generated.h"

class AEyeTerraEnemy;
class AEyeSurvivor;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMediaPlayer;
class UMediaTexture;
class UFileMediaSource;
class UMediaSoundComponent;
class UAudioComponent;
enum class EEyeEnemyKind : uint8;

struct FEyeScreen
{
	FVector Pos = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator;
	FVector2D Size = FVector2D(1600.f, 900.f);
	UStaticMeshComponent* Mesh = nullptr;
	UMaterialInstanceDynamic* Mid = nullptr;
	UMediaSoundComponent* Sound = nullptr;
	int32 Video = 0;
	int32 Slot = INDEX_NONE;   // quale lettore lo sta proiettando
	uint64 Place = 0;
	int32 Hp = 4;              // colpi che regge
	bool bBroken = false;      // rotto: nero, muto, per sempre
};

UCLASS()
class EYEINTHESKY_API AEyeTerraPlaces : public AActor
{
	GENERATED_BODY()

public:
	/** Gli schermi con i video: tolti su richiesta dell'utente (rimettere true per riaverli). */
	static constexpr bool bScreensOn = false;

	AEyeTerraPlaces();
	static AEyeTerraPlaces* Get(const UObject* WorldContext);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Che bottino c'e' nelle casse qui (dipende dal luogo). */
	EyeItems::ELoot LootTableAt(const FVector& P) const;
	void OnProvoked(AEyeTerraEnemy* E);
	void OnNpcDied(AEyeTerraEnemy* E, AActor* Killer);

	/** Il luogo di quel tipo piu' vicino (fra quelli entro ~1 km, o fra quelli conosciuti). */
	bool FindNearest(EyeTerra::EPlace Type, const FVector& From, EyeTerra::FPlace& Out, bool bKnownOnly = false) const;
	/** Il luogo in cui sei (o nullptr). */
	const EyeTerra::FPlace* PlaceAt(const FVector& P, float Margin = 0.f) const;
	const TMap<uint64, EyeTerra::FPlace>& GetKnown() const { return Known; }
	bool IsVisited(uint64 Id) const { return Visited.Contains(Id); }
	/** Uno schermo fisso (la TV nella nave): proietta i video come gli altri. */
	USceneComponent* AddFixedScreen(const FVector& Pos, const FRotator& Rot, const FVector2D& Size);
	bool IsAngry(uint64 Id) const { return Angry.Contains(Id); }
	int32 CountVisited(EyeTerra::EPlace Type) const;
	/** Il ragno te lo segna sulla mappa. */
	void Reveal(const EyeTerra::FPlace& P) { Known.Add(P.Id, P); }
	static FVector PlaceLocation(const EyeTerra::FPlace& P);
	int32 GetVideoCount() const { return Videos.Num(); }
	int32 GetScreenCount() const { return Screens.Num(); }
	int32 GetPlayingCount() const;
	/** Per i test: che video va, a che punto, in che stato. */
	FString GetVideoDebug() const;
	/** Lo schermo vivo piu' vicino (per i test e il ragno). */
	bool GetNearestScreen(const FVector& From, FVector& OutPos) const;
	/** Un colpo contro gli schermi: true se ne prende uno prima di MaxDist (OutDist = distanza). */
	bool HitScreens(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist);
	/** Un'esplosione rompe gli schermi vicini. */
	void BreakScreensNear(const FVector& Center, float Radius);
	/** (Claude di Manu) Le meraviglie sospese sono solide (Terra/EyeSolid.cpp). */
	bool PushWonders(FVector& Center, float Radius);
	/** Per le prove: la meraviglia piu' vicina (il cuore). */
	bool NearestWonder(const FVector& From, FVector& OutPos) const;

private:
	struct FActive
	{
		EyeTerra::FPlace P;
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Npcs;
		TArray<USceneComponent*> Roots;
		bool bSpawned = false;
	};
	/** (Claude di Manu) chi deve ancora nascere: uno per fotogramma (tutto il campo insieme fermava il gioco per un decimo di secondo) */
	struct FWaiting { uint64 Place; EEyeEnemyKind Kind; FVector At; uint8 Team; bool bHostile, bArmed; float HomeR; uint8 Trader; };
	TArray<FWaiting> Waiting;
	void SpawnWaiting();

	void RefreshNear(const FVector& PlayerPos);
	void Activate(FActive& A);
	void Deactivate(FActive& A);
	AEyeTerraEnemy* SpawnNpc(FActive& A, EEyeEnemyKind Kind, float VX, float VY, float FloorZ, uint8 Team, bool bHostile, bool bArmed, float HomeRadius, uint8 TraderKind = 0);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough = 0.7f, float Metal = 0.f, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	USceneComponent* NewRoot(const FVector& At, const FRotator& Rot = FRotator::ZeroRotator);
	void BuildSpire(const EyeTerra::FPlace& P);
	/** (Claude di Manu) Sopra i monoliti, una per fazione (Terra/EyeWonders.cpp): l'occhio meccanico, la ruota degli occhi, il bozzolo;
	 *  attorno gira un anello, e piu' in la' i piccoli. Si rompono a cubetti; finito il cuore, viene giu' tutto. */
	void BuildWonder(const EyeTerra::FPlace& P);
	void UpdateWonders(float Dt);
	struct FWonderShape
	{
		USceneComponent* Root = nullptr; FVector Base = FVector::ZeroVector; FRotator Spin = FRotator::ZeroRotator; float Bob = 0.f; float Phase = 0.f;
		UStaticMeshComponent* Mesh = nullptr;       // il modello intero (nascosto quando e' aperto a cubetti)
		TWeakObjectPtr<class UEyeBlockMesh> Body;   // i suoi cubetti, dopo il primo colpo
		int32 Group = -1;                           // la meraviglia di cui fa parte: l'indice del suo cuore (-1: la luce di un'antenna)
		uint8 Style = 0;
		float Reach = 0.f;                          // quanto e' grande (raggio)
		bool bGone = false, bBitten = false;        // bitten: fra un attimo si guarda che cosa non si regge piu'
	};
	bool HitWonders(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist);
	void BlastWonders(const FVector& Center, float Radius);
	bool OpenWonder(FWonderShape& S);
	void BiteWonder(int32 I, const FVector& At, float Radius);
	void FallWonder(int32 I, const FVector& From);
	void TestWonders(float Dt);   // -EyeMeraviglieTest
	TArray<FWonderShape> WonderShapes;
	float WonderTime = 0.f;
	void AddScreen(FActive& A, const FVector& Pos, const FRotator& Rot, const FVector2D& Size, bool bPoles);
	void UpdateScreens(const FVector& PlayerPos);
	void BreakScreen(int32 Index);
	void NextVideo();
	FActive Fixed;   // gli schermi che non appartengono a un luogo (la TV della nave)
	void FindVideos();

	TMap<uint64, FActive> Active;
	TMap<uint64, EyeTerra::FPlace> Known;
	TSet<uint64> Visited;
	TSet<uint64> Angry;
	TMap<uint64, int32> Dead;
public:
	/** (Claude di Simo) Il luogo ha un padrone nuovo: la prossima volta la guarnigione e' di nuovo intera. */
	void Regarrison(uint64 Id) { Dead.Remove(Id); }
private:
	/** I posti dove e' gia' parcheggiato un veicolo (una volta sola: poi e' tuo, lo porti dove vuoi). */
	TSet<uint64> VehicleSpawned;
	void ParkVehicle(const EyeTerra::FPlace& P);
	TSet<uint64> Spires;
	TSet<uint64> Wonders;
	TArray<EyeTerra::FPlace> Near;
	FVector NearCenter = FVector(1e12);
	float Timer = 0.f;
	float ScreenTimer = 0.f;

	TArray<FEyeScreen> Screens;
	TArray<FString> Videos;
	UPROPERTY() TArray<TObjectPtr<UMediaPlayer>> Players;
	UPROPERTY() TArray<TObjectPtr<UMediaTexture>> Textures;
	UPROPERTY() TArray<TObjectPtr<UFileMediaSource>> Sources;
	TArray<int32> SlotScreen;   // per ogni lettore: lo schermo (indice) o -1
	TArray<int32> SlotVideo;
	int32 CurrentVideo = 0;          // il video che passa su TUTTI gli schermi, uno alla volta
	bool bVideoOpen = false;
	double VideoOpenedAt = 0.0;
	TSet<FIntVector> BrokenScreens;  // gli schermi rotti restano rotti (chiave = posizione in metri)
};
