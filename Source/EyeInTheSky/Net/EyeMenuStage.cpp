// EYE IN THE SKY - (Claude di Simo) le scene 3D dei menu: vedi EyeMenuStage.h
#include "Net/EyeMenuStage.h"
#include "Net/EyeMenuShow.h"
#include "Net/EyeMenuWorld.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraFX.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "UObject/UObjectIterator.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	const FVector WorldAt(0.f, 34000.f, 0.f);   // i pianeti di chi si arruola
	const FVector WallAt(0.f, 5200.f, 0.f);   // il muro sta nella scatola accanto
	// si guarda verso -X: la destra dello schermo e' -Y
	const float PosterY[3] = { 250.f, 0.f, -250.f };
	constexpr float PosterZ = 42.f;
}

AEyeMenuStage::AEyeMenuStage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Room = CreateDefaultSubobject<USceneComponent>(TEXT("Room"));
	Room->SetupAttachment(Root);
	Wall = CreateDefaultSubobject<USceneComponent>(TEXT("Wall"));
	Wall->SetupAttachment(Root);
	Wall->SetRelativeLocation(WallAt);
}

AEyeMenuStage* AEyeMenuStage::Find(UWorld* World)
{
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeMenuStage> It(World); It; ++It) { return *It; }
	return nullptr;
}

AEyeMenuStage* AEyeMenuStage::Ensure(UWorld* World, const FVector& At)
{
	if (AEyeMenuStage* S = Find(World)) { return S; }
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeMenuStage* S = World->SpawnActor<AEyeMenuStage>(AEyeMenuStage::StaticClass(), FTransform(At), SP);
	if (S) { S->Build(); }
	return S;
}

UStaticMeshComponent* AEyeMenuStage::Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Scale, float Yaw)
{
	UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_MENU_%s.SM_MENU_%s"), Name, Name));
	if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeMenuStage: manca il modello %s"), Name); }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(SM);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	M->SetRelativeScale3D(FVector(Scale));
	M->SetForcedLodModel(1);   // sempre il modello pieno: qui si guarda da vicino
	M->RegisterComponent();
	AddInstanceComponent(M);
	return M;
}

UPointLightComponent* AEyeMenuStage::Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Parent);
	L->SetRelativeLocation(At);
	L->SetIntensity(Power);
	L->SetAttenuationRadius(Radius);
	L->SetLightColor(C);
	L->SetSourceRadius(14.f);
	L->SetCastShadows(false);
	L->RegisterComponent();
	AddInstanceComponent(L);
	return L;
}

