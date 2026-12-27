// EYE IN THE SKY - (Claude di Simo) I MEZZI PESANTI di cielo e di mare (Tools/mezzi_aria_blender.py e mezzi_mare_blender.py, misure di monta()):
//  - cielo: LA FONDERIA VOLANTE, LA BASILICA CELESTE, LA REGINA VOLANTE. Volano come i leggeri ma piano; clic l'arma grossa, tasto
//    destro una SALVA sul punto mirato; le postazioni sparano da sole, o le usano i passeggeri. PORTANO i mezzi di terra della loro
//    fazione: quando decollano prendono a bordo quelli li' accanto (con chi c'e' dentro), quando si posano li rimettono in campo
//    insieme a una squadra di soldati.
//  - mare: LA BALENIERA, L'ARCA DALLE CENTO MANI, IL GRANCHIO NIDO (che cammina anche sul fondo basso e sulla spiaggia).
// Sono Gunship e Boat col segno bBig: rete, vita, posti e guida restano quelli di EyeVehicleGunship.cpp e EyeVehicleBoat.cpp.
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVehicleHud.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	struct FBigSpec { float Len, Wid, Top, Low, Speed, Life, CamUp, CamBack; FVector Eye, Eye3; const TCHAR* Name; const TCHAR* Gun; const TCHAR* Salvo; };
	const FBigSpec BigAir[3] = {
		{ 1050.f, 450.f, 620.f, 0.f, 2700.f, 9000.f, 900.f, 3500.f, FVector(1185.f, 0.f, 590.f), FVector(-500.f, 0.f, 760.f), TEXT("LA FONDERIA VOLANTE"), TEXT("TORRI DI PRUA"), TEXT("COLATA DI BOMBE") },
		{ 880.f, 340.f, 1150.f, 0.f, 2400.f, 9500.f, 1200.f, 3900.f, FVector(960.f, 0.f, 560.f), FVector(-300.f, 0.f, 960.f), TEXT("LA BASILICA CELESTE"), TEXT("RAGGIO DEL ROSONE"), TEXT("PIOGGIA DI LUCE") },
		{ 900.f, 280.f, 800.f, 0.f, 3000.f, 8500.f, 850.f, 3400.f, FVector(700.f, 0.f, 800.f), FVector(100.f, 0.f, 960.f), TEXT("LA REGINA VOLANTE"), TEXT("BAVA D'ACIDO"), TEXT("GRANDINE DI UOVA") } };
	const FBigSpec BigSea[3] = {
		{ 1600.f, 460.f, 720.f, -230.f, 1500.f, 9000.f, 1000.f, 4200.f, FVector(1240.f, 0.f, 590.f), FVector(-560.f, 0.f, 620.f), TEXT("LA BALENIERA"), TEXT("ARPIONE DI PRUA"), TEXT("BARILI INCENDIARI") },
		{ 1550.f, 370.f, 900.f, -210.f, 1450.f, 9500.f, 1250.f, 4400.f, FVector(1410.f, 0.f, 860.f), FVector(-300.f, 0.f, 900.f), TEXT("L'ARCA DALLE CENTO MANI"), TEXT("SPECCHIO DELLA VELA"), TEXT("SALMO DI FUOCO") },
		{ 820.f, 760.f, 450.f, -336.f, 1250.f, 10000.f, 800.f, 3500.f, FVector(760.f, 0.f, 330.f), FVector(-100.f, 0.f, 560.f), TEXT("IL GRANCHIO NIDO"), TEXT("SPUTO DELLE CHELE"), TEXT("SCHIUSA DEI NIDI") } };
	constexpr float CrabUp = -336.f, QueenUp = 142.f;
}

#define BIG_SPEC (IsNaval() ? BigSea : BigAir)[Fz()]

const TCHAR* AEyeVehicle::BigName() const { return BIG_SPEC.Name; }
const TCHAR* AEyeVehicle::BigGunName(bool bSecond) const { return bSecond ? BIG_SPEC.Salvo : BIG_SPEC.Gun; }
float AEyeVehicle::BigTop() const { return BIG_SPEC.Top; }
float AEyeVehicle::BigLow() const { return BIG_SPEC.Low; }
FVector AEyeVehicle::BigChase(const FRotator& View) const { return ChaseFrom(BIG_SPEC.CamUp, BIG_SPEC.CamBack, 0.f, View); }

