// EYE IN THE SKY - (Claude delle costruzioni) I costruttori al lavoro: vedi Terra/EyeBuildSite.h.
#include "Terra/EyeBuildSite.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShieldLook.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Containers/StaticArray.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

using namespace EyeConquest;

namespace
{
	constexpr int32 Singers = 7, Rings = 6, Stones = 44, Spits = 8;
	constexpr float Femur = 194.f, Shin = 392.f, Belly = 300.f;      // le misure di Tools/gru_blender.py
	constexpr float CycleR = 10.f, CycleO = 4.f, CycleV = 8.f;
	const FVector Hips[4] = { FVector(-95, -75, 0), FVector(-95, 75, 0), FVector(95, -75, 0), FVector(95, 75, 0) };
	const FVector NeckO = FVector(0, 0, 163) * 1.5, ShoulderO = FVector(0, 20.5, 151) * 1.5;   // Tools/costruttori_blender.py
	const FLinearColor Hues[3] = { FLinearColor(1.f, 0.30f, 0.08f), FLinearColor(1.f, 0.78f, 0.42f), FLinearColor(0.45f, 0.95f, 0.12f) };

	float Sm(float A, float B, float X) { const float K = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return K * K * (3.f - 2.f * K); }
	float Hash(int32 A, int32 B = 0) { const uint32 H = HashCombineFast(GetTypeHash(A * 7919 + 13), GetTypeHash(B * 104729 + 7)) * 2654435761u; return ((H >> 9) & 0xFFFF) / 65535.f; }
	double Wrap(double X, double L) { const double M = FMath::Fmod(X, L); return M < 0.0 ? M + L : M; }

	AEyeBuildSite* SiteAt(const UObject* Ctx, int32 Place)
	{
		if (const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr) { for (TActorIterator<AEyeBuildSite> It(W); It; ++It) { if (It->GetPlace() == Place && !It->Over()) { return *It; } } }
		return nullptr;
	}
	/** I pezzi che si possono rompere, e quanto reggono. */
	float PartMax(int32 Side, int32 Part)
	{
		if (Side == 0) { return Part < 4 ? 900.f : 2600.f; }
		if (Side == 1) { return 420.f; }
		return Part == 0 ? 1100.f : 700.f;
	}
	bool Dead(int32 Side, uint16 Gone)
	{
		if (Side == 0) { return (Gone & (1 << 15)) || FMath::CountBits((uint32)(Gone & 15)) >= 2; }
		if (Side == 1) { return (Gone & ((1 << Singers) - 1)) == (1 << Singers) - 1; }
		return (Gone & 1) != 0;
	}
	struct FRigLife { float HP[16]; float Idle = 0.f, Again = 0.f; bool bSeen = false; };
	TMap<int32, FRigLife> GLife;      // (chi ospita) la vita dei pezzi, per posto
	/** Quanto e' lontano il giocatore piu' vicino (chi ospita conta tutti, gli altri solo se stessi). */
	float Nearest(const UObject* Ctx, const FVector& At)
	{
		float D = 1e9f;
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (!W) { return D; }
		for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* PC = It->Get();
			if (!PC) { continue; }
			if (PC->IsLocalController() && PC->PlayerCameraManager) { D = FMath::Min(D, (float)FVector::Dist2D(PC->PlayerCameraManager->GetCameraLocation(), At)); }
			if (PC->GetPawn()) { D = FMath::Min(D, (float)FVector::Dist2D(PC->GetPawn()->GetActorLocation(), At)); }
		}
		return D;
	}
}

// ----------------------------------------------------------------------
// Chi ospita
// ----------------------------------------------------------------------
namespace EyeBuildSite
{
	void Working(AEyeWar* War, FEyeNetConquest& S, int32 Place, int32 Side)
	{
		if (Side < 0 || Side > 2) { return; }
		FEyeNetRig* R = S.Rigs.FindByPredicate([Place](const FEyeNetRig& X) { return X.Place == Place; });
		if (!R || R->Side != Side || !R->bLive)
		{
			if (!R) { R = &S.Rigs.AddDefaulted_GetRef(); }
			R->Place = Place; R->Side = (uint8)Side; R->Gone = 0; R->bAway = false; R->Born = S.Clock; R->bLive = true; R->Way = 0; R->Spots.Reset();
			FRigLife& N = GLife.FindOrAdd(Place);
			for (int32 k = 0; k < 16; ++k) { N.HP[k] = PartMax(Side, k); }
			N.Idle = N.Again = 0.f;
			UE_LOG(LogTemp, Display, TEXT("EyeCantiere: arriva il costruttore dei %s a %s"), SideName(Side), *War->JobName(Place));
		}
		R->bAway = false;
		GLife.FindOrAdd(Place).bSeen = true;
	}

	void ServerTick(AEyeWar* War, FEyeNetConquest& S, float Dt)
	{
		for (int32 i = S.Rigs.Num() - 1; i >= 0; --i)
		{
			FEyeNetRig& R = S.Rigs[i];
			FRigLife* N = GLife.Find(R.Place);
			if (!R.bLive || !N) { S.Rigs.RemoveAt(i); continue; }   // riletto da un salvataggio
			N->Idle = N->bSeen ? 0.f : N->Idle + Dt;
			N->bSeen = false;
			if (N->Idle > 3.f && !R.bAway) { R.bAway = true; }      // finito (o fermato): se ne va
			if (N->Idle > 9.f) { GLife.Remove(R.Place); S.Rigs.RemoveAt(i); continue; }
			if (R.Way == 0) { if (AEyeBuildSite* B = SiteAt(War, R.Place)) { B->Measured(R, S.Clock); } }
			if (!Dead(R.Side, R.Gone)) { continue; }
			N->Again += Dt;
			if (N->Again > 45.f)      // ne mandano un altro
			{
				N->Again = 0.f;
				for (int32 k = 0; k < 16; ++k) { N->HP[k] = PartMax(R.Side, k); }
				R.Gone = 0;
				R.Born = S.Clock;
			}
		}
	}

	float Pace(const FEyeNetConquest& S, int32 Place)
	{
		const FEyeNetRig* R = S.Rigs.FindByPredicate([Place](const FEyeNetRig& X) { return X.Place == Place; });
		if (!R) { return 1.f; }
		if (Dead(R->Side, R->Gone)) { return 0.4f; }
		if (R->Side == 1) { return 0.5f + 0.5f * (1.f - FMath::CountBits((uint32)R->Gone) / (float)Singers); }
		return R->Gone ? 0.75f : 1.f;
	}

