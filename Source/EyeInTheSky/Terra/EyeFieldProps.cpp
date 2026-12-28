// EYE IN THE SKY - (Claude di Simo) gli oggetti da campo di battaglia: vedi EyeFieldProps.h
#include "Terra/EyeFieldProps.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeClassKit.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	TWeakObjectPtr<AEyeFieldProps> GField;
	constexpr float ShowIn = 9000.f, ShowOut = 10500.f, PlaceNear = 11000.f, DropFar = 16000.f, Regrow = 150.f;
	constexpr float SilkR = 620.f, BellR = 1500.f, FlashR = 1600.f, ArmR = 1300.f, FireR = 600.f, PowerR = 6000.f;
	constexpr int32 GFieldSlots = 6;
	const TCHAR* const GFieldNames[15] = { TEXT("R_Barricata"), TEXT("R_Generatore"), TEXT("R_Braccio"), TEXT("R_Bobina"), TEXT("R_Gru"),
		TEXT("O_Muro"), TEXT("O_Braciere"), TEXT("O_Campana"), TEXT("O_Angelo"), TEXT("O_Reliquiario"),
		TEXT("V_Costole"), TEXT("V_Sacche"), TEXT("V_Bozzolo"), TEXT("V_Colonna"), TEXT("V_Funghi") };
	const int32 GFieldParts[15] = { 3, 4, 3, 3, 4, 3, 2, 2, 5, 3, 5, 5, 2, 2, 5 };
	const float GFieldLife[15][5] = {
		{ 220, 260, 220, 0, 0 }, { 280, 110, 70, 70, 0 }, { 300, 160, 120, 0, 0 }, { 200, 130, 90, 0, 0 }, { 520, 75, 75, 75, 0 },
		{ 480, 260, 260, 0, 0 }, { 220, 160, 0, 0, 0 }, { 700, 160, 0, 0, 0 }, { 420, 90, 140, 140, 90 }, { 320, 110, 120, 0, 0 },
		{ 190, 190, 210, 190, 190 }, { 260, 50, 50, 50, 50 }, { 280, 130, 0, 0, 0 }, { 260, 160, 0, 0, 0 }, { 200, 70, 60, 60, 60 } };
	const FLinearColor GFieldChips[3] = { FLinearColor(0.17f, 0.09f, 0.07f), FLinearColor(0.74f, 0.72f, 0.66f), FLinearColor(0.19f, 0.23f, 0.09f) };
	const FLinearColor GFieldGlow[3] = { FLinearColor(1.f, 0.45f, 0.12f), FLinearColor(1.f, 0.86f, 0.5f), FLinearColor(0.5f, 1.f, 0.2f) };
	const FVector GFieldCaps[4] = { FVector(0, 0, 186), FVector(68, -58, 112), FVector(-54, -70, 82), FVector(30, 78, 132) };

	int32 FieldIdOf(const AEyeSurvivor* S) { const APlayerState* P = S ? S->GetPlayerState() : nullptr; return P ? P->GetPlayerId() : -1; }
	void FieldSay(const UObject* Ctx, const TCHAR* N, const FVector& At, float V, float P, float R = 5000.f) { if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(N, At, V, P * FMath::FRandRange(0.94f, 1.06f), R); } }
}

AEyeFieldProps::AEyeFieldProps()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(20.f);
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

void AEyeFieldProps::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEyeFieldProps, Items);
}

void AEyeFieldProps::Ensure(UObject* Ctx)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || EyeNet::IsClient(Ctx) || Get(Ctx)) { return; }
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	W->SpawnActor<AEyeFieldProps>(AEyeFieldProps::StaticClass(), FTransform::Identity, SP);
}

AEyeFieldProps* AEyeFieldProps::Get(const UObject* Ctx)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeFieldProps* F = GField.Get();
	return F && F->GetWorld() == W ? F : nullptr;
}

void AEyeFieldProps::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GField.Get() == this) { GField.Reset(); }
	Super::EndPlay(Reason);
}

int32 AEyeFieldProps::PartsOf(uint8 Kind) { return Kind < NumKinds ? GFieldParts[Kind] : 0; }
float AEyeFieldProps::Tough(uint8 Kind, int32 Part) { return GFieldLife[Kind][Part]; }
FTransform AEyeFieldProps::Frame(const FEyeFieldItem& I) { return FTransform(FRotator(0.f, 90.f * I.Turn, 0.f), FVector(I.At)); }

// ----------------------------------------------------------------------
// Le forme: le scatole che fermano corpi e colpi (attorno al modello, non attorno al vuoto fra un pezzo e l'altro)
// ----------------------------------------------------------------------
void AEyeFieldProps::Shapes(uint8 Kind, int32 Part, TArray<FBox>& Out)
{
	auto B = [&Out](float X0, float X1, float Y0, float Y1, float Z0, float Z1) { Out.Add(FBox(FVector(X0, Y0, Z0), FVector(X1, Y1, Z1))); };
	const int32 K = Kind * 8 + Part;
	switch (K)
	{
	case Arm * 8: B(-77, 77, -77, 77, 0, 26); B(-52, 52, -52, 52, 26, 108); return;
	case Coil * 8: B(-65, 65, -65, 65, 0, 22); B(-24, 24, -24, 24, 22, 236); return;
	case Crane * 8: B(-75, 75, -75, 75, 0, 30); B(-30, 30, -30, 30, 30, 500); B(-122, 331, -24, 24, 490, 540); return;
	case Brazier * 8: B(-58, 58, -58, 58, 0, 17); B(-46, 46, -46, 46, 17, 128); return;
	case Bell * 8 + 1:
	{
		static const float St[5][3] = { { -86, -60, 48 }, { 74, 82, 40 }, { -40, 104, 34 }, { 96, -44, 30 }, { -104, 30, 36 } };
		for (const float* S : St) { B(S[0] - S[2] * 0.5f, S[0] + S[2] * 0.5f, -S[1] - S[2] * 0.5f, -S[1] + S[2] * 0.5f, 0, S[2] * 0.6f); }
		return;
	}
	case Angel * 8: B(-75, 75, -75, 75, 0, 48); B(-46, 46, -50, 50, 48, 288); return;
	case Sacs * 8: B(-92, 92, -95, 95, 0, 16); return;
	case Cocoon * 8: B(-30, 30, -120, -62, 0, 190); B(-30, 30, 62, 120, 0, 190); B(-20, 20, -100, 100, 190, 266); return;
	case Silk * 8: B(-62, 62, -62, 62, 0, 34); B(-38, 38, -38, 38, 34, 230); return;
	case Silk * 8 + 1: B(-36, 36, -36, 36, 224, 370); B(-72, 72, -72, 72, 370, 430); return;
	case Shrooms * 8: B(-88, 92, -92, 88, 0, 13); B(-18, 18, -18, 18, 13, 176); for (int32 i = 1; i < 4; ++i) { B(GFieldCaps[i].X - 12, GFieldCaps[i].X + 12, GFieldCaps[i].Y - 12, GFieldCaps[i].Y + 12, 13, GFieldCaps[i].Z - 6); } return;
	default: break;
	}
	if (Kind == Barricade)
	{
		// la lastra, e dietro i cavalletti fino a mezza altezza
		const float Y = -105.f * (Part - 1), H = Part == 0 ? 126.f : (Part == 1 ? 142.f : 116.f);
		B(-24, 26, Y - 54, Y + 54, 0, H); B(-72, -24, Y - 44, Y + 44, 0, 58);
		return;
	}
	if (UStaticMesh* M = EyeAssets::CloseBody(*FString::Printf(TEXT("CB_%s_%d"), GFieldNames[Kind], Part + 1)))
	{
		FBox Bx = M->GetBoundingBox();
		const FVector C = Bx.GetCenter(), E = Bx.GetExtent() * FVector(0.93, 0.93, 1.0);
		Bx = FBox(C - E, C + E);
		Bx.Min.Z = FMath::Max(Bx.Min.Z, 0.0);
		Out.Add(Bx);
	}
}

