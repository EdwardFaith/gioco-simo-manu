// EYE IN THE SKY - (Claude di Manu) I CANNONI DEGLI INCROCIATORI CHE TI COLPISCONO DAVVERO (stessa classe di EyeSkyWar.cpp).
//
// Prima le bordate andavano solo sull'incrociatore rivale e le torrette vedevano solo la navetta: con la nave-casa si girava
// attorno a un incrociatore nemico senza un graffio. Adesso ogni incrociatore nemico entro 1,6 km tira alla nave che guidi una
// BORDATA PESANTE: quattro granate che volano (si vedono arrivare) verso il punto dove SARAI se non cambi rotta. Vai dritto: ti
// prendono. Viri, freni o cambi quota: scoppiano a vuoto. Ogni computer lo fa per la nave di chi gioca li', come la contraerea.
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeSpacePirates.h"
#include "Net/EyeNet.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	constexpr float SalvoRange = 160000.f, SalvoSpeed = 26000.f, SalvoBurst = 1500.f;
	constexpr float HurtWing = 17.f, HurtHome = 20.f;
}

/** La nave che guida (o su cui viaggia) chi gioca qui. */
bool AEyeSkyWar::LocalShip(FVector& OutAt, AEyeWingShip*& OutWing, AEyeTerraBase*& OutHome) const
{
	OutWing = nullptr;
	OutHome = nullptr;
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me || Me->IsDead()) { return false; }
	OutWing = AEyeWingShip::PilotedBy(Me);
	if (OutWing) { OutAt = OutWing->GetPos(); return true; }
	AEyeTerraBase* HB = AEyeTerraBase::Get(this);
	FVector Off;
	if (!HB || !HB->IsFlying() || (HB->GetPilot() != Me && !HB->IsAboard(Me->GetActorLocation(), Off))) { return false; }
	OutHome = HB;
	OutAt = HB->GetShipCenter();
	return true;
}