/** Gli occhi: 0 chi guida, 1 e 2 alle postazioni (dietro l'arma), 3 un posto in alto. */
FVector AEyeVehicle::BigEye(int32 S) const
{
	if (S == 0) { return BIG_SPEC.Eye; }
	if (Stations.IsValidIndex(S - 1) && Stations[S - 1].Pivot)
	{
		const USceneComponent* C = Stations[S - 1].Pivot;
		return C->GetRelativeLocation() + (Stations[S - 1].bStill ? FVector(0.f, 0.f, Stations[S - 1].Muzzle.Z + 70.f) : FRotator(0.f, C->GetRelativeRotation().Yaw, 0.f).RotateVector(FVector(-70.f, 0.f, 185.f)));
	}
	return BIG_SPEC.Eye3;
}

// L'ordine dei pezzi conta: 4 e 5 (cielo) o 3 e 4 (mare) reggono la corsa; le armi le dice BigPart.
int32 AEyeVehicle::BigPart(bool bSecond, bool bOther) const
{
	static const int32 Air[3][2][2] = { { { 2, 3 }, { 0, 0 } }, { { 1, 1 }, { 2, 3 } }, { { 1, 1 }, { 2, 2 } } };
	static const int32 Sea[3][2][2] = { { { 1, 1 }, { 0, 0 } }, { { 1, 1 }, { 2, 2 } }, { { 1, 2 }, { 0, 0 } } };
	const int32* P = (IsNaval() ? Sea : Air)[Fz()][bSecond ? 1 : 0];
	if (GunPart(P[bOther ? 1 : 0])) { return P[bOther ? 1 : 0]; }
	return GunPart(P[bOther ? 0 : 1]) ? P[bOther ? 0 : 1] : -1;
}

FVector AEyeVehicle::BigMuzzle(bool bSecond, int32 Part) const
{
	const FTransform X = Body ? Body->GetComponentTransform() : GetActorTransform();
	const int32 F = Fz();
	FVector L;
	if (!IsNaval())
	{
		if (F == 0) { L = bSecond ? FVector(200.f, 0.f, 40.f) : FVector(1190.f, Part == 3 ? 380.f : -380.f, 640.f); }
		else if (F == 1) { L = bSecond ? FVector(Part == 2 ? 250.f : -480.f, 0.f, 180.f) : FVector(930.f, 0.f, 760.f); }
		else { L = bSecond ? FVector(-900.f, 0.f, 300.f) : FVector(1010.f, 0.f, 500.f); }
	}
	else if (F == 0) { L = bSecond ? FVector(200.f, 0.f, 420.f) : FVector(1150.f, 0.f, 470.f); }
	else if (F == 1) { L = bSecond ? FVector(-960.f, 0.f, 1100.f) : FVector(800.f, 0.f, 1100.f); }
	else { L = bSecond ? FVector(0.f, 0.f, 790.f + CrabUp) : FVector(1250.f, Part == 1 ? 600.f : -600.f, 330.f + CrabUp); }
	return X.TransformPosition(L);
}

