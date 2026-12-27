// EYE IN THE SKY - (Claude di Simo) LE ABILITA' DELLE NOVE CLASSI: vedi EyeClassWork.h
//   -EyeClassiTest -EyeFz=n -EyeKind=k [-EyeConquista]: la classe da davanti intera, coi gusci rotti, senza un braccio, in prima persona e le due abilita'. Foto Classe<f><k>_...
#include "Terra/EyeClassWork.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFactionShot.h"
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
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	enum ECode { Turret, Wall, Missile, Barrage, Hawk, Drop, Spear, Swords, Wings, Disc, Choir, Masks, Egg, Nest, Cloak, Burrow, Possess, Molt };
	const FEyeClassWork::FInfo GInfo[FEyeClassWork::Num] = {
		{ TEXT("TORRETTA"),            TEXT("una torretta su un blocco d'acciaio: spara da sola per 45 secondi"), 28.f },
		{ TEXT("MURO"),                TEXT("un muro d'acciaio di cinque metri davanti a te"), 16.f },
		{ TEXT("MISSILE GUIDATO"),     TEXT("va dove guardi, anche dietro gli angoli"), 14.f },
		{ TEXT("BOMBARDAMENTO"),       TEXT("dieci cannonate sul punto che guardi"), 32.f },
		{ TEXT("FALCO DA CACCIA"),     TEXT("il drone segna i nemici entro 45 metri e li colpisce"), 26.f },
		{ TEXT("MEZZO DAL CIELO"),     TEXT("la ruota dei veicoli e' subito pronta (tieni T)"), 45.f },
		{ TEXT("LANCIA DI LUCE"),      TEXT("trapassa muri e nemici per 120 metri"), 14.f },
		{ TEXT("PIOGGIA DI SPADE"),    TEXT("cinque secondi di spade sul punto che guardi"), 28.f },
		{ TEXT("ALI D'ORO"),           TEXT("cinque secondi di volo velocissimo, protetto dalla luce"), 20.f },
		{ TEXT("AUREOLA TAGLIENTE"),   TEXT("va, taglia tutto quello che tocca e torna"), 9.f },
		{ TEXT("CORO"),                TEXT("sei secondi: cura te, i compagni e i veicoli vicini"), 24.f },
		{ TEXT("ANGELI FAMIGLI"),      TEXT("tre maschere combattono al tuo fianco per 18 secondi"), 30.f },
		{ TEXT("UOVO DI SOLDATI"),     TEXT("dopo quattro secondi ne escono dodici soldati, se nessuno lo rompe"), 50.f },
		{ TEXT("NIDO"),                TEXT("trenta secondi: gli Fnord guariscono, i nemici si invischiano"), 34.f },
		{ TEXT("MIMETISMO"),           TEXT("nove secondi invisibile; il primo colpo e' letale"), 20.f },
		{ TEXT("SCAVO"),               TEXT("ti butti avanti attraverso quattordici metri di roccia"), 10.f },
		{ TEXT("PARASSITA"),           TEXT("entri nel corpo di chi guardi: ti guarisce e combatte per te"), 22.f },
		{ TEXT("MUTA"),                TEXT("lasci il guscio rotto: arti e corazza tornano nuovi"), 30.f } };
	int32 CodeOf(int32 Faction, int32 Kind, int32 Which) { return FMath::Clamp((FMath::Clamp(Faction, 0, 2) * 3 + FMath::Clamp(Kind, 1, 3) - 1) * 2 + Which, 0, FEyeClassWork::Num - 1); }
	const FLinearColor GoldLight(1.f, 0.8f, 0.3f), HotSteel(1.f, 0.4f, 0.08f), BugLight(0.4f, 1.f, 0.1f);
}

struct FEyeClassWork::FThing
{
	int32 Code = 0;
	FVector At = FVector::ZeroVector, Dir = FVector::ForwardVector, From = FVector::ZeroVector;
	float Age = 0.f, Life = 1.f, Next = 0.f, Say = 0.f, Heading = 0.f;
	int32 Left = 0;
	bool bMine = false, bDone = false;
	FIntVector Cell = FIntVector(INT32_MIN);
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Model;
	TSet<TWeakObjectPtr<AActor>> Cut;
};

