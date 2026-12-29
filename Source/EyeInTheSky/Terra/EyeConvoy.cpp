// EYE IN THE SKY - (Claude di Manu) I CONVOGLI (EyeConvoy.h): il rimorchio, il viaggio, l'assalto, i premi. I modelli: Tools/convogli_blender.py.
#include "Terra/EyeConvoy.h"
#include "Terra/EyeAncients.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeCubes.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Algo/Reverse.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float HookX = 270.f, HalfL = 182.f, HalfW = 104.f, Tall = 235.f, Tough = 1100.f;   // il rimorchio: il gancio, mezzo lungo, mezzo largo, alto; la vita
	const TCHAR* const GCartModel[3] = { TEXT("CNV_R"), TEXT("CNV_O"), TEXT("CNV_V") };
	const FLinearColor GCartIn[3] = { FLinearColor(0.42f, 0.09f, 0.03f), FLinearColor(0.75f, 0.52f, 0.18f), FLinearColor(0.16f, 0.42f, 0.05f) };
	const TCHAR* const GCargoName[3] = { TEXT("FUSTI E MUNIZIONI"), TEXT("L'ARCA"), TEXT("LA COVATA") };
	const EyeCubes::FModel* CartCubes(int32 Side, UStaticMesh*& Model)
	{
		Model = Side >= 0 && Side < 3 ? EyeAssets::CloseBody(GCartModel[Side]) : nullptr;
		if (!Model) { return nullptr; }
		const EyeCubes::FModel& M = EyeCubes::Of(Model, GCartIn[Side], 0.5f, false);
		return M.bOk ? &M : nullptr;
	}
	/** Di che parte e' chi ha fatto il danno (-1: nessuna). */
	int32 SideOfActor(const AActor* A)
	{
		if (const AEyeSurvivor* P = Cast<AEyeSurvivor>(A)) { return FMath::Clamp((int32)P->GetFaction(), 0, 2); }
		if (const AEyeVehicle* V = Cast<AEyeVehicle>(A)) { const int32 S = V->SideNow(); return S < 3 ? S : -1; }
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A)) { return EyeTeam::IsFaction(E->GetTeam()) ? (int32)E->GetTeam() - (int32)EyeTeam::FactionFirst : 3; }
		return -1;
	}
}

// ----------------------------------------------------------------------
// Il rimorchio
// ----------------------------------------------------------------------
AEyeConvoyCart::AEyeConvoyCart()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;   // dopo che chi lo tira si e' mosso
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	bReplicates = true;
	SetReplicatingMovement(false);
	SetNetCullDistanceSquared(FMath::Square(45000.f));
	SetNetUpdateFrequency(6.f);
	AutoPossessAI = EAutoPossessAI::Disabled;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
}

void AEyeConvoyCart::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEyeConvoyCart, Puller);
	DOREPLIFETIME(AEyeConvoyCart, Side);
	DOREPLIFETIME(AEyeConvoyCart, Life);
	DOREPLIFETIME(AEyeConvoyCart, bQuiet);
}

AEyeConvoyCart* AEyeConvoyCart::Spawn(UWorld* World, AEyeVehicle* InPuller, int32 InSide, float InLife)
{
	if (!World || !InPuller || World->GetNetMode() == NM_Client) { return nullptr; }
	const FRotator R(0.f, InPuller->GetActorRotation().Yaw, 0.f);
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeConvoyCart* C = World->SpawnActor<AEyeConvoyCart>(StaticClass(), InPuller->GetActorLocation() - R.Vector() * (InPuller->GetRear() + HookX), R, SP);
	if (!C) { return nullptr; }
	C->Puller = InPuller;
	C->Side = (uint8)FMath::Clamp(InSide, 0, 2);
	C->HP = Tough * FMath::Clamp(InLife, 1.f, 100.f) / 100.f;
	C->Life = (uint8)FMath::Clamp(FMath::CeilToInt(InLife), 1, 100);
	return C;
}

int32 AEyeConvoyCart::NumCells() const { return Body ? Body->NumCells() : 0; }

FVector AEyeConvoyCart::SomeSpot() const
{
	return GetActorTransform().TransformPosition(FVector(FMath::FRandRange(-0.9f, 0.9f) * HalfL, FMath::FRandRange(-0.8f, 0.8f) * HalfW, FMath::FRandRange(90.f, 210.f)));
}

void AEyeConvoyCart::Build()
{
	bTried = true;
	UStaticMesh* Model = nullptr;
	const EyeCubes::FModel* M = CartCubes(Side, Model);
	if (!M) { UE_LOG(LogTemp, Warning, TEXT("EyeConvoglio: manca il modello del carico %d"), (int32)Side); return; }
	Body = EyeBlocks::NewMesh(this, RootComponent, M->Res, false);
	if (!Body) { return; }
	Body->bSolidShots = true;
	Body->Cells = M->Cells;
	Body->Remember();
	Body->SetShell(Model, false, GCartIn[Side], 0.5f);
	Body->BuildLater();
}

/** Attaccato al gancio: guarda il gancio, poggia sulla sua terra (l'arca dei Fedeli galleggia). */
void AEyeConvoyCart::Follow(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const AEyeVehicle* V = Puller;
	FVector At = GetActorLocation();
	const bool bPulled = V && !V->IsWrecked();
	if (!bPlaced) { Heading = GetActorRotation().Yaw; }
	if (bPulled)
	{
		const FVector Fwd = FRotator(0.f, V->GetActorRotation().Yaw, 0.f).Vector();
		const FVector Hook = V->GetActorLocation() - Fwd * (V->GetRear() + 6.f);
		FVector Dir = (Hook - At).GetSafeNormal2D();
		if (Dir.IsNearlyZero() || FVector::DistSquared2D(Hook, At) > FMath::Square(1400.f)) { Dir = Fwd; bPlaced = false; }
		const FVector New = Hook - Dir * HookX;
		const float Moved = FVector::Dist2D(New, At);
		At.X = New.X; At.Y = New.Y;
		if (!bPlaced) { At.Z = V->GetActorLocation().Z; }
		Heading = Dir.Rotation().Yaw;
		DustT -= Moved;
		if (DustT <= 0.f && Moved > 1.f && Side != 1)
		{
			DustT = 190.f;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At - Dir * 170.f + FVector(0.f, 0.f, 20.f), 2, 90.f, Side == 2 ? FLinearColor(0.12f, 0.16f, 0.08f) : FLinearColor(0.26f, 0.22f, 0.18f), 1.6f, 35.f); }
		}
	}
	if (W && W->IsAreaReady(At, 0))
	{
		const FVector F = FRotator(0.f, Heading, 0.f).Vector();
		const float C = W->GroundNear(At, 260.f);
		// un muro o una maceria davanti (o dietro) non e' una salita: il rimorchio lo sfonda, come fa il mezzo che lo tira
		SmashT -= Dt;
		auto Low = [&](float Dx)
		{
			const FVector P = At + F * Dx;
			const float G = W->GroundNear(P, 260.f);
			if (G < C + 170.f) { return FMath::Max(G, C - 170.f); }
			if (bPulled && SmashT <= 0.f && HasAuthority())
			{
				SmashT = 0.12f;
				for (float Lat = -HalfW; Lat <= HalfW + 1.f; Lat += HalfW) { W->Carve(FVector(P.X, P.Y, C + 130.f) + FVector(-F.Y, F.X, 0.0) * Lat, 125.f, false, 10); }
				if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(TEXT("block_break"), P, 0.8f, 0.7f, 4000.f); }
			}
			return C;
		};
		const float A = Low(130.f), B = Low(-130.f);
		const float Want = FMath::Max((A + B) * 0.5f, C - 15.f) + (Side == 1 ? 14.f + 7.f * FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7f + GetUniqueID() % 7) : 0.f);
		At.Z = bPlaced ? FMath::Clamp(FMath::FInterpTo(At.Z, Want, Dt, 9.f), Want - 60.f, Want + 60.f) : Want;   // un gradone non lo lascia per aria
		Tilt = FMath::FInterpTo(Tilt, FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(A - B, 260.f)), -24.f, 24.f), Dt, 7.f);
		bPlaced = true;
	}
	SetActorLocationAndRotation(At, FRotator(Tilt, Heading, 0.f));
}

