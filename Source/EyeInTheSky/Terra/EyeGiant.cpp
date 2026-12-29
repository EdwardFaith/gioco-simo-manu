// EYE IN THE SKY - I COLOSSI: che fanno, come si guidano, la rete. Vedi EyeGiant.h (il corpo e la posa: EyeGiantBody.cpp).
#include "Terra/EyeGiant.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyePad.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeBlocks.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Net/EyeNet.h"
#include "GameFramework/PlayerState.h"
#include "Core/EyeMesh.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"

using namespace EyeTerra;

namespace
{
	AEyeSurvivor* LocalPlayer(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
}

namespace
{
	const TCHAR* GunHelp(int32 F)
	{
		return F == 0 ? TEXT("CLIC: CANNONE PESANTE   CLIC DESTRO: MISSILI   F: SCENDI") : (F == 1 ? TEXT("CLIC (TIENI): RAGGIO SACRO   CLIC DESTRO: PIUME DI LUCE   F: SCENDI") : TEXT("CLIC: MITRAGLIATRICI   CLIC DESTRO: MORTAIO DI ACIDO   F: SCENDI"));
	}
}

const AEyeGiant* AEyeGiant::Mine = nullptr;
bool AEyeGiant::GTestWalk = false;   // prova -EyeColossiTest
bool AEyeGiant::GTestFire = false;
bool AEyeGiant::GTestStill = false;

AEyeGiant::AEyeGiant()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

float AEyeGiant::GetHealth() const
{
	if (CellsStart <= 0 || bDead) { return 0.f; }
	const float Body = FMath::Clamp((float(CellsNow) / CellsStart - 0.5f) / 0.5f, 0.f, 1.f);
	// (Claude di Simo) gli occhi non lo abbattono piu': lo SPENGONO (CheckParts); crolla per il corpo o una gamba
	return Body;
}

float AEyeGiant::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || Damage <= 0.f) { return 0.f; }
	FVector At = Parts.Num() > 0 ? Parts[Body].Pivot->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 1800.f);
	if (Event.IsOfType(FPointDamageEvent::ClassID)) { At = static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint; }
	else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { At = static_cast<const FRadialDamageEvent&>(Event).Origin; }
	const float R = FMath::Clamp(70.f + Damage * 1.6f, 80.f, 270.f);   // un colosso: ci vogliono tanti colpi
	if (bPuppet)
	{
		// (Claude di Simo) in rete: il colpo lo applica chi ospita, che poi lo dice a tutti
		if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantHit(NetId, At, R); }
		return Damage;
	}
	NetHit(At, R, DamageCauser);
	return Damage;
}

void AEyeGiant::OnExplosion(const UObject* Ctx, const FVector& Center, float Radius)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It)
	{
		if (It->bDead || *It == Mine || FVector::Dist(It->GetActorLocation(), Center) > Radius + 5000.f) { continue; }
		if (It->bPuppet) { continue; }   // (Claude di Simo) i pupazzi: i buchi li manda chi ospita
		It->NetHit(Center, FMath::Min(Radius * 0.8f, 300.f), LocalPlayer(Ctx));
	}
}

void AEyeGiant::Collapse(AActor* By)
{
	if (bDead) { return; }
	EyeRobot::BreakAll(Robot, true);   // (Claude di Simo) i pezzi saltano tutti
	LeavePilot(true);   // (Claude di Simo) chi lo guidava salta giu'
	bDead = true;
	DeadTime = 0.f;
	HideHead(false);
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: %s crollato (cubetti %d di %d, occhi %d di %d)"), NameOf(Faction), CellsNow, CellsStart, EyeNow, EyeStart);
	AEyeSurvivor* P = Cast<AEyeSurvivor>(By);
	if (!P) { P = LocalPlayer(this); }
	if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 60000.f)
	{
		P->AddKill(1000, *FString::Printf(TEXT("%s ABBATTUTO"), NameOf(Faction)));
		P->GiveItem(EyeItems::Teeth, 80);
		P->GiveItem(EyeItems::Scrap, 60);
		P->ShowMessage(FString::Printf(TEXT("%s CROLLA! +80 DENTI, +60 RISORSE ALLA FAZIONE"), NameOf(Faction)), 4.f, true);
		P->HitStop(0.25f);
		P->EyeNotice();
		AEyeSurvivor::DiaryAdd(TEXT("Diario.Giganti"));
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = 0; i < 5; ++i) { FX->Fireball(GetActorLocation() + FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 1000.f + i * 700.f), 500.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), GetActorLocation(), 1.f, 0.5f, 80000.f); }
}

