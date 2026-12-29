// EYE IN THE SKY - (Claude delle costruzioni) IL CROGIOLO VIVO (vedi EyeBaseHeart.h).
#include "Terra/EyeBaseHeart.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeHallKit.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeRain.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "UnrealClient.h"

namespace
{
	constexpr float HeartIn = 9000.f, HeartOut = 11000.f;
	constexpr float HeartWhole = 0.97f;   // uno stampo rotto torna quando gli operai ne hanno rifatti i blocchi
	constexpr double Beat = 14.0;                             // ogni quanto uno stampo fa un robot (secondi)
	const FLinearColor MeltColor(1.f, 0.26f, 0.05f), IronColor(0.05f, 0.048f, 0.05f), SoulColor(1.f, 0.82f, 0.55f), StoneColor(0.42f, 0.41f, 0.40f), GoldColor(0.36f, 0.22f, 0.07f), AcidColor(0.38f, 1.f, 0.14f), MeatColor(0.16f, 0.025f, 0.02f), ShellColor(0.26f, 0.29f, 0.13f), ChitinColor(0.03f, 0.035f, 0.022f);

	FVector S0(const EyeBase::FSite& Si, const EyeHalls::FHeart& H) { return Si.ToWorldPos(H.At + (H.Height < 3.f ? FVector3f(H.Radius, 0.f, 0.f) : FVector3f(0.f, 0.f, H.Height * 0.55f))); }
	float Smooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

float UEyeBaseHeart::Share(const AEyeVoxelWorld* W, const TArray<FIntVector>& Cells)
{
	int32 Have = 0;
	for (const FIntVector& V : Cells) { const uint8 T = W->GetVoxel(V); if (T == 255) { return -1.f; } Have += (T & 0x7F) == EyeTerra::HiddenHull; }
	return Cells.Num() ? Have / (float)Cells.Num() : 0.f;
}

float UEyeBaseHeart::Life(const UObject* Ctx, int32 Point)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W) { return -1.f; }
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	if (!Sites.IsValidIndex(Point)) { return -1.f; }
	const EyeBase::FState St = EyeBase::StateOf(Sites[Point], Point);
	return EyeHalls::IsNew(St.Style, Sites[Point].Size) ? EyeConquest::HeartHP(Ctx, Point) / 100.f : -1.f;
}

void UEyeBaseHeart::Scan(AEyeVoxelWorld* W, const FVector& View)
{
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	for (auto It = Shows.CreateIterator(); It; ++It)
	{
		const EyeBase::FSite& Si = Sites[It.Key()];
		const EyeBase::FState St = EyeBase::StateOf(Si, It.Key());
		if (FVector::Dist2D(Si.ToWorldPos(FVector3f::ZeroVector), View) < HeartOut && !St.bRazed && St.Style == It.Value().Style) { continue; }
		if (AEyeWar* War = AEyeWar::Get(this)) { War->SetHeart(It.Key(), nullptr); }
		if (It.Value().Actor.IsValid()) { It.Value().Actor->Destroy(); }
		It.RemoveCurrent();
	}
	for (int32 p = 0; p < Sites.Num(); ++p)
	{
		const EyeBase::FSite& Si = Sites[p];
		const FVector At = Si.ToWorldPos(FVector3f::ZeroVector);
		if (FVector::DistSquared2D(At, View) > FMath::Square(HeartIn) || Shows.Contains(p)) { continue; }
		const EyeBase::FState St = EyeBase::StateOf(Si, p);
		if (St.bRazed || !EyeHalls::IsNew(St.Style, Si.Size) || !W->IsGeneratedAt(At)) { continue; }
		Build(W, p, St.Style, Shows.Add(p));
		break;   // una alla volta
	}
}

