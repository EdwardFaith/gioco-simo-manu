// EYE IN THE SKY - (Claude di Simo) I MEZZI DI TERRA DELLE FAZIONI (scelti da Simo: sette ruoli per tre popoli).
//  ruolo 1 (Jeep: veloce, uno guida e uno spara):  LA MOLA (monoruota col carrozzino) - LA LAPIDE (pietra che vola bassa) - LA BLATTA
//  ruolo 2 (Tank: pesante, chi guida e altri tre): IL TRENO TALPA (due vagoni) - L'ALTARE IN CAMMINO (sei braccia) - IL MILLEPIEDI
// Modelli: Tools/mezzi_blender.py (le misure qui sotto sono quelle di monta()). Ogni pezzo si muove e salta via (EyeRobotParts).
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVehicleHud.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeImpact.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"

namespace
{
	struct FLand { float Len, Wid, Top, Speed, Acc, Step, Base, Life; };
	const FLand GLand[2][3] = {
		{ { 145.f, 112.f, 236.f, 3000.f, 1300.f, 80.f, 190.f, 600.f }, { 205.f, 88.f, 215.f, 2800.f, 1200.f, 125.f, 200.f, 600.f }, { 235.f, 120.f, 130.f, 2700.f, 1300.f, 110.f, 220.f, 650.f } },
		{ { 345.f, 160.f, 330.f, 950.f, 500.f, 115.f, 400.f, 2400.f }, { 310.f, 195.f, 560.f, 760.f, 480.f, 165.f, 400.f, 2600.f }, { 330.f, 105.f, 210.f, 1150.f, 650.f, 150.f, 400.f, 2200.f } } };
	const TCHAR* const GLandName[2][3] = { { TEXT("LA MOLA"), TEXT("LA LAPIDE"), TEXT("LA BLATTA") }, { TEXT("IL TRENO TALPA"), TEXT("L'ALTARE IN CAMMINO"), TEXT("IL MILLEPIEDI") } };
	const TCHAR* const GLandGun[2][3] = { { TEXT("MITRAGLIERA DOPPIA"), TEXT("OSTENSORIO"), TEXT("SPUTO ACIDO") }, { TEXT("CANNONI DELLA MOTRICE"), TEXT("ROSONE"), TEXT("GETTO D'ACIDO") } };
	const TCHAR* const GSideGun[3] = { TEXT("TORRETTE DEI VAGONI"), TEXT("FULMINI DELLE GUGLIE"), TEXT("AGHI DEGLI ANELLI") };
	constexpr float CarLen = 346.f;   // da un gancio all'altro
	constexpr float RingGap = 122.f;
}

int32 AEyeVehicle::Fz() const { return MechFaction == 3 ? 0 : FMath::Clamp((int32)MechFaction, 0, 2); }   // 3 = i pirati del mare: su uno Squalo rubato
const TCHAR* AEyeVehicle::LandName() const { return GLandName[Kind == EEyeVehicleKind::Tank ? 1 : 0][Fz()]; }
float AEyeVehicle::LandTop() const { return GLand[Kind == EEyeVehicleKind::Tank ? 1 : 0][Fz()].Top; }