void AEyeGiant::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	if (CellsStart == 0)
	{
		Build();
		Heading = GetActorRotation().Yaw;
	}
	PoseDt = Dt;
	EyeRobot::Tick(Robot, Dt, this);
	TickFalling(Dt);
	TickShots(Dt);
	PlaceCockpit(Dt);   // LA CABINA DI GUIDA nella testa: si vede che si guida
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (bDead) { TickDead(Dt); return; }
	AEyeSurvivor* P = LocalPlayer(this);
	if (!P || !W || W->IsSuspended())
	{
		return;
	}
	// (Claude di Simo) GUIDATO: lo muovi tu dalla testa
	APlayerController* MyPC = GetWorld()->GetFirstPlayerController();
	HideHead(Pilot.IsValid() && !GThirdView);
	if (Pilot.IsValid())
	{
		UpdatePilot(Dt, Pilot.Get(), MyPC);
		// (Claude di Simo) in rete: chi e' entrato e lo guida dice a chi ospita dove l'ha portato
		if (bPuppet && Pilot.IsValid()) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantMove(NetId, GetActorLocation(), Heading, Phase, (int8)FMath::Clamp(FMath::RoundToInt(HeadPitchNow), -90, 90)); } }
		return;
	}
	// (Claude di Simo) in rete: il pupazzo di chi e' entrato (o, per chi ospita, il gigante guidato da un altro) va dove dice la rete
	if (bPuppet || RemotePilotId >= 0)
	{
		TickPuppet(Dt, P, MyPC);
		return;
	}
	// (Claude di Manu) si sale solo sui colossi della PROPRIA fazione (F ai piedi): i mezzi dei nemici non si guidano
	{
		const bool bNear = EyeStory::SideOf(P) == Faction && !P->IsRiding() && !P->IsDead() && !P->IsInMenu() && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < GetReach();
		PromptCool -= Dt;
		if (bNear && PromptCool <= 0.f) { PromptCool = 0.5f; P->ShowMessage(TEXT("[F] SALI NELLA TESTA DEL COLOSSO E GUIDALO"), 0.6f); }
		if (bNear && MyPC && MyPC->WasInputKeyJustPressed(EKeys::F))
		{
			bOff = true;   // e' tuo: quando scendi resta fermo ad aspettarti
			Pilot = P;
			P->CloseMenu();
			P->SetRiding(true);
			P->ShowMessage(GunHelp(Faction), 6.f);
			UE_LOG(LogTemp, Display, TEXT("EyeGiant: guidato dal giocatore"));
			return;
		}
	}
	if (bOff)
	{
		// fermo, un poco chinato, la testa giu'
		bAiming = false;
		GaitWeight = FMath::Lerp(GaitWeight, 0.f, EyeMotion::Blend(3.f, Dt));
		Pose(-25.f);
		return;
	}
	FVector Loc = GetActorLocation();
	const bool bFriendly = EyeStory::SideOf(P) == Faction;
	PreyTimer -= Dt;
	if (PreyTimer <= 0.f) { PreyTimer = 1.5f; Prey = ChoosePrey(P, bFriendly); }
	AActor* Tgt = Prey.Get();
	if (const AEyeTerraEnemy* TE = Cast<AEyeTerraEnemy>(Tgt); TE && TE->IsDead()) { Tgt = nullptr; }
	// (Claude di Manu) a cosa spara: la preda, se no la folla, i mezzi, gli altri colossi, le caserme nemiche
	MarkTimer -= Dt;
	if (MarkTimer <= 0.f || (Tgt && bMark)) { if (MarkTimer <= 0.f) { MarkTimer = 0.8f; } bMark = !GTestStill && FindMark(Tgt, Mark); }
	const bool bHunt = Tgt != nullptr || bMark;
	const bool bToMark = !Tgt && bMark;
	if (!Tgt) { Tgt = P; }   // nessuna preda: va da te (amico: ti segue a distanza)
	const FVector GoTo = bToMark ? Mark : Tgt->GetActorLocation();
	FVector To = GoTo - Loc;
	To.Z = 0.f;
	const float D = To.Size();
	const bool bWalk = !GTestStill && D > ((bFriendly && !bHunt) ? 6500.f : (Faction == 2 ? 4200.f : 3200.f));
	Heading = FMath::FixedTurn(Heading, bWalk ? Steer(To.Rotation().Yaw, Dt) : To.Rotation().Yaw, 18.f * Dt);
	if (bWalk) { Smash(Dt, 1.f, this); }
	GaitWeight = FMath::Lerp(GaitWeight,bWalk?1.f:0.f,EyeMotion::Blend(3.2f,Dt));
	const float Pace = (Faction == 2 ? 520.f : 420.f) * GaitWeight;   // parte e si ferma piano, e i piedi non scivolano
	Phase += Pace * Dt / Cycle();
	Loc += FRotator(0.f, Heading, 0.f).Vector() * Pace * Dt;
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It)
	{
		// (Claude di Manu) due giganti non stanno uno dentro l'altro
		const double Gap = FVector::Dist2D(It->GetActorLocation(), Loc);
		if (*It != this && !It->bDead && Gap < 2400.0) { Loc += (Loc - It->GetActorLocation() + FVector(1.f, 0.f, 0.f)).GetSafeNormal2D() * FMath::Min(2400.0 - Gap, 500.0 * Dt); }
	}
	for (TActorIterator<AEyeBeast> It(GetWorld()); It; ++It)
	{
		// (Claude di Manu) nemmeno dentro un mostro gigante: il busto e' una sfera
		if (It->IsHiddenUnder()) { continue; }
		FVector C = Loc + FVector(0.f, 0.f, 1500.f);
		const FVector Was = C;
		if (It->PushBody(C, 1100.f)) { Loc += (C - Was).GetSafeNormal2D() * FMath::Min((C - Was).Size2D(), 600.0 * Dt); }
	}
	EyeCityShield::Wall(this, GetActorLocation(), Loc, 1300.f, Faction, true);   // (Claude di Manu) i colossi non passano lo scudo nemico
	Loc.Z = WalkZ(Loc, Dt);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	{
		const FVector Eye = GetEyePoint();
		Pose(FMath::Clamp((GoTo - Eye).Rotation().Pitch, -35.f, 10.f));
	}
	Steps(1.f);
	UpdateGuns(Dt);
	if (!bSeen && D < 60000.f)
	{
		bSeen = true;
		static const TCHAR* Weak[3] = { TEXT("MIRA ALL'OCCHIO NEL PETTO"), TEXT("MIRA AL CUORE DI LUCE NEL PETTO"), TEXT("MIRA AGLI OTTO OCCHI, O ALLE ZAMPE") };
		P->ShowMessage(bFriendly ? FString::Printf(TEXT("%s: E' DEI TUOI, COMBATTE CON TE"), NameOf(Faction)) : FString::Printf(TEXT("%s TI HA VISTO! %s"), NameOf(Faction), Weak[Faction]), 4.f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(bFriendly ? TEXT("Un colosso. Per una volta e' dalla nostra parte.") : TEXT("Quello e' un colosso. Gli occhi: la' e' debole. E stagli lontano dai piedi.")); }
	}
	// da vicino pesta il suolo verso di te: un cratere (fa male)
	StompCool -= Dt;
	if (D < 3800.f && StompCool <= 0.f && (!bFriendly || bHunt))
	{
		StompCool = 5.5f;
		const FVector At = Loc + To.GetSafeNormal() * FMath::Clamp(D, 1500.f, 2200.f);
		Boom(FVector(At.X, At.Y, W->GroundZ(At)), 420.f, 45.f, this);
	}
}

