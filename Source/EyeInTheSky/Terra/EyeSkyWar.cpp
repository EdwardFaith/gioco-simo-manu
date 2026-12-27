#include "Terra/EyeSkyWar.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSkyCraft.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeVehicle.h"
#include "Net/EyeNet.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "GameFramework/PlayerState.h"
#include "Terra/EyeTerraEnemy.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeSpacePirates.h"
#include "InputCoreTypes.h"
#include "Terra/EyeTerraBase.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	const int32 NumFighters = 18;   // (Manu) sei per fazione
	const FLinearColor RedHull(0.22f, 0.03f, 0.02f);
	const FLinearColor BoneHull(0.55f, 0.52f, 0.45f);
	const FLinearColor FnordHull(0.05f, 0.12f, 0.05f);
	FLinearColor HullOf(int32 S) { return S == 0 ? RedHull : (S == 1 ? BoneHull : FnordHull); }
	FLinearColor ShotOf(int32 S) { return S == 0 ? FLinearColor(1.f, 0.35f, 0.15f) : (S == 1 ? FLinearColor(0.75f, 0.92f, 1.f) : FLinearColor(0.4f, 1.f, 0.3f)); }

	/** (Claude di Manu) un caccia finito dentro una nave pirata: lo scafo prende il colpo. */
	bool HitsPirate(const UObject* Ctx, const FVector& P)
	{
		for (TActorIterator<AEyeSpacePirateShip> It(Ctx->GetWorld()); It; ++It)
		{
			FVector C = P;
			if (It->IsCapital() || It->IsSinking() || !It->PushHullBox(C, 250.f)) { continue; }
			It->TakeHit(C, 120.f, 220.f, nullptr);
			return true;
		}
		return false;
	}

	AEyeSpacePirateShip* CapitalInside(const UObject* Ctx, int32 Cap);   // (Claude di Simo) piu' sotto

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
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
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
	// (Claude di Simo) LA FORMA PER I COLPI: segue i modelli di Blender (Terra/EyeSkyCraft), che si vedono al suo posto
	const FLinearColor C = HullOf(Side);
	const FLinearColor Glow = ShotOf(Side);
	auto Ball = [&](const FVector& L, const FVector& S, const FRotator& Rt = FRotator::ZeroRotator) { Box(R, L, S, C, 0.f, Rt, TEXT("Sphere")); };
	if (Side == 1)
	{
		Ball(FVector(300, 0, 0), FVector(4000, 900, 700));
		for (int32 s = -1; s <= 1; s += 2)
		{
			Ball(FVector(-300, s * 460.f, 0), FVector(2200, 420, 420));
			Box(R, FVector(-900, s * 1500.f, 300), FVector(1300, 2100, 260), C, 0.f, FRotator(0, s * 14.f, s * -8.f));     // l'ala di luce
			Box(R, FVector(-1360, s * 460.f, 500), FVector(420, 90, 800), C, 0.f, FRotator(0, 0, s * 33.f));
			Box(R, FVector(-1320, s * 420.f, -480), FVector(380, 90, 720), C, 0.f, FRotator(0, 0, s * -30.f));
		}
		for (int32 k = 0; k < 20; ++k)                                                                                     // i due anelli
		{
			const float A = 2.f * PI * k / 20.f;
			Box(R, FVector(-80, FMath::Cos(A) * 1180.f, FMath::Sin(A) * 1180.f), FVector(220, 400, 160), Glow, 1.f, FRotator(0, 0, 90.f - FMath::RadiansToDegrees(A)));
			Box(R, FVector(-280, FMath::Cos(A) * 900.f, FMath::Sin(A) * 900.f), FVector(180, 310, 130), Glow, 1.f, FRotator(0, 0, 90.f - FMath::RadiansToDegrees(A)));
		}
	}
	else
	{
		Ball(FVector(Side ? -300 : -80, 0, Side ? 130 : 50), FVector(Side ? 3500 : 4000, 1050, 1080));
		for (int32 s = -1; s <= 1; s += 2)
		{
			Cyl(R, FVector(-760, s * 840.f, -80), 1200.f, 540.f, C);                                                       // il motore
			if (Side)
			{
				Ball(FVector(1080, s * 320.f, 110), FVector(720, 560, 740));                                               // gli occhi
				Box(R, FVector(-560, s * 1600.f, 850), FVector(1300, 2400, 160), C, 0.f, FRotator(0, s * 20.f, s * -18.f));     // l'ala di libellula
				Box(R, FVector(-950, s * 1500.f, -220), FVector(560, 1100, 220), C, 0.f, FRotator(0, s * 18.f, s * 6.f));
			}
			else
			{
				Box(R, FVector(-560, s * 1450.f, 60), FVector(900, 2300, 170), C, 0.f, FRotator(0, s * 26.f, s * (Variant ? 2.f : 0.f)));   // l'ala a freccia
			}
		}
		if (!Side) { Box(R, FVector(-1400, 0, 960), FVector(560, 110, 800), C, 0.f, FRotator(24, 0, 0)); Ball(FVector(1600, 0, 0), FVector(620, 640, 640)); }
	}
	return R;
}

USceneComponent* AEyeSkyWar::MakeCapital(FEyeCapital& Cap)
{
	// (Claude di Simo) GLI INCROCIATORI DA ZERO (nota 142 di Manu): tre basi volanti, una per fazione, che fanno la stessa cosa
	// (bordate, hangar che lanciano i caccia, interno a piani da esplorare, la poltrona per guidarle, il reattore); lo SCAFO e'
	// fatto qui di forme che diventano cubetti (si bucano, ci si entra), sopra ci vanno i PEZZI fatti in Blender
	// (Terra/EyeCruiserParts: torrette, motori, ponte, ali, anelli, occhio, costole, uova; cingoli e zampe per il carro armato).
	//  0 SEGUACI DELL'OCCHIO (rif. 14, 05): fusoliera rossa tondeggiante, l'OCCHIO enorme a prua, ali a freccia, hangar ai fianchi;
	//  1 FEDELI (rif. 13, 04): marmo bianco e oro, lungo e affilato, due ANELLI attorno, le ali di luce, la luce nella pancia;
	//  2 FNORD (rif. 06, 08, 12): un RAGNO di chitina (cefalotorace e addome), costole d'ossa, otto zampe, le uova sotto.
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	Cap.Guns.Reset();
	Cap.Hangars.Reset();
	// (le luci dello scafo stanno basse: sopra 3 i cubetti sparivano in una lastra bianca)
	const FRotator Z = FRotator::ZeroRotator;
	// LA BOCCA DI UN HANGAR: un pannello scuro con le strisce di luce in fila (prima era una lastra accesa tutta uguale, senza cubetti)
	auto Mouth = [&](const FVector& At, const FVector& Size, const FLinearColor& Panel, const FLinearColor& Lamp, int32 Along, int32 Num)
	{
		Box(R, At, Size, Panel);
		for (int32 i = 0; i < Num; ++i)
		{
			FVector P = At, Bar = Size;
			P[Along] += ((i + 0.5f) / Num - 0.5f) * Size[Along];
			Bar[Along] = Size[Along] / Num * 0.36f;
			for (int32 a = 0; a < 3; ++a) { if (a != Along && Size[a] > 1000.f) { Bar[a] = Size[a] * 0.84f; } }
			Box(R, P, Bar, Lamp, 1.5f);
		}
	};
	if (Cap.Side == 0)
	{
		const FLinearColor C(0.13f, 0.025f, 0.02f), Dark(0.05f, 0.012f, 0.01f), Iron(0.06f, 0.055f, 0.06f), Glow(1.f, 0.3f, 0.08f);
		Box(R, FVector(0, 0, 0), FVector(50000, 14000, 11000), C, 0.f, Z, TEXT("Sphere"));                    // la fusoliera
		Box(R, FVector(-15000, 0, 0), FVector(24000, 12000, 9000), Dark, 0.f, Z, TEXT("Sphere"));             // la poppa
		Box(R, FVector(21000, 0, 0), FVector(11500, 11500, 5000), Iron, 0.f, FRotator(90, 0, 0), TEXT("Cylinder"));   // l'orbita dell'occhio
		Box(R, FVector(-4000, 0, 5200), FVector(30000, 3000, 2000), Dark);                                     // la cresta
		Box(R, FVector(-2000, 0, -5000), FVector(36000, 4000, 2400), Dark);                                    // la chiglia
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(-2000, s * 7600.f, -1500), FVector(26000, 4400, 4400), C * 1.15f);                 // gli HANGAR ai fianchi
			Mouth(FVector(11200, s * 7600.f, -1500), FVector(400, 3400, 2600), Iron, FLinearColor(1.f, 0.2f, 0.04f), 1, 5);
			Cap.Hangars.Add(FVector(13000, s * 7600.f, -1500));
			Box(R, FVector(-2000, s * 9850.f, -1500), FVector(24000, 60, 300), Glow, 2.2f);
			for (int32 i = 0; i < 6; ++i) { Box(R, FVector(-14000 + i * 5000.f, s * 6950.f, 800), FVector(2400, 60, 200), Glow, 2.f); }   // gli oblo'
		}
		Cap.Guns.Add(FVector(25000, 0, 0));
		Cap.HangarDir = FVector(1.f, 0.f, -0.05f);
	}
	else if (Cap.Side == 1)
	{
		// (colori veri: per i Fedeli non si schiarisce, se no l'oro diventa bianco come il marmo)
		const FLinearColor Marble(0.62f, 0.6f, 0.56f), Gold(0.85f, 0.52f, 0.1f), Light(1.f, 0.9f, 0.55f), Sky(0.45f, 0.8f, 1.f);
		Box(R, FVector(0, 0, 0), FVector(52000, 11000, 8000), Marble, 0.f, Z, TEXT("Sphere"), 0.3f);
		Box(R, FVector(27000, 0, 0), FVector(5000, 5000, 9000), Marble, 0.f, FRotator(-90, 0, 0), TEXT("Cone"), 0.3f);   // la prua affilata
		Box(R, FVector(-19000, 0, 500), FVector(16000, 9000, 6500), Marble * 0.9f, 0.f, Z, TEXT("Sphere"), 0.3f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(0, s * 5300.f, 0), FVector(38000, 300, 500), Gold, 0.6f, Z, TEXT("Cube"), 0.9f);
			for (int32 i = 0; i < 5; ++i) { Box(R, FVector(-12000 + i * 6000.f, s * 5150.f, 1300), FVector(2000, 60, 300), Sky, 2.2f); }
		}
		Box(R, FVector(0, 0, 3900), FVector(30000, 1200, 300), Gold, 0.6f, Z, TEXT("Cube"), 0.9f);
		Mouth(FVector(4000, 0, -3900), FVector(8000, 3600, 400), Marble * 0.35f, FLinearColor(1.f, 0.7f, 0.25f), 0, 8);   // L'HANGAR: la luce nella pancia
		Cap.Hangars.Add(FVector(5000, 0, -5500));
		Cap.Guns.Add(FVector(29000, 0, 0));
		Cap.HangarDir = FVector(0.8f, 0.f, -0.6f);
	}
	else
	{
		const FLinearColor Skin(0.035f, 0.085f, 0.05f), Dark(0.02f, 0.05f, 0.028f), Glow(0.35f, 1.f, 0.25f);
		Box(R, FVector(12000, 0, 0), FVector(24000, 15000, 9000), Skin, 0.f, Z, TEXT("Sphere"), 0.2f);        // il cefalotorace
		Box(R, FVector(-13000, 0, 1000), FVector(30000, 22000, 16000), Dark, 0.f, Z, TEXT("Sphere"), 0.2f);   // l'addome
		Box(R, FVector(1000, 0, 300), FVector(6000, 8000, 6000), Skin, 0.f, Z, TEXT("Sphere"), 0.2f);         // la vita
		for (int32 k = 0; k < 6; ++k)
		{
			for (int32 s = -1; s <= 1; s += 2) { Box(R, FVector(-22000 + k * 3800.f, s * (7000.f - FMath::Abs(k - 2.5f) * 600.f), 4500), FVector(900, 900, 900), Glow, 3.f, Z, TEXT("Sphere")); }
		}
		Box(R, FVector(-13000, 0, 8900), FVector(20000, 800, 300), Glow, 2.2f);
		Mouth(FVector(-12000, 0, -6900), FVector(7000, 4000, 400), Dark, FLinearColor(0.12f, 1.f, 0.07f), 0, 7);   // LA BOCCA DELL'HANGAR sotto
		Cap.Hangars.Add(FVector(-12000, 0, -8800));
		Cap.Guns.Add(FVector(25000, 0, 0));
		Cap.HangarDir = FVector(0.6f, 0.f, -0.8f);
	}
	return R;
}

USceneComponent* AEyeSkyWar::MakeLander(FEyeLander& Ld)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	// (Claude di Simo) LA FORMA PER I COLPI: 110 m di scafo coi quattro reattori, come i modelli (Terra/EyeSkyCraft)
	const FLinearColor C = HullOf(Ld.Side);
	const FLinearColor Glow = ShotOf(Ld.Side);
	Box(R, FVector(-200, 0, 0), FVector(11000, 4500, 2700), C, 0.f, FRotator::ZeroRotator, Ld.Side ? TEXT("Sphere") : TEXT("Cube"));
	Box(R, FVector(-300, 0, 0), FVector(8000, 4000, 2300), C);
	Box(R, FVector(5400, 0, 0), FVector(2600, 2500, 1900), C, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Box(R, FVector(0, 0, -1450), FVector(5900, 2900, 300), C);                                                                    // la stiva
	if (Ld.Side != 2) { Box(R, FVector(Ld.Side ? -1500 : -2600, 0, 1800), FVector(Ld.Side ? 5600 : 2800, 1750, 1400), C); }      // il ponte, la navata
	for (int32 s = -1; s <= 1; s += 2)
	{
		for (int32 k = -1; k <= 1; k += 2)
		{
			const FVector P(k * 3600.f, s * 3900.f, 0.f);
			Box(R, P + FVector(0, -s * 900.f, 100.f), FVector(1000, 1600, 560), C);
			Box(R, P, FVector(1650, 1650, 2700), C, 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		}
		if (Ld.Side == 1) { Box(R, FVector(-1300, s * 4000.f, 1500), FVector(1500, 4200, 260), C, 0.f, FRotator(0, s * 12.f, s * -9.f)); }   // l'ala di luce
	}
	if (UEyeBlockMesh* BM = EyeBlocks::Blockify(R, 200.f, false)) { BM->Brighten(2.6f, 0.16f, 0.15f); }   // (Edward) TUTTO A BLOCCHI (il fascio di luce qui sotto resta luce)
	if (EyeSkyCraft::Lander(this, R, Ld.Side, Ld.Craft)) { EyeSkyCraft::HideBlocks(EyeBlocks::MeshOf(R)); }
	// il fascio di luce della stiva: si accende quando sbarcano
	Ld.Beam = NewObject<USceneComponent>(this);
	Ld.Beam->SetupAttachment(R);
	Ld.Beam->RegisterComponent();
	Box(Ld.Beam, FVector(0, 0, -0.5f * 100.f), FVector(2400, 2400, 100), Glow, 3.f, FRotator::ZeroRotator, TEXT("Cylinder"), 0.f)->SetCastShadow(false);
	Ld.Beam->SetVisibility(false, true);
	R->SetVisibility(false, true);
	return R;
}

AEyeSkyWar* AEyeSkyWar::Get(const UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	static TWeakObjectPtr<AEyeSkyWar> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World) { return Cached.Get(); }
	for (TActorIterator<AEyeSkyWar> It(World); It; ++It) { Cached = *It; return *It; }
	return nullptr;
}

bool AEyeSkyWar::RayHit(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit) const
{
	float Best = MaxDist;
	bool bAny = false;
	auto Try = [&](const USceneComponent* Root, float Radius)
	{
		const UEyeBlockMesh* M = EyeBlocks::MeshOf(Root);
		if (!M || !Root->IsVisible()) { return; }
		// prima la sfera attorno (poco costosa), poi i cubetti veri
		if (FMath::PointDistToLine(Root->GetComponentLocation(), Dir, Start) > Radius) { return; }
		float D = 0.f;
		if (M->Ray(Start, Dir, Best, D) && D < Best) { Best = D; bAny = true; }
	};
	for (const FEyeFighter& F : Fighters) { if (F.Respawn <= 0.f && F.Root) { Try(F.Root, 3000.f); } }
	for (const FEyeCapital& C : Capitals) { if (C.Root) { Try(C.Root, 40000.f); } }
	for (const FEyeCapital& C : Capitals) { if (C.Root && EyeCruiser::Ray(C.Parts, Start, Dir, Best)) { bAny = true; } }   // (Claude di Simo) anche i pezzi
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		// (Claude di Manu) e il ponte del relitto
		if (!Capitals[i].bSinking) { continue; }
		if (const AEyeSpacePirateShip* D = AEyeSpacePirateShip::WreckOf(this, i)) { bAny |= D->RayWreck(Start, Dir, Best); }
	}
	for (const FEyeLander& L : Landers) { if (L.State != 0 && L.Root) { Try(L.Root, 9000.f); } }
	for (const FSkyWreck& Wr : Wrecks) { if (Wr.Root && Wr.Dead <= 0.f) { Try(Wr.Root, 3000.f); } }   // (Claude di Manu) anche quelli caduti
	for (const FEyeCapital& C : Capitals)
	{
		// (Claude di Simo) le capsule in volo si abbattono
		float R = 0.f;
		const FVector P = PodCenter(C, R);
		if (R <= 0.f) { continue; }
		const float Along = FVector::DotProduct(P - Start, Dir);
		if (Along > 0.f && Along - R < Best && FMath::PointDistToLine(P, Dir, Start) < R) { Best = FMath::Max(0.f, Along - R); bAny = true; }
	}
	if (bAny) { OutHit = Start + Dir * Best; }
	return bAny;
}

FVector AEyeSkyWar::PodCenter(const FEyeCapital& C, float& OutR) const
{
	OutR = 0.f;
	if (!C.Capsule || !C.Pods[0] || !C.Capsule->IsVisible()) { return FVector::ZeroVector; }
	const bool bBox = C.Pods[1]->IsVisible();
	OutR = bBox ? 330.f : 130.f;
	return C.Capsule->GetComponentLocation() + FVector(0.f, 0.f, bBox ? 190.f : 140.f);
}

void AEyeSkyWar::UpdateCraft(float Dt, const FVector& PlayerPos)
{
	// ali, anelli, pezzi che cadono: da lontano non si vede, si aggiorna solo se qualcosa sta cadendo
	auto Go = [&](EyeRobot::FSet& S, const FVector& P, bool bShown)
	{
		bool bFall = false;
		for (const EyeRobot::FPart& Q : S.Parts) { bFall |= Q.bFalling; }
		if (bFall || (bShown && FVector::DistSquared(P, PlayerPos) < FMath::Square(90000.f))) { EyeRobot::Tick(S, Dt, this); }
	};
	for (FEyeFighter& F : Fighters) { Go(F.Craft, F.Pos, F.Respawn <= 0.f); }
	for (FEyeLander& L : Landers) { Go(L.Craft, L.Pos, L.State != 0); }
}

namespace
{
	/** Il colpo su un caccia o una nave da sbarco, uguale per chi ospita e per gli altri. Radius negativo: un proiettile
	 *  con quel danno (consuma un cubetto solo); positivo: un'esplosione. Ritorna quanti pezzi si sono staccati. */
	int32 CraftHit(uint8 Kind, EyeRobot::FSet& Craft, UEyeBlockMesh* M, const FVector& At, float Radius, const FVector& Carrier)
	{
		if (Radius < 0.f)
		{
			FVector Cell;
			if (M) { M->HitCell(At, -Radius, M->CellTough(), true, Cell); }
			return EyeSkyCraft::Hit(Craft, M, At, Kind == 2 ? 300.f : 120.f, Carrier, -Radius / 110.f * (Kind == 2 ? 0.3f : 1.f));
		}
		if (M) { M->Blast(At, Radius, true); }
		return EyeSkyCraft::Hit(Craft, M, At, Radius, Carrier);
	}
}

