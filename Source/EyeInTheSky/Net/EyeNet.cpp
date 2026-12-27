// EYE IN THE SKY - RETE: vedi EyeNet.h
#include "Net/EyeNet.h"
#include "Net/EyePhotoMode.h"
#include "Engine/NetDriver.h"
#include "Engine/NetConnection.h"
#include "Engine/ActorChannel.h"
#include "Containers/Ticker.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeMenu.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHiddenLairs.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeColossus.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeTerraGrass.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerState.h"
#include "Terra/EyeWingShip.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWeakWidget.h"
#include "Engine/DamageEvents.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY_STATIC(LogEyeNet, Log, All);

namespace
{
	int32 GApplying = 0;
	/** Il bersaglio a cui si sta applicando un colpo arrivato dalla rete (non va rispedito). */
	AActor* GApplyTarget = nullptr;
	/** Il colpo arriva dal veicolo che guidi (non va rimandato al veicolo). */
	bool GVehiclePass = false;
	const FName EyeKey(TEXT("EYEINTHESKY"));
	const TCHAR* TerraMap = TEXT("/Game/Maps/Terra");
}

// ======================================================================
// Aiuti
// ======================================================================
namespace EyeNet
{
	bool IsNet(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W && W->GetNetMode() != NM_Standalone;
	}

	bool IsClient(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W && W->GetNetMode() == NM_Client;
	}

	AEyeTerraController* LocalController(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W ? Cast<AEyeTerraController>(W->GetFirstPlayerController()) : nullptr;
	}

	int32 LocalPlayerId(const UObject* Ctx)
	{
		AEyeTerraController* PC = LocalController(Ctx);
		return PC && PC->PlayerState ? PC->PlayerState->GetPlayerId() : -1;
	}

	AEyeSurvivor* LocalSurvivor(const UObject* Ctx)
	{
		AEyeTerraController* PC = LocalController(Ctx);
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}

	void Survivors(const UObject* Ctx, TArray<AEyeSurvivor*>& Out)
	{
		Out.Reset();
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (!W) { return; }
		for (TActorIterator<AEyeSurvivor> It(W); It; ++It)
		{
			if (IsValid(*It)) { Out.Add(*It); }
		}
	}

