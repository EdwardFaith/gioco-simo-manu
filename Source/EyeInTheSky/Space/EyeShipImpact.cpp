// EYE IN THE SKY - (Claude di Manu) GLI URTI DELLE NAVI PIRATA (pirati, incrociatori, navi dei generali).
//
// Prima volavano attraverso tutto: evitavano solo gli incrociatori del cielo. Adesso lo scafo e' nello stesso mondo di tutti:
//  - la terra le ferma e le fa risalire; i palazzi si rompono dove lo scafo passa, e lo scafo si rompe contro i palazzi;
//  - soldati e mezzi sotto la chiglia restano schiacciati;
//  - con le altre navi, i giganti, le caserme e la nave-casa ci si urta, e si fanno danni tutti e due;
//  - la nave abbattuta cade davvero a terra e scoppia li' (prima passava sotto il suolo).
// In rete lo fa chi ospita: i blocchi rotti e le esplosioni passano gia' a tutti.
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeGiant.h"
#include "UnrealClient.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"

namespace
{
	constexpr float HVS = 50.f;   // un voxel

	/** Fuori dalla scatola B (dalla faccia piu' vicina): L e' il centro di una sfera di raggio R, tutto in voxel. */
	bool OutOfBox(const FBox& B, FVector& L, float R)
	{
		const FVector Q(FMath::Clamp(L.X, B.Min.X, B.Max.X), FMath::Clamp(L.Y, B.Min.Y, B.Max.Y), FMath::Clamp(L.Z, B.Min.Z, B.Max.Z));
		const FVector D = L - Q;
		const double Dist = D.Size();
		if (Dist >= R) { return false; }
		if (Dist > 0.001) { L = Q + D / Dist * R; return true; }
		const FVector Mid = B.GetCenter(), E = B.GetExtent(), O = L - Mid;
		const FVector In(E.X - FMath::Abs(O.X), E.Y - FMath::Abs(O.Y), E.Z - FMath::Abs(O.Z));
		if (In.Z <= In.X && In.Z <= In.Y) { L.Z = Mid.Z + (O.Z >= 0.0 ? 1.0 : -1.0) * (E.Z + R); }
		else if (In.Y <= In.X) { L.Y = Mid.Y + (O.Y >= 0.0 ? 1.0 : -1.0) * (E.Y + R); }
		else { L.X = Mid.X + (O.X >= 0.0 ? 1.0 : -1.0) * (E.X + R); }
		return true;
	}
}

bool AEyeSpacePirateShip::PushHullBox(FVector& Center, float Radius) const
{
	if (bCapital || bSinking || bDockedNow || bGrapple) { return false; }
	FVector L = ToShip(Center);
	if (!OutOfBox(FBox(FVector::ZeroVector, FVector(Len, Wid, DeckZ + 2.f)), L, Radius / HVS)) { return false; }
	Center = ToWorld(L);
	return true;
}

void AEyeSpacePirateShip::CrashDown(const FVector& At)
{
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		const FVector Mid = GetCenter();
		for (int32 s = -1; s <= 1; ++s)
		{
			FVector P(Mid.X + s * Len * HVS * 0.33f, Mid.Y, At.Z);
			if (!W->IsGeneratedAt(P)) { continue; }
			P.Z = FMath::Min(W->GroundZ(P), Mid.Z) + 60.f;
			W->Detonate(P, bCruiser ? 850.f : 600.f, 400.f, this);
		}
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(At + FVector(0.f, 0.f, 300.f), bCruiser ? 1800.f : 1100.f);
		FX->Smoke(At + FVector(0.f, 0.f, 400.f), 8, 900.f, FLinearColor(0.06f, 0.05f, 0.045f), 9.f, 260.f);
		FX->Debris(At + FVector(0.f, 0.f, 200.f), FLinearColor(0.2f, 0.12f, 0.06f), 60, FVector(0.f, 0.f, 600.f), 1800.f, 32.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), At, 1.f, 0.55f, 60000.f); }
	AEyeSurvivor::Shake(this, At, 1.8f, 15000.f);
	SinkTime = 1000.f;   // (Tick la toglie)
	++HitGround;
	UE_LOG(LogTemp, Display, TEXT("EyeUrto: nave abbattuta a terra in %s"), *At.ToCompactString());
}

