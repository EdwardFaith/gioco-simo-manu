// EYE IN THE SKY - (Claude di Manu) LA CASA BASE SI GUIDA (chiesto da Simo nella nota 303, regole nella 304).
//
//  - Dal campo, dietro ai mezzi, verso la prua: [F] e l'incrociatore si alza. Costa 20 punti comando. Prima si chiudono le porte.
//  - Finche' vola non e' una casa base: li' non si rinasce e non escono uomini. Le trincee gia' prese restano.
//  - Vola basso, o cammina per terra come un carro immenso (Terra/EyeSkyWar, UpdateCommand di Simo). Gli scudi delle citta' lo fermano,
//    la contraerea nemica lo colpisce.
//  - [F] in volo: si posa li' davanti, con le regole di sempre (lontano dalla citta' e dalla contraerea, in piano, all'asciutto).
//    Se li' non si puo', un altro [F] entro quattro secondi lo riporta dov'era.
//  - Se chi guida muore o esce dal gioco torna da solo dov'era. I buchi e i pezzi rotti se li porta dietro.
// Chi guida lo muove sul suo computer e manda dov'e' dieci volte al secondo; chi ospita lo scrive in FEyeNetBase (Fly, Yaw), e da li' lo
// vedono tutti, anche da un altro pianeta.
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	/** Quanto dietro al campo si sale, da quanto vicino; il soffitto (sul suolo), fin dove si puo' andare, la portata della contraerea. */
	constexpr float HelmBack = 1500.f, HelmReach = 420.f, Ceiling = 110000.f, FlakReach = 38000.f, DoorTime = 6.f;
	constexpr double Leash = 600000.0;

	int32 IdOf(const AEyeSurvivor* P) { const APlayerState* S = P ? P->GetPlayerState() : nullptr; return S ? S->GetPlayerId() : -2; }

	double GBackAt = -1.0;   // fino a quando un altro [F] la riporta dov'era (l'orologio del mondo)
	float GFlakT = 0.f;
}

float EyeFrontline::LandingTime(const FEyeNetBase& B)
{
	return B.bHop ? FMath::Clamp((float)FVector::Dist2D(B.Fly, B.At) / 9000.f, 8.f, LandTime) : LandTime;
}

FVector EyeFrontline::HelmSpot(const UObject* Ctx, const FEyeNetBase& B)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	if (!L || !L->Cities.IsValidIndex(B.City)) { return B.At; }
	return FVector(B.At) - (L->Cities[B.City].Center() - FVector(B.At)).GetSafeNormal2D() * HelmBack;
}

// ----------------------------------------------------------------------
// Chi ospita
// ----------------------------------------------------------------------
void AEyeWar::BaseReturn(FEyeNetConquest& S, FEyeNetBase& B)
{
	if (FVector(B.Fly).IsZero()) { B.Fly = FVector(B.At) + FVector(0.f, 0.f, 8000.f); }
	B.State = 0;
	B.bHop = 1;
	B.Born = S.Clock;
}

bool AEyeWar::BasePiloted(const FEyeNetBase& B, const TArray<AEyeSurvivor*>& Who) const
{
	for (const AEyeSurvivor* P : Who) { if (P && !P->IsDead() && IdOf(P) == B.Pilot) { return true; } }
	return false;
}

