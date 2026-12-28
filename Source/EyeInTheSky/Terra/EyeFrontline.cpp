// EYE IN THE SKY - (Claude di Simo) la Conquista multigiocatore: le regole sono in Terra/EyeFrontline.h.
#include "Terra/EyeFrontline.h"
#include "Net/EyeStyle.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeFrontDrop.h"
#include "Terra/EyeFrontPodium.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/BufferArchive.h"
#include "Serialization/MemoryReader.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	/** Quanto e' largo un campo base (uu), e da quanto lontano scotta per gli altri. */
	constexpr float CampRadius = 3500.f;
	constexpr int32 StreetWidth = FGenerator::StreetWidth;
	bool GWanted = false;

	float Arg(const TCHAR* Key, float Def) { float V = Def; FParse::Value(FCommandLine::Get(), Key, V); return V; }
	/** Quanto dura la guerra fra due allerte (70 minuti), l'allerta (20) e la pausa dopo. */
	float WarLength() { static const float L = Arg(TEXT("EyeAllertaOgni="), 4200.f); return L; }
	float AlertLength() { static const float L = Arg(TEXT("EyeAllertaDura="), 1200.f); return L; }
	constexpr float PauseLength = 30.f;
	/** Un evento ogni sette minuti; il primo dopo quattro. */
	float EventEvery() { static const float L = Arg(TEXT("EyeEventoOgni="), 420.f); return L; }
	constexpr float MoonWarning = 35.f, MoonShower = 13.f, MoonContest = 240.f;
	constexpr int32 EventMen = 48, EventGoods = 100;

	struct FLocal
	{
		TWeakObjectPtr<UWorld> World;
		int32 Round = -1, Stage = -1, Pick = -2, Faction = -1;
		float HurtT = 0.f, WarnT = 0.f, GiftT = 0.f, MenT = 0.f, SecT = 0.f, SaveT = 60.f;
		TArray<uint8> Owners;
		float NextEvent = -1.f, FellAt = 0.f;
		int32 Kinds = 0, EventSeen = -1, EventEnds = -1, RankSeen = -1;
		bool bRain = false;
		int32 KillsAt = 0;
		float PodiumT = 0.f, DropT = 0.f;
		bool bHome = false;   // (Claude di Manu) nella capitale, non ancora andato in guerra
		FVector DropAt = FVector::ZeroVector;
		TWeakObjectPtr<AEyeBeast> Monster;
		TMap<int32, TWeakObjectPtr<AEyeVehicle>> Given;
		TMap<int32, float> GiveAt;
		TWeakObjectPtr<UStaticMeshComponent> Beam[3];
	};
	FLocal& Data(const UObject* Ctx)
	{
		static FLocal D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FLocal(); D.World = Ctx->GetWorld(); }
		return D;
	}

	FString FrontPath() { return FPaths::ProjectSavedDir() / TEXT("EyeFronte.sav"); }

	void BuildGraph(const FLayout& L, int32 City, const FGenerator& Gen, EyeFrontline::FGraph& G)
	{
		G = EyeFrontline::FGraph();
		const FCityInfo& CI = L.Cities[City];
		G.City = City;
		G.First = CI.FirstPoint;
		G.Num = CI.NumPoints;
		G.Links.SetNum(G.Num);
		const FVector C = CI.Center();
		auto Link = [&G](int32 A, int32 B) { if (A != B) { G.Links[A].AddUnique(B); G.Links[B].AddUnique(A); } };
		auto Angle = [&](int32 i) { const FVector D = L.Points[G.First + i].BarracksFeet() - C; return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
		TArray<int32> Ring, Forts;
		for (int32 i = 1; i < G.Num; ++i) { (L.Points[G.First + i].Kind == EPointKind::Fort ? Forts : Ring).Add(i); }
		Ring.Sort([&](int32 A, int32 B) { return Angle(A) < Angle(B); });
		for (int32 k = 0; k < Ring.Num(); ++k) { Link(Ring[k], Ring[(k + 1) % Ring.Num()]); Link(Ring[k], 0); }
		for (int32 f : Forts)
		{
			// ogni forte coi due quartieri piu' vicini
			TArray<int32> Near = Ring;
			const FVector At = L.Points[G.First + f].BarracksFeet();
			Near.Sort([&](int32 A, int32 B) { return FVector::DistSquared2D(L.Points[G.First + A].BarracksFeet(), At) < FVector::DistSquared2D(L.Points[G.First + B].BarracksFeet(), At); });
			for (int32 k = 0; k < Near.Num() && k < 2; ++k) { Link(f, Near[k]); }
		}
		// i campi: a 120 gradi l'uno dall'altro, girati in modo che ognuno abbia un quartiere suo proprio davanti
		// (Claude di Manu) i campi stanno FUORI dalla cupola, e fra il campo e la citta' ci sono le tre trincee: niente mare, meno salite possibile
		const double Rim = CI.Radius() + 1000.0;
		static const double Out[] = { 17500.0, 12800.0, 8200.0, 3600.0 };   // il campo e le linee, dal bordo della cupola
		auto Spot = [&](float Deg, int32 k)
		{
			const double A = FMath::DegreesToRadians((double)Deg);
			FVector P(C.X + FMath::Cos(A) * (Rim + Out[k]), C.Y + FMath::Sin(A) * (Rim + Out[k]), 0.0);
			P.Z = Gen.SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * (double)VoxelSize + 4.0;
			return P;
		};
		auto Rough = [&](float Deg)
		{
			float Bad = 0.f, Was = CI.City.Ground;
			for (int32 k = 3; k >= 0; --k) { const float H = Spot(Deg, k).Z / VoxelSize; Bad += (H <= WaterLevel + 1 ? 60.f : 0.f) + FMath::Max(0.f, FMath::Abs(H - Was) - 6.f) * 1.2f; Was = H; }
			return Bad;
		};
		float BestCost = 1e9f, BestA = 0.f;
		for (int32 a = 0; a < 120; a += 5)
		{
			float Cost = 0.f;
			TArray<int32> Free = Ring;
			int32 H[3] = { -1, -1, -1 };
			for (int32 F = 0; F < 3 && Free.Num() > 0; ++F)
			{
				int32 B = 0;
				float Bd = 1e9f;
				for (int32 k = 0; k < Free.Num(); ++k) { const float D = FMath::Abs(FMath::FindDeltaAngleDegrees((float)a + F * 120.f, Angle(Free[k]))); if (D < Bd) { Bd = D; B = k; } }
				H[F] = Free[B];
				Free.RemoveAt(B);
				Cost = FMath::Max(Cost, Bd);
			}
			for (int32 F = 0; F < 3; ++F) { Cost += Rough(a + F * 120.f); }
			if (Cost < BestCost) { BestCost = Cost; BestA = a; for (int32 F = 0; F < 3; ++F) { G.Home[F] = H[F]; } }
		}
		for (int32 F = 0; F < 3; ++F)
		{
			G.Camp[F] = Spot(BestA + F * 120.f, 0);
			for (int32 k = 0; k < EyeFrontline::NumLines; ++k) { G.Line[F][k] = Spot(BestA + F * 120.f, k + 1); }
			G.CampYaw[F] = (C - G.Camp[F]).Rotation().Yaw;
		}
		static const EyeFrontline::EGift Gs[] = { EyeFrontline::EGift::Tanks, EyeFrontline::EGift::Gunship, EyeFrontline::EGift::Radar, EyeFrontline::EGift::Hospital, EyeFrontline::EGift::Goods };
		G.Gifts.Init(EyeFrontline::EGift::Tanks, G.Num);
		G.Gifts[0] = EyeFrontline::EGift::Double;
		// i quartieri di partenza valgono uguale per tutti (carri); gli altri hanno i premi piu' ghiotti
		int32 Next = 1;
		for (int32 i : Ring) { if (i != G.Home[0] && i != G.Home[1] && i != G.Home[2]) { G.Gifts[i] = Gs[Next++ % 5]; } }
		for (int32 i : Forts) { G.Gifts[i] = Gs[Next++ % 5]; }
	}

	/** Il fronte che viene dopo questo pianeta: la citta' con piu' punti di ogni pianeta di battaglia, in un ordine mescolato. */
	int32 NextCity(const FLayout& L, int32 After)
	{
		TArray<int32> Best;
		for (int32 Pl = 0; Pl < L.PlanetCities.Num(); ++Pl)
		{
			int32 B = -1;
			for (int32 c : L.PlanetCities[Pl])
			{
				const FCityInfo& CI = L.Cities[c];
				if (CI.StartOwner != Neutral || CI.NumPoints < 6) { continue; }
				if (B < 0 || CI.NumPoints > L.Cities[B].NumPoints || (CI.NumPoints == L.Cities[B].NumPoints && CI.City.Radius < L.Cities[B].City.Radius)) { B = c; }
			}
			if (B >= 0) { Best.Add(B); }
		}
		if (Best.Num() == 0) { return -1; }
		Best.Sort([&L](int32 A, int32 B) { return L.Cities[A].City.Seed < L.Cities[B].City.Seed; });
		for (int32 k = 0; k < Best.Num(); ++k) { if (Best[k] == After) { return Best[(k + 1) % Best.Num()]; } }
		static const int32 Fixed = (int32)Arg(TEXT("EyeFronteN="), 0.f);
		return Best[FMath::Clamp(Fixed, 0, Best.Num() - 1)];
	}

	void AddHonor(int32 N)
	{
		int32 V = EyeFrontline::Honor() + N;
		GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Onore"), V, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	/** Il campo: quattro torrette con la lampada attorno all'incrocio e muretti fra l'una e l'altra (blocchi veri: si rompono, e tornano). */
	void StampCamp(AEyeVoxelWorld* W, const FVector& Camp, int32 F)
	{
		if (!W->IsAreaReady(Camp, 2)) { return; }
		const FIntVector O = AEyeVoxelWorld::ToVoxel(Camp + FVector(0.f, 0.f, 10.f));
		const uint8 Wall = F == 0 ? RustMetal : (F == 1 ? MarbleGold : Chitin), Lit = F == 0 ? NeonRed : (F == 1 ? HaloGold : NeonGreen);
		const int32 R = StreetWidth / 2 - 1;
		for (int32 sx : { -1, 1 })
		for (int32 sy : { -1, 1 })
		{
			for (int32 z = -7; z < 9; ++z)
			for (int32 a = 0; a < 1; ++a)
			for (int32 b = 0; b < 1; ++b)
			{
				const FIntVector V(O.X + sx * (R - a), O.Y + sy * (R - b), O.Z + z);
				const uint8 Now = W->GetVoxel(V);
				if (Now == 255) { return; }
				const uint8 Want = z >= 7 ? Lit : Wall;
				if (Now != Want) { W->SetVoxel(V, Want); }
			}
		}
	}
}

// ----------------------------------------------------------------------
// Le domande (tutti i computer)
// ----------------------------------------------------------------------
bool EyeFrontline::Wanted()
{
	static const bool bArg = FParse::Param(FCommandLine::Get(), TEXT("EyeConquista"));
	return bArg || GWanted;
}

void EyeFrontline::SetWanted(bool b) { GWanted = b; }

namespace { TWeakObjectPtr<UWorld> GLatched; bool GPlaying = false; }

void EyeFrontline::Latch(const UObject* Ctx)
{
	UWorld* W = Ctx->GetWorld();
	if (GLatched.Get() == W) { return; }
	GLatched = W;
	GPlaying = Wanted() && !EyeNet::IsClient(Ctx);
}

bool EyeFrontline::Playing() { return GPlaying; }

const FEyeNetFrontline* EyeFrontline::State(const UObject* Ctx)
{
	const AEyeNetState* S = AEyeNetState::Get(Ctx);
	return S && S->Frontline.City >= 0 ? &S->Frontline : nullptr;
}

bool EyeFrontline::Fights(const UObject* Ctx, int32 City) { const FEyeNetFrontline* S = State(Ctx); return !S || S->City == City; }

bool EyeFrontline::On(const UObject* Ctx) { return State(Ctx) != nullptr; }

const EyeFrontline::FGraph* EyeFrontline::Graph(const UObject* Ctx)
{
	const FEyeNetFrontline* S = State(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!S || !L || !W || !L->Cities.IsValidIndex(S->City)) { return nullptr; }
	static FGraph G;
	static const FLayout* Of = nullptr;
	if (G.City != S->City || Of != L) { BuildGraph(*L, S->City, W->GetGen(), G); Of = L; }
	return &G;
}

bool EyeFrontline::IsFrontPoint(const UObject* Ctx, int32 Point)
{
	const FGraph* G = Graph(Ctx);
	return G && Point >= G->First && Point < G->First + G->Num;
}

bool EyeFrontline::Linked(const UObject* Ctx, int32 Point, int32 Side)
{
	const FGraph* G = Graph(Ctx);
	if (!G || Side < 0 || Side > 2 || !IsFrontPoint(Ctx, Point)) { return false; }
	const int32 To = Point - G->First;
	uint32 Seen = 0;
	TArray<int32, TInlineAllocator<16>> Open;
	if (G->Home[Side] >= 0) { Open.Add(G->Home[Side]); }
	while (Open.Num() > 0)
	{
		const int32 At = Open.Pop();
		if (Seen & (1u << At)) { continue; }
		Seen |= 1u << At;
		if (At == To) { return true; }
		if (PointOwner(Ctx, G->First + At) != Side) { continue; }   // da qui non si passa
		for (int32 o : G->Links[At]) { Open.Add(o); }
	}
	return false;
}

bool EyeFrontline::CanTake(const UObject* Ctx, int32 Point, int32 Side)
{
	const FEyeNetFrontline* S = State(Ctx);
	const FGraph* Fg = Graph(Ctx);
	const bool bAll = Fg && Point == Fg->First && Finale(Ctx);   // nel gran finale il palazzo e' aperto a tutti
	return S && S->Stage != Pause && (bAll || Linked(Ctx, Point, Side)) && PointOwner(Ctx, Point) != Side;
}

int32 EyeFrontline::Worth(const UObject* Ctx, int32 Side)
{
	const FGraph* G = Graph(Ctx);
	int32 N = 0;
	const int32 Pal = Finale(Ctx) ? 5 : 2;
	for (int32 i = 0; G && i < G->Num; ++i) { N += PointOwner(Ctx, G->First + i) == Side ? (i == 0 ? Pal : 1) : 0; }
	return N;
}

const TCHAR* EyeFrontline::GiftName(EGift G)
{
	switch (G)
	{
	case EGift::Double: return TEXT("VALE DOPPIO");
	case EGift::Tanks: return TEXT("CARRO ARMATO");
	case EGift::Gunship: return TEXT("CANNONIERA");
	case EGift::Radar: return TEXT("RADAR");
	case EGift::Hospital: return TEXT("RINASCITA RAPIDA");
	default: return TEXT("RISORSE");
	}
}

bool EyeFrontline::AtHome(const AEyeSurvivor* P) { return P && On(P) && P->IsLocallyControlled() && Data(P).bHome; }

void EyeFrontline::GoToWar(AEyeSurvivor* P)
{
	const FEyeNetFrontline* S = P ? State(P) : nullptr;
	const FLayout* L = P ? EyeConquest::Get(P) : nullptr;
	AEyeVoxelWorld* W = P ? AEyeVoxelWorld::Get(P) : nullptr;
	if (!S || !L || !W || !L->Cities.IsValidIndex(S->City) || P->IsDead() || P->IsRiding()) { return; }
	if (AEyeVehicle* V = P->GetDriving()) { V->Exit(); }
	if (P->GetPassengerOf()) { P->SetPassenger(nullptr, 0); }
	FLocal& D = Data(P);
	D.bHome = false;
	D.Pick = Lines(P, P->GetFaction()) > 0 ? LineBase - (Lines(P, P->GetFaction()) - 1) : -1;
	FVector At; float Yaw = 0.f; FString Name;
	if (SpawnSpot(P, At, Yaw, Name))
	{
		P->Teleport(At);
		P->SetView(Yaw, 0.f);
		W->Focus = At;
		D.DropAt = At;
		D.DropT = 10.f;   // si arriva dal cielo, appena il posto e' caricato
		const FCityInfo& CI = L->Cities[S->City];
		P->ShowMessage(FString::Printf(TEXT("GUERRA VELOCE: %s, %s. SEGUI IL SEGNO E PRENDI IL PRIMO PUNTO"), *CI.Name, *Planet(CI.Planet).Name), 8.f, true);
		UE_LOG(LogTemp, Display, TEXT("EyeFrontline: guerra veloce, dalla capitale al campo %s"), *At.ToCompactString());
	}
	D.Pick = -2;
}

bool EyeFrontline::InOwnCamp(const AEyeSurvivor* P)
{
	const FGraph* G = P ? Graph(P) : nullptr;
	const int32 F = P ? (int32)P->GetFaction() : 3;
	return G && F < 3 && FVector::Dist2D(P->GetActorLocation(), G->Camp[F]) < CampRadius;
}

int32 EyeFrontline::Honor()
{
	int32 V = 0;
	GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Onore"), V, GGameUserSettingsIni);
	return V;
}

void EyeFrontline::GiveHonor(int32 N) { AddHonor(N); }

namespace { const int32 RankHonor[] = { 0, 100, 300, 700, 1400, 2500, 4000, 6500, 10000 }; }

int32 EyeFrontline::RankAt(int32 R) { return RankHonor[FMath::Clamp(R, 0, 8)]; }

int32 EyeFrontline::Rank()
{
	const int32 V = Honor();
	int32 R = 0;
	for (int32 k = 0; k < 9; ++k) { if (V >= RankHonor[k]) { R = k; } }
	return R;
}

const TCHAR* EyeFrontline::RankName(int32 R)
{
	static const TCHAR* Names[] = { TEXT("RECLUTA"), TEXT("SOLDATO"), TEXT("CAPORALE"), TEXT("SERGENTE"), TEXT("TENENTE"), TEXT("CAPITANO"), TEXT("MAGGIORE"), TEXT("COLONNELLO"), TEXT("GENERALE") };
	return Names[R < 0 ? Rank() : FMath::Min(R, 8)];
}

// ----------------------------------------------------------------------
// Rinascere
// ----------------------------------------------------------------------
void EyeFrontline::SpawnChoices(const AEyeSurvivor* P, TArray<int32>& Out)
{
	Out.Reset();
	const FGraph* G = Graph(P);
	if (!G) { return; }
	Out.Add(-1);   // il campo base, sempre
	const int32 F = P->GetFaction();
	for (int32 k = 0; k < Lines(P, F); ++k) { Out.Add(LineBase - k); }   // (Claude di Manu) le trincee prese
	for (int32 i = 0; i < G->Num; ++i)
	{
		const int32 p = G->First + i;
		if (PointOwner(P, p) != F || !Linked(P, p, F) || BarracksHP(P, p) <= 0) { continue; }
		if (const FEyeNetFront* Fr = Front(P, p); Fr && Fr->Capper >= 0 && Fr->Progress > 0) { continue; }   // la stanno prendendo
		Out.Add(p);
	}
	// accanto a un compagno di squadra
	TArray<AEyeSurvivor*> Mates;
	EyeSquad::Members(P, Mates);
	for (const AEyeSurvivor* M : Mates) { if (EyeSquad::CanJoin(P, M)) { Out.Add(EyeSquad::MateBase - EyeSquad::IdOf(M)); } }
}

int32 EyeFrontline::SpawnPick(const AEyeSurvivor* P)
{
	TArray<int32> All;
	SpawnChoices(P, All);
	const int32 Pick = Data(P).Pick;
	if (All.Contains(Pick)) { return Pick; }
	// da soli: il posto amico piu' vicino a dove sei caduto
	const FGraph* G = Graph(P);
	const FLayout* L = EyeConquest::Get(P);
	int32 Best = -1;
	float Bd = 1e30f;
	for (int32 p : All)
	{
		const AEyeSurvivor* M = p <= EyeSquad::MateBase ? EyeSquad::ById(P, EyeSquad::MateBase - p) : nullptr;
		const FVector At = M ? M->GetActorLocation() : p <= LineBase ? G->Line[FMath::Clamp((int32)P->GetFaction(), 0, 2)][FMath::Clamp(LineBase - p, 0, NumLines - 1)] : p < 0 ? G->Camp[FMath::Clamp((int32)P->GetFaction(), 0, 2)] : L->Points[p].BarracksFeet();
		const float D = FVector::DistSquared2D(At, P->GetActorLocation());
		if (D < Bd) { Bd = D; Best = p; }
	}
	return Best;
}

void EyeFrontline::MovePick(const AEyeSurvivor* P, int32 Step)
{
	TArray<int32> All;
	SpawnChoices(P, All);
	if (All.Num() == 0) { return; }
	const int32 At = FMath::Max(0, All.Find(SpawnPick(P)));
	Data(P).Pick = All[(At + Step + All.Num()) % All.Num()];
}

FString EyeFrontline::SpawnName(const UObject* Ctx, int32 Pick)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	if (Pick <= EyeSquad::MateBase) { const AEyeSurvivor* M = EyeSquad::ById(Ctx, EyeSquad::MateBase - Pick); return FString::Printf(TEXT("ACCANTO A %s"), M ? *EyeNet::NameOf(M) : TEXT("UN COMPAGNO")); }
	if (Pick <= LineBase) { return FString::Printf(TEXT("TRINCEA %d"), LineBase - Pick + 1); }
	return Pick < 0 || !L || !L->Points.IsValidIndex(Pick) ? FString(TEXT("CAMPO BASE")) : FString::Printf(TEXT("%c  %s"), L->Points[Pick].Letter, *L->Points[Pick].Name);
}

