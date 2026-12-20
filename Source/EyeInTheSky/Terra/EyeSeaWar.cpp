#include "Terra/EyeSeaWar.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"

#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

using namespace EyeTerra;

namespace
{
	constexpr float SeaZ = WaterLevel * VoxelSize - 12.f;
	constexpr float Gravity = EyeTerra::WorldGravity;   // (Edward) gravita' vera: i cannoni mirano con questa
	constexpr int32 PerSide = 4;

	AEyeSurvivor* ThePlayer(const UObject* Ctx)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
}

AEyeSeaWar::AEyeSeaWar()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeSeaWar* AEyeSeaWar::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AEyeSeaWar> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

int32 AEyeSeaWar::CountShips() const
{
	int32 N = 0;
	for (const FEyeWarship& S : Ships) { N += (S.Root && S.Respawn <= 0.f) ? 1 : 0; }
	return N;
}

UStaticMeshComponent* AEyeSeaWar::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive, const FRotator& Rot, const TCHAR* Shape, float Metal)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::Shape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, 0.55f);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->bNeverDistanceCull = true;
	M->RegisterComponent();
	return M;
}

// ----------------------------------------------------------------------
// Dov'e' il mare
// ----------------------------------------------------------------------
bool AEyeSeaWar::IsDeep(const FVector& P, int32 Margin) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return false;
	}
	const FGenerator& Gen = W->GetGen();
	const int32 VX = FMath::FloorToInt(P.X / VoxelSize), VY = FMath::FloorToInt(P.Y / VoxelSize);
	if (Gen.Sample(VX, VY).Height > WaterLevel - 5) { return false; }
	if (Margin > 0)
	{
		static const FIntPoint Dirs[4] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
		for (const FIntPoint& D : Dirs)
		{
			if (Gen.Sample(VX + D.X * Margin, VY + D.Y * Margin).Height > WaterLevel - 4) { return false; }
		}
	}
	return true;
}

bool AEyeSeaWar::FindSea(const FVector& Around, FVector& Out) const
{
	// cerchi concentrici: il primo punto di mare aperto (largo almeno 100 m per lato)
	static const float Radii[] = { 4000.f, 9000.f, 15000.f, 22000.f, 30000.f };
	for (float R : Radii)
	{
		for (int32 i = 0; i < 24; ++i)
		{
			const float A = i * 2.f * PI / 24.f;
			const FVector P = Around + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R;
			if (IsDeep(P, 200))
			{
				Out = FVector(P.X, P.Y, SeaZ);
				return true;
			}
		}
	}
	return false;
}

