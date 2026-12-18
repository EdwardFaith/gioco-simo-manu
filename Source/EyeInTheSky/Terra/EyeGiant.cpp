// EYE IN THE SKY - FASE E: il gigante a blocchi. Vedi EyeGiant.h.
#include "Terra/EyeGiant.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "ProceduralMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	constexpr float GiantBlock = 100.f;   // un blocco del gigante: un metro (due blocchi del mondo)

	AEyeSurvivor* LocalPlayer(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
}

AEyeGiant::AEyeGiant()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

bool AEyeGiant::IsEye(uint8 T)
{
	return T == EyeWhite || T == Iris || T == Pupil || T == IrisGold;
}

float AEyeGiant::GetHealth() const
{
	if (CellsStart <= 0 || bDead) { return 0.f; }
	const float Body = FMath::Clamp((float(CellsNow) / CellsStart - 0.5f) / 0.5f, 0.f, 1.f);
	const float Eyes = EyeStart > 0 ? FMath::Clamp((float(EyeNow) / EyeStart - 0.35f) / 0.65f, 0.f, 1.f) : 1.f;
	return FMath::Min(Body, Eyes);
}

void AEyeGiant::Fill(int32 Part, const FIntVector& A, const FIntVector& B, uint8 Type)
{
	for (int32 x = A.X; x <= B.X; ++x)
	for (int32 y = A.Y; y <= B.Y; ++y)
	for (int32 z = A.Z; z <= B.Z; ++z)
	{
		Parts[Part].Cells.Add(FIntVector(x, y, z), Type);
	}
}

void AEyeGiant::Build()
{
	// i perni (in cm dai piedi): anche, spalle, collo
	const FVector Pivots[NumParts] = {
		FVector(0, -350, 2200), FVector(0, 350, 2200),   // gambe
		FVector(0, 0, 2200),                              // busto
		FVector(0, 0, 4000),                              // testa
		FVector(0, -950, 3800), FVector(0, 950, 3800) };  // braccia
	for (int32 p = 0; p < NumParts; ++p)
	{
		USceneComponent* Pv = NewObject<USceneComponent>(this);
		Pv->SetupAttachment(Root);
		Pv->SetRelativeLocation(Pivots[p]);
		Pv->RegisterComponent();
		UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
		M->SetupAttachment(Pv);
		M->SetRelativeScale3D(FVector(GiantBlock / VoxelSize));
		M->bUseAsyncCooking = true;
		M->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		M->SetCollisionResponseToAllChannels(ECR_Ignore);
		M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);   // i proiettili lo colpiscono (AEyeSurvivor::Fire)
		M->RegisterComponent();
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { M->SetMaterial(0, W->GetVoxelMaterial()); }
		Parts[p].Pivot = Pv;
		Parts[p].Mesh = M;
	}
	// le gambe: pietra scura, le ginocchia d'osso, i piedi lunghi in avanti
	for (int32 p : { (int32)LegL, (int32)LegR })
	{
		Fill(p, FIntVector(-2, -2, -21), FIntVector(2, 2, -1), DarkRock);
		Fill(p, FIntVector(-2, -2, -12), FIntVector(2, 2, -11), Bone);
		Fill(p, FIntVector(-3, -3, -23), FIntVector(5, 3, -22), DarkRock);
	}
	// il busto: carne scura con le costole d'osso, il cuore e' un occhio d'oro nel petto
	Fill(Torso, FIntVector(-4, -7, 0), FIntVector(3, 6, 17), FleshDark);
	for (int32 z = 2; z <= 16; z += 3)
	{
		Fill(Torso, FIntVector(3, -7, z), FIntVector(3, 6, z), Bone);
		Fill(Torso, FIntVector(-4, -7, z), FIntVector(-4, 6, z), Bone);
	}
	Fill(Torso, FIntVector(-4, -8, 14), FIntVector(3, -8, 17), Bone);   // le spalle
	Fill(Torso, FIntVector(-4, 7, 14), FIntVector(3, 7, 17), Bone);
	Fill(Torso, FIntVector(2, -2, 8), FIntVector(3, 1, 12), IrisGold);
	Fill(Torso, FIntVector(2, -1, 9), FIntVector(3, 0, 11), Pupil);
	// la testa: osso, un occhio enorme davanti (bianco, iride, pupilla), due blocchi di spessore
	Fill(Head, FIntVector(-4, -4, 0), FIntVector(3, 3, 7), Bone);
	Fill(Head, FIntVector(2, -3, 1), FIntVector(3, 2, 6), EyeWhite);
	Fill(Head, FIntVector(2, -2, 2), FIntVector(3, 1, 5), Iris);
	Fill(Head, FIntVector(2, -1, 3), FIntVector(3, 0, 4), Pupil);
	Fill(Head, FIntVector(-1, -1, 8), FIntVector(0, 0, 9), Ember);   // la cresta accesa
	// le braccia: osso, i pugni di pietra
	for (int32 p : { (int32)ArmL, (int32)ArmR })
	{
		Fill(p, FIntVector(-2, -2, -16), FIntVector(1, 1, 0), Bone);
		Fill(p, FIntVector(-3, -3, -20), FIntVector(2, 2, -17), DarkRock);
	}
	CellsStart = CellsNow = 0;
	EyeStart = EyeNow = 0;
	for (const FPart& Pt : Parts)
	{
		for (const TPair<FIntVector, uint8>& C : Pt.Cells)
		{
			++CellsStart;
			if (IsEye(C.Value)) { ++EyeStart; }
		}
	}
	CellsNow = CellsStart;
	EyeNow = EyeStart;
}