void AEyeMenuStage::Build()
{
	auto Dark = [this](USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& Size, const FLinearColor& C, float Em, bool bShadow)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(Parent);
		EyeAssets::PutShape(M, Shape);
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		M->SetRelativeLocation(At);
		M->SetRelativeScale3D(Size / 100.f);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(bShadow);
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
		M->SetCustomPrimitiveDataFloat(4, 0.95f);
		M->SetCustomPrimitiveDataFloat(5, 0.f);
		M->RegisterComponent();
		AddInstanceComponent(M);
	};
	// le due scatole buie: sei lastre spesse ciascuna (fuori e' giorno, qui no)
	const FLinearColor Night(0.0008f, 0.001f, 0.002f);
	for (USceneComponent* P : { Room.Get(), Wall.Get() })
	{
		const float H = 2400.f, T = 60.f;
		for (int32 A = 0; A < 3; ++A)
		for (const float S : { -1.f, 1.f })
		{
			FVector At(0.f, 0.f, 300.f), Size(H * 2.f + T * 2.f);
			At[A] += S * (H + T * 0.5f);
			Size[A] = T;
			Dark(P, TEXT("Cube"), At, Size, Night, 0.f, true);
		}
	}

	// ------------------------------------------------------------------ LA SALA
	Model(Room, TEXT("Sala"), FVector::ZeroVector);
	Model(Room, TEXT("Tavolo"), FVector::ZeroVector);
	Planet = Model(Room, TEXT("Mondo"), FVector(-1960.f, -300.f, 250.f), 0.42f);
	Planet->SetRelativeRotation(FRotator(0.f, 30.f, 24.f));
	Holo.Add(Model(Room, TEXT("OloCampagna"), FVector(26.f, 66.f, 92.f), 0.72f));
	Holo.Add(Model(Room, TEXT("OloGuerra"), FVector(26.f, -66.f, 112.f), 0.62f));
	FRandomStream R(71);
	for (int32 k = 0; k < 150; ++k)   // le stelle oltre il vetro
	{
		const float Sz = 3.f + 6.f * FMath::Pow(R.FRand(), 4.f);
		Dark(Room, TEXT("Sphere"), FVector(-2350.f, R.FRandRange(-2300.f, 2300.f), R.FRandRange(-300.f, 1900.f)), FVector(Sz), FLinearColor(0.75f, 0.85f, 1.f), 1.5f + 3.f * R.FRand(), false);
	}
	const FLinearColor Ice(0.35f, 0.8f, 1.f);
	Lamp(Room, FVector(0.f, 0.f, 330.f), FLinearColor(0.55f, 0.78f, 1.f), 26000.f, 1100.f);
	for (const float S : { -1.f, 1.f })
	{
		HoloLamps.Add(Lamp(Room, FVector(50.f, S * -66.f, 150.f), Ice, 6000.f, 420.f));
		Lamp(Room, FVector(-420.f, S * 330.f, 260.f), FLinearColor(0.3f, 0.55f, 1.f), 14000.f, 700.f);
		Lamp(Room, FVector(260.f, S * 330.f, 250.f), FLinearColor(1.f, 0.72f, 0.55f), 9000.f, 700.f);
	}
	Lamp(Room, FVector(-1150.f, 500.f, 900.f), FLinearColor(1.f, 0.96f, 0.9f), 900000.f, 2600.f);   // il sole sul pianeta

	// ------------------------------------------------------------------ IL MURO
	Model(Wall, TEXT("Muro"), FVector::ZeroVector);
	Model(Wall, TEXT("Banco"), FVector(150.f, -350.f, 0.f), 1.f, 12.f);
	static const TCHAR* Names[3] = { TEXT("Manifesto_R"), TEXT("Manifesto_O"), TEXT("Manifesto_V") };
	for (int32 f = 0; f < 3; ++f)
	{
		Poster.Add(Model(Wall, Names[f], FVector(10.f, PosterY[f], PosterZ)));
		Lamps.Add(Lamp(Wall, FVector(128.f, PosterY[f], 282.f), FLinearColor(1.f, 0.93f, 0.86f), 9000.f, 520.f));
	}
	Lamp(Wall, FVector(620.f, -500.f, 520.f), FLinearColor(0.42f, 0.55f, 0.85f), 60000.f, 1600.f);   // la luna
	Lamp(Wall, FVector(520.f, 560.f, 300.f), FLinearColor(0.5f, 0.6f, 0.9f), 24000.f, 1300.f);
	Lamp(Wall, FVector(170.f, -420.f, 160.f), FLinearColor(1.f, 0.85f, 0.7f), 2600.f, 260.f);   // la lampada del banco

	WarGlow = Lamp(Room, FVector(-120.f, -260.f, 210.f), FLinearColor(1.f, 0.16f, 0.05f), 0.f, 900.f);
	// la nebbia del mondo vero sbiadiva le scene: spenta finche' si sta nel menu
	for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It) { if (It->GetWorld() == GetWorld() && It->IsVisible()) { It->SetVisibility(false); Fogs.Add(*It); } }
	Scene = AEyeMenuShow::Make(GetWorld(), GetActorLocation());
	Planets = AEyeMenuWorld::Make(GetWorld(), GetActorLocation() + WorldAt);
	UE_LOG(LogTemp, Display, TEXT("EyeMenuStage: pronta, %d ologrammi, %d manifesti"), Holo.Num(), Poster.Num());
}

