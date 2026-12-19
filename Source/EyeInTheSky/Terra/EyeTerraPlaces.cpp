#include "Terra/EyeTerraPlaces.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Components/AudioComponent.h"
#include "Core/EyeAssets.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "FileMediaSource.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MediaPlayer.h"
#include "MediaSoundComponent.h"
#include "MediaTexture.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

using namespace EyeTerra;

namespace
{
	constexpr float ActivateDist = 22000.f;     // 220 m
	constexpr float DeactivateDist = 40000.f;   // 400 m
	constexpr int32 MaxPlayers = 2;

	AEyeSurvivor* ThePlayer(const UObject* Ctx)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
}

AEyeTerraPlaces::AEyeTerraPlaces()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeTerraPlaces* AEyeTerraPlaces::Get(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeTerraPlaces> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeTerraPlaces> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	return nullptr;
}

void AEyeTerraPlaces::BeginPlay()
{
	Super::BeginPlay();
	if (!bScreensOn) { return; }   // niente schermi: niente video ne' lettori
	FindVideos();
	for (int32 i = 0; i < MaxPlayers; ++i)
	{
		UMediaPlayer* MP = NewObject<UMediaPlayer>(this);
		MP->PlayOnOpen = true;
		MP->SetLooping(false);   // un video alla volta: finito uno, passa il prossimo
		UMediaTexture* Tex = NewObject<UMediaTexture>(this);
		Tex->SetMediaPlayer(MP);
		Tex->UpdateResource();
		UFileMediaSource* Src = NewObject<UFileMediaSource>(this);
		Players.Add(MP);
		Textures.Add(Tex);
		Sources.Add(Src);
		SlotScreen.Add(INDEX_NONE);
		SlotVideo.Add(INDEX_NONE);
	}
}

void AEyeTerraPlaces::EndPlay(const EEndPlayReason::Type Reason)
{
	for (UMediaPlayer* MP : Players)
	{
		if (MP) { MP->Close(); }
	}
	Super::EndPlay(Reason);
}

void AEyeTerraPlaces::FindVideos()
{
	FString Dir = TEXT("I:/portfolio/video gioco");
	FString Override;
	if (FParse::Value(FCommandLine::Get(), TEXT("EyeVideos="), Override) && !Override.IsEmpty())
	{
		Dir = Override;
	}
	TArray<FString> Found;
	IFileManager::Get().FindFilesRecursive(Found, *Dir, TEXT("*.mp4"), true, false);
	Found.Sort();
	Videos = Found;
	UE_LOG(LogTemp, Display, TEXT("EyeTerraPlaces: %d video in %s"), Videos.Num(), *Dir);
}

FVector AEyeTerraPlaces::PlaceLocation(const FPlace& P)
{
	if (P.Type == EPlace::Metro)
	{
		// l'ingresso della scala
		return FVector((P.Center.X - 7 + 3.5f) * VoxelSize, (P.Center.Y - 7) * VoxelSize, P.Ground * VoxelSize);
	}
	if (P.Type == EPlace::Supermarket)
	{
		return FVector(P.Center.X * VoxelSize, (P.Center.Y - P.Floor) * VoxelSize, P.Ground * VoxelSize);
	}
	return FVector(P.Center.X * VoxelSize, P.Center.Y * VoxelSize, P.Ground * VoxelSize);
}

const FPlace* AEyeTerraPlaces::PlaceAt(const FVector& Pos, float Margin) const
{
	for (const FPlace& P : Near)
	{
		const float R = (P.Type == EPlace::Supermarket ? FMath::Max(P.Radius, P.Floor) : P.Radius) * VoxelSize + Margin;
		if (FVector2D::Distance(FVector2D(Pos), FVector2D(P.Center) * VoxelSize) < R) { return &P; }
	}
	return nullptr;
}

EyeItems::ELoot AEyeTerraPlaces::LootTableAt(const FVector& Pos) const
{
	using EyeItems::ELoot;
	if (const FPlace* P = PlaceAt(Pos, 300.f))
	{
		switch (P->Type)
		{
		case EPlace::BanditOutpost: case EPlace::BanditFort: return ELoot::Bandit;
		case EPlace::CivilOutpost: return ELoot::Civil;
		case EPlace::CelestialBase: return ELoot::Celestial;
		case EPlace::Supermarket: return ELoot::Market;
		case EPlace::Metro: return ELoot::Metro;
		case EPlace::Bunker: return ELoot::Bandit;   // le casse militari dell'armeria
		default: break;
		}
	}
	return ELoot::City;
}

bool AEyeTerraPlaces::FindNearest(EPlace Type, const FVector& From, FPlace& Out, bool bKnownOnly) const
{
	float BestD = 1e12f;
	bool bFound = false;
	auto Try = [&](const FPlace& P)
	{
		if (P.Type != Type) { return; }
		const float D = FVector2D::Distance(FVector2D(From), FVector2D(P.Center) * VoxelSize);
		if (D < BestD) { BestD = D; Out = P; bFound = true; }
	};
	for (const TPair<uint64, FPlace>& It : Known) { Try(It.Value); }
	if (!bKnownOnly)
	{
		for (const FPlace& P : Near) { Try(P); }
	}
	return bFound;
}

int32 AEyeTerraPlaces::CountVisited(EPlace Type) const
{
	int32 N = 0;
	for (uint64 Id : Visited)
	{
		if (const FPlace* P = Known.Find(Id)) { N += (P->Type == Type) ? 1 : 0; }
	}
	return N;
}

int32 AEyeTerraPlaces::GetPlayingCount() const
{
	// un solo lettore per tutti: in onda = gli schermi vivi accesi mentre il video scorre
	if (Players.Num() == 0 || !Players[0] || !Players[0]->IsPlaying()) { return 0; }
	int32 N = 0;
	for (const FEyeScreen& S : Screens) { N += (S.Slot != INDEX_NONE && !S.bBroken) ? 1 : 0; }
	return N;
}

bool AEyeTerraPlaces::GetNearestScreen(const FVector& From, FVector& OutPos) const
{
	float Best = 1e12f;
	for (const FEyeScreen& S : Screens)
	{
		const float D = FVector::DistSquared(S.Pos, From);
		if (!S.bBroken && D < Best) { Best = D; OutPos = S.Pos; }
	}
	return Best < 1e12f;
}

FString AEyeTerraPlaces::GetVideoDebug() const
{
	if (Videos.Num() == 0 || Players.Num() == 0 || !Players[0]) { return TEXT("nessun video"); }
	const UMediaPlayer* MP = Players[0];
	const UMediaTexture* Tex = Textures.Num() ? Textures[0].Get() : nullptr;
	return FString::Printf(TEXT("%s [%s%s%s] %.1fs / %.1fs, immagine %dx%d"), *FPaths::GetCleanFilename(Videos[CurrentVideo]),
		MP->IsPlaying() ? TEXT("va") : TEXT(""), MP->IsPreparing() ? TEXT("prepara") : TEXT(""), bVideoOpen ? TEXT("") : TEXT(" chiuso"),
		MP->GetTime().GetTotalSeconds(), MP->GetDuration().GetTotalSeconds(), Tex ? (int32)Tex->GetWidth() : 0, Tex ? (int32)Tex->GetHeight() : 0);
}

