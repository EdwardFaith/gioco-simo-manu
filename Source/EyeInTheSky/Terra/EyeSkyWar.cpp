#include "Terra/EyeSkyWar.h"
#include "Net/EyeNet.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Core/EyeAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	const int32 NumFighters = 16;
	const FLinearColor RedHull(0.22f, 0.03f, 0.02f);
	const FLinearColor BoneHull(0.55f, 0.52f, 0.45f);

	float TerrainZ(const AEyeVoxelWorld* W, const FVector& P)
	{
		if (!W)
		{
			return WaterLevel * VoxelSize;
		}
		if (W->IsGeneratedAt(P))
		{
			return W->GroundZ(P);
		}
		return FMath::Max(W->SampleAt(P).Height, WaterLevel) * (float)VoxelSize;
	}
}

AEyeSkyWar::AEyeSkyWar()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AEyeSkyWar::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Emissive, const FRotator& Rot, const TCHAR* Shape, float Metal)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::Shape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCustomPrimitiveDataVector4(0, FVector4(Color.R, Color.G, Color.B, Emissive));
	M->SetCustomPrimitiveDataFloat(4, 0.6f);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->SetCastShadow(false);
	M->bNeverDistanceCull = true;
	M->RegisterComponent();
	return M;
}

UStaticMeshComponent* AEyeSkyWar::Cyl(USceneComponent* Parent, const FVector& Loc, float Len, float Dia, const FLinearColor& Color, float Emissive, const FRotator& Rot, float Metal)
{
	// un cilindro steso lungo X (Rot gira l'asse)
	const FRotator R = (Rot.Quaternion() * FRotator(90.f, 0.f, 0.f).Quaternion()).Rotator();
	return Box(Parent, Loc, FVector(Dia, Dia, Len), Color, Emissive, R, TEXT("Cylinder"), Metal);
}

USceneComponent* AEyeSkyWar::MakeFighter(int32 Side, int32 Variant)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	const FLinearColor C = Side == 0 ? RedHull : BoneHull;
	const FLinearColor Dark = C * 0.35f;
	const FLinearColor Trim = Side == 0 ? FLinearColor(0.05f, 0.05f, 0.05f) : FLinearColor(0.75f, 0.55f, 0.18f);
	const FLinearColor Glow = Side == 0 ? FLinearColor(1.f, 0.4f, 0.12f) : FLinearColor(0.5f, 0.85f, 1.f);
	const FLinearColor Glass(0.05f, 0.08f, 0.1f);
	if (Side == 0)
	{
		// I ROSSI: caccia da sfondamento, fusoliera tonda, ali a freccia rovescia, due motori enormi
		Cyl(R, FVector(0, 0, 0), 2400.f, 360.f, C, 0.f, FRotator::ZeroRotator, 0.7f);
		Box(R, FVector(1500, 0, 0), FVector(360, 360, 700), Dark, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));                  // il muso
		Box(R, FVector(1980, 0, 0), FVector(30, 30, 500), Trim, 0.f, FRotator(-90, 0, 0), TEXT("Cylinder"));               // la sonda
		Box(R, FVector(520, 0, 170), FVector(560, 220, 180), Glass, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 0.9f);     // la cupola
		Box(R, FVector(560, 0, 200), FVector(300, 120, 60), Glow, 3.f, FRotator::ZeroRotator, TEXT("Sphere"));             // il pilota acceso
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(-250, s * 1050.f, -30), FVector(1000, 1800, 70), C, 0.f, FRotator(0, s * (Variant ? 18.f : 28.f), s * -3.f));   // l'ala
			Box(R, FVector(-560, s * 1850.f, -60), FVector(500, 90, 90), Trim, 0.f);                                         // il cannone in punta
			Cyl(R, FVector(-220, s * 1850.f, -60), 520.f, 40.f, Trim);
			Box(R, FVector(-1150, s * 520.f, 120), FVector(420, 900, 50), Dark, 0.f, FRotator(0, s * -15.f, s * 12.f));    // l'impennaggio
			Cyl(R, FVector(-800, s * 300.f, -40), 1500.f, 300.f, Dark, 0.f, FRotator::ZeroRotator, 0.8f);                  // il motore
			Cyl(R, FVector(-1580, s * 300.f, -40), 80.f, 250.f, Glow, 30.f);                                                // l'ugello acceso
			Box(R, FVector(-1800, s * 300.f, -40), FVector(240, 240, 600), Glow, 12.f, FRotator(90, 0, 0), TEXT("Cone"));   // la fiamma
		}
		Box(R, FVector(-1100, 0, 420), FVector(520, 50, 560), Dark, 0.f, FRotator(-28, 0, 0));
		Box(R, FVector(-100, 0, -230), FVector(900, 120, 120), Trim, 0.f);                                                     // la bomba sotto
	}
	else
	{
		// LE OSSA: intercettori celesti, a disco e lama, oro e bianco, senza giunture
		Box(R, FVector(0, 0, 0), FVector(2200, 2200, 300), C, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 0.4f);                 // il disco
		Box(R, FVector(0, 0, 0), FVector(2300, 2300, 70), Trim, 2.f, FRotator::ZeroRotator, TEXT("Cylinder"), 1.f);              // l'anello d'oro
		Box(R, FVector(300, 0, 150), FVector(700, 500, 300), Glass, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 0.9f);
		Box(R, FVector(1500, 0, 0), FVector(1400, 160, 120), C, 0.f, FRotator(0, 0, 0));                                          // la lama
		Box(R, FVector(2300, 0, 0), FVector(160, 160, 500), Trim, 1.f, FRotator(-90, 0, 0), TEXT("Cone"));
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(-400, s * 1300.f, 0), FVector(1400, 220, 90), C, 0.f, FRotator(0, s * (Variant ? -30.f : -45.f), 0)); // le pinne
			Box(R, FVector(-900, s * 600.f, 0), FVector(300, 300, 300), Glow, 15.f, FRotator::ZeroRotator, TEXT("Sphere"));      // i nuclei accesi
		}
		Box(R, FVector(-1100, 0, 0), FVector(400, 400, 400), Glow, 25.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	return R;
}

