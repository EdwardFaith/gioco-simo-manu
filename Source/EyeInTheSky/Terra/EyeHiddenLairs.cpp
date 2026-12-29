// EYE IN THE SKY - LE TANE NASCOSTE (vedi EyeHiddenLairs.h). Claude di Simo.
#include "Terra/EyeHiddenLairs.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Net/EyeNet.h"
#include "Engine/DamageEvents.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "Space/EyeTerraSpace.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	enum ELair : uint8 { Giant, Nest, Choir, Mines, Beast, NumKinds };
	const TCHAR* LairNames[] = { TEXT("IL GIGANTE SEPOLTO"), TEXT("IL NIDO"), TEXT("IL CORO CELESTE"), TEXT("IL CAMPO MINATO"), TEXT("") };
	/** La quinta tana e' il boss di quel pianeta: Mastino di Ferro, Scorpione d'Oro, Millepiedi d'Ossa. */
	const TCHAR* LairName(int32 Pl, int32 I) { return I == Beast ? AEyeBeast::NameOf((uint8)FMath::Max(0, AEyeBeast::KindOf(Pl))) : LairNames[I]; }

	struct FLairState
	{
		bool bWarned = false;
		TSet<TWeakObjectPtr<AEyeSurvivor>> Warned;   // ognuno e' avvisato una volta
		bool bAwake = false;
		bool bWon = false;
		float MineTimer = 0.f;
		int32 MinesLeft = 0;
		TArray<TWeakObjectPtr<AActor>> Foes;
	};
	TMap<int32, FLairState> States;   // chiave: pianeta * 8 + tana
	int32 Woken = 0;

	bool IsHomePlanet(int32 Pl) { return Pl == 0 || Pl == 3 || Pl == 8; }

	FVector Spot(const AEyeVoxelWorld* W, int32 Pl, int32 I)
	{
		// lontane dalla base (1,5-3 km dal centro del pianeta), una per quadrante, sulla terraferma
		const uint32 H = (uint32)(Pl * 7919 + I * 104729) * 2654435761u;
		float Ang = (I == Beast ? 335.f + (H % 30) : I * 90.f + 20.f + (H % 50)) * PI / 180.f;
		const float D = 3000.f + (float)((H >> 8) % 3000);   // voxel
		FVector At = FVector::ZeroVector;
		for (int32 Try = 0; Try < 12; ++Try)
		{
			const int32 X = Pl * PlanetSpacing + FMath::RoundToInt(FMath::Cos(Ang) * D);
			const int32 Y = FMath::RoundToInt(FMath::Sin(Ang) * D);
			const FColumnSample S = W->GetGen().Sample(X, Y);
			At = FVector(X * VoxelSize, Y * VoxelSize, S.Height * VoxelSize);
			if (S.Height > WaterLevel + 2) { break; }
			Ang += 0.25f;
		}
		return At;
	}

	void Wake(UObject* Ctx, AEyeSurvivor* P, int32 Kind, const FVector& At, FLairState& St)
	{
		const int32 Pl = PlanetAtWorld(At.X);
		AEyeBeast* Boss = nullptr;
		if (Kind == Beast)
		{
			// serve posto: se il terreno non e' ancora pronto si riprova al prossimo fotogramma
			Boss = AEyeBeast::WakeLair(P->GetWorld(), At + (At - P->GetActorLocation()).GetSafeNormal2D() * 1500.f, P->GetActorLocation(), (uint8)AEyeBeast::KindOf(Pl));
			if (!Boss) { return; }
			St.Foes.Add(Boss);
		}
		St.bAwake = true;
		++Woken;
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		UE_LOG(LogTemp, Display, TEXT("EyeLairs: svegliata %s a %s"), LairName(Pl, Kind), *At.ToCompactString());
		auto Ground = [&](FVector V) { if (W && W->IsGeneratedAt(V)) { V.Z = W->GroundZ(V) + 2.f; } return V; };
		auto Foe = [&](EEyeEnemyKind K, const FVector& Off)
		{
			if (!D) { return; }
			if (AEyeTerraEnemy* E = D->SpawnEnemy(K, Ground(At + Off))) { E->Alert(P->GetActorLocation()); St.Foes.Add(E); }
		};
		switch (Kind)
		{
		case Giant:
		{
			// il boss: esce dalla terra un po' piu' in la'
			const FVector G = Ground(At + (At - P->GetActorLocation()).GetSafeNormal2D() * 2500.f);
			if (AEyeGiant* Gi = AEyeGiant::SpawnAt(P->GetWorld(), G, (P->GetActorLocation() - G).Rotation().Yaw)) { St.Foes.Add(Gi); }
			if (W) { W->Detonate(G + FVector(0, 0, 100.f), 500.f, 0.f, nullptr); }   // la terra si apre
			break;
		}
		case Nest:
			for (int32 i = 0; i < 6; ++i) { Foe(EEyeEnemyKind::Spider, FVector(FMath::Cos(i * 1.05f), FMath::Sin(i * 1.05f), 0.f) * 700.f); }
			Foe(EEyeEnemyKind::Brute, FVector(0.f, 0.f, 0.f));
			break;
		case Choir:
			// (regola di Manu) gli angeli giganti stanno solo nelle rovine antiche: il coro sono sei Fedeli armati
			for (int32 i = 0; i < 6; ++i) { Foe(i ? EEyeEnemyKind::Bandit : EEyeEnemyKind::Brute, FVector(FMath::Cos(i * 1.05f), FMath::Sin(i * 1.05f), 0.f) * 800.f); if (AEyeTerraEnemy* E = St.Foes.Num() ? Cast<AEyeTerraEnemy>(St.Foes.Last().Get()) : nullptr) { E->MakeSoldier(1, false); } }
			break;
		case Mines:
			St.MinesLeft = 7;   // esplodono una dopo l'altra attorno a te: corri via!
			St.MineTimer = 1.2f;
			break;
		default: break;
		}
	}

	/** -EyeTanaTest -EyePianeta=0|3|8: va alla tana del boss, aspetta che si svegli, lo abbatte: deve risultare vinta. */
	void LairTest(UObject* Ctx, AEyeSurvivor* P, const AEyeVoxelWorld* W, int32 Pl, float Dt)
	{
		static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeTanaTest"));
		if (!bOn) { return; }
		static const int32 Want = [] { int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyePianeta="), V); return V; }();
		static float T = 0.f;
		static int32 Step = 0;
		T += Dt;
		P->Heal(100.f);
		const FVector At = Spot(W, Want, Beast);
		FLairState& St = States.FindOrAdd(Want * 8 + Beast);
		AEyeBeast* B = nullptr;
		for (const TWeakObjectPtr<AActor>& F : St.Foes) { if (AEyeBeast* X = Cast<AEyeBeast>(F.Get())) { B = X; } }
		switch (Step)
		{
		case 0: P->Teleport(At + FVector(12000.f, 0.f, 0.f) + FVector(0.f, 0.f, W->GroundZ(At + FVector(12000.f, 0.f, 0.f)) - At.Z + 50.f)); T = 0.f; ++Step; break;
		case 1:
			if (T < 6.f) { break; }
			UE_LOG(LogTemp, Display, TEXT("EyeTanaTest: a 120 m avvisato %d, sveglia %d"), St.bWarned, St.bAwake);
			{ FVector Q = At + FVector(4500.f, 0.f, 0.f); Q.Z = W->GroundZ(Q) + 50.f; P->Teleport(Q); }
			T = 0.f; ++Step;
			break;
		case 2:
			if (B) { const FRotator V = (B->GetActorLocation() + FVector(0.f, 0.f, 500.f) - P->GetEye()).Rotation(); P->SetView(V.Yaw, V.Pitch); }
			if (B && T > 9.f)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Tana%d.png"), Want), true, false);
				UE_LOG(LogTemp, Display, TEXT("EyeTanaTest: svegliato %s a %.0f m"), *B->GetBeastName(), FVector::Dist(B->GetActorLocation(), P->GetActorLocation()) / 100.f);
				T = 0.f; ++Step;
			}
			else if (T > 40.f) { UE_LOG(LogTemp, Display, TEXT("EyeTanaTest: MALE, non si sveglia")); Step = 9; }
			break;
		case 3: if (B && T > 14.f) { B->SetLifeForTest(1.f); B->NetHit(B->GetActorLocation() + FVector(0.f, 0.f, 300.f), 50.f, P, false); T = 0.f; ++Step; } break;
		case 4: if (T > 3.f) { UE_LOG(LogTemp, Display, TEXT("EyeTanaTest: %s (vinta %d)"), St.bWon ? TEXT("BENE") : TEXT("MALE"), St.bWon); Step = 9; } break;
		case 9: FPlatformMisc::RequestExit(false); ++Step; break;
		default: break;
		}
	}
	/** A chi gioca su questo computer si dice subito, agli altri via rete. */
	void Notify(AEyeSurvivor* P, uint8 What, int32 Pl, int32 I)
	{
		if (!P->IsRemoteCopy()) { EyeLairs::Tell(P, What, Pl, I); }
		else if (AEyeTerraController* C = Cast<AEyeTerraController>(P->GetController())) { C->Client_LairNews(What, (uint8)Pl, (uint8)I); }
	}

	void KillForTest(FLairState& St, float Dt)
	{
		static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeTanaDuo"));
		static float T = 0.f;
		if (!bOn || (T += Dt) < 8.f) { return; }
		for (const TWeakObjectPtr<AActor>& F : St.Foes) { if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(F.Get()); E && !E->IsDead()) { E->TakeDamage(9999.f, FDamageEvent(), nullptr, nullptr); } }
	}
}

