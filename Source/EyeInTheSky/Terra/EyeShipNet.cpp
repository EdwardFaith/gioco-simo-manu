// EYE IN THE SKY - (Claude di Manu) LE NAVI-CASA IN RETE: una per ogni generale.
//
// Su ogni computer: la MIA nave-casa (AEyeTerraBase con NetOwner -1) la comanda questo computer, esattamente come quando si gioca
// da soli, e il suo stato va a tutti (AEyeNetState::Ships). Per ogni altro giocatore c'e' una COPIA: posata, i suoi blocchi stanno
// nel mondo (ognuno se li mette da se', non viaggiano in rete); in volo, segue lo stato che arriva. Sulla copia si sale, si cammina
// e si fa l'equipaggio; la guida solo il padrone. AEyeTerraBase::Get e' la nave che conta per chi gioca qui: quella di un altro se
// ci sta sopra, se no la sua.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Net/EyeNet.h"
#include "Core/EyeMesh.h"
#include "Space/EyeTerraSpace.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeItems;

namespace
{
	TWeakObjectPtr<AEyeTerraBase> GHereShip;   // la nave di un altro su cui sta il giocatore di questo computer
	TArray<TWeakObjectPtr<AEyeTerraBase>> GFleet;
	TWeakObjectPtr<UWorld> GFleetWorld;
	uint64 GFleetFrame = 0;

	const TArray<TWeakObjectPtr<AEyeTerraBase>>& Fleet(UWorld* World)
	{
		if (GFleetWorld.Get() != World || GFleetFrame != GFrameCounter || GFleet.Num() == 0)
		{
			GFleetWorld = World;
			GFleetFrame = GFrameCounter;
			GFleet.Reset();
			for (TActorIterator<AEyeTerraBase> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { GFleet.Add(*It); } }
		}
		return GFleet;
	}
}

// PROVA -EyeGuardaTest (chi entra; chi ospita ha -EyeMossaTest -EyeMossaDuo): segue l'altro con la camera, foto Guarda_<n>_<mossa> a ogni mossa
static void WatchTest(AEyeTerraBase* Mine, float Dt)
{
	static float T = 0.f, ShotAt = -1.f;
	static int32 N = 0, Last = -1;
	APlayerController* PC = Mine->GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Mine);
	AEyeSurvivor* He = nullptr;
	for (TActorIterator<AEyeSurvivor> It(Mine->GetWorld()); It; ++It) { if (*It != Me) { He = *It; } }
	if (!Me || !PC) { return; }
	if (!He) { if (T > 5.f) { FGenericPlatformMisc::RequestExit(false); } return; }
	T += Dt;
	Me->bScripted = Me->bGodMode = true;
	static TWeakObjectPtr<ACameraActor> Cam;
	if (!Cam.IsValid()) { Cam = Mine->GetWorld()->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->bConstrainAspectRatio = false; }
	const FVector At = He->GetActorLocation() + FVector(0, 0, 110.f);
	const FVector E = At + FRotator(0.f, He->GetPose().Yaw + 40.f, 0.f).Vector() * 520.f + FVector(0, 0, 130.f);
	Cam->SetActorLocationAndRotation(E, (At - E).Rotation());
	PC->SetViewTarget(Cam.Get());
	const int32 Now = He->GetPose().Move | (He->GetFaction() << 8);
	if (Now != Last && T > 8.f)
	{
		Last = Now;
		ShotAt = T + 0.3f;
		UE_LOG(LogTemp, Display, TEXT("EyeGuarda: t=%.1f l'altro: fazione %d mossa %d due armi %d, corpo %d, nascosto %d"), T, He->GetFaction(), He->GetPose().Move & 15, He->GetPose().Move >> 4, He->HasBody() ? 1 : 0, He->IsHidden() ? 1 : 0);
	}
	if (ShotAt > 0.f && T > ShotAt && N < 24) { ShotAt = -1.f; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Guarda_%02d_f%d_m%d"), N++, Now >> 8, Now & 255), true, false); }
}

