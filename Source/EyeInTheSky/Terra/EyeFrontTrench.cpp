// EYE IN THE SKY - (Claude di Manu) IL CORRIDOIO DELLA GUERRA INFINITA: le trincee fra il proprio campo e la citta'.
//
// La citta' puo' essere dei predoni (solo caserme) o di una fazione (nucleo e scudo): il corridoio c'e' sempre.
// Regola di Manu: il nucleo si puo' rompere sempre (a piedi si passa dallo scudo, giocatori e soldati; mezzi, incrociatori, colossi e mostri no), ma il corridoio serve ad ARRIVARCI con le risorse.
// Ogni fazione ha il suo, tre linee dal campo alla cupola, da prendere in ordine. A ogni linea presa:
//  - i giocatori ci rinascono e i rinforzi partono da li' (AEyeHorde::Commander, EyeFrontline::ForwardBase);
//  - arriva un carro armato, parcheggiato dietro i sacchi, fuori dallo scudo (se si perde, il prossimo lo porta un convoglio: EyeConvoy).
// Quando il nucleo cade tutto quello che si e' portato avanti entra in citta'. Chi tiene la citta' puo' riprendersi l'ultima linea.
// Decide chi ospita; quante linee ha ogni fazione sta in FEyeNetFrontline (Line, LineP).
#include "Terra/EyeFrontline.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float LineReach = 1900.f;     // chi conta per prendere una linea
	constexpr float GrabTime = 12.f, DropTime = 20.f;   // (TakeTime e' gia' di AEyeWar: vale 90)
	constexpr float PushEvery = 150.f;      // ogni quanto chi tiene la citta' prova a riprendersi una linea

	struct FTrench
	{
		TWeakObjectPtr<UWorld> World;
		int32 Round = -1;
		float PushT = PushEvery;
		TMap<int32, float> P;               // quanto manca alla linea (chiave: citta' * 3 + fazione)
		TMap<int32, int32> Guards;          // le linee dove la guarnigione c'e' gia' stata (bit k)
		TMap<int32, TWeakObjectPtr<AEyeVehicle>> Tanks;
		int32 Seen[3] = { -1, -1, -1 };     // per i messaggi di questo computer
		int32 SeenCity = -1;
	};
	FTrench& Trench(const UObject* Ctx)
	{
		static FTrench D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FTrench(); D.World = Ctx->GetWorld(); }
		return D;
	}
}

int32 EyeFrontline::Lines(const UObject* Ctx, int32 Side, int32 City)
{
	const FEyeNetFrontline* S = State(Ctx);
	if (S && City >= 0 && City != S->City) { const FEyeNetBase* B = BaseIn(Ctx, City, Side, 0, true); return B ? FMath::Clamp((int32)B->Lines, 0, NumLines) : 0; }   // un altro pianeta: il corridoio e' del suo incrociatore
	return S && Side >= 0 && Side < 3 ? FMath::Clamp((int32)(Side == 0 ? S->Line0 : (Side == 1 ? S->Line1 : S->Line2)), 0, NumLines) : 0;
}

int32 EyeFrontline::LineProgress(const UObject* Ctx, int32 Side, int32 City)
{
	const FEyeNetFrontline* S = State(Ctx);
	if (S && City >= 0 && City != S->City) { const FEyeNetBase* B = BaseIn(Ctx, City, Side, 0, true); return B ? (int32)B->LineP : 0; }
	return S && Side >= 0 && Side < 3 ? (int32)(Side == 0 ? S->LineP0 : (Side == 1 ? S->LineP1 : S->LineP2)) : 0;
}

bool EyeFrontline::Besieging(const UObject* Ctx, int32 Side, int32 City)
{
	const FEyeNetFrontline* S = State(Ctx);
	return S && Side >= 0 && Side < 3 && CityGovernor(Ctx, City >= 0 ? City : S->City) != Side;   // (regola di Manu) le trincee servono sempre, anche contro i predoni che non hanno scudo
}

FVector EyeFrontline::ForwardBase(const UObject* Ctx, int32 Side, int32 City)
{
	const FGraph* G = City >= 0 ? GraphOf(Ctx, City) : Graph(Ctx);
	if (!G || Side < 0 || Side > 2 || !G->Has[Side]) { return FVector::ZeroVector; }
	const int32 N = Lines(Ctx, Side, City);
	return N > 0 ? G->Line[Side][N - 1] : G->Camp[Side];
}

