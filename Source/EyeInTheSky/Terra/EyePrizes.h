// EYE IN THE SKY - (Claude di Simo) GLI OBIETTIVI UNICI DEI PIANETI (PIANETI.md). Vedi EyePrizes.cpp; i luoghi: Terra/EyeTerraGenPrize.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraGen.h"
#include "EyePrizes.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;

namespace EyePrizes
{
	enum EPrize : int32 { Factory, GasTowers, Crystals, Port, Heart, Temple, Awakening, Num };
	constexpr int32 PerkShift = 20;      // i bit dei premi in FEyeNetConquest::Perks (0..7 bonus delle citta', 16..19 poteri dei pianeti)
	constexpr float NodeRange = 380.f;   // quanto vicino bisogna stare al comando

	/** L'Id di un luogo e' l'obiettivo di un pianeta? Ritorna il pianeta (-1 no). */
	inline int32 PlanetOfPlace(uint64 Id) { return (Id >> 56) == 0x50 ? (int32)(Id & 0xFFFF) : -1; }
	EYEINTHESKY_API const TCHAR* Title(int32 Prize);
	EYEINTHESKY_API const TCHAR* GiftText(int32 Prize);
	/** Il comando numero K (mondo, al suolo). */
	EYEINTHESKY_API FVector NodeAt(const EyeTerra::FPlace& P, int32 K);
	/** La fazione tiene questo obiettivo? */
	EYEINTHESKY_API bool Has(const UObject* Ctx, int32 Side, int32 Prize);
	int32 ArmiesOf(const UObject* Ctx, int32 Side);
	int32 GoodsOf(const UObject* Ctx, int32 Side);
	/** I bit da aggiungere ai Perks della fazione. */
	int32 PerksOf(const UObject* Ctx, int32 Side);
	/** Il riquadro sullo schermo (EyePosts::GetPanel). */
	void Panel(const AEyeSurvivor* Me, const EyeTerra::FPlace& P, FString& Line, float& Progress);

	struct FMark { FVector At; FString Label; FLinearColor Color; };
	void Marks(const AEyeSurvivor* Me, TArray<FMark>& Out);

	/** Su tutti i computer (AEyeWar::Tick): le luci dei comandi e l'Occhio del tempio. */
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);   // -EyePremiTest [-EyePremio=0..6], -EyePremiDuo
}

/** Le luci dell'obiettivo vicino: tre comandi (rossi, poi del colore di chi li accende) e il simbolo che gira al centro. Solo qui, non in rete. */
UCLASS()
class AEyePrizeLights : public AActor
{
	GENERATED_BODY()
public:
	AEyePrizeLights();
	void Build(const EyeTerra::FPlace& InPlace, int32 InPrize);
	virtual void Tick(float Dt) override;
	uint64 PlaceId = 0;

private:
	UStaticMeshComponent* Shape(const TCHAR* Name, const FVector& At, const FVector& Size, const FRotator& Rot);
	void Paint(UStaticMeshComponent* M, const FLinearColor& C, float Em);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Orbs;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beams;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sign;
	float Time = 0.f, Next = 0.f;
};
