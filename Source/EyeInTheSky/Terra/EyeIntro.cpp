// EYE IN THE SKY - TERRA: (Claude di Simo) LA MISSIONE INIZIALE. Vedi EyeIntro.h.
#include "Terra/EyeIntro.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeSpiderBot.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

using namespace EyeTerra;

namespace
{
	/** La pagina NUOVA PARTITA ha detto "si comincia da capo" (impostato dal menu, vedi AEyeIntro::IsWanted). */
	bool IntroTest() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeIntroTest")); return b; }

	const TCHAR* GenName(int32 F)
	{
		switch (F)
		{
		case 1: return TEXT("DEI FEDELI");
		case 2: return TEXT("DEI FNORD");
		default: return TEXT("DEI SEGUACI DELL'OCCHIO");
		}
	}
}

AEyeIntro::AEyeIntro()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeIntro* AEyeIntro::Get(const UObject* Ctx)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	for (TActorIterator<AEyeIntro> It(W); It; ++It) { return *It; }
	return nullptr;
}

bool AEyeIntro::IsWanted()
{
	if (IntroTest()) { return true; }
	static const bool bTolta = true;   // (Manu) la missione iniziale e' tolta: resta solo per la prova -EyeIntroTest
	if (bTolta) { return false; }
	int32 On = 1;
	if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Intro"), On, GGameUserSettingsIni); }
	int32 Pending = 0;
	if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("IntroPending"), Pending, GGameUserSettingsIni); }
	return On != 0 && Pending != 0;
}

AEyeIntro* AEyeIntro::Ensure(AEyeSurvivor* Me)
{
	if (!Me || !Me->GetWorld() || EyeNet::IsClient(Me)) { return nullptr; }
	if (AEyeIntro* I = Get(Me)) { return I; }
	// senza menu (le prove) la missione c'e' solo nella sua prova
	if (FParse::Param(FCommandLine::Get(), TEXT("nomenu")) && !IntroTest()) { return nullptr; }
	static TWeakObjectPtr<UWorld> Tried;
	if (Tried.Get() == Me->GetWorld()) { return nullptr; }
	Tried = Me->GetWorld();
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeIntro* I = Me->GetWorld()->SpawnActor<AEyeIntro>(AEyeIntro::StaticClass(), FTransform::Identity, SP);
	if (I) { I->bTest = IntroTest(); }
	return I;
}

bool AEyeIntro::HoldsCamp(const UObject* Ctx)
{
	const AEyeIntro* I = Get(Ctx);
	if (!I) { return false; }
	if (I->Step == EStep::Fly || I->Step == EStep::Choose) { return true; }
	return (I->Step == EStep::Menu || I->Step == EStep::Setup) && IsWanted();
}

bool AEyeIntro::Running(const UObject* Ctx)
{
	const AEyeIntro* I = Get(Ctx);
	return I && (I->Step == EStep::Fly || I->Step == EStep::Choose);
}

bool AEyeIntro::GetMenuView(const UObject* Ctx, FVector& OutPos, FRotator& OutRot)
{
	const AEyeIntro* I = Get(Ctx);
	if (!I || !I->bBuilt || I->Step != EStep::Menu) { return false; }
	// dentro la casa, contro il muro di fondo: si guarda il campo dalla finestra sfondata
	const float Tm = I->GetWorld()->GetTimeSeconds();
	OutPos = I->House + FVector(4.5f * VoxelSize, FMath::Sin(Tm * 0.15f) * 0.8f * VoxelSize, 3.6f * VoxelSize);
	OutRot = (I->Field + FVector(0.f, FMath::Sin(Tm * 0.1f) * 3.f * VoxelSize, 1.f * VoxelSize) - OutPos).Rotation();
	return true;
}

UStaticMeshComponent* AEyeIntro::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, 0.5f);
	M->SetCustomPrimitiveDataFloat(5, 0.4f);
	M->RegisterComponent();
	return M;
}

