// EYE IN THE SKY - (Claude di Simo) LE SCENE VIVE DEI MENU, chieste da Simo.
//   LA GUERRA dietro alla campagna: una strada bombardata, i soldati veri delle tre fazioni che corrono e sparano, carri, caccia,
//   esplosioni; tre inquadrature che si danno il cambio.
//   I MANIFESTI: passandoci sopra escono gli insetti (Fnord), cadono le piume e si apre l'aureola (Fedeli), si alzano i droni che
//   scandagliano il muro (Seguaci).
//   La crea e la guida AEyeMenuStage.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeAvatar.h"
#include "EyeMenuShow.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeMenuShow : public AActor
{
	GENERATED_BODY()

public:
	AEyeMenuShow();
	virtual void Tick(float Dt) override;
	static AEyeMenuShow* Make(UWorld* World, const FVector& At);

	/** La guerra: si vede o no (la prima volta la costruisce). */
	void SetWar(bool bOn);
	void GetWarView(FVector& OutPos, FVector& OutLook) const { OutPos = WarPos; OutLook = WarLook; }
	/** L'inquadratura e' appena cambiata: la telecamera salta. */
	bool TakeCut() { const bool b = bCut; bCut = false; return b; }
	/** Quanto manca al nero fra una inquadratura e l'altra (0 = si vede tutto). */
	float GetBlack() const { return bWar ? Black : 0.f; }
	void DebugShot(int32 S) { Shot = S; ShotAge = 1.f; bCut = true; }

	/** I manifesti: il muro nel mondo, dove sta ciascuno (Y) e quanto e' acceso (0..1). */
	void SetPosters(bool bOn, const FVector& WallAt, const float* Y, const float* Warm);

private:
	struct FMan
	{
		TWeakObjectPtr<USceneComponent> Seat;
		FEyeAvatar Body;
		int32 Fac = 0;
		int32 Role = 0;          // 0 spara dal riparo, 1 corre avanti, 2 vola
		FVector From, To;
		float Go = 0.f, Speed = 0.f, Next = 0.f, Phase = 0.f, Down = 0.f;
		int32 Burst = 0;
	};
	struct FJet { TObjectPtr<USceneComponent> Seat; float Age = 0.f, Long = 9.f; FVector A, B; int32 Fac = 0; };
	struct FBug { float Ang = 0.f, Rad = 0.f, Speed = 0.f, Phase = 0.f, Size = 1.f; bool bFly = false; };

	UStaticMeshComponent* Put(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Long, float Yaw, bool bShadow = true);
	UInstancedStaticMeshComponent* Crowd(const TCHAR* Name, int32 N);
	UPointLightComponent* Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius);
	void BuildWar();
	void BuildPosters();
	void TickWar(float Dt);
	void TickPosters(float Dt);
	void Boom(const FVector& At, float Size);
	FVector Ground(float X, float Y) const;

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> War;
	UPROPERTY() TObjectPtr<USceneComponent> Posters;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Fires;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bugs;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Plumes;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Drones;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Rays;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Halo;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Tints;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Turrets;
	TArray<TUniquePtr<FMan>> Men;
	TArray<FJet> Jets;
	TArray<FBug> BugList, PlumeList;
	TArray<FVector> FireAt;
	bool bWar = false, bWarBuilt = false, bPosters = false, bCut = false;
	float Age = 0.f, ShotAge = 0.f, NextBoom = 1.5f, NextTank = 3.f, Shake = 0.f, Black = 0.f, SmokeT = 0.f;
	int32 Shot = 0;
	FVector WarPos = FVector::ZeroVector, WarLook = FVector::ForwardVector;
	float PosterAt[3] = { 0.f, 0.f, 0.f }, Glow[3] = { 0.f, 0.f, 0.f };
	int32 LastHot = -1;
};
