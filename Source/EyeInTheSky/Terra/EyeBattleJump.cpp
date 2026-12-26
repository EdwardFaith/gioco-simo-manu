// EYE IN THE SKY - (Claude di Manu) IL COMPUTER DI BORDO: gli scontri del momento, e la nave che ci salta dentro.
//
//  - si apre con F allo schermo in plancia, o con B mentre guidi (nave-casa o navetta);
//  - la lista: ogni citta' dove adesso si combatte (assedio in corso, due eserciti in citta', un'offensiva che sta arrivando),
//    prima quelle dove c'e' la tua fazione, poi le piu' grosse; in fondo i fronti ancora tranquilli dove puoi cominciare tu;
//  - SALTA: un secondo e mezzo di carica e la nave esce SOPRA LA PERIFERIA della citta', con la prua sulla battaglia e gli scudi
//    pieni, dal lato dove la contraerea nemica e' piu' lontana. Se la nave-casa non puo' volare (cantiere) o e' di un altro (chi
//    e' entrato in rete) si salta con la navetta personale.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float ChargeTime = 1.5f;

	struct FBattle
	{
		int32 City = -1, Owner = -1, Attacker = -1, Phase = 0;
		int32 Troops[Sides] = { 0 };
		float Left = -1.f;      // secondi alla fine dell'assedio (sotto zero: nessun assedio a tempo)
		float Arrive = -1.f;    // secondi all'arrivo dell'offensiva (sotto zero: si combatte gia')
		bool bMine = false;
		bool bFront = false;    // nessuno combatte ancora: e' una citta' nemica accanto alle tue, lo scontro lo apri tu
		float Score = 0.f;
	};

	/** Gli scontri di adesso (lo stato della guerra arriva a tutti i computer). */
	void ListBattles(const UObject* Ctx, int32 Mine, TArray<FBattle>& Out)
	{
		Out.Reset();
		const FLayout* L = EyeConquest::Get(Ctx);
		const AEyeNetState* NS = AEyeNetState::Get(Ctx);
		if (!L || !NS || !IsRunning(Ctx)) { return; }
		const FEyeNetConquest& S = NS->Conquest;
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			FBattle B;
			B.City = c;
			B.Owner = CityGovernor(Ctx, c);
			for (int32 s = 0; s < Sides; ++s) { B.Troops[s] = Garrison(Ctx, c, s); }
			for (int32 s = 0; s < Sides; ++s) { if (s != B.Owner && B.Troops[s] > 0 && (B.Attacker < 0 || B.Troops[s] > B.Troops[B.Attacker])) { B.Attacker = s; } }
			bool bFight = B.Attacker >= 0 && B.Troops[B.Attacker] >= 5 && B.Owner >= 0 && B.Troops[B.Owner] > 0;
			for (const FEyeNetCityRound& R : S.Rounds)
			{
				if (R.City != c || R.Left <= 0.f || R.Winner < Sides) { continue; }
				bFight = true;
				B.Left = R.Left;
				B.Phase = R.Phase;
				if (R.Attacker < Sides) { B.Attacker = R.Attacker; }
			}
			if (!bFight)
			{
				for (const FEyeNetOffensive& O : S.Offensives)
				{
					const float In = O.Arrive - S.Clock;
					if (O.City != c || (int32)O.Faction == B.Owner || In > 120.f || (B.Arrive >= 0.f && In > B.Arrive)) { continue; }
					bFight = true;
					B.Arrive = FMath::Max(0.f, In);
					B.Attacker = O.Faction;
					B.Troops[FMath::Clamp((int32)O.Faction, 0, Sides - 1)] = O.Troops;
				}
			}
			if (!bFight && B.Owner != Mine && Mine >= 0 && Mine < 3 && IsFrontier(Ctx, c, Mine))
			{
				bFight = B.bFront = true;
				B.Attacker = Mine;
			}
			if (!bFight || B.Attacker < 0) { continue; }
			B.bMine = B.Owner == Mine || B.Attacker == Mine;
			int32 All = 0;
			for (int32 s = 0; s < Sides; ++s) { All += B.Troops[s]; }
			B.Score = B.bFront ? -All : 1000.f + All + (B.bMine ? 100000.f : 0.f) + (B.Left > 0.f ? 400.f : 0.f) - (B.Arrive > 0.f ? B.Arrive * 5.f : 0.f);
			Out.Add(B);
		}
		Out.Sort([](const FBattle& A, const FBattle& B) { return A.Score > B.Score; });
	}

	/** Da dove si entra: sopra la periferia, dal lato piu' lontano dalla contraerea nemica. */
	FVector ArrivalAt(const UObject* Ctx, int32 City, int32 Mine, float& OutYaw)
	{
		const FLayout* L = EyeConquest::Get(Ctx);
		const FCityInfo& CI = L->Cities[City];
		const FVector C = CI.Center();
		FVector Best = C;
		float BestD = -1.f;
		for (int32 k = 0; k < 12; ++k)
		{
			const FVector At = C + FRotator(0.f, k * 30.f, 0.f).Vector() * (CI.Radius() + 14000.f);
			float Near = 1e9f;
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
			{
				const int32 Own = PointOwner(Ctx, p);
				if (Own != Mine && FlakHP(Ctx, p) > 0) { Near = FMath::Min(Near, FVector::Dist2D(L->Points[p].BarracksFeet(), At)); }
			}
			if (Near > BestD) { BestD = Near; Best = At; }
		}
		OutYaw = (C - Best).Rotation().Yaw;
		Best.Z = WorldHeight * VoxelSize + 7000.f;   // sopra il palazzo piu' alto possibile
		return Best;
	}
}

