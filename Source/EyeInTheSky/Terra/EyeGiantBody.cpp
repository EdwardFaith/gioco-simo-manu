// EYE IN THE SKY - (Claude di Simo) IL CORPO DEI COLOSSI: i cubetti (Content/Colossi/*.col, fatti da Tools/colossi_blender.py),
// le ossa, il passo coi piedi piantati per terra, le membra che si staccano, l'urto con chi ci sbatte. Vedi Terra/EyeGiant.h.
#include "Terra/EyeGiant.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeHorde.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "UnrealClient.h"

namespace
{
	constexpr float K = 4.6f;   // dalle misure del modello (cm da gundam) a quelle vere: come in Tools/colossi_blender.py

	struct FModel
	{
		TMap<FIntVector, UEyeBlockMesh::FCell> Cells;
		TSet<FIntVector> Eyes;
	};
	struct FBody { float Grain = 0.f; TMap<FString, FModel> Parts; bool bRead = false; };

	/** I cubetti di una fazione, letti una volta sola. */
	FBody& BodyOf(int32 F)
	{
		static FBody All[3];
		FBody& B = All[FMath::Clamp(F, 0, 2)];
		if (B.bRead) { return B; }
		B.bRead = true;
		static const TCHAR* L[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
		const FString Path = FPaths::ProjectContentDir() / TEXT("Colossi") / (FString(L[FMath::Clamp(F, 0, 2)]) + TEXT(".col"));
		TArray<uint8> D;
		if (!FFileHelper::LoadFileToArray(D, *Path) || D.Num() < 12 || FMemory::Memcmp(D.GetData(), "COL1", 4) != 0)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeGiant: manca il corpo %s"), *Path);
			return B;
		}
		int32 At = 4;
		auto Take = [&](void* To, int32 N) { if (At + N > D.Num()) { FMemory::Memzero(To, N); At = D.Num(); return; } FMemory::Memcpy(To, D.GetData() + At, N); At += N; };
		int32 Num = 0;
		Take(&B.Grain, 4);
		Take(&Num, 4);
		for (int32 p = 0; p < Num && p < 64 && At < D.Num(); ++p)
		{
			ANSICHAR Name[17] = {};
			int32 N = 0;
			Take(Name, 16);
			Take(&N, 4);
			FModel& M = B.Parts.Add(FString(ANSI_TO_TCHAR(Name)));
			N = FMath::Clamp(N, 0, (D.Num() - At) / 11);
			M.Cells.Reserve(N);
			for (int32 i = 0; i < N; ++i)
			{
				int16 P[3]; uint8 C[5];
				Take(P, 6);
				Take(C, 5);
				UEyeBlockMesh::FCell Cell;
				Cell.Color = FLinearColor(C[0] / 255.f, C[1] / 255.f, C[2] / 255.f);   // la potenza la rifa' il materiale (M_VoxelShip)
				Cell.Emissive = C[3] / 255.f * 0.45f;   // piena sembrerebbe bianca
				const FIntVector V(P[0], P[1], P[2]);
				M.Cells.Add(V, Cell);
				if (C[4] & 1) { M.Eyes.Add(V); }
			}
		}
		return B;
	}

	/** Due ossa lunghe A e B da H fino a T, piegate verso Bend: la direzione della prima e della seconda. */
	void Bones(const FVector& H, const FVector& T, float A, float B, const FVector& Bend, FVector& D1, FVector& D2)
	{
		FVector D = T - H;
		const float L = FMath::Clamp((float)D.Size(), FMath::Abs(A - B) + 1.f, (A + B) * 0.998f);
		D = D.GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 0, -1));
		const FVector P = (Bend - D * FVector::DotProduct(Bend, D)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const float C = FMath::Clamp((A * A + L * L - B * B) / (2.f * A * L), -1.f, 1.f);
		D1 = D * C + P * FMath::Sqrt(1.f - C * C);
		D2 = (D * L - D1 * A).GetSafeNormal();
	}

	/** Un giro di gamba: quanto e' avanti (-1..1) e quanto e' alzata (0..1). Ritorna vero se il piede e' a terra. */
	bool Gait(float Ph, float Duty, float& X, float& Up)
	{
		Ph = FMath::Frac(FMath::Frac(Ph) + 1.f);
		if (Ph < Duty) { X = 1.f - 2.f * Ph / Duty; Up = 0.f; return true; }
		const float U = (Ph - Duty) / (1.f - Duty);
		X = -1.f + 2.f * FMath::SmoothStep(0.f, 1.f, U);
		Up = FMath::Sin(PI * U);
		return false;
	}
	constexpr float BDuty = 0.56f, SDuty = 0.66f;
	float SpiderPhase(int32 i) { const int32 s = i / 4, k = i % 4; return ((k + s) % 2) * 0.5f + k * 0.04f; }
}

// ---------------------------------------------------------------------------
// LE PARTI
// ---------------------------------------------------------------------------
int32 AEyeGiant::AddPart(const TCHAR* Model, int32 Parent, bool bLeft, bool bLeg)
{
	const FBody& B = BodyOf(Faction);
	const int32 I = Parts.AddDefaulted();
	FPart& P = Parts[I];
	P.Parent = Parent;
	P.bLeg = bLeg;
	P.Pivot = NewObject<USceneComponent>(this);
	P.Pivot->SetupAttachment(Root);
	P.Pivot->RegisterComponent();
	P.Mesh = EyeBlocks::NewMesh(this, P.Pivot, FMath::Max(10.f, B.Grain), false);
	P.Mesh->bSolidShots = true;
	if (const FModel* M = B.Parts.Find(Model))
	{
		if (!bLeft) { P.Mesh->Cells = M->Cells; P.Eyes = M->Eyes; }
		else
		{
			auto Mir = [](const FIntVector& V) { return FIntVector(V.X, -1 - V.Y, V.Z); };
			P.Mesh->Cells.Reserve(M->Cells.Num());
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : M->Cells) { P.Mesh->Cells.Add(Mir(C.Key), C.Value); }
			for (const FIntVector& V : M->Eyes) { P.Eyes.Add(Mir(V)); }
		}
	}
	P.Start = P.Mesh->Cells.Num();
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : P.Mesh->Cells) { P.Box += FVector(C.Key) * B.Grain; P.Box += FVector(C.Key + FIntVector(1)) * B.Grain; }
	// (Claude di Manu) sopra i cubetti il modello liscio (Tools/gusci_blender.py): si apre dove arrivano i colpi
	static const FLinearColor In[3] = { FLinearColor(0.16f, 0.05f, 0.04f), FLinearColor(0.34f, 0.25f, 0.1f), FLinearColor(0.07f, 0.13f, 0.03f) };
	P.Mesh->SetShell(EyeAssets::CloseBody(*FString::Printf(TEXT("COL_%c_%s"), TEXT("ROV")[FMath::Min<int32>(Faction, 2)], Model)), bLeft, In[FMath::Min<int32>(Faction, 2)], 0.5f);
	P.Mesh->BuildLater();   // a rate: non ferma il gioco
	return I;
}

