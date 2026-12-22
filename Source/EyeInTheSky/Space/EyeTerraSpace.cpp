#include "Space/EyeTerraSpace.h"
#include "Engine/Texture2D.h"
#include "Async/Async.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeSpaceHazards.h"
#include "Terra/EyeSkyWar.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeSpaceStation.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "ImageUtils.h"
#include "Space/EyePlanetTex.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "ProceduralMeshComponent.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeHiddenLairs.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeArmy.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeVehicle.h"
#include "Engine/DamageEvents.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeAvatar.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr float SpaceFrom = 75000.f;       // 750 m: il cielo comincia a scurirsi
	constexpr float SpaceTo = 120000.f;        // 1,2 km: spazio pieno (prima 2,1 km: troppo lungo)
	constexpr float StarDistance = 4800000.f;
	constexpr int32 NumStars = 4900;
	constexpr float BallSpeed = 7000.f;
	constexpr float ReloadTime = 4.f;
	// i cannoni della nave-casa (voxel della nave: x verso la prua, y dal lato della porta, z dal fondo)
	const float CannonX[4] = { 8.f, 27.f, 38.f, 46.f };
	constexpr float CannonZ = 5.f;
	constexpr float HomeW = 20.f;

	/** Per le prove: la cima dell'albero di maestra della nave in volo (per guardare le vele). */
	FVector FlyMast(const AEyeTerraBase* B)
	{
		return B->FlyPoint(B->ShipPoint(FVector(32.f, 10.f, 30.f)));
	}

	APlayerController* LocalPC(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W ? W->GetFirstPlayerController() : nullptr;
	}

	float YawTo(const FVector& From, const FVector& To)
	{
		return (To - From).Rotation().Yaw;
	}
}

AEyeTerraSpace::AEyeTerraSpace()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;   // dopo la nave-casa e chi ci cammina: niente tremolio in volo
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

AEyeTerraSpace* AEyeTerraSpace::Get(const UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld() || World->bIsTearingDown)
	{
		return nullptr;
	}
	static TWeakObjectPtr<AEyeTerraSpace> Cached;
	if (Cached.IsValid() && Cached->GetWorld() == World)
	{
		return Cached.Get();
	}
	for (TActorIterator<AEyeTerraSpace> It(World); It; ++It)
	{
		Cached = *It;
		return *It;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeTerraSpace* S = World->SpawnActor<AEyeTerraSpace>(AEyeTerraSpace::StaticClass(), FTransform::Identity, Params);
	Cached = S;
	return S;
}

float AEyeTerraSpace::SpaceAlpha(const UObject* Ctx)
{
	Get(Ctx);   // lo spazio esiste da quando il cielo lo chiede
	const APlayerController* PC = LocalPC(Ctx);
	if (!PC)
	{
		return 0.f;
	}
	const float Z = AltitudeOf(Ctx, PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : (PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : FVector::ZeroVector));
	const float T = FMath::Clamp((Z - SpaceFrom) / (SpaceTo - SpaceFrom), 0.f, 1.f);
	return T * T * (3.f - 2.f * T);
}

bool AEyeTerraSpace::InOrbit(const UObject* Ctx)
{
	AEyeTerraSpace* S = Get(Ctx);
	const APlayerController* PC = LocalPC(Ctx);
	if (!S || !PC)
	{
		return false;
	}
	const float Z = AltitudeOf(Ctx, PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : (PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : FVector::ZeroVector));
	S->bOrbit = S->bOrbit ? Z > OrbitOut : Z > OrbitIn;
	return S->bOrbit;
}

FEyeSkyLook AEyeTerraSpace::SpaceLook()
{
	FEyeSkyLook L;
	L.Rayleigh = FLinearColor(0.f, 0.f, 0.f);
	L.SkyTint = FLinearColor(0.02f, 0.02f, 0.035f);
	L.SunColor = FLinearColor(1.f, 0.74f, 0.48f);   // SISTEMA: la luce dell'Occhio, calda e un po' arancione
	L.SunIntensity = 9.f;
	L.FogTint = FLinearColor(0.015f, 0.015f, 0.03f);
	L.SkyLight = 0.35f;
	L.EyeBright = 1.4f;
	L.Name = TEXT("SPAZIO");
	return L;
}

float AEyeTerraSpace::SpeedScale(const UObject* Ctx)
{
	return 1.f + 2.f * SpaceAlpha(Ctx);
}

bool AEyeTerraSpace::OwnsHelmKeys(const AEyeSurvivor* S)
{
	if (!S || !S->IsRiding())
	{
		return false;
	}
	const AEyeTerraBase* Base = AEyeTerraBase::Get(S);
	return Base && Base->IsFlying() && Base->IsPiloting() && SpaceAlpha(S) > 0.5f;
}

bool AEyeTerraSpace::IsManning(const AEyeSurvivor* S)
{
	const UWorld* W = S ? S->GetWorld() : nullptr;
	if (!W || !S->IsLocallyControlled())
	{
		return false;
	}
	for (TActorIterator<AEyeTerraSpace> It(W); It; ++It)
	{
		return It->Manned >= 0;
	}
	return false;
}

bool AEyeTerraSpace::FindDeck(const UObject* Ctx, const FVector& Feet, FVector& OutOffset, const TMap<FIntVector, uint8>*& OutCells)
{
	AEyeTerraSpace* S = Get(Ctx);
	if (!S)
	{
		return false;
	}
	for (AEyeSpacePirateShip* P : S->Pirates)
	{
		if (IsValid(P) && !P->IsSinking() && P->ContainsFeet(Feet))
		{
			OutOffset = P->GetFrameOffset();
			OutCells = &P->GetCells();
			return true;
		}
	}
	// (Claude di Simo) la base spaziale dei mercanti
	if (S->Station && S->Station->ContainsFeet(Feet))
	{
		OutOffset = S->Station->GetFrameOffset();
		OutCells = &S->Station->GetCells();
		return true;
	}
	return false;
}

void AEyeTerraSpace::BeginPlay()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("EyeCorazzataTest")))
    {
        IFileManager::Get().MakeDirectory(*FPaths::ProjectSavedDir(),true);
        FFileHelper::SaveStringToFile(TEXT("Terra caricata\n"),*(FPaths::ProjectSavedDir()/TEXT("ProvaPonte.txt")));
    }
	Super::BeginPlay();
	bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSpaceTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeClimbTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyePhoneTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeDamageTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeFrontTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeCruiserTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeWarBaseTest"));

	// Le stelle: puntini al neon su una sfera enorme che segue la camera.
	Stars = NewObject<UInstancedStaticMeshComponent>(this);
	Stars->SetupAttachment(RootComponent);
	Stars->SetAbsolute(true, true, true);
	Stars->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
	Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stars->SetCastShadow(false);
	Stars->bNeverDistanceCull = true;
	Stars->RegisterComponent();
	EyeAssets::ApplyNeon(Stars, FLinearColor(0.75f, 0.82f, 1.f), 0.f);
	FRandomStream R(4242);
 const FLinearColor Palette[] = {{0.36f,0.68f,1.f},{1.f,0.57f,0.25f},{0.82f,0.69f,1.f}};
 for (const FLinearColor& Color : Palette)
 {
  auto* Layer = NewObject<UInstancedStaticMeshComponent>(this);
  Layer->SetupAttachment(Stars);
  Layer->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
  Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Layer->SetCastShadow(false);
  Layer->bNeverDistanceCull=true;
  Layer->RegisterComponent();
  EyeAssets::ApplyNeon(Layer, Color, 0.f);
  Layer->SetVisibility(false);
  StarLayers.Add(Layer);
 }
 for(int32 i=0;i<NumStars;++i)
 {
  FVector D=R.GetUnitVector();
  if(i%3==0)
  {
   D.Z=0.32*D.X-0.18*D.Y+R.FRandRange(-0.15f,0.15f);
   D.Normalize();
  }
  float Mag=R.FRand();
  float Size=StarDistance*(0.000006f+0.000014f*Mag*Mag*Mag+(i%78==0?0.000019f:0.f));
  UInstancedStaticMeshComponent* Layer=i%4==0 ? Stars.Get() : StarLayers[i%3].Get();
  Layer->AddInstance(FTransform(FRotator::ZeroRotator,D*StarDistance,FVector(Size)),false);
 }
 Stars->SetVisibility(false);
}

namespace
{
	// (Claude di Simo) IN ORBITA il mondo a blocchi si spegne e il pianeta diventa una sfera: anche quello che sta sul
	// terreno piatto (la folla delle battaglie, i nemici, i veicoli, i giganti, gli altri giocatori a terra) non si disegna,
	// se no resta li' e galleggia nello spazio. Solo il disegno, su ogni computer per conto suo: la partita non cambia.
	const FName GroundHidTag(TEXT("EyeOrbitHid"));
	void HideOnGround(AActor* A, bool bHide)
	{
		if (!IsValid(A)) { return; }
		const bool bMine = A->Tags.Contains(GroundHidTag);
		if (bHide && !bMine && !A->IsHidden())
		{
			A->Tags.Add(GroundHidTag);
			A->SetActorHiddenInGame(true);
			TArray<AActor*> Att; A->GetAttachedActors(Att);
			for (AActor* C : Att) { if (IsValid(C) && !C->IsHidden()) { C->Tags.Add(GroundHidTag); C->SetActorHiddenInGame(true); } }
		}
		else if (!bHide && bMine)
		{
			A->Tags.Remove(GroundHidTag);
			A->SetActorHiddenInGame(false);
			TArray<AActor*> Att; A->GetAttachedActors(Att);
			for (AActor* C : Att) { if (IsValid(C) && C->Tags.Contains(GroundHidTag)) { C->Tags.Remove(GroundHidTag); C->SetActorHiddenInGame(false); } }
		}
	}
	void UpdateGroundHide(UWorld* W, const APawn* Me)
	{
		const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(W);
		const bool bOff = VW && VW->IsSuspended();
		const float Ground = 200000.f;   // sotto i 2 km si sta sul terreno (la base spaziale e le corazzate stanno piu' su)
		auto Low = [&](const AActor* A) { return A->GetActorLocation().Z < Ground; };
		if (AEyeHorde* H = AEyeHorde::Get(W)) { HideOnGround(H, bOff); }
		for (TActorIterator<AEyeTerraEnemy> It(W); It; ++It) { HideOnGround(*It, bOff && Low(*It)); }
		for (TActorIterator<AEyeVehicle> It(W); It; ++It) { HideOnGround(*It, bOff && Low(*It)); }
		for (TActorIterator<AEyeGiant> It(W); It; ++It) { HideOnGround(*It, bOff && Low(*It)); }
		for (TActorIterator<AEyeSurvivor> It(W); It; ++It) { if (*It != Me) { HideOnGround(*It, bOff && Low(*It)); } }
	}
}