// ----------------------------------------------------------------------
// Le navi
// ----------------------------------------------------------------------
USceneComponent* AEyeSeaWar::BuildShip(FEyeWarship& S)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	const float K = S.Size;
	const bool bEdward = S.Side == 0;
	const FLinearColor HullC = bEdward ? FLinearColor(0.16f, 0.19f, 0.22f) : FLinearColor(0.12f, 0.06f, 0.035f);
	const FLinearColor Deck = bEdward ? FLinearColor(0.22f, 0.2f, 0.17f) : FLinearColor(0.16f, 0.12f, 0.09f);
	const FLinearColor Super = bEdward ? FLinearColor(0.42f, 0.45f, 0.48f) : FLinearColor(0.62f, 0.56f, 0.44f);
	const FLinearColor Stripe = bEdward ? FLinearColor(0.85f, 0.6f, 0.05f) : FLinearColor(0.5f, 0.05f, 0.03f);
	const FLinearColor Red(0.35f, 0.04f, 0.03f);
	const FLinearColor Gun(0.08f, 0.085f, 0.09f);
	const float L = 6000.f * K, Wd = 900.f * K, H = 520.f * K;
	// lo scafo: la chiglia sotto il pelo dell'acqua, la fascia rossa, i fianchi, la prua a punta
	Box(R, FVector(0, 0, -H * 0.55f), FVector(L * 0.92f, Wd * 0.9f, H * 0.5f), Red, 0.f);
	Box(R, FVector(0, 0, H * 0.1f), FVector(L, Wd, H * 0.9f), HullC);
	for (int32 s = -1; s <= 1; s += 2)
	{
		Box(R, FVector(L * 0.5f + Wd * 0.3f, s * Wd * 0.22f, H * 0.15f), FVector(Wd * 1.0f, Wd * 0.55f, H), HullC, 0.f, FRotator(0.f, -s * 28.f, 0.f));
		Box(R, FVector(-L * 0.5f - Wd * 0.12f, s * Wd * 0.25f, H * 0.15f), FVector(Wd * 0.45f, Wd * 0.5f, H * 0.9f), HullC, 0.f, FRotator(0.f, s * 20.f, 0.f));
	}
	Box(R, FVector(0, 0, H * 0.58f), FVector(L * 1.02f, Wd * 1.01f, 40.f * K), Stripe, 0.f);
	Box(R, FVector(0, 0, H * 0.6f), FVector(L * 0.98f, Wd * 0.92f, 30.f * K), Deck, 0.f, FRotator::ZeroRotator, TEXT("Cube"), 0.f);
	// la sovrastruttura: blocchi a gradoni, il ponte di comando con le finestre, l'albero, il radar
	const float Top = H * 0.6f;
	Box(R, FVector(-L * 0.04f, 0, Top + 260.f * K), FVector(L * 0.28f, Wd * 0.6f, 520.f * K), Super);
	Box(R, FVector(L * 0.02f, 0, Top + 640.f * K), FVector(L * 0.13f, Wd * 0.45f, 300.f * K), Super);
	Box(R, FVector(L * 0.05f, 0, Top + 860.f * K), FVector(L * 0.08f, Wd * 0.5f, 160.f * K), Super * 0.8f);
	Box(R, FVector(L * 0.05f + L * 0.041f, 0, Top + 870.f * K), FVector(12.f, Wd * 0.46f, 50.f * K), FLinearColor(1.f, 0.75f, 0.4f), 2.5f);   // le finestre del ponte
	for (int32 i = 0; i < 6; ++i)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(-L * 0.16f + i * L * 0.045f, s * Wd * 0.301f, Top + 330.f * K), FVector(60.f * K, 10.f, 50.f * K), FLinearColor(1.f, 0.7f, 0.35f), (i % 3 == 1) ? 0.f : 1.5f);
		}
	}
	Box(R, FVector(L * 0.05f, 0, Top + 1400.f * K), FVector(40.f * K, 40.f * K, 1100.f * K), Gun, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(R, FVector(L * 0.05f, 0, Top + 1650.f * K), FVector(30.f * K, Wd * 0.7f, 30.f * K), Gun);
	Box(R, FVector(L * 0.05f, 0, Top + 1950.f * K), FVector(25.f, 25.f, 25.f), FLinearColor(1.f, 0.1f, 0.05f), 8.f, FRotator::ZeroRotator, TEXT("Sphere"));
	// i fumaioli
	for (int32 f = 0; f < (K > 1.3f ? 2 : 1); ++f)
	{
		USceneComponent* Fn = NewObject<USceneComponent>(this);
		Fn->SetupAttachment(R);
		Fn->SetRelativeLocation(FVector(-L * 0.12f - f * L * 0.1f, 0, Top + 700.f * K));
		Fn->RegisterComponent();
		Box(Fn, FVector::ZeroVector, FVector(260.f * K, 200.f * K, 900.f * K), Super * 0.7f, 0.f, FRotator(-8.f, 0.f, 0.f), TEXT("Cylinder"));
		Box(Fn, FVector(-30.f * K, 0, 420.f * K), FVector(270.f * K, 210.f * K, 70.f * K), Gun, 0.f, FRotator(-8.f, 0.f, 0.f), TEXT("Cylinder"));
		S.Funnels.Add(Fn);
	}
	// le torrette: due a prua, una o due a poppa; ognuna gira e alza le canne
	const int32 NT = (K > 1.3f) ? 4 : 3;
	const float Slots[4] = { 0.36f, 0.22f, -0.3f, -0.42f };
	for (int32 t = 0; t < NT; ++t)
	{
		const float X = L * Slots[t];
		const bool bHigh = (t == 1 || t == 2);
		USceneComponent* Tu = NewObject<USceneComponent>(this);
		Tu->SetupAttachment(R);
		Tu->SetRelativeLocationAndRotation(FVector(X, 0, Top + (bHigh ? 180.f : 60.f) * K), FRotator(0.f, X > 0.f ? 0.f : 180.f, 0.f));
		Tu->RegisterComponent();
		if (bHigh) { Box(R, FVector(X, 0, Top + 60.f * K), FVector(420.f * K, 420.f * K, 180.f * K), Super * 0.8f, 0.f, FRotator::ZeroRotator, TEXT("Cylinder")); }
		Box(Tu, FVector(0, 0, 0), FVector(480.f * K, 480.f * K, 120.f * K), Gun, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(Tu, FVector(40.f * K, 0, 110.f * K), FVector(520.f * K, 420.f * K, 200.f * K), Super * 0.85f);
		Box(Tu, FVector(300.f * K, 0, 120.f * K), FVector(80.f * K, 400.f * K, 160.f * K), Super * 0.75f, 0.f, FRotator(-30.f, 0.f, 0.f));
		const int32 NB = (K > 1.3f) ? 3 : 2;
		for (int32 b = 0; b < NB; ++b)
		{
			const float Y = (b - (NB - 1) * 0.5f) * 120.f * K;
			Box(Tu, FVector(620.f * K, Y, 130.f * K), FVector(44.f * K, 44.f * K, 820.f * K), Gun, 0.f, FRotator(-88.f, 0.f, 0.f), TEXT("Cylinder"));
		}
		S.Turrets.Add(Tu);
	}
	// le scialuppe, le antenne, la bandiera
	for (int32 s = -1; s <= 1; s += 2)
	{
		Box(R, FVector(-L * 0.1f, s * Wd * 0.38f, Top + 140.f * K), FVector(420.f * K, 110.f * K, 70.f * K), bEdward ? FLinearColor(0.7f, 0.5f, 0.1f) : FLinearColor(0.55f, 0.5f, 0.4f), 0.f, FRotator::ZeroRotator, TEXT("Cube"), 0.f);
	}
	Box(R, FVector(-L * 0.47f, 0, Top + 500.f * K), FVector(12.f, 12.f, 900.f * K), Gun, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(R, FVector(-L * 0.47f - 120.f * K, 0, Top + 850.f * K), FVector(240.f * K, 6.f, 150.f * K), bEdward ? Stripe : FLinearColor(0.85f, 0.82f, 0.72f), 0.3f, FRotator::ZeroRotator, TEXT("Cube"), 0.f);
	return R;
}

void AEyeSeaWar::SpawnShip(FEyeWarship& S, int32 Side, const FVector& Near)
{
	if (S.Root) { S.Root->DestroyComponent(true); }
	const uint8 OldGen = S.Gen;
	S = FEyeWarship();
	S.Gen = (uint8)(OldGen + 1);   // (Claude di Simo) in rete: una nave nuova
	S.Side = Side;
	S.Size = (FMath::FRand() < 0.4f) ? FMath::FRandRange(1.35f, 1.6f) : FMath::FRandRange(0.9f, 1.15f);
	S.MaxHP = S.HP = 60.f * S.Size * S.Size;
	S.Speed = FMath::FRandRange(380.f, 650.f) / S.Size;
	S.Phase = FMath::FRand() * 10.f;
	S.FireTimer = FMath::FRandRange(2.f, 6.f);
	// le due flotte arrivano da parti opposte del mare
	const float Base = (Side == 0) ? 0.f : PI;
	for (int32 Try = 0; Try < 20; ++Try)
	{
		const float A = Base + FMath::FRandRange(-0.9f, 0.9f);
		const FVector P = Near + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(9000.f, 18000.f);
		if (IsDeep(P, 60) || Try == 19)
		{
			S.Pos = FVector(P.X, P.Y, SeaZ);
			break;
		}
	}
	S.Yaw = FMath::FRandRange(0.f, 360.f);
	S.Root = BuildShip(S);
	S.Root->SetWorldLocationAndRotation(S.Pos, FRotator(0.f, S.Yaw, 0.f));
	// (Edward) TUTTO A BLOCCHI: scafo, torrette e fumaioli (ognuno si muove per conto suo)
	const float Res = 45.f * S.Size;
	EyeBlocks::Blockify(S.Root, Res, false);
	for (USceneComponent* Tu : S.Turrets) { EyeBlocks::Blockify(Tu, Res, false); }
	for (USceneComponent* Fn : S.Funnels) { EyeBlocks::Blockify(Fn, Res, false); }
}

int32 AEyeSeaWar::BlastShip(FEyeWarship& S, const FVector& At, float Radius, bool bFx)
{
	int32 N = 0;
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(S.Root)) { N += M->Blast(At, Radius, bFx); }
	for (USceneComponent* C : S.Turrets) { if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C)) { N += M->Blast(At, Radius, bFx); } }
	for (USceneComponent* C : S.Funnels) { if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C)) { N += M->Blast(At, Radius, bFx); } }
	return N;
}