// ----------------------------------------------------------------------
// Il campo: fuori dalla capitale, in piano, senza palazzi ne' luoghi
// ----------------------------------------------------------------------
bool AEyeIntro::FindField(AEyeSurvivor* Me)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FGenerator& G = W->GetGen();
	const FIntVector B = AEyeVoxelWorld::ToVoxel(Me->GetActorLocation());
	// prima un campo vero (fuori dalla citta' infinita), poi anche un pezzo di citta' (lo si spiana: lo schianto)
	for (int32 Pass = 0; Pass < 2; ++Pass)
	for (int32 r = 0; r < 6; ++r)
	for (int32 a = 0; a < 24; ++a)
	{
		const float Ang = (a + r * 0.37f) * 2.f * PI / 24.f;
		const float Rad = 1000.f + r * 160.f;
		const int32 X = B.X + (int32)(FMath::Cos(Ang) * Rad), Y = B.Y + (int32)(FMath::Sin(Ang) * Rad);
		const FColumnSample S = G.Sample(X, Y);
		if (S.Height <= WaterLevel + 2 || (Pass == 0 && S.CityWeight > 0.f)) { continue; }
		bool bOk = true;
		for (int32 k = 0; k < 8 && bOk; ++k)
		{
			const float A2 = k * PI / 4.f;
			const FColumnSample Q = G.Sample(X + (int32)(FMath::Cos(A2) * 34.f), Y + (int32)(FMath::Sin(A2) * 34.f));
			bOk = FMath::Abs(Q.Height - S.Height) <= 4 && (Pass > 0 || Q.CityWeight <= 0.f) && Q.Height > WaterLevel + 1;
		}
		if (!bOk) { continue; }
		bool bLot = false;
		for (int32 dy = -1; dy <= 1 && !bLot; ++dy) for (int32 dx = -1; dx <= 1 && !bLot; ++dx)
		{
			const FSprawlLot L = G.SprawlLot(FloorDiv(X + dx * 30, FGenerator::LotPitch), FloorDiv(Y + dy * 30, FGenerator::LotPitch));
			bLot = L.bDistrict || L.Capital < 3 || (Pass == 0 && L.bStreets);
		}
		if (bLot || G.RelicNear(X, Y, 90.f)) { continue; }
		TArray<FPlace> Pl;
		G.PlacesNear(X, Y, 120, Pl);
		if (Pl.Num()) { continue; }
		Field = FVector((X + 0.5f) * VoxelSize, (Y + 0.5f) * VoxelSize, S.Height * VoxelSize);
		UE_LOG(LogTemp, Display, TEXT("EyeIntro: il campo dello schianto a %s (%.0f m dalla base, giro %d)"), *Field.ToCompactString(), Rad * VoxelSize / 100.f, Pass);
		return true;
	}
	// niente di meglio: un po' piu' in la' della base
	Field = FVector((B.X + 1100) * VoxelSize, B.Y * VoxelSize, FMath::Max(G.Sample(B.X + 1100, B.Y).Height, WaterLevel + 2) * VoxelSize);
	UE_LOG(LogTemp, Display, TEXT("EyeIntro: campo di ripiego a %s"), *Field.ToCompactString());
	return true;
}

