// EYE IN THE SKY - TERRA: i suoni.
//
// Tutti i suoni sono sintetizzati da Tools/make_sounds.py (nessun file
// scaricato) e importati in /Game/Audio come S_<nome>. Qui si suonano per
// nome, con attenuazione per distanza; i suoni LONTANI arrivano in ritardo
// (la velocita' del suono: vedi il lampo, poi senti il boato).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EyeSfx.generated.h"

class USoundBase;
class USoundAttenuation;
class UAudioComponent;

UCLASS()
class EYEINTHESKY_API UEyeSfx : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UEyeSfx* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeSfx, STATGROUP_Tickables); }

	/** Suono nel mondo. Range = distanza (uu) a cui si spegne. */
	void Play(FName Name, const FVector& Loc, float Volume = 1.f, float Pitch = 1.f, float Range = 5000.f);
	void Play2D(FName Name, float Volume = 1.f, float Pitch = 1.f);
	/** Suono lontano: ritardo dalla velocita' del suono, volume dalla distanza dall'ascoltatore. */
	void PlayFar(FName Name, const FVector& Loc, float Volume = 1.f, float Pitch = 1.f, float AudibleRange = 600000.f);
	void PlayDelayed(FName Name, const FVector& Loc, float Delay, float Volume, float Pitch, bool b2D, float Range = 5000.f);
	UAudioComponent* Loop(FName Name, float Volume = 1.f);

	USoundBase* Find(FName Name);
	FVector GetListener() const;

private:
	USoundAttenuation* Attenuation(float Range);

	struct FPending
	{
		FName Name;
		FVector Loc;
		float Time;
		float Volume;
		float Pitch;
		float Range;
		bool b2D;
	};
	TArray<FPending> Pending;

	UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Sounds;
	UPROPERTY() TMap<int32, TObjectPtr<USoundAttenuation>> Attenuations;
	TSet<FName> Missing;
	float Now = 0.f;
};
