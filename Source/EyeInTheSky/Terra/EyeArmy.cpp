#include "Terra/EyeArmy.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeNet.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

using namespace EyeTerra;

namespace
{
	// il fronte si accende entro questa distanza (cm) e si spegne oltre l'altra
	constexpr float OnDist = 52000.f;
	constexpr float OffDist = 75000.f;
	constexpr int32 MaxPerSide = 9;
	float GFrontCheck = 0.f;
}

AEyeFront::AEyeFront()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

// ----------------------------------------------------------------------
// Accendere e spegnere i fronti
// ----------------------------------------------------------------------
void AEyeFront::UpdateAll(AEyeTerraDirector* D, AEyeSurvivor* Player, float Dt)
{
	if (D && Player && EyeNet::IsClient(D)) { ClientUpdate(D, Player); return; }   // (Claude di Simo) le copie dei fronti di chi ospita
	if (!D || !Player || EyeNet::IsClient(D))
	{
		return;   // i soldati li comanda chi ospita
	}
	UWorld* World = D->GetWorld();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(D);
	if (!World || !W)
	{
		return;
	}
	// (Claude di Simo) IN RETE i fronti si accendono vicino a OGNI giocatore (nel mondo caricato da chi ospita)
	TArray<FVector> Who;
	Who.Add(Player->GetActorLocation());
	if (EyeNet::IsNet(D))
	{
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(D, All);
		for (const AEyeSurvivor* S : All) { if (S && S != Player && !S->IsDead() && W->IsShownAt(S->GetActorLocation())) { Who.Add(S->GetActorLocation()); } }
	}
	// lontani: si spengono (i soldati se ne vanno con il fronte)
	for (TActorIterator<AEyeFront> It(World); It; ++It)
	{
		const FPlace& Pl = It->GetPlace();
		float NearD = 1e12f;
		for (const FVector& Q : Who) { NearD = FMath::Min(NearD, (float)FVector2D::Distance(FVector2D(Q), FVector2D(Pl.Center.X * VoxelSize, Pl.Center.Y * VoxelSize))); }
		if (NearD > OffDist)
		{
			It->Destroy();
		}
	}
	// (Claude di Simo) IN RETE: i fronti accesi, per chi e' entrato
	if (EyeNet::IsNet(D))
	{
		if (AEyeNetState* NS = AEyeNetState::Get(D))
		{
			TArray<FEyeNetTrench> Now;
			for (TActorIterator<AEyeFront> It(World); It; ++It)
			{
				if (!IsValid(*It) || It->IsActorBeingDestroyed()) { continue; }
				FEyeNetTrench& X = Now.AddDefaulted_GetRef();
				X.CX = It->Place.Center.X; X.CY = It->Place.Center.Y;
				X.A0 = (uint8)It->Army[0]; X.A1 = (uint8)It->Army[1];
				X.Assault = (int8)It->Assaulting;
			}
			bool bSame = Now.Num() == NS->Trenches.Num();
			for (int32 i = 0; bSame && i < Now.Num(); ++i) { const FEyeNetTrench& A = Now[i]; const FEyeNetTrench& B = NS->Trenches[i]; bSame = A.CX == B.CX && A.CY == B.CY && A.A0 == B.A0 && A.A1 == B.A1 && A.Assault == B.Assault; }
			if (!bSame) { NS->Trenches = MoveTemp(Now); }
		}
	}
	GFrontCheck -= Dt;
	if (GFrontCheck > 0.f)
	{
		return;
	}
	GFrontCheck = 2.f;
	for (const FVector& P : Who)
	{
	TArray<FPlace> Near;
	W->GetGen().PlacesNear(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize), (int32)(OnDist / VoxelSize), Near);
	for (const FPlace& Pl : Near)
	{
		if (Pl.Type != EPlace::Front)
		{
			continue;
		}
		const FVector C(Pl.Center.X * VoxelSize, Pl.Center.Y * VoxelSize, Pl.Ground * VoxelSize);
		if (FVector2D::Distance(FVector2D(P), FVector2D(C)) > OnDist || !W->IsAreaReady(C, 2))
		{
			continue;
		}
		bool bOn = false;
		for (TActorIterator<AEyeFront> It(World); It; ++It) { bOn |= It->GetPlace().Id == Pl.Id; }
		if (bOn)
		{
			continue;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AEyeFront* F = World->SpawnActor<AEyeFront>(AEyeFront::StaticClass(), FTransform(C), Params))
		{
			F->Setup(Pl, Player->GetFaction());
		}
	}
	}
}