const AEyeFieldProps::FBody2& AEyeFieldProps::Body(const FEyeFieldItem& I)
{
	if (const FBody2* B = Bodies.Find(I.Id)) { return *B; }
	FBody2& N = Bodies.Add(I.Id);
	const FTransform X = Frame(I);
	for (int32 p = 0; p < PartsOf(I.Kind); ++p)
	{
		TArray<FBox> L;
		Shapes(I.Kind, p, L);
		for (const FBox& B : L) { FSolid& S = N.Solids.AddDefaulted_GetRef(); S.Box = B.TransformBy(X); S.Part = (uint8)p; }   // a quarti di giro la scatola resta dritta
	}
	return N;
}

int32 AEyeFieldProps::Ray(const UObject* Ctx, const FVector& Start, const FVector& Dir, float& Best, int32 Side)
{
	AEyeFieldProps* F = Get(Ctx);
	int32 Hit = -1;
	if (!F) { return Hit; }
	for (const FEyeFieldItem& I : F->Items)
	{
		if ((I.Kind == Ribs && Side == EyeFaction::Fnord) || I.Kind >= NumKinds) { continue; }
		const FVector To = FVector(I.At) + FVector(0, 0, 200) - Start;
		const double Along = FMath::Clamp(FVector::DotProduct(To, Dir), 0.0, (double)Best);
		if ((To - Dir * Along).SizeSquared() > FMath::Square(620.0)) { continue; }
		for (const FSolid& S : F->Body(I).Solids)
		{
			if (I.Broken & (1 << S.Part)) { continue; }
			double T0 = 0.0, T1 = Best;
			for (int32 a = 0; a < 3 && T0 <= T1; ++a)
			{
				if (FMath::Abs(Dir[a]) < 1e-6) { if (Start[a] < S.Box.Min[a] || Start[a] > S.Box.Max[a]) { T1 = -1.0; } continue; }
				double A = (S.Box.Min[a] - Start[a]) / Dir[a], B = (S.Box.Max[a] - Start[a]) / Dir[a];
				if (A > B) { Swap(A, B); }
				T0 = FMath::Max(T0, A); T1 = FMath::Min(T1, B);
			}
			if (T0 <= T1 && T0 > 0.0 && T0 < Best) { Best = T0; Hit = I.Id * 8 + S.Part; }
		}
	}
	return Hit;
}

bool AEyeFieldProps::Push(const UObject* Ctx, FVector& Center, float Radius)
{
	AEyeFieldProps* F = Get(Ctx);
	bool bAny = false;
	if (!F) { return bAny; }
	for (const FEyeFieldItem& I : F->Items)
	{
		if (I.Kind >= NumKinds || FVector::DistSquared2D(I.At, Center) > FMath::Square(520.0 + Radius)) { continue; }
		for (const FSolid& S : F->Body(I).Solids)
		{
			if (I.Broken & (1 << S.Part)) { continue; }
			const FVector Q = S.Box.GetClosestPointTo(Center), D = Center - Q;
			const double L = D.SizeSquared();
			if (L >= Radius * Radius) { continue; }
			bAny = true;
			if (L > 1.0)
			{
				Center = Q + D / FMath::Sqrt(L) * Radius;
				// di faccia: si scivola verso il lato piu' vicino, cosi' chi ci cammina contro ci gira attorno
				if (!Cast<AEyeSurvivor>(Ctx) && FMath::Abs(D.Z) < 5.0)
				{
					const FVector M = S.Box.GetCenter();
					if (FMath::Abs(D.X) > FMath::Abs(D.Y)) { Center.Y += Center.Y >= M.Y ? 5.0 : -5.0; } else { Center.X += Center.X >= M.X ? 5.0 : -5.0; }
				}
				continue;
			}
			const double X0 = Center.X - S.Box.Min.X, X1 = S.Box.Max.X - Center.X, Y0 = Center.Y - S.Box.Min.Y, Y1 = S.Box.Max.Y - Center.Y;
			const double M = FMath::Min(FMath::Min(X0, X1), FMath::Min(Y0, Y1));
			if (M == X0) { Center.X = S.Box.Min.X - Radius; }
			else if (M == X1) { Center.X = S.Box.Max.X + Radius; }
			else if (M == Y0) { Center.Y = S.Box.Min.Y - Radius; }
			else { Center.Y = S.Box.Max.Y + Radius; }
		}
	}
	return bAny;
}

float AEyeFieldProps::DragAt(const UObject* Ctx, const FVector& At, int32 Side)
{
	if (Side == EyeFaction::Fnord) { return 1.f; }
	if (const AEyeFieldProps* F = Get(Ctx))
	{
		for (const FEyeFieldItem& I : F->Items) { if (I.Kind == Silk && !(I.Broken & 3) && FVector::DistSquared2D(I.At, At) < FMath::Square(SilkR) && FMath::Abs(At.Z - I.At.Z) < 330.0) { return 0.5f; } }
	}
	return 1.f;
}

float AEyeFieldProps::Drag(const AEyeSurvivor* S)
{
	const AEyeFieldProps* F = Get(S);
	return F ? DragAt(S, S->GetActorLocation(), S->GetFaction()) * (F->Dizzy > 0.f && !S->IsRemoteCopy() ? 0.4f : 1.f) : 1.f;
}

bool AEyeFieldProps::PowerCut(const UObject* Ctx, const FVector& At, int32 Side)
{
	if (const AEyeFieldProps* F = Get(Ctx))
	{
		for (const FEyeFieldItem& I : F->Items) { if (I.Kind == Generator && I.Side() == Side && (I.Broken & 3) && FVector::DistSquared2D(I.At, At) < FMath::Square(PowerR)) { return true; } }
	}
	return false;
}

// ----------------------------------------------------------------------
// I colpi
// ----------------------------------------------------------------------
void AEyeFieldProps::Chip(const UObject* Ctx, int32 Code, float Damage, const FVector& At)
{
	const AEyeFieldProps* F = Get(Ctx);
	const FEyeFieldItem* I = F ? F->Items.FindByPredicate([Code](const FEyeFieldItem& X) { return X.Id == Code / 8; }) : nullptr;
	if (!I) { return; }
	const int32 Sd = I->Side();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
	{
		FX->Debris(At, GFieldChips[Sd], FMath::Clamp(FMath::RoundToInt(Damage / 8.f), 3, 14), FVector(0, 0, 60), 280.f, 6.f);
		if (Sd == 0) { FX->Sparks(At, FVector::UpVector, 6, GFieldGlow[0], 700.f); }
		else if (I->Kind == Sacs) { FX->Blood(At, FVector::UpVector, 6, 300.f, 1.f, true); }
	}
	FieldSay(Ctx, Sd == 0 ? TEXT("impact_metal") : (Sd == 1 ? TEXT("impact_stone") : TEXT("impact_flesh")), At, 0.6f, 1.f, 3000.f);
}

void AEyeFieldProps::ServerHurt(const UObject* Ctx, int32 Code, float Damage, int32 BySide)
{
	AEyeFieldProps* F = Get(Ctx);
	if (!F || !F->HasAuthority()) { return; }
	const int32 i = F->Items.IndexOfByPredicate([Code](const FEyeFieldItem& X) { return X.Id == Code / 8; });
	if (i >= 0) { F->Hurt(F->Items[i], Code % 8, Damage, BySide); }
}

void AEyeFieldProps::ServerBlast(const UObject* Ctx, const FVector& Center, float Radius, float Damage)
{
	AEyeFieldProps* F = Get(Ctx);
	if (!F || !F->HasAuthority() || Damage <= 0.f) { return; }
	const float Reach = Radius * 1.3f + 30.f;
	for (int32 i = 0; i < F->Items.Num(); ++i)
	{
		if (FVector::DistSquared2D(F->Items[i].At, Center) > FMath::Square(520.f + Reach)) { continue; }
		float Near[MaxParts]; for (float& N : Near) { N = Reach; }
		for (const FSolid& S : F->Body(F->Items[i]).Solids) { Near[S.Part] = FMath::Min(Near[S.Part], FMath::Sqrt((float)S.Box.ComputeSquaredDistanceToPoint(Center))); }
		for (int32 p = 0; p < PartsOf(F->Items[i].Kind); ++p) { if (Near[p] < Reach) { F->Hurt(F->Items[i], p, Damage * 1.6f * (1.f - Near[p] / Reach), -1); } }
	}
}

