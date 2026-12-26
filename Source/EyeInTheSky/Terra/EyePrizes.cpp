// EYE IN THE SKY - (Claude di Simo) GLI OBIETTIVI UNICI DEI PIANETI: uno su ognuno dei sette pianeti di battaglia (PIANETI.md).
//
// Si prende in tre passi: tre COMANDI attorno alla costruzione (stare li' otto secondi coi nemici lontani). Ogni comando acceso chiama
// un'ondata di difensori; accesi tutti e tre, via gli ultimi nemici e l'obiettivo e' della fazione, col suo premio. Lo stato sta nei luoghi
// della conquista (FEyeNetPost, Kind Prize, Lit = i comandi accesi): decide chi ospita, arriva a tutti, si salva con la guerra.
#include "Terra/EyePrizes.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr float NodeSeconds = 8.f;
	constexpr float Clear = 1300.f;      // i nemici vivi piu' vicini di cosi' al comando fermano il lavoro

	struct FInfo { const TCHAR* Name; const TCHAR* Gift; const TCHAR* Verb; const TCHAR* Node[3]; EEyeEnemyKind Foe, Chief; FLinearColor Color; };
	const FInfo Infos[EyePrizes::Num] = {
		{ TEXT("LA FABBRICA PERDUTA"), TEXT("CARRI A META' PREZZO E MUNIZIONI PER VOI A OGNI TURNO"), TEXT("STATE RIACCENDENDO"), { TEXT("LA CALDAIA"), TEXT("LA CORRENTE"), TEXT("LA CATENA") }, EEyeEnemyKind::Spider, EEyeEnemyKind::Brute, FLinearColor(1.f, 0.25f, 0.08f) },
		{ TEXT("LE TORRI DI GAS"), TEXT("CARBURANTE: +60 RISORSE A TURNO E L'HANGAR"), TEXT("STATE APRENDO"), { TEXT("LA PRIMA TORRE"), TEXT("LA SECONDA TORRE"), TEXT("LA TERZA TORRE") }, EEyeEnemyKind::Raider, EEyeEnemyKind::Brute, FLinearColor(0.3f, 1.f, 0.25f) },
		{ TEXT("I CRISTALLI DI ENERGIA"), TEXT("L'ENERGIA DEI POTERI TORNA MOLTO PIU' IN FRETTA"), TEXT("STATE CARICANDO"), { TEXT("LA PRIMA TRIVELLA"), TEXT("LA SECONDA TRIVELLA"), TEXT("LA TERZA TRIVELLA") }, EEyeEnemyKind::Bandit, EEyeEnemyKind::Brute, FLinearColor(0.2f, 0.75f, 1.f) },
		{ TEXT("IL PORTO DEI RIFORNIMENTI"), TEXT("ROTTE APERTE: +90 RISORSE A TURNO E L'OSPEDALE"), TEXT("STATE APRENDO"), { TEXT("IL FARO DI ATTERRAGGIO"), TEXT("LA DOGANA"), TEXT("I MAGAZZINI") }, EEyeEnemyKind::Cutter, EEyeEnemyKind::Brute, FLinearColor(1.f, 0.8f, 0.15f) },
		{ TEXT("IL CUORE DEL VULCANO"), TEXT("LE VOSTRE ARMI FANNO IL 20% DI DANNO IN PIU'"), TEXT("STATE LIBERANDO"), { TEXT("LA PRIMA CATENA"), TEXT("LA SECONDA CATENA"), TEXT("LA TERZA CATENA") }, EEyeEnemyKind::Raider, EEyeEnemyKind::Brute, FLinearColor(1.f, 0.3f, 0.03f) },
		{ TEXT("IL TEMPIO DELL'OCCHIO"), TEXT("L'OCCHIO VI MOSTRA I NEMICI OGNI MINUTO, E IL RADAR"), TEXT("STATE SVEGLIANDO"), { TEXT("L'OCCHIO DEL SOLE"), TEXT("L'OCCHIO DELLA LUNA"), TEXT("L'OCCHIO DEL VUOTO") }, EEyeEnemyKind::Bandit, EEyeEnemyKind::Brute, FLinearColor(1.f, 0.7f, 0.2f) },
		{ TEXT("IL RISVEGLIO"), TEXT("CIO' CHE DORME E' VOSTRO: +120 ARMATE A TURNO, E COLPISCE LE CITTA' NEMICHE DI ABISSO"), TEXT("STATE ROMPENDO"), { TEXT("IL PRIMO SIGILLO"), TEXT("IL SECONDO SIGILLO"), TEXT("IL TERZO SIGILLO") }, EEyeEnemyKind::Spider, EEyeEnemyKind::Brute, FLinearColor(0.2f, 1.f, 0.8f) } };

	const FEyeNetConquest* State(const UObject* Ctx)
	{
		const AEyeNetState* NS = AEyeNetState::Get(Ctx);
		return NS ? &NS->Conquest : nullptr;
	}
	const FEyeNetPost* PostOf(const UObject* Ctx, uint64 Id)
	{
		const FEyeNetConquest* S = State(Ctx);
		return S ? S->Posts.FindByPredicate([Id](const FEyeNetPost& X) { return X.Id == (int64)Id; }) : nullptr;
	}

	/** L'obiettivo del pianeta dove sta questo punto. */
	bool PrizeOn(const UObject* Ctx, const FVector& At, FPlace& Out)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		return W && W->GetGen().PrizeOf(PlanetAtWorld(At.X), Out);
	}
	bool Inside(const FPlace& P, const FVector& At, float More = 600.f)
	{
		return FVector2D::Distance(FVector2D(At), FVector2D(P.Center) * VoxelSize) < P.Radius * VoxelSize + More && FMath::Abs(At.Z - P.Ground * VoxelSize) < 5000.f;
	}
	int32 Hostiles(const UWorld* World, const FVector& At, float R, int32 F)
	{
		int32 N = 0;
		for (TActorIterator<AEyeTerraEnemy> It(World); It; ++It)
		{
			N += !It->IsDead() && It->IsHostile() && It->GetTeam() != EyeTeam::FactionFirst + F && FVector::Dist2D(It->GetActorLocation(), At) < R && FMath::Abs(It->GetActorLocation().Z - At.Z) < 3000.f ? 1 : 0;
		}
		return N;
	}
	/** Il comando spento a cui sta lavorando questo punto (-1 nessuno). */
	int32 NodeHere(const FPlace& P, const FVector& At, uint8 Lit)
	{
		for (int32 k = 0; k < 3; ++k) { if (!(Lit & (1 << k)) && FVector::Dist2D(EyePrizes::NodeAt(P, k), At) < EyePrizes::NodeRange && FMath::Abs(At.Z - P.Ground * VoxelSize) < 400.f) { return k; } }
		return -1;
	}
}