// ----------------------------------------------------------------------
// Il salto
// ----------------------------------------------------------------------
bool AEyeTerraBase::BattleKey(AEyeSurvivor* Me) const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	return Me && PC && !Me->IsDead() && !Me->IsInMenu() && JumpCity < 0 && (GetPilot() == Me || AEyeWingShip::PilotedBy(Me)) && PC->WasInputKeyJustPressed(EKeys::B);
}

bool AEyeTerraBase::JumpToBattle(int32 City, AEyeSurvivor* By)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !By || By->IsDead() || JumpCity >= 0 || WarpTime >= 0.f) { return false; }
	By->CloseMenu();
	if (!By->CheckPilotVisor()) { return false; }
	bJumpWing = AEyeWingShip::PilotedBy(By) != nullptr;
	if (!bJumpWing)
	{
		if (bWrecking) { By->ShowMessage(TEXT("I COMANDI NON RISPONDONO: IL RAGNO LI STA RIPARANDO"), 2.5f, true); return false; }
		if (!bFlying) { Launch(By); }
		if (!bFlying)
		{
			bJumpWing = true;   // in cantiere: si va con la navetta
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: la nave-casa non parte (tappa %d di %d, lavori %d, danni %d)"), ShipStage, EyeItems::ShipFlyStage, bShipWork ? 1 : 0, ShipDamage);
			By->ShowMessage(TEXT("LA NAVE-CASA E' IN CANTIERE: SI SALTA CON LA NAVETTA"), 3.f, true);
		}
		else if (!bSeated)
		{
			SitDown(By);
		}
		else if (Rider.Get() != By) { By->ShowMessage(TEXT("IN PLANCIA C'E' GIA' UN PILOTA"), 2.5f, true); return false; }
	}
	if (!bJumpWing)
	{
		if (PadPhase != 0) { LeavePad(); }
		bLanding = bLandSeek = bAutopilot = bHyper = false;
	}
	JumpCity = City;
	JumpT = 0.f;
	By->ShowMessage(FString::Printf(TEXT("SALTO SULLA BATTAGLIA DI %s"), *L->Cities[City].Name), 2.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 0.9f, 1.6f); }
	UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: salto su %s (%d), con la %s"), *L->Cities[City].Name, City, bJumpWing ? TEXT("navetta") : TEXT("nave-casa"));
	return true;
}

