#include "Terra/EyeSurvivor.h"
#include "Terra/EyeBlastFeel.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeFactionTrip.h"
#include "Terra/EyePad.h"
#include "GameFramework/PlayerState.h"
#include "Terra/EyeMates.h"
#include "Terra/EyeLiveFront.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeFlightControls.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeWar.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeSkyWar.h"
#include "GameFramework/WorldSettings.h"
#include "Terra/EyeMissions.h"
#include "Terra/EyeTraining.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeBleeding.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeIntro.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVehicle.h"
#include "Core/EyeAssets.h"
#include "Space/EyeTerraSpace.h"   // SPAZIO
#include "Terra/EyeTerraDirector.h"
#include "Net/EyeMenu.h"
#include "Terra/EyeArsenal.h"
#include "Net/EyeNet.h"
#include "Net/EyePhotoMode.h"
#include "Terra/EyeFriendList.h"
#include "Kismet/GameplayStatics.h"
#include "EyeInTheSky.h"

#include "Components/CapsuleComponent.h"
#include "Net/UnrealNetwork.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeVehicleCall.h"
#include "Terra/EyeGunFeel.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeFrontDrop.h"
#include "Terra/EyeTripRide.h"
#include "Terra/EyeTripGate.h"
#include "Terra/EyeDeathReplay.h"
#include "Terra/EyeFrontPodium.h"
#include "Components/LightComponent.h"


void EyeImpactTest(AEyeSurvivor* Me, float Dt);
void EyeDeathTest(AEyeSurvivor* Me, float Dt);
void EyeFarTest(AEyeSurvivor* Me, float Dt);
void EyeRideViewTest(AEyeSurvivor* Me, float Dt);
void EyeSeatTest(AEyeSurvivor* Me, float Dt);
using namespace EyeTerra;

namespace
{
	const FLinearColor GunMetal(0.025f, 0.025f, 0.03f);
	const FLinearColor Wood(0.1f, 0.04f, 0.015f);
	const FLinearColor Glove(0.02f, 0.017f, 0.015f);
	const FLinearColor Sleeve(0.045f, 0.05f, 0.026f);
	const FLinearColor Bandage(0.36f, 0.32f, 0.26f);
	const FLinearColor DryBlood(0.09f, 0.005f, 0.004f);

	constexpr float StandHeight = 176.f;
	constexpr float CrouchHeight = 116.f;
	constexpr float Radius = 28.f;

	float Approach(float From, float To, float Rate) { return From < To ? FMath::Min(From + Rate, To) : FMath::Max(From - Rate, To); }

	/** La nave-casa in volo si inclina (prua su/giu', virate): chi ci sta dentro si inclina con lei. */
	FQuat ShipTiltAt(const UObject* Ctx, const FVector& Feet)
	{
		const AEyeTerraBase* B = AEyeTerraBase::Get(Ctx);
		FVector Dummy;
		return (B && B->IsFlying() && B->IsAboard(Feet, Dummy)) ? B->GetShipTilt() : FQuat::Identity;
	}
}

AEyeSurvivor::AEyeSurvivor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Feet"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocation(FVector(0, 0, 160));
	Camera->SetFieldOfView(95.f);
	Camera->bUsePawnControlRotation = false;
	ViewRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ViewModel"));
	ViewRoot->SetupAttachment(Camera);
	MuzzleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleLight"));
	MuzzleLight->SetupAttachment(ViewRoot);
	MuzzleLight->SetIntensity(0.f);
	MuzzleLight->SetAttenuationRadius(1400.f);
	MuzzleLight->SetLightColor(FLinearColor(1.f, 0.62f, 0.25f));
	MuzzleLight->SetCastShadows(false);
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	bUseControllerRotationYaw = false;
	SetCanBeDamaged(true);
	// RETE: ogni computer muove il suo giocatore e manda la posa; niente movimento replicato
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(30.f);
	// la scatola dei colpi: accesa solo sulle copie degli altri (il tuo corpo non ferma i tuoi raggi)
	HitBox = CreateDefaultSubobject<UCapsuleComponent>(TEXT("HitBox"));
	HitBox->SetupAttachment(RootComponent);
	HitBox->SetRelativeLocation(FVector(0, 0, 92.f));
	HitBox->InitCapsuleSize(34.f, 92.f);
	HitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HitBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	HitBox->SetGenerateOverlapEvents(false);
}

// ----------------------------------------------------------------------
// RETE: chi sono? Il mio giocatore (lo comando io) o la copia di un altro
// ----------------------------------------------------------------------
void AEyeSurvivor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(AEyeSurvivor, Pose, COND_SkipOwner);
}

void AEyeSurvivor::DecideNetRole()
{
	if (bNetDecided)
	{
		return;
	}
	const UWorld* W = GetWorld();
	if (!W)
	{
		return;
	}
	if (W->GetNetMode() == NM_Standalone || IsLocallyControlled())
	{
		BecomeLocal();
		return;
	}
	if (GetLocalRole() == ROLE_SimulatedProxy)
	{
		// su chi entra: e' un altro se il mio giocatore c'e' gia' (o dopo un po' di attesa)
		const APlayerController* PC = W->GetFirstPlayerController();
		if ((PC && PC->GetPawn() && PC->GetPawn() != this) || Time > 3.f)
		{
			BecomeRemote();
		}
		return;
	}
	if (HasAuthority() && GetController() && !IsLocallyControlled())
	{
		BecomeRemote();   // sul server: il giocatore di un altro computer
	}
}

void AEyeSurvivor::BecomeLocal()
{
	bNetDecided = true;
	bRemote = false;
	HitBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Camera) { Camera->Activate(); }
	UE_LOG(LogEye, Log, TEXT("RETE: il mio giocatore (modo %d)"), (int32)GetWorld()->GetNetMode());
	BuildViewModel();
	BuildBody();
	ChooseBirthPoint();
}

void AEyeSurvivor::ChooseBirthPoint()
{
	// si nasce nella base principale della propria FAZIONE (scelta nel menu), nel dormitorio;
	// in rete ognuno un passo piu' in la' (non uno dentro l'altro)
	const UEyeSessions* Ses = UEyeSessions::Get(this);
	BirthFaction = Ses ? Ses->GetFaction() : 0;
	EyeTerra::FGenerator::SetHomeFaction(BirthFaction);
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		float SpawnYaw = 0.f;
		FVector P = W->GetGen().SpawnPoint(SpawnYaw);
		const int32 Slot = EyeNet::IsNet(this) ? FMath::Abs(EyeNet::LocalPlayerId(this)) % 6 : 0;
		P.X += Slot * 3.f * VoxelSize;
		SetActorLocation(FVector(P.X, P.Y, P.Z > 0.0 ? P.Z : 200.f * VoxelSize));
		BirthPoint = FVector(P.X, P.Y, P.Z > 0.0 ? P.Z : 0.f);   // Z > 0: si nasce nella metro
		BirthYaw = SpawnYaw;
		Yaw = SpawnYaw;
		Pitch = 2.f;
		W->Focus = GetActorLocation();
		W->bHasFocus = true;
	}
}

void AEyeSurvivor::BecomeRemote()
{
	bNetDecided = true;
	bRemote = true;
	bWorldReady = true;
	if (Camera) { Camera->Deactivate(); }
	if (MuzzleLight) { MuzzleLight->SetIntensity(0.f); }
	HitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Faction = Pose.Faction;
	Avatar.Build(this, RootComponent, Faction);
	RemoteLastPos = GetActorLocation();
	UE_LOG(LogEye, Log, TEXT("RETE: vedo un altro giocatore (%s)"), *EyeNet::NameOf(this));
}

FVector AEyeSurvivor::GetNameAnchor() const
{
	return bRemote ? Avatar.GetHead() + FVector(0, 0, 30.f) : GetActorLocation() + FVector(0, 0, 210.f);
}

void AEyeSurvivor::Server_ForestSaw_Implementation() { EyePlanetRules::ForestSaw(this); }

void AEyeSurvivor::Server_Pose_Implementation(const FEyeNetPose& P)
{
	Pose = P;   // il server la ripete a tutti gli altri (non a chi l'ha mandata)
}

void AEyeSurvivor::SendPose(float Dt)
{
	// la mia fazione: quella scelta nel menu
	if (const UEyeSessions* Ses = UEyeSessions::Get(this)) { Faction = (uint8)Ses->GetFaction(); }
	if (!EyeNet::IsNet(this))
	{
		return;
	}
	PoseClock += Dt;
	if (PoseClock < 0.05f)
	{
		return;
	}
	PoseClock = 0.f;
	FEyeNetPose P;
	P.Pos = GetActorLocation();
	P.Yaw = Yaw;
	P.Pitch = Pitch;
	P.Gun = (uint8)Current;
	uint8 F = 0;
	if (bDead) { F |= EyePoseFlags::Dead; }
	if (bCrouched || bSliding) { F |= EyePoseFlags::Crouch; }
	if (ReloadTimer > 0.f) { F |= EyePoseFlags::Reload; }
	if (AimAlpha > 0.5f) { F |= EyePoseFlags::Aim; }
	if (bSprinting) { F |= EyePoseFlags::Sprint; }
	if (bTorchOn) { F |= EyePoseFlags::Torch; }
	if (bInWater) { F |= EyePoseFlags::Swim; }
	if (Faction==2 && FactionMove==3) { F |= EyePoseFlags::Climbing; }
	if (!MoveState.bGround) { P.Extra |= EyePoseExtra::Airborne; }
	if (KickTime>0.f) { P.Extra |= EyePoseExtra::Kicking; }
	P.Move = (uint8)((bGrapple ? 4 : FactionMove) | (bDualGuns ? 16 : 0));
	if (bGrapple) { P.Hook = GrapplePt; }
	P.Flags = F;
	P.Lost = LostLimbs;
	P.Bare = BareParts;
	P.Holes = Holes;
	P.Health = (uint8)FMath::Clamp(FMath::RoundToInt(Health), 0, 255);
	P.Vehicle = Driving.Get();
	if (AEyeVehicle* PV = PassengerOf.Get())   // (Claude di Simo) passeggero: su quale veicolo e a che posto
	{
		P.Vehicle = PV;
		P.Extra |= EyePoseExtra::Passenger | (uint8)((FMath::Clamp(PassengerSeat, 0, 3) << EyePoseExtra::SeatShift) & EyePoseExtra::SeatMask);
	}
	P.Faction = Faction;
	P.Outfit = (uint8)FMath::Clamp(Outfit, 0, 254);
	P.Visor = (uint8)EyeMarks::Pack(GetKind(), Mark);
	P.Style = Style;
	EyeSquad::Fill(this, P);   // la squadra e il richiamo
	// sulla nave-casa in volo: posizione nelle coordinate della nave (gli altri la vedono ferma dentro, anche se corre)
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
	{
		FVector Dummy;
		if (B->IsFlying() && ((bRiding && !AEyeWingShip::PilotedBy(this)) || B->IsAboard(P.Pos, Dummy)))
		{
			P.Pos = B->FlyLocal(GetActorLocation());
			P.Yaw = Yaw - B->GetShipYaw();
			P.ShipOwner = B->GetShipOwnerId();
			P.Extra |= EyePoseExtra::OnShip;
			if (bRiding) { P.Extra |= EyePoseExtra::Helm; }
		}
	}
	// (Claude di Simo) alla guida della navetta: seduto (Helm), il corpo guarda dove guarda la nave
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(this); WS && !(P.Extra & EyePoseExtra::OnShip))
	{
		P.Extra |= EyePoseExtra::Helm;
		P.Yaw = WS->GetRot().Yaw;
		FVector SeatF; FQuat SeatQ;
		WS->GetSeat(SeatF, SeatQ);
		P.Pos = SeatF;
	}
	if (AEyeTerraSpace::IsManning(this)) { P.Extra |= EyePoseExtra::Cannon; }
	P.Space = (int8)AEyeTerraSpace::FreePlanet(this);
	if (HasAuthority())
	{
		Pose = P;
	}
	else
	{
		Server_Pose(P);
	}
}

// (Claude di Manu) seduto al suo posto: uguale per chi si guarda da fuori e per chi vede un altro giocatore
int32 GEyeSeatTest = 0;   // -EyePostiTest: il corpo sul veicolo si vede sempre
// (Claude di Manu) via e di nuovo in vista le mani e l'arma (camere da fuori, plancia, scene). Rimetterle in vista tutte insieme
// riaccendeva anche i pezzi che dovevano restare nascosti: le vecchie scatole delle mani sopra ai modelli, la lama, gli accenti
static void PutAwayView(USceneComponent* View, bool bAway)
{
	static const FName Was(TEXT("EyeEraNascosto")), Old(TEXT("EyeVecchiaScatola"));
	TArray<USceneComponent*> All;
	View->GetChildrenComponents(true, All);
	TArray<USceneComponent*> Keep;
	for (USceneComponent* C : All)
	{
		if (!C) { continue; }
		if (bAway) { if (!View->bHiddenInGame && C->bHiddenInGame) { C->ComponentTags.AddUnique(Was); } }
		else if (C->ComponentHasTag(Old) || (C->ComponentHasTag(Was) && C->bHiddenInGame)) { Keep.Add(C); }
	}
	View->SetHiddenInGame(bAway, true);
	if (!bAway) { for (USceneComponent* C : All) { if (C) { C->ComponentTags.Remove(Was); } } for (USceneComponent* C : Keep) { C->SetHiddenInGame(true); } }
}

static bool SitOn(const AEyeVehicle* V, int32 S, int32 Fac, float LookYaw, bool bLean, FVector& F, FQuat& Q, FEyeAvatarIn& A)
{
	FTransform H;
	if (!V || !V->RiderSeat(S, Fac, bLean, H, A.Seat, A.SeatScale)) { return false; }
	Q = H.GetRotation();
	F = H.GetLocation() - Q.GetUpVector() * FEyeAvatar::SeatLift(Fac) * A.SeatScale;
	A.LookYaw = FRotator::NormalizeAxis(LookYaw - Q.Rotator().Yaw);
	A.bGrip = S == 0 && V->WheelGrips(A.Grip);
	return true;
}

void AEyeSurvivor::TickRemote(float Dt)
{
	bWorldReady = true;
	bDead = (Pose.Flags & EyePoseFlags::Dead) != 0;
	Health = Pose.Health;
	LostLimbs = Pose.Lost;
	BareParts = Pose.Bare;
	// (Claude di Simo) anche vestito, classe e visore: se cambiano (o arrivano dopo) il corpo si rifa'
	const int32 Look = Pose.Faction | (Pose.Outfit << 8) | (Pose.Visor << 24);
	if (Pose.Faction != Faction || Look != SelfBodyLook || Pose.Style != SelfBodyStyle)
	{
		// ha scelto un'altra fazione (o la posa e' arrivata dopo): il corpo si rifa'
		Faction = Pose.Faction;
		SelfBodyLook = Look;
		SelfBodyStyle = Pose.Style;
		Avatar.Destroy();
		Avatar.Build(this, RootComponent, Faction, Pose.Outfit == 255 ? -1 : (int32)Pose.Outfit, Pose.Visor, Pose.Style);
	}
	Yaw = Pose.Yaw;
	Pitch = Pose.Pitch;
	Current = FMath::Clamp((int32)Pose.Gun, 0, NumGuns - 1);
	if (Pose.Pos.IsNearlyZero())
	{
		return;   // nessuna posa ancora
	}
	const FVector Old = GetActorLocation();
	FVector Target = Pose.Pos;
	FVector New;
	float PoseYaw = Pose.Yaw;
	// (Claude di Manu) su quale nave-casa sta (la mia, la sua, quella di un terzo) e, se non e' a bordo, le sue coordinate nel MIO spazio
	AEyeTerraBase* ShipB = (Pose.Extra & EyePoseExtra::OnShip) ? AEyeTerraBase::Of(this, Pose.ShipOwner) : nullptr;
	FQuat Turn = FQuat::Identity;
	const bool bOtherSpace = !(Pose.Extra & EyePoseExtra::OnShip) && AEyeTerraSpace::Rebase(this, Pose.Space, Target, Turn) && Pose.Space != AEyeTerraSpace::FreePlanet(this);
	if (ShipB && ShipB->IsFlying())
	{
		// a bordo: si interpola dentro la nave, poi si porta nel mondo (non resta indietro mentre la nave corre)
		const FVector OldL = ShipB->FlyLocal(Old);
		const FVector NewL = FVector::Dist(OldL, Target) > 1500.f ? Target : FMath::VInterpTo(OldL, Target, Dt, 14.f);
		New = ShipB->FlyPoint(NewL);
		Target = ShipB->FlyPoint(Target);
		PoseYaw += ShipB->GetShipYaw();
	}
	else
	{
		New = FVector::Dist(Old, Target) > 1500.f ? Target : FMath::VInterpTo(Old, Target, Dt, 14.f);
	}
	Yaw = PoseYaw;
	// a bordo (non al timone) il corpo si inclina con la nave
	// il pilota seduto sulla sua sedia gira con la nave intera (prua compresa): resta seduto com'e', non cambia posizione in volo
	const bool bPilotSeat = ShipB && ShipB->IsFlying() && (Pose.Extra & EyePoseExtra::Helm);
	const FQuat RemoteTilt = (ShipB && ShipB->IsFlying()) ? ShipB->GetShipTilt() : FQuat::Identity;
	const FQuat BodyYaw = Turn * FRotator(0.f, bPilotSeat ? ShipB->GetShipYaw() : PoseYaw, 0.f).Quaternion();
	FRotator Rot = FMath::RInterpTo(GetActorRotation(), (RemoteTilt * BodyYaw).Rotator(), Dt, 14.f);
	// (Claude di Simo) al timone della nave-casa: esattamente sul sedile della cabina standard, girato con la nave
	if (bPilotSeat)
	{
		FVector F; FQuat Q;
		if (ShipB->GetSeat(F, Q)) { New = F; Rot = Q.Rotator(); }
	}
	// (Claude di Simo) alla guida della sua navetta: seduto sul sedile della cabina standard, inclinato con la nave
	if ((Pose.Extra & EyePoseExtra::Helm) && !ShipB)
	{
		AEyeWingShip* Best = nullptr;
		float BestD = 1200.f;
		const int32 HisId = GetPlayerState() ? GetPlayerState()->GetPlayerId() : -1;
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
		{
			if (HisId >= 0 && It->GetOwnerId() == HisId && !It->IsLocalShip()) { Best = *It; break; }   // (Claude di Manu) la SUA, a qualunque velocita'
			FVector F; FQuat Q;
			It->GetSeat(F, Q);
			const float D = FVector::Dist(F, Target);
			if (D < BestD) { BestD = D; Best = *It; }
		}
		if (Best)
		{
			FVector F; FQuat Q;
			Best->GetSeat(F, Q);
			New = F;
			Rot = Q.Rotator();
		}
	}
	// (Claude di Simo) PASSEGGERO: seduto al suo posto sulla copia del veicolo di questo computer (niente ritardi)
	FEyeAvatarIn A;
	const AEyeVehicle* RideV = (Pose.Extra & EyePoseExtra::Passenger) && !bOtherSpace ? Cast<AEyeVehicle>(Pose.Vehicle) : nullptr;
	if (RideV)
	{
		const int32 RS = (Pose.Extra & EyePoseExtra::SeatMask) >> EyePoseExtra::SeatShift;
		const bool bLean = !RideV->HasGunnerSeat() && (Pose.Flags & EyePoseFlags::Aim);
		New = RideV->GetPassengerEye(FMath::Max(1, RS), bLean) - FVector(0.f, 0.f, 160.f);
		Rot = FRotator(0.f, Pose.Yaw, 0.f);
		FQuat SQ;
		if (SitOn(RideV, FMath::Max(1, RS), Faction, Pose.Yaw, bLean, New, SQ, A)) { Rot = SQ.Rotator(); }
	}
	else if (const AEyeVehicle* MyV = bOtherSpace ? nullptr : Cast<AEyeVehicle>(Pose.Vehicle))
	{
		// (Claude di Manu) anche chi guida sta incollato al sedile, inclinato col veicolo (prima seguiva in ritardo e in piedi)
		FQuat SQ;
		if (SitOn(MyV, 0, Faction, Pose.Yaw, false, New, SQ, A)) { Rot = SQ.Rotator(); }
	}
	SetActorLocationAndRotation(New, Rot);
	Vel = (New - Old) / FMath::Max(Dt, 0.001f);
	A.Pitch = Pose.Pitch;
	A.LocalVelocity = FRotator(0.f,Rot.Yaw,0.f).UnrotateVector(Vel);
	A.Speed = FVector(Vel.X, Vel.Y, 0.f).Size();
	A.bAir = (Pose.Extra & EyePoseExtra::Airborne)!=0;
	A.bKick = (Pose.Extra & EyePoseExtra::Kicking)!=0;
	A.bWall = (Pose.Flags & EyePoseFlags::Climbing)!=0;
	A.Vertical=Vel.Z;
	A.WallYaw=FRotator::NormalizeAxis(FMath::RoundToFloat(Pose.Yaw/90.f)*90.f-Pose.Yaw);
	A.TravelYaw=FRotator::NormalizeAxis(Vel.Rotation().Yaw-Pose.Yaw);
	A.Gun = BodyGun(); A.bNoGun = NoGuns();
	A.Flags = Pose.Flags;
	A.Lost = Pose.Lost; A.Bare = Pose.Bare; A.Health = FMath::Clamp(Pose.Health / 100.f, 0.f, 1.f);
	A.bDriving = (Pose.Vehicle != nullptr && (!RideV || RideV->HasGunnerSeat())) || (Pose.Extra & EyePoseExtra::Helm);
	A.bSeated = RideV != nullptr;   // passeggero: seduto, ma con l'arma in mano
	A.bPilot = (Pose.Extra & EyePoseExtra::Helm) != 0;
	const AEyeVehicle* AnyV = Cast<AEyeVehicle>(Pose.Vehicle);
	A.bHidden = AnyV && (AnyV->IsSub() || AnyV->IsBig() || AnyV->GetKind() == EEyeVehicleKind::Mech);   // (Claude di Simo) dentro il sottomarino non si vede
	RemoteLastPos = Target;
	// (Claude di Manu) le mosse di fazione degli altri: due armi, filo del rampino, tuffo e schianto
	const uint8 Mv = Pose.Move & 15;
	A.bDual = (Pose.Move & 16) != 0;
	if ((MipClock -= Dt) <= 0.f)   // (Claude di Manu) il corpo degli altri: texture sempre intere, anche appena arrivati o visti da lontano
	{
		MipClock = 2.f;
		TArray<UPrimitiveComponent*> Ps;
		GetComponents<UPrimitiveComponent>(Ps);
		for (UPrimitiveComponent* Pc : Ps) { Pc->bForceMipStreaming = true; }
	}
	bDualGuns = A.bDual;
	if (Mv == 5) { A.bKick = true; }
	if (Mv == 8) { A.bHidden = true; }
	DrawFnordFlight(Dt, Mv == 8 && !bDead, Mv == 7, New, FRotator(0.f, PoseYaw, 0.f).Quaternion(), A.LocalVelocity.IsNearlyZero() ? FVector::ZeroVector : FRotator(0.f, PoseYaw, 0.f).RotateVector(A.LocalVelocity), false);
	UpdateBlobs(Dt);
	FEyeClassWork::Tick(this, Dt);   // (Claude di Simo) le abilita' e le armi in volo degli altri
	A.bHidden |= FEyeClassWork::Unseen(this); FEyeClassWork::CastOf(this, A.Cast, A.CastT);
	UpdateRemoteRig(Dt, A);   // (Claude di Manu) il corpo unico: le sue braccia vere, con le mosse che vede lui (EyeMelee.cpp)
	Avatar.Tick(Dt, A);
	if (bRigOut) { PlaceRig(GetActorQuat(), Dt); }
	if (AEyeTerraFX* MFX = AEyeTerraFX::Get(this))
	{
		if (Mv == 4)
		{
			FVector Hook = Pose.Hook; FQuat HT;
			AEyeTerraSpace::Rebase(this, Pose.Space, Hook, HT);
			WebLine(Avatar.GetHead() - FVector(0, 0, 35.f), Hook, 1.f, Dt);
		}
		else if (Mv == 5 && FMath::FRand() < Dt * 30.f) { MFX->Smoke(New + FVector(0, 0, 90.f), 1, 26.f, FLinearColor(0.16f, 0.12f, 0.12f), 0.7f, 10.f); }
	}
	RemoteMove = Mv;
	Avatar.SetHoles(Pose.Holes, FTransform(FRotator(0.f, PoseYaw, 0.f), GetActorLocation()));
	HitBox->SetCollisionEnabled(bDead || A.bDriving ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}

void AEyeSurvivor::SendShot(uint8 GunId, const FVector& Muzzle, const TArray<FVector>& Ends)
{
	if (!EyeNet::IsNet(this))
	{
		return;
	}
	FEyeNetShot S;
	S.Gun = GunId;
	if (GunId == 207) { S.Arsenal = (int8)Guns[3].Arsenal; }
	if (GunId < NumGuns) { S.Arsenal = (int8)Guns[GunId].Arsenal; }
	if (GunId >= EyeFactionShot::NetHoly && GunId <= EyeFactionShot::NetArm) { S.Arsenal = (int8)Current; }
	S.Muzzle = Muzzle;
	for (const FVector& E : Ends) { S.Ends.Add(E); }
	if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController()))
	{
		PC->Server_Shot(S);
	}
}

void AEyeSurvivor::SendCannonShot(const FVector& Muzzle, const FVector& Velocity)
{
	TArray<FVector> E;
	E.Add(Muzzle + Velocity);
	SendShot(201, Muzzle, E);
}

void AEyeSurvivor::Multicast_Shot_Implementation(const FEyeNetShot& Shot)
{
	if (!bRemote)
	{
		return;   // chi spara ha gia' visto e sentito tutto
	}
	if (Shot.Gun == 201)
	{
		// un cannone della nave-casa usato a mano: la palla parte anche qui
		if (Shot.Ends.Num() > 0)
		{
			if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this)) { Sp->FireCannonball(Shot.Muzzle, FVector(Shot.Ends[0]) - FVector(Shot.Muzzle), true); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Shot.Muzzle, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.15f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), Shot.Muzzle, 1.f, 1.f, 12000.f); }
		}
		return;
	}
	if (Shot.Gun >= PowerNetBase && Shot.Gun < PowerNetBase + EyeItems::P_Num)
	{
		PlayRemotePower(Shot.Gun - PowerNetBase, Shot.Muzzle, Shot.Ends.Num() > 0 ? FVector(Shot.Ends[0]) : FVector(Shot.Muzzle));
		return;
	}
	if (Shot.Gun == AEyeTripRide::NetHit) { AEyeTripRide::Heard(Shot); return; }   // (Claude di Simo) la torretta di un mezzo di squadra
	if (Shot.Gun == AEyeTripGate::NetTake) { AEyeTripGate::Heard(this, Shot); return; }
	if (Shot.Gun == FEyeTrip::Net || Shot.Gun == FEyeTrip::Net + 1) { FEyeTrip::Heard(this, Shot); return; }
	if (Shot.Gun >= FEyeClassWork::Net && Shot.Gun <= FEyeClassWork::NetLast) { FEyeClassWork::Heard(this, Shot); return; }   // (Claude di Simo) l'abilita' di una classe
	if (Shot.Gun >= EyeFactionShot::NetHoly && Shot.Gun <= EyeFactionShot::NetArm) { RiteHeard(Shot); return; }
	if (Shot.Gun == 207) { RigHeard(Shot); return; }   // (Claude di Manu) la mossa precisa: la fa lo stesso corpo
	if (Shot.Gun >= 202 && Shot.Gun <= 206)   // (Claude di Manu) pugni e calci
	{
		Avatar.Melee(Shot.Gun - 202);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), GetActorLocation(), 0.7f, 1.15f, 2500.f); }
		return;
	}
	if (Shot.Gun == 3 || Shot.Gun == 200)
	{
		Avatar.Swing();
		RigHeard(Shot);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("swing"), GetActorLocation(), 0.7f, 1.f, 2500.f); }
		return;
	}
	Avatar.Shot(Shot.Gun);
	const FVector Muzzle = Avatar.GetMuzzle();
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (FX)
	{
		for (const FVector_NetQuantize& E : Shot.Ends)
		{
			FX->Tracer(Muzzle, E, Shot.Gun == 5 ? FLinearColor(0.3f, 1.f, 0.4f) : (Shot.Gun == 6 ? FLinearColor(1.f, 0.45f, 0.1f) : FLinearColor(1.f, 0.75f, 0.35f)), Shot.Gun == 6 ? 9000.f : 32000.f, Shot.Ends.Num() > 1 ? 1.6f : 2.4f);
		}
		FX->Flash(Muzzle, FLinearColor(1.f, 0.6f, 0.25f), 8.f, 900.f, 0.06f);
		FX->Smoke(Muzzle, 2, 8.f, FLinearColor(0.25f, 0.24f, 0.22f), 0.9f, 50.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(EyeArsenal::ShotSound(Shot.Arsenal, FMath::Clamp((int32)Shot.Gun, 0, NumGuns - 1)), Muzzle, 1.f, FMath::FRandRange(0.97f, 1.03f), 20000.f);
	}
}

// ----------------------------------------------------------------------
// Braccia e gambe: un colpo forte le stacca. La siringa (H) le riattacca.
// ----------------------------------------------------------------------
void AEyeSurvivor::HurtLimb(int32 Limb, float Damage)
{
	if (Limb < 0 || Limb > 3 || (LostLimbs & (1 << Limb)))
	{
		return;
	}
	// (Claude di Simo, scelto da Simo) in due tempi: prima salta il guscio e si vede cosa c'e' sotto, poi un altro colpo li' stacca l'arto
	if (!HurtShell(Limb, Damage)) { LoseLimb(Limb); }
}

bool AEyeSurvivor::HurtShell(int32 Part, float Damage)
{
	const uint8 Bit = (uint8)(1 << Part);
	const float Now = GetWorld()->GetTimeSeconds();
	if (BareParts & Bit) { return Now - BareAt[Part] < 0.8f || Damage < 1.f; }   // la stessa raffica non fa tutte e due le cose
	ShellHurt[Part] += Damage;
	if (ShellHurt[Part] < 14.f) { return true; }
	BareParts |= Bit;
	BareAt[Part] = Now;
	Trauma = FMath::Min(1.f, Trauma + 0.35f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(Faction == 1 ? TEXT("glass_hit") : TEXT("metal_break"), 0.8f, 0.9f); }
	return true;
}

void AEyeSurvivor::LoseLimb(int32 Limb)
{
	const uint8 Bit = (uint8)(1 << Limb);   // 1 braccio sx, 2 braccio dx, 4 gamba sx, 8 gamba dx
	if (LostLimbs & Bit)
	{
		return;
	}
	LostLimbs |= Bit;
	static const TCHAR* Names[4] = { TEXT("IL BRACCIO SINISTRO"), TEXT("IL BRACCIO DESTRO"), TEXT("LA GAMBA SINISTRA"), TEXT("LA GAMBA DESTRA") };
	ShowMessage(FString::Printf(TEXT("HAI PERSO %s! SANGUINI: %s"), Names[Limb], *EyeBleeding::HowTo(Faction)), 5.f, true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector At = GetActorLocation() + FVector(0, 0, Limb < 2 ? 120.f : 50.f);
		FX->Blood(At, FVector::UpVector, 30, 500.f);
		if (Bit == EyeLimb::ArmR)
		{
			// l'arma cade per terra
			FX->Gib(GetEye() + Camera->GetForwardVector() * 40.f - FVector(0, 0, 30.f), Camera->GetForwardVector() * 150.f + FVector(0, 0, 100.f), FVector(40.f, 6.f, 10.f), FLinearColor(0.03f, 0.03f, 0.035f), FQuat(GetActorRotation()), 20.f);
		}
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("gib"), 1.f); }
	Trauma = 1.f;
	if (Bit == EyeLimb::ArmR) { ReloadTimer = 0.f; }
	RefreshViewModel();
}

void AEyeSurvivor::RestoreLimbs()
{
	Holes.Reset();
	const bool bHad = LostLimbs != 0;
	LostLimbs = 0;
	BareParts = 0;
	for (float& H : ShellHurt) { H = 0.f; }
	for (float& L : LimbHealth) { L = 45.f; }
	if (bHad)
	{
		RefreshViewModel();
		ShowMessage(TEXT("BRACCIA E GAMBE DI NUOVO A POSTO"), 2.f);
	}
}

void AEyeSurvivor::ApplyLimbsToInput()
{
	if (LostLimbs == 0)
	{
		return;
	}
	const int32 Legs = ((LostLimbs & EyeLimb::LegL) ? 0 : 1) + ((LostLimbs & EyeLimb::LegR) ? 0 : 1);
	if (Legs < 2)
	{
		In.bSprint = false;
		In.Move *= Legs == 1 ? 0.55f : 0.3f;
		if (Legs == 1)
		{
			// una gamba sola: si va a saltelli
			if (In.Move.SizeSquared() > 0.01f && MoveState.bGround) { In.bJump = true; In.bJumpPressed = true; }
		}
		else
		{
			// nessuna gamba: si striscia
			In.bCrouch = true;
			In.bJump = false;
			In.bJumpPressed = false;
		}
	}
	if (LostLimbs & EyeLimb::ArmR)
	{
		In.bFire = false;
		In.bFirePressed = false;
		In.bReload = false;
		In.bGrenade = false;
	}
	if (LostLimbs & EyeLimb::ArmL)
	{
		In.bAim = false;
	}
}

// ----------------------------------------------------------------------
// Il modello in prima persona: blocchi, nessun modello importato
// ----------------------------------------------------------------------
USceneComponent* AEyeSurvivor::Part(USceneComponent* Parent, const FVector& Loc, const FRotator& Rot)
{
	USceneComponent* S = NewObject<USceneComponent>(this);
	S->SetupAttachment(Parent);
	S->SetRelativeLocationAndRotation(Loc, Rot);
	S->RegisterComponent();
	return S;
}

UStaticMeshComponent* AEyeSurvivor::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Rough, float Metal, float Emissive, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	EyeAssets::Smooth(M);   // (Claude di Manu) l'arma e le mani si guardano da vicino: spigoli smussati veri, niente cubetti disegnati
	M->RegisterComponent();
	if (BuildTag > 0) { SkinRecs.Add({ M, Color, Emissive, Rough, Metal, BuildTag }); }   // FAZIONI: si ricolora per fazione
	// i pezzi del vestito: l'armadio del ragno li ricolora
	if (Color == Glove) { GloveParts.Add(M); }
	else if (Color == Sleeve || Color == Sleeve * 0.8f) { SleeveParts.Add(M); }
	return M;
}

UStaticMeshComponent* AEyeSurvivor::Cyl(USceneComponent* Parent, const FVector& Loc, float Len, float Dia, const FLinearColor& Color, float Rough, float Metal, float Emissive, const FRotator& Rot)
{
	// un cilindro steso lungo X del pezzo (Rot gira l'asse)
	const FRotator R = (Rot.Quaternion() * FRotator(90.f, 0.f, 0.f).Quaternion()).Rotator();
	return Box(Parent, Loc, FVector(Dia, Dia, Len), Color, Rough, Metal, Emissive, R, TEXT("Cylinder"));
}

FVector AEyeSurvivor::GunToView(const FVector& WorldPos) const
{
	// le armi si disegnano con un campo visivo loro (GunFov): un punto dell'arma (la bocca) appare sullo
	// schermo dove, col campo visivo della camera, starebbe questo punto (stessa profondita')
	if (!Camera || bRigOut) { return WorldPos; }   // (Claude di Manu) sul corpo visto da fuori e' gia' nel posto giusto
	const FTransform CT = Camera->GetComponentTransform();
	FVector L = CT.InverseTransformPosition(WorldPos);
	const float K = FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(GunFov * 0.5f));
	L.Y *= K;
	L.Z *= K;
	return CT.TransformPosition(L);
}

void AEyeSurvivor::BuildHands(USceneComponent* Gun, const FVector& Grip, const FVector& Fore, float ForeR)
{
	const uint8 OldTag = BuildTag;
	BuildTag = 2;
	const FLinearColor Knuckle = Glove * 1.6f;
	// --- Mano destra: stretta sull'impugnatura, indice sul grilletto, pollice sopra ---
	USceneComponent* R = Part(Gun, Grip, FRotator(-15, 0, 0));
	Box(R, FVector(-0.6f, 2.4f, 0.4f), FVector(5.6f, 1.8f, 7.2f), Glove, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // il dorso
	Box(R, FVector(-1.6f, 0.f, 0.6f), FVector(3.f, 4.6f, 7.f), Glove, 0.85f);                                                          // il palmo dietro
	for (int32 f = 0; f < 3; ++f)
	{
		// medio, anulare, mignolo: avvolgono il davanti dell'impugnatura
		const float Z = -0.8f - f * 2.05f;
		Cyl(R, FVector(2.3f, 0.6f, Z), 4.4f, 1.85f, Glove, 0.85f, 0.f, 0.f, FRotator(0, 90, 0));
		Box(R, FVector(2.6f, -1.5f, Z), FVector(1.9f, 1.4f, 1.8f), Knuckle, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	Cyl(R, FVector(3.4f, -0.2f, 2.3f), 4.2f, 1.6f, Glove, 0.85f, 0.f, 0.f, FRotator(-10, 0, 0));   // l'indice sul grilletto
	Cyl(R, FVector(1.2f, -2.1f, 3.0f), 4.6f, 1.75f, Glove, 0.85f, 0.f, 0.f, FRotator(0, -8, 0));   // il pollice
	// il polso e l'avambraccio, verso il basso a destra
	USceneComponent* RA = Part(R, FVector(-2.5f, 3.f, -1.5f), FRotator(12, -16, 0));
	Cyl(RA, FVector(-1.5f, 0.f, 0.f), 4.f, 6.2f, Bandage, 0.95f);
	Box(RA, FVector(-1.f, 3.f, 0.8f), FVector(2.4f, 0.8f, 2.6f), DryBlood, 0.9f);
	Cyl(RA, FVector(-13.f, 0.f, 0.f), 20.f, 7.6f, Sleeve, 0.95f);
	Cyl(RA, FVector(-3.6f, 0.f, 0.f), 1.6f, 8.2f, Sleeve * 0.8f, 0.95f);   // il polsino arrotolato
	// --- Mano sinistra: regge la canna da sotto, dita sul fianco destro, pollice a sinistra ---
	USceneComponent* L = Part(Gun, Fore);
	Box(L, FVector(0.f, 0.f, -ForeR - 1.1f), FVector(7.4f, 5.2f, 2.6f), Glove, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	for (int32 f = 0; f < 4; ++f)
	{
		const float X = 2.6f - f * 1.75f;
		Cyl(L, FVector(X, ForeR + 0.7f, -ForeR * 0.2f), 4.2f, 1.6f, Glove, 0.85f, 0.f, 0.f, FRotator(80, 0, 0));
		Box(L, FVector(X, ForeR + 0.4f, ForeR * 0.6f), FVector(1.6f, 1.5f, 1.6f), Knuckle, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	Cyl(L, FVector(1.f, -ForeR - 0.8f, 0.2f), 5.4f, 1.7f, Glove, 0.85f, 0.f, 0.f, FRotator(8, 6, 0));   // il pollice
	USceneComponent* LA = Part(L, FVector(-2.f, -2.f, -ForeR - 2.f), FRotator(24, 30, 0));
	Cyl(LA, FVector(-1.5f, 0.f, 0.f), 3.6f, 5.8f, Glove, 0.85f);
	Cyl(LA, FVector(-13.f, 0.f, 0.f), 22.f, 7.2f, Sleeve, 0.95f);
	Cyl(LA, FVector(-3.4f, 0.f, 0.f), 1.6f, 7.8f, Sleeve * 0.8f, 0.95f);
	HandBones.Add({ R, 0 });
	HandBones.Add({ RA, 1 });
	HandBones.Add({ L, 2 });
	HandBones.Add({ LA, 3 });
	BuildTag = OldTag;
}

/** (Claude di Manu) il piccone con le sue mani: anche sul corpo degli altri giocatori, che non hanno le altre armi in prima persona. */
void AEyeSurvivor::BuildPick()
{
	const uint8 OldTag = BuildTag;
	BuildTag = 1;
	const FLinearColor Blued(0.055f, 0.058f, 0.066f);
	const FLinearColor WoodL(0.2f, 0.085f, 0.035f);
	const FLinearColor WoodD(0.11f, 0.045f, 0.018f);
	const FLinearColor Worn(0.16f, 0.16f, 0.17f);   // l'acciaio consumato sugli spigoli
	const float TanH = FMath::Tan(FMath::DegreesToRadians(GunFov * 0.5f));
	auto HipAt = [TanH](float Sx, float Sy, float Dist) { return FVector(Dist, Sx * Dist * TanH, Sy * Dist * TanH / 1.7778f); };
	// --- Piccone: manico tondo di frassino col nastro, testa forgiata a punta e a scalpello ---
	{
		FEyeGun& G = Guns[3];
		G.Name = TEXT("PICCONE");
		G.Mag = G.Ammo = 0; G.Reserve = 0; G.MaxReserve = 0;
		G.Rate = 2.4f; G.Damage = 55.f; G.Recoil = 0.f; G.bMelee = true;
		G.Hip = HipAt(0.36f, -0.7f, 34.f); G.Ads = G.Hip;
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		G.Moving = Part(M, FVector::ZeroVector);
		Box(G.Moving, FVector(6, 0, 10), FVector(3.3f, 3.3f, 46.f), WoodL, 0.55f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // il manico
		for (int32 i = 0; i < 5; ++i) { Box(G.Moving, FVector(6, 0, -10.f + i * 1.6f), FVector(3.6f, 3.6f, 1.2f), FLinearColor(0.07f, 0.06f, 0.05f), 0.9f, 0.f, 0.f, FRotator(0, 0, i % 2 ? 6.f : -6.f), TEXT("Cylinder")); }
		Box(G.Moving, FVector(6, 0, -13.5f), FVector(3.8f, 3.8f, 2.f), WoodD, 0.6f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		PickHead.Add(Box(G.Moving, FVector(9, 0, 31), FVector(7.f, 4.6f, 6.f), Blued * 2.f, 0.4f, 1.f));                                   // l'occhio
		PickHead.Add(Box(G.Moving, FVector(9, 0, 34.2f), FVector(3.6f, 3.6f, 0.8f), WoodD, 0.6f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder")));  // il cuneo
		PickHead.Add(Box(G.Moving, FVector(22, 0, 32), FVector(3.6f, 3.f, 24.f), Blued * 2.f, 0.35f, 1.f, 0.f, FRotator(-96, 0, 0), TEXT("Cone")));     // la punta
		PickHead.Add(Box(G.Moving, FVector(26, 0, 31.6f), FVector(1.4f, 1.6f, 10.f), Worn * 1.6f, 0.25f, 1.f, 0.f, FRotator(-96, 0, 0), TEXT("Cone"))); // il filo lucido
		PickHead.Add(Box(G.Moving, FVector(-3, 0, 32), FVector(5.f, 4.f, 14.f), Blued * 2.f, 0.35f, 1.f, 0.f, FRotator(84, 0, 0), TEXT("Cone")));        // lo scalpello
		// ARSENALE: la lama di luce (spade laser), spenta finche' non la scegli
		Blade = Box(G.Moving, FVector(6, 0, 56), FVector(2.6f, 2.6f, 62.f), FLinearColor(0.25f, 0.55f, 1.f), 0.2f, 0.f, 25.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Blade->SetHiddenInGame(true);
		G.Muzzle = Part(G.Moving, FVector(30, 0, 31));
		BuildHands(G.Moving, FVector(6, 0, -4), FVector(6, 0, 12), 1.7f);
	}
	BuildTag = OldTag;
}

void AEyeSurvivor::BuildViewModel()
{
	BuildTag = 1;   // FAZIONI: i pezzi delle armi (Terra/EyeSurvivorFaction.cpp)
	// colori: acciaio brunito, acciaio fosfatato, legno, polimero, ottone, il buio della canna
	const FLinearColor Blued(0.055f, 0.058f, 0.066f);
	const FLinearColor Park(0.075f, 0.072f, 0.066f);
	const FLinearColor Poly(0.028f, 0.03f, 0.028f);
	const FLinearColor WoodL(0.2f, 0.085f, 0.035f);
	const FLinearColor WoodD(0.11f, 0.045f, 0.018f);
	const FLinearColor Brass(0.62f, 0.42f, 0.16f);
	const FLinearColor Bore(0.004f, 0.004f, 0.004f);
	const FLinearColor Worn(0.16f, 0.16f, 0.17f);   // l'acciaio consumato sugli spigoli
	// dove sta l'arma a riposo: un punto dello schermo (x, y in -1..1) a una certa distanza
	const float TanH = FMath::Tan(FMath::DegreesToRadians(GunFov * 0.5f));
	auto HipAt = [TanH](float Sx, float Sy, float Dist) { return FVector(Dist, Sx * Dist * TanH, Sy * Dist * TanH / 1.7778f); };

	// --- Rivoltella: tamburo a sei colpi, canna con la bindella, calcio di noce ---
	{
		FEyeGun& G = Guns[0];
		G.Name = TEXT("RIVOLTELLA");
		G.Mag = G.Ammo = 6; G.Reserve = 30; G.MaxReserve = 48;
		G.Rate = 3.2f; G.Damage = 110.f; G.Spread = 0.5f; G.BlockDamage = 3; G.Recoil = 6.5f;
		G.ReloadTime = 0.38f; G.bShellByShell = true; G.Sound = TEXT("arm_rivoltella");
		G.Hip = HipAt(0.34f, -0.62f, 34.f); G.Ads = FVector(25.f, 0.f, -4.6f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Box(M, FVector(0.5f, 0, 0), FVector(11.f, 2.9f, 6.f), Blued, 0.28f, 1.f);                    // il castello
		Box(M, FVector(1.5f, 0, 3.4f), FVector(10.f, 2.4f, 1.4f), Blued, 0.28f, 1.f);                // il ponte
		Box(M, FVector(1.5f, 0, 4.0f), FVector(10.f, 1.2f, 0.3f), Worn, 0.3f, 1.f);
		Cyl(M, FVector(14.f, 0, 1.6f), 16.f, 2.3f, Blued, 0.25f, 1.f);                             // la canna
		Box(M, FVector(14.f, 0, 2.9f), FVector(16.f, 1.0f, 0.8f), Blued, 0.25f, 1.f);              // la bindella
		Cyl(M, FVector(12.5f, 0, -0.3f), 13.f, 1.7f, Blued, 0.3f, 1.f);                            // la guaina dell'estrattore
		Cyl(M, FVector(22.05f, 0, 1.6f), 0.3f, 1.3f, Bore, 1.f);                                   // la bocca, buia
		Cyl(M, FVector(22.f, 0, 1.6f), 0.4f, 2.35f, Worn, 0.3f, 1.f);
		Box(M, FVector(21.f, 0, 3.9f), FVector(1.4f, 0.5f, 1.4f), Blued, 0.3f, 1.f);              // mirino
		Box(M, FVector(21.5f, 0, 4.45f), FVector(0.3f, 0.52f, 0.3f), FLinearColor(0.9f, 0.4f, 0.05f), 0.4f, 0.f, 2.f);
		// MIRA VERA: l'occhio sta a 4,6 sopra il castello; il mirino arriva li' e la tacca e' aperta al centro
		for (int32 s : { -1, 1 }) { Box(M, FVector(-3.f, s * 0.85f, 4.3f), FVector(1.2f, 0.5f, 1.0f), Blued, 0.3f, 1.f); } // la tacca
		G.Moving = Part(M, FVector(3.4f, 0, 0.9f));
		Cyl(G.Moving, FVector::ZeroVector, 6.4f, 6.f, Blued * 1.3f, 0.22f, 1.f);
		for (int32 i = 0; i < 6; ++i)
		{
			USceneComponent* Fl = Part(G.Moving, FVector::ZeroVector, FRotator(0, 0, i * 60.f + 30.f));
			Cyl(Fl, FVector(0, 0, 2.75f), 5.2f, 1.1f, Blued * 0.5f, 0.3f, 1.f);                     // le scanalature
			USceneComponent* Ch = Part(G.Moving, FVector::ZeroVector, FRotator(0, 0, i * 60.f));
			Cyl(Ch, FVector(3.22f, 0, 1.75f), 0.1f, 1.2f, Bore, 1.f);                              // le camere
			Cyl(Ch, FVector(-3.22f, 0, 1.75f), 0.1f, 1.25f, Brass, 0.35f, 1.f);                    // i fondelli
		}
		Box(M, FVector(-4.8f, 0, 2.3f), FVector(2.2f, 1.2f, 2.4f), Blued, 0.3f, 1.f, 0.f, FRotator(-25, 0, 0));   // il cane (sotto la linea di mira)
		Box(M, FVector(-6.1f, 0, 3.2f), FVector(1.8f, 1.4f, 0.7f), Worn, 0.5f, 1.f, 0.f, FRotator(-10, 0, 0));
		Box(M, FVector(2.6f, 0, -5.4f), FVector(6.2f, 0.9f, 0.7f), Blued, 0.3f, 1.f);              // il ponticello
		Box(M, FVector(5.5f, 0, -4.3f), FVector(0.7f, 0.9f, 2.6f), Blued, 0.3f, 1.f, 0.f, FRotator(15, 0, 0));
		Box(M, FVector(1.8f, 0, -3.8f), FVector(0.8f, 0.7f, 2.8f), Worn, 0.3f, 1.f, 0.f, FRotator(18, 0, 0));    // il grilletto
		Box(M, FVector(-3.8f, 0, -6.6f), FVector(4.6f, 3.3f, 9.4f), WoodL, 0.45f, 0.f, 0.f, FRotator(-18, 0, 0)); // il calcio
		Box(M, FVector(-5.5f, 0, -11.f), FVector(4.9f, 3.3f, 2.6f), WoodL, 0.45f, 0.f, 0.f, FRotator(-18, 0, 0), TEXT("Sphere"));
		Box(M, FVector(-1.6f, 0, -6.4f), FVector(1.0f, 3.5f, 8.6f), Blued, 0.3f, 1.f, 0.f, FRotator(-18, 0, 0));  // la cinghia d'acciaio
		for (int32 s : { -1, 1 })
		{
			Cyl(M, FVector(-3.6f, s * 1.68f, -6.4f), 0.1f, 2.2f, WoodD, 0.5f, 0.f, 0.f, FRotator(0, 90, 0));    // il medaglione
			Box(M, FVector(-0.5f, s * 1.5f, 1.2f), FVector(0.6f, 0.2f, 0.6f), Worn, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // le viti
		}
		G.Muzzle = Part(M, FVector(22.4f, 0, 1.6f));
		BuildHands(M, FVector(-3.8f, 0, -6.6f), FVector(4.f, 0, -6.6f), 2.f);
	}
	// --- Fucile a pompa: canna lunga con bindella, serbatoio tubolare, pompa di legno, cartucce sul fianco ---
	{
		FEyeGun& G = Guns[1];
		G.Name = TEXT("FUCILE A POMPA");
		G.Mag = G.Ammo = 6; G.Reserve = 24; G.MaxReserve = 40;
		G.Rate = 1.6f; G.Pellets = 9; G.Damage = 36.f; G.Spread = 4.5f; G.BlockDamage = 1; G.Recoil = 8.f;
		G.ReloadTime = 0.42f; G.bPump = true; G.bShellByShell = true; G.Sound = TEXT("arm_pompa");
		G.Hip = HipAt(0.3f, -0.58f, 36.f); G.Ads = FVector(26.f, 0.f, -4.2f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Box(M, FVector(0, 0, 0.2f), FVector(20.f, 4.f, 6.6f), Blued, 0.3f, 1.f);                      // il castello
		Box(M, FVector(0, 0, 3.6f), FVector(20.f, 3.4f, 0.6f), Blued * 1.2f, 0.3f, 1.f);
		Box(M, FVector(3.f, 2.02f, 1.f), FVector(7.f, 0.1f, 2.6f), Bore, 1.f);                         // la finestra
		Box(M, FVector(3.f, 2.06f, 1.f), FVector(6.f, 0.1f, 0.4f), Worn, 0.4f, 1.f);
		Box(M, FVector(-6.f, 0, 3.95f), FVector(5.f, 1.6f, 0.4f), Bore, 1.f);                          // la scanalatura di mira
		Cyl(M, FVector(34.f, 0, 1.9f), 48.f, 2.7f, Blued, 0.25f, 1.f);                                // la canna
		Box(M, FVector(34.f, 0, 3.4f), FVector(48.f, 0.9f, 0.4f), Blued, 0.3f, 1.f);                  // la bindella
		for (int32 i = 0; i < 9; ++i) { Box(M, FVector(13.f + i * 5.2f, 0, 3.2f), FVector(0.6f, 0.9f, 0.6f), Blued * 0.6f, 0.4f, 1.f); }
		Cyl(M, FVector(58.05f, 0, 1.9f), 0.3f, 1.9f, Bore, 1.f);
		Box(M, FVector(57.4f, 0, 3.8f), FVector(0.8f, 0.8f, 0.8f), Brass, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere")); // la perlina
		Cyl(M, FVector(27.f, 0, -1.75f), 34.f, 2.5f, Blued, 0.3f, 1.f);                               // il serbatoio
		Cyl(M, FVector(44.4f, 0, -1.75f), 1.0f, 2.7f, Worn, 0.35f, 1.f);
		Box(M, FVector(42.f, 0, 0.1f), FVector(1.4f, 3.0f, 5.6f), Blued, 0.3f, 1.f);                  // la fascetta
		G.Moving = Part(M, FVector(22.f, 0, -1.9f));
		Cyl(G.Moving, FVector::ZeroVector, 16.f, 4.8f, WoodL, 0.45f);                                 // la pompa
		for (int32 i = 0; i < 6; ++i) { Cyl(G.Moving, FVector(-5.5f + i * 2.2f, 0, 0), 0.7f, 4.95f, WoodD, 0.6f); }
		for (int32 s : { -1, 1 }) { Box(G.Moving, FVector(-10.f, s * 2.1f, 0.8f), FVector(9.f, 0.3f, 0.8f), Blued, 0.3f, 1.f); }   // le aste
		Box(M, FVector(-21.f, 0, -3.f), FVector(24.f, 3.8f, 6.2f), WoodL, 0.45f, 0.f, 0.f, FRotator(8, 0, 0));        // il calcio
		Box(M, FVector(-21.f, 0, -0.4f), FVector(22.f, 3.0f, 2.f), WoodL * 1.1f, 0.45f, 0.f, 0.f, FRotator(8, 0, 0), TEXT("Sphere"));
		Box(M, FVector(-33.2f, 0, -4.6f), FVector(1.8f, 4.1f, 8.f), Poly, 0.9f, 0.f, 0.f, FRotator(8, 0, 0));         // il calciolo di gomma
		Box(M, FVector(-8.5f, 0, -5.2f), FVector(5.f, 3.4f, 8.f), WoodL, 0.45f, 0.f, 0.f, FRotator(-25, 0, 0));       // l'impugnatura
		Box(M, FVector(-1.5f, 0, -4.5f), FVector(7.f, 1.f, 0.8f), Blued, 0.3f, 1.f);                                 // il ponticello
		Box(M, FVector(-1.f, 0, -3.6f), FVector(0.8f, 0.7f, 2.4f), Worn, 0.3f, 1.f, 0.f, FRotator(15, 0, 0));
		for (int32 i = 0; i < 4; ++i)
		{
			// le cartucce di scorta sul fianco sinistro: rosse col fondello d'ottone
			Cyl(M, FVector(-5.f + i * 2.6f, -2.5f, 0.6f), 4.6f, 2.f, FLinearColor(0.32f, 0.025f, 0.02f), 0.6f, 0.f, 0.f, FRotator(-90, 0, 0));
			Cyl(M, FVector(-5.f + i * 2.6f, -2.5f, -2.2f), 1.2f, 2.1f, Brass, 0.3f, 1.f, 0.f, FRotator(-90, 0, 0));
		}
		Box(M, FVector(-5.f + 1.5f * 2.6f, -1.85f, 0.f), FVector(11.f, 0.6f, 4.f), Poly, 0.8f);
		G.Muzzle = Part(M, FVector(58.5f, 0, 1.9f));
		BuildHands(M, FVector(-8.5f, 0, -5.2f), FVector(22.f, 0, -1.9f), 2.4f);
	}
	// --- Mitra: castello fosfatato, slitta, paramano forato, caricatore curvo, calcio a stampella ---
	{
		FEyeGun& G = Guns[2];
		G.Name = TEXT("MITRA");
		G.Mag = G.Ammo = 30; G.Reserve = 90; G.MaxReserve = 210;
		G.Rate = 10.f; G.Damage = 34.f; G.Spread = 1.4f; G.BlockDamage = 1; G.Recoil = 1.7f;
		G.ReloadTime = 2.1f; G.bAuto = true; G.Sound = TEXT("arm_mitra");
		G.Hip = HipAt(0.3f, -0.6f, 35.f); G.Ads = FVector(22.f, 0.f, -5.1f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Box(M, FVector(0, 0, 1.f), FVector(24.f, 3.4f, 3.6f), Park, 0.55f, 0.7f);                     // il castello alto
		Box(M, FVector(-1.f, 0, -2.2f), FVector(16.f, 3.f, 3.f), Park * 0.9f, 0.55f, 0.7f);           // il castello basso
		Box(M, FVector(3.f, 1.72f, 1.2f), FVector(6.f, 0.1f, 1.8f), Bore, 1.f);                       // la finestra
		Box(M, FVector(4.f, 0, 3.3f), FVector(26.f, 2.f, 1.f), Park * 0.8f, 0.6f, 0.7f);              // la slitta
		for (int32 i = 0; i < 10; ++i) { Box(M, FVector(-8.f + i * 2.6f, 0, 3.95f), FVector(1.2f, 2.1f, 0.5f), Park * 0.8f, 0.6f, 0.7f); }
		Cyl(M, FVector(21.f, 0, 0.7f), 16.f, 4.5f, Poly, 0.85f);                                      // il paramano
		for (int32 i = 0; i < 5; ++i)
		{
			for (int32 s : { -1, 1 }) { Box(M, FVector(15.f + i * 3.f, s * 2.15f, 0.7f), FVector(1.6f, 0.3f, 0.9f), Bore, 1.f); }
		}
		Cyl(M, FVector(34.f, 0, 0.8f), 14.f, 1.6f, Park, 0.4f, 0.9f);                                // la canna
		Cyl(M, FVector(42.f, 0, 0.8f), 4.f, 2.3f, Park * 0.7f, 0.5f, 0.9f);                          // lo spegnifiamma
		for (int32 i = 0; i < 4; ++i)
		{
			USceneComponent* Sl = Part(M, FVector(42.4f, 0, 0.8f), FRotator(0, 0, i * 90.f));
			Box(Sl, FVector(0, 0, 1.12f), FVector(2.6f, 0.5f, 0.1f), Bore, 1.f);
		}
		Cyl(M, FVector(44.05f, 0, 0.8f), 0.2f, 1.f, Bore, 1.f);
		Box(M, FVector(27.f, 0, 3.4f), FVector(1.6f, 1.8f, 1.8f), Park, 0.55f, 0.7f);                 // la base del mirino
		Box(M, FVector(27.f, 0, 4.5f), FVector(0.6f, 0.5f, 1.2f), Park, 0.55f, 0.7f);                 // il mirino
		// la diottra: un anello VUOTO (l'occhio a 5,1 ci guarda dentro), e le orecchie ai lati del mirino
		for (int32 s : { -1, 1 })
		{
			Box(M, FVector(-6.f, s * 1.15f, 5.0f), FVector(1.4f, 0.6f, 2.4f), Park, 0.55f, 0.7f);
			Box(M, FVector(27.f, s * 1.1f, 4.8f), FVector(1.2f, 0.4f, 1.4f), Park, 0.55f, 0.7f);
		}
		Box(M, FVector(-6.f, 0, 4.25f), FVector(1.4f, 2.9f, 0.5f), Park, 0.55f, 0.7f);
		Box(M, FVector(-6.f, 0, 6.0f), FVector(1.4f, 2.9f, 0.4f), Park, 0.55f, 0.7f);
		Box(M, FVector(-8.f, 2.0f, 2.f), FVector(2.f, 1.2f, 1.f), Worn, 0.4f, 1.f);                  // la manetta d'armamento
		G.Moving = Part(M, FVector(4.f, 0, -3.5f));
		Box(G.Moving, FVector(0.5f, 0, -4.f), FVector(5.4f, 2.6f, 8.6f), Park * 1.2f, 0.5f, 0.8f, 0.f, FRotator(12, 0, 0));    // il caricatore
		Box(G.Moving, FVector(2.6f, 0, -11.f), FVector(5.4f, 2.6f, 7.f), Park * 1.2f, 0.5f, 0.8f, 0.f, FRotator(26, 0, 0));
		Box(G.Moving, FVector(4.4f, 0, -14.6f), FVector(6.f, 3.f, 1.f), Poly, 0.8f, 0.f, 0.f, FRotator(30, 0, 0));
		for (int32 i = 0; i < 4; ++i) { Box(G.Moving, FVector(0.8f + i * 0.6f, 1.32f, -4.f - i * 2.4f), FVector(3.4f, 0.1f, 0.5f), Park * 0.7f, 0.5f, 0.8f, 0.f, FRotator(18, 0, 0)); }
		Box(M, FVector(-7.f, 0, -6.f), FVector(4.f, 3.2f, 8.4f), Poly, 0.85f, 0.f, 0.f, FRotator(-20, 0, 0));        // l'impugnatura
		for (int32 i = 0; i < 3; ++i) { Box(M, FVector(-5.f - i * 0.9f, 0, -4.f - i * 2.4f), FVector(0.8f, 3.3f, 1.2f), Poly * 1.4f, 0.9f, 0.f, 0.f, FRotator(-20, 0, 0), TEXT("Sphere")); }
		Box(M, FVector(-2.5f, 0, -4.6f), FVector(6.f, 1.f, 0.7f), Park, 0.55f, 0.7f);
		Box(M, FVector(-2.5f, 0, -3.6f), FVector(0.8f, 0.7f, 2.2f), Worn, 0.4f, 1.f, 0.f, FRotator(15, 0, 0));
		for (int32 s : { -1, 1 }) { Cyl(M, FVector(-14.f, s * 1.3f, 0.f), 16.f, 0.9f, Park, 0.5f, 0.8f, 0.f, FRotator(-4, 0, 0)); }   // la stampella
		Box(M, FVector(-22.5f, 0, -1.4f), FVector(1.3f, 3.4f, 8.f), Poly, 0.85f);
		Box(M, FVector(-17.f, 0, 1.6f), FVector(8.f, 2.6f, 1.6f), Poly, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		G.Muzzle = Part(M, FVector(44.5f, 0, 0.8f));
		BuildHands(M, FVector(-7.f, 0, -6.f), FVector(21.f, 0, 0.7f), 2.3f);
	}
	BuildPick();
	// --- Fucile di precisione: canna pesante, freno di bocca, cannocchiale vero, otturatore a pomello ---
	{
		FEyeGun& G = Guns[4];
		G.Name = TEXT("PRECISIONE");
		G.Mag = G.Ammo = 5; G.Reserve = 10; G.MaxReserve = 40;
		G.Rate = 0.9f; G.Damage = 300.f; G.Spread = 0.08f; G.BlockDamage = 4; G.Recoil = 12.f;
		G.ReloadTime = 2.6f; G.bScope = true; G.bOwned = true; G.Sound = TEXT("arm_cecchino");
		G.Hip = HipAt(0.3f, -0.58f, 38.f); G.Ads = FVector(13.f, 0.f, -6.f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Cyl(M, FVector(0, 0, 0.4f), 26.f, 4.f, Blued, 0.25f, 1.f);                                    // il castello
		Cyl(M, FVector(30.f, 0, 0.4f), 22.f, 2.7f, Blued, 0.25f, 1.f);                               // la canna, grossa
		Cyl(M, FVector(53.f, 0, 0.4f), 26.f, 2.1f, Blued, 0.25f, 1.f);
		Cyl(M, FVector(69.f, 0, 0.4f), 6.f, 3.3f, Blued * 0.8f, 0.35f, 1.f);                         // il freno di bocca
		for (int32 i = 0; i < 3; ++i) { for (int32 s : { -1, 1 }) { Box(M, FVector(67.5f + i * 1.6f, s * 1.62f, 0.4f), FVector(0.9f, 0.1f, 1.8f), Bore, 1.f); } }
		Cyl(M, FVector(72.05f, 0, 0.4f), 0.2f, 1.f, Bore, 1.f);
		Cyl(M, FVector(4.f, 0, 6.f), 22.f, 3.f, Poly, 0.4f, 0.6f);                                   // il cannocchiale
		Cyl(M, FVector(17.f, 0, 6.f), 4.f, 3.4f, Poly, 0.4f, 0.6f, 0.f, FRotator::ZeroRotator);
		Cyl(M, FVector(20.f, 0, 6.f), 3.f, 4.8f, Poly, 0.4f, 0.6f);                                  // la campana dell'obiettivo
		Cyl(M, FVector(21.55f, 0, 6.f), 0.1f, 4.3f, FLinearColor(0.08f, 0.2f, 0.28f), 0.05f, 0.f, 0.6f);   // la lente
		Cyl(M, FVector(-9.f, 0, 6.f), 5.f, 4.f, Poly, 0.4f, 0.6f);                                   // l'oculare
		Cyl(M, FVector(-11.55f, 0, 6.f), 0.1f, 3.4f, FLinearColor(0.05f, 0.12f, 0.16f), 0.05f, 0.f, 0.3f);
		Box(M, FVector(4.f, 0, 8.4f), FVector(2.f, 2.f, 1.8f), Poly, 0.5f, 0.6f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // le torrette
		Cyl(M, FVector(4.f, 2.4f, 6.f), 1.8f, 2.f, Poly, 0.5f, 0.6f, 0.f, FRotator(0, 90, 0));
		for (float X : { -3.f, 10.f })
		{
			Box(M, FVector(X, 0, 3.4f), FVector(1.6f, 2.2f, 3.2f), Blued, 0.3f, 1.f);                 // gli anelli
			Cyl(M, FVector(X, 0, 6.f), 1.6f, 3.5f, Blued, 0.3f, 1.f);
		}
		Box(M, FVector(18.f, 0, -1.8f), FVector(26.f, 4.4f, 4.6f), WoodL, 0.45f);                    // l'astina
		Box(M, FVector(18.f, 0, -4.f), FVector(24.f, 3.6f, 1.6f), WoodL, 0.45f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(M, FVector(-6.f, 0, -2.6f), FVector(16.f, 4.f, 6.f), WoodL, 0.45f);
		Box(M, FVector(-25.f, 0, -2.6f), FVector(26.f, 3.8f, 8.6f), WoodL, 0.45f, 0.f, 0.f, FRotator(4, 0, 0));       // il calcio
		Box(M, FVector(-23.f, 0, 2.3f), FVector(15.f, 3.4f, 2.2f), WoodL * 1.1f, 0.45f, 0.f, 0.f, FRotator(4, 0, 0), TEXT("Sphere"));   // la guanciola
		Box(M, FVector(-38.6f, 0, -3.6f), FVector(1.6f, 4.f, 9.f), Poly, 0.9f, 0.f, 0.f, FRotator(4, 0, 0));
		Box(M, FVector(-8.f, 0, -6.6f), FVector(4.f, 3.2f, 8.f), WoodL, 0.45f, 0.f, 0.f, FRotator(-20, 0, 0));
		Box(M, FVector(2.f, 0, -4.6f), FVector(7.f, 3.f, 3.f), Blued, 0.3f, 1.f);                   // il caricatore
		Box(M, FVector(-3.f, 0, -5.f), FVector(6.f, 1.f, 0.7f), Blued, 0.3f, 1.f);
		Box(M, FVector(-3.f, 0, -4.f), FVector(0.8f, 0.7f, 2.2f), Worn, 0.3f, 1.f, 0.f, FRotator(15, 0, 0));
		for (int32 s : { -1, 1 }) { Cyl(M, FVector(30.f, s * 1.1f, -4.6f), 14.f, 0.9f, Blued, 0.35f, 1.f); }   // il bipiede chiuso
		G.Moving = Part(M, FVector(-4.f, 2.f, 1.f));
		Cyl(G.Moving, FVector(0, 1.6f, 0), 3.4f, 0.9f, Blued * 1.6f, 0.25f, 1.f, 0.f, FRotator(0, 90, 0));          // l'otturatore
		Box(G.Moving, FVector(0, 3.6f, -0.4f), FVector(1.9f, 1.9f, 1.9f), Worn, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		G.Muzzle = Part(M, FVector(72.5f, 0, 0.4f));
		BuildHands(M, FVector(-8.f, 0, -6.6f), FVector(20.f, 0, -1.8f), 2.6f);
	}
	// --- Fucile a raggi: canna a bobine, cella d'energia verde, raffica continua ---
	{
		FEyeGun& G = Guns[5];
		G.Name = TEXT("FUCILE A RAGGI");
		G.Mag = G.Ammo = 40; G.Reserve = 120; G.MaxReserve = 240;
		G.Rate = 14.f; G.Damage = 22.f; G.Spread = 0.6f; G.BlockDamage = 1; G.Recoil = 0.8f;
		G.ReloadTime = 1.8f; G.bAuto = true; G.Sound = TEXT("arm_raggi"); G.Tracer = FLinearColor(0.3f, 1.f, 0.4f);
		G.Hip = HipAt(0.3f, -0.6f, 35.f); G.Ads = FVector(22.f, 0.f, -5.f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Box(M, FVector(0, 0, 0), FVector(22.f, 4.6f, 7.f), Poly, 0.4f, 0.5f);                           // il corpo
		Box(M, FVector(0, 0, 3.7f), FVector(18.f, 3.f, 0.6f), Worn, 0.3f, 1.f);   // bassa: non copre il mirino
		for (int32 i = 0; i < 6; ++i) { Cyl(M, FVector(14.f + i * 3.f, 0, 1.f), 1.6f, 4.4f, Brass, 0.3f, 1.f); }   // le bobine
		Cyl(M, FVector(22.f, 0, 1.f), 22.f, 2.f, Blued, 0.25f, 1.f);                                 // la canna
		Cyl(M, FVector(33.2f, 0, 1.f), 0.4f, 1.4f, FLinearColor(0.3f, 1.f, 0.4f), 0.2f, 0.f, 8.f);    // la bocca accesa
		// le mire: anello vuoto dietro, palina col punto verde davanti (l'occhio a 5)
		for (int32 s : { -1, 1 }) { Box(M, FVector(-7.f, s * 1.15f, 5.0f), FVector(1.2f, 0.6f, 2.4f), Worn, 0.3f, 1.f); }
		Box(M, FVector(-7.f, 0, 4.1f), FVector(1.2f, 2.9f, 0.6f), Worn, 0.3f, 1.f);
		Box(M, FVector(-7.f, 0, 5.95f), FVector(1.2f, 2.9f, 0.4f), Worn, 0.3f, 1.f);
		Box(M, FVector(19.f, 0, 3.6f), FVector(1.6f, 1.6f, 0.8f), Worn, 0.3f, 1.f);
		Box(M, FVector(19.f, 0, 4.3f), FVector(0.8f, 0.45f, 1.2f), Worn, 0.3f, 1.f);
		Box(M, FVector(19.f, 0, 4.85f), FVector(0.4f, 0.47f, 0.3f), FLinearColor(0.3f, 1.f, 0.4f), 0.2f, 0.f, 6.f);
		G.Moving = Part(M, FVector(2.f, 0, -4.5f));
		Box(G.Moving, FVector(0, 0, -3.f), FVector(6.f, 3.6f, 8.f), FLinearColor(0.15f, 0.7f, 0.2f), 0.2f, 0.f, 4.f);   // la cella
		Box(M, FVector(-14.f, 0, -2.f), FVector(16.f, 3.6f, 6.f), Poly, 0.6f, 0.2f);                  // il calcio
		Box(M, FVector(-6.f, 0, -6.f), FVector(4.f, 3.f, 8.f), Poly, 0.6f, 0.2f, 0.f, FRotator(-20, 0, 0));
		G.Muzzle = Part(M, FVector(33.5f, 0, 1.f));
		BuildHands(M, FVector(-6.f, 0, -6.f), FVector(16.f, 0, -1.f), 2.4f);
	}
	// --- Lanciarazzi: tubo largo, razzo rosso in testa, mirino a cornice ---
	{
		FEyeGun& G = Guns[6];
		G.Name = TEXT("LANCIARAZZI");
		G.Mag = G.Ammo = 1; G.Reserve = 6; G.MaxReserve = 12;
		G.Rate = 0.8f; G.Damage = 160.f; G.Spread = 0.3f; G.BlockDamage = 6; G.Recoil = 14.f;
		G.ReloadTime = 2.4f; G.Explode = 520.f; G.Sound = TEXT("arm_lanciarazzi"); G.Tracer = FLinearColor(1.f, 0.45f, 0.1f);
		G.Hip = HipAt(0.34f, -0.5f, 40.f); G.Ads = FVector(24.f, 0.f, -9.f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Cyl(M, FVector(6.f, 0, 2.f), 60.f, 9.f, Park, 0.5f, 0.6f);                                    // il tubo
		Cyl(M, FVector(36.2f, 0, 2.f), 0.6f, 9.6f, Worn, 0.4f, 1.f);
		Cyl(M, FVector(-24.2f, 0, 2.f), 0.6f, 9.6f, Worn, 0.4f, 1.f);
		G.Moving = Part(M, FVector(38.f, 0, 2.f));
		Box(G.Moving, FVector(2.f, 0, 0), FVector(8.f, 6.f, 6.f), FLinearColor(0.5f, 0.05f, 0.03f), 0.5f, 0.f, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));   // il razzo
		// il mirino a cornice: una cornice VUOTA dietro e una palina davanti (l'occhio a 9 sopra il tubo)
		for (int32 s : { -1, 1 }) { Box(M, FVector(-10.f, s * 2.2f, 8.8f), FVector(0.8f, 0.5f, 4.6f), Blued, 0.3f, 1.f); }
		Box(M, FVector(-10.f, 0, 11.f), FVector(0.8f, 4.9f, 0.4f), Blued, 0.3f, 1.f);
		Box(M, FVector(-10.f, 0, 6.8f), FVector(0.8f, 4.9f, 0.8f), Blued, 0.3f, 1.f);
		Box(M, FVector(28.f, 0, 7.0f), FVector(1.6f, 1.6f, 1.2f), Blued, 0.3f, 1.f);
		Box(M, FVector(28.f, 0, 8.2f), FVector(0.6f, 0.5f, 1.6f), Blued, 0.3f, 1.f);
		Box(M, FVector(28.f, 0, 8.85f), FVector(0.4f, 0.52f, 0.3f), FLinearColor(1.f, 0.45f, 0.1f), 0.4f, 0.f, 3.f);
		Box(M, FVector(0.f, 0, -6.f), FVector(5.f, 3.4f, 9.f), Poly, 0.6f, 0.2f, 0.f, FRotator(-15, 0, 0));
		Box(M, FVector(14.f, 0, -5.f), FVector(4.f, 3.f, 7.f), Poly, 0.6f, 0.2f);
		G.Muzzle = Part(M, FVector(37.f, 0, 2.f));
		BuildHands(M, FVector(0.f, 0, -6.f), FVector(14.f, 0, -5.f), 2.6f);
	}
	// --- Doppietta: due canne affiancate, devastante da vicino (fa a pezzi) ---
	{
		FEyeGun& G = Guns[7];
		G.Name = TEXT("DOPPIETTA");
		G.Mag = G.Ammo = 2; G.Reserve = 16; G.MaxReserve = 32;
		G.Rate = 3.f; G.Pellets = 14; G.Damage = 34.f; G.Spread = 6.5f; G.BlockDamage = 2; G.Recoil = 11.f;
		G.ReloadTime = 1.6f; G.Sound = TEXT("arm_doppietta");
		G.Hip = HipAt(0.3f, -0.58f, 36.f); G.Ads = FVector(26.f, 0.f, -4.f);
		USceneComponent* M = Part(ViewRoot, G.Hip);
		G.Model = M;
		Box(M, FVector(0, 0, 0), FVector(10.f, 5.f, 6.f), Blued, 0.3f, 1.f);                          // la bascula
		for (int32 s : { -1, 1 })
		{
			Cyl(M, FVector(24.f, s * 1.5f, 1.5f), 40.f, 2.9f, Blued, 0.25f, 1.f);                     // le canne
			Cyl(M, FVector(44.05f, s * 1.5f, 1.5f), 0.3f, 2.f, Bore, 1.f);
		}
		G.Moving = Part(M, FVector(14.f, 0, -2.f));
		Box(G.Moving, FVector(0, 0, 0), FVector(14.f, 5.f, 4.f), WoodL, 0.45f);                       // l'astina
		Box(M, FVector(-18.f, 0, -3.f), FVector(24.f, 4.f, 6.5f), WoodD, 0.45f, 0.f, 0.f, FRotator(8, 0, 0));   // il calcio
		Box(M, FVector(-6.f, 0, -4.f), FVector(5.f, 3.4f, 7.f), WoodD, 0.45f, 0.f, 0.f, FRotator(-22, 0, 0));
		for (int32 s : { -1, 1 }) { Box(M, FVector(-3.f, s * 1.9f, 2.9f), FVector(2.f, 0.8f, 1.2f), Worn, 0.4f, 1.f, 0.f, FRotator(-30, 0, 0)); }   // i cani, ai lati
		Box(M, FVector(24.f, 0, 2.9f), FVector(40.f, 1.0f, 0.4f), Blued, 0.3f, 1.f);                  // la bindella fra le canne
		Box(M, FVector(43.5f, 0, 3.55f), FVector(0.8f, 0.8f, 0.8f), Brass, 0.3f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // la perlina
		G.Muzzle = Part(M, FVector(44.5f, 0, 1.5f));
		BuildHands(M, FVector(-6.f, 0, -4.f), FVector(14.f, 0, -2.f), 2.4f);
	}
	// ARSENALE: una striscia accesa lungo la canna (il colore della tecnologia dell'arma), spenta sulle armi di base
	GunAccents.Reset();
	for (int32 i = 0; i < NumGuns; ++i)
	{
		UStaticMeshComponent* Acc = nullptr;
		if (!Guns[i].bMelee && Guns[i].Muzzle)
		{
			Acc = Box(Guns[i].Muzzle, FVector(-14.f, 1.7f, 0.f), FVector(18.f, 0.4f, 0.7f), FLinearColor(1.f, 1.f, 1.f), 0.2f, 0.f, 12.f);   // sul fianco: mai sulla linea di mira
		}
		GunAccents.Add(Acc);
		Guns[i].Body = i;
		BaseGuns[i] = Guns[i];
	}
	for (int32 i = 0; i < NumGuns; ++i)
	{
		Guns[i].Model->SetVisibility(i == Current, true);
		ApplyGunLook(i);
	}
	LoadLoadout();

	// --- Lo scarpone per il calcio e le esecuzioni ---
	Boot = Part(Camera, FVector(10, 4, -90));
	Box(Boot, FVector(0, 0, 0), FVector(30, 12, 10), FLinearColor(0.045f, 0.032f, 0.022f), 0.7f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(Boot, FVector(1, 0, -5), FVector(32, 13, 3.f), FLinearColor(0.012f, 0.012f, 0.012f), 0.9f);
	Box(Boot, FVector(-10, 0, 3), FVector(11, 12.5f, 13), FLinearColor(0.04f, 0.028f, 0.02f), 0.7f);
	for (int32 i = 0; i < 4; ++i) { Box(Boot, FVector(4.f - i * 3.f, 0, 5.2f - i * 0.4f), FVector(1.f, 8.f, 0.5f), FLinearColor(0.15f, 0.12f, 0.08f), 0.9f); }
	Cyl(Boot, FVector(-16, 0, 22), 34.f, 13.f, Sleeve * 0.8f, 0.95f, 0.f, 0.f, FRotator(65, 0, 0));

	// --- Il braccio sinistro per le granate ---
	LeftArm = Part(Camera, FVector(20, -18, -40));
	Box(LeftArm, FVector(0, 0, 0), FVector(7.5f, 5.f, 8.f), Glove, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(LeftArm, FVector(0, 0, 3.f), FVector(6.f, 6.f, 7.f), FLinearColor(0.08f, 0.1f, 0.05f), 0.6f, 0.2f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(LeftArm, FVector(0, 0, 6.8f), FVector(2.f, 2.f, 1.4f), Worn, 0.4f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Cyl(LeftArm, FVector(-14, -3, -6), 24.f, 7.2f, Sleeve, 0.95f, 0.f, 0.f, FRotator(15, 20, 0));
	Boot->SetVisibility(false, true);
	LeftArm->SetVisibility(false, true);
	BuildPowerHand();
	RefreshViewModel();
	ApplyOutfit();
}

void AEyeSurvivor::ApplyOutfit()
{
	const EyeOutfits::FOutfit& O = EyeOutfits::Get(Outfit);
	for (UStaticMeshComponent* M : SleeveParts)
	{
		if (M) { M->SetCustomPrimitiveDataVector4(0, FVector4(O.Sleeve.R, O.Sleeve.G, O.Sleeve.B, 0.f)); }
	}
	for (UStaticMeshComponent* M : GloveParts)
	{
		if (M) { M->SetCustomPrimitiveDataVector4(0, FVector4(O.Glove.R, O.Glove.G, O.Glove.B, 0.f)); }
	}
}

bool AEyeSurvivor::WearOutfit(int32 O)
{
	if (O < 0 || O >= EyeOutfits::Num || O == Outfit)
	{
		return false;
	}
	const EyeOutfits::FOutfit& F = EyeOutfits::Get(O);
	if (!OwnsOutfit(O))
	{
		if (!Inv.Take(EyeItems::Teeth, F.Teeth))
		{
			ShowMessage(FString::Printf(TEXT("IL RAGNO VUOLE %d DENTI PER CUCIRLO"), F.Teeth), 2.5f);
			return false;
		}
		OutfitsOwned |= 1u << O;
		ShowMessage(FString::Printf(TEXT("IL RAGNO HA CUCITO: %s"), F.Name), 3.f);
	}
	else
	{
		ShowMessage(FString::Printf(TEXT("INDOSSI: %s"), F.Name), 2.f);
	}
	Outfit = O;
	if (GConfig && !bRemote) { GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Outfit"), O, GGameUserSettingsIni); }   // l'editor del personaggio lo sa
	ApplyOutfit();
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("step_soft"), 0.5f, 0.7f); }
	return true;
}

// ----------------------------------------------------------------------
void AEyeSurvivor::BeginPlay()
{
	Super::BeginPlay();
	// RETE: il mio giocatore costruisce armi, corpo e punto di nascita; la copia di un altro il suo pupazzo.
	// Se ancora non si sa (il controllore arriva dopo), si decide nei primi Tick.
	DecideNetRole();
}

bool AEyeSurvivor::PodToGround()
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FVector P = GetActorLocation();
	for (int32 Ring = 0; Ring <= 150; ++Ring)
	{
		const double Rad = Ring * 3000.0;
		for (int32 a = 0; a < (Ring == 0 ? 1 : 16); ++a)
		{
			const double Ang = (a + (Ring % 2) * 0.5) * (2.0 * PI / 16.0);
			const FVector Q = P + FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 0.0);
			if (EyeTerra::PlanetAtWorld(Q.X) != EyeTerra::PlanetAtWorld(P.X)) { continue; }
			const int32 H = W->GetGen().Sample(FMath::FloorToInt(Q.X / EyeTerra::VoxelSize), FMath::FloorToInt(Q.Y / EyeTerra::VoxelSize)).Height;
			if (H <= EyeTerra::WaterLevel + 2) { continue; }
			// si parte 60 m sopra il suolo: il terreno fa in tempo a caricarsi mentre si scende
			Teleport(FVector(Q.X, Q.Y, (H + 1) * EyeTerra::VoxelSize + 6000.0));
			SetView(Yaw, -35.f);
			bPodFall = true;
			return true;
		}
	}
	return false;
}

void AEyeSurvivor::Teleport(const FVector& Feet)
{
	SetActorLocation(Feet);
	Vel = FVector::ZeroVector;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		W->Focus = Feet;
	}
	AEyeTerraBase::RefreshHere(this);
}

void AEyeSurvivor::SetDriving(AEyeVehicle* V)
{
	if (AEyeVehicle* Old = Driving.Get()) { RemoveTickPrerequisiteActor(Old); }
	Driving = V;
	SetRiding(V != nullptr);
	if (V)
	{
		// prima si muove il veicolo, poi la camera: niente scatti
		AddTickPrerequisiteActor(V);
		ReloadTimer = 0.f;
		AimAlpha = 0.f;
	}
	RefreshViewModel();
}

// (Claude di Simo) PASSEGGERI: seduto su un veicolo guidato da un altro. Il corpo resta attaccato al suo posto
// (lo muove chi guida), si guarda in giro e si spara con le proprie armi sporgendosi dal finestrino;
// sul carro il secondo posto e' il cannoniere (la torretta segue il suo sguardo, clic spara il cannone). F scende.
void AEyeSurvivor::SetPassenger(AEyeVehicle* V, int32 Seat)
{
	AEyeVehicle* Old = PassengerOf.Get();
	if (Old == V && Seat == PassengerSeat) { return; }
	if (Old)
	{
		RemoveTickPrerequisiteActor(Old);
		if (EyeNet::IsNet(this))
		{
			if (HasAuthority()) { Old->ServerSetPassenger(this, PassengerSeat, false); }
			else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_Ride(Old, PassengerSeat, false); }
		}
		else { Old->ServerSetPassenger(this, PassengerSeat, false); }
	}
	PassengerOf = V;
	PassengerSeat = V ? Seat : 0;
	PassengerTime = 0.f;
	if (V)
	{
		if (EyeNet::IsNet(this) && !HasAuthority())
		{
			if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_Ride(V, Seat, true); }
		}
		else { V->ServerSetPassenger(this, Seat, true); }
		PassengerEyeH = FMath::Max(80.f, GetEye().Z - GetActorLocation().Z);
		AddTickPrerequisiteActor(V);   // prima si muove il veicolo, poi io
		bBuildMode = false;
		bInWater = false;
		if (V->HasGunnerSeat()) { ShowMessage(V->IsSub() ? TEXT("I SILURI SONO TUOI: CLIC DOVE GUARDI") : TEXT("SEI IL CANNONIERE: LA TORRETTA SEGUE IL TUO SGUARDO"), 3.f, true); }   // i tasti li dice l'HUD (Terra/EyeVehicleHud.cpp)
		if (UEyeSfx* Snd = UEyeSfx::Get(this)) { Snd->Play2D(TEXT("impact_metal"), 0.4f, 1.f); }
	}
	else if (Old && Old->IsNaval()) { Teleport(Old->ExitSpot()); }   // in acqua, di fianco
	else if (Old)
	{
		// giu' dalla portiera del proprio lato (o sul tetto se c'e' un muro: ci pensa il movimento a spingerti fuori)
		const FVector Side = Old->GetActorRightVector() * ((Old->GetActorTransform().InverseTransformPosition(GetActorLocation()).Y >= 0.f) ? 1.f : -1.f);
		Teleport(Old->GetActorLocation() + Side * 260.f + FVector(0.f, 0.f, 60.f));
	}
	RefreshViewModel();
}

bool AEyeSurvivor::IsTankGunner() const
{
	const AEyeVehicle* V = PassengerOf.Get();
	return V && V->HasGunnerSeat();
}

void AEyeSurvivor::UpdatePassenger(float Dt)
{
	AEyeVehicle* V = PassengerOf.Get();
	if (!V) { return; }
	PassengerTime += Dt;
	// il veicolo esplode: si vola fuori
	if (V->IsWrecked() || bDead)
	{
		SetPassenger(nullptr, 0);
		return;
	}
	// il server dice che il posto e' di un altro (siamo saliti in due insieme): si scende
	if (PassengerTime > 1.5f && EyeNet::IsNet(this) && V->GetPassenger(PassengerSeat) != this)
	{
		const int32 Other = V->FreePassengerSeat();
		if (Other > 0 && Other != PassengerSeat) { SetPassenger(V, Other); }
		else { ShowMessage(TEXT("NON C'E' PIU' POSTO"), 2.f); SetPassenger(nullptr, 0); }
		return;
	}
	if (In.bUse && PassengerTime > 0.4f)
	{
		SetPassenger(nullptr, 0);
		return;
	}
	const bool bLean = !IsTankGunner() && (In.bAim || In.bFire);
	if (In.bThirdKey && !IsInMenu()) { V->ToggleView(this); }   // V: da fuori o dal posto
	Teleport(V->GetPassengerEye(PassengerSeat, bLean) - FVector(0.f, 0.f, EyeHeight));
	// il cannoniere: clic = il cannone (lo spara chi muove il carro)
	if (IsTankGunner() && !IsInMenu() && (In.bFirePressed || (In.bFire && V->IsLight() && FMath::Fmod(PassengerTime, 0.15f) < Dt)))   // (Claude di Simo) il veloce spara a raffica
	{
		const FVector Dir = V->AimDir(this);
		if (!EyeNet::IsNet(this) || HasAuthority())
		{
			AEyeSurvivor* Drv = V->GetNetDriver();
			AEyeTerraController* DrvPC = Drv ? Cast<AEyeTerraController>(Drv->GetController()) : nullptr;
			if (DrvPC && !DrvPC->IsLocalController()) { DrvPC->Client_GunnerFire(V, Dir, this); }
			else { V->GunnerFire(Dir, this); }
		}
		else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_GunnerFire(V, Dir); }
	}
}

FVector AEyeSurvivor::GetEye() const
{
	return Camera->GetComponentLocation();
}

bool AEyeSurvivor::IsUnderwater() const
{
	// (Claude di Simo) in barca e in sottomarino conta dov'e' la telecamera (il corpo e' all'asciutto)
	if (const AEyeVehicle* V = Driving.IsValid() ? Driving.Get() : PassengerOf.Get()) { if (V->IsNaval()) { return V->IsAfloat() && GetEye().Z < V->SeaZ(); } }
	// solo dove c'e' davvero il mare: una buca scavata sulla terraferma sotto il livello del mare e' asciutta
	return bSeaColumn && GetEye().Z < WaterLevel * VoxelSize - 15.f + EyePlanetRules::Tide(this, PlanetAtWorld(GetActorLocation().X));
}

void AEyeSurvivor::Shake(const UObject* Ctx, const FVector& Pos, float Strength, float InRadius)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<AEyeSurvivor> It(World); It; ++It)
	{
		const float D = FVector::Dist(It->GetActorLocation(), Pos);
		if (D < InRadius)
		{
			It->Trauma = FMath::Min(0.8f, It->Trauma + Strength * 0.6f * (1.f - D / InRadius));   // (Simo) scossa piu' leggera: si deve capire cosa succede
		}
	}
}

void AEyeSurvivor::ShowMessage(const FString& Text, float Seconds, bool bBig)
{
	Message = AEyeSpiderBot::RenameText(this, Text);   // (Claude di Simo) "il ragno" diventa il compagno della tua fazione
	MessageTime = Seconds;
	bMessageBig = bBig;
}

void AEyeSurvivor::AddKill(int32 Points, const FString& How, bool bInnocent)
{
	if (bInnocent)
	{
		Combo = 0;
		ComboTimer = 0.f;
		ShowMessage(TEXT("NON AVEVA FATTO NIENTE."), 2.5f);
		return;
	}
	++Kills;
	Combo = (ComboTimer > 0.f) ? Combo + 1 : 1;
	ComboTimer = 4.f;
	Score += Points * FMath::Max(1, Combo);
	static const TCHAR* Words[] = { TEXT(""), TEXT(""), TEXT("DOPPIO"), TEXT("TRIPLO"), TEXT("MATTANZA"), TEXT("MACELLO"), TEXT("SENZA PIETA'"), TEXT("CARNEFICINA TOTALE") };
	ComboWord = How.IsEmpty() ? FString(Words[FMath::Min(Combo, 7)]) : How;
	bHitMarkerKill = true;
	HitMarker = 0.3f;
	// (Claude di Simo) le uccisioni di fila suonano: una nota sempre piu' alta
	if (Combo >= 2) { if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(TEXT("bell"), 0.3f, 1.2f + 0.15f * FMath::Min(Combo - 2, 6)); } }
}

void AEyeSurvivor::Glare(float Dt)
{
	GlareAmount = FMath::Min(1.f, GlareAmount + Dt * 0.8f);
	Trauma = FMath::Min(0.4f, Trauma + Dt * 0.3f);
	if (GlareAmount > 0.6f && !bGodMode)
	{
		Health -= 4.f * Dt;
		LastHurt = Time;
		if (Health <= 0.f) { Die(GetActorLocation()); }
	}
}

void AEyeSurvivor::GiveAmmo(int32 Gun, int32 Amount)
{
	if (Gun < 0 || Gun >= NumGuns || Guns[Gun].bMelee)
	{
		return;
	}
	Guns[Gun].Reserve = FMath::Min(Guns[Gun].MaxReserve, Guns[Gun].Reserve + Amount);
}

// ----------------------------------------------------------------------
// PROVA (Claude di Simo) -EyeRideTest: in rete. Chi ospita prende una jeep e gira in tondo; chi entra sale come
// passeggero; tutti e due scrivono chi siede dove e fanno una foto.
void AEyeSurvivor::UpdateRideTest()
{
	static const bool bRideTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRideTest"));
	if (!bRideTest || bRemote || !IsReady() || bDead) { return; }
	static float RT = 0.f;
	static int32 Ph = 0;
	static float LogT = 0.f;
	RT += GetWorld()->GetDeltaSeconds();
	const bool bHost = HasAuthority();
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(Name, true, false); UE_LOG(LogTemp, Display, TEXT("EyeRideTest: foto %s"), Name); };
	AEyeVehicle* Jeep = nullptr;
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->GetKind() == EEyeVehicleKind::Jeep && It->GetNetDriver()) { Jeep = *It; break; } }
	LogT += GetWorld()->GetDeltaSeconds();
	if (LogT > 3.f)
	{
		LogT = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeRideTest: %s t=%.0f guida %d passeggero %d posto %d; jeep: guida %s, posti %s / %s / %s"), bHost ? TEXT("OSPITE") : TEXT("OSPITE-NO"), RT,
			Driving.IsValid() ? 1 : 0, PassengerOf.IsValid() ? 1 : 0, PassengerSeat,
			Jeep && Jeep->GetNetDriver() ? *Jeep->GetNetDriver()->GetName() : TEXT("-"),
			Jeep && Jeep->GetPassenger(1) ? *Jeep->GetPassenger(1)->GetName() : TEXT("-"),
			Jeep && Jeep->GetPassenger(2) ? *Jeep->GetPassenger(2)->GetName() : TEXT("-"),
			Jeep && Jeep->GetPassenger(3) ? *Jeep->GetPassenger(3)->GetName() : TEXT("-"));
	}
	if (bHost)
	{
		if (Ph == 0 && RT > 20.f)
		{
			const FVector At = GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * 600.f;
			if (AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Jeep, At, Yaw)) { V->Enter(this); UE_LOG(LogTemp, Display, TEXT("EyeRideTest: ospite alla guida")); }
			Ph = 1;
		}
		else if (Ph == 1 && RT > 24.f && Driving.IsValid()) { Driving->SetScripted(0.35f, 0.25f); Ph = 2; }
		else if (Ph == 2 && RT > 125.f && Driving.IsValid() && Driving->GetPassenger(1)) { SetView(Yaw + 75.f, -5.f); Ph = 3; }
		else if (Ph == 3) { Shot(TEXT("Ride_Host")); Ph = 4; }
		else if (Ph >= 2 && RT > 170.f) { FPlatformMisc::RequestExit(false); Ph = 9; }
	}
	else
	{
		if (Ph == 0 && RT > 30.f && Jeep)
		{
			Teleport(Jeep->GetActorLocation() + Jeep->GetActorRightVector() * 260.f + FVector(0, 0, 60.f));
			Jeep->Enter(this);
			UE_LOG(LogTemp, Display, TEXT("EyeRideTest: salgo, passeggero %d posto %d"), PassengerOf.IsValid() ? 1 : 0, PassengerSeat);
			Ph = 1;
		}
		else if (Ph == 1 && RT > 40.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeRideTest: dopo 10 s passeggero %d, il server mi da' il posto %d, distanza dal posto %.0f cm"), PassengerOf.IsValid() ? 1 : 0,
				PassengerOf.IsValid() && PassengerOf->GetPassenger(PassengerSeat) == this ? 1 : 0,
				PassengerOf.IsValid() ? FVector::Dist(GetEye(), PassengerOf->GetPassengerEye(PassengerSeat, false)) : -1.f);
			Shot(TEXT("Ride_Client"));
			Ph = 2;
		}
		else if (Ph == 2 && RT > 50.f && PassengerOf.IsValid())
		{
			// girato verso chi guida (a sinistra)
			SetView(Yaw - 80.f, -5.f);
			Ph = 3;
		}
		else if (Ph == 3 && RT > 51.f) { Shot(TEXT("Ride_ClientDriver")); Ph = 4; }
		else if (Ph == 4 && RT > 56.f)
		{
			SetPassenger(nullptr, 0);
			UE_LOG(LogTemp, Display, TEXT("EyeRideTest: sceso, passeggero %d"), PassengerOf.IsValid() ? 1 : 0);
			Ph = 5;
		}
		else if (Ph == 5 && RT > 70.f) { FPlatformMisc::RequestExit(false); Ph = 6; }
	}
}

// PROVA (Claude di Simo) -EyeShipShotTest: la cannonata della nave colpisce un carro e un nemico (prima li attraversava)
void AEyeSurvivor::UpdateShipShotTest()
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeShipShotTest"));
	if (!bOn || bRemote || !IsReady() || bDead) { return; }
	static float T = 0.f;
	static int32 Ph = 0;
	static TWeakObjectPtr<AEyeVehicle> Tank;
	static TWeakObjectPtr<AEyeTerraEnemy> Foe;
	T += GetWorld()->GetDeltaSeconds();
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	if (!Sp) { return; }
	const FVector Eye = GetEye();
	if (Ph == 0 && T > 16.f)
	{
		const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
		Tank = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, GetActorLocation() + Fw * 3000.f, Yaw);
		SetView(Yaw, -3.f);
		Ph = 1;
	}
	else if (Ph == 1 && T > 18.f && Tank.IsValid())
	{
		const FVector To = Tank->GetActorLocation() + FVector(0, 0, 110.f);
		const FVector From = Eye + (To - Eye).GetSafeNormal() * 300.f;
		UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: carro a %.0f m, vita %.2f"), FVector::Dist(From, To) / 100.f, Tank->GetHealth01());
		Sp->FireCannonball(From, (To - From).GetSafeNormal() * 16000.f, true);
		Ph = 2;
	}
	else if (Ph == 2 && T > 18.25f) { FScreenshotRequest::RequestScreenshot(TEXT("ShipShot_Tank"), true, false); Ph = 3; }
	else if (Ph == 3 && T > 19.5f && Tank.IsValid())
	{
		UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: carro dopo il colpo, vita %.2f, distrutto %d"), Tank->GetHealth01(), Tank->IsWrecked() ? 1 : 0);
		float Best = 1e9f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead()) { continue; }
			const float D = FVector::Dist(It->GetCenter(), Eye);
			if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this); VW && !VW->LineOfSight(Eye, It->GetCenter())) { continue; }   // uno che si vede
			if (D > 1500.f && D < Best) { Best = D; Foe = *It; }
		}
		// nessuno in vista: ne arriva uno davanti, di lato al carro
		if (!Foe.IsValid())
		{
			const FRotator YR(0.f, Yaw, 0.f);
			FVector Feet = GetActorLocation() + YR.Vector() * 4000.f + FRotationMatrix(YR).GetUnitAxis(EAxis::Y) * 1500.f;
			if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { Feet.Z = VW->GroundZ(Feet); }
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { Foe = D->SpawnEnemy(EEyeEnemyKind::Raider, Feet); }
			if (Foe.IsValid()) { Best = FVector::Dist(Foe->GetCenter(), Eye); }
		}
		if (Foe.IsValid())
		{
			const FVector To = Foe->GetCenter();
			const FVector From = Eye + (To - Eye).GetSafeNormal() * 300.f;
			UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: nemico %s a %.0f m, centro %s, io %s"), *Foe->GetName(), Best / 100.f, *To.ToString(), *From.ToString());
			Sp->FireCannonball(From, (To - From).GetSafeNormal() * 16000.f, true);
		}
		Ph = 4;
	}
	else if (Ph == 4 && T > 21.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: nemico colpito -> morto %d"), Foe.IsValid() ? (Foe->IsDead() ? 1 : 0) : 1);
		// la navetta: i nemici la colpiscono, prima lo scudo poi lo scafo, poi esplode
		AEyeWingShip::DebugCall(this, GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * 5000.f + FVector(0, 0, 6000.f));
		Ph = 5;
	}
	else if (Ph == 5 && T > 22.f)
	{
		static float NextShot = 0.f;
		static bool bPhoto = false;
		AEyeWingShip* W = AEyeWingShip::Mine(this);
		if (!W)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: navetta esplosa a %.1f s"), T);
			FScreenshotRequest::RequestScreenshot(TEXT("ShipShot_WingBoom"), true, false);
			Ph = 6;
		}
		else if (T > NextShot)
		{
			NextShot = T + 0.5f;
			const FVector To = W->GetPos();
			const FVector From = To + FVector(2500.f, 1200.f, 300.f);
			Sp->FireCannonball(From, (To - From).GetSafeNormal() * 9000.f, false);
			UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: navetta scudo %.0f scafo %.0f"), W->GetShield(), W->GetHull());
			if (!bPhoto && W->GetShield() < 60.f && W->GetShield() > 0.f) { bPhoto = true; FScreenshotRequest::RequestScreenshot(TEXT("ShipShot_WingShield"), true, false); }
			static bool bFallPhoto = false;
			if (!bFallPhoto && W->GetHull() <= 0.f) { bFallPhoto = true; SetView(Yaw, 25.f); FScreenshotRequest::RequestScreenshot(TEXT("ShipShot_WingFall"), true, false); }
		}
		if (T > 70.f) { UE_LOG(LogTemp, Display, TEXT("EyeShipShotTest: navetta ancora intera (scafo %.0f)"), W ? W->GetHull() : -1.f); Ph = 6; }
	}
	else if (Ph == 6 && T > 74.f)
	{
		FPlatformMisc::RequestExit(false);
		Ph = 7;
	}
}

void AEyeSurvivor::UpdateUiTest()
{
	// PROVA (Claude di Simo) -EyeUiTest: foto del gioco, della scritta [F] davanti al ragno e di ogni scheda del suo menu
	// (Claude di Simo) -EyeHudTest: foto dell'HUD in tutte le situazioni (a piedi coi messaggi, navetta, orbita, nave-casa in volo)
	static const bool bHudTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHudTest"));
	if (bHudTest && IsReady() && !bDead)
	{
		static float HT = 0.f; static int32 HS = 0;
		HT += GetWorld()->GetDeltaSeconds();
		auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString(Name), true, false); UE_LOG(LogTemp, Display, TEXT("EyeHudTest: foto %s"), Name); };
		if (HS == 0 && HT > 16.f) { ShowMessage(TEXT("UN MESSAGGIO DI PROVA PIUTTOSTO LUNGO PER VEDERE DOVE CADE E SE COPRE QUALCOSA"), 6.f, true); Health = 30.f; HS = 1; }
		else if (HS == 1 && HT > 17.f) { Shot(TEXT("Hud_APiedi")); HS = 2; }
		else if (HS == 2 && HT > 18.f) { if (AEyeWingShip* W = AEyeWingShip::DebugCall(this, GetActorLocation() + FVector(0.f, 0.f, 3000.f))) { W->SitDownPublic(this); } HS = 3; }
		else if (HS == 3 && HT > 21.f) { Shot(TEXT("Hud_Navetta")); HS = 4; }
		else if (HS == 4 && HT > 22.f) { if (AEyeWingShip* W = AEyeWingShip::DebugCall(this, GetActorLocation() + FVector(0.f, 0.f, 560000.f))) { W->SitDownPublic(this); } HS = 5; }
		else if (HS == 5 && HT > 29.f) { Shot(TEXT("Hud_Orbita")); HS = 6; }
		else if (HS == 6 && HT > 30.f) { FPlatformMisc::RequestExit(false); HS = 7; }
	}
	static const bool bUiTest = FParse::Param(FCommandLine::Get(), TEXT("EyeUiTest"));
	if (bUiTest && IsReady() && !bDead)
	{
		static float UT = 0.f;
		static int32 Ph = 0;
		UT += GetWorld()->GetDeltaSeconds();
		auto Shot = [](const FString& Name) { FScreenshotRequest::RequestScreenshot(Name, true, false); UE_LOG(LogTemp, Display, TEXT("EyeUiTest: foto %s"), *Name); };
		if (Ph == 0 && UT > 16.f) { Shot(TEXT("Ui_Game")); Ph = 1; }
		else if (Ph == 1 && UT > 17.f)
		{
			if (AEyeSpiderBot* Sp = AEyeSpiderBot::Get(this))
			{
				const FVector At = Sp->GetActorLocation();
				const FVector From = At + FVector(-220.f, 0.f, 0.f);
				Teleport(From);
				SetView((At - (From + FVector(0, 0, 60.f))).Rotation().Yaw, -15.f);
			}
			Ph = 2;
		}
		else if (Ph == 2 && UT > 19.f) { Shot(TEXT("Ui_Prompt")); Ph = 3; }
		else if (Ph >= 3 && Ph < 3 + 2 * EyeTab::Num && UT > 19.f + (Ph - 2) * 0.8f)
		{
			const int32 Tab = (Ph - 3) / 2;
			if ((Ph - 3) % 2 == 0) { OpenMenu(EEyeMenu::Spider); MenuTab = Tab; }
			else { Shot(FString::Printf(TEXT("Ui_Tab%d"), Tab)); }
			++Ph;
		}
		else if (Ph == 3 + 2 * EyeTab::Num && UT > 19.f + (Ph - 2) * 0.8f)
		{
			CloseMenu();
			OpenMenu(EEyeMenu::Map);
			++Ph;
		}
		else if (Ph == 4 + 2 * EyeTab::Num && UT > 19.f + (Ph - 2) * 0.8f) { Shot(TEXT("Ui_Map")); ++Ph; }
		else if (Ph == 5 + 2 * EyeTab::Num && UT > 19.f + (Ph - 2) * 0.8f) { FPlatformMisc::RequestExit(false); ++Ph; }
	}
}

void AEyeSurvivor::ReadInput(float Dt)
{
	const FEyeSurvivorInput Prev = In;
	if (bScripted)
	{
		In = Scripted;
		Scripted.bJumpPressed = Scripted.bCrouchPressed = Scripted.bFirePressed = false;
		Scripted.bReload = Scripted.bKick = Scripted.bUse = Scripted.bGrenade = false;
		Scripted.SelectWeapon = -1;
		Scripted.Look = FVector2D::ZeroVector;
		return;
	}
	In = FEyeSurvivorInput();
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}
	// (Claude di Simo) -EyeRichiamoTest (anche con -EyeSpaceTest): a 60 s il richiamo, a 72 s dove sei
	static const bool bRecallTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRichiamoTest"));
	if (bRecallTest && !bRemote)
	{
		static float RT = 0.f;
		const float RT0 = RT;
		RT += Dt;
		if (RT0 < 60.f && RT >= 60.f) { UE_LOG(LogTemp, Display, TEXT("EyeRecallTest: prima a %s, spazio %.2f, a cavallo %d"), *GetActorLocation().ToCompactString(), AEyeTerraSpace::SpaceAlpha(this), bRiding ? 1 : 0); RecallToCapital(); }
		if (RT0 < 72.f && RT >= 72.f) { UE_LOG(LogTemp, Display, TEXT("EyeRecallTest: dopo a %s, dalla capitale %.0f m, spazio %.2f, a cavallo %d"), *GetActorLocation().ToCompactString(), FVector::Dist2D(GetActorLocation(), BirthPoint) / 100.f, AEyeTerraSpace::SpaceAlpha(this), bRiding ? 1 : 0); FScreenshotRequest::RequestScreenshot(TEXT("EyeRichiamo"), true, false); }
		if (RT0 < 76.f && RT >= 76.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	auto Press = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	In.bMenuSpider = Press(EKeys::Tab) || Press(EKeys::I);
	In.bMenuMap = Press(EKeys::M);
	In.bMenuPhone = Press(EKeys::O);   // FASE C: il telefono
	In.bEscape = Press(EKeys::Escape) || Press(EKeys::Gamepad_Special_Right);   // (Claude di Simo) anche START del controller
	if (Menu != EEyeMenu::None)
	{
		// nei menu: il mouse e' per i bottoni (li gestisce l'HUD), niente movimento
		In.bUse = Press(EKeys::F);
		return;
	}
	In.bMedkit = Press(EKeys::H);
	// (Claude di Simo) IL RICHIAMO: K tenuto 3 secondi (premuto e lasciato resta "chiama la nave")
	if (Down(EKeys::K) && !bDead && RecallHold >= 0.f && !EyeStory::Active())   // (Claude di Manu) la campagna: non hai una capitale
	{
		RecallHold += Dt;
		if (RecallHold > 0.5f && RecallHold < 3.f) { ShowMessage(FString::Printf(TEXT("FARO DI RICHIAMO DELLA FAZIONE: TIENI K ANCORA %.0f S PER TORNARE ALLA CAPITALE"), FMath::CeilToFloat(3.f - RecallHold)), 0.3f); }
		if (RecallHold >= 3.f) { RecallHold = -1.f; RecallToCapital(); }
	}
	else if (!Down(EKeys::K)) { RecallHold = 0.f; }
	// POTERI: un tocco di Q = su la mano del potere (o giu', torna l'arma); tieni Q = la ruota dei poteri
	const bool bWar = EyeFrontline::On(this);   // guerra eterna: niente poteri, Q e' l'abilita' della classe
	In.bPower = false;
	if (bWar) { QHeld = -1.f; bPowerWheelOpen = false; if (bPowerHand) { SetPowerHand(false); } }
	else if (Down(EKeys::Q) && !AEyeTerraSpace::OwnsHelmKeys(this) && !bRiding)
	{
		if (QHeld < 0.f) { QHeld = 0.f; }
		QHeld += GetWorld()->GetDeltaSeconds();
		if (QHeld > 0.22f && !bPowerWheelOpen && !EyeStory::Active()) { bPowerWheelOpen = true; PowerWheelAim = FVector2D::ZeroVector; PowerWheelPick = -1; }
	}
	else if (QHeld >= 0.f)
	{
		if (bPowerWheelOpen) { bPowerWheelOpen = false; if (PowerWheelPick >= 0) { In.PowerKey = PowerWheelPick; } }
		else if (!AEyeTerraSpace::OwnsHelmKeys(this)) { In.bPower = true; }
		QHeld = -1.f;
	}
	// (Claude di Simo) T: un tocco = il potere dopo; tenuto = LA RUOTA DEI VEICOLI della fazione
	In.bNextPower = false;
	if (Down(EKeys::T) && !bDead && !EyeStory::Active() && !bRiding && !GetDriving() && !GetPassengerOf() && !AEyeTerraSpace::OwnsHelmKeys(this))
	{
		CarHeld = FMath::Max(CarHeld, 0.f) + GetWorld()->GetDeltaSeconds();
		if (CarHeld > 0.22f && !bCarWheel) { bCarWheel = true; CarAim = FVector2D::ZeroVector; CarPick = -1; }
	}
	else if (CarHeld >= 0.f)
	{
		if (bCarWheel) { bCarWheel = false; if (CarPick >= 0) { CallVehicle(CarPick); } }
		else { In.bNextPower = !bWar; }   // nella guerra eterna un tocco di T e' il richiamo alla squadra (Terra/EyeSquad)
		CarHeld = -1.f;
	}
	In.bTorch = Press(EKeys::L);
	In.bBuild = Press(EKeys::B);
	In.Move.X = EyePad::Axis(PC, EKeys::W, EKeys::S);
	In.Move.Y = EyePad::Axis(PC, EKeys::D, EKeys::A);
	float DX = 0.f, DY = 0.f;
	PC->GetInputMouseDelta(DX, DY);
	In.Look = FVector2D(DX, DY) * SEyeMenu::GetMouseSens();   // (Claude di Simo) la sensibilita' delle OPZIONI
	// IL CONTROLLER (Terra/EyePad): la levetta gira la vista, e nelle ruote sceglie lo spicchio
	In.Look += EyePad::LookDegrees(this, GetWorld()->GetDeltaSeconds(), 1.f - AimAlpha * 0.5f) / (2.5f * (1.f - AimAlpha * 0.35f));
	const FVector2D PadWheel = EyePad::WheelStick();
	const bool bPadWheel = !PadWheel.IsZero();
	In.bJump = Down(EKeys::SpaceBar);
	In.bJumpPressed = Press(EKeys::SpaceBar);
	In.bSprint = Down(EKeys::LeftShift);
	In.bCrouch = Down(EKeys::LeftControl) || Down(EKeys::C);
	In.bCrouchPressed = Press(EKeys::LeftControl) || Press(EKeys::C);
	In.bFire = Down(EKeys::LeftMouseButton);
	In.bFirePressed = Press(EKeys::LeftMouseButton);
	In.bAim = Down(EKeys::RightMouseButton);
	In.bReload = Press(EKeys::R);
	In.bKick = Press(EKeys::E) || Press(EKeys::ThumbMouseButton);
	In.bKickHeld = Down(EKeys::E) || Down(EKeys::ThumbMouseButton);
	if (Press(EKeys::U) && !EyeStory::Active() && !IsInMenu() && !IsRiding() && !(AEyeTerraBase::Get(this) && AEyeTerraBase::Get(this)->IsFlying())) { if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Call(!Bot->IsCalled()); } }   // (Claude di Simo) il compagno di fazione: chiama / manda via
	const bool bHandsFree = !bRiding && !GetDriving() && !GetPassengerOf() && !AEyeTerraSpace::OwnsHelmKeys(this);
	In.bAbility = bWar ? Press(EKeys::Q) && bHandsFree : Press(EKeys::P) && !bRiding;
	In.bThirdKey = Press(EKeys::V) && !bRiding;   // (Manu) V: terza / prima persona a piedi
	In.bFactionKey = (Press(EKeys::J) || (Faction == 2 && Press(EKeys::K) && FEyeTrip::Allowed(this))) && !bRiding;   // alla plancia V cambia la vista della nave
	In.bUse = Press(EKeys::F);
	In.bGrenade = Press(EKeys::G);
	// i 4 POTERI EQUIPAGGIATI sul tastierino numerico 1-4 (si scelgono nel menu, scheda POTERI)
	if (bWar) { In.PowerKey = -1; }
	else if (Press(EKeys::NumPadOne)) { In.PowerKey = Equipped[0]; }
	else if (Press(EKeys::NumPadTwo)) { In.PowerKey = Equipped[1]; }
	else if (Press(EKeys::NumPadThree)) { In.PowerKey = Equipped[2]; }
	else if (Press(EKeys::NumPadFour)) { In.PowerKey = Equipped[3]; }
	if (Press(EKeys::One)) { In.SelectWeapon = 0; }
	if (Press(EKeys::Two)) { In.SelectWeapon = 1; }
	if (Press(EKeys::Three)) { In.SelectWeapon = 2; }
	if (Press(EKeys::Four)) { In.SelectWeapon = 3; }
	if (Press(EKeys::Five)) { In.SelectWeapon = 4; }
	if (Press(EKeys::Six)) { In.SelectWeapon = 5; }
	if (Press(EKeys::Seven)) { In.SelectWeapon = 6; }
	if (Press(EKeys::Eight)) { In.SelectWeapon = 7; }
	// la ruota delle armi: tieni premuta la rotella del mouse (o Y), scegli col mouse, lascia
	if (Down(EKeys::MiddleMouseButton) || Down(EKeys::Y))
	{
		if (!bWheelOpen) { bWheelOpen = true; WheelAim = FVector2D::ZeroVector; WheelPick = -1; }
		WheelAim += FVector2D(DX, DY) * 0.08f;
		if (bPadWheel) { WheelAim = PadWheel; In.Move = FVector2D::ZeroVector; }
		if (WheelAim.Size() > 1.f) { WheelAim.Normalize(); }
		if (WheelAim.Size() > 0.35f)
		{
			const float Ang = FMath::RadiansToDegrees(FMath::Atan2(WheelAim.X, WheelAim.Y));
			WheelPick = (FMath::RoundToInt((Ang < 0.f ? Ang + 360.f : Ang) / 45.f)) % NumGuns;
		}
		In.Look = FVector2D::ZeroVector;
		// dentro la ruota: clic sinistro / destro = il modello dopo / prima della stessa famiglia
		if (WheelPick >= 0 && Press(EKeys::LeftMouseButton)) { CycleFamily(WheelPick, 1); }
		if (WheelPick >= 0 && Press(EKeys::RightMouseButton)) { CycleFamily(WheelPick, -1); }
		In.bFire = In.bFirePressed = In.bAim = false;
	}
	else if (bWheelOpen)
	{
		bWheelOpen = false;
		if (WheelPick >= 0) { In.SelectWeapon = WheelPick; }
	}
	if (Press(EKeys::MouseScrollUp)) { In.Scroll = 1; }
	if (Press(EKeys::MouseScrollDown)) { In.Scroll = -1; }
	// SPAZIO: in plancia, nello spazio, Q ed E sono le bordate della nave-casa
	if (AEyeTerraSpace::OwnsHelmKeys(this)) { In.bPower = false; In.bKick = false; }   // X al timone = freno
	// al cannone (a mano): niente passi ne' spari col fucile, il mouse mira il cannone
	if (AEyeTerraSpace::IsManning(this)) { In.Move = FVector2D::ZeroVector; In.bFire = In.bFirePressed = In.bAim = false; In.bUse = false; In.bJump = In.bJumpPressed = false; }
	// (Claude di Simo) al quadro di comando di una luna: i tasti guidano la luna
	if (EyeMoons::IsDriving()) { In.Move = In.Look = FVector2D::ZeroVector; In.bFire = In.bFirePressed = In.bAim = In.bUse = In.bJump = In.bJumpPressed = false; }
	// in plancia LMB sono i cannoni di prua (AEyeTerraBase): il fucile tace
	if (bRiding) { In.bFire = In.bFirePressed = In.bAim = false; if (bPowerHand) { SetPowerHand(false); } }
	if (bCarWheel)
	{
		CarAim += FVector2D(DX, DY) * 0.08f;
		if (bPadWheel) { CarAim = PadWheel; In.Move = FVector2D::ZeroVector; }
		if (CarAim.Size() > 1.f) { CarAim.Normalize(); }
		if (CarAim.Size() > 0.35f)
		{
			const float Ang = FMath::RadiansToDegrees(FMath::Atan2(CarAim.X, CarAim.Y));
			CarPick = FMath::RoundToInt((Ang < 0.f ? Ang + 360.f : Ang) / (360.f / EyeCall::Num)) % EyeCall::Num;
		}
		In.Look = FVector2D::ZeroVector;
		In.bFire = In.bFirePressed = In.bAim = false;
	}
	// la ruota dei poteri (tieni Q): quattro spicchi, i poteri equipaggiati (su, destra, giu', sinistra)
	if (bPowerWheelOpen)
	{
		PowerWheelAim += FVector2D(DX, DY) * 0.08f;
		if (bPadWheel) { PowerWheelAim = PadWheel; In.Move = FVector2D::ZeroVector; }
		if (PowerWheelAim.Size() > 1.f) { PowerWheelAim.Normalize(); }
		if (PowerWheelAim.Size() > 0.35f)
		{
			const float Ang = FMath::RadiansToDegrees(FMath::Atan2(PowerWheelAim.X, PowerWheelAim.Y));
			const int32 Slot = (FMath::RoundToInt((Ang < 0.f ? Ang + 360.f : Ang) / (360.f / NumEquip))) % NumEquip;
			PowerWheelPick = Equipped[Slot];
		}
		In.Look = FVector2D::ZeroVector;
		In.bFire = In.bFirePressed = In.bAim = false;
	}
	// LA MANO DEL POTERE: al posto dell'arma; tasto destro (o sinistro) lancia, la rotella cambia potere, 1-8 riprendono l'arma
	if (bPowerHand && !bWheelOpen && !bPowerWheelOpen && !bCarWheel)
	{
		if (In.SelectWeapon >= 0 && !EyeStory::HandOnly()) { SetPowerHand(false); }   // (Claude di Manu) la campagna
		// (Edward) il tasto SINISTRO e' sempre lo sparo: con la mano del potere alzata riprende l'arma
		// (l'utente non riusciva piu' a sparare); il potere si lancia col DESTRO
		else if (Press(EKeys::LeftMouseButton) && !EyeStory::HandOnly()) { SetPowerHand(false); In.bAim = false; }
		else
		{
			In.bCastPower = Press(EKeys::RightMouseButton) || (EyeStory::HandOnly() && Press(EKeys::LeftMouseButton));
			if (In.Scroll != 0) { In.PowerKey = Equipped[(FMath::Max(EquipSlotOf(CurrentPower), 0) + (In.Scroll > 0 ? 1 : NumEquip - 1)) % NumEquip]; In.Scroll = 0; }
			In.bFire = In.bFirePressed = In.bAim = false;
		}
	}
	// col controller il potere si lancia con un pulsante solo: la mano si alza, lancia e l'arma torna da sola
	if (EyePad::TakeCast() && !bWar && !bRiding && !GetDriving() && !bWheelOpen && !bPowerWheelOpen && !bCarWheel && !bShipEditing && !bSwarm)
	{
		if (!bPowerHand) { SetPowerHand(true); PadCast = 0.7f; }
		In.bCastPower = true;
	}
	else if (PadCast > 0.f && (PadCast -= GetWorld()->GetDeltaSeconds()) <= 0.f && bPowerHand && !bPowerWheelOpen) { SetPowerHand(false); }
	if (bPowerHand && bWheelOpen) { In.bFire = In.bFirePressed = In.bAim = false; }
	// (Manu) LA RUOTA DEL GENERALE (Bloc Maiusc, Terra/EyeGeneral.cpp): il mouse sceglie l'ordine
	if (AEyeWar::IsGeneralWheelOpen(this)) { In.Look = FVector2D::ZeroVector; In.bFire = In.bFirePressed = In.bAim = false; }
	if (AEyeWar::IsGeneralAiming(this)) { In.bFire = In.bFirePressed = In.bAim = false; }   // (Manu) il clic sceglie il punto dell'ordine
	if (bSwarm) { In.bFire = In.bFirePressed = In.bAim = In.bKick = In.bGrenade = In.bPower = In.bBuild = In.bReload = false; }   // uno sciame non ha mani
	In.bCallShip = Press(EKeys::K) && !bRiding;
	In.bShipEditor = Press(EKeys::N) && !bRiding && !bShipEditing;
	// l'editor della nave: il mouse mette e toglie blocchi, la rotella sceglie il pezzo
	if (bShipEditing)
	{
		In.bFire = In.bFirePressed = In.bAim = false;
		In.bKick = In.bPower = In.bBuild = In.bUse = In.bGrenade = In.bAbility = In.bReload = false;
		In.SelectWeapon = -1;
		In.Scroll = 0;
		bWheelOpen = false;
	}
	// PROVA (Edward) -EyeMenuTest (seconda parte): l'hangar
	static const bool bMenuTest2 = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuTest"));
	if (bMenuTest2 && bShipEditing)
	{
		static float HT = 0.f;
		const float Was = HT;
		HT += GetWorld()->GetDeltaSeconds();
		if (Was < 3.f && HT >= 3.f)
		{
			const float Before = Health;
			FDamageEvent DE;
			TakeDamage(50.f, DE, nullptr, nullptr);
			UE_LOG(LogTemp, Display, TEXT("EyeMenuTest: nell'hangar, colpo da 50: vita %.0f -> %.0f"), Before, Health);
			FScreenshotRequest::RequestScreenshot(TEXT("EyeHangar"), true, false);
		}
		if (HT > 5.f) { FPlatformMisc::RequestExit(false); }
	}
	static const bool bImpactTest = FParse::Param(FCommandLine::Get(), TEXT("EyeImpattoTest"));   // (Claude di Simo) quanto vola chi prende ogni colpo
	if (bImpactTest && IsReady()) { EyeImpactTest(this, GetWorld()->GetDeltaSeconds()); }
	static const bool bDeathTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMorteTest"));   // (Claude di Simo) come cadono i soldati
	if (bDeathTest && IsReady()) { EyeDeathTest(this, GetWorld()->GetDeltaSeconds()); }
	static const bool bFarTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLontanoTest"));   // (Claude di Simo) i colori dei modelli, da vicino e da lontano
	static const bool bRideViewTest = FString(FCommandLine::Get()).Contains(TEXT("EyeMezziTest"));
	static const bool bSeatTest = FParse::Param(FCommandLine::Get(), TEXT("EyePostiTest"));
	if (bSeatTest && !bRemote && IsReady()) { EyeSeatTest(this, GetWorld()->GetDeltaSeconds()); }
	if (bRideViewTest && IsReady()) { EyeRideViewTest(this, GetWorld()->GetDeltaSeconds()); }
	if (bFarTest && IsReady()) { EyeFarTest(this, GetWorld()->GetDeltaSeconds()); }
	// PROVA (Edward) -EyeShootTest: il tasto sparo premuto da solo ogni mezzo secondo, e cosa lo blocca
	static const bool bShootTest = FParse::Param(FCommandLine::Get(), TEXT("EyeShootTest"));
	if (bShootTest && IsReady() && !bDead)
	{
		static float T = 0.f, NextT = 12.f;
		static int32 Ph = 0;
		T += GetWorld()->GetDeltaSeconds();
		// prima: sale sulla nave, la guida in prima persona, poi si alza e scende (come quando giochi)
		AEyeTerraBase* SB = AEyeTerraBase::Get(this);
		FVector Cab; FRotator Lk;
		if (Ph == 0 && T > 8.f && SB && SB->GetShipCabin(Cab, Lk)) { Teleport(Cab); SB->DebugLaunch(this); SB->DebugSetThirdPerson(false); Ph = 1; UE_LOG(LogTemp, Display, TEXT("EyeShootTest: decollo")); }
		if (Ph == 1 && T > 14.f && SB) { SB->DebugStandUp(this); Ph = 2; UE_LOG(LogTemp, Display, TEXT("EyeShootTest: in piedi, cavalca %d"), bRiding ? 1 : 0); }
		if (Ph < 2) { NextT = T + 1.f; }
		// (Claude di Simo) B ai comandi (le battaglie) non deve accendere la costruzione; a piedi si', e il tasto destro ridara' l'arma
		static int32 Bp = 0;
		if (Bp == 0 && Ph == 1 && T > 11.f) { Bp = 1; In.bBuild = true; UE_LOG(LogTemp, Display, TEXT("EyeShootTest: B ai comandi")); }
		if (Bp == 1 && Ph == 2 && T > 17.2f) { Bp = 2; In.bBuild = true; UE_LOG(LogTemp, Display, TEXT("EyeShootTest: B a piedi")); }
		if (Bp == 2 && T > 19.2f) { Bp = 3; In.bAim = true; UE_LOG(LogTemp, Display, TEXT("EyeShootTest: tasto destro")); }
		if (Ph >= 2 && T > NextT)
		{
			NextT += 0.5f;
			In.bFire = In.bFirePressed = true;
			const FEyeGun& G = Guns[Current];
			UE_LOG(LogTemp, Display, TEXT("EyeShootTest: %.1f s arma %s colpi %d/%d mano %d costruzione %d cavalca %d editor %d braccio %d timer fuoco %.2f pompa %.2f cambio %.2f ricarica %.2f calcio %.2f granata %.2f menu %d"),
				T, *G.Name, G.Ammo, G.Reserve, bPowerHand ? 1 : 0, bBuildMode ? 1 : 0, bRiding ? 1 : 0, bShipEditing ? 1 : 0, (LostLimbs & EyeLimb::ArmR) ? 1 : 0,
				FireCooldown, PumpTimer, SwitchTimer, ReloadTimer, KickTime, GrenadeAnim, IsInMenu() ? 1 : 0);
			if (T > 22.f) { FPlatformMisc::RequestExit(false); }
		}
	}
}

// ----------------------------------------------------------------------
void AEyeSurvivor::UpdateMovement(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	FVector Feet = GetActorLocation();
	const bool bLocked = ExecTime > 0.f || bDead;
	// (Claude di Simo) sopra un gigante che cammina: ti porta con se'
	if (const AActor* Ri = RideOn.Get())
	{
		if (FVector::Dist(Feet, RideFeet) < 60.f) { Feet += Ri->GetActorTransform().TransformPosition(RideLocal) - RideFeet; }
		else { RideOn = nullptr; }
	}

	// Guardare
	if (!bLocked)
	{
		const float Sens = 2.5f * (1.f - AimAlpha * 0.35f);
		Yaw += In.Look.X * Sens;
		Pitch = FMath::Clamp(Pitch + In.Look.Y * Sens, -88.f, 88.f);
		SwayLag += FVector2D(-In.Look.X, In.Look.Y) * 0.06f;
	}
	SwayLag = FMath::Vector2DInterpTo(SwayLag, FVector2D::ZeroVector, Dt, 9.f);
	SwayLag.X = FMath::Clamp(SwayLag.X, -3.f, 3.f);
	SwayLag.Y = FMath::Clamp(SwayLag.Y, -3.f, 3.f);
	if (!bRemote && AEyeFrontDrop::Carry(this, In.bJumpPressed))   // (Claude di Simo) appeso al mezzo che ti porta al fronte
	{
		Vel = FVector::ZeroVector;
		bInWater = false;
		MoveState.bGround = false;
		return;
	}
	if (bRiding)
	{
		// a bordo: si guarda, non si cammina
		Vel = FVector::ZeroVector;
		bInWater = false;
		MoveState.bGround = true;
		// (Edward) al timone della nave-casa il corpo resta seduto dritto verso la prua: il mouse guida la nave, non gira il corpo
		const AEyeTerraBase* RB = AEyeTerraBase::Get(this);
		if (RB && RB->IsFlying() && RB->GetPilot() == this) { SetActorRotation(FRotator(0.f, RB->GetShipForward().Rotation().Yaw, 0.f)); }
		else { SetActorRotation(FRotator(0.f, Yaw, 0.f)); }
		W->Focus = Feet;
		return;
	}
	if (bShipEditing)
	{
		// l'editor: si vola liberi attorno alla nave (attraverso i blocchi), Spazio su, Ctrl giu', Shift veloce
		const FVector Look = FRotator(Pitch, Yaw, 0.f).Vector();
		const FVector Rt = FRotationMatrix(FRotator(0.f, Yaw, 0.f)).GetUnitAxis(EAxis::Y);
		FVector Fly = Look * In.Move.X + Rt * In.Move.Y + FVector(0, 0, (In.bJump ? 1.f : 0.f) - (In.bCrouch ? 1.f : 0.f));
		if (Fly.SizeSquared() > 1.f) { Fly.Normalize(); }
		Vel = FMath::VInterpTo(Vel, Fly * (In.bSprint ? 3200.f : 1300.f), Dt, 8.f);
		Feet += Vel * Dt;
		SetActorLocation(Feet);
		SetActorRotation(FRotator(0.f, Yaw, 0.f));
		MoveState.bGround = false;
		FallSpeed = 0.f;
		W->Focus = Feet;
		return;
	}

	// a bordo della nave-casa in volo: si cammina nelle sue stanze (le coordinate sono quelle del decollo)
	FVector ShipOff = FVector::ZeroVector;
	AEyeTerraBase* ShipBase = AEyeTerraBase::Get(this);
	// (Claude di Manu) posata sulla pista di un incrociatore, la nave-casa e' nella griglia del ponte: comanda quella
	const bool bPad = ShipBase && ShipBase->IsOnPad();
	const TMap<FIntVector, uint8>* SpaceDeck = nullptr;   // SPAZIO: il ponte di una nave pirata abbordata
	bool bShipFrame = bPad && AEyeTerraSpace::FindDeck(this, Feet, ShipOff, SpaceDeck);
	if (!bShipFrame) { bShipFrame = ShipBase && ShipBase->IsAboard(Feet, ShipOff); }
	if (!bShipFrame) { bShipFrame = AEyeTerraSpace::FindDeck(this, Feet, ShipOff, SpaceDeck); }
	const bool bHomeFrame = bShipFrame && !SpaceDeck;   // la nave-casa gira: si cammina nelle sue coordinate
	// solo l'imbardata: dentro la nave la gravita' tira verso il SUO pavimento, anche quando punta in su
	const FQuat ShipQ = bHomeFrame ? ShipBase->GetShipYawQuat() : FQuat::Identity;
	if (bShipFrame)
	{
		Feet = bHomeFrame ? ShipBase->FlyLocal(Feet) : Feet - ShipOff;
		W->BeginShipFrame(SpaceDeck ? SpaceDeck : &ShipBase->GetShipCells());
	}

	const FRotator YawRot(0.f, Yaw, 0.f);
	const FVector Fwd = YawRot.Vector(), Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
	FVector Wish = bLocked ? FVector::ZeroVector : (Fwd * In.Move.X + Right * In.Move.Y);
	if (Wish.SizeSquared() > 1.f) { Wish.Normalize(); }

	const bool bGround = MoveState.bGround;
	{
		// il mare c'e' solo dove il terreno naturale sta sotto il suo livello (non nelle buche delle esplosioni)
		SeaCheck -= Dt;
		if (SeaCheck <= 0.f)
		{
			SeaCheck = 0.25f;
			const FIntVector FV = AEyeVoxelWorld::ToVoxel(Feet);
			bSeaColumn = EyePlanetRules::IsSea(this, W, FV.X, FV.Y);
		}
	}
	bInWater = bSeaColumn && Feet.Z < WaterLevel * VoxelSize - 20.f + EyePlanetRules::Tide(this, PlanetAtWorld(Feet.X));

	// Accovacciarsi / scivolata
	const float HorizSpeed = FVector(Vel.X, Vel.Y, 0.f).Size();
	if (In.bCrouchPressed && bGround && bSprinting && HorizSpeed > 650.f && !bSliding)
	{
		bSliding = true;
		SlideTime = 0.f;
		const FVector Dir = FVector(Vel.X, Vel.Y, 0.f).GetSafeNormal();
		Vel += Dir * 420.f;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("slide"), Feet, 0.7f, FMath::FRandRange(0.9f, 1.1f), 2500.f); }
	}
	const bool bWantCrouch = In.bCrouch || bSliding || bTestCrouch;
	if (bWantCrouch)
	{
		bCrouched = true;
	}
	else if (bCrouched && !W->BoxBlocked(Feet, FVector(Radius, Radius, StandHeight)))
	{
		bCrouched = false;
	}
	const float Height = bCrouched ? CrouchHeight : StandHeight;

	bSprinting = !bLocked && In.bSprint && In.Move.X > 0.1f && !bCrouched && AimAlpha < 0.5f && !bInWater;
	float Speed = (bCrouched ? 330.f : (bSprinting ? 960.f : 600.f)) * EyeOutfits::Get(Outfit).Speed;
	if (bInWater) { Speed *= 0.55f; }
	if (AimAlpha > 0.5f) { Speed *= 0.7f; }
	Speed *= 1.1f;   // il passo che aveva l'assalto leggero, ora di tutti
	Speed *= AEyeFieldProps::Drag(this);   // i fili di seta, la campana

	if (bSliding)
	{
		SlideTime += Dt;
		FVector H(Vel.X, Vel.Y, 0.f);
		const float S = FMath::Max(0.f, H.Size() - 520.f * Dt);
		H = H.GetSafeNormal() * S;
		Vel.X = H.X; Vel.Y = H.Y;
		if (S < 420.f || !In.bCrouch || SlideTime > 1.2f || !bGround)
		{
			bSliding = false;
		}
	}
	else if (bGround)
	{
		const FVector Target = Wish * Speed;
		FVector H(Vel.X, Vel.Y, 0.f);
		const float Accel = (Wish.IsNearlyZero() ? 7000.f : 9000.f) * Dt;
		H.X = Approach(H.X, Target.X, Accel * FMath::Max(0.3f, FMath::Abs(Wish.X) + (Wish.IsNearlyZero() ? 1.f : 0.f)));
		H.Y = Approach(H.Y, Target.Y, Accel * FMath::Max(0.3f, FMath::Abs(Wish.Y) + (Wish.IsNearlyZero() ? 1.f : 0.f)));
		Vel.X = H.X; Vel.Y = H.Y;
	}
	else
	{
		// In aria: controllo, ma non si accelera oltre
		FVector H(Vel.X, Vel.Y, 0.f);
		const float Before = H.Size();
		H += Wish * 2200.f * Dt;
		const float Cap = FMath::Max(Before, Speed);
		if (H.Size() > Cap) { H = H.GetSafeNormal() * Cap; }
		Vel.X = H.X; Vel.Y = H.Y;
	}

	// Salto (con un attimo di tolleranza dopo il bordo e prima di toccare terra)
	CoyoteTime = bGround ? 0.12f : CoyoteTime - Dt;
	JumpBuffer = In.bJumpPressed ? 0.15f : JumpBuffer - Dt;
	if (!bLocked && JumpBuffer > 0.f && CoyoteTime > 0.f && !bCrouched)
	{
		// (Claude di Simo) IL SALTO DELLA FAZIONE: i Seguaci saltano lungo, gli Fnord saltano alto come ragni
		Vel.Z = bInWater ? 420.f : (Faction == 2 ? 860.f : 610.f);   // (Claude di Simo) via il super salto dei Seguaci: hanno lo zaino a razzo
		if (Faction == 0 && !bInWater && In.Move.X > 0.1f) { Vel += Fwd * 520.f; }
		JumpBuffer = 0.f;
		CoyoteTime = 0.f;
		bSliding = false;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("jump"), Feet, 0.4f, FMath::FRandRange(0.9f, 1.1f), 2000.f); }
	}
	// Aggrappata: contro un bordo alto fino a ~1,6 m, saltando, si sale
	if (!bGround && !bLocked && In.bJump && In.Move.X > 0.2f && Vel.Z < 500.f && Vel.Z > -600.f)
	{
		const FVector Probe = Feet + Fwd * 30.f;
		if (W->BoxBlocked(Probe, FVector(Radius, Radius, Height)) && !W->BoxBlocked(Probe + FVector(0, 0, 165), FVector(Radius, Radius, Height)) && !W->BoxBlocked(Feet + FVector(0, 0, 165), FVector(Radius, Radius, Height)))
		{
			Vel.Z = 451.f;   // salto alto 1 m come prima (con la gravita' vera basta meno spinta)
			Vel += Fwd * 120.f;
		}
	}

	const float Gravity = (float)EyeTerra::GravityAt(GetActorLocation().X);   // (Edward) gravita' vera; (Claude di Simo) sulle lune bassa
	const auto FallStep = EyeTerra::AirStep(Vel.Z,Dt,5000.0,Gravity);
	const double WaterDelta = (Vel.Z-0.225*Gravity*Dt)*Dt;
	Vel.Z = bInWater ? Vel.Z - Gravity * Dt * 0.45f : FallStep.Speed;
	const double FreeSpeed = Vel.Z;
	// (Claude di Simo) A NUOTO: tieni SPAZIO e sali; al pelo dell'acqua un colpo di reni per uscire
	if (bInWater && In.bJump && !bLocked)
	{
		const float Under = WaterLevel * VoxelSize + EyePlanetRules::Tide(this, PlanetAtWorld(Feet.X)) - Feet.Z;
		Vel.Z = Under < 150.f ? FMath::Max(Vel.Z, 560.f) : FMath::Min(FMath::Max(Vel.Z, 0.f) + 1500.f * Dt, 340.f);
	}
	// SEGUACI: il jetpack (tieni SPAZIO in aria)
	if (Faction == 0 && !EyeStory::Active() && !bGround && !bLocked && In.bJump && JetFuel > 0.f && CoyoteTime <= 0.f)
	{
		Vel.Z = FMath::Min(Vel.Z + (Gravity + 1100.f) * Dt, 650.f);
		JetFuel = FMath::Max(0.f, JetFuel - Dt / 2.6f);
		if (AEyeTerraFX* JFX = AEyeTerraFX::Get(this); JFX && FMath::FRand() < 0.5f)
		{
			JFX->Smoke(Feet + FVector(0, 0, 60.f) - FRotator(0.f, Yaw, 0.f).Vector() * 30.f, 1, 12.f, FLinearColor(0.5f, 0.45f, 0.4f), 0.6f, -200.f);
		}
	}
	else if (bGround)
	{
		JetFuel = FMath::Min(1.f, JetFuel + Dt / 3.f);
	}
	// (Claude di Simo) IL MOVIMENTO DELLA FAZIONE (il jetpack dei Seguaci ha la precedenza finche' ha carburante)
	FactionMove = 0;
	// (Claude di Manu) solo mentre lo si usa davvero (in aria con SPAZIO): prima spegneva sempre l'arrampicata dei Fnord d'assalto
	const bool bJetOn = Faction == 0 && !EyeStory::Active() && JetFuel > 0.f && !bGround && In.bJump && CoyoteTime <= 0.f;
	if (!bLocked && !bInWater && !bJetOn)
	{
		if (Faction == 0 && !EyeStory::Active() && !bGround && In.bJump && CoyoteTime <= 0.f && Vel.Z < -120.f)
		{
			// SEGUACI: le ali nere si aprono, si plana in avanti
			Vel.Z = FMath::FInterpTo(Vel.Z, -230.f, Dt, 6.f);
			FVector H(Vel.X, Vel.Y, 0.f);
			H = FMath::VInterpTo(H, Fwd * FMath::Max(H.Size(), 820.f), Dt, 1.5f);
			Vel.X = H.X; Vel.Y = H.Y;
			FactionMove = 1;
		}
		else if (Faction == 1 && GetKind() == 2 && !bGround && !In.bCrouch && CoyoteTime <= 0.f && FloatFuel > 0.f && !bInWater)
		{
			// (Claude di Simo) L'ARCANGELO vola sempre: SPAZIO sale (fino a 30 m), senza tasti resta sospeso, accovacciato scende
			const float Below = Feet.Z - W->GroundNear(Feet, 10.f);
			const float WantZ = In.bJump ? FMath::Clamp((3000.f - Below) * 3.f, -200.f, 420.f) : (Vel.Z > 60.f ? Vel.Z * 0.9f : -14.f);
			if (In.bJump || Vel.Z < -20.f) { Vel.Z = FMath::FInterpTo(Vel.Z, WantZ, Dt, 4.f); }
			FloatFuel = FMath::Max(0.f, FloatFuel - Dt / (In.bJump ? 22.f : 45.f));
			FactionMove = 2;
			if (AEyeTerraFX* FFX = AEyeTerraFX::Get(this); FFX && FMath::FRand() < 0.2f) { FFX->Sparks(Feet + FVector(0, 0, 10.f), FVector(0, 0, -1), 2, FLinearColor(1.f, 0.8f, 0.35f), 160.f); }
		}
		else if (Faction == 1 && !bGround && In.bJump && CoyoteTime <= 0.f && FloatFuel > 0.f)
		{
			// FEDELI: gli anelli d'occhi sostengono il corpo, si sale e si vola fino a 7 m da terra (Claude di Manu), poi si resta li'
			const float Below = Feet.Z - W->GroundNear(Feet, 10.f);
			const float WantZ = Below < 680.f ? 300.f : FMath::Clamp((700.f - Below) * 3.f, -200.f, 120.f);
			Vel.Z = FMath::FInterpTo(Vel.Z, WantZ, Dt, 3.5f);
			FloatFuel = FMath::Max(0.f, FloatFuel - Dt / 12.f);
			FactionMove = 2;
			if (AEyeTerraFX* FFX = AEyeTerraFX::Get(this); FFX && FMath::FRand() < 0.25f) { FFX->Sparks(Feet + FVector(0, 0, 10.f), FVector(0, 0, -1), 2, FLinearColor(1.f, 0.8f, 0.35f), 160.f); }
		}
		else if (Faction == 2 && In.Move.X > 0.2f && !bCrouched)
		{
			// FNORD: contro un muro si sale come un ragno
			const FVector Wall = Feet + Fwd * (Radius + 14.f) + FVector(0.f, 0.f, 30.f);   // sopra il pavimento: solo un muro vero
			if (W->BoxBlocked(Wall, FVector(Radius * 0.6f, Radius * 0.6f, Height * 0.5f)))
			{
				Vel.Z = FMath::Max(Vel.Z, In.bSprint ? 520.f : 340.f);
				FactionMove = 3;
				// Raycast from the chest. The wall tangent, not camera pitch, drives the rig.
				FIntVector WallCell; FVector HitPoint, Surface; float Gap=0.f;
				const FVector Probe=Feet+FVector(0,0,65);
				SurfaceYaw=FRotator::NormalizeAxis(FMath::RoundToFloat(Yaw/90.f)*90.f-Yaw);
				SurfaceReach=Radius;
				if (W->Raycast(Probe,Fwd,Radius+65.f,WallCell,HitPoint,Surface,Gap) && FMath::Abs(Surface.Z)<.4f && !Surface.IsNearlyZero())
				{
					SurfaceYaw=FRotator::NormalizeAxis((-Surface).Rotation().Yaw-Yaw);
					SurfaceReach=FMath::Clamp(float(FVector::DotProduct(Probe-HitPoint,Surface)),18.f,65.f);
				}
			}
		}
	}
	if (bGround) { FloatFuel = FMath::Min(1.f, FloatFuel + Dt / 2.5f); }
	UpdateFactionJump(Dt, bGround, bLocked, bShipFrame);   // il rampino dei Fnord, lo schianto dei Seguaci (Terra/EyeFactionMoves.cpp)
	Vel.Z = FMath::Max(Vel.Z, bInWater ? -500.f : -5000.f);
	if (bPodFall)   // (Claude di Manu) la capsula: scende frenando, non ci si fa male
	{
		Vel.Z = FMath::Max(Vel.Z, -900.f);
		if (bGround || bInWater) { bPodFall = false; }
	}
	if (ExecTime > 0.f) { Vel.X = ExecPush.X; Vel.Y = ExecPush.Y; }   // (Claude di Manu) addosso alla vittima
	FallSpeed = Vel.Z;

	const FVector Half(bSwarm ? 24.f : Radius, bSwarm ? 24.f : Radius, bSwarm ? 62.f : Height);   // (Claude di Simo) lo sciame passa dai buchi di un blocco
	FEyeMoveResult R;
	R.bGround = bGround;
	if (bShipFrame) { Vel = ShipQ.UnrotateVector(Vel); }
	// Le abilita' e il riferimento ruotato della nave comandano direttamente la velocita'.
	const double CorrectionZ = !bShipFrame && Vel.Z == FreeSpeed
		? (bInWater ? WaterDelta : FallStep.DeltaZ)-FreeSpeed*Dt : 0.0;
	// (Claude di Manu) la navetta nell'hangar e il cruscotto fermano come i muri, sia in volo sia a terra
	const bool bShipSolid = ShipBase && (bHomeFrame || (!bShipFrame && !ShipBase->IsFlying())) && FVector::DistSquared(Feet, bHomeFrame ? ShipBase->FlyLocal(ShipBase->GetShipCenter()) : ShipBase->GetShipCenter()) < FMath::Square(4000.0);
	if (bShipSolid)
	{
		ShipBase->FreeFromSolids(Feet, Half);
		W->SetWalkSolids(&ShipBase->GetWalkSolids());
	}
	if (const TSet<FIntVector>* Deck = AEyeTripRide::DeckAt(Feet)) { W->SetWalkSolids(Deck); }   // (Claude di Simo) il ponte di un mezzo di squadra
	W->MoveBox(Feet, Vel, Half, Dt, bGround ? 52.f : 0.f, R, CorrectionZ);
	W->SetWalkSolids(nullptr);
	const bool bWasOnDeck = bShipFrame;   // (Claude di Simo) su una nave o una base: la collisione e' gia' la sua
	if (bShipFrame)
	{
		W->EndShipFrame();
		Vel = ShipQ.RotateVector(Vel);
		Feet = bHomeFrame ? ShipBase->FlyPoint(Feet) : Feet + ShipOff;
		bShipFrame = false;
	}
	if (R.SteppedUp > 0.f)
	{
		StepSmooth -= R.SteppedUp;
	}
	// i veicoli sono solidi: non ci si passa attraverso (se lo spostamento non entra in un muro)
	{
		FVector Pushed = Feet;
		// (Claude di Simo) GIGANTI E CORAZZATE SONO SOLIDI: tutto il corpo (tre sfere: piedi, pancia, testa); sopra ci si sta in piedi
		bool bBig = false;
		AActor* Under = nullptr;
		// (Claude di Simo) ma non se cammini su una nave o una base (sali, scendi, sei a bordo): li' conta il suo pavimento, e la
		// spinta nel mondo ti cacciava dentro lo scafo
		for (const float Hz : { Radius, Height, 2.f * Height - Radius })
		{
			if (bWasOnDeck) { break; }
			FVector C = Pushed + FVector(0.f, 0.f, Hz);
			AActor* Who = nullptr;
			if (EyeSolid::PushOut(this, C, Radius + 5.f, nullptr, nullptr, &Who)) { if (Hz == Radius && C.Z > Pushed.Z + Hz + 0.01f) { Under = Who; } Pushed = C - FVector(0.f, 0.f, Hz); bBig = true; }
		}
		RideOn = Under;   // sotto i piedi c'e' un gigante: ti porta
		if ((AEyeVehicle::PushOut(this, Pushed, Radius) || bBig) && !W->BoxBlocked(Pushed, Half))
		{
			const FVector D = Pushed - Feet;
			Feet = Pushed;
			const FVector N = D.GetSafeNormal();
			const float Into = FVector::DotProduct(Vel, N);
			if (Into < 0.f) { Vel -= N * Into; }
			if (N.Z > 0.6f) { R.bGround = true; Vel.Z = FMath::Max(Vel.Z, 0.f); }   // in piedi sopra
		}
		else if (bBig)
		{
			// (Claude di Manu) la spinta finiva in un muro o nel suolo e allora si passava ATTRAVERSO lo scafo: prima si prova di
			// lato, se no ci si ferma dov'eri (mai se stai gia' uscendo: li' ti lascia andare)
			RideOn = nullptr;
			const FVector Side(Pushed.X, Pushed.Y, Feet.Z), Was = GetActorLocation();
			const FVector Push = Pushed - Feet, Step = Feet - Was;
			if (FVector::DistSquared2D(Side, Feet) > 1.0 && !W->BoxBlocked(Side, Half)) { Feet = Side; }
			else if (FVector::DotProduct(Step, Push) < 0.0 && Step.Size() < 300.0)
			{
				const FVector Stay(Was.X, Was.Y, Feet.Z);
				Feet = W->BoxBlocked(Stay, Half) ? Was : Stay;
				Vel.X = Vel.Y = 0.f;
			}
		}
		// (Claude di Manu) NEL FERRO DI UN INCROCIATORE CADUTO NON SI STA MAI: se ci stavi entrando resti dov'eri, se ci sei gia' (ti e' caduto
		// addosso, o la spinta di prima ti ha messo in un altro pezzo) esci nel posto libero piu' vicino
		if (const AEyeSkyWar* Sky = bWasOnDeck ? nullptr : AEyeSkyWar::Get(this); Sky && Sky->InWreckIron(Feet))
		{
			const FVector Was = GetActorLocation();
			if (!Sky->InWreckIron(Was)) { Feet = Was; Vel.X = Vel.Y = 0.f; }
			else
			{
				bool bOut = false;
				for (float D = 50.f; D <= 1500.f && !bOut; D += 50.f)
				for (int32 a = 0; a < 16 && !bOut; ++a)
				for (const float Up : { 0.f, 60.f, 160.f, 320.f })
				{
					const FVector Q = Feet + FRotator(0.f, a * 22.5f, 0.f).Vector() * D + FVector(0.f, 0.f, Up);
					if (!Sky->InWreckIron(Q) && !W->BoxBlocked(Q, Half)) { Feet = Q; bOut = true; break; }
				}
			}
		}
		if (const AActor* Ri = RideOn.Get()) { RideFeet = Feet; RideLocal = Ri->GetActorTransform().InverseTransformPosition(Feet); }
	}
	// Atterraggio
	if (R.bGround && !bGround)
	{
		const float Impact = -FallSpeed;
		if (Impact > 300.f)
		{
			LandDipVel -= FMath::Min(Impact, 2000.f) * 0.06f;
			Footstep(FMath::Clamp(Impact / 1200.f, 0.3f, 1.f));
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("land"), Feet, FMath::Clamp(Impact / 1400.f, 0.2f, 1.f), 1.f, 2000.f); }
		}
		if (Impact > 1500.f && !bGodMode && !bInWater && Time > GrappleSafe)
		{
			FPointDamageEvent Ev;
			Ev.Damage = (Impact - 1500.f) * 0.09f;
			Ev.ShotDirection = FVector(0, 0, -1);
			TakeDamage(Ev.Damage, Ev, nullptr, this);
		}
		AirTime = 0.f;
	}
	if (!R.bGround) { AirTime += Dt; }
	MoveState = R;
	if (bGrapple) { GrappleVel = Vel; }   // il muro o il soffitto hanno fermato il dondolio
	// (Claude di Manu) CADUTO DA UNA NAVE IN CIELO: dopo una decina di metri la capsula di salvataggio ti porta a terra vivo (prima ci si schiantava)
	if (bWasOnDeck) { DeckLeft = Time; }
	else if (!bDead && !bPodFall && !bGrapple && !R.bGround && Vel.Z < -1500.f && Time - DeckLeft < 6.f)
	{
		const int32 H = W->GetGen().Sample(FMath::FloorToInt(Feet.X / EyeTerra::VoxelSize), FMath::FloorToInt(Feet.Y / EyeTerra::VoxelSize)).Height;
		if (Feet.Z - H * EyeTerra::VoxelSize > 9000.0)
		{
			SetActorLocation(Feet);
			if (PodToGround())
			{
				UE_LOG(LogTemp, Display, TEXT("EyeSurvivor: caduto da una nave, capsula di salvataggio"));
				ShowMessage(TEXT("SEI CADUTO DALLA NAVE: LA CAPSULA DI SALVATAGGIO TI PORTA A TERRA"), 4.f, true);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("jump"), 0.8f, 0.5f); }
				DeckLeft = -100.f;
				Feet = GetActorLocation();
			}
			DeckLeft = -100.f;
		}
	}
	// (Claude di Simo) MAI OLTRE LA MAPPA: finito dentro il terreno (scendendo dalla nave che si posava) o sotto il mondo, torni su
	{
		const FVector Mid = Feet + FVector(0.f, 0.f, Height * 0.5f);
		const bool bBelow = Feet.Z < -200.f;
		const bool bBuried = !bWasOnDeck && !bDead && (bBelow || (W->IsGeneratedAt(Feet) && W->IsSolid(AEyeVoxelWorld::ToVoxel(Mid)) && W->BoxBlocked(Feet, FVector(5.f, 5.f, Height))));
		BuriedT = bBuried ? BuriedT + Dt : 0.f;
		if (BuriedT > 0.7f)
		{
			BuriedT = 0.f;
			FVector Up = FVector(Feet.X, Feet.Y, FMath::Max(0.0, Feet.Z));
			bool bFree = false;
			if (!bBelow) { for (int32 k = 1; k < 400 && !bFree; ++k) { Up.Z = (FMath::FloorToDouble(Feet.Z / 50.0) + k) * 50.0 + 1.0; bFree = !W->BoxBlocked(Up, Half); } }
			if (!bFree) { Up.Z = W->GroundZ(Up) + 5.0; }
			UE_LOG(LogTemp, Display, TEXT("EyeSurvivor: era sotto terra a %s, riportato a %s"), *Feet.ToCompactString(), *Up.ToCompactString());
			Feet = Up;
			Vel = FVector::ZeroVector;
			ShowMessage(TEXT("ERI FINITO SOTTO TERRA: IL RAGNO TI HA TIRATO FUORI"), 3.f, true);
		}
	}
	SetActorLocation(Feet);
	SetActorRotation(ShipTiltAt(this, Feet) * FRotator(0.f, Yaw, 0.f).Quaternion());
	W->Focus = Feet;

	// Passi
	if (R.bGround && !bSliding)
	{
		const float HS = FVector(Vel.X, Vel.Y, 0.f).Size();
		StepDistance += HS * Dt;
		const float Stride = bSprinting ? 230.f : (bCrouched ? 140.f : 175.f);
		if (StepDistance > Stride)
		{
			StepDistance = 0.f;
			Footstep(bCrouched ? 0.25f : (bSprinting ? 0.75f : 0.5f));
		}
		BobAmount = FMath::FInterpTo(BobAmount, FMath::Clamp(HS / 600.f, 0.f, 1.6f), Dt, 10.f);
		BobPhase += HS * Dt * 0.0165f;
	}
	else
	{
		BobAmount = FMath::FInterpTo(BobAmount, 0.f, Dt, 6.f);
	}

	// Acqua tossica: brucia
	if (bInWater && !bDead && EyePlanetRules::IsToxicWater(PlanetAtWorld(Feet.X)))
	{
		WaterHurt += Dt;
		if (WaterHurt > 0.5f)
		{
			WaterHurt = 0.f;
			if (!bGodMode)
			{
				Health -= 3.f;
				LastHurt = Time;
				if (Health <= 0.f) { Die(Feet); }
			}
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("geiger"), 0.5f, FMath::FRandRange(0.8f, 1.3f)); }
		}
	}
}

void AEyeSurvivor::Footstep(float Volume)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	if (!W || !S)
	{
		return;
	}
	const uint8 T = W->GetVoxel(AEyeVoxelWorld::ToVoxel(GetActorLocation() - FVector(0, 0, 10)));
	FName Snd = TEXT("step_soft");
	if (bInWater) { Snd = TEXT("step_water"); }
	else if (T == 0) { Snd = TEXT("step_metal"); }   // (Claude di Manu) sotto non c'e' un blocco del mondo: e' il ponte di una nave
	else if (T != 0 && T != 255)
	{
		switch (Block(T).Surface)
		{
		case ESurface::Stone: case ESurface::Glass: Snd = TEXT("step_stone"); break;
		case ESurface::Metal: Snd = TEXT("step_metal"); break;
		case ESurface::Flesh: Snd = TEXT("step_flesh"); break;
		default: break;
		}
	}
	S->Play(Snd, GetActorLocation(), Volume, FMath::FRandRange(0.85f, 1.15f), 2500.f);
}

// ----------------------------------------------------------------------
void AEyeSurvivor::UpdateCamera(float Dt)
{
	// (Manu) V a piedi: terza / prima persona
	if (In.bThirdKey && !bDead && !Driving.IsValid() && !PassengerOf.IsValid())
	{
		bThirdPerson = !bThirdPerson;
		ShowMessage(bThirdPerson ? TEXT("TERZA PERSONA (V PER TORNARE IN PRIMA)") : TEXT("PRIMA PERSONA"), 2.f);
	}
	// (Manu) il ragno Fnord e' basso: la visuale sta appena sopra la sua testa
	const bool bLowSpider = GetFaction() == EyeFaction::Fnord;
	const float TargetEye = bDead ? 25.f : bSwarm ? 45.f : (bSliding ? (bLowSpider ? 60.f : 80.f) : (bCrouched ? (bLowSpider ? 78.f : 100.f) : (bLowSpider ? 108.f : 158.f)));
	EyeHeight = FMath::FInterpTo(EyeHeight, TargetEye, Dt, bDead ? 3.f : 12.f);
	StepSmooth = FMath::FInterpTo(StepSmooth, 0.f, Dt, 14.f);
	// molla dell'atterraggio
	LandDipVel += (-LandDip * 160.f - LandDipVel * 16.f) * Dt;
	LandDip += LandDipVel * Dt;

	const float BobZ = FMath::Sin(BobPhase * 2.f) * 2.6f * BobAmount;
	const float BobY = FMath::Sin(BobPhase) * 1.6f * BobAmount;
	Camera->SetRelativeLocation(FVector(0.f, BobY * (1.f - AimAlpha), EyeHeight + StepSmooth + BobZ * (1.f - AimAlpha * 0.7f) + LandDip));

	// Scossa (trauma^2, rumore morbido)
	Trauma = FMath::Max(0.f, Trauma - Dt * 2.4f);   // (Simo) si spegne prima
	ShakeTime += Dt;
	const float T2 = Trauma * Trauma;
	const float SP = FMath::PerlinNoise1D(ShakeTime * 11.f) * 2.2f * T2;
	const float SY = FMath::PerlinNoise1D(ShakeTime * 11.f + 50.f) * 2.2f * T2;
	const float SR = FMath::PerlinNoise1D(ShakeTime * 11.f + 100.f) * 1.8f * T2;

	const float AimBack = EyeGunFeel::Get(Guns[Current].Looks(), Guns[Current].Body).Return;
	RecoilPitch = FMath::FInterpTo(RecoilPitch, 0.f, Dt, AimBack);
	RecoilYaw = FMath::FInterpTo(RecoilYaw, 0.f, Dt, AimBack);
	const float TargetLean = bDead ? 75.f : (bSliding ? -8.f : -In.Move.Y * 1.2f);
	Lean = FMath::FInterpTo(Lean, TargetLean, Dt, bDead ? 2.f : 8.f);
	// a bordo della nave-casa inclinata (non al timone: il pilota guarda dove va la nave) la vista si inclina con lei
	const FQuat Tilt = bRiding ? FQuat::Identity : ShipTiltAt(this, GetActorLocation());
	// (Claude di Manu) la testa accompagna il colpo: indietro caricando, giu' e di lato quando cala
	FVector MelOff; FRotator MelRot;
	MeleeCamera(MelOff, MelRot);
	if (!bThirdPerson) { Camera->AddRelativeLocation(MelOff); }
	Camera->SetWorldRotation(Tilt * FRotator(Pitch + RecoilPitch + SP + MelRot.Pitch, Yaw + RecoilYaw + SY + MelRot.Yaw, Lean + SR + MelRot.Roll).Quaternion());
	if (const FRotator Nod = EyeBlast::Head(); !bThirdPerson && !Nod.IsNearlyZero(0.01f)) { Camera->AddLocalRotation(Nod); }   // (Claude di Manu) lo scoppio vicino ti sposta la testa
	// alla plancia della nave-casa: di base la vista da fuori, dietro la nave (V cambia)
	{
		AEyeTerraBase* ShipB = bRiding ? AEyeTerraBase::Get(this) : nullptr;
		AEyeWingShip* WingB = bRiding ? AEyeWingShip::PilotedBy(this) : nullptr;   // la tua nave personale
		// (Edward) VISUALE AGGANCIATA ALLA NAVE: al timone si guarda da dove guarda la nave (prua, beccheggio e
		// rollio nelle virate); il mouse dice dove deve andare, la vista arriva con lei. ALT tenuto: sguardo libero.
		const bool bHelmShip = ShipB && ShipB->IsFlying() && ShipB->GetPilot() == this;
		bool bFreeLook = false;
		if (const APlayerController* LPC = Cast<APlayerController>(GetController())) { bFreeLook = bRiding ? EyeFlight::FreeLook(LPC) : (LPC->IsInputKeyDown(EKeys::LeftAlt) || LPC->IsInputKeyDown(EKeys::RightAlt)); }
		// (Claude di Simo) K alla guida: lo sguardo libero resta acceso finche' non lo rispegni (o ti alzi)
		if (!bRiding) { EyeFlight::ResetFreeLook(); }
		if (EyeFlight::IsFreeLookToggled() != bFreeLookShown) { bFreeLookShown = EyeFlight::IsFreeLookToggled(); if (bRiding) ShowMessage(bFreeLookShown ? TEXT("SGUARDO LIBERO: GUARDATI INTORNO COL MOUSE (K PER TORNARE A GUIDARE)") : TEXT("GUIDA COL MOUSE"), 2.f); }
		bool bAnchor = false;
		FRotator ShipRot = FRotator::ZeroRotator;
		if (!bFreeLook && WingB) { ShipRot = WingB->GetRot(); bAnchor = true; }
		else if (!bFreeLook && bHelmShip) { ShipRot = FRotationMatrix::MakeFromXZ(ShipB->GetShipForward(), ShipB->GetShipQuat().GetUpVector()).Rotator(); bAnchor = true; }
		const bool bWingCab = WingB && WingB->IsCockpitView();   // (Claude di Simo) V nella navetta: dalla cabina
		if (bAnchor && ((bHelmShip && !ShipB->IsThirdPerson()) || bWingCab))
		{
			// in plancia, prima persona: la testa e' attaccata alla nave
			Camera->SetWorldRotation(FRotator(ShipRot.Pitch + SP, ShipRot.Yaw + SY, ShipRot.Roll + SR));
		}
		if (bHelmShip && !ShipB->IsThirdPerson())
		{
			// (Edward) VISUALE AGGANCIATA: gli occhi stanno al posto di guida della nave, questo fotogramma (non dove
			// stava il corpo prima che la nave si muovesse); con ALT si guarda in giro ma da qui
			if (!bTickAfterShip) { AddTickPrerequisiteActor(ShipB); bTickAfterShip = true; }
			FVector PilotEye;
			if (ShipB->GetPilotEye(PilotEye))
			{
				const FQuat SQ = FRotationMatrix::MakeFromXZ(ShipB->GetShipForward(), ShipB->GetShipQuat().GetUpVector()).ToQuat();
				const FVector G = HeadPush(Dt, ShipB->GetShipVelocity(), SQ);
				Camera->SetWorldLocation(PilotEye + (ShipB->GetShipCam() == 0 ? SQ.RotateVector(G) : FVector::ZeroVector));
				Camera->AddLocalRotation(FRotator(G.X * 0.16f, 0.f, -G.Y * 0.22f));   // la testa cede un filo alla spinta
			}
			// (Claude di Manu) le telecamere della nave: sotto e poppa guardano girate rispetto alla prua
			if (bAnchor && ShipB->GetShipCam() > 0) { Camera->SetWorldRotation((Camera->GetComponentQuat() * ShipB->GetShipCamTurn().Quaternion()).Rotator()); }
			static const bool bCamLog = FParse::Param(FCommandLine::Get(), TEXT("EyeVoyageTest"));
			if (bCamLog) { static float CL = 0.f; CL += Dt; if (CL > 2.f) { CL = 0.f; FVector Cab; FRotator Lk; ShipB->GetShipCabin(Cab, Lk); UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: occhi in plancia a %.0f cm dal sedile, corpo girato %.0f gradi dalla prua"), FVector::Dist(Camera->GetComponentLocation(), ShipB->FlyPoint(Cab)), FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw - ShipB->GetShipForward().Rotation().Yaw))); } }
		}
		// (Claude di Simo) LA CABINA STANDARD della navetta: gli occhi del pilota seduto sul sedile (non in piedi sul dorso)
		if (bWingCab)
		{
			const FQuat SQ = WingB->GetRot().Quaternion();
			const FVector G = HeadPush(Dt, WingB->GetVelocity(), SQ);
			Camera->SetWorldLocation(WingB->GetCockpitEye() + SQ.RotateVector(G));
			Camera->AddLocalRotation(FRotator(G.X * 0.16f, 0.f, -G.Y * 0.22f));
		}
		// (Claude di Simo) qui prima si toglieva il "prima la nave, poi io": alzandosi dal timone il giocatore tornava a
		// muoversi PRIMA della nave e in volo/ipervolo nave, ragno e altri sembravano spostarsi di un fotogramma. Resta.
		if ((WingB && !bWingCab) || (bHelmShip && ShipB->IsThirdPerson()))
		{
			const FVector Center = WingB ? WingB->GetActorLocation() : ShipB->GetShipCenter();
			const FVector Dir = bAnchor ? FRotator(ShipRot.Pitch, ShipRot.Yaw, 0.f).Vector() : FRotator(Pitch, Yaw, 0.f).Vector();
			// GAME FEEL: piu' vai forte piu' la camera resta indietro; in virata si inclina; frenando di colpo trema
			const float ShipSpd = WingB ? WingB->GetVelocity().Size() : ShipB->GetShipVelocity().Size();
			// (Claude di Manu) la camera sta attaccata alla nave (prima inseguiva un punto e in ipervelocita' restava centinaia di metri indietro)
			// con due molle: quanto sta indietro (di piu' quando accelera, meno quando frena) e verso dove guarda (gira dopo la nave)
			const float AccNow = bShipCamOn && Dt > 0.f ? (ShipSpd - CamPrevSpd) / Dt : 0.f;
			const float BackTo = 5600.f + FMath::Clamp(ShipSpd * 0.05f, 0.f, 2600.f) + FMath::Clamp(AccNow * 0.16f, -1500.f, 1600.f);
			const FQuat DirQ = Dir.Rotation().Quaternion();
			if (!bShipCamOn) { ShipCamQ = DirQ; ShipCamBack = BackTo; ShipCamBackV = 0.f; }
			EyeMotion::Spring(ShipCamBack, ShipCamBackV, BackTo, 3.2f, Dt);
			ShipCamQ = bAnchor ? FQuat::Slerp(ShipCamQ, DirQ, EyeMotion::Blend(5.5f, Dt)).GetNormalized() : DirQ;
			const FVector CamDir = FRotator(ShipCamQ.Rotator().Pitch, ShipCamQ.Rotator().Yaw, 0.f).Vector();
			const FVector Want = Center - CamDir * ShipCamBack + FVector(0.f, 0.f, 1500.f);
			// (Manu) un salto (viaggio fra i pianeti, giro del bordo) non si insegue: la camera va subito con la nave. Prima
			// restava indietro di decine di km e il gioco credeva di stare su un altro pianeta: si scendeva nel vuoto
			ShipCam = Want;
			if (!bShipCamOn && ViewRoot) { PutAwayView(ViewRoot, true); }   // da fuori niente arma in mano
			if (!bShipCamOn) { CamPrevYaw = Yaw; CamPrevSpd = ShipSpd; CamBank = 0.f; }
			bShipCamOn = true;
			const float YawRate = Dt > 0.f ? FRotator::NormalizeAxis(Yaw - CamPrevYaw) / Dt : 0.f;
			CamPrevYaw = Yaw;
			CamBank = FMath::FInterpTo(CamBank, FMath::Clamp(-YawRate * 0.06f, -14.f, 14.f), Dt, 4.f);
			const float Accel = Dt > 0.f ? (ShipSpd - CamPrevSpd) / Dt : 0.f;
			CamPrevSpd = ShipSpd;
			if (Accel < -9000.f) { Trauma = FMath::Max(Trauma, FMath::Min(0.55f, -Accel / 60000.f)); }
			Camera->SetWorldLocation(ShipCam);
			FRotator CamRot = (Center + Dir * 3000.f - ShipCam).Rotation();
			CamBankShip = FMath::FInterpTo(CamBankShip, bAnchor ? ShipRot.Roll * 0.45f : CamBank, Dt, 5.f);
			CamRot.Roll = CamBankShip + SR;   // agganciata: si inclina con la nave
			CamRot.Pitch += SP;
			CamRot.Yaw += SY;   // la scossa vale anche da fuori
			Camera->SetWorldRotation(CamRot);
		}
		else if (bShipCamOn)
		{
			bShipCamOn = false;
			if (ViewRoot) { PutAwayView(ViewRoot, false); }
		}
		// (Edward) al timone in prima persona: dalla plancia vera, con le mani libere (niente arma davanti)
		const bool bCock = bWingCab || (!WingB && ShipB && ShipB->GetPilot() == this && ShipB->IsCockpitView());   // (Claude di Simo) anche la cabina della navetta
		if (bCock)
		{
			if (!bCockpitCam && ViewRoot) { PutAwayView(ViewRoot, true); }
			bCockpitCam = true;
		}
		else if (bCockpitCam)
		{
			bCockpitCam = false;
			if (ViewRoot && !bShipCamOn) { PutAwayView(ViewRoot, false); }
		}
	}

	// (Claude di Simo) NEI VEICOLI (chi guida e i passeggeri): V, da fuori. Il corpo resta al suo posto, si sposta solo la telecamera.
	// Chi si sporge a sparare torna in prima persona, cosi' mira con la sua arma. (La cannoniera di chi guida fa da se')
	{
		const AEyeVehicle* RideV = Driving.IsValid() ? Driving.Get() : PassengerOf.Get();
		const bool bChase = RideV && !bDead && RideV->IsThirdView() && !(Driving.IsValid() && RideV->IsGunship()) && (Driving.IsValid() || IsTankGunner() || !(In.bAim || In.bFire));
		const bool bBow = !bChase && RideV && !bDead && Driving.IsValid() && RideV->IsBoat();   // la barca da dentro: davanti al parabrezza, niente copre il mare
		if (bChase || bBow) { SetSeatCam(true, bBow ? RideV->BowEye() : RideV->ChaseEye(GetView()), true, GetView()); bRideCam = true; }
		else if (bRideCam) { bRideCam = false; SetSeatCam(false); }
	}
	// (Claude di Simo) LA CABINA del gigante (nella testa) o della corazzata (vista da fuori): niente arma davanti
	if (bSeatCam)
	{
		if (bSeatCamExternal) { Camera->SetWorldLocationAndRotation(SeatCamAt, SeatCamRot); }
		else { Camera->SetWorldLocation(SeatCamAt); }
		if (!bSeatCamHid && ViewRoot) { PutAwayView(ViewRoot, true); }
		bSeatCamHid = true;
	}
	else if (bSeatCamHid)
	{
		bSeatCamHid = false;
		if (ViewRoot && !bShipCamOn && !bCockpitCam) { PutAwayView(ViewRoot, false); }
	}

	// (Manu) LA TERZA PERSONA: la telecamera dietro la spalla destra, non dentro i muri; l'arma in prima persona sparisce
	// (rimpicciolita: cosi' non si toccano i pezzi nascosti delle mani) e si vede il corpo intero (UpdateSelfBody)
	const bool bThird = bThirdPerson && !bRiding && !Driving.IsValid() && !PassengerOf.IsValid() && !bSeatCam && !bShipCamOn && !bCockpitCam && !bDead;
	if (bThird)
	{
		const FVector Eye = GetActorLocation() + FVector(0.f, 0.f, EyeHeight);
		const FVector Dir = FRotator(Pitch, Yaw, 0.f).Vector();
		const FVector Rt = FRotationMatrix(FRotator(0.f, Yaw, 0.f)).GetUnitAxis(EAxis::Y);
		const FVector Pivot = Eye + Rt * 45.f + FVector(0.f, 0.f, 15.f);
		FVector Want = Pivot - Dir * 320.f;
		if (AEyeVoxelWorld* CW = AEyeVoxelWorld::Get(this))
		{
			FIntVector Vx; FVector Hit, N; float D = 0.f;
			const FVector To = Want - Pivot;
			if (CW->Raycast(Pivot, To.GetSafeNormal(), To.Size(), Vx, Hit, N, D)) { Want = Pivot + To.GetSafeNormal() * FMath::Max(20.f, D - 25.f); }
		}
		ThirdCam = bThirdShown ? FMath::VInterpTo(ThirdCam, Want, Dt, 18.f) : Want;
		Camera->SetWorldLocation(ThirdCam);
		if (ViewRoot && !bThirdShown) { ViewRoot->SetRelativeScale3D(FVector(0.001f)); }
		bThirdShown = true;
	}
	else if (bThirdShown)
	{
		bThirdShown = false;
		if (bRigOut) { SetRigOut(false); }
		if (ViewRoot) { ViewRoot->SetRelativeScale3D(FVector(1.f)); }
	}

	if (bPhotoMode && ViewRoot) { ViewRoot->SetRelativeScale3D(FVector(0.001f)); }   // (Claude di Simo) modalita' foto: mai l'arma sospesa

	const float BaseFov = SEyeMenu::GetFov();   // (Claude di Simo) il campo visivo delle OPZIONI (prima 95)
	float TargetFov = BaseFov;
	if (bSprinting) { TargetFov = BaseFov + 8.f; }
	if (bSliding) { TargetFov = BaseFov + 13.f; }
	TargetFov = FMath::Lerp(TargetFov, Guns[Current].bScope ? 22.f : (Guns[Current].bRite && EyeFactionShot::Get(Faction, Current, KitKind()) && EyeFactionShot::Get(Faction, Current, KitKind())->Zoom > 0.f ? EyeFactionShot::Get(Faction, Current, KitKind())->Zoom : 72.f), AimAlpha);
	TargetFov *= FEyeClassWork::Zoom(this);   // la carica dell'abilita'
	// GAME FEEL: sulla nave la vista si allarga con la velocita' e nel salto oltre la luce;
	// IPERVELOCITA': ancora di piu' (pilota e chi e' a bordo)
	if (const AEyeTerraBase* HB = AEyeTerraBase::Get(this); HB && HB->IsFlying())
	{
		// (Edward) solo chi guida: chi cammina dentro vede la nave ferma intorno a se', senza deformazioni
		if (bRiding) { TargetFov += HB->GetFovKick() * 0.5f; }
	}
	// (Claude di Simo) in cabina la vista e' piu' larga: si vede il cruscotto e tutto il cielo davanti
	if (bCockpitCam) { TargetFov = FMath::Max(TargetFov, 104.f); }
	// il cannocchiale del cassero: zoom forte
	TargetFov = FMath::Lerp(TargetFov, 14.f, Spyglass);
	TargetFov = EyeStory::Lens(TargetFov);   // (Claude di Manu) i dialoghi della campagna: l'obiettivo si stringe sul viso
	Fov = FMath::FInterpTo(Fov, TargetFov, Dt, 9.f);
	Camera->SetFieldOfView(Fov - FeelPunch);   // la vista si stringe sul colpo (HitFeel)
	// le armi hanno un campo visivo loro: non si deformano correndo, si avvicinano mirando
	Camera->SetFirstPersonFieldOfView(GunFov);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
	}
	UpdateCabinHands();
	if (bDebugCam) { Camera->SetWorldLocationAndRotation(DebugCamAt, DebugCamLook); }
	UpdateSelfBody(Dt);
}

FVector AEyeSurvivor::HeadPush(float Dt, const FVector& ShipVel, const FQuat& ShipQ)
{
	// (Claude di Manu) la testa del pilota: indietro quando si parte, avanti quando si frena, verso l'esterno in virata, giu' quando si tira su
	const FVector Acc = Dt > 0.f ? ShipQ.UnrotateVector(ShipVel - HeadVel) / Dt : FVector::ZeroVector;
	HeadVel = ShipVel;
	const FVector Want(FMath::Clamp(-Acc.X * 0.0011, -9.0, 9.0), FMath::Clamp(-Acc.Y * 0.0011, -8.0, 8.0), FMath::Clamp(-Acc.Z * 0.0008, -5.0, 5.0));
	for (int32 a = 0; a < 3; ++a)
	{
		float P = HeadG[a], V = HeadGV[a];
		EyeMotion::Spring(P, V, Want[a], 6.f, Dt);
		HeadG[a] = P; HeadGV[a] = V;
	}
	return HeadG;
}

void AEyeSurvivor::PhotoBegin()
{
	bPhotoMode = true;
	bPhotoHide = false;
	PhotoViewWas = bThirdPerson ? 1 : 0;
	bThirdPerson = true;
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->GetPilot() == this) { if (B->IsThirdPerson()) { PhotoViewWas |= 2; } B->DebugSetThirdPerson(true); }
	else { PhotoViewWas |= 2; }
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(this)) { if (WS->WantsCockpitView()) { PhotoViewWas |= 4; } WS->SetCockpitView(false); }
}

void AEyeSurvivor::PhotoEnd()
{
	bPhotoMode = false;
	bPhotoHide = false;
	bThirdPerson = (PhotoViewWas & 1) != 0;
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->GetPilot() == this && !(PhotoViewWas & 2)) { B->DebugSetThirdPerson(false); }
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(this); WS && (PhotoViewWas & 4)) { WS->SetCockpitView(true); }
	if (ViewRoot && !bThirdPerson) { ViewRoot->SetRelativeScale3D(FVector(1.f)); }
}

void AEyeSurvivor::MenuBody(float Dt)
{
	bThirdShown = true;
	if (ViewRoot) { ViewRoot->SetRelativeScale3D(FVector(0.001f)); }
	const UWorld* Wd = GetWorld();
	if (Wd && Wd->IsPaused()) { UpdateSelfBody(Dt); }   // in rete il mondo va avanti e lo fa gia' lui
}

void AEyeSurvivor::PhotoHideMe(bool bHide)
{
	bPhotoHide = bHide;
	UpdateSelfBody(0.f);   // anche col mondo fermo
}

void AEyeSurvivor::UpdateSelfBody(float Dt)
{
	// (Claude di Simo) IL TUO CORPO DA FUORI: con la vista da dietro la nave si vede il pilota seduto nella cabina,
	// col vestito, la classe e il visore (come lo vedono gli altri giocatori). In prima persona non c'e'.
	if (bRemote) { return; }
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	AEyeWingShip* WS = bRiding ? AEyeWingShip::PilotedBy(this) : nullptr;
	const bool bHelm = B && B->IsFlying() && B->GetPilot() == this;
	const AEyeVehicle* RideV = Driving.IsValid() ? Driving.Get() : PassengerOf.Get();
	const bool bRideBody = (bRideCam || GEyeSeatTest) && RideV && !bDead && RideV->ShowsRiders();   // (Claude di Simo) seduto sul veicolo
	const bool bShow = ((bShipCamOn && (bHelm || WS) && !bDead) || bThirdShown || bRideBody) && !bPhotoHide;
	// (Claude di Manu) in prima persona il corpo intero c'e' lo stesso, ma si vede solo la sua OMBRA (gli anelli e le ali dei
	// Fedeli, il ragno, l'armatura rossa): prima la faceva un manichino di palle e cilindri uguale per tutti
	const bool bShadow = !bShow && !bPhotoHide && !bDead && !bRiding && !Driving.IsValid() && bWorldReady && !bCockpitCam && !bSeatCam && !bHelm;
	if (!bShow && !bShadow)
	{
		if (bRigOut) { SetRigOut(false); }
		if (SelfBodyRoot && SelfBodyRoot->IsVisible()) { SelfBodyRoot->SetVisibility(false, true); }
		return;
	}
	if (!SelfBodyRoot)
	{
		SelfBodyRoot = NewObject<USceneComponent>(this);
		SelfBodyRoot->SetupAttachment(RootComponent);
		SelfBodyRoot->SetUsingAbsoluteLocation(true);
		SelfBodyRoot->SetUsingAbsoluteRotation(true);
		SelfBodyRoot->RegisterComponent();
		AddInstanceComponent(SelfBodyRoot);
	}
	const int32 Look = Faction | (Outfit << 8) | (EyeMarks::Pack(GetKind(), Mark) << 24);
	if (!bSelfBodyBuilt || Look != SelfBodyLook || Style != SelfBodyStyle)
	{
		Avatar.Destroy();
		Avatar.Build(this, SelfBodyRoot, Faction, Outfit, EyeMarks::Pack(GetKind(), Mark), Style);
		SelfBodyStyle = Style;
		bSelfBodyBuilt = true;
		SelfBodyLook = Look;
	}
	if (!SelfBodyRoot->IsVisible()) { SelfBodyRoot->SetVisibility(true, true); }
	{
		TArray<USceneComponent*> Kids;
		SelfBodyRoot->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids)
		{
			UPrimitiveComponent* Pm = Cast<UPrimitiveComponent>(K);
			if (!Pm) { continue; }
			// i pezzi spenti (le armi non in mano) non devono fare ombra neanche loro
			const bool bCast = bShadow && Pm->IsVisible() && !Pm->bHiddenInGame;
			// (Claude di Manu) guardando in basso vedi il tuo corpo vero: petto, fianchi, gambe e piedi
			const bool bNoSee = bShadow && !Avatar.OwnerSees(Pm);
			if (Pm->bOwnerNoSee != bNoSee) { Pm->SetOwnerNoSee(bNoSee); }
			if (Pm->bCastHiddenShadow != bCast) { Pm->bCastHiddenShadow = bCast; Pm->MarkRenderStateDirty(); }
		}
	}
	FVector F = GetActorLocation();
	FQuat Q = GetActorQuat();
	FEyeAvatarIn A;
	A.Gun = BodyGun(); A.bNoGun = NoGuns();
	if (bRideBody)
	{
		// seduto al volante (o al posto del passeggero), come lo vedono gli altri
		Q = FRotator(0.f, Driving.IsValid() ? RideV->GetActorRotation().Yaw : Yaw, 0.f).Quaternion();
		A.Pitch = Pitch;
		A.Lost = LostLimbs; A.Bare = BareParts;
		A.bDriving = Driving.IsValid() || IsTankGunner();
		A.bSeated = !A.bDriving;
		SitOn(RideV, Driving.IsValid() ? 0 : FMath::Max(1, PassengerSeat), Faction, Yaw, !A.bDriving && AimAlpha > 0.5f, F, Q, A);
	}
	else if (bThirdShown || bShadow)
	{
		// (Manu) in terza persona: in piedi dove sei, girato dove guardi, cammina e mira come lo vede l'amico
		Q = ShipTiltAt(this,F)*FRotator(0.f, Yaw, 0.f).Quaternion();
		A.Pitch = Pitch;
		A.Speed = FVector(Vel.X, Vel.Y, 0.f).Size();
		A.bHidden = bSwarm || FEyeClassWork::Unseen(this);
		FEyeClassWork::CastOf(this, A.Cast, A.CastT);
		A.bAir = !MoveState.bGround;
		A.Lost = LostLimbs; A.Bare = BareParts; A.Health = FMath::Clamp(Health / 100.f, 0.f, 1.f);
		A.LocalVelocity = Q.UnrotateVector(Vel);
		A.Flags = AimAlpha > 0.5f ? EyePoseFlags::Aim : 0;
		if (bCrouched || bSliding) { A.Flags |= EyePoseFlags::Crouch; }
		if (ReloadTimer > 0.f) { A.Flags |= EyePoseFlags::Reload; }
		if (bSprinting) { A.Flags |= EyePoseFlags::Sprint; }
		if (bInWater) { A.Flags |= EyePoseFlags::Swim; }
		A.bSliding = bSliding;
		A.KickPhase = EyeMotion::Unit(1.f-KickTime/0.55f);
		A.ThrowPhase = EyeMotion::Unit(1.f-GrenadeAnim/0.5f);
		// (Astra) salto, atterraggio e il ragno sul muro
		A.Vertical = Vel.Z;
		A.TravelYaw = FRotator::NormalizeAxis(Vel.Rotation().Yaw-Yaw);
		A.bWall = Faction == EyeFaction::Fnord && FactionMove == 3;
		A.WallYaw = SurfaceYaw;
		A.Reach = SurfaceReach;
		if (bShadow)
		{
			// gli occhi stanno davanti al petto: piu' guardi in giu', piu' il corpo resta indietro (come quando abbassi la testa)
			A.OwnEye = Camera ? float(Camera->GetRelativeLocation().Z) : EyeHeight;
			F -= Q.GetForwardVector() * FMath::Lerp(Faction == EyeFaction::Fnord ? 62.f : 14.f, Faction == EyeFaction::Fnord ? 74.f : 29.f, FMath::SmoothStep(12.f, 80.f, -Pitch));   // (Claude di Simo) la cacciatrice ha il collo 44 cm avanti: piu' indietro, o il petto copre la vista
		}
	}
	else
	{
		if (WS) { WS->GetSeat(F, Q); }
		else if (B) { B->GetSeat(F, Q); }
		A.Pitch = 0.f;
		A.bDriving = true;
		A.bPilot = true;
	}
	// Follow the cockpit component even when the ship ticks after the pawn.
    AActor* Carrier=WS ? static_cast<AActor*>(WS) : static_cast<AActor*>(B);
    USceneComponent* SeatFrame=nullptr;
    if (A.bPilot && Carrier)
    {
        TInlineComponentArray<USceneComponent*> Nodes(Carrier);
        for (auto* Node:Nodes)
        {
            if (Node->ComponentHasTag(TEXT("EyeSeatFrame"))) { SeatFrame=Node; break; }
        }
    }
    if (SeatFrame)
    {
        if (SelfBodyRoot->GetAttachParent()!=SeatFrame)
        {
            SelfBodyRoot->SetAbsolute(false,false,false);
            SelfBodyRoot->AttachToComponent(SeatFrame,FAttachmentTransformRules::SnapToTargetIncludingScale);
        }
    }
    else
    {
        if (SelfBodyRoot->GetAttachParent()!=RootComponent.Get())
        {
            SelfBodyRoot->SetAbsolute(true,true,false);
            SelfBodyRoot->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);
        }
        SelfBodyRoot->SetWorldLocationAndRotation(F,Q);
    }
	// (Claude di Manu) IL CORPO UNICO: visto da fuori colpisco con le stesse braccia che vedo coi miei occhi
	{
		const bool bRig = bThirdShown && !bRideBody && !A.bWall && !A.bPilot && ViewRoot && !bPowerHand && RigBusy();
		if (bRig != bRigOut) { SetRigOut(bRig); }
		A.bRig = bRig;
		const bool bMine = bRig || bShadow;
		A.bRigLegs = bMine && Faction == EyeFaction::Fnord && Extra[0] && Extra[0]->IsVisible();
		A.bRigPalps = bMine && Faction == EyeFaction::Fnord && Extra[4] && Extra[4]->IsVisible();
	}
	Avatar.Tick(Dt, A);
	if (bRigOut) { PlaceRig(Q, Dt); }
	Avatar.SetHoles(Holes, FTransform(FRotator(0.f, Yaw, 0.f), GetActorLocation()));
}

// ----------------------------------------------------------------------
// Armi
// ----------------------------------------------------------------------
void AEyeSurvivor::SwitchTo(int32 Index)
{
	if (Index == Current || Index < 0 || Index >= NumGuns || SwitchTimer > 0.f)
	{
		return;
	}
	if (!Guns[Index].bOwned)
	{
		if (KitKind() <= 0) { ShowMessage(TEXT("NON CE L'HAI: SI COMPRA DALL'ARMAIOLO"), 1.5f); }
		return;
	}
	// (la vecchia si nasconde in RefreshViewModel)
	Current = Index;
	RefreshViewModel();
	SwitchTimer = 0.35f;
	ReloadTimer = 0.f;
	PumpTimer = 0.f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("weapon_switch"), 0.5f); }
}

void AEyeSurvivor::StartReload()
{
	FEyeGun& G = Guns[Current];
	if (G.bMelee || ReloadTimer > 0.f || G.Ammo >= G.Mag || G.Reserve <= 0)
	{
		return;
	}
	ReloadTimer = G.bShellByShell ? 0.25f + G.ReloadTime : G.ReloadTime;
	ShellTimer = G.bShellByShell ? 0.25f + G.ReloadTime : 0.f;
	ReloadPhaseDuration = ReloadTimer;
	if (!G.bShellByShell)
	{
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(EyeGunFeel::ReloadSound(EyeGunFeel::ReloadFor(G.Looks(), G.Body)), 0.7f); }
	}
}

int32 AEyeSurvivor::StrikeRay(const FVector& Eye, const FVector& Dir, float Range, const FEyeGun& G, bool bHitBlocks, const TArray<AActor*>& Skip, FVector& End, FVector& VNormal, bool& bAnyKill, AActor*& OutWho)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EyeShot), false, this);
	Params.AddIgnoredActors(Skip);
	const uint8 BlowHit = EyeImpact::Now().Hit;
	bool bAnyHit = false;
	FIntVector V;
	FVector VHit = FVector::ZeroVector;
	VNormal = FVector::UpVector;
	float VDist = Range;
	const bool bVox = W && W->Raycast(Eye, Dir, Range, V, VHit, VNormal, VDist);
	FHitResult Hit;
	const bool bPawn = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Dir * (bVox ? VDist : Range), ECC_Visibility, Params);
	End = Eye + Dir * Range;
	// gli schermi giganti si rompono a colpi (se non c'e' niente davanti)
	float ScreenDist = 0.f;
	AEyeTerraPlaces* Places = AEyeTerraPlaces::Get(this);
	FVector PirateHit;
	AEyeSpacePirateShip* PirateShip = AEyeSpacePirateShip::RayHull(this, Eye, Dir, bPawn ? Hit.Distance : (bVox ? VDist : Range), PirateHit);   // (Edward) lo scafo pirata
	// (Edward) le navi del cielo (caccia, corazzate, navi da sbarco) a blocchi: il colpo arriva fino a 1,5 km se
	// davanti non c'e' niente
	FVector SkyHit;
	AEyeSkyWar* Sky = PirateShip ? nullptr : AEyeSkyWar::Get(this);
	const bool bSkyHit = Sky && Sky->RayHit(Eye, Dir, bPawn ? Hit.Distance : (bVox ? VDist : (Range >= 30000.f ? 150000.f : Range)), SkyHit);
	// (Manu) LE CASERME della guerra: le tue non le colpisci (prima della folla: chi sta dietro il muro e' al riparo)
	FVector BarrHit = FVector::ZeroVector;
	int32 BarrPoint = -1;
	AEyeWar* BarrWar = (PirateShip || bSkyHit) ? nullptr : AEyeWar::Get(this);
	const bool bBarrHit = BarrWar && BarrWar->RayBarracks(Eye, Dir, bPawn ? Hit.Distance : (bVox ? VDist : Range), BarrHit, BarrPoint, (int32)GetFaction());
	// (Manu) LA GUERRA GALATTICA: i soldati della folla (i tuoi non li colpisci)
	FVector HordeHit = FVector::ZeroVector;
	int32 HordeId = -1;
	const bool bHordeHit = !PirateShip && !bSkyHit && AEyeHorde::RayHit(this, Eye, Dir, bBarrHit ? FVector::Dist(Eye, BarrHit) : (bPawn ? Hit.Distance : (bVox ? VDist : Range)), HordeHit, HordeId, GetFaction());
	// (Claude di Simo) i veicoli (carri, jeep, auto): prima i colpi li attraversavano
	float VehDist = 0.f;
	const AActor* MyRide = PassengerOf.IsValid() ? (const AActor*)PassengerOf.Get() : (const AActor*)GetDriving();
	AEyeVehicle* HitVeh = (PirateShip || bSkyHit || bHordeHit) ? nullptr : AEyeVehicle::RayHit(this, Eye, Dir, bBarrHit ? FVector::Dist(Eye, BarrHit) : (bPawn ? Hit.Distance : (bVox ? VDist : Range)), VehDist, MyRide);
	// (Claude di Manu) I PEZZI DELLA NAVE-CASA (occhio, ali, anelli, zampe, motori, navetta): li prendi se sono piu' vicini
	float LookD = bPawn ? Hit.Distance : (bVox ? VDist : Range);
	if (PirateShip) { LookD = FMath::Min(LookD, (float)FVector::Dist(Eye, PirateHit)); }
	if (bSkyHit) { LookD = FMath::Min(LookD, (float)FVector::Dist(Eye, SkyHit)); }
	if (bHordeHit) { LookD = FMath::Min(LookD, (float)FVector::Dist(Eye, HordeHit)); }
	if (bBarrHit) { LookD = FMath::Min(LookD, (float)FVector::Dist(Eye, BarrHit)); }
	if (HitVeh) { LookD = FMath::Min(LookD, VehDist); }
	AEyeTerraBase* LookB = AEyeTerraBase::Get(this);
	const int32 LookIdx = LookB ? LookB->RayLook(Eye, Dir, LookD, LookD) : -1;
	if (BlowHit == EyeImpact::Buckshot) { EyeImpact::Now().Force *= FMath::Lerp(1.2f, 0.55f, FMath::Clamp(LookD / 3500.f, 0.f, 1.f)); }   // da vicino i pallettoni sbalzano davvero
	if (LookIdx >= 0)
	{
		End = Eye + Dir * LookD;
		if (G.Explode <= 0.f) { LookB->HitLook(LookIdx, G.Damage, End); }   // i razzi: li prende Detonate qui sotto
		bAnyHit = true;
	}
	else if (PirateShip)
	{
		End = PirateHit;
		if (G.Explode <= 0.f) { PirateShip->TakeHit(PirateHit, G.Damage, 0.f, this); }   // i razzi: li prende Detonate qui sotto
		bAnyHit = true;
	}
	else if (bSkyHit)
	{
		End = SkyHit;
		// (Claude di Manu) il danno e' quello dell'arma, un cubo alla volta; il razzo sull'incrociatore lo conta Detonate qui sotto
		if (G.Explode <= 0.f) { Sky->TakeShot(SkyHit, false, G.Damage); }
		else if (Sky->FindCapitalNear(SkyHit, 1500.f) < 0) { Sky->TakeShot(SkyHit, true, G.Explode); }
		bAnyHit = true;
	}
	else if (bHordeHit)
	{
		End = HordeHit;
		if (G.Explode <= 0.f) { AEyeHorde::HitUnit(this, HordeId, G.Damage, HordeHit, this); }   // i razzi: li prende Detonate qui sotto
		bAnyHit = true;
	}
	else if (HitVeh == nullptr && bBarrHit)
	{
		End = BarrHit;
		if (G.Explode <= 0.f) { AEyeWar::HitBarracks(this, BarrPoint, G.Damage, BarrHit, (int32)GetFaction()); }   // i razzi: Detonate (AEyeHorde::Blast)
		bAnyHit = true;
	}
	else if (HitVeh)
	{
		End = Eye + Dir * VehDist;
		if (G.Explode <= 0.f)
		{
			FHitResult VH;
			VH.ImpactPoint = End;
			VH.Location = End;
			FPointDamageEvent VEv(G.Damage, VH, Dir, nullptr);
			HitVeh->TakeDamage(G.Damage, VEv, GetController(), this);
		}
		bAnyHit = true;
	}
	else if (Places && Places->HitScreens(Eye, Dir, bPawn ? Hit.Distance : (bVox ? VDist : Range), ScreenDist))
	{
		End = Eye + Dir * ScreenDist;
		bAnyHit = true;
	}
	else if (bPawn && Hit.GetActor())
	{
		End = Hit.ImpactPoint;
		FPointDamageEvent Ev(G.Damage, Hit, Dir, nullptr);
		AActor* Target = Hit.GetActor();
		OutWho = Target;
		AEyeTerraEnemy* HitEnemy = Cast<AEyeTerraEnemy>(Target);
		const bool bWasDead = HitEnemy && HitEnemy->IsDead();
		Target->TakeDamage(G.Damage, Ev, GetController(), this);
		bAnyHit = true;
		if (HitEnemy && !bWasDead && HitEnemy->IsDead()) { bAnyKill = true; }
	}
	else if (bVox)
	{
		End = VHit;
		const uint8 Before = W->GetVoxel(V);
		const bool bBroke = (bHitBlocks || IsCrate(Before)) && W->HitVoxel(V, FMath::Max(1, G.BlockDamage), VHit, VNormal);
		if (bBroke) { FEyeClassWork::Broke(this); }   // (Claude di Simo) il rattoppo del Fonditore
		if (bBroke && IsCrate(Before))
		{
			LootCrate(V, Before, true);   // cassa sfondata a colpi: la roba cade per terra
		}
	}
	if (!bAnyHit) { return bVox ? 1 : 0; }
	if (LookIdx >= 0 || PirateShip || bSkyHit || HitVeh) { return 3; }
	return bHordeHit ? 2 : (bBarrHit ? 4 : (ScreenDist > 0.f && OutWho == nullptr ? 4 : 2));
}

void AEyeSurvivor::Fire()
{
	FEyeGun& G = Guns[Current];
	if (FParse::Param(FCommandLine::Get(), TEXT("EyeShootTest"))) { UE_LOG(LogTemp, Display, TEXT("EyeShootTest: SPARATO con %s"), *G.Name); }
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	if (IsRobot() && (LostLimbs & EyeLimb::ArmR))
	{
		// (Claude di Simo) il robot ha le armi nel braccio destro: perso quello restano i calci
		ShowMessage(TEXT("BRACCIO DELLE ARMI PERSO"), 1.2f);
		bNoFinish = true; DoKick(); bNoFinish = false; FireCooldown = 0.5f;
		return;
	}
	if (G.bMelee)
	{
		if (NoGuns()) { bNoFinish = true; DoKick(); bNoFinish = false; FireCooldown = 0.05f; }   // (Claude di Simo) le falci degli Fnord, le mani dei Fedeli
		else { Swing(); }
		return;
	}
	if (G.Ammo <= 0)
	{
		if (Sfx) { Sfx->Play2D(TEXT("empty"), 0.6f); }
		FireCooldown = 0.25f;
		StartReload();
		return;
	}
	EyePad::Buzz(G.Rate < 3.f ? 0.75f : 0.3f, G.Rate < 3.f ? 0.16f : 0.06f);
	const bool bLeftGun = bDualGuns && DualRoot && !(DualShot & 1);   // (Claude di Manu) destra, sinistra, destra...
	if (!bLeftGun) { --G.Ammo; }   // due armi, due caricatori
	// (Claude di Simo) IL CARATTERE DELL'ARMA (Terra/EyeGunFeel)
	const EyeGunFeel::FFeel& Feel = EyeGunFeel::Get(G.Looks(), G.Body);
	GunStreak = FireCooldown < -0.28f ? 0 : GunStreak + 1;
	const FVector2D Climb = EyeGunFeel::Path(Feel.Path, GunStreak);
	EyeLiveFront::Shot(this);
	if (bThirdShown) { Avatar.Shot(Current); }
	ReloadTimer = 0.f;
	FireCooldown = (bDualGuns ? 0.5f : 1.f) / G.Rate;
	if (IsRobot() && G.bRite && G.Rate > 15.f) { FireCooldown /= FMath::Lerp(0.3f, 1.f, FMath::Clamp(GunStreak / 12.f, 0.f, 1.f)); }   // LA ROTANTE deve prendere giri
	FEyeTrip::Fired(this);
	FEyeClassWork::Fired(this);   // (Claude di Simo) il Cantore: a tempo?
	++DualShot;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector Eye = Camera->GetComponentLocation();
	const FVector Fwd = Camera->GetForwardVector();
	FVector Muzzle = GunToView(G.Muzzle->GetComponentLocation());
	if (bLeftGun)
	{
		// un colpo su due parte dalla seconda arma, a sinistra
		const FVector Local = G.Model->GetComponentTransform().InverseTransformPosition(G.Muzzle->GetComponentLocation());
		Muzzle = GunToView(DualRoot->GetComponentTransform().TransformPosition(Local));
	}
	const bool bMoving = FVector(Vel.X, Vel.Y, 0).Size() > 200.f || !MoveState.bGround;
	const TArray<AActor*> NoSkip;
	const EyeFactionShot::FAttack* Rite = G.bRite ? EyeFactionShot::Get(Faction, Current, KitKind()) : nullptr;   // (Claude di Simo) sputi, magie e le armi nel braccio dei robot
	if (Rite && IsRobot() && Rite->Act == EyeFactionShot::Hammer) { G.Ammo = G.Mag; }   // il maglio non si scarica
	if (Rite && IsRobot() && Rite->Act == EyeFactionShot::Hammer) { HammerT = 0.f; }
	if (Rite) { RiteHand = IsRobot() || !RiteHand; Muzzle = RiteMuzzle(); RiteKick[RiteHand ? 1 : 0] = 1.f; }
	const uint8 ShotKind = Rite ? Rite->Kind : EyeShotFx::KindFor(G.Arsenal, Current);   // (Claude di Simo) che colpo spara
	const float SpreadDeg = G.Spread * CurrentSpread * (bMoving ? 1.5f : 1.f) * (G.Pellets > 1 ? 1.f : FMath::Lerp(1.f, 0.25f, AimAlpha)) * (bDualGuns ? 2.2f : 1.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EyeShot), false, this);
	const uint8 BlowHit = Rite ? (KitKind() > 0 ? EyeFactionShot::ArmBlow(Rite->Act) : (uint8)(Faction == 1 ? EyeImpact::Holy : EyeImpact::Acid)) : EyeImpact::HitFor(G.Arsenal, Current);   // (Claude di Simo) cosa fa a chi lo prende (Terra/EyeImpact)
	const float BlowForce = EyeImpact::ForceFor(G.Damage, G.Pellets);
	bool bAnyHit = false, bAnyKill = false;
	TArray<FVector> NetEnds;   // RETE: dove sono finiti i colpi, per gli altri
	for (int32 p = 0; p < G.Pellets; ++p)
	{
		const FVector Dir = FMath::VRandCone(Fwd, FMath::DegreesToRadians(SpreadDeg));
		EyeImpact::FScope Blow(BlowHit, BlowForce, Dir);
		const float Range = 30000.f;
		if (G.bRite) { CastPellet(G, Muzzle, Eye, Dir, p, NetEnds, bAnyHit, bAnyKill); continue; }
		FVector End, VNormal;
		AActor* Who = nullptr;
		if (StrikeRay(Eye, Dir, Range, G, true, NoSkip, End, VNormal, bAnyKill, Who) >= 2) { bAnyHit = true; }
		// (Claude di Simo) il colpo di QUESTA arma: fulmini, fiamme, plasma, acido... (Terra/EyeShotFx)
		if (FX)
		{
			EyeShotFx::Trail(FX, ShotKind, Muzzle, End, G.Tracer, p, G.Pellets, 1.f / FMath::Max(G.Rate, 0.1f));
			if (!End.Equals(Eye + Dir * Range, 1.f)) { EyeShotFx::Impact(FX, ShotKind, End, -Dir, G.Tracer, p, G.Pellets); }
		}
		EyePlanetRules::OnShot(W, Muzzle, End, BlowHit);   // (Claude di Simo) il gas di Velo, le piante che prendono fuoco
		if (p % 2 == 0 || G.Pellets == 1) { NetEnds.Add(End); }
		// il razzo: esplode dove arriva (blocchi, nemici, tutto intorno)
		if (G.Explode > 0.f && W)
		{
			W->Detonate(End - Dir * 30.f, G.Explode, G.Damage, this);
		}
	}
	SendShot(Rite ? (KitKind() > 0 ? EyeFactionShot::NetArm : EyeFactionShot::NetFor(Faction)) : (uint8)Current, Muzzle, NetEnds);
	if (bAnyHit)
	{
		HitMarker = 0.18f;
		bHitMarkerKill = bAnyKill;
		HitFeel(BlowHit, G.Damage * FMath::Max(G.Pellets, 1), bAnyKill ? 2 : 0);
		if (bAnyKill && Sfx) { if (const TCHAR* Smack = EyeImpact::Style(BlowHit).Sound) { Sfx->Play2D(Smack, 0.45f); } }
		if (bAnyKill) { DiaryAdd(TEXT("Diario.Uccisioni")); AddPowerEnergy(10.f); }   // un attimo fermo sull'uccisione
	}

	// Vampata, luce, fumo, bossolo
	if (FX)
	{
		EyeShotFx::Muzzle(FX, ShotKind, Muzzle, Fwd, G.Tracer, FMath::Clamp(G.Damage * FMath::Max(G.Pellets, 1) / 160.f, 0.05f, 1.f), G.Pellets);
		if (!G.bPump && !G.bShellByShell && EyeShotFx::HasCasing(ShotKind))
		{
			const FVector R = Camera->GetRightVector();
			const float Sd = bLeftGun ? -1.f : 1.f;   // i bossoli escono verso fuori
			FX->Casing(Muzzle - Fwd * 30.f + R * 3.f * Sd, R * Sd * FMath::FRandRange(220.f, 320.f) + FVector(0, 0, 250.f) + Vel, false);
		}
	}
	MuzzleLight->SetWorldLocation(Muzzle + Fwd * 20.f);
	MuzzleLight->SetLightColor(EyeShotFx::LightColor(ShotKind, G.Tracer));
	MuzzleLight->SetIntensity(ShotKind == EyeShotFx::Bolt || ShotKind == EyeShotFx::Silenced ? 0.f : (G.Pellets > 1 ? 120000.f : 70000.f));
	FlashTime = 0.06f;

	// SENSAZIONE DELLE ARMI: quanto "pesa" il colpo (danno totale): le armi grosse scuotono, rimbombano e
	// spingono indietro; quelle leggere sono secche e veloci. La voce e' il suono suo (EyeArsenal::ShotSound)
	const float Weight = FMath::Clamp(G.Damage * FMath::Max(G.Pellets, 1) / 160.f, 0.05f, 1.f);
	if (Sfx)
	{
		Sfx->Play(G.Sound, Eye, 1.f, FMath::FRandRange(0.97f, 1.03f), 20000.f);
		Sfx->PlayFar(TEXT("echo"), Eye + Fwd * 8000.f, 0.15f + 0.25f * Weight, 1.f, 60000.f);
	}

	if (bThirdShown) { Avatar.Shot(Current); }
	KickSide = -KickSide * 0.4f + FMath::FRandRange(-1.f, 1.f);
	if (bLeftGun)
	{
		// (Claude di Manu) rincula solo quella che ha sparato
		DualKick = 0.6f + 0.6f * Weight;
		DualRollV -= (50.f + 90.f * Weight) * Feel.Twist;
	}
	else
	{
		KickYawV += KickSide * (22.f + 46.f * Weight);
		KickRollV += (KickSide * 0.6f + FMath::FRandRange(-0.4f, 0.4f)) * (50.f + 90.f * Weight) * Feel.Twist;
	}
	// la mira sale e va di lato sempre allo stesso modo per quell'arma: si impara. Torna da sola
	const float Buck = FMath::Min(G.Recoil, 9.f) * (1.f - AimAlpha * 0.45f) * 0.6f;
	RecoilPitch = FMath::Min(RecoilPitch + Buck * Feel.Up * float(Climb.Y), 16.f);
	RecoilYaw = FMath::Clamp(RecoilYaw + Buck * Feel.Side * float(Climb.X), -9.f, 9.f);
	// gli ultimi colpi del caricatore suonano vuoti: si sente che sta per finire
	if (Sfx && G.Mag >= 6 && G.Ammo <= FMath::Max(1, G.Mag / 6)) { Sfx->Play2D(TEXT("empty"), 0.32f, 1.25f - 0.25f * float(G.Ammo) / FMath::Max(1, G.Mag / 6)); }
	Yaw += FMath::FRandRange(-0.25f, 0.25f) * G.Recoil * 0.2f;
	CurrentSpread = FMath::Min(CurrentSpread + (G.bAuto ? 0.35f : 0.6f), 3.f);
	Trauma = FMath::Min(0.35f, Trauma + 0.02f + 0.12f * Weight * Feel.Shake);   // (Simo) sparare non fa ballare lo schermo
	// i colpi pesanti a terra ti spingono un poco indietro
	if (Weight > 0.6f && !Driving.IsValid() && !bRiding)
	{
		Vel -= FVector(Fwd.X, Fwd.Y, 0.f).GetSafeNormal() * 160.f * (Weight - 0.5f);
	}
	if (G.bPump)
	{
		PumpTimer = 0.62f;
	}

	// Gli spari si sentono: chi e' vicino viene a vedere (le armi silenziate quasi no)
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (FVector::Dist(It->GetActorLocation(), GetActorLocation()) < (G.bSilent ? 600.f : 7000.f))
		{
			It->Alert(GetActorLocation());
		}
	}
}

void AEyeSurvivor::ThrowGrenade()
{
	if (Grenades <= 0 || GrenadeAnim > 0.f)
	{
		if (Grenades <= 0) { ShowMessage(TEXT("NIENTE GRANATE"), 1.2f); }
		return;
	}
	--Grenades;
	GrenadeAnim = 0.5f;
	LeftArm->SetVisibility(true, true);
	FGrenade G;
	G.Pos = GetEye() + Camera->GetForwardVector() * 50.f - Camera->GetRightVector() * 15.f;
	G.Vel = Camera->GetForwardVector() * 1700.f + FVector(0, 0, 320.f) + Vel * 0.6f;
	G.Fuse = 2.3f;
	G.Mesh = Box(nullptr, G.Pos, FVector(9.f), FLinearColor(0.06f, 0.08f, 0.03f), 0.6f, 0.3f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	G.Mesh->SetAbsolute(true, true, true);
	G.Mesh->SetWorldLocation(G.Pos);
	G.Mesh->SetCastShadow(true);
	Live.Add(G);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("pin"), 0.7f); }
}

void AEyeSurvivor::UpdateGrenades(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = Live.Num() - 1; i >= 0; --i)
	{
		FGrenade& G = Live[i];
		G.Fuse -= Dt;
		const double Pull = EyeTerra::GravityAt(G.Pos.X);
		const int32 Steps = FMath::Clamp(FMath::CeilToInt((G.Vel.Size()+Pull*Dt)*Dt/20.0),1,64);
		const double H = double(Dt)/Steps;
		for (int32 Step=0; Step<Steps; ++Step)
		{
			FVector Next = G.Pos + G.Vel*H;
			Next.Z -= 0.5*Pull*H*H;
			G.Vel.Z -= Pull*H;
			if (!W || !W->IsSolid(AEyeVoxelWorld::ToVoxel(Next))) { G.Pos = Next; continue; }
			const FIntVector A = AEyeVoxelWorld::ToVoxel(G.Pos), B = AEyeVoxelWorld::ToVoxel(Next);
			if (A.Z != B.Z) { G.Vel.Z *= -0.35f; G.Vel.X *= 0.6f; G.Vel.Y *= 0.6f; }
			if (A.X != B.X) { G.Vel.X *= -0.4f; }
			if (A.Y != B.Y) { G.Vel.Y *= -0.4f; }
			if (G.Vel.Size() > 200.f)
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("grenade_bounce"), G.Pos, 0.5f, FMath::FRandRange(0.9f, 1.2f), 2500.f); }
			}
			break;
		}
		G.Mesh->SetWorldLocation(G.Pos);
		if (G.Fuse <= 0.f)
		{
			if (W) { W->Detonate(G.Pos, 260.f, 320.f, this); }
			G.Mesh->DestroyComponent();
			Live.RemoveAt(i);
		}
	}
}

void AEyeSurvivor::MarkHit(bool bKill)
{
	HitMarker = bKill ? 0.45f : 0.25f; bHitMarkerKill = bKill;
	HitFeel(EyeImpact::Now().Hit, 30.f, bKill ? 2 : 0);
}

void AEyeSurvivor::HitFeel(uint8 Blow, float Damage, int32 What)
{
	if (bRemote || bDead || (What == 0 && Damage < 6.f)) { return; }   // il fuoco che cova non suona
	if (What > FeelWhat) { FeelWhat = What; FeelBlow = Blow; }
	FeelDamage = FMath::Max(FeelDamage, Damage);
}

void AEyeSurvivor::UpdateHitFeel(float Dt)
{
	FeelWait -= Dt;
	FeelPunch = FMath::FInterpTo(FeelPunch, 0.f, Dt, 13.f);
	if (FeelWhat < 0 || (FeelWait > 0.f && FeelWhat == 0)) { FeelWhat = FeelWait > 0.f ? -1 : FeelWhat; FeelDamage = 0.f; return; }
	const float W = FMath::Clamp(FeelDamage / 150.f, 0.12f, 1.f);
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		static const TCHAR* const Snd[3] = { TEXT("feel_colpo"), TEXT("feel_arto"), TEXT("feel_morte") };
		// piu' il colpo pesa, piu' il suono e' basso e forte
		S->Play2D(Snd[FeelWhat], FeelWhat == 0 ? FMath::Lerp(0.3f, 0.6f, W) : FeelWhat == 1 ? 0.65f : 0.75f, FMath::Lerp(1.16f, 0.84f, W) * FMath::FRandRange(0.97f, 1.03f));
	}
	const float Hold = (FeelWhat == 2 ? 0.05f : FeelWhat == 1 ? 0.03f : 0.f) + 0.07f * W * W;
	ArmHold = FMath::Max(ArmHold, Hold);
	FeelPunch = FMath::Min(5.f, FeelPunch + (FeelWhat == 2 ? 2.6f : FeelWhat == 1 ? 1.5f : 0.5f) * (0.5f + W));
	if (FeelWhat == 2 || W > 0.6f) { HitStop(Hold); }
	FeelWait = 0.055f;
	FeelWhat = -1; FeelDamage = 0.f;
}

void AEyeSurvivor::UpdateWeapon(float Dt)
{
	UpdateHitFeel(Dt);
	FEyeGun& G = Guns[Current];
	FireCooldown -= Dt;
	SwitchTimer = FMath::Max(0.f, SwitchTimer - Dt);
	HitMarker = FMath::Max(0.f, HitMarker - Dt);
	CurrentSpread = FMath::FInterpTo(CurrentSpread, 1.f, Dt, 4.f);
	bDualGuns = false;   // (Claude di Simo) le due armi dei Fedeli le ha tolte Simo
	AimAlpha = FMath::FInterpTo(AimAlpha, (In.bAim && !bDualGuns && !bSprinting && ReloadTimer <= 0.f && !bDead) ? 1.f : 0.f, Dt, 14.f);
	FlashTime -= Dt;
	if (FlashTime <= 0.f) { MuzzleLight->SetIntensity(0.f); }
	EyeMotion::Spring(Kick,KickVel,0.f,EyeGunFeel::Get(G.Looks(), G.Body).Stiff,Dt);
	Kick = FMath::Clamp(Kick, -0.5f, 1.2f);
	EyeMotion::Spring(DualKick, DualKickV, 0.f, 17.f, Dt); DualKick = FMath::Clamp(DualKick, -0.5f, 1.2f);
	EyeMotion::Spring(DualRoll, DualRollV, 0.f, 11.f, Dt);
	DualAlpha = FMath::FInterpTo(DualAlpha, bDualGuns && !bPowerHand ? 1.f : 0.f, Dt, 9.f);

	UpdateMelee(Dt);   // (Claude di Manu) Terra/EyeMelee.cpp
	if (bDead || ExecTime > 0.f)
	{
		return;
	}
	if (In.SelectWeapon >= 0) { SwitchTo(In.SelectWeapon); }
	if (In.Scroll != 0 && !bBuildMode)
	{
		// la rotella salta le armi che non hai
		int32 N = Current;
		for (int32 k = 0; k < NumGuns; ++k)
		{
			N = (N + In.Scroll + NumGuns) % NumGuns;
			if (Guns[N].bOwned) { break; }
		}
		SwitchTo(N);
	}
	KickKey(In.bKick, In.bKickHeld, Dt); if (ExecTime > 0.f) { return; }   // (Claude di Manu) E, premuto o tenuto
	if (In.bGrenade) { ThrowGrenade(); }
	if (In.bUse)
	{
		if (AEyeTerraEnemy* T = FindExecuteTarget(); T && T->IsDown())
		{
			StartFinisher(T);
			return;
		}
		else
		{
			DoUse();
		}
	}
	if (In.bReload) { StartReload(); }

	// Pompa
	if (PumpTimer > 0.f)
	{
		const float Before = PumpTimer;
		PumpTimer -= Dt;
		if (Before > 0.4f && PumpTimer <= 0.4f)
		{
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("pump"), 0.8f); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
			{
				const FVector R = Camera->GetRightVector();
				FX->Casing(G.Model->GetComponentLocation() + R * 4.f, R * 260.f + FVector(0, 0, 300.f) + Vel, true);
			}
		}
	}

	// Ricarica
	if (ReloadTimer > 0.f)
	{
		ReloadTimer -= Dt;
		if (G.bShellByShell)
		{
			ShellTimer -= Dt;
			if (ShellTimer <= 0.f)
			{
				if (G.Ammo < G.Mag && G.Reserve > 0)
				{
					++G.Ammo;
					--G.Reserve;
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("shell_in"), 0.6f, FMath::FRandRange(0.95f, 1.05f)); }
				}
				if (G.Ammo < G.Mag && G.Reserve > 0)
				{
					ShellTimer = G.ReloadTime;
					ReloadPhaseDuration = ShellTimer;
					ReloadTimer = G.ReloadTime + 0.05f;
				}
				else
				{
					ReloadTimer = 0.f;
					if (G.bPump) { PumpTimer = 0.5f; }
				}
			}
			// sparare interrompe la ricarica
			if (In.bFirePressed && G.Ammo > 0)
			{
				ReloadTimer = 0.f;
			}
		}
		else if (ReloadTimer <= 0.f)
		{
			const int32 Need = G.Mag - G.Ammo;
			const int32 Take = FMath::Min(Need, G.Reserve);
			G.Ammo += Take;
			G.Reserve -= Take;
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(EyeGunFeel::ReadySound(EyeGunFeel::ReloadFor(G.Looks(), G.Body)), 0.7f); }
		}
	}

	const bool bWantFire = (G.bAuto || G.bMelee) ? In.bFire : In.bFirePressed;
	if (bWantFire && !bBuildMode && FireCooldown <= 0.f && PumpTimer <= 0.f && SwitchTimer <= 0.f && ReloadTimer <= 0.f && KickTime <= 0.f && MeleeTime <= 0.f && GrenadeAnim <= 0.f)
	{
		Fire();
	}
	UpdateSwing(Dt);
	if (!G.bMelee && G.Ammo == 0 && G.Reserve > 0 && ReloadTimer <= 0.f && FireCooldown <= -0.3f)
	{
		StartReload();
	}

	// Calcio
	if (KickTime > 0.f)
	{
		KickTime -= Dt;
	}
	if (GrenadeAnim > 0.f)
	{
		GrenadeAnim -= Dt;
		if (GrenadeAnim <= 0.f) { LeftArm->SetVisibility(false, true); }
	}
}

void AEyeSurvivor::UpdateViewModel(float Dt)
{
	if (ArmHold > 0.f) { ArmHold -= Dt; Dt *= 0.05f; }   // (Claude di Simo) l'arma resta piantata un attimo nel colpo
	const FEyeGun& G = Guns[Current];
	FVector Off = FMath::Lerp(G.Hip, G.Ads, AimAlpha);
	// col cannocchiale si guarda DENTRO la lente: il fucile (e le mani) non si disegnano, c'e' solo la vista ingrandita
	UpdatePowerHand(Dt);
	if (G.Model && ViewRoot && ViewRoot->IsVisible() && !bPowerHand && !NoGuns())
	{
		const bool bInScope = G.bScope && AimAlpha > 0.85f;
		if (G.Model->IsVisible() == bInScope) { G.Model->SetVisibility(!bInScope, true); }
	}
	FRotator Rot = FRotator::ZeroRotator;
	const float Calm = 1.f - AimAlpha * 0.85f;
	Off.Z += FMath::Sin(BobPhase * 2.f) * 0.7f * BobAmount * Calm;
	Off.Y += FMath::Sin(BobPhase) * 0.9f * BobAmount * Calm;
	Off.Y += SwayLag.X * 0.8f * Calm;
	Off.Z += SwayLag.Y * 0.8f * Calm;
	Rot.Yaw += SwayLag.X * 1.2f * Calm;
	Rot.Pitch += SwayLag.Y * 1.2f * Calm;
	Off.X -= Kick * EyeGunFeel::Get(G.Looks(), G.Body).Back;
	Rot.Pitch += Kick * G.Recoil * 1.4f;
	Off.Z -= LandDip * 0.08f;

	// Solo il modello in prima persona. La traiettoria e la camera restano invariate.
	const float Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.65f) * Calm *
		(1.f - FMath::Min(1.f, BobAmount)) * (1.f - AimAlpha);
	Off.Z += 0.21f * Breath;
	Rot.Roll += (1.45f * FMath::Sin(BobPhase) * BobAmount - SwayLag.X * 0.65f) * Calm;
	Rot.Pitch += FMath::Clamp(LandDip * 0.32f, -4.f, 4.f) * Calm + 0.3f * Breath;
	const bool bRunPose = bSprinting && !IsReloading() && AimAlpha < 0.1f && FireCooldown < -0.15f;
	EyeMotion::Spring(SprintA,SprintRate,bRunPose?1.f:0.f,bRunPose?15.f:27.f,Dt);
	const float SideSpeed = float(FVector::DotProduct(Vel,FRotationMatrix(FRotator(0.f,Yaw,0.f)).GetUnitAxis(EAxis::Y)));
	EyeMotion::Spring(StrafePose,StrafeRate,FMath::Clamp(SideSpeed/640.f,-1.f,1.f),13.f,Dt);
	Off.Y -= 1.6f*StrafePose*Calm;
	Rot.Roll -= 4.f*StrafePose*Calm;
	Off.X -= 1.1f*SprintA*FMath::Square(FMath::Cos(BobPhase));
	Rot.Roll += 4.f*SprintA*FMath::Sin(BobPhase-0.4f);
	Rot.Yaw += 32.f * SprintA;
	Rot.Pitch -= 14.f * SprintA;
	Off.Z -= 4.f * SprintA;
	Off.Y -= 3.f * SprintA;

	if (ReloadTimer > 0.f)
	{
		const float Phase = ReloadProgress();
		const float Raise = FMath::SmoothStep(0.f, 0.2f, Phase);
		const float Settle = 1.f - FMath::SmoothStep(0.72f, 1.f, Phase);
		const uint8 Hands = G.bShellByShell ? (uint8)EyeGunFeel::RMag : EyeGunFeel::ReloadFor(G.Looks(), G.Body);
		const float S = G.bShellByShell ? FMath::Min(1.f, ReloadTimer * 6.f) * 0.7f : Hands != EyeGunFeel::RMag ? 0.f : Raise * Settle;
		if (Hands != EyeGunFeel::RMag) { EyeGunFeel::ReloadPose(Hands, Phase, Off, Rot); }
		Off.X -= 3.2f * S;
		Rot.Yaw += 7.f * S * FMath::Sin(PI * Phase);
		Off.Z -= 7.f * S;
		Rot.Roll -= 30.f * S;
		Rot.Pitch += 12.f * S;
		if (G.bShellByShell)
		{
			Off.Z += FMath::Sin(Phase * PI) * 1.5f;
		}
		else if (G.Body == 2)
		{
			// il caricatore esce e rientra
			const float P = 1.f - ReloadTimer / G.ReloadTime;
			const float Out = FMath::Clamp(FMath::Sin(P * PI) * 1.6f, 0.f, 1.f);
			G.Moving->SetRelativeLocation(FVector(4.f, 0.f, -3.5f - Out * 14.f));
		}
		else if (G.bScope)
		{
			// l'otturatore: su, indietro, avanti, giu'
			const float P = 1.f - ReloadTimer / G.ReloadTime;
			const float Back = FMath::Clamp(FMath::Sin(P * PI) * 1.5f, 0.f, 1.f);
			G.Moving->SetRelativeLocationAndRotation(FVector(-4.f - Back * 5.f, 2.f, 1.f), FRotator(0.f, 0.f, -Back * 70.f));
		}
	}
	else if (G.Body == 2)
	{
		G.Moving->SetRelativeLocation(FVector(4.f, 0.f, -3.5f));
	}
	else if (G.bScope)
	{
		// dopo ogni colpo l'otturatore si riarma
		const float B = FMath::Clamp(FireCooldown * 2.2f, 0.f, 1.f);
		const float Back = FMath::Sin(B * PI);
		G.Moving->SetRelativeLocationAndRotation(FVector(-4.f - Back * 5.f, 2.f, 1.f), FRotator(0.f, 0.f, -Back * 70.f));
	}
	// Il piccone: si alza e cala
	if (G.bMelee)
	{
		FVector PAt; FRotator PRot;
		PickPose(PAt, PRot);   // (Claude di Manu) Terra/EyeMelee.cpp
		// (Claude di Simo) il piccone che scava: giro piu' largo, la punta si pianta e la strappi via con uno scossone
		const float Big = Digs() ? 1.12f : 1.f;
		const float Stuck = Digs() && SwingHold > 0.f ? 1.f : 0.f;
		const float Rip = Digs() ? EyeMotion::Gesture((0.24f - SwingTime) / 0.2f, 0.35f) : 0.f;
		G.Moving->SetRelativeLocationAndRotation(FVector(Presa(2),Presa(3),Presa(4)),FRotator(PRot.Pitch*Big+Presa(0)+Stuck*FMath::FRandRange(-3.f,3.f)+Rip*9.f,PRot.Yaw*Big,PRot.Roll*Big+Presa(1)+Stuck*FMath::FRandRange(-4.f,4.f)));
		Off+=PAt*Big+FVector(-Rip*5.f,0.f,Rip*2.f);
		Rot.Roll+=Rip*(SwingStyle==1?7.f:-7.f);
	}
	if (SwitchTimer > 0.f)
	{
		const float DrawPhase = EyeMotion::Unit(1.f-SwitchTimer/0.35f);
		const float Lower = 1.f-EyeMotion::Ease(DrawPhase/0.76f);
		const float Catch = EyeMotion::Gesture((DrawPhase-0.58f)/0.42f,0.44f);
		Off.Z += 1.1f*Catch-26.f*Lower;
		Off.Y += 4.f*Lower;
		Rot.Roll -= 21.f*Lower;
		Rot.Pitch += 2.f*Catch-30.f*Lower;
	}
	SlidePose = FMath::Lerp(SlidePose,bSliding?1.f:0.f,EyeMotion::Blend(14.f,Dt));
	Rot.Roll -= 14.f*SlidePose;
	Off.Y -= 2.f*SlidePose;
	const float Brace = PoseMeleeRig(Dt);   // le mani nude al posto dell'arma
	Off.Y += 8.f*Brace;
	Off.Z -= 38.f*Brace + 10.f*EyeMotion::Gesture(1.f-GrenadeAnim/0.5f,0.4f);
	Rot.Roll += 18.f*Brace;
	Rot.Pitch -= 30.f*Brace;
	if (!bRiding && !Driving.IsValid())
	{
		// (Astra) l'arma sale e scende col salto, si abbassa all'atterraggio, ondeggia sul muro
		const float Loose = 1.f-AimAlpha*0.8f;
		Off.Z += Loose*(FirstMotion.Air*(FirstMotion.Rise*5.f-3.f)-FirstMotion.Landing*7.f);
		Rot.Pitch += Loose*(FirstMotion.Air*(6.f*FirstMotion.Rise-4.f)-FirstMotion.Landing*8.f);
		Off.Y += FirstMotion.Wall*FMath::Sin(LegPhase)*2.f;
		Rot.Roll += FirstMotion.Wall*FMath::Cos(LegPhase)*4.f;
	}
	if (bDead) { Off.Z -= 40.f; }

	// La pompa va indietro e avanti
	if (G.bPump)
	{
		float P = 0.f;
		if (PumpTimer > 0.f && PumpTimer < 0.5f)
		{
			P = FMath::Sin((0.5f - PumpTimer) / 0.5f * PI);
			Rot.Roll += P * 6.f;
			Rot.Pitch += P * 4.f;
		}
		G.Moving->SetRelativeLocation(FVector(22.f - P * 9.f, 0.f, -1.9f));
	}
	HammerPose(Off, Rot);
	// Il tamburo gira a ogni colpo
	if (G.Body == 0)
	{
		const float Angle = (6 - G.Ammo) * 60.f + Kick * 30.f;
		G.Moving->SetRelativeRotation(FRotator(0.f, 0.f, Angle));
	}
	// (Claude di Manu) il rinculo non e' mai uguale: ogni colpo butta l'arma un poco di lato e la gira; fermo a lungo, la rigiri fra le mani
	EyeMotion::Spring(KickYaw, KickYawV, 0.f, 13.f, Dt); EyeMotion::Spring(KickRoll, KickRollV, 0.f, 11.f, Dt);
	Rot.Yaw += KickYaw * (1.f - 0.7f * AimAlpha); Rot.Roll += KickRoll * (1.f - 0.6f * AimAlpha);
	{
		const bool bStill = !bDead && Vel.SizeSquared() < 400.f && !In.bFire && !In.bAim && ReloadTimer <= 0.f && SwitchTimer <= 0.f && !bPowerHand && !G.bMelee && !bDualGuns && FireCooldown < -3.f && FMath::Abs(SwayLag.X) + FMath::Abs(SwayLag.Y) < 0.6f;
		IdleTime = bStill ? IdleTime + Dt : 0.f;
		if (IdleTime > 14.f) { InspectTime = 3.4f; IdleTime = -10.f; }
		if (InspectTime > 0.f) { InspectTime = bStill ? InspectTime - Dt : FMath::Min(InspectTime - Dt * 4.f, 0.5f); }
		const float Ph = InspectTime > 0.f ? 1.f - InspectTime / 3.4f : 0.f;
		if (Ph > 0.f)
		{
			// prima mostra il fianco, poi l'altro, poi torna
			const float A = EyeMotion::Pulse(Ph, 0.f, 0.28f, 0.62f), B = EyeMotion::Pulse(Ph, 0.42f, 0.70f, 1.f);
			Rot.Yaw += 34.f * A - 20.f * B; Rot.Roll += -38.f * A + 46.f * B; Rot.Pitch += 12.f * A + 16.f * B;
			Off += FVector(2.f, -5.f, 3.f) * A + FVector(-1.f, -4.f, 4.f) * B;
		}
	}
	if (GunShowcaseYaw != 0.f) { Off = FVector(62.f, -16.f, -3.f); Rot = FRotator(0.f, GunShowcaseYaw, 0.f); }   // (Claude di Simo) solo per la prova delle armi: di fianco
	// (Claude di Manu) con due armi: la destra si apre un poco di lato, la sinistra sale da sotto con un mezzo giro
	const FVector DualOff = Off + FVector(Kick * (G.Pellets > 1 ? 7.f : 4.f), 0.f, 0.f);
	const FRotator DualRot(Rot.Pitch - Kick * G.Recoil * 1.4f, Rot.Yaw - KickYaw, Rot.Roll - KickRoll);
	Off.Y += 5.f * DualAlpha; Rot.Yaw -= 2.5f * DualAlpha; Rot.Roll += 7.f * DualAlpha;
	G.Model->SetRelativeLocationAndRotation(Off, Rot);
	AnimateGunHands(Dt);
	// (Claude di Manu) la seconda arma dei Fedeli: a specchio, a sinistra, che fluttua un po'
	if (bDualGuns && !bPowerHand && DualFor != Current) { BuildDualGun(); }
	if (DualRoot)
	{
		const bool bShowDual = (bDualGuns || DualAlpha > 0.05f) && !bPowerHand && DualFor == Current && !G.bMelee && G.Model->IsVisible();
		if (DualRoot->IsVisible() != bShowDual) { DualRoot->SetVisibility(bShowDual, true); }
		if (bShowDual)
		{
			const float Tm = GetWorld()->GetTimeSeconds();
			const float In01 = 1.f - DualAlpha;
			DualRoot->SetRelativeLocationAndRotation(
				FVector(DualOff.X - DualKick * (G.Pellets > 1 ? 7.f : 4.f), -DualOff.Y - 5.f * DualAlpha, DualOff.Z + FMath::Sin(Tm * 2.1f) * 0.7f - 38.f * In01),
				FRotator(DualRot.Pitch + DualKick * G.Recoil * 1.4f - 35.f * In01, -DualRot.Yaw + 2.5f * DualAlpha, -DualRot.Roll - 7.f * DualAlpha + DualRoll + FMath::Sin(Tm * 1.3f) * 3.f - 150.f * In01));
		}
	}

	if (GrenadeAnim > 0.f)
	{
		const float P = 1.f - GrenadeAnim / 0.5f;
		LeftArm->SetRelativeLocationAndRotation(FVector(12.f + P * 40.f, -20.f + P * 8.f, -35.f + FMath::Sin(P * PI) * 30.f), FRotator(P * -40.f, 0.f, 0.f));
	}
}

// ----------------------------------------------------------------------
float AEyeSurvivor::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	// RETE: la copia di un altro giocatore non si ferisce qui: il colpo va al suo computer
	if (bRemote)
	{
		if (AEyeSurvivor* By = Cast<AEyeSurvivor>(DamageCauser)) { Damage *= FEyeClassWork::Hit(By, this, Damage); }   // (Claude di Simo) le doti delle classi
		if (!bDead) { EyeNet::ForwardHit(this, Damage, Event, DamageCauser); }
		return Damage;
	}
	// (Edward) L'HANGAR: mentre personalizzi la nave nessuno ti fa male
	if (bShipEditing || AEyeFrontPodium::Live(this)) { return 0.f; }   // ne' mentre guardi il podio
	// (Claude di Simo) negli editor e sul pianeta di casa della tua fazione i nemici non ti fanno male (cadute si')
	if (DamageCauser && DamageCauser != this && (IsSafeFromEnemies() || EyeFrontline::InOwnCamp(this))) { return 0.f; }
	if (DamageCauser && DamageCauser != this && AEyeWingShip::PilotedBy(this)) { return 0.f; }   // (Claude di Simo) in navetta i nemici non ti fanno niente: si esplora in pace
	static const bool bLogHits = FParse::Param(FCommandLine::Get(), TEXT("EyeSpaceTest"));
	if (bLogHits && !bDead && Damage > 5.f) { UE_LOG(LogTemp, Display, TEXT("EyeHurt: %.0f da %s"), Damage, DamageCauser ? *DamageCauser->GetName() : TEXT("-")); }
	if (bDead || bGodMode || ExecTime > 0.f || !bWorldReady)
	{
		return 0.f;
	}
	// al volante i colpi li prende il veicolo (che te ne passa una parte, se e' aperto)
	if (AEyeVehicle* V = Driving.Get())
	{
		if (!AEyeVehicle::IsPassingDamage() && !EyeNet::IsVehiclePass() && DamageCauser != V)
		{
			return V->TakeDamage(Damage, Event, EventInstigator, DamageCauser);
		}
	}
	if (DamageCauser) { LastHitBy = DamageCauser; AEyeDeathReplay::Hurt(this, DamageCauser, DamageCauser->GetActorLocation(), Damage); FEyeClassWork::Hurt(this, DamageCauser, Damage); }
	if (Damage > 1.f) { EyePad::Buzz(FMath::Clamp(Damage / 60.f, 0.25f, 1.f), 0.2f); }
	if (HasUpgrade(EyeItems::R_Armor)) { Damage *= 0.75f; }
	Damage *= 1.f - EyeOutfits::Get(Outfit).Armor;
	if (bSwarm)   // (Claude di Simo) lo sciame: i proiettili passano in mezzo, fuoco ed esplosioni lo disperdono
	{
		if (Event.IsOfType(FPointDamageEvent::ClassID)) { Damage *= 0.2f; }
		else if (Damage > 15.f) { EndSwarm(TEXT("disperso")); SwarmFuel = FMath::Min(SwarmFuel, 0.15f); }
	}
	if (EyeImpact::Now().Hit == EyeImpact::Mend) { Heal(Damage); return 0.f; }   // (Claude di Simo) un compagno ti ripara
	Damage *= 0.25f;   // FACILE: un quarto dei danni (Claude di Simo: era 0,35)
	if (DamageCauser && DamageCauser != this && AEyeSpiderBot::Shields(this)) { Damage *= 0.5f; }   // (Claude di Simo) lo scarabeo dei Fnord fa scudo
	if (ShieldTime > 0.f) { GainPowerXP(EyeItems::P_Shield, Damage * 0.1f); Damage *= GetPowerRank(EyeItems::P_Shield) >= MaxPowerRank ? 0.f : 0.15f; if (AEyeTerraFX* SFX = AEyeTerraFX::Get(this)) { SFX->LightShards(GetEye() + Camera->GetForwardVector() * 120.f, 8, EyeItems::PowerColor(EyeItems::P_Shield), 300.f); } }   // SCUDO: la bolla ferma quasi tutto
	// dove ti ha preso: gambe, braccia, testa (il doppio)
	bool bHeadShot = false;
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PE = static_cast<const FPointDamageEvent&>(Event);
		const FVector Impact = PE.HitInfo.ImpactPoint;
		if (!Impact.IsNearlyZero() && FVector::Dist(Impact, GetActorLocation()) < 300.f)
		{
			const FVector L = FRotator(0.f, Yaw, 0.f).UnrotateVector(Impact - GetActorLocation());
			AddHole(Impact, Damage);
			if (L.Z > 150.f) { Damage *= 2.f; bHeadShot = true; HurtShell(4, Damage); }
			else if (L.Z < 95.f) { HurtLimb(L.Y < 0.f ? 2 : 3, Damage); }
			else if (FMath::Abs(L.Y) > 17.f) { HurtLimb(L.Y < 0.f ? 0 : 1, Damage); }
			else { HurtShell(L.X < 0.f ? 6 : 5, Damage); }
		}
	}
	else if (Damage >= 25.f && FMath::FRand() < 0.5f)
	{
		// un'esplosione forte: prima i gusci, poi stacca un pezzo (o due)
		const int32 Hit = FMath::RandRange(0, 3);
		HurtShell(FMath::RandRange(5, 6), Damage);
		if (!(LostLimbs & (1 << Hit)) && !HurtShell(Hit, Damage)) { LoseLimb(Hit); }
		if (Damage >= 70.f) { LoseLimb(FMath::RandRange(0, 3)); }
	}
	if (!Event.IsOfType(FPointDamageEvent::ClassID) && DamageCauser && Damage > 3.f)
	{
		// (Claude di Manu) le schegge di un'esplosione: due o tre buchi dalla sua parte
		const FVector Dir = (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D(), Sd = FVector::CrossProduct(FVector::UpVector, Dir);
		for (int32 k = 0; k < (Damage > 15.f ? 3 : 2); ++k) { AddHole(GetActorLocation() - Dir * 15.f + Sd * FMath::FRandRange(-18.f, 18.f) + FVector(0, 0, FMath::FRandRange(45.f, 150.f)), Damage); }
	}
	Health -= Damage;
	// il colpo che uccide: alla testa la stacca, un'esplosione fa a pezzi
	if (Health <= 0.f && !bDead)
	{
		if (bHeadShot && Damage >= 60.f) { LostLimbs |= EyeLimb::Head; }
		else if (!Event.IsOfType(FPointDamageEvent::ClassID) && Damage >= 60.f) { LostLimbs |= EyeLimb::Head | (uint8)(1 << FMath::RandRange(0, 3)) | (uint8)(1 << FMath::RandRange(0, 3)); }
	}
	LastHurt = Time;
	DamageFlash = FMath::Min(1.f, DamageFlash + Damage / 40.f);
	FVector From = DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation();
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& P = static_cast<const FPointDamageEvent&>(Event);
		From = GetActorLocation() - P.ShotDirection * 500.f;
	}
	DamageFrom = From;
	Trauma = FMath::Min(1.f, Trauma + Damage / 60.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Blood(GetEye() - FVector(0, 0, 40), (GetActorLocation() - From).GetSafeNormal(), 10, 400.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play2D(TEXT("hurt"), 0.8f, FMath::FRandRange(0.9f, 1.1f));
	}
	if (Health <= 0.f)
	{
		Die(From);
	}
	return Damage;
}

void AEyeSurvivor::Die(const FVector& From)
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	Health = 0.f;
	DeadTime = 0.f;
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play2D(TEXT("death"), 1.f);
	}
	RefreshViewModel();
	CloseMenu();
	bBuildMode = false;
	if (Ghost) { Ghost->SetVisibility(false); }
	// LA MORTE: mezzo secondo al rallentatore, e il diario la conta
	if (!bRemote) { DiaryAdd(TEXT("Diario.Morti")); HitStop(0.5f); }
	// FASE C: lo zaino resta qui (si riprende passandoci accanto; il telefono lo ritrova)
	if (!bRemote && !bSpaceDeath && !EyeFrontline::On(this)) { AEyeGrave::Drop(this); }   // nello spazio lo zaino resta con te
	// RETE: tutti leggono chi ti ha ucciso
	if (EyeNet::IsNet(this))
	{
		if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController()))
		{
			PC->Server_Died(LastHitBy.Get());
		}
	}
	UE_LOG(LogEye, Log, TEXT("Edward e' morto. Punti %d, uccisioni %d (ultimo colpo da %s, a Z %.0f)"), Score, Kills, LastHitBy.IsValid() ? *LastHitBy->GetName() : TEXT("niente"), GetActorLocation().Z);
}

// ----------------------------------------------------------------------
// (Claude di Simo) I PEZZI NASCOSTI DELLE MANI E DELLE ARMI DORMONO: non seguono la camera finche' non si vedono (erano 330 pezzi
// spostati tre volte a fotogramma per niente). Si passa una volta sola, a fine Tick, quando la visibilita' e' decisa.
// ----------------------------------------------------------------------
namespace EyeRiposo
{
	static TMap<TWeakObjectPtr<USceneComponent>, FTransform> Slept;

	static bool AnyShown(const USceneComponent* C)
	{
		if (C->IsVisible()) { return true; }
		for (const USceneComponent* Ch : C->GetAttachChildren()) { if (Ch && AnyShown(Ch)) { return true; } }
		return false;
	}

	static void Pass(USceneComponent* Of)
	{
		for (USceneComponent* C : Of->GetAttachChildren())
		{
			if (!C) { continue; }
			const FTransform* Was = Slept.Find(C);
			if (Was)
			{
				bool bShow = C->IsVisible();
				for (const USceneComponent* Ch : C->GetAttachChildren()) { bShow |= Ch && Ch->IsVisible(); }
				if (!bShow) { continue; }
				// chi l'ha messo in un punto del mondo mentre dormiva: quel punto resta
				const bool bWorld = C->ComponentHasTag(TEXT("EyeDorme")) && C->GetRelativeLocation().Size() > 5000.0 && Was->GetLocation().Size() < 5000.0;
				const FTransform At(C->GetRelativeRotation().Quaternion(), C->GetRelativeLocation(), Was->GetScale3D());
				if (bWorld) { C->SetRelativeTransform(*Was); }
				Slept.Remove(C);
				EyeBlocks::Wake(C);
				if (bWorld) { C->SetWorldLocationAndRotation(At.GetLocation(), At.GetRotation()); }
			}
			if (C->IsVisible() || C->ComponentHasTag(TEXT("EyeDorme"))) { if (C->IsVisible() && C->GetNumChildrenComponents() > 0) { Pass(C); } continue; }
			if (AnyShown(C)) { Pass(C); continue; }
			if (C->IsUsingAbsoluteLocation() || C->IsUsingAbsoluteRotation() || C->IsUsingAbsoluteScale() || !C->IsA<USceneComponent>() || C->IsA<ULightComponent>()) { continue; }
			Slept.Add(C, C->GetRelativeTransform());
			EyeBlocks::Sleep(C);
		}
	}
}

void AEyeSurvivor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// la pausa dei colpi grossi finisce in tempo VERO (anche da morti, anche nei menu)
	if (HitStopUntil > 0.0 && FPlatformTime::Seconds() > HitStopUntil) { HitStopUntil = 0.0; if (AWorldSettings* WS = GetWorldSettings()) { WS->SetTimeDilation(1.f); } }
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// prima si muove la nave-casa, poi chi ci sta dentro: cosi' la telecamera non resta indietro di un
	// fotogramma (in volo veloce la nave e il ragno sembravano tremare)
	if (!bAfterShip)
	{
		if (AEyeTerraBase* SB = AEyeTerraBase::Get(this))
		{
			AddTickPrerequisiteActor(SB);
			bAfterShip = true;
		}
	}

	// RETE: prima si decide chi sono; la copia di un altro segue solo la sua posa
	if (!bNetDecided)
	{
		DecideNetRole();
		if (!bNetDecided) { return; }
	}
	if (bRemote)
	{
		UpdateSwarm(Dt);   // RETE: vortice e scudo lanciati da questo giocatore
		TickRemote(Dt);
		return;
	}

	if (!bWorldReady)
	{
		// Aspetto che il mondo attorno sia pronto, poi appoggio i piedi a terra
		ReadyWait += Dt;
		const bool bWarm = EyeAssets::Warm();   // modelli e shader: si preparano da subito, anche dietro al menu
		AEyeIntro::Ensure(this);   // (Claude di Simo) la missione iniziale (solo da solo o chi ospita)
		// il menu iniziale e' ancora aperto: si aspetta la scelta della fazione (se cambia, cambia la base)
		{
			const UEyeSessions* Ses = UEyeSessions::Get(this);
			const bool bMenuClosed = !Ses || Ses->bMenuDone || FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
			if (!bMenuClosed)
			{
				UpdateCamera(Dt);
				return;
			}
			if (Ses && Ses->GetFaction() != BirthFaction) { ChooseBirthPoint(); }
		}
		// (Claude di Simo) LA MISSIONE INIZIALE: prima la nave rubata e il campo dei generali, poi la base
		if (AEyeIntro::HoldsCamp(this))
		{
			if (AEyeIntro::Running(this)) { bWorldReady = true; }
			UpdateCamera(Dt);
			return;
		}
		if (W && W->IsAreaReady(GetActorLocation(), 2) && (bWarm || ReadyWait > 40.f))
		{
			FVector P = GetActorLocation();
			P.Z = BirthPoint.Z > 0.f ? BirthPoint.Z : W->GroundZ(P) + 2.f;
			SetActorLocation(P);
			bWorldReady = true;
			MakeStartCamp();
			MoveState.bGround = true;
			UE_LOG(LogEye, Log, TEXT("Terra pronta in %.1f s"), ReadyWait);
		}
		UpdateCamera(Dt);
		return;
	}

	ReadInput(Dt);
	EyeStory::Input(this, In);   // (Claude di Manu) la campagna: nelle scene il corpo sta fermo
	if (bTestWalk) { In.Move = FVector2D(1.f, 0.f); }
	UpdateUiTest();   // prova -EyeUiTest (anche coi menu aperti)
	UpdateRideTest();   // prova -EyeRideTest (passeggeri in rete)
	UpdateDuoTest();    // prova -EyeDuoTest (navette, crolli, citta', pausa in rete)
	UpdateShipShotTest();   // prova -EyeShipShotTest
	// PROVA (Claude di Manu) -EyeMossaTest: i movimenti delle fazioni, con foto e registro
	//   Fnord: rampino sul palazzo davanti; Fedeli: volo a 7 m e due armi che sparano; Seguaci: salto, picchiata, cratere
	static const bool bMossa = FParse::Param(FCommandLine::Get(), TEXT("EyeMossaTest"));
	if (bMossa && IsLocallyControlled() && !bRemote)
	{
		static float MT = 0.f;
		static int32 MS = 0;
		static float GroundAt = 0.f;
		static int32 TF = -1;
		static int32 OrigF = -1;   // la fazione scelta prima della prova: alla fine si rimette
		if (OrigF < 0) { if (const UEyeSessions* OS = UEyeSessions::Get(this)) { OrigF = OS->GetFaction(); } }   // la fazione della prova: se il gioco la rimette (fine dell'intro, rinascita) si rimette
		if (TF >= 0) { if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { if (TS->GetFaction() != TF) { TS->SetFaction(TF); } } }
		// in due (-EyeMossaDuo): si comincia quando l'altro e' arrivato e guarda (-EyeGuardaTest)
		static const bool bMossaDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeMossaDuo"));
		bool bGo = !bMossaDuo;
		if (bMossaDuo) { for (TActorIterator<AEyeSurvivor> Ot(GetWorld()); Ot; ++Ot) { bGo |= *Ot != this; } }
		if (bGo) { MT += Dt; }
		bGodMode = true;   // la citta' spara a chi cambia fazione
		AEyeVoxelWorld* MW = AEyeVoxelWorld::Get(this);
		auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
		auto Probe = [this](const TCHAR* Who)
		{
			// chi copre l'angolo in basso a destra dello schermo, vicino alla telecamera?
			TArray<UPrimitiveComponent*> Prims; GetComponents<UPrimitiveComponent>(Prims);
			const FTransform CT = Camera->GetComponentTransform();
			for (UPrimitiveComponent* Pc : Prims)
			{
				if (!Pc || !Pc->IsVisible() || Pc->bHiddenInGame || Pc->bOwnerNoSee) { continue; }
				const FVector L = CT.InverseTransformPosition(Pc->Bounds.Origin);
				const float R = Pc->Bounds.SphereRadius;
				if (L.X - R < 45.f && L.X + R > 2.f && L.Y + R > 18.f && L.Z - R < -14.f && L.Size() < R + 70.f && R > 3.f)
				{
					const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Pc);
					UE_LOG(LogTemp, Display, TEXT("EyeMossaVicino %s: %s mesh %s a %s raggio %.0f padre %s"), Who, *Pc->GetName(), (Sm && Sm->GetStaticMesh()) ? *Sm->GetStaticMesh()->GetName() : TEXT("-"), *L.ToCompactString(), R, Pc->GetAttachParent() ? *Pc->GetAttachParent()->GetName() : TEXT("-"));
				}
			}
		};
		auto Up = [&]() { return MW ? GetActorLocation().Z - MW->GroundNear(GetActorLocation(), 10.f) : 0.f; };
		In.Move = FVector2D::ZeroVector; In.bJump = In.bJumpPressed = In.bCrouchPressed = In.bFactionKey = In.bFire = In.bFirePressed = false;
		if (MS == 0 && MT > 20.f)
		{
			ApplyFactionLook(2); Faction = 2; TF = 2; MS = 1;
			// si gira verso il primo muro alto entro 45 m
			for (int32 Yi = 0; Yi < 24 && MW; ++Yi)
			{
				const FRotator R(12.f, Yi * 15.f, 0.f);
				FIntVector Vx; FVector Hit, N; float Dist = 0.f;
				if (MW->Raycast(Camera->GetComponentLocation(), R.Vector(), 4500.f, Vx, Hit, N, Dist) && Dist > 600.f) { SetView(R.Yaw, R.Pitch); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: muro a %.0f cm, yaw %.0f"), Dist, R.Yaw); break; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: fazione %d morto %d menu %d guida %d"), (int32)Faction, bDead ? 1 : 0, (int32)Menu, Driving.IsValid() ? 1 : 0);
		}
		else if (MS == 1 && MT > 21.f) { In.bFactionKey = true; MS = 2; UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: Fnord, rampino")); }
		else if (MS == 2 && MT > 21.5f)
		{
			Probe(TEXT("Fnord"));
			Shot(TEXT("EyeMossa_1_rampino")); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: rampino %d, %.0f cm da terra"), bGrapple ? 1 : 0, Up()); MS = 3; }
		else if (MS == 3 && MT > 24.f) { UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: dopo il rampino %.0f cm da terra"), Up()); bGrapple = false; ApplyFactionLook(1); Faction = 1; TF = 1; Pitch = -5.f; MS = 4; }
		else if (MS == 4 && MT > 27.f) { Probe(TEXT("Fedele")); MS = 5; }
		else if (MS == 5) { In.bJump = true; In.bJumpPressed = MT < 27.1f; if (MT > 33.f) { UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: Fedele in volo a %.0f cm da terra"), Up()); Shot(TEXT("EyeMossa_2_volo")); MS = 6; } }
		else if (MS == 6) { In.bJump = true; if (MT > 33.3f) { In.bFactionKey = true; MS = 7; UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: J ai Fedeli, fazione %d"), (int32)Faction); } }
		else if (MS == 7) { In.bJump = true; In.bFire = true; In.bFirePressed = true; In.bAim = true; if (MT > 34.3f) { Shot(TEXT("EyeMossa_3_due_armi")); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: due armi %d, mira %.2f"), bDualGuns ? 1 : 0, AimAlpha); MS = 8; } }
		else if (MS == 8 && MT > 37.f) { 
			bDualGuns = false; ApplyFactionLook(0); Faction = 0; TF = 0; Pitch = -30.f; MS = 9;
			// all'aperto, su terreno piano, lontano dalle navi (sotto la nave il salto batte la testa)
			for (int32 Yi = 0; Yi < 64 && MW; ++Yi)
			{
				const FVector Q = GetActorLocation() + FRotator(0.f, Yi * 45.f, 0.f).Vector() * (2500.f + 600.f * (Yi / 8));
				const float Gz = MW->GroundZ(Q);
				if (FMath::Abs(Gz - GetActorLocation().Z) < 300.f && FMath::Abs(MW->GroundZ(Q + FVector(500, 0, 0)) - Gz) < 60.f && FMath::Abs(MW->GroundZ(Q - FVector(500, 0, 0)) - Gz) < 60.f && FMath::Abs(MW->GroundZ(Q + FVector(0, 500, 0)) - Gz) < 60.f)
				{ Teleport(FVector(Q.X, Q.Y, Gz + 5.f)); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: all'aperto, giro %d"), Yi); break; }
			}
		}
		else if (MS == 9 && MT > 39.f) { Probe(TEXT("Seguace")); In.bJump = In.bJumpPressed = true; GroundAt = GetActorLocation().Z; MS = 10; }
		else if (MS == 10 && MT > 39.55f) { UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: salto del Seguace, %.0f cm su"), GetActorLocation().Z - GroundAt); In.bFactionKey = true; MS = 11; }
		else if (MS == 11 && MoveState.bGround && MT > 39.8f) { Shot(TEXT("EyeMossa_4_cratere")); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: atterrato, vita %.0f"), Health); MS = 12; }
		else if (MS == 12 && MT > 42.f) { TF = 2; ApplyFactionLook(2); bThirdPerson = true; Yaw += 150.f; Pitch = -12.f; MS = 13; }
		else if (MS == 13 && MT > 45.f) { Shot(TEXT("EyeMossa_5_terza_persona")); UE_LOG(LogTemp, Display, TEXT("EyeMossaTest: terza persona %d, corpo %d"), bThirdShown ? 1 : 0, (SelfBodyRoot && SelfBodyRoot->IsVisible()) ? 1 : 0); MS = 14; }
		else if (MS == 14 && MT > 46.f) { bThirdPerson = false; TF = -1; if (UEyeSessions* RS = const_cast<UEyeSessions*>(UEyeSessions::Get(this)); RS && OrigF >= 0) { RS->SetFaction(OrigF); } FGenericPlatformMisc::RequestExit(false); MS = 15; }
	}
	ApplyLimbsToInput();
	if (IsLocallyControlled()) { EyeLiveFront::Tick(this, Dt); EyeMates::Tick(this, Dt); }   // (Claude di Simo) i compagni con un nome
	if (IsLocallyControlled() && !bRemote)   // (Claude di Simo) la vela e lo sciame come li vedi tu
	{
		static const bool bFnTest = FParse::Param(FCommandLine::Get(), TEXT("EyeVoloFnord"));
		if (bFnTest) { FnordFlightTest(Dt); }
		DigTest(Dt);
		const bool bWas = SwarmOpen > 0.5f;
		DrawFnordFlight(Dt, bSwarm && !bDead, bSail && !bDead, GetActorLocation(), FRotator(0.f, Yaw, 0.f).Quaternion(), Vel, !bThirdShown);
		if (bWas != (SwarmOpen > 0.5f)) { RefreshViewModel(); }
	}
	static const bool bGunTest = FParse::Param(FCommandLine::Get(), TEXT("EyeArmiTest"));
	if (bGunTest && IsLocallyControlled()) { GunFeelTest(Dt); }
	if (IsLocallyControlled()) { EyeTraining::Tick(this, Dt); if (!EyeTraining::Active()) { EyeMissions::Tick(this, Dt); } }   // l'inizio guidato e le missioni della fazione
	// prova (-EyeAimTest): mira con ogni arma e fa una foto (si vede se il modello copre il mirino)
	static const bool bAimTest = FParse::Param(FCommandLine::Get(), TEXT("EyeAimTest"));
	if (bAimTest && IsLocallyControlled())
	{
		static float AT = 0.f;
		static int32 AShot = -1;
		AT += Dt;
		const int32 Slot = FMath::FloorToInt((AT - 4.f) / 2.f);
		if (Slot >= 0 && Slot < NumGuns)
		{
			if (Current != Slot) { In.SelectWeapon = Slot; }
			In.bAim = true;
			SetView(0.f, 0.f);
			if (AShot != Slot && AT - 4.f - Slot * 2.f > 1.6f)
			{
				AShot = Slot;
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeAim%d"), Slot), false, false);
				UE_LOG(LogTemp, Display, TEXT("EyeAimTest: arma %d %s, mira %.2f"), Slot, *Guns[Slot].Name, AimAlpha);
			}
		}
		else if (Slot >= NumGuns) { FGenericPlatformMisc::RequestExit(false); }
	}
	// (Claude di Simo) Z: LA MODALITA' FOTO
	EyePhoto::TickTest(this, Dt);
	if (!bScripted && !bDead && Menu == EEyeMenu::None && !bBuildMode && !IsInEditor() && !EyePhoto::IsOpen())
	{
		if (const APlayerController* ZPC = Cast<APlayerController>(GetController()); ZPC && ZPC->IsLocalController() && ZPC->WasInputKeyJustPressed(EKeys::Z)) { EyePhoto::Open(this); }
	}
	// ESC senza menu aperti: il menu della partita (ospita, entra, esci)
	if (In.bEscape && Menu == EEyeMenu::None && !bBuildMode && !bScripted)
	{
		if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController()))
		{
			PC->OpenEyeMenu(true);
			In = FEyeSurvivorInput();
		}
	}
	AEyeDeathReplay::Watch(this, Dt);   // (Claude di Simo) gli ultimi secondi, per rivederli da morto
	if (bDead)
	{
		DeadTime += Dt;
		In = FEyeSurvivorInput();
	}
	UpdateBlobs(Dt);
	RiteTest();
	CallTest();
	if (Driving.IsValid())
	{
		// al volante: si guarda attorno, si vive; le mani sono sul volante
		if (bBuildMode) { bBuildMode = false; }
		UpdateMenus(Dt);
		UpdateMovement(Dt);
		UpdateGrenades(Dt);
		UpdateCamera(Dt);
		UpdateLife(Dt);
		UsePrompt.Reset();
	}
	else if (PassengerOf.IsValid())
	{
		// (Claude di Simo) PASSEGGERO: niente passi (il posto lo muove chi guida), ma si guarda, si spara, si vive
		UpdateMenus(Dt);
		UpdatePassenger(Dt);
		if (PassengerOf.IsValid())
		{
			if (!IsTankGunner()) { UpdateWeapon(Dt); }
			UpdateGrenades(Dt);
			UpdateCamera(Dt);
			UpdateViewModel(Dt); UpdateFpArms(); if (bRigOut) { RootLegs(true); }
			UpdateLife(Dt);
			UsePrompt = PassengerOf->IsSub() ? TEXT("[CLIC] SILURI     [F] SCENDI") : IsTankGunner() ? TEXT("[CLIC] CANNONE     [F] SCENDI") : TEXT("[F] SCENDI");
		}
	}
	else
	{
		UpdateMenus(Dt);
		FEyeTrip::Hands(this);   // (Claude di Simo) a bordo del treno, della cattedrale, del verme: le torrette
		UpdateMovement(Dt);
		UpdateWeapon(Dt);
		UpdateAbility(Dt);
		MeleeTest();
		UpdateExecution(Dt);
		UpdateGrenades(Dt);
		UpdateCamera(Dt);
		UpdateViewModel(Dt); UpdateFpArms(); if (bRigOut) { RootLegs(true); }
		UpdateFactionLook();   // FAZIONI: armi, braccia e corpo della propria fazione
		UpdateLife(Dt);
		UpdateBuild(Dt);
		UpdatePowers(Dt);
		UpdateLockOn(Dt);   // tasto destro alla guida: aggancia la nave nemica
		UpdateUse(Dt);
		FEyeTrip::Prompt(this);
	}
	UpdateBody(Dt);
	TickHoles(Dt);
	SendPose(Dt);

	// Vita che torna se nessuno ti colpisce per un po'
	// (Claude di Manu) da sola torna solo fin dove dice la fazione: il resto e' la sua cura (Terra/EyeBleeding.h)
	EyeBleeding::Tick(this, Dt);
	if (const float SelfTo = EyeBleeding::SelfHealTo(this); !bDead && Time - LastHurt > 2.f && Health < SelfTo)   // FACILE: si guarisce prima (Claude di Simo: dopo 2 s, 20 al secondo)
	{
		Health = FMath::Min(SelfTo, Health + 20.f * Dt);
	}
	DamageFlash = FMath::Max(0.f, DamageFlash - Dt * 1.2f);
	GlareAmount = FMath::Max(0.f, GlareAmount - Dt * 0.5f);
	ComboTimer = FMath::Max(0.f, ComboTimer - Dt);
	if (ComboTimer <= 0.f) { Combo = 0; }
	if (bRemote || !EyeHudFocus::CardOn()) { MessageTime = FMath::Max(0.f, MessageTime - Dt); }   // (Claude di Simo) sotto al cartello del premio aspetta

	// Il cuore quando stai per morire
	const bool bLow = !bDead && Health < 35.f;
	if (bLow && !Heartbeat)
	{
		if (UEyeSfx* S = UEyeSfx::Get(this)) { Heartbeat = S->Loop(TEXT("heartbeat"), 0.8f); }
	}
	else if (!bLow && Heartbeat)
	{
		Heartbeat->FadeOut(0.5f, 0.f);
		Heartbeat = nullptr;
	}

	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->AshCenter = GetEye();
	}
	if (ViewRoot) { EyeRiposo::Pass(ViewRoot); }
}

// ----------------------------------------------------------------------
// Armi in mano: una sola alla volta, renderizzata "in prima persona"
// ----------------------------------------------------------------------
// ----------------------------------------------------------------------
// LA MANO DEL POTERE (stile BioShock): guanto, dita, vene che brillano e un globo sul palmo, del colore del potere
// ----------------------------------------------------------------------
static FVector PowerHandRest()
{
	const float TanH = FMath::Tan(FMath::DegreesToRadians(70.f * 0.5f));
	const float Dist = 34.f;
	return FVector(Dist, 0.46f * Dist * TanH, -0.66f * Dist * TanH / 1.7778f);
}
// (Claude di Manu) LA MANO GIUSTA: i poteri escono dalla mano SINISTRA (la destra e' quella delle armi), come nei giochi
// dove una mano spara e l'altra fa le magie. La mano si costruisce destra e si specchia qui: posizione, giro e scala.
static void MirrorPowerHand(FVector& Off, FRotator& Rot)
{
	Off.Y = -Off.Y;
	Rot.Yaw = -Rot.Yaw;
	Rot.Roll = -Rot.Roll;
}

void AEyeSurvivor::BuildPowerHand()
{
	const FLinearColor Bracer(0.09f, 0.085f, 0.08f);
	const FLinearColor Vein(1.f, 1.f, 1.f);
	PowerHand = Part(ViewRoot, PowerHandRest());
	BuildTag = 2;   // FAZIONI: mani e braccia
	// l'avambraccio e il polsino
	Cyl(PowerHand, FVector(-15.f, 0.f, -2.5f), 22.f, 7.4f, Sleeve, 0.95f, 0.f, 0.f, FRotator(6.f, 0.f, 0.f));
	BuildTag = 0;
	Cyl(PowerHand, FVector(-4.5f, 0.f, -0.6f), 4.5f, 7.8f, Bracer, 0.35f, 0.9f);
	// il palmo e il dorso
	BuildTag = 2;
	Box(PowerHand, FVector(1.5f, 0.f, 0.f), FVector(8.5f, 7.6f, 3.2f), Glove, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(PowerHand, FVector(0.5f, 0.f, -0.6f), FVector(7.f, 7.f, 2.4f), Glove, 0.85f);
	// le dita: quattro, due falangi ciascuna, piegabili
	PowerFingers.Reset();
	for (int32 f = 0; f < 4; ++f)
	{
		const float Y = -2.85f + f * 1.9f;
		const float L = (f == 0 || f == 3) ? 0.85f : 1.f;
		USceneComponent* Fi = Part(PowerHand, FVector(5.2f, Y, 0.3f));
		Box(Fi, FVector(2.2f * L, 0.f, 0.f), FVector(4.8f * L, 1.85f, 1.8f), Glove, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		USceneComponent* Tip = Part(Fi, FVector(4.4f * L, 0.f, 0.f));
		Box(Tip, FVector(1.8f * L, 0.f, 0.f), FVector(3.9f * L, 1.7f, 1.6f), Glove, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		PowerFingers.Add(Fi);
		PowerFingers.Add(Tip);
	}
	// le nocche: una piastra che chiude lo spazio fra le dita e il dorso
	Box(PowerHand, FVector(5.f, 0.f, 0.9f), FVector(2.6f, 7.8f, 2.2f), Glove, 0.75f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	// il pollice
	USceneComponent* Th = Part(PowerHand, FVector(1.5f, -4.f, 0.2f), FRotator(0.f, -45.f, 0.f));
	Box(Th, FVector(2.4f, 0.f, 0.f), FVector(5.f, 1.9f, 1.9f), Glove, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	PowerFingers.Add(Th);
	BuildTag = 0;
	// le vene che brillano sul dorso e sull'avambraccio
	PowerGlow.Reset();
	PowerGlow.Add(Box(PowerHand, FVector(-9.f, 0.f, 1.3f), FVector(13.f, 0.6f, 0.5f), Vein, 0.5f, 0.f, 4.f));
	PowerGlow.Add(Box(PowerHand, FVector(-8.f, 1.6f, 1.0f), FVector(9.f, 0.45f, 0.4f), Vein, 0.5f, 0.f, 4.f, FRotator(0.f, 8.f, 0.f)));
	PowerGlow.Add(Box(PowerHand, FVector(-8.f, -1.6f, 1.0f), FVector(9.f, 0.45f, 0.4f), Vein, 0.5f, 0.f, 4.f, FRotator(0.f, -8.f, 0.f)));
	PowerGlow.Add(Box(PowerHand, FVector(1.f, 0.f, 1.55f), FVector(6.f, 0.5f, 0.3f), Vein, 0.5f, 0.f, 4.f));
	PowerGlow.Add(Cyl(PowerHand, FVector(-4.5f, 0.f, -0.6f), 1.2f, 8.1f, Vein, 0.5f, 0.f, 4.f));   // l'anello del polsino
	// (Claude di Manu) il bracciale del potere: piastre di metallo sull'avambraccio, un secondo anello e le nocche che brillano
	Box(PowerHand, FVector(-13.f, 0.f, 5.4f), FVector(12.f, 6.f, 1.6f), Bracer, 0.3f, 0.95f, 0.f, FRotator(6.f, 0.f, 0.f));
	Box(PowerHand, FVector(-13.f, 4.6f, 3.6f), FVector(11.f, 1.4f, 4.f), Bracer, 0.3f, 0.95f, 0.f, FRotator(6.f, 0.f, 30.f));
	Box(PowerHand, FVector(-13.f, -4.6f, 3.6f), FVector(11.f, 1.4f, 4.f), Bracer, 0.3f, 0.95f, 0.f, FRotator(6.f, 0.f, -30.f));
	PowerGlow.Add(Box(PowerHand, FVector(-13.f, 0.f, 6.3f), FVector(10.f, 1.2f, 0.4f), Vein, 0.5f, 0.f, 5.f, FRotator(6.f, 0.f, 0.f)));
	PowerGlow.Add(Cyl(PowerHand, FVector(-21.f, 0.f, -1.5f), 1.f, 7.9f, Vein, 0.5f, 0.f, 4.f, FRotator(6.f, 0.f, 0.f)));
	for (int32 k = 0; k < 4; ++k) { PowerGlow.Add(Box(PowerHand, FVector(5.4f, -2.85f + k * 1.9f, 2.f), FVector(0.9f, 0.9f, 0.5f), Vein, 0.5f, 0.f, 6.f)); }
	// il globo sul palmo, con tre scintille che gli girano intorno
	PowerOrb = Part(PowerHand, FVector(4.5f, 0.f, 5.5f));
	PowerGlow.Add(Box(PowerOrb, FVector::ZeroVector, FVector(4.2f, 4.2f, 4.2f), Vein, 0.5f, 0.f, 8.f, FRotator::ZeroRotator, TEXT("Sphere")));
	for (int32 k = 0; k < 3; ++k)
	{
		const float A = k * 2.094f;
		PowerGlow.Add(Box(PowerOrb, FVector(FMath::Cos(A) * 3.6f, FMath::Sin(A) * 3.6f, (k - 1) * 1.2f), FVector(0.8f, 0.8f, 0.8f), Vein, 0.5f, 0.f, 10.f, FRotator::ZeroRotator, TEXT("Sphere")));
	}
	// LE PARTICELLE DEL POTERE (Claude di Simo): dodici puntini di luce che UpdatePowerHand muove
	// in modo diverso per ogni potere (fiamme dalle dita, brina, scariche, insetti, gocce...)
	PowerMotes.Reset();
	for (int32 k = 0; k < 12; ++k)
	{
		PowerMotes.Add(Box(PowerHand, FVector(4.5f, 0.f, 5.5f), FVector(1.f, 1.f, 1.f), Vein, 0.5f, 0.f, 8.f, FRotator::ZeroRotator, TEXT("Sphere")));
	}
	PowerHand->SetRelativeScale3D(FVector(0.6f));   // una mano, non un tronco; (Claude di Manu) i modelli sono gia' mani SINISTRE: niente specchio
	PowerHand->SetVisibility(false, true);
	HandShownPower = -1;
}

void AEyeSurvivor::UpdatePowerHand(float Dt)
{
	if (!PowerHand || !bPowerHand) { return; }
	const float T = GetWorld()->GetTimeSeconds();
	HandRaise = FMath::FInterpTo(HandRaise, 1.f, Dt, 9.f);
	FVector Off = PowerHandRest();
	FRotator Rot(10.f, -14.f, -28.f);
	Off.Z -= (1.f - HandRaise) * 24.f + MeleeUp * 34.f;
	Rot.Pitch -= (1.f - HandRaise) * 40.f;
	// il passo e lo sguardo: come le armi
	Off.Z += FMath::Sin(BobPhase * 2.f) * 0.8f * BobAmount;
	Off.Y += FMath::Sin(BobPhase) * 1.f * BobAmount + SwayLag.X * 0.9f;
	Off.Z += SwayLag.Y * 0.9f;
	Rot.Yaw += SwayLag.X * 1.4f;
	Rot.Pitch += SwayLag.Y * 1.4f;
	Off.Z -= LandDip * 0.08f;
	// il lancio: la mano si spinge avanti e si apre
	// il respiro: la mano non sta mai ferma del tutto
	Off.Z += FMath::Sin(T * 1.7f) * 0.35f;
	Rot.Roll += FMath::Sin(T * 1.1f) * 1.5f;
	// CAMBIO POTERE (Claude di Simo): la mano scende, si chiude a pugno girando, poi si riapre di colpo col potere nuovo
	if (HandShownPower >= 0 && HandShownPower != CurrentPower) { HandRaise = FMath::Min(HandRaise, 0.45f); HandSwap = 1.f; }
	HandSwap = FMath::Max(0.f, HandSwap - Dt * 2.6f);
	const float SwapSpin = FMath::Sin(HandSwap * UE_PI);
	Rot.Roll -= SwapSpin * 80.f;
	Rot.Pitch += SwapSpin * 12.f;
	const float SwapPop = HandSwap > 0.f && HandSwap < 0.45f ? FMath::Sin(HandSwap / 0.45f * UE_PI) : 0.f;   // l'apertura col lampo
	// ogni tanto, ferma, la mano fa un gesto da sola (gira il polso, muove le dita)
	HandIdle += Dt;
	if (HandIdle > 7.f) { HandIdle = 0.f; }
	const float Idle = (HandIdle > 5.6f && CastAnim <= 0.f && HandSwap <= 0.f) ? FMath::Sin((HandIdle - 5.6f) / 1.4f * UE_PI) : 0.f;
	Rot.Roll += Idle * 35.f;
	Rot.Pitch -= Idle * 10.f;
	Off.Z += Idle * 1.5f;
	// il lancio: OGNI POTERE IL SUO GESTO (Ph 0..1; C = 0..1..0; W = la carica all'inizio, F = la spinta, K = il ritorno)
	const float CL = FMath::Max(0.1f, CastLen);
	const float RawCast = EyeMotion::Unit(1.f-CastAnim/CL);
	const float Ph = 0.55f*RawCast+0.45f*EyeMotion::Ease(RawCast);
	const float C = CastAnim > 0.f ? FMath::Sin(Ph * UE_PI) : 0.f;
	const float W = CastAnim > 0.f ? FMath::Sin(FMath::Clamp(Ph / 0.3f, 0.f, 1.f) * UE_PI) : 0.f;
	const float F = CastAnim > 0.f ? FMath::Sin(FMath::Clamp((Ph - 0.2f) / 0.6f, 0.f, 1.f) * UE_PI) : 0.f;
	const float K = CastAnim > 0.f ? FMath::Sin(FMath::Clamp((Ph - 0.65f) / 0.35f, 0.f, 1.f) * UE_PI) : 0.f;
	switch (CurrentPower)
	{
	case EyeItems::P_Eye:   // la mano sale davanti all'occhio, il palmo verso di te, poi si scosta
		Off.Y -= C * 9.f; Off.Z += C * 7.f; Off.X -= C * 3.f; Rot.Pitch -= C * 45.f; Rot.Roll -= C * 50.f; break;
	case EyeItems::P_Blink:   // uno strappo secco: di lato e avanti, come tagliare l'aria
		Off.Y -= F * 15.f; Off.X += F * 7.f - W * 2.f; Rot.Yaw -= F * 50.f; Rot.Roll += F * 30.f; break;
	case EyeItems::P_Stop:   // il palmo in su, si alza, e alla fine la mano si chiude: il tempo e' preso
		Off.Z += C * 8.f; Off.Y -= C * 4.f; Rot.Roll -= C * 85.f; Rot.Pitch -= C * 10.f; Off.Z -= K * 2.f; break;
	case EyeItems::P_Hack:   // punta l'indice, scatta avanti e trema come un segnale
		Off.X += F * 10.f - W * 3.f; Rot.Pitch += F * 6.f; Rot.Yaw -= F * 5.f;
		Rot.Yaw += FMath::Sin(T * 60.f) * F * 3.f; Off.Z += FMath::Sin(T * 47.f) * F * 0.6f; break;
	case EyeItems::P_Bolt:   // l'artiglio si carica indietro e scarica avanti, tutto il braccio trema
		Off.X += F * 13.f - W * 6.f; Off.Z += W * 3.f; Rot.Pitch += -W * 18.f + F * 14.f;
		Off.Y += FMath::Sin(T * 83.f) * (F + W) * 1.1f; Off.Z += FMath::Sin(T * 71.f) * (F + W) * 1.1f; break;
	case EyeItems::P_Fire:   // tira indietro e lancia la palla, poi il braccio segue
		Off.X += -W * 10.f + F * 19.f; Off.Z += W * 8.f - F * 1.f - K * 3.f; Rot.Pitch += -W * 40.f + F * 50.f; Rot.Roll += F * 18.f; Rot.Yaw -= F * 8.f; break;
	case EyeItems::P_Push:   // il palmo dritto avanti con forza, e un contraccolpo
		Off.X += F * 21.f - W * 7.f - K * 4.f; Off.Y -= F * 6.f; Rot.Pitch -= F * 58.f; Rot.Yaw += F * 10.f; break;
	case EyeItems::P_Swarm:   // la mano si apre in su e libera gli insetti con un colpo di dita
		Off.X += F * 8.f; Off.Z += F * 7.f; Rot.Pitch += F * 22.f; Rot.Roll += FMath::Sin(Ph * UE_PI * 3.f) * F * 22.f; break;
	case EyeItems::P_Frost:   // il palmo avanti che spazza da destra a sinistra, come un soffio
		Off.X += F * 14.f; Off.Y += (0.5f - Ph) * F * 18.f; Rot.Pitch -= F * 48.f; Rot.Yaw += (Ph - 0.5f) * F * 50.f; break;
	case EyeItems::P_Vortex:   // un cerchio nell'aria, poi la spinta al centro
	{
		const float A = Ph * 2.f * UE_PI;
		Off.Y += FMath::Sin(A) * W * 7.f; Off.Z += (FMath::Cos(A) - 1.f) * W * 6.f;
		Off.X += F * 14.f; Rot.Roll += C * 70.f; Rot.Pitch += F * 20.f; break;
	}
	case EyeItems::P_Shield:   // la mano si alza, il palmo guarda avanti e tiene
		Off.Z += C * 13.f; Off.Y -= C * 10.f; Rot.Pitch -= C * 72.f; Rot.Roll -= C * 38.f; break;
	case EyeItems::P_Drain:   // allunga la mano, afferra, e strappa indietro
		Off.X += W * 15.f - F * 9.f; Rot.Pitch += W * 12.f - F * 18.f; Off.Z += FMath::Sin(T * 55.f) * F * 0.7f; break;
	default:
		Off.X += C * 10.f; Rot.Pitch += C * 14.f; break;
	}
	// SANGUISUGA in corso: la mano tira indietro e trema
	if (DrainTime > 0.f) { Off.X -= 4.f; Off.Z += FMath::Sin(T * 50.f) * 0.5f; Rot.Pitch -= 10.f; }
	// SCUDO alzato: la mano resta un po' su
	if (ShieldTime > 0.f) { Off.Z += 2.f; Rot.Pitch -= 8.f; }
	MirrorPowerHand(Off, Rot);
	PowerHand->SetRelativeLocationAndRotation(Off, Rot);
	// le dita: ogni potere la sua posa
	float Curl = 20.f, Index = -1.f;
	switch (CurrentPower)
	{
	case EyeItems::P_Eye: Curl = 25.f; break;
	case EyeItems::P_Blink: Curl = 8.f; break;
	case EyeItems::P_Stop: Curl = 35.f; break;
	case EyeItems::P_Hack: Curl = 80.f; Index = 0.f; break;   // l'indice punta
	case EyeItems::P_Bolt: Curl = 45.f + FMath::Sin(T * 40.f) * 4.f; break;   // artiglio che trema
	case EyeItems::P_Fire: Curl = 30.f; break;
	case EyeItems::P_Push: Curl = -5.f; break;   // palmo aperto
	case EyeItems::P_Swarm: Curl = 35.f; break;
	case EyeItems::P_Frost: Curl = 0.f; break;   // aperta, a soffiare
	case EyeItems::P_Vortex: Curl = 55.f + FMath::Sin(T * 5.f) * 10.f; break;   // stringe qualcosa che gira
	case EyeItems::P_Shield: Curl = -8.f; break;
	case EyeItems::P_Drain: Curl = DrainTime > 0.f ? 85.f : 60.f; break;   // pugno che stringe
	default: break;
	}
	Curl *= (1.f - C * 0.8f);
	// alla fine del gesto: il Fermo tempo e la Sanguisuga chiudono il pugno
	if ((CurrentPower == EyeItems::P_Stop || CurrentPower == EyeItems::P_Drain) && Ph > 0.55f && CastAnim > 0.f) { Curl = 85.f; }
	// cambio potere: pugno chiuso mentre gira, poi le dita si spalancano
	Curl = FMath::Lerp(Curl, 88.f, FMath::Clamp((HandSwap - 0.45f) / 0.3f, 0.f, 1.f));
	Curl -= SwapPop * 25.f;
	for (int32 i = 0; i + 1 < PowerFingers.Num() - 1; i += 2)
	{
		const int32 Finger = i / 2;
		float A = (Finger == 0 && Index >= 0.f) ? Index : Curl;
		if (CurrentPower == EyeItems::P_Swarm) { A += FMath::Sin(T * 9.f + Finger * 1.3f) * 12.f; }
		A += Idle * FMath::Sin(T * 12.f + Finger * 1.1f) * 25.f;   // il gesto da sola: le dita a onda
		if (PowerFingers[i]) { PowerFingers[i]->SetRelativeRotation(FRotator(A, 0.f, 0.f)); }
		if (PowerFingers[i + 1]) { PowerFingers[i + 1]->SetRelativeRotation(FRotator(A * 0.9f, 0.f, 0.f)); }
	}
	// (Claude di Manu) il pollice: prima restava dritto e storto; ora si piega sul palmo quando le dita si chiudono
	if (PowerFingers.Num() > 0 && PowerFingers.Last())
	{
		const float Tc = FMath::Clamp(Curl, -10.f, 90.f);
		PowerFingers.Last()->SetRelativeRotation(FRotator(10.f + Tc * 0.35f, -45.f + Tc * 0.5f, -20.f));
	}
	// il colore e la luce: pronto = brilla e pulsa, in ricarica = fioco
	const FLinearColor PC = EyeItems::PowerColor(CurrentPower);
	const bool bReady = CanAffordPower(CurrentPower);
	const float Pulse = 0.75f + 0.25f * FMath::Sin(T * 6.f);
	const float Em = (bReady ? 1.4f : 0.25f) * Pulse + C * 6.f + SwapPop * 8.f;
	for (UStaticMeshComponent* G : PowerGlow)
	{
		if (G) { G->SetCustomPrimitiveDataVector4(0, FVector4(PC.R, PC.G, PC.B, Em)); }
	}
	if (PowerOrb)
	{
		const float S = (bReady ? 1.f : 0.45f) * (0.9f + 0.12f * FMath::Sin(T * 9.f)) + C * 0.9f + SwapPop * 0.15f;
		PowerOrb->SetRelativeScale3D(FVector(S * (HandSwap > 0.45f ? 0.3f : 1.f)));
		PowerOrb->SetRelativeRotation(FRotator(0.f, T * 260.f, T * 90.f));
	}
	// (Claude di Manu) in campagna il fuoco in mano e' una fiamma vera: lingue che salgono dal palmo (M_FiammaMano, Tools/build_fiamma_mano.py)
	const bool bFlame = CurrentPower == EyeItems::P_Fire && EyeStory::Active() && PowerOrb && PowerHand && PowerHand->IsVisible() && ViewRoot && !ViewRoot->bHiddenInGame;
	{
		static TWeakObjectPtr<UStaticMeshComponent> Fire;   // (solo chi gioca qui ha le mani in vista)
		static TWeakObjectPtr<UMaterialInstanceDynamic> FireMat;
		if (bFlame && (!Fire.IsValid() || Fire->GetOwner() != this || Fire->GetAttachParent() != PowerOrb))
		{
			if (Fire.IsValid()) { Fire->DestroyComponent(); }
			UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
			M->SetupAttachment(PowerOrb);
			M->SetUsingAbsoluteLocation(true); M->SetUsingAbsoluteRotation(true); M->SetUsingAbsoluteScale(true);
			M->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCastShadow(false);
			M->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
			M->RegisterComponent();
			FireMat = M->CreateDynamicMaterialInstance(0, EyeAssets::Material(TEXT("M_FiammaMano")));
			Fire = M;
			UE_LOG(LogTemp, Display, TEXT("EyeFiamma: accesa, %s, %s, visibile %d, nascosta %d"), *GetNameSafe(M->GetMaterial(0)), *GetNameSafe(M->GetMaterial(0) ? M->GetMaterial(0)->GetMaterial() : nullptr), M->IsVisible(), M->bHiddenInGame);
		}
		if (Fire.IsValid() && Fire->IsVisible() != bFlame) { Fire->SetVisibility(bFlame); }
		if (bFlame && FireMat.IsValid() && Camera)
		{
			PowerOrb->SetRelativeScale3D(PowerOrb->GetRelativeScale3D() * 0.3f);   // il cuore resta dentro
			const float Hot = (bReady ? 1.f : 0.5f) * (HandSwap > 0.45f ? 0.3f : 1.f) * (0.94f + 0.06f * FMath::Sin(T * 13.f)) + C * 0.7f;
			const FVector Half = FVector(3.7f, 3.7f, 6.4f) * Hot, At = PowerOrb->GetComponentLocation() + FVector(0.f, 0.f, Half.Z * 0.76f), Eye = Camera->GetComponentLocation() - At;
			Fire->SetWorldLocationAndRotation(At, FQuat::Identity);
			Fire->SetWorldScale3D(Half / 50.f);
			FireMat->SetVectorParameterValue(TEXT("Occhio"), FLinearColor(Eye.X / Half.X, Eye.Y / Half.Y, Eye.Z / Half.Z, 0.f));
			FireMat->SetVectorParameterValue(TEXT("Scala"), FLinearColor(Half.X, Half.Y, Half.Z, 0.f));
			FireMat->SetScalarParameterValue(TEXT("Forza"), (bReady ? 3.f : 1.2f) + C * 5.f);
		}
	}
	// LE PARTICELLE DEL POTERE sulla mano: ognuno il suo modo di vivere
	{
		auto Rn = [](float S) { return FMath::Frac(FMath::Sin(S * 12.9898f + 78.233f) * 43758.5453f); };
		const FVector Orb(4.5f, 0.f, 5.5f);
		const int32 NM = PowerMotes.Num();
		for (int32 k = 0; k < NM; ++k)
		{
			UStaticMeshComponent* M = PowerMotes[k];
			if (!M) { continue; }
			const float Fk = (float)k;
			const FVector Tip(10.5f, -2.85f + (k % 4) * 1.9f, 0.6f);   // la punta di un dito
			const float Life = FMath::Frac(T * 1.6f + Rn(Fk) );
			FVector Pos = Orb;
			float Sz = 0.8f;
			FLinearColor MC = PC;
			float ME = 6.f;
			switch (CurrentPower)
			{
			case EyeItems::P_Fire:   // fiamme che salgono dalle dita e dal globo, da gialle a rosse
			{
				const float L = FMath::Frac(T * 2.2f + Rn(Fk));
				const FVector Base = k < 8 ? Tip : Orb + FVector(Rn(Fk + 3.f) * 2.f - 1.f, Rn(Fk + 5.f) * 2.f - 1.f, 0.f);
				Pos = Base + FVector(L * 1.5f, FMath::Sin(T * 9.f + Fk) * 0.8f * L, 1.f + L * 9.f);
				Sz = ((1.f - L) * 1.4f + 0.2f) * (bFlame ? 0.28f : 1.f);   // con la fiamma vera restano solo le faville
				MC = FMath::Lerp(FLinearColor(1.f, 0.85f, 0.3f), FLinearColor(1.f, 0.15f, 0.02f), L);
				ME = 14.f * (1.f - L) + 2.f;
				break;
			}
			case EyeItems::P_Frost:   // cristalli fermi sulle nocche e sulle dita, e brina che cade
				if (k < 7)
				{
					Pos = FVector(2.f + (k % 4) * 2.3f, -3.f + (k % 4) * 1.9f, 2.f + (k / 4) * 0.6f);
					Sz = 1.f + 0.3f * FMath::Sin(T * 3.f + Fk);
					MC = FLinearColor(0.8f, 0.95f, 1.f);
					ME = 3.f + 3.f * FMath::Pow(0.5f + 0.5f * FMath::Sin(T * 5.f + Fk * 2.f), 4.f);   // luccicano
				}
				else
				{
					const float L = FMath::Frac(T * 0.7f + Rn(Fk));
					Pos = Tip + FVector(L * 2.f, FMath::Sin(T * 2.f + Fk) * 1.5f, -L * 8.f);
					Sz = 0.5f; MC = FLinearColor(0.85f, 0.95f, 1.f); ME = 4.f * (1.f - L);
				}
				break;
			case EyeItems::P_Bolt:   // scariche che saltano fra le dita a scatti
			{
				const float Seed = FMath::FloorToFloat(T * 18.f) + Fk * 7.f;
				const FVector A = FVector(10.5f, -2.85f + FMath::FloorToFloat(Rn(Seed) * 4.f) * 1.9f, 0.6f);
				const FVector B = FVector(10.5f, -2.85f + FMath::FloorToFloat(Rn(Seed + 1.f) * 4.f) * 1.9f, 0.6f);
				Pos = FMath::Lerp(A, B, Rn(Seed + 2.f)) + FVector(Rn(Seed + 3.f) * 3.f - 1.5f, 0.f, Rn(Seed + 4.f) * 3.f);
				Sz = Rn(Seed + 5.f) > 0.3f ? 0.9f : 0.f;
				MC = FLinearColor(0.75f, 0.9f, 1.f); ME = 18.f;
				break;
			}
			case EyeItems::P_Eye:   // tre anelli di luce che girano intorno al globo come un occhio
			{
				const float A = T * 2.f + Fk / NM * 2.f * UE_PI;
				Pos = Orb + FVector(FMath::Cos(A) * 4.5f, FMath::Sin(A) * 4.5f * 0.5f, FMath::Sin(A) * 1.5f);
				Sz = 0.45f; ME = 5.f + 4.f * FMath::Sin(T * 3.f);
				break;
			}
			case EyeItems::P_Blink:   // scie di luce che restano indietro
			{
				const float L = FMath::Frac(T * 2.5f + Rn(Fk));
				Pos = FVector(6.f - L * 22.f, (Rn(Fk + 1.f) - 0.5f) * 8.f, (Rn(Fk + 2.f) - 0.3f) * 6.f);
				Sz = (1.f - L) * 0.9f; MC = FLinearColor(0.8f, 0.95f, 1.f); ME = 10.f * (1.f - L);
				break;
			}
			case EyeItems::P_Stop:   // le tacche di un orologio che gira piano intorno al polso
			{
				const float A = Fk / NM * 2.f * UE_PI + T * 0.4f;
				Pos = FVector(-4.5f, FMath::Cos(A) * 6.f, FMath::Sin(A) * 6.f - 0.6f);
				Sz = k == 0 ? 0.9f : 0.45f; ME = k == 0 ? 12.f : 4.f;
				break;
			}
			case EyeItems::P_Hack:   // cubetti verdi che girano intorno all'indice e lampeggiano
			{
				const float A = T * 4.f + Fk / NM * 2.f * UE_PI;
				Pos = FVector(10.5f + (Fk / NM) * 4.f, -2.85f + FMath::Cos(A) * 1.8f, 0.6f + FMath::Sin(A) * 1.8f);
				Sz = Rn(Fk + FMath::FloorToFloat(T * 10.f)) > 0.35f ? 0.45f : 0.f; MC = FLinearColor(0.3f, 1.f, 0.45f); ME = 9.f;
				break;
			}
			case EyeItems::P_Push:   // anelli che si allargano dal palmo
			{
				const float L = FMath::Frac(T * 1.2f + (k / 6) * 0.5f);
				const float A = (k % 6) / 6.f * 2.f * UE_PI;
				Pos = Orb + FVector(L * 4.f, FMath::Cos(A) * (1.f + L * 6.f), FMath::Sin(A) * (1.f + L * 6.f));
				Sz = 0.5f; ME = 8.f * (1.f - L);
				break;
			}
			case EyeItems::P_Swarm:   // insetti che ronzano intorno alla mano
			{
				const float A = T * (3.f + Rn(Fk) * 3.f) + Rn(Fk + 1.f) * 6.28f;
				Pos = Orb + FVector(FMath::Sin(A) * 7.f, FMath::Cos(A * 1.3f) * 6.f, FMath::Sin(A * 2.1f) * 3.f + 1.f);
				Sz = 0.45f; MC = FLinearColor(PC.R * 0.8f, PC.G, PC.B * 0.4f); ME = 3.f;
				break;
			}
			case EyeItems::P_Vortex:   // una spirale che si stringe verso il globo
			{
				const float L = FMath::Frac(T * 0.9f + Fk / NM);
				const float A = L * 4.f * UE_PI + T * 3.f;
				Pos = Orb + FVector(FMath::Cos(A) * (1.f - L) * 7.f, FMath::Sin(A) * (1.f - L) * 7.f, (1.f - L) * 1.5f);
				Sz = 0.3f + L * 0.6f; ME = 4.f + L * 10.f;
				break;
			}
			case EyeItems::P_Shield:   // un esagono di luce che gira davanti al palmo
			{
				const int32 Side = k % 6;
				const float L = (k / 6) * 0.5f + 0.25f;
				const float A0 = Side / 6.f * 2.f * UE_PI + T * 0.6f, A1 = (Side + 1) / 6.f * 2.f * UE_PI + T * 0.6f;
				const FVector P0(0.f, FMath::Cos(A0) * 7.f, FMath::Sin(A0) * 7.f), P1(0.f, FMath::Cos(A1) * 7.f, FMath::Sin(A1) * 7.f);
				Pos = Orb + FVector(3.f, 0.f, 0.f) + FMath::Lerp(P0, P1, L);
				Sz = 0.45f; ME = 5.f + 5.f * FMath::Pow(0.5f + 0.5f * FMath::Sin(T * 4.f + Side), 3.f);
				break;
			}
			case EyeItems::P_Drain:   // gocce rosse che colano dalle dita
			{
				const float L = FMath::Frac(T * 1.1f + Rn(Fk));
				Pos = Tip + FVector(-1.f, 0.f, -0.5f - L * L * 10.f);
				Sz = 0.55f * (1.f - L * 0.5f); MC = FLinearColor(0.9f, 0.03f, 0.06f); ME = 5.f;
				break;
			}
			default:
				Pos = Orb + FVector(FMath::Cos(Life * 6.28f) * 3.f, FMath::Sin(Life * 6.28f) * 3.f, 0.f);
				break;
			}
			// cambio potere: le particelle esplodono fuori dal globo e tornano
			Pos = Orb + (Pos - Orb) * (1.f + SwapPop * 1.1f);
			if (HandSwap > 0.45f) { Sz = 0.f; }   // a pugno chiuso spariscono
			// durante il lancio si accendono di piu'
			ME *= 1.f + C * 1.5f;
			if (!bReady) { ME *= 0.3f; }
			M->SetRelativeLocation(Pos);
			M->SetRelativeScale3D(FVector(FMath::Max(Sz, 0.f) * 0.016f));
			M->SetCustomPrimitiveDataVector4(0, FVector4(MC.R, MC.G, MC.B, ME));
		}
	}
	HandShownPower = CurrentPower;
}

void AEyeSurvivor::RefreshViewModel()
{
	if (!ViewRoot) { return; }
	const bool bShow = !Driving.IsValid() && !IsTankGunner() && !bDead && !EyeStory::Bare() && (NoGuns() || !(LostLimbs & EyeLimb::ArmR)) && !bShipEditing && !bSwarm;   // senza braccio destro l'arma e' caduta
	ViewRoot->SetVisibility(bShow, false);
	for (int32 i = 0; i < NumGuns; ++i)
	{
		if (!Guns[i].Model) { continue; }
		if (NoGuns()) { Guns[i].Model->SetVisibility(false, true); EyeBlocks::Sleep(Guns[i].Model); continue; }   // (Claude di Simo) solo i Seguaci hanno armi
		Guns[i].Model->SetVisibility(bShow && i == Current && !bPowerHand, true);
		// (Claude di Manu) le armi nello zaino dormono: erano cinquecento pezzi portati dietro alla testa a ogni fotogramma
		if (i == Current) { EyeBlocks::Wake(Guns[i].Model); } else { EyeBlocks::Sleep(Guns[i].Model); }
	}
	if (MuzzleLight) { MuzzleLight->SetVisibility(bShow); }
	if (PowerHand) { PowerHand->SetVisibility(bShow && bPowerHand, true); }   // la mano del potere al posto dell'arma
	// (Claude di Manu) chi guida non aggiorna il corpo a corpo: le falci del Fnord restavano davanti alla faccia, anche vedendo il mezzo da fuori
	if (Driving.IsValid()) { for (USceneComponent* E : Extra) { if (E) { E->SetVisibility(false, true); } } }
	// tutto cio' che pende dalla camera (armi, mani, scarpone, braccio delle granate) si disegna in
	// prima persona: campo visivo suo e profondita' schiacciata verso l'occhio, cosi' non entra mai nei muri
	TArray<USceneComponent*> Kids;
	Camera->GetChildrenComponents(true, Kids);
	for (USceneComponent* K : Kids)
	{
		if (UPrimitiveComponent* Pm = Cast<UPrimitiveComponent>(K))
		{
			if (Pm->FirstPersonPrimitiveType != EFirstPersonPrimitiveType::FirstPerson) { Pm->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson); }
		}
	}
	Camera->SetEnableFirstPersonFieldOfView(true);
	Camera->SetEnableFirstPersonScale(true);
	Camera->SetFirstPersonFieldOfView(GunFov);
	Camera->SetFirstPersonScale(0.22f);
	if (bRigOut) { PaintRig(); }
}

// ----------------------------------------------------------------------
// Il corpo: forme tonde (cilindri, sfere), giunture che si piegano
// ----------------------------------------------------------------------
void AEyeSurvivor::BuildBody()
{
	BuildTag = 3;   // FAZIONI: i pezzi del corpo
	const FLinearColor Pants(0.085f, 0.08f, 0.062f);
	const FLinearColor PantsDark(0.05f, 0.047f, 0.038f);
	const FLinearColor BootC(0.06f, 0.042f, 0.028f);
	const FLinearColor Sole(0.01f, 0.01f, 0.01f);
	const FLinearColor Strap(0.02f, 0.018f, 0.014f);
	const FLinearColor Buckle(0.25f, 0.22f, 0.15f);
	const FLinearColor Skin(0.32f, 0.2f, 0.14f);
	const FLinearColor Vest(0.035f, 0.04f, 0.03f);
	const FLinearColor Pad(0.02f, 0.02f, 0.022f);

	BodyRoot = Part(RootComponent, FVector(-9.f, 0.f, 0.f));
	BodyLegs = Part(BodyRoot, FVector::ZeroVector);
	BodyPelvis = Part(BodyRoot, FVector(0, 0, 96.f));
	// il bacino: pantaloni, cintura con fibbia, tasche e fondina
	Box(BodyPelvis, FVector(0, 0, 0), FVector(26, 34, 22), Pants, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(BodyPelvis, FVector(0, 0, 6), FVector(24, 34, 14), Pants, 0.9f, 0.f, 0.f, FRotator(0, 0, 0), TEXT("Cylinder"));
	Box(BodyPelvis, FVector(0, 0, 10), FVector(25, 35.5f, 5), Strap, 0.6f, 0.1f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(BodyPelvis, FVector(12.4f, 0, 10), FVector(1.5f, 6, 4), Buckle, 0.3f, 0.9f);
	Box(BodyPelvis, FVector(6, -15, 6), FVector(9, 5, 9), Strap, 0.7f);                     // tasca sinistra
	Box(BodyPelvis, FVector(-4, 17, 0), FVector(14, 5, 18), Strap, 0.7f, 0.f, 0.f, FRotator(-8, 0, 0));   // fondina
	Box(BodyPelvis, FVector(-4, 18.5f, 6), FVector(8, 3, 6), GunMetal, 0.4f, 0.8f);

	for (int32 s = 0; s < 2; ++s)
	{
		const float Y = s == 0 ? -10.f : 10.f;
		BodyHip[s] = Part(BodyPelvis, FVector(0, Y, -4.f));
		// la coscia: un cilindro che si stringe al ginocchio, con la tasca cargo
		Box(BodyHip[s], FVector(0, 0, -21.f), FVector(16, 16, 44), Pants, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(BodyHip[s], FVector(0, 0, -2.f), FVector(17, 17, 12), Pants, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(BodyHip[s], FVector(1, (s == 0 ? -8.f : 8.f), -22.f), FVector(11, 4, 13), PantsDark, 0.9f);
		Box(BodyHip[s], FVector(1, (s == 0 ? -10.f : 10.f), -18.f), FVector(10, 1, 2), Strap, 0.8f);
		BodyKnee[s] = Part(BodyHip[s], FVector(0, 0, -44.f));
		Box(BodyKnee[s], FVector(0, 0, 0), FVector(14, 14, 14), Pants, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(BodyKnee[s], FVector(6.5f, 0, -1.f), FVector(5, 12, 13), Pad, 0.5f, 0.1f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));   // ginocchiera
		// lo stinco, con lo stivale alto
		Box(BodyKnee[s], FVector(0, 0, -20.f), FVector(13, 13, 40), Pants, 0.9f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(BodyKnee[s], FVector(0, 0, -33.f), FVector(14.5f, 14.5f, 16), BootC, 0.6f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		for (int32 k = 0; k < 3; ++k) { Box(BodyKnee[s], FVector(7.f, 0, -28.f - k * 4.f), FVector(1.f, 8, 1.f), Strap, 0.8f); }   // lacci
		BodyAnkle[s] = Part(BodyKnee[s], FVector(0, 0, -42.f));
		// il piede: tomaia tonda, punta, suola spessa, tacco
		Box(BodyAnkle[s], FVector(5, 0, -3.f), FVector(26, 12.5f, 10), BootC, 0.55f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(BodyAnkle[s], FVector(3, 0, -1.f), FVector(16, 13, 10), BootC, 0.55f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(BodyAnkle[s], FVector(5.5f, 0, -8.f), FVector(29, 13.5f, 3.5f), Sole, 0.95f);
		Box(BodyAnkle[s], FVector(-6, 0, -6.f), FVector(8, 12.5f, 3), Sole, 0.95f);
	}

	// dal busto in su: non lo vedi (sta dietro l'occhio) ma fa l'ombra
	BodyTorso = Part(BodyPelvis, FVector(0, 0, 14.f));
	Box(BodyTorso, FVector(0, 0, 22), FVector(26, 40, 46), Sleeve, 0.95f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(BodyTorso, FVector(0, 0, 44), FVector(26, 44, 18), Sleeve, 0.95f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(BodyTorso, FVector(3, 0, 22), FVector(27, 36, 34), Vest, 0.8f);                       // il giubbotto tattico
	for (int32 k = -1; k <= 1; ++k) { Box(BodyTorso, FVector(16, k * 10.f, 14), FVector(5, 8, 11), Strap, 0.75f); }   // caricatori
	Box(BodyTorso, FVector(-20, 0, 26), FVector(14, 32, 38), Strap, 0.85f, 0.f, 0.f, FRotator(4, 0, 0));   // lo zaino
	Box(BodyTorso, FVector(-28, 0, 12), FVector(12, 34, 12), PantsDark, 0.9f, 0.f, 0.f, FRotator(0, 0, 90), TEXT("Cylinder"));   // il sacco a pelo
	Box(BodyTorso, FVector(0, 0, 56), FVector(11, 11, 10), Skin, 0.7f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // collo
	Box(BodyTorso, FVector(1, 0, 71), FVector(21, 19, 24), Skin, 0.7f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));     // testa
	Box(BodyTorso, FVector(-1, 0, 77), FVector(23, 21, 15), Vest, 0.8f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));    // berretto
	for (int32 s = 0; s < 2; ++s)
	{
		// le braccia che tengono l'arma (per l'ombra): spalla, gomito, mano
		const float Y = s == 0 ? -21.f : 21.f;
		BodyArm[s] = Part(BodyTorso, FVector(0, Y, 44), FRotator(s == 0 ? 60.f : 35.f, s == 0 ? 25.f : -15.f, 0.f));
		Box(BodyArm[s], FVector(0, 0, 0), FVector(14, 14, 14), Sleeve, 0.95f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(BodyArm[s], FVector(0, 0, -15), FVector(12, 12, 30), Sleeve, 0.95f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		USceneComponent* Elbow = Part(BodyArm[s], FVector(0, 0, -30), FRotator(s == 0 ? 40.f : 60.f, 0, 0));
		Box(Elbow, FVector(0, 0, -13), FVector(10, 10, 28), Sleeve, 0.95f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(Elbow, FVector(0, 0, -29), FVector(9, 8, 10), Glove, 0.85f, 0.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	Box(BodyTorso, FVector(40, 6, 30), FVector(70, 5, 8), GunMetal, 0.4f, 0.8f);            // l'arma (solo ombra)

	// ombre per tutto; il busto in su non lo vede chi lo indossa
	TArray<USceneComponent*> Kids;
	BodyRoot->GetChildrenComponents(true, Kids);
	TArray<USceneComponent*> Upper;
	BodyTorso->GetChildrenComponents(true, Upper);
	{
		// anche la cintura e il bacino (visti da sopra sono solo una macchia): restano le gambe
		TArray<USceneComponent*> Pel;
		BodyPelvis->GetChildrenComponents(false, Pel);
		for (USceneComponent* K : Pel) { if (Cast<UPrimitiveComponent>(K)) { Upper.Add(K); } }
	}
	for (USceneComponent* K : Kids)
	{
		if (UPrimitiveComponent* Pm = Cast<UPrimitiveComponent>(K))
		{
			Pm->SetCastShadow(true);
			if (Upper.Contains(K))
			{
				Pm->SetOwnerNoSee(true);
				Pm->bCastHiddenShadow = true;
			}
		}
	}
	BuildTag = 0;
	ApplyOutfit();
}

void AEyeSurvivor::UpdateBody(float Dt)
{
	const bool bWallPose=Faction==2 && FactionMove==3 && !bDead && !bRiding && !Driving.IsValid();
	FirstMotion.Update(Dt,Vel.Z,!MoveState.bGround,bWallPose,bSprinting);
	if (!BodyRoot) { return; }
	const bool bShow = !bDead && !Driving.IsValid() && bWorldReady && !bThirdShown && !bCockpitCam && !bSeatCam;   // in terza persona si vede il corpo intero
	const bool bOldLegs = bShow && !Avatar.HasModels();   // (Claude di Manu) coi modelli si vede il corpo vero (UpdateSelfBody)
	if (BodyRoot->IsVisible() != bOldLegs)
	{
		BodyRoot->SetVisibility(bOldLegs, true);
		// anche l'ombra del busto (che fa ombra pur essendo nascosto a chi lo indossa) se ne va con il corpo
		TArray<USceneComponent*> Kids;
		BodyRoot->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids) { if (UPrimitiveComponent* Pm = Cast<UPrimitiveComponent>(K)) { Pm->SetCastShadow(false); } }
	}
	if (!bShow) { return; }
	// l'ombra la fa il corpo vero (UpdateSelfBody): qui restano solo le gambe che si vedono guardando in giu'
	if ((BodyQuiet -= Dt) <= 0.f)
	{
		BodyQuiet = 1.f;
		TArray<USceneComponent*> Kids;
		BodyRoot->GetChildrenComponents(true, Kids);
		for (USceneComponent* K : Kids)
		{
			UPrimitiveComponent* Pm = Cast<UPrimitiveComponent>(K);
			if (!Pm) { continue; }
			if (Pm->CastShadow) { Pm->SetCastShadow(false); }
			if (Pm->bOwnerNoSee && !Pm->bHiddenInGame) { Pm->SetHiddenInGame(true); }
		}
	}

	// la velocita' nel riferimento del corpo
	const FRotator R(0.f, Yaw, 0.f);
	const FVector Fwd = R.Vector(), Right = FRotationMatrix(R).GetUnitAxis(EAxis::Y);
	const FVector H(Vel.X, Vel.Y, 0.f);
	const float Spd = bWallPose ? float(Vel.Size()) : MoveState.bGround ? float(H.Size()) : 0.f;
	const float VF = FVector::DotProduct(H, Fwd), VR = FVector::DotProduct(H, Right);
	// le gambe vanno nella direzione del passo (di lato si gira il bacino, all'indietro si cammina all'indietro)
	float TargetYaw = 0.f;
	if (Spd > 60.f)
	{
		TargetYaw = FMath::RadiansToDegrees(FMath::Atan2(VR, FMath::Abs(VF) + 1.f)) * (VF < -20.f ? -1.f : 1.f);
		TargetYaw = FMath::Clamp(TargetYaw, -65.f, 65.f);
	}
	LegYaw = FMath::FInterpTo(LegYaw, TargetYaw, Dt, 8.f);
	const float Dir = VF < -20.f ? -1.f : 1.f;
	// la falcata segue la strada fatta (cosi' i piedi non pattinano)
	const float RunMix = EyeMotion::Ease((Spd-230.f)/530.f);
	const float Travel = FMath::Lerp(30.f,49.f,RunMix)*FMath::Clamp(Spd/250.f,0.f,1.f);
	if (Spd>1.f) { LegPhase += Dt*PI*FMath::Min(Spd/(2.f*FMath::Max(Travel*(1.f-0.62f*EyeMotion::Unit(BodyCrouch)),1.f)),8.f); }
	LegAmp = FMath::Lerp(LegAmp, Travel/49.f,EyeMotion::Blend(15.f,Dt));
	AirPose = FMath::Lerp(AirPose,MoveState.bGround?0.f:1.f,EyeMotion::Blend(17.f,Dt));
	BodyCrouch = FMath::FInterpTo(BodyCrouch, bSliding ? 2.f : (bCrouched ? 1.f : 0.f), Dt, 10.f);

	const float C = FMath::Min(BodyCrouch, 1.f), SL = FMath::Max(BodyCrouch - 1.f, 0.f);
	const float Ground = (1.f-AirPose)*(1.f-SL);
	const float Reach = 49.f*LegAmp*(1.f-0.62f*C)*Ground;
	const float Planted = EyeMotion::Support(LegPhase)*Reach;
	const float Height = FMath::Sqrt(84.f*84.f-Planted*Planted) - 31.f*C - 30.f*SL - 5.f*AirPose - 11.f*FirstMotion.Landing;
	const float Shift = 2.8f*LegAmp*FMath::Cos(LegPhase)*Ground;
	{
		// (Astra) il ragno sul muro: il corpo si appoggia alla facciata
		const FQuat WallTilt = FQuat::Slerp(FQuat::Identity,FRotator(90.f,SurfaceYaw,0.f).Quaternion(),FirstMotion.Wall);
		const FVector Pivot(0.f,0.f,76.f);
		const FVector OnWall = FRotator(0.f,SurfaceYaw,0.f).Vector()*(SurfaceReach-76.f);
		BodyRoot->SetRelativeLocationAndRotation(FMath::Lerp(FVector(-9.f,0.f,0.f),OnWall,FirstMotion.Wall)+Pivot-WallTilt.RotateVector(Pivot),WallTilt);
	}
	BodyPelvis->SetRelativeLocation(FVector(0.f,Shift,Height+13.75f));
	BodyPelvis->SetRelativeRotation(FRotator(0.f,LegYaw,0.f));
	BodyTorso->SetRelativeRotation(FRotator(-(8.f*C+6.f*RunMix),-LegYaw,-Shift*0.45f));
	for (int32 s=0; s<2; ++s)
	{
		const EyeMotion::FStep Foot = EyeMotion::Step(LegPhase+s*PI);
		const float KickPose = s==1 ? EyeMotion::Gesture(1.f-KickTime/0.55f,0.28f) : 0.f;
		const float Lift = Foot.Lift*LegAmp*Ground*(14.f+13.f*RunMix);
		const EyeMotion::FLeg Leg = EyeMotion::Solve(Foot.Reach*Reach*Dir+AirPose*(s?8.f:23.f*(0.5f+FirstMotion.Rise)),Height-Lift-AirPose*(4.f+12.f*FirstMotion.Rise),44.f,42.f);
		const float Hip = FMath::Lerp(FMath::Lerp(Leg.Hip,79.f,SL),89.f,KickPose);
		const float Knee = FMath::Lerp(FMath::Lerp(Leg.Knee,-16.f,SL),-9.f,KickPose);
		BodyHip[s]->SetRelativeRotation(FRotator(Hip,0.f,0.f));
		BodyKnee[s]->SetRelativeRotation(FRotator(Knee,0.f,0.f));
		BodyAnkle[s]->SetRelativeRotation(FRotator(Leg.Ankle*Ground*(1.f-KickPose)-9.f*Foot.Lift*LegAmp,0.f,0.f));
	}
	// (Claude di Manu) il ragno Fnord in prima persona: sei zampe, tre per lato a passo alterno (come FEyeAvatar)
	if (FpSpiderLegs.Num() == 6)
	{
		static const float A[3] = { 50.f, 92.f, 138.f };
		for (int32 i = 0; i < 6; ++i)
		{
			USceneComponent* J = FpSpiderLegs[i].Get();
			if (!J) { continue; }
			const int32 sd = i < 3 ? -1 : 1, k = i % 3;
			const float P = LegPhase * 1.6f + ((k + (sd > 0 ? 1 : 0)) % 2) * PI;
			const float Sw = FMath::Sin(P) * 16.f * LegAmp, Up = FMath::Max(0.f, FMath::Cos(P)) * 14.f * LegAmp + C * 14.f;
			J->SetRelativeRotation(FRotator(Up, sd * (A[k] + (k % 2 ? 6.f : -6.f)) - Sw * sd, 0.f));
		}
	}
}

// PROVA (Claude di Simo) -EyeDuoTest: le novita' in due (chi ospita "/Game/Maps/Terra?listen" -nosteam, chi entra 127.0.0.1 -nosteam).
// Chi entra chiama la navetta; chi ospita le spara col cannone (lo scudo di chi entra deve calare); chi ospita fa crollare un
// palazzo (chi entra conta i pezzi che vede cadere); chi entra apre la pausa (il mondo di chi ospita NON deve fermarsi);
// tutti e due scrivono chi vedono (lista amici) e la battaglia della citta'.
void AEyeSurvivor::UpdateDuoTest()
{
	static const bool bDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeDuoTest"));
	if (!bDuo || bRemote || !IsReady() || bDead) { return; }
	static float DT = 0.f, LogT = 0.f;
	static int32 Ph = 0, MaxFalling = 0;
	const float Dt = GetWorld()->GetDeltaSeconds();
	DT += Dt;
	LogT += Dt;
	const bool bHost = HasAuthority();
	const TCHAR* Who = bHost ? TEXT("OSPITE") : TEXT("OSPITE-NO");
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	if (VW) { MaxFalling = FMath::Max(MaxFalling, VW->GetFallingCount()); }
	auto Shot = [Who](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Duo_%s_%s"), Name, Who), true, false); };
	if (LogT > 5.f)
	{
		LogT = 0.f;
		int32 Others = 0, Marker = 0;
		for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It) { if (*It != this && It->IsRemoteCopy()) { ++Others; Marker += (It->GetFaction() == GetFaction() || EyeFriendList::IsMarked(EyeNet::NameOf(*It))) ? 1 : 0; } }
		const AEyeNetState* NS = AEyeNetState::Get(this);
		int32 Wings = 0;
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It) { ++Wings; }
		AEyeWingShip* MyW = AEyeWingShip::Mine(this);
		// (Claude di Simo) LA FOLLA IN DUE: quanti soldati attorno a chi entra, visti da tutti e due
		{
			FVector Guest = GetActorLocation();
			if (bHost) { for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It) { if (*It != this && It->IsRemoteCopy()) { Guest = It->GetActorLocation(); } } }
			if (const AEyeHorde* Hd = AEyeHorde::Get(this))
			{
				int32 Sd[4], SdN[4];
				const int32 Far = Hd->CountNear(Guest, 15000.f, Sd), Near = Hd->CountNear(Guest, 5000.f, SdN);
				UE_LOG(LogTemp, Display, TEXT("EyeDuoHorde: %s t=%.0f attorno a chi entra: entro 150 m %d (fazioni %d/%d/%d), entro 50 m %d; usati %d, ultimo pacchetto %.1f s fa"), Who, DT, Far, Sd[0], Sd[1], Sd[2], Near, Hd->CountUsed(), Hd->GetTime() - Hd->LastPacket);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeDuoTest: %s t=%.0f altri %d (col segno %d) navette %d, la mia scudo %.0f scafo %.0f; battaglie citta' %d; pezzi che cadono (max) %d; pausa %d; modelli nave %d stile %d"),
			Who, DT, Others, Marker, Wings, MyW ? MyW->GetShield() : -1.f, MyW ? MyW->GetHull() : -1.f, NS ? NS->Conquest.Rounds.Num() : -1, MaxFalling, UGameplayStatics::IsGamePaused(this) ? 1 : 0, AEyeTerraBase::Get(this) ? AEyeTerraBase::Get(this)->GetMountPartCount() : -1, AEyeTerraBase::Get(this) ? AEyeTerraBase::Get(this)->GetAutoStyle() : -1);
	}
	if (bHost)
	{
		// i colpi alla navetta dell'altro
		if (Ph == 0 && DT > 45.f)
		{
			static float Next = 0.f;
			AEyeWingShip* Mine = AEyeWingShip::Mine(this);
			AEyeWingShip* Other = nullptr;
			for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It) { if (*It != Mine) { Other = *It; } }
			if (Other && DT > Next)
			{
				Next = DT + 0.6f;
				const FVector To = Other->GetPos();
				const FVector From = To + FVector(2500.f, 1200.f, 300.f);
				if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this)) { Sp->FireCannonball(From, (To - From).GetSafeNormal() * 9000.f, true); }
			}
			if (DT > 52.f) { Ph = 1; UE_LOG(LogTemp, Display, TEXT("EyeDuoTest: OSPITE ho sparato alla navetta dell'altro: %s"), Other ? TEXT("trovata") : TEXT("NON trovata")); }
		}
		else if (Ph == 1 && DT > 58.f && VW)
		{
			const int32 N = VW->DebugBlowGroundFloor(GetActorLocation());
			UE_LOG(LogTemp, Display, TEXT("EyeDuoTest: OSPITE palazzo di %d blocchi senza piano terra"), N);
			Ph = 2;
		}
		else if (Ph == 2 && DT > 64.f) { Shot(TEXT("Crollo")); Ph = 3; }
		else if (Ph == 3 && DT > 100.f) { FPlatformMisc::RequestExit(false); Ph = 9; }
	}
	else
	{
		static bool bEdited = false;
		if (!bEdited && DT > 20.f) { bEdited = true; if (AEyeTerraBase* B = AEyeTerraBase::Get(this)) { B->DebugEditorFill(); UE_LOG(LogTemp, Display, TEXT("EyeDuoTest: OSPITE-NO ho messo armi e motori sulla nave-casa")); } }   // (Claude di Simo) l'editor in rete
		if (Ph == 0 && DT > 30.f)
		{
			// vicino a chi ospita (cosi' vede il crollo), poi la navetta
			for (TActorIterator<AEyeSurvivor> S(GetWorld()); S; ++S) { if (*S != this && S->IsRemoteCopy()) { Teleport(S->GetActorLocation() + FVector(800.f, 0.f, 100.f)); break; } }
			AEyeWingShip::DebugCall(this, GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * 5000.f + FVector(0, 0, 6000.f));
			Ph = 1;
		}
		else if (Ph == 1 && DT > 70.f)
		{
			if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController())) { PC->OpenEyeMenu(true); }
			Ph = 2;
		}
		else if (Ph == 2 && DT > 72.f) { Shot(TEXT("Pausa")); Ph = 3; }
		else if (Ph == 3 && DT > 78.f)
		{
			if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController())) { PC->CloseEyeMenu(); }
			Ph = 4;
		}
		else if (Ph == 4 && DT > 90.f) { FPlatformMisc::RequestExit(false); Ph = 9; }
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE DUE ARMI DEI FEDELI: una copia dell'arma in mano (gli stessi pezzi), tenuta a sinistra
// ----------------------------------------------------------------------
void AEyeSurvivor::BuildDualGun()
{
	if (DualRoot) { DualRoot->DestroyComponent(true); DualRoot = nullptr; }
	DualFor = Current;
	FEyeGun& G = Guns[Current];
	if (!G.Model || !G.Model->GetAttachParent()) { return; }
	DualRoot = NewObject<USceneComponent>(this);
	DualRoot->SetupAttachment(G.Model->GetAttachParent());
	DualRoot->RegisterComponent();
	TArray<USceneComponent*> Kids;
	G.Model->GetChildrenComponents(true, Kids);
	Kids.Insert(G.Model, 0);
	const FTransform Base = G.Model->GetComponentTransform();
	for (USceneComponent* K : Kids)
	{
		UStaticMeshComponent* M = Cast<UStaticMeshComponent>(K);
		if (!M || !M->GetStaticMesh() || M->bHiddenInGame || !M->IsVisible()) { continue; }   // niente pezzi nascosti (le vecchie mani a palla)
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(M->GetStaticMesh());
		C->SetupAttachment(DualRoot);
		C->SetRelativeTransform(M->GetComponentTransform().GetRelativeTransform(Base));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		for (int32 i = 0; i < M->GetNumMaterials(); ++i) { C->SetMaterial(i, M->GetMaterial(i)); }
		const TArray<float>& D = M->GetCustomPrimitiveData().Data;
		for (int32 i = 0; i < D.Num(); ++i) { C->SetCustomPrimitiveDataFloat(i, D[i]); }
		C->RegisterComponent();
	}
	RefreshViewModel();   // disegnata in prima persona come l'altra
}