// ----------------------------------------------------------------------
// Il montaggio
// ----------------------------------------------------------------------
void AEyeVehicle::MountLand()
{
	using EyeRobot::EAnim;
	const int32 F = Fz();
	const bool bTank = Kind == EEyeVehicleKind::Tank;
	const FLand& L = GLand[bTank ? 1 : 0][F];
	const float Life = Health / FMath::Max(1.f, MaxHealth);
	HalfLen = L.Len; HalfWid = L.Wid; MaxSpeed = L.Speed; Accel = L.Acc; StepUp = L.Step; WheelBase = L.Base; MaxHealth = L.Life;
	if (HasAuthority()) { Health = MaxHealth * Life; }
	DoorLocal = FVector(0.f, -HalfWid - 10.f, 100.f);
	Wheels.Reset();
	SteerWheel = nullptr;
	Rig = NewObject<USceneComponent>(this);
	Rig->SetupAttachment(Body);
	Rig->RegisterComponent();
	auto Put = [this](USceneComponent* P, const TCHAR* N, const FVector& At, float HP, const FRotator& R = FRotator::ZeroRotator, bool bLeft = false, EAnim A = EAnim::None, float Sp = 1.f, float Am = 0.f)
	{
		return EyeRobot::Add(Robot, this, P, N, At, R, 1.f, HP, A, Sp, Am, bLeft);
	};
	auto Leg = [this, &Put](USceneComponent* P, const TCHAR* N, const FVector& At, float YawDeg, bool bLeft, float Phase, float HP)
	{
		const int32 I = Put(P, N, At, HP, FRotator(0.f, YawDeg, 0.f), bLeft);
		if (I >= 0) { FStride& X = Strides.AddDefaulted_GetRef(); X.Part = I; X.Phase = Phase; X.bLeft = bLeft; }
	};
	auto Joint = [this](USceneComponent* P, const FVector& At)
	{
		USceneComponent* J = NewObject<USceneComponent>(this);
		J->SetupAttachment(P);
		J->SetRelativeLocation(At);
		J->RegisterComponent();
		return J;
	};
	auto Station = [this](USceneComponent* J, const FVector& Muzzle, int32 Part) { FStation& X = Stations.AddDefaulted_GetRef(); X.Pivot = J; X.Muzzle = Muzzle; X.Part = Part; X.Wait = FMath::FRandRange(0.5f, 1.5f); };
	constexpr float Core = 1e9f;   // il corpo del mezzo non si stacca: muore col mezzo
	if (!bTank && F == 0)
	{
		WheelPart = Put(Rig, TEXT("MZ_R1_Ruota"), FVector(0, 0, 118), Core);
		Put(Rig, TEXT("MZ_R1_Telaio"), FVector(0, 0, 118), Core);
		Put(Rig, TEXT("MZ_R1_Carrozzino"), FVector::ZeroVector, Core);
		GunJoint = Joint(Rig, FVector(46, 104, 112));
		GunPartIdx = Put(GunJoint, TEXT("MZ_R1_Mitra"), FVector::ZeroVector, 7.f);
	}
	else if (!bTank && F == 1)
	{
		Put(Rig, TEXT("MZ_O1_Lastra"), FVector(0, 0, 74), Core);
		Put(Rig, TEXT("MZ_O1_Stele"), FVector(-128, 0, 86), 8.f, FRotator(8.f, 0.f, 0.f));
		Put(Rig, TEXT("MZ_O1_Scheggia"), FVector(178, 58, 80), 4.f, FRotator(0.f, 17.f, 0.f), false, EAnim::Bob, 1.7f, 6.f);
		GunJoint = Joint(Rig, FVector(172, -26, 116));
		GunPartIdx = Put(GunJoint, TEXT("MZ_O1_Raggio"), FVector::ZeroVector, 7.f);
	}
	else if (!bTank)
	{
		Put(Rig, TEXT("MZ_V1_Corpo"), FVector::ZeroVector, Core);
		GunJoint = Joint(Rig, FVector(134, 0, 48));
		GunPartIdx = Put(GunJoint, TEXT("MZ_V1_Testa"), FVector::ZeroVector, 9.f);
		for (int32 s = 0; s < 2; ++s)
		{
			Lids[s] = Put(Rig, TEXT("MZ_V1_Elitra"), FVector(84, 3, 78), 6.f, FRotator::ZeroRotator, s == 0);
			Put(Rig, TEXT("MZ_V1_Antenna"), FVector(164, 14, 58), 2.f, FRotator(0.f, 20.f, 0.f), s == 0, EAnim::Wave, 2.3f, 9.f);
			const float X[3] = { 84.f, 18.f, -58.f }, G[3] = { -28.6f, 0.f, 28.6f };
			for (int32 k = 0; k < 3; ++k) { Leg(Rig, TEXT("MZ_V1_Zampa"), FVector(X[k], 58.f, 42.f), G[k], s == 0, ((k + s) % 2) * PI, 4.f); }
		}
	}
	else if (F == 0)
	{
		Put(Rig, TEXT("MZ_R2_Motrice"), FVector::ZeroVector, Core);
		WheelPart = Put(Rig, TEXT("MZ_R2_Trivella"), FVector(246, 0, 128), 14.f);
		if (Turret) { Turret->SetRelativeLocation(FVector(-134, 0, 274)); GunPartIdx = Put(Turret, TEXT("MZ_R2_Torre"), FVector::ZeroVector, 10.f); }
		for (int32 c = 0; c < 2; ++c)
		{
			USceneComponent* Car = Joint(RootComponent, FVector(-418.f - CarLen * c, 0.f, 0.f));
			Car->SetUsingAbsoluteLocation(true); Car->SetUsingAbsoluteRotation(true);
			Tail.Add(Car);
			Put(Car, TEXT("MZ_R2_Vagone"), FVector::ZeroVector, 26.f);
			for (const float X : { 85.f, -85.f }) { USceneComponent* J = Joint(Car, FVector(X, 0.f, 201.f)); Station(J, FVector(142.f, 0.f, 32.f), Put(J, TEXT("MZ_R2_Torre"), FVector::ZeroVector, 9.f)); }
		}
	}
	else if (F == 1)
	{
		Put(Rig, TEXT("MZ_O2_Corpo"), FVector(0, 0, 170), Core);
		GunJoint = Joint(Rig, FVector(266, 0, 408));
		GunPartIdx = Put(GunJoint, TEXT("MZ_O2_Rosone"), FVector::ZeroVector, 12.f);
		for (const float X : { 190.f, -190.f })
		{
			for (int32 s = 0; s < 2; ++s)
			{
				USceneComponent* J = Joint(Rig, FVector(X, s == 0 ? -112.f : 112.f, 376.f));
				Station(J, FVector(0.f, 0.f, 250.f), Put(J, TEXT("MZ_O2_Guglia"), FVector::ZeroVector, 9.f, FRotator::ZeroRotator, s == 0));
				Stations.Last().bStill = true;   // le guglie non girano: il fulmine parte dalla punta
			}
		}
		for (int32 k = 0; k < 3; ++k) { for (int32 s = 0; s < 2; ++s) { Leg(Rig, TEXT("MZ_O2_Braccio"), FVector(200.f - 200.f * k, 168.f, 191.f), (k - 1) * 5.7f, s == 0, ((k + s) % 2) * PI, 12.f); } }
	}
	else
	{
		USceneComponent* Head = Joint(Rig, FVector(330, 0, 112));
		GunJoint = Head;
		GunPartIdx = Put(Head, TEXT("MZ_V2_Testa"), FVector::ZeroVector, 14.f);
		for (int32 s = 0; s < 2; ++s) { Lids[s] = Put(Head, TEXT("MZ_V2_Tenaglia"), FVector(66, 46, -28), 5.f, FRotator::ZeroRotator, s == 0); }
		for (int32 i = 0; i < 5; ++i)
		{
			// il primo anello sta col corpo, gli altri gli corrono dietro (la fila si piega nelle curve e sui dossi)
			USceneComponent* Ring = Joint(i == 0 ? Rig.Get() : RootComponent.Get(), FVector(250.f - RingGap * i, 0.f, i == 0 ? 0.f : 0.f));
			if (i > 0) { Ring->SetUsingAbsoluteLocation(true); Ring->SetUsingAbsoluteRotation(true); Tail.Add(Ring); }
			else { FirstRing = Ring; }
			Put(Ring, TEXT("MZ_V2_Anello"), FVector(0, 0, 104), i == 0 ? Core : 16.f);
			for (int32 s = 0; s < 2; ++s) { for (int32 d = 0; d < 2; ++d) { Leg(Ring, TEXT("MZ_V2_Zampa"), FVector(d == 0 ? 28.f : -28.f, 58.f, 92.f), 0.f, s == 0, i * 1.1f + d * 0.55f + s * PI, 3.f); } }
			if (i == 1 || i == 2 || i == 3) { Station(Joint(Ring, FVector(0, 0, 190)), FVector(60.f, 0.f, 0.f), -1); }
		}
		Put(Tail.Last(), TEXT("MZ_V2_Coda"), FVector(-64, 0, 102), 8.f);
	}
	ResetTail();
	UE_LOG(LogTemp, Display, TEXT("EyeMezzi: %s montato, %d pezzi, %d zampe, %d postazioni"), LandName(), Robot.Parts.Num(), Strides.Num(), Stations.Num());
}

/** Il pezzo grosso di quel vagone o anello e' saltato? */
bool AEyeVehicle::CarGone(const USceneComponent* C) const
{
	for (const EyeRobot::FPart& P : Robot.Parts) { if (P.Parent == C) { return P.bGone; } }
	return false;
}

void AEyeVehicle::ResetTail()
{
	TailAt.Reset();
	const FTransform T(FRotator(0.f, Yaw, 0.f), GetActorLocation());
	for (int32 i = 0; i < Tail.Num(); ++i)
	{
		const FVector At = T.TransformPosition(FVector(Fz() == 0 ? -418.f - CarLen * i : 250.f - RingGap * (i + 1), 0.f, 0.f));
		TailAt.Add(At);
		if (Tail[i]) { Tail[i]->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f)); }
	}
}