void AEyeGiant::Build()
{
	const double T0 = FPlatformTime::Seconds();
	using EyeRobot::EAnim;
	if (Faction != 2)
	{
		AddPart(TEXT("Bacino"), -1, false, false);
		AddPart(TEXT("Busto"), Body, false, false);
		AddPart(TEXT("Testa"), Chest, false, false);
		for (int32 s = 0; s < 2; ++s)
		{
			const int32 Leg = AddPart(TEXT("Coscia"), Body, s == 1, true);
			AddPart(TEXT("Stinco"), Leg, s == 1, true);
			AddPart(TEXT("Piede"), Leg + 1, s == 1, true);
			const int32 Arm = AddPart(TEXT("Braccio"), Chest, s == 1, false);
			AddPart(TEXT("Avambraccio"), Arm, s == 1, false);
		}
		USceneComponent* Bust = Parts[Chest].Pivot;
		if (Faction == 0)
		{
			// (rif. 03) le ali di ferro e piume nere, il fucile nella destra
			for (int32 s = 0; s < 2; ++s) { EyeRobot::Add(Robot, this, Bust, TEXT("ROB_R_AlaPiume"), FVector(-110.f, 80.f, 220.f) * K, FRotator(0.f, -15.f, 0.f), 0.62f * K, 26.f, EAnim::Flap, 0.8f, 5.f, s == 1); }
			EyeRobot::Add(Robot, this, Parts[BArm + 1].Pivot, TEXT("AN_Fucile"), FVector(26.f, 0.f, -196.f) * K, FRotator(-90.f, 0.f, 0.f), 4.2f * K, 18.f);
		}
		else
		{
			// (rif. 02) tre paia d'ali di luce, otto fucili che fluttuano, gli anelli incrociati sul petto e sulle braccia, l'aureola
			static const float WingRoll[3] = { 38.f, 4.f, -34.f }, WingZ[3] = { 235.f, 190.f, 130.f }, WingS[3] = { 0.52f, 0.6f, 0.46f };
			for (int32 s = 0; s < 2; ++s)
			{
				for (int32 w = 0; w < 3; ++w) { EyeRobot::Add(Robot, this, Bust, TEXT("INC_O_Ala"), FVector(-120.f, 60.f, WingZ[w]) * K, FRotator(0.f, -12.f, -WingRoll[w]), WingS[w] * K, 18.f, EAnim::Flap, 0.9f + w * 0.1f, 5.f, s == 1); }
				for (int32 g = 0; g < 4; ++g) { EyeRobot::Add(Robot, this, Bust, TEXT("AO_Fucile"), FVector(40.f - 30.f * g, 330.f + 50.f * (g % 2), 330.f - 130.f * g) * K, FRotator(0.f, -3.f, 0.f), 3.4f * K, 9.f, EAnim::Bob, 0.8f + g * 0.13f, 70.f, s == 1); }
				EyeRobot::Add(Robot, this, Parts[BArm + 1 + s * BSide].Pivot, TEXT("INC_O_Anello"), FVector(0.f, 0.f, -70.f) * K, FRotator(90.f, 0.f, 0.f), 0.12f * K, 12.f, EAnim::Spin, 0.9f, 0.f, s == 1);
			}
			EyeRobot::Add(Robot, this, Bust, TEXT("INC_O_Anello"), FVector(0.f, 0.f, 140.f) * K, FRotator(62.f, 0.f, 28.f), 0.26f * K, 16.f, EAnim::Spin, 0.5f);
			EyeRobot::Add(Robot, this, Bust, TEXT("INC_O_Anello"), FVector(0.f, 0.f, 140.f) * K, FRotator(62.f, 180.f, 28.f), 0.24f * K, 16.f, EAnim::Spin, -0.6f);
			EyeRobot::Add(Robot, this, Parts[Head].Pivot, TEXT("INC_O_Anello"), FVector(-10.f, 0.f, 162.f) * K, FRotator(84.f, 0.f, 0.f), 0.12f * K, 10.f, EAnim::Spin, 1.1f);
		}
	}
	else
	{
		AddPart(TEXT("Corpo"), -1, false, false);
		AddPart(TEXT("Addome"), Body, false, false);
		AddPart(TEXT("Testa"), Body, false, false);
		for (int32 i = 0; i < 8; ++i)
		{
			const int32 Leg = AddPart(TEXT("Femore"), Body, i >= 4, true);
			AddPart(TEXT("Tibia"), Leg, i >= 4, true);
		}
		for (int32 i = 0; i < 4; ++i)
		{
			// (rif. 01) quattro braccia sulla schiena, ognuna col suo fucile
			const int32 Arm = AddPart(TEXT("Braccio"), Body, i >= 2, false);
			EyeRobot::Add(Robot, this, Parts[Arm].Pivot, TEXT("AV_Fucile"), FVector(130.f, 40.f, 200.f) * K, FRotator(6.f, 0.f, 0.f), 3.6f * K, 12.f, EAnim::None, 1.f, 0.f, i >= 2);
		}
		for (int32 s = 0; s < 2; ++s) { AddPart(TEXT("Palpo"), Body, s == 1, false); }
	}
	CellsStart = EyeStart = 0;
	int32 Most = 0;
	for (int32 p = 0; p < Parts.Num(); ++p)
	{
		const FPart& Pt = Parts[p];
		CellsStart += Pt.Start;
		EyeStart += Pt.Eyes.Num();
		if (Pt.Eyes.Num() <= Most) { continue; }
		Most = Pt.Eyes.Num();
		EyePart = p;
		EyeLocal = FVector::ZeroVector;
		for (const FIntVector& V : Pt.Eyes) { EyeLocal += (FVector(V) + 0.5f) * Pt.Mesh->Res; }
		EyeLocal /= Most;
	}
	if (CellsStart == 0) { CellsStart = 1; }   // manca il file: non si rifa' a ogni fotogramma
	Count();
	for (int32 i = 0; i < 8; ++i) { FootZ[i] = FootGoal[i] = GetActorLocation().Z; }
	Pose(0.f);
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: %s, %d parti, %d cubetti (%d d'occhio), %d pezzi, pronto in %.1f ms"), NameOf(Faction), Parts.Num(), CellsStart, EyeStart, Robot.Parts.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

void AEyeGiant::Count()
{
	CellsNow = EyeNow = 0;
	for (const FPart& P : Parts)
	{
		if (P.bGone || !P.Mesh) { continue; }
		CellsNow += P.Mesh->Cells.Num();
		EyeNow += P.Eyes.Num();
	}
}

FVector AEyeGiant::GetEyePoint() const
{
	if (!Parts.IsValidIndex(EyePart) || !Parts[EyePart].Pivot) { return GetActorLocation() + FVector(0.f, 0.f, 2000.f); }
	return Parts[EyePart].Pivot->GetComponentTransform().TransformPosition(EyeLocal);
}

// ---------------------------------------------------------------------------
// I COLPI
// ---------------------------------------------------------------------------
int32 AEyeGiant::BlastPart(int32 Part, const FVector& Local, float Radius)
{
	if (!Parts.IsValidIndex(Part)) { return 0; }
	FPart& P = Parts[Part];
	if (!P.Mesh || P.FallState == 3) { return 0; }
	const int32 N = P.Mesh->Blast(EyeBlocks::Where(P.Mesh).TransformPosition(Local), Radius + 0.37f, true);
	if (N > 0) { for (auto It = P.Eyes.CreateIterator(); It; ++It) { if (!P.Mesh->Cells.Contains(*It)) { It.RemoveCurrent(); } } }
	return N;
}

int32 AEyeGiant::Blast(const FVector& WorldPos, float Radius, TArray<uint8>* OutHits)
{
	if (bDead) { return 0; }
	int32 Lost = 0;
	const uint16 R = (uint16)FMath::Clamp(FMath::RoundToInt(Radius), 30, 1500);
	if (!bPuppet && EyeRobot::Hit(Robot, WorldPos, Radius, FMath::Max(2.f, Radius / 60.f)) > 0) { ++Lost; }   // ali, anelli, fucili
	for (int32 p = 0; p < Parts.Num(); ++p)
	{
		const FPart& P = Parts[p];
		if (!P.Mesh || P.Mesh->Cells.Num() == 0 || P.FallState == 3) { continue; }
		const FVector L = EyeBlocks::Where(P.Mesh).InverseTransformPosition(WorldPos);
		if (P.Box.ComputeSquaredDistanceToPoint(L) > FMath::Square((float)R)) { continue; }
		// al centimetro, nello spazio della parte: chi ospita e chi e' entrato tolgono gli stessi cubetti
		const int16 Q[3] = { (int16)FMath::RoundToInt(L.X), (int16)FMath::RoundToInt(L.Y), (int16)FMath::RoundToInt(L.Z) };
		const int32 N = BlastPart(p, FVector(Q[0], Q[1], Q[2]), R);
		if (N <= 0) { continue; }
		Lost += N;
		if (OutHits)
		{
			OutHits->Add((uint8)p);
			for (const int16 V : Q) { OutHits->Add((uint8)(uint16(V) & 255)); OutHits->Add((uint8)(uint16(V) >> 8)); }
			OutHits->Add((uint8)(R & 255));
			OutHits->Add((uint8)(R >> 8));
		}
	}
	if (Lost > 0)
	{
		Count();
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			static const FLinearColor Spark[3] = { FLinearColor(1.f, 0.35f, 0.15f), FLinearColor(1.f, 0.85f, 0.45f), FLinearColor(0.5f, 1.f, 0.3f) };
			FX->Sparks(WorldPos, FVector::UpVector, 8, Spark[Faction], 900.f);
		}
	}
	return Lost;
}

void AEyeGiant::NetBlastFromHost(const FVector& At, const TArray<uint8>& Hits)
{
	if (bDead) { return; }
	int32 Lost = 0;
	for (int32 i = 0; i + 8 < Hits.Num(); i += 9)
	{
		auto Num = [&](int32 k) { return (uint16)(Hits[i + k] | (Hits[i + k + 1] << 8)); };
		Lost += BlastPart(Hits[i], FVector((int16)Num(1), (int16)Num(3), (int16)Num(5)), Num(7));
	}
	if (Lost > 0) { Count(); CheckParts(nullptr); }
}

// ---------------------------------------------------------------------------
// LE MEMBRA CHE SI STACCANO
// ---------------------------------------------------------------------------
void AEyeGiant::Sever(int32 Part)
{
	if (!Parts.IsValidIndex(Part) || Parts[Part].bGone || !Parts[Part].Mesh) { return; }
	TArray<int32> Fam;
	Fam.Add(Part);
	for (int32 i = 0; i < Fam.Num(); ++i)
	{
		for (int32 p = 0; p < Parts.Num(); ++p) { if (Parts[p].Parent == Fam[i] && !Parts[p].bGone) { Fam.AddUnique(p); } }
	}
	FPart& Top = Parts[Part];
	const FVector At = Top.Mesh->GetComponentTransform().TransformPosition(Top.Box.GetCenter());
	for (const int32 p : Fam)
	{
		FPart& P = Parts[p];
		P.bGone = true;
		// i pezzi attaccati (il fucile nella mano, gli anelli del braccio) saltano
		for (int32 r = 0; r < Robot.Parts.Num(); ++r) { if (!Robot.Parts[r].bGone && Robot.Parts[r].Parent == P.Pivot) { EyeRobot::Break(Robot, r, true); } }
		if (p == Part)
		{
			P.Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			P.FallState = 1;
			P.FallT = 0.f;
			const FVector Out = (At - GetActorLocation()).GetSafeNormal2D();
			P.Vel = Out * 350.f + FVector(0.f, 0.f, 250.f);
			P.Spin = FRotator(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-20.f, 20.f), FMath::FRandRange(-22.f, 22.f));
		}
		else
		{
			P.Mesh->AttachToComponent(Top.Mesh, FAttachmentTransformRules::KeepWorldTransform);
			P.FallState = 4;
		}
	}
	Count();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FVector J = Top.Pivot->GetComponentLocation();
		FX->Fireball(J, 450.f);
		FX->Sparks(J, FVector::UpVector, 24, FLinearColor(1.f, 0.6f, 0.25f), 1600.f);
		FX->Smoke(J, 4, 350.f, FLinearColor(0.08f, 0.07f, 0.07f), 5.f, 120.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("metal_break"), At, 1.f, 0.55f, 40000.f); }
	UE_LOG(LogTemp, Display, TEXT("EyeGiant: %s, si stacca la parte %d (con lei %d)"), NameOf(Faction), Part, Fam.Num() - 1);
}

