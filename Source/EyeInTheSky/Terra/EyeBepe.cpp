// EYE IN THE SKY - (Claude di Manu) B-E-P-E, come si muove (EyeBepe.h).
#include "Terra/EyeBepe.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeStoryKit.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

using namespace EyeTerra;

namespace
{
	constexpr float HubZ = 11.f;                              // il mozzo della ruota
	const FVector NeckAt(6.f, 0.f, 34.f), EyeAt(3.6f, 0.f, 9.f), EarAt(-2.f, 8.6f, 15.5f), AerialAt(-6.f, 0.f, 18.4f), Shoulder(4.f, 13.5f, 23.f);
	constexpr float ArmBone = 12.f;                              // braccio e avambraccio sono lunghi uguali
	/** Una molla: va verso To, un po' di rimbalzo. */
	void Spring(float& X, float& V, float To, float Stiff, float Damp, float Dt) { V += ((To - X) * Stiff - V * Damp) * Dt; X += V * Dt; }
	struct FFace { float Up, Down, Pitch, Roll, Ear; };
	//                                    palpebra su, giu', testa, piega, orecchie
	const FFace GFace[7] = { { 66.f, 62.f, 0.f, 0.f, 0.f }, { 68.f, 24.f, 4.f, 6.f, 14.f }, { 44.f, 60.f, -5.f, -5.f, -20.f }, { 82.f, 78.f, 7.f, 0.f, 22.f }, { 20.f, 62.f, -15.f, -9.f, -34.f }, { 38.f, 40.f, 11.f, 0.f, 10.f }, { 10.f, 12.f, -20.f, 0.f, -42.f } };
}

AEyeBepe::AEyeBepe()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

UStaticMeshComponent* AEyeBepe::Piece(const TCHAR* Model, USceneComponent* To, const FVector& At, float Mirror)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(To);
	C->SetStaticMesh(EyeAssets::CloseBody(Model));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetRelativeLocation(At);
	C->SetRelativeScale3D(FVector(1.f, Mirror, 1.f));
	C->bForceMipStreaming = true;
	C->RegisterComponent();
	return C;
}

void AEyeBepe::BeginPlay()
{
	Super::BeginPlay();
	auto Node = [this](USceneComponent* To, const FVector& At) { USceneComponent* C = NewObject<USceneComponent>(this); C->SetupAttachment(To); C->SetRelativeLocation(At); C->RegisterComponent(); return C; };
	Frame = Node(Root, FVector::ZeroVector);
	Wheel = Piece(TEXT("BEP_Ruota"), Frame, FVector(0.f, 0.f, HubZ));
	Body = Piece(TEXT("BEP_Corpo"), Frame, FVector(0.f, 0.f, HubZ));
	Neck = Node(Body, NeckAt);
	Piece(TEXT("BEP_Testa"), Neck, FVector::ZeroVector);
	EyeC = Node(Neck, EyeAt);
	Glow = Piece(TEXT("BEP_Occhio"), EyeC, FVector::ZeroVector);
	Pupil = Piece(TEXT("BEP_Pupilla"), EyeC, FVector::ZeroVector);
	LidUp = Piece(TEXT("BEP_PalpebraSu"), EyeC, FVector::ZeroVector);
	LidDown = Piece(TEXT("BEP_PalpebraGiu"), EyeC, FVector::ZeroVector);
	Aerial = Piece(TEXT("BEP_Antenna"), Neck, AerialAt);
	for (int32 i = 0; i < 2; ++i)
	{
		const float s = i ? 1.f : -1.f;
		Ears.Add(Piece(TEXT("BEP_Specchio"), Neck, FVector(EarAt.X, s * EarAt.Y, EarAt.Z), s));
		Limb.Add(Piece(TEXT("BEP_Braccio"), Body, FVector::ZeroVector));
		Limb.Add(Piece(TEXT("BEP_Avambraccio"), Body, FVector::ZeroVector));
		Limb.Add(Piece(i ? TEXT("BEP_Saldatore") : TEXT("BEP_Pinza"), Body, FVector::ZeroVector));
	}
	Beam = NewObject<USpotLightComponent>(this);
	Beam->SetupAttachment(EyeC);
	Beam->SetRelativeLocation(FVector(13.f, 0.f, 0.f));
	Beam->SetLightColor(FLinearColor(1.f, 0.80f, 0.52f));
	Beam->SetIntensity(5200.f); Beam->SetAttenuationRadius(1100.f); Beam->SetInnerConeAngle(12.f); Beam->SetOuterConeAngle(34.f);
	Beam->SetCastShadows(false);
	Beam->RegisterComponent();
	Arc = NewObject<UPointLightComponent>(this);
	Arc->SetupAttachment(Root);
	Arc->SetUsingAbsoluteLocation(true);
	Arc->SetLightColor(FLinearColor(0.55f, 0.85f, 1.f));
	Arc->SetIntensity(0.f); Arc->SetAttenuationRadius(420.f); Arc->SetCastShadows(false);
	Arc->RegisterComponent();
	Pos = Goal = GetActorLocation();
	Yaw = GoalYaw = GetActorRotation().Yaw;
}