void AEyeGiant::Rebuild(int32 Part)
{
	FPart& Pt = Parts[Part];
	Pt.bDirty = false;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Pt.Mesh || !W) { return; }
	if (Pt.Cells.Num() == 0)
	{
		Pt.Mesh->ClearAllMeshSections();
		return;
	}
	FIntVector Min(INT_MAX);
	for (const TPair<FIntVector, uint8>& C : Pt.Cells)
	{
		Min = FIntVector(FMath::Min(Min.X, C.Key.X), FMath::Min(Min.Y, C.Key.Y), FMath::Min(Min.Z, C.Key.Z));
	}
	W->BuildCellMesh(Pt.Cells, Min, Pt.Mesh);
	// la mesh dei blocchi non ha la collisione: la rifaccio uguale, con la collisione (per i proiettili)
	if (const FProcMeshSection* S = Pt.Mesh->GetProcMeshSection(0))
	{
		TArray<FVector> V; TArray<int32> T; TArray<FVector> N; TArray<FVector2D> UV; TArray<FColor> C;
		V.Reserve(S->ProcVertexBuffer.Num());
		for (const FProcMeshVertex& PV : S->ProcVertexBuffer)
		{
			V.Add(PV.Position); N.Add(PV.Normal); UV.Add(PV.UV0); C.Add(PV.Color);
		}
		T.Reserve(S->ProcIndexBuffer.Num());
		for (const uint32 I : S->ProcIndexBuffer) { T.Add((int32)I); }
		Pt.Mesh->CreateMeshSection(0, V, T, N, UV, C, TArray<FProcMeshTangent>(), true);
	}
	Pt.Mesh->SetRelativeLocation(FVector(Min) * GiantBlock);
}