const TCHAR* EyePrizes::Title(int32 i) { return i >= 0 && i < Num ? Infos[i].Name : TEXT(""); }
const TCHAR* EyePrizes::GiftText(int32 i) { return i >= 0 && i < Num ? Infos[i].Gift : TEXT(""); }
FVector EyePrizes::NodeAt(const FPlace& P, int32 K)
{
	const FIntPoint N = P.Center + PrizeNode(K);
	return FVector(N.X * VoxelSize + 25.f, N.Y * VoxelSize + 25.f, P.Ground * VoxelSize);
}
bool EyePrizes::Has(const UObject* Ctx, int32 Side, int32 Prize)
{
	const FEyeNetConquest* S = State(Ctx);
	return S && S->Perks.IsValidIndex(Side) && (S->Perks[Side] & (1 << (PerkShift + Prize))) != 0;
}
int32 EyePrizes::ArmiesOf(const UObject* Ctx, int32 Side) { return Has(Ctx, Side, Awakening) ? 120 : 0; }
int32 EyePrizes::GoodsOf(const UObject* Ctx, int32 Side) { return (Has(Ctx, Side, GasTowers) ? 60 : 0) + (Has(Ctx, Side, Port) ? 90 : 0); }
int32 EyePrizes::PerksOf(const UObject* Ctx, int32 Side)
{
	using EyeConquest::EBonus;
	int32 Out = 0;
	const FEyeNetConquest* S = State(Ctx);
	if (!S) { return 0; }
	for (const FEyeNetPost& X : S->Posts)
	{
		const int32 i = X.Owner == Side ? PrizeIndex(PlanetOfPlace((uint64)X.Id)) : -1;
		if (i < 0) { continue; }
		Out |= 1 << (PerkShift + i);
		if (i == Factory) { Out |= 1 << (int32)EBonus::Factory; }
		if (i == GasTowers) { Out |= 1 << (int32)EBonus::Hangar; }
		if (i == Port) { Out |= 1 << (int32)EBonus::Hospital; }
		if (i == Temple) { Out |= 1 << (int32)EBonus::Radar; }
	}
	return Out;
}