void AEyeTerraSpace::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	const APlayerController* PC = LocalPC(this);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	UpdateFreeOrbit(Cam);   // SPAZIO LIBERO: in orbita la sfera si ferma e ci si vola intorno
	{
		if ((GFrameCounter % 10) == 0) { UpdateGroundHide(GetWorld(), PC ? PC->GetPawn() : nullptr); }   // (Claude di Simo) via quello che sta sul terreno quando il mondo e' spento
	}
	UpdateWrap();
	AEyeSpaceHazards::Ensure(GetWorld());   // meteoriti e pattuglie (Space/EyeSpaceHazards)
	static const bool bWrapTest = FParse::Param(FCommandLine::Get(), TEXT("EyeWrapTest"));
	if (bWrapTest) { UpdateWrapTest(Dt); }
	static const bool bTour = FParse::Param(FCommandLine::Get(), TEXT("EyePlanetTour"));
	if (bTour) { UpdatePlanetTour(Dt); }
	// -EyeSpawnTest (con -EyeFaction=N): dove si nasce, una foto e il pianeta
	static const bool bSpawnTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSpawnTest"));
	if (bSpawnTest)
	{
		static int32 SStep = 0;
		if (AEyeSurvivor* SP = GetPlayer(); SP && SStep == 0 && Time > 25.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpawnTest: fazione %d nata sul pianeta %d (%s) a X %.1f km Y %.1f km"), (int32)SP->GetFaction(), PlanetAtWorld(SP->GetActorLocation().X), *Planet(PlanetAtWorld(SP->GetActorLocation().X)).Name, SP->GetActorLocation().X / 100000.f, SP->GetActorLocation().Y / 100000.f);
			FScreenshotRequest::RequestScreenshot(TEXT("EyeSpawn"), true, false);
			SStep = 1;
		}
		else if (SStep == 1 && Time > 27.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeEditorTest: apre l'editor accanto alla nave, mette armi, corazza e propulsori, foto del pannello
	static const bool bEditorTest = FParse::Param(FCommandLine::Get(), TEXT("EyeEditorTest"));
	if (bEditorTest)
	{
		static int32 EStep = 0;
		AEyeTerraBase* EB = AEyeTerraBase::Get(this);
		AEyeSurvivor* EP = GetPlayer();
		if (EB && EP && EStep == 0 && Time > 22.f)
		{
			EP->Teleport(EB->GetShipCenter() + FVector(0.f, -1500.f, 600.f));
			EStep = 1;
		}
		else if (EB && EP && EStep == 1 && Time > 23.f)
		{
			EB->ToggleEditor(EP);
			EB->DebugEditorFill();
			const FEyeShipStats St = EB->GetShipStats();
			UE_LOG(LogTemp, Display, TEXT("EyeEditorTest: editor %d, blocchi %d, corazza %d+%d, cannoni %d, laser %d, propulsori %d (+%.0f%%)"), EB->IsEditing() ? 1 : 0, St.Blocks, St.Armor, St.HeavyArmor, St.Cannons, St.Lasers, St.Thrusters, St.SpeedBonus * 100.f);
			EStep = 2;
		}
		else if (EStep == 2 && Time > 24.5f && EB && EP && EB->GetMountPartCount() > 0)
		{
			// (Claude di Simo) da vicino: in mezzo alle armi sul fianco
			FVector Sum = FVector::ZeroVector;
			for (int32 i = 0; i < EB->GetMountPartCount(); ++i) { Sum += EB->DebugMountSpot(i); }
			const FVector Mid = Sum / EB->GetMountPartCount();
			const FVector At = EB->DebugMountSpot(0);
			const FVector CamAt = At + (At - Mid).GetSafeNormal2D() * 260.f + FVector(0.f, 0.f, 150.f);
			EP->DebugCamera(true, CamAt, (At - CamAt).Rotation());
			EStep = 20;
		}
		else if (EStep == 20 && Time > 25.5f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMounts_A"), true, false); EStep = 21; }
		else if (EStep == 21 && Time > 26.5f && EB && EP)
		{
			FVector Sum = FVector::ZeroVector;
			for (int32 i = 0; i < EB->GetMountPartCount(); ++i) { Sum += EB->DebugMountSpot(i); }
			const FVector Mid = Sum / EB->GetMountPartCount();
			const FVector At = EB->DebugMountSpot(EB->GetMountPartCount() - 1);
			const FVector CamAt = At + (At - Mid).GetSafeNormal2D() * 260.f + FVector(0.f, 0.f, 150.f);
			EP->DebugCamera(true, CamAt, (At - CamAt).Rotation());
			EStep = 22;
		}
		else if (EStep == 22 && Time > 27.5f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMounts_B"), true, false); EStep = 23; }
		else if (EStep == 23 && Time > 28.5f) { if (EP) { EP->DebugCamera(false); } FScreenshotRequest::RequestScreenshot(TEXT("EyeEditorUI"), true, false); UE_LOG(LogTemp, Display, TEXT("EyeEditorTest: pezzi dei modelli %d"), EB ? EB->GetMountPartCount() : -1); EStep = 3; }
		else if (EStep == 3 && Time > 30.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// (Claude di Simo) -EyeSolidTest: giganti e corazzate sono solidi? (sfere dentro spinte fuori, il giocatore sopra la testa del gigante e dentro una gamba)
	static const bool bSolidTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSolidTest"));
	if (bSolidTest)
	{
		static int32 SStep = 0;
		static TWeakObjectPtr<AEyeGiant> SG;
		static float Top = 0.f, Ground = 0.f;
		static FVector RideG0, RideP0;
		AEyeSurvivor* SP = GetPlayer();
		if (SP && SStep == 0 && Time > 22.f)
		{
			Ground = SP->GetActorLocation().Z;
			SG = AEyeGiant::SpawnAt(GetWorld(), SP->GetActorLocation() + FVector(3000.f, 0.f, 0.f), 180.f);
			SStep = 1;
		}
		else if (SP && SStep == 1 && Time > 24.f && SG.IsValid())
		{
			AEyeGiant* G = SG.Get();
			const FBox B = G->GetComponentsBoundingBox(true);
			Top = B.Max.Z;
			int32 In = 0, Out = 0;
			for (int32 k = 0; k < 20; ++k)
			{
				const FVector P0 = FMath::Lerp(B.Min, B.Max, FVector(0.5f, 0.5f, (k + 0.5f) / 20.f));
				FVector P = P0;
				if (EyeSolid::PushOut(this, P, 40.f)) { ++Out; } else { ++In; }
			}
			int32 Cap = -1; float CapMove = 0.f;
			if (AEyeSkyWar* SW = AEyeSkyWar::Get(this)) { Cap = SW->FindCapitalNear(SP->GetActorLocation(), 1e9f); if (Cap >= 0) { const FTransform CT = SW->GetCapitalTransform(Cap); for (int32 x = -5; x <= 5; ++x) { FVector C = CT.TransformPositionNoScale(FVector(x * 5000.f, 3300.f, 0.f)); const FVector C0 = C; FVector CD = C; const bool bDirect = SW->PushHull(CD, 450.f, -1); if (EyeSolid::PushOut(this, C, 450.f)) { CapMove += 1.f; } if (x == 0) { int32 Ins = 0; for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It) { if (It->IsCapital()) { ++Ins; } } UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: diretto %d, interni di corazzata %d, scala %s, a %.0f m dal giocatore"), bDirect ? 1 : 0, Ins, *CT.GetScale3D().ToCompactString(), FVector::Dist(CT.GetLocation(), SP->GetActorLocation()) / 100.f); } UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: fianco della corazzata x=%d: spinto di %.0f m"), x * 50, FVector::Dist(C, C0) / 100.f); } CapMove *= 100.f; } }
			UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: gigante alto %.0f m: lungo l'asse %d punti spinti fuori, %d liberi; corazzata %d: il centro spinto fuori di %.0f m"), (Top - Ground) / 100.f, Out, In, Cap, CapMove / 100.f);
			SP->Teleport(FVector(G->GetActorLocation().X, G->GetActorLocation().Y, Top + 400.f));
			SStep = 2;
		}
		else if (SP && SStep == 2 && Time > 28.f && SG.IsValid())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: lasciato cadere sulla testa: ora a %.0f m da terra (la cima e' a %.0f m)"), (SP->GetActorLocation().Z - Ground) / 100.f, (Top - Ground) / 100.f);
			FScreenshotRequest::RequestScreenshot(TEXT("EyeSolid_Testa"), true, false);
			RideG0 = SG->GetActorLocation(); RideP0 = SP->GetActorLocation();
			SStep = 30;
		}
		else if (SStep == 30 && Time <= 32.f && SG.IsValid()) { SG->AddActorWorldOffset(FVector(250.f, 0.f, 0.f) * GetWorld()->GetDeltaSeconds()); SG->AddActorWorldRotation(FRotator(0.f, 6.f * GetWorld()->GetDeltaSeconds(), 0.f)); }   // il gigante cammina e gira (2,5 m/s)
		else if (SP && SStep == 30 && Time > 32.f && SG.IsValid())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: in 4 s il gigante si e' spostato di %.1f m, il giocatore sopra di %.1f m (ora a %.0f m da terra)"), FVector::Dist2D(SG->GetActorLocation(), RideG0) / 100.f, FVector::Dist2D(SP->GetActorLocation(), RideP0) / 100.f, (SP->GetActorLocation().Z - Ground) / 100.f);
			SStep = 3;
		}
		else if (SP && SStep == 3 && Time > 33.f && SG.IsValid())
		{
			// dentro una gamba, all'altezza del ginocchio
			const FBox B = SG->GetComponentsBoundingBox(true);
			FVector In = FVector(SG->GetActorLocation().X, SG->GetActorLocation().Y, Ground + 50.f);
			for (int32 k = -40; k <= 40; ++k) { FVector Q = SG->GetActorLocation() + SG->GetActorRightVector() * (k * 50.f); Q.Z = Ground + 800.f; FVector Q2 = Q; if (EyeSolid::PushOut(this, Q2, 10.f)) { In = FVector(Q.X, Q.Y, Ground + 50.f); break; } }
			SP->Teleport(In);
			SStep = 4;
			UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: messo dentro una gamba a %s"), *In.ToCompactString());
		}
		else if (SP && SStep == 4 && Time > 34.5f && SG.IsValid())
		{
			FVector C = SP->GetActorLocation() + FVector(0.f, 0.f, 90.f);
			const bool bStill = EyeSolid::PushOut(this, C, 20.f);
			UE_LOG(LogTemp, Display, TEXT("EyeSolidTest: dopo 1,5 s il giocatore e' ancora dentro il gigante? %d"), bStill ? 1 : 0);
			SStep = 5;
		}
		else if (SStep == 5 && Time > 35.5f) { FGenericPlatformMisc::RequestExit(false); SStep = 6; }
	}
	// (Claude di Simo) -EyeNaveFill: mette armi e motori con l'editor (salvati in EyeNave.sav), poi esce: la partita dopo li deve ritrovare
	static const bool bNaveFill = FParse::Param(FCommandLine::Get(), TEXT("EyeNaveFill"));
	if (bNaveFill)
	{
		static int32 NStep = 0;
		AEyeTerraBase* NB = AEyeTerraBase::Get(this);
		if (NB && NStep == 0 && Time > 23.f) { NB->DebugEditorFill(); UE_LOG(LogTemp, Display, TEXT("EyeNaveFill: messi, modelli fra poco")); NStep = 1; }
		else if (NB && NStep == 1 && Time > 25.f) { UE_LOG(LogTemp, Display, TEXT("EyeNaveFill: pezzi dei modelli %d"), NB->GetMountPartCount()); if (FParse::Param(FCommandLine::Get(), TEXT("EyeNaveSalva"))) { NB->SaveDefaultDesign(nullptr); } NStep = 2; }
		else if (NStep == 2 && Time > 26.f) { FGenericPlatformMisc::RequestExit(false); NStep = 3; }
	}
	// (Claude di Simo) -EyeModelliTest: i MODELLI della nave. Chi ospita (o da solo) mette i pezzi e salva nel modello 1;
	// poi (da solo: lui, in due: chi e' entrato) monta il modello 2 (vuoto: la nave di base) e di nuovo l'1. Tutti scrivono i pezzi.
	static const bool bModelli = FParse::Param(FCommandLine::Get(), TEXT("EyeModelliTest"));
	if (bModelli)
	{
		static int32 MS = 0; static float MLog = 0.f;
		AEyeTerraBase* NB = AEyeTerraBase::Get(this);
		const bool bCl = EyeNet::IsClient(this);
		const bool bSwitcher = EyeNet::IsNet(this) ? bCl : true;
		const float T0 = EyeNet::IsNet(this) ? 12.f : 0.f;   // in due: un po' dopo (chi entra arriva tardi)
		if (NB && !bCl && MS == 0 && Time > 23.f) { NB->DebugEditorFill(); MS = 1; }
		if (NB && !bCl && MS == 1 && Time > 25.f) { NB->SaveDefaultDesign(nullptr); MS = 2; }
		if (NB && bSwitcher && MS < 3 && Time > 28.f + T0) { NB->SwitchShipSlot(1, nullptr); MS = 3; UE_LOG(LogTemp, Display, TEXT("EyeModelli: monto il modello 2")); }
		if (NB && bSwitcher && MS == 3 && Time > 33.f + T0) { NB->SwitchShipSlot(0, nullptr); MS = 4; UE_LOG(LogTemp, Display, TEXT("EyeModelli: monto il modello 1")); }
		if (NB && Time > 24.f && Time > MLog)
		{
			MLog = Time + 2.5f;
			UE_LOG(LogTemp, Display, TEXT("EyeModelli: %s %.0f s: pezzi dell'editor %d, modelli %d, modello scelto %d"), bCl ? TEXT("OSPITE") : TEXT("HOST"), Time, NB->GetShipCustomNum(), NB->GetMountPartCount(), NB->GetShipSlot() + 1);
		}
		if (Time > 38.f + T0 + (EyeNet::IsNet(this) && !bCl ? 14.f : 0.f)) { FGenericPlatformMisc::RequestExit(false); }
	}
	static const bool bNaveCheck = FParse::Param(FCommandLine::Get(), TEXT("EyeNaveCheck"));
	if (bNaveCheck)
	{
		static int32 CStep = 0;
		AEyeTerraBase* NB = AEyeTerraBase::Get(this);
		if (NB && CStep == 0 && Time > 24.f) { UE_LOG(LogTemp, Display, TEXT("EyeNaveCheck: pezzi dei modelli %d"), NB->GetMountPartCount()); CStep = 1; FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeBoomTest: esplosioni accanto al giocatore, poi conta quante colonne del mondo si vedono e fa una foto
	static const bool bBoomTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBoomTest"));
	if (bBoomTest)
	{
		static int32 BStep = 0;
		AEyeSurvivor* BP = GetPlayer();
		AEyeVoxelWorld* BW = AEyeVoxelWorld::Get(this);
		auto Count = [&](const TCHAR* When)
		{
			int32 Vis = 0, All = 0;
			if (BW)
			{
				TInlineComponentArray<UProceduralMeshComponent*> Ms(BW);
				for (UProceduralMeshComponent* M : Ms) { ++All; if (M->IsVisible() && M->GetNumSections() > 0) { ++Vis; } }
			}
			const APlayerController* PC0 = GetWorld()->GetFirstPlayerController();
			const FVector CamL = PC0 && PC0->PlayerCameraManager ? PC0->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
			const FRotator CamR = PC0 && PC0->PlayerCameraManager ? PC0->PlayerCameraManager->GetCameraRotation() : FRotator::ZeroRotator;
			UE_LOG(LogTemp, Display, TEXT("EyeBoomTest %s: mesh visibili %d su %d, giocatore %s vita %.0f, camera %s %s, orbita %d"), When, Vis, All, BP ? *BP->GetActorLocation().ToString() : TEXT("-"), BP ? BP->GetHealth() : -1.f, *CamL.ToString(), *CamR.ToString(), InOrbit(this) ? 1 : 0);
		};
		if (BP && BW && BStep == 0 && Time > 22.f) { Count(TEXT("prima")); BW->Detonate(BP->GetActorLocation() + BP->GetActorForwardVector() * 700.f, 420.f, 160.f, BP); BStep = 1; }
		else if (BP && BW && BStep == 1 && Time > 23.f) { BW->Detonate(BP->GetActorLocation() + BP->GetActorForwardVector() * 300.f, 600.f, 60.f, BP); BStep = 2; }
		else if (BStep == 2 && Time > 25.f) { Count(TEXT("dopo")); FScreenshotRequest::RequestScreenshot(TEXT("EyeBoom"), true, false); BStep = 3; }
		else if (BStep == 3 && Time > 34.f) { Count(TEXT("dopo 9 s")); FScreenshotRequest::RequestScreenshot(TEXT("EyeBoom2"), true, false); BStep = 4; }
		else if (BStep == 4 && Time > 36.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeWreckTest: comandi rotti in aria (il ragno li ripara), poi foto nello spazio guardando in giu' (stelle),
	// poi la nave esplode nello spazio: si muore, si rinasce nella base della fazione e la nave torna (log e foto)
	static const bool bWreckTest = FParse::Param(FCommandLine::Get(), TEXT("EyeWreckTest"));
	if (bWreckTest)
	{
		static int32 WStep = 0;
		AEyeSurvivor* WP = GetPlayer();
		AEyeTerraBase* WB = AEyeTerraBase::Get(this);
		auto Log = [&](const TCHAR* When)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeWreckTest %s: vola %d, precipita %d, morto %d, pianeta %d, quota nave %.0f m, giocatore %s, orbita %d"), When,
				WB && WB->IsFlying() ? 1 : 0, WB && WB->IsWrecking() ? 1 : 0, WP && WP->IsDead() ? 1 : 0, WP ? PlanetAtWorld(WP->GetActorLocation().X) : -1,
				WB ? AltitudeOf(this, WB->GetShipCenter()) / 100.f : -1.f, WP ? *WP->GetActorLocation().ToCompactString() : TEXT("-"), InOrbit(this) ? 1 : 0);
		};
		if (WP && WB && WStep == 0 && Time > 22.f) { WB->DebugLaunch(WP); WStep = 1; }
		else if (WB && WStep == 1 && Time > 26.f) { WB->DebugSetShipOffset(FVector(0.f, 0.f, 150000.f)); WStep = 2; }
		else if (WB && WStep == 2 && Time > 28.f) { WB->DamageShip(1000.f, WB->GetShipCenter()); Log(TEXT("comandi rotti")); WStep = 3; }
		else if (WB && WStep == 3 && Time > 32.f) { Log(TEXT("dopo 4 s (deve essere precipita 0)")); WB->DebugSetShipOffset(FVector(0.f, 0.f, 2500000.f)); WStep = 4; }
		else if (WP && WStep == 4 && Time > 38.f) { WP->SetView(0.f, -60.f); WStep = 5; }
		else if (WStep == 5 && Time > 39.f) { { const APlayerController* PC9 = GetWorld()->GetFirstPlayerController(); UE_LOG(LogTemp, Display, TEXT("EyeWreckTest nuvole visibili %d, camera %s, libero %d"), Clouds && Clouds->IsVisible() ? 1 : 0, PC9 && PC9->PlayerCameraManager ? *PC9->PlayerCameraManager->GetCameraLocation().ToCompactString() : TEXT("-"), bFree ? 1 : 0); } Log(TEXT("nello spazio")); FScreenshotRequest::RequestScreenshot(TEXT("EyeSpaceDown"), true, false); WStep = 6; }
		else if (WB && WStep == 6 && Time > 41.f) { WB->DamageShip(1000.f, WB->GetShipCenter()); Log(TEXT("esplosa (deve essere morto 1)")); WStep = 7; }
		else if (WP && WStep == 7 && Time > 45.f) { WP->Respawn(); Log(TEXT("rinato")); WStep = 8; }
		else if (WStep == 8 && Time > 62.f) { Log(TEXT("dopo 17 s")); FScreenshotRequest::RequestScreenshot(TEXT("EyeRespawnHome"), true, false); WStep = 9; }
		else if (WStep == 9 && Time > 64.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeAtmoTest: la nave sale nell'aria; foto fra i veli (a 1 km) e sopra (a 2 km, guardando giu')
	static const bool bAtmoTest = FParse::Param(FCommandLine::Get(), TEXT("EyeAtmoTest"));
	if (bAtmoTest)
	{
		static int32 AStep = 0;
		AEyeSurvivor* AP = GetPlayer();
		AEyeTerraBase* AB = AEyeTerraBase::Get(this);
		if (AP && AB && AStep == 0 && Time > 22.f) { AB->DebugLaunch(AP); AStep = 1; }
		else if (AB && AStep == 1 && Time > 25.f) { AB->DebugSetShipOffset(FVector(0.f, 0.f, 95000.f)); AStep = 2; }
		else if (AP && AStep == 2 && Time > 28.f) { AP->SetView(30.f, -12.f); AStep = 3; }
		else if (AStep == 3 && Time > 29.f) { UE_LOG(LogTemp, Display, TEXT("EyeAtmoTest: veli %d, primo visibile %d"), AtmoLayers.Num(), AtmoLayers.Num() && AtmoLayers[0]->IsVisible() ? 1 : 0); FScreenshotRequest::RequestScreenshot(TEXT("EyeAtmoLow"), true, false); AStep = 4; }
		else if (AB && AStep == 4 && Time > 30.f) { AB->DebugSetShipOffset(FVector(0.f, 0.f, 120000.f)); AStep = 5; }
		else if (AP && AStep == 5 && Time > 33.f) { AP->SetView(30.f, -35.f); AStep = 6; }
		else if (AStep == 6 && Time > 34.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeAtmoHigh"), true, false); AStep = 7; }
		else if (AP && AStep == 7 && Time > 35.f) { AP->ShowPlanetTitle(); AStep = 8; }
		else if (AStep == 8 && Time > 37.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeLandTitle"), true, false); AStep = 9; }
		else if (AStep == 9 && Time > 38.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeCrashTest: schianto nello spazio (non si muore, il ragno ripara), nave dentro il pianeta (la tira fuori), scafo che risale
	static const bool bCrashTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCrashTest"));
	if (bCrashTest)
	{
		static int32 CStep = 0;
		AEyeSurvivor* CP = GetPlayer();
		AEyeTerraBase* CB = AEyeTerraBase::Get(this);
		auto Log = [&](const TCHAR* When)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCrashTest %s: vola %d, precipita %d, morto %d, scafo %.0f, quota nave %.0f m"), When,
				CB && CB->IsFlying() ? 1 : 0, CB && CB->IsWrecking() ? 1 : 0, CP && CP->IsDead() ? 1 : 0, CB ? CB->GetShipHull() : -1.f, CB ? CB->GetShipAltitude() / 100.f : -1.f);
		};
		if (CP && CB && CStep == 0 && Time > 22.f) { CB->DebugLaunch(CP); CStep = 1; }
		else if (CB && CStep == 1 && Time > 26.f) { CB->DebugSetShipOffset(FVector(0.f, 0.f, 2500000.f)); CStep = 2; }
		else if (CB && CStep == 2 && Time > 31.f) { CB->DamageShip(1000.f, CB->GetShipCenter(), true); Log(TEXT("schianto nello spazio (morto 0, precipita 1)")); CStep = 3; }
		else if (CB && CStep == 3 && Time > 35.f) { Log(TEXT("dopo 4 s (precipita 0)")); CB->DebugSetShipOffset(FVector(0.f, 0.f, 100000.f)); CStep = 4; }
		else if (CB && CStep == 4 && Time > 39.f) { Log(TEXT("in aria")); CB->DebugSetShipOffset(FVector(0.f, 0.f, -150000.f)); CStep = 5; }
		else if (CB && CStep == 5 && Time > 42.f) { Log(TEXT("dopo essere finita dentro (quota > 0)")); CB->DamageShip(10.f, CB->GetShipCenter(), true); Log(TEXT("urto")); CStep = 6; }
		else if (CB && CStep == 6 && Time > 49.f) { Log(TEXT("7 s dopo l'urto (scafo risalito)")); CStep = 7; }
		else if (CStep == 7 && Time > 50.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// -EyeKeysTab=N: foto della pagina COMANDI (scheda N) dal menu di pausa
	{
		static int32 KTab = -2;
		if (KTab == -2) { KTab = -1; FParse::Value(FCommandLine::Get(), TEXT("EyeKeysTab="), KTab); }
		static int32 KStep = 0;
		if (KTab >= 0)
		{
			AEyeTerraController* KPC = Cast<AEyeTerraController>(GetWorld()->GetFirstPlayerController());
			if (KPC && KStep == 0 && Time > 22.f) { KPC->OpenEyeMenu(true); KStep = 1; }
			else if (KStep == 1 && Time > 24.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeKeys%d"), KTab), true, false); KStep = 2; }
			else if (KStep == 2 && Time > 25.5f) { FGenericPlatformMisc::RequestExit(false); }
		}
	}
	// -EyeMapTest: la mappa 3D (foto), poi una tana nascosta (il nido) che si sveglia (foto e log)
	static const bool bMapTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMapTest"));
	if (bMapTest)
	{
		static int32 MStep = 0;
		AEyeSurvivor* MP = GetPlayer();
		if (MP && MStep == 0 && Time > 22.f) { MP->OpenMenu(EEyeMenu::Map); MStep = 1; }
		else if (MP && MStep == 1 && Time > 24.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMap3D"), true, false); MStep = 2; }
		else if (MP && MStep == 2 && Time > 25.5f)
		{
			MP->CloseMenu();
			FVector L;
			if (EyeLairs::LairSpot(this, PlanetAtWorld(MP->GetActorLocation().X), 1, L)) { MP->Teleport(L + FVector(4000.f, 0.f, 600.f)); UE_LOG(LogTemp, Display, TEXT("EyeMapTest: vado alla tana a %s"), *L.ToCompactString()); }
			MStep = 3;
		}
		else if (MP && MStep == 3 && Time > 33.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeMapTest: tane sveglie %d, vita %.0f"), EyeLairs::NumWoken(), MP->GetHealth());
			FScreenshotRequest::RequestScreenshot(TEXT("EyeLair"), true, false);
			MStep = 4;
		}
		else if (MStep == 4 && Time > 35.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	Alpha = SpaceAlpha(this);
	UpdateStars(Cam, Alpha);
	UpdatePlanets(Cam, Alpha, Dt);
	UpdateAtmosphere(Cam, Dt);
	UpdateCannons(Dt);
	UpdateBalls(Dt);
	UpdatePirates(Dt, Alpha);
	UpdateStation(Cam);   // (Claude di Simo) la base spaziale dei mercanti
	// (Claude di Simo) -EyeSchiantoTest: la navetta lanciata contro un gigante (sul pianeta) e contro la base spaziale (in orbita, a 720 e 3000 m/s)
	static const bool bCrashT = FParse::Param(FCommandLine::Get(), TEXT("EyeSchiantoTest"));
	if (bCrashT)
	{
		static float CT = 0.f; static int32 CS = 0; static TWeakObjectPtr<AEyeGiant> CG; static FVector Target; static int32 InFrames = 0, AllFrames = 0;
		CT += Dt;
		AEyeSurvivor* Me = GetPlayer();
		AEyeWingShip* W = AEyeWingShip::Mine(this);
		auto Launch = [&](const FVector& Tgt, float Speed, const TCHAR* What)
		{
			Target = Tgt;
			W = AEyeWingShip::DebugCall(Me, Tgt - FVector(9000.f, 0.f, 0.f));
			if (W) { if (!Me->IsRiding()) { W->SitDownPublic(Me); } W->DebugFly(FVector(Speed, 0.f, 0.f)); }
			UE_LOG(LogTemp, Display, TEXT("EyeSchianto: navetta lanciata contro %s a %.0f m/s da 90 m"), What, Speed / 100.f);
		};
		auto Check = [&](const TCHAR* What)
		{
			if (!W) { return; }
			if (Station && CS >= 4) { Target = Station->GetHallDoor() + FVector(CS >= 6 ? 2000.f : 0.f, 0.f, 250.f); }   // la base com'e' adesso
			const float Dx = (W->GetPos().X - Target.X) / 100.f;
			UE_LOG(LogTemp, Display, TEXT("EyeSchianto: %s: fotogrammi DENTRO %d su %d (a %.0f m dal bersaglio lungo il volo)"), What, InFrames, AllFrames, Dx);
			InFrames = AllFrames = 0;
		};
		if (Me && CS == 0 && CT > 22.f) { CG = AEyeGiant::SpawnAt(GetWorld(), Me->GetActorLocation() + FVector(6000.f, 0.f, 0.f), 180.f); CS = 1; }
		else if (Me && CS == 1 && CT > 24.f && CG.IsValid()) { const FBox B = CG->GetComponentsBoundingBox(true); Launch(FVector(CG->GetActorLocation().X, CG->GetActorLocation().Y, B.Min.Z + (B.Max.Z - B.Min.Z) * 0.55f), 30000.f, TEXT("il gigante")); CS = 2; }
		if (W && (CS == 2 || CS == 4 || CS == 6)) { FVector Pr = W->GetPos(); ++AllFrames; if (EyeSolid::PushOut(this, Pr, 380.f)) { ++InFrames; } }   // dentro davvero? (sfera un po' piu' piccola)
		if (Station && (CS == 4 || CS == 6)) { Target = Station->GetHallDoor() + FVector(CS >= 6 ? 2000.f : 0.f, 0.f, 250.f); }
		if (W && (CS == 2 || CS == 4) && FMath::Fmod(CT, 0.2f) < Dt) { UE_LOG(LogTemp, Display, TEXT("EyeSchianto: t %.1f x %.0f vel %.0f guidata %d cade %d"), CT, (W->GetPos().X - Target.X) / 100.f, W->GetVelPublic().X, W->IsPiloted() ? 1 : 0, W->IsFallingPublic() ? 1 : 0); }
		else if (CS == 2 && CT > 26.f) { Check(TEXT("gigante")); FScreenshotRequest::RequestScreenshot(TEXT("EyeCrash_Gigante"), true, false); W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f)); if (W) { W->DebugFly(FVector::ZeroVector); } CS = 3; }
		else if (Me && CS == 3 && CT > 32.5f && Station && FMath::Fmod(CT, 100.f) < 32.5f + Dt)
		{
			for (const float Hz : { -300.f, 250.f })
			{
				const FVector Base0 = Station->GetHallDoor() + FVector(0.f, 0.f, Hz);
				FString Row; FVector Sph;
				for (int32 k = -60; k <= 60; ++k)
				{
					const FVector P = Base0 + FVector(k * 100.f, 0.f, 0.f);
					const FVector Lc = (P - Station->GetFrameOffset()) / 50.f;
					const bool bCell = Station->GetCells().Contains(FIntVector(FMath::FloorToInt(Lc.X), FMath::FloorToInt(Lc.Y), FMath::FloorToInt(Lc.Z)));
					Sph = P; const bool bPush = Station->PushSphere(Sph, 450.f);
					Row += bCell ? TEXT("#") : (bPush ? TEXT("o") : TEXT("."));
				}
				UE_LOG(LogTemp, Display, TEXT("EyeSchianto: fila a %.0f cm dalla porta (1 m a segno, # blocco, o sfera spinta): %s"), Hz, *Row);
			}
		}
		else if (Me && CS == 3 && CT > 33.f && Station) { Launch(Station->GetHallDoor() + FVector(0.f, 0.f, 250.f), 72000.f, TEXT("la base spaziale")); CS = 4; }
		else if (CS == 4 && CT > 35.f) { Check(TEXT("base a 720 m/s")); CS = 5; }
		else if (Me && CS == 5 && CT > 36.f && Station) { Launch(Station->GetHallDoor() + FVector(2000.f, 0.f, 250.f), 300000.f, TEXT("la base spaziale")); CS = 6; }
		else if (CS == 6 && CT > 38.f) { Check(TEXT("base a 3000 m/s")); FGenericPlatformMisc::RequestExit(false); CS = 7; }
	}
	// (Claude di Simo) -EyeStationSolidTest: la navetta guidata dentro la base spaziale (deve uscire), poi giu' sulla piazzola e su di nuovo
	static const bool bSolidSt = FParse::Param(FCommandLine::Get(), TEXT("EyeStationSolidTest"));
	if (bSolidSt)
	{
		static float ST = 0.f; static int32 SS = 0; static FVector Start;
		ST += Dt;
		AEyeSurvivor* Me = GetPlayer();
		AEyeWingShip* W = AEyeWingShip::Mine(this);
		if (Me && SS == 0 && ST > 20.f) { W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f)); if (W) { W->SitDownPublic(Me); } SS = 1; }
		else if (Me && W && SS == 1 && ST > 27.f && Station)
		{
			W = AEyeWingShip::DebugCall(Me, Station->GetCenter() + FVector(0.f, 0.f, -400.f)); if (W) { W->SitDownPublic(Me); }
			Start = W->GetPos();
			UE_LOG(LogTemp, Display, TEXT("EyeStationSolid: navetta messa dentro la base (a %.0f m dal centro)"), FVector::Dist(Start, Station->GetCenter()) / 100.f);
			SS = 2;
		}
		else if (Me && W && SS == 2 && ST > 29.f && Station)
		{
			FVector C = W->GetPos();
			const bool bStill = Station->PushSphere(C, 450.f);
			UE_LOG(LogTemp, Display, TEXT("EyeStationSolid: dopo 2 s spinta fuori di %.0f m, ancora dentro %d"), FVector::Dist(W->GetPos(), Start) / 100.f, bStill ? 1 : 0);
			W->DebugStandUp(Me);
			Start = Me->GetActorLocation();
			SS = 3;
		}
		else if (Me && SS == 3 && ST > 32.f && Station)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeStationSolid: sceso sulla piazzola: sulla base %d, mosso da solo di %.0f cm in 3 s, a %.0f cm dalla piazzola"), Station->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, FVector::Dist(Me->GetActorLocation(), Start), FVector::Dist(Me->GetActorLocation(), Station->GetPad()));
			ReturnHome(Me);
			SS = 4;
		}
		else if (Me && W && SS == 4 && ST > 34.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeStationSolid: di nuovo in navetta %d (a %.0f cm dal posto di guida)"), Me->IsRiding() ? 1 : 0, FVector::Dist(Me->GetActorLocation(), W->GetPos()));
			FGenericPlatformMisc::RequestExit(false);
			SS = 5;
		}
	}
	// (Claude di Simo) -EyeStationDownTest[=navetta]: in navetta alla base spaziale, giu' sulla piazzola, poi verso il pianeta
	// (a piedi dal bordo, o con la navetta): ogni 2 s dove sei, se il mondo a blocchi e' acceso, i soldati vicini; con le foto
	static FString DownMode;
	static const bool bDownTest = FParse::Value(FCommandLine::Get(), TEXT("EyeStationDownTest="), DownMode) || FParse::Param(FCommandLine::Get(), TEXT("EyeStationDownTest"));
	if (bDownTest)
	{
		static float DT = 0.f, NextLog = 0.f; static int32 DS = 0, Shots = 0; static float DownAt = 0.f;
		DT += Dt;
		AEyeSurvivor* Me = GetPlayer();
		AEyeWingShip* W = AEyeWingShip::Mine(this);
		const bool bShip = DownMode.Equals(TEXT("navetta"), ESearchCase::IgnoreCase);
		if (Me && DS == 0 && DT > 20.f) { W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f)); if (W) { W->SitDownPublic(Me); } DS = 1; }
		else if (Me && W && DS == 1 && DT > 27.f && Station)
		{
			W = AEyeWingShip::DebugCall(Me, Station->GetPad() + FVector(0.f, 3000.f, 400.f)); if (W) { W->SitDownPublic(Me); }
			DS = 5;
		}
		else if (Me && W && DS == 5 && DT > 29.f) { LandOnStation(Me, bShip ? W : nullptr); if (!bShip) { W->DebugStandUp(Me); LandOnStation(Me, nullptr); } DS = 2; }   // come F dalla navetta
		else if (Me && DS == 2 && DT > 32.f && Station)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeStationDown: in navetta %d, sulla piazzola %d, orbita %d"), Me->IsRiding() ? 1 : 0, Station->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, InOrbit(this) ? 1 : 0);
			FScreenshotRequest::RequestScreenshot(TEXT("Down_0_base"), true, false);
			if (bShip) { ReturnHome(Me); }
			else { Me->Teleport(Station->GetCenter() + FVector(0.f, 4000.f, 200.f)); }   // fuori dal bordo: si cade
			DownAt = DT; DS = 3;
		}
		else if (Me && DS == 3)
		{
			if (bShip && W && Me->IsRiding()) { W->DebugFly(FVector(0.f, 0.f, -20000.f)); }   // giu' a 200 m/s
			if (DT > NextLog)
			{
				NextLog = DT + 2.f;
				FVector FC; double FR = 0.0;
				const bool bFreeNow = GetFreeOrbit(this, FC, FR);
				const FVector At = bShip && W ? W->GetPos() : Me->GetActorLocation();
				int32 Sides[4] = { 0, 0, 0, 0 };
				const AEyeHorde* Hd = AEyeHorde::Get(this);
				const int32 Near = Hd ? Hd->CountNear(At, 3000000.f, Sides) : -1;
				AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
				UE_LOG(LogTemp, Display, TEXT("EyeStationDown: %.0f s: quota %.0f m (Z %.0f m), orbita %d, spazio libero %d, pianeta %d, morto %d, soldati entro 30 km %d (folla nascosta %d), mondo: %s"),
					DT - DownAt, AltitudeOf(this, At) / 100.f, At.Z / 100.f, InOrbit(this) ? 1 : 0, bFreeNow ? 1 : 0, EyeTerra::PlanetAtWorld(At.X), Me->IsDead() ? 1 : 0, Near,
					Hd && Hd->IsHidden() ? 1 : 0, VW ? *VW->DebugLoad() : TEXT("-"));
			}
			static const float ShotAt[] = { 4.f, 12.f, 24.f, 40.f };
			if (Shots < 4 && DT - DownAt > ShotAt[Shots]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Down_%d"), Shots + 1), true, false); ++Shots; }
			if (DT - DownAt > 46.f) { FGenericPlatformMisc::RequestExit(false); DS = 4; }
		}
	}
	// (Claude di Simo) -EyeDuoOrbitTest (su tutti e due): in navetta in orbita, poi ogni 3 s dove sono io, dove vedo gli altri e la base
	static const bool bDuoOrbit = FParse::Param(FCommandLine::Get(), TEXT("EyeDuoOrbitTest"));
	if (bDuoOrbit)
	{
		static float OT = 0.f, OLog = 0.f; static int32 OS = 0;
		OT += Dt;
		AEyeSurvivor* Me = GetPlayer();
		if (Me && OS == 0 && OT > 22.f)
		{
			const FVector Side = EyeNet::IsClient(this) ? FVector(0.f, 3000.f, 0.f) : FVector::ZeroVector;
			if (AEyeWingShip* W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + Side + FVector(0.f, 0.f, 560000.f))) { W->SitDownPublic(Me); }
			OS = 1;
		}
		else if (Me && OS == 1 && OT > 32.f && OT > OLog)
		{
			OLog = OT + 3.f;
			FString Others;
			for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It) { if (*It != Me) { Others += FString::Printf(TEXT(" [%s a %.0f m da me]"), *It->GetActorLocation().ToCompactString(), FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) / 100.f); } }
			UE_LOG(LogTemp, Display, TEXT("EyeDuoOrbit: %s io %s, orbita %d, base %s, altri:%s"), EyeNet::IsClient(this) ? TEXT("OSPITE") : TEXT("HOST"), *Me->GetActorLocation().ToCompactString(), bFree ? 1 : 0,
				Station ? *Station->GetCenter().ToCompactString() : TEXT("-"), *Others);
			if (OT > 50.f) { FGenericPlatformMisc::RequestExit(false); OS = 2; }
		}
	}
	// (Claude di Simo) -EyePirateDuoTest (su tutti e due): chi ospita decolla e chiama una nave pirata; chi e' entrato le spara
	// e uccide un pirata della ciurma; tutti e due scrivono ogni 3 s le navi che vedono (blocchi, ciurma, vita): devono essere uguali
	static const bool bPirateDuo = FParse::Param(FCommandLine::Get(), TEXT("EyePirateDuoTest"));
	if (bPirateDuo)
	{
		static float PT = 0.f, PLog = 0.f, PHit = 0.f; static int32 PS = 0;
		PT += Dt;
		AEyeSurvivor* Me = GetPlayer();
		AEyeTerraBase* PBase = AEyeTerraBase::Get(this);
		const bool bCl = EyeNet::IsClient(this);
		FVector PCab; FRotator PLook;
		if (!bCl && Me && PBase && PS == 0 && PT > 22.f && PBase->GetShipCabin(PCab, PLook)) { Me->Teleport(PCab); PBase->DebugLaunch(Me); PS = 1; }
		if (!bCl && PS == 1 && PT > 30.f) { AEyeSpacePirateShip* Np = SpawnPirate(true, Me ? (Me->GetFaction() + 1) % 3 : 1, false); UE_LOG(LogTemp, Display, TEXT("EyePirateDuo: nave chiamata %d"), Np ? 1 : 0); PS = 2; }
		if (bCl && Me && PT > 42.f && PT < 47.f && PT > PHit)
		{
			PHit = PT + 0.5f;
			for (AEyeSpacePirateShip* Pq : Pirates)
			{
				if (!IsValid(Pq) || Pq->IsSinking()) { continue; }
				Pq->TakeCannonball(Pq->ToWorld(FVector(Pq->Len * 0.5f, 0.5f, Pq->DeckZ - 2.f)), true);
				if (PS == 0)
				{
					PS = 3;
					for (int32 ci = 0; ci < 8; ++ci)
					{
						if (AEyeSpacePirate* Cm = Pq->GetCrewAt(ci); Cm && !Cm->IsDead()) { FPointDamageEvent Ev; Ev.Damage = 500.f; Cm->TakeDamage(500.f, Ev, nullptr, Me); UE_LOG(LogTemp, Display, TEXT("EyePirateDuo: colpito il pirata %d"), ci); break; }
					}
				}
				break;
			}
		}
		if (PT > 26.f && PT > PLog)
		{
			PLog = PT + 3.f;
			FString Out;
			for (AEyeSpacePirateShip* Pq : Pirates) { if (IsValid(Pq)) { Out += FString::Printf(TEXT(" [id %d a %s blocchi %d ciurma %d vita %.0f%s%s]"), Pq->GetNetId(), *Pq->GetCenter().ToCompactString(), Pq->GetCells().Num(), Pq->CrewAlive(), Pq->GetHealth01() * 100.f, Pq->IsSinking() ? TEXT(" affonda") : TEXT(""), Pq->IsPuppet() ? TEXT(" pupazzo") : TEXT("")); } }
			UE_LOG(LogTemp, Display, TEXT("EyePirateDuo: %s %.0f s:%s"), bCl ? TEXT("OSPITE") : TEXT("HOST"), PT, Out.IsEmpty() ? TEXT(" nessuna") : *Out);
		}
		if (PT > 62.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	static const bool bStationTest = FParse::Param(FCommandLine::Get(), TEXT("EyeStationTest"));
	if (bStationTest) { UpdateStationTest(Dt); }
	static const bool bCapitalTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCorazzataTest"));
	if (bCapitalTest) { UpdateCapitalTest(Dt); }
	UpdateCapitalDecks(Dt);   // (Claude di Manu) la sovrastruttura sul dorso degli incrociatori
	UpdateBoarding(Dt);
	if (bTest)
	{
		UpdateTest(Dt);
	}
	// prova in rete (-EyeShipNetTest): chi ospita decolla e gira la nave; tutti scrivono dove la vedono
	static const bool bNetTest = FParse::Param(FCommandLine::Get(), TEXT("EyeShipNetTest"));
	if (bNetTest)
	{
		NetTestTime += Dt;
		AEyeTerraBase* Base = AEyeTerraBase::Get(this);
		AEyeSurvivor* P = GetPlayer();
		FVector Cab;
		FRotator Look;
		if (NetTestStep == 0 && EyeNet::IsNet(this) && !EyeNet::IsClient(this) && NetTestTime > 70.f && Base && P && Base->GetShipCabin(Cab, Look))
		{
			P->Teleport(Cab);
			Base->DebugLaunch(P);
			NetTestStep = 1;
			UE_LOG(LogTemp, Display, TEXT("RETE: prova nave, decollo"));
		}
		if (NetTestStep == 1 && NetTestTime > 78.f && Base)
		{
			Base->DebugSetShipYaw(30.f);
			NetTestStep = 2;
		}
		if (NetTestTime > 95.f && NetTestStep < 3)
		{
			NetTestStep = 3;
			UE_LOG(LogTemp, Display, TEXT("RETE: prova nave, in volo %d, spostata %s, gira %.0f"), Base && Base->IsFlying() ? 1 : 0, Base ? *Base->GetShipOffset().ToString() : TEXT("-"), Base ? Base->GetShipYaw() : 0.f);
			// chi entra: la nave-casa di chi ospita si vede? (blocchi, distanza) e una foto da vicino
			if (EyeNet::IsClient(this) && Base && P)
			{
				const FVector SC = Base->GetShipCenter();
				const FVector Eye = SC + FVector(-4000.f, -3500.f, 1500.f);
				P->Teleport(Eye);
				const FRotator R = (SC - (Eye + FVector(0, 0, 160.f))).Rotation();
				P->SetView(R.Yaw, R.Pitch);
				int32 Wings = 0;
				for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It) { ++Wings; }
				UE_LOG(LogTemp, Display, TEXT("RETE: chi entra vede la nave-casa: blocchi %d, centro %s, navi personali %d"), Base->GetShipCells().Num(), *SC.ToString(), Wings);
				NetTestStep = 4;
			}
		}
		if (NetTestStep == 4 && NetTestTime > 97.f)
		{
			NetTestStep = 5;
			FScreenshotRequest::RequestScreenshot(TEXT("EyeNetShip"), true, false);
		}
	}
}

AEyeSurvivor* AEyeTerraSpace::GetPlayer() const
{
	const APlayerController* PC = LocalPC(this);
	return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
}

UStaticMeshComponent* AEyeTerraSpace::Box(const FVector& Size, const FLinearColor& C, float Em, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(RootComponent);
	M->SetAbsolute(true, true, true);
	M->SetStaticMesh(EyeAssets::CubeShape(Shape));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetWorldScale3D(Size / 100.f);
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, 0.45f);
	M->SetCustomPrimitiveDataFloat(5, 0.8f);
	M->RegisterComponent();
	return M;
}

void AEyeTerraSpace::Hint(AEyeSurvivor* P, const FString& Text, float Every)
{
	if (!P)
	{
		return;
	}
	if (Text != LastHint || Time > HintTimer)
	{
		P->ShowMessage(Text, 3.f);
		LastHint = Text;
		HintTimer = Time + Every;
	}
}

// ---------------------------------------------------------------------------
// Il cielo che diventa spazio
// ---------------------------------------------------------------------------

namespace
{
 constexpr int32 CosmosW=2048, CosmosH=1024;
 TArray<FColor> PaintCosmos()
 {
  TArray<FColor> Pixels;
  Pixels.SetNumUninitialized(CosmosW*CosmosH);
  for(int32 y=0;y<CosmosH;++y)
  {
   float Lat=PI*((y+0.5f)/CosmosH-0.5f);
   for(int32 x=0;x<CosmosW;++x)
   {
    float Lon=2.f*PI*(x+0.5f)/CosmosW;
    FVector D(FMath::Cos(Lat)*FMath::Cos(Lon),FMath::Cos(Lat)*FMath::Sin(Lon),FMath::Sin(Lat));
    FVector P=D*3.1+FVector(8.7,3.8,1.9);
    float Fold=FMath::PerlinNoise3D(P);
    P+=FVector(Fold,0.4*Fold,-0.7*Fold);
    float Dust=0.f, Amp=0.66f;
    for(int k=0;k<7;++k){Dust+=Amp*FMath::PerlinNoise3D(P); P=P*2.08+FVector(5.1,1.9,3.2); Amp*=0.59f;}
    float Z=D.Z-0.32*D.X+0.18*D.Y+0.28*Fold+0.13*Dust;
    float Band=FMath::Exp(-11.f*Z*Z);
    float Veil=FMath::Clamp(0.39f+Dust+0.26f*Fold,0.f,1.f);
    float Rift=1.f-0.92f*FMath::Exp(-470.f*FMath::Square(Z+0.23f*Dust));
    float Hue=FMath::Clamp(float(0.5+0.44*D.Y+0.47*Fold),0.f,1.f);
    FLinearColor Gas=FMath::Lerp(FLinearColor(0.016f,0.42f,0.62f),FLinearColor(0.48f,0.09f,0.54f),Hue);
    FLinearColor C=FLinearColor(0.001f,0.002f,0.009f)+Gas*((0.04f+Band)*Veil*Veil*Rift);
    C+=FLinearColor(0.95f,0.49f,0.24f)*(FMath::Exp(-130.f*Z*Z)*Veil*Veil*Veil*Rift);
    Pixels[y*CosmosW+x]=C.ToFColor(true);
   }
  }
  return Pixels;
 }
}
void AEyeTerraSpace::UpdateStars(const FVector& Cam, float A)
{
	if (!Stars)
	{
		return;
	}
	const bool bShow = A > 0.02f;
	if(Stars->IsVisible()!=bShow) Stars->SetVisibility(bShow,true);
 if(!bShow) return;
 Stars->SetWorldLocation(Cam);
 for(int i=0;i<StarLayers.Num();++i)
  if(auto* Light=Cast<UMaterialInstanceDynamic>(StarLayers[i]->GetMaterial(0)))
   Light->SetScalarParameterValue(TEXT("Intensity"),(i==2?3.f:8.f)*A*A);
 if(!DeepSky)
 {
  static TFuture<TArray<FColor>> Job=Async(EAsyncExecution::ThreadPool,[](){return PaintCosmos();});
  static TArray<FColor> Pixels;
  if(Pixels.IsEmpty() && Job.IsValid() && Job.IsReady()) Pixels=Job.Get();
  if(!Pixels.IsEmpty())
  {
   if(auto* Mat=EyeAssets::Material(TEXT("M_PlanetTex")))
   {
    auto* Tex=UTexture2D::CreateTransient(CosmosW,CosmosH,PF_B8G8R8A8);
    auto& Bulk=Tex->GetPlatformData()->Mips[0].BulkData;
    FMemory::Memcpy(Bulk.Lock(LOCK_READ_WRITE),Pixels.GetData(),Pixels.Num()*sizeof(FColor));
    Bulk.Unlock(); Tex->SRGB=true; Tex->NeverStream=true; Tex->UpdateResource();
    DeepSky=NewObject<UProceduralMeshComponent>(this);
    DeepSky->SetupAttachment(Stars);
    DeepSky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DeepSky->SetCastShadow(false);
    DeepSky->RegisterComponent();
    TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> Ind;
    for(int y=0;y<=64;++y) for(int x=0;x<=128;++x)
    {
     float U=x/128.f,B=y/64.f,L=2*PI*U,H=PI*(B-0.5f);
     FVector D(FMath::Cos(H)*FMath::Cos(L),FMath::Cos(H)*FMath::Sin(L),FMath::Sin(H));
     int j=V.Add(D*6500000.0); N.Add(-D); UV.Add(FVector2D(U,B));
     if(x&&y) Ind.Append({j-130,j-129,j,j-130,j,j-1,j,j-129,j-130,j-1,j,j-130});
    }
    DeepSky->CreateMeshSection(0,V,Ind,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
    auto* SkyMat=UMaterialInstanceDynamic::Create(Mat,this);
    SkyMat->SetTextureParameterValue(TEXT("Tex"),Tex);
    SkyMat->SetVectorParameterValue(TEXT("Tint"),FLinearColor::White);
    SkyMat->SetVectorParameterValue(TEXT("Atmo"),FLinearColor::Black);
    SkyMat->SetScalarParameterValue(TEXT("LightK"),0.f);
    DeepSky->SetMaterial(0,SkyMat);
   }
  }
 }
 if(DeepSky)
  if(auto* SkyMat=Cast<UMaterialInstanceDynamic>(DeepSky->GetMaterial(0)))
  {
   SkyMat->SetScalarParameterValue(TEXT("Ambient"),A*A*(0.68f+WarpBlend));
   SkyMat->SetVectorParameterValue(TEXT("Tint"),FLinearColor(1.f-0.6f*WarpBlend,1.f,1.f+WarpBlend));
  }
 if (UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Stars->GetMaterial(0)))
	{
		MID->SetScalarParameterValue(TEXT("Intensity"), 9.f * A * A);
	}
}

// ---------------------------------------------------------------------------
// La nave-casa: dove e', i suoi cannoni
// ---------------------------------------------------------------------------

bool AEyeTerraSpace::GetHomeShip(FVector& OutCenter, FVector& OutForward, FVector& OutRight) const
{
	const AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!Base || !Base->IsFlying())
	{
		return false;
	}
	OutCenter = Base->FlyPoint(Base->ShipPoint(FVector(30.f, HomeW * 0.5f, 6.f)));
	OutForward = (Base->FlyPoint(Base->ShipPoint(FVector(40.f, 10.f, 6.f))) - Base->FlyPoint(Base->ShipPoint(FVector(20.f, 10.f, 6.f)))).GetSafeNormal();
	OutRight = FVector::CrossProduct(FVector::UpVector, OutForward).GetSafeNormal();
	return true;
}

bool AEyeTerraSpace::HitsHome(const FVector& P) const
{
	const AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!Base || !Base->IsFlying())
	{
		return false;
	}
	return Base->GetShipCells().Contains(AEyeVoxelWorld::ToVoxel(Base->FlyLocal(P)));
}

void AEyeTerraSpace::UpdateCannons(float Dt)
{
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	const bool bFly = Base && Base->IsFlying();
	if (Cannons.Num() == 0)
	{
		if (!bFly)
		{
			return;
		}
		// 8 cannoni: canna e affusto, quattro per fianco
		for (int32 i = 0; i < 8; ++i)
		{
			Cannons.Add(Box(FVector(48.f, 48.f, 230.f), FLinearColor(0.03f, 0.03f, 0.035f), 0.f, TEXT("Cylinder")));
			Cannons.Add(Box(FVector(110.f, 90.f, 55.f), FLinearColor(0.09f, 0.04f, 0.02f)));
		}
	}
	for (UStaticMeshComponent* C : Cannons)
	{
		if (C && C->IsVisible() != bFly)
		{
			C->SetVisibility(bFly);
		}
	}
	if (!bFly)
	{
		Queued.Reset();
		return;
	}
	for (int32 i = 0; i < 8; ++i)
	{
		const float X = CannonX[i % 4];
		const float Y = i < 4 ? -0.6f : HomeW + 0.6f;
		const FVector At = Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ)));
		const FVector Out = (Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ))) - Base->FlyPoint(Base->ShipPoint(FVector(X, HomeW * 0.5f, CannonZ)))).GetSafeNormal2D();
		Cannons[i * 2]->SetWorldLocationAndRotation(At + Out * 70.f, FRotationMatrix::MakeFromZ(Out).Rotator());
		Cannons[i * 2 + 1]->SetWorldLocationAndRotation(At - Out * 10.f - FVector(0, 0, 40.f), Out.Rotation());
		CannonReady[i] = FMath::Max(0.f, CannonReady[i] - Dt);
	}
	// l'equipaggio: i cannoni si usano anche a mano, in piedi accanto (F), mirando col mouse
	UpdateManned(Base, Dt);

	// In plancia, nello spazio: Q bordata a sinistra, E a destra
	AEyeSurvivor* P = GetPlayer();
	APlayerController* PC = LocalPC(this);
	if (P && PC && OwnsHelmKeys(P) && !P->IsInMenu())
	{
		if (PC->WasInputKeyJustPressed(EKeys::Q)) { FireHomeBroadside(-1); }
		if (PC->WasInputKeyJustPressed(EKeys::E)) { FireHomeBroadside(1); }
		if (Alpha > 0.9f)
		{
			Hint(P, TEXT("Q  Sinistra    |    E  Destra    |    Mouse  Alzo"), 25.f);
		}
	}

	// le cannonate in coda, una dopo l'altra
	FVector HC, HF, HR;
	GetHomeShip(HC, HF, HR);
	for (int32 q = Queued.Num() - 1; q >= 0; --q)
	{
		if (Time < Queued[q].Value)
		{
			continue;
		}
		const int32 k = Queued[q].Key;   // 0..3 cannone, +4 se a destra
		Queued.RemoveAt(q);
		const float X = CannonX[k % 4];
		const FVector DoorOut = (Base->FlyPoint(Base->ShipPoint(FVector(X, -0.6f, CannonZ))) - Base->FlyPoint(Base->ShipPoint(FVector(X, HomeW * 0.5f, CannonZ)))).GetSafeNormal2D();
		const bool bWantRight = k >= 4;
		const bool bDoorIsRight = FVector::DotProduct(DoorOut, HR) > 0.f;
		const float Y = (bWantRight == bDoorIsRight) ? -0.6f : HomeW + 0.6f;
		const FVector At = Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ)));
		const FVector Out = (Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ))) - Base->FlyPoint(Base->ShipPoint(FVector(X, HomeW * 0.5f, CannonZ)))).GetSafeNormal2D();
		const float Pitch = P ? FMath::Clamp(P->GetView().Pitch, -25.f, 25.f) : 0.f;
		FVector Dir = Out * FMath::Cos(FMath::DegreesToRadians(Pitch)) + FVector::UpVector * FMath::Sin(FMath::DegreesToRadians(Pitch));
		Dir = FMath::VRandCone(Dir, FMath::DegreesToRadians(1.2f));
		const FVector Muzzle = At + Out * 190.f;
		// (Edward) i cannonieri puntano la nave pirata che sta da quel lato (prima le bordate passavano sopra o sotto)
		for (AEyeSpacePirateShip* Pi : Pirates)
		{
			if (!IsValid(Pi) || Pi->IsSinking() || Pi->IsDockedToHome() || Pi->IsFriendly()) { continue; }
			const FVector To = Pi->GetCenter() - FVector(0, 0, 120.f) - Muzzle;
			// i cannoni girano: basta che non sia dall'altra parte dello scafo (con la guida col mouse il pirata finisce spesso davanti)
			if (To.Size() > 14000.f || FVector::DotProduct(To.GetSafeNormal(), Out) < -0.15f) { continue; }
			const FVector Aim = Pi->GetCenter() - FVector(0, 0, 120.f) + Pi->GetVel() * (To.Size() / BallSpeed)
				+ FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 80.f));
			Dir = (Aim - Muzzle - Base->GetShipVelocity() * (To.Size() / BallSpeed)).GetSafeNormal();
			break;
		}
		FireCannonball(Muzzle, Dir * BallSpeed + Base->GetShipVelocity(), true);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Flash(Muzzle, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.15f);
			FX->Smoke(Muzzle + Out * 60.f, 3, 140.f, FLinearColor(0.35f, 0.33f, 0.31f), 2.5f, 20.f);
			FX->Sparks(Muzzle, Out, 10, FLinearColor(1.f, 0.6f, 0.2f), 1600.f);
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), Muzzle, 1.f, FMath::FRandRange(0.9f, 1.1f), 12000.f); }
		AEyeSurvivor::Shake(this, Muzzle, 0.25f, 4000.f);
	}
}