void AEyeSkyWar::UpdateSalvos(float Dt)
{
	if (Dt <= 0.f) { return; }
	AEyeWingShip* Wing = nullptr;
	AEyeTerraBase* Home = nullptr;
	FVector At = FVector::ZeroVector;
	const bool bShip = LocalShip(At, Wing, Home);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	// la velocita' vera, misurata dallo spostamento (un salto o un cambio di nave non e' velocita')
	const void* Who = Wing ? (const void*)Wing : (const void*)Home;
	const FVector Now = (At - PreyAt) / Dt;
	if (!bShip || Who != PreyWho || Now.Size() > 90000.f) { PreyVel = FVector::ZeroVector; PreyJink = 0.f; }
	else
	{
		PreyJink = FMath::Max(PreyJink * FMath::Exp(-1.2f * Dt), float((Now - PreyVel).Size()));
		PreyVel = FMath::Lerp(PreyVel, Now, FMath::Clamp(Dt * 5.f, 0.f, 1.f));
	}
	PreyAt = At;
	PreyWho = Who;

	// gli scoppi
	for (int32 k = Salvos.Num() - 1; k >= 0; --k)
	{
		FSalvo& Sh = Salvos[k];
		Sh.T -= Dt;
		if (Sh.T > 0.f) { continue; }
		const FVector P = Sh.At;
		Salvos.RemoveAtSwap(k);
		if (FX)
		{
			FX->Fireball(P, 650.f);
			FX->Flash(P, FLinearColor(1.f, 0.6f, 0.25f), 30.f, 9000.f, 0.2f);
			FX->Smoke(P, 2, 900.f, FLinearColor(0.04f, 0.035f, 0.03f), 7.f, 40.f);
		}
		if (S) { S->Play(TEXT("explosion_near"), P, 1.f, FMath::FRandRange(0.7f, 0.9f), 40000.f); }
		if (!bShip) { continue; }
		const float D = FVector::Dist(P, At);
		if (D > SalvoBurst) { continue; }
		const float K = FMath::GetMappedRangeValueClamped(FVector2f(500.f, SalvoBurst), FVector2f(1.f, 0.35f), D);
		const FVector Skin = At + (P - At).GetClampedToMaxSize(500.f);
		++SalvoHits;
		if (Wing) { Wing->ApplyHit(HurtWing * K, Skin); }
		else if (Home) { Home->DamageShip(HurtHome * K, Skin); }
		AEyeSurvivor::Shake(this, At, 0.7f * K, 9000.f);
	}

	// chi spara
	if (SalvoWait.Num() != Capitals.Num()) { SalvoWait.Init(3.f, Capitals.Num()); }
	if (!bShip || !Me || Me->bScripted) { return; }
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		SalvoWait[i] -= Dt;
		if (SalvoWait[i] > 0.f || !C.Root || C.bSinking || C.Side == Me->GetFaction() || C.Guns.Num() == 0) { continue; }
		if (CommandCap == i || (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0)) { continue; }
		const FTransform Hull = C.Root->GetComponentTransform();
		if (FVector::Dist(Hull.GetLocation(), At) > SalvoRange) { continue; }
		if (Wing && (Wing->IsDeckBusy() || Wing->GetDeckCap() >= 0)) { continue; }   // sulla pista: ci pensa la guarnigione
		if (Home && Home->GetPadPhase() != 0) { continue; }
		SalvoWait[i] = FMath::FRandRange(4.5f, 6.5f);
		// le bocche piu' vicine a te
		TArray<FVector> Mouths;
		for (const FVector& G : C.Guns) { Mouths.Add(Hull.TransformPosition(G)); }
		Mouths.Sort([&At](const FVector& A, const FVector& B) { return FVector::DistSquared(A, At) < FVector::DistSquared(B, At); });
		const FLinearColor Col = C.Side == 0 ? FLinearColor(1.f, 0.28f, 0.05f) : (C.Side == 1 ? FLinearColor(1.f, 0.72f, 0.2f) : FLinearColor(0.2f, 1.f, 0.12f));
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector From = Mouths[k % FMath::Min(3, Mouths.Num())];
			FVector To = At;
			float T = 0.f;
			for (int32 it = 0; it < 3; ++it) { T = FVector::Dist(From, To) / SalvoSpeed; To = At + PreyVel * T; }
			To += FMath::VRand() * FMath::FRandRange(0.f, 650.f);
			T = FVector::Dist(From, To) / SalvoSpeed;
			Salvos.Add({ To, T });
			if (FX)
			{
				FX->Shell(From, To, Col, SalvoSpeed, 260.f);
				FX->Flash(From, Col, 40.f, 9000.f, 0.2f);
				FX->Smoke(From, 2, 900.f, FLinearColor(0.12f, 0.1f, 0.09f), 5.f, 120.f);
			}
		}
		++SalvosFired;
		if (S) { S->PlayFar(TEXT("naval_gun"), Mouths[0], 1.f, 0.6f, 300000.f); }
		if (Time - SalvoSaid > 6.f)
		{
			SalvoSaid = Time;
			Me->ShowMessage(FString::Printf(TEXT("BORDATA DA %s! VIRA!"), CapitalName(C.Side)), 1.8f, true);
		}
	}
}