// ----------------------------------------------------------------------
// Mesh e radici
// ----------------------------------------------------------------------
USceneComponent* AEyeTerraPlaces::NewRoot(const FVector& At, const FRotator& Rot)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->SetWorldLocationAndRotation(At, Rot);
	R->RegisterComponent();
	return R;
}

UStaticMeshComponent* AEyeTerraPlaces::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::Shape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->RegisterComponent();
	return M;
}

void AEyeTerraPlaces::BuildSpire(const FPlace& P)
{
	// La guglia: dalla cima della torre di blocchi (al tetto del mondo) sale
	// ancora per chilometri, sempre piu' sottile, con anelli d'oro; in cima
	// un'aureola enorme.
	Spires.Add(P.Id);
	const FVector Base(P.Center.X * VoxelSize + 25.f, P.Center.Y * VoxelSize + 25.f, (WorldHeight - 2) * VoxelSize);
	USceneComponent* R = NewRoot(Base);
	const FLinearColor White(0.85f, 0.84f, 0.8f), Gold(1.f, 0.72f, 0.25f);
	float Z = 0.f;
	float Rad = 700.f;
	for (int32 s = 0; s < 8; ++s)
	{
		const float H = 16000.f;
		UStaticMeshComponent* M = Box(R, FVector(0, 0, Z + H * 0.5f), FVector(Rad * 2.f, Rad * 2.f, H), White, 0.4f, 0.f, 0.6f + s * 0.15f, FRotator::ZeroRotator, TEXT("Cylinder"));
		M->bNeverDistanceCull = true;
		M->SetCastShadow(false);
		UStaticMeshComponent* Ring = Box(R, FVector(0, 0, Z + H), FVector(Rad * 3.2f, Rad * 3.2f, 300.f), Gold, 0.3f, 1.f, 5.f, FRotator::ZeroRotator, TEXT("Cylinder"));
		Ring->bNeverDistanceCull = true;
		Ring->SetCastShadow(false);
		Z += H;
		Rad *= 0.82f;
	}
	// l'aureola in cima
	for (int32 i = 0; i < 28; ++i)
	{
		const float A = i * 2.f * PI / 28.f;
		UStaticMeshComponent* M = Box(R, FVector(FMath::Cos(A) * 9000.f, FMath::Sin(A) * 9000.f, Z + 2000.f), FVector(2200, 600, 600), Gold, 0.3f, 0.f, 12.f, FRotator(0.f, A * 57.2958f + 90.f, 0.f));
		M->bNeverDistanceCull = true;
		M->SetCastShadow(false);
	}
}

void AEyeTerraPlaces::BuildWonder(const FPlace& P)
{
	Wonders.Add(P.Id);
	const float G = P.Ground * VoxelSize;
	const FVector C(P.Center.X * VoxelSize + 25.f, P.Center.Y * VoxelSize + 25.f, G);
	FRandomStream Rn((int32)(P.Seed & 0x7FFFFFFF));
	auto Add = [&](const FVector& At, const FRotator& Spin, float Bob) -> USceneComponent*
	{
		FWonderShape S;
		S.Root = NewRoot(At);
		S.Base = At;
		S.Spin = Spin;
		S.Bob = Bob;
		S.Phase = Rn.FRandRange(0.f, 6.f);
		WonderShapes.Add(S);
		return S.Root;
	};
	if (P.Type == EPlace::Monolith)
	{
		const int32 Kind = (int32)(P.Seed % 3u);
		// sempre: un solido nero enorme, di traverso, alto sopra la piazza, che gira su se stesso
		{
			USceneComponent* R = Add(C + FVector(0, 0, 4200.f + Kind * 600.f), FRotator(3.f, 7.f, 2.f), 120.f);
			UStaticMeshComponent* M = Box(R, FVector::ZeroVector, FVector(1400.f), FLinearColor(0.004f, 0.004f, 0.005f), 0.05f, 1.f, 0.f, FRotator(35.f, 45.f, 0.f));
			M->bNeverDistanceCull = true;
			M->SetCastShadow(true);
			// sotto, un occhio rosso acceso che guarda la piazza
			UStaticMeshComponent* L = Box(R, FVector(0, 0, -1350.f), FVector(360.f), FLinearColor(1.f, 0.06f, 0.02f), 0.5f, 0.f, 40.f, FRotator::ZeroRotator, TEXT("Sphere"));
			L->bNeverDistanceCull = true;
		}
		// una sfera a specchio piu' in alto, che riflette il cielo e l'Occhio
		{
			USceneComponent* R = Add(C + FVector(Rn.FRandRange(-1500.f, 1500.f), Rn.FRandRange(-1500.f, 1500.f), 7800.f), FRotator(0.f, 4.f, 0.f), 300.f);
			UStaticMeshComponent* M = Box(R, FVector::ZeroVector, FVector(1800.f), FLinearColor(0.9f, 0.9f, 0.92f), 0.02f, 1.f, 0.f, FRotator::ZeroRotator, TEXT("Sphere"));
			M->bNeverDistanceCull = true;
			M->SetCastShadow(true);
		}
		// l'aureola: un anello di lame d'oro che gira attorno al cubo, inclinato
		{
			USceneComponent* R = Add(C + FVector(0, 0, 4200.f + Kind * 600.f), FRotator(0.f, -11.f, 0.f), 120.f);
			R->SetRelativeRotation(FRotator(20.f, 0.f, 12.f));
			for (int32 i = 0; i < 36; ++i)
			{
				const float A = i * 2.f * PI / 36.f;
				UStaticMeshComponent* M = Box(R, FVector(FMath::Cos(A) * 2200.f, FMath::Sin(A) * 2200.f, 0.f), FVector(320.f, 60.f, 60.f), FLinearColor(1.f, 0.7f, 0.25f), 0.3f, 1.f, 3.f, FRotator(0.f, A * 57.2958f + 90.f, 0.f));
				M->bNeverDistanceCull = true;
			}
		}
		// e piccoli tetraedri neri che orbitano lenti
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector At = C + FVector(Rn.FRandRange(-2600.f, 2600.f), Rn.FRandRange(-2600.f, 2600.f), Rn.FRandRange(1600.f, 3200.f));
			USceneComponent* R = Add(At, FRotator(Rn.FRandRange(-20.f, 20.f), Rn.FRandRange(-30.f, 30.f), Rn.FRandRange(-20.f, 20.f)), Rn.FRandRange(60.f, 200.f));
			UStaticMeshComponent* M = Box(R, FVector::ZeroVector, FVector(Rn.FRandRange(150.f, 380.f)), FLinearColor(0.01f, 0.01f, 0.012f), 0.1f, 1.f, 0.f, FRotator(Rn.FRandRange(0.f, 90.f), 0.f, 0.f), TEXT("Cone"));
			M->bNeverDistanceCull = true;
			M->SetCastShadow(true);
		}
	}
	else if (P.Type == EPlace::Skyscraper)
	{
		// sul tetto del grattacielo, la luce rossa dell'antenna lampeggia: la vedi da lontano, nella nebbia
		const int32 W = 18 + (int32)(P.Seed % 3u) * 2;
		const float Roof = (P.Ground + FMath::Max(3, P.Floor / 8) * 8 + 13) * VoxelSize;
		const FVector At((P.Center.X - W / 2 + 5) * VoxelSize + 25.f, (P.Center.Y - W / 2 + W - 5) * VoxelSize + 25.f, Roof + 25.f);
		USceneComponent* R = Add(At, FRotator::ZeroRotator, 0.f);
		UStaticMeshComponent* M = Box(R, FVector::ZeroVector, FVector(60.f), FLinearColor(1.f, 0.05f, 0.02f), 0.5f, 0.f, 80.f, FRotator::ZeroRotator, TEXT("Sphere"));
		M->bNeverDistanceCull = true;
		M->SetCastShadow(false);
	}
}

