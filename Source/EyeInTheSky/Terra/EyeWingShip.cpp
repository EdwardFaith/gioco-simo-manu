// EYE IN THE SKY - LA NAVE PERSONALE e IL MEGAZORD (vedi EyeWingShip.h).
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 WingLen = 60;
	constexpr int32 WingW = 20;

	float GroundZ(const UObject* Ctx, const FVector& P)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return -1e9f; }
		const FColumnSample S = W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize));
		return FMath::Max(S.Height, WaterLevel) * VoxelSize;
	}

	void Sfx(const UObject* Ctx, const TCHAR* Name, const FVector& At, float Vol = 1.f, float Pitch = 1.f)
	{
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(FName(Name), At, Vol, Pitch, 20000.f); }
	}
}

// ======================================================================
// LA NAVE PERSONALE
// ======================================================================
AEyeWingShip::AEyeWingShip()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;   // dopo la nave-casa (agganciata la segue senza tremare)
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

FVector AEyeWingShip::CenterLocal()
{
	return FVector(WingLen * 0.5f, WingW * 0.5f, 6.f);
}

FVector AEyeWingShip::LocalToWorld(const FVector& U) const
{
	return Pos + Rot.RotateVector((U - CenterLocal()) * VoxelSize);
}

AEyeWingShip* AEyeWingShip::Spawn(UWorld* World, const FVector& At, float Yaw, bool bInLocal, int32 InOwner)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeWingShip* W = World->SpawnActor<AEyeWingShip>(AEyeWingShip::StaticClass(), At, FRotator(0.f, Yaw, 0.f), P);
	if (!W) { return nullptr; }
	W->bLocal = bInLocal;
	W->OwnerId = InOwner;
	W->Pos = At;
	W->Rot = FRotator(0.f, Yaw, 0.f);
	W->BuildMesh();
	W->ApplyTransform();
	if (AEyeTerraBase* B = AEyeTerraBase::Get(World)) { W->AddTickPrerequisiteActor(B); }
	return W;
}

void AEyeWingShip::BuildMesh()
{
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	if (!VW || !B) { return; }
	TMap<FIntVector, uint8> Blocks;
	B->GetDefaultShipBlocks(Blocks);
	Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(Root);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeLocation(-CenterLocal() * VoxelSize);
	Mesh->bNeverDistanceCull = true;
	Mesh->RegisterComponent();
	Mesh->SetMaterial(0, VW->GetVoxelMaterial());
	VW->BuildCellMesh(Blocks, FIntVector::ZeroValue, Mesh);
	// la fiamma dei motori, a poppa
	Engine = NewObject<UPointLightComponent>(this);
	Engine->SetupAttachment(Root);
	Engine->SetRelativeLocation((FVector(-8.f, WingW * 0.5f, 6.f) - CenterLocal()) * VoxelSize);
	Engine->SetLightColor(FLinearColor(1.f, 0.45f, 0.15f));
	Engine->SetAttenuationRadius(6000.f);
	Engine->SetIntensity(0.f);
	Engine->RegisterComponent();
}

void AEyeWingShip::ApplyTransform()
{
	SetActorLocationAndRotation(Pos, Rot);
}

AEyeWingShip* AEyeWingShip::Mine(const UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeWingShip> It(World); It; ++It)
	{
		if (It->bLocal && !It->IsActorBeingDestroyed()) { return *It; }
	}
	return nullptr;
}

AEyeWingShip* AEyeWingShip::PilotedBy(const AEyeSurvivor* S)
{
	if (!S) { return nullptr; }
	AEyeWingShip* W = Mine(S);
	return (W && W->bPiloted && W->Pilot.Get() == S) ? W : nullptr;
}