FVector AEyeBepe::Head() const { return EyeC ? EyeC->GetComponentLocation() : Pos + FVector(0.f, 0.f, 54.f); }

void AEyeBepe::Place(const FVector& Feet, float InYaw)
{
	Pos = Goal = Feet; Vel = FVector::ZeroVector; Yaw = GoalYaw = InYaw; YawV = 0.f; Stuck = 0.f; Fall = 0.f; bFollow = false;
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
}

void AEyeBepe::Hide(bool b)
{
	SetActorHiddenInGame(b);
	if (Beam) { Beam->SetVisibility(!b); }
	if (Arc) { Arc->SetIntensity(0.f); }
}

void AEyeBepe::Beep()
{
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("eye_blink"), Head(), 0.8f, 2.3f, 2600.f); }
	Beat = 1.f;
	for (float& V : EarV) { V += 260.f; }
}

bool AEyeBepe::Free(const FVector& At, float& OutZ) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	OutZ = At.Z;
	if (!W) { return true; }
	OutZ = W->GroundNear(At + FVector(0.f, 0.f, 20.f), 90.f);
	if (OutZ - Pos.Z > 78.f) { return false; }   // un gradino lo salta, un muro no
	for (float h : { 30.f, 62.f }) { if (W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(At.X, At.Y, FMath::Max(OutZ, Pos.Z) + h)))) { return false; } }
	return true;
}

