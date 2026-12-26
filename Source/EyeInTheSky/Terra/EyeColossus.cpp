#include "Terra/EyeColossus.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Net/EyeNet.h"

using namespace EyeTerra;

namespace
{
	float TerrainAt(const AEyeVoxelWorld* W, const FVector& P)
	{
		if (!W)
		{
			return WaterLevel * VoxelSize;
		}
		return FMath::Max(W->SampleAt(P).Height, WaterLevel) * (float)VoxelSize;
	}
}

AEyeColossi::AEyeColossi()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AEyeColossi::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive, const FRotator& Rot, const TCHAR* Shape, float Metal)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, 0.85f);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->SetCastShadow(true);
	M->bCastFarShadow = true;
	M->bNeverDistanceCull = true;
	M->RegisterComponent();
	return M;
}

USceneComponent* AEyeColossi::Pivot(USceneComponent* Parent, const FVector& Loc)
{
	USceneComponent* P = NewObject<USceneComponent>(this);
	P->SetupAttachment(Parent);
	P->SetRelativeLocation(Loc);
	P->RegisterComponent();
	return P;
}

void AEyeColossi::BuildShepherd(FEyeColossus& C)
{
	// Sagoma nera: 400 m. Gambe lunghe, braccia che pendono, testa a margherita.
	const FLinearColor Black(0.008f, 0.007f, 0.007f);
	const float Leg = 20000.f;
	C.HipHeight = Leg;
	C.Speed = 700.f;
	C.StepRate = 0.05f;
	C.Body = Pivot(C.Root, FVector(0, 0, Leg));
	Box(C.Body, FVector(0, 0, 8000), FVector(5000, 7000, 16000), Black);
	Box(C.Body, FVector(1500, 0, 15500), FVector(3000, 9000, 3000), Black);
	C.HeadPivot = Pivot(C.Body, FVector(2500, 0, 18500));
	Box(C.HeadPivot, FVector(0, 0, 1500), FVector(900, 900, 3000), Black);
	Box(C.HeadPivot, FVector(600, 0, 4500), FVector(5000, 5000, 600), FLinearColor(0.35f, 0.25f, 0.05f), 3.f, FRotator(90, 0, 0), TEXT("Cylinder"));
	for (int32 i = 0; i < 14; ++i)
	{
		const float A = i * 2.f * PI / 14.f;
		const FVector R(0.f, FMath::Cos(A), FMath::Sin(A));
		const FRotator Rot = FRotationMatrix::MakeFromZX(R, FVector(1, 0, 0)).Rotator();
		Box(C.HeadPivot, FVector(500, 0, 4500) + R * 5000.f, FVector(250, 1500, 5200), FLinearColor(0.75f, 0.72f, 0.66f), 2.5f, Rot);
	}
	for (int32 s = -1; s <= 1; s += 2)
	{
		USceneComponent* Arm = Pivot(C.Body, FVector(0, s * 4800.f, 15000));
		Arm->SetRelativeRotation(FRotator(0, 0, s * -6.f));
		Box(Arm, FVector(0, 0, -11000), FVector(1200, 1200, 22000), Black);
		FEyeColossusLeg L;
		L.Hip = Pivot(C.Root, FVector(0, s * 2200.f, Leg));
		Box(L.Hip, FVector(0, 0, -Leg * 0.25f), FVector(1800, 1800, Leg * 0.5f), Black);
		L.Knee = Pivot(L.Hip, FVector(0, 0, -Leg * 0.5f));
		Box(L.Knee, FVector(0, 0, -Leg * 0.25f), FVector(1500, 1500, Leg * 0.5f), Black);
		Box(L.Knee, FVector(1200, 0, -Leg * 0.5f + 300.f), FVector(4000, 1800, 600), Black);
		L.Phase = s < 0 ? 0.f : PI;
		L.Length = Leg;
		L.Side = (float)s;
		C.Legs.Add(L);
	}
}

