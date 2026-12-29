#include "Terra/EyeSfx.h"
#include "Terra/EyeBlastFeel.h"
#include "Net/EyeMenu.h"
#include "EyeInTheSky.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeDeepCity.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AudioMixerBlueprintLibrary.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "SubmixEffects/AudioMixerSubmixEffectEQ.h"

namespace
{
	// gli ambienti che si passano la mano (UpdateAmbience)
	enum { A_Wind, A_Drone, A_War, A_City, A_Inside, A_Ship, A_Num };
	const TCHAR* const AmbientName[A_Num] = { TEXT("amb_wind"), TEXT("amb_drone"), TEXT("amb_war"), TEXT("amb_city"), TEXT("amb_inside"), TEXT("amb_ship") };

	// (Claude di Simo) i fondi dei pianeti (Tools/make_planet_sounds.py)
	enum EBed { B_Ash, B_Sand, B_Jungle, B_Gold, B_Ice, B_Swamp, B_Lava, B_Flesh, B_Sea, B_Forge, B_Storm, B_Under, B_Helmet, B_Num };
	const TCHAR* const BedName[B_Num] = { TEXT("amb_p_cenere"), TEXT("amb_p_sabbia"), TEXT("amb_p_giungla"), TEXT("amb_p_oro"), TEXT("amb_p_ghiaccio"), TEXT("amb_p_palude"), TEXT("amb_p_lava"),
		TEXT("amb_p_carne"), TEXT("amb_p_mare"), TEXT("amb_p_fucina"), TEXT("amb_p_tempesta"), TEXT("amb_p_sotto"), TEXT("amb_p_casco") };
	/** Come suona un pianeta: il fondo, quanto vento comune ci resta, i versi di giorno e di notte, ogni quanti secondi. */
	struct FTone { EBed Bed; float Vol, Wind; const TCHAR* Day[3]; const TCHAR* Night[3]; float Every; };
	const FTone Tones[] = {
		{ B_Ash,    0.13f, 0.7f, { TEXT("amv_corvo"), TEXT("amv_lamiera"), TEXT("amv_corvo") },       { TEXT("amv_grillo"), TEXT("amv_ululato"), TEXT("amv_grillo") },   16.f },  // TERRA
		{ B_Sand,   0.15f, 0.6f, { TEXT("amv_lamiera"), TEXT("amv_corvo"), TEXT("amv_lamiera") },     { TEXT("amv_lamiera"), TEXT("amv_ululato"), TEXT("amv_lamiera") }, 18.f },  // RUGGINE
		{ B_Jungle, 0.15f, 0.3f, { TEXT("amv_giungla"), TEXT("amv_giungla"), TEXT("amv_bestione") },  { TEXT("amv_giungla"), TEXT("amv_bestione"), TEXT("amv_grillo") }, 9.f },   // GRAN BANDA
		{ B_Gold,   0.14f, 0.5f, { TEXT("bell"), TEXT("amv_vetro"), TEXT("bell") },                   { TEXT("amv_grillo"), TEXT("bell"), TEXT("amv_vetro") },           24.f },  // CORONA
		{ B_Ice,    0.16f, 0.6f, { TEXT("amv_ghiaccio"), TEXT("amv_ghiaccio"), TEXT("amv_bestione") },{ TEXT("amv_ghiaccio"), TEXT("amv_ululato"), TEXT("amv_aurora") }, 15.f },  // GELO
		{ B_Swamp,  0.16f, 0.3f, { TEXT("amv_rana"), TEXT("amv_rana"), TEXT("amv_giungla") },         { TEXT("amv_rana"), TEXT("amv_rana"), TEXT("amv_bestione") },      10.f },  // VELO
		{ B_Lava,   0.15f, 0.4f, { TEXT("amv_sbuffo"), TEXT("amv_sbuffo"), TEXT("amv_bestione") },    { TEXT("amv_sbuffo"), TEXT("amv_sbuffo"), TEXT("amv_bestione") },  13.f },  // BRACE
		{ B_Jungle, 0.12f, 0.6f, { TEXT("amv_giungla"), TEXT("amv_sussurro"), TEXT("amv_giungla") },  { TEXT("amv_sussurro"), TEXT("amv_sussurro"), TEXT("amv_grillo") },11.f },  // SELVA
		{ B_Flesh,  0.14f, 0.3f, { TEXT("amv_ossa"), TEXT("spider_chitter"), TEXT("amv_bestione") },  { TEXT("amv_ossa"), TEXT("spider_chitter"), TEXT("amv_bestione") },14.f },  // OSSARIO
		{ B_Sea,    0.15f, 0.7f, { TEXT("amv_gabbiano"), TEXT("amv_gabbiano"), TEXT("amv_balena") },  { TEXT("amv_balena"), TEXT("amv_grillo"), TEXT("amv_balena") },    13.f },  // ABISSO
		{ B_Forge,  0.14f, 0.4f, { TEXT("amv_lamiera"), TEXT("amv_sbuffo"), TEXT("amv_lamiera") },    { TEXT("amv_lamiera"), TEXT("amv_sbuffo"), TEXT("amv_lamiera") },  15.f },  // FORGIA
		{ B_Sand,   0.10f, 0.6f, { TEXT("amv_vetro"), TEXT("amv_vetro"), TEXT("amv_corvo") },         { TEXT("amv_vetro"), TEXT("amv_vetro"), TEXT("amv_ululato") },     10.f },  // MIRAGGIO
		{ B_Storm,  0.15f, 0.8f, { TEXT("amv_lamiera"), TEXT("amv_lamiera"), TEXT("amv_corvo") },     { TEXT("amv_lamiera"), TEXT("amv_ululato"), TEXT("amv_lamiera") }, 14.f },  // TEMPESTA
		{ B_Ash,    0.14f, 1.0f, { TEXT("amv_corvo"), TEXT("amv_ossa"), TEXT("amv_corvo") },          { TEXT("amv_ossa"), TEXT("amv_sussurro"), TEXT("amv_ululato") },   16.f },  // CINERARIA
		{ B_Ice,    0.12f, 0.5f, { TEXT("amv_aurora"), TEXT("amv_ghiaccio"), TEXT("amv_vetro") },     { TEXT("amv_aurora"), TEXT("amv_aurora"), TEXT("amv_ghiaccio") },  14.f },  // AURORA
	};
	static_assert(UE_ARRAY_COUNT(Tones) == EyeTerra::SystemCount);