void AEyeGiant::TickFalling(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (FPart& P : Parts)
	{
		if (P.FallState != 1 && P.FallState != 2) { continue; }
		P.FallT += Dt;
		if (P.FallState == 2)
		{
			if (P.FallT > 60.f)
			{
				P.FallState = 3;
				P.Mesh->SetVisibility(false, true);
				for (FPart& C : Parts) { if (C.FallState == 4 && C.Mesh && C.Mesh->IsAttachedTo(P.Mesh)) { C.FallState = 3; C.Mesh->SetVisibility(false, true); } }
			}
			continue;
		}
		P.Vel.Z -= 1200.f * Dt;
		P.Mesh->SetWorldLocationAndRotation(P.Mesh->GetComponentLocation() + P.Vel * Dt, (P.Spin * Dt).Quaternion() * P.Mesh->GetComponentQuat());
		// tocca terra uno dei suoi spigoli?
		const FTransform T = P.Mesh->GetComponentTransform();
		float Low = 1e9f, Gz = 0.f;
		for (int32 c = 0; c < 8; ++c)
		{
			const FVector C = T.TransformPosition(P.Box.GetCenter() + P.Box.GetExtent() * 0.7f * FVector((c & 1) ? 1.f : -1.f, (c & 2) ? 1.f : -1.f, (c & 4) ? 1.f : -1.f));
			const float G = W ? W->GroundZ(C) : GetActorLocation().Z;
			if (C.Z - G < Low) { Low = C.Z - G; Gz = G; }
		}
		if (Low > 0.f && P.FallT < 15.f) { continue; }
		P.FallState = 2;
		P.FallT = 0.f;
		const FVector C = T.TransformPosition(P.Box.GetCenter());
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(FVector(C.X, C.Y, Gz + 80.f), 8, 420.f, FLinearColor(0.3f, 0.27f, 0.24f), 5.f, 60.f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), C, 0.8f, 0.6f, 40000.f); }
		AEyeSurvivor::Shake(this, C, 0.6f, 9000.f);
	}
}

uint32 AEyeGiant::LimbMask() const
{
	uint32 M = 0;
	for (int32 i = 0; i < Parts.Num() && i < 32; ++i) { if (Parts[i].bGone) { M |= 1u << i; } }
	return M;
}

void AEyeGiant::ApplyLimbs(uint32 Mask)
{
	for (int32 i = 0; i < Parts.Num() && i < 32; ++i) { if ((Mask & (1u << i)) && !Parts[i].bGone) { Sever(i); } }
}