USceneComponent* AEyeSkyWar::MakeCapital(FEyeCapital& Cap)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	const bool bRed = Cap.Side == 0;
	const FLinearColor C = bRed ? FLinearColor(0.09f, 0.03f, 0.025f) : FLinearColor(0.5f, 0.48f, 0.42f);
	const FLinearColor Dark = C * 0.45f;
	const FLinearColor Win = bRed ? FLinearColor(1.f, 0.55f, 0.2f) : FLinearColor(0.7f, 0.9f, 1.f);
	const FLinearColor Glow = bRed ? FLinearColor(1.f, 0.35f, 0.1f) : FLinearColor(0.55f, 0.85f, 1.f);
	const float L = 60000.f;
	if (bRed)
	{
		// la corazzata rossa: una cattedrale di ferro coricata, ponti a gradoni, una foresta di cannoni
		Box(R, FVector(0, 0, 0), FVector(L, 7000, 5200), C);
		Box(R, FVector(-4000, 0, 3800), FVector(L * 0.7f, 5200, 2600), C * 1.2f);
		Box(R, FVector(-12000, 0, 6800), FVector(L * 0.35f, 3600, 3600), C);
		Box(R, FVector(-14000, 0, 11000), FVector(4200, 2600, 5200), Dark);                                   // la torre di comando
		Box(R, FVector(-14000, 0, 14500), FVector(800, 800, 4000), Dark);
		Box(R, FVector(L * 0.5f + 5500, 0, -500), FVector(7000, 6000, 11000), Dark, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));   // la prua a sperone
		Box(R, FVector(0, 0, -3600), FVector(L * 0.85f, 3000, 2200), Dark);                                   // la chiglia
		for (int32 s = -1; s <= 1; s += 2)
		{
			for (int32 i = 0; i < 9; ++i)
			{
				const float X = -24000.f + i * 5600.f;
				Box(R, FVector(X, s * 3800.f, 1200), FVector(2400, 1200, 1300), Dark);                         // le casematte
				Cyl(R, FVector(X + 2600, s * 3800.f, 1300), 3200.f, 320.f, Dark);
				Cap.Guns.Add(FVector(X + 4200, s * 3800.f, 1300));
				Box(R, FVector(X, s * 3540.f, -900), FVector(4200, 60, 220), Win, 6.f);                        // gli oblo' accesi
				Box(R, FVector(X, s * 3540.f, -1600), FVector(4200, 60, 220), Win, 4.f);
			}
		}
		for (int32 e = 0; e < 4; ++e)
		{
			const float Y = (e - 1.5f) * 1700.f;
			Cyl(R, FVector(-L * 0.5f - 1200.f, Y, 0), 2400.f, 1500.f, Dark);
			Cyl(R, FVector(-L * 0.5f - 2500.f, Y, 0), 200.f, 1300.f, Glow, 40.f);
		}
	}
	else
	{
		// la nave celeste: un fuso bianco con anelli d'oro, senza cannoni visibili: spara luce dagli anelli
		Cyl(R, FVector(0, 0, 0), L, 8000.f, C, 0.f, FRotator::ZeroRotator, 0.3f);
		Box(R, FVector(L * 0.5f + 6000.f, 0, 0), FVector(8000, 8000, 12000), C, 0.f, FRotator(-90, 0, 0), TEXT("Cone"), 0.3f);
		Box(R, FVector(-L * 0.5f - 3000.f, 0, 0), FVector(8000, 8000, 6000), C * 0.8f, 0.f, FRotator(90, 0, 0), TEXT("Cone"), 0.3f);
		for (int32 i = 0; i < 7; ++i)
		{
			const float X = -24000.f + i * 8000.f;
			Cyl(R, FVector(X, 0, 0), 900.f, 12000.f, FLinearColor(0.85f, 0.62f, 0.2f), 2.f, FRotator::ZeroRotator, 1.f);   // gli anelli
			Cyl(R, FVector(X, 0, 0), 300.f, 12400.f, Win, 12.f);
			for (int32 a = 0; a < 4; ++a)
			{
				const float Ang = a * HALF_PI + 0.5f;
				Cap.Guns.Add(FVector(X, FMath::Cos(Ang) * 6000.f, FMath::Sin(Ang) * 6000.f));
			}
		}
		Box(R, FVector(0, 0, 5200), FVector(L * 0.6f, 1200, 2400), C, 0.f, FRotator::ZeroRotator, TEXT("Sphere"), 0.3f);   // la cresta
		Box(R, FVector(-L * 0.5f - 6200.f, 0, 0), FVector(3000, 3000, 3000), Glow, 50.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	return R;
}

USceneComponent* AEyeSkyWar::MakeLander(FEyeLander& Ld)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	const bool bRed = Ld.Side == 0;
	const FLinearColor C = bRed ? FLinearColor(0.12f, 0.035f, 0.03f) : FLinearColor(0.58f, 0.55f, 0.48f);
	const FLinearColor Dark = C * 0.4f;
	const FLinearColor Glow = bRed ? FLinearColor(1.f, 0.45f, 0.15f) : FLinearColor(0.6f, 0.9f, 1.f);
	const FLinearColor Hz(0.6f, 0.45f, 0.05f);
	// 110 m di nave: scafo a gradoni, ponte in alto a prua, quattro gondole coi reattori puntati a terra,
	// la stiva aperta sotto (il fascio da cui scendono)
	Box(R, FVector(0, 0, 0), FVector(11000, 4800, 2600), C);
	Box(R, FVector(-800, 0, 2000), FVector(8000, 3600, 1600), C * 1.15f);
	Box(R, FVector(3600, 0, 3200), FVector(2400, 2400, 1400), Dark);                                         // il ponte
	Box(R, FVector(4300, 0, 3300), FVector(900, 2200, 300), Glow, 6.f);                                      // i vetri del ponte
	Box(R, FVector(6800, 0, -200), FVector(3200, 4200, 4400), Dark, 0.f, FRotator(-90, 0, 0), TEXT("Cone"));
	Box(R, FVector(-6200, 0, 0), FVector(1600, 4000, 2200), Dark);
	Box(R, FVector(0, 0, -1500), FVector(5600, 2600, 500), FLinearColor(0.02f, 0.02f, 0.02f));               // la stiva
	Box(R, FVector(0, 0, -1780), FVector(5800, 2800, 80), Hz, 3.f);                                           // il bordo a strisce
	for (int32 s = -1; s <= 1; s += 2)
	{
		for (int32 k = -1; k <= 1; k += 2)
		{
			const FVector P(k * 3600.f, s * 3300.f, -300.f);
			Box(R, P + FVector(0, -s * 700.f, 0), FVector(1600, 1400, 500), Dark);                             // il braccio
			Box(R, P, FVector(1700, 1700, 2400), Dark, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));        // la gondola
			Box(R, P - FVector(0, 0, 1300), FVector(1300, 1300, 200), Glow, 40.f, FRotator::ZeroRotator, TEXT("Cylinder"));
			Box(R, P - FVector(0, 0, 2400), FVector(1100, 1100, 2000), Glow, 10.f, FRotator(180, 0, 0), TEXT("Cone"));   // la fiamma verso il basso
		}
		for (int32 i = 0; i < 10; ++i) { Box(R, FVector(-4500 + i * 1000.f, s * 2420.f, 500), FVector(600, 60, 160), Glow, 5.f); }   // gli oblo'
		Box(R, FVector(-5000, s * 2500.f, 1200), FVector(200, 200, 200), s > 0 ? FLinearColor(0.1f, 1.f, 0.2f) : FLinearColor(1.f, 0.1f, 0.05f), 40.f, FRotator::ZeroRotator, TEXT("Sphere"));
	}
	Box(R, FVector(-2000, 1200, 4200), FVector(150, 150, 3000), Dark, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));   // le antenne
	Box(R, FVector(-2600, -1200, 3800), FVector(150, 150, 2200), Dark, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
	// il fascio di luce della stiva: si accende quando sbarcano
	Ld.Beam = NewObject<USceneComponent>(this);
	Ld.Beam->SetupAttachment(R);
	Ld.Beam->RegisterComponent();
	Box(Ld.Beam, FVector(0, 0, -0.5f * 100.f), FVector(2400, 2400, 100), Glow, 3.f, FRotator::ZeroRotator, TEXT("Cylinder"), 0.f)->SetCastShadow(false);
	Ld.Beam->SetVisibility(false, true);
	R->SetVisibility(false, true);
	return R;
}

