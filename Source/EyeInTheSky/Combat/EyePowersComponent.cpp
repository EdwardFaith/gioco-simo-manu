#include "Combat/EyePowersComponent.h"
#include "Combat/EyeTimeStopSubsystem.h"
#include "Core/EyeCharacter.h"
#include "EyeInTheSky.h"

#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

UEyePowersComponent::UEyePowersComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

APlayerController* UEyePowersComponent::GetPC() const
{
	return Cast<APlayerController>(GetOwner());
}

void UEyePowersComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Il controller non viene mai congelato: qui scorre il tempo reale.
	TimeStopCooldownLeft = FMath::Max(0.f, TimeStopCooldownLeft - DeltaTime);
	HackCooldownLeft = FMath::Max(0.f, HackCooldownLeft - DeltaTime);
	TeleportCooldownLeft = FMath::Max(0.f, TeleportCooldownLeft - DeltaTime);

	if (bTimeStopActive)
	{
		TimeStopRemaining -= DeltaTime;
		if (TimeStopRemaining <= 0.f)
		{
			EndTimeStop();
		}
	}

	if (bHacking)
	{
		HackRemaining -= DeltaTime;
		if (HackRemaining <= 0.f)
		{
			EndMindHack(true);
		}
	}
}

// ---------------------------------------------------------------- Fermo Tempo

void UEyePowersComponent::TryTimeStop()
{
	APlayerController* PC = GetPC();
	if (!IsUnlocked(EEyePower::TimeStop) || bTimeStopActive || TimeStopCooldownLeft > 0.f || !PC || !PC->GetPawn())
	{
		return;
	}

	if (UEyeTimeStopSubsystem* TS = GetWorld()->GetSubsystem<UEyeTimeStopSubsystem>())
	{
		TS->SetTimeStopped(true, PC->GetPawn());
		bTimeStopActive = true;
		TimeStopRemaining = TimeStopDuration;
		UE_LOG(LogEye, Log, TEXT("Fermo Tempo."));
	}
}

void UEyePowersComponent::EndTimeStop()
{
	if (!bTimeStopActive)
	{
		return;
	}
	bTimeStopActive = false;
	TimeStopCooldownLeft = TimeStopCooldown;
	if (UEyeTimeStopSubsystem* TS = GetWorld()->GetSubsystem<UEyeTimeStopSubsystem>())
	{
		TS->SetTimeStopped(false, nullptr);
	}
}

void UEyePowersComponent::RefreshTimeStopExempt()
{
	// Cambiando corpo durante il Fermo Tempo, il nuovo corpo deve restare libero.
	if (bTimeStopActive)
	{
		if (UEyeTimeStopSubsystem* TS = GetWorld()->GetSubsystem<UEyeTimeStopSubsystem>())
		{
			TS->SetTimeStopped(true, GetPC() ? GetPC()->GetPawn() : nullptr);
		}
	}
}

// ------------------------------------------------------------ Hacking Mentale

AEyeCharacter* UEyePowersComponent::FindHackTarget() const
{
	APlayerController* PC = GetPC();
	AEyeCharacter* Me = PC ? PC->GetPawn<AEyeCharacter>() : nullptr;
	if (!Me)
	{
		return nullptr;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector ViewDir = ViewRot.Vector();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(HackAimToleranceDegrees));

	AEyeCharacter* Best = nullptr;
	float BestDot = MinDot;
	for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
	{
		AEyeCharacter* C = *It;
		if (C == Me || C->IsDead() || C->bPlayerTeam)
		{
			continue;
		}

		const FVector ToC = C->GetActorLocation() + FVector(0.f, 0.f, 40.f) - ViewLoc;
		const float Dist = ToC.Size();
		const float Dot = FVector::DotProduct(ToC / Dist, ViewDir);
		if (Dist > HackRange || Dot < BestDot)
		{
			continue;
		}

		// Deve essere visibile, niente hacking attraverso i muri.
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeHackLOS), false, Me);
		const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, ViewLoc, ViewLoc + ToC, ECC_Visibility, Q)
			&& Hit.GetActor() != C;
		if (!bBlocked)
		{
			Best = C;
			BestDot = Dot;
		}
	}
	return Best;
}

