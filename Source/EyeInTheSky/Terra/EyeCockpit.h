// EYE IN THE SKY - LA CABINA DI GUIDA STANDARD (Claude di Simo).
//
// Un solo modello di posto di guida per tutte le navi (la nave-casa e la navetta personale): sedile con schienale
// e poggiatesta, braccioli con la cloche (destra) e la manetta (sinistra), il cruscotto basso con tre schermi, due
// consolle laterali e il mirino luminoso davanti agli occhi. La nave si costruisce intorno a questo punto: la
// telecamera del pilota (prima persona) sta negli occhi del pilota seduto qui (GetEye), e gli altri giocatori
// vedono il pilota seduto proprio su questo sedile.
//
// Coordinate del modulo: l'origine e' il pavimento sotto il centro del sedile, X avanti, Z in su, centimetri.
// Non e' un attore: lo crea e lo muove la nave che lo usa (come FEyeAvatar per i corpi).
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

class EYEINTHESKY_API FEyeCockpit
{
public:
	enum EStyle : uint8 { HomeShip = 0, Wing = 1 };

	/** Gli occhi del pilota seduto, nelle coordinate del modulo. */
	static FVector EyeLocal() { return FVector(4.f, 0.f, 124.f); }

	/** (Claude di Manu) i perni di manetta (lato 0, sinistra) e cloche (lato 1): davanti al petto, dove gli occhi li vedono. Lo stesso
	 *  punto sta in Tools/cabina_blender.py (CX, CY, CZ). */
	static FVector JointAt(int32 Side) { return FVector(54.f, Side ? 17.f : -17.f, 84.f); }
	/** Dove si stringono (a meta' impugnatura), nelle coordinate del modulo: ci vanno le mani di chi guida, viste da tutti. */
	static FVector GripAt(int32 Side) { return JointAt(Side) + FVector(0.f, 0.f, 20.f); }
	/** I Fnord non hanno mani: guidano con le due zampe davanti, infilate nelle prese. Femore e tibia (SM_W_*, scala S) dall'anca alla
	 *  punta, col ginocchio verso Pole. */
	static void SolveLeg(const FVector& Hip, const FVector& Tip, const FVector& Pole, float S, FTransform& OutFemur, FTransform& OutTibia);
	/** La punta della zampa dentro la presa, nelle coordinate della leva. */
	static FVector SocketTip(int32 Side) { return FVector(-1.1f, Side ? 0.5f : -0.5f, 21.6f); }

	void Build(AActor* InOwner, USceneComponent* Parent, EStyle InStyle, const FLinearColor& InAccent, int32 InFac = 0);
	int32 GetFaction() const { return Fac; }
	void Destroy();
	bool IsBuilt() const { return Root != nullptr; }
	void SetVisible(bool bOn);
	/** Mette il modulo nel mondo: Floor = il pavimento sotto il sedile, Rot = l'orientamento della nave. */
	void Place(const FVector& Floor, const FQuat& Rot);
	/** Gli occhi del pilota nel mondo (dopo Place). */
	FVector GetEye() const;
	/** Anima cloche, manetta e schermi. Stick: -1..1 (X beccheggio, Y rollio), Throttle 0..1. */
	void Tick(float Dt, const FVector2D& Stick, float Throttle, bool bPiloted);
	/** (Claude di Manu) dove si attaccano le mani del pilota in prima persona: si muovono con la cloche e con la manetta. */
	USceneComponent* GetStick() const { return StickJoint; }
	USceneComponent* GetThrottle() const { return ThrottleJoint; }

private:
	UStaticMeshComponent* Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough = 0.6f, float Metal = 0.f, const FRotator& Rot = FRotator::ZeroRotator);
	UStaticMeshComponent* Lit(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, const FLinearColor& Color, float Power, const FRotator& Rot = FRotator::ZeroRotator);
	USceneComponent* Joint(USceneComponent* Parent, const FVector& At, const FRotator& Rot = FRotator::ZeroRotator);

	AActor* Owner = nullptr;
	USceneComponent* Root = nullptr;
	USceneComponent* StickJoint = nullptr;
	USceneComponent* ThrottleJoint = nullptr;
	USceneComponent* Horizon = nullptr;   // gli strumenti che si muovono (Claude di Manu)
	USceneComponent* Sweep = nullptr;
	TArray<UStaticMeshComponent*> Bars;
	int32 Fac = 0;
	TArray<USceneComponent*> AllComps;
	TArray<UMaterialInstanceDynamic*> Screens;
	TArray<FLinearColor> ScreenColors;
	FLinearColor Accent = FLinearColor(1.f, 0.4f, 0.1f);
	EStyle Style = HomeShip;
	float Time = 0.f;
	float Power = 0.f;
	FVector2D StickAt = FVector2D::ZeroVector, StickV = FVector2D::ZeroVector;   // la leva ha una molla: arriva e trema un filo
	float ThrAt = 0.f, ThrV = 0.f;
	bool bVisible = true;
};
