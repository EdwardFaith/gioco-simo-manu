// EYE IN THE SKY - TERRA: la guerra sul mare.
//
// Quando sei vicino al mare (il bioma IL MARE DELLE CORAZZATE) due flotte si
// combattono sull'acqua: la Marina della Edward Industries (grigio azzurro,
// fasce gialle) contro la Flotta delle Ossa (ruggine e osso). Corazzate e
// cacciatorpediniere a blocchi, torrette che girano e sparano salve con la
// parabola vera, colonne d'acqua dove mancano, fiamme e fumo dove colpiscono;
// le navi colpite a morte si piegano e affondano. Qualche colpo vagante cade
// sulla costa: stai lontano dalla riva.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Terra/EyeGiantNet.h"
#include "EyeSeaWar.generated.h"

class UStaticMeshComponent;

struct FEyeWarship
{
	USceneComponent* Root = nullptr;
	TArray<USceneComponent*> Turrets;
	TArray<USceneComponent*> Funnels;
	FVector Pos = FVector::ZeroVector;
	float Yaw = 0.f;
	float Speed = 400.f;
	float Size = 1.f;          // 1 cacciatorpediniere .. 1.6 corazzata
	int32 Side = 0;            // 0 Edward, 1 Ossa
	float HP = 100.f;
	float MaxHP = 100.f;
	float FireTimer = 3.f;
	int32 Target = INDEX_NONE;
	bool bSinking = false;
	float SinkTime = 0.f;
	float Respawn = 0.f;       // > 0: affondata, ne arriva un'altra fra un po'
	float SmokeTimer = 0.f;
	float Burning = 0.f;
	float Phase = 0.f;
	// (Claude di Simo) in rete
	uint8 Gen = 0;
	FVector NetPos = FVector::ZeroVector;
	FVector NetRecv = FVector::ZeroVector;
	float NetYaw = 0.f;
};

struct FEyeNavalShell
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	int32 Side = 0;
	float Damage = 20.f;
	float Life = 12.f;
	UStaticMeshComponent* Mesh = nullptr;
};

UCLASS()
class EYEINTHESKY_API AEyeSeaWar : public AActor
{
	GENERATED_BODY()

public:
	AEyeSeaWar();
	static AEyeSeaWar* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaSeconds) override;

	bool IsActive() const { return bActive; }
	FVector GetSeaCenter() const { return SeaCenter; }
	int32 CountShips() const;
	/** Le prove: la flotta subito, attorno a questo punto di mare. */
	void DebugStartAt(const FVector& Sea);
	/** (Claude di Simo) IN RETE (Terra/EyeGiantNet.h, FEyeNetSea): le salve e i buchi arrivati da chi ospita. */
	void NetSalvo(int32 Ship, const TArray<FVector_NetQuantize10>& Shots);
	void NetHit(int32 Ship, const FVector& Local, float Radius);
	/** (Claude di Simo) i buchi gia' fatti, per chi entra (chi ospita li tiene, chi entra li riceve). */
	void GetHoles(TArray<FEyeNetHole>& Out) const;
	void ApplyHoles(const TArray<FEyeNetHole>& In);
	bool IsNetCopy() const { return bNetCopy; }
	/** (Edward) A BLOCCHI E DISTRUTTIBILI: il colpo (raggio dal mondo) prende una nave? OutHit: dove. */
	bool RayHit(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit) const;
	/** Un colpo in At (trovato con RayHit): stacca i cubetti e toglie vita; bBig: razzo o cannonata. */
	void TakeShot(const FVector& At, bool bBig);
	/** Le prove: Shots colpi veri (RayHit + TakeShot) sulla prima nave a galla. Ritorna i colpi a segno. */
	int32 DebugShoot(int32 Shots, float& OutIntact, bool& bOutSinking);
	/** Le prove: dove sta la prima nave (per la foto). */
	bool DebugShipPos(FVector& Out) const { for (const FEyeWarship& S : Ships) { if (S.Root) { Out = S.Pos; return true; } } return false; }

private:
	bool FindSea(const FVector& Around, FVector& Out) const;
	bool IsDeep(const FVector& P, int32 Margin = 0) const;
	void Activate(const FVector& Center);
	void Deactivate();
	void SpawnShip(FEyeWarship& S, int32 Side, const FVector& Near);
	USceneComponent* BuildShip(FEyeWarship& S);
	/** Colpita a morte: comincia ad affondare. */
	void StartSinking(FEyeWarship& S);
	/** Stacca cubetti da scafo, torrette e fumaioli della nave attorno ad At. */
	static int32 BlastShip(FEyeWarship& S, const FVector& At, float Radius, bool bFx);
	static float ShipIntact(const FEyeWarship& S);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"), float Metal = 0.5f);
	void UpdateShips(float Dt, const FVector& PlayerPos);
	void UpdateShells(float Dt, const FVector& PlayerPos);
	void FireSalvo(FEyeWarship& S, const FVector& PlayerPos);
	void Splash(const FVector& At, float Size);

	TArray<FEyeWarship> Ships;
	TArray<FEyeNavalShell> Shells;
	TArray<UStaticMeshComponent*> ShellPool;
	FVector SeaCenter = FVector::ZeroVector;
	bool bActive = false;
	float CheckTimer = 0.f;
	float HornTimer = 20.f;
	float Time = 0.f;
	// (Claude di Simo) in rete
	bool bNetCopy = false;
	void ClientSync();
	void PublishNet();
	void SendHit(const FEyeWarship& S, const FVector& At, float Radius);
	TArray<FEyeNetHole> Holes;
	float HoleAskT = 0.f;
	bool bAskHoles = false;
	FVector NearestPlayer(const FVector& P, float& OutDist) const;
	void LaunchShells(const FEyeWarship& S, const TArray<FVector_NetQuantize10>& Shots);
};
