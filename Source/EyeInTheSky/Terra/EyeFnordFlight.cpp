// EYE IN THE SKY - (Claude di Simo) IL VOLO DEI FNORD (scelto da Simo: sciame E seta).
//   LA VELA: tieni SPAZIO in aria e fra le zampe si apre un telo di seta: si plana lontano.
//   LO SCIAME: due colpi di SPAZIO. Il corpo si scioglie in centinaia di insetti: si vola dove si guarda, si passa dai buchi di un
//   blocco, i proiettili fanno poco; esplosioni e fuoco invece lo disperdono. Non si spara: si attraversano i nemici mordendoli.
//   Due colpi di SPAZIO (o la fine del fiato) e ci si ricompone, se c'e' posto. Il fiato torna a terra.
//   Agli altri arriva con Pose.Move: 7 = vela, 8 = sciame.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSwarmBody.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Camera/CameraComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	constexpr int32 NumBugs = 260;
	constexpr float SwarmBreath = 9.f, SwarmSpeed = 1700.f;
	const FLinearColor SailSilk(0.9f, 0.95f, 0.86f);
}

// ----------------------------------------------------------------------
// Gli insetti
// ----------------------------------------------------------------------
UEyeSwarmBody* UEyeSwarmBody::Make(AActor* Owner)
{
	if (!Owner || !Owner->GetRootComponent()) { return nullptr; }
	UEyeSwarmBody* S = NewObject<UEyeSwarmBody>(Owner);
	S->SetupAttachment(Owner->GetRootComponent());
	S->SetUsingAbsoluteLocation(true);
	S->SetUsingAbsoluteRotation(true);
	S->SetUsingAbsoluteScale(true);
	EyeAssets::PutShape(S, TEXT("Sphere"));
	S->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	S->SetCastShadow(false);
	S->SetCustomPrimitiveDataVector4(0, FVector4(0.03f, 0.09f, 0.025f, 0.12f));
	S->SetCustomPrimitiveDataFloat(4, 0.25f);
	S->SetCustomPrimitiveDataFloat(5, 0.1f);
	S->RegisterComponent();
	Owner->AddInstanceComponent(S);
	FRandomStream R(23);
	for (int32 k = 0; k < NumBugs; ++k)
	{
		FBug B;
		// la forma di partenza: il corpo in piedi (alto 1,7 m)
		B.Home = R.GetUnitVector() * FMath::Pow(R.FRand(), 0.4f);
		B.Spin = R.GetUnitVector();
		B.Pos = FVector::ZeroVector;
		B.Phase = R.FRandRange(0.f, 50.f);
		B.Size = R.FRandRange(0.7f, 1.35f);
		S->Bugs.Add(B);
		S->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.0001f)));
	}
	return S;
}

void UEyeSwarmBody::Fly(const FVector& Center, const FVector& Vel, float Open, bool bOwn, float Dt)
{
	Age += Dt;
	const bool bOn = Open > 0.02f;
	if (IsVisible() != bOn) { SetVisibility(bOn); }
	if (!bOn) { bPlaced = false; return; }
	SetWorldLocation(Center);
	const float Sp = Vel.Size();
	const FVector Dir = Sp > 50.f ? Vel / Sp : FVector::ForwardVector;
	TArray<FTransform> Out;
	Out.Reserve(Bugs.Num());
	for (FBug& B : Bugs)
	{
		// ognuno gira sulla sua orbita, con un tremito suo; in corsa lo sciame si allunga all'indietro
		const float T = Age * (1.7f + 0.5f * B.Size) + B.Phase;
		const FVector Orb = FQuat(B.Spin, T).RotateVector(B.Home);
		FVector Want(Orb.X * FMath::Lerp(26.f, 95.f, Open), Orb.Y * FMath::Lerp(26.f, 95.f, Open), Orb.Z * FMath::Lerp(85.f, 70.f, Open));
		Want += FVector(FMath::Sin(T * 5.1f), FMath::Sin(T * 6.3f + 1.f), FMath::Sin(T * 7.7f + 2.f)) * 7.f;
		Want -= Dir * FMath::Min(Sp * 0.09f, 190.f) * FMath::Frac(B.Phase);
		if (bOwn)   // da dentro: mai addosso agli occhi, un tunnel libero davanti
		{
			const float Along = FVector::DotProduct(Want, Dir);
			const FVector Side = Want - Dir * Along;
			Want = Dir * (Along + 90.f) + Side.GetSafeNormal() * FMath::Max(Side.Size(), 62.f);
		}
		const FVector Was = B.Pos;
		B.Pos = bPlaced ? FMath::VInterpTo(B.Pos, Want, Dt, 9.f) : Want;
		const FVector Go = (B.Pos - Was) + Dir * Sp * Dt * 0.6f + FVector(0.f, 0.f, 0.001f);
		const float Flap = 0.75f + 0.45f * FMath::Abs(FMath::Sin(T * 21.f));   // le ali: il corpo si allarga e si stringe
		const float K = 0.034f * B.Size * FMath::Clamp(Open * 3.f, 0.f, 1.f) * (bOwn ? 0.62f : 1.f);
		Out.Emplace(Go.Rotation().Quaternion(), B.Pos, FVector(K * 2.1f, K * 1.5f * Flap, K * 0.7f));
	}
	bPlaced = true;
	BatchUpdateInstancesTransforms(0, Out, false, true, true);
}

