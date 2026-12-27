#include "Terra/EyeSituations.h"
#include "Net/EyeNet.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	enum EEyeScenetta : int32 { Mass = 0, Supper, Walk, Runaway, Feast, NumScenes };
	struct FEyeScenetta
	{
		TWeakObjectPtr<UWorld> World;
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Cast, Foes;
		TWeakObjectPtr<AEyeTerraEnemy> Lead;
		TWeakObjectPtr<AEyeSurvivor> Host;
		FVector At = FVector::ZeroVector, Dir = FVector::ForwardVector;
		int32 Kind = -1, Last = -1, Planet = -1;
		float Ground = 0.f, Wait = 0.f, Life = 0.f, Step = 0.f;
		bool bTold = false;
	};
	FEyeScenetta GS;

	bool Flat(const AEyeVoxelWorld* W, const FVector& P, FVector& Out)
	{
		if (!W->IsGeneratedAt(P)) { return false; }
		const float Z = W->GroundZ(P);
		if (Z < WaterLevel * VoxelSize + 60.f) { return false; }
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector Q = P + FRotator(0.f, i * 45.f, 0.f).Vector() * (i % 2 ? 650.f : 380.f);
			if (!W->IsGeneratedAt(Q) || FMath::Abs(W->GroundZ(Q) - Z) > 160.f) { return false; }
		}
		Out = FVector(P.X, P.Y, Z);
		return true;
	}

	AEyeTerraEnemy* Put(AEyeTerraDirector* D, const AEyeVoxelWorld* W, FVector P, int32 Faction, const FVector& Look, bool bHold)
	{
		P.Z = W->GroundZ(P) + 8.f;
		AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, P);
		if (!E) { return nullptr; }
		if (Faction >= 0) { E->MakeSoldier(Faction, false); } else { E->SetTeam(EyeTeam::Bandits, false); }
		const float Yw = (Look - P).Rotation().Yaw;
		E->SetPost(P, Yw, bHold);
		E->SetActorRotation(FRotator(0.f, Yw, 0.f));
		return E;
	}

	void Clear()
	{
		for (TArray<TWeakObjectPtr<AEyeTerraEnemy>>* L : { &GS.Cast, &GS.Foes })
		{
			for (TWeakObjectPtr<AEyeTerraEnemy>& E : *L) { if (E.IsValid() && !E->IsDead() && !E->IsAlly()) { E->Destroy(); } }
			L->Reset();
		}
		GS.Lead = nullptr; GS.Kind = -1;
	}

	bool Begin(UObject* Ctx, AEyeSurvivor* S, int32 Kind, float Near, float Far)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
		if (!W || !D) { return false; }
		const FVector L = S->GetActorLocation();
		FVector C;
		bool bOk = false;
		for (int32 i = 0; i < 24 && !bOk; ++i) { bOk = Flat(W, L + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(Near, Far), C); }
		if (!bOk) { return false; }
		GS.Kind = GS.Last = Kind; GS.At = C; GS.Host = S; GS.Life = 0.f; GS.Step = 0.f; GS.bTold = false; GS.Planet = PlanetAtWorld(C.X);
		// la fila e chi scappa vengono verso di te, ma ti passano accanto
		const FVector To = (L - C).GetSafeNormal2D();
		GS.Dir = (To + FVector(-To.Y, To.X, 0.f) * 0.35f).GetSafeNormal2D();
		auto Ring = [&](int32 i, int32 N, float R) { return C + FRotator(0.f, 360.f * i / N, 0.f).Vector() * R; };
		auto Add = [](TArray<TWeakObjectPtr<AEyeTerraEnemy>>& To2, AEyeTerraEnemy* E) { if (E) { To2.Add(E); } return E; };
		switch (Kind)
		{
		case Mass:
			for (int32 i = 0; i < 6; ++i) { Add(GS.Cast, Put(D, W, Ring(i, 6, 330.f), 1, C, true)); }
			for (int32 i = 0; i < 6; ++i)
			{
				const FVector P = C - To * 3000.f + FVector(-To.Y, To.X, 0.f) * ((i - 2.5f) * 260.f);
				if (!W->IsGeneratedAt(P)) { continue; }
				if (AEyeTerraEnemy* E = Add(GS.Foes, Put(D, W, P, 2, C, false))) { E->SetPost(Ring(i, 6, 420.f), 0.f, false); E->Alert(C); }
			}
			break;
		case Supper:
			for (int32 i = 0; i < 5; ++i) { if (AEyeTerraEnemy* E = Add(GS.Cast, Put(D, W, Ring(i, 5, 190.f), 0, C, true))) { E->SetArmed(false); E->SetTeam(EyeTeam::Civilians, false); } }
			break;
		case Walk:
			for (int32 i = 0; i < 7; ++i)
			{
				const FVector P = C - GS.Dir * (i * 210.f);
				if (i == 3) { FVector Q = P; Q.Z = W->GroundZ(P) + 8.f; GS.Lead = Add(GS.Cast, D->SpawnEnemy(EEyeEnemyKind::Trader, Q)); }
				else { Add(GS.Cast, Put(D, W, P, -1, P + GS.Dir * 500.f, false)); }
			}
			break;
		case Runaway:
			GS.Lead = Add(GS.Cast, Put(D, W, C, -1, L, false));
			if (GS.Lead.IsValid()) { GS.Lead->SetArmed(false); }
			for (int32 i = 0; i < 4; ++i)
			{
				const FVector P = C - GS.Dir * (2300.f + (i % 2) * 300.f) + FVector(-GS.Dir.Y, GS.Dir.X, 0.f) * ((i - 1.5f) * 340.f);
				if (AEyeTerraEnemy* E = W->IsGeneratedAt(P) ? Add(GS.Foes, Put(D, W, P, 0, C, false)) : nullptr) { E->Alert(C); }
			}
			break;
		case Feast:
			for (int32 i = 0; i < 3; ++i) { if (AEyeTerraEnemy* E = Add(GS.Cast, Put(D, W, Ring(i, 3, 130.f), 1, C, true))) { E->DebugKill(FRotator(0.f, i * 120.f, 0.f).Vector()); } }
			for (int32 i = 0; i < 5; ++i) { Add(GS.Foes, Put(D, W, Ring(i, 5, 300.f), 2, C, true)); }
			break;
		}
		UE_LOG(LogTemp, Display, TEXT("EyeSituazioni: scena %d a %s, %d + %d persone"), Kind, *C.ToCompactString(), GS.Cast.Num(), GS.Foes.Num());
		return true;
	}

	int32 Alive(const TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L) { int32 N = 0; for (const TWeakObjectPtr<AEyeTerraEnemy>& E : L) { N += E.IsValid() && !E->IsDead() ? 1 : 0; } return N; }

	void Play(UObject* Ctx, float Dt)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		AEyeWar* War = AEyeWar::Get(Ctx);
		GS.Life += Dt;
		float Near = 0.f;
		const FVector Where = GS.Lead.IsValid() ? GS.Lead->GetActorLocation() : GS.At;
		AEyeSurvivor* S = EyeNet::NearestSurvivor(Ctx, Where, &Near);
		if (!S || !W || Near > 26000.f || GS.Life > 420.f || (GS.Life > 60.f && Alive(GS.Cast) + Alive(GS.Foes) == 0)) { Clear(); return; }
		if (!GS.bTold && Near < 6500.f && War)
		{
			GS.bTold = true;
			static const TCHAR* Say[NumScenes] = { TEXT("DEI FEDELI STANNO PREGANDO PER UN DIO MORTO. I FNORD LI HANNO SENTITI"), TEXT("DEI ROBOT SEDUTI IN CERCHIO FANNO FINTA DI CENARE, COME FACEVANO GLI UMANI"),
				TEXT("UNA FILA DI SINTETICI PORTA IN GIRO QUELLO CHE RESTA DEL 2030"), TEXT("UN SINTETICO SCAPPA DAI SEGUACI DELL'OCCHIO. SE LO SALVI, VIENE CON TE"), TEXT("I FNORD STANNO MANGIANDO I CADUTI") };
			War->Announce(Say[GS.Kind], GS.At, 9000.f);
		}
		if ((GS.Step -= Dt) > 0.f) { return; }
		GS.Step = 1.5f;
		if (GS.Kind == Walk || GS.Kind == Runaway)
		{
			// un tratto di strada per volta, dove il mondo c'e'
			for (int32 i = 0; i < GS.Cast.Num(); ++i)
			{
				AEyeTerraEnemy* E = GS.Cast[i].Get();
				if (!E || E->IsDead() || E->IsAlly()) { continue; }
				const FVector P = E->GetActorLocation();
				FVector Go = GS.Dir;
				if (GS.Kind == Walk && i > 0) { if (const AEyeTerraEnemy* B = GS.Cast[i - 1].Get(); B && !B->IsDead()) { Go = B->GetActorLocation() - GS.Dir * 210.f - P; if (Go.Size2D() < 60.f) { continue; } Go = Go.GetClampedToMaxSize2D(700.f) / 700.f; } }
				FVector To = P + Go * (GS.Kind == Runaway ? 1100.f : 700.f);
				if (!W->IsGeneratedAt(To)) { continue; }
				To.Z = W->GroundNear(FVector(To.X, To.Y, P.Z), 250.f);
				E->SetPost(To, Go.Rotation().Yaw, false);
			}
		}
		if (GS.Kind == Runaway)
		{
			AEyeTerraEnemy* E = GS.Lead.Get();
			if (E && !E->IsDead() && !E->IsAlly())
			{
				for (TWeakObjectPtr<AEyeTerraEnemy>& F : GS.Foes) { if (F.IsValid() && !F->IsDead()) { F->Alert(E->GetActorLocation()); } }
				if (GS.Foes.Num() > 0 && Alive(GS.Foes) == 0 && Near < 9000.f)
				{
					E->SetArmed(true); E->ClearPost(); E->Recruit(S);
					if (War) { War->Announce(TEXT("IL SINTETICO E' SALVO: VIENE CON TE"), E->GetActorLocation(), 12000.f); }
				}
			}
		}
	}

	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
	{
		static float T = 0.f; static int32 K = 0, Shot = 0;
		T += Dt;
		if (T < 18.f || !Me->IsReady()) { return; }
		// via dalla capitale: li' l'esercito di casa finirebbe la scena in due secondi
		static bool bAway = false;
		if (!bAway)
		{
			bAway = true; Me->bGodMode = true;
			FVector To = Me->GetActorLocation() + FVector(0.f, 80000.f, 0.f);
			if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx)) { To.Z = W->GroundZ(To) + 200.f; }
			Me->Teleport(To); T = -4.f; return;
		}
		if (GS.Kind < 0)
		{
			if (K >= NumScenes) { UE_LOG(LogTemp, Display, TEXT("EyeSituazioniTest: fine")); FPlatformMisc::RequestExit(false); T = -1000.f; return; }
			if (Begin(Ctx, Me, K, 1500.f, 2600.f)) { ++K; Shot = 0; } else { T = 16.f; }
			return;
		}
		const FVector At = GS.Lead.IsValid() ? GS.Lead->GetActorLocation() : GS.At;
		if (Shot < 2 && GS.Life < 6.f && GS.Life > 1.f) { const FRotator Vw = (At + FVector(0.f, 0.f, 90.f) - Me->GetActorLocation()).Rotation(); Me->SetView(Vw.Yaw, Vw.Pitch); }
		if (AController* C = Me->GetController()) { C->SetControlRotation((At + FVector(0.f, 0.f, 90.f) - Me->GetPawnViewLocation()).Rotation()); }
		if (Shot < 2 && GS.Life > 2.5f + Shot * 4.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Situazione%d_%d"), GS.Kind, Shot), true, false); ++Shot; }
		if (GS.Life > 10.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSituazioniTest: scena %d vivi %d e %d"), GS.Kind, Alive(GS.Cast), Alive(GS.Foes));
			Clear();
		}
	}
}