	/** Terra, roccia, ghiaccio, carne: quello di cui sono fatte le grotte (e non le stanze). */
	bool Wild(uint8 T)
	{
		using namespace EyeTerra;
		T &= 0x7F;
		return (T >= Bedrock && T <= Ash) || T == AshSnow || T == Flesh || T == FleshDark || T == Vein || T == Ice || T == Crystal || T == Sand || T == Moss || T == Pebbles;
	}

	/** Quanto puo' cambiare di tono da una volta all'altra: le note (campane, corni, cori) mai, le voci di piu'. */
	float Wobble(FName Name)
	{
		static const TCHAR* const Note[] = { TEXT("bell"), TEXT("ship_horn"), TEXT("celestial"), TEXT("heal"), TEXT("power"), TEXT("pickup"), TEXT("hitmarker"), TEXT("heartbeat"), TEXT("echo"), TEXT("amb_"), TEXT("eye_"), TEXT("ship_launch") };
		static const TCHAR* const Voice[] = { TEXT("shout"), TEXT("talk"), TEXT("scream"), TEXT("death"), TEXT("greet"), TEXT("hurt"), TEXT("chitter"), TEXT("screech"), TEXT("sob"), TEXT("wail") };
		const FString N = Name.ToString();
		for (const TCHAR* K : Note) { if (N.StartsWith(K)) { return 0.f; } }
		for (const TCHAR* K : Voice) { if (N.Contains(K)) { return 0.11f; } }
		return 0.045f;
	}
}

UEyeSfx* UEyeSfx::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UEyeSfx>() : nullptr;
}