// ----------------------------------------------------------------------
// Il movimento: ruota, trivella, zampe, vagoni e anelli in fila, elitre, respiro. Vale su tutti i computer (si ricava dal moto)
// ----------------------------------------------------------------------
void AEyeVehicle::AnimateLand(float Dt)
{
	if (!Rig || Dt <= 0.f) { return; }
	const int32 F = Fz();
	const bool bTank = Kind == EEyeVehicleKind::Tank;
	const FVector Here = GetActorLocation();
	const float FacingYaw = GetActorRotation().Yaw;
	const FVector Step = Here - LandLast;
	const float DYaw = FRotator::NormalizeAxis(FacingYaw - LandYaw);
	const bool bJump = Step.SizeSquared() > FMath::Square(900.f);
	LandLast = Here; LandYaw = FacingYaw;
	const float Along = bJump ? 0.f : (float)FVector::DotProduct(Step, FRotator(0.f, FacingYaw, 0.f).Vector());
	const float Rate = FMath::Abs(Along) / Dt, Go = FMath::Clamp(Rate / 260.f + FMath::Abs(DYaw) / Dt / 40.f, 0.f, 1.f);
	LandGo = FMath::FInterpTo(LandGo, Go, Dt, 7.f);
	const float T = GetWorld()->GetTimeSeconds();
	const bool bManned = HasDriver() || bArmy;
	LidOpen = FMath::FInterpTo(LidOpen, bManned ? 1.f : 0.f, Dt, 4.f);
	auto Alive = [this](int32 I) { return Robot.Parts.IsValidIndex(I) && !Robot.Parts[I].bGone && Robot.Parts[I].C; };
	LandRoll += Along;
	if (Alive(WheelPart))
	{
		UStaticMeshComponent* C = Robot.Parts[WheelPart].C;
		if (!bTank) { C->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(FMath::Fmod(LandRoll / 118.f, 2.f * PI)), 0.f, 0.f)); }
		else { DrillSpin = FMath::FInterpTo(DrillSpin, bManned ? 140.f + 520.f * LandGo : 0.f, Dt, 1.5f); DrillAngle = FMath::Fmod(DrillAngle + DrillSpin * Dt, 360.f); C->SetRelativeRotation(FRotator(0.f, 0.f, DrillAngle)); }
	}
	// il passo: due gruppi alternati; la zampa appoggiata scorre all'indietro, quella in aria torna avanti
	const float Stride = bTank ? (F == 1 ? 210.f : 95.f) : 120.f;
	LandWalk = FMath::Fmod(LandWalk + (Along + FMath::Abs(DYaw) * 2.2f) / Stride * PI, 200.f * PI);
	for (const FStride& X : Strides)
	{
		if (!Alive(X.Part)) { continue; }
		const EyeRobot::FPart& P = Robot.Parts[X.Part];
		const float Sd = X.bLeft ? -1.f : 1.f, A = LandWalk + X.Phase, Sw = FMath::Cos(A) * LandGo, Up = FMath::Max(0.f, -FMath::Sin(A)) * LandGo;
		const float Idle = (1.f - LandGo) * FMath::Sin(T * 1.1f + X.Phase * 1.7f + X.Part);
		if (F == 1) { P.C->SetRelativeLocationAndRotation(P.Loc + FVector(0.f, 0.f, Up * 26.f), P.Rot + FRotator(Sw * 24.f + Idle * 0.7f, 0.f, -Sd * Up * 10.f)); }
		else { P.C->SetRelativeRotation(P.Rot + FRotator(0.f, -Sd * Sw * (bTank ? 20.f : 24.f), Sd * (-Up * 19.f + Idle * 1.2f))); }
	}
	// il corpo: la Mola si piega in curva, la Lapide galleggia, le bestie respirano, l'Altare dondola a ogni passo
	FVector RigAt = FVector::ZeroVector; FRotator RigRot = FRotator::ZeroRotator;
	const float Turn = FMath::Clamp(DYaw / Dt, -90.f, 90.f);
	LandLean = FMath::FInterpTo(LandLean, Turn * FMath::Clamp(Rate / 1500.f, 0.f, 1.f), Dt, 5.f);
	if (!bTank && F == 0) { RigRot = FRotator(0.f, 0.f, LandLean * 0.16f); }
	else if (!bTank && F == 1) { RigAt.Z = LidOpen * 34.f + FMath::Sin(T * 1.6f) * 6.f * LidOpen; RigRot = FRotator(FMath::Sin(T * 1.1f) * 1.3f - LandGo * 3.5f, 0.f, LandLean * 0.32f + FMath::Sin(T * 0.8f) * 1.5f); }
	else if (!bTank) { RigAt.Z = FMath::Sin(T * 2.2f) * 1.4f + FMath::Abs(FMath::Sin(LandWalk)) * 4.f * LandGo; RigRot = FRotator(FMath::Sin(LandWalk * 2.f) * 1.4f * LandGo, FMath::Sin(LandWalk) * 2.2f * LandGo, 0.f); }
	else if (F == 1) { RigAt.Z = FMath::Abs(FMath::Sin(LandWalk)) * 15.f * LandGo + FMath::Sin(T * 0.7f) * 2.5f; RigRot = FRotator(FMath::Sin(LandWalk * 2.f) * 0.9f * LandGo, 0.f, FMath::Sin(LandWalk) * 1.8f * LandGo); }
	Rig->SetRelativeLocationAndRotation(RigAt, RigRot);
	// elitre (si aprono per far sedere chi sale) e tenaglie
	for (int32 s = 0; s < 2; ++s)
	{
		if (!Alive(Lids[s])) { continue; }
		const float Sd = s == 0 ? -1.f : 1.f;
		if (bTank) { Robot.Parts[Lids[s]].C->SetRelativeRotation(FRotator(0.f, Sd * (8.f + 10.f * FMath::Sin(T * 1.7f) + GunBite * 26.f), 0.f)); }
		else { Robot.Parts[Lids[s]].C->SetRelativeRotation(FRotator(-LidOpen * 24.f, -Sd * LidOpen * 46.f, -Sd * LidOpen * 30.f)); }
	}
	GunBite = FMath::FInterpTo(GunBite, 0.f, Dt, 6.f);
	// chi segue: ogni vagone o anello guarda il gancio di quello davanti e poggia sulla sua terra
	if (Tail.Num() > 0)
	{
		if (bJump || TailAt.Num() != Tail.Num()) { ResetTail(); }
		const FTransform Me(FRotator(0.f, FacingYaw, 0.f), Here);
		FVector Hook = Me.TransformPosition(FVector(F == 0 ? -246.f : 250.f, 0.f, 0.f));
		const float Reach = F == 0 ? 172.f : RingGap, Rest = F == 0 ? CarLen - 172.f : 0.f;   // il gancio sta sul bordo del vagone: anche in curva restano attaccati
		for (int32 i = 0; i < Tail.Num(); ++i)
		{
			FVector Dir = (Hook - TailAt[i]).GetSafeNormal2D();
			if (Dir.IsNearlyZero()) { Dir = Me.GetUnitAxis(EAxis::X); }
			FVector At = Hook - Dir * Reach;
			bool bHit = false;
			const float G = GroundAt(At, FMath::Max(TailAt[i].Z, Here.Z) + StepUp + 40.f, bHit);
			At.Z = FMath::FInterpTo(TailAt[i].Z, bHit && FMath::Abs(G - Here.Z) < 420.f ? G : (float)Here.Z, Dt, 9.f);
			if (F == 0) { const float Ahead = i == 0 ? Here.Z : TailAt[i - 1].Z; At.Z = FMath::Clamp((float)At.Z, Ahead - 110.f, Ahead + 110.f); }   // un gradino solo: il treno non si spezza
			const float Tilt = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2((i == 0 ? Here.Z : TailAt[i - 1].Z) - At.Z, Reach * 2.f)), -25.f, 25.f);
			TailAt[i] = At;
			const float Wave = F == 2 ? FMath::Sin(LandWalk * 0.5f - i * 0.9f) * LandGo : 0.f;
			if (Tail[i]) { Tail[i]->SetWorldLocationAndRotation(At + FVector(0.f, 0.f, FMath::Abs(Wave) * 7.f), FRotator(Tilt, Dir.Rotation().Yaw + Wave * 5.f, 0.f)); }
			Hook = At - Dir * Rest;
			if (F == 2) { Hook = At; }
		}
	}
	// un vagone (o un anello) saltato si porta via le sue torrette e le sue zampe
	if (HasAuthority())
	{
		for (const TObjectPtr<USceneComponent>& C : Tail)
		{
			if (!C || !CarGone(C)) { continue; }
			for (int32 i = 0; i < Robot.Parts.Num(); ++i) { const EyeRobot::FPart& P = Robot.Parts[i]; if (!P.bGone && P.Parent && (P.Parent == C || P.Parent->GetAttachParent() == C)) { EyeRobot::Break(Robot, i, false); } }
		}
	}
	// l'arma principale guarda dove guarda chi la usa
	const AEyeSurvivor* Gunner = GetPassenger(1);
	const AEyeSurvivor* Who = Gunner ? Gunner : (Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get());
	if (GunJoint)
	{
		const FRotator V = Who ? Who->GetAnyView() : FRotator(0.f, bArmy ? ArmyAimYaw : FacingYaw, 0.f);
		const float Lim = F == 0 ? 180.f : (bTank ? (F == 1 ? 14.f : 42.f) : (F == 1 ? 60.f : 34.f));
		const FRotator Want(FMath::Clamp(FRotator::NormalizeAxis(V.Pitch), -14.f, bTank && F == 1 ? 10.f : 32.f), FMath::Clamp(FRotator::NormalizeAxis(V.Yaw - FacingYaw), -Lim, Lim), 0.f);
		GunJoint->SetRelativeRotation(FMath::RInterpTo(GunJoint->GetRelativeRotation(), Who || bArmy ? Want : FRotator::ZeroRotator, Dt, F == 0 ? 12.f : 6.f));
	}
	TickStations(Dt);
}

