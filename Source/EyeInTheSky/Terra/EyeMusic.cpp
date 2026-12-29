// EYE IN THE SKY - (Claude di Simo) LA MUSICA: vedi EyeMusic.h
#include "Terra/EyeMusic.h"
#include "Net/EyeMenu.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

namespace
{
	const TCHAR* const TrackName[] = { TEXT("mus_calma_0"), TEXT("mus_calma_1"), TEXT("mus_calma_2"), TEXT("mus_lotta_0"), TEXT("mus_lotta_1"), TEXT("mus_lotta_2"), TEXT("mus_spazio"), TEXT("mus_luna"), TEXT("mus_colosso"), TEXT("mus_sotto"), TEXT("mus_accende") };   // (Claude di Manu) le ultime due: il primo capitolo della campagna (Tools/musica_campagna.py)
	constexpr float LookEvery = 0.7f;
	constexpr float FightHold = 9.f;       // la battaglia finisce dopo questo tempo tranquillo
	constexpr float QuietTime = 60.f;
	constexpr float Loops = 2.f;           // giri dei brani calmi prima del silenzio
	constexpr float Loud = 0.8f;           // col volume al massimo: sotto gli spari, sopra il vento
}

/** Quanto dura un giro (di un suono che gira il motore dice sempre 10000 secondi). */
static float LoopLength(const UAudioComponent* C)
{
	const USoundWave* W = C ? Cast<USoundWave>(C->Sound) : nullptr;
	return W && W->Duration > 1.f ? W->Duration : 45.f;
}

bool UEyeMusic::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

int32 UEyeMusic::Choose()
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!P) { return Now; }
	const EyeStory::EMusic St = EyeStory::Music();   // (Claude di Manu) in campagna decide la scena, non la fazione
	if (St == EyeStory::EMusic::Hush) { return None; }
	if (St == EyeStory::EMusic::Rise) { return Rise; }
	if (St == EyeStory::EMusic::Huge) { return Huge; }
	const int32 F = FMath::Clamp((int32)P->GetFaction(), 0, 2);
	const FVector L = P->GetActorLocation();
	const float Up = AEyeTerraSpace::SpaceAlpha(this);
	// il pericolo enorme
	EyeMoons::FFall Fall;
	if (EyeMoons::GetFall(this, Fall))
	{
		const int32 Here = EyeTerra::PlanetAtWorld(L.X);
		if (Here == Fall.Body || Here == EyeTerra::MoonParent(Fall.Body)) { HugeLeft = 4.f; }
	}
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && FVector::DistSquared(It->GetActorLocation(), L) < FMath::Square(14000.0)) { HugeLeft = FightHold; break; }
	}
	for (TActorIterator<AEyeBeast> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && FVector::DistSquared(It->GetActorLocation(), L) < FMath::Square(12000.0)) { HugeLeft = FightHold; break; }
	}
	// la battaglia: due nemici svegli vicini, o uno e ti hanno appena colpito; nello spazio le navi
	int32 Foes = 0;
	if (Up < 0.6f)
	{
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It && Foes < 2; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), L) < FMath::Square(5500.0) && !It->IsDead() && It->IsAlerted() && It->IsHostileTo(P)) { ++Foes; }
		}
	}
	if (Up > 0.3f)
	{
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It && Foes < 2; ++It)
		{
			if (!It->IsFriendly() && !It->IsDisabled() && FVector::DistSquared(It->GetCenter(), L) < FMath::Square(18000.0)) { Foes = 2; }
		}
	}
	if (Foes >= 2 || (Foes == 1 && P->SinceHurt() < 6.f)) { Fight = FightHold; }
	// (Claude di Simo) la guerra infinita: la musica sale mentre si prende un punto, e di piu' quando si resiste
	const int32 Heat = Up < 0.6f ? EyeFrontline::Heat(P) : 0;
	if (Heat == 1) { Fight = FMath::Max(Fight, 3.f); }
	if (HugeLeft > 0.f || Heat == 2) { return Huge; }
	if (Fight > 0.f) { return Fight0 + F; }
	if (Up > 0.5f || St == EyeStory::EMusic::Fly) { return Space; }
	if (St == EyeStory::EMusic::Under) { return Under; }
	if (AEyeTerraSpace::MoonAlpha(this) > 0.5f) { return Moon; }
	return Calm0 + F;
}