void AEyeFieldProps::Hurt(FEyeFieldItem& I, int32 Part, float Damage, int32 BySide)
{
	if (Part >= PartsOf(I.Kind) || (I.Broken & (1 << Part)) || Damage <= 0.f) { return; }
	FKeep& K = Keeps.FindOrAdd(I.Id);
	const double Now = GetWorld()->GetTimeSeconds();
	if (I.Kind == Bell && Part == 0 && Now > K.Last + 5.0)
	{
		// la campana suona: chi non e' dei Fedeli resta stordito
		K.Last = Now;
		++I.Beat;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && It->GetSoldierFaction() != EyeFaction::Faithful && !It->IsCelestial() && FVector::Dist(It->GetCenter(), I.At) < BellR) { It->SetSlowed(2.5f); }
		}
		if (AEyeHorde* H = AEyeHorde::Get(this)) { H->FieldTouch(I.At, BellR, -1, EyeFaction::Faithful, 0.f, 2.5f, false); }
	}
	K.HP[Part] -= Damage;
	if (I.Kind != Bell) { K.Last = Now; }
	if (K.HP[Part] <= 0.f) { Break(I, 1 << Part, BySide); }
}

void AEyeFieldProps::Break(FEyeFieldItem& I, uint8 Mask, int32 BySide)
{
	const uint8 All = (1 << PartsOf(I.Kind)) - 1;
	// tolto il pezzo di sotto, cade quello che ci stava sopra
	if ((Mask & 1) && I.Kind != Barricade && I.Kind != Ribs) { Mask = All; }
	if (I.Kind == Coil) { Mask = All; }
	if (I.Kind == Shrine && (Mask & 2)) { Mask |= 4; }
	if (I.Kind == Arm && (Mask & 2)) { Mask |= 4; }
	Mask &= ~I.Broken;
	if (!Mask) { return; }
	I.Broken |= Mask;
	const FVector C = FVector(I.At) + FVector(0, 0, 90);
	const FTransform X = Frame(I);
	// larve e robot ubbidiscono (o cadono) solo adesso: le larve a un giocatore della parte che ha rotto, il piu' vicino
	if (I.Kind == Cocoon && (Mask & 2))
	{
		TArray<AEyeSurvivor*> Men;
		EyeNet::Survivors(this, Men);
		double Near = FMath::Square(9000.0);
		I.By = -1;
		for (const AEyeSurvivor* S : Men)
		{
			const double D = S ? FVector::DistSquared(S->GetActorLocation(), I.At) : 1e18;
			if (S && !S->IsDead() && (BySide < 0 || S->GetFaction() == BySide) && D < Near) { Near = D; I.By = FieldIdOf(S); }
		}
	}
	if (I.Kind == Coil) { Zap(C); }
	if (I.Kind == Crane)
	{
		for (int32 p = 1; p < 4; ++p) { if (Mask & (1 << p)) { Drops.Add({ X.TransformPosition(FVector(30.f + 90.f * p, 0.f, 80.f)), 0.72f }); } }
	}
	if (I.Kind == Sacs)
	{
		static const FVector Bags[4] = { FVector(-20, 44, 5), FVector(-26, -44, 5), FVector(46, -6, 5), FVector(-14, -2, 5) };
		for (int32 p = 1; p < 5; ++p)
		{
			if (!(Mask & (1 << p))) { continue; }
			AEyeHorde::Blast(this, C, 170.f, 40.f, this);
			// la pozza: dalla parte della sacca, sul terreno
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { const FVector Out = X.TransformPosition(Bags[p - 1] * FVector(3.4, 3.4, 1)); D->SpillAcid(Out, FVector::UpVector, 190.f, 16.f, this, BySide >= 0 ? BySide : EyeFaction::Fnord, false); }
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeCampo: %s (%d) perde i pezzi %d, rotti %d, da %d"), GFieldNames[I.Kind], (int32)I.Id, (int32)Mask, (int32)I.Broken, BySide);
}

/** La bobina scoppia: la scossa prende tutti, di chiunque siano. */
void AEyeFieldProps::Zap(const FVector& At)
{
	constexpr float R = 700.f;
	EyeImpact::FScope Blow(EyeImpact::Shell, 0.8f, FVector::UpVector);
	AEyeHorde::Blast(this, At, R * 0.45f, 130.f, this);
	auto Bite = [&](AActor* A, const FVector& P, float D)
	{
		FPointDamageEvent Ev;
		Ev.Damage = D; Ev.ShotDirection = (P - At).GetSafeNormal(); Ev.HitInfo.ImpactPoint = P;
		A->TakeDamage(D, Ev, nullptr, this);
	};
	TArray<AEyeTerraEnemy*> Foes;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist(It->GetCenter(), At) < R) { Foes.Add(*It); } }
	for (AEyeTerraEnemy* E : Foes) { E->SetSlowed(3.f); Bite(E, E->GetCenter(), 90.f); }
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(this, Men);
	for (AEyeSurvivor* S : Men) { if (S && !S->IsDead() && FVector::Dist(S->GetActorLocation() + FVector(0, 0, 90), At) < R * 0.7f) { Bite(S, S->GetActorLocation() + FVector(0, 0, 100), 70.f); } }
	TArray<AEyeVehicle*> Rides;
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && FVector::Dist(It->GetActorLocation(), At) < R) { Rides.Add(*It); } }
	for (AEyeVehicle* V : Rides) { Bite(V, V->GetActorLocation() + FVector(0, 0, 100), 110.f); }
}

// ----------------------------------------------------------------------
// Chi ospita: li posa, li fa lavorare, li fa ricrescere
// ----------------------------------------------------------------------
uint8 AEyeFieldProps::VoxelNow(const FIntVector& V, bool& bWait)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (V.Z < 0) { return 1; }
	if (V.Z >= WorldHeight) { return 0; }
	const uint8 Here = W->GetVoxel(V);
	if (Here != 255) { return Here; }
	// chi ospita e' lontano: il mondo com'e' nato (una colonna per volta)
	const FIntPoint C(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize));
	TArray<uint8>* Col = Far.Find(C);
	if (!Col)
	{
		if (FarLeft <= 0) { bWait = true; return 1; }
		--FarLeft;
		if (Far.Num() > 60) { Far.Reset(); }
		Col = &Far.Add(C);
		Col->SetNumZeroed(ColumnVolume);
		W->GetGen().GenerateColumn(C.X, C.Y, Col->GetData());
	}
	return (*Col)[Idx(V.X - C.X * ChunkSize, V.Y - C.Y * ChunkSize, V.Z)];
}

/** Sotto: terreno pieno e piano; nel suo spazio (e mezzo metro attorno): niente. */
bool AEyeFieldProps::Clear(const FEyeFieldItem& I, float Street, bool& bWait)
{
	const FTransform X = Frame(I);
	const int32 Gz = FMath::RoundToInt(I.At.Z / VoxelSize);
	for (int32 p = 0; p < PartsOf(I.Kind); ++p)
	{
		TArray<FBox> L;
		Shapes(I.Kind, p, L);
		if (!L.Num()) { return false; }
		for (const FBox& B0 : L)
		{
			const FBox B = B0.TransformBy(X).ExpandBy(FVector(Street, Street, 0.0));
			const int32 Z0 = FMath::FloorToInt((B.Min.Z + 1.0) / VoxelSize), Z1 = FMath::FloorToInt((B.Max.Z + 20.0) / VoxelSize);
			for (int32 x = FMath::FloorToInt(B.Min.X / VoxelSize); x <= FMath::FloorToInt(B.Max.X / VoxelSize); ++x)
			for (int32 y = FMath::FloorToInt(B.Min.Y / VoxelSize); y <= FMath::FloorToInt(B.Max.Y / VoxelSize); ++y)
			{
				if (Z0 <= Gz && (VoxelNow(FIntVector(x, y, Gz - 1), bWait) == 0 || bWait)) { return false; }
				for (int32 z = FMath::Max(Z0, Gz); z <= Z1; ++z) { if (VoxelNow(FIntVector(x, y, z), bWait) != 0 || bWait) { return false; } }
			}
		}
	}
	return true;
}