void AEyeTerraSpace::UpdateManned(AEyeTerraBase* Base, float Dt)
{
	AEyeSurvivor* P = GetPlayer();
	APlayerController* PC = LocalPC(this);
	if (!P || !PC || P->IsRiding() || P->IsDead() || P->IsInMenu())
	{
		Manned = -1;
		return;
	}
	auto CannonAt = [Base](int32 i, FVector& OutAt, FVector& OutOut)
	{
		const float X = CannonX[i % 4];
		const float Y = i < 4 ? -0.6f : HomeW + 0.6f;
		OutAt = Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ)));
		OutOut = (OutAt - Base->FlyPoint(Base->ShipPoint(FVector(X, HomeW * 0.5f, CannonZ)))).GetSafeNormal2D();
	};
	const FVector Feet = P->GetActorLocation();
	// il cannone piu' vicino (entro 3 m)
	int32 Near = -1;
	float Best = 300.f;
	for (int32 i = 0; i < 8; ++i)
	{
		FVector At, Out;
		CannonAt(i, At, Out);
		const float D = FVector::Dist2D(Feet, At - Out * 60.f) + FMath::Abs(Feet.Z + 60.f - At.Z) * 0.5f;
		if (D < Best) { Best = D; Near = i; }
	}
	const bool bF = PC->WasInputKeyJustPressed(EKeys::F);
	if (Manned >= 0)
	{
		FVector At, Out;
		CannonAt(Manned, At, Out);
		if (bF || Near != Manned)
		{
			Manned = -1;
			P->ShowMessage(TEXT("LASCI IL CANNONE"), 1.2f);
			return;
		}
		// mira dove guardi, ma solo verso fuori (fino a 70 gradi di lato, -30 / +50 in alto)
		const FRotator View = P->GetView();
		const float OutYaw = Out.Rotation().Yaw;
		const float DYaw = FMath::Clamp(FMath::FindDeltaAngleDegrees(OutYaw, View.Yaw), -70.f, 70.f);
		const FRotator AimRot(FMath::Clamp(View.Pitch, -30.f, 50.f), OutYaw + DYaw, 0.f);
		const FVector Dir = AimRot.Vector();
		Cannons[Manned * 2]->SetWorldLocationAndRotation(At + Dir * 70.f, FRotationMatrix::MakeFromZ(Dir).Rotator());
		if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
		{
			if (CannonReady[Manned] <= 0.f)
			{
				FireOneCannon(Base, Manned, Dir);
				CannonReady[Manned] = 2.f;
			}
			else
			{
				P->ShowMessage(TEXT("IN RICARICA..."), 0.6f);
			}
		}
		Hint(P, TEXT("CANNONE: MOUSE MIRA, CLIC SINISTRO SPARA, F LASCIA"), 30.f);
		return;
	}
	if (Near >= 0)
	{
		FVector Cab;
		FRotator Look;
		const bool bHelm = Base->GetShipCabin(Cab, Look) && FVector::Dist(Feet, Base->FlyPoint(Cab)) < 300.f;
		if (!bHelm)
		{
			Hint(P, TEXT("F: USA IL CANNONE"), 6.f);
			if (bF)
			{
				Manned = Near;
				P->ShowMessage(TEXT("AL CANNONE! MIRA COL MOUSE, CLIC PER SPARARE"), 2.f);
			}
		}
	}
}

void AEyeTerraSpace::FireOneCannon(AEyeTerraBase* Base, int32 i, const FVector& InDir)
{
	const float X = CannonX[i % 4];
	const float Y = i < 4 ? -0.6f : HomeW + 0.6f;
	const FVector At = Base->FlyPoint(Base->ShipPoint(FVector(X, Y, CannonZ)));
	const FVector Dir = FMath::VRandCone(InDir, FMath::DegreesToRadians(0.6f));
	const FVector Muzzle = At + Dir * 190.f;
	FireCannonball(Muzzle, Dir * BallSpeed + Base->GetShipVelocity(), true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(Muzzle, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.15f);
		FX->Smoke(Muzzle + Dir * 60.f, 3, 140.f, FLinearColor(0.35f, 0.33f, 0.31f), 2.5f, 20.f);
		FX->Sparks(Muzzle, Dir, 10, FLinearColor(1.f, 0.6f, 0.2f), 1600.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), Muzzle, 1.f, FMath::FRandRange(0.9f, 1.1f), 12000.f); }
	AEyeSurvivor::Shake(this, Muzzle, 0.35f, 3000.f);
	// in rete: gli altri vedono il colpo (il proiettile nemico condiviso)
	if (EyeNet::IsNet(this))
	{
		if (AEyeSurvivor* P = GetPlayer()) { P->SendCannonShot(Muzzle, Dir * BallSpeed + Base->GetShipVelocity()); }
	}
}

void AEyeTerraSpace::FireHomeBroadside(int32 SideSign)
{
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!Base || !Base->IsFlying())
	{
		return;
	}
	float& Ready = SideSign > 0 ? ReadyRight : ReadyLeft;
	if (Time < Ready)
	{
		Hint(GetPlayer(), FString::Printf(TEXT("CANNONI %s IN RICARICA: %.0f S"), SideSign > 0 ? TEXT("DI DESTRA") : TEXT("DI SINISTRA"), Ready - Time), 0.5f);
		return;
	}
	Ready = Time + ReloadTime;
	for (int32 i = 0; i < 4; ++i)
	{
		Queued.Add(TPair<int32, float>(i + (SideSign > 0 ? 4 : 0), Time + i * 0.13f));
	}
}

// ---------------------------------------------------------------------------
// Le palle di cannone
// ---------------------------------------------------------------------------

static int32 GBallWhy[4] = { 0, 0, 0, 0 };   // prove: perche' spariscono le palle (caccia, pirata, terreno, tempo)

void AEyeTerraSpace::FireCannonball(const FVector& From, const FVector& Velocity, bool bFromPlayer, AEyeSpacePirateShip* FromPirate)
{
	FEyeCannonball B;
	B.FromPirate = FromPirate;
	B.Pos = From;
	B.Vel = Velocity;
	B.bFromPlayer = bFromPlayer;
	if (BallPool.Num() > 0)
	{
		B.Mesh = BallPool.Pop();
		B.Mesh->SetVisibility(true);
	}
	else
	{
		B.Mesh = Box(FVector(60.f), bFromPlayer ? FLinearColor(0.05f, 0.05f, 0.05f) : FLinearColor(0.08f, 0.02f, 0.01f), 0.f, TEXT("Sphere"));
	}
	// la palla rovente si vede nel nero
	B.Mesh->SetCustomPrimitiveDataVector4(0, bFromPlayer ? FVector4(1.f, 0.55f, 0.2f, 2.f) : FVector4(1.f, 0.15f, 0.05f, 2.f));
	B.Mesh->SetWorldLocation(From);
	Balls.Add(B);
}