void AEyeVehicle::BuildBig()
{
	using EyeRobot::EAnim;
	const FBigSpec& G = BIG_SPEC;
	const int32 F = Fz();
	HalfLen = G.Len; HalfWid = G.Wid; MaxSpeed = G.Speed; Accel = 700.f; StepUp = 150.f; WheelBase = 900.f; MaxHealth = Health = G.Life;
	Seat = G.Eye;
	DoorLocal = FVector(0.f, -HalfWid - 25.f, 130.f);
	Turret = NewObject<USceneComponent>(this);
	Turret->SetupAttachment(Body);
	Turret->SetRelativeLocation(FVector(HalfLen * 0.7f, 0.f, G.Top * 0.6f));
	Turret->RegisterComponent();
	constexpr float Core = 1e9f;
	auto Part = [&](const TCHAR* N, USceneComponent* On, const FVector& At, float HP, bool bLeft = false, EAnim An = EAnim::None, float Sp = 1.f, float Am = 0.f, const FRotator& R = FRotator::ZeroRotator, float Ph = 0.f)
	{
		const int32 K = EyeRobot::Add(Robot, this, On, N, At, R, 1.f, HP, An, Sp, Am, bLeft);
		if (Robot.Parts.IsValidIndex(K)) { Robot.Parts[K].Phase = Ph; }
		return K;
	};
	// una postazione: gira verso chi mira (bStill: sta ferma e spara e basta)
	auto Post = [&](const FVector& At, float InYaw, const FVector& Mz, bool bStill, const TCHAR* Mesh, float HP)
	{
		USceneComponent* C = NewObject<USceneComponent>(this);
		C->SetupAttachment(Body);
		C->SetRelativeLocationAndRotation(At, FRotator(0.f, InYaw, 0.f));
		C->RegisterComponent();
		FStation& X = Stations.AddDefaulted_GetRef();
		X.Pivot = C; X.Muzzle = Mz; X.bStill = bStill; X.Yaw = Yaw + InYaw;
		if (Mesh) { X.Part = Part(Mesh, C, FVector::ZeroVector, HP); }
	};
	const FVector Gun(300.f, 0.f, 62.f);
	if (!IsNaval() && F == 0)
	{
		Part(TEXT("MZ_R4_Scafo"), Body, FVector::ZeroVector, Core);
		Part(TEXT("MZ_R4_Rampa"), Body, FVector(-1010.f, 0.f, 112.f), 30.f, false, EAnim::None, 1.f, 0.f, FRotator(20.f, 0.f, 0.f));
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R4_Torre"), Body, FVector(900.f, 380.f, 575.f), 26.f, s == 0); }
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R4_Rotore"), Body, FVector(560.f, 830.f, 400.f), 30.f, s == 0, EAnim::SpinZ, 9.f); }
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R4_Rotore"), Body, FVector(-760.f, 830.f, 400.f), 30.f, s == 0, EAnim::SpinZ, 9.f); }
		for (const float X : { 560.f, -760.f }) { for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R4_Braccio"), Body, FVector(X, 450.f, 420.f), Core, s == 0); } }
		Post(FVector(250.f, 0.f, 590.f), 0.f, Gun, false, TEXT("MZ_R4_Torre"), 26.f);
		Post(FVector(-1000.f, 0.f, 600.f), 180.f, Gun, false, TEXT("MZ_R4_Torre"), 26.f);
	}
	else if (!IsNaval() && F == 1)
	{
		Part(TEXT("MZ_O4_Navata"), Body, FVector::ZeroVector, Core);
		Part(TEXT("MZ_O4_Rosone"), Body, FVector(850.f, 0.f, 760.f), 30.f, false, EAnim::Spin, 0.35f);
		Part(TEXT("MZ_O4_Faro"), Body, FVector(250.f, 0.f, 300.f), 24.f);
		Part(TEXT("MZ_O4_Faro"), Body, FVector(-480.f, 0.f, 300.f), 24.f);
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_O4_Ala"), Body, FVector(330.f, 300.f, 520.f), 34.f, s == 0, EAnim::Flap, 1.1f, 9.f, FRotator(0.f, 5.7f, 0.f)); }
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_O4_Ala"), Body, FVector(-420.f, 300.f, 520.f), 34.f, s == 0, EAnim::Flap, 1.1f, 9.f, FRotator(0.f, -6.9f, 0.f), 0.9f); }
		Part(TEXT("MZ_O4_Anello"), Body, FVector(-120.f, 0.f, 1130.f), 26.f, false, EAnim::SpinZ, 0.25f);
		int32 Bell[2] = { -1, -1 };
		for (const float X : { 720.f, -760.f }) { for (int32 s = 0; s < 2; ++s) { const int32 K = Part(TEXT("MZ_O4_Campanile"), Body, FVector(X, 330.f, 330.f), 30.f, s == 0); if (X > 0.f) { Bell[s] = K; } } }
		for (int32 s = 0; s < 2; ++s) { Post(FVector(720.f, s == 0 ? -330.f : 330.f, 330.f), 0.f, FVector(0.f, 0.f, 760.f), true, nullptr, 0.f); Stations.Last().Part = Bell[s]; }
	}
	else if (!IsNaval())
	{
		const FVector U(0.f, 0.f, QueenUp);
		Part(TEXT("MZ_V4_Torace"), Body, U, Core);
		Part(TEXT("MZ_V4_Testa"), Body, U + FVector(520.f, 0.f, 420.f), 34.f, false, EAnim::Wave, 0.9f, 4.f);
		Part(TEXT("MZ_V4_Addome"), Body, U + FVector(-200.f, 0.f, 420.f), 60.f, false, EAnim::Wave, 0.7f, 3.f);
		Part(TEXT("MZ_V4_Zampa"), Body, U + FVector(360.f, 180.f, 300.f), 14.f, false, EAnim::Wave, 1.1f, 4.f, FRotator(0.f, -20.f, 0.f));
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V4_Ala"), Body, U + FVector(300.f, 170.f, 560.f), 26.f, s == 0, EAnim::Flap, 24.f, 17.f); }
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V4_AlaDietro"), Body, U + FVector(60.f, 170.f, 550.f), 24.f, s == 0, EAnim::Flap, 22.f, 15.f); }
		Part(TEXT("MZ_V4_Zampa"), Body, U + FVector(360.f, 180.f, 300.f), 14.f, true, EAnim::Wave, 1.1f, 4.f, FRotator(0.f, -20.f, 0.f));
		for (int32 k = 1; k < 3; ++k) { for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V4_Zampa"), Body, U + FVector(360.f - 170.f * k, 180.f, 300.f), 14.f, s == 0, EAnim::Wave, 1.1f + 0.15f * k, 4.f, FRotator(0.f, (k - 1) * 20.f, 0.f)); } }
		for (const float Y : { -190.f, 190.f }) { Post(U + FVector(180.f, Y, 560.f), 0.f, FVector(0.f, 0.f, 90.f), true, nullptr, 0.f); }
	}
	else if (F == 0)
	{
		Part(TEXT("MZ_R6_Scafo"), Body, FVector::ZeroVector, Core);
		Part(TEXT("MZ_R6_Arpione"), Turret, FVector::ZeroVector, 26.f);
		Turret->SetRelativeLocation(FVector(930.f, 0.f, 400.f));
		Part(TEXT("MZ_R5_Ala"), Body, FVector(-1560.f, 60.f, 20.f), 20.f);   // la pinna del timone
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R6_Ruota"), Body, FVector(-500.f, 450.f, 60.f), 34.f, s == 0); }
		Post(FVector(-1120.f, 0.f, 718.f), 0.f, Gun, false, TEXT("MZ_R4_Torre"), 26.f);
		for (int32 s = 0; s < 2; ++s) { Post(FVector(560.f, s == 0 ? -300.f : 300.f, 262.f), s == 0 ? -23.f : 23.f, FVector(230.f, 0.f, 70.f), false, TEXT("MZ_R6_Arpione"), 22.f); }
	}
	else if (F == 1)
	{
		Part(TEXT("MZ_O6_Scafo"), Body, FVector::ZeroVector, Core);
		Part(TEXT("MZ_O6_Vela"), Body, FVector(760.f, 0.f, 270.f), 34.f);
		Part(TEXT("MZ_O6_Vela"), Body, FVector(-980.f, 0.f, 270.f), 34.f);
		for (int32 k = 0; k < 9; ++k) { for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_O6_Remo"), Body, FVector(-960.f + k * 240.f, 356.f, 190.f), 10.f, s == 0, EAnim::None, 1.f, 0.f, FRotator::ZeroRotator, k * 1.1f); } }
		for (int32 k = 0; k < 2; ++k) { Post(FVector(k == 0 ? 760.f : -980.f, 0.f, 270.f), 0.f, FVector(40.f, 0.f, 830.f), true, nullptr, 0.f); Stations.Last().Part = 1 + k; }
	}
	else
	{
		const FVector U(0.f, 0.f, CrabUp);
		Part(TEXT("MZ_V6_Corpo"), Body, U, Core);
		for (int32 s = 1; s >= 0; --s) { Part(TEXT("MZ_V6_Chela"), Body, U + FVector(480.f, 520.f, 430.f), 40.f, s == 0, EAnim::Wave, 0.8f, 5.f); }
		for (int32 k = 0; k < 4; ++k) { for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V6_Zampa"), Body, U + FVector(260.f - 190.f * k, 700.f, 410.f), 20.f, s == 0, EAnim::None, 1.f, 0.f, FRotator(0.f, (k - 1.5f) * 17.f, 0.f), k * 1.6f + s * PI); } }
		for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V6_Occhio"), Body, U + FVector(640.f, 170.f, 520.f), 8.f, s == 0, EAnim::Wave, 1.7f, 9.f); }
		for (const float Y : { -330.f, 330.f }) { Post(U + FVector(-120.f, Y, 640.f), 0.f, FVector(0.f, 0.f, 90.f), true, nullptr, 0.f); }
	}
	Robot.SmokeMax = 260.f;
	LastDrop = Pos;
}

/** Remi, ruote a pale e zampe seguono la corsa; le postazioni; la salva; il carico. Su tutti i computer. */
void AEyeVehicle::TickBig(float Dt)
{
	if (!bBig || bWrecked) { return; }
	SeaT += Dt * (0.7f + FMath::Abs(Speed) / 420.f);
	const float K = FMath::Clamp(FMath::Abs(Speed) / 700.f, 0.12f, 1.f);
	if (IsNaval())
	{
		const int32 F = Fz();
		for (int32 i = 3; i < Robot.Parts.Num(); ++i)
		{
			if (!GunPart(i) || !Robot.Parts[i].C) { continue; }
			const FRotator R = Robot.Parts[i].Rot;
			const float Sg = FMath::Sign(Robot.Parts[i].Scale.Y), A = SeaT * (F == 1 ? 1.5f : 2.4f) + Robot.Parts[i].Phase;
			if (F == 0 && i <= 4) { Robot.Parts[i].C->SetRelativeRotation(FRotator(-FMath::Fmod(FMath::RadiansToDegrees(SeaT * 1.3f * K), 360.f), 0.f, 0.f)); }
			else if (F == 1) { Robot.Parts[i].C->SetRelativeRotation(FRotator(R.Pitch, R.Yaw + FMath::Sin(A) * 17.f * K * Sg, R.Roll + FMath::Cos(A) * 9.f * K * Sg)); }
			else if (F == 2 && i <= 10) { Robot.Parts[i].C->SetRelativeRotation(FRotator(R.Pitch, R.Yaw + FMath::Sin(A) * 13.f * K * Sg, R.Roll + FMath::Max(0.f, FMath::Cos(A)) * 11.f * K * Sg)); }
		}
	}
	else if (Fz() == 0) { for (const int32 i : { 2, 3 }) { if (GunPart(i) && Robot.Parts[i].C) { Robot.Parts[i].C->SetRelativeRotation(FRotator(0.f, FMath::Clamp(TurretYaw, -52.f, 52.f), 0.f)); } } }
	TickStations(Dt);
	// la salva: gli scoppi arrivano uno dopo l'altro
	for (int32 i = Blasts.Num() - 1; i >= 0; --i)
	{
		if ((Blasts[i].W -= Dt) > 0.f) { continue; }
		AEyeSurvivor* P = Driver.Get();
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(FVector(Blasts[i]), 380.f, 190.f, P ? (AActor*)P : (AActor*)this); }
		Blasts.RemoveAt(i);
	}
	if (HasAuthority() && !IsNaval()) { TickCargo(Dt); }
}

/** Clic: l'arma grossa. Tasto destro: sette colpi sparsi attorno al punto mirato. */
void AEyeVehicle::BigFire(bool bSecond, const FVector& Dir, AActor* Who)
{
	if ((bSecond ? RocketT : Reload) > 0.f) { return; }
	AEyeSurvivor* P = Cast<AEyeSurvivor>(Who);
	GunBarrel = !GunBarrel;
	const int32 G = BigPart(bSecond, GunBarrel);
	if (G < 0) { if (P && HitTimer <= 0.f) { HitTimer = 1.f; P->ShowMessage(FString::Printf(TEXT("%s: L'ARMA E' SALTATA"), BigGunName(bSecond)), 1.5f, true); } return; }
	const FVector From = BigMuzzle(bSecond, G);
	const int32 F = Fz();
	ShotAt[bSecond ? 1 : 0] = GetWorld()->GetTimeSeconds();
	++Net.Shots; SeenShots = Net.Shots;
	// il punto sotto il mirino, visto dalla bocca dell'arma
	const FVector Eye = P ? P->GetEye() : From, Look = P ? P->GetView().Vector() : Dir;
	const FVector Start = P ? Eye + Look * FMath::Max(100.f, FVector::DotProduct(Pos - Eye, Look) + HalfLen + 80.f) : From;
	const FVector Aim = Start + Look * GunshipRay(Start, Look, bSecond ? 30000.f : 45000.f, F);
	const FVector To = (Aim - From).GetSafeNormal();
	if (!bSecond)
	{
		static const float Gap[3] = { 0.42f, 0.55f, 0.5f };
		Reload = Gap[F];
		LandShot(From, To, F == 1 ? 230.f : 260.f, 150.f, Who, 0.25f);
		AEyeSurvivor::Shake(this, From, 0.15f, 2500.f);
		return;
	}
	RocketT = 6.f;
	const FLinearColor C = EyeConquest::SideColor(F);
	const float Fly = FMath::Clamp((float)FVector::Dist(From, Aim) / 14000.f, 0.25f, 1.6f);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 k = 0; k < 7; ++k)
	{
		FVector At = Aim + FRotator(0.f, k * 51.f + FMath::FRandRange(-20.f, 20.f), 0.f).Vector() * (k == 0 ? 0.f : FMath::FRandRange(260.f, 820.f));
		if (W && W->IsGeneratedAt(At)) { At.Z = FMath::Clamp(W->GroundNear(At, 700.f), Aim.Z - 700.f, Aim.Z + 700.f); }
		Blasts.Add(FVector4(At, Fly + k * 0.17f));
		if (FX) { FX->Tracer(From, At, C, FMath::Max(4000.f, (float)FVector::Dist(From, At) / (Fly + k * 0.17f)), 14.f); }
	}
	if (FX) { FX->Flash(From, C, 25.f, 2200.f, 0.2f); FX->Smoke(From, 6, 150.f, FLinearColor(0.2f, 0.19f, 0.18f), 2.f, 60.f); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("vei_razzo"), From, 1.f, 0.6f, 20000.f); }
}

// ----------------------------------------------------------------------
// IL CARICO (lo decide chi ospita)
// ----------------------------------------------------------------------
void AEyeVehicle::TickCargo(float Dt)
{
	if ((CargoT -= Dt) > 0.f) { return; }
	CargoT = 0.3f;
	const float Alt = GetAltitude();
	AEyeSurvivor* Drv = Driver.IsValid() ? Driver.Get() : NetDriverPawn.Get();
	if (!bAirborne && Alt > 140.f && HasDriver())
	{
		bAirborne = true;
		int32 N = 0;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It && N < 4; ++It)
		{
			AEyeVehicle* V = *It;
			if (!V->IsLand() || V->bWrecked || V->bArmy || V->Carrier || V->Fz() != Fz() || FVector::Dist2D(V->Pos, Pos) > HalfLen + 900.f || FMath::Abs(V->Pos.Z - Pos.Z) > 700.f) { continue; }
			V->Carrier = this; V->CarrySlot = (uint8)N++;
			V->SetActorTickInterval(0.f);
		}
		if (N > 0 && Drv && Drv->IsLocallyControlled()) { Drv->ShowMessage(FString::Printf(TEXT("A BORDO: %d MEZZI DI TERRA. POSATI PER SCHIERARLI"), N), 3.f, true); }
		UE_LOG(LogTemp, Display, TEXT("EyePesanti: %s decolla con %d mezzi"), BigName(), N);
	}
	else if (bAirborne && Alt < 30.f)
	{
		bAirborne = false;
		int32 N = 0, M = 0;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->Carrier == this) { It->Carrier = nullptr; ++N; } }
		// la squadra scende dalla rampa: non due volte nello stesso posto
		AEyeTerraDirector* Dir = AEyeTerraDirector::Get(this);
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		const float Now = GetWorld()->GetTimeSeconds();
		if (Drv && Dir && W && FVector::Dist2D(Pos, LastDrop) > 12000.f && (LastDropT < 0.f || Now - LastDropT > 60.f))
		{
			LastDrop = Pos; LastDropT = Now;
			const FRotator R(0.f, Yaw, 0.f);
			for (int32 k = 0; k < 8; ++k)
			{
				FVector At = Pos + R.RotateVector(FVector(-HalfLen - 250.f - 170.f * (k / 4), (k % 4 - 1.5f) * 190.f, 0.f));
				if (!W->IsGeneratedAt(At)) { continue; }
				At.Z = W->GroundNear(At, 500.f) + 5.f;
				if (AEyeTerraEnemy* E = Dir->SpawnEnemy(k == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, At)) { E->MakeSoldier(Fz(), false); E->SetHome(Pos + R.RotateVector(FVector(HalfLen + 1200.f, (k % 4 - 1.5f) * 400.f, 0.f)), 3000.f); ++M; }
			}
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos - R.Vector() * (HalfLen + 200.f), 10, 200.f, FLinearColor(0.35f, 0.33f, 0.3f), 2.f, 60.f); }
		}
		if (N + M > 0 && Drv && Drv->IsLocallyControlled()) { Drv->ShowMessage(FString::Printf(TEXT("SCHIERATI: %d MEZZI, %d SOLDATI"), N, M), 3.f, true); }
		UE_LOG(LogTemp, Display, TEXT("EyePesanti: %s si posa, schiera %d mezzi e %d soldati"), BigName(), N, M);
	}
}

