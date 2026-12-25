// EYE IN THE SKY - (Claude di Simo) LA CANNONIERA DI OGNI FAZIONE (modelli: Tools/cannoniera_blender.py): un veicolo che vola.
//  - chi guida: W/S avanti e indietro, A/D gira, SPAZIO sale, CTRL scende, SHIFT spinge; il mouse guarda e MIRA libero (la cannoniera
//    non segue lo sguardo): clic la mitragliera sotto il muso, tasto destro i razzi; V dentro la cabina o da fuori; F scende (a terra);
//  - tre passeggeri ai portelloni, che sparano con le loro armi;
//  - ali, motori, anelli, mitragliera e razzi si staccano a colpi: senza motori va piano e pende, senza armi non spara;
//  - senza nessuno alla guida si posa da sola; abbattuta precipita girando e scoppia a terra;
//  - e' solida: palazzi, terreno, giganti e incrociatori la fermano (e a tutta velocita' la rompono).
// Rete, posti e vita sono quelli degli altri veicoli (Terra/EyeVehicle.cpp).
#include "Terra/EyeVehicle.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeConquest.h"
#include "Net/EyeNet.h"
#include "Space/EyeSpacePirates.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr float FlyMax = 4200.f;       // cm/s: 150 km/h (con SHIFT 230)
	constexpr float FlyBoost = 1.55f;
	constexpr float ClimbMax = 1700.f;
	constexpr float Ceiling = 30000.f;     // 300 m sopra il terreno
	constexpr float ExitHeight = 700.f;    // piu' in alto di cosi' non si scende
}

AEyeVehicle* AEyeVehicle::SpawnGunship(UWorld* World, int32 Faction, const FVector& Ground, float InYaw)
{
	if (!World || World->GetNetMode() == NM_Client) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeVehicle* V = World->SpawnActor<AEyeVehicle>(AEyeVehicle::StaticClass(), Ground, FRotator(0.f, InYaw, 0.f), SP);
	if (!V) { return nullptr; }
	V->Kind = EEyeVehicleKind::Gunship;
	V->MechFaction = (uint8)FMath::Clamp(Faction, 0, 2);
	V->Pos = Ground;
	V->Yaw = InYaw;
	V->Build();
	V->bBuilt = true;
	V->SetNetCullDistanceSquared(FMath::Square(90000.f));   // vola: chi e' in rete la vede fino a 900 m (gli altri veicoli 500)
	V->Net.Pos = Ground;
	V->Net.Yaw = InYaw;
	return V;
}

void EyeRobot::AddGunship(FSet& S, AActor* Owner, USceneComponent* Body, USceneComponent* Gun, int32 F)
{
	const TCHAR* L = F == 1 ? TEXT("O") : (F == 2 ? TEXT("V") : TEXT("R"));
	// l'ordine conta: 0 scafo, 1 mitragliera, 2-3 razzi, poi i motori (GunEngines) e il resto
	EyeRobot::Add(S, Owner, Body, *FString::Printf(TEXT("CAN_%s_Scafo"), L), FVector::ZeroVector, FRotator::ZeroRotator, 1.f, 1e9f);
	EyeRobot::Add(S, Owner, Gun ? Gun : Body, *FString::Printf(TEXT("CAN_%s_Mitra"), L), Gun ? FVector::ZeroVector : FVector(F == 2 ? 290.f : 270.f, 0.f, 92.f), FRotator::ZeroRotator, 1.f, 8.f);
	for (int32 s = 0; s < 2; ++s) { EyeRobot::Add(S, Owner, Body, *FString::Printf(TEXT("CAN_%s_Razzi"), L), FVector(20.f, 210.f, F == 0 ? 236.f : 150.f), FRotator::ZeroRotator, 1.f, 6.f, EAnim::None, 1.f, 0.f, s == 0); }
	for (int32 s = 0; s < 2; ++s)
	{
		const bool bL = s == 0;
		if (F == 0) { EyeRobot::Add(S, Owner, Body, TEXT("VOL_R_Motore"), FVector(-190.f, 300.f, 262.f), FRotator::ZeroRotator, 1.f, 8.f, EAnim::None, 1.f, 0.f, bL); }
		else if (F == 2) { EyeRobot::Add(S, Owner, Body, TEXT("VOL_V_Motore"), FVector(-240.f, 200.f, 190.f), FRotator::ZeroRotator, 0.9f, 8.f, EAnim::None, 1.f, 0.f, bL); }
		else { EyeRobot::Add(S, Owner, Body, TEXT("INC_O_Ala"), FVector(-120.f, 118.f, 250.f), FRotator::ZeroRotator, 0.42f, 8.f, EAnim::Flap, 3.f, 9.f, bL); }
	}
	for (int32 s = 0; s < 2; ++s)
	{
		if (F == 0) { EyeRobot::Add(S, Owner, Body, TEXT("VOL_R_Ala"), FVector(-60.f, 108.f, 262.f), FRotator::ZeroRotator, 0.72f, 6.f, EAnim::Flap, 1.3f, 2.f, s == 0); }
		else if (F == 2) { EyeRobot::Add(S, Owner, Body, TEXT("VOL_V_Ala"), FVector(20.f, 104.f, 290.f), FRotator::ZeroRotator, 1.f, 6.f, EAnim::Flap, 34.f, 13.f, s == 0); }
		else { EyeRobot::Add(S, Owner, Body, TEXT("INC_O_Anello"), s ? FVector(-330.f, 0.f, 224.f) : FVector(-20.f, 0.f, 204.f), FRotator::ZeroRotator, s ? 0.29f : 0.36f, 6.f, EAnim::Spin, s ? -1.4f : 0.9f); }
	}
	for (EyeRobot::FPart& P : S.Parts) { P.Phase = 0.f; }
	S.SmokeMax = 120.f;
}

