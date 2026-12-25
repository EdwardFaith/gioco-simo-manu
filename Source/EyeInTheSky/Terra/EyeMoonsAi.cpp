// EYE IN THE SKY - (Claude di Simo) I NEMICI E LE LUNE (chiesto dall'utente).
//
// A ogni turno ogni fazione SENZA giocatori puo':
//  - PRENDERE UNA LUNA: quelle di nessuno o di un'altra fazione senza giocatori cambiano padrone subito; su quelle dei
//    giocatori c'e' uno SBARCO: due minuti di avviso. Chi va alla base trova i soldati: se li uccide tutti la luna resta sua.
//  - FARNE CADERE UNA su una citta' nemica (mai le capitali): di rado, con 90 secondi di preavviso. Chi ne prende la base
//    mentre cade ne prende anche i comandi, e la puo' deviare.
// Le lune cadute non tornano: i nemici ne lasciano sempre in cielo piu' di meta'. Decide chi ospita.
#include "Terra/EyeMoons.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr float TakeChance = 0.35f;    // a turno, per fazione
	constexpr float FallChance = 0.10f;
	constexpr int32 FirstFallTurn = 6;     // prima di questo turno niente lune in testa
	constexpr int32 FallEvery = 8;         // e poi almeno tanti turni fra una e l'altra
	constexpr int32 MaxAiGone = 10;        // con tante lune gia' cadute i nemici smettono
	constexpr float RaidTime = 120.f;
	constexpr float AiFallTime = 90.f;
	constexpr int32 RaidSize = 7;

	bool HasHuman(const TArray<AEyeSurvivor*>& All, int32 F)
	{
		return All.ContainsByPredicate([F](const AEyeSurvivor* P) { return P && P->GetFaction() == F; });
	}
	bool HumanOn(const TArray<AEyeSurvivor*>& All, int32 Body)
	{
		return All.ContainsByPredicate([Body](const AEyeSurvivor* P) { return P && !P->IsDead() && PlanetAtWorld(P->GetActorLocation().X) == Body; });
	}
}

void AEyeWar::AiMoons(FEyeNetConquest& S)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!L) { return; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (int32 F = 0; F < 3; ++F)
	{
		if (HasHuman(All, F)) { continue; }
		if (S.Turn >= FirstFallTurn && S.Turn - LastAiFall >= FallEvery && S.Impacts.Num() < MaxAiGone && FMath::FRand() < FallChance && AiLaunch(S, F)) { continue; }
		if (FMath::FRand() > TakeChance) { continue; }
		// le lune dei pianeti dove la fazione ha una citta'; se no una qualsiasi di nessuno
		TArray<int32> Near, Free;
		for (int32 b = SystemCount; b < BodyCount; ++b)
		{
			const int32 O = EyeMoons::OwnerOf(this, b);
			if (O < 0 || O == F || S.Fall.Body == b || S.Raid.Body == b) { continue; }
			const bool bPlayers = O < 3 && HasHuman(All, O);
			if (bPlayers ? IsMoon(S.Raid.Body) : HumanOn(All, b)) { continue; }   // uno sbarco alla volta; e non sotto il naso di chi la sta prendendo
			if (O > 2) { Free.Add(b); }
			for (int32 c : L->PlanetCities[MoonParent(b)]) { if (EyeConquest::CityGovernor(this, c) == F) { Near.Add(b); break; } }
		}
		const TArray<int32>& Pick = Near.Num() ? Near : Free;
		if (Pick.Num() == 0) { continue; }
		const int32 Body = Pick[FMath::RandRange(0, Pick.Num() - 1)];
		const int32 O = EyeMoons::OwnerOf(this, Body);
		if (O < 3 && HasHuman(All, O)) { StartRaid(S, F, Body, RaidTime); }
		else { TakePost(S, FGenerator::MoonBaseOf(Body), F, false); }
	}
}

bool AEyeWar::AiLaunch(FEyeNetConquest& S, int32 F)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!L || IsMoon(S.Fall.Body)) { return false; }
	TArray<TPair<int32, int32>> Shots;   // luna, citta'
	for (int32 b = SystemCount; b < BodyCount; ++b)
	{
		if (EyeMoons::OwnerOf(this, b) != F || S.Raid.Body == b) { continue; }
		for (int32 c : L->PlanetCities[MoonParent(b)])
		{
			const int32 Gov = EyeConquest::CityGovernor(this, c);
			if (Gov < 3 && Gov != F && L->Cities[c].City.Capital > 2) { Shots.Add({ b, c }); }
		}
	}
	if (Shots.Num() == 0) { return false; }
	const TPair<int32, int32> K = Shots[FMath::RandRange(0, Shots.Num() - 1)];
	const int32 Pl = MoonParent(K.Key);
	const FIntPoint C = L->Cities[K.Value].City.Center;
	const FIntPoint At = EyeMoons::Allowed(this, Pl, FIntPoint(C.X - Pl * PlanetSpacing, C.Y));
	LastAiFall = S.Turn;
	BeginFall(S, K.Key, At, F, AiFallTime);
	Announce(FString::Printf(TEXT("I %s FANNO CADERE %s SU %s! %d SECONDI: SCAPPATE, O PRENDETE LA BASE DELLA LUNA E DEVIATELA"), EyeConquest::SideName(F), *EyeMoons::TitleOf(K.Key), *L->Cities[K.Value].Name, (int32)AiFallTime));
	return true;
}