AEyeFront* AEyeFront::Nearest(const UObject* Ctx, const FVector& From)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeFront* Best = nullptr;
	float BestD = 1e12f;
	if (!World) { return nullptr; }
	for (TActorIterator<AEyeFront> It(World); It; ++It)
	{
		const float D = FVector::Dist2D(It->GetActorLocation(), From);
		if (D < BestD) { BestD = D; Best = *It; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Chi combatte, dove
// ----------------------------------------------------------------------
void AEyeFront::Setup(const FPlace& P, int32 PlayerFaction)
{
	Place = P;
	MyFaction = PlayerFaction;
	// chi c'e' su questo fronte: due fazioni, o una fazione contro gli uomini teschio (di piu')
	const uint32 H = Hash(P.Center.X, P.Center.Y, P.Seed ^ 0xA2u);
	const int32 F0 = (int32)(H % 3u);
	const int32 F1 = (F0 + 1 + (int32)((H >> 4) % 2u)) % 3;
	if (Hash01(H * 7u) < 0.55f)
	{
		Army[0] = F0;
		Army[1] = 3;
	}
	else
	{
		Army[0] = F0;
		Army[1] = F1;
	}
	if (Hash01(H * 13u) < 0.5f) { Swap(Army[0], Army[1]); }
	// (Manu) LA GUERRA GALATTICA: il fronte e' fra chi governa la citta' piu' vicina e chi gliela contende
	if (const EyeConquest::FLayout* L = EyeConquest::IsRunning(this) ? EyeConquest::Get(this) : nullptr)
	{
		const int32 Pl = PlanetAtWorld(GetActorLocation().X);
		int32 Near = -1;
		float BestD = 1e30f;
		if (L->PlanetCities.IsValidIndex(Pl))
		{
			for (int32 c : L->PlanetCities[Pl])
			{
				const float D = FVector::Dist2D(L->Cities[c].Center(), GetActorLocation());
				if (D < BestD) { BestD = D; Near = c; }
			}
		}
		if (Near >= 0)
		{
			const int32 Def = EyeConquest::CityGovernor(this, Near);
			int32 Shares[EyeConquest::Sides];
			EyeConquest::PlanetShares(this, Pl, Shares);
			int32 Att = -1, Most = 0;
			for (int32 f = 0; f < 3; ++f) { if (f != Def && Shares[f] > Most) { Most = Shares[f]; Att = f; } }
			if (Att < 0)
			{
				// nessun'altra fazione sul pianeta: chi ci sta arrivando, se no una a caso (fissa)
				if (const AEyeNetState* NS = AEyeNetState::Get(this))
				{
					for (const FEyeNetOffensive& O : NS->Conquest.Offensives) { if (O.Faction != Def && L->Cities.IsValidIndex(O.City) && L->Cities[O.City].Planet == Pl) { Att = O.Faction; break; } }
				}
				if (Att < 0) { Att = Def == F0 ? F1 : F0; }
			}
			Army[0] = Def;
			Army[1] = Att;
		}
	}
	MakeFlags();
	// i due eserciti al loro posto (meta' gia' nelle trincee, il resto arriva)
	Spawn(0, 6, true);
	Spawn(1, 6, true);
	UE_LOG(LogTemp, Display, TEXT("EyeFront: acceso a (%d,%d): %s contro %s"), Place.Center.X, Place.Center.Y, *GetArmyName(0), *GetArmyName(1));
}

void AEyeFront::MakeFlags()
{
	// le bandiere sui pali (scavati dal generatore): il colore dell'esercito
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Sg = Side == 0 ? -1.f : 1.f;
		const float U = Side == 0 ? 14.f : -14.f;
		const float V = FrontShape::LineV(U, Side) + Sg * 7.f;
		const FVector Pole = VoxToWorld(U, V, Place.Ground + 8.5f);
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(RootComponent);
		M->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetAbsolute(true, true, true);
		const FLinearColor C = GetArmyColor(Side);
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 0.4f));
		M->SetCustomPrimitiveDataFloat(4, 0.9f);
		M->RegisterComponent();
		const float A = FrontShape::Angle(Place);
		const FVector Along(FMath::Cos(A), FMath::Sin(A), 0.f);
		M->SetWorldLocationAndRotation(Pole + Along * 90.f, FRotator(0.f, FMath::RadiansToDegrees(A), 0.f));
		M->SetWorldScale3D(FVector(1.6f, 0.1f, 1.1f));
		Flags.Add(M);
	}
}