void AEyeBepe::Drive(float Dt)
{
	AEyeSurvivor* P = Boss.Get();
	const FVector Was = Pos;
	if (bCarried) { Vel = FVector::ZeroVector; bCarried = false; }
	else
	{
		float Max = 420.f, Stop = 14.f;
		if (bFollow && P && !bAttend)
		{
			// di fianco e un po' indietro, dalla parte dove c'e' posto: mai in mezzo al mirino
			const FVector Me = P->GetActorLocation();
			const FRotator Fy(0.f, P->GetView().Yaw, 0.f);
			const float D = FVector::Dist2D(Me, Pos);
			float Z = 0.f;
			const FVector Slot = Me + Fy.RotateVector(FVector(-40.f, Side * 175.f, 0.f));
			if (!Free(FVector(Slot.X, Slot.Y, Me.Z), Z) && FMath::FRand() < Dt * 3.f) { Side = -Side; }
			const FVector Ahead = Fy.UnrotateVector(Pos - Me);
			const bool bInWay = Ahead.X > 30.f && FMath::Abs(Ahead.Y) < 70.f && Ahead.X < 420.f;
			if (D > 330.f || D < 75.f || bInWay) { Goal = Slot; }
			Max = D > 700.f ? 900.f : 520.f; Stop = 40.f;
			const FVector To = Me - Pos;
			if (Vel.Size2D() < 25.f) { GoalYaw = To.Rotation().Yaw; }
			if (D > 2600.f || FMath::Abs(To.Z) > 700.f || Stuck > 1.8f)
			{
				// rimasto indietro: ricompare alle tue spalle, dove non guardi
				for (const FVector& Q : { FVector(-190.f, 60.f, 0.f), FVector(-190.f, -60.f, 0.f), FVector(-110.f, 0.f, 0.f), FVector(-90.f, 90.f, 0.f), FVector(60.f, 120.f, 0.f) })
				{
					const FVector T = Me + Fy.RotateVector(Q);
					const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
					const float G = W ? W->GroundNear(T + FVector(0.f, 0.f, 40.f), 90.f) : Me.Z;
					if (FMath::Abs(G - Me.Z) > 160.f || (W && W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(T.X, T.Y, G + 40.f))))) { continue; }
					Pos = Goal = FVector(T.X, T.Y, G); Vel = FVector::ZeroVector; Stuck = 0.f; Yaw = Fy.Yaw;
					break;
				}
				Stuck = 0.f;
			}
		}
		FVector To = bAttend ? FVector::ZeroVector : Goal - Pos; To.Z = 0.f;
		const float D = To.Size();
		const FVector Want = D > Stop ? To / D * FMath::Clamp(D * 2.8f, 50.f, Max) : FVector::ZeroVector;
		Vel = FMath::VInterpTo(Vel, Want, Dt, 4.5f);
		if (Vel.Size2D() < 4.f && Want.IsZero()) { Vel = FVector::ZeroVector; }
		// un passo: se c'e' un muro scivola di lato
		float Z = Pos.Z;
		const FVector St = Vel * Dt, Nose = Vel.GetSafeNormal2D() * 16.f;
		if (!Vel.IsZero())
		{
			if (Free(Pos + St + Nose, Z)) { Pos += St; Stuck = FMath::Max(0.f, Stuck - Dt); }
			else if (Free(Pos + FVector(St.X, 0.f, 0.f) + FVector(FMath::Sign(St.X) * 16.f, 0.f, 0.f), Z)) { Pos.X += St.X; Vel.Y *= 0.6f; Stuck += Dt * 0.5f; }
			else if (Free(Pos + FVector(0.f, St.Y, 0.f) + FVector(0.f, FMath::Sign(St.Y) * 16.f, 0.f), Z)) { Pos.Y += St.Y; Vel.X *= 0.6f; Stuck += Dt * 0.5f; }
			else { Vel *= 0.3f; Stuck += Dt; }
		}
		// non sta dentro a chi gioca
		if (P && !P->IsRiding()) { FVector Off = Pos - P->GetActorLocation(); const float Dz = FMath::Abs(Off.Z); Off.Z = 0.f; if (const float R = Off.Size(); R < 58.f && Dz < 150.f) { const FVector T = Pos + (R > 1.f ? Off / R : FVector::RightVector) * (58.f - R); float Zz; if (Free(T, Zz)) { Pos.X = T.X; Pos.Y = T.Y; } } }
		// il terreno
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && W->IsAreaReady(Pos, 0))
		{
			const float G = W->GroundNear(Pos + FVector(0.f, 0.f, 20.f), 90.f);
			if (G < Pos.Z - 4.f) { Fall += 980.f * Dt; Pos.Z = FMath::Max(G, Pos.Z - Fall * Dt); if (Pos.Z <= G + 0.1f) { SquashV -= FMath::Min(Fall, 600.f) * 0.012f; Fall = 0.f; } }
			else { Fall = 0.f; if (G > Pos.Z + 22.f && Lift <= 0.01f) { LiftV = 190.f; } Pos.Z = FMath::FInterpTo(Pos.Z, G, Dt, 16.f); }
		}
	}
	// da che parte sta girato
	const float Sp = Vel.Size2D();
	const float WantYaw = Sp > 25.f ? Vel.Rotation().Yaw : (bAttend ? (AttendAt - Pos).Rotation().Yaw : GoalYaw);
	const float DYaw = FMath::Clamp(FRotator::NormalizeAxis(WantYaw - Yaw) * 7.f, -420.f, 420.f);
	YawV = FMath::FInterpTo(YawV, DYaw, Dt, 9.f);
	Yaw += YawV * Dt;
	// la ruota gira per quanto si e' spostato davvero, avanti o indietro
	const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
	const float Run = FVector::DotProduct(Pos - Was, Fw);
	const float Sway = Sp < 25.f ? FMath::Sin(Time * 1.9f) * 1.6f + FMath::Sin(Time * 3.1f) * 0.8f : 0.f;   // fermo: si tiene in equilibrio avanti e indietro
	Spin -= FMath::RadiansToDegrees(Run / HubZ);
	// si inclina nella corsa, nelle curve, e quando frena si butta indietro
	const float Acc = Dt > 0.f ? FMath::Clamp(FVector::DotProduct((Pos - Was) / Dt - Vel, Fw), -300.f, 300.f) : 0.f;
	Spring(LeanP, LeanPV, -FMath::Clamp(FVector::DotProduct(Vel, Fw) * 0.030f, -14.f, 16.f) + Acc * 0.01f - Sway * 0.9f, 70.f, 9.f, Dt);
	Spring(LeanR, LeanRV, FMath::Clamp(YawV * Sp * 0.00035f, -16.f, 16.f) + FMath::Sin(Time * 1.3f) * 0.8f, 60.f, 9.f, Dt);
	// i saltelli
	if (LiftV != 0.f || Lift > 0.f) { LiftV -= 980.f * Dt; Lift += LiftV * Dt; if (Lift <= 0.f) { SquashV -= FMath::Min(FMath::Abs(LiftV), 400.f) * 0.014f; Lift = 0.f; LiftV = 0.f; } }
	Spring(Squash, SquashV, 0.f, 260.f, 13.f, Dt);
	SetActorLocationAndRotation(Pos + Fw * Sway, FRotator(0.f, Yaw, 0.f));
	Wheel->SetRelativeRotation(FRotator(FRotator::NormalizeAxis(Spin - FMath::RadiansToDegrees(Sway / HubZ)), 0.f, 0.f));
	Frame->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Lift), FRotator(LeanP, 0.f, LeanR));
	const float Q = FMath::Clamp(Squash, -0.16f, 0.16f);
	Body->SetRelativeScale3D(FVector(1.f - Q * 0.5f, 1.f - Q * 0.5f, 1.f + Q));
}

