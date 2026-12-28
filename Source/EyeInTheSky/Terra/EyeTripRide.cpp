// EYE IN THE SKY - (Claude di Simo) la traversata a bordo: vedi EyeTripRide.h
#include "Terra/EyeTripRide.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr double Cell = EyeTerra::VoxelSize;
	constexpr float RideHigh = 350000.f, RaidIn = 5.f, RaidStay = 9.f, RaidOut = 5.f, RaidSize = 460.f;
	const FLinearColor RideColor[3] = { FLinearColor(1.f, 0.4f, 0.1f), FLinearColor(1.f, 0.82f, 0.35f), FLinearColor(0.4f, 1.f, 0.15f) };
	TArray<TWeakObjectPtr<AEyeTripRide>> GRides;
}

AEyeTripRide::AEyeTripRide()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

AEyeTripRide* AEyeTripRide::Open(AEyeSurvivor* Lead, const FVector& From, int32 InSide)
{
	if (!Lead || !Lead->GetWorld()) { return nullptr; }
	// sulla griglia dei cubi, e ogni fazione alla sua altezza
	const FVector At(FMath::GridSnap(From.X, Cell * 2.0), FMath::GridSnap(From.Y, Cell * 2.0), RideHigh + 20000.0 * InSide);
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeTripRide* R = Lead->GetWorld()->SpawnActor<AEyeTripRide>(AEyeTripRide::StaticClass(), FTransform(At), SP);
	if (!R) { return nullptr; }
	R->Side = FMath::Clamp(InSide, 0, 2);
	R->Leader = Lead;
	R->Build();
	GRides.RemoveAllSwap([](const TWeakObjectPtr<AEyeTripRide>& W) { return !W.IsValid(); });
	GRides.Add(R);
	UE_LOG(LogTemp, Display, TEXT("EyeTraversata: fazione %d a %s, %d cubi di pavimento, %d torrette"), R->Side, *At.ToCompactString(), R->Cells.Num(), R->Turrets.Num());
	return R;
}

const TSet<FIntVector>* AEyeTripRide::DeckAt(const FVector& P)
{
	for (const TWeakObjectPtr<AEyeTripRide>& W : GRides)
	{
		const AEyeTripRide* R = W.Get();
		if (R && FVector::DistSquared(P, R->GetActorLocation()) < FMath::Square(6000.0)) { return &R->Cells; }
	}
	return nullptr;
}

FVector AEyeTripRide::Spot(int32 Seat) const
{
	return GetActorLocation() + FVector(-300.f - 160.f * (Seat / 2), Seat == 0 ? 0.f : (Seat % 2 ? 130.f : -130.f), 6.f);
}

/** Cubi pieni (indici attorno al centro del ponte; Z -1 e' il pavimento). */
void AEyeTripRide::Floor(int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1)
{
	const FIntVector O = AEyeVoxelWorld::ToVoxel(GetActorLocation() + FVector(1.f));
	for (int32 x = X0; x < X1; ++x) { for (int32 y = Y0; y < Y1; ++y) { for (int32 z = Z0; z < Z1; ++z) { Cells.Add(O + FIntVector(x, y, z)); } } }
}

UStaticMeshComponent* AEyeTripRide::Piece(const TCHAR* Mesh, const FVector& At, const FRotator& R, const FVector& Size, USceneComponent* On)
{
	UStaticMesh* SM = EyeAssets::CloseBody(Mesh);
	if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeTraversata: manca %s"), Mesh); return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(On ? On : Base.Get());
	C->SetStaticMesh(SM);
	C->SetRelativeLocationAndRotation(At, R);
	C->SetRelativeScale3D(Size);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	return C;
}

void AEyeTripRide::Box(const FVector& At, const FVector& Size, const FLinearColor& C, float Glow, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Base);
	EyeAssets::PutShape(M, Shape);
	M->SetRelativeLocation(At);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Glow));
	M->SetCustomPrimitiveDataFloat(4, 0.45f);
	M->SetCustomPrimitiveDataFloat(5, Side == 0 ? 0.7f : 0.15f);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->RegisterComponent();
}

