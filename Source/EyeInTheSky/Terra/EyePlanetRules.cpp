#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSfx.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	struct FBurnCell { FIntVector V; float Left; int32 Step; };
	struct FGrowCell { FIntVector V; double At; };
	struct FLavaCell { FIntVector V; float Left, Next; int32 Heat; };
	struct FMeltCell { FIntVector V; float Left; };
	struct FBombT { FVector From, To; float Time, Total; };
	struct FGasT { FVector At; FIntPoint Key; };

	struct FRules
	{
		TWeakObjectPtr<UWorld> World;
		float ExhaleClock = 0.f;
        float Guard = 1.f;            // la protezione, 0..1
		int32 GuardPlanet = -1;
		bool bShow = false;
		float Seen = 0.f, SeenWait = 0.f, SeenNext = 0.f;
		float Crack = 0.f; FVector CrackAt = FVector::ZeroVector; bool bWarned = false;
		TArray<FBurnCell> Burn;
		float BurnHurt = 0.f;
		TMap<FIntVector, uint8> Was;  // le piante e la carne tolte: cosa c'era
		TArray<FGrowCell> Grow; int32 GrowHead = 0; float GrowNext = 0.f;
		TArray<FLavaCell> Lava;
		TArray<FMeltCell> Melt;
		TArray<FBombT> Bombs; float BombNext = 3.f; bool bErupting = false;
		TArray<FGasT> Gas; TMap<FIntPoint, double> Popped; float GasNext = 0.f, GasPuff = 0.f;
		TArray<TPair<FVector, float>> Pops;
		bool bGrowing = false;
		int32 NumGrown = 0, NumBurned = 0, NumMelted = 0, NumPops = 0, NumBombs = 0, NumSeen = 0, NumIce = 0;   // per le prove
	};
	FRules GR;
	FRules& Rules(const UObject* Ctx)
	{
		UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		if (GR.World.Get() != World) { GR = FRules(); GR.World = World; }
		return GR;
	}

	float GrowDelay() { static const bool bFast = FParse::Param(FCommandLine::Get(), TEXT("EyeRegoleTest")); return bFast ? 7.f : 150.f; }
	uint8 Plain(uint8 T) { return T & (uint8)~BloodFlag; }
	bool IsJungle(int32 Pl) { return Pl == 2 || Pl == 7; }
	/** Quanto facilmente prende fuoco (0 = non brucia). */
	float Flame(uint8 T)
	{
		switch (Plain(T))
		{
		case LeafDark: case Web: return 0.95f;
		case FungusCap: case PaleCap: case FungusGlow: case JellyGlow: case EyeWhite: case Iris: case Pupil: return 0.6f;
		case Bark: return 0.5f;
		case Moss: return 0.13f;
		default: return 0.f;
		}
	}
	bool IsFlesh(uint8 T) { T = Plain(T); return T == Flesh || T == FleshDark || T == Vein || T == FleshRed; }
	bool Regrows(int32 Pl, uint8 T) { return IsJungle(Pl) ? Flame(T) > 0.f : (Pl == 8 && IsFlesh(T)); }

	void Say(AEyeSurvivor* Me, const TCHAR* Text, float Time = 3.f) { if (Me) { Me->ShowMessage(Text, Time, false); } }

	void Light(FRules& R, AEyeVoxelWorld* W, const FIntVector& V, int32 Step)
	{
		if (R.Burn.Num() >= 130 || Flame(W->GetVoxel(V)) <= 0.f || W->IsBaseLocked(V)) { return; }
		W->SetVoxel(V, Ember);
		if (Plain(W->GetVoxel(V)) == Ember) { R.Burn.Add({ V, FMath::FRandRange(1.4f, 3.2f), Step }); ++R.NumBurned; }
	}

	void TickBurn(FRules& R, AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt)
	{
		AEyeTerraFX* FX = AEyeTerraFX::Get(W);
		const float Wet = R.Burn.Num() ? EyeClimate::Rain(W, PlanetAt(R.Burn[0].V.X)) : 0.f;
		for (int32 i = R.Burn.Num() - 1; i >= 0; --i)
		{
			FBurnCell& B = R.Burn[i];
			B.Left -= Dt;
			const FVector P = AEyeVoxelWorld::VoxelCenter(B.V);
			if (FX && FMath::FRand() < Dt * 2.2f)
			{
				FX->Sparks(P + FVector(0, 0, 30.f), FVector::UpVector, 2, FLinearColor(1.f, 0.42f, 0.08f), 260.f);
				if (FMath::FRand() < 0.4f) { FX->Smoke(P + FVector(0, 0, 60.f), 1, 60.f, FLinearColor(0.07f, 0.065f, 0.06f), 3.f, 170.f); }
			}
			if (B.Left > 0.f) { continue; }
			const FBurnCell C = B;
			R.Burn.RemoveAtSwap(i);
			// a terra resta la cenere, le foglie spariscono
			const uint8* Old = R.Was.Find(C.V);
			W->SetVoxel(C.V, Old && *Old == Moss ? Scorched : 0);
			const float Life = FMath::Clamp(1.6f - C.Step / 14.f, 0.f, 1.f) * (1.f - 0.6f * Wet);
			for (int32 k = 0; k < 22; ++k)
			{
				const FIntVector N = C.V + FIntVector(FMath::RandRange(-2, 2), FMath::RandRange(-2, 2), FMath::RandRange(-1, 3));
				if (FMath::FRand() < Flame(W->GetVoxel(N)) * Life * 0.4f) { Light(R, W, N, C.Step + 1); }
			}
		}
		if (!R.Burn.Num() || (R.BurnHurt -= Dt) > 0.f) { return; }
		R.BurnHurt = 0.5f;
		auto Near = [&R](const FVector& At, float Reach)
		{
			for (const FBurnCell& B : R.Burn) { if (FVector::DistSquared(AEyeVoxelWorld::VoxelCenter(B.V), At) < FMath::Square(Reach)) { return true; } }
			return false;
		};
		EyeImpact::FScope Hot(EyeImpact::Fire, 0.2f);
		if (Me && !Me->IsDead() && !Me->GetDriving() && Near(Me->GetActorLocation() + FVector(0, 0, 70.f), 130.f)) { Me->TakeDamage(2.f, FDamageEvent(), nullptr, nullptr); }
		TArray<AEyeTerraEnemy*> Hit;
		for (TActorIterator<AEyeTerraEnemy> It(W->GetWorld()); It; ++It) { if (!It->IsDead() && Near(It->GetActorLocation() + FVector(0, 0, 70.f), 170.f)) { Hit.Add(*It); } }
		for (AEyeTerraEnemy* E : Hit) { E->TakeDamage(12.f, FDamageEvent(), nullptr, Me); }
	}

	void TickGrow(FRules& R, AEyeVoxelWorld* W, float Dt)
	{
		if ((R.GrowNext -= Dt) > 0.f || R.GrowHead >= R.Grow.Num()) { return; }
		R.GrowNext = 0.2f;
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(W, All);
		const double Now = W->GetWorld()->GetTimeSeconds();
		for (int32 n = 0; n < 60 && R.GrowHead < R.Grow.Num() && R.Grow[R.GrowHead].At <= Now; ++n)
		{
			const FIntVector V = R.Grow[R.GrowHead++].V;
			const uint8* Old = R.Was.Find(V);
			if (!Old) { continue; }
			const FVector P = AEyeVoxelWorld::VoxelCenter(V);
			const uint8 There = Plain(W->GetVoxel(V));
			bool bCan = W->IsGeneratedAt(P) && (There == 0 || There == Scorched);
			// ricresce attaccata a qualcosa, mai addosso a qualcuno
			if (bCan)
			{
				bCan = There == Scorched;
				static const FIntVector Side[6] = { { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 } };
				for (int32 k = 0; k < (*Old == Moss || R.Was.Contains(V + Side[0]) ? 1 : 6) && !bCan; ++k) { bCan = W->IsSolid(V + Side[k]); }   // dal basso: prima quello che sta sotto
				for (const AEyeSurvivor* A : All) { bCan &= !A || FVector::DistSquared(A->GetActorLocation() + FVector(0, 0, 80.f), P) > FMath::Square(260.f); }
			}
			if (!bCan) { R.Grow.Add({ V, Now + (W->IsGeneratedAt(P) ? 3.0 : 25.0) }); continue; }
			const uint8 T = *Old;
			R.Was.Remove(V);
			R.bGrowing = true;
			W->SetVoxel(V, T);
			R.bGrowing = false;
			++R.NumGrown;
		}
		if (R.GrowHead > 4000) { R.Grow.RemoveAt(0, R.GrowHead); R.GrowHead = 0; }
	}

	void AddLava(FRules& R, AEyeVoxelWorld* W, const FIntVector& V, int32 Heat, float Life)
	{
		const uint8 T = W->GetVoxel(V);
		if (T == 0 || T == 255 || Block(T).Hits == 255 || W->IsBaseLocked(V) || R.Lava.Num() > 220) { return; }
		W->SetVoxel(V, Ember);
		R.Lava.Add({ V, Life, FMath::FRandRange(0.8f, 1.8f), Heat });
		++R.NumMelted;
	}

	void TickLava(FRules& R, AEyeVoxelWorld* W, float Dt)
	{
		for (int32 i = R.Melt.Num() - 1; i >= 0; --i)
		{
			if ((R.Melt[i].Left -= Dt) > 0.f) { continue; }
			const FIntVector V = R.Melt[i].V;
			R.Melt.RemoveAtSwap(i);
			if (Plain(W->GetVoxel(V)) != Ember) { AddLava(R, W, V, 1, 14.f); }
		}
		static const FIntVector Side[5] = { { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
		for (int32 i = R.Lava.Num() - 1; i >= 0; --i)
		{
			FLavaCell& L = R.Lava[i];
			L.Left -= Dt; L.Next -= Dt;
			if (L.Left <= 0.f)
			{
				const FIntVector V = L.V;
				R.Lava.RemoveAtSwap(i);
				if (Plain(W->GetVoxel(V)) == Ember) { W->SetVoxel(V, DarkRock); }
				continue;
			}
			if (L.Next <= 0.f && L.Heat > 0)
			{
				L.Next = FMath::FRandRange(1.f, 2.f);
				const FIntVector N = L.V + Side[FMath::RandHelper(5)];
				const int32 Heat = --L.Heat;
				const float Life = L.Left;
				if (const uint8 T = Plain(W->GetVoxel(N)); T != Ember)
				{
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(W); FX && T) { FX->Smoke(AEyeVoxelWorld::VoxelCenter(N), 1, 50.f, FLinearColor(0.1f, 0.09f, 0.085f), 2.f, 130.f); }
					AddLava(R, W, N, Heat, Life);   // (L non vale piu': la lista puo' essersi spostata)
				}
			}
		}
	}

	void TickEruption(FRules& R, AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt, bool bOn)
	{
		AEyeTerraFX* FX = AEyeTerraFX::Get(W);
		if (bOn && !R.bErupting) { Say(Me, TEXT("ERUZIONE! CADONO BOMBE DI LAVA: GUARDA IL CIELO E SPOSTATI"), 5.f); R.BombNext = 3.f; }
		R.bErupting = bOn;
		if (bOn && (R.BombNext -= Dt) <= 0.f && R.Bombs.Num() < 4)
		{
			R.BombNext = FMath::FRandRange(3.5f, 6.5f);
			const FVector Me0 = Me->GetActorLocation();
			FVector To = Me0 + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(1600.f, 5200.f);
			// in due vicini le bombe le fa chi ospita; la nave-casa e le basi si salvano
			bool bOk = W->IsGeneratedAt(To);
			if (EyeNet::IsClient(W))
			{
				TArray<AEyeSurvivor*> All;
				EyeNet::Survivors(W, All);
				for (const AEyeSurvivor* A : All) { bOk &= !A || A == Me || FVector::Dist2D(A->GetActorLocation(), Me0) > 12000.f; }
			}
			if (const AEyeTerraBase* B = AEyeTerraBase::Get(W)) { bOk &= FVector::Dist2D(B->GetShipCenter(), To) > 4000.f; }
			if (bOk)
			{
				To.Z = W->GroundZ(To);
				const FVector From = To + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 6000.f + FVector(0, 0, 13000.f);
				R.Bombs.Add({ From, To, 0.f, 2.6f });
				if (UEyeSfx* Sfx = UEyeSfx::Get(W)) { Sfx->PlayFar(TEXT("explosion_far"), From, 0.6f, 0.7f, 60000.f); }
			}
		}
		for (int32 i = R.Bombs.Num() - 1; i >= 0; --i)
		{
			FBombT& B = R.Bombs[i];
			const float A0 = B.Time / B.Total;
			B.Time += Dt;
			const float A1 = FMath::Min(1.f, B.Time / B.Total);
			const FVector P = FMath::Lerp(B.From, B.To, A1 * A1 * 0.4f + A1 * 0.6f), Q = FMath::Lerp(B.From, B.To, A0 * A0 * 0.4f + A0 * 0.6f);
			if (FX)
			{
				FX->Beam(Q, P, FLinearColor(1.f, 0.35f, 0.06f), 55.f, 0.35f);
				if (FMath::FRand() < 0.7f) { FX->Smoke(P, 1, 120.f, FLinearColor(0.08f, 0.06f, 0.055f), 2.5f, 30.f); }
				// dove cade: scintille a terra
				if (FMath::FRand() < Dt * 14.f) { FX->Sparks(B.To + FVector(FMath::FRandRange(-240.f, 240.f), FMath::FRandRange(-240.f, 240.f), 20.f), FVector::UpVector, 3, FLinearColor(1.f, 0.25f, 0.04f), 350.f); }
			}
			if (A1 < 1.f) { continue; }
			const FVector To = B.To;
			R.Bombs.RemoveAtSwap(i);
			++R.NumBombs;
			{
				EyeImpact::FScope Blow(EyeImpact::Blast, 0.9f);
				W->Detonate(To + FVector(0, 0, 20.f), 250.f, 42.f, nullptr);
			}
			for (int32 k = 0; k < 16; ++k)
			{
				const FVector G = To + FVector(FMath::FRandRange(-330.f, 330.f), FMath::FRandRange(-330.f, 330.f), 0.f);
				AddLava(R, W, AEyeVoxelWorld::ToVoxel(FVector(G.X, G.Y, W->GroundNear(G, 300.f) - 25.f)), 3, FMath::FRandRange(16.f, 28.f));
			}
		}
	}

	// --- VELO: le sacche di gas (una casella di 60 m su due circa, uguali per tutti) ---
	constexpr int32 GasCell = 120;
	constexpr float GasR = 330.f;
	bool GasAt(const AEyeVoxelWorld* W, const FIntPoint& K, FVector& Out)
	{
		const uint32 H = Hash(K.X, K.Y, 0x6A5u);
		if (Hash01(H) > 0.5f) { return false; }
		const int32 X = K.X * GasCell + 20 + (int32)(Hash01(H * 3u) * (GasCell - 40)), Y = K.Y * GasCell + 20 + (int32)(Hash01(H * 7u) * (GasCell - 40));
		const FColumnSample S = W->GetGen().SampleNow(X, Y);
		if (S.CityWeight > 0.3f) { return false; }
		const FVector P(X * VoxelSize, Y * VoxelSize, FMath::Max(S.Height, WaterLevel) * VoxelSize);
		Out = FVector(P.X, P.Y, W->IsGeneratedAt(P) ? W->GroundNear(P + FVector(0, 0, 100.f), 500.f) + 130.f : P.Z + 130.f);
		return true;
	}

	void PopGas(FRules& R, int32 i, float Delay)
	{
		R.Popped.Add(R.Gas[i].Key, R.World->GetTimeSeconds() + 100.0);
		if (Delay >= 0.f) { R.Pops.Add(TPair<FVector, float>(R.Gas[i].At, Delay)); }
		R.Gas.RemoveAtSwap(i);
	}

	void TickGas(FRules& R, AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt)
	{
		AEyeTerraFX* FX = AEyeTerraFX::Get(W);
		if ((R.GasNext -= Dt) <= 0.f)
		{
			R.GasNext = 0.6f;
			R.Gas.Reset();
			const FVector At = Me->GetActorLocation();
			const FIntVector V = AEyeVoxelWorld::ToVoxel(At);
			const FIntPoint C(FloorDiv(V.X, GasCell), FloorDiv(V.Y, GasCell));
			for (int32 y = -2; y <= 2; ++y)
			for (int32 x = -2; x <= 2; ++x)
			{
				const FIntPoint K = C + FIntPoint(x, y);
				if (const double* T = R.Popped.Find(K)) { if (*T > W->GetWorld()->GetTimeSeconds()) { continue; } R.Popped.Remove(K); }
				FVector G;
				if (GasAt(W, K, G) && FVector::Dist2D(G, At) < 12000.f) { R.Gas.Add({ G, K }); }
			}
		}
		if (FX && (R.GasPuff -= Dt) <= 0.f)
		{
			R.GasPuff = 0.22f;
			for (const FGasT& G : R.Gas)
			{
				FX->Smoke(G.At + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-0.3f, 0.5f)) * GasR * 0.75f, 1, 170.f, FLinearColor(0.42f, 0.55f, 0.06f), 3.4f, 16.f);
				if (FMath::FRand() < 0.6f) { FX->Sparks(G.At + FMath::VRand() * GasR * 0.6f, FVector::UpVector, 1, FLinearColor(0.7f, 1.f, 0.15f), 70.f); }
			}
		}
	}

	/** Le botte in coda: una sacca accende la vicina un attimo dopo. */
	void TickPops(FRules& R, AEyeVoxelWorld* W, float Dt)
	{
		for (int32 i = R.Pops.Num() - 1; i >= 0; --i)
		{
			if ((R.Pops[i].Value -= Dt) > 0.f) { continue; }
			const FVector At = R.Pops[i].Key;
			R.Pops.RemoveAtSwap(i);
			++R.NumPops;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(W)) { FX->Fireball(At, 620.f); FX->Flash(At, FLinearColor(0.8f, 1.f, 0.2f), 60000.f, 3500.f, 0.5f); }
			EyeImpact::FScope Blow(EyeImpact::Blast, 1.3f);
			W->Detonate(At, 380.f, 110.f, nullptr);
		}
	}

	// --- GELO: il ghiaccio dei laghi ---
	bool IsLake(const AEyeVoxelWorld* W, int32 X, int32 Y)
	{
		if (PlanetAt(X) != 4) { return false; }
		const FColumnSample S = W->GetGen().SampleNow(X, Y);
		return S.Top == Ice && S.Height == WaterLevel + 1 && S.CityWeight < 0.3f;
	}
	bool ThinIce(int32 X, int32 Y) { return Hash01(Hash(FloorDiv(X, 14), FloorDiv(Y, 14), 0x1CEu)) < 0.45f; }

	void TickIce(FRules& R, AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt)
	{
		const FVector At = Me->GetActorLocation();
		const FIntVector V = AEyeVoxelWorld::ToVoxel(At - FVector(0, 0, 25.f));
		const bool bOn = !Me->IsRiding() && !Me->GetDriving() && V.Z == WaterLevel && Plain(W->GetVoxel(V)) == Ice && ThinIce(V.X, V.Y) && IsLake(W, V.X, V.Y);
		if (!bOn || FVector::Dist2D(At, R.CrackAt) > 260.f)
		{
			R.CrackAt = At; R.Crack = 0.f; R.bWarned = false;
			if (!bOn) { return; }
		}
		const float Before = R.Crack;
		R.Crack += Dt / 3.2f;
		AEyeTerraFX* FX = AEyeTerraFX::Get(W);
		UEyeSfx* Sfx = UEyeSfx::Get(W);
		if (FMath::FloorToInt(R.Crack * 4.f) != FMath::FloorToInt(Before * 4.f))
		{
			if (FX) { FX->Debris(At, FLinearColor(0.75f, 0.9f, 1.f), 8, FVector(0, 0, 120.f), 220.f, 6.f); }
			if (Sfx) { Sfx->Play(TEXT("block_break"), At, 0.5f + R.Crack * 0.5f, 1.5f - R.Crack * 0.4f, 3000.f); }
		}
		if (!R.bWarned && R.Crack > 0.25f) { R.bWarned = true; Say(Me, TEXT("IL GHIACCIO SCRICCHIOLA: MUOVITI!"), 2.f); }
		if (R.Crack < 1.f) { return; }
		R.Crack = 0.f;
		// dove sul ghiaccio poggia qualcosa (un albero, un muro) regge: se no crolla tutto in testa
		for (int32 y = -5; y <= 5; ++y) for (int32 x = -5; x <= 5; ++x) for (int32 z = 1; z <= 2; ++z) { if (W->IsSolid(V + FIntVector(x, y, z))) { return; } }
		++R.NumIce;
		for (int32 y = -4; y <= 4; ++y)
		for (int32 x = -4; x <= 4; ++x)
		{
			const float D = FMath::Sqrt((float)(x * x + y * y)) + 0.8f * Hash01(Hash(V.X + x, V.Y + y, 77u));
			for (int32 z = 0; z > -5 && D < 4.4f - 0.35f * -z; --z)
			{
				const FIntVector C = V + FIntVector(x, y, z);
				if (Block(W->GetVoxel(C)).Hits != 255) { W->SetVoxel(C, 0); }
			}
		}
		if (FX) { FX->LightShards(At, 40, FLinearColor(0.7f, 0.92f, 1.f), 700.f); FX->Debris(At, FLinearColor(0.7f, 0.88f, 1.f), 40, FVector(0, 0, 300.f), 500.f, 18.f); }
		if (Sfx) { Sfx->Play(TEXT("block_break"), At, 1.f, 0.6f, 6000.f); }
		AEyeSurvivor::Shake(W, At, 0.6f, 1500.f);
		Say(Me, TEXT("SEI NELL'ACQUA GELATA! SALTA FUORI (SPAZIO)"), 3.f);
	}

	// --- SELVA: gli alberi con gli occhi ---
	void TickForest(FRules& R, AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt)
	{
		R.SeenWait -= Dt;
		if ((R.SeenNext -= Dt) > 0.f) { return; }
		R.SeenNext = 0.4f;
		int32 Eyes = 0;
		if (R.SeenWait <= 0.f && !Me->IsRiding() && !Me->IsUnderwater())
		{
			const FVector E = Me->GetEye();
			for (int32 k = 0; k < 26; ++k)
			{
				const FVector Dir = FRotator(FMath::FRandRange(-6.f, 48.f), FMath::FRandRange(0.f, 360.f), 0.f).Vector();
				FIntVector V; FVector H, N; float D = 0.f;
				if (W->Raycast(E, Dir, 4200.f, V, H, N, D)) { const uint8 T = Plain(W->GetVoxel(V)); Eyes += T == EyeWhite || T == Iris || T == Pupil ? 1 : 0; }
			}
		}
		const float Up = FMath::Min(Eyes, 4) * 0.011f * (Me->IsCrouching() ? 0.25f : 1.f);
		R.Seen = FMath::Clamp(R.Seen + (Eyes ? Up : -0.05f), 0.f, 1.f);
		if (R.Seen < 1.f) { return; }
		R.Seen = 0.f; R.SeenWait = 45.f; ++R.NumSeen;
		Say(Me, TEXT("LA FORESTA TI HA VISTO: I NEMICI SANNO DOVE SEI"), 4.f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(W)) { Sfx->Play2D(TEXT("geiger"), 0.5f, 0.5f); }
		Me->Server_ForestSaw();
	}
}