void AEyeTerraSpace::UpdateBalls(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	AEyeSurvivor* P = GetPlayer();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (int32 i = Balls.Num() - 1; i >= 0; --i)
	{
		FEyeCannonball& B = Balls[i];
		B.Life += Dt;
		const FVector Step = B.Vel * Dt;
		const int32 N = FMath::Clamp(FMath::CeilToInt(Step.Size() / 40.f), 1, 64);
		bool bHit = false;
		// (Claude di Simo) LA CANNONATA COLPISCE TUTTO: prima passava attraverso nemici, veicoli, persone e giganti
		// (si fermava solo sui blocchi). Qui il primo che sta sulla traiettoria di questo fotogramma (0..1 del tratto).
		float ActorT = 2.f;
		FVector ActorAt = FVector::ZeroVector;
		AActor* ActorWho = nullptr;
		int32 HordeId = -1;   // (Claude di Manu) un carro o un soldato della folla delle battaglie preso in pieno
		if (B.bFromPlayer && B.Life > 0.02f)
		{
			const float Len = Step.Size();
			const FVector Dir = Len > 1.f ? Step / Len : FVector::ForwardVector;
			auto Consider = [&](AActor* Who, const FVector& C, float Radius)
			{
				const float T = FMath::Clamp(FVector::DotProduct(C - B.Pos, Dir), 0.f, Len);
				const FVector Near = B.Pos + Dir * T;
				if (FVector::DistSquared(Near, C) < Radius * Radius && Len > 1.f && T / Len < ActorT) { ActorT = T / Len; ActorAt = Near; ActorWho = Who; }
			};
			const FVector Mid = B.Pos + Step * 0.5f;
			const float Reach2 = FMath::Square(Len * 0.5f + 800.f);
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (It->IsDead() || FVector::DistSquared(It->GetActorLocation(), Mid) > Reach2) { continue; }
				Consider(*It, It->GetCenter(), 140.f);
			}
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
			{
				if (It->IsWrecked() || It->GetNetDriver() == P || FVector::DistSquared(It->GetActorLocation(), Mid) > Reach2) { continue; }
				Consider(*It, It->GetActorLocation() + FVector(0, 0, 110.f), It->GetKind() == EEyeVehicleKind::Tank ? 330.f : 230.f);
			}
			// tutto cio' che ha una forma da colpire (giganti, persone, altri giocatori...): una riga sul tratto
			FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeBall), false);
			if (P) { Q.AddIgnoredActor(P); }
			if (AEyeTerraBase* HB = AEyeTerraBase::Get(this)) { Q.AddIgnoredActor(HB); }
			if (AEyeWingShip* MyWing = AEyeWingShip::Mine(this)) { Q.AddIgnoredActor(MyWing); }
			FHitResult Hr;
			if (Len > 1.f && GetWorld()->LineTraceSingleByChannel(Hr, B.Pos, B.Pos + Step, ECC_Visibility, Q) && Hr.GetActor() && !Cast<AEyeVoxelWorld>(Hr.GetActor()))
			{
				const float T = Hr.Distance / Len;
				if (T < ActorT) { ActorT = T; ActorAt = Hr.ImpactPoint; ActorWho = Hr.GetActor(); }
			}
			// (Claude di Manu) LA FOLLA DELLE BATTAGLIE (carri compresi): prima la palla ci passava attraverso e scoppiava
			// a terra, e un carro da 1800 punti vita reggeva 10 cannonate. Ora il primo sulla traiettoria la ferma.
			FVector HordeHit;
			int32 HId = -1;
			if (Len > 1.f && AEyeHorde::RayHit(this, B.Pos, Dir, Len, HordeHit, HId))
			{
				const float T = FVector::Dist(B.Pos, HordeHit) / Len;
				if (T < ActorT) { ActorT = T; ActorAt = HordeHit; ActorWho = nullptr; HordeId = HId; }
			}
		}
		for (int32 k = 1; k <= N && !bHit; ++k)
		{
			const FVector S = B.Pos + Step * (float(k) / N);
			if (B.bFromPlayer)
			{
				// i meteoriti e i caccia delle pattuglie (Space/EyeSpaceHazards)
				if (AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this); Hz && B.Life > 0.05f && Hz->ShotHit(S)) { bHit = true; ++GBallWhy[0]; if (P) { P->MarkHit(false); } break; }
				// (Edward) le navi del cielo a blocchi: la cannonata le buca (una prova per tutto il tratto, al primo passo)
				FVector SkyHit;
				if (k == 1 && B.Life > 0.05f)
				{
					if (AEyeSkyWar* Sw = AEyeSkyWar::Get(this); Sw && Sw->RayHit(B.Pos, Step.GetSafeNormal(), Step.Size(), SkyHit)) { Sw->TakeShot(SkyHit, true); bHit = true; if (P) { P->MarkHit(false); } break; }
				}
				for (AEyeSpacePirateShip* Pi : Pirates)
				{
					if (IsValid(Pi) && !Pi->IsSinking() && Pi->HitsHull(S))
					{
						Pi->TakeCannonball(S, true); Pi->Provoke();
						++GBallWhy[1];
						// COLPI CHE SI SENTONO: il segno sul mirino; se affonda, un attimo al rallentatore e la camera trema
						if (P) { P->MarkHit(Pi->IsSinking()); }
						if (Pi->IsSinking())
						{
							if (P) { P->HitStop(0.12f); P->EyeNotice(); AEyeSurvivor::DiaryAdd(TEXT("Diario.Navi")); }
							AEyeSurvivor::Shake(this, S, 1.f, 1e9f);
						}
						bHit = true;
						break;
					}
				}
				// (Claude di Simo) LE NAVETTE DEGLI ALTRI GIOCATORI (anche guidate): il colpo va al loro computer
				if (!bHit && B.Life > 0.03f)
				{
					AEyeWingShip* MyWing = AEyeWingShip::Mine(this);
					for (TActorIterator<AEyeWingShip> It(GetWorld()); It; ++It)
					{
						if (*It == MyWing || !It->HitsHull(S)) { continue; }
						It->TakeHit(25.f, S);
						if (P) { P->MarkHit(false); }
						bHit = true;
						break;
					}
					if (bHit) { break; }
				}
				// (Claude di Simo) un nemico, un veicolo, un gigante sulla traiettoria: botto li' (ferisce e scava)
				if (!bHit && W && ActorT <= float(k) / N)
				{
					// preso in pieno: il colpo intero (un soldato muore, un veicolo salta in pochi colpi), poi il botto attorno
					if (IsValid(ActorWho))
					{
						FPointDamageEvent Ev;
						Ev.Damage = Cast<AEyeVehicle>(ActorWho) ? 2000.f : 600.f;   // (Claude di Simo) un veicolo preso in pieno salta (anche il carro, 1600)
						Ev.ShotDirection = B.Vel.GetSafeNormal();
						Ev.HitInfo.ImpactPoint = ActorAt;
						Ev.HitInfo.Location = ActorAt;
						ActorWho->TakeDamage(Ev.Damage, Ev, P ? P->GetController() : nullptr, P);
						UE_LOG(LogTemp, Display, TEXT("EyeBall: preso in pieno %s"), *ActorWho->GetName());
					}
					else if (HordeId >= 0)
					{
						// cannone: un carro salta con 2 colpi; laser (piu' veloce): 6 colpi
						const bool bLaserBall = B.Vel.Size() > 25000.f;
						AEyeHorde::HitUnit(this, HordeId, bLaserBall ? 320.f : 1000.f, ActorAt, P);
						UE_LOG(LogTemp, Display, TEXT("EyeBall: preso in pieno il soldato/carro %d della folla"), HordeId);
					}
					W->Detonate(ActorAt, 360.f, 240.f, P);
					if (P) { P->MarkHit(false); }
					bHit = true;
					break;
				}
				// TUTTO DISTRUTTIBILE: la palla che arriva a terra (o in un nemico) fa un cratere nei voxel
				// (Claude di Simo) gia' dopo 0,03 s (prima 0,15: i primi 24 m li attraversava)
				// (Claude di Simo) vetri, finestre, assi, foglie, stoffa: la palla li sfonda e va avanti (prima si fermava sul primo vetro
				// e il nemico dietro restava vivo)
				if (!bHit && W && B.Life > 0.03f && B.Pierced < 10 && !HitsHome(S))
				{
					const uint8 VT = W->GetVoxel(AEyeVoxelWorld::ToVoxel(S)) & 0x7F;
					using namespace EyeTerra;
					if (VT == GlassDark || VT == WindowLit || VT == FusedGlass || VT == Plank || VT == LeafDark || VT == Cloth || VT == ScrapWall || VT == Crate || VT == Sofa || VT == LampShade || VT == Lamp)
					{
						W->Carve(S, 110.f, false, 6);
						++B.Pierced;
						continue;
					}
				}
				if (!bHit && W && B.Life > 0.03f && !HitsHome(S) && W->IsSolid(AEyeVoxelWorld::ToVoxel(S)))
				{
					++GBallWhy[2];
					static const bool bShotLog = FParse::Param(FCommandLine::Get(), TEXT("EyeShipShotTest"));
					if (bShotLog) { UE_LOG(LogTemp, Display, TEXT("EyeBall: botto nei blocchi (tipo %d) dopo %.2f s a %s"), W->GetVoxel(AEyeVoxelWorld::ToVoxel(S)), B.Life, *S.ToString()); }
					W->Detonate(S, 420.f, 160.f, P);
					// (Claude di Simo) COLPO PERFORANTE: un muro sottile (dietro c'e' aria) la palla lo sfonda e va avanti piu' lenta,
					// fino a due muri; il terreno e i muri spessi la fermano
					const FVector Dir = B.Vel.GetSafeNormal();
					bool bThin = B.Pierced < 10 && B.Vel.Size() > 5000.f;
					for (int32 q = 2; q <= 6 && bThin; ++q) { bThin = !W->IsSolid(AEyeVoxelWorld::ToVoxel(S + Dir * (q * 100.f))); }
					if (bThin)
					{
						B.Pierced += 5;
						B.Vel *= 0.75f;
						if (bShotLog) { UE_LOG(LogTemp, Display, TEXT("EyeBall: muro sfondato, va avanti")); }
						continue;
					}
					bHit = true;
				}
			}
			else if (const AEyeSpacePirateShip* Shooter = B.FromPirate.Get(); Shooter && B.Life > 0.1f && [&]()
				{
					// (Edward) pirati contro pirati: la palla prende la nave dell'altra fazione
					for (AEyeSpacePirateShip* Pi : Pirates)
					{
						if (IsValid(Pi) && Pi != Shooter && !Pi->IsSinking() && Pi->GetFaction() != Shooter->GetFaction() && Pi->HitsHull(S)) { Pi->TakeCannonball(S); return true; }
					}
					return false;
				}())
			{
				bHit = true;
			}
			else if (B.FromPirate.IsValid() && B.FromPirate->IsFriendly()) { continue; }
			else if (P && !P->IsDead() && !P->IsRiding() && B.Life > 0.1f && FVector::DistSquared(S, P->GetActorLocation()+FVector(0,0,90)) < 75.f*75.f)
			{
				FPointDamageEvent Impact;
				Impact.Damage = 12.f;
				Impact.ShotDirection = B.Vel.GetSafeNormal();
				P->TakeDamage(Impact.Damage, Impact, nullptr, B.FromPirate.Get());
				bHit = true;
			}
			else if (AEyeWingShip* MineW = AEyeWingShip::Mine(this); MineW && B.Life > 0.1f && MineW->HitsHull(S))
			{
				// (Claude di Simo) i nemici colpiscono anche la tua navetta: prima lo scudo, poi lo scafo
				MineW->ApplyHit(20.f, S);
				bHit = true;
			}
			else if (HitsHome(S))
			{
				bHit = true;
				// (Claude di Simo) le cannonate nemiche danneggiano di nuovo la nave-casa: prima lo scudo, poi scafo e blocchi
				if (AEyeTerraBase* HB = AEyeTerraBase::Get(this)) { HB->BlastShip(S, 220.f); }
				if (FX)
				{
					FX->Fireball(S, 260.f);
					FX->Sparks(S, -B.Vel.GetSafeNormal(), 24, FLinearColor(1.f, 0.5f, 0.15f), 1500.f);
					FX->Smoke(S, 4, 160.f, FLinearColor(0.2f, 0.19f, 0.18f), 3.f, 40.f);
				}
				if (Sfx) { Sfx->Play(TEXT("explosion_near"), S, 1.f, FMath::FRandRange(0.9f, 1.1f), 9000.f); }
				AEyeSurvivor::Shake(this, S, 0.6f, 5000.f);
			}
			if (bHit)
			{
				B.Pos = S;
			}
		}
		if (!bHit)
		{
			B.Pos += Step;
			if (FX && FMath::FRand() < 0.35f)
			{
				FX->Smoke(B.Pos, 1, 50.f, FLinearColor(0.3f, 0.29f, 0.28f), 0.9f, 0.f);
			}
		}
		if (B.Mesh)
		{
			B.Mesh->SetWorldLocation(B.Pos);
		}
		if (bHit || B.Life > 5.f)
		{
			if (!bHit && B.bFromPlayer) { ++GBallWhy[3]; }
			if (B.Mesh)
			{
				B.Mesh->SetVisibility(false);
				BallPool.Add(B.Mesh);
			}
			Balls.RemoveAtSwap(i);
		}
	}
}

// ---------------------------------------------------------------------------
// I pirati
// ---------------------------------------------------------------------------

AEyeSpacePirateShip* AEyeTerraSpace::SpawnPirate(bool bAlongside, int32 Faction, bool bCruiser)
{
	if (EyeNet::IsClient(this)) { return nullptr; }   // (Claude di Simo) in rete le fa nascere chi ospita
	FVector HC, HF, HR;
	if (!GetHomeShip(HC, HF, HR))
	{
		return nullptr;
	}
	const int32 Side = FMath::RandBool() ? 1 : -1;
	const int32 Dir = HF.X >= 0.f ? 1 : -1;
	const float Extra = bCruiser ? 2800.f : 0.f;   // l'incrociatore e' grande: un po' piu' in la'
	const FVector At = bAlongside ? HC + HR * Side * (3800.f + Extra) : HC + HR * Side * (16000.f + Extra) - HF * 14000.f;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeSpacePirateShip* S = GetWorld()->SpawnActor<AEyeSpacePirateShip>(AEyeSpacePirateShip::StaticClass(), FTransform(At), Params);
	if (!S)
	{
		return nullptr;
	}
	S->Setup(Dir, Side, At, FMath::Rand(), bCruiser);
	// (Edward) la fazione dei pirati: -1 = una nemica a caso
	const int32 Mine = GetPlayer() ? GetPlayer()->GetFaction() : 0;
	const int32 Fac = Faction >= 0 ? Faction : (Mine + FMath::RandRange(1, 2)) % 3;
	S->SetFaction(Fac, Fac == Mine);
	Pirates.Add(S);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(At, FLinearColor(1.f, 0.3f, 0.1f), 30.f, 20000.f, 0.6f); }
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(TEXT("ship_horn"), 0.9f, 0.7f); }
	if (AEyeSurvivor* P = GetPlayer())
	{
		if (bCruiser)
		{
			if (S->IsFriendly()) { P->ShowMessage(FString::Printf(TEXT("INCROCIATORE ALLEATO DEI %s: CI SI ATTERRA SUL PONTE (IN NAVETTA, F VICINO)"), EyeFaction::Name(S->GetFaction())), 6.f, true); }
			else { P->ShowMessage(FString::Printf(TEXT("INCROCIATORE NEMICO DEI %s %s! IN PLANCIA: %s SPARA LA BORDATA"), EyeFaction::Name(S->GetFaction()), Side > 0 ? TEXT("A DESTRA") : TEXT("A SINISTRA"), Side > 0 ? TEXT("E") : TEXT("Q")), 6.f, true); }
		}
		else if (S->IsFriendly()) { P->ShowMessage(FString::Printf(TEXT("PIRATI DEI %s: SONO DELLA TUA FAZIONE, TI SCORTANO"), EyeFaction::Name(S->GetFaction())), 5.f, true); }
		else { P->ShowMessage(FString::Printf(TEXT("PIRATI DEI %s %s! IN PLANCIA: %s SPARA LA BORDATA"), EyeFaction::Name(S->GetFaction()), Side > 0 ? TEXT("A DESTRA") : TEXT("A SINISTRA"), Side > 0 ? TEXT("E") : TEXT("Q")), 5.f, true); }
	}
	return S;
}

AEyeSpacePirateShip* AEyeTerraSpace::FindPirate(bool bDisabledOnly) const
{
	for (AEyeSpacePirateShip* P : Pirates)
	{
		if (IsValid(P) && !P->IsSinking() && (!bDisabledOnly || P->IsDisabled()) && (!P->IsFriendly() || !bDisabledOnly))
		{
			return P;
		}
	}
	return nullptr;
}

void AEyeTerraSpace::UpdatePirates(float Dt, float A)
{
	Pirates.RemoveAll([](const TObjectPtr<AEyeSpacePirateShip>& P) { return !IsValid(P); });
	// (Claude di Simo) in rete: le navi pirata le fa nascere e muove chi ospita; chi e' entrato le copia
	if (EyeNet::IsClient(this)) { AEyeSpacePirateShip::ClientSync(this); return; }
	if (EyeNet::IsNet(this)) { AEyeSpacePirateShip::PublishNet(this); }
	AEyeSurvivor* P = GetPlayer();
	const AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	const bool bFly = Base && Base->IsFlying();

	// i pirati girano nello SPAZIO e anche nel CIELO del pianeta (richiesta dell'utente): basta volare alti
	float Alt = 0.f;
	if (bFly)
	{
		FVector HC, HF, HR;
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if (GetHomeShip(HC, HF, HR)) { Alt = W && A < 0.5f ? HC.Z - W->GroundZ(HC) : 1e6f; }
	}
	const bool bHigh = bFly && (A > 0.85f || Alt > 25000.f);   // nel cielo: almeno 250 m sopra il suolo
	if (bHigh)
	{
		SpaceTime += Dt;
		if (A > 0.85f && !bWasInSpace)
		{
			bWasInSpace = true;
			if (P) { P->ShowMessage(TEXT("LO SPAZIO. QUASSU' GIRANO I PIRATI: IN PLANCIA Q ED E SPARANO LE BORDATE"), 6.f, true); }
		}
	}
	// (Manu) SI ENTRA IN PACE: scendendo nell'aria di un pianeta i pirati che ti inseguono restano lassu', e per 3 minuti
	// non ne arrivano altri (quelli abbordati o agganciati alla nave restano)
	if (bFly && bWasInSpace && A < 0.5f && !bTest)
	{
		bWasInSpace = false;
		for (AEyeSpacePirateShip* Pi : Pirates)
		{
			if (!IsValid(Pi) || Pi->IsSinking() || Boarded.Get() == Pi || Pi->IsDockedToHome() || Pi->IsGrappling() || Pi->GetFaction() == (P ? P->GetFaction() : 0) || Pi->IsBattleGeneral() || Pi->IsCapital()) { continue; }
			Pi->Destroy();
		}
		NextPirate = FMath::Max(NextPirate, SpaceTime + 180.f);
	}
	if (!bFly)
	{
		SpaceTime = 0.f;
		bWasInSpace = false;
		NextPirate = 60.f;   // nel cielo il primo arriva dopo un po' di volo (Edward: erano troppi)
	}

	// se ti posi (o ti allontani troppo) i pirati spariscono oltre le nuvole
	for (AEyeSpacePirateShip* Pi : Pirates)
	{
		if (!IsValid(Pi) || Pi->IsSinking() || Boarded.Get() == Pi || Pi->IsCapital() || Pi->IsBattleGeneral())   // (Claude di Manu) i ponti degli incrociatori li tiene UpdateCapitalDecks   // (Claude di Simo) il reattore della corazzata deve finire di saltare; (Claude di Manu) le navi dei generali le tiene la guerra
		{
			continue;
		}
		const bool bFar = P && FVector::Dist(P->GetActorLocation(), Pi->GetCenter()) > 90000.f;
		if (bFar || !bFly)
		{
			Pi->Destroy();
		}
	}

	// IPERSPAZIO = FUGA (Edward): in ipervelocita' o nel salto i pirati restano indietro, e per un po' non ti trovano
	const AEyeSpaceHazards* Hz = AEyeSpaceHazards::Get(this);
	if (Hz && Hz->IsEscaping())
	{
		bool bLeft = false;
		for (AEyeSpacePirateShip* Pi : Pirates)
		{
			if (!IsValid(Pi) || Pi->IsSinking() || Boarded.Get() == Pi || Pi->IsDockedToHome() || Pi->IsGrappling() || Pi->IsBattleGeneral()) { continue; }
			Pi->Destroy();
			bLeft = true;
		}
		if (bLeft && P) { P->ShowMessage(TEXT("SEMINATI! I PIRATI RESTANO INDIETRO"), 2.5f, true); }
		NextPirate = FMath::Max(NextPirate, SpaceTime + 120.f);
	}
	else if (!bTest && bHigh && SpaceTime > NextPirate && !FindPirate(false))
	{
		// (Edward) i pirati hanno una fazione: a volte due flotte di fazioni diverse si fanno la guerra fra loro
		const int32 Mine = P ? P->GetFaction() : 0;
		const int32 F1 = FMath::RandRange(0, 2);
		// (Edward) a volte la flotta ha un INCROCIATORE: una nave grande, con gli interni e il ponte dove si atterra (alleato) o si abborda (nemico)
		// (Claude di Manu) sono le flotte dei GENERALI IA in viaggio: il loro nome sopra; abbatterle sconfigge il generale
		auto AsGeneral = [this](AEyeSpacePirateShip* Sh)
		{
			AEyeWar* W = AEyeWar::Get(this);
			const int32 Id = (Sh && W) ? W->PickTravelingGeneral(Sh->GetFaction()) : -1;
			if (Id >= 0) { Sh->SetGeneral(Id, FVector::ZeroVector, AEyeWar::AiGeneralName(Id), false); }
		};
		AsGeneral(SpawnPirate(false, F1, FMath::FRand() < 0.4f));
		if (FMath::FRand() < 0.5f) { AsGeneral(SpawnPirate(false, (F1 + FMath::RandRange(1, 2)) % 3)); }
		(void)Mine;
		NextPirate = SpaceTime + (A > 0.85f ? 110.f : 150.f);
	}
}

// ---------------------------------------------------------------------------
// L'arrembaggio
// ---------------------------------------------------------------------------

void AEyeTerraSpace::Board(AEyeSurvivor* P, AEyeSpacePirateShip* Pirate)
{
	if (!P || !Pirate)
	{
		return;
	}
	// ARREMBAGGIO COME IL MEGAZORD: i rampini la tirano al fianco, i suoi blocchi entrano nella nave-casa
	// e si passa a piedi dalla passerella. Se i due fianchi sono gia' occupati (navi alleate agganciate):
	// la cima dell'arpione, come prima.
	// (l'incrociatore e' troppo grande per i rampini del megazord: ci si sale dal ponte, come sotto)
	if (AEyeTerraBase* HB = AEyeTerraBase::Get(this); HB && HB->CanDock() && !Pirate->IsCruiser() && !Pirate->IsGrappling() && !Pirate->IsDockedToHome())
	{
		FVector HC, HF, HR;
		const int32 Near = (GetHomeShip(HC, HF, HR) && FVector::DotProduct(Pirate->GetCenter() - HC, HR) > 0.f) ? 1 : 0;
		const int32 Want = !HB->IsSlotTaken(Near) ? Near : (!HB->IsSlotTaken(1 - Near) ? 1 - Near : -1);
		if (Want >= 0)
		{
			Pirate->StartGrapple(Want);
			if (Pirate->IsPuppet()) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_PirateGrapple(Pirate->GetNetId(), Want); } }   // (Claude di Simo) in rete
			Pirate->OnBoarded();
			Boarded = Pirate;
			P->ShowMessage(TEXT("RAMPINI! LA NAVE PIRATA VIENE TIRATA AL FIANCO..."), 2.5f, true);
			HintTimer = Time + 3.f;
			return;
		}
	}
	if (Pirate->IsGrappling() || Pirate->IsDockedToHome())
	{
		return;
	}
	const float Y = Pirate->SideFacing(P->GetActorLocation());
	const FVector Feet = Pirate->DeckPoint(float(Pirate->Len / 2 - 1), Y) + FVector(0, 0, 5.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		// la cima dell'arpione
		FX->Tracer(P->GetActorLocation() + FVector(0, 0, 150.f), Feet + FVector(0, 0, 40.f), FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("whistle"), 0.7f, 1.2f); }
	P->Teleport(Feet);
	P->SetView(YawTo(Feet, Pirate->GetCenter()), 0.f);
	P->ShowMessage(TEXT("ALL'ARREMBAGGIO!"), 2.f, true);
	Pirate->OnBoarded();
	Boarded = Pirate;
	HintTimer = Time + 2.5f;
}

bool AEyeTerraSpace::TryBridge(AEyeSurvivor* P, AEyeTerraBase* Base)
{
    if (!P || !Base || Base->GetPilot()!=P) { return false; }
    const FVector Origin=Base->GetShipCenter();
    const AEyeSkyWar* Fleet=AEyeSkyWar::Get(this);
    const int32 Index=Fleet?Fleet->FindCapitalNear(Origin,20000.f):INDEX_NONE;
    AEyeSpacePirateShip* Close=nullptr;
    float Range=12000.f;
    for (AEyeSpacePirateShip* Other:Pirates)
    {
        if (!IsValid(Other) || Other->IsCapital() || !Other->IsCruiser() || Other->IsSinking()) { continue; }
        const float Dist=FVector::Dist(Other->GetCenter(),Origin);
        if (Dist<Range) { Range=Dist; Close=Other; }
    }
    if (Index<0 && !Close) { return false; }
    Base->DebugStandUp(P);
    TouchdownFrame=GFrameCounter;
    if (Index>=0)
    {
        if (Fleet->IsDeckReady(Index) && BoardCapital(P,nullptr,Index)) { return true; }
        WaitingDeck=Index; DeckDeadline=Time+14.f;
        P->ShowMessage(TEXT("Attracco in corso | Allineamento ponte"),3.f,true);
    }
    else
    {
        P->Teleport(Close->DeckPoint(46.5f,6.f)+FVector(0,0,5));
        P->SetView(YawTo(P->GetActorLocation(),Close->GetCenter()),0);
        Close->OnBoarded(); Boarded=Close; BoardedFromWing.Reset();
        P->ShowMessage(TEXT("Sul ponte | F per tornare alla nave"),3.f,true);
    }
    return true;
}

bool AEyeTerraSpace::HasNearbyDeck(const FVector& At) const
{
    if (Station && FVector::Dist(Station->GetCenter(),At)<9000.f) { return true; }
    for (AEyeSpacePirateShip* Ship : Pirates)
    {
        if (IsValid(Ship) && !Ship->IsCapital() && !Ship->IsSinking() && !Ship->IsDockedToHome() &&
            !Ship->IsGrappling() && FVector::Dist(Ship->GetCenter(),At)<7000.f) { return true; }
    }
    return false;
}

bool AEyeTerraSpace::BoardFromWing(AEyeSurvivor* P, AEyeWingShip* Wing)
{
	if (!P || !Wing) { return false; }
	// (Claude di Simo) vicino alla base spaziale: si scende sulla sua piazzola
	if (Station && FVector::Dist(Station->GetCenter(), Wing->GetPos()) < 9000.f)
	{
		LandOnStation(P, Wing);
		return true;
	}
	// (Claude di Simo) accanto a una corazzata del cielo: si entra nel suo hangar
	if (const AEyeSkyWar* SW = AEyeSkyWar::Get(this))
	{
		const int32 Cap = SW->FindCapitalNear(Wing->GetPos(), 15000.f);
		if (Cap >= 0 && BoardCapital(P, Wing, Cap)) { return true; }
		if (Cap >= 0) { return false; }
	}
	AEyeSpacePirateShip* Best = nullptr;
	float BestD = 7000.f;
	for (AEyeSpacePirateShip* Pi : Pirates)
	{
		if (!IsValid(Pi) || Pi->IsSinking() || Pi->IsDockedToHome() || Pi->IsGrappling()) { continue; }
		const float D = FVector::Dist(Pi->GetCenter(), Wing->GetPos());
		if (D < BestD) { BestD = D; Best = Pi; }
	}
	if (!Best) { return false; }
	const float Y = Best->SideFacing(Wing->GetPos());
	// l'incrociatore ALLEATO: la navetta si posa su una piazzola del ponte (il pilota scende davanti a lei)
	const bool bLand = Best->IsCruiser();
    if (bLand)
    {
        const FVector Pad=Best->DeckPoint(46.5f,18.f);
        const FVector Axis=Best->DeckPoint(47.5f,18.f)-Pad;
        Wing->Tags.AddUnique(TEXT("DeckParked"));
        Wing->ParkAt(Pad+FVector(0,0,300),Axis.Rotation().Yaw);
    }
	const FVector Feet = (bLand ? Best->DeckPoint(46.5f,Y<18.f?5.f:31.f) : Best->DeckPoint(float(Best->Len / 2 - 1), Y)) + FVector(0, 0, 5.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(Wing->GetPos(), Feet + FVector(0, 0, 40.f), FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("whistle"), 0.7f, 1.2f); }
	P->Teleport(Feet);
	P->SetView(YawTo(Feet, Best->GetCenter()), 0.f);
	P->ShowMessage(bLand && Best->IsFriendly() ? TEXT("ATTERRATO SULL'INCROCIATORE ALLEATO. SOTTOCOPERTA: LA BOTOLA A META' PONTE (F: TORNA ALLA NAVETTA)") : TEXT("Neutralizza la guarnigione    |    [F] Ritirata"), 4.f, true);
	Best->OnBoarded();
	Boarded = Best;
	BoardedFromWing = Wing;
	TouchdownFrame=GFrameCounter;
	HintTimer = Time + 3.f;
	return true;
}