bool EyeFrontline::GiveTank(const UObject* Ctx, int32 City, int32 Side, int32 K, AEyeVehicle* V)
{
	if (!V || V->IsWrecked()) { return false; }
	FTrench& D = Trench(Ctx);
	TWeakObjectPtr<AEyeVehicle>& Slot = D.Tanks.FindOrAdd((City * 3 + Side) * 3 + K);
	const FGraph* G = GraphOf(Ctx, City);
	if (Slot.IsValid() && !Slot->IsWrecked() && G && FVector::Dist2D(Slot->GetActorLocation(), G->Line[Side][K]) < 7500.f) { return false; }
	if (Slot.IsValid() && Slot->IsWrecked()) { Slot->Destroy(); }
	Slot = V;
	return true;
}

/** Una volta al secondo, chi ospita. */
void AEyeWar::TrenchTick(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who)
{
	using namespace EyeFrontline;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !N || !H || !W) { return; }
	FEyeNetFrontline& F = N->Frontline;
	FTrench& D = Trench(this);
	if (D.Round != F.Round)
	{
		D.Round = F.Round;
		D.PushT = PushEvery;
		for (int32 s = 0; s < 3; ++s) { D.P.Remove(F.City * 3 + s); D.Guards.Remove(F.City * 3 + s); for (int32 k = 0; k < NumLines; ++k) { D.Tanks.Remove((F.City * 3 + s) * 3 + k); } }
	}
	// (Claude di Manu) tutti i corridoi: i tre del fronte, e uno per ogni incrociatore atterrato su un altro pianeta (dove c'e' qualcuno a combattere)
	struct FWay { int32 City, Side; uint8* Num; int16* Net; };
	TArray<FWay, TInlineAllocator<8>> Ways;
	if (F.Stage != Pause) { for (int32 s = 0; s < 3; ++s) { Ways.Add({ F.City, s, s == 0 ? &F.Line0 : (s == 1 ? &F.Line1 : &F.Line2), s == 0 ? &F.LineP0 : (s == 1 ? &F.LineP1 : &F.LineP2) }); } }
	for (FEyeNetBase& B : S.Bases) { if (B.City != F.City && B.State == 1 && Live.Contains((int32)B.City) && BaseIn(this, B.City, B.Side, 0, true) == &B) { Ways.Add({ B.City, B.Side, &B.Lines, &B.LineP }); } }
	D.PushT -= 1.f;
	int32 Push = -1;
	if (D.PushT <= 0.f)
	{
		D.PushT = PushEvery;
		TArray<int32> Can;
		for (int32 w = 0; w < Ways.Num(); ++w) { if (Ways[w].Side != CityGovernor(this, Ways[w].City) && *Ways[w].Num > 0) { Can.Add(w); } }
		if (Can.Num() > 0) { Push = Can[FMath::RandHelper(Can.Num())]; }
	}
	for (int32 w = 0; w < Ways.Num(); ++w)
	{
		const int32 City = Ways[w].City, s = Ways[w].Side, WayKey = City * 3 + s;
		const FGraph* G = GraphOf(this, City);
		if (!G || !G->Has[s]) { continue; }
		const int32 Gov = CityGovernor(this, City);
		const float Far = L->Cities[City].BattleRadius() + 60000.f;
		uint8& Num = *Ways[w].Num;
		int16& Net = *Ways[w].Net;
		float& P = D.P.FindOrAdd(WayKey, 0.f);
		int32& Guards = D.Guards.FindOrAdd(WayKey, 0);
		if (s == Gov) { P = 0.f; Net = 0; continue; }
		bool bHuman = false;   // un giocatore dei nostri e' li': si fa prima
		auto Count = [&](int32 k, int32& Us, int32& Them)
		{
			bHuman = false;
			int32 Fi[4], Wo[4];
			H->FightersAndWorkersAt(G->Line[s][k], LineReach, Fi, Wo);
			for (const AEyeSurvivor* A : Who) { if (A && !A->IsDead() && !A->GetDriving() && FVector::Dist2D(A->GetActorLocation(), G->Line[s][k]) < LineReach) { Fi[FMath::Clamp((int32)A->GetFaction(), 0, 2)] += 3; bHuman |= (int32)A->GetFaction() == s; } }
			Us = Fi[s];
			Them = Fi[0] + Fi[1] + Fi[2] + Fi[3] - Us;
		};
		// la guarnigione: una squadra di chi tiene la citta' in ogni linea da prendere; e ogni tanto prova a riprendersi l'ultima persa
		const FVector Out = (G->Camp[s] - G->Line[s][0]).GetSafeNormal2D();
		if (Num < NumLines && !(Guards & (1 << Num)))
		{
			if (H->PostSquad(City, Gov, 8, G->Line[s][Num] - Out * 250.f, G->Camp[s])) { Guards |= 1 << Num; }
		}
		if (Push == w)
		{
			H->PostSquad(City, Gov, 10, G->Line[s][Num - 1] - Out * 3600.f, G->Camp[s], &G->Line[s][Num - 1]);
			UE_LOG(LogTemp, Display, TEXT("EyeTrincea: i %s vanno a riprendersi la linea %d dei %s"), SideName(Gov), (int32)Num, SideName(s));
		}
		// 1. l'ultima presa: se ci sono solo nemici, si perde
		int32 Us = 0, Them = 0;
		bool bLosing = false;
		if (Num > 0)
		{
			Count(Num - 1, Us, Them);
			if (Them >= 3 && Us == 0)
			{
				bLosing = true;
				P = FMath::Min(0.f, P) - 100.f / DropTime;
				if (P <= -100.f)
				{
					P = 0.f;
					--Num;
					Guards |= 1 << Num;   // ce l'hanno gia': sono quelli che l'hanno ripresa
					Announce(FString::Printf(TEXT("I %s PERDONO LA TRINCEA %d DI %d"), SideName(s), Num + 1, NumLines), G->Line[s][Num], Far);
					UE_LOG(LogTemp, Display, TEXT("EyeTrincea: i %s perdono la linea %d"), SideName(s), Num + 1);
				}
			}
			else if (P < 0.f) { P = FMath::Min(0.f, P + 12.f); bLosing = P < 0.f; }
		}
		// 2. la prossima
		if (!bLosing && Num < NumLines)
		{
			Count(Num, Us, Them);
			static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeTrinceaTest"));
			if (bTell && FMath::FloorToInt(S.Clock) % 5 == 0) { UE_LOG(LogTemp, Display, TEXT("EyeTrincea: conto %d linea %d, noi %d loro %d, punto %.1f, ora %.2f, governo %d"), s, Num + 1, Us, Them, P, S.Clock, Gov); }
			if (Us > 0 && Them == 0) { P += 100.f / GrabTime * (bHuman ? 1.f : 0.45f); }
			else if (Us > Them * 2) { P += 40.f / GrabTime * (bHuman ? 1.f : 0.45f); }
			else if (Us == 0) { P = FMath::Max(0.f, P - 6.f); }
			if (P >= 100.f)
			{
				P = 0.f;
				++Num;
				Announce(FString::Printf(TEXT("I %s PRENDONO LA TRINCEA %d DI %d: RINFORZI E CARRI ARRIVANO LI'"), SideName(s), (int32)Num, NumLines), G->Line[s][Num - 1], Far);
				UE_LOG(LogTemp, Display, TEXT("EyeTrincea: i %s prendono la linea %d"), SideName(s), (int32)Num);
			}
		}
		Net = (int16)FMath::RoundToInt(P);
		// 3. i carri parcheggiati: uno per linea presa, dietro i sacchi; un altro due minuti dopo che e' andato
		for (int32 k = 0; k < Num; ++k)
		{
			const int32 Key = WayKey * 3 + k;
			AEyeVehicle* Old = D.Tanks.FindRef(Key).Get();
			const FVector Spot = G->Line[s][k] + Out * 1100.f + FVector(-Out.Y, Out.X, 0.f) * (k % 2 ? -1300.f : 1300.f);
			if (Old && !Old->IsWrecked() && FVector::Dist2D(Old->GetActorLocation(), Spot) < 6000.f) { continue; }
			if (D.Tanks.Contains(Key)) { continue; }   // perso: il prossimo arriva col convoglio (Terra/EyeConvoy.cpp)
			if (!W->IsAreaReady(Spot, 1)) { continue; }
			bool bNear = false;
			for (const AEyeSurvivor* A : Who) { bNear |= A && FVector::Dist2D(A->GetActorLocation(), Spot) < 25000.f; }
			if (!bNear) { continue; }
			AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, FVector(Spot.X, Spot.Y, W->GroundZ(Spot)), (-Out).Rotation().Yaw);
			if (!V) { continue; }
			V->SetFactionLook(s);
			D.Tanks.Add(Key, V);
			UE_LOG(LogTemp, Display, TEXT("EyeTrincea: un carro alla linea %d dei %s"), k + 1, SideName(s));
		}
	}
}