void UEyeSfx::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld() || !InWorld.GetAudioDeviceRaw()) { return; }
	// si caricano tutti in sottofondo: il primo sparo non deve aspettare il disco
	TArray<FAssetData> All;
	FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Audio"), All);
	TArray<FSoftObjectPath> Paths;
	for (const FAssetData& A : All) { Paths.Add(A.GetSoftObjectPath()); }
	InGame = All.Num();
	static const bool bHush = FParse::Param(FCommandLine::Get(), TEXT("EyeZitto"));   // le prove con la scheda audio vera: si calcola tutto, dalle casse non esce niente
	if (bHush) { if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("au.LinearGainScalarForFinalOutut"))) { V->Set(0.f); } }
	if (Paths.Num() > 0) { Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths); }

	// le stanze: densita', diffusione, forza, forza degli acuti, coda (s), acuti della coda, primi rimbalzi, ritardo, alone
	struct FEcho { float Density, Diffusion, Gain, GainHF, Decay, DecayHF, Early, EarlyDelay, Late, LateDelay; };
	static const FEcho E[(int32)EEyeRoom::Num] = {
		{ 0.5f, 0.6f, 0.05f, 0.45f, 0.9f, 0.5f, 0.05f, 0.06f, 0.15f, 0.08f },    // aperto: quasi niente
		{ 0.7f, 0.7f, 0.15f, 0.55f, 1.7f, 0.55f, 0.35f, 0.055f, 0.5f, 0.09f },    // strada fra i palazzi: rimbalza lungo
		{ 1.0f, 0.95f, 0.30f, 0.70f, 0.75f, 0.65f, 0.55f, 0.008f, 0.9f, 0.014f }, // stanza
		{ 0.9f, 0.85f, 0.32f, 0.65f, 2.9f, 0.60f, 0.35f, 0.025f, 1.1f, 0.045f },  // hangar, metro, cattedrali
		{ 0.6f, 0.65f, 0.30f, 0.90f, 1.2f, 0.95f, 0.7f, 0.006f, 0.95f, 0.012f },  // corridoi di ferro: squilla
		{ 0.5f, 0.5f, 0.0f, 0.2f, 0.3f, 0.3f, 0.0f, 0.01f, 0.0f, 0.01f },         // vuoto
		{ 0.8f, 0.9f, 0.34f, 0.40f, 3.6f, 0.40f, 0.45f, 0.030f, 1.2f, 0.060f },  // (Claude di Simo) grotte: lunga e scura
	};
	for (const FEcho& X : E)
	{
		UReverbEffect* R = NewObject<UReverbEffect>(this);
		R->Density = X.Density; R->Diffusion = X.Diffusion; R->Gain = X.Gain; R->GainHF = X.GainHF;
		R->DecayTime = X.Decay; R->DecayHFRatio = X.DecayHF;
		R->ReflectionsGain = X.Early; R->ReflectionsDelay = X.EarlyDelay;
		R->LateGain = X.Late; R->LateDelay = X.LateDelay;
		R->AirAbsorptionGainHF = 0.994f; R->RoomRolloffFactor = 0.f;
		Echoes.Add(R);
	}
	// il compressore sopra tutto: un'esplosione non gracchia, e i passi si sentono
	Press = NewObject<USubmixEffectDynamicsProcessorPreset>(this);
	FSubmixEffectDynamicsProcessorSettings C;
	C.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Compressor;
	C.PeakMode = ESubmixEffectDynamicsPeakMode::RootMeanSquared;
	C.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak;
	C.ThresholdDb = -19.f; C.Ratio = 4.f; C.KneeBandwidthDb = 8.f;
	C.LookAheadMsec = 5.f; C.AttackTimeMsec = 3.f; C.ReleaseTimeMsec = 170.f;
	C.OutputGainDb = 8.5f;   // Unreal abbassa ogni suono di 9 dB per stare largo: qui si riprendono
	Press->Settings = C;   // (accendendosi rilegge questi: col solo SetSettings restavano quelli di fabbrica)
	Press->SetSettings(C);
	static const bool bNoPress = FParse::Param(FCommandLine::Get(), TEXT("EyeNoPress"));   // per confrontare
	// e in fondo un limitatore: qualunque cosa succeda, le casse non gracchiano
	Lid = NewObject<USubmixEffectDynamicsProcessorPreset>(this);
	FSubmixEffectDynamicsProcessorSettings M;
	M.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Limiter;
	M.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
	M.LinkMode = ESubmixEffectDynamicsChannelLinkMode::Peak;
	M.ThresholdDb = -3.5f; M.KneeBandwidthDb = 1.f;
	M.LookAheadMsec = 6.f; M.AttackTimeMsec = 1.f; M.ReleaseTimeMsec = 90.f;
	Lid->Settings = M;
	Lid->SetSettings(M);
	if (!bNoPress)
	{
		UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Press);
		UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Lid);
	}
}

void UEyeSfx::Deinitialize()
{
	if (Press) { UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Press); }
	if (Lid) { UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Lid); }
	if (Sea && bSeaOn) { UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Sea); }
	Super::Deinitialize();
}

const TArray<USoundBase*>& UEyeSfx::Versions(FName Name)
{
	if (const TArray<USoundBase*>* S = Sets.Find(Name)) { return *S; }
	TArray<USoundBase*>& Out = Sets.Add(Name);
	FString N = Name.ToString();
	// i nomi senza file: un suono che c'e' e somiglia (prima davano "Suono mancante")
	if (N == TEXT("laser") || N == TEXT("shot_laser")) { N = TEXT("nave_laser"); }
	else if (N == TEXT("metal_hit")) { N = TEXT("impact_metal"); }
	for (int32 i = 1; i <= 8; ++i)
	{
		const FString A = i == 1 ? FString::Printf(TEXT("S_%s"), *N) : FString::Printf(TEXT("S_%s_%d"), *N, i);
		const FString Pkg = TEXT("/Game/Audio/") + A;
		USoundBase* S = (i == 1 || FPackageName::DoesPackageExist(Pkg)) ? LoadObject<USoundBase>(nullptr, *(Pkg + TEXT(".") + A)) : nullptr;
		if (!S) { break; }
		Out.Add(S);
		Sounds.Add(*A, S);   // tiene vivi gli oggetti
	}
	if (Out.Num() == 0 && !Missing.Contains(Name))
	{
		UE_LOG(LogEye, Warning, TEXT("Suono mancante: S_%s"), *N);
		Missing.Add(Name);
	}
	return Out;
}

FString UEyeSfx::Report()
{
	FString R = FString::Printf(TEXT("suoni nel gioco %d, scheda audio %d, partiti %d, senza file %d\r\n"), InGame, GetWorld() && GetWorld()->GetAudioDeviceRaw() ? 1 : 0, Played, Missing.Num());
	for (const FName& N : Missing) { R += TEXT("MANCA ") + N.ToString() + TEXT("\r\n"); }
	for (const auto& K : Sets) { R += FString::Printf(TEXT("%s %d\r\n"), *K.Key.ToString(), K.Value.Num()); }
	return R;
}

