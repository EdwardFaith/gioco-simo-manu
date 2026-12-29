// EYE IN THE SKY - LA NAVE PERSONALE e IL MEGAZORD (vedi EyeWingShip.h).
#include "Terra/EyeWingShip.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyePad.h"
#include "Terra/EyeMotion.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSolid.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeFlightControls.h"
#include "Space/EyeSpaceHazards.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeShuttleBody.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeShipLanding.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Core/EyeMesh.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include "Engine/DamageEvents.h"

using namespace EyeTerra;

namespace
{
	// (Claude di Manu) la navetta a cubetti (AEyeTerraBase::GetShuttleBlocks): 12 x 8 x 6
	constexpr int32 WingLen = 12;
	constexpr int32 WingW = 8;
	float Snap90(float Yaw) { return FRotator::NormalizeAxis(FMath::RoundToFloat(Yaw / 90.f) * 90.f); }
	float SnapVox(float V) { return FMath::RoundToFloat(V / VoxelSize) * VoxelSize; }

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
	return FVector(WingLen * 0.5f, WingW * 0.5f, 3.f);
}

FVector AEyeWingShip::LocalToWorld(const FVector& U) const
{
	return Pos + Rot.RotateVector((U - CenterLocal()) * VoxelSize);
}

AEyeWingShip* AEyeWingShip::Spawn(UWorld* World, const FVector& At, float Yaw, bool bInLocal, int32 InOwner, int32 InFac)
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
	const AEyeTerraBase* Home = AEyeTerraBase::Mine(World);
	W->Fac = FMath::Clamp(InFac >= 0 ? InFac : (Home ? Home->GetShipFaction() : 0), 0, 2);   // (Claude di Manu) la fazione del SUO padrone
	W->BuildMesh();
	W->ApplyTransform();
	{ TArray<AEyeTerraBase*> Fleet; AEyeTerraBase::All(World, Fleet); for (AEyeTerraBase* B : Fleet) { W->AddTickPrerequisiteActor(B); } }
	return W;
}

void AEyeWingShip::BuildMesh()
{
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	if (!VW) { return; }
	// (Claude di Manu) non piu' la copia della nave-casa: la NAVETTA A CUBETTI della fazione (la stessa dell'hangar)
	Cells.Reset();
	AEyeTerraBase::GetShuttleBlocks(Cells, Fac);
	Mesh = EyeShuttle::Make(this, Root, Fac);
	Mesh->SetRelativeLocation(-CenterLocal() * VoxelSize);
	{ TArray<UPrimitiveComponent*> Ps; GetComponents<UPrimitiveComponent>(Ps); for (UPrimitiveComponent* P : Ps) { P->bForceMipStreaming = true; } }   // texture sempre intere
	RefreshHull();
	// la fiamma dei motori, a poppa
	Engine = NewObject<UPointLightComponent>(this);
	Engine->SetupAttachment(Root);
	Engine->SetRelativeLocation((FVector(-1.f, WingW * 0.5f, 2.5f) - CenterLocal()) * VoxelSize);
	Engine->SetLightColor(FLinearColor(1.f, 0.45f, 0.15f));
	Engine->SetAttenuationRadius(6000.f);
	Engine->SetIntensity(0.f);
	Engine->RegisterComponent();
}