void AEyeTerraPlaces::UpdateWonders(float Dt)
{
	WonderTime += Dt;
	// (Manu) piu' leggero: solo le meraviglie di questo pianeta, quelle vicine sempre e le lontane una volta ogni 8 (a turno)
	static uint32 Turn = 0;
	++Turn;
	const AEyeSurvivor* Viewer = ThePlayer(this);
	const FVector Me = Viewer ? Viewer->GetActorLocation() : FVector::ZeroVector;
	uint32 Idx = 0;
	for (FWonderShape& S : WonderShapes)
	{
		++Idx;
		if (!S.Root) { continue; }
		const double D = FVector::Dist2D(S.Base, Me);
		if (Viewer && D > 2000000.0) { continue; }
		const bool bBlink = S.Spin.IsZero() && S.Bob == 0.f;
		const bool bSlow = Viewer && !bBlink && D > 30000.0;
		if (bSlow && ((Idx + Turn) % 8) != 0) { continue; }
		const float Step = bSlow ? Dt * 8.f : Dt;
		if (S.Spin.IsZero() && S.Bob == 0.f)
		{
			// le luci delle antenne: un lampo ogni due secondi
			const bool bOn = FMath::Fmod(WonderTime + S.Phase, 2.f) < 0.25f;
			if (S.Root->GetVisibleFlag() != bOn) { S.Root->SetVisibility(bOn, true); }
			continue;
		}
		S.Root->SetWorldLocation(S.Base + FVector(0, 0, FMath::Sin(WonderTime * 0.35f + S.Phase) * S.Bob));
		S.Root->AddLocalRotation(S.Spin * Step);
	}
}

// ----------------------------------------------------------------------
// Gli abitanti
// ----------------------------------------------------------------------
AEyeTerraEnemy* AEyeTerraPlaces::SpawnNpc(FActive& A, EEyeEnemyKind Kind, float VX, float VY, float FloorZ, uint8 Team, bool bHostile, bool bArmed, float HomeRadius, uint8 TraderKind)
{
	// in rete gli abitanti li mette chi ospita (e arrivano a tutti)
	if (EyeNet::IsClient(this)) { return nullptr; }
	UWorld* World = GetWorld();
	const FVector At(VX * VoxelSize, VY * VoxelSize, FloorZ * VoxelSize + 2.f);
	const FTransform Xf(FRotator::ZeroRotator, At);
	AEyeTerraEnemy* E = World->SpawnActorDeferred<AEyeTerraEnemy>(AEyeTerraEnemy::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!E)
	{
		return nullptr;
	}
	E->Setup(Kind);
	E->SetTeam(Team, bHostile);
	E->SetArmed(bArmed);
	E->PlaceId = A.P.Id;
	E->TraderKind = TraderKind;
	UGameplayStatics::FinishSpawningActor(E, Xf);
	E->SetHome(At, HomeRadius);
	A.Npcs.Add(E);
	return E;
}