void AEyeTerraBase::DebugPlace(const FVector& At, float Yaw, float Speed, AEyeSurvivor* Me)
{
	if (!bFlying || !ShipMesh) { return; }
	const FVector OldOff = ShipOffset;
	const FQuat OldQ = ShipQuat;
	const float OldYaw = ShipYaw;
	ShipYaw = FRotator::NormalizeAxis(Yaw - (ShipDirX < 0 ? 180.f : 0.f));
	ShipPitch = ShipRoll = 0.f;
	ResetFeel();
	MakeShipQuat();
	ShipOffset += At - GetShipCenter();
	FlySpeed = Speed;
	ShipVel = FRotator(0.f, Yaw, 0.f).Vector() * Speed;
	LaunchTime = FMath::Max(LaunchTime, 10.f);
	CarryAboard(OldOff, OldQ, OldYaw);
	FVector Cab; FRotator Look;
	if (Me && GetPilot() == Me && GetShipCabin(Cab, Look)) { Me->Teleport(FlyPoint(Cab)); }
	UpdateShipVisual(0.f);
}

void AEyeTerraBase::UpdateBattleJump(float Dt)
{
	if (JumpCity < 0) { return; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	const FLayout* L = EyeConquest::Get(this);
	if (!Me || Me->IsDead() || !L || !L->Cities.IsValidIndex(JumpCity) || (!bJumpWing && (!bFlying || bWrecking))) { JumpCity = -1; return; }
	JumpT += Dt;
	AEyeSurvivor::Shake(this, Me->GetActorLocation(), Dt * (0.4f + JumpT), 8000.f);
	if (JumpT < ChargeTime) { return; }
	const FCityInfo& CI = L->Cities[JumpCity];
	float Yaw = 0.f;
	const FVector At = ArrivalAt(this, JumpCity, Me->GetFaction(), Yaw);
	const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector();
	JumpCity = -1;
	if (bJumpWing)
	{
		AEyeWingShip* W = AEyeWingShip::DebugCall(Me, At);
		if (!W) { return; }
		if (AEyeWingShip::PilotedBy(Me) != W) { W->SitDownPublic(Me); }
		W->JumpTo(At, Yaw, 3500.f);
	}
	else
	{
		DebugPlace(At, Yaw, 3500.f, Me);
		ShipShield = 100.f;
		CrashCooldown = 2.f;
		SendNetShip(0.f, true);
	}
	Me->SetView(Yaw, -12.f);
	JumpSafe = Time + 5.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(At + Fwd * 3000.f, FLinearColor(0.7f, 0.85f, 1.f), 60.f, 12000.f, 0.5f);
		FX->LightShards(At + Fwd * 2500.f, 50, FLinearColor(0.7f, 0.85f, 1.f), 6000.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("explosion_far"), 0.8f, 0.6f); }
	Me->ShowMessage(FString::Printf(TEXT("%s, %s. SCUDI PIENI PER 5 SECONDI. [L] ATTERRA E COMBATTI"), *CI.Name, *Planet(CI.Planet).Name), 5.f, true);
	UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: arrivati a %s, citta' a %.0f m, quota %.0f m"), *At.ToCompactString(), FVector::Dist2D(At, CI.Center()) / 100.f, At.Z / 100.f);
}

