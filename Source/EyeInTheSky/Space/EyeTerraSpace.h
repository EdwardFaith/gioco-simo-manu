// EYE IN THE SKY - TERRA, LO SPAZIO (stessa mappa, niente caricamenti).
//
// Salendo con la nave-casa sopra ~1,5 km il cielo sfuma nel nero e compaiono
// le stelle (AEyeTerraSky chiede SpaceAlpha e SpaceLook). La nave-casa non
// carica piu' la mappa Universe: lo spazio e' qui, sopra Terra.
//
// Nello spazio:
//  - arrivano NAVI PIRATA a blocchi (EyeSpacePirates) che si affiancano e
//    sparano bordate;
//  - la nave-casa ha 4 cannoni per fianco: seduto in plancia Q spara la bordata
//    a sinistra, E a destra (ricarica 4 s). Il mouse alza o abbassa il tiro;
//  - una nave pirata IN AVARIA si abborda: in piedi nella nave-casa, F. Sul
//    ponte pirata si combatte la ciurma; F per tornare a casa. Il bottino
//    (denti, polvere, cristalli) va nello zaino.
//
// L'attore si crea da solo la prima volta che il cielo chiede SpaceAlpha.
// Nei file di Terra ci sono solo agganci piccoli, segnati "// SPAZIO".
// Prova automatica: avviare il gioco con -EyeSpaceTest (salva 3 foto e chiude).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeTerraSpace.generated.h"

class AEyeSpacePirateShip;
class AEyeSurvivor;
class AEyeTerraBase;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
struct FEyeSkyLook;
namespace EyeTerra { enum class EPlanetLook : uint8; }

/** Una palla di cannone in volo. */
struct FEyeCannonball
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	float Life = 0.f;
	bool bFromPlayer = false;
	int32 Pierced = 0;   // (Claude di Simo) vetri, assi, foglie sfondati (la palla passa e va avanti)
	TWeakObjectPtr<class AEyeSpacePirateShip> FromPirate;   // (Edward) le palle dei pirati colpiscono anche i pirati delle altre fazioni
	UStaticMeshComponent* Mesh = nullptr;
};

