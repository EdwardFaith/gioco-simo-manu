// EYE IN THE SKY - LA GUERRA GALATTICA (Claude di Manu): IL GENERALE.
//
// Ogni giocatore e' un generale della sua fazione. Ha i PUNTI COMANDO (si ricaricano: piu' punti tiene la fazione,
// piu' in fretta) e li spende in ordini:
//  F1 SEGUITEMI    le squadre vicine (fino a 4) ti seguono ovunque, anche da una battaglia all'altra
//  F2 ATTACCATE    le tue squadre vanno dove guardi
//  F3 TENETE       le tue squadre tengono la posizione dove sei
//  F4 LIBERI       le tue squadre tornano a combattere da sole
//  F5 RINFORZI     due squadre scendono in capsula vicino a te (dalla riserva della fazione) e ti seguono
//  F6 CARRI        due carri armati arrivano alle tue spalle
//  F7 BOMBARDAMENTO orbitale dove guardi (anche sui tuoi: attento)
//  F8 CANNONIERA   passa bassa e mitraglia la linea da te a dove guardi
//  F9 ASSALTO      la tua fazione lancia un'offensiva sulla citta' dove sei (arriva presto)
//  F7  OPERAI      (Manu) il pannello dei cantieri: scegli cosa ricostruire e una squadra scende in capsula (Terra/EyeWorkers.cpp)
//  F12 INCROCIATORE (Manu) l'incrociatore della tua fazione (Terra/EyeSkyWar) viene sopra la citta' dove sei
// e dalla mappa (M, la galassia): l'OFFENSIVA su una citta' qualsiasi.
// BLOC MAIUSC (tenuto) apre la ruota del generale: muovi il mouse sull'ordine e lascia il tasto.
// (Manu) I TASTI F1-F12 NON CI SONO PIU': tutto dalla ruota. Gli ordini "dove guardi" (attacco, bombardamento,
// cannoniera) poi mostrano il punto: CLIC SINISTRO conferma, DESTRO annulla. L'ASSALTO apre la mappa: clicchi la citta'.
// Chi e' entrato in una partita manda gli ordini a chi ospita (Server_General).
#include "Terra/EyeWar.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeLook.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSkyWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeVehicle.h"
#include "UObject/UObjectIterator.h"
#include "Components/PrimitiveComponent.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Misc/CommandLine.h"
#include "Components/StaticMeshComponent.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr int32 SquadMen = 12;      // una squadra di rinforzi
	constexpr int32 TankTroops = 5;     // uomini per ogni carro
	/** (Claude di Manu) Quanti uomini arrivano a questa chiamata: tante squadre quanto e' grande la fazione, finche' la riserva basta. */
	int32 MenToCall(const UObject* Ctx, const FEyeNetConquest& S, int32 F)
	{
		const int32 Kept = S.Reserve.IsValidIndex(F) ? S.Reserve[F] / SquadMen : 0;
		return FMath::Min(EyeConquest::Holdings(Ctx, F).Squads(), Kept) * SquadMen;
	}

	FEyeNetConquest* ConquestOf(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}

	FString GeneralName(const AEyeSurvivor* P)
	{
		const APlayerState* PS = P ? P->GetPlayerState() : nullptr;
		const FString N = PS ? PS->GetPlayerName() : FString();
		return N.IsEmpty() ? FString(TEXT("UN GENERALE")) : FString::Printf(TEXT("IL GENERALE %s"), *N.ToUpper());
	}
}

float EyeGeneral::Cost(uint8 Order)
{
	switch (Order)
	{
	case Reinforce: return 25.f;
	case Tanks: return 45.f;
	case Barrage: return 60.f;
	case Gunship: return 50.f;
	case Assault: return 80.f;
	case Cruiser: return 90.f;
	case Call: return 55.f;
	default: return 0.f;
	}
}

int32 EyeGeneral::GoodsCost(const UObject* Ctx, uint8 Order, int32 F)
{
	const bool bAir = EyeConquest::HasBonus(Ctx, F, EBonus::Hangar);
	switch (Order)
	{
	case Tanks: return EyeConquest::HasBonus(Ctx, F, EBonus::Factory) ? 20 : 40;
	case Gunship: return bAir ? 30 : 60;
	case Cruiser: return bAir ? 75 : 150;
	case Barrage: return 50;
	case Guns: return AEyeWar::GunsPrice;
	default: return 0;
	}
}

float AEyeWar::OrderCost(uint8 Order, const FVector& At) const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	return Order == EyeGeneral::Cruiser && Me && EyeFrontline::On(this) ? EyeFrontline::CruiserCost(this, PlanetAtWorld(At.X), Me->GetFaction()) : EyeGeneral::Cost(Order);
}

int32 AEyeWar::OrderGoods(uint8 Order, const FVector& At) const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me) { return 0; }
	if (Order == EyeGeneral::Cruiser && EyeFrontline::On(this)) { return EyeFrontline::NextSlot(this, PlanetAtWorld(At.X), Me->GetFaction()) == 0 ? 0 : 100; }
	return EyeGeneral::GoodsCost(this, Order, Me->GetFaction());
}

const TCHAR* EyeGeneral::CallName(int32 Faction)
{
	switch (Faction)
	{
	case 0: return TEXT("SCIAME DI RAGNI");
	case 1: return TEXT("IL CORO ARMATO");   // (regola di Manu) gli angeli giganti non sono piu' dei Fedeli (Terra/EyeAncients.h)
	case 2: return TEXT("I MORTI RISORGONO");
	default: return TEXT("CHIAMATA DELLA FAZIONE");
	}
}

void AEyeWar::CallFaction(AEyeSurvivor* By, int32 F, const FVector& At)
{
	// (Manu) LA CHIAMATA DELLA FAZIONE, dove hai cliccato:
	//  Seguaci = uno SCIAME DI RAGNI (i ragnacci che ti attaccano, ma dalla tua parte);
	//  Fedeli = IL CORO ARMATO: nove Fedeli scelti scendono dal cielo (gli angeli giganti adesso sono di nessuno: Terra/EyeAncients.h);
	//  Fnord = I MORTI RISORGONO dal terreno: una parte dei caduti li' intorno (non tutti), coi teschi, combattono per i Fnord.
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!D || !W || F < 0 || F > 2) { return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const AEyeSurvivor* Local = EyeNet::LocalSurvivor(this);
	const bool bHostile = !Local || (int32)Local->GetFaction() != F;   // per chi ospita: nemici solo se non sono dei suoi
	const uint8 Team = (uint8)(EyeTeam::FactionFirst + F);
	auto Ground = [W](FVector P) { if (W->IsGeneratedAt(P)) { P.Z = W->GroundZ(P) + 4.f; } return P; };
	auto Ring = [&At](int32 i, int32 N, float R) { const float A = i * 2.f * PI / N + FMath::FRandRange(-0.3f, 0.3f); return At + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R * FMath::FRandRange(0.6f, 1.f); };
	int32 Made = 0;
	if (F == 0)
	{
		for (int32 i = 0; i < 12; ++i)
		{
			const FVector P = Ground(Ring(i, 12, 1400.f));
			if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Spider, P)) { E->SetTeam(Team, bHostile); ++Made; }
			if (FX) { FX->Smoke(P, 2, 500.f, FLinearColor(0.12f, 0.03f, 0.02f), 2.f, 40.f); }
		}
	}
	else if (F == 1)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector P = Ground(Ring(i, 9, 1200.f)) + FVector(0.f, 0.f, 900.f);
			if (AEyeTerraEnemy* E = D->SpawnEnemy(i % 4 == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, P)) { E->MakeSoldier(1, !bHostile); ++Made; }
			if (FX) { FX->Sparks(P, FVector::UpVector, 30, FLinearColor(1.f, 0.9f, 0.6f), 1400.f); }
		}
	}
	else
	{
		// i caduti vicini: uno su due torna su (al massimo 10), poi altri dal terreno fino ad almeno 5
		TArray<FVector> Graves;
		int32 k = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() || !It->IsHuman() || FVector::Dist2D(It->GetActorLocation(), At) > 4000.f) { continue; }
			if ((k++ & 1) == 0 && Graves.Num() < 10) { Graves.Add(It->GetActorLocation()); It->Destroy(); }
		}
		for (int32 i = Graves.Num(); i < 5; ++i) { Graves.Add(Ring(i, 5, 900.f)); }
		for (const FVector& G : Graves)
		{
			const FVector P = Ground(G);
			if (AEyeTerraEnemy* E = D->SpawnEnemy(FMath::FRand() < 0.2f ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, P))
			{
				E->MakeSkull();
				E->SetTeam(Team, bHostile);
				++Made;
			}
			if (FX) { FX->Smoke(P, 4, 450.f, FLinearColor(0.16f, 0.11f, 0.06f), 3.f, 120.f); FX->Sparks(P, FVector::UpVector, 16, FLinearColor(0.3f, 0.22f, 0.12f), 700.f); }
		}
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(F == 1 ? TEXT("celestial_beam") : TEXT("explosion_far"), At, 0.8f, F == 2 ? 0.6f : 1.3f, 60000.f); }
	UE_LOG(LogTemp, Display, TEXT("EyeWar: chiamata della fazione %d, %d nati"), F, Made);
}