void AEyeVehicle::BuildGunship()
{
	HalfLen = 540.f; HalfWid = 165.f; MaxSpeed = FlyMax; Accel = 1500.f; StepUp = 110.f; WheelBase = 400.f; MaxHealth = Health = 2200.f;
	Seat = FVector(420.f, 0.f, 215.f);
	DoorLocal = FVector(150.f, -190.f, 170.f);
	const int32 F = MechFaction;
	Turret = NewObject<USceneComponent>(this);
	Turret->SetupAttachment(Body);
	Turret->SetRelativeLocation(FVector(F == 2 ? 290.f : 270.f, 0.f, 92.f));
	Turret->RegisterComponent();
	EyeRobot::AddGunship(Robot, this, Body, Turret, F);
}

bool AEyeVehicle::FindGunshipSpot(const UObject* Ctx, const FVector& Near, FVector& OutGround)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W || !W->IsGeneratedAt(Near) || !W->IsAreaReady(Near, 1)) { return false; }
	// (Claude di Manu) mai davanti al portone di una caserma o di un palazzo: chiudeva l'entrata a chi assalta
	const EyeConquest::FLayout* Lay = EyeConquest::Get(Ctx);
	TArray<int32> Doors;
	for (int32 p = 0; Lay && p < Lay->Points.Num(); ++p) { if (FVector::Dist2D(Lay->Points[p].BarracksFeet(), Near) < 14000.f) { Doors.Add(p); } }
	auto AtDoor = [&](const FVector& C)
	{
		for (int32 p : Doors)
		{
			const EyeConquest::FPoint& Pt = Lay->Points[p];
			const FVector D = FRotator(0.f, Pt.BarracksYaw, 0.f).UnrotateVector(C - Pt.BarracksFeet());
			if (FMath::Abs(D.X) < Pt.Half + 900.f && FMath::Abs(D.Y) < Pt.Half + 900.f) { return true; }
			if (D.X > 0.f && D.X < Pt.Half + 5000.f && FMath::Abs(D.Y) < 1500.f) { return true; }
		}
		return false;
	};
	for (int32 Ring = 0; Ring < 8; ++Ring)
	for (int32 a = 0; a < (Ring ? Ring * 6 : 1); ++a)
	{
		const FVector C = Near + FRotator(0.f, 360.f * a / FMath::Max(1, Ring * 6), 0.f).Vector() * Ring * 650.f;
		float Lo = 1e9f, Hi = -1e9f;
		bool bOk = !AtDoor(C);
		// GroundZ e' il blocco piu' in alto della colonna: se e' tutto pari non ci sono ne' tetti ne' lampioni sopra
		for (int32 x = -3; x <= 3 && bOk; ++x)
		for (int32 y = -3; y <= 3 && bOk; ++y)
		{
			const FVector Q = C + FVector(x * 210.f, y * 210.f, 0.f);
			if (!W->IsGeneratedAt(Q)) { bOk = false; break; }
			const float Z = W->GroundZ(Q);
			Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
			bOk = Hi - Lo < 80.f && FMath::Abs(Z - Near.Z) < 160.f;
		}
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It && bOk; ++It) { if (FVector::Dist2D(It->GetActorLocation(), C) < It->HalfLen + 700.f) { bOk = false; } }
		if (bOk) { OutGround = FVector(C.X, C.Y, Hi + 5.f); return true; }
	}
	return false;
}

bool AEyeVehicle::GunPart(int32 I) const { return Robot.Parts.IsValidIndex(I) && !Robot.Parts[I].bGone; }

float AEyeVehicle::GetAltitude() const
{
	bool bHit = false;
	const float G = GroundAt(Pos, Pos.Z + 60.f, bHit);
	return bHit ? FMath::Max(0.f, Pos.Z - G) : 900.f;
}

/** Da dove guarda e dove mira chi guida: la telecamera (dietro, o in cabina) e il punto sotto il mirino. */
FVector AEyeVehicle::GunshipEye(const FRotator& View) const
{
	if (bCabin) { return (Body ? Body->GetComponentTransform() : GetActorTransform()).TransformPosition(FVector(560.f, 0.f, 215.f)); }
	const FVector Pivot = Pos + FVector(0.f, 0.f, 420.f);
	const FVector Back = -FRotator(FMath::Clamp(View.Pitch, -70.f, 35.f), View.Yaw, 0.f).Vector();
	float D = 1500.f;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V; FVector H, N; float Hd = 0.f;
		if (W->IsGeneratedAt(Pivot + Back * D) && W->Raycast(Pivot, Back, D, V, H, N, Hd)) { D = FMath::Max(250.f, Hd - 60.f); }
	}
	return Pivot + Back * D;
}