int32 AEyeGiant::Blast(const FVector& WorldPos, float Radius)
{
	if (bDead) { return 0; }
	int32 Lost = 0;
	const float R = FMath::Max(Radius / GiantBlock, 0.9f);
	for (int32 p = 0; p < NumParts; ++p)
	{
		FPart& Pt = Parts[p];
		if (!Pt.Pivot || Pt.Cells.Num() == 0) { continue; }
		const FVector L = Pt.Pivot->GetComponentTransform().InverseTransformPosition(WorldPos) / GiantBlock;
		const FIntVector C(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
		const int32 Ri = FMath::CeilToInt(R) + 1;
		for (int32 x = -Ri; x <= Ri; ++x)
		for (int32 y = -Ri; y <= Ri; ++y)
		for (int32 z = -Ri; z <= Ri; ++z)
		{
			const FIntVector V = C + FIntVector(x, y, z);
			const uint8* T = Pt.Cells.Find(V);
			if (!T || FVector::Dist(FVector(V) + FVector(0.5f), L) > R + 0.5f) { continue; }
			if (IsEye(*T)) { --EyeNow; }
			Pt.Cells.Remove(V);
			--CellsNow;
			++Lost;
			Pt.bDirty = true;
		}
	}
	if (Lost > 0)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(WorldPos, FLinearColor(0.3f, 0.25f, 0.22f), FMath::Min(Lost * 2, 30), FVector::ZeroVector, 900.f, 45.f);
			FX->Sparks(WorldPos, FVector::UpVector, 10, FLinearColor(1.f, 0.6f, 0.3f), 900.f);
		}
	}
	return Lost;
}

float AEyeGiant::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || Damage <= 0.f) { return 0.f; }
	FVector At = GetActorLocation() + FVector(0, 0, 2500.f);
	if (Event.IsOfType(FPointDamageEvent::ClassID)) { At = static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint; }
	else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { At = static_cast<const FRadialDamageEvent&>(Event).Origin; }
	Blast(At, FMath::Clamp(60.f + Damage * 3.f, 70.f, 400.f));
	if (GetHealth() <= 0.f) { Collapse(DamageCauser); }
	return Damage;
}

void AEyeGiant::OnExplosion(const UObject* Ctx, const FVector& Center, float Radius)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It)
	{
		if (It->bDead || FVector::Dist(It->GetActorLocation(), Center) > Radius + 5000.f) { continue; }
		if (It->Blast(Center, Radius * 0.8f) > 0 && It->GetHealth() <= 0.f) { It->Collapse(LocalPlayer(Ctx)); }
	}
}

void AEyeGiant::Collapse(AActor* By)
{
	if (bDead) { return; }
	bDead = true;
	DeadTime = 0.f;
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: crollato (blocchi %d di %d, occhi %d di %d)"), CellsNow, CellsStart, EyeNow, EyeStart);
	AEyeSurvivor* P = Cast<AEyeSurvivor>(By);
	if (!P) { P = LocalPlayer(this); }
	if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 60000.f)
	{
		P->AddKill(1000, TEXT("GIGANTE ABBATTUTO"));
		P->GiveItem(EyeItems::Teeth, 80);
		P->GiveItem(EyeItems::Scrap, 20);
		P->ShowMessage(TEXT("IL GIGANTE CROLLA! +80 DENTI, +20 ROTTAMI"), 4.f, true);
		P->HitStop(0.25f);
		P->EyeNotice();
		AEyeSurvivor::DiaryAdd(TEXT("Diario.Giganti"));
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = 0; i < 5; ++i) { FX->Fireball(GetActorLocation() + FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 1000.f + i * 700.f), 500.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), GetActorLocation(), 1.f, 0.5f, 80000.f); }
}