USoundBase* UEyeSfx::Find(FName Name)
{
	const TArray<USoundBase*>& V = Versions(Name);
	if (V.Num() < 2) { return V.Num() ? V[0] : nullptr; }
	int32& Last = LastOne.FindOrAdd(Name, -1);
	int32 i = FMath::RandRange(0, V.Num() - (Last < 0 ? 1 : 2));
	if (Last >= 0 && i >= Last) { ++i; }   // mai la stessa due volte di fila
	Last = i;
	return V[i];
}

USoundAttenuation* UEyeSfx::Attenuation(float Range, EHear Hear)
{
	const int32 Key = FMath::RoundToInt(Range / 500.f) * 4 + (int32)Hear;
	if (TObjectPtr<USoundAttenuation>* A = Attenuations.Find(Key))
	{
		return *A;
	}
	USoundAttenuation* A = NewObject<USoundAttenuation>(this);
	FSoundAttenuationSettings& S = A->Attenuation;
	const float R = FMath::Max(500.f, FMath::RoundToInt(Range / 500.f) * 500.f);
	S.bAttenuate = Hear == EHear::Vicino || Hear == EHear::Ovattato;
	// (il registratore senza casse, -DeterministicAudio, crede di averne otto e perde i suoni con una direzione: nelle prove niente direzione)
	static const bool bRecorder = FParse::Param(FCommandLine::Get(), TEXT("DeterministicAudio"));
	S.bSpatialize = Hear != EHear::Addosso && !bRecorder;
	S.AttenuationShape = EAttenuationShape::Sphere;
	S.AttenuationShapeExtents = FVector(FMath::Max(100.f, Range * 0.04f), 0, 0);
	S.FalloffDistance = R;
	S.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	S.bAttenuateWithLPF = Hear != EHear::Addosso;
	S.LPFRadiusMin = Range * 0.2f;
	S.LPFRadiusMax = Range;
	if (Hear == EHear::Ovattato)
	{
		S.LPFRadiusMin = 0.f; S.LPFFrequencyAtMin = 1500.f; S.LPFFrequencyAtMax = 500.f;
	}
	else if (Hear == EHear::Lontano)
	{
		// lontano si sente solo il basso: l'aria si mangia gli acuti
		S.LPFRadiusMin = 2500.f; S.LPFRadiusMax = 60000.f; S.LPFFrequencyAtMin = 9000.f; S.LPFFrequencyAtMax = 700.f;
	}
	// quanto va nell'eco (la forza dell'eco la decide la stanza)
	S.bEnableReverbSend = true;
	S.ReverbSendMethod = EReverbSendMethod::Manual;
	S.ManualReverbSendLevel = Hear == EHear::Lontano ? 0.35f : (Hear == EHear::Ovattato ? 0.8f : 0.6f);
	Attenuations.Add(Key, A);
	return A;
}

USoundConcurrency* UEyeSfx::Crowd(FName Name)
{
	if (TObjectPtr<USoundConcurrency>* C = Crowds.Find(Name)) { return *C; }
	USoundConcurrency* C = NewObject<USoundConcurrency>(this);
	C->Concurrency.MaxCount = 8;
	C->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopFarthestThenOldest;
	Crowds.Add(Name, C);
	return C;
}

float UEyeSfx::Busy(FName Name)
{
	FHeat& H = Heats.FindOrAdd(Name);
	H.Heat = H.Heat * FMath::Exp(-(Now - H.At) * 9.f) + 1.f;
	H.At = Now;
	return 1.f / FMath::Sqrt(FMath::Max(1.f, H.Heat * 0.8f));
}

FVector UEyeSfx::GetListener() const
{
	UWorld* World = GetWorld();
	if (APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
	{
		FVector L;
		FRotator R;
		PC->GetPlayerViewPoint(L, R);
		return L;
	}
	return FVector::ZeroVector;
}

bool UEyeSfx::Behind(const FVector& Loc) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector L = GetListener();
	const float D = FVector::Dist(L, Loc);
	if (!W || D < 350.f || D > 9000.f) { return false; }
	FIntVector V;
	FVector Hit, N;
	float At = 0.f;
	return W->Raycast(L, (Loc - L) / D, D - 170.f, V, Hit, N, At);
}