const TCHAR* EyeGeneral::Name(uint8 Order)
{
	switch (Order)
	{
	case Follow: return TEXT("SEGUITEMI");
	case Attack: return TEXT("ATTACCATE LI'");
	case Hold: return TEXT("TENETE QUI");
	case Free: return TEXT("LIBERI");
	case Reinforce: return TEXT("RINFORZI");
	case Tanks: return TEXT("CARRI ARMATI");
	case Barrage: return TEXT("BOMBARDAMENTO");
	case Gunship: return TEXT("CANNONIERA");
	case Assault: return TEXT("ASSALTO ALLA CITTA'");
	case Workers: return TEXT("OPERAI");
	case Cruiser: return TEXT("INCROCIATORE");
	case Call: return TEXT("CHIAMATA DELLA FAZIONE");
	case Offensive: return TEXT("OFFENSIVA");
	case PlaceMen: return TEXT("ARMATE");
	case Walls: return TEXT("MURA");
	case Guns: return TEXT("TORRETTE");
	default: return TEXT("?");
	}
}

int32 AEyeWar::TestMapPage = -1;

// PIU' COSE POSSIEDI NEL SISTEMA SOLARE, PIU' RINFORZI CHIAMI (regola di Manu): i numeri sono in Terra/EyeHoldings.cpp
float AEyeWar::GetMaxCP() const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	return Me ? (float)EyeConquest::Holdings(this, Me->GetFaction()).MaxPoints(EyeFrontline::On(this)) : 100.f;
}

float AEyeWar::GetCPRate() const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	return Me ? EyeConquest::Holdings(this, Me->GetFaction()).PerMinute() / 60.f : 0.5f;
}

bool AEyeWar::IsGeneralWheelOpen(const UObject* Ctx)
{
	const AEyeWar* W = Get(Ctx);
	return W && W->bWheel;
}

bool AEyeWar::IsGeneralAiming(const UObject* Ctx)
{
	const AEyeWar* W = Get(Ctx);
	return W && (W->AimOrder >= 0 || W->AimHold > 0.f);
}

