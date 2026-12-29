// EYE IN THE SKY - (Claude di Simo) LA MUSICA (chiesta dall'utente), Tools/make_music.py la compone.
//
// Un brano alla volta, scelto da quello che succede, e ci si passa sfumando:
//   PERICOLO ENORME (un colosso vicino, una luna che cade qui)  >  BATTAGLIA (nemici svegli, colpi presi, navi nemiche)
//   >  SPAZIO  >  LUNA  >  il tema calmo della tua fazione.
// I brani calmi suonano due giri e poi tacciono un minuto: il silenzio fa parte della musica. La battaglia non smette appena
// uccidi l'ultimo: aspetta un po'. Il volume sta nelle opzioni (MUSICA). Ognuno sente la sua: in rete non passa niente.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EyeMusic.generated.h"

class UAudioComponent;

UCLASS()
class EYEINTHESKY_API UEyeMusic : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeMusic, STATGROUP_Tickables); }
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	enum ETrack { Calm0, Calm1, Calm2, Fight0, Fight1, Fight2, Space, Moon, Huge, Under, Rise, Num, None = -1 };
	/** Cosa dovrebbe suonare adesso (e quanto e' urgente cambiare). */
	int32 Choose();
	void Switch(int32 To);
	void Test(float Dt);

	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Players;
	int32 Now = None;
	float Look = 0.f;        // fra quanto si riguarda attorno
	float Fight = 0.f;       // quanto dura ancora la battaglia
	float HugeLeft = 0.f;
	float Played = 0.f;      // da quanto suona questo brano
	float Quiet = 0.f;       // silenzio fra un giro e l'altro
	float Volume = -1.f;
	float Hush = 1.f;        // giu' quando sei morto
	int32 LastCalm = None;
};
