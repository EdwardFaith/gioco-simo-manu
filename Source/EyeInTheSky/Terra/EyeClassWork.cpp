// EYE IN THE SKY - (Claude di Simo) LE ABILITA' DELLE NOVE CLASSI: vedi EyeClassWork.h
//   -EyeClassiTest -EyeFz=n -EyeKind=k [-EyeConquista]: la classe da davanti intera, coi gusci rotti, senza un braccio, in prima persona e le due abilita'. Foto Classe<f><k>_...
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeClassCast.h"
#include "Terra/EyeClassKit.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeNet.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	/** Una per classe: fazione * 3 + classe - 1 (lo stesso numero in EyeClassCast, nella rete e nelle icone). */
	enum ECode { Turret, Barrage, Hawk, Swords, Sun, Choir, Egg, Cloak, Possess };
	const FEyeClassWork::FInfo GInfo[FEyeClassWork::Num] = {
		{ TEXT("TORRETTA"),            TEXT("una torretta su tre gambe: spara da sola per 45 secondi"), 50.f },
		{ TEXT("BOMBARDAMENTO"),       TEXT("dieci cannonate dal cielo sul punto che guardi"), 32.f },
		{ TEXT("FALCO DA CACCIA"),     TEXT("il drone segna i nemici e si butta su di loro per 25 secondi"), 38.f },
		{ TEXT("PIOGGIA DI SPADE"),    TEXT("cinque secondi di spade sul punto che guardi"), 28.f },
		{ TEXT("COLONNA DI SOLE"),     TEXT("cinque secondi: una colonna di luce segue il punto che guardi"), 30.f },
		{ TEXT("CORO"),                TEXT("sei secondi: cura chi sta nel cerchio e fa tremare i nemici; a tempo curi il doppio"), 24.f },
		{ TEXT("UOVO DI SOLDATI"),     TEXT("dopo quattro secondi ne escono dodici soldati, se nessuno lo rompe"), 50.f },
		{ TEXT("MIMETISMO"),           TEXT("nove secondi invisibile; il primo colpo fa sei volte il danno"), 22.f },
		{ TEXT("PARASSITA"),           TEXT("entri nel corpo di chi guardi: combatte per te 20 secondi"), 26.f } };
	const FEyeClassWork::FInfo GGift[FEyeClassWork::Num] = {
		{ TEXT("RATTOPPO"),            TEXT("ogni blocco e nemico che rompi ti ripara l'armatura"), 0.f },
		{ TEXT("PIANTATO"),            TEXT("fermo: 20% di danno in piu', e nessuno ti sposta"), 0.f },
		{ TEXT("OCCHIO DEL FALCO"),    TEXT("chi colpisci e' segnato per tutta la squadra: 35% di danno in piu'"), 0.f },
		{ TEXT("OCCHIO PER OCCHIO"),   TEXT("chi ti ferisce resta legato a te e prende meta' del danno che ti ha fatto"), 0.f },
		{ TEXT("VENTO SACRO"),         TEXT("voli sempre tenendo SPAZIO; ogni colpo in volo ricarica le ali"), 0.f },
		{ TEXT("A TEMPO"),             TEXT("spara quando il cerchio tocca il mirino: curi te e i vicini, 25% di danno in piu'"), 0.f },
		{ TEXT("COVATA"),              TEXT("da ogni nemico ucciso nasce una larva che combatte per te"), 0.f },
		{ TEXT("AGGUATO"),             TEXT("il primo colpo alle spalle, o da invisibile, fa sei volte il danno"), 0.f },
		{ TEXT("SI NUTRE"),            TEXT("il danno che fai ti cura e ti fa ricrescere braccia e gambe"), 0.f } };
	int32 CodeOf(int32 Faction, int32 Kind) { return FMath::Clamp(Faction, 0, 2) * 3 + FMath::Clamp(Kind, 1, 3) - 1; }
	const FLinearColor GoldLight(1.f, 0.8f, 0.3f), HotSteel(1.f, 0.4f, 0.08f), BugLight(0.4f, 1.f, 0.1f);

	/** I blocchi invisibili sotto torretta, uovo e nido (solidi: ci si sbatte e si rompono). Chi ospita li toglie se il padrone se ne va. */
	struct FHid { TWeakObjectPtr<UWorld> World; FIntVector Cell; double Until; };
	TArray<FHid> GHid;

	/** Un cerchio di schegge di luce che si allarga (Speed > 0) o si stringe (Speed < 0). */
	void Ring(AEyeTerraFX* FX, const FVector& At, float R, float Speed, const FLinearColor& C, float Life, int32 N, float Big = 1.f)
	{
		if (!FX) { return; }
		for (int32 i = 0; i < N; ++i)
		{
			const float A = 2.f * PI * i / N;
			FEyeParticle Q;
			Q.Pos = At + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * R; Q.Vel = FVector(FMath::Cos(A), FMath::Sin(A), 0.02f) * Speed; Q.Rot = FQuat(FVector::UpVector, A);
			Q.Size = FVector(8.f, FMath::Max(14.f, 2.6f * R / N + 24.f), 4.f) * Big; Q.Life = Life; Q.Gravity = 0.f; Q.Drag = 0.8f; Q.Color = C; Q.Emissive = 4.f; Q.Flags = EyeFX::Shrink;
			FX->Spawn(Q, true);
		}
	}
	/** Pezzetti che arrivano da intorno e si raccolgono in un punto. */
	void Gather(AEyeTerraFX* FX, const FVector& At, float R, const FLinearColor& C, int32 N, float Size = 5.f)
	{
		if (!FX) { return; }
		for (int32 i = 0; i < N; ++i)
		{
			const FVector D = FMath::VRand();
			FEyeParticle Q;
			Q.Pos = At + D * R; Q.Vel = -D * (R / 0.28f); Q.Life = 0.28f; Q.Gravity = 0.f; Q.Size = FVector(Size * FMath::FRandRange(0.6f, 1.5f), Size * 0.5f, Size * 0.5f); Q.Rot = D.ToOrientationQuat();
			Q.Color = C; Q.Emissive = 6.f; Q.Flags = EyeFX::Shrink;
			FX->Spawn(Q, true);
		}
	}
	float Grow(float T, float Len) { const float K = FMath::Clamp(T / Len, 0.f, 1.f); return FMath::Max(0.02f, 1.f - FMath::Square(1.f - K) * FMath::Cos(K * 5.5f)); }   // cresce, va un po' oltre e si ferma
}

struct FEyeClassWork::FThing
{
	int32 Code = 0;
	FVector At = FVector::ZeroVector, Dir = FVector::ForwardVector, From = FVector::ZeroVector;
	float Age = 0.f, Life = 1.f, Next = 0.f, Say = 0.f, Heading = 0.f;
	int32 Left = 0;
	bool bMine = false, bDone = false;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Model;
	TArray<FIntVector> Hidden;             // i blocchi invisibili sotto il modello
	struct FFall { FVector P = FVector::ZeroVector; float Age = 0.f, Yaw = 0.f; bool bHit = false; };
	TArray<FFall> Falls;                   // bombe e spade in aria
	TWeakObjectPtr<AActor> Who;
};

struct FEyeClassWork::FState
{
	int32 Cast = -1, Combo = 0, Rubble = 0;
	float CastT = 0.f, CD = 0.f, CDMax = 1.f, Dur = 0.f, DurMax = 1.f, BeatK = 1.f, Flash = 0.f, Fed = 0.f;
	double Shot = -10.0;
	bool bGone = false, bWasCloaked = false;
	struct FJudged { TWeakObjectPtr<AActor> Who; float Last = 0.f; };
	TArray<FJudged> Judged;
	struct FThread { TWeakObjectPtr<AActor> Who; double Until = 0.0; };
	TArray<FThread> Threads;
	TArray<FThing> Things;
};

FEyeClassWork::FState& FEyeClassWork::State(const AEyeSurvivor* S)
{
	static TMap<TWeakObjectPtr<const AEyeSurvivor>, TSharedPtr<FState>> All;
	if (All.Num() > 80) { for (auto It = All.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } } }
	TSharedPtr<FState>& P = All.FindOrAdd(S);
	if (!P) { P = MakeShared<FState>(); }
	return *P;
}

const FEyeClassWork::FInfo& FEyeClassWork::Get(int32 Faction, int32 Kind) { return GInfo[CodeOf(Faction, Kind)]; }
const FEyeClassWork::FInfo& FEyeClassWork::Gift(int32 Faction, int32 Kind) { return GGift[CodeOf(Faction, Kind)]; }
float FEyeClassWork::Cooldown(const AEyeSurvivor* S) { return State(S).CD; }
float FEyeClassWork::Duration(const AEyeSurvivor* S) { const FState& X = State(S); return X.Dur / FMath::Max(1.f, X.DurMax); }
bool FEyeClassWork::CastOf(const AEyeSurvivor* S, int32& Code, float& T) { const FState& X = State(S); Code = X.Cast; T = X.CastT; return X.Cast >= 0; }
float FEyeClassWork::Zoom(const AEyeSurvivor* S) { const FState& X = State(S); return EyeCast::Zoom(X.Cast, X.CastT); }
float FEyeClassWork::Bars(const AEyeSurvivor* S) { const FState& X = State(S); return EyeCast::Bars(X.Cast, X.CastT); }
bool FEyeClassWork::Unseen(const AEyeSurvivor* S)
{
	if (!S->IsCloaked() || S->GetKind() != 2) { return false; }
	// correndo il manto non fa in tempo: ogni tanto tremola e si intravede
	const float T = S->GetWorld()->GetTimeSeconds(), Fast = FMath::Clamp((float)S->GetVelocity().Size2D() / 800.f, 0.f, 1.f);
	return FMath::Frac(T * 1.7f) > 0.05f + 0.13f * Fast;
}

/** Danno in un punto a tutti quelli delle altre fazioni: folla, soldati, giocatori, veicoli. */
void FEyeClassWork::Harm(AEyeSurvivor* S, const FVector& At, float R, float Damage, uint8 Blow, float Force)
{
	EyeImpact::FScope Hold(Blow, Force, FVector::UpVector);
	AEyeHorde::SpareSide = S->GetFaction();
	AEyeHorde::Blast(S, At, R, Damage, S);
	AEyeHorde::SpareSide = -1;
	auto Bite = [&](AActor* A, const FVector& P)
	{
		FVector Skin;
		if (AEyeWar::ShieldHit(S, S->GetEye(), P, Skin)) { return; }   // (Claude di Simo) lo scudo acceso vale anche per le classi
		FPointDamageEvent Ev;
		Ev.Damage = Damage; Ev.ShotDirection = (P - At).GetSafeNormal(); Ev.HitInfo.ImpactPoint = P;
		A->TakeDamage(Damage, Ev, S->GetController(), S);
	};
	TArray<AEyeTerraEnemy*> Foes;
	for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), At) < R + 45.f) { Foes.Add(*It); } }
	for (AEyeTerraEnemy* E : Foes) { Bite(E, E->GetCenter()); if (E->IsDead()) { S->MarkHit(true); } }
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	for (AEyeSurvivor* O : Men) { const FVector P = O ? O->GetActorLocation() + FVector(0.f, 0.f, 90.f) : FVector::ZeroVector; if (O && O != S && !O->IsDead() && O->GetFaction() != S->GetFaction() && FVector::Dist(P, At) < R + 60.f) { Bite(O, P); } }
	TArray<AEyeVehicle*> Rides;
	for (TActorIterator<AEyeVehicle> It(S->GetWorld()); It; ++It) { if (!It->IsWrecked() && !S->FriendRide(*It) && FVector::Dist(It->GetActorLocation() + FVector(0.f, 0.f, 120.f), At) < R + 260.f) { Rides.Add(*It); } }
	for (AEyeVehicle* V : Rides) { Bite(V, At); }
}