void UEyeSfx::Start(FName Name, const FVector& Loc, float Volume, float Pitch, USoundAttenuation* Att)
{
	if (!GetWorld() || !GetWorld()->GetAudioDeviceRaw()) { return; }
	static const bool bSolo = FParse::Param(FCommandLine::Get(), TEXT("EyeSolo"));
	if (bSolo && !bLetIn) { return; }
	USoundBase* S = Find(Name);
	if (!S || Volume <= 0.001f) { return; }
	if (S->IsLooping())
	{
		// un giro senza fine suonato come colpo solo (il vento della capsula) non si fermava piu': ora si spegne da solo
		if (UAudioComponent* C = UGameplayStatics::SpawnSound2D(this, S, Volume, Pitch, 0.f, nullptr, false, true)) { C->FadeOut(3.f, 0.f); }
		return;
	}
	static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeAudioTest"));
	if (bTell)
	{
		FAudioDevice* Dev = GetWorld()->GetAudioDeviceRaw();
		FTransform Ears;
		Dev->GetListenerTransform(0, Ears);
		UE_LOG(LogTemp, Display, TEXT("EyeAudio: %.2f %s volume %.2f tono %.2f a %.0f m (dalle orecchie del motore %.0f m, si sente %d)"), Now, *Name.ToString(), Volume, Pitch, FVector::Dist(GetListener(), Loc) / 100.f,
			FVector::Dist(Ears.GetLocation(), Loc) / 100.f, (!Att || Dev->SoundIsAudible(S, GetWorld(), Loc, &Att->Attenuation, Att->Attenuation.GetMaxDimension(), 1.f)) ? 1 : 0);
	}
	const float K = Wobble(Name);
	++Played;
	UGameplayStatics::PlaySoundAtLocation(this, S, Loc, FRotator::ZeroRotator, Volume * Busy(Name) * FMath::FRandRange(0.9f, 1.f),
		Pitch * FMath::FRandRange(1.f - K, 1.f + K), 0.f, Att, Crowd(Name));
}

void UEyeSfx::Play(FName Name, const FVector& Loc, float Volume, float Pitch, float Range)
{
	if (FVector::DistSquared(GetListener(), Loc) > FMath::Square(Range * 1.1 + 500.0)) { return; }
	Start(Name, Loc, Volume, Pitch, Attenuation(Range, Behind(Loc) ? EHear::Ovattato : EHear::Vicino));
}

void UEyeSfx::Play2D(FName Name, float Volume, float Pitch)
{
	Start(Name, GetListener(), Volume, Pitch, Attenuation(500.f, EHear::Addosso));
}

void UEyeSfx::PlayDelayed(FName Name, const FVector& Loc, float Delay, float Volume, float Pitch, bool b2D, float Range)
{
	Pending.Add({ Name, Loc, Now + Delay, Volume, Pitch, Range, b2D, false });
}

void UEyeSfx::PlayFar(FName Name, const FVector& Loc, float Volume, float Pitch, float AudibleRange)
{
	const float D = FVector::Dist(GetListener(), Loc);
	if (D > AudibleRange)
	{
		return;
	}
	const float Delay = D / 34300.f;
	// (Claude di Manu) e cala davvero con la distanza: la battaglia in cielo, a un chilometro, suonava forte come se fosse in piazza e
	// copriva i passi e gli spari. A 60 m e' pieno, a 300 m un terzo, a 1 km un decimo
	const float V = Volume * FMath::Sqrt(FMath::Min(1.f, 15000.f / (D + 9000.f)) * (D > 60000.f ? 0.75f : 1.f)) * FMath::Clamp(1.f - D / AudibleRange, 0.f, 1.f);
	// Lontano si sente solo il basso: abbasso un poco il tono
	const float P = Pitch * FMath::Lerp(1.f, 0.8f, FMath::Clamp(D / AudibleRange, 0.f, 1.f));
	Pending.Add({ Name, Loc, Now + Delay, V * V, P, 0.f, false, true });
}

UAudioComponent* UEyeSfx::Loop(FName Name, float Volume)
{
	if (USoundBase* S = Find(Name))
	{
		UAudioComponent* C = UGameplayStatics::SpawnSound2D(this, S, Volume, 1.f, 0.f, nullptr, true, false);
		return C;
	}
	return nullptr;
}