	void ServerHit(AEyeWar* War, FEyeNetConquest& S, int32 Id, float Damage, int32 BySide)
	{
		const int32 Part = (Id & PartMask) >> PartShift, Place = Id & ~(RigBit | PartMask);
		FEyeNetRig* R = S.Rigs.FindByPredicate([Place](const FEyeNetRig& X) { return X.Place == Place; });
		FRigLife* N = GLife.Find(Place);
		if (!R || !N || R->Side == BySide || R->bAway || (R->Gone & (1 << Part))) { return; }
		N->HP[Part] -= Damage;
		if (N->HP[Part] > 0.f) { return; }
		R->Gone |= 1 << Part;
		if (R->Side == 2) { for (int32 k = Part; k <= Rings + 1; ++k) { R->Gone |= 1 << k; } }      // tagliata: cade anche tutto quello che c'e' dietro
		if (R->Side == 0 && Dead(0, R->Gone)) { R->Gone |= 1 << 15; }
		if (!Dead(R->Side, R->Gone)) { return; }
		if (R->Side == 1) { R->Gone |= (1 << Singers) - 1; }
		static const TCHAR* What[3] = { TEXT("DISTRUTTA LA GRU DEI SEGUACI"), TEXT("SPENTO IL CORO DEI FEDELI"), TEXT("UCCISA LA LARVA DEI FNORD") };
		War->Announce(FString::Printf(TEXT("%s: I LAVORI A %s VANNO A RILENTO"), What[R->Side], *War->JobName(Place)), War->JobFeet(Place), 45000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeCantiere: rotto il costruttore di %s"), *War->JobName(Place));
	}

	void ServerBlast(AEyeWar* War, FEyeNetConquest& S, const FVector& Center, float Radius, float Damage)
	{
		for (int32 i = S.Rigs.Num() - 1; i >= 0; --i)
		{
			const int32 Place = S.Rigs[i].Place;
			if (FVector::DistSquared2D(War->JobFeet(Place), Center) > FMath::Square(4500.f + Radius * 2.f)) { continue; }
			const AEyeBuildSite* B = SiteAt(War, Place);
			float D = 0.f;
			const int32 Part = B ? B->NearPart(Center, D) : -1;
			if (Part >= 0 && D < Radius * 1.5f) { ServerHit(War, S, RigBit | (Part << PartShift) | Place, FMath::Min(Damage, 900.f) * 1.5f * (1.f - D / (Radius * 1.5f)), -1); }
		}
	}

	// ----------------------------------------------------------------------
	// Tutti
	// ----------------------------------------------------------------------
	void Tick(AEyeWar* War, float Dt)
	{
		const AEyeNetState* NS = AEyeNetState::Get(War);
		if (!NS || !EyeConquest::Get(War)) { return; }
		const FEyeNetConquest& S = NS->Conquest;
		static float Clock = 0.f;      // l'orologio di chi ospita arriva a scatti: in mezzo si va avanti da soli
		Clock += Dt;
		if (FMath::Abs(Clock - S.Clock) > 1.5f || !EyeNet::IsClient(War)) { Clock = S.Clock; }
		TArray<AEyeBuildSite*, TInlineAllocator<8>> Have;
		for (TActorIterator<AEyeBuildSite> It(War->GetWorld()); It; ++It)
		{
			const int32 Place = It->GetPlace();
			const FEyeNetRig* R = S.Rigs.FindByPredicate([Place](const FEyeNetRig& X) { return X.Place == Place; });
			if (It->Over()) { It->Destroy(); continue; }
			if (!R || R->bAway || R->Side != It->GetSide()) { It->Leave(); } else { It->Read(*R, Clock); }
			Have.Add(*It);
		}
		for (const FEyeNetRig& R : S.Rigs)
		{
			if (R.bAway || R.Side > 2 || Have.ContainsByPredicate([&R](const AEyeBuildSite* B) { return B->GetPlace() == R.Place; })) { continue; }
			const FVector At = War->JobFeet(R.Place);
			if (At.IsZero() || Nearest(War, At) > 60000.f) { continue; }
			FActorSpawnParameters SP;
			SP.ObjectFlags |= RF_Transient;
			if (AEyeBuildSite* B = War->GetWorld()->SpawnActor<AEyeBuildSite>(At, FRotator::ZeroRotator, SP)) { B->Setup(War, R); B->Read(R, Clock); }
		}
	}

	int32 Ray(const UObject* Ctx, const FVector& Start, const FVector& Dir, float& Best, int32 IgnoreSide)
	{
		int32 Out = -1;
		if (const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr)
		{
			for (TActorIterator<AEyeBuildSite> It(W); It; ++It)
			{
				int32 Part = -1;
				if (It->GetSide() != IgnoreSide && It->RayPart(Start, Dir, Best, Part)) { Out = RigBit | (Part << PartShift) | It->GetPlace(); }
			}
		}
		return Out;
	}

	void Spark(const UObject* Ctx, int32 Id, const FVector& At, float Damage)
	{
		if (AEyeBuildSite* B = SiteAt(Ctx, Id & ~(RigBit | PartMask))) { B->Spark(At, Damage); }
	}

	bool Push(const UObject* Ctx, FVector& Center, float Radius)
	{
		bool bAny = false;
		if (const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr) { for (TActorIterator<AEyeBuildSite> It(W); It; ++It) { bAny |= It->PushOut(Center, Radius); } }
		return bAny;
	}

	void SortSolid(int32 Style, int32 Box, TArray<int32>& Solid)
	{
		const int32 W = Box * 2;
		auto Key = [&](int32 I) -> int32
		{
			const int32 X = I % W - Box, Y = (I / W) % W - Box, Z = I / (W * W);
			if (Style == 2) { return FMath::RoundToInt((FMath::Sqrt((X + 0.5f) * (X + 0.5f) + (Y + 0.5f) * (Y + 0.5f)) + Z * 0.45f) * 64.f) * 4 + (I & 3); }      // dal centro verso fuori
			if (Style == 0) { const int32 A = FMath::Abs(X) > FMath::Abs(Y) ? (X > 0 ? 0 : 2) * 64 + Y + Box : (Y > 0 ? 1 : 3) * 64 + X + Box; return (Z / 4) * 100000 + (A / 5) * 100 + Z % 4; }   // a pannelli: una fascia di quattro, un pezzo alla volta lungo il giro
			return Z * 100000 + (int32)(HashCombineFast(X * 73 + 5, Y * 179 + 11) % 9973u);      // Fedeli: i pezzi tornano sparsi, uno strato alla volta
		};
		// si parte da terra e si aggiunge sempre un blocco che ne tocca uno gia' messo: a meta' lavoro niente sta per aria (altrimenti la prima
		// esplosione vicina lo fa crollare, AEyeVoxelWorld::CheckCollapse). Fra quelli possibili, prima quello che dice Key
		using FItem = TPair<int32, int32>;
		auto Less = [](const FItem& A, const FItem& B) { return A.Key != B.Key ? A.Key < B.Key : A.Value < B.Value; };
		const int32 Num = Solid.Num(), Layer = W * W;
		if (!Num) { return; }
		int32 MinZ = MAX_int32, MaxI = 0;
		for (int32 I : Solid) { MinZ = FMath::Min(MinZ, I / Layer); MaxI = FMath::Max(MaxI, I); }
		TBitArray<> Wait(false, MaxI + 1);      // ancora da mettere in fila
		for (int32 I : Solid) { Wait[I] = true; }
		TArray<FItem> Heap, Rest;
		TArray<int32> Out;
		Out.Reserve(Num);
		auto Push = [&](int32 I) { if (I >= 0 && I <= MaxI && Wait[I]) { Wait[I] = false; Heap.HeapPush(FItem(Key(I), I), Less); } };
		auto Grow = [&]()
		{
			while (Heap.Num())
			{
				FItem T;
				Heap.HeapPop(T, Less, EAllowShrinking::No);
				Out.Add(T.Value);
				const int32 X = T.Value % W, Y = (T.Value / W) % W;
				if (X > 0) { Push(T.Value - 1); }
				if (X < W - 1) { Push(T.Value + 1); }
				if (Y > 0) { Push(T.Value - W); }
				if (Y < W - 1) { Push(T.Value + W); }
				Push(T.Value - Layer); Push(T.Value + Layer);
			}
		};
		for (int32 I : Solid) { if (I / Layer == MinZ) { Push(I); } }
		Grow();
		const int32 Firm = Out.Num();
		// quello che nel progetto tocca solo di spigolo (cavi, anelli): alla fine, un pezzo per volta
		for (int32 I : Solid) { if (Wait[I]) { Rest.Emplace(Key(I), I); } }
		Rest.Sort(Less);
		for (const FItem& T : Rest) { Push(T.Value); Grow(); }
		if (Firm < Num) { UE_LOG(LogTemp, Display, TEXT("EyeCantiere: stile %d, %d blocchi su %d non toccano terra nel progetto: si fanno per ultimi"), Style, Num - Firm, Num); }
		Solid = MoveTemp(Out);
	}
}

// ----------------------------------------------------------------------
// Il costruttore: i pezzi
// ----------------------------------------------------------------------
AEyeBuildSite::AEyeBuildSite()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AEyeBuildSite::Piece(const TCHAR* Name, float Scale)
{
	UStaticMesh* Mesh = EyeAssets::CloseBody(Name);
	if (!Mesh) { UE_LOG(LogTemp, Warning, TEXT("EyeCantiere: manca il modello SM_%s"), Name); }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(RootComponent);
	M->SetUsingAbsoluteLocation(true); M->SetUsingAbsoluteRotation(true); M->SetUsingAbsoluteScale(true);
	M->SetStaticMesh(Mesh);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetVisibleInRayTracing(false);
	M->SetWorldScale3D(FVector(Scale));
	M->RegisterComponent();
	P.Add(M);
	return M;
}

UInstancedStaticMeshComponent* AEyeBuildSite::Swarm(const TCHAR* Name, int32 Num)
{
	UInstancedStaticMeshComponent* M = NewObject<UInstancedStaticMeshComponent>(this);
	M->SetupAttachment(RootComponent);
	M->SetUsingAbsoluteLocation(true); M->SetUsingAbsoluteRotation(true); M->SetUsingAbsoluteScale(true);
	M->SetStaticMesh(EyeAssets::CloseBody(Name));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetVisibleInRayTracing(false);
	M->SetWorldLocation(Feet);
	M->RegisterComponent();
	for (int32 k = 0; k < Num; ++k) { M->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.001f)), false); }
	Many.Add(M);
	return M;
}

UPointLightComponent* AEyeBuildSite::Lamp(const FLinearColor& C, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetUsingAbsoluteLocation(true);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(0.f);
	L->SetLightColor(C);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->RegisterComponent();
	Lamps.Add(L);
	return L;
}

void AEyeBuildSite::Setup(AEyeWar* InWar, const FEyeNetRig& R)
{
	War = InWar;
	Place = R.Place;
	Side = FMath::Clamp((int32)R.Side, 0, 2);
	Feet = War->JobFeet(Place);
	SetActorHiddenInGame(true);      // finche' non si sa dove puo' stare
	bWalls = false;
	const FLayout* L = EyeConquest::Get(War);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (Place & AEyeWar::CoreBit) { Half = 480.0; Tall = 900.0; }
	else if (L && L->Points.IsValidIndex(Place) && W)
	{
		const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
		Yaw = FRotator(0.f, L->Points[Place].BarracksYaw, 0.f);
		if (All.IsValidIndex(Place))
		{
			const EyeBase::FPlan& Pl = EyeBase::Plan(Side, All[Place].Size);
			Half = Pl.Box * EyeTerra::VoxelSize;
			int32 Up = 0;
			for (int32 I : Pl.Solid) { Up = FMath::Max(Up, Pl.Cell(I).Z); }
			Tall = (Up + 1) * EyeTerra::VoxelSize;
		}
	}
	switch (Side) { case 0: SetupCrane(); break; case 1: SetupChoir(); break; default: SetupLarva(); }
}

void AEyeBuildSite::Read(const FEyeNetRig& R, float Clock)
{
	bLeaving = false;
	Away = FMath::Max(0.f, Away - 0.02f);
	if (R.Way && !bReady)
	{
		bReady = true;
		bRound = R.Way == 1; Arc0 = R.ArcFrom; ArcLen = R.ArcLen; Spots = R.Spots;
		SetActorHiddenInGame(false);
	}
	const float Now = FMath::Max(0.f, Clock - R.Born);
	if (FMath::Abs(Now - T) > 1.f) { T = Now; }      // lo stesso orologio per tutti; i piccoli scarti si recuperano senza scatti
	else { T += (Now - T) * 0.02f; }
	if (Born >= 0.f && FMath::Abs(Born - R.Born) > 1.f && Gone)      // ne e' arrivato un altro
	{
		Gone = 0;
		Falls.Reset();
		for (UStaticMeshComponent* M : P) { if (M) { M->SetVisibility(true); } }
		Legs.Reset();
		Beat = -1;
	}
	Born = R.Born;
	for (int32 k = 0; k < 16; ++k) { if ((R.Gone & (1 << k)) && !(Gone & (1 << k))) { Lose(k); } }
}

// ----------------------------------------------------------------------
// Il giro attorno al posto
// ----------------------------------------------------------------------
double AEyeBuildSite::RingLen(double Out) const { return 8.0 * Half + 2.0 * PI * Out; }

FVector AEyeBuildSite::Ring(double S, double Out, FVector* Along) const { return FEyeSiteTrack{ Feet, Yaw, Half }.At(S, Out, Along); }

