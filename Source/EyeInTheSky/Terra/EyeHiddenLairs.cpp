// EYE IN THE SKY - LE TANE NASCOSTE (vedi EyeHiddenLairs.h). Claude di Simo.
#include "Terra/EyeHiddenLairs.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "Space/EyeTerraSpace.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	enum ELair : uint8 { Giant, Nest, Choir, Mines, NumKinds };
	const TCHAR* LairName[] = { TEXT("IL GIGANTE SEPOLTO"), TEXT("IL NIDO"), TEXT("IL CORO CELESTE"), TEXT("IL CAMPO MINATO") };

	struct FLairState
	{
		bool bWarned = false;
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
		float Ang = (I * 90.f + 20.f + (H % 50)) * PI / 180.f;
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
		St.bAwake = true;
		++Woken;
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Ctx);
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		P->ShowMessage(FString::Printf(TEXT("TANA NASCOSTA: %s!"), LairName[Kind]), 4.f, true);
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play2D(TEXT("celestial_choir"), 0.8f, 0.6f); }
		AEyeSurvivor::Shake(Ctx, P->GetActorLocation(), 0.6f, 9000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeLairs: svegliata %s a %s"), LairName[Kind], *At.ToCompactString());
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
			Foe(EEyeEnemyKind::Wheel, FVector(0.f, 0.f, 1800.f));
			Foe(EEyeEnemyKind::Seraph, FVector(900.f, 0.f, 1400.f));
			Foe(EEyeEnemyKind::Seraph, FVector(-900.f, 0.f, 1400.f));
			break;
		case Mines:
			St.MinesLeft = 7;   // esplodono una dopo l'altra attorno a te: corri via!
			St.MineTimer = 1.2f;
			break;
		default: break;
		}
	}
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

	void Update(UObject* Ctx, AEyeSurvivor* P, float Dt, bool bHomePlanet)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!P || !W || P->IsDead() || P->IsRemoteCopy()) { return; }
		const FVector Me = P->GetActorLocation();
		const int32 Pl = PlanetAtWorld(Me.X);
		if (!IsHomePlanet(Pl) || AEyeTerraSpace::AltitudeOf(Ctx, Me) > 30000.f) { return; }
		for (int32 I = 0; I < NumKinds; ++I)
		{
			FLairState& St = States.FindOrAdd(Pl * 8 + I);
			if (St.bWon) { continue; }
			const FVector At = Spot(W, Pl, I);
			const float D = FVector::Dist2D(Me, At);
			if (!St.bAwake)
			{
				if (!St.bWarned && D < 25000.f)
				{
					St.bWarned = true;
					if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Ctx)) { Bot->Say(TEXT("Qui vicino c'e' qualcosa di nascosto. Non mi piace. Stai attento.")); }
					else { P->ShowMessage(TEXT("SENTI QUALCOSA DI NASCOSTO QUI VICINO..."), 3.f); }
				}
				if (D < 6000.f && P->IsReady()) { Wake(Ctx, P, I, At, St); }
				continue;
			}
			// il campo minato: le esplosioni ti inseguono
			if (I == Mines && St.MinesLeft > 0)
			{
				St.MineTimer -= Dt;
				if (St.MineTimer <= 0.f)
				{
					St.MineTimer = 0.9f;
					--St.MinesLeft;
					const FVector B = Me + FVector(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-700.f, 700.f), 0.f);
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
				else if (I == Giant) { bLost = true; }   // il gigante sparito senza morire (lasciato indietro): la tana si riaddormenta
			}
			if (bLost) { St.bAwake = false; St.bWarned = false; St.Foes.Reset(); continue; }
			if (!bLeft && St.MinesLeft == 0)
			{
				St.bWon = true;
				const int32 Teeth = I == Giant ? 150 : 60;
				P->GiveItem(EyeItems::Teeth, Teeth);
				P->GiveItem(EyeItems::Scrap, 40);
				P->AddKill(I == Giant ? 1500 : 500, FString::Printf(TEXT("TANA VINTA: %s"), LairName[I]));
				P->ShowMessage(FString::Printf(TEXT("TANA VINTA! +%d DENTI, +40 RISORSE ALLA FAZIONE"), Teeth), 4.f, true);
				P->HitStop(0.25f);
				P->EyeNotice();
				AEyeSurvivor::DiaryAdd(TEXT("Diario.Tane"));
			}
		}
	}
}