bool EyeFrontline::SpawnSpot(AEyeSurvivor* P, FVector& Feet, float& OutYaw, FString& Name)
{
	const FGraph* G = P ? Graph(P) : nullptr;
	const FLayout* L = P ? EyeConquest::Get(P) : nullptr;
	const int32 F = P ? (int32)P->GetFaction() : 3;
	if (!G || !L || F > 2 || AtHome(P)) { return false; }   // (Claude di Manu) chi non e' ancora andato in guerra si risveglia nella capitale
	const int32 Pick = SpawnPick(P);
	const int32 Slot = FMath::Abs(EyeNet::LocalPlayerId(P));
	Name = SpawnName(P, Pick);
	if (const AEyeSurvivor* M = Pick <= EyeSquad::MateBase ? EyeSquad::ById(P, EyeSquad::MateBase - Pick) : nullptr)
	{
		// dove sta lui, un passo indietro se c'e' posto
		const float Back = M->GetPose().Yaw;
		OutYaw = Back;
		Feet = M->GetActorLocation() + FVector(0.f, 0.f, 4.f);
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P); W && W->IsGeneratedAt(Feet))
		{
			for (float A : { 180.f, 140.f, 220.f, 90.f, 270.f })
			{
				FVector T = M->GetActorLocation() + FRotator(0.f, Back + A, 0.f).Vector() * 170.f;
				const float Z = W->GroundNear(T, 120.f);
				if (FMath::Abs(Z - T.Z) > 130.f) { continue; }
				T.Z = Z + 4.f;
				if (!W->BoxBlocked(T, FVector(35.f, 35.f, 180.f))) { Feet = T; break; }
			}
		}
		return true;
	}
	if (Pick <= LineBase)
	{
		// (Claude di Manu) dietro i sacchi della trincea, dalla parte del campo
		const FVector& Ln = G->Line[F][FMath::Clamp(LineBase - Pick, 0, NumLines - 1)];
		const FVector Back = (G->Camp[F] - G->Line[F][0]).GetSafeNormal2D();
		Feet = Ln + Back * (450.f + 150.f * (Slot / 5 % 4)) + FVector(-Back.Y, Back.X, 0.f) * ((Slot % 5 - 2) * 150.f);
		OutYaw = (-Back).Rotation().Yaw;
	}
	else if (Pick < 0)
	{
		// file ordinate lungo la strada che va in citta': nessuno nasce dentro un altro o contro una torretta
		OutYaw = FMath::RoundToFloat(G->CampYaw[F] / 90.f) * 90.f;
		static const float Side3[3] = { 0.f, -150.f, 150.f };
		Feet = G->Camp[F] + FRotator(0.f, OutYaw, 0.f).RotateVector(FVector(-450.f + 150.f * (Slot / 3 % 7), Side3[Slot % 3], 0.f));
	}
	else
	{
		const FPoint& Pt = L->Points[Pick];
		const FVector Out = (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D();
		Feet = Pt.BarracksDoor() + Out * 260.f + FVector(-Out.Y, Out.X, 0.f) * ((Slot % 5 - 2) * 130.f) + FVector(0.f, 0.f, 4.f);
		OutYaw = Out.Rotation().Yaw;
	}
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P); W && W->IsGeneratedAt(Feet)) { Feet.Z = FMath::Max((double)W->GroundNear(Feet, 400.f), Feet.Z - (Pick < 0 ? 900.0 : 200.0)) + 4.0; }
	return true;
}

