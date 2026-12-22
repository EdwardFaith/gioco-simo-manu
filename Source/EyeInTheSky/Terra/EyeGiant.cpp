// EYE IN THE SKY - FASE E: il gigante a blocchi. Vedi EyeGiant.h.
#include "Terra/EyeGiant.h"
#include "Terra/EyeMotion.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Net/EyeNet.h"
#include "GameFramework/PlayerState.h"
#include "ProceduralMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"

using namespace EyeTerra;

namespace
{
	constexpr float GiantBlock = 100.f;
	bool GGiantTestWalk = false;   // prova -EyeGiantPilotTest
	bool GGiantTestFire = false;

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
	// (Claude di Simo) gli occhi non lo abbattono piu': lo SPENGONO (CheckParts); crolla per il corpo o una gamba
	return Body;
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
		if (UMaterialInterface* SM = EyeAssets::Material(TEXT("M_VoxelShip"))) { M->SetMaterial(0, SM); M->SetCustomPrimitiveDataFloat(9, 1.f); } else if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { M->SetMaterial(0, W->GetVoxelMaterial()); }   // (Claude di Simo) disegno locale: non scorre camminando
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
	LegStart[0] = Parts[LegL].Cells.Num();
	LegStart[1] = Parts[LegR].Cells.Num();
	// (Claude di Simo) IL RAGNO TITANO DEI FNORD (rif. 01): quattro zampe di ragno sulla schiena (le due alte tengono i fucili) e una
	// mitragliatrice rotante per pugno. Pezzi fatti in Blender, si muovono e saltano a pezzi (Terra/EyeRobotParts.h).
	using EyeRobot::EAnim;
	for (int32 s = 0; s < 2; ++s)
	{
		const bool bL = s == 1;
		const int32 Up = EyeRobot::Add(Robot, this, Parts[Torso].Pivot, TEXT("INC_V_Zampa"), FVector(-450.f, 420.f, 1500.f), FRotator(30.f, -35.f, -45.f), 2.8f, 14.f, EAnim::Wave, 0.8f, 7.f, bL);
		EyeRobot::Add(Robot, this, Parts[Torso].Pivot, TEXT("INC_V_Zampa"), FVector(-450.f, 520.f, 800.f), FRotator(0.f, -50.f, 0.f), 2.6f, 14.f, EAnim::Wave, 0.6f, 6.f, bL);
		if (Robot.Parts.IsValidIndex(Up)) { EyeRobot::Add(Robot, this, Robot.Parts[Up].C, TEXT("AV_Fucile"), FVector(0.f, 1040.f, -900.f), FRotator(60.f, 0.f, 0.f), 3.5f, 8.f); }
		EyeRobot::Add(Robot, this, Parts[bL ? ArmL : ArmR].Pivot, TEXT("AV_Mitra"), FVector(150.f, 0.f, -1900.f), FRotator::ZeroRotator, 14.f, 10.f);
	}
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

int32 AEyeGiant::Blast(const FVector& WorldPos, float Radius, TArray<uint8>* OutCells)
{
	if (bDead) { return 0; }
	if (!bPuppet) { EyeRobot::Hit(Robot, WorldPos, Radius, FMath::Max(2.f, Radius / 60.f)); }   // (Claude di Simo) zampe, fucili, mitragliatrici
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
			if (OutCells && FMath::Abs(V.X) < 128 && FMath::Abs(V.Y) < 128 && FMath::Abs(V.Z) < 128) { OutCells->Add((uint8)p); OutCells->Add((uint8)(int8)V.X); OutCells->Add((uint8)(int8)V.Y); OutCells->Add((uint8)(int8)V.Z); }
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
	const float R = FMath::Clamp(60.f + Damage * 3.f, 70.f, 400.f);
	if (bPuppet)
	{
		// (Claude di Simo) in rete: il colpo lo applica chi ospita, che poi lo dice a tutti
		if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantHit(NetId, At, R); }
		return Damage;
	}
	NetHit(At, R, DamageCauser);
	return Damage;
}

void AEyeGiant::OnExplosion(const UObject* Ctx, const FVector& Center, float Radius)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It)
	{
		if (It->bDead || FVector::Dist(It->GetActorLocation(), Center) > Radius + 5000.f) { continue; }
		if (It->bPuppet) { continue; }   // (Claude di Simo) i pupazzi: i buchi li manda chi ospita
		It->NetHit(Center, Radius * 0.8f, LocalPlayer(Ctx));
	}
}

