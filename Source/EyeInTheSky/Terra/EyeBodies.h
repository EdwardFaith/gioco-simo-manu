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

/** (Claude di Manu) Una ferita di un soldato della folla: un buco a cubetti (come Core/EyeCarve, ma per le istanze). Il punto e' nello
 *  spazio del corpo (dai piedi, girato come lui); la prima volta che si disegna resta attaccata ai pezzi che tocca. */
struct FEyeWound
{
	struct FBind { int16 Ord = -1, Id = -1; FVector3f L = FVector3f::ZeroVector; };
	static constexpr int32 MaxBinds = 4;
	FVector3f P = FVector3f::ZeroVector;
	float R = 0.f;
	FBind B[MaxBinds];
	int32 N = 0;
	bool bNew = true;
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
	/** I Put fra questi due sono un corpo solo, con queste ferite (Root: i suoi piedi, rispetto a questo componente). */
	void BeginBody(TArray<FEyeWound>* InWounds, const FTransform& Root);
	void EndBody();

	/** Oltre queste distanze (cm) si passa al dettaglio dopo. */
	float LodDist[NumLod - 1] = { 1600.f, 4500.f, 11000.f };
	/** Fino a quale dettaglio fanno ombra. */
	int32 ShadowLods = 3;

private:
	struct FGroup
	{
		UEyeBodyISM* C = nullptr;
		TArray<FTransform> Xf;
		TArray<float> Data, Sent;
		int32 Used = 0, Prev = 0, Num = 0;   // Num: quanti dati per istanza
	};
	static constexpr int32 PieceHoles = 4;
	void MakeGroup(FGroup& G, UStaticMesh* Mesh, int32 Lod, UMaterialInterface* Mat, int32 Num);
	void Add(FGroup& G, const FTransform& T, const FEyeBodyLook& L, const FVector4f* Holes);
	int32 Pierce(int32 Id, const FTransform& T, FVector4f* Out);
	UPROPERTY() TArray<TObjectPtr<UEyeBodyISM>> Comps;
	TArray<FGroup> Groups;
	TArray<FGroup> Torn;            // i pezzi bucati (M_CorpoRotto): nascono col primo buco
	TArray<int32> TornOf;           // per ogni gruppo il suo bucato, o -1
	TArray<FEyeWound>* Wounds = nullptr;
	FVector WoundAt[8];
	struct FNear { float D = 1e9f; FEyeWound::FBind B; };
	FNear WoundNear[8];
	int32 Ord = 0;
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
	/** (Claude di Manu) COME STA un corpo umano adesso: da qui escono tutte le ossa. Il piede in appoggio resta FERMO a terra
	 *  (Cycle = quanti cm si fanno in un giro di Phase), il ginocchio lo trova da solo la gamba. */
	struct FStance
	{
		float Phase = 0.f;                       // il passo (radianti): a 0 il piede sinistro tocca terra davanti
		float Speed = 0.f;                       // cm al secondo
		FVector2f Dir = FVector2f(1.f, 0.f);     // verso dove cammina, visto dal corpo (di lato, indietro)
		float Cr = 0.f;                          // 0..1 accucciato (da fermo: il ginocchio sinistro a terra)
		float Lean = 0.f, Side = 0.f;            // quanto si butta avanti e di lato (gradi)
		float Flinch = 0.f;                      // 0..1 il colpo appena preso
		float Clock = 0.f;                       // l'orologio del respiro e del peso che passa da un piede all'altro
		float Limp = 0.f;                        // 0..1 caduto: le gambe si lasciano andare
		// (Claude di Simo) come sta un soldato: pronto a sparare, girato sul posto, ferito
		float Guard = 0.f;                       // 0..1 la guardia: ginocchia morbide, piedi sfalsati
		float Turn = 0.f;                        // 0..1 si sta girando da fermo: i piedi si alzano e rifanno il passo
		float Hurt = 0.f;                        // 0..1 zoppica: la destra regge poco, il corpo ci casca sopra
	};
	struct FPose
	{
		FTransform Pelvis, Chest, Leg[2][2];     // le gambe: [0 sinistra, 1 destra][coscia, stinco]
		float Swing = 0.f;                       // -1..1: la gamba sinistra e' avanti (le braccia vanno al contrario)
		float Lean = 0.f, Yaw = 0.f, Run = 0.f;  // quanto il petto e' inclinato e girato: testa e fucile lo raddrizzano
	};
	/** Quanti cm si fanno in un giro di passo (due passi) a questa velocita'. */
	inline float Cycle(float Speed) { return 110.f + Speed * 0.3f; }
	EYEINTHESKY_API void Stand(const FTransform& Root, const FStance& S, float Big, FPose& Out);
	EYEINTHESKY_API void Legs(UEyeBodies* B, int32 Coscia, int32 CosciaS, int32 Stinco, int32 StincoS, const FPose& P, const FEyeBodyLook& L);
	/** Un braccio col gomito dalla spalla: Swing avanti/indietro (gradi), Elbow piega del gomito (in avanti), Out quanto si apre di lato. */
	/** (Claude di Simo) IL BRACCIO CHE ARRIVA: la spalla in Shoulder, la mano in Hand, il gomito dalla parte di Pole. Quanto girano omero (Up) e avambraccio (Fore). */
	EYEINTHESKY_API void Bend(const FVector& Shoulder, const FVector& Hand, const FVector& Pole, float A, float B, FQuat& Up, FQuat& Fore);
	/** Un braccio con la mano in un punto del petto: gesti, casse, martelli. Rende l'avambraccio. */
	EYEINTHESKY_API FTransform Reach(UEyeBodies* B, int32 Upper, int32 Fore, const FTransform& Chest, bool bLeft, const FVector& Hand, const FEyeBodyLook& L);
	EYEINTHESKY_API FTransform Arm(UEyeBodies* B, int32 Upper, int32 Fore, const FTransform& Chest, bool bLeft, float Swing, float Elbow, float Out, const FEyeBodyLook& L);
}