void AEyeTerraPlaces::Activate(FActive& A)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FPlace& P = A.P;
	if (A.bSpawned || !W || !W->IsGeneratedAt(PlaceLocation(P)))
	{
		return;
	}
	A.bSpawned = true;
	const int32 DeadHere = Dead.FindRef(P.Id);
	const bool bAngry = Angry.Contains(P.Id);
	int32 Skip = DeadHere;
	auto Npc = [&](EEyeEnemyKind K, float X, float Y, float Z, uint8 Team, bool bHostile, bool bArmed, float HomeR, uint8 Trader = 0) -> AEyeTerraEnemy*
	{
		if (Skip > 0) { --Skip; return nullptr; }
		return SpawnNpc(A, K, X, Y, Z, Team, bHostile, bArmed, HomeR, Trader);
	};
	const float CX = P.Center.X + 0.5f, CY = P.Center.Y + 0.5f;
	const float G = (float)P.Ground;
	const float R = P.Radius * VoxelSize;
	FRandomStream Rn((int32)(P.Seed & 0x7FFFFFFF));
	auto Ring = [&](float Frac) { const float Ang = Rn.FRandRange(0.f, 2.f * PI); return FVector2D(CX + FMath::Cos(Ang) * P.Radius * Frac, CY + FMath::Sin(Ang) * P.Radius * Frac); };
	switch (P.Type)
	{
	case EPlace::BanditOutpost:
	{
		Npc(EEyeEnemyKind::Trader, CX, CY + 3.6f, G, EyeTeam::Bandits, bAngry, false, 60.f, 0);
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector2D S = Ring(0.55f);
			Npc(i == 3 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, S.X, S.Y, G, EyeTeam::Bandits, bAngry, true, R * 0.6f);
		}
		break;
	}
	case EPlace::BanditFort:
		for (int32 i = 0; i < 8; ++i)
		{
			const FVector2D S = Ring(i < 4 ? 0.35f : 0.7f);
			Npc(i % 4 == 0 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, S.X, S.Y, G, EyeTeam::Bandits, true, true, R * 0.8f);
		}
		break;
	case EPlace::CivilOutpost:
	{
		Npc(EEyeEnemyKind::Trader, CX + 5.5f, CY + 0.5f, G, EyeTeam::Civilians, bAngry, false, 60.f, 1);
		for (int32 i = 0; i < 5; ++i)
		{
			const FVector2D S = Ring(0.5f);
			Npc(EEyeEnemyKind::Civilian, S.X, S.Y, G, EyeTeam::Civilians, bAngry, i < 2, R * 0.55f);
		}
		break;
	}
	case EPlace::CelestialBase:
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const FVector2D S = Ring(0.9f);
			const float Z = G + 30.f + i * 8.f;
			Npc(i == 2 ? EEyeEnemyKind::Wheel : EEyeEnemyKind::Celestial, S.X, S.Y, Z, EyeTeam::Celestials, true, true, R);
		}
		break;
	}
	case EPlace::Supermarket:
	{
		// l'insegna
		USceneComponent* Root = NewRoot(FVector(CX * VoxelSize, (P.Center.Y - P.Floor - 0.6f) * VoxelSize, (G + 12.f) * VoxelSize), FRotator(0.f, -90.f, 0.f));
		A.Roots.Add(Root);
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(Root);
		T->SetText(FText::FromString(TEXT("SUPERMERCATO")));
		T->SetWorldSize(260.f);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetTextRenderColor(FColor(255, 40, 30));
		T->RegisterComponent();
		// lo schermo gigante sopra il tetto
		AddScreen(A, FVector(CX * VoxelSize, (P.Center.Y - P.Floor + 1.f) * VoxelSize, (G + 10.f) * VoxelSize + 520.f), FRotator(0.f, -90.f, 0.f), FVector2D(1600.f, 900.f), true);
		if (Rn.FRand() < 0.5f)
		{
			Npc(EEyeEnemyKind::Raider, CX - 3.f, CY, G, EyeTeam::Monsters, true, true, 600.f);
			Npc(EEyeEnemyKind::Cutter, CX + 4.f, CY + 3.f, G, EyeTeam::Monsters, true, true, 600.f);
		}
		else
		{
			Npc(EEyeEnemyKind::Mourner, CX + 2.f, CY - 2.f, G, EyeTeam::Civilians, false, false, 500.f);
		}
		break;
	}
	case EPlace::Metro:
	{
		const int32 Steps = P.Ground - P.Floor - 1;
		const FIntPoint O = P.Center - FIntPoint(7, 7);
		const float Y0 = (float)(O.Y + Steps + 1);
		const float Hf = (float)P.Floor;
		static const uint8 Kinds[3] = { 2, 3, 4 };
		for (int32 s = 0; s < 3; ++s)
		{
			const float SX = O.X - 9 + s * 13 + 2.f;
			if (AEyeTerraEnemy* E = Npc(EEyeEnemyKind::Trader, SX, Y0 + 5.6f, Hf, EyeTeam::Civilians, bAngry, false, 40.f, Kinds[s]))
			{
				(void)E;
			}
		}
		for (int32 i = 0; i < 3; ++i)
		{
			Npc(EEyeEnemyKind::Civilian, O.X - 8 + i * 12 + Rn.FRandRange(0.f, 6.f), Y0 + 2.f, Hf, EyeTeam::Civilians, bAngry, i == 0, 500.f);
		}
		// lo schermo sopra l'ingresso, su due pali; e quello nella sala, oltre i binari
		AddScreen(A, FVector((O.X + 3.5f) * VoxelSize, (O.Y - 6.f) * VoxelSize, P.Ground * VoxelSize + 1100.f), FRotator(0.f, -90.f, 0.f), FVector2D(1600.f, 900.f), true);
		// (appeso alla parete dei binari, oltre la coda del vagone morto, girato verso la banchina)
		AddScreen(A, FVector((O.X + 16.5f) * VoxelSize, (Y0 + 13.f) * VoxelSize - 30.f, (Hf + 4.f) * VoxelSize), FRotator(0.f, -90.f, 0.f), FVector2D(540.f, 300.f), false);
		// luce calda nella sala
		USceneComponent* Root = NewRoot(FVector((O.X + 6.5f) * VoxelSize, (Y0 + 4.f) * VoxelSize, (Hf + 6.f) * VoxelSize));
		A.Roots.Add(Root);
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Root);
		L->SetIntensity(40000.f);
		L->SetAttenuationRadius(2500.f);
		L->SetLightColor(FLinearColor(1.f, 0.75f, 0.45f));
		L->SetCastShadows(false);
		L->RegisterComponent();
		break;
	}
	case EPlace::Bunker:
	{
		// il tuo bunker: nessuno, solo tu e il ragno. Lo schermo della sala comando, e le luci di casa
		const float Fz = (float)P.Floor;
		// lo schermo grande sopra le consolle, sulla parete nord della sala comando
		AddScreen(A, FVector(CX * VoxelSize, (P.Center.Y + 15.f) * VoxelSize - 6.f, (Fz + 6.f) * VoxelSize), FRotator(0.f, -90.f, 0.f), FVector2D(640.f, 360.f), false);
		// una luce per stanza (calde dove si vive, fredde dove si lavora); due fanno ombra
		struct FLamp { float X, Y; FLinearColor C; float I; bool bShadow; };
		for (const FLamp& Lp : {
			FLamp{ 0.f, 0.f, FLinearColor(1.f, 0.82f, 0.6f), 26000.f, true },        // sala comando
			FLamp{ -30.f, 15.f, FLinearColor(1.f, 0.7f, 0.42f), 18000.f, false },    // dormitorio
			FLamp{ -30.f, -15.f, FLinearColor(1.f, 0.85f, 0.65f), 20000.f, false },  // mensa
			FLamp{ 30.f, 15.f, FLinearColor(0.75f, 0.88f, 1.f), 20000.f, false },    // armeria
			FLamp{ 30.f, -15.f, FLinearColor(0.9f, 0.95f, 1.f), 22000.f, false },    // poligono
			FLamp{ 0.f, -22.f, FLinearColor(0.85f, 0.9f, 1.f), 22000.f, true },      // garage
			FLamp{ 0.f, 22.f, FLinearColor(1.f, 0.6f, 0.35f), 15000.f, false } })    // sala macchine
		{
			USceneComponent* Root = NewRoot(FVector((CX + Lp.X) * VoxelSize, (CY + Lp.Y) * VoxelSize, (Fz + 8.f) * VoxelSize));
			A.Roots.Add(Root);
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetupAttachment(Root);
			L->SetIntensity(Lp.I);
			L->SetAttenuationRadius(2200.f);
			L->SetSourceRadius(50.f);
			L->SetLightColor(Lp.C);
			L->SetCastShadows(Lp.bShadow);
			L->RegisterComponent();
		}
		break;
	}
	default:
		break;
	}
	ParkVehicle(P);
}