void AEyeGiant::Collapse(AActor* By)
{
	if (bDead) { return; }
	EyeRobot::BreakAll(Robot, true);   // (Claude di Simo) i pezzi saltano tutti
	LeavePilot(true);   // (Claude di Simo) chi lo guidava salta giu'
	bDead = true;
	DeadTime = 0.f;
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: crollato (blocchi %d di %d, occhi %d di %d)"), CellsNow, CellsStart, EyeNow, EyeStart);
	AEyeSurvivor* P = Cast<AEyeSurvivor>(By);
	if (!P) { P = LocalPlayer(this); }
	if (P && FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 60000.f)
	{
		P->AddKill(1000, TEXT("GIGANTE ABBATTUTO"));
		P->GiveItem(EyeItems::Teeth, 80);
		P->GiveItem(EyeItems::Scrap, 60);
		P->ShowMessage(TEXT("IL GIGANTE CROLLA! +80 DENTI, +60 RISORSE ALLA FAZIONE"), 4.f, true);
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
	EyeRobot::Tick(Robot, Dt, this);
	for (int32 p = 0; p < NumParts; ++p)
	{
		if (Parts[p].bDirty) { Rebuild(p); }
	}
	// (Claude di Simo) LA CABINA DI GUIDA nella testa (come la nave-casa): si vede che si guida
	if (!Cockpit.IsBuilt() && Parts[Head].Pivot) { Cockpit.Build(this, Parts[Head].Pivot, FEyeCockpit::Wing, FLinearColor(1.f, 0.6f, 0.2f)); }
	if (Cockpit.IsBuilt() && Parts[Head].Pivot)
	{
		Cockpit.SetVisible(!bDead);
		Cockpit.Place(Parts[Head].Pivot->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, 120.f)), Parts[Head].Pivot->GetComponentQuat());
		Cockpit.Tick(Dt, FVector2D::ZeroVector, Pilot.IsValid() ? 1.f : 0.f, Pilot.IsValid());
	}
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (bDead)
	{
		// crolla in avanti, poi sprofonda e sparisce
		DeadTime += Dt;
		const float Fall = FMath::Min(85.f, DeadTime * DeadTime * 14.f);
		SetActorRotation(FRotator(-Fall, Heading, 0.f));
		// (Claude di Simo) IL PESO: quando tocca terra schiaccia i palazzi lungo tutto il corpo e ferisce chi c'e' vicino
		if (!bSlammed && Fall >= 84.f)
		{
			bSlammed = true;
			if (AEyeVoxelWorld* SW = AEyeVoxelWorld::Get(this))
			{
				const FVector Fw = FRotator(0.f, Heading, 0.f).Vector();
				for (float D = 600.f; D <= 4600.f; D += 1000.f)
				{
					const FVector At = GetActorLocation() + Fw * D;
					const FVector Bz(At.X, At.Y, SW->GroundZ(At) + 300.f);
					if (bPuppet) { SW->DetonateFX(Bz, 700.f); } else { SW->Detonate(Bz, 700.f, 260.f, this); }   // (Claude di Simo) i danni li fa chi ospita
				}
			}
			AEyeSurvivor::Shake(this, GetActorLocation(), 1.f, 25000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeGiant: e' caduto a terra (5 esplosioni lungo il corpo)"));
		}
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
	// (Claude di Simo) GUIDATO: lo muovi tu dalla testa
	APlayerController* MyPC = GetWorld()->GetFirstPlayerController();
	if (Pilot.IsValid())
	{
		UpdatePilot(Dt, Pilot.Get(), MyPC);
		// (Claude di Simo) in rete: chi e' entrato e lo guida dice a chi ospita dove l'ha portato
		if (bPuppet && Pilot.IsValid()) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantMove(NetId, GetActorLocation(), Heading, Phase, (int8)FMath::Clamp(FMath::RoundToInt(HeadPitchNow), -90, 90)); } }
		return;
	}
	// (Claude di Simo) in rete: il pupazzo di chi e' entrato (o, per chi ospita, il gigante guidato da un altro) va dove dice la rete
	if (bPuppet || RemotePilotId >= 0)
	{
		TickPuppet(Dt, P, MyPC);
		return;
	}
	// (Claude di Simo) SPENTO (o dei Fnord e tu sei Fnord): F ai piedi per salire in testa e guidarlo
	// (Claude di Simo) ORA SEMPRE: anche acceso e nemico, ci si arrampica fino alla testa (F ai piedi) e diventa tuo
	{
		const bool bNear = !P->IsRiding() && !P->IsDead() && !P->IsInMenu() && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < 2600.f;
		PromptCool -= Dt;
		if (bNear && PromptCool <= 0.f) { PromptCool = 0.5f; P->ShowMessage(TEXT("[F] SALI NELLA TESTA DEL GIGANTE E GUIDALO"), 0.6f); }
		if (bNear && MyPC && MyPC->WasInputKeyJustPressed(EKeys::F))
		{
			bOff = true;   // e' tuo: quando scendi resta fermo ad aspettarti
			Pilot = P;
			P->CloseMenu();
			P->SetRiding(true);
			P->ShowMessage(TEXT("GUIDI IL GIGANTE: W/S AVANTI-INDIETRO, A/D GIRA, CLIC RAGGIO DELL'OCCHIO, F SCENDI"), 6.f, true);
			UE_LOG(LogTemp, Display, TEXT("EyeGiant: guidato dal giocatore"));
			return;
		}
	}
	if (bOff)
	{
		// fermo, un poco chinato, la testa giu'
		Pose(0.f, -25.f);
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
	GaitWeight = FMath::Lerp(GaitWeight,bWalk?1.f:0.f,EyeMotion::Blend(3.2f,Dt));
	if (bWalk) { Phase += Dt*0.14f; }   // (Claude di Simo) la cadenza giusta per 420 cm/s: i piedi non scivolano
	if (bWalk) { Loc += FRotator(0.f, Heading, 0.f).Vector() * 420.f * Dt; }
	Loc.Z = FMath::FInterpTo(Loc.Z, W->GroundZ(Loc), Dt, 2.f);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	// il passo: gambe e braccia avanti e indietro, la testa ti guarda
	const float S = GaitWeight*FMath::Sin(2.f*PI*Phase);
	{
		const FVector Eye = Parts[Head].Pivot ? Parts[Head].Pivot->GetComponentLocation() : Loc;
		Pose(S, FMath::Clamp((Tgt->GetActorLocation() - Eye).Rotation().Pitch, -35.f, 10.f));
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
	static const bool bPilotTest = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantPilotTest"));
	if (bPilotTest) { UpdatePilotTest(Ctx, Dt); return; }
	static const bool bGiantDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantDuoTest"));
	if (bGiantDuo) { DuoTest(Ctx); }
	// (Claude di Simo) in rete: chi e' entrato copia i giganti di chi ospita; chi ospita li scrive per tutti
	if (EyeNet::IsClient(Ctx)) { ClientSync(Ctx); return; }
	if (EyeNet::IsNet(Ctx)) { PublishNet(Ctx); }
	static float Next = FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) ? 3.f : 180.f;
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeSurvivor* P = LocalPlayer(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!World || !P || !W || W->IsSuspended() || !P->IsReady()) { return; }
	bool bAlive = false;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->IsDead()) { continue; }
		{ float Nd = 0.f; if (!EyeNet::NearestSurvivor(Ctx, It->GetActorLocation(), &Nd) || Nd > 500000.f) { It->Destroy(); continue; } }   // (Claude di Simo) lontano da TUTTI i giocatori   // lasciato indietro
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