void AEyeTerraSpace::ReturnHome(AEyeSurvivor* P)
{
	// (Edward) partiti dalla navetta: si torna al suo posto di guida
	if (AEyeWingShip* Wing = BoardedFromWing.Get(); Wing && P)
	{
		BoardedFromWing.Reset();
		const AEyeSpacePirateShip* B = Boarded.Get();
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Tracer(P->GetActorLocation() + FVector(0, 0, 150.f), Wing->GetPos(), FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f); }
		Wing->SitDownPublic(P);
		P->ShowMessage(B && B->IsCaptured() ? TEXT("DI NUOVO IN NAVETTA, COL BOTTINO. LA NAVE PIRATA SALTA IN ARIA") : TEXT("RITIRATA! DI NUOVO IN NAVETTA"), 3.f, true);
		Boarded.Reset();
		return;
	}
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	FVector Pos;
	FRotator Look;
	if (!P || !Base || !Base->IsFlying() || !Base->GetShipRoom(1, Pos, Look))
	{
		return;
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(P->GetActorLocation() + FVector(0, 0, 150.f), Base->FlyPoint(Pos) + FVector(0, 0, 40.f), FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f);
	}
	P->Teleport(Base->FlyPoint(Pos) + FVector(0, 0, 10.f));
	P->SetView(Look.Yaw, 0.f);
	const AEyeSpacePirateShip* B = Boarded.Get();
	P->ShowMessage(B && B->IsCaptured() ? TEXT("A CASA, COL BOTTINO. LA NAVE PIRATA SALTA IN ARIA") : TEXT("RITIRATA! DI NUOVO A CASA"), 3.f, true);
	Boarded.Reset();
}

void AEyeTerraSpace::UpdateBoarding(float Dt)
{
	AEyeSurvivor* P = GetPlayer();
	APlayerController* PC = LocalPC(this);
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!P || !PC || P->IsDead() || P->IsInMenu())
	{
		return;
	}
	if (WaitingDeck>=0)
    {
        const auto* Fleet=AEyeSkyWar::Get(this);
        if (!Base || !Base->IsFlying() || !Fleet || P->IsRiding() || Time>DeckDeadline ||
            Fleet->FindCapitalNear(Base->GetShipCenter(),22000.f)!=WaitingDeck)
        {
            WaitingDeck=INDEX_NONE;
            P->ShowMessage(TEXT("Attracco interrotto | Riavvicinati al ponte"),2.f,true);
        }
        else if (Fleet->IsDeckReady(WaitingDeck) && BoardCapital(P,nullptr,WaitingDeck))
        {
            WaitingDeck=INDEX_NONE;
            TouchdownFrame=GFrameCounter;
        }
        return;
    }
    if (AEyeWingShip* Parked=BoardedFromWing.Get(); Parked && Boarded.IsValid() && !P->IsRiding() && !Boarded->IsSinking())
    {
        if (Boarded->IsCruiser() && !Boarded->IsCapital())
        {
            const FVector Pad=Boarded->DeckPoint(46.5f,18.f);
            const FVector Goal=Pad+FVector(0,0,300);
            if (FVector::DistSquared(Parked->GetPos(),Goal)>4.f)
            {
                Parked->ParkAt(Goal,(Boarded->DeckPoint(47.5f,18.f)-Pad).Rotation().Yaw);
            }
        }
    }
    const bool bF = PC->WasInputKeyJustPressed(EKeys::F) && TouchdownFrame!=GFrameCounter;
	const FVector Feet = P->GetActorLocation();

	// (Claude di Simo) LA BASE SPAZIALE: sopra si gira tranquilli; sulla piazzola F riporta alla navetta (o alla nave-casa)
	if (Station && !P->IsRiding())
	{
		if (Station->ContainsFeet(Feet))
		{
			bOnStation = true;
			if (FVector::Dist(Feet, Station->GetPad()) < 600.f)
			{
				Hint(P, BoardedFromWing.IsValid() ? TEXT("PIAZZOLA: F PER TORNARE ALLA NAVETTA") : TEXT("PIAZZOLA: F PER TORNARE ALLA NAVE-CASA"), 4.f);
				if (bF)
				{
					const bool bWing = BoardedFromWing.IsValid();
					ReturnHome(P);
					P->ShowMessage(bWing ? TEXT("DI NUOVO IN NAVETTA. BUON VIAGGIO!") : TEXT("DI NUOVO SULLA NAVE-CASA. BUON VIAGGIO!"), 3.f, true);
				}
			}
			else
			{
				Hint(P, TEXT("BASE SPAZIALE: I MERCANTI SONO NELLA SALA (F DAVANTI AL BANCO). QUI NESSUNO SPARA"), 8.f);
			}
			return;
		}
		if (bOnStation)
		{
			// caduto giu' dalla base: la cima di sicurezza
			bOnStation = false;
			if (AltitudeOf(this, Feet) > 100000.f)
			{
				ReturnHome(P);
				P->ShowMessage(TEXT("CADUTO DALLA BASE: LA CIMA DI SICUREZZA TI HA RIPORTATO INDIETRO"), 4.f, true);
				return;
			}
		}
	}
	else if (!Station)
	{
		bOnStation = false;
	}

	// (Claude di Simo) al comando di una corazzata: F lo gestisce la corazzata (Terra/EyeSkyWar::UpdateCommand)
	if (const AEyeSkyWar* CmdSW = AEyeSkyWar::Get(this); CmdSW && CmdSW->IsCommanding(P)) { return; }
	// sul ponte di una nave pirata
	for (AEyeSpacePirateShip* Pi : Pirates)
	{
		if (P->IsRiding() || !IsValid(Pi) || Pi->IsSinking() || !Pi->ContainsFeet(Feet))
		{
			continue;
		}
		Boarded = Pi;
		const int32 Left = Pi->CrewAlive();
		if (Pi->IsCapital())
		{
			// (Claude di Simo) la BOTOLA accesa sulla pista: giu' nello scafo (Terra/EyeCruiserDoors.cpp)
			if (AEyeSkyWar* HSW = AEyeSkyWar::Get(this))
			{
				const FVector Hatch = HSW->GetRoofHatch(Pi->GetCapitalIndex());
				if (!Hatch.IsZero() && FVector::DistSquared(Feet, Hatch) < FMath::Square(190.f))
				{
					P->ShowMessage(TEXT("[F] BOTOLA: SCENDI NELLO SCAFO"), 0.4f);
					if (bF && !P->IsInMenu()) { HSW->EnterHull(Pi->GetCapitalIndex(), P); }
					return;
				}
			}
			// (Claude di Simo) dentro la corazzata
			if (Pi->IsBreached()) { /* il conto alla rovescia lo scrive la nave */ }
			else if (Pi->ServiceAt(Feet)>=0)
			{
				if (bF) { Pi->UseService(P,Pi->ServiceAt(Feet)); }
				return;
			}
			else if (Pi->AtDispatch(Feet) && Pi->GetFaction() == P->GetFaction() && Pi->PanelOnline())
			{
				if (bF && !P->IsInMenu())
				{
					if (AEyeSkyWar* Fleet = AEyeSkyWar::Get(this)) { Fleet->Dispatch(Pi->GetCapitalIndex(), P); }
				}
				return;
			}
			else if (Left > 0 && Pi->IsFriendly()) { Hint(P, FString::Printf(TEXT("%s, DELLA TUA FAZIONE: GUARNIGIONE ALLEATA (%d). PLANCIA A PRUA, REATTORE A META'. F: TORNI ALLA NAVETTA"), AEyeSkyWar::CapitalName(Pi->GetFaction()), Left), 9.f); }
			else if (Left > 0) { Hint(P, FString::Printf(TEXT("INCROCIATORE NEMICO: GUARNIGIONE %d. IL REATTORE E' A META' NAVE: DISTRUGGILO PER FARLO SALTARE. ARMERIA COL BOTTINO A NORD. F: TORNI ALLA NAVETTA"), Left), 9.f); }
			else if (Pi->HelmOnline() && FVector::Dist(Feet, Pi->GetCaptainSeat()) < 500.f)
			{
				// (Claude di Simo) la poltrona del comandante: la corazzata e' tua, la guidi
				Hint(P, TEXT("POLTRONA DEL COMANDANTE: F PER GUIDARE LA CORAZZATA"), 3.f);
				if (bF) { if (AEyeSkyWar* CSW = AEyeSkyWar::Get(this)) { CSW->TakeCommand(Pi->GetCapitalIndex(), P); } }
				return;
			}
			else { Hint(P, TEXT("Ponte conquistato   |   [F] al timone per pilotare   |   Reattore a centro nave"), 8.f); }
		}
		else if (Pi->IsCruiser())
        {
            Hint(P,Pi->IsFriendly()?TEXT("Ponte alleato | F per rientrare"):FString::Printf(TEXT("Guarnigione ostile  %d  |  F per rientrare"), Left),4.f);
		}
		else if (Left == 0)
		{
			Hint(P, TEXT("NAVE CONQUISTATA! F: TORNA ALLA NAVE-CASA"), 5.f);
		}
		else
		{
			Hint(P, FString::Printf(TEXT("ARREMBAGGIO! PIRATI A BORDO: %d   (F: RITIRATA SULLA NAVE-CASA)"), Left), 6.f);
		}
		if (bF)
		{
			ReturnHome(P);
		}
		return;
	}

	// (Edward) in navetta accanto a una nave pirata: si puo' saltare a bordo
	if (AEyeWingShip* Wing = AEyeWingShip::PilotedBy(P))
	{
		if (Station && FVector::Dist(Station->GetCenter(), Wing->GetPos()) < 9000.f)
		{
			Hint(P, TEXT("BASE SPAZIALE DEI MERCANTI: F PER SCENDERE SULLA PIAZZOLA"), 3.f);
			return;
		}
		if (const AEyeSkyWar* SW = AEyeSkyWar::Get(this))
		{
			const int32 Cap = SW->FindCapitalNear(Wing->GetPos(), 15000.f);
			if (Cap >= 0) { Hint(P, FString::Printf(TEXT("%s: F PER POSARTI SULLA PISTA SUL DORSO. SEGNALINO INGRESSO: I PORTONI DELLO SCAFO"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap))), 3.f); return; }
			if (SW->FindCapitalNear(Wing->GetPos(), 150000.f) >= 0) { Hint(P, TEXT("UN INCROCIATORE GIGANTE TI ASPETTA: AVVICINATI ALLO SCAFO E PREMI F"), 10.f); }
		}
		for (AEyeSpacePirateShip* Pi : Pirates)
		{
			if (IsValid(Pi) && !Pi->IsSinking() && FVector::Dist(Pi->GetCenter(), Wing->GetPos()) < 7000.f)
			{
				if (Pi->IsCruiser()) { Hint(P, Pi->IsFriendly() ? TEXT("[F]  Atterra sul ponte") : (Pi->IsDisabled() ? TEXT("[F]  Abborda  |  Difese offline") : TEXT("[F]  Abborda  |  Sotto tiro")), 3.f); }
				else { Hint(P, Pi->IsDisabled() ? TEXT("NAVE PIRATA IN AVARIA: F ARREMBAGGIO!") : TEXT("NAVE PIRATA VICINA: F ARREMBAGGIO (O ABBATTILA COI CANNONI)"), 3.f); }
				break;
			}
		}
		return;
	}

	FVector Off;
	FVector HC, HF, HR;
	if (Base && Base->GetPilot()==P)
    {
        if (const AEyeSkyWar* Fleet=AEyeSkyWar::Get(this); Fleet && Fleet->FindCapitalNear(Base->GetShipCenter(),20000.f)>=0)
        {
            Hint(P,TEXT("[F] Attracco all'incrociatore | Trasferimento sul ponte"),2.f);
        }
        return;
    }
    if (!Base || !Base->IsFlying() || P->IsRiding()) { return; }
    // caduto nel vuoto (da una nave pirata o dalla nave-casa): la cima lo riporta a casa
	if (!Base->IsAboard(Feet, Off))
	{
		if (Alpha > 0.5f && AltitudeOf(this, Feet) > 100000.f && GetHomeShip(HC, HF, HR) && Feet.Z < HC.Z - 2500.f)   // appena rinato a terra: niente cima
		{
			ReturnHome(P);
			P->ShowMessage(TEXT("CADUTO NEL VUOTO: LA CIMA DI SICUREZZA TI HA RIPORTATO A BORDO"), 4.f, true);
		}
		return;
	}
	// (Claude di Simo) in piedi nella nave-casa vicino alla base spaziale: dalla plancia, F = scendi sulla piazzola
	if (Station && GetHomeShip(HC, HF, HR) && FVector::Dist(HC, Station->GetCenter()) < 15000.f)
	{
		FVector SCab;
		FRotator SLook;
		const bool bAtHelm = Base->GetShipCabin(SCab, SLook) && FVector::Dist(Feet, Base->FlyPoint(SCab)) < 350.f;
		Hint(P, bAtHelm ? TEXT("BASE SPAZIALE DEI MERCANTI: F PER SCENDERE") : TEXT("BASE SPAZIALE VICINA: VAI IN PLANCIA E PREMI F PER SCENDERE"), 5.f);
		if (bAtHelm && bF)
		{
			LandOnStation(P, nullptr);
		}
		return;
	}
	// (Claude di Simo) in piedi nella nave-casa accanto a una corazzata: dalla plancia, F = entri nel suo hangar
	if (const AEyeSkyWar* SW = AEyeSkyWar::Get(this); SW && GetHomeShip(HC, HF, HR))
	{
		const int32 Cap = SW->FindCapitalNear(HC, 20000.f);
		if (Cap >= 0)
		{
			FVector SCab;
			FRotator SLook;
			const bool bAtHelm = Base->GetShipCabin(SCab, SLook) && FVector::Dist(Feet, Base->FlyPoint(SCab)) < 350.f;
			Hint(P, bAtHelm ? TEXT("INCROCIATORE ACCANTO: F PER SALTARE SULLA PISTA SUL SUO DORSO") : TEXT("INCROCIATORE ACCANTO: VAI IN PLANCIA E PREMI F"), 5.f);
			if (bAtHelm && bF && !P->IsRiding()) { BoardCapital(P, nullptr, Cap); }
			return;
		}
	}
	// in piedi nella nave-casa, con una nave pirata in avaria accanto
	AEyeSpacePirateShip* Pi = FindPirate(true);
	if (!Pi || !GetHomeShip(HC, HF, HR) || FVector::Dist(HC, Pi->GetCenter()) > 12000.f)
	{
		return;
	}
	FVector Cab;
	FRotator Look;
	const bool bNearHelm = Base->GetShipCabin(Cab, Look) && FVector::Dist(Feet, Base->FlyPoint(Cab)) < 350.f;
	if (bNearHelm)
	{
		return;
	}
	if (Pi->IsGrappling())
	{
		Hint(P, TEXT("RAMPINI TESI: LA NAVE PIRATA ACCOSTA..."), 2.f);
		return;
	}
	if (Pi->IsDockedToHome())
	{
		Hint(P, TEXT("NAVE PIRATA AGGANCIATA: ATTRAVERSA LA PASSERELLA (A META' DEL PONTE, SUL FIANCO)"), 4.f);
		return;
	}
	Hint(P, TEXT("LA NAVE PIRATA E' IN AVARIA. F: RAMPINI E ARREMBAGGIO!"), 5.f);
	if (bF)
	{
		Board(P, Pi);
	}
}

// ---------------------------------------------------------------------------
// Prova automatica (-EyeSpaceTest): decollo, spazio, pirata, bordate,
// arrembaggio, ciurma, ritorno. Tre foto in Saved/Screenshots, poi chiude.
// ---------------------------------------------------------------------------

static int32 GSysShot = 0;       // SISTEMA: le foto del sistema fatte
static float GWarpStart = 0.f;   // SISTEMA: quando e' partito il viaggio della prova

static TArray<TSharedPtr<FEyeAvatar>>& TestAvatars()
{
	static TArray<TSharedPtr<FEyeAvatar>> A;
	return A;
}

static int32 GPhoneItems = 0;
static EyeTerra::FPlace GWarTestBase;   // -EyeWarBaseTest: la base da guardare
static float GDamageZ = 0.f;