void AEyeWingShip::RefreshHull()
{
	TMap<FIntPoint, int32> Low;
	CellTop = 0;
	for (const TPair<FIntVector, uint8>& C : Cells)
	{
		int32& Z = Low.FindOrAdd(FIntPoint(C.Key.X, C.Key.Y), INT_MAX);
		Z = FMath::Min(Z, C.Key.Z);
		CellTop = FMath::Max(CellTop, C.Key.Z);
	}
	LocalCols.Reset();
	for (const TPair<FIntPoint, int32>& L : Low) { LocalCols.Add(FIntVector(L.Key.X, L.Key.Y, L.Value)); }
	// i blocchi persi (colpi in volo, o rotti quando era posata) si aprono anche nel corpo che si vede
	TArray<FIntVector> Gone;
	for (const FIntVector& S : Shown) { if (!Cells.Contains(S)) { Gone.Add(S); } }
	EyeShuttle::Break(Mesh, Gone, Gone.Num() < 40);
	Shown.Reset();
	for (const TPair<FIntVector, uint8>& C : Cells) { Shown.Add(C.Key); }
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
	static const bool bLandTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLandTest"));
	if (bLandTest) { UpdateLandTest(Base); }
	static const bool bBaseTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBaseTest"));
	if (bBaseTest) { UpdateBaseTest(Base); }
	static const bool bHelmTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHelmTest"));
	if (bHelmTest) { UpdateHelmTest(Base); }
	static const bool bHazTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHazardTest"));
	if (bHazTest) { UpdateHazardTest(Base); }
	static const bool bKeysTest = FParse::Param(FCommandLine::Get(), TEXT("EyeWingKeysTest"));
	if (bKeysTest) { UpdateKeysTest(Base); }
	static const bool bCockpitTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCockpitTest"));
	if (bCockpitTest) { UpdateCockpitTest(Base); }
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	APlayerController* PC = World->GetFirstPlayerController();
	const int32 Sty = EyeStory::Ship();   // (Claude di Manu) la campagna: 0 niente navetta ancora, 1 solo quella rubata
	if (Me && PC && !Me->IsDead() && !Me->IsInMenu() && Sty != 0 && PC->WasInputKeyJustPressed(EKeys::U))
	{
		AEyeWingShip* W = Mine(Base);
		FVector Dummy;
		if (W && W->Dock >= 0)
		{
			W->Undock(Me);
		}
		else if (W && W->bPiloted && W->Pilot.Get() == Me)
		{
			if (Sty < 0) { W->StartDocking(Me); }
		}
		else if (!Me->IsRiding() && W && Base->IsFlying() && Base->IsAboard(Me->GetActorLocation(), Dummy))
		{
			W->StartDocking(nullptr);   // a bordo della mia nave in volo, con la navetta fuori: rientra da sola
		}
		else if (!Me->IsRiding() && AEyeTerraBase::Get(Base) != Base && AEyeTerraBase::Get(Base)->IsFlying())
		{
			// (Claude di Manu) ospite a bordo della nave di un altro generale, in volo
			Me->ShowMessage(TEXT("SEI OSPITE SU QUESTA NAVE: CON F SULLA NAVETTA DELL'HANGAR PARTI, POI CHIAMI LA TUA"), 3.f, true);
		}
		else if (!Me->IsRiding() && Sty < 0 && Base->GetShipStage() >= EyeItems::ShipFlyStage)
		{
			// (Claude di Manu) OGNI GENERALE HA LA SUA NAVE-CASA, ed e' lei che arriva
			Base->CallShip(Me);
		}
		else if (!Me->IsRiding())
		{
			// a piedi: la tua nave scende dal cielo, si ferma davanti a te e ATTERRA (poi ci si cammina sopra)
			float Yaw = Me->GetView().Yaw + 90.f;
			const FVector Want = Me->GetActorLocation() + FRotator(0.f, Me->GetView().Yaw, 0.f).Vector() * 4200.f;
			FVector Spot = FreeSpot(Base, W, Want, Yaw);
			if (W && W->bLanded && FVector::Dist2D(W->Pos, Spot) < 2000.f)
			{
				Me->ShowMessage(TEXT("LA TUA NAVE E' GIA' QUI: SALI E F AL TIMONE"), 2.5f);
			}
			else
			{
				if (!W) { W = Spawn(World, Spot + FVector(0.f, 0.f, 14000.f), Yaw, true, EyeNet::LocalPlayerId(Base)); }
				if (W)
				{
					W->TakeOff();
					W->bLanding = false;
					W->Goal = Spot;
					W->LandYaw = Yaw;
					W->bComing = true;
					W->bAutoLand = true;
					W->DockGoal = -1;
					// CHIAMATA = TELETRASPORTO (voluto): sparisce da dov'era e ricompare poco sopra il posto, poi si posa
					W->Pos = Spot + FVector(0.f, 0.f, 2500.f);
					W->ApplyTransform();
					if (AEyeTerraFX* TFX = AEyeTerraFX::Get(Base)) { TFX->Flash(W->Pos, FLinearColor(0.5f, 0.8f, 1.f), 40.f, 6000.f, 0.4f); }
					Me->ShowMessage(TEXT("LA TUA NAVE SI TELETRASPORTA E ATTERRA. SALI A BORDO, F AL TIMONE"), 3.f);
					Sfx(Base, TEXT("ship_horn"), Spot, 0.8f, 1.15f);
				}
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
			Found = Spawn(World, E.Pos, E.Yaw, false, E.Owner, E.Fac);
			if (!Found) { continue; }
			Remote.Add(Found);
		}
		// (Claude di Manu) l'eta' riparte solo quando arriva un dato nuovo (prima ogni fotogramma: la navetta andava a scatti)
		if (!FVector(E.Pos).Equals(FVector(Found->NetLast.Pos), 0.1f) || !FVector(E.Vel).Equals(FVector(Found->NetLast.Vel), 1.f)) { Found->NetAge = 0.f; }
		Found->NetLast = E;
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
	const FVector Was = Pos;
	if (bLocal) { TickLocal(Dt); }
	else { TickRemote(Dt); }
	// (Claude di Manu) LO SCUDO DELLA CITTA': le navette nemiche ci scivolano sopra, non entrano
	if (bLocal && Dock < 0 && !bFalling && HangarPhase < 0 && !bLanded && FVector::DistSquared(Was, Pos) < FMath::Square(30000.0))
	{
		const AEyeSurvivor* By = Pilot.IsValid() ? Pilot.Get() : EyeNet::LocalSurvivor(this);
		FVector Sn, To = Pos;
		if (By && EyeCityShield::Wall(this, Was, To, 700.f, (int32)By->GetFaction(), false, &Sn))
		{
			Pos = To;
			const float Into = -FVector::DotProduct(Vel, Sn);
			if (Into > 0.f) { Vel += Sn * Into * 1.15f; Throttle = FMath::Min(Throttle, Vel.Size()); }
			bHyper = false;
			if (bLanding) { bLanding = false; }
			if (bComing) { bComing = bAutoLand = false; }
			ApplyTransform();
			EyeCityShield::Touch(this, Pos - Sn * 700.f, By, TEXT("LE NAVI"));
		}
	}
	// agganciata e unita alla nave-casa: i suoi blocchi sono la' (la mesh qui si nasconde)
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	bool bLandedHere = bLocal ? bLanded : NetLast.bLanded;
	if (!bLocal && bLandedHere)
	{
		// la nave di un altro posata: i suoi blocchi ci sono solo dove qui il mondo e' caricato. Lontano (un'altra
		// base) si vede la mesh, cosi' le navi degli altri giocatori si vedono sempre
		const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
		const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
		bLandedHere = VW && VW->IsGeneratedAt(Pos) && Me && FVector::Dist(Me->GetActorLocation(), Pos) < 20000.f;
	}
	// (Claude di Manu) il corpo e' il modello: si vede anche posata (i blocchi nel mondo sono solidi ma non disegnati). Si nasconde solo
	// a chi la guida dalla cabina, che vede il cruscotto e fuori
	const bool bInCab = bLocal && bPiloted && bCockpitView;
	const bool bHide = (Dock >= 0 && B && B->IsDocked(Dock)) || bInCab;
	if (bLandedHere && (LandedLook -= Dt) <= 0.f)
	{
		LandedLook = 0.2f;
		if (const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this))
		{
			TArray<FIntVector> Gone;
			for (const FIntVector& S : Shown) { if (VW->GetVoxel(AEyeVoxelWorld::ToVoxel(LocalToWorld(FVector(S) + FVector(0.5f)))) == 0) { Gone.Add(S); } }
			if (Gone.Num() && LandedFor > 1.f) { EyeShuttle::Break(Mesh, Gone, true); for (const FIntVector& S : Gone) { Shown.Remove(S); } }
		}
	}
	LandedFor = bLandedHere ? LandedFor + Dt : 0.f;
	if (Mesh && bHide != bMeshHidden)
	{
		bMeshHidden = bHide;
		Mesh->SetVisibility(!bHide, true);
		if (Engine) { Engine->SetVisibility(!bHide); }
	}
	if (Engine && !bHide && !bFalling && (bLocal ? bPiloted : !NetLast.bLanded))
	{
		const float OutputRatio = FMath::Clamp(Engine->Intensity/100000.f,0.f,1.f);
		const float Pulse = 0.045f*FMath::Sin(17.f*Time)+0.025f*FMath::Sin(31.f*Time);
		Engine->SetLightColor(FMath::Lerp(FLinearColor(1.f,0.32f,0.08f),
			FLinearColor(0.52f,0.85f,1.f), FMath::Clamp(OutputRatio+Pulse,0.f,1.f)));
	}
	// (Claude di Simo) LA CABINA DI GUIDA standard al posto del pilota (anche posata: e' il sedile, non blocchi)
	if (!Cockpit.IsBuilt() && RootComponent) { Cockpit.Build(this, RootComponent, FEyeCockpit::Wing, FLinearColor(0.2f, 0.8f, 1.f), Fac); }   // stessa cabina della nave-casa, luci azzurre
	Cockpit.SetVisible(bInCab && !(Dock >= 0 && B && B->IsDocked(Dock)));
	{
		FVector Floor; FQuat Q;
		GetSeat(Floor, Q);
		Cockpit.Place(Floor, Q);
		const float Spd = Vel.Size();
		Cockpit.Tick(Dt, bLocal && bPiloted ? FVector2D(FMath::Clamp(PitchSpin / 60.f, -1.f, 1.f), FMath::Clamp(YawSpin / 80.f + RollSpin / 150.f, -1.f, 1.f)) : FVector2D(FMath::Clamp(Rot.Pitch / 45.f, -1.f, 1.f), FMath::Clamp(Rot.Roll / 40.f, -1.f, 1.f)), bHyper ? 1.f : FMath::Clamp(Spd / 12000.f, 0.f, 1.f), bPiloted);
	}
}

void AEyeWingShip::GetSeat(FVector& OutFloor, FQuat& OutRot) const
{
	OutFloor = LocalToWorld(HelmLocal() - FVector(0.f, 0.f, 0.95f));   // (Claude di Manu) piu' in fondo allo scafo: da fuori la testa del pilota bucava il tetto
	OutRot = Rot.Quaternion();
}

FVector AEyeWingShip::GetCockpitEye() const
{
	if (bNoseCam) { return LocalToWorld(FVector(WingLen + 0.6f, WingW * 0.5f, 3.f)); }
	// (Claude di Manu) gli occhi del pilota seduto: davanti ha le mani sui comandi e il vetro libero
	FVector Floor; FQuat Q;
	GetSeat(Floor, Q);
	return Floor + Q.RotateVector(FEyeCockpit::EyeLocal());
}

void AEyeWingShip::TickRemote(float Dt)
{
	NetAge = FMath::Min(NetAge + Dt, 0.6f);
	Dock = NetLast.Dock;
	bPiloted = NetLast.bPiloted;
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	FVector C; FQuat Q;
	if (Dock >= 0 && B && B->GetDockTransform(Dock, C, Q))
	{
		// agganciata: sta esattamente dove la nave-casa la tiene (ogni computer la calcola da se')
		Pos = C;
		Rot = Q.Rotator();
	}
	else
	{
		// (Claude di Manu) nel MIO spazio: lui puo' essere in orbita e io a terra, o il contrario
		FVector At = NetLast.Pos; FQuat Turn;
		AEyeTerraSpace::Rebase(this, NetLast.Space, At, Turn);
		const FVector NVel = Turn.RotateVector(FVector(NetLast.Vel));
		const FVector Target = At + NVel * (0.05f + NetAge);
		Pos += NVel * Dt;
		Pos = (FVector::Dist(Pos, Target) > 30000.f) ? Target : FMath::VInterpTo(Pos, Target, Dt, 6.f);
		Rot = FQuat::Slerp(Rot.Quaternion(), Turn * FRotator(NetLast.Pitch, NetLast.Yaw, NetLast.Roll).Quaternion(), FMath::Min(1.f, Dt * 8.f)).Rotator();
	}
	if (Engine) { Engine->SetIntensity(FMath::Clamp(FVector(NetLast.Vel).Size() / 4500.f, 0.f, 1.f) * 60000.f); }
	ApplyTransform();
	StampRemote(Dt);
}

void AEyeWingShip::TickLocal(float Dt)
{
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	GunReady -= Dt;
	// (Claude di Simo) lo scudo si ricarica 4 s dopo l'ultimo colpo
	if (ShieldDelay > 0.f) { ShieldDelay -= Dt; } else if (Shield < 100.f) { Shield = FMath::Min(100.f, Shield + 10.f * Dt); }
	if (bFalling) { UpdateFall(Dt); return; }
	if (UpdateDeck(Dt, Me)) { return; }   // (Claude di Manu) sulla pista di un incrociatore
	if (HangarPhase >= 0) { UpdateHangar(Dt, Me); return; }   // (Claude di Manu) esce o rientra dal portellone
	FVector C; FQuat Q;
	if (Dock >= 0)
	{
		// mentre la nave-casa atterra il megazord resta unito (scende e schiaccia tutto insieme)
		if (!B || !(B->CanDock() || B->IsLanding()) || !B->GetDockTransform(Dock, C, Q))
		{
			Dock = -1;
			Vel = FVector::ZeroVector;
			if (B && !B->IsFlying())
			{
				// MEGAZORD: la nave-casa si e' posata. La tua nave si posa accanto a lei, li' dov'e'
				// (schiaccia quello che c'e' e i suoi blocchi entrano nel mondo: ci si cammina ancora)
				Settle(nullptr);
				if (Me) { Me->ShowMessage(TEXT("IL MEGAZORD SI E' POSATO: LA TUA NAVE E' ATTERRATA ACCANTO ALLA NAVE-CASA"), 3.f, true); }
				ApplyTransform();
				SendNet(0.f, true);
				return;
			}
			// la nave-casa precipita: ci si stacca e si resta in aria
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
	if (bLanding)
	{
		UpdateLanding(Dt, Me);
		ApplyTransform();
		SendNet(Dt, false);
		return;
	}
	if (bLanded)
	{
		// posata: e' blocchi nel mondo. F vicino: al timone (e si riparte)
		if (Engine) { Engine->SetIntensity(0.f); }
		if (Me && PC && !Me->IsRiding() && !Me->IsDead() && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::F) && EyeStory::Ship() != 0 && FVector::Dist(Me->GetActorLocation(), Pos) < 2600.f && Me->CheckPilotVisor())
		{
			SitDown(Me);
		}
		else
		{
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
		if (ActorHasTag(TEXT("DeckParked")) && !bComing)
        {
            if (Engine) { Engine->SetIntensity(0.f); }
            ApplyTransform();
            SendNet(Dt,false);
            return;
        }
        if (bComing)
        {
            Tags.Remove(TEXT("DeckParked"));
			// chiamata: scende dal cielo e rallenta arrivando
			const float D = FVector::Dist(Pos, Goal);
			Pos = FMath::VInterpConstantTo(Pos, Goal, Dt, FMath::Clamp(D * 1.2f, 600.f, 30000.f));
			if (bAutoLand) { Rot.Yaw = FMath::FixedTurn(Rot.Yaw, LandYaw, 45.f * Dt); }
			Vel = FVector::ZeroVector;
			if (D < 30.f)
			{
				bComing = false;
				if (bAutoLand)
				{
					// arrivata: si posa li' (si raddrizza sulla griglia e schiaccia quello che c'e')
					bAutoLand = false;
					const float Want = LandYaw;
					StartLanding(nullptr);
					if (bLanding) { LandYaw = Snap90(Want); }
					if (bLanding) { LandXY = FVector(SnapVox(Goal.X), SnapVox(Goal.Y), 0.f); }
				}
			}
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
		if (Me && PC && !Me->IsRiding() && !Me->IsDead() && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::F) && EyeStory::Ship() != 0 && FVector::Dist(Me->GetActorLocation(), Pos) < 2600.f && Me->CheckPilotVisor())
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
    if (AlignCap>=0)
    {
        AEyeSkyWar* Fleet=AEyeSkyWar::Get(this);
        AlignWait-=Dt;
        if (!Fleet || AlignWait<=0 || Fleet->FindCapitalNear(Pos,60000.f,true)!=AlignCap || Hit(EKeys::X))
        {
            AlignCap=INDEX_NONE;
            Me->ShowMessage(TEXT("Avvicinamento interrotto"),1.8f);
        }
        else
        {
            StartDeckLanding(AlignCap, Me);   // (il ponte nasce appena lo scafo e' dritto: Space/EyeTerraSpace)
            Me->Teleport(LocalToWorld(HelmLocal()));
            return;
        }
    }
	if (!bMenu && PilotTime > 0.5f && Hit(EKeys::F))
	{
		// (Claude di Manu) vicino alla nave-casa si rientra nell'hangar dal portellone; sul pianeta si ATTERRA davvero
		const AEyeTerraBase* HB = AEyeTerraBase::Get(this);
		if (HB && EyeStory::Ship() < 0 && HB->GetShipStage() >= EyeItems::ShipFlyStage && FVector::Dist(HB->GetShipCenter(), Pos) < 8000.f) { StartDocking(Me); }
		else { StartLanding(Me); }
		return;
	}
	// (Claude di Simo) IL VIAGGIO FRA I PIANETI in corso: la navetta tira dritta, il resto aspetta
	if (JumpTime >= 0.f)
	{
		UpdateJump(Dt, Me);
		Me->Teleport(LocalToWorld(HelmLocal()));
		return;
	}
	if (!bMenu && Hit(EKeys::J))
	{
		// (Claude di Manu) come la nave-casa: un pianeta davanti = si prende la rotta; se no la corsa
		if (JumpHint >= 0) { JumpHint = -1; Me->ShowMessage(TEXT("ROTTA ANNULLATA"), 1.5f, true); }
		else if (bHyper || !TakeRoute(Me))
		{
			bHyper = !bHyper;
			Me->ShowMessage(bHyper ? TEXT("IPERVELOCITA'   |   J SPEGNI") : TEXT("VELOCITA' NORMALE"), 1.5f);
			Sfx(this, bHyper ? TEXT("jet_pass") : TEXT("slide"), Pos, 0.9f, bHyper ? 0.8f : 1.f);
		}
	}
	// (Claude di Simo) GLI STESSI TASTI DELLA NAVE-CASA (in rete chi entra guida la navetta):
	// V la vista dalla cabina, L atterra, P pilota automatico, Q/E le bordate
	if (!bMenu && Hit(EKeys::V)) { DebugKey(TEXT('V'), Me); }
	if (!bMenu && PilotTime > 0.5f && Hit(EKeys::L)) { DebugKey(TEXT('L'), Me); return; }
	if (!bMenu && Hit(EKeys::P)) { DebugKey(TEXT('P'), Me); }
	if (!bMenu && Hit(EKeys::Q)) { FireBroadside(-1, Me); }
	if (!bMenu && Hit(EKeys::E)) { FireBroadside(1, Me); }
	if (bAutopilot && !bMenu && (Down(EKeys::S) || Down(EKeys::X)))
	{
		bAutopilot = false;
		Me->ShowMessage(TEXT("AUTOPILOTA SPENTO: GUIDI TU"), 1.5f, true);
	}
	BroadsideReady = FMath::Max(0.f, BroadsideReady - Dt);
	// (Claude di Manu) LA ROTTA: il muso ci va da solo, i motori si caricano, si parte
	if (JumpHint >= 0)
	{
		const AEyeTerraSpace* JSp = AEyeTerraSpace::Get(this);
		bool bBlocked = false;
		const FVector To = JSp ? JSp->GetDirTo(JumpHint, bBlocked) : FVector::ZeroVector;
		RouteT += Dt;
		if (bMenu || Hit(EKeys::X) || Hit(EKeys::S) || Hit(EKeys::BackSpace)) { JumpHint = -1; Me->ShowMessage(TEXT("ROTTA ANNULLATA"), 1.5f, true); }
		else if (To.IsZero() || RouteT > 9.f || !AEyeTerraSpace::InOrbit(this)) { JumpHint = -1; Me->ShowMessage(TEXT("ROTTA PERSA"), 1.5f, true); }
		else
		{
			const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Rot.Vector(), To), -1.f, 1.f)));
			if (Ang < 25.f) { JumpHold = FMath::Min(1.f, JumpHold + Dt / 1.4f); }
			HelmYaw = To.Rotation().Yaw;
			HelmPitch = FMath::Clamp(To.Rotation().Pitch, -60.f, 60.f);
			Me->SetView(HelmYaw, HelmPitch);
			if (JumpHold >= 1.f && Ang < (RouteT > 4.f ? 32.f : 4.f)) { const int32 Go = JumpHint; JumpHint = -1; StartJump(Go, Me); return; }
		}
	}
	else { JumpHold = 0.f; }
	const float SpaceScale = 1.f + 2.f * AEyeTerraSpace::SpaceAlpha(this);
	const bool bOrbit = AEyeTerraSpace::InOrbit(this);
	const bool bBoost = !bMenu && Down(EKeys::LeftShift);
	float MaxSpeed = bHyper ? (bOrbit ? 320000.f : 30000.f * SpaceScale) : (bBoost ? 12000.f : 4500.f) * SpaceScale;
	if (bBoost && bOrbit && !bHyper) { MaxSpeed *= 2.f; }
	if (bHyper && bOrbit) { MaxSpeed *= FMath::Clamp(AEyeTerraSpace::AltitudeOf(this, Pos) / 1500000.f, 1.f, 5.f); }   // (Claude di Manu) lontano corre di piu', vicino rallenta da sola
	if (!bMenu && Down(EKeys::X)) { Throttle = 0.f; bHyper = false; Vel = FVector::ZeroVector; }   // X: FERMA DI COLPO, anche in ipervelocita'
	else if (JumpHint >= 0) { Throttle = FMath::FInterpTo(Throttle, 2500.f, Dt, 2.5f); }
	else if (bHyper && Throttle > MaxSpeed) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, 400000.f); }
	else if (bHyper) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, bOrbit ? FMath::Max(90000.f, MaxSpeed * 0.45f) : 20000.f); }
	else if (!bMenu && (Down(EKeys::W) || bAutopilot)) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, bBoost ? 9000.f : 2600.f); }
	else if (!bMenu && Down(EKeys::X)) { Throttle = 0.f; bHyper = false; Vel = FVector::ZeroVector; }   // X: FERMA DI COLPO, a qualsiasi velocita'
	else if (!bMenu && Down(EKeys::S)) { Throttle = FMath::FInterpConstantTo(Throttle, -1500.f * SpaceScale, Dt, Throttle > 0.f ? 30000.f : 2500.f); }   // frena, poi indietro
	else if (EyeFlight::Get().bHover) { Throttle = FMath::FInterpConstantTo(Throttle, 0.f, Dt, Throttle > 6000.f ? 9000.f : 2600.f); }   // PlanetSide 2: resta sospesa
	else { Throttle = FMath::FInterpConstantTo(Throttle, FMath::Max(Throttle, 0.f), Dt, 1800.f); }
	if (!bHyper && Throttle > MaxSpeed) { Throttle = FMath::FInterpConstantTo(Throttle, MaxSpeed, Dt, 60000.f); }
	// COME PLANETSIDE 2 (Terra/EyeFlightControls): il MOUSE e' la prua (camera e cannoni la seguono), ALT sguardo
	// libero, A/D rollio e virata (o di lato), frecce su/giu' la prua
	const EyeFlight::FSettings& FS = EyeFlight::Get();
	if (!bHelmInit) { HelmYaw = Rot.Yaw; HelmPitch = Rot.Pitch; bHelmInit = true; bHelmFree = false; Me->SetView(HelmYaw, HelmPitch); }
	const bool bFreeLook = !bMenu && EyeFlight::FreeLook(PC);   // (Claude di Simo) ALT tenuto o K
	if (!bMenu) { EyeFlight::SteerWithMouse(Me, bFreeLook, HelmYaw, HelmPitch, 60.f, bHelmFree); }
	const float AD = bMenu ? 0.f : EyePad::Axis(PC, EKeys::D, EKeys::A);
	const float NoseKey = bMenu ? 0.f : (Down(EKeys::Up) ? 1.f : 0.f) - (Down(EKeys::Down) ? 1.f : 0.f);
	if (!FS.bStrafeAD) { HelmYaw += AD * 70.f * Dt; }
	HelmPitch = FMath::Clamp(HelmPitch + NoseKey * 55.f * Dt, -60.f, 60.f);
	if (!bMenu && !bFreeLook && (AD != 0.f || NoseKey != 0.f)) { Me->SetView(HelmYaw, HelmPitch); }
	const float Turn = bHyper ? 0.8f : 3.f;   // la navetta e' agile
	// (Claude di Manu) scatta come un caccia ma con peso: prende velocita', arriva, si ferma. In ipervelocita' gira larga
	const float TurnAcc = bHyper ? 60.f : 620.f;
	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + EyeFlight::Turn(FMath::FindDeltaAngleDegrees(Rot.Yaw, HelmYaw), YawSpin, bHyper ? 45.f : 150.f, TurnAcc, Turn * 2.f, Dt));
	Rot.Pitch = FMath::Clamp(Rot.Pitch + EyeFlight::Turn(HelmPitch - Rot.Pitch, PitchSpin, bHyper ? 35.f : 120.f, TurnAcc * 0.85f, Turn * 2.f, Dt), -60.f, 60.f);
	const float YawRate = YawSpin;
	const float Side = FS.bStrafeAD ? AD : 0.f;
	const float Vert = bMenu ? 0.f : (Down(EKeys::SpaceBar) ? 1.f : 0.f) - (Down(EKeys::LeftControl) ? 1.f : 0.f);
	const float RollKey = FS.bStrafeAD ? 0.f : AD;
	const float Idle = 1.f - FMath::Clamp(Vel.Size() / 1200.f, 0.f, 1.f);   // sospesa: dondola appena
	float RollNow = Rot.Roll;
	EyeMotion::Spring(RollNow, RollSpin, FMath::Clamp(YawRate * 0.42f + Side * 18.f + RollKey * 34.f, -62.f, 62.f) + Idle * 1.2f * FMath::Sin(Time * 0.8f), bHyper ? 3.5f : 7.f, Dt);
	Rot.Roll = RollNow;
	const FVector Right = FRotationMatrix(FRotator(0.f, Rot.Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	const FVector Want = Rot.Vector() * Throttle + FVector(0.f, 0.f, Vert * 3000.f * SpaceScale) + Right * Side * 2000.f * SpaceScale;
	const bool bBrake = !bMenu && (Down(EKeys::X) || (Down(EKeys::S) && Throttle > 0.f));
	Vel = FMath::VInterpTo(Vel, Want, Dt, bHyper ? 1.2f : (bBrake ? (Down(EKeys::X) ? 14.f : 7.f) : 2.f));   // in frenata si ferma in un attimo
	// NON SI ENTRA NEL PIANETA (prima la navetta attraversava tutto): il tratto del fotogramma si controlla tutto
	if (const float Impact = EyeFlight::SweepGround(this, Pos, Vel, Dt, 450.f, true); Impact > 0.f)
	{
		Throttle = FMath::Min(Throttle, Vel.Size());
		if (bHyper) { bHyper = false; Me->ShowMessage(TEXT("SUOLO! IPERVELOCITA' SPENTA"), 1.5f, true); }
		if (Impact > 2500.f)
		{
			AEyeSurvivor::Shake(this, Pos, FMath::Min(2.f, Impact / 3000.f), 6000.f);
			Sfx(this, TEXT("metal_break"), Pos, 1.f, 0.7f);
			Me->ShowMessage(TEXT("SCHIANTO!"), 1.2f, true);
		}
	}
	// (Claude di Simo) GIGANTI, CORAZZATE E BASE SPAZIALE SONO SOLIDI: ci si sbatte contro, non si passa (tutto il tratto del
	// fotogramma, a passi corti: col turbo in orbita sono piu' di 10 m a fotogramma e si passava attraverso)
	{
		FVector N;
		FVector C = Pos;
		const bool bHit = EyeSolid::Sweep(this, C, Vel * Dt, 450.f, &N);
		Pos = C;
		if (bHit)
		{
			const float Into = -FVector::DotProduct(Vel, N);
			if (Into > 0.f)
			{
				if (AEyeSkyWar* RSW = AEyeSkyWar::Get(this)) { RSW->Ram(Pos - N * 450.f, Into); }   // (Claude di Manu) l'urto stacca i pezzi dell'incrociatore
				Vel += N * Into * 1.3f;   // un piccolo rimbalzo
				Throttle = FMath::Min(Throttle, Vel.Size());
				if (bHyper) { bHyper = false; }
				if (Into > 2500.f) { AEyeSurvivor::Shake(this, Pos, FMath::Min(2.f, Into / 3000.f), 6000.f); Sfx(this, TEXT("metal_break"), Pos, 1.f, 0.7f); Me->ShowMessage(TEXT("SCHIANTO!"), 1.2f, true); }
			}
		}
	}
	if (!bMenu && Down(EKeys::LeftMouseButton)) { FireGuns(Me); }
	if (Engine) { Engine->SetIntensity(FMath::Clamp(Throttle / 4500.f, 0.05f, 2.f) * 50000.f); }
	// (Claude di Manu) vicino alla nave-casa: si rientra nell'hangar
	if (const AEyeTerraBase* B = AEyeTerraBase::Get(this); B && B->GetShipStage() >= EyeItems::ShipFlyStage && FVector::Dist(B->GetShipCenter(), Pos) < 15000.f && FMath::Fmod(Time, 4.f) < Dt)
	{
		Me->ShowMessage(TEXT("NAVE-CASA VICINA: U PER RIENTRARE NELL'HANGAR"), 2.5f);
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
	const FVector From = LocalToWorld(FVector(WingLen + 0.5f, GunSide ? 1.5f : 6.5f, 2.5f));
	if (Me) { Me->LockAim(From, Vel, 16000.f, Target); }   // LOCK ON: dove sara' il bersaglio agganciato
	const FVector Dir = (Target - From).GetSafeNormal();
	const FVector V = Dir * 16000.f + Vel;
	Sp->FireCannonball(From + Dir * 150.f, V, true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(From, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.12f); }
	Sfx(this, TEXT("naval_gun"), From, 0.9f, FMath::FRandRange(1.1f, 1.3f));
	AEyeSurvivor::Shake(this, Eye, 0.15f, 3000.f);
	if (EyeNet::IsNet(this) && Me) { Me->SendCannonShot(From + Dir * 150.f, V); }
}

// ----------------------------------------------------------------------
// (Claude di Simo) GLI STESSI COMANDI DELLA NAVE-CASA: in rete chi entra guida la navetta, e gli mancavano
// ----------------------------------------------------------------------
void AEyeWingShip::DebugKey(TCHAR Key, AEyeSurvivor* By)
{
	if (Key == TEXT('V'))
	{
		// (Claude di Manu) cabina coi comandi, telecamera del muso, da fuori
		if (bCockpitView && !bNoseCam) { bNoseCam = true; }
		else { bCockpitView = !bCockpitView; bNoseCam = false; }
		if (By) { By->ShowMessage(!bCockpitView ? TEXT("VISTA DA FUORI") : bNoseCam ? TEXT("TELECAMERA DEL MUSO") : TEXT("CABINA"), 1.2f); }
	}
	else if (Key == TEXT('L'))
	{
		// come F: vicino alla nave-casa in volo si scende sul ponte, se no si atterra
		const AEyeTerraBase* HB = AEyeTerraBase::Get(this);
		bAutopilot = false;
		if (HB && HB->IsFlying() && FVector::Dist(HB->GetShipCenter(), Pos) < 8000.f) { if (By) { StandUp(By); } }
		else { StartLanding(By); }
	}
	else if (Key == TEXT('P'))
	{
		bAutopilot = !bAutopilot;
		if (bAutopilot && Throttle < 3000.f) { Throttle = 3000.f; }
		if (By)
		{
			By->ShowMessage(bAutopilot ? TEXT("AUTOPILOTA INSERITO: TIENE LA SPINTA (S O X PER RIPRENDERE LA GUIDA)") : TEXT("AUTOPILOTA SPENTO: GUIDI TU"), 2.5f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.6f, bAutopilot ? 1.3f : 0.8f); }
		}
	}
	else if (Key == TEXT('Q')) { FireBroadside(-1, By); }
	else if (Key == TEXT('E')) { FireBroadside(1, By); }
}

void AEyeWingShip::FireBroadside(int32 Side, AEyeSurvivor* Me)
{
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	if (!Sp || BroadsideReady > 0.f)
	{
		return;
	}
	BroadsideReady = 1.2f;
	LastSide = Side;
	// una bordata piccola: tre palle dal fianco, piu' lo slancio della navetta
	const FVector Fw = Rot.Vector();
	const FVector Right = FRotationMatrix(Rot).GetUnitAxis(EAxis::Y) * (float)Side;
	for (int32 i = -1; i <= 1; ++i)
	{
		const FVector From = Pos + Right * 700.f + Fw * (i * 450.f);
		const FVector V = (Right + FVector(0.f, 0.f, 0.04f) + Fw * (FMath::FRandRange(-0.03f, 0.03f))).GetSafeNormal() * 15000.f + Vel;
		Sp->FireCannonball(From, V, true);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Flash(From, FLinearColor(1.f, 0.6f, 0.25f), 16.f, 2000.f, 0.15f);
			FX->Smoke(From, 2, 120.f, FLinearColor(0.3f, 0.29f, 0.27f), 1.5f, 60.f);
		}
		if (EyeNet::IsNet(this) && Me) { Me->SendCannonShot(From, V); }
	}
	Sfx(this, TEXT("naval_gun"), Pos, 1.f, 0.9f);
	AEyeSurvivor::Shake(this, Pos, 0.3f, 4000.f);
	if (Me) { Me->ShowMessage(Side < 0 ? TEXT("BORDATA A SINISTRA") : TEXT("BORDATA A DESTRA"), 0.8f); }
}