void AEyeColossi::BuildWalkingCity(FEyeColossus& C)
{
	// Una piastra di citta' (palazzi, finestre accese, ciminiere) su quattro gambe
	const FLinearColor Iron(0.025f, 0.022f, 0.02f), Con(0.07f, 0.065f, 0.06f), Lit(1.f, 0.65f, 0.3f);
	const float Leg = 28000.f;
	C.HipHeight = Leg;
	C.Speed = 500.f;
	C.StepRate = 0.035f;
	C.Body = Pivot(C.Root, FVector(0, 0, Leg));
	Box(C.Body, FVector(0, 0, 0), FVector(32000, 26000, 4000), Iron);
	Box(C.Body, FVector(0, 0, -4500), FVector(22000, 16000, 5000), Iron * 0.7f);
	for (int32 i = 0; i < 18; ++i)
	{
		const uint32 H = Hash(i, 91, 5u);
		const float X = (Hash01(H) - 0.5f) * 26000.f, Y = (Hash01(H * 3u) - 0.5f) * 20000.f;
		const float BH = 4000.f + Hash01(H * 7u) * 18000.f;
		const float BW = 2500.f + Hash01(H * 11u) * 3500.f;
		Box(C.Body, FVector(X, Y, 2000.f + BH * 0.5f), FVector(BW, BW, BH), Con * (0.7f + Hash01(H * 13u) * 0.5f));
		// file di finestre accese
		for (int32 f = 0; f < 4; ++f)
		{
			if (Hash01(H * (17u + f)) < 0.45f) { continue; }
			Box(C.Body, FVector(X - BW * 0.5f - 30.f, Y, 2000.f + BH * (0.2f + f * 0.2f)), FVector(60, BW * 0.8f, 400), Lit, 3.f);
		}
	}
	Box(C.Body, FVector(-9000, 6000, 18000), FVector(1600, 1600, 28000), Iron, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	Box(C.Body, FVector(-9000, 6000, 32200), FVector(1700, 1700, 500), FLinearColor(1.f, 0.3f, 0.1f), 8.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	C.HeadPivot = Pivot(C.Body, FVector(16500, 0, 2000));
	Box(C.HeadPivot, FVector(1500, 0, 0), FVector(3000, 9000, 3000), Iron);
	Box(C.HeadPivot, FVector(3050, 0, 0), FVector(100, 6000, 800), FLinearColor(1.f, 0.1f, 0.05f), 12.f);
	for (int32 i = 0; i < 4; ++i)
	{
		const float SX = (i < 2) ? 1.f : -1.f, SY = (i % 2) ? 1.f : -1.f;
		FEyeColossusLeg L;
		L.Hip = Pivot(C.Root, FVector(SX * 12000.f, SY * 10000.f, Leg));
		Box(L.Hip, FVector(0, 0, -Leg * 0.25f), FVector(1600, 1600, Leg * 0.5f), Iron);
		L.Knee = Pivot(L.Hip, FVector(0, 0, -Leg * 0.5f));
		Box(L.Knee, FVector(0, 0, -Leg * 0.25f), FVector(1300, 1300, Leg * 0.5f), Iron);
		Box(L.Knee, FVector(0, 0, -Leg * 0.5f + 400.f), FVector(3500, 3500, 800), Iron);
		L.Phase = (i == 0 || i == 3) ? 0.f : PI;
		L.Length = Leg;
		L.Side = SY;
		C.Legs.Add(L);
	}
}

void AEyeColossi::BuildGoldMother(FEyeColossus& C)
{
	// La madre dei ragni d'oro: un corpo come una collina, sei zampe
	const FLinearColor Gold(0.75f, 0.5f, 0.12f), Dark(0.3f, 0.18f, 0.04f);
	const float Leg = 16000.f;
	C.HipHeight = Leg * 0.8f;
	C.Speed = 900.f;
	C.StepRate = 0.07f;
	C.Body = Pivot(C.Root, FVector(0, 0, C.HipHeight));
	Box(C.Body, FVector(-9000, 0, 3000), FVector(22000, 18000, 14000), Gold, 0.f, FRotator(-12, 0, 0), TEXT("Sphere"), 1.f);
	Box(C.Body, FVector(3000, 0, 0), FVector(11000, 11000, 7000), Gold, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 1.f);
	C.HeadPivot = Pivot(C.Body, FVector(9000, 0, 0));
	Box(C.HeadPivot, FVector(1500, 0, 0), FVector(6000, 7000, 4500), Dark, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 1.f);
	for (int32 e = 0; e < 6; ++e)
	{
		Box(C.HeadPivot, FVector(4300, (e % 3 - 1) * 1600.f, (e < 3 ? 900.f : -300.f)), FVector(700, 700, 700), FLinearColor(1.f, 0.05f, 0.02f), 40.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	for (int32 i = 0; i < 6; ++i)
	{
		const float S = (i < 3) ? -1.f : 1.f;
		const int32 k = i % 3;
		FEyeColossusLeg L;
		L.Hip = Pivot(C.Root, FVector(4000.f - k * 5000.f, S * 5000.f, C.HipHeight));
		L.Hip->SetRelativeRotation(FRotator(0.f, S * (90.f - (k - 1) * 30.f), 0.f));
		Box(L.Hip, FVector(Leg * 0.3f, 0, Leg * 0.15f), FVector(Leg * 0.65f, 900, 900), Gold, 0.f, FRotator(25, 0, 0), TEXT("Cube"), 1.f);
		L.Knee = Pivot(L.Hip, FVector(Leg * 0.58f, 0, Leg * 0.28f));
		Box(L.Knee, FVector(Leg * 0.12f, 0, -Leg * 0.5f), FVector(700, 700, Leg * 1.05f), Dark, 0.f, FRotator(-14, 0, 0), TEXT("Cube"), 1.f);
		L.Phase = ((k + (S > 0 ? 1 : 0)) % 2) * PI;
		L.Length = Leg;
		L.Side = S;
		C.Legs.Add(L);
	}
}

void AEyeColossi::BuildChoir(FEyeColossus& C)
{
	// IL CORO: un celeste grande come il cielo. Gambe sottilissime, un corpo a
	// campana bianca, l'aureola accesa, otto occhi che guardano in giu'.
	const FLinearColor Pale(0.55f, 0.58f, 0.66f), Gold(0.9f, 0.62f, 0.18f);
	const float Leg = 26000.f;
	C.HipHeight = Leg;
	C.Speed = 380.f;
	C.StepRate = 0.03f;
	C.Body = Pivot(C.Root, FVector(0, 0, Leg));
	Box(C.Body, FVector(0, 0, 4000), FVector(9000, 9000, 9000), Pale, 0.4f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(C.Body, FVector(0, 0, -1500), FVector(8000, 8000, 2500), Pale * 0.6f, 0.2f, FRotator::ZeroRotator, TEXT("Cylinder"));
	for (int32 e = 0; e < 8; ++e)
	{
		const float A = e * PI / 4.f;
		Box(C.Body, FVector(FMath::Cos(A) * 4300.f, FMath::Sin(A) * 4300.f, 2500.f), FVector(1200, 1200, 1200), FLinearColor(0.9f, 0.85f, 0.75f), 1.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(C.Body, FVector(FMath::Cos(A) * 4850.f, FMath::Sin(A) * 4850.f, 2400.f), FVector(500, 500, 500), FLinearColor(1.f, 0.45f, 0.05f), 30.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	C.HeadPivot = Pivot(C.Body, FVector(0, 0, 11000));
	for (int32 i = 0; i < 28; ++i)
	{
		const float A = i * 2.f * PI / 28.f;
		Box(C.HeadPivot, FVector(FMath::Cos(A) * 7000.f, FMath::Sin(A) * 7000.f, 0.f), FVector(1700, 450, 450), Gold, 25.f, FRotator(0, A * 180.f / PI + 90.f, 0));
	}
	// i veli: lunghi drappi che pendono fino a terra
	for (int32 i = 0; i < 6; ++i)
	{
		const float A = i * PI / 3.f + 0.3f;
		Box(C.Body, FVector(FMath::Cos(A) * 3500.f, FMath::Sin(A) * 3500.f, -9000.f), FVector(300, 2600, 16000), Pale * 0.8f, 0.6f, FRotator(0, A * 180.f / PI, 0));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const float A = i * 2.f * PI / 3.f;
		FEyeColossusLeg L;
		L.Hip = Pivot(C.Root, FVector(FMath::Cos(A) * 2500.f, FMath::Sin(A) * 2500.f, Leg));
		Box(L.Hip, FVector(0, 0, -Leg * 0.25f), FVector(350, 350, Leg * 0.5f), Pale * 0.5f);
		L.Knee = Pivot(L.Hip, FVector(0, 0, -Leg * 0.5f));
		Box(L.Knee, FVector(0, 0, -Leg * 0.25f), FVector(300, 300, Leg * 0.5f), Pale * 0.5f);
		L.Phase = i * 2.f * PI / 3.f;
		L.Length = Leg;
		L.Side = (i == 1) ? 1.f : -1.f;
		C.Legs.Add(L);
	}
}

void AEyeColossi::BeginPlay()
{
	Super::BeginPlay();
	// FASE E: i quattro colossi lontani (il pastore a margherita, la citta' che cammina, la madre d'oro, il
	// coro celeste) sono stati tolti su richiesta dell'utente: al loro posto ci sono i giganti a blocchi
	// (Terra/EyeGiant), che si avvicinano e si combattono. Questo attore resta per farli arrivare.
	if (bOldColossi)
	for (int32 i = 0; i < 4; ++i)
	{
		FEyeColossus C;
		C.Kind = i;
		C.Root = NewObject<USceneComponent>(this);
		C.Root->SetupAttachment(RootComponent);
		C.Root->SetAbsolute(true, true, true);
		C.Root->RegisterComponent();
		switch (i)
		{
		case 0: BuildShepherd(C); break;
		case 1: BuildWalkingCity(C); break;
		case 2: BuildGoldMother(C); break;
		default: BuildChoir(C); break;
		}
		// piu' grandi delle montagne: tutto in scala
		static const float Scales[] = { 5.2f, 4.5f, 4.8f, 6.4f };
		C.Scale = Scales[i];
		C.Root->SetWorldScale3D(FVector(C.Scale));
		C.Speed *= C.Scale;
		const float A = i * 1.7f + 0.4f;
		const float D = MinDist * 1.15f + i * 160000.f;
		C.Pos = FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
		C.Heading = FMath::RadiansToDegrees(A) + 90.f + FMath::FRandRange(-30.f, 30.f);
		C.CallTimer = FMath::FRandRange(20.f, 60.f);
		Colossi.Add(C);
	}
}

void AEyeColossi::Step(FEyeColossus& C, const FVector& Foot)
{
	UEyeSfx* S = UEyeSfx::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Player)
	{
		return;
	}
	const float D = FVector::Dist(Foot, Player->GetActorLocation());
	if (S)
	{
		S->PlayFar(TEXT("colossus_step"), Foot, 1.f, FMath::FRandRange(0.85f, 1.05f) * (C.Kind == 1 ? 0.8f : 1.f), 1200000.f);
	}
	// La terra trema quando arriva il suono
	const float Delay = D / 34300.f;
	const float Strength = FMath::Clamp(1.f - D / 2000000.f, 0.f, 1.f) * 0.45f * C.Scale / 2.5f;
	if (Strength > 0.02f)
	{
		TWeakObjectPtr<AEyeColossi> Self(this);
		FTimerHandle T;
		GetWorldTimerManager().SetTimer(T, [Self, Strength]()
		{
			if (!Self.IsValid()) { return; }
			APlayerController* PC2 = Self->GetWorld()->GetFirstPlayerController();
			if (const APawn* P = PC2 ? PC2->GetPawn() : nullptr)
			{
				AEyeSurvivor::Shake(Self.Get(), P->GetActorLocation(), Strength, 1000.f);
			}
		}, FMath::Max(0.01f, Delay), false);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Smoke(Foot + FVector(0, 0, 800.f * C.Scale), 4, 5000.f * C.Scale, FLinearColor(0.12f, 0.1f, 0.08f), 14.f, 200.f * C.Scale);
	}
}

void AEyeColossi::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeBeast::UpdateSpawner(this, Dt);   // (Claude di Simo) i mostri giganti dei pianeti
	AEyeGiant::UpdateSpawner(this, Dt);   // FASE E: i giganti a blocchi (vicini, si combattono)
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	const FVector PP = Player ? Player->GetActorLocation() : FVector::ZeroVector;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	// (Claude di Simo) in rete i colossi li muove chi ospita: chi e' entrato li mette dove dice la rete
	AEyeNetState* NetS = EyeNet::IsNet(this) ? AEyeNetState::Get(this) : nullptr;
	const bool bNetClient = NetS && EyeNet::IsClient(this) && NetS->Colossi.Num() == Colossi.Num() * 4;
	if (NetS && !EyeNet::IsClient(this)) { NetS->Colossi.SetNum(Colossi.Num() * 4); }
	int32 Ci = 0;
	for (FEyeColossus& C : Colossi)
	{
		const int32 Ni = (Ci++) * 4;
		if (bNetClient)
		{
			const FVector NetPos(NetS->Colossi[Ni], NetS->Colossi[Ni + 1], 0.f);
			C.Pos = FVector::Dist2D(C.Pos, NetPos) > 20000.f ? NetPos : FMath::VInterpTo(C.Pos, NetPos, Dt, 3.f);
			C.Heading = NetS->Colossi[Ni + 2];
			C.Phase = NetS->Colossi[Ni + 3];
		}
		else
		{
		// Sempre all'orizzonte: se si avvicina troppo, gira; se si allontana, torna (in rete: dal giocatore piu' vicino)
		FVector PNear = PP;
		if (NetS) { float Nd = 0.f; if (const AEyeSurvivor* Ns = EyeNet::NearestSurvivor(this, C.Pos, &Nd)) { PNear = Ns->GetActorLocation(); } }
		const FVector To = FVector(PNear.X - C.Pos.X, PNear.Y - C.Pos.Y, 0.f);
		const float D = To.Size();
		float WantHeading = C.Heading;
		if (D < MinDist) { WantHeading = (-To).Rotation().Yaw; }
		else if (D > MaxDist) { WantHeading = To.Rotation().Yaw; }
		else { WantHeading = To.Rotation().Yaw + 90.f * (C.Kind == 1 ? -1.f : 1.f); }
		C.Heading += FMath::Clamp(FRotator::NormalizeAxis(WantHeading - C.Heading), -1.f, 1.f) * Dt * 1.5f;
		const FVector Fwd = FRotator(0.f, C.Heading, 0.f).Vector();
		C.Pos += Fwd * C.Speed * Dt;
		C.Phase += C.StepRate * Dt * 2.f * PI;
		if (NetS)
		{
			NetS->Colossi[Ni] = C.Pos.X; NetS->Colossi[Ni + 1] = C.Pos.Y;
			NetS->Colossi[Ni + 2] = C.Heading; NetS->Colossi[Ni + 3] = FMath::Fmod(C.Phase, 2000.f * PI);
		}
		}
		const float G = TerrainAt(W, C.Pos);
		C.GroundZ = (C.GroundZ == 0.f) ? G : FMath::FInterpTo(C.GroundZ, G, Dt, 0.2f);

		const float Bob = FMath::Abs(FMath::Sin(C.Phase)) * C.HipHeight * 0.025f;
		C.Root->SetWorldLocationAndRotation(FVector(C.Pos.X, C.Pos.Y, C.GroundZ - C.HipHeight * 0.05f * C.Scale), FRotator(0.f, C.Heading, 0.f));
		C.Body->SetRelativeLocation(FVector(0.f, 0.f, C.HipHeight + Bob));
		C.Body->SetRelativeRotation(FRotator(FMath::Sin(C.Phase * 2.f) * 1.2f, 0.f, FMath::Sin(C.Phase) * 2.f));
		if (C.HeadPivot)
		{
			C.HeadPivot->SetRelativeRotation(FRotator(FMath::Sin(Time * 0.21f) * 6.f - (C.Kind == 0 ? 10.f : 0.f), FMath::Sin(Time * 0.13f + C.Kind) * 14.f, FMath::Sin(Time * 0.17f) * 5.f));
		}
		for (FEyeColossusLeg& L : C.Legs)
		{
			const float Ph = C.Phase + L.Phase;
			const float Swing = FMath::Sin(Ph);
			const float Lift = FMath::Max(0.f, FMath::Cos(Ph));
			if (C.Kind == 2)
			{
				const FRotator Base = L.Hip->GetRelativeRotation();
				L.Hip->SetRelativeRotation(FRotator(Lift * 12.f, Base.Yaw, 0.f));
				L.Knee->SetRelativeRotation(FRotator(0.f, Swing * 10.f * L.Side, 0.f));
			}
			else
			{
				L.Hip->SetRelativeLocation(FVector(L.Hip->GetRelativeLocation().X, L.Hip->GetRelativeLocation().Y, C.HipHeight + Bob));
				L.Hip->SetRelativeRotation(FRotator(-Swing * 22.f, 0.f, 0.f));
				L.Knee->SetRelativeRotation(FRotator(Lift * 35.f, 0.f, 0.f));
			}
			const bool bDown = Lift < 0.05f;
			if (bDown && !L.bWasDown)
			{
				const FVector Foot = L.Knee->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, -L.Length * 0.5f));
				Step(C, FVector(Foot.X, Foot.Y, C.GroundZ));
			}
			L.bWasDown = bDown;
		}
		C.CallTimer -= Dt;
		if (C.CallTimer <= 0.f)
		{
			C.CallTimer = FMath::FRandRange(40.f, 90.f);
			if (UEyeSfx* S = UEyeSfx::Get(this))
			{
				S->PlayFar(TEXT("colossus_call"), C.Root->GetComponentLocation() + FVector(0, 0, C.HipHeight * 1.5f), 1.f, 0.6f + C.Kind * 0.15f, 1500000.f);
			}
		}
	}
}
