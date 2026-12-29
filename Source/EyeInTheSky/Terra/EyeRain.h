// EYE IN THE SKY - (Claude di Manu) LA PIOGGIA E IL FUMO LONTANO.
//
// PIOGGIA: righe d'acqua attorno alla camera. Ogni goccia sa dove finisce (il blocco piu' alto sotto di lei): sotto un
// tetto o un cavalcavia non piove, e dalla finestra si vede piovere fuori. Dove cade fa uno schizzo.
// COLONNE DI FUMO: incendi fermi in punti fissi della citta' (uguali per tutti i giocatori), alte un centinaio di metri.
// LAMPI: nelle tempeste (EyeClimate::Storm) il cielo si accende e dopo un po' arriva il tuono.
// Quanto piove e quanto e' bagnato lo decide EyeClimate; l'asfalto lucido lo fa il materiale (Tools/build_wet_materials.py).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeRain.generated.h"

class UInstancedStaticMeshComponent;
class UAudioComponent;

UCLASS()
class EYEINTHESKY_API AEyeRain : public AActor
{
	GENERATED_BODY()

public:
	AEyeRain();
	static AEyeRain* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaSeconds) override;

	/** Quanto accende il cielo il lampo di adesso (0..1). */
	float GetFlash() const { return Flash; }
	/** (Claude di Simo) quanto piove adesso (0..1). */
	float GetRain() const { return Rain; }
	/** Una ciminiera accesa: finche' la si richiama (almeno ogni 2 secondi) dalla bocca sale una colonna di fumo continua. Wide: la bocca, in cm. */
	void Chimney(const FVector& Mouth, float Wide);

private:
	struct FDrop { FVector P = FVector::ZeroVector; float Floor = 0.f; float Wait = 0.f; float Splash = -1.f; float Len = 60.f; };
	struct FColumn { FVector Base; float Seed; };
	struct FChimney { FVector Mouth = FVector::ZeroVector; float Wide = 100.f, Until = -1.f, Born = 0.f; };

	void UpdateRain(float Dt, const FVector& Cam, float Rate);
	void UpdateSmoke(float Dt, const FVector& Cam, float Alt);
	void UpdateStorm(float Dt, const FVector& Cam, int32 Planet, bool bAir);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainISM;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SmokeISM;
	UPROPERTY() TObjectPtr<UAudioComponent> RainLoop;

	TArray<FDrop> Drops;
	TArray<FTransform> Xf;
	TArray<FColumn> Cols;
	TArray<FChimney> Chims;
	TArray<FTransform> SmokeXf;
	float Rain = 0.f, Flash = 0.f, FlashT = 10.f, NextFlash = 8.f, ColTimer = 0.f, EmberTimer = 0.f, Time = 0.f, Indoor = 0.f;
	bool bRainHidden = true;

	static constexpr int32 MaxDrops = 1100;
	static constexpr int32 MaxCols = 6;
	static constexpr int32 Puffs = 24;
	static constexpr int32 MaxChims = 10;
	static constexpr int32 ChimPuffs = 16;
};
