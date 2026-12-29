#include "Terra/EyeShotFx.h"
#include "Terra/EyeBlastFeel.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeArsenal.h"

using namespace EyeFX;

namespace EyeShotFx
{
	namespace
	{


		// una particella luminosa (bGlow) o solida
		void Dot(AEyeTerraFX* FX, const FVector& Pos, const FVector& Vel, const FVector& Size, float Life, const FLinearColor& C, float Em, uint16 Flags, float Gravity = 0.f, float Drag = 0.f, bool bGlow = true)
		{
			FEyeParticle P;
			P.Pos = Pos;
			P.Vel = Vel;
			P.Size = Size;
			P.Rot = (Flags & AlignVel) ? FQuat::Identity : FMath::VRand().ToOrientationQuat();
			P.Spin = (Flags & AlignVel) ? FVector::ZeroVector : FMath::VRand() * 4.f;
			P.Life = FMath::Max(0.02f, Life);
			P.Gravity = Gravity;
			P.Drag = Drag;
			P.Color = C;
			P.Emissive = Em * 0.18f;   // meno luce: si vede il colore (arancio, blu, verde) e non solo bianco
			P.Flags = Flags;
			FX->Spawn(P, bGlow);
		}

		// una nuvola semitrasparente (Em = opacita')
		void Puff(AEyeTerraFX* FX, const FVector& Pos, const FVector& Vel, float Size, float Life, const FLinearColor& C, float Opacity)
		{
			FEyeParticle P;
			P.Pos = Pos;
			P.Vel = Vel;
			P.Size = FVector(Size);
			P.Rot = FMath::VRand().ToOrientationQuat();
			P.Spin = FMath::VRand() * 0.5f;
			P.Life = Life;
			P.Gravity = 0.f;
			P.Drag = 0.8f;
			P.Color = C;
			P.Emissive = Opacity;
			P.Flags = Haze;
			FX->Spawn(P, false);
		}

		// un fulmine a zig-zag da A a B (con i rami se bBranches)
		void Zap(AEyeTerraFX* FX, const FVector& A, const FVector& B, const FLinearColor& C, float Width, float Life, bool bBranches)
		{
			const FVector D = B - A;
			const float Len = D.Size();
			if (Len < 2.f) { return; }
			const FVector Dir = D / Len;
			FVector X, Y;
			Dir.FindBestAxisVectors(X, Y);
			const int32 N = FMath::Clamp(FMath::RoundToInt(Len / 110.f), 3, 22);
			const float Jit = FMath::Min(Len * 0.035f, 40.f);
			FVector Prev = A;
			for (int32 i = 1; i <= N; ++i)
			{
				const float T = (float)i / N;
				const float Taper = i == N ? 0.f : FMath::Sin(T * PI);
				const FVector Pt = A + D * T + (X * FMath::FRandRange(-1.f, 1.f) + Y * FMath::FRandRange(-1.f, 1.f)) * Jit * Taper;
				FX->Beam(Prev, Pt, C, Width, Life);
				FX->Beam(Prev, Pt, C * 2.2f, Width * 0.3f, Life * 0.6f);
				// un ramo che si stacca e si perde
				if (bBranches && i < N && FMath::FRand() < 0.22f)
				{
					FVector Q = Pt;
					FVector BDir = (Dir + FMath::VRand() * 0.9f).GetSafeNormal();
					for (int32 k = 0; k < 3; ++k)
					{
						const FVector Q2 = Q + (BDir + FMath::VRand() * 0.4f).GetSafeNormal() * FMath::FRandRange(25.f, 60.f);
						FX->Beam(Q, Q2, C, Width * 0.45f, Life * 0.8f);
						Q = Q2;
					}
				}
				Prev = Pt;
			}
		}

		// un anello di particelle attorno all'asse Dir, che vola con Vel e si allarga con Grow
		void Ring(AEyeTerraFX* FX, const FVector& Center, const FVector& Dir, float Radius, int32 Count, const FVector& Vel, float Expand, float Size, float Life, const FLinearColor& C, float Em)
		{
			FVector X, Y;
			Dir.FindBestAxisVectors(X, Y);
			for (int32 i = 0; i < Count; ++i)
			{
				const float A = 2.f * PI * i / Count;
				const FVector R = X * FMath::Cos(A) + Y * FMath::Sin(A);
				Dot(FX, Center + R * Radius, Vel + R * Expand, FVector(Size), Life, C, Em, Fade);
			}
		}