UCLASS()
class EYEINTHESKY_API AEyeTerraSpace : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraSpace();

	/** Lo spazio di questa mappa (lo crea la prima volta, solo nella mappa di Terra). */
	static AEyeTerraSpace* Get(const UObject* Ctx);
	/** La ricarica delle bordate della nave-casa: 0 appena sparato, 1 pronte. */
	float GetBroadside01(int32 SideSign) const;

	/** 0 = cielo, 1 = spazio: dalla quota della camera. */
	static float SpaceAlpha(const UObject* Ctx);
	/** (Claude di Simo) 1 su una luna (niente aria: il cielo e' nero anche a terra), 0 altrove. Per il cielo usare SkyAlpha. */
	static float MoonAlpha(const UObject* Ctx);
	static float SkyAlpha(const UObject* Ctx);
	/** Come appare il mondo nello spazio (nero, stelle, sole bianco). */
	static FEyeSkyLook SpaceLook();
	/** In ORBITA (camera sopra 2,5 km, si esce sotto 2,1 km, sopra le nuvole): il mondo a blocchi si spegne e il pianeta
	 *  sotto diventa una sfera, come gli altri. */
	static bool InOrbit(const UObject* Ctx);
	/** SPAZIO LIBERO: in orbita la sfera del pianeta sta ferma nel mondo e ci si vola intorno (anche sotto).
	 *  true = attiva, col centro e il raggio della sfera. */
	static bool GetFreeOrbit(const UObject* Ctx, FVector& OutCenter, double& OutRadius);
	// (Claude di Manu) LE COORDINATE FRA GIOCATORI: a terra si sta nel mondo a blocchi (piatto), in orbita sulla sfera del pianeta.
	/** In che spazio e' questo computer: -1 il mondo a blocchi, altrimenti la sfera di quel pianeta. Viaggia con ogni posizione. */
	static int32 FreePlanet(const UObject* Ctx);
	/** Porta una posizione dallo spazio di un altro giocatore al mio (OutTurn: come gira). Falso: era gia' giusta cosi'. */
	static bool Rebase(const UObject* Ctx, int32 From, FVector& P, FQuat& OutTurn);
	/** Sono a bordo della nave di un altro: passo nello spazio in cui sta lei (senza spostare niente). */
	static void FollowSpace(const UObject* Ctx, int32 Space);
	void EnterSphere(int32 Here, double A, double B, const FVector2D& Flat);
	/** Si esce dallo spazio libero senza spostare niente (chi rinasce a terra dopo la morte nello spazio). */
	static void ForgetFreeOrbit(const UObject* Ctx);
	/** La quota di un punto: dalla sfera nello spazio libero, se no la Z. */
	static float AltitudeOf(const UObject* Ctx, const FVector& P);
	static constexpr float OrbitIn = 250000.f;
	static constexpr float OrbitOut = 210000.f;
	/** Lo strato di nuvole (fra 1,6 e 1,9 km): da sopra copre il mondo che si accende e si spegne. */
	static constexpr float CloudZ = 160000.f;
	/** La nave-casa e' piu' veloce nel vuoto. */
	static float SpeedScale(const UObject* Ctx);
	/** In plancia, nello spazio, Q/E sono le bordate: il corpo non le usa per poteri e calci. */
	static bool OwnsHelmKeys(const AEyeSurvivor* S);
	/** (Claude di Manu) sei a una postazione di un incrociatore (capsula, infermeria, armeria, sbarco, timone) o accanto alla
	 *  navetta posata: F e' suo, non del compagno che ti sta davanti. */
	static bool OwnsUseKey(const AEyeSurvivor* S);
	friend void EyeSpacePhotos(AEyeTerraSpace* S, float Dt);   // la prova -EyeFotoSpazio (Space/EyeSpacePhotos.cpp)
	/** Stai usando a mano un cannone della nave-casa? (niente passi, niente spari col fucile) */
	static bool IsManning(const AEyeSurvivor* S);
	/** Se i piedi sono sul ponte di una nave pirata: la sua cornice (OutOffset, OutCells). */
	static bool FindDeck(const UObject* Ctx, const FVector& Feet, FVector& OutOffset, const TMap<FIntVector, uint8>*& OutCells);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Spara una palla (dalla nave-casa o da un pirata). */
	void FireCannonball(const FVector& From, const FVector& Velocity, bool bFromPlayer, class AEyeSpacePirateShip* FromPirate = nullptr);

	/** La nave-casa in volo: centro, avanti, destra (mondo). */
	bool GetHomeShip(FVector& OutCenter, FVector& OutForward, FVector& OutRight) const;
	/** Un punto del mondo dentro un blocco della nave-casa in volo? */
	bool HitsHome(const FVector& P) const;

	AEyeSurvivor* GetPlayer() const;
	/** Il giocatore torna sulla nave-casa (con la cima dell'arpione). */
	void ReturnHome(AEyeSurvivor* P);

	// --- I PIANETI NEL CIELO DELLO SPAZIO (Space/EyeTerraPlanets.cpp) ---
	struct FPlanetMark
	{
		int32 Index = 0;
		FVector Dir = FVector::UpVector;   // da dove lo vedi (dalla camera)
		float Radius = 0.f;                // quanto e' grande a 1.4e6 di distanza
		double Distance = 0.0;             // uu dalla camera alla sua superficie
	};
	/** I pianeti visibili (gli altri, non quello sotto di te) e quello che stai guardando (-1 nessuno). */
	const TArray<FPlanetMark>& GetPlanetMarks() const { return Marks; }
	/** Il pianeta che guardi (-1 nessuno, EyeTerra::EyeBody l'Occhio). */
	int32 GetAimedPlanet() const { return AimedPlanet; }
	/** (Claude di Simo) la navetta e' in viaggio verso un altro pianeta: niente orbita libera intanto (come il viaggio della nave-casa). */
	void SetWingTrip(bool b) { bWingTrip = b; }
	bool bWingTrip = false;
	// (Claude di Manu) L'IPERGUIDA RIFATTA: il viaggio e' uno solo, senza stacchi. Si parte da dove sei, il pianeta resta davanti
	// al muso e cresce, e si esce davanti a lui, non sopra. Prima all'inizio e alla fine si saltava da un'altra parte del cielo.
	/** Da che parte vedi la meta mentre viaggi (zero se non si viaggia): il muso la segue. */
	FVector GetTripDir() const { return TripDir; }
	/** Da che parte vedi un pianeta adesso (zero: non si vede). bBlocked: il pianeta di sotto e' in mezzo. */
	FVector GetDirTo(int32 Index, bool& bBlocked) const;
	/** Fine del viaggio: si passa nello spazio della meta. Ritorna dove mettere la nave (il cielo resta identico). */
	FVector Arrive(int32 Target, const FVector& From);
	/** A che distanza dal centro si esce dall'iperguida. */
	static double ArriveDistance(int32 Target);
	FVector TripDir = FVector::ZeroVector;
	FVector3d TripOff = FVector3d::ZeroVector;
	FVector ArrivedAt = FVector::ZeroVector, ArrivedFrom = FVector::ZeroVector;
	int32 Settle = 0;   // fotogrammi in cui la telecamera sta ancora arrivando
	static constexpr float PlanetDistance = 1400000.f;
	/** Le cose piu' lontane dell'Occhio si disegnano dietro di lui (l'Occhio sta a 24 km). */
	static constexpr float BehindEyeDistance = 3000000.f;

	// --- IL SISTEMA DELL'OCCHIO ---
	/** Quanto e' grande l'Occhio adesso rispetto a come si vede da Terra (piu' vicino = piu' grande). */
	static float EyeScale(const UObject* Ctx);
	/** (Claude di Simo) quanta luce dell'Occhio arriva qui: 0 in ombra (notte, dietro un pianeta), 1 alla distanza della Terra, di piu' vicino. */
	static float StarLight(const UObject* Ctx);
	float StarLit = 1.f;
	/** In viaggio fra due pianeti (lontano dal pianeta di sotto: niente nuvole ne' mondo). */
	bool IsVoyaging() const { return bVoyage; }
	/** Dove sei nel sistema (uu, l'Occhio nell'origine) e da quale pianeta stai guardando. */
	FVector3d GetCamSys() const { return CamSys; }
	/** Giorni del sistema (uguali per tutti i giocatori: dal tempo del server). */
	double SystemDays() const;
	/** Quanto dura il viaggio verso un pianeta (o l'Occhio) da quello di sotto (secondi). */
	float VoyageSeconds(int32 From, int32 To) const;