struct FEyeClassWork::FState
{
	float CD[2] = { 0.f, 0.f }, Dur[2] = { 0.f, 0.f }, Held = -1.f, Wing = 0.f, Dig = 0.f, Beat = -10.f;
	FVector DigDir = FVector::ForwardVector;
	struct FJudged { TWeakObjectPtr<AActor> Who; int32 N = 0; float Last = 0.f; };
	TArray<FJudged> Judged;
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

const FEyeClassWork::FInfo& FEyeClassWork::Get(int32 Faction, int32 Kind, int32 Which) { return GInfo[CodeOf(Faction, Kind, Which)]; }
float FEyeClassWork::Cooldown(const AEyeSurvivor* S, int32 Which) { return State(S).CD[Which & 1]; }
float FEyeClassWork::Duration(const AEyeSurvivor* S, int32 Which) { return State(S).Dur[Which & 1]; }

/** Danno in un punto a tutti quelli delle altre fazioni: folla, soldati, giocatori, veicoli. */
void FEyeClassWork::Harm(AEyeSurvivor* S, const FVector& At, float R, float Damage, uint8 Blow, float Force)
{
	EyeImpact::FScope Hold(Blow, Force, FVector::UpVector);
	AEyeHorde::SpareSide = S->GetFaction();
	AEyeHorde::Blast(S, At, R, Damage, S);
	AEyeHorde::SpareSide = -1;
	auto Bite = [&](AActor* A, const FVector& P)
	{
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
// Il lancio: sceglie il punto, controlla, avvisa gli altri
// ----------------------------------------------------------------------
bool FEyeClassWork::Cast(AEyeSurvivor* S, int32 Code)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	if (!W) { return false; }
	const FVector Eye = S->Camera->GetComponentLocation(), Dir = S->Camera->GetForwardVector(), Flat = FRotator(0.f, S->Yaw, 0.f).Vector(), Feet = S->GetActorLocation();
	const float Reach = (Code == Barrage || Code == Swords) ? 14000.f : ((Code == Turret || Code == Egg || Code == Nest) ? 900.f : 3000.f);
	FIntVector V; FVector H, N; float D = Reach;
	FVector At = Eye + Dir * Reach;
	const bool bHit = W->Raycast(Eye, Dir, Reach, V, H, N, D);
	if (bHit) { At = H; }
	if (Code == Turret || Code == Egg || Code == Nest)
	{
		// un blocco vero a terra davanti a te: si puo' rompere, e non ci si passa attraverso
		const FVector Spot = (bHit && N.Z > 0.5f ? H : Feet + Flat * 260.f) + FVector(0.f, 0.f, 20.f);
		FIntVector C = AEyeVoxelWorld::ToVoxel(Spot);
		int32 k = 0;
		while (k < 6 && W->IsSolid(C)) { ++C.Z; ++k; }
		while (k < 12 && !W->IsSolid(FIntVector(C.X, C.Y, C.Z - 1))) { --C.Z; ++k; }
		if (k >= 12 || W->IsSolid(C)) { S->ShowMessage(TEXT("QUI NON C'E' POSTO"), 1.2f); return false; }
		W->SetVoxel(C, Code == Turret ? EyeTerra::Steel : (Code == Egg ? EyeTerra::JellyGlow : EyeTerra::FungusGlow));
		At = FVector(C.X + 0.5f, C.Y + 0.5f, C.Z + 0.5f) * 100.f;
	}
	else if (Code == Wall)
	{
		// di traverso a te, sull'asse dei blocchi piu' vicino; dove c'e' qualcuno resta un buco
		const bool bX = FMath::Abs(Flat.X) > FMath::Abs(Flat.Y);
		const FVector Side = bX ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f), Mid = Feet + Flat * 350.f;
		int32 Put = 0;
		for (int32 i = -2; i <= 2; ++i)
		{
			for (int32 z = 0; z < 3; ++z)
			{
				const FVector P = Mid + Side * (i * 100.f) + FVector(0.f, 0.f, 50.f + z * 100.f);
				const FIntVector C = AEyeVoxelWorld::ToVoxel(P);
				FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeWall), false, S);
				if (W->IsSolid(C) || S->GetWorld()->OverlapAnyTestByObjectType(P, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(FVector(48.f)), Q)) { continue; }
				W->SetVoxel(C, EyeTerra::Steel); ++Put;
			}
		}
		if (!Put) { S->ShowMessage(TEXT("QUI NON C'E' POSTO"), 1.2f); return false; }
		At = Mid;
	}
	else if (Code == Possess)
	{
		AEyeTerraEnemy* Best = nullptr;
		float BA = 0.94f;
		for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It)
		{
			const FVector To = It->GetCenter() - Eye;
			const float L = To.Size(), A = FVector::DotProduct(To / FMath::Max(L, 1.f), Dir);
			if (!It->IsDead() && It->IsHostileTo(S) && L < 2600.f && A > BA) { BA = A; Best = *It; }
		}
		if (!Best) { S->ShowMessage(TEXT("GUARDA UN NEMICO ENTRO 26 METRI"), 1.2f); return false; }
		At = Best->GetCenter();
		if (EyeNet::IsNet(S) && !S->HasAuthority()) {} else { Best->Hack(20.f); }
		S->Heal(40.f);
		Harm(S, At, 260.f, 1.f, EyeImpact::Swarm, 0.1f);
	}
	const FVector From = Eye + Dir * 60.f - FVector(0.f, 0.f, 18.f);
	Begin(S, Code, From, At, Dir, true);
	TArray<FVector> Net2;
	Net2.Add(At); Net2.Add(At + Dir * 1000.f);
	S->SendShot((uint8)(Net + Code), From, Net2);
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
	auto Mesh = [&](FThing& T, const TCHAR* N, float Scale)
	{
		UStaticMesh* M = EyeAssets::CloseBody(N);
		if (!M) { return; }
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(S);
		C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetWorldScale3D(FVector(Scale)); C->SetWorldLocation(T.At); C->RegisterComponent();
		T.Model.Add(C);
	};
	if (Code == Missile && !bMine)
	{
		// il missile di un altro: arriva la posizione nuova di quello che c'e' gia'
		for (FThing& T : X.Things) { if (T.Code == Missile) { T.At = From; T.Dir = Dir; T.Life = T.Age + 0.6f; return; } }
	}
	FThing T;
	T.Code = Code; T.At = At; T.Dir = Dir; T.From = From; T.bMine = bMine; T.Heading = Dir.Rotation().Yaw;
	switch (Code)
	{
	case Turret:
		T.Life = 45.f; T.Cell = AEyeVoxelWorld::ToVoxel(At); T.At = At + FVector(0.f, 0.f, 62.f);
		Mesh(T, TEXT("KF_Tamburo"), 1.9f); Mesh(T, TEXT("KA_Arma2"), 1.7f);
		Sound(TEXT("build"), At, 0.7f);
		break;
	case Wall: Sound(TEXT("metal_break"), At, 0.6f); if (FX) { FX->Smoke(At, 8, 40.f, FLinearColor(0.35f, 0.32f, 0.3f), 1.1f, 100.f); FX->Sparks(At, FVector::UpVector, 30, HotSteel, 700.f); } return;
	case Missile: T.At = From; T.Life = bMine ? 7.f : 0.6f; Mesh(T, TEXT("KA_Arma1"), 0.9f); Sound(TEXT("arm_lanciarazzi"), From); break;
	case Barrage: T.Life = 7.f; T.Next = 1.6f; T.Left = 10; Sound(TEXT("whistle"), At, 0.8f); break;
	case Hawk: T.At = From + FVector(0.f, 0.f, 120.f); T.Life = 25.f; Mesh(T, TEXT("EV_R_Corpo"), 0.85f); Mesh(T, TEXT("EV_R_Ala"), 0.85f); Mesh(T, TEXT("EV_R_Ala"), 0.85f); Mesh(T, TEXT("EV_R_Testa"), 0.85f); Mesh(T, TEXT("EV_R_Coda"), 0.85f); Sound(TEXT("whistle"), From, 1.4f); break;
	case Drop: if (bMine) { S->CarReadyAt = -1.f; S->ShowMessage(TEXT("RUOTA DEI VEICOLI PRONTA: TIENI T"), 2.5f, true); } Sound(TEXT("whistle"), From, 0.7f); return;
	case Spear:
	{
		const FVector End = From + Dir * 12000.f;
		if (bMine && W)
		{
			// a passi: apre i muri e colpisce tutti quelli lungo la strada, una volta sola
			float Left = 1600.f;
			for (float D = 60.f; D < 12000.f; D += 100.f)
			{
				const FVector P = From + Dir * D;
				if (!W->IsSolid(AEyeVoxelWorld::ToVoxel(P))) { continue; }
				Left -= 100.f;
				W->Carve(P, 105.f, false, 5);
				if (Left <= 0.f || W->IsSolid(AEyeVoxelWorld::ToVoxel(P))) { T.Life = D; break; }
			}
			const float Far = T.Life > 1.f ? T.Life : 12000.f;
			TArray<AActor*> Hit;
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FMath::PointDistToSegment(It->GetCenter(), From, From + Dir * Far) < 125.f) { Hit.Add(*It); } }
			for (TActorIterator<AEyeVehicle> It(S->GetWorld()); It; ++It) { if (!It->IsWrecked() && !S->FriendRide(*It) && FMath::PointDistToSegment(It->GetActorLocation() + FVector(0.f, 0.f, 120.f), From, From + Dir * Far) < 300.f) { Hit.Add(*It); } }
			TArray<AEyeSurvivor*> Men;
			EyeNet::Survivors(S, Men);
			for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() != S->GetFaction() && FMath::PointDistToSegment(Middle(O), From, From + Dir * Far) < 110.f) { Hit.Add(O); } }
			EyeImpact::FScope Hold(EyeImpact::Holy, 2.f, Dir);
			for (AActor* A : Hit) { FPointDamageEvent Ev; Ev.Damage = 460.f; Ev.ShotDirection = Dir; Ev.HitInfo.ImpactPoint = Middle(A); A->TakeDamage(460.f, Ev, S->GetController(), S); S->MarkHit(false); }
			AEyeHorde::SpareSide = S->GetFaction();
			for (float D = 200.f; D < FMath::Min(Far, 7000.f); D += 280.f) { AEyeHorde::Blast(S, From + Dir * D, 170.f, 300.f, S); }
			AEyeHorde::SpareSide = -1;
		}
		if (FX) { for (int32 k = 0; k < 4; ++k) { EyeShotFx::Trail(FX, EyeShotFx::Rail, From, End, GoldLight, k, 4, 0.5f); } FX->Flash(From, GoldLight, 20.f, 1200.f, 0.25f); }
		Sound(TEXT("arm_occhio_giudizio"), From, 0.7f);
		return;
	}
	case Swords: T.Life = 5.6f; T.Next = 0.5f; Sound(TEXT("arm_aureola"), At, 0.6f); break;
	case Wings: X.Wing = 5.f; Sound(TEXT("arm_sole_tascabile"), From, 1.2f); if (bMine) { S->ShieldTime = FMath::Max(S->ShieldTime, 5.f); } if (FX) { FX->Flash(S->GetActorLocation() + FVector(0.f, 0.f, 110.f), GoldLight, 18.f, 1400.f, 0.4f); } return;
	case Disc: T.At = From; T.Life = 3.8f; Mesh(T, TEXT("FA_Anello"), 2.6f); Sound(TEXT("arm_aureola"), From); break;
	case Choir: T.Life = 6.f; Sound(TEXT("arm_tromba"), From, 0.8f); break;
	case Masks: T.At = From; T.Life = 18.f; for (int32 i = 0; i < 3; ++i) { Mesh(T, TEXT("FC_Maschera"), 1.f); } Sound(TEXT("arm_tromba"), From, 1.3f); break;
	case Egg: T.Life = 4.f; T.Cell = AEyeVoxelWorld::ToVoxel(At); Mesh(T, TEXT("QR_GuscioUovaD"), 1.5f); Sound(TEXT("arm_uovo"), At, 0.6f); break;
	case Nest: T.Life = 30.f; T.Cell = AEyeVoxelWorld::ToVoxel(At); Mesh(T, TEXT("QR_GuscioUovaS"), 1.9f); Sound(TEXT("arm_spore"), At, 0.6f); break;
	case Cloak: if (bMine) { S->AbilityTime = 9.f; } if (FX) { FX->Smoke(S->GetActorLocation() + FVector(0.f, 0.f, 80.f), 6, 40.f, FLinearColor(0.12f, 0.3f, 0.1f), 0.8f, 90.f); } Sound(TEXT("eye_whisper"), From, 1.5f); return;
	case Burrow: X.Dig = 0.75f; X.DigDir = Dir; Sound(TEXT("block_break"), From, 0.6f); return;
	case Possess:
		if (!bMine && S->HasAuthority())
		{
			AEyeTerraEnemy* Best = nullptr; float BD = 260.f;
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetCenter(), At); if (!It->IsDead() && D < BD) { BD = D; Best = *It; } }
			if (Best) { Best->Hack(20.f); }
		}
		if (FX) { FX->Beam(From, At, BugLight, 6.f, 0.5f); FX->Blood(At, FVector::UpVector, 30, 500.f); }
		Sound(TEXT("arm_mozze_nido"), At, 0.7f);
		return;
	case Molt:
		if (bMine) { S->RestoreLimbs(); S->BareParts = 0; for (float& Q : S->ShellHurt) { Q = 0.f; } S->Heal(60.f); }
		if (FX) { FX->Debris(S->GetActorLocation() + FVector(0.f, 0.f, 90.f), FLinearColor(0.22f, 0.3f, 0.1f), 40, FVector(0.f, 0.f, 200.f), 520.f, 13.f); FX->Smoke(S->GetActorLocation() + FVector(0.f, 0.f, 60.f), 8, 50.f, FLinearColor(0.2f, 0.4f, 0.1f), 1.4f, 60.f); }
		if (AEyeTerraDirector* Dr = AEyeTerraDirector::Get(S)) { Dr->SpillAcid(S->GetActorLocation(), FVector::UpVector, 260.f, bMine ? 22.f : 0.f, S, S->GetFaction(), !bMine); }
		Sound(TEXT("arm_uovo"), From, 0.5f);
		return;
	default: return;
	}
	if (X.Things.Num() > 12) { X.Things[0].Life = 0.f; }
	X.Things.Add(MoveTemp(T));
}