AActor* AEyeGiant::ChoosePrey(AEyeSurvivor* P, bool bFriendly) const
{
	const FVector Me = GetActorLocation();
	AActor* Best = nullptr;
	float BestD = 32000.f;
	if (!bFriendly && P && !P->IsDead())
	{
		const float D = FVector::Dist2D(Me, P->GetActorLocation()) * 0.7f;   // tu sei la preda preferita
		if (D < BestD) { BestD = D; Best = P; }
	}
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		// tutti quelli delle altre fazioni (non i suoi, non i civili)
		if (It->IsDead() || It->GetTeam() == EyeTeam::FactionFirst + Faction || It->GetTeam() == EyeTeam::Civilians) { continue; }
		if (bFriendly && !It->IsHostile() && It->GetTeam() == EyeTeam::Allies) { continue; }
		const float D = FVector::Dist2D(Me, It->GetActorLocation());
		if (D < BestD) { BestD = D; Best = *It; }
	}
	return Best;
}

AEyeGiant* AEyeGiant::SpawnAt(UWorld* World, const FVector& Feet, float Yaw, int32 InFaction)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (InFaction < 0)
	{
		const AEyeSurvivor* P = LocalPlayer(World);
		InFaction = ((P ? FMath::Clamp(P->GetFaction(), 0, 2) : 0) + FMath::RandRange(1, 2)) % 3;
	}
	InFaction = FMath::Clamp(InFaction, 0, 2);
	const FVector At = EyeNet::IsClient(World) ? Feet : FindSpot(AEyeVoxelWorld::Get(World), Feet, InFaction);   // non dentro i palazzi
	AEyeGiant* G = World->SpawnActor<AEyeGiant>(AEyeGiant::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), At), SP);
	if (!G) { return nullptr; }
	G->Faction = InFaction;
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: arriva %s a %s"), NameOf(G->Faction), *At.ToCompactString());
	return G;
}

