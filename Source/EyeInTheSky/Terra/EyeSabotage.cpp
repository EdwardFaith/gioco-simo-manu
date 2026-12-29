// EYE IN THE SKY - (Claude delle costruzioni) Il sabotaggio dei generatori: vedi Terra/EyeSabotage.h.
#include "Terra/EyeSabotage.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeBuildSite.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShieldLook.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UnrealClient.h"

using namespace EyeConquest;

// ----------------------------------------------------------------------
// La carica
// ----------------------------------------------------------------------
UEyeCharge* UEyeCharge::Plant(AActor* Owner, int32 InSide, const FVector& At, const FVector& N)
{
	UEyeCharge* C = NewObject<UEyeCharge>(Owner);
	C->Side = FMath::Clamp(InSide, 0, 2);
	C->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromZX(N.GetSafeNormal(), FVector::UpVector).Rotator());
	C->RegisterComponent();
	auto Piece = [&](const TCHAR* What, const FVector& Loc) -> UStaticMeshComponent*
	{
		UStaticMesh* Mesh = EyeAssets::CloseBody(*FString::Printf(TEXT("CAR_%c%s"), TEXT("ROV")[C->Side], What));
		if (!Mesh) { UE_LOG(LogTemp, Warning, TEXT("EyeSabotaggio: manca il modello SM_CAR_%c%s"), TEXT("ROV")[C->Side], What); return nullptr; }
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Owner);
		M->SetupAttachment(C);
		M->SetStaticMesh(Mesh);
		M->SetRelativeLocation(Loc);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->RegisterComponent();
		return M;
	};
	// gli attacchi del pezzo che si muove: gli stessi di Tools/cariche_blender.py (CARICHE)
	const FVector Pin[3] = { FVector::ZeroVector, FVector(0.f, 0.f, 21.f), FVector(-4.f, 0.f, 15.f) };
	C->Body = Piece(TEXT(""), FVector::ZeroVector);
	C->Live = Piece(TEXT("_Viva"), Pin[C->Side]);
	UPointLightComponent* L = NewObject<UPointLightComponent>(Owner);
	L->SetupAttachment(C);
	L->SetRelativeLocation(FVector(0.f, 0.f, 55.f));
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetLightColor(C->Side == 1 ? FLinearColor(1.f, 0.8f, 0.5f) : (C->Side == 2 ? FLinearColor(0.5f, 1.f, 0.15f) : FLinearColor(1.f, 0.16f, 0.05f)));
	L->SetAttenuationRadius(520.f);
	L->SetCastShadows(false);
	L->RegisterComponent();
	C->Lamp = L;
	if (UEyeSfx* S = UEyeSfx::Get(Owner)) { S->Play(TEXT("impact_metal"), At, 1.f, C->Side == 2 ? 0.7f : 1.1f, 6000.f); }
	return C;
}

void UEyeCharge::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	T += Dt;
	Left = FMath::Max(0.f, Left - Dt);
	Grow = FMath::Min(1.f, Grow + Dt * 5.f);
	SetWorldScale3D(FVector(0.35f + 0.65f * FMath::InterpEaseOut(0.f, 1.f, Grow, 2.f)));
	const float Rush = 1.f - Left / EyeSabotage::Fuse;   // 0 appena piantata, 1 allo scoppio
	Pulse = FMath::Max(0.f, Pulse - Dt * (3.f + 5.f * Rush));
	BeepT -= Dt;
	if (BeepT <= 0.f)
	{
		BeepT = FMath::Lerp(1.f, 0.13f, FMath::Square(Rush));
		Pulse = 1.f;
		static const TCHAR* Beep[] = { TEXT("impact_metal"), TEXT("bell"), TEXT("spider_chitter") };
		static const float Pitch[] = { 2.1f, 1.9f, 1.5f };
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(Beep[Side], GetComponentLocation(), 0.35f + 0.35f * Rush, Pitch[Side] * (1.f + 0.35f * Rush), 3500.f); }
	}
	if (Lamp) { static const float Shine[] = { 0.8f, 0.22f, 0.6f }; Lamp->SetIntensity(Shine[Side] * (6.f + 60.f * Pulse * (0.6f + 0.8f * Rush))); }
	if (!Live) { return; }
	Turn += Dt * (0.5f + 9.f * Rush * Rush);
	if (Side == 0) { Live->SetRelativeRotation(FQuat(FVector::UpVector, FMath::FloorToFloat(Turn * 6.f) / 6.f * 0.9f + 0.15f * Pulse)); }   // la corona va a scatti, come un orologio
	else if (Side == 1) { Live->SetRelativeRotation(FQuat(FVector(0.3f, 0.2f, 0.93f).GetSafeNormal(), Turn * 1.6f) * FQuat(FVector(1.f, 0.f, 0.f), Turn * 0.7f)); }
	else { const float Fat = 0.86f + 0.2f * Rush; Live->SetRelativeScale3D(FVector(Fat + 0.05f * Pulse, Fat + 0.09f * Pulse, Fat + 0.1f * Pulse)); Live->SetRelativeRotation(FRotator(3.f * FMath::Sin(T * 5.f), 2.f * FMath::Sin(T * 3.3f), 0.f)); }
}

