// EYE IN THE SKY - TERRA: l'Occhio che fa da sole.
//
// Il sole di questo pianeta e' un OCCHIO immenso (un quinto del cielo). Di
// giorno e' aperto e attraversa il cielo da est a ovest; la luce del mondo
// viene da lui. La sera si chiude: la notte e' l'Occhio che dorme (resta una
// fessura rossa). Ogni tanto sbatte la palpebra (il mondo si spegne per un
// attimo). La pupilla si stringe se lo guardi fisso; ogni tanto ti cerca.
//
// Il cielo cambia colore con le ore: alba rossa, mattino d'ocra, mezzogiorno
// verde malato, pomeriggio d'ambra, tramonto viola, notte blu-sangue.
// Il regista (AEyeTerraDirector) legge la "tavolozza" dell'ora e la applica a
// luce, atmosfera, nebbia e luce del cielo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeTerraSky.generated.h"

class UStaticMeshComponent;

/** Come appare il mondo a una certa ora. */
struct FEyeSkyLook
{
	FLinearColor Rayleigh = FLinearColor(0.26f, 0.32f, 0.5f);
	FLinearColor SkyTint = FLinearColor(2.4f, 1.9f, 1.5f);   // SkyLuminanceFactor
	FLinearColor SunColor = FLinearColor(1.f, 0.62f, 0.38f);
	float SunIntensity = 6.5f;
	FLinearColor FogTint = FLinearColor::White;              // moltiplica il colore di nebbia del bioma
	float SkyLight = 1.5f;
	float EyeBright = 1.f;
	const TCHAR* Name = TEXT("");

	static FEyeSkyLook Lerp(const FEyeSkyLook& A, const FEyeSkyLook& B, float T);
};

UCLASS()
class EYEINTHESKY_API AEyeTerraSky : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraSky();

	static AEyeTerraSky* Get(const UObject* WorldContext);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 0..1: 0 alba, 0.33 mezzogiorno, 0.68 tramonto, 0.72..0.97 notte. */
	UPROPERTY(EditAnywhere, Category = "Terra")
	float DayTime = 0.08f;

	/** Durata di un giorno intero, in secondi. */
	UPROPERTY(EditAnywhere, Category = "Terra")
	float DayLength = 1500.f;

	bool bFrozen = false;

	/** Direzione VERSO l'Occhio (dal mondo al cielo). */
	FVector GetSunDir() const { return SunDir; }
	const FEyeSkyLook& GetLook() const { return Look; }
	/** 0 notte piena .. 1 giorno pieno. */
	float GetDaylight() const { return Daylight; }
	bool IsNight() const { return Daylight < 0.25f; }
	/** 0..1: quanto e' aperta la palpebra adesso. */
	float GetOpen() const { return Open; }
	/** Lo stai guardando fisso? (0..1) */
	float GetStare() const { return Stare; }
	/** Nome dell'ora per l'HUD ("ALBA", "NOTTE"...). */
	const TCHAR* GetHourName() const { return Look.Name; }
	/** Ore e minuti del giorno (giorno di 24 ore finte). */
	FString GetClock() const;
	int32 GetDay() const { return Day; }

	/** L'Occhio si spalanca e ti guarda (dopo una strage, un'esplosione enorme...). */
	void Widen(float Seconds);
	void SetTimeOfDay(float T) { DayTime = FMath::Frac(T); }

private:
	void Evaluate();
	/** (Claude di Manu) Il cielo del pianeta dove sei (EyePlanetSky.cpp): nuvole, anelli, lune, aurore. */
	void UpdateDome(const FVector& Cam);

	UPROPERTY() TObjectPtr<class UEyeMesh> EyeBall;      // la stella-occhio (M_OcchioSole): sfera fitta, bordo tondo
	UPROPERTY() TObjectPtr<UStaticMeshComponent> EyeCorona;              // la corona attorno (M_OcchioCorona), un disco rivolto a te
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> DomeMat;
	int32 DomePlanet = -1;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> EyeMat;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> CoronaMat;

	FVector SunDir = FVector(0.3f, 0.5f, 0.4f).GetSafeNormal();
	FEyeSkyLook Look;
	float Daylight = 1.f;
	float Open = 1.f;
	float Stare = 0.f;
	float BlinkTimer = 25.f;
	float BlinkT = -1.f;
	float WidenTime = 0.f;
	float Dilation = 0.4f;
	float DilationTarget = 0.4f;
	FRotator Gaze = FRotator::ZeroRotator;     // dove guarda rispetto a te
	FRotator GazeTarget = FRotator::ZeroRotator;
	float SaccadeTimer = 3.f;
	float WhisperTimer = 0.f;
	int32 Day = 1;
	float Time = 0.f;
};