/** Il nemico piu' vicino entro R; bSee: solo se non c'e' un muro in mezzo. */
AActor* FEyeClassWork::Foe(AEyeSurvivor* S, const FVector& At, float R, bool bSee)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	auto Sees = [&](const FVector& P)
	{
		if (!bSee || !W) { return true; }
		const FVector To = P - At; const float L = To.Size();
		FIntVector V; FVector H, N; float D = L;
		return L < 60.f || !W->Raycast(At, To / L, L - 50.f, V, H, N, D);
	};
	AActor* Best = nullptr;
	float BD = R;
	for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It)
	{
		if (It->IsDead() || !It->IsHostileTo(S)) { continue; }
		const float D = FVector::Dist(It->GetCenter(), At);
		if (D < BD && Sees(It->GetCenter())) { BD = D; Best = *It; }
	}
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	for (AEyeSurvivor* O : Men)
	{
		if (!O || O == S || O->IsDead() || O->GetFaction() == S->GetFaction() || O->IsCloaked()) { continue; }
		const FVector P = O->GetActorLocation() + FVector(0.f, 0.f, 90.f);
		const float D = FVector::Dist(P, At);
		if (D < BD && Sees(P)) { BD = D; Best = O; }
	}
	return Best;
}

static FVector Middle(const AActor* A) { const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A); return E ? E->GetCenter() : A->GetActorLocation() + FVector(0.f, 0.f, 90.f); }

// ----------------------------------------------------------------------
// Il gesto: prima la carica (la vedono tutti), poi l'abilita'
// ----------------------------------------------------------------------
namespace
{
	/** Dove finisce lo sguardo: un punto a terra, anche se guardi il cielo. */
	FVector Ground(AEyeSurvivor* S, const FVector& Eye, const FVector& Dir, float Reach)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
		FIntVector V; FVector H, N; float D = Reach;
		if (!W) { return Eye + Dir * Reach; }
		if (W->Raycast(Eye, Dir, Reach, V, H, N, D)) { return H; }
		const FVector Far = Eye + Dir * Reach;
		D = 9000.f;
		return W->Raycast(Far, FVector(0.f, 0.f, -1.f), 9000.f, V, H, N, D) ? H : Far;
	}
	AEyeTerraEnemy* Prey(AEyeSurvivor* S, const FVector& Eye, const FVector& Dir)
	{
		AEyeTerraEnemy* Best = nullptr;
		float BA = 0.93f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It)
		{
			const FVector To = It->GetCenter() - Eye;
			const float L = To.Size(), A = FVector::DotProduct(To / FMath::Max(L, 1.f), Dir);
			if (!It->IsDead() && !It->IsCelestial() && It->IsHostileTo(S) && L < 2600.f && A > BA) { BA = A; Best = *It; }
		}
		return Best;
	}
	/** Il blocco libero dove posare torretta o uovo; false se non c'e' posto. */
	bool Spot(AEyeSurvivor* S, const FVector& Eye, const FVector& Dir, FIntVector& C)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
		if (!W) { return false; }
		FIntVector V; FVector H, N; float D = 900.f;
		const bool bHit = W->Raycast(Eye, Dir, 900.f, V, H, N, D);
		const FVector Feet = S->GetActorLocation();
		FVector P = (bHit && N.Z > 0.5f ? H : Feet + FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal() * 260.f) + FVector(0.f, 0.f, 20.f);
		if (FVector::Dist2D(P, Feet) < 170.f) { P += FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal() * 170.f; }   // mai addosso a te
		C = AEyeVoxelWorld::ToVoxel(P);
		int32 k = 0;
		while (k < 6 && W->IsSolid(C)) { ++C.Z; ++k; }
		while (k < 12 && !W->IsSolid(FIntVector(C.X, C.Y, C.Z - 1))) { --C.Z; ++k; }
		return k < 12 && !W->IsSolid(C);
	}
}

bool FEyeClassWork::Start(AEyeSurvivor* S, int32 Code)
{
	FState& X = State(S);
	if (X.Cast >= 0 && X.CastT < EyeCast::Wind(X.Cast) + 0.3f) { return false; }
	const FVector Eye = S->Camera->GetComponentLocation(), Dir = S->Camera->GetForwardVector();
	// se non si puo' fare lo si sa subito, senza sprecare il gesto
	FIntVector C;
	if ((Code == Turret || Code == Egg) && !Spot(S, Eye, Dir, C)) { S->ShowMessage(TEXT("QUI NON C'E' POSTO"), 1.2f); return false; }
	if (Code == Possess && !Prey(S, Eye, Dir)) { S->ShowMessage(TEXT("GUARDA UN NEMICO ENTRO 26 METRI"), 1.2f); return false; }
	X.Cast = Code; X.CastT = 0.f; X.bGone = false;
	S->ReloadTimer = 0.f;
	TArray<FVector> E;
	E.Add(Eye + Dir * 1000.f);
	S->SendShot((uint8)(Net + Code), Eye, E);
	if (UEyeSfx* Sfx = UEyeSfx::Get(S)) { Sfx->Play(S->Faction == 0 ? TEXT("weapon_switch") : (S->Faction == 1 ? TEXT("arm_aureola") : TEXT("eye_whisper")), Eye, 0.9f, 0.6f, 5000.f); }
	return true;
}

bool FEyeClassWork::Cast(AEyeSurvivor* S, int32 Code)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	if (!W) { return false; }
	const FVector Eye = S->Camera->GetComponentLocation(), Dir = S->Camera->GetForwardVector();
	FVector At = Ground(S, Eye, Dir, 14000.f);
	if (Code == Turret || Code == Egg)
	{
		FIntVector C;
		if (!Spot(S, Eye, Dir, C)) { S->ShowMessage(TEXT("QUI NON C'E' POSTO"), 1.2f); return false; }
		W->SetVoxel(C, EyeTerra::HiddenHull);   // solido ma non si vede: si vede il modello. Rotto quello, finisce
		At = AEyeVoxelWorld::VoxelCenter(C);
	}
	else if (Code == Possess)
	{
		AEyeTerraEnemy* Best = Prey(S, Eye, Dir);
		if (!Best) { S->ShowMessage(TEXT("IL NEMICO E' SCAPPATO"), 1.2f); return false; }
		At = Best->GetCenter();
		Best->Hack(20.f);
		S->Heal(40.f);
		S->Vel = (At - Eye).GetSafeNormal() * FMath::Min(1500.f, float(FVector::Dist(At, Eye)) * 1.6f) + FVector(0.f, 0.f, 260.f);   // il balzo
	}
	else if (Code == Hawk || Code == Choir || Code == Cloak) { At = S->GetActorLocation(); }
	const FVector From = Eye + Dir * 60.f - FVector(0.f, 0.f, 18.f);
	Begin(S, Code, From, At, Dir, true);
	TArray<FVector> E;
	E.Add(At); E.Add(At + Dir * 1000.f);
	S->SendShot((uint8)(Net + Code), From, E);
	return true;
}

/** Comincia, su ogni computer. bMine: qui gioca chi l'ha lanciata (i danni li fa lui). */
void FEyeClassWork::Begin(AEyeSurvivor* S, int32 Code, const FVector& From, const FVector& At, const FVector& Dir, bool bMine)
{
	FState& X = State(S);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	UEyeSfx* Sfx = UEyeSfx::Get(S);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	auto Sound = [&](const TCHAR* N, const FVector& P, float Pitch = 1.f) { if (Sfx) { Sfx->Play(N, P, 1.f, Pitch, 9000.f); } };
	if (!bMine)
	{
		// la colonna di un altro si sposta: arriva il punto nuovo di quella che c'e' gia'
		if (Code == Sun) { for (FThing& T : X.Things) { if (T.Code == Sun && T.Age > 0.15f) { T.From = At; return; } } }
		if (X.Cast != Code) { X.Cast = Code; X.CastT = EyeCast::Wind(Code); }   // la carica non e' arrivata: almeno il colpo
		else { X.CastT = FMath::Max(X.CastT, EyeCast::Wind(Code)); }
		X.bGone = true;
	}
	auto Mesh = [&](FThing& T, const TCHAR* N, float Scale, bool bOn = true)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(S);
		C->SetStaticMesh(EyeAssets::CloseBody(N)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetWorldScale3D(FVector(Scale)); C->SetWorldLocation(T.At); C->RegisterComponent(); C->SetVisibility(bOn);
		T.Model.Add(C);
	};
	const FVector Feet = S->GetActorLocation(), Low(0.f, 0.f, 50.f);
	FThing T;
	T.Code = Code; T.At = At; T.Dir = Dir; T.From = From; T.bMine = bMine; T.Heading = Dir.Rotation().Yaw;
	switch (Code)
	{
	case Turret:
		// il blocco invisibile va dal terreno a un metro: il perno della torretta sta a 62 cm
		T.Life = 45.f; T.Hidden.Add(AEyeVoxelWorld::ToVoxel(At)); T.At = At - Low + FVector(0.f, 0.f, 62.f); T.Dir = Dir.GetSafeNormal2D();
		Mesh(T, TEXT("AB_TorrettaBase"), 0.02f); Mesh(T, TEXT("AB_TorrettaTesta"), 0.02f);
		AEyeSurvivor::Shake(S, At, 0.35f, 900.f); Ring(FX, At - Low + FVector(0.f, 0.f, 8.f), 30.f, 700.f, HotSteel, 0.45f, 26);
		if (FX) { FX->Sparks(At, FVector::UpVector, 26, HotSteel, 700.f); FX->Smoke(At, 5, 34.f, FLinearColor(0.35f, 0.32f, 0.3f), 1.f, 80.f); }
		Sound(TEXT("build"), At, 0.7f);
		break;
	case Barrage:
		T.Life = 8.f;
		for (int32 i = 0; i < 10; ++i)
		{
			// dieci cannonate in fila: la prima sul punto, poi intorno
			const float A = i * 2.4f, R = i == 0 ? 0.f : 260.f + 62.f * i;
			FVector P = At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			FIntVector V; FVector H, N; float D = 5000.f;
			if (W && W->Raycast(P + FVector(0.f, 0.f, 2500.f), FVector(0.f, 0.f, -1.f), 5000.f, V, H, N, D)) { P = H; }
			FThing::FFall F; F.P = P; F.Age = -0.7f - 0.36f * i; F.Yaw = A * 57.f;
			T.Falls.Add(F);
		}
		for (int32 i = 0; i < 5; ++i) { Mesh(T, TEXT("AB_Bomba"), 1.9f, false); }
		if (Sfx) { Sfx->PlayFar(TEXT("naval_gun"), At + FVector(0.f, 0.f, 9000.f), 0.8f, 0.7f, 60000.f); }
		Sound(TEXT("whistle"), At, 0.8f);
		break;
	case Hawk:
		T.At = From + FVector(0.f, 0.f, 60.f); T.Life = 25.f; T.Next = 1.2f;
		for (const TCHAR* N : { TEXT("EV_R_Corpo"), TEXT("EV_R_Ala"), TEXT("EV_R_Ala"), TEXT("EV_R_Testa"), TEXT("EV_R_Coda") }) { Mesh(T, N, 1.05f); }
		if (FX) { FX->Sparks(T.At, Dir, 24, HotSteel, 700.f); FX->Flash(T.At, HotSteel, 10.f, 700.f, 0.15f); }
		Sound(TEXT("whistle"), From, 1.4f);
		break;
	case Swords:
		T.Life = 6.6f; T.Next = 0.2f;
		for (int32 i = 0; i < 16; ++i) { Mesh(T, TEXT("AB_Spada"), 1.25f, false); }
		if (FX) { FX->Flash(At + FVector(0.f, 0.f, 900.f), GoldLight, 26.f, 2600.f, 0.5f); }
		Sound(TEXT("arm_aureola"), At, 0.6f);
		break;
	case Sun:
		T.Life = 5.f; T.From = At;
		if (FX) { FX->Flash(At + FVector(0.f, 0.f, 300.f), GoldLight, 40.f, 2600.f, 0.4f); }
		Ring(FX, At + FVector(0.f, 0.f, 12.f), 60.f, 900.f, GoldLight, 0.5f, 34, 1.4f);
		AEyeSurvivor::Shake(S, At, 0.4f, 1800.f);
		Sound(TEXT("arm_occhio_giudizio"), At, 0.5f);
		break;
	case Choir: T.Life = 6.f; T.Left = -1; Sound(TEXT("arm_tromba"), From, 0.8f); break;
	case Egg:
		T.Life = 8.f; T.Hidden.Add(AEyeVoxelWorld::ToVoxel(At)); T.At = At - Low; T.Left = 1;
		Mesh(T, TEXT("AB_Uovo"), 0.02f); Mesh(T, TEXT("AB_UovoRotto"), 1.f, false);
		if (FX) { FX->Blood(At, FVector::UpVector, 22, 340.f, 0.8f, true); }
		Ring(FX, T.At + FVector(0.f, 0.f, 8.f), 30.f, 420.f, BugLight, 0.5f, 22);
		Sound(TEXT("arm_uovo"), At, 0.6f);
		break;
	case Cloak:
		S->AbilityTime = 9.f; T.Life = 9.f; X.bWasCloaked = true;
		if (FX) { FX->Smoke(Feet + FVector(0.f, 0.f, 80.f), 6, 40.f, FLinearColor(0.12f, 0.3f, 0.1f), 0.8f, 90.f); }
		for (int32 i = 0; i < 5; ++i) { Ring(FX, Feet + FVector(0.f, 0.f, 20.f + 36.f * i), 46.f, 170.f, BugLight, 0.4f, 16, 0.6f); }
		Sound(TEXT("eye_whisper"), From, 1.5f);
		break;
	case Possess:
	{
		float BD = 300.f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), At); if (!It->IsDead() && D < BD) { BD = D; T.Who = *It; } }
		T.Life = 20.f;
		if (FX) { for (int32 i = 0; i < 6; ++i) { FX->Beam(From + FMath::VRand() * 30.f, At + FMath::VRand() * 34.f, BugLight * 0.5f, 4.f, 0.45f); } FX->Blood(At, FVector::UpVector, 34, 520.f); FX->Flash(At, BugLight, 14.f, 900.f, 0.2f); }
		AEyeSurvivor::Shake(S, At, 0.3f, 900.f);
		Sound(TEXT("arm_mozze_nido"), At, 0.7f);
		break;
	}
	default: return;
	}
	if (X.Things.Num() > 6) { X.Things[0].Life = 0.f; }
	if (W && (bMine || S->HasAuthority())) { for (const FIntVector& C : T.Hidden) { GHid.Add({ S->GetWorld(), C, S->GetWorld()->GetTimeSeconds() + T.Life + 2.0 }); } }   // se il padrone esce dalla partita non resta un blocco invisibile
	X.Things.Add(MoveTemp(T));
}