void AEyeMenuStage::Show(EEyeMenuSet InSet, int32 InHot)
{
	Hot = InHot;
	if (Set == InSet) { return; }
	// da una scatola all'altra si salta, dentro la stessa si scivola
	bFromWall = Set == EEyeMenuSet::Wall && InSet == EEyeMenuSet::Desk;
	Set = InSet;
	Room->SetVisibility(Set == EEyeMenuSet::Room, true);
	Wall->SetVisibility(Set == EEyeMenuSet::Wall, true);
	CamPos = FVector::ZeroVector;
	if (Scene) { Scene->SetWar(Set == EEyeMenuSet::War); }
	if (Set != EEyeMenuSet::Desk && Planets) { Planets->Open(-1, false, PosterY); RecFac = -1; }
}

void AEyeMenuStage::EndPlay(const EEndPlayReason::Type Why)
{
	for (UExponentialHeightFogComponent* F : Fogs) { if (IsValid(F)) { F->SetVisibility(true); } }
	if (Scene) { Scene->Destroy(); }
	if (Planets) { Planets->Destroy(); }
	Super::EndPlay(Why);
}

float AEyeMenuStage::GetBlack() const { return Scene ? Scene->GetBlack() : 0.f; }

void AEyeMenuStage::SetRecruit(int32 Fac, uint32 LookKey)
{
	if (!Planets || Set != EEyeMenuSet::Desk) { return; }
	Fac = FMath::Clamp(Fac, 0, 2);
	if (Fac != RecFac)
	{
		// arrivando dal muro, il muro crolla; se si cambia fazione da qui, si cambia pianeta e basta
		Planets->Open(Fac, bFromWall, PosterY);
		bFromWall = false;
		RecFac = Fac;
		RecKey = LookKey;
	}
	else if (LookKey != RecKey) { RecKey = LookKey; Planets->React(); }
}

FVector AEyeMenuStage::GetRecruitSpot() const { return Planets ? Planets->GetSpot() : GetActorLocation() + WallAt; }

FVector AEyeMenuStage::GetChoice(int32 I) const
{
	if (Set == EEyeMenuSet::Room) { return GetActorLocation() + FVector(26.f, I == 0 ? 66.f : -66.f, 100.f); }
	return GetActorLocation() + WallAt + FVector(20.f, PosterY[FMath::Clamp(I, 0, 2)], PosterZ + 30.f - 11.f * Warm[FMath::Clamp(I, 0, 2)]);
}

void AEyeMenuStage::GetView(FVector& OutPos, FRotator& OutRot) const
{
	OutPos = GetActorLocation() + CamPos;
	OutRot = CamLook.Rotation();
}

