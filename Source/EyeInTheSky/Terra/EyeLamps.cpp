// EYE IN THE SKY - (Claude di Manu) Le lampade che fanno luce davvero: vedi Terra/EyeLamps.h.
#include "Terra/EyeLamps.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Net/EyeNet.h"
#include "Terra/EyeSurvivor.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "UObject/UObjectIterator.h"

using namespace EyeTerra;

int32 AEyeLamps::MaxLights = 32;

namespace
{
	/** Quanta luce manda un blocco acceso (0: brilla e basta). */
	float LampPower(uint8 T)
	{
		switch (T & 0x7F)
		{
		case Lamp: return 1.f;
		case LampShade: return 0.8f;
		case NeonRed: case NeonGreen: case NeonPink: case NeonCyan: return 0.75f;
		case Ember: return 0.7f;
		case ConsoleLit: case Crystal: return 0.35f;
		case WindowLit: return 0.3f;
		case ScreenBlue: case ScreenPink: return 0.3f;
		case FungusGlow: case JellyGlow: case EggGlow: case ToxicGoo: return 0.25f;
		case Vein: return 0.18f;
		default: return 0.f;
		}
	}
	const FIntVector Six[6] = { FIntVector(0, 0, -1), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1) };
	constexpr int32 Reach = 3;              // sezioni da 16 m attorno a chi guarda
	constexpr float Far = 5200.f;
}

AEyeLamps::AEyeLamps()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AEyeLamps::Ensure(const UObject* Ctx)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || !W->IsGameWorld()) { return; }
	for (TActorIterator<AEyeLamps> It(W); It; ++It) { return; }
	W->SpawnActor<AEyeLamps>();
}

bool AEyeLamps::AllShadows()
{
	static IConsoleVariable* Mega = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MegaLights.EnableForProject"));
	static IConsoleVariable* Rays = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RayTracing.Enable"));
	return Mega && Mega->GetInt() != 0 && GRHISupportsRayTracing && (!Rays || Rays->GetInt() != 0);
}

void AEyeLamps::Scan(const FVector& Eye)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FIntVector V = AEyeVoxelWorld::ToVoxel(Eye);
	const FIntVector C(FMath::FloorToInt(V.X / 32.f), FMath::FloorToInt(V.Y / 32.f), FMath::FloorToInt(V.Z / 32.f));
	// la sezione da guardare: quella mai vista piu' vicina, se no quella controllata da piu' tempo
	FIntVector Pick(0);
	float Best = 1e20f;
	for (int32 x = -Reach; x <= Reach; ++x) for (int32 y = -Reach; y <= Reach; ++y) for (int32 z = -2; z <= 2; ++z)
	{
		const FIntVector K = C + FIntVector(x, y, z);
		if (K.Z < 0 || K.Z >= SectionsPerColumn) { continue; }
		const FSec* S = Cache.Find(K);
		const float D = float(x * x + y * y + z * z);
		const float Key = S ? 1000.f + S->Checked * 10.f + D : D;
		if (Key < Best) { Best = Key; Pick = K; }
	}
	if (Best >= 1e19f) { return; }
	TArray<FEyeLamp> Found;
	if (!W->CollectLamps(Pick, &LampPower, Found)) { return; }   // non ancora caricata
	FSec& S = Cache.FindOrAdd(Pick);
	S.Lamps = MoveTemp(Found);
	S.Checked = Time;
	if (Cache.Num() > 900)
	{
		for (auto It = Cache.CreateIterator(); It; ++It) { if (FMath::Abs(It.Key().X - C.X) > Reach + 2 || FMath::Abs(It.Key().Y - C.Y) > Reach + 2) { It.RemoveCurrent(); } }
	}
}