void AEyeSkyWar::BeginPlay()
{
	Super::BeginPlay();
	Fighters.SetNum(NumFighters);
	for (int32 i = 0; i < NumFighters; ++i)
	{
		FEyeFighter& F = Fighters[i];
		F.Side = i % 2;
		F.Root = MakeFighter(F.Side, (i / 2) % 2);
		SpawnFighterAt(F, FVector(0, 0, 90000.f));
		F.Pos += FMath::VRand() * 80000.f;
		F.Pos.Z = FMath::Max(F.Pos.Z, 50000.f);
	}
	// le due corazzate, una per flotta, alte sopra la battaglia, di fianco l'una all'altra
	for (int32 s = 0; s < 2; ++s)
	{
		FEyeCapital& C = Capitals.AddDefaulted_GetRef();
		C.Side = s;
		C.Offset = FVector(s ? 30000.f : -40000.f, s ? 90000.f : -90000.f, s ? 70000.f : 60000.f);
		C.Yaw = s ? 200.f : 20.f;
		C.FireTimer = FMath::FRandRange(1.f, 3.f);
		C.Root = MakeCapital(C);
	}
	// le navi da sbarco: una per flotta, in orbita finche' non tocca a loro
	for (int32 s = 0; s < 2; ++s)
	{
		FEyeLander& L = Landers.AddDefaulted_GetRef();
		L.Side = s;
		L.Root = MakeLander(L);
		if (L.Beam)
		{
			TArray<USceneComponent*> Kids;
			L.Beam->GetChildrenComponents(true, Kids);
			for (USceneComponent* K : Kids)
			{
				if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(K)) { M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraGlowParticle"))); M->SetCustomPrimitiveDataVector4(0, FVector4(s ? 0.5f : 1.f, s ? 0.8f : 0.4f, s ? 1.f : 0.15f, 1.6f)); }
			}
		}
	}
}