// ---------------------------------------------------------------------------
// LA POSA
// ---------------------------------------------------------------------------
float AEyeGiant::FootGround(int32 Foot, const FVector& World, float Dt)
{
	const float MyZ = GetActorLocation().Z;
	FootNext[Foot] -= Dt;
	if (FootNext[Foot] <= 0.f)
	{
		FootNext[Foot] = 0.12f + 0.01f * Foot;
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		const float G = W && W->IsGeneratedAt(World) ? W->GroundZ(World) : MyZ;
		FootGoal[Foot] = FMath::Abs(G - MyZ) < 700.f ? G : MyZ;   // un tetto o un pozzo: come se non ci fosse
	}
	FootZ[Foot] = FMath::FInterpTo(FootZ[Foot], FootGoal[Foot], Dt, 6.f);
	return FMath::Clamp(FootZ[Foot] - MyZ, -800.f, 800.f);
}

void AEyeGiant::Pose(float HeadPitch)
{
	HeadPitchNow = HeadPitch;
	if (Parts.Num() == 0) { return; }
	const float Dt = PoseDt;
	Aim = FMath::FInterpTo(Aim, bAiming && !bOff ? 1.f : 0.f, Dt, 2.5f);
	if (Faction == 2) { PoseSpider(Dt, HeadPitch); } else { PoseBiped(Dt, HeadPitch); }
}

void AEyeGiant::PoseBiped(float Dt, float HeadPitch)
{
	const float A = 210.f * K, B = 180.f * K, Sole = 40.f * K;
	const float Tau = 2.f * PI * Phase, G = GaitWeight;
	const FTransform Me = GetActorTransform();
	FVector Foot[2];
	float Toe[2];
	float Hip = 430.f * K - 90.f - (bOff ? 260.f : 0.f);
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s == 0 ? 1.f : -1.f;
		float X, Up;
		const bool bDown = Gait(Phase + s * 0.5f, BDuty, X, Up);
		FVector F(X * Cycle() * BDuty * 0.5f * G, Sy * (95.f * K + 40.f), 0.f);
		F.Z = FootGround(s, Me.TransformPosition(F), Dt) + Sole + Up * 330.f * G;
		Toe[s] = bDown ? 0.f : -22.f * Up * G * FMath::Sign(-X + 0.2f);
		Foot[s] = F;
		// il bacino scende quanto serve perche' tutti e due i piedi arrivino a terra
		Hip = FMath::Min(Hip, F.Z + FMath::Sqrt(FMath::Max(1.f, FMath::Square((A + B) * 0.985f) - F.X * F.X)));
	}
	const float Sway = FMath::Sin(Tau) * G, Turn = FMath::Cos(Tau) * G;
	const float Breath = bDead ? 0.f : FMath::Sin(Robot.Time * 0.9f);
	auto Place = [&](int32 p, const FVector& L, const FQuat& Q) { if (Parts.IsValidIndex(p) && Parts[p].Pivot) { Parts[p].Pivot->SetRelativeLocationAndRotation(L, Q); } };
	const FQuat Qb(FRotator(-2.f * G, -Turn * 6.f, Sway * 2.f));
	const FVector Pb(0.f, Sway * 70.f, Hip + 10.f * K);
	Place(Body, Pb, Qb);
	for (int32 s = 0; s < 2; ++s)
	{
		const int32 L = BLeg + s * BSide;
		const FVector H = Pb + Qb.RotateVector(FVector(0.f, (s == 0 ? 95.f : -95.f) * K, -10.f * K));
		FVector D1, D2;
		Bones(H, Foot[s], A, B, FVector(1.f, 0.f, 0.05f), D1, D2);
		Place(L, H, FRotationMatrix::MakeFromZX(-D1, FVector::ForwardVector).ToQuat());
		Place(L + 1, H + D1 * A, FRotationMatrix::MakeFromZX(-D2, FVector::ForwardVector).ToQuat());
		Place(L + 2, H + D1 * A + D2 * B, FQuat(FRotator(Toe[s], 0.f, 0.f)));
	}
	const FQuat Qc(FRotator(-3.f * G - (bOff ? 14.f : 0.f) + Breath * 0.6f, Turn * 5.f, -Sway * 1.5f));
	const FVector Pc = Pb + Qb.RotateVector(FVector(0.f, 0.f, 40.f * K));
	Place(Chest, Pc, Qc);
	Place(Head, Pc + Qc.RotateVector(FVector(10.f, 0.f, 235.f) * K), FQuat(FRotator(HeadPitch, -Turn * 3.f, 0.f)));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s == 0 ? 1.f : -1.f;
		const float Swing = -Sy * Turn * 20.f + Breath * 1.2f;
		float Up = 8.f + Swing, Fore = 34.f + Swing * 1.4f, Open = 9.f;
		if (Faction == 0 && s == 0)
		{
			// la destra tiene il fucile: basso davanti, o puntato
			Up = FMath::Lerp(14.f + Swing * 0.4f, 34.f + HeadPitch * 0.4f, Aim);
			Fore = FMath::Lerp(58.f + Swing * 0.4f, 90.f + HeadPitch, Aim);
			Open = 7.f;
		}
		else if (Faction == 1)
		{
			// l'angelo apre le braccia: i fucili li muove col pensiero
			Up = FMath::Lerp(Up, 30.f, Aim);
			Fore = FMath::Lerp(Fore, 78.f, Aim);
			Open = FMath::Lerp(12.f, 34.f, Aim);
		}
		else { Fore = FMath::Lerp(Fore, 64.f, Aim); }
		if (bOff) { Up = 4.f; Fore = 12.f; Open = 5.f; }
		const int32 a = BArm + s * BSide;
		const FQuat Q1 = Qc * FQuat(FRotator(Up, 0.f, -Sy * Open));
		const FVector P1 = Pc + Qc.RotateVector(FVector(0.f, Sy * 180.f, 175.f) * K);
		Place(a, P1, Q1);
		Place(a + 1, P1 + Q1.RotateVector(FVector(0.f, 0.f, -150.f * K)), Qc * FQuat(FRotator(Fore, 0.f, -Sy * Open * 0.4f)));
	}
}