// ----------------------------------------------------------------------
// Ogni giorno: i tasti, la rete
// ----------------------------------------------------------------------
void AEyeWingShip::UpdateAll(AEyeTerraBase* Base)
{
	UWorld* World = Base ? Base->GetWorld() : nullptr;
	if (!World) { return; }
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	APlayerController* PC = World->GetFirstPlayerController();
	if (Me && PC && !Me->IsDead() && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::U))
	{
		AEyeWingShip* W = Mine(Base);
		FVector Dummy;
		if (W && W->Dock >= 0)
		{
			W->Undock(Me);
		}
		else if (W && W->bPiloted && W->Pilot.Get() == Me)
		{
			W->StartDocking(Me);
		}
		else if (!Me->IsRiding() && Base->IsFlying() && Base->IsAboard(Me->GetActorLocation(), Dummy))
		{
			// a bordo della nave-casa in volo: la tua nave arriva col pilota automatico e si aggancia al fianco
			if (!Base->CanDock())
			{
				Me->ShowMessage(TEXT("LA NAVE-CASA NON PUO' AGGANCIARE ADESSO"), 2.f);
			}
			else
			{
				if (!W) { W = Spawn(World, Base->GetShipCenter() + FVector(0.f, 0.f, 9000.f), Base->GetShipQuat().Rotator().Yaw, true, EyeNet::LocalPlayerId(Base)); }
				if (W) { W->StartDocking(nullptr); }
			}
		}
		else if (!Me->IsRiding())
		{
			// a piedi: la tua nave scende dal cielo e si ferma davanti a te
			const float Yaw = Me->GetView().Yaw;
			FVector Spot = Me->GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * 4200.f;
			float G = GroundZ(Base, Spot);
			if (const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Base))
			{
				FIntVector V; FVector Hit, N; float D = 0.f;
				if (VW->Raycast(Spot + FVector(0.f, 0.f, 15000.f), FVector(0.f, 0.f, -1.f), 30000.f, V, Hit, N, D)) { G = FMath::Max(G, Hit.Z); }
			}
			Spot.Z = FMath::Max(Spot.Z, G) + 800.f;
			if (!W) { W = Spawn(World, Spot + FVector(0.f, 0.f, 14000.f), Yaw + 90.f, true, EyeNet::LocalPlayerId(Base)); }
			if (W)
			{
				W->Goal = Spot;
				W->bComing = true;
				W->DockGoal = -1;
				Me->ShowMessage(TEXT("LA TUA NAVE ARRIVA. F VICINO: AL TIMONE"), 3.f);
				Sfx(Base, TEXT("ship_horn"), Spot, 0.8f, 1.15f);
			}
		}
	}
	// RETE: le navi personali degli altri
	if (!EyeNet::IsNet(Base)) { return; }
	const AEyeNetState* NS = AEyeNetState::Get(Base);
	if (!NS) { return; }
	const int32 MyId = EyeNet::LocalPlayerId(Base);
	TArray<AEyeWingShip*> Remote;
	for (TActorIterator<AEyeWingShip> It(World); It; ++It) { if (!It->bLocal) { Remote.Add(*It); } }
	for (const FEyeNetWing& E : NS->Wings)
	{
		if (E.Owner == MyId) { continue; }
		AEyeWingShip* Found = nullptr;
		for (AEyeWingShip* R : Remote) { if (R->OwnerId == E.Owner) { Found = R; break; } }
		if (!E.bOut)
		{
			if (Found) { Found->Destroy(); }
			continue;
		}
		if (!Found)
		{
			Found = Spawn(World, E.Pos, E.Yaw, false, E.Owner);
			if (!Found) { continue; }
			Remote.Add(Found);
		}
		Found->NetLast = E;
		Found->NetAge = 0.f;
	}
	for (AEyeWingShip* R : Remote)
	{
		bool bKnown = false;
		for (const FEyeNetWing& E : NS->Wings) { if (E.Owner == R->OwnerId && E.bOut) { bKnown = true; break; } }
		if (!bKnown) { R->Destroy(); }   // il giocatore e' uscito
	}
}

// ----------------------------------------------------------------------
void AEyeWingShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	if (bLocal) { TickLocal(Dt); }
	else { TickRemote(Dt); }
	// agganciata e unita alla nave-casa: i suoi blocchi sono la' (la mesh qui si nasconde)
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	const bool bHide = Dock >= 0 && B && B->IsDocked(Dock);
	if (Mesh && bHide != bMeshHidden)
	{
		bMeshHidden = bHide;
		Mesh->SetVisibility(!bHide, true);
		if (Engine) { Engine->SetVisibility(!bHide); }
	}
}