void AEyeWingShip::StartJump(int32 Target, AEyeSurvivor* By)
{
	if (Target < 0 || Target == EyeBody || JumpTime >= 0.f || Target == PlanetAtWorld(Pos.X))
	{
		return;
	}
	JumpTime = 0.f;
	JumpTarget = Target;
	JumpHint = -1;
	JumpHold = 0.f;
	bHyper = false;
	bAutopilot = false;
	const AEyeTerraSpace* LSp = AEyeTerraSpace::Get(this);
	const int32 From = AEyeTerraSpace::FreePlanet(this) >= 0 ? AEyeTerraSpace::FreePlanet(this) : PlanetAtWorld(Pos.X);
	JumpLength = LSp ? LSp->VoyageSeconds(From, Target) : 5.f;
	if (By) { By->ShowMessage(FString::Printf(TEXT("VIAGGIO VERSO %s"), *BodyName(Target)), 2.f, true); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 0.9f, 1.6f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Pos + Rot.Vector() * 2500.f, FLinearColor(0.6f, 0.8f, 1.f), 30.f, 9000.f, 0.35f); }
	UE_LOG(LogTemp, Display, TEXT("EyeWingTrip: la navetta parte dal pianeta %d verso %d"), PlanetAtWorld(Pos.X), Target);
}

bool AEyeWingShip::TakeRoute(AEyeSurvivor* By)
{
	const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	const int32 Aimed = Sp ? Sp->GetAimedPlanet() : -1;
	if (!By || Aimed < 0 || Aimed == EyeBody || AEyeTerraSpace::SpaceAlpha(this) < 0.5f) { return false; }
	if (!AEyeTerraSpace::InOrbit(this)) { By->ShowMessage(FString::Printf(TEXT("PER ANDARE SU %s SALI SOPRA 2,5 KM"), *BodyName(Aimed)), 2.5f, true); return false; }
	bool bBlocked = false;
	Sp->GetDirTo(Aimed, bBlocked);
	if (bBlocked) { By->ShowMessage(FString::Printf(TEXT("%s E' DIETRO IL PIANETA: GIRACI INTORNO"), *BodyName(Aimed)), 2.5f, true); return true; }
	JumpHint = Aimed;
	JumpHold = RouteT = 0.f;
	bHyper = false;
	By->ShowMessage(FString::Printf(TEXT("ROTTA SU %s   |   J ANNULLA"), *BodyName(Aimed)), 2.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("eye_whisper"), 0.8f, 0.5f); }
	return true;
}

void AEyeWingShip::UpdateJump(float Dt, AEyeSurvivor* Me)
{
	JumpTime += Dt;
	// (Claude di Simo) X o BACKSPACE: viaggio annullato, si rallenta e si resta qui
	{
		const APlayerController* JPC = Me ? Cast<APlayerController>(Me->GetController()) : nullptr;
		if (JPC && (JPC->WasInputKeyJustPressed(EKeys::X) || JPC->WasInputKeyJustPressed(EKeys::BackSpace)))
		{
			JumpTime = -1.f;
			Vel = Rot.Vector() * 2000.f;
			Throttle = 2000.f;
			if (Me) { Me->ShowMessage(TEXT("VIAGGIO ANNULLATO"), 2.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeWingTrip: annullato"));
			return;
		}
		if (Me && JumpTime >= 0.4f && JumpTime - Dt < 0.4f) { Me->ShowMessage(TEXT("X: ANNULLA IL VIAGGIO"), 2.f, false); }
	}
	// (Claude di Manu) la navetta quasi non si muove: a correre e' il sistema intorno (EyeTerraPlanets). Il muso resta sulla meta
	Vel = Rot.Vector() * 1500.f;
	Pos += Vel * Dt;
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	if (Sp && !Sp->GetTripDir().IsZero())
	{
		const FRotator To = Sp->GetTripDir().Rotation();
		HelmYaw = To.Yaw;
		HelmPitch = FMath::Clamp(To.Pitch, -60.f, 60.f);
		Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + EyeFlight::Turn(FMath::FindDeltaAngleDegrees(Rot.Yaw, HelmYaw), YawSpin, 90.f, 260.f, 4.f, Dt));
		Rot.Pitch = FMath::Clamp(Rot.Pitch + EyeFlight::Turn(HelmPitch - Rot.Pitch, PitchSpin, 70.f, 220.f, 4.f, Dt), -60.f, 60.f);
		float RollNow = Rot.Roll;
		EyeMotion::Spring(RollNow, RollSpin, FMath::Clamp(YawSpin * 0.42f, -40.f, 40.f), 3.5f, Dt);
		Rot.Roll = RollNow;
		if (Me && !EyeFlight::FreeLook(GetWorld()->GetFirstPlayerController())) { Me->SetView(HelmYaw, HelmPitch); }
	}
	AEyeSurvivor::Shake(this, Pos, Dt * 0.1f, 6000.f);
	if (JumpTime < JumpLength) { return; }
	// l'arrivo: davanti alla meta, con lo stesso muso
	JumpTime = -1.f;
	if (Sp && InSystem(JumpTarget)) { Pos = Sp->Arrive(JumpTarget, Pos); }
	else { Pos.X = PlanetCenterX(JumpTarget); }
	Vel = Rot.Vector() * 45000.f;
	Throttle = 45000.f;
	ApplyTransform();
	const FPlanetInfo& PInfo = Planet(JumpTarget);
	if (Me) { Me->ShowMessage(FString::Printf(TEXT("%s - %s"), *PInfo.Name, *PInfo.Desc), 5.f, true); }
	SendNet(0.f, true);
	UE_LOG(LogTemp, Display, TEXT("EyeWingTrip: arrivata davanti al pianeta %d (quota %.0f m)"), JumpTarget, AEyeTerraSpace::AltitudeOf(this, Pos) / 100.f);
	AEyeSurvivor::Shake(this, Pos, 0.35f, 20000.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Pos + Rot.Vector() * 3000.f, FLinearColor(0.7f, 0.85f, 1.f), 40.f, 12000.f, 0.35f); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("explosion_far"), 0.8f, 0.6f); }
}