void AEyeGiant::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	if (CellsStart == 0)
	{
		Build();
		Heading = GetActorRotation().Yaw;
	}
	for (int32 p = 0; p < NumParts; ++p)
	{
		if (Parts[p].bDirty) { Rebuild(p); }
	}
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (bDead)
	{
		// crolla in avanti, poi sprofonda e sparisce
		DeadTime += Dt;
		const float Fall = FMath::Min(85.f, DeadTime * DeadTime * 14.f);
		SetActorRotation(FRotator(-Fall, Heading, 0.f));
		if (DeadTime > 6.f) { AddActorWorldOffset(FVector(0, 0, -150.f * Dt)); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && FMath::FRand() < Dt * 3.f)
		{
			FX->Smoke(GetActorLocation() + FVector(0, 0, 800.f), 2, 400.f, FLinearColor(0.15f, 0.13f, 0.12f), 6.f, 80.f);
		}
		if (DeadTime > 40.f) { Destroy(); }
		return;
	}
	AEyeSurvivor* P = LocalPlayer(this);
	if (!P || !W || W->IsSuspended())
	{
		return;
	}
	FVector Loc = GetActorLocation();
	const bool bFriendly = P->GetFaction() == 2;   // Fnord
	PreyTimer -= Dt;
	if (PreyTimer <= 0.f) { PreyTimer = 1.5f; Prey = ChoosePrey(P, bFriendly); }
	AActor* Tgt = Prey.Get();
	if (const AEyeTerraEnemy* TE = Cast<AEyeTerraEnemy>(Tgt); TE && TE->IsDead()) { Tgt = nullptr; }
	const bool bHunt = Tgt != nullptr;
	if (!Tgt) { Tgt = P; }   // nessuna preda: va da te (amico: ti segue a distanza)
	FVector To = Tgt->GetActorLocation() - Loc;
	To.Z = 0.f;
	const float D = To.Size();
	Heading = FMath::FixedTurn(Heading, To.Rotation().Yaw, 18.f * Dt);
	const bool bWalk = D > ((bFriendly && !bHunt) ? 6000.f : 2600.f);
	Phase += Dt * (bWalk ? 0.3f : 0.06f);
	if (bWalk) { Loc += FRotator(0.f, Heading, 0.f).Vector() * 420.f * Dt; }
	Loc.Z = FMath::FInterpTo(Loc.Z, W->GroundZ(Loc), Dt, 2.f);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	// il passo: gambe e braccia avanti e indietro, la testa ti guarda
	const float S = FMath::Sin(2.f * PI * Phase);
	if (Parts[LegL].Pivot) { Parts[LegL].Pivot->SetRelativeRotation(FRotator(S * 24.f, 0.f, 0.f)); }
	if (Parts[LegR].Pivot) { Parts[LegR].Pivot->SetRelativeRotation(FRotator(-S * 24.f, 0.f, 0.f)); }
	if (Parts[ArmL].Pivot) { Parts[ArmL].Pivot->SetRelativeRotation(FRotator(-S * 20.f, 0.f, -6.f)); }
	if (Parts[ArmR].Pivot) { Parts[ArmR].Pivot->SetRelativeRotation(FRotator(S * 20.f, 0.f, 6.f)); }
	if (Parts[Torso].Pivot) { Parts[Torso].Pivot->SetRelativeLocation(FVector(0.f, 0.f, 2200.f + FMath::Abs(S) * 60.f)); }
	if (Parts[Head].Pivot)
	{
		const FVector Eye = Parts[Head].Pivot->GetComponentLocation();
		const float Pitch = FMath::Clamp((Tgt->GetActorLocation() - Eye).Rotation().Pitch, -35.f, 10.f);
		Parts[Head].Pivot->SetRelativeLocation(FVector(0.f, 0.f, 4000.f + FMath::Abs(S) * 60.f));
		Parts[Head].Pivot->SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
	}
	if (bWalk && FMath::Sign(S) != FMath::Sign(LastSin))
	{
		const FVector Foot = Parts[S > 0.f ? LegR : LegL].Pivot ? Parts[S > 0.f ? LegR : LegL].Pivot->GetComponentLocation() - FVector(0, 0, 2200.f) : Loc;
		AEyeSurvivor::Shake(this, Foot, 0.5f, 9000.f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Foot, 0.5f, 0.45f, 40000.f); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Foot, 4, 260.f, FLinearColor(0.35f, 0.3f, 0.26f), 3.f, 40.f); }
	}
	LastSin = S;
	if (!bSeen && D < 60000.f)
	{
		bSeen = true;
		P->ShowMessage(bFriendly ? TEXT("UN GIGANTE DEI FNORD: E' DEI TUOI, COMBATTE CON TE") : TEXT("UN GIGANTE DEI FNORD TI HA VISTO! MIRA AGLI OCCHI (TESTA E PETTO)"), 4.f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(bFriendly ? TEXT("Un robot gigante dei Fnord. Per una volta e' dalla nostra parte.") : TEXT("Quello e' un gigante dei Fnord. Gli occhi: la' e' debole. E stagli lontano dai piedi.")); }
	}
	// da vicino pesta il suolo verso di te: un cratere (fa male)
	StompCool -= Dt;
	if (D < 3800.f && StompCool <= 0.f && (!bFriendly || bHunt))
	{
		StompCool = 5.5f;
		const FVector At = Loc + To.GetSafeNormal() * FMath::Clamp(D, 1500.f, 2200.f);
		W->Detonate(FVector(At.X, At.Y, W->GroundZ(At)), 420.f, 45.f, this);
	}
}