void UEyeMusic::Switch(int32 To)
{
	if (To == Now) { return; }
	const bool bUrgent = To == Huge || (To >= Fight0 && To <= Fight2);
	if (Players.IsValidIndex(Now) && Players[Now]) { Players[Now]->FadeOut(bUrgent ? 1.2f : 3.5f, 0.f); }
	Now = To;
	Played = 0.f;
	Quiet = 0.f;
	if (To == None) { return; }
	if (!Players[To])
	{
		const FString Path = FString::Printf(TEXT("/Game/Audio/S_%s.S_%s"), TrackName[To], TrackName[To]);
		USoundBase* S = LoadObject<USoundBase>(nullptr, *Path);
		Players[To] = S ? UGameplayStatics::CreateSound2D(this, S, 1.f, 1.f, 0.f, nullptr, false, false) : nullptr;
		if (!Players[To]) { UE_LOG(LogTemp, Warning, TEXT("EyeMusic: manca %s"), *Path); return; }
	}
	Players[To]->SetVolumeMultiplier(FMath::Max(0.001f, Volume));
	Players[To]->FadeIn(bUrgent ? 0.8f : 4.f, 1.f);
}

void UEyeMusic::Tick(float Dt)
{
	if (!GetWorld() || !GetWorld()->GetAudioDeviceRaw()) { return; }
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeNoMusica")) || FParse::Param(FCommandLine::Get(), TEXT("EyeSolo"));   // le prove dei suoni
	if (bOff) { return; }
	if (Players.Num() == 0) { Players.SetNum(Num); }
	Fight -= Dt;
	HugeLeft -= Dt;
	Played += Dt;
	// il volume: le opzioni, e piano quando sei morto
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	Hush = FMath::FInterpTo(Hush, P && P->IsDead() ? 0.25f : 1.f, Dt, 1.5f);
	const float Want = SEyeMenu::GetMusic() * Loud * Hush;
	if (!FMath::IsNearlyEqual(Want, Volume, 0.002f))
	{
		Volume = Want;
		if (Players.IsValidIndex(Now) && Players[Now]) { Players[Now]->SetVolumeMultiplier(FMath::Max(0.001f, Volume)); }
	}
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMusicaTest"));
	if (bTest) { Test(Dt); }
	Look -= Dt;
	if (Look > 0.f) { return; }
	Look = LookEvery;
	if (Volume < 0.01f) { Switch(None); return; }
	const int32 To = Choose();
	if (Quiet > 0.f)
	{
		// silenzio: lo rompe solo qualcosa di diverso dal brano di prima
		Quiet -= LookEvery;
		if (To == LastCalm && Quiet > 0.f) { return; }
		Quiet = 0.f;
	}
	const bool bCalm = To != None && To != Huge && !(To >= Fight0 && To <= Fight2);
	if (bCalm && To == Now && Players[To] && Played > LoopLength(Players[To]) * Loops - 3.5f)
	{
		LastCalm = To;
		Switch(None);
		Quiet = QuietTime;
		return;
	}
	if (To != Now) { UE_LOG(LogTemp, Display, TEXT("EyeMusic: %s"), To == None ? TEXT("silenzio") : TrackName[To]); }
	Switch(To);
}

// ----------------------------------------------------------------------
// -EyeMusicaTest (con -EyeZitto e SENZA -nosound): calma, battaglia, di nuovo calma, volume a zero
// ----------------------------------------------------------------------
void UEyeMusic::Test(float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!P || !P->IsReady()) { return; }
	T += Dt;
	auto Say = [this](const TCHAR* What)
	{
		int32 On = 0;
		for (UAudioComponent* C : Players) { On += C && C->IsPlaying() ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeMusicaTest: %s: brano %s, accesi %d, volume %.2f, dura %.1f"), What, Now >= 0 ? TrackName[Now] : TEXT("silenzio"), On, Volume, Now >= 0 ? LoopLength(Players[Now]) : 0.f);
		T = 0.f;
		++Step;
	};
	switch (Step)
	{
	case 0: if (T > 8.f) { Say(TEXT("all'inizio")); Fight = 6.f; } break;
	case 1: if (T > 4.f) { Say(TEXT("in battaglia")); } break;
	case 2: if (T > 9.f) { Say(TEXT("dopo la battaglia")); HugeLeft = 4.f; } break;
	case 3: if (T > 3.f) { Say(TEXT("pericolo enorme")); } break;
	case 4: if (T > 8.f) { Say(TEXT("dopo il pericolo")); Played = 1000.f; } break;
	case 5: if (T > 5.f) { Say(TEXT("finiti i giri (silenzio)")); Quiet = 1.f; } break;
	case 6: if (T > 5.f) { Say(TEXT("dopo il silenzio")); UE_LOG(LogTemp, Display, TEXT("EyeMusicaTest: FINE")); FPlatformMisc::RequestExit(false); } break;
	default: break;
	}
}