void AEyeConvoyCart::Tick(float Dt)
{
	Super::Tick(Dt);
	if (Side > 2) { return; }
	if (Life == 0)
	{
		if (!bBurst) { Burst(); }
		return;
	}
	Follow(Dt);
	if (!bTried) { Build(); }
	// i cubetti dicono quanto carico resta, su tutti i computer
	LooseT -= Dt;
	if (Body && LooseT <= 0.f)
	{
		LooseT = 0.4f;
		if (Body->Intact() > 0.41f + 0.65f * Life / 100.f) { Chip(SomeSpot(), 60.f); }
		if (bBitten)
		{
			bBitten = false;
			UStaticMesh* Model = nullptr;
			if (const EyeCubes::FModel* M = CartCubes(Side, Model)) { EyeCubes::DropLoose(Body, *M, true); }
		}
	}
	if (HasAuthority() && ParkT > 0.f && (ParkT -= Dt) <= 0.f) { bQuiet = true; Life = 0; }
}

void AEyeConvoyCart::Chip(const FVector& At, float Damage)
{
	if (!Body) { return; }
	FVector L = GetActorTransform().InverseTransformPosition(At);
	L = FVector(FMath::Clamp(L.X, -HalfL, HalfL), FMath::Clamp(L.Y, -HalfW, HalfW), FMath::Clamp(L.Z, 30.0, (double)Tall));
	const FVector P = GetActorTransform().TransformPosition(L);
	const float R = FMath::Clamp(Damage * 0.55f, 13.f, 80.f);
	// il colpo si ferma sul bordo della scatola: si cerca il carico un po' piu' dentro
	const FVector In = (GetActorLocation() + FVector(0.f, 0.f, 120.f) - P) * 0.12f;
	for (int32 k = 0; k < 4; ++k) { if (Body->Blast(P + In * (float)k, R) > 0) { bBitten = true; break; } }
}

void AEyeConvoyCart::Hurt(float Damage, const FVector& At, int32 BySide)
{
	if (!HasAuthority() || Life == 0 || ParkT > 0.f || BySide == Side || Damage <= 0.f) { return; }
	HP -= Damage;
	if (BySide >= 0) { LastBy = BySide; }
	Chip(At, Damage);
	Life = HP <= 0.f ? 0 : (uint8)FMath::Clamp(FMath::CeilToInt(100.f * HP / Tough), 1, 100);
	if (Life == 0) { Burst(); ForceNetUpdate(); }
}

float AEyeConvoyCart::TakeDamage(float Damage, const FDamageEvent& Event, AController* By, AActor* Causer)
{
	if (Damage <= 0.f || Life == 0 || Causer == this || (Causer && Causer == Puller)) { return 0.f; }
	const int32 S = SideOfActor(Causer);
	if (S == Side && EyeImpact::Now().Hit != EyeImpact::Mend) { return 0.f; }   // il proprio carico non si rompe
	FVector At = GetActorLocation() + FVector(0.f, 0.f, 140.f);
	if (Event.IsOfType(FPointDamageEvent::ClassID)) { At = static_cast<const FPointDamageEvent&>(Event).HitInfo.ImpactPoint; }
	else if (Event.IsOfType(FRadialDamageEvent::ClassID)) { At = static_cast<const FRadialDamageEvent&>(Event).Origin; }
	if (!HasAuthority() && S != Side && Causer == EyeNet::LocalSurvivor(this)) { Chip(At, Damage); }   // chi spara vede subito i suoi buchi
	if (EyeNet::ForwardHit(this, Damage, Event, Causer)) { return Damage; }
	if (EyeImpact::Now().Hit == EyeImpact::Mend) { HP = FMath::Min(Tough, HP + Damage); Life = (uint8)FMath::Clamp(FMath::CeilToInt(100.f * HP / Tough), 1, 100); return 0.f; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, (At - GetActorLocation()).GetSafeNormal(), FMath::Clamp(FMath::RoundToInt(Damage / 8.f), 3, 16), GCartIn[FMath::Min<int32>(Side, 2)] * 2.f, 600.f); }
	Hurt(Damage, At, S);
	return Damage;
}

void AEyeConvoyCart::Park(float Seconds) { Puller = nullptr; ParkT = Seconds; }

/** Il carico va in pezzi (o, vuoto, si smonta). */
void AEyeConvoyCart::Burst()
{
	bBurst = true;
	const FVector C = GetActorLocation() + FVector(0.f, 0.f, 110.f);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (Body)
	{
		EyeCubes::Crumble(this, Body->Cells, Body->Res, Body->GetComponentTransform(), bQuiet ? FVector::ZeroVector : C, bQuiet ? 40 : 110);
		Body->DestroyComponent();
		Body = nullptr;
	}
	if (!bQuiet)
	{
		if (FX && Side == 0) { FX->Fireball(C, 420.f); FX->Smoke(C, 12, 220.f, FLinearColor(0.05f, 0.045f, 0.04f), 4.f, 160.f); }
		else if (FX) { FX->Flash(C, Side == 1 ? FLinearColor(1.f, 0.8f, 0.4f) : FLinearColor(0.3f, 1.f, 0.15f), 26.f, 2200.f, 0.5f); FX->Smoke(C, 10, 200.f, Side == 1 ? FLinearColor(0.75f, 0.68f, 0.5f) : FLinearColor(0.14f, 0.3f, 0.05f), 3.f, 90.f); }
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(Side == 0 ? TEXT("explosion_near") : (Side == 1 ? TEXT("glass_hit") : TEXT("gore")), C, 1.f, 0.8f, 9000.f); Sx->Play(TEXT("collapse"), C, 0.7f, 1.2f, 9000.f); }
		if (HasAuthority() && Side == 0) { if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(C, 240.f, 45.f, this); } }   // i fusti scoppiano davvero
	}
	if (HasAuthority()) { SetLifeSpan(4.f); }
}

bool AEyeConvoyCart::PushOut(const UObject* Ctx, FVector& Feet, float Radius)
{
	const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	bool bAny = false;
	if (!World) { return false; }
	for (TActorIterator<AEyeConvoyCart> It(World); It; ++It)
	{
		if (It->Life == 0 || FVector::DistSquared2D(It->GetActorLocation(), Feet) > FMath::Square(HalfL + Radius + 60.f)) { continue; }
		const FTransform T(FRotator(0.f, It->Heading, 0.f), It->GetActorLocation());
		FVector Q = T.InverseTransformPosition(Feet);
		const double X = HalfL + Radius - FMath::Abs(Q.X), Y = HalfW + Radius - FMath::Abs(Q.Y);
		if (X <= 0.0 || Y <= 0.0 || Q.Z < -110.0 || Q.Z > Tall - 20.0) { continue; }
		if (X < Y) { Q.X += FMath::Sign(Q.X == 0.0 ? 1.0 : Q.X) * (X + 1.0); } else { Q.Y += FMath::Sign(Q.Y == 0.0 ? 1.0 : Q.Y) * (Y + 1.0); }
		const FVector Out = T.TransformPosition(Q);
		Feet.X = Out.X; Feet.Y = Out.Y;
		bAny = true;
	}
	return bAny;
}

AEyeConvoyCart* AEyeConvoyCart::Touching(const UObject* Ctx, const FTransform& Box, float InLen, float InWid, const AEyeVehicle* Mine)
{
	const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeConvoyCart> It(World); It; ++It)
	{
		if (It->Life == 0 || (Mine && It->Puller == Mine) || FVector::DistSquared(It->GetActorLocation(), Box.GetLocation()) > FMath::Square(HalfL + InLen + 120.f)) { continue; }
		const FTransform T(FRotator(0.f, It->Heading, 0.f), It->GetActorLocation());
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector K = i == 4 ? FVector::ZeroVector : FVector(i < 2 ? 1.f : -1.f, i % 2 ? 1.f : -1.f, 0.f);
			const FVector A = Box.InverseTransformPosition(T.TransformPosition(K * FVector(HalfL, HalfW, 0.f))), B = T.InverseTransformPosition(Box.TransformPosition(K * FVector(InLen, InWid, 0.f)));
			if ((FMath::Abs(A.X) < InLen && FMath::Abs(A.Y) < InWid) || (FMath::Abs(B.X) < HalfL && FMath::Abs(B.Y) < HalfW)) { return *It; }
		}
	}
	return nullptr;
}