private:
	void UpdatePlanets(const FVector& Cam, float A, float Dt);
	void UpdateFreeOrbit(const FVector& Cam);
	void UpdateWrap();   // PIANETI FINITI: chi passa il bordo della mappa va dall'altra parte
	void UpdateWrapTest(float Dt);
	/** -EyePlanetTour: una foto per ognuno dei 10 pianeti (ambienti e climi) e i pericoli nel log. */
	void UpdatePlanetTour(float Dt);
	float TourHealth = 0.f;
	float WrapTestTime = 0.f;
	int32 WrapTestStep = 0;
	void LeaveFreeOrbit(const FVector& Cam);
	bool bFree = false;
	FVector FreeCenter = FVector::ZeroVector;
	double FreeR = 1.0;
	double FreeA = 0.0, FreeB = 0.0, FreeY0 = 0.0;
	// (Claude di Manu) dove e come la mappa vera e' appoggiata sulla sfera: il punto (direzione dal centro), gli assi X e Y della mappa li'
	FVector MapN = FVector::UpVector, MapX = FVector::ForwardVector, MapY = FVector::RightVector;
	FVector2D MapAt = FVector2D::ZeroVector;   // le coordinate del mondo a blocchi in quel punto
	bool FlatUnder(const FVector& Cam, FVector& OutFlat, FQuat& OutRot) const;
	double EntryA = 0.0, EntryB = 0.0;   // (Claude di Simo) dove si e' saliti (la sfera e' uguale per tutti: FreeA = FreeB = 0)
	/** (Claude di Simo) Sposta chi sale o scende (nave-casa, navetta o a piedi) nel nuovo spazio. */
	void ShiftForOrbit(const FVector& Cam, const FVector& NewCam, const FQuat& Rot);
	int32 FreeHere = 0;
	/** La faccia di un corpo (pianeta o luna): la texture appena e' pronta. */
	void ApplyFace(int32 Slot, EyeTerra::EPlanetLook Look, int32 Seed, bool bSmall, const FLinearColor& Avg, const FLinearColor& Atmo, float AtmoK, float Glow);
	UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> BodyMids;
	TArray<bool> BodyHasTex;
	/** FASE B: la curva del suolo (MPC_Planet "Curve"), messa ogni fotogramma in UpdatePlanets. */
	UPROPERTY() TObjectPtr<class UMaterialParameterCollection> CurveMPC;
	float LastCurve = -1.f;
	FVector3d CamSys = FVector3d::ZeroVector;
	float EyeScaleNow = 1.f;
	bool bVoyage = false;
	// --- L'ATMOSFERA (Space/EyeTerraAtmo.cpp): nuvole, fuoco del rientro, ingresso e uscita ---
	void UpdateAtmosphere(const FVector& Cam, float Dt);
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Clouds;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> AtmoLayers;   // lo strato continuo dell'aria, al posto dei cumuli
	float WarpBlend = 0.f;
 UPROPERTY() TObjectPtr<class UEyeMesh> DeepSky;
	// (Claude di Manu) il cunicolo dell'iperguida: fili di luce che scorrono attorno, col centro sempre libero (M_Iperguida)
	void UpdateTunnel(const FVector& Cam, const FVector& Fwd, const FLinearColor& Col, bool bTravel, float Dt);
	UPROPERTY() TObjectPtr<class UEyeMesh> TunnelMesh;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> TunnelMat;
	float TunnelRun = 0.f, TunnelSpeed = 0.f;
 UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> StarLayers;
 float StreakAcc = 0.f;   // GAME FEEL: le strisce di velocita' intorno alla nave
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Plasma;
	FIntPoint CloudCell = FIntPoint(INT_MAX, INT_MAX);
	bool bWasOrbit = false;
	float AtmoSfxTimer = 0.f;
	float AtmoFxTimer = 0.f;
	float AtmoMsgTime = -100.f;
	UPROPERTY() TArray<TObjectPtr<class UEyeMesh>> PlanetBodies;   // SISTEMA: sfere lisce fatte dal gioco
	UPROPERTY() TArray<TObjectPtr<class UEyeMesh>> PlanetHalos;   // il guscio d'aria (M_PianetaAria)
	UPROPERTY() TArray<TObjectPtr<class UEyeMesh>> PlanetRings;   // gli anelli (M_Anelli)
	UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> HaloMids;
	UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> RingMids;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Streaks;
	TArray<FPlanetMark> Marks;
	int32 AimedPlanet = -1;
	bool bOrbit = false;
	TArray<FVector> StreakPos;

	void UpdateStars(const FVector& Cam, float Alpha);
	void UpdateCannons(float Dt);
	void UpdateBalls(float Dt);
	void UpdatePirates(float Dt, float Alpha);
	void UpdateBoarding(float Dt);
	// (Claude di Simo) LA BASE SPAZIALE DEI MERCANTI (Space/EyeSpaceStation): nasce entrando in orbita, sparisce scendendo
	void UpdateStation(const FVector& Cam);
	void LandOnStation(AEyeSurvivor* P, class AEyeWingShip* Wing);
	void UpdateStationTest(float Dt);   // -EyeStationTest
	/** (Claude di Manu) La sovrastruttura sul dorso dell'incrociatore (nasce se lo scafo e' fermo e dritto). */
	class AEyeSpacePirateShip* EnsureCapitalDeck(int32 Cap);
	void UpdateCapitalDecks(float Dt);
	UPROPERTY() TObjectPtr<class AEyeSpaceStation> Station;
	int32 StationPlanet = -1;
	bool bOnStation = false;