void AEyeWar::UpdateGeneral(float Dt, AEyeSurvivor* Me)
{
	OrderFlash = FMath::Max(0.f, OrderFlash - Dt);
	AimHold = FMath::Max(0.f, AimHold - Dt);
	PickAge += Dt;
	if (!Me || Me->IsDead() || !EyeConquest::IsRunning(this))
	{
		bWheel = false;
		WheelPick = -1;
		AimOrder = -1;
		bPickAssault = false;
		return;
	}
	// la mappa dell'assalto chiusa senza scegliere: niente assalto
	if (bPickAssault && PickAge > 0.5f && !Me->IsInMenu()) { bPickAssault = false; }
	// (Manu) -EyeOrdiniTest: la ruota sceglie il bombardamento (foto del segno), lo conferma, poi l'assalto apre la mappa (foto)
	static const bool bOT = FParse::Param(FCommandLine::Get(), TEXT("EyeOrdiniTest"));
	if (bOT)
	{
		static float OT = 0.f; static int32 OS = 0;
		OT += Dt;
		CP = GetMaxCP();
		if (OS == 0 && OT > 20.f) { AimOrder = EyeGeneral::Barrage; AimAge = 0.f; OS = 1; }
		else if (OS == 1 && OT > 22.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeOrdini_1_bombardamento"), true, false); UE_LOG(LogTemp, Display, TEXT("EyeOrdiniTest: segno a %s"), *AimAt.ToCompactString()); OS = 2; }
		else if (OS == 2 && OT > 23.f) { const uint8 O = (uint8)AimOrder; AimOrder = -1; bUseAimAt = true; const bool bOk = IssueOrder(O); bUseAimAt = false; UE_LOG(LogTemp, Display, TEXT("EyeOrdiniTest: bombardamento partito %d"), bOk ? 1 : 0); OS = 3; }
		else if (OS == 3 && OT > 26.f) { AimOrder = -1; bUseAimAt = true; AimAt = Me->GetActorLocation() + Me->GetActorForwardVector() * 1500.f; bUseAimAt = false; const FVector Fw = Me->GetActorForwardVector().GetSafeNormal2D(), Rt = FVector::CrossProduct(FVector::UpVector, Fw); for (int32 f = 0; f < 3; ++f) { CallFaction(Me, f, Me->GetActorLocation() + Fw * 2200.f + Rt * (f - 1) * 1800.f); } OS = 4; }
		else if (OS == 4 && OT > 29.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeOrdini_2_chiamata"), true, false); OS = 5; }
		else if (OS == 5 && OT > 31.f) { FGenericPlatformMisc::RequestExit(false); OS = 6; }
	}
	if (EyeFrontline::On(this))
	{
		// (regola di Manu) GUERRA INFINITA: i punti comando arrivano ogni dieci minuti a ogni giocatore, tanti quanto possiede la sua fazione
		const FEyeNetConquest* Cq = ConquestOf(this);
		const int32 Beat = Cq ? FMath::FloorToInt(Cq->Clock / EyeConquest::GrantEvery) : -1;
		const EyeConquest::FHoldings Hold = EyeConquest::Holdings(this, Me->GetFaction());
		if (Beat >= 0 && Beat != CPBeat && Hold.Cities > 0)
		{
			const bool bFirst = CPBeat < 0;
			CPBeat = Beat;
			CP = bFirst ? (float)Hold.Grant() : FMath::Min(GetMaxCP(), CP + Hold.Grant());
			if (!bFirst) { Me->ShowMessage(FString::Printf(TEXT("+%d PUNTI COMANDO: PIANETI %d, CITTA' %d"), Hold.Grant(), Hold.Planets, Hold.Cities), 5.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeWar: arrivano %d punti comando (pianeti %d, citta' %d, fronte %d), ora %d"), Hold.Grant(), Hold.Planets, Hold.Cities, Hold.Front, FMath::FloorToInt(CP));
		}
	}
	else { CP = FMath::Min(GetMaxCP(), CP + GetCPRate() * Dt); }
	AncientReward(Me);   // (Claude di Manu) il premio degli angeli antichi
	static float LedTimer = 0.f;
	LedTimer -= Dt;
	if (LedTimer <= 0.f)
	{
		LedTimer = 0.5f;
		if (const AEyeHorde* H = AEyeHorde::Get(this)) { H->LedBy(Me, MySquads, MySoldiers); }
	}
	APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!PC || Me->IsInMenu() || Me->IsInEditor())
	{
		bWheel = false;
		WheelPick = -1;
		AimOrder = -1;
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::F7)) { Me->OpenMenu(EEyeMenu::Workers); return; }   // (Claude di Manu) gli operai
	// (Manu) SCEGLI DOVE: il punto segue lo sguardo; clic sinistro = li', destro = annulla
	if (AimOrder >= 0)
	{
		AimAge += Dt;
		FVector Cam = Me->GetEye(), Dir = Me->GetActorForwardVector();
		if (PC->PlayerCameraManager) { Cam = PC->PlayerCameraManager->GetCameraLocation(); Dir = PC->PlayerCameraManager->GetCameraRotation().Vector(); }
		AimAt = Cam + Dir * 6000.f;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			FIntVector V; FVector Hit, N; float D;
			if (W->Raycast(Cam, Dir, 60000.f, V, Hit, N, D)) { AimAt = Hit; }
			else if (AimOrder == EyeGeneral::Cruiser && EyeFrontline::On(this)) { AimAt = EyeFrontline::LookGround(this, Cam, Dir); }   // (Claude di Manu) l'incrociatore si fa scendere anche lontano, o guardando dalla nave
		}
		if (AimAge > 0.15f && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
		{
			const uint8 O = (uint8)AimOrder;
			AimOrder = -1;
			AimHold = 0.3f;
			bUseAimAt = true;
			IssueOrder(O);
			bUseAimAt = false;
		}
		else if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton) || PC->WasInputKeyJustPressed(EKeys::CapsLock))
		{
			AimOrder = -1;
			AimHold = 0.3f;
			Me->ShowMessage(TEXT("ORDINE ANNULLATO"), 1.5f);
		}
	}
	// LA RUOTA (Bloc Maiusc tenuto): 11 ordini attorno, il mouse sceglie
	if (PC->IsInputKeyDown(EKeys::CapsLock))
	{
		if (!bWheel) { bWheel = true; WheelAim = FVector2D::ZeroVector; WheelPick = -1; }
		float DX = 0.f, DY = 0.f;
		PC->GetInputMouseDelta(DX, DY);
		WheelAim += FVector2D(DX, -DY) * 0.08f;
		if (WheelAim.Size() > 1.f) { WheelAim = WheelAim.GetSafeNormal(); }
		if (WheelAim.Size() > 0.4f)
		{
			// 0 in alto, in senso orario (come la ruota sullo schermo)
			float A = FMath::Atan2(WheelAim.X, -WheelAim.Y);
			if (A < 0.f) { A += 2.f * PI; }
			WheelPick = FMath::RoundToInt(A / (2.f * PI / EyeGeneral::WheelOrders)) % EyeGeneral::WheelOrders;
		}
		else { WheelPick = -1; }
	}
	else if (bWheel)
	{
		bWheel = false;
		const uint8 O = (uint8)WheelPick;
		WheelPick = -1;
		if (O == 255) { return; }
		if (O == EyeGeneral::Workers) { Me->OpenMenu(EEyeMenu::Workers); return; }   // (Claude di Manu) si sceglie cosa rifare
		if (const float Price = OrderCost(O, Me->GetActorLocation()); CP < Price)
		{
			Me->ShowMessage(FString::Printf(TEXT("%s: SERVONO %d PUNTI COMANDO (NE HAI %d)"), EyeGeneral::Name(O), FMath::RoundToInt(Price), FMath::FloorToInt(CP)), 2.5f);
		}
		else if (EyeGeneral::NeedsPlace(O))
		{
			// (Manu) SCEGLI DOVE, IN TEMPO REALE: il segno segue lo sguardo, clic sinistro conferma (destro annulla)
			AimOrder = O;
			AimAge = 0.f;
			Me->ShowMessage(FString::Printf(TEXT("%s: GUARDA DOVE, CLIC SINISTRO PER CONFERMARE (DESTRO ANNULLA)"), O == EyeGeneral::Call ? EyeGeneral::CallName(Me->GetFaction()) : EyeGeneral::Name(O)), 4.f);
		}
		else { IssueOrder(O); }
	}
}

bool AEyeWar::IssueOrder(uint8 Order, int32 Arg)
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me || Me->IsDead() || Order >= EyeGeneral::Num) { return false; }
	const int32 F = Me->GetFaction();
	if (F < 0 || F > 2) { return false; }
	const FEyeNetConquest* S = ConquestOf(this);
	if (!S || S->Owners.Num() == 0) { return false; }
	const FVector Pay = bUseAimAt ? AimAt : Me->GetActorLocation();
	const bool bLand = Order == EyeGeneral::Cruiser && EyeFrontline::On(this);   // (Claude di Manu) in guerra infinita l'incrociatore atterra e fa da casa base
	const float Cost = OrderCost(Order, Pay);
	if (CP < Cost)
	{
		Me->ShowMessage(FString::Printf(TEXT("%s: SERVONO %d PUNTI COMANDO (NE HAI %d)"), EyeGeneral::Name(Order), FMath::RoundToInt(Cost), FMath::FloorToInt(CP)), 2.5f);
		return false;
	}
	// (Claude di Manu) le risorse di guerra della fazione
	const int32 Stuff = OrderGoods(Order, Pay);
	if (EyeConquest::GoodsOf(this, F) < Stuff)
	{
		Me->ShowMessage(FString::Printf(TEXT("%s: SERVONO %d RISORSE DI GUERRA (LA FAZIONE NE HA %d)"), EyeGeneral::Name(Order), Stuff, EyeConquest::GoodsOf(this, F)), 2.5f);
		return false;
	}
	// dove guardi: il raggio dalla telecamera (fino a 600 m)
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	FVector Cam = Me->GetEye();
	FVector Dir = Me->GetActorForwardVector();
	if (PC && PC->PlayerCameraManager) { Cam = PC->PlayerCameraManager->GetCameraLocation(); Dir = PC->PlayerCameraManager->GetCameraRotation().Vector(); }
	FVector At = Cam + Dir * 6000.f;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V; FVector Hit, N; float D;
		if (W->Raycast(Cam, Dir, 60000.f, V, Hit, N, D)) { At = Hit; }
	}
	if (bUseAimAt) { At = AimAt; }   // (Manu) il punto scelto col clic
	const FVector From = Me->GetActorLocation();
	// (Manu) l'assalto su una citta' scelta sulla mappa vale come l'offensiva: conta il corridoio, non dove sei
	const bool bFar = Order >= EyeGeneral::Offensive || (Order == EyeGeneral::Assault && Arg >= 0);
	// (Claude di Manu) LA GUERRA A CORRIDOIO: gli aiuti solo nelle zone amiche o accanto a una amica
	if (bLand)
	{
		FString Why;
		int32 City = -1;
		FVector Spot;
		if (!EyeFrontline::LandingSpot(this, F, At, City, Spot, &Why)) { Me->ShowMessage(Why, 4.f, true); if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(TEXT("empty"), 0.5f, 0.8f); } return false; }
		if (EyeFrontline::NextSlot(this, PlanetAtWorld(At.X), F) < 0) { Me->ShowMessage(TEXT("SU QUESTO PIANETA AVETE GIA' DUE INCROCIATORI A TERRA"), 3.5f, true); return false; }
		Arg = City;
	}
	else if (!bFar)
	{
		FString Why;
		if (Order != EyeGeneral::Workers && !EyeConquest::CanCallHelp(this, From, F, &Why))   // (gli operai si mandano sempre)
		{
			Me->ShowMessage(Why, 4.f);
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(TEXT("empty"), 0.5f, 0.8f); }
			return false;
		}
	}
	else
	{
		const FLayout* L = EyeConquest::Get(this);
		if (L && L->Cities.IsValidIndex(Arg) && !EyeConquest::InCorridor(this, Arg, F))
		{
			Me->ShowMessage(FString::Printf(TEXT("%s E' FUORI DAL CORRIDOIO: LE OFFENSIVE VANNO SOLO NELLE CITTA' ACCANTO ALLE VOSTRE"), *L->Cities[Arg].Name), 4.f);
			return false;
		}
	}
	if (Order == EyeGeneral::Barrage || Order == EyeGeneral::Gunship || Order == EyeGeneral::Tanks)
	{
		// (Claude di Manu) lo scudo della citta': niente bombe, cannoniere e carri finche' il nucleo regge (i soldati in capsula si')
		const FVector Where = Order != EyeGeneral::Tanks || FVector::Dist2D(At, From) < 60000.f ? At : From;
		if (EyeCityShield::Over(this, Where, F)) { Me->ShowMessage(TEXT("LO SCUDO DELLA CITTA' FERMA BOMBE E MEZZI: ROMPETE IL NUCLEO"), 3.5f, true); return false; }
	}
	if (Order == EyeGeneral::Barrage)
	{
		// (Claude di Manu) lo scudo di una caserma ferma le bombe
		if (const FLayout* BL = EyeConquest::Get(this))
		{
			const int32 Bc = CityAt(this, At, 0.f);
			for (int32 p = Bc >= 0 ? BL->Cities[Bc].FirstPoint : 0; Bc >= 0 && p < BL->Cities[Bc].FirstPoint + BL->Cities[Bc].NumPoints; ++p)
			{
				if (BL->Points[p].Contains(At) && EyeConquest::IsShielded(this, p)) { Me->ShowMessage(TEXT("LO SCUDO FERMA LE BOMBE: PRIMA PRENDETE LA CASERMA"), 3.5f); return false; }
			}
		}
	}
	// controlli (anche chi ospita li rifa')
	if (Order == EyeGeneral::Reinforce && S->Reserve.IsValidIndex(F) && S->Reserve[F] < SquadMen)
	{
		Me->ShowMessage(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA: CRESCE COI PIANETI E LE CITTA' CHE TENETE"), 3.f);
		return false;
	}
	if (Order == EyeGeneral::Tanks && S->Reserve.IsValidIndex(F) && S->Reserve[F] < TankTroops * 2)
	{
		Me->ShowMessage(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA: CRESCE COI PIANETI E LE CITTA' CHE TENETE"), 3.f);
		return false;
	}
	if (Order == EyeGeneral::Assault)
	{
		if (Arg < 0) { Arg = CityAt(this, bUseAimAt ? At : From, 25000.f); }
		if (Arg < 0) { Me->ShowMessage(TEXT("ASSALTO: PUNTA UNA CITTA' (GUARDALA E CLICCA)"), 3.f); return false; }
		if (Arg != CityAt(this, From, 25000.f) && !EyeConquest::InCorridor(this, Arg, F))
		{
			if (const FLayout* AL = EyeConquest::Get(this)) { Me->ShowMessage(FString::Printf(TEXT("%s E' FUORI DAL CORRIDOIO: SOLO LE CITTA' ACCANTO ALLE VOSTRE"), *AL->Cities[Arg].Name), 4.f); }
			return false;
		}
		if (CityOwner(this, Arg) == F) { Me->ShowMessage(TEXT("QUESTA CITTA' E' GIA' VOSTRA"), 3.f); return false; }
		// (Claude di Manu) un attacco per turno, con gli uomini delle citta' accanto
		if (S->Attacks.IsValidIndex(F) && S->Attacks[F] >= MaxAttacks(F)) { Me->ShowMessage(FString::Printf(TEXT("L'ATTACCO DI QUESTO TURNO E' GIA' PARTITO: IL PROSSIMO FRA %d SECONDI"), FMath::Max(1, FMath::CeilToInt(S->TurnEnd - S->Clock))), 3.f); return false; }
		if (S->Reserve.IsValidIndex(F) && CanMuster(*S, F, Arg) + S->Reserve[F] / 2 < 40) { Me->ShowMessage(TEXT("POCHI UOMINI: METTETE ARMATE NELLE CITTA' ACCANTO (MAPPA, M)"), 3.f); return false; }
	}
	if (Order == EyeGeneral::Offensive)
	{
		const FLayout* L = EyeConquest::Get(this);
		if (!L || !L->Cities.IsValidIndex(Arg)) { return false; }
	}
	if (Order == EyeGeneral::Workers)
	{
		if (Arg == -1)
		{
			const int32 City = CityAt(this, From, 25000.f);
			Arg = City >= 0 ? NearestRuin(City, From, F) : -1;
			if (Arg < 0) { Me->ShowMessage(TEXT("OPERAI: QUI NON C'E' NIENTE DI VOSTRO DA RIFARE"), 3.f); return false; }
		}
	}
	if (Order == EyeGeneral::Cruiser && !bLand)
	{
		Arg = CityAt(this, bUseAimAt ? At : From, 40000.f);
		if (Arg < 0) { Me->ShowMessage(TEXT("INCROCIATORE: PUNTA UNA CITTA' (GUARDALA E CLICCA)"), 3.f); return false; }
		// (Manu) uno ogni 20 minuti, e solo se della citta' ne tenete piu' di meta'
		const double Now = GetWorld()->GetTimeSeconds();
		const double Every = FMath::Max(480.0, (EyeConquest::HasBonus(this, F, EBonus::Hangar) ? 720.0 : 1200.0) - 60.0 * (EyeConquest::Holdings(this, F).Planets - 1));   // (Claude di Manu) con un hangar torna prima, e un minuto prima per ogni pianeta conquistato
		if (Now - CruiserCalledAt < Every)
		{
			const int32 Left = FMath::CeilToInt((Every - (Now - CruiserCalledAt)) / 60.0);
			Me->ShowMessage(FString::Printf(TEXT("INCROCIATORE: TORNA FRA %d MINUTI"), Left), 3.5f);
			return false;
		}
		if (const FLayout* CL = EyeConquest::Get(this))
		{
			const FCityInfo& CI = CL->Cities[Arg];
			int32 Mine = 0;
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { Mine += EyeConquest::PointOwner(this, p) == F ? 1 : 0; }
			if (Mine * 2 <= CI.NumPoints)
			{
				Me->ShowMessage(FString::Printf(TEXT("INCROCIATORE: PRIMA CONQUISTA PIU' DI META' DI %s (%d PUNTI SU %d)"), *CI.Name, Mine, CI.NumPoints), 4.f);
				return false;
			}
		}
	}
	if (AEyeTerraController* NetPC = EyeNet::IsClient(this) ? EyeNet::LocalController(this) : nullptr)
	{
		NetPC->Server_General(Order, At, From, Arg, (uint8)F);
	}
	else
	{
		ServerOrder(Me, Order, At, From, Arg, F);
	}
	CP -= Cost;
	if (Order == EyeGeneral::Cruiser && !bLand) { CruiserCalledAt = GetWorld()->GetTimeSeconds(); }
	LastOrder = Order;
	OrderFlash = 2.5f;
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(Order >= EyeGeneral::Reinforce ? TEXT("bell") : TEXT("whistle"), 0.35f, Order >= EyeGeneral::Reinforce ? 1.2f : 1.6f); }
	return true;
}