void AEyeSkyWar::TakeShot(const FVector& At, bool bBig, float Power)
{
	// (Claude di Manu) prima ogni pallino toglieva una sfera di 7 m di scafo: "si rompono come burro". Ora il proiettile
	// consuma il cubo che colpisce, secondo il danno dell'arma; l'esplosione toglie i cubi del suo raggio vero.
	Power = bBig ? FMath::Clamp(Power > 0.f ? Power : 700.f, 100.f, 2200.f) : FMath::Clamp(Power > 0.f ? Power : 40.f, 1.f, 1500.f);
	const float Pistol = Power / 110.f;   // quanti colpi di pistola vale (solo per i proiettili)
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	if (FX) { FX->Sparks(At, FVector::DownVector, bBig ? 30 : 12, FLinearColor(1.f, 0.6f, 0.2f), 2500.f); }
	if (bNetCopy)
	{
		// (Claude di Simo) in rete il cielo e' di chi ospita: il colpo va a lui, il buco torna a tutti
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_SkyShot(At, bBig, Power); }
		return;
	}
	for (FEyeCapital& C : Capitals)
	{
		// (Claude di Simo) la capsula colpita scoppia col suo carico: quel soldato (o quel mezzo) non arriva
		float R = 0.f;
		const FVector P = PodCenter(C, R);
		if (R <= 0.f || FVector::Dist(P, At) > R + (bBig ? 300.f : 60.f)) { continue; }
		C.PodHP -= (bBig ? 6.f : Pistol) * (R > 200.f ? 0.25f : 1.f);
		if (C.PodHP > 0.f) { return; }
		if (FX) { FX->Fireball(P, R * 3.f); FX->Debris(P, HullOf(C.Side), 16, FVector(0.f, 0.f, -800.f), 1400.f, 18.f); FX->Smoke(P, 5, R * 2.f, FLinearColor(0.05f, 0.045f, 0.04f), 5.f, 120.f); }
		if (S) { S->Play(TEXT("explosion_near"), P, 1.f, 1.f, 25000.f); }
		ShowCapsule(C, false, FVector::ZeroVector);
		++C.Sent;
		C.bSortie = C.Sent < 6;
		C.DropDuration = 0.f;
		C.DropWait = 0.85f;
		if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(TEXT("CAPSULA ABBATTUTA!"), 2.f, true); }
		return;
	}
	auto Near = [&At](const USceneComponent* Root, float R) { return Root && FVector::DistSquared(Root->GetComponentLocation(), At) < R * R; };
	for (FEyeFighter& F : Fighters)
	{
		UEyeBlockMesh* M = EyeBlocks::MeshOf(F.Root);
		if (F.Respawn > 0.f || !M || !Near(F.Root, 3200.f)) { continue; }
		const float Code = bBig ? 600.f : -Power;   // negativo: un proiettile con quel danno
		CraftHit(0, F.Craft, M, At, Code, F.Dir * F.Speed * 0.6f);
		SendHit(0, (int32)(&F - Fighters.GetData()), F.Root, At, Code);
		F.HP -= bBig ? 3.f : Pistol;
		if (!F.bFalling && (F.HP <= 0.f || M->Intact() < 0.55f))
		{
			// abbattuto: precipita fumando (poi Crash, come quelli presi dagli altri caccia)
			F.bFalling = true;
			F.FallVel = F.Dir * F.Speed * 0.6f;
			F.SmokeTimer = 0.f;
			if (FX) { FX->Fireball(F.Pos, 900.f); }
			if (S) { S->PlayFar(TEXT("explosion_far"), F.Pos, 1.f, 1.1f); }
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(TEXT("CACCIA ABBATTUTO!"), 2.f, true); }
		}
		return;
	}
	// (Claude di Manu) il caccia caduto: si buca, perde le ali, alla fine scoppia
	for (FSkyWreck& Wr : Wrecks)
	{
		UEyeBlockMesh* M = EyeBlocks::MeshOf(Wr.Root);
		if (Wr.Dead > 0.f || !M || !Near(Wr.Root, 3200.f)) { continue; }
		FVector Touch = At;
		if (!EyeSolid::PushFromBlocks(M, Touch, bBig ? 400.f : 90.f)) { continue; }
		const float Code = bBig ? FMath::Min(Power, 700.f) : -Power;
		CraftHit(0, Wr.Craft, M, At, Code, FVector::ZeroVector);
		SendHit(3, Wr.Src, Wr.Root, At, Code);
		Wr.HP -= bBig ? 7.f * Power / 700.f : Pistol;
		if (Wr.HP <= 0.f || M->Intact() < 0.4f)
		{
			SendHit(3, Wr.Src, Wr.Root, Wr.At, 3000.f);
			BlowWreck(Wr, true);
		}
		return;
	}
	// (Claude di Manu) l'incrociatore colpito: quello il cui scafo e' davvero li' (prima bastava passare a 450 m dal centro)
	{
		const int32 Ci = FindCapitalNear(At, 6000.f);
		if (Ci >= 0)
		{
			if (bBig) { HurtCapital(Ci, At, Power, FMath::Clamp(1.5f * Power / 700.f, 0.4f, 3.f)); }
			else { ShootCapital(Ci, At, Power); }
			return;
		}
	}
	// (Claude di Manu) e quello che cade o e' caduto: resta di ferro, si smonta pezzo per pezzo
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		if (!C.bSinking || !C.Root || !C.Hull.ExpandBy(3500.f).IsInside(C.Root->GetComponentTransform().InverseTransformPositionNoScale(At))) { continue; }
		EyeCruiser::Hit(C.Parts, C.Root, At, bBig ? Power : 20.f, bBig ? 1.f : Power / 1100.f);
		UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
		const float Hole = bBig ? Power * 0.6f : 0.f;
		if (AEyeSpacePirateShip* D = AEyeSpacePirateShip::WreckOf(this, i)) { D->HitWreck(At, Hole); }
		FVector Cell = At;
		if (bBig) { if (M) { M->Blast(At, Hole, true); } SendHit(1, i, C.Root, At, Hole); }
		else if (M && M->HitCell(At, Power, M->CellTough(), true, Cell) == 1) { SendHit(1, i, C.Root, Cell, M->PieceSize() * 0.4f); }
		return;
	}
	for (FEyeLander& L : Landers)
	{
		UEyeBlockMesh* M = EyeBlocks::MeshOf(L.Root);
		if (L.State == 0 || !M || !Near(L.Root, 9500.f)) { continue; }
		const float Code = bBig ? 900.f : -Power;
		L.HP -= bBig ? 1.f : Pistol * 0.1f;
		L.HP -= CraftHit(2, L.Craft, M, At, Code, FVector::ZeroVector);   // un reattore perso pesa
		SendHit(2, (int32)(&L - Landers.GetData()), L.Root, At, Code);
		if (L.HP <= 0.f || M->Intact() < 0.7f)
		{
			// la nave da sbarco salta: i pezzi volano, poi torna in orbita (nascosta) intera per la prossima volta
			M->Blast(L.Pos, 3000.f, true);
			SendHit(2, (int32)(&L - Landers.GetData()), L.Root, L.Pos, 3000.f);
			EyeRobot::BreakAll(L.Craft, true);   // (Claude di Simo) scafo e reattori cadono a pezzi
			if (FX) { FX->Fireball(L.Pos, 5000.f); FX->Smoke(L.Pos, 12, 6000.f, FLinearColor(0.05f, 0.04f, 0.035f), 16.f, 300.f); }
			if (S) { S->Play(TEXT("explosion_near"), L.Pos, 1.f, 0.5f, 80000.f); }
			AEyeSurvivor::Shake(this, L.Pos, 1.f, 30000.f);
			L.State = 0;
			L.HP = 10.f;
			L.Root->SetVisibility(false, true);
			M->Restore();
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(TEXT("NAVE DA SBARCO DISTRUTTA!"), 3.f, true); }
		}
		return;
	}
}

// (Claude di Manu) -EyePompaTest: il fucile a pompa contro ogni incrociatore, coi colpi veri (rosa di 9 pallini da 36):
// quanti cubi si staccano a ogni fucilata, poi un razzo. Prima UNA fucilata toglieva una voragine.
void AEyeSkyWar::PumpTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static int32 Step = 0;
	T += Dt;
	if (T < 10.f || !Me) { return; }
	const int32 i = Step / 4, Sub = Step % 4;
	if (i >= Capitals.Num()) { UE_LOG(LogTemp, Display, TEXT("EyePompaTest: fine")); FPlatformMisc::RequestExit(false); T = -1e9f; return; }
	FEyeCapital& C = Capitals[i];
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || !C.Root) { Step += 4; return; }
	static FVector WallL;   // la parete, nello spazio della nave (che intanto si muove)
	const FTransform& Rx = C.Root->GetComponentTransform();
	FVector Wall = Rx.TransformPosition(WallL), From = Wall;
	static TWeakObjectPtr<ACameraActor> TestCam;
	static int32 N0 = 0;
	const FVector Side = C.Root->GetComponentTransform().GetUnitAxis(EAxis::Y);
	auto Look = [&](float Far)
	{
		if (!TestCam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; TestCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); if (UCameraComponent* Cc = TestCam->GetCameraComponent()) { Cc->bConstrainAspectRatio = false; } }
		const FVector At = Wall + Side * Far + FVector(0.f, 0.f, Far * 0.25f);
		TestCam->SetActorLocationAndRotation(At, (Wall - At).Rotation());
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->GetViewTarget() != TestCam.Get()) { PC->SetViewTarget(TestCam.Get()); }
	};
	auto Pieces = [](const UEyeBlockMesh* B) { int32 N = B->StartCells * 64; for (const TPair<FIntVector, uint64>& It : B->OriginalLeft) { N -= 64 - FMath::CountBits(It.Value); } for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : B->Cells) { const uint64* L = B->Left.Find(It.Key); N -= L ? FMath::CountBits(*L) : 64; } return N; };
	auto Pump = [&]()
	{
		const FVector Dir = (Wall - From).GetSafeNormal();
		for (int32 p = 0; p < 9; ++p)
		{
			FVector H;
			if (RayHit(From, FMath::VRandCone(Dir, FMath::DegreesToRadians(4.5f)), 150000.f, H)) { TakeShot(H, false, 36.f); }
		}
	};
	if (Sub == 0)
	{
		// la parete: da 40 m, di fianco
		float D = 0.f;
		From = C.Root->GetComponentLocation() + Side * 60000.f;
		if (!M->Ray(From, -Side, 120000.f, D)) { UE_LOG(LogTemp, Display, TEXT("EyePompaTest: %s, parete non trovata"), CapitalName(C.Side)); Step += 4; return; }
		Wall = From - Side * D;
		WallL = Rx.InverseTransformPosition(Wall);
		From = Wall + Side * 4000.f;
		const int32 Before = Pieces(M);   // quelli gia' persi nella battaglia in cielo
		N0 = M->NumCells();
		const float HP0 = C.HP;
		FString S;
		for (int32 k = 0; k < 10; ++k) { const int32 A = M->NumCells(); Pump(); S += FString::Printf(TEXT(" %d"), Pieces(M) - Before); (void)A; }
		UE_LOG(LogTemp, Display, TEXT("EyePompaTest: %s, scafo %d cubetti da %.1f m; pezzi staccati in tutto dopo ogni fucilata (prima di sparare ne mancavano gia' %d):%s; vita %.2f -> %.2f"), CapitalName(C.Side), N0, M->PieceSize() / 100.f, Before, *S, HP0, C.HP);
		++Step; T = 8.f;
		Look(7000.f);
	}
	else if (Sub == 1) { Look(7000.f); if (T > 11.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyePompa_%d_fucile"), i), true, false); ++Step; T = 9.5f; } }
	else if (Sub == 2)
	{
		Look(7000.f);
		const int32 A = Pieces(M);
		TakeShot(Wall, true, 520.f);
		UE_LOG(LogTemp, Display, TEXT("EyePompaTest: %s, un razzo stacca %d pezzi, vita %.2f"), CapitalName(C.Side), Pieces(M) - A, C.HP);
		++Step; T = 8.f;
	}
	else { Look(7000.f); if (T > 11.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyePompa_%d_razzo"), i), true, false); ++Step; T = 9.5f; } }
}

int32 AEyeSkyWar::DebugShoot(int32 Kind, int32 Shots)
{
	int32 Hits = 0;
	for (int32 k = 0; k < Shots; ++k)
	{
		const USceneComponent* T = nullptr;
		if (Kind == 0) { for (const FEyeFighter& F : Fighters) { if (F.Respawn <= 0.f && !F.bFalling) { T = F.Root; break; } } }
		else if (Kind == 1 && Capitals.Num()) { T = Capitals[0].Root; }
		if (!T) { break; }
		// si spara da 300 m sotto, verso un punto a caso dello scafo
		const FVector Aim = T->GetComponentLocation() + FMath::VRand() * (Kind == 0 ? 300.f : 6000.f);
		const FVector From = Aim + FVector(2000.f, 1000.f, -30000.f);
		FVector Hit;
		if (RayHit(From, (Aim - From).GetSafeNormal(), 200000.f, Hit)) { TakeShot(Hit, Kind == 1); ++Hits; }
	}
	return Hits;
}

void AEyeSkyWar::NewCraft(FEyeFighter& F, int32 Idx)
{
	// uno gia' fatto (tolto da un relitto vecchio)?
	for (int32 k = 0; k < Spares.Num(); ++k)
	{
		if (Spares[k].Side != F.Side) { continue; }
		F.Root = Spares[k].Root;
		F.Craft = MoveTemp(Spares[k].Craft);
		Spares.RemoveAtSwap(k);
		return;
	}
	F.Root = MakeFighter(F.Side, (Idx / 3) % 2);
	if (UEyeBlockMesh* BM = EyeBlocks::Blockify(F.Root, 60.f, false)) { BM->Brighten(2.4f, 0.16f, 0.15f); }   // (Edward) TUTTO A BLOCCHI
	F.Craft = EyeRobot::FSet();
	if (EyeSkyCraft::Fighter(this, F.Root, F.Side, 4.f, F.Craft)) { EyeSkyCraft::HideBlocks(EyeBlocks::MeshOf(F.Root)); }   // (Claude di Simo) si vede il modello
}

void AEyeSkyWar::BeginPlay()
{
	Super::BeginPlay();
	Fighters.SetNum(NumFighters);
	for (int32 i = 0; i < NumFighters; ++i)
	{
		FEyeFighter& F = Fighters[i];
		F.Side = i % 3;
		NewCraft(F, i);
		SpawnFighterAt(F, FVector(0, 0, 90000.f));
		F.Pos += FMath::VRand() * 80000.f;
		F.Pos.Z = FMath::Max(F.Pos.Z, 50000.f);
	}
	// (Manu) i tre incrociatori, uno per fazione, alti sopra la battaglia, a triangolo
	static const FVector Offs[3] = { FVector(-40000.f, -90000.f, 60000.f), FVector(30000.f, 90000.f, 70000.f), FVector(110000.f, -10000.f, 95000.f) };
	static const float Yaws[3] = { 20.f, 200.f, 110.f };
	for (int32 s = 0; s < 3; ++s)
	{
		FEyeCapital& C = Capitals.AddDefaulted_GetRef();
		C.Side = s;
		C.Offset = Offs[s];
		C.Yaw = Yaws[s];
		C.FireTimer = FMath::FRandRange(1.f, 3.f);
		C.Root = MakeCapital(C);
		const float Res = s == 2 ? 500.f : 400.f;
		if (UEyeBlockMesh* BM = EyeBlocks::Blockify(C.Root, Res, false))
		{
			if (s == 1) { BM->Brighten(1.f, 0.1f, 0.03f); } else { BM->Brighten(2.6f, 0.16f, 0.15f); }
			// l'ingombro vero dello scafo (per abbordarlo e per le prove)
			FBox B(ForceInit);
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : BM->Cells) { B += FVector(It.Key) * BM->Res; }
			if (B.IsValid) { C.Hull = B.ExpandBy(BM->Res); }
			UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, %d cubetti, lungo %.0f m"), CapitalName(s), BM->NumCells(), C.Hull.GetSize().X / 100.f);
			EyeCruiser::Build(this, C.Root, s, C.Parts);   // (Claude di Simo) prima i pezzi di Blender: i portoni li evitano
			SolidCapital(C);   // (Claude di Manu) pieno, col dorso spianato per il ponte (Terra/EyeCruiserHull.cpp)
		}
		// (Claude di Simo) i pezzi fatti in Blender sopra lo scafo (dopo i cubetti: loro non diventano cubetti)
		if (C.Parts.bModels) { C.Guns.Reset(); EyeCruiser::Guns(C.Parts, C.Guns); }
	}
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(), TEXT("EyeCruiserBake")))
	{
		TArray<UStaticMesh*> Ms;
		for (const FEyeCapital& C : Capitals) { for (const EyeCruiser::FPart& P : C.Parts.Parts) { if (P.C) { Ms.AddUnique(P.C->GetStaticMesh()); } } }
		EyeCruiser::Bake(Ms);
		FPlatformMisc::RequestExit(false);
	}
#endif
	// le navi da sbarco: una per flotta, in orbita finche' non tocca a loro
	for (int32 s = 0; s < 3; ++s)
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
		if (!C.bHeld && C.CallT <= 0.f) { C.Yaw += Dt * 0.6f * (C.Side == 1 ? -1.f : 1.f); }
		const FVector Drift(FMath::Sin(Time * 0.01f + i) * 15000.f, FMath::Cos(Time * 0.013f + i) * 15000.f, FMath::Sin(Time * 0.05f + i) * 1500.f);
		FVector Pos = FVector(Center.X, Center.Y, PlayerPos.Z) + C.Offset + Drift;
		FRotator Rot(FMath::Sin(Time * 0.07f + i) * 1.5f, C.Yaw, FMath::Sin(Time * 0.05f + i * 2.f) * 2.f);
		// (Manu) CHIAMATO DAL GENERALE (F12): arriva sopra la citta' in 20 s, resta, poi torna alla flotta
		if (C.CallT > 0.f && !C.bSinking)
		{
			C.CallT -= Dt;
			C.CallBlend = FMath::Min(1.f, C.CallBlend + Dt / 20.f);
		}
		else { C.CallBlend = FMath::Max(0.f, C.CallBlend - Dt / 20.f); }
		if (C.CallBlend > 0.f && CommandCap != i)
		{
			const float K = FMath::SmoothStep(0.f, 1.f, C.CallBlend);
			const FVector Over = C.CallPos + FVector(FMath::Sin(Time * 0.02f + i) * 6000.f, FMath::Cos(Time * 0.02f + i) * 6000.f, 0.f);
			Pos = FMath::Lerp(Pos, Over, K);
			// (Claude di Simo) ATTERRA E DIVENTA UN CARRO ARMATO IMMENSO: arrivato, scende in citta' (cingoli o zampe escono dallo
			// scafo), avanza piano schiacciando i palazzi; gli ultimi 30 s riparte e torna nave
			const float LandK = C.CallT > 0.f && C.Parts.Parts.Num() > 0 ? FMath::Clamp((105.f - C.CallT) / 15.f, 0.f, 1.f) * FMath::Clamp((C.CallT - 15.f) / 15.f, 0.f, 1.f) : 0.f;
			if (LandK > 0.f && !C.bSinking)
			{
				const FVector Crawl = C.CallPos + FRotator(0.f, Rot.Yaw, 0.f).Vector() * FMath::Clamp(105.f - C.CallT, 0.f, 90.f) * 250.f;
				const float L = FMath::SmoothStep(0.f, 1.f, LandK);
				Pos = FMath::Lerp(Pos, FVector(Crawl.X, Crawl.Y, CapGround(C, Crawl, Rot.Yaw) + C.Parts.GroundOff), L);
				Rot.Pitch *= 1.f - L;
				Rot.Roll *= 1.f - L;
				if (L > 0.99f && !bNetCopy) { CrushAhead(C, Pos, Rot, FVector::Dist2D(Pos, C.PartsLastPos), false); }
			}
			// sul server: le bordate sui nemici della citta' (bombardamenti veri sulle caserme e sulle truppe)
			C.CallFire -= Dt;
			if (C.CallT > 0.f && K > 0.95f && C.CallFire <= 0.f && !EyeNet::IsClient(this))
			{
				C.CallFire = 11.f;
				BombardBelow(C, C.CallPos);
			}
		}
		// (Claude di Simo) IN RETE: la guida chi e' entrato (arriva con Server_CapMove)
		if (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0)
		{
			if (C.bSinking) { RemoteCmd[i] = -1; }
			else { C.bHeld = true; C.HeldPos = RemoteXf[i].GetLocation(); C.HeldRot = RemoteXf[i].Rotator(); MoveCapital(i, C.HeldPos, C.HeldRot); continue; }
		}
		// (Claude di Simo) GUIDATA DA TE: la rotta la decidi tu (resta "ferma" nel senso che non deriva piu')
		if (CommandCap == i && !C.bSinking) { UpdateCommand(Dt, C, i, Pos, Rot); MoveCapital(i, Pos, Rot); continue; }
		if (CommandCap == i && C.bSinking) { LeaveCommand(); }
		// (Claude di Simo) RAGGIUNGIBILI: se ci voli vicino (navetta o nave-casa) la corazzata si ferma dov'e' e ti aspetta;
		// riparte solo quando sei lontano (4 km)
		{
			const float D = FVector::Dist(PlayerPos, C.bHeld ? C.HeldPos : Pos);
			const float DAll = FMath::Min(D, NearestPlayer(C.bHeld ? C.HeldPos : Pos));   // (Claude di Simo) in rete: anche per chi e' entrato
			// (Claude di Simo) in missione la sovrastruttura (Space/EyeTerraSpace) si toglie, se non c'e' nessuno sopra
			if (C.CallT > 0.f && C.bDeck && !C.bSinking && !bNetCopy && !AnyoneAboard(i)) { if (AEyeSpacePirateShip* Old = CapitalInside(this, i)) { Old->Destroy(); } ClearDeck(i); }
			const bool bMission = C.CallT > 0.f && !C.bSinking && !C.bDeck && !AnyoneAboard(i);   // (Claude di Simo) chiamato dal generale: va, atterra, non aspetta
			if (bMission) { C.bHeld = false; }
			else if (!C.bHeld && !C.bSinking && (((bPlayerFlying || D < 80000.f) && D < 200000.f) || DAll < 120000.f)) { C.bHeld = true; C.HeldPos = Pos; C.HeldRot = Rot; }   // (Claude di Manu) anche a piedi sopra
			else if (C.bHeld && !C.bSinking && DAll > 400000.f && !C.bDeck) { C.bHeld = false; }
			// (Claude di Manu) fermo per te: si raddrizza piano, prua lungo X (cosi' la sovrastruttura col ponte si posa dritta)
			if (C.bHeld && !C.bSinking && !C.bDeck)   // chi ci sta in piedi gira con lui (MoveCapital), piu' piano
			{
				const float Turn = AnyoneAboard(i) ? 14.f : 40.f;
				const float WantYaw = FMath::Abs(FRotator::NormalizeAxis(C.HeldRot.Yaw)) < 90.f ? 0.f : 180.f;
				C.HeldRot.Yaw = FMath::FixedTurn(C.HeldRot.Yaw, WantYaw, Turn * Dt);
				C.HeldRot.Pitch = FMath::FInterpConstantTo(C.HeldRot.Pitch, 0.f, Dt, 12.f);
				C.HeldRot.Roll = FMath::FInterpConstantTo(C.HeldRot.Roll, 0.f, Dt, 12.f);
			}
			if (C.bHeld) { Pos = C.HeldPos; Rot = C.HeldRot; }
		}
		// (Claude di Simo) mai dentro il suolo: al minimo, posato sui cingoli / sulle zampe
		if (!C.bSinking && C.Parts.Parts.Num() > 0) { Pos.Z = FMath::Max(Pos.Z, CapGround(C, Pos, Rot.Yaw) + C.Parts.GroundOff); }
		if (C.bSinking)
		{
			// (Edward) colpita a morte: si inclina e precipita fumando, poi un'altra prende il suo posto
			// (Astra) il relitto cade da dov'era davvero, non da una posizione calcolata attorno al giocatore
			if (C.SinkT <= 0.f)
			{
				C.bHeld = true;
				C.HeldPos = C.Root->GetComponentLocation();
				C.HeldRot = C.Root->GetComponentRotation();
				C.CallT = 0.f;
				C.CallBlend = 0.f;
			}
			C.SinkT += Dt;
			const float K = C.SinkT;
			Pos = C.HeldPos;
			Rot = C.HeldRot;
			if (!C.bCrashed)
			{
				Pos.Z -= K * K * 120.f;
				Rot.Pitch -= FMath::Min(K * 0.8f, 25.f);
				Rot.Roll += FMath::Min(K * 0.5f, 15.f) * (C.Side ? -1.f : 1.f);
			}
			// (Claude di Simo) IL PESO: 600 m di ferro che arrivano a terra sfondano i palazzi lungo tutto lo scafo ed esplodono
			if (AEyeVoxelWorld* CW = AEyeVoxelWorld::Get(this))
			{
				// tocca terra il primo punto della pancia (undici campioni da poppa a prua, con lo scafo inclinato), non il centro
				double Contact = CW->GroundZ(Pos) + 2500.;
				if (!C.bCrashed && Pos.Z < Contact + 60000.)
				{
					const FQuat Att = Rot.Quaternion();
					for (int32 r = -5; r <= 5; ++r)
					{
						const float U = r / 5.f;
						const FVector Belly = Att.RotateVector(FVector(U * 0.9f * (U < 0.f ? -C.Hull.Min.X : C.Hull.Max.X), 0.f, C.Hull.Min.Z * (1.f - 0.65f * U * U)));
						Contact = FMath::Max(Contact, double(CW->GroundZ(Pos + Belly)) - Belly.Z);
					}
				}
				if (!C.bCrashed && Pos.Z <= Contact)
				{
					C.bCrashed = true;
					Pos.Z = Contact - 1500.;   // un po' piantato nel terreno
					C.HeldPos = Pos;
					C.HeldRot = Rot;
					const FVector Fw = FRotator(0.f, Rot.Yaw, 0.f).Vector();
					// (Claude di Manu) ROMPE TUTTO: tutta la lunghezza dello scafo, ogni 40 m, due file (destra e sinistra), crateri da 20 m
					const float HalfL = FMath::Max(20000.f, C.Hull.GetSize().X * 0.5f);
					const FVector Rt = FRotator(0.f, Rot.Yaw + 90.f, 0.f).Vector();
					bCrashing = true;
					for (float d = -HalfL; d <= HalfL; d += 4000.f)
					{
						for (int32 side = -1; side <= 1; side += 2)
						{
							const FVector At = Pos + Fw * d + Rt * (side * 1800.f);
							CW->Detonate(FVector(At.X, At.Y, CW->GroundZ(At) + 400.f), 2000.f, 500.f, nullptr);
						}
					}
					bCrashing = false;
					C.SinkT = FMath::Max(C.SinkT, 0.01f);
					// chi (non giocatore) stava sotto e' schiacciato; ai giocatori ci pensa CrushUnder
					C.Root->SetWorldLocationAndRotation(Pos, Rot);
					const FTransform At0 = C.Root->GetComponentTransform();
					EyeLanding::CrushPawns(this, Pos, HalfL + 3000.f, [&](const FVector& L) { return C.Hull.IsInside(At0.InverseTransformPositionNoScale(L)); });
					if (FX) { for (int32 k = 0; k < 8; ++k) { FX->Fireball(Pos + Fw * FMath::FRandRange(-28000.f, 28000.f), 4000.f); } }
					AEyeSurvivor::Shake(this, Pos, 1.f, 120000.f);
					UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: la corazzata %d si e' schiantata a terra"), i);
				}
			}
			if (FX && FMath::FRand() < Dt * (K > 45.f ? 0.7f : 6.f))
			{
				const FVector Fire = C.Root->GetComponentTransform().TransformPosition(FVector(FMath::FRandRange(-25000.f, 25000.f), FMath::FRandRange(-3000.f, 3000.f), 2000.f));
				FX->Fireball(Fire, 2500.f);
				FX->Smoke(Fire, 3, 5000.f, FLinearColor(0.04f, 0.035f, 0.03f), 20.f, 400.f);
			}
			// (Claude di Manu) il relitto resta li' finche' c'e' qualcuno vicino (al massimo quattro minuti): non sparisce da sotto i piedi
			if (C.bCrashed ? K > 45.f && (K > 240.f || NearestPlayer(Pos) > 120000.f) : K > 100.f)
			{
				C.bHeld = false;
				C.bSinking = false;
				C.bCrashed = false;
				C.SinkT = 0.f;
				C.HP = EyeCapitalTough::Hull;
				C.Sent = 0;
				C.bPanelGone = C.bBayGone[0] = C.bBayGone[1] = false;
				C.DeckDamage.Reset();
				++C.DeckRevision;
				C.CoreHP = EyeCapitalTough::Core;
				C.bAutoSent = false;
				C.CallT = 0.f;
				EyeCruiser::Restore(C.Parts, C.Root);   // (Claude di Simo) i pezzi tornano
				if (C.Parts.Parts.Num()) { C.Guns.Reset(); EyeCruiser::Guns(C.Parts, C.Guns); }
				if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root)) { M->Restore(); }
				C.bDeck = false;   // (Claude di Manu) torna intero: la sovrastruttura se n'e' andata con lui
				C.DeckCarved.Empty();
				Holes.RemoveAll([i](const FEyeNetHole& H) { return H.Idx == i; });   // (Claude di Simo) torna intero: via i suoi buchi
			}
		}
		MoveCapital(i, Pos, Rot);
		if (C.bSinking) { CrushUnder(C); continue; }
		// (Claude di Manu) ROMPE LE COSE: ogni tanto una salva sulla citta' che ha sotto (caserme e truppe nemiche)
		if (!bNetCopy)
		{
			if (GroundFire.Num() != Capitals.Num()) { GroundFire.Init(FMath::FRandRange(8.f, 16.f), Capitals.Num()); }
			GroundFire[i] -= Dt;
			if (GroundFire[i] <= 0.f) { GroundFire[i] = FMath::FRandRange(14.f, 22.f); BombardBelow(C, Pos); }
		}
		// le bordate: una salva verso l'incrociatore nemico piu' vicino, che si accende di colpi sullo scafo
		C.FireTimer -= Dt;
		const int32 Foe = EnemyCapital(i);
		if (C.FireTimer > 0.f || Foe < 0 || C.Guns.Num() == 0) { continue; }
		C.FireTimer = FMath::FRandRange(1.2f, 3.5f);
		const FEyeCapital& O = Capitals[Foe];
		const FTransform Me = C.Root->GetComponentTransform();
		const FTransform Them = O.Root->GetComponentTransform();
		const int32 N = FMath::RandRange(3, 7);
		const float W2 = FMath::Clamp(FVector::Dist(Me.GetLocation(), PlayerPos) * 0.004f, 120.f, 900.f);
		for (int32 k = 0; k < N; ++k)
		{
			const FVector From = Me.TransformPosition(C.Guns[FMath::RandRange(0, C.Guns.Num() - 1)]);
			const FVector To = Them.TransformPosition(FVector(FMath::FRandRange(O.Hull.Min.X * 0.8f, O.Hull.Max.X * 0.8f), FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-2000.f, 3000.f)));
			if (FX)
			{
				CapitalShot(C, From, To, W2);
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
					// (Edward) le bordate lasciano buchi veri nello scafo dell'altra (a blocchi); (Claude di Manu) e la buttano giu':
					// ogni colpo a segno toglie vita, finche' l'incrociatore nemico precipita (poi ne arriva un altro)
					if (!bNetCopy) { bAIShot = true; HurtCapital(Foe, To, 650.f, 0.3f); bAIShot = false; }
				}
			}
		}
		if (S) { S->PlayFar(EyeImpact::ShipShot(C.Side, true), Me.GetLocation(), 0.8f, C.Side == 2 ? FMath::FRandRange(0.35f, 0.45f) : FMath::FRandRange(0.5f, 0.7f), 400000.f); }
	}
}

