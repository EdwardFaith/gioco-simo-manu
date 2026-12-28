// EYE IN THE SKY - (Claude di Simo) la discesa col mezzo di fazione: vedi EyeFrontDrop.h
#include "Terra/EyeFrontDrop.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicleCall.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	constexpr float DropLen = 5.5f, AwayLen = 5.f, DropHigh = 620.f, HangZ = 310.f;
	TWeakObjectPtr<AEyeFrontDrop> GMyDrop;
}

AEyeFrontDrop::AEyeFrontDrop()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
}

AEyeFrontDrop* AEyeFrontDrop::Show(UWorld* World, const FVector& InFrom, const FVector& InTo, int32 InSide)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer) { return nullptr; }
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeFrontDrop* D = World->SpawnActor<AEyeFrontDrop>(AEyeFrontDrop::StaticClass(), FTransform((InTo - InFrom).ToOrientationRotator(), InFrom), SP);
	if (!D) { return nullptr; }
	D->From = InFrom; D->To = InTo; D->Side = FMath::Clamp(InSide, 0, 2);
	EyeRobot::AddGunship(D->Rig, D, D->Base, nullptr, D->Side);
	for (EyeRobot::FPart& P : D->Rig.Parts) { if (P.C) { P.C->SetCollisionEnabled(ECollisionEnabled::NoCollision); } }
	if (UEyeSfx* S = UEyeSfx::Get(World)) { S->Play(D->Side == 0 ? TEXT("ship_horn") : D->Side == 1 ? TEXT("celestial_charge") : TEXT("spider_chitter"), InFrom, 0.8f, 1.1f, 16000.f); }
	return D;
}

bool AEyeFrontDrop::Begin(AEyeSurvivor* P, const FVector& Feet)
{
	AEyeVoxelWorld* W = P ? AEyeVoxelWorld::Get(P) : nullptr;
	if (!W || P->IsRemoteCopy()) { return false; }
	if (AEyeFrontDrop* Old = GMyDrop.Get()) { Old->Destroy(); }
	// sopra ci vuole il cielo; poi la direzione piu' libera da cui arrivare, cominciando da dietro le spalle
	FIntVector V; FVector H, N; float D = 0.f;
	if (W->Raycast(Feet + FVector(0.f, 0.f, 190.f), FVector::UpVector, 1500.f, V, H, N, D)) { return false; }
	const FVector End = Feet + FVector(0.f, 0.f, DropHigh);
	FVector Best = End + FVector(0.f, 0.f, 9000.f);
	const float Back = P->GetView().Yaw + 180.f;
	for (const float A : { 0.f, 35.f, -35.f, 80.f, -80.f, 130.f, -130.f, 180.f })
	{
		const FVector Way = (FRotator(0.f, Back + A, 0.f).Vector() * 15000.f + FVector(0.f, 0.f, 5200.f)).GetSafeNormal();
		if (!W->Raycast(End, Way, 15800.f, V, H, N, D)) { Best = End + Way * 15800.f; break; }
	}
	AEyeFrontDrop* R = Show(P->GetWorld(), Best, End, P->GetFaction());
	if (!R) { return false; }
	R->Hero = P;
	R->Life0 = P->GetHealth();
	GMyDrop = R;
	P->SetView((End - Best).Rotation().Yaw, -5.f);
	if (AEyeTerraController* PC = Cast<AEyeTerraController>(P->GetController()); PC && EyeNet::IsNet(P)) { PC->Server_Drop(Best, End); }
	P->ShowMessage(FString::Printf(TEXT("%s TI PORTA AL FRONTE     SPAZIO: SALTA GIU'"), EyeCall::Info(P->GetFaction(), 2).Name), DropLen - 0.5f);
	UE_LOG(LogTemp, Display, TEXT("EyeDiscesa: fazione %d, da %.0f m a %s"), (int32)P->GetFaction(), FVector::Dist(Best, End) / 100.f, *Feet.ToCompactString());
	return true;
}

FVector AEyeFrontDrop::Seat() const
{
	return GetActorLocation() + GetActorQuat().RotateVector(FVector(-420.f, 0.f, 0.f)) - FVector(0.f, 0.f, HangZ);
}

bool AEyeFrontDrop::Riding(const AEyeSurvivor* P) { const AEyeFrontDrop* D = GMyDrop.Get(); return D && P && D->Hero.Get() == P && !D->bFree; }