void AEyeWar::ServerOrder(AEyeSurvivor* By, uint8 Order, const FVector& At, const FVector& From, int32 Arg, int32 F)
{
	if (EyeNet::IsClient(this) || F < 0 || F > 2) { return; }
	FEyeNetConquest* S = ConquestOf(this);
	AEyeHorde* H = AEyeHorde::Get(this, true);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !H || !L || S->Owners.Num() == 0) { return; }
	if (Order == EyeGeneral::Stock)   // (Claude di Manu) bottino o spesa di chi e' entrato
	{
		if (S->Goods.IsValidIndex(F)) { S->Goods[F] = FMath::Clamp(S->Goods[F] + FMath::Clamp(Arg, -1000, 200), 0, 9999); }
		return;
	}
	if (Order == EyeGeneral::Hire) { HirePost(*S, At, F); return; }
	if (Order == EyeGeneral::MoonGo) { MoonOrder(*S, By, F, Arg, At); return; }
	AEyeNetState* NS = AEyeNetState::Get(this);
	const bool bNet = NS && EyeNet::IsNet(this);
	auto Tell = [By](const FString& Msg)
	{
		if (By && By->IsLocallyControlled()) { By->ShowMessage(Msg, 3.f); }
	};
	// (Claude di Manu, regola di Manu) in guerra infinita l'incrociatore ATTERRA: e' la casa base di li' (Terra/EyeCruiserBase.cpp)
	if (Order == EyeGeneral::Cruiser && EyeFrontline::On(this))
	{
		const int32 Price = EyeFrontline::NextSlot(this, PlanetAtWorld(At.X), F) == 0 ? 0 : 100;
		FString Why;
		if (!S->Goods.IsValidIndex(F) || S->Goods[F] < Price) { Tell(TEXT("NON CI SONO ABBASTANZA RISORSE DI GUERRA")); return; }
		if (!LandBase(*S, F, At, GeneralName(By), &Why)) { Tell(Why); return; }
		S->Goods[F] -= Price;
		return;
	}
	// (Claude di Manu) il corridoio: chi ospita lo ricontrolla (gli ordini arrivano anche dalla rete)
	const bool bFar = Order >= EyeGeneral::Offensive || (Order == EyeGeneral::Assault && L->Cities.IsValidIndex(Arg) && CityAt(this, From, 25000.f) != Arg);
	if (bFar ? (L->Cities.IsValidIndex(Arg) && !EyeConquest::InCorridor(this, Arg, F)) : (Order != EyeGeneral::Workers && !EyeConquest::CanCallHelp(this, From, F))) { return; }   // (gli operai si mandano sempre)
	const int32 Stuff = EyeGeneral::GoodsCost(this, Order, F);   // (Claude di Manu) le risorse di guerra
	if (!S->Goods.IsValidIndex(F) || S->Goods[F] < Stuff) { Tell(TEXT("NON CI SONO ABBASTANZA RISORSE DI GUERRA")); return; }
	if (Order != EyeGeneral::Guns) { S->Goods[F] -= Stuff; }   // (le torrette le paga BuildGuns)
	switch (Order)
	{
	case EyeGeneral::Follow:
	{
		const int32 N = H->Command(By, F, Order, At);
		Tell(N > 0 ? FString::Printf(TEXT("SEGUITEMI! %d SQUADRE AI TUOI ORDINI"), N) : FString(TEXT("NESSUNA SQUADRA VICINA: CHIAMA I RINFORZI (BLOC MAIUSC, LA RUOTA)")));
		break;
	}
	case EyeGeneral::Attack:
	case EyeGeneral::Hold:
	case EyeGeneral::Free:
	{
		const int32 N = H->Command(By, F, Order, At);
		Tell(N > 0 ? FString::Printf(TEXT("%s (%d SQUADRE)"), EyeGeneral::Name(Order), N) : FString(TEXT("NON HAI SQUADRE: PRIMA F1 (SEGUITEMI) O F5 (RINFORZI)")));
		break;
	}
	case EyeGeneral::Reinforce:
	case EyeGeneral::Tanks:
	{
		const bool bTanks = Order == EyeGeneral::Tanks;
		// (Claude di Manu) quanti ne arrivano dipende da quello che la fazione possiede
		const int32 Carts = EyeConquest::Holdings(this, F, true).Tanks() + (EyeConquest::HasBonus(this, F, EBonus::Factory) ? 1 : 0);
		const int32 Troops = bTanks ? TankTroops * Carts : MenToCall(this, *S, F);
		if (!S->Reserve.IsValidIndex(F) || Troops <= 0 || S->Reserve[F] < (bTanks ? TankTroops * 2 : Troops)) { Tell(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA")); break; }
		S->Reserve[F] = FMath::Max(0, S->Reserve[F] - Troops);
		UE_LOG(LogTemp, Display, TEXT("EyeWar: i %s chiamano %d %s, in riserva ne restano %d"), SideName(F), bTanks ? Carts : Troops, bTanks ? TEXT("carri") : TEXT("uomini"), S->Reserve[F]);
		// arrivano nella citta' dove sei: da adesso sono truppe di quella battaglia (restano anche quando te ne vai)
		// (Manu) dove hai scelto col clic (fino a 600 m da te), se no davanti a te
		const FVector Fwd = By ? By->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector;
		const FVector Drop = FVector::Dist2D(At, From) < 60000.f ? At : From + Fwd * 1200.f;
		int32 City = CityAt(this, Drop, 25000.f);
		if (EyeFrontline::On(this) && City < 0) { City = EyeFrontline::CityFor(this, Drop); }   // (Claude di Manu) chiamati al campo dell'incrociatore, combattono per quella citta'
		if (City >= 0 && S->Garrison.IsValidIndex(City * Sides + F))
		{
			S->Garrison[City * Sides + F] = (uint16)FMath::Min(65000, (int32)S->Garrison[City * Sides + F] + Troops);
		}
		H->DropIn(City, F, bTanks ? 0 : Troops, bTanks ? Carts : 0, Drop, By);
		if (City >= 0) { Announce(FString::Printf(TEXT("%s CHIAMA %s SU %s"), *GeneralName(By), bTanks ? TEXT("I CARRI ARMATI") : TEXT("I RINFORZI"), *L->Cities[City].Name), From, 60000.f); }
		break;
	}
	case EyeGeneral::Barrage:
	case EyeGeneral::Gunship:
	{
		const uint8 Kind = Order == EyeGeneral::Barrage ? 1 : 2;
		H->PlaySupport(Kind, From, At, F, false);
		if (bNet) { NS->Multicast_Support(Kind, From, At, (uint8)F); }
		Announce(FString::Printf(TEXT("%s: %s!"), *GeneralName(By), EyeGeneral::Name(Order)), At, 50000.f);
		break;
	}
	case EyeGeneral::Assault:
	{
		if (!L->Cities.IsValidIndex(Arg) || CityOwner(this, Arg) == F) { break; }
		// (Claude di Manu) e' l'attacco del turno, con le truppe delle citta' accanto; ordinato sul posto arriva subito
		if (!Attack(*S, F, Arg, true)) { Tell(TEXT("L'ATTACCO DI QUESTO TURNO E' GIA' PARTITO (O NON CI SONO UOMINI NELLE CITTA' ACCANTO)")); break; }
		S->Offensives.Last().Arrive = S->Clock + 12.f;
		Announce(FString::Printf(TEXT("%s ORDINA L'ASSALTO A %s!"), *GeneralName(By), *L->Cities[Arg].Name));
		break;
	}
	case EyeGeneral::Workers:
	{
		FString Say;
		OrderWorkers(*S, By, F, Arg, From, Say);   // (Terra/EyeWorkers.cpp)
		if (!Say.IsEmpty()) { Tell(*Say); }
		break;
	}
	case EyeGeneral::Cruiser:
	{
		// (Manu) L'INCROCIATORE della fazione viene sopra la citta' (Terra/EyeSkyWar): lancia i suoi caccia, spara bordate
		const int32 City = L->Cities.IsValidIndex(Arg) ? Arg : CityAt(this, From, 40000.f);
		AEyeSkyWar* SW = AEyeSkyWar::Get(this);
		if (City < 0 || !SW) { Tell(TEXT("L'INCROCIATORE NON PUO' VENIRE QUI")); break; }
		if (!SW->CallCruiser(F, L->Cities[City].Center()))
		{
			Tell(FString::Printf(TEXT("%s E' ABBATTUTO: TORNA FRA POCO"), AEyeSkyWar::CapitalName(F)));
			break;
		}
		if (bNet) { NS->Multicast_Support(5, From, L->Cities[City].Center(), (uint8)F); }   // chi e' entrato lo vede arrivare
		Announce(FString::Printf(TEXT("%s CHIAMA %s DEI %s SU %s!"), *GeneralName(By), AEyeSkyWar::CapitalName(F), SideName(F), *L->Cities[City].Name), From, 200000.f);
		break;
	}
	case EyeGeneral::Call:
	{
		CallFaction(By, F, At);
		Announce(FString::Printf(TEXT("%s: %s!"), *GeneralName(By), EyeGeneral::CallName(F)), At, 60000.f);
		break;
	}
	case EyeGeneral::Offensive:
	{
		if (!L->Cities.IsValidIndex(Arg)) { break; }
		if (CityOwner(this, Arg) == F) { Tell(TEXT("QUELLA CITTA' E' GIA' VOSTRA")); break; }
		if (Attack(*S, F, Arg, true)) { Tell(TEXT("ATTACCO PARTITO")); break; }   // (Claude di Manu) l'attacco del turno
		S->Order[F] = Arg;   // gia' fatto: sara' il primo del prossimo turno
		Announce(FString::Printf(TEXT("%s: LA PROSSIMA OFFENSIVA DEI %s SARA' SU %s (%s)"), *GeneralName(By), SideName(F), *L->Cities[Arg].Name, *Planet(L->Cities[Arg].Planet).Name));
		break;
	}
	case EyeGeneral::PlaceMen:
	{
		const int32 N = Place(*S, F, Arg, PlaceStep);
		Tell(N > 0 ? FString::Printf(TEXT("%d ARMATE A %s"), N, *L->Cities[Arg].Name) : FString(TEXT("QUI NON SI POSSONO METTERE ARMATE")));
		break;
	}
	case EyeGeneral::Walls:
	{
		Tell(BuildWalls(*S, F, Arg) ? FString::Printf(TEXT("LE MURA DI %s CRESCONO (%d SU 3)"), *L->Cities[Arg].Name, (int32)S->Walls[Arg]) : FString(TEXT("NON SI PUO': SERVONO PIU' RISORSE, O LE MURA SONO GIA' AL MASSIMO")));
		break;
	}
	case EyeGeneral::Guns:
	{
		Tell(BuildGuns(*S, F, Arg) ? FString::Printf(TEXT("TORRETTE E GENERATORI DI %s RIMESSI A NUOVO"), *L->Cities[Arg].Name) : FString(TEXT("NON SERVE, O MANCANO LE RISORSE")));
		break;
	}
	default: break;
	}
}

void AEyeTerraController::Server_General_Implementation(uint8 Order, FVector_NetQuantize At, FVector_NetQuantize From, int32 Arg, uint8 Faction)
{
	AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeWar* W = AEyeWar::Get(this);
	if (!P || !W || P->IsDead()) { return; }
	if (Order >= EyeGeneral::BaseFly && Order <= EyeGeneral::BaseBack) { W->BaseOrder(P, Order, At, From, Arg); return; }   // (Claude di Manu) la casa base guidata
	if (Order == EyeGeneral::BaseDown) { W->BaseLost(Arg / 2, FMath::Min<int32>(Faction, 2), Arg & 1); return; }   // (Claude di Manu) la casa base che ha abbattuto lui, lontano da chi ospita
	// la fazione e' quella del giocatore (non quella scritta nel messaggio)
	W->ServerOrder(P, Order, At, From, Arg, P->GetFaction());
	(void)Faction;
}

// ----------------------------------------------------------------------
// -EyeGalaxyTest: una battaglia vera vicino a casa, gli ordini, le foto
// ----------------------------------------------------------------------
// -EyeCapitalTest: il giro della capitale con le foto (Cap_*), poi il puntino messo davvero col mouse sulla mappa
void AEyeWar::CapitalTest(float Dt, AEyeSurvivor* Me)
{
	TestTime += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	APlayerController* PC = Cast<APlayerController>(Me->GetController());
	FPlace B;
	if (!W || !PC || !W->GetGen().HomeBunker(B)) { return; }
	static float Wait = 0.f;
	static int32 Frames = 0, TotF = 0;
	// (Claude di Manu) -EyeOra=0.8: le foto a un'ora precisa (0.13 mattina, 0.33 mezzogiorno, 0.64 tramonto, 0.8 notte)
	static const float Hour = [] { float V = -1.f; FParse::Value(FCommandLine::Get(), TEXT("EyeOra="), V); return V; }();
	if (AEyeTerraSky* Sky = Hour >= 0.f ? AEyeTerraSky::Get(this) : nullptr) { Sky->SetTimeOfDay(Hour); }
	static float FrT = 0.f;
	++Frames; FrT += Dt;
	struct FShot { const TCHAR* Name; float X, Y, Z, LX, LY, LZ; };
	static const FShot Shots[] = {
		{ TEXT("Cap_0nascita"), 0, 0, -1, 0, 0, 0 },
		{ TEXT("Cap_1porto"), 0, -175, 120, 0, 60, 0 },
		{ TEXT("Cap_2hangar"), -96, 72, 1, -150, 79, 6 },
		{ TEXT("Cap_3mercato"), 54, -52, 1, 100, -10, 4 },
		{ TEXT("Cap_4viale"), 0, -66, 1, 0, -176, 14 },
		{ TEXT("Cap_5strada"), 0, -246, 1, 0, -420, 18 },
		{ TEXT("Cap_6citta"), -230, -380, 150, 0, -100, 0 },
		{ TEXT("Cap_7ovest"), -50, -70, 1, -120, -20, 6 },
		{ TEXT("Cap_7soldati"), 0, 0, -2, 0, 0, 0 },   // Z = -2: a 12 m dal soldato piu' vicino
	};
	const int32 NShots = UE_ARRAY_COUNT(Shots);
	auto V = [&B](float X, float Y, float Z) { return FVector((B.Center.X + X) * VoxelSize, (B.Center.Y + Y) * VoxelSize, (B.Ground + Z) * VoxelSize); };
	if (TestTime < 14.f) { return; }
	static bool bFrom = false;   // -EyeCapFrom=N: si comincia dalla foto N
	if (!bFrom) { bFrom = true; FParse::Value(FCommandLine::Get(), TEXT("EyeCapFrom="), TestStep); }
	if (TestStep < NShots)
	{
		const FShot& S = Shots[TestStep];
		if (S.Z >= 0.f)
		{
			Me->Teleport(V(S.X, S.Y, S.Z));
			const FRotator R = (V(S.LX, S.LY, S.LZ) - Me->GetEye()).Rotation();
			Me->SetView(R.Yaw, R.Pitch);
		}
		else if (S.Z < -1.f)
		{
			static bool bAny = false;
			static FVector At = FVector::ZeroVector, Unit = FVector::ZeroVector;
			const AEyeHorde* H = AEyeHorde::Get(this);
			if (!bAny && H && H->NearestUnit(V(0, -176, 0), -1, Unit))
			{
				bAny = true;
				At = Unit + (V(0, -176, 0) - Unit).GetSafeNormal2D() * 1200.f;
				At.Z = FMath::Max(W->GroundZ(At), Unit.Z) + 60.f;
			}
			if (bAny)
			{
				Me->Teleport(At);
				const FRotator R = (Unit + FVector(0, 0, 90.f) - Me->GetEye()).Rotation();
				Me->SetView(R.Yaw, R.Pitch);
			}
		}
		Wait += Dt;
		if (Wait > 2.2f && (W->GetPendingCount() == 0 || Wait > 9.f))
		{
			// (Claude di Manu) -EyeFiltroTest: la stessa foto con ogni filtro, una dopo l'altra
			static const bool bFilters = FParse::Param(FCommandLine::Get(), TEXT("EyeFiltroTest"));
			FScreenshotRequest::RequestScreenshot(bFilters ? FString::Printf(TEXT("Filtro%d_F%d_%s"), AEyeTerraDirector::GetFilter(), (int32)Me->GetFaction(), S.Name) : FString::Printf(TEXT("F%d_%s"), (int32)Me->GetFaction(), S.Name), true, false);
			if (bFilters)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeFiltroTest: %s, filtro %s, %.0f fotogrammi al secondo"), S.Name, AEyeTerraDirector::FilterName(AEyeTerraDirector::GetFilter()), Frames / FMath::Max(FrT, 0.01f));
				AEyeTerraDirector::SetFilter(AEyeTerraDirector::GetFilter() + 1);
				if (AEyeTerraDirector::GetFilter() != 0) { Wait = 0.8f; Frames = 0; FrT = 0.f; return; }
			}
			// (Claude di Manu) -EyeStileTest: la stessa foto coi tre stili dei cubetti
			static const bool bLooks = FParse::Param(FCommandLine::Get(), TEXT("EyeStileTest"));
			static int32 Warm = -1;
			if (bLooks && Warm != TestStep) { Warm = TestStep; Wait = 0.7f; Frames = 0; FrT = 0.f; return; }   // il primo giro conta i caricamenti: non vale
			if (bLooks)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Stile%d_F%d_%s"), EyeLook::Get(), (int32)Me->GetFaction(), S.Name), true, false);
				UE_LOG(LogTemp, Display, TEXT("EyeStileTest: %s, stile %d, %.0f fotogrammi al secondo"), S.Name, EyeLook::Get(), Frames / FMath::Max(FrT, 0.01f));
				EyeLook::Set(EyeLook::Get() + 1);
				if (EyeLook::Get() != 1) { Wait = 0.7f; Frames = 0; FrT = 0.f; return; }
				if (TestStep == NShots - 1) { UE_LOG(LogTemp, Display, TEXT("EyeStileTest: fine")); FGenericPlatformMisc::RequestExit(false); }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: %s a %s, fotogrammi %.0f al secondo, attesa %.1f s, soldati %d"), S.Name, *Me->GetActorLocation().ToCompactString(), Frames / FMath::Max(FrT, 0.01f), Wait, AEyeHorde::Get(this) ? AEyeHorde::Get(this)->NumAlive() : -1);
			// cosa c'e' di sospeso in aria qui attorno (cose che non toccano il suolo)
			TSet<FString> Seen;
			for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
			{
				const AActor* O = It->GetOwner();
				if (It->GetWorld() != GetWorld() || !O || !It->IsVisible() || It->bHiddenInGame || O->IsA<AEyeVoxelWorld>() || O->IsA<AEyeHorde>()) { continue; }
				const FVector C = It->Bounds.Origin;
				const float R = It->Bounds.SphereRadius;
				const float Up = C.Z - It->Bounds.BoxExtent.Z - W->GroundZ(C);
				if (R < 100.f || R > 2500.f || Up < 150.f || Up > 9000.f || FVector::Dist2D(C, Me->GetActorLocation()) > 20000.f) { continue; }
				const FString Key = O->GetClass()->GetName() + (It->GetAttachParent() ? It->GetAttachParent()->GetName() : FString());
				if (Seen.Contains(Key) || Seen.Num() > 25) { continue; }
				Seen.Add(Key);
				UE_LOG(LogTemp, Display, TEXT("EyeSospesi: %s %s a %.0f m, alto %.0f m, raggio %.1f m"), *O->GetClass()->GetName(), *It->GetName(), FVector::Dist2D(C, Me->GetActorLocation()) / 100.f, Up / 100.f, R / 100.f);
			}
			if (const AEyeHorde* H = AEyeHorde::Get(this)) { UE_LOG(LogTemp, Display, TEXT("EyeSospesi: folla %s"), *H->DebugFloating()); UE_LOG(LogTemp, Display, TEXT("EyeCompiti: %s"), *H->DebugDuties()); }
			Frames = 0; FrT = 0.f; Wait = -0.4f;
			++TestStep;
		}
		return;
	}
	(void)TotF;
	// il puntino: si apre la mappa, si muove il mouse e si clicca (come farebbe una persona)
	Wait += Dt;
	int32 SX = 0, SY = 0;
	PC->GetViewportSize(SX, SY);
	auto Click = [PC](const FKey& K, EInputEvent E) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, E, E == IE_Pressed ? 1.f : 0.f)); };
	const int32 K = TestStep - NShots;
	FVector Pin;
	AEyeTerraHUD* Hud = Cast<AEyeTerraHUD>(PC->GetHUD());
	if (K == 0) { Me->Teleport(V(-62, 24, 1)); Me->OpenMenu(EEyeMenu::Map); ++TestStep; Wait = 0.f; }
	else if (K == 1 && Wait > 1.f) { PC->SetMouseLocation(FMath::RoundToInt(SX * 0.5f), FMath::RoundToInt(SY * 0.42f)); ++TestStep; Wait = 0.f; }
	else if (K == 2 && Wait > 0.4f) { Click(EKeys::LeftMouseButton, IE_Pressed); ++TestStep; Wait = 0.f; }
	else if (K == 3 && Wait > 0.1f) { Click(EKeys::LeftMouseButton, IE_Released); ++TestStep; Wait = 0.f; }
	else if (K == 4 && Wait > 0.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("F%d_Cap_8mappa"), (int32)Me->GetFaction()), true, false); ++TestStep; Wait = 0.f; }
	else if (K == 5 && Wait > 0.5f)
	{
		const bool bOk = Hud && Hud->GetPin(Pin);
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: puntino messo %d, a %s, distanza %.0f m"), bOk ? 1 : 0, *Pin.ToCompactString(), FVector::Dist2D(Pin, Me->GetActorLocation()) / 100.f);
		Me->CloseMenu();
		if (bOk) { const FRotator R = (Pin - Me->GetEye()).Rotation(); Me->SetView(R.Yaw + 8.f, 4.f); }
		++TestStep; Wait = 0.f;
	}
	else if (K == 6 && Wait > 0.8f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("F%d_Cap_9puntino"), (int32)Me->GetFaction()), true, false); ++TestStep; Wait = 0.f; }
	else if (K == 7 && Wait > 0.6f)
	{
		// si arriva: il puntino sparisce da solo
		if (Hud && Hud->GetPin(Pin)) { Me->Teleport(Pin + FVector(0.f, 0.f, 300.f)); }
		++TestStep; Wait = 0.f;
	}
	else if (K == 8 && Wait > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: arrivato, puntino ancora li' %d"), Hud && Hud->GetPin(Pin) ? 1 : 0); ++TestStep; Wait = 0.f; }
	else if (K == 9)
	{
		// la morte: ci si risveglia nella capitale
		Me->Respawn();
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: rinascita a %s (base %s, %.0f m)"), *Me->GetActorLocation().ToCompactString(), *V(0, 0, 0).ToCompactString(), FVector::Dist(Me->GetActorLocation(), V(0, 0, 0)) / 100.f);
		FGenericPlatformMisc::RequestExit(false);
		++TestStep;
	}
}