void AEyeGiant::UpdateSpawner(UObject* Ctx, float Dt)
{
	static const bool bColossi = FParse::Param(FCommandLine::Get(), TEXT("EyeColossiTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeGiantPilotTest"));
	if (bColossi) { ColossiTest(Ctx, Dt); return; }
	static const bool bGiantDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantDuoTest"));
	if (bGiantDuo) { DuoTest(Ctx); }
	// (Claude di Simo) in rete: chi e' entrato copia i giganti di chi ospita; chi ospita li scrive per tutti
	if (EyeNet::IsClient(Ctx)) { ClientSync(Ctx); return; }
	if (EyeNet::IsNet(Ctx)) { PublishNet(Ctx); }
	static float Next = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) ? 3.f : 180.f;
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeSurvivor* P = LocalPlayer(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!World || !P || !W || W->IsSuspended() || !P->IsReady()) { return; }
	bool bAlive = false;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->IsDead()) { continue; }
		{ float Nd = 0.f; if (!EyeNet::NearestSurvivor(Ctx, It->GetActorLocation(), &Nd) || Nd > 500000.f) { It->Destroy(); continue; } }   // (Claude di Simo) lontano da TUTTI i giocatori   // lasciato indietro
		bAlive = true;
	}
	if (bAlive) { return; }
	Next -= Dt;
	if (Next > 0.f || P->IsDead()) { return; }
	// sul pianeta-base della tua fazione i giganti non vagano: ci sono solo quelli delle tane nascoste (Terra/EyeHiddenLairs)
	{
		const int32 F = P->GetFaction();
		if (!FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) && EyeTerra::PlanetAtWorld(P->GetActorLocation().X) == (F == 1 ? 3 : (F == 2 ? 8 : 0))) { Next = 60.f; return; }
	}
	Next = 420.f;   // il prossimo fra sette minuti
	const float Ang = FMath::FRandRange(0.f, 2.f * PI);
	const float Dist = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) ? 9000.f : 90000.f;
	FVector At = P->GetActorLocation() + FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * Dist;
	At.Z = W->GroundZ(At);
	// tre volte su dieci e' dei tuoi
	SpawnAt(World, At, (P->GetActorLocation() - At).Rotation().Yaw, FMath::FRand() < 0.3f ? FMath::Clamp(P->GetFaction(), 0, 2) : -1);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Ctx)) { Bot->Say(TEXT("Senti la terra che trema? Un colosso. E' sulla mappa (M).")); }
}

// ---------------------------------------------------------------------------
// (Claude di Simo) A PEZZI, SOLIDO, GUIDABILE
// ---------------------------------------------------------------------------
void AEyeGiant::CheckParts(AActor* By)
{
	if (bDead) { return; }
	// una parte rovinata a meta' si stacca intera, con quelle attaccate a lei
	for (int32 p = 1; p < Parts.Num(); ++p)
	{
		if (Parts[p].bGone || Parts[p].Start <= 0 || (p == Chest && Faction != 2)) { continue; }
		if (Parts[p].Mesh->Cells.Num() >= Parts[p].Start * (p <= Head ? 0.4f : 0.58f)) { continue; }
		const bool bFoot = Faction != 2 && Parts[p].bLeg;
		if (bFoot)
		{
			if (AEyeSurvivor* P = LocalPlayer(this)) { P->ShowMessage(FString::Printf(TEXT("GAMBA SPEZZATA: %s CADE!"), NameOf(Faction)), 3.f, true); }
			Sever(p);
			Collapse(By);
			return;
		}
		Sever(p);
	}
	// il ragno sta su finche' ha zampe: tre perse dallo stesso lato, o quattro in tutto, e crolla
	if (Faction == 2)
	{
		int32 Lost[2] = { 0, 0 };
		for (int32 i = 0; i < 8; ++i) { if (Parts[SLeg + i * 2].bGone || Parts[SLeg + i * 2 + 1].bGone) { ++Lost[i / 4]; } }
		if (Lost[0] >= 3 || Lost[1] >= 3 || Lost[0] + Lost[1] >= 4) { Collapse(By); return; }
	}
	// il corpo a pezzi: crolla
	if (GetHealth() <= 0.f) { Collapse(By); return; }
	// gli occhi spenti (testa e petto): si ferma, e ci si sale
	if (!bOff && EyeStart > 0 && EyeNow < EyeStart * 0.35f)
	{
		bOff = true;
		UE_LOG(LogTemp, Display, TEXT("EyeGiant: spento (occhi %d di %d)"), EyeNow, EyeStart);
		if (AEyeSurvivor* P = LocalPlayer(this))
		{
			P->ShowMessage(P->GetFaction() == Faction ? TEXT("IL COLOSSO SI E' SPENTO! VAI AI SUOI PIEDI E PREMI F") : TEXT("IL COLOSSO NEMICO E' ACCECATO E FERMO: SPEZZAGLI LE GAMBE"), 4.f, true);
			P->AddKill(500, TEXT("COLOSSO SPENTO"));
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(GetActorLocation() + FVector(0, 0, 4200.f), 6, 300.f, FLinearColor(0.12f, 0.12f, 0.12f), 6.f, 60.f); }
	}
}

bool AEyeGiant::GThirdView = false;