float AEyeSeaWar::ShipIntact(const FEyeWarship& S)
{
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(S.Root);
	return M ? M->Intact() : 1.f;
}

bool AEyeSeaWar::RayHit(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit) const
{
	float Best = MaxDist;
	bool bAny = false;
	for (const FEyeWarship& S : Ships)
	{
		if (!S.Root || FMath::PointDistToLine(S.Pos, Dir, Start) > 4500.f * S.Size) { continue; }
		auto Try = [&](const USceneComponent* C) { float D = 0.f; const UEyeBlockMesh* M = EyeBlocks::MeshOf(C); if (M && M->Ray(Start, Dir, Best, D) && D < Best) { Best = D; bAny = true; } };
		Try(S.Root);
		for (const USceneComponent* C : S.Turrets) { Try(C); }
		for (const USceneComponent* C : S.Funnels) { Try(C); }
	}
	if (bAny) { OutHit = Start + Dir * Best; }
	return bAny;
}

void AEyeSeaWar::TakeShot(const FVector& At, bool bBig)
{
	for (FEyeWarship& S : Ships)
	{
		if (!S.Root || FVector::Dist(S.Pos, At) > 4500.f * S.Size) { continue; }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, bBig ? 30 : 10, FLinearColor(1.f, 0.6f, 0.2f), 2000.f); if (bBig) { FX->Fireball(At, 250.f); } }
		if (bNetCopy)
		{
			// (Claude di Simo) in rete la nave e' di chi ospita: il colpo va a lui, il buco torna a tutti
			if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_SeaShot(At, bBig); }
			return;
		}
		BlastShip(S, At, (bBig ? 380.f : 140.f) * S.Size, true);
		SendHit(S, At, (bBig ? 380.f : 140.f) * S.Size);
		if (S.bSinking) { return; }
		S.HP -= bBig ? 12.f : 1.5f;
		if (S.HP <= 0.f || ShipIntact(S) < 0.7f) { StartSinking(S); }
		return;
	}
}

int32 AEyeSeaWar::DebugShoot(int32 Shots, float& OutIntact, bool& bOutSinking)
{
	FEyeWarship* T = nullptr;
	for (FEyeWarship& S : Ships) { if (S.Root && !S.bSinking) { T = &S; break; } }
	if (!T) { OutIntact = -1.f; bOutSinking = false; return 0; }
	int32 Hits = 0;
	for (int32 k = 0; k < Shots && !T->bSinking; ++k)
	{
		const FVector Aim = T->Pos + FVector(FMath::FRandRange(-2000.f, 2000.f) * T->Size, 0.f, 300.f * T->Size);
		const FVector From = Aim + FVector(0.f, 6000.f, 1500.f);
		FVector Hit;
		if (RayHit(From, (Aim - From).GetSafeNormal(), 20000.f, Hit)) { TakeShot(Hit, true); ++Hits; }
	}
	OutIntact = ShipIntact(*T);
	bOutSinking = T->bSinking;
	return Hits;
}

void AEyeSeaWar::StartSinking(FEyeWarship& S)
{
	if (S.bSinking) { return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	S.bSinking = true;
	S.SinkTime = 0.f;
	if (FX) { for (int32 k = 0; k < 6; ++k) { FX->Fireball(S.Pos + FMath::VRand() * 1800.f * S.Size + FVector(0, 0, 500.f), 600.f * S.Size); } }
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_near"), S.Pos, 1.f, 0.6f, 120000.f); }
	if (AEyeSurvivor* P = ThePlayer(this))
	{
		if (FVector::Dist2D(P->GetActorLocation(), S.Pos) < 40000.f) { P->ShowMessage(S.Side == 0 ? TEXT("AFFONDA UNA NAVE DELLA EDWARD") : TEXT("AFFONDA UNA NAVE DELLE OSSA"), 2.f, false); }
	}
}

void AEyeSeaWar::Activate(const FVector& Center)
{
	SeaCenter = Center;
	bActive = true;
	if (Ships.Num() == 0)
	{
		Ships.SetNum(PerSide * 2);
		for (int32 i = 0; i < Ships.Num(); ++i) { SpawnShip(Ships[i], i % 2, Center); }
	}
	if (AEyeSurvivor* P = ThePlayer(this)) { P->ShowMessage(TEXT("SUL MARE SI COMBATTE"), 2.5f, false); }
}

void AEyeSeaWar::Deactivate()
{
	for (FEyeWarship& S : Ships) { if (S.Root) { S.Root->DestroyComponent(true); } }
	Ships.Reset();
	for (FEyeNavalShell& Sh : Shells) { if (Sh.Mesh) { Sh.Mesh->SetVisibility(false); ShellPool.Add(Sh.Mesh); } }
	Shells.Reset();
	bActive = false;
}

void AEyeSeaWar::DebugStartAt(const FVector& Sea)
{
	Deactivate();
	Activate(FVector(Sea.X, Sea.Y, SeaZ));
	// tutte vicine, gia' in battaglia
	for (FEyeWarship& S : Ships)
	{
		S.FireTimer = FMath::FRandRange(0.3f, 2.f);
	}
}

// ----------------------------------------------------------------------
void AEyeSeaWar::Splash(const FVector& At, float Size)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (FX)
	{
		// la colonna d'acqua: bianca, alta, ricade
		FX->Debris(FVector(At.X, At.Y, SeaZ + 20.f), FLinearColor(0.75f, 0.82f, 0.85f), 26, FVector(0, 0, 1900.f * Size), 500.f * Size, 30.f * Size);
		FX->Smoke(FVector(At.X, At.Y, SeaZ + 200.f), 3, 260.f * Size, FLinearColor(0.75f, 0.8f, 0.82f), 3.f, 120.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("splash"), At, 1.f, FMath::FRandRange(0.8f, 1.1f), 40000.f); }
}