// ----------------------------------------------------------------------
// Il viaggio (chi ospita)
// ----------------------------------------------------------------------
namespace
{
	constexpr float Off[3] = { 0.f, 2300.f, 3350.f };   // il carro davanti, poi i due rimorchi
	constexpr float RealNear = 27000.f, RealFar = 38000.f;
	constexpr float DryMul = 0.6f;

	struct FRun
	{
		bool bOn = false, bReal = false, bAmbush = false;
		int32 Id = 0, City = -1, K = 0, Cargo = 0, By = 255, AmbSide = 3, Spawned = 0, Hops = 0;
		TArray<FVector> Pts;
		TArray<float> Cum;
		float Len = 0.f, Head = 0.f, DoomAt = -1.f, AmbushAt = -1.f, EndWait = 0.f;
		float Life[2] = { 100.f, 100.f };
		float At[3] = { 0.f, 0.f, 0.f }, Was[3] = { 0.f, 0.f, 0.f }, Still[3] = { 0.f, 0.f, 0.f };
		bool bGone[3] = { false, false, false };
		TWeakObjectPtr<AEyeVehicle> Cars[3];
		TWeakObjectPtr<AEyeConvoyCart> Carts[2];
	};
	struct FSeen { uint8 State = 255; float Total = 0.f, Near = 0.f; double Hunt = -1000.0; };
	struct FConvoys
	{
		TWeakObjectPtr<UWorld> World;
		FRun Run[3];
		bool bDry[3] = { false, false, false };
		TArray<TWeakObjectPtr<AEyeVehicle>> Parked;
		TMap<int32, FSeen> Seen;
		TMap<int32, FVector> Shown;
		int32 NextId = 1, Round = -1, Warm = 0;
		float LocalT = 0.f, WarmT = 0.f;
		bool bInit = false;
		// le prove
		float ForceDoom = -1.f;
		int32 Departed = 0, Arrived = 0, Lost = 0;
	};
	FConvoys& Con(const UObject* Ctx)
	{
		static FConvoys D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FConvoys(); D.World = Ctx->GetWorld(); }
		return D;
	}
	bool Testing() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeConvoglioTest")); return b; }

	FVector PosAt(const FRun& R, float S)
	{
		if (R.Pts.Num() == 0) { return FVector::ZeroVector; }
		S = FMath::Clamp(S, 0.f, R.Len);
		for (int32 i = 1; i < R.Pts.Num(); ++i) { if (S <= R.Cum[i]) { return FMath::Lerp(R.Pts[i - 1], R.Pts[i], (S - R.Cum[i - 1]) / FMath::Max(1.f, R.Cum[i] - R.Cum[i - 1])); } }
		return R.Pts.Last();
	}
	/** Dove sta lungo la strada, cercando vicino a dov'era. */
	float AlongAt(const FRun& R, const FVector& P, float Old)
	{
		float Best = Old, Bd = 1e30f;
		for (float S = FMath::Max(0.f, Old - 1500.f); S <= FMath::Min(R.Len, Old + 4000.f); S += 100.f)
		{
			const float D = FVector::DistSquared2D(PosAt(R, S), P);
			if (D < Bd) { Bd = D; Best = S; }
		}
		return Best;
	}
	/** Da un punto all'altro girando attorno a gradini, muri e acqua (una griglia da 4 metri): dritto passava sopra balze di cinque metri e i rimorchi restavano a mezz'aria. */
	void Wind(TArray<FVector>& Out, const FVector& A, const FVector& Z, AEyeVoxelWorld* W, const FGenerator& Gen)
	{
		constexpr double Cell = 400.0;
		constexpr int32 Side = 22, MaxSteps = 9000;   // quanto si puo' allontanare dalla linea dritta, in caselle
		auto CellOf = [](const FVector& P) { return FIntPoint(FMath::FloorToInt(P.X / Cell), FMath::FloorToInt(P.Y / Cell)); };
		const FIntPoint From = CellOf(A), To = CellOf(Z);
		if (From == To) { return; }
		TMap<FIntPoint, float> High;
		auto H = [&](const FIntPoint& C)
		{
			if (const float* K = High.Find(C)) { return *K; }
			const FVector P((C.X + 0.5) * Cell, (C.Y + 0.5) * Cell, 0.0);
			const float Raw = Gen.SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height;
			// dove il mondo c'e' gia' si guarda quello vero: palazzi, mura, buche
			const float V = W && W->IsAreaReady(FVector(P.X, P.Y, Raw * VoxelSize), 0) ? (float)(W->GroundZ(FVector(P.X, P.Y, Raw * VoxelSize)) / VoxelSize) : Raw;
			return High.Add(C, V);
		};
		struct FNode { FIntPoint C; float F; };
		auto Less = [](const FNode& L, const FNode& R) { return L.F < R.F; };
		TArray<FNode> Open;
		TMap<FIntPoint, float> Cost;
		TMap<FIntPoint, FIntPoint> Back;
		TSet<FIntPoint> Shut;
		const FVector2D Ln = FVector2D(To - From).GetSafeNormal();
		const float Long = FVector2D(To - From).Size();
		Open.HeapPush(FNode{ From, Long }, Less);
		Cost.Add(From, 0.f);
		int32 Steps = 0;
		bool bGot = false;
		while (Open.Num() > 0 && Steps++ < MaxSteps)
		{
			FNode N;
			Open.HeapPop(N, Less, EAllowShrinking::No);
			if (N.C == To) { bGot = true; break; }
			if (Shut.Contains(N.C)) { continue; }
			Shut.Add(N.C);
			const float Hn = H(N.C), Cn = Cost[N.C];
			for (int32 k = 0; k < 8; ++k)
			{
				static const FIntPoint Dv[8] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } };
				const FIntPoint C = N.C + Dv[k];
				if (Shut.Contains(C)) { continue; }
				const FVector2D Rel(C - From);
				const float Fw = FVector2D::DotProduct(Rel, Ln), Out2 = FMath::Abs(FVector2D::CrossProduct(Ln, Rel));
				if (Fw < -8.f || Fw > Long + 8.f || Out2 > Side) { continue; }
				const float Hc = H(C), Step = FMath::Abs(Hc - Hn) / (k < 4 ? 1.f : 1.41f);
				float Pay = Step <= 2.f ? Step * 0.12f : (Step <= 4.f ? 0.5f + (Step - 2.f) * 1.6f : 25.f + Step * 3.f);
				if (Hc <= WaterLevel + 1) { Pay += 30.f; }
				for (int32 q = 0; q < 4; ++q) { if (FMath::Abs(H(C + Dv[q]) - Hc) > 5.f) { Pay += 1.6f; } }   // non sull'orlo
				const float New = Cn + (k < 4 ? 1.f : 1.41f) * (1.f + Pay);
				if (const float* Old = Cost.Find(C); Old && *Old <= New) { continue; }
				Cost.Add(C, New);
				Back.Add(C, N.C);
				Open.HeapPush(FNode{ C, New + (float)FVector2D(To - C).Size() }, Less);
			}
		}
		if (!bGot) { return; }   // niente strada: resta la linea dritta
		TArray<FVector> Way;
		for (FIntPoint C = To; C != From; C = Back[C]) { Way.Add(FVector((C.X + 0.5) * Cell, (C.Y + 0.5) * Cell, H(C) * VoxelSize)); }
		Algo::Reverse(Way);
		for (int32 r = 0; r < 2; ++r) { const TArray<FVector> Was = Way; for (int32 i = 1; i + 1 < Way.Num(); ++i) { Way[i] = (Was[i - 1] + Was[i] * 2.0 + Was[i + 1]) * 0.25; } }   // le curve morbide
		for (int32 i = 1; i + 2 < Way.Num(); i += 2) { Out.Add(Way[i]); }
	}
	/** La strada: dallo scalo dei rifornimenti, lontano dal fronte, passa accanto al campo e segue il corridoio fino alla trincea. */
	void Lay(FRun& R, const EyeFrontline::FGraph& G, int32 Side, const FGenerator& Gen, AEyeVoxelWorld* W)
	{
		const FVector In = (G.Line[Side][0] - G.Camp[Side]).GetSafeNormal2D(), Lat = FVector(-In.Y, In.X, 0.f) * (Side & 1 ? -1.f : 1.f);
		R.Pts.Reset(); R.Cum.Reset();
		// lo scalo: 240 metri di fianco o dietro, dove il terreno e' piu' piano e asciutto e nessun altro ha il campo
		const FVector Gate = G.Camp[Side] + In * 500.f + Lat * 2400.f;
		FVector Best = Gate + Lat * 24000.f;
		float Low = 1e9f;
		for (int32 a = -2; a <= 3; ++a)
		{
			const FVector D = Lat.RotateAngleAxis((Side & 1 ? -1.f : 1.f) * a * 20.f, FVector::UpVector);
			float Cost = FMath::Abs(a) * 1.5f, Was = -1.f;
			for (int32 k = 0; k <= 16; ++k)
			{
				const FVector P = Gate + D * (k * 1500.f);
				const float Hg = Gen.SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height;
				Cost += (Hg <= WaterLevel + 1 ? 30.f : 0.f) + (Was >= 0.f ? FMath::Max(0.f, FMath::Abs(Hg - Was) - 4.f) * 1.5f : 0.f);
				for (int32 o = 0; o < 3; ++o) { if (o != Side && G.Has[o] && FVector::DistSquared2D(P, G.Camp[o]) < FMath::Square(14000.f)) { Cost += 40.f; } }
				Was = Hg;
			}
			if (Cost < Low) { Low = Cost; Best = Gate + D * 24000.f; }
		}
		R.Pts.Add(Best);
		R.Pts.Add(Gate);
		for (int32 j = 0; j <= R.K; ++j)   // di fianco alle trincee di mezzo, dietro l'ultima (davanti ci sono i sacchi, dietro il carro parcheggiato)
		{
			const FVector D = j == 0 ? In : (G.Line[Side][j] - G.Line[Side][j - 1]).GetSafeNormal2D();
			const FVector L(-D.Y * (Side & 1 ? -1.f : 1.f), D.X * (Side & 1 ? -1.f : 1.f), 0.f);
			if (j < R.K) { R.Pts.Add(G.Line[Side][j] - D * 1500.f + L * 2900.f); R.Pts.Add(G.Line[Side][j] + D * 1500.f + L * 2900.f); }
			else { const FVector E = G.Line[Side][j] - D * 2900.f + L * 700.f; if (FVector::DotProduct(E - R.Pts.Last(), D) > 800.0) { R.Pts.Add(E); } else { R.Pts.Add(R.Pts.Last() + D * 900.f); } }
		}
		const TArray<FVector> Key = R.Pts;
		R.Pts.Reset();
		for (int32 i = 0; i < Key.Num(); ++i) { if (i > 0) { Wind(R.Pts, Key[i - 1], Key[i], W, Gen); } R.Pts.Add(Key[i]); }
		R.Cum.Add(0.f);
		for (int32 i = 1; i < R.Pts.Num(); ++i) { R.Cum.Add(R.Cum.Last() + FVector::Dist2D(R.Pts[i], R.Pts[i - 1])); }
		R.Len = R.Cum.Last();
	}
	FVector Floor(AEyeVoxelWorld* W, FVector P)
	{
		P.Z = W->IsAreaReady(P, 0) ? W->GroundZ(P) : W->GetGen().SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * (double)VoxelSize;
		return P;
	}
	/** I mezzi veri tornano un punto che cammina. */
	void Fold(FRun& R)
	{
		for (int32 i = 0; i < 2; ++i) { if (AEyeConvoyCart* C = R.Carts[i].Get()) { R.Life[i] = C->GetLife(); C->Destroy(); } R.Carts[i] = nullptr; }
		for (int32 i = 0; i < 3; ++i)
		{
			if (AEyeVehicle* V = R.Cars[i].Get()) { if (V->IsWrecked()) { R.bGone[i] = true; if (i > 0) { R.Life[i - 1] = 0.f; } } if (!V->HasDriver()) { V->Destroy(); } }
			R.Cars[i] = nullptr;
			R.Still[i] = 0.f;
		}
		R.bReal = false;
		R.Spawned = 0;
	}
}