// ----------------------------------------------------------------------
// I posti: gli occhi nel telaio che li porta. 0 guida; 1 l'arma grande; 2 e 3 le postazioni dei pesanti
// ----------------------------------------------------------------------
bool AEyeVehicle::LandSeat(int32 S, FTransform& Frame, FVector& OutEye, uint8& OutKind) const
{
	if (!IsLand() || !Rig) { return false; }
	const int32 F = Fz();
	const USceneComponent* C = Rig.Get();
	OutKind = 1;
	if (Kind == EEyeVehicleKind::Jeep)
	{
		static const FVector E[3][2] = { { FVector(-18, 0, 182), FVector(-30, 104, 128) }, { FVector(48, 0, 222), FVector(-52, 0, 232) }, { FVector(28, 0, 126), FVector(-62, 0, 136) } };
		OutEye = E[F][S == 0 ? 0 : 1];
		if (F == 1) { OutKind = 3; }   // in piedi sulla lastra
	}
	else if (F == 0)
	{
		OutKind = 3;
		if (S <= 1) { if (Turret) { C = Turret.Get(); } OutEye = S == 0 ? FVector(-20.f, 0.f, 128.f) : FVector(-30.f, 34.f, 122.f); }
		else { const int32 I = S == 2 ? 0 : 2; if (Stations.IsValidIndex(I) && Stations[I].Pivot) { C = Stations[I].Pivot; } OutEye = FVector(-22.f, 0.f, 124.f); }
	}
	else if (F == 1)
	{
		static const FVector E[4] = { FVector(150, 0, 640), FVector(40, 0, 640), FVector(-70, 0, 640), FVector(-180, 0, 640) };
		OutEye = E[FMath::Clamp(S, 0, 3)];
		OutKind = 3;
	}
	else
	{
		if (S == 0) { C = FirstRing ? FirstRing.Get() : Rig.Get(); }
		else if (Tail.IsValidIndex(S - 1) && Tail[S - 1]) { C = Tail[S - 1].Get(); }
		OutEye = FVector(-4.f, 0.f, 240.f);
	}
	Frame = C->GetComponentTransform();
	return true;
}

FVector AEyeVehicle::LandMuzzle() const
{
	const int32 F = Fz();
	if (Kind == EEyeVehicleKind::Tank && F == 0) { return Turret ? Turret->GetComponentTransform().TransformPosition(FVector(144.f, 0.f, 32.f)) : Pos + FVector(0, 0, 306.f); }
	if (!GunJoint) { return Pos + FVector(0.f, 0.f, 150.f); }
	static const FVector M[2][3] = { { FVector(94, 0, 8), FVector(14, 0, 0), FVector(66, 0, -4) }, { FVector::ZeroVector, FVector(40, 0, 0), FVector(120, 0, -8) } };
	return GunJoint->GetComponentTransform().TransformPosition(M[Kind == EEyeVehicleKind::Tank ? 1 : 0][F]);
}

int32 AEyeVehicle::SeatOf(const AActor* Who) const
{
	if (!Who || Who == Driver.Get() || Who == NetDriverPawn.Get()) { return 0; }
	for (int32 s = 1; s <= GetPassengerSeats(); ++s) { if (GetPassenger(s) == Who) { return s; } }
	return 0;
}

// ----------------------------------------------------------------------
// Le armi leggere: raffica (Seguaci), luce che buca (Fedeli), acido che scioglie (Fnord)
// ----------------------------------------------------------------------
void AEyeVehicle::LandShot(const FVector& From, const FVector& InDir, float Radius, float Damage, AActor* Who, float Spread)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const int32 F = Fz();
	const FVector Dir = Spread > 0.f ? FMath::VRandCone(InDir, FMath::DegreesToRadians(Spread)) : InDir;
	const float Far = 20000.f, D = GunshipRay(From, Dir, Far, F);
	const FVector End = From + Dir * D;
	const uint8 Hit = EyeImpact::VehicleHit(F, EyeImpact::Heavy);
	EyeImpact::FScope Blow(Hit, EyeImpact::VehicleForce(Hit, 70.f), Dir);
	const FLinearColor C = EyeConquest::SideColor(F);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(From, End, C, F == 0 ? 45000.f : (F == 1 ? 90000.f : 16000.f), F == 0 ? 6.f : 11.f);
		FX->Flash(From, C, F == 0 ? 10.f : 16.f, 800.f, 0.06f);
		if (D < Far - 50.f) { FX->Sparks(End, -Dir, F == 0 ? 5 : 10, C, 700.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::VehicleShot(TEXT("vei_mitragliera"), F), From, 0.6f, FMath::FRandRange(0.95f, 1.05f), 14000.f); }
	if (D < Far - 50.f && Radius > 0.f) { W->Detonate(End, Radius, Damage, Who ? Who : this); }
}

void AEyeVehicle::LightFire(const FVector& Dir, AActor* Who)
{
	if (Reload > 0.f) { return; }
	const int32 F = Fz();
	if (Robot.Parts.IsValidIndex(GunPartIdx) && Robot.Parts[GunPartIdx].bGone)
	{
		if (AEyeSurvivor* P = Cast<AEyeSurvivor>(Who)) { P->ShowMessage(TEXT("L'ARMA DEL MEZZO E' SALTATA"), 1.5f, true); }
		Reload = 1.f;
		return;
	}
	static const float Gap[3] = { 0.13f, 0.3f, 0.42f }, Rad[3] = { 80.f, 115.f, 165.f }, Dmg[3] = { 42.f, 85.f, 105.f };
	Reload = Gap[F];
	GunBite = 1.f;
	ShotAt[0] = GetWorld()->GetTimeSeconds();
	++Net.Shots;
	SeenShots = Net.Shots;
	GunBarrel = !GunBarrel;
	const FVector Side = GunJoint ? GunJoint->GetRightVector() * (F == 0 ? (GunBarrel ? 9.f : -9.f) : 0.f) : FVector::ZeroVector;
	// la raffica scoppia un colpo su due: in rete viaggiano le esplosioni
	LandShot(LandMuzzle() + Side, Dir, F == 0 && GunBarrel ? 0.f : Rad[F], F == 0 ? Dmg[F] * 2.f : Dmg[F], Who, F == 0 ? 0.7f : 0.f);
}

