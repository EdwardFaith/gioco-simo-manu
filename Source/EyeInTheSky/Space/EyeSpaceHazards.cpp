#include "Space/EyeSpaceHazards.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSkyCraft.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSpiderBot.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"
#include "GameFramework/PlayerState.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "Engine/DamageEvents.h"

namespace
{
	constexpr float Cell = 50000.f;          // 500 m: i sassi nascono a celle
	constexpr int32 Reach = 3;               // celle attorno alla camera (3,5 km)
	constexpr float BeltLow = 450000.f, BeltHigh = 650000.f;   // la FASCIA (4,5 - 6,5 km di quota)
	constexpr float FieldLow = 700000.f;     // sopra: campi sparsi
	constexpr float SpaceFrom = 280000.f;    // sotto i 2,8 km niente (e' ancora cielo)
	constexpr float BoltSpeed = 32000.f;

	uint32 CellHash(const FIntVector& C)
	{
		uint32 H = (uint32)C.X * 73856093u ^ (uint32)C.Y * 19349663u ^ (uint32)C.Z * 83492791u;
		H ^= H >> 13; H *= 0x5bd1e995u; H ^= H >> 15;
		return H;
	}

	// i pezzi dei caccia di ogni fazione: offset (avanti X, lato Y, su Z), misura, se brilla
	struct FPart { FVector Off; FVector Size; bool bGlow; };
	const TArray<FPart>& Parts(int32 Faction)
	{
		static const TArray<FPart> Eye = {      // SEGUACI: cuneo tecnologico, ali larghe, occhio rosso in punta
			{ FVector(0, 0, 0), FVector(620, 260, 120), false }, { FVector(-120, 0, 0), FVector(240, 980, 40), false },
			{ FVector(-160, 0, 90), FVector(160, 60, 220), false }, { FVector(320, 0, 40), FVector(110, 110, 70), true },
			{ FVector(-330, 200, 0), FVector(60, 90, 90), true }, { FVector(-330, -200, 0), FVector(60, 90, 90), true } };
		static const TArray<FPart> Faithful = { // FEDELI: croce d'oro, alta, con l'aureola
			{ FVector(0, 0, 0), FVector(720, 170, 170), false }, { FVector(120, 0, 0), FVector(170, 1080, 70), false },
			{ FVector(-220, 0, 200), FVector(170, 60, 520), false }, { FVector(380, 0, 0), FVector(90, 300, 300), true },
			{ FVector(-380, 0, 0), FVector(60, 120, 120), true } };
		static const TArray<FPart> Fnord = {    // FNORD: insetto, addome grosso, ali sottili, occhi verdi
			{ FVector(-220, 0, 0), FVector(520, 380, 320), false }, { FVector(140, 0, 20), FVector(300, 300, 260), false },
			{ FVector(0, 380, 120), FVector(420, 700, 20), false }, { FVector(0, -380, 120), FVector(420, 700, 20), false },
			{ FVector(310, 90, 60), FVector(80, 80, 80), true }, { FVector(310, -90, 60), FVector(80, 80, 80), true },
			{ FVector(-480, 0, -40), FVector(120, 120, 120), true } };
		return Faction == EyeFaction::Faithful ? Faithful : (Faction == EyeFaction::Fnord ? Fnord : Eye);
	}
	FLinearColor HullColor(int32 F)
	{
		return F == EyeFaction::Faithful ? FLinearColor(0.55f, 0.42f, 0.15f) : (F == EyeFaction::Fnord ? FLinearColor(0.12f, 0.22f, 0.1f) : FLinearColor(0.16f, 0.16f, 0.18f));
	}
}

AEyeSpaceHazards::AEyeSpaceHazards()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeSpaceHazards* AEyeSpaceHazards::Get(const UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	static TWeakObjectPtr<AEyeSpaceHazards> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World) { return Cached.Get(); }
	for (TActorIterator<AEyeSpaceHazards> It(World); It; ++It) { Cached = *It; return *It; }
	return nullptr;
}

void AEyeSpaceHazards::Ensure(UWorld* World)
{
	if (World && !Get(World))
	{
		World->SpawnActor<AEyeSpaceHazards>(FVector::ZeroVector, FRotator::ZeroRotator);
	}
}

bool AEyeSpaceHazards::PlayerShip(FVector& OutPos, float& OutR, FVector& OutVel) const
{
	FShipT T;
	if (!ShipOf(EyeNet::LocalSurvivor(this), T)) { return false; }
	OutPos = T.Pos; OutR = T.R; OutVel = T.Vel;
	return true;
}

// (Claude di Simo) la nave di un giocatore qualunque (chi ospita fa inseguire anche quella di chi e' entrato)
bool AEyeSpaceHazards::ShipOf(const AEyeSurvivor* P, FShipT& Out) const
{
	if (!P || P->IsDead()) { return false; }
	const APlayerState* Ps = P->GetPlayerState();
	Out.Pid = Ps ? Ps->GetPlayerId() : -1;
	Out.Faction = P->GetFaction();
	if (AEyeWingShip* W = AEyeWingShip::PilotedBy(P))
	{
		Out.Pos = W->GetPos(); Out.R = 550.f; Out.Vel = W->GetVelocity(); Out.bEsc = W->IsHyper();
		return true;
	}
	if (!P->IsLocallyControlled())
	{
		// la navetta di un altro giocatore: chi ospita la conosce dalla rete (Wings)
		for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
		{
			if (It->IsPiloted() && It->GetOwnerId() == Out.Pid && !It->IsActorBeingDestroyed())
			{
				Out.Pos = It->GetPos(); Out.R = 550.f; Out.Vel = It->GetVelocity(); Out.bEsc = It->IsHyper() || Out.Vel.Size() > 60000.f;
				return true;
			}
		}
	}
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this))
	{
		FVector Off;
		if (B->IsFlying() && (B->GetPilot() == P || B->IsAboard(P->GetActorLocation(), Off)))
		{
			Out.Pos = B->GetShipCenter(); Out.R = B->GetShipRadius(); Out.Vel = B->GetShipVelocity(); Out.bEsc = B->IsHyper() || B->IsWarping();
			return true;
		}
	}
	return false;
}