float EyeConvoy::Supply(const UObject* Ctx, int32 Side) { return Side >= 0 && Side < 3 && Con(Ctx).bDry[Side] ? DryMul : 1.f; }

const FEyeNetConvoy* EyeConvoy::Of(const UObject* Ctx, int32 Side)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	return N ? N->Conquest.Convoys.FindByPredicate([Side](const FEyeNetConvoy& C) { return C.Side == Side && C.State == 0; }) : nullptr;
}

FVector EyeConvoy::Where(const UObject* Ctx, const FEyeNetConvoy& C)
{
	FVector Sum = FVector::ZeroVector;
	int32 Num = 0;
	for (TActorIterator<AEyeConvoyCart> It(Ctx->GetWorld()); It; ++It) { if (It->GetSide() == C.Side && It->GetLife() > 0 && FVector::DistSquared2D(It->GetActorLocation(), C.At) < FMath::Square(6000.f)) { Sum += It->GetActorLocation(); ++Num; } }
	if (Num > 0) { return Sum / Num; }
	const FVector* S = Con(Ctx).Shown.Find(C.Id);
	return S ? *S : FVector(C.At);
}

bool EyeConvoy::CanSee(const AEyeSurvivor* P, const FEyeNetConvoy& C)
{
	if (!P || C.State != 0) { return false; }
	if (P->GetFaction() == C.Side) { return true; }
	return FVector::Dist2D(P->GetActorLocation(), C.At) < 25000.0 || HasBonus(P, P->GetFaction(), EBonus::Radar);
}