void AEyeBepe::Arm(int32 i, const FVector& Hand, float Dt)
{
	const float s = i ? 1.f : -1.f;
	HandNow[i] = FMath::VInterpTo(HandNow[i], Hand, Dt, ArmPose == EBepeArms::Weld ? 16.f : 9.f);
	const FVector Sh(Shoulder.X, s * Shoulder.Y, Shoulder.Z);
	FVector To = HandNow[i] - Sh;
	const float D = FMath::Clamp(To.Size(), 5.f, ArmBone * 2.f - 0.4f);
	const FVector Dir = To.GetSafeNormal(1e-6, FVector::ForwardVector), End = Sh + Dir * D;
	// il gomito sta fuori e in basso
	FVector Pole(-0.35f, s * 0.9f, -0.75f);
	Pole = (Pole - Dir * FVector::DotProduct(Pole, Dir)).GetSafeNormal(1e-6, FVector(0.f, s, 0.f));
	const FVector El = Sh + Dir * (D * 0.5f) + Pole * FMath::Sqrt(FMath::Max(0.f, ArmBone * ArmBone - D * D * 0.25f));
	const FRotator A = FRotationMatrix::MakeFromXZ(El - Sh, FVector::UpVector).Rotator(), B = FRotationMatrix::MakeFromXZ(End - El, FVector::UpVector).Rotator();
	Limb[i * 3]->SetRelativeLocationAndRotation(Sh, A);
	Limb[i * 3 + 1]->SetRelativeLocationAndRotation(El, B);
	Limb[i * 3 + 2]->SetRelativeLocationAndRotation(End, B + FRotator(ArmPose == EBepeArms::Weld ? FMath::Sin(Time * 23.f) * 3.f : FMath::Sin(Time * 2.f + i) * 4.f, 0.f, i ? 0.f : FMath::Sin(Time * 1.4f) * 18.f));
}

