// EYE IN THE SKY - (Claude di Simo) anelli, nidi e aureole dei viaggi: vedi EyeTripGate.h
#include "Terra/EyeTripGate.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFactionTrip.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
	TArray<TWeakObjectPtr<AEyeTripGate>> GGates;
	constexpr float TakeTime = 5.f, TakeNear = 520.f, RingR = 330.f;
}

AEyeTripGate::AEyeTripGate()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

UStaticMeshComponent* AEyeTripGate::Piece(const TCHAR* Mesh, const FVector& At, const FRotator& R, const FVector& InSize)
{
	UStaticMesh* SM = EyeAssets::CloseBody(Mesh);
	if (!SM) { return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(Base);
	C->SetStaticMesh(SM);
	C->SetRelativeLocationAndRotation(At, R);
	C->SetRelativeScale3D(InSize);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	return C;
}

AEyeTripGate* AEyeTripGate::Place(AEyeSurvivor* By, uint8 InKind, const FVector& Feet, float Yaw, bool bMine, const FVector& To, float Wide)
{
	if (!By || !By->GetWorld()) { return nullptr; }
	GGates.RemoveAllSwap([](const TWeakObjectPtr<AEyeTripGate>& W) { return !W.IsValid(); });
	for (const TWeakObjectPtr<AEyeTripGate>& W : GGates)
	{
		if (InKind == Halo && W->Kind == Halo && W->Side == By->GetFaction() && FVector::Dist(W->GetActorLocation(), Feet) < 1200.f) { return W.Get(); }   // e' gia' aperta
	}
	// una sola per giocatore: la vecchia si smonta
	const TArray<TWeakObjectPtr<AEyeTripGate>> Old = GGates;
	for (const TWeakObjectPtr<AEyeTripGate>& W : Old) { if (W.IsValid() && W->Owner2.Get() == By && W->Kind == InKind) { W->Break(); } }
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeTripGate* G = By->GetWorld()->SpawnActor<AEyeTripGate>(AEyeTripGate::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Feet), SP);
	if (!G) { return nullptr; }
	G->Kind = InKind; G->Side = FMath::Clamp((int32)By->GetFaction(), 0, 2); G->Owner2 = By; G->Goal = To; G->Size = Wide; G->bOwn = bMine;
	if (InKind == Ring)
	{
		// motori in cerchio, in piedi su due zoccoli
		for (int32 i = 0; i < 16; ++i)
		{
			const float A = 2.f * PI * i / 16.f;
			const FVector D(0.f, FMath::Cos(A), FMath::Sin(A));
			if (UStaticMeshComponent* C = G->Piece(TEXT("COS_R_Motore"), D * RingR + FVector(0.f, 0.f, RingR + 60.f), FRotationMatrix::MakeFromZ(-D).Rotator(), FVector(1.7f))) { G->Glow.Add(C); }
		}
		for (int32 s = -1; s <= 1; s += 2) { G->Piece(TEXT("AB_TorrettaBase"), FVector(0.f, s * 150.f, 100.f), FRotator::ZeroRotator, FVector(1.6f)); }
	}
	else if (InKind == Nest)
	{
		G->Piece(TEXT("AB_UovoRotto"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.7f));
		for (int32 i = 0; i < 5; ++i)
		{
			const float A = 2.f * PI * i / 5.f + 0.4f;
			if (UStaticMeshComponent* C = G->Piece(TEXT("AB_Uovo"), FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 190.f, FRotator(8.f, 72.f * i, 0.f), FVector(0.55f + 0.12f * (i % 3)))) { G->Glow.Add(C); }
			G->Piece(TEXT("QR_GuscioUovaD"), FVector(FMath::Cos(A + 0.6f), FMath::Sin(A + 0.6f), 0.f) * 240.f, FRotator(0.f, 72.f * i + 30.f, 0.f), FVector(1.8f));
		}
	}
	else if (UStaticMeshComponent* C = G->Piece(TEXT("EV_O_Aureola"), FVector(0.f, 0.f, 90.f + 160.f * Wide), FRotator::ZeroRotator, FVector(4.2f * Wide))) { G->Glow.Add(C); }
	if (InKind != Halo)
	{
		AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(By);
		const FVector R = FRotator(0.f, Yaw, 0.f).RotateVector(FVector::RightVector);
		for (int32 s = -1; s <= 1; s += 2)
		{
			for (int32 z = 0; z < 2; ++z)
			{
				const FIntVector V = AEyeVoxelWorld::ToVoxel(Feet + R * (s * (InKind == Ring ? 150.f : 30.f)) + FVector(0.f, 0.f, 25.f + 50.f * z));
				if (G->Cells.Contains(V)) { continue; }
				if (bMine) { if (!Vw || Vw->GetVoxel(V) != EyeTerra::Air) { continue; } Vw->SetVoxel(V, EyeTerra::HiddenHull); }   // dentro un muro o il terreno non serve
				G->Cells.Add(V);
			}
		}
	}
	GGates.Add(G);
	UE_LOG(LogTemp, Display, TEXT("EyePorta: tipo %d della fazione %d a %s, mia %d"), (int32)InKind, G->Side, *Feet.ToCompactString(), bMine ? 1 : 0);
	return G;
}

