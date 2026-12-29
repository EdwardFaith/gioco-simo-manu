// EYE IN THE SKY - (Claude delle costruzioni) Le torrette dei tetti: vedi Terra/EyeTurretLook.h.
#include "Terra/EyeTurretLook.h"
#include "Terra/EyeBlocks.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	// gli stessi snodi di Tools/torrette_blender.py (monta): li' una misura controlla che i pezzi non si tocchino mai
	const FVector Pivot[3] = { FVector(0.f, 0.f, 300.f), FVector(0.f, 0.f, 362.f), FVector(80.f, 0.f, 358.f) };
	constexpr float MaxUp[3] = { 50.f, 50.f, 38.f };
	constexpr int32 Petals = 7;
	const FVector Gun(96.f, 78.f, 0.f), Wing(-136.f, 44.f, 19.f);

	FQuat Turn(const FVector& Axis, float Deg) { return FQuat(Axis, FMath::DegreesToRadians(Deg)); }

	FQuat RingQ(int32 k, float Fase)
	{
		constexpr float Inc[3] = { 14.f, 20.f, 25.f }, Sp[3] = { 1.f, -0.7f, 0.45f };
		return FQuat(FVector::XAxisVector, Fase * Sp[k]) * Turn(FVector::YAxisVector, 90.f + Inc[k]) * Turn(FVector::ZAxisVector, Fase * 40.f * Sp[k]);
	}

	/** Il petalo i, aperto di Open gradi: X avanti, Z in fuori. */
	FQuat PetalQ(int32 i, float Open, FVector& L)
	{
		const float A = 2.f * PI * i / Petals + HALF_PI;
		const FVector U(0.f, FMath::Cos(A), FMath::Sin(A));
		L = FVector(14.f, 0.f, 0.f) + U * 74.f;
		return FQuat(FMatrix(FVector::XAxisVector, FVector(0.f, U.Z, -U.Y), U, FVector::ZeroVector)) * Turn(FVector::YAxisVector, -Open);
	}
}

float UEyeTurretLook::LowZ(int32 InStyle, float R, bool bFront)
{
	if (R < 190.f) { return 0.f; }
	switch (InStyle)
	{
	case 0: return bFront && R < 420.f ? 262.f : 1e9f;
	case 1: return R < 305.f ? 235.f : (bFront && R < 375.f ? 312.f : 1e9f);
	case 2: return R < 310.f ? 135.f : (bFront && R < 420.f ? 325.f : 1e9f);
	default: return bFront && R < 480.f ? 275.f : 1e9f;
	}
}

UEyeTurretLook* UEyeTurretLook::Of(const USceneComponent* M)
{
	if (M) { for (USceneComponent* C : M->GetAttachChildren()) { if (UEyeTurretLook* L = Cast<UEyeTurretLook>(C)) { return L; } } }
	return nullptr;
}

void UEyeTurretLook::Make(AActor* Owner, UEyeBlockMesh* M, int32 InStyle, float InScale, EyeRobot::FSet& Set)
{
	UEyeTurretLook* L = NewObject<UEyeTurretLook>(Owner);
	L->Style = FMath::Clamp(InStyle, 0, 2);
	L->Scale = InScale;
	L->SetupAttachment(M);
	L->SetRelativeLocation(Pivot[L->Style] * InScale);
	L->RegisterComponent();
	L->T = FMath::FRandRange(0.f, 100.f);
	auto Add = [&](USceneComponent* Parent, const TCHAR* Name, const FVector& At, bool bLeft = false)
	{
		// (specchiato: il modello e' fatto per Y+; bLeft lo mette a Y-)
		const int32 I = EyeRobot::Add(Set, Owner, Parent, Name, At * InScale, FRotator::ZeroRotator, InScale, 1.f, EyeRobot::EAnim::None, 1.f, 0.f, bLeft);
		if (I < 0) { UE_LOG(LogTemp, Warning, TEXT("EyeTorrette: manca il modello %s"), Name); }
		L->Part.Add(I < 0 ? nullptr : Set.Parts[I].C);
	};
	const FVector O = FVector::ZeroVector;
	if (L->Style == 0)
	{
		Add(M, TEXT("TOR_R_Base"), O); Add(M, TEXT("TOR_R_Corpo"), O); Add(L, TEXT("TOR_R_Testa"), O);
		Add(L, TEXT("TOR_R_Canne"), FVector(Gun.X, -Gun.Y, 0.f)); Add(L, TEXT("TOR_R_Canne"), Gun);
	}
	else if (L->Style == 1)
	{
		Add(M, TEXT("TOR_O_Base"), O); Add(L, TEXT("TOR_O_Occhio"), O);
		Add(L, TEXT("TOR_O_Anello1"), O); Add(L, TEXT("TOR_O_Anello2"), O); Add(L, TEXT("TOR_O_Anello3"), O);
		Add(L, TEXT("TOR_O_Ala"), Wing); Add(L, TEXT("TOR_O_Ala"), Wing, true);
	}
	else
	{
		Add(M, TEXT("TOR_V_Base"), O); Add(M, TEXT("TOR_V_Gambo"), O); Add(L, TEXT("TOR_V_Testa"), O);
		for (int32 i = 0; i < Petals; ++i) { FVector At; PetalQ(i, 34.f, At); Add(L, TEXT("TOR_V_Petalo"), At); }
	}
	L->TickComponent(0.f, LEVELTICK_All, nullptr);
}