/** Le luci e il fumo della carica: si raccolgono nel punto da cui partira' tutto. */
void FEyeClassWork::Charge(AEyeSurvivor* S, int32 Code, float T, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	if (!FX) { return; }
	const float K = FMath::Clamp(T / EyeCast::Wind(Code), 0.f, 1.f);
	const FQuat Q = FRotator(0.f, S->bRemote ? S->GetActorRotation().Yaw : S->Yaw, 0.f).Quaternion();
	const FVector Feet = S->GetActorLocation(), Chest = Feet + FVector(0.f, 0.f, 115.f), Fwd = Q.GetForwardVector(), R = Q.GetRightVector();
	const bool bTickNow = FMath::FRand() < Dt * 32.f;
	const FLinearColor C = S->Faction == 0 ? HotSteel : (S->Faction == 1 ? GoldLight : BugLight);
	switch (Code)
	{
	case Turret: if (bTickNow) { Gather(FX, Chest + R * 34.f + FVector(0.f, 0.f, 70.f), 70.f, C, 3, 6.f); FX->Sparks(Chest + R * 34.f + FVector(0.f, 0.f, 70.f), FVector::UpVector, 2, C, 260.f); } break;
	case Barrage:
	{
		// il laser rosso sul punto, e il cerchio che si stringe
		const FVector Eye = S->bRemote ? Chest + FVector(0.f, 0.f, 45.f) : S->Camera->GetComponentLocation(), Dir = S->bRemote ? FRotator(S->Pose.Pitch, S->GetActorRotation().Yaw, 0.f).Vector() : S->Camera->GetForwardVector();
		const FVector At = Ground(S, Eye, Dir, 14000.f);
		FX->Beam(Chest + R * 26.f + Fwd * 50.f, At, FLinearColor(1.f, 0.05f, 0.03f), 1.6f, FMath::Max(Dt, 0.01f) * 1.5f);
		if (bTickNow) { Ring(FX, At + FVector(0.f, 0.f, 12.f), 900.f * (1.1f - 0.8f * K), 0.f, FLinearColor(1.f, 0.1f, 0.04f), 0.1f, 30, 1.6f); }
		break;
	}
	case Hawk: if (bTickNow) { FX->Sparks(Chest - R * 40.f + Fwd * 30.f, FVector::UpVector, 4, C, 420.f); Gather(FX, Chest - R * 40.f + Fwd * 30.f, 50.f, C, 2, 4.f); } break;
	case Swords: if (bTickNow) { Gather(FX, Chest + FVector(0.f, 0.f, 150.f), 130.f, C, 5, 7.f); Ring(FX, Chest + FVector(0.f, 0.f, 150.f), 34.f + 60.f * K, 0.f, C, 0.1f, 20, 0.8f); } break;
	case Sun: if (bTickNow) { for (int32 s = -1; s <= 1; s += 2) { FX->Beam(Chest + R * (46.f * s) + FVector(0.f, 0.f, 60.f), Chest + FVector(0.f, 0.f, 190.f), C * 0.6f, 2.f + 3.f * K, 0.08f); } Gather(FX, Chest + FVector(0.f, 0.f, 190.f), 110.f, C, 5, 8.f); } break;
	case Choir: if (bTickNow) { Gather(FX, Chest + FVector(0.f, 0.f, 45.f), 90.f, C, 4, 6.f); Ring(FX, Feet + FVector(0.f, 0.f, 10.f), 260.f * (1.f - K) + 40.f, 0.f, C, 0.1f, 22, 0.9f); } break;
	case Egg: if (bTickNow) { FX->Blood(Feet + Fwd * -40.f + FVector(0.f, 0.f, 80.f), FVector::DownVector, 3, 160.f, 0.8f, true); Gather(FX, Feet - Fwd * 40.f + FVector(0.f, 0.f, 80.f), 70.f, C, 3, 6.f); } break;
	case Cloak: if (bTickNow) { Ring(FX, Feet + FVector(0.f, 0.f, 180.f * (1.f - K) + 10.f), 48.f, 0.f, C, 0.14f, 18, 0.7f); } break;   // il manto scende
	case Possess: if (bTickNow) { for (int32 i = 0; i < 3; ++i) { const FVector D = (Fwd + FMath::VRand() * 0.7f).GetSafeNormal();
			// coi tuoi occhi i filamenti partono piu' avanti e sono sottili: addosso alla vista la coprivano
			const bool bEyes = !S->bRemote && !S->bThirdPerson;
			const FVector A0 = bEyes ? Chest + Fwd * 190.f - FVector(0.f, 0.f, 45.f) : Chest;
			FX->Beam(A0, A0 + D * (50.f + 90.f * K), C * 0.4f, bEyes ? 0.8f : 2.6f, 0.1f); } } break;
	default: break;
	}
}

/** Tolti il blocco invisibile e i modelli. */
void FEyeClassWork::EndThing(AEyeSurvivor* S, FThing& T)
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : T.Model) { if (C.IsValid()) { C->DestroyComponent(); } }
	T.Model.Reset();
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S); W && (T.bMine || S->HasAuthority()))
	{
		for (const FIntVector& C : T.Hidden) { if (W->GetVoxel(C) == EyeTerra::HiddenHull) { W->SetVoxel(C, EyeTerra::Air); } GHid.RemoveAllSwap([&](const FHid& H) { return H.Cell == C; }); }
	}
}