void AEyeSpaceHazards::GatherShips(TArray<FShipT>& Out) const
{
	TArray<AEyeSurvivor*> All;
	if (EyeNet::IsNet(this)) { EyeNet::Survivors(this, All); }
	else if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { All.Add(Me); }
	for (AEyeSurvivor* S : All)
	{
		FShipT T;
		if (!ShipOf(S, T) || AEyeTerraSpace::AltitudeOf(this, T.Pos) <= SpaceFrom) { continue; }
		bool bSame = false;   // due sulla stessa nave-casa: una sola pattuglia
		for (const FShipT& O : Out) { if (FVector::DistSquared(O.Pos, T.Pos) < FMath::Square(1000.f)) { bSame = true; } }
		if (!bSame) { Out.Add(T); }
	}
}

void AEyeSpaceHazards::Tick(float Dt)
{
	Super::Tick(Dt);
	Time += Dt;
	HitCooldown -= Dt;
	// (Claude di Simo) -EyePatrolDuoTest (su tutti e due): chi ospita decolla, sale a 8 km e chiama una pattuglia; chi e' entrato
	// (a terra) colpisce due volte un caccia e rompe un meteorite; tutti e due scrivono ogni 3 s i caccia che vedono
	static const bool bPatrolDuo = FParse::Param(FCommandLine::Get(), TEXT("EyePatrolDuoTest"));
	if (bPatrolDuo)
	{
		static float QT = 0.f, QLog = 0.f, QHit = 0.f; static int32 QS = 0, QHits = 0;
		QT += Dt;
		AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
		AEyeTerraBase* QB = AEyeTerraBase::Get(this);
		const bool bCl = EyeNet::IsClient(this);
		FVector QCab; FRotator QLook;
		if (!bCl && Me && QB && QS == 0 && QT > 22.f && QB->GetShipCabin(QCab, QLook)) { Me->Teleport(QCab); QB->DebugLaunch(Me); QS = 1; }
		if (!bCl && QB && QS == 1 && QT > 25.f) { QB->DebugSetShipOffset(FVector(0.f, 0.f, 800000.f)); QS = 2; }
		if (!bCl && QS == 2 && QT > 30.f) { SpawnPatrol(1, false); UE_LOG(LogTemp, Display, TEXT("EyePatrolDuo: pattuglia chiamata, caccia %d"), Fighters.Num()); QS = 3; }
		if (bCl && QT > 42.f && QT > QHit && QHits < 10 && Fighters.Num() > 0)
		{
			QHit = QT + 0.6f; ++QHits;
			UE_LOG(LogTemp, Display, TEXT("EyePatrolDuo: colpisco il caccia %d: %d"), Fighters[0].NetId, ShotHit(Fighters[0].Pos) ? 1 : 0);
			if (QHits == 2) { BreakRock(777); }
		}
		if (QT > 26.f && QT > QLog)
		{
			QLog = QT + 3.f;
			FString L;
			for (const FFighter& F : Fighters) { L += FString::Printf(TEXT(" [%d f%d %s arr%d bersaglio %d]"), F.NetId, F.Faction, *F.Pos.ToCompactString(), F.bAngry ? 1 : 0, F.Target); }
			UE_LOG(LogTemp, Display, TEXT("EyePatrolDuo t=%.0f %s: caccia %d, meteorite 777 rotto %d, colpi in volo %d:%s"), QT, bCl ? TEXT("OSPITE") : TEXT("HOST"), Fighters.Num(), Broken.Contains(777) ? 1 : 0, Bolts.Num(), *L);
		}
		if (QT > 64.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeRamTest: una foto del suolo da 400 m, poi nella fascia dei meteoriti la nave ne sfonda 12 di fila (scafo prima e dopo)
	static const bool bRamTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRamTest"));
	if (bRamTest)
	{
		static int32 Step = 0, Hits = 0;
		static float T = 0.f;
		static FVector Base0 = FVector::ZeroVector;
		AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
		AEyeTerraBase* B = AEyeTerraBase::Get(this);
		const FVector Cam0 = Me ? Me->GetActorLocation() : FVector::ZeroVector;
		T += Dt;
		if (Me && B)
		{
			if (Step == 0 && Time > 18.f) { Base0 = B->GetShipCenter(); B->DebugLaunch(Me); Step = 1; T = 0.f; }
			else if (Step == 1 && T > 3.f) { B->DebugSetShipOffset(FVector(0.f, 0.f, 40000.f)); Me->SetView(Me->GetView().Yaw, -30.f); if (T > 8.f) { FScreenshotRequest::RequestScreenshot(TEXT("Ram_alto400"), true, false); Step = 2; T = 0.f; } }
			else if (Step == 2 && T > 0.7f) { B->DebugSetShipOffset(FVector(0.f, 0.f, (BeltLow + BeltHigh) * 0.5f)); if (T > 4.f) { UE_LOG(LogTemp, Display, TEXT("EyeRamTest: meteoriti vicini %d, scafo %.0f, vita %.0f"), Rocks.Num(), B->GetShipHull(), Me->GetHealth()); Step = 3; T = 0.f; } }
			else if (Step == 3 && T > 0.35f && Rocks.Num())
			{
				T = 0.f;
				const int32 Was = Broken.Num();
				const FRock K = Rocks[Rocks.Num() / 2];
				B->DebugSetShipOffset(K.Pos - Base0);
				CollideRocks(Dt);
				UE_LOG(LogTemp, Display, TEXT("EyeRamTest: sasso di raggio %.0f m, rotti %d -> %d, scafo %.1f, vita %.0f, in volo %d"), K.R / 100.f, Was, Broken.Num(), B->GetShipHull(), Me->GetHealth(), B->IsFlying() ? 1 : 0);
				if (++Hits == 6) { FScreenshotRequest::RequestScreenshot(TEXT("Ram_urto"), true, false); }
				if (Hits >= 12) { Step = 4; }
			}
			// poi in viaggio fino al pianeta di casa dei Fedeli, e giu' a 1 km: nessuno deve sparare
			else if (Step == 4 && T > 1.f) { B->DebugWarp(3); Step = 5; T = 0.f; }
			else if (Step == 5 && T > 3.f && !B->IsWarping())
			{
				UE_LOG(LogTemp, Display, TEXT("EyeRamTest: arrivato sul pianeta %d, caccia %d, colpi %d, scafo %.1f, vita %.0f"), EyeTerra::PlanetAtWorld(Cam0.X), Fighters.Num(), Bolts.Num(), B->GetShipHull(), Me->GetHealth());
				Step = 6; T = 0.f;
			}
			else if (Step == 6 && T > 12.f)
			{
				const FVector C = B->GetShipCenter();
				UE_LOG(LogTemp, Display, TEXT("EyeRamTest: dopo 12 s in orbita: caccia %d, colpi %d, scafo %.1f, vita %.0f"), Fighters.Num(), Bolts.Num(), B->GetShipHull(), Me->GetHealth());
				B->DebugSetShipOffset(FVector(C.X - Base0.X, C.Y - Base0.Y, 100000.f));
				Step = 7; T = 0.f;
			}
			else if (Step == 7 && T > 15.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeRamTest: dopo 15 s nell'aria del pianeta: caccia %d, scafo %.1f, vita %.0f"), Fighters.Num(), B->GetShipHull(), Me->GetHealth());
				FGenericPlatformMisc::RequestExit(false); Step = 8;
			}
		}
	}
	// -EyeArrive=4.10.14: il viaggio su quei pianeti e la discesa, con una foto e lo stato del mondo a ogni quota
	static FString ArriveList;
	static const bool bArrive = FParse::Value(FCommandLine::Get(), TEXT("EyeArrive="), ArriveList);
	if (bArrive)
	{
		static TArray<FString> List;
		static int32 Step = 0, At = 0, Q = 0;
		static float T = 0.f;
		static FVector Base0 = FVector::ZeroVector;
		static const float Alts[] = { 2200.f, 500.f, 60.f };
		AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
		AEyeTerraBase* B = AEyeTerraBase::Get(this);
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if (List.Num() == 0) { ArriveList.ParseIntoArray(List, TEXT(".")); }
		T += Dt;
		if (Me && B && W && List.Num())
		{
			const int32 Want = At < List.Num() ? FCString::Atoi(*List[At]) : 0;
			const FVector C = B->GetShipCenter();
			const float G = (float)FMath::Max(W->GetGen().Sample(FMath::FloorToInt(C.X / EyeTerra::VoxelSize), FMath::FloorToInt(C.Y / EyeTerra::VoxelSize)).Height, EyeTerra::WaterLevel) * EyeTerra::VoxelSize;
			if (Step == 0 && Time > 18.f) { Base0 = C; B->DebugLaunch(Me); Step = 1; T = 0.f; }
			else if (Step == 1 && T > 3.f) { B->DebugSetShipOffset(FVector(C.X - Base0.X, C.Y - Base0.Y, 400000.f)); Step = 2; T = 0.f; }
			else if (Step == 2 && T > 2.5f) { B->DebugWarp(Want); Step = 3; T = 0.f; }
			else if (Step == 3 && T > 3.f && !B->IsWarping()) { Step = 4; T = 0.f; Q = 0; }
			else if (Step == 4)
			{
				// giu' a 250 m/s fino alla quota, poi 3 secondi fermi
				const float Goal = G + Alts[Q] * 100.f;
				const float Alt = AEyeTerraSpace::AltitudeOf(this, C);
				static float NextLine = 0.f;
				if (Time > NextLine)
				{
					NextLine = Time + 3.f;
					FVector Fc = FVector::ZeroVector; double Fr = 0.0;
					const bool bF = AEyeTerraSpace::GetFreeOrbit(this, Fc, Fr);
					const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
					const FVector Cm = Pc && Pc->PlayerCameraManager ? Pc->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
					UE_LOG(LogTemp, Display, TEXT("EyeArrive: scendo su %d: quota %.0f m (voluta %.0f), nave %s, occhi %s, io %s, sfera %d centro %s raggio %.0f"), Want, Alt / 100.f, Goal / 100.f,
						*C.ToCompactString(), *Cm.ToCompactString(), *Me->GetActorLocation().ToCompactString(), bF ? 1 : 0, *Fc.ToCompactString(), Fr);
				}
				if (Alt > Goal + 600.f) { FVector Fc; double Fr = 0.0; const FVector Down = AEyeTerraSpace::GetFreeOrbit(this, Fc, Fr) ? (Fc - C).GetSafeNormal() : -FVector::UpVector; B->DebugSetShipOffset(C - Base0 + Down * FMath::Min(FMath::Min(Dt, 0.1f) * 60000.f, Alt - Goal)); T = 0.f; }
				Me->SetView(Me->GetView().Yaw, -25.f);
				if (T > 2.f)
				{
					UE_LOG(LogTemp, Display, TEXT("EyeArrive: pianeta %d (voluto %d) a %.0f m dal suolo, orbita %d: %s"), EyeTerra::PlanetAtWorld(C.X), Want, (C.Z - G) / 100.f, AEyeTerraSpace::InOrbit(this) ? 1 : 0, *W->DebugLoad());
					FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Arr_%02d_%d"), Want, Q), true, false);
					T = 0.f; ++Q; Step = Q >= UE_ARRAY_COUNT(Alts) ? 5 : 4;
				}
			}
			// (Claude di Simo) -EyeArriveDie: sul primo pianeta si muore, si rinasce (sulla nave), si passa 10 s a casa
			// (come chi rinasceva alla base) e si torna a bordo: poi il giro continua e si vede se quel pianeta si carica
			else if (Step == 5 && T > 0.7f && At == 0 && FParse::Param(FCommandLine::Get(), TEXT("EyeArriveDie")) && !Me->IsDead() && Q < 100)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeArriveDie: muoio sul pianeta %d"), EyeTerra::PlanetAtWorld(Me->GetActorLocation().X));
				Me->DebugDie(); Q = 100; Step = 20; T = 0.f;
			}
			else if (Step == 20 && T > 5.f)
			{
				Me->Respawn();
				FVector Off;
				UE_LOG(LogTemp, Display, TEXT("EyeArriveDie: rinato a %.0f m dal centro della nave, a bordo %d, pianeta %d"), FVector::Dist(Me->GetActorLocation(), B->GetShipCenter()) / 100.f, B->IsAboard(Me->GetActorLocation(), Off) ? 1 : 0, EyeTerra::PlanetAtWorld(Me->GetActorLocation().X));
				FScreenshotRequest::RequestScreenshot(TEXT("Arr_Respawn"), true, false);
				Step = 21; T = 0.f;
			}
			else if (Step == 21 && T > 3.f)
			{
				FVector Home = Me->GetBirthPoint();
				if (Home.Z <= 0.f) { Home = Base0; }
				Home.Z = W->GroundZ(Home) + 4.f;
				Me->Teleport(Home);
				Step = 22; T = 0.f;
			}
			else if (Step == 22 && T > 10.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeArriveDie: a casa (pianeta %d): %s"), EyeTerra::PlanetAtWorld(Me->GetActorLocation().X), *W->DebugLoad());
				B->DebugSitDown(Me);
				Step = 5; T = 0.f;
			}
			else if (Step == 5 && T > 0.7f) { ++At; if (At >= List.Num()) { UE_LOG(LogTemp, Display, TEXT("EyeArrive: fine")); FGenericPlatformMisc::RequestExit(false); Step = 9; } else { Step = 1; T = 3.f; } }
		}
	}
	if (RockISM.Num() == 0)
	{
		auto Make = [this](const TCHAR* Shape) -> UInstancedStaticMeshComponent*
		{
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
			I->SetupAttachment(RootComponent);
			I->SetAbsolute(true, true, true);
			I->SetStaticMesh(EyeAssets::Shape(Shape));
			I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			I->SetCastShadow(false);
			I->bNeverDistanceCull = true;
			I->RegisterComponent();
			return I;
		};
		// (Claude di Manu) rocce vere, spaccate e coi crateri; senza i modelli tornano i cubi scuri
		for (int32 k = 0; k < 4; ++k)
		{
			UInstancedStaticMeshComponent* R = Make(TEXT("Cube"));
			if (UStaticMesh* M = EyeAssets::CloseBody(*FString::Printf(TEXT("AST_%d"), k))) { R->SetStaticMesh(M); R->SetCastShadow(true); }
			else { EyeAssets::ApplySurface(R, FLinearColor(0.07f, 0.06f, 0.055f), 0.95f, 0.f); }
			RockISM.Add(R);
		}
		BoltISM = Make(TEXT("Cube"));
		EyeAssets::ApplyNeon(BoltISM, FLinearColor(1.f, 0.25f, 0.1f), 30.f);
		for (int32 f = 0; f < EyeFaction::Count; ++f)
		{
			UInstancedStaticMeshComponent* Hull = Make(TEXT("Cube"));
			EyeAssets::ApplySurface(Hull, HullColor(f), 0.45f, 0.6f);
			UInstancedStaticMeshComponent* Glow = Make(TEXT("Cube"));
			EyeAssets::ApplyNeon(Glow, EyeFaction::Color(f), 25.f);
			ShipISM.Add(Hull);
			ShipISM.Add(Glow);
		}
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const bool bSpace = AEyeTerraSpace::AltitudeOf(this, Cam) > SpaceFrom;
	// (Claude di Simo) IN RETE i caccia li muove chi ospita (anche quando lui e' a terra: inseguono la nave dell'altro)
	const bool bClient = EyeNet::IsClient(this);
	const bool bNet = EyeNet::IsNet(this);
	auto RunFighters = [&]()
	{
		if (bClient) { SyncFighters(Dt); }
		else { UpdatePatrols(Dt); if (bNet) { PublishFighters(); } }
	};
	if (!bSpace)
	{
		if (Rocks.Num() > 0) { Rocks.Reset(); for (UInstancedStaticMeshComponent* R : RockISM) { R->ClearInstances(); } LastCell = FIntVector(INT32_MAX); }
		if (Bolts.Num() > 0) { Bolts.Reset(); BoltISM->ClearInstances(); }
		LastPlanet = -1;
		if (bNet) { RunFighters(); }
		else if (Fighters.Num() > 0) { ClearFighters(); PatrolTimers.Reset(); LastPlanets.Reset(); }
		DrawFighters();
		return;
	}
	// IPERSPAZIO = FUGA: chi ti inseguiva resta indietro (e per un po' nessuno ti ritrova; lo decide UpdatePatrols)
	const bool bEscape = IsEscaping();
	if (bEscape && !bWasEscaping)
	{
		const int32 MyId = EyeNet::LocalPlayerId(this);
		bool bMine = false;
		for (const FFighter& F : Fighters) { if (F.Target == MyId || !bNet) { bMine = true; } }
		if (bMine)
		{
			if (AEyeSurvivor* EP = EyeNet::LocalSurvivor(this)) { EP->ShowMessage(TEXT("SEMINATI! I CACCIA RESTANO INDIETRO"), 2.5f, true); }
		}
		Bolts.Reset();
		BoltISM->ClearInstances();
	}
	bWasEscaping = bEscape;
	UpdateRocks(Cam);
	if (!bEscape) { CollideRocks(Dt); }
	RunFighters();
	UpdateBolts(Dt);
	DrawFighters();
}

bool AEyeSpaceHazards::IsEscaping() const
{
	AEyeSurvivor* P = EyeNet::LocalSurvivor(this);
	if (AEyeWingShip* W = AEyeWingShip::PilotedBy(P)) { return W->IsHyper(); }
	if (const AEyeTerraBase* B = AEyeTerraBase::Get(this)) { return B->IsHyper() || B->IsWarping(); }
	return false;
}

void AEyeSpaceHazards::UpdateRocks(const FVector& Cam)
{
	const FIntVector C(FMath::FloorToInt(Cam.X / Cell), FMath::FloorToInt(Cam.Y / Cell), FMath::FloorToInt(Cam.Z / Cell));
	if (C == LastCell && !bRocksDirty) { return; }
	LastCell = C;
	bRocksDirty = false;
	Rocks.Reset();
	TArray<FTransform> X[4];
	const AEyeSkyWar* Fleet = AEyeSkyWar::Get(this);
	for (int32 dz = -Reach; dz <= Reach; ++dz)
	for (int32 dy = -Reach; dy <= Reach; ++dy)
	for (int32 dx = -Reach; dx <= Reach; ++dx)
	{
		const FIntVector K = C + FIntVector(dx, dy, dz);
		const FVector Mid = (FVector(K) + FVector(0.5f)) * Cell;
		const float Alt = AEyeTerraSpace::AltitudeOf(this, Mid);
		const bool bBelt = Alt > BeltLow && Alt < BeltHigh;
		if (!bBelt && Alt < FieldLow) { continue; }
		const uint32 H = CellHash(K);
		FRandomStream R((int32)(H & 0x7FFFFFFF));
		// (Edward) piu' rada: l'utente si incagliava scendendo sugli altri pianeti
		if (R.FRand() > (bBelt ? 0.35f : 0.05f)) { continue; }
		const int32 N = bBelt ? R.RandRange(2, 5) : R.RandRange(2, 4);
		for (int32 i = 0; i < N; ++i)
		{
			const uint64 Key = ((uint64)H << 8) | (uint64)i;
			const FVector P = FVector(K) * Cell + FVector(R.FRand(), R.FRand(), R.FRand()) * Cell;
			const float Pick = R.FRand();
			const float Rad = Pick > 0.97f ? R.FRandRange(1500.f, 2400.f) : FMath::Lerp(180.f, 1200.f, Pick * Pick);
			const FRotator Rot(R.FRandRange(0.f, 360.f), R.FRandRange(0.f, 360.f), R.FRandRange(0.f, 360.f));
			const FVector Sc = FVector(R.FRandRange(0.8f, 1.2f), R.FRandRange(0.7f, 1.1f), R.FRandRange(0.6f, 1.f)) * (Rad / 50.f);
			if (Broken.Contains(Key)) { continue; }
			if (Fleet && Fleet->FindCapitalNear(P, 34000.f + Rad) >= 0) { continue; }   // (Claude di Manu) niente sassi dentro gli incrociatori
			Rocks.Add({ P, Rad, Key });
			X[((H >> 9) + i) & 3].Add(FTransform(Rot, P, Sc));
		}
	}
	for (int32 k = 0; k < RockISM.Num(); ++k)
	{
		RockISM[k]->ClearInstances();
		if (X[k].Num() > 0) { RockISM[k]->AddInstances(X[k], false, false, false); }
	}
}

void AEyeSpaceHazards::Burst(const FVector& P, float Size)
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(P, Size);
		FX->Sparks(P, FVector::UpVector, 30, FLinearColor(1.f, 0.55f, 0.2f), 2500.f);
		FX->Smoke(P, 4, Size * 0.6f, FLinearColor(0.2f, 0.19f, 0.18f), 2.5f, 0.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), P, 1.f, FMath::FRandRange(0.8f, 1.1f), 30000.f); }
}