void AEyeTerraController::Server_DeckImpact_Implementation(int32 Idx, FVector_NetQuantize10 At, float Damage, float Radius)
{
	AEyeSurvivor* Shooter = Cast<AEyeSurvivor>(GetPawn());
	AEyeSpacePirateShip* Ship = CapitalInside(this,Idx);
	if (!Ship || !Shooter || Shooter->IsDead() || At.ContainsNaN() ||
		!FMath::IsFinite(Damage) || !FMath::IsFinite(Radius) || Damage<=0.f ||
		FVector::DistSquared(Shooter->GetActorLocation(),At)>FMath::Square(35000.f) ||
		FVector::DistSquared(Ship->GetCenter(),At)>FMath::Square(7000.f)) { return; }
	Ship->TakeHit(At,FMath::Min(500.f,Damage),FMath::Clamp(Radius,0.f,250.f),Shooter);
}

void AEyeSkyWar::RecordDeckHit(int32 Idx, int32 Cell, bool bPanelGone, bool bJeepGone, bool bTankGone)
{
	if (EyeNet::IsClient(this) || !Capitals.IsValidIndex(Idx) || Cell<0 || Cell>=1500*64) { return; }
	FEyeCapital& C = Capitals[Idx];
	C.bPanelGone = bPanelGone;
	if (C.Sent < 5) { C.bBayGone[0] = bJeepGone; }   // (se il mezzo e' gia' sbarcato la piazzola e' vuota per forza)
	if (C.Sent < 6) { C.bBayGone[1] = bTankGone; }
	const int32 Word = Cell/64;
	if (C.DeckDamage.Num()<=Word) { C.DeckDamage.AddZeroed(Word+1-C.DeckDamage.Num()); }
	C.DeckDamage[Word] |= uint64(1) << (Cell%64);
	++C.DeckRevision;
}

void AEyeSkyWar::RecordCore(int32 Idx, float HP)
{
	if (Capitals.IsValidIndex(Idx) && !EyeNet::IsClient(this)) { Capitals[Idx].CoreHP=FMath::Max(0.f,HP); }
}

void AEyeTerraController::Server_CapDispatch_Implementation(int32 Idx)
{
	if (AEyeSkyWar* Fleet = AEyeSkyWar::Get(this)) { Fleet->Dispatch(Idx, Cast<AEyeSurvivor>(GetPawn())); }
}

void AEyeSkyWar::Dispatch(int32 Idx, AEyeSurvivor* OperatorPawn)
{
	if (!Capitals.IsValidIndex(Idx) || !OperatorPawn || OperatorPawn->IsDead() || OperatorPawn->IsRiding()) { return; }
	FEyeCapital& C = Capitals[Idx];
	if (!C.Root || C.bSinking || OperatorPawn->GetFaction() != C.Side) { return; }
	AEyeSpacePirateShip* Deck = CapitalInside(this, Idx);
	if (!Deck || !Deck->PanelOnline() || Deck->IsBreached() || !Deck->AtDispatch(OperatorPawn->GetActorLocation())) { return; }
	if (EyeNet::IsClient(this))
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CapDispatch(Idx); }
		return;
	}
	if (C.bSortie || C.Sent >= 6) { return; }
	C.FailedPads = 0;
	C.DropWait = 0.f;
	C.bSortie = true;
}

void AEyeSkyWar::ShowCapsule(FEyeCapital& C, bool bOn, const FVector& At)
{
	if (!bOn) { if (C.Capsule) { C.Capsule->SetVisibility(false,true); } return; }
	if (!C.Capsule)
	{
		USceneComponent* Pod = NewObject<USceneComponent>(this);
		Pod->SetupAttachment(RootComponent);
		Pod->SetAbsolute(true,true,true);
		Pod->RegisterComponent();
		C.Capsule = Pod;
		if (!EyeSkyCraft::Pod(this, Pod, C.Side, C.Pods))
		{
		C.Pods[0] = C.Pods[1] = nullptr;
		Box(Pod,FVector(0,0,145),FVector(155,155,255),HullOf(C.Side),0.f,FRotator::ZeroRotator,TEXT("Cylinder"));
		for (int32 H : {40,234}) { Box(Pod,FVector(0,0,H),FVector(166,166,19),ShotOf(C.Side),5.f,FRotator::ZeroRotator,TEXT("Cylinder")); }
		for (int32 S : {-1,1}) { Box(Pod,FVector(0,S*74,112),FVector(62,20,216),HullOf(C.Side)); }
		}
	}
	if (C.Pods[0])
	{
		// (Claude di Simo) la capsula del soldato o la cassa del mezzo
		const bool bBox = C.Sent >= 4;
		if (!C.Capsule->IsVisible() || C.Pods[1]->IsVisible() != bBox) { C.PodHP = 3.f; }
		C.Capsule->SetWorldLocation(At, false);
		C.Capsule->SetVisibility(true, false);
		C.Pods[0]->SetVisibility(!bBox);
		C.Pods[1]->SetVisibility(bBox);
		return;
	}
	C.Capsule->SetWorldLocation(At, false);
	C.Capsule->SetWorldScale3D(C.Sent < 4 ? FVector(1.f) : FVector(4.8f,4.8f,1.5f));
	C.Capsule->SetVisibility(true,true);
}

