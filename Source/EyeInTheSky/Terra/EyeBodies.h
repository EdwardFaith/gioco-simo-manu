// EYE IN THE SKY - (Claude di Manu) i corpi fatti in Blender (Content/Modelli/SM_*, Tools/soldati_blender.py e umani_blender.py).
// Ogni pezzo ha quattro gruppi di istanze, uno per dettaglio (vicino pieno ... lontano semplice), scelti dalla distanza.
// Chi disegna: Begin(camera), Put(pezzo, posa, dati) per ogni pezzo di ogni corpo, End(). Il materiale e' M_Corpo.
#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EyeBodies.generated.h"

/** Istanze coi confini gia' pronti (il motore non li ricalcola guardando migliaia di pezzi). */
UCLASS()
class EYEINTHESKY_API UEyeBodyISM : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	FBox LocalBox = FBox(ForceInit);
	virtual FBoxSphereBounds CalcBounds(const FTransform& T) const override
	{
		return LocalBox.IsValid ? FBoxSphereBounds(LocalBox).TransformBy(T) : FBoxSphereBounds(T.GetLocation(), FVector(100.f), 100.f);
	}
};

/** I dati di un pezzo: la tinta (0,0,0 = com'e' fatto), quanto e' spento (i caduti), il lampo del colpo. */
struct FEyeBodyLook
{
	FLinearColor Tint = FLinearColor::Black;
	float Off = 0.f;
	float Flash = 0.f;
};

UCLASS()
class EYEINTHESKY_API UEyeBodies : public USceneComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 NumLod = 4;

	/** Il pezzo /Game/Modelli/SM_<Nome> (lo carica la prima volta); -1 se non c'e'. */
	int32 Piece(const TCHAR* Name);
	/** Ci sono i modelli? (se no, chi disegna usa i suoi blocchi di prima) */
	bool Ready();

	void Begin(const FVector& CamWorld);
	/** T: posa del pezzo rispetto a questo componente. */
	void Put(int32 Id, const FTransform& T, const FEyeBodyLook& L);
	void End();

	/** Oltre queste distanze (cm) si passa al dettaglio dopo. */
	float LodDist[NumLod - 1] = { 1600.f, 4500.f, 11000.f };
	/** Fino a quale dettaglio fanno ombra. */
	int32 ShadowLods = 2;

private:
	struct FGroup
	{
		UEyeBodyISM* C = nullptr;
		TArray<FTransform> Xf;
		TArray<float> Data, Sent;
		int32 Used = 0, Prev = 0;
	};
	UPROPERTY() TArray<TObjectPtr<UEyeBodyISM>> Comps;
	TArray<FGroup> Groups;
	TMap<FName, int32> Ids;
	FVector Cam = FVector::ZeroVector;
	FBox Box = FBox(ForceInit);
	int8 bReady = -1;
};

/** Le misure del corpo vero (Tools/umani_blender.py), dal bacino. */
namespace EyeBody
{
	constexpr float Bacino = 96.f, LC = 46.8f, LS = 50.8f, L1 = 27.7f, L2 = 33.2f;
	const FVector Anca(2.7f, 11.1f, 1.6f);
	const FVector Spalla(-2.2f, 20.3f, 50.1f);
	const FVector Collo(-1.3f, 0.f, 58.8f);
	const FVector Arma(14.f, 9.f, 24.f);     // l'impugnatura del fucile tenuto con due mani
	/** Le due gambe dal bacino: Walk -1..1 (passo), Cr 0..1 (accucciato: la sinistra in ginocchio). */
	EYEINTHESKY_API void Legs(UEyeBodies* B, int32 Coscia, int32 CosciaS, int32 Stinco, int32 StincoS, const FTransform& Pelvis, float Walk, float Cr, float Lean, const FEyeBodyLook& L);
	/** Il bacino (origine dei pezzi del busto) di chi sta in piedi su Root, girato in avanti di Lean gradi. */
	EYEINTHESKY_API FTransform Pelvis(const FTransform& Root, float Walk, float Cr, float Lean, float Big);
	/** (Claude di Manu) il busto sopra il bacino: col passo ondeggia e gira un po' (le spalle al contrario delle anche). */
	EYEINTHESKY_API FTransform Chest(const FTransform& Pelvis, float Walk);
	/** Un braccio col gomito dalla spalla: Swing avanti/indietro (gradi), Elbow piega del gomito (in avanti), Out quanto si apre di lato. */
	EYEINTHESKY_API FTransform Arm(UEyeBodies* B, int32 Upper, int32 Fore, const FTransform& Chest, bool bLeft, float Swing, float Elbow, float Out, const FEyeBodyLook& L);
}