// ----------------------------------------------------------------------
// Il giocatore
// ----------------------------------------------------------------------
void AEyeSurvivor::SilkSail(const FVector& Feet, const FQuat& Q, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	// il telo: cinque archi da sinistra a destra, legati alle zampe; davanti e' piu' alto e prende aria
	const float Life = FMath::Max(Dt, 0.01f) * 1.6f, Puff = 1.f + 0.05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f);
	FVector Prev[7];
	for (int32 r = 0; r < 5; ++r)
	{
		const float V = r / 4.f;
		FVector Row[7];
		for (int32 c = 0; c < 7; ++c)
		{
			const float X = c / 3.f - 1.f;
			Row[c] = Feet + Q.RotateVector(FVector(70.f - 170.f * V, X * 165.f, 212.f + 62.f * Puff * (1.f - X * X) + 24.f * FMath::Sin(V * PI)));
			if (c > 0) { FX->Beam(Row[c - 1], Row[c], SailSilk, r == 0 || r == 4 ? 2.6f : 1.f, Life); }
			if (r > 0) { FX->Beam(Prev[c], Row[c], SailSilk, c == 0 || c == 6 ? 2.6f : 0.9f, Life); }
		}
		if (r == 0 || r == 4)
		{
			for (const int32 c : { 0, 6 }) { FX->Beam(Feet + Q.RotateVector(FVector(8.f, c ? 24.f : -24.f, 125.f)), Row[c], SailSilk, 1.4f, Life); }
		}
		for (int32 c = 0; c < 7; ++c) { Prev[c] = Row[c]; }
	}
}

void AEyeSurvivor::EndSwarm(const TCHAR* Why)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Feet = GetActorLocation();
	// ci si ricompone solo dove il corpo ci sta: in piedi, o almeno accovacciati
	if (W && W->BoxBlocked(Feet, FVector(28.f, 28.f, 176.f)))
	{
		if (W->BoxBlocked(Feet, FVector(28.f, 28.f, 116.f)))
		{
			if (Why && FMath::Fmod(Time, 1.f) < 0.05f) { ShowMessage(TEXT("QUI NON C'E' POSTO PER IL CORPO"), 1.f); }
			return;
		}
		bCrouched = true;
	}
	bSwarm = false;
	GrappleSafe = Time + 2.5f;   // si atterra morbidi
	Vel = SwarmVel.GetClampedToMaxSize(900.f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("land"), Feet, 0.7f, 1.4f, 2500.f); }
	UE_LOG(LogTemp, Display, TEXT("EyeSciame: ricomposto (%s), fiato %.2f"), Why ? Why : TEXT("-"), SwarmFuel);
}