FVector FEyeSiteTrack::At(double S, double Out, FVector* Along) const
{
	const double Q = 2.0 * Half + 0.5 * PI * Out;
	S = Wrap(S, 4.0 * Q);
	const int32 k = FMath::Min(3, (int32)(S / Q));
	const double X = S - k * Q;
	FVector Loc, Dir;
	if (X < 2.0 * Half) { Loc = FVector(Half + Out, -Half + X, 0.0); Dir = FVector(0.0, 1.0, 0.0); }
	else { const double A = (X - 2.0 * Half) / FMath::Max(1.0, Out); Loc = FVector(Half + Out * FMath::Cos(A), Half + Out * FMath::Sin(A), 0.0); Dir = FVector(-FMath::Sin(A), FMath::Cos(A), 0.0); }
	const FRotator R = Yaw + FRotator(0.f, 90.f * k, 0.f);
	if (Along) { *Along = R.RotateVector(Dir); }
	return Feet + R.RotateVector(Loc);
}

float AEyeBuildSite::GroundAt(const FVector& At) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Q(At.X, At.Y, Feet.Z + 60.f);
	return W && W->IsGeneratedAt(Q) ? W->GroundNear(Q, 260.f) : (float)Feet.Z;
}

namespace
{
	/** Le misure di chi deve muoversi: Need cm liberi da ogni parte fino a Up; piu' in alto (da SlimUp a SlimTop) ne bastano Slim; Lane: serve anche una corsia piu' in fuori. */
	struct FNeed { double Out = 0.0, Need = 0.0, Up = 0.0, Slim = 0.0, SlimTop = 0.0, Lane = 0.0; int32 Sing = 0; };

	/** Sul mondo com'e' nato (EyeTerraGen), cosi' non importa chi c'e' vicino e cosa e' gia' caricato. Gira fuori dal gioco: non costa fotogrammi. */
	TSharedPtr<FEyeSiteWay> Measure(const EyeTerra::FGenerator& G, const FEyeSiteTrack& K, const FNeed& A, const TArray<FVector>& Props)
	{
		using namespace EyeTerra;
		TMap<FIntPoint, TArray<uint8>> Cols;
		auto Solid = [&](const FVector& P) -> bool
		{
			const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
			if (V.Z < 0) { return true; }
			if (V.Z >= WorldHeight) { return false; }
			const FIntPoint C(FloorDiv(V.X, ChunkSize), FloorDiv(V.Y, ChunkSize));
			TArray<uint8>* D = Cols.Find(C);
			if (!D) { D = &Cols.Add(C); D->SetNumZeroed(ColumnVolume); G.GenerateColumn(C.X, C.Y, D->GetData()); }
			return (*D)[Idx(V.X - C.X * ChunkSize, V.Y - C.Y * ChunkSize, V.Z)] != 0;
		};
		auto Room = [&](double S, double Out, double Need, double Up, double From) -> bool
		{
			const FVector C = K.At(S, Out);
			for (const FVector& P : Props) { if (FVector::DistSquared2D(P, C) < FMath::Square(Need + 190.0)) { return false; } }      // gli oggetti da campo (bracieri, statue, gru rotte)
			const int32 M = FMath::Max(1, FMath::CeilToInt(Need / 110.0));      // fitto: un pilastro o un lampione largo due blocchi non deve scappare
			for (int32 x = -M; x <= M; ++x)
			{
				for (int32 y = -M; y <= M; ++y)
				{
					if (x * x + y * y > M * M + 1) { continue; }
					for (double Z = From; Z < Up; Z += 95.0) { if (Solid(C + FVector(x * Need / M, y * Need / M, Z))) { return false; } }
				}
			}
			return true;
		};
		TSharedPtr<FEyeSiteWay> W = MakeShared<FEyeSiteWay>();
		const double Len = K.Len(A.Out);
		const int32 N = FMath::Clamp(FMath::RoundToInt(Len / 180.0), 12, 90);
		TArray<bool> Free;
		Free.Init(true, N);
		int32 Good = 0;
		for (int32 i = 0; i < N; ++i)
		{
			const double S = Len * i / N;
			Free[i] = Room(S, A.Out, A.Need, A.Up, 110.0) && (A.Slim <= 0.0 || Room(S, A.Out, A.Slim, A.SlimTop, A.Up));
			Good += Free[i] ? 1 : 0;
		}
		W->bRound = Good == N;
		W->ArcLen = Len;
		if (W->bRound) { return W; }
		if (A.Lane > 0.0) { for (int32 i = 0; i < N; ++i) { if (Free[i]) { const double S = Len * i / N; Free[i] = Room(S / Len * K.Len(A.Out + A.Lane), A.Out + A.Lane, A.Need * 0.8, A.Up, 110.0); } } }      // torna indietro piu' in fuori
		int32 Best = 0, BestAt = 0, Run = 0;
		for (int32 i = 0; i < N * 2; ++i) { Run = Free[i % N] ? Run + 1 : 0; if (Run > Best && Run <= N) { Best = Run; BestAt = i - Run + 1; } }
		W->Arc0 = Len * BestAt / N;
		W->ArcLen = FMath::Max(1.0, Len * (Best - 1) / N);
		// i cantori: ognuno vicino al suo posto nel giro, ma dove ci sta tutto (le canne sono larghe): un po' di lato, o piu' in fuori
		for (int32 i = 0; i < A.Sing; ++i)
		{
			const double Slice = 1.0 / A.Sing;
			FVector2f Spot((float)(i * Slice * Len), -1.f);      // non ci sta da nessuna parte: canta dall'alto
			for (int32 r = 0; r < 4 && Spot.Y < 0.f; ++r)
			{
				const double O = A.Out + r * 160.0, L = K.Len(O);
				for (int32 k = 0; k < 11 && Spot.Y < 0.f; ++k) { const double At = L * i * Slice + ((k + 1) / 2) * (k % 2 ? 1.0 : -1.0) * (L * Slice - 420.0) / 10.0; if (Room(At, O, A.Need + 50.0, A.Up, 110.0)) { Spot = FVector2f((float)At, (float)O); } }
			}
			W->Spots.Add(Spot);
		}
		return W;
	}
}

void AEyeBuildSite::Survey(double Out, double Need, double Up, double Slim, double SlimUp)
{
	RingOut = Out;
	if (EyeNet::IsClient(this)) { return; }      // lo dice chi ospita
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	FNeed A;
	A.Out = Out; A.Need = Need; A.Up = Up; A.Slim = Slim; A.SlimTop = SlimUp;
	if (Side == 1) { A.Sing = Singers; }
	if (Side == 2) { A.Lane = 300.0; }
	TArray<FVector> Props;
	if (const AEyeFieldProps* F = AEyeFieldProps::Get(this)) { for (const FEyeFieldItem& I : F->All()) { if (I.Broken == 0 && FVector::DistSquared2D(I.At, Feet) < FMath::Square(Half + 3000.0)) { Props.Add(I.At); } } }
	const EyeTerra::FGenerator G = W->GetGen();
	const FEyeSiteTrack K{ Feet, Yaw, Half };
	bAsked = true;
	Asked = UE::Tasks::Launch(UE_SOURCE_LOCATION, [G, K, A, Props]() { return Measure(G, K, A, Props); }, UE::Tasks::ETaskPriority::BackgroundNormal);
}

void AEyeBuildSite::Measured(FEyeNetRig& R, float Clock)
{
	if (!bAsked || !Asked.IsCompleted()) { return; }
	bAsked = false;
	const TSharedPtr<FEyeSiteWay> W = Asked.GetResult();
	Asked = {};
	if (!W.IsValid()) { return; }
	R.ArcFrom = (float)W->Arc0; R.ArcLen = (float)W->ArcLen; R.Spots = W->Spots;
	R.Way = W->bRound ? 1 : 2;
	R.Born = Clock;      // arriva adesso
	if (!W->bRound) { UE_LOG(LogTemp, Display, TEXT("EyeCantiere: attorno c'e' spazio per %.0f m su %.0f"), W->ArcLen / 100.0, RingLen(RingOut) / 100.0); }
}

double AEyeBuildSite::Wander(double Dist) const
{
	if (bRound) { return Arc0 + Dist; }
	const double X = Wrap(Dist, ArcLen * 2.0);
	return Arc0 + (X > ArcLen ? ArcLen * 2.0 - X : X);
}

void AEyeBuildSite::Refresh()
{
	Todo.Reset();
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const bool bPoint = !(Place & AEyeWar::CoreBit);
	bWalls = bPoint && W && BarracksHP(this, Place) < 100;
	if (bWalls)
	{
		const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
		if (All.IsValidIndex(Place))
		{
			const EyeBase::FState St = EyeBase::StateOf(All[Place], Place);
			const EyeBase::FPlan& Pl = EyeBase::Plan(St.bRazed ? Side : (int32)St.Style, All[Place].Size);
			int32 Looked = 0;
			bool bFirst = true;
			for (int32 k = FMath::Clamp(Cursor, 0, Pl.Solid.Num()); k < Pl.Solid.Num() && Todo.Num() < 260 && Looked < 6000; ++k, ++Looked)
			{
				const FIntVector V = All[Place].ToWorld(Pl.Cell(Pl.Solid[k]));
				if ((W->GetVoxel(V) & 0x7F) == Pl.Cells[Pl.Solid[k]]) { continue; }
				if (bFirst) { bFirst = false; Cursor = k; }
				Todo.Add(W->VoxelCenter(V));
			}
			if (bFirst) { Cursor = Looked >= 6000 ? Cursor + Looked : 0; }
		}
	}
	if (Todo.Num() < 8)      // i muri ci sono: si lavora sulla facciata (il generatore, lo scudo, la contraerea), o sul nucleo
	{
		for (int32 k = 0; k < 60; ++k)
		{
			const double A = Hash(k, 3) * 2.0 * PI, Z = (0.1 + 0.75 * Hash(k, 5)) * Tall;
			FVector D(FMath::Cos(A), FMath::Sin(A), 0.0);
			D /= FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y));
			Todo.Add(Feet + Yaw.RotateVector(D * (bPoint ? Half - 90.0 : 330.0) + FVector(0.0, 0.0, Z)));
		}
	}
}