/** Quello che resta acceso nel mondo. */
void FEyeClassWork::Work(AEyeSurvivor* S, FThing& T, float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	UEyeSfx* Sfx = UEyeSfx::Get(S);
	T.Age += Dt; T.Next -= Dt;
	if (T.Cell.X != INT32_MIN && W && W->IsGeneratedAt(T.At) && T.Age > 0.6f && !W->IsSolid(T.Cell))
	{
		// il suo blocco e' stato rotto
		if (FX) { FX->Debris(T.At, T.Code == Turret ? FLinearColor(0.25f, 0.24f, 0.23f) : FLinearColor(0.3f, 0.6f, 0.1f), 26, FVector(0.f, 0.f, 200.f), 480.f, 12.f); }
		if (Sfx) { Sfx->Play(T.Code == Turret ? TEXT("metal_break") : TEXT("impact_flesh"), T.At, 1.f, 0.8f, 5000.f); }
		T.bDone = true;
		return;
	}
	auto Place = [&](int32 i, const FVector& P, const FRotator& R) { if (T.Model.IsValidIndex(i) && T.Model[i].IsValid()) { T.Model[i]->SetWorldLocationAndRotation(P, R); } };
	auto Shoot = [&](const FVector& From, AActor* A, float Damage, uint8 Look, uint8 Blow, const FLinearColor& C)
	{
		const FVector P = Middle(A), Dir = (P - From).GetSafeNormal();
		if (FX) { EyeShotFx::Trail(FX, Look, From, P, C, 0, 1, 0.2f); EyeShotFx::Impact(FX, Look, P, -Dir, C, 0, 1); }
		if (!T.bMine) { return; }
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
		AActor* A = T.Say <= 0.f || !T.bMine ? Foe(S, T.At, 3200.f, true) : Foe(S, T.At, 3200.f, true);
		if (A)
		{
			T.Dir = FMath::VInterpNormalRotationTo(T.Dir, (Middle(A) - T.At).GetSafeNormal(), Dt, 260.f);
			if (T.Next <= 0.f && FVector::DotProduct(T.Dir, (Middle(A) - T.At).GetSafeNormal()) > 0.985f)
			{
				T.Next = 0.16f;
				Shoot(T.At + T.Dir * 70.f, A, 20.f, EyeShotFx::Bullet, EyeImpact::Heavy, FLinearColor(1.f, 0.7f, 0.3f));
				if (Sfx) { Sfx->Play(TEXT("arm_mitra"), T.At, 0.6f, 0.8f, 7000.f); }
			}
		}
		else { T.Dir = FRotator(0.f, T.Heading + 50.f * FMath::Sin(T.Age * 0.7f), 0.f).Vector(); }
		// le armi nel modello scendono lungo -Z: si coricano in avanti
		Place(0, T.At, FRotator(0.f, T.Dir.Rotation().Yaw, 0.f));
		Place(1, T.At + FVector(0.f, 0.f, 14.f), (T.Dir.ToOrientationQuat() * FQuat(FVector::RightVector, -HALF_PI)).Rotator());
		break;
	}
	case Missile:
	{
		if (T.bMine)
		{
			const FVector Eye = S->Camera->GetComponentLocation(), Look = S->Camera->GetForwardVector();
			const FVector Goal = Eye + Look * (FVector::Dist(Eye, T.At) + 1400.f);
			T.Dir = FMath::VInterpNormalRotationTo(T.Dir, (Goal - T.At).GetSafeNormal(), Dt, 210.f);
		}
		const FVector Step = T.Dir * 2700.f * Dt;
		FIntVector V; FVector H = T.At + Step, N; float D = Step.Size();
		FHitResult Ph;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeMissile), false, S);
		bool bHit = W && W->Raycast(T.At, T.Dir, D, V, H, N, D);
		if (S->GetWorld()->SweepSingleByChannel(Ph, T.At, T.At + Step, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(18.f), Q) && Ph.GetActor()) { bHit = true; H = Ph.ImpactPoint; }
		if (bHit || (T.bMine && T.Age + Dt > T.Life))
		{
			if (T.bMine && W) { W->Detonate(H - T.Dir * 25.f, 420.f, 340.f, S); }
			T.bDone = true;
			return;
		}
		T.At += Step;
		Place(0, T.At, (T.Dir.ToOrientationQuat() * FQuat(FVector::RightVector, -HALF_PI)).Rotator());
		if (FX && T.Next <= 0.f) { T.Next = 0.03f; FX->Smoke(T.At - T.Dir * 40.f, 1, 14.f, FLinearColor(0.4f, 0.38f, 0.36f), 0.9f, 20.f); FX->Sparks(T.At - T.Dir * 30.f, -T.Dir, 2, HotSteel, 500.f); }
		if (T.bMine && (T.Say -= Dt) <= 0.f)
		{
			T.Say = 0.2f;
			TArray<FVector> E; E.Add(T.At); E.Add(T.At + T.Dir * 1000.f);
			S->SendShot((uint8)(Net + Missile), T.At, E);
		}
		break;
	}
	case Barrage:
		if (FX && (T.Say -= Dt) <= 0.f) { T.Say = 0.12f; FX->Smoke(T.At + FVector(0.f, 0.f, 20.f), 1, 26.f, FLinearColor(0.6f, 0.07f, 0.04f), 1.4f, 160.f); }
		if (T.Next <= 0.f && T.Left > 0)
		{
			--T.Left; T.Next = FMath::FRandRange(0.25f, 0.5f);
			const float A = FMath::FRandRange(0.f, 2.f * PI), R = 850.f * FMath::Sqrt(FMath::FRand());
			FVector P = T.At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			FIntVector V; FVector H, N; float D = 4500.f;
			if (W && W->Raycast(P + FVector(0.f, 0.f, 2500.f), FVector(0.f, 0.f, -1.f), 4500.f, V, H, N, D)) { P = H; }
			if (FX) { FX->Shell(P + FVector(FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-500.f, 500.f), 2600.f), P, HotSteel, 9000.f, 16.f); }
			if (T.bMine && W) { W->Detonate(P + FVector(0.f, 0.f, 20.f), 380.f, 210.f, S); }
			if (Sfx) { Sfx->PlayFar(TEXT("naval_gun"), P + FVector(0.f, 0.f, 9000.f), 0.7f, 0.8f, 60000.f); }
		}
		if (T.Left <= 0 && T.Next < -0.5f) { T.bDone = true; }
		break;
	case Hawk:
	{
		// gira alto sopra di te; quando vede qualcuno ci si butta
		AActor* A = Foe(S, T.At, 4500.f, false);
		const FVector Home = Chest + FVector(FMath::Cos(T.Age * 1.1f) * 420.f, FMath::Sin(T.Age * 1.1f) * 420.f, 420.f + 60.f * FMath::Sin(T.Age * 2.f));
		const bool bDive = A && T.Next < 0.45f;
		const FVector Goal = A ? Middle(A) + (bDive ? FVector::ZeroVector : FVector(FMath::Cos(T.Age * 1.6f) * 350.f, FMath::Sin(T.Age * 1.6f) * 350.f, 380.f)) : Home;
		const FVector Old = T.At;
		T.At = FMath::VInterpTo(T.At, Goal, Dt, bDive ? 8.f : 3.2f);
		const FVector Go = T.At - Old;
		if (Go.Size() > 1.f) { T.Dir = FMath::VInterpNormalRotationTo(T.Dir, Go.GetSafeNormal(), Dt, 400.f); }
		if (A && T.Next <= 0.f && FVector::Dist(T.At, Middle(A)) < 190.f)
		{
			T.Next = 1.5f;
			Shoot(T.At, A, 95.f, EyeShotFx::Bullet, EyeImpact::Claw, HotSteel);
			if (Sfx) { Sfx->Play(TEXT("swing"), T.At, 1.f, 1.4f, 4000.f); }
		}
		if (T.bMine && (T.Say -= Dt) <= 0.f)
		{
			T.Say = 1.f;
			for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), T.At) < 4500.f && S->Tagged.Num() < 14) { S->TagFoe(*It, 2.2f); } }
		}
		const FQuat Q = T.Dir.ToOrientationQuat();
		const float Flap = bDive ? -28.f : 26.f * FMath::Sin(T.Age * 13.f);
		Place(0, T.At, Q.Rotator());
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sd = s ? 1.f : -1.f;
			Place(1 + s, T.At + Q.RotateVector(FVector(-7.f, Sd * 17.f, 5.f)), (Q * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(-Sd * Flap))).Rotator());
			if (T.Model.IsValidIndex(1 + s) && T.Model[1 + s].IsValid()) { T.Model[1 + s]->SetWorldScale3D(FVector(0.85f, Sd * 0.85f, 0.85f)); }
		}
		Place(3, T.At + Q.RotateVector(FVector(26.f, 0.f, 11.f)), Q.Rotator()); Place(4, T.At + Q.RotateVector(FVector(-26.f, 0.f, 1.f)), Q.Rotator());
		break;
	}
	case Swords:
		while (T.Next <= 0.f && T.Age < 5.3f)
		{
			T.Next += 0.11f;
			const float A = FMath::FRandRange(0.f, 2.f * PI), R = 820.f * FMath::Sqrt(FMath::FRand());
			FVector P = T.At + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.f);
			FIntVector V; FVector H, N; float D = 3000.f;
			if (W && W->Raycast(P + FVector(0.f, 0.f, 1500.f), FVector(0.f, 0.f, -1.f), 3000.f, V, H, N, D)) { P = H; }
			if (FX)
			{
				// la spada cade, si pianta e svanisce: lama, elsa
				for (int32 k = 0; k < 2; ++k)
				{
					FEyeParticle Q;
					Q.Pos = P + FVector(0.f, 0.f, k ? 118.f : 62.f); Q.Size = k ? FVector(34.f, 7.f, 7.f) : FVector(9.f, 3.f, 120.f);
					Q.Rot = FQuat(FVector::UpVector, A); Q.Life = 0.7f; Q.Gravity = 0.f; Q.Color = GoldLight; Q.Emissive = 7.f; Q.Flags = EyeFX::Shrink;
					FX->Spawn(Q, true);
				}
				FX->Tracer(P + FVector(0.f, 0.f, 900.f), P, GoldLight, 9000.f, 8.f);
			}
			if (T.bMine) { Harm(S, P + FVector(0.f, 0.f, 60.f), 150.f, 85.f, EyeImpact::Holy, 0.8f); }
			if (Sfx && FMath::RandRange(0, 2) == 0) { Sfx->Play(TEXT("glass_hit"), P, 0.7f, FMath::FRandRange(0.7f, 1.1f), 5000.f); }
		}
		break;
	case Disc:
	{
		const bool bBack = T.Age > 1.6f;
		if (bBack) { const FVector To = Chest - T.At; if (To.Size() < 130.f) { if (T.bMine) { State(S).CD[1] = FMath::Min(State(S).CD[1], 3.f); } T.bDone = true; return; } T.Dir = To.GetSafeNormal(); if (T.Left == 0) { T.Left = 1; T.Cut.Reset(); } }
		T.At += T.Dir * 2700.f * Dt;
		FIntVector V; FVector H, N; float D = 60.f;
		if (!bBack && W && W->Raycast(T.At, T.Dir, 60.f, V, H, N, D)) { T.Age = 1.61f; if (T.bMine) { W->Carve(H, 95.f, false, 5); } if (Sfx) { Sfx->Play(TEXT("metal_break"), H, 0.8f, 1.5f, 4000.f); } }
		if (T.bMine)
		{
			for (int32 k = 0; k < 4; ++k)
			{
				AActor* Got = nullptr;
				for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && !T.Cut.Contains(*It) && FVector::Dist(It->GetCenter(), T.At) < 145.f) { Got = *It; break; } }
				if (!Got) { AActor* O = Foe(S, T.At, 140.f, false); if (O && !T.Cut.Contains(O)) { Got = O; } }
				if (!Got) { break; }
				T.Cut.Add(Got);
				Shoot(T.At - T.Dir * 30.f, Got, 170.f, EyeShotFx::Halo, EyeImpact::Blade, GoldLight);
				S->MarkHit(false);
			}
			if (T.Next <= 0.f) { T.Next = 0.06f; EyeImpact::FScope Hold(EyeImpact::Blade, 1.f, T.Dir); AEyeHorde::SpareSide = S->GetFaction(); AEyeHorde::Blast(S, T.At, 110.f, 140.f, S); AEyeHorde::SpareSide = -1; }
		}
		Place(0, T.At, FRotator(10.f, T.Age * 1500.f, 8.f));
		if (FX) { FX->Sparks(T.At, -T.Dir, 1, GoldLight, 300.f); }
		break;
	}
	case Choir:
		if (T.Next <= 0.f)
		{
			T.Next = 0.5f;
			if (T.bMine)
			{
				S->Heal(7.f);
				TArray<AEyeSurvivor*> Men;
				EyeNet::Survivors(S, Men);
				for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() == S->GetFaction() && FVector::Dist(O->GetActorLocation(), Feet) < 1500.f) { S->MendActor(O, 8.f, Middle(O)); } }
				TArray<AEyeVehicle*> Rides;
				for (TActorIterator<AEyeVehicle> It(S->GetWorld()); It; ++It) { if (!It->IsWrecked() && S->FriendRide(*It) && FVector::Dist(It->GetActorLocation(), Feet) < 1700.f) { Rides.Add(*It); } }
				for (AEyeVehicle* V : Rides) { S->MendActor(V, 32.f, V->GetActorLocation()); }
			}
			if (FX)
			{
				// un cerchio di luce che si allarga a terra
				for (int32 i = 0; i < 36; ++i)
				{
					const float A = 2.f * PI * i / 36.f;
					FEyeParticle Q;
					Q.Pos = Feet + FVector(FMath::Cos(A) * 90.f, FMath::Sin(A) * 90.f, 14.f); Q.Vel = FVector(FMath::Cos(A), FMath::Sin(A), 0.04f) * 1500.f;
					Q.Rot = FQuat(FVector::UpVector, A); Q.Size = FVector(8.f, 34.f, 4.f); Q.Life = 0.9f; Q.Gravity = 0.f; Q.Drag = 0.6f; Q.Color = GoldLight; Q.Emissive = 4.f; Q.Flags = EyeFX::Shrink;
					FX->Spawn(Q, true);
				}
			}
			if (Sfx) { static const float Tone[4] = { 0.8f, 1.f, 1.2f, 1.6f }; Sfx->Play(TEXT("heal"), Feet, 0.6f, Tone[FMath::RandRange(0, 3)], 4000.f); }
		}
		break;
	case Masks:
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const float A = T.Age * 1.5f + i * 2.094f;
			const FVector P = Chest + FVector(FMath::Cos(A) * 150.f, FMath::Sin(A) * 150.f, 60.f + 22.f * FMath::Sin(T.Age * 2.3f + i));
			Place(i, P, FRotator(0.f, S->Yaw + 12.f * FMath::Sin(T.Age + i), 0.f));
		}
		if (T.Next <= 0.f)
		{
			T.Next = 0.32f;
			const int32 i = T.Left++ % 3;
			if (T.Model.IsValidIndex(i) && T.Model[i].IsValid())
			{
				const FVector P = T.Model[i]->GetComponentLocation();
				if (AActor* A = Foe(S, P, 2800.f, true)) { Shoot(P, A, 48.f, EyeShotFx::Pulse, EyeImpact::Holy, GoldLight); if (Sfx) { Sfx->Play(TEXT("arm_lacrima"), P, 0.5f, 1.2f + 0.2f * i, 5000.f); } }
			}
		}
		break;
	}
	case Egg:
	{
		const float Pulse = 1.f + 0.10f * FMath::Sin(T.Age * (4.f + 5.f * T.Age));
		if (T.Model.IsValidIndex(0) && T.Model[0].IsValid()) { T.Model[0]->SetWorldScale3D(FVector(1.5f * Pulse)); T.Model[0]->SetWorldLocation(T.At + FVector(20.f, -20.f, 40.f)); }
		if (T.Age + Dt >= T.Life)
		{
			if (T.bMine && W) { W->SetVoxel(T.Cell, EyeTerra::Air); }
			if (FX) { FX->Blood(T.At, FVector::UpVector, 40, 620.f); FX->Smoke(T.At, 6, 50.f, FLinearColor(0.25f, 0.45f, 0.1f), 1.2f, 90.f); }
			if (Sfx) { Sfx->Play(TEXT("arm_uovo"), T.At, 1.f, 0.7f, 6000.f); }
			if (S->HasAuthority())
			{
				// amici di chi ospita solo se e' della stessa fazione
				const APlayerController* Host = S->GetWorld()->GetFirstPlayerController();
				const AEyeSurvivor* Hm = Host ? ::Cast<AEyeSurvivor>(Host->GetPawn()) : nullptr;
				if (AEyeTerraDirector* Dr = AEyeTerraDirector::Get(S)) { Dr->SpawnSquad(S->GetFaction(), T.At, T.At + T.Dir.GetSafeNormal2D() * 2500.f, !Hm || Hm->GetFaction() == S->GetFaction(), 12); }
			}
			T.bDone = true;
		}
		break;
	}
	case Nest:
		if (T.Model.IsValidIndex(0) && T.Model[0].IsValid()) { T.Model[0]->SetWorldLocation(T.At + FVector(26.f, 26.f, 44.f)); }
		if (T.Next <= 0.f)
		{
			T.Next = 0.5f;
			const float R = 1100.f;
			if (T.bMine)
			{
				if (FVector::Dist(Feet, T.At) < R) { S->Heal(4.f); }
				TArray<AEyeSurvivor*> Men;
				EyeNet::Survivors(S, Men);
				for (AEyeSurvivor* O : Men) { if (O && O != S && !O->IsDead() && O->GetFaction() == S->GetFaction() && FVector::Dist(O->GetActorLocation(), T.At) < R) { S->MendActor(O, 4.f, Middle(O)); } }
				Harm(S, T.At, R, 9.f, EyeImpact::Spore, 0.05f);
			}
			if (S->HasAuthority()) { for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(S) && FVector::Dist(It->GetCenter(), T.At) < R) { It->SetSlowed(0.9f); } } }
			if (FX)
			{
				for (int32 i = 0; i < 9; ++i)
				{
					const float A = FMath::FRandRange(0.f, 2.f * PI), L = R * FMath::Sqrt(FMath::FRand());
					FVector P = T.At + FVector(FMath::Cos(A) * L, FMath::Sin(A) * L, 0.f);
					if (W) { P.Z = W->GroundNear(P + FVector(0.f, 0.f, 60.f), 200.f) + 4.f; }
					FEyeParticle Q;
					Q.Pos = P; Q.Rot = FQuat(FVector::UpVector, A); Q.Size = FVector(FMath::FRandRange(40.f, 110.f), FMath::FRandRange(6.f, 14.f), 4.f); Q.Life = 1.6f; Q.Gravity = 0.f;
					Q.Color = FLinearColor(0.22f, 0.5f, 0.07f); Q.Emissive = 0.9f; Q.Flags = EyeFX::Shrink;
					FX->Spawn(Q, true);
				}
			}
		}
		break;
	default: T.bDone = true; break;
	}
}

