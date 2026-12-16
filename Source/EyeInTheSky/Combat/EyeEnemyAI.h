// EYE IN THE SKY - IA del nemico. Semplice e leggibile:
// vede un bersaglio -> si ferma, mira, dopo un tempo di reazione spara.
// Non lo vede -> lo insegue (navmesh, o in linea retta se manca).
// Stile Hotline Miami: all'inizio e' IGNARO (sta fermo). Si allerta quando ti vede
// o quando senti uno sparo vicino (AlertNear). La spada non fa rumore.
// Tutto il tempo passa dal Tick, cosi' il Fermo Tempo la congela davvero.
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EyeEnemyAI.generated.h"

class AEyeCharacter;

UCLASS()
class EYEINTHESKY_API AEyeEnemyAI : public AAIController
{
	GENERATED_BODY()

public:
	AEyeEnemyAI();

	virtual void Tick(float DeltaSeconds) override;

	/** Secondi tra "ti vedo" e il primo colpo. La finestra in cui reagisci. */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float ReactionTime = 0.7f;

	/** Errore di mira in gradi. */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float AimSpreadDegrees = 2.f;

	/** Oltre questa distanza non ti vede. */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float SightRange = 5000.f;

	/** Oltre questa distanza non ti insegue nemmeno. */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float ChaseRange = 9000.f;

	/** Appena nato non spara per questi secondi (niente morti appena entri). */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float SpawnGrace = 2.5f;

	/** Da ignaro reagisce piu' lentamente (lo sorprendi). */
	UPROPERTY(EditAnywhere, Category = "Eye|AI")
	float UnawareExtraReaction = 0.5f;

	/** Uno sparo allerta i nemici entro Radius. */
	static void AlertNear(const UWorld* World, const FVector& Location, float Radius);

	bool IsAlerted() const { return bAlerted; }

protected:
	AEyeCharacter* FindTarget(AEyeCharacter* Me) const;

	float SeenTime = 0.f;
	bool bChasingDirectly = false;
	bool bAlerted = false;
	float AliveTime = 0.f;
};