void AEyeGiant::PoseSpider(float Dt, float HeadPitch)
{
	const float A = 300.f * K, B = 470.f * K;
	const float G = GaitWeight, Tau = 2.f * PI * Phase;
	const FTransform Me = GetActorTransform();
	const float Breath = bDead ? 0.f : FMath::Sin(Robot.Time * 1.1f);
	const float High = FMath::Lerp(300.f * K - (bOff ? 420.f : 0.f), 270.f, Sink * Sink);
	auto Place = [&](int32 p, const FVector& L, const FQuat& Q) { if (Parts.IsValidIndex(p) && Parts[p].Pivot) { Parts[p].Pivot->SetRelativeLocationAndRotation(L, Q); } };
	// il corpo sta all'altezza media dei piedi, e si inclina col terreno
	static const float LegYaw[4] = { 52.f, 18.f, -18.f, -52.f };
	FVector Foot[8], Hip[8];
	float Mean = 0.f, Front = 0.f, Right = 0.f;
	for (int32 i = 0; i < 8; ++i)
	{
		const int32 k = i % 4;
		const float Sy = i < 4 ? 1.f : -1.f;
		Hip[i] = FVector(105.f - 68.f * k, Sy * 120.f, -6.f) * K;
		float X, Up;
		Gait(Phase + SpiderPhase(i), SDuty, X, Up);
		FVector F = FVector(Hip[i].X, Hip[i].Y, 0.f) + FRotator(0.f, Sy * (90.f - LegYaw[k]), 0.f).Vector() * (410.f + Sink * 60.f) * K;
		F.X += X * Cycle() * SDuty * 0.5f * G;
		const float Gz = FootGround(i, Me.TransformPosition(F), Dt);
		Mean += Gz / 8.f;
		Front += Gz * (k < 2 ? 0.25f : -0.25f);
		Right += Gz * (i < 4 ? 0.25f : -0.25f);
		F.Z = Gz + Up * 420.f * G;
		Foot[i] = F;
	}
	const float Tilt = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front, 2600.f)), -14.f, 14.f);
	const float Lean = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Right, 3800.f)), -12.f, 12.f);
	const FQuat Qb(FRotator(Tilt * 0.7f + FMath::Sin(Tau * 2.f) * 1.2f * G - Sink * 5.f, FMath::Sin(Tau) * 1.5f * G, -Lean * 0.7f + Sink * 9.f));
	const FVector Pb(0.f, FMath::Sin(Tau) * 40.f * G, High + Mean + Breath * 14.f + FMath::Cos(Tau * 2.f) * 35.f * G);
	Place(Body, Pb, Qb);
	Place(Chest, Pb + Qb.RotateVector(FVector(-140.f, 0.f, 10.f) * K), Qb * FQuat(FRotator(8.f + Breath * 1.5f + FMath::Sin(Tau * 2.f - 0.8f) * 2.f * G - Sink * 10.f, FMath::Sin(Tau - 0.7f) * 3.f * G, 0.f)));
	Place(Head, Pb + Qb.RotateVector(FVector(150.f, 0.f, 8.f) * K), Qb * FQuat(FRotator(FMath::Clamp(HeadPitch, -28.f, 14.f) * 0.8f, FMath::Sin(Robot.Time * 0.5f) * 3.f * (1.f - Sink), 0.f)));
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector H = Pb + Qb.RotateVector(Hip[i]);
		FVector D1, D2;
		Bones(H, Foot[i], A, B, FVector::UpVector, D1, D2);
		const int32 L = SLeg + i * 2;
		Place(L, H, FRotationMatrix::MakeFromXZ(D1, FVector::UpVector).ToQuat());
		Place(L + 1, H + D1 * A, FRotationMatrix::MakeFromXZ(D2, FVector(D2.X, D2.Y, 0.f).GetSafeNormal() + FVector(0.f, 0.f, 0.2f)).ToQuat());
	}
	for (int32 i = 0; i < 4; ++i)
	{
		const float Sy = i < 2 ? 1.f : -1.f;
		const int32 k = i % 2;
		const float Idle = FMath::Sin(Robot.Time * 0.7f + i * 1.7f) * 4.f * (1.f - Sink);
		Place(SArm + i, Pb + Qb.RotateVector(FVector(k == 0 ? 50.f : -40.f, Sy * 66.f, 60.f) * K), Qb * FQuat(FRotator(FMath::Lerp(Idle, HeadPitch * 0.8f, Aim) - Sink * 25.f, Sy * FMath::Lerp(k == 0 ? -2.f : 22.f, k == 0 ? -4.f : 2.f, Aim) + Idle * 0.5f, 0.f)));
	}
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s == 0 ? 1.f : -1.f;
		Place(SPalp + s, Pb + Qb.RotateVector(FVector(130.f, Sy * 60.f, -30.f) * K), Qb * FQuat(FRotator(FMath::Lerp(-12.f + FMath::Sin(Robot.Time * 0.8f + s * 2.f) * 4.f, HeadPitch, Aim) - Sink * 20.f, Sy * FMath::Lerp(12.f, 1.f, Aim), 0.f)));
	}
}

void AEyeGiant::Steps(float Amount)
{
	const int32 N = Faction == 2 ? 8 : 2;
	uint32 Now = 0;
	for (int32 i = 0; i < N; ++i)
	{
		float X, Up;
		if (Gait(Phase + (N == 8 ? SpiderPhase(i) : i * 0.5f), N == 8 ? SDuty : BDuty, X, Up)) { Now |= 1u << i; }
	}
	const uint32 New = Now & ~Stance;
	Stance = Now;
	if (GaitWeight < 0.3f || New == 0) { return; }
	for (int32 i = 0; i < N; ++i)
	{
		const int32 p = N == 8 ? SLeg + i * 2 + 1 : BLeg + i * BSide + 2;
		if (!(New & (1u << i)) || !Parts.IsValidIndex(p) || Parts[p].bGone) { continue; }
		const FVector Foot = Parts[p].Pivot->GetComponentTransform().TransformPosition(N == 8 ? FVector(470.f * K, 0.f, 0.f) : FVector(60.f, 0.f, -40.f * K));
		const float V = Amount * (N == 8 ? 0.45f : 1.f);
		// (Claude di Manu) chi sta sotto il piede resta schiacciato
		if (!bPuppet)
		{
			const float FR = N == 8 ? 170.f : 380.f;
			AEyeHorde::Blast(this, Foot, FR, 400.f, this);
			EyeLanding::CrushPawns(this, Foot, FR, [&Foot](const FVector& Q) { return FMath::Abs(Q.Z - Foot.Z) < 400.f; });
		}
		AEyeSurvivor::Shake(this, Foot, 0.5f * V, 9000.f);
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Foot, 0.5f * V, N == 8 ? 0.7f : 0.45f, 40000.f); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Foot, N == 8 ? 2 : 4, N == 8 ? 170.f : 260.f, FLinearColor(0.35f, 0.3f, 0.26f), 3.f, 40.f); }
	}
}

// ---------------------------------------------------------------------------
// LA STRADA: gira attorno ai palazzi; se non si puo', li sfonda (non ci passa attraverso)
// ---------------------------------------------------------------------------
namespace
{
	/** Il terreno attorno a P (un cerchio di raggio R) e' tutto alla sua altezza? */
	bool Flat(const AEyeVoxelWorld* W, const FVector& P, float Z, float R, float Step)
	{
		for (int32 i = 0; i < 9; ++i)
		{
			const FVector Q = P + (i == 8 ? FVector::ZeroVector : FRotator(0.f, i * 45.f, 0.f).Vector() * R);
			if (W->IsGeneratedAt(Q) && FMath::Abs(W->GroundZ(Q) - Z) > Step) { return false; }
		}
		return true;
	}
}

FVector AEyeGiant::FindSpot(const AEyeVoxelWorld* W, const FVector& P, int32 F)
{
	if (!W || !W->IsGeneratedAt(P)) { return P; }
	const float R = F == 2 ? 2300.f : 1000.f;
	for (int32 i = 0; i < 40; ++i)
	{
		FVector Q = P + FRotator(0.f, i * 137.5f, 0.f).Vector() * (1300.f * FMath::Sqrt((float)i));
		if (!W->IsGeneratedAt(Q)) { continue; }
		Q.Z = W->GroundZ(Q);
		if (Flat(W, Q, Q.Z, R, 500.f) && FMath::Abs(Q.Z - P.Z) < 2500.f) { return Q; }
	}
	return P;
}