	AEyeSurvivor* NearestSurvivor(const UObject* Ctx, const FVector& P, float* OutDist)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		AEyeSurvivor* Best = nullptr;
		float BestD = TNumericLimits<float>::Max();
		if (W)
		{
			for (TActorIterator<AEyeSurvivor> It(W); It; ++It)
			{
				if (!IsValid(*It) || It->IsDead() || !It->IsReady()) { continue; }
				const float D = FVector::Dist(It->GetActorLocation(), P);
				if (D < BestD) { BestD = D; Best = *It; }
			}
		}
		if (OutDist) { *OutDist = BestD; }
		return Best;
	}

	bool IsApplying() { return GApplying > 0; }
	static AActor* GBoomBy = nullptr;
	AActor* BoomBy() { return GBoomBy; }
	FBoomScope::FBoomScope(AActor* By) : Was(GBoomBy) { GBoomBy = By; }
	FBoomScope::~FBoomScope() { GBoomBy = Was; }
	bool IsVehiclePass() { return GVehiclePass; }
	FApplyScope::FApplyScope() { ++GApplying; }
	FApplyScope::~FApplyScope() { --GApplying; }

	void SpawnWorld(UWorld* World)
	{
		if (!World) { return; }
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (!AEyeVoxelWorld::Get(World))
		{
			World->SpawnActor<AEyeVoxelWorld>(AEyeVoxelWorld::StaticClass(), FTransform::Identity, P);
		}
		AEyeTerraFX::Get(World);
		if (!AEyeTerraDirector::Get(World))
		{
			World->SpawnActor<AEyeTerraDirector>(AEyeTerraDirector::StaticClass(), FTransform::Identity, P);
		}
		World->SpawnActor<AEyeSkyWar>(AEyeSkyWar::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeColossi>(AEyeColossi::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeTerraSky>(AEyeTerraSky::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeTerraPlaces>(AEyeTerraPlaces::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeTerraBase>(AEyeTerraBase::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeSpiderBot>(AEyeSpiderBot::StaticClass(), FTransform::Identity, P);
		World->SpawnActor<AEyeTerraGrass>(AEyeTerraGrass::StaticClass(), FTransform::Identity, P);
	}

	/** Una causa che appartiene a questo computer (il suo giocatore, il veicolo che guida, il suo ragno). */
	static bool IsLocalCause(const UObject* Ctx, const AActor* Causer)
	{
		if (!Causer) { return false; }
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(Causer)) { return S->IsLocallyControlled(); }
		if (const AEyeVehicle* V = Cast<AEyeVehicle>(Causer)) { return V->IsDrivenLocally(); }
		if (Causer->IsA<AEyeSpiderBot>()) { return true; }
		return false;
	}

	static bool IsMine(const AActor* Target)
	{
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(Target)) { return S->IsLocallyControlled(); }
		return Target->HasAuthority();
	}

	FEyeNetHit MakeHit(AActor* Target, float Damage, const FDamageEvent& Event, AActor* Causer, int32 Part)
	{
		FEyeNetHit H;
		H.Kind = AEyeVehicle::IsPassingDamage() ? 7 : 0;
		H.Damage = Damage;
		H.Part = Part;
		H.Causer = Causer;
		H.Blow = EyeImpact::Now().Hit;
		H.BlowForce = (uint16)FMath::Clamp(FMath::RoundToInt(EyeImpact::Now().Force * 100.f), 0, 300);
		H.Point = Target->GetActorLocation();
		if (Event.IsOfType(FPointDamageEvent::ClassID))
		{
			const FPointDamageEvent& P = static_cast<const FPointDamageEvent&>(Event);
			H.bPoint = true;
			H.Dir = P.ShotDirection.GetSafeNormal();
			H.Point = P.HitInfo.ImpactPoint;
			if (H.Part < 0)
			{
				if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Target))
				{
					H.Part = E->GetPartOf(P.HitInfo.GetComponent());
				}
			}
		}
		return H;
	}

	static void Send(AActor* Target, const FEyeNetHit& H)
	{
		if (Target->GetWorld()->GetNetMode() != NM_Client)
		{
			DeliverHit(Target, H);
		}
		else if (AEyeTerraController* PC = LocalController(Target))
		{
			PC->Server_Hit(Target, H);
		}
	}

	bool ForwardHit(AActor* Target, float Damage, const FDamageEvent& Event, AActor* Causer, int32 Part)
	{
		if (!Target || Target == GApplyTarget || !IsNet(Target) || IsMine(Target))
		{
			return false;
		}
		// sul computer di un ospite le cose del mondo (torrette, bombe del cielo) sono finte: non fanno male
		if (IsClient(Target) && !IsApplying() && !IsLocalCause(Target, Causer))
		{
			return true;
		}
		Send(Target, MakeHit(Target, Damage, Event, Causer, Part));
		return true;
	}

	FEyeNetHit MakeCommand(AActor* Target, uint8 Kind, float Amount, AActor* Causer, const FVector& Dir)
	{
		FEyeNetHit H;
		H.Kind = Kind;
		H.Damage = Amount;
		H.Causer = Causer;
		H.Dir = Dir;
		H.Point = Target ? Target->GetActorLocation() : FVector::ZeroVector;
		return H;
	}

	bool ForwardCommand(AActor* Target, uint8 Kind, float Amount, AActor* Causer, const FVector& Dir)
	{
		if (!Target || Target == GApplyTarget || !IsNet(Target) || IsMine(Target))
		{
			return false;
		}
		Send(Target, MakeCommand(Target, Kind, Amount, Causer, Dir));
		return true;
	}

	void ApplyHit(AActor* Target, const FEyeNetHit& H)
	{
		if (!IsValid(Target)) { return; }
		FApplyScope Scope;
		TGuardValue<AActor*> TargetGuard(GApplyTarget, Target);
		TGuardValue<bool> PassGuard(GVehiclePass, H.Kind == 7);
		EyeImpact::FScope Blow(H.Blow, H.BlowForce / 100.f, H.bPoint ? FVector(H.Dir) : FVector::ZeroVector);
		AActor* Causer = H.Causer.Get();
		AController* Inst = Causer ? Causer->GetInstigatorController() : nullptr;
		if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Target))
		{
			switch (H.Kind)
			{
			case 1: E->Kicked(H.Dir, Causer); return;
			case 2: E->Execute(Causer); return;
			case 3: E->Recruit(Cast<AEyeSurvivor>(Causer)); return;
			case 4: E->Hack(H.Damage); return;
			case 5: E->SetSlowed(H.Damage); return;
			case 6: E->ToggleWait(); return;
			case 8: { const int32 How = FMath::Clamp(FMath::FloorToInt(H.Damage / 100.f), 0, 3); E->Grabbed(H.Damage - How * 100.f, Causer, (How & 1) != 0, (How & 2) != 0); return; }   // (Claude di Manu) le esecuzioni
			case 9: E->Rip(FMath::RoundToInt(H.Damage), H.Dir, Causer); return;
			default: break;
			}
		}
		if (H.bPoint)
		{
			FPointDamageEvent Ev;
			Ev.Damage = H.Damage;
			Ev.ShotDirection = H.Dir;
			Ev.HitInfo.ImpactPoint = H.Point;
			Ev.HitInfo.Location = H.Point;
			if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Target))
			{
				if (UPrimitiveComponent* M = E->GetPartMesh(H.Part))
				{
					Ev.HitInfo.Component = M;
					Ev.HitInfo.HitObjectHandle = FActorInstanceHandle(E);
				}
			}
			Target->TakeDamage(H.Damage, Ev, Inst, Causer);
		}
		else
		{
			Target->TakeDamage(H.Damage, FDamageEvent(), Inst, Causer);
		}
	}

	void DeliverHit(AActor* Target, const FEyeNetHit& H)
	{
		if (!IsValid(Target)) { return; }
		if (AEyeSurvivor* S = Cast<AEyeSurvivor>(Target))
		{
			if (!S->IsLocallyControlled())
			{
				if (AEyeTerraController* PC = Cast<AEyeTerraController>(S->GetController()))
				{
					PC->Client_Hit(S, H);
				}
				return;
			}
		}
		ApplyHit(Target, H);
	}

	FString NameOf(const AActor* Actor)
	{
		const APawn* P = Cast<APawn>(Actor);
		if (P && P->GetPlayerState())
		{
			FString N = P->GetPlayerState()->GetPlayerName().ToUpper();
			if (N.Len() > 18) { N = N.Left(18); }
			if (!N.IsEmpty()) { return N; }
			return FString::Printf(TEXT("GIOCATORE %d"), P->GetPlayerState()->GetPlayerId() % 100);
		}
		return TEXT("GIOCATORE");
	}

	void PackVoxels(const TArray<FIntVector>& V, const TArray<uint8>& T, int32 From, int32 Count, TArray<uint8>& Out)
	{
		Out.Reset(Count * 11);
		for (int32 i = From; i < From + Count; ++i)
		{
			const FIntVector& P = V[i];
			const int32 X = P.X, Y = P.Y;
			const uint16 Z = (uint16)FMath::Clamp(P.Z, 0, 65535);
			Out.Append(reinterpret_cast<const uint8*>(&X), 4);
			Out.Append(reinterpret_cast<const uint8*>(&Y), 4);
			Out.Append(reinterpret_cast<const uint8*>(&Z), 2);
			Out.Add(T[i]);
		}
	}

	void ApplyVoxels(const UObject* Ctx, const TArray<uint8>& Data)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return; }
		FApplyScope Scope;
		for (int32 o = 0; o + 11 <= Data.Num(); o += 11)
		{
			int32 X, Y;
			uint16 Z;
			FMemory::Memcpy(&X, &Data[o], 4);
			FMemory::Memcpy(&Y, &Data[o + 4], 4);
			FMemory::Memcpy(&Z, &Data[o + 8], 2);
			W->ApplyRemoteVoxel(FIntVector(X, Y, Z), Data[o + 10]);
		}
		W->FlushRemoteFalls();   // (Claude di Simo) i pezzi caduti altrove qui cadono davvero
	}
}

// ======================================================================
// Lo stato della partita
// ======================================================================
AEyeNetState::AEyeNetState()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;
}

AEyeNetState* AEyeNetState::Get(const UObject* Ctx)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	return W ? Cast<AEyeNetState>(W->GetGameState()) : nullptr;
}

void AEyeNetState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEyeNetState, DayTime);
	DOREPLIFETIME(AEyeNetState, Ships);
	DOREPLIFETIME(AEyeNetState, Wings);
	DOREPLIFETIME(AEyeNetState, Designs);
	DOREPLIFETIME(AEyeNetState, Holes);
	DOREPLIFETIME(AEyeNetState, HostFaction);
	DOREPLIFETIME(AEyeNetState, Conquest);
	DOREPLIFETIME(AEyeNetState, Frontline);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Beasts);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Giants);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Pirates);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Colossi);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Fighters);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Sky);   // (Claude di Simo)
	DOREPLIFETIME(AEyeNetState, Trenches);   // (Claude di Simo)
}

void AEyeNetState::OnRep_ReplicatedHasBegunPlay()
{
	// chi entra: il mondo (uguale a quello di chi ospita) lo costruisce da se', prima che tutto cominci
	if (!HasAuthority() && !bWorldSpawned)
	{
		bWorldSpawned = true;
		EyeNet::SpawnWorld(GetWorld());
		UE_LOG(LogEyeNet, Log, TEXT("Entrato in partita: mondo costruito qui"));
	}
	Super::OnRep_ReplicatedHasBegunPlay();
}

void AEyeNetState::BeginPlay()
{
	Super::BeginPlay();
}

int32 AEyeNetState::LocalOrigin(const UObject* Ctx)
{
	AEyeTerraController* PC = EyeNet::LocalController(Ctx);
	return (PC && PC->PlayerState) ? PC->PlayerState->GetPlayerId() : -1;
}

void AEyeNetState::OnLocalVoxel(const FIntVector& V, uint8 Type)
{
	OutV.Add(V);
	OutT.Add(Type);
	if (HasAuthority()) { History.Add(V, Type == AEyeVoxelWorld::FallMark ? 0 : Type); }   // chi entra dopo trova solo il buco
}