void AEyeSkyWar::UpdateCargo(float Dt)
{
	if (EyeNet::IsClient(this)) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraDirector* Dir = AEyeTerraDirector::Get(this);
	for (int32 Idx = 0; Idx < Capitals.Num(); ++Idx)
	{
		FEyeCapital& C = Capitals[Idx];
		if (!C.Root || C.bSinking)
		{
			C.bSortie = false;
			C.DropDuration = 0.f;
			ShowCapsule(C,false,FVector::ZeroVector);
			continue;
		}
		if (!C.bAutoSent && C.CallT <= 88.f && C.CallT > 35.f && !C.bHeld && !C.bDeck && CommandCap != Idx)
		{
			C.bAutoSent = true;
			if (!C.bSortie && C.Sent < 6) { C.bSortie = true; C.FailedPads = 0; C.DropWait = 0.f; }
		}
		if (!C.bSortie) { continue; }
		if (!W || !Dir || C.Sent >= 6 || C.CoreHP<=0.f || C.bPanelGone)
		{
			C.bSortie = false;
			C.DropDuration = 0.f;
			ShowCapsule(C,false,FVector::ZeroVector);
			continue;
		}
		// Un mezzo colpito al propulsore non puo' essere sganciato.
		if ((C.Sent==4 && C.bBayGone[0]) || (C.Sent==5 && C.bBayGone[1]))
		{
			ShowCapsule(C,false,FVector::ZeroVector);
			C.DropDuration=0.f;
			++C.Sent;
			C.bSortie=C.Sent<6;
			continue;
		}
		C.DropWait -= Dt;
		if (C.DropWait > 0.f) { continue; }
		const bool bVehicle = C.Sent >= 4;
		const FVector Size = bVehicle ? FVector(390,390,330) : FVector(50,50,195);
		// Ricontrollo al contatto: il terreno puo' essere stato scavato durante il volo.
		auto Safe = [&](FVector& Target)
		{
			if (!W->IsGeneratedAt(Target) || Dir->IsSafeZone(Target,1500.f)) { return false; }
			Target.Z = W->GroundZ(Target) + 4.f;
			if (Target.Z < (WaterLevel+1)*VoxelSize || W->BoxBlocked(Target,Size)) { return false; }
			if (bVehicle)
			{
				for (int32 A : {-1,1}) for (int32 B : {-1,1})
				{
					const FVector Edge = Target + FVector(290*A,290*B,0);
					if (!W->IsGeneratedAt(Edge) || FMath::Abs(W->GroundZ(Edge)-Target.Z)>85.f) { return false; }
				}
			}
			for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
				if (FVector::DistSquared(It->GetActorLocation(),Target)<FMath::Square(600.f)) { return false; }
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
				if (FVector::DistSquared(It->GetActorLocation(),Target)<FMath::Square(850.f)) { return false; }
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
				if (!It->IsDead() && FVector::DistSquared(It->GetActorLocation(),Target)<FMath::Square(bVehicle?510.f:125.f)) { return false; }
			return true;
		};
		auto Retry = [&]()
		{
			C.DropDuration = 0.f;
			C.DropWait = 1.f;
			ShowCapsule(C,false,FVector::ZeroVector);
			if (++C.FailedPads >= 5)
			{
				C.bSortie = false;
				if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && Me->GetFaction() == C.Side)
					Me->ShowMessage(TEXT("SBARCO SOSPESO  /  NESSUNA ZONA LIBERA. CARICO CONSERVATO"),3.f);
			}
		};
		if (C.DropDuration <= 0.f)
		{
			const FTransform Frame = C.Root->GetComponentTransform();
			const float Sign = C.Sent % 2 ? -1.f : 1.f;
			C.Launch = Frame.TransformPosition(FVector(0,Sign*(C.Hull.GetExtent().Y+650.f),0));
			bool bFound = false;
			for (int32 Attempt=0; Attempt<16; ++Attempt)
			{
				FVector Target = C.Launch + Frame.TransformVectorNoScale(FVector(FMath::FRandRange(-4400.f,4400.f),Sign*FMath::FRandRange(800.f,3000.f),0));
				if (!Safe(Target) || C.Launch.Z < Target.Z+300.f || C.Launch.Z > Target.Z+160000.f) { continue; }
				C.Landing = Target;
				bFound = true;
				break;
			}
			if (!bFound) { Retry(); continue; }
			C.DropDuration = FMath::Clamp(float(FVector::Dist(C.Launch,C.Landing))/16000.f,1.6f,7.f);
			C.DropAge = 0.f;
			if (UEyeSfx* Audio = UEyeSfx::Get(this)) { Audio->Play(TEXT("ship_launch"),C.Launch,0.7f,0.85f,30000.f); }
		}
		C.DropAge += Dt;
		const float Phase = FMath::Clamp(C.DropAge/C.DropDuration,0.f,1.f);
		ShowCapsule(C,true,FMath::Lerp(C.Launch,C.Landing,FMath::SmoothStep(0.f,1.f,Phase)));
		if (Phase < 1.f) { continue; }
		FVector At = C.Landing;
		if (!Safe(At) || FMath::Abs(At.Z-C.Landing.Z)>110.f) { Retry(); continue; }
		const FVector Goal = At + (C.Root->GetComponentLocation()-At).GetSafeNormal2D()*2800.f;
		if (bVehicle)
		{
			AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), C.Sent == 4 ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank,At,(Goal-At).Rotation().Yaw);
			if (!V) { Retry(); continue; }
			if (C.Sent == 5) { V->MakeArmy(EyeTeam::FactionFirst+C.Side,true,Goal,ShotOf(C.Side)); }
		}
		else
		{
			AEyeTerraEnemy* Trooper = Dir->SpawnEnemy(C.Sent == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit,At);
			if (!Trooper) { Retry(); continue; }
			Trooper->MakeSoldier(C.Side,false);
			Trooper->SetHome(Goal,2600.f);
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At,6,180.f,ShotOf(C.Side),1.5f,75.f); }
		ShowCapsule(C,false,FVector::ZeroVector);
		++C.Sent;
		C.bSortie = C.Sent < 6;
		C.DropDuration = 0.f;
		C.FailedPads = 0;
		C.DropWait = 0.85f;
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
		const int32 Turn = FMath::RandRange(0, FMath::Max(0, Landers.Num() - 1));   // (Claude di Simo) a caso: prima scendevano quasi solo i rossi
		for (int32 i = 0; i < Landers.Num() && !Free; ++i) { FEyeLander& L = Landers[(Turn + i) % Landers.Num()]; if (L.State == 0) { Free = &L; } }
		if (!bCalm && Free)
		{
			for (int32 Try = 0; Try < 8; ++Try)
			{
				const FVector D = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
				FVector G = PlayerPos + D * FMath::FRandRange(9000.f, 14000.f);
				if (!W->IsGeneratedAt(G) || Dir->IsSafeZone(G, 4000.f)) { continue; }
				G.Z = W->GroundZ(G);
				if (G.Z < (WaterLevel + 1) * VoxelSize) { continue; }
				// (Claude di Manu) solo dove ci sta: niente palazzi che le entrano nella pancia
				bool bTall = false;
				for (int32 a = 0; a < 40 && !bTall; ++a)   // fino a 75 m: anche le punte delle ali
				{
					const FVector Q = G + FRotator(0.f, a * 45.f, 0.f).Vector() * (1500.f * (1 + a / 8));
					bTall = W->IsGeneratedAt(Q) && W->GroundZ(Q) > G.Z + HoverH - 2200.f;
				}
				if (bTall) { continue; }
				Free->Ground = G;
				Free->Yaw = -34.f;   // il muso verso dove va (scende di traverso): prima poteva volare all'indietro
				Free->Jumpers.Reset();
				Free->State = 1;
				Free->HP = 10.f;
				if (UEyeBlockMesh* FM = EyeBlocks::MeshOf(Free->Root); FM && FM->Intact() < 0.999f) { FM->Restore(); }   // (Edward) torna intera
				EyeSkyCraft::Fix(Free->Craft);
				Free->T = 0.f;
				Free->Dropped = 0;
				Free->DropTimer = 2.f;
				Free->Root->SetVisibility(true, true);
				if (Free->Beam) { Free->Beam->SetVisibility(false, true); }
				if (Player) { Player->ShowMessage(Free->Side == 2 ? TEXT("UNA NAVE FNORD SCENDE DALL'ORBITA") : Free->Side ? TEXT("UNA NAVE CELESTE SCENDE DALL'ORBITA") : TEXT("UNA NAVE DA SBARCO SCENDE DALL'ORBITA"), 4.f, true); }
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
				L.Beam->SetVisibility(false, true);   // (chiesto: niente raggi di luce fra cielo e terra)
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
					// (Claude di Manu) saltano dalla stiva e cadono fino a terra (prima comparivano dal nulla)
					const float Floor = W->GroundZ(At) + 2.f;
					At.Z = FMath::Max(Floor, L.Pos.Z - 2300.f);
					L.Jumpers.Add(FVector4(At.X, At.Y, Floor, FMath::Sqrt(2.f * FMath::Max(0.f, At.Z - Floor) / FMath::Max(100.f, (float)EyeTerra::GravityAt(At.X)))));
					const EEyeEnemyKind K = L.Side == 1 ? ((L.Dropped % 3 == 2) ? EEyeEnemyKind::Seraph : EEyeEnemyKind::Celestial)
						: ((L.Dropped == 0) ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit);
					if (AEyeTerraEnemy* E = Dir->SpawnEnemy(K, At))
					{
						if (L.Side == 2) { E->MakeSoldier(2, false); }   // (Claude di Simo) gli Fnord
						E->SetHome(L.Ground, 3500.f);
						if (FMath::FRand() < 0.6f) { E->Alert(PlayerPos); }
					}
					if (S) { S->Play(TEXT("ship_launch"), At, 0.35f, 1.7f, 6000.f); }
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
		// chi ha toccato terra: polvere e tonfo
		for (int32 k = L.Jumpers.Num() - 1; k >= 0; --k)
		{
			FVector4& J = L.Jumpers[k];
			if ((J.W -= Dt) > 0.f) { continue; }
			const FVector Gd(J.X, J.Y, J.Z);
			if (FX) { FX->Smoke(Gd + FVector(0.f, 0.f, 25.f), 5, 130.f, FLinearColor(0.3f, 0.27f, 0.23f), 1.8f, 130.f); FX->Debris(Gd, FLinearColor(0.2f, 0.18f, 0.16f), 4, FVector(0.f, 0.f, 220.f), 260.f, 7.f); }
			if (S) { S->Play(TEXT("impact_dirt"), Gd, 0.9f, 0.6f, 4000.f); }
			AEyeSurvivor::Shake(this, Gd, 0.12f, 1500.f);
			L.Jumpers.RemoveAt(k);
		}
		// i reattori si orientano: spingono indietro quando corre, davanti quando frena, verso terra quando sta ferma
		{
			const float A = FMath::Clamp(L.T / (L.State == 1 ? DescendTime : AscendTime), 0.f, 1.f);
			const float Want = L.State == 1 ? (A < 0.3f ? -72.f : FMath::Lerp(38.f, 0.f, FMath::SmoothStep(0.3f, 0.95f, A))) : (L.State == 3 ? -74.f * FMath::SmoothStep(0.05f, 0.5f, A) : 4.f * FMath::Sin(L.T * 0.8f));
			L.Vector = FMath::FInterpTo(L.Vector, Want, Dt, 1.6f);
			for (EyeRobot::FPart& P : L.Craft.Parts)
			{
				if (!P.C || P.bGone || P.Anim != EyeRobot::EAnim::None || FMath::Abs(P.Loc.Y) < 3000.f) { continue; }
				P.C->SetRelativeRotation(FRotator(L.Vector + 1.2f * FMath::Sin(Time * 23.f + P.Loc.X), 0.f, 0.f));
			}
		}
		// ripartendo vira verso la rotta d'uscita
		if (L.State == 3) { L.Yaw = FMath::FixedTurn(L.Yaw, 33.7f, Dt * 9.f); }
		const float Tilt = (L.State == 1) ? FMath::Lerp(14.f, 0.f, FMath::Clamp(L.T / DescendTime, 0.f, 1.f)) : (L.State == 3 ? FMath::Min(L.T * 1.2f, 14.f) : 0.f);
		L.Root->SetWorldLocationAndRotation(L.Pos, FRotator(-Tilt, L.Yaw, FMath::Sin(Time * 0.6f) * 1.2f - (L.State == 3 ? 9.f * FMath::Sin(PI * FMath::Clamp(L.T / 8.f, 0.f, 1.f)) : 0.f)));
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
	// (Manu) se l'incrociatore della sua fazione e' in cielo, il caccia esce dal suo HANGAR
	const int32 Ci = CapitalOf(F.Side);
	if (Capitals.IsValidIndex(Ci) && Capitals[Ci].Root && !Capitals[Ci].bSinking && Capitals[Ci].Hangars.Num() > 0 && Capitals[Ci].Root->IsVisible())
	{
		const FEyeCapital& Cp = Capitals[Ci];
		const FTransform T = Cp.Root->GetComponentTransform();
		F.Pos = T.TransformPosition(Cp.Hangars[FMath::RandRange(0, Cp.Hangars.Num() - 1)]);
		F.Dir = FMath::VRandCone(T.TransformVectorNoScale(Cp.HangarDir).GetSafeNormal(), 0.12f);
	}
	F.Speed = FMath::FRandRange(6500.f, 9000.f);
	F.bFalling = false;
	F.Respawn = 0.f;
	F.Target = INDEX_NONE;
	F.FireTimer = FMath::FRandRange(1.f, 4.f);
	F.bLow = false;
	F.HP = 5.f;
	F.Root->SetVisibility(true, true);
	EyeSkyCraft::Fix(F.Craft);
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(F.Root); M && M->Intact() < 0.999f) { M->Restore(); }   // rientra intero
}

/** Quanti eserciti ci sono nella citta' di quel punto (0 = nessuna citta', 2 o piu' = si combatte). */
static int32 ArmiesAt(const UObject* Ctx, const FVector& P)
{
	const int32 City = EyeConquest::CityAt(Ctx, P);
	int32 N = 0;
	for (int32 s = 0; s < EyeConquest::Sides && City >= 0; ++s) { N += EyeConquest::Garrison(Ctx, City, s) > 0 ? 1 : 0; }
	return N;
}

bool EyeSkyCalmGround(const UObject* Ctx, const FVector& P, bool& bShip);   // EyeSkyGuns.cpp