// PROVA -EyeFlottaTest (su tutti e due): ognuno con la sua nave: posate, in volo, uno in orbita e l'altro no, tutti e due in orbita, la
// navetta. A ogni tappa si scrive cosa si vede (EyeFlotta) e si fotografa la nave dell'altro (Flotta_<h|c>_<tappa>).
static void FleetTest(AEyeTerraBase* Mine, float Dt)
{
	static float T = 0.f;
	static int32 St = 0;
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(Mine);
	APlayerController* PC = Mine->GetWorld()->GetFirstPlayerController();
	TArray<AEyeTerraBase*> L;
	AEyeTerraBase::All(Mine, L);
	AEyeTerraBase* Other = nullptr;
	for (AEyeTerraBase* B : L) { if (!B->IsMine()) { Other = B; } }
	if (!Me || !PC || (T <= 0.f && (!Other || Me->IsDead()))) { return; }
	T += Dt;
	Me->bScripted = true;   // gli incrociatori nemici non bombardano la prova
	const bool bCl = EyeNet::IsClient(Mine);
	const TCHAR* Who = bCl ? TEXT("c") : TEXT("h");
	static TWeakObjectPtr<ACameraActor> Cam;
	auto Log = [&](const TCHAR* Name)
	{
		FString O;
		for (AEyeTerraBase* B : L) { B->DebugNetCheck(O); }
		for (TActorIterator<AEyeSurvivor> It(Mine->GetWorld()); It; ++It)
		{
			if (*It != Me) { O += FString::Printf(TEXT(" [AMICO a %.0f m, nascosto %d, corpo %d, sulla nave di %d, spazio %d]"), FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) / 100.f, It->IsHidden() ? 1 : 0, It->HasBody() ? 1 : 0, It->GetPose().ShipOwner, (int32)It->GetPose().Space); }
		}
		for (TActorIterator<AEyeWingShip> It(Mine->GetWorld()); It; ++It) { O += FString::Printf(TEXT(" [navetta di %d a %.0f m, guidata %d, nascosta %d]"), It->GetOwnerId(), FVector::Dist(It->GetPos(), Me->GetActorLocation()) / 100.f, It->IsPiloted() ? 1 : 0, It->IsHidden() ? 1 : 0); }
		UE_LOG(LogTemp, Display, TEXT("EyeFlotta %s %s: io %s (spazio %d), distanza dalla nave dell'altro %.0f m%s"), Who, Name, *Me->GetActorLocation().ToCompactString(), AEyeTerraSpace::FreePlanet(Mine),
			Other ? FVector::Dist(Other->GetShipCenter(), Me->GetActorLocation()) / 100.f : -1.f, *O);
	};
	auto Look = [&](const FVector& At, float Dist)
	{
		if (!Cam.IsValid()) { Cam = Mine->GetWorld()->SpawnActor<ACameraActor>(); Cam->GetCameraComponent()->bConstrainAspectRatio = false; }
		const FVector E = At + FVector(-0.75f, -0.55f, 0.4f) * Dist;
		Cam->SetActorLocationAndRotation(E, (At - E).Rotation());
		PC->SetViewTarget(Cam.Get());
	};
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Flotta_%s_%s"), Who, N), true, false); };
	auto Step = [&](float At) { if (T > At) { ++St; return true; } return false; };
	AEyeWingShip* HisWing = nullptr;
	for (TActorIterator<AEyeWingShip> It(Mine->GetWorld()); It; ++It) { if (!It->IsLocalShip()) { HisWing = *It; } }
	const bool bHim = Other != nullptr;
	if (bHim && ((St >= 1 && St <= 2) || (St >= 5 && St <= 6) || (St >= 8 && St <= 9) || (St >= 11 && St <= 12))) { Look(Other->GetShipCenter(), 4200.f); }
	if (St >= 14 && St <= 15 && HisWing) { Look(HisWing->GetPos(), 1300.f); }
	switch (St)
	{
	case 0: if (Step(6.f)) { Log(TEXT("1 posate")); } break;
	case 1: if (Step(10.f)) { Shot(TEXT("1_posata")); } break;
	case 2: if (Step(11.f)) { PC->SetViewTarget(Me); } break;
	case 3: if (Step(12.f)) { FVector C; FRotator R; if (Mine->GetShipCabin(C, R)) { Me->Teleport(C); Mine->DebugLaunch(Me); } } break;
	case 4: if (Step(20.f)) { Log(TEXT("2 in volo")); } break;
	case 5: if (Step(23.f)) { Shot(TEXT("2_in_volo")); } break;
	case 6: if (Step(24.f)) { PC->SetViewTarget(Me); if (!bCl) { Me->bGodMode = true; Mine->DebugClimb(330000.f); } } break;
	case 7: if (Step(32.f)) { Log(TEXT("3 ospite in orbita, altro no")); } break;
	case 8: if (Step(35.f)) { Shot(TEXT("3_uno_in_orbita")); } break;
	case 9: if (Step(36.f)) { PC->SetViewTarget(Me); if (bCl) { Mine->DebugClimb(330000.f); } } break;
	case 10: if (Step(44.f)) { Log(TEXT("4 tutti in orbita")); } break;
	case 11: if (Step(47.f)) { Shot(TEXT("4_in_orbita")); } break;
	case 12: if (Step(48.f)) { PC->SetViewTarget(Me); Mine->DebugStandUp(Me); if (AEyeWingShip* W = AEyeWingShip::DebugCall(Me, Mine->GetShipCenter() + FVector(0.f, 0.f, 4500.f))) { W->SitDownPublic(Me); } } break;
	case 13: if (Step(54.f)) { Log(TEXT("5 navette")); } break;
	case 14: if (Step(57.f)) { Shot(TEXT("5_navetta")); } break;
	case 15:
		if (Step(58.f))
		{
			// a piedi, vicini, con le mosse di J: chi ospita le fa, chi entra guarda
			PC->SetViewTarget(Me);
		}
		break;
	// chi entra sale sulla nave dell'altro, che vola: ci deve restare sopra; poi le spara, e il danno deve essere uguale sui due computer
	case 16: if (Step(59.f)) { if (bCl && Other) { if (AEyeWingShip* Wg = AEyeWingShip::PilotedBy(Me)) { Wg->DebugStandUp(Me); } FVector C; FRotator R; if (Other->GetShipCabin(C, R)) { Me->Teleport(Other->FlyPoint(C)); } } } break;
	case 17: if (Step(65.f)) { FVector Of; Log(TEXT("6 a bordo dell'altro")); UE_LOG(LogTemp, Display, TEXT("EyeFlotta %s 6 a bordo: %d, qui conta la nave di %d"), Who, Other && Other->IsAboard(Me->GetActorLocation(), Of) ? 1 : 0, AEyeTerraBase::Get(Me)->GetShipOwnerId()); } break;
	case 18: if (Step(66.f)) { Shot(TEXT("6_a_bordo")); } break;
	case 19: if (Step(67.f)) { if (bCl && Other) { for (int32 q = 0; q < 45; ++q) { Other->HitCopy(Other->GetShipCenter() + FVector((q % 5 - 2) * 250.f, 0.f, 300.f), 200.f); } } } break;
	case 20: if (Step(70.f)) { Log(TEXT("7 colpita la nave di chi ospita")); } break;
	case 21: if (Step(92.f)) { FGenericPlatformMisc::RequestExit(false); } break;
	default: break;
	}
}