/** Quello che resta acceso nel mondo. */
void FEyeClassWork::Work(AEyeSurvivor* S, FThing& T, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	UEyeSfx* Sfx = UEyeSfx::Get(S);
	T.Age += Dt; T.Next -= Dt;
	if (T.Hidden.Num() && W && W->IsGeneratedAt(T.At) && T.Age > 0.8f && !W->IsSolid(T.Hidden[0]))
	{
		// il suo blocco e' stato rotto: va in pezzi
		const FVector C = T.At + FVector(0.f, 0.f, T.Code == Turret ? 0.f : 70.f);
		if (FX)
		{
			FX->Debris(C, T.Code == Turret ? FLinearColor(0.25f, 0.24f, 0.23f) : FLinearColor(0.3f, 0.6f, 0.1f), 34, FVector(0.f, 0.f, 200.f), 520.f, 12.f);
			if (T.Code == Turret) { FX->Fireball(C, 130.f); FX->Sparks(C, FVector::UpVector, 40, HotSteel, 900.f); } else { FX->Blood(C, FVector::UpVector, 44, 620.f, 1.f, true); }
		}
		if (Sfx) { Sfx->Play(T.Code == Turret ? TEXT("metal_break") : TEXT("impact_flesh"), C, 1.f, 0.8f, 5000.f); }
		if (T.bMine) { S->ShowMessage(T.Code == Turret ? TEXT("TORRETTA DISTRUTTA") : TEXT("UOVO DISTRUTTO"), 1.5f); }
		T.bDone = true;
		return;
	}
	auto Place = [&](int32 i, const FVector& P, const FQuat& R, float Scale = -1.f) { if (T.Model.IsValidIndex(i) && T.Model[i].IsValid()) { T.Model[i]->SetWorldLocationAndRotation(P, R); if (Scale > 0.f) { T.Model[i]->SetWorldScale3D(FVector(Scale)); } } };
	auto Show = [&](int32 i, bool bOn) { if (T.Model.IsValidIndex(i) && T.Model[i].IsValid() && T.Model[i]->IsVisible() != bOn) { T.Model[i]->SetVisibility(bOn); } };
	auto Shoot = [&](const FVector& From, AActor* A, float Damage, uint8 Look, uint8 Blow, const FLinearColor& C)
	{
		FVector P = Middle(A);
		const FVector Dir = (P - From).GetSafeNormal();
		FVector Skin;
		const bool bDome = AEyeWar::ShieldHit(S, From, P, Skin);   // (Claude di Simo) lo scudo acceso vale anche per le classi
		if (bDome) { P = Skin; }
		if (FX) { EyeShotFx::Trail(FX, Look, From, P, C, 0, 1, 0.2f); EyeShotFx::Impact(FX, Look, P, -Dir, C, 0, 1); }
		if (!T.bMine || bDome) { return; }
		EyeImpact::FScope Hold(Blow, 0.7f, Dir);
		FPointDamageEvent Ev;
		Ev.Damage = Damage; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = P;
		A->TakeDamage(Damage, Ev, S->GetController(), S);
	};
	const FVector Feet = S->GetActorLocation(), Chest = Feet + FVector(0.f, 0.f, 105.f);
	switch (T.Code)
	{
	case Turret:
	{
		AActor* A = nullptr;
		if (T.Age > 1.f && (T.Say -= Dt) <= 0.f) { T.Say = 0.2f; T.Who = AEyeFieldProps::PowerCut(S, T.At, S->GetFaction()) ? nullptr : Foe(S, T.At + FVector(0.f, 0.f, 60.f), 3600.f, true); }   // il generatore a occhio rotto la spegne
		A = T.Who.Get();
		if (const AEyeTerraEnemy* E = ::Cast<AEyeTerraEnemy>(A); E && E->IsDead()) { A = nullptr; }
		const FVector Pivot = T.At + FVector(0.f, 0.f, 17.f);
		if (A)
		{
			const FVector To = (Middle(A) - Pivot).GetSafeNormal();
			T.Dir = FMath::VInterpNormalRotationTo(T.Dir, To, Dt, 300.f);
			if (T.Next <= 0.f && FVector::DotProduct(T.Dir, To) > 0.985f)
			{
				// le due canne sparano una alla volta
				T.Next = 0.13f; ++T.Left;
				const float Sd = T.Left % 2 ? 1.f : -1.f;
				Shoot(Pivot + T.Dir.ToOrientationQuat().RotateVector(FVector(78.f, 17.f * Sd, 0.f)), A, 20.f, EyeShotFx::Bullet, EyeImpact::Heavy, FLinearColor(1.f, 0.7f, 0.3f));
				if (FX) { EyeShotFx::Muzzle(FX, EyeShotFx::Bullet, Pivot + T.Dir.ToOrientationQuat().RotateVector(FVector(78.f, 17.f * Sd, 0.f)), T.Dir, HotSteel, 0.25f, 1); }
				if (Sfx) { Sfx->Play(TEXT("arm_mitra"), T.At, 0.6f, 0.8f, 7000.f); }
			}
		}
		else { T.Dir = FMath::VInterpNormalRotationTo(T.Dir, FRotator(0.f, T.Heading + 60.f * FMath::Sin(T.Age * 0.8f), 0.f).Vector(), Dt, 90.f); }
		const FRotator L = T.Dir.Rotation();
		const float Kick = T.Next > 0.f && A ? FMath::Clamp(T.Next / 0.13f, 0.f, 1.f) * 5.f : 0.f;
		// si apre: prima le gambe, poi la testa sale
		Place(0, T.At, FRotator(0.f, T.Heading, 0.f).Quaternion(), Grow(T.Age, 0.45f));
		Place(1, T.At + FVector(0.f, 0.f, -30.f + 30.f * FMath::Clamp((T.Age - 0.35f) * 3.f, 0.f, 1.f)) - T.Dir * Kick, FRotator(FMath::Clamp(L.Pitch, -45.f, 60.f), L.Yaw, 0.f).Quaternion(), Grow(FMath::Max(0.f, T.Age - 0.3f), 0.5f));
		if (T.Life - T.Age < 5.f && FX && FMath::FRand() < Dt * 14.f) { FX->Smoke(T.At + FVector(0.f, 0.f, 30.f), 1, 14.f, FLinearColor(0.1f, 0.1f, 0.1f), 0.9f, 90.f); }
		if (T.Age >= T.Life && FX) { FX->Sparks(T.At, FVector::UpVector, 40, HotSteel, 700.f); FX->Debris(T.At, FLinearColor(0.25f, 0.24f, 0.23f), 24, FVector(0.f, 0.f, 200.f), 420.f, 10.f); }
		break;
	}
	case Barrage:
	{
		bool bAny = false;
		for (int32 i = 0; i < T.Falls.Num(); ++i)
		{
			FThing::FFall& F = T.Falls[i];
			if (F.bHit) { continue; }
			bAny = true;
			F.Age += Dt;
			const float Down = 0.6f;
			const FVector Sky = F.P + FVector(700.f, -500.f, 3600.f);
			if (F.Age < 0.f) { if (F.Age > -0.9f && FX && FMath::FRand() < Dt * 22.f) { Ring(FX, F.P + FVector(0.f, 0.f, 12.f), 120.f + 220.f * -F.Age, 0.f, FLinearColor(1.f, 0.12f, 0.04f), 0.1f, 20, 1.3f); } continue; }
			const float K = FMath::Clamp(F.Age / Down, 0.f, 1.f);
			const FVector P = FMath::Lerp(Sky, F.P, K);
			Show(i % 5, K < 1.f);
			Place(i % 5, P, FQuat::FindBetweenNormals(FVector(0.f, 0.f, -1.f), (F.P - Sky).GetSafeNormal()) * FQuat(FVector::UpVector, F.Age * 8.f));
			if (FX && K < 1.f) { FX->Smoke(P + FVector(0.f, 0.f, 60.f), 1, 26.f, FLinearColor(0.2f, 0.18f, 0.17f), 0.7f, 30.f); FX->Sparks(P + FVector(0.f, 0.f, 60.f), FVector::UpVector, 1, HotSteel, 200.f); }
			if (K >= 1.f)
			{
				F.bHit = true;
				if (T.bMine && W) { EyeImpact::FScope Hold(EyeImpact::Shell, 1.2f, FVector::UpVector); W->Detonate(F.P + FVector(0.f, 0.f, 20.f), 390.f, 220.f, S); }
				Ring(FX, F.P + FVector(0.f, 0.f, 20.f), 60.f, 1500.f, HotSteel, 0.35f, 24, 1.6f);
				AEyeSurvivor::Shake(S, F.P, 0.45f, 2200.f);
			}
		}
		if (!bAny) { T.bDone = true; }
		break;
	}
	case Hawk:
	{
		// gira alto sopra di te; quando vede qualcuno ci si butta con gli artigli
		if ((T.Say -= Dt) <= 0.f)
		{
			T.Say = 0.4f;
			T.Who = Foe(S, T.At, 4500.f, false);
			if (T.bMine) { for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), T.At) < 4500.f && S->Tagged.Num() < 14) { S->TagFoe(*It, 1.4f, false); } } }
		}
		AActor* A = T.Who.Get();
		if (const AEyeTerraEnemy* E = ::Cast<AEyeTerraEnemy>(A); E && E->IsDead()) { A = nullptr; }
		const bool bHome = T.Life - T.Age < 1.2f;   // alla fine torna sul braccio
		const FVector Home = Chest + FVector(FMath::Cos(T.Age * 1.1f) * 420.f, FMath::Sin(T.Age * 1.1f) * 420.f, 420.f + 60.f * FMath::Sin(T.Age * 2.f));
		const bool bDive = A && T.Next < 0.45f && !bHome;
		const FVector Goal = bHome ? Chest + FVector(0.f, 0.f, 40.f) : (A ? Middle(A) + (bDive ? FVector::ZeroVector : FVector(FMath::Cos(T.Age * 1.6f) * 350.f, FMath::Sin(T.Age * 1.6f) * 350.f, 380.f)) : Home);
		const FVector Old = T.At;
		T.At = FMath::VInterpTo(T.At, Goal, Dt, bDive ? 8.f : (bHome ? 5.f : 3.2f));
		const FVector Go = T.At - Old;
		if (Go.Size() > 1.f) { T.Dir = FMath::VInterpNormalRotationTo(T.Dir, Go.GetSafeNormal(), Dt, 400.f); }
		if (bDive && FX) { FX->Beam(Old, T.At, HotSteel, 2.f, 0.16f); }
		if (bDive && T.Next <= 0.f && FVector::Dist(T.At, Middle(A)) < 190.f)
		{
			T.Next = 1.4f;
			Shoot(T.At, A, 95.f, EyeShotFx::Bullet, EyeImpact::Claw, HotSteel);
			if (FX)
			{
				// tre graffi
				const FVector C = Middle(A), R = FVector::CrossProduct(T.Dir, FVector::UpVector).GetSafeNormal();
				for (int32 i = -1; i <= 1; ++i) { FX->Beam(C + R * (i * 13.f - 26.f) + FVector(0.f, 0.f, 42.f), C + R * (i * 13.f + 22.f) - FVector(0.f, 0.f, 36.f), HotSteel, 2.6f, 0.22f); }
				FX->Blood(C, -T.Dir, 14, 420.f);
			}
			if (Sfx) { Sfx->Play(TEXT("swing"), T.At, 1.f, 1.4f, 4000.f); }
		}
		const FQuat Q = T.Dir.ToOrientationQuat();
		const float Flap = bDive ? -28.f : 26.f * FMath::Sin(T.Age * 13.f), Sc = 1.05f;
		Place(0, T.At, Q);
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sd = s ? 1.f : -1.f;
			Place(1 + s, T.At + Q.RotateVector(FVector(-8.f, Sd * 21.f, 6.f)), Q * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Sd * Flap)));
			if (T.Model.IsValidIndex(1 + s) && T.Model[1 + s].IsValid()) { T.Model[1 + s]->SetWorldScale3D(FVector(Sc, Sd * Sc, Sc)); }
		}
		Place(3, T.At + Q.RotateVector(FVector(32.f, 0.f, 13.f)), Q); Place(4, T.At + Q.RotateVector(FVector(-32.f, 0.f, 1.f)), Q);
		if (T.Age >= T.Life && FX) { FX->Sparks(T.At, FVector::UpVector, 16, HotSteel, 300.f); }
		break;
	}
	case Swords:
	{
		// il cerchio d'oro in cielo da cui scendono, e quello a terra: chi c'e' sotto lo vede
		if (FX && FMath::Fmod(T.Age, 0.12f) < Dt && T.Age < 5.4f)
		{
			Ring(FX, T.At + FVector(0.f, 0.f, 1250.f), 760.f, 0.f, GoldLight, 0.18f, 36, 2.2f);
			Ring(FX, T.At + FVector(0.f, 0.f, 1250.f), 420.f, 0.f, GoldLight, 0.18f, 24, 1.6f);
			Ring(FX, T.At + FVector(0.f, 0.f, 14.f), 850.f, 0.f, GoldLight, 0.18f, 44, 1.5f);
		}
		while (T.Next <= 0.f && T.Age < 5.2f)
		{
			T.Next += 0.11f;
			const float A = FMath::FRandRange(0.f, 2.f * PI), R = 820.f * FMath::Sqrt(FMath::FRand());
			FVector P = T.At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			// ogni tanto va proprio su qualcuno
			if (FMath::FRand() < 0.4f) { if (AActor* E = Foe(S, P, 420.f, false)) { P = Middle(E); } }
			FIntVector V; FVector H, N; float D = 3000.f;
			if (W && W->Raycast(P + FVector(0.f, 0.f, 1200.f), FVector(0.f, 0.f, -1.f), 3000.f, V, H, N, D)) { P = H; }
			FThing::FFall F; F.P = P; F.Yaw = FMath::FRandRange(0.f, 360.f);
			if (T.Falls.Num() < 16) { T.Falls.Add(F); } else { T.Falls[T.Left % 16] = F; }
			++T.Left;
		}
		for (int32 i = 0; i < T.Falls.Num(); ++i)
		{
			FThing::FFall& F = T.Falls[i];
			F.Age += Dt;
			const float K = FMath::Clamp(F.Age / 0.3f, 0.f, 1.f), Out = FMath::Clamp((F.Age - 1.25f) / 0.35f, 0.f, 1.f);
			Show(i, Out < 1.f);
			// cade, si pianta, vibra e svanisce
			Place(i, F.P + FVector(0.f, 0.f, 1250.f * (1.f - K) - 26.f * K), FRotator(F.bHit ? 5.f * FMath::Exp(-6.f * (F.Age - 0.3f)) * FMath::Sin(F.Age * 60.f) : 0.f, F.Yaw, 0.f).Quaternion(), 1.25f * FMath::Max(0.02f, 1.f - Out));
			if (K < 1.f && FX) { FX->Beam(F.P + FVector(0.f, 0.f, 1250.f * (1.f - K) + 240.f), F.P + FVector(0.f, 0.f, 1250.f * (1.f - K) + 700.f), GoldLight * 0.5f, 5.f, 0.08f); }
			if (K >= 1.f && !F.bHit)
			{
				F.bHit = true;
				if (T.bMine) { Harm(S, F.P + FVector(0.f, 0.f, 60.f), 165.f, 88.f, EyeImpact::Holy, 0.8f); }
				Ring(FX, F.P + FVector(0.f, 0.f, 10.f), 24.f, 420.f, GoldLight, 0.3f, 16);
				if (FX) { FX->LightShards(F.P + FVector(0.f, 0.f, 20.f), 8, GoldLight, 380.f); FX->Debris(F.P, FLinearColor(0.3f, 0.28f, 0.25f), 4, FVector(0.f, 0.f, 220.f), 220.f, 5.f); }
				if (Sfx) { Sfx->Play(TEXT("glass_hit"), F.P, 0.7f, FMath::FRandRange(0.7f, 1.1f), 5000.f); }
			}
		}
		break;
	}
	case Sun:
	{
		// LA COLONNA DI SOLE: segue il punto che guardi (gli altri ricevono il punto cinque volte al secondo)
		if (T.bMine)
		{
			T.From = Ground(S, S->Camera->GetComponentLocation(), S->Camera->GetForwardVector(), 14000.f);
			if ((T.Say -= Dt) <= 0.f) { T.Say = 0.2f; TArray<FVector> E; E.Add(T.From); E.Add(T.From + T.Dir * 1000.f); S->SendShot((uint8)(Net + Sun), T.At, E); }
		}
		T.At = FMath::VInterpConstantTo(T.At, T.From, Dt, 1700.f);
		const float R = 300.f * FMath::Min(Grow(T.Age, 0.35f), 1.f) * FMath::Clamp((T.Life - T.Age) / 0.4f, 0.f, 1.f);
		if (FX)
		{
			// il cuore di luce, i fili che gli girano intorno e la luce che piove. In alto si spegne
			const float L = FMath::Max(Dt, 0.012f) * 1.6f;
			for (int32 i = 0; i < 4; ++i) { FX->Beam(T.At + FVector(0.f, 0.f, 700.f * i), T.At + FVector(0.f, 0.f, 700.f * (i + 1)), GoldLight * (0.55f - 0.13f * i), R * (0.34f - 0.05f * i), L); }
			for (int32 i = 0; i < 12; ++i)
			{
				const float A = i * PI / 6.f + T.Age * 2.3f, Rr = R * (0.72f + 0.28f * FMath::Sin(i * 2.1f + T.Age * 3.f));
				const FVector O(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, 0.f);
				FX->Beam(T.At + O, T.At + O * 0.8f + FVector(0.f, 0.f, 900.f + 420.f * (i % 3)), GoldLight * 0.4f, 7.f, L);
			}
			if (FMath::Fmod(T.Age, 0.1f) < Dt) { Ring(FX, T.At + FVector(0.f, 0.f, 14.f), R, 140.f, GoldLight, 0.22f, 30, 1.7f); FX->LightShards(T.At + FVector(0.f, 0.f, 40.f), 7, GoldLight, 620.f); FX->Smoke(T.At, 1, 40.f, FLinearColor(0.5f, 0.45f, 0.35f), 0.8f, 220.f); }
			if (FMath::Fmod(T.Age, 0.25f) < Dt) { FX->Flash(T.At + FVector(0.f, 0.f, 260.f), GoldLight, 22.f, 1500.f, 0.3f); }
		}
		if (T.Next <= 0.f)
		{
			T.Next = 0.2f;
			if (T.bMine)
			{
				Harm(S, T.At + FVector(0.f, 0.f, 90.f), 310.f, 46.f, EyeImpact::Beam, 0.6f);
				if (W && (++T.Left % 4) == 0) { W->Carve(T.At - FVector(0.f, 0.f, 20.f), 120.f, false, 4); }
			}
			if (Sfx) { Sfx->Play(TEXT("arm_raggio_continuo"), T.At, 0.8f, 0.55f, 9000.f); }
		}
		break;
	}
	case Choir:
	{
		// chi viene guarito lo si vede: un filo verde e le crocette che salgono
		auto Green = [&](const FVector& P)
		{
			if (!FX) { return; }
			for (int32 i = 0; i < 2; ++i)
			{
				const FVector O = P + FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-30.f, 40.f));
				for (int32 k = 0; k < 2; ++k) { FEyeParticle Q; Q.Pos = O; Q.Vel = FVector(0.f, 0.f, 110.f); Q.Size = k ? FVector(3.f, 3.f, 13.f) : FVector(3.f, 13.f, 3.f); Q.Rot = FRotator(0.f, S->GetActorRotation().Yaw, 0.f).Quaternion(); Q.Life = 0.7f; Q.Gravity = 0.f; Q.Color = FLinearColor(0.15f, 1.f, 0.3f); Q.Emissive = 5.f; Q.Flags = EyeFX::Shrink; FX->Spawn(Q, true); }
			}
		};
		TArray<AEyeSurvivor*> Men;
		EyeNet::Survivors(S, Men);
		const int32 Beat01 = FMath::FloorToInt(S->GetWorld()->GetTimeSeconds() * 2.f);
		// il bordo del coro resta a terra per tutti e sei i secondi
		if (FX && FMath::Fmod(T.Age, 0.12f) < Dt) { Ring(FX, FVector(Feet.X, Feet.Y, W ? W->GroundNear(Feet + FVector(0.f, 0.f, 40.f), 60.f) + 10.f : Feet.Z), 1500.f, 0.f, GoldLight, 0.18f, 70, 1.6f); }
		for (AEyeSurvivor* O : Men) { if (FX && O && O != S && !O->IsDead() && O->GetFaction() == S->GetFaction() && FVector::Dist(O->GetActorLocation(), Feet) < 1500.f) { FX->Beam(Chest, Middle(O), FLinearColor(0.1f, 0.6f, 0.2f), 1.3f, FMath::Max(Dt, 0.01f) * 1.5f); } }
		if (Beat01 != T.Left)
		{
			T.Left = Beat01;
			if (T.bMine)
			{
				S->Heal(7.f);
				TArray<AEyeVehicle*> Rides;
				for (TActorIterator<AEyeVehicle> It(S->GetWorld()); It; ++It) { if (!It->IsWrecked() && S->FriendRide(*It) && FVector::Dist(It->GetActorLocation(), Feet) < 1700.f) { Rides.Add(*It); } }
				for (AEyeVehicle* V : Rides) { S->MendActor(V, 32.f, V->GetActorLocation()); }
			}
			Green(Chest);
			for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() == S->GetFaction() && FVector::Dist(O->GetActorLocation(), Feet) < 1500.f) { if (T.bMine) { S->MendActor(O, 8.f, Middle(O)); } Green(Middle(O)); } }
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It)
			{
				if (It->IsDead() || FVector::Dist(It->GetCenter(), Feet) > 1500.f) { continue; }
				if (It->IsHostileTo(S)) { if (S->HasAuthority()) { It->SetSlowed(0.22f); } if (FX) { FX->Sparks(It->GetHeadLocation() + FVector(0.f, 0.f, 20.f), FVector::UpVector, 3, GoldLight, 160.f); } }   // tremano a ogni battuta
				else { Green(It->GetCenter()); }
			}
			// ogni battuta un cerchio che si allarga, e la nota
			Ring(FX, Feet + FVector(0.f, 0.f, 14.f), 90.f, 1700.f, GoldLight, 0.85f, 40, 1.5f);
			if (Sfx) { static const float Tone[4] = { 0.8f, 1.f, 1.2f, 1.6f }; Sfx->Play(TEXT("heal"), Feet, 0.7f, Tone[Beat01 & 3], 4000.f); }
		}
		break;
	}
	case Egg:
	{
		const float Ripe = FMath::Clamp(T.Age / 4.f, 0.f, 1.f), Pulse = 1.f + (0.03f + 0.07f * Ripe) * FMath::Sin(T.Age * (4.f + 4.f * Ripe));
		if (T.Left == 1)
		{
			Place(0, T.At, FRotator(2.5f * Ripe * FMath::Sin(T.Age * 21.f), T.Heading, 2.5f * Ripe * FMath::Cos(T.Age * 17.f)).Quaternion());
			if (T.Model.Num() && T.Model[0].IsValid()) { const float G = Grow(T.Age, 0.7f); T.Model[0]->SetWorldScale3D(FVector(G * Pulse, G * Pulse, G * (2.f - Pulse))); }
			if (FX && FMath::FRand() < Dt * (4.f + 22.f * Ripe)) { FX->Blood(T.At + FVector(0.f, 0.f, 90.f), FMath::VRand(), 1, 200.f, 0.6f, true); }
		}
		if (T.Age >= 4.f && T.Left == 1)
		{
			T.Left = 0;
			Show(0, false); Show(1, true); Place(1, T.At, FRotator(0.f, T.Heading, 0.f).Quaternion());
			if (W && T.bMine) { for (const FIntVector& C : T.Hidden) { if (W->GetVoxel(C) == EyeTerra::HiddenHull) { W->SetVoxel(C, EyeTerra::Air); } } }
			T.Hidden.Reset();
			if (FX) { FX->Blood(T.At + FVector(0.f, 0.f, 70.f), FVector::UpVector, 54, 720.f, 1.f, true); FX->Smoke(T.At, 6, 50.f, FLinearColor(0.25f, 0.45f, 0.1f), 1.2f, 90.f); FX->Flash(T.At + FVector(0.f, 0.f, 80.f), BugLight, 20.f, 1300.f, 0.25f); }
			Ring(FX, T.At + FVector(0.f, 0.f, 12.f), 50.f, 900.f, BugLight, 0.45f, 28, 1.3f);
			AEyeSurvivor::Shake(S, T.At, 0.35f, 1100.f);
			if (Sfx) { Sfx->Play(TEXT("arm_uovo"), T.At, 1.f, 0.7f, 6000.f); }
			if (S->HasAuthority())
			{
				// amici di chi ospita solo se e' della stessa fazione
				const APlayerController* Host = S->GetWorld()->GetFirstPlayerController();
				const AEyeSurvivor* Hm = Host ? ::Cast<AEyeSurvivor>(Host->GetPawn()) : nullptr;
				if (AEyeTerraDirector* Dr = AEyeTerraDirector::Get(S)) { Dr->SpawnSquad(S->GetFaction(), T.At + FVector(0.f, 0.f, 30.f), T.At + T.Dir.GetSafeNormal2D() * 2500.f, !Hm || Hm->GetFaction() == S->GetFaction(), 12); }
			}
		}
		if (T.Left == 0 && T.Life - T.Age < 1.f && T.Model.IsValidIndex(1) && T.Model[1].IsValid()) { T.Model[1]->SetWorldScale3D(FVector(1.f, 1.f, FMath::Max(0.03f, T.Life - T.Age))); }   // i gusci si afflosciano
		break;
	}
	case Cloak:
		// solo un tremolio dell'aria, di tanto in tanto; quando finisce si rivede tutto
		if (FX && T.Next <= 0.f) { T.Next = 0.5f; Ring(FX, Feet + FVector(0.f, 0.f, FMath::FRandRange(20.f, 150.f)), 40.f, 40.f, BugLight * 0.25f, 0.3f, 10, 0.4f); }
		if (S->AbilityTime <= 0.f) { T.bDone = true; }
		if (T.bDone || T.Age >= T.Life)
		{
			for (int32 i = 0; i < 4; ++i) { Ring(FX, Feet + FVector(0.f, 0.f, 20.f + 45.f * i), 40.f, 260.f, BugLight, 0.35f, 16, 0.7f); }
			if (Sfx) { Sfx->Play(TEXT("eye_whisper"), Feet, 0.8f, 1.f, 4000.f); }
		}
		break;
	case Possess:
	{
		AActor* A = T.Who.Get();
		const AEyeTerraEnemy* E = ::Cast<AEyeTerraEnemy>(A);
		if (!E || E->IsDead()) { T.bDone = true; break; }
		if (T.Next <= 0.f && FX)
		{
			// i tentacoli gli escono dalla schiena, e chi l'ha preso lo riconosce
			T.Next = 0.07f;
			const FVector C = E->GetCenter(), Hd = E->GetHeadLocation();
			for (int32 i = 0; i < 4; ++i)
			{
				const float An = i * HALF_PI + T.Age * 2.f, Wv = FMath::Sin(T.Age * 7.f + i * 1.7f);
				const FVector M = C + FVector(FMath::Cos(An) * 44.f, FMath::Sin(An) * 44.f, 40.f + 12.f * Wv);
				FX->Beam(C + FVector(0.f, 0.f, 20.f), M, BugLight * 0.18f, 3.4f, 0.1f); FX->Beam(M, M + FVector(FMath::Cos(An) * 20.f, FMath::Sin(An) * 20.f, 34.f + 20.f * Wv), BugLight * 0.25f, 2.f, 0.1f);
			}
			Ring(FX, Hd + FVector(0.f, 0.f, 34.f), 16.f, 0.f, BugLight, 0.1f, 8, 0.4f);
		}
		if (T.Age >= T.Life && FX) { FX->Blood(E->GetCenter(), FVector::UpVector, 40, 600.f, 1.f, true); FX->Flash(E->GetCenter(), BugLight, 12.f, 800.f, 0.2f); if (Sfx) { Sfx->Play(TEXT("gore"), E->GetCenter(), 1.f, 0.9f, 5000.f); } }
		break;
	}
	default: T.bDone = true; break;
	}
}