void AEyeSkyWar::Crash(FEyeFighter& F, const FVector& PlayerPos)
{
	bool bShip = false;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const float D = FVector::Dist(F.Pos, PlayerPos);
	if (W && D < 9000.f && W->IsGeneratedAt(F.Pos))
	{
		// (Manu) in una citta' in pace il relitto brucia e basta: non apre crateri nelle case
		if (EyeNet::IsClient(this) || EyeSkyCalmGround(this, F.Pos, bShip) || (EyeConquest::CityAt(this, F.Pos, 1500.f) >= 0 && ArmiesAt(this, F.Pos) < 2)) { W->DetonateFX(F.Pos, 520.f); } else { W->Detonate(F.Pos, 520.f, 300.f, nullptr); }   // in rete le bombe vere sono di chi ospita
		if (FX)
		{
			FX->Fireball(F.Pos, 700.f);
			FX->Debris(F.Pos, HullOf(F.Side), 30, F.FallVel * 0.2f, 1400.f, 40.f);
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
	LayWreck(F);   // (Manu) i caduti non spariscono: buco e corpo a terra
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
			if (F.Pos.Z < TerrainZ(W, F.Pos) + 100.f || (!bNetCopy && HitsPirate(this, F.Pos)))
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
			// (Claude di Manu) non si passa attraverso le cose: gli incrociatori si scansano, contro un palazzo o una nave ci si schianta
			{
				FVector Clear = F.Pos;
				if (KeepClear(Clear, 500.f))
				{
					const FVector Off = (Clear - F.Pos).GetClampedToMaxSize(F.Speed * 1.5f * Dt);
					F.Pos += Off;
					F.Dir = (F.Dir + Off.GetSafeNormal() * FMath::Min(1.f, Dt * 4.f)).GetSafeNormal();
				}
				// anche il muso e le punte delle ali: prima contava solo il centro e le ali passavano dentro i palazzi
				bool bWall = !bNetCopy && HitsPirate(this, F.Pos);
				if (!bNetCopy && W && F.Pos.Z < W->GroundZ(F.Pos) + 9000.f)
				{
					const FQuat Fq = (F.Dir.Rotation() + FRotator(0.f, 0.f, F.Roll)).Quaternion();
					for (const FVector& Tip : { FVector::ZeroVector, FVector(1900.f, 0.f, 0.f), FVector(-300.f, 1900.f, 0.f), FVector(-300.f, -1900.f, 0.f) })
					{
						const FVector Q = F.Pos + Fq.RotateVector(Tip);
						bWall |= W->IsGeneratedAt(Q) && Q.Z < W->GroundZ(Q) + 60.f;
					}
				}
				if (bWall) { Crash(F, PlayerPos); continue; }
			}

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
						const FLinearColor TC = ShotOf(F.Side);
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
						const FVector VAt = Victim.Pos + FMath::VRand() * 400.f;
						if (UEyeBlockMesh* VM = EyeBlocks::MeshOf(Victim.Root)) { VM->Blast(VAt, 500.f, FVector::Dist(Victim.Pos, PlayerPos) < 40000.f); EyeSkyCraft::Hit(Victim.Craft, VM, VAt, 500.f, Victim.Dir * Victim.Speed * 0.6f); }
						SendHit(0, F.Target, Victim.Root, VAt, 500.f);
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
		// (Claude di Manu) la scia dei motori e, in virata stretta, il vapore che si stacca dalle punte delle ali
		if (FX && !F.bFalling && FVector::DistSquared(F.Pos, PlayerPos) < FMath::Square(45000.f))
		{
			const float Step = F.Speed * Dt;
			F.TrailLeft += Step;
			if (F.TrailLeft >= 700.f)
			{
				const float Len = FMath::Min(F.TrailLeft, 3000.f);
				F.TrailLeft = 0.f;
				const FQuat Fq = Rot.Quaternion();
				auto Streak = [&](const FVector& L, float W2, float Life, const FLinearColor& Col, float Em)
				{
					FEyeParticle P;
					P.Pos = F.Pos + Fq.RotateVector(L) - F.Dir * Len * 0.5f;
					P.Size = FVector(Len * 1.08f, W2, W2);
					P.Rot = Fq;
					P.Life = Life;
					P.Gravity = 0.f;
					P.Color = Col;
					P.Emissive = Em;
					P.Flags = EyeFX::Fade | EyeFX::Shrink;
					FX->Spawn(P, true);
				};
				for (int32 s = -1; s <= 1; s += 2)
				{
					Streak(FVector(-1500.f, s * (F.Side == 1 ? 420.f : 840.f), F.Side == 1 ? 0.f : -80.f), 70.f, 0.38f, ShotOf(F.Side), 7.f);
					if (FMath::Abs(F.Roll) > 28.f) { Streak(FVector(-700.f, s * 2300.f, 100.f), 22.f, 0.9f, FLinearColor(0.75f, 0.8f, 0.85f), 0.7f); }
				}
			}
		}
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
		// (Manu) I PIANETI NON TI BOMBARDANO PIU' QUANDO ENTRI: i colpi cadono solo dentro una citta' dove si combatte davvero, mai
		// mentre voli, e mai nel primo minuto dopo che sei arrivato li'
		const int32 Armies = ArmiesAt(this, PlayerPos);
		AEyeSurvivor* Near0 = EyeNet::LocalSurvivor(this);
		const AEyeTerraBase* Ship = AEyeTerraBase::Get(this);
		FVector Off;
		const bool bFlying = Near0 && (Near0->IsRiding() || (Ship && Ship->IsFlying() && Ship->IsAboard(PlayerPos, Off)));
		if (Armies < 2 || bFlying) { ArtilleryTimer = FMath::Max(ArtilleryTimer, 60.f); }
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
	// (Claude di Simo) IN RETE: chi ospita la mette in mezzo ai giocatori vicini (entro 300 km, stesso pianeta): la vedono tutti uguale
	FVector Mid = PlayerPos;
	if (EyeNet::IsNet(this) && !EyeNet::IsClient(this))
	{
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		FVector Sum = PlayerPos;
		int32 Num = 1;
		for (const AEyeSurvivor* S : All)
		{
			if (!S || S == Player || S->IsDead()) { continue; }
			const FVector Q = S->GetActorLocation();
			if (FVector::Dist2D(Q, PlayerPos) < 30000000.f && EyeTerra::PlanetAtWorld(Q.X) == EyeTerra::PlanetAtWorld(PlayerPos.X)) { Sum += Q; ++Num; }
		}
		Mid = Sum / (float)Num;
	}
	const FVector Want = Mid + FVector(FMath::Sin(Time * 0.03f) * 40000.f, FMath::Cos(Time * 0.023f) * 40000.f, 85000.f);
	BattleCenter = BattleCenter.IsZero() ? Want : FMath::VInterpTo(BattleCenter, Want, Dt, 0.05f);
	// (Claude di Simo) IN RETE: vicino alla battaglia di chi ospita, chi e' entrato vede la sua (stessi incrociatori, caccia, navi)
	if (EyeNet::IsClient(this))
	{
		const AEyeNetState* NS = AEyeNetState::Get(this);
		bNetCopy = NS && NS->Sky.bOn && FVector::Dist2D(PlayerPos, NS->Sky.Center) < 18000000.f && EyeTerra::PlanetAtWorld(PlayerPos.X) == EyeTerra::PlanetAtWorld(NS->Sky.Center.X);
	}
	// (Claude di Simo) -EyeSkyDuoTest (su tutti e due): ognuno scrive ogni 3 s dove vede incrociatori e caccia; chi e' entrato
	// a 40 s colpisce l'incrociatore 0 con 6 cannonate
	static const bool bSkyDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeSkyDuoTest"));
	if (bSkyDuo && Player && Player->IsReady())
	{
		static float KT = 0.f, KLog = 0.f; static bool bKShot = false;
		KT += Dt;
		if (EyeNet::IsClient(this) && bNetCopy && !bKShot && KT > 30.f) { bKShot = true; UE_LOG(LogTemp, Display, TEXT("EyeSkyDuo: sparo all'incrociatore, a segno %d"), DebugShoot(1, 6)); }
		// poi chi e' entrato prende il comando dell'incrociatore 1 (avanti tutta per 15 s), lo lascia, e fa saltare il reattore del 2
		static int32 KStep = 0;
		if (EyeNet::IsClient(this) && bNetCopy)
		{
			AEyeSurvivor* KMe = EyeNet::LocalSurvivor(this);
			if (KStep == 0 && KT > 34.f && KMe) { TakeCommand(1, KMe); UE_LOG(LogTemp, Display, TEXT("EyeSkyDuo: prendo il comando dell'incrociatore 1: %d"), CommandCap); KStep = 1; }
			if (KStep == 1) { CmdSpeed = 5000.f; }
			if (KStep == 1 && KT > 46.f) { LeaveCommand(); KStep = 2; }
			if (KStep == 2 && KT > 50.f) { BlowCapital(2); UE_LOG(LogTemp, Display, TEXT("EyeSkyDuo: faccio saltare il reattore del 2")); KStep = 3; }
		}
		if (KT > 24.f && KT > KLog)
		{
			KLog = KT + 3.f;
			FString L;
			for (int32 i = 0; i < Capitals.Num(); ++i) { const UEyeBlockMesh* M = EyeBlocks::MeshOf(Capitals[i].Root); L += FString::Printf(TEXT(" [cap%d %s intera%.2f%% guida%d giu%d]"), i, Capitals[i].Root ? *Capitals[i].Root->GetComponentLocation().ToCompactString() : TEXT("-"), M ? M->Intact() * 100.f : -1.f, CommandCap == i ? 9 : (RemoteCmd.IsValidIndex(i) ? RemoteCmd[i] : -1), Capitals[i].bSinking ? 1 : 0); }
			for (int32 i = 0; i < 2 && i < Fighters.Num(); ++i) { L += FString::Printf(TEXT(" [caccia%d %s c%d]"), i, *Fighters[i].Pos.ToCompactString(), Fighters[i].bFalling ? 1 : 0); }
			UE_LOG(LogTemp, Display, TEXT("EyeSkyDuo t=%.0f %s copia %d:%s"), KT, EyeNet::IsClient(this) ? TEXT("OSPITE") : TEXT("HOST"), bNetCopy ? 1 : 0, *L);
		}
		if (KT > 140.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	if (bNetCopy && !bWasCopy) { if (AEyeTerraController* TC = EyeNet::LocalController(this)) { TC->Server_WarHoles(1); } }   // (Claude di Simo) i buchi gia' fatti
	bWasCopy = bNetCopy;
	UpdateClimbBack();
	UpdateSeating(Dt);   // (Claude di Manu) chi ha lasciato il comando torna in plancia
	static const bool bPumpTest = FParse::Param(FCommandLine::Get(), TEXT("EyePompaTest"));
	if (bPumpTest && Player && Player->IsReady()) { PumpTest(Dt, const_cast<AEyeSurvivor*>(Player)); }
	static const bool bRagniTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRagniTest"));   // (Claude di Simo) i ragni robot
	if (bRagniTest) { AEyeTerraEnemy::RagniTest(this, EyeNet::LocalSurvivor(this), Dt); }
	static const bool bGunTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCannonieraTest"));
	if (bGunTest) { extern void EyeCannonieraTest(UObject*, AEyeSurvivor*, float); if (AEyeSurvivor* GMe = EyeNet::LocalSurvivor(this)) { EyeCannonieraTest(this, GMe, Dt); } }
	UpdateCraft(Dt, PlayerPos);
	if (bNetCopy)
	{
		ClientSync(Dt, PlayerPos);
		UpdateParts(Dt);
		UpdateFlak(Dt, PlayerPos);
		if (Player && Player->IsReady()) { UpdateShells(Dt, PlayerPos); }
		return;
	}
	UpdateFighters(Dt, BattleCenter, PlayerPos);
	UpdateFlak(Dt, PlayerPos);
	{
		const AEyeTerraBase* FlyB = AEyeTerraBase::Get(this);
		bPlayerFlying = Player && (AEyeWingShip::PilotedBy(Player) || (FlyB && FlyB->IsFlying()));   // (Claude di Simo)
	}
	UpdateCapitals(Dt, BattleCenter, PlayerPos);
	UpdateParts(Dt);
	if (Player && Player->IsReady())
	{
		UpdateShells(Dt, PlayerPos);
		UpdateLanders(Dt, PlayerPos);
	}
	UpdateCargo(Dt);
	PublishNet();
	static const bool bCruiserTest = FParse::Param(FCommandLine::Get(), TEXT("EyeIncrociatoriTest"));
	if (bCruiserTest && Player && Player->IsReady()) { CruiserTest(Dt, const_cast<AEyeSurvivor*>(Player)); }
	static const bool bCraftTest = FParse::Param(FCommandLine::Get(), TEXT("EyeVelivoliTest"));
	if (bCraftTest && Player && Player->IsReady()) { CraftTest(Dt, const_cast<AEyeSurvivor*>(Player)); }
	static const bool bWreckTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRelittoTest"));
	if (bWreckTest && Player && Player->IsReady()) { WreckTest(Dt, const_cast<AEyeSurvivor*>(Player)); }
	static const bool bDropTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSbarcoTest"));
	if (bDropTest && Player && Player->IsReady()) { DropTest(Dt, const_cast<AEyeSurvivor*>(Player)); }
	static const bool bDefects = FParse::Param(FCommandLine::Get(), TEXT("EyeDifettiTest"));   // (Claude di Manu) Terra/EyeDifettiTest.cpp
	if (bDefects) { extern void EyeDefectsTest(UObject*, AEyeSurvivor*, float); EyeDefectsTest(this, EyeNet::LocalSurvivor(this), Dt); }
	// (Claude di Manu) -EyeCadutaTest: un incrociatore cade accanto, poi si prova a camminarci dentro da otto lati
	static const bool bFallTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCadutaTest"));
	if (AEyeSurvivor* Me = bFallTest ? EyeNet::LocalSurvivor(this) : nullptr; Me && Me->IsReady())
	{
		static float T = 0.f, Side = 0.f;
		static int32 St = 0, In = 0, Free = 0, Steps = 0;
		static FVector Last;
		APlayerController* Ctl = GetWorld()->GetFirstPlayerController();
		const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
		const int32 Ci = 0;
		auto Key = [&](bool bDown) { if (Ctl) { Ctl->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); } };
		T += Dt;
		Me->bGodMode = St < 90;
		if (St == 0 && T > 11.f && Capitals.IsValidIndex(Ci)) { CallCruiser(Capitals[Ci].Side, Me->GetActorLocation() + FVector(26000.f, 0.f, 0.f)); Capitals[Ci].CallBlend = 0.98f; St = 1; T = 0.f; }
		else if (St == 1 && T > 4.f) { Capitals[Ci].HP = 0.f; SinkIfDone(Ci, Me->GetActorLocation()); St = 2; T = 0.f; }
		else if (St == 2 && (Capitals[Ci].bCrashed || T > 60.f)) { UE_LOG(LogTemp, Display, TEXT("EyeCaduta: a terra %d dopo %.1f s"), Capitals[Ci].bCrashed ? 1 : 0, T); St = 3; T = 0.f; }
		else if (St == 3 && T > 4.f) { St = 10; T = 0.f; }
		else if (St >= 10 && St < 18)
		{
			const FEyeCapital& C = Capitals[Ci];
			UEyeBlockMesh* M = C.Root ? EyeBlocks::MeshOf(C.Root) : nullptr;
			if (!M || !VW) { UE_LOG(LogTemp, Display, TEXT("EyeCaduta: SBAGLIATO il relitto non c'e' piu'")); St = 98; }
			else
			{
				const FTransform X = C.Root->GetComponentTransform();
				const FVector Core = X.TransformPosition(C.Hull.GetCenter());
				if (T - Dt <= 0.f)
				{
					// da fuori: dove finisce lo scafo da quella parte, e dieci metri piu' in la'
					const FVector Go = FRotator(0.f, (St - 10) * 45.f + 20.f, 0.f).Vector();
					FVector Q = Core;
					for (float D = 40000.f; D > 0.f; D -= 200.f) { FVector P = Core + Go * D; P.Z = VW->GroundZ(P) + 120.f; if (M->SolidAt(X.InverseTransformPositionNoScale(P)) || M->SolidAt(X.InverseTransformPositionNoScale(P + FVector(0.f, 0.f, 300.f)))) { break; } Q = P; }
					Q += Go * 900.f; Q.Z = VW->GroundZ(Q) + 5.f;
					Me->Teleport(Q);
					Me->SetView((-Go).Rotation().Yaw, 5.f);
					Last = Q; Side = 0.f;
					Key(true);
				}
				const FVector L = X.InverseTransformPositionNoScale(Me->GetActorLocation() + FVector(0.f, 0.f, 100.f));
				++Steps;
				if (M->SolidAt(L)) { ++In; }
				if (T > 5.f)
				{
					Key(false);
					FVector C2 = Me->GetActorLocation() + FVector(0.f, 0.f, 100.f); const FVector C1 = C2;
					EyeSolid::PushOut(this, C2, 40.f, Me);
					UE_LOG(LogTemp, Display, TEXT("EyeCaduta: lato %d, camminato %.1f m, nel ferro %d, spinto di %.0f cm"), St - 10, FVector::Dist2D(Last, Me->GetActorLocation()) / 100.f, M->SolidAt(L) ? 1 : 0, FVector::Dist(C1, C2));
					if (St == 12 || St == 15) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Caduta_%d"), St - 10), false, false); }
					++St; T = 0.f;
				}
			}
		}
		else if (St == 18 || St == 98)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCaduta: %s dentro lo scafo per %d fotogrammi su %d"), In == 0 ? TEXT("OK") : TEXT("SBAGLIATO"), In, Steps);
			UE_LOG(LogTemp, Display, TEXT("EyeCaduta: FINE"));
			St = 99;
			FPlatformMisc::RequestExit(false);
		}
	}
	static const bool bRobotTest = FParse::Param(FCommandLine::Get(), TEXT("EyeRobotTest"));   // (Claude di Simo) Terra/EyeRobotTest.cpp
	if (bRobotTest) { extern void EyeRobotTest(UObject*, AEyeSurvivor*, float); EyeRobotTest(this, EyeNet::LocalSurvivor(this), Dt); }
	static const bool bCarTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCarriTest"));
	if (bCarTest) { extern void EyeCarTest(UObject*, AEyeSurvivor*, float); EyeCarTest(this, EyeNet::LocalSurvivor(this), Dt); }
	// PROVA (Edward) -EyeBlockShipsTest: le navi del cielo e del mare a blocchi, colpite davvero (una telecamera
	// va a fotografarle da vicino)
	static const bool bBlockTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBlockShipsTest"));
	if (bBlockTest && Player && Player->IsReady())
	{
		static float BT = 0.f;
		static TWeakObjectPtr<ACameraActor> TestCam;
		const float Was = BT;
		BT += DeltaSeconds;
		AEyeSurvivor* Me = const_cast<AEyeSurvivor*>(Player);
		auto Cam = [this, PC](const FVector& From, const FVector& At)
		{
			if (!TestCam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; TestCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
			if (TestCam.IsValid() && PC) { TestCam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC->GetViewTarget() != TestCam.Get()) { PC->SetViewTarget(TestCam.Get()); } }
		};
		auto Cells = [](const USceneComponent* R) { const UEyeBlockMesh* M = EyeBlocks::MeshOf(R); return M ? M->NumCells() : -1; };
		auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
		if (Was < 2.f && BT >= 2.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeBlockShipsTest: cubetti caccia %d, corazzata %d / %d, nave da sbarco %d"), Fighters.Num() ? Cells(Fighters[0].Root) : -1, Capitals.Num() ? Cells(Capitals[0].Root) : -1, Capitals.Num() > 1 ? Cells(Capitals[1].Root) : -1, Landers.Num() ? Cells(Landers[0].Root) : -1);
			ForceLander(PlayerPos + FVector(9000.f, 3000.f, 0.f), 0);
		}
		// 1) un caccia da vicino, inseguito
		if (BT >= 2.f && BT < 4.f && Fighters.Num()) { const FEyeFighter& F = Fighters[0]; Cam(F.Pos - F.Dir * 7000.f + FVector(0, 0, 2000.f), F.Pos); }
		if (Was < 3.5f && BT >= 3.5f) { Shot(TEXT("EyeBlockFighter")); }
		// 2) la nave da sbarco sopra il suolo
		if (BT >= 4.f && BT < 6.f && Landers.Num() && Landers[0].Root) { const FVector L = Landers[0].Root->GetComponentLocation(); Cam(L + FVector(-16000.f, -12000.f, 3000.f), L); }
		if (Was < 5.5f && BT >= 5.5f) { Shot(TEXT("EyeBlockLander")); }
		// 3) la corazzata
		if (BT >= 6.f && BT < 8.f && Capitals.Num()) { const FVector C = Capitals[0].Root->GetComponentLocation(); Cam(C + FVector(-30000.f, -80000.f, 15000.f), C); }
		if (Was < 7.5f && BT >= 7.5f) { Shot(TEXT("EyeBlockCapital")); }
		if (Was < 8.f && BT >= 8.f)
		{
			// caccia: colpi veri finche' non cade
			int32 Hits = 0, Falling = 0;
			for (int32 k = 0; k < 12 && Falling == 0; ++k) { Hits += DebugShoot(0, 1); for (const FEyeFighter& F : Fighters) { Falling += F.bFalling ? 1 : 0; } }
			int32 CapHits = 0;
			for (int32 k = 0; k < 200 && Capitals.Num() && !Capitals[0].bSinking; ++k) { CapHits += DebugShoot(1, 1); }
			const UEyeBlockMesh* CM = Capitals.Num() ? EyeBlocks::MeshOf(Capitals[0].Root) : nullptr;
			UE_LOG(LogTemp, Display, TEXT("EyeBlockShipsTest: caccia colpi %d, che cadono %d; corazzata colpi %d, intera %.0f%%, precipita %d"), Hits, Falling, CapHits, CM ? CM->Intact() * 100.f : -1.f, Capitals.Num() && Capitals[0].bSinking ? 1 : 0);
			int32 LHits = 0;
			for (int32 k = 0; k < 40 && Landers.Num() && Landers[0].State != 0; ++k)
			{
				FVector H;
				const FVector Aim = Landers[0].Root->GetComponentLocation() + FMath::VRand() * 1500.f;
				if (RayHit(Me->GetEye(), (Aim - Me->GetEye()).GetSafeNormal(), 100000.f, H)) { TakeShot(H, true); ++LHits; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeBlockShipsTest: nave da sbarco colpi %d, distrutta %d"), LHits, Landers.Num() && Landers[0].State == 0 ? 1 : 0);
		}
		if (BT >= 8.f && BT < 13.f && Capitals.Num()) { const FVector C = Capitals[0].Root->GetComponentLocation(); Cam(C + FVector(-30000.f, -80000.f, 15000.f), C); }
		if (Was < 12.f && BT >= 12.f) { Shot(TEXT("EyeBlockCapitalHit")); }
		if (BT > 13.f) { FPlatformMisc::RequestExit(false); }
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
		L.HP = 10.f;
		EyeSkyCraft::Fix(L.Craft);
		L.Root->SetVisibility(true, true);
		L.Root->SetWorldLocationAndRotation(L.Pos, FRotator(0.f, L.Yaw, 0.f));
		return;
	}
}

// ---------------------------------------------------------------------------
// (Claude di Simo) LE CORAZZATE ESPLORABILI: l'interno a blocchi e' in Space/EyeSpacePirates (modo corazzata)
// ---------------------------------------------------------------------------

int32 AEyeSkyWar::FindCapitalNear(const FVector& P, float MaxDist) const
{
	int32 Best = -1;
	float BestD = MaxDist;
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		if (!C.Root || C.bSinking) { continue; }
		// la distanza dallo scafo (la scatola dei suoi cubetti, un po' stretta: le ali e le pinne non contano tutte; girata come la nave)
		const FVector L = C.Root->GetComponentTransform().InverseTransformPosition(P);
		const FVector Lo = C.Hull.Min * FVector(0.9f, 0.5f, 0.6f), Hi = C.Hull.Max * FVector(0.9f, 0.5f, 0.6f);
		const FVector Q(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
		const float D = FVector::Dist(L, Q);
		const float DP = EyeCruiser::Dist(C.Parts, P);   // (Claude di Simo) anche i pezzi fuori dallo scafo
		if (FMath::Min(D, DP) < BestD) { BestD = FMath::Min(D, DP); Best = i; }
	}
	return Best;
}

FVector AEyeSkyWar::GetCapitalCenter(int32 i) const
{
	return Capitals.IsValidIndex(i) && Capitals[i].Root ? Capitals[i].Root->GetComponentLocation() : FVector::ZeroVector;
}

void AEyeSkyWar::BlowCapital(int32 i)
{
	if (!Capitals.IsValidIndex(i) || Capitals[i].bSinking) { return; }
	if (bNetCopy) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CapBlow(i); } }   // (Claude di Simo) lo fa anche chi ospita
	FEyeCapital& C = Capitals[i];
	C.HP = 0.f;
	C.bSinking = true;
	C.SinkT = 0.f;
	const FVector At = GetCapitalCenter(i);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 k = 0; k < 8; ++k) { FX->Fireball(At + FVector(FMath::FRandRange(-25000.f, 25000.f), FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-2000.f, 4000.f)), 4000.f); }
		FX->Flash(At, FLinearColor(1.f, 0.6f, 0.25f), 80.f, 300000.f, 1.f);
	}
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root)) { M->Blast(At, 6000.f, true); }
	if (!bNetCopy) { SendHit(1, i, C.Root, At, 6000.f); }
	if (!bNetCopy) { for (int32 k = 0; k < 3 && C.Parts.Parts.Num(); ++k) { EyeCruiser::Break(C.Parts, FMath::RandRange(0, C.Parts.Parts.Num() - 1), C.Root, true); } }   // (Claude di Simo)
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), At, 1.f, 0.35f, 800000.f); }
	AEyeSurvivor::Shake(this, At, 1.f, 120000.f);
	if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(FString::Printf(TEXT("IL REATTORE E' SALTATO: %s PRECIPITA!"), CapitalName(C.Side)), 5.f, true); }
}

// ---------------------------------------------------------------------------
// (Claude di Simo) LA CORAZZATA SI GUIDA: dalla poltrona del comandante (corazzata conquistata, F).
// W/S velocita', A/D rotta, SPAZIO/CTRL quota, mouse gira la vista, CLIC bordata dove guardi, F lasci il comando.
// L'interno (dove sei seduto) segue lo scafo; la vista e' da fuori, dietro la nave.
// ---------------------------------------------------------------------------
namespace
{
	AEyeSpacePirateShip* CapitalInside(const UObject* Ctx, int32 Cap)
	{
		for (TActorIterator<AEyeSpacePirateShip> It(Ctx->GetWorld()); It; ++It)
		{
			if (!It->IsSinking() && It->IsCapital() && It->GetCapitalIndex() == Cap) { return *It; }
		}
		return nullptr;
	}
	float GCmdAge = 0.f;
}

void AEyeSkyWar::TakeCommand(int32 i, AEyeSurvivor* P)
{
	if (!P || !Capitals.IsValidIndex(i) || Capitals[i].bSinking || CapBusy(i) || Seating.IsValid()) { return; }
	FEyeCapital& C = Capitals[i];
	if (!C.bHeld) { C.bHeld = true; C.HeldPos = C.Root->GetComponentLocation(); C.HeldRot = C.Root->GetComponentRotation(); }
	// (Claude di Simo) la sovrastruttura (dritta, ferma) non segue lo scafo che gira: si toglie, torna quando lasci la guida
	if (C.bDeck) { if (AEyeSpacePirateShip* Old = CapitalInside(this, i)) { Old->Destroy(); } ClearDeck(i); }
	CommandCap = i;
	Commander = P;
	CmdSpeed = 0.f;
	CmdFire = 0.5f;
	GCmdAge = 0.f;
	P->SetRiding(true);
	P->SetView(C.HeldRot.Yaw, -10.f);
	P->ShowMessage(TEXT("LA CORAZZATA E' TUA! W/S VELOCITA', A/D ROTTA, SPAZIO/CTRL QUOTA (CTRL FINO A TERRA: DIVENTA UN CARRO ARMATO), MOUSE GUARDA, CLIC BORDATA, F LASCI"), 7.f, true);
	UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: corazzata %d guidata dal giocatore"), i);
	if (bNetCopy) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CapCommand(i, true); } }   // (Claude di Simo) chi ospita non la muove piu'
}

void AEyeSkyWar::LeaveCommand()
{
	AEyeSurvivor* P = Commander.Get();
	const int32 Cap = CommandCap;
	CommandCap = -1;
	if (EyeNet::IsClient(this) && Cap >= 0) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CapCommand(Cap, false); } }   // (Claude di Simo)
	Commander.Reset();
	CmdSpeed = 0.f;
	if (!P) { return; }
	// (Claude di Manu) si torna in plancia appena lo scafo e' dritto e il ponte e' di nuovo al suo posto (UpdateSeating)
	Seating = P;
	SeatingCap = Cap;
	SeatingT = 0.f;
	P->ShowMessage(TEXT("COMANDO LASCIATO: L'INCROCIATORE SI RADDRIZZA, TORNI IN PLANCIA"), 3.f, true);
}