/** Una volta al secondo. */
void AEyeWar::ConvoyTick(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who)
{
	using namespace EyeFrontline;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !N || !H || !W) { return; }
	const FEyeNetFrontline& F = N->Frontline;
	FConvoys& D = Con(this);
	S.Store.SetNumZeroed(3);
	S.NextConvoy.SetNumZeroed(3);
	S.Convoys.RemoveAll([&S](const FEyeNetConvoy& C) { return C.State != 0 && S.Clock > C.End + 14.f; });
	auto Rider = [&Who](const FVector& P) { double Near = 1e30; for (const AEyeSurvivor* A : Who) { if (A) { Near = FMath::Min(Near, FVector::Dist2D(A->GetActorLocation(), P)); } } return Near; };
	// i mezzi dei convogli gia' arrivati restano a difendere la trincea; quando non serve piu' nessuno se ne vanno
	for (int32 i = D.Parked.Num() - 1; i >= 0; --i)
	{
		AEyeVehicle* V = D.Parked[i].Get();
		if (!V || V->IsWrecked()) { D.Parked.RemoveAt(i); continue; }
		if (!V->HasDriver() && Rider(V->GetActorLocation()) > (D.Parked.Num() > 6 ? 5000.0 : 24000.0)) { V->Destroy(); D.Parked.RemoveAt(i); }
	}
	if (F.Stage == Pause || D.Round != F.Round)
	{
		for (int32 s = 0; s < 3; ++s) { if (D.Run[s].bOn && (F.Stage == Pause || D.Run[s].City != F.City)) { Fold(D.Run[s]); const int32 Id = D.Run[s].Id; S.Convoys.RemoveAll([Id](const FEyeNetConvoy& C) { return C.Id == Id; }); D.Run[s] = FRun(); } S.NextConvoy[s] = 0.f; }
		D.Round = F.Round;
		if (F.Stage == Pause) { return; }
	}
	for (int32 s = 0; s < 3; ++s)
	{
		FRun& R = D.Run[s];
		if (!R.bOn)
		{
			// dove serve: la citta' dove combattono i giocatori di questa fazione (se no il fronte), alla trincea piu' avanzata
			int32 City = F.City, Votes = 0;
			for (const FEyeNetBase& B : S.Bases)
			{
				if (B.Side != s || B.State != 1 || B.City == F.City || !Live.Contains((int32)B.City)) { continue; }
				int32 V = 0;
				for (const AEyeSurvivor* A : Who) { V += A && A->GetFaction() == s && EyeFrontline::Here(A) == B.City ? 1 : 0; }
				if (V > Votes) { Votes = V; City = B.City; }
			}
			const FGraph* G = GraphOf(this, City);
			const int32 K = G && G->Has[s] && BaseUp(this, City, s) ? (Besieging(this, s, City) ? Lines(this, s, City) : NumLines) - 1 : -1;
			if (K < 0) { S.NextConvoy[s] = 0.f; continue; }
			if (S.NextConvoy[s] <= 0.f) { S.NextConvoy[s] = S.Clock + (Testing() ? 4.f : 40.f); }
			if (S.Clock < S.NextConvoy[s]) { continue; }
			if (S.Store[s] < 8) { S.NextConvoy[s] = S.Clock + 15.f; continue; }
			R = FRun();
			R.bOn = true;
			R.Id = D.NextId++;
			R.City = City;
			R.K = K;
			R.Cargo = FMath::Clamp(S.Store[s], 8, 240);
			S.Store[s] = 0;
			Lay(R, *G, s, W->GetGen(), W);
			R.Head = FMath::Min(Off[2] + 300.f, R.Len);
			for (int32 i = 0; i < 3; ++i) { R.At[i] = FMath::Max(0.f, R.Head - Off[i]); }
			// chi lo aspetta: chi tiene la citta', o un'altra fazione che combatte qui
			const int32 Gov = CityGovernor(this, City);
			R.AmbSide = Gov != s ? Gov : (s + 1 + FMath::RandHelper(2)) % 3;
			if (R.AmbSide < 3 && Gov == s && S.Garrison[City * Sides + R.AmbSide] < 12) { R.AmbSide = (int32)Neutral; }
			if (FMath::FRand() < 0.5f) { R.AmbushAt = R.Len * FMath::FRandRange(0.45f, 0.75f); }
			if (FMath::FRand() < 0.22f) { R.DoomAt = R.Len * FMath::FRandRange(0.4f, 0.9f); }
			if (Testing()) { R.DoomAt = -1.f; R.AmbushAt = -1.f; }
			FEyeNetConvoy& C = S.Convoys.AddDefaulted_GetRef();
			C.Id = R.Id; C.Side = (uint8)s; C.City = (int16)City; C.Line = (uint8)K; C.Cargo = (int16)R.Cargo; C.Born = S.Clock;
			C.At = Floor(W, PosAt(R, R.Head));
			++D.Departed;
			UE_LOG(LogTemp, Display, TEXT("EyeConvoglio: parte il %d dei %s verso la trincea %d, carico %d, strada %.0f m"), R.Id, SideName(s), K + 1, R.Cargo, R.Len / 100.f);
			continue;
		}
		const int32 RunId = R.Id;
		FEyeNetConvoy* C = S.Convoys.FindByPredicate([RunId](const FEyeNetConvoy& X) { return X.Id == RunId; });
		const FGraph* G = GraphOf(this, R.City);
		if (!C || !G || !G->Has[s]) { Fold(R); S.Convoys.RemoveAll([RunId](const FEyeNetConvoy& X) { return X.Id == RunId; }); R = FRun(); S.NextConvoy[s] = S.Clock + EyeConvoy::Every; continue; }
		const FVector HeadPos = PosAt(R, R.Head);
		const double Near = FMath::Min(Rider(HeadPos), Rider(PosAt(R, R.Head - Off[2])));
		if (!R.bReal && Near < RealNear && W->IsAreaReady(HeadPos, 1)) { R.bReal = true; R.Spawned = 0; }
		else if (R.bReal && Near > RealFar) { Fold(R); }
		bool bThere = false;
		if (!R.bReal)
		{
			R.Head = FMath::Min(R.Len, R.Head + EyeConvoy::Pace);
			for (int32 i = 0; i < 3; ++i) { R.At[i] = FMath::Max(0.f, R.Head - Off[i]); }
			if (R.DoomAt > 0.f && R.Head > R.DoomAt) { R.Life[0] = R.Life[1] = 0.f; R.By = R.AmbSide; }
			bThere = R.Head >= R.Len;
		}
		else
		{
			// i mezzi arrivano uno al secondo, ognuno al suo posto in fila
			if (R.Spawned < 3)
			{
				const int32 i = R.Spawned;
				const FVector P = Floor(W, PosAt(R, R.At[i])), Go = PosAt(R, R.At[i] + 600.f) - PosAt(R, R.At[i]);
				if (R.bGone[i] || (i > 0 && R.Life[i - 1] <= 0.f)) { ++R.Spawned; }
				else if (W->IsAreaReady(P, 0))
				{
					++R.Spawned;
					if (AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), i == 0 ? EEyeVehicleKind::Tank : EEyeVehicleKind::Jeep, P + FVector(0.f, 0.f, 6.f), Go.Rotation().Yaw))
					{
						V->MakeArmy((uint8)(EyeTeam::FactionFirst + s), true, PosAt(R, R.At[i] + 1800.f), SideColor(s));
						V->ArmyPace = EyeConvoy::Pace;
						R.Cars[i] = V;
						if (i > 0) { R.Carts[i - 1] = AEyeConvoyCart::Spawn(GetWorld(), V, s, R.Life[i - 1]); }
					}
				}
			}
			int32 Fight[4] = { 0, 0, 0, 0 };
			float Lead = 1e9f;
			bThere = R.Spawned >= 3;
			for (int32 i = 0; i < R.Spawned; ++i)
			{
				AEyeVehicle* V = R.Cars[i].Get();
				AEyeConvoyCart* Q = i > 0 ? R.Carts[i - 1].Get() : nullptr;
				if (R.bGone[i]) { continue; }
				if (Q) { R.Life[i - 1] = Q->GetLife(); if (Q->GetLastBy() >= 0) { R.By = Q->GetLastBy(); } }
				if (!V || V->IsWrecked())
				{
					// senza chi lo tira il rimorchio e' perso
					R.bGone[i] = true;
					if (V && V->GetHitSide() >= 0) { R.By = V->GetHitSide(); }
					if (i > 0) { R.Life[i - 1] = 0.f; if (Q) { Q->Hurt(1e6f, Q->GetActorLocation(), R.By < 4 ? R.By : 3); } }
					continue;
				}
				if (i > 0 && R.Life[i - 1] <= 0.f) { D.Parked.Add(V); V->ArmyPace = 0.f; V->SetArmyGoal(V->GetActorLocation()); R.bGone[i] = true; continue; }   // carico perso: il mezzo resta a combattere
				const FVector P = V->GetActorLocation();
				R.At[i] = AlongAt(R, P, R.At[i]);
				const float Slot = FMath::Max(0.f, R.Head - Off[i]), Last = R.Len - Off[i];
				Lead = FMath::Min(Lead, R.At[i] + Off[i]);
				bThere &= R.At[i] > Last - 900.f;
				V->ArmyPace = EyeConvoy::Pace * FMath::Clamp(1.f + (Slot - R.At[i]) / 1500.f, 0.05f, 2.f);
				V->SetArmyGoal(PosAt(R, FMath::Min(R.At[i] + 1500.f, FMath::Max(Last, 0.f) + 850.f)));
				// fermo contro qualcosa: dopo un po' lo si rimette sulla strada
				R.Still[i] = Slot - R.At[i] > 500.f && FMath::Abs(R.At[i] - R.Was[i]) < 90.f && !V->HasDriver() ? R.Still[i] + 1.f : 0.f;
				R.Was[i] = R.At[i];
				if (R.Still[i] > 6.f)
				{
					R.Still[i] = 0.f;
					++R.Hops;
					const float To = R.At[i] + 700.f;
					V->DebugPlace(Floor(W, PosAt(R, To)) + FVector(0.f, 0.f, 30.f));
					UE_LOG(LogTemp, Display, TEXT("EyeConvoglio: il mezzo %d del %d era incastrato a %.0f m, rimesso sulla strada"), i, R.Id, To / 100.f);
				}
				// la scorta spara ai soldati che assaltano
				FVector Foe = FVector::ZeroVector;
				double Bd = FMath::Square(5200.0);
				for (int32 o = 0; o < 4; ++o) { FVector T; if (o != s && H->NearestUnit(P, o, T) && FVector::DistSquared(P, T) < Bd) { Bd = FVector::DistSquared(P, T); Foe = T; } }
				if (!Foe.IsZero() && !V->HasDriver())
				{
					const FVector From = P + FVector(0.f, 0.f, 220.f), To = Foe + FVector(0.f, 0.f, 90.f);
					V->AimArmy((To - P).Rotation().Yaw);
					if (W->LineOfSight(From, To)) { V->GunnerFire(((To - From).GetSafeNormal() + FMath::VRand() * 0.02f).GetSafeNormal(), V); }
				}
				// e gli assalitori sparano al carico
				if (Q)
				{
					int32 Num[4];
					H->CountNear(Q->GetActorLocation(), 3000.f, Num);
					int32 Best = -1, All = 0;
					for (int32 o = 0; o < 4; ++o) { Fight[o] = FMath::Max(Fight[o], Num[o]); if (o != s) { All += Num[o]; if (Num[o] > 0 && (Best < 0 || Num[o] > Num[Best])) { Best = o; } } }
					const int32 Hit = FMath::Max(0, All * 2 - Num[s]);   // i nostri li' attorno li tengono occupati
					if (Best >= 0 && Hit > 0) { Q->Hurt(FMath::Min(55.f, Hit * 3.2f) * FMath::FRandRange(0.5f, 1.3f), Q->SomeSpot(), Best); R.Life[i - 1] = Q->GetLife(); R.By = Best; }
				}
			}
			if (R.Spawned >= 3 && Lead < 1e8f) { R.Head = FMath::Min3(R.Len, R.Head + EyeConvoy::Pace, Lead + 1500.f); }
			// l'imboscata: una squadra si mette in mezzo alla strada
			if (R.AmbushAt > 0.f && !R.bAmbush && R.Head + 4200.f > R.AmbushAt)
			{
				R.bAmbush = true;
				const FVector On = PosAt(R, R.AmbushAt), Dir = (PosAt(R, R.AmbushAt + 400.f) - On).GetSafeNormal2D(), From = On + FVector(-Dir.Y, Dir.X, 0.f) * (R.Id & 1 ? 2600.f : -2600.f);
				const bool bOut = H->PostSquad(R.City, R.AmbSide, 7, From, HeadPos, &On);
				UE_LOG(LogTemp, Display, TEXT("EyeConvoglio: imboscata dei %s al %d %s"), SideName(R.AmbSide), R.Id, bOut ? TEXT("in campo") : TEXT("saltata"));
			}
			if (R.Head >= R.Len) { R.EndWait += 1.f; bThere |= R.EndWait > 40.f && Fight[R.AmbSide & 3] == 0; }
		}
		const float Left = (R.Life[0] + R.Life[1]) * 0.5f;
		C->Left = (uint8)FMath::Clamp(FMath::CeilToInt(Left), 0, 100);
		C->Way = (uint8)FMath::Clamp(FMath::RoundToInt(100.f * R.Head / FMath::Max(1.f, R.Len)), 0, 100);
		C->At = Floor(W, PosAt(R, FMath::Max(0.f, R.Head - (R.bReal ? Off[1] : 0.f))));
		const float Far = L->Cities[R.City].BattleRadius() + 200000.f;
		if (Left <= 0.f)
		{
			C->State = 2; C->End = S.Clock; C->By = (uint8)R.By;
			const int32 Half = R.Cargo / 2;
			if (R.By < 3 && R.By != s) { S.Goods[R.By] = FMath::Min(999, S.Goods[R.By] + Half); }
			D.bDry[s] = true;
			++D.Lost;
			Announce(R.By < 3 ? FString::Printf(TEXT("I %s DISTRUGGONO IL CONVOGLIO DEI %s: +%d RISORSE"), SideName(R.By), SideName(s), Half) : FString::Printf(TEXT("DISTRUTTO IL CONVOGLIO DEI %s"), SideName(s)), L->Cities[R.City].Center(), Far);
			UE_LOG(LogTemp, Display, TEXT("EyeConvoglio: il %d dei %s e' perso (da %d), %s, sbloccato %d volte"), R.Id, SideName(s), R.By, R.bReal ? TEXT("vero") : TEXT("lontano"), R.Hops);
			for (TWeakObjectPtr<AEyeVehicle>& V : R.Cars) { if (V.IsValid() && !V->IsWrecked()) { V->ArmyPace = 0.f; V->SetArmyGoal(V->GetActorLocation()); D.Parked.AddUnique(V); } }
			R = FRun();
			S.NextConvoy[s] = S.Clock + EyeConvoy::Every;
		}
		else if (bThere)
		{
			C->State = 1; C->End = S.Clock; C->Way = 100;
			const int32 Got = FMath::Max(1, FMath::RoundToInt(R.Cargo * Left / 100.f)), Men = FMath::Clamp(FMath::RoundToInt(16.f * Left / 100.f), 4, 16);
			S.Goods[s] = FMath::Min(999, S.Goods[s] + Got);
			S.Garrison[R.City * Sides + s] = (uint16)FMath::Min(600, (int32)S.Garrison[R.City * Sides + s] + Men);
			Waves.FindOrAdd(R.City * Sides + s) += Men;
			const FVector End = R.Pts.Last(), Dir = (G->Line[s][R.K] - End).GetSafeNormal2D();
			H->PostSquad(R.City, s, 6, End - Dir * 900.f, G->Line[s][R.K]);
			D.bDry[s] = false;
			++D.Arrived;
			// il carro resta alla trincea, i rimorchi si svuotano li' accanto
			if (!GiveTank(this, R.City, s, R.K, R.Cars[0].Get())) { D.Parked.AddUnique(R.Cars[0]); }
			for (int32 i = 1; i < 3; ++i) { D.Parked.AddUnique(R.Cars[i]); }
			for (TWeakObjectPtr<AEyeVehicle>& V : R.Cars) { if (V.IsValid()) { V->ArmyPace = 0.f; V->SetArmyGoal(V->GetActorLocation()); } }
			for (TWeakObjectPtr<AEyeConvoyCart>& Q : R.Carts) { if (Q.IsValid()) { Q->Park(75.f); } }
			UE_LOG(LogTemp, Display, TEXT("EyeConvoglio: il %d dei %s arriva alla trincea %d col %.0f%%: +%d risorse, +%d uomini, %s, sbloccato %d volte, in %.0f s"), R.Id, SideName(s), R.K + 1, Left, Got, Men, R.bReal ? TEXT("vero") : TEXT("lontano"), R.Hops, S.Clock - C->Born);
			C->Cargo = (int16)Got;
			R = FRun();
			S.NextConvoy[s] = S.Clock + EyeConvoy::Every;
		}
	}
}