void EyeSituations::Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || EyeNet::IsClient(Ctx)) { return; }
	if (GS.World.Get() != World) { GS = FEyeScenetta(); GS.World = World; GS.Wait = 40.f; }
	if (GS.Kind >= 0) { Play(Ctx, Dt); }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSituazioniTest"));
	if (bTest) { if (Me) { Test(Ctx, Me, Dt); } return; }
	if (GS.Kind >= 0 || !Me || EyeFrontline::Playing()) { return; }
	static const bool bAnyTest = FString(FCommandLine::Get()).Contains(TEXT("Test")) || FString(FCommandLine::Get()).Contains(TEXT("EyeScenari"));
	if (bAnyTest) { return; }
	// da un minuto e mezzo a piedi sullo stesso pianeta
	const FVector L = Me->GetActorLocation();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	const int32 Pl = PlanetAtWorld(L.X);
	if (!W || Me->IsDead() || !Me->IsReady() || W->IsSuspended() || !W->IsGeneratedAt(L) || L.Z - W->GroundZ(L) > 1500.f || Pl != GS.Planet) { GS.Ground = 0.f; GS.Planet = Pl; return; }
	GS.Ground += Dt;
	GS.Wait -= Dt;
	if (GS.Ground < 90.f || GS.Wait > 0.f) { return; }
	GS.Wait = 12.f;
	if (const AEyeSkyWar* Sky = AEyeSkyWar::Get(Ctx)) { for (int32 i = 0; i < 3; ++i) { if (FVector::Dist2D(Sky->GetCapitalCenter(i), L) < 45000.f) { return; } } }
	int32 K = FMath::RandRange(0, NumScenes - 1);
	if (K == GS.Last) { K = (K + 1) % NumScenes; }
	if (Begin(Ctx, Me, K, 6000.f, 11000.f)) { GS.Wait = FMath::FRandRange(130.f, 200.f); }
}
