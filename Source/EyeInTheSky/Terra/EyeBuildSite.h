// EYE IN THE SKY - (Claude delle costruzioni) I COSTRUTTORI, uno per fazione (Tools/gru_blender.py, Tools/costruttori_blender.py).
//   Seguaci  la gru-ragno: cammina attorno alla caserma, prende un pezzo di muro dalla catasta, gira la torre, lo cala dove manca e i robot lo saldano
//   Fedeli   il coro: statue che galleggiano e cantano; a ogni frase un cerchio d'oro sale lungo i muri e le macerie tornano al loro posto
//   Fnord    la larva: striscia attorno, si alza e sputa resina; la caserma cresce dal centro verso fuori (SortSolid)
// Ci sono finche' gli operai lavorano (AEyeWar::BuildTick, CoreTick). Chi ospita decide chi c'e' e cosa gli manca (FEyeNetConquest::Rigs); il
// movimento lo calcola ogni computer dallo stesso orologio (Born), quindi stanno nello stesso posto per tutti senza mandare posizioni.
// Si rompono a pezzi: una gru perde le zampe, il coro un cantore alla volta, la larva gli anelli. Senza, gli operai vanno a meno di meta'.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tasks/Task.h"
#include "EyeBuildSite.generated.h"

class AEyeWar;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;
struct FEyeNetConquest;
struct FEyeNetRig;

/** Il giro attorno a un posto: un quadrato con gli angoli tondi. S in cm lungo il giro, Out quanto in fuori dal muro. */
struct FEyeSiteTrack
{
	FVector Feet = FVector::ZeroVector;
	FRotator Yaw = FRotator::ZeroRotator;
	double Half = 1000.0;
	double Len(double Out) const { return 8.0 * Half + 2.0 * PI * Out; }
	FVector At(double S, double Out, FVector* Along = nullptr) const;
};
/** Quanto spazio c'e' attorno (lo misura chi ospita, in un lavoro a parte, sul mondo com'e' nato). */
struct FEyeSiteWay { bool bRound = true; double Arc0 = 0.0, ArcLen = 0.0; TArray<FVector2f> Spots; };

namespace EyeBuildSite
{
	/** I colpi passano da RayBarracks/HitBarracks: RigBit | pezzo << PartShift | posto (il punto, o la citta' | CoreBit). */
	constexpr int32 RigBit = 1 << 27, PartShift = 20, PartMask = 15 << 20;

	// --- chi ospita ---
	/** Qui si sta lavorando adesso (da BuildTick e CoreTick, ogni giro). */
	void Working(AEyeWar* War, FEyeNetConquest& S, int32 Place, int32 Side);
	/** Chi arriva, chi se ne va, chi torna dopo che l'hanno rotto. */
	void ServerTick(AEyeWar* War, FEyeNetConquest& S, float Dt);
	/** Quanto rende il cantiere: 1 col suo costruttore, meno se e' rotto. */
	float Pace(const FEyeNetConquest& S, int32 Place);
	void ServerHit(AEyeWar* War, FEyeNetConquest& S, int32 Id, float Damage, int32 BySide);
	void ServerBlast(AEyeWar* War, FEyeNetConquest& S, const FVector& Center, float Radius, float Damage);

	// --- tutti ---
	void Tick(AEyeWar* War, float Dt);
	int32 Ray(const UObject* Ctx, const FVector& Start, const FVector& Dir, float& Best, int32 IgnoreSide);
	void Spark(const UObject* Ctx, int32 Id, const FVector& At, float Damage);
	bool Push(const UObject* Ctx, FVector& Center, float Radius);
	/** L'ordine dei blocchi: dal basso (Seguaci, a pannelli; Fedeli), dal centro (Fnord). Ordina FPlan::Solid. */
	void SortSolid(int32 Style, int32 Box, TArray<int32>& Solid);
}

/** Un costruttore al lavoro. Uno per posto, fatto da ogni computer per conto suo (EyeBuildSite::Tick). */
UCLASS()
class AEyeBuildSite : public AActor
{
	GENERATED_BODY()
public:
	AEyeBuildSite();
	void Setup(AEyeWar* InWar, const FEyeNetRig& R);
	/** Lo stato da chi ospita: cosa manca, se se ne va, quanto e' passato. */
	void Read(const FEyeNetRig& R, float Clock);
	/** (chi ospita) la misura dello spazio e' finita: la scrive, e il costruttore arriva adesso. */
	void Measured(FEyeNetRig& R, float Clock);
	void Leave() { bLeaving = true; }
	bool Over() const { return bLeaving && Away >= 1.f; }
	virtual void Tick(float Dt) override;