float AEyeGiant::WalkZ(const FVector& Loc, float Dt) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const float G = W ? W->GroundZ(Loc) : Loc.Z;
	if (G - Loc.Z > 900.f && Dt > 0.f) { return Loc.Z; }   // un palazzo: non ci sale sopra, lo sfonda
	return FMath::FInterpTo(Loc.Z, G, Dt, 2.f);
}

float AEyeGiant::Steer(float Want, float Dt)
{
	SteerCool -= Dt;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (SteerCool <= 0.f && W)
	{
		SteerCool = 0.6f;
		const FVector Me = GetActorLocation();
		const float R = Faction == 2 ? 1500.f : 700.f;
		// prima la strada di adesso (non cambia idea a ogni passo), poi sempre piu' di lato
		const float Try[10] = { SteerOff, 0.f, 25.f, -25.f, 50.f, -50.f, 80.f, -80.f, 115.f, -115.f };
		bWall = true;
		for (const float Off : Try)
		{
			bool bOk = true;
			for (int32 k = 1; k <= 3 && bOk; ++k) { bOk = Flat(W, Me + FRotator(0.f, Want + Off, 0.f).Vector() * (1100.f * k), Me.Z, R, 900.f); }
			if (!bOk) { continue; }
			SteerOff = Off;
			bWall = false;
			break;
		}
		if (bWall) { SteerOff = 0.f; }
		else if (SteerOff != 0.f && FMath::FRand() < 0.15f) { SteerOff = 0.f; }   // ogni tanto riprova dritto
	}
	return Want + SteerOff;
}

void AEyeGiant::Boom(const FVector& At, float Radius, float Damage, AActor* By)
{
	Mine = this;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(At, Radius, Damage, By); }
	Mine = nullptr;
}

void AEyeGiant::Smash(float Dt, float Fwd, AActor* By)
{
	SmashCool -= Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || SmashCool > 0.f || FMath::Abs(Fwd) < 0.1f) { return; }
	SmashCool = 0.55f;
	const FVector Me = GetActorLocation(), Dir = FRotator(0.f, Heading, 0.f).Vector() * FMath::Sign(Fwd), Sd(-Dir.Y, Dir.X, 0.f);
	const float Reach = Faction == 2 ? 1900.f : 1150.f, Wide = Faction == 2 ? 1100.f : 450.f;
	for (int32 s = -1; s <= 1; ++s)
	{
		const FVector Q = Me + Dir * Reach + Sd * (s * Wide);
		if (!W->IsGeneratedAt(Q)) { continue; }
		const float Top = W->GroundZ(Q);
		if (Top - Me.Z < 900.f) { continue; }
		Boom(FVector(Q.X, Q.Y, FMath::Min(Top - 200.f, Me.Z + FMath::FRandRange(500.f, 2200.f))), 620.f, 40.f, By);
		return;
	}
}

void AEyeGiant::HideHead(bool bHide)
{
	// chi guida sta DENTRO la testa: per lui non si disegna
	if (Parts.IsValidIndex(Head) && Parts[Head].Mesh && !Parts[Head].bGone && Parts[Head].Mesh->GetVisibleFlag() == bHide) { Parts[Head].Mesh->SetVisibility(!bHide); }
}

void AEyeGiant::PlaceCockpit(float Dt)
{
	if (!Parts.IsValidIndex(Head) || !Parts[Head].Pivot) { return; }
	static const FLinearColor Glow[3] = { FLinearColor(1.f, 0.25f, 0.12f), FLinearColor(1.f, 0.75f, 0.3f), FLinearColor(0.4f, 1.f, 0.3f) };
	if (!Cockpit.IsBuilt()) { Cockpit.Build(this, Parts[Head].Pivot, FEyeCockpit::HomeShip, Glow[Faction], Faction); }
	if (!Cockpit.IsBuilt()) { return; }
	const FVector Seat = Faction == 2 ? FVector(300.f, 0.f, -20.f) : FVector(0.f, 0.f, 150.f);
	Cockpit.SetVisible(!bDead);
	Cockpit.Place(Parts[Head].Pivot->GetComponentTransform().TransformPosition(Seat), Parts[Head].Pivot->GetComponentQuat());
	Cockpit.Tick(Dt, FVector2D::ZeroVector, Pilot.IsValid() ? 1.f : 0.f, Pilot.IsValid());
}

// ---------------------------------------------------------------------------
// LE ARMI
// ---------------------------------------------------------------------------
void AEyeGiant::Muzzles(TArray<FVector>& Out) const
{
	for (const EyeRobot::FPart& P : Robot.Parts)
	{
		if (P.bGone || !P.C || !P.C->GetStaticMesh() || !P.C->GetStaticMesh()->GetName().EndsWith(TEXT("Fucile"))) { continue; }
		const FBoxSphereBounds B = P.C->GetStaticMesh()->GetBounds();
		Out.Add(P.C->GetComponentTransform().TransformPosition(FVector(B.Origin.X + B.BoxExtent.X, 0.f, B.Origin.Z + B.BoxExtent.Z * 0.35f)));
	}
	if (Faction == 2)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const FPart& P = Parts[SPalp + s];
			if (P.bGone) { continue; }
			for (int32 n = 0; n < 2; ++n) { Out.Add(P.Pivot->GetComponentTransform().TransformPosition(FVector(270.f, s == 0 ? 20.f : -20.f, -44.f) * K)); }   // le mitragliatrici sparano di piu'
		}
	}
}

void AEyeGiant::UpdateGuns(float Dt, AActor* Tgt)
{
	static const FLinearColor Col[3] = { FLinearColor(1.f, 0.22f, 0.1f), FLinearColor(1.f, 0.8f, 0.35f), FLinearColor(0.4f, 1.f, 0.25f) };
	static const float Every[3] = { 0.26f, 0.2f, 0.11f };
	static const int32 Shots[3] = { 6, 8, 16 };
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const float Dist = Tgt ? FVector::Dist(Tgt->GetActorLocation(), GetActorLocation()) : 1e9f;
	bAiming = D && Dist < 16000.f;
	if (!bAiming) { BurstLeft = 0; return; }
	const FVector At = Tgt->GetActorLocation() + FVector(0.f, 0.f, 100.f);
	BurstCool -= Dt;
	ShotCool -= Dt;
	BoltCool -= Dt;
	if (BurstCool <= 0.f) { BurstCool = FMath::FRandRange(4.5f, 6.5f); BurstLeft = Shots[Faction]; }
	if (BurstLeft > 0 && ShotCool <= 0.f && Aim > 0.6f)
	{
		ShotCool = Every[Faction];
		--BurstLeft;
		TArray<FVector> M;
		Muzzles(M);
		if (M.Num() > 0)
		{
			const FVector From = M[NextMuzzle++ % M.Num()];
			const FVector Dir = ((At - From).GetSafeNormal() + FMath::VRand() * 0.02f).GetSafeNormal();
			D->FireBullet(From, Dir * 13000.f, Faction == 0 ? 12.f : (Faction == 1 ? 9.f : 6.f), this, Col[Faction], Faction == 0 ? 160.f : 0.f, Faction);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(From, Col[Faction], 14.f, 1600.f, 0.09f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), From, 0.35f, Faction == 0 ? 1.7f : 2.2f, 30000.f); }
		}
	}
	// IL COLPO DELL'OCCHIO: si vede che carica, poi una sfera lenta che scoppia (si schiva)
	if (EyeNow <= 0) { return; }
	const FVector Eye = GetEyePoint();
	if (BoltCool < 1.3f && FMath::FRand() < Dt * 14.f) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Eye, Col[Faction], 45.f, 3500.f, 0.14f); } }
	if (BoltCool > 0.f) { return; }
	BoltCool = FMath::FRandRange(10.f, 14.f);
	const FVector From = Eye + GetActorForwardVector() * 350.f;
	D->FireBullet(From, (At - From).GetSafeNormal() * 6000.f, 30.f, this, Col[Faction], 330.f, Faction);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_near"), From, 0.8f, 0.5f, 40000.f); }
}