void AEyeWingShip::SitDown(AEyeSurvivor* By)
{
	if (!By) { return; }
	bPiloted = true;
	bHelmInit = false;
	bComing = false;
	Pilot = By;
	Tags.Remove(TEXT("DeckParked")); AlignCap=INDEX_NONE; PilotTime = 0.f;
	if (DeckPhase == 2)
	{
		// (Claude di Manu) riparte dalla pista: i suoi blocchi non sono piu' del ponte
		if (AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, DeckCap)) { D->UnstampShip(this); DeckPhase = 3; DeckT = 0.f; }
		else { LeaveDeck(); }
	}
	Throttle = 0.f;
	TakeOff();   // se era posata, i blocchi tornano nave
	By->CloseMenu();
	By->SetRiding(true);
	By->AddTickPrerequisiteActor(this);   // (Claude di Manu) prima la navetta e poi gli occhi: se no la cabina trema
	By->Teleport(LocalToWorld(HelmLocal()));
	By->SetView(Rot.Yaw, 0.f);
	By->ShowMessage(EyeStory::Active() ? TEXT("LA NAVETTA RUBATA   |   [W/S] SPINTA   |   [V] VISTA   |   [F] ATTERRA") : TEXT("NAVETTA   |   [W/S] SPINTA   |   [V] VISTA   |   [U] TORNA NELL'HANGAR   |   [ALT GR] COMANDI"), 3.5f, false);
	Sfx(this, TEXT("ship_launch"), Pos, 0.8f, 1.2f);
	SendNet(0.f, true);
}

void AEyeWingShip::StandUpPublic(AEyeSurvivor* By)
{
	if (!By || !bPiloted || Pilot.Get() != By) { return; }
	bPiloted = false;
	bHyper = false;
	JumpHint = -1;
	Throttle = 0.f;
	Pilot.Reset();
	By->SetRiding(false);
	SendNet(0.f, true);
}

void AEyeWingShip::StandUp(AEyeSurvivor* By)
{
	if (!By) { return; }
	// (Claude di Manu) vicino a un incrociatore si atterra sulla sua pista
	if (const AEyeSkyWar* DS = AEyeSkyWar::Get(this); DS && DeckPhase == 0 && !EyeStory::Active()) { if (const int32 Cap = DS->FindCapitalNear(Pos, 45000.f, true); Cap >= 0) { StartLanding(By); return; } }
	// (Edward) accanto a una nave pirata: F = arpione e arrembaggio; la navetta resta li' ad aspettare
	if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
	{
		const FVector Keep = Pos;
		bPiloted = false;
		bHyper = false;
		Throttle = 0.f;
		Pilot.Reset();
		By->SetRiding(false);
		if (Sp->BoardFromWing(By, this))
		{
			Vel = FVector::ZeroVector;
			SendNet(0.f, true);
			return;
		}
		// niente pirati vicini: come prima
		bPiloted = true;
		Pilot = By;
		By->SetRiding(true);
		Pos = Keep;
	}
	// si scende solo vicino a terra, o sulla nave-casa vicina
	const AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	const float Above = Pos.Z - GroundZ(this, Pos);
	FVector Dest;
	if (B && B->IsFlying() && FVector::Dist(B->GetShipCenter(), Pos) < 8000.f)
	{
		Dest = B->HangarPoint(FVector(20.f, 2.5f, 2.05f));   // (Claude di Manu) nell'hangar della nave-casa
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
	JumpHint = -1;
	Throttle = 0.f;
	Pilot.Reset();
	By->SetRiding(false);
	By->Teleport(Dest);
	By->ShowMessage(TEXT("SEI SCESO. LA NAVE TI ASPETTA (U PER RICHIAMARLA)"), 2.5f);
	SendNet(0.f, true);
}

void AEyeWingShip::StartDocking(AEyeSurvivor* By)
{
	// (Claude di Manu) non piu' il megazord: la navetta RIENTRA NELL'HANGAR dal portellone piu' vicino (pilota automatico)
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	AEyeSurvivor* Me = By ? By : EyeNet::LocalSurvivor(this);
	if (!B || B->GetShipStage() < EyeItems::ShipFlyStage)
	{
		if (Me) { Me->ShowMessage(TEXT("NON C'E' UNA NAVE-CASA CON L'HANGAR"), 2.5f); }
		return;
	}
	if (By && FVector::Dist(B->GetShipCenter(), Pos) > 15000.f)
	{
		By->ShowMessage(TEXT("TROPPO LONTANA: AVVICINATI ALLA NAVE-CASA (150 m)"), 2.f);
		return;
	}
	HangarDir = FVector::DotProduct(Pos - B->HangarPoint(FVector(18.f, 10.f, 5.f)), B->HangarSide()) >= 0.f ? 1.f : -1.f;
	HangarPhase = 0;
	DockGoal = -1;
	TakeOff();
	bLanding = false;
	bComing = false;
	bHyper = false;
	bAutopilot = false;
	Throttle = 0.f;
	if (Me) { Me->ShowMessage(TEXT("RIENTRO NELL'HANGAR..."), 2.f); }
	Sfx(this, TEXT("power_blink"), Pos, 0.8f, 0.8f);
	SendNet(0.f, true);
}

void AEyeWingShip::LaunchFromHangar(AEyeSurvivor* By)
{
	AEyeTerraBase* B = By ? AEyeTerraBase::Get(By) : nullptr;
	if (!B || !By || Mine(By)) { return; }
	const FVector At = B->HangarPoint(FVector(18.f, 10.f, 5.f));
	const FVector Up = (B->HangarPoint(FVector(18.f, 10.f, 6.f)) - At).GetSafeNormal();
	AEyeWingShip* W = Spawn(By->GetWorld(), At, B->HangarSide().Rotation().Yaw, true, EyeNet::LocalPlayerId(B));
	if (!W) { return; }
	W->Rot = FRotationMatrix::MakeFromXZ(B->HangarSide(), Up).Rotator();
	W->ApplyTransform();
	W->SitDown(By);
	W->HangarPhase = 2;
	W->HangarDir = 1.f;
	By->ShowMessage(TEXT("LA NAVETTA ESCE DAL PORTELLONE... POI GUIDI TU (U PER RIENTRARE)"), 3.f, true);
}

void AEyeWingShip::UpdateHangar(float Dt, AEyeSurvivor* Me)
{
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	if (!B || B->GetShipStage() < EyeItems::ShipFlyStage) { HangarPhase = -1; return; }
	const FVector Inside = B->HangarPoint(FVector(18.f, 10.f, 5.f));
	const FVector Out = B->HangarPoint(FVector(18.f, 10.f + HangarDir * 24.f, 5.f));
	const FVector Up = (B->HangarPoint(FVector(18.f, 10.f, 6.f)) - Inside).GetSafeNormal();
	const FVector SideDir = B->HangarSide() * HangarDir;   // dall'hangar verso fuori
	const FVector ShipVel = B->IsFlying() ? B->GetShipVelocity() : FVector::ZeroVector;
	Pos += ShipVel * Dt;
	const FVector Target = HangarPhase == 1 ? Inside : Out;
	const float D0 = FVector::Dist(Pos, Target);
	const float Speed = HangarPhase == 0 ? FMath::Max(2500.f, D0 * 1.6f) : 1300.f;
	Pos = FMath::VInterpConstantTo(Pos, Target, Dt, Speed);
	// esce col muso fuori; rientra col muso dentro
	const FVector Face = HangarPhase == 2 ? SideDir : -SideDir;
	Rot = FMath::RInterpTo(Rot, FRotationMatrix::MakeFromXZ(Face, Up).Rotator(), Dt, HangarPhase == 0 ? 2.5f : 6.f);
	Vel = ShipVel;
	const float D = FVector::Dist(Pos, Target);
	if (HangarPhase == 2 && D < 100.f)
	{
		HangarPhase = -1;
		Vel = ShipVel + SideDir * 1500.f;
		Throttle = 1500.f;
		if (Me && Pilot.Get() == Me) { Me->ShowMessage(TEXT("SEI FUORI: LA NAVETTA E' TUA"), 2.f); }
	}
	else if (HangarPhase == 0 && D < 150.f && Rot.Quaternion().AngularDistance(FRotationMatrix::MakeFromXZ(Face, Up).ToQuat()) < 0.15f)
	{
		HangarPhase = 1;
	}
	else if (HangarPhase == 1 && D < 60.f)
	{
		Stow(Me);
		return;
	}
	if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted) { P->Teleport(LocalToWorld(HelmLocal())); }
	if (Engine) { Engine->SetIntensity(20000.f); }
	ApplyTransform();
	SendNet(Dt, false);
}

void AEyeWingShip::Stow(AEyeSurvivor* Me)
{
	// nell'hangar: la navetta torna al suo posto (quella a cubetti della nave-casa), il pilota scende accanto
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
	if (AEyeSurvivor* P = Pilot.Get())
	{
		bPiloted = false;
		Pilot.Reset();
		P->SetRiding(false);
		if (B) { P->Teleport(B->HangarPoint(FVector(20.f, 2.5f, 2.05f))); }
		P->ShowMessage(TEXT("NAVETTA NELL'HANGAR. F SULLA NAVETTA PER RIPARTIRE"), 3.f, true);
	}
	Sfx(this, TEXT("metal_break"), Pos, 0.7f, 1.2f);
	HangarPhase = -1;
	bGone = true;   // per la rete: non e' piu' fuori
	SendNet(0.f, true);
	Destroy();
}

bool AEyeWingShip::PushSolid(FVector& Center, float Radius) const
{
	if (bGone || IsActorBeingDestroyed() || HangarPhase >= 0 || (bLocal ? bLanded : NetLast.bLanded)) { return false; }
	if (FVector::DistSquared(Center, Pos) > FMath::Square(WingLen * VoxelSize + Radius)) { return false; }
	const FVector Half = CenterLocal() * VoxelSize;
	FVector L = Rot.UnrotateVector(Center - Pos) + Half;   // cm, dall'angolo della navetta
	const FIntVector A(FMath::FloorToInt((L.X - Radius) / VoxelSize), FMath::FloorToInt((L.Y - Radius) / VoxelSize), FMath::FloorToInt((L.Z - Radius) / VoxelSize));
	const FIntVector Bm(FMath::FloorToInt((L.X + Radius) / VoxelSize), FMath::FloorToInt((L.Y + Radius) / VoxelSize), FMath::FloorToInt((L.Z + Radius) / VoxelSize));
	bool bPushed = false;
	for (int32 x = A.X; x <= Bm.X; ++x) for (int32 y = A.Y; y <= Bm.Y; ++y) for (int32 z = A.Z; z <= Bm.Z; ++z)
	{
		if (!Cells.Contains(FIntVector(x, y, z))) { continue; }
		const FVector Lo = FVector(x, y, z) * VoxelSize, Hi = Lo + FVector(VoxelSize);
		const FVector Cl(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
		const FVector D = L - Cl;
		const float Dist = D.Size();
		if (Dist >= Radius) { continue; }
		if (Dist < KINDA_SMALL_NUMBER)
		{
			const FVector In(FMath::Min(L.X - Lo.X, Hi.X - L.X), FMath::Min(L.Y - Lo.Y, Hi.Y - L.Y), FMath::Min(L.Z - Lo.Z, Hi.Z - L.Z));
			const FVector Mid = (Lo + Hi) * 0.5f;
			if (In.Z <= In.X && In.Z <= In.Y) { L.Z = (L.Z >= Mid.Z ? Hi.Z + Radius : Lo.Z - Radius); }
			else if (In.X <= In.Y) { L.X = (L.X >= Mid.X ? Hi.X + Radius : Lo.X - Radius); }
			else { L.Y = (L.Y >= Mid.Y ? Hi.Y + Radius : Lo.Y - Radius); }
		}
		else { L = Cl + D / Dist * Radius; }
		bPushed = true;
	}
	if (bPushed) { Center = Pos + Rot.RotateVector(L - Half); }
	return bPushed;
}

void AEyeWingShip::Undock(AEyeSurvivor* By)
{
	if (Dock < 0) { return; }
	AEyeTerraBase* B = AEyeTerraBase::Near(this, Pos);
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
	W.bOut = !bGone;   // (Claude di Simo) esplosa: sparisce anche dagli altri
	W.Pos = Pos;
	W.Yaw = Rot.Yaw;
	W.Pitch = Rot.Pitch;
	W.Roll = Rot.Roll;
	W.Vel = Vel;
	W.bPiloted = bPiloted;
	W.Dock = (int8)Dock;
	W.bLanded = bLanded;
	W.Fac = (uint8)Fac;
	if (bPiloted || bLanded) { MySpace = bLanded ? -1 : AEyeTerraSpace::FreePlanet(this); }
	W.Space = (int8)MySpace;
	W.Hull = (uint8)FMath::Clamp(FMath::RoundToInt(Hull), 0, 100);
	W.Shield = (uint8)FMath::Clamp(FMath::RoundToInt(Shield), 0, 100);
	if (!EyeNet::IsClient(this))
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->SetWing(W); }
	}
	else if (AEyeTerraController* PC = EyeNet::LocalController(this))
	{
		PC->Server_Wing(W);
	}
}

// ----------------------------------------------------------------------
// ATTERRAGGIO VERO (F al timone): si raddrizza, scende dritta, schiaccia, si posa
// ----------------------------------------------------------------------
namespace
{
}