void AEyeSeaWar::FireSalvo(FEyeWarship& S, const FVector& PlayerPos)
{
	const FEyeWarship* T = Ships.IsValidIndex(S.Target) ? &Ships[S.Target] : nullptr;
	// ogni tanto un colpo va verso la costa, vicino a te (in rete: vicino al giocatore piu' vicino, Claude di Simo)
	float PD = 0.f;
	const FVector Near = NearestPlayer(S.Pos, PD);
	const bool bStray = PD < 26000.f && FMath::FRand() < 0.12f;
	(void)PlayerPos;
	TArray<FVector_NetQuantize10> Shots;
	for (USceneComponent* Tu : S.Turrets)
	{
		FVector Aim = T ? T->Pos + FVector(T->Speed * FMath::Cos(FMath::DegreesToRadians(T->Yaw)), T->Speed * FMath::Sin(FMath::DegreesToRadians(T->Yaw)), 0.f) * 3.f : S.Pos + FVector(8000.f, 0, 0);
		if (bStray) { Aim = Near + FMath::VRand().GetSafeNormal2D() * FMath::FRandRange(1200.f, 3500.f); }
		Aim += FMath::VRand().GetSafeNormal2D() * FMath::FRandRange(0.f, 700.f);   // la dispersione
		const FVector Muzzle = Tu->GetComponentTransform().TransformPosition(FVector(1100.f * S.Size, 0, 160.f * S.Size));
		const float Dist = FVector::Dist2D(Aim, Muzzle);
		const float Flight = FMath::Clamp(Dist / 5500.f, 1.4f, 5.f);
		FVector V = (Aim - Muzzle) / Flight;
		V.Z = ((Aim.Z - Muzzle.Z) + 0.5f * Gravity * Flight * Flight) / Flight;
		Shots.Add(Muzzle);
		Shots.Add(V);
	}
	LaunchShells(S, Shots);
	if (EyeNet::IsNet(this) && !EyeNet::IsClient(this))
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_SeaSalvo((int32)(&S - Ships.GetData()), Shots); }
	}
}

void AEyeSeaWar::LaunchShells(const FEyeWarship& S, const TArray<FVector_NetQuantize10>& Shots)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	for (int32 k = 0; k + 1 < Shots.Num(); k += 2)
	{
		const FVector Muzzle = Shots[k], V = Shots[k + 1];
		FEyeNavalShell Sh;
		Sh.Pos = Muzzle;
		Sh.Vel = V;
		Sh.Side = S.Side;
		Sh.Damage = 9.f * S.Size;
		Sh.Life = 8.f;   // finisce in acqua, a terra o su una nave molto prima
		if (ShellPool.Num()) { Sh.Mesh = ShellPool.Pop(); }
		else { Sh.Mesh = Box(RootComponent, FVector::ZeroVector, FVector(70.f), FLinearColor(1.f, 0.6f, 0.2f), 30.f, FRotator::ZeroRotator, TEXT("Sphere"), 0.f); Sh.Mesh->SetAbsolute(true, true, true); Sh.Mesh->SetCastShadow(false); }
		Sh.Mesh->SetVisibility(true);
		Sh.Mesh->SetWorldLocation(Muzzle);
		Shells.Add(Sh);
		if (FX)
		{
			FX->Fireball(Muzzle, 160.f * S.Size);
			FX->Smoke(Muzzle, 4, 220.f * S.Size, FLinearColor(0.32f, 0.3f, 0.28f), 5.f, 40.f);
			FX->Flash(Muzzle, FLinearColor(1.f, 0.6f, 0.25f), 60000.f, 6000.f, 0.12f);
		}
	}
	if (Sfx) { Sfx->PlayFar(TEXT("naval_gun"), S.Pos, 1.2f, FMath::FRandRange(0.85f, 1.05f) / S.Size, 80000.f); }
}