/** Il giocatore di questo computer: la linea presa con lui dentro. */
void EyeFrontline::TrenchLocal(UObject* Ctx, AEyeSurvivor* Me)
{
	const int32 City = Me ? Here(Me) : -1;
	const FGraph* G = City >= 0 ? GraphOf(Ctx, City) : nullptr;
	const int32 F = Me ? (int32)Me->GetFaction() : 3;
	if (!G || F > 2) { return; }
	FTrench& D = Trench(Ctx);
	if (D.SeenCity != City) { D.SeenCity = City; D.Seen[0] = D.Seen[1] = D.Seen[2] = -1; }
	const int32 Now = Lines(Ctx, F, City);
	if (D.Seen[F] >= 0 && Now > D.Seen[F] && !Me->IsDead() && FVector::Dist2D(Me->GetActorLocation(), G->Line[F][Now - 1]) < LineReach * 1.3f)
	{
		GiveHonor(25);
		EyeReward::Show(Ctx, EyeReward::Great, FString::Printf(TEXT("TRINCEA %d DI %d"), Now, NumLines), TEXT("QUI SI RINASCE, QUI ARRIVANO I CARRI"), SideColor(F), 25, TEXT("ONORE"), G->Line[F][Now - 1]);
	}
	D.Seen[F] = Now;
}