void AEyeWingShip::Footprint(TArray<EyeLanding::FColumn>& Out) const
{
	Out.Reset(LocalCols.Num());
	for (const FIntVector& L : LocalCols)
	{
		const FIntVector V = AEyeVoxelWorld::ToVoxel(LocalToWorld(FVector(L.X + 0.5f, L.Y + 0.5f, L.Z + 0.5f)));
		Out.Add({ FIntPoint(V.X, V.Y), V.Z });
	}
}

void AEyeWingShip::StartLanding(AEyeSurvivor* By)
{
    if (By)
    {
        AEyeSkyWar* Fleet=AEyeSkyWar::Get(this);
        const int32 Cap=Fleet && !EyeStory::Active() ? Fleet->FindCapitalNear(Pos,45000.f,true) : INDEX_NONE;   // (Claude di Manu) da 450 m la manovra la fa lei
        if (Cap>=0)
        {
            Throttle=0.f; Vel=FVector::ZeroVector; bAutopilot=false; bHyper=false;
            if (!StartDeckLanding(Cap,By))
            {
                AlignCap=Cap; AlignWait=20.f;
                By->ShowMessage(TEXT("L'INCROCIATORE SI RADDRIZZA PER FARTI ATTERRARE   |   [X] ANNULLA"),4.f,true);
            }
            return;
        }
        if (AEyeTerraSpace* Space=AEyeTerraSpace::Get(this); Space && Space->HasNearbyDeck(Pos)) { StandUp(By); return; }
    }
	if (AEyeTerraSpace::InOrbit(this))
	{
		if (By) { By->ShowMessage(TEXT("IN ORBITA NON SI ATTERRA: SCENDI SOTTO I 2,5 KM (CTRL)"), 2.5f, true); }
		return;
	}
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		if (W->GetGen().Sample(FMath::FloorToInt(Pos.X / VoxelSize), FMath::FloorToInt(Pos.Y / VoxelSize)).Height <= WaterLevel + 1)
		{
			// (Claude di Simo) dice anche dov'e' la terra piu' vicina (dopo un viaggio si arriva spesso sul mare)
			FString Where;
			for (int32 Ring = 1; Ring <= 200 && Where.IsEmpty(); ++Ring)
			{
				const double Rad = Ring * 40.0 * VoxelSize;
				for (int32 a = 0; a < 32; ++a)
				{
					const double Ang = (a + (Ring % 2) * 0.5) * (2.0 * PI / 32.0);
					const FVector Q = Pos + FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 0.0);
					if (EyeTerra::PlanetAtWorld(Q.X) != EyeTerra::PlanetAtWorld(Pos.X)) { continue; }
					if (W->GetGen().Sample(FMath::FloorToInt(Q.X / VoxelSize), FMath::FloorToInt(Q.Y / VoxelSize)).Height > WaterLevel + 5)
					{
						const FVector Fw = By ? By->GetView().Vector().GetSafeNormal2D() : FVector::ForwardVector;
						const FVector Dir = (Q - Pos).GetSafeNormal2D();
						const float Fd = FVector::DotProduct(Fw, Dir);
						const float Rt = FVector::CrossProduct(Fw, Dir).Z;
						const TCHAR* Side = Fd > 0.7f ? TEXT("DAVANTI") : (Fd < -0.7f ? TEXT("DIETRO") : (Rt > 0.f ? TEXT("A DESTRA") : TEXT("A SINISTRA")));
						Where = FString::Printf(TEXT(": TERRA A %.1f KM, "), Rad / 100000.0) + Side;
						break;
					}
				}
			}
			if (By) { By->ShowMessage(FString(TEXT("SOTTO C'E' IL MARE")) + (Where.IsEmpty() ? FString(TEXT(": CERCA TERRA PER ATTERRARE")) : Where), 3.f, true); }
			return;
		}
	}
	bLanding = true;
	bHyper = false;
	Throttle = 0.f;
	PadZ = INT_MIN;
	LandYaw = Snap90(Rot.Yaw);
	LandXY = FVector(SnapVox(Pos.X), SnapVox(Pos.Y), 0.f);
	if (By) { By->ShowMessage(TEXT("ATTERRAGGIO: LA NAVE SI RADDRIZZA, SCENDE E SCHIACCIA QUELLO CHE TROVA"), 3.f, true); }
	Sfx(this, TEXT("power_blink"), Pos, 0.8f, 0.7f);
	SendNet(0.f, true);
}

void AEyeWingShip::UpdateLanding(float Dt, AEyeSurvivor* Me)
{
	const FVector Old = Pos;
	// si raddrizza e si mette dritta sulla griglia dei blocchi (cosi' i blocchi si posano giusti)
	const float DY = FMath::FindDeltaAngleDegrees(Rot.Yaw, LandYaw);
	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + FMath::Clamp(DY, -60.f * Dt, 60.f * Dt));
	Rot.Pitch = FMath::FInterpConstantTo(Rot.Pitch, 0.f, Dt, 40.f);
	Rot.Roll = FMath::FInterpConstantTo(Rot.Roll, 0.f, Dt, 40.f);
	const float DXY = FVector::Dist2D(Pos, LandXY);
	Pos.X = FMath::FInterpConstantTo(Pos.X, LandXY.X, Dt, FMath::Max(300.f, DXY * 2.f));
	Pos.Y = FMath::FInterpConstantTo(Pos.Y, LandXY.Y, Dt, FMath::Max(300.f, DXY * 2.f));
	const bool bAligned = FMath::Abs(DY) < 0.5f && FMath::Abs(Rot.Pitch) < 0.5f && FMath::Abs(Rot.Roll) < 0.5f && DXY < 2.f;
	if (bAligned)
	{
		Rot = FRotator(0.f, LandYaw, 0.f);
		Pos.X = LandXY.X;
		Pos.Y = LandXY.Y;
	}
	const float Ground = GroundZ(this, Pos);
	TArray<EyeLanding::FColumn> Cols;
	// a 100 m dal suolo (e dritta) sceglie la piazzola: il suolo vero sotto la pancia, non alberi o tetti
	if (PadZ == INT_MIN && bAligned && Pos.Z - Ground < 200.f * VoxelSize)
	{
		Footprint(Cols);
		if (!EyeLanding::FindPad(this, Cols, PadZ))
		{
			PadZ = INT_MIN;
			bLanding = false;
			if (Me) { Me->ShowMessage(TEXT("SOTTO C'E' IL MARE: ATTERRAGGIO ANNULLATO"), 2.5f, true); }
			return;
		}
		auto InBox = [this](const FVector& P)
		{
			const FVector L = Rot.UnrotateVector(P - Pos) / VoxelSize + CenterLocal();
			return L.X >= -1.f && L.X <= WingLen + 1.f && L.Y >= -1.f && L.Y <= WingW + 1.f;
		};
		EyeLanding::CrushPawns(this, Pos, WingLen * VoxelSize, InBox);
	}
	float DownTo;
	float Speed;
	if (PadZ == INT_MIN)
	{
		// ancora alta (o non ancora dritta): scende veloce fino a 100 m dal suolo
		DownTo = FMath::Min(Pos.Z, Ground + 190.f * VoxelSize);   // mai su: se e' gia' bassa resta li' finche' non e' dritta
		Speed = FMath::Clamp((Pos.Z - DownTo) * 1.2f, 600.f, 9000.f);
	}
	else
	{
		// la pancia si appoggia sul voxel sopra la piazzola
		int32 MinZ = INT_MAX;
		for (const FIntVector& L : LocalCols) { MinZ = FMath::Min(MinZ, L.Z); }
		DownTo = (PadZ + 1 - MinZ) * VoxelSize + CenterLocal().Z * VoxelSize;
		Speed = FMath::Clamp((Pos.Z - DownTo) * 1.5f, 260.f, 5000.f);
		// SCHIACCIA: quello che sta sotto la pancia salta via mentre scende
		if (Cols.Num() == 0) { Footprint(Cols); }
		if (EyeLanding::CrushSlab(this, Cols, 3, 1, PadZ, Pos, 20) > 0)
		{
			Speed = 260.f;
			CrushSfx -= Dt;
			if (CrushSfx <= 0.f)
			{
				CrushSfx = 0.35f;
				AEyeSurvivor::Shake(this, Pos, 0.45f, 8000.f);
				Sfx(this, TEXT("metal_break"), Pos - FVector(0.f, 0.f, 300.f), 0.9f, FMath::FRandRange(0.55f, 0.8f));
			}
		}
	}
	Pos.Z = FMath::FInterpConstantTo(Pos.Z, DownTo, Dt, Speed);
	Vel = (Pos - Old) / FMath::Max(Dt, 0.001f);
	if (Engine) { Engine->SetIntensity(30000.f); }
	if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted) { P->Teleport(LocalToWorld(HelmLocal())); }
	if (PadZ != INT_MIN && FMath::Abs(Pos.Z - DownTo) < 1.f)
	{
		Pos.Z = DownTo;
		Settle(Me);
	}
}

void AEyeWingShip::Settle(AEyeSurvivor* Me)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// esatta sulla griglia: i blocchi vanno nel mondo dove si vede la nave
	Rot = FRotator(0.f, Snap90(Rot.Yaw), 0.f);
	Pos = FVector(SnapVox(Pos.X), SnapVox(Pos.Y), SnapVox(Pos.Z));
	Vel = FVector::ZeroVector;
	Throttle = 0.f;
	bHyper = false;
	bLanding = false;
	bComing = false;
	PadZ = INT_MIN;
	if (!W)
	{
		return;
	}
	TArray<EyeLanding::FColumn> Cols;
	Footprint(Cols);
	auto InBox = [this](const FVector& P)
	{
		const FVector L = Rot.UnrotateVector(P - Pos) / VoxelSize + CenterLocal();
		return L.X >= -1.f && L.X <= WingLen + 1.f && L.Y >= -1.f && L.Y <= WingW + 1.f && L.Z >= -3.f && L.Z <= CellTop + 2.f;
	};
	EyeLanding::CrushPawns(this, Pos, WingLen * VoxelSize, InBox);
	// quello che resta dentro lo scafo (un masso, un muro, la collina) si schiaccia
	int32 MinZ = INT_MAX;
	for (const FIntVector& L : LocalCols) { MinZ = FMath::Min(MinZ, L.Z); }
	EyeLanding::CrushSlab(this, Cols, 0, CellTop - MinZ, -1000000, Pos, 30);
	// i blocchi della nave entrano nel mondo (passano dalla rete: gli altri la vedono posata e ci camminano)
	Placed.Reset();
	for (const TPair<FIntVector, uint8>& C : Cells)
	{
		const FIntVector V = AEyeVoxelWorld::ToVoxel(LocalToWorld(FVector(C.Key) + FVector(0.5f)));
		if (W->GetVoxel(V) != 0) { continue; }   // indistruttibile: resta quello
		W->SetVoxel(V, HiddenHull);
		Placed.Add(V, HiddenHull);
	}
	bLanded = true;
	EyeLanding::Touchdown(this, LocalToWorld(FVector(WingLen * 0.5f, WingW * 0.5f, MinZ)), WingLen * VoxelSize * 0.6f);
	// chi era al timone resta in piedi sul ponte
	if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted)
	{
		P->SetRiding(false);
		P->Teleport(StepOut());
	}
	bPiloted = false;
	Pilot.Reset();
	if (Me) { Me->ShowMessage(TEXT("ATTERRATA. F VICINO ALLA NAVE: AL TIMONE E SI RIPARTE"), 3.f, true); }
	SendNet(0.f, true);
}

FVector AEyeWingShip::StepOut() const
{
	// chi scende si trova accanto alla navetta, dove c'e' posto
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Try[6] = { FVector(6.f, -1.6f, 0.f), FVector(6.f, WingW + 1.6f, 0.f), FVector(-1.8f, 4.f, 0.f), FVector(WingLen + 1.8f, 4.f, 0.f), FVector(10.f, -1.6f, 0.f), FVector(10.f, WingW + 1.6f, 0.f) };
	for (float Up = 0.f; W && Up <= 4.f; Up += 1.f)
	{
		for (const FVector& T : Try)
		{
			bool bFree = true;
			for (int32 x = -1; x <= 1 && bFree; ++x) for (int32 y = -1; y <= 1 && bFree; ++y) for (int32 z = 0; z <= 4 && bFree; ++z)
			{
				bFree = !W->IsSolid(AEyeVoxelWorld::ToVoxel(LocalToWorld(T + FVector(x * 0.7f, y * 0.7f, Up + 0.5f + z))));
			}
			if (bFree) { return LocalToWorld(T + FVector(0.f, 0.f, Up + 0.1f)); }
		}
	}
	return LocalToWorld(FVector(6.f, 4.f, 6.5f));   // sul tetto
}

void AEyeWingShip::TakeOff()
{
	if (!bLanded)
	{
		return;
	}
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		// solo i blocchi ancora suoi (se qualcuno li ha rotti o cambiati, restano come sono)
		for (const TPair<FIntVector, uint8>& C : Placed)
		{
			if (W->GetVoxel(C.Key) == C.Value) { W->SetVoxel(C.Key, 0); }
			else if (W->GetVoxel(C.Key) != 255)
			{
				const FVector Local=Rot.UnrotateVector(W->VoxelCenter(C.Key)-Pos)/VoxelSize+CenterLocal();
				Cells.Remove(FIntVector(FMath::FloorToInt(Local.X),FMath::FloorToInt(Local.Y),FMath::FloorToInt(Local.Z)));
			}
		}
	}
	Placed.Reset();
	RefreshHull();
	bLanded = false;
	SendNet(0.f, true);
}