void AEyeSpaceHazards::CollideRocks(float Dt)
{
	FVector Pos, Vel;
	float R = 0.f;
	if (!PlayerShip(Pos, R, Vel)) { return; }
	const FVector Prev = Pos - Vel * Dt;
	for (int32 i = 0; i < Rocks.Num(); ++i)
	{
		const FRock& K = Rocks[i];
		// a tutta velocita' si controlla il tratto, non solo il punto (niente sassi attraversati)
		const float DSeg = FMath::PointDistToSegment(K.Pos, Prev, Pos);
		if (DSeg > K.R + R)
		{
			// DI UN PELO: schivato per poco ad alta velocita' = un premio (spinta ed energia stellare)
			if (DSeg < K.R + R + 900.f && Vel.Size() > 2500.f && K.Key != LastNearKey)
			{
				LastNearKey = K.Key;
				AEyeSurvivor* NP = EyeNet::LocalSurvivor(this);
				if (AEyeTerraBase* NB = AEyeTerraBase::Get(this); NB && !AEyeWingShip::PilotedBy(NP)) { NB->NearMissBoost(); }
				if (NP) { NP->ShowMessage(TEXT("DI UN PELO!  +SPINTA  +ENERGIA"), 1.2f, true); }
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("jet_pass"), 0.9f, 1.2f); }
				AEyeSurvivor::Shake(this, Pos, 0.35f, 1e9f);
			}
			continue;
		}
		// (Manu) SFONDATO: il sasso va in pezzi e la nave tira dritto. Niente rimbalzo, niente ferite a chi guida; lo scafo
		// perde un graffio (1%) e mai sotto il 40%: un meteorite non distrugge piu' la nave
		const FVector At = K.Pos + (Pos - K.Pos).GetSafeNormal() * K.R;
		AEyeSurvivor* P = EyeNet::LocalSurvivor(this);
		if (!AEyeWingShip::PilotedBy(P) && HitCooldown <= 0.f)
		{
			if (AEyeTerraBase* B = AEyeTerraBase::Get(this)) { B->DamageShip(FMath::Clamp(B->GetShipHull() - 40.f, 0.f, 1.f), At, true); }
		}
		if (HitCooldown <= 0.f)
		{
			AEyeSurvivor::Shake(this, At, 0.6f, 9000.f);
			if (P) { P->ShowMessage(TEXT("METEORITE SFONDATO!"), 1.2f, true); }
			HitCooldown = 0.8f;
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 0.8f, 0.7f, 20000.f); }
		BreakRock(K.Key);   // (Claude di Simo) rotto per tutti
	}
}