/** Le postazioni dei pesanti: chi ci siede spara da li'; quelle vuote sparano da sole al nemico piu' vicino. */
void AEyeVehicle::SideFire(int32 S, const FVector& Dir, AActor* Who)
{
	const int32 I = bBig || Fz() == 2 ? S - 1 : (S == 2 ? 0 : 2);
	if (!Stations.IsValidIndex(I) || Stations[I].Wait > 0.f || !Stations[I].Pivot || (Robot.Parts.IsValidIndex(Stations[I].Part) && Robot.Parts[Stations[I].Part].bGone)) { return; }
	Stations[I].Wait = 0.8f;
	ShotAt[1] = GetWorld()->GetTimeSeconds();
	LandShot(Stations[I].Pivot->GetComponentTransform().TransformPosition(Stations[I].Muzzle), Dir, 170.f, 110.f, Who, 0.f);
}

void AEyeVehicle::TickStations(float Dt)
{
	if (Stations.Num() == 0) { return; }
	const bool bOn = (HasDriver() || bArmy) && !bWrecked;
	for (int32 i = 0; i < Stations.Num(); ++i)
	{
		FStation& X = Stations[i];
		if (!X.Pivot) { continue; }
		X.Wait = FMath::Max(0.f, X.Wait - Dt);
		const int32 Seat2 = bBig ? i + 1 : Fz() == 2 ? i + 1 : (i == 0 ? 2 : (i == 2 ? 3 : 0));
		const AEyeSurvivor* Man = Seat2 >= (bBig ? 1 : 2) ? GetPassenger(Seat2) : nullptr;
		const FVector At = X.Pivot->GetComponentLocation();
		if (Man) { X.Yaw = Man->GetAnyView().Yaw; }
		else if (bOn)
		{
			X.Think -= Dt;
			if (X.Think <= 0.f)
			{
				X.Think = 0.5f + 0.07f * i;
				X.Prey = nullptr;
				float Best = bBig ? 9000.f : 4200.f;
				const AEyeSurvivor* Drv = Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get();
				const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
				{
					if (It->IsDead() || (Drv ? !It->IsHostileTo(Drv) : !IsArmyEnemyOf(It->GetTeam(), It->IsHostile()))) { continue; }
					const float D = FVector::Dist(It->GetCenter(), At);
					if (D < Best && (!W || W->LineOfSight(At + FVector(0.f, 0.f, 40.f), It->GetCenter()))) { Best = D; X.Prey = *It; }
				}
			}
			if (AEyeTerraEnemy* E = X.Prey.Get())
			{
				const FVector Mz = X.Pivot->GetComponentTransform().TransformPosition(X.Muzzle), To = E->GetCenter() - Mz;
				X.Yaw = To.Rotation().Yaw;
				if (X.Wait <= 0.f && !E->IsDead() && IsSimulating() && !(Robot.Parts.IsValidIndex(X.Part) && Robot.Parts[X.Part].bGone))
				{
					X.Wait = FMath::FRandRange(1.1f, 1.7f);
					ShotAt[1] = GetWorld()->GetTimeSeconds();
					LandShot(Mz, To.GetSafeNormal(), 110.f, 45.f, Driver.IsValid() ? (AActor*)Driver.Get() : (AActor*)this, 1.4f);
				}
			}
		}
		if (!X.bStill)
		{
			const FRotator Cur = X.Pivot->GetComponentRotation();
			X.Pivot->SetWorldRotation(FRotator(Cur.Pitch, FMath::FixedTurn((float)Cur.Yaw, X.Yaw, 150.f * Dt), 0.f));
		}
	}
}

// ----------------------------------------------------------------------
// Vagoni e anelli sono solidi come il muso: colpi e persone
// ----------------------------------------------------------------------
int32 AEyeVehicle::SolidBoxes(FTransform Out[5], FVector OutHalf[5]) const
{
	int32 N = 0;
	for (const TObjectPtr<USceneComponent>& C : Tail)
	{
		if (!C || N >= 5 || CarGone(C)) { continue; }
		Out[N] = FTransform(FRotator(0.f, C->GetComponentRotation().Yaw, 0.f), C->GetComponentLocation());
		OutHalf[N++] = Fz() == 0 ? FVector(170.f, 150.f, 205.f) : FVector(62.f, 95.f, 185.f);
	}
	return N;
}