void AEyeSkyWar::UpdateCommand(float Dt, FEyeCapital& C, int32 i, FVector& Pos, FRotator& Rot)
{
	AEyeSurvivor* P = Commander.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	GCmdAge += Dt;
	if (!P || P->IsDead() || !PC) { Pos = C.HeldPos; Rot = C.HeldRot; LeaveCommand(); return; }
	const bool bMenu = P->IsInMenu();
	if (!bMenu && GCmdAge > 0.5f && PC->WasInputKeyJustPressed(EKeys::F)) { Pos = C.HeldPos; Rot = C.HeldRot; LeaveCommand(); return; }
	auto Key = [&](const FKey& K) { return !bMenu && PC->IsInputKeyDown(K); };
	// la rotta: si gira piano (600 m di ferro), la velocita' sale e scende piano
	// (Claude di Simo) A TERRA E' UN CARRO ARMATO IMMENSO: piu' lento, gira di piu', segue il suolo e schiaccia i palazzi
	const bool bTank = C.Parts.Parts.Num() > 0 && C.Parts.Ground > 0.97f;
	if (bTank && !bCmdTank) { P->ShowMessage(TEXT("A TERRA: SEI UN CARRO ARMATO IMMENSO! W/S AVANTI E INDIETRO, A/D GIRI, CLIC SPARI, SPAZIO RIPARTI IN VOLO"), 6.f, true); }
	if (!bTank && bCmdTank) { P->ShowMessage(TEXT("IN VOLO: TORNA NAVE"), 3.f, true); }
	bCmdTank = bTank;
	const float Want = (Key(EKeys::W) || DbgFwd > 0.f) ? (bTank ? 2500.f : 6000.f) : ((Key(EKeys::S) || DbgFwd < 0.f) ? (bTank ? -1000.f : -1500.f) : CmdSpeed);
	CmdSpeed = FMath::FInterpConstantTo(CmdSpeed, Want, Dt, 900.f);
	C.HeldRot.Yaw += ((Key(EKeys::D) ? 1.f : 0.f) - (Key(EKeys::A) ? 1.f : 0.f) + DbgTurn) * (bTank ? 10.f : 7.f) * Dt;
	C.HeldRot.Pitch = FMath::FInterpTo(C.HeldRot.Pitch, 0.f, Dt, 1.f);
	C.HeldRot.Roll = FMath::FInterpTo(C.HeldRot.Roll, ((Key(EKeys::A) ? 1.f : 0.f) - (Key(EKeys::D) ? 1.f : 0.f)) * 3.f, Dt, 1.f);
	const FVector Old = C.HeldPos;
	C.HeldPos += FRotator(0.f, C.HeldRot.Yaw, 0.f).Vector() * CmdSpeed * Dt;
	const float Up = FMath::Clamp((Key(EKeys::SpaceBar) ? 1.f : 0.f) - (Key(EKeys::LeftControl) ? 1.f : 0.f) + DbgUp, -1.f, 1.f);
	C.HeldPos.Z += Up * (Up > 0.f ? 2500.f : 4000.f) * Dt;
	{
		// (Claude di Simo) si scende fino al suolo: sotto i 250 m escono cingoli / zampe, posata e' un carro armato
		float Slope = 0.f;
		const float Rest = CapGround(C, C.HeldPos, C.HeldRot.Yaw, &Slope) + (C.Parts.Parts.Num() ? C.Parts.GroundOff : 20000.f);
		C.HeldPos.Z = FMath::Max(C.HeldPos.Z, Rest);
		if (bTank && Up <= 0.f) { C.HeldPos.Z = FMath::FInterpTo(C.HeldPos.Z, Rest, Dt, 3.f); C.HeldRot.Pitch = FMath::FInterpTo(C.HeldRot.Pitch, Slope, Dt, 2.f); C.HeldRot.Roll = 0.f; }
		if (bTank) { CrushAhead(C, C.HeldPos, C.HeldRot, FVector::Dist2D(C.HeldPos, Old), CmdSpeed < 0.f); }
	}
	Pos = C.HeldPos;
	Rot = C.HeldRot;
	P->Teleport(Pos + Rot.RotateVector(FVector(C.DeckX, 0.f, C.DeckTop + 400.f)));   // (Claude di Manu) il ponte non c'e' mentre guidi: viaggi sul dorso
	// la vista: da fuori, dietro e sopra, gira col mouse
	const FVector CamDir = P->GetView().Vector();
	const FVector CamPos = Pos - CamDir * 110000.f + FVector(0.f, 0.f, 22000.f);
	P->SetSeatCam(true, CamPos, true, CamDir.Rotation());
	// CLIC: la bordata dove guardi (fino a 3 km): tutte le torrette insieme
	CmdFire -= Dt;
	if (CmdFire <= 0.f && (Key(EKeys::LeftMouseButton) || bDbgFire))
	{
		CmdFire = 1.6f;
		const FVector From = Pos + CamDir * 10000.f;
		FVector At = CamPos + CamDir * 300000.f;
		bool bGround = false;
		if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this))
		{
			FIntVector V; FVector Hit, N; float D = 0.f;
			if (VW->Raycast(CamPos + CamDir * 110000.f, CamDir, 300000.f, V, Hit, N, D)) { At = Hit; bGround = true; }
		}
		// l'altra corazzata sulla traiettoria
		bool bShip = false;
		const int32 Foe = EnemyCapital(i);
		if (Foe >= 0)
		{
			FEyeCapital& O = Capitals[Foe];
			const FVector OC = O.Root->GetComponentLocation();
			const float T = FVector::DotProduct(OC - CamPos, CamDir);
			if (T > 0.f && FVector::Dist(CamPos + CamDir * T, OC) < 30000.f && (!bGround || T < FVector::Dist(CamPos, At)))
			{
				At = CamPos + CamDir * T;
				bShip = true;
				if (UEyeBlockMesh* OM = EyeBlocks::MeshOf(O.Root)) { OM->Blast(At, 1400.f, false); }
				SendHit(1, Foe, O.Root, At, 1400.f);
				O.HP -= 9.f;   // la bordata di un altro incrociatore pesa
				if (O.HP <= 0.f) { BlowCapital(Foe); P->ShowMessage(FString::Printf(TEXT("%s ABBATTUTO!"), CapitalName(O.Side)), 4.f, true); }
			}
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			const FTransform Me = C.Root->GetComponentTransform();
			for (int32 k = 0; k < FMath::Min(6, C.Guns.Num()); ++k)
			{
				CapitalShot(C, Me.TransformPosition(C.Guns[FMath::RandRange(0, C.Guns.Num() - 1)]), At + FMath::VRand() * 800.f, 600.f);
			}
			FX->Fireball(At, 1500.f);
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("naval_gun"), 0.9f, 0.6f); }
		if (bGround && !bShip) { if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { VW->Detonate(At, 900.f, 400.f, P); } }
	}
}

// (Claude di Simo) LE CORAZZATE SONO SOLIDE: ogni pezzo dello scafo (scatole, cilindri, coni, sfere) spinge fuori la sfera
bool AEyeSkyWar::PushHull(FVector& Center, float Radius, int32 Skip) const
{
	bool bPushed = false;
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		if (i == Skip || !C.Root || !C.Root->IsVisible()) { continue; }
		if (FVector::DistSquared(C.Root->GetComponentLocation(), Center) > FMath::Square(45000.f + Radius)) { continue; }
		bPushed |= EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(C.Root), Center, Radius);   // i cubetti: dove l'hai bucata si passa
		bPushed |= EyeCruiser::Push(C.Parts, Center, Radius);   // i pezzi di Blender, con la loro forma vera
	}
	for (const FEyeLander& Ld : Landers)
	{
		if (Ld.State == 0 || !Ld.Root || FVector::DistSquared(Ld.Root->GetComponentLocation(), Center) > FMath::Square(12000.f + Radius)) { continue; }
		bPushed |= EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(Ld.Root), Center, Radius);   // anche le navi da sbarco
	}
	// (Claude di Manu) e i caccia: quelli in volo e quelli caduti (prima si passava attraverso)
	for (const FEyeFighter& F : Fighters)
	{
		if (F.Respawn > 0.f || !F.Root || FVector::DistSquared(F.Pos, Center) > FMath::Square(2800.f + Radius)) { continue; }
		bPushed |= EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(F.Root), Center, Radius);
	}
	for (const FSkyWreck& Wr : Wrecks)
	{
		if (Wr.Dead > 0.f || !Wr.Root || FVector::DistSquared(Wr.Root->GetComponentLocation(), Center) > FMath::Square(2800.f + Radius)) { continue; }
		bPushed |= EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(Wr.Root), Center, Radius);
	}
	return bPushed;
}

bool AEyeSkyWar::CallCruiser(int32 Faction, const FVector& Over)
{
	// (Manu) l'incrociatore della fazione viene sopra la citta': 400-500 m sopra i tetti, ci resta due minuti
	const int32 i = CapitalOf(Faction);
	if (!Capitals.IsValidIndex(i) || !Capitals[i].Root || Capitals[i].bSinking) { return false; }
	FEyeCapital& C = Capitals[i];
	float G = Over.Z;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { G = FMath::Max(G, TerrainZ(W, Over)); }
	C.CallPos = FVector(Over.X, Over.Y, G + 42000.f + Faction * 4000.f);
	C.CallT = 120.f;
	C.CallFire = 4.f;
	C.bAutoSent = false;
	C.bHeld = false;
	if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && FVector::Dist2D(Me->GetActorLocation(), Over) < 120000.f)
	{
		Me->ShowMessage(FString::Printf(TEXT("%s DEI %s ARRIVA SOPRA LA CITTA'!"), CapitalName(Faction), EyeConquest::SideName(Faction)), 4.f, true);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(Faction == 0 ? TEXT("naval_gun") : TEXT("celestial_beam"), C.CallPos, 1.f, 0.3f, 600000.f); }
	return true;
}

const TCHAR* AEyeSkyWar::CapitalName(int32 Side)
{
	switch (Side)
	{
	case 0: return TEXT("L'INCROCIATORE ROSSO");
	case 1: return TEXT("L'ANGELO GIGANTE");
	case 2: return TEXT("LA BALENA INFINITA");
	default: return TEXT("L'INCROCIATORE");
	}
}

int32 AEyeSkyWar::EnemyCapital(int32 i) const
{
	if (!Capitals.IsValidIndex(i) || !Capitals[i].Root) { return -1; }
	const FVector P = Capitals[i].Root->GetComponentLocation();
	int32 Best = -1;
	float BestD = 1e20f;
	for (int32 j = 0; j < Capitals.Num(); ++j)
	{
		const FEyeCapital& O = Capitals[j];
		if (j == i || !O.Root || O.bSinking || O.Side == Capitals[i].Side) { continue; }
		const float D = FVector::DistSquared(O.Root->GetComponentLocation(), P);
		if (D < BestD) { BestD = D; Best = j; }
	}
	return Best;
}

// ---------------------------------------------------------------------------
// (Claude di Manu) GLI INCROCIATORI SI DISTRUGGONO: i colpi (bordate dell'altra flotta, armi, cannoni delle navi,
// esplosioni) bucano lo scafo e tolgono vita; a zero precipita e dopo un po' ne arriva un altro.
// ---------------------------------------------------------------------------
void AEyeSkyWar::HurtCapital(int32 i, const FVector& At, float Radius, float Damage)
{
	if (!Capitals.IsValidIndex(i)) { return; }
	FEyeCapital& C = Capitals[i];
	if (!C.Root || C.bSinking) { return; }
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	const float Hole = Radius * 0.6f;   // (Claude di Manu) la corazza: il buco e' piu' piccolo dello scoppio
	if (M) { M->Blast(At, Hole, true); }
	SendHit(1, i, C.Root, At, Hole);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At, 2, 2000.f, FLinearColor(0.05f, 0.04f, 0.035f), 10.f, 200.f); }
	// (Claude di Simo) i pezzi vicini al colpo (torrette, motori, ponte, ali...): finita la vita saltano e cadono
	if (!bNetCopy) { const TArray<int32> Broken = EyeCruiser::Hit(C.Parts, C.Root, At, Radius, Damage * (bAIShot ? 0.35f : 0.7f)); if (Broken.Num()) { OnPartsBroken(i, Broken); if (C.bSinking) { return; } } }
	C.HP -= Damage;
	SinkIfDone(i, At);
}

void AEyeSkyWar::ShootCapital(int32 i, const FVector& At, float Damage)
{
	if (!Capitals.IsValidIndex(i)) { return; }
	FEyeCapital& C = Capitals[i];
	if (!C.Root || C.bSinking) { return; }
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	// prima il pezzo: se il colpo tocca una torretta o un motore lo prende lui (0,1 a colpo di pistola, le torrette hanno 4)
	const TArray<int32> Broken = EyeCruiser::Hit(C.Parts, C.Root, At, 20.f, Damage / 1100.f);
	if (Broken.Num()) { OnPartsBroken(i, Broken); if (C.bSinking) { return; } }
	FVector Cell;
	if (!M || M->HitCell(At, Damage, M->CellTough() * 1.8f, true, Cell) != 1) { return; }
	// staccato: lo stesso cubo sparisce anche agli altri (il raggio piccolo prende solo lui)
	SendHit(1, i, C.Root, Cell, M->PieceSize() * 0.4f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), Cell, 0.8f, FMath::FRandRange(0.6f, 0.8f), 30000.f); }
	C.HP -= 0.02f;   // un pezzo da 1 m: a fucilate non lo butti giu' da solo
	SinkIfDone(i, At);
}

void AEyeSkyWar::SinkIfDone(int32 i, const FVector& At)
{
	FEyeCapital& C = Capitals[i];
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	// (Manu) molto piu' resistenti: cadono a vita finita o quando resta meno del 40% dello scafo (prima 65%)
	if (C.HP <= 0.f || (M && M->Intact() < 0.4f))
	{
		C.HP = 0.f;
		C.bSinking = true;
		C.SinkT = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s abbattuto"), CapitalName(C.Side));
		if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && FVector::Dist(Me->GetActorLocation(), At) < 600000.f) { Me->ShowMessage(FString::Printf(TEXT("%s PRECIPITA!"), CapitalName(C.Side)), 4.f, true); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), At, 1.f, 0.4f, 600000.f); }
	}
}

void AEyeSkyWar::OnExplosion(const FVector& At, float Radius)
{
	// granate, razzi, colpi dei carri e del gundam, cannonate: se scoppiano sullo scafo lo bucano (TakeShot: anche in rete)
	if (bCrashing) { return; }   // (Claude di Manu) i crateri dello schianto non smontano il relitto che li fa
	bool bTouch = Capitals.Num() > 0 && FindCapitalNear(At, Radius + 1500.f) >= 0;
	for (const FEyeCapital& C : Capitals) { bTouch |= C.bSinking && C.Root && C.Hull.ExpandBy(1500.f + Radius).IsInside(C.Root->GetComponentTransform().InverseTransformPositionNoScale(At)); }
	// (Claude di Manu) e anche su un caccia (in volo o caduto) o una nave da sbarco
	auto Touches = [&](const USceneComponent* Root, float Far)
	{
		if (bTouch || !Root || FVector::DistSquared(Root->GetComponentLocation(), At) > FMath::Square(Far + Radius)) { return; }
		FVector C = At;
		bTouch = EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(Root), C, FMath::Min(Radius, 400.f));
	};
	for (const FSkyWreck& Wr : Wrecks) { if (Wr.Dead <= 0.f) { Touches(Wr.Root, 3000.f); } }
	for (const FEyeFighter& F : Fighters) { if (F.Respawn <= 0.f && !F.bFalling) { Touches(F.Root, 3000.f); } }
	for (const FEyeLander& L : Landers) { if (L.State != 0) { Touches(L.Root, 9000.f); } }
	if (!bTouch) { return; }
	const bool bBig = Radius >= 250.f;
	TakeShot(At, bBig, bBig ? Radius : 400.f);   // una granata piccola: come un colpo forte su un cubo solo
}

void AEyeSkyWar::Ram(const FVector& At, float Into)
{
	// SPEZZARLO CON LA NAVE: piu' forte sbatti, piu' grosso il pezzo che salta (una volta ogni 0,3 s)
	static float LastT = -1.f;
	if (Into < 1200.f || Time - LastT < 0.3f) { return; }
	const int32 Ci = FindCapitalNear(At, 3000.f);
	if (Ci < 0) { return; }
	LastT = Time;
	if (bNetCopy) { if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_SkyShot(At, true, FMath::Clamp(Into * 0.4f, 600.f, 2200.f)); } return; }
	HurtCapital(Ci, At, FMath::Clamp(Into * 0.4f, 600.f, 2200.f), Into > 3000.f ? 1.f : 0.3f);
}

bool AEyeSkyWar::BombardBelow(FEyeCapital& C, const FVector& Over)
{
	if (!C.Root) { return false; }
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	const int32 City = EyeConquest::CityAt(this, Over, 30000.f);
	FVector Target = FVector::ZeroVector;
	bool bFound = false;
	if (L && City >= 0)
	{
		const EyeConquest::FCityInfo& CI = L->Cities[City];
		TArray<int32> Foes;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (EyeConquest::PointOwner(this, p) != C.Side && EyeConquest::BarracksHP(this, p) > 0) { Foes.Add(p); } }
		if (Foes.Num() > 0 && FMath::FRand() < 0.6f) { Target = L->Points[Foes[FMath::RandRange(0, Foes.Num() - 1)]].BarracksFeet(); bFound = true; }
		else if (const AEyeHorde* Hd = AEyeHorde::Get(this))
		{
			for (int32 s = 0; s < EyeConquest::Sides && !bFound; ++s)
			{
				const int32 Foe = (C.Side + 1 + s) % EyeConquest::Sides;
				if (Foe != C.Side && Hd->NearestUnit(CI.Center(), Foe, Target) && FVector::Dist2D(Target, CI.Center()) < CI.Radius() + 5000.f) { bFound = true; }
			}
		}
	}
	if (!bFound) { return false; }
	const FVector From = C.Root->GetComponentTransform().TransformPosition(C.Guns.Num() ? C.Guns[FMath::RandRange(0, C.Guns.Num() - 1)] : FVector::ZeroVector);
	if (AEyeHorde* Hd = AEyeHorde::Get(this, true)) { Hd->PlaySupport(1, From, Target, C.Side, false); }
	if (AEyeNetState* NS = AEyeNetState::Get(this); NS && EyeNet::IsNet(this)) { NS->Multicast_Support(1, From, Target, (uint8)C.Side); }
	for (int32 k = 0; k < 3; ++k) { CapitalShot(C, From, Target + FMath::VRand() * 1500.f, 900.f); }
	return true;
}

void AEyeSkyWar::CapitalShot(const FEyeCapital& C, const FVector& From, const FVector& To, float Width)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	if (C.Side == 0)
	{
		// i SEGUACI: CANNONATE DI FUOCO. Vampa e fumo alla bocca, il proiettile rosso che vola, la palla di fuoco dove arriva
		FX->Shell(From, To, FLinearColor(1.f, 0.28f, 0.05f), 60000.f, Width * 1.3f);
		FX->Flash(From, FLinearColor(1.f, 0.45f, 0.1f), 30.f, 5000.f, 0.15f);
		FX->Smoke(From, 2, Width * 4.f, FLinearColor(0.12f, 0.1f, 0.09f), 6.f, 120.f);
		FX->Fireball(To, FMath::Max(1200.f, Width * 3.f));
	}
	else if (C.Side == 1)
	{
		// i FEDELI, l'angelo: LANCE DI LUCE DORATA, sottili e dritte, con il lampo bianco in punta
		FX->Lance(From, To, FLinearColor(1.f, 0.6f, 0.12f), Width * 0.9f, 0.3f);
		FX->Flash(From, FLinearColor(1.f, 0.85f, 0.4f), 40.f, 6000.f, 0.25f);
		FX->Flash(To, FLinearColor(1.f, 0.95f, 0.7f), 50.f, 7000.f, 0.3f);
	}
	else
	{
		// la balena: i RAGGI VERDI DAGLI OCCHI, larghi, che restano accesi un attimo
		FX->Lance(From, To, FLinearColor(0.14f, 1.f, 0.08f), Width * 1.7f, 0.55f);
		FX->Flash(From, FLinearColor(0.4f, 1.f, 0.3f), 60.f, 9000.f, 0.4f);
	}
}