// ----------------------------------------------------------------------
// Lo schermo
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawBattles(AEyeSurvivor* P)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FLinearColor Bone(0.86f, 0.82f, 0.72f), Dim(0.55f, 0.5f, 0.42f, 0.9f), Cyan(0.3f, 1.f, 0.9f), Hot(1.f, 0.45f, 0.2f);
	const float W = 1240.f * U, H = 860.f * U, X0 = (SW - W) * 0.5f, Y0 = (SH - H) * 0.5f;
	const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetRealTimeSeconds() * 5.f);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0, 0, SW, SH);
	DrawRect(FLinearColor(0.07f, 0.08f, 0.09f, 0.98f), X0 - 12.f * U, Y0 - 12.f * U, W + 24.f * U, H + 24.f * U);
	DrawRect(FLinearColor(0.008f, 0.024f, 0.034f, 0.98f), X0, Y0, W, H);
	DrawRect(Cyan, X0, Y0, W, 3.f * U);
	Text(TEXT("COMPUTER DI BORDO"), X0 + 28.f * U, Y0 + 20.f * U, Cyan, 0.85f * U);
	Text(TEXT("GLI SCONTRI DI ADESSO: SCEGLINE UNO, LA NAVE CI SALTA DENTRO"), X0 + 28.f * U, Y0 + 62.f * U, Dim, 0.46f * U);
	KeyHints({ { TEXT("INVIO"), TEXT("il primo") }, { TEXT("ESC"), TEXT("chiudi") } }, X0 + W - 190.f * U, Y0 + 26.f * U, 0.46f * U);
	const int32 Mine = P->GetFaction();
	static TArray<FBattle> All;
	static double Next = 0.0;
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now > Next || Next > Now + 1.0) { Next = Now + 0.5; ListBattles(this, Mine, All); }
	const float ListW = 850.f * U, RowH = 82.f * U;
	int32 Go = -1;
	float Y = Y0 + 102.f * U;
	if (!L || All.Num() == 0)
	{
		Text(TEXT("NESSUNO SCONTRO IN CORSO. DAL TABELLONE (M) PUOI LANCIARE TU UN'OFFENSIVA."), X0 + 28.f * U, Y + 20.f * U, Bone, 0.5f * U);
	}
	for (int32 i = 0; L && i < FMath::Min(8, All.Num()); ++i, Y += RowH + 8.f * U)
	{
		const FBattle& B = All[i];
		if (!L->Cities.IsValidIndex(B.City)) { continue; }
		const FCityInfo& CI = L->Cities[B.City];
		const float X = X0 + 28.f * U;
		const bool bHover = MouseX >= X && MouseX <= X + ListW && MouseY >= Y && MouseY <= Y + RowH;
		DrawRect(bHover ? FLinearColor(0.06f, 0.12f, 0.14f, 1.f) : FLinearColor(0.025f, 0.045f, 0.055f, 0.96f), X, Y, ListW, RowH);
		DrawRect(B.bMine ? FMath::Lerp(SideColor(Mine) * 0.5f, SideColor(Mine), Pulse) : Dim * 0.5f, X, Y, 6.f * U, RowH);
		Text(CI.Name, X + 20.f * U, Y + 6.f * U, B.bMine ? FLinearColor::White : Bone, 0.62f * U);
		Text(Planet(CI.Planet).Name, X + 26.f * U + TextWidth(CI.Name, 0.62f * U), Y + 13.f * U, Dim, 0.42f * U);
		const TCHAR* Job = B.bFront ? TEXT("ASSALTA") : B.Owner == Mine ? TEXT("DIFENDI") : (B.Attacker == Mine ? TEXT("ATTACCA") : TEXT("ALTRI"));
		FString Info = FString::Printf(TEXT("%s ATTACCANO %s"), SideName(B.Attacker), B.Owner >= 0 ? SideName(B.Owner) : TEXT("LA CITTA'"));
		if (B.bFront) { Info = FString::Printf(TEXT("FRONTE APERTO: LA TENGONO I %s, LO SCONTRO LO INIZI TU"), B.Owner >= 0 ? SideName(B.Owner) : TEXT("PREDONI")); }
		else if (B.Arrive >= 0.f) { Info += FString::Printf(TEXT("   ARRIVANO FRA %d S"), FMath::CeilToInt(B.Arrive)); }
		else if (B.Left > 0.f) { Info += FString::Printf(TEXT("   %s   %d:%02d"), B.Phase > 0 ? PhaseName(B.Phase) : TEXT("ASSEDIO"), int32(B.Left) / 60, int32(B.Left) % 60); }
		Text(Info, X + 20.f * U, Y + 34.f * U, B.bFront ? Dim : SideColor(B.Attacker), 0.44f * U);
		// chi c'e' dentro: la barra delle truppe
		int32 Sum = 0;
		for (int32 s = 0; s < Sides; ++s) { Sum += B.Troops[s]; }
		float Bx = X + 20.f * U;
		const float BarW = 420.f * U;
		for (int32 s = 0; s < Sides && Sum > 0; ++s) { const float Wd = BarW * B.Troops[s] / Sum; DrawRect(SideColor(s), Bx, Y + 62.f * U, Wd, 9.f * U); Bx += Wd; }
		Text(FString::Printf(TEXT("%d SOLDATI"), Sum), X + 34.f * U + BarW, Y + 55.f * U, Bone, 0.4f * U);
		Text(Job, X + ListW - 262.f * U - TextWidth(Job, 0.46f * U), Y + 28.f * U, B.bMine ? Hot : Dim, 0.46f * U);
		if (Button(X + ListW - 230.f * U, Y + 16.f * U, 212.f * U, RowH - 32.f * U, TEXT("SALTA QUI"), true, B.bMine ? SideColor(Mine) : Cyan) || (bHover && bClick)) { Go = B.City; }
	}
	// a destra: dove sei e i pianeti (la vecchia carta stellare)
	if (Base)
	{
		const float X = X0 + 906.f * U;
		float Yp = Y0 + 102.f * U;
		const int32 Here = PlanetAtWorld(P->GetActorLocation().X);
		Text(FString::Printf(TEXT("SEI SU %s"), *Planet(Here).Name), X, Yp, Bone, 0.52f * U);
		Yp += 34.f * U;
		Text(TEXT("CARTA STELLARE: SECONDI DI VIAGGIO"), X, Yp, Dim, 0.38f * U);
		Yp += 28.f * U;
		const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
		for (int32 j = 0; j < SystemCount; ++j)
		{
			if (j == Here) { continue; }
			const FPlanetInfo& Pl = Planet(j);
			const int32 Own = PlanetOwner(this, j);
			DrawRect(Own >= 0 ? SideColor(Own) : Dim * 0.5f, X, Yp + 5.f * U, 10.f * U, 10.f * U);
			Text(Pl.Name, X + 20.f * U, Yp, Bone, 0.42f * U);
			const FString Sec = FString::Printf(TEXT("%d S"), Sp ? FMath::RoundToInt(Sp->VoyageSeconds(Here, j)) : 0);
			Text(Sec, X0 + W - 28.f * U - TextWidth(Sec, 0.42f * U), Yp, Dim, 0.42f * U);
			Yp += 27.f * U;
		}
	}
	const APlayerController* PC = GetOwningPlayerController();
	if (Go < 0 && All.Num() && PC && PC->WasInputKeyJustPressed(EKeys::Enter)) { Go = All[0].City; }
	if (Go >= 0 && Base) { bClick = false; Base->JumpToBattle(Go, P); }
}