// ---------------------------------------------------------------------------
// (Claude di Simo) A PEZZI, SOLIDO, GUIDABILE
// ---------------------------------------------------------------------------
void AEyeGiant::CheckParts(AActor* By)
{
	if (bDead) { return; }
	// una gamba spezzata (meta' dei blocchi persi): cade a terra
	for (int32 i = 0; i < 2; ++i)
	{
		const int32 Now = Parts[i == 0 ? LegL : LegR].Cells.Num();
		if (LegStart[i] > 0 && Now < LegStart[i] * 0.55f)
		{
			if (AEyeSurvivor* P = LocalPlayer(this)) { P->ShowMessage(TEXT("GAMBA SPEZZATA: IL GIGANTE CADE!"), 3.f, true); }
			Collapse(By);
			return;
		}
	}
	// il corpo a pezzi: crolla
	if (GetHealth() <= 0.f) { Collapse(By); return; }
	// gli occhi spenti (testa e petto): si ferma, e ci si sale
	if (!bOff && EyeStart > 0 && EyeNow < EyeStart * 0.35f)
	{
		bOff = true;
		UE_LOG(LogTemp, Display, TEXT("EyeGiant: spento (occhi %d di %d)"), EyeNow, EyeStart);
		if (AEyeSurvivor* P = LocalPlayer(this))
		{
			P->ShowMessage(TEXT("IL GIGANTE SI E' SPENTO! VAI AI SUOI PIEDI E PREMI F: E' TUO"), 4.f, true);
			P->AddKill(500, TEXT("GIGANTE SPENTO"));
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(GetActorLocation() + FVector(0, 0, 4200.f), 6, 300.f, FLinearColor(0.12f, 0.12f, 0.12f), 6.f, 60.f); }
	}
}

void AEyeGiant::Pose(float S, float HeadPitch)
{
	// (Claude di Simo) IL PASSO DEL GIGANTE: le gambe sono di un pezzo, quindi quando si aprono il corpo scende (i piedi restano a
	// terra invece di sollevarsi); le spalle girano al contrario delle gambe e le braccia oscillano; la testa segue lo sguardo.
	HeadPitchNow = HeadPitch;
	const float A = S * 20.f;
	const float Drop = 2300.f * (1.f - FMath::Cos(FMath::DegreesToRadians(A)));
	const float Load = FMath::Cos(2.f*PI*Phase)*GaitWeight;
	const FQuat Upper(FRotator(-1.5f*FMath::Abs(S),-S*6.f+Load*1.4f,Load*1.8f));
	const FVector Waist(0.f, 0.f, 2200.f);
	auto PlaceUpper = [&](int32 p, const FVector& Base, const FRotator& Local)
	{
		if (!Parts[p].Pivot) { return; }
		Parts[p].Pivot->SetRelativeLocationAndRotation(Waist - FVector(0.f, 0.f, Drop) + Upper.RotateVector(Base - Waist), Upper * FQuat(Local));
	};
	if (Parts[LegL].Pivot) { Parts[LegL].Pivot->SetRelativeLocationAndRotation(FVector(0.f, -350.f, 2200.f - Drop), FRotator(A, 0.f, 0.f)); }
	if (Parts[LegR].Pivot) { Parts[LegR].Pivot->SetRelativeLocationAndRotation(FVector(0.f, 350.f, 2200.f - Drop), FRotator(-A, 0.f, 0.f)); }
	PlaceUpper(Torso, Waist, FRotator::ZeroRotator);
	PlaceUpper(Head, FVector(0.f, 0.f, 4000.f), FRotator(HeadPitch, S * 4.f, 0.f));
	PlaceUpper(ArmL, FVector(0.f, -950.f, 3800.f), FRotator(-S*22.f+Load*4.f,0.f,-6.f));
	PlaceUpper(ArmR, FVector(0.f, 950.f, 3800.f), FRotator(S*22.f-Load*4.f,0.f,6.f));
}