void AEyeSeaWar::UpdateShips(float Dt, const FVector& PlayerPos)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = 0; i < Ships.Num(); ++i)
	{
		FEyeWarship& S = Ships[i];
		if (S.Respawn > 0.f)
		{
			if (bNetCopy) { continue; }   // (Claude di Simo) in rete la nave nuova la manda chi ospita
			S.Respawn -= Dt;
			if (S.Respawn <= 0.f) { SpawnShip(S, S.Side, SeaCenter); }
			continue;
		}
		if (!S.Root) { continue; }
		const float T = Time + S.Phase;
		if (S.bSinking)
		{
			// si piega di prua, si inclina, scende; fuoco e fumo finche' l'acqua non la copre
			S.SinkTime += Dt;
			S.Pos.Z -= Dt * (30.f + S.SinkTime * 6.f);
			const float Pitch = FMath::Min(S.SinkTime * 1.2f, 22.f) * ((i % 2) ? 1.f : -1.f);
			const float Roll = FMath::Min(S.SinkTime * 0.9f, 28.f);
			S.Root->SetWorldLocationAndRotation(S.Pos, FRotator(Pitch, S.Yaw, Roll));
			S.SmokeTimer -= Dt;
			if (FX && S.SmokeTimer <= 0.f && S.Pos.Z > SeaZ - 600.f * S.Size)
			{
				S.SmokeTimer = 0.25f;
				FX->Smoke(S.Pos + FVector(0, 0, 500.f * S.Size), 3, 500.f * S.Size, FLinearColor(0.06f, 0.055f, 0.05f), 9.f, 160.f);
				if (FMath::FRand() < 0.5f) { FX->Fireball(S.Pos + FMath::VRand() * 1500.f * S.Size + FVector(0, 0, 300.f), 250.f * S.Size); }
			}
			if (S.SinkTime > 38.f)
			{
				S.Root->DestroyComponent(true);
				S.Root = nullptr;
				S.Turrets.Reset();
				S.Funnels.Reset();
				S.Respawn = FMath::FRandRange(25.f, 50.f);
			}
			continue;
		}
		// il bersaglio: la nave nemica piu' vicina
		if (!bNetCopy && (!Ships.IsValidIndex(S.Target) || Ships[S.Target].bSinking || !Ships[S.Target].Root))
		{
			S.Target = INDEX_NONE;
			float Best = 1e12f;
			for (int32 j = 0; j < Ships.Num(); ++j)
			{
				const FEyeWarship& O = Ships[j];
				if (O.Side == S.Side || !O.Root || O.bSinking || O.Respawn > 0.f) { continue; }
				const float D = FVector::DistSquared2D(O.Pos, S.Pos);
				if (D < Best) { Best = D; S.Target = j; }
			}
		}
		// la rotta: si mette di fianco al nemico (bordata); se il fondo sale, vira verso il largo
		float WantYaw = S.Yaw;
		if (Ships.IsValidIndex(S.Target))
		{
			const FVector To = Ships[S.Target].Pos - S.Pos;
			const float Bear = To.Rotation().Yaw;
			const float D = To.Size2D();
			WantYaw = Bear + ((D > 14000.f) ? 35.f : (D < 6000.f ? 120.f : 90.f)) * ((i % 2) ? 1.f : -1.f);
		}
		const FVector Fwd = FRotator(0.f, S.Yaw, 0.f).Vector();
		if (!IsDeep(S.Pos + Fwd * 3500.f * S.Size))
		{
			WantYaw = (SeaCenter - S.Pos).Rotation().Yaw;
		}
		if (bNetCopy)
		{
			// (Claude di Simo) in rete: dove dice chi ospita (tirando dritto fra un pacchetto e l'altro)
			S.NetPos += FRotator(0.f, S.NetYaw, 0.f).Vector() * S.Speed * Dt;
			S.Yaw = FMath::FixedTurn(S.Yaw, S.NetYaw, Dt * 20.f);
			S.Pos = FMath::VInterpTo(FVector(S.Pos.X, S.Pos.Y, 0.f), FVector(S.NetPos.X, S.NetPos.Y, 0.f), Dt, 3.f);
		}
		else
		{
			S.Yaw = FMath::FixedTurn(S.Yaw, WantYaw, Dt * 6.f / S.Size);
		S.Pos += FRotator(0.f, S.Yaw, 0.f).Vector() * S.Speed * Dt;
	}
		S.Pos.Z = SeaZ + FMath::Sin(T * 0.7f) * 25.f;
		S.Root->SetWorldLocationAndRotation(S.Pos, FRotator(FMath::Sin(T * 0.53f) * 1.2f, S.Yaw, FMath::Sin(T * 0.41f) * 2.5f));
		// le torrette seguono il bersaglio
		if (Ships.IsValidIndex(S.Target))
		{
			const FVector Tp = Ships[S.Target].Pos;
			for (USceneComponent* Tu : S.Turrets)
			{
				const FVector Local = S.Root->GetComponentTransform().InverseTransformPosition(Tp);
				const float Yl = FMath::Atan2(Local.Y, Local.X) * 57.2958f;
				const FRotator Cur = Tu->GetRelativeRotation();
				Tu->SetRelativeRotation(FRotator(0.f, FMath::FixedTurn(Cur.Yaw, Yl, Dt * 25.f), 0.f));
			}
		}
		// il fumo dei fumaioli, e quello degli incendi
		S.SmokeTimer -= Dt;
		if (FX && S.SmokeTimer <= 0.f)
		{
			S.SmokeTimer = 0.35f;
			for (USceneComponent* Fn : S.Funnels)
			{
				FX->Smoke(Fn->GetComponentLocation() + FVector(0, 0, 500.f * S.Size), 1, 260.f * S.Size, FLinearColor(0.1f, 0.095f, 0.09f), 8.f, 140.f);
			}
			if (S.HP < S.MaxHP * 0.6f)
			{
				FX->Smoke(S.Pos + FMath::VRand().GetSafeNormal2D() * 1500.f * S.Size + FVector(0, 0, 400.f), 2, 300.f * S.Size, FLinearColor(0.05f, 0.045f, 0.04f), 7.f, 160.f);
				if (FMath::FRand() < 0.3f) { FX->Fireball(S.Pos + FMath::VRand().GetSafeNormal2D() * 1200.f * S.Size + FVector(0, 0, 350.f), 140.f); }
			}
		}
		// le salve
		S.FireTimer -= Dt;
		if (!bNetCopy && S.FireTimer <= 0.f && Ships.IsValidIndex(S.Target))
		{
			S.FireTimer = FMath::FRandRange(3.5f, 7.f);
			FireSalvo(S, PlayerPos);
		}
	}
}