void AEyeTerraPlaces::ParkVehicle(const FPlace& P)
{
	EEyeVehicleKind Kind;
	switch (P.Type)
	{
	case EPlace::BanditFort: Kind = EEyeVehicleKind::Tank; break;
	case EPlace::BanditOutpost: Kind = EEyeVehicleKind::Jeep; break;
	case EPlace::Supermarket: case EPlace::Metro: case EPlace::CivilOutpost: Kind = EEyeVehicleKind::Sedan; break;
	default: return;
	}
	if (VehicleSpawned.Contains(P.Id)) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// un piazzale piano e libero appena fuori dal posto: si provano otto direzioni
	FRandomStream Rn((int32)((P.Seed >> 7) & 0x7FFFFFFF));
	const float Len = Kind == EEyeVehicleKind::Tank ? 360.f : 230.f, Wid = Kind == EEyeVehicleKind::Tank ? 180.f : 100.f;
	const float A0 = Rn.FRandRange(0.f, 2.f * PI);
	for (int32 Try = 0; Try < 16; ++Try)
	{
		const float Ang = A0 + Try * (PI / 4.f);
		const float D = (P.Radius * (Try < 8 ? 0.95f : 1.25f) + 6.f) * VoxelSize;
		const FVector C((P.Center.X + 0.5f) * VoxelSize + FMath::Cos(Ang) * D, (P.Center.Y + 0.5f) * VoxelSize + FMath::Sin(Ang) * D, 0.f);
		if (!W->IsGeneratedAt(C)) { continue; }
		const float Yaw = FMath::RadiansToDegrees(Ang) + 90.f;
		const FRotator R(0.f, Yaw, 0.f);
		const FVector Fx = R.Vector() * Len, Fy = FRotationMatrix(R).GetUnitAxis(EAxis::Y) * Wid;
		const float G0 = W->GroundZ(C);
		if (G0 < (WaterLevel + 1) * VoxelSize) { continue; }
		// terra vera sotto le ruote (non il cappello di un fungo, non una chioma), e cielo libero sopra
		auto Clear = [W](const FVector& Q, float Gq)
		{
			switch (W->GetVoxel(AEyeVoxelWorld::ToVoxel(FVector(Q.X, Q.Y, Gq - 25.f))) & 0x7F)
			{
			case FungusCap: case FungusGlow: case PaleCap: case LeafDark: case JellyGlow: case Bark: case Coral: case Plank: case Steel: case Hull: return false;
			default: break;
			}
			for (float Z = 60.f; Z <= 400.f; Z += 50.f)
			{
				if (W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Q.X, Q.Y, Gq + Z)))) { return false; }
			}
			return true;
		};
		bool bOk = Clear(C, G0);
		for (const FVector& Off : { Fx + Fy, Fx - Fy, -Fx + Fy, -Fx - Fy })
		{
			if (!bOk) { break; }
			const FVector Q = C + Off;
			const float Gq = W->GroundZ(Q);
			bOk = FMath::Abs(Gq - G0) <= 60.f && Clear(Q, Gq);
		}
		if (!bOk) { continue; }
		VehicleSpawned.Add(P.Id);
		AEyeVehicle::Spawn(GetWorld(), Kind, FVector(C.X, C.Y, G0), Yaw);
		UE_LOG(LogTemp, Display, TEXT("EyeTerraPlaces: %s parcheggiato a %s (%s)"), Kind == EEyeVehicleKind::Tank ? TEXT("carro") : (Kind == EEyeVehicleKind::Jeep ? TEXT("jeep") : TEXT("auto")), *C.ToString(), PlaceName(P.Type));
		return;
	}
}

void AEyeTerraPlaces::Deactivate(FActive& A)
{
	for (TWeakObjectPtr<AEyeTerraEnemy>& E : A.Npcs)
	{
		if (AEyeTerraEnemy* X = E.Get())
		{
			// chi e' vivo e non ti segue torna "a casa" (sparisce); i morti restano cadaveri finche' durano
			if (!X->IsDead() && !X->IsAlly()) { X->Destroy(); }
		}
	}
	A.Npcs.Reset();
	for (USceneComponent* R : A.Roots)
	{
		if (R) { R->DestroyComponent(true); }
	}
	A.Roots.Reset();
	// gli schermi di questo luogo
	for (int32 i = Screens.Num() - 1; i >= 0; --i)
	{
		FEyeScreen& S = Screens[i];
		if (S.Place != A.P.Id) { continue; }
		// il lettore e' condiviso: non si chiude, lo usano gli altri schermi
		if (S.Sound) { S.Sound->Stop(); S.Sound->DestroyComponent(); }
		Screens.RemoveAt(i);
	}
	A.bSpawned = false;
}

// ----------------------------------------------------------------------
// Gli schermi giganti
// ----------------------------------------------------------------------
void AEyeTerraPlaces::AddScreen(FActive& A, const FVector& Pos, const FRotator& Rot, const FVector2D& Size, bool bPoles)
{
	// TOLTI gli schermi con i video (richiesta dell'utente): non si costruiscono piu' da nessuna parte
	if (!bScreensOn) { return; }
	USceneComponent* R = NewRoot(Pos, Rot);
	A.Roots.Add(R);
	const FLinearColor Frame(0.04f, 0.04f, 0.045f);
	// la cornice e il retro
	Box(R, FVector(-14.f, 0.f, 0.f), FVector(20.f, Size.X + 60.f, Size.Y + 60.f), Frame, 0.6f, 0.7f);
	if (bPoles)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(R, FVector(-30.f, s * Size.X * 0.35f, -Size.Y * 0.5f - 600.f), FVector(40.f, 40.f, 1200.f), Frame, 0.6f, 0.8f);
		}
		// una fila di lampadine rosse sopra
		for (int32 i = 0; i < 12; ++i)
		{
			Box(R, FVector(-4.f, -Size.X * 0.5f + (i + 0.5f) * Size.X / 12.f, Size.Y * 0.5f + 45.f), FVector(16.f), FLinearColor(1.f, 0.1f, 0.05f), 0.3f, 0.f, 15.f, FRotator::ZeroRotator, TEXT("Sphere"));
		}
	}
	FEyeScreen S;
	S.Pos = Pos;
	S.Rot = Rot;
	S.Size = Size;
	S.Place = A.P.Id;
	S.Video = Videos.Num() ? (int32)((A.P.Id + Screens.Num() * 7u) % (uint64)Videos.Num()) : 0;
	const FIntVector BKey(FMath::RoundToInt(Pos.X / 100.f), FMath::RoundToInt(Pos.Y / 100.f), FMath::RoundToInt(Pos.Z / 100.f));
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(R);
	M->SetStaticMesh(EyeAssets::Shape(TEXT("Plane")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// il piano di Unreal sta in XY: lo metto in piedi, la faccia verso +X locale,
	// la U del video verso la destra di chi guarda (-Y), la V verso il basso
	M->SetRelativeLocationAndRotation(FVector(2.f, 0.f, 0.f), FRotationMatrix::MakeFromXY(FVector(0.f, -1.f, 0.f), FVector(0.f, 0.f, -1.f)).Rotator());
	M->SetRelativeScale3D(FVector(Size.X / 100.f, Size.Y / 100.f, 1.f));
	M->SetCastShadow(false);
	M->bNeverDistanceCull = true;
	UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Screen")), this);
	M->SetMaterial(0, Mid);
	M->RegisterComponent();
	Mid->SetScalarParameterValue(TEXT("Bright"), Videos.Num() ? 3.f : 0.6f);
	S.Mesh = M;
	S.Mid = Mid;
	if (BrokenScreens.Contains(BKey)) { S.bBroken = true; M->SetVisibility(false); }
	UMediaSoundComponent* Snd = NewObject<UMediaSoundComponent>(this);
	Snd->SetupAttachment(R);
	Snd->bAllowSpatialization = true;
	Snd->bOverrideAttenuation = true;
	Snd->AttenuationOverrides.bAttenuate = true;
	Snd->AttenuationOverrides.bSpatialize = true;
	Snd->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
	Snd->AttenuationOverrides.AttenuationShapeExtents = FVector(Size.X * 0.6f);
	Snd->AttenuationOverrides.FalloffDistance = Size.X * 4.f;
	Snd->RegisterComponent();
	Snd->SetVolumeMultiplier(1.6f);
	S.Sound = Snd;
	Screens.Add(S);
}

USceneComponent* AEyeTerraPlaces::AddFixedScreen(const FVector& Pos, const FRotator& Rot, const FVector2D& Size)
{
	Fixed.P.Id = 0xF1DEDull;
	if (!bScreensOn) { return nullptr; }
	AddScreen(Fixed, Pos, Rot, Size, false);
	return Fixed.Roots.Num() ? Fixed.Roots.Last() : nullptr;
}

void AEyeTerraPlaces::NextVideo()
{
	if (Videos.Num() == 0 || Players.Num() == 0) { return; }
	CurrentVideo = (CurrentVideo + 1) % Videos.Num();
	bVideoOpen = false;
}

void AEyeTerraPlaces::UpdateScreens(const FVector& PlayerPos)
{
	if (Videos.Num() == 0 || Players.Num() == 0)
	{
		return;
	}
	UMediaPlayer* MP = Players[0];
	// gli schermi accesi: quelli vivi entro 150 m. Mostrano TUTTI lo stesso video, nello stesso istante
	int32 Nearest = INDEX_NONE;
	float NearestD = 1e12f;
	bool bAny = false;
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		FEyeScreen& S = Screens[i];
		if (S.bBroken) { continue; }
		const float D = FVector::Dist(S.Pos, PlayerPos);
		const bool bOn = D < 15000.f;
		if (bOn)
		{
			bAny = true;
			if (D < NearestD) { NearestD = D; Nearest = i; }
		}
		if (bOn && S.Slot == INDEX_NONE)
		{
			S.Slot = 0;
			if (S.Mid) { S.Mid->SetTextureParameterValue(TEXT("Video"), Textures[0]); }
		}
		else if (!bOn && S.Slot != INDEX_NONE)
		{
			S.Slot = INDEX_NONE;
			if (S.Mid) { S.Mid->SetTextureParameterValue(TEXT("Video"), LoadObject<UTexture>(nullptr, TEXT("/Engine/EngineResources/Black.Black"))); }
			if (S.Sound) { S.Sound->Stop(); S.Sound->SetMediaPlayer(nullptr); }
		}
	}
	if (!bAny)
	{
		// nessuno schermo vicino: il video si ferma (riprende dallo stesso punto della lista)
		if (bVideoOpen) { MP->Close(); bVideoOpen = false; }
		return;
	}
	// il video: uno alla volta; quando finisce passa il prossimo
	const double Now = FPlatformTime::Seconds();
	if (!bVideoOpen)
	{
		Sources[0]->SetFilePath(Videos[CurrentVideo]);
		MP->OpenSource(Sources[0]);
		bVideoOpen = true;
		VideoOpenedAt = Now;
		SlotVideo[0] = CurrentVideo;
		UE_LOG(LogTemp, Display, TEXT("Schermi: %s"), *FPaths::GetCleanFilename(Videos[CurrentVideo]));
	}
	else if (Now - VideoOpenedAt > 3.0 && !MP->IsPlaying() && !MP->IsPreparing() && !MP->IsPaused())
	{
		NextVideo();
		return;
	}
	// si sente solo lo schermo piu' vicino (niente eco)
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		FEyeScreen& S = Screens[i];
		if (!S.Sound || S.bBroken) { continue; }
		if (i == Nearest) { if (S.Sound->GetMediaPlayer() != MP) { S.Sound->SetMediaPlayer(MP); S.Sound->Start(); } }
		else if (S.Sound->GetMediaPlayer()) { S.Sound->Stop(); S.Sound->SetMediaPlayer(nullptr); }
	}
}