void AEyeSkyWar::UpdateCapitals(float Dt, const FVector& Center, const FVector& PlayerPos)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		if (!C.Root) { continue; }
		// derivano piano, si girano attorno
		C.Yaw += Dt * 0.6f * (C.Side ? -1.f : 1.f);
		const FVector Drift(FMath::Sin(Time * 0.01f + i) * 15000.f, FMath::Cos(Time * 0.013f + i) * 15000.f, FMath::Sin(Time * 0.05f + i) * 1500.f);
		const FVector Pos = FVector(Center.X, Center.Y, PlayerPos.Z) + C.Offset + Drift;
		const FRotator Rot(FMath::Sin(Time * 0.07f + i) * 1.5f, C.Yaw, FMath::Sin(Time * 0.05f + i * 2.f) * 2.f);
		C.Root->SetWorldLocationAndRotation(Pos, Rot);
		// le bordate: una salva di traccianti verso l'altra, che si accende di colpi sullo scafo
		C.FireTimer -= Dt;
		if (C.FireTimer > 0.f || !Capitals.IsValidIndex(1 - i) || !Capitals[1 - i].Root || C.Guns.Num() == 0) { continue; }
		C.FireTimer = FMath::FRandRange(1.2f, 3.5f);
		const FEyeCapital& O = Capitals[1 - i];
		const FTransform Me = C.Root->GetComponentTransform();
		const FTransform Them = O.Root->GetComponentTransform();
		const int32 N = FMath::RandRange(3, 7);
		const FLinearColor TC = C.Side ? FLinearColor(0.6f, 0.9f, 1.f) : FLinearColor(1.f, 0.5f, 0.15f);
		const float W2 = FMath::Clamp(FVector::Dist(Me.GetLocation(), PlayerPos) * 0.004f, 120.f, 900.f);
		for (int32 k = 0; k < N; ++k)
		{
			const FVector From = Me.TransformPosition(C.Guns[FMath::RandRange(0, C.Guns.Num() - 1)]);
			const FVector To = Them.TransformPosition(FVector(FMath::FRandRange(-26000.f, 26000.f), FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-2000.f, 3000.f)));
			if (FX)
			{
				FX->Tracer(From, To, TC, 90000.f, W2 * (C.Side ? 1.6f : 1.f));
				if (FMath::FRand() < 0.6f)
				{
					FEyeParticle P;
					P.Pos = To;
					P.Size = FVector(FMath::FRandRange(1500.f, 3500.f));
					P.Life = 0.5f;
					P.Gravity = 0.f;
					P.Color = FLinearColor(1.f, 0.6f, 0.2f);
					P.Emissive = 60.f;
					P.Flags = EyeFX::Grow | EyeFX::Fade;
					FX->Spawn(P, true);
					FX->Smoke(To, 1, 2400.f, FLinearColor(0.04f, 0.035f, 0.03f), 12.f, 200.f);
				}
			}
		}
		if (S) { S->PlayFar(C.Side ? TEXT("celestial_beam") : TEXT("naval_gun"), Me.GetLocation(), 0.8f, FMath::FRandRange(0.5f, 0.7f), 400000.f); }
	}
}