float AEyeVehicle::GunshipRay(const FVector& From, const FVector& Dir, float MaxD, int32 Side) const
{
	float Best = MaxD;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V; FVector H, N; float D = 0.f;
		if (W->Raycast(From, Dir, FMath::Min(MaxD, 30000.f), V, H, N, D)) { Best = FMath::Min(Best, D); }
	}
	FVector H;
	if (AEyeSpacePirateShip::RayHull(this, From, Dir, Best, H)) { Best = FMath::Min(Best, (float)FVector::Dist(From, H)); }
	if (AEyeSkyWar* Sky = AEyeSkyWar::Get(this)) { if (Sky->RayHit(From, Dir, Best, H)) { Best = FMath::Min(Best, (float)FVector::Dist(From, H)); } }
	int32 Id = -1;
	if (AEyeWar* War = AEyeWar::Get(this)) { if (War->RayBarracks(From, Dir, Best, H, Id, Side)) { Best = FMath::Min(Best, (float)FVector::Dist(From, H)); } }
	Id = -1;
	if (AEyeHorde::RayHit(this, From, Dir, Best, H, Id, Side)) { Best = FMath::Min(Best, (float)FVector::Dist(From, H)); }
	float VD = 0.f;
	if (AEyeVehicle::RayHit(this, From, Dir, Best, VD, this)) { Best = FMath::Min(Best, VD); }
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsAlly()) { continue; }
		const FVector C = It->GetCenter() - From;
		const float T = FVector::DotProduct(C, Dir);
		if (T > 0.f && T < Best && (C - Dir * T).Size() < 100.f) { Best = T; }
	}
	return Best;
}

/** Un colpo di mitragliera (bRocket: un razzo del lato Side) verso quello che chi guida ha sotto il mirino. */
void AEyeVehicle::GunshipFire(bool bRocket)
{
	AEyeSurvivor* P = Driver.Get();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W || !Turret) { return; }
	const int32 Side = (int32)P->GetFaction();
	const FVector Look = P->GetView().Vector();
	const FVector Eye = GunshipEye(P->GetView());
	const FVector Start = Eye + Look * (bCabin ? 100.f : 1900.f);   // da oltre la cannoniera
	const FVector Aim = Start + Look * GunshipRay(Start, Look, 60000.f, Side);
	FVector From;
	if (bRocket)
	{
		if (!GunPart(2) && !GunPart(3)) { if (HitTimer <= 0.f) { HitTimer = 1.f; P->ShowMessage(TEXT("I LANCIARAZZI SONO SALTATI"), 1.5f, true); } return; }
		RocketSide = !RocketSide;
		if (!GunPart(RocketSide ? 3 : 2)) { RocketSide = !RocketSide; }
		RocketT = 0.45f;
		From = Body->GetComponentTransform().TransformPosition(FVector(160.f, RocketSide ? 210.f : -210.f, MechFaction == 0 ? 172.f : 86.f));
	}
	else
	{
		if (!GunPart(1)) { if (HitTimer <= 0.f) { HitTimer = 1.f; P->ShowMessage(TEXT("LA MITRAGLIERA E' SALTATA"), 1.5f, true); } return; }
		Reload = 0.11f;
		GunBarrel = !GunBarrel;
		From = Turret->GetComponentTransform().TransformPosition(FVector(235.f, GunBarrel ? 40.f : -40.f, -34.f));
	}
	FVector Dir = (Aim - From).GetSafeNormal();
	if (!bRocket) { Dir = FMath::VRandCone(Dir, FMath::DegreesToRadians(0.5f)); }
	const FVector End = From + Dir * GunshipRay(From, Dir, 60000.f, Side);
	++Net.Shots;
	SeenShots = Net.Shots;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const FLinearColor C = EyeConquest::SideColor(MechFaction);
	const uint8 ShotHit = EyeImpact::VehicleHit(MechFaction, bRocket ? EyeImpact::Blast : EyeImpact::Heavy);
	EyeImpact::FScope Blow(ShotHit, EyeImpact::VehicleForce(ShotHit, bRocket ? 150.f : 70.f), Dir);
	const bool bHitSomething = FVector::Dist(From, End) < 59000.f;
	if (bRocket)
	{
		if (FX)
		{
			FX->Tracer(From, End, C, 30000.f, 12.f);
			const float D = FMath::Min(6000.f, (float)FVector::Dist(From, End));
			for (int32 k = 1; k <= 8; ++k) { FX->Smoke(From + Dir * D * k / 8.f, 1, 45.f, FLinearColor(0.3f, 0.29f, 0.28f), 1.6f, 20.f); }
			FX->Flash(From, C, 25.f, 1500.f, 0.12f);
		}
		if (S) { S->Play2D(TEXT("vei_razzo"), 0.85f); }
		if (bHitSomething) { W->Detonate(End, 300.f, 150.f, P); }
		AEyeSurvivor::Shake(this, From, 0.2f, 2500.f);
	}
	else
	{
		if (FX) { FX->Tracer(From, End, C, 45000.f, 6.f); FX->Flash(From, C, 10.f, 700.f, 0.05f); }
		if (S) { S->Play2D(EyeImpact::VehicleShot(TEXT("vei_mitragliera"), MechFaction), 0.5f, FMath::FRandRange(0.97f, 1.04f)); }
		// un colpo su due scoppia (in rete sono le esplosioni a viaggiare: dieci al secondo sarebbero troppe)
		if (GunBarrel && bHitSomething) { W->Detonate(End, 95.f, 70.f, P); }
		else if (FX && bHitSomething) { FX->Sparks(End, -Dir, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	}
}

/** Lo scafo in At tocca blocchi pieni? (i punti di una scatola; la terra non ancora caricata non conta) */
bool AEyeVehicle::GunshipSolid(const FVector& At, FVector* OutHit) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FRotator R(0.f, Yaw, 0.f);
	for (const float X : { -0.98f, -0.6f, -0.2f, 0.2f, 0.6f, 0.95f })
	for (const float Y : { -1.f, 0.f, 1.f })
	for (const float Z : { 70.f, 190.f, 320.f })
	{
		const FVector Q = At + R.RotateVector(FVector(X * HalfLen, Y * HalfWid * (FMath::Abs(X) > 0.9f ? 0.4f : 1.f), Z));
		if (W->IsGeneratedAt(Q) && W->IsSolid(AEyeVoxelWorld::ToVoxel(Q))) { if (OutHit) { *OutHit = Q; } return true; }
	}
	return false;
}