// ----------------------------------------------------------------------
// Gli schermi si rompono: come tutto il resto
// ----------------------------------------------------------------------
void AEyeTerraPlaces::BreakScreen(int32 Index)
{
	if (!Screens.IsValidIndex(Index) || Screens[Index].bBroken) { return; }
	FEyeScreen& S = Screens[Index];
	S.bBroken = true;
	S.Slot = INDEX_NONE;
	BrokenScreens.Add(FIntVector(FMath::RoundToInt(S.Pos.X / 100.f), FMath::RoundToInt(S.Pos.Y / 100.f), FMath::RoundToInt(S.Pos.Z / 100.f)));
	if (S.Sound) { S.Sound->Stop(); S.Sound->SetMediaPlayer(nullptr); }
	if (S.Mesh) { S.Mesh->SetVisibility(false); }
	const FVector Normal = S.Rot.RotateVector(FVector::ForwardVector);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 k = 0; k < 14; ++k)
		{
			const FVector P = S.Pos + S.Rot.RotateVector(FVector(0.f, FMath::FRandRange(-0.5f, 0.5f) * S.Size.X, FMath::FRandRange(-0.5f, 0.5f) * S.Size.Y));
			FX->Sparks(P, Normal, 3, FLinearColor(0.7f, 0.85f, 1.f), 700.f);
		}
		FX->Debris(S.Pos, FLinearColor(0.6f, 0.75f, 0.85f), 40, Normal * 200.f, 900.f, 10.f);
		FX->Smoke(S.Pos, 8, 40.f, FLinearColor(0.2f, 0.2f, 0.2f), 5.f, 80.f);
		FX->Flash(S.Pos + Normal * 40.f, FLinearColor(0.6f, 0.8f, 1.f), 40000.f, 1800.f, 0.35f);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("glass_hit"), S.Pos, 1.f, 0.7f, 20000.f); }
}

bool AEyeTerraPlaces::HitScreens(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist)
{
	int32 Best = INDEX_NONE;
	float BestT = MaxDist;
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		const FEyeScreen& S = Screens[i];
		if (S.bBroken || !S.Mesh) { continue; }
		const FVector N = S.Rot.RotateVector(FVector::ForwardVector);
		const float Den = FVector::DotProduct(N, Dir);
		if (FMath::Abs(Den) < 1e-4f) { continue; }
		const float T = FVector::DotProduct(S.Pos - Start, N) / Den;
		if (T <= 0.f || T >= BestT) { continue; }
		const FVector Local = S.Rot.UnrotateVector(Start + Dir * T - S.Pos);
		if (FMath::Abs(Local.Y) <= S.Size.X * 0.5f && FMath::Abs(Local.Z) <= S.Size.Y * 0.5f) { Best = i; BestT = T; }
	}
	if (Best == INDEX_NONE) { return false; }
	OutDist = BestT;
	FEyeScreen& S = Screens[Best];
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(Start + Dir * BestT, -Dir, 6, FLinearColor(0.7f, 0.85f, 1.f), 600.f); }
	if (--S.Hp <= 0) { BreakScreen(Best); }
	else if (S.Mid) { S.Mid->SetScalarParameterValue(TEXT("Bright"), 1.2f + 0.8f * (S.Hp & 1)); }   // sfarfalla quando e' colpito
	return true;
}

void AEyeTerraPlaces::BreakScreensNear(const FVector& Center, float Radius)
{
	for (int32 i = 0; i < Screens.Num(); ++i)
	{
		if (!Screens[i].bBroken && FVector::Dist(Screens[i].Pos, Center) < Radius + FMath::Max(Screens[i].Size.X, Screens[i].Size.Y) * 0.5f) { BreakScreen(i); }
	}
}