void UEyeCharge::Finish(bool bBoom)
{
	const FVector At = GetComponentLocation(), N = GetUpVector();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FLinearColor Hue = Lamp ? Lamp->GetLightColor() : FLinearColor::White;
		if (bBoom) { FX->Flash(At, Hue, 30.f, 5000.f, 0.5f); FX->LightShards(At + N * 60.f, 40, Hue, 1500.f); }
		else { FX->Sparks(At + N * 20.f, N, 14, Hue, 500.f); FX->Debris(At + N * 25.f, Side == 1 ? FLinearColor(0.35f, 0.25f, 0.1f) : FLinearColor(0.06f, 0.05f, 0.04f), 8, N * 200.f, 250.f, 7.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(bBoom ? TEXT("explosion_near") : TEXT("metal_break"), At, 1.f, bBoom ? 0.9f : 1.3f, bBoom ? 20000.f : 4000.f); }
	for (USceneComponent* C : { (USceneComponent*)Body.Get(), (USceneComponent*)Live.Get(), (USceneComponent*)Lamp.Get() }) { if (C) { C->DestroyComponent(); } }
	DestroyComponent();
}

// ----------------------------------------------------------------------
// Le regole
// ----------------------------------------------------------------------
namespace
{
	FEyeNetConquest* SabState(const UObject* Ctx) { AEyeNetState* NS = AEyeNetState::Get(Ctx); return NS ? &NS->Conquest : nullptr; }

	int32 CityOf(const FLayout* L, int32 Id)
	{
		if (Id & AEyeWar::CoreBit) { const int32 C = Id & ~AEyeWar::CoreBit; return L->Cities.IsValidIndex(C) ? C : -1; }
		const int32 P = Id & ~AEyeWar::HeartBit;
		return L->Points.IsValidIndex(P) ? L->Points[P].City : -1;
	}
	/** Di chi e' il generatore, e quanta vita ha (0 rotto o in cantiere). */
	int32 KeeperOf(const UObject* Ctx, const FLayout* L, int32 Id) { return (Id & AEyeWar::CoreBit) ? CityGovernor(Ctx, CityOf(L, Id)) : PointOwner(Ctx, Id & ~AEyeWar::HeartBit); }
	int32 LifeOf(const FEyeNetConquest& S, int32 Id)
	{
		const TArray<uint8>& A = (Id & AEyeWar::CoreBit) ? S.Cores : S.Hearts;
		const int32 K = Id & ~(AEyeWar::CoreBit | AEyeWar::HeartBit);
		return A.IsValidIndex(K) && A[K] <= 100 ? A[K] : 0;
	}
	FVector FeetOf(const AEyeWar* W, const FLayout* L, int32 Id) { return (Id & AEyeWar::CoreBit) ? L->Cities[CityOf(L, Id)].CoreFeet() : W->HeartFeet(Id & ~AEyeWar::HeartBit); }
	FString NameOf(const FLayout* L, int32 Id) { return (Id & AEyeWar::CoreBit) ? L->Cities[CityOf(L, Id)].Name : L->Points[Id & ~AEyeWar::HeartBit].Name; }
}

bool EyeSabotage::Ticking(const UObject* Ctx, const FVector& Goal, FVector& OutAt, float Near)
{
	const FEyeNetConquest* S = SabState(Ctx);
	if (!S) { return false; }
	for (const FEyeNetSabotage& X : S->Sabotages) { if (X.bLive && FVector::DistSquared(X.At, Goal) < FMath::Square(Near)) { OutAt = X.At; return true; } }
	return false;
}

bool EyeSabotage::Wakers(const UObject* Ctx, int32 Point, const FVector& At, TArray<FVector>& Out)
{
	Out.Reset();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W) { return false; }
	const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
	if (!All.IsValidIndex(Point) || EyeBase::StateOf(All[Point], Point).Style != 1 || !EyeHalls::IsNew(1, All[Point].Size) || EyeHalls::HeartOf(1, All[Point].Size).Below <= 0.f) { return false; }
	TArray<EyeHalls::FCradle> Cr;
	EyeHalls::CradlesOf(1, All[Point].Size, Cr);
	for (const EyeHalls::FCradle& C : Cr)
	{
		const float A = FMath::DegreesToRadians(C.Yaw);
		const FVector Q = All[Point].ToWorldPos(C.At + FVector3f(FMath::Cos(A), FMath::Sin(A), 0.f) * 2.4f);      // un passo davanti alla nicchia
		if (!W->IsSolid(AEyeVoxelWorld::ToVoxel(Q + FVector(0.f, 0.f, 80.f)))) { Out.Add(Q); }
	}
	Out.Sort([&At](const FVector& A, const FVector& B) { return FVector::DistSquared(A, At) > FVector::DistSquared(B, At); });
	if (Out.Num() > 6) { Out.SetNum(6); }
	return Out.Num() > 0;
}