void AEyeVehicle::DriveGunship(float Dt)
{
	AEyeSurvivor* P = Driver.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	float Thr = 0.f, St = 0.f, Up = 0.f;
	bool bBoost = false;
	RocketT = FMath::Max(0.f, RocketT - Dt);
	const float Alt = GetAltitude();
	if (P && PC && !P->IsInMenu())
	{
		auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
		Thr = (Down(EKeys::W) ? 1.f : 0.f) - (Down(EKeys::S) ? 1.f : 0.f);
		St = (Down(EKeys::D) ? 1.f : 0.f) - (Down(EKeys::A) ? 1.f : 0.f);
		Up = (Down(EKeys::SpaceBar) ? 1.f : 0.f) - (Down(EKeys::LeftControl) ? 1.f : 0.f);
		bBoost = Down(EKeys::LeftShift);
		if (PC->WasInputKeyJustPressed(EKeys::V)) { bCabin = !bCabin; P->ShowMessage(bCabin ? TEXT("CABINA (V PER USCIRE)") : TEXT("DA FUORI (V PER LA CABINA)"), 1.5f); }
		if (HitTimer <= 0.f && PC->WasInputKeyJustPressed(EKeys::F))
		{
			if (Alt < ExitHeight && GVel.Size() < 900.f) { Exit(); return; }
			HitTimer = 0.4f;
			P->ShowMessage(Alt < ExitHeight ? TEXT("RALLENTA PRIMA DI SCENDERE") : TEXT("TROPPO IN ALTO: SCENDI (CTRL) E POI F"), 2.f, true);
		}
		if (Down(EKeys::LeftMouseButton) && Reload <= 0.f) { GunshipFire(false); }
		if (Down(EKeys::RightMouseButton) && RocketT <= 0.f) { GunshipFire(true); }
	}
	if (bScriptDrive && P) { Thr = ScriptThrottle; St = ScriptSteer; Up = ScriptUp; }
	if (!P) { Up = -0.45f; }   // nessuno alla guida: si posa da sola

	// i motori saltati: va piano, pende e tira da un lato
	const int32 Eng = (GunPart(4) ? 1 : 0) + (GunPart(5) ? 1 : 0);
	const float Power = Eng == 2 ? 1.f : (Eng == 1 ? 0.65f : 0.4f);
	const float Lean = Eng == 1 ? (GunPart(4) ? 1.f : -1.f) : 0.f;   // 4 = sinistro

	Steer = FMath::FInterpTo(Steer, St, Dt, 4.f);
	const float DYaw = (Steer * 85.f + (bGrounded ? 0.f : Lean * 7.f)) * Dt * (bGrounded ? 0.3f : 1.f);
	const float OldYaw = Yaw;
	Yaw = FRotator::NormalizeAxis(Yaw + DYaw);
	if (DYaw != 0.f && GunshipSolid(Pos)) { Yaw = OldYaw; }

	const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector();
	const float Max = FlyMax * (bBoost && Thr > 0.f ? FlyBoost : 1.f) * Power;
	const FVector Want = Fwd * (Thr > 0.f ? Thr * Max : Thr * Max * 0.55f) + FVector(0.f, 0.f, Up * ClimbMax * FMath::Max(0.6f, Power));
	const FVector HV = FMath::VInterpTo(FVector(GVel.X, GVel.Y, 0.f), FVector(Want.X, Want.Y, 0.f), Dt, FMath::Abs(Thr) > 0.f ? 1.1f : 1.7f);
	float VZ = FMath::FInterpTo(GVel.Z, Want.Z, Dt, 2.6f);
	if (Alt > Ceiling && VZ > 0.f) { VZ = 0.f; }
	GVel = FVector(HV.X, HV.Y, VZ);
	if (bGrounded && Up <= 0.f) { GVel = FMath::VInterpTo(GVel, FVector::ZeroVector, Dt, 5.f); }
	Speed = FVector::DotProduct(GVel, Fwd);

	// si muove: prima tutto insieme, se sbatte un asse per volta (scivola lungo i muri)
	const FVector Move = GVel * Dt;
	FVector Next = Pos + Move, Hit = Pos;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (W && !W->IsGeneratedAt(Next)) { Next = Pos; GVel *= 0.8f; }   // il mondo li' non c'e' ancora: aspetta
	if (GunshipSolid(Next, &Hit) && !GunshipSolid(Pos))
	{
		const float Impact = GVel.Size();
		FVector Try = Pos;
		for (const FVector& A : { FVector(0.f, 0.f, Move.Z), FVector(Move.X, 0.f, 0.f), FVector(0.f, Move.Y, 0.f) }) { if (!GunshipSolid(Try + A)) { Try += A; } }
		const FVector Real = (Try - Pos) / FMath::Max(Dt, 0.001f);
		const float Lost = (GVel - Real).Size();
		Next = Try;
		GVel = Real;
		if (Lost > 900.f) { GunshipBump(Hit, Lost, Impact); }
	}
	else if (GunshipSolid(Next)) { Next.Z = Pos.Z + 500.f * Dt; }     // qualcosa e' cresciuto dentro lo scafo: sale piano
	// giganti, incrociatori, caserme, navi: tre sfere lungo lo scafo
	for (const float X : { 330.f, 0.f, -330.f })
	{
		const FVector C0 = Next + Fwd * X + FVector(0.f, 0.f, 205.f);
		FVector C = C0, N = FVector::ZeroVector;
		if (EyeSolid::PushOut(this, C, 150.f, this, &N))
		{
			const FVector D = (C - C0).GetClampedToMaxSize(400.f);
			Next += D;
			const FVector Nn = D.GetSafeNormal();
			const float Into = -FVector::DotProduct(GVel, Nn);
			if (Into > 0.f) { GVel += Nn * Into * 1.2f; if (Into > 900.f) { GunshipBump(C0, Into, Into); } }
		}
	}
	Pos = Next;
	if (P) { UpdateGunshipSound(Dt, Thr); }
	else if (!bGrounded) { SetActorTickInterval(0.f); }

	// la mitragliera segue lo sguardo
	const FRotator Local = P ? (P->GetView() - FRotator(0.f, Yaw, 0.f)).GetNormalized() : FRotator::ZeroRotator;
	TurretYaw = FMath::FixedTurn(TurretYaw, FMath::Clamp(Local.Yaw, -110.f, 110.f), 220.f * Dt);
	GunPitch = FMath::FInterpTo(GunPitch, FMath::Clamp(Local.Pitch, -70.f, 12.f), Dt, 9.f);
	if (Turret) { Turret->SetRelativeRotation(FRotator(GunPitch, TurretYaw, 0.f)); }

	// si inclina: il muso giu' andando avanti, il fianco girando
	const float WantP = bGrounded ? 0.f : FMath::Clamp(-(Thr * 9.f + Speed / FlyMax * 5.f), -16.f, 12.f);
	const float WantR = bGrounded ? 0.f : FMath::Clamp(Steer * (8.f + 14.f * FMath::Abs(Speed) / FlyMax), -24.f, 24.f) + Lean * 9.f;
	Pitch = FMath::FInterpTo(Pitch, WantP, Dt, 3.f);
	Roll = FMath::FInterpTo(Roll, WantR, Dt, 3.f);
	TickLook(Dt);
	// i motori soffiano a terra
	if (Alt < 900.f && !bGrounded && (FlyFx -= Dt) <= 0.f)
	{
		FlyFx = 0.12f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos + FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f), 20.f - Alt), 1, 110.f, FLinearColor(0.3f, 0.28f, 0.25f), 1.4f, 40.f); }
	}
}