void FEyeClassWork::Tick(AEyeSurvivor* S, float Dt)
{
	if (!S || !S->GetWorld()) { return; }
	FState& X = State(S);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	FEyeClassKit::Tick(S, Dt);
	if (S->bRemote) { S->AbilityTime = FMath::Max(0.f, S->AbilityTime - Dt); }
	const double Now = S->GetWorld()->GetTimeSeconds();
	// --- il gesto ---
	if (X.Cast >= 0)
	{
		X.CastT += Dt;
		if (S->bDead) { X.Cast = -1; }
		else if (X.CastT < EyeCast::Wind(X.Cast)) { Charge(S, X.Cast, X.CastT, Dt); }
		else if (!X.bGone)
		{
			X.bGone = true;
			if (!S->bRemote)
			{
				if (Cast(S, X.Cast)) { X.CD = X.CDMax = GInfo[X.Cast].Cooldown; X.Dur = X.Cast == Cloak ? 9.f : (X.Things.Num() ? X.Things.Last().Life : 0.f); X.DurMax = X.Dur; }
				else { X.Cast = -1; }
			}
		}
		if (X.Cast >= 0 && X.CastT > EyeCast::Length(X.Cast)) { X.Cast = -1; }
	}
	// --- quello che resta acceso ---
	for (int32 i = X.Things.Num() - 1; i >= 0; --i)
	{
		FThing& T = X.Things[i];
		Work(S, T, Dt);
		if (T.bDone || T.Age > T.Life) { EndThing(S, T); X.Things.RemoveAt(i); }
	}
	// i fili d'oro del Giudice
	for (int32 i = X.Threads.Num() - 1; i >= 0; --i)
	{
		FState::FThread& L = X.Threads[i];
		AActor* A = L.Who.Get();
		if (!A || Now > L.Until || S->bDead) { X.Threads.RemoveAtSwap(i); continue; }
		if (!FX) { continue; }
		const FVector A0 = S->GetActorLocation() + FVector(0.f, 0.f, 105.f), B0 = Middle(A), D = B0 - A0;
		FVector P = A0;
		for (int32 k = 1; k <= 6; ++k) { const float U = k / 6.f; const FVector Q = A0 + D * U + FVector(0.f, 0.f, FMath::Sin(U * PI) * 26.f * FMath::Sin((float)Now * 9.f + U * 5.f)); FX->Beam(P, Q, GoldLight * 0.7f, 1.7f, FMath::Max(Dt, 0.01f) * 1.5f); P = Q; }
	}
	// chi ospita toglie i blocchi invisibili rimasti senza padrone
	if (!S->bRemote && S->HasAuthority())
	{
		for (int32 i = GHid.Num() - 1; i >= 0; --i)
		{
			if (!GHid[i].World.IsValid() || GHid[i].World.Get() != S->GetWorld()) { GHid.RemoveAtSwap(i); continue; }
			if (Now < GHid[i].Until) { continue; }
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S); W && W->GetVoxel(GHid[i].Cell) == EyeTerra::HiddenHull) { W->SetVoxel(GHid[i].Cell, EyeTerra::Air); }
			GHid.RemoveAtSwap(i);
		}
	}
	if (S->bRemote) { return; }
	Test(S);
	Film(S, Dt);
	TestKeys(S);
	TestNet(S);
	X.CD = FMath::Max(0.f, X.CD - Dt); X.Dur = FMath::Max(0.f, X.Dur - Dt); X.Flash = FMath::Max(0.f, X.Flash - Dt * 2.6f);
	if (S->GetKind() <= 0) { return; }
	if (X.Combo > 0 && Now - X.Shot > 1.3f) { X.Combo = 0; }
	// Q nella guerra eterna, P nella campagna (li' Q sceglie i poteri)
	if (S->In.bAbility && !S->bDead && !S->IsInMenu())
	{
		const FInfo& I = Get(S->GetFaction(), S->GetKind());
		if (X.CD > 0.f) { S->ShowMessage(FString::Printf(TEXT("%s: ANCORA %.0f S"), I.Name, X.CD), 0.8f); }
		else if (Start(S, CodeOf(S->GetFaction(), S->GetKind()))) { S->ShowMessage(I.Name, 1.2f); }
	}
}