// ----------------------------------------------------------------------
// Chi gioca qui: le notizie e i premi
// ----------------------------------------------------------------------
void EyeConvoy::Local(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	const AEyeNetState* N = AEyeNetState::Get(Ctx);
	AEyeWar* War = AEyeWar::Get(Ctx);
	if (!N || !Me || !War) { return; }
	FConvoys& D = Con(Ctx);
	// i tre carichi si preparano prima, uno alla volta (il primo che parte non deve fermare il gioco)
	if (D.Warm < 3 && (D.WarmT += Dt) > 6.f) { D.WarmT = 5.f; UStaticMesh* M = nullptr; CartCubes(D.Warm++, M); }
	for (const FEyeNetConvoy& C : N->Conquest.Convoys) { FVector& V = D.Shown.FindOrAdd(C.Id, FVector(C.At)); V = FVector::DistSquared(V, C.At) > FMath::Square(6000.f) ? FVector(C.At) : FMath::VInterpConstantTo(V, FVector(C.At), Dt, Pace * 1.4f); }
	D.LocalT += Dt;
	if (D.LocalT < 0.5f) { return; }
	const float Step = D.LocalT;
	D.LocalT = 0.f;
	const int32 F = Me->GetFaction();
	const double Now = Me->GetWorld()->GetTimeSeconds();
	const bool bAway = EyeFrontline::AtHome(Me);
	for (const FEyeNetConvoy& C : N->Conquest.Convoys)
	{
		FSeen& X = D.Seen.FindOrAdd(C.Id);
		const float Far = FVector::Dist2D(Me->GetActorLocation(), Where(Ctx, C));
		if (C.State == 0)
		{
			if (X.State == 255 && D.bInit && C.Side == F && !bAway)
			{
				Me->ShowMessage(FString::Printf(TEXT("PARTE UN CONVOGLIO, %d RISORSE: SCORTALO ALLA TRINCEA %d"), (int32)C.Cargo, C.Line + 1), 6.f, true);
				if (UEyeSfx* Sx = UEyeSfx::Get(Ctx)) { Sx->Play2D(TEXT("ship_horn"), 0.45f, 1.5f); }
			}
			X.Total += Step;
			if (C.Side == F && Far < 6500.f && !Me->IsDead()) { X.Near += Step; }
			if (C.Side != F && Far < 9000.f && !Me->IsDead()) { X.Hunt = Now; }
		}
		else if (X.State == 0)
		{
			if (C.State == 1 && C.Side == F)
			{
				if (X.Near >= 15.f && X.Near >= X.Total * 0.4f)
				{
					War->GiveCP(20.f);
					EyeFrontline::GiveHonor(20);
					EyeReward::Show(Ctx, EyeReward::Great, TEXT("CONVOGLIO ARRIVATO"), FString::Printf(TEXT("+%d RISORSE, UOMINI E UN CARRO   +20 PUNTI COMANDO"), (int32)C.Cargo), SideColor(F), 20, TEXT("ONORE"), C.At);
				}
				else if (!bAway) { Me->ShowMessage(FString::Printf(TEXT("IL CONVOGLIO E' ARRIVATO: +%d RISORSE, UOMINI E UN CARRO ALLA TRINCEA %d"), (int32)C.Cargo, C.Line + 1), 5.f, true); }
			}
			else if (C.State == 2 && C.Side == F && !bAway) { Me->ShowMessage(TEXT("CONVOGLIO PERSO: MENO RINFORZI FINCHE' NON NE ARRIVA UN ALTRO"), 6.f, true); }
			else if (C.State == 2 && C.By == F && Now - X.Hunt < 25.0)
			{
				War->GiveCP(25.f);
				EyeFrontline::GiveHonor(25);
				EyeReward::Show(Ctx, EyeReward::Great, TEXT("CONVOGLIO ASSALTATO"), FString::Printf(TEXT("+%d RISORSE ALLA TUA FAZIONE   +25 PUNTI COMANDO"), (int32)C.Cargo / 2), SideColor(F), 25, TEXT("ONORE"), C.At);
			}
		}
		X.State = C.State;
	}
	D.bInit = true;
}