FString AEyeFront::GetArmyName(int32 Side) const
{
	const int32 A = Army[Side];
	return A >= 3 ? FString(TEXT("UOMINI TESCHIO")) : FString(EyeFaction::Name(A)).ToUpper();
}

FLinearColor AEyeFront::GetArmyColor(int32 Side) const
{
	const int32 A = Army[Side];
	return A >= 3 ? FLinearColor(0.75f, 0.72f, 0.6f) : EyeFaction::Color(A);
}

FVector AEyeFront::VoxToWorld(float U, float V, float Z) const
{
	const FVector2D XY = FrontShape::ToWorld(Place, U, V);
	return FVector(XY.X * VoxelSize, XY.Y * VoxelSize, Z * VoxelSize);
}

FVector AEyeFront::SlotPoint(int32 Side, int32 Slot) const
{
	const float U = -FrontShape::HalfLen + 6.f + Slot * ((FrontShape::HalfLen * 2.f - 12.f) / (SlotsPerSide - 1));
	const float Sg = Side == 0 ? -1.f : 1.f;
	// sul gradino (dalla parte del nemico): i piedi a G - 2
	const float V = FrontShape::LineV(U, Side) - Sg * 1.f;
	return VoxToWorld(U, V + 0.f, Place.Ground - 2.f) + FVector(0, 0, 4.f);
}

FVector AEyeFront::RearPoint(int32 Side, int32 K) const
{
	static const float Comms[] = { -44.f, 0.f, 44.f };
	const float U = Comms[FMath::Abs(K) % 3];
	const float Sg = Side == 0 ? -1.f : 1.f;
	return VoxToWorld(U, FrontShape::LineV(U, Side) + Sg * 22.f, Place.Ground - 4.f) + FVector(0, 0, 4.f);
}

FVector AEyeFront::LineCenter(int32 Side) const
{
	return VoxToWorld(0.f, FrontShape::LineV(0.f, Side), Place.Ground);
}

float AEyeFront::YawToward(int32 Side) const
{
	// guarda verso l'altra trincea
	const FVector To = LineCenter(1 - Side) - LineCenter(Side);
	return To.Rotation().Yaw;
}

int32 AEyeFront::CountAlive(int32 Side) const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Units[Side]) { N += (E.IsValid() && !E->IsDead()) ? 1 : 0; }
	return N;
}

