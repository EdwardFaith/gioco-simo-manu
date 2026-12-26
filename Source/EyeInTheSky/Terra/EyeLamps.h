// EYE IN THE SKY - (Claude di Manu) LE LAMPADE DELLA CITTA' FANNO LUCE DAVVERO.
//
// Lampade, neon, schermi, braci e funghi luminosi erano solo blocchi accesi: brillavano, ma non illuminavano niente attorno.
// Qui si cercano i blocchi accesi vicino a chi guarda (una sezione per volta, poi si ricorda), si mettono insieme a gruppi di
// 2 metri e ai gruppi che contano di piu' si da' una luce vera del loro colore. Rotta la lampada, la luce si spegne.
// Con MegaLights (r.MegaLights.EnableForProject) tutte queste luci, e quelle gia' nel gioco, fanno anche ombra.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeLamps.generated.h"

class UPointLightComponent;

/** Un gruppo di blocchi accesi: dove mettere la luce, di che colore, quanto forte. */
struct FEyeLamp
{
	FVector At = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
	float Power = 0.f;
	FIntVector Voxel = FIntVector::ZeroValue;   // uno dei suoi blocchi (se non e' piu' acceso si ricontrolla)
};

UCLASS(NotPlaceable)
class AEyeLamps : public AActor
{
	GENERATED_BODY()
public:
	AEyeLamps();
	virtual void Tick(float Dt) override;
	/** Lo crea se manca (uno per mondo, su ogni computer). */
	static void Ensure(const UObject* Ctx);
	/** Quante luci al massimo, secondo il livello di grafica. */
	static int32 MaxLights;
	/** Le luci possono fare tutte ombra? (MegaLights acceso e scheda video coi raggi) */
	static bool AllShadows();

private:
	struct FSlot
	{
		TObjectPtr<UPointLightComponent> L = nullptr;
		FEyeLamp Lamp;
		bool bUsed = false;
		float Fade = 0.f, Seed = 0.f;
	};
	struct FSec { TArray<FEyeLamp> Lamps; float Checked = -1.f; };
	TArray<FSlot> Slots;
	TMap<FIntVector, FSec> Cache;
	float Time = 0.f, RankT = 0.f, ShadowT = 0.f;
	void Scan(const FVector& Eye);
	void Rank(const FVector& Eye, const FVector& Look);
	void Shadows();
};