void FEyeClassWork::Heard(AEyeSurvivor* S, const FEyeNetShot& Shot)
{
	if (!S || Shot.Ends.Num() < 1) { return; }
	const FVector At = Shot.Ends[0];
	if (Shot.Gun == NetTag)
	{
		// un compagno Falconiere ha segnato qualcuno: vale anche per te
		AEyeSurvivor* Me = EyeNet::LocalSurvivor(S);
		if (!Me || Me == S || Me->GetFaction() != S->GetFaction()) { return; }
		AActor* Best = nullptr; float BD = 320.f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), At); if (!It->IsDead() && D < BD) { BD = D; Best = *It; } }
		if (!Best) { TArray<AEyeSurvivor*> Men; EyeNet::Survivors(S, Men); for (AEyeSurvivor* O : Men) { const float D = O ? FVector::Dist(Middle(O), At) : 1.e9f; if (O && O != Me && O->GetFaction() != Me->GetFaction() && D < BD) { BD = D; Best = O; } } }
		if (Best) { Me->TagFoe(Best, 6.f, false); }
		return;
	}
	if (Shot.Gun == NetThread)
	{
		AActor* Best = nullptr; float BD = 320.f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), At); if (D < BD) { BD = D; Best = *It; } }
		TArray<AEyeSurvivor*> Men; EyeNet::Survivors(S, Men);
		for (AEyeSurvivor* O : Men) { const float D = O ? FVector::Dist(Middle(O), At) : 1.e9f; if (O && O != S && D < BD) { BD = D; Best = O; } }
		if (Best) { Bind(S, Best); }
		return;
	}
	const int32 Code = (int32)Shot.Gun - Net;
	if (Code < 0 || Code >= Num) { return; }
	if (Shot.Ends.Num() == 1) { FState& X = State(S); X.Cast = Code; X.CastT = 0.f; X.bGone = true; return; }   // comincia la carica
	Begin(S, Code, Shot.Muzzle, At, (FVector(Shot.Ends[1]) - At).GetSafeNormal(), false);
}

// ----------------------------------------------------------------------
// LE DOTI: quello che ogni classe fa da sola
// ----------------------------------------------------------------------
void FEyeClassWork::Bind(AEyeSurvivor* S, AActor* Who)
{
	FState& X = State(S);
	const float Until = S->GetWorld()->GetTimeSeconds() + 2.6f;
	for (FState::FThread& L : X.Threads) { if (L.Who.Get() == Who) { L.Until = Until; return; } }
	if (X.Threads.Num() < 5) { X.Threads.Add({ Who, Until }); }
}

void FEyeClassWork::Hurt(AEyeSurvivor* S, AActor* By, float Damage)
{
	// IL GIUDICE, OCCHIO PER OCCHIO: chi ti ferisce resta legato e prende meta' di quello che ti ha fatto
	if (S->bRemote || S->GetFaction() != 1 || S->GetKind() != 1 || !By || By == S || Damage < 1.f || EyeImpact::Now().Hit == EyeImpact::Mend) { return; }
	if (const AEyeSurvivor* O = ::Cast<AEyeSurvivor>(By); O && O->GetFaction() == S->GetFaction()) { return; }
	const AEyeTerraEnemy* E = ::Cast<AEyeTerraEnemy>(By);
	if (E ? (E->IsDead() || !E->IsHostileTo(S)) : !(By->IsA<AEyeSurvivor>() || By->IsA<AEyeVehicle>())) { return; }
	bool bNew = true;
	for (const FState::FThread& L : State(S).Threads) { bNew &= L.Who.Get() != By; }
	Bind(S, By);
	if (bNew) { TArray<FVector> Ends; Ends.Add(Middle(By)); S->SendShot(NetThread, S->GetActorLocation(), Ends); }
	EyeImpact::FScope Hold(EyeImpact::Holy, 0.4f, (Middle(By) - Middle(S)).GetSafeNormal());
	FPointDamageEvent Ev;
	Ev.Damage = Damage * 0.5f; Ev.ShotDirection = (Middle(By) - Middle(S)).GetSafeNormal(); Ev.HitInfo.ImpactPoint = Middle(By);
	By->TakeDamage(Ev.Damage, Ev, S->GetController(), S);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S)) { FX->LightShards(Middle(By), 8, GoldLight, 320.f); }
}

void FEyeClassWork::Killed(AEyeSurvivor* S, const FVector& At)
{
	const int32 F = S->GetFaction(), Kd = S->GetKind();
	if (F == 2 && Kd == 1) { FEyeClassKit::Hatch(S, At, !S->bRemote); }   // LA REGINA, COVATA
	if (S->bRemote) { return; }
	if (F == 0 && Kd == 1) { Patch(S, 10.f, true); }
}