public:
	class AEyeSpaceStation* GetStation() const { return Station; }
	/** (Claude di Simo) in rete: le navi pirata copiate da chi ospita entrano nella lista come le altre. */
	void AddNetPirate(AEyeSpacePirateShip* S) { Pirates.AddUnique(S); }
private:
	void FireHomeBroadside(int32 SideSign);
	void Board(AEyeSurvivor* P, AEyeSpacePirateShip* Pirate);
	AEyeSpacePirateShip* SpawnPirate(bool bAlongside, int32 Faction = -1, bool bCruiser = false);
	AEyeSpacePirateShip* FindPirate(bool bDisabledOnly) const;
	void Hint(AEyeSurvivor* P, const FString& Text, float Every = 4.f);
	UStaticMeshComponent* Box(const FVector& Size, const FLinearColor& C, float Em = 0.f, const TCHAR* Shape = TEXT("Cube"));
	void UpdateTest(float Dt);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Stars;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cannons;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BallPool;
	UPROPERTY() TArray<TObjectPtr<AEyeSpacePirateShip>> Pirates;

	TArray<FEyeCannonball> Balls;
	TArray<FVector> StarDirs;
	/** Coda delle cannonate della nave-casa: lato e tempo. */
	TArray<TPair<int32, float>> Queued;
	float Time = 0.f;
	float ReadyLeft = 0.f;
	float ReadyRight = 0.f;
	float SpaceTime = 0.f;
	float NextPirate = 60.f;
	/** (Edward) l'arrembaggio partito dalla navetta: la ritirata riporta li'. */
	TWeakObjectPtr<class AEyeWingShip> BoardedFromWing;
public:
	/** (Edward) Dalla navetta vicino a una nave pirata: arpione sul ponte (la navetta resta ferma ad aspettare). */
	bool TryBridge(AEyeSurvivor* P, AEyeTerraBase* Base);
    bool HasNearbyDeck(const FVector& At) const;
	bool BoardFromWing(AEyeSurvivor* P, AEyeWingShip* Wing);
private:
	int32 WaitingDeck=INDEX_NONE;
    float DeckDeadline=0.f;
    uint64 TouchdownFrame = MAX_uint64;
	float HintTimer = 0.f;
	FString LastHint;
	float Alpha = 0.f;
	TWeakObjectPtr<AEyeSpacePirateShip> Boarded;
	bool bWasInSpace = false;
	/** Il cannone che usi a mano (-1: nessuno), la ricarica di ognuno. */
	int32 Manned = -1;
	float CannonReady[8] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	void UpdateManned(AEyeTerraBase* Base, float Dt);
	void FireOneCannon(AEyeTerraBase* Base, int32 i, const FVector& Dir);
	bool bTest = false;
	float NetTestTime = 0.f;
	int32 NetTestStep = 0;
	int32 TestStep = 0;
	float TestTime = 0.f;
};