void AEyeWingShip::TickRemote(float Dt)
{
	NetAge += Dt;
	Dock = NetLast.Dock;
	bPiloted = NetLast.bPiloted;
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	FVector C; FQuat Q;
	if (Dock >= 0 && B && B->GetDockTransform(Dock, C, Q))
	{
		// agganciata: sta esattamente dove la nave-casa la tiene (ogni computer la calcola da se')
		Pos = C;
		Rot = Q.Rotator();
	}
	else
	{
		const FVector Target = FVector(NetLast.Pos) + FVector(NetLast.Vel) * (0.05f + NetAge);
		Pos += FVector(NetLast.Vel) * Dt;
		Pos = (FVector::Dist(Pos, Target) > 30000.f) ? Target : FMath::VInterpTo(Pos, Target, Dt, 6.f);
		Rot = FMath::RInterpTo(Rot, FRotator(NetLast.Pitch, NetLast.Yaw, NetLast.Roll), Dt, 6.f);
	}
	if (Engine) { Engine->SetIntensity(FMath::Clamp(FVector(NetLast.Vel).Size() / 4500.f, 0.f, 1.f) * 60000.f); }
	ApplyTransform();
}

void AEyeWingShip::TickLocal(float Dt)
{
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	GunReady -= Dt;
	FVector C; FQuat Q;
	if (Dock >= 0)
	{
		if (!B || !B->CanDock() || !B->GetDockTransform(Dock, C, Q))
		{
			// la nave-casa si posa (o precipita): ci si stacca e si resta in aria
			Dock = -1;
			Vel = FVector::ZeroVector;
			if (Me) { Me->ShowMessage(TEXT("LA TUA NAVE SI E' STACCATA DALLA NAVE-CASA"), 2.5f); }
		}
		else
		{
			Pos = C;
			Rot = Q.Rotator();
			Vel = B->GetShipVelocity();
			// chi era al timone scende sul ponte quando i blocchi sono uniti
			if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted && B->IsDocked(Dock))
			{
				bPiloted = false;
				Pilot.Reset();
				P->SetRiding(false);
				P->Teleport(LocalToWorld(HelmLocal() + FVector(2.f, 0.f, 0.f)));
			}
			else if (AEyeSurvivor* P2 = Pilot.Get(); P2 && bPiloted)
			{
				P2->Teleport(LocalToWorld(HelmLocal()));
			}
			ApplyTransform();
			SendNet(Dt, false);
			return;
		}
	}
	if (DockGoal >= 0)
	{
		if (!B || !B->CanDock() || !B->GetDockTransform(DockGoal, C, Q))
		{
			DockGoal = -1;
		}
		else
		{
			// il pilota automatico accosta: segue la nave-casa e scivola nel suo posto
			Pos += B->GetShipVelocity() * Dt;
			const float D = FVector::Dist(Pos, C);
			Pos = FMath::VInterpConstantTo(Pos, C, Dt, FMath::Max(2500.f, D * 1.6f));
			Rot = FMath::RInterpTo(Rot, Q.Rotator(), Dt, 2.5f);
			Vel = B->GetShipVelocity();
			if (FVector::Dist(Pos, C) < 120.f && (Rot.Quaternion().AngularDistance(Q) < 0.08f))
			{
				Dock = DockGoal;
				DockGoal = -1;
				Pos = C;
				Rot = Q.Rotator();
				Sfx(this, TEXT("metal_break"), Pos, 1.f, 0.7f);
				Sfx(this, TEXT("ship_horn"), Pos, 1.f, 0.8f);
				AEyeSurvivor::Shake(this, Pos, 0.6f, 9000.f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Pos, FLinearColor(0.4f, 0.8f, 1.f), 30.f, 9000.f, 0.3f); }
				if (Me) { Me->ShowMessage(FString::Printf(TEXT("MEGAZORD! LE NAVI SI UNISCONO (%d AGGANCIATE): PIU' VELOCE, PIU' DURA, PIU' CANNONI. U PER SGANCIARTI"), B->GetDockedCount() + 1), 5.f, true); }
			}
			if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted) { P->Teleport(LocalToWorld(HelmLocal())); }
			ApplyTransform();
			SendNet(Dt, false);
			return;
		}
	}
	if (bPiloted)
	{
		FlyPiloted(Dt, Pilot.Get());
	}
	else
	{
		if (bComing)
		{
			// chiamata: scende dal cielo e rallenta arrivando
			const float D = FVector::Dist(Pos, Goal);
			Pos = FMath::VInterpConstantTo(Pos, Goal, Dt, FMath::Clamp(D * 1.2f, 600.f, 30000.f));
			if (D < 30.f) { bComing = false; }
			Vel = FVector::ZeroVector;
		}
		else
		{
			// libera: plana fino a fermarsi, poi ondeggia piano
			Pos += Vel * Dt;
			Vel = FMath::VInterpTo(Vel, FVector::ZeroVector, Dt, 0.8f);
			Pos.Z += FMath::Sin(Time * 1.3f) * 14.f * Dt;
		}
		Rot.Roll = FMath::FInterpTo(Rot.Roll, FMath::Sin(Time * 0.9f) * 1.5f, Dt, 2.f);
		Rot.Pitch = FMath::FInterpTo(Rot.Pitch, 0.f, Dt, 1.5f);
		if (Engine) { Engine->SetIntensity(FMath::FInterpTo(Engine->Intensity, bComing ? 50000.f : 4000.f, Dt, 3.f)); }
		// F vicino: al timone
		if (Me && PC && !Me->IsRiding() && !Me->IsDead() && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::F) && FVector::Dist(Me->GetActorLocation(), Pos) < 2600.f)
		{
			SitDown(Me);
		}
	}
	// non sotto terra
	if (!AEyeTerraSpace::InOrbit(this))
	{
		const float Floor = GroundZ(this, Pos) + 650.f;
		if (Pos.Z < Floor)
		{
			Pos.Z = FMath::FInterpTo(Pos.Z, Floor, Dt, 10.f);
			if (Vel.Z < 0.f) { Vel.Z = 0.f; }
		}
	}
	ApplyTransform();
	SendNet(Dt, false);
}

