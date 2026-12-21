// EYE IN THE SKY - (Claude di Simo) Gli interni degli incrociatori: vedi Terra/EyeCruiserInside.h.
#include "Terra/EyeCruiserInside.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Engine/DamageEvents.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"

namespace EyeCruiserInside
{
	namespace
	{
		enum EWhere : uint8 { Ceil, Wall, Open, CeilWall };

		struct FKind { const TCHAR* Name; EWhere Where; int32 Max; bool bSolid; float Scale = 1.f; };

		// per fazione: l'arredo appeso, quello alla parete, quello in mezzo alle sale, uno in piu'
		const FKind Kinds[3][5] = {
			{ { TEXT("INT_R_Occhio"), Ceil, 34, false }, { TEXT("INT_R_Vasca"), Wall, 60, true }, { TEXT("INT_R_Carro"), Open, 20, true }, { TEXT("INT_R_Colonna"), Wall, 40, true }, { TEXT("INC_R_Torretta"), Ceil, 26, false, 0.3f } },
			{ { TEXT("INT_O_Lampadario"), Ceil, 34, false }, { TEXT("INT_O_Pilastro"), Wall, 70, true }, { TEXT("INT_O_Caccia"), Open, 20, true }, { TEXT("INT_O_Stendardo"), CeilWall, 40, false }, { TEXT("INC_O_Torretta"), Ceil, 26, false, 0.3f } },
			{ { TEXT("INT_V_Ragno"), Ceil, 30, false }, { TEXT("INT_V_Arco"), Wall, 60, true }, { TEXT("INT_V_Uova"), Open, 30, true }, { TEXT("INT_V_Ragnatela"), CeilWall, 40, false }, { TEXT("INC_V_Torretta"), Ceil, 26, false, 0.3f } },
		};
		// la bocca delle torrette (misure del modello, Terra/EyeCruiserParts.cpp)
		const FVector TurretTip[3] = { FVector(450.f, 0.f, 98.f), FVector(285.f, 0.f, 120.f), FVector(345.f, 0.f, 70.f) };
		const FRotator Upside(0.f, 0.f, 180.f);
		FTransform TurretXf(const FVector& At, float Yaw, float Scale) { return FTransform(FQuat(FRotator(0.f, Yaw, 0.f)) * FQuat(Upside), At - FVector(0, 0, 10.f), FVector(Scale)); }

		uint32 Hash(const FIntVector& K) { return uint32(K.X * 73856093) ^ uint32(K.Y * 19349663) ^ uint32(K.Z * 83492791); }