bool AEyeFrontDrop::Carry(AEyeSurvivor* P, bool bJump)
{
	AEyeFrontDrop* D = GMyDrop.Get();
	if (!D || D->Hero.Get() != P || D->bFree) { return false; }
	const bool bHurt = P->GetHealth() < D->Life0 - 45.f;
	if (P->IsDead() || bHurt || bJump || D->T >= DropLen) { D->Let(bHurt || P->IsDead()); return false; }
	P->SetActorLocation(D->Seat());
	return true;
}

/** Ti lascia: scendi frenando. Se l'hanno abbattuto, va in pezzi. */
void AEyeFrontDrop::Let(bool bHurt)
{
	bFree = true;
	if (AEyeSurvivor* P = Hero.Get()) { if (!P->IsDead()) { P->DropFrom(); } }
	if (bHurt) { bBroken = true; EyeRobot::BreakAll(Rig, true); }
	UE_LOG(LogTemp, Display, TEXT("EyeDiscesa: giu' a %.1f s%s"), T, bHurt ? TEXT(", abbattuto") : TEXT(""));
}

void AEyeFrontDrop::Tick(float Dt)
{
	Super::Tick(Dt);
	T += Dt;
	EyeRobot::Tick(Rig, Dt, this);
	if (T > DropLen + AwayLen) { Destroy(); return; }
	const FVector Flat = (To - From).GetSafeNormal2D(), Was = GetActorLocation();
	FVector At;
	if (T <= DropLen)
	{
		// arriva veloce e frena; negli ultimi istanti quasi fermo sopra il posto
		const float K = T / DropLen, E = 1.f - FMath::Pow(1.f - K, 1.55f);
		At = FMath::Lerp(From, To, E);
		At.Z += FMath::Sin(K * PI) * -350.f * (1.f - K);
	}
	else
	{
		const float K = T - DropLen;
		At = To + Flat * (900.f * K * K) + FVector(0.f, 0.f, 420.f * K * K);
	}
	if (bBroken) { return; }
	At += FVector(0.f, 0.f, 12.f * FMath::Sin(T * 3.f));
	const float Fast = FMath::Clamp(float(FVector::Dist(At, Was)) / FMath::Max(Dt, 0.001f) / 5000.f, 0.f, 1.f);
	const FRotator Want((T > DropLen ? 10.f : FMath::Lerp(9.f, -8.f, Fast)), Flat.IsNearlyZero() ? GetActorRotation().Yaw : Flat.Rotation().Yaw, 5.f * FMath::Sin(T * 1.4f));
	SetActorLocationAndRotation(At, FMath::RInterpTo(GetActorRotation(), Want, Dt, 4.f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && FMath::FRand() < Dt * 26.f)
	{
		const FVector Tail = At - Flat * 260.f + FVector(0.f, 0.f, 90.f);
		if (Side == 0) { FX->Smoke(Tail, 1, 45.f, FLinearColor(0.08f, 0.07f, 0.07f), 1.4f, 60.f); }
		else { FX->LightShards(Tail, 2, Side == 1 ? FLinearColor(1.f, 0.82f, 0.4f) : FLinearColor(0.35f, 1.f, 0.12f), 160.f); }
	}
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeDiscesaFoto"));
	if (bTest && Hero.IsValid()) { static int32 Ph = 0; if (Ph < 5 && T > 0.5f + Ph * 1.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Discesa%d_%d"), Side, Ph++), true, false); } }
}

// --- la rete ---
void AEyeTerraController::Server_Drop_Implementation(FVector_NetQuantize From, FVector_NetQuantize To)
{
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!P || !N || FVector::Dist(From, To) > 20000.f) { return; }
	N->Multicast_Drop(From, To, P->GetFaction(), P->GetPlayerState() ? P->GetPlayerState()->GetPlayerId() : -1);
}

void AEyeNetState::Multicast_Drop_Implementation(FVector_NetQuantize From, FVector_NetQuantize To, uint8 Faction, int32 Who)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const AEyeSurvivor* P = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (P && P->GetPlayerState() && P->GetPlayerState()->GetPlayerId() == Who) { return; }   // il suo l'ha gia' fatto partire lui
	AEyeFrontDrop::Show(GetWorld(), From, To, Faction);
}