void FEyeClassWork::Tick(AEyeSurvivor* S, float Dt)
{
	if (!S || !S->GetWorld()) { return; }
	FState& X = State(S);
	for (int32 i = X.Things.Num() - 1; i >= 0; --i)
	{
		FThing& T = X.Things[i];
		Work(S, T, Dt);
		if (T.bDone || T.Age > T.Life)
		{
			for (const TWeakObjectPtr<UStaticMeshComponent>& C : T.Model) { if (C.IsValid()) { C->DestroyComponent(); } }
			X.Things.RemoveAt(i);
		}
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	const FVector Chest = S->GetActorLocation() + FVector(0.f, 0.f, 105.f);
	if (X.Wing > 0.f)
	{
		// ALI D'ORO: si vola dove si guarda, veloci; la scia la vedono tutti
		X.Wing -= Dt;
		if (!S->bRemote)
		{
			const FVector Fwd = S->Camera->GetForwardVector();
			S->Vel = FMath::VInterpTo(S->Vel, Fwd * (S->In.Move.X < -0.3f ? 300.f : 2800.f), Dt, 5.f);
			S->FloatFuel = 1.f;
		}
		if (FX) { for (int32 s = -1; s <= 1; s += 2) { FX->Sparks(Chest + FRotator(0.f, S->Yaw + 90.f, 0.f).Vector() * (s * 95.f) - FRotator(0.f, S->Yaw, 0.f).Vector() * 40.f, -S->GetVelocity().GetSafeNormal(), 2, GoldLight, 240.f); } }
	}
	if (X.Dig > 0.f)
	{
		X.Dig -= Dt;
		if (!S->bRemote)
		{
			S->Vel = X.DigDir * 2100.f;
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S)) { const FVector P = Chest + X.DigDir * 130.f - FVector(0.f, 0.f, 15.f); if (W->IsSolid(AEyeVoxelWorld::ToVoxel(P)) || W->IsSolid(AEyeVoxelWorld::ToVoxel(P + FVector(0.f, 0.f, 60.f))) || W->IsSolid(AEyeVoxelWorld::ToVoxel(P - FVector(0.f, 0.f, 50.f)))) { W->Carve(P, 145.f, false, 6); } }
			Harm(S, Chest + X.DigDir * 110.f, 120.f, 60.f * Dt * 10.f, EyeImpact::Claw, 0.8f);
			if (X.Dig <= 0.f) { S->Vel *= 0.25f; }
		}
		if (FX) { FX->Smoke(Chest, 1, 34.f, FLinearColor(0.3f, 0.26f, 0.2f), 0.7f, 40.f); }
	}
	if (S->bRemote) { return; }
	Test(S);
	for (int32 k = 0; k < 2; ++k) { X.CD[k] = FMath::Max(0.f, X.CD[k] - Dt); X.Dur[k] = FMath::Max(0.f, X.Dur[k] - Dt); }
	if (S->GetKind() <= 0) { X.Held = -1.f; return; }
	auto Use = [&](int32 Which)
	{
		const FInfo& I = Get(S->GetFaction(), S->GetKind(), Which);
		if (X.CD[Which] > 0.f) { S->ShowMessage(FString::Printf(TEXT("%s: ANCORA %.0f S"), I.Name, X.CD[Which]), 0.8f); return; }
		if (Cast(S, CodeOf(S->GetFaction(), S->GetKind(), Which))) { X.CD[Which] = I.Cooldown; S->ShowMessage(I.Name, 1.2f); }
	};
	// P: un tocco la prima abilita', tenuto la seconda
	const APlayerController* PC = ::Cast<APlayerController>(S->GetController());
	if (S->In.bAbility && !S->bDead && !S->IsInMenu()) { X.Held = 0.f; }
	if (PC && PC->WasInputKeyJustPressed(EKeys::End) && !S->bDead && !S->IsInMenu()) { Use(1); }   // il controller: la croce a sinistra tenuta
	if (X.Held >= 0.f)
	{
		X.Held += Dt;
		const bool bDown = PC && PC->IsInputKeyDown(EKeys::P);
		if (X.Held > 0.32f) { X.Held = -1.f; Use(1); }
		else if (!bDown) { X.Held = -1.f; Use(0); }
	}
}