/** IL FONDITORE, RATTOPPO: quello che rompi ti rimette a posto le lastre. */
void FEyeClassWork::Patch(AEyeSurvivor* S, float Life, bool bPlate)
{
	S->Heal(Life);
	if (bPlate && S->BareParts)
	{
		for (int32 k = 0; k < 8; ++k) { if (S->BareParts & (1 << k)) { S->BareParts &= (uint8)~(1 << k); if (k < (int32)UE_ARRAY_COUNT(S->ShellHurt)) { S->ShellHurt[k] = 0.f; } break; } }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S); FX && bPlate) { FX->Sparks(S->GetActorLocation() + FVector(0.f, 0.f, 90.f), FVector::UpVector, 12, HotSteel, 360.f); }
}

void FEyeClassWork::Broke(AEyeSurvivor* S)
{
	if (S->bRemote || S->GetFaction() != 0 || S->GetKind() != 1) { return; }
	FState& X = State(S);
	Patch(S, 1.5f, (++X.Rubble % 6) == 0);
}

void FEyeClassWork::Fired(AEyeSurvivor* S)
{
	// IL CANTORE, A TEMPO: due battute al secondo, le stesse per tutti; il cerchio sul mirino si chiude a ogni battuta
	FState& X = State(S);
	const double Now = S->GetWorld()->GetTimeSeconds();
	X.Shot = Now; X.BeatK = 1.f;
	if (S->GetFaction() != 1 || S->GetKind() != 3) { return; }
	const float Ph = (float)FMath::Fmod(Now, 0.5), Off = FMath::Min(Ph, 0.5f - Ph);
	if (Off > 0.105f) { X.Combo = 0; return; }
	bool bChoir = false;
	for (const FThing& T : X.Things) { bChoir |= T.Code == Choir; }
	const float Good = bChoir ? 8.f : 4.f;
	X.BeatK = 1.25f; X.Flash = 1.f; ++X.Combo;
	S->Heal(Good);
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() == 1 && FVector::Dist(O->GetActorLocation(), S->GetActorLocation()) < 1200.f) { S->MendActor(O, Good, Middle(O)); } }
	if (UEyeSfx* Sfx = UEyeSfx::Get(S)) { Sfx->Play2D(TEXT("heal"), 0.5f, 1.f + 0.06f * FMath::Min(X.Combo, 12)); }
}

bool FEyeClassWork::Beat(const AEyeSurvivor* S, float& Phase, float& Flash, int32& Combo, bool& bChoir)
{
	if (S->GetFaction() != 1 || S->GetKind() != 3) { return false; }
	const FState& X = State(S);
	Phase = (float)FMath::Fmod(S->GetWorld()->GetTimeSeconds(), 0.5) * 2.f; Flash = X.Flash; Combo = X.Combo; bChoir = false;
	for (const FThing& T : X.Things) { bChoir |= T.Code == Choir; }
	return true;
}

float FEyeClassWork::Hit(AEyeSurvivor* By, AActor* Who, float Damage)
{
	// (una volta sola: chi ospita ripete i colpi a tutti, e li' il conto e' gia' fatto)
	if (!By || By->bRemote || !Who || Who == By || EyeNet::IsApplying() || EyeImpact::Now().Hit == EyeImpact::Mend) { return 1.f; }
	float K = By->TagBonus(Who);
	FEyeClassKit::Shared(By, Who, Damage);   // le catene del Giudice
	const int32 Kd = By->GetKind(), F = By->GetFaction();
	AEyeTerraEnemy* E = ::Cast<AEyeTerraEnemy>(Who);
	if (Kd <= 0 || Damage < 2.f || (E && E->IsDead())) { return K; }
	FState& X = State(By);
	const float Now = By->GetWorld()->GetTimeSeconds();
	switch (CodeOf(F, Kd))
	{
	case Barrage: K *= By->GetVelocity().Size() < 60.f ? 1.2f : 1.f; break;                       // L'ARTIGLIERE, PIANTATO: fermo picchia di piu'
	case Hawk: By->TagFoe(Who, 6.f, true); break;                                                 // IL FALCONIERE, OCCHIO DEL FALCO: segnato per tutta la squadra
	case Sun: if (!By->MoveState.bGround) { By->FloatFuel = FMath::Min(1.f, By->FloatFuel + 0.1f); } break;   // L'ARCANGELO, VENTO SACRO
	case Choir: K *= X.BeatK; break;
	case Cloak:
	{
		// LA VEDOVA, AGGUATO: il primo colpo da invisibile o alle spalle
		X.Judged.RemoveAllSwap([Now](const FState::FJudged& J) { return !J.Who.IsValid() || Now - J.Last > 8.f; });
		FState::FJudged* J = X.Judged.FindByPredicate([Who](const FState::FJudged& Q) { return Q.Who.Get() == Who; });
		const bool bBack = FVector::DotProduct(Who->GetActorForwardVector(), (By->GetActorLocation() - Who->GetActorLocation()).GetSafeNormal2D()) < -0.35f;
		const bool bHid = By->IsCloaked();
		if (Damage >= 20.f && (bHid || (!J && bBack && !Who->IsA<AEyeVehicle>())))
		{
			K *= 6.f;
			if (bHid) { By->AbilityTime = 0.f; }
			By->ShowMessage(TEXT("AGGUATO"), 0.9f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(By)) { FX->Blood(Middle(Who), FVector::UpVector, 26, 560.f); Ring(FX, Middle(Who), 20.f, 420.f, BugLight, 0.25f, 18, 0.8f); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(By)) { Sfx->Play2D(TEXT("gore"), 1.f, 0.8f); }
		}
		if (!J) { J = &X.Judged.AddDefaulted_GetRef(); J->Who = Who; }
		J->Last = Now;
		break;
	}
	case Possess:
		// IL PARASSITA, SI NUTRE: il danno torna vita, e ogni tanto ricresce un arto
		By->Heal(FMath::Min(9.f, Damage * 0.06f));
		if ((X.Fed += Damage) > 170.f)
		{
			X.Fed = 0.f;
			for (uint8 B : { (uint8)EyeLimb::ArmR, (uint8)EyeLimb::ArmL, (uint8)EyeLimb::LegR, (uint8)EyeLimb::LegL })
			{
				if (!(By->LostLimbs & B)) { continue; }
				By->LostLimbs &= (uint8)~B; By->RefreshViewModel(); By->ShowMessage(TEXT("UN ARTO E' RICRESCIUTO"), 1.5f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(By)) { FX->Blood(Middle(By), FVector::UpVector, 16, 260.f, 0.8f, true); }
				break;
			}
		}
		break;
	default: break;
	}
	return K;
}

// ----------------------------------------------------------------------
// PROVE
// ----------------------------------------------------------------------
// -EyeTastiTest (con -EyeConquista e -EyeKind): preme davvero Q, X, tastierino e T e scrive cosa succede
void FEyeClassWork::TestKeys(AEyeSurvivor* S)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeTastiTest"));
	if (!bOn) { return; }
	static int32 Step = 0;
	static float Wait = 25.f;
	const float Tm = S->GetWorld()->GetTimeSeconds();
	S->Health = 100.f; S->bGodMode = true;
	if (Tm < Wait || !FSlateApplication::IsInitialized()) { return; }
	auto Key = [](const FKey& K, bool bDown)
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		const FKeyEvent Ev(K, FModifierKeysState(), 0, false, 0, 0);
		if (bDown) { FSlateApplication::Get().ProcessKeyDownEvent(Ev); } else { FSlateApplication::Get().ProcessKeyUpEvent(Ev); }
	};
	FState& X = State(S);
	auto Foto = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Tasti%d_%s"), S->GetFaction(), N), true, false); };
	auto Say = [&](const TCHAR* N) { UE_LOG(LogTemp, Display, TEXT("EyeTasti %s: guerra eterna %d, classe %d, attesa Q %.1f gesto %d, mano del potere %d, ruota %d"), N, EyeFrontline::On(S) ? 1 : 0, S->GetKind(), X.CD, X.Cast, S->bPowerHand ? 1 : 0, S->bPowerWheelOpen ? 1 : 0); };
	switch (Step)
	{
	case 0: Say(TEXT("prima")); Key(EKeys::Q, true); Wait = Tm + 0.5f; break;
	case 1: Say(TEXT("Q tenuto")); Key(EKeys::Q, false); Wait = Tm + 1.5f; break;
	case 2: Foto(TEXT("1_dopo_Q")); Wait = Tm + 1.5f; break;
	case 3: Key(EKeys::X, true); Wait = Tm + 0.15f; break;
	case 4: Key(EKeys::X, false); Say(TEXT("X")); Wait = Tm + 1.f; break;
	case 5: Key(EKeys::NumPadOne, true); Wait = Tm + 0.15f; break;
	case 6: Key(EKeys::NumPadOne, false); Say(TEXT("tastierino")); S->SetView(S->GetActorRotation().Yaw, -14.f); Wait = Tm + 0.5f; break;
	case 7: Key(EKeys::T, true); Wait = Tm + 0.1f; break;
	case 8: Key(EKeys::T, false); Wait = Tm + 0.6f; break;
	case 9:
	{
		TArray<EyeSquad::FPing> Pn;
		EyeSquad::Pings(S, Pn);
		UE_LOG(LogTemp, Display, TEXT("EyeTasti T: richiami %d"), Pn.Num());
		S->OpenMenu(EEyeMenu::Spider); S->MenuTab = 2; Wait = Tm + 1.2f; break;
	}
	case 10: Foto(TEXT("2_zaino")); Wait = Tm + 1.f; break;
	case 11: UE_LOG(LogTemp, Display, TEXT("EyeTasti: scheda %d, fine"), S->MenuTab); FPlatformMisc::RequestExit(false); Wait = 1.e9f; break;
	default: break;
	}
	++Step;
}