AEyeTripGate* AEyeTripGate::Near(const AEyeSurvivor* S, uint8 InKind, float Range)
{
	for (const TWeakObjectPtr<AEyeTripGate>& W : GGates)
	{
		AEyeTripGate* G = W.Get();
		if (G && G->Kind == InKind && G->Side == S->GetFaction() && FVector::Dist(G->GetActorLocation(), S->GetActorLocation()) < Range) { return G; }
	}
	return nullptr;
}

void AEyeTripGate::Heard(const AEyeSurvivor* By, const FEyeNetShot& Shot)
{
	if (Shot.Ends.Num() >= 2)
	{
		const FVector G = Shot.Ends[0], D = FVector(Shot.Ends[1]) - G;
		Place(const_cast<AEyeSurvivor*>(By), By->GetFaction() == 0 ? Ring : Nest, G, D.Rotation().Yaw, false);
		return;
	}
	for (const TWeakObjectPtr<AEyeTripGate>& W : GGates)
	{
		if (W.IsValid() && W->Kind == Ring && FVector::Dist(W->GetActorLocation(), Shot.Muzzle) < 150.f) { W->Side = FMath::Clamp((int32)By->GetFaction(), 0, 2); W->Paint(); }
	}
}

void AEyeTripGate::Paint()
{
	Hold = 0.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(GetActorLocation() + FVector(0.f, 0.f, 350.f), EyeConquest::SideColor(Side), 30.f, 2500.f, 0.6f); FX->LightShards(GetActorLocation() + FVector(0.f, 0.f, 350.f), 40, EyeConquest::SideColor(Side), 700.f); }
	UE_LOG(LogTemp, Display, TEXT("EyePorta: l'anello passa alla fazione %d"), Side);
}

void AEyeTripGate::Break()
{
	const FVector At = GetActorLocation() + FVector(0.f, 0.f, 150.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		if (Kind == Halo) { FX->LightShards(At, 40, FLinearColor(1.f, 0.82f, 0.35f), 500.f); }
		else if (Kind == Ring) { FX->Fireball(At, 260.f); FX->Debris(At, FLinearColor(0.15f, 0.08f, 0.05f), 60, FVector(0.f, 0.f, 300.f), 900.f, 26.f); }
		else { FX->Debris(At, FLinearColor(0.2f, 0.3f, 0.08f), 60, FVector(0.f, 0.f, 260.f), 700.f, 22.f); FX->Smoke(At, 6, 120.f, FLinearColor(0.2f, 0.35f, 0.08f), 2.f, 60.f); }
	}
	if (Kind != Halo) { if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("explosion_near"), At, 0.8f, 1.1f, 9000.f); } }
	if (AEyeVoxelWorld* Vw = bOwn ? AEyeVoxelWorld::Get(this) : nullptr) { for (const FIntVector& V : Cells) { if (Vw->GetVoxel(V) == EyeTerra::HiddenHull) { Vw->SetVoxel(V, EyeTerra::Air); } } }
	GGates.RemoveAllSwap([this](const TWeakObjectPtr<AEyeTripGate>& W) { return W.Get() == this || !W.IsValid(); });
	Destroy();
}