void AEyeSpaceHazards::SpawnPatrol(int32 Faction, bool bAmbush)
{
	if (EyeNet::IsClient(this)) { return; }   // (Claude di Simo) in rete le pattuglie le fa nascere chi ospita
	FShipT T;
	if (!ShipOf(EyeNet::LocalSurvivor(this), T)) { return; }
	SpawnPatrolAt(Faction, bAmbush, T);
}

void AEyeSpaceHazards::SpawnPatrolAt(int32 Faction, bool bAmbush, const FShipT& T)
{
	const FVector Pos = T.Pos, Vel = T.Vel;
	const FVector Fw = Vel.SizeSquared() > 10000.f ? Vel.GetSafeNormal() : FVector::ForwardVector;
	const FVector Side = FVector::CrossProduct(Fw, FVector::UpVector).GetSafeNormal();
	const int32 N = bAmbush ? 3 : 2 + FMath::RandRange(0, 1);
	const FVector From = Pos + Fw * 60000.f + Side * FMath::FRandRange(-25000.f, 25000.f) + FVector(0, 0, FMath::FRandRange(-6000.f, 8000.f));
	for (int32 i = 0; i < N; ++i)
	{
		FFighter F;
		F.Pos = From + Side * (i - N / 2) * 2500.f - Fw * FMath::Abs(i - N / 2) * 1800.f;   // a cuneo
		F.Vel = -Fw * 8000.f;
		F.HP = 4.f;
		F.FireT = 2.f + i * 0.4f;
		F.Faction = (uint8)Faction;
		F.Phase = i * 1.3f;
		F.Mesh = MakeFighterMesh(Faction);
		Dress(F);
		F.NetId = NextNetId++;
		F.Target = T.Pid;
		Fighters.Add(F);
	}
	AEyeSurvivor* P = EyeNet::LocalSurvivor(this);
	FShipT Mine;
	if (P && ShipOf(P, Mine) && Mine.Pid == T.Pid)
	{
		P->ShowMessage(bAmbush ? FString::Printf(TEXT("CACCIA DEI %s DI GUARDIA AL PIANETA (NON SPARANO SE NON LI ATTACCHI)"), EyeFaction::Name(Faction))
			: FString::Printf(TEXT("PATTUGLIA DEI %s IN ARRIVO (SCANNER): SPARANO SOLO SE LI ATTACCHI"), EyeFaction::Name(Faction)), 3.5f, true);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.8f, 0.7f); }
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(bAmbush ? TEXT("Caccia di guardia al pianeta. Se non li tocchiamo, non ci toccano.") : TEXT("Caccia nemici in avvicinamento. Tranquillo: sparano solo se li provochi.")); }
	}
}