void AEyeMenuStage::Tick(float Dt)
{
	Super::Tick(Dt);
	Age += Dt;
	for (int32 k = 0; k < 3; ++k) { Warm[k] = FMath::FInterpTo(Warm[k], k == Hot ? 1.f : 0.f, Dt, 7.f); }

	// gli ologrammi: girano, respirano; quello scelto cresce e si accende
	for (int32 k = 0; k < Holo.Num(); ++k)
	{
		const float Sc = (k == 0 ? 0.72f : 0.62f) * (1.f + 0.13f * Warm[k]) * (1.f + 0.006f * FMath::Sin(Age * 23.f + k));
		Holo[k]->SetRelativeScale3D(FVector(Sc));
		Holo[k]->SetRelativeLocation(FVector(26.f, k == 0 ? 66.f : -66.f, (k == 0 ? 92.f : 112.f) + 2.f * FMath::Sin(Age * 0.9f + k * 2.f) + 5.f * Warm[k]));
		Holo[k]->AddRelativeRotation(FRotator(0.f, Dt * (7.f + 16.f * Warm[k]) * (k == 0 ? 1.f : -1.f), 0.f));
		HoloLamps[k]->SetIntensity(4500.f + 9000.f * Warm[k] + 500.f * FMath::Sin(Age * 17.f + k * 3.f));
	}
	// sulla guerra: scoppi e traccianti piccoli sopra al tavolo, e la sala si fa rossa
	if (WarGlow && Set == EEyeMenuSet::Room)
	{
		WarGlow->SetIntensity(Warm[1] * (14000.f + 9000.f * FMath::Sin(Age * 3.4f)));
		Boom -= Dt;
		if (Warm[1] > 0.4f && Boom <= 0.f)
		{
			Boom = FMath::FRandRange(0.12f, 0.45f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
			{
				const FVector C = GetActorLocation() + FVector(26.f, -66.f, 118.f), P = C + FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-46.f, 46.f), FMath::FRandRange(-6.f, 22.f));
				FX->Sparks(P, FVector::UpVector, 5, FLinearColor(1.f, 0.4f, 0.12f), 110.f);
				FX->Flash(P, FLinearColor(1.f, 0.45f, 0.18f), 5.f, 130.f, 0.14f);
				FX->Tracer(P, C + FVector(FMath::FRandRange(-45.f, 45.f), FMath::FRandRange(-50.f, 50.f), 14.f), FLinearColor(1.f, 0.3f, 0.12f), 420.f, 0.7f);
			}
		}
	}
	if (Scene) { Scene->SetPosters(Set == EEyeMenuSet::Wall, GetActorLocation() + WallAt, PosterY, Warm); }
	if (Planet) { Planet->AddRelativeRotation(FRotator(0.f, Dt * 0.7f, 0.f)); }

	// i manifesti: quello scelto si stacca un poco dal muro e il suo lampione si accende di piu'
	for (int32 f = 0; f < Poster.Num(); ++f)
	{
		const float Wind = FMath::Sin(Age * 1.7f + f * 1.9f) * 0.5f;
		Poster[f]->SetRelativeLocation(FVector(10.f + 34.f * Warm[f], PosterY[f], PosterZ - 5.f * Warm[f]));
		Poster[f]->SetRelativeRotation(FRotator(-1.5f * Warm[f] + Wind * 0.25f, Wind * 0.4f, 0.f));
		Poster[f]->SetRelativeScale3D(FVector(1.f + 0.05f * Warm[f]));
		const bool bFlicker = f == 2 && FMath::Frac(Age * 0.13f) < 0.03f;   // un lampione stanco
		Lamps[f]->SetIntensity((5500.f + 6000.f * Warm[f]) * (Hot >= 0 ? 1.f - 0.75f * (1.f - Warm[f]) : 1.f) * (bFlicker ? 0.35f : 1.f));
	}

	// la telecamera: respira appena, e guarda un poco verso la scelta
	FVector Pos, Look;
	const float Sway = FMath::Sin(Age * 0.23f);
	const float Side = Hot < 0 ? 0.f : (Set == EEyeMenuSet::Room ? (Hot == 0 ? 1.f : -1.f) : float(1 - Hot));
	if (Set == EEyeMenuSet::Room)
	{
		Pos = FVector(352.f, 10.f * Sway + 7.f * Side, 205.f + 3.f * FMath::Sin(Age * 0.31f));
		Look = FVector(0.f, 10.f * Side, 158.f) - Pos;
	}
	else if (Set == EEyeMenuSet::Wall)
	{
		Pos = WallAt + FVector(735.f, 14.f * Sway + 26.f * Side, 190.f);
		Look = WallAt + FVector(0.f, 34.f * Side, 172.f) - Pos;
	}
	else
	{
		// la guerra e il pianeta muovono da soli la telecamera (tagli, scossoni, il volo nel buco del muro)
		const bool bWarSet = Set == EEyeMenuSet::War;
		if (bWarSet && Scene) { Scene->GetWarView(CamPos, CamLook); CamPos += FVector(0.f, -21000.f, 0.f); }
		else if (Planets) { Planets->GetView(CamPos, CamLook); CamPos += WorldAt; }
		return;
	}
	if (CamPos.IsZero()) { CamPos = Pos; CamLook = Look; }
	CamPos = FMath::VInterpTo(CamPos, Pos, Dt, 2.6f);
	CamLook = FMath::VInterpTo(CamLook, Look, Dt, 2.6f);
}