void UEyePowersComponent::TryMindHack()
{
	if (bHacking)
	{
		EndMindHack(true); // rilascio anticipato
		return;
	}

	APlayerController* PC = GetPC();
	AEyeCharacter* Me = PC ? PC->GetPawn<AEyeCharacter>() : nullptr;
	if (!IsUnlocked(EEyePower::MindHack) || HackCooldownLeft > 0.f || !Me || Me->IsDead())
	{
		return;
	}

	AEyeCharacter* Target = FindHackTarget();
	if (!Target)
	{
		return;
	}

	OriginalBody = Me;
	HackedHost = Target;
	SavedControlRotation = PC->GetControlRotation();

	// Via l'IA, dentro Edward.
	if (AController* OldController = Target->GetController())
	{
		OldController->UnPossess();
		OldController->Destroy();
	}
	Target->bPlayerTeam = true;
	Target->ProjectileSpeed = Me->ProjectileSpeed;
	Target->SetWeapon(Me->Weapon);
	Target->GetCharacterMovement()->MaxWalkSpeed = Me->GetCharacterMovement()->MaxWalkSpeed;
	Target->OnDied.AddDynamic(this, &UEyePowersComponent::HandleHostDied);

	PC->Possess(Target);
	PC->SetControlRotation(Target->GetActorRotation());

	bHacking = true;
	HackRemaining = HackDuration;
	RefreshTimeStopExempt();
	UE_LOG(LogEye, Log, TEXT("Hacking Mentale su %s."), *Target->GetName());
}

void UEyePowersComponent::EndMindHack(bool bKillHost)
{
	if (!bHacking)
	{
		return;
	}
	bHacking = false;
	HackCooldownLeft = HackCooldown;

	AEyeCharacter* Host = HackedHost.Get();
	AEyeCharacter* Body = OriginalBody.Get();
	if (Host)
	{
		Host->OnDied.RemoveDynamic(this, &UEyePowersComponent::HandleHostDied);
	}

	if (APlayerController* PC = GetPC())
	{
		if (Body)
		{
			PC->Possess(Body);
			PC->SetControlRotation(SavedControlRotation);
		}
	}

	// Quando Edward se ne va, la testa dell'ospite non regge.
	if (Host && bKillHost && !Host->IsDead())
	{
		Host->Die(FVector::UpVector, Body, true);
	}

	HackedHost.Reset();
	RefreshTimeStopExempt();
}

void UEyePowersComponent::HandleHostDied(AEyeCharacter* Victim)
{
	// L'ospite e' stato ucciso mentre lo usavi: torni nel tuo corpo.
	EndMindHack(false);
}

// --------------------------------------------------------------- Teletrasporto

void UEyePowersComponent::TryTeleport()
{
	APlayerController* PC = GetPC();
	AEyeCharacter* Me = PC ? PC->GetPawn<AEyeCharacter>() : nullptr;
	if (!IsUnlocked(EEyePower::Teleport) || TeleportCooldownLeft > 0.f || !Me || Me->IsDead())
	{
		return;
	}

	FVector ViewLoc;
	FRotator ViewRot;
	PC->GetPlayerViewPoint(ViewLoc, ViewRot);
	const FVector Dir = ViewRot.Vector();

	// La capsula "scivola" lungo la linea di vista e si ferma prima di muri/corpi.
	const FVector Start = Me->GetActorLocation();
	const FVector End = Start + Dir * TeleportRange;
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeTeleport), false, Me);
	const bool bHit = GetWorld()->SweepSingleByChannel(
		Hit, Start, End, FQuat::Identity, ECC_Pawn, Me->GetCapsuleComponent()->GetCollisionShape(), Q);
	const FVector Dest = bHit ? Hit.Location - Dir * 5.f : End;

	if (FVector::DistSquared(Start, Dest) < FMath::Square(100.f))
	{
		return; // troppo vicino a un muro, non vale la pena
	}

	Me->SetActorLocation(Dest, false, nullptr, ETeleportType::TeleportPhysics);
	Me->GetCharacterMovement()->Velocity = Dir * 300.f;
	Me->KickFOV(25.f);
	TeleportCooldownLeft = TeleportCooldown;
}

// ------------------------------------------------------------------- Stato

void UEyePowersComponent::ForceEndAll()
{
	EndTimeStop();
	EndMindHack(true);
}

float UEyePowersComponent::GetReadyFraction(EEyePower Power) const
{
	switch (Power)
	{
	case EEyePower::TimeStop:
		return bTimeStopActive ? 0.f : 1.f - TimeStopCooldownLeft / TimeStopCooldown;
	case EEyePower::MindHack:
		return bHacking ? 0.f : 1.f - HackCooldownLeft / HackCooldown;
	case EEyePower::Teleport:
		return 1.f - TeleportCooldownLeft / TeleportCooldown;
	}
	return 1.f;
}

bool UEyePowersComponent::IsActive(EEyePower Power) const
{
	switch (Power)
	{
	case EEyePower::TimeStop: return bTimeStopActive;
	case EEyePower::MindHack: return bHacking;
	default: return false;
	}
}

float UEyePowersComponent::GetActiveRemaining(EEyePower Power) const
{
	switch (Power)
	{
	case EEyePower::TimeStop: return bTimeStopActive ? TimeStopRemaining : 0.f;
	case EEyePower::MindHack: return bHacking ? HackRemaining : 0.f;
	default: return 0.f;
	}
}