// ----------------------------------------------------------------------
// La conquista (chi ospita)
// ----------------------------------------------------------------------
void AEyeWar::PrizeWave(const FPlace& P, int32 Node, int32 Count, int32 Lord)
{
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!D || !W || P.BaseIndex >= EyePrizes::Num) { return; }
	const FInfo& I = Infos[P.BaseIndex];
	const FVector N = EyePrizes::NodeAt(P, Node), C = AEyeTerraPlaces::PlaceLocation(P);
	const FVector Out = (N - C).GetSafeNormal2D();
	for (int32 k = 0; k < Count; ++k)
	{
		// arrivano da fuori, a ventaglio
		const FVector Dir = Out.RotateAngleAxis((k - (Count - 1) * 0.5f) * 26.f, FVector::UpVector);
		FVector At = N + Dir * FMath::FRandRange(1500.f, 2100.f);
		At.Z = W->GroundNear(At + FVector(0, 0, 200.f), 500.f) + 4.f;
		AEyeTerraEnemy* E = D->SpawnEnemy(k == 0 && Node == 2 ? I.Chief : I.Foe, At);
		if (!E) { continue; }
		E->PlaceId = P.Id;
		if (Lord >= 0 && Lord < 3) { E->MakeSoldier(Lord, false); } else { E->SetTeam(EyeTeam::Bandits, true); }
		E->SetHome(N, 1500.f);
		E->Alert(N);
	}
}

void AEyeWar::UpdatePrizes(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& All, float Dt)
{
	TSet<int64> Busy, Seen;
	for (AEyeSurvivor* Me : All)
	{
		FPlace P;
		if (!Me || Me->IsDead() || !PrizeOn(this, Me->GetActorLocation(), P)) { continue; }
		const FVector At = Me->GetActorLocation();
		const int32 F = Me->GetFaction();
		Seen.Add((int64)P.Id);
		if (!Inside(P, At) || Busy.Contains((int64)P.Id)) { continue; }
		const FEyeNetPost* Old = PostOf(this, P.Id);
		if (Old && Old->Owner == F) { continue; }
		const uint8 Was = Old && Old->Capper == F ? Old->Lit : 0;
		const int32 Node = NodeHere(P, At, Was);
		const bool bLast = Was == 7;
		if ((Node < 0 && !bLast) || (Node >= 0 && Hostiles(GetWorld(), EyePrizes::NodeAt(P, Node), Clear, F) > 0)) { continue; }
		FEyeNetPost* X = S.Posts.FindByPredicate([&P](const FEyeNetPost& Y) { return Y.Id == (int64)P.Id; });
		if (!X) { X = &S.Posts.AddDefaulted_GetRef(); X->Id = (int64)P.Id; X->Kind = (uint8)EyePosts::Prize; }
		if (X->Capper != F) { X->Capper = (uint8)F; X->Progress = 0; X->Lit = 0; }
		Busy.Add((int64)P.Id);
		if (bLast)
		{
			// tutto acceso: basta liberare il posto
			if (Hostiles(GetWorld(), AEyeTerraPlaces::PlaceLocation(P), P.Radius * VoxelSize + 300.f, F) == 0) { TakePost(S, P, F, false); }
			continue;
		}
		X->Progress = (uint8)FMath::Min(100, X->Progress + FMath::CeilToInt(100.f * Dt / NodeSeconds));
		if (X->Progress < 100) { continue; }
		X->Progress = 0;
		X->Lit |= 1 << Node;
		const int32 N = FMath::CountBits((uint64)X->Lit);
		const FInfo& I = Infos[P.BaseIndex];
		Announce(FString::Printf(TEXT("%s: %s (%d DI 3). ARRIVANO I DIFENSORI"), I.Name, I.Node[Node], N), At, 60000.f);
		UE_LOG(LogTemp, Display, TEXT("EyePrizes: %s, comando %d acceso (%d di 3) dai %s"), I.Name, Node, N, EyeConquest::SideName(F));
		PrizeWave(P, N - 1 == 2 ? 2 : Node, 2 + N, X->Owner);
	}
	for (FEyeNetPost& X : S.Posts)
	{
		if (X.Kind != EyePosts::Prize || X.Capper == 255 || Busy.Contains(X.Id)) { continue; }
		X.Progress = X.Progress > 10 ? X.Progress - 10 : 0;
		if (!Seen.Contains(X.Id)) { X.Capper = 255; X.Progress = 0; X.Lit = 0; }   // se ne sono andati tutti dal pianeta: si ricomincia
	}
}

