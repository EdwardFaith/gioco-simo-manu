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
// e dalla mappa (M, la galassia): l'OFFENSIVA su una citta' qualsiasi.
// BLOC MAIUSC (tenuto) apre la ruota del generale: muovi il mouse sull'ordine e lascia il tasto.
// Chi e' entrato in una partita manda gli ordini a chi ospita (Server_General).
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSfx.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "UnrealClient.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr int32 ReinforceTroops = 24;
	constexpr int32 TankTroops = 10;   // due carri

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
	default: return 0.f;
	}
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
	case Offensive: return TEXT("OFFENSIVA");
	default: return TEXT("?");
	}
}

int32 AEyeWar::TestMapPage = -1;

float AEyeWar::GetMaxCP() const { return 100.f; }

float AEyeWar::GetCPRate() const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const FEyeNetConquest* S = ConquestOf(this);
	if (!Me || !S) { return 0.5f; }
	int32 N = 0;
	for (uint8 O : S->Owners) { N += O == Me->GetFaction() ? 1 : 0; }
	// PIU' BASI = PIU' SUPPORTO: mezzo punto al secondo, piu' un po' per ogni punto della fazione
	return FMath::Min(0.5f + 0.04f * N, 4.f);
}

bool AEyeWar::IsGeneralWheelOpen(const UObject* Ctx)
{
	const AEyeWar* W = Get(Ctx);
	return W && W->bWheel;
}