void AEyeWar::BaseOrder(AEyeSurvivor* By, uint8 Order, const FVector& At, const FVector& From, int32 Arg)
{
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!By || !N || EyeNet::IsClient(this)) { return; }
	const int32 F = By->GetFaction(), Id = IdOf(By);
	FEyeNetConquest& S = N->Conquest;
	FEyeNetBase* B = S.Bases.FindByPredicate([&](const FEyeNetBase& O) { return O.Side == F && O.City * 2 + O.Slot == Arg; });
	if (!B) { return; }
	if (Order == EyeGeneral::BaseFly)
	{
		// (Claude delle costruzioni) al campo, o dentro la nave-citta': la plancia e' anche a 300 m dal campo, e chi entra restava a terra
		bool bNear = FVector::Dist2D(By->GetActorLocation(), B->At) <= 5000.f;
		if (const AEyeSkyWar* Sky = AEyeSkyWar::Get(this); Sky && !bNear && FVector::Dist2D(By->GetActorLocation(), B->At) < 60000.f)
		{
			for (int32 k = 0; k < Sky->NumCapitals() && !bNear; ++k) { bNear = Sky->IsBase(k) && Sky->GetCapitalSide(k) == F && FVector::Dist2D(By->GetActorLocation(), Sky->GetCapitalCenter(k)) < EyeCruiserTown::Radius(F) * EyeTerra::VoxelSize; }
		}
		if (B->State != 1 || !bNear) { return; }
		B->State = 3;
		B->Pilot = Id;
		B->bHop = 0;
		B->Fly = FVector::ZeroVector;
		B->Born = S.Clock;
		Announce(FString::Printf(TEXT("LA CASA BASE DEI %s SI ALZA IN VOLO: FINCHE' NON SI POSA LI' NON SI RINASCE"), SideName(F)), B->At, 250000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeCasaBase: l'incrociatore %d dei %s si alza, lo guida %d"), B->Slot + 1, SideName(F), Id);
		return;
	}
	if (B->State != 3 || B->Pilot != Id) { return; }
	B->Fly = From;
	if (Order == EyeGeneral::BaseBack) { BaseReturn(S, *B); return; }
	const FEyeNetBase Hop = *B;
	FString Why;
	if (!LandBase(S, F, At, FString(), &Why, &Hop) && By->IsLocallyControlled()) { By->ShowMessage(Why, 3.f, true); }
}

void AEyeWar::BaseMove(const AEyeSurvivor* By, const FVector& Pos, float Yaw)
{
	AEyeNetState* N = AEyeNetState::Get(this);
	const int32 Id = IdOf(By);
	if (!N || !By || EyeNet::IsClient(this)) { return; }
	for (FEyeNetBase& B : N->Conquest.Bases)
	{
		if (B.State != 3 || B.Pilot != Id || PlanetAtWorld(Pos.X) != PlanetAtWorld(B.At.X)) { continue; }
		B.Fly = Pos;
		B.Yaw = Yaw;
	}
}

void AEyeTerraController::Server_BaseMove_Implementation(FVector_NetQuantize Pos, float Yaw)
{
	if (AEyeWar* W = AEyeWar::Get(this)) { W->BaseMove(Cast<AEyeSurvivor>(GetPawn()), Pos, Yaw); }
}

// ----------------------------------------------------------------------
// Tutti i computer
// ----------------------------------------------------------------------
const FEyeNetBase* AEyeSkyWar::NetBase(int32 i) const
{
	const AEyeNetState* N = AEyeNetState::Get(this);
	if (!N || !Capitals.IsValidIndex(i) || !Capitals[i].bBase) { return nullptr; }
	const FEyeCapital& C = Capitals[i];
	return N->Conquest.Bases.FindByPredicate([&](const FEyeNetBase& B) { return B.City == C.BaseCity && B.Side == C.Side && B.Slot == C.BaseSlot && B.State != 2; });
}

/** L'ordine di chi sta qui: subito se ospita lui, se no lo manda. */
void AEyeSkyWar::OrderBase(int32 i, uint8 Order, const FVector& At)
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const FEyeCapital& C = Capitals[i];
	const FVector From = C.Root ? C.Root->GetComponentLocation() : C.BaseRest;
	const int32 Arg = C.BaseCity * 2 + C.BaseSlot;
	if (!Me) { return; }
	if (EyeNet::IsClient(this)) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_General(Order, At, From, Arg, (uint8)C.Side); } }
	else if (AEyeWar* War = AEyeWar::Get(this)) { War->BaseOrder(Me, Order, At, From, Arg); }
}