// -EyeCitizenTest (con -EyeRepairDelay=4): gli abitanti nella propria capitale, un palazzo fatto saltare, la riparazione, e alla
// fine il confronto blocco per blocco con com'era prima. In rete, su chi entra, guarda soltanto (le bombe le mette chi ospita)
void AEyeWar::CitizenTest(float Dt, AEyeSurvivor* Me)
{
	TestTime += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const AEyeCitizens* Cz = AEyeCitizens::Get(this);
	FPlace B;
	if (!W || !Cz || TestTime < 13.f || !W->GetGen().HomeBunker(B)) { return; }
	static TMap<FIntVector, uint8> Before;
	static FVector Wall = FVector::ZeroVector, Stand = FVector::ZeroVector, Who = FVector::ZeroVector;
	static FIntPoint Plaza(0, 0);
	static float T0 = 0.f, LogT = 0.f;
	static int32 Frames = 0, Peak = 0;
	static float FrT = 0.f;
	++Frames; FrT += Dt;
	const int32 F = (int32)Me->GetFaction();
	auto Shot = [F](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("F%d_Cit_%s"), F, N), true, false); };
	auto Look = [Me](const FVector& At) { const FRotator R = (At - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	if (TestStep == 0)
	{
		Plaza = B.Center - FIntPoint(7, 176);
		Me->Teleport(FVector((Plaza.X + 7) * VoxelSize, (Plaza.Y + 70) * VoxelSize, (B.Ground + 1) * VoxelSize));
		Look(FVector((Plaza.X + 7) * VoxelSize, (Plaza.Y - 60) * VoxelSize, (B.Ground + 5) * VoxelSize));
		T0 = TestTime; ++TestStep;
	}
	else if (TestStep == 1 && TestTime - T0 > 6.f && W->GetPendingCount() == 0)
	{
		Shot(TEXT("0piazza"));
		UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: abitanti %d, fotogrammi %.0f al secondo"), Cz->NumAlive(), Frames / FMath::Max(FrT, 0.01f));
		T0 = TestTime; ++TestStep;
	}
	else if (TestStep == 2 && TestTime - T0 > 0.5f)
	{
		if (Cz->Nearest(Me->GetActorLocation(), Who)) { const FVector D = (Me->GetActorLocation() - Who).GetSafeNormal2D(); Me->Teleport(Who + D * 330.f + FVector(0, 0, 20.f)); Look(Who + FVector(0, 0, 100.f)); }
		if (TestTime - T0 > 1.3f)
		{
			Shot(TEXT("1gente"));
			// i colpi: alla testa, al braccio, alla gamba, e il corpo a terra
			int32 Took = 0;
			for (const float Hz : { 158.f, 110.f, 40.f })
			{
				FVector V;
				if (!Cz->Nearest(Me->GetActorLocation() + FMath::VRand() * 900.f, V)) { break; }
				const FVector From = V + FVector(300.f, 0.f, Hz), Dir(-1.f, 0.f, 0.f);
				FVector At; int32 Id = -1;
				if (AEyeHorde::RayHit(this, From, Dir, 600.f, At, Id, F) && Id >= AEyeCitizens::FirstId) { AEyeHorde::HitUnit(this, Id, 50.f, At, Me); ++Took; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: colpiti %d abitanti su 3, vivi %d"), Took, Cz->NumAlive());
			T0 = TestTime; ++TestStep;
		}
	}
	else if (TestStep == 3 && TestTime - T0 < 0.5f) { if (TestTime - T0 > 0.25f && Peak == 0) { Peak = -1; Shot(TEXT("1pezzi")); } }
	else if (TestStep == 3 && TestTime - T0 > 0.8f)
	{
		// il palazzo piu' vicino alla piazza: la facciata che guarda la strada
		const FLayout* L = EyeConquest::Get(this);
		const int32 City = EyeConquest::CityAt(this, Me->GetActorLocation());
		if (!L || City < 0) { return; }
		const FCity& C = L->Cities[City].City;
		float Best = 1e9f;
		for (int32 y = -4; y <= 0; ++y)
		for (int32 x = -4; x <= 4; ++x)
		{
			const FBuilding Bd = W->GetGen().BuildingAt(C, x, y);
			if (!Bd.bValid || Bd.Kind != 0 || Bd.Scene || Bd.Ruin > 0.3f) { continue; }
			const FVector Q((Bd.Min.X + Bd.Max.X) * 0.5f * VoxelSize, Bd.Min.Y * VoxelSize, (Bd.Ground + 4) * VoxelSize);
			const float D = FVector::Dist2D(Q, Me->GetActorLocation());
			if (D < Best) { Best = D; Wall = Q; }
		}
		Stand = Wall + FVector(1500.f, -480.f, 0.f);   // in strada
		Stand.Z = W->GroundNear(FVector(Stand.X, Stand.Y, C.Ground * VoxelSize), 100.f) + 10.f;
		Me->Teleport(Stand);
		Look(Wall + FVector(0, 0, 350.f));
		T0 = TestTime; ++TestStep;
	}
	else if (TestStep == 4 && TestTime - T0 > 2.f && W->GetPendingCount() == 0)
	{
		const FIntVector V0 = AEyeVoxelWorld::ToVoxel(Wall);
		for (int32 z = -8; z <= 90; ++z) for (int32 y = -30; y <= 55; ++y) for (int32 x = -50; x <= 50; ++x)
		{
			const FIntVector V = V0 + FIntVector(x, y, z);
			if (V.Z < EyeTerra::WorldHeight) { Before.Add(V, W->GetVoxel(V) & 0x7F); }
		}
		Shot(TEXT("2prima"));
		T0 = TestTime; ++TestStep;
	}
	else if (TestStep == 5 && TestTime - T0 > 0.6f)
	{
		if (!EyeNet::IsClient(this)) { for (int32 k = -1; k <= 1; ++k) { W->Detonate(Wall + FVector(k * 520.f, 60.f, 200.f + FMath::Abs(k) * 300.f), 420.f, 100.f, nullptr); } }
		T0 = TestTime; ++TestStep;
	}
	else if (TestStep == 6 && TestTime - T0 > 3.5f)
	{
		Shot(TEXT("3rotto"));
		UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: danni %d blocchi"), Cz->NumBroken());
		T0 = TestTime; LogT = 0.f; ++TestStep;
	}
	else if (TestStep >= 7 && TestStep < 10)
	{
		Me->Heal(100.f);
		Peak = FMath::Max(Peak, Cz->NumBuilders());
		LogT -= Dt;
		if (LogT <= 0.f) { LogT = 4.f; UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: a %.0f s, mancano %d blocchi, operai %d, abitanti %d"), TestTime - T0, Cz->NumBroken(), Cz->NumBuilders(), Cz->NumAlive()); }
		if (TestStep == 7 && Cz->NumBuilders() > 4 && TestTime - T0 > 12.f) { Shot(TEXT("4operai")); ++TestStep; }
		if (TestStep == 8 && TestTime - T0 > 18.f) { if (Cz->Nearest(Wall - FVector(0, 300.f, 0), Who)) { Me->Teleport(Who + FVector(250.f, -380.f, 20.f)); Look(Who + FVector(0, 0, 120.f)); } if (TestTime - T0 > 18.7f) { Shot(TEXT("5vicino")); Me->Teleport(Stand); Look(Wall + FVector(0, 0, 350.f)); ++TestStep; } }
		if (TestTime - T0 > 8.f && (Cz->NumBroken() == 0 || TestTime - T0 > 70.f))
		{
			int32 Missing = 0, Extra = 0, Other = 0;
			for (const TPair<FIntVector, uint8>& C : Before)
			{
				const uint8 N = W->GetVoxel(C.Key) & 0x7F;
				if (N == C.Value) { continue; }
				if (N == 0) { ++Missing; } else if (C.Value == 0) { ++Extra; } else { ++Other; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: FINE dopo %.0f s: restano %d; confronto su %d blocchi: mancanti %d, in piu' %d, diversi %d; operai al massimo %d"), TestTime - T0, Cz->NumBroken(), Before.Num(), Missing, Extra, Other, Peak);
			Shot(TEXT("6riparato"));
			T0 = TestTime; TestStep = 10;
		}
	}
	else if (TestStep == 10 && TestTime - T0 > 1.f)
	{
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			const FVector P = It->GetActorLocation();
			UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: veicolo %s a %.0f m, alto %.1f m, caricato %d, nascosto %d"), It->GetKindName(), FVector::Dist2D(P, Me->GetActorLocation()) / 100.f, (P.Z - W->GroundNear(P, 60.f)) / 100.f, W->IsGeneratedAt(P) ? 1 : 0, It->IsHidden() ? 1 : 0);
		}
		if (const AEyeHorde* H = AEyeHorde::Get(this)) { UE_LOG(LogTemp, Display, TEXT("EyeCitizenTest: folla %s"), *H->DebugFloating()); }
		FGenericPlatformMisc::RequestExit(false);
		++TestStep;
	}
}

void AEyeWar::UpdateTest(float Dt, AEyeSurvivor* Me)
{
	static const bool bCapTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCapitalTest"));
	if (bCapTest && Me) { CapitalTest(Dt, Me); return; }
	static const bool bCitTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCitizenTest"));
	if (bCitTest && Me) { CitizenTest(Dt, Me); return; }
	static const bool bCorTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCorridoioTest"));
	if (bCorTest && Me) { CorridorTest(Dt, Me); return; }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeGalaxyTest"));
	if (!bTest || !Me) { return; }
	TestTime += Dt;
	const FLayout* L = EyeConquest::Get(this);
	FEyeNetConquest* S = ConquestOf(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !S || S->Owners.Num() == 0) { return; }
	// -EyeCsv: le misure dettagliate (processore e scheda video) in Saved/Profiling/CSV
	static const bool bCsv = FParse::Param(FCommandLine::Get(), TEXT("EyeCsv"));
	static int32 CsvStep = 0;
	static float CsvT = 0.f;
	CsvT += Dt;
	if (bCsv && GEngine)
	{
		if (CsvStep == 0 && CsvT > 20.f) { CsvStep = 1; GEngine->Exec(GetWorld(), TEXT("r.GPUCsvStatsEnabled 1")); GEngine->Exec(GetWorld(), TEXT("csvprofile start")); }
		static bool bDumped = false;
		if (!bDumped && CsvT > 48.f) { bDumped = true; GEngine->Exec(GetWorld(), TEXT("stat dumpave -num=60 -ms=0.15 -depth=14")); }
		if (CsvStep == 1 && CsvT > 58.f) { CsvStep = 2; GEngine->Exec(GetWorld(), TEXT("csvprofile stop")); }
	}
	static int32 City = -1;
	static int32 Frames = 0;
	static float FrameTime = 0.f, Worst = 0.f;
	++Frames;
	FrameTime += Dt;
	Worst = FMath::Max(Worst, Dt);
	auto Log = [&](const TCHAR* When)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest   fotogrammi: media %.0f al secondo, il piu' lento %.0f ms"), Frames / FMath::Max(FrameTime, 0.001f), Worst * 1000.f);
		Frames = 0; FrameTime = 0.f; Worst = 0.f;
		FEyeWarHud Hud;
		const bool bHud = GetHud(Me->GetActorLocation(), Hud);
		int32 A[4] = { 0, 0, 0, 0 };
		if (H && City >= 0) { H->AliveIn(City, A); }
		FString Pts;
		if (City >= 0)
		{
			const FCityInfo& CI = L->Cities[City];
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
			{
				const FEyeNetFront* Fr = EyeConquest::Front(this, p);
				Pts += FString::Printf(TEXT(" %c=%d%s"), (TCHAR)L->Points[p].Letter, (int32)S->Owners[p], Fr ? *FString::Printf(TEXT("(%d:%d)"), Fr->Capper, Fr->Progress) : TEXT(""));
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest %s: citta' %d hud %d, folla vivi %d veri %d, in campo %d/%d/%d/%d, truppe %d/%d/%d/%d, riserve %d/%d/%d, CP %.0f, squadre mie %d (%d), offensive %d, punti:%s, morto %d"),
			When, City, bHud ? 1 : 0, H ? H->NumAlive() : -1, H ? H->NumReal() : -1, A[0], A[1], A[2], A[3],
			City >= 0 ? Garrison(this, City, 0) : 0, City >= 0 ? Garrison(this, City, 1) : 0, City >= 0 ? Garrison(this, City, 2) : 0, City >= 0 ? Garrison(this, City, 3) : 0,
			S->Reserve.IsValidIndex(2) ? S->Reserve[0] : 0, S->Reserve.IsValidIndex(2) ? S->Reserve[1] : 0, S->Reserve.IsValidIndex(2) ? S->Reserve[2] : 0,
			CP, MySquads, MySoldiers, S->Offensives.Num(), *Pts, Me->IsDead() ? 1 : 0);
		if (H) { UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest   battaglia:%s"), *H->DebugStats()); }
		// i soldati veri prendono ancora i colpi? una riga di tiro da 4 m a testa, busto e gambe di ognuno
		int32 NumE = 0, HitT = 0, HitH = 0, HitL = 0, Boxes = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !It->IsHuman() || FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) > 13000.f) { continue; }   // (oltre i 160 m i colpi sono spenti apposta)
			++NumE;
			TArray<UStaticMeshComponent*> Ms;
			It->GetComponents<UStaticMeshComponent>(Ms);
			Boxes += Ms.Num();
			auto Ray = [&](const FVector& At)
			{
				int32 Ok = 0;
				for (int32 a = 0; a < 4 && !Ok; ++a)
				{
					FHitResult Hit;
					const FVector From = At + FRotator(0.f, a * 90.f, 0.f).Vector() * 400.f;
					Ok = GetWorld()->LineTraceSingleByChannel(Hit, From, At, ECC_Visibility, FCollisionQueryParams(FName(TEXT("EyeProva")), false)) && Hit.GetActor() == *It ? 1 : 0;
				}
				return Ok;
			};
			HitT += Ray(It->GetCenter());
			HitH += Ray(It->GetHeadLocation());
			HitL += Ray(It->GetActorLocation() + It->GetActorRightVector() * 10.f + FVector(0, 0, 45.f)) | Ray(It->GetActorLocation() - It->GetActorRightVector() * 10.f + FVector(0, 0, 45.f));
		}
		UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest   soldati veri %d, scatole %d a testa, colpiti: busto %d, testa %d, gambe %d"), NumE, Boxes / FMath::Max(1, NumE), HitT, HitH, HitL);
	};
	auto LookAt = [&](const FVector& P)
	{
		const FVector D = P - Me->GetEye();
		Me->SetView(D.Rotation().Yaw, FMath::Clamp(D.Rotation().Pitch, -80.f, 60.f));
	};
	if (TestStep == 0 && TestTime > 16.f)
	{
		// il quadro della galassia
		for (int32 Pl = 0; Pl < SystemCount; ++Pl)
		{
			int32 Pts = 0;
			for (int32 c : L->PlanetCities[Pl]) { Pts += L->Cities[c].NumPoints; }
			UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest pianeta %d %s: %d citta', %d punti, padrone %d"), Pl, *Planet(Pl).Name, L->PlanetCities[Pl].Num(), Pts, PlanetOwner(this, Pl));
		}
		// una citta' del pianeta dove sei (non quella di partenza): le altre due fazioni la invadono, tu la difendi
		const int32 Pl = PlanetAtWorld(Me->GetActorLocation().X);
		float Best = 1e30f;
		for (int32 c : L->PlanetCities[Pl])
		{
			const float D = FVector::Dist2D(L->Cities[c].Center(), Me->GetActorLocation());
			if (D < 3000.f * 50.f) { continue; }
			if (D < Best) { Best = D; City = c; }
		}
		if (City < 0 && L->PlanetCities[Pl].Num() > 0) { City = L->PlanetCities[Pl].Last(); }
		if (City < 0) { UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest: nessuna citta' qui")); FGenericPlatformMisc::RequestExit(false); return; }
		const FCityInfo& CI = L->Cities[City];
		const int32 F = FMath::Clamp((int32)Me->GetFaction(), 0, 2);
		if (!EyeNet::IsClient(this))
		{
			for (int32 k = 1; k <= 2; ++k)
			{
				const int32 G = (F + k) % 3;
				S->Reserve[G] = FMath::Max(S->Reserve[G], 700);
				if (Launch(*S, G, City, k == 1 ? 600 : 200, true)) { S->Offensives.Last().Arrive = S->Clock + 2.f; }
			}
		}
		const FVector Dir = ArrivalDir(City, F);
		FVector Feet = CI.Center() + Dir * (CI.Radius() + 3500.f);
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		Feet.Z = W ? W->GroundZ(Feet) + 400.f : CI.Center().Z + 2000.f;
		Me->Teleport(Feet);
		UE_LOG(LogTemp, Display, TEXT("EyeGalaxyTest: battaglia per %s (raggio %.0f m, %d punti), giocatore fazione %d portato a %s"), *CI.Name, CI.Radius() / 100.f, CI.NumPoints, F, *Feet.ToCompactString());
		TestStep = 1;
	}
	else if (TestStep == 1 && TestTime > 34.f)
	{
		// vicino alla folla nemica: 60 m da un soldato, guardandolo
		FVector Unit;
		const int32 F = FMath::Clamp((int32)Me->GetFaction(), 0, 2);
		if (H && (H->NearestUnit(L->Cities[City].Center(), (F + 1) % 3, Unit) || H->NearestUnit(L->Cities[City].Center(), (F + 2) % 3, Unit)))
		{
			const FVector Back = (L->Cities[City].Center() - Unit).GetSafeNormal2D();
			FVector Feet = Unit + Back * 4600.f;
			if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { Feet.Z = FMath::Max(W->GroundZ(Feet), Unit.Z) + 900.f; }
			Me->Teleport(Feet);
			LookAt(Unit + FVector(0.f, 0.f, 100.f));
		}
		else { LookAt(L->Cities[City].Center()); }
		Log(TEXT("dopo 18 s"));
		TestStep = 2;
	}
	else if (TestStep == 2 && TestTime > 34.12f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxy1"), true, false); TestStep = 3; }
	else if (TestStep == 3 && TestTime > 37.f)
	{
		CP = GetMaxCP();
		IssueOrder(EyeGeneral::Reinforce);
		Log(TEXT("rinforzi chiamati"));
		TestStep = 4;
	}
	else if (TestStep == 4 && TestTime > 44.f)
	{
		IssueOrder(EyeGeneral::Follow);
		Log(TEXT("seguitemi"));
		// avanti verso la citta' (le squadre ti seguono)
		const FVector Dir = (L->Cities[City].Center() - Me->GetActorLocation()).GetSafeNormal2D();
		FVector Feet = Me->GetActorLocation() + Dir * 2500.f;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { Feet.Z = W->GroundZ(Feet) + 300.f; }
		Me->Teleport(Feet);
		TestStep = 5;
	}
	else if (TestStep == 5 && TestTime > 52.f)
	{
		LookAt(Me->GetActorLocation() - Me->GetActorForwardVector() * 1500.f);
		Log(TEXT("le tue squadre"));
		TestStep = 6;
	}
	else if (TestStep == 6 && TestTime > 53.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxy2"), true, false); TestStep = 7; }
	else if (TestStep == 7 && TestTime > 54.f)
	{
		LookAt(L->Cities[City].Center());
		CP = GetMaxCP();
		IssueOrder(EyeGeneral::Barrage);
		TestStep = 8;
	}
	else if (TestStep == 8 && TestTime > 58.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxy3"), true, false); Log(TEXT("bombardamento")); TestStep = 9; }
	else if (TestStep == 9 && TestTime > 60.f)
	{
		// dall'alto: la battaglia intera
		const FVector C = L->Cities[City].Center();
		const FVector Dir = (Me->GetActorLocation() - C).GetSafeNormal2D();
		Me->Teleport(C + Dir * (L->Cities[City].Radius() * 0.8f) + FVector(0.f, 0.f, 6000.f));
		LookAt(L->Cities[City].Center());
		TestStep = 10;
	}
	else if (TestStep == 10 && TestTime > 60.15f) { LookAt(L->Cities[City].Center()); FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxy4"), true, false); Log(TEXT("dall'alto")); TestStep = 11; }
	else if (TestStep == 11 && TestTime > 62.f && TestTime < 63.f) { Me->OpenMenu(EEyeMenu::Map); TestMapPage = 0; TestStep = 20; }
	else if (TestStep == 20 && TestTime > 64.5f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxyMap1"), true, false); TestMapPage = 1; TestStep = 21; }
	else if (TestStep == 21 && TestTime > 66.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxyMap2"), true, false); TestStep = 22; }
	else if (TestStep == 22 && TestTime > 67.f) { Me->CloseMenu(); TestMapPage = -1; TestStep = 11; }
	else if (TestStep == 11 && TestTime > 75.f)
	{
		// la battaglia continua: ogni 15 s il resoconto, fino a 3 minuti
		static float NextLog = 75.f;
		if (TestTime > NextLog) { NextLog += 15.f; Log(*FString::Printf(TEXT("a %.0f s"), TestTime)); }
		if (TestTime > 110.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeGalaxy5"), true, false); TestStep = 12; }
	}
	else if (TestStep == 12 && TestTime > 112.f) { FGenericPlatformMisc::RequestExit(false); }
}