AEyeTerraBase* AEyeTerraBase::Mine(const UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (const TWeakObjectPtr<AEyeTerraBase>& B : Fleet(World)) { if (B.IsValid() && B->IsMine()) { return B.Get(); } }
	return nullptr;
}

AEyeTerraBase* AEyeTerraBase::Get(const UObject* Ctx)
{
	if (GHereShip.IsValid() && Ctx && GHereShip->GetWorld() == Ctx->GetWorld()) { return GHereShip.Get(); }
	return Mine(Ctx);
}

AEyeTerraBase* AEyeTerraBase::Of(const UObject* Ctx, int32 PlayerId)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || PlayerId < 0) { return nullptr; }
	for (const TWeakObjectPtr<AEyeTerraBase>& B : Fleet(World)) { if (B.IsValid() && B->GetShipOwnerId() == PlayerId) { return B.Get(); } }
	return nullptr;
}

AEyeTerraBase* AEyeTerraBase::Near(const UObject* Ctx, const FVector& At)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	AEyeTerraBase* Best = nullptr;
	double BestD = 0.0;
	for (const TWeakObjectPtr<AEyeTerraBase>& B : Fleet(World))
	{
		if (!B.IsValid() || B->ShipStage < ShipFlyStage) { continue; }
		const double D = FVector::DistSquared(B->GetShipCenter(), At);
		if (!Best || D < BestD) { Best = B.Get(); BestD = D; }
	}
	return Best ? Best : Mine(Ctx);
}

