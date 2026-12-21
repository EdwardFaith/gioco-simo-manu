// EYE IN THE SKY - FASE E: IL GIGANTE A BLOCCHI (un boss grande come un palazzo).
//
// Alto una quarantina di metri, fatto di blocchi da un metro (gambe, busto, braccia, testa), con un
// grande occhio in faccia e uno piu' piccolo nel petto: sono i punti deboli. Ogni colpo gli stacca i
// blocchi dove arriva (le esplosioni di piu'); se gli occhi sono quasi spenti o ha perso meta' del
// corpo, crolla. Cammina verso di te, ogni passo fa tremare; da vicino pesta il suolo (cratere).
// Sulla mappa (M) c'e' il suo segno. (Claude di Simo) In rete li muove chi ospita: vedi Terra/EyeGiantNet.h.
// Ne arriva uno ogni tanto (AEyeGiant::UpdateSpawner, chiamato da AEyeColossi::Tick).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeCockpit.h"
#include "Terra/EyeRobotParts.h"
#include "EyeGiant.generated.h"

class UProceduralMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeGiant : public AActor
{
	GENERATED_BODY()

public:
	AEyeGiant();
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const struct FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Ne fa arrivare uno ogni tanto vicino al giocatore (e toglie quelli rimasti troppo lontano). */
	static void UpdateSpawner(UObject* Ctx, float Dt);
	static AEyeGiant* SpawnAt(UWorld* World, const FVector& Feet, float Yaw);
	/** Un'esplosione (AEyeVoxelWorld::DetonateFX): stacca i blocchi dei giganti che tocca. */
	static void OnExplosion(const UObject* Ctx, const FVector& Center, float Radius);

	bool IsDead() const { return bDead; }
	/** 1 intero, 0 crollato. */
	float GetHealth() const;
	FString GetGiantName() const { return TEXT("GIGANTE"); }
	int32 GetCellCount() const { return CellsNow; }
	/** (Claude di Simo) spento (gli occhi distrutti, le gambe intere): sta fermo e ci si sale (F ai piedi). */
	bool IsOff() const { return bOff; }
	bool IsPiloted() const { return Pilot.IsValid(); }
	bool IsPilotedBy(const UObject* O) const { return O && (const UObject*)Pilot.Get() == O; }
	/** (Claude di Simo) i giganti sono SOLIDI: chi cammina non passa nelle gambe (come AEyeVehicle::PushOut). */
	static bool PushOut(const UObject* Ctx, FVector& Feet, float Radius);
	/** (Claude di Simo) TUTTO IL CORPO e' solido: spinge fuori una sfera dai blocchi (gambe, busto, braccia, testa). */
	bool PushBody(FVector& Center, float Radius) const;

	// --- (Claude di Simo) IN RETE (Terra/EyeGiantNet.h): li muove chi ospita, chi entra ha dei "pupazzi" ---
	int32 GetNetId() const { return NetId; }
	/** Chi ospita: scrive lo stato di tutti i giganti in AEyeNetState::Giants. */
	static void PublishNet(UObject* Ctx);
	/** Chi e' entrato: fa nascere, muove e toglie i pupazzi come dice chi ospita. */
	static void ClientSync(UObject* Ctx);
	static AEyeGiant* FindByNetId(const UObject* Ctx, int32 Id);
	/** (Claude di Simo) il richiamo alla capitale: chi guida un gigante scende. */
	static void ReleasePilot(const UObject* Ctx, const class AEyeSurvivor* P);
	/** Chi ospita: un colpo (anche da chi e' entrato) stacca i blocchi e lo dice a tutti. */
	void NetHit(const FVector& At, float Radius, AActor* By);
	/** Chi e' entrato: lo stesso buco fatto da chi ospita. */
	void NetBlastFromHost(const FVector& At, const TArray<uint8>& Cells);
	/** Chi ospita: chi e' entrato sale (PlayerId) o scende (bOn falso). */
	bool SetRemotePilot(int32 PlayerId, bool bOn);
	int32 GetRemotePilot() const { return RemotePilotId; }
	void SetNetMove(const FVector& Pos, float H, float Ph, float Pitch) { NetPos = Pos; NetHeading = H; NetPhase = Ph; NetPitch = Pitch; }
	static void DuoTest(UObject* Ctx);   // prova -EyeGiantDuoTest

private:
	struct FPart
	{
		USceneComponent* Pivot = nullptr;
		UProceduralMeshComponent* Mesh = nullptr;
		TMap<FIntVector, uint8> Cells;   // in blocchi da 1 m, attorno al perno
		bool bDirty = true;
	};
	enum EPart : int32 { LegL = 0, LegR, Torso, Head, ArmL, ArmR, NumParts };

	void Build();
	void Fill(int32 Part, const FIntVector& A, const FIntVector& B, uint8 Type);
	void Rebuild(int32 Part);
	/** Stacca i blocchi entro Radius (uu) da WorldPos: quanti ne ha tolti. */
	int32 Blast(const FVector& WorldPos, float Radius, TArray<uint8>* OutCells = nullptr);   // (Claude di Simo) OutCells: i blocchi tolti (parte, x, y, z) per la rete
	void Collapse(AActor* By);
	static bool IsEye(uint8 T);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	FPart Parts[NumParts];
	int32 CellsStart = 0, CellsNow = 0, EyeStart = 0, EyeNow = 0;
	float Phase = 0.f;
	float Heading = 0.f;
	float StompCool = 3.f;
	// (Edward) I GIGANTI SONO DEI FNORD: se sei dei Fnord combattono per te, se no vengono per te e per gli altri
	TWeakObjectPtr<AActor> Prey;
	float PreyTimer = 0.f;
	AActor* ChoosePrey(class AEyeSurvivor* P, bool bFriendly) const;
	float Flash = 0.f;
	float DeadTime = 0.f;
	bool bSlammed = false;   // (Claude di Simo) il colpo a terra del crollo (una volta)
	float LastSin = 0.f;
	float GaitWeight = 0.f;
	bool bDead = false;
	bool bSeen = false;
	// (Claude di Simo) a pezzi: gamba spezzata = cade; occhi spenti = si ferma e si guida
	bool bOff = false;
	FEyeCockpit Cockpit;   // la cabina di guida standard, nella testa
	EyeRobot::FSet Robot;   // (Claude di Simo) i pezzi del ragno titano (rif. 01)
	friend void ::EyeRobotTest(UObject*, AEyeSurvivor*, float);
	int32 LegStart[2] = { 0, 0 };
	TWeakObjectPtr<class AEyeSurvivor> Pilot;
	float BeamCool = 0.f;
	float PromptCool = 0.f;
	void CheckParts(AActor* By);
	void Pose(float S, float HeadPitch);
	void UpdatePilot(float Dt, class AEyeSurvivor* P, class APlayerController* PC);
	void LeavePilot(bool bThrown);
	static void UpdatePilotTest(UObject* Ctx, float Dt);   // prova -EyeGiantPilotTest
	// (Claude di Simo) in rete
	int32 NetId = 0;
	bool bPuppet = false;          // chi e' entrato: lo muove chi ospita
	int32 RemotePilotId = -1;      // lo guida un altro giocatore (PlayerId)
	FVector NetPos = FVector::ZeroVector;
	float NetHeading = 0.f, NetPhase = 0.f, NetPitch = 0.f, HeadPitchNow = 0.f;
	void TickPuppet(float Dt, class AEyeSurvivor* P, class APlayerController* PC);
};