AActor* AEyeGiant::ChoosePrey(AEyeSurvivor* P, bool bFriendly) const
{
	const FVector Me = GetActorLocation();
	AActor* Best = nullptr;
	float BestD = 16000.f;
	if (!bFriendly && P && !P->IsDead())
	{
		const float D = FVector::Dist2D(Me, P->GetActorLocation()) * 0.7f;   // tu sei la preda preferita
		if (D < BestD) { BestD = D; Best = P; }
	}
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		// tutti quelli delle altre fazioni (non i Fnord, non i civili)
		if (It->IsDead() || It->GetTeam() == EyeTeam::FactionFirst + 2 || It->GetTeam() == EyeTeam::Civilians) { continue; }
		if (bFriendly && !It->IsHostile() && It->GetTeam() == EyeTeam::Allies) { continue; }
		const float D = FVector::Dist2D(Me, It->GetActorLocation());
		if (D < BestD) { BestD = D; Best = *It; }
	}
	return Best;
}

AEyeGiant* AEyeGiant::SpawnAt(UWorld* World, const FVector& Feet, float Yaw)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeGiant* G = World->SpawnActor<AEyeGiant>(AEyeGiant::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Feet), SP);
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: arriva un gigante a %s"), *Feet.ToCompactString());
	return G;
}

void AEyeGiant::UpdateSpawner(UObject* Ctx, float Dt)
{
	static float Next = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) ? 3.f : 180.f;
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeSurvivor* P = LocalPlayer(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!World || !P || !W || W->IsSuspended() || !P->IsReady()) { return; }
	bool bAlive = false;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->IsDead()) { continue; }
		if (FVector::Dist2D(It->GetActorLocation(), P->GetActorLocation()) > 500000.f) { It->Destroy(); continue; }   // lasciato indietro
		bAlive = true;
	}
	if (bAlive) { return; }
	Next -= Dt;
	if (Next > 0.f || P->IsDead()) { return; }
	// sul pianeta-base della tua fazione i giganti non vagano: ci sono solo quelli delle tane nascoste (Terra/EyeHiddenLairs)
	{
		const int32 F = P->GetFaction();
		if (!FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) && EyeTerra::PlanetAtWorld(P->GetActorLocation().X) == (F == 1 ? 3 : (F == 2 ? 8 : 0))) { Next = 60.f; return; }
	}
	Next = 420.f;   // il prossimo fra sette minuti
	const float Ang = FMath::FRandRange(0.f, 2.f * PI);
	const float Dist = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) ? 9000.f : 90000.f;
	FVector At = P->GetActorLocation() + FVector(FMath::Cos(Ang), FMath::Sin(Ang), 0.f) * Dist;
	At.Z = W->GroundZ(At);
	SpawnAt(World, At, (P->GetActorLocation() - At).Rotation().Yaw);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Ctx)) { Bot->Say(TEXT("Senti la terra che trema? Un gigante. E' sulla mappa (M).")); }
}