void AEyeLamps::Rank(const FVector& Eye, const FVector& Look)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FIntVector V = AEyeVoxelWorld::ToVoxel(Eye);
	const FIntVector C(FMath::FloorToInt(V.X / 32.f), FMath::FloorToInt(V.Y / 32.f), FMath::FloorToInt(V.Z / 32.f));
	struct FCand { const FEyeLamp* L; float Score; };
	TArray<FCand> All;
	for (const TPair<FIntVector, FSec>& P : Cache)
	{
		if (FMath::Abs(P.Key.X - C.X) > Reach + 1 || FMath::Abs(P.Key.Y - C.Y) > Reach + 1) { continue; }
		for (const FEyeLamp& L : P.Value.Lamps)
		{
			const FVector To = L.At - Eye;
			const float D = To.Size();
			if (D > Far) { continue; }
			// conta la forza, la distanza e se e' davanti; quelle gia' accese hanno un po' di vantaggio (niente lampeggi)
			float Sc = L.Power / (1.f + FMath::Square(D / 1400.f));
			if (D > 900.f && FVector::DotProduct(To / D, Look) < -0.2f) { Sc *= 0.35f; }
			for (const FSlot& S : Slots) { if (S.bUsed && S.Lamp.Voxel == L.Voxel) { Sc *= 1.5f; break; } }
			All.Add({ &L, Sc });
		}
	}
	All.Sort([](const FCand& A, const FCand& B) { return A.Score > B.Score; });
	const int32 N = FMath::Min(All.Num(), MaxLights);
	TSet<FIntVector> Want;
	for (int32 i = 0; i < N; ++i) { Want.Add(All[i].L->Voxel); }
	for (FSlot& S : Slots)
	{
		if (!S.bUsed) { continue; }
		if (!Want.Contains(S.Lamp.Voxel) || LampPower(W->GetVoxel(S.Lamp.Voxel)) <= 0.f) { S.bUsed = false; if (FSec* Se = Cache.Find(FIntVector(FMath::FloorToInt(S.Lamp.Voxel.X / 32.f), FMath::FloorToInt(S.Lamp.Voxel.Y / 32.f), S.Lamp.Voxel.Z / 32))) { Se->Checked = -100.f; } }
		else { Want.Remove(S.Lamp.Voxel); }
	}
	for (int32 i = 0; i < N; ++i)
	{
		if (!Want.Contains(All[i].L->Voxel) || LampPower(W->GetVoxel(All[i].L->Voxel)) <= 0.f) { continue; }
		FSlot* Free = Slots.FindByPredicate([](const FSlot& S) { return !S.bUsed && S.Fade <= 0.f; });
		if (!Free)
		{
			if (Slots.Num() >= MaxLights + 12) { break; }
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetupAttachment(RootComponent);
			L->SetMobility(EComponentMobility::Movable);
			L->SetCastShadows(AllShadows());
			L->SetSourceRadius(22.f);
			L->SetVolumetricScatteringIntensity(0.35f);
			L->SetVisibility(false);
			L->RegisterComponent();
			Free = &Slots.AddDefaulted_GetRef();
			Free->L = L;
			AddInstanceComponent(L);
		}
		Free->Lamp = *All[i].L;
		Free->bUsed = true;
		Free->Fade = 0.01f;
		Free->Seed = FMath::Frac(FMath::Abs(Free->Lamp.Voxel.X * 0.6180339 + Free->Lamp.Voxel.Y * 0.7548777 + Free->Lamp.Voxel.Z * 0.5698403));
		Free->L->SetWorldLocation(Free->Lamp.At);
		Free->L->SetLightColor(Free->Lamp.Color);
		Free->L->SetAttenuationRadius(FMath::Clamp(700.f + 420.f * FMath::Sqrt(Free->Lamp.Power), 700.f, 1900.f));
		Free->L->SetVisibility(true);
	}
}

void AEyeLamps::Shadows()
{
	// le luci del gioco nate senza ombra (costavano troppo una per una): coi raggi la fanno tutte, e la luce non passa piu' i muri
	const bool bAll = AllShadows();
	static const FName Tag(TEXT("EyeOmbraVera"));
	for (TObjectIterator<ULocalLightComponent> It; It; ++It)
	{
		ULocalLightComponent* L = *It;
		if (L->GetWorld() != GetWorld() || !L->IsRegistered() || L->IsTemplate()) { continue; }
		const bool bMine = L->ComponentHasTag(Tag);
		// solo le luci di stanze ed edifici: quelle dentro un'arma, un motore o un corpo farebbero ombra a se stesse
		const FString Who = L->GetOwner() ? L->GetOwner()->GetClass()->GetName() : FString();
		if (!bMine && !(Who == TEXT("EyeTerraPlaces") || Who == TEXT("EyeWar") || Who == TEXT("EyeSpaceStation") || Who == TEXT("EyeSpacePirateShip") || (Who == TEXT("EyeTerraBase") && !L->GetName().Contains(TEXT("Engine"))))) { continue; }
		if (bAll && !L->CastShadows && !bMine) { L->ComponentTags.Add(Tag); L->SetCastShadows(true); }
		else if (!bAll && bMine) { L->ComponentTags.Remove(Tag); L->SetCastShadows(false); }
	}
}

void AEyeLamps::Tick(float Dt)
{
	Super::Tick(Dt);
	Time += Dt;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	Scan(Eye);
	if (Cache.Num() < 60) { Scan(Eye); }
	if ((RankT -= Dt) <= 0.f) { RankT = 0.25f; Rank(Eye, PC->PlayerCameraManager->GetCameraRotation().Vector()); }
	if ((ShadowT -= Dt) <= 0.f) { ShadowT = 1.f; Shadows(); }
	for (FSlot& S : Slots)
	{
		if (!S.L || (!S.bUsed && S.Fade <= 0.f)) { continue; }
		const float Was = S.Fade;
		S.Fade = FMath::Clamp(S.Fade + (S.bUsed ? Dt : -Dt) * 3.f, 0.f, 1.f);
		if (S.Fade <= 0.f) { S.L->SetVisibility(false); continue; }
		// una lampada su otto sfarfalla, come un neon stanco
		float K = 1.f;
		if (S.Seed < 0.125f) { const float F = FMath::Sin(Time * 31.f + S.Seed * 900.f) * FMath::Sin(Time * 2.3f + S.Seed * 400.f); K = F > 0.82f ? 0.25f : 1.f; }
		else if (Was >= 1.f && S.Fade >= 1.f) { continue; }
		S.L->SetIntensity(9000.f * FMath::Clamp(S.Lamp.Power, 0.2f, 6.f) * S.Fade * K);
	}
}