/** -EyeClassiRete in due: chi entra (-EyeFz -EyeKind) usa le tre armi e l'abilita' a giro; chi ospita gli sta accanto e fotografa la sua copia. */
void FEyeClassWork::TestNet(AEyeSurvivor* S)
{
	static const bool bStop = FParse::Param(FCommandLine::Get(), TEXT("EyePausaFoto"));   // la pausa nuova: si apre, due foto (Net/EyeMenuPause.cpp), si richiude
	if (bStop)
	{
		static int32 St = 0; static float At = 24.f;
		const float Now2 = S->GetWorld()->GetTimeSeconds();
		int32 F2 = 0;
		FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), F2);
		if (Now2 < At) { return; }
		if (St == 0) { St = 1; At = Now2 + 6.f; if (UEyeSessions* Ss = const_cast<UEyeSessions*>(UEyeSessions::Get(S))) { Ss->SetFaction(F2); } }
		else if (St == 1) { St = 2; At = Now2 + 1.5f; if (AEyeTerraController* C2 = ::Cast<AEyeTerraController>(S->GetController())) { C2->OpenEyeMenu(true); } }
		else if (St == 2) { St = 3; At = Now2 + 1.f; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pausa_dopo%d"), F2), true, false); }
		else { FPlatformMisc::RequestExit(false); }
		return;
	}
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeClassiRete"));
	if (!bOn) { return; }
	const float Tm = S->GetWorld()->GetTimeSeconds();
	S->bGodMode = true; S->Health = 100.f;
	static float Next = 22.f, From = -1.f; static int32 N = 0;
	if (S->GetWorld()->GetNetMode() == NM_Client)
	{
		static int32 Fz = 0, Was = -1; static float Yaw0 = 0.f;
		if (From < 0.f) { if (Tm < Next) { return; } From = Tm; FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz); if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(S))) { TS->SetFaction(Fz); } Yaw0 = S->Yaw; Next = Tm + 4.f; return; }
		if (Tm < Next) { return; }
		const int32 St = int32((Tm - From - 4.f) / 5.f) % 4;
		S->Yaw = Yaw0; S->Pitch = -7.f; S->SetPowerHand(false);
		if (St != Was)
		{
			Was = St;
			if (St < 3) { S->SwitchTimer = 0.f; S->SwitchTo(St); Next = Tm + 0.8f; return; }
			UE_LOG(LogTemp, Display, TEXT("EyeRete: io F%d K%d faccio %s: %d"), S->GetFaction(), S->GetKind(), Get(S->GetFaction(), S->GetKind()).Name, Start(S, CodeOf(S->GetFaction(), S->GetKind())) ? 1 : 0);
		}
		if (St < 3) { S->ReloadTimer = 0.f; S->Guns[St].Ammo = FMath::Max(1, S->Guns[St].Mag); S->FireCooldown = 0.f; S->Fire(); Next = Tm + (S->Guns[St].bAuto ? 0.1f : 1.1f); }
		return;
	}
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(S, All);
	AEyeSurvivor* O = nullptr;
	for (AEyeSurvivor* A : All) { if (A && A != S && A->bRemote) { O = A; } }
	if (!O) { return; }
	if (From < 0.f) { From = Tm; Next = Tm + 14.f; }
	const FVector F = FRotator(0.f, O->GetActorRotation().Yaw, 0.f).Vector(), Rt(-F.Y, F.X, 0.f), Eye = O->GetActorLocation() - Rt * 620.f - F * 160.f + FVector(0.f, 0.f, 130.f);
	S->SetActorLocation(Eye); S->Vel = FVector::ZeroVector; S->bThirdPerson = false; S->SetPowerHand(false);
	const FRotator L = (O->GetActorLocation() + F * 260.f + FVector(0.f, 0.f, 110.f) - S->GetEye()).Rotation();
	S->Yaw = L.Yaw; S->Pitch = L.Pitch;
	if (Tm < Next || N >= 36) { return; }
	Next = Tm + 1.25f;
	const FState& X = State(O);
	UE_LOG(LogTemp, Display, TEXT("EyeRete: foto %d, vedo F%d K%d arma %d, in volo %d, accese %d, gesto %d %.1f, occhi %d"), N, O->GetFaction(), O->GetKind(), O->Current, FEyeClassKit::Flying(O), X.Things.Num(), X.Cast, X.CastT, Unseen(O) ? 0 : 1);
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Rete%d%d_%02d"), O->GetFaction(), O->GetKind(), N), false, false);
	++N;
}

void FEyeClassWork::Test(AEyeSurvivor* S)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeClassiTest"));
	if (!bOn) { return; }
	static int32 Step = 0, Fz = 0;
	static float Wait = 20.f, Yaw0 = 0.f;
	static FVector Spot;
	const float Tm = S->GetWorld()->GetTimeSeconds();
	S->Health = 100.f; S->bGodMode = true;
	if (Step > 13)
	{
		// la mira segue sempre il nemico piu' vicino al centro (il filo vuole due punti diversi)
		const EyeFactionShot::FAttack* Now = EyeFactionShot::Get(Fz, S->Current, S->KitKind());
		AEyeTerraEnemy* Best = nullptr; float Near = 1e12f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (It->PlaceId == -7 && !It->IsDead()) { const float Ds = FVector::DistSquared(It->GetCenter(), S->GetEye()); if (Ds < Near) { Near = Ds; Best = *It; } } }
		if (Best && !(Now && Now->Act == EyeFactionShot::Wire && Step < 31)) { const FRotator L = (Best->GetCenter() - S->GetEye()).Rotation(); S->Yaw = L.Yaw; S->Pitch = L.Pitch; }
	}
	if (Tm < Wait) { return; }
	auto Foto = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Classe%d%d_%s"), Fz, S->GetKind(), N), false, false); };
	AEyeTerraDirector* D = AEyeTerraDirector::Get(S);
	switch (Step)
	{
	case 0:
	{
		FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz);
		if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(S))) { TS->SetFaction(Fz); }
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
		float Far = -1.f;
		for (int32 q = 0; q < 16 && W; ++q)
		{
			FIntVector V; FVector H, N; float L = 2500.f;
			if (!W->Raycast(S->GetActorLocation() + FVector(0.f, 0.f, 90.f), FRotator(0.f, q * 22.5f, 0.f).Vector(), 2500.f, V, H, N, L)) { L = 2500.f; }
			if (L > Far) { Far = L; Yaw0 = q * 22.5f; }
		}
		Spot = S->GetActorLocation();
		Wait = Tm + 2.f; break;
	}
	case 1: S->Yaw = Yaw0; S->Pitch = -6.f; S->bThirdPerson = false; S->SetPowerHand(false); Wait = Tm + 1.6f; break;
	case 2:
		for (int32 e = 0; e < 2; ++e)
		{
			const USceneComponent* X0 = S->Extra[e];
			const USceneComponent* C0 = X0 && X0->GetNumChildrenComponents() > 0 ? X0->GetChildComponent(0) : nullptr;
			if (X0) { UE_LOG(LogTemp, Display, TEXT("EyeClassi: zampa %d visibile %d posto %s, figli %d, modello visibile %d nascosto %d, box %s estensione %s, terza %d, fuori %d, scala vista %s"), e, X0->IsVisible() ? 1 : 0, *X0->GetRelativeLocation().ToCompactString(), X0->GetNumChildrenComponents(), C0 && C0->IsVisible() ? 1 : 0, C0 && C0->bHiddenInGame ? 1 : 0, C0 ? *S->Camera->GetComponentTransform().InverseTransformPosition(C0->Bounds.Origin).ToCompactString() : TEXT("-"), C0 ? *C0->Bounds.BoxExtent.ToCompactString() : TEXT("-"), S->bThirdShown ? 1 : 0, S->bRigOut ? 1 : 0, *S->ViewRoot->GetRelativeScale3D().ToCompactString()); }
		}
		Foto(TEXT("1_mani")); Wait = Tm + 0.4f; break;
	case 3: S->FireCooldown = 0.f; S->Fire(); Wait = Tm + 0.09f; break;
	case 4: Foto(TEXT("2_colpo")); Wait = Tm + 0.5f; break;
	case 5: S->BareParts = 0xFF; Wait = Tm + 0.6f; break;
	case 6: Foto(TEXT("3_mani_rotte")); Wait = Tm + 0.4f; break;
	case 7: S->BareParts = 0; S->bThirdPerson = true; S->Pitch = -8.f; Wait = Tm + 1.6f; break;
	case 8: Foto(TEXT("4_dietro")); S->Yaw = Yaw0; Wait = Tm + 0.4f; break;
	case 9: S->BareParts = 0xFF; Wait = Tm + 0.8f; break;
	case 10: Foto(TEXT("5_dietro_rotto")); Wait = Tm + 0.4f; break;
	case 11: S->LoseLimb(0); S->LoseLimb(3); Wait = Tm + 0.8f; break;
	case 12: Foto(TEXT("6_senza_arti")); Wait = Tm + 0.4f; break;
	default:
	{
		// le tre armi e poi l'abilita': tre nemici nuovi ogni volta, foto del colpo e di quel che succede, danno fatto
		const int32 St = Step - 13, Wp = St / 6, Ph = St % 6;
		static float Before = 0.f;
		auto Sum = [&](int32& Alive) { float H = 0.f; Alive = 0; for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (It->PlaceId == -7 && !It->IsDead()) { H += FMath::Max(0.f, It->GetHealth()); ++Alive; } } return H; };
		int32 Alive = 0;
		if (Wp > 3) { UE_LOG(LogTemp, Display, TEXT("EyeClassiTest: fine")); FGenericPlatformMisc::RequestExit(false); Wait = Tm + 99.f; break; }
		const FVector F = FRotator(0.f, Yaw0, 0.f).Vector();
		const bool bNear = Wp < 3 && EyeFactionShot::Get(Fz, Wp, S->KitKind()) && (EyeFactionShot::Get(Fz, Wp, S->KitKind())->Act == EyeFactionShot::Blades || EyeFactionShot::Get(Fz, Wp, S->KitKind())->Act == EyeFactionShot::Hammer);
		if (Ph == 0)
		{
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (It->PlaceId == -7) { It->Destroy(); } }
			S->RestoreLimbs(); S->BareParts = 0; S->bThirdPerson = false; S->Pitch = bNear ? -14.f : -6.f; S->Yaw = Yaw0; S->SetActorLocation(Spot); S->Vel = FVector::ZeroVector;
			for (int32 i = -1; i <= 1 && D; ++i) { if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Spot + F * (bNear ? 230.f : 1100.f) + FVector(-F.Y, F.X, 0.f) * (i * (bNear ? 110.f : 230.f)) + FVector(0.f, 0.f, 30.f))) { E->MakeSoldier((Fz + 1) % 3, false); E->DebugCalm(); E->PlaceId = -7; } }
			if (Wp < 3) { S->SwitchTimer = 0.f; S->SwitchTo(Wp); }
			Wait = Tm + 1.4f; break;
		}
		const FString N = Wp < 3 ? FString::Printf(TEXT("A%d"), Wp + 1) : FString(TEXT("Q"));
		if (Ph == 1)
		{
			Before = Sum(Alive);
			// mira al nemico di mezzo
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (It->PlaceId == -7 && !It->IsDead()) { const FRotator L = (It->GetCenter() - S->GetEye()).Rotation(); S->Yaw = L.Yaw; S->Pitch = L.Pitch; break; } }
			if (Wp < 3) { S->FireCooldown = 0.f; S->Fire(); Wait = Tm + 0.10f; }
			else { UE_LOG(LogTemp, Display, TEXT("EyeClassi: parte %s: %d"), Get(Fz, S->GetKind()).Name, Start(S, CodeOf(Fz, S->GetKind())) ? 1 : 0); Wait = Tm + EyeCast::Wind(CodeOf(Fz, S->GetKind())) * 0.8f; }
			break;
		}
		if (Ph == 2) { Foto(*(N + TEXT("_a"))); Wait = Tm + (Wp < 3 ? 0.22f : 0.55f); break; }
		if (Ph == 3)
		{
			Foto(*(N + TEXT("_b")));
			// ancora qualche colpo; il filo vuole il secondo capo
			if (Wp < 3) { if (EyeFactionShot::Get(Fz, Wp, S->KitKind())->Act == EyeFactionShot::Wire) { S->Yaw += 14.f; } for (int32 k = 0; k < (S->Guns[S->Current].bAuto ? 6 : 1); ++k) { S->FireCooldown = 0.f; S->Fire(); } }
			Wait = Tm + (Wp < 3 ? 0.55f : 1.1f); break;
		}
		if (Ph == 4) { Foto(*(N + TEXT("_c"))); Wait = Tm + (Wp < 3 ? 1.6f : 2.6f); break; }
		Foto(*(N + TEXT("_d")));
		const float After = Sum(Alive);
		UE_LOG(LogTemp, Display, TEXT("EyeClassi F%d K%d %s: vita dei nemici da %.0f a %.0f, vivi %d, in volo %d, accese %d, colpi %d/%d"), Fz, S->GetKind(), Wp < 3 ? *S->Guns[S->Current].Name : Get(Fz, S->GetKind()).Name, Before, After, Alive, FEyeClassKit::Flying(S), State(S).Things.Num(), S->Guns[S->Current].Ammo, S->Guns[S->Current].Mag);
		Wait = Tm + (Wp < 3 ? 1.2f : 3.f);
		break;
	}
	}
	++Step;
}
