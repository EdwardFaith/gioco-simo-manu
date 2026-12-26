// EYE IN THE SKY - (Claude di Simo) LE SCENE 3D DEI MENU, scelte da Simo dagli esempi (modelli: Tools/menu_blender.py).
//   Sala   il primo menu: la sala comando, il tavolo e due ologrammi (0 campagna, 1 guerra infinita)
//   Muro   la guerra infinita: il muro coi tre manifesti (0 Seguaci, 1 Fedeli, 2 Fnord) e il banco dell'arruolamento
// La scena sta dentro una scatola buia, in cielo sopra al giocatore: il sole e le nuvole non entrano.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeMenuStage.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class USceneComponent;

UENUM()
enum class EEyeMenuSet : uint8 { None, Room, Wall, Desk, War };

UCLASS()
class EYEINTHESKY_API AEyeMenuStage : public AActor
{
	GENERATED_BODY()

public:
	AEyeMenuStage();
	virtual void Tick(float Dt) override;

	static AEyeMenuStage* Ensure(UWorld* World, const FVector& At);
	static AEyeMenuStage* Find(UWorld* World);
	/** Quale scena si vede, e quale delle scelte e' sotto il mouse o il fuoco (-1 nessuna). */
	void Show(EEyeMenuSet InSet, int32 InHot);
	/** Da dove guarda la telecamera adesso (scivola da una scena all'altra). */
	void GetView(FVector& OutPos, FRotator& OutRot) const;
	/** La fazione di chi si arruola: dietro c'e' il suo pianeta. LookKey: cambia quando cambia il personaggio. */
	void SetRecruit(int32 Fac, uint32 LookKey);
	/** Il nero fra una inquadratura e l'altra della guerra (0..1). */
	float GetBlack() const;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;
	/** Dove sta in piedi il personaggio che si arruola. */
	FVector GetRecruitSpot() const;
	/** Il punto della scelta I nel mondo: sotto ci va la scritta del menu. */
	FVector GetChoice(int32 I) const;

private:
	UStaticMeshComponent* Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Scale = 1.f, float Yaw = 0.f);
	UPointLightComponent* Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius);
	void Build();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> Room;
	UPROPERTY() TObjectPtr<class AEyeMenuShow> Scene;    // la guerra e i manifesti vivi
	UPROPERTY() TObjectPtr<class AEyeMenuWorld> Planets;   // i pianeti dietro a chi si arruola
	UPROPERTY() TObjectPtr<UPointLightComponent> WarGlow;
	UPROPERTY() TArray<TObjectPtr<class UExponentialHeightFogComponent>> Fogs;
	int32 RecFac = -1;
	uint32 RecKey = 0;
	bool bFromWall = false;
	float Boom = 1.f;
	UPROPERTY() TObjectPtr<USceneComponent> Wall;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Holo;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Poster;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> HoloLamps;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Planet;
	EEyeMenuSet Set = EEyeMenuSet::None;
	int32 Hot = -1;
	float Age = 0.f;
	float Warm[3] = { 0.f, 0.f, 0.f };
	FVector CamPos = FVector::ZeroVector, CamLook = FVector::ForwardVector;
};
