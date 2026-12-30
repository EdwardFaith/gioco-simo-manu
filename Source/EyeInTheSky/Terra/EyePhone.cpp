// EYE IN THE SKY - FASE C: il telefono (le mete) e lo zaino perso. Vedi EyePhone.h.
#include "Terra/EyePhone.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeSfx.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	AEyeSurvivor* LocalSurvivor(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}

	int32 PlayerIdOf(const APawn* P)
	{
		return P && P->GetPlayerState() ? P->GetPlayerState()->GetPlayerId() : -1;
	}
}

// ----------------------------------------------------------------------
// Lo zaino perso
// ----------------------------------------------------------------------
AEyeGrave::AEyeGrave()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Bag = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bag"));
	Bag->SetupAttachment(RootComponent);
	Bag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(RootComponent);
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);
	Beam->bNeverDistanceCull = true;
}

AEyeGrave* AEyeGrave::Find(const UObject* Ctx)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	for (TActorIterator<AEyeGrave> It(W); It; ++It)
	{
		if (!It->IsActorBeingDestroyed()) { return *It; }
	}
	return nullptr;
}

int32 AEyeGrave::CountItems() const
{
	int32 N = 0;
	for (int32 i = 0; i < EyeItems::Num; ++i) { N += Inv.Count[i]; }
	return N;
}

FString AEyeGrave::Describe() const
{
	TArray<EyeItems::FStack> S;
	for (int32 i = 0; i < EyeItems::Num; ++i)
	{
		if (Inv.Count[i] > 0) { S.Add({ i, Inv.Count[i] }); }
	}
	return EyeItems::Describe(S);
}

AEyeGrave* AEyeGrave::Drop(AEyeSurvivor* P)
{
	if (!P || !P->GetWorld() || EyeStory::Active()) { return nullptr; }   // (Claude di Manu) in campagna non hai uno zaino: niente borsa e niente faro
	EyeItems::FInventory& Pack = P->GetInv();
	int32 Have = 0;
	for (int32 i = 0; i < EyeItems::Num; ++i) { Have += Pack.Count[i]; }
	bool bOldLost = false;
	if (AEyeGrave* Old = Find(P))
	{
		bOldLost = Old->CountItems() > 0;
		Old->Destroy();
	}
	if (Have == 0)
	{
		return nullptr;
	}
	// dove sei morto; se sotto c'e' il suolo vicino, la borsa ci cade sopra
	FVector At = P->GetActorLocation();
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P))
	{
		if (!W->IsSuspended())
		{
			const float G = W->GroundZ(At);
			if (G > At.Z - 3000.f && G < At.Z + 200.f) { At.Z = G; }
		}
	}
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeGrave* G = P->GetWorld()->SpawnActor<AEyeGrave>(AEyeGrave::StaticClass(), FTransform(At), SP);
	if (!G) { return nullptr; }
	G->Inv = Pack;
	for (int32 i = 0; i < EyeItems::Num; ++i) { Pack.Count[i] = 0; }
	G->Bag->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	G->Bag->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	G->Bag->SetRelativeScale3D(FVector(0.7f, 0.5f, 0.8f));
	EyeAssets::Smooth(G->Bag, 9.f);
	G->Bag->SetRelativeLocation(FVector(0, 0, 40.f));
	G->Bag->SetCustomPrimitiveDataVector4(0, FVector4(0.55f, 0.12f, 0.08f, 0.6f));
	if (UStaticMesh* M = EyeAssets::CloseBody(TEXT("OGG_Medica")))   // (Claude di Manu) una borsa vera al posto del cubo
	{
		G->Bag->SetStaticMesh(M);
		G->Bag->SetMaterial(0, nullptr);
		G->Bag->SetRelativeScale3D(FVector(2.6f));
		G->Bag->SetRelativeLocation(FVector(0, 0, 26.f));
	}
	G->Beam->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
	G->Beam->SetRelativeScale3D(FVector(0.35f, 0.35f, 5.f));
	G->Beam->SetRelativeLocation(FVector(0, 0, 250.f));
	EyeAssets::ApplyNeon(G->Beam, FLinearColor(1.f, 0.35f, 0.15f), 6.f);
	UE_LOG(LogTemp, Display, TEXT("EyeGrave: zaino perso a %s (%d cose, vecchio perso %d)"), *At.ToCompactString(), Have, bOldLost ? 1 : 0);
	return G;
}