	int32 GetPlace() const { return Place; }
	int32 GetSide() const { return Side; }
	bool RayPart(const FVector& Start, const FVector& Dir, float& Best, int32& OutPart) const;
	bool PushOut(FVector& Center, float Radius) const;
	/** Il pezzo piu' vicino a uno scoppio e a che distanza (chi ospita). */
	int32 NearPart(const FVector& P, float& OutD) const;
	void Spark(const FVector& At, float Damage);
	// (prove) dov'e' il suo corpo, quanti pezzi stanno dentro un muro, e una riga che lo racconta
	bool Spot(FVector& Out) const;
	int32 Buried(FString& Who) const;
	FString Tell() const;

private:
	struct FBall { FVector C; float R; int32 Part; };
	struct FFall { TWeakObjectPtr<UStaticMeshComponent> M; FVector V, W; float T = 0.f; bool bDown = false; };
	struct FLeg { FVector Foot, From, To; float T = 1.f; };

	UStaticMeshComponent* Piece(const TCHAR* Name, float Scale = 1.f);
	UInstancedStaticMeshComponent* Swarm(const TCHAR* Name, int32 Num);
	UPointLightComponent* Lamp(const FLinearColor& C, float Radius);
	/** Un punto del giro attorno al posto (S in cm lungo il quadrato con gli angoli tondi, Out quanto in fuori) e la direzione. */
	FVector Ring(double S, double Out, FVector* Along = nullptr) const;
	double RingLen(double Out) const;
	float GroundAt(const FVector& P) const;
	/** Dove c'e' spazio nel giro: l'arco libero piu' lungo (tutto, se si puo' girare). La misura parte da sola su chi ospita; gli altri la ricevono. */
	void Survey(double Out, double Need, double Up, double Slim = 0.0, double SlimUp = 0.0);      // Slim: piu' in alto basta meno spazio
	/** Lungo l'arco libero, avanti e indietro (o in tondo). */
	double Wander(double Dist) const;
	/** Dove va il prossimo pezzo: fra i blocchi che mancano, quello piu' vicino a Near. */
	FVector Target(const FVector& Near, int32 Seed);
	void Refresh();
	void Lose(int32 Part);
	void Drop(UStaticMeshComponent* M, const FVector& Kick);

	void SetupCrane();
	void SetupChoir();
	void SetupLarva();
	void TickCrane(float Dt);
	void TickChoir(float Dt);
	void TickLarva(float Dt);

	UPROPERTY() TObjectPtr<AEyeWar> War;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> P;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Many;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
	TArray<FBall> Balls;
	TArray<FFall> Falls;
	TArray<FLeg> Legs;
	TArray<FVector> Todo;      // i blocchi che mancano, nell'ordine in cui verranno messi
	FVector Feet = FVector::ZeroVector;
	FRotator Yaw = FRotator::ZeroRotator;
	double Half = 1000.0, Tall = 1500.0, Arc0 = 0.0, ArcLen = 0.0, RingOut = 500.0;
	bool bRound = true, bLeaving = false, bNear = true, bWalls = false;
	int32 Place = -1, Side = 0;
	uint16 Gone = 0;
	float T = 0.f, Away = 0.f, TodoT = 0.f, NoiseT = 0.f, Sc = 1.f, Fall = 0.f, Hurt = 0.f;
	int32 Beat = -1, Cursor = 0;
	FVector Aim = FVector::ZeroVector, Hook = FVector::ZeroVector, HookV = FVector::ZeroVector, Lean = FVector::ZeroVector, Mouth = FVector::ZeroVector;
	float Turn = 0.f, Luff = -8.f, Dip = 0.f, Rear = 0.f, Born = -1.f;
	bool bWasUp = false, bClang = false;
	TArray<FVector2f> Spots;   // i posti dei cantori: dove nel giro, e quanto in fuori
	UE::Tasks::TTask<TSharedPtr<FEyeSiteWay>> Asked;
	bool bReady = false, bAsked = false;   // lo spazio e' misurato: si puo' lavorare
	TArray<FVector> Shot;      // dove vanno gli sputi (o le macerie) di questa battuta
};