bool AEyeFieldProps::Place(int32 Point, int32 Side, uint8 Kind, int32 Try, bool& bWait)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	const EyeConquest::FPoint& Pt = L->Points[Point];
	FRandomStream Rg((int32)Hash3(Point, Try, Kind, 0x5151u));
	const FVector Mid = Pt.BarracksFeet();
	const float Ang = Rg.FRandRange(0.f, 2.f * PI), R = Pt.Half + Rg.FRandRange(380.f, 700.f + 55.f * FMath::Min(Try, 60));
	const FVector Way(FMath::Cos(Ang), FMath::Sin(Ang), 0.f);
	// il davanti guarda fuori, verso chi attacca; in piano sta giusto in mezzo ai blocchi
	FEyeFieldItem I;
	I.Kind = Kind; I.Point = (int16)Point; I.Turn = (uint8)(((FMath::RoundToInt(FMath::RadiansToDegrees(Ang) / 90.f)) % 4 + 4) % 4);
	FVector At = Mid + Way * R;
	FIntVector V = AEyeVoxelWorld::ToVoxel(At);
	V.Z = Pt.Ground + 3;
	while (V.Z > Pt.Ground - 4 && VoxelNow(V, bWait) == 0) { if (bWait) { return false; } --V.Z; }
	if (bWait || V.Z >= Pt.Ground + 3 || V.Z <= Pt.Ground - 4) { return false; }
	I.At = FVector(V.X * VoxelSize, V.Y * VoxelSize, (V.Z + 1) * VoxelSize);
	const FVector P = I.At;
	if (FVector::Dist2D(P, Pt.Feet()) < 650.f || FVector::Dist2D(P, Pt.BarracksDoor()) < 750.f || Pt.Contains(P)) { return false; }
	if (const AEyeWar* War = AEyeWar::Get(this)) { if (FVector::Dist2D(P, War->GeneratorFeet(Point)) < 550.f || FVector::Dist2D(P, War->FlakYard(Point)) < 450.f) { return false; } }
	// lontano dagli altri oggetti, dai mezzi e da chi gioca
	FBox Mine(ForceInit);
	for (int32 p = 0; p < PartsOf(Kind); ++p) { TArray<FBox> Ls; Shapes(Kind, p, Ls); for (const FBox& B : Ls) { Mine += B.TransformBy(Frame(I)); } }
	Mine = Mine.ExpandBy(140.0);
	for (const FEyeFieldItem& O : Items) { if (FVector::DistSquared2D(O.At, P) < FMath::Square(1500.0)) { for (const FSolid& S : Body(O).Solids) { if (S.Box.Intersect(Mine)) { return false; } } } }
	if (Kind == Silk || Kind == Crane) { for (const FEyeFieldItem& O : Items) { if ((O.Kind == Silk || O.Kind == Crane) && FVector::Dist2D(O.At, P) < 1300.0) { return false; } } }
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (FVector::Dist2D(It->GetActorLocation(), P) < 750.f) { return false; } }
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(this, Men);
	for (const AEyeSurvivor* S : Men) { if (S && FVector::Dist2D(S->GetActorLocation(), P) < 420.f) { return false; } }
	if (!Clear(I, 45.f, bWait)) { return false; }
	I.Id = NextId++;
	if (NextId == 0) { NextId = 1; }
	FKeep& K = Keeps.Add(I.Id);
	for (int32 p = 0; p < MaxParts; ++p) { K.HP[p] = Tough(Kind, p); }
	Items.Add(I);
	return true;
}

void AEyeFieldProps::ServerTick(float Dt)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || !EyeConquest::IsRunning(this)) { return; }
	FarLeft = 1;
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(this, Men);
	Men.RemoveAll([](const AEyeSurvivor* S) { return !S; });
	for (int32 i = Drops.Num() - 1; i >= 0; --i)
	{
		if ((Drops[i].T -= Dt) > 0.f) { continue; }
		const FVector At = Drops[i].At;
		Drops.RemoveAt(i);
		EyeImpact::FScope Blow(EyeImpact::Heavy, 1.f, FVector::DownVector);
		W->DetonateFX(At - FVector(0, 0, 60), 60.f);
		AEyeHorde::Blast(this, At, 130.f, 150.f, this);
		TArray<AActor*> Under;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist2D(It->GetCenter(), At) < 130.f && FMath::Abs(It->GetCenter().Z - At.Z) < 250.f) { Under.Add(*It); } }
		for (AEyeSurvivor* S : Men) { if (!S->IsDead() && FVector::Dist2D(S->GetActorLocation(), At) < 120.f && FMath::Abs(S->GetActorLocation().Z - At.Z) < 250.f) { Under.Add(S); } }
		for (AActor* A : Under) { FPointDamageEvent Ev; Ev.Damage = 120.f; Ev.ShotDirection = FVector::DownVector; Ev.HitInfo.ImpactPoint = At; A->TakeDamage(120.f, Ev, nullptr, this); }
	}
	// --- il lavoro degli oggetti, due volte al secondo ---
	if ((WorkT -= Dt) <= 0.f)
	{
		WorkT = 0.5f;
		AEyeHorde* H = AEyeHorde::Get(this);
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			FEyeFieldItem& I = Items[i];
			const FVector At = I.At;
			if (I.Kind == Arm && !(I.Broken & 7))
			{
				EyeImpact::FScope Good(EyeImpact::Mend, 0.f, FVector::UpVector);
				TArray<AEyeVehicle*> Rides;
				for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && It->GetMechFaction() == I.Side() && It->GetHealth01() < 0.995f && FVector::Dist(It->GetActorLocation(), At) < ArmR) { Rides.Add(*It); } }
				for (AEyeVehicle* V : Rides) { FPointDamageEvent Ev; Ev.Damage = 9.f; Ev.ShotDirection = FVector::UpVector; Ev.HitInfo.ImpactPoint = V->GetActorLocation(); V->TakeDamage(9.f, Ev, nullptr, this); }
				if (H) { H->FieldTouch(At, ArmR, I.Side(), -1, 10.f, 0.f, true); }
			}
			else if (I.Kind == Brazier && !(I.Broken & 3)) { if (H) { H->FieldTouch(At, FireR, I.Side(), -1, 3.f, 0.f, false); } }
			else if (I.Kind == Silk && !(I.Broken & 3))
			{
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->GetSoldierFaction() != EyeFaction::Fnord && It->GetKind() != EEyeEnemyKind::Spider && FVector::Dist2D(It->GetActorLocation(), At) < SilkR && FMath::Abs(It->GetActorLocation().Z - At.Z) < 330.f) { It->SetSlowed(0.7f); } }
			}
			// il terreno sotto non c'e' piu': cade tutto
			const FIntVector Under = AEyeVoxelWorld::ToVoxel(At + FVector(5.0, 5.0, -10.0));
			if (I.Broken != (1 << PartsOf(I.Kind)) - 1 && W->IsGeneratedAt(At) && !W->IsSolid(Under)) { Break(I, (1 << PartsOf(I.Kind)) - 1, -1); }
		}
	}
	if ((ScanT -= Dt) > 0.f) { return; }
	ScanT = 0.12f;
	// --- via quelli lontani da tutti, o di chi non tiene piu' il punto; quelli rotti ricrescono quando nessuno guarda ---
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 i = Items.Num() - 1; i >= 0; --i)
	{
		FEyeFieldItem& I = Items[i];
		if (I.Point < 0) { continue; }   // le prove
		double Near = 1e18;
		for (const AEyeSurvivor* S : Men) { Near = FMath::Min(Near, FVector::Dist2D(S->GetActorLocation(), I.At)); }
		FKeep& K = Keeps.FindOrAdd(I.Id);
		const bool bOld = I.Broken && Near > 3500.0 && Now > K.Last + Regrow;
		const int32 Owner2 = EyeConquest::PointOwner(this, I.Point);   // conteso o dei predoni: restano quelli che c'erano
		if (Near < DropFar && !bOld && (Owner2 == I.Side() || Owner2 < 0 || Owner2 > 2)) { continue; }
		UE_LOG(LogTemp, Display, TEXT("EyeCampo: via %s dal punto %d (lontano %d, da rifare %d, ora di %d)"), GFieldNames[I.Kind], (int32)I.Point, Near < DropFar ? 0 : 1, bOld ? 1 : 0, Owner2);
		Tries.Remove(I.Point * GFieldSlots); for (int32 s = 1; s < GFieldSlots; ++s) { Tries.Remove(I.Point * GFieldSlots + s); }
		Bodies.Remove(I.Id); Keeps.Remove(I.Id);
		Items.RemoveAt(i);
	}
	// --- quelli che mancano attorno a chi gioca: un tentativo per volta ---
	for (int32 p = 0; p < L->Points.Num(); ++p)
	{
		const FVector Mid = L->Points[p].BarracksFeet();
		if (!Men.ContainsByPredicate([&Mid](const AEyeSurvivor* S) { return FVector::Dist2D(S->GetActorLocation(), Mid) < PlaceNear; })) { continue; }
		const int32 Side = EyeConquest::PointOwner(this, p);
		if (Side < 0 || Side > 2) { continue; }
		int32 Have[5] = { 0, 0, 0, 0, 0 };
		for (const FEyeFieldItem& I : Items) { if (I.Point == p) { ++Have[I.Kind % 5]; } }
		for (int32 s = 0; s < GFieldSlots; ++s)
		{
			// il riparo c'e' due volte
			const int32 Want = s % 5;
			if (Have[Want] > s / 5) { continue; }
			int32& Try = Tries.FindOrAdd(p * GFieldSlots + s);
			if (Try > 160) { continue; }
			bool bWait = false;
			const bool bDone = Place(p, Side, (uint8)(Side * 5 + Want), Try, bWait);
			if (!bWait) { ++Try; }
			if (bDone) { UE_LOG(LogTemp, Display, TEXT("EyeCampo: %s al punto %d dopo %d tentativi, a %s"), GFieldNames[Side * 5 + Want], p, Try, *FVector(Items.Last().At).ToCompactString()); }
			return;
		}
	}
}