void AEyeTripRide::Build()
{
	const FVector V1 = FVector::OneVector;
	auto Cover = [&](int32 X, int32 Y, const FLinearColor& C)   // un riparo di 1,5 x 1 x 1 m
	{
		Floor(X, X + 3, Y, Y + 2, 0, 2);
		Box(FVector(X * Cell + 75.0, Y * Cell + 50.0, 50.0), FVector(146.f, 96.f, 100.f), C, 0.f);
		Box(FVector(X * Cell + 75.0, Y * Cell + 50.0, 101.0), FVector(150.f, 100.f, 6.f), RideColor[Side], 0.6f);
	};
	auto Gunpost = [&](float X, float Y)
	{
		FTurret U;
		U.At = FVector(X, Y, 0.f);
		U.Head = NewObject<USceneComponent>(this);
		U.Head->SetupAttachment(Base);
		U.Head->SetRelativeLocationAndRotation(FVector(X, Y, 62.f), FRotator(0.f, Y > 0.f ? 90.f : -90.f, 0.f));
		U.Head->RegisterComponent();
		Box(FVector(X, Y, 30.f), FVector(110.f, 110.f, 60.f), FLinearColor(0.05f, 0.05f, 0.055f), 0.f, TEXT("Cylinder"));
		if (Side == 0) { Piece(TEXT("MZ_R2_Torre"), FVector::ZeroVector, FRotator::ZeroRotator, V1 * 1.3f, U.Head); }
		else
		{
			Piece(Side == 1 ? TEXT("CAR_O_Torretta") : TEXT("CAR_V_Torretta"), FVector::ZeroVector, FRotator::ZeroRotator, V1 * 0.42f, U.Head);
			Piece(Side == 1 ? TEXT("CAR_O_Cannone") : TEXT("CAR_V_Cannone"), FVector(40.f, 0.f, 36.f), FRotator::ZeroRotator, V1 * 0.42f, U.Head);
		}
		const int32 Cx = FMath::RoundToInt(X / Cell), Cy = FMath::RoundToInt(Y / Cell);
		Floor(Cx - 1, Cx + 1, Cy - 1, Cy + 1, 0, 2);
		Turrets.Add(U);
	};
	if (Side == 0)
	{
		// il treno: si sta sui tetti di quattro vagoni, davanti c'e' la motrice
		Half = FVector(1500.f, 300.f, 0.f);
		Floor(-30, 30, -6, 6, -1, 0);
		for (int32 i = 0; i < 4; ++i) { Piece(TEXT("MZ_R2_Vagone"), FVector(1125.f - 750.f * i, 0.f, -436.f), FRotator::ZeroRotator, FVector(2.2f, 2.f, 2.f)); }
		for (int32 i = 0; i < 4; ++i) { Piece(TEXT("MZ_R2_Vagone"), FVector(1500.f - 750.f * i, 0.f, -410.f), FRotator::ZeroRotator, FVector(0.5f, 1.8f, 1.8f)); }   // i mantici
		Box(FVector(0.f, 0.f, -12.f), FVector(3000.f, 600.f, 24.f), FLinearColor(0.055f, 0.045f, 0.04f), 0.f);
		for (int32 i = -5; i <= 5; ++i) { Box(FVector(i * 270.f, 0.f, 0.f), FVector(14.f, 590.f, 3.f), FLinearColor(0.35f, 0.12f, 0.03f), 0.f); }
		for (int32 s = -1; s <= 1; s += 2) { Box(FVector(0.f, s * 296.f, 2.f), FVector(3000.f, 8.f, 8.f), RideColor[0], 2.5f); }
		Piece(TEXT("MZ_R2_Motrice"), FVector(2005.f, 0.f, -436.f), FRotator::ZeroRotator, V1 * 2.f);
		Piece(TEXT("MZ_R2_Trivella"), FVector(2497.f, 0.f, -180.f), FRotator::ZeroRotator, V1 * 2.f);
		Floor(30, 32, -6, 6, 0, 3);
		Cover(8, -4, FLinearColor(0.12f, 0.05f, 0.03f)); Cover(-14, 2, FLinearColor(0.12f, 0.05f, 0.03f)); Cover(-25, -5, FLinearColor(0.05f, 0.05f, 0.05f));
	}
	else if (Side == 1)
	{
		// la cattedrale: il sagrato e' il ponte, la facciata col rosone dietro, le colonne ai lati, le ali sotto
		Half = FVector(1600.f, 600.f, 0.f);
		Floor(-32, 32, -12, 12, -1, 0);
		Box(FVector(0.f, 0.f, -30.f), FVector(3200.f, 1200.f, 60.f), FLinearColor(0.34f, 0.31f, 0.26f), 0.f);
		Box(FVector(0.f, 0.f, -110.f), FVector(2700.f, 900.f, 100.f), FLinearColor(0.24f, 0.22f, 0.18f), 0.f);
		for (int32 x = -5; x <= 5; ++x) { for (int32 y = -1; y <= 1; ++y) { if ((x + y) & 1) { Box(FVector(x * 290.f, y * 390.f, 0.f), FVector(286.f, 386.f, 2.f), FLinearColor(0.2f, 0.14f, 0.05f), 0.f); } } }
		for (int32 s = -1; s <= 1; s += 2) { Box(FVector(0.f, s * 594.f, 3.f), FVector(3200.f, 12.f, 10.f), RideColor[1], 2.f); }
		Piece(TEXT("MZ_O4_Navata"), FVector(-2500.f, 0.f, -620.f), FRotator::ZeroRotator, FVector(1.f, 1.6f, 1.2f));
		Piece(TEXT("MZ_O4_Rosone"), FVector(-1580.f, 0.f, 420.f), FRotator::ZeroRotator, V1 * 1.2f);
		Floor(-35, -32, -12, 12, 0, 6);
		for (int32 s = -1; s <= 1; s += 2)
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const int32 Cx = -24 + 16 * i, Cy = s > 0 ? 9 : -11;
				Piece(TEXT("MZ_O4_Campanile"), FVector(Cx * Cell + 50.0, Cy * Cell + 50.0, 15.f), FRotator::ZeroRotator, V1 * 0.55f);
				Floor(Cx, Cx + 2, Cy, Cy + 2, 0, 5);
			}
			for (int32 i = 0; i < 3; ++i) { Piece(TEXT("MZ_O4_Ala"), FVector(900.f - 900.f * i, s * 520.f, -140.f), FRotator(0.f, s * 5.f * (1 - i), 0.f), FVector(1.5f, s * 1.5f, 1.5f)); }
		}
		Cover(5, -5, FLinearColor(0.55f, 0.5f, 0.42f)); Cover(-9, 3, FLinearColor(0.55f, 0.5f, 0.42f)); Cover(16, 1, FLinearColor(0.55f, 0.5f, 0.42f));
	}
	else
	{
		// il verme: si sta dentro la gabbia di costole, sul suo dorso; la testa e' davanti
		Half = FVector(1500.f, 450.f, 0.f);
		Floor(-30, 30, -9, 9, -1, 0);
		Box(FVector(0.f, 0.f, -20.f), FVector(3000.f, 900.f, 40.f), FLinearColor(0.12f, 0.05f, 0.05f), 0.f);
		for (int32 i = -7; i <= 7; ++i) { Box(FVector(i * 205.f, 0.f, -3.f), FVector(90.f, 880.f, 14.f), FLinearColor(0.2f, 0.09f, 0.07f), 0.f); }
		for (int32 s = -1; s <= 1; s += 2) { Box(FVector(0.f, s * 446.f, -2.f), FVector(3000.f, 26.f, 20.f), RideColor[2] * 0.6f, 1.4f, TEXT("Cube")); }
		for (int32 i = 0; i < 5; ++i) { Piece(TEXT("COL_M9_Anello"), FVector(1300.f - 700.f * i, 0.f, -860.f), FRotator::ZeroRotator, V1); }
		Piece(TEXT("COL_M9_Testa"), FVector(2450.f, 0.f, -520.f), FRotator::ZeroRotator, V1);
		Piece(TEXT("COL_M9_Coda"), FVector(-2100.f, 0.f, -860.f), FRotator::ZeroRotator, V1 * 0.9f);
		for (int32 i = 0; i < 6; ++i) { for (int32 s = -1; s <= 1; s += 2) { Piece(TEXT("COL_M9_Mandibola"), FVector(-1350.f + 540.f * i, s * 520.f, -40.f), FRotator(68.f, s * -90.f, 0.f), FVector(0.95f, 0.5f, 0.5f)); } }
		Floor(30, 33, -9, 9, 0, 4);
		Floor(-30, 30, -10, -9, 0, 4); Floor(-30, 30, 9, 10, 0, 4);   // le costole fermano come un muro
		Cover(6, 3, FLinearColor(0.16f, 0.1f, 0.06f)); Cover(-12, -5, FLinearColor(0.16f, 0.1f, 0.06f)); Cover(-22, 2, FLinearColor(0.16f, 0.1f, 0.06f));
	}
	Gunpost(950.f, Half.Y - 100.f); Gunpost(950.f, -Half.Y + 100.f); Gunpost(-950.f, Half.Y - 100.f); Gunpost(-950.f, -Half.Y + 100.f);
	for (int32 i = -1; i <= 1; ++i)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Base);
		L->SetRelativeLocation(FVector(i * 1000.f, 0.f, 520.f));
		L->SetIntensityUnits(ELightUnits::Unitless);
		L->SetIntensity(7.f);
		L->SetUseInverseSquaredFalloff(false);
		L->SetLightFalloffExponent(2.f);
		L->SetAttenuationRadius(1500.f);
		L->SetLightColor(FMath::Lerp(FLinearColor::White, RideColor[Side], 0.35f));
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
	// due assalti, uno per lato, delle altre due fazioni
	for (int32 k = 0; k < 2; ++k)
	{
		FRaid& R = Raids.AddDefaulted_GetRef();
		R.Side = (Side + 1 + k) % 3; R.Start = k == 0 ? 3.f : 18.f; R.Hand = k == 0 ? 1.f : -1.f;
		R.Body = NewObject<USceneComponent>(this);
		R.Body->SetupAttachment(Base);
		R.Body->SetRelativeLocation(FVector(-15000.f, R.Hand * 7000.f, 3000.f));
		R.Body->RegisterComponent();
	}
	for (FRaid& R : Raids)
	{
		EyeRobot::AddGunship(R.Rig, this, R.Body, nullptr, R.Side);
		for (EyeRobot::FPart& P : R.Rig.Parts) { if (P.C) { P.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); } }
	}
}

