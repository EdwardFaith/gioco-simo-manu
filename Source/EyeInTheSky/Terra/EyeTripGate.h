// EYE IN THE SKY - (Claude di Simo) LE PORTE DEI VIAGGI DA SOLI, che restano sul terreno:
//   Ring (Seguaci): l'anello di salto calato dove si arriva. Da li' si riparte quasi subito. Un nemico che ci resta accanto se lo prende.
//   Nest (Fnord):   il nido lasciato dall'uovo. Serve per ripartire con l'uovo (o il campo base).
//   Halo (Fedeli):  l'aureola aperta alla partenza, per dodici secondi: ci entrano anche gli altri Fedeli e vanno nello stesso posto.
// Anello e nido poggiano su blocchi veri invisibili (HiddenHull): rotti quelli, vanno in pezzi, su tutti i computer.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeTripGate.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;
struct FEyeNetShot;

UCLASS()
class EYEINTHESKY_API AEyeTripGate : public AActor
{
	GENERATED_BODY()
public:
	AEyeTripGate();
	enum EKind : uint8 { Ring, Nest, Halo };
	static constexpr uint8 NetTake = 254;
	static constexpr float HaloTime = 12.f;

	/** Ogni computer mette la sua; i blocchi li mette solo chi l'ha portata (bMine). */
	static AEyeTripGate* Place(AEyeSurvivor* By, uint8 InKind, const FVector& Feet, float Yaw, bool bMine, const FVector& To = FVector::ZeroVector, float Wide = 1.f);
	/** Una porta di quel tipo che la fazione di S puo' usare, qui vicino. */
	static AEyeTripGate* Near(const AEyeSurvivor* S, uint8 InKind, float Range = 1200.f);
	static void Heard(const AEyeSurvivor* By, const FEyeNetShot& Shot);
	virtual void Tick(float Dt) override;

private:
	void Break();
	void Paint();
	UStaticMeshComponent* Piece(const TCHAR* Mesh, const FVector& At, const FRotator& R, const FVector& Size);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Glow;
	TArray<FIntVector> Cells;
	TWeakObjectPtr<AEyeSurvivor> Owner2;
	FVector Goal = FVector::ZeroVector;
	uint8 Kind = Ring;
	int32 Side = 0;
	float T = 0.f, Hold = 0.f, Size = 1.f;
	bool bOwn = false, bSeen = false;
};
