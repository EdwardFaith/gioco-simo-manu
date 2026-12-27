#include "Terra/EyeImpact.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"

#include "Engine/World.h"

namespace EyeImpact
{
	const FStyle& Style(uint8 Hit)
	{
		//                          spinta  su   giri  vivo  giu'   carne corazza insetti
		static const FStyle S[Num] = {
			{ TEXT("NIENTE"),         240.f,  70.f,   0.f, 0.35f, 0.0f, 1.f, 1.0f, 1.0f, MNone,  true,  nullptr },
			{ TEXT("LEGGERO"),        240.f,  70.f,   0.f, 0.35f, 0.0f, 1.f, 0.5f, 1.0f, MNone,  false, nullptr },
			{ TEXT("FUCILE"),         380.f, 110.f,  20.f, 0.35f, 0.0f, 1.f, 0.6f, 1.0f, MNone,  false, nullptr },
			{ TEXT("GROSSO CALIBRO"), 780.f, 260.f, 130.f, 0.50f, 0.9f, 1.f, 0.9f, 1.0f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("PALLETTONI"),    1050.f, 350.f, 200.f, 0.60f, 1.3f, 1.f, 0.45f, 1.1f, MNone, false, TEXT("hit_carne") },
			{ TEXT("CECCHINO"),      1000.f, 240.f,  90.f, 0.50f, 1.2f, 1.f, 1.3f, 1.0f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("FRECCETTE"),      640.f, 160.f,   0.f, 0.40f, 0.0f, 1.f, 1.1f, 1.0f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("RAGGIO"),         110.f,  20.f,   0.f, 0.10f, 0.0f, 1.f, 0.8f, 1.0f, MBurn,  false, nullptr },
			{ TEXT("RAGGIO PESANTE"), 780.f, 220.f,  70.f, 0.40f, 0.9f, 1.f, 1.3f, 1.0f, MBurn,  false, TEXT("hit_brucia") },
			{ TEXT("PLASMA"),         560.f, 270.f,  60.f, 0.35f, 0.0f, 1.f, 1.0f, 1.2f, MBurn,  false, TEXT("hit_brucia") },
			{ TEXT("SACRO"),          520.f, 640.f,  40.f, 0.40f, 0.8f, 1.f, 0.9f, 1.1f, MBurn,  false, TEXT("hit_brucia") },
			{ TEXT("SCOSSA"),         260.f, 170.f,   0.f, 0.20f, 1.0f, 1.f, 1.4f, 1.0f, MShock, false, TEXT("hit_scossa") },
			{ TEXT("FUOCO"),          380.f, 150.f,   0.f, 0.25f, 0.0f, 1.f, 0.5f, 1.5f, MBurn,  false, TEXT("hit_brucia") },
			{ TEXT("ACIDO"),          160.f,  60.f,   0.f, 0.15f, 0.0f, 1.f, 1.4f, 0.5f, MAcid,  false, TEXT("hit_acido") },
			{ TEXT("SPINE"),          560.f, 130.f,   0.f, 0.40f, 0.0f, 1.f, 0.7f, 0.8f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("SCIAME"),         220.f,  80.f,   0.f, 0.20f, 0.0f, 1.f, 0.4f, 0.8f, MSwarm, false, nullptr },
			{ TEXT("SPORE"),           80.f,  30.f,   0.f, 0.10f, 0.0f, 1.f, 0.6f, 0.5f, MAcid,  false, nullptr },
			{ TEXT("IONI"),          1350.f, 580.f, 260.f, 0.60f, 1.4f, 1.f, 1.5f, 1.0f, MShock, false, TEXT("hit_scossa") },
			{ TEXT("DARDO"),          680.f, 120.f,   0.f, 0.40f, 0.0f, 1.f, 0.5f, 1.0f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("ANTIMATERIA"),   -720.f, 430.f, 320.f, 0.50f, 0.8f, 1.f, 1.8f, 1.0f, MVoid,  false, TEXT("hit_scossa") },
			{ TEXT("ESPLOSIONE"),    1250.f, 760.f, 380.f, 0.70f, 1.6f, 1.f, 1.0f, 1.0f, MBurn,  true,  nullptr },
			{ TEXT("CANNONATA"),     1700.f, 900.f, 460.f, 0.80f, 2.0f, 1.f, 1.7f, 1.0f, MBurn,  true,  nullptr },
			{ TEXT("LAMA"),           280.f,  60.f,   0.f, 0.40f, 0.0f, 1.f, 0.4f, 1.0f, MNone,  false, nullptr },
			{ TEXT("ARTIGLI"),        340.f,  90.f,   0.f, 0.40f, 0.0f, 1.f, 0.4f, 1.0f, MNone,  false, nullptr },
			{ TEXT("BOTTA"),         1250.f, 520.f, 260.f, 0.80f, 1.6f, 1.f, 0.8f, 1.1f, MNone,  false, TEXT("hit_carne") },
			{ TEXT("INVESTITO"),      900.f, 430.f, 320.f, 0.70f, 1.5f, 1.f, 1.0f, 1.0f, MNone,  true,  TEXT("hit_carne") },
			{ TEXT("RIPARA"),           0.f,   0.f,   0.f, 0.00f, 0.0f, 1.f, 1.0f, 1.0f, MNone,  false, nullptr },
		};
		return S[Hit < Num ? Hit : 0];
	}