// ----------------------------------------------------------------------
// LA SAGOMA dei mezzi di terra (HUD, Terra/EyeVehicleHud.cpp): ognuno la sua forma, vista dall'alto
// ----------------------------------------------------------------------
void AEyeVehicle::FillLand(FEyeRideInfo& I) const
{
	const float Now = GetWorld()->GetTimeSeconds();
	auto Glow = [Now](float At, float Len) { return FMath::Clamp(1.f - (Now - At) / Len, 0.f, 1.f); };
	const float Main = Glow(ShotAt[0], 0.3f), Sec = Glow(ShotAt[1], 0.35f);
	const float Zf = GetZone(ZFront), Zb = GetZone(ZBack), Zl = GetZone(ZLeft), Zr = GetZone(ZRight), Zt = GetZone(ZTop);
	const int32 F = Fz();
	const bool bTank = Kind == EEyeVehicleKind::Tank;
	auto Gone = [this](int32 k) { return Robot.Parts.IsValidIndex(k) && Robot.Parts[k].bGone; };
	auto Hurt = [this](int32 k) { return Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f; };
	const float GunYaw = GunJoint ? (float)GunJoint->GetRelativeRotation().Yaw : TurretYaw;
	auto Legs = [&](float X, float Y0, float Y1, float Reach)
	{
		const int32 Per = FMath::Max(1, Strides.Num() / 2);
		int32 N[2] = { 0, 0 };
		for (const FStride& Z : Strides)
		{
			const int32 s = Z.bLeft ? 0 : 1; const float Sg = Z.bLeft ? -1.f : 1.f, Y = FMath::Lerp(Y0, Y1, Per > 1 ? N[s]++ / float(Per - 1) : 0.f);
			I.Rect(FMath::Min(Sg * X, Sg * Reach), Y - 0.022f, FMath::Max(Sg * X, Sg * Reach), Y + 0.022f, Hurt(Z.Part), Sg * (F == 1 ? 0.f : 14.f), FVector2D(Sg * X, Y)).bGone = Gone(Z.Part);
		}
	};
	if (!bTank && F == 0)
	{
		I.Rect(-0.22f, -0.95f, 0.02f, 0.95f, Zf).bPlain = false;
		I.Rect(-0.3f, -0.25f, -0.24f, 0.45f, Zl); I.Rect(0.04f, -0.25f, 0.1f, 0.45f, Zb);
		I.Poly({ FVector2D(0.3f, -0.7f), FVector2D(0.42f, -0.35f), FVector2D(0.42f, 0.5f), FVector2D(0.18f, 0.5f), FVector2D(0.18f, -0.35f) }, Zr);
		FEyeRidePart& G = I.Rect(0.26f, -0.85f, 0.34f, -0.15f, Hurt(GunPartIdx), GunYaw, FVector2D(0.3f, -0.15f)); G.bWeapon = true; G.Fire = Main; G.bGone = Gone(GunPartIdx);
	}
	else if (!bTank && F == 1)
	{
		I.Poly({ FVector2D(-0.4f, -0.8f), FVector2D(0.16f, -0.95f), FVector2D(0.16f, -0.3f), FVector2D(-0.4f, -0.3f) }, Zf);
		I.Rect(-0.4f, -0.27f, -0.02f, 0.5f, Zl); I.Rect(0.02f, -0.27f, 0.4f, 0.5f, Zr);
		I.Poly({ FVector2D(-0.34f, 0.55f), FVector2D(0.34f, 0.55f), FVector2D(0.26f, 0.72f), FVector2D(-0.26f, 0.72f) }, FMath::Max(Zb, Hurt(1))).bGone = Gone(1);
		I.Poly({ FVector2D(0.24f, -0.98f), FVector2D(0.42f, -0.85f), FVector2D(0.38f, -0.6f), FVector2D(0.24f, -0.66f) }, Hurt(2)).bGone = Gone(2);
		FEyeRidePart& G = I.Disc(-0.12f, -0.72f, 0.12f, Hurt(GunPartIdx)); G.bWeapon = true; G.Fire = Main; G.bGone = Gone(GunPartIdx);
	}
	else if (!bTank)
	{
		Legs(0.3f, -0.4f, 0.4f, 0.72f);
		I.Poly({ FVector2D(-0.3f, -0.3f), FVector2D(-0.18f, -0.58f), FVector2D(0.18f, -0.58f), FVector2D(0.3f, -0.3f) }, Zf);
		for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; I.Poly({ FVector2D(Sg * 0.02f, -0.26f), FVector2D(Sg * 0.3f, -0.26f), FVector2D(Sg * 0.3f, 0.4f), FVector2D(Sg * 0.12f, 0.85f), FVector2D(Sg * 0.02f, 0.85f) }, FMath::Max(Hurt(Lids[s]), s == 0 ? Zl : Zr), Sg * -12.f * LidOpen, FVector2D(0.f, -0.26f)).bGone = Gone(Lids[s]); }
		FEyeRidePart& G = I.Poly({ FVector2D(-0.12f, -0.62f), FVector2D(-0.09f, -0.9f), FVector2D(0.09f, -0.9f), FVector2D(0.12f, -0.62f) }, Hurt(GunPartIdx), GunYaw, FVector2D(0.f, -0.6f)); G.bWeapon = true; G.Fire = Main; G.bGone = Gone(GunPartIdx);
	}
	else if (F == 0)
	{
		I.Poly({ FVector2D(0.f, -1.1f), FVector2D(0.16f, -0.78f), FVector2D(-0.16f, -0.78f) }, Hurt(WheelPart)).bGone = Gone(WheelPart);
		I.Rect(-0.24f, -0.75f, 0.24f, -0.45f, Zf); I.Rect(-0.24f, -0.42f, -0.01f, -0.12f, Zl); I.Rect(0.01f, -0.42f, 0.24f, -0.12f, Zr);
		FEyeRidePart& G = I.Rect(-0.05f, -0.68f, 0.05f, -0.25f, Zt, TurretYaw, FVector2D(0.f, -0.27f)); G.bWeapon = true; G.Fire = Main;
		for (int32 c = 0; c < 2; ++c)
		{
			const float Y = -0.06f + c * 0.56f;
			I.Rect(-0.22f, Y, 0.22f, Y + 0.5f, FMath::Max(Zb, Hurt(3 + c * 3))).bGone = Gone(3 + c * 3);
			for (int32 k = 0; k < 2; ++k) { const int32 St = c * 2 + k; if (Stations.IsValidIndex(St)) { FEyeRidePart& D = I.Disc(0.f, Y + 0.13f + k * 0.24f, 0.09f, Hurt(Stations[St].Part)); D.bWeapon = true; D.bGone = Gone(Stations[St].Part); D.Fire = Sec; } }
		}
	}
	else if (F == 1)
	{
		Legs(0.34f, -0.6f, 0.6f, 0.7f);
		I.Rect(-0.32f, -0.72f, 0.32f, -0.25f, Zf); I.Rect(-0.32f, -0.22f, -0.01f, 0.45f, Zl); I.Rect(0.01f, -0.22f, 0.32f, 0.45f, Zr); I.Rect(-0.32f, 0.48f, 0.32f, 0.78f, Zb);
		FEyeRidePart& G = I.Disc(0.f, -0.84f, 0.14f, Hurt(GunPartIdx)); G.bWeapon = true; G.Fire = Main; G.bGone = Gone(GunPartIdx);
		for (int32 k = 0; k < Stations.Num(); ++k) { FEyeRidePart& D = I.Disc(k % 2 ? 0.27f : -0.27f, k < 2 ? -0.62f : 0.66f, 0.08f, Hurt(Stations[k].Part)); D.bWeapon = true; D.bGone = Gone(Stations[k].Part); D.Fire = Sec; }
	}
	else
	{
		Legs(0.18f, -0.62f, 0.8f, 0.46f);
		FEyeRidePart& G = I.Poly({ FVector2D(-0.18f, -0.72f), FVector2D(-0.12f, -1.f), FVector2D(0.12f, -1.f), FVector2D(0.18f, -0.72f) }, FMath::Max(Zf, Hurt(GunPartIdx)), GunYaw, FVector2D(0.f, -0.7f)); G.bWeapon = true; G.Fire = Main; G.bGone = Gone(GunPartIdx);
		for (int32 k = 0; k < 5; ++k) { const float Y = -0.55f + k * 0.32f; I.Disc(0.f, Y, 0.17f, k < 2 ? FMath::Max(Zl, Zr) : (k < 4 ? Zt : Zb), 8); }
	}
	I.Gun(GLandGun[bTank ? 1 : 0][F], TEXT("CLIC"), 1.f - (bTank ? GetReload01() : FMath::Clamp(Reload / 0.45f, 0.f, 1.f)), Main, Gone(GunPartIdx));
	if (bTank) { I.Gun(GSideGun[F], TEXT("DA SOLE"), 1.f, Sec); }
	I.Color = EyeConquest::SideColor(F);
}