/** Il mezzo di terra a bordo: nascosto nella stiva, gia' messo dove scendera' (dietro la rampa). Vero finche' e' a bordo. */
bool AEyeVehicle::RideCarrier()
{
	AEyeVehicle* C = Carrier;
	if (!C || C->bWrecked || !IsValid(C))
	{
		if (Carrier && HasAuthority()) { Carrier = nullptr; }
		if (bCarried) { bCarried = false; SetActorHiddenInGame(false); VertVel = 0.f; ResetTail(); }
		return false;
	}
	bCarried = true;
	const FRotator R(0.f, C->Yaw, 0.f);
	Pos = C->Pos + R.RotateVector(FVector(-C->HalfLen - 900.f - 1000.f * (CarrySlot / 2), CarrySlot % 2 ? 420.f : -420.f, 0.f)) + FVector(0.f, 0.f, 20.f);
	Yaw = C->Yaw + 180.f;
	Speed = 0.f; VertVel = 0.f;
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	if (!IsHidden()) { SetActorHiddenInGame(true); }
	if (AEyeSurvivor* P = Driver.Get()) { P->Teleport(C->BigChase(P->GetView()) - FVector(0.f, 0.f, P->GetEyeHeight())); }
	return true;
}

// ----------------------------------------------------------------------
// LA SAGOMA nell'HUD (vista da sopra, la prua in alto)
// ----------------------------------------------------------------------
void AEyeVehicle::FillBig(FEyeRideInfo& I) const
{
	const float Now = GetWorld()->GetTimeSeconds();
	const float Main = FMath::Clamp(1.f - (Now - ShotAt[0]) / 0.35f, 0.f, 1.f), Sec = FMath::Clamp(1.f - (Now - ShotAt[1]) / 0.6f, 0.f, 1.f);
	const float Zf = GetZone(ZFront), Zb = GetZone(ZBack), Zl = GetZone(ZLeft), Zr = GetZone(ZRight), Zt = GetZone(ZTop);
	const int32 F = Fz();
	auto Set = [&](FEyeRidePart& P, int32 k, float Fire = -1.f)
	{
		P.Hurt = Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f;
		P.bGone = !GunPart(k);
		if (Fire >= 0.f) { P.bWeapon = true; P.Fire = Fire; }
	};
	auto Hull = [&](float W, float Y0, float Y1, float Y2, float Tip)
	{
		I.Poly({ FVector2D(-W * Tip, Y0), FVector2D(W * Tip, Y0), FVector2D(W, Y1), FVector2D(-W, Y1) }, Zf);
		I.Rect(-W, Y1 + 0.03f, -0.01f, Y2, Zl); I.Rect(0.01f, Y1 + 0.03f, W, Y2, Zr);
	};
	auto Posts = [&](float Y0, float Y1, float X)
	{
		// le postazioni, con la canna che gira
		for (int32 k = 0; k < Stations.Num() && k < 2; ++k)
		{
			const float Cx = X * (k == 0 ? -1.f : 1.f), Cy = k == 0 ? Y0 : Y1;
			FEyeRidePart& T = I.Rect(Cx - 0.03f, Cy - 0.2f, Cx + 0.03f, Cy, 0.f, Stations[k].Yaw - Yaw, FVector2D(Cx, Cy));
			if (Stations[k].Part >= 0) { Set(T, Stations[k].Part, 0.f); } else { T.bWeapon = true; }
		}
	};
	if (!IsNaval())
	{
		if (F == 0)
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Disc(Sg * 0.66f, -0.45f, 0.22f, 0.f), 4 + s); Set(I.Disc(Sg * 0.66f, 0.45f, 0.22f, 0.f), 6 + s); Set(I.Rect(Sg * 0.28f - 0.04f, -0.98f, Sg * 0.28f + 0.04f, -0.68f, 0.f), 2 + s, Main); }
			Hull(0.38f, -0.85f, -0.4f, 0.55f, 0.75f); I.Rect(-0.36f, 0.58f, 0.36f, 0.78f, Zb); Set(I.Rect(-0.28f, 0.81f, 0.28f, 1.f, 0.f), 1);
			Posts(-0.1f, 0.5f, 0.f);
		}
		else if (F == 1)
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; for (int32 k = 0; k < 2; ++k) { const float Y = k == 0 ? -0.3f : 0.3f; Set(I.Poly({ FVector2D(Sg * 0.26f, Y - 0.08f), FVector2D(Sg * 1.04f, Y + 0.05f), FVector2D(Sg * 0.9f, Y + 0.25f), FVector2D(Sg * 0.26f, Y + 0.16f) }, 0.f), 4 + k * 2 + s); } }
			Hull(0.23f, -0.62f, -0.3f, 0.45f, 1.f); I.Rect(-0.23f, 0.48f, 0.23f, 0.75f, Zb); I.Disc(0.f, 0.08f, 0.14f, Zt);
			Set(I.Disc(0.f, -0.78f, 0.13f, 0.f), 1, Main);
			Posts(-0.55f, -0.55f, 0.32f);
		}
		else
		{
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Poly({ FVector2D(Sg * 0.2f, -0.35f), FVector2D(Sg * 1.05f, -0.5f), FVector2D(Sg * 1.02f, -0.3f), FVector2D(Sg * 0.2f, -0.2f) }, 0.f), 4 + s); Set(I.Poly({ FVector2D(Sg * 0.2f, -0.14f), FVector2D(Sg * 0.92f, -0.1f), FVector2D(Sg * 0.85f, 0.08f), FVector2D(Sg * 0.2f, 0.f) }, 0.f), 6 + s); }
			Hull(0.18f, -0.5f, -0.3f, 0.05f, 0.7f);
			Set(I.Poly({ FVector2D(-0.18f, 0.1f), FVector2D(0.18f, 0.1f), FVector2D(0.3f, 0.45f), FVector2D(0.f, 1.f), FVector2D(-0.3f, 0.45f) }, Zb), 2, Sec);
			Set(I.Poly({ FVector2D(-0.1f, -0.53f), FVector2D(0.1f, -0.53f), FVector2D(0.15f, -0.72f), FVector2D(0.f, -0.88f), FVector2D(-0.15f, -0.72f) }, 0.f), 1, Main);
		}
		I.Alt = GetAltitude() / 100.f;
	}
	else
	{
		if (F == 0)
		{
			Hull(0.3f, -1.f, -0.5f, 0.6f, 0.12f); I.Rect(-0.26f, 0.63f, 0.26f, 0.95f, Zb);
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Rect(Sg * 0.38f - 0.05f, 0.1f, Sg * 0.38f + 0.05f, 0.5f, 0.f), 3 + s); }
			Set(I.Rect(-0.035f, -0.85f, 0.035f, -0.55f, 0.f, TurretYaw, FVector2D(0.f, -0.58f)), 1, Main);
			Posts(0.72f, -0.32f, 0.f);
		}
		else if (F == 1)
		{
			Hull(0.24f, -1.f, -0.55f, 0.6f, 0.1f); I.Rect(-0.2f, 0.63f, 0.2f, 0.95f, Zb);
			for (int32 k = 0; k < 9; ++k) { for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f, Y = 0.62f - k * 0.15f; Set(I.Rect(Sg * 0.38f - 0.11f, Y - 0.025f, Sg * 0.38f + 0.11f, Y + 0.025f, 0.f), 3 + k * 2 + s); } }
			Set(I.Disc(0.f, -0.45f, 0.15f, 0.f), 1, Main); Set(I.Disc(0.f, 0.55f, 0.15f, 0.f), 2, Sec);
		}
		else
		{
			for (int32 k = 0; k < 4; ++k) { for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f, Y = -0.2f + k * 0.2f; Set(I.Poly({ FVector2D(Sg * 0.5f, Y - 0.04f), FVector2D(Sg * 1.02f, Y + (k - 1.5f) * 0.12f), FVector2D(Sg * 0.5f, Y + 0.06f) }, 0.f), 3 + k * 2 + s); } }
			Hull(0.48f, -0.5f, -0.2f, 0.3f, 0.6f); I.Poly({ FVector2D(-0.48f, 0.33f), FVector2D(0.48f, 0.33f), FVector2D(0.25f, 0.6f), FVector2D(-0.25f, 0.6f) }, Zb);
			I.Disc(0.f, 0.05f, 0.14f, Zt).bWeapon = true;
			for (int32 s = 0; s < 2; ++s) { const float Sg = s == 0 ? -1.f : 1.f; Set(I.Poly({ FVector2D(Sg * 0.42f, -0.5f), FVector2D(Sg * 0.72f, -0.6f), FVector2D(Sg * 0.6f, -1.f), FVector2D(Sg * 0.38f, -0.85f) }, 0.f), s == 0 ? 2 : 1, Main); }
		}
		if (bGrounded) { I.Status = F == 2 ? TEXT("CAMMINA SUL FONDO") : TEXT("INCAGLIATA"); }
	}
	I.Gun(BigGunName(false), TEXT("CLIC"), 1.f - Reload / 0.55f, Main, BigPart(false, false) < 0);
	I.Gun(BigGunName(true), TEXT("DESTRO"), 1.f - RocketT / 6.f, Sec, BigPart(true, false) < 0);
	I.Color = EyeConquest::SideColor(F);
}