// ----------------------------------------------------------------------
// Dove sei: dodici raggi attorno alla testa (muri, tetto) nel mondo e negli incrociatori
// ----------------------------------------------------------------------
void UEyeSfx::UpdateRoom()
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!W || !P) { return; }
	const FVector L = GetListener();
	const float Space = AEyeTerraSpace::SpaceAlpha(this);
	FVector Dummy;
	const AEyeTerraBase* Home = AEyeTerraBase::Get(this);
	const bool bHome = Home && Home->IsAboard(P->GetActorLocation(), Dummy);
	int32 Walls = 0, Roof = 0, Raw = 0;
	bool bHull = false;
	float Sum = 0.f;
	for (int32 i = 0; i < 12; ++i)
	{
		const FVector Dir = i < 8 ? FRotator(4.f, i * 45.f, 0.f).Vector() : FRotator(i == 8 ? 90.f : 58.f, i * 120.f, 0.f).Vector();
		FIntVector V;
		FVector Hit, N;
		float D = 5000.f;
		bool bHit = W->Raycast(L, Dir, 5000.f, V, Hit, N, D);
		if (!bHit && AEyeSpacePirateShip::RayHull(this, L, Dir, 5000.f, Hit)) { bHit = bHull = true; D = FVector::Dist(L, Hit); }
		if (!bHit) { continue; }
		(i < 8 ? Walls : Roof)++;
		if (bHit && !bHull && Wild(W->GetVoxel(V))) { ++Raw; }
		Sum += D;
	}
	const float Mean = Sum / FMath::Max(1, Walls + Roof);
	EEyeRoom Is = EEyeRoom::Aperto;
	if ((Roof >= 3 && Walls >= 5) || (Roof >= 2 && Walls >= 4 && Mean < 1500.f)) { Is = (bHull || (bHome && Space > 0.05f)) ? EEyeRoom::Nave : (Mean < 750.f ? EEyeRoom::Stanza : EEyeRoom::Sala); }
	else if (bHome && Space > 0.05f) { Is = EEyeRoom::Nave; }
	else if (Space > 0.6f) { Is = EEyeRoom::Vuoto; }
	else { Is = Walls >= 5 && Mean < 3200.f ? EEyeRoom::Strada : EEyeRoom::Aperto; }
	if ((Is == EEyeRoom::Stanza || Is == EEyeRoom::Sala) && Raw * 2 > Walls + Roof) { Is = EEyeRoom::Grotta; }
	if ((Is == EEyeRoom::Aperto || Is == EEyeRoom::Strada) && EyeDeep::Inside(AEyeVoxelWorld::ToVoxel(L))) { Is = EEyeRoom::Grotta; }   // (Claude di Manu) la citta' sepolta della campagna: la volta e' a 50 m, i raggi non ci arrivano
	// si cambia solo se lo dice due volte di fila: sulla soglia di un portone l'eco non deve andare e venire
	if (Is == Guess || Heard == EEyeRoom::Num) { Room = Is; }
	Guess = Is;
	if (Room != Heard && Echoes.IsValidIndex((int32)Room))
	{
		Heard = Room;
		UGameplayStatics::ActivateReverbEffect(this, Echoes[(int32)Room], TEXT("EyeStanza"), 1.f, 1.f, 0.7f);
		static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeAudioTest"));
		if (bTell)
		{
			static const TCHAR* const N[] = { TEXT("APERTO"), TEXT("STRADA"), TEXT("STANZA"), TEXT("SALA"), TEXT("NAVE"), TEXT("VUOTO"), TEXT("GROTTA") };
			UE_LOG(LogTemp, Display, TEXT("EyeAudio: stanza %s (muri %d, tetto %d, distanza media %.0f cm) a %s"), N[(int32)Room], Walls, Roof, Mean, *L.ToCompactString());
		}
	}
}

void UEyeSfx::UpdateAmbience(float Dt)
{
	if (Ambients.Num() == 0)
	{
		for (int32 i = 0; i < A_Num; ++i) { Ambients.Add(Loop(AmbientName[i], 0.001f)); }
		AmbientNow.Init(0.f, A_Num);
	}
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	using namespace EyeTerra;
	const FVector L = GetListener();
	const float Air = 1.f - FMath::Clamp(AEyeTerraSpace::SkyAlpha(this) * 2.f, 0.f, 1.f);
	const FColumnSample C = W->GetGen().Sample(FMath::FloorToInt(L.X / VoxelSize), FMath::FloorToInt(L.Y / VoxelSize));
	const float High = FMath::Clamp((L.Z / VoxelSize - C.Height - 12.f) / 70.f, 0.f, 1.f);   // in alto tira piu' vento
	const bool bCave = Room == EEyeRoom::Grotta, bIn = Room == EEyeRoom::Stanza || Room == EEyeRoom::Sala || bCave, bShip = Room == EEyeRoom::Nave;
	const float Out = (bIn || bShip) ? 0.16f : 1.f;   // da dentro, il fuori si sente appena
	float Want[A_Num];
	// bassi: l'ambiente si sente quando non succede niente, e non copre mai quello che succede
	const int32 Pl = PlanetAtWorld(L.X);
	const bool bMoon = IsMoon(Pl);
	const float Dry = 1.f - 0.9f * Under;   // sott'acqua il mondo di sopra sparisce
	Want[A_Wind] = Air * Out * Dry * (0.075f * (Pl >= 0 && Pl < SystemCount ? Tones[Pl].Wind : 1.f) + 0.13f * High);
	Want[A_Drone] = 0.04f * (bShip ? 0.35f : 1.f);
	Want[A_War] = Air * Out * Dry * 0.095f;
	Want[A_City] = Air * Out * Dry * FMath::Clamp(C.Urban, 0.f, 1.f) * (1.f - High) * 0.12f;
	Want[A_Inside] = bIn ? (bCave ? 0.07f : 0.13f) : 0.f;
	if (bMoon) { Want[A_Wind] = Want[A_City] = 0.f; Want[A_War] *= 0.25f; }   // niente aria, niente vento
	Want[A_Ship] = bShip ? 0.13f : (Room == EEyeRoom::Vuoto ? 0.05f : 0.f);
	static const bool bMute = FParse::Param(FCommandLine::Get(), TEXT("EyeNoAmbienti"));   // le prove: solo i suoni, senza ambienti
	if (bMute) { for (float& X : Want) { X = 0.f; } }
	OutHz = FMath::FInterpTo(OutHz, (bIn || bShip) ? 700.f : 20000.f, Dt, bIn || bShip ? 5.f : 1.5f);   // i muri si mangiano gli acuti di fuori
	for (int32 i = 0; i < A_Num; ++i)
	{
		AmbientNow[i] = FMath::FInterpTo(AmbientNow[i], Want[i], Dt, 1.3f);
		if (Ambients[i]) { Ambients[i]->SetVolumeMultiplier(FMath::Max(0.001f, AmbientNow[i])); if (i == A_Wind || i == A_War || i == A_City) { Muffle(Ambients[i], OutHz); } }
	}
	UpdateUnder(Dt);
	UpdatePlanet(Dt, bMute ? 0.f : Air, Out);
}