/** A ogni turno: quello che gli obiettivi danno a chi li tiene, e le fazioni senza giocatori che si prendono quelli liberi. */
void AEyeWar::PrizeTurn(FEyeNetConquest& S, const TArray<AEyeSurvivor*>& All)
{
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W) { return; }
	for (int32 F = 0; F < 3; ++F)
	{
		if (EyePrizes::Has(this, F, EyePrizes::Factory))
		{
			if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
			{
				for (AEyeSurvivor* P : All) { if (P && !P->IsDead() && P->GetFaction() == F) { for (int32 k = 0; k < 3; ++k) { D->SpawnPickup(P->GetActorLocation() + FRotator(0.f, k * 120.f, 0.f).Vector() * 130.f + FVector(0, 0, 60.f), k); } } }
			}
		}
		if (EyePrizes::Has(this, F, EyePrizes::Awakening) && L->PlanetCities.IsValidIndex(9))
		{
			// la cosa che dorme allunga un tentacolo su una citta' nemica
			TArray<int32> Foes;
			for (int32 c : L->PlanetCities[9]) { if (const int32 G = EyeConquest::CityGovernor(this, c); G != F && G < 3) { Foes.Add(c); } }
			if (Foes.Num())
			{
				const int32 c = Foes[FMath::RandHelper(Foes.Num())];
				uint16& Men = S.Garrison[c * EyeConquest::Sides + EyeConquest::CityGovernor(this, c)];
				Men = (uint16)(Men * 85 / 100);
				Announce(FString::Printf(TEXT("QUALCOSA ESCE DAL MARE E COLPISCE %s"), *L->Cities[c].Name));
			}
		}
	}
	for (int32 Pl = 0; Pl < SystemCount; ++Pl)
	{
		FPlace P;
		if (PrizeIndex(Pl) < 0 || FMath::FRand() > 0.06f || !W->GetGen().PrizeOf(Pl, P)) { continue; }
		const FEyeNetPost* X = PostOf(this, P.Id);
		if (X && (X->Owner < 3 || X->Capper < 3)) { continue; }
		const int32 F = FMath::RandHelper(3);
		if (All.ContainsByPredicate([F, Pl](const AEyeSurvivor* A) { return A && (A->GetFaction() == F || PlanetAtWorld(A->GetActorLocation().X) == Pl); })) { continue; }
		const bool bHere = L->PlanetCities.IsValidIndex(Pl) && L->PlanetCities[Pl].ContainsByPredicate([this, F](int32 c) { return EyeConquest::CityGovernor(this, c) == F; });
		if (bHere) { TakePost(S, P, F, false); }
	}
}

// ----------------------------------------------------------------------
// Chi gioca: il riquadro, i segni, le luci
// ----------------------------------------------------------------------
void EyePrizes::Panel(const AEyeSurvivor* Me, const FPlace& P, FString& Line, float& Progress)
{
	const FInfo& I = Infos[P.BaseIndex];
	const FEyeNetPost* X = PostOf(Me, P.Id);
	const int32 F = Me->GetFaction();
	const uint8 Lit = X && X->Capper == F ? X->Lit : 0;
	const int32 N = FMath::CountBits((uint64)Lit);
	Progress = -1.f;
	if (X && X->Owner == F) { Line = FString::Printf(TEXT("VOSTRO: %s"), I.Gift); return; }
	Progress = (N + (X && X->Capper == F ? X->Progress / 100.f : 0.f)) / 3.f;
	if (N == 3) { Line = FString::Printf(TEXT("ULTIMO SFORZO: RESTANO %d NEMICI"), Hostiles(Me->GetWorld(), AEyeTerraPlaces::PlaceLocation(P), P.Radius * VoxelSize + 300.f, F)); return; }
	const int32 Node = NodeHere(P, Me->GetActorLocation(), Lit);
	if (Node < 0) { Line = FString::Printf(TEXT("VAI AI COMANDI ROSSI (%d DI 3). PREMIO: %s"), N, I.Gift); return; }
	const int32 Bad = Hostiles(Me->GetWorld(), NodeAt(P, Node), Clear, F);
	Line = Bad > 0 ? FString::Printf(TEXT("%s: PRIMA VIA I %d NEMICI QUI ATTORNO"), I.Node[Node], Bad) : FString::Printf(TEXT("RESTA QUI: %s %s"), I.Verb, I.Node[Node]);
}

