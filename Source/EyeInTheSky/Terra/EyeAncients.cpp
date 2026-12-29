// EYE IN THE SKY - (Claude di Manu) GLI ANGELI ANTICHI: vedi EyeAncients.h.
#include "Terra/EyeAncients.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	/** Le rovine trovate su un pianeta, e a che punto e' la ricerca. */
	struct FHunt
	{
		int32 Found = 0;
		FVector At[EyeAncients::PerPlanet];
		int32 Ring = 0, Step = 0;
	};
	struct FHunts
	{
		TWeakObjectPtr<UWorld> World;
		TMap<int32, FHunt> Of;
		TMap<int32, TWeakObjectPtr<AEyeTerraEnemy>> Live;   // chi ospita: gli angeli in piedi
		float SecT = 0.f;
		// questo computer: i premi gia' presi
		TMap<int32, float> Paid;
		bool bPaidInit = false;
	};
	FHunts& Hunts(const UObject* Ctx)
	{
		static FHunts D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FHunts(); D.World = Ctx->GetWorld(); }
		return D;
	}
	constexpr int32 MaxRing = 10;
	constexpr double Apart = 70000.0;

	const FEyeNetAncient* Down(const UObject* Ctx, int32 Id)
	{
		const AEyeNetState* N = AEyeNetState::Get(Ctx);
		return N ? N->Conquest.Ancients.FindByPredicate([Id](const FEyeNetAncient& A) { return A.Id == Id; }) : nullptr;
	}
}

const TCHAR* EyeAncients::Name(int32 N) { static const TCHAR* Names[PerPlanet] = { TEXT("SERAFINO ANTICO"), TEXT("RUOTA ANTICA"), TEXT("CAMPANA ANTICA") }; return Names[FMath::Clamp(N, 0, PerPlanet - 1)]; }

/** La cella giusta della spirale, una per volta: ogni angelo cerca attorno a una citta' diversa del pianeta (uguale su tutti i computer). */
void EyeAncients::Search(const UObject* Ctx, int32 Planet)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!L || !W || !L->PlanetCities.IsValidIndex(Planet) || L->PlanetCities[Planet].Num() == 0) { return; }
	FHunt& H = Hunts(Ctx).Of.FindOrAdd(Planet);
	if (H.Found >= PerPlanet) { return; }
	const FGenerator& Gen = W->GetGen();
	const TArray<int32>& Cs = L->PlanetCities[Planet];
	const FCityInfo& CI = L->Cities[Cs[(H.Found * Cs.Num() / PerPlanet) % Cs.Num()]];
	const double Cell = FGenerator::MegaCell * (double)VoxelSize;
	auto Take = [&](const FVector& At, const TCHAR* What)
	{
		H.At[H.Found++] = At;
		H.Ring = H.Step = 0;
		UE_LOG(LogTemp, Display, TEXT("EyeAntichi: %s su %s, %s a %.0f m da %s"), Name(H.Found - 1), *EyeTerra::Planet(Planet).Name, What, FVector::Dist2D(At, CI.Center()) / 100.0, *CI.Name);
	};
	auto Good = [&](const FVector& At)
	{
		if (PlanetAtWorld(At.X) != Planet) { return false; }
		for (int32 c : Cs) { if (FVector::Dist2D(L->Cities[c].Center(), At) < L->Cities[c].Radius() + 9000.0) { return false; } }
		for (int32 k = 0; k < H.Found; ++k) { if (FVector::Dist2D(H.At[k], At) < Apart) { return false; } }
		return true;
	};
	if (H.Ring > MaxRing)
	{
		// nessuna rovina immensa qui attorno: sta lo stesso fuori dalla citta', da una parte sua
		const float A = H.Found * 2.1f + Planet;
		FVector At = CI.Center() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (CI.Radius() + 60000.0 + H.Found * Apart);
		At.Z = Gen.SampleNow(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * (double)VoxelSize;
		Take(At, TEXT("senza rovina"));
		return;
	}
	const int32 Side = H.Ring * 2 + 1, Total = H.Ring == 0 ? 1 : H.Ring * 8;
	int32 Dx = 0, Dy = 0;
	if (H.Ring > 0) { const int32 q = H.Step / (Side - 1), r = H.Step % (Side - 1); Dx = q == 0 ? -H.Ring + r : (q == 1 ? H.Ring : (q == 2 ? H.Ring - r : -H.Ring)); Dy = q == 0 ? -H.Ring : (q == 1 ? -H.Ring + r : (q == 2 ? H.Ring : H.Ring - r)); }
	if (++H.Step >= Total) { H.Step = 0; ++H.Ring; }
	const int32 Cx = FMath::FloorToInt(CI.Center().X / Cell) + Dx, Cy = FMath::FloorToInt(CI.Center().Y / Cell) + Dy;
	FGenerator::FRelic Re;
	auto At = [&Re] { return FVector((Re.X + 0.5f) * VoxelSize, (Re.Y + 0.5f) * VoxelSize, Re.Z * VoxelSize); };
	if (Gen.MegaIn(Cx, Cy, Re) && Good(At())) { Take(At(), TEXT("rovina immensa in citta'")); return; }
	// una cella della griglia piccola (quella delle rovine in campagna) per ognuna di quelle grandi
	const int32 Rx = FloorDiv(Cx * FGenerator::MegaCell + FGenerator::MegaCell / 2, FGenerator::RelicCell), Ry = FloorDiv(Cy * FGenerator::MegaCell + FGenerator::MegaCell / 2, FGenerator::RelicCell);
	for (int32 k = 0; k < 4; ++k) { if (Gen.RelicIn(Rx - (k & 1), Ry - (k >> 1), Re) && Re.Kind >= 10 && Good(At())) { Take(At(), TEXT("rovina immensa")); return; } }
}