bool AEyeTripRide::Ray(const FVector& A, const FVector& B, float Damage, bool bMine)
{
	bool bAny = false;
	for (FRaid& R : Raids)
	{
		if (R.bDown || T < R.Start || T > R.Start + RaidIn + RaidStay + RaidOut) { continue; }
		const FVector C = R.Body->GetComponentLocation();
		const FVector Near = FMath::ClosestPointOnSegment(C, A, B);
		if (FVector::Dist(Near, C) > RaidSize) { continue; }
		bAny = true;
		R.HP -= Damage;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(Near, (A - B).GetSafeNormal(), 8, FLinearColor(1.f, 0.7f, 0.3f), 900.f); }
		if (R.HP <= 0.f)
		{
			R.bDown = true;
			EyeRobot::BreakAll(R.Rig, true);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(C, 520.f); FX->Debris(C, FLinearColor(0.12f, 0.1f, 0.09f), 50, FVector(-900.f, 0.f, 0.f), 1500.f, 40.f); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("explosion_near"), C, 1.f, 0.8f, 20000.f); }
			if (AEyeSurvivor* P = Hero.Get()) { P->ShowMessage(R.bDropped ? TEXT("VOLANTE NEMICO ABBATTUTO") : TEXT("ABBATTUTO PRIMA DELL'ASSALTO"), 2.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeTraversata: volante %d abbattuto a %.1f s, scaricato %d, mio %d"), R.Side, T, R.bDropped ? 1 : 0, bMine ? 1 : 0);
		}
	}
	return bAny;
}