void UEyeTurretLook::Place(int32 I, const FQuat& Q, const FVector& L)
{
	// un pezzo saltato non e' piu' attaccato: cade per conto suo (EyeRobot::Tick)
	UStaticMeshComponent* C = Part.IsValidIndex(I) ? Part[I].Get() : nullptr;
	if (C && C->GetAttachParent() == this) { C->SetRelativeLocationAndRotation(L * Scale, Q); }
}

void UEyeTurretLook::AimAt(const FVector& Target)
{
	const FVector D = Target - GetComponentLocation();
	WantUp = FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(D.Z, FMath::Max(1.0, D.Size2D()))), -4.f, MaxUp[Style]);
	bAim = true;
}

FLinearColor UEyeTurretLook::Glow() const
{
	return Style == 1 ? FLinearColor(1.f, 0.9f, 0.7f) : (Style == 2 ? FLinearColor(0.45f, 1.f, 0.15f) : FLinearColor(1.f, 0.6f, 0.25f));
}

FVector UEyeTurretLook::Fire()
{
	Kick = 1.f;
	Hot = 1.6f;
	Barrel ^= 1;
	Back[Barrel] = 1.f;
	const FVector L = Style == 0 ? FVector(Gun.X + 325.f, Barrel ? Gun.Y : -Gun.Y, 0.f) : FVector(Style == 1 ? 372.f : 335.f, 0.f, 0.f);
	return GetComponentTransform().TransformPosition(L * Scale);
}

void UEyeTurretLook::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	if (Dt > 0.f && GetOwner() && !GetOwner()->WasRecentlyRendered(1.f)) { return; }   // nessuno la guarda
	T += Dt;
	Hot = FMath::Max(0.f, Hot - Dt);
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 5.f);
	for (float& B : Back) { B = FMath::FInterpTo(B, 0.f, Dt, 9.f); }
	if (!bAim) { WantUp = 9.f + 7.f * FMath::Sin(T * 0.42f); }   // di guardia: scruta il cielo
	Up = FMath::FInterpTo(Up, WantUp, Dt, bAim ? 5.f : 1.6f);
	if (Style == 0)
	{
		SetRelativeRotation(Turn(FVector::YAxisVector, -(Up + Kick * 1.6f)));
		SpinA = FMath::Fmod(SpinA + Dt * (Hot > 0.f ? 34.f : (bAim ? 7.f : 0.5f)), 2.f * PI);   // prima di sparare prendono giri
		for (int32 s = 0; s < 2; ++s) { Place(3 + s, FQuat(FVector::XAxisVector, s ? SpinA : -SpinA), FVector(Gun.X - 9.f * Back[s], s ? Gun.Y : -Gun.Y, 0.f)); }
		return;
	}
	if (Style == 1)
	{
		SetRelativeLocationAndRotation((Pivot[1] + FVector(-14.f * Kick, 0.f, 4.f * FMath::Sin(T * 0.9f))) * Scale, Turn(FVector::YAxisVector, -Up));
		SpinA += Dt * (0.35f + (bAim ? 0.7f : 0.f) + Kick * 4.f);
		for (int32 k = 0; k < 3; ++k) { Place(2 + k, RingQ(k, SpinA), FVector::ZeroVector); }
		const float Beat = 5.f * FMath::Sin(T * 1.5f) + 4.f * Kick;
		Place(5, Turn(FVector::XAxisVector, Beat), Wing);
		Place(6, Turn(FVector::XAxisVector, -Beat), FVector(Wing.X, -Wing.Y, Wing.Z));
		return;
	}
	const FQuat Sway = Turn(FVector::ZAxisVector, 3.f * FMath::Sin(T * 0.6f));
	SetRelativeRotation(Sway * Turn(FVector::YAxisVector, -(Up - Kick * 5.f)));
	const float Open = FMath::FInterpTo(SpinA, Hot > 0.f ? 50.f : (bAim ? 40.f : 26.f), Dt, Hot > 0.f ? 9.f : 2.f);
	SpinA = Open;   // (per il fiore: quanto e' aperto)
	for (int32 i = 0; i < Petals; ++i)
	{
		FVector At;
		const FQuat Q = PetalQ(i, FMath::Clamp(Open + 5.f * FMath::Sin(T * 1.3f + i * 0.9f), 18.f, 50.f), At);   // ognuno respira per conto suo
		Place(3 + i, Q, At);
	}
}