void AEyeWingShip::FlyPiloted(float Dt, AEyeSurvivor* Me)
{
	PilotTime += Dt;
	if (!Me || Me->IsDead())
	{
		bPiloted = false;
		Pilot.Reset();
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	auto Down = [PC](const FKey& K) { return PC && PC->IsInputKeyDown(K); };
	auto Hit = [PC](const FKey& K) { return PC && PC->WasInputKeyJustPressed(K); };
	const bool bMenu = Me->IsInMenu();
	if (!bMenu && PilotTime > 0.5f && Hit(EKeys::F))
	{
		StandUp(Me);
		return;
	}
	if (!bMenu && Hit(EKeys::J))
	{
		bHyper = !bHyper;
		Me->ShowMessage(bHyper ? TEXT("IPERVELOCITA'") : TEXT("VELOCITA' NORMALE"), 1.5f);
		Sfx(this, bHyper ? TEXT("jet_pass") : TEXT("slide"), Pos, 0.9f, bHyper ? 0.8f : 1.f);
	}
	const float SpaceScale = 1.f + 2.f * AEyeTerraSpace::SpaceAlpha(this);
	const bool bOrbit = AEyeTerraSpace::InOrbit(this);
	const bool bBoost = !bMenu && Down(EKeys::LeftShift);
	float MaxSpeed = bHyper ? (bOrbit ? 320000.f : 30000.f * SpaceScale) : (bBoost ? 12000.f : 4500.f) * SpaceScale;
	if (bBoost && bOrbit && !bHyper) { MaxSpeed *= 2.f; }
	if (bHyper && Throttle > MaxSpeed) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, 400000.f); }
	else if (bHyper) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, bOrbit ? 90000.f : 20000.f); }
	else if (!bMenu && Down(EKeys::W)) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, bBoost ? 9000.f : 2600.f); }
	else if (!bMenu && Down(EKeys::S)) { Throttle = FMath::FInterpConstantTo(Throttle, 0.f, Dt, 4500.f); }
	else { Throttle = FMath::FInterpConstantTo(Throttle, FMath::Min(Throttle, 1600.f * SpaceScale), Dt, 1800.f); }
	if (!bHyper && Throttle > MaxSpeed) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, 60000.f); }
	// la prua segue la vista (il mouse), con la virata che inclina lo scafo
	const FRotator View = Me->GetView();
	const float Turn = bHyper ? 0.8f : 2.2f;
	const float YawRate = FMath::Clamp(FMath::FindDeltaAngleDegrees(Rot.Yaw, View.Yaw) * Turn, -90.f, 90.f);
	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + YawRate * Dt);
	Rot.Pitch = FMath::FInterpTo(Rot.Pitch, FMath::Clamp(View.Pitch, -45.f, 45.f), Dt, Turn);
	const float Side = bMenu ? 0.f : (Down(EKeys::D) ? 1.f : 0.f) - (Down(EKeys::A) ? 1.f : 0.f);
	const float Vert = bMenu ? 0.f : (Down(EKeys::SpaceBar) ? 1.f : 0.f) - (Down(EKeys::LeftControl) ? 1.f : 0.f);
	Rot.Roll = FMath::FInterpTo(Rot.Roll, FMath::Clamp(YawRate * 0.35f + Side * 14.f, -30.f, 30.f), Dt, 3.f);
	const FVector Right = FRotationMatrix(FRotator(0.f, Rot.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	const FVector Want = Rot.Vector() * Throttle + FVector(0.f, 0.f, Vert * 3000.f * SpaceScale) + Right * Side * 2000.f * SpaceScale;
	Vel = FMath::VInterpTo(Vel, Want, Dt, bHyper ? 1.2f : 2.f);
	Pos += Vel * Dt;
	if (!bMenu && Down(EKeys::LeftMouseButton)) { FireGuns(Me); }
	if (Engine) { Engine->SetIntensity(FMath::Clamp(Throttle / 4500.f, 0.05f, 2.f) * 50000.f); }
	// vicino alla nave-casa in volo: si puo' fare il megazord
	if (const AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->CanDock() && FVector::Dist(B->GetShipCenter(), Pos) < 15000.f && FMath::Fmod(Time, 4.f) < Dt)
	{
		Me->ShowMessage(TEXT("NAVE-CASA VICINA: U PER AGGANCIARTI (MEGAZORD)"), 2.5f);
	}
	Me->Teleport(LocalToWorld(HelmLocal()));
}

void AEyeWingShip::FireGuns(AEyeSurvivor* Me)
{
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (GunReady > 0.f || !Sp || !PC || !PC->PlayerCameraManager)
	{
		return;
	}
	GunReady = 0.3f;
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Look = PC->PlayerCameraManager->GetCameraRotation().Vector();
	FVector Target = Eye + Look * 80000.f;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V; FVector HitP, N; float D = 0.f;
		if (W->Raycast(Eye + Look * 3000.f, Look, 60000.f, V, HitP, N, D)) { Target = HitP; }
	}
	GunSide = 1 - GunSide;
	const FVector From = LocalToWorld(FVector(WingLen + 0.5f, GunSide ? 4.f : 15.f, 7.f));
	const FVector Dir = (Target - From).GetSafeNormal();
	const FVector V = Dir * 16000.f + Vel;
	Sp->FireCannonball(From + Dir * 150.f, V, true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(From, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.12f); }
	Sfx(this, TEXT("naval_gun"), From, 0.9f, FMath::FRandRange(1.1f, 1.3f));
	AEyeSurvivor::Shake(this, Eye, 0.15f, 3000.f);
	if (EyeNet::IsNet(this) && Me) { Me->SendCannonShot(From + Dir * 150.f, V); }
}