void UEyeBaseHeart::Build(AEyeVoxelWorld* W, int32 Point, int32 Style, FShow& S)
{
	const EyeBase::FSite& Si = EyeBase::Sites(W->GetGen())[Point];
	const EyeHalls::FHeart H = EyeHalls::HeartOf(Style, Si.Size);
	const FRotator Face(0.f, Si.Yaw(), 0.f);
	S.Style = Style;
	S.K = H.Radius / 4.2f;
	S.X = FTransform(Face, Si.ToWorldPos(H.At), FVector(S.K));
	EyeHalls::HeartCells(Style, Si.Size, S.Cells);
	for (FIntVector& V : S.Cells) { V = Si.ToWorld(V); }
	FActorSpawnParameters Sp;
	Sp.ObjectFlags |= RF_Transient;
	AActor* A = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Sp);
	if (!A) { return; }
	S.Actor = A;
	USceneComponent* Root = NewObject<USceneComponent>(A);
	A->SetRootComponent(Root);
	Root->RegisterComponent();
	auto Piece = [&](const TCHAR* Name, const FTransform& X, bool bShadow = true)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
		C->SetupAttachment(Root);
		C->SetStaticMesh(EyeAssets::CloseBody(Name));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // solidi sono i blocchi nascosti
		C->SetCastShadow(bShadow);
		C->SetWorldTransform(X);
		C->RegisterComponent();
		if (!C->GetStaticMesh()) { UE_LOG(LogTemp, Warning, TEXT("EyeCuore: manca il modello %s"), Name); }
		return C;
	};
	TArray<EyeHalls::FCradle> Cr;
	EyeHalls::CradlesOf(Style, Si.Size, Cr);
	if (Style == 1)
	{
		const EyeHalls::FTempleDim D(Si.Size);
		S.K = 1.f;
		S.X = FTransform(Face, Si.ToWorldPos(H.At));
		S.Drop = (D.High + D.R * 0.4f) * 50.f;
		// raggi diversi, stesso centro: girando non si toccano mai (EyeHalls::Check lo misura)
		const float Wide[3] = { D.HaloR() * 50.f / 880.f, (D.HaloR() - 1.7f) * 50.f / 795.f, (D.HaloR() - 2.7f) * 50.f / 745.f };
		const TCHAR* Names[3] = { TEXT("CS_O_Anello_1"), TEXT("CS_O_Anello_2"), TEXT("CS_O_Anello_3") };
		for (int32 i = 0; i < 3; ++i) { S.RingK[i] = Wide[i]; S.Rings[i] = Piece(Names[i], FTransform(Face, S.X.GetLocation(), FVector(Wide[i]))); }
		const TCHAR* Parts[FStatueShow::NumParts] = { TEXT("Statua_Corpo"), TEXT("Statua_Testa"), TEXT("Statua_Occhi"), TEXT("Statua_Braccio"), TEXT("Statua_Braccio"), TEXT("Statua_Ala"), TEXT("Statua_Ala"), TEXT("Statua_Crepe1"), TEXT("Statua_Crepe2"), TEXT("Statua_Crepe3"), TEXT("Anima") };
		for (const EyeHalls::FCradle& C : Cr)
		{
			FStatueShow& Q = S.Statues.AddDefaulted_GetRef();
			EyeHalls::CradleCells(Style, C, Q.Cells);
			for (FIntVector& V : Q.Cells) { V = Si.ToWorld(V); }
			Q.X = FTransform(FRotator(0.f, Si.Yaw() + C.Yaw, 0.f), Si.ToWorldPos(C.At));
			for (int32 k = 0; k < FStatueShow::NumParts; ++k) { Q.Part[k] = Piece(*(FString(TEXT("CS_O_")) + Parts[k]), Q.X, k < FStatueShow::Crack1 && k != FStatueShow::Eyes); }
		}
	}
	else if (Style == 2)
	{
		const TCHAR* Names[QNum] = { TEXT("Regina_Ventre"), TEXT("Regina_Torace"), TEXT("Regina_Testa"), TEXT("Regina_Mand"), TEXT("Regina_Mand"), TEXT("Regina_Braccio"), TEXT("Regina_Braccio"), TEXT("Regina_Braccio"), TEXT("Regina_Braccio"), TEXT("Regina_Lama"), TEXT("Regina_Lama"), TEXT("Regina_Lama"), TEXT("Regina_Lama") };
		for (int32 k = 0; k < QNum; ++k) { S.Queen[k] = Piece(*(FString(TEXT("CS_V_")) + Names[k]), S.X); }
		for (const EyeHalls::FCradle& C : Cr)
		{
			FEggShow& Q = S.Eggs.AddDefaulted_GetRef();
			EyeHalls::CradleCells(Style, C, Q.Cells);
			for (FIntVector& V : Q.Cells) { V = Si.ToWorld(V); }
			Q.X = FTransform(FRotator(0.f, Si.Yaw() + C.Yaw, 0.f), Si.ToWorldPos(C.At));
			Q.Base = Piece(TEXT("CS_V_Uovo_Base"), Q.X);
			for (TWeakObjectPtr<UStaticMeshComponent>& M : Q.Petal) { M = Piece(TEXT("CS_V_Uovo_Petalo"), Q.X); }
			Q.Born = Piece(TEXT("CS_V_Nato"), Q.X);
		}
	}
	else
	{
		S.Foot = Piece(TEXT("CS_R_Crog_Piede"), S.X);
		S.Pot = Piece(TEXT("CS_R_Crog_Vasca"), S.X);
		S.Melt = Piece(TEXT("CS_R_Crog_Fuso"), S.X, false);
		S.Pour = Piece(TEXT("CS_R_Crog_Colata"), S.X, false);
		for (const EyeHalls::FCradle& C : Cr)
		{
			FCradleShow& Q = S.Cradles.AddDefaulted_GetRef();
			EyeHalls::CradleCells(Style, C, Q.Cells);
			for (FIntVector& V : Q.Cells) { V = Si.ToWorld(V); }
			// (chi nasce guarda verso il corridoio dietro lo stampo, non verso il canale)
			Q.X = FTransform(FRotator(0.f, Si.Yaw() + C.Yaw, 0.f), Si.ToWorldPos(C.At + FVector3f(0.f, 0.f, 1.f)));
			Q.Frame = Piece(TEXT("CS_R_Stampo_Telaio"), Q.X);
			Q.Press = Piece(TEXT("CS_R_Stampo_Pressa"), Q.X);
			Q.Body = Piece(TEXT("CS_R_Stampo_Massa"), Q.X);
		}
	}
	UPointLightComponent* L = NewObject<UPointLightComponent>(A);
	L->SetupAttachment(Root);
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Lumens);
	L->SetAttenuationRadius(1500.f);
	L->SetCastShadows(false);
	L->SetLightColor(Style == 2 ? FLinearColor(0.80f, 1.f, 0.58f) : (Style == 1 ? SoulColor : MeltColor));
	L->SetWorldLocation(S.X.TransformPosition(Style == 2 ? FVector(330.f, 0.f, 560.f) : FVector(0.f, 0.f, Style == 1 ? -250.f : 620.f)));
	L->RegisterComponent();
	S.Lamp = L;
	EyeHalls::StacksOf(Style, Si.Size, S.Stacks);
	for (FVector& V : S.Stacks) { V = Si.ToWorldPos(FVector3f(V)); }
	// i cubetti che prendono i colpi: gli stessi blocchi nascosti, un pelo piu' grandi, se no si colpirebbe il blocco
	UEyeBlockMesh* M = NewObject<UEyeBlockMesh>(A);
	M->SetupAttachment(Root);
	M->Res = 50.f;
	M->bGhost = true;
	M->SetHiddenInGame(true);
	M->SetCastShadow(false);
	TArray<FIntVector> Mine;
	EyeHalls::HeartCells(Style, Si.Size, Mine);
	for (const FIntVector& V : Mine) { M->Cells.Add(V, { IronColor, 0.f, 0 }); }
	M->SetWorldTransform(FTransform(Face, Si.ToWorldPos(H.At) - Face.RotateVector(FVector(H.At) * 50.f * 1.04f), FVector(1.04f)));
	M->RegisterComponent();
	M->Rebuild();
	S.Shots = M;
	for (int32 i = 0; Style == 1 && i < 2; ++i)
	{
		UEyeBlockMesh* In = NewObject<UEyeBlockMesh>(A);
		In->SetupAttachment(Root);
		In->Res = 50.f;
		In->bGhost = true;
		In->SetHiddenInGame(true);
		In->SetCastShadow(false);
		const float Rr = (i == 0 ? 795.f : 745.f) * S.RingK[i + 1] / 50.f;
		const int32 E = FMath::CeilToInt(Rr) + 1;
		for (int32 y = -E; y < E; ++y) for (int32 x = -E; x < E; ++x)
		{
			if (FMath::Abs(FMath::Sqrt(FMath::Square(x + 0.5f) + FMath::Square(y + 0.5f)) - Rr) < 0.72f) { In->Cells.Add(FIntVector(x, y, 0), { IronColor, 0.f, 0 }); }
		}
		In->RegisterComponent();
		In->Rebuild();
		S.ShotsIn[i] = In;
	}
	S.bOn = EyeConquest::HeartHP(this, Point) > 0;
	S.Point = Point;
	Look(W, S);
	UE_LOG(LogTemp, Display, TEXT("EyeCuore: crogiolo alla caserma %d, scala %.2f, blocchi suoi %d (interi %.0f%%), stampi %d"), Point, S.K, S.Cells.Num(), S.Left * 100.f, S.Cradles.Num());
}

void UEyeBaseHeart::Smash(const FVector& At, float Size, bool bHeart)
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Debris(At, IronColor, bHeart ? 44 : 20, FVector(0.f, 0.f, 260.f), 620.f, Size);
		FX->Sparks(At, FVector::UpVector, bHeart ? 70 : 26, MeltColor, 1100.f);
		FX->Smoke(At, bHeart ? 8 : 3, 160.f, FLinearColor(0.10f, 0.09f, 0.09f), 3.f, 120.f);
		if (bHeart) { FX->Debris(At, MeltColor, 40, FVector(0.f, 0.f, 420.f), 520.f, 12.f); FX->Flash(At, MeltColor, 40.f, 2600.f, 0.8f); }
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("metal_break"), At, bHeart ? 1.4f : 0.9f, bHeart ? 0.6f : 0.85f, bHeart ? 9000.f : 5000.f); }
}