// ----------------------------------------------------------------------
// (Claude di Simo) I SUONI DEI PIANETI
// ----------------------------------------------------------------------
void UEyeSfx::Muffle(UAudioComponent* C, float Hz) const
{
	const bool bOn = Hz < 16000.f;
	if (C->bEnableLowPassFilter != bOn) { C->SetLowPassFilterEnabled(bOn); }
	if (bOn && FMath::Abs(C->LowPassFilterFrequency - Hz) > Hz * 0.03f) { C->SetLowPassFilterFrequency(Hz); }
}

void UEyeSfx::UpdateUnder(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	// nel sottomarino c'e' il vetro in mezzo: meno ovattato
	const float Want = P && P->IsUnderwater() ? (P->GetDriving() || P->GetPassengerOf() ? 0.6f : 1.f) : 0.f;
	if (Want > 0.f && Under < 0.05f && Now > 2.f) { Play2D(TEXT("splash"), 0.5f, 0.7f); }
	Under = FMath::FInterpConstantTo(Under, Want, Dt, Want > Under ? 5.f : 3.f);
	const float Cut = FMath::Max(Under, 0.8f * EyeBlast::Shock());   // (Claude di Manu) e dopo uno scoppio addosso le orecchie si chiudono un attimo
	if (FMath::Abs(Cut - UnderSet) < 0.04f && !(Cut == 0.f && UnderSet > 0.f)) { return; }
	UnderSet = Cut;
	// un taglio di tutti gli acuti sopra ogni suono (spari, musica, voci): quattro fasce che scendono insieme
	if (!Sea) { Sea = NewObject<USubmixEffectSubmixEQPreset>(this); }
	FSubmixEffectSubmixEQSettings E;
	static const float Hz[] = { 1300.f, 2800.f, 6000.f, 12000.f }, Db[] = { -13.f, -22.f, -26.f, -28.f };
	for (int32 i = 0; i < 4; ++i)
	{
		FSubmixEffectEQBand& B = E.EQBands.AddDefaulted_GetRef();
		B.Frequency = Hz[i]; B.Bandwidth = 1.6f; B.GainDb = Db[i] * Cut; B.bEnabled = true;
	}
	Sea->Settings = E;
	Sea->SetSettings(E);
	if ((Cut > 0.f) != bSeaOn)
	{
		bSeaOn = Cut > 0.f;
		if (bSeaOn) { UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(this, Sea); }
		else { UAudioMixerBlueprintLibrary::RemoveMasterSubmixEffect(this, Sea); }
	}
}