void AEyeSpaceHazards::UpdatePatrols(float Dt)
{
	// (Claude di Simo) ogni nave nello spazio (la tua e, in rete, quella di chi e' entrato) ha le sue pattuglie
	TArray<FShipT> Ships;
	GatherShips(Ships);
	auto DropOf = [this](int32 Pid) { for (int32 i = Fighters.Num() - 1; i >= 0; --i) { if (Fighters[i].Target == Pid) { DropFighter(i, false); } } };
	TSet<int32> Seen;
	for (const FShipT& T : Ships)
	{
		Seen.Add(T.Pid);
		float& Timer = PatrolTimers.FindOrAdd(T.Pid, 90.f);
		if (T.bEsc)
		{
			// IPERSPAZIO = FUGA: chi la inseguiva resta indietro
			DropOf(T.Pid);
			Timer = FMath::Max(Timer, 120.f);
			continue;
		}
		// (Manu) SI ENTRA IN PACE: cambiando pianeta chi ti seguiva resta indietro, e per un po' non arrivano pattuglie. I pianeti
		// di casa delle altre fazioni hanno i loro caccia di guardia, che non sparano se non li attacchi (Claude di Simo)
		const int32 Here = EyeTerra::PlanetAtWorld(T.Pos.X);
		int32& Last = LastPlanets.FindOrAdd(T.Pid, -1);
		if (Here != Last)
		{
			Last = Here;
			DropOf(T.Pid);
			Timer = FMath::Max(Timer, 150.f);
			const int32 HomeF = Here == 0 ? (int32)EyeFaction::Eye : (Here == 3 ? (int32)EyeFaction::Faithful : (Here == 8 ? (int32)EyeFaction::Fnord : -1));
			(void)HomeF;   // (Claude di Manu) niente piu' guardie che sbarrano i pianeti casa delle altre fazioni: ci si entra liberi
		}
		bool bHas = false;
		for (const FFighter& F : Fighters) { if (F.Target == T.Pid) { bHas = true; break; } }
		if (!bHas)
		{
			Timer -= Dt;
			if (Timer <= 0.f)
			{
				Timer = FMath::FRandRange(150.f, 240.f);   // (Edward) meno pattuglie
				SpawnPatrolAt((T.Faction + FMath::RandRange(1, 2)) % EyeFaction::Count, false, T);
			}
		}
	}
	for (auto It = LastPlanets.CreateIterator(); It; ++It) { if (!Seen.Contains(It.Key())) { It.RemoveCurrent(); } }   // scesi dallo spazio
	const bool bNet = EyeNet::IsNet(this);
	for (int32 i = Fighters.Num() - 1; i >= 0; --i)
	{
		FFighter& F = Fighters[i];
		const FShipT* T = Ships.FindByPredicate([&F](const FShipT& S) { return S.Pid == F.Target; });
		if (!T || FVector::Dist(F.Pos, T->Pos) > 1500000.f)
		{
			DropFighter(i, false);   // persi di vista: tornano a casa
			continue;
		}
		const FVector Ship = T->Pos, ShipVel = T->Vel;
		// girano attorno alla nave a 250-400 m e la tagliano in passate
		const float A = Time * 0.5f + F.Phase;
		const FVector Off = FVector(FMath::Cos(A), FMath::Sin(A), 0.35f * FMath::Sin(A * 1.7f)) * (25000.f + 15000.f * FMath::Sin(A * 0.3f + F.Phase));
		const FVector To = Ship + Off - F.Pos;
		const float Speed = FMath::Clamp(To.Size() * 0.6f, 5000.f, ShipVel.Size() + 12000.f);
		F.Vel = FMath::VInterpTo(F.Vel, To.GetSafeNormal() * Speed, Dt, 1.4f);
		F.Pos += F.Vel * Dt;
		{
			// (Claude di Manu) navi, basi e incrociatori sono solidi anche per le pattuglie: rimbalzano via
			FVector C = F.Pos, N;
			if (EyeSolid::PushOut(this, C, 350.f, nullptr, &N)) { F.Pos = C; F.Vel -= N * FMath::Min(0.0, FVector::DotProduct(F.Vel, N)) * 1.6; }
		}
		F.FireT -= Dt;
		const float D = FVector::Dist(F.Pos, Ship);
		if (F.FireT <= 0.f && D < 70000.f && F.bAngry)   // (Claude di Simo) nello spazio le fazioni non attaccano per prime
		{
			F.FireT = FMath::FRandRange(1.3f, 2.3f);
			const FVector Lead = Ship + ShipVel * (D / BoltSpeed) + FMath::VRand() * 300.f;
			const FVector BV = (Lead - F.Pos).GetSafeNormal() * BoltSpeed + F.Vel * 0.3f;
			Bolts.Add({ F.Pos, BV, 0.f });
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::ShipShot((int32)F.Faction), F.Pos, 0.75f, FMath::FRandRange(0.96f, 1.05f), 25000.f); }
			if (bNet) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_FighterFire(F.Pos, BV, F.Faction); } }
		}
	}
}