void EyePrizes::Marks(const AEyeSurvivor* Me, TArray<FMark>& Out)
{
	FPlace P;
	if (!Me || !EyeConquest::IsRunning(Me) || !PrizeOn(Me, Me->GetActorLocation(), P)) { return; }
	const FEyeNetPost* X = PostOf(Me, P.Id);
	const int32 F = Me->GetFaction();
	if (X && X->Owner == F) { return; }
	const FVector C = AEyeTerraPlaces::PlaceLocation(P), At = Me->GetActorLocation();
	const float D = FVector::Dist2D(At, C);
	const FInfo& I = Infos[P.BaseIndex];
	if (D > 120000.f || FMath::Abs(At.Z - C.Z) > 60000.f) { return; }
	if (!Inside(P, At, 2500.f)) { Out.Add({ C + FVector(0, 0, 2200.f), I.Name, I.Color }); return; }
	const uint8 Lit = X && X->Capper == F ? X->Lit : 0;
	for (int32 k = 0; k < 3; ++k) { if (!(Lit & (1 << k))) { Out.Add({ NodeAt(P, k) + FVector(0, 0, 260.f), I.Node[k], FLinearColor(1.f, 0.3f, 0.2f) }); } }
}

AEyePrizeLights::AEyePrizeLights()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AEyePrizeLights::Shape(const TCHAR* Name, const FVector& At, const FVector& Size, const FRotator& Rot)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(RootComponent);
	EyeAssets::PutShape(M, Name);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	M->SetRelativeLocationAndRotation(At, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataFloat(4, 0.4f);
	M->SetCustomPrimitiveDataFloat(5, 0.f);
	M->RegisterComponent();
	return M;
}

void AEyePrizeLights::Paint(UStaticMeshComponent* M, const FLinearColor& C, float Em) { if (M) { M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em)); } }

void AEyePrizeLights::Build(const FPlace& P, int32 Prize)
{
	PlaceId = P.Id;
	const FVector C = AEyeTerraPlaces::PlaceLocation(P);
	SetActorLocation(C);
	for (int32 k = 0; k < 3; ++k)
	{
		const FVector N = EyePrizes::NodeAt(P, k) - C;
		Orbs.Add(Shape(TEXT("Sphere"), N + FVector(0, 0, 235.f), FVector(70.f), FRotator::ZeroRotator));
		Beams.Add(Shape(TEXT("Cylinder"), N + FVector(0, 0, 600.f), FVector(9.f, 9.f, 600.f), FRotator::ZeroRotator));
	}
	// il simbolo in alto: un anello di otto tacche che gira
	static const float Tall[EyePrizes::Num] = { 1500.f, 1500.f, 3300.f, 2500.f, 3000.f, 3300.f, 1900.f };
	for (int32 k = 0; k < 8; ++k)
	{
		const FRotator R(0.f, k * 45.f, 0.f);
		Sign.Add(Shape(TEXT("Cube"), FVector(0, 0, Tall[FMath::Clamp(Prize, 0, EyePrizes::Num - 1)]) + R.Vector() * 520.f, FVector(50.f, 210.f, 50.f), R));
	}
}