void AEyeWar::StartRaid(FEyeNetConquest& S, int32 F, int32 Body, float Length)
{
	S.Raid = FEyeNetMoonFall();
	S.Raid.Body = (int16)Body;
	S.Raid.Side = (uint8)F;
	S.Raid.Start = S.Clock;
	S.Raid.Length = Length;
	RaidMen.Reset();
	bRaidOut = false;
	Announce(FString::Printf(TEXT("I %s SBARCANO SULLA VOSTRA LUNA %s: DIFENDETE LA BASE, AVETE %d SECONDI"), EyeConquest::SideName(F), *Planet(Body).Name, FMath::RoundToInt(Length)));
	UE_LOG(LogTemp, Display, TEXT("EyeMoonsAi: sbarco dei %s su %s"), EyeConquest::SideName(F), *Planet(Body).Name);
}

void AEyeWar::UpdateRaid(FEyeNetConquest& S)
{
	if (!IsMoon(S.Raid.Body)) { return; }
	const int32 Body = S.Raid.Body, F = S.Raid.Side, O = EyeMoons::OwnerOf(this, Body);
	auto End = [&]
	{
		S.Raid = FEyeNetMoonFall();
		RaidMen.Reset();
		bRaidOut = false;
	};
	if (O < 0 || O == F) { End(); return; }
	const FPlace Base = FGenerator::MoonBaseOf(Body);
	const FVector C = AEyeTerraPlaces::PlaceLocation(Base);
	if (!bRaidOut)
	{
		// i soldati ci sono davvero solo se qualcuno e' li' a vederli
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		const bool bSeen = All.ContainsByPredicate([&C](const AEyeSurvivor* P) { return P && !P->IsDead() && FVector::Dist(P->GetActorLocation(), C) < 12000.f; });
		if (bSeen && W && W->IsGeneratedAt(C))
		{
			bRaidOut = true;
			for (int32 i = 0; i < RaidSize; ++i)
			{
				// dalle quattro porte, appena fuori dalle mura
				const float A = (i % 4) * HALF_PI + FMath::FRandRange(-0.07f, 0.07f);
				FVector At = C + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * ((Base.Radius + 6 + 3 * (i / 4)) * (float)VoxelSize);
				if (!W->IsGeneratedAt(At)) { continue; }
				At.Z = W->GroundZ(At) + 2.f;
				const FTransform Xf(FRotator::ZeroRotator, At);
				AEyeTerraEnemy* E = GetWorld()->SpawnActorDeferred<AEyeTerraEnemy>(AEyeTerraEnemy::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (!E) { continue; }
				E->Setup(i == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit);
				UGameplayStatics::FinishSpawningActor(E, Xf);
				E->MakeSoldier(F, false);
				E->SetHome(C, Base.Radius * VoxelSize * 0.6f);
				E->Alert(C);
				RaidMen.Add(E);
			}
			UE_LOG(LogTemp, Display, TEXT("EyeMoonsAi: %d soldati alla base di %s"), RaidMen.Num(), *Planet(Body).Name);
		}
	}
	else
	{
		int32 Left = 0;
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : RaidMen) { Left += E.IsValid() && !E->IsDead() ? 1 : 0; }
		if (Left == 0 && RaidMen.Num() > 0)
		{
			Announce(FString::Printf(TEXT("SBARCO RESPINTO: %s RESTA DEI %s"), *EyeMoons::TitleOf(Body), EyeConquest::SideName(O)));
			UE_LOG(LogTemp, Display, TEXT("EyeMoonsAi: sbarco su %s respinto"), *Planet(Body).Name);
			End();
			return;
		}
	}
	if (S.Clock - S.Raid.Start >= S.Raid.Length)
	{
		End();
		TakePost(S, Base, F, false);
	}
}