/** Si rompe, o e' stato rifatto. */
void UEyeBaseHeart::Look(AEyeVoxelWorld* W, FShow& S)
{
	const int32 HP = EyeConquest::HeartHP(this, S.Point);
	if (HP / 100.f < S.Left - 0.004f) { S.Hurt = 1.f; }
	S.Left = HP / 100.f;
	const bool bWas = S.bOn;
	S.bOn = HP > 0;
	if (bWas && !S.bOn) { S.BrokeT = 0.f; if (S.Style == 0) { Smash(S.X.TransformPosition(FVector(0.f, 0.f, 320.f)), 16.f, true); } if (S.Style == 2) { Gore(S.X.TransformPosition(FVector(0.f, 0.f, 330.f)), 1.f, true); Gore(S.X.TransformPosition(FVector(-350.f, 0.f, 220.f)), 1.f, true); } }   // (gli anelli del tempio vanno in pezzi uno dopo l'altro: LiveTemple)
	if (AEyeWar* War = AEyeWar::Get(this)) { War->SetHeart(S.Point, S.bOn ? S.Shots.Get() : nullptr, S.bOn ? S.ShotsIn[0].Get() : nullptr, S.bOn ? S.ShotsIn[1].Get() : nullptr); }
	if (S.Style != 1) { W->ShowHulls(S.Cells, S.bOn); }   // i blocchi nascosti vanno insieme al modello
	for (FStatueShow& C : S.Statues)
	{
		const float Q = Share(W, C.Cells);
		if (Q < 0.f) { continue; }
		if (C.bOn && Q < 0.7f)
		{
			C.bOn = false;
			W->ShowHulls(C.Cells, false);
			const FVector At = C.X.TransformPosition(FVector(0.f, 0.f, 95.f));
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At, StoneColor, 26, FVector(0.f, 0.f, 220.f), 420.f, 9.f); FX->Debris(At, GoldColor, 6, FVector(0.f, 0.f, 260.f), 460.f, 6.f); FX->LightShards(At, 14, SoulColor, 380.f); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("block_break"), At, 1.1f, 0.75f, 4500.f); }
		}
		else if (!C.bOn && Q > HeartWhole) { C.bOn = true; }
	}
	for (FEggShow& C : S.Eggs)
	{
		const float Q = Share(W, C.Cells);
		if (Q < 0.f) { continue; }
		if (C.bOn && Q < 0.7f) { C.bOn = false; W->ShowHulls(C.Cells, false); Gore(C.X.TransformPosition(FVector(0.f, 0.f, 60.f)), 0.4f, false); }
		else if (!C.bOn && Q > HeartWhole) { C.bOn = true; }
	}
	for (FCradleShow& C : S.Cradles)
	{
		const float Q = Share(W, C.Cells);
		if (Q < 0.f) { continue; }
		if (C.bOn && Q < 0.7f) { C.bOn = false; W->ShowHulls(C.Cells, false); Smash(C.X.TransformPosition(FVector(0.f, 0.f, 170.f)), 10.f, false); }
		else if (!C.bOn && Q > HeartWhole) { C.bOn = true; }
	}
}

void UEyeBaseHeart::Live(FShow& S, double Time, float Dt)
{
	if (!S.Actor.IsValid()) { return; }
	S.BrokeT += Dt;
	if (S.Style == 1) { LiveTemple(S, Time, Dt); return; }
	if (S.Style == 2) { LiveNest(S, Time, Dt); return; }
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : { S.Foot, S.Pot, S.Melt }) { if (C.IsValid()) { C->SetVisibility(S.bOn); } }
	const int32 Pairs = FMath::Max(1, S.Cradles.Num() / 2);
	// la vasca si inclina verso il canale una volta per ogni coppia di stampi, con un po' di peso: parte piano, trema, torna
	const float Turn = (float)(FMath::Fmod(Time, Beat / Pairs) / (Beat / Pairs));
	const float Tip = Smooth(0.f, 0.22f, Turn) * (1.f - Smooth(0.5f, 0.78f, Turn));
	const float Tilt = 13.f * Tip + 0.35f * FMath::Sin((float)FMath::Fmod(Time, 1000.0) * 5.3f) * Tip;
	const FVector Pin(0.f, 0.f, 345.f);
	const FTransform Lean = FTransform(-Pin) * FTransform(FRotator(-Tilt, 0.f, 0.f)) * FTransform(Pin) * S.X;
	const float Level = 445.f - 10.f * Tip + 1.5f * FMath::Sin((float)FMath::Fmod(Time, 1000.0) * 1.7f);
	if (S.Pot.IsValid()) { S.Pot->SetWorldTransform(Lean); }
	if (S.Melt.IsValid()) { S.Melt->SetWorldTransform(FTransform(FRotator(0.f, (float)FMath::Fmod(Time * 4.0, 360.0), 0.f), FVector(0.f, 0.f, Level)) * Lean); }
	if (S.Pour.IsValid())
	{
		const bool bRun = S.bOn && Tip > 0.7f;
		S.Pour->SetVisibility(bRun);
		if (bRun)
		{
			const FVector Lip = Lean.TransformPosition(FVector(247.f, 0.f, 489.f)), Way = S.X.GetUnitAxis(EAxis::X);
			const float Drop = FMath::Max(20.f, (float)(Lip.Z - S.X.GetLocation().Z) - 45.f);
			const float Fat = S.K * (0.7f + 0.6f * Smooth(0.7f, 1.f, Tip));
			S.Pour->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Way, FVector::UpVector).Rotator(), Lip, FVector(Fat, Fat, Drop / 100.f)));
			if (FMath::FRand() < Dt * 9.f) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(Lip - FVector(0.f, 0.f, Drop), FVector::UpVector, 5, MeltColor, 420.f); } }
		}
	}
	if (S.Lamp.IsValid())
	{
		const float T = (float)FMath::Fmod(Time, 1000.0);
		S.Lamp->SetVisibility(S.bOn);
		S.Lamp->SetIntensity(650.f * (0.85f + 0.08f * FMath::Sin(T * 7.1f) + 0.07f * FMath::Sin(T * 11.7f) + 0.5f * Tip));
	}
	for (int32 i = 0; i < S.Cradles.Num(); ++i)
	{
		FCradleShow& C = S.Cradles[i];
		if (!C.Press.IsValid() || !C.Body.IsValid() || !C.Frame.IsValid()) { continue; }
		C.Frame->SetVisibility(C.bOn); C.Press->SetVisibility(C.bOn);
		// la coppia i/2 riceve il metallo quando la vasca versa per lei; senza crogiolo la pressa resta alta e lo stampo vuoto
		const float P = (float)FMath::Frac((Time - (i / 2) * Beat / Pairs) / Beat - 0.12 - 0.02 * (i & 1));
		float Low = 1.f - (Smooth(0.f, 0.045f, P) * (1.f - Smooth(0.26f, 0.42f, P)));   // 1 su, 0 giu': cade di colpo, risale piano
		if (!S.bOn) { Low = 1.f; }
		const float Kick = P > 0.045f && P < 0.09f ? 0.04f * FMath::Sin((P - 0.045f) / 0.045f * PI) : 0.f;   // il rimbalzo
		const float Z = 14.f + 186.f * FMath::Clamp(Low + Kick, 0.f, 1.f);
		C.Press->SetWorldTransform(FTransform(FVector(0.f, 0.f, Z)) * C.X);
		const bool bBody = C.bOn && S.bOn && (P > 0.27f || Low > 0.98f);
		C.Body->SetVisibility(bBody && Z > 24.f);
		if (bBody) { C.Body->SetWorldTransform(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1.f, 1.f, FMath::Clamp((Z - 12.f) / 184.f, 0.05f, 1.f))) * C.X); }
		const bool bSlam = P > 0.045f && P < 0.2f;
		if (bSlam && !C.bSlam && S.bOn && C.bOn)
		{
			const FVector At = C.X.TransformPosition(FVector(0.f, 0.f, 25.f));
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, 16, MeltColor, 700.f); FX->Smoke(At, 2, 70.f, FLinearColor(0.35f, 0.33f, 0.32f), 1.3f, 90.f); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("impact_metal"), At, 0.55f, 0.6f, 3200.f); }
		}
		C.bSlam = bSlam;
	}
	S.SmokeT -= Dt;
	if (S.SmokeT <= 0.f && S.bOn)
	{
		S.SmokeT = FMath::FRandRange(0.7f, 1.1f);
		if (AEyeRain* Air = AEyeRain::Get(this)) { for (const FVector& V : S.Stacks) { Air->Chimney(V, 190.f); } }   // (Claude di Manu) una colonna continua, non palline
	}
}