void AEyeFront::Spawn(int32 Side, int32 Count, bool bAtSlots)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!D || !W)
	{
		return;
	}
	// i posti liberi della trincea
	TArray<int32> Free;
	for (int32 s = 0; s < SlotsPerSide; ++s)
	{
		const FVector SP = SlotPoint(Side, s);
		bool bTaken = false;
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Units[Side])
		{
			if (E.IsValid() && !E->IsDead() && E->HasPost() && FVector::Dist2D(E->GetActorLocation(), SP) < 300.f) { bTaken = true; }
		}
		if (!bTaken) { Free.Add(s); }
	}
	const int32 A = Army[Side];
	const bool bSkull = A >= 3;
	const bool bFriendly = !bSkull && A == MyFaction;
	for (int32 i = 0; i < Count && CountAlive(Side) < MaxPerSide; ++i)
	{
		const int32 Slot = Free.Num() ? Free[FMath::RandRange(0, Free.Num() - 1)] : FMath::RandRange(0, SlotsPerSide - 1);
		Free.Remove(Slot);
		const FVector Post = SlotPoint(Side, Slot);
		FVector At = bAtSlots ? Post : RearPoint(Side, i + Slot);
		if (!W->IsGeneratedAt(At))
		{
			continue;
		}
		// i corazzati: uno ogni quattro (fucile a pompa, piastre)
		const bool bHeavy = FMath::FRand() < (bSkull ? 0.2f : 0.25f);
		AEyeTerraEnemy* E = D->SpawnEnemy(bHeavy ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, At);
		if (!E)
		{
			continue;
		}
		if (bSkull) { E->MakeSkull(); }
		else { E->MakeSoldier(A, bFriendly); }
		E->SetPost(Post, YawToward(Side), true);
		Units[Side].Add(E);
	}
}

// ----------------------------------------------------------------------
// La battaglia
// ----------------------------------------------------------------------
uint8 AEyeFront::TeamOf(int32 Side) const
{
	return Army[Side] >= 3 ? (uint8)EyeTeam::Skulls : (uint8)(EyeTeam::FactionFirst + Army[Side]);
}

FVector AEyeFront::TankPost(int32 Side, int32 K) const
{
	// dietro la propria trincea, a destra o a sinistra del camminamento centrale
	const float U = (K % 2 == 0) ? -24.f : 24.f;
	const float Sg = Side == 0 ? -1.f : 1.f;
	return VoxToWorld(U, FrontShape::LineV(U, Side) + Sg * 34.f, Place.Ground + 1.f);
}

int32 AEyeFront::CountTanks(int32 Side) const
{
	int32 N = 0;
	for (const TWeakObjectPtr<AEyeVehicle>& T : Tanks[Side]) { if (T.IsValid() && !T->IsWrecked() && T->IsArmy()) { ++N; } }
	return N;
}

void AEyeFront::SpawnTank(int32 Side)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const int32 K = Tanks[Side].Num();
	// arriva da lontano, dietro le linee, e va al suo posto
	const float Sg = Side == 0 ? -1.f : 1.f;
	const float U = (K % 2 == 0) ? -24.f : 24.f;
	FVector At = VoxToWorld(U, FrontShape::LineV(U, Side) + Sg * 62.f, Place.Ground + 1.f);
	if (!W->IsGeneratedAt(At)) { return; }
	// il terreno vero sotto (fuori dal fronte puo' essere piu' alto o piu' basso)
	FIntVector V;
	FVector HP, HN;
	float HD = 0.f;
	if (W->Raycast(At + FVector(0, 0, 3000.f), FVector(0, 0, -1.f), 6000.f, V, HP, HN, HD)) { At = HP; }
	// (Claude di Simo) uno su tre e' il mezzo veloce della fazione (Mola, Lapide, Blatta), gli altri quello corazzato
	static int32 Turn = 0;
	AEyeVehicle* T = AEyeVehicle::Spawn(GetWorld(), ++Turn % 3 == 2 ? EEyeVehicleKind::Jeep : EEyeVehicleKind::Tank, At, YawToward(Side));
	if (!T) { return; }
	const int32 A = Army[Side];
	// (Edward) GUERRA CONDIVISA: il carro di una fazione e' ostile a chi non e' della sua (giocatore per giocatore)
	T->MakeArmy(TeamOf(Side), true, TankPost(Side, K), GetArmyColor(Side));
	Tanks[Side].Add(T);
	UE_LOG(LogTemp, Display, TEXT("EyeFront: %s dei %s in arrivo"), *FString(T->GetKindName()), *GetArmyName(Side));
}