void AEyePrizeLights::Tick(float Dt)
{
	Super::Tick(Dt);
	Time += Dt;
	for (int32 k = 0; k < Sign.Num(); ++k)
	{
		const FRotator R(0.f, k * 45.f + Time * 14.f, 0.f);
		const float Z = Sign[k]->GetRelativeLocation().Z;
		Sign[k]->SetRelativeLocationAndRotation(FVector(0, 0, Z) + R.Vector() * 520.f, R);
	}
	const FEyeNetPost* X = PostOf(this, PlaceId);
	const bool bOwned = X && X->Owner < 3;
	for (int32 k = 0; k < Orbs.Num(); ++k) { Orbs[k]->SetRelativeScale3D(FVector(0.7f + 0.08f * FMath::Sin(Time * 2.6f + k * 2.f))); }
	if ((Next -= Dt) > 0.f) { return; }
	Next = 0.3f;
	const FLinearColor Red(1.f, 0.08f, 0.03f);
	const FLinearColor Mine = X && X->Capper < 3 ? EyeConquest::SideColor(X->Capper) : Red, Lord = bOwned ? EyeConquest::SideColor(X->Owner) : FLinearColor(0.35f, 0.33f, 0.3f);
	for (int32 k = 0; k < Orbs.Num(); ++k)
	{
		const bool bLit = X && X->Capper < 3 && (X->Lit & (1 << k));
		const FLinearColor C = bLit ? Mine : (bOwned ? Lord : Red);
		Paint(Orbs[k], C, 0.9f);
		Paint(Beams[k], C, 0.8f);
		Beams[k]->SetVisibility(bLit || !bOwned);
	}
	for (UStaticMeshComponent* M : Sign) { Paint(M, Lord, bOwned ? 0.8f : 0.f); }
}

void EyePrizes::Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static TWeakObjectPtr<AEyePrizeLights> Lights;
	static float Look = 0.f, Vision = 0.f;
	if (!Me || !Me->IsReady()) { return; }
	if ((Look -= Dt) <= 0.f)
	{
		Look = 1.f;
		FPlace P;
		const FVector At = Me->GetActorLocation();
		const bool bNear = PrizeOn(Ctx, At, P) && FVector::Dist(AEyeTerraPlaces::PlaceLocation(P), At) < 90000.f;
		if (Lights.IsValid() && (!bNear || Lights->PlaceId != P.Id)) { Lights->Destroy(); Lights = nullptr; }
		if (bNear && !Lights.IsValid())
		{
			Lights = Me->GetWorld()->SpawnActor<AEyePrizeLights>();
			if (Lights.IsValid()) { Lights->Build(P, P.BaseIndex); }
		}
	}
	// il Tempio: ogni minuto l'Occhio guarda per chi lo tiene
	if (Has(Ctx, Me->GetFaction(), Temple) && !Me->IsDead())
	{
		if ((Vision -= Dt) <= 0.f) { Vision = 60.f; Me->SeeThrough(10.f); Me->ShowMessage(TEXT("L'OCCHIO DEL TEMPIO GUARDA PER VOI"), 2.5f); }
	}
	else { Vision = 3.f; }
}

