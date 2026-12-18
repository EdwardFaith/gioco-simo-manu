#include "Terra/EyeSfx.h"
#include "EyeInTheSky.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UEyeSfx* UEyeSfx::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UEyeSfx>() : nullptr;
}

USoundBase* UEyeSfx::Find(FName Name)
{
	if (TObjectPtr<USoundBase>* S = Sounds.Find(Name))
	{
		return *S;
	}
	if (Missing.Contains(Name))
	{
		return nullptr;
	}
	FString N = Name.ToString();
	// i nomi senza file: un suono che c'e' e somiglia (prima davano "Suono mancante")
	if (N == TEXT("laser")) { N = TEXT("celestial_beam"); }
	else if (N == TEXT("metal_hit")) { N = TEXT("impact_metal"); }
	else if (N == TEXT("shot_laser")) { N = TEXT("celestial_beam"); }
	USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), *N, *N));
	if (!S)
	{
		UE_LOG(LogEye, Warning, TEXT("Suono mancante: S_%s"), *N);
		Missing.Add(Name);
		return nullptr;
	}
	Sounds.Add(Name, S);
	return S;
}

USoundAttenuation* UEyeSfx::Attenuation(float Range)
{
	const int32 Key = FMath::RoundToInt(Range / 500.f);
	if (TObjectPtr<USoundAttenuation>* A = Attenuations.Find(Key))
	{
		return *A;
	}
	USoundAttenuation* A = NewObject<USoundAttenuation>(this);
	A->Attenuation.bAttenuate = true;
	A->Attenuation.bSpatialize = true;
	A->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	A->Attenuation.AttenuationShapeExtents = FVector(FMath::Max(100.f, Range * 0.04f), 0, 0);
	A->Attenuation.FalloffDistance = FMath::Max(500.f, Key * 500.f);
	A->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	A->Attenuation.bAttenuateWithLPF = true;
	A->Attenuation.LPFRadiusMin = Range * 0.2f;
	A->Attenuation.LPFRadiusMax = Range;
	Attenuations.Add(Key, A);
	return A;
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

void UEyeSfx::Play(FName Name, const FVector& Loc, float Volume, float Pitch, float Range)
{
	if (USoundBase* S = Find(Name))
	{
		UGameplayStatics::PlaySoundAtLocation(this, S, Loc, FRotator::ZeroRotator, Volume, Pitch, 0.f, Attenuation(Range));
	}
}

void UEyeSfx::Play2D(FName Name, float Volume, float Pitch)
{
	if (USoundBase* S = Find(Name))
	{
		UGameplayStatics::PlaySound2D(this, S, Volume, Pitch);
	}
}

void UEyeSfx::PlayDelayed(FName Name, const FVector& Loc, float Delay, float Volume, float Pitch, bool b2D, float Range)
{
	Pending.Add({ Name, Loc, Now + Delay, Volume, Pitch, Range, b2D });
}

void UEyeSfx::PlayFar(FName Name, const FVector& Loc, float Volume, float Pitch, float AudibleRange)
{
	const float D = FVector::Dist(GetListener(), Loc);
	if (D > AudibleRange)
	{
		return;
	}
	const float Delay = D / 34300.f;
	const float V = Volume * FMath::Clamp(1.f - D / AudibleRange, 0.f, 1.f);
	// Lontano si sente solo il basso: abbasso un poco il tono
	const float P = Pitch * FMath::Lerp(1.f, 0.8f, FMath::Clamp(D / AudibleRange, 0.f, 1.f));
	Pending.Add({ Name, Loc, Now + Delay, V * V, P, 0.f, true });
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

void UEyeSfx::Tick(float DeltaTime)
{
	Now += DeltaTime;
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
		else
		{
			Play(P.Name, P.Loc, P.Volume, P.Pitch, P.Range);
		}
	}
}