void AEyeSkyWar::UpdateLanders(float Dt, const FVector& PlayerPos)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraDirector* Dir = AEyeTerraDirector::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Player = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	constexpr float DescendTime = 24.f, HoverTime = 40.f, AscendTime = 22.f, Orbit = 260000.f, HoverH = 4200.f;

	// tocca a una nave? mai nei primi minuti, mai sopra casa
	LanderTimer -= Dt;
	if (LanderTimer <= 0.f)
	{
		LanderTimer = FMath::FRandRange(260.f, 420.f);
		const bool bCalm = !Dir || Dir->IsGrace() || Dir->IsSafeZone(PlayerPos, 6000.f) || !Dir->bSpawning || !W || (Player && Player->IsRiding());
		FEyeLander* Free = nullptr;
		for (FEyeLander& L : Landers) { if (L.State == 0) { Free = &L; break; } }
		if (!bCalm && Free)
		{
			for (int32 Try = 0; Try < 8; ++Try)
			{
				const FVector D = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
				FVector G = PlayerPos + D * FMath::FRandRange(9000.f, 14000.f);
				if (!W->IsGeneratedAt(G) || Dir->IsSafeZone(G, 4000.f)) { continue; }
				G.Z = W->GroundZ(G);
				if (G.Z < (WaterLevel + 1) * VoxelSize) { continue; }
				Free->Ground = G;
				Free->Yaw = FMath::FRandRange(0.f, 360.f);
				Free->State = 1;
				Free->T = 0.f;
				Free->Dropped = 0;
				Free->DropTimer = 2.f;
				Free->Root->SetVisibility(true, true);
				if (Free->Beam) { Free->Beam->SetVisibility(false, true); }
				if (Player) { Player->ShowMessage(Free->Side ? TEXT("UNA NAVE CELESTE SCENDE DALL'ORBITA") : TEXT("UNA NAVE DA SBARCO SCENDE DALL'ORBITA"), 4.f, true); }
				if (S) { S->PlayFar(TEXT("ship_horn"), G + FVector(0, 0, 60000.f), 1.f, 0.45f, 600000.f); }
				break;
			}
		}
	}

	for (FEyeLander& L : Landers)
	{
		if (L.State == 0 || !L.Root) { continue; }
		L.T += Dt;
		const FVector Hover = L.Ground + FVector(0, 0, HoverH);
		const FVector High = L.Ground + FVector(-30000.f, 20000.f, Orbit);
		float Engines = 1.f;
		if (L.State == 1)
		{
			// scende di traverso, frena forte alla fine
			const float A = FMath::Clamp(L.T / DescendTime, 0.f, 1.f);
			const float E = 1.f - FMath::Pow(1.f - A, 3.f);
			L.Pos = FMath::Lerp(High, Hover, E);
			if (A >= 1.f) { L.State = 2; L.T = 0.f; if (S) { S->Play(TEXT("ship_launch"), L.Pos, 1.f, 0.55f, 40000.f); } }
		}
		else if (L.State == 2)
		{
			// sbarca: il fascio si accende e i soldati scendono uno a uno
			L.Pos = Hover + FVector(0, 0, FMath::Sin(L.T * 0.8f) * 120.f);
			if (L.Beam)
			{
				L.Beam->SetVisibility(true, true);
				L.Beam->SetRelativeLocation(FVector(0, 0, -1800.f));
				L.Beam->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(1.f, (HoverH - 1800.f) / 100.f)));
			}
			L.DropTimer -= Dt;
			if (L.DropTimer <= 0.f && L.Dropped < 8 && Dir && W)
			{
				L.DropTimer = 1.6f;
				FVector At = L.Ground + FVector(FMath::FRandRange(-700.f, 700.f), FMath::FRandRange(-700.f, 700.f), 0.f);
				if (W->IsGeneratedAt(At))
				{
					At.Z = W->GroundZ(At) + 2.f;
					const EEyeEnemyKind K = L.Side ? ((L.Dropped % 3 == 2) ? EEyeEnemyKind::Seraph : EEyeEnemyKind::Celestial)
						: ((L.Dropped == 0) ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit);
					if (AEyeTerraEnemy* E = Dir->SpawnEnemy(K, At))
					{
						E->SetHome(L.Ground, 3500.f);
						if (FMath::FRand() < 0.6f) { E->Alert(PlayerPos); }
					}
					if (FX) { FX->Flash(At + FVector(0, 0, 100.f), L.Side ? FLinearColor(0.6f, 0.9f, 1.f) : FLinearColor(1.f, 0.5f, 0.2f), 40000.f, 1500.f, 0.2f); }
				}
				++L.Dropped;
			}
			if (L.T > HoverTime) { L.State = 3; L.T = 0.f; if (L.Beam) { L.Beam->SetVisibility(false, true); } if (S) { S->Play(TEXT("ship_launch"), L.Pos, 1.f, 0.5f, 60000.f); } }
		}
		else
		{
			const float A = FMath::Clamp(L.T / AscendTime, 0.f, 1.f);
			L.Pos = FMath::Lerp(Hover, High + FVector(60000.f, 0, 0), A * A);
			if (A >= 1.f) { L.State = 0; L.Root->SetVisibility(false, true); continue; }
		}
		const float Tilt = (L.State == 1) ? FMath::Lerp(14.f, 0.f, FMath::Clamp(L.T / DescendTime, 0.f, 1.f)) : (L.State == 3 ? FMath::Min(L.T * 1.2f, 14.f) : 0.f);
		L.Root->SetWorldLocationAndRotation(L.Pos, FRotator(-Tilt, L.Yaw, FMath::Sin(Time * 0.6f) * 1.2f));
		// la polvere sotto, il rombo, la terra che trema
		const float Alt = L.Pos.Z - L.Ground.Z;
		L.DustTimer -= Dt;
		if (FX && L.DustTimer <= 0.f && Alt < 16000.f)
		{
			L.DustTimer = 0.12f;
			const float Ring = FMath::FRandRange(800.f, 3500.f);
			const float Ang = FMath::FRandRange(0.f, 2.f * PI);
			FX->Smoke(L.Ground + FVector(FMath::Cos(Ang) * Ring, FMath::Sin(Ang) * Ring, 150.f), 2, 700.f * Engines, FLinearColor(0.3f, 0.27f, 0.23f), 4.f, 500.f);
		}
		if (Alt < 12000.f && FMath::FRand() < Dt * 2.f) { AEyeSurvivor::Shake(this, L.Ground, 0.25f, 9000.f); }
	}
}