void AEyeGiant::UpdatePilot(float Dt, AEyeSurvivor* P, APlayerController* PC)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || P->IsDead() || !PC || !W) { LeavePilot(false); return; }
	if (PC->WasInputKeyJustPressed(EKeys::F) && !P->IsInMenu()) { LeavePilot(false); return; }
	const bool bMenu = P->IsInMenu();
	const float Fwd = GGiantTestWalk ? 1.f : bMenu ? 0.f : (PC->IsInputKeyDown(EKeys::W) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::S) ? 0.6f : 0.f);
	const float Turn = bMenu ? 0.f : (PC->IsInputKeyDown(EKeys::D) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::A) ? 1.f : 0.f);
	Heading += Turn * 35.f * Dt;
	FVector Loc = GetActorLocation();
	const bool bWalk = FMath::Abs(Fwd) > 0.f;
	GaitWeight = FMath::Lerp(GaitWeight,bWalk?1.f:0.f,EyeMotion::Blend(4.f,Dt));
	Phase += Dt * (bWalk ? 0.19f * FMath::Sign(Fwd) : 0.f);
	if (bWalk) { Loc += FRotator(0.f, Heading, 0.f).Vector() * 600.f * Fwd * Dt; }
	Loc.Z = FMath::FInterpTo(Loc.Z, W->GroundZ(Loc), Dt, 2.f);
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	const float S = GaitWeight*FMath::Sin(2.f*PI*Phase);
	Pose(S, FMath::Clamp(P->GetView().Pitch, -35.f, 10.f));
	if (bWalk && FMath::Sign(S) != FMath::Sign(LastSin))
	{
		AEyeSurvivor::Shake(this, Loc, 0.35f, 9000.f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Loc, 0.5f, 0.45f, 40000.f); }
	}
	LastSin = S;
	// il pilota sta nella testa: la vista e' quella del gigante
	if (Parts[Head].Pivot)
	{
		P->Teleport(Parts[Head].Pivot->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, 125.f)));
		if (Cockpit.IsBuilt()) { Cockpit.Place(Parts[Head].Pivot->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, 120.f)), Parts[Head].Pivot->GetComponentQuat()); }
		if (Cockpit.IsBuilt()) { P->SetSeatCam(true, Cockpit.GetEye()); }   // gli occhi del pilota seduto in cabina
	}
	// CLIC: il raggio dell'occhio, dove guardi (fino a 120 m)
	BeamCool -= Dt;
	if (!bMenu && BeamCool <= 0.f && (PC->IsInputKeyDown(EKeys::LeftMouseButton) || GGiantTestFire))
	{
		BeamCool = 1.2f;
		const FVector Eye = P->GetEye();
		const FVector Dir = P->GetView().Vector();
		FIntVector V; FVector Hit, N; float D = 0.f;
		const FVector At = W->Raycast(Eye + Dir * 600.f, Dir, 12000.f, V, Hit, N, D) ? Hit : Eye + Dir * 12000.f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			for (int32 i = 1; i <= 8; ++i) { FX->Flash(FMath::Lerp(Eye + Dir * 600.f, At, i / 8.f), FLinearColor(1.f, 0.75f, 0.2f), 10.f, 1200.f, 0.15f); }
		}
		W->Detonate(At, 400.f, 220.f, P);
	}
}

void AEyeGiant::LeavePilot(bool bThrown)
{
	AEyeSurvivor* P = Pilot.Get();
	if (bPuppet && P) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantPilot(NetId, false); } }   // (Claude di Simo) in rete
	bOff = true;   // (Claude di Simo) resta fermo dove l'hai lasciato
	Pilot.Reset();
	if (!P) { return; }
	P->SetRiding(false);
	P->SetSeatCam(false);
	FVector Dest = GetActorLocation() + FRotator(0.f, Heading + 90.f, 0.f).Vector() * 1800.f;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { Dest.Z = W->GroundZ(Dest) + 5.f; }
	P->Teleport(Dest);
	P->ShowMessage(bThrown ? TEXT("IL GIGANTE CROLLA: SALTI GIU'!") : TEXT("SEI SCESO DAL GIGANTE (F AI PIEDI PER RISALIRE)"), 3.f, true);
}