void AEyeWingShip::SitDown(AEyeSurvivor* By)
{
	if (!By) { return; }
	bPiloted = true;
	bComing = false;
	Pilot = By;
	PilotTime = 0.f;
	Throttle = 0.f;
	By->CloseMenu();
	By->SetRiding(true);
	By->Teleport(LocalToWorld(HelmLocal()));
	By->SetView(Rot.Yaw, 0.f);
	By->ShowMessage(TEXT("LA TUA NAVE: MOUSE PRUA, W/S, SHIFT SPINTA, SPAZIO/CTRL SU-GIU', A/D DI LATO, J IPERVELOCITA', CLIC CANNONI, U MEGAZORD, F SCENDI"), 7.f, true);
	Sfx(this, TEXT("ship_launch"), Pos, 0.8f, 1.2f);
	SendNet(0.f, true);
}

void AEyeWingShip::StandUp(AEyeSurvivor* By)
{
	if (!By) { return; }
	// si scende solo vicino a terra, o sulla nave-casa vicina
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	const float Above = Pos.Z - GroundZ(this, Pos);
	FVector Dest;
	if (B && B->IsFlying() && FVector::Dist(B->GetShipCenter(), Pos) < 8000.f)
	{
		Dest = B->FlyPoint(B->ShipPoint(FVector(30.f, 10.f, 15.05f)));   // sul ponte di coperta della nave-casa
	}
	else if (Above < 3500.f && !AEyeTerraSpace::InOrbit(this))
	{
		Dest = LocalToWorld(FVector(WingLen * 0.5f, -4.f, 0.f));
		Dest.Z = GroundZ(this, Dest) + 5.f;
		if (const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this))
		{
			FIntVector V; FVector Hit, N; float D = 0.f;
			if (VW->Raycast(Dest + FVector(0.f, 0.f, 4000.f), FVector(0.f, 0.f, -1.f), 10000.f, V, Hit, N, D)) { Dest.Z = Hit.Z + 5.f; }
		}
	}
	else
	{
		By->ShowMessage(TEXT("TROPPO IN ALTO PER SCENDERE: ABBASSATI (CTRL) O AGGANCIATI ALLA NAVE-CASA (U)"), 2.5f);
		return;
	}
	bPiloted = false;
	bHyper = false;
	Throttle = 0.f;
	Pilot.Reset();
	By->SetRiding(false);
	By->Teleport(Dest);
	By->ShowMessage(TEXT("SEI SCESO. LA NAVE TI ASPETTA (U PER RICHIAMARLA)"), 2.5f);
	SendNet(0.f, true);
}