void AEyeTripRide::Fired(AEyeSurvivor* S)
{
	if (Seated >= 0 || !S) { return; }
	const FVector A = S->GetEye(), B = A + S->GetView().Vector() * 9000.f;
	if (Ray(A, B, 24.f, true)) { TArray<FVector> E; E.Add(B); E.Add(FVector(24.f, 0.f, 0.f)); S->SendShot(NetHit, A, E); }
}

void AEyeTripRide::Heard(const FEyeNetShot& Shot)
{
	if (Shot.Ends.Num() < 2) { return; }
	const FVector A = Shot.Muzzle, B = Shot.Ends[0], C = Shot.Ends[1];
	for (const TWeakObjectPtr<AEyeTripRide>& W : GRides)
	{
		AEyeTripRide* R = W.Get();
		if (!R || FVector::Dist(R->GetActorLocation(), A) > 6000.f) { continue; }
		if (C.Y > 0.5) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(R)) { FX->Beam(A, B, RideColor[R->Side], 12.f, 0.08f); } }
		R->Ray(A, B, FMath::Clamp(float(C.X), 0.f, 80.f), false);
	}
}

void AEyeTripRide::Hands(AEyeSurvivor* S)
{
	Hero = S;
	FVector Loc = S->GetActorLocation() - GetActorLocation();
	if (Loc.Z < -700.f)
	{
		// caduto fuori: lo riprendono
		S->Teleport(Spot(0));
		S->ShowMessage(Side == 0 ? TEXT("IL GANCIO DEL TRENO TI HA RIPRESO") : Side == 1 ? TEXT("UN SERAFINO TI HA RIPORTATO SU") : TEXT("IL VERME TI HA RIPRESO CON LA LINGUA"), 2.f, true);
		return;
	}
	FEyeSurvivorInput& In = S->In;
	if (In.bUse)
	{
		if (Seated >= 0) { Seated = -1; In.bUse = false; }
		else
		{
			for (int32 i = 0; i < Turrets.Num(); ++i) { if (FVector::Dist2D(Loc, Turrets[i].At) < 230.f) { Seated = i; In.bUse = false; S->SetView(Turrets[i].At.Y > 0.f ? 90.f : -90.f, 4.f); break; } }
		}
	}
	Gun -= GetWorld()->GetDeltaSeconds();
	if (Seated < 0) { return; }
	const FTurret& U = Turrets[Seated];
	const FRotator Look = S->GetView();
	const FVector Dir = Look.Vector(), Flat = FRotator(0.f, Look.Yaw, 0.f).Vector();
	// in piedi dietro la torretta, dalla parte opposta a dove si mira
	const FVector Seat = GetActorLocation() + U.At - Flat * 125.f + FVector(0.f, 0.f, 4.f);
	S->SetActorLocation(FVector(Seat.X, FMath::Clamp(Seat.Y, GetActorLocation().Y - Half.Y + 40.f, GetActorLocation().Y + Half.Y - 40.f), Seat.Z));
	U.Head->SetWorldRotation(FRotator(FMath::Clamp(Look.Pitch, -25.f, 50.f), Look.Yaw, 0.f));
	const bool bFire = In.bFire;
	In.Move = FVector2D::ZeroVector;
	In.bJump = In.bJumpPressed = In.bFire = In.bFirePressed = In.bAim = In.bCrouch = In.bCrouchPressed = false;
	if (!bFire || Gun > 0.f) { return; }
	Gun = 0.16f;
	const FVector A = U.Head->GetComponentLocation() + Dir * 150.f + FVector(0.f, 0.f, 30.f), Eye = S->GetEye(), B = Eye + Dir * 12000.f;
	Ray(A, B, 46.f, true);
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || !It->IsHostileTo(S) || FVector::Dist(It->GetCenter(), GetActorLocation()) > 6000.f || FMath::PointDistToSegment(It->GetCenter(), A, B) > 75.f) { continue; }
		FPointDamageEvent Ev;
		Ev.Damage = 34.f; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = It->GetCenter();
		It->TakeDamage(Ev.Damage, Ev, S->GetController(), S);
		break;
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Beam(A, B, RideColor[Side], 12.f, 0.08f); FX->Flash(A, RideColor[Side], 12.f, 600.f, 0.06f); }
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(Side == 0 ? TEXT("arm_assalto") : Side == 1 ? TEXT("arm_dardo_sole") : TEXT("arm_balestra"), A, 0.8f, 0.8f, 9000.f); }
	TArray<FVector> E;
	E.Add(B); E.Add(FVector(46.f, 1.f, 0.f));
	S->SendShot(NetHit, A, E);
}