void AEyeSurvivor::UpdateFnordFlight(float Dt, bool bGround, bool bCan)
{
	if (Faction != 2 || !bCan)
	{
		if (bSwarm) { bSwarm = false; }
		bSail = false;
		return;
	}
	const FVector Feet = GetActorLocation();
	UEyeSfx* S = UEyeSfx::Get(this);
	bool bToggle = false;
	if (In.bJumpPressed)
	{
		bToggle = Time - LastJumpTap < 0.32f;
		LastJumpTap = bToggle ? -10.f : Time;
	}
	if (bSwarm)
	{
		SwarmFuel = FMath::Max(0.f, SwarmFuel - Dt / SwarmBreath);
		if (bToggle || SwarmFuel <= 0.f) { EndSwarm(bToggle ? TEXT("scelto") : TEXT("fiato finito")); }
	}
	else
	{
		if (bGround) { SwarmFuel = FMath::Min(1.f, SwarmFuel + Dt / 5.f); }
		if (bToggle)
		{
			if (SwarmFuel > 0.2f)
			{
				if (bGrapple) { DropWeb(false); }
				bSwarm = true;
				SwarmVel = Vel * 0.5f + FVector(0.f, 0.f, 300.f);
				SwarmBite = 0.f;
				if (S) { S->Play(TEXT("eye_whisper"), Feet, 0.8f, 2.2f, 3000.f); }
				UE_LOG(LogTemp, Display, TEXT("EyeSciame: il corpo si scioglie"));
			}
			else { ShowMessage(TEXT("LO SCIAME E' STANCO: TOCCA TERRA"), 1.2f); }
		}
	}
	if (bSwarm)
	{
		FactionMove = 8;
		bSail = false;
		const FRotator View = Camera->GetComponentRotation();
		FVector Wish = View.Vector() * In.Move.X + FRotationMatrix(View).GetUnitAxis(EAxis::Y) * In.Move.Y;
		Wish.Z += (In.bJump ? 0.8f : 0.f) - (In.bCrouch ? 0.8f : 0.f);
		SwarmVel = FMath::VInterpTo(SwarmVel, Wish.GetClampedToMaxSize(1.f) * SwarmSpeed * (In.bSprint ? 1.35f : 1.f), Dt, 4.5f);
		// un muro ha fermato la corsa: non si accumula spinta contro
		if (Vel.Size() < 40.f && SwarmVel.Size() > 700.f) { SwarmVel *= 0.8f; }
		Vel = SwarmVel;
		// i morsi: chi sta dentro la nuvola
		SwarmBite -= Dt;
		if (SwarmBite <= 0.f)
		{
			SwarmBite = 0.25f;
			const FVector C = Feet + FVector(0.f, 0.f, 45.f);
			bool bHit = false;
			EyeImpact::FScope Sting(EyeImpact::Claw, 0.25f, SwarmVel.GetSafeNormal());
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (FVector::Dist(It->GetActorLocation() + FVector(0.f, 0.f, 90.f), C) > 210.f) { continue; }
				FPointDamageEvent Ev;
				Ev.Damage = 16.f;
				Ev.ShotDirection = SwarmVel.GetSafeNormal();
				Ev.HitInfo.ImpactPoint = It->GetActorLocation() + FVector(0.f, 0.f, 110.f);
				It->TakeDamage(Ev.Damage, Ev, GetController(), this);
				bHit = true;
			}
			AEyeHorde::Blast(this, C, 210.f, 16.f, this);
			if (bHit) { MarkHit(false); }
		}
		return;
	}
	// LA VELA DI SETA
	bSail = !bGround && In.bJump && !bGrapple && FactionMove == 0 && CoyoteTime <= 0.f && Vel.Z < -90.f;
	if (bSail)
	{
		FactionMove = 7;
		Vel.Z = FMath::FInterpTo(Vel.Z, -190.f, Dt, 6.f);
		FVector H(Vel.X, Vel.Y, 0.f);
		H = FMath::VInterpTo(H, FRotator(0.f, Yaw, 0.f).Vector() * FMath::Max(H.Size(), 1050.f), Dt, 1.6f);
		Vel.X = H.X;
		Vel.Y = H.Y;
	}
}