// -EyeIncrociatoriTest: i tre incrociatori visti da vicino (foto), i caccia che escono dagli hangar, la chiamata sopra la citta'
void AEyeSkyWar::CruiserTest(float Dt, AEyeSurvivor* Me)
{
	CruiserTestT += Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	static TWeakObjectPtr<ACameraActor> TestCam;
	auto Cam = [this, PC](const FVector& From, const FVector& At)
	{
		if (!TestCam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; TestCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		if (TestCam.IsValid() && PC) { TestCam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC->GetViewTarget() != TestCam.Get()) { PC->SetViewTarget(TestCam.Get()); } }
	};
	auto Shot = [](const FString& N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	if (CruiserTestT < 10.f) { return; }
	if (CruiserTestStep == 0 && PC && PC->InputEnabled()) { PC->DisableInput(PC); }   // le prove: niente mouse e tastiera
	const int32 Step = CruiserTestStep;
	const float T = CruiserTestT - 10.f;
	// 0..2: un incrociatore alla volta, di fianco e da tre quarti davanti
	const int32 Ci = FMath::Clamp((int32)(T / 6.f), 0, 2);
	if (T < 18.f && Capitals.IsValidIndex(Ci) && Capitals[Ci].Root)
	{
		const FEyeCapital& C = Capitals[Ci];
		const FTransform X = C.Root->GetComponentTransform();
		const float Len = C.Hull.GetSize().X;
		const float Ph = FMath::Fmod(T, 6.f);
		const FVector Ctr = X.TransformPosition(C.Hull.GetCenter());
		const FVector Eye = Ph < 3.f ? X.TransformPosition(C.Hull.GetCenter() + FVector(Len * 0.1f, -Len * 0.6f, Len * 0.15f)) : X.TransformPosition(FVector(C.Hull.Max.X + Len * 0.3f, -Len * 0.35f, Len * 0.08f));
		Cam(Eye, Ctr);
		const int32 Want = Ci * 2 + (Ph < 3.f ? 0 : 1);
		if (Step == Want && FMath::Fmod(Ph, 3.f) > 2.2f)
		{
			Shot(FString::Printf(TEXT("EyeCruiser_%d_%s"), Ci, Ph < 3.f ? TEXT("fianco") : TEXT("prua")));
			UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: %s, cubetti %d, hangar %d, cannoni %d"), CapitalName(C.Side), EyeBlocks::MeshOf(C.Root) ? EyeBlocks::MeshOf(C.Root)->NumCells() : -1, C.Hangars.Num(), C.Guns.Num());
			++CruiserTestStep;
		}
		return;
	}
	// 6: i caccia che escono dall'hangar della balena
	if (Step == 6)
	{
		const int32 W = CapitalOf(2);
		int32 Launched = 0;
		for (FEyeFighter& F : Fighters) { if (F.Side == 2) { SpawnFighterAt(F, BattleCenter); ++Launched; } }
		if (Capitals.IsValidIndex(W))
		{
			const FTransform X = Capitals[W].Root->GetComponentTransform();
			const FVector H = X.TransformPosition(Capitals[W].Hangars[0]);
			Cam(H + X.TransformVectorNoScale(FVector(-12000.f, -26000.f, -9000.f)), H + X.TransformVectorNoScale(FVector(8000.f, 0.f, -6000.f)));
		}
		UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: caccia della balena lanciati %d"), Launched);
		++CruiserTestStep;
		CruiserTestT = 28.f;
		return;
	}
	if (Step == 7 && T > 18.6f) { Shot(TEXT("EyeCruiser_hangar")); ++CruiserTestStep; return; }
	// 8: la chiamata sopra di te (tutti e tre, uno dopo l'altro) e la vista da terra
	if (Step == 8)
	{
		for (int32 f = 0; f < 3; ++f) { CallCruiser(f, Me->GetActorLocation() + FVector(f * 30000.f - 30000.f, 20000.f, 0.f)); }
		for (FEyeCapital& C : Capitals) { C.CallBlend = 0.98f; }
		if (PC) { PC->SetViewTarget(Me); }
		++CruiserTestStep;
		return;
	}
	if (Step == 9 && T > 22.f)
	{
		Me->SetView(90.f, 38.f);
		Cam(Me->GetEye(), Me->GetEye() + FRotator(38.f, 90.f, 0.f).Vector() * 1000.f);
		if (T > 23.f) { Shot(TEXT("EyeCruiser_chiamati")); ++CruiserTestStep; }
		return;
	}
	// (Claude di Simo) 10: i pezzi saltano (due torrette e un'ala dell'incrociatore rosso) e cadono
	if (Step == 10 && T > 26.f)
	{
		FEyeCapital& C = Capitals[0];
		int32 Hits = 0;
		for (int32 p = 0; p < C.Parts.Parts.Num() && Hits < 3; ++p)
		{
			const EyeCruiser::FPart& Pt = C.Parts.Parts[p];
			if (Pt.bGone || !Pt.C || (Pt.Kind != EyeCruiser::EPart::Turret && Pt.Kind != EyeCruiser::EPart::Wing)) { continue; }
			const FVector At = Pt.C->Bounds.Origin;
			for (int32 k = 0; k < 60 && !Pt.bGone; ++k) { HurtCapital(0, At, 1600.f, 1.5f); }
			++Hits;
		}
		C.HP = EyeCapitalTough::Hull;
		UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: colpiti %d pezzi, ne restano %d su %d, cannoni %d"), Hits, GetCapitalParts(0, true), GetCapitalParts(0, false), C.Guns.Num());
		++CruiserTestStep;
		return;
	}
	if (Step == 11 && T > 27.5f)
	{
		const FEyeCapital& C = Capitals[0];
		const FTransform X = C.Root->GetComponentTransform();
		Cam(X.TransformPosition(FVector(6000.f, -60000.f, 15000.f)), X.TransformPosition(FVector(-2000.f, 0.f, -6000.f)));
		if (T > 29.f) { Shot(TEXT("EyeCruiser_rotto")); ++CruiserTestStep; }
		return;
	}
	// 12..14: chiamati sopra di te, atterrano e diventano CARRI ARMATI: uno per uno da terra, di fianco
	if (Step >= 12 && Step <= 14 && T > 52.f + (Step - 12) * 3.f)
	{
		const int32 Ci2 = Step - 12;
		const FEyeCapital& C = Capitals[Ci2];
		const FTransform X = C.Root->GetComponentTransform();
		const float Len = C.Hull.GetSize().X;
		Cam(X.TransformPosition(FVector(Len * 0.2f, -Len * 0.55f, -C.Parts.GroundOff + 3000.f)), X.TransformPosition(FVector(0.f, 0.f, -C.Parts.GroundOff * 0.5f)));
		if (T > 53.5f + (Step - 12) * 3.f)
		{
			Shot(FString::Printf(TEXT("EyeCruiser_carro_%d"), Ci2));
			UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: %s a terra %.2f, quota %.0f m sopra il suolo"), CapitalName(C.Side), C.Parts.Ground, (X.GetLocation().Z - CapGround(C, X.GetLocation(), X.Rotator().Yaw)) / 100.f);
			++CruiserTestStep;
		}
		return;
	}
	// 15..17: (Claude di Simo) lo guidi tu: il primo incrociatore non abbattuto, giu' fino a terra, poi avanti da carro armato
	if (Step == 15 && T > 62.f)
	{
		for (int32 c = 0; c < Capitals.Num(); ++c) { if (!Capitals[c].bSinking) { TakeCommand(c, Me); break; } }
		DebugCommandUp(-1.f);
		UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: guido l'incrociatore %d"), CommandCap);
		++CruiserTestStep;
		return;
	}
	if (Step == 16 && (T > 90.f || (CommandCap >= 0 && Capitals[CommandCap].Parts.Ground > 0.97f)))
	{
		DebugCommandUp(0.f);
		DebugCommandInput(1.f, 0.3f, false);
		UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: a terra (%.2f) a %.0f s, avanti"), CommandCap >= 0 ? Capitals[CommandCap].Parts.Ground : -1.f, T);
		CruiserTestT2 = T;
		++CruiserTestStep;
		return;
	}
	if (Step == 17 && T > CruiserTestT2 + 12.f)
	{
		if (PC) { PC->SetViewTarget(Me); }
		Shot(TEXT("EyeCruiser_guida_carro"));
		UE_LOG(LogTemp, Display, TEXT("EyeIncrociatoriTest: carro guidato, a terra %.2f, velocita' %.0f"), CommandCap >= 0 ? Capitals[CommandCap].Parts.Ground : -1.f, CmdSpeed);
		++CruiserTestStep;
		return;
	}
	if (Step == 18 && T > CruiserTestT2 + 14.f) { DebugCommandInput(0.f, 0.f, false); LeaveCommand(); FPlatformMisc::RequestExit(false); }
}

// ---------------------------------------------------------------------------
// (Claude di Simo) LA GUERRA NEL CIELO IN RETE: chi ospita la muove e la pubblica (AEyeNetState::Sky); chi e' entrato,
// vicino al centro della battaglia, mette incrociatori, caccia e navi da sbarco dove dice la rete. I buchi: Multicast_SkyHit.
// ---------------------------------------------------------------------------
void AEyeSkyWar::PublishNet()
{
	if (!EyeNet::IsNet(this) || EyeNet::IsClient(this)) { return; }
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	FEyeNetSky& N = NS->Sky;
	N.bOn = true;
	N.Center = BattleCenter;
	const int32 MyId = EyeNet::LocalPlayerId(this);
	N.Caps.SetNum(Capitals.Num());
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		FEyeNetSkyCap& X = N.Caps[i];
		if (C.Root) { X.Pos = C.Root->GetComponentLocation(); X.Rot = C.Root->GetComponentRotation(); }
		X.Flags = (C.bSinking ? 1 : 0) | (C.bCrashed ? 2 : 0);
		X.SinkT = C.SinkT;
		X.CargoSent = C.Sent;
		X.DeckDamage = C.DeckDamage;
		X.CoreHP = C.CoreHP;
		X.bDropping = C.bSortie;
		X.Capsule = C.bSortie && C.DropDuration > 0.f && C.Capsule ? C.Capsule->GetComponentLocation() : FVector::ZeroVector;
		X.Commander = (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0) ? RemoteCmd[i] : (CommandCap == i ? MyId : -1);
		X.Parts = (int32)EyeCruiser::GoneMask(C.Parts);   // (Claude di Simo)
	}
	N.Fighters.SetNum(Fighters.Num());
	for (int32 i = 0; i < Fighters.Num(); ++i)
	{
		const FEyeFighter& F = Fighters[i];
		FEyeNetSkyFighter& X = N.Fighters[i];
		X.Pos = F.Pos;
		X.Vel = F.bFalling ? F.FallVel : F.Dir * F.Speed;
		X.Flags = (F.bFalling ? 1 : 0) | (F.Respawn > 0.f ? 2 : 0);
		X.Roll = (int8)FMath::Clamp(FMath::RoundToInt(F.Roll / 2.f), -127, 127);
	}
	N.Landers.SetNum(Landers.Num());
	for (int32 i = 0; i < Landers.Num(); ++i)
	{
		const FEyeLander& L = Landers[i];
		FEyeNetSkyLander& X = N.Landers[i];
		X.State = (uint8)L.State;
		X.Pos = L.Pos;
		X.Yaw = L.Yaw;
		X.Tilt = L.Root ? -L.Root->GetComponentRotation().Pitch : 0.f;
	}
}

void AEyeSkyWar::ClientSync(float Dt, const FVector& PlayerPos)
{
	const AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS) { return; }
	const FEyeNetSky& N = NS->Sky;
	BattleCenter = N.Center;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	PrevCap.SetNumZeroed(Capitals.Num());
	PrevFighter.SetNumZeroed(Fighters.Num());
	// gli incrociatori
	for (int32 i = 0; i < Capitals.Num() && i < N.Caps.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		const FEyeNetSkyCap& X = N.Caps[i];
		if (!C.Root) { continue; }
		C.Sent = X.CargoSent;
		if (C.DeckDamage != X.DeckDamage) { C.DeckDamage = X.DeckDamage; ++C.DeckRevision; }
		C.CoreHP = X.CoreHP;
		C.bSortie = X.bDropping;
		ShowCapsule(C, X.bDropping && !X.Capsule.IsZero(), X.Capsule);
		EyeCruiser::ApplyMask(C.Parts, (uint32)X.Parts, C.Root);   // (Claude di Simo) i pezzi saltati da chi ospita
		if (C.Parts.Parts.Num()) { C.Guns.Reset(); EyeCruiser::Guns(C.Parts, C.Guns); }
		if (CommandCap == i && !C.bSinking && !(X.Flags & 1))
		{
			// lo guido io: lo muovo qui e lo mando a chi ospita
			FVector Pos = C.Root->GetComponentLocation();
			FRotator Rot = C.Root->GetComponentRotation();
			UpdateCommand(Dt, C, i, Pos, Rot);
			MoveCapital(i, Pos, Rot);
			CmdSendT -= Dt;
			if (CmdSendT <= 0.f && CommandCap == i) { CmdSendT = 0.05f; if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_CapMove(i, Pos, Rot); } }
			PrevCap[i] = X.Flags;
			continue;
		}
		if (CommandCap == i && (X.Flags & 1)) { LeaveCommand(); }
		const bool bSink = (X.Flags & 1) != 0;
		if (bSink && !(PrevCap[i] & 1))
		{
			C.bSinking = true;
			if (Me && FVector::Dist(Me->GetActorLocation(), C.Root->GetComponentLocation()) < 600000.f) { Me->ShowMessage(FString::Printf(TEXT("%s PRECIPITA!"), CapitalName(C.Side)), 4.f, true); }
			if (S) { S->PlayFar(TEXT("explosion_far"), C.Root->GetComponentLocation(), 1.f, 0.4f, 600000.f); }
		}
		if (!bSink && (PrevCap[i] & 1))
		{
			C.bSinking = false; C.bCrashed = false; C.HP = EyeCapitalTough::Hull;
			if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root)) { M->Restore(); }
			C.bDeck = false; C.DeckCarved.Empty();
		}
		if ((X.Flags & 2) && !(PrevCap[i] & 2))
		{
			C.bCrashed = true;
			const FVector Fw = FRotator(0.f, X.Rot.Yaw, 0.f).Vector();
			if (FX) { for (int32 k = 0; k < 8; ++k) { FX->Fireball(FVector(X.Pos) + Fw * FMath::FRandRange(-28000.f, 28000.f), 4000.f); } }
			AEyeSurvivor::Shake(this, X.Pos, 1.f, 120000.f);
		}
		C.SinkT = X.SinkT;
		PrevCap[i] = X.Flags;
		const FVector P0 = C.Root->GetComponentLocation();
		const bool bJump = FVector::Dist(P0, X.Pos) > 50000.f;
		const FVector P = bJump ? FVector(X.Pos) : FMath::VInterpTo(P0, X.Pos, Dt, 3.f);
		const FRotator R = bJump ? X.Rot : FMath::RInterpTo(C.Root->GetComponentRotation(), X.Rot, Dt, 3.f);
		MoveCapital(i, P, R);
		if (bSink)
		{
			if (FX && FMath::FRand() < Dt * 6.f)
			{
				const FVector Fire = C.Root->GetComponentTransform().TransformPosition(FVector(FMath::FRandRange(-25000.f, 25000.f), FMath::FRandRange(-3000.f, 3000.f), 2000.f));
				FX->Fireball(Fire, 2500.f);
				FX->Smoke(Fire, 3, 5000.f, FLinearColor(0.04f, 0.035f, 0.03f), 20.f, 400.f);
			}
			continue;
		}
		// le bordate (solo da vedere: i buchi veri li manda chi ospita)
		C.FireTimer -= Dt;
		const int32 Foe = EnemyCapital(i);
		if (C.FireTimer > 0.f || Foe < 0 || C.Guns.Num() == 0 || !Capitals[Foe].Root) { continue; }
		C.FireTimer = FMath::FRandRange(1.2f, 3.5f);
		const FEyeCapital& O = Capitals[Foe];
		const FTransform MeX = C.Root->GetComponentTransform();
		const FTransform Them = O.Root->GetComponentTransform();
		const float W2 = FMath::Clamp(FVector::Dist(MeX.GetLocation(), PlayerPos) * 0.004f, 120.f, 900.f);
		for (int32 k = FMath::RandRange(3, 7); k > 0 && FX; --k)
		{
			const FVector From = MeX.TransformPosition(C.Guns[FMath::RandRange(0, C.Guns.Num() - 1)]);
			const FVector To = Them.TransformPosition(FVector(FMath::FRandRange(O.Hull.Min.X * 0.8f, O.Hull.Max.X * 0.8f), FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-2000.f, 3000.f)));
			CapitalShot(C, From, To, W2);
		}
		if (S) { S->PlayFar(EyeImpact::ShipShot(C.Side, true), MeX.GetLocation(), 0.8f, C.Side == 2 ? FMath::FRandRange(0.35f, 0.45f) : FMath::FRandRange(0.5f, 0.7f), 400000.f); }
	}
	// i caccia
	for (int32 i = 0; i < Fighters.Num() && i < N.Fighters.Num(); ++i)
	{
		FEyeFighter& F = Fighters[i];
		const FEyeNetSkyFighter& X = N.Fighters[i];
		const uint8 Was = PrevFighter[i];
		PrevFighter[i] = X.Flags;
		if (!F.Root) { continue; }
		if (X.Flags & 2)
		{
			if (!(Was & 2))
			{
				// schiantato (o rientrato alla base)
				if ((Was & 1) && FX) { FX->Fireball(F.Pos, 1500.f); FX->Smoke(F.Pos + FVector(0, 0, 1500.f), 6, 4000.f, FLinearColor(0.05f, 0.04f, 0.04f), 14.f, 300.f); }
				if ((Was & 1) && S) { S->PlayFar(TEXT("explosion_far"), F.Pos, 1.f, FMath::FRandRange(0.6f, 0.85f)); }
				if (Was & 1) { LayWreck(F); }   // (Claude di Manu) il caduto resta a terra anche per chi e' entrato
				F.Root->SetVisibility(false, true);
			}
			F.Respawn = 1.f;
			continue;
		}
		if (Was & 2)
		{
			F.Root->SetVisibility(true, true);
			EyeSkyCraft::Fix(F.Craft);
			if (UEyeBlockMesh* M = EyeBlocks::MeshOf(F.Root); M && M->Intact() < 0.999f) { M->Restore(); }
			F.Pos = X.Pos;
		}
		F.Respawn = 0.f;
		if ((X.Flags & 1) && !F.bFalling && FX) { FX->Fireball(F.Pos, 900.f); }
		F.bFalling = (X.Flags & 1) != 0;
		const FVector V = X.Vel;
		F.Pos = FMath::VInterpTo(F.Pos + V * Dt, X.Pos, Dt, 4.f);
		if (FVector::DistSquared(F.Pos, X.Pos) > FMath::Square(20000.f)) { F.Pos = X.Pos; }
		if (!V.IsNearlyZero()) { F.Dir = V.GetSafeNormal(); }
		F.Roll = X.Roll * 2.f;
		if (F.bFalling)
		{
			F.FallSpin += Dt * 400.f;
			F.SmokeTimer -= Dt;
			if (FX && F.SmokeTimer <= 0.f)
			{
				F.SmokeTimer = 0.05f;
				const float Sz = FMath::Clamp(FVector::Dist(F.Pos, PlayerPos) * 0.012f, 300.f, 1600.f);
				FX->Smoke(F.Pos, 1, Sz, FLinearColor(0.04f, 0.035f, 0.03f), 9.f, 120.f);
			}
		}
		F.Root->SetWorldLocationAndRotation(F.Pos, F.Dir.Rotation() + FRotator(0.f, 0.f, F.bFalling ? F.FallSpin : F.Roll));
	}
	// le navi da sbarco
	for (int32 i = 0; i < Landers.Num() && i < N.Landers.Num(); ++i)
	{
		FEyeLander& L = Landers[i];
		const FEyeNetSkyLander& X = N.Landers[i];
		if (!L.Root) { continue; }
		if (X.State == 0)
		{
			if (L.State != 0) { L.Root->SetVisibility(false, true); }
			L.State = 0;
			continue;
		}
		if (L.State == 0)
		{
			EyeSkyCraft::Fix(L.Craft);
			L.Root->SetVisibility(true, true);
			if (L.Beam) { L.Beam->SetVisibility(false, true); }
			if (UEyeBlockMesh* M = EyeBlocks::MeshOf(L.Root); M && M->Intact() < 0.999f) { M->Restore(); }
			L.Pos = X.Pos;
			if (Me && FVector::Dist2D(Me->GetActorLocation(), X.Pos) < 40000.f) { Me->ShowMessage(L.Side == 2 ? TEXT("UNA NAVE FNORD SCENDE DALL'ORBITA") : L.Side ? TEXT("UNA NAVE CELESTE SCENDE DALL'ORBITA") : TEXT("UNA NAVE DA SBARCO SCENDE DALL'ORBITA"), 4.f, true); }
		}
		L.State = X.State;
		L.Pos = FMath::VInterpTo(L.Pos, X.Pos, Dt, 5.f);
		L.Yaw = X.Yaw;
		L.Root->SetWorldLocationAndRotation(L.Pos, FRotator(-X.Tilt, X.Yaw, FMath::Sin(Time * 0.6f) * 1.2f));
	}
}

void AEyeSkyWar::SendHit(uint8 Kind, int32 Idx, const USceneComponent* Root, const FVector& At, float Radius)
{
	if (!Root || !EyeNet::IsNet(this) || EyeNet::IsClient(this)) { return; }
	if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_SkyHit(Kind, Idx, Root->GetComponentTransform().InverseTransformPosition(At), Radius); }
	if (Kind == 1)
	{
		// (Claude di Simo) tenuto da parte per chi entra dopo
		FEyeNetHole& H = Holes.AddDefaulted_GetRef();
		H.Idx = (int16)Idx;
		H.Radius = (uint16)FMath::Clamp(FMath::RoundToInt(Radius), 1, 65535);
		H.Local = Root->GetComponentTransform().InverseTransformPosition(At);
		if (Holes.Num() > 1500) { Holes.RemoveAt(0, 100); }   // (Claude di Manu) ora un buco e' anche un cubo solo
	}
}

