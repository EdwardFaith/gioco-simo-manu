// EYE IN THE SKY - (Claude delle costruzioni) IL SABOTAGGIO, il modo di spegnere gli scudi scelto da Simo (29 dicembre 2026).
//   Si arriva a piedi al generatore (il nucleo di una citta', il cuore di una caserma), si tiene premuto F (X sul controller) e si pianta una carica;
//   scoppia dopo venti secondi e il generatore salta. Intanto chi difende corre li': se un suo soldato ci resta accanto sei secondi, o un giocatore
//   tiene premuto F, la carica e' tolta. Gli spari sul generatore continuano a valere, ma un quarto di prima (ArmorOf).
// Decide chi ospita (FEyeNetConquest::Sabotages); chi entra chiede con Server_Sabotage. Nessuna barra: si vede e si sente dalla carica, che accelera.
// I modelli delle cariche: Tools/cariche_blender.py.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "EyeSabotage.generated.h"

class AEyeSurvivor;
class UPointLightComponent;
class UStaticMeshComponent;

namespace EyeSabotage
{
	constexpr float Fuse = 20.f;          // secondi allo scoppio
	constexpr float PlantHold = 1.8f;     // quanto si tiene premuto per piantarla
	constexpr float PullHold = 2.6f;      // e per toglierla
	constexpr float SoldierPull = 6.f;    // un soldato da solo
	constexpr float Armor = 0.25f;        // quanto passa degli spari e degli scoppi sul generatore
	constexpr float WakeAfter = 2.5f;     // nel tempio: dalla carica alle statue che si svegliano
	/** Le statue della sala alta di un tempio dei Fedeli (le sei piu' lontane da At), dove escono i difensori quando suona l'allarme. Falso: qui il cuore sta a terra. */
	bool Wakers(const UObject* Ctx, int32 Point, const FVector& At, TArray<FVector>& Out);
	/** Una carica accesa a meno di Near da qui? OutAt dove. (chi ospita: la folla ci manda le mani, EyeHorde.cpp) */
	bool Ticking(const UObject* Ctx, const FVector& Goal, FVector& OutAt, float Near = 900.f);
}

/** La carica che si vede: il corpo piantato, il pezzo che si muove, la luce che accelera. */
UCLASS()
class UEyeCharge : public USceneComponent
{
	GENERATED_BODY()
public:
	UEyeCharge() { PrimaryComponentTick.bCanEverTick = true; }
	static UEyeCharge* Plant(AActor* Owner, int32 InSide, const FVector& At, const FVector& N);
	void SetLeft(float Sec) { if (FMath::Abs(Sec - Left) > 1.2f) { Left = Sec; } }
	float GetLeft() const { return Left; }
	/** Via: scoppiata, o tolta (cade in pezzi). */
	void Finish(bool bBoom);
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn) override;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Live;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
	int32 Side = 0;
	float Left = 20.f, T = 0.f, BeepT = 0.f, Pulse = 0.f, Grow = 0.f, Turn = 0.f;
};