	FNow& Now() { static FNow N; return N; }

	FNow Read(float Damage, bool bExplosive)
	{
		FNow N = Now();
		if (N.Hit == None || N.Hit >= Num)
		{
			N.Hit = bExplosive ? Blast : Rifle;
			N.Force = bExplosive ? FMath::Clamp(Damage / 90.f, 0.35f, 1.6f) : FMath::Clamp(Damage / 30.f, 0.2f, 0.9f);
			N.Dir = FVector::ZeroVector;
		}
		N.Force = FMath::Clamp(N.Force, 0.f, 3.f);   // (arriva anche dalla rete)
		return N;
	}

	uint8 HitFor(int32 Arsenal, int32 Slot)
	{
		using namespace EyeArsenal;
		if (Arsenal < 0 || Arsenal >= EyeArsenal::Num())
		{
			static const uint8 Base[NumSlots] = { Light, Buckshot, Rifle, Blade, Sniper, Beam, Blast, Buckshot };
			return Base[FMath::Clamp(Slot, 0, (int32)NumSlots - 1)];
		}
		const FWeapon& W = EyeArsenal::Get(Arsenal);
		const FString Name(W.Name);
		if (W.Slot == SMelee)
		{
			if (Name.Contains(TEXT("MARTELLO")) || Name.Contains(TEXT("PUGNO")) || Name.Contains(TEXT("MAZZA"))) { return Blunt; }
			return Name.Contains(TEXT("ARTIGLI")) ? Claw : Blade;
		}
		const uint8 K = EyeShotFx::KindFor(Arsenal, Slot);
		if (W.Faction == 1 && K != EyeShotFx::Bullet) { return Holy; }
		if (Name.Contains(TEXT("PESANTE")) || Name.Contains(TEXT("MAGNUM"))) { return Heavy; }
		if (W.Slot == SExplosive) { return Blast; }
		switch (K)
		{
		case EyeShotFx::Silenced: return Light;
		case EyeShotFx::Dart: return Dart;
		case EyeShotFx::Pulse: return W.Pellets > 1 ? Rail : Beam;
		case EyeShotFx::Laser: return Beam;
		case EyeShotFx::Rail: return Rail;
		case EyeShotFx::Plasma: return Plasma;
		case EyeShotFx::Lightning: return Shock;
		case EyeShotFx::Fire: return Fire;
		case EyeShotFx::Acid: return Acid;
		case EyeShotFx::Thorn: return W.Slot == SDouble ? Buckshot : Thorn;
		case EyeShotFx::Swarm: return Swarm;
		case EyeShotFx::Spore: return Spore;
		case EyeShotFx::Ion: return Ion;
		case EyeShotFx::Halo: return Holy;
		case EyeShotFx::Bolt: return Bolt;
		case EyeShotFx::Antimatter: return Void;
		case EyeShotFx::Rocket: case EyeShotFx::Grenade: case EyeShotFx::Egg: return Blast;
		default: break;
		}
		if (W.Slot == SShotgun || W.Slot == SDouble) { return Buckshot; }
		if (W.Slot == SSniper) { return Sniper; }
		return W.Slot == SPistol ? Light : Rifle;
	}

	float ForceFor(float Damage, int32 Pellets)
	{
		return FMath::Lerp(0.7f, 1.35f, FMath::Clamp(Damage * FMath::Max(Pellets, 1) / 400.f, 0.f, 1.f));
	}

	uint8 SoldierHit(int32 Side, int32 Kind)
	{
		if (Kind == EyeHordeKind::Sniper) { return Sniper; }
		if (Kind == EyeHordeKind::Heavy) { return Heavy; }
		return Side == 0 ? Beam : (Side == 1 ? Holy : (Side == 2 ? Acid : Rifle));
	}

	uint8 VehicleHit(int32 Side, uint8 Plain)
	{
		// i Seguaci sparano acciaio, i Fedeli luce che solleva, gli Fnord acido che scioglie
		if (Side == 1) { return Holy; }
		if (Side == 2) { return Plain == Heavy ? Thorn : Acid; }
		return Plain;
	}