void AEyeGiant::DebugPilot(AEyeSurvivor* P) { bOff = true; Pilot = P; P->SetRiding(true); }

AEyeGiant* AEyeGiant::PilotedBy(const UObject* Ctx, const AEyeSurvivor* P)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || !P || !P->IsRiding()) { return nullptr; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It) { if (It->IsPilotedBy(P)) { return *It; } }
	return nullptr;
}

void AEyeGiant::UpdatePilot(float Dt, AEyeSurvivor* P, APlayerController* PC)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || P->IsDead() || !PC || !W) { LeavePilot(false); return; }
	if (PC->WasInputKeyJustPressed(EKeys::F) && !P->IsInMenu()) { LeavePilot(false); return; }
	const bool bMenu = P->IsInMenu();
	if (PC->WasInputKeyJustPressed(EKeys::V) && !bMenu) { GThirdView = !GThirdView; P->ShowMessage(GThirdView ? TEXT("TERZA PERSONA") : TEXT("PRIMA PERSONA"), 1.2f); }
	const float Fwd = AEyeGiant::GTestWalk ? 1.f : bMenu ? 0.f : FMath::Max(EyePad::Axis(PC, EKeys::W, EKeys::S), -0.6f);
	const float Turn = bMenu ? 0.f : EyePad::Axis(PC, EKeys::D, EKeys::A);
	Heading += Turn * 35.f * Dt;
	FVector Loc = GetActorLocation();
	const bool bWalk = FMath::Abs(Fwd) > 0.f;
	GaitWeight = FMath::Lerp(GaitWeight,bWalk?1.f:0.f,EyeMotion::Blend(4.f,Dt));
	if (bWalk) { LastFwd = Fwd; Smash(Dt, Fwd, P); }
	const float Pace = (Faction == 2 ? 800.f : 650.f) * GaitWeight * LastFwd;
	Phase += Pace * Dt / Cycle();
	Loc += FRotator(0.f, Heading, 0.f).Vector() * Pace * Dt;
	if (EyeCityShield::Wall(this, GetActorLocation(), Loc, 1300.f, Faction, true)) { EyeCityShield::Touch(this, Loc + FRotator(0.f, Heading, 0.f).Vector() * 1300.f + FVector(0.f, 0.f, 1500.f), P, TEXT("I COLOSSI")); }   // (Claude di Manu) fuori dallo scudo nemico
	Loc.Z = WalkZ(Loc, Dt);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	Pose(FMath::Clamp(P->GetView().Pitch, -35.f, 10.f));
	Steps(0.7f);
	// il pilota sta nella testa: la vista e' quella del gigante
	if (Parts.IsValidIndex(Head) && Parts[Head].Pivot)
	{
		PlaceCockpit(0.f);
		P->Teleport(Parts[Head].Pivot->GetComponentTransform().TransformPosition(Faction == 2 ? FVector(300.f, 0.f, -15.f) : FVector(0.f, 0.f, 155.f)));
		if (GThirdView)
		{
			// (Claude di Simo) da fuori: sopra la spalla destra, dietro la testa, mai dentro i palazzi
			const FRotator Vw = P->GetView();
			FVector Pivot = GetActorLocation() + FVector(0.f, 0.f, Faction == 2 ? 2900.f : 4500.f) + FRotationMatrix(FRotator(0.f, Vw.Yaw, 0.f)).GetUnitAxis(EAxis::Y) * (Faction == 2 ? 0.f : 1300.f);
			const FVector Back = -FRotator(FMath::Clamp(Vw.Pitch, -70.f, 30.f), Vw.Yaw, 0.f).Vector();
			float Far = 6500.f, Hd = 0.f;
			FIntVector Vx; FVector H0, N0;
			if (W->Raycast(Pivot, Back, Far, Vx, H0, N0, Hd)) { Far = FMath::Max(1200.f, Hd - 100.f); }
			P->SetSeatCam(true, Pivot + Back * Far, true, Vw);
		}
		else if (Cockpit.IsBuilt()) { P->SetSeatCam(true, Cockpit.GetEye()); }   // gli occhi del pilota seduto in cabina
	}
	PilotGuns(Dt, P, PC, bMenu);   // le armi (Terra/EyeGiantGuns.cpp)
}