void AEyeWingShip::StartDocking(AEyeSurvivor* By)
{
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	AEyeSurvivor* Me = By ? By : EyeNet::LocalSurvivor(this);
	if (!B || !B->CanDock())
	{
		if (Me) { Me->ShowMessage(TEXT("PER IL MEGAZORD LA NAVE-CASA DEVE ESSERE IN VOLO"), 2.5f); }
		return;
	}
	if (By && FVector::Dist(B->GetShipCenter(), Pos) > 15000.f)
	{
		By->ShowMessage(TEXT("TROPPO LONTANA: AVVICINATI ALLA NAVE-CASA (150 m)"), 2.f);
		return;
	}
	// il primo posto libero: prima i fianchi, poi (se il fianco e' preso) l'esterno
	bool bUsed[4] = { false, false, false, false };
	for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->Dock >= 0 && It->Dock < 4) { bUsed[It->Dock] = true; }
		if (*It != this && It->DockGoal >= 0 && It->DockGoal < 4) { bUsed[It->DockGoal] = true; }
	}
	int32 Slot = -1;
	for (int32 s = 0; s < 4 && Slot < 0; ++s)
	{
		if (!bUsed[s] && (s < 2 || bUsed[s - 2])) { Slot = s; }
	}
	if (Slot < 0)
	{
		if (Me) { Me->ShowMessage(TEXT("IL MEGAZORD E' AL COMPLETO (4 NAVI)"), 2.f); }
		return;
	}
	DockGoal = Slot;
	bComing = false;
	bHyper = false;
	Throttle = 0.f;
	if (Me) { Me->ShowMessage(TEXT("AGGANCIO IN CORSO..."), 2.f); }
	Sfx(this, TEXT("power_blink"), Pos, 0.8f, 0.8f);
	SendNet(0.f, true);
}

void AEyeWingShip::Undock(AEyeSurvivor* By)
{
	if (Dock < 0) { return; }
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	const int32 Was = Dock;
	// prima chi sta fuori: una nave esterna agganciata a questa si stacca anche lei
	if (Was < 2)
	{
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
		{
			if (It->bLocal && It->Dock == Was + 2) { It->Dock = -1; }
		}
	}
	Dock = -1;
	// si allontana di lato, poi la guidi tu
	const FVector Out = Rot.Quaternion().GetRightVector() * (Was % 2 == 0 ? -1.f : 1.f);
	Vel = (B ? B->GetShipVelocity() : FVector::ZeroVector) + Out * 2500.f;
	Pos += Out * 400.f;
	ApplyTransform();
	Sfx(this, TEXT("metal_break"), Pos, 0.9f, 1.1f);
	AEyeSurvivor::Shake(this, Pos, 0.35f, 6000.f);
	if (By)
	{
		SitDown(By);
		By->ShowMessage(TEXT("SGANCIATA: LA NAVE E' DI NUOVO TUA"), 2.5f, true);
	}
	SendNet(0.f, true);
}