		// una palla che vola da From a To, con la coda
		void Ball(AEyeTerraFX* FX, const FVector& From, const FVector& To, float Speed, float Size, const FLinearColor& C, float Em, int32 Tail)
		{
			const FVector D = To - From;
			const float Len = D.Size();
			if (Len < 1.f) { return; }
			const FVector Dir = D / Len;
			for (int32 k = 0; k <= Tail; ++k)
			{
				const float Back = k * Size * 1.3f;
				const float S = Size * (1.f - k * 0.7f / FMath::Max(Tail, 1));
				Dot(FX, From - Dir * Back, Dir * Speed, FVector(S), (Len + Back) / Speed, k == 0 ? C : C * 0.8f, k == 0 ? Em : Em * 0.6f, 0);
			}
			// il cuore bianco
			Dot(FX, From, Dir * Speed, FVector(Size * 0.45f), Len / Speed, FLinearColor(1.f, 0.97f, 0.9f), Em * 1.4f, 0);
		}

		// un oggetto lanciato ad arco che arriva (piu' o meno) in To
		void Lob(AEyeTerraFX* FX, const FVector& From, const FVector& To, float Speed, const FVector& Size, const FLinearColor& C, float Em, bool bGlow)
		{
			const FVector D = To - From;
			const float T = FMath::Clamp(D.Size() / Speed, 0.08f, 1.6f);
			const float Grav = 980.f;
			const FVector V = D / T + FVector(0.f, 0.f, 0.5f * Grav * T);
			Dot(FX, From, V, Size, T, C, Em, 0, Grav, 0.f, bGlow);
		}

		const FLinearColor Ember(1.f, 0.42f, 0.06f), FlameY(1.f, 0.78f, 0.25f), Gunfire(1.f, 0.55f, 0.15f);
		const FLinearColor AcidG(0.4f, 1.f, 0.1f), Larva(0.12f, 0.3f, 0.05f), SporeG(0.32f, 0.55f, 0.14f), Violet(0.55f, 0.1f, 1.f);
	}

	const TCHAR* KindName(uint8 Kind)
	{
		static const TCHAR* Names[Num] = { TEXT("PROIETTILE"), TEXT("SILENZIATO"), TEXT("FRECCETTE"), TEXT("IMPULSI"), TEXT("RAGGIO"), TEXT("RAGGIO DI PRECISIONE"),
			TEXT("PLASMA"), TEXT("FULMINI"), TEXT("FIAMME"), TEXT("ACIDO"), TEXT("SPINE"), TEXT("SCIAME"), TEXT("SPORE"), TEXT("IONI"), TEXT("ANELLI DI LUCE"),
			TEXT("RAZZO"), TEXT("GRANATA"), TEXT("UOVO"), TEXT("DARDO"), TEXT("ANTIMATERIA") };
		return Names[FMath::Min<int32>(Kind, Num - 1)];
	}

	uint8 KindFor(int32 Arsenal, int32 Slot)
	{
		if (Arsenal < 0 || Arsenal >= EyeArsenal::Num())
		{
			// le armi base: rivoltella, pompa, mitra, piccone, precisione, fucile a raggi, lanciarazzi, doppietta
			static const uint8 Base[EyeArsenal::NumSlots] = { Bullet, Bullet, Bullet, Bullet, Bullet, Pulse, Rocket, Bullet };
			return Base[FMath::Clamp(Slot, 0, (int32)EyeArsenal::NumSlots - 1)];
		}
		static TArray<uint8> Kinds;
		if (Kinds.Num() != EyeArsenal::Num())
		{
			// dal nome: il primo che corrisponde (i piu' precisi prima)
			struct FRule { const TCHAR* Part; uint8 Kind; };
			static const FRule Rules[] = {
				{ TEXT("SILENZIATA"), Silenced }, { TEXT("LANCIARAZZI"), Rocket }, { TEXT("BOMBARDA"), Rocket },
				{ TEXT("DOPPIETTA AL PLASMA"), Plasma }, { TEXT("DOPPIETTA A DRAGO"), Fire }, { TEXT("TROMBONE"), Fire },
				{ TEXT("SOLE TASCABILE"), Plasma }, { TEXT("SPUTA-ACIDO"), Acid }, { TEXT("PISTOLA DEL MEDICO"), Pulse }, { TEXT("RAGGI ROSSI"), Pulse },
				{ TEXT("FRECCETTE"), Dart }, { TEXT("BORDATA"), Pulse }, { TEXT("BOCCA DI SCIAME"), Swarm }, { TEXT("OCCHIO ROSSO"), Pulse },
				{ TEXT("ARCHIBUGIO"), Plasma }, { TEXT("LANCIA-SPINE"), Thorn }, { TEXT("PRECISIONE A RAGGI"), Rail }, { TEXT("ANTIMATERIA"), Antimatter },
				{ TEXT("BALESTRA"), Bolt }, { TEXT("OCCHIO DEL GIUDIZIO"), Rail }, { TEXT("DARDO DEL SOLE"), Plasma }, { TEXT("SPINA DEL NIDO"), Thorn },
				{ TEXT("FUCILE A PLASMA"), Plasma }, { TEXT("RAGGIO CONTINUO"), Laser }, { TEXT("FULMINATORE"), Lightning }, { TEXT("IONI"), Ion },
				{ TEXT("PRISMA"), Laser }, { TEXT("AUREOLA"), Halo }, { TEXT("SPORE"), Spore }, { TEXT("LANCIAGRANATE"), Grenade }, { TEXT("MORTAIO"), Grenade },
				{ TEXT("LACRIMA"), Plasma }, { TEXT("TROMBA DEL GIUDIZIO"), Plasma }, { TEXT("UOVO"), Egg }, { TEXT("CANNE MOZZE DEL NIDO"), Thorn },
				{ TEXT("DOPPIO SGUARDO"), Pulse },
			};
			Kinds.SetNum(EyeArsenal::Num());
			for (int32 i = 0; i < Kinds.Num(); ++i)
			{
				const EyeArsenal::FWeapon& W = EyeArsenal::Get(i);
				const FString Name(W.Name);
				uint8 K = 255;
				for (const FRule& R : Rules) { if (Name.Contains(R.Part)) { K = R.Kind; break; } }
				if (K == 255) { K = W.Explode > 0.f ? Plasma : Bullet; }   // le altre: proiettili
				Kinds[i] = K;
			}
		}
		return Kinds[Arsenal];
	}