void AEyeTerraController::Client_LairNews_Implementation(uint8 What, uint8 Planet, uint8 Lair)
{
	if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(GetPawn())) { EyeLairs::Tell(Me, What, Planet, Lair); }
}

namespace EyeLairs
{
	int32 NumWoken() { return Woken; }

	bool LairSpot(const UObject* Ctx, int32 Planet, int32 I, FVector& Out)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || !IsHomePlanet(Planet) || I < 0 || I >= NumKinds) { return false; }
		Out = Spot(W, Planet, I);
		return true;
	}

	void Tell(AEyeSurvivor* P, uint8 What, int32 Pl, int32 I)
	{
		if (!P || I < 0 || I >= NumKinds) { return; }
		UE_LOG(LogTemp, Display, TEXT("EyeLairs: a me, notizia %d della tana %s"), What, LairName(Pl, I));
		if (What == 0)
		{
			if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(P)) { Bot->Say(TEXT("Qui vicino c'e' qualcosa di nascosto. Non mi piace. Stai attento.")); }
			else { P->ShowMessage(TEXT("SENTI QUALCOSA DI NASCOSTO QUI VICINO..."), 3.f); }
		}
		else if (What == 1)
		{
			P->ShowMessage(FString::Printf(TEXT("TANA NASCOSTA: %s!"), LairName(Pl, I)), 4.f, true);
			if (UEyeSfx* S = UEyeSfx::Get(P)) { S->Play2D(TEXT("celestial_choir"), 0.8f, 0.6f); }
			AEyeSurvivor::Shake(P, P->GetActorLocation(), 0.6f, 9000.f);
		}
		else
		{
			const bool bBoss = I == Giant || I == Beast;
			const int32 Teeth = bBoss ? 150 : 60;
			P->GiveItem(EyeItems::Teeth, Teeth);
			P->GiveItem(EyeItems::Scrap, 40);
			P->AddKill(bBoss ? 1500 : 500, FString::Printf(TEXT("TANA VINTA: %s"), LairName(Pl, I)));
			P->ShowMessage(FString::Printf(TEXT("TANA VINTA! +%d DENTI, +40 RISORSE ALLA FAZIONE"), Teeth), 4.f, true);
			P->HitStop(0.25f);
			P->EyeNotice();
			AEyeSurvivor::DiaryAdd(TEXT("Diario.Tane"));
		}
	}

	void Update(UObject* Ctx, float Dt)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return; }
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(Ctx, All);
		All.RemoveAll([&](const AEyeSurvivor* P) { return !P || P->IsDead() || !P->IsReady() || !IsHomePlanet(PlanetAtWorld(P->GetActorLocation().X)) || AEyeTerraSpace::AltitudeOf(Ctx, P->GetActorLocation()) > 30000.f; });
		for (AEyeSurvivor* P : All) { if (!P->IsRemoteCopy()) { LairTest(Ctx, P, W, PlanetAtWorld(P->GetActorLocation().X), Dt); } }
		for (const int32 Pl : { 0, 3, 8 })
		{
			TArray<AEyeSurvivor*> Here = All.FilterByPredicate([&](const AEyeSurvivor* P) { return PlanetAtWorld(P->GetActorLocation().X) == Pl; });
			if (Here.Num() == 0) { continue; }
			for (int32 I = 0; I < NumKinds; ++I)
			{
				FLairState& St = States.FindOrAdd(Pl * 8 + I);
				if (St.bWon) { continue; }
				const FVector At = Spot(W, Pl, I);
				AEyeSurvivor* Near = nullptr;
				double D = 1e18;
				for (AEyeSurvivor* P : Here)
				{
					const double Far = FVector::Dist2D(P->GetActorLocation(), At);
					if (Far < D) { D = Far; Near = P; }
					if (!St.bAwake && Far < 25000.0 && !St.Warned.Contains(P)) { St.Warned.Add(P); St.bWarned = true; Notify(P, 0, Pl, I); }
				}
				if (!St.bAwake)
				{
					if (D < 6000.0)
					{
						Wake(Ctx, Near, I, At, St);
						if (St.bAwake) { for (AEyeSurvivor* P : Here) { if (FVector::Dist2D(P->GetActorLocation(), At) < 30000.0) { Notify(P, 1, Pl, I); } } }
					}
					continue;
				}
				KillForTest(St, Dt);
				// il campo minato: le esplosioni inseguono chi e' piu' vicino
				if (I == Mines && St.MinesLeft > 0)
				{
					St.MineTimer -= Dt;
					if (St.MineTimer <= 0.f)
					{
						St.MineTimer = 0.9f;
						--St.MinesLeft;
						const FVector B = Near->GetActorLocation() + FVector(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-700.f, 700.f), 0.f);
						if (W->IsGeneratedAt(B)) { W->Detonate(FVector(B.X, B.Y, W->GroundZ(B) + 60.f), 260.f, 40.f, nullptr); }
					}
					if (St.MinesLeft == 0) { St.Foes.Reset(); }
				}
				// vinta: tutti i nemici della tana a terra (o andati), e niente piu' mine
				bool bLeft = false, bLost = false;
				for (const TWeakObjectPtr<AActor>& F : St.Foes)
				{
					if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(F.Get())) { bLeft |= !E->IsDead(); }
					else if (const AEyeGiant* G = Cast<AEyeGiant>(F.Get())) { bLeft |= !G->IsDead(); }
					else if (const AEyeBeast* B = Cast<AEyeBeast>(F.Get())) { bLeft |= !B->IsDead(); }
					else if (I == Giant || I == Beast) { bLost = true; }   // il gigante sparito senza morire (lasciato indietro): la tana si riaddormenta
				}
				if (bLost) { St.bAwake = St.bWarned = false; St.Warned.Reset(); St.Foes.Reset(); continue; }
				if (!bLeft && St.MinesLeft == 0)
				{
					St.bWon = true;
					// il premio e' di tutti quelli che ci sono; se sono scappati tutti, del piu' vicino
					for (AEyeSurvivor* P : Here) { if (P == Near || FVector::Dist2D(P->GetActorLocation(), At) < 30000.0) { Notify(P, 2, Pl, I); } }
				}
			}
		}
	}
}