void AEyeSpacePirateShip::HitWorld(float Dt, FVector& Delta)
{
	if (bCapital || bPuppet || bDockedNow || bGrapple || LandState != ELand::None || Dt <= 0.f) { return; }
	HitCool -= Dt;
	const FVector Mid = GetCenter() - FVector(0.f, 0.f, DeckZ * HVS * 0.5f);
	const float R = Wid * HVS * 0.5f, HalfL = FMath::Max(0.f, Len * HVS * 0.5f - R);

	// --- 1. le cose grandi: navi, giganti, caserme, incrociatori, nave-casa ---
	FVector Push = FVector::ZeroVector, At = Mid;
	AActor* Who = nullptr;
	bool bHome = false;
	if (!bSinking)
	{
		for (int32 s = -1; s <= 1; ++s)
		{
			const FVector From = Mid + FVector(s * HalfL, 0.f, 0.f) + Delta + Push;
			FVector C = From;
			if (EyeSolid::PushOut(this, C, R, nullptr, nullptr, &Who)) { Push += C - From; At = From - (C - From).GetSafeNormal() * R; }
		}
		FVector HC(0), HF(0), HR(0);
		if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this); Sp && Sp->GetHomeShip(HC, HF, HR))
		{
			// la nave-casa: una scatola di 60 x 20 x 20 m orientata come lei
			const FVector D = Mid + Delta + Push - HC, Up = FVector::CrossProduct(HF, HR).GetSafeNormal();
			FVector L = FVector(FVector::DotProduct(D, HF), FVector::DotProduct(D, HR), FVector::DotProduct(D, Up)) / HVS;
			const FVector L0 = L;
			const FVector E(30.f + (Len - Wid) * 0.5f, 12.f, 12.f);
			if (OutOfBox(FBox(-E, E), L, Wid * 0.5f))
			{
				const FVector M = (L - L0) * HVS;
				const FVector Wd = HF * M.X + HR * M.Y + Up * M.Z;
				Push += Wd;
				At = Mid + Delta - Wd.GetSafeNormal() * R;
				bHome = true;
			}
		}
	}
	if (!Push.IsNearlyZero(0.5f))
	{
		const FVector N = Push.GetSafeNormal();
		const float Into = -FVector::DotProduct(bHome ? Vel - HomeVel : Vel, N);
		Delta += Push.GetClampedToMaxSize(FMath::Max(8000.f, Vel.Size() * 1.5f) * Dt);
		if (Into > 0.f) { Vel += N * Into * 1.2f; }   // rimbalza appena
		if (Into > 700.f && HitCool <= 0.f)
		{
			HitCool = 0.9f;
			++HitShips;
			const float Dmg = FMath::Clamp(Into * 0.05f, 40.f, 160.f);
			BlastAll(this, At, 260.f, Dmg, nullptr);   // si rompono tutte e due
			if (Who && Who->IsA(AEyeGiant::StaticClass())) { Who->TakeDamage(Dmg * 4.f, FDamageEvent(), nullptr, this); }
			if (bHome) { if (AEyeTerraBase* HB = AEyeTerraBase::Get(this)) { HB->DamageShip(Into / 200.f, At, true); } }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(At, 260.f); FX->Sparks(At, N, 40, FLinearColor(1.f, 0.6f, 0.2f), 2200.f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 1.f, 0.6f, 20000.f); }
			AEyeSurvivor::Shake(this, At, 0.8f, 9000.f);
		}
	}

	// --- 2. la mappa: terra, palazzi, soldati (dieci volte al secondo, guardando un attimo avanti) ---
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || W->IsSuspended() || AEyeTerraSpace::SpaceAlpha(this) > 0.3f || !W->IsGeneratedAt(Mid)) { return; }
	ScanTimer -= Dt;
	if (ScanTimer > 0.f) { return; }
	ScanTimer = 0.1f;
	const FVector Ahead = Delta + Vel * 0.1f;
	const float Keel = ToWorld(FVector(0.f, 0.f, 0.f)).Z + Ahead.Z;
	float Top = -1.e9f, Nat = -1.e9f;
	FVector NatAt = Mid;
	for (int32 x = 0; x <= Len; x += 4) for (int32 y = 0; y <= Wid; y += 4)
	{
		const FVector Q = ToWorld(FVector(x, y, 0.f)) + Ahead;
		if (!W->IsGeneratedAt(Q)) { continue; }
		const float G = W->GroundZ(Q);
		Top = FMath::Max(Top, G);
		if (G < Keel - 300.f) { continue; }
		const FIntVector V = AEyeVoxelWorld::ToVoxel(Q);
		const float H = FMath::Max(W->GetGen().Sample(V.X, V.Y).Height, EyeTerra::WaterLevel) * HVS;
		// un cratere resta un cratere: conta il suolo che c'e' adesso, se e' piu' basso
		const float Now = FMath::Min(H, G);
		if (Now > Nat) { Nat = Now; NatAt = FVector(Q.X, Q.Y, Now); }
	}
	if (Top < Keel - 250.f) { return; }

	if (Nat > Keel - 50.f)
	{
		if (bSinking) { CrashDown(NatAt); return; }
		// la terra: si risale; contro un pendio ripido ci si ferma
		const float Lift = Nat + 50.f - Keel, Fast = Vel.Size();
		if (Lift > 600.f) { Vel.X *= -0.25f; Vel.Y *= -0.25f; }
		Vel.Z = FMath::Clamp(Lift * 4.f, 400.f, 3000.f);
		if (Fast > 900.f && HitCool <= 0.f)
		{
			HitCool = 0.9f;
			++HitGround;
			W->Detonate(NatAt, 300.f, 60.f, this);
			AEyeSurvivor::Shake(this, NatAt, 0.7f, 9000.f);
		}
	}

	// i palazzi (tutto quello che sporge dal suolo vero): si rompono dove passa lo scafo, e lo scafo si rompe
	if (Top > Keel)
	{
		TArray<EyeLanding::FColumn> Cols;
		int32 MinB = 0;
		BuildFootprint(Cols, MinB);
		// dove sara' lo scafo fra un attimo: i blocchi si rompono prima che ci entri
		const FIntVector Soon(FMath::RoundToInt(Ahead.X / HVS), FMath::RoundToInt(Ahead.Y / HVS), FMath::RoundToInt(Ahead.Z / HVS));
		for (EyeLanding::FColumn& Col : Cols) { Col.XY.X += Soon.X; Col.XY.Y += Soon.Y; Col.Bottom += Soon.Z; }
		const int32 Pad = Nat > -1.e8f ? FMath::FloorToInt(Nat / HVS) - 1 : 0;
		FVector Hit = FVector::ZeroVector;
		const int32 Over = DeckZ + 10;
		for (const EyeLanding::FColumn& Col : Cols)
		{
			for (int32 z = FMath::Max(Col.Bottom, Pad + 1); z <= Col.Bottom + Over; ++z)
			{
				if (W->IsSolid(FIntVector(Col.XY.X, Col.XY.Y, z))) { Hit = AEyeVoxelWorld::VoxelCenter(FIntVector(Col.XY.X, Col.XY.Y, z)); break; }
			}
			if (!Hit.IsZero()) { break; }
		}
		const int32 Gone = Hit.IsZero() ? 0 : EyeLanding::CrushSlab(this, Cols, 1, Over, Pad, Mid, 30);
		if (Gone > 0)
		{
			CrushedTotal += Gone;
			Vel *= bSinking ? 0.95f : 0.82f;
			if (HitCool <= 0.f)
			{
				HitCool = 0.6f;
				W->Detonate(Hit, 320.f, 60.f, this);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), Hit, 1.f, FMath::FRandRange(0.5f, 0.75f), 20000.f); }
				AEyeSurvivor::Shake(this, Hit, 0.7f, 9000.f);
			}
		}
	}

	// chi sta sotto la chiglia
	auto InBox = [this](const FVector& P)
	{
		const FVector S = ToShip(P);
		return S.X >= 0.f && S.X <= Len && S.Y >= 0.f && S.Y <= Wid && S.Z > -4.f && S.Z < 2.f;
	};
	EyeLanding::CrushPawns(this, Mid, Len * HVS * 0.6f, InBox);
	for (int32 s = -1; s <= 1; ++s) { AEyeHorde::Blast(this, ToWorld(FVector(Len * (0.5f + s * 0.33f), Wid * 0.5f, 0.f)), R, 400.f, this); }
}