bool EyeAncients::Spot(const UObject* Ctx, int32 Planet, int32 N, FVector& Out)
{
	const FHunt* H = Hunts(Ctx).Of.Find(Planet);
	if (!H || N < 0 || N >= H->Found) { return false; }
	Out = H->At[N];
	return true;
}

bool EyeAncients::Alive(const UObject* Ctx, int32 Planet, int32 N)
{
	const AEyeNetState* S = AEyeNetState::Get(Ctx);
	const FEyeNetAncient* A = Down(Ctx, Planet * PerPlanet + N);
	return S && (!A || S->Conquest.Clock >= A->Back);
}

int32 EyeAncients::PerksOf(const UObject* Ctx, int32 Side)
{
	const AEyeNetState* S = AEyeNetState::Get(Ctx);
	int32 Bits = 0;
	if (!S) { return 0; }
	static const EBonus Gift[PerPlanet] = { EBonus::Hospital, EBonus::Radar, EBonus::Factory };
	for (const FEyeNetAncient& A : S->Conquest.Ancients) { if (A.By == Side && S->Conquest.Clock < A.Back - ReturnTime + PerkTime) { Bits |= 1 << (int32)Gift[A.Id % PerPlanet]; } }
	return Bits;
}

// ----------------------------------------------------------------------
// Chi ospita: nasce quando qualcuno arriva alla rovina, si toglie quando se ne vanno tutti
// ----------------------------------------------------------------------
void AEyeWar::AncientsTick(FEyeNetConquest& S, float Dt)
{
	using namespace EyeAncients;
	FHunts& D = Hunts(this);
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (const AEyeSurvivor* P : All) { if (P) { Search(this, PlanetAtWorld(P->GetActorLocation().X)); } }
	D.SecT -= Dt;
	if (D.SecT > 0.f) { return; }
	D.SecT = 1.f;
	AEyeTerraDirector* Dir = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Dir || !W) { return; }
	for (const TPair<int32, FHunt>& H : D.Of)
	{
		for (int32 n = 0; n < H.Value.Found; ++n)
		{
			const int32 Id = H.Key * PerPlanet + n;
			const FVector& At = H.Value.At[n];
			double Near = 1e30;
			for (const AEyeSurvivor* P : All) { if (P) { Near = FMath::Min(Near, FVector::Dist2D(P->GetActorLocation(), At)); } }
			AEyeTerraEnemy* E = D.Live.FindRef(Id).Get();
			if (E && !E->IsDead())
			{
				if (Near > 90000.0) { E->Destroy(); D.Live.Remove(Id); }
				else if (FVector::Dist2D(E->GetActorLocation(), At) > 45000.0) { E->SetActorLocation(At + FVector(0.f, 0.f, 3000.f)); }   // non lascia la sua rovina
				continue;
			}
			if (Near > 45000.0 || !Alive(this, H.Key, n) || !W->IsGeneratedAt(At)) { continue; }
			static const EEyeEnemyKind Kinds[PerPlanet] = { EEyeEnemyKind::Seraph, EEyeEnemyKind::Wheel, EEyeEnemyKind::Celestial };
			const FVector Up(At.X, At.Y, FMath::Max((double)W->GroundZ(At), At.Z) + 2600.0);
			E = Dir->SpawnEnemy(Kinds[n], Up);
			if (!E) { continue; }
			E->MakeAncient(Tag + Id);
			E->SetHome(Up, 5000.f);
			D.Live.Add(Id, E);
			if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->PlayFar(TEXT("celestial_choir"), Up, 1.f, 0.55f, 90000.f); }
			Announce(FString::Printf(TEXT("%s SI SVEGLIA NELLA SUA ROVINA: CHI LO ABBATTE FA UN REGALO ALLA SUA FAZIONE"), Name(n)), At, 60000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeAntichi: %s sveglio su %s"), Name(n), *Planet(H.Key).Name);
		}
	}
}