void AEyeNetState::OnBaseMark(const FIntVector& V, uint8 Mark, int32 Half)
{
	OutV.Add(V);
	OutT.Add(Mark);
	for (auto It = History.CreateIterator(); It; ++It)
	{
		const FIntVector D = It.Key() - V;
		if (D.X >= -Half && D.X < Half && D.Y >= -Half && D.Y < Half && D.Z >= -1) { It.RemoveCurrent(); }
	}
}

void AEyeNetState::OnLocalBoom(const FVector& Center, float Radius)
{
	if (HasAuthority())
	{
		Multicast_Boom(Center, Radius, LocalOrigin(this));
	}
	else if (AEyeTerraController* PC = EyeNet::LocalController(this))
	{
		PC->Server_Boom(Center, Radius);
	}
}

void AEyeNetState::ServerBoom(const FVector& Center, float Radius, int32 Origin)
{
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		EyeNet::FApplyScope Scope;
		W->DetonateFX(Center, Radius);
	}
	Multicast_Boom(Center, Radius, Origin);
}

void AEyeNetState::Multicast_Boom_Implementation(FVector_NetQuantize Center, float Radius, int32 Origin)
{
	if (HasAuthority() || Origin == LocalOrigin(this)) { return; }
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		EyeNet::FApplyScope Scope;
		W->DetonateFX(Center, Radius);
	}
}

void AEyeNetState::ServerVoxels(const TArray<uint8>& Data, int32 Origin)
{
	FlushVoxels();   // prima quello che si e' rotto qui: l'ordine conta
	EyeNet::ApplyVoxels(this, Data);
	for (int32 o = 0; o + 11 <= Data.Num(); o += 11)
	{
		int32 X, Y;
		uint16 Z;
		FMemory::Memcpy(&X, &Data[o], 4);
		FMemory::Memcpy(&Y, &Data[o + 4], 4);
		FMemory::Memcpy(&Z, &Data[o + 8], 2);
		History.Add(FIntVector(X, Y, Z), Data[o + 10] == AEyeVoxelWorld::FallMark ? 0 : Data[o + 10]);
		for (FHistorySend& Q : HistorySends)
		{
			const AEyeTerraController* PC = Q.PC.Get();
			if (PC && PC->PlayerState && PC->PlayerState->GetPlayerId() == Origin) { continue; }   // chi l'ha rotto lo sa gia'
			Q.V.Add(FIntVector(X, Y, Z));
			Q.T.Add(Data[o + 10]);
		}
	}
}

void AEyeNetState::Multicast_Bullet_Implementation(FVector_NetQuantize Start, FVector_NetQuantize Vel, FColor Color, float Explode, uint8 Rite)
{
	if (HasAuthority()) { return; }
	if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
	{
		D->FireCosmetic(Start, Vel, FLinearColor(Color), Explode, Rite);
	}
}

void AEyeNetState::Multicast_Feed_Implementation(const FString& Text, AActor* Killer, AActor* Victim)
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me) { return; }
	if (Killer && Killer == Me && Victim != Me)
	{
		Me->AddKill(500, TEXT("GIOCATORE UCCISO"), false);
	}
	Me->ShowMessage(Text, 3.5f, false);
}

void AEyeNetState::SendHistoryTo(AEyeTerraController* PC)
{
	if (!PC) { return; }
	FHistorySend& S = HistorySends.AddDefaulted_GetRef();
	S.PC = PC;
	S.V.Reserve(History.Num());
	S.T.Reserve(History.Num());
	// (Claude di Manu) prima le caserme (rase, o di un'altra fazione), poi i blocchi rotti
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
		for (int32 p = 0; p < Sites.Num(); ++p)
		{
			const EyeBase::FState St = EyeBase::StateOf(Sites[p], p);
			if (St.Style == Sites[p].Start && !St.bRazed) { continue; }
			S.V.Add(FIntVector(Sites[p].At.X, Sites[p].At.Y, Sites[p].Ground));
			S.T.Add((uint8)(AEyeVoxelWorld::BaseMark + St.Style + (St.bRazed ? 4 : 0)));
		}
	}
	for (const TPair<FIntVector, uint8>& It : History)
	{
		S.V.Add(It.Key);
		S.T.Add(It.Value);
	}
	UE_LOG(LogEyeNet, Log, TEXT("Spedisco %d blocchi cambiati a chi e' appena entrato"), S.V.Num());
}

namespace EyeNetDbg { int32 VoxBytes = 0, HistBytes = 0, VoxPackets = 0; double At = 0.0; }

namespace
{
	// (Claude di Simo) i blocchi distrutti partono a pacchi piccoli e solo se la connessione ha spazio: prima andavano a pacchi da
	// 16 KB anche a connessione piena (affidabili: Unreal li manda comunque) e intanto i soldati delle battaglie restavano senza
	// pacchetti per 5-15 s. Se la coda si allunga troppo partono lo stesso.
	constexpr int32 FlushPerPacket = 400;
	/** (Claude di Simo) Quanti messaggi obbligatori aspettano ancora risposta. A 512 Unreal CHIUDE il collegamento: chi entrava con un computer
	 *  lento (il mondo si costruisce in 10 secondi) veniva buttato fuori dai blocchi rotti che continuavano a partire. -1: canale non ancora aperto. */
	int32 Unanswered(UNetConnection* C, AActor* A)
	{
		const UActorChannel* Ch = C && A ? C->FindActorChannelRef(A) : nullptr;
		return Ch ? Ch->NumOutRec : -1;
	}
	constexpr int32 MaxUnanswered = 60;
	/** Wait: da quanto si aspetta. Se la linea e' sempre piena di altre cose, ogni tanto un pacchetto parte lo stesso. */
	bool HasRoom(UNetConnection* C, AActor* A, float Wait)
	{
		const int32 N = Unanswered(C, A);
		return N >= 0 && ((N < MaxUnanswered && C->IsNetReady(false)) || (N < 20 && Wait > 0.4f));
	}
}

void AEyeNetState::FlushVoxels()
{
	if (OutV.Num() == 0) { return; }
	if (HasAuthority())   // chi ospita: ognuno ha la sua coda (SendBlocks)
	{
		for (FHistorySend& Q : HistorySends) { Q.V.Append(OutV); Q.T.Append(OutT); }
		OutV.Reset();
		OutT.Reset();
		return;
	}
	AEyeTerraController* PC = EyeNet::LocalController(this);
	OutWait += GetWorld()->GetDeltaSeconds();
	if (!PC || !HasRoom(PC->GetNetConnection(), PC, OutWait)) { return; }
	OutWait = 0.f;
	const int32 N = FMath::Min(OutV.Num(), FlushPerPacket);
	TArray<uint8> Data;
	EyeNet::PackVoxels(OutV, OutT, 0, N, Data);
	OutV.RemoveAt(0, N, EAllowShrinking::No);
	OutT.RemoveAt(0, N, EAllowShrinking::No);
	PC->Server_Voxels(Data);
}