bool AEyeGiant::PushOut(const UObject* Ctx, FVector& Feet, float Radius)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return false; }
	bool bPushed = false;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		const AEyeGiant* G = *It;
		if (G->bDead || G->Pilot.Get() == Ctx || FVector::DistSquared2D(G->GetActorLocation(), Feet) > FMath::Square(3000.f)) { continue; }
		// le gambe: due colonne (larghe 2,5 m) dal piede all'anca
		for (int32 p : { (int32)LegL, (int32)LegR })
		{
			const USceneComponent* Hip = G->Parts[p].Pivot;
			if (!Hip || G->Parts[p].Cells.Num() == 0) { continue; }
			const FVector H = Hip->GetComponentLocation();
			const FVector Foot = Hip->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, -2200.f));
			if (Feet.Z > FMath::Max(H.Z, Foot.Z) || Feet.Z < FMath::Min(H.Z, Foot.Z) - 200.f) { continue; }
			const float T = FMath::Clamp((Feet.Z - Foot.Z) / FMath::Max(1.f, H.Z - Foot.Z), 0.f, 1.f);
			const FVector C = FMath::Lerp(Foot, H, T);
			FVector2D D(Feet.X - C.X, Feet.Y - C.Y);
			const float Min = 260.f + Radius;
			if (D.SizeSquared() >= Min * Min) { continue; }
			if (D.IsNearlyZero()) { D = FVector2D(1.f, 0.f); }
			D = D.GetSafeNormal() * (Min + 1.f);
			Feet.X = C.X + D.X;
			Feet.Y = C.Y + D.Y;
			bPushed = true;
		}
	}
	return bPushed;
}

// PROVA (Claude di Simo) -EyeGiantPilotTest: occhi spenti -> si ferma; si guida (cammina, raggio); gamba rotta -> cade
void AEyeGiant::UpdatePilotTest(UObject* Ctx, float Dt)
{
	static float T = 0.f;
	static int32 Ph = 0;
	static TWeakObjectPtr<AEyeGiant> G;
	static FVector Start;
	AEyeSurvivor* P = LocalPlayer(Ctx);
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!P || !World || !P->IsReady()) { return; }
	T += Dt;
	auto Hit = [&](AEyeGiant* Gi, int32 Part, const FVector& LocalCm)
	{
		FPointDamageEvent Ev;
		Ev.Damage = 120.f;
		Ev.HitInfo.ImpactPoint = Gi->Parts[Part].Pivot->GetComponentTransform().TransformPosition(LocalCm);
		Gi->TakeDamage(Ev.Damage, Ev, nullptr, P);
	};
	if (Ph == 0 && T > 12.f)
	{
		const FVector Fw = FRotator(0.f, P->GetView().Yaw, 0.f).Vector();
		FVector At = P->GetActorLocation() + Fw * 6000.f;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx)) { At.Z = W->GroundZ(At); }
		G = SpawnAt(World, At, P->GetView().Yaw + 180.f);
		Ph = 1;
	}
	else if (Ph == 1 && T > 15.f && G.IsValid())
	{
		for (int32 i = 0; i < 12 && !G->bOff; ++i)
		{
			Hit(G.Get(), Head, FVector(300.f, -50.f, 350.f) + FMath::VRand() * 150.f);
			Hit(G.Get(), Torso, FVector(300.f, -50.f, 1000.f) + FMath::VRand() * 150.f);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeGiantPilotTest: spento %d, vita %.2f, crollato %d"), G->bOff ? 1 : 0, G->GetHealth(), G->bDead ? 1 : 0);
		Ph = 2;
	}
	else if (Ph == 2 && T > 17.f && G.IsValid())
	{
		P->Teleport(G->GetActorLocation() + FRotator(0.f, G->Heading + 90.f, 0.f).Vector() * 1500.f);
		FVector Feet = G->Parts[LegL].Pivot->GetComponentLocation() - FVector(0, 0, 2000.f);
		const bool bPush = PushOut(Ctx, Feet, 40.f);
		UE_LOG(LogTemp, Display, TEXT("EyeGiantPilotTest: dentro la gamba -> spinto fuori %d"), bPush ? 1 : 0);
		G->Pilot = P;
		P->SetRiding(true);
		Start = G->GetActorLocation();
		GGiantTestWalk = true;
		Ph = 3;
	}
	else if (Ph == 3 && T > 22.f && G.IsValid())
	{
		P->SetView(G->Heading, -20.f);
		FScreenshotRequest::RequestScreenshot(TEXT("GiantPilot_Head"), true, false);
		UE_LOG(LogTemp, Display, TEXT("EyeGiantPilotTest: guidato, ha camminato %.0f m"), FVector::Dist2D(Start, G->GetActorLocation()) / 100.f);
		GGiantTestWalk = false;
		GGiantTestFire = true;
		Ph = 4;
	}
	else if (Ph == 4 && T > 22.3f)
	{
		GGiantTestFire = false;
		FScreenshotRequest::RequestScreenshot(TEXT("GiantPilot_Beam"), true, false);
		Ph = 5;
	}
	else if (Ph == 5 && T > 25.f && G.IsValid())
	{
		G->LeavePilot(false);
		UE_LOG(LogTemp, Display, TEXT("EyeGiantPilotTest: sceso, a cavallo %d"), P->IsRiding() ? 1 : 0);
		for (int32 i = 0; i < 40 && !G->bDead; ++i) { Hit(G.Get(), LegR, FVector(0.f, 0.f, -1000.f) + FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-900.f, 900.f))); }
		UE_LOG(LogTemp, Display, TEXT("EyeGiantPilotTest: gamba colpita -> crollato %d"), G->bDead ? 1 : 0);
		P->SetView((G->GetActorLocation() - P->GetActorLocation()).Rotation().Yaw, 10.f);
		Ph = 6;
	}
	else if (Ph == 6 && T > 29.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("GiantPilot_Fall"), true, false);
		Ph = 7;
	}
	else if (Ph == 7 && T > 31.f)
	{
		FPlatformMisc::RequestExit(false);
		Ph = 8;
	}
}