// ----------------------------------------------------------------------
// -EyeLuneNemiche: sbarco respinto, sbarco riuscito, luna lanciata dai nemici e deviata, poi 60 turni di fila
// ----------------------------------------------------------------------
void AEyeWar::MoonAiTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static int32 Step = 0;
	AEyeNetState* NS = AEyeNetState::Get(this);
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	if (!NS || !L || !Me->IsReady() || EyeNet::IsClient(this) || NS->Conquest.Owners.Num() == 0) { return; }
	FEyeNetConquest& S = NS->Conquest;
	T += Dt;
	if (Me->GetHealth() < 70.f) { Me->Heal(100.f); }
	const int32 Mine = Me->GetFaction(), Foe = (Mine + 2) % 3, Body = MoonBody(EyeConquest::HomePlanet(Mine), 0);
	const FPlace Base = FGenerator::MoonBaseOf(Body);
	const FVector C = AEyeTerraPlaces::PlaceLocation(Base);
	auto Next = [] { T = 0.f; ++Step; };
	auto KillAll = [this, &C, Mine](bool bOnlyFoes)
	{
		int32 N = 0;
		TArray<AEyeTerraEnemy*> Men;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), C) < 9000.f && (!bOnlyFoes || It->GetSoldierFaction() != Mine)) { Men.Add(*It); } }
		for (AEyeTerraEnemy* E : Men) { E->TakeDamage(1.0e6f, FDamageEvent(), nullptr, nullptr); ++N; }
		return N;
	};
	switch (Step)
	{
	case 0: if (T > 5.f) { Me->Teleport(C + FVector(-250.f, 0.f, 30.f)); Next(); } break;
	case 1: if (T > 12.f) { StartRaid(S, Foe, Body, 60.f); Next(); } break;
	case 2: if (T > 7.f) { FScreenshotRequest::RequestScreenshot(TEXT("LunaAi_1_sbarco.png"), true, false); Next(); } break;
	case 3: if (T > 0.5f) { const int32 N = KillAll(true); UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: uccisi %d"), N); Next(); } break;
	case 4: if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: difesa: padrone %d (deve essere %d), sbarco finito %d (1)"), EyeMoons::OwnerOf(this, Body), Mine, IsMoon(S.Raid.Body) ? 0 : 1); StartRaid(S, Foe, Body, 6.f); Next(); } break;
	case 5: if (T > 8.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: persa: padrone %d (deve essere %d)"), EyeMoons::OwnerOf(this, Body), Foe); LastAiFall = -100; const bool bOk = AiLaunch(S, Foe); UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: lancio nemico %d: luna %d (%d), punto %d %d, dura %.0f"), bOk ? 1 : 0, S.Fall.Body, Body, S.Fall.X, S.Fall.Y, S.Fall.Length); Next(); } break;
	case 6: if (T > 2.f) { KillAll(false); Next(); } break;
	case 7:
		if (EyeMoons::OwnerOf(this, Body) == Mine)
		{
			const FIntPoint Was(S.Fall.X, S.Fall.Y);
			SendMoon(Me, Body, Was + FIntPoint(500, 0));
			UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: ripresa in %.0f s mentre cade, comandi miei %d, deviata da %d a %d"), T, S.Fall.Side == Mine ? 1 : 0, Was.X, S.Fall.X);
			Next();
		}
		else if (T > 40.f) { UE_LOG(LogTemp, Error, TEXT("EyeLuneNemiche: NON ripresa")); Next(); }
		break;
	case 8:
	{
		// 60 turni di fila (senza gli effetti): quante lune prendono e quante ne lanciano
		// come a guerra avanzata: le citta' dei pianeti di battaglia divise fra le tre fazioni, e le loro prime lune ai giocatori
		S.Fall = FEyeNetMoonFall();
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			if (L->Cities[c].City.Capital < 3) { continue; }
			for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p) { S.Owners[p] = (uint8)(c % 3); }
		}
		for (int32 b = SystemCount; b < BodyCount; b += 3) { TakePost(S, FGenerator::MoonBaseOf(b), Mine, false); }
		LastAiFall = -100;
		int32 Raids = 0, Falls = 0;
		const int32 Turn0 = S.Turn;
		for (int32 k = 0; k < 60; ++k)
		{
			++S.Turn;
			AiMoons(S);
			if (IsMoon(S.Raid.Body)) { ++Raids; S.Raid = FEyeNetMoonFall(); }
			if (IsMoon(S.Fall.Body)) { ++Falls; S.Fall = FEyeNetMoonFall(); }
			if (k == 9 || k == 29 || k == 59)
			{
				int32 N[4] = { 0, 0, 0, 0 };
				for (int32 b = SystemCount; b < BodyCount; ++b) { const int32 O = EyeMoons::OwnerOf(this, b); if (O >= 0) { ++N[O]; } }
				UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: dopo %d turni lune %d %d %d, di nessuno %d; sbarchi %d, lanci %d"), k + 1, N[0], N[1], N[2], N[3], Raids, Falls);
			}
		}
		S.Turn = Turn0;
		UE_LOG(LogTemp, Display, TEXT("EyeLuneNemiche: FINE"));
		FPlatformMisc::RequestExit(false);
		Next();
		break;
	}
	default: break;
	}
}