void AEyeBepe::Pose(float Dt)
{
	const AEyeSurvivor* P = Boss.Get();
	const FFace& Fc = GFace[(int32)Mood];
	// ---- cosa guarda
	FVector At = Pos + FRotator(0.f, Yaw, 0.f).Vector() * 400.f + FVector(0.f, 0.f, 70.f);
	if (bLook) { At = LookAt; }
	else if (ArmPose == EBepeArms::Weld) { At = WeldAt; }
	else if (P) { At = P->GetEye(); }
	NextGlance -= Dt; Glance -= Dt;
	if (NextGlance < 0.f) { NextGlance = FMath::FRandRange(2.2f, 5.5f); Glance = FMath::FRandRange(0.35f, 0.9f); GlanceTo = FVector2D(FMath::FRandRange(-42.f, 42.f), FMath::FRandRange(-10.f, 16.f)); }
	const FVector Lc = Body->GetComponentTransform().InverseTransformPositionNoScale(At) - NeckAt - FVector(0.f, 0.f, 9.f);
	FRotator Want = Lc.Rotation();
	if (Glance > 0.f && !bLook && !bSpeak && ArmPose != EBepeArms::Weld) { Want.Yaw += GlanceTo.X; Want.Pitch += GlanceTo.Y; }
	const float Ty = FMath::Clamp(FRotator::NormalizeAxis(Want.Yaw), -88.f, 88.f), Tp = FMath::Clamp(FRotator::NormalizeAxis(Want.Pitch), -38.f, 48.f);
	Beat = FMath::Max(0.f, Beat - Dt * 5.f);
	const float Talk = bSpeak ? FMath::Sin(Time * 11.f) * 1.8f + FMath::Sin(Time * 6.3f) * 2.4f : 0.f;
	HeadY = FMath::FInterpTo(HeadY, Ty * 0.86f, Dt, 6.f);
	HeadP = FMath::FInterpTo(HeadP, Tp * 0.8f + Fc.Pitch + Talk, Dt, 7.f);
	HeadR = FMath::FInterpTo(HeadR, Fc.Roll + (bSpeak ? FMath::Sin(Time * 2.7f) * 5.f : FMath::Sin(Time * 0.7f) * 2.f), Dt, 5.f);
	Neck->SetRelativeRotation(FRotator(HeadP, HeadY, HeadR));
	Neck->SetRelativeLocation(NeckAt + FVector(0.f, 0.f, Beat * 1.4f + (bSpeak ? FMath::Abs(FMath::Sin(Time * 9.f)) * 0.5f : 0.f)));
	// la pupilla arriva prima della testa
	EyeY = FMath::FInterpTo(EyeY, FMath::Clamp(Ty - HeadY, -17.f, 17.f), Dt, 18.f); EyeP = FMath::FInterpTo(EyeP, FMath::Clamp(Tp + Fc.Pitch * 0.4f - HeadP, -13.f, 13.f), Dt, 18.f);
	Glow->SetRelativeRotation(FRotator(EyeP * 0.8f, EyeY * 0.8f, 0.f));
	Pupil->SetRelativeRotation(FRotator(EyeP, EyeY, 0.f));
	// ---- le palpebre
	NextBlink -= Dt;
	if (NextBlink < 0.f) { NextBlink = FMath::FRandRange(1.8f, 4.8f); Blink = 0.17f; }
	Blink = FMath::Max(0.f, Blink - Dt);
	const float Shut = ArmPose == EBepeArms::Weld ? 0.30f : 0.f, Bk = FMath::Sin(FMath::Clamp(Blink / 0.17f, 0.f, 1.f) * PI);
	Up = FMath::FInterpTo(Up, Fc.Up * (1.f - Shut), Dt, 9.f); Down = FMath::FInterpTo(Down, Fc.Down * (1.f - Shut), Dt, 9.f);
	LidUp->SetRelativeRotation(FRotator(Up * (1.f - Bk), 0.f, 0.f));
	LidDown->SetRelativeRotation(FRotator(-Down * (1.f - Bk), 0.f, 0.f));
	Beam->SetIntensity(5200.f * (1.f - 0.85f * Bk) * (Mood == EBepeMood::Scared ? 0.4f : 1.f) * (0.92f + 0.08f * FMath::PerlinNoise1D(Time * 6.f)));
	// ---- le orecchie e l'antenna
	for (int32 i = 0; i < 2; ++i)
	{
		const float s = i ? 1.f : -1.f, Fl = FMath::PerlinNoise1D(Time * 0.8f + i * 17.f) * 9.f + (bSpeak ? FMath::Sin(Time * 8.f + i * 1.7f) * 4.f : 0.f);
		Spring(Ear[i], EarV[i], Fc.Ear + Fl - LeanPV * 0.03f, 130.f, 9.f, Dt);
		Ears[i]->SetRelativeRotation(FRotator(-Ear[i] * 0.35f, 0.f, -s * Ear[i]));
	}
	Spring(AerialA, AerialV, LeanP * 0.6f + (bSpeak ? FMath::Sin(Time * 13.f) * 3.f : 0.f), 90.f, 4.f, Dt);
	Aerial->SetRelativeRotation(FRotator(AerialA, 0.f, -LeanR * 0.8f));
	// ---- le braccia
	if (ArmLeft > 0.f && (ArmLeft -= Dt) <= 0.f) { ArmPose = EBepeArms::Idle; }
	const float Bal = Vel.Size2D() * 0.012f;
	for (int32 i = 0; i < 2; ++i)
	{
		const float s = i ? 1.f : -1.f, Sw = FMath::Sin(Time * 1.7f + i * 2.f);
		FVector H(14.f - Bal, s * (19.f + Bal), 10.f + Sw * 0.8f + Bal);
		switch (ArmPose)
		{
		case EBepeArms::Wave: if (i) { H = FVector(6.f, 24.f + FMath::Sin(Time * 11.f) * 6.f, 42.f); } break;
		case EBepeArms::Cover: H = FVector(13.f, s * 13.f + FMath::Sin(Time * 21.f) * 0.6f, 43.f); break;
		case EBepeArms::Point: if (!i) { const FVector T = Body->GetComponentTransform().InverseTransformPositionNoScale(bLook ? LookAt : At) - FVector(Shoulder.X, -Shoulder.Y, Shoulder.Z); H = FVector(Shoulder.X, -Shoulder.Y, Shoulder.Z) + T.GetSafeNormal() * 23.f; } break;
		case EBepeArms::Cheer: H = FVector(4.f, s * 23.f, 42.f + FMath::Sin(Time * 14.f + i * 0.6f) * 4.f); break;
		case EBepeArms::Hold: H = FVector(22.f, s * 7.f, 22.f + Sw * 0.6f); break;
		case EBepeArms::Weld:
		{
			const FVector T = Body->GetComponentTransform().InverseTransformPositionNoScale(WeldAt) - FVector(Shoulder.X, s * Shoulder.Y, Shoulder.Z);
			const float L = FMath::Clamp(T.Size() - (i ? 10.f : 9.f), 8.f, 23.f);
			H = FVector(Shoulder.X, s * Shoulder.Y, Shoulder.Z) + T.GetSafeNormal() * L + (i ? FVector(FMath::Sin(Time * 9.f), FMath::Sin(Time * 7.f), FMath::Sin(Time * 11.f)) * 0.7f : FVector(0.f, -3.f, -2.f));
			break;
		}
		default: if (bSpeak) { H += FVector(5.f + 3.f * FMath::Sin(Time * 4.1f + i * 2.4f), s * 1.5f * FMath::Sin(Time * 3.3f), 7.f + 5.f * FMath::Sin(Time * 5.2f + i * 1.6f)); } break;
		}
		Arm(i, H, Dt);
	}
	// ---- la saldatura
	WeldT -= Dt;
	if (ArmPose == EBepeArms::Weld)
	{
		const FVector Tip = Limb[5]->GetComponentTransform().TransformPosition(FVector(10.5f, 0.f, 0.f));
		const bool bHot = FMath::PerlinNoise1D(Time * 2.1f) > -0.25f;
		Arc->SetWorldLocation(Tip);
		Arc->SetIntensity(bHot ? FMath::FRandRange(350.f, 1300.f) * EyeStory::Num(TEXT("wd"), 1.f) : 0.f);
		if (bHot && WeldT < 0.f)
		{
			WeldT = 0.06f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(Tip, (Pos + FVector(0.f, 0.f, 40.f) - Tip).GetSafeNormal() + FVector(0.f, 0.f, 0.6f), 3, FLinearColor(1.f, 0.75f, 0.4f), 260.f); if (FMath::FRand() < 0.2f) { FX->Smoke(Tip, 1, 9.f, FLinearColor(0.5f, 0.55f, 0.6f), 0.9f, 40.f); } }
			if (FMath::FRand() < 0.16f) { if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("bolt"), Tip, 0.16f, FMath::FRandRange(1.8f, 2.4f), 1600.f); } }
		}
	}
	else { Arc->SetIntensity(0.f); }
	// ---- la voce: versi corti, piu' acuti quando e' contento, piu' bassi quando e' triste
	if (bSpeak && (Blip -= Dt) < 0.f)
	{
		Blip = FMath::FRandRange(0.07f, 0.15f);
		static const float Tone[7] = { 1.9f, 2.25f, 1.8f, 2.5f, 1.35f, 2.0f, 2.4f };
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("eye_blink"), Head(), 0.26f, Tone[(int32)Mood] * FMath::FRandRange(0.82f, 1.22f), 2200.f); }
		Beat = FMath::Max(Beat, 0.35f);
	}
}

void AEyeBepe::Tick(float Dt)
{
	Super::Tick(Dt);
	if (IsHidden() || !Body) { return; }
	Dt = FMath::Min(Dt, 0.05f);
	Time += Dt;
	Drive(Dt);
	Pose(Dt);
}