// LE PROVE di chi entra. -EyeLineaTest: dopo 15 secondi la linea muore, e si deve rientrare. -EyeTanaDuo (a tutti e due): va alla tana del nido
void AEyeNetState::NetTests(AEyeSurvivor* Me, float Dt)
{
	static const bool bLine = FParse::Param(FCommandLine::Get(), TEXT("EyeLineaTest")), bLair = FParse::Param(FCommandLine::Get(), TEXT("EyeTanaDuo"));
	static float T = 0.f;
	static int32 Step = 0;
	if (!bLine && !bLair) { return; }
	T += Dt;
	if (bLair && Step == 0 && T > 6.f)
	{
		FVector At;
		if (EyeLairs::LairSpot(this, 0, 1, At)) { Me->Teleport(At + FVector(3500.f, 0.f, 800.f)); UE_LOG(LogEyeNet, Display, TEXT("EyeTanaDuo: chi entra va alla tana")); }
		Step = 1;
	}
	if (bLair) { Me->Heal(100.f); }
#if DO_ENABLE_NET_TEST
	if (bLine && Step == 0 && T > 15.f)
	{
		Step = 1;
		UE_LOG(LogEyeNet, Display, TEXT("EyeLineaTest: la linea muore adesso, sono a %s"), *Me->GetActorLocation().ToCompactString());
		FPacketSimulationSettings Dead;
		Dead.PktLoss = 100;
		Dead.PktIncomingLoss = 100;
		GetWorld()->GetNetDriver()->SetPacketSimulationSettings(Dead);
	}
#endif
}

// -EyeArmiOspite (chi ospita): ogni 4 secondi un nemico fermo davanti a chi e' entrato, da colpire con -EyeArmiTest
void AEyeNetState::HostTests(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeArmiOspite"));
	static float T = 0.f;
	AEyeTerraDirector* D = bOn ? AEyeTerraDirector::Get(this) : nullptr;
	if (!D || (T += Dt) < 4.f) { return; }
	T = 0.f;
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (AEyeSurvivor* P : All)
	{
		if (!P->IsRemoteCopy() || !P->IsReady()) { continue; }
		if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, P->GetActorLocation() + FVector(500.f, 0.f, 30.f))) { E->MakeSoldier((P->GetFaction() + 1) % 3, false); E->DebugCalm(); }
	}
}

void AEyeNetState::SendBlocks(float Dt)
{
	for (int32 i = HistorySends.Num() - 1; i >= 0; --i)
	{
		FHistorySend& Q = HistorySends[i];
		AEyeTerraController* PC = Q.PC.Get();
		if (!PC) { HistorySends.RemoveAt(i); continue; }
		if (Q.Next >= Q.V.Num()) { Q.V.Reset(); Q.T.Reset(); Q.Next = 0; continue; }
		Q.Wait += Dt;
		if (!HasRoom(PC->GetNetConnection(), PC, Q.Wait)) { continue; }
		Q.Wait = 0.f;
		const int32 N = FMath::Min(FlushPerPacket * 2, Q.V.Num() - Q.Next);
		TArray<uint8> Data;
		EyeNet::PackVoxels(Q.V, Q.T, Q.Next, N, Data);
		Q.Next += N;
		if (Q.Next > 40000) { Q.V.RemoveAt(0, Q.Next, EAllowShrinking::No); Q.T.RemoveAt(0, Q.Next, EAllowShrinking::No); Q.Next = 0; }
		EyeNetDbg::HistBytes += Data.Num();
		++EyeNetDbg::VoxPackets;
		PC->Client_Voxels(Data);
	}
	// la spia: se una coda si allunga davvero, nel registro si vede quale
	WatchT -= Dt;
	UNetDriver* ND = GetWorld()->GetNetDriver();
	if (WatchT > 0.f || !ND) { return; }
	WatchT = 1.f;
	for (UNetConnection* C : ND->ClientConnections)
	{
		const int32 A = Unanswered(C, this), B = C ? Unanswered(C, C->PlayerController) : 0;
		if (A > 150 || B > 150) { UE_LOG(LogEyeNet, Warning, TEXT("Coda lunga: stato %d, giocatore %d (a 512 cade la linea)"), A, B); }
	}
}

void AEyeNetState::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!EyeNet::IsNet(this))
	{
		OutV.Reset();
		OutT.Reset();
		if (const UEyeSessions* Ses = UEyeSessions::Get(this); Ses && Ses->bRejoining) { if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(TEXT("LINEA CADUTA: STO RIENTRANDO NELLA PARTITA..."), 1.f, true); } }
		return;
	}
	FlushVoxels();
	if (HasAuthority()) { SendBlocks(DeltaSeconds); HostTests(DeltaSeconds); }
	else if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && Me->IsReady() && !Me->IsDead())
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->FlushEarlyVoxels(); }
		NetTests(Me, DeltaSeconds);
		FVector Spot;
		if (UEyeSessions* Ses = UEyeSessions::Get(this); Ses && Ses->TakeBackSpot(Spot))
		{
			Me->Teleport(Spot + FVector(0.f, 0.f, 60.f));
			Me->ShowMessage(TEXT("SEI RIENTRATO NELLA PARTITA"), 4.f, true);
			UE_LOG(LogEyeNet, Display, TEXT("Rientro: di nuovo nella partita, a %s"), *Spot.ToCompactString());
		}
	}

	AEyeTerraSky* TSky = AEyeTerraSky::Get(this);
	TimeClock -= DeltaSeconds;
	if (HasAuthority())
	{
		if (TSky && TimeClock <= 0.f)
		{
			TimeClock = 1.f;
			DayTime = TSky->DayTime;
		}
		// il mondo va tenuto vivo anche attorno agli altri giocatori (blocchi, nemici, luoghi)
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			W->ExtraFoci.Reset();
			TArray<AEyeSurvivor*> All;
			EyeNet::Survivors(this, All);
			for (AEyeSurvivor* S : All)
			{
				if (!S->IsLocallyControlled()) { W->ExtraFoci.Add(S->GetActorLocation()); }
			}
		}
		static const bool bDbgV = FParse::Param(FCommandLine::Get(), TEXT("EyeHordeNet"));
		const double NowV = FPlatformTime::Seconds();
		if (bDbgV && NowV - EyeNetDbg::At >= 1.0)
		{
			if (EyeNetDbg::VoxBytes + EyeNetDbg::HistBytes > 2000) { UE_LOG(LogTemp, Display, TEXT("EyeHordeSec: blocchi in rete: %d B in %d pacchetti, storia %d B (in coda %d)"), EyeNetDbg::VoxBytes, EyeNetDbg::VoxPackets, EyeNetDbg::HistBytes, OutV.Num()); }
			EyeNetDbg::At = NowV; EyeNetDbg::VoxBytes = EyeNetDbg::HistBytes = EyeNetDbg::VoxPackets = 0;
		}
	}
	else if (TSky && DayTime >= 0.f)
	{
		// l'ora la decide chi ospita: se ci si allontana troppo si riallinea
		float D = DayTime - TSky->DayTime;
		if (D > 0.5f) { D -= 1.f; }
		if (D < -0.5f) { D += 1.f; }
		if (FMath::Abs(D) > 0.004f) { TSky->SetTimeOfDay(TSky->DayTime + D); }
	}
}