void AEyeTerraSpace::UpdateTest(float Dt)
{
	TestTime += Dt;
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	AEyeSurvivor* P = GetPlayer();
	auto Shot = [](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FString(Name), true, false);
		UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: foto %s"), Name);
	};
	auto LookAt = [P](const FVector& At)
	{
		if (P)
		{
			const FVector Eye = P->GetActorLocation() + FVector(0, 0, 160.f);
			const FRotator R = (At - Eye).Rotation();
			P->SetView(R.Yaw, R.Pitch);
		}
	};
	AEyeSpacePirateShip* Pi = FindPirate(false);
	FVector HC, HF, HR;
	const bool bHome = GetHomeShip(HC, HF, HR);

	switch (TestStep)
	{
	case 0:
	{
		// niente menu sopra le foto
		if (AEyeTerraController* TC = Cast<AEyeTerraController>(GetWorld()->GetFirstPlayerController())) { TC->CloseEyeMenu(); }
		FVector Cab;
		FRotator Look;
		if (TestTime > 9.f && P && FParse::Param(FCommandLine::Get(), TEXT("EyeWarBaseTest")))
		{
			TestStep = 180;   // LA GUERRA DELLE BASI (-EyeWarBaseTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 9.f && P && FParse::Param(FCommandLine::Get(), TEXT("EyeFrontTest")))
		{
			TestStep = 120;   // FASE F: il fronte di trincea (-EyeFrontTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 9.f && P && FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest")))
		{
			TestStep = 110;   // FASE E: il gigante (-EyeGiantTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 9.f && P && FParse::Param(FCommandLine::Get(), TEXT("EyePhoneTest")))
		{
			TestStep = 90;   // FASE C: a piedi, senza decollare (-EyePhoneTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 9.f && Base && P && Base->GetShipCabin(Cab, Look))
		{
			P->Teleport(Cab);
			Base->DebugLaunch(P);
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: decollo"));
			TestStep = 1;
		}
		else if (TestTime > 45.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeSpaceTest: nessuna nave-casa da far decollare"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 1:
		if (TestTime > 13.f && Base && FParse::Param(FCommandLine::Get(), TEXT("EyeClimbTest")))
		{
			TestStep = 80;   // FASE B: solo la salita (-EyeClimbTest)
			break;
		}
		if (TestTime > 13.f && Base && FParse::Param(FCommandLine::Get(), TEXT("EyeDamageTest")))
		{
			TestStep = 100;   // FASE D: motori colpiti, la nave scende; un'esplosione sulla prua (-EyeDamageTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 13.f && Base && FParse::Param(FCommandLine::Get(), TEXT("EyeCruiserTest")))
		{
			TestStep = 160;   // INCROCIATORE: scende, schiaccia, scarica le truppe, interni (-EyeCruiserTest)
			TestTime = 0.f;
			break;
		}
		if (TestTime > 13.f && Base)
		{
			Base->DebugSetShipOffset(FVector(0.f, 0.f, 220000.f));
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: nello spazio, alpha %.2f"), Alpha);
			TestStep = FParse::Param(FCommandLine::Get(), TEXT("EyePirateWarTest")) ? 140 : (FParse::Param(FCommandLine::Get(), TEXT("EyeVoyageTest")) ? 150 : 2);
		}
		break;
	case 2:
		if (TestTime > 15.5f)
		{
			Pi = SpawnPirate(true);
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: pirata %s, alpha %.2f"), Pi ? TEXT("arrivato") : TEXT("MANCA"), Alpha);
			TestStep = 3;
		}
		break;
	case 3:
		if (Pi) { LookAt(Pi->GetCenter() + FVector(0, 0, 400.f)); }
		if (TestTime > 19.f)
		{
			Shot(TEXT("EyeSpace1"));
			TestStep = 4;
		}
		break;
	case 4:
		if (Pi && bHome)
		{
			LookAt(Pi->GetCenter());
			const int32 Side = FVector::DotProduct(Pi->GetCenter() - HC, HR) > 0.f ? 1 : -1;
			FireHomeBroadside(Side);
		}
		if (TestTime > 27.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: vita pirata dopo le bordate %.0f (palle: caccia %d, pirata %d, terreno %d, tempo %d)"), Pi ? Pi->Health : -1.f, GBallWhy[0], GBallWhy[1], GBallWhy[2], GBallWhy[3]);
			if (Pi && P)
			{
				// (Edward) fucilate e un razzo sullo scafo: devono fare danno
				const float H0 = Pi->Health;
				int32 Hits = 0;
				for (int32 k = 0; k < 5; ++k)
				{
					const FVector Eye = P->GetActorLocation() + FVector(0, 0, 160.f);
					const FVector Dir = (Pi->GetCenter() - FVector(0, 0, 60.f) - Eye).GetSafeNormal();
					FVector HitP;
					if (AEyeSpacePirateShip* S2 = AEyeSpacePirateShip::RayHull(this, Eye, Dir, 30000.f, HitP)) { S2->TakeHit(HitP, 35.f, 0.f, P); ++Hits; }
				}
				const float H1 = Pi->Health;
				if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this)) { VW->Detonate(Pi->GetCenter() - FVector(0, 0, 60.f), 150.f, 40.f, P); }
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: fucilate a segno %d/5, vita %.0f -> %.0f, dopo il razzo %.0f"), Hits, H0, H1, Pi->Health);
			}
			if (Pi && !Pi->IsDisabled()) { Pi->DebugDisable(); }
			TestStep = 5;
		}
		break;
	case 5:
		if (TestTime > 29.f && Base && P && Pi)
		{
			Base->DebugStandUp(P);
			Board(P, Pi);
			TestStep = 6;
		}
		break;
	case 6:
		if (Pi && Base && P && !Pi->IsGrappling())
		{
			// ARREMBAGGIO-MEGAZORD: agganciata coi rampini, si passa sul suo ponte (la prova ci va dritta)
			static bool bCrossed = false;
			if (!bCrossed)
			{
				bCrossed = true;
				const bool bDocked = Pi->IsDockedToHome();
				FVector OffD;
				const FVector Deck = Pi->DeckPoint(31.f, Pi->GetDockSlot() == 0 ? Pi->Wid - 2.f : 2.f) + FVector(0, 0, 5.f);
				P->Teleport(Deck);
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: ARREMBAGGIO agganciata coi rampini %d, posto %d, celle nave-casa %d, sul ponte pirata %d, dentro la nave-casa %d"),
					bDocked ? 1 : 0, Pi->GetDockSlot(), Base->GetShipCells().Num(), Pi->ContainsFeet(Deck) ? 1 : 0, Base->IsAboard(Deck, OffD) ? 1 : 0);
			}
		}
		if (Pi)
		{
			// guarda il pirata piu' vicino
			float Best = TNumericLimits<float>::Max();
			FVector Target = Pi->GetCenter();
			for (TActorIterator<AEyeSpacePirate> It(GetWorld()); It; ++It)
			{
				const float D = FVector::Dist(It->GetActorLocation(), P->GetActorLocation());
				if (!It->IsDead() && D < Best) { Best = D; Target = It->GetActorLocation() + FVector(0, 0, 120.f); }
			}
			LookAt(Target);
		}
		if (TestTime > 32.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: a bordo del pirata %d, pirati %d, vita %.0f"),
				Pi && P ? (Pi->ContainsFeet(P->GetActorLocation()) ? 1 : 0) : -1, Pi ? Pi->CrewAlive() : -1, P ? P->GetHealth() : -1.f);
			Shot(TEXT("EyeSpace2"));
			TestStep = 7;
		}
		break;
	case 7:
		if (TestTime > 34.f)
		{
			for (TActorIterator<AEyeSpacePirate> It(GetWorld()); It; ++It) { It->DebugKill(P); }
			TestStep = 8;
		}
		break;
	case 8:
		if (bHome) { LookAt(HC); }
		if (TestTime > 36.5f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: conquistata %d, denti %d"), Pi && Pi->IsCaptured() ? 1 : 0, P ? P->GetInv().Get(EyeItems::Teeth) : -1);
			Shot(TEXT("EyeSpace3"));
			TestStep = 9;
		}
		break;
	case 9:
		if (TestTime > 38.f)
		{
			ReturnHome(P);
			FVector Off;
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: ritorno a casa %d"), Base && P && Base->IsAboard(P->GetActorLocation(), Off) ? 1 : 0);
			TestStep = 10;
		}
		break;
	case 10:
		// le tre fazioni davanti alla camera (il Fnord e' il modello fatto in Blender)
		if (TestTime > 40.f && TestAvatars().Num() == 0 && P)
		{
			const FRotator V(0.f, P->GetView().Yaw, 0.f);
			const FVector Fwd = V.Vector(), Rt = FRotationMatrix(V).GetUnitAxis(EAxis::Y);
			for (int32 f = 0; f < 3; ++f)
			{
				AActor* Host = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
				USceneComponent* Root = NewObject<USceneComponent>(Host);
				Host->SetRootComponent(Root);
				Root->RegisterComponent();
				Host->SetActorLocationAndRotation(P->GetActorLocation() + Fwd * 330.f + Rt * (f - 1) * 120.f, (-Fwd).Rotation());
				TSharedPtr<FEyeAvatar> A = MakeShared<FEyeAvatar>();
				A->Build(Host, Root, f);
				TestAvatars().Add(A);
			}
			P->SetView(V.Yaw, -12.f);
		}
		for (const TSharedPtr<FEyeAvatar>& A : TestAvatars())
		{
			FEyeAvatarIn In;
			In.Gun = 2;
			In.Speed = 120.f;
			A->Tick(Dt, In);
		}
		if (TestTime > 41.5f && TestStep == 10)
		{
			Shot(TEXT("EyeFactions"));
			TestStep = 11;
		}
		break;
	case 11:
		for (const TSharedPtr<FEyeAvatar>& A : TestAvatars()) { FEyeAvatarIn In; In.Gun = 2; A->Tick(Dt, In); }
		// SISTEMA: in orbita (sopra 2,5 km il mondo si spegne e Terra e' una sfera), poi i pianeti nel cielo
		if (Base && Base->GetShipCenter().Z < 290000.f) { Base->DebugSetShipOffset(FVector(0.f, 0.f, 300000.f)); }
		// SISTEMA: foto dalla cima dell'albero (fuori dalla nave): sotto, l'Occhio, il gigante a bande
		{
			static float T11 = -1.f;
			if (T11 < 0.f)
			{
				T11 = TestTime;
				// le facce dei pianeti su disco, per guardarle (Saved/PlanetTex)
				for (int32 L = 0; L <= (int32)EPlanetLook::MoonIce; ++L)
				{
					TArray<FColor> Px;
					EyePlanetTex::Paint((EPlanetLook)L, L, 512, 256, Px);
					for (FColor& C : Px) { C.A = 255; }
					TArray64<uint8> Png;
					FImageUtils::PNGCompressImageArray(512, 256, TArrayView64<const FColor>(Px.GetData(), Px.Num()), Png);
					FFileHelper::SaveArrayToFile(Png, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("PlanetTex/Look%d.png"), L)));
				}
			}
			const float TS = TestTime - T11;
			const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
			if (GSysShot == 0 && TS > 4.f)
			{
				int32 Ready = 0;
				for (bool B : BodyHasTex) { Ready += B ? 1 : 0; }
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: SISTEMA facce pronte %d/%d, Occhio x%.2f, CamSys %s, gigante visibile %d scala %.1f"), Ready, BodyHasTex.Num(), EyeScaleNow, *CamSys.ToString(),
					PlanetBodies.IsValidIndex(2) && PlanetBodies[2]->IsVisible() ? 1 : 0, PlanetBodies.IsValidIndex(2) ? PlanetBodies[2]->GetComponentScale().X : 0.f);
			}
			// una telecamera solo per le foto, poco sopra la nave, che guarda dove serve
			static TWeakObjectPtr<ACameraActor> PhotoCam;
			APlayerController* TPC = GetWorld()->GetFirstPlayerController();
			auto DirFor = [&](int32 i) -> FVector
			{
				if (i == 1 && Sky) { return Sky->GetSunDir(); }
				const int32 Want = i == 2 ? 2 : (i == 3 ? 3 : -1);
				for (const FPlanetMark& M : Marks) { if (M.Index == Want) { return M.Dir; } }
				return FVector(0.4f, 0.f, -1.f).GetSafeNormal();   // il pianeta di sotto
			};
			static const TCHAR* Names[] = { TEXT("EyeSysBelow"), TEXT("EyeSysEye"), TEXT("EyeSysGiant"), TEXT("EyeSysRinged") };
			if (Base && TPC && GSysShot < 4 && TS > 4.f + GSysShot * 1.5f)
			{
				if (!PhotoCam.IsValid()) { PhotoCam = GetWorld()->SpawnActor<ACameraActor>(); }
				const FVector D = DirFor(GSysShot);
				const FVector At = Base->GetShipCenter() - D * 6000.f + FVector(0.f, 0.f, 3000.f);
				PhotoCam->SetActorLocationAndRotation(At, D.Rotation());
				PhotoCam->GetCameraComponent()->SetFieldOfView(70.f);
				TPC->SetViewTarget(PhotoCam.Get());
				if (TS > 4.7f + GSysShot * 1.5f) { Shot(Names[GSysShot]); ++GSysShot; }
				if (GSysShot == 4) { TPC->SetViewTarget(TPC->GetPawn()); }
			}
		}
		// IL VELIERO: i pianeti nel cielo, guardane uno
		if (Marks.Num() > 0 && P) { LookAt(P->GetActorLocation() + FVector(0, 0, 160.f) + Marks[0].Dir * 100000.f); }
		if (TestTime > 45.f && GSysShot >= 4)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: pianeti nel cielo %d, guardato %d, vele %d, energia %.0f"), Marks.Num(), AimedPlanet, Base ? Base->GetSailCount() : -1, Base ? Base->GetEnergy() : -1.f);
			Shot(TEXT("EyePlanets"));
			TestStep = 12;
		}
		break;
	case 12:
		if (TestTime > 46.f && Base && Marks.Num() > 0)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: salto verso %d (%s) da %d"), Marks[0].Index, *EyeTerra::Planet(Marks[0].Index).Name, EyeTerra::PlanetAtWorld(Base->GetShipCenter().X));
			Base->DebugWarp(Marks[0].Index);
			GWarpStart = TestTime;
			TestStep = 13;
		}
		break;
	case 13:
		// SISTEMA: a meta' del viaggio (il pianeta di partenza dietro, quello d'arrivo che cresce)
		if (Base && P) { LookAt(P->GetActorLocation() + FVector(0, 0, 160.f) + FVector(0.f, 0.f, -1.f) * 100000.f + Base->GetShipForward() * 60000.f); }
		if (Base && TestTime > GWarpStart + Base->GetWarpLength() * 0.55f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: viaggio a meta' (%.0f s), in viaggio %d, Occhio x%.2f"), Base->GetWarpLength(), bVoyage ? 1 : 0, EyeScaleNow);
			Shot(TEXT("EyeWarp"));
			TestStep = 14;
		}
		break;
	case 14:
		if (P && Base) { LookAt(FlyMast(Base)); }
		if (Base && P && TestTime > GWarpStart + Base->GetWarpLength() + 3.f && !Base->IsWarping())
		{
			FVector Off;
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: dopo il salto pianeta %d, a bordo %d, salto finito %d"), EyeTerra::PlanetAtWorld(Base->GetShipCenter().X), Base->IsAboard(P->GetActorLocation(), Off) ? 1 : 0, Base->IsWarping() ? 0 : 1);
			Shot(TEXT("EyeNewPlanet"));
			TestStep = 50;
		}
		break;
	case 50:
		// MEGAZORD: la nave personale arriva e si aggancia al fianco della nave-casa in volo
		if (Base && P)
		{
			static int32 CellsBefore = 0;
			CellsBefore = Base->GetShipCells().Num();
			if (AEyeWingShip* WS = AEyeWingShip::DebugCall(P, Base->GetShipCenter() + FVector(0.f, 7000.f, 2500.f)))
			{
				WS->DebugDock();
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: nave personale chiamata, celle nave-casa %d, in aggancio %d"), CellsBefore, WS->GetDock() < 0 ? 1 : 0);
			}
			TestTime = 300.f;
			TestStep = 51;
		}
		break;
	case 51:
	{
		AEyeWingShip* WS = P ? AEyeWingShip::Mine(P) : nullptr;
		if (P && WS) { LookAt(WS->GetActorLocation()); }
		if (Base && ((WS && WS->GetDock() >= 0 && Base->IsDocked(WS->GetDock()) && TestTime > 302.f) || TestTime > 315.f))
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: megazord agganciate %d, posto %d, celle nave-casa %d, dopo %.1f s"), Base->GetDockedCount(), WS ? WS->GetDock() : -9, Base->GetShipCells().Num(), TestTime - 300.f);
			Shot(TEXT("EyeMegazord"));
			TestTime = 330.f;
			TestStep = 52;
		}
		break;
	}
	case 52:
		if (TestTime > 331.5f)
		{
			if (AEyeWingShip* WS = P ? AEyeWingShip::Mine(P) : nullptr) { WS->DebugUndock(); }
			TestStep = 53;
		}
		break;
	case 53:
		if (TestTime > 332.5f && Base)
		{
			const AEyeWingShip* WS = P ? AEyeWingShip::Mine(P) : nullptr;
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: sganciata: agganciate %d, celle nave-casa %d, nave personale libera %d"), Base->GetDockedCount(), Base->GetShipCells().Num(), WS && WS->GetDock() < 0 ? 1 : 0);
			TestTime = 400.f;
			TestStep = 54;
		}
		break;
	case 54:
		// ORBITA: la nave sale a 3,2 km, il giocatore sul ponte di coperta guarda giu': il pianeta e' una sfera
		if (Base && P && TestTime > 400.5f)
		{
			const FVector C = Base->GetShipCenter();
			Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, 320000.f - C.Z));
			P->Teleport(Base->FlyPoint(Base->ShipPoint(FVector(30.f, 10.f, 15.05f))));
			TestStep = 55;
		}
		break;
	case 55:
		if (Base && P && TestTime > 404.6f) { P->Teleport(Base->GetShipCenter() + FVector(0.f, 9000.f, 2000.f)); LookAt(P->GetActorLocation() + FVector(30000.f, 20000.f, -60000.f)); }   // fuori dalla nave: si vede giu'
		if (TestTime > 405.f && Base)
		{
			const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: quota %.1f km, in orbita %d, mondo spento %d, colonne %d"), Base->GetShipCenter().Z / 100000.f, InOrbit(this) ? 1 : 0, W && W->IsSuspended() ? 1 : 0, W ? W->GetColumnCount() : -1);
			Shot(TEXT("EyeOrbit"));
			TestStep = 58;
		}
		break;
	case 58:
	case 59:
	case 60:
	case 61:
	{
		// SPAZIO LIBERO: la nave va SOTTO il pianeta (3,2 km sotto la sfera), si guarda su; poi scende a 2,3 km
		// da sotto e rientra nel mondo a blocchi dall'altra parte; poi torna dov'era
		static FVector Saved = FVector::ZeroVector;
		FVector C;
		double R = 0.0;
		const bool bFreeNow = GetFreeOrbit(this, C, R);
		if (TestStep == 58 && TestTime > 406.f && Base && P)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: spazio libero %d"), bFreeNow ? 1 : 0);
			if (!bFreeNow) { TestStep = 57; break; }
			Saved = Base->GetShipOffset();
			Base->DebugSetShipOffset(Base->GetShipOffset() + (C + FVector(0.f, 0.f, -(float)R - 320000.f) - Base->GetShipCenter()));
			P->Teleport(Base->FlyPoint(Base->ShipPoint(FVector(30.f, 10.f, 15.05f))));
			TestStep = 59;
		}
		else if (TestStep == 59 && Base && P)
		{
			LookAt(C);
			if (TestTime > 409.5f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: sotto il pianeta: quota %.1f km, in orbita %d, spazio libero %d"), Base->GetShipAltitude() / 100000.f, InOrbit(this) ? 1 : 0, bFreeNow ? 1 : 0);
				Shot(TEXT("EyeUnder"));
				TestStep = 61;
			}
		}
		else if (TestStep == 61 && TestTime > 410.5f && Base && P && bFreeNow)
		{
			Base->DebugSetShipOffset(Base->GetShipOffset() + (C + FVector(0.f, 0.f, -(float)R - 230000.f) - Base->GetShipCenter()));
			P->Teleport(Base->FlyPoint(Base->ShipPoint(FVector(30.f, 10.f, 15.05f))));
			TestStep = 60;
		}
		else if (TestStep == 60 && TestTime > 411.5f && Base && P)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: rientro da sotto: spazio libero %d, nave a Z %.1f km, quota %.1f km, giocatore a bordo %d"), bFreeNow ? 1 : 0, Base->GetShipCenter().Z / 100000.f, Base->GetShipAltitude() / 100000.f, FVector::Dist(P->GetActorLocation(), Base->GetShipCenter()) < 6000.f ? 1 : 0);
			Base->DebugSetShipOffset(Saved);
			P->Teleport(Base->FlyPoint(Base->ShipPoint(FVector(30.f, 10.f, 15.05f))));
			TestTime = 405.5f;
			TestStep = 57;
		}
		break;
	}
	case 57:
		if (TestTime > 405.5f && Base && P)
		{
			// giu' fra le nuvole (sotto 2,1 km il mondo si riaccende)
			Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, 190000.f - Base->GetShipCenter().Z));
			P->Teleport(Base->FlyPoint(Base->ShipPoint(FVector(30.f, 10.f, 15.05f))));
			TestStep = 56;
		}
		break;
	case 56:
		if (Base && P) { LookAt(Base->GetShipCenter() + FVector(100000.f, 0.f, -30000.f)); }
		if (TestTime > 410.f && Base)
		{
			const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: fra le nuvole a %.1f km, in orbita %d, mondo spento %d"), Base->GetShipCenter().Z / 100000.f, InOrbit(this) ? 1 : 0, W && W->IsSuspended() ? 1 : 0);
			Shot(TEXT("EyeClouds"));
			TestTime = 53.5f;
			TestStep = 15;
		}
		break;
	case 15:
		// CHIAMATA (K): il giocatore a terra, la nave bassa e lontana: vola da lui e si posa
		if (TestTime > 53.f && Base && P)
		{
			AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			const FVector C = Base->GetShipCenter();
			FVector Ground = C;
			for (int32 t = 0; t < 12 && W; ++t)
			{
				const FVector Try = C + FVector(t * 3000.f, 9000.f + t * 1000.f, 0.f);
				const EyeTerra::FColumnSample S = W->GetGen().Sample(FMath::FloorToInt(Try.X / VoxelSize), FMath::FloorToInt(Try.Y / VoxelSize));
				Ground = FVector(Try.X, Try.Y, (S.Height + 2) * VoxelSize);
				if (S.Height > WaterLevel + 2) { break; }
			}
			Base->DebugSetShipOffset(Base->GetShipOffset() - FVector(0.f, 0.f, C.Z - Ground.Z - 7000.f));
			Base->DebugStandUp(P);
			P->Teleport(Ground + FVector(0, 0, 300.f));
			Base->CallShip(P);
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: chiamata la nave, arriva %d"), Base->IsComing() ? 1 : 0);
			TestStep = 16;
		}
		break;
	case 16:
		if (Base && P && Base->IsFlying()) { LookAt(Base->GetShipCenter()); }
		if (Base && (!Base->IsFlying() || TestTime > 110.f))
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: nave posata accanto %d, distanza %.0f m"), Base->IsFlying() ? 0 : 1, P ? FVector::Dist2D(P->GetActorLocation(), Base->GetShipCenter()) / 100.f : -1.f);
			if (P) { LookAt(Base->GetShipCenter() + FVector(0, 0, 600.f)); }
			TestTime = 200.f;
			TestStep = 17;
		}
		break;
	case 17:
		if (TestTime > 202.f)
		{
			Shot(TEXT("EyeSummon"));
			if (Base && P) { UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: prima dell'editor: volo %d, tappa %d, distanza 3D %.0f m"), Base->IsFlying() ? 1 : 0, Base->GetShipStage(), FVector::Dist(P->GetActorLocation(), Base->GetShipCenter()) / 100.f); Base->ToggleEditor(P); }
			TestStep = 18;
		}
		break;
	case 18:
		if (TestTime > 205.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: editor %d, pezzo %s"), Base && Base->IsEditing() ? 1 : 0, Base ? *Base->GetEditBlockName() : TEXT("-"));
			Shot(TEXT("EyeEditor"));
			TestStep = 19;
		}
		break;
	case 19:
		if (TestTime > 206.5f)
		{
			if (Base && P)
			{
				// N chiude: la nave chiude e il giocatore, subito dopo, legge lo stesso N (non deve riaprire)
				Base->ToggleEditor(P);
				Base->ToggleEditor(P);
				UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: editor dopo N %d (0 = chiuso)"), Base->IsEditing() ? 1 : 0);
			}
			UE_LOG(LogTemp, Display, TEXT("EyeSpaceTest: fine, pirati %d"), Pirates.Num());
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	case 150:
	case 151:
	{
		// (Edward) -EyeVoyageTest: muso su un pianeta + ipervelocita' = il viaggio parte da solo; poi si scende a terra
		static int32 Want = -1;
		if (Marks.Num() > 0 && P && Want < 0) { Want = Marks[0].Index; }
		// (Claude di Simo) -EyeIperBreve: muso LONTANO dai pianeti, 6 s di ipervelocita', poi spenta: la nave deve restare in volo e visibile
		static const bool bBreve = FParse::Param(FCommandLine::Get(), TEXT("EyeIperBreve"));
		if (bBreve && Base && P)
		{
			if (Marks.Num() > 0) { LookAt(P->GetActorLocation() + FVector(0, 0, 160.f) - Marks[0].Dir * 100000.f); }
			if (TestStep == 150) { Base->DebugSetThirdPerson(false); if (Base->GetShipOffset().Z < 300000.f) { Base->DebugSetShipOffset(FVector(Base->GetShipOffset().X, Base->GetShipOffset().Y, 300000.f)); } }
			if(TestStep==150 && TestTime>16.f && TestTime-Dt<=16.f) Shot(TEXT("EyeCalm"));
            if (TestStep == 150 && TestTime > 18.f) { Base->DebugSetHyper(true); TestStep = 151; UE_LOG(LogTemp, Display, TEXT("EyeIperBreve: via, spazio %.2f, orbita libera %d"), SpaceAlpha(this), InOrbit(this) ? 1 : 0); }
			static int32 Ph = 0;
			if(TestStep==151 && Ph==0 && TestTime>21.f){Shot(TEXT("EyeWarp")); Ph=-1;
 FVector Eye; FRotator Facing;
 GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(Eye,Facing);
 FString L=Eye.ToString()+Facing.ToString()+TEXT("\n");
 for(TActorIterator<AActor> It(GetWorld());It;++It)
 {
  TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
  for(auto* Part:Parts)
  {
   if(!Part->IsVisible()||Part->bHiddenInGame)continue;
   const FVector Diff=Part->Bounds.Origin-Eye;
   double Forward=Diff|Facing.Vector();
   if(Forward<0 || Forward>50000 || (Diff-Forward*Facing.Vector()).Size()>Part->Bounds.SphereRadius)continue;
   L+=FString::Printf(TEXT("%s %s %s %.0f %.0f\n"),*It->GetName(),*Part->GetName(),*Diff.ToCompactString(),Forward,Part->Bounds.SphereRadius);
  }
 }
 FFileHelper::SaveStringToFile(L,*(FPaths::ProjectSavedDir()/TEXT("Sight.txt")));
}
            if (TestStep == 151 && Ph == -1 && TestTime > 24.f) { Base->DebugSetHyper(false); Ph = 1; }
			static float LogT = 0.f;
			LogT += Dt;
			if (TestTime > 16.f && LogT > 2.f)
			{
				LogT = 0.f;
				UE_LOG(LogTemp, Display, TEXT("EyeIperBreve t=%.0f: in volo %d, viaggio %d, quota %.0f m, nave %s, io %s, dalla nave %.0f m, spazio %.2f, orbita libera %d, pilota %d"), TestTime, Base->IsFlying() ? 1 : 0, Base->IsWarping() ? 1 : 0, Base->GetShipAltitude() / 100.f, *Base->GetShipCenter().ToCompactString(), *P->GetActorLocation().ToCompactString(), FVector::Dist(P->GetActorLocation(), Base->GetShipCenter()) / 100.f, SpaceAlpha(this), InOrbit(this) ? 1 : 0, Base->GetPilot() == P ? 1 : 0);
			}
			if (Ph == 1 && TestTime > 30.f) { Base->DebugSetThirdPerson(true); Shot(TEXT("EyeIperBreve_1")); Ph = 2; }
			if (Ph == 2 && TestTime > 40.f) { Shot(TEXT("EyeIperBreve_2")); Ph = 3; }
			if (Ph == 3 && TestTime > 44.f) { FPlatformMisc::RequestExit(false); TestStep = 99; }
			break;
		}
		for (const FPlanetMark& Mk : Marks) { if (Mk.Index == Want && P) { LookAt(P->GetActorLocation() + FVector(0, 0, 160.f) + Mk.Dir * 100000.f); } }
		if (TestStep == 150 && Base) { Base->DebugSetThirdPerson(false); if (Base->GetShipOffset().Z < 300000.f) { Base->DebugSetShipOffset(FVector(Base->GetShipOffset().X, Base->GetShipOffset().Y, 300000.f)); } }
		if (TestStep == 150 && TestTime > 17.5f && TestTime - Dt <= 17.5f) { Shot(TEXT("EyeCockpit")); }
		if (TestStep == 150 && TestTime > 18.f && Base)
		{
			Base->DebugSetHyper(true);
			UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: ipervelocita' col muso su %d, guardato %d, pilota %d, da pianeta %d"), Want, AimedPlanet, Base->GetPilot() == P ? 1 : 0, EyeTerra::PlanetAtWorld(Base->GetShipCenter().X));
			TestStep = 151;
		}
		if (TestStep == 151 && Base && Base->IsWarping())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: viaggio partito da solo dopo %.1f s verso %d"), TestTime - 18.f, Want);
			TestStep = 152;
		}
		if (TestStep == 151 && TestTime > 40.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeVoyageTest: il viaggio NON e' partito (guardato %d)"), AimedPlanet);
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 152:
		if (Base && !Base->IsWarping())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: arrivato sul pianeta %d (%s), quota %.0f m"), EyeTerra::PlanetAtWorld(Base->GetShipCenter().X), *EyeTerra::Planet(EyeTerra::PlanetAtWorld(Base->GetShipCenter().X)).Name, AltitudeOf(this, Base->GetShipCenter()) / 100.f);
			Base->DebugSetHyper(false);
			Shot(TEXT("EyeCockpitArrive"));
			TestTime = 500.f;
			TestStep = 153;
		}
		break;
	case 153:
		// la discesa: la nave scende a 250 m/s fino a 300 m dal suolo
		if (Base && P)
		{
			AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
			const FVector C = Base->GetShipCenter();
			const bool bGen = VW && VW->IsGeneratedAt(C);
			const float Ground = bGen ? VW->GroundZ(C) : -1e9f;
			FVector O = Base->GetShipOffset();
			if (!bGen || C.Z - Ground > 30000.f) { O.Z -= Dt * 25000.f; Base->DebugSetShipOffset(O); }
			LookAt(C + Base->GetShipForward() * 20000.f - FVector(0, 0, 15000.f));
			static float NextLog = 505.f;
			if (TestTime > NextLog)
			{
				NextLog += 5.f;
				UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: discesa: quota %.0f m, mondo caricato %d, suolo a %.0f m sotto, nello spazio %.2f, pianeta %d"), AltitudeOf(this, C) / 100.f, bGen ? 1 : 0, bGen ? (C.Z - Ground) / 100.f : -1.f, Alpha, EyeTerra::PlanetAtWorld(C.X));
			}
			if (bGen && C.Z - Ground <= 30000.f && TestTime > 506.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: ATTERRAGGIO POSSIBILE: a %.0f m dal suolo del pianeta %d"), (C.Z - Ground) / 100.f, EyeTerra::PlanetAtWorld(C.X));
				Shot(TEXT("EyeVoyageLow"));
				TestTime = 600.f;
				TestStep = 154;
			}
			else if (TestTime > 580.f)
			{
				UE_LOG(LogTemp, Error, TEXT("EyeVoyageTest: la discesa NON arriva al suolo"));
				Shot(TEXT("EyeVoyageFail"));
				FPlatformMisc::RequestExit(false);
				TestStep = 99;
			}
		}
		break;
	case 154:
		// (Claude di Simo) l'atterraggio VERO (come il tasto L): deve posarsi
		if (Base && TestTime > 601.f && TestTime - Dt <= 601.f) { Base->DebugLand(); }
		if (Base && TestTime > 602.f && !Base->IsFlying()) { UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: POSATA sul pianeta %d dopo %.0f s"), EyeTerra::PlanetAtWorld(Base->GetShipCenter().X), TestTime - 601.f); Shot(TEXT("EyeVoyageLanded")); TestTime = 700.f; TestStep = 155; }
		else if (Base && TestTime > 601.f && FMath::Fmod(TestTime, 5.f) < Dt) { AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this); const FVector C = Base->GetShipCenter(); UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: in atterraggio: %.0f m dal suolo, mondo caricato %d, vel %s, pilota %d, viaggio %d, orbita libera %d, quota nave %.0f, avanti %s"), VW ? (C.Z - VW->GroundZ(C)) / 100.f : -1.f, VW && VW->IsGeneratedAt(C) ? 1 : 0, *Base->GetShipVelocity().ToString(), Base->GetPilot() == P ? 1 : 0, Base->IsWarping() ? 1 : 0, bFree ? 1 : 0, Base->GetShipAltitude(), *Base->GetShipForward().ToString()); }
		if (TestStep == 154 && TestTime > 690.f) { UE_LOG(LogTemp, Error, TEXT("EyeVoyageTest: NON SI POSA")); Shot(TEXT("EyeVoyageNoLand")); FPlatformMisc::RequestExit(false); TestStep = 99; }
		break;
	case 155:
		if (TestTime > 703.f) { UE_LOG(LogTemp, Display, TEXT("EyeVoyageTest: fine")); FPlatformMisc::RequestExit(false); TestStep = 99; }
		break;
	case 160:
		// (Edward) -EyeCruiserTest: la nave-casa a 300 m sopra la terra, un incrociatore alleato accanto che scende subito
		if (Base && TestTime > 1.f)
		{
			Base->DebugSetShipOffset(FVector(0.f, 0.f, 30000.f));
			TestTime = 0.f;
			TestStep = 161;
		}
		break;
	case 161:
		if (P && TestTime > 5.f)
		{
			Pi = SpawnPirate(true, P->GetFaction(), true);
			if (Pi) { Pi->DebugStartLanding(); }
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: incrociatore %s, celle %d, equipaggio %d, alleato %d, %dx%dx%d"), Pi ? TEXT("creato") : TEXT("MANCA"), Pi ? Pi->GetCells().Num() : -1, Pi ? Pi->CrewAlive() : -1, Pi && Pi->IsFriendly() ? 1 : 0, Pi ? Pi->Len : 0, Pi ? Pi->Wid : 0, Pi ? Pi->DeckZ : 0);
			if (!Pi) { FPlatformMisc::RequestExit(false); TestStep = 99; break; }
			TestStep = 162;
			TestTime = 0.f;
		}
		break;
	case 162:
	{
		static bool bShotDown = false;
		static float NextLog = 3.f;
		if (Pi && Pi->DebugLandState() <= 1) { LookAt(Pi->GetCenter()); }
		if (Pi && TestTime > NextLog)
		{
			NextLog += 4.f;
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: %.0f s: stato %d, quota centro %.0f m, schiacciati %d"), TestTime, Pi->DebugLandState(), Pi->GetCenter().Z / 100.f, Pi->DebugCrushed());
		}
		if (Pi && Pi->DebugLandState() == 1 && !bShotDown && TestTime > 8.f) { bShotDown = true; Shot(TEXT("EyeCruiserDescend")); }
		if (Pi && Pi->DebugLandState() == 2)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: POSATO dopo %.0f s, blocchi schiacciati %d"), TestTime, Pi->DebugCrushed());
			if (Base && P) { Base->DebugStandUp(P); }
			TestStep = 163;
			TestTime = 0.f;
		}
		else if (TestTime > 150.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeCruiserTest: l'incrociatore NON si e' posato (stato %d)"), Pi ? Pi->DebugLandState() : -1);
			Shot(TEXT("EyeCruiserFail"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 163:
		// sul ponte, vicino alla botola: la torre di comando e la piazzola
		if (Pi && P && Base && TestTime > 1.f)
		{
			const FVector Feet = Pi->DeckPoint(float(Pi->Len / 2 - 1), Pi->SideFacing(Base->GetShipCenter())) + FVector(0, 0, 5.f);
			P->Teleport(Feet);
			LookAt(Pi->ToWorld(FVector(Pi->Len * 0.3f, Pi->Wid * 0.5f, Pi->DeckZ + 3.f)));
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: sul ponte %d"), Pi->ContainsFeet(P->GetActorLocation()) ? 1 : 0);
			TestStep = 164;
			TestTime = 0.f;
		}
		break;
	case 164:
		if (Pi && P && TestTime > 2.f)
		{
			Shot(TEXT("EyeCruiserDeck"));
			TestStep = 165;
			TestTime = 0.f;
		}
		break;
	case 165:
		// sottocoperta: dalla botola in giu' (a prua della scala, il pavimento e' a quota 3)
		if (Pi && P && TestTime > 1.f)
		{
			P->Teleport(Pi->ToWorld(FVector(Pi->Len * 0.5f + 8.f, Pi->Wid * 0.5f + 5.f, 3.2f)));
			LookAt(Pi->ToWorld(FVector(Pi->Len * 0.85f, Pi->Wid * 0.5f, 5.f)));
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: sottocoperta %d, a bordo %d"), Pi->IsWalkable(Pi->Len * 0.5f + 1.f, Pi->Wid * 0.5f + 6.f) ? 1 : 0, Pi->ContainsFeet(P->GetActorLocation()) ? 1 : 0);
			TestStep = 166;
			TestTime = 0.f;
		}
		break;
	case 166:
		if (Pi && P && TestTime > 2.f)
		{
			Shot(TEXT("EyeCruiserHold"));
			P->Teleport(Pi->ToWorld(FVector(Pi->Len * 0.3f, Pi->Wid * 0.5f, 3.2f)));
			LookAt(Pi->ToWorld(FVector(Pi->Len * 0.12f, Pi->Wid * 0.5f, 4.f)));
			TestStep = 167;
			TestTime = 0.f;
		}
		break;
	case 167:
		if (Pi && P && TestTime > 2.f)
		{
			Shot(TEXT("EyeCruiserEngine"));
			TestStep = 168;
			TestTime = 0.f;
		}
		break;
	case 168:
		// fuori, a terra davanti al fianco: le truppe che scendono (dopo 3 s dalla posa)
		if (Pi && P && Pi->DebugTroopsOut() && TestTime > 1.f)
		{
			AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
			FVector Out = Pi->ToWorld(FVector(Pi->Len * 0.5f, -26.f, 0.f));
			if (VW) { Out.Z = VW->GroundZ(Out) + 4.f; }
			P->Teleport(Out);
			LookAt(Pi->GetCenter());
			TestStep = 169;
			TestTime = 0.f;
		}
		else if (TestTime > 30.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeCruiserTest: le truppe NON sono scese"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	case 169:
		if (Pi && P && TestTime > 3.f)
		{
			int32 Soldiers = 0;
			int32 OnDeck = 0;
			const float PadTop = (Pi->DebugPad() + 1) * 50.f;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
			{
				if (!It->IsDead() && It->GetSoldierFaction() >= 0 && It->IsHuman()) { ++Soldiers; OnDeck += (It->GetActorLocation().Z > PadTop + 250.f) ? 1 : 0; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: soldati in campo %d (fazione %d), sopra la piazzola (sul ponte?) %d"), Soldiers, Pi->GetFaction(), OnDeck);
			LookAt(Pi->GetCenter());
			Shot(TEXT("EyeCruiserTroops"));
			TestStep = 170;
			TestTime = 0.f;
		}
		break;
	case 170:
		// una nave pirata normale: gli interni nuovi (a quota 3, dalla scala verso prua)
		if (P && TestTime > 3.f)
		{
			AEyeSpacePirateShip* Ps = SpawnPirate(true, (P->GetFaction() + 1) % 3, false);
			if (Ps)
			{
				P->Teleport(Ps->ToWorld(FVector(Ps->Len * 0.5f + 8.f, Ps->Wid * 0.5f + 3.f, 3.2f)));
				LookAt(Ps->ToWorld(FVector(Ps->Len * 0.85f, Ps->Wid * 0.5f, 5.f)));
				UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: nave pirata %dx%dx%d, sottocoperta a bordo %d"), Ps->Len, Ps->Wid, Ps->DeckZ, Ps->ContainsFeet(P->GetActorLocation()) ? 1 : 0);
			}
			TestStep = 171;
			TestTime = 0.f;
		}
		break;
	case 171:
		if (TestTime > 2.5f)
		{
			Shot(TEXT("EyePirateHold"));
			UE_LOG(LogTemp, Display, TEXT("EyeCruiserTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	case 180:
	{
		// (Edward) -EyeWarBaseTest: vai alla base da conquistare piu' vicina, guarda la guarnigione, fai partire una legione,
		// guarda la marcia e la battaglia, la barra della conquista. Foto EyeWarBase1..5
		static FVector GBaseFeet = FVector::ZeroVector;
		AEyeWar* War = AEyeWar::Get(this);
		EyeTerra::FPlace B;
		if (P && War && War->NearestBase(P->GetActorLocation(), 400000.f, B))
		{
			GWarTestBase = B;
			GBaseFeet = AEyeWar::BaseFeet(B);
			UE_LOG(LogTemp, Display, TEXT("EyeWarBaseTest: base a %.0f m, cella (%d,%d), dei %s (tu sei dei %s)"), FVector::Dist2D(GBaseFeet, P->GetActorLocation()) / 100.f, B.Center.X, B.Center.Y, EyeFaction::Name(War->OwnerOf(B)), EyeFaction::Name(P->GetFaction()));
			P->Teleport(GBaseFeet + FVector(-3200.f, -3200.f, 3000.f));
			TestStep = 181;
			TestTime = 0.f;
		}
		else if (TestTime > 10.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeWarBaseTest: nessuna base da conquistare trovata"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 181:
	case 182:
	case 183:
	case 184:
	case 185:
	{
		static FVector GFeet = FVector::ZeroVector;
		AEyeWar* War = AEyeWar::Get(this);
		AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
		const EyeTerra::FPlace& B = GWarTestBase;
		if (!P || !War || !VW) { break; }
		GFeet = AEyeWar::BaseFeet(B);
		// la prova non deve fermarsi se una legione ti ammazza: rinasci e torni sul tetto del bunker a guardare
		if (P->IsDead()) { P->Respawn(); }
		if (TestStep >= 183 && FVector::Dist2D(P->GetActorLocation(), GFeet) > 3000.f) { P->Teleport(GFeet + FVector(150.f, 150.f, 6.f * 50.f + 10.f)); }
		// a terra, fuori dalle mura, guardando il pennone
		if (TestStep == 181 && TestTime > 6.f && VW->IsGeneratedAt(P->GetActorLocation()))
		{
			FVector L = P->GetActorLocation();
			L.Z = VW->GroundZ(L) + 4.f;
			P->Teleport(L);
			TestStep = 182;
			TestTime = 0.f;
		}
		if (TestStep == 182) { LookAt(AEyeWar::FlagTop(B) - FVector(0, 0, 500.f)); }
		if (TestStep >= 183)
		{
			// dal tetto: si guarda la legione (il carro piu' vicino, se no il soldato nemico piu' vicino)
			AActor* Look = nullptr;
			float BestL = 1e12f;
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->IsArmy() && !It->IsWrecked()) { const float D = FVector::DistSquared(It->GetActorLocation(), GFeet); if (D < BestL) { BestL = D; Look = *It; } } }
			if (!Look) { for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->GetSoldierFaction() >= 0 && It->GetSoldierFaction() != War->OwnerOf(B)) { const float D = FVector::DistSquared(It->GetActorLocation(), GFeet); if (D < BestL) { BestL = D; Look = *It; } } } }
			LookAt(Look ? Look->GetActorLocation() : AEyeWar::FlagTop(B));
		}
		if (TestStep == 182 && TestTime > 4.f)
		{
			Shot(TEXT("EyeWarBase0"));
			int32 Sold = 0;
			for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { Sold += (!It->IsDead() && It->GetSoldierFaction() >= 0 && FVector::Dist2D(It->GetActorLocation(), GFeet) < 3000.f) ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeWarBaseTest: basi attive %d, soldati alla base %d"), War->DebugActiveBases(), Sold);
			// sul tetto del bunker, accanto al pennone: da qui si vede arrivare la legione
			P->Teleport(GFeet + FVector(150.f, 150.f, 6.f * 50.f + 10.f));
			const int32 N = War->DebugLaunchLegion(GFeet);
			UE_LOG(LogTemp, Display, TEXT("EyeWarBaseTest: legione partita con %d soldati"), N);
			TestStep = 183;
			TestTime = 0.f;
		}
		static float NextLog = 0.f;
		if (TestStep >= 183 && TestTime > NextLog)
		{
			NextLog = TestTime + 5.f;
			FEyeWarHud H;
			War->GetHud(GFeet, H);
			int32 Tanks = 0;
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { Tanks += (It->IsArmy() && !It->IsWrecked()) ? 1 : 0; }
			const FEyeWarHudPoint* HP = H.Points.Num() ? &H.Points[0] : nullptr;
			for (const FEyeWarHudPoint& Q : H.Points) { if (!HP || Q.Dist < HP->Dist) { HP = &Q; } }
			UE_LOG(LogTemp, Display, TEXT("EyeWarBaseTest: %.0f s: dei %s, conquista %d (%.0f%%), alla bandiera S%d F%d N%d, carri %d"), TestTime, EyeFaction::Name(H.Owner), HP ? HP->Capper : -1, HP ? HP->Progress * 100.f : 0.f, HP ? HP->Count[0] : 0, HP ? HP->Count[1] : 0, HP ? HP->Count[2] : 0, Tanks);
		}
		if (TestStep == 183 && TestTime > 12.f) { Shot(TEXT("EyeWarBase1")); TestStep = 184; }
		if (TestStep == 184 && TestTime > 30.f) { Shot(TEXT("EyeWarBase2")); TestStep = 185; }
		if (TestStep == 185 && TestTime > 55.f && TestTime - Dt <= 55.f) { Shot(TEXT("EyeWarBase3")); }
		if (TestStep == 185 && TestTime > 90.f)
		{
			Shot(TEXT("EyeWarBase4"));
			UE_LOG(LogTemp, Display, TEXT("EyeWarBaseTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 140:
		// (Edward) -EyePirateWarTest: due flotte pirata di fazioni diverse, nello spazio; si devono cannoneggiare fra loro
		if (TestTime > 17.f)
		{
			AEyeSpacePirateShip* A1 = SpawnPirate(true, 1);
			AEyeSpacePirateShip* A2 = SpawnPirate(true, 2);
			if (A1 && A2) { A2->SetActorLocation(A1->GetActorLocation() + FVector(5000.f, 0.f, 0.f)); }
			UE_LOG(LogTemp, Display, TEXT("EyePirateWarTest: flotte %d %d"), A1 ? 1 : 0, A2 ? 1 : 0);
			TestStep = 141;
		}
		break;
	case 141:
	{
		static float NextLog = 27.f;
		if (Pirates.Num() > 0 && IsValid(Pirates[0]) && P && TestTime < 24.f) { LookAt(Pirates[0]->GetCenter()); }
		if (TestTime > 23.f && TestTime - Dt <= 23.f) { Shot(TEXT("EyePirateFactions")); }
		if (TestTime > NextLog)
		{
			NextLog += 10.f;
			FString Out;
			for (AEyeSpacePirateShip* Pq : Pirates) { if (IsValid(Pq)) { Out += FString::Printf(TEXT(" [fazione %d amico %d vita %.0f%s]"), Pq->GetFaction(), Pq->IsFriendly() ? 1 : 0, Pq->GetHealth01() * 100.f, Pq->IsSinking() ? TEXT(" affonda") : TEXT("")); } }
			UE_LOG(LogTemp, Display, TEXT("EyePirateWarTest: %.0f s:%s"), TestTime, *Out);
		}
		if (TestTime > 90.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyePirateWarTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 80:
	{
		// FASE B - LA SALITA: la nave a 300 m, 1,2 km, 2,2 km, 3 km e di nuovo giu' a 1,9 km; il giocatore
		// fuori dalla nave guarda l'orizzonte: il suolo si curva piano piano fino alla sfera
		static const float Heights[] = { 30000.f, 120000.f, 220000.f, 300000.f, 190000.f };
		static int32 Stage = -1;
		static float StageT = 0.f;
		if (!Base || !P) { break; }
		static bool bShotDone = false;
		if (Stage < 0)
		{
			if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this)) { Sky->SetTimeOfDay(0.25f); }
		}
		if (Stage >= 0 && !bShotDone && TestTime - StageT > 7.f)
		{
			bShotDone = true;
			const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			UE_LOG(LogTemp, Display, TEXT("EyeClimbTest: quota %.1f km, curva %.3g, in orbita %d, mondo spento %d, colonne %d"), Base->GetShipCenter().Z / 100000.f, LastCurve, InOrbit(this) ? 1 : 0, W && W->IsSuspended() ? 1 : 0, W ? W->GetColumnCount() : -1);
			Shot(*FString::Printf(TEXT("EyeClimb%d"), Stage));
		}
		if (Stage < 0 || TestTime - StageT > 8.f)
		{
			bShotDone = false;
			if (++Stage >= (int32)UE_ARRAY_COUNT(Heights))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeClimbTest: fine"));
				FPlatformMisc::RequestExit(false);
				TestStep = 99;
				break;
			}
			StageT = TestTime;
			Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, Heights[Stage] - Base->GetShipCenter().Z));
		}
		const float H = Base->GetShipCenter().Z;
		P->Teleport(Base->GetShipCenter() + FVector(0.f, 9000.f, 2000.f));
		LookAt(P->GetActorLocation() + FVector(100000.f, 30000.f, -FMath::Max(8000.f, H * 0.35f)));
		break;
	}
	case 90:
		// FASE C - muori lontano dalla nave con lo zaino pieno
		if (P && TestTime > 1.f)
		{
			P->Teleport(P->GetActorLocation() + FVector(4000.f, 2500.f, 0.f));
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { const FVector L = P->GetActorLocation(); P->Teleport(FVector(L.X, L.Y, W->GroundZ(L) + 4.f)); }
			P->GiveItem(EyeItems::Scrap, 7);
			int32 Before = 0;
			for (int32 i = 0; i < EyeItems::Num; ++i) { Before += P->GetInv().Count[i]; }
			GPhoneItems = Before;
			P->TakeDamage(1e6f, FDamageEvent(), nullptr, nullptr);
			int32 After = 0;
			for (int32 i = 0; i < EyeItems::Num; ++i) { After += P->GetInv().Count[i]; }
			const AEyeGrave* G = AEyeGrave::Find(this);
			UE_LOG(LogTemp, Display, TEXT("EyePhoneTest: morto %d, cose prima %d, dopo %d, borsa %d (%d cose)"), P->IsDead() ? 1 : 0, Before, After, G ? 1 : 0, G ? G->CountItems() : 0);
			TestStep = 91;
		}
		break;
	case 91:
		if (P && TestTime > 4.f)
		{
			if (P->IsDead()) { P->Respawn(); }
			EyePhone::FDest D;
			const bool bGoal = EyePhone::Current(this, D);
			UE_LOG(LogTemp, Display, TEXT("EyePhoneTest: rinato, meta %s, a %s"), bGoal ? *D.Name : TEXT("NESSUNA"), bGoal ? *D.Info : TEXT("-"));
			TestStep = 92;
		}
		break;
	case 92:
		if (P && TestTime > 7.f)
		{
			if (AEyeGrave* G = AEyeGrave::Find(this)) { LookAt(G->GetActorLocation()); }
			if (TestTime > 8.f) { Shot(TEXT("EyePhoneMark")); P->OpenMenu(EEyeMenu::Phone); TestStep = 93; }
		}
		break;
	case 93:
		if (P && TestTime > 9.5f) { Shot(TEXT("EyePhone")); TestStep = 94; }
		break;
	case 94:
		if (P && TestTime > 11.f) { P->CloseMenu(); P->OpenMenu(EEyeMenu::Map); TestStep = 95; }
		break;
	case 95:
		if (P && TestTime > 12.5f)
		{
			Shot(TEXT("EyePhoneMap"));
			TestStep = 951;
		}
		break;
	case 951:
		if (P && TestTime > 13.f)
		{
			P->CloseMenu();
			if (AEyeGrave* G = AEyeGrave::Find(this)) { P->Teleport(G->GetActorLocation() + FVector(0.f, 0.f, 20.f)); }
			TestStep = 96;
		}
		break;
	case 96:
		if (P && TestTime < 16.f)
		{
			if (AEyeGrave* G = AEyeGrave::Find(this)) { P->Teleport(G->GetActorLocation() + FVector(60.f, 0.f, 20.f)); }
		}
		if (P && TestTime > 16.f)
		{
			int32 Now = 0;
			for (int32 i = 0; i < EyeItems::Num; ++i) { Now += P->GetInv().Count[i]; }
			const AEyeGrave* G = AEyeGrave::Find(this);
			UE_LOG(LogTemp, Display, TEXT("EyePhoneTest: ripreso, borsa %d, cose %d (erano %d), distanza %.0f, morto %d"), G ? 1 : 0, Now, GPhoneItems, G ? FVector::Dist(G->GetActorLocation(), P->GetActorLocation()) : -1.f, P->IsDead() ? 1 : 0);
			// un pianeta come meta: in orbita il viaggio J va li' anche senza guardarlo
			P->SetPhoneTarget((uint8)EyePhone::EKind::Planet, 4);
			if (Base) { Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, 300000.f - Base->GetShipCenter().Z)); P->Teleport(Base->GetShipCenter() + FVector(0.f, 9000.f, 2000.f)); }
			TestStep = 97;
		}
		break;
	case 97:
		if (P && Base) { P->Teleport(Base->GetShipCenter() + FVector(0.f, 9000.f, 2000.f)); LookAt(P->GetActorLocation() + FVector(100000.f, 0.f, -20000.f)); }
		if (TestTime > 21.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyePhoneTest: in orbita %d, pianeta per il viaggio %d (voluto 4)"), InOrbit(this) ? 1 : 0, AimedPlanet);
			Shot(TEXT("EyePhonePlanet"));
			TestStep = 98;
		}
		break;
	case 98:
		if (TestTime > 22.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyePhoneTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	case 100:
		if (Base && P && TestTime > 1.f)
		{
			Base->DebugSetShipOffset(Base->GetShipOffset() + FVector(0.f, 0.f, 150000.f - Base->GetShipCenter().Z));
			TestStep = 101;
		}
		break;
	case 101:
		if (Base && P && TestTime > 4.f)
		{
			const float H0 = Base->GetShipHull();
			// tre cannonate sulla poppa (la sala macchine)
			for (int32 i = 0; i < 15; ++i) { Base->BlastShip(Base->FlyPoint(Base->ShipPoint(FVector(-2.f + (i % 5) * 3.f, 2.f + (i / 5) * 7.f, 6.f + (i % 2) * 4.f))), 300.f); }
			GDamageZ = Base->GetShipCenter().Z;
			UE_LOG(LogTemp, Display, TEXT("EyeDamageTest: poppa colpita: motori %.0f%%, scafo %.0f -> %.0f, quota %.0f m"), Base->GetEngineHealth() * 100.f, H0, Base->GetShipHull(), GDamageZ / 100.f);
			TestStep = 102;
		}
		break;
	case 102:
		if (Base && P) { P->Teleport(Base->GetShipCenter() + FVector(-6000.f, 4000.f, 1500.f)); LookAt(Base->GetShipCenter()); }
		if (Base && TestTime > 12.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeDamageTest: dopo 8 s: quota %.0f m (era %.0f), motori %.0f%%"), Base->GetShipCenter().Z / 100.f, GDamageZ / 100.f, Base->GetEngineHealth() * 100.f);
			Shot(TEXT("EyeDamageStern"));
			const float H0 = Base->GetShipHull();
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->DetonateFX(Base->FlyPoint(Base->ShipPoint(FVector(40.f, 0.f, 6.f))), 420.f); }
			UE_LOG(LogTemp, Display, TEXT("EyeDamageTest: esplosione sulla prua: scafo %.0f -> %.0f"), H0, Base->GetShipHull());
			TestStep = 103;
		}
		break;
	case 103:
		if (Base && P) { P->Teleport(Base->GetShipCenter() + FVector(9000.f, 4000.f, 1500.f)); LookAt(Base->GetShipCenter()); }
		if (TestTime > 14.f)
		{
			Shot(TEXT("EyeDamageBow"));
			TestStep = 104;
		}
		break;
	case 104:
		if (TestTime > 15.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeDamageTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	case 110:
	{
		AEyeGiant* G = nullptr;
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { G = *It; }
		static bool bOut = false;
		if (G && P && !bOut)
		{
			// fuori dal bunker, in superficie, a una sessantina di metri da lui
			bOut = true;
			FVector At = G->GetActorLocation() + (P->GetActorLocation() - G->GetActorLocation()).GetSafeNormal2D() * 7000.f;
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { At.Z = W->GroundZ(At) + 4.f; }
			P->Teleport(At);
		}
		if (G && P && TestTime > 10.f)
		{
			LookAt(G->GetActorLocation() + FVector(0, 0, 3000.f));
			UE_LOG(LogTemp, Display, TEXT("EyeGiantTest: gigante a %.0f m, blocchi %d, vita %.0f%%"), FVector::Dist(G->GetActorLocation(), P->GetActorLocation()) / 100.f, G->GetCellCount(), G->GetHealth() * 100.f);
			TestStep = 111;
		}
		else if (TestTime > 40.f)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeGiantTest: nessun gigante"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	case 111:
	{
		AEyeGiant* G = nullptr;
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { G = *It; }
		if (G && P) { LookAt(G->GetActorLocation() + FVector(0, 0, 3000.f)); }
		if (TestTime > 13.f) { Shot(TEXT("EyeGiant")); TestStep = 1111; }
		break;
	}
	case 1111:
	{
		if (P && TestTime > 13.4f) { P->OpenMenu(EEyeMenu::Map); TestStep = 112; }
		break;
	}
	case 112:
		if (P && TestTime > 14.5f) { Shot(TEXT("EyeGiantMap")); TestStep = 113; }
		break;
	case 113:
	{
		if (P && TestTime > 15.5f)
		{
			P->CloseMenu();
			AEyeGiant* G = nullptr;
			for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { G = *It; }
			if (G)
			{
				// un colpo vero (come AEyeSurvivor::Fire): la traccia deve prendere il gigante
				const FVector Eye = P->GetActorLocation() + FVector(0, 0, 160.f);
				const FVector Aim = G->GetActorLocation() + FVector(0, 0, 3000.f);
				FHitResult Hit;
				FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeGiantTest), false, P);
				const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Eye, Aim + (Aim - Eye).GetSafeNormal() * 5000.f, ECC_Visibility, Q);
				UE_LOG(LogTemp, Display, TEXT("EyeGiantTest: colpo di prova: preso %s"), bHit && Hit.GetActor() == G ? TEXT("IL GIGANTE") : (bHit && Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("niente")));
				// tanti colpi negli occhi (testa e petto)
				const FVector F = G->GetActorForwardVector();
				for (int32 i = 0; i < 40 && !G->IsDead(); ++i)
				{
					const FVector At = G->GetActorLocation() + F * 380.f + FVector(0.f, 0.f, (i % 2) ? 4350.f : 3200.f) + G->GetActorRightVector() * FMath::FRandRange(-250.f, 250.f);
					FHitResult H;
					H.ImpactPoint = At;
					G->TakeDamage(60.f, FPointDamageEvent(60.f, H, -F, nullptr), nullptr, P);
				}
				UE_LOG(LogTemp, Display, TEXT("EyeGiantTest: dopo i colpi: blocchi %d, vita %.0f%%, crollato %d"), G->GetCellCount(), G->GetHealth() * 100.f, G->IsDead() ? 1 : 0);
			}
			TestStep = 114;
		}
		break;
	}
	case 114:
	{
		AEyeGiant* G = nullptr;
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { G = *It; }
		if (G && P) { LookAt(G->GetActorLocation() + FVector(0, 0, 1500.f)); }
		if (TestTime > 19.f) { Shot(TEXT("EyeGiantDown")); TestStep = 115; }
		if (P && TestTime < 15.9f) { P->CloseMenu(); }
		break;
	}
	case 115:
		if (TestTime > 20.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeGiantTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	// ------------------------------------------------------------------
	// FASE F: -EyeFrontTest. Il fronte piu' vicino: ci si va, si guarda la battaglia, un assalto, la mappa.
	// ------------------------------------------------------------------
	case 120:
	{
		static EyeTerra::FPlace GFront;
		static bool bFound = false;
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if (P && W && !bFound && TestTime > 1.f)
		{
			P->bGodMode = true;
			TArray<EyeTerra::FPlace> Near;
			const FVector Me = P->GetActorLocation();
			W->GetGen().PlacesNear(FMath::FloorToInt(Me.X / EyeTerra::VoxelSize), FMath::FloorToInt(Me.Y / EyeTerra::VoxelSize), 9000, Near);
			float BestD = 1e12f;
			for (const EyeTerra::FPlace& Pl : Near)
			{
				const float D = FVector2D::Distance(FVector2D(Pl.Center), FVector2D(Me / EyeTerra::VoxelSize));
				if (Pl.Type == EyeTerra::EPlace::Front && D < BestD) { BestD = D; GFront = Pl; bFound = true; }
			}
			if (!bFound) { UE_LOG(LogTemp, Error, TEXT("EyeFrontTest: nessun fronte entro 4.5 km")); FPlatformMisc::RequestExit(false); TestStep = 99; break; }
			UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: fronte a %.0f m (%d,%d)"), BestD * EyeTerra::VoxelSize / 100.f, GFront.Center.X, GFront.Center.Y);
			// in fondo alle trincee, di lato: si vede tutta la terra di nessuno
			const FVector2D XY = EyeTerra::FrontShape::ToWorld(GFront, EyeTerra::FrontShape::HalfLen + 26.f, 4.f);
			P->Teleport(FVector(XY.X * EyeTerra::VoxelSize, XY.Y * EyeTerra::VoxelSize, (GFront.Ground + 3) * EyeTerra::VoxelSize));
		}
		if (bFound && P && W)
		{
			const FVector C(GFront.Center.X * EyeTerra::VoxelSize, GFront.Center.Y * EyeTerra::VoxelSize, GFront.Ground * EyeTerra::VoxelSize);
			// tenere i piedi per terra mentre il mondo si carica
			if (W->IsAreaReady(P->GetActorLocation(), 2) && TestTime < 8.f)
			{
				FVector F = P->GetActorLocation();
				F.Z = W->GroundZ(F) + 4.f;
				P->Teleport(F);
			}
			LookAt(C + FVector(0, 0, 150.f));
			if (AEyeFront* Fr = AEyeFront::Nearest(this, C))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: fronte acceso: %s (%d) contro %s (%d)"), *Fr->GetArmyName(0), Fr->CountAlive(0), *Fr->GetArmyName(1), Fr->CountAlive(1));
				TestStep = 121;
				TestTime = 0.f;
			}
			else if (TestTime > 40.f) { UE_LOG(LogTemp, Error, TEXT("EyeFrontTest: il fronte non si accende")); FPlatformMisc::RequestExit(false); TestStep = 99; }
		}
		break;
	}
	case 121:
	case 122:
	case 123:
	case 124:
	case 125:
	{
		AEyeFront* Fr = AEyeFront::Nearest(this, P ? P->GetActorLocation() : FVector::ZeroVector);
		if (!Fr || !P) { TestStep = 126; break; }
		const FVector High = Fr->LineCenter(0) + (Fr->LineCenter(0) - Fr->LineCenter(1)).GetSafeNormal2D() * 2200.f + FVector(0, 0, 1600.f);
		if (TestStep == 121)
		{
			LookAt(Fr->GetActorLocation() + FVector(0, 0, 150.f));
			if (TestTime > 7.f)
			{
				Shot(TEXT("EyeFront1"));
				UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: dopo 7 s: vivi %d / %d, morti %d / %d"), Fr->CountAlive(0), Fr->CountAlive(1), Fr->GetKills(1), Fr->GetKills(0));
				Fr->ForceAssault(0);
				TestStep = 122;
			}
		}
		else if (TestStep == 122)
		{
			LookAt(Fr->GetActorLocation() + FVector(0, 0, 150.f));
			if (TestTime > 12.f)
			{
				Shot(TEXT("EyeFront2"));
				UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: assalto in corso (%d): vivi %d / %d"), Fr->GetAssaulting(), Fr->CountAlive(0), Fr->CountAlive(1));
				TestStep = 123;
			}
		}
		else if (TestStep == 123)
		{
			// dall'alto, dietro una trincea: tenuto fermo in aria
			if (TestTime > 12.3f) { P->Teleport(High); LookAt(Fr->LineCenter(1)); }
			if (TestTime > 14.5f) { Shot(TEXT("EyeFront3")); TestStep = 124; }
		}
		else if (TestStep == 124)
		{
			// dentro la trincea, dietro i sacchetti, sul gradino
			if (TestTime > 14.8f && TestTime < 15.4f) { P->Teleport(Fr->SlotPoint(0, 5) + FVector(0, 0, 10.f)); }
			P->SetView((Fr->LineCenter(1) - Fr->LineCenter(0)).Rotation().Yaw, 2.f);
			if (TestTime > 17.5f)
			{
				Shot(TEXT("EyeFront4"));
				UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: dopo 17 s: vivi %d / %d, morti %d / %d"), Fr->CountAlive(0), Fr->CountAlive(1), Fr->GetKills(1), Fr->GetKills(0));
				TestStep = 125;
			}
		}
		else if (TestStep == 125 && TestTime > 18.f)
		{
			P->OpenMenu(EEyeMenu::Map);
			TestStep = 1251;
		}
		break;
	}
	case 1251:
		if (TestTime > 19.f) { Shot(TEXT("EyeFrontMap")); TestStep = 126; }
		break;
	case 126:
		if (TestTime > 20.f)
		{
			if (P) { P->CloseMenu(); }
			TestStep = 127;
		}
		break;
	case 127:
	case 128:
	{
		// i carri armati a blocchi: guardati da vicino, poi quanti ne restano
		AEyeFront* Fr = AEyeFront::Nearest(this, P ? P->GetActorLocation() : FVector::ZeroVector);
		AEyeVehicle* Tank = nullptr;
		float Best = 1e12f;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			if (!It->IsArmy() || !P) { continue; }
			const float D = FVector::Dist(It->GetActorLocation(), P->GetActorLocation());
			if (D < Best) { Best = D; Tank = *It; }
		}
		if (Tank && P)
		{
			const FVector TP = Tank->GetActorLocation();
			const FVector Back = (TP - Fr->LineCenter(Fr->LineCenter(0).Equals(TP, 1.f) ? 1 : 0)).GetSafeNormal2D();
			if (TestStep == 127 && TestTime < 23.f) { P->Teleport(TP + FVector(Back.Y, -Back.X, 0.f) * 900.f + FVector(0, 0, 450.f)); }
			LookAt(TP + FVector(0, 0, 120.f));
		}
		if (TestStep == 127 && TestTime > 25.f)
		{
			Shot(TEXT("EyeFrontTank"));
			UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: carri %d / %d (vicino a %.0f m)"), Fr ? Fr->CountTanks(0) : -1, Fr ? Fr->CountTanks(1) : -1, Best / 100.f);
			TestStep = 128;
		}
		else if (TestStep == 128 && TestTime > 45.f)
		{
			Shot(TEXT("EyeFrontTank2"));
			int32 Wrecks = 0;
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->IsWrecked()) { ++Wrecks; } }
			UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: dopo 45 s: vivi %d / %d, morti %d / %d, carri %d / %d, rottami %d"),
				Fr ? Fr->CountAlive(0) : -1, Fr ? Fr->CountAlive(1) : -1, Fr ? Fr->GetKills(1) : -1, Fr ? Fr->GetKills(0) : -1,
				Fr ? Fr->CountTanks(0) : -1, Fr ? Fr->CountTanks(1) : -1, Wrecks);
			UE_LOG(LogTemp, Display, TEXT("EyeFrontTest: fine"));
			FPlatformMisc::RequestExit(false);
			TestStep = 99;
		}
		break;
	}
	default:
		break;
	}
}

// ---------------------------------------------------------------------------
// (Claude di Simo) LA BASE SPAZIALE DEI MERCANTI: una per pianeta. Entrando in orbita libera compare davanti a te,
// a 3,3 km di quota e ~1,5 km di distanza; scendendo dall'orbita sparisce (le coordinate dell'orbita cambiano).
// ---------------------------------------------------------------------------

void AEyeTerraSpace::UpdateStation(const FVector& Cam)
{
	if (!bFree || FreeHere < 0 || !EyeTerra::InSystem(FreeHere))
	{
		if (Station)
		{
			Station->Destroy();
			Station = nullptr;
		}
		StationPlanet = -1;
		bOnStation = false;
		return;
	}
	if (Station && StationPlanet == FreeHere)
	{
		return;
	}
	if (Station) { Station->Destroy(); Station = nullptr; }
	// (Claude di Simo) SEMPRE NELLO STESSO POSTO per tutti (lo spazio libero e' uguale per tutti): sopra il centro della mappa
	// (la capitale), spostata di 1,5 km verso est. Il ponte resta piano, come la nave-casa
	const FVector Up = FVector::UpVector;
	const FVector Fwd = FVector::ForwardVector;
	const double Ang = 150000.0 / FMath::Max(FreeR, 1.0);
	const FVector Dir = (Up * (float)FMath::Cos(Ang) + Fwd * (float)FMath::Sin(Ang)).GetSafeNormal();
	const FVector At = FreeCenter + Dir * (float)(FreeR + 330000.0);
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Station = GetWorld()->SpawnActor<AEyeSpaceStation>(AEyeSpaceStation::StaticClass(), FTransform(At), SP);
	if (Station)
	{
		Station->Setup(FreeHere, At);
		StationPlanet = FreeHere;
	}
}

void AEyeTerraSpace::LandOnStation(AEyeSurvivor* P, AEyeWingShip* Wing)
{
	if (!P || !Station) { return; }
	const FVector Feet = Station->GetPad() + FVector(0, 0, 5.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(Wing ? Wing->GetPos() : P->GetActorLocation() + FVector(0, 0, 150.f), Feet + FVector(0, 0, 40.f), FLinearColor(0.3f, 1.f, 0.45f), 9000.f, 4.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("whistle"), 0.7f, 1.2f); }
	P->Teleport(Feet);
	P->SetView(YawTo(Feet, Station->GetHallDoor()), 0.f);
	const float Pr = AEyeSpaceStation::PriceScale(Station->GetPlanet());
	P->ShowMessage(FString::Printf(TEXT("BENVENUTO ALLA BASE SPAZIALE DI %s. PREZZI %s. (F SULLA PIAZZOLA: RIPARTI)"), *EyeTerra::BodyName(Station->GetPlanet()),
		Pr < 0.95f ? TEXT("BASSI") : (Pr > 1.1f ? TEXT("ALTI") : TEXT("NELLA MEDIA"))), 5.f, true);
	Boarded.Reset();
	BoardedFromWing = Wing;
	TouchdownFrame=GFrameCounter;
	bOnStation = true;
	HintTimer = Time + 3.f;
}

// -EyeStationTest: in navetta a 5,6 km (si entra in orbita libera, nasce la base), la navetta accanto alla base, F: si scende
// sulla piazzola (foto), nella sala davanti al mercante spaziale (foto), il suo menu (foto), una riparazione comprata, si riparte.
void AEyeTerraSpace::UpdateStationTest(float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	T += Dt;
	AEyeSurvivor* Me = GetPlayer();
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!Me || !Base) { return; }
	AEyeWingShip* W = AEyeWingShip::Mine(this);
	if (Step == 0 && T > 20.f)
	{
		W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 560000.f));
		if (W) { W->SitDownPublic(Me); }
		Step = 1;
	}
	else if (Step == 1 && T > 27.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: orbita libera %d, base %s (pianeta %d, mercanti %d)"), bFree ? 1 : 0, Station ? TEXT("SI") : TEXT("NO"),
			Station ? Station->GetPlanet() : -1, Station ? Station->NumTraders() : 0);
		if (!Station || !W) { UE_LOG(LogTemp, Display, TEXT("EyeStationTest: fine (niente base)")); FGenericPlatformMisc::RequestExit(false); Step = 99; return; }
		AEyeWingShip::DebugCall(Me, Station->GetCenter() + FVector(-2500.f, 0.f, 1500.f));
		FScreenshotRequest::RequestScreenshot(TEXT("EyeStation_0"), true, false);
		Step = 2;
	}
	else if (Step == 2 && T > 29.f && W)
	{
		W->DebugStandUp(Me);
		Step = 3;
	}
	else if (Step == 3 && T > 31.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: sceso, sulla base %d, a %.0f cm dalla piazzola"), Station && Station->ContainsFeet(Me->GetActorLocation()) ? 1 : 0,
			Station ? FVector::Dist(Me->GetActorLocation(), Station->GetPad()) : -1.f);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeStation_1"), true, false);
		Step = 4;
	}
	else if (Step == 4 && T > 33.f && Station)
	{
		float Yaw = 0.f;
		Me->Teleport(Station->GetShopSpot(3, Yaw) + FVector(0, 0, 5.f));
		Me->SetView(Yaw, -8.f);
		Step = 5;
	}
	else if (Step == 5 && T > 36.f && Station)
	{
		AEyeTerraEnemy* Tr = Station->GetTrader(3);
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: nella sala, mercante a %.0f cm, piedi a quota base %.0f cm"), Tr ? FVector::Dist(Tr->GetActorLocation(), Me->GetActorLocation()) : -1.f,
			Me->GetActorLocation().Z - Station->GetCenter().Z);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeStation_2"), true, false);
		Step = 6;
	}
	else if (Step == 6 && T > 38.f && Station)
	{
		AEyeTerraEnemy* Tr = Station->GetTrader(3);
		Base->DamageShip(30.f, Base->GetShipCenter());
		const float Before = Base->GetShipHull();
		Me->GetInv().Add(EyeItems::Teeth, 200);
		TArray<EyeItems::FOffer> Offers;
		EyeItems::TraderOffers(5, Offers, AEyeSpaceStation::TraderPriceScale(Tr));
		const int32 Money = Me->GetInv().Get(EyeItems::Teeth);
		const bool bOk = Offers.Num() > 0 && Me->Buy(Offers[0]);
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: prezzi x%.2f, riparazione %s: scafo %.0f -> %.0f, denti %d -> %d"), AEyeSpaceStation::TraderPriceScale(Tr), bOk ? TEXT("OK") : TEXT("NO"),
			Before, Base->GetShipHull(), Money, Me->GetInv().Get(EyeItems::Teeth));
		if (Tr) { Me->OpenMenu(EEyeMenu::Trade, Tr); }
		Step = 7;
	}
	else if (Step == 7 && T > 40.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeStation_3"), true, false);
		Step = 8;
	}
	else if (Step == 8 && T > 42.f && Station)
	{
		Me->CloseMenu();
		Me->Teleport(Station->GetPad() + FVector(0, 0, 5.f));
		Step = 9;
	}
	else if (Step == 9 && T > 43.f)
	{
		ReturnHome(Me);
		Step = 10;
	}
	else if (Step == 10 && T > 46.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: ripartito, in navetta %d"), AEyeWingShip::PilotedBy(Me) ? 1 : 0);
		UE_LOG(LogTemp, Display, TEXT("EyeStationTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
		Step = 99;
	}
}

// ---------------------------------------------------------------------------
// (Claude di Simo) LE CORAZZATE ESPLORABILI: l'interno (AEyeSpacePirateShip, modo corazzata) nasce dentro lo scafo
// della corazzata del cielo (Terra/EyeSkyWar, ferma perche' ci sei vicino) e si cammina come le navi pirata.
// ---------------------------------------------------------------------------

bool AEyeTerraSpace::BoardCapital(AEyeSurvivor* P, AEyeWingShip* Wing, int32 Cap)
{
	// (Claude di Manu) NIENTE PIU' SCATOLA CHIUSA: ci si posa sulla PISTA sul tetto della sovrastruttura dell'incrociatore
	// (la navetta si appoggia li', tu scendi accanto). Dalla botola nell'angolo si scende nell'hangar; dal portellone
	// di poppa si esce a piedi sul dorso. Se l'incrociatore si sta ancora raddrizzando, aspetta un attimo.
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!P || !SW || Cap < 0) { return false; }
	AEyeSpacePirateShip* In = EnsureCapitalDeck(Cap);
	if (!In)
	{
		P->ShowMessage(TEXT("Ponte in allineamento   |   [F] Riprova"), 3.f, true);
		return false;
	}
	const FVector Pad = In->GetRoofPoint(14.5f, 15.f);
	const FVector Feet = In->GetRoofPoint(14.5f, 24.f) + FVector(0, 0, 5.f);
	if (Wing)
	{
		// la navetta si posa sulla pista (si vede: polvere, scossa, il rumore dei pattini)
		Wing->Tags.AddUnique(TEXT("DeckParked"));
        Wing->ParkAt(Pad + FVector(0.f, 0.f, 300.f), 0.f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Pad, 6, 400.f, FLinearColor(0.5f, 0.5f, 0.52f), 3.f, 60.f); }
		AEyeSurvivor::Shake(this, Pad, 0.4f, 6000.f);
	}
	else if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(P->GetActorLocation() + FVector(0, 0, 150.f), Feet + FVector(0, 0, 40.f), FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("metal_break"), 0.5f, 1.4f); }
	P->Teleport(Feet);
	P->SetView(180.f, -10.f);
	P->ShowMessage(FString::Printf(TEXT("PISTA DI %s. SCALA NELL'ANGOLO DELLA H. CERCHIO AZZURRO: LA BOTOLA PER LO SCAFO. F: RIENTRA"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap))), 6.f, true);
	In->OnBoarded();
	Boarded = In;
	BoardedFromWing = Wing;
	TouchdownFrame=GFrameCounter;
	HintTimer = Time + 6.f;
	return true;
}