FVector AEyeBuildSite::Target(const FVector& Near, int32 Seed)
{
	if (Todo.Num() == 0) { Refresh(); }
	FVector Best = Todo.Num() ? Todo[0] : Feet + FVector(0.0, 0.0, 300.0);
	double BestD = 1e30;
	for (int32 k = 0; k < FMath::Min(24, Todo.Num()); ++k)
	{
		const FVector& Q = Todo[FMath::Min(Todo.Num() - 1, (int32)(Hash(k, Seed) * Todo.Num()))];
		const double D = FVector::DistSquared(Q, Near);
		if (D < BestD) { BestD = D; Best = Q; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Rompersi
// ----------------------------------------------------------------------
void AEyeBuildSite::Drop(UStaticMeshComponent* M, const FVector& Kick)
{
	if (!M || !M->IsVisible()) { return; }
	FFall F;
	F.M = M;
	F.V = Kick + FVector(FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(120.f, 420.f));
	F.W = FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-120.f, 120.f));
	Falls.Add(F);
}

void AEyeBuildSite::Lose(int32 Part)
{
	Gone |= 1 << Part;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const FBall* B = Balls.FindByPredicate([Part](const FBall& X) { return X.Part == Part; });
	const FVector At = B ? B->C : Feet + FVector(0.0, 0.0, 300.0), Away2 = (At - Feet).GetSafeNormal2D() * 240.0;
	if (Side == 0)
	{
		if (P.Num() < 20) { return; }
		if (Part < 4) { for (int32 k : { 1 + Part, 5 + Part, 9 + Part }) { Drop(P[k], Away2); } Hurt = 1.f; }
		else { for (UStaticMeshComponent* M : P) { Drop(M, Away2 * 0.5); } }
		if (FX) { FX->Debris(At, FLinearColor(0.14f, 0.07f, 0.04f), Part < 4 ? 14 : 40, Away2, 700.f, 14.f); FX->Sparks(At, FVector::UpVector, 26, Hues[0], 1300.f); FX->Flash(At, FLinearColor(1.f, 0.5f, 0.2f), 30.f, 1400.f, 0.25f); FX->Smoke(At, Part < 4 ? 3 : 9, 180.f, FLinearColor(0.05f, 0.05f, 0.05f), 6.f, 140.f); }
		if (Sfx) { Sfx->Play(TEXT("impact_metal"), At, 1.f, 0.55f, 9000.f); }
	}
	else if (Side == 1)
	{
		if (Part >= Singers || P.Num() < (Part + 1) * 5) { return; }
		for (int32 k = 0; k < 5; ++k) { Drop(P[Part * 5 + k], Away2); }
		if (FX) { FX->Debris(At, FLinearColor(0.55f, 0.54f, 0.52f), 26, Away2, 620.f, 12.f); FX->Sparks(At, FVector::UpVector, 30, Hues[1], 1100.f); FX->Flash(At, Hues[1], 26.f, 1200.f, 0.3f); }
		if (Sfx) { Sfx->Play(TEXT("wail"), At, 0.9f, 1.25f, 9000.f); }
	}
	else
	{
		if (Part > Rings + 1 || P.Num() < Rings + 2) { return; }
		Drop(P[Part], Away2 * 0.4);
		if (FX) { FX->Debris(At, FLinearColor(0.16f, 0.03f, 0.02f), 18, Away2, 560.f, 13.f); FX->Sparks(At, FVector::UpVector, 26, Hues[2], 900.f); FX->Smoke(At, 3, 150.f, FLinearColor(0.10f, 0.20f, 0.03f), 4.f, 40.f); }
		if (Sfx) { Sfx->Play(Part ? TEXT("splash") : TEXT("screech"), At, 1.f, Part ? 0.7f : 0.6f, 9000.f); }
	}
}

void AEyeBuildSite::Spark(const FVector& At, float Damage)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	FX->Sparks(At, FVector::UpVector, FMath::Clamp(FMath::RoundToInt(Damage * 0.2f), 4, 14), Hues[Side], 900.f);
	if (Side == 1) { FX->Debris(At, FLinearColor(0.55f, 0.54f, 0.52f), 3, FVector::ZeroVector, 380.f, 7.f); }
	if (Side == 2) { FX->Debris(At, FLinearColor(0.16f, 0.03f, 0.02f), 3, FVector::ZeroVector, 380.f, 7.f); }
	Hurt = FMath::Min(1.f, Hurt + Damage / 400.f);
}

bool AEyeBuildSite::RayPart(const FVector& Start, const FVector& Dir, float& Best, int32& OutPart) const
{
	bool bHit = false;
	if (!bNear || bLeaving) { return false; }
	for (const FBall& B : Balls)
	{
		if (Gone & (1 << B.Part)) { continue; }
		const FVector D = B.C - Start;
		const double Mid = D | Dir, Q = D.SizeSquared() - Mid * Mid, R2 = (double)B.R * B.R;
		if (Mid < 0.0 || Q > R2) { continue; }
		const double Hit = FMath::Max(0.0, Mid - FMath::Sqrt(R2 - Q));
		if (Hit < Best) { Best = (float)Hit; OutPart = B.Part; bHit = true; }
	}
	return bHit;
}

int32 AEyeBuildSite::NearPart(const FVector& At, float& OutD) const
{
	int32 Best = -1;
	OutD = 1e9f;
	for (const FBall& B : Balls) { if (Gone & (1 << B.Part)) { continue; } const float D = FMath::Max(0.0, FVector::Dist(B.C, At) - B.R); if (D < OutD) { OutD = D; Best = B.Part; } }
	return Best;
}

bool AEyeBuildSite::Spot(FVector& Out) const
{
	const int32 Want = Side == 0 ? 15 : 0;
	const FBall* B = Balls.FindByPredicate([&](const FBall& X) { return X.Part == Want && !(Gone & (1 << X.Part)); });
	if (!B) { B = Balls.FindByPredicate([&](const FBall& X) { return !(Gone & (1 << X.Part)); }); }
	if (!B) { return false; }
	Out = B->C;
	return true;
}

int32 AEyeBuildSite::Buried(FString& Who) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	int32 N = 0;
	if (!W || !bNear || T < 4.f || Away > 0.f) { return 0; }
	for (const FBall& B : Balls)
	{
		if ((Gone & (1 << B.Part)) || !W->IsGeneratedAt(B.C) || !W->IsSolid(AEyeVoxelWorld::ToVoxel(B.C))) { continue; }
		++N;
		const FVector D = Yaw.UnrotateVector(B.C - Feet);
		Who = FString::Printf(TEXT("pezzo %d a %.0f %.0f %.0f"), B.Part, D.X / 200.0, D.Y / 200.0, D.Z / 200.0);
	}
	return N;
}

FString AEyeBuildSite::Tell() const
{
	FVector C = FVector::ZeroVector;
	Spot(C);
	return FString::Printf(TEXT("%s al posto %d, tempo %.1f, corpo a %.0f %.0f %.0f, mancano %x, giro %s (%.0f m), da fare %d%s"), Side == 0 ? TEXT("gru") : (Side == 1 ? TEXT("coro") : TEXT("larva")), Place, T, C.X - Feet.X, C.Y - Feet.Y, C.Z - Feet.Z, Gone,
		bRound ? TEXT("intero") : TEXT("a pezzi"), ArcLen / 100.0, Todo.Num(), bWalls ? TEXT(" (muri)") : TEXT(""));
}

bool AEyeBuildSite::PushOut(FVector& Center, float Radius) const
{
	if (!bNear || bLeaving || FVector::DistSquared2D(Center, Feet) > FMath::Square(Half + 2500.0)) { return false; }
	bool bAny = false;
	for (const FBall& B : Balls)
	{
		if ((Gone & (1 << B.Part)) || B.C.Z - B.R > Center.Z + 90.0) { continue; }
		const FVector D(Center.X - B.C.X, Center.Y - B.C.Y, 0.0);
		const double R = B.R * 0.92 + Radius, L = D.Size2D();
		if (L >= R) { continue; }
		Center += (L > 1.0 ? D / L : FVector(1.0, 0.0, 0.0)) * (R - L);
		bAny = true;
	}
	return bAny;
}

// ----------------------------------------------------------------------
// Il tempo
// ----------------------------------------------------------------------
void AEyeBuildSite::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!War) { return; }
	T += Dt;
	if (bLeaving) { Away += Dt / (Side == 2 ? 3.f : 4.f); }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Eye = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Feet;
	const float Far = FVector::Dist2D(Eye, Feet);
	const bool bShow = bReady && Far < 32000.f;
	if (IsHidden() == bShow) { SetActorHiddenInGame(!bShow); }
	bNear = Nearest(this, Feet) < 32000.f;      // chi ospita lo muove anche se vicino c'e' solo un altro giocatore: i colpi li conta lui
	if (!bNear || !bReady) { return; }
	TodoT -= Dt;
	if (TodoT <= 0.f) { TodoT = 0.6f; Refresh(); }
	NoiseT -= Dt;
	Hurt = FMath::Max(0.f, Hurt - Dt * 1.6f);
	Balls.Reset();
	switch (Side) { case 0: TickCrane(Dt); break; case 1: TickChoir(Dt); break; default: TickLarva(Dt); }
	// i pezzi che cadono: si posano, restano un po', affondano
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 i = Falls.Num() - 1; i >= 0; --i)
	{
		FFall& F = Falls[i];
		UStaticMeshComponent* M = F.M.Get();
		if (!M) { Falls.RemoveAtSwap(i); continue; }
		F.T += Dt;
		FVector L = M->GetComponentLocation();
		if (!F.bDown)
		{
			F.V.Z -= 1500.0 * Dt;
			L += F.V * Dt;
			M->SetWorldRotation((FQuat::MakeFromEuler(F.W * Dt) * M->GetComponentQuat()).Rotator());
			const FBoxSphereBounds Bd = M->Bounds;
			const float Low = L.Z - FMath::Max(12.0, Bd.Origin.Z - Bd.BoxExtent.Z < L.Z ? L.Z - (Bd.Origin.Z - Bd.BoxExtent.Z) : 12.0), G = GroundAt(L);
			if (Low < G && F.V.Z < 0.0)
			{
				L.Z += G - Low;
				if (F.V.Z < -420.0) { F.V *= FVector(0.45, 0.45, -0.28); F.W *= 0.4; if (FX) { FX->Smoke(FVector(L.X, L.Y, G), 2, 120.f, FLinearColor(0.20f, 0.18f, 0.16f), 2.2f, 30.f); } }
				else { F.bDown = true; F.T = 0.f; }
			}
			M->SetWorldLocation(L);
		}
		else if (F.T > 14.f) { M->SetWorldLocation(L - FVector(0.0, 0.0, 45.0 * Dt)); if (F.T > 21.f) { M->SetVisibility(false); Falls.RemoveAtSwap(i); } }
	}
}