// ----------------------------------------------------------------------
// Ogni computer: i modelli, le luci, i pezzi che volano
// ----------------------------------------------------------------------
void AEyeFieldProps::Build(const FEyeFieldItem& I, FShow& S)
{
	const FTransform X = Frame(I);
	auto Add = [&](UStaticMesh* M)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(Base);
		if (M) { C->SetStaticMesh(M); }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetWorldTransform(X);
		C->LDMaxDrawDistance = ShowOut;
		return C;
	};
	for (int32 p = 0; p < PartsOf(I.Kind); ++p)
	{
		UStaticMeshComponent* C = Add(EyeAssets::CloseBody(*FString::Printf(TEXT("CB_%s_%d"), GFieldNames[I.Kind], p + 1)));
		C->RegisterComponent();
		C->SetVisibility(!(I.Broken & (1 << p)));
		S.Parts.Add(C);
	}
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (I.Kind == Silk && W)
	{
		// i fili: dalla corona a terra; se in mezzo c'e' un muro si attaccano li'
		for (int32 k = 0; k < 8; ++k)
		{
			const FVector D = FRotator(0.f, 45.f * k + 22.f, 0.f).Vector(), A = FVector(I.At) + D * 78.f + FVector(0, 0, 404);
			FVector E = FVector(I.At) + D * (SilkR - 40.f);
			E.Z = W->GroundNear(E + FVector(0, 0, 60), 100.f);
			FIntVector V; FVector H, N; float Len = 0.f;
			const float L = (float)FVector::Dist(A, E);
			if (W->Raycast(A, (E - A) / L, L - 6.f, V, H, N, Len)) { E = H; }
			UStaticMeshComponent* C = Add(nullptr);
			EyeAssets::PutShape(C, TEXT("Cylinder"));
			C->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
			const float Cd[6] = { 0.62f, 0.66f, 0.52f, 0.15f, 0.4f, 0.3f };
			for (int32 q = 0; q < 6; ++q) { C->SetCustomPrimitiveDataFloat(q, Cd[q]); }
			C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(E - A).ToQuat(), (A + E) * 0.5, FVector(0.03f, 0.03f, (float)FVector::Dist(A, E) / 100.f)));
			C->SetCastShadow(false);
			C->RegisterComponent();
			C->SetVisibility(!(I.Broken & 3));
			S.Threads.Add(C);
		}
	}
	if (I.Kind == Shrooms || I.Kind == Brazier || I.Kind == Shrine)
	{
		UPointLightComponent* P = NewObject<UPointLightComponent>(this);
		P->SetupAttachment(Base);
		P->SetMobility(EComponentMobility::Movable);
		P->SetWorldLocation(FVector(I.At) + FVector(0, 0, I.Kind == Shrooms ? 150 : 190));
		P->SetIntensityUnits(ELightUnits::Lumens);
		P->SetIntensity(0.f);
		P->SetAttenuationRadius(900.f);
		P->SetCastShadows(false);
		P->SetLightColor(GFieldGlow[I.Side()]);
		P->RegisterComponent();
		S.Lamp = P;
	}
	S.Broken = I.Broken; S.Beat = I.Beat;
}

void AEyeFieldProps::Wipe(FShow& S)
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : S.Parts) { if (C.IsValid()) { C->DestroyComponent(); } }
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : S.Threads) { if (C.IsValid()) { C->DestroyComponent(); } }
	if (S.Lamp.IsValid()) { S.Lamp->DestroyComponent(); }
	S = FShow();
}