/** Ogni fotogramma, dopo PrepareBases: chi sale, chi scende, le porte. */
void AEyeSkyWar::DriveBases(float Dt)
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	AEyeWar* War = AEyeWar::Get(this);
	DriveTest(Dt);
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		const FEyeNetBase* B = NetBase(i);
		const bool bWantOpen = B && B->State == 1 && C.bTouched;
		// (Claude delle costruzioni) la nave-citta' ci mette 14-15 secondi ad aprirsi, la meta' a chiudersi
		C.Parts.Open = FMath::FInterpConstantTo(C.Parts.Open, bWantOpen ? 1.f : 0.f, Dt, C.Town ? (bWantOpen ? 1.f : 2.f) / EyeCruiserTown::OpenTime(C.Side) : 1.f / DoorTime);
		if (!B || !C.Root || C.bSinking || !Me) { continue; }
		const int32 Id = IdOf(Me);
		if (CommandCap == i)
		{
			if (B->State == 1 || B->Pilot != Id) { EndDrive(i); }
			continue;
		}
		if (Me->IsDead()) { continue; }
		// l'ha deciso chi ospita: si parte
		if (B->State == 3 && B->Pilot == Id && C.DriveBorn != B->Born && CommandCap < 0 && !Seating.IsValid())
		{
			C.DriveBorn = B->Born;
			StartDrive(i, Me);
			continue;
		}
		// al posto di guida: dietro ai mezzi, verso la prua
		if (B->State != 1 || !C.bTouched || C.Side != (int32)Me->GetFaction() || Me->IsRiding() || Me->IsInMenu() || CommandCap >= 0 || !War) { continue; }
		// (Claude delle costruzioni) si guida anche dalla poltrona in plancia, dentro la nave aperta
		if (!TownSeat(i, Me) && (FVector::Dist2D(Me->GetActorLocation(), EyeFrontline::HelmSpot(this, *B)) > HelmReach || FMath::Abs(Me->GetActorLocation().Z - B->At.Z) > 1500.f)) { continue; }
		Me->ShowMessage(FString::Printf(TEXT("[F] GUIDA L'INCROCIATORE (%.0f PUNTI COMANDO, NE HAI %d)"), EyeFrontline::FlyCost, FMath::FloorToInt(War->GetCP())), 0.4f);
		const APlayerController* PC = Cast<APlayerController>(Me->GetController());
		if (PC && PC->WasInputKeyJustPressed(EKeys::F)) { BoardBase(i); }
	}
}