void AEyeWingShip::SendNet(float Dt, bool bForce)
{
	if (!bLocal || !EyeNet::IsNet(this))
	{
		return;
	}
	NetClock += Dt;
	if (!bForce && NetClock < 0.1f)
	{
		return;
	}
	NetClock = 0.f;
	FEyeNetWing W;
	W.Owner = EyeNet::LocalPlayerId(this);
	W.bOut = true;
	W.Pos = Pos;
	W.Yaw = Rot.Yaw;
	W.Pitch = Rot.Pitch;
	W.Roll = Rot.Roll;
	W.Vel = Vel;
	W.bPiloted = bPiloted;
	W.Dock = (int8)Dock;
	if (!EyeNet::IsClient(this))
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->SetWing(W); }
	}
	else if (AEyeTerraController* PC = EyeNet::LocalController(this))
	{
		PC->Server_Wing(W);
	}
}

// --- le prove ---
AEyeWingShip* AEyeWingShip::DebugCall(AEyeSurvivor* By, const FVector& At)
{
	if (!By) { return nullptr; }
	AEyeWingShip* W = Mine(By);
	if (!W) { W = Spawn(By->GetWorld(), At, 0.f, true, EyeNet::LocalPlayerId(By)); }
	if (W) { W->Pos = At; W->bComing = false; W->ApplyTransform(); }
	return W;
}

void AEyeWingShip::DebugDock()
{
	StartDocking(nullptr);
}

void AEyeWingShip::DebugUndock()
{
	Undock(nullptr);
}

// ======================================================================
// IL MEGAZORD (la nave-casa: stessa classe di EyeTerraBase.cpp)
// ======================================================================
void AEyeTerraBase::GetDefaultShipBlocks(TMap<FIntVector, uint8>& Out) const
{
	TArray<FEyeShipVox> L;
	for (int32 s = 0; s < EyeItems::ShipStages; ++s)
	{
		L.Reset();
		ShipStageBlocks(s, L);
		for (const FEyeShipVox& V : L)
		{
			if (V.T) { Out.Add(V.L, V.T); }
			else { Out.Remove(V.L); }
		}
	}
}

bool AEyeTerraBase::GetDockTransform(int32 Slot, FVector& OutCenter, FQuat& OutRot) const
{
	if (!bFlying || Slot < 0 || Slot > 3)
	{
		return false;
	}
	const FVector C = AEyeWingShip::CenterLocal();
	OutCenter = FlyPoint(ShipLocal(FVector(C.X, C.Y + DockOffsetY(Slot), C.Z)));
	OutRot = ShipQuat * FRotator(0.f, ShipDirX > 0 ? 0.f : 180.f, 0.f).Quaternion();
	return true;
}

int32 AEyeTerraBase::GetDockedCount() const
{
	int32 N = 0;
	for (int32 s = 0; s < 4; ++s) { N += IsDocked(s) ? 1 : 0; }
	return N;
}

void AEyeTerraBase::SyncDocks()
{
	// le navi agganciate (la mia e quelle degli altri): i loro blocchi entrano nella nave-casa
	uint8 Want = 0;
	if (CanDock())
	{
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
		{
			const int32 D = It->GetDock();
			if (D >= 0 && D < 4) { Want |= (uint8)(1 << D); }
		}
		// un posto esterno senza quello interno non sta in piedi
		for (int32 s = 2; s < 4; ++s) { if (!((Want >> (s - 2)) & 1)) { Want &= (uint8)~(1 << s); } }
	}
	if (Want == DockMask)
	{
		return;
	}
	for (int32 s = 3; s >= 0; --s) { if (IsDocked(s) && !((Want >> s) & 1)) { MergeDock(s, false); } }
	for (int32 s = 0; s < 4; ++s) { if (!IsDocked(s) && ((Want >> s) & 1)) { MergeDock(s, true); } }
}