/** Il tempio: i tre anelli girano, e le anime scendono nelle statue. */
void UEyeBaseHeart::LiveTemple(FShow& S, double Time, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const float T = (float)FMath::Fmod(Time, 7200.0);
	// quello di fuori gira piatto; i due di dentro girano inclinati, e l'inclinazione gira a sua volta
	const float Lean[3] = { 0.f, 14.f + 2.f * FMath::Sin(T * 0.21f), 14.5f + 1.5f * FMath::Sin(T * 0.17f + 1.f) }, Turn[3] = { 5.f, -11.f, 16.f }, Spin[3] = { 0.f, 7.f, -9.f };
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* C = S.Rings[i].Get();
		if (!C) { continue; }
		const float Late = 0.35f * (2 - i);   // rotto il cuore: prima quello di dentro, l'ultimo e' quello con gli occhi
		const bool bShow = S.bOn || S.BrokeT < Late;
		if (C->GetVisibleFlag() && !bShow)
		{
			const float Rm = (i == 0 ? 880.f : (i == 1 ? 795.f : 745.f)) * S.RingK[i];
			for (int32 k = 0; k < 10; ++k)
			{
				const FVector At = C->GetComponentTransform().TransformPositionNoScale(FRotator(0.f, 36.f * k, 0.f).RotateVector(FVector(Rm, 0.f, 0.f)));
				if (FX) { FX->Debris(At, k & 1 ? GoldColor : StoneColor, 7, FVector(0.f, 0.f, 120.f), 380.f, i == 0 ? 18.f : 11.f); if (k % 3 == 0) { FX->LightShards(At, 10, SoulColor, 500.f); } }
			}
			if (Sfx) { Sfx->Play(TEXT("metal_break"), S.X.GetLocation(), 1.4f, 0.55f + 0.18f * (2 - i), 11000.f); }
			if (FX && i == 0) { FX->Flash(S.X.GetLocation(), SoulColor, 40.f, 3000.f, 0.8f); }
		}
		C->SetVisibility(bShow);
		if (!bShow) { continue; }
		const FQuat Q = FQuat(FVector::UpVector, FMath::DegreesToRadians(FMath::Fmod(T * Turn[i], 360.f))) * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Lean[i])) * FQuat(FVector::UpVector, FMath::DegreesToRadians(FMath::Fmod(T * Spin[i], 360.f)));
		C->SetWorldTransform(FTransform(Q, S.X.GetLocation(), FVector(S.RingK[i])));
		if (i > 0) { if (UEyeBlockMesh* M = S.ShotsIn[i - 1].Get()) { M->SetWorldTransform(FTransform(Q, S.X.GetLocation() - Q.RotateVector(FVector(0.f, 0.f, 25.f)))); } }
	}
	float Glow = 0.f;
	for (int32 i = 0; i < S.Statues.Num(); ++i)
	{
		FStatueShow& C = S.Statues[i];
		const float P = S.bOn ? (float)FMath::Frac(Time / Beat - i / (double)S.Statues.Num()) : 0.f;   // senza aureola restano statue vuote
		const float Fall = Smooth(0.24f, 0.42f, P), Wake = Smooth(0.50f, 0.64f, P), Walk = Smooth(0.64f, 0.82f, P), Grow = P < 0.90f ? 1.f : Smooth(0.92f, 0.995f, P);
		const bool bHere = C.bOn && (P < 0.88f || P > 0.92f), bSoul = C.bOn && P > 0.24f && P < 0.42f, bAlive = P > 0.42f && P < 0.88f;
		const float Br = FMath::Sin(T * 1.9f + i * 1.7f) * (0.25f + 0.75f * Wake);
		// il passo: si alza appena, avanza, scende dal piedistallo; la veste ondeggia
		const float Hop = FMath::Sin(Walk * PI) * 14.f, Sway = FMath::Sin(Walk * PI * 4.f) * 3.2f * Wake;
		const FTransform Body = FTransform(FRotator(-3.f * FMath::Sin(Walk * PI), Sway * 0.6f, Sway), FVector(138.f * Walk, 0.f, -50.f * Smooth(0.35f, 0.9f, Walk) + Hop), FVector(1.f, 1.f, P > 0.90f ? FMath::Max(0.02f, Grow) : 1.f)) * C.X;
		auto Put = [&](int32 k, const FTransform& L, bool bShow) { if (UStaticMeshComponent* M = C.Part[k].Get()) { M->SetVisibility(bShow); if (bShow) { M->SetWorldTransform(L * Body); } } };
		// vuota: testa china, mani raccolte; sveglia: alza la testa, apre le braccia e le ali
		const FTransform Head(FRotator(FMath::Lerp(-17.f, 3.f, Wake) + Br * 0.8f, 9.f * FMath::Sin(T * 0.7f + i) * Wake, 0.f), FVector(1.f, 0.f, 164.f));
		Put(FStatueShow::Body, FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(1.f + 0.006f * Br, 1.f + 0.006f * Br, 1.f)), bHere);
		Put(FStatueShow::Head, Head, bHere);
		Put(FStatueShow::Eyes, Head, bHere && P > 0.51f && P < 0.88f);
		const float Swing = FMath::Sin(Walk * PI * 4.f) * 13.f, Open = Smooth(0.50f, 0.60f, P) * (1.f - 0.6f * Smooth(0.62f, 0.72f, P));
		for (int32 k = 0; k < 2; ++k)
		{
			const float Sd = k == 0 ? 1.f : -1.f;
			const FVector Flip(1.f, Sd, 1.f);
			Put(k == 0 ? FStatueShow::ArmR : FStatueShow::ArmL, FTransform(FRotator(FMath::Lerp(26.f, 9.f, Wake) + Sd * Swing + 24.f * Open, 0.f, -Sd * (5.f + 30.f * Open + 1.5f * Br)), FVector(0.f, Sd * 23.f, 152.f), Flip), bHere);
			const float Flap = Open * (34.f + 9.f * FMath::Sin(T * 7.f)) + 2.f * Br;
			Put(k == 0 ? FStatueShow::WingR : FStatueShow::WingL, FTransform(FRotator(0.f, Sd * Flap * 0.5f, -Sd * Flap), FVector(-14.f, Sd * 7.f, 136.f), Flip), bHere);
		}
		Put(FStatueShow::Crack1, FTransform::Identity, bHere && bAlive);
		Put(FStatueShow::Crack2, FTransform::Identity, bHere && bAlive && P > 0.45f);
		Put(FStatueShow::Crack3, FTransform::Identity, bHere && bAlive && P > 0.48f);
		if (UStaticMeshComponent* M = C.Part[FStatueShow::Soul].Get())
		{
			M->SetVisibility(bSoul);
			if (bSoul)
			{
				// scende a spirale e si stringe entrando nel petto
				const float A = Fall * 9.f + i, Rr = 60.f * (1.f - Fall) * FMath::Min(1.f, Fall * 6.f);
				M->SetWorldTransform(FTransform(FRotator(0.f, T * 90.f, 0.f), FVector(Rr * FMath::Cos(A), Rr * FMath::Sin(A), FMath::Lerp(S.Drop, 135.f, Fall * Fall)), FVector(1.1f - 0.75f * Smooth(0.88f, 1.f, Fall))) * C.X);
				Glow = FMath::Max(Glow, Fall);
			}
		}
		const FVector Chest = Body.TransformPosition(FVector(0.f, 0.f, 125.f));
		if (bAlive && !C.bLit && bHere)
		{
			if (FX) { FX->LightShards(Chest, 12, SoulColor, 260.f); FX->Flash(Chest, SoulColor, 7.f, 700.f, 0.35f); }
			if (Sfx) { Sfx->Play(TEXT("impact_metal"), Chest, 0.35f, 1.8f, 2600.f); }
		}
		C.bLit = bAlive;
		const bool bGone = P >= 0.88f && P < 0.92f;
		if (bGone && !C.bGone && C.bOn && FX) { FX->LightShards(Chest, 26, SoulColor, 420.f); FX->Flash(Chest, SoulColor, 9.f, 800.f, 0.3f); }   // va in luce, verso la sua squadra
		C.bGone = bGone;
	}
	if (S.Lamp.IsValid()) { S.Lamp->SetVisibility(S.bOn); S.Lamp->SetIntensity(260.f + 420.f * Glow); }
}