FString AEyeTripRide::Prompt(const AEyeSurvivor* S) const
{
	if (Seated >= 0) { return TEXT("[CLIC] SPARA     [F] LASCIA LA TORRETTA"); }
	const FVector Loc = S->GetActorLocation() - GetActorLocation();
	for (const FTurret& U : Turrets) { if (FVector::Dist2D(Loc, U.At) < 230.f) { return TEXT("[F] USA LA TORRETTA"); } }
	return FString();
}

/** Gli assalitori saltano sul bordo: li mette chi ospita, sono soldati veri. */
void AEyeTripRide::Drop(FRaid& R)
{
	R.bDropped = true;
	const FVector Edge = GetActorLocation() + FVector(0.f, R.Hand * (Half.Y - 130.f), 140.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { for (int32 i = -1; i <= 1; ++i) { FX->Beam(R.Body->GetComponentLocation(), Edge + FVector(i * 320.f, 0.f, -130.f), RideColor[R.Side], 7.f, 0.5f); } }
	if (AEyeSurvivor* P = Hero.Get()) { P->ShowMessage(TEXT("ASSALTO: SONO SALITI A BORDO"), 2.5f, true); }
	if (GetWorld()->GetNetMode() == NM_Client) { return; }
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const APlayerController* Host = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* Hm = Host ? Cast<AEyeSurvivor>(Host->GetPawn()) : nullptr;
	if (!D) { return; }
	for (int32 i = 0; i < 4; ++i)
	{
		AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Edge + FVector(-480.f + 320.f * i, 0.f, 0.f));
		if (!E) { continue; }
		E->MakeSoldier(R.Side, Hm && Hm->GetFaction() == R.Side);
		E->SetHome(GetActorLocation(), 1200.f);
		E->Alert(GetActorLocation() + FVector(-300.f, 0.f, 100.f));
		Boarders.Add(E);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeTraversata: assalto della fazione %d a %.1f s"), R.Side, T);
}

void AEyeTripRide::TickRaid(FRaid& R, float Dt)
{
	const float K = T - R.Start;
	if (K < 0.f) { return; }
	EyeRobot::Tick(R.Rig, Dt, this);
	if (R.bDown) { return; }
	const FVector Far(-15000.f, R.Hand * 7000.f, 3000.f), Near(R.Hand * 250.f, R.Hand * (Half.Y + 1350.f), 420.f), Gone(16000.f, R.Hand * 9000.f, 5000.f);
	FVector At = Near;
	if (K < RaidIn) { At = FMath::Lerp(Far, Near, 1.f - FMath::Pow(1.f - K / RaidIn, 2.2f)); }
	else if (K > RaidIn + RaidStay) { At = FMath::Lerp(Near, Gone, FMath::Square(FMath::Min(1.f, (K - RaidIn - RaidStay) / RaidOut))); }
	At += FVector(60.f * FMath::Sin(T * 0.9f), 40.f * FMath::Sin(T * 1.3f), 30.f * FMath::Sin(T * 2.1f));
	R.Body->SetRelativeLocationAndRotation(At, FRotator(K < RaidIn ? -6.f : 0.f, 0.f, 6.f * FMath::Sin(T * 1.1f)));
	if (!R.bDropped && K > RaidIn + 1.5f) { Drop(R); }
	// spara verso il ponte: chi ospita, un colpo ogni tanto, piano
	R.Shot -= Dt;
	if (K > RaidIn && K < RaidIn + RaidStay && R.Shot <= 0.f && GetWorld()->GetNetMode() != NM_Client)
	{
		R.Shot = 0.7f;
		TArray<AEyeSurvivor*> Men;
		EyeNet::Survivors(this, Men);
		const FVector From = R.Body->GetComponentLocation();
		for (AEyeSurvivor* P : Men)
		{
			if (!P || P->IsDead() || P->GetFaction() == R.Side || FVector::Dist(P->GetActorLocation(), GetActorLocation()) > 4000.f) { continue; }
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this)) { D->FireBullet(From, FMath::VRandCone((P->GetEye() - FVector(0.f, 0.f, 30.f) - From).GetSafeNormal(), 0.05f) * 7000.f, 7.f, this, RideColor[R.Side], 0.f, R.Side); }
			break;
		}
	}
}