void AEyeFront::UpdateTanks(float Dt)
{
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Tanks[Side].RemoveAll([](const TWeakObjectPtr<AEyeVehicle>& T) { return !T.IsValid(); });
		// i carri in piu' arrivano piano (un rottame resta li' a bruciare)
		if (CountTanks(Side) < MaxTanks)
		{
			TankTimer[Side] -= Dt;
			if (TankTimer[Side] <= 0.f)
			{
				TankTimer[Side] = FMath::FRandRange(50.f, 80.f);
				if (Tanks[Side].Num() < MaxTanks + 3) { SpawnTank(Side); }
			}
		}
		// all'assalto i carri vanno avanti fino alla terra di nessuno; poi tornano
		int32 K = 0;
		for (const TWeakObjectPtr<AEyeVehicle>& T : Tanks[Side])
		{
			if (!T.IsValid() || T->IsWrecked() || !T->IsArmy()) { continue; }
			FVector Goal = TankPost(Side, K);
			if (Assaulting == Side)
			{
				const float U = (K % 2 == 0) ? -20.f : 20.f;
				Goal = VoxToWorld(U, FrontShape::LineV(U, Side) * 0.25f, Place.Ground + 1.f);
			}
			T->SetArmyGoal(Goal);
			++K;
		}
	}
}

void AEyeFront::StartAssault(int32 Side)
{
	Assaulting = Side;
	AssaultTime = 0.f;
	// la meta' dei suoi esce dalla trincea e corre verso quella nemica (ognuno verso il posto di fronte)
	int32 Out = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Units[Side])
	{
		if (!E.IsValid() || E->IsDead() || (Out > 0 && FMath::FRand() < 0.35f))
		{
			continue;
		}
		const FVector Me = E->GetActorLocation();
		int32 Best = 0;
		float BestD = 1e12f;
		for (int32 s = 0; s < SlotsPerSide; ++s)
		{
			const float Dd = FVector::Dist2D(SlotPoint(1 - Side, s), Me);
			if (Dd < BestD) { BestD = Dd; Best = s; }
		}
		E->SetPost(SlotPoint(1 - Side, Best) + FVector(0, 0, 0), YawToward(1 - Side), false);
		E->Alert(LineCenter(1 - Side));
		++Out;
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("whistle"), LineCenter(Side) + FVector(0, 0, 200.f), 1.f, 1.6f, 30000.f);
		S->PlayFar(Army[Side] >= 3 ? TEXT("raider_shout") : TEXT("bandit_shout"), LineCenter(Side), 1.f, 0.8f, 30000.f);
	}
	if (AEyeSurvivor* P = EyeNet::LocalSurvivor(this))
	{
		if (FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < 30000.f)
		{
			P->ShowMessage(FString::Printf(TEXT("ALL'ASSALTO! I %s ESCONO DALLA TRINCEA"), *GetArmyName(Side)), 3.f, true);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeFront: assalto dei %s (%d escono)"), *GetArmyName(Side), Out);
}

void AEyeFront::EndAssault()
{
	if (Assaulting < 0)
	{
		return;
	}
	// chi e' sopravvissuto e non ha preso la trincea torna al suo posto
	const int32 Side = Assaulting;
	int32 s = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Units[Side])
	{
		if (!E.IsValid() || E->IsDead())
		{
			continue;
		}
		E->SetPost(SlotPoint(Side, (s++ * 3) % SlotsPerSide), YawToward(Side), false);
	}
	Assaulting = -1;
}