void AEyeTerraBase::All(const UObject* Ctx, TArray<AEyeTerraBase*>& Out)
{
	Out.Reset();
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return; }
	for (const TWeakObjectPtr<AEyeTerraBase>& B : Fleet(World)) { if (B.IsValid()) { Out.Add(B.Get()); } }
}

int32 AEyeTerraBase::GetShipOwnerId() const { return NetOwner >= 0 ? NetOwner : EyeNet::LocalPlayerId(this); }

bool AEyeTerraBase::LocalAboard() const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	FVector Off;
	return bFlying && Me && !AEyeWingShip::PilotedBy(Me) && IsAboard(Me->GetActorLocation(), Off);
}

void AEyeTerraBase::RefreshHere(const AEyeSurvivor* Me)
{
	if (!Me || Me != EyeNet::LocalSurvivor(Me) || !EyeNet::IsNet(Me)) { return; }
	FVector Off;
	AEyeTerraBase* Here = nullptr;
	for (const TWeakObjectPtr<AEyeTerraBase>& B : Fleet(Me->GetWorld()))
	{
		if (!B.IsValid() || !B->bFlying || !B->IsAboard(Me->GetActorLocation(), Off)) { continue; }
		if (B->IsMine()) { Here = nullptr; break; }
		Here = B.Get();
	}
	GHereShip = Here;
}

bool AEyeTerraBase::InParked(const FVector& P, float Margin) const
{
	FVector A, B;
	return ShipStage > 0 && GetParkedBox(A, B) && FBox(A, B).ExpandBy(Margin).IsInside(P);
}

void AEyeTerraBase::BuildPadShip(const FIntVector& Center)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || Shipyard != INDEX_NONE) { return; }
	// una piazzola del piazzale (64 x 24): la nave e' lunga 50 blocchi e larga 20, prua verso -X come quella sul tetto
	ShipDirX = -1;
	ShipOrigin = Center + FIntVector(25, 10, 0);
	FEyeBaseObject O;
	O.Type = (uint8)B_Shipyard;
	O.Pos = AEyeVoxelWorld::VoxelCenter(Center + FIntVector(20, -13, 0));
	O.Pad = Center - FIntVector(32, 12, 1);
	Shipyard = Objects.Add(O);
	BuildStartShip(O.Pos, 0.f, EyeShipAllStages);
}