void FEyeClassWork::Heard(AEyeSurvivor* S, const FEyeNetShot& Shot)
{
	const int32 Code = (int32)Shot.Gun - Net;
	if (!S || Code < 0 || Code >= Num || Shot.Ends.Num() < 2) { return; }
	const FVector At = Shot.Ends[0], Dir = (FVector(Shot.Ends[1]) - At).GetSafeNormal();
	Begin(S, Code, Shot.Muzzle, At, Dir, false);
}

// ----------------------------------------------------------------------
// LE DOTI: quello che ogni classe fa da sola quando colpisce
// ----------------------------------------------------------------------
float FEyeClassWork::Hit(AEyeSurvivor* By, AEyeTerraEnemy* E, float Damage)
{
	float K = By->TagBonus(E);
	const int32 Kd = By->GetKind(), F = By->GetFaction();
	if (By->bRemote || Kd <= 0 || Damage < 5.f || !E || E->IsDead()) { return K; }
	FState& X = State(By);
	const float Now = By->GetWorld()->GetTimeSeconds();
	if (F == 1 && Kd == 1)
	{
		// IL GIUDICE: il terzo colpo e' la condanna
		X.Judged.RemoveAllSwap([Now](const FState::FJudged& J) { return !J.Who.IsValid() || Now - J.Last > 7.f; });
		FState::FJudged* J = X.Judged.FindByPredicate([E](const FState::FJudged& Q) { return Q.Who.Get() == E; });
		if (!J) { J = &X.Judged.AddDefaulted_GetRef(); J->Who = E; J->Last = -1.f; }
		if (Now - J->Last > 0.1f)
		{
			J->Last = Now;
			AEyeTerraFX* FX = AEyeTerraFX::Get(By);
			if (++J->N >= 3)
			{
				J->N = 0; K *= 4.f;
				if (FX) { FX->Flash(E->GetCenter(), GoldLight, 22.f, 900.f, 0.3f); FX->LightShards(E->GetHeadLocation(), 30, GoldLight, 700.f); }
				if (UEyeSfx* S = UEyeSfx::Get(By)) { S->Play(TEXT("glass_hit"), E->GetCenter(), 1.f, 0.6f, 4000.f); }
			}
			else if (FX) { FX->LightShards(E->GetHeadLocation() + FVector(0.f, 0.f, 26.f), 6 * J->N, GoldLight, 160.f); }
		}
	}
	else if (F == 1 && Kd == 2 && !By->MoveState.bGround) { By->FloatFuel = FMath::Min(1.f, By->FloatFuel + 0.12f); X.CD[0] = FMath::Max(0.f, X.CD[0] - 0.8f); K *= 1.15f; }   // L'ARCANGELO: chi colpisce in volo ricarica le ali
	else if (F == 1 && Kd == 3)
	{
		// IL CANTORE: a tempo (due colpi al secondo) la musica guarisce
		const float Gap = Now - X.Beat;
		if (Gap > 0.12f) { if (FMath::Abs(Gap - 0.5f) < 0.14f) { By->Heal(4.f); K *= 1.25f; } X.Beat = Now; }
	}
	else if (F == 2 && Kd == 1) { for (const FThing& T : X.Things) { if (T.Code == Nest && FVector::Dist(T.At, E->GetCenter()) < 1100.f) { K *= 1.3f; break; } } }   // LA REGINA: nel suo nido e' piu' forte
	else if (F == 2 && Kd == 2 && By->IsCloaked()) { K *= 6.f; By->AbilityTime = 0.f; By->ShowMessage(TEXT("AGGUATO"), 0.9f); }   // LA VEDOVA: il primo colpo dal nulla
	else if (F == 2 && Kd == 3) { By->Heal(FMath::Min(6.f, Damage * 0.03f)); }   // IL PARASSITA: si nutre
	else if (F == 0 && Kd == 2) { K *= By->GetVelocity().Size() < 60.f ? 1.2f : 1.f; }   // L'ARTIGLIERE: fermo sulle quattro zampe picchia di piu'
	return K;
}

