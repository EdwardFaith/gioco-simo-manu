// EYE IN THE SKY - TERRA: i suoni.
//
// Tutti i suoni sono sintetizzati da Tools/make_sounds.py (nessun file
// scaricato) e importati in /Game/Audio come S_<nome>. Qui si suonano per
// nome, con attenuazione per distanza; i suoni LONTANI arrivano in ritardo
// (la velocita' del suono: vedi il lampo, poi senti il boato).
//
// (Claude di Manu) rifatto:
//   - LE VERSIONI: S_nome, S_nome_2, S_nome_3... ogni volta se ne sente una diversa, mai due volte la stessa di fila
//   - LO SPAZIO: ogni mezzo secondo guarda dove sei (aperto, strada, stanza, sala grande, nave) e mette l'eco giusta
//   - I MURI: quello che succede dietro un muro arriva ovattato
//   - LA FOLLA: tanti suoni uguali insieme non si sommano fino a gracchiare; sopra tutto c'e' un compressore
//   - GLI AMBIENTI: vento, guerra lontana, citta', interni, motori di bordo si passano la mano da soli
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EyeSfx.generated.h"

class USoundBase;
class USoundAttenuation;
class USoundConcurrency;
class UAudioComponent;
class UReverbEffect;

UENUM()
enum class EEyeRoom : uint8 { Aperto, Strada, Stanza, Sala, Nave, Vuoto, Grotta, Num };

UCLASS()
class EYEINTHESKY_API UEyeSfx : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UEyeSfx* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeSfx, STATGROUP_Tickables); }

	/** Suono nel mondo. Range = distanza (uu) a cui si spegne. */
	void Play(FName Name, const FVector& Loc, float Volume = 1.f, float Pitch = 1.f, float Range = 5000.f);
	void Play2D(FName Name, float Volume = 1.f, float Pitch = 1.f);
	/** Suono lontano: ritardo dalla velocita' del suono, volume dalla distanza dall'ascoltatore, viene dalla parte giusta. */
	void PlayFar(FName Name, const FVector& Loc, float Volume = 1.f, float Pitch = 1.f, float AudibleRange = 600000.f);
	void PlayDelayed(FName Name, const FVector& Loc, float Delay, float Volume, float Pitch, bool b2D, float Range = 5000.f);
	UAudioComponent* Loop(FName Name, float Volume = 1.f);

	USoundBase* Find(FName Name);
	FVector GetListener() const;
	/** Dove sei, per l'orecchio. */
	EEyeRoom GetRoom() const { return Room; }
	/** Per le prove: quanti suoni ci sono davvero e quanti ne sono partiti (nel gioco impacchettato non c'e' il registro). */
	FString Report();
	int32 Played = 0, InGame = 0;
	/** (Claude di Simo) Quanto si e' sott'acqua, per l'orecchio (0..1), e che cosa si sente adesso (per le prove). */
	float GetUnder() const { return Under; }
	FString Ambience() const;
	/** Le prove (-EyeSolo): suona solo quello che chiede la prova, il resto del mondo tace. */
	bool bLetIn = false;

private:
	enum class EHear : uint8 { Vicino, Ovattato, Lontano, Addosso };
	USoundAttenuation* Attenuation(float Range, EHear Hear);
	USoundConcurrency* Crowd(FName Name);
	const TArray<USoundBase*>& Versions(FName Name);
	/** Quanto si abbassa se lo stesso suono e' appena partito altre volte. */
	float Busy(FName Name);
	bool Behind(const FVector& Loc) const;
	void Start(FName Name, const FVector& Loc, float Volume, float Pitch, USoundAttenuation* Att);
	void UpdateRoom();
	void UpdateAmbience(float Dt);
	// (Claude di Simo) I SUONI DEI PIANETI: il fondo di ognuno, i versi lontani, la riva, il casco sulle lune, il mare sopra la testa
	void UpdatePlanet(float Dt, float Air, float Outside);
	void UpdateUnder(float Dt);
	/** Il fuori sentito da dentro: senza acuti. */
	void Muffle(UAudioComponent* C, float Hz) const;

	struct FPending
	{
		FName Name;
		FVector Loc;
		float Time;
		float Volume;
		float Pitch;
		float Range;
		bool b2D;
		bool bFar;
	};
	TArray<FPending> Pending;

	UPROPERTY() TMap<FName, TObjectPtr<USoundBase>> Sounds;
	UPROPERTY() TMap<int32, TObjectPtr<USoundAttenuation>> Attenuations;
	UPROPERTY() TMap<FName, TObjectPtr<USoundConcurrency>> Crowds;
	UPROPERTY() TArray<TObjectPtr<UReverbEffect>> Echoes;
	UPROPERTY() TObjectPtr<class USubmixEffectDynamicsProcessorPreset> Press;
	UPROPERTY() TObjectPtr<class USubmixEffectDynamicsProcessorPreset> Lid;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Ambients;
	TArray<float> AmbientNow;
	TMap<FName, TArray<USoundBase*>> Sets;
	TMap<FName, int32> LastOne;
	struct FHeat { float Heat = 0.f, At = -100.f; };
	TMap<FName, FHeat> Heats;
	TSet<FName> Missing;
	TSharedPtr<struct FStreamableHandle> Loading;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Beds;
	UPROPERTY() TObjectPtr<class USubmixEffectSubmixEQPreset> Sea;
	TArray<float> BedNow;
	float Under = 0.f, UnderSet = 0.f, Shore = 0.f, ShoreWant = 0.f, ShoreT = 0.f, VoiceT = 6.f, OutHz = 20000.f;
	bool bSeaOn = false;
	EEyeRoom Room = EEyeRoom::Aperto, Heard = EEyeRoom::Num, Guess = EEyeRoom::Num;
	float RoomTimer = 0.f;
	float Now = 0.f;
};