/** Prova in due (-EyeGuidaTest): chi entra guida la sua casa base, chi ospita guarda se la vede volare e tornare. */
void AEyeSkyWar::DriveTest(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeGuidaTest"));
	AEyeSurvivor* Me = bOn ? EyeNet::LocalSurvivor(this) : nullptr;
	if (!Me) { return; }
	static int32 Step = 0, Idx = -1, Wrong = 0;
	static float T = 0.f;
	static FVector A = FVector::ZeroVector;
	T += Dt;
	auto Say = [](bool b, const FString& M) { Wrong += b ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeGuida: %s %s"), b ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Go = [&]() { ++Step; T = 0.f; if (Step == 9) { UE_LOG(LogTemp, Display, TEXT("EyeGuida: FINE, %d sbagliati"), Wrong); } };
	if (Idx < 0)
	{
		for (int32 i = 0; i < Capitals.Num() && Idx < 0; ++i)
		{
			const FEyeNetBase* O = NetBase(i);
			if (!O) { continue; }
			if (EyeNet::IsClient(this) ? (O->State == 1 && Capitals[i].bTouched && Capitals[i].Side == (int32)Me->GetFaction() && T > 25.f && FVector::Dist2D(Me->GetActorLocation(), O->At) < 60000.f) : (O->State == 3 && !FVector(O->Fly).IsZero())) { Idx = i; }
		}
		if (Idx < 0) { return; }
		A = Capitals[Idx].BaseRest;
		T = 0.f;
		if (!EyeNet::IsClient(this)) { Step = 5; }
	}
	const FEyeNetBase* B = NetBase(Idx);
	const FVector Ship = GetCapitalCenter(Idx);
	const FEyeCapital& C = Capitals[Idx];
	auto Press = [Me](bool bDown) { if (APlayerController* PC = Cast<APlayerController>(Me->GetController())) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); } };
	{ static int32 Was = -1; if (B && B->State != Was) { Was = B->State; UE_LOG(LogTemp, Display, TEXT("EyeGuida: lo stato della casa base e' %d al passo %d, dopo %.0f s"), Was, Step, T); } }
	switch (Step)
	{
	case 0:
	{
		// (Claude delle costruzioni) dentro la nave-citta': l'ascensore col tasto, poi la poltrona in plancia
		static int32 Sub = 0;
		FTransform X[3];
		const bool bIn = C.Town && C.TownSite.bHull && EyeCruiserTown::CruiserSpot(C.TownSite, EyeCruiserTown::ESpot::LiftDown, 0, X[0]) && EyeCruiserTown::CruiserSpot(C.TownSite, EyeCruiserTown::ESpot::LiftUp, 0, X[1]) && EyeCruiserTown::CruiserSpot(C.TownSite, EyeCruiserTown::ESpot::Helm, 0, X[2]);
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if (Sub == 0) { Me->Teleport(EyeFrontline::HelmSpot(this, *B) + FVector(0.f, 0.f, 100.f)); Sub = 1; T = 0.f; }
		else if (Sub == 1)
		{
			if (T > 90.f) { Say(false, TEXT("la nave-citta' non si apre")); Go(); break; }
			if (T < 5.f || !bIn || !W || W->RenewLeft(X[0].GetLocation(), 6000.0) > 0 || W->GetPendingCount() > 0) { break; }
			UE_LOG(LogTemp, Display, TEXT("EyeGuida: nave-citta' aperta dopo %.0f s"), T);
			Me->Teleport(X[0].GetLocation() + FVector(0.f, 0.f, 20.f)); Sub = 2; T = 0.f;
		}
		else if (Sub == 2) { if (T > 2.f) { Press(true); Sub = 3; T = 0.f; } }
		else if (Sub == 3) { if (T > 1.5f) { Press(false); const double D = FVector::Dist(Me->GetActorLocation(), X[1].GetLocation()); Say(D < 300.0, FString::Printf(TEXT("l'ascensore porta in plancia (a %.1f m dal posto, quota %.0f m)"), D / 100.0, (X[1].GetLocation().Z - X[0].GetLocation().Z) / 100.0)); Me->Teleport(X[2].GetLocation() + FVector(0.f, 0.f, 20.f)); Sub = 4; Go(); } }
		break;
	}
	case 1: if (T > 3.f) { Say(TownSeat(Idx, Me), TEXT("e' alla poltrona, in piedi sul pavimento della plancia")); Press(true); Go(); } break;
	case 2: if (T > 0.5f) { Press(false); } if (T > 2.f && ((B && B->State == 3 && IsCommanding(Me)) || T > 25.f)) { Say(B && B->State == 3 && IsCommanding(Me), TEXT("[F] dalla poltrona: chi ospita dice di si' e la guida lui")); DebugCommandUp(1.f); DebugCommandInput(1.f, 0.1f, false); Go(); } break;
	case 3:
		if (T < 22.f) { break; }
		Say(B && FVector::Dist2D(Ship, A) > 10000.f && FVector::Dist(Ship, B->Fly) < 6000.f, FString::Printf(TEXT("vola: %.0f m, e gli altri lo sanno a %.0f m"), FVector::Dist2D(Ship, A) / 100.0, B ? FVector::Dist(Ship, B->Fly) / 100.0 : -1.0));
		DebugCommandUp(0.f); DebugCommandInput(0.f, 0.f, false);
		LeaveCommand();
		Go();
		break;
	case 4: if (T > 4.f && B && (B->State == 1 || T > 40.f)) { Say(B->State == 1 && !Me->IsRiding() && FVector::Dist2D(Ship, A) < 500.f, FString::Printf(TEXT("lasciata, torna dov'era (stato %d, a bordo %d, a %.0f m)"), (int32)B->State, Me->IsRiding() ? 1 : 0, FVector::Dist2D(Ship, A) / 100.0)); Step = 8; Go(); } break;
	case 5:
	{
		// il punto piu' lontano visto da qui, e di quanto la nave disegnata sta indietro rispetto a quello che dice la rete
		static double Far = 0.0, Lag = 1e9;
		if (B && B->State == 3 && FVector::Dist2D(Ship, A) > Far) { Far = FVector::Dist2D(Ship, A); Lag = FVector::Dist(Ship, B->Fly); }
		if ((B && B->State == 1 && T > 3.f) || T > 60.f) { Say(Far > 8000.0 && Lag < 6000.0, FString::Printf(TEXT("chi ospita vede volare la casa base dell'altro: %.0f m, indietro di %.0f"), Far / 100.0, Lag / 100.0)); Go(); }
		break;
	}
	case 6: if (B && B->State == 1 && T > 3.f) { Say(FVector::Dist2D(Ship, A) < 500.f, TEXT("e la vede tornare a terra")); Step = 8; Go(); } break;
	default: break;
	}
}