void AEyeTripGate::Tick(float Dt)
{
	Super::Tick(Dt);
	T += Dt;
	const FVector At = GetActorLocation();
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (Kind == Halo)
	{
		if (T > HaloTime) { Break(); return; }
		const float Up = 90.f + 160.f * Size;
		if (Glow.Num() && Glow[0]) { Glow[0]->SetRelativeRotation(FRotator(0.f, 0.f, T * 40.f)); Glow[0]->SetRelativeScale3D(FVector(4.2f * Size * FMath::SmoothStep(0.f, 0.8f, T))); }
		if (FX && FMath::FRand() < Dt * 20.f) { FX->LightShards(At + FVector(0.f, 0.f, Up), 3, FLinearColor(1.f, 0.85f, 0.4f), 260.f); }
		if (Me && Me->GetFaction() == Side && !Me->IsDead() && !FEyeTrip::Busy(Me) && T > 1.f)
		{
			const float D = FVector::Dist2D(Me->GetActorLocation(), At);
			if (D < 160.f + 60.f * Size && FEyeTrip::Join(Me, Goal)) { Me->ShowMessage(TEXT("SEI ENTRATO NELL'AUREOLA"), 2.f, true); }
			else if (D < 3000.f && Hold <= 0.f) { Hold = 1.f; Me->ShowMessage(TEXT("UN FEDELE HA APERTO L'AUREOLA: ENTRACI ANCHE TU"), 3.f, true); }
		}
		return;
	}
	AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(this);
	if (T > 3.f && Vw && Vw->IsGeneratedAt(At))
	{
		// la copia degli altri: contano solo i blocchi che chi l'ha portata ha messo davvero
		if (!bSeen) { bSeen = true; if (!bOwn) { Cells.RemoveAll([&](const FIntVector& V) { return Vw->GetVoxel(V) != EyeTerra::HiddenHull; }); } }
		for (const FIntVector& V : Cells) { if (Vw->GetVoxel(V) != EyeTerra::HiddenHull) { UE_LOG(LogTemp, Display, TEXT("EyePorta: tipo %d distrutta"), (int32)Kind); Break(); return; } }
	}
	if (!Me || FVector::Dist(Me->GetActorLocation(), At) > 6000.f) { return; }
	if (FX && FMath::FRand() < Dt * 9.f)
	{
		const float A = FMath::FRandRange(0.f, 2.f * PI);
		if (Kind == Ring) { FX->Sparks(At + GetActorQuat().RotateVector(FVector(0.f, FMath::Cos(A) * RingR, RingR + 60.f + FMath::Sin(A) * RingR)), FVector::UpVector, 3, EyeConquest::SideColor(Side), 260.f); }
		else { FX->Smoke(At + FVector(FMath::Cos(A), FMath::Sin(A), 0.6f) * 150.f, 1, 45.f, FLinearColor(0.2f, 0.4f, 0.08f, 0.4f), 1.6f, 40.f); }
	}
	// l'anello si prende restandoci accanto
	if (Kind == Ring && Me->GetFaction() != Side && !Me->IsDead() && FVector::Dist(Me->GetActorLocation(), At) < TakeNear)
	{
		if (Hold <= 0.f) { Me->ShowMessage(TEXT("RESTA QUI PER PRENDERE L'ANELLO, O SPARA AGLI ZOCCOLI"), 3.f, true); }
		Hold += Dt;
		if (Hold > TakeTime)
		{
			Side = FMath::Clamp((int32)Me->GetFaction(), 0, 2);
			Paint();
			TArray<FVector> E;
			E.Add(At);
			Me->SendShot(NetTake, At, E);
			Me->ShowMessage(TEXT("ANELLO PRESO: DA QUI SI RIPARTE SUBITO"), 3.f, true);
		}
	}
	else { Hold = 0.f; }
}