// ----------------------------------------------------------------------
// SEGUACI: la gru-ragno
//   0 corpo, 1-4 femori, 5-8 tibie, 9-12 piedi, 13 torre, 14 braccio, 15 gancio, 16 il pezzo appeso, 17 quello che aspetta, 18 il cavo, 19 le catene del pezzo
// ----------------------------------------------------------------------
void AEyeBuildSite::SetupCrane()
{
	Sc = (Place & AEyeWar::CoreBit) ? 1.0f : FMath::Clamp((float)Tall / 1250.f, 1.05f, 1.45f);
	Survey(470.0 * Sc + 120.0, 290.0 * Sc, 430.0 * Sc, 170.0 * Sc, 950.0 * Sc);      // le zampe sono larghe, la torre no
	Piece(TEXT("GRU_Corpo"), Sc);
	for (const TCHAR* N : { TEXT("GRU_Femore"), TEXT("GRU_Tibia"), TEXT("GRU_Piede") }) { for (int32 k = 0; k < 4; ++k) { Piece(N, Sc); } }
	Piece(TEXT("GRU_Torre"), Sc);
	Piece(TEXT("GRU_Braccio"), Sc);
	Piece(TEXT("GRU_Gancio"), Sc);
	Piece(TEXT("GRU_Pannello"), Sc);
	Piece(TEXT("GRU_Pannello"), Sc);
	Piece(TEXT("GRU_Cavo"), Sc);
	Piece(TEXT("GRU_Brache"), Sc);
	Lamp(FLinearColor(1.f, 0.14f, 0.05f), 1500.f);
	Lamp(FLinearColor(0.55f, 0.75f, 1.f), 1400.f);      // la saldatura
	Lamp(FLinearColor(1.f, 0.66f, 0.36f), 2900.f);      // il faro da cantiere sotto il braccio: illumina la gru e dove si lavora
}