void AEyeTerraBase::MergeDock(int32 Slot, bool bOn)
{
	if (!bFlying || Slot < 0 || Slot > 3)
	{
		return;
	}
	if (!bOn)
	{
		for (const TPair<FIntVector, uint8>& C : DockAdded[Slot]) { ShipCells.Remove(C.Key); }
		for (const TPair<FIntVector, uint8>& C : DockRemoved[Slot]) { ShipCells.Add(C.Key, C.Value); }
		DockAdded[Slot].Reset();
		DockRemoved[Slot].Reset();
		DockMask &= (uint8)~(1 << Slot);
	}
	else
	{
		const int32 Off = DockOffsetY(Slot);
		const int32 Sign = Off < 0 ? -1 : 1;
		TMap<FIntVector, uint8> Blocks;
		GetDefaultShipBlocks(Blocks);
		// i bordi che la passerella attraversa: quello di questa nave e quello della nave piu' vicina al centro
		const int32 MyEdge = Off + (Sign < 0 ? WingW - 1 : 0);
		const int32 NearOff = (Slot < 2) ? 0 : DockOffsetY(Slot - 2);
		const int32 NearEdge = NearOff + (Sign < 0 ? 0 : WingW - 1);
		constexpr int32 BX0 = 20, BX1 = 23, DeckZ = 14;
		auto IsGap = [&](int32 X, int32 Z) { return X >= BX0 + 1 && X <= BX1 - 1 && Z >= DeckZ + 1 && Z <= DeckZ + 3; };
		for (const TPair<FIntVector, uint8>& B : Blocks)
		{
			const FIntVector L = B.Key;
			if (L.Y + Off == MyEdge && IsGap(L.X, L.Z)) { continue; }   // il varco nella murata
			const FIntVector V = ShipToWorld(L.X, L.Y + Off, L.Z);
			if (!ShipCells.Contains(V)) { ShipCells.Add(V, B.Value); DockAdded[Slot].Add(V, B.Value); }
		}
		// la passerella fra i due ponti, con le ringhiere
		const int32 Y0 = FMath::Min(MyEdge, NearEdge) + 1, Y1 = FMath::Max(MyEdge, NearEdge) - 1;
		for (int32 y = Y0; y <= Y1; ++y)
		for (int32 x = BX0; x <= BX1; ++x)
		{
			const bool bRail = x == BX0 || x == BX1;
			auto Add = [&](int32 Z, uint8 T)
			{
				const FIntVector V = ShipToWorld(x, y, Z);
				if (!ShipCells.Contains(V)) { ShipCells.Add(V, T); DockAdded[Slot].Add(V, T); }
			};
			Add(DeckZ, bRail ? Bark : Plank);
			if (bRail) { Add(DeckZ + 1, Bark); Add(DeckZ + 2, (y % 6 == 0) ? Lamp : Bark); }
		}
		// il varco nella murata della nave vicina
		for (int32 x = BX0 + 1; x <= BX1 - 1; ++x)
		for (int32 z = DeckZ + 1; z <= DeckZ + 3; ++z)
		{
			const FIntVector V = ShipToWorld(x, NearEdge, z);
			if (const uint8* T = ShipCells.Find(V)) { DockRemoved[Slot].Add(V, *T); ShipCells.Remove(V); }
		}
		DockMask |= (uint8)(1 << Slot);
	}
	RecalcShipBounds();
	if (ShipMesh)
	{
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->BuildCellMesh(ShipCells, MeshMin, ShipMesh); }
	}
}

void AEyeTerraBase::RecalcShipBounds()
{
	ShipMin = FIntVector(INT_MAX);
	ShipMax = FIntVector(INT_MIN);
	for (const TPair<FIntVector, uint8>& C : ShipCells)
	{
		const FIntVector& V = C.Key;
		ShipMin = FIntVector(FMath::Min(ShipMin.X, V.X), FMath::Min(ShipMin.Y, V.Y), FMath::Min(ShipMin.Z, V.Z));
		ShipMax = FIntVector(FMath::Max(ShipMax.X, V.X), FMath::Max(ShipMax.Y, V.Y), FMath::Max(ShipMax.Z, V.Z));
	}
}