// (Claude di Manu) la sovrastruttura (l'interno) sul dorso dell'incrociatore Cap: c'e' gia', o nasce ora se lo scafo e' dritto
AEyeSpacePirateShip* AEyeTerraSpace::EnsureCapitalDeck(int32 Cap)
{
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!SW || Cap < 0) { return nullptr; }
	for (AEyeSpacePirateShip* Pi : Pirates)
	{
		if (IsValid(Pi) && !Pi->IsSinking() && Pi->IsCapital() && Pi->GetCapitalIndex() == Cap) { return Pi; }
	}
	FVector Floor;
	// 120 x 30 celle (60 x 15 m), tetto con la ringhiera a 5 m
	if (!SW->MakeDeck(Cap, 60.5f * VoxelSize, 15.5f * VoxelSize, 11.f * VoxelSize, Floor)) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeSpacePirateShip* In = GetWorld()->SpawnActor<AEyeSpacePirateShip>(AEyeSpacePirateShip::StaticClass(), FTransform(Floor), SP);
	if (!In) { SW->ClearDeck(Cap); return nullptr; }
	In->SetupCapital(Floor, SW->GetCapitalSide(Cap), Cap);
	Pirates.Add(In);
	UE_LOG(LogTemp, Display, TEXT("EyeCapitalDeck: sovrastruttura su %s"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap)));
	return In;
}