void AEyeBuildSite::TickCrane(float Dt)
{
	if (P.Num() < 20 || (Gone & (1 << 15))) { for (UPointLightComponent* L : Lamps) { L->SetIntensity(0.f); } return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	// scende dal cielo a zampe raccolte, come le capsule degli operai; alla fine riparte coi razzi
	const float In = FMath::Clamp(T / 1.7f, 0.f, 1.f), Sky = 9000.f * FMath::Square(1.f - In) + 16000.f * FMath::Pow(FMath::Clamp(Away, 0.f, 1.f), 2.6f);
	const float Work = FMath::Max(0.f, T - 3.f);
	const int32 k = FMath::FloorToInt(Work / CycleR);
	const float U = Work / CycleR - k, Go = Sm(0.f, 0.42f, U), W = FMath::Clamp((U - 0.42f) / 0.58f, 0.f, 1.f);
	const double Stride = 560.0 * Sc;
	FVector Along;
	const double S0 = Wander((k + Go) * Stride);
	const FVector C = Ring(S0, RingOut, &Along);
	const double Turn90 = Along.Rotation().Yaw;
	const FVector OutDir = (C - Ring(S0, 1.0)).GetSafeNormal2D();
	// --- il corpo: molleggia, si inclina verso la zampa che manca, trema quando lo colpiscono ---
	Dip = FMath::FInterpTo(Dip, 0.f, Dt, 5.f);
	FVector Miss = FVector::ZeroVector;
	for (int32 i = 0; i < 4; ++i) { if (Gone & (1 << i)) { Miss += Hips[i].GetSafeNormal(); } }
	Lean = FMath::VInterpTo(Lean, Miss * 8.0, Dt, 3.f);
	const float Bob = FMath::Sin(T * 2.1f) * 5.f + FMath::Sin(T * 5.3f + 1.f) * 1.5f, Fold = Sky > 30.f ? 1.f : 0.f;
	const double G = GroundAt(C);
	const FVector Body(C.X, C.Y, G + Belly * Sc * (1.0 - 0.16 * Miss.Size()) + Bob - Dip * 55.f * Sc + Sky);
	const FRotator BR(-Lean.X + FMath::Sin(T * 1.7f) * 0.7f - Hurt * FMath::Sin(T * 41.f) * 1.5f, Turn90, Lean.Y + FMath::Sin(T * 1.3f + 2.f) * 0.8f);
	P[0]->SetWorldLocationAndRotation(Body, BR);
	Balls.Add({ Body + FVector(0.0, 0.0, 20.0 * Sc), 135.f * Sc, 15 });
	if (In >= 1.f && !bWasUp)
	{
		bWasUp = true;
		Dip = 1.6f;
		if (FX) { for (int32 i = 0; i < 6; ++i) { const float A = i * PI / 3.f; FX->Smoke(FVector(C.X, C.Y, G) + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 260.f * Sc, 2, 220.f, FLinearColor(0.22f, 0.19f, 0.16f), 3.f, 60.f); } FX->Debris(FVector(C.X, C.Y, G + 20.0), FLinearColor(0.2f, 0.18f, 0.16f), 22, FVector::ZeroVector, 700.f, 12.f); }
		if (Sfx) { Sfx->Play(TEXT("impact_metal"), C, 1.f, 0.45f, 12000.f); }
	}
	if (In < 1.f) { bWasUp = false; }
	// --- le zampe: ogni piede sta fermo finche' il corpo non se ne allontana, poi fa il passo; a coppie in diagonale ---
	const FVector Vel = U < 0.42f ? Along * (Stride * 1.5 / (0.42 * CycleR)) * FMath::Sin(PI * U / 0.42f) * (Wander((k + Go) * Stride + 5.0) >= S0 ? 1.0 : -1.0) : FVector::ZeroVector;
	auto Rest = [&](int32 i) { FVector F = Hips[i] * Sc; F += FVector(Hips[i].X * 0.95, Hips[i].Y, 0.0).GetSafeNormal() * 282.0 * Sc; FVector Q = C + FRotator(0.f, Turn90, 0.f).RotateVector(FVector(F.X, F.Y, 0.0)); Q.Z = GroundAt(Q) + 20.0 * Sc; return Q; };
	if (Legs.Num() != 4) { Legs.SetNum(4); for (int32 i = 0; i < 4; ++i) { Legs[i].Foot = Rest(i); } }
	for (int32 i = 0; i < 4; ++i)
	{
		FLeg& L = Legs[i];
		const int32 A = (i == 0 || i == 3) ? 1 : 0, B = 3 - A;      // l'altra coppia
		const FVector R = Rest(i);
		if (Fold > 0.f) { L.Foot = Body + BR.RotateVector(FVector(Hips[i].X * 2.0, Hips[i].Y * 2.4, -210.0) * Sc); L.T = 1.f; if (Sky < 400.f) { L.Foot = FMath::Lerp(R, L.Foot, Sky / 400.f); } }
		else if (L.T < 1.f)
		{
			L.T = FMath::Min(1.f, L.T + Dt / 0.46f);
			L.To = R + Vel * 0.18;
			L.Foot = FMath::Lerp(L.From, L.To, Sm(0.f, 1.f, L.T)) + FVector(0.0, 0.0, 85.0 * Sc * FMath::Sin(PI * L.T));
			if (L.T >= 1.f) { Dip = FMath::Max(Dip, 0.22f); if (FX) { FX->Smoke(L.Foot, 1, 90.f, FLinearColor(0.20f, 0.18f, 0.16f), 1.6f, 20.f); } if (Sfx) { Sfx->Play(TEXT("metal_hit"), L.Foot, 0.55f, 0.5f + 0.1f * Hash(i, k), 5200.f); } }
		}
		else if (FVector::Dist2D(L.Foot, R + Vel * 0.18) > 62.0 * Sc && Legs[A].T >= 1.f && Legs[B].T >= 1.f) { L.T = 0.f; L.From = L.Foot; }
		if (Gone & (1 << i)) { continue; }
		const FVector H = Body + BR.RotateVector(Hips[i] * Sc), D = L.Foot - H;
		const double V = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), X = D.Size2D(), Z = D.Z, F1 = Femur * Sc, F2 = Shin * Sc, Ln = FMath::Clamp(FMath::Sqrt(X * X + Z * Z), F2 - F1 + 2.0, F1 + F2 - 1.0);
		const double Gm = FMath::Atan2(Z, X) + FMath::Acos(FMath::Clamp((F1 * F1 + Ln * Ln - F2 * F2) / (2.0 * F1 * Ln), -1.0, 1.0)), Kx = FMath::Cos(Gm) * F1, Kz = FMath::Sin(Gm) * F1, Tb = FMath::Atan2(Z - Kz, X - Kx);
		const FVector Knee = H + FRotator(0.0, V, 0.0).RotateVector(FVector(Kx, 0.0, Kz));
		P[1 + i]->SetWorldLocationAndRotation(H, FRotator(FMath::RadiansToDegrees(Gm), V, 0.0));
		P[5 + i]->SetWorldLocationAndRotation(Knee, FRotator(FMath::RadiansToDegrees(Tb), V, 0.0));
		P[9 + i]->SetWorldLocationAndRotation(L.Foot, FRotator(0.0, V, 0.0));
		Balls.Add({ (H + Knee) * 0.5, 62.f * Sc, i });
		Balls.Add({ FMath::Lerp(Knee, L.Foot, 0.35), 52.f * Sc, i });
		Balls.Add({ FMath::Lerp(Knee, L.Foot, 0.8), 44.f * Sc, i });
	}
	// --- il lavoro: aggancia il pezzo che aspetta fuori, gira, lo cala sul muro, i robot saldano ---
	if (k != Beat && U > 0.40f)
	{
		Beat = k;
		bClang = false;
		Aim = Target(C - OutDir * RingOut + FVector(0.0, 0.0, Tall * 0.45), k);
	}
	const FVector Pin = Body + BR.RotateVector(FVector(20.0, 0.0, 95.0) * Sc);
	const double Reach0 = 130.0 * Sc, Boom = 398.0 * Sc, MaxR = Reach0 + Boom * 0.99;
	// dove aspetta il pezzo: piu' avanti sulla pista (li' lo spazio e' misurato), alla distanza del braccio; se la pista finisce, dietro; se e' corta, in fuori
	auto PileAt = [&](int32 n)
	{
		const double Sq = Wander((n + 1) * Stride), Way = Wander((n + 1) * Stride + 5.0) >= Sq ? 1.0 : -1.0, Gap = 515.0 * Sc;
		const FVector Cq = Ring(Sq, RingOut);
		FVector Q = Cq + (Cq - Ring(Sq, 1.0)).GetSafeNormal2D() * 500.0 * Sc;
		for (double Dir : { Way, -Way }) { const double To = Sq + Dir * Gap; if (bRound || (To >= Arc0 && To <= Arc0 + ArcLen)) { Q = Ring(To, RingOut); break; } }
		Q.Z = GroundAt(Q) + 152.0 * Sc;
		return FTransform((Q - Cq).GetSafeNormal2D().Rotation(), Q);
	};
	const FTransform Pile = PileAt(k);
	const FVector ToPile = Pile.GetLocation() - Pin;
	FVector Wall = Aim;
	{ FVector D = Aim - Pin; const double R = D.Size2D(); D.Z = 0.0; D = D.GetSafeNormal(); Wall = Pin + D * FMath::Clamp(R - 40.0, 330.0 * Sc, MaxR); Wall.Z = FMath::Clamp(Aim.Z + 90.0 * Sc, G + 170.0 * Sc, Pin.Z + 560.0 * Sc); }
	auto LuffFor = [&](double R) { return FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((R - Reach0) / Boom, 0.2, 0.995))), 6.f, 62.f); };
	const double YPile = ToPile.Rotation().Yaw, YWall = (Wall - Pin).Rotation().Yaw;
	const double DPile = FMath::FindDeltaAngleDegrees(Turn90, YPile), DWall = DPile + FMath::FindDeltaAngleDegrees(YPile, YWall);
	const float A1 = Sm(0.f, 0.14f, W), A2 = Sm(0.32f, 0.58f, W), A3 = Sm(0.86f, 1.f, W);
	const double WantTurn = U < 0.42f ? 0.0 : DPile * A1 + (DWall - DPile) * A2 - DWall * A3;
	Turn = (float)WantTurn;
	const float LP = LuffFor(ToPile.Size2D()), LW = LuffFor(FVector::Dist2D(Wall, Pin));
	Luff = FMath::FInterpTo(Luff, U < 0.42f ? 24.f : FMath::Lerp(FMath::Lerp(FMath::Lerp(24.f, LP, A1), LW, A2), 24.f, A3), Dt, 6.f);
	const FRotator TR(0.f, Turn90 + Turn, 0.f), RB(Luff, Turn90 + Turn, 0.f);
	const FVector Root = Pin + TR.RotateVector(FVector(130.0, 0.0, 440.0) * Sc), Tip = Root + RB.RotateVector(FVector(398.0, 0.0, 0.0) * Sc);
	P[13]->SetWorldLocationAndRotation(Pin, TR);
	P[14]->SetWorldLocationAndRotation(Root, RB);
	Balls.Add({ Pin + FVector(0.0, 0.0, 190.0 * Sc), 95.f * Sc, 15 });
	// quanto cavo: su mentre gira e cammina, giu' alla catasta, poi giu' al muro
	const double High = Tip.Z - 150.0 * Sc, LowPile = Pile.GetLocation().Z + 166.0 * Sc, LowWall = Wall.Z + 166.0 * Sc;
	const float D1 = Sm(0.08f, 0.17f, W) * (1.f - Sm(0.22f, 0.33f, W)), D2 = Sm(0.58f, 0.76f, W) * (1.f - Sm(0.84f, 0.94f, W));
	const double HookZ = FMath::Min(High, FMath::Lerp(FMath::Lerp(High, LowPile, (double)D1), LowWall, (double)D2));
	// il gancio dondola: segue la punta con ritardo
	const FVector Goal(Tip.X, Tip.Y, HookZ);
	if (Hook.IsZero() || FVector::Dist(Hook, Goal) > 900.0 * Sc) { Hook = Goal; HookV = FVector::ZeroVector; }
	for (int32 i = 0, N = FMath::Clamp(FMath::CeilToInt(Dt / 0.012f), 1, 8); i < N; ++i) { const double h = Dt / N; HookV += ((Goal - Hook) * 26.0 - HookV * 4.2) * h; Hook += HookV * h; }
	Hook.Z = Goal.Z;
	const FRotator HR(FMath::Clamp((Hook.X - Tip.X) * 0.02, -9.0, 9.0), Turn90 + Turn, FMath::Clamp((Hook.Y - Tip.Y) * 0.02, -9.0, 9.0));
	P[15]->SetWorldLocationAndRotation(Hook, HR);
	const FVector Rope = Hook - Tip;
	P[18]->SetWorldLocationAndRotation(Hook, FRotationMatrix::MakeFromZX(-Rope, RB.Vector()).Rotator());
	P[18]->SetWorldScale3D(FVector(Sc, Sc, FMath::Max(0.05, Rope.Size() / 100.0)));
	const bool bHeld = W > 0.19f && W < 0.80f;
	const FVector Load = Hook - FVector(0.0, 0.0, 166.0 * Sc);
	const bool bShown = bHeld || (W >= 0.80f && W < 0.97f);
	P[16]->SetVisibility(bShown && Sky < 1.f);
	P[19]->SetVisibility(bHeld && Sky < 1.f);
	if (bHeld) { P[16]->SetWorldLocationAndRotation(Load, HR); P[19]->SetWorldLocationAndRotation(Hook, HR); }
	// quello che aspetta cade dal cielo durante il passo, e si pianta
	const float DropT = FMath::Clamp((U - 0.05f) / 0.16f, 0.f, 1.f);
	P[17]->SetVisibility(W <= 0.19f && Work > 0.f && !bLeaving);
	P[17]->SetWorldLocationAndRotation(Pile.GetLocation() + FVector(0.0, 0.0, 7000.0 * FMath::Square(1.f - DropT)), Pile.Rotator());
	static const float ThudU = 0.21f;
	if (FX && U >= ThudU && U - Dt / CycleR < ThudU && Work > 0.f) { const FVector Q = Pile.GetLocation() - FVector(0.0, 0.0, 145.0 * Sc); FX->Smoke(Q, 4, 170.f, FLinearColor(0.22f, 0.19f, 0.16f), 2.4f, 50.f); FX->Debris(Q, FLinearColor(0.2f, 0.18f, 0.16f), 10, FVector::ZeroVector, 520.f, 9.f); if (Sfx) { Sfx->Play(TEXT("impact_metal"), Q, 0.9f, 0.6f, 8000.f); } }
	if (W >= 0.80f && !bClang)
	{
		bClang = true;
		Dip = FMath::Max(Dip, 0.3f);
		if (FX) { FX->Sparks(Load - FVector(0.0, 0.0, 75.0 * Sc), -OutDir, 24, Hues[0], 1000.f); }
		if (Sfx) { Sfx->Play(TEXT("impact_metal"), Load, 1.f, 0.8f, 8000.f); }
	}
	// la saldatura sui bordi del pezzo appena posato (e qua e la' mentre si cammina)
	const float Arc = W >= 0.80f ? 1.f : 0.f;
	Lamps[1]->SetWorldLocation(P[16]->GetComponentLocation() + OutDir * 90.0 - FVector(0.0, 0.0, 75.0 * Sc));
	Lamps[1]->SetIntensity(Arc * FMath::FRandRange(4.f, 42.f));
	if (FX && NoiseT <= 0.f && Sky < 1.f)
	{
		NoiseT = Arc > 0.f ? 0.06f : FMath::FRandRange(0.25f, 0.7f);
		const FTransform X = P[16]->GetComponentTransform();
		const FVector Q = Arc > 0.f ? X.TransformPosition(FVector(14.0, (FMath::RandBool() ? 1 : -1) * 108.0, -FMath::FRandRange(0.f, 150.f))) : Target(C - OutDir * RingOut + FVector(0.0, 0.0, 200.0), FMath::Rand()) + OutDir * 40.0;
		FX->Sparks(Q, OutDir, 7, FLinearColor(1.f, 0.72f, 0.38f), 620.f);
		if (Arc <= 0.f) { FX->Flash(Q, FLinearColor(0.6f, 0.8f, 1.f), 7.f, 420.f, 0.08f); }
		if (Sfx && Arc > 0.f && FMath::FRand() < 0.25f) { Sfx->Play(TEXT("metal_hit"), Q, 0.4f, FMath::FRandRange(1.3f, 1.7f), 3500.f); }
	}
	if (FX && bLeaving && Sky > 5.f && FMath::FRand() < Dt * 40.f) { FX->Smoke(Body - FVector(0.0, 0.0, 60.0), 1, 200.f, FLinearColor(0.12f, 0.11f, 0.11f), 2.5f, -120.f); FX->Flash(Body - FVector(0.0, 0.0, 120.0), Hues[0], 18.f, 900.f, 0.1f); }
	Lamps[0]->SetWorldLocation(Pin + TR.RotateVector(FVector(160.0, 0.0, 420.0) * Sc));
	Lamps[0]->SetIntensity(10.f + 4.f * FMath::Sin(T * 3.f));
	Lamps[2]->SetWorldLocation(FMath::Lerp(Root, Tip, 0.55) - FVector(0.0, 0.0, 90.0 * Sc));
	Lamps[2]->SetIntensity(150.f * (FMath::Frac(T * 0.37f) < 0.03f ? 0.55f : 1.f));
}

// ----------------------------------------------------------------------
// FEDELI: il coro. Cinque pezzi per cantore: corpo, testa, braccio (y+), braccio (specchiato), le schegge della veste
// ----------------------------------------------------------------------
void AEyeBuildSite::SetupChoir()
{
	Sc = 1.65f;
	Survey(660.0, 250.0, 760.0);
	for (int32 i = 0; i < Singers; ++i) { for (const TCHAR* N : { TEXT("COR_Corpo"), TEXT("COR_Testa"), TEXT("COR_Braccio"), TEXT("COR_Braccio"), TEXT("COR_Schegge") }) { Piece(N, Sc); } }
	Swarm(TEXT("COR_Onda"), 3);
	Swarm(TEXT("COR_Coccio"), Stones);
	Many[0]->SetCastShadow(false);
	for (int32 i = 0; i < 3; ++i) { Lamp(Hues[1], 2300.f); }
}