void AEyeIntro::BuildField()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	EyeNet::FApplyScope NoNet;   // solo qui: chi entra dopo non ne ha bisogno
	const FIntVector C = AEyeVoxelWorld::ToVoxel(Field + FVector(0.f, 0.f, 10.f));
	const int32 Gz = C.Z;
	// il campo: in piano, erba bruciata e terra
	for (int32 y = -22; y <= 22; ++y)
	for (int32 x = -22; x <= 40; ++x)
	{
		if (x * x * (x < 0 ? 1 : 0) + y * y > 22 * 22 && x < 0) { continue; }
		for (int32 z = 0; z <= 160; ++z) { W->SetVoxel(FIntVector(C.X + x, C.Y + y, Gz + z), 0); }
		const uint32 H = Hash(C.X + x, C.Y + y, 0x1A7Bu);
		W->SetVoxel(FIntVector(C.X + x, C.Y + y, Gz - 1), Hash01(H) < 0.65f ? AshGrass : Dirt);
		W->SetVoxel(FIntVector(C.X + x, C.Y + y, Gz - 2), Dirt);
	}
	// LA CASA DIROCCATA: mattoni, il tetto mezzo crollato, la finestra sfondata verso il campo
	constexpr int32 HX0 = 26, HX1 = 37, HY0 = -6, HY1 = 6, HH = 8;
	for (int32 y = HY0; y <= HY1; ++y)
	for (int32 x = HX0; x <= HX1; ++x)
	{
		W->SetVoxel(FIntVector(C.X + x, C.Y + y, Gz - 1), Plank);
		const bool bWall = x == HX0 || x == HX1 || y == HY0 || y == HY1;
		for (int32 z = 0; z <= HH; ++z)
		{
			const uint32 H = Hash3(C.X + x, C.Y + y, z, 0x40C5u);
			uint8 T = 0;
			if (z == HH) { T = (Hash01(H) < 0.45f || x > HX1 - 3) ? Plank : 0; }   // il tetto: mezzo crollato
			else if (bWall)
			{
				T = (z >= HH - 2 && Hash01(H) < 0.4f) ? 0 : Brick;                    // la cima dei muri sbrecciata
				if (x == HX0 && y >= -3 && y <= 3 && z >= 1 && z <= 5) { T = 0; }      // la finestra sfondata (guarda il campo)
				if (y == HY1 && x >= 31 && x <= 33 && z <= 4) { T = 0; }               // la porta
				if (T && Hash01(H * 7u) < 0.12f) { T = ConcreteDark; }
			}
			if (T) { W->SetVoxel(FIntVector(C.X + x, C.Y + y, Gz + z), T); }
		}
	}
	// dentro: un tavolo rovesciato, macerie, una cassa
	for (int32 y = -1; y <= 1; ++y) { W->SetVoxel(FIntVector(C.X + 33, C.Y + y, Gz), Plank); }
	for (int32 k = 0; k < 6; ++k) { W->SetVoxel(FIntVector(C.X + 28 + k, C.Y - 5 + (k % 3), Gz), Rubble); }
	W->SetVoxel(FIntVector(C.X + 36, C.Y + 4, Gz), Crate);
	House = FVector((C.X + HX0 + 1) * VoxelSize, (C.Y + 0.5f) * VoxelSize, Gz * VoxelSize);
	Field.Z = Gz * VoxelSize;
	SpawnGenerals();
	bBuilt = true;
	UE_LOG(LogTemp, Display, TEXT("EyeIntro: campo e casa diroccata pronti"));
}