void AEyeSpaceHazards::PublishFighters()
{
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	NS->Fighters.SetNum(Fighters.Num());
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		const FFighter& F = Fighters[i];
		FEyeNetFighter& N = NS->Fighters[i];
		N.Id = F.NetId; N.Faction = F.Faction; N.Flags = F.bAngry ? 1 : 0; N.Target = F.Target; N.Pos = F.Pos; N.Vel = F.Vel;
	}
}

void AEyeSpaceHazards::SyncFighters(float Dt)
{
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	const int32 MyId = EyeNet::LocalPlayerId(this);
	bool bHadMine = false;
	for (const FFighter& F : Fighters) { if (F.Target == MyId) { bHadMine = true; } }
	for (int32 i = Fighters.Num() - 1; i >= 0; --i)
	{
		const int32 Id = Fighters[i].NetId;
		if (!NS->Fighters.ContainsByPredicate([Id](const FEyeNetFighter& N) { return N.Id == Id; })) { DropFighter(i, false); }
	}
	int32 NewFaction = -1;
	for (const FEyeNetFighter& N : NS->Fighters)
	{
		FFighter* F = Fighters.FindByPredicate([&N](const FFighter& X) { return X.NetId == N.Id; });
		if (!F)
		{
			FFighter Nf;
			Nf.Pos = N.Pos; Nf.Vel = N.Vel; Nf.HP = 4.f; Nf.FireT = 0.f; Nf.Faction = N.Faction; Nf.Phase = N.Id * 1.3f;
			Nf.Mesh = MakeFighterMesh(N.Faction);
			Dress(Nf);
			Nf.NetId = N.Id; Nf.bPuppet = true; Nf.NetPos = N.Pos; Nf.LastRecv = N.Pos;
			F = &Fighters.Add_GetRef(Nf);
			if (N.Target == MyId && !bHadMine) { NewFaction = N.Faction; }
		}
		F->Target = N.Target;
		F->bAngry = (N.Flags & 1) != 0;
		F->Vel = N.Vel;
		if (!F->LastRecv.Equals(N.Pos, 1.f)) { F->LastRecv = N.Pos; F->NetPos = N.Pos; }
		else { F->NetPos += F->Vel * Dt; }   // fra un pacchetto e l'altro tira dritto
		F->Pos = FMath::VInterpTo(F->Pos, F->NetPos, Dt, 8.f);
		if (FVector::DistSquared(F->Pos, F->NetPos) > FMath::Square(20000.f)) { F->Pos = F->NetPos; }
	}
	if (NewFaction >= 0)
	{
		if (AEyeSurvivor* P = EyeNet::LocalSurvivor(this))
		{
			P->ShowMessage(FString::Printf(TEXT("PATTUGLIA DEI %s IN ARRIVO (SCANNER): SPARANO SOLO SE LI ATTACCHI"), EyeFaction::Name(NewFaction)), 3.5f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.8f, 0.7f); }
		}
	}
}