/** Vero se l'ordine e' partito (servono i punti comando). */
bool AEyeSkyWar::BoardBase(int32 i)
{
	AEyeWar* War = AEyeWar::Get(this);
	const FEyeNetBase* B = NetBase(i);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!War || !B || !Me || B->State != 1 || Capitals[i].Side != (int32)Me->GetFaction()) { return false; }
	if (!War->PayCP(EyeFrontline::FlyCost)) { Me->ShowMessage(FString::Printf(TEXT("SERVONO %.0f PUNTI COMANDO"), EyeFrontline::FlyCost), 2.5f, true); return false; }
	OrderBase(i, EyeGeneral::BaseFly, B->At);
	return true;
}

void AEyeSkyWar::StartDrive(int32 i, AEyeSurvivor* P)
{
	FEyeCapital& C = Capitals[i];
	C.bHeld = false;
	C.HeldPos = C.BaseRest;
	C.HeldRot = FRotator(0.f, C.BaseYaw, 0.f);
	CommandCap = i;
	Commander = P;
	CmdSpeed = 0.f;
	CmdFire = 1.5f;
	bCmdTank = true;   // parte da terra: niente avviso del carro
	CmdSendT = 0.f;
	GBackAt = -1.0;
	P->SetRiding(true);
	P->SetView(C.BaseYaw, -12.f);
	P->ShowMessage(TEXT("GUIDI LA CASA BASE: W/S VELOCITA', A/D ROTTA, SPAZIO/CTRL QUOTA, MOUSE GUARDA, CLIC BORDATA, F SI POSA QUI"), 8.f, true);
}

/** Si scende: al campo, se e' a terra. */
void AEyeSkyWar::EndDrive(int32 i)
{
	AEyeSurvivor* P = Commander.Get();
	CommandCap = -1;
	Commander.Reset();
	CmdSpeed = 0.f;
	bCmdTank = false;
	if (!P) { return; }
	P->SetRiding(false);
	P->SetSeatCam(false);
	if (P->IsDead()) { return; }
	const FEyeNetBase* B = NetBase(i);
	if (!B || B->State != 1) { P->PodToGround(); return; }
	const FVector H = EyeFrontline::HelmSpot(this, *B);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FVector At = FMath::Lerp(FVector(B->At), H, 0.5);
	At.Z = W && W->IsGeneratedAt(At) ? W->GroundZ(At) + 4.f : B->At.Z + 300.f;
	P->Teleport(At);
	P->SetView(Capitals[i].BaseYaw, -4.f);
	P->ShowMessage(TEXT("LA CASA BASE E' A TERRA"), 3.f, true);
}

/** [F] in volo: si posa qui davanti; se non si puo', un altro F la riporta dov'era. */
bool AEyeSkyWar::AskLand(int32 i, FString* Out)
{
	FEyeCapital& C = Capitals[i];
	AEyeSurvivor* P = Commander.Get();
	const FLayout* L = EyeConquest::Get(this);
	const FEyeNetBase* B = NetBase(i);
	if (!P || !L || !B || B->State != 3) { return false; }
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < GBackAt) { GBackAt = -1.0; OrderBase(i, EyeGeneral::BaseBack, B->At); return true; }
	const FVector Pos = C.Root->GetComponentLocation();
	int32 City = -1;
	FVector At;
	FString Why;
	EyeFrontline::LandingSpot(this, C.Side, Pos, City, At, &Why);   // quale citta' ha davanti
	if (City >= 0)
	{
		const FVector To = (L->Cities[City].Center() - Pos).GetSafeNormal2D();
		if (EyeFrontline::LandingSpot(this, C.Side, Pos + To * ((C.Town ? EyeCruiserTown::Radius(C.Side) * VoxelSize : C.Hull.Max.X) + 4500.0), City, At, &Why)) { OrderBase(i, EyeGeneral::BaseLand, At); return true; }
	}
	if (Out) { *Out = Why; }
	GBackAt = Now + 4.0;
	P->ShowMessage(Why + TEXT("  [F] TORNA DOV'ERA"), 4.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("empty"), 0.5f, 0.8f); }
	return false;
}