void AEyeSkyWar::SpawnFighterAt(FEyeFighter& F, const FVector& Center)
{
	const FVector Dir = FRotator(FMath::FRandRange(-10.f, 10.f), FMath::FRandRange(0.f, 360.f), 0.f).Vector();
	F.Pos = Center - Dir * FMath::FRandRange(90000.f, 140000.f) + FVector(0, 0, FMath::FRandRange(-10000.f, 30000.f));
	F.Dir = Dir;
	F.Speed = FMath::FRandRange(6500.f, 9000.f);
	F.bFalling = false;
	F.Respawn = 0.f;
	F.Target = INDEX_NONE;
	F.FireTimer = FMath::FRandRange(1.f, 4.f);
	F.bLow = false;
	F.Root->SetVisibility(true, true);
}

void AEyeSkyWar::Crash(FEyeFighter& F, const FVector& PlayerPos)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const float D = FVector::Dist(F.Pos, PlayerPos);
	if (W && D < 9000.f && W->IsGeneratedAt(F.Pos))
	{
		if (EyeNet::IsClient(this)) { W->DetonateFX(F.Pos, 520.f); } else { W->Detonate(F.Pos, 520.f, 300.f, nullptr); }   // in rete le bombe vere sono di chi ospita
		if (FX)
		{
			FX->Fireball(F.Pos, 700.f);
			FX->Debris(F.Pos, F.Side ? BoneHull : RedHull, 30, F.FallVel * 0.2f, 1400.f, 40.f);
		}
		if (S) { S->Play(TEXT("explosion_near"), F.Pos, 1.f, 0.7f, 20000.f); }
	}
	else
	{
		if (FX)
		{
			FEyeParticle P;
			P.Pos = F.Pos;
			P.Size = FVector(3000.f);
			P.Life = 1.4f;
			P.Gravity = -200.f;
			P.Color = FLinearColor(1.f, 0.45f, 0.1f);
			P.Emissive = 40.f;
			P.Flags = EyeFX::Grow | EyeFX::Fade;
			FX->Spawn(P, true);
			FX->Smoke(F.Pos + FVector(0, 0, 1500.f), 6, 4000.f, FLinearColor(0.05f, 0.04f, 0.04f), 14.f, 300.f);
		}
		if (S) { S->PlayFar(TEXT("explosion_far"), F.Pos, 1.f, FMath::FRandRange(0.6f, 0.85f)); }
	}
	AEyeSurvivor::Shake(this, F.Pos, 0.8f, 12000.f);
	F.Root->SetVisibility(false, true);
	F.Respawn = FMath::FRandRange(6.f, 14.f);
	F.bFalling = false;
}