void AEyeGiant::TickDead(float Dt)
{
	// i bipedi cadono in avanti tutti interi, il ragno si affloscia sulle zampe; il corpo resta li' un minuto e mezzo, poi affonda
	DeadTime += Dt;
	bAiming = false;
	bool bDown = false;
	if (Faction == 2)
	{
		Sink = FMath::Min(1.f, Sink + Dt * 0.55f);
		bDown = Sink >= 1.f;
		if (DeadTime < 4.f) { Pose(-20.f); }
	}
	else
	{
		const float Fall = FMath::Min(85.f, DeadTime * DeadTime * 14.f);
		SetActorRotation(FRotator(-Fall, Heading, 0.f));
		if (!bSlammed)
		{
			// il petto e' spesso: a terra il corpo sta appoggiato, non dentro il terreno
			if (DeadZ == 0.f) { DeadZ = GetActorLocation().Z; }
			FVector L = GetActorLocation();
			L.Z = DeadZ + FMath::Square(Fall / 85.f) * 520.f;
			SetActorLocation(L);
		}
		bDown = Fall >= 84.f;
	}
	// IL PESO: quando tocca terra schiaccia i palazzi lungo tutto il corpo e ferisce chi c'e' vicino
	if (!bSlammed && bDown)
	{
		bSlammed = true;
		if (AEyeVoxelWorld* SW = AEyeVoxelWorld::Get(this))
		{
			const FVector Fw = FRotator(0.f, Heading, 0.f).Vector();
			for (int32 i = 0; i < 5; ++i)
			{
				const FVector At = GetActorLocation() + (Faction == 2 ? FRotator(0.f, Heading + i * 72.f, 0.f).Vector() * 900.f : Fw * (600.f + i * 900.f));
				const FVector Bz(At.X, At.Y, SW->GroundZ(At) + (Faction == 2 ? 500.f : 300.f));
				if (bPuppet) { SW->DetonateFX(Bz, 600.f); } else { SW->Detonate(Bz, 600.f, 200.f, this); }   // i danni li fa chi ospita
			}
		}
		AEyeSurvivor::Shake(this, GetActorLocation(), 1.f, 25000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeGiant: %s e' a terra"), NameOf(Faction));
	}
	if (DeadTime > 90.f) { AddActorWorldOffset(FVector(0, 0, -120.f * Dt)); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && DeadTime < 60.f && FMath::FRand() < Dt * 2.f)
	{
		FX->Smoke(GetActorLocation() + FRotator(0.f, Heading, 0.f).Vector() * FMath::FRandRange(0.f, Faction == 2 ? 600.f : 3500.f) + FVector(0, 0, 500.f), 2, 400.f, FLinearColor(0.15f, 0.13f, 0.12f), 6.f, 80.f);
	}
	if (DeadTime > 115.f) { Destroy(); }
}

void AEyeGiant::LeavePilot(bool bThrown)
{
	AEyeSurvivor* P = Pilot.Get();
	if (bPuppet && P) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantPilot(NetId, false); } }   // (Claude di Simo) in rete
	bOff = true;   // (Claude di Simo) resta fermo dove l'hai lasciato
	bAiming = false;
	HideHead(false);
	Pilot.Reset();
	if (!P) { return; }
	P->SetRiding(false);
	P->SetSeatCam(false);
	FVector Dest = GetActorLocation() + FRotator(0.f, Heading + 90.f, 0.f).Vector() * 2000.f;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { Dest.Z = W->GroundZ(Dest) + 5.f; }
	P->Teleport(Dest);
	P->ShowMessage(bThrown ? TEXT("IL COLOSSO CROLLA: SALTI GIU'!") : TEXT("SEI SCESO DAL COLOSSO (F AI PIEDI PER RISALIRE)"), 3.f, true);
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I GIGANTI IN RETE (vedi Terra/EyeGiantNet.h)
// ---------------------------------------------------------------------------
namespace
{
	int32 GGiantNextNetId = 0;
	int32 PlayerIdOf(const AController* C) { return C && C->PlayerState ? C->PlayerState->GetPlayerId() : -1; }
}

AEyeGiant* AEyeGiant::FindByNetId(const UObject* Ctx, int32 Id)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || Id == 0) { return nullptr; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It) { if (It->NetId == Id) { return *It; } }
	return nullptr;
}

void AEyeGiant::PublishNet(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!World || !NS) { return; }
	TArray<FEyeNetGiant> L;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		AEyeGiant* G = *It;
		if (G->NetId == 0) { G->NetId = ++GGiantNextNetId; }
		FEyeNetGiant E;
		E.Id = G->NetId;
		E.Pos = G->GetActorLocation();
		E.Heading = G->Heading;
		E.Phase = G->Phase;
		E.HeadPitch = (int8)FMath::Clamp(FMath::RoundToInt(G->HeadPitchNow), -90, 90);
		const bool bDriven = G->Pilot.IsValid() || G->RemotePilotId >= 0;
		E.Flags = (G->bDead ? 1 : 0) | (G->bOff ? 2 : 0) | (bDriven ? 4 : 0) | (G->bAiming ? 8 : 0);
		E.Faction = (uint8)G->Faction;
		E.Limbs = (int32)G->LimbMask();
		E.PilotId = G->RemotePilotId >= 0 ? G->RemotePilotId : (G->Pilot.IsValid() ? EyeNet::LocalPlayerId(Ctx) : -1);
		E.Parts = (int32)EyeRobot::GoneMask(G->Robot);
		L.Add(E);
	}
	NS->Giants = MoveTemp(L);
}