/** I pezzi appena rotti volano via (e cadendo vanno in frantumi), e l'oggetto fa quello che sa fare. */
void AEyeFieldProps::Snap(const FEyeFieldItem& I, FShow& S, uint8 Mask)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const int32 Sd = I.Side();
	const FVector At = I.At, C = At + FVector(0, 0, 110);
	for (int32 p = 0; p < S.Parts.Num(); ++p)
	{
		UStaticMeshComponent* M = S.Parts[p].Get();
		if (!(Mask & (1 << p)) || !M) { continue; }
		const FBoxSphereBounds B = M->Bounds;
		const float Sz = (float)B.SphereRadius;
		if (FX) { FX->Debris(B.Origin, GFieldChips[Sd], FMath::Clamp(FMath::RoundToInt(Sz * 0.22f), 10, 44), FVector(0, 0, 180), 480.f, FMath::Clamp(Sz * 0.11f, 6.f, 17.f)); FX->Smoke(B.Origin, 3, Sz * 0.5f, FLinearColor(0.25f, 0.24f, 0.22f), 1.4f, 40.f); }
		const bool bBag = I.Kind == Sacs || (I.Kind == Cocoon && p == 1);
		// quello che sta in alto si stacca intero e cade; le basi e le sacche vanno in frantumi subito
		if (p > 0 && !bBag && Falls.Num() < 24)
		{
			FFall& F = Falls.AddDefaulted_GetRef();
			F.C = M; F.Side = (uint8)Sd; F.Size = Sz; F.Floor = (float)At.Z;
			const bool bHung = I.Kind == Crane;
			F.Vel = bHung ? FVector(0, 0, -20) : FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), 190.f);
			F.Spin = bHung ? FRotator(12.f, 20.f, 8.f) : FRotator(FMath::FRandRange(-110.f, 110.f), FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-110.f, 110.f));
			S.Parts[p] = nullptr;
		}
		else { M->SetVisibility(false); }
	}
	FieldSay(this, Sd == 0 ? TEXT("metal_break") : (Sd == 1 ? TEXT("block_break") : TEXT("impact_flesh")), C, 0.9f, Sd == 1 ? 0.8f : 1.f, 6000.f);
	const bool bNear = Me && !Me->IsDead();
	if (I.Kind == Coil && FX)
	{
		FX->Flash(C, FLinearColor(0.45f, 0.7f, 1.f), 40.f, 2200.f, 0.35f);
		for (int32 k = 0; k < 18; ++k) { const FVector D = FMath::VRand() * FVector(1, 1, 0.5); FX->Beam(C + D * 40.f, C + D * FMath::FRandRange(280.f, 690.f), FLinearColor(0.5f, 0.75f, 1.f), 5.f, FMath::FRandRange(0.12f, 0.4f)); }
		FX->Sparks(C, FVector::UpVector, 60, FLinearColor(0.6f, 0.8f, 1.f), 1300.f);
		FieldSay(this, TEXT("arm_fulminatore"), C, 1.f, 0.6f, 12000.f);
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist(It->GetCenter(), C) < 700.f) { It->PowerReact(AEyeTerraEnemy::R_Shock, 2.5f); } }
		AEyeSurvivor::Shake(this, C, 0.8f, 1800.f);
	}
	else if (I.Kind == Generator && (Mask & 3) && !(S.Broken & 3))
	{
		if (FX) { FX->Fireball(C, 150.f); }
		FieldSay(this, TEXT("explosion_near"), C, 0.7f, 1.1f, 9000.f);
		if (bNear && FVector::Dist(Me->GetActorLocation(), At) < 6000.f) { Me->ShowMessage(TEXT("GENERATORE ROTTO: LE TORRETTE DEI SEGUACI QUI ATTORNO SONO SPENTE"), 3.f, true); }
	}
	else if (I.Kind == Shrine && (Mask & 2))
	{
		if (FX) { FX->Flash(C, FLinearColor(1.f, 0.95f, 0.8f), 90.f, 4000.f, 0.6f); FX->LightShards(C, 60, GFieldGlow[1], 900.f); }
		FieldSay(this, TEXT("arm_sole_tascabile"), C, 1.f, 0.7f, 12000.f);
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist(It->GetCenter(), C) < FlashR * 0.6f) { if (HasAuthority()) { It->SetSlowed(3.f); } It->PowerReact(AEyeTerraEnemy::R_Frozen, 2.f); } }
		if (HasAuthority()) { if (AEyeHorde* H = AEyeHorde::Get(this)) { H->FieldTouch(At, FlashR * 0.6f, -1, -1, 0.f, 3.f, false); } }
		if (bNear)
		{
			// acceca chi e' vicino e lo vede; di spalle molto meno
			const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			const FVector E = Me->GetEye(), To = C - E;
			const float D = (float)To.Size();
			APlayerController* PC = Cast<APlayerController>(Me->GetController());
			if (D < FlashR && PC && PC->PlayerCameraManager && (!W || W->LineOfSight(E, C)))
			{
				const float Face = FMath::Clamp((float)FVector::DotProduct(PC->PlayerCameraManager->GetCameraRotation().Vector(), To / FMath::Max(D, 1.f)) * 0.7f + 0.55f, 0.15f, 1.f);
				PC->PlayerCameraManager->StartCameraFade(Face * FMath::Clamp(1.4f - D / FlashR, 0.3f, 1.f), 0.f, 1.2f + 2.4f * Face, FLinearColor(1.f, 0.97f, 0.88f), false, false);
			}
		}
	}
	else if (I.Kind == Sacs)
	{
		if (FX) { FX->Blood(C, FVector::UpVector, 40, 700.f, 1.f, true); FX->Smoke(C, 5, 90.f, FLinearColor(0.25f, 0.5f, 0.08f, 0.6f), 2.f, 50.f); }
		FieldSay(this, TEXT("hit_acido"), C, 1.f, 0.8f, 6000.f);
		if (!HasAuthority())
		{
			static const FVector Bags[4] = { FVector(-20, 44, 5), FVector(-26, -44, 5), FVector(46, -6, 5), FVector(-14, -2, 5) };
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { for (int32 p = 1; p < 5; ++p) { if (Mask & (1 << p)) { D->SpillAcid(Frame(I).TransformPosition(Bags[p - 1] * FVector(3.4, 3.4, 1)), FVector::UpVector, 190.f, 0.f, this, EyeFaction::Fnord, true); } } }
		}
	}
	else if (I.Kind == Cocoon && (Mask & 2))
	{
		const FVector In = At + FVector(0, 0, 130);
		if (FX) { FX->Blood(In, FVector::UpVector, 36, 520.f, 1.f, true); }
		TArray<AEyeSurvivor*> Men;
		EyeNet::Survivors(this, Men);
		for (AEyeSurvivor* O : Men)
		{
			if (!O || I.By < 0 || FieldIdOf(O) != I.By) { continue; }
			const bool bMine = O == Me;
			for (int32 k = 0; k < 3; ++k) { FEyeClassKit::Larva(O, In, FRotator(0.f, 120.f * k + 15.f * I.Id, 0.f).Vector() * 220.f + FVector(0, 0, 340), bMine ? 95.f : 0.f, bMine); }
			if (bMine) { Me->ShowMessage(TEXT("LE LARVE DEL BOZZOLO COMBATTONO PER TE"), 2.5f, true); }
		}
	}
	for (const TWeakObjectPtr<UStaticMeshComponent>& T : S.Threads) { if (T.IsValid() && (I.Broken & 3)) { T->SetVisibility(false); } }
}