// ----------------------------------------------------------------------
// La mia nave: manda lo stato, e tiene in ordine le copie di quelle degli altri
// ----------------------------------------------------------------------
void AEyeTerraBase::UpdateFleet(float Dt)
{
	if (!EyeNet::IsNet(this)) { GHereShip.Reset(); return; }
	const int32 MyId = EyeNet::LocalPlayerId(this);
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (MyId < 0 || !NS) { return; }
	if (!bFlying) { ShipSpace = -1; }
	else if (LocalAboard() || (bSeated && Rider.IsValid())) { ShipSpace = AEyeTerraSpace::FreePlanet(this); }
	// posata lo dice ogni tanto (chi entra dopo la trova); in volo lo fa il volo, dieci volte al secondo
	if ((NetBeat -= Dt) <= 0.f) { NetBeat = 1.5f; if (ShipStage >= ShipFlyStage) { SendNetShip(0.f, true); } }

	SyncHoles(Dt);

	TArray<AEyeTerraBase*> List;
	All(this, List);
	for (const FEyeNetShip& S : NS->Ships)
	{
		if (S.Owner < 0 || S.Owner == MyId || S.Stage <= 0) { continue; }
		if (List.ContainsByPredicate([&S](const AEyeTerraBase* B) { return B->NetOwner == S.Owner; })) { continue; }
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEyeTerraBase* C = GetWorld()->SpawnActorDeferred<AEyeTerraBase>(AEyeTerraBase::StaticClass(), FTransform::Identity, nullptr, nullptr, P.SpawnCollisionHandlingOverride);
		if (!C) { continue; }
		C->NetOwner = S.Owner;
		C->NetFac = S.Fac;
		C->FinishSpawning(FTransform::Identity);
		GFleet.Reset();
		UE_LOG(LogTemp, Display, TEXT("RETE: ecco la nave-casa del giocatore %d (fazione %d) a %s"), S.Owner, S.Fac, *(FVector(S.Origin) * VoxelSize).ToCompactString());
	}
	AEyeTerraBase* Here = nullptr;
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	for (AEyeTerraBase* B : List)
	{
		if (B->IsMine()) { continue; }
		if (!NS->FindShip(B->NetOwner))
		{
			// il giocatore e' uscito: la sua nave va via con lui
			if (B->bFlying) { if (B->ShipMesh) { B->ShipMesh->DestroyComponent(); B->ShipMesh = nullptr; } }
			else if (B->bNetStamped) { B->StampCopy(false); }
			B->Destroy();
			GFleet.Reset();
			continue;
		}
		if (Me && (B->LocalAboard() || (!B->bFlying && !Me->IsRiding() && B->InParked(Me->GetActorLocation(), 100.f)))) { Here = B; }
	}
	FVector Off;
	if (Here && Me && (GetPilot() == Me || (bFlying && IsAboard(Me->GetActorLocation(), Off)))) { Here = nullptr; }   // sulla mia comando io
	GHereShip = Here;
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeFlottaTest"));
	if (bTest) { FleetTest(this, Dt); }
	static const bool bWatch = FParse::Param(FCommandLine::Get(), TEXT("EyeGuardaTest"));
	if (bWatch) { WatchTest(this, Dt); }
}

// ----------------------------------------------------------------------
// La copia della nave di un altro
// ----------------------------------------------------------------------
void AEyeTerraBase::StampCopy(bool bOn)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	EyeNet::FApplyScope NoNet;
	for (const TPair<FIntVector, uint8>& E : ShipExpected) { W->ApplyRemoteVoxel(ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z), bOn ? E.Value : 0); }
	if (bOn) { for (const TPair<FIntVector, uint8>& C : ShipCustom) { if (!C.Value) { W->ApplyRemoteVoxel(ShipToWorld(C.Key.X, C.Key.Y, C.Key.Z), 0); } } }
	bNetStamped = bOn;
}