// ----------------------------------------------------------------------
// I tre generali morti: a terra, ognuno con l'armatura della sua fazione e la sua bandiera piantata accanto
// ----------------------------------------------------------------------
void AEyeIntro::SpawnGenerals()
{
	const FVector Off[3] = { FVector(-2.f, -9.f, 0.f), FVector(3.f, 0.f, 0.f), FVector(-2.f, 9.f, 0.f) };
	for (int32 f = 0; f < 3; ++f)
	{
		GenAt[f] = Field + Off[f] * VoxelSize;
		USceneComponent* R = NewObject<USceneComponent>(this);
		R->SetupAttachment(RootComponent);
		R->RegisterComponent();
		R->SetWorldLocationAndRotation(GenAt[f], FRotator(0.f, 90.f + f * 25.f, 0.f));
		Generals.Add(R);
		const FLinearColor Fc = EyeFaction::Color(f);
		// il corpo, disteso (la testa verso +X)
		if (f == 0)
		{
			// SEGUACI: corazza nera, l'occhio rosso sul petto, le ali nere aperte sull'erba, il casco con la visiera
			Box(R, FVector(0, 0, 14), FVector(90, 48, 26), FLinearColor(0.03f, 0.03f, 0.035f));
			Box(R, FVector(10, 0, 28), FVector(14, 14, 4), FLinearColor(1.f, 0.1f, 0.05f), 6.f, FRotator::ZeroRotator, TEXT("Sphere"));
			Box(R, FVector(60, 0, 16), FVector(30, 28, 28), FLinearColor(0.05f, 0.05f, 0.06f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			Box(R, FVector(72, 0, 20), FVector(6, 22, 8), FLinearColor(0.8f, 0.08f, 0.05f), 3.f);
			for (int32 s = -1; s <= 1; s += 2)
			{
				Box(R, FVector(-10, s * 70.f, 4), FVector(70, 90, 3), FLinearColor(0.02f, 0.02f, 0.02f), 0.f, FRotator(0.f, s * 20.f, 0.f));
				Box(R, FVector(-75, s * 14.f, 10), FVector(70, 16, 16), FLinearColor(0.04f, 0.04f, 0.045f));
			}
		}
		else if (f == 1)
		{
			// FEDELI: la tonaca bianca e oro, l'anello d'occhi attorno alla testa
			Box(R, FVector(-10, 0, 14), FVector(130, 56, 26), FLinearColor(0.85f, 0.82f, 0.74f));
			Box(R, FVector(-10, 0, 28), FVector(120, 8, 3), FLinearColor(1.f, 0.75f, 0.3f), 1.f);
			Box(R, FVector(62, 0, 16), FVector(26, 26, 26), FLinearColor(0.8f, 0.7f, 0.55f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 k = 0; k < 10; ++k)
			{
				const float A = k * 2.f * PI / 10.f;
				const FVector P(62.f + FMath::Cos(A) * 30.f, FMath::Sin(A) * 30.f, 18.f);
				Box(R, P, FVector(9, 9, 9), FLinearColor(1.f, 0.8f, 0.35f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
				Box(R, P + FVector(0, 0, 4), FVector(4, 4, 4), FLinearColor(0.9f, 0.6f, 0.15f), 4.f, FRotator::ZeroRotator, TEXT("Sphere"));
			}
		}
		else
		{
			// FNORD: il corpo di chitina verde, le zampe da ragno piegate verso il cielo
			Box(R, FVector(0, 0, 16), FVector(80, 50, 30), FLinearColor(0.05f, 0.22f, 0.05f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			Box(R, FVector(-60, 0, 18), FVector(70, 60, 40), FLinearColor(0.03f, 0.12f, 0.03f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			Box(R, FVector(50, 0, 18), FVector(26, 30, 22), FLinearColor(0.04f, 0.18f, 0.04f), 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			for (int32 e = -1; e <= 1; e += 2) { Box(R, FVector(62, e * 7.f, 22), FVector(6, 6, 6), FLinearColor(0.4f, 1.f, 0.3f), 5.f, FRotator::ZeroRotator, TEXT("Sphere")); }
			for (int32 k = 0; k < 6; ++k)
			{
				const float S = k < 3 ? 1.f : -1.f;
				const float X = 20.f - (k % 3) * 25.f;
				Box(R, FVector(X, S * 50.f, 40), FVector(8, 8, 70), FLinearColor(0.6f, 0.55f, 0.4f), 0.f, FRotator(0.f, 0.f, S * -35.f));
				Box(R, FVector(X, S * 75.f, 62), FVector(6, 6, 50), FLinearColor(0.05f, 0.2f, 0.05f), 0.f, FRotator(0.f, 0.f, S * 50.f));
			}
		}
		// la bandiera della fazione piantata accanto, e una luce che si vede da lontano
		Box(R, FVector(-30, -70, 110), FVector(5, 5, 220), FLinearColor(0.1f, 0.08f, 0.06f), 0.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Box(R, FVector(-30, -100, 190), FVector(4, 60, 44), Fc * 0.6f, 0.8f);
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(R);
		L->SetRelativeLocation(FVector(0, 0, 120));
		L->SetLightColor(Fc);
		L->SetIntensity(2500.f);
		L->SetAttenuationRadius(700.f);
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
}

// ----------------------------------------------------------------------
// La nave rubata: un piccolo caccia, ti sta attorno (cabina) mentre voli
// ----------------------------------------------------------------------
void AEyeIntro::BuildShip()
{
	Ship = NewObject<USceneComponent>(this);
	Ship->SetupAttachment(RootComponent);
	Ship->RegisterComponent();
	const FLinearColor Hull(0.16f, 0.17f, 0.19f), Dark(0.05f, 0.05f, 0.06f), Rust(0.35f, 0.15f, 0.06f);
	Box(Ship, FVector(120, 0, -70), FVector(520, 170, 60), Hull);                  // lo scafo sotto di te
	Box(Ship, FVector(390, 0, -40), FVector(120, 110, 50), Hull, 0.f, FRotator(-12.f, 0.f, 0.f));   // il muso
	Box(Ship, FVector(-60, 0, -10), FVector(140, 170, 120), Dark);               // lo schienale e i motori dietro
	for (int32 s = -1; s <= 1; s += 2)
	{
		Box(Ship, FVector(60, s * 95.f, -20), FVector(260, 20, 70), Hull);      // le fiancate della cabina
		Box(Ship, FVector(0, s * 330.f, -60), FVector(240, 420, 14), Rust, 0.f, FRotator(0.f, s * 12.f, s * -6.f));   // le ali
		Box(Ship, FVector(-160, s * 70.f, -40), FVector(80, 50, 50), Dark, 0.f, FRotator(0.f, 90.f, 0.f), TEXT("Cylinder"));
		Box(Ship, FVector(-200, s * 70.f, -40), FVector(10, 40, 40), FLinearColor(0.4f, 0.7f, 1.f), 8.f, FRotator(0.f, 90.f, 0.f), TEXT("Cylinder"));
		Box(Ship, FVector(180, s * 80.f, 50), FVector(10, 10, 110), Dark, 0.f, FRotator(-25.f, 0.f, s * 10.f));   // i montanti del vetro
	}
	Box(Ship, FVector(190, 0, -5), FVector(70, 120, 30), Dark);                    // il cruscotto
	Box(Ship, FVector(215, -25, 12), FVector(4, 30, 18), FLinearColor(0.2f, 0.8f, 1.f), 3.f);
	Box(Ship, FVector(215, 25, 12), FVector(4, 30, 18), FLinearColor(1.f, 0.3f, 0.1f), 3.f);
	Fire = NewObject<UPointLightComponent>(this);
	Fire->SetupAttachment(Ship);
	Fire->SetRelativeLocation(FVector(-150, 0, 40));
	Fire->SetLightColor(FLinearColor(1.f, 0.45f, 0.15f));
	Fire->SetIntensity(0.f);
	Fire->SetAttenuationRadius(1200.f);
	Fire->SetCastShadows(false);
	Fire->RegisterComponent();
}

// ----------------------------------------------------------------------
void AEyeIntro::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	StepT += Dt;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W) { return; }
	const UEyeSessions* Ses = UEyeSessions::Get(this);
	const bool bMenuClosed = !Ses || Ses->bMenuDone || FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	switch (Step)
	{
	case EStep::Setup:
	{
		// il campo vicino a dove nasci; il mondo si carica attorno al campo (li' c'e' il menu)
		if (Field.IsZero()) { if (StepT < 1.f || !FindField(Me)) { return; } }
		if (!bMenuClosed || IsWanted()) { W->Focus = Field; W->bHasFocus = true; }
		if (W->IsAreaReady(Field, 2)) { BuildField(); Step = EStep::Menu; StepT = 0.f; }
		else if (bMenuClosed && !IsWanted()) { Step = EStep::Done; W->Focus = Me->GetActorLocation(); }   // continua: niente missione
		return;
	}
	case EStep::Menu:
	{
		if (!bMenuClosed) { W->Focus = Field; return; }
		if (!IsWanted())
		{
			// CONTINUA (o missione saltata): si torna alla base
			W->Focus = Me->GetActorLocation();
			Step = EStep::Done;
			return;
		}
		if (GConfig) { GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("IntroPending"), 0, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
		BuildShip();
		Me->SetRiding(true);
		Step = EStep::Fly;
		StepT = 0.f;
		Said = -1;
		UE_LOG(LogTemp, Display, TEXT("EyeIntro: si parte (la nave rubata)"));
		return;
	}
	case EStep::Fly: UpdateFly(Dt, Me); return;
	case EStep::Choose: UpdateChoose(Dt, Me); return;
	default:
		if (bTest && StepT > 14.f) { FPlatformMisc::RequestExit(false); }   // la prova finisce da sola
		if (Fire) { Fire->SetIntensity(6000.f + FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 3.f) * 3000.f); }
		return;
	}
}

void AEyeIntro::UpdateFly(float Dt, AEyeSurvivor* Me)
{
	// la rotta: da lontano, alta, verso il campo; al guasto picchia giu' e si schianta nel campo
	constexpr float Dur = 14.f, Break = 5.5f;
	const FVector Dir = FVector(1.f, 0.35f, 0.f).GetSafeNormal();
	const float Far = 1500.f * VoxelSize, High = 260.f * VoxelSize;
	const float A = FMath::Clamp(StepT / Dur, 0.f, 1.f);
	const float Dist = Far * (1.f - A);
	float Up = High;
	if (StepT > Break) { const float Q = FMath::Clamp((StepT - Break) / (Dur - Break), 0.f, 1.f); Up = High * (1.f - Q * Q); }
	FVector P = Field - Dir * Dist + FVector(0.f, 0.f, Up + 200.f);
	// il guasto: la nave sbanda e trema
	float Roll = 0.f, PitchD = -6.f;
	if (StepT > Break)
	{
		const float Q = (StepT - Break);
		Roll = FMath::Sin(Q * 4.3f) * (12.f + Q * 4.f);
		PitchD = -8.f - FMath::Min(Q * 6.f, 28.f);
		P += FVector(0.f, 0.f, FMath::PerlinNoise1D(Q * 9.f) * 40.f);
	}
	Me->Teleport(P);
	const float Yaw = Dir.Rotation().Yaw;
	Me->SetView(Yaw, PitchD);
	if (Ship)
	{
		Ship->SetWorldLocationAndRotation(P + FVector(0, 0, 150.f), FRotator(PitchD * 0.6f, Yaw, Roll));
		if (Fire) { Fire->SetIntensity(StepT > Break ? 5000.f + FMath::FRand() * 4000.f : 0.f); }
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (StepT > Break && FX && Ship)
	{
		const FVector Back = Ship->GetComponentLocation() - Dir * 260.f;
		if (FMath::FRand() < 0.6f) { FX->Smoke(Back, 1, 60.f, FLinearColor(0.08f, 0.07f, 0.06f), 3.f, 30.f); }
		if (FMath::FRand() < 0.15f) { FX->Sparks(Back, -Dir, 6, FLinearColor(1.f, 0.6f, 0.2f), 600.f); }
	}
	// le parole
	auto Say = [&](int32 K, float At, const TCHAR* Msg, bool bBig)
	{
		if (Said < K && StepT >= At) { Said = K; Me->ShowMessage(Msg, 4.5f, bBig); }
	};
	Say(0, 0.2f, TEXT("HAI RUBATO UNA NAVE AI PREDONI DEL CIELO. NESSUNO TI INSEGUE... PER ORA."), false);
	if (Said < 1 && StepT >= Break)
	{
		Said = 1;
		Me->ShowMessage(TEXT("GUASTO! IL SALTO SI E' ACCESO DA SOLO: SEI FINITO NEL SISTEMA DELLA GUERRA. MOTORI IN FIAMME!"), 4.5f, true);
		if (FX) { FX->Flash(P, FLinearColor(0.7f, 0.85f, 1.f), 60000.f, 3000.f, 0.25f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), P, 1.f, 0.8f, 8000.f); }
		AEyeSurvivor::Shake(this, P, 1.f, 3000.f);
	}
	Say(2, Break + 4.5f, TEXT("PRECIPITI!"), true);
	if (Said == 2 && StepT > Break + 4.5f && FMath::FRand() < 0.05f) { AEyeSurvivor::Shake(this, P, 0.6f, 3000.f); }
	if (bTest && StepT > 3.f && StepT - Dt <= 3.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeIntro_volo"), true, false); }
	if (bTest && StepT > Break + 3.f && StepT - Dt <= Break + 3.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeIntro_guasto"), true, false); }
	if (StepT < Dur) { return; }

	// LO SCHIANTO
	const FVector Crash = Field - Dir * 14.f * VoxelSize;
	if (FX)
	{
		FX->Fireball(Crash, 600.f);
		FX->Flash(Crash, FLinearColor(1.f, 0.6f, 0.3f), 80000.f, 4000.f, 0.4f);
		FX->Smoke(Crash, 10, 120.f, FLinearColor(0.06f, 0.05f, 0.05f), 8.f, 80.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), Crash, 1.f, 0.8f, 12000.f); }
	AEyeSurvivor::Shake(this, Crash, 2.f, 4000.f);
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		EyeNet::FApplyScope NoNet;
		// il solco dello schianto: terra bruciata e qualche fiamma
		const FIntVector C = AEyeVoxelWorld::ToVoxel(Crash);
		for (int32 k = -10; k <= 6; ++k)
		for (int32 w = -3; w <= 3; ++w)
		{
			const FIntVector V = C + FIntVector(FMath::RoundToInt(Dir.X * k - Dir.Y * w), FMath::RoundToInt(Dir.Y * k + Dir.X * w), -1);
			W->SetVoxel(V, (FMath::Abs(w) < 2 && Hash01(Hash(V.X, V.Y, 0xF17Eu)) < 0.2f) ? Ember : Scorched);
			W->SetVoxel(V + FIntVector(0, 0, 1), 0);
		}
	}
	if (Ship)
	{
		Ship->SetWorldLocationAndRotation(Crash + FVector(0, 0, 60.f), FRotator(-9.f, Dir.Rotation().Yaw + 18.f, 14.f));
	}
	Me->SetRiding(false);
	Me->Teleport(Field + FVector(-6.f * VoxelSize, -3.f * VoxelSize, 30.f));
	Me->SetView(Dir.Rotation().Yaw, -8.f);
	Me->ShowMessage(TEXT("TI SEI SCHIANTATO. NEL CAMPO CI SONO TRE GENERALI MORTI, UNO PER FAZIONE: PRENDI IL CORPO DI UNO (F) E SARAI DEI SUOI."), 8.f, true);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		Bot->PlaceAt(Field + FVector(-3.f * VoxelSize, 3.f * VoxelSize, 0.f), 0.f);
		Bot->Say(TEXT("Sei vivo. Io pure, a pezzi. Quei tre sono generali: scegline uno. Il suo corpo e' il tuo lasciapassare."));
	}
	Step = EStep::Choose;
	StepT = 0.f;
	UE_LOG(LogTemp, Display, TEXT("EyeIntro: schianto nel campo"));
}

void AEyeIntro::UpdateChoose(float Dt, AEyeSurvivor* Me)
{
	if (Fire) { Fire->SetIntensity(6000.f + FMath::PerlinNoise1D(GetWorld()->GetTimeSeconds() * 3.f) * 3000.f); }
	if (Ship && FMath::FRand() < 0.2f)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Ship->GetComponentLocation() + FVector(0, 0, 80.f), 1, 70.f, FLinearColor(0.07f, 0.06f, 0.05f), 5.f, 70.f); }
	}
	if (bTest)
	{
		// la prova: foto del campo, poi prende il generale dei Fedeli
		if (StepT > 2.f && StepT - Dt <= 2.f)
		{
			Me->Teleport(Field + FVector(-12.f * VoxelSize, 0.f, 40.f));
			const FRotator R = (Field - (Field + FVector(-12.f * VoxelSize, 0.f, 200.f))).Rotation();
			Me->SetView(R.Yaw, R.Pitch);
		}
		if (StepT > 5.f && StepT - Dt <= 5.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeIntro_campo"), true, false); }
		if (StepT > 7.f) { Choose(Me, 1); }
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Look = PC->PlayerCameraManager->GetCameraRotation().Vector();
	int32 Best = -1;
	float BestDot = 0.93f;
	for (int32 f = 0; f < 3; ++f)
	{
		const FVector To = GenAt[f] + FVector(0, 0, 20.f) - Eye;
		if (To.Size() > 420.f) { continue; }
		const float D = FVector::DotProduct(To.GetSafeNormal(), Look);
		if (D > BestDot) { BestDot = D; Best = f; }
	}
	if (Best < 0)
	{
		if (StepT > 12.f && FMath::Fmod(StepT, 15.f) < Dt) { Me->ShowMessage(TEXT("AVVICINATI A UN GENERALE E GUARDALO: F PER PRENDERE IL SUO CORPO"), 3.f); }
		return;
	}
	Me->ShowMessage(FString::Printf(TEXT("[F] PRENDI IL CORPO DEL GENERALE %s"), GenName(Best)), 0.25f, false);
	if (PC->WasInputKeyJustPressed(EKeys::F)) { Choose(Me, Best); }
}

void AEyeIntro::Choose(AEyeSurvivor* Me, int32 Fac)
{
	if (UEyeSessions* S = UEyeSessions::Get(this)) { S->SetFaction(Fac); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(GenAt[Fac], EyeFaction::Color(Fac), 50000.f, 1500.f, 0.6f); }
	UE_LOG(LogTemp, Display, TEXT("EyeIntro: preso il corpo del generale %s"), GenName(Fac));
	StepT = 0.f;
	Step = EStep::Done;
	Me->BeginAfterIntro();
	if (bTest) { FScreenshotRequest::RequestScreenshot(TEXT("EyeIntro_scelto"), true, false); }
}