void AEyeTripRide::Tick(float Dt)
{
	Super::Tick(Dt);
	T += Dt;
	if (T > Len + 6.f) { Close(); return; }   // chi guidava non c'e' piu'
	for (FRaid& R : Raids) { TickRaid(R, Dt); }
	int32 Alive = 0;
	for (int32 i = Boarders.Num() - 1; i >= 0; --i)
	{
		AEyeTerraEnemy* E = Boarders[i].Get();
		if (!E) { Boarders.RemoveAtSwap(i); continue; }
		if (E->GetActorLocation().Z < GetActorLocation().Z - 2500.f) { E->Destroy(); Boarders.RemoveAtSwap(i); continue; }   // caduto nello spazio
		Alive += E->IsDead() ? 0 : 1;
	}
	if (AEyeSurvivor* P = Hero.Get(); P && !bTold && T > 1.2f)
	{
		bTold = true;
		P->ShowMessage(TEXT("TRAVERSATA: DIFENDETE IL MEZZO. [F] SULLE TORRETTE"), 4.f, true);
	}
	// le scie: e' il mezzo che corre
	Streak -= Dt;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX || !Hero.IsValid() || Streak > 0.f) { return; }
	Streak = 0.045f;
	const FVector O = GetActorLocation();
	for (int32 i = 0; i < 3; ++i)
	{
		const float A = FMath::FRandRange(0.f, 2.f * PI), R = FMath::FRandRange(1700.f, 5200.f), X = FMath::FRandRange(-5000.f, 7000.f);
		const FVector P = O + FVector(X, FMath::Cos(A) * R, FMath::Sin(A) * R);
		FX->Beam(P, P + FVector(FMath::FRandRange(1500.f, 4200.f), 0.f, 0.f), FMath::Lerp(FLinearColor(0.6f, 0.75f, 1.f), RideColor[Side], FMath::FRand()), 3.f, 0.07f);
	}
	if (Side == 0) { for (int32 s = -1; s <= 1; s += 2) { FX->Beam(O + FVector(-9000.f, s * 240.f, -470.f), O + FVector(30000.f, s * 240.f, -470.f), RideColor[0], 14.f, 0.07f); } }
}

void AEyeTripRide::Close()
{
	int32 Alive = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& W : Boarders) { if (AEyeTerraEnemy* E = W.Get()) { Alive += E->IsDead() ? 0 : 1; E->Destroy(); } }
	UE_LOG(LogTemp, Display, TEXT("EyeTraversata: fine a %.1f s, assalitori ancora vivi %d"), T, Alive);
	Boarders.Reset();
	GRides.RemoveAllSwap([this](const TWeakObjectPtr<AEyeTripRide>& W) { return W.Get() == this || !W.IsValid(); });
	Destroy();
}

FVector AEyeTripRide::RaidAt() const
{
	for (const FRaid& R : Raids) { if (!R.bDown && T > R.Start && T < R.Start + RaidIn + RaidStay) { return R.Body->GetComponentLocation(); } }
	return GetActorLocation() + FVector(0.f, 4000.f, 600.f);
}