void AEyeTerraBase::TickCopy(float Dt)
{
	const AEyeNetState* NS = AEyeNetState::Get(this);
	const FEyeNetShip* S = NS ? NS->FindShip(NetOwner) : nullptr;
	if (!S || S->Stage <= 0) { return; }
	SyncShipEdits();
	const bool bNew = Shipyard == INDEX_NONE || ShipStage != S->Stage || NetFac != S->Fac;
	const bool bMoved = ShipOrigin != S->Origin || ShipDirX != S->DirX;
	if (bFlying && (bNew || bMoved) && !(bMoved && !S->bFlying && !bNew))
	{
		// si e' persa un'intera tappa (posata e ripartita): la copia riparte da dove e' partita la vera
		if (ShipMesh) { ShipMesh->DestroyComponent(); ShipMesh = nullptr; }
		if (EngineLight) { EngineLight->DestroyComponent(); EngineLight = nullptr; }
		ClearSails();
		if (MountRoot)
		{
			MountRoot->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			MountRoot->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepWorldTransform);
			MountRoot->SetWorldTransform(FTransform::Identity);
		}
		ShipCells.Reset();
		bFlying = bLaunching = false;
		bNetStamped = false;
	}
	if (!bFlying && (bNew || bMoved))
	{
		if (bNetStamped) { StampCopy(false); }
		NetFac = S->Fac;
		ShipOrigin = S->Origin;
		ShipDirX = S->DirX;
		ShipStage = S->Stage;
		if (Shipyard == INDEX_NONE)
		{
			FEyeBaseObject O;
			O.Type = (uint8)B_Shipyard;
			Shipyard = Objects.Add(O);
		}
		Objects[Shipyard].Pos = ShipLocal(FVector(30.f, 10.f, 0.f));
		RebuildShipExpected();
	}
	if (!bFlying && !S->bFlying && !bNetStamped) { StampCopy(true); }
	if (!bFlying && S->bFlying) { ApplyNetShip(*S); bNetStamped = false; HoleSeq = 0; HoleClock = 0.f; }
	SyncHoles(Dt);
	bSeated = false;   // il pilota si vede dal suo corpo (AEyeSurvivor::TickRemote)
	UpdateLaunch(Dt);
	UpdateMountModels(Dt);
	UpdateShipLook(Dt);
	UpdateCockpit(Dt);
}