// ----------------------------------------------------------------------
// -EyeBattagliaTest: dalla plancia della nave a terra, si apre il computer, si salta nella battaglia, si atterra
// ----------------------------------------------------------------------
void EyeBattleJumpTest(AEyeTerraBase* Base, float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeBattagliaTest"));
	static int32 Step = 0;
	static float T = 0.f, ST = 0.f;
	static int32 City = -1;
	if (!bOn || Step >= 99) { return; }
	APlayerController* PC = Base->GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!Me || !Me->IsReady()) { return; }
	T += Dt; ST += Dt;
	auto Next = [&](int32 N) { Step = N; ST = 0.f; };
	static const bool bHome = FParse::Param(FCommandLine::Get(), TEXT("EyeBattagliaCasa"));
	static const bool bOrbit = FParse::Param(FCommandLine::Get(), TEXT("EyeBattagliaOrbita"));   // il secondo salto parte dallo spazio (con -EyeBattagliaCasa)
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Battaglia_%s_%s"), bHome ? TEXT("casa") : TEXT("navetta"), N), true, false); };
	auto Flying = [&]() { return Base->IsFlying() || AEyeWingShip::PilotedBy(Me) != nullptr; };
	auto Drives = [&]() { return Base->GetPilot() == Me || AEyeWingShip::PilotedBy(Me) != nullptr; };
	switch (Step)
	{
	case 0:
	{
		FVector Cab; FRotator Look;
		if (T > 6.f && Base->GetShipCabin(Cab, Look)) { Me->Teleport(Cab); Next(1); }
		break;
	}
	case 1: if (ST > 2.f) { if (bHome) { Base->DebugFinishShip(); } Me->OpenMenu(EEyeMenu::Battles); Next(2); } break;
	case 2: if (ST > 1.5f) { Shot(TEXT("1_computer")); Next(3); } break;
	case 3:
		if (ST > 0.6f)
		{
			TArray<FBattle> All;
			ListBattles(Base, Me->GetFaction(), All);
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: %d scontri in corso"), All.Num());
			for (const FBattle& B : All) { UE_LOG(LogTemp, Display, TEXT("EyeBattaglia:   citta' %d, attacca %d, tiene %d, truppe %d %d %d %d, fine %.0f, arrivo %.0f, mia %d, fronte %d"), B.City, B.Attacker, B.Owner, B.Troops[0], B.Troops[1], B.Troops[2], B.Troops[3], B.Left, B.Arrive, B.bMine ? 1 : 0, B.bFront ? 1 : 0); }
			if (All.Num() == 0) { if (T > 60.f) { UE_LOG(LogTemp, Error, TEXT("EyeBattaglia: nessuno scontro")); Next(20); } ST = 0.f; break; }
			City = All[0].City;
			// (il comando fuori dal registro: nell'exe vero le righe di UE_LOG non esistono, e con loro quello che c'e' dentro)
			const bool bGo = Base->JumpToBattle(City, Me);
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: partito %d"), bGo ? 1 : 0);
			Next(4);
		}
		break;
	case 4: if (ST > 3.5f) { Shot(TEXT("2_arrivo")); Next(5); } break;
	case 5:
		if (ST > 6.f)
		{
			const FLayout* L = EyeConquest::Get(Base);
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: %s dopo 9 s: in volo %d, al comando %d, nave-casa %d, dal centro %.0f m, citta' sotto %d, vita %.0f"), Flying() && Drives() ? TEXT("OK") : TEXT("NO"), Flying() ? 1 : 0, Drives() ? 1 : 0, Base->IsFlying() ? 1 : 0, FVector::Dist2D(Me->GetActorLocation(), L->Cities[City].Center()) / 100.f, CityAt(Base, Me->GetActorLocation()), Me->GetHealth());
			Shot(TEXT("3_sopra"));
			Me->OpenMenu(EEyeMenu::Battles);
			Next(6);
		}
		break;
	case 6:
		if (ST > 1.f)
		{
			Shot(TEXT("4_computer_in_volo"));
			if (bOrbit) { Base->DebugPlace(FVector(Me->GetActorLocation().X, Me->GetActorLocation().Y, 420000.f), 0.f, 0.f, Me); }
			Next(7);
		}
		break;
	case 7:
		if (ST > (bOrbit ? 6.f : 0.5f))
		{
			if (bOrbit) { UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: salto dall'orbita: quota %.0f m, in orbita %d, al comando %d"), Me->GetActorLocation().Z / 100.f, AEyeTerraSpace::InOrbit(Base->GetWorld()) ? 1 : 0, Drives() ? 1 : 0); Shot(TEXT("6_orbita")); }
			// il secondo salto, da una battaglia all'altra
			TArray<FBattle> All;
			ListBattles(Base, Me->GetFaction(), All);
			int32 To = City;
			for (const FBattle& B : All) { if (B.City != City) { To = B.City; break; } }
			const bool bGo = Base->JumpToBattle(To, Me);
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: secondo salto su %d, partito %d"), To, bGo ? 1 : 0);
			City = To;
			Next(8);
		}
		break;
	case 8:
		if (ST > 6.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: %s secondo arrivo: citta' sotto %d (voluta %d), al comando %d"), CityAt(Base, Me->GetActorLocation()) == City ? TEXT("OK") : TEXT("NO"), CityAt(Base, Me->GetActorLocation()), City, Drives() ? 1 : 0);
			Shot(TEXT("5_secondo"));
			Next(20);
		}
		break;
	default:
		if (ST > 1.5f) { UE_LOG(LogTemp, Display, TEXT("EyeBattaglia: FINE")); Step = 99; FGenericPlatformMisc::RequestExit(false); }
		break;
	}
}