	bool HasCasing(uint8 Kind)
	{
		return Kind == Bullet || Kind == Silenced || Kind == Dart;
	}

	FLinearColor LightColor(uint8 Kind, const FLinearColor& Tint)
	{
		switch (Kind)
		{
		case Bullet: case Silenced: case Dart: case Rocket: case Grenade: return FLinearColor(1.f, 0.62f, 0.25f);
		case Fire: return FLinearColor(1.f, 0.45f, 0.1f);
		case Acid: case Thorn: case Swarm: case Spore: case Egg: return FLinearColor(0.5f, 1.f, 0.2f);
		case Antimatter: return Violet;
		case Bolt: return FLinearColor(0.f, 0.f, 0.f);
		default: return Tint;
		}
	}

	void Muzzle(AEyeTerraFX* FX, uint8 Kind, const FVector& At, const FVector& Fwd, const FLinearColor& Tint, float Weight, int32 Pellets)
	{
		if (!FX) { return; }
		const float Big = Pellets > 1 ? 1.6f : 1.f;
		switch (Kind)
		{
		case Bullet: case Dart:
		default:
			for (int32 i = 0; i < 6; ++i)
			{
				Dot(FX, At + Fwd * (4.f + i * 3.f), (Fwd + FMath::VRand() * 0.35f) * FMath::FRandRange(300.f, 1200.f), FVector(FMath::FRandRange(3.f, 9.f) * Big), FMath::FRandRange(0.03f, 0.08f), Gunfire, 90.f, Shrink);
			}
			FX->Smoke(At + Fwd * 15.f, Pellets > 1 ? 4 : 2, 8.f, FLinearColor(0.25f, 0.24f, 0.22f), 0.9f, 50.f);
			break;
		case Silenced:
			Dot(FX, At + Fwd * 4.f, Fwd * 400.f, FVector(2.5f), 0.03f, Gunfire, 15.f, Shrink);
			FX->Smoke(At + Fwd * 8.f, 1, 4.f, FLinearColor(0.3f, 0.3f, 0.28f), 0.6f, 30.f);
			break;
		case Pulse:
			for (int32 i = 0; i < 5; ++i) { Dot(FX, At + Fwd * 3.f, (Fwd + FMath::VRand() * 0.3f) * FMath::FRandRange(200.f, 700.f), FVector(FMath::FRandRange(2.f, 5.f)), 0.07f, Tint, 45.f, Shrink); }
			Ring(FX, At + Fwd * 6.f, Fwd, 3.f, 8, Fwd * 300.f, 90.f, 1.f, 0.1f, Tint, 40.f);
			break;
		case Laser:
			Dot(FX, At + Fwd * 2.f, FVector::ZeroVector, FVector(4.f), 0.05f, Tint, 55.f, Shrink);
			Dot(FX, At + Fwd * 2.f, FVector::ZeroVector, FVector(2.f), 0.05f, FLinearColor::White, 70.f, Shrink);
			break;
		case Rail:
			for (int32 i = 0; i < 10; ++i) { Dot(FX, At + Fwd * (i * 4.f), Fwd * FMath::FRandRange(200.f, 900.f) + FMath::VRand() * 150.f, FVector(FMath::FRandRange(2.f, 5.f)), 0.15f, Tint, 50.f, Shrink); }
			Ring(FX, At + Fwd * 8.f, Fwd, 4.f, 12, Fwd * 200.f, 140.f, 1.2f, 0.18f, Tint, 45.f);
			FX->Smoke(At - Fwd * 20.f, 3, 6.f, FLinearColor(0.7f, 0.75f, 0.8f), 1.2f, 70.f);   // lo sfiato del calore
			break;
		case Plasma: case Ion: case Halo:
			for (int32 i = 0; i < 8; ++i) { Dot(FX, At + Fwd * 4.f, (Fwd + FMath::VRand() * 0.5f) * FMath::FRandRange(200.f, 900.f), FVector(FMath::FRandRange(1.5f, 3.5f) * Big * (Kind == Ion ? 1.5f : 1.f)), 0.08f, Tint, 45.f, Shrink); }
			if (Kind == Ion) { Ring(FX, At + Fwd * 6.f, Fwd, 6.f, 12, FVector::ZeroVector, 160.f, 1.6f, 0.2f, Tint, 40.f); }
			break;
		case Lightning:
			// scariche che saltano attorno alla bocca
			for (int32 i = 0; i < 4; ++i) { Zap(FX, At, At + (Fwd * 0.6f + FMath::VRand()).GetSafeNormal() * FMath::FRandRange(4.f, 8.f), Tint * 0.12f, 0.6f, 0.05f, false); }
			FX->Sparks(At, Fwd, 6, Tint, 700.f);
			break;
		case Fire:
			for (int32 i = 0; i < 12; ++i)
			{
				Dot(FX, At + Fwd * FMath::FRandRange(4.f, 20.f), (Fwd + FMath::VRand() * 0.25f) * FMath::FRandRange(500.f, 1600.f), FVector(FMath::FRandRange(1.5f, 3.5f)), FMath::FRandRange(0.06f, 0.14f), FMath::FRand() < 0.5f ? Ember : FlameY, 10.f, Grow | Fade, -200.f, 2.f);
			}
			FX->Smoke(At + Fwd * 50.f, 2, 6.f, FLinearColor(0.12f, 0.1f, 0.09f), 0.8f, 80.f);
			break;
		case Acid: case Thorn: case Swarm: case Spore: case Egg:
			// lo sputo: goccioline e un soffio verde
			for (int32 i = 0; i < 6; ++i) { Dot(FX, At + Fwd * 4.f, (Fwd + FMath::VRand() * 0.4f) * FMath::FRandRange(250.f, 700.f), FVector(FMath::FRandRange(1.5f, 3.5f)), 0.35f, Kind == Swarm ? Larva : AcidG, 12.f, Shrink, 980.f); }
			Puff(FX, At + Fwd * 40.f, Fwd * 120.f, 3.f, 0.5f, SporeG, 0.25f);
			break;
		case Rocket: case Grenade:
			for (int32 i = 0; i < 8; ++i) { Dot(FX, At + Fwd * 6.f, (Fwd + FMath::VRand() * 0.4f) * FMath::FRandRange(300.f, 900.f), FVector(FMath::FRandRange(2.f, 5.f)), 0.08f, Gunfire, 60.f, Shrink); }
			FX->Smoke(At + Fwd * 60.f, 2, 5.f, FLinearColor(0.5f, 0.48f, 0.45f), 1.f, 40.f);
			if (Kind == Rocket) { FX->Smoke(At - Fwd * 70.f, 4, 16.f, FLinearColor(0.55f, 0.53f, 0.5f), 1.8f, 30.f); }   // la vampata dietro
			break;
		case Bolt:
			break;   // la balestra non fa luce ne' fumo
		case Antimatter:
			for (int32 i = 0; i < 10; ++i)
			{
				const FVector R = FMath::VRand() * FMath::FRandRange(20.f, 40.f);
				Dot(FX, At + R, -R / 0.12f, FVector(FMath::FRandRange(2.f, 5.f)), 0.12f, Violet, 50.f, Shrink);   // risucchiate nella canna
			}
			Ring(FX, At + Fwd * 8.f, Fwd, 5.f, 14, Fwd * 150.f, 200.f, 1.6f, 0.22f, Violet, 45.f);
			break;
		}
	}