// ----------------------------------------------------------------------
// Chi ti ha visto, chi e' arrabbiato
// ----------------------------------------------------------------------
void AEyeTerraPlaces::OnProvoked(AEyeTerraEnemy* E)
{
	if (!E || E->PlaceId == 0)
	{
		return;
	}
	const bool bFirst = !Angry.Contains(E->PlaceId);
	Angry.Add(E->PlaceId);
	if (FActive* A = Active.Find(E->PlaceId))
	{
		for (TWeakObjectPtr<AEyeTerraEnemy>& W : A->Npcs)
		{
			AEyeTerraEnemy* O = W.Get();
			if (O && O != E && !O->IsDead() && O->GetTeam() == E->GetTeam()) { O->Provoke(E->GetActorLocation()); }
		}
	}
	if (bFirst)
	{
		if (AEyeSurvivor* P = ThePlayer(this)) { P->ShowMessage(TEXT("TI HANNO PRESO DI MIRA"), 2.f, false); }
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Bravo. Adesso ci odiano. Se ne ricorderanno.")); }
	}
}

void AEyeTerraPlaces::OnNpcDied(AEyeTerraEnemy* E, AActor* Killer)
{
	if (!E || E->PlaceId == 0)
	{
		return;
	}
	Dead.FindOrAdd(E->PlaceId)++;
	// hai ucciso qualcuno che non ti aveva fatto niente: gli altri lo vedono
	if (Cast<AEyeSurvivor>(Killer) && E->GetTeam() != EyeTeam::Monsters && E->GetTeam() != EyeTeam::Celestials && AEyeTerraEnemy::KindFaction(E->GetKind()) < 0)
	{
		OnProvoked(E);
	}
}

// ----------------------------------------------------------------------
void AEyeTerraPlaces::RefreshNear(const FVector& PlayerPos)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	NearCenter = PlayerPos;
	W->GetGen().PlacesNear(FMath::FloorToInt(PlayerPos.X / VoxelSize), FMath::FloorToInt(PlayerPos.Y / VoxelSize), 2000, Near);
	for (const FPlace& P : Near)
	{
		if (P.Type == EPlace::CelestialBase && !Spires.Contains(P.Id)) { BuildSpire(P); }
		if ((P.Type == EPlace::Monolith || P.Type == EPlace::Skyscraper) && !Wonders.Contains(P.Id)) { BuildWonder(P); }
		// le torri celesti si vedono da lontano: le conosci subito
		if (P.Type == EPlace::CelestialBase) { Known.Add(P.Id, P); }
	}
}

void AEyeTerraPlaces::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AEyeSurvivor* Player = ThePlayer(this);
	if (!Player || !Player->IsReady())
	{
		return;
	}
	const FVector Me = Player->GetActorLocation();
	UpdateFactories(Me, DeltaSeconds);
	UpdateWonders(DeltaSeconds);
	Timer -= DeltaSeconds;
	if (Timer > 0.f)
	{
		return;
	}
	Timer = 0.5f;
	if (FVector::Dist2D(Me, NearCenter) > 5000.f)
	{
		RefreshNear(Me);
	}
	for (const FPlace& P : Near)
	{
		const float D = FVector2D::Distance(FVector2D(Me), FVector2D(P.Center) * VoxelSize);
		const float R = (P.Type == EPlace::Supermarket ? FMath::Max(P.Radius, P.Floor) : P.Radius) * VoxelSize;
		// scoperto
		if (D < R + 2500.f && !Visited.Contains(P.Id) && AEyeTerraSpace::AltitudeOf(this, Me) < 150000.f)   // dallo spazio non si "scopre" niente (Simo)
		{
			Visited.Add(P.Id);
			Known.Add(P.Id, P);
			Player->ShowMessage(FString(PlaceName(P.Type)).ToUpper(), 3.5f, true);
			if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnPlaceFound(P); }
		}
		// vivo
		if (D < ActivateDist + R)
		{
			FActive& A = Active.FindOrAdd(P.Id);
			A.P = P;
			Activate(A);
		}
	}
	// in rete (chi ospita): i luoghi si accendono anche attorno agli altri giocatori
	TArray<FVector> Others;
	if (EyeNet::IsNet(this) && !EyeNet::IsClient(this))
	{
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (AEyeSurvivor* S : All) { if (S != Player && S->IsReady()) { Others.Add(S->GetActorLocation()); } }
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		for (const FVector& O : Others)
		{
			if (!W) { break; }
			TArray<FPlace> OtherNear;
			W->GetGen().PlacesNear(FMath::FloorToInt(O.X / VoxelSize), FMath::FloorToInt(O.Y / VoxelSize), 600, OtherNear);
			for (const FPlace& P : OtherNear)
			{
				const float D = FVector2D::Distance(FVector2D(O), FVector2D(P.Center) * VoxelSize);
				const float R = (P.Type == EPlace::Supermarket ? FMath::Max(P.Radius, P.Floor) : P.Radius) * VoxelSize;
				if (D < ActivateDist + R)
				{
					FActive& A = Active.FindOrAdd(P.Id);
					A.P = P;
					Activate(A);
				}
			}
		}
	}
	for (auto It = Active.CreateIterator(); It; ++It)
	{
		float D = FVector2D::Distance(FVector2D(Me), FVector2D(It.Value().P.Center) * VoxelSize);
		for (const FVector& O : Others) { D = FMath::Min(D, (float)FVector2D::Distance(FVector2D(O), FVector2D(It.Value().P.Center) * VoxelSize)); }
		if (D > DeactivateDist)
		{
			Deactivate(It.Value());
			It.RemoveCurrent();
		}
	}
	UpdateScreens(Player->GetEye());
}