// ---------------------------------------------------------------------------
// SOLIDO: ogni cubetto di ogni parte spinge fuori la sfera (le navi: a gruppi di 4x4x4)
// ---------------------------------------------------------------------------
bool AEyeGiant::PushBody(FVector& Center, float Radius) const
{
	if (FVector::DistSquared(GetActorLocation(), Center) > FMath::Square(6500.f + Radius)) { return false; }
	if (bDead && (!bSlammed || DeadTime > 90.f)) { return false; }
	bool bPushed = false;
	for (const FPart& P : Parts)
	{
		if (!P.Mesh || P.Mesh->Cells.Num() == 0 || P.FallState == 1 || P.FallState == 3) { continue; }
		const FTransform T = P.Mesh->GetComponentTransform();
		FVector L = T.InverseTransformPositionNoScale(Center);
		if (P.Box.ComputeSquaredDistanceToPoint(L) >= Radius * Radius) { continue; }
		const bool bBig = Radius > P.Mesh->Res * 4.f;
		const float Res = P.Mesh->Res * (bBig ? 4.f : 1.f);
		if (bBig && P.CoarseAt != P.Mesh->Cells.Num())
		{
			P.CoarseAt = P.Mesh->Cells.Num();
			P.Coarse.Reset();
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : P.Mesh->Cells) { P.Coarse.Add(FIntVector(C.Key.X >> 2, C.Key.Y >> 2, C.Key.Z >> 2)); }
		}
		const FIntVector A(FMath::FloorToInt((L.X - Radius) / Res), FMath::FloorToInt((L.Y - Radius) / Res), FMath::FloorToInt((L.Z - Radius) / Res));
		const FIntVector B(FMath::FloorToInt((L.X + Radius) / Res), FMath::FloorToInt((L.Y + Radius) / Res), FMath::FloorToInt((L.Z + Radius) / Res));
		bool bPart = false;
		for (int32 x = A.X; x <= B.X; ++x) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 z = A.Z; z <= B.Z; ++z)
		{
			const FIntVector C(x, y, z);
			if (bBig ? !P.Coarse.Contains(C) : !P.Mesh->Cells.Contains(C)) { continue; }
			const FVector Lo = FVector(C) * Res, Hi = Lo + FVector(Res);
			const FVector Cl(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
			FVector D = L - Cl;
			const float Dist = D.Size();
			if (Dist >= Radius) { continue; }
			if (Dist < UE_KINDA_SMALL_NUMBER)
			{
				// il centro e' dentro: fuori dalla faccia piu' vicina di TUTTA la parte (non del cubetto)
				const FVector O = L - P.Box.GetCenter(), E = P.Box.GetExtent();
				const FVector In(E.X - FMath::Abs(O.X), E.Y - FMath::Abs(O.Y), E.Z - FMath::Abs(O.Z));
				const int32 Ax = In.X <= In.Y && In.X <= In.Z ? 0 : (In.Y <= In.Z ? 1 : 2);
				const float Sg = O[Ax] >= 0.f ? 1.f : -1.f;
				L[Ax] = Sg > 0.f ? Hi[Ax] + Radius : Lo[Ax] - Radius;
			}
			else { L = Cl + D / Dist * Radius; }
			bPart = true;
		}
		if (bPart) { Center = T.TransformPositionNoScale(L); bPushed = true; }
	}
	return bPushed;
}