	float VehicleForce(uint8 Hit, float Damage)
	{
		// un colpo di mezzo spinge sempre da mezzo, qualunque cosa spari
		const float Want = FMath::GetMappedRangeValueClamped(FVector2f(60.f, 190.f), FVector2f(850.f, 1800.f), Damage);
		return FMath::Clamp(Want / FMath::Max(150.f, FMath::Abs(Style(Hit).Push)), 0.6f, 3.f);
	}

	FName VehicleShot(const TCHAR* Base, int32 Side)
	{
		const FString B(Base);
		const FString Root = B == TEXT("vei_mitragliera") && (Side == 1 || Side == 2) ? FString(TEXT("vei_mitra")) : B;
		return FName(*(Root + (Side == 1 ? TEXT("_sole") : (Side == 2 ? TEXT("_fnord") : TEXT("")))));
	}

	FName ShipShot(int32 Side, bool bBig)
	{
		return Side == 1 ? FName(TEXT("nave_sole")) : (Side == 2 ? FName(TEXT("nave_acido")) : FName(bBig ? TEXT("naval_gun") : TEXT("nave_laser")));
	}

	FName SoldierShot(int32 Side, int32 Kind)
	{
		switch (Kind)
		{
		case EyeHordeKind::Tank: return VehicleShot(TEXT("vei_carro"), Side);
		case EyeHordeKind::Rocket: return TEXT("arm_lanciarazzi");
		case EyeHordeKind::Heavy: return TEXT("sol_mitragliere");
		case EyeHordeKind::Sniper: return TEXT("sol_cecchino");
		default: return Side == 0 ? TEXT("sol_occhio") : (Side == 1 ? TEXT("sol_sole") : (Side == 2 ? TEXT("sol_fnord") : TEXT("arm_mitra")));
		}
	}

	FVector Launch(const FNow& N, const FVector& Dir, double WorldX, float Mass)
	{
		const FStyle& S = Style(N.Hit);
		// meno gravita': oltre a cadere piano, si parte anche piu' forte
		const float Loose = 1.f + 0.35f * (1.f - FMath::Clamp(float(EyeTerra::GravityAt(WorldX) / EyeTerra::WorldGravity), 0.f, 1.f));
		const float K = N.Force * Loose * Mass;
		FVector Flat = Dir.GetSafeNormal2D();
		return Flat * S.Push * K + FVector(0.f, 0.f, S.Lift * K * (Dir.Z < -0.7f ? 0.4f : 1.f));
	}

	void Shove(FVector& Vel, const FVector& Want)
	{
		const FVector Flat(Want.X, Want.Y, 0.f);
		const float L = Flat.Size();
		if (L > 1.f)
		{
			const FVector D = Flat / L;
			const float Has = FVector::DotProduct(Vel, D);
			if (Has < L) { Vel += D * (L - Has); }
		}
		Vel.Z = FMath::Max(Vel.Z, Want.Z);
	}

	void Throw(FFlight& F, const FNow& N, const FVector& Dir, double WorldX, float Mass)
	{
		if (!F.bOn) { F = FFlight(); }
		Shove(F.Vel, Launch(N, Dir, WorldX, Mass));
		F.bOn = true;
		F.Hit = N.Hit;
		F.Spin = Style(N.Hit).Spin * N.Force * FMath::FRandRange(0.7f, 1.2f);
		F.Bounces = 0;
	}

	void Fly(const UObject* Ctx, FVector& Feet, FFlight& F, float Dt)
	{
		if (!F.bOn) { F.Air = FMath::FInterpTo(F.Air, 0.f, Dt, 10.f); F.Turn = FMath::FInterpTo(F.Turn, FMath::RoundToFloat(F.Turn / 360.f) * 360.f, Dt, 12.f); return; }
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		F.Time += Dt;
		if (!W || !W->IsGeneratedAt(Feet) || F.Time > 20.f || Feet.Z < -2000.f) { F.bOn = false; return; }
		const auto Drop = EyeTerra::AirStep(F.Vel.Z, Dt, 5000.0, EyeTerra::GravityAt(Feet.X));
		F.Vel.Z = Drop.Speed;
		const FVector Before = F.Vel;
		FEyeMoveResult R;
		W->MoveBox(Feet, F.Vel, FVector(26.f, 26.f, 45.f), Dt, 12.f, R, Drop.DeltaZ - F.Vel.Z * Dt);
		if (R.bHitWall && Before.Size2D() > 350.f)
		{
			Thud(Ctx, Feet + FVector(0, 0, 60.f), -Before.GetSafeNormal2D(), Before.Size2D(), true);
			F.Vel.X = -Before.X * 0.12f; F.Vel.Y = -Before.Y * 0.12f;
		}
		if (R.bGround)
		{
			if (Before.Z < -160.f && F.Bounces < 2)
			{
				Thud(Ctx, Feet, FVector::UpVector, -Before.Z, F.Bounces == 0);
				++F.Bounces;
				F.Vel.Z = FMath::Min(-Before.Z * 0.28f, 260.f);
				F.Vel.X *= 0.6f; F.Vel.Y *= 0.6f;
				F.Spin *= 0.4f;
			}
			else
			{
				F.Vel.X = FMath::FInterpTo(F.Vel.X, 0.f, Dt, 4.f);
				F.Vel.Y = FMath::FInterpTo(F.Vel.Y, 0.f, Dt, 4.f);
				F.Turn = FMath::FInterpTo(F.Turn, FMath::RoundToFloat(F.Turn / 360.f) * 360.f, Dt, 12.f);
				F.Air = FMath::FInterpTo(F.Air, 0.f, Dt, 10.f);
				if (F.Vel.Size2D() < 25.f && F.Air < 0.02f) { F.bOn = false; F.Vel = FVector::ZeroVector; F.Air = 0.f; }
			}
		}
		else
		{
			F.Turn += F.Spin * Dt;
			F.Air = FMath::FInterpTo(F.Air, 1.f, Dt, 9.f);
		}
	}