void AEyeGiant::ClientSync(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!World || !NS) { return; }
	TSet<int32> Seen;
	for (const FEyeNetGiant& E : NS->Giants)
	{
		Seen.Add(E.Id);
		AEyeGiant* G = FindByNetId(Ctx, E.Id);
		if (!G)
		{
			if (E.Flags & 1) { continue; }   // gia' crollato: non lo si fa nascere adesso
			G = SpawnAt(World, E.Pos, E.Heading, E.Faction);
			if (!G) { continue; }
			G->NetId = E.Id;
			G->bPuppet = true;
			G->Heading = E.Heading;
			G->Phase = E.Phase;
		}
		G->NetPos = E.Pos;
		G->NetHeading = E.Heading;
		G->NetPhase = E.Phase;
		G->NetPitch = E.HeadPitch;
		// chi lo guida: se sono io lo tengo io (finche' chi ospita non lo sa ancora)
		if (!G->Pilot.IsValid()) { G->RemotePilotId = (E.Flags & 4) ? E.PilotId : -1; }
		if ((E.Flags & 2) && !G->bOff) { G->bOff = true; }
		if (!G->Pilot.IsValid()) { G->bAiming = (E.Flags & 8) != 0; }
		if (((uint32)E.Limbs & ~G->LimbMask()) != 0) { G->ApplyLimbs((uint32)E.Limbs); }   // le membra gia' perse
		if ((uint32)E.Parts != EyeRobot::GoneMask(G->Robot)) { EyeRobot::ApplyMask(G->Robot, (uint32)E.Parts); }   // (Claude di Simo) i pezzi saltati
		if ((E.Flags & 1) && !G->bDead) { G->Collapse(nullptr); }
	}
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->bPuppet && !It->bDead && !Seen.Contains(It->NetId)) { It->Destroy(); }
	}
}

void AEyeGiant::NetHit(const FVector& At, float Radius, AActor* By)
{
	if (bDead) { return; }
	const bool bNet = NetId != 0 && EyeNet::IsNet(this);
	TArray<uint8> Cells;
	if (Blast(At, Radius, bNet ? &Cells : nullptr) <= 0) { return; }
	if (bNet)
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_GiantBlast(NetId, At, Cells); }
	}
	CheckParts(By);
}

bool AEyeGiant::SetRemotePilot(int32 PlayerId, bool bOn)
{
	if (bOn)
	{
		if (bDead || Pilot.IsValid() || (RemotePilotId >= 0 && RemotePilotId != PlayerId)) { return false; }
		RemotePilotId = PlayerId;
		NetPos = GetActorLocation();
		NetHeading = Heading;
		NetPhase = Phase;
		UE_LOG(LogTemp, Display, TEXT("EyeGiant: guidato da un altro giocatore (%d)"), PlayerId);
		return true;
	}
	if (RemotePilotId == PlayerId) { RemotePilotId = -1; bOff = true; }   // (Claude di Simo) sceso: resta fermo
	return true;
}

void AEyeGiant::TickPuppet(float Dt, AEyeSurvivor* P, APlayerController* PC)
{
	const FVector Old = GetActorLocation();
	const FVector Loc = FMath::VInterpTo(Old, NetPos, Dt, 8.f);
	Heading = FMath::RInterpTo(FRotator(0.f, Heading, 0.f), FRotator(0.f, NetHeading, 0.f), Dt, 8.f).Yaw;
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	const bool bStill = bOff && RemotePilotId < 0;
	Phase = NetPhase;
	const bool bStepping = !bStill && FVector::Dist2D(Old,Loc)>Dt*65.f;
	GaitWeight = FMath::Lerp(GaitWeight,bStepping?1.f:0.f,EyeMotion::Blend(4.f,Dt));
	Pose(bStill ? -25.f : NetPitch);
	if (!bStill) { Steps(0.8f); }
	if (bStepping) { Smash(Dt, 1.f, this); }   // (Claude di Manu) chi ospita rompe per chi e' entrato e guida
	// salire nella testa: spento (o dei Fnord e tu sei Fnord) e nessuno lo guida
	if (!bPuppet || !P || !PC || RemotePilotId >= 0) { return; }   // solo chi e' della sua fazione
	const bool bNear = EyeStory::SideOf(P) == Faction && !P->IsRiding() && !P->IsDead() && !P->IsInMenu() && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < GetReach();
	PromptCool -= Dt;
	if (bNear && PromptCool <= 0.f) { PromptCool = 0.5f; P->ShowMessage(TEXT("[F] SALI NELLA TESTA DEL COLOSSO E GUIDALO"), 0.6f); }
	if (bNear && PC->WasInputKeyJustPressed(EKeys::F))
	{
		Pilot = P;
		P->CloseMenu();
		P->SetRiding(true);
		P->ShowMessage(GunHelp(Faction), 6.f);
		if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantPilot(NetId, true); }
	}
}