// ---------------------------------------------------------------------------
// PROVA -EyeColossiTest: i tre colossi in fila; foto davanti e dietro, i raggi dei fucili li colpiscono, si passa attraverso?,
// una zampa e un braccio staccati, occhi spenti, si guida (cammina, spara), si scende, crolla. Si chiude da solo.
// ---------------------------------------------------------------------------
void AEyeGiant::ColossiTest(UObject* Ctx, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static TWeakObjectPtr<AEyeGiant> G[3];
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Fwd, Right, Base, Start;
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
	AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
	if (!P || !VW || !P->IsReady()) { return; }
	T += Dt;
	static float Worst = 0.f;
	static double Clock = 0.0, Sum = 0.0;
	static int32 Frames = 0;
	const double Now = FPlatformTime::Seconds();
	const float Real = Clock > 0.0 ? float(Now - Clock) : 0.f;
	Clock = Now;
	Worst = FMath::Max(Worst, Real);
	if (Frames++ == 0) { Sum = 0.0; }
	Sum += Real;
	auto Ground = [VW](FVector V) { V.Z = VW->GroundZ(V); return V; };
	auto Look = [&](const FVector& From, const FVector& At) { if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } } };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeColossi_%s"), N), true, false); };
	static const TCHAR* L[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
	auto HitAt = [&](AEyeGiant* Gi, int32 Part, float Dmg)
	{
		const FPart& Pt = Gi->Parts[Part];
		if (Pt.bGone || Pt.Mesh->Cells.Num() == 0) { return; }
		int32 N = FMath::RandRange(0, Pt.Mesh->Cells.Num() - 1);
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : Pt.Mesh->Cells)
		{
			if (N-- > 0) { continue; }
			FPointDamageEvent Ev;
			Ev.HitInfo.ImpactPoint = Pt.Mesh->GetComponentTransform().TransformPosition((FVector(C.Key) + 0.5f) * Pt.Mesh->Res);
			Gi->TakeDamage(Dmg, Ev, nullptr, P);
			return;
		}
	};
	if (Step == 0 && T > 9.f)
	{
		Fwd = P->GetActorForwardVector().GetSafeNormal2D();
		Right = FVector::CrossProduct(FVector::UpVector, Fwd);
		Base = P->GetActorLocation() + Fwd * 9000.f;
		for (int32 f = 0; f < 3; ++f) { G[f] = SpawnAt(W, Ground(Base + Right * (f - 1) * 10500.f), (-Fwd).Rotation().Yaw, f); }
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		Step = 1;
		Frames = 0;
		Worst = 0.f;
		GTestStill = true;
		return;
	}
	if (Step == 0) { return; }
	P->Heal(1000.f);
	if (Step >= 1 && Step <= 6 && T > 11.f)
	{
		// due foto a testa: davanti e dietro
		const int32 f = (Step - 1) / 2;
		const bool bBack = (Step - 1) % 2 == 1;
		if (AEyeGiant* Gi = G[f].Get())
		{
			const FVector C = Gi->GetActorLocation() + FVector(0.f, 0.f, f == 2 ? 1300.f : 2300.f), F = Gi->GetActorForwardVector(), Rt = Gi->GetActorRightVector();
			Look(C + F * (bBack ? -4800.f : 5600.f) + Rt * (bBack ? 2600.f : -2200.f) + FVector(0.f, 0.f, bBack ? 1800.f : (f == 2 ? 300.f : -700.f)), C);
			if (T > 13.f + Step * 1.5f)
			{
				Shot(*FString::Printf(TEXT("%s_%s"), L[f], bBack ? TEXT("dietro") : TEXT("davanti")));
				if (!bBack)
				{
					FHitResult H;
					const FVector E = Gi->GetEyePoint(), From = E + F * 5000.f;
					const bool bHit = W->LineTraceSingleByChannel(H, From, E - F * 1000.f, ECC_Visibility);
					int32 In = 0, Out = 0;
					for (const FPart& Pt : Gi->Parts)
					{
						FVector Q = Pt.Mesh->GetComponentTransform().TransformPosition(Pt.Box.GetCenter());
						for (int32 n = 0; n < 6; ++n) { if (!Gi->PushBody(Q, 40.f)) { break; } }
						FVector Q2 = Q;
						if (Gi->PushBody(Q2, 39.f)) { ++In; } else { ++Out; }
					}
					UE_LOG(LogTemp, Display, TEXT("EyeColossi: %s alto %.0f m; un colpo all'occhio prende %s (%.1f m prima dell'occhio); da dentro si esce in %d parti, dentro resta %d; ha camminato %.0f m"), Gi->NameOf(f),
						Gi->GetComponentsBoundingBox(true).GetSize().Z / 100.f, bHit && H.GetActor() == Gi ? TEXT("LUI") : TEXT("ALTRO"), FVector::Dist(H.ImpactPoint, E) / 100.f, Out, In, FVector::Dist2D(Gi->GetActorLocation(), Base + Right * (f - 1) * 10500.f) / 100.f);
				}
				++Step;
			}
		}
		else { ++Step; }
	}
	else if (Step == 7)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeColossi: tre insieme, fotogramma peggiore %.0f ms (con le foto), media %.1f ms"), Worst * 1000.f, float(Sum / FMath::Max(1, Frames)) * 1000.f);
		GTestStill = false;
		// una zampa al ragno, un braccio al rosso (il sinistro): quanti colpi da 40 servono
		int32 N1 = 0, N2 = 0;
		if (AEyeGiant* V = G[2].Get()) { while (N1 < 400 && !V->Parts[SLeg].bGone) { HitAt(V, SLeg, 40.f); ++N1; } }
		if (AEyeGiant* R = G[0].Get()) { while (N2 < 400 && !R->Parts[BArm + BSide].bGone) { HitAt(R, BArm + BSide, 40.f); ++N2; } }
		UE_LOG(LogTemp, Display, TEXT("EyeColossi: zampa staccata con %d colpi, braccio con %d; crollati %d %d"), N1, N2, G[2].IsValid() && G[2]->bDead ? 1 : 0, G[0].IsValid() && G[0]->bDead ? 1 : 0);
		Start.X = T;
		Step = 8;
	}
	else if (Step == 8 || Step == 9)
	{
		AEyeGiant* Gi = G[Step == 8 ? 2 : 0].Get();
		if (Gi) { const FVector C = Gi->GetActorLocation() + FVector(0.f, 0.f, 1500.f); Look(C + Gi->GetActorForwardVector() * 5200.f + Gi->GetActorRightVector() * (Step == 8 ? 3000.f : -3000.f), C); }
		if (T > Start.X + (Step == 8 ? 1.3f : 2.6f)) { Shot(Step == 8 ? TEXT("V_zampa") : TEXT("R_braccio")); ++Step; }
	}
	else if (Step == 10 && T > Start.X + 3.2f)
	{
		// gli occhi del rosso spenti, poi lo si guida
		AEyeGiant* R = G[0].Get();
		if (!R) { FPlatformMisc::RequestExit(false); return; }
		int32 N = 0;
		while (N < 300 && !R->bOff && !R->bDead)
		{
			for (const FIntVector& V : R->Parts[Chest].Eyes)
			{
				FPointDamageEvent Ev;
				Ev.HitInfo.ImpactPoint = R->Parts[Chest].Mesh->GetComponentTransform().TransformPosition((FVector(V) + 0.5f) * R->Parts[Chest].Mesh->Res);
				R->TakeDamage(40.f, Ev, nullptr, P);
				break;
			}
			++N;
		}
		UE_LOG(LogTemp, Display, TEXT("EyeColossi: occhio spento con %d colpi (spento %d, vita %.2f)"), N, R->bOff ? 1 : 0, R->GetHealth());
		PC->SetViewTarget(P);
		R->Pilot = P;
		P->SetRiding(true);
		Start = FVector(R->GetActorLocation().X, R->GetActorLocation().Y, T);
		GTestWalk = true;
		Step = 11;
	}
	else if (Step == 11)
	{
		AEyeGiant* R = G[0].Get();
		if (R) { P->SetView(R->Heading, -8.f); }
		if (R && T > Start.Z + 4.f)
		{
			Shot(TEXT("guida"));
			UE_LOG(LogTemp, Display, TEXT("EyeColossi: guidato %d, ha camminato %.0f m"), R->Pilot.IsValid() ? 1 : 0, FVector::Dist2D(Start, R->GetActorLocation()) / 100.f);
			GTestWalk = false;
			GTestFire = true;
			Step = 12;
		}
	}
	else if (Step == 12 && T > Start.Z + 5.5f)
	{
		Shot(TEXT("guida_spara"));
		GTestFire = false;
		Step = 13;
	}
	else if (Step == 13 && T > Start.Z + 6.2f)
	{
		AEyeGiant* R = G[0].Get();
		if (R) { R->LeavePilot(false); UE_LOG(LogTemp, Display, TEXT("EyeColossi: sceso, a cavallo %d, testa visibile %d"), P->IsRiding() ? 1 : 0, R->Parts[Head].Mesh->GetVisibleFlag() ? 1 : 0); }
		int32 N1 = 0, N2 = 0;
		if (AEyeGiant* V = G[2].Get()) { while (N1 < 900 && !V->bDead) { HitAt(V, SLeg + 2 * (N1 % 8), 40.f); ++N1; } }
		if (AEyeGiant* O = G[1].Get()) { while (N2 < 400 && !O->bDead) { HitAt(O, BLeg + 1, 40.f); ++N2; } }
		UE_LOG(LogTemp, Display, TEXT("EyeColossi: ragno crollato con altri %d colpi alle zampe, angelo con %d allo stinco"), N1, N2);
		Start.X = T;
		Step = 14;
	}
	else if (Step >= 14 && Step <= 16)
	{
		static const int32 Who[3] = { 2, 1, 1 };
		static const float When[3] = { 1.5f, 2.6f, 6.f };
		static const TCHAR* Nm[3] = { TEXT("V_crolla"), TEXT("O_crolla"), TEXT("O_a_terra") };
		const int32 i = Step - 14;
		if (AEyeGiant* Gi = G[Who[i]].Get())
		{
			const FVector C = Gi->GetActorLocation() + FVector(0.f, 0.f, 900.f) + (i == 2 ? Gi->GetActorForwardVector().GetSafeNormal2D() * 1500.f : FVector::ZeroVector);
			Look(C - Fwd * 6500.f + Right * (i == 0 ? -3000.f : 3500.f) + FVector(0.f, 0.f, 1800.f), C);
		}
		if (T > Start.X + When[i]) { Shot(Nm[i]); ++Step; }
	}
	else if (Step == 17 && T > Start.X + 7.f) { UE_LOG(LogTemp, Display, TEXT("EyeColossi: fine")); FPlatformMisc::RequestExit(false); Step = 18; }
}