	void Trail(AEyeTerraFX* FX, uint8 Kind, const FVector& MuzzleAt, const FVector& To, const FLinearColor& Tint, int32 Pellet, int32 Pellets, float FireGap)
	{
		if (!FX) { return; }
		// i colpi che volano partono un poco davanti alla canna: attaccati alla camera coprirebbero tutto lo schermo
		const FVector D0 = To - MuzzleAt;
		const float L0 = D0.Size();
		if (L0 < 5.f) { return; }
		EyeBlast::Whizz(FX, MuzzleAt, To, 32000.f, Kind == Rocket || Kind == Rail || Kind == Antimatter);   // (Claude di Manu) se ti sfiora, fischia
		const bool bBeam = Kind == Laser || Kind == Rail || Kind == Antimatter;
		const FVector From = bBeam ? MuzzleAt : MuzzleAt + D0 / L0 * FMath::Min(120.f, L0 * 0.4f);
		const FVector D = To - From;
		const float Len = D.Size();
		if (Len < 5.f) { return; }
		const FVector Dir = D / Len;
		switch (Kind)
		{
		case Bullet:
		default:
			if (Pellet % 2 == 0 || Pellets == 1) { FX->Tracer(From, To, Tint, 32000.f, Pellets > 1 ? 1.6f : 2.4f); }
			break;
		case Silenced:
			FX->Tracer(From, To, Tint * 0.35f, 32000.f, 1.f);
			break;
		case Dart:
			FX->Tracer(From, To, FLinearColor(0.9f, 0.95f, 1.f), 22000.f, 1.2f);
			break;
		case Pulse:
		{
			const float Sp = 15000.f;
			Dot(FX, From + Dir * 60.f, Dir * Sp, FVector(110.f, 5.f, 5.f), (Len - 60.f) / Sp, Tint, 40.f, AlignVel);
			Dot(FX, From + Dir * 60.f, Dir * Sp, FVector(90.f, 2.f, 2.f), (Len - 60.f) / Sp, FLinearColor(1.f, 0.95f, 0.95f), 60.f, AlignVel);
			break;
		}
		case Laser:
		{
			// il raggio resta acceso fino al colpo dopo: sembra continuo
			const float L = FMath::Clamp(FireGap * 1.4f, 0.05f, 0.2f);
			FX->Beam(From, To, Tint * 0.3f, 3.5f, L);
			FX->Beam(From, To, FLinearColor(1.f, 0.97f, 0.95f) * 0.25f, 1.2f, L);
			for (int32 i = 0; i < 3; ++i) { Dot(FX, From + D * FMath::FRand(), FMath::VRand() * 60.f, FVector(1.5f), 0.15f, Tint, 40.f, Shrink); }
			break;
		}
		case Rail:
		{
			FX->Beam(From, To, Tint * 0.3f, 7.f, 0.35f);
			FX->Beam(From, To, FLinearColor(1.f, 1.f, 1.f) * 0.3f, 2.5f, 0.2f);
			// la spirale attorno al raggio
			FVector X, Y;
			Dir.FindBestAxisVectors(X, Y);
			const int32 N = FMath::Clamp(FMath::RoundToInt(Len / 50.f), 10, 70);
			for (int32 i = 0; i < N; ++i)
			{
				const float T = (float)i / N;
				const float A = T * Len / 35.f;
				const FVector R = X * FMath::Cos(A) + Y * FMath::Sin(A);
				Dot(FX, From + D * T + R * 9.f, R * 40.f, FVector(2.2f), FMath::FRandRange(0.35f, 0.7f), Tint, 40.f, Fade | Shrink);
			}
			break;
		}
		case Plasma:
			Ball(FX, From, To, 9000.f, Pellets > 1 ? 9.f : 16.f, Tint, 45.f, Pellets > 1 ? 1 : 3);
			break;
		case Lightning:
			Zap(FX, From, To, Tint * 0.12f, 3.f, 0.13f, true);
			if (Pellet == 0) { FX->Flash(From + D * 0.5f, Tint, 10.f, 1500.f, 0.1f); }   // il cielo si illumina un attimo
			break;
		case Fire:
		{
			// il soffio del drago: fiammate che volano e si allargano, poi le braci
			const float Sp = FMath::FRandRange(3500.f, 5500.f);
			const float Life = FMath::Min(Len / Sp, 0.45f);
			for (int32 i = 0; i < 3; ++i)
			{
				const FVector V = (Dir + FMath::VRand() * 0.05f) * Sp * FMath::FRandRange(0.85f, 1.1f);
				Dot(FX, From + Dir * FMath::FRandRange(20.f, 70.f), V, FVector(FMath::FRandRange(5.f, 10.f)), Life, i == 0 ? FlameY : (Tint.G > 0.7f ? Tint : Ember), 10.f, Grow | Fade, -150.f, 0.4f);
			}
			if (Pellet % 2 == 0) { FX->Tracer(From, To, Ember, 12000.f, 1.8f); }   // la brace che arriva fino in fondo
			break;
		}
		case Acid:
			Lob(FX, From, To, 3200.f, FVector(5.f), AcidG, 18.f, true);
			Lob(FX, From, To + FMath::VRand() * 20.f, 3000.f, FVector(2.5f), AcidG, 12.f, true);
			break;
		case Thorn:
		{
			const float Sp = 16000.f;
			Dot(FX, From + Dir * 30.f, Dir * Sp, FVector(42.f, 2.2f, 2.2f), (Len - 30.f) / Sp, Tint * 0.5f + FLinearColor(0.25f, 0.2f, 0.08f), 8.f, AlignVel);
			break;
		}
		case Swarm:
		{
			const float Sp = FMath::FRandRange(2600.f, 3600.f);
			Dot(FX, From + FMath::VRand() * 8.f, Dir * Sp + FMath::VRand() * 350.f, FVector(FMath::FRandRange(3.f, 5.f), 2.f, 2.f), FMath::Min(Len / Sp, 1.5f), Larva, 4.f, Flutter);
			break;
		}
		case Spore:
		{
			const float Sp = FMath::FRandRange(1600.f, 2400.f);
			Puff(FX, From + Dir * 30.f, Dir * Sp + FMath::VRand() * 120.f, 9.f, FMath::Clamp(Len / Sp, 0.4f, 2.f), SporeG, 0.35f);
			Dot(FX, From + Dir * 30.f, Dir * Sp + FMath::VRand() * 200.f, FVector(2.f), FMath::Clamp(Len / Sp, 0.4f, 2.f), AcidG, 15.f, Flutter);
			break;
		}
		case Ion:
		{
			const float Sp = 7000.f;
			Ball(FX, From, To, Sp, 34.f, Tint, 55.f, 3);
			FVector X, Y;
			Dir.FindBestAxisVectors(X, Y);
			for (int32 r = 0; r < 2; ++r)
			{
				for (int32 i = 0; i < 10; ++i)
				{
					const float A = 2.f * PI * i / 10 + r * 0.3f;
					Dot(FX, From - Dir * (r * 50.f) + (X * FMath::Cos(A) + Y * FMath::Sin(A)) * 30.f, Dir * Sp, FVector(4.f), (Len + r * 50.f) / Sp, Tint, 45.f, 0);
				}
			}
			break;
		}
		case Halo:
		{
			const float Sp = 8000.f;
			FVector X, Y;
			Dir.FindBestAxisVectors(X, Y);
			for (int32 r = 0; r < 2; ++r)
			{
				const float Rad = r == 0 ? 32.f : 20.f;
				for (int32 i = 0; i < 16; ++i)
				{
					const float A = 2.f * PI * i / 16;
					Dot(FX, From + Dir * (20.f - r * 40.f) + (X * FMath::Cos(A) + Y * FMath::Sin(A)) * Rad, Dir * Sp, FVector(5.f), (Len + r * 40.f) / Sp, r == 0 ? Tint : FLinearColor(1.f, 0.97f, 0.85f), 45.f, 0);
				}
			}
			break;
		}
		case Rocket:
		{
			const float Sp = 7000.f;
			Dot(FX, From + Dir * 40.f, Dir * Sp, FVector(30.f, 6.f, 6.f), (Len - 40.f) / Sp, FLinearColor(0.15f, 0.15f, 0.14f), 0.f, AlignVel, 0.f, 0.f, false);   // il razzo
			Dot(FX, From + Dir * 10.f, Dir * Sp, FVector(16.f, 7.f, 7.f), (Len - 10.f) / Sp, Gunfire, 45.f, AlignVel);                                       // la fiamma dietro
			const int32 N = FMath::Clamp(FMath::RoundToInt(Len / 90.f), 3, 40);
			for (int32 i = 0; i < N; ++i)
			{
				const float T = (float)i / N;
				if (T * Len < 250.f) { continue; }
				Puff(FX, From + D * T + FMath::VRand() * 6.f, FMath::VRand() * 20.f + FVector(0, 0, 15.f), 5.f + T * 5.f, 1.2f + FMath::FRand() * 1.f, FLinearColor(0.6f, 0.58f, 0.55f), 0.35f);
			}
			break;
		}
		case Grenade:
			Lob(FX, From, To, 2600.f, FVector(7.f, 5.f, 5.f), FLinearColor(0.12f, 0.13f, 0.1f), 0.f, false);
			Lob(FX, From, To, 2600.f, FVector(2.f), Ember, 40.f, true);   // la miccia
			break;
		case Egg:
			Lob(FX, From, To, 2400.f, FVector(12.f, 9.f, 9.f), FLinearColor(0.55f, 0.7f, 0.3f), 6.f, true);
			Lob(FX, From, To + FMath::VRand() * 30.f, 2300.f, FVector(3.f), AcidG, 10.f, true);
			break;
		case Bolt:
		{
			const float Sp = 9000.f;
			Dot(FX, From + Dir * 40.f, Dir * Sp, FVector(55.f, 1.8f, 1.8f), (Len - 40.f) / Sp, FLinearColor(0.2f, 0.12f, 0.06f), 0.f, AlignVel, 0.f, 0.f, false);
			break;
		}
		case Antimatter:
		{
			FX->Beam(From, To, Violet * 0.25f, 10.f, 0.45f);
			FX->Beam(From, To, FLinearColor(0.2f, 0.f, 0.35f), 4.f, 0.6f);
			FX->Beam(From, To, FLinearColor(1.f, 0.85f, 1.f) * 0.2f, 1.f, 0.15f);
			// la materia attorno viene risucchiata dentro il raggio
			const int32 N = FMath::Clamp(FMath::RoundToInt(Len / 70.f), 8, 50);
			for (int32 i = 0; i < N; ++i)
			{
				const FVector R = FMath::VRand() * FMath::FRandRange(30.f, 60.f);
				Dot(FX, From + D * FMath::FRand() + R, -R / 0.4f, FVector(FMath::FRandRange(2.f, 4.f)), 0.4f, Violet, 45.f, Shrink);
			}
			break;
		}
		}
	}