void AEyeWar::ServerSabotage(AEyeSurvivor* P, int32 Id, const FVector& At, const FVector& N, bool bPlant)
{
	FEyeNetConquest* S = SabState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || !P || P->IsDead() || Id < 0 || !(Id & (CoreBit | HeartBit)) || CityOf(L, Id) < 0 || FVector::Dist(P->GetActorLocation(), At) > 800.f) { return; }
	const int32 Own = KeeperOf(this, L, Id), Side = P->GetFaction(), I = S->Sabotages.IndexOfByPredicate([Id](const FEyeNetSabotage& X) { return X.Id == Id; });
	if (!bPlant)
	{
		if (I == INDEX_NONE || Side != Own) { return; }
		S->Sabotages.RemoveAt(I);
		Announce(FString::Printf(TEXT("TOLTA LA CARICA DAL GENERATORE DI %s"), *NameOf(L, Id)), At, 60000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: tolta da un giocatore dei %s"), SideName(Side));
		return;
	}
	if (I != INDEX_NONE || Side == Own || LifeOf(*S, Id) <= 0 || FVector::Dist2D(At, FeetOf(this, L, Id)) > 1500.f || ((Id & CoreBit) && !EyeFrontline::Fights(this, CityOf(L, Id)))) { return; }
	FEyeNetSabotage& X = S->Sabotages.AddDefaulted_GetRef();
	X.Id = Id; X.Side = (uint8)Side; X.Left = (uint8)EyeSabotage::Fuse; X.At = At; X.N = N; X.Fuse = EyeSabotage::Fuse; X.bLive = true;
	Announce(FString::Printf(TEXT("CARICA SUL GENERATORE DI %s: SCOPPIA FRA VENTI SECONDI"), *NameOf(L, Id)), At, 60000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: i %s piantano una carica a %s (%s dei %s)"), SideName(Side), *NameOf(L, Id), (Id & CoreBit) ? TEXT("nucleo") : TEXT("cuore"), SideName(Own));
	// l'allarme: una squadra di chi difende parte di corsa verso la carica (nel tempio, dopo due secondi e mezzo, si svegliano le statue della sala: vedi ServerTickSabotage)
	TArray<FVector> Up;
	const bool bWake = !(Id & CoreBit) && EyeSabotage::Wakers(this, Id & ~HeartBit, At, Up);
	if (AEyeHorde* H = Own >= 0 && Own < Sides && !bWake ? AEyeHorde::Get(this, true) : nullptr)
	{
		const int32 City = CityOf(L, Id);
		FVector From;
		if (Id & CoreBit) { const FVector C = L->Cities[City].CoreFeet(); From = C + (L->Cities[City].Center() - C).GetSafeNormal2D() * 2600.f; }
		else { const FPoint& Pt = L->Points[Id & ~HeartBit]; From = Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).Vector() * (Pt.Half + 900.f); }
		const FVector Goal = At;
		if (!H->PostSquad(City, Own, 6, From, At, &Goal)) { UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: nessuna squadra libera per l'allarme")); }
	}
}

void AEyeWar::ServerTickSabotage(float Dt)
{
	FEyeNetConquest* S = SabState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || S->Sabotages.Num() == 0) { return; }
	for (int32 i = S->Sabotages.Num() - 1; i >= 0; --i)
	{
		FEyeNetSabotage& X = S->Sabotages[i];
		const int32 Id = X.Id, City = CityOf(L, Id), Own = City >= 0 ? KeeperOf(this, L, Id) : -1;
		// una carica salvata in una partita di prima, un generatore gia' rotto o cambiato di mano: via
		if (!X.bLive || City < 0 || LifeOf(*S, Id) <= 0 || Own == X.Side) { S->Sabotages.RemoveAt(i); continue; }
		X.Fuse -= Dt;
		const FVector At = X.At;
		constexpr float Dawn = EyeSabotage::Fuse - EyeSabotage::WakeAfter;
		if (TArray<FVector> Up; !(Id & CoreBit) && X.Fuse < Dawn && X.Fuse + Dt >= Dawn && EyeSabotage::Wakers(this, Id & ~HeartBit, At, Up))
		{
			AEyeHorde* H = Own >= 0 && Own < Sides ? AEyeHorde::Get(this, true) : nullptr;
			const bool bOut = H && H->PostSquad(City, Own, FMath::Min(6, Up.Num()), L->Points[Id & ~HeartBit].BarracksDoor(), At, &At, &Up);
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: statue sveglie nella sala: %d"), bOut ? Up.Num() : 0);
		}
		if (X.Fuse <= 0.f)
		{
			const int32 By = X.Side;
			S->Sabotages.RemoveAt(i);
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: scoppiata a %s"), *NameOf(L, Id));
			if (Id & CoreBit) { DamageCore(*S, City, 1e7f, By); } else { DamageHeart(*S, Id & ~HeartBit, 1e7f, By); }
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(At + FVector(X.N) * 40.f, 300.f, 160.f, nullptr); }
			continue;
		}
		X.Left = (uint8)FMath::CeilToInt(X.Fuse);
		// chi difende, li' accanto: la folla e i nemici veri
		int32 Fi[4] = {}, Wo[4] = {}, Hands = 0;
		if (AEyeHorde* H = AEyeHorde::Get(this)) { TArray<FVector> Up; const bool bHigh = !(Id & CoreBit) && EyeSabotage::Wakers(this, Id & ~HeartBit, At, Up); H->FightersAndWorkersAt(At, 420.f, Fi, Wo, bHigh ? 350.f : 1e9f); }   // nella sala alta del tempio non conta chi sta sotto, fra le colonne
		if (Own >= 0 && Own < 4) { Hands = Fi[Own] + Wo[Own]; }
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsWounded() && It->GetSoldierFaction() == Own && FVector::DistSquared(It->GetActorLocation(), At) < FMath::Square(420.f)) { ++Hands; } }
		X.Pull = FMath::Clamp(X.Pull + (Hands > 0 ? Dt * FMath::Min(Hands, 3) / EyeSabotage::SoldierPull : -Dt * 0.5f), 0.f, 1.f);
		X.bPulled = X.Pull > 0.05f;
		if (X.Pull >= 1.f)
		{
			S->Sabotages.RemoveAt(i);
			Announce(FString::Printf(TEXT("I %s HANNO TOLTO LA CARICA DAL GENERATORE DI %s"), SideName(Own), *NameOf(L, Id)), At, 60000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggio: tolta dai soldati a %s"), *NameOf(L, Id));
		}
	}
}