void AEyeFront::UpdateShells(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	ShellTimer -= Dt;
	if (ShellTimer <= 0.f)
	{
		ShellTimer = FMath::FRandRange(3.5f, 8.f);
		// l'artiglieria: quasi sempre nella terra di nessuno, a volte sulle trincee
		const float U = FMath::FRandRange(-FrontShape::HalfLen, (float)FrontShape::HalfLen);
		const float V = FMath::FRand() < 0.75f ? FMath::FRandRange(-22.f, 22.f) : (FMath::RandBool() ? 1.f : -1.f) * FMath::FRandRange(26.f, 36.f);
		FShell Sh;
		Sh.At = VoxToWorld(U, V, Place.Ground);
		if (W) { Sh.At.Z = W->GroundZ(Sh.At); }
		Sh.Time = 2.2f;
		Sh.bWhistled = false;
		Shells.Add(Sh);
	}
	for (int32 i = Shells.Num() - 1; i >= 0; --i)
	{
		FShell& Sh = Shells[i];
		Sh.Time -= Dt;
		if (!Sh.bWhistled && Sh.Time < 1.6f)
		{
			Sh.bWhistled = true;
			if (S) { S->Play(TEXT("whistle"), Sh.At + FVector(0, 0, 3000.f), 0.9f, FMath::FRandRange(0.9f, 1.1f), 25000.f); }
		}
		if (Sh.Time <= 0.f)
		{
			if (W) { W->Detonate(Sh.At, FMath::FRandRange(180.f, 300.f), 70.f, this); }
			Shells.RemoveAtSwap(i);
		}
	}
}

void AEyeFront::Tick(float Dt)
{
	Super::Tick(Dt);
	Life += Dt;
	if (!bNetCopy) { UpdateTanks(Dt); }   // (Claude di Simo) i carri della copia sono quelli di chi ospita
	AEyeSurvivor* P = EyeNet::LocalSurvivor(this);
	if (!bAnnounced && P && Life > 1.f)
	{
		bAnnounced = true;
		const bool bMine0 = Army[0] == MyFaction, bMine1 = Army[1] == MyFaction;
		P->ShowMessage(FString::Printf(TEXT("FRONTE DI TRINCEA: I %s CONTRO I %s%s"), *GetArmyName(0), *GetArmyName(1),
			(bMine0 || bMine1) ? TEXT(". I TUOI SONO IN UNA DELLE TRINCEE: AIUTALI") : TEXT(". STAI GIU'")), 6.f, true);
	}
	if (bNetCopy)
	{
		// (Claude di Simo) la copia di chi e' entrato: i soldati, i carri e le cannonate sono di chi ospita; qui gli assalti
		const AEyeNetState* NS = AEyeNetState::Get(this);
		int32 Now = -1;
		if (NS) { for (const FEyeNetTrench& X : NS->Trenches) { if (X.CX == Place.Center.X && X.CY == Place.Center.Y) { Now = X.Assault; break; } } }
		if (Now != Assaulting)
		{
			Assaulting = Now;
			if (Now >= 0 && Now < 2)
			{
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("whistle"), LineCenter(Now) + FVector(0, 0, 200.f), 1.f, 1.6f, 30000.f); S->PlayFar(Army[Now] >= 3 ? TEXT("raider_shout") : TEXT("bandit_shout"), LineCenter(Now), 1.f, 0.8f, 30000.f); }
				if (P && FVector::Dist2D(P->GetActorLocation(), GetActorLocation()) < 30000.f) { P->ShowMessage(FString::Printf(TEXT("ALL'ASSALTO! I %s ESCONO DALLA TRINCEA"), *GetArmyName(Now)), 3.f, true); }
			}
		}
		return;
	}
	// i morti si contano (e si tolgono dalla lista)
	for (int32 Side = 0; Side < 2; ++Side)
	{
		for (int32 i = Units[Side].Num() - 1; i >= 0; --i)
		{
			const TWeakObjectPtr<AEyeTerraEnemy>& E = Units[Side][i];
			if (!E.IsValid() || E->IsDead())
			{
				Kills[1 - Side] += 1;
				Units[Side].RemoveAtSwap(i);
			}
		}
		// i rinforzi a ondate dai camminamenti
		WaveTimer[Side] -= Dt;
		if (WaveTimer[Side] <= 0.f)
		{
			WaveTimer[Side] = FMath::FRandRange(22.f, 34.f);
			const int32 Missing = MaxPerSide - CountAlive(Side);
			if (Missing >= 3) { Spawn(Side, FMath::Min(Missing, 4), false); }
		}
	}
	// gli assalti
	if (Assaulting < 0)
	{
		AssaultTimer -= Dt;
		if (AssaultTimer <= 0.f)
		{
			AssaultTimer = FMath::FRandRange(45.f, 75.f);
			const int32 Side = CountAlive(0) == CountAlive(1) ? FMath::RandRange(0, 1) : (CountAlive(0) > CountAlive(1) ? 0 : 1);
			if (CountAlive(Side) >= 4) { StartAssault(Side); }
		}
	}
	else
	{
		AssaultTime += Dt;
		if (AssaultTime > 35.f || CountAlive(Assaulting) == 0) { EndAssault(); }
	}
	UpdateShells(Dt);
}