void AEyeSkyWar::UpdateFighters(float Dt, const FVector& Center, const FVector& PlayerPos)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		FEyeFighter& F = Fighters[i];
		if (F.Respawn > 0.f)
		{
			F.Respawn -= Dt;
			if (F.Respawn <= 0.f)
			{
				SpawnFighterAt(F, Center);
			}
			continue;
		}
		if (F.bFalling)
		{
			// in fiamme, giu' a vite
			F.FallVel.Z -= 980.f * Dt;
			F.Pos += F.FallVel * Dt;
			F.FallSpin += Dt * 400.f;
			F.Dir = F.FallVel.GetSafeNormal();
			F.SmokeTimer -= Dt;
			if (FX && F.SmokeTimer <= 0.f)
			{
				F.SmokeTimer = 0.05f;
				const float Dist = FVector::Dist(F.Pos, PlayerPos);
				const float Sz = FMath::Clamp(Dist * 0.012f, 300.f, 1600.f);
				FX->Smoke(F.Pos, 1, Sz, FLinearColor(0.04f, 0.035f, 0.03f), 9.f, 120.f);
				FEyeParticle P;
				P.Pos = F.Pos;
				P.Size = FVector(Sz * 0.7f);
				P.Life = 0.4f;
				P.Gravity = 0.f;
				P.Color = FLinearColor(1.f, 0.5f, 0.1f);
				P.Emissive = 30.f;
				P.Flags = EyeFX::Shrink;
				FX->Spawn(P, true);
			}
			if (F.Pos.Z < TerrainZ(W, F.Pos) + 100.f)
			{
				Crash(F, PlayerPos);
				continue;
			}
		}
		else
		{
			// Insegue un nemico; se troppo lontano dalla battaglia, ci torna
			if (F.Target == INDEX_NONE || Fighters[F.Target].Respawn > 0.f || Fighters[F.Target].bFalling || FMath::FRand() < Dt * 0.05f)
			{
				int32 Best = INDEX_NONE;
				float BestD = 1e20f;
				for (int32 j = 0; j < Fighters.Num(); ++j)
				{
					const FEyeFighter& O = Fighters[j];
					if (O.Side == F.Side || O.Respawn > 0.f || O.bFalling) { continue; }
					const float D = FVector::DistSquared(O.Pos, F.Pos) * FMath::FRandRange(0.6f, 1.4f);
					if (D < BestD) { BestD = D; Best = j; }
				}
				F.Target = Best;
			}
			FVector Want = F.Dir;
			if (F.Target != INDEX_NONE)
			{
				const FEyeFighter& T = Fighters[F.Target];
				Want = (T.Pos + T.Dir * T.Speed * 0.6f - F.Pos).GetSafeNormal();
			}
			FVector C = Center;
			if (F.bLow) { C = PlayerPos + FVector(0, 0, 9000.f); }
			const FVector ToCenter = C - F.Pos;
			const float Far = FMath::Clamp((ToCenter.Size() - (F.bLow ? 5000.f : 60000.f)) / 50000.f, 0.f, 1.f);
			Want = (Want * (1.f - Far) + ToCenter.GetSafeNormal() * Far * 1.5f).GetSafeNormal();
			// mai troppo bassi
			const float Ground = TerrainZ(W, F.Pos);
			if (F.Pos.Z < Ground + (F.bLow ? 5000.f : 25000.f)) { Want.Z = FMath::Max(Want.Z, 0.5f); Want.Normalize(); }
			const float MaxTurn = FMath::DegreesToRadians(55.f) * Dt;
			const float Ang = FMath::Acos(FMath::Clamp(FVector::DotProduct(F.Dir, Want), -1.f, 1.f));
			const FVector OldDir = F.Dir;
			if (Ang > KINDA_SMALL_NUMBER)
			{
				const float A = FMath::Min(1.f, MaxTurn / Ang);
				F.Dir = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(F.Dir, Want), A).RotateVector(F.Dir).GetSafeNormal();
			}
			const float Turn = FVector::CrossProduct(OldDir, F.Dir).Z / FMath::Max(Dt, 0.001f);
			F.Roll = FMath::FInterpTo(F.Roll, FMath::Clamp(-Turn * 60.f, -75.f, 75.f), Dt, 3.f);
			F.Pos += F.Dir * F.Speed * Dt;

			// Fuoco: raffiche di traccianti
			F.FireTimer -= Dt;
			if (F.Target != INDEX_NONE && F.FireTimer <= 0.f)
			{
				const FEyeFighter& T = Fighters[F.Target];
				const FVector To = T.Pos - F.Pos;
				const float D = To.Size();
				if (D < 30000.f && FVector::DotProduct(To / D, F.Dir) > 0.94f)
				{
					F.FireTimer = FMath::FRandRange(0.7f, 1.6f);
					if (FX)
					{
						const FLinearColor TC = F.Side ? FLinearColor(0.5f, 1.f, 0.6f) : FLinearColor(1.f, 0.35f, 0.15f);
						const float W2 = FMath::Clamp(FVector::Dist(F.Pos, PlayerPos) * 0.004f, 20.f, 160.f);
						for (int32 k = 0; k < 4; ++k)
						{
							const FVector Aim = FMath::VRandCone(To / D, 0.03f);
							FX->Tracer(F.Pos + F.Dir * 1600.f, F.Pos + Aim * (D + 8000.f), TC, 40000.f, W2);
						}
					}
					if (S && FVector::Dist(F.Pos, PlayerPos) < 60000.f)
					{
						S->PlayFar(TEXT("air_guns"), F.Pos, 0.6f, FMath::FRandRange(0.9f, 1.1f), 80000.f);
					}
					// colpito?
					if (FMath::FRand() < 0.07f)
					{
						FEyeFighter& Victim = Fighters[F.Target];
						Victim.bFalling = true;
						Victim.FallVel = Victim.Dir * Victim.Speed * 0.6f;
						Victim.SmokeTimer = 0.f;
						if (FX)
						{
							FEyeParticle P;
							P.Pos = Victim.Pos;
							P.Size = FVector(2500.f);
							P.Life = 0.6f;
							P.Gravity = 0.f;
							P.Color = FLinearColor(1.f, 0.55f, 0.15f);
							P.Emissive = 60.f;
							P.Flags = EyeFX::Grow | EyeFX::Fade;
							FX->Spawn(P, true);
						}
						if (S) { S->PlayFar(TEXT("explosion_far"), Victim.Pos, 0.8f, 1.3f); }
					}
				}
			}
			// motore che passa sopra la testa
			if (S && F.bLow && FVector::Dist(F.Pos, PlayerPos) < 9000.f && FMath::FRand() < Dt * 0.5f)
			{
				S->Play(TEXT("jet_pass"), F.Pos, 1.f, FMath::FRandRange(0.9f, 1.1f), 30000.f);
				F.bLow = false;
			}
		}
		const FRotator Rot = F.Dir.Rotation() + FRotator(0.f, 0.f, F.bFalling ? F.FallSpin : F.Roll);
		F.Root->SetWorldLocationAndRotation(F.Pos, Rot);
	}
	// Ogni tanto uno passa basso, sopra di te
	LowPassTimer -= Dt;
	if (LowPassTimer <= 0.f)
	{
		LowPassTimer = FMath::FRandRange(25.f, 50.f);
		const int32 i = FMath::RandRange(0, Fighters.Num() - 1);
		if (!Fighters[i].bFalling && Fighters[i].Respawn <= 0.f)
		{
			Fighters[i].bLow = true;
		}
	}
}