// ----------------------------------------------------------------------
// LA SAGOMA dei volanti leggeri: rotore e seghe, trono con le ali, libellula
// ----------------------------------------------------------------------
void AEyeVehicle::FillAir(FEyeRideInfo& I) const
{
	const float Now = GetWorld()->GetTimeSeconds();
	const float Main = FMath::Clamp(1.f - (Now - ShotAt[0]) / 0.3f, 0.f, 1.f), Sec = FMath::Clamp(1.f - (Now - ShotAt[1]) / 0.35f, 0.f, 1.f);
	const float Zf = GetZone(ZFront), Zb = GetZone(ZBack), Zl = GetZone(ZLeft), Zr = GetZone(ZRight), Zt = GetZone(ZTop);
	const int32 F = Fz();
	auto Hurt = [this](int32 k) { return Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f; };
	if (F == 0)
	{
		for (int32 k = 0; k < 4; ++k) { I.Rect(-0.03f, -0.95f, 0.03f, -0.12f, Hurt(4), 90.f * k + FMath::Fmod(Now * 420.f, 360.f), FVector2D(0.f, -0.05f)).bGone = !GunPart(4); }
		I.Poly({ FVector2D(-0.1f, -0.78f), FVector2D(0.1f, -0.78f), FVector2D(0.19f, -0.5f), FVector2D(0.19f, -0.12f), FVector2D(-0.19f, -0.12f), FVector2D(-0.19f, -0.5f) }, Zf);
		I.Poly({ FVector2D(-0.19f, -0.09f), FVector2D(-0.01f, -0.09f), FVector2D(-0.01f, 0.32f), FVector2D(-0.13f, 0.32f) }, Zl);
		I.Poly({ FVector2D(0.01f, -0.09f), FVector2D(0.19f, -0.09f), FVector2D(0.13f, 0.32f), FVector2D(0.01f, 0.32f) }, Zr);
		I.Rect(-0.05f, 0.35f, 0.05f, 0.88f, Zb);
		I.Rect(-0.2f, 0.84f, 0.2f, 0.9f, Hurt(5)).bGone = !GunPart(5);
		for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; FEyeRidePart& G = I.Rect(Sg * 0.34f - 0.045f, -0.66f, Sg * 0.34f + 0.045f, -0.16f, Hurt(2 + s)); G.bWeapon = true; G.bGone = !GunPart(2 + s); G.Fire = FMath::Max(Main * (GunBarrel == (s == 1) ? 1.f : 0.3f), Sec); }
		FEyeRidePart& Saw = I.Disc(0.f, -0.88f, 0.1f, Hurt(1)); Saw.bWeapon = true; Saw.bGone = !GunPart(1);
	}
	else if (F == 1)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sg = s == 0 ? -1.f : 1.f;
			I.Poly({ FVector2D(Sg * 0.24f, -0.1f), FVector2D(Sg * 0.62f, -0.34f), FVector2D(Sg * 1.02f, -0.12f), FVector2D(Sg * 0.7f, 0.12f), FVector2D(Sg * 0.24f, 0.16f) }, Hurt(4 + s)).bGone = !GunPart(4 + s);
			I.Poly({ FVector2D(Sg * 0.22f, 0.2f), FVector2D(Sg * 0.62f, 0.3f), FVector2D(Sg * 0.5f, 0.6f), FVector2D(Sg * 0.2f, 0.36f) }, Hurt(6 + s)).bGone = !GunPart(6 + s);
			FEyeRidePart& G = I.Rect(Sg * 0.4f - 0.03f, -0.98f, Sg * 0.4f + 0.03f, -0.4f, Hurt(2 + s)); G.bWeapon = true; G.bGone = !GunPart(2 + s); G.Fire = Main;
		}
		I.Rect(-0.2f, -0.5f, 0.2f, -0.18f, Zf); I.Rect(-0.2f, -0.15f, -0.01f, 0.2f, Zl); I.Rect(0.01f, -0.15f, 0.2f, 0.2f, Zr); I.Rect(-0.22f, 0.23f, 0.22f, 0.36f, FMath::Max(Zb, Zt));
		FEyeRidePart& H = I.Disc(0.f, 0.56f, 0.17f, Hurt(1)); H.bWeapon = true; H.bGone = !GunPart(1); H.Fire = Sec;
	}
	else
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sg = s == 0 ? -1.f : 1.f;
			I.Poly({ FVector2D(Sg * 0.14f, -0.42f), FVector2D(Sg * 0.6f, -0.62f), FVector2D(Sg * 1.0f, -0.6f), FVector2D(Sg * 0.95f, -0.45f), FVector2D(Sg * 0.14f, -0.3f) }, Hurt(4 + s)).bGone = !GunPart(4 + s);
			I.Poly({ FVector2D(Sg * 0.14f, -0.24f), FVector2D(Sg * 0.92f, -0.28f), FVector2D(Sg * 0.88f, -0.08f), FVector2D(Sg * 0.5f, -0.04f), FVector2D(Sg * 0.14f, -0.14f) }, Hurt(6 + s)).bGone = !GunPart(6 + s);
		}
		I.Rect(-0.13f, -0.55f, 0.13f, -0.32f, Zf); I.Rect(-0.13f, -0.29f, -0.01f, -0.02f, Zl); I.Rect(0.01f, -0.29f, 0.13f, -0.02f, Zr);
		I.Rect(-0.055f, 0.01f, 0.055f, 0.38f, Zt); I.Rect(-0.045f, 0.41f, 0.045f, 0.8f, Zb);
		FEyeRidePart& G = I.Disc(0.f, -0.74f, 0.17f, Hurt(1)); G.bWeapon = true; G.bGone = !GunPart(1); G.Fire = Main;
		FEyeRidePart& T = I.Poly({ FVector2D(-0.07f, 0.83f), FVector2D(0.07f, 0.83f), FVector2D(0.f, 1.05f) }, Hurt(2)); T.bWeapon = true; T.bGone = !GunPart(2); T.Fire = Sec;
	}
	I.Alt = GetAltitude() / 100.f;
	I.Gun(AirGunName(false), TEXT("CLIC"), 1.f, Main, AirGun(false, false) < 0);
	I.Gun(AirGunName(true), TEXT("DESTRO"), 1.f - RocketT / 0.45f, Sec, AirGun(true, false) < 0);
	I.Color = EyeConquest::SideColor(F);
}