namespace EyePlanetRules
{
	double Clock(const UObject* Ctx)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		if (!World) { return 0.0; }
		const AGameStateBase* GS = World->GetGameState();
		return GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	}

	float Tide(const UObject* Ctx, int32 Planet)
	{
		if (Planet != 9) { return 0.f; }
		static const float Force = [] { float F = -999.f; FParse::Value(FCommandLine::Get(), TEXT("EyeMarea="), F); return F; }();   // le prove
		if (Force > -900.f) { return Force; }
		return 20.f + 120.f * (float)FMath::Sin(Clock(Ctx) * 2.0 * PI / 420.0);   // da un metro sotto a quasi un metro e mezzo sopra, in sette minuti
	}

	bool IsSea(const UObject* Ctx, const AEyeVoxelWorld* W, int32 X, int32 Y)
	{
		const int32 Pl = PlanetAt(X);
		if (Pl == 4 && IsLake(W, X, Y)) { return true; }
		return W->GetGen().SampleNow(X, Y).Height * VoxelSize <= WaterLevel * VoxelSize + FMath::Max(0.f, Tide(Ctx, Pl));
	}
	bool IsToxicWater(int32 Planet) { return Planet != 9 && Planet != 4; }

	float Protect(const UObject* Ctx, AEyeSurvivor* Me, float Dt, int32 Pl, float Storm, bool bShelter, bool bNearHeat, FString& Why, float& Floor)
	{
		FRules& R = Rules(Ctx);
		Floor = 20.f;
		if (R.GuardPlanet != Pl) { R.GuardPlanet = Pl; R.Guard = 1.f; }
		R.bShow = false;
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || (Pl != 4 && Pl != 5 && Pl != 6 && Pl != 9)) { return 0.f; }
		const FVector At = Me->GetActorLocation();
		bool bHome = bShelter;
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(Ctx)) { bHome |= FVector::Dist(B->GetShipCenter(), At) < 2000.f; }
		if (!bHome) { const int32 City = EyeConquest::CityAt(Ctx, At); bHome = City >= 0 && EyeConquest::CityGovernor(Ctx, City) == Me->GetFaction(); }
		FIntVector RV; FVector RH, RN; float RD = 0.f;
		const bool bRoof = W->Raycast(Me->GetEye(), FVector::UpVector, 4000.f, RV, RH, RN, RD);
		float Rate = 0.f;   // al secondo: negativa consuma
		switch (Pl)
		{
		case 4:
			Rate = Me->IsInWater() ? -0.09f : (bHome || bNearHeat ? 0.16f : -(1.f + Storm) / (bRoof ? 320.f : 150.f));
			Why = TEXT("STAI CONGELANDO! CERCA UN FUOCO, LA NAVE O UNA CITTA' TUA");
			break;
		case 5:
		{
			bool bIn = false;
			for (const FGasT& G : R.Gas) { bIn |= FVector::Dist(G.At, At) < GasR + 80.f; }
			Rate = bHome ? 0.2f : (bIn ? -0.045f : -1.f / 160.f);
			Why = TEXT("FILTRI FINITI! TORNA ALLA NAVE O IN UNA CITTA' TUA");
			break;
		}
		case 6:
			Rate = bHome ? 0.2f : (bRoof ? 0.07f : -(1.f + Storm) / 170.f);
			Why = TEXT("CALDO ESTREMO! VAI ALL'OMBRA O NELLA NAVE");
			break;
		default:
			Rate = Me->IsUnderwater() && !bShelter && !Me->GetDriving() && !Me->GetPassengerOf() ? -1.f / 55.f : 0.25f;
			Why = TEXT("STAI ANNEGANDO! TORNA SU (SPAZIO)");
			Floor = 0.f;
			break;
		}
		// Oxygen is authoritative. Bubbles are local, bounded and do not consume additional air.
        if (Pl==9 && Rate<0.f && R.Guard>0.f && !Me->IsDead() && Me->IsLocallyControlled())
        {
            R.ExhaleClock-=Dt;
            if (R.ExhaleClock<=0.f)
            {
                const float Panic=1.f-FMath::SmoothStep(0.03f,0.42f,R.Guard);
                R.ExhaleClock=FMath::Lerp(2.85f,0.82f,Panic);
                if (auto* BreathFX=AEyeTerraFX::Get(Me))
                {
                    const FRotator View=Me->GetView();
                    const FVector Out=View.Vector(), Right=FRotationMatrix(View).GetUnitAxis(EAxis::Y);
                    for (int32 j=0;j<6;++j)
                    {
                        FEyeParticle Bubble;
                        const float Side=j%2 ? 1.f : -1.f;
                        Bubble.Pos=Me->GetEye()+Out*(42.f+3.f*j)+Right*(Side*(12.f+j))-FVector(0,0,14+j);
                        Bubble.Vel=Out*(24.f+j*3.f)+Right*(Side*(11.f+j))+FVector(0,0,30+7*j);
                        Bubble.Size=FVector(0.58f+0.25f*(j%3),0.58f+0.25f*(j%3),0.52f+0.2f*(j%3));
                        Bubble.Gravity=-56.f;
                        Bubble.Drag=0.58f;
                        Bubble.Life=0.78f+0.09f*j;
                        Bubble.Color=FLinearColor(0.36f,0.81f,0.94f);
                        Bubble.Emissive=0.42f;
                        Bubble.Flags=EyeFX::Drop|EyeFX::Fade;
                        BreathFX->Spawn(Bubble,false);
                    }
                }
            }
        }
        else R.ExhaleClock=0.f;
        R.Guard = FMath::Clamp(R.Guard + Rate * Dt, 0.f, 1.f);
		R.bShow = Pl != 9 || R.Guard < 0.995f;
		if (R.Guard > 0.f || Rate > 0.f) { return 0.f; }
		return Pl == 9 ? 9.f : 1.3f + 1.2f * Storm;
	}

	bool Meter(const AEyeSurvivor* Me, FString& Label, FLinearColor& Color, float& Value)
	{
		const FRules& R = Rules(Me);
		const int32 Pl = Me ? PlanetAtWorld(Me->GetActorLocation().X) : -1;
		if (!Me || Me->IsDead()) { return false; }
		if (Pl == 7 && R.Seen > 0.02f) { Label = TEXT("LA FORESTA TI GUARDA (ABBASSATI)"); Color = FLinearColor(1.f, 0.75f, 0.2f); Value = R.Seen; return true; }
		if (!R.bShow || R.GuardPlanet != Pl) { return false; }
		Value = R.Guard;
		switch (Pl)
		{
		case 4: Label = TEXT("CALORE"); Color = FLinearColor(1.f, 0.55f, 0.15f); break;
		case 5: Label = TEXT("FILTRI"); Color = FLinearColor(0.7f, 0.95f, 0.2f); break;
		case 6: Label = TEXT("FRESCO"); Color = FLinearColor(0.3f, 0.75f, 1.f); break;
		default: Label = TEXT("OSSIGENO"); Color = FLinearColor(0.35f, 0.9f, 1.f); break;
		}
		if (Value < 0.25f) { Color = FLinearColor(1.f, 0.15f, 0.1f); }
		return true;
	}

	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
	{
		FRules& R = Rules(Ctx);
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || !Me || !Me->IsReady()) { return; }
		if (Me->IsDead()) { R.Guard = 1.f; R.Seen = 0.f; }
		TickBurn(R, W, Me, Dt);
		TickGrow(R, W, Dt);
		TickLava(R, W, Dt);
		TickPops(R, W, Dt);
		const FVector At = Me->GetActorLocation();
		const int32 Pl = PlanetAtWorld(At.X);
		const bool bDown = !Me->IsDead() && !W->IsSuspended() && At.Z < WorldHeight * VoxelSize + 3000.f;
		TickEruption(R, W, Me, Dt, bDown && Pl == 6 && EyeClimate::Storm(Ctx, Pl) > 0.5f);
		if (bDown && Pl == 5) { TickGas(R, W, Me, Dt); } else { R.Gas.Reset(); R.GasNext = 0.f; }
		if (bDown && Pl == 4) { TickIce(R, W, Me, Dt); }
		if (bDown && Pl == 7) { TickForest(R, W, Me, Dt); }
	}

	void OnVoxel(AEyeVoxelWorld* W, const FIntVector& V, uint8 Old, uint8 New)
	{
		const int32 Pl = PlanetAt(V.X);
		if (!IsJungle(Pl) && Pl != 8 && Pl != 6) { return; }
		FRules& R = Rules(W);
		Old = Plain(Old); New = Plain(New);
		if (R.bGrowing || Old == New) { return; }
		if (Pl == 6)
		{
			// un blocco nuovo che tocca la lava si scioglie
			if (Old != 0 || New == 0 || New == Ember || New == DarkRock || EyeNet::IsApplying() || R.Melt.Num() > 200) { return; }
			static const FIntVector Side[5] = { { 0, 0, -1 }, { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
			for (const FIntVector& D : Side) { if (Plain(W->GetVoxel(V + D)) == Ember) { R.Melt.Add({ V, FMath::FRandRange(2.f, 4.f) }); return; } }
			return;
		}
		if (New != 0 && New != Ember && New != Scorched) { R.Was.Remove(V); return; }   // qui adesso c'e' altro
		// ricorda (e fara' ricrescere) solo il computer dove e' successo
		if (EyeNet::IsApplying() || !Regrows(Pl, Old) || R.Was.Num() > 40000 || R.Was.Contains(V)) { return; }
		R.Was.Add(V, Old);
		// dal basso verso l'alto; tempi quasi in fila, cosi' la coda resta ordinata
		R.Grow.Add({ V, W->GetWorld()->GetTimeSeconds() + GrowDelay() });
	}

	void OnShot(AEyeVoxelWorld* W, const FVector& A, const FVector& B, uint8 Hit)
	{
		if (!W || EyeNet::IsApplying()) { return; }
		FRules& R = Rules(W);
		for (int32 i = R.Gas.Num() - 1; i >= 0; --i) { if (FMath::PointDistToSegment(R.Gas[i].At, A, B) < GasR * 0.8f) { PopGas(R, i, 0.05f); } }
		if (!IsJungle(PlanetAtWorld(B.X)) || (Hit != EyeImpact::Fire && Hit != EyeImpact::Plasma && Hit != EyeImpact::Beam)) { return; }
		const FIntVector V = AEyeVoxelWorld::ToVoxel(B + (B - A).GetSafeNormal() * 20.f);
		for (int32 k = 0; k < (Hit == EyeImpact::Fire ? 6 : 2); ++k) { Light(R, W, V + FIntVector(FMath::RandRange(-1, 1), FMath::RandRange(-1, 1), FMath::RandRange(-1, 1)), 0); }
	}

	void OnBoom(AEyeVoxelWorld* W, const FVector& At, float Radius)
	{
		if (!W) { return; }
		FRules& R = Rules(W);
		static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeRegoleTest"));
	if (bTell) { UE_LOG(LogTemp, Display, TEXT("EyePlanetRules: botta a %s raggio %.0f"), *At.ToCompactString(), Radius); }
	const bool bFar = EyeNet::IsApplying();   // successo su un altro computer: ci pensa lui
		for (int32 i = R.Gas.Num() - 1; i >= 0; --i) { if (FVector::Dist(R.Gas[i].At, At) < GasR + Radius * 1.5f) { PopGas(R, i, bFar ? -1.f : 0.25f); } }
		if (bFar || !IsJungle(PlanetAtWorld(At.X))) { return; }
		const FIntVector C = AEyeVoxelWorld::ToVoxel(At);
		const int32 Ri = FMath::CeilToInt(Radius * 1.35f / VoxelSize);
		// (la guerra bombarda di continuo: da lontano niente, da vicino poche fiamme che si spengono presto)
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(W);
	if (!Me || FVector::Dist(Me->GetActorLocation(), At) > 7000.f || R.Burn.Num() > 40) { return; }
	for (int32 k = 0; k < 24; ++k) { Light(R, W, C + FIntVector(FMath::RandRange(-Ri, Ri), FMath::RandRange(-Ri, Ri), FMath::RandRange(-Ri, Ri)), 13); }
	}

	void OnBlade(AEyeVoxelWorld* W, const FVector& At)
	{
		if (!W || !IsJungle(PlanetAtWorld(At.X))) { return; }
		const FIntVector C = AEyeVoxelWorld::ToVoxel(At);
		AEyeTerraFX* FX = AEyeTerraFX::Get(W);
		for (int32 z = -2; z <= 2; ++z)
		for (int32 y = -3; y <= 3; ++y)
		for (int32 x = -3; x <= 3; ++x)
		{
			const FIntVector V = C + FIntVector(x, y, z);
			const uint8 T = W->GetVoxel(V);
			if (x * x + y * y + z * z > 10 || Flame(T) <= 0.f || Plain(T) == Moss) { continue; }
			if (FX && FMath::FRand() < 0.4f) { FX->Debris(AEyeVoxelWorld::VoxelCenter(V), BlockColor(T), 1, FVector(0, 0, 120.f), 260.f, 14.f); }
			W->SetVoxel(V, 0);
		}
	}

	void ForestSaw(AEyeSurvivor* Who)
	{
		if (!Who) { return; }
		const FVector At = Who->GetActorLocation();
		int32 N = 0;
		for (TActorIterator<AEyeTerraEnemy> It(Who->GetWorld()); It; ++It)
		{
			if (!It->IsDead() && It->IsHostile() && It->GetTeam() != EyeTeam::FactionFirst + Who->GetFaction() && FVector::Dist2D(It->GetActorLocation(), At) < 9000.f) { It->Alert(At); ++N; }
		}
		UE_LOG(LogTemp, Display, TEXT("EyePlanetRules: la foresta ha visto un giocatore, %d nemici avvisati"), N);
	}
}

// ----------------------------------------------------------------------
// Prove: 0 Gelo calore, 1 ghiaccio, 2 gas, 3 eruzione (con -EyeStorm), 4 fuoco su Gran Banda, 5 Selva: la foresta guarda e la lama, 6 Abisso, 7 Ossario
// ----------------------------------------------------------------------
void EyePlanetRules::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, Say = 0.f, G0 = 1.f, HP = 0.f;
	static int32 Step = 0, Cut = 0;
	static FVector Spot = FVector::ZeroVector;
	static const int32 Which = [] { int32 N = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeRegola="), N); return FMath::Clamp(N, 0, 7); }();
	static const bool bWatch = FParse::Param(FCommandLine::Get(), TEXT("EyeRegoleGuarda"));   // in due: guarda soltanto
	static const int32 Pls[8] = { 4, 4, 5, 6, 2, 7, 9, 8 };
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W || !Me->IsReady()) { return; }
	FRules& R = Rules(Ctx);
	const int32 Pl = Pls[Which];
	T += Dt;
	const FVector At = Me->GetActorLocation();
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Regola%d_%s%s.png"), Which, bWatch ? TEXT("guarda_") : TEXT(""), N), true, false); };
	auto Go = [&](int32 N) { Step = N; T = 0.f; };
	auto End = [&](bool bOk, const TCHAR* Why) { UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest %d: %s (%s)"), Which, bOk ? TEXT("BENE") : TEXT("MALE"), Why); Go(90); };
	auto CountPlants = [&]() { int32 N = 0; const FIntVector C = AEyeVoxelWorld::ToVoxel(Spot); for (int32 z = -8; z <= 24; ++z) for (int32 y = -14; y <= 14; ++y) for (int32 x = -14; x <= 14; ++x) { N += Regrows(Pl, W->GetVoxel(C + FIntVector(x, y, z))) ? 1 : 0; } return N; };
	if ((Say -= Dt) <= 0.f)
	{
		Say = 4.f;
		FString L; FLinearColor C; float V = 0.f;
		const bool b = Meter(Me, L, C, V);
		UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest %d passo %d: vita %.0f, barra %s %.2f, brucia %d, da ricrescere %d, ricresciuti %d, lava %d, sacche %d scoppi %d, bombe %d, visto %d, ghiaccio %d, marea %.0f, orologio %.0f, posto %d"),
			Which, Step, Me->GetHealth(), b ? *L : TEXT("-"), V, R.Burn.Num(), R.Was.Num(), R.NumGrown, R.Lava.Num(), R.Gas.Num(), R.NumPops, R.NumBombs, R.NumSeen, R.NumIce, Tide(Ctx, Pl), Clock(Ctx), Step > 1 ? CountPlants() : -1);
	}
	switch (Step)
	{
	case 0:
	{
		if (T < 6.f) { return; }
		const FGenerator& G = W->GetGen();
		const int32 CX = FMath::RoundToInt(PlanetCenterX(Pl) / VoxelSize);
		bool bFound = false;
		for (int32 i = 0; i < 60000 && !bFound; ++i)
		{
			const float A = i * 2.399963f, D = 500.f + i * 0.09f;
			const int32 X = CX + (int32)(FMath::Cos(A) * D), Y = (int32)(FMath::Sin(A) * D);
			const FColumnSample C = G.SampleNow(X, Y);
			if (C.CityWeight > 0.05f) { continue; }
			switch (Which)
			{
			case 1: bFound = ThinIce(X, Y) && ThinIce(X + 5, Y) && ThinIce(X - 5, Y) && ThinIce(X, Y + 5) && IsLake(W, X, Y) && IsLake(W, X + 12, Y) && IsLake(W, X - 12, Y) && IsLake(W, X, Y + 12) && IsLake(W, X, Y - 12); break;
			case 2: { FVector P; bFound = GasAt(W, FIntPoint(FloorDiv(X, GasCell), FloorDiv(Y, GasCell)), P); if (bFound) { Spot = P; } break; }
			case 4: case 5: bFound = C.Height > WaterLevel + 2 && C.Sprawl < 0.3f && (C.Biome == EBiome::EyeForest || C.Biome == EBiome::Fungal); break;
			case 6: bFound = C.Height < WaterLevel - 4; break;
			case 7: bFound = C.Height > WaterLevel + 2 && C.Sprawl < 0.3f && IsFlesh(C.Top); break;
			default: bFound = C.Height > WaterLevel + 2 && C.Sprawl < 0.3f && C.Top != Ember; break;
			}
			if (bFound && Which != 2) { Spot = FVector(X * VoxelSize + 25.f, Y * VoxelSize + 25.f, FMath::Max(C.Height, WaterLevel + 1) * VoxelSize + 10.f); }
		}
		if (!bFound) { End(false, TEXT("nessun posto adatto")); return; }
		if (bWatch) { Spot += FVector(-900.f, 500.f, 0.f); }
		Me->Teleport(Spot + FVector(Which == 1 ? 900.f : (Which == 2 ? -1300.f : 0.f), 0, Which == 1 ? 1500.f : 200.f));
		Go(1);
		break;
	}
	case 1:
		if (T < (bWatch ? 16.f : 11.f) || !W->IsGeneratedAt(Spot)) { return; }
		if (Which == 2) { const FVector P(Spot.X - 1300.f, Spot.Y, 0.f); Me->Teleport(FVector(P.X, P.Y, W->GroundZ(P) + 10.f)); Me->SetView(0.f, -2.f); }
		else if (Which != 6) { Me->Teleport(FVector(Spot.X, Spot.Y, (Which == 1 ? Spot.Z : W->GroundZ(Spot)) + 10.f)); Me->SetView(0.f, -6.f); R.NumIce = 0; }
		if (Which == 1)
		{
			const FIntVector C0 = AEyeVoxelWorld::ToVoxel(Spot - FVector(0, 0, 30.f));
			int32 NIce = 0, NOpen = 0;
			for (int32 k = 0; k < 40000; ++k)
			{
				const FIntVector V = C0 + FIntVector(FMath::RandRange(-150, 150), FMath::RandRange(-150, 150), 0);
				bool bFree = ThinIce(V.X, V.Y) && ThinIce(V.X + 3, V.Y) && ThinIce(V.X - 3, V.Y) && IsLake(W, V.X, V.Y);
				bFree &= Plain(W->GetVoxel(FIntVector(V.X, V.Y, WaterLevel))) == Ice; NIce += bFree ? 1 : 0;
				for (int32 y = -6; y <= 6 && bFree; ++y) for (int32 x = -6; x <= 6 && bFree; ++x) { for (int32 z = 1; z <= 4 && bFree; ++z) { bFree = !W->IsSolid(FIntVector(V.X + x, V.Y + y, WaterLevel + z)); } }
				NOpen += bFree ? 1 : 0;
				if (bFree && k > 20000) { UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest 1: punti di ghiaccio sottile %d, liberi %d"), NIce, NOpen); Me->Teleport(FVector(V.X * VoxelSize + 25.f, V.Y * VoxelSize + 25.f, (WaterLevel + 1) * VoxelSize + 5.f)); break; }
			}
		}
		HP = Me->GetHealth(); G0 = R.Guard; Cut = CountPlants();
		UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest %d: su %s a %s, piante o carne attorno %d"), Which, *Planet(Pl).Name, *Me->GetActorLocation().ToCompactString(), Cut);
		Go(bWatch ? 50 : 10 + Which);
		break;
	case 10:   // il calore scende fuori, risale accanto a un fuoco
		if (T < 8.f) { return; }
		if (T - Dt < 8.f) { G0 = R.Guard; Shot(TEXT("freddo")); R.Guard = 0.2f; W->SetVoxel(AEyeVoxelWorld::ToVoxel(At + FVector(150.f, 0, 20.f)), Ember); }
		if (T > 14.f) { Shot(TEXT("fuoco")); End(G0 < 0.99f && R.Guard > 0.5f, *FString::Printf(TEXT("fuori %.2f, al fuoco da 0.20 a %.2f"), G0, R.Guard)); }
		break;
	case 11:
		if (T > 2.2f && T - Dt <= 2.2f) { Shot(TEXT("scricchiola")); }
		if (R.NumIce > 0 && Cut >= 0) { Cut = -1; T = 5.f; }
		if (Cut == -1 && T > 6.5f && T - Dt <= 6.5f) { Shot(TEXT("acqua")); UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest 1: in acqua %d, quota %.0f"), Me->IsInWater(), At.Z); }
		if (Cut == -1 && T > 8.f && T < 11.f) { if (APlayerController* PC = Cast<APlayerController>(Me->GetController())) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::SpaceBar, IE_Pressed, 1.f)); PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f)); } }
		if (T > 8.f && T - Dt <= 8.f) { G0 = At.Z; }
		if (T > 11.f && T - Dt <= 11.f) { UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest 1: nuotando in su, quota da %.0f a %.0f, in acqua %d"), G0, At.Z, Me->IsInWater()); }
		if (T > 12.f) { End(R.NumIce > 0, *FString::Printf(TEXT("ghiaccio rotto %d, in acqua %d, calore %.2f"), R.NumIce, Me->IsInWater(), R.Guard)); }
		break;
	case 12:
		if (T > 4.f && T - Dt <= 4.f) { Shot(TEXT("sacca")); Cut = R.Gas.Num(); }
		if (T > 5.f && T - Dt <= 5.f) { OnShot(W, Me->GetEye(), Spot, EyeImpact::Rifle); }
		if (T > 5.25f && T - Dt <= 5.25f) { Shot(TEXT("scoppio")); }
		if (T > 9.f) { End(R.NumPops > 0 && R.Gas.Num() < Cut, *FString::Printf(TEXT("sacche %d poi %d, scoppi %d, vita da %.0f a %.0f"), Cut, R.Gas.Num(), R.NumPops, HP, Me->GetHealth())); }
		break;
	case 13:
		Me->bGodMode = true;
		if (R.Bombs.Num() && Cut < 90) { Cut = 100; const FRotator V = (FMath::Lerp(R.Bombs[0].From, R.Bombs[0].To, 0.8) - At).Rotation(); Me->SetView(V.Yaw, 8.f); G0 = T; }
		if (Cut == 100 && T > G0 + 1.9f) { Cut = 101; Shot(TEXT("cade")); }
		if (Cut == 101 && T > G0 + 4.f) { Cut = 102; Me->SetView(Me->GetViewRotation().Yaw, -8.f); }
		if (Cut == 102 && T > G0 + 5.f) { Cut = 103; Shot(TEXT("lava")); HP = R.Lava.Num(); }
		if (T > 46.f) { End(R.NumBombs > 1 && R.NumMelted > 0, *FString::Printf(TEXT("bombe %d, blocchi sciolti %d, lava %.0f poi %d"), R.NumBombs, R.NumMelted, HP, R.Lava.Num())); }
		break;
	case 14: case 17:
		Me->bGodMode = true;
		if (T > 1.f && T - Dt <= 1.f)
		{
			Shot(TEXT("prima"));
			if (Pl == 2)
			{
				const FIntVector C = AEyeVoxelWorld::ToVoxel(Spot);
				for (int32 k = 0; k < 4000 && R.Burn.Num() < 14; ++k) { const FIntVector V = C + FIntVector(FMath::RandRange(4, 22), FMath::RandRange(-9, 9), FMath::RandRange(0, 14)); if (Flame(W->GetVoxel(V)) > 0.4f) { Light(R, W, V, 0); } }
			}
			else { W->Detonate(Spot + FVector(700.f, 0, 0), 350.f, 0.f, nullptr); }
		}
		if (T > 5.f && T - Dt <= 5.f) { Shot(Pl == 2 ? TEXT("brucia") : TEXT("buco")); HP = CountPlants(); }
		if (T > 40.f) { Shot(TEXT("dopo")); End(R.NumGrown > 40 && R.Was.Num() < FMath::Max(60, R.NumGrown), *FString::Printf(TEXT("prima %d, tolte %.0f, bruciati %d, ricresciuti %d, mancano %d"), Cut, HP, R.NumBurned, R.NumGrown, R.Was.Num())); }
		break;
	case 15:
	{
		if (T > 0.5f && T - Dt <= 0.5f) { const int32 N = CountPlants(); const FIntVector C0 = AEyeVoxelWorld::ToVoxel(Spot); int32 Hits = 0; for (int32 k = 0; k < 6000 && Hits < 6; ++k) { const FIntVector V = C0 + FIntVector(FMath::RandRange(-10, 10), FMath::RandRange(-10, 10), FMath::RandRange(0, 16)); const uint8 B = Plain(W->GetVoxel(V)); if (Flame(B) > 0.f && B != Moss) { OnBlade(W, AEyeVoxelWorld::VoxelCenter(V)); ++Hits; } } UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest 5: la lama ha tolto %d"), N - CountPlants()); }
		if (R.Seen > 0.5f && Cut >= 0) { Cut = -1; Shot(TEXT("guarda")); }
		if (T > 40.f || (R.NumSeen > 0 && T > 14.f)) { Shot(TEXT("visto")); End(R.NumSeen > 0, *FString::Printf(TEXT("visto %d volte in %.0f s, ricresciuti %d"), R.NumSeen, T, R.NumGrown)); }
		break;
	}
	case 16:
		if (T < 8.f) { if (T > 4.f && T - Dt <= 4.f) { Shot(TEXT("sotto")); UE_LOG(LogTemp, Display, TEXT("EyeRegoleTest 6: sott'acqua %d, quota %.0f, vita %.0f"), Me->IsUnderwater(), At.Z, Me->GetHealth()); } return; }
		if (T - Dt < 8.f) { G0 = R.Guard; HP = Me->GetHealth(); R.Guard = 0.02f; }
		if (T > 12.f) { End(G0 < 0.95f && Me->GetHealth() < HP - 5.f, *FString::Printf(TEXT("ossigeno %.2f, vita da %.0f a %.0f senza aria"), G0, HP, Me->GetHealth())); }
		break;
	case 50:
		if (T > 6.f && T - Dt <= 6.f) { Shot(TEXT("a")); }
		if (T > 34.f && T - Dt <= 34.f) { Shot(TEXT("b")); }
		break;
	case 90: if (T > 2.f) { FPlatformMisc::RequestExit(false); Go(99); } break;
	default: break;
	}
}