void AEyeTerraBase::SyncHoles(float Dt)
{
	if (!bFlying || !ShipMesh || (HoleClock -= Dt) > 0.f) { return; }
	static const bool bSay = FParse::Param(FCommandLine::Get(), TEXT("EyeFlottaTest"));
	const int32 N = ShipExpected.Num();
	if (HoleOrder.Num() != N)
	{
		// lo stesso ordine su tutti i computer
		ShipExpected.GenerateKeyArray(HoleOrder);
		HoleOrder.Sort([](const FIntVector& A, const FIntVector& B) { return A.X != B.X ? A.X < B.X : (A.Y != B.Y ? A.Y < B.Y : A.Z < B.Z); });
		HoleSum = -1;
	}
	if (N == 0) { return; }
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	if (IsMine())
	{
		HoleClock = 0.5f;
		const int32 Sum = ShipCells.Num() * 7919 + FlightLost.Num();
		if (Sum != HoleSum) { HoleSum = Sum; HoleAgain = 3; ++HoleSeq; }   // tre volte: se un pacchetto si perde ne arriva un altro
		if (HoleAgain == 0) { return; }
		--HoleAgain;
		FEyeNetShipHoles H;
		H.Owner = EyeNet::LocalPlayerId(this);
		H.Seq = HoleSeq;
		H.Bits.SetNumZeroed((N + 7) / 8);
		for (int32 i = 0; i < N; ++i)
		{
			const FIntVector& K = HoleOrder[i];
			if (!ShipCells.Contains(ShipToWorld(K.X, K.Y, K.Z))) { H.Bits[i >> 3] |= (uint8)(1 << (i & 7)); }
		}
		if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeBuchi mando %d: la mia ne ha %d"), H.Seq, ShipCells.Num()); }
		if (!EyeNet::IsClient(this)) { NS->SetHoles(H); }
		else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_ShipHoles(H); }
		return;
	}
	HoleClock = 0.25f;
	const FEyeNetShipHoles* H = NS->Holes.FindByPredicate([this](const FEyeNetShipHoles& O) { return O.Owner == NetOwner; });
	if (!H || H->Bits.Num() != (N + 7) / 8) { return; }
	// si ricontrolla anche se non e' cambiato niente: un colpo mio puo' aver tolto qui blocchi che dal padrone ci sono ancora
	int32 Changed = 0;
	for (int32 i = 0; i < N; ++i)
	{
		const FIntVector& K = HoleOrder[i];
		const FIntVector V = ShipToWorld(K.X, K.Y, K.Z);
		const bool bGone = (H->Bits[i >> 3] & (1 << (i & 7))) != 0;
		if (bGone == !ShipCells.Contains(V)) { continue; }
		if (H->Seq == HoleSeq && bGone == false && FlightLost.Contains(V) && HoleAgain < 6) { continue; }   // il mio colpo e' appena partito: aspetto la risposta
		if (bGone) { ShipCells.Remove(V); } else { ShipCells.Add(V, ShipExpected.FindRef(K)); FlightLost.Remove(V); }
		if (EngineKeys.Contains(V)) { EngineNow += bGone ? -1 : 1; }
		++Changed;
	}
	HoleAgain = H->Seq == HoleSeq ? (uint8)FMath::Min(HoleAgain + 1, 6) : 0;
	if (bSay && HoleSeq != H->Seq) { UE_LOG(LogTemp, Display, TEXT("EyeBuchi ricevo %d: la copia ne ha %d"), H->Seq, ShipCells.Num()); }
	HoleSeq = H->Seq;
	if (Changed > 0 && BlastRemesh < 0.f) { BlastRemesh = 0.05f; }
}

void AEyeTerraBase::HitCopy(const FVector& At, float Radius)
{
	HoleAgain = 0;
	if (!bFlying) { return; }
	const FVector Local = FlyLocal(At);
	BlastShip(At, Radius);
	if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_ShipHit(NetOwner, Radius, Local); }
}

bool AEyeTerraBase::PushHull(FVector& Center, float Radius) const
{
	if (!bFlying) { return false; }   // posata: sono blocchi del mondo
	const FBox B(FVector(ShipMin) * VoxelSize, FVector(ShipMax + FIntVector(1)) * VoxelSize);
	FVector L = FlyLocal(Center);
	const FVector Cl = B.GetClosestPointTo(L);
	FVector D = L - Cl;
	const float Dist = D.Size();
	if (Dist >= Radius) { return false; }
	if (Dist > 1.f) { L = Cl + D / Dist * Radius; }
	else
	{
		// il centro e' gia' dentro: esce sopra o sotto, dalla parte piu' vicina
		L.Z = L.Z >= B.GetCenter().Z ? B.Max.Z + Radius : B.Min.Z - Radius;
	}
	Center = FlyPoint(L);
	return true;
}

void AEyeTerraBase::DebugNetCheck(FString& Out) const
{
	int32 Solid = 0;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!bFlying && W) { for (const TPair<FIntVector, uint8>& E : ShipExpected) { Solid += W->IsSolid(ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z)) ? 1 : 0; } }
	Out += FString::Printf(TEXT(" [nave di %d%s: %s, centro %s, blocchi %d/%d, modelli %d, scudo %.0f, vita %.0f]"), GetShipOwnerId(), IsMine() ? TEXT(" (MIA)") : TEXT(""), bFlying ? TEXT("in volo") : TEXT("posata"),
		*GetShipCenter().ToCompactString(), bFlying ? ShipCells.Num() : Solid, ShipExpected.Num(), LookParts.Num(), ShipShield, (float)ShipHull);
}