/** I limiti di chi la guida: le porte, il soffitto, il pianeta, gli scudi, la contraerea. */
void AEyeSkyWar::LimitBase(float Dt, FEyeCapital& C, const FVector& Old)
{
	AEyeSurvivor* P = Commander.Get();
	const FLayout* L = EyeConquest::Get(this);
	if (C.Parts.Open > 0.02f)
	{
		C.HeldPos = C.BaseRest;
		C.HeldRot = FRotator(0.f, C.BaseYaw, 0.f);
		CmdSpeed = 0.f;
		if (P) { P->ShowMessage(C.Town ? TEXT("LA NAVE SI RICHIUDE") : TEXT("SI CHIUDONO LE PORTE"), 0.4f); }
		return;
	}
	if (PlanetAtWorld(C.HeldPos.X) != PlanetAtWorld(C.BaseRest.X) || FVector::Dist2D(C.HeldPos, C.BaseRest) > Leash)
	{
		if (FVector::DistSquared2D(C.HeldPos, C.BaseRest) > FVector::DistSquared2D(Old, C.BaseRest)) { C.HeldPos.X = Old.X; C.HeldPos.Y = Old.Y; CmdSpeed = 0.f; if (P) { P->ShowMessage(TEXT("PIU' LONTANO NON SI PUO': POSALA E CHIAMANE UN'ALTRA"), 0.6f); } }
	}
	C.HeldPos.Z = FMath::Min(C.HeldPos.Z, FMath::Max(Old.Z, CapGround(C, C.HeldPos, C.HeldRot.Yaw) + C.Parts.GroundOff + Ceiling));
	// gli scudi: prua, centro e poppa non entrano
	const FVector Fw = FRotator(0.f, C.HeldRot.Yaw, 0.f).Vector();
	const float Half = FMath::Max(2500.f, (float)C.Hull.GetExtent().Y * 0.6f);
	for (const float Off : { (float)C.Hull.Max.X * 0.85f, 0.f, (float)C.Hull.Min.X * 0.85f })
	{
		const FVector A = Old + Fw * Off, B0 = C.HeldPos + Fw * Off;
		FVector To = B0, N;
		if (!EyeCityShield::Wall(this, A, To, Half, C.Side, true, &N)) { continue; }
		C.HeldPos += FVector(To.X - B0.X, To.Y - B0.Y, 0.0);
		CmdSpeed *= 0.5f;
		if (P) { P->ShowMessage(TEXT("LO SCUDO DELLA CITTA' FERMA L'INCROCIATORE: ROMPETE IL NUCLEO"), 1.5f, true); }
	}
	// la contraerea: ogni secondo sparano quelle nemiche vicine
	GFlakT -= Dt;
	if (GFlakT > 0.f || !L) { return; }
	GFlakT = 1.f;
	const int32 Pl = PlanetAtWorld(C.HeldPos.X);
	if (!L->PlanetCities.IsValidIndex(Pl)) { return; }
	int32 Shots = 0;
	for (const int32 c : L->PlanetCities[Pl])
	{
		if (FVector::Dist2D(L->Cities[c].Center(), C.HeldPos) > L->Cities[c].BattleRadius() + FlakReach) { continue; }
		for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints && Shots < 3; ++p)
		{
			const int32 Own = PointOwner(this, p);
			if (Own < 0 || Own > 2 || Own == C.Side || !HasFlak(*L, p) || FlakHP(this, p) <= 0) { continue; }
			const FVector Gun = L->Points[p].BarracksFeet() + FVector(0.f, 0.f, 1500.f);
			if (FVector::Dist(Gun, C.HeldPos) > FlakReach) { continue; }
			FVector Hit;
			const FVector Aim = C.HeldPos + FVector(FMath::FRandRange(-8000.f, 8000.f), FMath::FRandRange(-2500.f, 2500.f), 0.f);
			if (!RayHit(Gun, (Aim - Gun).GetSafeNormal(), FlakReach * 1.3f, Hit)) { continue; }
			++Shots;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(Hit, 700.f); }
			TakeShot(Hit, true, 500.f);
		}
	}
	if (Shots > 0 && P) { P->ShowMessage(TEXT("LA CONTRAEREA CI COLPISCE: ALLONTANATI"), 1.2f, true); }
}