// (Claude di Simo) IL GIGANTE E' SOLIDO: ogni blocco da 1 m di ogni parte (anche quelle che si muovono) spinge fuori la sfera.
// Il blocco C di una parte occupa, attorno al perno, da C*100 a C*100+100.
bool AEyeGiant::PushBody(FVector& Center, float Radius) const
{
	if (bDead || FVector::DistSquared(GetActorLocation(), Center) > FMath::Square(6000.f + Radius)) { return false; }
	bool bPushed = false;
	for (int32 p = 0; p < NumParts; ++p)
	{
		const FPart& Pt = Parts[p];
		if (!Pt.Pivot || Pt.Cells.Num() == 0) { continue; }
		const FTransform T = Pt.Pivot->GetComponentTransform();
		FVector L = T.InverseTransformPositionNoScale(Center);
		const FIntVector A(FMath::FloorToInt((L.X - Radius) / GiantBlock), FMath::FloorToInt((L.Y - Radius) / GiantBlock), FMath::FloorToInt((L.Z - Radius) / GiantBlock));
		const FIntVector B(FMath::FloorToInt((L.X + Radius) / GiantBlock), FMath::FloorToInt((L.Y + Radius) / GiantBlock), FMath::FloorToInt((L.Z + Radius) / GiantBlock));
		if ((B.X - A.X + 1) * (B.Y - A.Y + 1) * (B.Z - A.Z + 1) > 4000) { continue; }   // sfera enorme: niente
		bool bPart = false;
		for (int32 x = A.X; x <= B.X; ++x) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 z = A.Z; z <= B.Z; ++z)
		{
			if (!Pt.Cells.Contains(FIntVector(x, y, z))) { continue; }
			const FVector Lo = FVector(x, y, z) * GiantBlock, Hi = Lo + FVector(GiantBlock);
			const FVector Cl(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
			FVector D = L - Cl;
			const float Dist = D.Size();
			if (Dist >= Radius) { continue; }
			if (Dist < KINDA_SMALL_NUMBER)
			{
				// dentro il blocco: fuori dalla faccia piu' vicina
				const FVector In(FMath::Min(L.X - Lo.X, Hi.X - L.X), FMath::Min(L.Y - Lo.Y, Hi.Y - L.Y), FMath::Min(L.Z - Lo.Z, Hi.Z - L.Z));
				const FVector Mid = (Lo + Hi) * 0.5f;
				if (In.Z <= In.X && In.Z <= In.Y) { D = FVector(0, 0, L.Z >= Mid.Z ? 1.f : -1.f); L.Z = (L.Z >= Mid.Z ? Hi.Z : Lo.Z); }
				else if (In.X <= In.Y) { D = FVector(L.X >= Mid.X ? 1.f : -1.f, 0, 0); L.X = (L.X >= Mid.X ? Hi.X : Lo.X); }
				else { D = FVector(0, L.Y >= Mid.Y ? 1.f : -1.f, 0); L.Y = (L.Y >= Mid.Y ? Hi.Y : Lo.Y); }
				L += D * Radius;
			}
			else
			{
				L = Cl + D / Dist * Radius;
			}
			bPart = true;
		}
		if (bPart)
		{
			Center = T.TransformPositionNoScale(L);
			bPushed = true;
		}
	}
	return bPushed;
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I GIGANTI IN RETE (vedi Terra/EyeGiantNet.h)
// ---------------------------------------------------------------------------
namespace
{
	int32 GGiantNextNetId = 0;
	int32 PlayerIdOf(const AController* C) { return C && C->PlayerState ? C->PlayerState->GetPlayerId() : -1; }
}

AEyeGiant* AEyeGiant::FindByNetId(const UObject* Ctx, int32 Id)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || Id == 0) { return nullptr; }
	for (TActorIterator<AEyeGiant> It(W); It; ++It) { if (It->NetId == Id) { return *It; } }
	return nullptr;
}