void AEyeSkyWar::UpdateFlak(float Dt, const FVector& PlayerPos)
{
	FlakTimer -= Dt;
	if (FlakTimer > 0.f)
	{
		return;
	}
	FlakTimer = FMath::FRandRange(0.25f, 1.2f);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const FVector Dir = FRotator(FMath::FRandRange(15.f, 70.f), FMath::FRandRange(0.f, 360.f), 0.f).Vector();
	const FVector At = PlayerPos + Dir * FMath::FRandRange(60000.f, 180000.f);
	if (FX)
	{
		FEyeParticle P;
		P.Pos = At;
		P.Size = FVector(1400.f);
		P.Life = 0.18f;
		P.Gravity = 0.f;
		P.Color = FLinearColor(1.f, 0.75f, 0.35f);
		P.Emissive = 80.f;
		P.Flags = EyeFX::Grow | EyeFX::Fade;
		FX->Spawn(P, true);
		FX->Smoke(At, 1, 2600.f, FLinearColor(0.03f, 0.03f, 0.03f), 10.f, 0.f);
	}
	if (S) { S->PlayFar(TEXT("flak"), At, 0.7f, FMath::FRandRange(0.8f, 1.2f)); }
}

void AEyeSkyWar::CallArtillery(const FVector& Near, float MinDist, float MaxDist, float Delay)
{
	FEyeShell Sh;
	const float A = FMath::FRandRange(0.f, 2.f * PI);
	const float D = FMath::FRandRange(MinDist, MaxDist);
	Sh.Target = Near + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.f);
	Sh.Time = Delay;
	Sh.bWhistled = false;
	Shells.Add(Sh);
}

void AEyeSkyWar::UpdateShells(float Dt, const FVector& PlayerPos)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	if (bArtillery)
	{
		ArtilleryTimer -= Dt;
		// a casa e nei primi minuti l'artiglieria cade lontano (si sente, non ti cerca)
		const AEyeTerraDirector* Dir = AEyeTerraDirector::Get(this);
		if (Dir && (Dir->IsGrace() || Dir->IsSafeZone(PlayerPos, 4000.f))) { ArtilleryTimer = FMath::Max(ArtilleryTimer, 20.f); }
		if (ArtilleryTimer <= 0.f)
		{
			ArtilleryTimer = FMath::FRandRange(25.f, 55.f);
			const int32 N = FMath::RandRange(1, 4);
			const FVector Near = PlayerPos + FMath::VRand() * 3000.f;
			for (int32 i = 0; i < N; ++i)
			{
				CallArtillery(Near, 4000.f, 12000.f, 2.2f + i * FMath::FRandRange(0.4f, 1.2f));
			}
		}
	}
	for (int32 i = Shells.Num() - 1; i >= 0; --i)
	{
		FEyeShell& Sh = Shells[i];
		Sh.Time -= Dt;
		if (!Sh.bWhistled && Sh.Time < 1.6f)
		{
			Sh.bWhistled = true;
			if (S) { S->Play(TEXT("whistle"), Sh.Target + FVector(0, 0, 3000.f), 1.f, FMath::FRandRange(0.9f, 1.1f), 25000.f); }
		}
		if (Sh.Time > 0.f)
		{
			continue;
		}
		FVector P = Sh.Target;
		if (W && W->IsGeneratedAt(P))
		{
			P.Z = W->GroundZ(P);
			if (EyeNet::IsClient(this)) { W->DetonateFX(P, 420.f); } else { W->Detonate(P, 420.f, 260.f, nullptr); }
			if (FX)
			{
				FX->Fireball(P, 500.f);
				FX->Smoke(P + FVector(0, 0, 200.f), 10, 500.f, FLinearColor(0.05f, 0.045f, 0.04f), 10.f, 160.f);
			}
			if (S) { S->Play(TEXT("explosion_near"), P, 1.f, FMath::FRandRange(0.75f, 0.95f), 25000.f); }
			AEyeSurvivor::Shake(this, P, 1.f, 6000.f);
		}
		Shells.RemoveAtSwap(i);
	}
}

void AEyeSkyWar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* Player = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	const FVector PlayerPos = Player ? Player->GetActorLocation() : FVector(0, 0, 3000.f);
	// Il centro della battaglia segue il giocatore, pigro
	const FVector Want = PlayerPos + FVector(FMath::Sin(Time * 0.03f) * 40000.f, FMath::Cos(Time * 0.023f) * 40000.f, 85000.f);
	BattleCenter = BattleCenter.IsZero() ? Want : FMath::VInterpTo(BattleCenter, Want, Dt, 0.05f);
	UpdateFighters(Dt, BattleCenter, PlayerPos);
	UpdateFlak(Dt, PlayerPos);
	UpdateCapitals(Dt, BattleCenter, PlayerPos);
	if (Player && Player->IsReady())
	{
		UpdateShells(Dt, PlayerPos);
		UpdateLanders(Dt, PlayerPos);
	}
}

void AEyeSkyWar::ForceLander(const FVector& Ground, int32 Side)
{
	for (FEyeLander& L : Landers)
	{
		if (L.Side != Side || !L.Root) { continue; }
		L.Ground = Ground;
		L.Yaw = 30.f;
		L.State = 2;
		L.T = 0.f;
		L.Dropped = 8;   // niente soldati veri nel test
		L.Pos = Ground + FVector(0, 0, 4200.f);
		L.Root->SetVisibility(true, true);
		L.Root->SetWorldLocationAndRotation(L.Pos, FRotator(0.f, L.Yaw, 0.f));
		return;
	}
}