void AEyeSkyWar::NetHit(uint8 Kind, int32 Idx, const FVector& Local, float Radius)
{
	if (!bNetCopy) { return; }
	if (Kind == 3)   // (Claude di Manu) un caccia caduto: l'ultimo di quel posto nella fila
	{
		for (int32 i = Wrecks.Num() - 1; i >= 0; --i)
		{
			FSkyWreck& Wr = Wrecks[i];
			if (Wr.Src != Idx || Wr.Dead > 0.f || !Wr.Root) { continue; }
			if (Radius >= 3000.f) { BlowWreck(Wr, false); }
			else { CraftHit(0, Wr.Craft, EyeBlocks::MeshOf(Wr.Root), Wr.Root->GetComponentTransform().TransformPosition(Local), Radius, FVector::ZeroVector); }
			return;
		}
		return;
	}
	const USceneComponent* Root = Kind == 0 ? (Fighters.IsValidIndex(Idx) ? Fighters[Idx].Root : nullptr)
		: (Kind == 1 ? (Capitals.IsValidIndex(Idx) ? Capitals[Idx].Root : nullptr) : (Landers.IsValidIndex(Idx) ? Landers[Idx].Root : nullptr));
	if (!Root) { return; }
	const FVector At = Root->GetComponentTransform().TransformPosition(Local);
	UEyeBlockMesh* M = EyeBlocks::MeshOf(Root);
	// (Claude di Simo) gli stessi pezzi saltano anche qui
	if (Kind == 0) { CraftHit(0, Fighters[Idx].Craft, M, At, Radius, Fighters[Idx].Dir * Fighters[Idx].Speed * 0.6f); }
	else if (Kind == 2 && Radius >= 3000.f) { if (M) { M->Blast(At, Radius, true); } EyeRobot::BreakAll(Landers[Idx].Craft, true); }
	else if (Kind == 2) { CraftHit(2, Landers[Idx].Craft, M, At, Radius, FVector::ZeroVector); }
	else if (M)
	{
		M->Blast(At, Radius, true);
		if (Capitals[Idx].bSinking) { if (AEyeSpacePirateShip* D = AEyeSpacePirateShip::WreckOf(this, Idx)) { D->HitWreck(At, Radius); } }
	}
}

void AEyeSkyWar::NetCapCommand(int32 Idx, int32 Pid, bool bOn)
{
	if (!Capitals.IsValidIndex(Idx) || !Capitals[Idx].Root) { return; }
	if (RemoteCmd.Num() != Capitals.Num()) { RemoteCmd.Init(-1, Capitals.Num()); RemoteXf.SetNum(Capitals.Num()); }
	if (bOn && (CommandCap == Idx || Capitals[Idx].bSinking)) { return; }   // la guida gia' chi ospita
	RemoteCmd[Idx] = bOn ? Pid : -1;
	RemoteXf[Idx] = Capitals[Idx].Root->GetComponentTransform();
	if (!bOn) { Capitals[Idx].bHeld = true; Capitals[Idx].HeldPos = RemoteXf[Idx].GetLocation(); Capitals[Idx].HeldRot = RemoteXf[Idx].Rotator(); }
}

void AEyeSkyWar::NetCapMove(int32 Idx, const FVector& Pos, const FRotator& Rot)
{
	if (!RemoteCmd.IsValidIndex(Idx) || RemoteCmd[Idx] < 0) { return; }
	RemoteXf[Idx] = FTransform(Rot, Pos);
}

void AEyeNetState::Multicast_SkyHit_Implementation(uint8 Kind, int32 Idx, FVector_NetQuantize10 Local, float Radius)
{
	if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this)) { Sw->NetHit(Kind, Idx, Local, Radius); }
}

void AEyeTerraController::Server_SkyShot_Implementation(FVector_NetQuantize At, bool bBig, float Power)
{
	if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this)) { Sw->TakeShot(At, bBig, Power); }
}

void AEyeTerraController::Server_CapBlow_Implementation(int32 Idx)
{
	if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this)) { Sw->BlowCapital(Idx); }
}

void AEyeTerraController::Server_CapCommand_Implementation(int32 Idx, bool bOn)
{
	if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this)) { Sw->NetCapCommand(Idx, PlayerState ? PlayerState->GetPlayerId() : -2, bOn); }
}

void AEyeTerraController::Server_CapMove_Implementation(int32 Idx, FVector_NetQuantize10 Pos, FRotator Rot)
{
	if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this)) { Sw->NetCapMove(Idx, Pos, Rot); }
}

void AEyeSkyWar::GetHoles(TArray<FEyeNetHole>& Out) const
{
	for (const FEyeNetHole& H : Holes) { if (Capitals.IsValidIndex(H.Idx) && !Capitals[H.Idx].bSinking) { Out.Add(H); } }
}

void AEyeSkyWar::ApplyHoles(const TArray<FEyeNetHole>& In)
{
	if (!bNetCopy) { return; }
	int32 N = 0;
	for (const FEyeNetHole& H : In)
	{
		if (!Capitals.IsValidIndex(H.Idx) || !Capitals[H.Idx].Root) { continue; }
		const USceneComponent* Root = Capitals[H.Idx].Root;
		if (UEyeBlockMesh* M = EyeBlocks::MeshOf(Root)) { M->Blast(Root->GetComponentTransform().TransformPosition(H.Local), (float)H.Radius, false); ++N; }
	}
	UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: rifatti %d buchi gia' fatti (di %d)"), N, In.Num());
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I BUCHI GIA' FATTI negli incrociatori: chi entra li chiede a chi ospita e li rifa' uguali.
// (Claude di Manu) stavano in EyeSeaWar.cpp: la battaglia navale e' stata tolta, qui resta la parte del cielo.
// ---------------------------------------------------------------------------
void AEyeTerraController::Server_WarHoles_Implementation(uint8 Sys)
{
	TArray<FEyeNetHole> Out;
	if (const AEyeSkyWar* Kw = AEyeSkyWar::Get(this); Kw && Sys == 1) { Kw->GetHoles(Out); }
	if (Out.Num() > 0) { Client_WarHoles(Sys, Out); }
}

void AEyeTerraController::Client_WarHoles_Implementation(uint8 Sys, const TArray<FEyeNetHole>& In)
{
	if (AEyeSkyWar* Kw = AEyeSkyWar::Get(this); Kw && Sys == 1) { Kw->ApplyHoles(In); }
}

float AEyeSkyWar::NearestPlayer(const FVector& At) const
{
	float D = 1e12f;
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead()) { D = FMath::Min(D, (float)FVector::Dist(It->GetActorLocation(), At)); }
	}
	return D;
}

bool AEyeSkyWar::AnyoneAboard(int32 i) const
{
	if (!Capitals.IsValidIndex(i) || !Capitals[i].Root) { return false; }
	const FTransform X = Capitals[i].Root->GetComponentTransform();
	const FBox B = Capitals[i].Hull.ExpandBy(1500.f);
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && !It->IsRiding() && B.IsInside(X.InverseTransformPositionNoScale(It->GetActorLocation()))) { return true; }   // (Astra) chi vola accanto con la navetta non e' a bordo
	}
	return false;
}

bool AEyeSkyWar::CapBusy(int32 i) const
{
	if (CommandCap >= 0) { return true; }
	if (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0) { return true; }
	if (bNetCopy)
	{
		if (const AEyeNetState* NS = AEyeNetState::Get(this); NS && NS->Sky.Caps.IsValidIndex(i) && NS->Sky.Caps[i].Commander >= 0) { return true; }
	}
	return false;
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I PEZZI E IL CARRO ARMATO IMMENSO (Terra/EyeCruiserParts)
// ---------------------------------------------------------------------------
float AEyeSkyWar::CapGround(const FEyeCapital& C, const FVector& Pos, float Yaw, float* OutPitch) const
{
	// il suolo VERO sotto lo scafo (strade e terra, non i tetti: i palazzi si schiacciano), davanti, in mezzo e dietro
	const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	auto True = [VW](const FVector& P)
	{
		if (!VW) { return (float)(WaterLevel * VoxelSize); }
		const EyeTerra::FColumnSample S = VW->SampleAt(P);
		return (float)(FMath::Max(S.CityWeight > 0.5f ? S.CityGround : S.Height, WaterLevel) * VoxelSize);
	};
	const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
	const float H = FMath::Max(10000.f, C.Hull.GetSize().X * 0.35f);
	const float A = True(Pos + Fw * H), B = True(Pos), D = True(Pos - Fw * H);
	if (OutPitch) { *OutPitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(A - D, 2.f * H)), -8.f, 8.f); }
	return FMath::Max3(A, B, D);
}

void AEyeSkyWar::CrushAhead(FEyeCapital& C, const FVector& Pos, const FRotator& Rot, float Moved, bool bBack)
{
	// davanti (o dietro, in retromarcia) tutto quello che sta fra il suolo e la pancia salta: un passo ogni 12 m
	if (Moved > 5000.f) { return; }   // un salto (rete, teletrasporto): non conta
	C.CrushAcc += Moved;
	if (C.CrushAcc < 1200.f) { return; }
	C.CrushAcc = 0.f;
	AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
	if (!VW) { return; }
	const FVector Fw = FRotator(0.f, Rot.Yaw, 0.f).Vector();
	const FVector Rt = FRotator(0.f, Rot.Yaw + 90.f, 0.f).Vector();
	const FVector F0 = Pos + Fw * (bBack ? C.Hull.Min.X - 600.f : C.Hull.Max.X + 600.f);
	const float HalfW = FMath::Max(5000.f, C.Hull.GetExtent().Y * 0.85f);
	const float G = Pos.Z - C.Parts.GroundOff;
	int32 Removed = 0;
	for (float Y = -HalfW; Y <= HalfW + 1.f; Y += 2800.f)
	{
		for (int32 h = 0; h < 3; ++h)
		{
			FVector At = F0 + Rt * Y;
			At.Z = G + 1200.f + h * 2600.f;
			Removed += VW->Carve(At, 1500.f, false, 2);
		}
	}
	if (Removed > 0)
	{
		AEyeSurvivor::Shake(this, F0, 0.4f, 60000.f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(F0 + FVector(0.f, 0.f, 1500.f), 4, 5000.f, FLinearColor(0.12f, 0.11f, 0.1f), 10.f, 200.f); }
		C.CrushSfx -= 1.f;
		if (C.CrushSfx <= 0.f) { C.CrushSfx = 3.f; if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), F0, 0.7f, 0.45f, 200000.f); } }
	}
}

void AEyeSkyWar::UpdateParts(float Dt)
{
	LocalThreats = 0;
	LocalLock = 0.f;
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		FEyeCapital& C = Capitals[i];
		if (!C.Root || C.Parts.Parts.Num() == 0) { continue; }
		const FVector Pos = C.Root->GetComponentLocation();
		// LA TRASFORMAZIONE viene dalla quota (uguale per tutti, anche in rete): sotto i 250 m sopra la posa diventa carro
		float Ground = C.Parts.Ground;
		if (!C.bSinking)
		{
			const float Rest = CapGround(C, Pos, C.Root->GetComponentRotation().Yaw) + C.Parts.GroundOff;
			Ground = FMath::Clamp(1.f - (Pos.Z - Rest) / 25000.f, 0.f, 1.f);
		}
		const float Moved = FVector::Dist2D(Pos, C.PartsLastPos);
		C.PartsLastPos = Pos;
		EyeCruiser::Pose(C.Parts, Ground, Moved < 5000.f ? Moved : 0.f, Time);
		EyeCruiser::Tick(C.Parts, Dt, this, !bNetCopy);
		if (!C.bSinking) { UpdateTurrets(Dt, i); }
	}
	UpdateSalvos(Dt);
	UpdateWrecks(Dt);
}

// ---------------------------------------------------------------------------
// (Astra, portato sulle torrette di Simo) LA DIFESA: ogni torretta gira a 72 gradi al secondo verso il bersaglio che vede:
// prima chi si avvicina per abbordare, poi i caccia nemici, poi l'incrociatore rivale (contro di lui sparano le bordate di
// UpdateCapitals, che escono dalle bocche girate). Su un giocatore c'e' l'aggancio: un secondo di allarme prima del colpo.
// ---------------------------------------------------------------------------
void AEyeSkyWar::UpdateTurrets(float Dt, int32 i)
{
	FEyeCapital& C = Capitals[i];
	const FTransform Frame = C.Root->GetComponentTransform();
	const UEyeBlockMesh* Shell = EyeBlocks::MeshOf(C.Root);
	const AEyeSurvivor* Local = EyeNet::LocalSurvivor(this);
	const AEyeSpacePirateShip* Deck = C.bDeck ? CapitalInside(this, i) : nullptr;
	const bool bManual = CommandCap == i || (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0);
	const int32 Rival = EnemyCapital(i);
	struct FApproach { AEyeSurvivor* P; AEyeWingShip* Wing; FVector At; AEyeTerraBase* Home = nullptr; };
	TArray<FApproach, TInlineAllocator<8>> Near;
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->GetFaction() == C.Side) { continue; }
		AEyeWingShip* Wing = AEyeWingShip::PilotedBy(*It);
		const FVector At = Wing ? Wing->GetPos() : It->GetActorLocation() + FVector(0.f, 0.f, 95.f);
		if (FVector::DistSquared(At, Frame.GetLocation()) > FMath::Square(130000.)) { continue; }
		if (Deck && Deck->ContainsFeet(It->GetActorLocation())) { continue; }   // gia' a bordo: ci pensa la guarnigione
		Near.Add({ *It, Wing, At });
	}
	// (Claude di Manu) LA NAVE-CASA: chi la guida e' al riparo dentro, il bersaglio e' lei
	if (AEyeTerraBase* HB = AEyeTerraBase::Get(this); HB && HB->IsFlying() && HB->GetPadPhase() == 0)
	{
		FVector Off;
		bool bTaken = false;
		for (int32 k = Near.Num() - 1; k >= 0; --k)
		{
			if (Near[k].Wing || (HB->GetPilot() != Near[k].P && !HB->IsAboard(Near[k].P->GetActorLocation(), Off))) { continue; }
			if (bTaken) { Near.RemoveAtSwap(k); continue; }
			bTaken = true;
			Near[k].Home = HB;
			Near[k].At = HB->GetShipCenter();
		}
	}
	for (EyeCruiser::FPart& T : C.Parts.Parts)
	{
		if (T.bGone || !T.C || T.Kind != EyeCruiser::EPart::Turret) { continue; }
		T.ReloadAA -= Dt;
		T.Kick = FMath::Max(0.f, T.Kick - Dt * 4.f);
		const FVector Pivot = T.C->GetComponentLocation();
		const FVector Sensor = Pivot + Frame.GetUnitAxis(EAxis::Z) * 950.f;
		const FApproach* Boarder = nullptr;
		FEyeFighter* Hunted = nullptr;
		FVector Target = Pivot;
		double Best = 90000.;
		for (const FApproach& A : Near)
		{
			const double D = FVector::Dist(A.At, Pivot);
			if (D >= Best || D < 500.) { continue; }
			FCollisionQueryParams Q;
			Q.AddIgnoredActor(A.P);
			if (A.Wing) { Q.AddIgnoredActor(A.Wing); }
			if (A.Home) { Q.AddIgnoredActor(A.Home); }
			float Stop = 0.f;
			const FVector See = A.At - Sensor;
			if (Shell && Shell->Ray(Sensor, See.GetSafeNormal(), See.Size(), Stop)) { continue; }
			if (GetWorld()->LineTraceTestByChannel(Sensor, A.At, ECC_Visibility, Q)) { continue; }
			Boarder = &A; Target = A.At; Best = D;
		}
		if (!Boarder && !bManual)
		{
			Best = 54000.;
			for (FEyeFighter& F : Fighters)
			{
				if (!F.Root || F.bFalling || F.Respawn > 0.f || F.Side == C.Side) { continue; }
				const double D = FVector::Dist(Pivot, F.Pos);
				if (D < Best && D > 3000.) { Hunted = &F; Best = D; Target = F.Pos; }
			}
			if (!Hunted && Capitals.IsValidIndex(Rival) && Capitals[Rival].Root) { Target = Capitals[Rival].Root->GetComponentLocation(); }
		}
		AEyeSurvivor* Prey = Boarder ? Boarder->P : nullptr;
		if (T.Tracked.Get() != Prey) { T.Lock = 0.f; T.Tracked = Prey; }
		// gira nel riferimento dello scafo; la canna non scende sotto il ponte
		FRotator Want = T.FlyRot;
		const bool bTarget = !Target.Equals(Pivot, 1.);
		const FVector Dir = (Target - Pivot).GetSafeNormal();
		if (bTarget) { Want = Frame.InverseTransformVectorNoScale(Dir).Rotation(); Want.Pitch = FMath::Clamp(Want.Pitch, -20.f, 75.f); }
		T.Aim = FMath::RInterpConstantTo(T.Aim, Want, Dt, 72.f);
		T.C->SetRelativeRotation(T.Aim);
		T.C->SetRelativeLocation(T.C->GetRelativeLocation() - T.Aim.Vector() * (75.f * T.Kick));
		if ((!Boarder && !Hunted) || FVector::DotProduct(T.C->GetForwardVector(), Dir) < 0.9995f || T.ReloadAA > 0.f) { T.Lock = 0.f; continue; }
		const FVector Bore = T.C->GetComponentTransform().TransformPosition(T.Tip);
		const FVector Way = Target - Bore;
		float Stop = 0.f;
		if (Shell && Shell->Ray(Bore, Way.GetSafeNormal(), Way.Size(), Stop)) { T.Lock = 0.f; continue; }
		if (Prey)
		{
			T.Lock = FMath::Min(1.f, T.Lock + Dt / (0.85f + (T.Index % 3) * 0.18f));
			if (Prey == Local)
			{
				++LocalThreats;
				if (T.Lock > LocalLock) { LocalLock = T.Lock; ThreatOrigin = Bore; }
			}
			if (T.Lock < 1.f) { continue; }
		}
		T.Kick = 1.f;
		T.Lock = 0.f;
		T.ReloadAA = Prey ? 2.4f + 0.21f * (T.Index % 3) : 3.6f + 0.42f * (T.Index % 3);
		// (Claude di Manu) chi vola dritto lo prendono sempre; chi vira forte tre volte su quattro no (il colpo gli passa accanto)
		// (la nave-casa e' grande: una su due la prende lo stesso)
		const bool bMiss = Prey && Prey == Local && (Boarder->Wing || Boarder->Home) && PreyJink > 700.f && FMath::FRand() < (Boarder->Wing ? 0.75f : 0.5f);
		if (bMiss) { Target += FMath::VRand() * FMath::FRandRange(1800.f, 3200.f); }
		CapitalShot(C, Bore, Target, Prey ? 24.f : 110.f);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(EyeImpact::ShipShot(C.Side, true), Bore, 0.42f, 0.75f, 160000.f); }
		if (bNetCopy || bMiss) { continue; }   // il danno lo fa chi ospita
		if (Boarder && Boarder->Home) { Boarder->Home->DamageShip(10.f, Target); }   // (Claude di Manu) prima la nave-casa non la vedevano
		else if (Boarder && Boarder->Wing) { Boarder->Wing->ApplyHit(12.f, Target); }
		else if (Prey) { UGameplayStatics::ApplyDamage(Prey, 14.f, nullptr, this, nullptr); }
		else if (Hunted && (Hunted->HP -= 1.f) <= 0.f)
		{
			Hunted->bFalling = true;
			Hunted->FallVel = Hunted->Dir * Hunted->Speed * 0.6f;
			Hunted->SmokeTimer = 0.f;
		}
	}
	C.Guns.Reset();
	EyeCruiser::Guns(C.Parts, C.Guns);
}

void AEyeSkyWar::OnPartsBroken(int32 i, const TArray<int32>& Broken)
{
	if (!Capitals.IsValidIndex(i)) { return; }
	FEyeCapital& C = Capitals[i];
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const bool bNear = Me && C.Root && FVector::Dist(Me->GetActorLocation(), C.Root->GetComponentLocation()) < 400000.f;
	for (const int32 b : Broken)
	{
		if (bNear && C.Parts.Parts.IsValidIndex(b)) { Me->ShowMessage(FString::Printf(TEXT("%s: SALTA %s!"), CapitalName(C.Side), EyeCruiser::PartName(C.Parts.Parts[b].Kind)), 2.5f, true); }
		C.HP -= 1.f;
	}
	C.Guns.Reset();
	EyeCruiser::Guns(C.Parts, C.Guns);
	UE_LOG(LogTemp, Display, TEXT("EyeCruiser: %s, saltati %d pezzi, ne restano %d, motori %d, cannoni %d"), CapitalName(C.Side), Broken.Num(), C.Parts.Parts.Num() - FMath::CountBits(EyeCruiser::GoneMask(C.Parts)), EyeCruiser::EnginesLeft(C.Parts), C.Guns.Num());
	// tutti i motori rotti: non sta piu' su
	if (EyeCruiser::Count(C.Parts, EyeCruiser::EPart::Engine, false) > 0 && EyeCruiser::EnginesLeft(C.Parts) == 0 && !C.bSinking)
	{
		if (bNear) { Me->ShowMessage(FString::Printf(TEXT("TUTTI I MOTORI DISTRUTTI: %s PRECIPITA!"), CapitalName(C.Side)), 5.f, true); }
		BlowCapital(i);
	}
}