/** Carne, sangue scuro e acido. */
void UEyeBaseHeart::Gore(const FVector& At, float Size, bool bQueen)
{
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Blood(At, FVector::UpVector, bQueen ? 60 : 16, 620.f * (0.5f + 0.5f * Size), 1.f, true);
		FX->Debris(At, MeatColor, bQueen ? 34 : 6, FVector(0.f, 0.f, 260.f), 520.f, 16.f * (0.5f + 0.5f * Size));
		FX->Debris(At, bQueen ? ChitinColor : ShellColor, bQueen ? 26 : 12, FVector(0.f, 0.f, 300.f), 600.f, 14.f * (0.5f + 0.5f * Size));
		FX->Debris(At, AcidColor, bQueen ? 24 : 9, FVector(0.f, 0.f, 340.f), 420.f, 6.f);
		FX->Flash(At, AcidColor, bQueen ? 16.f : 4.f, bQueen ? 1600.f : 500.f, 0.5f);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("gore"), At, bQueen ? 1.4f : 0.7f, bQueen ? 0.55f : 1.1f, bQueen ? 9000.f : 3500.f); if (bQueen) { Sfx->Play(TEXT("spider_screech"), At, 1.4f, 0.5f, 12000.f); } }
}

/** Il nido: la regina respira, si guarda attorno e depone; le uova crescono, si aprono, ne esce un insetto. */
void UEyeBaseHeart::LiveNest(FShow& S, double Time, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const float T = (float)FMath::Fmod(Time, 7200.0);
	const int32 N = FMath::Max(1, S.Eggs.Num());
	S.Hurt = FMath::Max(0.f, S.Hurt - Dt * 0.7f);
	// ogni volta che un uovo nuovo comincia a crescere, lei spinge: l'onda corre lungo il ventre
	const float Push = (float)FMath::Frac(Time / Beat * N), Wave = Smooth(0.f, 0.14f, Push) * (1.f - Smooth(0.14f, 0.45f, Push));
	const float Air = FMath::Sin(T * 1.25f), Rage = S.Hurt * FMath::Sin(T * 31.f);
	auto Put = [&](int32 k, const FTransform& L) { if (UStaticMeshComponent* M = S.Queen[k].Get()) { M->SetVisibility(S.bOn); if (S.bOn) { M->SetWorldTransform(L * S.X); } } };
	// l'altra meta': lo specchio di un pezzo di destra
	auto Flip = [](const FTransform& R) { const FQuat Q = R.GetRotation(); const FVector P = R.GetLocation(), K = R.GetScale3D(); return FTransform(FQuat(-Q.X, Q.Y, -Q.Z, Q.W), FVector(P.X, -P.Y, P.Z), FVector(K.X, -K.Y, K.Z)); };
	const float Fat = 1.f + 0.012f * Air;
	Put(QBelly, FTransform(FRotator(0.8f * Air, 1.6f * FMath::Sin(T * 0.6f), 0.f), FVector(-55.f - 10.f * Wave, 0.f, 262.f), FVector(1.f - 0.05f * Wave, Fat + 0.035f * Wave, Fat - 0.02f * Wave)));
	Put(QChest, FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1.f + 0.008f * Air, 1.f + 0.012f * Air, 1.f)));
	const float Look = 24.f * FMath::Sin(T * 0.37f) * FMath::Sin(T * 0.21f + 1.f) + 9.f * Rage, Nod = 3.5f * FMath::Sin(T * 0.83f) - 9.f * Wave + 10.f * S.Hurt;
	const FTransform Head(FRotator(Nod, Look, 3.f * FMath::Sin(T * 0.51f) + 5.f * Rage), FVector(10.f, 0.f, 395.f + 3.f * Air));
	Put(QHead, Head);
	const float Bite = 9.f * FMath::Max(0.f, FMath::Sin(T * 2.3f)) * FMath::Max(0.f, FMath::Sin(T * 0.45f)) + 16.f * S.Hurt * FMath::Abs(FMath::Sin(T * 14.f));
	const FTransform Jaw(FRotator(0.f, Bite, 0.f), FVector(132.f, 30.f, 67.f));
	Put(QMandR, Jaw * Head);
	Put(QMandL, Flip(Jaw) * Head);
	for (int32 k = 0; k < 4; ++k)
	{
		const bool bBig = k < 2, bLeft = (k & 1) != 0;
		const float A = T * (bBig ? 0.72f : 1.1f) + k * 1.9f, Sw = FMath::Sin(A), Rise = FMath::Max(0.f, FMath::Sin(T * 0.29f + k * 2.1f));
		const float Raise = (bBig ? 30.f : 14.f) + 7.f * Sw + 16.f * S.Hurt + (bBig ? 8.f * Rise : 0.f), Fore = (bBig ? 56.f : 40.f) + 6.f * FMath::Sin(A * 0.7f + 1.f);
		const FTransform Up(FRotator(0.f, -Fore, -Raise), bBig ? FVector(0.f, 86.f, 352.f) : FVector(30.f, 72.f, 282.f), FVector(bBig ? 1.f : 0.62f));
		const FTransform Down = FTransform(FRotator(0.f, -48.f - 6.f * Sw, (bBig ? 74.f : 58.f) - 18.f * Rise + 10.f * FMath::Sin(A * 1.3f) - 26.f * S.Hurt), FVector(0.f, 210.f, 0.f)) * Up;
		Put(QArm + k, bLeft ? Flip(Up) : Up);
		Put(QBlade + k, bLeft ? Flip(Down) : Down);
	}
	if (S.Lamp.IsValid()) { S.Lamp->SetVisibility(S.bOn); S.Lamp->SetIntensity(420.f + 60.f * Air + 380.f * Wave); }
	if (S.bOn && Sfx && FMath::FRand() < Dt * 0.12f) { Sfx->Play(TEXT("spider_chitter"), S.X.GetLocation(), 0.6f, 0.55f, 3200.f); }
	for (int32 i = 0; i < S.Eggs.Num(); ++i)
	{
		FEggShow& C = S.Eggs[i];
		// senza la regina le uova restano chiuse e ferme
		const float P = S.bOn ? (float)FMath::Frac(Time / Beat - i / (double)N) : 0.3f;
		const float Grow = Smooth(0.f, 0.26f, P) * (1.f - Smooth(0.93f, 0.995f, P)), Ready = S.bOn ? Smooth(0.35f, 0.62f, P) * (P < 0.70f ? 1.f : 0.f) : 0.f;
		const float Beatk = 1.f + (0.012f + 0.028f * Ready) * FMath::Max(0.f, FMath::Sin(T * (3.f + 5.f * Ready) + i * 1.3f));   // il cuore dentro, sempre piu' in fretta
		const float Open = Smooth(0.62f, 0.72f, P) + 0.06f * FMath::Sin((P - 0.62f) * 90.f) * (P > 0.66f && P < 0.76f ? 1.f : 0.f), Shake = Ready * 2.4f * FMath::Sin(T * 23.f + i);
		const FTransform Body = FTransform(FRotator(Shake, 0.f, Shake * 0.7f), FVector::ZeroVector, FVector(Beatk, Beatk, 1.f)) * C.X;
		if (UStaticMeshComponent* M = C.Base.Get()) { M->SetVisibility(C.bOn); M->SetWorldTransform(Body); }
		const float G = FMath::Max(0.05f, Grow);
		for (int32 k = 0; k < 4; ++k)
		{
			UStaticMeshComponent* M = C.Petal[k].Get();
			if (!M) { continue; }
			M->SetVisibility(C.bOn && Grow > 0.03f);
			// la cerniera sta sull'orlo della coppa (raggio 44, alto 46)
			M->SetWorldTransform(FTransform(FRotator(-(64.f + 5.f * k) * Open, 0.f, 0.f), FVector(42.6f, 0.f, 46.f), FVector(FMath::Lerp(0.75f, 1.f, G), 1.f, G)) * FTransform(FRotator(0.f, 45.f + 90.f * k, 0.f)) * Body);
		}
		const bool bBorn = C.bOn && S.bOn && P > 0.655f && P < 0.90f;
		if (UStaticMeshComponent* M = C.Born.Get())
		{
			M->SetVisibility(bBorn);
			if (bBorn)
			{
				// si drizza nel guscio, si scrolla, poi salta giu' verso la gola
				const float Up = Smooth(0.655f, 0.74f, P), Hop = Smooth(0.82f, 0.90f, P), Sk = Up * (1.f - Hop) * FMath::Sin(T * 17.f + i) * (P < 0.79f ? 5.f : 1.f);
				M->SetWorldTransform(FTransform(FRotator(-22.f * FMath::Sin(Hop * PI) + 18.f * (1.f - Up), Sk * 2.f, Sk), FVector(150.f * Hop, 0.f, 24.f * (1.f - Hop) + 70.f * FMath::Sin(Hop * PI)), FVector(FMath::Lerp(0.55f, 1.f, Up), FMath::Lerp(0.55f, 1.f, Up), FMath::Lerp(0.3f, 1.f, Up))) * C.X);
			}
		}
		const FVector Mid = C.X.TransformPosition(FVector(0.f, 0.f, 75.f));
		const bool bOpen = P > 0.63f && P < 0.93f, bGone = P >= 0.90f && P < 0.95f;
		if (C.bOn && S.bOn && bOpen && !C.bOpen)
		{
			if (FX) { FX->Debris(Mid, AcidColor, 10, FVector(0.f, 0.f, 200.f), 220.f, 4.f); FX->Flash(Mid, AcidColor, 4.f, 420.f, 0.4f); }
			if (Sfx) { Sfx->Play(TEXT("splash"), Mid, 0.45f, 1.3f, 2200.f); }
		}
		if (C.bOn && S.bOn && bGone && !C.bGone && FX) { FX->Debris(C.X.TransformPosition(FVector(150.f, 0.f, 20.f)), AcidColor, 8, FVector(0.f, 0.f, 120.f), 180.f, 4.f); }
		C.bOpen = bOpen; C.bGone = bGone;
	}
}