// ======================================================================
// Le fabbriche della Edward Industries
// ======================================================================
void AEyeTerraPlaces::BuildFactorySign(const FCity& City)
{
	// all'incrocio centrale: un pilone a traliccio giallo e nero, in cima
	// l'insegna doppia che gira piano, illuminata dai fari
	const float G = City.Ground * VoxelSize;
	const FVector Base(City.Center.X * VoxelSize + 0.5f * EyeTerra::FGenerator::StreetWidth * VoxelSize, City.Center.Y * VoxelSize + 0.5f * EyeTerra::FGenerator::StreetWidth * VoxelSize, G);
	USceneComponent* R = NewRoot(Base);
	const FLinearColor Yel(0.9f, 0.62f, 0.05f), Blk(0.04f, 0.04f, 0.045f), CSteel(0.3f, 0.31f, 0.33f);
	const float H = 3600.f;
	for (int32 i = 0; i < 4; ++i)
	{
		const float A = i * 90.f + 45.f;
		const FVector Off = FRotator(0.f, A, 0.f).Vector() * 160.f;
		Box(R, FVector(Off.X, Off.Y, H * 0.5f), FVector(40.f, 40.f, H), CSteel, 0.5f, 0.8f);
	}
	for (int32 k = 0; k < 18; ++k)
	{
		Box(R, FVector(0, 0, 100.f + k * H / 18.f), FVector(260.f, 260.f, 30.f), (k % 2) ? Yel : Blk, 0.6f, 0.3f);
		Box(R, FVector(0, 0, 100.f + k * H / 18.f + 100.f), FVector(10.f, 330.f, 10.f), CSteel, 0.5f, 0.8f, 0.f, FRotator(45.f, 0.f, 0.f));
	}
	Box(R, FVector(0, 0, 60.f), FVector(600.f, 600.f, 120.f), FLinearColor(0.25f, 0.24f, 0.22f), 0.9f);
	// il cartellone
	USceneComponent* Sign = NewObject<USceneComponent>(this);
	Sign->SetupAttachment(R);
	Sign->SetRelativeLocation(FVector(0, 0, H + 500.f));
	Sign->RegisterComponent();
	Box(Sign, FVector::ZeroVector, FVector(120.f, 3400.f, 1000.f), Blk, 0.6f, 0.4f);
	Box(Sign, FVector(0, 0, 470.f), FVector(140.f, 3450.f, 70.f), Yel, 0.6f, 0.3f, 0.6f);
	Box(Sign, FVector(0, 0, -470.f), FVector(140.f, 3450.f, 70.f), Yel, 0.6f, 0.3f, 0.6f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		// le strisce di pericolo ai lati
		for (int32 k = 0; k < 6; ++k)
		{
			Box(Sign, FVector(0, s * (1560.f + k * 0.f), -350.f + k * 140.f), FVector(150.f, 300.f, 60.f), (k % 2) ? Yel : Blk, 0.6f, 0.3f, 0.3f, FRotator(0.f, 0.f, 35.f));
		}
		for (int32 Face = 0; Face < 2; ++Face)
		{
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
			T->SetupAttachment(Sign);
			T->SetRelativeLocationAndRotation(FVector(Face ? -64.f : 64.f, 0.f, s > 0 ? 160.f : -200.f), FRotator(0.f, Face ? 180.f : 0.f, 0.f));
			T->SetText(FText::FromString(s > 0 ? TEXT("EDWARD") : TEXT("INDUSTRIES")));
			T->SetWorldSize(s > 0 ? 560.f : 330.f);
			T->SetHorizontalAlignment(EHTA_Center);
			T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetTextRenderColor(s > 0 ? FColor(255, 190, 30) : FColor(235, 235, 225));
			T->bNeverDistanceCull = true;
			T->RegisterComponent();
		}
		// i fari che illuminano l'insegna
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Sign);
		L->SetRelativeLocation(FVector(s * 900.f, 0.f, -800.f));
		L->SetIntensity(60000.f);
		L->SetAttenuationRadius(3000.f);
		L->SetLightColor(FLinearColor(1.f, 0.8f, 0.5f));
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
	// la luce rossa per gli aerei
	Box(R, FVector(0, 0, H + 1150.f), FVector(70.f), FLinearColor(1.f, 0.08f, 0.04f), 0.5f, 0.f, 12.f, FRotator::ZeroRotator, TEXT("Sphere"));
	Sign->ComponentTags.Add(TEXT("EdwardSign"));
	FactorySignRoots.Add(Sign);
}

void AEyeTerraPlaces::UpdateFactories(const FVector& Me, float Dt)
{
	// le insegne girano piano
	for (int32 i = FactorySignRoots.Num() - 1; i >= 0; --i)
	{
		if (!FactorySignRoots[i]) { FactorySignRoots.RemoveAtSwap(i); continue; }
		FactorySignRoots[i]->AddRelativeRotation(FRotator(0.f, Dt * 6.f, 0.f));
	}
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FGenerator& Gen = W->GetGen();
	const int32 VX = FMath::FloorToInt(Me.X / VoxelSize), VY = FMath::FloorToInt(Me.Y / VoxelSize);
	// ogni 50 m: quale citta'-fabbrica c'e' qui intorno, quali ciminiere
	float WantHum = 0.f;
	if (FVector::Dist2D(Me, ChimneyCenter) > 2500.f)
	{
		ChimneyCenter = Me;
		Chimneys.Reset();
		FCity City;
		bFactoryNear = false;
		if (Gen.FindCity(VX, VY, City) && City.Kind == 1)
		{
			const float D = FVector2D::Distance(FVector2D(VX, VY), FVector2D(City.Center));
			if (D < City.Radius + 400.f)
			{
				bFactoryNear = true;
				FactoryCity = City;
				if (!FactorySigns.Contains(City.Center))
				{
					FactorySigns.Add(City.Center);
					BuildFactorySign(City);
				}
				const int32 LX = FloorDiv(VX - City.Center.X, FGenerator::LotPitch), LY = FloorDiv(VY - City.Center.Y, FGenerator::LotPitch);
				for (int32 dx = -6; dx <= 6; ++dx)
				{
					for (int32 dy = -6; dy <= 6; ++dy)
					{
						const FBuilding B = Gen.BuildingAt(City, LX + dx, LY + dy);
						if (!B.bValid || B.Kind != 3) { continue; }
						const float CX = B.Min.X + (B.Max.X - B.Min.X + 1) * 0.5f, CY = B.Min.Y + (B.Max.Y - B.Min.Y + 1) * 0.7f;
						Chimneys.Add(FVector(CX * VoxelSize, CY * VoxelSize, (B.Ground + B.Height + 1) * VoxelSize));
					}
				}
			}
		}
	}
	if (bFactoryNear)
	{
		const float D = FVector2D::Distance(FVector2D(Me) / VoxelSize, FVector2D(FactoryCity.Center));
		WantHum = FMath::Clamp(1.f - (D - FactoryCity.Radius * 0.6f) / 300.f, 0.f, 1.f) * 0.55f;
	}
	// il fumo: nero e denso, sale e si allarga
	SmokeTimer -= Dt;
	if (SmokeTimer <= 0.f)
	{
		SmokeTimer = 0.4f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			for (const FVector& C : Chimneys)
			{
				if (FVector::DistSquared(C, Me) > FMath::Square(30000.f)) { continue; }
				FX->Smoke(C + FVector(0, 0, 80.f), 2, 650.f, FLinearColor(0.07f, 0.065f, 0.06f), 14.f, 260.f);
				if (FMath::FRand() < 0.15f) { FX->Sparks(C, FVector::UpVector, 6, FLinearColor(1.f, 0.5f, 0.15f), 600.f); }
			}
		}
	}
	// il ronzio delle presse
	HumVolume = FMath::FInterpTo(HumVolume, WantHum, Dt, 0.8f);
	if (HumVolume > 0.01f && !FactoryHum)
	{
		if (UEyeSfx* S = UEyeSfx::Get(this)) { FactoryHum = S->Loop(TEXT("factory_hum"), 0.01f); }
	}
	if (FactoryHum)
	{
		FactoryHum->SetVolumeMultiplier(FMath::Max(HumVolume, 0.001f));
		if (HumVolume <= 0.01f && WantHum <= 0.f) { FactoryHum->Stop(); FactoryHum->DestroyComponent(); FactoryHum = nullptr; }
	}
}