void UEyeSfx::UpdatePlanet(float Dt, float Air, float Outside)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	using namespace EyeTerra;
	const FVector L = GetListener();
	const int32 Pl = PlanetAtWorld(L.X);
	const bool bPlanet = Pl >= 0 && Pl < SystemCount, bMoon = IsMoon(Pl);
	if (Beds.Num() == 0) { Beds.SetNum(B_Num); BedNow.Init(0.f, B_Num); }
	// la riva: su ogni pianeta che ha un mare d'acqua (non dove e' ghiaccio o lava) si sentono le onde da lontano
	ShoreT -= Dt;
	if (ShoreT <= 0.f && bPlanet)
	{
		ShoreT = 1.f;
		ShoreWant = 0.f;
		if (Tones[Pl].Bed != B_Ice && Tones[Pl].Bed != B_Lava && L.Z < (WaterLevel + 60) * VoxelSize)
		{
			const int32 X = FMath::FloorToInt(L.X / VoxelSize), Y = FMath::FloorToInt(L.Y / VoxelSize);
			int32 Wet = 0;
			for (int32 i = 0; i < 12; ++i)
			{
				const FVector D = FRotator(0.f, i * 60.f + (i >= 6 ? 30.f : 0.f), 0.f).Vector() * (i < 6 ? 18.f : 45.f);
				if (W->GetGen().Sample(X + FMath::RoundToInt(D.X), Y + FMath::RoundToInt(D.Y)).Height < WaterLevel) { Wet += i < 6 ? 2 : 1; }
			}
			ShoreWant = FMath::Min(1.f, Wet / 6.f);
		}
	}
	Shore = FMath::FInterpTo(Shore, bPlanet ? ShoreWant : 0.f, Dt, 0.7f);
	float Want[B_Num] = {};
	const float Dry = 1.f - Under;
	const float Low = 1.f - FMath::Clamp((L.Z / VoxelSize - W->GetGen().Sample(FMath::FloorToInt(L.X / VoxelSize), FMath::FloorToInt(L.Y / VoxelSize)).Height - 20.f) / 120.f, 0.f, 0.85f);
	if (bPlanet)
	{
		Want[Tones[Pl].Bed] = Air * Outside * Dry * Low * Tones[Pl].Vol * (Tones[Pl].Bed == B_Sea ? FMath::Max(0.35f, Shore) : 1.f);
		Want[B_Sea] = FMath::Max(Want[B_Sea], Air * Outside * Dry * Low * Shore * 0.12f);
		Want[B_Under] = Under * 0.26f;
	}
	// sulla luna, a piedi: il respiro nel casco. Chi e' a bordo o al chiuso se lo toglie
	if (bMoon && Room != EEyeRoom::Nave && Room != EEyeRoom::Stanza && Room != EEyeRoom::Sala && AEyeTerraSpace::SpaceAlpha(this) < 0.3f) { Want[B_Helmet] = 0.11f; }
	static const bool bMute = FParse::Param(FCommandLine::Get(), TEXT("EyeNoAmbienti"));
	for (int32 i = 0; i < B_Num; ++i)
	{
		BedNow[i] = FMath::FInterpTo(BedNow[i], bMute ? 0.f : Want[i], Dt, i == B_Under ? 4.f : 0.9f);
		if (!Beds[i] && Want[i] > 0.002f && !bMute) { Beds[i] = Loop(BedName[i], 0.001f); }
		if (!Beds[i]) { continue; }
		// chi non serve piu' si spegne del tutto: non occupa una voce
		if (BedNow[i] < 0.002f && Want[i] <= 0.f) { Beds[i]->Stop(); Beds[i]->DestroyComponent(); Beds[i] = nullptr; continue; }
		Beds[i]->SetVolumeMultiplier(FMath::Max(0.001f, BedNow[i]));
		if (i != B_Under && i != B_Helmet) { Muffle(Beds[i], OutHz); }
	}
	// i versi lontani: uno ogni tanto, da una parte a caso. Chi e' dentro o in volo non li sente
	VoiceT -= Dt;
	if (VoiceT > 0.f || !bPlanet) { return; }
	const FTone& O = Tones[Pl];
	VoiceT = O.Every * FMath::FRandRange(0.6f, 1.5f);
	if (Air < 0.5f || Low < 0.6f || Room == EEyeRoom::Nave || Room == EEyeRoom::Vuoto || bMute) { return; }
	const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	const TCHAR* Who = (Sky && Sky->IsNight() ? O.Night : O.Day)[FMath::RandRange(0, 2)];
	float Vol = Outside < 1.f ? 0.4f : 0.72f;
	if (Under > 0.5f) { if (O.Bed != B_Sea) { return; } Who = TEXT("amv_balena"); Vol = 0.9f; }   // sotto, solo quello che ci vive
	const FVector From = L + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(3500.f, 11000.f) + FVector(0.f, 0.f, FMath::FRandRange(0.f, 1800.f));
	PlayFar(Who, From, Vol, FMath::FRandRange(0.93f, 1.07f), 60000.f);
}

FString UEyeSfx::Ambience() const
{
	static const TCHAR* const N[] = { TEXT("aperto"), TEXT("strada"), TEXT("stanza"), TEXT("sala"), TEXT("nave"), TEXT("vuoto"), TEXT("grotta") };
	FString R = FString::Printf(TEXT("%s, acqua %.2f, riva %.2f, filtro %.0f Hz:"), N[(int32)Room], Under, Shore, OutHz);
	for (int32 i = 0; i < AmbientNow.Num(); ++i) { if (AmbientNow[i] > 0.004f) { R += FString::Printf(TEXT(" %s %.3f"), AmbientName[i] + 4, AmbientNow[i]); } }
	for (int32 i = 0; i < BedNow.Num(); ++i) { if (BedNow[i] > 0.004f) { R += FString::Printf(TEXT(" %s %.3f%s"), BedName[i] + 6, BedNow[i], Beds[i] && Beds[i]->IsPlaying() ? TEXT("") : TEXT("(muto)")); } }
	return R;
}

void UEyeSfx::Tick(float DeltaTime)
{
	Now += DeltaTime;
	// (Claude di Manu) il volume delle opzioni si rimette sempre: il motore lo riporta a 1 quando carica una mappa e quando finisce una dissolvenza
	if (GetWorld() && GetWorld()->IsGameWorld()) { SEyeMenu::ApplyOptions(); }
	if (GetWorld() && GetWorld()->IsGameWorld() && GetWorld()->GetAudioDeviceRaw())
	{
		RoomTimer -= DeltaTime;
		if (RoomTimer <= 0.f) { RoomTimer = 0.45f; UpdateRoom(); }
		UpdateAmbience(DeltaTime);
	}
	for (int32 i = Pending.Num() - 1; i >= 0; --i)
	{
		if (Pending[i].Time > Now)
		{
			continue;
		}
		const FPending P = Pending[i];
		Pending.RemoveAtSwap(i);
		if (P.b2D)
		{
			Play2D(P.Name, P.Volume, P.Pitch);
		}
		else if (P.bFar)
		{
			Start(P.Name, P.Loc, P.Volume, P.Pitch, Attenuation(500.f, EHear::Lontano));
		}
		else
		{
			Play(P.Name, P.Loc, P.Volume, P.Pitch, P.Range);
		}
	}
}
