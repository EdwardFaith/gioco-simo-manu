// EYE IN THE SKY - TERRA: il ragno rosso.
//
// Il tuo amico: un robot ragno rosso (solo forme base) che ti segue ovunque,
// si arrampica, ti porta lo ZAINO (l'inventario e' "suo": Tab apre il suo
// menu, li' si fabbrica), ti parla (sottotitoli) e ti guida:
//  - una CATENA DI OBIETTIVI, dal primo rottame al decollo della nave, con
//    il segnalino sulla bussola e sullo schermo (rottami e legno, una cassa,
//    i primi nemici, fabbricare, falo' e letto, i sopravvissuti, reclutare,
//    la metro, il relitto, il cantiere, le cinque tappe della nave, decollare);
//  - CONSIGLI quando servono (notte, zaino pieno, ferite);
//  - lo SCANNER delle casse vicine (piu' largo con il potenziamento);
//  - con il LASER (potenziamento) spara ai nemici che ti stanno addosso.
// Non muore: e' lo zaino.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "EyeSpiderBot.generated.h"

class AEyeSurvivor;
class AEyeTerraEnemy;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class EYEINTHESKY_API AEyeSpiderBot : public AActor
{
	GENERATED_BODY()

public:
	AEyeSpiderBot();
	static AEyeSpiderBot* Get(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** (Claude di Simo) IL COMPAGNO DELLA TUA FAZIONE: 0 il Veggente (Seguaci), 1 il Serafino (Fedeli), 2 il Ragno (Fnord). */
	static int32 CurrentForm(const UObject* Ctx);
	/** Le prove: la forma forzata (-1 = quella della tua fazione). */
	static int32 TestForm;
	/** Il suo nome, in maiuscolo (VEGGENTE, SERAFINO, RAGNO). */
	static const TCHAR* FormName(const UObject* Ctx);
	/** Una scritta con "ragno" dentro, col nome giusto per la forma che ha. */
	static FString RenameText(const UObject* Ctx, const FString& S);

	/** Parla (sottotitolo in basso, con la sua voce). */
	void Say(const FString& Line, float Seconds = 0.f);

	// --- Quello che succede (lo avvisano gli altri) ---
	void OnCrafted(int32 Recipe);
	void OnRecruited(AEyeTerraEnemy* E);
	void OnRespawn();
	void OnBuilt(int32 Blueprint);
	void OnShipStage(int32 Stage);
	void OnLaunch();
	void OnPlaceFound(const EyeTerra::FPlace& P);

	// --- Per l'HUD ---
	const FString& GetLine() const { return Line; }
	float GetLineAlpha() const { return FMath::Clamp(LineTime, 0.f, 1.f); }
	/** Il centro del corpo (per mirare: il giocatore ci preme sopra). */
	FVector GetBodyCenter() const;
	const FString& GetObjective() const { return Objective; }
	bool GetWaypoint(FVector& Out, FString& OutLabel) const;
	bool GetCrateHint(FVector& Out) const { Out = CratePos; return bCrate; }
	int32 GetRecruited() const { return Recruited; }

	/** Il cantiere: va li' e salda col laser quel punto (chiamalo ogni frame finche' lavora). */
	void Weld(const FVector& Spot, const FVector& At) { WorkSpot = Spot; WeldAt = At; WorkTime = 0.4f; }
	bool IsWelding() const { return WorkTime > 0.f; }

	/** (Claude di Simo) compare solo quando lo chiami (tasto U) e se ne va quando lo richiami: non sta piu' fra i piedi. La voce resta. */
	void Call(bool bCome);
	/** Lo scarabeo ti fa scudo (mezzo danno). */
	static bool Shields(const AEyeSurvivor* P);
	/** Il falco vede quel punto (60 m, anche dietro ai muri): minimappa e visore. */
	static bool Spots(const UObject* Ctx, const FVector& At);
	bool IsCalled() const { return bCalled; }
	/** Si vede? Chiamato, oppure al lavoro sulla nave o sul cantiere (poi sparisce da solo). */
	bool IsOut() const { return bCalled || OutTime > 0.f || TestForm >= 0; }

	/** Le prove: resta fermo dov'e'. */
	bool bStay = false;
	void PlaceAt(const FVector& InFeet, float InYaw) { Feet = InFeet; Yaw = InYaw; bPlaced = true; Vel = FVector::ZeroVector; }

private:
	void Build();
	void BuildForm();
	void ClearForm();
	void BuildFalcon();
	void BuildMask();
	void BuildScarab();
	void UpdateArrival(float Dt, AEyeSurvivor* P);
	void UpdateGifts(float Dt, AEyeSurvivor* P);
	void DropBomb(AEyeSurvivor* P);
	class UStaticMeshComponent* Piece(USceneComponent* Parent, const TCHAR* Name, const FVector& At, const FVector& Scale = FVector(1.f));
	USceneComponent* Spinner(const FVector& At, const FRotator& Rot = FRotator::ZeroRotator);
	void UpdateForm(float Dt);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough = 0.4f, float Metal = 0.6f, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void UpdateMove(float Dt, AEyeSurvivor* P);
	void UpdateLegs(float Dt);
	void UpdateQuest(AEyeSurvivor* P);
	void UpdateAdvice(float Dt, AEyeSurvivor* P);
	void UpdateScanner(AEyeSurvivor* P);
	void UpdateLaser(float Dt, AEyeSurvivor* P);
	/** Il luogo di quel tipo piu' vicino: lo segna sulla mappa e ci mette il segnalino. */
	bool PointTo(EyeTerra::EPlace Type, const FString& Label);

	struct FLeg
	{
		USceneComponent* Hip = nullptr;
		USceneComponent* Knee = nullptr;
		float Side = 1.f;
		float Phase = 0.f;
	};

	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Eye;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Beam;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
	TArray<FLeg> Legs;
	/** Le ali del Veggente, gli anelli del Serafino: si animano in UpdateForm. */
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Spinners;
	int32 Form = -1;
	float BodyZ = 62.f;
	float FlapPhase = 0.f, StrikeT = 1.f, BombTime = 3.f, GiftTime = 0.f, PulseTime = 0.f, DigTime = 0.f, DustTime = 0.f;
	FVector StrikeAt = FVector::ZeroVector;
	float JetGlow = 0.f, LastZ = 0.f;   // i propulsori del ragno, quando sale o scende in fretta

	FVector Feet = FVector::ZeroVector;
	/** (Claude di Simo) in volo: dove sta sulla nave, in coordinate della nave (cammina sul ponte, non si incolla alla tua vista). */
	FVector ShipFeet = FVector::ZeroVector;
	bool bShipFeet = false;
	bool bAfterShipTick = false;
	FVector Vel = FVector::ZeroVector;
	float Yaw = 0.f;
	float Walk = 0.f;
	float Speed = 0.f;
	float LegAmt = 0.f;
	bool bPlaced = false;
	bool bCalled = false;
	float OutTime = 0.f, Show = 0.f;
	/** La tua scia: il ragno ci cammina sopra, due metri e mezzo dietro di te (passa dove sei passato tu). */
	TArray<FVector> Trail;
	/** Se non si avvicina piu' (incastrato, sul tetto sbagliato, caduto): si teletrasporta. */
	float StuckTime = 0.f;
	float BestGap = 0.f;
	float BlinkSaid = 0.f;
	void BlinkTo(const FVector& At);

	FString Line;
	float LineTime = 0.f;
	float TalkCooldown = 0.f;
	TArray<FString> Queue;
	TArray<double> QueueAt;   // (Claude di Simo) quando e' stata pensata: una frase vecchia non si dice piu'

	/** (Claude di Manu) gli obiettivi della guerra gia' spiegati a voce (uno per bit) */
	int32 AimSaid = 0;
	FString Objective;
	FVector Waypoint = FVector::ZeroVector;
	FString WaypointLabel;
	bool bWaypoint = false;
	float QuestTimer = 0.f;
	float AdviceTimer = 30.f;
	TMap<FName, float> AdviceLast;
	int32 Recruited = 0;

	FVector CratePos = FVector::ZeroVector;
	bool bCrate = false;
	float ScanTimer = 1.f;
	float LaserTimer = 0.f;
	FVector WorkSpot = FVector::ZeroVector;
	FVector WeldAt = FVector::ZeroVector;
	float WorkTime = 0.f;
	float BeamTime = 0.f;
};