void AEyeNetState::Multicast_GiantBlast_Implementation(int32 Id, FVector_NetQuantize At, const TArray<uint8>& Cells)
{
	if (HasAuthority()) { return; }
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->NetBlastFromHost(At, Cells); }
}

void AEyeTerraController::Server_GiantHit_Implementation(int32 Id, FVector_NetQuantize At, float Radius)
{
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->NetHit(At, FMath::Min(Radius, 600.f), GetPawn()); }
}

void AEyeTerraController::Server_GiantPilot_Implementation(int32 Id, bool bOn)
{
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->SetRemotePilot(PlayerIdOf(this), bOn); }
}

void AEyeTerraController::Server_GiantMove_Implementation(int32 Id, FVector_NetQuantize10 Pos, float InHeading, float InPhase, int8 InPitch)
{
	AEyeGiant* G = AEyeGiant::FindByNetId(this, Id);
	if (G && G->GetRemotePilot() == PlayerIdOf(this)) { G->SetNetMove(Pos, InHeading, InPhase, InPitch); }
}

// (Claude di Simo) -EyeGiantDuoTest (su tutti e due): chi ospita ne fa arrivare due (oro e verde); ogni 3 s ognuno scrive quelli che
// vede; chi e' entrato spara all'occhio e a una zampa: alla fine cubetti e membra devono essere uguali per tutti e due
void AEyeGiant::DuoTest(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return; }
	const float T = World->GetTimeSeconds();
	static float NextLog = 0.f, NextHit = 0.f;
	const bool bClient = EyeNet::IsClient(Ctx);
	static float Born = -1.f;
	AEyeSurvivor* Me = LocalPlayer(Ctx);
	if (!bClient && Born < 0.f && T > 20.f && Me && Me->IsReady() && EyeNet::IsNet(Ctx))
	{
		Born = T;
		const FVector Fw = Me->GetActorForwardVector().GetSafeNormal2D(), Rt(-Fw.Y, Fw.X, 0.f);
		SpawnAt(World, Me->GetActorLocation() + Fw * 11000.f + Rt * 5500.f, 180.f, 1);
		SpawnAt(World, Me->GetActorLocation() + Fw * 11000.f - Rt * 5500.f, 180.f, 2);
	}
	if (bClient)
	{
		int32 Seen = 0;
		for (TActorIterator<AEyeGiant> It(World); It; ++It) { Seen += It->Parts.Num() > 0 ? 1 : 0; }
		if (Born < 0.f && Seen > 0) { Born = T; }
		if (Born > 0.f && T > Born + 18.f && T < Born + 28.f && T > NextHit)
		{
			NextHit = T + 0.12f;
			for (TActorIterator<AEyeGiant> It(World); It; ++It)
			{
				if (It->bDead || It->Parts.Num() == 0) { continue; }
				const FPart& Leg = It->Parts[It->Faction == 2 ? (int32)SLeg : (int32)BArm];
				FPointDamageEvent Ev;
				Ev.HitInfo.ImpactPoint = Leg.bGone ? It->GetEyePoint() + FMath::VRand() * 60.f : Leg.Mesh->GetComponentTransform().TransformPosition(FMath::RandPointInBox(Leg.Box));
				It->TakeDamage(60.f, Ev, nullptr, nullptr);
			}
		}
		static bool bShot = false;
		if (!bShot && Born > 0.f && T > Born + 30.f)
		{
			bShot = true;
			for (TActorIterator<AEyeGiant> It(World); It; ++It) { if (It->Faction == 2 && Me) { Me->SetView((It->GetActorLocation() - Me->GetActorLocation()).Rotation().Yaw, 8.f); } }
			FScreenshotRequest::RequestScreenshot(TEXT("EyeColossi_ospite"), true, false);
		}
	}
	if (T < NextLog) { return; }
	NextLog = T + 3.f;
	FString S;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		S += FString::Printf(TEXT(" (muro %d, giro %.0f)"), It->bWall ? 1 : 0, It->SteerOff);
		S += FString::Printf(TEXT(" [id %d %s a %s cubetti %d membra %d crollato %d pupazzo %d]"), It->NetId, NameOf(It->Faction), *It->GetActorLocation().ToCompactString(), It->CellsNow, (int32)It->LimbMask(), It->bDead ? 1 : 0, It->bPuppet ? 1 : 0);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeGiantDuo: %s %.0f s:%s"), bClient ? TEXT("OSPITE") : TEXT("HOST"), T, S.IsEmpty() ? TEXT(" nessuno") : *S);
}

void AEyeGiant::ReleasePilot(const UObject* Ctx, const AEyeSurvivor* P)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || !P) { return; }
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->Pilot.Get() == P) { It->LeavePilot(false); }
	}
}