void AEyeGrave::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	FullWarn -= DeltaSeconds;
	Bag->SetRelativeRotation(FRotator(0.f, Age * 40.f, 0.f));
	AEyeSurvivor* P = LocalSurvivor(this);
	if (!P || P->IsDead() || Age < 1.5f)
	{
		return;
	}
	if (FVector::Dist(P->GetActorLocation(), GetActorLocation()) > 320.f)
	{
		return;
	}
	// ci passi accanto: riprendi quello che ci sta nello zaino
	EyeItems::FInventory& Pack = P->GetInv();
	int32 Took = 0;
	for (int32 i = 0; i < EyeItems::Num; ++i)
	{
		if (Inv.Count[i] <= 0) { continue; }
		const int32 N = Pack.Add(i, Inv.Count[i]);
		Inv.Count[i] -= N;
		Took += N;
	}
	if (CountItems() == 0)
	{
		P->ShowMessage(TEXT("HAI RIPRESO IL TUO ZAINO"), 3.f, true);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("coins"), 0.8f, 0.9f); }
		UE_LOG(LogTemp, Display, TEXT("EyeGrave: zaino ripreso"));
		Destroy();
	}
	else if (FullWarn <= 0.f)
	{
		FullWarn = 4.f;
		P->ShowMessage(Took > 0 ? TEXT("ZAINO PIENO: UNA PARTE RESTA NELLA BORSA") : TEXT("ZAINO PIENO: NON CI STA NIENTE"), 2.5f, false);
	}
}

// ----------------------------------------------------------------------
// Le mete del telefono
// ----------------------------------------------------------------------
namespace EyePhone
{
	FString Distance(float Uu)
	{
		const float M = Uu / 100.f;
		if (M < 1000.f) { return FString::Printf(TEXT("%d m"), FMath::RoundToInt(M)); }
		return FString::Printf(TEXT("%.1f km"), M / 1000.f).Replace(TEXT("."), TEXT(","));
	}