void AEyeFieldProps::Live(const FEyeFieldItem& I, FShow& S, AEyeSurvivor* Me, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector At = I.At;
	const FTransform X = Frame(I);
	const double Far1 = Me ? FVector::Dist(Me->GetActorLocation(), At) : 1e18;
	const bool bTick = (S.Next -= Dt) <= 0.f;
	if (I.Kind == Shrooms)
	{
		// passa qualcuno: i cappelli si chiudono e la luce cala
		if (bTick)
		{
			S.Next = 0.25f;
			bool bWho = false;
			TArray<AEyeSurvivor*> Men;
			EyeNet::Survivors(this, Men);
			for (const AEyeSurvivor* O : Men) { bWho |= O && !O->IsDead() && FVector::Dist(O->GetActorLocation(), At) < 420.f; }
			if (!bWho && Far1 < 5000.0) { for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It && !bWho; ++It) { bWho = !It->IsDead() && FVector::Dist(It->GetActorLocation(), At) < 420.f; } }
			S.Ring = bWho ? 1.f : 0.f;
		}
		const float Was = S.Shut;
		S.Shut = FMath::FInterpTo(S.Shut, S.Ring, Dt, S.Ring > 0.5f ? 9.f : 1.6f);
		if (FMath::Abs(Was - S.Shut) > 0.0005f)
		{
			for (int32 k = 0; k < 4; ++k)
			{
				UStaticMeshComponent* M = S.Parts.IsValidIndex(k + 1) ? S.Parts[k + 1].Get() : nullptr;
				if (!M) { continue; }
				const FVector Sc(FMath::Lerp(1.f, 0.42f, S.Shut), FMath::Lerp(1.f, 0.42f, S.Shut), FMath::Lerp(1.f, 1.35f, S.Shut));
				M->SetWorldTransform(FTransform(FQuat::Identity, GFieldCaps[k] * (FVector::OneVector - Sc), Sc) * X);
			}
		}
		int32 Up = 0;
		for (int32 k = 1; k < 5; ++k) { Up += I.Broken & (1 << k) ? 0 : 1; }
		if (S.Lamp.IsValid()) { S.Lamp->SetIntensity(Far1 < 6000.0 ? 420.f * Up * (1.f - 0.92f * S.Shut) : 0.f); }
		return;
	}
	if (I.Kind == Brazier)
	{
		const bool bLit = !(I.Broken & 3);
		if (S.Lamp.IsValid()) { S.Lamp->SetIntensity(bLit && Far1 < 6000.0 ? 1500.f + 350.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 11.f + I.Id) : 0.f); }
		if (!bLit) { return; }
		if (FX && Far1 < 6000.0 && FMath::FRand() < Dt * 26.f)
		{
			FEyeParticle P;
			P.Pos = At + FVector(FMath::FRandRange(-26.f, 26.f), FMath::FRandRange(-26.f, 26.f), 158.f);
			P.Vel = FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(90.f, 190.f));
			P.Size = FVector(FMath::FRandRange(8.f, 17.f)); P.Life = FMath::FRandRange(0.4f, 0.8f); P.Gravity = 0.f; P.Color = FLinearColor(1.f, 0.72f, 0.28f); P.Emissive = 6.f; P.Flags = EyeFX::Shrink;
			FX->Spawn(P, true);
		}
		if (Me && !Me->IsDead() && Me->GetFaction() == EyeFaction::Faithful && Far1 < FireR && Me->GetHealth() < 100.f)
		{
			Me->Heal(4.f * Dt);
			if (bTick) { S.Next = 0.4f; if (FX) { FX->Beam(At + FVector(0, 0, 165), Me->GetActorLocation() + FVector(0, 0, 90), GFieldGlow[1], 1.6f, 0.3f); } }
		}
		return;
	}
	if (I.Kind == Shrine) { if (S.Lamp.IsValid()) { S.Lamp->SetIntensity(!(I.Broken & 3) && Far1 < 6000.0 ? 1100.f : 0.f); } return; }
	if (I.Kind == Bell)
	{
		if (S.Beat != I.Beat)
		{
			S.Beat = I.Beat; S.Ring = 1.6f;
			FieldSay(this, TEXT("bell"), At + FVector(0, 0, 100), 1.f, 0.5f, 20000.f);
			if (FX) { for (int32 k = 0; k < 40; ++k) { const FVector D = FRotator(0.f, 9.f * k, 0.f).Vector(); FEyeParticle P; P.Pos = At + D * 110.f + FVector(0, 0, 70); P.Vel = D * 1500.f; P.Size = FVector(13.f); P.Life = 0.9f; P.Gravity = 0.f; P.Color = GFieldGlow[1]; P.Emissive = 3.f; P.Flags = EyeFX::Shrink; FX->Spawn(P, true); } }
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->GetSoldierFaction() != EyeFaction::Faithful && !It->IsCelestial() && FVector::Dist(It->GetCenter(), At) < BellR) { It->PowerReact(AEyeTerraEnemy::R_Shock, 2.f); } }
			if (Me && !Me->IsDead() && Me->GetFaction() != EyeFaction::Faithful && Far1 < BellR) { Dizzy = 2.f; AEyeSurvivor::Shake(this, Me->GetActorLocation(), 0.7f, 900.f); Me->ShowMessage(TEXT("LA CAMPANA TI STORDISCE"), 1.6f, true); }
		}
		if (S.Ring > 0.f && S.Parts.Num() && S.Parts[0].IsValid())
		{
			S.Ring = FMath::Max(0.f, S.Ring - Dt);
			S.Parts[0]->SetWorldRotation((X.Rotator() + FRotator(1.1f * S.Ring * FMath::Sin(S.Ring * 42.f), 0.f, 0.8f * S.Ring * FMath::Sin(S.Ring * 37.f))));
		}
		return;
	}
	if (!FX || !bTick || Far1 > 6000.0) { return; }
	S.Next = 0.3f;
	if (I.Kind == Arm && !(I.Broken & 7))
	{
		const FVector Tip = X.TransformPosition(FVector(90, 0, 152));
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			if (It->IsWrecked() || It->GetMechFaction() != I.Side() || It->GetHealth01() > 0.995f || FVector::Dist(It->GetActorLocation(), At) > ArmR) { continue; }
			FX->Beam(Tip, It->GetActorLocation() + FMath::VRand() * 70.f + FVector(0, 0, 110), GFieldGlow[0], 2.2f, 0.32f);
			FX->Sparks(Tip, FVector::DownVector, 6, GFieldGlow[0], 420.f);
		}
	}
	else if (I.Kind == Coil && !I.Broken && FMath::FRand() < 0.6f)
	{
		const FVector A = At + FVector(0, 0, 268), D = FMath::VRand();
		FX->Beam(A + D * 32.f, A + D * 32.f + FMath::VRand() * 60.f, FLinearColor(0.5f, 0.75f, 1.f), 1.6f, 0.12f);
	}
	else if (I.Kind == Generator && (I.Broken & 3) && !(I.Broken & 1)) { FX->Smoke(At + FVector(0, 0, 130), 1, 50.f, FLinearColor(0.08f, 0.08f, 0.08f), 2.f, 90.f); }
}

void AEyeFieldProps::Falling(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = Falls.Num() - 1; i >= 0; --i)
	{
		FFall& F = Falls[i];
		UStaticMeshComponent* C = F.C.Get();
		if (!C) { Falls.RemoveAtSwap(i); continue; }
		F.Vel.Z -= 980.f * 1.4f * Dt;
		// gira attorno al suo centro, non all'origine a terra
		const FVector Mid = C->Bounds.Origin;
		const FQuat Q = FQuat(FRotator(F.Spin.Pitch * Dt, F.Spin.Yaw * Dt, F.Spin.Roll * Dt));
		const FTransform T0 = C->GetComponentTransform();
		C->SetWorldTransform(FTransform(Q * T0.GetRotation(), Mid + Q.RotateVector(T0.GetLocation() - Mid) + F.Vel * Dt, T0.GetScale3D()));
		const FBox B = C->Bounds.GetBox();
		const FVector Low(B.GetCenter().X, B.GetCenter().Y, B.Min.Z + FMath::Min(20.0, B.GetExtent().Z));
		if (B.Min.Z > F.Floor - 400.f && (!W || !W->IsGeneratedAt(Low) || !W->IsSolid(AEyeVoxelWorld::ToVoxel(Low)))) { continue; }
		// a terra: in frantumi
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(FVector(Low.X, Low.Y, B.Min.Z + 30.0), GFieldChips[F.Side], FMath::Clamp(FMath::RoundToInt(F.Size * 0.3f), 14, 50), FVector(0, 0, 160), 420.f, FMath::Clamp(F.Size * 0.12f, 7.f, 17.f));
			FX->Smoke(Low, 3, F.Size * 0.5f, FLinearColor(0.3f, 0.28f, 0.25f), 1.2f, 30.f);
		}
		FieldSay(this, F.Side == 0 ? TEXT("metal_break") : (F.Side == 1 ? TEXT("impact_stone") : TEXT("impact_flesh")), Low, 0.8f, 0.8f, 5000.f);
		C->DestroyComponent();
		Falls.RemoveAtSwap(i);
	}
}

void AEyeFieldProps::Tick(float Dt)
{
	Super::Tick(Dt);
	GField = this;
	Dt = FMath::Min(Dt, 0.1f);
	Dizzy = FMath::Max(0.f, Dizzy - Dt);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (HasAuthority()) { ServerTick(Dt); }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCampoTest"));
	if (bTest && Me) { Test(Me, Dt); }
	const FVector View = Me ? Me->GetActorLocation() : FVector::ZeroVector;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// quelli spariti dalla lista (o ricresciuti, con un altro numero) e quelli lontani
	for (auto It = Shows.CreateIterator(); It; ++It)
	{
		const uint16 Id = It.Key();
		const FEyeFieldItem* I = Items.FindByPredicate([Id](const FEyeFieldItem& X) { return X.Id == Id; });
		if (I && Me && FVector::Dist2D(I->At, View) < ShowOut) { continue; }
		if (!I) { Bodies.Remove(Id); }
		if (!I && Me && It.Value().Parts.Num() && It.Value().Parts.Last().IsValid() && FVector::Dist(It.Value().Parts.Last()->GetComponentLocation(), View) < 6000.0)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(It.Value().Parts.Last()->GetComponentLocation() + FVector(0, 0, 80), 5, 110.f, FLinearColor(0.35f, 0.33f, 0.3f), 1.6f, 40.f); }
		}
		Wipe(It.Value());
		It.RemoveCurrent();
	}
	for (const FEyeFieldItem& I : Items)
	{
		if (I.Kind >= NumKinds || !Me) { continue; }
		FShow* S = Shows.Find(I.Id);
		if (!S)
		{
			if (FVector::Dist2D(I.At, View) > ShowIn || !W || !W->IsGeneratedAt(I.At)) { continue; }
			S = &Shows.Add(I.Id);
			Build(I, *S);
		}
		if (const uint8 New = I.Broken & ~S->Broken) { Snap(I, *S, New); S->Broken = I.Broken; }
		Live(I, *S, Me, Dt);
	}
	Falling(Dt);
}