	FQuat Tumble(const FFlight& F, const FVector& FallDir)
	{
		return FQuat(FVector::CrossProduct(FVector::UpVector, FallDir).GetSafeNormal(), FMath::DegreesToRadians(F.Turn));
	}

	void Thud(const UObject* Ctx, const FVector& At, const FVector& N, float Speed, bool bBlood)
	{
		if (const UEyeSfx* Ear = UEyeSfx::Get(Ctx); Ear && FVector::DistSquared(Ear->GetListener(), At) > FMath::Square(7000.0)) { return; }
		const float K = FMath::Clamp(Speed / 900.f, 0.2f, 1.f);
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(TEXT("hit_tonfo"), At, 0.45f + 0.5f * K, FMath::FRandRange(0.9f, 1.1f) * (1.1f - 0.2f * K), 4500.f); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			FX->Smoke(At, 1 + FMath::RoundToInt(2.f * K), 30.f + 40.f * K, FLinearColor(0.32f, 0.3f, 0.27f), 0.9f, 25.f);
			if (bBlood) { FX->Blood(At + N * 12.f, N, 5 + FMath::RoundToInt(12.f * K), 250.f + 300.f * K, 0.8f); }
		}
	}

	void Smoulder(const UObject* Ctx, uint8 Hit, const FVector& At, float Age, float Dt)
	{
		const uint8 M = Style(Hit).Mark;
		if (M == MNone || Age > 4.5f) { return; }
		if (const UEyeSfx* Ear = UEyeSfx::Get(Ctx); Ear && FVector::DistSquared(Ear->GetListener(), At) > FMath::Square(6000.0)) { return; }
		AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
		if (!FX) { return; }
		const float Fade = 1.f - Age / 4.5f;
		const auto Often = [Dt, Fade](float PerSecond) { return FMath::FRand() < PerSecond * Fade * Dt; };
		const FVector P = At + FMath::VRand() * 32.f;
		switch (M)
		{
		case MBurn:
		{
			if (Often(Hit == Beam ? 3.f : 14.f)) { FX->Sparks(P, FVector::UpVector, 2, Hit == Holy ? FLinearColor(1.f, 0.8f, 0.3f) : FLinearColor(1.f, 0.4f, 0.08f), 190.f); }
			if (Often(4.f)) { FX->Smoke(P, 1, 38.f, FLinearColor(0.06f, 0.055f, 0.05f), 1.6f, 90.f); }
			break;
		}
		case MShock: if (Often(12.f)) { FX->Sparks(P, FMath::VRand(), 4, FLinearColor(0.45f, 0.75f, 1.f), 600.f); } break;
		case MAcid: if (Often(9.f)) { FX->Smoke(P, 1, 34.f, FLinearColor(0.22f, 0.4f, 0.08f), 1.4f, 70.f); } break;
		case MSwarm: if (Often(14.f)) { FX->Sparks(P, FMath::VRand(), 1, FLinearColor(0.5f, 0.9f, 0.1f), 260.f); } break;
		case MVoid: if (Age < 0.9f && Often(40.f)) { FX->Sparks(P, FMath::VRand(), 3, FLinearColor(0.6f, 0.2f, 1.f), 500.f); } break;
		default: break;
		}
	}

	float Left(uint8 Hit, float Age)
	{
		if (Hit == Void) { return FMath::Clamp(1.f - (Age - 0.45f) / 0.55f, 0.02f, 1.f); }
		if (Hit == Acid || Hit == Spore) { return FMath::Clamp(1.f - (Age - 1.4f) / 3.5f, 0.2f, 1.f); }
		return 1.f;
	}
}