void AEyeSpaceHazards::NetAddBolt(const FVector& From, const FVector& InVel, uint8 InFaction)
{
	if (!EyeNet::IsClient(this)) { return; }   // chi ospita l'ha gia' sparato
	Bolts.Add({ From, InVel, 0.f });
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(EyeImpact::ShipShot((int32)InFaction), From, 0.75f, FMath::FRandRange(0.96f, 1.05f), 25000.f); }
}

void AEyeSpaceHazards::BreakRock(uint64 Key)
{
	NetRockBroken(Key);
	if (EyeNet::IsClient(this)) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_RockBroken((int64)Key); } }
	else if (EyeNet::IsNet(this)) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_RockBroken((int64)Key); } }
}

void AEyeSpaceHazards::NetRockBroken(uint64 Key)
{
	if (Broken.Contains(Key)) { return; }
	Broken.Add(Key);
	for (const FRock& K : Rocks) { if (K.Key == Key) { Burst(K.Pos, K.R * 1.2f); break; } }
	bRocksDirty = true;
}

void AEyeSpaceHazards::NetFighterHit(int32 Id, const FVector& At)
{
	for (int32 i = 0; i < Fighters.Num(); ++i) { if (Fighters[i].NetId == Id) { HitFighter(i, At, false); return; } }
}

void AEyeSpaceHazards::NetApplyHit(int32 Id, const FVector& At, bool bKill)
{
	if (!EyeNet::IsClient(this)) { return; }   // chi ospita l'ha gia' fatto
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		FFighter& F = Fighters[i];
		if (F.NetId != Id) { continue; }
		if (F.Mesh) { F.Mesh->Blast(At, 200.f, true); }
		HitCraft(F, At);
		if (bKill)
		{
			Burst(F.Pos, 900.f);
			DropFighter(i, true);
			FVector Ship, V; float R = 0.f;
			if (PlayerShip(Ship, R, V) && FVector::Dist(Ship, At) < 80000.f)
			{
				if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(Fighters.Num() == 0 ? TEXT("PATTUGLIA DISTRUTTA!") : TEXT("CACCIA ABBATTUTO!"), 2.f, true); }
			}
		}
		return;
	}
}

void AEyeSpaceHazards::HitFighter(int32 i, const FVector& P, bool bByLocal)
{
	FFighter& F = Fighters[i];
	F.HP -= 1.f;
	for (FFighter& Other : Fighters) { if (Other.Faction == F.Faction) { Other.bAngry = true; } }   // colpito: ora la pattuglia risponde
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P, FVector::UpVector, 20, FLinearColor(1.f, 0.7f, 0.3f), 2000.f); }
	HitCraft(F, P);
	if (F.Mesh) { F.Mesh->Blast(P, 200.f, true); }   // un buco vero nello scafo: i cubetti saltano via
	const bool bKill = F.HP <= 0.f || (F.Mesh && F.Mesh->Intact() < 0.45f);
	if (EyeNet::IsNet(this)) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_FighterHit(F.NetId, P, bKill); } }
	if (bKill)
	{
		Burst(F.Pos, 900.f);
		DropFighter(i, true);
		if (bByLocal)
		{
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(Fighters.Num() == 0 ? TEXT("PATTUGLIA DISTRUTTA!") : TEXT("CACCIA ABBATTUTO!"), 2.f, true); }
		}
	}
}

void AEyeNetState::Multicast_FighterFire_Implementation(FVector_NetQuantize From, FVector_NetQuantize InVel, uint8 InFaction)
{
	if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->NetAddBolt(From, InVel, InFaction); }
}

void AEyeNetState::Multicast_FighterHit_Implementation(int32 Id, FVector_NetQuantize At, bool bKill)
{
	if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->NetApplyHit(Id, At, bKill); }
}

void AEyeNetState::Multicast_RockBroken_Implementation(int64 Key)
{
	if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->NetRockBroken((uint64)Key); }
}

void AEyeTerraController::Server_FighterHit_Implementation(int32 Id, FVector_NetQuantize At)
{
	if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->NetFighterHit(Id, At); }
}

void AEyeTerraController::Server_RockBroken_Implementation(int64 Key)
{
	if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this)) { Hz->BreakRock((uint64)Key); }
}