void AEyeSeaWar::UpdateShells(float Dt, const FVector& PlayerPos)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = Shells.Num() - 1; i >= 0; --i)
	{
		FEyeNavalShell& Sh = Shells[i];
		const FVector Prev = Sh.Pos;
		Sh.Vel.Z -= Gravity * Dt;
		Sh.Pos += Sh.Vel * Dt;
		Sh.Life -= Dt;
		if (Sh.Mesh) { Sh.Mesh->SetWorldLocation(Sh.Pos); }
		if (FX && FMath::FRand() < 0.5f) { FX->Smoke(Prev, 1, 60.f, FLinearColor(0.5f, 0.48f, 0.45f), 1.2f, 0.f); }
		bool bEnd = Sh.Life <= 0.f;
		// colpita una nave?
		for (FEyeWarship& S : Ships)
		{
			if (bEnd || !S.Root || S.Side == Sh.Side || S.bSinking) { continue; }
			const FVector Local = S.Root->GetComponentTransform().InverseTransformPosition(Sh.Pos);
			if (FMath::Abs(Local.X) < 3200.f * S.Size && FMath::Abs(Local.Y) < 550.f * S.Size && Local.Z < 1200.f * S.Size && Local.Z > -300.f)
			{
				bEnd = true;
				if (!bNetCopy)   // (Claude di Simo) in rete il buco lo decide chi ospita
				{
					S.HP -= Sh.Damage;
					BlastShip(S, Sh.Pos, 160.f * S.Size, FVector::Dist(Sh.Pos, PlayerPos) < 30000.f);
					SendHit(S, Sh.Pos, 160.f * S.Size);
				}
				if (FX)
				{
					FX->Fireball(Sh.Pos, 300.f);
					FX->Sparks(Sh.Pos, FVector::UpVector, 30, FLinearColor(1.f, 0.6f, 0.2f), 2500.f);
					FX->Debris(Sh.Pos, FLinearColor(0.15f, 0.15f, 0.16f), 10, FVector(0, 0, 900.f), 1200.f, 40.f);
					FX->Flash(Sh.Pos, FLinearColor(1.f, 0.5f, 0.2f), 120000.f, 9000.f, 0.25f);
				}
				if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Sh.Pos, 1.f, FMath::FRandRange(0.8f, 1.1f), 90000.f); }
				if (!bNetCopy && S.HP <= 0.f) { StartSinking(S); }
			}
		}
		// l'acqua, o la terra
		if (!bEnd && Sh.Pos.Z <= SeaZ && Sh.Vel.Z < 0.f)
		{
			bEnd = true;
			const bool bLand = W && W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Sh.Pos.X, Sh.Pos.Y, SeaZ + 60.f)));
			if (!bLand) { Splash(Sh.Pos, 1.f); }
		}
		if (!bEnd && W && Sh.Vel.Z < 0.f && W->IsSolid(AEyeVoxelWorld::ToVoxel(Sh.Pos)))
		{
			bEnd = true;
			// un colpo sulla costa: il cratere vero, se sei vicino
			float NearD = 0.f;
			NearestPlayer(Sh.Pos, NearD);
			if (NearD < 15000.f) { if (EyeNet::IsClient(this) || !W->IsShownAt(Sh.Pos)) { W->DetonateFX(Sh.Pos, 320.f); } else { W->Detonate(Sh.Pos, 320.f, 70.f, this); } }
			else if (FX) { FX->Fireball(Sh.Pos, 400.f); }
		}
		if (bEnd)
		{
			if (Sh.Mesh) { Sh.Mesh->SetVisibility(false); ShellPool.Add(Sh.Mesh); }
			Shells.RemoveAtSwap(i);
		}
	}
}