void AEyeWar::UpdateGeneral(float Dt, AEyeSurvivor* Me)
{
	OrderFlash = FMath::Max(0.f, OrderFlash - Dt);
	if (!Me || Me->IsDead() || !EyeConquest::IsRunning(this))
	{
		bWheel = false;
		WheelPick = -1;
		return;
	}
	CP = FMath::Min(GetMaxCP(), CP + GetCPRate() * Dt);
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
		return;
	}
	// i tasti
	static const FKey Keys[9] = { EKeys::F1, EKeys::F2, EKeys::F3, EKeys::F4, EKeys::F5, EKeys::F6, EKeys::F7, EKeys::F8, EKeys::F9 };
	for (int32 k = 0; k < 9; ++k)
	{
		if (PC->WasInputKeyJustPressed(Keys[k])) { IssueOrder((uint8)k); }
	}
	// LA RUOTA (Bloc Maiusc tenuto): 9 ordini attorno, il mouse sceglie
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
			WheelPick = FMath::RoundToInt(A / (2.f * PI / 9.f)) % 9;
		}
		else { WheelPick = -1; }
	}
	else if (bWheel)
	{
		bWheel = false;
		if (WheelPick >= 0) { IssueOrder((uint8)WheelPick); }
		WheelPick = -1;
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
	const float Cost = EyeGeneral::Cost(Order);
	if (CP < Cost)
	{
		Me->ShowMessage(FString::Printf(TEXT("%s: SERVONO %d PUNTI COMANDO (NE HAI %d)"), EyeGeneral::Name(Order), FMath::RoundToInt(Cost), FMath::FloorToInt(CP)), 2.5f);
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
	const FVector From = Me->GetActorLocation();
	// controlli (anche chi ospita li rifa')
	if (Order == EyeGeneral::Reinforce && S->Reserve.IsValidIndex(F) && S->Reserve[F] < ReinforceTroops)
	{
		Me->ShowMessage(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA: CONQUISTA PIU' PUNTI"), 3.f);
		return false;
	}
	if (Order == EyeGeneral::Tanks && S->Reserve.IsValidIndex(F) && S->Reserve[F] < TankTroops)
	{
		Me->ShowMessage(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA: CONQUISTA PIU' PUNTI"), 3.f);
		return false;
	}
	if (Order == EyeGeneral::Assault)
	{
		Arg = CityAt(this, From, 25000.f);
		if (Arg < 0) { Me->ShowMessage(TEXT("ASSALTO: DEVI ESSERE IN UNA CITTA' (O VICINO)"), 3.f); return false; }
		if (CityOwner(this, Arg) == F) { Me->ShowMessage(TEXT("QUESTA CITTA' E' GIA' VOSTRA"), 3.f); return false; }
		if (S->Reserve.IsValidIndex(F) && S->Reserve[F] < 60) { Me->ShowMessage(TEXT("LA RISERVA DELLA FAZIONE E' TROPPO PICCOLA PER UN ASSALTO"), 3.f); return false; }
	}
	if (Order == EyeGeneral::Offensive)
	{
		const FLayout* L = EyeConquest::Get(this);
		if (!L || !L->Cities.IsValidIndex(Arg)) { return false; }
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
	AEyeNetState* NS = AEyeNetState::Get(this);
	const bool bNet = NS && EyeNet::IsNet(this);
	auto Tell = [By](const FString& Msg)
	{
		if (By && By->IsLocallyControlled()) { By->ShowMessage(Msg, 3.f); }
	};
	switch (Order)
	{
	case EyeGeneral::Follow:
	{
		const int32 N = H->Command(By, F, Order, At);
		Tell(N > 0 ? FString::Printf(TEXT("SEGUITEMI! %d SQUADRE AI TUOI ORDINI"), N) : FString(TEXT("NESSUNA SQUADRA VICINA: CHIAMA I RINFORZI (F5)")));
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
		const int32 Troops = bTanks ? TankTroops : ReinforceTroops;
		if (!S->Reserve.IsValidIndex(F) || S->Reserve[F] < Troops) { Tell(TEXT("LA RISERVA DELLA FAZIONE E' VUOTA")); break; }
		S->Reserve[F] -= Troops;
		// arrivano nella citta' dove sei: da adesso sono truppe di quella battaglia (restano anche quando te ne vai)
		const int32 City = CityAt(this, From, 25000.f);
		if (City >= 0 && S->Garrison.IsValidIndex(City * Sides + F))
		{
			S->Garrison[City * Sides + F] = (uint16)FMath::Min(65000, (int32)S->Garrison[City * Sides + F] + Troops);
		}
		const FVector Fwd = By ? By->GetActorForwardVector().GetSafeNormal2D() : FVector::ForwardVector;
		H->DropIn(City, F, bTanks ? 0 : Troops, bTanks ? 2 : 0, From + Fwd * 1200.f, By);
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
		bool bGoing = false;
		for (const FEyeNetOffensive& O : S->Offensives) { bGoing |= O.Faction == F && O.City == Arg; }
		if (!bGoing && S->Reserve[F] >= 60)
		{
			Launch(*S, F, Arg, FMath::Clamp(S->Reserve[F] * 6 / 10, 60, 700), true);
			// l'assalto ordinato sul posto arriva subito (le navi sono gia' in orbita)
			S->Offensives.Last().Arrive = S->Clock + 12.f;
		}
		S->Order[F] = Arg;
		Announce(FString::Printf(TEXT("%s ORDINA L'ASSALTO A %s!"), *GeneralName(By), *L->Cities[Arg].Name));
		break;
	}
	case EyeGeneral::Offensive:
	{
		if (!L->Cities.IsValidIndex(Arg)) { break; }
		if (CityOwner(this, Arg) == F) { Tell(TEXT("QUELLA CITTA' E' GIA' VOSTRA")); break; }
		S->Order[F] = Arg;
		Announce(FString::Printf(TEXT("%s: LA PROSSIMA OFFENSIVA DEI %s SARA' SU %s (%s)"), *GeneralName(By), SideName(F), *L->Cities[Arg].Name, *Planet(L->Cities[Arg].Planet).Name));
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
	// la fazione e' quella del giocatore (non quella scritta nel messaggio)
	W->ServerOrder(P, Order, At, From, Arg, P->GetFaction());
	(void)Faction;
}

// ----------------------------------------------------------------------
// -EyeGalaxyTest: una battaglia vera vicino a casa, gli ordini, le foto
// ----------------------------------------------------------------------
void AEyeWar::UpdateTest(float Dt, AEyeSurvivor* Me)
{
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeGalaxyTest"));
	if (!bTest || !Me) { return; }
	TestTime += Dt;
	const FLayout* L = EyeConquest::Get(this);
	FEyeNetConquest* S = ConquestOf(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !S || S->Owners.Num() == 0) { return; }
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