// ======================================================================
// Il controllore: i messaggi da e per il server, il menu
// ======================================================================
void AEyeTerraController::Server_Hit_Implementation(AActor* Target, const FEyeNetHit& Hit)
{
	EyeNet::DeliverHit(Target, Hit);
}

void AEyeTerraController::Client_Hit_Implementation(AActor* Target, const FEyeNetHit& Hit)
{
	EyeNet::ApplyHit(Target, Hit);
}

void AEyeTerraController::Server_Voxels_Implementation(const TArray<uint8>& Data)
{
	if (AEyeNetState* S = AEyeNetState::Get(this))
	{
		S->ServerVoxels(Data, PlayerState ? PlayerState->GetPlayerId() : -2);
	}
}

void AEyeTerraController::Client_Voxels_Implementation(const TArray<uint8>& Data)
{
	if (!AEyeVoxelWorld::Get(this)) { EarlyVoxels.Add(Data); return; }
	FlushEarlyVoxels();
	EyeNet::ApplyVoxels(this, Data);
}

void AEyeTerraController::FlushEarlyVoxels()
{
	if (EarlyVoxels.Num() == 0 || !AEyeVoxelWorld::Get(this)) { return; }
	UE_LOG(LogEyeNet, Display, TEXT("Blocchi arrivati prima del mondo: %d pacchetti messi adesso"), EarlyVoxels.Num());
	for (const TArray<uint8>& Data : EarlyVoxels) { EyeNet::ApplyVoxels(this, Data); }
	EarlyVoxels.Reset();
}

void AEyeTerraController::Server_Boom_Implementation(FVector_NetQuantize Center, float Radius)
{
	if (AEyeNetState* S = AEyeNetState::Get(this))
	{
		EyeNet::FBoomScope Whose(GetPawn());
		S->ServerBoom(Center, FMath::Clamp(Radius, 10.f, 2000.f), PlayerState ? PlayerState->GetPlayerId() : -2);
	}
}

void AEyeTerraController::Client_AddKill_Implementation(int32 Points, const FString& How, bool bInnocent)
{
	if (AEyeSurvivor* S = Cast<AEyeSurvivor>(GetPawn()))
	{
		S->AddKill(Points, How, bInnocent);
	}
}

void AEyeTerraController::Server_Died_Implementation(AActor* Killer)
{
	AEyeNetState* S = AEyeNetState::Get(this);
	if (!S) { return; }
	const FString Me = EyeNet::NameOf(GetPawn());
	FString Text;
	if (Killer && Killer->IsA<AEyeSurvivor>() && Killer != GetPawn())
	{
		Text = FString::Printf(TEXT("%s HA UCCISO %s"), *EyeNet::NameOf(Killer), *Me);
	}
	else
	{
		Text = FString::Printf(TEXT("%s E' MORTO"), *Me);
	}
	S->Multicast_Feed(Text, Killer, GetPawn());
}

void AEyeTerraController::Server_Drive_Implementation(AActor* Vehicle, bool bEnter)
{
	if (AEyeVehicle* V = Cast<AEyeVehicle>(Vehicle))
	{
		V->ServerSetDriver(bEnter ? Cast<AEyeSurvivor>(GetPawn()) : nullptr, this);
	}
}

void AEyeTerraController::Server_Ride_Implementation(AActor* Vehicle, int32 Seat, bool bOn)
{
	if (AEyeVehicle* V = Cast<AEyeVehicle>(Vehicle))
	{
		V->ServerSetPassenger(Cast<AEyeSurvivor>(GetPawn()), Seat, bOn);
	}
}

void AEyeTerraController::Server_GunnerFire_Implementation(AActor* Vehicle, FVector_NetQuantizeNormal Dir)
{
	AEyeVehicle* V = Cast<AEyeVehicle>(Vehicle);
	AEyeSurvivor* Me = Cast<AEyeSurvivor>(GetPawn());
	if (!V || !Me || V->GetPassenger(1) != Me) { return; }
	// spara chi muove il carro: se lo guida un altro giocatore che entra, glielo si manda; se no lo fa chi ospita
	AEyeSurvivor* Drv = V->GetNetDriver();
	AEyeTerraController* DrvPC = Drv ? Cast<AEyeTerraController>(Drv->GetController()) : nullptr;
	if (DrvPC && !DrvPC->IsLocalController()) { DrvPC->Client_GunnerFire(V, Dir, Me); }
	else { V->GunnerFire(Dir, Me); }
}

void AEyeTerraController::Client_GunnerFire_Implementation(AActor* Vehicle, FVector_NetQuantizeNormal Dir, AActor* Gunner)
{
	if (AEyeVehicle* V = Cast<AEyeVehicle>(Vehicle)) { V->GunnerFire(Dir, Gunner); }
}

void AEyeTerraController::Server_VehicleState_Implementation(AActor* Vehicle, const FEyeNetVehicle& State)
{
	AEyeVehicle* V = Cast<AEyeVehicle>(Vehicle);
	if (V && V->GetNetDriver() == GetPawn())
	{
		V->ReceiveState(State);
	}
}

int32 UEyeSessions::GetFaction() const
{
	int32 F = 0;
	if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Faction"), F, GGameUserSettingsIni); }
	FParse::Value(FCommandLine::Get(), TEXT("EyeFaction="), F);   // le prove in rete: due fazioni sullo stesso PC
	return FMath::Clamp(F, 0, (int32)EyeFaction::Count - 1);
}

void UEyeSessions::SetFaction(int32 F)
{
	if (GConfig)
	{
		GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Faction"), FMath::Clamp(F, 0, (int32)EyeFaction::Count - 1), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void AEyeNetState::SetWing(const FEyeNetWing& W)
{
	for (FEyeNetWing& E : Wings)
	{
		if (E.Owner == W.Owner) { E = W; ForceNetUpdate(); return; }
	}
	Wings.Add(W);
	ForceNetUpdate();
}

void AEyeNetState::SetShip(const FEyeNetShip& S)
{
	FEyeNetShip* E = Ships.FindByPredicate([&S](const FEyeNetShip& O) { return O.Owner == S.Owner; });
	if (E) { *E = S; } else { Ships.Add(S); }
	ForceNetUpdate();
}

void AEyeNetState::SetDesign(int32 PlayerId, const TArray<FEyeNetShipEdit>& Pieces)
{
	FEyeNetShipDesign* E = Designs.FindByPredicate([PlayerId](const FEyeNetShipDesign& O) { return O.Owner == PlayerId; });
	if (!E) { E = &Designs.AddDefaulted_GetRef(); E->Owner = PlayerId; }
	E->Pieces = Pieces;
	ForceNetUpdate();
}

void AEyeNetState::SetHoles(const FEyeNetShipHoles& H)
{
	FEyeNetShipHoles* E = Holes.FindByPredicate([&H](const FEyeNetShipHoles& O) { return O.Owner == H.Owner; });
	if (E) { *E = H; } else { Holes.Add(H); }
	ForceNetUpdate();
}

void AEyeTerraController::Server_ShipHoles_Implementation(const FEyeNetShipHoles& H)
{
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS || !PlayerState || H.Bits.Num() > 1500) { return; }
	FEyeNetShipHoles C = H;
	C.Owner = PlayerState->GetPlayerId();
	NS->SetHoles(C);
}

void AEyeNetState::ForgetPlayer(int32 PlayerId)
{
	Holes.RemoveAll([PlayerId](const FEyeNetShipHoles& O) { return O.Owner == PlayerId; });
	Ships.RemoveAll([PlayerId](const FEyeNetShip& O) { return O.Owner == PlayerId; });
	Wings.RemoveAll([PlayerId](const FEyeNetWing& O) { return O.Owner == PlayerId; });
	Designs.RemoveAll([PlayerId](const FEyeNetShipDesign& O) { return O.Owner == PlayerId; });
	ForceNetUpdate();
}

void AEyeTerraController::Server_Wing_Implementation(const FEyeNetWing& W)
{
	// la nave personale: il padrone manda lo stato, il server lo passa a tutti
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS || !PlayerState) { return; }
	FEyeNetWing C = W;
	C.Owner = PlayerState->GetPlayerId();
	NS->SetWing(C);
}