// ----------------------------------------------------------------------
// LA PROVA (-EyeUrtoTest, circa 60 s): dentro la capitale, a mezz'altezza dei palazzi
// ----------------------------------------------------------------------
/** Quanti blocchi dello scafo stanno dentro qualcosa di pieno (0 = non attraversa niente). */
int32 AEyeSpacePirateShip::DebugInside() const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	int32 N = 0;
	for (const TPair<FIntVector, uint8>& C : Cells) { N += W && W->IsSolid(AEyeVoxelWorld::ToVoxel((FVector(C.Key) + FVector(0.5f)) * HVS + Offset)) ? 1 : 0; }
	return N;
}

void AEyeSpacePirateShip::ImpactTest(UObject* Ctx, float Dt, AEyeSurvivor* Me, const FVector& City)
{
	static float T = 0.f, T0 = 0.f, Say = 0.f;
	static int32 Step = 0, Worst = 0;
	static TWeakObjectPtr<AEyeSpacePirateShip> A, B;
	static FVector Tall = FVector::ZeroVector;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	T += Dt;
	if (!W || !Me || T < 8.f) { return; }
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Urto_%s"), N), true, false); };
	auto Look = [Me](const FVector& P) { const FRotator R = (P - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Make = [&](const FVector& At, int32 InDir, int32 F, const FVector& Station) -> AEyeSpacePirateShip*
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEyeSpacePirateShip* S = Ctx->GetWorld()->SpawnActor<AEyeSpacePirateShip>(AEyeSpacePirateShip::StaticClass(), FTransform(At), SP);
		S->Setup(InDir, 1, At, 77 + F, false);
		S->SetFaction(F, F == Me->GetFaction());
		if (!Station.IsZero()) { S->SetGeneral(999, Station, TEXT("PROVA"), false); }
		return S;
	};
	if (Step == 0) { Me->Teleport(City + FVector(0.f, 0.f, 300.f)); T0 = T; ++Step; return; }
	if (Step == 1 && T - T0 > 7.f)
	{
		// il palazzo piu' alto a meno di 150 m
		for (int32 x = -30; x <= 30; ++x) for (int32 y = -30; y <= 30; ++y)
		{
			FVector P = City + FVector(x * 500.f, y * 500.f, 0.f);
			if (!W->IsGeneratedAt(P)) { continue; }
			P.Z = W->GroundZ(P);
			if (P.Z > Tall.Z) { Tall = P; }
		}
		const FIntVector V = AEyeVoxelWorld::ToVoxel(Tall);
		const float Nat = W->GetGen().Sample(V.X, V.Y).Height * HVS, Z = Nat + (Tall.Z - Nat) * 0.7f;
		A = Make(FVector(Tall.X - 7000.f, Tall.Y, Z), 1, Me->GetFaction(), FVector(Tall.X + 9000.f, Tall.Y, Z));
		FVector Eye(Tall.X - 3500.f, Tall.Y - 6500.f, 0.f);
		Eye.Z = W->GroundZ(Eye) + 100.f;
		Me->Teleport(Eye);
		UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: palazzo alto %.0f m, la nave ci va contro"), (Tall.Z - Nat) / 100.f);
		T0 = T; ++Step; return;
	}
	Say += Dt;
	const bool bSay = Say > 1.f;
	if (bSay) { Say = 0.f; }
	if (Step == 2 && A.IsValid())
	{
		// un generale gira attorno al suo posto: qui il posto si sposta, cosi' tira dritto contro il palazzo e poi ci resta
		const float Turn = A->Time * 0.06f + A->GeneralId * 1.7f;
		A->GenStation = FVector(Tall.X + 4000.f, Tall.Y, A->GetCenter().Z) - FVector(FMath::Cos(Turn) * 5000.f, FMath::Sin(Turn) * 5000.f, 0.f);
		Look(A->GetCenter());
		const int32 In = A->DebugInside();
		Worst = FMath::Max(Worst, In);
		if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: palazzo %.0f s, blocchi rotti %d, scafo dentro i muri %d, vita %.0f%%, velocita' %.0f"), T - T0, A->CrushedTotal, In, A->GetHealth01() * 100.f, A->Vel.Size()); }
		static int32 Ph = 0;
		if (Ph == 0 && A->CrushedTotal > 0) { Shot(TEXT("1_tocca")); Ph = 1; }
		if (Ph == 1 && A->CrushedTotal > 400) { Shot(TEXT("2_sfonda")); Ph = 2; }
	}
	if (Step == 2 && T - T0 > 13.f)
	{
		Shot(TEXT("3_dopo"));
		UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: %s palazzo: rotti %d, al massimo %d blocchi dello scafo dentro i muri"), A.IsValid() && A->CrushedTotal > 0 && Worst < 60 ? TEXT("OK") : TEXT("SBAGLIATO"), A.IsValid() ? A->CrushedTotal : -1, Worst);
		if (A.IsValid()) { A->Destroy(); }
		const FVector Up = Me->GetActorLocation() + FVector(4000.f, 5000.f, 9000.f);
		A = Make(Up - FVector(5000.f, 0.f, 0.f), 1, 0, Up);
		B = Make(Up + FVector(5000.f, 0.f, 0.f), -1, 0, Up);
		A->Vel = FVector(2500.f, 0.f, 0.f);
		B->Vel = FVector(-2500.f, 0.f, 0.f);
		T0 = T; ++Step; Worst = 1000000; return;
	}
	if (Step == 3 && A.IsValid() && B.IsValid())
	{
		Look((A->GetCenter() + B->GetCenter()) * 0.5f);
		const FVector D = (A->GetCenter() - B->GetCenter()).GetAbs();
		const bool bIn = D.X < A->Len * HVS - 100.f && D.Y < A->Wid * HVS - 100.f && D.Z < A->DeckZ * HVS - 50.f;
		static int32 InFrames = 0;
		InFrames += bIn ? 1 : 0;
		static bool bShot = false;
		if (!bShot && A->HitShips + B->HitShips > 0) { bShot = true; Shot(TEXT("4_navi")); }
		if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: navi, distanza %.0f %.0f %.0f, urti %d, vita %.0f%% %.0f%%, una dentro l'altra %d fotogrammi"), D.X, D.Y, D.Z, A->HitShips + B->HitShips, A->GetHealth01() * 100.f, B->GetHealth01() * 100.f, InFrames); }
		if (T - T0 > 8.f) { UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: %s navi fra loro: urti %d, dentro %d fotogrammi"), A->HitShips + B->HitShips > 0 && InFrames < 5 ? TEXT("OK") : TEXT("SBAGLIATO"), A->HitShips + B->HitShips, InFrames); }
	}
	if (Step == 3 && T - T0 > 8.f)
	{
		if (B.IsValid()) { B->Destroy(); }
		if (A.IsValid()) { A->Destroy(); }
		// contro la terra: il suo posto di guardia e' sotto il suolo
		FVector G = Me->GetActorLocation() + FVector(3500.f, 4500.f, 0.f);
		G.Z = W->GroundZ(G);
		A = Make(G + FVector(0.f, 0.f, 5000.f), 1, 0, G - FVector(0.f, 0.f, 4000.f));
		T0 = T; ++Step; Worst = 0; return;
	}
	if (Step == 4 && A.IsValid())
	{
		Look(A->GetCenter());
		Worst = FMath::Max(Worst, A->DebugInside());
		if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: terra, chiglia a %.0f cm dal suolo, dentro %d, tocchi %d, vita %.0f%%"), A->ToWorld(FVector::ZeroVector).Z - W->GetGen().Sample(AEyeVoxelWorld::ToVoxel(A->GetCenter()).X, AEyeVoxelWorld::ToVoxel(A->GetCenter()).Y).Height * HVS, A->DebugInside(), A->HitGround, A->GetHealth01() * 100.f); }
		if (T - T0 > 7.f)
		{
			Shot(TEXT("5_terra"));
			UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: %s terra: al massimo %d blocchi dentro il suolo"), Worst < 250 ? TEXT("OK") : TEXT("SBAGLIATO"), Worst);
			A->Offset.Z += 4000.f;
			A->Sink(true);
			T0 = T; ++Step; return;
		}
	}
	if (Step == 5)
	{
		if (A.IsValid()) { Look(A->GetCenter()); }
		static bool bDown = false;
		if (!bDown && !A.IsValid()) { bDown = true; Shot(TEXT("6_schianto")); UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: %s la nave abbattuta e' finita a terra dopo %.1f s"), T - T0 < 8.5f ? TEXT("OK") : TEXT("SBAGLIATO"), T - T0); }
		if (T - T0 > 10.f) { Shot(TEXT("7_cratere")); ++Step; T0 = T; }
	}
	if (Step == 6 && T - T0 > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeUrtoTest: FINE")); FGenericPlatformMisc::RequestExit(false); ++Step; }
}
