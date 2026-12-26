// EYE IN THE SKY - (Claude di Simo) IL PIANETA DELLA FAZIONE dietro a chi si arruola, chiesto da Simo.
//   Scelto il manifesto il muro salta in aria, e dietro c'e' il mondo della fazione:
//   Seguaci: la piazza d'armi, i robot che marciano, i carri, i caccia, la torre con l'Occhio;
//   Fedeli:  la terrazza sopra le nuvole, gli angeli in volo, l'Arcangelo sospeso, le piume;
//   Fnord:   dentro l'alveare, il ragno gigante, le uova che pulsano, gli insetti per terra.
//   Cambiando il personaggio la scena risponde (React).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeAvatar.h"
#include "EyeMenuWorld.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeMenuWorld : public AActor
{
	GENERATED_BODY()

public:
	AEyeMenuWorld();
	virtual void Tick(float Dt) override;
	static AEyeMenuWorld* Make(UWorld* World, const FVector& At);

	/** Mostra il mondo della fazione; bCrash: col muro che crolla (il manifesto era in PosterY). -1 = niente. */
	void Open(int32 Fac, bool bCrash, const float* PosterY);
	/** Il personaggio e' cambiato: un robot pesta il piede, piovono piume, le uova si gonfiano. */
	void React();
	/** Dove sta chi si arruola, e da dove lo si guarda (rispetto a questo attore). */
	FVector GetSpot() const;
	void GetView(FVector& OutPos, FVector& OutLook) const { OutPos = Pos; OutLook = Look; }

private:
	struct FWalker { TObjectPtr<USceneComponent> Seat, Leg[2], Knee[2], Ankle[2], Bust, Arm; float Phase = 0.f, X = 0.f, Wide = 0.f, Speed = 0.f, Yaw = 0.f; bool bFloat = false; };
	struct FMan { TWeakObjectPtr<USceneComponent> Seat; FEyeAvatar Body; int32 Role = 0; float Phase = 0.f, Rad = 0.f, High = 0.f, Speed = 0.f; FVector Mid = FVector::ZeroVector; };
	struct FJet { TObjectPtr<USceneComponent> Seat; float Age = 0.f, Long = 0.f; FVector A = FVector::ZeroVector, B = FVector::ZeroVector; };
	struct FChunk { FVector P = FVector::ZeroVector, V = FVector::ZeroVector; FRotator R = FRotator::ZeroRotator, Spin = FRotator::ZeroRotator; float Wait = 0.f; bool bStay = false; };
	struct FBit { FVector P = FVector::ZeroVector; float Yaw = 0.f, Size = 1.f, Phase = 0.f, Speed = 1.f; };

	USceneComponent* Knot(USceneComponent* Parent, const FVector& At);
	UStaticMeshComponent* Put(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Scale = 1.f, float Yaw = 0.f, bool bLeft = false, bool bShadow = true);
	UInstancedStaticMeshComponent* Crowd(USceneComponent* Parent, const TCHAR* Name, int32 N, bool bShadow);
	UPointLightComponent* Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius);
	void Robot(USceneComponent* Parent, const TCHAR* F, float X, float Wide, float Speed, float Phase, bool bFloat);
	void Jet(USceneComponent* Parent, const TCHAR* Name, float Scale);
	void Man(USceneComponent* Parent, int32 Fac, int32 Job, const FVector& Mid, float Rad, float High, float Speed, float Phase);
	void Build(int32 Fac);
	void TickWall(float Dt);
	void TickSpider(float Dt);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Home;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wall;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sheets;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Plumes;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Eggs;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bugs;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Halo;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Pulse;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Bone;
	TArray<FWalker> Walkers[3];
	TArray<TUniquePtr<FMan>> Men[3];
	TArray<FJet> Jets[3];
	TArray<FChunk> Chunks;
	FChunk SheetMove[3];
	TArray<FBit> PlumeBit, EggBit, BugBit;
	bool bBuilt[3] = { false, false, false };
	bool bBoomed = false;
	int32 Now = -1;
	float Age = 0.f, Crash = 99.f, Kick = 0.f, Shake = 0.f, PuffT = 0.f, BlastY = 0.f;
	FVector Pos = FVector::ZeroVector, Look = FVector::ForwardVector;
};