	void Impact(AEyeTerraFX* FX, uint8 Kind, const FVector& At, const FVector& Back, const FLinearColor& Tint, int32 Pellet, int32 Pellets)
	{
		if (!FX) { return; }
		const bool bFirst = Pellet == 0;
		switch (Kind)
		{
		case Bullet:
		default:
			if (Pellet % 3 == 0) { FX->Sparks(At, Back, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
			break;
		case Silenced: case Dart:
			FX->Sparks(At, Back, 2, FLinearColor(1.f, 0.8f, 0.5f), 500.f);
			break;
		case Pulse:
			FX->Sparks(At, Back, 6, Tint, 800.f);
			Dot(FX, At + Back * 3.f, FVector::ZeroVector, FVector(9.f), 0.1f, Tint, 50.f, Shrink);
			break;
		case Laser:
			Dot(FX, At + Back * 2.f, FVector::ZeroVector, FVector(7.f), 0.08f, Tint, 60.f, Shrink);
			if (FMath::FRand() < 0.3f) { FX->Smoke(At + Back * 5.f, 1, 4.f, FLinearColor(0.2f, 0.19f, 0.18f), 0.8f, 60.f); }   // brucia
			break;
		case Rail:
			FX->Flash(At + Back * 20.f, Tint, 14.f, 1200.f, 0.2f);
			FX->LightShards(At, 10, Tint, 500.f);
			FX->Smoke(At + Back * 10.f, 3, 10.f, FLinearColor(0.22f, 0.21f, 0.2f), 1.5f, 50.f);
			break;
		case Plasma:
			Dot(FX, At + Back * 6.f, FVector::ZeroVector, FVector(Pellets > 1 ? 18.f : 34.f), 0.18f, Tint, 50.f, Grow | Fade);
			FX->LightShards(At, Pellets > 1 ? 3 : 8, Tint, 450.f);
			if (bFirst) { FX->Flash(At + Back * 20.f, Tint, 12.f, 1000.f, 0.15f); }
			break;
		case Lightning:
			// la scarica si sparpaglia dove colpisce
			for (int32 i = 0; i < 4; ++i) { Zap(FX, At, At + (Back * 0.5f + FMath::VRand()).GetSafeNormal() * FMath::FRandRange(40.f, 110.f), Tint * 0.12f, 1.6f, 0.12f, false); }
			FX->Sparks(At, Back, 8, FLinearColor(0.7f, 0.85f, 1.f), 1000.f);
			if (bFirst) { FX->Flash(At + Back * 20.f, Tint, 14.f, 1100.f, 0.12f); }
			break;
		case Fire:
			if (Pellet % 2 == 0)
			{
				for (int32 i = 0; i < 4; ++i) { Dot(FX, At + Back * 6.f + FMath::VRand() * 10.f, FVector(0, 0, FMath::FRandRange(80.f, 220.f)) + FMath::VRand() * 50.f, FVector(FMath::FRandRange(5.f, 10.f)), FMath::FRandRange(0.3f, 0.7f), FMath::FRand() < 0.5f ? Ember : FlameY, 30.f, Grow | Fade, -120.f, 1.f); }
				FX->Sparks(At, Back + FVector(0, 0, 0.6f), 4, Ember, 450.f);
			}
			if (bFirst) { FX->Smoke(At + Back * 10.f, 2, 10.f, FLinearColor(0.1f, 0.09f, 0.08f), 2.f, 90.f); }
			break;
		case Acid:
			// frigge: bollicine che salgono e un fumo verde
			for (int32 i = 0; i < 6; ++i) { Dot(FX, At + Back * 3.f + FMath::VRand() * 12.f, FVector(0, 0, FMath::FRandRange(30.f, 90.f)), FVector(FMath::FRandRange(1.5f, 3.5f)), FMath::FRandRange(0.4f, 1.f), AcidG, 18.f, Shrink); }
			for (int32 i = 0; i < 4; ++i) { Dot(FX, At + Back * 3.f, (Back + FMath::VRand() * 0.7f) * FMath::FRandRange(150.f, 350.f), FVector(2.f), 0.6f, AcidG, 12.f, Shrink, 980.f); }
			Puff(FX, At + Back * 8.f, FVector(0, 0, 40.f), 10.f, 1.6f, SporeG, 0.35f);
			break;
		case Thorn:
			for (int32 i = 0; i < 3; ++i) { Dot(FX, At + Back * 3.f, (Back + FMath::VRand() * 0.6f) * FMath::FRandRange(120.f, 300.f), FVector(1.8f), 0.5f, AcidG, 10.f, Shrink, 980.f); }
			break;
		case Swarm:
			// le larve restano li' a ronzare un po'
			if (Pellet % 2 == 0) { Dot(FX, At + Back * 15.f + FMath::VRand() * 20.f, FMath::VRand() * 160.f, FVector(4.f, 2.f, 2.f), FMath::FRandRange(0.8f, 1.6f), Larva, 4.f, Flutter); }
			break;
		case Spore:
			if (Pellet % 2 == 0) { Puff(FX, At + Back * 15.f + FMath::VRand() * 15.f, FMath::VRand() * 30.f + FVector(0, 0, 15.f), 16.f, 2.5f, SporeG, 0.4f); }
			if (bFirst) { for (int32 i = 0; i < 6; ++i) { Dot(FX, At + Back * 15.f + FMath::VRand() * 30.f, FMath::VRand() * 40.f, FVector(2.f), 2.f, AcidG, 14.f, Flutter); } }
			break;
		case Ion:
			FX->Flash(At + Back * 30.f, Tint, 20.f, 1800.f, 0.25f);
			Ring(FX, At + Back * 10.f, Back, 10.f, 18, FVector::ZeroVector, 700.f, 5.f, 0.35f, Tint, 50.f);
			FX->LightShards(At, 12, Tint, 600.f);
			break;
		case Halo:
			Ring(FX, At + Back * 8.f, Back, 20.f, 20, FVector::ZeroVector, 450.f, 5.f, 0.35f, Tint, 50.f);
			if (bFirst) { FX->Flash(At + Back * 20.f, Tint, 12.f, 1000.f, 0.15f); }
			break;
		case Rocket: case Grenade:
			break;   // l'esplosione la fa gia' Detonate
		case Egg:
			for (int32 i = 0; i < 10; ++i) { Dot(FX, At + Back * 5.f, (Back + FMath::VRand() * 0.8f) * FMath::FRandRange(250.f, 600.f), FVector(FMath::FRandRange(2.f, 5.f)), 0.9f, AcidG, 14.f, Shrink, 980.f); }
			Puff(FX, At + Back * 20.f, FVector(0, 0, 30.f), 30.f, 2.5f, SporeG, 0.4f);
			break;
		case Bolt:
			FX->Debris(At + Back * 3.f, FLinearColor(0.3f, 0.25f, 0.2f), 3, Back * 100.f, 150.f, 1.5f);
			break;
		case Antimatter:
		{
			// IMPLOSIONE: tutto viene risucchiato nel punto, poi un lampo viola
			for (int32 i = 0; i < 22; ++i)
			{
				const FVector R = FMath::VRand() * FMath::FRandRange(90.f, 180.f);
				Dot(FX, At + R, -R / 0.35f, FVector(FMath::FRandRange(3.f, 7.f)), 0.35f, Violet, 50.f, Shrink);
			}
			Dot(FX, At + Back * 8.f, FVector::ZeroVector, FVector(40.f), 0.4f, FLinearColor(0.3f, 0.f, 0.5f), 40.f, Grow | Fade);
			FX->Flash(At + Back * 30.f, Violet, 22.f, 1800.f, 0.35f);
			Ring(FX, At + Back * 10.f, Back, 15.f, 20, FVector::ZeroVector, 900.f, 4.f, 0.4f, Violet, 45.f);
			break;
		}
		}
	}
}