// ----------------------------------------------------------------------
// -EyeSbarcoDuo (in due): chi entra difende la luna mentre chi ospita e' lontano; poi uno sbarco che riesce
// ----------------------------------------------------------------------
void AEyeWar::MoonRaidDuoTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, Tell = 0.f;
	static int32 Step = 0;
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS || !Me->IsReady() || NS->Conquest.Owners.Num() == 0) { return; }
	FEyeNetConquest& S = NS->Conquest;
	const bool bGuest = EyeNet::IsClient(this);
	T += Dt;
	if (Me->GetHealth() < 70.f) { Me->Heal(100.f); }
	const int32 Mine = Me->GetFaction(), Foe = (Mine + 2) % 3, Body = MoonBody(EyeConquest::HomePlanet(Mine), 0);
	const FVector C = AEyeTerraPlaces::PlaceLocation(FGenerator::MoonBaseOf(Body));
	TArray<AEyeTerraEnemy*> Foes;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && It->GetSoldierFaction() == Foe && FVector::Dist2D(It->GetActorLocation(), C) < 9000.f) { Foes.Add(*It); }
	}
	const TCHAR* Who = bGuest ? TEXT("CLIENTE") : TEXT("OSPITE");
	if ((Tell -= Dt) < 0.f)
	{
		Tell = 4.f;
		UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo %s: passo %d, sbarco su %d di %d, resta %.0f s, nemici vicini %d, padrone %d, io %d sul corpo %d"), Who, Step, S.Raid.Body, S.Raid.Side,
			S.Raid.Length - (S.Clock - S.Raid.Start), Foes.Num(), EyeMoons::OwnerOf(this, Body), Mine, PlanetAtWorld(Me->GetActorLocation().X));
	}
	auto Next = [] { T = 0.f; ++Step; };
	if (bGuest)
	{
		switch (Step)
		{
		case 0: if (T > 6.f) { Me->Teleport(C + FVector(-250.f, 0.f, 30.f)); Next(); } break;
		case 1: if (Foes.Num() > 0) { Next(); } break;
		case 2: if (T > 4.f) { Me->SetView((Foes.Num() ? Foes[0]->GetActorLocation() - Me->GetActorLocation() : FVector::ForwardVector).Rotation().Yaw, -4.f); Next(); } break;
		case 3: if (T > 0.6f) { FScreenshotRequest::RequestScreenshot(TEXT("SbarcoDuo_cliente.png"), true, false); Next(); } break;
		case 4:
			if (T > 0.6f)
			{
				for (AEyeTerraEnemy* E : Foes) { E->TakeDamage(1.0e6f, FDamageEvent(), Me->GetController(), Me); }
				UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo CLIENTE: ne colpisco %d"), Foes.Num());
				Next();
			}
			break;
		case 5: if (T > 3.f) { UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo CLIENTE: vivi %d (0), sbarco finito %d (1), padrone %d (%d)"), Foes.Num(), IsMoon(S.Raid.Body) ? 0 : 1, EyeMoons::OwnerOf(this, Body), Mine); Next(); } break;
		case 6: if (EyeMoons::OwnerOf(this, Body) == Foe) { UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo CLIENTE: vedo la luna persa")); Next(); } break;
		default: break;
		}
		return;
	}
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	const bool bThere = All.ContainsByPredicate([&](const AEyeSurvivor* P) { return P && P != Me && FVector::Dist(P->GetActorLocation(), C) < 3000.f; });
	switch (Step)
	{
	case 0: if (!bThere) { T = 0.f; } else if (T > 8.f) { StartRaid(S, Foe, Body, 60.f); Next(); } break;
	case 1:
		if (!IsMoon(S.Raid.Body)) { UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo OSPITE: primo sbarco chiuso in %.0f s, padrone %d (deve essere %d)"), T, EyeMoons::OwnerOf(this, Body), Mine); Next(); }
		break;
	case 2: if (T > 5.f) { StartRaid(S, Foe, Body, 8.f); Next(); } break;
	case 3: if (T > 11.f) { UE_LOG(LogTemp, Display, TEXT("EyeSbarcoDuo OSPITE: secondo sbarco, padrone %d (deve essere %d)"), EyeMoons::OwnerOf(this, Body), Foe); Next(); } break;
	case 4: if (T > 5.f) { FPlatformMisc::RequestExit(false); Next(); } break;
	default: break;
	}
}