void AEyeSurvivor::DrawFnordFlight(float Dt, bool bIsSwarm, bool bIsSail, const FVector& Feet, const FQuat& Q, const FVector& Speed, bool bOwn)
{
	SwarmOpen = FMath::FInterpTo(SwarmOpen, bIsSwarm ? 1.f : 0.f, Dt, bIsSwarm ? 7.f : 10.f);
	if (!SwarmBody && bIsSwarm) { SwarmBody = UEyeSwarmBody::Make(this); }
	if (SwarmBody) { SwarmBody->Fly(bOwn && Camera ? Camera->GetComponentLocation() : Feet + FVector(0.f, 0.f, 90.f), Speed, SwarmOpen, bOwn, Dt); }
	if (bIsSail) { SilkSail(Feet, Q, Dt); }
}

// PROVA -EyeVoloFnord: vela e sciame, foto e registro (la fazione la mette -EyeFaction=2)
void AEyeSurvivor::FnordFlightTest(float Dt)
{
	static float T = 0.f;
	static int32 St = 0;
	static FVector From = FVector::ZeroVector;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!bWorldReady || !W) { return; }
	T += Dt;
	bScripted = bGodMode = true;
	In = FEyeSurvivorInput();
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	auto Up = [&]() { return GetActorLocation().Z - W->GroundNear(GetActorLocation(), 10.f); };
	switch (St)
	{
	case 0: if (T > 12.f) { Teleport(GetActorLocation() + FVector(0.f, 0.f, 3500.f)); From = GetActorLocation(); SetView(GetActorRotation().Yaw, -12.f); T = 0.f; St = 1; } break;
	case 1: In.bJump = true; In.Move.X = 1.f; if (T > 2.5f) { Shot(TEXT("Volo_1_vela")); UE_LOG(LogTemp, Display, TEXT("EyeVoloFnord: vela %d, mossa %d, scende a %.0f, avanti %.0f, fatti %.0f cm"), bSail ? 1 : 0, FactionMove, Vel.Z, Vel.Size2D(), FVector::Dist2D(From, GetActorLocation())); bThirdPerson = true; T = 0.f; St = 2; } break;
	case 2: In.bJump = true; In.Move.X = 1.f; if (T > 1.2f) { Shot(TEXT("Volo_2_vela_dietro")); T = 0.f; St = 3; } break;
	case 3: if (T > 0.4f) { LastJumpTap = Time - 0.1f; In.bJump = In.bJumpPressed = true; T = 0.f; St = 4; } break;
	case 4: In.Move.X = 1.f; if (T > 1.5f) { Shot(TEXT("Volo_3_sciame_dietro")); UE_LOG(LogTemp, Display, TEXT("EyeVoloFnord: sciame %d, mossa %d, velocita' %.0f, fiato %.2f"), bSwarm ? 1 : 0, FactionMove, Vel.Size(), SwarmFuel); bThirdPerson = false; T = 0.f; St = 5; } break;
	case 5: In.Move.X = 1.f; if (T > 1.f) { Shot(TEXT("Volo_4_sciame_dentro")); T = 0.f; St = 6; } break;
	case 6: if (T > 0.4f)
		{
			const float H0 = Health; bGodMode = false;
			FPointDamageEvent P; P.Damage = 40.f; TakeDamage(40.f, P, nullptr, this);
			UE_LOG(LogTemp, Display, TEXT("EyeVoloFnord: proiettile da 40 -> %.1f, ancora sciame %d"), H0 - Health, bSwarm ? 1 : 0);
			FRadialDamageEvent B; TakeDamage(40.f, B, nullptr, this);
			UE_LOG(LogTemp, Display, TEXT("EyeVoloFnord: esplosione da 40 -> %.1f, sciame %d (deve essere 0), a %.0f cm da terra"), H0 - Health, bSwarm ? 1 : 0, Up());
			bGodMode = true; T = 0.f; St = 7;
		} break;
	case 7: if (MoveState.bGround || T > 9.f) { UE_LOG(LogTemp, Display, TEXT("EyeVoloFnord: a terra %d, vita %.0f, corpo visibile %d"), MoveState.bGround ? 1 : 0, Health, ViewRoot && ViewRoot->IsVisible() ? 1 : 0); T = 0.f; St = 8; } break;
	case 8: if (T > 1.f) { Shot(TEXT("Volo_5_ricomposto")); T = 0.f; St = 9; } break;
	case 9: if (T > 1.f) { FPlatformMisc::RequestExit(false); St = 10; } break;
	default: break;
	}
}