// ----------------------------------------------------------------------
// Prove
// ----------------------------------------------------------------------
void EyePrizes::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, Say = 0.f;
	static int32 Step = 0, Node = 0;
	static const int32 Which = [] { int32 N = 0; FParse::Value(FCommandLine::Get(), TEXT("EyePremio="), N); return FMath::Clamp(N, 0, Num - 1); }();
	static const bool bDuo = FParse::Param(FCommandLine::Get(), TEXT("EyePremiDuo"));
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W || !Me->IsReady()) { return; }
	const bool bClient = EyeNet::IsClient(Ctx);
	const bool bWatch = bDuo && !bClient;   // in due: chi entra prende l'obiettivo, chi ospita guarda
	int32 Pl = 0;
	while (PrizeIndex(Pl) != Which) { ++Pl; }
	FPlace P;
	if (!W->GetGen().PrizeOf(Pl, P)) { if (Step == 0) { UE_LOG(LogTemp, Error, TEXT("EyePremiTest: nessun posto sul pianeta %d"), Pl); Step = 99; FPlatformMisc::RequestExit(false); } return; }
	T += Dt;
	Me->bGodMode = true;
	const FVector C = AEyeTerraPlaces::PlaceLocation(P);
	const FEyeNetPost* X = PostOf(Ctx, P.Id);
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Premio%d_%s%s.png"), Which, bWatch ? TEXT("ospite_") : TEXT(""), N), true, false); };
	auto Stand = [&](const FVector& At, float Pitch) { Me->Teleport(At); const FRotator R = (C - At).Rotation(); Me->SetView(R.Yaw, Pitch); };
	if ((Say -= Dt) <= 0.f)
	{
		Say = 5.f;
		FString A, B; float Pr = 0.f; int32 O = -1;
		const bool b = EyePosts::GetPanel(Me, A, B, Pr, O);
		UE_LOG(LogTemp, Display, TEXT("EyePremiTest %s: passo %d comando %d; stato owner %d capper %d accesi %d progresso %d; [%s | %s | %.2f]; perks %d"), bWatch ? TEXT("OSPITE") : TEXT("GIOCO"), Step, Node, X ? X->Owner : -1, X ? X->Capper : -1, X ? X->Lit : 0, X ? X->Progress : 0, b ? *A : TEXT("-"), b ? *B : TEXT("-"), Pr, State(Ctx) && State(Ctx)->Perks.IsValidIndex(Me->GetFaction()) ? State(Ctx)->Perks[Me->GetFaction()] : 0);
	}
	auto Go = [&](int32 S) { Step = S; T = 0.f; };
	switch (Step)
	{
	case 0:
		if (T < 6.f) { return; }
		UE_LOG(LogTemp, Display, TEXT("EyePremiTest: %s su %s a %d %d quota %d, dal centro %.0f m"), Title(Which), *Planet(Pl).Name, P.Center.X, P.Center.Y, P.Ground, FVector2D(C.X - PlanetCenterX(Pl), C.Y).Size() / 100.f);
		Stand(C + FVector(-6200.f, 2600.f, 300.f), 8.f);
		Go(1);
		break;
	case 1:
		// si aspetta che il posto ci sia tutto
		if (T < (bDuo ? 14.f : 9.f) || !W->IsGeneratedAt(C) || !W->IsGeneratedAt(NodeAt(P, 2))) { return; }
		{ FVector At = C + FVector(-5200.f, 2200.f, 0.f); At.Z = W->GroundZ(At) + 10.f; Stand(At, 10.f); }
		Go(bWatch ? 8 : 2);
		break;
	case 2: Stand(C + FVector(-4700.f, 2300.f, 2900.f), -14.f); if (T > 2.5f) { Shot(TEXT("fuori")); Go(3); } break;
	case 3:
		if (T < 0.5f) { return; }
		if (T < 1.f) { Stand(NodeAt(P, Node) + (NodeAt(P, Node) - C).GetSafeNormal2D() * 260.f + FVector(0, 0, 20.f), 4.f); }
		// via chi c'e' attorno, come farebbe un giocatore
		for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It)
		{
			if (T > 3.f && !It->IsDead() && It->IsHostile() && FVector::Dist2D(It->GetActorLocation(), C) < P.Radius * VoxelSize + 800.f && FMath::FRand() < Dt * 2.f) { It->TakeDamage(400.f, FDamageEvent(), nullptr, Me); }
		}
		if (T > 5.f && T - Dt <= 5.f) { Shot(*FString::Printf(TEXT("comando%d"), Node)); }
		if (X && X->Owner == Me->GetFaction()) { UE_LOG(LogTemp, Display, TEXT("EyePremiTest: PRESO in %.0f s, premio %d, armate %d risorse %d"), T, Has(Ctx, Me->GetFaction(), Which), ArmiesOf(Ctx, Me->GetFaction()), GoodsOf(Ctx, Me->GetFaction())); Go(5); return; }
		if (X && Node < 3 && (X->Lit & (1 << Node))) { Node = FMath::Min(2, Node + 1); if (X->Lit != 7) { T = 0.f; } }
		if (T > 45.f) { UE_LOG(LogTemp, Error, TEXT("EyePremiTest: FERMO al comando %d"), Node); Go(5); }
		break;
	case 5: if (T > 2.f) { FVector At = C + FVector(4300.f, -3600.f, 0.f); At.Z = W->GroundZ(At) + 10.f; Stand(At, 14.f); Go(6); } break;
	case 6: Stand(C + FVector(3600.f, -3900.f, 2200.f), -9.f); if (T > 3.f) { Shot(TEXT("preso")); Go(7); } break;
	case 7: if (T > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyePremiTest: FINITO, premio attivo %d"), Has(Ctx, Me->GetFaction(), Which)); FPlatformMisc::RequestExit(false); Go(9); } break;
	case 8: if (X && X->Lit == 1 && Node == 0) { Node = 1; Shot(TEXT("uno")); } if (X && X->Owner < 3 && Node < 2) { Node = 2; UE_LOG(LogTemp, Display, TEXT("EyePremiTest OSPITE: preso dai %d"), X->Owner); T = 0.f; } if (Node == 2 && T > 3.f) { Node = 3; Shot(TEXT("preso")); } break;
	default: break;
	}
}