void AEyeFront::EndPlay(const EEndPlayReason::Type Reason)
{
	// il fronte si spegne: i soldati se ne vanno con lui
	for (int32 Side = 0; Side < 2; ++Side)
	{
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Units[Side])
		{
			if (E.IsValid()) { E->Destroy(); }
		}
		Units[Side].Reset();
		for (const TWeakObjectPtr<AEyeVehicle>& T : Tanks[Side])
		{
			// chi ci e' salito sopra se lo tiene
			if (T.IsValid() && !T->IsDriven()) { T->Destroy(); }
		}
		Tanks[Side].Reset();
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------------------
// (Claude di Simo) I FRONTI IN RETE: chi e' entrato accende le copie dei fronti che chi ospita ha acceso (AEyeNetState::Fronts)
// dove il suo mondo e' caricato, e spegne quelle che chi ospita ha spento. Stessi eserciti, stesse bandiere, stessi assalti.
// ---------------------------------------------------------------------------
void AEyeFront::ClientUpdate(AEyeTerraDirector* D, AEyeSurvivor* Player)
{
	UWorld* World = D->GetWorld();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(D);
	const AEyeNetState* NS = AEyeNetState::Get(D);
	if (!World || !W || !NS) { return; }
	auto Listed = [NS](const FIntPoint& C) { for (const FEyeNetTrench& X : NS->Trenches) { if (X.CX == C.X && X.CY == C.Y) { return true; } } return false; };
	for (TActorIterator<AEyeFront> It(World); It; ++It)
	{
		if (!It->IsActorBeingDestroyed() && !Listed(It->Place.Center)) { It->Destroy(); }
	}
	for (const FEyeNetTrench& X : NS->Trenches)
	{
		bool bOn = false;
		for (TActorIterator<AEyeFront> It(World); It; ++It) { bOn |= !It->IsActorBeingDestroyed() && It->Place.Center == FIntPoint(X.CX, X.CY); }
		if (bOn) { continue; }
		const FVector C2(X.CX * VoxelSize, X.CY * VoxelSize, 0.f);
		if (!W->IsShownAt(C2)) { continue; }
		TArray<FPlace> Near;
		W->GetGen().PlacesNear(X.CX, X.CY, 8, Near);
		for (const FPlace& Pl : Near)
		{
			if (Pl.Type != EPlace::Front || Pl.Center != FIntPoint(X.CX, X.CY)) { continue; }
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector C(Pl.Center.X * VoxelSize, Pl.Center.Y * VoxelSize, Pl.Ground * VoxelSize);
			if (AEyeFront* F = World->SpawnActor<AEyeFront>(AEyeFront::StaticClass(), FTransform(C), Params)) { F->SetupCopy(Pl, Player->GetFaction(), X.A0, X.A1); }
			break;
		}
	}
}

void AEyeFront::SetupCopy(const FPlace& P, int32 PlayerFaction, int32 A0, int32 A1)
{
	Place = P;
	MyFaction = PlayerFaction;
	bNetCopy = true;
	Army[0] = FMath::Clamp(A0, 0, 3);
	Army[1] = FMath::Clamp(A1, 0, 3);
	MakeFlags();
	UE_LOG(LogTemp, Display, TEXT("EyeFront: copia di chi ospita a (%d,%d): %s contro %s"), Place.Center.X, Place.Center.Y, *GetArmyName(0), *GetArmyName(1));
}