void AEyeVehicle::GunshipBump(const FVector& At, float Lost, float Impact)
{
	if (HitTimer > 0.f) { return; }
	HitTimer = 0.45f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), At, FMath::Min(1.f, Lost / 2500.f), 0.6f, 6000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, 20, FLinearColor(1.f, 0.7f, 0.3f), 900.f); }
	AEyeSurvivor::Shake(this, At, FMath::Min(1.f, Impact / 3500.f), 3000.f);
	if (Lost > 1500.f)
	{
		// a tutta velocita' contro un palazzo: fa male a tutti e due
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Carve(At, 120.f, false, 16); }
		TakeDamage((Lost - 1500.f) * 0.14f + 40.f, FDamageEvent(), nullptr, nullptr);
	}
}

void AEyeVehicle::UpdateGunshipSound(float Dt, float Thr)
{
	HumTimer -= Dt;
	if (HumTimer > 0.f) { return; }
	HumTimer = 0.6f;
	const float F = FMath::Clamp(GVel.Size() / FlyMax, 0.f, 1.f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("factory_hum"), 0.2f + 0.15f * F, 0.8f + 0.5f * F + 0.1f * FMath::Abs(Thr)); }
}

/** Il suolo (si posa sui pattini), la caduta quando e' abbattuta, e la telecamera di chi guida. */
void AEyeVehicle::SettleGunship(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (W && !W->IsGeneratedAt(Pos)) { SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f)); }
	else
	{
		const FRotator R(0.f, Yaw, 0.f);
		float G = -1e9f;
		bool bAny = false;
		for (const FVector& Q : { FVector(300.f, 150.f, 0.f), FVector(300.f, -150.f, 0.f), FVector(-300.f, 150.f, 0.f), FVector(-300.f, -150.f, 0.f), FVector::ZeroVector })
		{
			bool bHit = false;
			// un punto gia' dentro i blocchi (un rottame contro un palazzo) non e' un suolo: se no salirebbe lungo il muro
			if (W && W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector((Pos + R.RotateVector(Q)).X, (Pos + R.RotateVector(Q)).Y, Pos.Z + 65.f)))) { continue; }
			const float Z = GroundAt(Pos + R.RotateVector(Q), Pos.Z + 65.f, bHit);
			if (bHit) { G = FMath::Max(G, Z); bAny = true; }
		}
		if (bWrecked && !bGrounded)
		{
			// ABBATTUTA: precipita girando
			GVel.Z -= 1500.f * Dt;
			GVel.X *= 1.f - 0.25f * Dt; GVel.Y *= 1.f - 0.25f * Dt;
			if (GunshipSolid(Pos + FVector(GVel.X, GVel.Y, 0.f) * Dt)) { GVel.X = GVel.Y = 0.f; }   // contro un palazzo: ci scivola giu'
			Pos += GVel * Dt;
			Yaw += 150.f * Dt;
			Pitch = FMath::FInterpTo(Pitch, -25.f, Dt, 1.f);
			Roll = FMath::FInterpTo(Roll, 35.f, Dt, 1.f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { if (FMath::FRand() < Dt * 14.f) { FX->Smoke(Pos + FVector(0.f, 0.f, 220.f), 1, 160.f, FLinearColor(0.04f, 0.04f, 0.04f), 4.f, 60.f); } }
		}
		if (bAny && Pos.Z <= G + 4.f)
		{
			const float Fall = -GVel.Z;
			const bool bWas = bGrounded;
			Pos.Z = FMath::Max(Pos.Z, FMath::Min(G, Pos.Z + 900.f * Dt));   // un gradino: sale, non salta
			if (Pos.Z < G - 60.f) { Pos.Z = G; }
			bGrounded = GVel.Z <= 0.f;
			if (GVel.Z < 0.f) { GVel.Z = 0.f; }
			if (bWrecked && !bWas && !bCrashed)
			{
				bCrashed = true;   // scoppia una volta sola (il suo cratere la fa ricadere)
				GVel = FVector::ZeroVector;
				Pitch = FMath::Clamp(Pitch, -12.f, 12.f); Roll = 14.f;
				if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { VW->Detonate(Pos + FVector(0.f, 0.f, 120.f), 420.f, 130.f, this); }
			}
			else if (!bWrecked && !bWas && Fall > 250.f)
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("land"), Pos, FMath::Min(1.f, Fall / 1500.f), 0.5f, 4000.f); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pos, 6, 110.f, FLinearColor(0.3f, 0.27f, 0.23f), 1.8f, 40.f); }
				if (Fall > 1550.f) { TakeDamage((Fall - 1500.f) * 0.2f, FDamageEvent(), nullptr, nullptr); }
			}
		}
		else if (!bAny || Pos.Z > G + 25.f) { bGrounded = false; }
		SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	}
	if (Body) { Body->SetRelativeRotation(FRotator(Pitch, 0.f, Roll)); }
	if (AEyeSurvivor* P = Driver.Get()) { P->Teleport(GunshipEye(P->GetView()) - FVector(0.f, 0.f, P->GetEye().Z - P->GetActorLocation().Z)); }
}