// --- le prove ---
AEyeWingShip* AEyeWingShip::DebugCall(AEyeSurvivor* By, const FVector& At)
{
	if (!By) { return nullptr; }
	AEyeWingShip* W = Mine(By);
	if (!W) { W = Spawn(By->GetWorld(), At, 0.f, true, EyeNet::LocalPlayerId(By)); }
	if (W) { if (W->Dock >= 0) { W->Undock(nullptr); } W->bLanded = false; W->Pos = At; W->bComing = false; W->ApplyTransform(); }   // (Claude di Simo) in volo davvero: non piu' parcheggiata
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

void AEyeWingShip::UpdateLandTest(AEyeTerraBase* Base)
{
	static int32 Step = 0;
	static float T = 0.f;
	static float StepT = 0.f;
	static FIntVector Tower;
	UWorld* World = Base->GetWorld();
	const float Dt = FMath::Min(World->GetDeltaSeconds(), 0.05f);
	T += Dt;
	StepT += Dt;
	AEyeSurvivor* P = EyeNet::LocalSurvivor(Base);
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Base);
	AEyeWingShip* W = Mine(Base);
	if (!P || !VW) { return; }
	auto Next = [](int32 S) { Step = S; StepT = 0.f; };
	auto Shot = [](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FString(Name), true, false);
		UE_LOG(LogTemp, Display, TEXT("EyeLandTest: foto %s"), Name);
	};
	auto LookFrom = [P, World](const FVector& Eye, const FVector& At)
	{
		if (AEyeTerraController* TC = Cast<AEyeTerraController>(World->GetFirstPlayerController())) { TC->CloseEyeMenu(); }
		P->Teleport(Eye);
		const FRotator R = (At - (Eye + FVector(0, 0, 160.f))).Rotation();
		P->SetView(R.Yaw, R.Pitch);
	};
	auto TowerLeft = [VW]()
	{
		int32 N = 0;
		for (int32 z = 0; z < 40; ++z) for (int32 y = 0; y < 6; ++y) for (int32 x = 0; x < 6; ++x)
		{
			if (VW->GetVoxel(Tower + FIntVector(x, y, z)) == Brick) { ++N; }
		}
		return N;
	};
	switch (Step)
	{
	case 0:
		if (T > 9.f)
		{
			// una torre di mattoni dove la nave atterrera'
			const FVector S = P->GetActorLocation() + FVector(0.f, 7000.f, 0.f);
			const FIntPoint C(FMath::FloorToInt(S.X / VoxelSize), FMath::FloorToInt(S.Y / VoxelSize));
			const int32 G = VW->GetGen().Sample(C.X, C.Y).Height;
			Tower = FIntVector(C.X - 3, C.Y - 3, G);
			for (int32 z = 0; z < 40; ++z) for (int32 y = 0; y < 6; ++y) for (int32 x = 0; x < 6; ++x) { VW->SetVoxel(Tower + FIntVector(x, y, z), Brick); }
			W = DebugCall(P, FVector(S.X, S.Y, (G + 80) * VoxelSize));
			if (W) { W->SitDown(P); W->StartLanding(P); }
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: torre %d blocchi, nave %s, atterraggio %d"), TowerLeft(), W ? TEXT("si") : TEXT("NO"), W ? (int32)W->bLanding : -1);
			Next(1);
		}
		break;
	case 1:
		if (W && FMath::Fmod(StepT, 1.f) < Dt)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: t %.0f z %.0f pad %d landing %d landed %d torre %d"), StepT, W->Pos.Z, W->PadZ, (int32)W->bLanding, (int32)W->bLanded, TowerLeft());
		}
		if (W && W->bLanded)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: POSATA in %.1f s, blocchi nel mondo %d, torre rimasta %d, pilota a cavallo %d"), StepT, W->Placed.Num(), TowerLeft(), (int32)P->IsRiding());
			LookFrom(W->Pos + FVector(-2500.f, -4500.f, 2500.f), W->Pos);
			Next(2);
		}
		else if (StepT > 60.f) { UE_LOG(LogTemp, Error, TEXT("EyeLandTest: la nave non si e' posata")); Next(9); }
		break;
	case 2:
		if (StepT > 1.5f) { Shot(TEXT("land_1_posata")); Next(3); }
		break;
	case 3:
		if (StepT > 1.f && W)
		{
			W->SitDown(P);
			int32 Left = 0;
			for (const TPair<FIntVector, uint8>& C : W->Placed) { Left += VW->GetVoxel(C.Key) == C.Value ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: ripartita, landed %d, blocchi rimasti %d"), (int32)W->bLanded, Left);
			Next(4);
		}
		break;
	case 4:
		if (StepT > 2.f && W)
		{
			// MEGAZORD: la nave-casa decolla, la tua si aggancia, la nave-casa si posa
			W->StandUp(P);
			FVector Cab; FRotator Look;
			if (Base->GetShipCabin(Cab, Look)) { P->Teleport(Cab); Base->DebugLaunch(P); }
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: decollo nave-casa %d"), (int32)Base->IsFlying());
			Next(5);
		}
		break;
	case 5:
		if (StepT > 6.f && W)
		{
			W->Pos = Base->GetShipCenter() + FVector(0.f, 0.f, 3000.f);
			W->DebugDock();
			Next(6);
		}
		break;
	case 6:
		if (W && W->Dock >= 0 && Base->IsDocked(W->Dock))
		{
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: agganciata al posto %d, ora la nave-casa atterra"), W->Dock);
			Base->DebugLand();
			Next(7);
		}
		else if (StepT > 30.f) { UE_LOG(LogTemp, Error, TEXT("EyeLandTest: aggancio fallito")); Next(9); }
		break;
	case 7:
		if (!Base->IsFlying())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeLandTest: MEGAZORD POSATO in %.1f s: la tua nave landed %d, blocchi %d, dock %d"), StepT, W ? (int32)W->bLanded : -1, W ? W->Placed.Num() : -1, W ? W->Dock : -9);
			if (W) { LookFrom(W->Pos + FVector(-4000.f, -7000.f, 3500.f), W->Pos); }
			Next(8);
		}
		else if (StepT > 90.f) { UE_LOG(LogTemp, Error, TEXT("EyeLandTest: la nave-casa non si e' posata")); Next(9); }
		break;
	case 8:
		if (StepT > 1.5f) { Shot(TEXT("land_2_megazord")); Next(9); }
		break;
	case 9:
		if (StepT > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeLandTest: fine")); FPlatformMisc::RequestExit(false); Next(10); }
		break;
	default:
		break;
	}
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
	if (CanDock() || (bFlying && bLanding && !bWrecking))   // atterrando il megazord resta unito
	{
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
		{
			if (!It->IsLocalShip()) { continue; }   // (Claude di Manu) qui si uniscono solo le mie
			const int32 D = It->GetDock();
			if (D >= 0 && D < 4) { Want |= (uint8)(1 << D); }
		}
		Want |= PirateMask;   // arrembaggio: la nave nemica presa coi rampini
	}
	else if (PirateMask)
	{
		PirateMask = 0;
		for (int32 s = 0; s < 4; ++s) { DockSource[s].Reset(); }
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
		const bool bEnemy = DockSource[Slot].Num() > 0;
		if (bEnemy) { Blocks = DockSource[Slot]; }   // arrembaggio: i blocchi della nave pirata
		else { GetDefaultShipBlocks(Blocks); }
		// (Claude di Manu) LA NAVE COMPATTA: non c'e' piu' il ponte di coperta. La passerella va da portellone a portellone
		// all'altezza del pavimento (z 1, si cammina da z 2), fra x 14 e 21: i portelloni sono gia' aperti su tutti e due i fianchi.
		// La nave nemica (arrembaggio) ha il ponte a z 14: la si abbassa perche' il suo ponte sia alla pari del nostro pavimento.
		constexpr int32 FloorZ = 1, BX0 = 13, BX1 = 22;
		int32 EnemyDz = 0;
		int32 MyEdge = Off + (Sign < 0 ? WingW - 1 : 0);
		if (bEnemy)
		{
			// la nave nemica e' piu' stretta: il suo bordo e' l'ultimo blocco del ponte verso la nave-casa
			int32 Lo = INT_MAX, Hi = INT_MIN;
			for (const TPair<FIntVector, uint8>& B : Blocks) { if (B.Key.Z == 14) { Lo = FMath::Min(Lo, B.Key.Y); Hi = FMath::Max(Hi, B.Key.Y); } }
			if (Lo <= Hi) { MyEdge = Off + (Sign < 0 ? Hi : Lo); }
			EnemyDz = FloorZ - 14;
		}
		const int32 NearOff = (Slot < 2) ? 0 : DockOffsetY(Slot - 2);
		const int32 NearEdge = NearOff + (Sign < 0 ? 0 : WingW - 1);
		auto IsGap = [&](int32 X, int32 Z) { return X >= BX0 + 1 && X <= BX1 - 1 && Z >= FloorZ + 1 && Z <= FloorZ + 3; };
		for (const TPair<FIntVector, uint8>& B : Blocks)
		{
			FIntVector L = B.Key;
			L.Z += EnemyDz;
			// arrembaggio: dal varco si entra sul ponte nemico (niente casse o sartiame proprio li')
			if (bEnemy && IsGap(L.X, L.Z) && FMath::Abs(L.Y + Off - MyEdge) <= 3) { continue; }
			const FIntVector V = ShipToWorld(L.X, L.Y + Off, L.Z);
			if (!ShipCells.Contains(V)) { ShipCells.Add(V, B.Value); DockAdded[Slot].Add(V, B.Value); }
		}
		// la passerella fra i due portelloni, con le ringhiere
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
			Add(FloorZ, bRail ? Hazard : Steel);
			if (bRail) { Add(FloorZ + 1, Steel); Add(FloorZ + 2, (y % 6 == 0) ? Lamp : Steel); }
		}
		// arrembaggio: il varco nella murata della nave nemica, all'altezza del pavimento
		if (bEnemy)
		{
			for (int32 x = BX0 + 1; x <= BX1 - 1; ++x)
			for (int32 z = FloorZ + 1; z <= FloorZ + 3; ++z)
			{
				const FIntVector V = ShipToWorld(x, MyEdge, z);
				if (const uint8* T = ShipCells.Find(V)) { DockRemoved[Slot].Add(V, *T); ShipCells.Remove(V); }
			}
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

void AEyeTerraBase::SetDockSource(int32 Slot, const TMap<FIntVector, uint8>* Cells)
{
	if (Slot < 0 || Slot > 3)
	{
		return;
	}
	// cambia quello che sta nel posto: si stacca il vecchio, SyncDocks rimette il nuovo
	if (IsDocked(Slot)) { MergeDock(Slot, false); }
	if (Cells && Cells->Num() > 0)
	{
		DockSource[Slot] = *Cells;
		PirateMask |= (uint8)(1 << Slot);
	}
	else
	{
		DockSource[Slot].Reset();
		PirateMask &= (uint8)~(1 << Slot);
	}
	SyncDocks();
}

bool AEyeTerraBase::IsSlotTaken(int32 Slot) const
{
	if (Slot < 0 || Slot > 3) { return true; }
	if (IsDocked(Slot) || ((PirateMask >> Slot) & 1)) { return true; }
	for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
	{
		if (It->GetDock() == Slot) { return true; }
	}
	return false;
}

// ======================================================================
// LE BASI DELLE FAZIONI: ogni nave al suo posto (piazzole del piazzale, vedi FGenerator::BasePad)
// ======================================================================
FVector AEyeWingShip::FreeSpot(const UObject* Ctx, const AEyeWingShip* Self, const FVector& Want, float& InOutYaw)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
	// dove stanno le altre navi (le mie copie degli altri, e quello che dice la rete)
	TArray<FVector> Others;
	if (World)
	{
		for (TActorIterator<AEyeWingShip> It(World); It; ++It) { if (*It != Self && !It->IsActorBeingDestroyed()) { Others.Add(It->Pos); } }
	}
	if (const AEyeNetState* NS = AEyeNetState::Get(Ctx))
	{
		const int32 MyId = EyeNet::LocalPlayerId(Ctx);
		for (const FEyeNetWing& E : NS->Wings) { if (E.bOut && E.Owner != MyId) { Others.Add(FVector(E.Pos)); } }
	}
	{ TArray<AEyeTerraBase*> Fleet; AEyeTerraBase::All(Ctx, Fleet); for (const AEyeTerraBase* B : Fleet) { if (B->GetShipStage() > 0) { Others.Add(B->GetShipCenter()); } } }
	auto Clear = [&Others](const FVector& P, float R) { for (const FVector& O : Others) { if (FVector::Dist2D(O, P) < R) { return false; } } return true; };
	auto OnGround = [VW, Ctx](FVector P)
	{
		float G = GroundZ(Ctx, P);
		if (VW)
		{
			FIntVector V; FVector Hit, N; float D = 0.f;
			if (VW->Raycast(P + FVector(0.f, 0.f, 15000.f), FVector(0.f, 0.f, -1.f), 30000.f, V, Hit, N, D)) { G = FMath::Max(G, Hit.Z); }
		}
		P.Z = G + 800.f;
		return P;
	};
	// alla base di casa: la prima piazzola libera
	EyeTerra::FPlace Home;
	if (VW && VW->GetGen().HomeBunker(Home) && FVector::Dist2D(Want, FVector(Home.Center.X, Home.Center.Y, 0.f) * VoxelSize) < 260.f * VoxelSize)
	{
		const int32 Start = EyeNet::IsNet(Ctx) ? FMath::Abs(EyeNet::LocalPlayerId(Ctx)) % EyeTerra::FGenerator::NumBasePads : 0;
		for (int32 i = 0; i < EyeTerra::FGenerator::NumBasePads; ++i)
		{
			const FIntPoint C = EyeTerra::FGenerator::BasePad(Home, Start + i);
			const FVector P(C.X * VoxelSize, C.Y * VoxelSize, (Home.Ground + 16) * VoxelSize);
			if (Clear(P, 1500.f))
			{
				InOutYaw = 0.f;
				return P;
			}
		}
	}
	// altrove: accanto a dove vuoi, ma mai addosso a un'altra nave (si sposta di lato)
	const FVector Side = FRotator(0.f, InOutYaw, 0.f).Vector();
	FVector Spot = Want;
	for (int32 Try = 0; Try < 10 && !Clear(Spot, 3800.f); ++Try)
	{
		Spot = Want + Side * 3800.f * ((Try / 2) + 1) * ((Try % 2) ? -1.f : 1.f);
	}
	return OnGround(Spot);
}

AEyeWingShip* AEyeWingShip::ParkAtHomeBase(AEyeSurvivor* By)
{
	if (!By) { return nullptr; }
	if (AEyeWingShip* Have = Mine(By)) { return Have; }
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(By);
	EyeTerra::FPlace Home;
	if (!VW || !VW->GetGen().HomeBunker(Home)) { return nullptr; }
	float Yaw = 0.f;
	const FVector Spot = FreeSpot(By, nullptr, FVector(Home.Center.X, Home.Center.Y + 78, 0.f) * VoxelSize, Yaw);
	AEyeWingShip* W = Spawn(By->GetWorld(), Spot + FVector(0.f, 0.f, 9000.f), Yaw, true, EyeNet::LocalPlayerId(By));
	if (!W) { return nullptr; }
	W->Goal = Spot;
	W->LandYaw = Yaw;
	W->bComing = true;
	W->bAutoLand = true;
	UE_LOG(LogTemp, Display, TEXT("EyeWingShip: la nave di %d va alla piazzola %s"), EyeNet::LocalPlayerId(By), *Spot.ToString());
	return W;
}