/** Abbattuto: il premio e' di tutta la fazione di chi l'ha finito. */
void AEyeWar::AncientDown(int32 Id, const AActor* Killer, const FVector& At)
{
	using namespace EyeAncients;
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!N || EyeNet::IsClient(this) || Id < 0) { return; }
	FEyeNetConquest& S = N->Conquest;
	const AEyeSurvivor* By = Cast<AEyeSurvivor>(Killer);
	if (!By)
	{
		// un soldato, un carro, una torretta: vale per il giocatore piu' vicino
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		double Bd = FMath::Square(60000.0);
		for (const AEyeSurvivor* P : All) { if (P && !P->IsDead() && FVector::DistSquared(P->GetActorLocation(), At) < Bd) { Bd = FVector::DistSquared(P->GetActorLocation(), At); By = P; } }
	}
	const int32 F = By ? FMath::Clamp((int32)By->GetFaction(), 0, 2) : 255;
	FEyeNetAncient* A = S.Ancients.FindByPredicate([Id](const FEyeNetAncient& X) { return X.Id == Id; });
	if (!A) { A = &S.Ancients.AddDefaulted_GetRef(); A->Id = (int16)Id; }
	A->By = (uint8)F;
	A->Back = S.Clock + ReturnTime;
	if (F > 2) { return; }
	if (S.Reserve.IsValidIndex(F)) { S.Reserve[F] = FMath::Min(EyeConquest::Holdings(this, F, true).MaxReserve(), S.Reserve[F] + PrizeMen); }
	if (S.Goods.IsValidIndex(F)) { S.Goods[F] = FMath::Min(999, S.Goods[F] + PrizeGoods); }
	static const TCHAR* Gift[PerPlanet] = { TEXT("OSPEDALE"), TEXT("RADAR"), TEXT("FABBRICA") };
	Announce(FString::Printf(TEXT("I %s ABBATTONO %s: +%d PUNTI COMANDO, +%d UOMINI, +%d RISORSE E %s PER 10 MINUTI"), SideName(F), Name(Id % PerPlanet), FMath::RoundToInt(Points), PrizeMen, PrizeGoods, Gift[Id % PerPlanet]));
	UE_LOG(LogTemp, Display, TEXT("EyeAntichi: %s di %s abbattuto dai %s"), Name(Id % PerPlanet), *Planet(Id / PerPlanet).Name, SideName(F));
}

/** Ogni computer: i punti comando del premio vanno a tutti i giocatori della fazione. */
void AEyeWar::AncientReward(AEyeSurvivor* Me)
{
	using namespace EyeAncients;
	const AEyeNetState* N = AEyeNetState::Get(this);
	if (!N || !Me) { return; }
	FHunts& D = Hunts(this);
	if (EyeNet::IsClient(this)) { Search(this, PlanetAtWorld(Me->GetActorLocation().X)); }   // (chi ospita cerca in AncientsTick)
	for (const FEyeNetAncient& A : N->Conquest.Ancients)
	{
		float& Was = D.Paid.FindOrAdd(A.Id, 0.f);
		if (FMath::IsNearlyEqual(Was, A.Back)) { continue; }
		Was = A.Back;
		if (!D.bPaidInit || A.By != Me->GetFaction() || N->Conquest.Clock > A.Back - ReturnTime + 30.f) { continue; }   // (gia' successo prima di entrare)
		CP = FMath::Min(GetMaxCP(), CP + Points);
		Me->ShowMessage(FString::Printf(TEXT("ANGELO ANTICO ABBATTUTO: +%d PUNTI COMANDO"), FMath::RoundToInt(Points)), 5.f, true);
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play2D(TEXT("bell"), 0.6f, 0.8f); }
	}
	D.bPaidInit = true;
}