void AEyeTerraController::Server_Ship_Implementation(const FEyeNetShip& S)
{
	// (Claude di Manu) la nave-casa di questo giocatore: il padrone manda lo stato, il server lo passa a tutti
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!NS || !PlayerState) { return; }
	FEyeNetShip C = S;
	C.Owner = PlayerState->GetPlayerId();
	NS->SetShip(C);
}

void AEyeTerraController::Server_Shot_Implementation(const FEyeNetShot& Shot)
{
	if (AEyeSurvivor* S = Cast<AEyeSurvivor>(GetPawn()))
	{
		S->Multicast_Shot(Shot);
		if (Shot.Gun == 207 && Shot.Ends.Num() > 0 && FMath::RoundToInt(Shot.Ends[0].X) == 3) { return; }   // (Claude di Manu) dice solo che piccone ha in mano: non fa rumore
		// gli spari si sentono: chi e' vicino viene a vedere
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (FVector::Dist(It->GetActorLocation(), S->GetActorLocation()) < 7000.f) { It->Alert(S->GetActorLocation()); }
		}
	}
}

void AEyeTerraController::OpenEyeMenu(bool bPause)
{
	if (!IsLocalController() || !GEngine || !GEngine->GameViewport) { return; }
	CloseEyeMenu();
	EyeMenu = SNew(SEyeMenu).Owner(this).Pause(bPause);
	MenuOverlay = SNew(SWeakWidget).PossiblyNullContent(EyeMenu.ToSharedRef());
	GEngine->GameViewport->AddViewportWidgetContent(MenuOverlay.ToSharedRef(), 50);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(EyeMenu);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	bShowMouseCursor = true;
	FlushPressedKeys();
	// (Claude di Simo) PAUSA VERA: da soli il mondo si ferma (in rete no: gli altri continuano a giocare)
	if (bPause && !FString(FCommandLine::Get()).Contains(TEXT("Test")) && GetWorld() && GetWorld()->GetNetMode() == NM_Standalone) { UGameplayStatics::SetGamePaused(this, true); }
}

void AEyeTerraController::CloseEyeMenu()
{
	if (MenuOverlay.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(MenuOverlay.ToSharedRef());
	}
	const bool bWasOpen = EyeMenu.IsValid();
	if (GetWorld() && GetWorld()->GetNetMode() == NM_Standalone && UGameplayStatics::IsGamePaused(this)) { UGameplayStatics::SetGamePaused(this, false); }   // (Claude di Simo)
	MenuOverlay.Reset();
	EyeMenu.Reset();
	if (bWasOpen)
	{
		SetInputMode(FInputModeGameOnly());
		bShowMouseCursor = false;
		FlushPressedKeys();
	}
}

void AEyeTerraController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (IsLocalController()) { EyePhoto::Close(); }
	CloseEyeMenu();
	Super::EndPlay(Reason);
}

// ======================================================================
// Le partite
// ======================================================================
UEyeSessions* UEyeSessions::Get(const UObject* Ctx)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UEyeSessions>() : nullptr;
}

IOnlineSessionPtr UEyeSessions::Sessions() const
{
	IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld());
	return OSS ? OSS->GetSessionInterface() : nullptr;
}

bool UEyeSessions::HasSteam() const
{
	if (FParse::Param(FCommandLine::Get(), TEXT("nosteam"))) { return false; }
	IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld());
	return OSS && OSS->GetSubsystemName() == FName(TEXT("STEAM"));
}

FString UEyeSessions::GetMyName() const
{
	IOnlineSubsystem* OSS = Online::GetSubsystem(GetWorld());
	IOnlineIdentityPtr Id = OSS ? OSS->GetIdentityInterface() : nullptr;
	return Id.IsValid() ? Id->GetPlayerNickname(0) : FString();
}

void UEyeSessions::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UEyeSessions::OnNetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &UEyeSessions::OnTravelFailure);
	}
	// gli inviti di Steam (dalla lista amici): si entra direttamente
	if (IOnlineSubsystem* OSS = IOnlineSubsystem::Get())
	{
		if (IOnlineSessionPtr S = OSS->GetSessionInterface())
		{
			InviteHandle = S->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UEyeSessions::OnInviteAccepted));
		}
	}
}

void UEyeSessions::Deinitialize()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	Super::Deinitialize();
}

void UEyeSessions::OnNetworkFailure(UWorld* World, UNetDriver* Driver, ENetworkFailure::Type Type, const FString& Error)
{
	UE_LOG(LogEyeNet, Warning, TEXT("Rete: %s"), *Error);
	Status = (Type == ENetworkFailure::ConnectionLost || Type == ENetworkFailure::ConnectionTimeout)
		? FString(TEXT("COLLEGAMENTO PERSO CON LA PARTITA."))
		: FString::Printf(TEXT("ERRORE DI RETE: %s"), *Error);
	// (Claude di Simo) LA LINEA CADUTA: prima si prova a rientrare nella stessa partita; se non c'e' piu', la storia continua qui
	if (bRejoining) { return; }   // una prova andata male: la prossima la fa ScheduleRejoin
	static const bool bNoMenu = FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
	const bool bDropped = Type == ENetworkFailure::ConnectionLost || Type == ENetworkFailure::ConnectionTimeout || Type == ENetworkFailure::FailureReceived;
	if (World && World->GetNetMode() == NM_Client && (bMenuDone || bNoMenu) && bDropped)
	{
		if (LastAddress.IsEmpty() && Driver && Driver->ServerConnection) { LastAddress = Driver->ServerConnection->LowLevelGetRemoteAddress(true); }
		if (!LastAddress.IsEmpty())
		{
			bRejoining = true;
			bMenuDone = true;
			bBusy = false;
			RejoinUntil = FPlatformTime::Seconds() + (Type == ENetworkFailure::ConnectionLost ? 15.0 : 70.0);   // chiusa apposta: poco; linea caduta: di piu'
			const AEyeSurvivor* Me = EyeNet::LocalSurvivor(World);
			bBackSpot = Me && !Me->IsDead() && Me->IsReady() && !Me->GetDriving() && AEyeTerraSpace::AltitudeOf(World, Me->GetActorLocation()) < 3000.f;
			if (bBackSpot) { BackSpot = Me->GetActorLocation(); }
			Status = TEXT("LINEA CADUTA: STO RIENTRANDO...");
			UE_LOG(LogEyeNet, Display, TEXT("Rientro: linea caduta, riprovo con %s"), *LastAddress);
			return;
		}
	}
	// (Claude di Manu) ero entrato in una partita gia' iniziata e chi ospitava e' uscito: la storia continua da me
	// (ne ho la copia in Saved/EyeGuerra.sav); riapro subito la partita, e l'altro rientra da me con ENTRA
	const bool bWasPlayingAsClient = World && World->GetNetMode() == NM_Client && bMenuDone;
	if (bWasPlayingAsClient && (Type == ENetworkFailure::ConnectionLost || Type == ENetworkFailure::ConnectionTimeout || Type == ENetworkFailure::FailureReceived))
	{
		bContinueAsHost = true;
		Status = TEXT("CHI OSPITAVA E' USCITO: LA STORIA CONTINUA DA TE. ORA OSPITI TU (L'ALTRO RIENTRA CON 'ENTRA').");
		UE_LOG(LogEyeNet, Display, TEXT("Rete: chi ospitava e' uscito, continuo io la storia"));
	}
	bMenuDone = false;
	bBusy = false;
}