void AEyeWingShip::UpdateBaseTest(AEyeTerraBase* Base)
{
	static int32 Step = 0;
	static float T = 0.f;
	static float StepT = 0.f;
	static FVector Second = FVector::ZeroVector;
	UWorld* World = Base->GetWorld();
	const float Dt = FMath::Min(World->GetDeltaSeconds(), 0.05f);
	T += Dt;
	StepT += Dt;
	AEyeSurvivor* P = EyeNet::LocalSurvivor(Base);
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Base);
	AEyeWingShip* W = Mine(Base);
	if (!P || !VW) { return; }
	auto Next = [](int32 S) { Step = S; StepT = 0.f; };
	auto Shot = [](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FString(Name), true, false);
		UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: foto %s"), Name);
	};
	auto LookFrom = [P, World](const FVector& Eye, const FVector& At)
	{
		if (AEyeTerraController* TC = Cast<AEyeTerraController>(World->GetFirstPlayerController())) { TC->CloseEyeMenu(); }
		P->Teleport(Eye);
		const FRotator R = (At - (Eye + FVector(0, 0, 160.f))).Rotation();
		P->SetView(R.Yaw, R.Pitch);
	};
	EyeTerra::FPlace Home;
	const bool bHome = VW->GetGen().HomeBunker(Home);
	const FVector HomeC = bHome ? FVector(Home.Center.X, Home.Center.Y, Home.Ground) * VoxelSize : FVector::ZeroVector;
	switch (Step)
	{
	case 0:
		if (T > 9.f)
		{
			TArray<EyeTerra::FPlace> All;
			VW->GetGen().FactionBases(All);
			for (const EyeTerra::FPlace& B : All)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: base fazione %d n.%d a (%d, %d) quota %d, da casa %.0f m"), B.Faction, B.BaseIndex, B.Center.X, B.Center.Y, B.Ground, bHome ? FVector2f(B.Center.X - Home.Center.X, B.Center.Y - Home.Center.Y).Size() * 0.5f : -1.f);
			}
			UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: casa = fazione %d, giocatore a %.0f m dal centro della base"), EyeTerra::FGenerator::GetHomeFaction(), FVector::Dist2D(P->GetActorLocation(), HomeC) / 100.f);
			W = ParkAtHomeBase(P);
			Next(1);
		}
		break;
	case 1:
		if (W && FMath::Fmod(StepT, 2.f) < Dt) { UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: t %.0f z %.0f in arrivo %d atterra %d posata %d"), StepT, W->Pos.Z, (int32)W->bComing, (int32)W->bLanding, (int32)W->bLanded); }
		if (W && W->bLanded)
		{
			float Yaw = 0.f;
			Second = FreeSpot(Base, nullptr, HomeC + FVector(0.f, 78.f * VoxelSize, 0.f), Yaw);
			UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: POSATA in %.1f s su %s, blocchi nel mondo %d; la piazzola libera dopo e' a %.0f m (diversa %d)"), StepT, *W->Pos.ToString(), W->Placed.Num(), FVector::Dist2D(Second, W->Pos) / 100.f, FVector::Dist2D(Second, W->Pos) > 1000.f ? 1 : 0);
			// sul ponte: si sta in piedi sui blocchi della nave posata
			P->Teleport(W->LocalToWorld(FVector(30.f, 10.f, 15.2f)));
			Next(2);
		}
		else if (StepT > 60.f) { UE_LOG(LogTemp, Error, TEXT("EyeBaseTest: la nave non si e' posata")); Next(4); }
		break;
	case 2:
		if (StepT > 3.f && W)
		{
			const float Deck = W->LocalToWorld(FVector(30.f, 10.f, 15.f)).Z;
			UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: sul ponte dopo 3 s: piedi %.0f, ponte %.0f, differenza %.0f cm (in piedi %d)"), P->GetActorLocation().Z, Deck, P->GetActorLocation().Z - Deck, FMath::Abs(P->GetActorLocation().Z - Deck) < 120.f ? 1 : 0);
			LookFrom(HomeC + FVector(-150.f * VoxelSize, -40.f * VoxelSize, 90.f * VoxelSize), HomeC + FVector(0.f, 70.f * VoxelSize, 0.f));
			Next(3);
		}
		break;
	case 3:
		if (StepT > 0.3f) { Shot(TEXT("EyeBaseField")); Next(4); }
		break;
	case 4:
		if (StepT > 1.f && W)
		{
			// F vicino alla nave posata: al timone (si riparte)
			W->SitDown(P);
			UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: al timone %d, blocchi tornati nave %d"), W->bPiloted ? 1 : 0, W->bLanded ? 0 : 1);
			Next(5);
		}
		else if (StepT > 1.f) { Next(5); }
		break;
	case 5:
		if (StepT > 2.f) { Shot(TEXT("EyeBaseHelm")); Next(6); }
		break;
	case 6:
		if (StepT > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeBaseTest: fine")); FPlatformMisc::RequestExit(false); Next(7); }
		break;
	default:
		break;
	}
}

void AEyeWingShip::OrbitShift(const FVector& Pivot, const FVector& NewPivot, const FQuat& Q)
{
	// dallo spazio libero al mondo a blocchi: stessa posizione rispetto a chi guida, "giu'" di nuovo giu'
	const float OldYaw = Rot.Yaw;
	Pos = NewPivot + Q.RotateVector(Pos - Pivot);
	Vel = Q.RotateVector(Vel);
	const FVector Fw = Q.RotateVector(Rot.Vector());
	const float DYaw = FMath::FindDeltaAngleDegrees(OldYaw, Fw.Rotation().Yaw);
	Rot.Yaw += DYaw;
	HelmYaw += DYaw;
	ApplyTransform();
	if (AEyeSurvivor* P = Pilot.Get())
	{
		P->SetView(HelmYaw, HelmPitch);   // guida col mouse: la vista e' la prua
		P->Teleport(NewPivot + Q.RotateVector(P->GetActorLocation() - Pivot));
	}
}

void AEyeWingShip::UpdateHelmTest(AEyeTerraBase* Base)
{
	static float T = 0.f;
	static int32 Step = 0;
	static float Yaw0 = 0.f;
	UWorld* World = Base->GetWorld();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	if (!World || !Me) { return; }
	T += World->GetDeltaSeconds();
	AEyeWingShip* W = Mine(Base);
	if (Step == 0 && T > 20.f)
	{
		W = DebugCall(Me, Me->GetActorLocation() + FVector(3000.f, 0.f, 4000.f));
		if (W) { W->SitDown(Me); }
		Step = 1;
	}
	else if (Step == 1 && T > 24.f && W)
	{
		Yaw0 = W->Rot.Yaw;
		UE_LOG(LogTemp, Display, TEXT("EyeHelmTest: seduto %d, prua %.1f, vista %.1f"), W->bPiloted ? 1 : 0, W->Rot.Yaw, Me->GetView().Yaw);
		Step = 2;
	}
	else if (Step == 2 && W)
	{
		// il "mouse": 40 gradi al secondo a destra e un po' in su, per 3 secondi
		const FRotator V = Me->GetView();
		Me->SetView(V.Yaw + 40.f * World->GetDeltaSeconds(), V.Pitch + 4.f * World->GetDeltaSeconds());
		if (T > 27.f) { Step = 3; }
	}
	else if (Step == 3 && T > 29.f && W)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeHelmTest: prua girata di %.1f gradi (atteso circa 120), timone %.1f, vista %.1f, beccheggio %.1f, velocita' %.0f"),
			FMath::FindDeltaAngleDegrees(Yaw0, W->Rot.Yaw), W->HelmYaw, Me->GetView().Yaw, W->Rot.Pitch, W->Vel.Size());
		FScreenshotRequest::RequestScreenshot(TEXT("EyeHelm"), true, false);
		Step = 4;
	}
	else if (Step == 4 && T > 31.f)
	{
		if (AEyeTerraController* PC = Cast<AEyeTerraController>(World->GetFirstPlayerController())) { PC->OpenEyeMenu(true); }
		Step = 5;
	}
	else if (Step == 5 && T > 33.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeControls"), true, false);
		Step = 6;
	}
	else if (Step == 6 && T > 34.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeHelmTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
	}
}

void AEyeWingShip::SpaceImpact(const FVector& Normal, float Push)
{
	const float Into = FVector::DotProduct(Vel, Normal);
	if (Into < 0.f) { Vel -= Normal * Into * 1.5f; }
	Vel += Normal * Push;
	Throttle = 0.f;
	bHyper = false;
}

void AEyeWingShip::UpdateHazardTest(AEyeTerraBase* Base)
{
	static float T = 0.f;
	static int32 Step = 0;
	UWorld* World = Base->GetWorld();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	if (!World || !Me) { return; }
	const float Dt = World->GetDeltaSeconds();
	T += Dt;
	AEyeWingShip* W = Mine(Base);
	if (Step == 0 && T > 20.f)
	{
		W = DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f));
		if (W) { W->SitDown(Me); }
		Step = 1;
	}
	else if (Step == 1 && T > 25.f && W)
	{
		if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(Base)) { Hz->SpawnPatrol((Me->GetFaction() + 1) % EyeFaction::Count, false); }
		Step = 2;
	}
	else if (Step == 2 && W)
	{
		W->Throttle = 2500.f;   // avanti piano, nella fascia
		if (T > 31.f)
		{
			const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(Base);
			UE_LOG(LogTemp, Display, TEXT("EyeHazardTest: quota %.0f m, caccia %d, vita %.0f"), AEyeTerraSpace::AltitudeOf(Base, W->Pos) / 100.f, Hz ? Hz->NumFighters() : -1, Me->GetHealth());
			FScreenshotRequest::RequestScreenshot(TEXT("EyeHazard"), true, false);
			// (Edward) i caccia a blocchi: colpi veri finche' uno salta
			if (AEyeSpaceHazards* Hz2 = AEyeSpaceHazards::Get(Base))
			{
				TArray<TPair<FVector, FVector>> FM;
				Hz2->GetFighterMotion(FM);
				const int32 Before = FM.Num();
				int32 Shots = 0;
				for (int32 k = 0; k < 10 && FM.Num() == Before && Before > 0; ++k)
				{
					Hz2->ShotHit(FM[0].Key + FMath::VRand() * 150.f);
					++Shots;
					FM.Reset();
					Hz2->GetFighterMotion(FM);
				}
				UE_LOG(LogTemp, Display, TEXT("EyeHazardTest: caccia a blocchi colpito %d volte, caccia %d -> %d"), Shots, Before, FM.Num());
			}
			Step = 3;
		}
	}
	else if (Step == 3 && T > 33.f && W)
	{
		// lo schianto: giu' a 300 m/s verso il suolo da 150 m
		W->Pos = Me->GetActorLocation();
		W->Pos.Z = (W->GetWorld() ? 0.f : 0.f);
		const float Ground = W->Pos.Z;
		(void)Ground;
		W->Pos = FVector(W->Pos.X, W->Pos.Y, 0.f);
		const float AltNow = AEyeTerraSpace::AltitudeOf(Base, W->Pos);
		W->Pos.Z += 15000.f - AltNow;
		W->Vel = FVector(8000.f, 0.f, -30000.f);
		W->Throttle = 0.f;
		W->ApplyTransform();
		Step = 4;
	}
	else if (Step == 4 && W)
	{
		W->Vel.Z = FMath::Min(W->Vel.Z, -30000.f);   // continua a spingere giu' come un pazzo
		if (T > 36.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeHazardTest: dopo lo schianto quota %.1f m (deve restare sopra 0), vita %.0f"), AEyeTerraSpace::AltitudeOf(Base, W->Pos) / 100.f, Me->GetHealth());
			Step = 5;
		}
	}
	else if (Step == 5 && T > 37.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeHazardTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
	}
}