void AEyeSeaWar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeSurvivor* P = ThePlayer(this);
	if (!P || !P->IsReady())
	{
		return;
	}
	const FVector Me = P->GetActorLocation();
	// (Claude di Simo) -EyeSeaDuoTest (su tutti e due): chi ospita va sulla riva del mare (la battaglia parte), chi e' entrato
	// lo raggiunge e a 40 s spara 6 cannonate a una nave; tutti e due scrivono ogni 3 s le navi che vedono
	static const bool bSeaDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeSeaDuoTest"));
	if (bSeaDuo)
	{
		static float ST = 0.f, SLog = 0.f; static int32 SS = 0;
		ST += Dt;
		const bool bCl = EyeNet::IsClient(this);
		if (!bCl && SS == 0 && ST > 20.f) { if (AEyeTerraController* Pc = Cast<AEyeTerraController>(P->GetController())) { Pc->EyeGoBiome(0); } SS = 1; }
		if (bCl && SS == 0 && ST > 30.f)
		{
			TArray<AEyeSurvivor*> Sv; EyeNet::Survivors(this, Sv);
			for (AEyeSurvivor* O : Sv) { if (O != P) { P->Teleport(O->GetActorLocation() + FVector(0.f, 300.f, 50.f)); SS = 1; } }
		}
		if (bCl && SS == 1 && ST > 42.f && bNetCopy) { float In = 0.f; bool bSk = false; UE_LOG(LogTemp, Display, TEXT("EyeSeaDuo: sparo, a segno %d"), DebugShoot(6, In, bSk)); SS = 2; }
		if (ST > 24.f && ST > SLog)
		{
			SLog = ST + 3.f;
			FString L;
			for (int32 i = 0; i < Ships.Num() && i < 4; ++i) { const FEyeWarship& Q = Ships[i]; L += FString::Printf(TEXT(" [%d gen%d lato%d %s intera%.0f%% vita%.0f aff%d]"), i, Q.Gen, Q.Side, Q.Root ? *FVector(Q.Pos.X, Q.Pos.Y, 0.f).ToCompactString() : TEXT("-"), ShipIntact(Q) * 100.f, Q.HP, Q.bSinking ? 1 : 0); }
			UE_LOG(LogTemp, Display, TEXT("EyeSeaDuo t=%.0f %s: attiva %d copia %d navi %d colpi in volo %d:%s"), ST, bCl ? TEXT("OSPITE") : TEXT("HOST"), bActive ? 1 : 0, bNetCopy ? 1 : 0, Ships.Num(), Shells.Num(), *L);
		}
		if (ST > 75.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// (Claude di Simo) IN RETE: chi e' entrato, vicino al mare dove combatte chi ospita, vede la sua battaglia
	if (EyeNet::IsClient(this))
	{
		const AEyeNetState* NS = AEyeNetState::Get(this);
		const bool bHigh = AEyeTerraSpace::AltitudeOf(this, Me) > 100000.f;
		const bool bCopy = NS && NS->Sea.bActive && !bHigh && FVector::Dist2D(Me, NS->Sea.Center) < 70000.f;
		if (bCopy != bNetCopy) { Deactivate(); bNetCopy = bCopy; CheckTimer = 0.f; }
		if (bNetCopy)
		{
			ClientSync();
			UpdateShips(Dt, Me);
			UpdateShells(Dt, Me);
			return;
		}
	}
	CheckTimer -= Dt;
	if (CheckTimer <= 0.f)
	{
		CheckTimer = 3.f;
		// in alto (sopra 1 km) o nello spazio le corazzate non ci sono: si vedrebbero navi da mare tra le stelle
		// (Claude di Simo) chi ospita la tiene accesa finche' c'e' un giocatore vicino, e la accende anche vicino a chi e' entrato
		TArray<AEyeSurvivor*> All;
		if (EyeNet::IsNet(this) && !EyeNet::IsClient(this)) { EyeNet::Survivors(this, All); All.Remove(P); }
		All.Insert(P, 0);
		bool bAnyNear = false;
		for (const AEyeSurvivor* S : All)
		{
			if (S && AEyeTerraSpace::AltitudeOf(this, S->GetActorLocation()) <= 100000.f && FVector::Dist2D(S->GetActorLocation(), SeaCenter) <= 70000.f) { bAnyNear = true; }
		}
		if (bActive && !bAnyNear)
		{
			Deactivate();
		}
		for (const AEyeSurvivor* S : All)
		{
			if (bActive || !S || AEyeTerraSpace::AltitudeOf(this, S->GetActorLocation()) > 100000.f) { continue; }
			FVector Sea;
			if (FindSea(S->GetActorLocation(), Sea)) { Activate(Sea); }
		}
	}
	if (!bActive)
	{
		PublishNet();
		return;
	}
	UpdateShips(Dt, Me);
	UpdateShells(Dt, Me);
	PublishNet();
	HornTimer -= Dt;
	if (HornTimer <= 0.f && Ships.Num())
	{
		HornTimer = FMath::FRandRange(25.f, 55.f);
		const FEyeWarship& S = Ships[FMath::RandRange(0, Ships.Num() - 1)];
		if (S.Root && UEyeSfx::Get(this)) { UEyeSfx::Get(this)->PlayFar(TEXT("ship_horn"), S.Pos, 1.f, S.Side ? 0.8f : 1.f, 90000.f); }
	}
}

// ----------------------------------------------------------------------
// (Claude di Simo) IN RETE
// ----------------------------------------------------------------------
FVector AEyeSeaWar::NearestPlayer(const FVector& Pos, float& OutDist) const
{
	OutDist = 1e12f;
	FVector Best = Pos;
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	if (All.Num() == 0) { if (AEyeSurvivor* Me = ThePlayer(this)) { All.Add(Me); } }
	for (const AEyeSurvivor* S : All)
	{
		if (!S || S->IsDead()) { continue; }
		const float D = FVector::Dist(S->GetActorLocation(), Pos);
		if (D < OutDist) { OutDist = D; Best = S->GetActorLocation(); }
	}
	return Best;
}

void AEyeSeaWar::PublishNet()
{
	if (!EyeNet::IsNet(this) || EyeNet::IsClient(this)) { return; }
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	FEyeNetSea& N = NS->Sea;
	N.bActive = bActive;
	N.Center = SeaCenter;
	N.Ships.SetNum(bActive ? Ships.Num() : 0);
	for (int32 i = 0; i < N.Ships.Num(); ++i)
	{
		const FEyeWarship& S = Ships[i];
		FEyeNetWarship& X = N.Ships[i];
		X.Gen = S.Gen;
		X.Side = (uint8)S.Side;
		X.Size = (uint8)FMath::Clamp(FMath::RoundToInt(S.Size * 100.f), 1, 255);
		X.Flags = (S.bSinking ? 1 : 0) | (!S.Root ? 2 : 0);
		X.Target = (int8)FMath::Clamp(S.Target, -1, 127);
		X.HP = (uint8)FMath::Clamp(FMath::RoundToInt(S.HP / FMath::Max(S.MaxHP, 1.f) * 255.f), 0, 255);
		X.Pos = FVector(S.Pos.X, S.Pos.Y, 0.f);
		X.Yaw = S.Yaw;
		X.Speed = S.bSinking ? 0.f : S.Speed;
		X.SinkTime = S.SinkTime;
	}
}

void AEyeSeaWar::ClientSync()
{
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	if (bAskHoles && GetWorld()->GetTimeSeconds() > HoleAskT)
	{
		// (Claude di Simo) navi nuove qui: i buchi che hanno gia' li chiedo a chi ospita
		bAskHoles = false;
		HoleAskT = GetWorld()->GetTimeSeconds() + 1.f;
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_WarHoles(0); }
	}
	const FEyeNetSea& N = NS->Sea;
	if (!bActive)
	{
		bActive = true;
		if (AEyeSurvivor* P = ThePlayer(this)) { P->ShowMessage(TEXT("SUL MARE SI COMBATTE"), 2.5f, false); }
	}
	SeaCenter = FVector(N.Center.X, N.Center.Y, SeaZ);
	if (Ships.Num() > N.Ships.Num())
	{
		for (int32 i = N.Ships.Num(); i < Ships.Num(); ++i) { if (Ships[i].Root) { Ships[i].Root->DestroyComponent(true); } }
		Ships.SetNum(N.Ships.Num());
	}
	if (Ships.Num() < N.Ships.Num()) { Ships.SetNum(N.Ships.Num()); }
	for (int32 i = 0; i < N.Ships.Num(); ++i)
	{
		const FEyeNetWarship& X = N.Ships[i];
		FEyeWarship& S = Ships[i];
		if (X.Flags & 2)
		{
			// affondata del tutto: ne arriva un'altra fra un po'
			if (S.Root) { S.Root->DestroyComponent(true); S.Root = nullptr; S.Turrets.Reset(); S.Funnels.Reset(); }
			S.Respawn = 1.f;
			S.Gen = X.Gen;
			continue;
		}
		if (!S.Root || S.Gen != X.Gen)
		{
			// una nave nuova: la stessa che ha chi ospita (fazione e misura bastano: la forma non ha niente a caso)
			if (S.Root) { S.Root->DestroyComponent(true); }
			S = FEyeWarship();
			S.Gen = X.Gen;
			S.Side = X.Side;
			S.Size = X.Size / 100.f;
			S.MaxHP = S.HP = 60.f * S.Size * S.Size;
			S.Phase = i * 1.7f;
			S.Pos = S.NetPos = FVector(X.Pos.X, X.Pos.Y, SeaZ);
			S.NetRecv = X.Pos;
			S.Yaw = S.NetYaw = X.Yaw;
			S.Root = BuildShip(S);
			S.Root->SetWorldLocationAndRotation(S.Pos, FRotator(0.f, S.Yaw, 0.f));
			const float Res = 45.f * S.Size;
			EyeBlocks::Blockify(S.Root, Res, false);
			for (USceneComponent* Tu : S.Turrets) { EyeBlocks::Blockify(Tu, Res, false); }
			for (USceneComponent* Fn : S.Funnels) { EyeBlocks::Blockify(Fn, Res, false); }
			bAskHoles = true;   // (Claude di Simo) i buchi che aveva gia'
		}
		if (!S.NetRecv.Equals(X.Pos, 1.f)) { S.NetRecv = X.Pos; S.NetPos = X.Pos; }
		S.NetYaw = X.Yaw;
		S.Speed = X.Speed;
		S.Target = X.Target;
		S.HP = X.HP / 255.f * S.MaxHP;
		if ((X.Flags & 1) && !S.bSinking) { StartSinking(S); S.SinkTime = X.SinkTime; }
	}
}