// ----------------------------------------------------------------------
// PROVA -EyeClassiTest
// ----------------------------------------------------------------------
void FEyeClassWork::Test(AEyeSurvivor* S)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeClassiTest"));
	if (!bOn) { return; }
	static int32 Step = 0, Fz = 0;
	static float Wait = 20.f, Yaw0 = 0.f;
	static FVector Spot;
	const float Tm = S->GetWorld()->GetTimeSeconds();
	S->Health = 100.f; S->bGodMode = true;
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
	case 2: Foto(TEXT("1_mani")); Wait = Tm + 0.4f; break;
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
	case 13:
		S->RestoreLimbs(); S->BareParts = 0; S->bThirdPerson = false; S->Pitch = -10.f; S->SetActorLocation(Spot);
		if (D)
		{
			const FVector F = FRotator(0.f, Yaw0, 0.f).Vector();
			for (int32 i = -1; i <= 1; ++i) { if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, Spot + F * 1300.f + FVector(-F.Y, F.X, 0.f) * (i * 260.f) + FVector(0.f, 0.f, 30.f))) { E->MakeSoldier((Fz + 1) % 3, false); E->DebugCalm(); E->PlaceId = -7; } }
		}
		Wait = Tm + 1.2f; break;
	case 14: UE_LOG(LogTemp, Display, TEXT("EyeClassi: fazione %d classe %d, prima abilita' %d"), Fz, S->GetKind(), Cast(S, CodeOf(Fz, S->GetKind(), 0)) ? 1 : 0); Wait = Tm + 0.5f; break;
	case 15: Foto(TEXT("7_prima")); Wait = Tm + 1.8f; break;
	case 16: Foto(TEXT("8_prima_dopo")); Wait = Tm + 0.6f; break;
	case 17: S->SetActorLocation(Spot); S->Vel = FVector::ZeroVector; S->Yaw = Yaw0; S->Pitch = -10.f; UE_LOG(LogTemp, Display, TEXT("EyeClassi: seconda abilita' %d"), Cast(S, CodeOf(Fz, S->GetKind(), 1)) ? 1 : 0); Wait = Tm + 0.5f; break;
	case 18: Foto(TEXT("9_seconda")); Wait = Tm + 2.4f; break;
	case 19:
	{
		Foto(TEXT("9_seconda_dopo"));
		int32 Alive = 0; for (TActorIterator<AEyeTerraEnemy> It(S->GetWorld()); It; ++It) { if (It->PlaceId == -7 && !It->IsDead()) { ++Alive; } }
		UE_LOG(LogTemp, Display, TEXT("EyeClassi: nemici di prova ancora vivi %d su 3, cose accese %d"), Alive, State(S).Things.Num());
		Wait = Tm + 3.f; break;
	}
	default: UE_LOG(LogTemp, Display, TEXT("EyeClassiTest: fine")); FGenericPlatformMisc::RequestExit(false); Wait = Tm + 99.f; break;
	}
	++Step;
}
