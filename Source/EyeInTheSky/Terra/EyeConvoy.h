// EYE IN THE SKY - (Claude di Manu) I CONVOGLI DELLA GUERRA INFINITA (regola di Manu, 29 dicembre 2026).
//
// Le risorse dei punti non arrivano piu' da sole: si accumulano nella casa base e ogni due minuti PARTONO. Un carro di scorta e due mezzi che
// tirano un rimorchio vanno dal campo alla trincea piu' avanzata. Arrivano: risorse, uomini e il carro restano li'. Li distruggono: chi li ha
// assaltati si prende meta' del carico, e la fazione resta a secco (meno rinforzi) finche' non ne arriva un altro.
// Chi scorta fino in fondo e chi assalta prendono punti comando e onore.
// Decide chi ospita (AEyeWar::ConvoyTick). Vicino ai giocatori i mezzi sono veri; lontano e' un punto che cammina e puo' andargli male.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "EyeConvoy.generated.h"

class AEyeSurvivor;
class AEyeVehicle;
class UEyeBlockMesh;
struct FEyeNetConvoy;

/** Il rimorchio col carico: segue chi lo tira (ogni computer da solo), si rompe a cubetti; la vita la tiene chi ospita.
 *  E' un pawn senza nessuno dentro: cosi' colpi ed esplosioni lo trovano come trovano gli altri. */
UCLASS()
class EYEINTHESKY_API AEyeConvoyCart : public APawn
{
	GENERATED_BODY()

public:
	AEyeConvoyCart();
	static AEyeConvoyCart* Spawn(UWorld* World, AEyeVehicle* InPuller, int32 InSide, float InLife);
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Chi ospita: danno da una parte (la folla che gli spara). */
	void Hurt(float Damage, const FVector& At, int32 BySide);
	/** Chi ospita: arrivato; resta parcheggiato e dopo un po' e' vuoto. */
	void Park(float Seconds);
	int32 GetLife() const { return Life; }
	int32 GetSide() const { return Side; }
	int32 GetLastBy() const { return LastBy; }
	int32 NumCells() const;
	/** Un punto a caso del carico, nel mondo. */
	FVector SomeSpot() const;
	/** Chi cammina non ci passa attraverso; e i veicoli nemmeno (Mine: chi lo tira). */
	static bool PushOut(const UObject* Ctx, FVector& Feet, float Radius);
	static AEyeConvoyCart* Touching(const UObject* Ctx, const FTransform& Box, float HalfLen, float HalfWid, const AEyeVehicle* Mine);

private:
	void Follow(float Dt);
	void Build();
	void Chip(const FVector& At, float Damage);
	void Burst();
	UPROPERTY(Replicated) TObjectPtr<AEyeVehicle> Puller;
	UPROPERTY(Replicated) uint8 Side = 255;
	UPROPERTY(Replicated) uint8 Life = 100;
	UPROPERTY(Replicated) bool bQuiet = false;   // finisce vuoto, senza scoppiare
	UPROPERTY() TObjectPtr<UEyeBlockMesh> Body;
	float HP = 1100.f, Heading = 0.f, Tilt = 0.f, LooseT = 0.f, ParkT = -1.f, DustT = 0.f, SmashT = 0.f;
	int32 LastBy = -1;
	bool bBurst = false, bTried = false, bPlaced = false, bBitten = false;
};

namespace EyeConvoy
{
	constexpr float Every = 120.f, Pace = 520.f;
	/** Il convoglio in viaggio di Side (nullptr: nessuno). */
	const FEyeNetConvoy* Of(const UObject* Ctx, int32 Side);
	/** Dove si vede: il carico vero se c'e', se no il punto che cammina. */
	FVector Where(const UObject* Ctx, const FEyeNetConvoy& C);
	/** Quanto mancano i rinforzi a chi ha perso l'ultimo convoglio (1 = arrivano tutti). */
	float Supply(const UObject* Ctx, int32 Side);
	/** Chi vede i convogli nemici: da vicino, o col radar. */
	bool CanSee(const AEyeSurvivor* P, const FEyeNetConvoy& C);
	/** Il giocatore di questo computer: notizie e premi. */
	void Local(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	/** -EyeConquista -EyeConquistaTest -EyeConvoglioTest */
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