void AEyeSpaceHazards::UpdateBolts(float Dt)
{
	FVector Ship, ShipVel;
	float ShipR = 0.f;
	const bool bShip = PlayerShip(Ship, ShipR, ShipVel);
	TArray<FTransform> X;
	for (int32 i = Bolts.Num() - 1; i >= 0; --i)
	{
		FBolt& B = Bolts[i];
		const FVector Prev = B.Pos;
		B.Pos += B.Vel * Dt;
		B.Life += Dt;
		if (bShip && FMath::PointDistToSegment(Ship, Prev, B.Pos) < ShipR)
		{
			AEyeSurvivor* P = EyeNet::LocalSurvivor(this);
			// (Claude di Simo) i colpi dei caccia tornano a fare danni: prima lo scudo, poi lo scafo (navetta o nave-casa)
			if (AEyeWingShip* PW = P ? AEyeWingShip::PilotedBy(P) : nullptr) { PW->ApplyHit(6.f, B.Pos); }
			else if (AEyeTerraBase* HB = AEyeTerraBase::Get(this); HB && HB->IsFlying()) { HB->DamageShip(3.f, B.Pos); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(B.Pos, -B.Vel.GetSafeNormal(), 16, FLinearColor(1.f, 0.4f, 0.1f), 1500.f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_hit"), B.Pos, 1.f, 1.f, 9000.f); }
			AEyeSurvivor::Shake(this, B.Pos, 0.4f, 5000.f);
			Bolts.RemoveAt(i);
			continue;
		}
		if (B.Life > 4.f) { Bolts.RemoveAt(i); continue; }
		X.Add(FTransform(B.Vel.Rotation(), B.Pos, FVector(4.f, 0.35f, 0.35f)));
	}
	BoltISM->ClearInstances();
	if (X.Num() > 0) { BoltISM->AddInstances(X, false, false, false); }
}

UEyeBlockMesh* AEyeSpaceHazards::MakeFighterMesh(int32 Faction)
{
	// cubetti da 40 cm: un caccia di 10 m ha la sua forma ma si legge "a blocchi" come la nave del giocatore
	UEyeBlockMesh* M = EyeBlocks::NewMesh(this, RootComponent, 40.f, true);
	const FLinearColor Hull = HullColor(Faction);
	const FLinearColor Glow = EyeFaction::Color(Faction);
	int32 k = 0;
	for (const FPart& Pt : Parts(Faction))
	{
		// lo scafo a strisce (un pezzo piu' chiaro e uno piu' scuro): si vede che e' costruito, non stampato
		const FLinearColor C = Pt.bGlow ? Glow : (k % 2 ? Hull * 0.65f : Hull);
		EyeBlocks::FillBox(M, Pt.Off, Pt.Size, C, Pt.bGlow ? 1.f : 0.f, Pt.bGlow ? 0 : 3);
		++k;
	}
	M->Remember();
	M->Brighten(1.8f, 0.06f);
	static bool bSaid = false;
	if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("EyeSpaceHazards: caccia a blocchi, %d cubetti"), M->NumCells()); }
	return M;
}

void AEyeSpaceHazards::Dress(FFighter& F)
{
	const int32 Side = F.Faction == EyeFaction::Faithful ? 1 : (F.Faction == EyeFaction::Fnord ? 2 : 0);
	if (EyeSkyCraft::Fighter(this, F.Mesh, Side, 1.f, F.Craft)) { EyeSkyCraft::HideBlocks(F.Mesh); }
}

void AEyeSpaceHazards::HitCraft(FFighter& F, const FVector& At)
{
	EyeSkyCraft::Hit(F.Craft, nullptr, At, 200.f, F.Vel);
	// nello spazio i pezzi staccati non cadono: scoppiano e basta
	for (EyeRobot::FPart& P : F.Craft.Parts) { if (P.bFalling) { P.bFalling = false; if (P.C) { P.C->SetVisibility(false); } } }
}

void AEyeSpaceHazards::DropFighter(int32 i, bool bBoom)
{
	if (!Fighters.IsValidIndex(i))
	{
		return;
	}
	EyeSkyCraft::Destroy(Fighters[i].Craft);
	if (UEyeBlockMesh* M = Fighters[i].Mesh)
	{
		if (bBoom) { M->Blast(Fighters[i].Pos, 900.f, true); }   // i cubetti volano via
		M->DestroyComponent();
	}
	Fighters.RemoveAt(i);
}

void AEyeSpaceHazards::ClearFighters()
{
	for (int32 i = Fighters.Num() - 1; i >= 0; --i) { DropFighter(i, false); }
}

void AEyeSpaceHazards::DrawFighters()
{
	const float Dt = GetWorld()->GetDeltaSeconds();
	for (FFighter& F : Fighters)
	{
		if (!F.Mesh) { continue; }
		EyeRobot::Tick(F.Craft, Dt, this);
		const FRotator R(F.Vel.Rotation().Pitch, F.Vel.Rotation().Yaw, FMath::Sin(Time * 2.f + F.Phase) * 30.f);
		F.Mesh->SetWorldLocationAndRotation(F.Pos, R);
	}
}

bool AEyeSpaceHazards::ShotHit(const FVector& P)
{
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		FFighter& F = Fighters[i];
		if (FVector::DistSquared(F.Pos, P) > FMath::Square(700.f)) { continue; }
		if (F.bPuppet)
		{
			// (Claude di Simo) in rete il caccia e' di chi ospita: gli mando il colpo, il buco arriva a tutti
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P, FVector::UpVector, 20, FLinearColor(1.f, 0.7f, 0.3f), 2000.f); }
			if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_FighterHit(F.NetId, P); }
			return true;
		}
		HitFighter(i, P, true);
		return true;
	}
	for (int32 i = 0; i < Rocks.Num(); ++i)
	{
		const FRock& K = Rocks[i];
		if (FVector::DistSquared(K.Pos, P) > FMath::Square(K.R)) { continue; }
		BreakRock(K.Key);   // (anche i piu' grossi)
		return true;
	}
	return false;
}

void AEyeSpaceHazards::GetBlips(TArray<FBlip>& Out) const
{
	for (const FFighter& F : Fighters)
	{
		Out.Add({ F.Pos, 0, FString::Printf(TEXT("CACCIA %s"), EyeFaction::Name(F.Faction)) });
	}
	// i sassi piu' vicini (lo scanner ne mostra un po', non tutta la fascia)
	FVector Ship, V;
	float R = 0.f;
	if (!PlayerShip(Ship, R, V)) { return; }
	TArray<const FRock*> Near;
	for (const FRock& K : Rocks) { if (FVector::DistSquared(K.Pos, Ship) < FMath::Square(60000.f)) { Near.Add(&K); } }
	Near.Sort([&Ship](const FRock& A, const FRock& B) { return FVector::DistSquared(A.Pos, Ship) < FVector::DistSquared(B.Pos, Ship); });
	for (int32 i = 0; i < Near.Num() && i < 14; ++i) { Out.Add({ Near[i]->Pos, 2, TEXT("METEORITE") }); }
}