void AEyeGiant::PublishNet(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!World || !NS) { return; }
	TArray<FEyeNetGiant> L;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		AEyeGiant* G = *It;
		if (G->NetId == 0) { G->NetId = ++GGiantNextNetId; }
		FEyeNetGiant E;
		E.Id = G->NetId;
		E.Pos = G->GetActorLocation();
		E.Heading = G->Heading;
		E.Phase = G->Phase;
		E.HeadPitch = (int8)FMath::Clamp(FMath::RoundToInt(G->HeadPitchNow), -90, 90);
		const bool bDriven = G->Pilot.IsValid() || G->RemotePilotId >= 0;
		E.Flags = (G->bDead ? 1 : 0) | (G->bOff ? 2 : 0) | (bDriven ? 4 : 0);
		E.PilotId = G->RemotePilotId >= 0 ? G->RemotePilotId : (G->Pilot.IsValid() ? EyeNet::LocalPlayerId(Ctx) : -1);
		E.Parts = (int32)EyeRobot::GoneMask(G->Robot);
		L.Add(E);
	}
	NS->Giants = MoveTemp(L);
}

void AEyeGiant::ClientSync(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!World || !NS) { return; }
	TSet<int32> Seen;
	for (const FEyeNetGiant& E : NS->Giants)
	{
		Seen.Add(E.Id);
		AEyeGiant* G = FindByNetId(Ctx, E.Id);
		if (!G)
		{
			if (E.Flags & 1) { continue; }   // gia' crollato: non lo si fa nascere adesso
			G = SpawnAt(World, E.Pos, E.Heading);
			if (!G) { continue; }
			G->NetId = E.Id;
			G->bPuppet = true;
			G->Heading = E.Heading;
			G->Phase = E.Phase;
		}
		G->NetPos = E.Pos;
		G->NetHeading = E.Heading;
		G->NetPhase = E.Phase;
		G->NetPitch = E.HeadPitch;
		// chi lo guida: se sono io lo tengo io (finche' chi ospita non lo sa ancora)
		if (!G->Pilot.IsValid()) { G->RemotePilotId = (E.Flags & 4) ? E.PilotId : -1; }
		if ((E.Flags & 2) && !G->bOff) { G->bOff = true; }
		if ((uint32)E.Parts != EyeRobot::GoneMask(G->Robot)) { EyeRobot::ApplyMask(G->Robot, (uint32)E.Parts); }   // (Claude di Simo) i pezzi saltati
		if ((E.Flags & 1) && !G->bDead) { G->Collapse(nullptr); }
	}
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->bPuppet && !It->bDead && !Seen.Contains(It->NetId)) { It->Destroy(); }
	}
}

void AEyeGiant::NetHit(const FVector& At, float Radius, AActor* By)
{
	if (bDead) { return; }
	const bool bNet = NetId != 0 && EyeNet::IsNet(this);
	TArray<uint8> Cells;
	if (Blast(At, Radius, bNet ? &Cells : nullptr) <= 0) { return; }
	if (bNet)
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_GiantBlast(NetId, At, Cells); }
	}
	CheckParts(By);
}

void AEyeGiant::NetBlastFromHost(const FVector& At, const TArray<uint8>& Cells)
{
	if (bDead) { return; }
	// (Claude di Simo) gli stessi blocchi tolti da chi ospita (non si ricalcola: le gambe qui possono essere in un'altra posa)
	int32 Lost = 0;
	for (int32 i = 0; i + 3 < Cells.Num(); i += 4)
	{
		const int32 p = Cells[i];
		if (p < 0 || p >= NumParts) { continue; }
		const FIntVector V((int8)Cells[i + 1], (int8)Cells[i + 2], (int8)Cells[i + 3]);
		FPart& Pt = Parts[p];
		const uint8* T = Pt.Cells.Find(V);
		if (!T) { continue; }
		if (IsEye(*T)) { --EyeNow; }
		Pt.Cells.Remove(V);
		--CellsNow;
		++Lost;
		Pt.bDirty = true;
	}
	if (Lost > 0)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(At, FLinearColor(0.3f, 0.25f, 0.22f), FMath::Min(Lost * 2, 30), FVector::ZeroVector, 900.f, 45.f);
			FX->Sparks(At, FVector::UpVector, 10, FLinearColor(1.f, 0.6f, 0.3f), 900.f);
		}
		CheckParts(nullptr);
	}
}

bool AEyeGiant::SetRemotePilot(int32 PlayerId, bool bOn)
{
	if (bOn)
	{
		if (bDead || Pilot.IsValid() || (RemotePilotId >= 0 && RemotePilotId != PlayerId)) { return false; }
		RemotePilotId = PlayerId;
		NetPos = GetActorLocation();
		NetHeading = Heading;
		NetPhase = Phase;
		UE_LOG(LogTemp, Display, TEXT("EyeGiant: guidato da un altro giocatore (%d)"), PlayerId);
		return true;
	}
	if (RemotePilotId == PlayerId) { RemotePilotId = -1; bOff = true; }   // (Claude di Simo) sceso: resta fermo
	return true;
}