// -------------------------------------------------------------------------------------------------------------------
// PROVA -EyeCannonieraTest (circa 45 s, va con -RenderOffscreen): le tre cannoniere in fila (foto), la mia decolla, vola, spara,
// sbatte contro un muro, si posa da sola quando scendo; un'altra viene abbattuta e precipita.
// -------------------------------------------------------------------------------------------------------------------
void EyeCannonieraTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static TWeakObjectPtr<AEyeVehicle> G[3];
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Base = FVector::ZeroVector, Start = FVector::ZeroVector;
	static float Yaw0 = 0.f, Top = 0.f;
	const float Was = T;
	T += Dt;
	UWorld* World = Ctx->GetWorld();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	APlayerController* PC = World->GetFirstPlayerController();
	if (T < 12.f || !W || !PC) { return; }
	if (EyeNet::IsClient(Ctx))
	{
		// chi entra: guarda la cannoniera di chi ospita (la telecamera la segue) e scrive dov'e' ogni 2 s
		AEyeVehicle* V = nullptr;
		for (TActorIterator<AEyeVehicle> It(World); It; ++It) { if (It->IsGunship() && (!V || It->GetMechFaction() == 0)) { V = *It; } }
		if (V)
		{
			Me->bGodMode = true;
			if (!Cam.IsValid()) { FActorSpawnParameters SP; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); PC->SetViewTarget(Cam.Get()); }
			const FVector E = V->GetActorLocation() - V->GetActorForwardVector() * 1100.f + V->GetActorRightVector() * 900.f + FVector(0.f, 0.f, 650.f);
			if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(E, (V->GetActorLocation() + FVector(0.f, 0.f, 200.f) - E).Rotation()); }
			if (FMath::FloorToInt(Was * 0.25f) != FMath::FloorToInt(T * 0.25f)) { for (TActorIterator<AEyeVehicle> It(World); It; ++It) { if (It->IsGunship()) { UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: (chi entra) c'e' %s a %.0f m, nascosta %d, pezzi %d, rottame %d"), It->GetKindName(), FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) / 100.f, It->IsHidden() ? 1 : 0, It->DebugAlive(), It->IsWrecked() ? 1 : 0); } } }
			if (FMath::FloorToInt(Was * 0.5f) != FMath::FloorToInt(T * 0.5f)) { UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: (chi entra) %s a %s, guidata %d, %.0f km/h, pezzi %d di %d, rottame %d"), V->GetKindName(), *V->GetActorLocation().ToCompactString(), V->HasDriver() ? 1 : 0, V->GetSpeedKmh(), V->DebugAlive(), V->DebugParts(), V->IsWrecked() ? 1 : 0); }
			static int32 Snap = 0;
			if (V->GetSpeedKmh() > 90.f && Snap++ == 40) { FScreenshotRequest::RequestScreenshot(TEXT("EyeCannoniera_8rete"), false, false); }
		}
		return;
	}
	// in rete (chi ospita): si aspetta che l'altro sia entrato
	if (World->GetNetMode() == NM_ListenServer && Base.IsZero()) { TArray<AEyeSurvivor*> Ps; EyeNet::Survivors(Ctx, Ps); if (Ps.Num() < 2 && T < 90.f) { T = 4.f; return; } }
	auto At = [&](float S) { return Was < S && T >= S; };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCannoniera_%s"), N), false, false); };
	auto Look = [&](const FVector& From, const FVector& To)
	{
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } }
	};
	const int32 Mine = (int32)Me->GetFaction();
	if (Base.IsZero())
	{
		Me->bGodMode = true;
		Yaw0 = Me->GetView().Yaw;
		Base = Me->GetActorLocation() + FVector(0.f, 0.f, 6000.f);
		// ferme in aria, in fila, per la foto
		for (int32 f = 0; f < 3; ++f) { G[f] = AEyeVehicle::SpawnGunship(World, f, Base + FRotator(0.f, Yaw0 + 90.f, 0.f).Vector() * (f - 1) * 1500.f, Yaw0 + 150.f); }
		UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: pezzi %d %d %d"), G[0]->DebugParts(), G[1]->DebugParts(), G[2]->DebugParts());
	}
	AEyeVehicle* My = G[Mine].Get();
	if (T < 16.f)
	{
		for (int32 f = 0; f < 3; ++f) { if (G[f].IsValid()) { G[f]->DebugPlace(Base + FRotator(0.f, Yaw0 + 90.f, 0.f).Vector() * (f - 1) * 1500.f); } }
		const FVector D = FRotator(0.f, Yaw0 + 180.f, 0.f).Vector();
		const int32 f = FMath::Clamp(FMath::FloorToInt(T - 13.f), 0, 2);
		const FVector C = Base + FRotator(0.f, Yaw0 + 90.f, 0.f).Vector() * (f - 1) * 1500.f + FVector(0.f, 0.f, 200.f);
		Look(C + D * 1250.f + FVector(0.f, 0.f, 260.f), C);
		if (At(13.8f)) { Shot(TEXT("1R")); }
		if (At(14.8f)) { Shot(TEXT("1O")); }
		if (At(15.8f)) { Shot(TEXT("1V")); }
		return;
	}
	if (!My) { UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: la mia non c'e'")); FGenericPlatformMisc::RequestExit(false); return; }
	if (At(16.f))
	{
		if (AEyeVehicle* O = G[(Mine + 1) % 3].Get()) { O->Enter(Me); UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: su quella di un'altra fazione salito %d (deve essere 0)"), Me->GetDriving() == O ? 1 : 0); }
		My->Enter(Me);
		Start = My->GetActorLocation();
		UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: sulla mia salito %d"), Me->GetDriving() == My ? 1 : 0);
		PC->SetViewTarget(Me);
		My->SetScripted(1.f, 0.f); My->SetScriptUp(0.4f);
	}
	Top = FMath::Max(Top, My->GetSpeedKmh());
	if (T > 16.f && T < 24.f) { Me->SetView(My->GetActorRotation().Yaw + 12.f, -14.f); }
	if (T > 18.f && T < 24.f)
	{
		if (My->DebugReady(false)) { My->GunshipFire(false); }
		if (My->DebugReady(true)) { My->GunshipFire(true); }
	}
	if (At(18.6f)) { Shot(TEXT("2volo")); }
	if (At(21.f)) { My->SetScripted(1.f, 0.6f); }
	if (At(22.5f)) { Shot(TEXT("3spara")); }
	if (At(23.f)) { My->DebugCabin(true); }
	if (At(23.8f)) { Shot(TEXT("3cabina")); }
	if (At(24.f))
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: fatti %.0f m, velocita' massima %.0f km/h, altezza %.0f m"), FVector::Dist(Start, My->GetActorLocation()) / 100.f, Top, My->GetAltitude() / 100.f);
		// giu' a tutta velocita': il terreno la deve fermare
		My->DebugCabin(false);
		My->SetScripted(1.f, 0.f); My->SetScriptUp(-1.f);
	}
	if (T > 24.f && T < 36.f && !FMath::IsNearlyZero(T - Was))
	{
		static int32 Inside = 0, N = 0;
		++N; Inside += My->GunshipSolid(My->GetActorLocation()) ? 1 : 0;
		if (At(31.f)) { My->SetScripted(0.f, 0.f); My->SetScriptUp(-0.5f); }
		if (At(35.9f)) { UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: dentro i blocchi %d fotogrammi su %d, vita %.0f%%, altezza %.1f m"), Inside, N, My->GetHealth01() * 100.f, My->GetAltitude() / 100.f); }
	}
	if (At(30.f)) { Shot(TEXT("4radente")); }
	if (At(36.f))
	{
		if (Me->GetDriving()) { Me->GetDriving()->Exit(); }
		UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: sceso, a %.1f m da lei"), FVector::Dist2D(Me->GetActorLocation(), My->GetActorLocation()) / 100.f);
		if (AEyeVehicle* O = G[(Mine + 1) % 3].Get())
		{
			// abbattuta in aria: prima un motore, poi tutto
			O->DebugPlace(Start + FVector(0.f, 0.f, -1500.f));
			const FTransform X = O->GetActorTransform();
			for (int32 k = 0; k < 10; ++k)
			{
				FHitResult H; H.ImpactPoint = H.Location = X.TransformPosition(FVector(-200.f, -260.f, 230.f));
				O->TakeDamage(60.f, FPointDamageEvent(60.f, H, FVector::ForwardVector, nullptr), nullptr, Me);
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: dopo 10 colpi al motore: vita %.0f%%, pezzi in piedi %d di %d"), O->GetHealth01() * 100.f, O->DebugAlive(), O->DebugParts());
			O->TakeDamage(5000.f, FDamageEvent(), nullptr, Me);
		}
	}
	if (T > 36.f)
	{
		if (AEyeVehicle* O = G[(Mine + 1) % 3].Get())
		{
			Look(O->GetActorLocation() + FVector(-2600.f, 900.f, 900.f), O->GetActorLocation() + FVector(0.f, 0.f, 150.f));
			if (At(37.2f)) { Shot(TEXT("5cade")); }
			if (At(41.f)) { Shot(TEXT("6rottame")); UE_LOG(LogTemp, Display, TEXT("EyeCannonieraTest: rottame %d, a terra %.1f m"), O->IsWrecked() ? 1 : 0, O->GetAltitude() / 100.f); }
		}
	}
	// il supporto F8 (cannoniera che passa sulla linea) col modello nuovo: a meta' strada e' a 90 m sopra il centro della linea
	const FVector Sup = Start + FVector(4000.f, 0.f, -6000.f);
	if (At(38.f)) { if (AEyeHorde* H = AEyeHorde::Get(Ctx)) { H->PlaySupport(2, Sup - FVector(2000.f, 0.f, 0.f), Sup + FVector(2000.f, 0.f, 0.f), 1, true); } }
	if (T > 41.1f && T < 41.95f) { Look(Sup + FVector(2300.f, 1100.f, 8800.f), Sup + FVector(300.f, 0.f, 8900.f)); }
	if (At(41.5f)) { Shot(TEXT("6supporto")); }
	if (T > 42.f) { const FVector E = My->GetPassengerEye(1, false); Look(E, E + My->GetActorRightVector() * 900.f + My->GetActorForwardVector() * 300.f); }
	if (At(42.7f)) { Shot(TEXT("7portellone")); }
	if (At(43.5f)) { FGenericPlatformMisc::RequestExit(false); }
}
