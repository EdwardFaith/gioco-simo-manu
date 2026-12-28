// EYE IN THE SKY - (Claude di Simo) LA TRAVERSATA: i tre mezzi di squadra (treno orbitale, cattedrale volante, verme stellare) si attraversano A PIEDI.
// Fra la salita e il portale il mezzo sta fermo in un punto dello spazio sopra la partenza (sono le scie che corrono): cosi' le posizioni di tutti,
// giocatori e soldati, sono le stesse su ogni computer. Il pavimento e' fatto di cubi "solo per chi cammina" (AEyeVoxelWorld::SetWalkSolids).
// Due volanti nemici si affiancano: abbattuti in tempo (torrette [F], o le armi) non scaricano nessuno; se no gli assalitori salgono a bordo.
// Ogni computer ha la sua copia (AEyeTripRide non viaggia in rete); i soldati li mette chi ospita, i colpi ai volanti sono FEyeNetShot 253.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeRobotParts.h"
#include "EyeTripRide.generated.h"

class AEyeSurvivor;
class AEyeTerraEnemy;
class UStaticMeshComponent;
struct FEyeNetShot;

UCLASS()
class EYEINTHESKY_API AEyeTripRide : public AActor
{
	GENERATED_BODY()
public:
	AEyeTripRide();
	static constexpr float Len = 42.f;
	static constexpr uint8 NetHit = 253;

	/** La traversata del mezzo di Lead, partito da From. */
	static AEyeTripRide* Open(AEyeSurvivor* Lead, const FVector& From, int32 InSide);
	/** Il pavimento che c'e' in quel punto (nullptr: nessuno). */
	static const TSet<FIntVector>* DeckAt(const FVector& P);
	/** Dove si sale: Seat 0 chi guida, poi gli altri. */
	FVector Spot(int32 Seat) const;
	/** Prima del movimento di chi gioca qui: le torrette, e chi cade viene ripreso. */
	void Hands(AEyeSurvivor* S);
	FString Prompt(const AEyeSurvivor* S) const;
	FVector RaidAt() const;   // per la prova: il volante piu' vicino
	/** S ha sparato con la sua arma: colpisce un volante? */
	void Fired(AEyeSurvivor* S);
	static void Heard(const FEyeNetShot& Shot);
	void Close();
	float Left() const { return FMath::Max(0.f, Len - T); }

	virtual void Tick(float Dt) override;

private:
	struct FTurret { FVector At; USceneComponent* Head = nullptr; };
	struct FRaid
	{
		USceneComponent* Body = nullptr;
		EyeRobot::FSet Rig;
		float Start = 0.f, HP = 520.f, Shot = 0.f, Fall = 0.f;
		int32 Side = 0;
		float Hand = 1.f;
		bool bDropped = false, bDown = false;
	};
	void Build();
	void Floor(int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1);
	UStaticMeshComponent* Piece(const TCHAR* Mesh, const FVector& At, const FRotator& R, const FVector& Size, USceneComponent* On = nullptr);
	void Box(const FVector& At, const FVector& Size, const FLinearColor& C, float Glow, const TCHAR* Shape = TEXT("Cube"));
	/** Un colpo lungo una retta: toglie vita ai volanti. */
	bool Ray(const FVector& A, const FVector& B, float Damage, bool bMine);
	void TickRaid(FRaid& R, float Dt);
	void Drop(FRaid& R);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	TSet<FIntVector> Cells;
	TArray<FTurret> Turrets;
	TArray<FRaid> Raids;
	TArray<TWeakObjectPtr<AEyeTerraEnemy>> Boarders;
	TWeakObjectPtr<AEyeSurvivor> Hero, Leader;
	FVector Half = FVector::ZeroVector;   // mezza lunghezza e mezza larghezza del ponte
	int32 Side = 0, Seated = -1;
	float T = 0.f, Gun = 0.f, Streak = 0.f;
	bool bTold = false;
};