void AEyeWar::UpdateSabotage(float Dt, AEyeSurvivor* Me)
{
	FEyeNetConquest* S = SabState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L) { return; }
	if (!EyeNet::IsClient(this)) { ServerTickSabotage(Dt); }
	// le cariche che si vedono
	for (const FEyeNetSabotage& X : S->Sabotages)
	{
		if (!Charges.Contains(X.Id))
		{
			Charges.Add(X.Id, UEyeCharge::Plant(this, X.Side, X.At, X.N));
			// nel tempio: la luce scende sulle statue, poi il marmo si crepa e ne escono i difensori (lo vedono tutti; chi ospita li mette in campo)
			TArray<FVector> Up;
			if (!(X.Id & CoreBit) && X.Left + 2 >= (int32)EyeSabotage::Fuse && EyeSabotage::Wakers(this, X.Id & ~HeartBit, X.At, Up))
			{
				const FLinearColor Gold(1.f, 0.80f, 0.45f);
				if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("bell"), X.At, 1.f, 0.62f, 9000.f); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { for (const FVector& Q : Up) { FX->Flash(Q + FVector(0.f, 0.f, 170.f), Gold, 14.f, 520.f, 2.2f); FX->LightShards(Q + FVector(0.f, 0.f, 330.f), 7, Gold, 130.f); } }
				FTimerHandle Th;
				GetWorldTimerManager().SetTimer(Th, FTimerDelegate::CreateWeakLambda(this, [this, Up, Gold]()
				{
					AEyeTerraFX* FX = AEyeTerraFX::Get(this);
					UEyeSfx* Sfx = UEyeSfx::Get(this);
					for (const FVector& Q : Up)
					{
						if (FX) { FX->Debris(Q + FVector(0.f, 0.f, 110.f), FLinearColor(0.55f, 0.54f, 0.52f), 9, (Up[0] - Q).GetSafeNormal2D() * 60.f, 340.f, 7.f); FX->Flash(Q + FVector(0.f, 0.f, 130.f), Gold, 24.f, 620.f, 0.35f); FX->LightShards(Q + FVector(0.f, 0.f, 120.f), 9, Gold, 320.f); }
					}
					if (Sfx) { Sfx->Play(TEXT("celestial"), Up[0], 0.9f, 1.15f, 7000.f); }
				}), EyeSabotage::WakeAfter - 0.15f, false);
			}
		}
		if (UEyeCharge* C = Charges[X.Id].Get()) { C->SetLeft(X.Left); }
	}
	for (auto It = Charges.CreateIterator(); It; ++It)
	{
		if (S->Sabotages.ContainsByPredicate([&](const FEyeNetSabotage& X) { return X.Id == It.Key(); })) { continue; }
		if (UEyeCharge* C = It.Value().Get()) { C->Finish(LifeOf(*S, It.Key()) <= 0); }
		It.RemoveCurrent();
	}
	if (!Me || Me->IsDead() || Me->IsInMenu() || Me->GetDriving() || Me->IsRiding()) { SabHold = 0.f; return; }
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!PC) { return; }
	const int32 F = Me->GetFaction();
	const FVector Eye = Me->GetEye(), Dir = Me->GetView().Vector(), Feet = Me->GetActorLocation();
	const bool bDown = PC->IsInputKeyDown(EKeys::F);
	// una carica gia' piantata qui vicino
	for (const FEyeNetSabotage& X : S->Sabotages)
	{
		const float D = FVector::Dist(Feet + FVector(0.f, 0.f, 90.f), X.At);
		if (D > 6000.f) { continue; }
		const int32 Own = KeeperOf(this, L, X.Id);
		if (F == Own && D < 330.f)
		{
			SabHold = bDown ? SabHold + Dt : 0.f;
			Me->ShowMessage(SabHold > 0.f ? FString::Printf(TEXT("TOGLI LA CARICA%s"), *FString::ChrN(1 + FMath::FloorToInt(SabHold * 3.f), TEXT('.'))) : FString::Printf(TEXT("TIENI [F]: TOGLI LA CARICA  (%d)"), X.Left), 0.6f);
			if (SabHold >= EyeSabotage::PullHold) { SabHold = 0.f; AskSabotage(Me, X.Id, X.At, X.N, false); }
			return;
		}
		if (F == Own) { Me->ShowMessage(FString::Printf(TEXT("C'E' UNA CARICA SUL VOSTRO GENERATORE: %d"), X.Left), 0.6f); }
		else if (F == X.Side) { Me->ShowMessage(X.bPulled ? FString::Printf(TEXT("LA STANNO TOGLIENDO! %d"), X.Left) : FString::Printf(TEXT("DIFENDI LA CARICA: %d"), X.Left), 0.6f); }
		SabHold = 0.f;
		return;
	}
	// un generatore nemico a portata di mano: dove si guarda, oppure ai suoi piedi quando sta troppo in alto (l'aureola)
	int32 Id = -1;
	FVector Hit = FVector::ZeroVector, N = -Dir;
	if (RayBarracks(Eye, Dir, 430.f, Hit, Id, F) && Id >= 0 && !(Id & EyeBuildSite::RigBit) && (Id & (CoreBit | HeartBit)))
	{
		// la parete: tre raggi vicini
		FVector A, B, C;
		int32 I1 = -1, I2 = -1, I3 = -1;
		const FRotator V = Me->GetView();
		if (RayBarracks(Eye, FRotator(V.Pitch + 5.f, V.Yaw, 0.f).Vector(), 600.f, A, I1, F) && RayBarracks(Eye, FRotator(V.Pitch - 4.f, V.Yaw - 5.f, 0.f).Vector(), 600.f, B, I2, F) && RayBarracks(Eye, FRotator(V.Pitch - 4.f, V.Yaw + 5.f, 0.f).Vector(), 600.f, C, I3, F) && I1 == Id && I2 == Id && I3 == Id)
		{
			FVector W = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
			if (FVector::DotProduct(W, Dir) > 0.f) { W = -W; }
			if (FVector::DotProduct(W, -Dir) > 0.35f) { N = (W * 1.5f - Dir).GetSafeNormal(); }
		}
		Hit -= N * 3.f;
	}
	else
	{
		Id = -1;
		// posata davanti ai piedi, sul pavimento vero: sopra un gradino, mai dentro (se davanti c'e' un muro, piu' vicina)
		const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(this);
		auto Lay = [&]()
		{
			const FVector Fw = Dir.GetSafeNormal2D();
			for (const float D : { 110.f, 80.f, 55.f })
			{
				FVector Q = Feet + Fw * D;
				if (!Vw || !Vw->IsGeneratedAt(Q)) { return Q; }
				Q.Z = Vw->GroundNear(FVector(Q.X, Q.Y, Feet.Z), 145.f);
				if (FMath::Abs(Q.Z - Feet.Z) < 155.f && !Vw->IsSolid(AEyeVoxelWorld::ToVoxel(Q + FVector(0.f, 0.f, 30.f)))) { return Q; }
			}
			return Feet + Fw * 45.f;
		};
		for (const TPair<int32, FBarracksVis>& It : BarracksVis)
		{
			if (!It.Value.Heart || PointOwner(this, It.Key) == F) { continue; }
			const FVector H = HeartFeet(It.Key), To = H - Feet;
			const bool bUnder = UnderHeart(It.Key, Feet);
			if (!bUnder && (To.Size2D() > 620.f || FMath::Abs(To.Z) > 450.f || (To.Size2D() > 150.f && FVector::DotProduct(To.GetSafeNormal2D(), Dir.GetSafeNormal2D()) < 0.6f))) { continue; }
			Id = It.Key | HeartBit;
			Hit = Lay();
			N = FVector::UpVector;
		}
		// lo stesso per i nuclei: radici e gradini tengono lontani, e la carica va ai loro piedi
		for (const TPair<int32, FCoreVis>& It : CoreVis)
		{
			if (Id >= 0 || !L->Cities.IsValidIndex(It.Key) || CityGovernor(this, It.Key) == F) { continue; }
			const FVector To = L->Cities[It.Key].CoreFeet() - Feet;
			if (To.Size2D() > 860.f || FMath::Abs(To.Z) > 450.f || FVector::DotProduct(To.GetSafeNormal2D(), Dir.GetSafeNormal2D()) < 0.7f) { continue; }
			Id = It.Key | CoreBit;
			Hit = Lay();
			N = FVector::UpVector;
		}
	}
	if (Id < 0 || LifeOf(*S, Id) <= 0 || KeeperOf(this, L, Id) == F || ((Id & CoreBit) && !EyeFrontline::Fights(this, CityOf(L, Id)))) { SabHold = 0.f; return; }
	SabHold = bDown ? SabHold + Dt : 0.f;
	Me->ShowMessage(SabHold > 0.f ? FString::Printf(TEXT("PIANTI LA CARICA%s"), *FString::ChrN(1 + FMath::FloorToInt(SabHold * 4.f), TEXT('.'))) : FString(TEXT("TIENI [F]: PIANTA LA CARICA SUL GENERATORE")), 0.6f);
	if (SabHold >= EyeSabotage::PlantHold) { SabHold = -1.f; AskSabotage(Me, Id, Hit, N, true); }
}

void AEyeWar::AskSabotage(AEyeSurvivor* Me, int32 Id, const FVector& At, const FVector& N, bool bPlant)
{
	if (!EyeNet::IsClient(this)) { ServerSabotage(Me, Id, At, N, bPlant); }
	else if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_Sabotage(Id, At, N, bPlant); }
}

void AEyeTerraController::Server_Sabotage_Implementation(int32 Id, FVector_NetQuantize At, FVector_NetQuantizeNormal N, bool bPlant)
{
	if (AEyeWar* W = AEyeWar::Get(this)) { W->ServerSabotage(Cast<AEyeSurvivor>(GetPawn()), Id, At, N, bPlant); }
}