void UEyeSessions::ScheduleRejoin(float After)
{
	const int32 Turn = ++RejoinTurn;
	TWeakObjectPtr<UEyeSessions> Self(this);
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Self, Turn](float)
	{
		if (Self.IsValid() && Self->bRejoining && Self->RejoinTurn == Turn) { Self->TryRejoin(); }
		return false;
	}), After);
}

void UEyeSessions::TryRejoin()
{
	UWorld* W = GetWorld();
	if (!W || W->GetNetMode() == NM_Client) { return; }
	if (FPlatformTime::Seconds() > RejoinUntil)
	{
		bRejoining = false;
		LastAddress.Reset();
		bTellContinued = true;
		UE_LOG(LogEyeNet, Display, TEXT("Rientro: la partita non c'e' piu', continuo io la storia"));
		const FString Keep = TEXT("CHI OSPITAVA E' USCITO: LA STORIA CONTINUA DA TE. ORA OSPITI TU (L'ALTRO RIENTRA CON 'ENTRA').");
		Host();
		if (Status.IsEmpty()) { Status = Keep; }
		return;
	}
	UE_LOG(LogEyeNet, Display, TEXT("Rientro: provo %s"), *LastAddress);
	if (APlayerController* PC = W->GetFirstPlayerController()) { PC->ClientTravel(LastAddress, TRAVEL_Absolute); }
	ScheduleRejoin(14.f);   // se non risponde nessuno si riprova
}

void UEyeSessions::RejoinDone()
{
	bRejoining = false;
	++RejoinTurn;
	bMenuDone = true;
	Status.Reset();
}

bool UEyeSessions::TakeBackSpot(FVector& Out)
{
	if (!bBackSpot || bRejoining) { return false; }
	bBackSpot = false;
	Out = BackSpot;
	return true;
}

void UEyeSessions::OnTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
	UE_LOG(LogEyeNet, Warning, TEXT("Viaggio fallito: %s"), *Error);
	if (bRejoining) { return; }
	Status = TEXT("NON SONO RIUSCITO A ENTRARE NELLA PARTITA.");
	bMenuDone = false;
	bBusy = false;
}

void UEyeSessions::PlayConquestAlone()
{
	bMenuDone = true;
	Status.Reset();
	EyeFrontline::SetWanted(true);
	UGameplayStatics::OpenLevel(GetWorld(), FName(TerraMap), true);
}

void UEyeSessions::Host()
{
	bMenuDone = true;
	Status.Reset();
	IOnlineSessionPtr S = HasSteam() ? Sessions() : nullptr;
	if (!S.IsValid())
	{
		// senza Steam: si apre la partita sulla porta 7777 (gli altri entrano con l'IP)
		UGameplayStatics::OpenLevel(GetWorld(), FName(TerraMap), true, TEXT("listen"));
		return;
	}
	bBusy = true;
	if (S->GetNamedSession(NAME_GameSession))
	{
		DestroyHandle = S->AddOnDestroySessionCompleteDelegate_Handle(FOnDestroySessionCompleteDelegate::CreateUObject(this, &UEyeSessions::OnDestroyThenHost));
		S->DestroySession(NAME_GameSession);
		return;
	}
	CreateNow();
}

void UEyeSessions::OnDestroyThenHost(FName Name, bool bOk)
{
	if (IOnlineSessionPtr S = Sessions()) { S->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle); }
	CreateNow();
}

void UEyeSessions::CreateNow()
{
	IOnlineSessionPtr S = Sessions();
	if (!S.IsValid()) { bBusy = false; return; }
	FOnlineSessionSettings Set;
	Set.NumPublicConnections = EyeFrontline::Wanted() ? 16 : 8;   // (Claude di Simo) la Conquista: si sale a gradini verso 60 (GAME-LOOP.md)
	Set.bShouldAdvertise = true;
	Set.bAllowJoinInProgress = true;
	Set.bIsLANMatch = false;
	Set.bUsesPresence = true;
	Set.bUseLobbiesIfAvailable = true;
	Set.bAllowJoinViaPresence = true;
	Set.bAllowInvites = true;
	Set.Set(EyeKey, FString(TEXT("1")), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	Set.Set(SETTING_MAPNAME, FString(TEXT("Terra")), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);
	CreateHandle = S->AddOnCreateSessionCompleteDelegate_Handle(FOnCreateSessionCompleteDelegate::CreateUObject(this, &UEyeSessions::OnCreateDone));
	Status = TEXT("APRO LA PARTITA SU STEAM...");
	if (!S->CreateSession(0, NAME_GameSession, Set))
	{
		S->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		OnCreateDone(NAME_GameSession, false);
	}
}

void UEyeSessions::OnCreateDone(FName Name, bool bOk)
{
	if (IOnlineSessionPtr S = Sessions()) { S->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle); }
	bBusy = false;
	UE_LOG(LogEyeNet, Log, TEXT("Partita Steam creata: %d"), bOk ? 1 : 0);
	Status = bOk ? FString() : FString(TEXT("STEAM NON HA APERTO LA PARTITA: GLI ALTRI POSSONO ENTRARE SOLO CON L'IP."));
	UGameplayStatics::OpenLevel(GetWorld(), FName(TerraMap), true, TEXT("listen"));
}

void UEyeSessions::Find()
{
	Found.Reset();
	IOnlineSessionPtr S = HasSteam() ? Sessions() : nullptr;
	if (!S.IsValid())
	{
		Status = TEXT("STEAM NON E' APERTO: APRI STEAM E RIAVVIA IL GIOCO, OPPURE ENTRA CON L'IP.");
		return;
	}
	Search = MakeShared<FOnlineSessionSearch>();
	Search->MaxSearchResults = 200;
	Search->bIsLanQuery = false;
	Search->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);
	Search->QuerySettings.Set(EyeKey, FString(TEXT("1")), EOnlineComparisonOp::Equals);
	FindHandle = S->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UEyeSessions::OnFindDone));
	bSearching = true;
	Status = TEXT("CERCO LE PARTITE...");
	if (!S->FindSessions(0, Search.ToSharedRef()))
	{
		OnFindDone(false);
	}
}