// ----------------------------------------------------------------------
// PROVA -EyeCampoTest: i quindici in fila davanti a te, si fotografano, si colpiscono dalla strada vera dei colpi, e si guarda cosa fanno
// ----------------------------------------------------------------------
void AEyeFieldProps::Test(AEyeSurvivor* Me, float Dt)
{
	static int32 St = 0, K = 0;
	static float T = 0.f;
	static FVector O;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	Me->bGodMode = true;
	Me->PhotoHideMe(true);
	T += Dt;
	auto Foto = [](const FString& N) { FScreenshotRequest::RequestScreenshot(TEXT("Campo_") + N, false, false); };
	if (!W) { return; }
	if (St == 0)
	{
		if (T < 25.f) { return; }
		// i posti veri scelti attorno ai punti: quanti, e se dentro ce n'e' uno che tocca un blocco
		int32 Bad = 0, Real = 0;
		for (const FEyeFieldItem& I : Items) { bool bW = false; ++Real; if (!Clear(I, 0.f, bW)) { ++Bad; } }
		UE_LOG(LogTemp, Display, TEXT("EyeCampoTest: %d oggetti posati da soli, %d toccano il mondo"), Real, Bad);
		if (const FEyeFieldItem* I = Items.Num() ? &Items[Items.Num() / 2] : nullptr) { const FVector A = FVector(I->At) + FVector(-900, -700, 520); Me->DebugCamera(true, A, (FVector(I->At) + FVector(0, 0, 100) - A).Rotation()); }
		St = 1; T = 0.f;
	}
	else if (St == 1)
	{
		if (T < 4.f) { return; }
		Foto(TEXT("vero"));
		if (HasAuthority())
		{
			// la fila di prova: su un piano di blocchi in alto
			O = Me->GetActorLocation(); O.X = FMath::GridSnap(O.X, 50.0); O.Y = FMath::GridSnap(O.Y, 50.0);
			int32 Zt = 0;
			for (int32 x = -4; x < 24; ++x) for (int32 y = -14; y < 132; ++y) { Zt = FMath::Max(Zt, FMath::RoundToInt(W->GroundZ(O + FVector(x * 50.f, y * 50.f, 0)) / VoxelSize)); }
			O.Z = (Zt + 4) * VoxelSize;
			for (int32 x = -14; x < 14; ++x) for (int32 y = -14; y < 132; ++y) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(O + FVector(x * 50.f + 5, y * 50.f + 5, -20)), 3); }
			for (int32 k = 0; k < NumKinds; ++k)
			{
				FEyeFieldItem I;
				I.Kind = (uint8)k; I.Turn = 2; I.Id = (uint16)(60000 + k); I.At = O + FVector(k == Crane ? 100.f : 0.f, k * 430.f, 0.f);
				FKeep& Kp = Keeps.Add(I.Id);
				for (int32 p = 0; p < MaxParts; ++p) { Kp.HP[p] = Tough(I.Kind, p); }
				Items.Add(I);
			}
		}
		Me->Teleport(O + FVector(-600, 3000, 20));
		St = 2; K = 0; T = 0.f;
	}
	else if (St == 2)
	{
		// ognuno: una foto intero, un colpo, i pezzi che si rompono, una foto mentre cade
		static int32 Ph = 0;
		static TArray<int32> Got;
		if (K >= NumKinds) { St = 3; T = 0.f; return; }
		FEyeFieldItem* I = Items.FindByPredicate([](const FEyeFieldItem& X) { return X.Id == 60000 + K; });
		if (!I) { if (T > 10.f) { St = 3; } return; }
		const float High = K == Crane ? 300.f : (K == Silk ? 230.f : 110.f);
		const FVector C = FVector(I->At) + FVector(0, 0, High), Cam = C + FVector(K == Crane || K == Silk ? -900.f : -430.f, -170.f, 60.f);
		if (Ph == 0) { Me->Teleport(FVector(I->At) + FVector(-560, 260, 5)); Me->DebugCamera(true, Cam, (C - Cam).Rotation()); Ph = 1; T = 0.f; return; }
		if (Ph == 1 && T > (K == 0 ? 6.f : 1.6f)) { Foto(FString(GFieldNames[K]) + TEXT("_1")); Ph = 2; T = 0.f; return; }
		if (Ph == 2 && T > 0.4f)
		{
			Got.Reset();
			// una griglia di raggi: ogni pezzo deve fermare i colpi, dalla strada vera (RayBarracks, HitBarracks)
			AEyeWar* War = AEyeWar::Get(this);
			const FVector E = FVector(I->At) + FVector(-600, 0, 0);
			for (int32 y = -18; y <= 18; ++y) for (int32 z = 1; z < 56; ++z)
			{
				FVector H; int32 Pt = -1;
				if (War && War->RayBarracks(E + FVector(0, y * 10.f, z * 10.f), FVector::ForwardVector, 1200.f, H, Pt, 0) && (Pt & AEyeWar::FieldBit)) { Got.AddUnique((Pt & ~AEyeWar::FieldBit) % 8); }
			}
			FVector Mid2 = FVector(I->At) + FVector(-20, 0, 60);
			const FVector Was = Mid2;
			if (K == Ribs) { Mid2.Y += 5.f; }
			if (K == Cocoon) { Mid2.Y -= 85.f; }
			const bool bPush = Push(Me, Mid2, 38.f);
			UE_LOG(LogTemp, Display, TEXT("EyeCampoTest: %s, pezzi presi dai raggi %d su %d, spinge fuori %d di %.0f cm"), GFieldNames[K], Got.Num(), PartsOf(K), bPush ? 1 : 0, FVector::Dist(Was, Mid2));
			// un colpo solo, poi il pezzo che conta
			const int32 P = K == Barricade || K == Ribs ? 1 : (K == Bell || K == Wings ? 0 : (K == Angel ? 4 : 1));
			AEyeWar::HitBarracks(this, (I->Id * 8 + P) | AEyeWar::FieldBit, K == Bell ? 40.f : 590.f, C, Me->GetFaction());
			Ph = 3; T = 0.f; return;
		}
		if (Ph == 3 && T > 0.35f) { Foto(FString(GFieldNames[K]) + TEXT("_2")); Ph = 4; T = 0.f; return; }
		if (Ph == 4 && T > 1.6f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCampoTest: %s dopo il colpo: rotti %d, suonata %d, piano %.2f, corrente saltata %d, larve per %d"), GFieldNames[K], (int32)I->Broken, (int32)I->Beat, Drag(Me), PowerCut(this, I->At, 0) ? 1 : 0, I->By);
			for (int32 q = 0; q < 6; ++q) { for (const FSolid& Sd : Body(*I).Solids) { if (!(I->Broken & (1 << Sd.Part))) { ServerBlast(this, Sd.Box.GetCenter(), 60.f, 700.f); break; } } }
			Ph = 5; T = 0.f; return;
		}
		if (Ph == 5 && T > 0.8f) { UE_LOG(LogTemp, Display, TEXT("EyeCampoTest: %s dopo l'esplosione: rotti %d di %d"), GFieldNames[K], (int32)I->Broken, (1 << PartsOf(K)) - 1); Ph = 0; ++K; T = 0.f; }
	}
	else if (T > 2.f) { St = 9; UE_LOG(LogTemp, Display, TEXT("EyeCampoTest: fine")); FPlatformMisc::RequestExit(false); T = -1e6f; }
}