void AEyeBuildSite::TickChoir(float Dt)
{
	if (P.Num() < Singers * 5 || Many.Num() < 2) { return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const float In = Sm(0.f, 4.5f, T), Out = Sm(0.f, 1.f, Away), Voice0 = In * (1.f - Out);
	const float Bar = T / CycleO;
	const int32 k = FMath::FloorToInt(Bar);
	int32 Alive = 0, Lit = 0;
	for (int32 i = 0; i < Singers; ++i)
	{
		if (Gone & (1 << i)) { continue; }
		++Alive;
		// ognuno al suo posto nel giro, che gira piano; entrano uno dopo l'altro (a canone)
		const bool bOwn = !bRound && Spots.IsValidIndex(i), bHigh = bOwn && Spots[i].Y < 0.0;
		const double O = bOwn && !bHigh ? Spots[i].Y : RingOut;
		const double S = bOwn ? Spots[i].X + (bHigh ? 0.0 : 45.0 * FMath::Sin(T * 0.25f + i)) : i * RingLen(RingOut) / Singers + T * 45.0;
		const float X = FMath::Frac(Bar - i * 0.055f), Vo = Sm(0.f, 0.22f, X) * (1.f - Sm(0.62f, 0.96f, X)) * Voice0, Vib = FMath::Sin(T * 33.f + i) * Vo;
		FVector Q = bHigh ? Ring(S, -150.0) : Ring(S, O);
		Q.Z = (bHigh ? (float)(Feet.Z + Tall + 250.0) : FMath::Max(GroundAt(Q), (float)Feet.Z - 60.f)) + 160.f + 34.f * FMath::Sin(T * 0.9f + i * 1.7f) + 70.f * Vo + (1.f - In) * (3200.f + 260.f * i) + Out * (5200.f + 300.f * i);
		const float Face = (float)(Feet - Q).Rotation().Yaw + 5.f * FMath::Sin(T * 0.6f + i * 2.f);
		const FRotator R(-5.f + 11.f * Vo + 2.f * FMath::Sin(T * 0.8f + i), Face, 3.f * FMath::Sin(T * 0.7f + i * 1.3f) + Hurt * 4.f * FMath::Sin(T * 37.f));
		const FTransform B(R, Q, FVector(Sc));
		P[i * 5]->SetWorldLocationAndRotation(Q, R);
		// la testa si rovescia indietro quando la voce sale, e si volta piano
		P[i * 5 + 1]->SetWorldLocationAndRotation(B.TransformPosition(NeckO), (B.GetRotation() * FRotator(13.f * Vo + 0.5f * Vib, 9.f * FMath::Sin(T * 0.5f + i * 2.4f) * (1.f - Vo), 4.f * FMath::Sin(T * 0.9f + i)).Quaternion()).Rotator());
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sg = s ? -1.f : 1.f;      // y specchiata per l'altro braccio
			const FVector At = B.TransformPosition(ShoulderO * FVector(1.f, Sg, 1.f));
			const FRotator Arm(6.f + 12.f * Vo + 5.f * FMath::Sin(T * 1.1f + i + s), Sg * (-3.f + 11.f * Vo), Sg * (9.f - 25.f * Vo + 5.f * FMath::Sin(T * 0.95f + i * 1.9f + s * 0.8f)));      // (rollio negativo: il braccio y+ si alza) con la voce si aprono e salgono
			P[i * 5 + 2 + s]->SetWorldLocationAndRotation(At, (B.GetRotation() * Arm.Quaternion()).Rotator());
			P[i * 5 + 2 + s]->SetWorldScale3D(FVector(Sc, Sc * Sg, Sc));
		}
		P[i * 5 + 4]->SetWorldLocationAndRotation(B.TransformPosition(FVector(0.0, 0.0, -6.0 - 8.0 * Vo)), (B.GetRotation() * FRotator(0.f, T * (28.f + 5.f * i) + 40.f * Vo, 0.f).Quaternion()).Rotator());
		P[i * 5 + 4]->SetWorldScale3D(FVector(Sc * (1.f + 0.16f * Vo), Sc * (1.f + 0.16f * Vo), Sc * (1.f - 0.10f * Vo)));
		Balls.Add({ B.TransformPosition(FVector(0.0, 0.0, 70.0)), 58.f * Sc, i });
		Balls.Add({ B.TransformPosition(FVector(0.0, 0.0, 165.0)), 62.f * Sc, i });
		Balls.Add({ B.TransformPosition(FVector(0.0, 0.0, 262.0)), 44.f * Sc, i });
		if (i % 3 == 0 && Lit < 3) { Lamps[Lit]->SetWorldLocation(B.TransformPosition(FVector(115.0, 0.0, 300.0))); Lamps[Lit]->SetIntensity((22.f + 85.f * Vo) * Voice0); ++Lit; }
	}
	for (; Lit < 3; ++Lit) { Lamps[Lit]->SetIntensity(0.f); }
	const float Might = Alive / (float)Singers * Voice0;
	if (k != Beat)
	{
		Beat = k;
		Shot.Reset();
		static const float Chord[4] = { 0.75f, 0.9f, 1.f, 0.67f };
		if (Sfx && Might > 0.2f) { Sfx->Play(TEXT("celestial"), Feet + FVector(0.0, 0.0, 400.0), 0.55f * Might, Chord[k & 3], 12000.f); }
	}
	// il cerchio del canto: nasce a terra largo quanto l'edificio, sale lungo i muri, si stringe in cima
	for (int32 i = 0; i < 3; ++i)
	{
		const float X = FMath::Frac(Bar + i / 3.f), Rise = Sm(0.f, 1.f, X), Shut = Sm(0.72f, 1.f, X);
		const double R = (Half * 1.4142 + 90.0) * (1.0 - 0.55 * Shut), Thick = 12.0 * FMath::Sin(PI * FMath::Clamp(X, 0.02f, 0.99f)) * Might;
		const FTransform X2(FRotator(3.f * FMath::Sin(T + i), T * (i % 2 ? 12.f : -9.f), 3.f * FMath::Cos(T * 0.8f + i)), FVector(0.0, 0.0, 30.0 + (Tall + 160.0) * Rise), FVector(R / 100.0, R / 100.0, FMath::Max(0.01, Thick)));
		Many[0]->UpdateInstanceTransform(i, X2, false, i == 2, true);
	}
	// le macerie si staccano da terra, salgono a spirale e si incastrano dove manca il muro
	const int32 Show = FMath::RoundToInt(Stones * Might);
	for (int32 i = 0; i < Stones; ++i)
	{
		const float Ph = Bar * 0.8f + Hash(i, 1), X = FMath::Frac(Ph);
		const int32 n = FMath::FloorToInt(Ph);
		const double A = 2.0 * PI * Hash(i, n * 3 + 1), R0 = Half * 1.05 + 260.0 * Hash(i, n * 3 + 2);
		FVector D(FMath::Cos(A), FMath::Sin(A), 0.0);
		const FVector From = Yaw.RotateVector(D * R0 * 1.18) + FVector(0.0, 0.0, 12.0), To = (Todo.Num() ? Todo[FMath::Min(Todo.Num() - 1, (int32)(Hash(i, n * 3 + 3) * Todo.Num()))] : Feet) - Feet;
		const float Rise = Sm(0.f, 0.55f, X), Close = Sm(0.42f, 0.94f, X);
		// prima su, fuori dai muri; poi dentro
		FVector Q = FMath::Lerp(From, FVector(To.X, To.Y, 0.0), (double)Close);
		Q.Z = FMath::Lerp(From.Z, To.Z + 130.0 * (1.0 - Close), (double)Rise);
		const FVector Sp = FVector(-D.Y, D.X, 0.0) * 120.0 * FMath::Sin(X * 7.f + i) * (1.f - Close);
		const float Spin = (1.f - Close) * 360.f, Size = (0.9f + 1.7f * Hash(i, 9) * Hash(i, 9)) * Sm(0.f, 0.08f, X) * (1.f - Sm(0.95f, 1.f, X)) * (i < Show ? 1.f : 0.f);
		Many[1]->UpdateInstanceTransform(i, FTransform(FRotator(Spin * Hash(i, 4), Yaw.Yaw + Spin * Hash(i, 5), Spin * Hash(i, 6)), Q + Sp, FVector(FMath::Max(0.001f, Size))), false, i == Stones - 1, true);
		if (FX && i < Show && i % 4 == 0 && X >= 0.94f && X - Dt / CycleO * 0.8f < 0.94f) { FX->Sparks(Feet + Q, (Feet + Q - Feet).GetSafeNormal2D(), 7, Hues[1], 320.f); FX->Flash(Feet + Q, Hues[1], 5.f, 380.f, 0.22f); }
	}
}

// ----------------------------------------------------------------------
// FNORD: la larva. 0 testa, 1..6 anelli, 7 la sacca
// ----------------------------------------------------------------------
void AEyeBuildSite::SetupLarva()
{
	Sc = 1.3f;
	Survey(560.0, 260.0, 420.0);
	Piece(TEXT("LAR_Testa"), Sc);
	for (int32 i = 0; i < Rings; ++i) { Piece(TEXT("LAR_Anello"), Sc); }
	Piece(TEXT("LAR_Coda"), Sc);
	Swarm(TEXT("LAR_Goccia"), Spits);
	Lamp(Hues[2], 1300.f);
}