void AEyeSeaWar::SendHit(const FEyeWarship& S, const FVector& At, float Radius)
{
	if (!EyeNet::IsNet(this) || EyeNet::IsClient(this) || !S.Root) { return; }
	if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_SeaHit((int32)(&S - Ships.GetData()), S.Root->GetComponentTransform().InverseTransformPosition(At), Radius); }
	// (Claude di Simo) tenuto da parte per chi entra dopo
	FEyeNetHole& H = Holes.AddDefaulted_GetRef();
	H.Idx = (int16)(&S - Ships.GetData());
	H.Gen = S.Gen;
	H.Radius = (uint16)FMath::Clamp(FMath::RoundToInt(Radius), 1, 65535);
	H.Local = S.Root->GetComponentTransform().InverseTransformPosition(At);
	if (Holes.Num() > 600) { Holes.RemoveAt(0, 100); }
}

void AEyeSeaWar::NetSalvo(int32 Ship, const TArray<FVector_NetQuantize10>& Shots)
{
	if (!bNetCopy || !Ships.IsValidIndex(Ship) || !Ships[Ship].Root) { return; }
	LaunchShells(Ships[Ship], Shots);
}

void AEyeSeaWar::NetHit(int32 Ship, const FVector& Local, float Radius)
{
	if (!bNetCopy || !Ships.IsValidIndex(Ship) || !Ships[Ship].Root) { return; }
	FEyeWarship& S = Ships[Ship];
	const FVector At = S.Root->GetComponentTransform().TransformPosition(Local);
	BlastShip(S, At, Radius, true);
}

void AEyeNetState::Multicast_SeaSalvo_Implementation(int32 ShipIdx, const TArray<FVector_NetQuantize10>& Shots)
{
	if (AEyeSeaWar* Sw = AEyeSeaWar::Get(this)) { Sw->NetSalvo(ShipIdx, Shots); }
}

void AEyeNetState::Multicast_SeaHit_Implementation(int32 ShipIdx, FVector_NetQuantize10 Local, float Radius)
{
	if (AEyeSeaWar* Sw = AEyeSeaWar::Get(this)) { Sw->NetHit(ShipIdx, Local, Radius); }
}

void AEyeTerraController::Server_SeaShot_Implementation(FVector_NetQuantize At, bool bBig)
{
	if (AEyeSeaWar* Sw = AEyeSeaWar::Get(this); Sw && Sw->IsActive()) { Sw->TakeShot(At, bBig); }
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I BUCHI GIA' FATTI: chi ospita tiene da parte i buchi delle navi ancora a galla (stessa generazione)
// e degli incrociatori del cielo; chi entra li chiede e li rifa' uguali.
// ---------------------------------------------------------------------------
void AEyeSeaWar::GetHoles(TArray<FEyeNetHole>& Out) const
{
	for (const FEyeNetHole& H : Holes)
	{
		if (Ships.IsValidIndex(H.Idx) && Ships[H.Idx].Root && Ships[H.Idx].Gen == H.Gen) { Out.Add(H); }
	}
}

void AEyeSeaWar::ApplyHoles(const TArray<FEyeNetHole>& In)
{
	if (!bNetCopy) { return; }
	int32 N = 0;
	for (const FEyeNetHole& H : In)
	{
		if (!Ships.IsValidIndex(H.Idx) || !Ships[H.Idx].Root || Ships[H.Idx].Gen != H.Gen) { continue; }
		FEyeWarship& S = Ships[H.Idx];
		BlastShip(S, S.Root->GetComponentTransform().TransformPosition(H.Local), (float)H.Radius, false);
		++N;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeSeaWar: rifatti %d buchi gia' fatti (di %d)"), N, In.Num());
}

void AEyeTerraController::Server_WarHoles_Implementation(uint8 Sys)
{
	TArray<FEyeNetHole> Out;
	if (Sys == 0) { if (const AEyeSeaWar* Sw = AEyeSeaWar::Get(this)) { Sw->GetHoles(Out); } }
	else if (const AEyeSkyWar* Kw = AEyeSkyWar::Get(this)) { Kw->GetHoles(Out); }
	if (Out.Num() > 0) { Client_WarHoles(Sys, Out); }
}

void AEyeTerraController::Client_WarHoles_Implementation(uint8 Sys, const TArray<FEyeNetHole>& In)
{
	if (Sys == 0) { if (AEyeSeaWar* Sw = AEyeSeaWar::Get(this)) { Sw->ApplyHoles(In); } }
	else if (AEyeSkyWar* Kw = AEyeSkyWar::Get(this)) { Kw->ApplyHoles(In); }
}