void AEyeTerraSpace::UpdateCapitalDecks(float Dt)
{
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	AEyeSurvivor* P = GetPlayer();
	if (!SW || !P) { return; }
	const AEyeWingShip* W = AEyeWingShip::PilotedBy(P);
	const FVector Me = W ? W->GetPos() : P->GetActorLocation();
	for (int32 Cap = 0; Cap < SW->NumCapitals(); ++Cap)
	{
		AEyeSpacePirateShip* In = nullptr;
		for (AEyeSpacePirateShip* Pi : Pirates) { if (IsValid(Pi) && Pi->IsCapital() && Pi->GetCapitalIndex() == Cap) { In = Pi; break; } }
		const float D = FVector::Dist(Me, SW->GetCapitalCenter(Cap));
		if (In) { SW->SetRoofHatch(Cap, In->IsSinking() ? FVector::ZeroVector : In->GetRoofPoint(24.5f, 24.5f) + FVector(0, 0, 5.f)); }   // (Claude di Simo) la botola segue la pista
		if (In && In->IsSinking()) { continue; }   // precipita con l'incrociatore (la sovrastruttura se ne va con lui)
		if (!In && D < 250000.f && SW->IsDeckReady(Cap)) { EnsureCapitalDeck(Cap); continue; }
		// lontano (e non ci sei sopra): la sovrastruttura si toglie e lo scafo torna intero
		if (In && D > 420000.f && Boarded.Get() != In && !In->ContainsFeet(P->GetActorLocation()))
		{
			In->Destroy();
			SW->ClearDeck(Cap);
		}
		else if (!In && SW->HasDeck(Cap) && !SW->IsCapitalSinking(Cap)) { SW->ClearDeck(Cap); }
	}
}

// -EyeCorazzataTest: in navetta in cielo, la corazzata piu' vicina si ferma, la navetta accanto allo scafo, F: nell'hangar (foto),
// nella sala del reattore (foto), in plancia (foto), colpi al reattore finche' si rompe, F: fuori, la corazzata esplode (foto).
static void DeckCheck(const FString& Report)
{
    FFileHelper::SaveStringToFile(Report+LINE_TERMINATOR,*(FPaths::ProjectSavedDir()/TEXT("ProvaPonte.txt")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
}

void AEyeTerraSpace::UpdateCapitalTest(float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static int32 Cap = -1;
	static FVector C0Seen = FVector::ZeroVector;
	T += Dt;
	AEyeSurvivor* Me = GetPlayer();
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!Me || !SW) { return; }
	AEyeWingShip* W = AEyeWingShip::Mine(this);
	AEyeSpacePirateShip* In = nullptr;
	for (AEyeSpacePirateShip* Pi : Pirates) { if (IsValid(Pi) && Pi->IsCapital() && Pi->GetCapitalIndex()==Cap) { In = Pi; } }
	if (T>85.f && Step!=99)
    {
        UE_LOG(LogTemp,Error,TEXT("EyeCapitalTest: timeout fase %d"),Step);
        FGenericPlatformMisc::RequestExit(false);
        Step=99;
        return;
    }
    if (Step == 0 && T > 20.f)
    {
        W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 40000.f));
		if (W) { W->SitDownPublic(Me); }
		Step = 1;
	}
	else if (Step == 1 && T > 25.f && W)
	{
		Cap = SW->FindCapitalNear(Me->GetActorLocation(), 1e9f);
		const FVector C0 = SW->GetCapitalCenter(Cap);
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: corazzata %d a %.0f m"), Cap, FVector::Dist(C0, Me->GetActorLocation()) / 100.f);
		if (Cap < 0) { UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: fine (nessuna corazzata)")); FGenericPlatformMisc::RequestExit(false); Step = 99; return; }
		C0Seen = C0;
		AEyeWingShip::DebugCall(Me, C0 + FVector(0.f, 0.f, 9000.f));
		Step = 2;
	}
	else if (Step == 2 && T > 29.f && W)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: dopo 4 s la corazzata si e' mossa di %.0f cm (ferma = 0), navetta vicina allo scafo %d"), FVector::Dist(SW->GetCapitalCenter(Cap), C0Seen), SW->FindCapitalNear(W->GetPos(), 15000.f));
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCapital_0"), true, false);
		Step = 3;
	}
	else if (Step == 3 && T > 31.f && W)
	{
		W->DebugKey(TEXT('L'),Me);
		Step = 4;
	}
	else if (Step == 4 && T > 34.f)
	{
		if (AEyeVoxelWorld* Map=AEyeVoxelWorld::Get(this); Map && In)
        {
            auto WalkTest=[&](AEyeSpacePirateShip* Vessel,bool Roof)
            {
            const FVector Offset=Vessel->GetFrameOffset();
            Map->BeginShipFrame(&Vessel->GetCells());
            int32 Passed=0;
            for (float Lane:{3.75f,6.f,8.25f})
            for (int32 Direction:{-1,1})
            {
                const FVector High=(Roof ? Vessel->GetRoofPoint(28.f,Lane) : Vessel->ToWorld(FVector(76,Lane+12,Vessel->DeckZ)))-Offset;
                const FVector Low=(Roof ? Vessel->ToWorld(FVector(7.5,Lane,Vessel->DeckZ)) : Vessel->ToWorld(FVector(92,Lane+12,3)))-Offset;
                const FVector End=Direction>0?High:Low;
                FVector At=(Direction>0?Low:High)+FVector(0,0,.01);
                FEyeMoveResult State;
                State.bGround=true;
                FVector Speed(0);
                for (int32 Frame=0;Frame<360;++Frame)
                {
                    Speed.X=FMath::Clamp((End.X-At.X)*60.,-325.,325.);
                    Speed.Z-=1800./60.;
                    Map->MoveBox(At,Speed,FVector(28,28,176),1.f/60,State.bGround?52.f:0.f,State);
                }
                if (FVector::Dist(At,End)<2) { ++Passed; }
            }
            Map->EndShipFrame();
            DeckCheck(FString::Printf(TEXT("%s Stairs=%d/6 Soldiers=%d Pirates=%d"),Roof?TEXT("Capital"):TEXT("Orbital"),Passed,Vessel->CrewAlive(),Vessel->GetCrewAt(0)?1:0));
            };
            // (la scala del tetto di Astra non c'e': il ponte e' quello di Simo, si prova con -EyeClimbTest)
            for (int32 Sign:{-1,1})
            {
                if (auto* Check=GetWorld()->SpawnActor<AEyeSpacePirateShip>())
                {
                    Check->Setup(Sign,Sign,Me->GetActorLocation()+FVector(0,0,50000),111,true);
                    WalkTest(Check,false);
                    Check->Destroy();
                }
            }
        }
        DeckCheck(FString::Printf(TEXT("Deck=%d OnBoard=%d Crew=%d"),Cap,In && In->ContainsFeet(Me->GetActorLocation()) && !Me->IsRiding()?1:0,In?In->CrewAlive():0));
        UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: dentro %d, a bordo %d, equipaggio %d"), In ? 1 : 0, In && In->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, In ? In->CrewAlive() : -1);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCapital_1"), true, false);
		Step = 5;
	}
	else if (Step == 5 && T > 36.f && In)
	{
		Me->Teleport(In->DeckPoint(53.5f, 15.f) + FVector(0, 0, 5.f));
		Me->SetView(0.f, 5.f);
		Step = 6;
	}
	else if (Step == 6 && T > 39.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCapital_2"), true, false);
		Step = 7;
	}
	else if (Step == 7 && T > 41.f && In)
	{
		Me->Teleport(In->DeckPoint(95.5f, 15.f) + FVector(0, 0, 5.f));
		Me->SetView(0.f, 0.f);
		Step = 8;
	}
	else if (Step == 8 && T > 44.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCapital_3"), true, false);
		Step = 9;
	}
	else if (Step == 9 && T > 46.f && In && FParse::Param(FCommandLine::Get(), TEXT("EyeCommandTest")))
	{
		// (Claude di Simo) -EyeCommandTest: dalla poltrona si guida la corazzata, bordata, poi si lascia il comando
		Me->Teleport(In->GetCaptainSeat());
		SW->TakeCommand(Cap, Me);
		C0Seen = SW->GetCapitalCenter(Cap);
		SW->DebugCommandInput(1.f, 1.f, false);
		Step = 50;
	}
	else if (Step == 50 && T > 58.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCommandTest: al comando %d, la corazzata ha fatto %.0f m"), SW->IsCommanding(Me) ? 1 : 0, FVector::Dist(SW->GetCapitalCenter(Cap), C0Seen) / 100.f);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCommand_1"), true, false);
		SW->DebugCommandInput(0.f, 0.f, true);
		Step = 51;
	}
	else if (Step == 51 && T > 58.6f)
	{
		SW->DebugCommandInput(0.f, 0.f, false);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCommand_2"), true, false);
		Step = 52;
	}
	else if (Step == 52 && T > 61.f && In)
	{
		SW->LeaveCommand();
		UE_LOG(LogTemp, Display, TEXT("EyeCommandTest: lasciato il comando, a bordo %d, dalla poltrona %.0f cm, interno-scafo %.0f m"), In->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, FVector::Dist(Me->GetActorLocation(), In->GetCaptainSeat()), FVector::Dist(In->GetCenter(), SW->GetCapitalCenter(Cap)) / 100.f);
		Step = 53;
	}
	else if (Step == 53 && T > 64.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCommand_3"), true, false);
		Step = 13;
	}
	else if (Step == 9 && T > 46.f && In)
	{
		Me->Teleport(In->DeckPoint(53.5f, 15.f) + FVector(0, 0, 5.f));
		int32 Shots = 0;
		for (; Shots < 60 && !In->IsBreached(); ++Shots) { In->TakeHit(In->GetReactorPoint() + FVector(-70.f, 0.f, FMath::FRandRange(-80.f, 80.f)), 40.f, 0.f, Me); }
		DeckCheck(In->IsBreached()?TEXT("Reactor=1"):TEXT("Reactor=0"));
        UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: reattore rotto %d dopo %d colpi"), In->IsBreached() ? 1 : 0, Shots);
		Step = 10;
	}
	else if (Step == 10 && T > 49.f)
	{
		ReturnHome(Me);   // come F
		Step = 11;
	}
	else if (Step == 11 && T > 52.f)
	{
		DeckCheck(AEyeWingShip::PilotedBy(Me)?TEXT("Return=1"):TEXT("Return=0"));
        UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: fuori, in navetta %d"), AEyeWingShip::PilotedBy(Me) ? 1 : 0);
		Step = 12;
	}
	else if (Step == 12 && T > 70.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: dopo il reattore: corazzata in caduta %d, interno %d"), SW->IsCapitalSinking(Cap) ? 1 : 0, In ? 1 : 0);
		FScreenshotRequest::RequestScreenshot(TEXT("EyeCapital_4"), true, false);
		Step = 13;
	}
	else if (Step == 13 && T > 73.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
		Step = 99;
	}
}