// ----------------------------------------------------------------------
// -EyeConquista -EyeConquistaTest -EyeConvoglioTest: parte, si vede, arriva; quello dei nemici si assalta; uno lontano arriva da solo
// ----------------------------------------------------------------------
void EyeConvoy::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static int32 B = 0, Goods0 = 0, Foe = 0, Shots = 0, Cells0 = 0, Shot = 0;
	static float T = 0.f, Tell = 0.f, Cp0 = 0.f, Worst = 0.f;
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(Ctx);
	AEyeNetState* N = AEyeNetState::Get(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeWar* War = AEyeWar::Get(Ctx);
	if (!G || !N || !W || !War || EyeNet::IsClient(Ctx)) { return; }
	FEyeNetConquest& S = N->Conquest;
	FConvoys& D = Con(Ctx);
	const int32 F = Me->GetFaction();
	T += Dt; Tell += Dt;
	Me->bGodMode = true;
	auto Say = [&](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeConvoglioTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Snap = [](const TCHAR* A) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeConvoglio_%s"), A), true, false); };
	auto Look = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Next = [&]() { ++B; T = 0.f; Shot = 0; };
	auto CartsOf = [&](int32 Side, TArray<AEyeConvoyCart*>& Out) { for (TActorIterator<AEyeConvoyCart> It(Ctx->GetWorld()); It; ++It) { if (It->GetSide() == Side && It->GetLife() > 0) { Out.Add(*It); } } };
	auto Stand = [&](const FVector& At, float Up) { FVector P = At; TArray<AEyeConvoyCart*> Q; CartsOf(B == 3 ? Foe : F, Q); P.Z = Q.Num() ? W->GroundNear(FVector(P.X, P.Y, Q[0]->GetActorLocation().Z), 500.f) : W->GroundZ(P); P.Z += Up; Me->Teleport(P); };   // non in cima agli alberi
	auto SetLines = [&](int32 Side, uint8 Num) { (Side == 0 ? N->Frontline.Line0 : (Side == 1 ? N->Frontline.Line1 : N->Frontline.Line2)) = Num; };
	/** Quanto stanno staccati dal gancio e quanto escono dal suolo, il peggio. */
	auto Fit = [&](int32 Side)
	{
		TArray<AEyeConvoyCart*> Q; CartsOf(Side, Q);
		for (const AEyeConvoyCart* C : Q)
		{
			// poggia davanti, in mezzo o dietro: sopra una buca fa da ponte
			const FVector P = C->GetActorLocation(), Fw = C->GetActorForwardVector().GetSafeNormal2D() * 130.f;
			float Gap = 1e9f;
			for (int32 k = -1; k <= 1; ++k) { Gap = FMath::Min(Gap, FMath::Abs((float)P.Z - W->GroundNear(P + Fw * (float)k, 260.f))); }
			if (Gap > 90.f && Gap > Worst) { UE_LOG(LogTemp, Display, TEXT("EyeConvoglioTest: rimorchio staccato di %.0f cm a %s, suolo %.0f %.0f %.0f"), Gap, *P.ToCompactString(), W->GroundNear(P - Fw, 260.f), W->GroundNear(P, 260.f), W->GroundNear(P + Fw, 260.f)); }
			// un gradino si passa in un attimo: conta solo se ci resta (si vedrebbe appeso)
			static TMap<const AEyeConvoyCart*, float> Hang;
			float& Hg = Hang.FindOrAdd(C);
			Hg = Gap > 90.f ? Hg + Dt : 0.f;
			if (Hg > 0.3f && Hg - Dt <= 0.3f) { UE_LOG(LogTemp, Display, TEXT("EyeConvoglioTest: rimorchio appeso da un terzo di secondo (%.0f cm)"), Gap); }
			if (Gap <= 90.f || Hg > 0.3f) { Worst = FMath::Max(Worst, Gap); }
		}
		return Q.Num();
	};
	// gli altri aspettano il loro turno: partendo da soli col magazzino mezzo vuoto falsavano i conti
	if (B >= 1 && S.NextConvoy.IsValidIndex(2)) { for (int32 o = 0; o < 3; ++o) { if (o != F && (B == 1 || o != Foe)) { S.NextConvoy[o] = FMath::Max(S.NextConvoy[o], S.Clock + 30.f); } } }
	const FRun& Mine = D.Run[F];
	const FRun& Other = D.Run[Foe];
	if (Tell > 8.f)
	{
		Tell = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeConvoglioTest: passo %d, magazzino %d %d %d, prossimo fra %.0f %.0f %.0f; il mio %s a %.0f di %.0f m (%.0f %.0f %.0f), vita %.0f %.0f"), B, S.Store.IsValidIndex(2) ? S.Store[0] : -1, S.Store.IsValidIndex(2) ? S.Store[1] : -1, S.Store.IsValidIndex(2) ? S.Store[2] : -1,
			S.NextConvoy.IsValidIndex(2) ? S.NextConvoy[0] - S.Clock : 0.f, S.NextConvoy.IsValidIndex(2) ? S.NextConvoy[1] - S.Clock : 0.f, S.NextConvoy.IsValidIndex(2) ? S.NextConvoy[2] - S.Clock : 0.f,
			Mine.bOn ? (Mine.bReal ? TEXT("vero") : TEXT("lontano")) : TEXT("fermo"), Mine.Head / 100.f, Mine.Len / 100.f, Mine.At[0] / 100.f, Mine.At[1] / 100.f, Mine.At[2] / 100.f, Mine.Life[0], Mine.Life[1]);
	}
	switch (B)
	{
	case 0:
		if (T < 12.f || !W->IsAreaReady(Me->GetActorLocation(), 2) || !S.Store.IsValidIndex(2)) { return; }
		Foe = (F + 1) % 3;
		Say(!Mine.bOn, TEXT("senza trincee non parte niente"));
		SetLines(F, 2);
		S.Store[F] = 80; S.Store[Foe] = 0; S.Store[3 - F - Foe] = 0;
		Next();
		break;
	case 1:   // il mio: si segue di fianco
	{
		if (Mine.bOn && Shots == 0) { Shots = 1; Goods0 = S.Goods[F]; Cp0 = War->GetCP(); Say(S.Store[F] < 20, TEXT("il magazzino e' partito col convoglio")); }
		if (!Mine.bOn && Shots == 1)
		{
			const FEyeNetConvoy* C = S.Convoys.FindByPredicate([&](const FEyeNetConvoy& X) { return X.Side == F; });
			Say(C && C->State == 1, FString::Printf(TEXT("arrivato in %.0f s"), T));
			Say(S.Goods[F] >= Goods0 + 70, FString::Printf(TEXT("risorse da %d a %d"), Goods0, S.Goods[F]));
			Say(Worst < 90.f, FString::Printf(TEXT("i rimorchi poggiano per terra (scarto peggiore %.0f cm)"), Worst));
			Next();
			return;
		}
		if (!Mine.bOn) { if (T > 40.f) { Say(false, TEXT("non parte")); Next(); } return; }
		Fit(F);
		const FVector Mid = PosAt(Mine, FMath::Max(0.f, Mine.Head - 2300.f)), Dir = (PosAt(Mine, Mine.Head) - Mid).GetSafeNormal2D(), Side = FVector(-Dir.Y, Dir.X, 0.f);
		if (Shot == 0 || FVector::Dist2D(Me->GetActorLocation(), Mid) > 4200.f) { Stand(Mid + Dir * 1500.f + Side * 1300.f, 160.f); Shot = FMath::Max(Shot, 1); }
		TArray<AEyeConvoyCart*> Q; CartsOf(F, Q);
		if (Q.Num() > 0) { Look(Q[0]->GetActorLocation() + FVector(0.f, 0.f, 120.f)); }
		if (Shot == 1 && Q.Num() == 2 && Mine.Head > 7500.f) { Shot = 2; Say(true, FString::Printf(TEXT("due rimorchi, %d e %d cubetti"), Q[0]->NumCells(), Q[1]->NumCells())); Stand(Q[0]->GetActorLocation() + Dir * 500.f + Side * 750.f, 130.f); Look(Q[0]->GetActorLocation() + FVector(0.f, 0.f, 110.f)); Snap(TEXT("1vicino")); }
		if (Shot == 2 && Mine.Head > Mine.Len * 0.6f) { Shot = 3; Stand(Mid + Dir * 3200.f + Side * 1500.f, 420.f); Look(Mid + FVector(0.f, 0.f, 80.f)); Snap(TEXT("2fila")); }
		if (T > 260.f) { Say(false, TEXT("non arriva")); Next(); }
		break;
	}
	case 2:   // il premio della scorta, e quello che resta alla trincea
		if (T < 3.f) { return; }
		if (T < 3.5f) { return; }
		{
			int32 Tank = 0, Car = 0;
			for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It; ++It) { if (!It->IsWrecked() && It->SideNow() == F && FVector::Dist2D(It->GetActorLocation(), G->Line[F][1]) < 8000.f) { Tank += It->GetKind() == EEyeVehicleKind::Tank; Car += It->GetKind() == EEyeVehicleKind::Jeep; } }
			Say(War->GetCP() >= Cp0 + 15.f || War->GetCP() >= War->GetMaxCP() - 1.f, FString::Printf(TEXT("punti comando della scorta: da %.0f a %.0f"), Cp0, War->GetCP()));
			Say(Tank >= 1 && Car >= 2, FString::Printf(TEXT("alla trincea restano %d carri e %d mezzi veloci"), Tank, Car));
			Stand(G->Line[F][1] - (G->Line[F][1] - G->Line[F][0]).GetSafeNormal2D() * 5200.f, 500.f); Look(G->Line[F][1]);
			Snap(TEXT("3arrivato"));
			SetLines(Foe, 1);
			S.Store[Foe] = 60; S.Store[F] = 0; S.NextConvoy[F] = S.Clock + 9999.f; S.NextConvoy[Foe] = S.Clock + 3.f;
			Shots = 0; Worst = 0.f;
			Next();
		}
		break;
	case 3:   // quello dei nemici: si spara al carico
	{
		if (Other.bOn && Shots == 0) { Shots = 1; Goods0 = S.Goods[F]; Cp0 = War->GetCP(); }
		if (Shots >= 1 && !Other.bOn)
		{
			const FEyeNetConvoy* C = S.Convoys.FindByPredicate([&](const FEyeNetConvoy& X) { return X.Side == Foe; });
			Say(C && C->State == 2 && C->By == F, FString::Printf(TEXT("distrutto da noi (stato %d, da %d)"), C ? C->State : -1, C ? C->By : -1));
			Say(S.Goods[F] >= Goods0 + 28, FString::Printf(TEXT("meta' del carico e' nostra: da %d a %d"), Goods0, S.Goods[F]));
			Say(EyeConvoy::Supply(Ctx, Foe) < 1.f, TEXT("loro restano a secco"));
			Next();
			return;
		}
		if (!Other.bOn) { if (T > 40.f) { Say(false, TEXT("quello dei nemici non parte")); Next(); } return; }
		TArray<AEyeConvoyCart*> Q; CartsOf(Foe, Q);
		const FVector Mid = PosAt(Other, FMath::Max(0.f, Other.Head - 2300.f)), Dir = (PosAt(Other, Other.Head) - Mid).GetSafeNormal2D(), Side = FVector(-Dir.Y, Dir.X, 0.f);
		if (Shot == 0 || FVector::Dist2D(Me->GetActorLocation(), Mid) > 5000.f) { Stand(Mid + Dir * 900.f + Side * 1500.f, 200.f); Shot = FMath::Max(Shot, 1); }
		if (Q.Num() == 0) { return; }
		Look(Q[0]->GetActorLocation() + FVector(0.f, 0.f, 120.f));
		if (Other.Head < 6500.f || Other.Spawned < 3) { return; }
		static float Fire = 0.f;
		Fire += Dt;
		if (Fire > 0.12f)
		{
			Fire = 0.f;
			if (Shots == 1) { Cells0 = Q[0]->NumCells(); }
			++Shots;
			// il colpo vero: il raggio deve trovare i cubetti
			FHitResult Hit;
			FCollisionQueryParams QP(SCENE_QUERY_STAT(EyeConvoyTest), false, Me);
			const FVector To = Q[0]->SomeSpot(), From = Me->GetEye(), Dr = (To - From).GetSafeNormal();
			if (Ctx->GetWorld()->LineTraceSingleByChannel(Hit, From, From + Dr * 6000.f, ECC_Visibility, QP) && Hit.GetActor() == Q[0]) { FPointDamageEvent Ev(34.f, Hit, Dr, nullptr); Q[0]->TakeDamage(34.f, Ev, nullptr, Me); ++Cells0; }
			if (Shots == 12) { Say(Q[0]->GetLife() < 100, FString::Printf(TEXT("i colpi trovano il carico: vita %d, cubetti %d"), Q[0]->GetLife(), Q[0]->NumCells())); Snap(TEXT("4assalto")); }
			if (Shots == 26) { Snap(TEXT("5rotto")); }
			if (Shots == 34) { Snap(TEXT("6scoppio")); }
		}
		if (T > 200.f) { Say(false, TEXT("non si distrugge")); Next(); }
		break;
	}
	case 4:   // uno lontano da tutti arriva da solo
		if (T < 1.f) { return; }
		if (Shot == 0)
		{
			Shot = 1;
			Say(War->GetCP() >= Cp0 + 18.f || War->GetCP() >= War->GetMaxCP() - 1.f, FString::Printf(TEXT("punti comando dell'assalto: da %.0f a %.0f"), Cp0, War->GetCP()));
			S.Store[Foe] = 40; S.NextConvoy[Foe] = S.Clock + 1.f;
			const EyeConquest::FLayout* L = EyeConquest::Get(Ctx);
			Stand(G->Camp[F] + (G->Camp[F] - L->Cities[G->City].Center()).GetSafeNormal2D() * 60000.f, 300.f);
			Goods0 = D.Arrived;
		}
		if (D.Arrived > Goods0) { Say(EyeConvoy::Supply(Ctx, Foe) >= 1.f, FString::Printf(TEXT("uno lontano arriva da solo in %.0f s, e non sono piu' a secco"), T)); Next(); }
		else if (T > 160.f) { Say(false, TEXT("quello lontano non arriva")); Next(); }
		break;
	case 5:
		if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeConvoglioTest: FINE")); Next(); FGenericPlatformMisc::RequestExit(false); }
		break;
	default: break;
	}
}