// (Claude di Simo) -EyeWingKeysTest: la navetta ha gli stessi comandi della nave-casa (in rete chi entra guida lei)
void AEyeWingShip::UpdateKeysTest(AEyeTerraBase* Base)
{
	static float T = 0.f;
	static int32 Step = 0;
	static float Speed0 = 0.f;
	UWorld* World = Base->GetWorld();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	if (!World || !Me) { return; }
	const float Dt = World->GetDeltaSeconds();
	T += Dt;
	AEyeWingShip* W = Mine(Base);
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(Name, true, false); };
	if (Step == 0 && T > 20.f)
	{
		W = DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f));
		if (W) { W->SitDown(Me); }
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: navetta in orbita %d, pianeta %d"), AEyeTerraSpace::InOrbit(Base) ? 1 : 0, W ? PlanetAtWorld(W->Pos.X) : -1);
		Step = 1;
	}
	else if (Step == 1 && T > 26.f && W)
	{
		W->DebugKey(TEXT('V'), Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: V -> vista dalla cabina %d"), W->IsCockpitView() ? 1 : 0);
		Step = 2;
	}
	else if (Step == 2 && T > 27.5f && W)
	{
		Shot(TEXT("EyeWingCab"));
		Step = 3;
	}
	else if (Step == 3 && T > 28.5f && W)
	{
		W->DebugKey(TEXT('V'), Me);
		Speed0 = W->Vel.Size();
		W->DebugKey(TEXT('P'), Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: V -> vista dalla cabina %d; P -> autopilota %d"), W->IsCockpitView() ? 1 : 0, W->bAutopilot ? 1 : 0);
		Step = 4;
	}
	else if (Step == 4 && T > 32.f && W)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: con l'autopilota la velocita' passa da %.0f a %.0f"), Speed0, W->Vel.Size());
		W->DebugKey(TEXT('P'), Me);
		W->DebugKey(TEXT('Q'), Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: Q -> bordata a sinistra (ricarica %.1f s)"), W->BroadsideReady);
		Step = 5;
	}
	else if (Step == 5 && T > 34.f && W)
	{
		W->DebugKey(TEXT('E'), Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: E -> bordata a destra (ricarica %.1f s)"), W->BroadsideReady);
		Shot(TEXT("EyeWingBroadside"));
		Step = 6;
	}
	else if (Step == 6 && T > 36.f && W)
	{
		const int32 Here = PlanetAtWorld(W->Pos.X);
		W->DebugJump(Here == 1 ? 2 : 1, Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: viaggio partito %d"), W->IsJumping() ? 1 : 0);
		Step = 7;
	}
	else if (Step == 7 && W && !W->IsJumping() && T > 37.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: arrivata sul pianeta %d, quota %.0f m"), PlanetAtWorld(W->Pos.X), AEyeTerraSpace::AltitudeOf(Base, W->Pos) / 100.f);
		Shot(TEXT("EyeWingTrip"));
		T = 100.f;
		Step = 8;
	}
	else if (Step == 8 && T > 104.f && W)
	{
		// giu' sotto l'orbita, poi L
		W->Pos.Z = GroundZ(Base, W->Pos) + 60000.f;
		W->Vel = FVector::ZeroVector;
		W->Throttle = 0.f;
		Step = 9;
	}
	else if (Step == 9 && T > 110.f && W)
	{
		W->DebugKey(TEXT('L'), Me);
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: L -> atterraggio %d (pianeta %d, quota %.0f m)"), W->bLanding ? 1 : 0, PlanetAtWorld(W->Pos.X), AEyeTerraSpace::AltitudeOf(Base, W->Pos) / 100.f);
		Step = 10;
	}
	else if (Step == 10 && W && (W->bLanded || T > 160.f))
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: posata %d sul pianeta %d"), W->bLanded ? 1 : 0, PlanetAtWorld(W->Pos.X));
		Shot(TEXT("EyeWingLanded"));
		T = 200.f;
		Step = 11;
	}
	else if (Step == 11 && T > 203.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWingKeysTest: fine"));
		FPlatformMisc::RequestExit(false);
		Step = 12;
	}
}

// (Claude di Simo) -EyeCockpitTest: LA CABINA STANDARD. Nave-casa: in volo, prima persona (cruscotto, cloche), poi da
// fuori col pilota seduto e il visore (foto ravvicinata). Navetta: la stessa cabina, prima persona e il pilota da vicino.
void AEyeWingShip::UpdateCockpitTest(AEyeTerraBase* Base)
{
	static float T = 0.f;
	static int32 Step = 0;
	UWorld* World = Base->GetWorld();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Base);
	if (!World || !Me) { return; }
	T += World->GetDeltaSeconds();
	AEyeWingShip* W = Mine(Base);
	auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(Name, true, false); UE_LOG(LogTemp, Display, TEXT("EyeCockpitTest: foto %s"), Name); };
	// la telecamera di prova davanti al sedile, che guarda il pilota in faccia (un po' dall'alto, di tre quarti)
	auto FacePilot = [Me](const FVector& Floor, const FQuat& Q)
	{
		const FVector Eye = Floor + Q.RotateVector(FVector(0.f, 0.f, 105.f));
		const FVector Cam = Floor + Q.RotateVector(FVector(150.f, 70.f, 175.f));
		Me->DebugCamera(true, Cam, (Eye - Cam).Rotation());
	};
	static int32 TestFz = -2;   // (Claude di Manu) -EyeFz=n: la fazione di chi guida
	if (TestFz == -2) { TestFz = -1; if (FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), TestFz)) { if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(Base))) { TS->SetFaction(TestFz); } } }
	if (Step == 0 && T > 18.f)
	{
		Base->DebugLaunch(Me);
		Base->DebugSetThirdPerson(false);   // prima la vista dalla cabina
		UE_LOG(LogTemp, Display, TEXT("EyeCockpitTest: decollo, classe %d"), Me->GetVisor());
		Step = 1;
	}
	else if (Step == 1 && T > 27.f)
	{
		FVector Eye, F; FQuat Q;
		Base->GetPilotEye(Eye);
		Base->GetSeat(F, Q);
		UE_LOG(LogTemp, Display, TEXT("EyeCockpitTest: nave-casa in volo %d, seduto %d, occhi a %.0f cm sopra il sedile"), Base->IsFlying() ? 1 : 0, Base->GetPilot() == Me ? 1 : 0, FVector::DotProduct(Eye - F, Q.GetUpVector()));
		Shot(TEXT("Ck_Home1P"));
		Step = 2;
	}
	else if (Step == 2 && T > 29.f)
	{
		Base->DebugSetThirdPerson(true);
		Step = 3;
	}
	else if (Step == 3 && T > 31.f) { Shot(TEXT("Ck_HomeOut")); Step = 4; }
	else if (Step == 4)
	{
		FVector F; FQuat Q;
		if (Base->GetSeat(F, Q)) { FacePilot(F, Q); }
		if (T > 33.f) { Shot(TEXT("Ck_HomePilot")); Step = 5; }
	}
	else if (Step == 5 && T > 34.5f)
	{
		Me->DebugCamera(false);
		Base->DebugSetThirdPerson(false);
		Base->DebugStandUp(Me);
		W = DebugCall(Me, Me->GetActorLocation() + FVector(3000.f, 0.f, 9000.f));
		if (W) { W->SitDown(Me); W->SetCockpitView(true); }
		Step = 6;
	}
	else if (Step == 6 && T > 39.f && W)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCockpitTest: navetta, vista dalla cabina %d"), W->IsCockpitView() ? 1 : 0);
		Shot(TEXT("Ck_Wing1P"));
		Step = 70;
	}
	else if (Step == 70 && T > 40.f && W)
	{
		W->DebugKey(TEXT('V'), Me); W->DebugKey(TEXT('V'), Me);   // muso, poi da fuori
		Step = 7;
	}
	else if (Step == 7 && W)
	{
		FVector F; FQuat Q;
		W->GetSeat(F, Q);
		FacePilot(F, Q);
		if (T > 42.f) { Shot(TEXT("Ck_WingPilot")); Step = 8; }
	}
	else if (Step == 8 && T > 43.f)
	{
		Me->DebugCamera(false);
		Shot(TEXT("Ck_WingOut"));
		Step = 9;
	}
	else if (Step == 9 && T > 44.5f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCockpitTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
		Step = 10;
	}
}

// ----------------------------------------------------------------------
// (Claude di Simo) SCUDO, SCAFO, ESPLOSIONE: le navi dei giocatori si distruggono, anche guidate
// ----------------------------------------------------------------------
bool AEyeWingShip::CanBeHit() const
{
	if (bGone || IsActorBeingDestroyed()) { return false; }
	return bLocal ? (Dock < 0 && !bLanded) : (NetLast.Dock < 0 && !NetLast.bLanded);
}

bool AEyeWingShip::HitsHull(const FVector& At) const
{
	if (!CanBeHit() || FVector::DistSquared(At, Pos) > FMath::Square(WingLen * VoxelSize)) { return false; }
	const FVector L = Rot.UnrotateVector(At - Pos) / VoxelSize + CenterLocal();
	const FIntVector C(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
	for (int32 x = -1; x <= 1; ++x) for (int32 y = -1; y <= 1; ++y) for (int32 z = -1; z <= 1; ++z)
	{
		if (Cells.Contains(C + FIntVector(x, y, z))) { return true; }
	}
	return false;
}

void AEyeWingShip::TakeHit(float Amount, const FVector& At)
{
	if (!CanBeHit() || Amount <= 0.f) { return; }
	if (bLocal) { ApplyHit(Amount, At); return; }
	// la nave di un altro: qui solo il lampo (scudo) o il fumo; il danno lo conta il suo computer
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		if (NetLast.Shield > 0) { FX->Flash(At, FLinearColor(0.3f, 0.7f, 1.f), 14.f, 2200.f, 0.25f); }
		else { FX->Fireball(At, 220.f); }
	}
	if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_WingHit(OwnerId, Amount, At); }
}

void AEyeWingShip::ApplyHit(float Amount, const FVector& At)
{
	if (!bLocal || !CanBeHit() || bFalling) { return; }
	if (const AEyeTerraBase* JB = AEyeTerraBase::Get(this); JB && JB->IsJumpSafe()) { return; }   // (Claude di Manu) appena saltati nella battaglia
	UE_LOG(LogTemp, Display, TEXT("EyeWing: colpita (%.0f) a quota %.0f m, scudo %.0f, scafo %.0f"), Amount, AEyeTerraSpace::AltitudeOf(this, Pos) / 100.f, Shield, Hull);   // (Claude di Manu) chi la rompe
	if (EyeStory::Escaping()) { Shield = FMath::Max(Shield, 40.f); Amount = FMath::Min(Amount, 8.f); }   // (Claude di Manu) la fuga della campagna: ti colpiscono, non ti abbattono
	ShieldDelay = 4.f;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (Shield > 0.f)
	{
		Shield = FMath::Max(0.f, Shield - Amount * 1.5f);
		if (FX)
		{
			FX->Flash(At, FLinearColor(0.3f, 0.7f, 1.f), 14.f, 2200.f, 0.25f);
			FX->Sparks(At, (At - Pos).GetSafeNormal(), 14, FLinearColor(0.4f, 0.8f, 1.f), 1000.f);
		}
		if (Shield <= 0.f && Me && Pilot.Get() == Me) { Me->ShowMessage(TEXT("SCUDO GIU'! ORA I COLPI BUCANO LO SCAFO"), 2.5f, true); }
	}
	else
	{
		Hull = FMath::Max(0.f, Hull - Amount);
		// Incidi la geometria esattamente nella zona del colpo, anche in volo.
		const FVector HitLocal=Rot.UnrotateVector(At-Pos)/VoxelSize+CenterLocal();
		const FIntVector Center(FMath::FloorToInt(HitLocal.X),FMath::FloorToInt(HitLocal.Y),FMath::FloorToInt(HitLocal.Z));
		const int32 Radius=FMath::Clamp(FMath::CeilToInt(Amount/10.f),1,4);
		int32 Removed=0;
		for (int32 X=-Radius;X<=Radius;++X) for (int32 Y=-Radius;Y<=Radius;++Y) for (int32 Z=-Radius;Z<=Radius;++Z)
		{
			if (X*X+Y*Y+Z*Z<=Radius*Radius+2) { Removed+=Cells.Remove(Center+FIntVector(X,Y,Z)); }
		}
		if (Removed>0) { RefreshHull(); }
		if (FX)
		{
			FX->Fireball(At, 220.f);
			FX->Smoke(At, 3, 120.f, FLinearColor(0.2f, 0.19f, 0.18f), 2.5f, 30.f);
		}
		AEyeSurvivor::Shake(this, At, 0.4f, 6000.f);
		if (Hull <= 0.f)
		{
			// MOTORI ABBATTUTI: nello spazio scoppia subito, in cielo precipita e scoppia a terra
			if (AEyeTerraSpace::InOrbit(this)) { Explode(); return; }
			bFalling = true;
			FallTime = 0.f;
			bHyper = false;
			bAutopilot = false;
			Throttle = 0.f;
			if (Engine) { Engine->SetIntensity(0.f); }
			if (Me && Pilot.Get() == Me) { Me->ShowMessage(TEXT("MOTORI ABBATTUTI! LA NAVE PRECIPITA"), 3.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeWing: motori abbattuti, precipita"));
		}
	}
	SendNet(0.f, true);
}

void AEyeWingShip::Explode()
{
	if (bGone) { return; }
	bGone = true;
	UE_LOG(LogTemp, Display, TEXT("EyeWing: la navetta di %d e' esplosa"), OwnerId);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = 0; i < 5; ++i) { FX->Fireball(Pos + FMath::VRand() * 500.f, 600.f); }
		FX->Smoke(Pos, 8, 400.f, FLinearColor(0.15f, 0.14f, 0.13f), 5.f, 60.f);
		FX->Flash(Pos, FLinearColor(1.f, 0.5f, 0.15f), 40.f, 20000.f, 0.6f);
	}
	Sfx(this, TEXT("explosion_near"), Pos, 1.f, 0.7f);
	AEyeSurvivor::Shake(this, Pos, 1.f, 20000.f);
	// il pilota salta fuori: sulla nave-casa se vola, se no a terra; nello spazio senza nave-casa non si salva
	if (AEyeSurvivor* P = Pilot.Get())
	{
		bPiloted = false;
		Pilot.Reset();
		P->SetRiding(false);
		const AEyeTerraBase* B = AEyeTerraBase::Get(this);
		FPointDamageEvent Ev;
		Ev.ShotDirection = FVector::UpVector;
		if (B && B->IsFlying())
		{
			P->Teleport(B->HangarPoint(FVector(20.f, 2.5f, 2.05f)));   // (Claude di Manu) nell'hangar (il ponte di coperta non c'e' piu')
			Ev.Damage = 30.f;
		}
		else if (!AEyeTerraSpace::InOrbit(this))
		{
			FVector Dest = Pos;
			Dest.Z = GroundZ(this, Pos) + 5.f;
			P->Teleport(Dest);
			Ev.Damage = 40.f;
		}
		else
		{
			Ev.Damage = 10000.f;
		}
		P->TakeDamage(Ev.Damage, Ev, nullptr, this);
		P->ShowMessage(TEXT("LA TUA NAVE E' ESPLOSA! U PER CHIAMARNE UN'ALTRA"), 4.f, true);
	}
	SendNet(0.f, true);
	Destroy();
}

// (Claude di Simo) la navetta coi motori abbattuti: cade avvitandosi col fumo, e scoppia quando tocca terra
void AEyeWingShip::UpdateFall(float Dt)
{
	FallTime += Dt;
	Vel.Z -= 1800.f * Dt;
	Vel.X *= FMath::Max(0.f, 1.f - 0.3f * Dt);
	Vel.Y *= FMath::Max(0.f, 1.f - 0.3f * Dt);
	Pos += Vel * Dt;
	Rot.Roll += 120.f * Dt;
	Rot.Pitch = FMath::FInterpTo(Rot.Pitch, -45.f, Dt, 0.8f);
	ApplyTransform();
	static float SmokeT = 0.f;
	SmokeT -= Dt;
	if (SmokeT <= 0.f)
	{
		SmokeT = 0.08f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			const FVector Tail = LocalToWorld(FVector(-1.f, WingW * 0.5f, 3.f));
			FX->Smoke(Tail, 2, 220.f, FLinearColor(0.1f, 0.1f, 0.1f), 4.f, 40.f);
			if (FMath::FRand() < 0.3f) { FX->Fireball(Tail, 160.f); }
		}
	}
	SendNet(Dt, false);
	const float Above = Pos.Z - GroundZ(this, Pos);
	bool bGround = Above < 250.f;
	if (!bGround)
	{
		if (const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { bGround = VW->IsSolid(AEyeVoxelWorld::ToVoxel(Pos - FVector(0.f, 0.f, 200.f))); }
	}
	if (bGround || FallTime > 30.f)
	{
		if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { VW->Detonate(Pos, 750.f, 220.f, this); VW->Detonate(Pos + Vel.GetSafeNormal2D() * 900.f, 600.f, 160.f, this); }   // il peso: sfonda i palazzi
		Explode();
	}
}