void UEyeBaseHeart::Trial(AEyeVoxelWorld* W, AEyeSurvivor* Me, float Dt)
{
	static int32 Step = -2, Point = -1, Size = 1;
	static float T = 0.f, Slow = 0.f;
	static double Sum = 0.0; static int32 Num = 0;
	if (Step >= 99) { return; }
	Me->bGodMode = true;
	static const int32 Sty = FParse::Param(FCommandLine::Get(), TEXT("EyeNido")) ? 2 : (FParse::Param(FCommandLine::Get(), TEXT("EyeTempio")) ? 1 : 0);
	Me->SetActorHiddenInGame(true);
	if (APlayerController* PC = Cast<APlayerController>(Me->GetController()); PC && PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	if (Step == -2)
	{
		T += Dt;
		if (T < 14.f || EyeAssets::WarmLeft() > 0) { return; }
		FParse::Value(FCommandLine::Get(), TEXT("EyeMisura="), Size);
		float Best = 1e18f;
		for (int32 p = 0; p < Sites.Num(); ++p) { const float D = (float)FVector::DistSquared2D(Sites[p].ToWorldPos(FVector3f::ZeroVector), Me->GetActorLocation()); if (Sites[p].Size == Size && D < Best) { Best = D; Point = p; } }
		UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: misura %d, caserma %d"), Size, Point);
		if (Point < 0) { Step = 99; FPlatformMisc::RequestExit(false); return; }
		W->SetBase(Point, Sty, false); TrialPoint = Point;
		Step = -1; T = 0.f;
	}
	const EyeBase::FSite& Si = Sites[Point];
	const EyeBase::FPlan& P = EyeBase::Plan(Sty, Si.Size);
	const EyeHalls::FHeart H = EyeHalls::HeartOf(Sty, Si.Size);
	const float B = P.Half, X1 = P.HallX1, N = P.HallHalf, Rf = P.Floors * 8.f;
	struct FView { const TCHAR* Name; FVector3f At, Look; };
	const FView Forge[] = {
		{ TEXT("1_davanti"), FVector3f(B + 20.f, 7.f, 11.f), FVector3f(0.f, 0.f, 11.f) },
		{ TEXT("2_angolo"), FVector3f(B + 24.f, B + 20.f, 40.f), FVector3f(-2.f, 0.f, 10.f) },
		{ TEXT("3_dietro"), FVector3f(-B - 26.f, B + 14.f, 38.f), FVector3f(-4.f, 0.f, 12.f) },
		{ TEXT("4_porta"), FVector3f(B + 10.f, 2.f, 3.4f), FVector3f(0.f, 0.f, 6.f) },
		{ TEXT("5_sala"), FVector3f(X1 - 1.f, 0.f, 4.f), FVector3f(H.At.X, 0.f, 5.f) },
		{ TEXT("6_crogiolo"), FVector3f(H.At.X + H.Radius + 5.5f, 3.f, 5.f), FVector3f(H.At.X, 0.f, 5.f) },
		{ TEXT("7_stampo"), FVector3f(P.HallX0 + 6.5f, 0.f, 4.f), FVector3f(P.HallX0 + 1.f, N * 0.6f, 3.f) },
		{ TEXT("8_dormitorio"), FVector3f(B * 0.05f, N + 2.2f, 8.1f), FVector3f(-B * 0.38f, B - 2.f, 6.9f) },
		{ TEXT("9_ala"), FVector3f(B - 3.f, -N - 2.4f, 0.1f), FVector3f(-B * 0.4f, -(N + B) * 0.5f - 1.f, 0.9f) },
		{ TEXT("10_tetto"), FVector3f(B - 3.f, (N + B) * 0.5f, Rf + 4.f), FVector3f(H.At.X, 0.f, Rf + 7.f) },
		{ TEXT("11_rotto"), FVector3f(H.At.X + H.Radius + 5.5f, 3.f, 5.f), FVector3f(H.At.X, 0.f, 4.f) },
	};
	const EyeHalls::FTempleDim TD(Si.Size);
	const float F = TD.Fl, Sh = TD.R;
	const FView Temple[] = {
		{ TEXT("1_davanti"), FVector3f(B + 21.f, 8.f, 13.f), FVector3f(0.f, 0.f, 15.f) },
		{ TEXT("2_angolo"), FVector3f(B + 24.f, B + 20.f, 40.f), FVector3f(-2.f, 0.f, 16.f) },
		{ TEXT("3_dietro"), FVector3f(-B - 26.f, B + 14.f, 30.f), FVector3f(-2.f, 0.f, 15.f) },
		{ TEXT("4_scala"), FVector3f(B + 5.f, 1.f, 3.4f), FVector3f(TD.Xt, 0.f, F) },
		{ TEXT("5_sala"), FVector3f(TD.Xt - 0.5f, 0.f, F + 3.4f), FVector3f(-Sh, 1.f, F + 3.f) },
		{ TEXT("6_statua"), FVector3f(-Sh + 11.5f, 2.f, F + 2.6f), FVector3f(-Sh + 4.6f, 0.f, F + 3.4f) },
		{ TEXT("7_statua2"), FVector3f(-Sh + 11.5f, 2.f, F + 2.6f), FVector3f(-Sh + 5.6f, 0.f, F + 3.f) },
		{ TEXT("8_ballatoio"), FVector3f(Sh * 0.8f + 1.f, Sh * 0.8f + 1.f, F + 3.4f), FVector3f(-2.f, Sh + 3.f, F + TD.High) },
		{ TEXT("9_piazza"), FVector3f(6.f, TD.Sw + 4.f, 3.4f), FVector3f(TD.Xc, 0.f, 4.f) },
		{ TEXT("10_cella"), FVector3f(TD.Xc + TD.Rc - 2.4f, -1.2f, 0.1f), FVector3f(TD.Xc - 4.f, 1.4f, 1.0f) },
		{ TEXT("11_rotto"), FVector3f(B + 24.f, B + 20.f, 40.f), FVector3f(-2.f, 0.f, 16.f) },
	};
	const EyeHalls::FNestDim ND(Si.Size);
	TArray<EyeHalls::FCradle> Eg;
	EyeHalls::CradlesOf(2, Si.Size, Eg);
	const FVector3f Eg0 = Eg[0].At;
	const float Zl = ND.Loft + 3.2f;
	const FView Nest[] = {
		{ TEXT("1_davanti"), FVector3f(B + 20.f, 8.f, 9.f), FVector3f(0.f, 0.f, 8.f) },
		{ TEXT("2_angolo"), FVector3f(B + 24.f, B + 20.f, 40.f), FVector3f(-2.f, 0.f, 8.f) },
		{ TEXT("3_dietro"), FVector3f(-B - 26.f, B + 14.f, 30.f), FVector3f(-2.f, 0.f, 8.f) },
		{ TEXT("4_bocca"), FVector3f(B + 9.f, 1.f, 3.f), FVector3f(ND.Xf, 0.f, 5.f) },
		{ TEXT("5_gola"), FVector3f(ND.Xf + 1.f, 0.6f, 0.6f), FVector3f(ND.Qx, 0.f, 3.6f) },
		{ TEXT("6_uovo"), FVector3f(Eg0.X + 4.2f, Eg0.Y * 0.1f, 2.6f), FVector3f(Eg0.X, Eg0.Y, 1.8f) },
		{ TEXT("7_nascita"), FVector3f(Eg0.X + 4.2f, Eg0.Y * 0.1f, 2.6f), FVector3f(Eg0.X, Eg0.Y, 1.8f) },
		{ TEXT("8_regina"), FVector3f(ND.Qx + 9.5f * ND.K, 2.f, 3.6f), FVector3f(ND.Qx, 0.f, ND.Rise + 6.5f * ND.K) },
		{ TEXT("9_soppalco"), ND.Loft ? FVector3f(ND.X2 + 1.5f, 3.f, Zl) : FVector3f(ND.Qx - 3.f, B * 0.45f, 6.f), ND.Loft ? FVector3f(ND.X2 + 9.f, -1.f, Zl - 1.5f) : FVector3f(ND.Qx, 0.f, 6.f) },
		{ TEXT("10_dallalto"), ND.Loft ? FVector3f(ND.X2 + 1.5f, 1.f, Zl) : FVector3f(ND.Qx + 5.f, 3.f, 6.f), FVector3f(ND.Qx - 3.f, 0.f, 4.5f) },
		{ TEXT("11_rotto"), FVector3f(ND.Qx + 9.5f * ND.K, 2.f, 3.6f), FVector3f(ND.Qx - 2.f, 0.f, 3.f) },
	};
	static_assert(UE_ARRAY_COUNT(Forge) == UE_ARRAY_COUNT(Temple) && UE_ARRAY_COUNT(Forge) == UE_ARRAY_COUNT(Nest));
	const FView* V = Sty == 2 ? Nest : (Sty == 1 ? Temple : Forge);
	constexpr int32 NumViews = UE_ARRAY_COUNT(Forge);
	T += Dt;
	FEyeNetConquest* Net = nullptr;
	if (AEyeNetState* Gm = AEyeNetState::Get(this)) { Net = &Gm->Conquest; }
	FView Q = V[FMath::Clamp(Step, 0, NumViews - 1)];
	if (Step == 0)
	{
		// davanti: un punto da cui non ci sia una casa o un pilastro in mezzo
		static float FrontY = 1e9f;
		for (float Y : { 11.f, -11.f, 19.f, -19.f, 27.f, -27.f, 35.f, -35.f })
		{
			if (FrontY < 1e8f) { break; }
			const FVector E0 = Si.ToWorldPos(FVector3f(Q.At.X, Y, Q.At.Z)), E1 = Si.ToWorldPos(FVector3f(B + 3.f, 0.f, Q.Look.Z));
			bool bClear = true;
			for (int32 k = 0; k <= 60 && bClear; ++k) { for (float Dz : { 0.f, 150.f }) { for (float Dy : { -150.f, 0.f, 150.f }) { bClear &= !W->IsSolid(AEyeVoxelWorld::ToVoxel(FMath::Lerp(E0, E1, k / 60.f) + FVector(Dy, Dy, Dz))); } } }
			if (bClear) { FrontY = Y; }
		}
		if (FrontY < 1e8f) { Q.At.Y = FrontY; }
	}
	if (Step == 1 || Step == 2)
	{
		// due blocchi appesi in aria sotto lo scudo, che si toccano solo di spigolo: una volta il controllo dei crolli non finiva piu'
		static TArray<FIntVector> Hang;
		if (Step == 1 && Hang.IsEmpty() && EyeConquest::IsShielded(this, Point))
		{
			Hang = { Si.ToWorld(FIntVector(0, 0, 34)), Si.ToWorld(FIntVector(1, 1, 34)), Si.ToWorld(FIntVector(0, 0, 35)) };
			W->ShowHulls(Hang, true);
			W->ShowHulls({ Hang[2] }, false);
			UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: messi due blocchi appesi sotto lo scudo"));
		}
		if (Step == 2 && Hang.Num()) { W->ShowHulls(Hang, false); Hang.Reset(); UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: blocchi appesi superati, il gioco va avanti OK")); }
	}
	if (Step == NumViews)
	{
		// senza scudo, col cuore rifatto (come quando gli operai hanno finito)
		Q = { TEXT("12_senzascudo"), FVector3f(B + 17.f, B + 12.f, 25.f), FVector3f(0.f, 0.f, 8.f) };
		if (Net && T <= Dt) { Net->Hearts[Point] = 100; Net->Generators[Point] = 0; }
	}
	const FVector At = Si.ToWorldPos(Q.At);
	Me->Teleport(At);
	const FRotator R = (Si.ToWorldPos(Q.Look) - At).Rotation();
	Me->SetView(R.Yaw, R.Pitch);
	if (Step < 0) { if (T > 12.f) { Step = 0; T = 0.f; } return; }
	if (Step < 10) { Sum += Dt; ++Num; Slow = FMath::Max(Slow, T > 1.f ? Dt : 0.f); }
	if (Step == 10 && T <= Dt)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: fotogrammi al secondo %.0f, il piu' lento %.0f ms, vita del cuore prima %.2f"), Num / FMath::Max(0.01, Sum), Slow * 1000.f, Life(this, Point));
		// prima un colpo di fucile (deve prendere il cuore), poi lo scoppio
		FVector Hit; int32 Pt = -1;
		const FVector Eye = At + FVector(0.f, 0.f, 60.f);
		if (AEyeWar* War = AEyeWar::Get(this)) { const bool bGot = War->RayBarracks(Eye, (S0(Si, H) - Eye).GetSafeNormal(), 5000.f, Hit, Pt, -1); UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: il colpo %s"), bGot && Pt == (Point | AEyeWar::HeartBit) ? TEXT("prende il cuore OK") : TEXT("NON prende il cuore SBAGLIATO")); }
		for (int32 k = 0; k < 40; ++k) { AEyeWar::HitBarracks(this, Point | AEyeWar::HeartBit, 600.f, Hit, 3); }
	}
	if (Sty >= 1 && (Step == 5 || Step == 6) && T > 1.f)
	{
		// la statua in mezzo: prima l'anima che le entra dentro, poi lei che si sveglia
		TArray<EyeHalls::FCradle> Cr;
		EyeHalls::CradlesOf(Sty, Si.Size, Cr);
		const AGameStateBase* G = GetWorld()->GetGameState();
		const float Ph = (float)FMath::Frac((G ? G->GetServerWorldTimeSeconds() : 0.0) / Beat - (Sty == 2 ? 0 : Cr.Num() / 2) / (double)Cr.Num());
		const float Want = Sty == 2 ? (Step == 5 ? 0.50f : 0.77f) : (Step == 5 ? 0.385f : 0.60f);
		if (Ph < Want || Ph > Want + 0.03f) { return; }
		T = 9.f;
	}
	static const bool bLong = FParse::Param(FCommandLine::Get(), TEXT("EyeCuoreProva"));   // il cuore resta rotto un po': da li' non deve nascere nessuno
	if (T > (Step == NumViews ? 4.f : (Step == 10 && bLong ? 45.f : 2.4f)))
	{
		if (Step == 10) { UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: vita del cuore dopo lo scoppio %.2f"), Life(this, Point)); }
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s%d_%s"), Sty == 2 ? TEXT("Nido") : (Sty == 1 ? TEXT("Tempio") : TEXT("Fonderia")), Size, Q.Name), false, false);
		if (Step >= NumViews)
		{
			const FShow* Its = Shows.Find(Point);
			UE_LOG(LogTemp, Display, TEXT("EyeFonderiaFoto: cuore rifatto: vita %.2f, modello %s, blocchi suoi %.0f%%"), Life(this, Point), Its && Its->bOn ? TEXT("tornato") : TEXT("ASSENTE SBAGLIATO"), Its ? Share(W, Its->Cells) * 100.f : 0.f); Step = 99; FPlatformMisc::RequestExit(false); return; }
		++Step; T = 0.f;
	}
}

void UEyeBaseHeart::Tick(float Dt)
{
	Super::Tick(Dt);
	static const bool bOld = FParse::Param(FCommandLine::Get(), TEXT("EyeCaserneVecchie"));
	if ((!EyeHalls::AnyNew() && !bOld) || GetWorld()->GetNetMode() == NM_DedicatedServer) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!W || !Me) { return; }
	static const bool bTrial = FParse::Param(FCommandLine::Get(), TEXT("EyeFonderiaFoto"));
	if (bTrial) { Trial(W, Me, Dt); }
	// la prova in due: chi si collega (-EyeCuoreSpia) va alla caserma della prova e scrive cosa vede
	static const bool bSpy = FParse::Param(FCommandLine::Get(), TEXT("EyeCuoreSpia"));
	if (bSpy)
	{
		static float SayT = 0.f;
		static int32 Spot = -1;
		const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
		Me->bGodMode = true;
		if (Spot < 0)
		{
			int32 Size = 1;
			FParse::Value(FCommandLine::Get(), TEXT("EyeMisura="), Size);
			float Best = 1e18f;
			for (int32 p = 0; p < Sites.Num(); ++p) { const float D = (float)FVector::DistSquared2D(Sites[p].ToWorldPos(FVector3f::ZeroVector), Me->GetActorLocation()); if (Sites[p].Size == Size && D < Best) { Best = D; Spot = p; } }
		}
		if (Spot >= 0) { Me->Teleport(Sites[Spot].ToWorldPos(FVector3f(34.f, 20.f, 25.f))); }
		SayT -= Dt;
		if (SayT <= 0.f) { SayT = 4.f; for (const TPair<int32, FShow>& It : Shows) { UE_LOG(LogTemp, Display, TEXT("EyeCuoreSpia: caserma %d%s stile %d, vita %.2f, modello %s, blocchi %.0f%%, uova %d statue %d stampi %d"), It.Key, It.Key == Spot ? TEXT(" (la prova)") : TEXT(""), It.Value.Style, Life(this, It.Key), It.Value.bOn ? TEXT("intero") : TEXT("rotto"), Share(W, It.Value.Cells) * 100.f, It.Value.Eggs.Num(), It.Value.Statues.Num(), It.Value.Cradles.Num()); } }
	}
	ScanT -= Dt; LookT -= Dt;
	if (ScanT <= 0.f) { ScanT = 0.5f; Scan(W, Me->GetActorLocation()); }
	if (Shows.IsEmpty()) { return; }
	if (LookT <= 0.f) { LookT = 0.25f; for (TPair<int32, FShow>& It : Shows) { Look(W, It.Value); } }
	const AGameStateBase* Gs = GetWorld()->GetGameState();
	const double Time = Gs ? Gs->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	for (TPair<int32, FShow>& It : Shows) { Live(It.Value, Time, Dt); }
}