		const FIntVector Side4[4] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0) };

		/** I colori della fazione per un cubetto che guarda dentro (parete, soffitto o pavimento). */
		void Paint(UEyeBlockMesh::FCell& C, const FIntVector& K, int32 Side, bool bFloor)
		{
			const uint32 H = Hash(K);
			if (Side == 0)
			{
				if (bFloor) { C.Color = (K.X % 8 == 0) ? FLinearColor(0.45f, 0.33f, 0.04f) : FLinearColor(0.15f, 0.14f, 0.14f); C.Emissive = 0.1f; }
				else if (H % 7 == 0) { C.Color = FLinearColor(0.9f, 0.05f, 0.03f); C.Emissive = 1.3f; }   // le vene accese
				else { C.Color = (H % 3 == 0) ? FLinearColor(0.22f, 0.05f, 0.045f) : FLinearColor(0.1f, 0.085f, 0.085f); C.Emissive = 0.05f; }
			}
			else if (Side == 1)
			{
				if (bFloor) { C.Color = (K.X % 4 == 0) ? FLinearColor(0.9f, 0.6f, 0.15f) : FLinearColor(0.78f, 0.75f, 0.68f); C.Emissive = (K.X % 4 == 0) ? 0.5f : 0.1f; }
				else if (H % 11 == 0) { C.Color = FLinearColor(1.f, 0.85f, 0.5f); C.Emissive = 2.f; }       // le lampade
				else if (K.Z % 3 == 2) { C.Color = FLinearColor(0.95f, 0.62f, 0.18f); C.Emissive = 0.35f; }  // la fascia d'oro in alto
				else { C.Color = FLinearColor(0.86f, 0.83f, 0.77f); C.Emissive = 0.12f; }
			}
			else
			{
				if (bFloor) { C.Color = (H % 5 == 0) ? FLinearColor(0.2f, 0.28f, 0.15f) : FLinearColor(0.11f, 0.13f, 0.11f); C.Emissive = 0.1f; }
				else if (H % 9 == 0) { C.Color = FLinearColor(0.35f, 1.f, 0.2f); C.Emissive = 1.8f; }        // le sacche verdi
				else { C.Color = (H % 3 == 0) ? FLinearColor(0.08f, 0.18f, 0.07f) : FLinearColor(0.42f, 0.4f, 0.3f); C.Emissive = 0.05f; }
			}
			C.Pattern = 0;
		}
	}

	void Build(AActor* Owner, UEyeBlockMesh* M, int32 Side, const TSet<FIntVector>& Air, const FIntVector& Seat, FSet& Out)
	{
		if (!Owner || !M || Air.Num() == 0) { return; }
		Side = FMath::Clamp(Side, 0, 2);
		Out.Side = Side;
		const FIntVector Z1(0, 0, 1);
		auto IsAir = [&](const FIntVector& K) { return Air.Contains(K); };
		auto IsSolid = [&](const FIntVector& K) { return M->Cells.Contains(K); };
		auto NearSeat = [&](const FIntVector& K) { const FIntVector D = K - Seat; return FMath::Abs(D.X) <= 2 && FMath::Abs(D.Y) <= 2 && FMath::Abs(D.Z) <= 3; };

		// 1) i colori di dentro, e i posti per gli arredi
		TArray<FTransform> Cand[4];
		const float R = M->Res;
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
		{
			const FIntVector K = It.Key;
			const bool bFloor = IsAir(K + Z1);
			bool bInner = bFloor;
			for (int32 d = 0; d < 4 && !bInner; ++d) { bInner = IsAir(K + Side4[d]); }
			if (!bInner && IsAir(K - Z1)) { bInner = true; }
			if (!bInner) { continue; }
			// la lampada del corridoio e la consolle della poltrona restano come sono
			if (!(bFloor && It.Value.Emissive >= 1.f)) { Paint(It.Value, K, Side, bFloor); }
			if (NearSeat(K)) { continue; }
			const FVector Cell = (FVector(K) + FVector(0.5f, 0.5f, 0.f)) * R;
			if (bFloor && IsAir(K + Z1 * 2))
			{
				// alla parete: il cubetto accanto, sopra il pavimento, e' pieno
				int32 WallDir = -1;
				for (int32 d = 0; d < 4; ++d) { if (IsSolid(K + Side4[d] + Z1) && !IsAir(K + Side4[d] + Z1)) { WallDir = d; break; } }
				if (WallDir >= 0)
				{
					const FVector D(Side4[WallDir]);
					const FRotator Face = (-D).Rotation();
					Cand[Wall].Add(FTransform(Face, Cell + FVector(0, 0, R) + D * R * 0.12f));
				}
				else
				{
					bool bOpen = true;
					for (int32 dx = -1; dx <= 1 && bOpen; ++dx)
					for (int32 dy = -1; dy <= 1 && bOpen; ++dy)
					{
						const FIntVector N = K + FIntVector(dx, dy, 0);
						bOpen = IsSolid(N) && IsAir(N + Z1) && IsAir(N + Z1 * 2);
					}
					if (bOpen) { Cand[Open].Add(FTransform(FRotator(0.f, (Hash(K) % 4) * 90.f + 10.f, 0.f), Cell + FVector(0, 0, R))); }
				}
			}
			if (IsAir(K - Z1) && IsAir(K - Z1 * 2))
			{
				int32 WallDir = -1, NAir = 0;
				for (int32 d = 0; d < 4; ++d) { if (IsAir(K + Side4[d] - Z1)) { ++NAir; } else if (IsSolid(K + Side4[d] - Z1)) { WallDir = d; } }
				if (NAir == 4) { Cand[Ceil].Add(FTransform(FRotator(0.f, (Hash(K) % 8) * 45.f, 0.f), Cell)); }
				else if (WallDir >= 0 && NAir == 3)
				{
					const FVector D(Side4[WallDir]);
					Cand[CeilWall].Add(FTransform((-D).Rotation(), Cell + D * R * 0.3f - FVector(0, 0, 20.f)));
				}
			}
		}
		// 2) gli arredi: un componente a istanze per tipo, scelti a passo regolare (sparsi per tutto lo scafo)
		int32 Used[4] = { 0, 0, 0, 0 };
		for (int32 t = 0; t < 5; ++t)
		{
			const FKind& Kd = Kinds[Side][t];
			const FString N = Kd.Name;
			UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), *N, *N));
			const TArray<FTransform>& Cs = Cand[Kd.Where];
			if (!SM || Cs.Num() == 0) { Out.Ism.Add(nullptr); continue; }
			UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(Owner);
			I->SetStaticMesh(SM);
			I->SetupAttachment(M);
			I->SetMobility(EComponentMobility::Movable);
			if (Kd.bSolid) { I->SetCollisionProfileName(TEXT("BlockAll")); }
			else { I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetCastShadow(false); }
			I->SetCullDistances(0, 70000);
			I->RegisterComponent();
			Owner->AddInstanceComponent(I);
			Out.Ism.Add(I);
			// due tipi alla parete: si alternano (uno si' e uno no) invece di finire tutti nello stesso posto
			const int32 Offset = Used[Kd.Where]++;
			const int32 Step = FMath::Max(1, Cs.Num() / Kd.Max);
			int32 Placed = 0;
			for (int32 c = (Offset * Step) / 2; c < Cs.Num() && Placed < Kd.Max; c += Step)
			{
				FProp& P = Out.Props.AddDefaulted_GetRef();
				P.Type = t;
				P.Xf = Cs[c];
				if (Kd.Scale != 1.f) { P.Xf = TurretXf(Cs[c].GetLocation(), Cs[c].Rotator().Yaw, Kd.Scale); }
				P.bTurret = Kd.Scale != 1.f;
				P.bHang = !Kd.bSolid;
				P.Anchor = FIntVector(FMath::FloorToInt(Cs[c].GetLocation().X / R), FMath::FloorToInt(Cs[c].GetLocation().Y / R),
					Kd.Where == Open || Kd.Where == Wall ? FMath::RoundToInt(Cs[c].GetLocation().Z / R) - 1 : FMath::RoundToInt(Cs[c].GetLocation().Z / R));
				P.Tip = TurretTip[Side] * Kd.Scale;
				P.Inst = I->AddInstance(P.Xf, false);
				++Placed;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("EyeCruiserInside: fazione %d, %d arredi (posti: %d appesi, %d pareti, %d sale, %d angoli)"),
			Side, Out.Props.Num(), Cand[Ceil].Num(), Cand[Wall].Num(), Cand[Open].Num(), Cand[CeilWall].Num());
	}

	void Tick(FSet& S, const UEyeBlockMesh* M, UObject* Ctx)
	{
		if (!M || S.Props.Num() == 0) { return; }
		const int32 N = FMath::Min(24, S.Props.Num());
		for (int32 n = 0; n < N; ++n)
		{
			S.Next = (S.Next + 1) % S.Props.Num();
			FProp& P = S.Props[S.Next];
			UInstancedStaticMeshComponent* I = S.Ism.IsValidIndex(P.Type) ? S.Ism[P.Type] : nullptr;
			if (!I) { continue; }
			bool bHere = M->Cells.Contains(P.Anchor);
			for (int32 d = 0; d < 4 && bHere && P.bTurret; ++d) { bHere = M->Cells.Contains(P.Anchor + Side4[d]); }   // la torretta: basta un buco accanto
			if (bHere == !P.bGone) { continue; }
			P.bGone = !bHere;
			if (P.bGone)
			{
				const FVector W = M->GetComponentTransform().TransformPosition(P.Xf.GetLocation() + FVector(0, 0, P.bHang ? (P.bTurret ? -60.f : -250.f) : 200.f));
				FTransform Hid = P.Xf;
				Hid.SetScale3D(FVector(0.001f));
				Hid.AddToTranslation(FVector(0, 0, -50.f));
				I->UpdateInstanceTransform(P.Inst, Hid, false, true, true);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
				{
					FX->Fireball(W, 350.f);
					FX->Debris(W, FLinearColor(0.12f, 0.1f, 0.09f), 8, FVector::ZeroVector, 1500.f, 60.f);
					FX->Smoke(W, 2, 500.f, FLinearColor(0.05f, 0.04f, 0.035f), 8.f, 80.f);
				}
				if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->PlayFar(TEXT("explosion_far"), W, 0.6f, 1.2f, 60000.f); }
			}
			else
			{
				I->UpdateInstanceTransform(P.Inst, P.Xf, false, true, true);
			}
		}
	}

	int32 Alive(const FSet& S)
	{
		int32 N = 0;
		for (const FProp& P : S.Props) { N += P.bGone ? 0 : 1; }
		return N;
	}
	void Defend(FSet& S, const UEyeBlockMesh* M, float Dt, AActor* Owner, AEyeSurvivor* Me, const FVector* TestTarget)
	{
		S.FireT -= Dt;
		if (S.FireT > 0.f || !M || !Me || !Owner || Me->IsDead() || ((int32)Me->GetFaction() == S.Side && !TestTarget)) { return; }
		S.FireT = 0.45f;
		const FTransform X = M->GetComponentTransform();
		const FVector Target = TestTarget ? *TestTarget : Me->GetActorLocation() + FVector(0, 0, 40.f);
		const FVector LocalT = X.InverseTransformPosition(Target);
		int32 Fired = 0;
		for (FProp& P : S.Props)
		{
			if (!P.bTurret || P.bGone || Fired >= 2) { continue; }
			if (FVector::DistSquared(P.Xf.GetLocation(), LocalT) > FMath::Square(4500.f)) { continue; }
			UInstancedStaticMeshComponent* I = S.Ism.IsValidIndex(P.Type) ? S.Ism[P.Type] : nullptr;
			if (!I) { continue; }
			// gira verso di te
			const FVector D = LocalT - P.Xf.GetLocation();
			P.Xf = TurretXf(P.Xf.GetLocation() + FVector(0, 0, 10.f), D.Rotation().Yaw, P.Xf.GetScale3D().X);
			I->UpdateInstanceTransform(P.Inst, P.Xf, false, true, true);
			const FVector From = X.TransformPosition(P.Xf.TransformPosition(P.Tip / P.Xf.GetScale3D().X));
			// ti vede? (un cubetto in mezzo ferma il colpo)
			const FVector Dir = (Target - From).GetSafeNormal();
			const float Len = FVector::Dist(From, Target);
			float Hit = 0.f;
			if (M->Ray(From + Dir * 60.f, Dir, Len - 120.f, Hit)) { continue; }
			++Fired;
			++S.Shots;
			const bool bHit = FMath::FRand() < 0.5f;
			const FVector To = bHit ? Target : Target + FMath::VRand() * 160.f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Owner))
			{
				const FLinearColor Col = S.Side == 0 ? FLinearColor(1.f, 0.3f, 0.08f) : (S.Side == 1 ? FLinearColor(1.f, 0.85f, 0.35f) : FLinearColor(0.35f, 1.f, 0.25f));
				if (S.Side == 0) { FX->Tracer(From, To, Col, 25000.f, 6.f); }
				else { FX->Beam(From, To, Col, 7.f, 0.12f); }
				FX->Flash(From, Col, 20.f, 500.f, 0.08f);
			}
			if (UEyeSfx* Sfx = UEyeSfx::Get(Owner)) { Sfx->Play(S.Side == 0 ? TEXT("shot_enemy") : TEXT("laser"), From, 0.8f, 1.f, 6000.f); }
			if (bHit && !TestTarget) { Me->TakeDamage(5.f, FDamageEvent(), nullptr, Owner); }
		}
	}

	int32 Turrets(const FSet& S)
	{
		int32 N = 0;
		for (const FProp& P : S.Props) { N += (P.bTurret && !P.bGone) ? 1 : 0; }
		return N;
	}
}