	void List(const AEyeSurvivor* P, TArray<FDest>& Out)
	{
		Out.Reset();
		if (!P) { return; }
		const FVector Me = P->GetActorLocation();
		auto Add = [&](EKind K, int32 Id, const FString& Name, const FVector& At, const FLinearColor& C)
		{
			FDest D;
			D.Kind = K;
			D.Id = Id;
			D.Name = Name;
			D.Where = At;
			D.bWhere = true;
			D.Info = Distance(FVector::Dist(Me, At));
			D.Color = C;
			Out.Add(D);
		};
		// le navi
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(P))
		{
			if (B->GetShipCells().Num() > 0) { Add(EKind::HomeShip, -1, TEXT("NAVE-CASA"), B->GetShipCenter(), FLinearColor(0.4f, 0.8f, 1.f)); }
		}
		if (const AEyeWingShip* WS = AEyeWingShip::Mine(P))
		{
			Add(EKind::MyShip, -1, TEXT("LA MIA NAVE"), WS->GetActorLocation(), FLinearColor(0.4f, 0.8f, 1.f));
		}
		// (Claude di Simo) la barca e il sottomarino della tua fazione, se sono in zona
		for (TActorIterator<AEyeVehicle> It(P->GetWorld()); It; ++It)
		{
			if (!It->IsNaval() || It->IsWrecked() || It->HasDriver() || It->GetMechFaction() != (int32)P->GetFaction()) { continue; }
			Add(EKind::Naval, It->IsSub() ? 1 : 0, It->IsSub() ? TEXT("SOTTOMARINO") : TEXT("BARCA"), It->GetActorLocation(), FLinearColor(0.3f, 0.85f, 1.f));
		}
		// lo zaino perso
		if (const AEyeGrave* G = AEyeGrave::Find(P))
		{
			Add(EKind::Bag, -1, TEXT("ZAINO PERSO"), G->GetActorLocation(), FLinearColor(1.f, 0.45f, 0.2f));
		}
		// gli amici della tua fazione (dalla rete) e le loro navi
		for (TActorIterator<AEyeSurvivor> It(P->GetWorld()); It; ++It)
		{
			if (*It == P || !It->IsRemoteCopy() || It->GetFaction() != P->GetFaction()) { continue; }
			Add(EKind::Friend, PlayerIdOf(*It), EyeNet::NameOf(*It), It->GetActorLocation(), EyeFaction::Color(P->GetFaction()));
			if (It->IsDead()) { Out.Last().Info += TEXT("  (MORTO)"); }
		}
		for (TActorIterator<AEyeWingShip> It(P->GetWorld()); It; ++It)
		{
			if (*It == AEyeWingShip::Mine(P) || It->IsActorBeingDestroyed()) { continue; }
			FString Who = TEXT("UN AMICO");
			for (TActorIterator<AEyeSurvivor> S(P->GetWorld()); S; ++S)
			{
				if (PlayerIdOf(*S) == It->GetOwnerId()) { Who = EyeNet::NameOf(*S); break; }
			}
			Add(EKind::FriendShip, It->GetOwnerId(), FString::Printf(TEXT("NAVE DI %s"), *Who), It->GetActorLocation(), FLinearColor(0.5f, 0.9f, 0.9f));
		}
		// i pianeti del sistema (in ordine di orbita): per andarci si sale in orbita e si tiene J
		const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(P);
		const int32 Here = EyeTerra::PlanetAtWorld(Me.X);
		TArray<int32> Order;
		for (int32 j = 0; j < EyeTerra::SystemCount; ++j) { if (j != Here) { Order.Add(j); } }
		Order.Sort([](int32 A, int32 B) { return EyeTerra::Planet(A).OrbitRadius < EyeTerra::Planet(B).OrbitRadius; });
		// (Claude di Simo) e prima di tutti le lune di questo pianeta: sono li' accanto
		TArray<int32> Moons;
		for (int32 b = EyeTerra::SystemCount; b < EyeTerra::BodyCount; ++b) { if (b != Here && !EyeTerra::IsMoonGone(b) && EyeTerra::MoonParent(b) == EyeTerra::MoonParent(Here)) { Moons.Add(b); } }
		Order.Insert(Moons, 0);
		for (int32 j : Order)
		{
			FDest D;
			D.Kind = EKind::Planet;
			D.Id = j;
			D.Name = EyeTerra::Planet(j).Name;
			D.Info = Sp && EyeTerra::InSystem(Here) ? FString::Printf(TEXT("VIAGGIO %d s"), FMath::RoundToInt(Sp->VoyageSeconds(Here, j))) : FString(TEXT("PIANETA"));
			if (EyeTerra::IsMoon(j)) { D.Info = TEXT("LUNA, ") + D.Info; }
			D.Color = EyeTerra::Planet(j).Color;
			Out.Add(D);
		}
	}

	bool Resolve(const AEyeSurvivor* P, EKind Kind, int32 Id, FDest& Out)
	{
		if (Kind == EKind::None) { return false; }
		TArray<FDest> All;
		List(P, All);
		for (const FDest& D : All)
		{
			if (D.Kind == Kind && D.Id == Id) { Out = D; return true; }
		}
		return false;
	}

	bool Current(const UObject* Ctx, FDest& Out)
	{
		const AEyeSurvivor* P = LocalSurvivor(Ctx);
		return P && Resolve(P, (EKind)P->GetPhoneKind(), P->GetPhoneId(), Out);
	}

	int32 TargetPlanet(const UObject* Ctx)
	{
		const AEyeSurvivor* P = LocalSurvivor(Ctx);
		return P && (EKind)P->GetPhoneKind() == EKind::Planet ? P->GetPhoneId() : -1;
	}
}