// ----------------------------------------------------------------------
// LA SAGOMA dei mezzi di mare: ognuno la sua
// ----------------------------------------------------------------------
void AEyeVehicle::FillSea(FEyeRideInfo& I) const
{
	const float Now = GetWorld()->GetTimeSeconds();
	const float Main = FMath::Clamp(1.f - (Now - ShotAt[0]) / 0.3f, 0.f, 1.f), Sec = FMath::Clamp(1.f - (Now - ShotAt[1]) / 0.45f, 0.f, 1.f);
	const float Zf = GetZone(ZFront), Zb = GetZone(ZBack), Zl = GetZone(ZLeft), Zr = GetZone(ZRight), Zt = GetZone(ZTop);
	const int32 F = Fz();
	auto Set = [&](FEyeRidePart& P, int32 k, float Fire = -1.f) { P.Hurt = Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f; P.bGone = !GunPart(k); if (Fire >= 0.f) { P.bWeapon = true; P.Fire = Fire; } };
	const bool bGunOut = !GunPart(SeaPart(ESeaPart::GunA)) && !GunPart(SeaPart(ESeaPart::GunB));
	if (IsBoat())
	{
		if (F == 0)
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; for (int32 k = 0; k < 2; ++k) { const float Y = k == 0 ? 0.42f : -0.3f; Set(I.Poly({ FVector2D(Sg * 0.24f, Y - 0.05f), FVector2D(Sg * 0.6f, Y + 0.03f), FVector2D(Sg * 0.6f, Y + 0.09f), FVector2D(Sg * 0.24f, Y + 0.06f) }, 0.f), 3 + s + k * 2); } }
			Set(I.Poly({ FVector2D(-0.05f, -0.62f), FVector2D(-0.03f, -1.1f), FVector2D(0.03f, -1.1f), FVector2D(0.05f, -0.62f) }, 0.f), 2);
			I.Poly({ FVector2D(-0.07f, -0.6f), FVector2D(0.07f, -0.6f), FVector2D(0.2f, -0.3f), FVector2D(-0.2f, -0.3f) }, Zf);
			I.Rect(-0.21f, -0.27f, -0.01f, 0.42f, Zl); I.Rect(0.01f, -0.27f, 0.21f, 0.42f, Zr); I.Rect(-0.19f, 0.45f, 0.19f, 0.76f, Zb);
			Set(I.Rect(-0.17f, 0.8f, 0.17f, 0.87f, 0.f), 7);
			Set(I.Rect(-0.05f, -0.56f, 0.05f, -0.12f, 0.f, TurretYaw, FVector2D(0.f, -0.15f)), 1, Main);
		}
		else if (F == 1)
		{
			static const int32 Fin[4] = { 5, 1, 2, 4 };
			for (int32 k = 0; k < 4; ++k) { const float X = -0.3f + k * 0.2f, L = 1.02f - FMath::Abs(k - 1.2f) * 0.08f; Set(I.Rect(X - 0.075f, -L, X + 0.075f, -0.3f, 0.f, (k - 1.5f) * 6.f, FVector2D(X, -0.3f)), Fin[k], k == 1 || k == 2 ? (GunBarrel == (k == 2) ? Main : 0.f) : -1.f); }
			Set(I.Rect(0.4f, -0.5f, 0.54f, 0.1f, 0.f, 42.f, FVector2D(0.46f, 0.1f)), 3);
			I.Rect(-0.38f, -0.27f, 0.38f, -0.02f, Zf); I.Rect(-0.38f, 0.01f, -0.01f, 0.36f, Zl); I.Rect(0.01f, 0.01f, 0.38f, 0.36f, Zr); I.Poly({ FVector2D(-0.3f, 0.39f), FVector2D(0.3f, 0.39f), FVector2D(0.22f, 0.8f), FVector2D(-0.22f, 0.8f) }, Zb);
		}
		else
		{
			static const int32 Lg[3][2] = { { 5, 6 }, { 7, 2 }, { 3, 4 } };
			for (int32 k = 0; k < 3; ++k) { for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f, Y = -0.2f + k * 0.2f, D = (k - 1) * 0.5f; Set(I.Poly({ FVector2D(Sg * 0.12f, Y - 0.03f), FVector2D(Sg * 0.5f, Y + D * 0.5f - 0.03f), FVector2D(Sg * 0.95f, Y + D), FVector2D(Sg * 0.5f, Y + D * 0.5f + 0.04f), FVector2D(Sg * 0.12f, Y + 0.03f) }, 0.f), Lg[k][s]); } }
			I.Poly({ FVector2D(-0.1f, -0.42f), FVector2D(0.1f, -0.42f), FVector2D(0.12f, -0.1f), FVector2D(-0.12f, -0.1f) }, Zf); I.Rect(-0.12f, -0.07f, -0.01f, 0.32f, Zl); I.Rect(0.01f, -0.07f, 0.12f, 0.32f, Zr); I.Poly({ FVector2D(-0.1f, 0.35f), FVector2D(0.1f, 0.35f), FVector2D(0.f, 0.95f) }, Zb);
			Set(I.Disc(0.f, -0.56f, 0.11f, 0.f), 1, Main);
		}
		if (bGrounded) { I.Status = TEXT("INCAGLIATA"); }
	}
	else
	{
		if (F == 0)
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? 1.f : -1.f; Set(I.Poly({ FVector2D(Sg * 0.5f, -0.1f), FVector2D(Sg * 0.72f, -0.3f), FVector2D(Sg * 0.66f, -0.85f), FVector2D(Sg * 0.5f, -0.8f), FVector2D(Sg * 0.5f, -0.35f) }, 0.f), 2 + s, RocketSide == (s == 0) ? FMath::Max(Main, Sec) : 0.f); }
			I.Poly({ FVector2D(-0.32f, -0.44f), FVector2D(0.32f, -0.44f), FVector2D(0.47f, -0.12f), FVector2D(-0.47f, -0.12f) }, Zf); I.Rect(-0.47f, -0.09f, -0.01f, 0.22f, Zl); I.Rect(0.01f, -0.09f, 0.47f, 0.22f, Zr); I.Poly({ FVector2D(-0.44f, 0.25f), FVector2D(0.44f, 0.25f), FVector2D(0.2f, 0.56f), FVector2D(-0.2f, 0.56f) }, Zb);
			Set(I.Rect(-0.2f, 0.66f, 0.2f, 0.74f, 0.f), 1); I.Disc(0.f, 0.05f, 0.14f, Zt);
		}
		else if (F == 1)
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Poly({ FVector2D(Sg * 0.16f, -0.45f), FVector2D(Sg * 1.05f, -0.05f), FVector2D(Sg * 0.95f, 0.12f), FVector2D(Sg * 0.16f, 0.25f) }, 0.f), 2 + s); FEyeRidePart& H = I.Rect(Sg * 0.12f - 0.035f, -0.86f, Sg * 0.12f + 0.035f, -0.6f, Zf); H.bWeapon = true; H.Fire = RocketSide == (s == 1) ? FMath::Max(Main, Sec) : 0.f; }
			I.Rect(-0.14f, -0.57f, 0.14f, -0.22f, FMath::Max(Zf, Zt)); I.Rect(-0.14f, -0.19f, 0.14f, 0.2f, FMath::Max(Zl, Zr)); I.Poly({ FVector2D(-0.12f, 0.23f), FVector2D(0.12f, 0.23f), FVector2D(0.04f, 0.5f), FVector2D(-0.04f, 0.5f) }, Zb); Set(I.Rect(-0.025f, 0.53f, 0.025f, 1.05f, 0.f), 1);
		}
		else
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Poly({ FVector2D(Sg * 0.37f, 0.02f), FVector2D(Sg * 0.75f, 0.2f), FVector2D(Sg * 0.66f, 0.36f), FVector2D(Sg * 0.36f, 0.22f) }, 0.f), 4 + s); }
			Set(I.Poly({ FVector2D(-0.36f, -0.42f), FVector2D(-0.24f, -0.72f), FVector2D(0.24f, -0.72f), FVector2D(0.36f, -0.42f) }, 0.f), 2, FMath::Max(Main, Sec));
			I.Poly({ FVector2D(-0.36f, -0.39f), FVector2D(0.36f, -0.39f), FVector2D(0.38f, -0.1f), FVector2D(-0.38f, -0.1f) }, Zf); I.Rect(-0.38f, -0.07f, -0.01f, 0.24f, Zl); I.Rect(0.01f, -0.07f, 0.38f, 0.24f, Zr); I.Poly({ FVector2D(-0.34f, 0.27f), FVector2D(0.34f, 0.27f), FVector2D(0.12f, 0.6f), FVector2D(-0.12f, 0.6f) }, Zb);
			Set(I.Poly({ FVector2D(-0.06f, 0.63f), FVector2D(0.06f, 0.63f), FVector2D(0.2f, 1.f), FVector2D(-0.2f, 1.f) }, 0.f), 1); Set(I.Disc(0.f, -0.92f, 0.07f, 0.f), 3);
		}
		I.Alt = GetDepth() / 100.f;
		I.Status = GetDepth() > 60.f ? TEXT("PROFONDITA'") : TEXT("IN SUPERFICIE");
	}
	I.Gun(SeaGunName(false), TEXT("CLIC"), IsSub() ? 1.f - Reload / 1.1f : 1.f, Main, bGunOut);
	I.Gun(SeaGunName(true), TEXT("DESTRO"), 1.f - RocketT / (IsSub() ? 5.f : 1.5f), Sec, IsSub() && bGunOut);
	I.Color = EyeConquest::SideColor(F);
}