/** La vista di chi guida: da fuori, dietro e sopra, gira col mouse (in volo e mentre si posa). */
void AEyeSkyWar::RideCam(const FEyeCapital& C, const FVector& Pos, const FRotator& Rot)
{
	AEyeSurvivor* P = Commander.Get();
	if (!P || P->IsDead()) { return; }
	P->Teleport(Pos + Rot.RotateVector(FVector(C.DeckX, 0.f, C.DeckTop + 400.f)));
	const FVector Dir = P->GetView().Vector();
	P->SetSeatCam(true, Pos - Dir * 90000.f + FVector(0.f, 0.f, 16000.f), true, Dir.Rotation());
}

/** In volo: chi guida la muove e lo dice, gli altri la seguono. */
bool AEyeSkyWar::FlyPose(int32 i, FVector& Pos, FRotator& Rot)
{
	FEyeCapital& C = Capitals[i];
	const FEyeNetBase* B = NetBase(i);
	const float Dt = GetWorld()->GetDeltaSeconds();
	if (!B) { return false; }
	if (CommandCap == i)
	{
		Pos = C.HeldPos;
		Rot = C.HeldRot;
		UpdateCommand(Dt, C, i, Pos, Rot);
		C.FlyPos = Pos;
		C.FlyYaw = Rot.Yaw;
		CmdSendT -= Dt;
		if (CmdSendT <= 0.f && CommandCap == i)
		{
			CmdSendT = 0.1f;
			if (EyeNet::IsClient(this)) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_BaseMove(Pos, Rot.Yaw); } }
			else if (AEyeWar* War = AEyeWar::Get(this)) { War->BaseMove(Commander.Get(), Pos, Rot.Yaw); }
		}
		return true;
	}
	const FVector To = FVector(B->Fly).IsZero() ? C.FlyPos : FVector(B->Fly);
	const float ToYaw = FVector(B->Fly).IsZero() ? C.FlyYaw : B->Yaw;
	C.FlyPos = FMath::VInterpTo(C.FlyPos, To, Dt, 5.f);
	C.FlyYaw += FMath::FindDeltaAngleDegrees(C.FlyYaw, ToYaw) * FMath::Clamp(Dt * 5.f, 0.f, 1.f);
	Pos = C.FlyPos;
	Rot = FRotator(0.f, C.FlyYaw, 0.f);
	return true;
}

/** Si posa da dov'e' (non dall'orbita): un arco basso, girandosi verso la citta'. */
void AEyeSkyWar::HopPose(int32 i, float U, FVector& Pos, FRotator& Rot)
{
	const FEyeCapital& C = Capitals[i];
	const float A = FMath::SmoothStep(0.f, 0.7f, U), Z = FMath::SmoothStep(0.45f, 1.f, U);
	Pos = FMath::Lerp(C.HopFrom, C.BaseRest, A);
	const double Top = FMath::Max(C.HopFrom.Z, C.BaseRest.Z + 6000.0) + FMath::Min(30000.0, FVector::Dist2D(C.HopFrom, C.BaseRest) * 0.15);
	Pos.Z = FMath::Lerp(FMath::Lerp(C.HopFrom.Z, Top, (double)FMath::SmoothStep(0.f, 0.35f, U)), C.BaseRest.Z, (double)Z);
	Rot = FRotator(0.f, C.HopYaw + FMath::FindDeltaAngleDegrees(C.HopYaw, C.BaseYaw) * A, 0.f);
	if (CommandCap == i) { RideCam(C, Pos, Rot); }
}