// ----------------------------------------------------------------------
// -EyeConquista -EyeConquistaTest -EyeTrinceaTest: il corridoio dall'inizio alla fine
// ----------------------------------------------------------------------
void EyeFrontline::TrenchTest(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static int32 B = 0, Was = 0;
	static float T = 0.f, Tell = 0.f;
	const FGraph* G = Graph(Ctx);
	const FEyeNetFrontline* S = State(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeHorde* H = AEyeHorde::Get(Ctx);
	AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!G || !S || !L || !W || !H || !N) { return; }
	T += Dt;
	Me->bGodMode = true;
	const int32 F = Me->GetFaction(), City = S->City;
	const EyeCityShield::FDome Dome = EyeCityShield::Shape(Ctx, City);
	auto Say = [&](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeTrinceaTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Snap = [](const TCHAR* A) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeTrincea_%s"), A), true, false); };
	auto Look = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Next = [&]() { ++B; T = 0.f; };
	const FVector Out = (G->Camp[F] - G->Line[F][0]).GetSafeNormal2D();
	Tell += Dt;
	if (Tell > 10.f)
	{
		Tell = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeTrinceaTest: passo %d, linee %d %d %d (%d %d %d), nucleo %d, soldati dentro la cupola %d %d %d %d"), B, Lines(Ctx, 0), Lines(Ctx, 1), Lines(Ctx, 2), LineProgress(Ctx, 0), LineProgress(Ctx, 1), LineProgress(Ctx, 2), CoreHP(Ctx, City),
			H->CountInside(City, 0), H->CountInside(City, 1), H->CountInside(City, 2), H->CountInside(City, 3));
	}
	switch (B)
	{
	case 0:
		if (T < 12.f || !W->IsAreaReady(Me->GetActorLocation(), 2)) { return; }
		for (int32 s = 0; s < 3; ++s)
		{
			FString Zs;
			bool bDry = true;
			for (int32 k = -1; k < NumLines; ++k) { const FVector P = k < 0 ? G->Camp[s] : G->Line[s][k]; const float Z = W->GetGen().SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height; bDry &= Z > WaterLevel; Zs += FString::Printf(TEXT(" %.0f"), Z); }
			Say(bDry && EyeCityShield::Depth(Dome, G->Camp[s]) > 1.0 && EyeCityShield::Depth(Dome, G->Line[s][NumLines - 1]) > 1.0, FString::Printf(TEXT("corridoio %d all'asciutto e fuori dalla cupola: campo a %.0f m, ultima linea a %.0f m dal bordo; altezze%s (citta' %d)"),
				s, (FVector::Dist2D(G->Camp[s], Dome.C) - Dome.R) / 100.f, (FVector::Dist2D(G->Line[s][NumLines - 1], Dome.C) - Dome.R) / 100.f, *Zs, L->Cities[City].City.Ground));
		}
		Say(!CityShield(Ctx, City) && !HasCore(Ctx, City) && CityGovernor(Ctx, City) == Neutral && Besieging(Ctx, F), TEXT("la citta' e' dei predoni: niente nucleo e niente scudo, ma le trincee ci sono"));
		{
			// si parte dalla casa base: la zona di sbarco finche' l'incrociatore non e' sceso, poi l'incrociatore
			int32 CampCity = -1; FVector CampAt = G->Camp[F]; float CampYaw = 0.f; bool bUp = false;
			const bool bCamp = EyeFrontline::CampOf(Me, -1, CampCity, CampAt, CampYaw, bUp);
			Say(bCamp && FVector::Dist2D(Me->GetActorLocation(), CampAt) < 3000.f, FString::Printf(TEXT("si parte dalla propria casa base (a %.0f m, dal campo vecchio %.0f m)"), FVector::Dist2D(Me->GetActorLocation(), CampAt) / 100.f, FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) / 100.f));
		}
		Look(G->Line[F][0] + FVector(0.f, 0.f, 200.f));
		Snap(TEXT("1campo"));
		Next();
		break;
	case 1: case 2: case 3:   // le tre linee, una alla volta
	{
		const int32 k = B - 1;
		if (T < 0.5f && Was != B) { Was = B; FVector P = G->Line[F][k] + Out * 700.f; P.Z = W->GroundZ(P) + 60.f; Me->Teleport(P); }
		if (T > 1.f && T < 3.f) { Look(G->Line[F][k] + FVector(0.f, 0.f, 120.f)); }
		if (T > 3.f && Was == B) { Was = 10 + B; Snap(k == 0 ? TEXT("2linea1") : (k == 1 ? TEXT("3linea2") : TEXT("4linea3"))); H->ClearFoes(G->Line[F][k], 3500.f, F); }
		if (Lines(Ctx, F) > k || T > 60.f)
		{
			Say(Lines(Ctx, F) == k + 1, FString::Printf(TEXT("linea %d presa in %.0f s"), k + 1, T));
			TArray<int32> C;
			SpawnChoices(Me, C);
			Say(C.Contains(LineBase - k), FString::Printf(TEXT("ci si rinasce: %s"), *SpawnName(Ctx, LineBase - k)));
			Next();
		}
		break;
	}
	case 4:   // i carri fuori, l'esercito fuori
		if (T > 1.f && T < 25.f) { const FVector Mid = G->Line[F][2] + Out * 2600.f; if (Was != 4) { Was = 4; FVector P = Mid; P.Z = W->GroundZ(P) + 500.f; Me->Teleport(P); } Look(Dome.C + FVector(0.f, 0.f, 3000.f)); }
		if (T > 25.f)
		{
			Snap(TEXT("5davanti"));
			int32 Tanks = 0;
			for (const TPair<int32, TWeakObjectPtr<AEyeVehicle>>& It : Trench(Ctx).Tanks) { const AEyeVehicle* V = It.Value.Get(); Tanks += V && It.Key / 3 == City * 3 + F && EyeCityShield::Depth(Dome, V->GetActorLocation()) > 1.0 ? 1 : 0; }
			Say(Tanks == NumLines, FString::Printf(TEXT("%d carri parcheggiati alle trincee, fuori dalla citta'"), Tanks));
			UE_LOG(LogTemp, Display, TEXT("EyeTrinceaTest: dentro la citta' dei predoni %d dei nostri a piedi, %d carri"), H->CountInside(City, F), H->CountInside(City, F, true));
			// adesso la citta' la prende un'altra fazione: nucleo e scudo suoi
			for (int32 i = 0; i < G->Num; ++i) { N->Conquest.Owners[G->First + i] = (uint8)((F + 1) % 3); }
			N->Conquest.Cores[City] = 100;
			Say(CityShield(Ctx, City) && HasCore(Ctx, City), TEXT("passata a un'altra fazione ha il nucleo e lo scudo"));
			FVector P = L->Cities[City].CoreFeet() + FVector(1300.f, 0.f, 60.f);
			Me->Teleport(P);
			Next();
		}
		break;
	case 5:
		Look(L->Cities[City].CoreFeet() + FVector(0.f, 0.f, 500.f));
		if (T > 6.f && Was != 5) { Was = 5; Snap(TEXT("6nucleo")); }
		if (T > 7.f)
		{
			for (int32 k = 0; k < 60 && CoreHP(Ctx, City) > 0; ++k) { AEyeWar::HitBarracks(Ctx, City | AEyeWar::CoreBit, 500.f, L->Cities[City].CoreFeet() + FVector(300.f, 0.f, 500.f), F); }
			Say(!CityShield(Ctx, City), TEXT("rotto il nucleo da un giocatore cade lo scudo"));
			Next();
		}
		break;
	case 6:
		if (H->CountInside(City, F) >= 15 || T > 90.f)
		{
			Say(H->CountInside(City, F) >= 15, FString::Printf(TEXT("l'esercito entra: %d dentro dopo %.0f s"), H->CountInside(City, F), T));
			Snap(TEXT("7dentro"));
			Next();
		}
		break;
	case 7:
		if (T > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeTrinceaTest: FINE")); Next(); FGenericPlatformMisc::RequestExit(false); }
		break;
	default: break;
	}
}