// ---------------------------------------------------------------------------
// GLI ANGELI CADUTI (Manu: "quando cadono devono lasciare il buco e non sparire"): i caccia dei Fedeli. Quello che cade torna in
// battaglia da un hangar dopo qualche secondo, quindi a terra resta una COPIA dei suoi pezzi (quelli che aveva ancora), piantata nel cratere.
// ---------------------------------------------------------------------------
void AEyeSkyWar::LayWreck(const FEyeFighter& F)
{
	if (!F.Root || F.Craft.Parts.Num() == 0) { return; }
	FSkyWreck W;
	W.At = F.Pos;
	const FTransform Old = F.Root->GetComponentTransform();
	const FTransform New(FRotator(-34.f, F.Dir.Rotation().Yaw, FMath::FRandRange(12.f, 30.f)), F.Pos, Old.GetScale3D());
	for (const EyeRobot::FPart& P : F.Craft.Parts)
	{
		if (!P.C || P.bGone || P.bFalling || !P.C->GetStaticMesh()) { continue; }
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(RootComponent);
		C->SetUsingAbsoluteLocation(true);
		C->SetUsingAbsoluteRotation(true);
		C->SetUsingAbsoluteScale(true);
		C->SetStaticMesh(P.C->GetStaticMesh());
		for (int32 m = 0; m < P.C->GetNumMaterials(); ++m) { C->SetMaterial(m, P.C->GetMaterial(m)); }
		const TArray<float>& Data = P.C->GetCustomPrimitiveData().Data;
		for (int32 d = 0; d < Data.Num(); ++d) { C->SetCustomPrimitiveDataFloat(d, Data[d]); }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetBoundsScale(1.5f);
		C->SetWorldTransform(P.C->GetComponentTransform().GetRelativeTransform(Old) * New);
		C->RegisterComponent();
		AddInstanceComponent(C);
		if (W.Parts.Num() == 0) { W.Size = FMath::Clamp(float(P.C->GetStaticMesh()->GetBounds().SphereRadius * P.C->GetComponentScale().GetMax()), 400.f, 1200.f); }
		W.Parts.Add(C);
	}
	Wrecks.Add(MoveTemp(W));
}

void AEyeSkyWar::UpdateWrecks(float Dt)
{
	if (Wrecks.Num() == 0) { return; }
	AEyeVoxelWorld* World = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	for (int32 i = Wrecks.Num() - 1; i >= 0; --i)
	{
		FSkyWreck& W = Wrecks[i];
		W.T += Dt;
		// se ne tengono dieci, dieci minuti, e solo dalle tue parti
		if (Wrecks.Num() - i > 10 || W.T > 600.f || (Me && FVector::Dist2D(Me->GetActorLocation(), W.At) > 250000.f))
		{
			for (const TWeakObjectPtr<UStaticMeshComponent>& C : W.Parts) { if (C.IsValid()) { C->DestroyComponent(); } }
			Wrecks.RemoveAt(i);
			continue;
		}
		if (FX && W.T < 45.f && FMath::FRand() < Dt * 2.f) { FX->Smoke(W.At + FMath::VRand() * W.Size * 0.4f, 1, W.Size * 0.45f, FLinearColor(0.06f, 0.055f, 0.05f), 7.f, 160.f); }
		// il cratere, appena li' il mondo c'e' (subito se sei vicino, quando ci arrivi se e' caduto lontano); chi e' in rete lo riceve da chi ospita
		const bool bClient = EyeNet::IsClient(this);
		if (W.bDug || !World || World->IsSuspended() || !World->IsGeneratedAt(W.At) || (bClient && W.T < 1.5f)) { continue; }
		W.bDug = true;
		FVector Ground = W.At;
		Ground.Z = World->GroundZ(W.At);
		const float R = W.Size * 0.95f;
		if (!bClient) { World->Carve(Ground + FVector(0.f, 0.f, R * 0.4f), R, true, 60); }
		FIntVector V;
		FVector Hit, N;
		float D = 0.f;
		FVector Floor = Ground;
		if (World->Raycast(Ground + FVector(0.f, 0.f, 50.f), FVector(0.f, 0.f, -1.f), R * 1.5f, V, Hit, N, D)) { Floor = Hit; }
		const FVector Move = Floor + FVector(0.f, 0.f, W.Size * 0.3f) - W.At;
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : W.Parts) { if (C.IsValid()) { C->AddWorldOffset(Move); } }
		W.At += Move;
		UE_LOG(LogTemp, Display, TEXT("EyeAngeli: un angelo dei Fedeli e' a terra (%d pezzi, grande %.0f cm, buco di %.0f cm)"), W.Parts.Num(), W.Size, Ground.Z - Floor.Z);
	}
}

bool AEyeSkyWar::DebugDropAngel(const FVector& At)
{
	for (FEyeFighter& F : Fighters)
	{
		if (F.Side != 1 || F.bFalling || F.Respawn > 0.f || !F.Root) { continue; }
		F.Pos = At;
		F.bFalling = true;
		F.FallVel = FVector(500.f, 200.f, -2200.f);
		return true;
	}
	return false;
}