void AEyeBuildSite::TickLarva(float Dt)
{
	if (P.Num() < Rings + 2 || Many.Num() < 1 || (Gone & 1)) { if (Lamps.Num()) { Lamps[0]->SetIntensity(0.f); } if (Many.Num()) { Many[0]->SetVisibility(false); } return; }
	Many[0]->SetVisibility(true);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const float Work = FMath::Max(0.f, T - 2.2f), Bar = Work / CycleV;
	const int32 k = FMath::FloorToInt(Bar);
	const float U = Bar - k;
	const double Step = 540.0, Dist = (k + Sm(0.f, 0.56f, U)) * Step + 1400.0;
	const float Move = U < 0.56f ? FMath::Sin(PI * U / 0.56f) : 0.f;
	// la strada: un giro intero, oppure una pista (avanti da una parte, indietro da quella piu' in fuori) se attorno non c'e' spazio
	const double Wide = 300.0, L1 = ArcLen, Bend = PI * Wide * 0.5, Lap = bRound ? RingLen(RingOut) : 2.0 * L1 + 2.0 * Bend;
	auto Road = [&](double S) -> FVector
	{
		if (bRound) { return Ring(Arc0 + S, RingOut); }
		S = Wrap(S, Lap);
		if (S < L1) { return Ring(Arc0 + S, RingOut); }
		if (S < L1 + Bend) { const double A = (S - L1) / (Wide * 0.5); FVector Al; const FVector E = Ring(Arc0 + L1, RingOut + Wide * 0.5, &Al), O = (E - Ring(Arc0 + L1, 1.0)).GetSafeNormal2D(); return E - O * FMath::Cos(A) * Wide * 0.5 + Al * FMath::Sin(A) * Wide * 0.5; }
		if (S < 2.0 * L1 + Bend) { const double F = (S - L1 - Bend) / L1; const double Sn = Arc0 + L1 * (1.0 - F); FVector Al; const FVector E = Ring(Sn, RingOut, &Al); return E + (E - Ring(Sn, 1.0)).GetSafeNormal2D() * Wide; }
		const double A = (S - 2.0 * L1 - Bend) / (Wide * 0.5); FVector Al; const FVector E = Ring(Arc0, RingOut + Wide * 0.5, &Al), O = (E - Ring(Arc0, 1.0)).GetSafeNormal2D();
		return E + O * FMath::Cos(A) * Wide * 0.5 - Al * FMath::Sin(A) * Wide * 0.5;
	};
	if (k != Beat && U > 0.5f)
	{
		Beat = k;
		Shot.Reset();
		const FVector H = Road(Dist);
		for (int32 i = 0; i < Spits; ++i) { Shot.Add(Target(FMath::Lerp(H, Feet, 0.55) + FVector(0.0, 0.0, Tall * 0.3), k * 31 + i)); }
	}
	Rear = Sm(0.54f, 0.66f, U) * (1.f - Sm(0.92f, 1.f, U));
	const float Under = 330.f * Sc;      // esce da sotto terra e ci torna
	auto Deep = [&](int32 i) { return Under * (1.f - Sm(0.3f + i * 0.22f, 1.1f + i * 0.22f, T)) + Under * Sm(0.05f + i * 0.07f, 0.35f + i * 0.07f, Away); };
	// --- gli anelli: un'onda che va dalla coda alla testa, si accorciano e si allungano ---
	const double Gap = 104.0 * Sc, Neck = 62.0 * Sc;
	auto Wave = [&](int32 i) { return FMath::Sin(Work * 5.2f + i * 1.05f); };
	const FVector HeadAt = Road(Dist), Aim0 = Shot.Num() ? Shot[Shot.Num() / 2] : Feet;
	auto Spine = [&](int32 i, double Extra) -> FVector      // 0 la nuca, 1..6 gli anelli, 7 l'attacco della sacca
	{
		const double Back = i == 0 ? 0.0 : Neck + (i - 1) * Gap - (i == Rings + 1 ? Gap * 0.46 : 0.0);
		FVector Q = Road(Dist - Back + Extra + Move * 9.0 * Sc * Wave(i));
		const FVector ToHouse = (Feet - Q).GetSafeNormal2D();
		static const float Lift[8] = { 175.f, 92.f, 28.f, 4.f, 0.f, 0.f, 0.f, 0.f }, Bow[8] = { 96.f, 40.f, 8.f, 0.f, 0.f, 0.f, 0.f, 0.f };
		Q += ToHouse * Bow[i] * Sc * Rear;
		Q.Z = GroundAt(Q) + (91.f + 9.f * FMath::Max(0.f, Wave(i)) * Move + 1.2f * (1.f + FMath::Sin(T * 1.6f + i)) + Lift[i] * Rear) * Sc - Deep(i);
		return Q;
	};
	TStaticArray<FVector, Rings + 2> At;
	for (int32 i = 0; i < Rings + 2; ++i) { At[i] = Spine(i, 0.0); }
	for (int32 i = 1; i < Rings + 2; ++i)
	{
		if (Gone & (1 << i)) { continue; }
		const FVector Fwd = i == Rings + 1 ? At[i] - Spine(i, -90.0 * Sc) + (At[i - 1] - At[i]) * 0.35 : At[i - 1] - At[i + 1];
		const float Sq = 1.f + 0.07f * Wave(i) * FMath::Max(Move, 0.25f), Puff = 1.f + 0.035f * FMath::Sin(T * 2.2f - i * 0.8f) + 0.05f * Rear * FMath::Sin(Work * 14.f - i * 1.2f), Taper = i <= Rings ? 0.92f + 0.12f * FMath::Sin(i / (float)Rings * PI) : 1.03f;
		P[i]->SetWorldLocationAndRotation(At[i], FRotator(Fwd.Rotation().Pitch, Fwd.Rotation().Yaw, 4.f * FMath::Sin(T * 1.9f + i * 0.9f) + Hurt * 6.f * FMath::Sin(T * 31.f + i)));
		P[i]->SetWorldScale3D(FVector(Sc * Sq, Sc * Taper * Puff / FMath::Sqrt(Sq), Sc * Taper * Puff / FMath::Sqrt(Sq)));
		Balls.Add({ i == Rings + 1 ? At[i] - Fwd.GetSafeNormal() * 110.0 * Sc : At[i], (i == Rings + 1 ? 104.f : 86.f) * Sc, i });
	}
	// --- la testa: fiuta attorno mentre cammina, poi si alza e punta dove deve sputare ---
	const FVector Fw = At[0] - At[1], Look = Aim0 - At[0];
	const double Yw = Fw.Rotation().Yaw, Pull = FMath::Clamp(FMath::FindDeltaAngleDegrees(Yw, Look.Rotation().Yaw), -75.0, 75.0);
	const float Kick = Rear * FMath::Max(0.f, FMath::Sin((U - 0.66f) * CycleV * 2.f * PI * 4.5f));
	const FRotator HR(FMath::Lerp((float)Fw.Rotation().Pitch * 0.4f - 8.f + 7.f * FMath::Sin(T * 2.7f), 30.f + 5.f * Kick, Rear), Yw + Pull * Rear + (1.f - Rear) * 15.f * FMath::Sin(T * 1.35f), 5.f * FMath::Sin(T * 1.1f));
	P[0]->SetWorldLocationAndRotation(At[0], HR);
	P[0]->SetWorldScale3D(FVector(Sc * (1.f - 0.05f * Kick), Sc * (1.f + 0.03f * Kick), Sc * (1.f + 0.03f * Kick)));
	Balls.Add({ At[0] + HR.RotateVector(FVector(55.0, 0.0, 5.0) * Sc), 82.f * Sc, 0 });
	Mouth = At[0] + HR.RotateVector(FVector(172.0, 0.0, -6.0) * Sc);
	// --- gli sputi: otto, uno dietro l'altro, volano ad arco e si spiaccicano dove cresce il muro ---
	for (int32 i = 0; i < Spits; ++i)
	{
		const float X = (U - (0.67f + i * 0.026f)) * CycleV / 1.05f;
		const bool bFly = X >= 0.f && X < 1.f && Shot.IsValidIndex(i) && Work > 0.f && !bLeaving;
		FTransform Xf(FQuat::Identity, FVector::ZeroVector, FVector(0.001f));
		if (bFly)
		{
			const FVector D = Shot[i] - Mouth;
			const double Up = 240.0 + D.Size() * 0.16;
			const FVector Q = Mouth + D * X + FVector(0.0, 0.0, Up * 4.0 * X * (1.f - X)), V = D + FVector(0.0, 0.0, Up * 4.0 * (1.0 - 2.0 * X));
			Xf = FTransform(V.Rotation(), Q - Feet, FVector(1.5f * Sc * (1.f + 0.25f * X), 1.25f * Sc, 1.25f * Sc));
			if (FX && X - Dt * 1.0f / 1.05f < 0.f) { FX->Sparks(Mouth, D.GetSafeNormal(), 6, Hues[2], 700.f); if (Sfx) { Sfx->Play(TEXT("splash"), Mouth, 0.55f, 1.35f + 0.1f * Hash(i, k), 5000.f); } }
			if (FX && X + Dt / 1.05f >= 1.f) { FX->Sparks(Shot[i], FVector::UpVector, 10, Hues[2], 480.f); FX->Debris(Shot[i], FLinearColor(0.20f, 0.19f, 0.04f), 5, FVector::ZeroVector, 260.f, 9.f); FX->Flash(Shot[i], Hues[2], 5.f, 460.f, 0.3f); if (Sfx && i % 3 == 0) { Sfx->Play(TEXT("splash"), Shot[i], 0.8f, 0.8f, 6000.f); } }
		}
		Many[0]->UpdateInstanceTransform(i, Xf, false, i == Spits - 1, true);
	}
	if (NoiseT <= 0.f)
	{
		NoiseT = FMath::FRandRange(2.5f, 5.f);
		if (Sfx) { Sfx->Play(TEXT("spider_chitter"), At[0], 0.7f, 0.5f, 6500.f); }
	}
	if (FX && (T < 3.2f || (bLeaving && Away < 0.8f)) && FMath::FRand() < Dt * 26.f) { FVector Q = At[FMath::RandRange(0, Rings)]; Q.Z = GroundAt(Q) + 10.0; FX->Debris(Q, FLinearColor(0.12f, 0.09f, 0.06f), 7, FVector::ZeroVector, 520.f, 13.f); FX->Smoke(Q, 1, 170.f, FLinearColor(0.16f, 0.13f, 0.10f), 2.4f, 40.f); }
	const int32 Last = (Gone & (1 << (Rings + 1))) ? 1 : Rings + 1;
	Lamps[0]->SetWorldLocation(At[Last] + FVector(0.0, 0.0, 190.0 * Sc));
	Lamps[0]->SetIntensity((9.f + 4.f * FMath::Sin(T * 2.2f)) * (1.f - Sm(0.f, 0.5f, Away)) * Sm(1.f, 3.f, T));
}