void AEyeGiant::TickPuppet(float Dt, AEyeSurvivor* P, APlayerController* PC)
{
	const FVector Old = GetActorLocation();
	const FVector Loc = FMath::VInterpTo(Old, NetPos, Dt, 8.f);
	Heading = FMath::RInterpTo(FRotator(0.f, Heading, 0.f), FRotator(0.f, NetHeading, 0.f), Dt, 8.f).Yaw;
	SetActorLocationAndRotation(Loc, FRotator(0.f, Heading, 0.f));
	const bool bStill = bOff && RemotePilotId < 0;
	Phase = NetPhase;
	const bool bStepping = !bStill && FVector::Dist2D(Old,Loc)>Dt*65.f;
	GaitWeight = FMath::Lerp(GaitWeight,bStepping?1.f:0.f,EyeMotion::Blend(4.f,Dt));
	const float S = bStill ? 0.f : GaitWeight*FMath::Sin(2.f*PI*Phase);
	Pose(S, bStill ? -25.f : NetPitch);
	if (FVector::Dist2D(Old, Loc) > 1.f && FMath::Sign(S) != FMath::Sign(LastSin))
	{
		AEyeSurvivor::Shake(this, Loc, 0.4f, 9000.f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Loc, 0.5f, 0.45f, 40000.f); }
	}
	LastSin = S;
	// salire nella testa: spento (o dei Fnord e tu sei Fnord) e nessuno lo guida
	if (!bPuppet || !P || !PC || RemotePilotId >= 0) { return; }   // (Claude di Simo) si sale sempre
	const bool bNear = !P->IsRiding() && !P->IsDead() && !P->IsInMenu() && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < 2600.f;
	PromptCool -= Dt;
	if (bNear && PromptCool <= 0.f) { PromptCool = 0.5f; P->ShowMessage(TEXT("[F] SALI NELLA TESTA DEL GIGANTE E GUIDALO"), 0.6f); }
	if (bNear && PC->WasInputKeyJustPressed(EKeys::F))
	{
		Pilot = P;
		P->CloseMenu();
		P->SetRiding(true);
		P->ShowMessage(TEXT("GUIDI IL GIGANTE: W/S AVANTI-INDIETRO, A/D GIRA, CLIC RAGGIO DELL'OCCHIO, F SCENDI"), 6.f, true);
		if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantPilot(NetId, true); }
	}
}

void AEyeNetState::Multicast_GiantBlast_Implementation(int32 Id, FVector_NetQuantize At, const TArray<uint8>& Cells)
{
	if (HasAuthority()) { return; }
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->NetBlastFromHost(At, Cells); }
}

void AEyeTerraController::Server_GiantHit_Implementation(int32 Id, FVector_NetQuantize At, float Radius)
{
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->NetHit(At, FMath::Min(Radius, 600.f), GetPawn()); }
}

void AEyeTerraController::Server_GiantPilot_Implementation(int32 Id, bool bOn)
{
	if (AEyeGiant* G = AEyeGiant::FindByNetId(this, Id)) { G->SetRemotePilot(PlayerIdOf(this), bOn); }
}

void AEyeTerraController::Server_GiantMove_Implementation(int32 Id, FVector_NetQuantize10 Pos, float InHeading, float InPhase, int8 InPitch)
{
	AEyeGiant* G = AEyeGiant::FindByNetId(this, Id);
	if (G && G->GetRemotePilot() == PlayerIdOf(this)) { G->SetNetMove(Pos, InHeading, InPhase, InPitch); }
}

// (Claude di Simo) -EyeGiantDuoTest (su tutti e due, chi ospita anche con -EyeGiantTest): ogni 3 s i giganti che vedo;
// chi e' entrato dal secondo 45 al 49 colpisce il gigante in testa: alla fine i blocchi devono essere uguali per tutti e due
void AEyeGiant::DuoTest(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return; }
	const float T = World->GetTimeSeconds();
	static float NextLog = 0.f, NextHit = 0.f;
	const bool bClient = EyeNet::IsClient(Ctx);
	if (bClient && T > 45.f && T < 49.f && T > NextHit)
	{
		NextHit = T + 0.5f;
		for (TActorIterator<AEyeGiant> It(World); It; ++It)
		{
			if (It->bDead) { continue; }
			FPointDamageEvent Ev; Ev.HitInfo.ImpactPoint = It->GetActorLocation() + FVector(0.f, 0.f, 2600.f);
			It->TakeDamage(120.f, Ev, nullptr, nullptr);
			break;
		}
	}
	if (T < NextLog) { return; }
	NextLog = T + 3.f;
	FString S;
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		S += FString::Printf(TEXT(" [id %d a %s blocchi %d crollato %d pupazzo %d]"), It->NetId, *It->GetActorLocation().ToCompactString(), It->CellsNow, It->bDead ? 1 : 0, It->bPuppet ? 1 : 0);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeGiantDuo: %s %.0f s:%s"), bClient ? TEXT("OSPITE") : TEXT("HOST"), T, S.IsEmpty() ? TEXT(" nessuno") : *S);
}

void AEyeGiant::ReleasePilot(const UObject* Ctx, const AEyeSurvivor* P)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || !P) { return; }
	for (TActorIterator<AEyeGiant> It(World); It; ++It)
	{
		if (It->Pilot.Get() == P) { It->LeavePilot(false); }
	}
}