float EyeFrontline::RespawnTime(const AEyeSurvivor* P)
{
	return !On(P) ? 5.f : (HasBonus(P, P->GetFaction(), EBonus::Hospital) ? 4.f : 8.f);
}

int32 EyeFrontline::Suggest(const AEyeSurvivor* P, bool& bDefend)
{
	bDefend = false;
	const FGraph* G = Graph(P);
	const FLayout* L = EyeConquest::Get(P);
	if (!G || !L) { return -1; }
	if (const int32 O = EyeSquad::OrderPoint(P, bDefend); O >= 0) { return O; }   // l'ordine del capo della squadra
	bDefend = false;
	const int32 F = P->GetFaction();
	if (Finale(P)) { bDefend = PointOwner(P, G->First) == F; return G->First; }   // tutti al palazzo
	int32 Best = -1;
	float Bd = 1e30f;
	for (int32 i = 0; i < G->Num; ++i)
	{
		const int32 p = G->First + i;
		const FEyeNetFront* Fr = Front(P, p);
		const bool bLosing = PointOwner(P, p) == F && Fr && Fr->Capper >= 0 && Fr->Capper != F && Fr->Progress > 0;
		if (!bLosing && !CanTake(P, p, F)) { continue; }
		float D = FVector::Dist2D(L->Points[p].BarracksFeet(), P->GetActorLocation());
		if (bLosing) { D *= 0.5f; }
		if (!IsShielded(P, p)) { D *= 0.8f; }
		if (D < Bd) { Bd = D; Best = p; bDefend = bLosing; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Chi ospita
// ----------------------------------------------------------------------
void AEyeWar::BeginFront(FEyeNetConquest& S, int32 City)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!L || !N || !L->Cities.IsValidIndex(City)) { return; }
	FEyeNetFrontline& F = N->Frontline;
	F.City = (int16)City;
	F.Stage = EyeFrontline::War;
	F.Left = WarLength();
	F.Winner = 255;
	F.Score0 = F.Score1 = F.Score2 = 0;
	F.Event = EyeFrontline::NoEvent;
	F.Line0 = F.Line1 = F.Line2 = 0;
	F.LineP0 = F.LineP1 = F.LineP2 = 0;
	++F.Round;
	S.Rounds.Reset();
	S.Fronts.Reset();
	S.Offensives.Reset();
	TakeF.Reset();
	Waves.Reset();
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	for (int32 i = 0; G && i < G->Num; ++i)
	{
		const int32 p = G->First + i;
		// (Claude di Manu, regola di Manu) la citta' nuova e' tutta dei predoni, col nucleo e lo scudo: ci si arriva dal corridoio
		S.Barracks[p] = 100;
		SetPointOwner(S, p, Neutral);
		S.Flaks[p] = 0;
	}
	if (S.Cores.IsValidIndex(City)) { S.Cores[City] = 100; CoreHPF.Remove(City); }
	for (int32 s = 0; s < Sides; ++s) { S.Garrison[City * Sides + s] = s < 3 ? 60 : 90; }
	FLocal& D = Data(this);
	D.Given.Reset();
	D.GiveAt.Reset();
	const FCityInfo& CI = L->Cities[City];
	UE_LOG(LogTemp, Display, TEXT("EyeFrontline: fronte %d, %s su %s, %d punti, raggio %d"), F.Round, *CI.Name, *Planet(CI.Planet).Name, CI.NumPoints, (int32)CI.City.Radius);
	for (int32 i = 0; G && i < G->Num; ++i)
	{
		FString Ls;
		for (int32 o : G->Links[i]) { Ls += FString::Printf(TEXT(" %c"), L->Points[G->First + o].Letter); }
		UE_LOG(LogTemp, Display, TEXT("EyeFrontline: %c %s, di %s, da': %s, collegato a%s"), L->Points[G->First + i].Letter, *L->Points[G->First + i].Name, SideName(S.Owners[G->First + i]), EyeFrontline::GiftName(G->Gifts[i]), *Ls);
	}
}

void AEyeWar::SaveFront() const
{
	static const bool bTrial = FParse::Param(FCommandLine::Get(), TEXT("EyeWarReset"));
	const AEyeNetState* N = AEyeNetState::Get(this);
	if (bTrial || !N || N->Frontline.City < 0) { return; }
	FEyeNetFrontline F = N->Frontline;
	FBufferArchive Ar;
	int32 V = 2;
	Ar << V << F.City << F.Stage << F.Left << F.Round << F.Score0 << F.Score1 << F.Score2 << F.Win0 << F.Win1 << F.Win2 << F.Line0 << F.Line1 << F.Line2;
	FFileHelper::SaveArrayToFile(Ar, *FrontPath());
}

void AEyeWar::FrontEvents(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& Who)
{
	using namespace EyeFrontline;
	const FLayout* L = EyeConquest::Get(this);
	const FGraph* G = Graph(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	if (!L || !G || !N) { return; }
	FEyeNetFrontline& F = N->Frontline;
	FLocal& D = Data(this);
	if (D.NextEvent < 0.f)
	{
		static const bool bMoonFirst = FParse::Param(FCommandLine::Get(), TEXT("EyeEventoLuna"));   // prove: si comincia dalla luna
		D.NextEvent = FMath::Min(240.f, EventEvery());
		D.Kinds = bMoonFirst ? 1 : 0;
	}
	auto End = [&](int32 Winner)
	{
		F.Event = NoEvent;
		F.EventWinner = Winner >= 0 && Winner < 3 ? (uint8)Winner : 255;
		++F.EventN;
		D.NextEvent = EventEvery();
		D.Monster.Reset();
		if (F.EventWinner < 3)
		{
			uint16& Men = S.Garrison[F.City * Sides + Winner];
			Men = (uint16)FMath::Min(400, Men + EventMen);
			Waves.FindOrAdd(F.City * Sides + Winner) += EventMen;
			S.Goods[Winner] = FMath::Min(999, S.Goods[Winner] + EventGoods);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeFrontline: evento finito, lo vincono %s"), F.EventWinner < 3 ? SideName(Winner) : TEXT("in nessuno"));
	};
	if (F.Stage == Pause)
	{
		if (F.Event != NoEvent) { F.Event = NoEvent; D.Monster.Reset(); D.NextEvent = EventEvery(); }
		return;
	}
	F.EventLeft = FMath::Max(0.f, F.EventLeft - 1.f);
	switch (F.Event)
	{
	case Beast:
	{
		const AEyeBeast* B = D.Monster.Get();
		if (B && !B->IsDead()) { F.EventAt = B->GetActorLocation(); }
		else { End(B ? B->TopFaction() : -1); }   // sparito senza essere abbattuto: nessuno
		return;
	}
	case MoonComing:
		if (!D.bRain && F.EventLeft <= MoonShower)
		{
			D.bRain = true;
			const FVector High = F.EventAt + FVector(0.f, 0.f, L->Points[F.EventPoint].Kind == EPointKind::Government ? 7000.f : 4200.f);
			if (AEyeHorde* H = AEyeHorde::Get(this)) { H->PlaySupport(6, High, F.EventAt, Neutral, false); }
			if (EyeNet::IsNet(this)) { N->Multicast_Support(6, High, F.EventAt, (uint8)Neutral); }
		}
		if (F.EventLeft <= 0.f)
		{
			const int32 p = F.EventPoint;
			SetPointOwner(S, p, Neutral);
			S.Generators[p] = 0;
			S.Flaks[p] = 0;
			F.Event = MoonFell;
			F.EventLeft = MoonContest;
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: la luna ha liberato %s"), *L->Points[p].Name);
		}
		return;
	case MoonFell:
		if (const int32 Own = PointOwner(this, F.EventPoint); Own < 3) { End(Own); }
		else if (F.EventLeft <= 0.f) { End(-1); }
		return;
	default: break;
	}
	D.NextEvent -= 1.f;
	if (D.NextEvent > 0.f) { return; }
	D.NextEvent = 15.f;   // se non si puo' adesso, si riprova
	// 1. il mostro: vicino a un giocatore qualunque del fronte, a piedi e non nel suo campo
	if (D.Kinds % 2 == 0)
	{
		TArray<AEyeSurvivor*> Can;
		for (AEyeSurvivor* P : Who) { if (P && !P->IsDead() && FVector::Dist2D(P->GetActorLocation(), L->Cities[F.City].Center()) < L->Cities[F.City].BattleRadius()) { Can.Add(P); } }
		if (Can.Num() == 0) { return; }
		if (AEyeBeast* B = AEyeBeast::BringNear(Can[FMath::RandHelper(Can.Num())], 14000.f))
		{
			D.Monster = B;
			F.Event = Beast;
			F.EventKind = B->GetKind();
			F.EventPoint = -1;
			F.EventAt = B->GetActorLocation();
			++D.Kinds;
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: evento, arriva %s"), *B->GetBeastName());
			return;
		}
	}
	// 2. la luna: su un punto di chi e' in testa, mai su un quartiere di partenza (resterebbe tagliato fuori)
	int32 Best = -1, Bw = -1;
	for (int32 i = 0; i < G->Num; ++i)
	{
		if (i == G->Home[0] || i == G->Home[1] || i == G->Home[2]) { continue; }
		const int32 Own = S.Owners[G->First + i];
		const int32 W = (Own < 3 ? Worth(this, Own) * 10 : 0) + FMath::RandHelper(10);
		if (W > Bw) { Bw = W; Best = G->First + i; }
	}
	if (Best < 0) { return; }
	F.Event = MoonComing;
	F.EventPoint = (int16)Best;
	F.EventAt = L->Points[Best].BarracksFeet();
	F.EventLeft = MoonWarning + MoonShower;
	D.bRain = false;
	D.Kinds = D.Kinds | 1;
	++D.Kinds;
	UE_LOG(LogTemp, Display, TEXT("EyeFrontline: evento, pezzi di luna su %s"), *L->Points[Best].Name);
}

void AEyeWar::FrontTick(FEyeNetConquest& S, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !N || !W) { return; }
	FEyeNetFrontline& F = N->Frontline;
	FLocal& D = Data(this);
	const int32 NC = L->Cities.Num();
	S.Cut.SetNumZeroed(NC);
	S.Walls.SetNumZeroed(NC);
	S.Goods.SetNumZeroed(3);
	S.Attacks.SetNumZeroed(3);
	S.Perks.SetNumZeroed(3);
	S.Reserve.SetNumZeroed(3);
	S.TurnEnd = S.Clock + 60.f;
	S.Winner = 255;
	if (F.City < 0)
	{
		// si riprende il fronte salvato, o se ne apre uno
		static const bool bReset = FParse::Param(FCommandLine::Get(), TEXT("EyeWarReset"));
		TArray<uint8> Bytes;
		if (!bReset && FFileHelper::LoadFileToArray(Bytes, *FrontPath()))
		{
			FMemoryReader Ar(Bytes);
			FEyeNetFrontline X;
			int32 V = 0;
			Ar << V << X.City << X.Stage << X.Left << X.Round << X.Score0 << X.Score1 << X.Score2 << X.Win0 << X.Win1 << X.Win2;
			if (V == 2) { Ar << X.Line0 << X.Line1 << X.Line2; }
			if (V == 2 && !Ar.IsError() && L->Cities.IsValidIndex(X.City) && X.Stage != EyeFrontline::Pause) { F = X; }
		}
		if (F.City < 0) { BeginFront(S, NextCity(*L, -1)); }
	}
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	if (!G) { return; }
	TArray<AEyeSurvivor*> Who;
	EyeNet::Survivors(this, Who);
	const FCityInfo& CI = L->Cities[F.City];
	const float Far = CI.BattleRadius() + 200000.f;

	F.Left -= Dt;
	if (F.Left <= 0.f)
	{
		if (F.Stage == EyeFrontline::War)
		{
			F.Stage = EyeFrontline::Alert;
			F.Left = AlertLength();
			F.Score0 = F.Score1 = F.Score2 = 0;
			Announce(FString::Printf(TEXT("ALLERTA! FRA %d MINUTI CHI TIENE PIU' PUNTI VINCE %s"), FMath::Max(1, FMath::RoundToInt(AlertLength() / 60.f)), *Planet(CI.Planet).Name), CI.Center(), Far);
		}
		else if (F.Stage == EyeFrontline::Alert)
		{
			// vince chi vale di piu' adesso; a parita', chi ha tenuto di piu' durante l'allerta
			const int32 Held[3] = { F.Score0, F.Score1, F.Score2 };
			int32 Best = 0;
			for (int32 s = 1; s < 3; ++s)
			{
				const int32 A = EyeFrontline::Worth(this, s), B = EyeFrontline::Worth(this, Best);
				if (A > B || (A == B && Held[s] > Held[Best])) { Best = s; }
			}
			F.Winner = (uint8)Best;
			EyeFrontline::FillBest(F);
			(Best == 0 ? F.Win0 : (Best == 1 ? F.Win1 : F.Win2)) += 1;
			F.Stage = EyeFrontline::Pause;
			F.Left = PauseLength;
			for (int32 c : L->PlanetCities[CI.Planet]) { for (int32 p = L->Cities[c].FirstPoint; p < L->Cities[c].FirstPoint + L->Cities[c].NumPoints; ++p) { if (S.Owners[p] != Best) { SetPointOwner(S, p, Best); } } }
			Announce(FString::Printf(TEXT("%s E' DEI %s! IL FRONTE CAMBIA PIANETA"), *Planet(CI.Planet).Name, SideName(Best)), CI.Center(), Far);
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: allerta finita, vincono i %s; tenuti %d %d %d, vittorie %d %d %d"), SideName(Best), Held[0], Held[1], Held[2], F.Win0, F.Win1, F.Win2);
			SaveFront();
		}
		else { BeginFront(S, NextCity(*L, F.City)); return; }
	}

	D.SecT -= Dt;
	if (D.SecT > 0.f) { return; }
	D.SecT = 1.f;
	int32 Players[3] = { 0, 0, 0 }, Val[3];
	for (const AEyeSurvivor* P : Who) { if (P) { ++Players[FMath::Clamp((int32)P->GetFaction(), 0, 2)]; } }
	for (int32 s = 0; s < 3; ++s) { Val[s] = EyeFrontline::Worth(this, s); }
	if (F.Stage == EyeFrontline::Alert) { F.Score0 += Val[0]; F.Score1 += Val[1]; F.Score2 += Val[2]; }
	// i premi: solo dai punti collegati al proprio campo
	int32 Goods[3] = { 1, 1, 1 };
	for (int32 s = 0; s < 3; ++s) { S.Perks[s] = 0; }
	for (int32 i = 0; i < G->Num; ++i)
	{
		const int32 s = S.Owners[G->First + i];
		if (s > 2 || !EyeFrontline::Linked(this, G->First + i, s)) { continue; }
		Goods[s] += 1;
		switch (G->Gifts[i])
		{
		case EyeFrontline::EGift::Radar: S.Perks[s] |= 1 << (int32)EBonus::Radar; break;
		case EyeFrontline::EGift::Hospital: S.Perks[s] |= 1 << (int32)EBonus::Hospital; break;
		case EyeFrontline::EGift::Goods: Goods[s] += 4; break;
		default: break;
		}
	}
	FrontEvents(S, Who);
	TrenchTick(S, Who);   // (Claude di Manu) il corridoio (Terra/EyeFrontTrench.cpp)
	FrontTurn(S, Val);   // (Claude di Simo) la svolta e il finale (Terra/EyeFrontTurn.cpp)
	// i rinforzi: chi ha meno giocatori ha piu' soldati, chi e' ultimo ne ha qualcuno in piu'
	D.MenT -= 1.f;
	if (D.MenT <= 0.f && F.Stage != EyeFrontline::Pause)
	{
		D.MenT = 10.f;
		const int32 Top = FMath::Max3(Val[0], Val[1], Val[2]), Low = FMath::Min3(Val[0], Val[1], Val[2]);
		for (int32 s = 0; s < 3; ++s)
		{
			S.Goods[s] = FMath::Min(999, S.Goods[s] + Goods[s]);
			S.Reserve[s] = 200;
			int32 Want = 40 + 4 * FMath::Max(0, 20 - Players[s]);
			if (Top > Low) { Want = Val[s] == Top ? Want * 8 / 10 : (Val[s] == Low ? Want * 5 / 4 : Want); }
			uint16& Men = S.Garrison[F.City * Sides + s];
			const int32 Add = FMath::Clamp(Want - (int32)Men, 0, 24);
			if (Add > 0) { Men = (uint16)(Men + Add); Waves.FindOrAdd(F.City * Sides + s) += Add; }
		}
		// i predoni: finche' la citta' e' loro
		uint16& Rob = S.Garrison[F.City * Sides + Neutral];
		Rob = CityGovernor(this, F.City) == Neutral ? (uint16)FMath::Clamp(Rob + 10, 60, 110) : 0;
	}
	// i mezzi in regalo: uno per punto, davanti alla porta; un altro due minuti dopo che e' andato
	D.GiftT -= 1.f;
	if (D.GiftT <= 0.f && F.Stage != EyeFrontline::Pause)
	{
		D.GiftT = 5.f;
		for (int32 F2 = 0; F2 < 3; ++F2) { StampCamp(W, G->Camp[F2], F2); }
		for (int32 i = 0; i < G->Num; ++i)
		{
			const int32 p = G->First + i, s = S.Owners[p];
			const bool bTank = G->Gifts[i] == EyeFrontline::EGift::Tanks, bGun = G->Gifts[i] == EyeFrontline::EGift::Gunship;
			if (s > 2 || (!bTank && !bGun) || !EyeFrontline::Linked(this, p, s)) { continue; }
			const FPoint& Pt = L->Points[p];
			AEyeVehicle* Old = D.Given.FindRef(p).Get();
			const bool bThere = Old && !Old->IsWrecked() && FVector::Dist2D(Old->GetActorLocation(), Pt.BarracksFeet()) < 12000.f;
			if (bThere) { D.GiveAt.Remove(p); continue; }
			float& At = D.GiveAt.FindOrAdd(p, D.Given.Contains(p) ? S.Clock + 120.f : S.Clock);
			if (S.Clock < At) { continue; }
			const FVector Out = (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D();
			FVector Spot = Pt.BarracksDoor() + Out * 500.f + FVector(-Out.Y, Out.X, 0.f) * 900.f;
			bool bNear = false;
			for (const AEyeSurvivor* P : Who) { bNear |= P && FVector::Dist2D(P->GetActorLocation(), Spot) < 25000.f; }
			if (!bNear || !W->IsAreaReady(Spot, 1)) { continue; }
			AEyeVehicle* V = nullptr;
			if (bGun) { FVector Pad; if (AEyeVehicle::FindGunshipSpot(this, Spot, Pad)) { V = AEyeVehicle::SpawnGunship(GetWorld(), s, Pad, Out.Rotation().Yaw); } }
			else { V = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Tank, FVector(Spot.X, Spot.Y, W->GroundNear(Spot, 600.f)), Out.Rotation().Yaw); if (V) { V->SetFactionLook(s); } }
			D.GiveAt.Remove(p);
			if (!V) { continue; }
			// quello vecchio, se nessuno lo usa piu', se ne va
			if (Old && Old->IsWrecked()) { Old->Destroy(); }
			D.Given.Add(p, V);
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: %s pronta a %s per i %s"), V->GetKindName(), *Pt.Name, SideName(s));
		}
	}
	D.SaveT -= 1.f;
	if (D.SaveT <= 0.f) { D.SaveT = 30.f; SaveFront(); }
}

// ----------------------------------------------------------------------
// Il giocatore di questo computer
// ----------------------------------------------------------------------
void EyeFrontline::Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	const FEyeNetFrontline* S = State(Ctx);
	const FGraph* G = Graph(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeWar* War = AEyeWar::Get(Ctx);
	if (!S || !G || !L || !W || !Me || !War) { return; }
	const int32 F = Me->GetFaction();
	if (F > 2) { return; }
	FLocal& D = Data(Ctx);
	const FCityInfo& CI = L->Cities[S->City];
	// (Claude di Manu, deciso da Manu e Simo, note 191 e 272) SI NASCE NELLA CAPITALE della propria fazione: al fronte ci si va con INVIO
	// (guerra veloce) o arrivandoci da soli. Le prove (-EyeConquista) partono dal campo come prima, tranne -EyeNascitaTest.
	static const bool bStraight = FParse::Param(FCommandLine::Get(), TEXT("EyeConquista")) && !FParse::Param(FCommandLine::Get(), TEXT("EyeNascitaTest"));
	if (!bStraight && (D.Faction != F || (D.bHome && D.Round != S->Round)) && Me->IsReady() && !Me->IsInMenu() && !Me->IsDead())
	{
		const bool bNew = D.Faction != F;
		D.Round = S->Round;
		D.Faction = F;
		D.bHome = true;
		if (bNew)
		{
			D.Owners.Reset();
			Me->ShowMessage(FString::Printf(TEXT("LA CAPITALE DEI %s: QUI SEI AL SICURO. INVIO: GUERRA VELOCE"), SideName(F)), 8.f, true);
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: nato nella capitale dei %s, %s"), SideName(F), *Me->GetActorLocation().ToCompactString());
		}
	}
	if (D.bHome && !Me->IsDead())
	{
		const APlayerController* PC = Cast<APlayerController>(Me->GetController());
		if (FVector::Dist2D(Me->GetActorLocation(), CI.Center()) < CI.BattleRadius() + 20000.f) { D.bHome = false; }   // ci e' arrivato da solo
		else if (PC && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::Enter)) { GoToWar(Me); }
	}
	// si va al fronte: ogni volta che cambia pianeta, chi e' gia' in guerra
	if (!D.bHome && (D.Round != S->Round || D.Faction != F) && Me->IsReady() && !Me->IsInMenu() && !Me->IsDead())
	{
		if (AEyeVehicle* V = Me->GetDriving()) { V->Exit(); }
		if (Me->GetPassengerOf()) { Me->SetPassenger(nullptr, 0); }
		if (Me->IsRiding()) { return; }
		const bool bFirst = D.Round < 0;
		D.Round = S->Round;
		if (D.Faction != F) { D.Owners.Reset(); }
		D.Faction = F;
		D.Pick = Lines(Me, F) > 0 ? LineBase - (Lines(Me, F) - 1) : -1;
		FVector At; float Yaw = 0.f; FString Name;
		if (SpawnSpot(Me, At, Yaw, Name))
		{
			Me->Teleport(At);
			Me->SetView(Yaw, 0.f);
			W->Focus = At;
			if (!bFirst) { D.DropAt = At; D.DropT = 10.f; }   // sul pianeta nuovo si arriva dal cielo, appena il posto e' caricato
			Me->ShowMessage(FString::Printf(TEXT("%s: %s, %s. SEGUI IL SEGNO E PRENDI IL PRIMO PUNTO"), bFirst ? TEXT("CONQUISTA") : TEXT("NUOVO FRONTE"), *CI.Name, *Planet(CI.Planet).Name), 8.f, true);
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: vado al campo dei %s, %s"), SideName(F), *At.ToCompactString());
		}
		D.Pick = -2;
	}
	if (D.DropT > 0.f)
	{
		D.DropT -= Dt;
		if (Me->IsDead() || FVector::DistSquared2D(Me->GetActorLocation(), D.DropAt) > FMath::Square(1500.0)) { D.DropT = 0.f; }   // si e' gia' mosso
		else if (Me->IsReady() && W->IsGeneratedAt(D.DropAt)) { D.DropT = 0.f; AEyeFrontDrop::Begin(Me, D.DropAt); }
	}
	if (!Me->IsDead() && D.Pick != -2 && Me->GetHealth() > 0.f) { D.Pick = -2; }
	// l'allerta e la fine
	if (D.Stage != S->Stage)
	{
		if (D.Stage >= 0 && S->Stage == Alert) { if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("ship_horn"), 0.9f, 0.8f); } }
		if (D.Stage == Alert && S->Stage == Pause)
		{
			if (AEyeTerraController* PC = Cast<AEyeTerraController>(Me->GetController())) { PC->Server_FrontScore(Me->GetKills() - D.KillsAt); }
			D.PodiumT = 2.5f;
			const bool bWon = S->Winner == F;
			AddHonor(bWon ? 200 : 75);
			if (bWon) { EyeReward::Show(Ctx, EyeReward::Epic, TEXT("VITTORIA!"), FString::Printf(TEXT("%s E' VOSTRO"), *Planet(CI.Planet).Name), SideColor(F), 200, TEXT("ONORE"), Me->GetActorLocation(), 300000); }
			else { Me->ShowMessage(FString::Printf(TEXT("%s E' DEI %s   +75 ONORE"), *Planet(CI.Planet).Name, SideName(S->Winner)), 8.f, true); }
		}
		if (S->Stage == Alert) { D.KillsAt = Me->GetKills(); }
		D.Stage = S->Stage;
	}
	if (D.PodiumT > 0.f && (D.PodiumT -= Dt) <= 0.f) { AEyeFrontPodium::Open(Me); }   // i migliori delle tre fazioni
	// gli eventi: cosa succede, e chi ha vinto
	if (D.EventSeen != S->Event)
	{
		if (D.EventSeen >= 0 && S->Event != NoEvent)
		{
			const TCHAR* Where = L->Points.IsValidIndex(S->EventPoint) ? *L->Points[S->EventPoint].Name : TEXT("");
			if (S->Event == Beast) { Me->ShowMessage(FString::Printf(TEXT("%s IN CITTA'! ABBATTETELO: RINFORZI ALLA FAZIONE CHE GLI FA PIU' MALE"), AEyeBeast::NameOf(S->EventKind)), 6.f, true); }
			else if (S->Event == MoonComing) { Me->ShowMessage(FString::Printf(TEXT("PEZZI DI LUNA STANNO CADENDO SU %s: VIA DI LI'!"), Where), 6.f, true); }
			else { Me->ShowMessage(FString::Printf(TEXT("%s E' DI NESSUNO: CHI LO PRENDE PER PRIMO HA I RINFORZI"), Where), 6.f, true); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("ship_horn"), 0.7f, S->Event == Beast ? 0.6f : 1.1f); }
		}
		D.EventSeen = S->Event;
	}
	if (D.EventEnds != S->EventN)
	{
		if (D.EventEnds >= 0 && S->EventWinner < 3)
		{
			const bool bWon = S->EventWinner == F;
			const int32 Got = !bWon ? 0 : (FVector::Dist2D(Me->GetActorLocation(), S->EventAt) < 30000.f ? 100 : 40);
			if (Got > 0) { AddHonor(Got); }
			if (bWon) { EyeReward::Show(Ctx, EyeReward::Great, TEXT("EVENTO VINTO"), TEXT("ARRIVANO I RINFORZI"), SideColor(F), Got, TEXT("ONORE"), S->EventAt); }
			else { Me->ShowMessage(FString::Printf(TEXT("I RINFORZI DELL'EVENTO VANNO AI %s"), SideName(S->EventWinner)), 6.f, true); }
		}
		D.EventEnds = S->EventN;
	}
	// un grado nuovo: la decorazione. Chi portava quella di prima mette subito la nuova, chi ne ha scelta un'altra la tiene
	if (const int32 Rk = Rank(); Rk != D.RankSeen)
	{
		if (D.RankSeen >= 0 && Rk > D.RankSeen)
		{
			int32 Packed = 0;
			GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Style"), Packed, GGameUserSettingsIni);
			FEyeStyle St = FEyeStyle::Unpack((uint32)Packed);
			if (St.V[FEyeStyle::Deco] == D.RankSeen)
			{
				St.V[FEyeStyle::Deco] = (uint8)Rk;
				GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Style"), (int32)St.Pack(), GGameUserSettingsIni);
				GConfig->Flush(false, GGameUserSettingsIni);
				Me->ReloadLook();
			}
			EyeReward::Show(Ctx, EyeReward::Epic, FString::Printf(TEXT("PROMOSSO: %s"), RankName(Rk)), TEXT("UN GRADO IN PIU' NELLA GUERRA"), FLinearColor(1.f, 0.78f, 0.25f));
			UE_LOG(LogTemp, Display, TEXT("EyeFrontline: promosso %s, porta %s"), RankName(Rk), FEyeStyle::Name(FEyeStyle::Deco, St.V[FEyeStyle::Deco], F));
		}
		D.RankSeen = Rk;
	}
	// un punto preso con me dentro: onore
	const bool bFresh = D.Owners.Num() != G->Num;
	if (bFresh) { D.Owners.Init(255, G->Num); }
	for (int32 i = 0; i < G->Num; ++i)
	{
		const uint8 Now = (uint8)PointOwner(Ctx, G->First + i);
		if (!bFresh && D.Owners[i] != Now && Now == F && S->Stage != Pause && !Me->IsDead() && L->Points[G->First + i].Contains(Me->GetActorLocation()))
		{
			AddHonor(50);
			EyeReward::Show(Ctx, EyeReward::Great, FString::Printf(TEXT("%s E' VOSTRO"), *L->Points[G->First + i].Name), GiftName(G->Gifts[i]), SideColor(F), 50, TEXT("ONORE"), L->Points[G->First + i].BarracksFeet(), G->First + i);
		}
		D.Owners[i] = Now;
	}
	// il campo degli altri scotta
	D.HurtT -= Dt;
	if (D.HurtT <= 0.f && !Me->IsDead())
	{
		D.HurtT = 1.f;
		for (int32 s = 0; s < 3; ++s)
		{
			if (s == F || FVector::Dist2D(Me->GetActorLocation(), G->Camp[s]) > CampRadius) { continue; }
			Me->ShowMessage(FString::Printf(TEXT("IL CAMPO DEI %s NON SI PRENDE: VAI VIA"), SideName(s)), 1.5f, true);
			Me->TakeDamage(70.f, FDamageEvent(), nullptr, nullptr);
		}
	}
	TrenchLocal(Ctx, Me);
	EyeSquad::Tick(Ctx, Me, Dt);
	// i fasci di luce sui tre campi
	for (int32 s = 0; s < 3; ++s)
	{
		UStaticMeshComponent* B = D.Beam[s].Get();
		if (!B)
		{
			B = NewObject<UStaticMeshComponent>(War);
			B->SetupAttachment(War->GetRootComponent());
			B->SetStaticMesh(EyeAssets::Shape(TEXT("Cylinder")));
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Faro")), War);
			M->SetVectorParameterValue(TEXT("Colore"), SideColor(s));
			M->SetScalarParameterValue(TEXT("Alto"), 1200.f);
			M->SetScalarParameterValue(TEXT("Forza"), 0.9f);
			B->SetMaterial(0, M);
			B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetCastShadow(false);
			B->bNeverDistanceCull = true;
			B->SetVisibleInRayTracing(false);
			B->RegisterComponent();
			D.Beam[s] = B;
		}
		B->SetWorldLocationAndRotation(G->Camp[s] + FVector(0.f, 0.f, 600.f), FRotator::ZeroRotator);
		B->SetWorldScale3D(FVector(2.f, 2.f, 12.f));
		B->SetVisibility(FVector::DistSquared2D(Me->GetActorLocation(), G->Camp[s]) > FMath::Square(4500.f));   // da vicino riempirebbe lo schermo
	}
}