void UEyeSessions::OnFindDone(bool bOk)
{
	if (IOnlineSessionPtr S = Sessions()) { S->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle); }
	bSearching = false;
	Found.Reset();
	if (Search.IsValid())
	{
		for (const FOnlineSessionSearchResult& R : Search->SearchResults)
		{
			FString Key;
			R.Session.SessionSettings.Get(EyeKey, Key);
			if (Key != TEXT("1")) { continue; }
			FFound F;
			F.Host = R.Session.OwningUserName.ToUpper();
			F.MaxPlayers = R.Session.SessionSettings.NumPublicConnections;
			F.Players = F.MaxPlayers - R.Session.NumOpenPublicConnections;
			F.Ping = R.PingInMs;
			Found.Add(F);
		}
	}
	Status = Found.Num() ? FString::Printf(TEXT("%d PARTITE TROVATE"), Found.Num()) : FString(TEXT("NESSUNA PARTITA. CHIEDI AL TUO AMICO DI OSPITARE (O INVITARTI DA STEAM)."));
	UE_LOG(LogEyeNet, Log, TEXT("Ricerca: %d risultati, %d nostri"), Search.IsValid() ? Search->SearchResults.Num() : 0, Found.Num());
}

void UEyeSessions::JoinFound(int32 Index)
{
	IOnlineSessionPtr S = Sessions();
	if (!S.IsValid() || !Search.IsValid()) { return; }
	// l'indice e' fra le partite "nostre": lo ritrovo fra tutti i risultati
	int32 Seen = -1;
	for (const FOnlineSessionSearchResult& R : Search->SearchResults)
	{
		FString Key;
		R.Session.SessionSettings.Get(EyeKey, Key);
		if (Key != TEXT("1")) { continue; }
		if (++Seen != Index) { continue; }
		if (S->GetNamedSession(NAME_GameSession)) { S->DestroySession(NAME_GameSession); }
		JoinHandle = S->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UEyeSessions::OnJoinDone));
		bBusy = true;
		Status = TEXT("ENTRO NELLA PARTITA...");
		S->JoinSession(0, NAME_GameSession, R);
		return;
	}
}

void UEyeSessions::OnInviteAccepted(bool bOk, int32 User, FUniqueNetIdPtr Who, const FOnlineSessionSearchResult& Result)
{
	IOnlineSessionPtr S = Sessions();
	if (!bOk || !S.IsValid()) { return; }
	if (S->GetNamedSession(NAME_GameSession)) { S->DestroySession(NAME_GameSession); }
	JoinHandle = S->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UEyeSessions::OnJoinDone));
	bBusy = true;
	Status = TEXT("ENTRO NELLA PARTITA DEL TUO AMICO...");
	S->JoinSession(0, NAME_GameSession, Result);
}

void UEyeSessions::OnJoinDone(FName Name, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr S = Sessions();
	if (S.IsValid()) { S->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle); }
	bBusy = false;
	FString Url;
	if (Result != EOnJoinSessionCompleteResult::Success || !S.IsValid() || !S->GetResolvedConnectString(Name, Url))
	{
		Status = TEXT("NON SONO RIUSCITO A ENTRARE (PARTITA PIENA O CHIUSA).");
		return;
	}
	bMenuDone = true;
	Status.Reset();
	UE_LOG(LogEyeNet, Log, TEXT("Entro: %s"), *Url);
	LastAddress = Url;
	bBackSpot = false;
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		PC->ClientTravel(Url, TRAVEL_Absolute);
	}
}

void UEyeSessions::JoinAddress(const FString& Address)
{
	FString A = Address.TrimStartAndEnd();
	if (A.IsEmpty())
	{
		Status = TEXT("SCRIVI L'INDIRIZZO DI CHI OSPITA (ES. 93.41.12.7).");
		return;
	}
	bMenuDone = true;
	LastAddress = A;
	bBackSpot = false;
	Status = TEXT("MI COLLEGO...");
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		PC->ClientTravel(A, TRAVEL_Absolute);
	}
}

void UEyeSessions::LeaveToMenu()
{
	if (IOnlineSessionPtr S = Sessions())
	{
		if (S->GetNamedSession(NAME_GameSession)) { S->DestroySession(NAME_GameSession); }
	}
	bMenuDone = false;
	bRejoining = bBackSpot = false;
	LastAddress.Reset();
	UGameplayStatics::OpenLevel(GetWorld(), FName(TerraMap), true);
}

void UEyeSessions::InviteFriends()
{
	IOnlineSubsystem* OSS = HasSteam() ? Online::GetSubsystem(GetWorld()) : nullptr;
	IOnlineExternalUIPtr UI = OSS ? OSS->GetExternalUIInterface() : nullptr;
	if (!UI.IsValid() || !UI->ShowInviteUI(0, NAME_GameSession))
	{
		Status = TEXT("GLI INVITI FUNZIONANO SOLO CON STEAM APERTO E LA PARTITA OSPITATA.");
	}
}

// (Claude di Simo) COLPI FRA GIOCATORI: chi colpisce la navetta di un altro manda il colpo al suo padrone
void AEyeTerraController::Server_WingHit_Implementation(int32 WingOwner, float Amount, FVector_NetQuantize At)
{
	Amount = FMath::Clamp(Amount, 0.f, 200.f);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AEyeTerraController* C = Cast<AEyeTerraController>(It->Get());
		if (!C || !C->PlayerState || C->PlayerState->GetPlayerId() != WingOwner) { continue; }
		if (C->IsLocalController())
		{
			if (AEyeWingShip* W = AEyeWingShip::Mine(this)) { W->ApplyHit(Amount, At); }
		}
		else
		{
			C->Client_WingHit(Amount, At);
		}
		return;
	}
}

void AEyeTerraController::Client_WingHit_Implementation(float Amount, FVector_NetQuantize At)
{
	if (AEyeWingShip* W = AEyeWingShip::Mine(this)) { W->ApplyHit(Amount, At); }
}

// (Claude di Manu) I COLPI SULLA NAVE-CASA DI UN ALTRO: li conta il computer del suo padrone
void AEyeTerraController::Server_ShipHit_Implementation(int32 ShipOwner, float Amount, FVector_NetQuantize Local)
{
	Amount = FMath::Clamp(Amount, 0.f, 200.f);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		AEyeTerraController* C = Cast<AEyeTerraController>(It->Get());
		if (!C || !C->PlayerState || C->PlayerState->GetPlayerId() != ShipOwner) { continue; }
		if (C->IsLocalController()) { C->Client_ShipHit_Implementation(Amount, Local); }
		else { C->Client_ShipHit(Amount, Local); }
		return;
	}
}

void AEyeTerraController::Client_ShipHit_Implementation(float Amount, FVector_NetQuantize Local)
{
	if (AEyeTerraBase* B = AEyeTerraBase::Mine(this)) { B->BlastShip(B->FlyPoint(Local), Amount); }
}
