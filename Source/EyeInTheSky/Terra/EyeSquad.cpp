// EYE IN THE SKY - (Claude di Simo) le squadre della Conquista: le regole sono in Terra/EyeSquad.h.
#include "Terra/EyeSquad.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	/** Quanto resta un richiamo; l'ordine del capo su un punto dura di piu'. */
	constexpr float GoLife = 15.f, FoeLife = 7.f, OrderLife = 240.f;
	constexpr float HoldTime = 0.2f;

	struct FSeen { uint8 N = 0; float Age = 0.f; };
	struct FSquadLocal
	{
		TWeakObjectPtr<UWorld> World;
		int32 Squad = -1, Side = -1;
		float Wait = 3.f, CheckT = 0.f, Hold = -1.f, Cool = 0.f;
		uint8 Kind = 0, N = 0;
		FVector At = FVector::ZeroVector;
		TMap<int32, FSeen> Seen;
		/** L'ordine che si sta eseguendo, e di chi era il punto. */
		int32 Order = -1, OrderOwner = -1;
	};
	FSquadLocal& Local(const UObject* Ctx)
	{
		static FSquadLocal D;
		if (D.World.Get() != Ctx->GetWorld()) { D = FSquadLocal(); D.World = Ctx->GetWorld(); }
		return D;
	}

	int32 PointAt(const UObject* Ctx, const FVector& At)
	{
		const EyeFrontline::FGraph* G = EyeFrontline::GraphOf(Ctx, EyeFrontline::CityFor(Ctx, At));
		const FLayout* L = EyeConquest::Get(Ctx);
		for (int32 i = 0; G && L && i < G->Num; ++i)
		{
			if (L->Points[G->First + i].Contains(At) || FVector::Dist2D(L->Points[G->First + i].BarracksFeet(), At) < 300.f) { return G->First + i; }
		}
		return -1;
	}

	/** Quanti ce ne sono in ogni squadra della mia fazione (senza di me). */
	void Sizes(const AEyeSurvivor* Me, int32 (&Out)[EyeSquad::Count])
	{
		for (int32& V : Out) { V = 0; }
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(Me, All);
		for (const AEyeSurvivor* P : All)
		{
			const int32 Q = P != Me && P->GetFaction() == Me->GetFaction() ? EyeSquad::Of(P) : -1;
			if (Q >= 0) { ++Out[Q]; }
		}
	}

	void PingOf(const AEyeSurvivor* P, uint8& Kind, uint8& N, FVector& At)
	{
		if (P->IsRemoteCopy()) { const FEyeNetPose& Q = P->GetPose(); Kind = Q.PingKind; N = Q.PingN; At = Q.PingAt; }
		else { const FSquadLocal& D = Local(P); Kind = D.Kind; N = D.N; At = D.At; }
	}

	float LifeOf(uint8 Kind, bool bLeader)
	{
		if (Kind == EyeSquad::Foe) { return FoeLife; }
		return bLeader && Kind >= EyeSquad::Take ? OrderLife : GoLife;
	}
}

const TCHAR* EyeSquad::Name(int32 Squad)
{
	static const TCHAR* Names[Count] = { TEXT("ALFA"), TEXT("BRAVO"), TEXT("CHARLIE"), TEXT("DELTA") };
	return Squad >= 0 && Squad < Count ? Names[Squad] : TEXT("-");
}

int32 EyeSquad::Of(const AEyeSurvivor* P)
{
	if (!P) { return -1; }
	const int32 Q = P->IsRemoteCopy() ? (int32)P->GetPose().Squad - 1 : Local(P).Squad;
	return Q >= 0 && Q < Count ? Q : -1;
}

int32 EyeSquad::IdOf(const AEyeSurvivor* P)
{
	return P && P->GetPlayerState() ? P->GetPlayerState()->GetPlayerId() : 0;
}

AEyeSurvivor* EyeSquad::ById(const UObject* Ctx, int32 Id)
{
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(Ctx, All);
	for (AEyeSurvivor* P : All) { if (P->GetPlayerState() && IdOf(P) == Id) { return P; } }
	return nullptr;
}

bool EyeSquad::IsMate(const AEyeSurvivor* A, const AEyeSurvivor* B)
{
	return A && B && A != B && A->GetFaction() == B->GetFaction() && Of(A) >= 0 && Of(A) == Of(B);
}

void EyeSquad::Members(const AEyeSurvivor* P, TArray<AEyeSurvivor*>& Out)
{
	Out.Reset();
	if (Of(P) < 0) { return; }
	EyeNet::Survivors(P, Out);
	Out.RemoveAll([P](const AEyeSurvivor* Q) { return Q != P && !IsMate(P, Q); });
	Out.Sort([](const AEyeSurvivor& A, const AEyeSurvivor& B) { return IdOf(&A) < IdOf(&B); });
}

void EyeSquad::Change(AEyeSurvivor* Me, int32 Step)
{
	FSquadLocal& D = Local(Me);
	if (D.Squad < 0) { return; }
	int32 Have[Count];
	Sizes(Me, Have);
	for (int32 k = 1; k < Count; ++k)
	{
		const int32 Q = (D.Squad + Step * k + Count * 4) % Count;
		if (Have[Q] >= Size) { continue; }
		D.Squad = Q;
		D.Kind = None;
		D.Seen.Reset();
		return;
	}
}

void EyeSquad::Pings(const AEyeSurvivor* Me, TArray<FPing>& Out)
{
	Out.Reset();
	TArray<AEyeSurvivor*> All;
	Members(Me, All);
	const FSquadLocal& D = Local(Me);
	for (int32 i = 0; i < All.Num(); ++i)
	{
		FPing X;
		uint8 N = 0;
		PingOf(All[i], X.Kind, N, X.At);
		const FSeen* S = D.Seen.Find(IdOf(All[i]));
		if (X.Kind == None || !S || S->N != N) { continue; }
		X.bLeader = i == 0;
		X.bMine = All[i] == Me;
		X.Age = S->Age;
		if (X.Age > LifeOf(X.Kind, X.bLeader)) { continue; }
		X.Who = EyeNet::NameOf(All[i]);
		if (X.Kind >= Take)
		{
			X.Point = PointAt(Me, X.At);
			// il segno segue la verita': un punto preso si difende, uno perso si riprende
			if (X.Point >= 0) { X.Kind = PointOwner(Me, X.Point) == Me->GetFaction() ? Defend : Take; }
		}
		Out.Add(X);
	}
}

int32 EyeSquad::OrderPoint(const AEyeSurvivor* Me, bool& bDefend)
{
	TArray<FPing> All;
	Pings(Me, All);
	for (const FPing& X : All)
	{
		if (!X.bLeader || X.Point < 0) { continue; }
		bDefend = X.Kind == Defend;
		if (bDefend || EyeFrontline::CanTake(Me, X.Point, Me->GetFaction())) { return X.Point; }
	}
	return -1;
}

bool EyeSquad::CanJoin(const AEyeSurvivor* Me, const AEyeSurvivor* Mate)
{
	if (!IsMate(Me, Mate) || Mate->IsDead() || !Mate->IsRemoteCopy()) { return false; }
	const FEyeNetPose& Q = Mate->GetPose();
	if (Q.Vehicle || (Q.Flags & (EyePoseFlags::Dead | EyePoseFlags::Swim | EyePoseFlags::Climbing)) || (Q.Extra & (EyePoseExtra::OnShip | EyePoseExtra::Helm | EyePoseExtra::Cannon | EyePoseExtra::Airborne))) { return false; }
	const EyeFrontline::FGraph* G = EyeFrontline::GraphOf(Me, EyeFrontline::Here(Mate));   // (Claude di Manu) anche su un altro pianeta
	const FLayout* L = EyeConquest::Get(Me);
	const FVector At = Mate->GetActorLocation();
	if (!G || !L || FVector::Dist2D(At, L->Cities[G->City].Center()) > L->Cities[G->City].BattleRadius()) { return false; }
	// nemici addosso (entro 15 m): non adesso
	const int32 F = Me->GetFaction();
	if (const AEyeHorde* H = AEyeHorde::Get(Me)) { int32 N[4]; H->CountNear(At, 1500.f, N); for (int32 s = 0; s < 4; ++s) { if (s != F && N[s] > 0) { return false; } } }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(Me, All);
	for (const AEyeSurvivor* P : All) { if (P->GetFaction() != F && !P->IsDead() && FVector::Dist(P->GetActorLocation(), At) < 1500.f) { return false; } }
	return true;
}

void EyeSquad::Fill(const AEyeSurvivor* Me, FEyeNetPose& P)
{
	const FSquadLocal& D = Local(Me);
	P.Squad = (uint8)(D.Squad + 1);
	P.PingKind = D.Kind;
	P.PingN = D.N;
	P.PingAt = D.At;
}

uint8 EyeSquad::Ping(AEyeSurvivor* Me)
{
	FSquadLocal& D = Local(Me);
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	const EyeFrontline::FGraph* G = EyeFrontline::GraphOf(Me, EyeFrontline::Here(Me));
	const FLayout* L = EyeConquest::Get(Me);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	if (!PC || !G || !L || !W || D.Squad < 0) { return None; }
	const int32 F = Me->GetFaction();
	const FVector Cam = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Me->GetEye();
	const FVector Dir = Me->GetView().Vector();
	uint8 K = None;
	FVector At = FVector::ZeroVector;
	// 1. un nemico vicino al mirino, che si vede
	float Best = FMath::Cos(FMath::DegreesToRadians(2.2f));
	auto Try = [&](const FVector& T)
	{
		const FVector To = T - Cam;
		const float Dist = To.Size();
		if (Dist < 100.f || Dist > 40000.f) { return; }
		const float C = FVector::DotProduct(To / Dist, Dir);
		if (C > Best && W->LineOfSight(Cam, T)) { Best = C; K = Foe; At = T; }
	};
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(Me, All);
	for (const AEyeSurvivor* P : All) { if (P->GetFaction() != F && !P->IsDead()) { Try(P->GetEye()); } }
	for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly()) { Try(It->GetActorLocation() + FVector(0.f, 0.f, 120.f)); } }
	{
		FVector Hit; int32 Id = -1;
		if (K == None && AEyeHorde::RayHit(Me, Cam, Dir, 40000.f, Hit, Id, F) && Id < AEyeCitizens::FirstId && W->LineOfSight(Cam, Hit)) { K = Foe; At = Hit; }
	}
	// 2. un punto del fronte: ci guardo dentro, o guardo il suo segno in cielo
	if (K == None)
	{
		FIntVector V; FVector Hit, N; float Dist;
		const bool bHit = W->Raycast(Cam, Dir, 60000.f, V, Hit, N, Dist);
		int32 p = bHit ? PointAt(Me, Hit) : -1;
		float Bc = FMath::Cos(FMath::DegreesToRadians(3.5f));
		for (int32 i = 0; p < 0 && i < G->Num; ++i)
		{
			const float C = FVector::DotProduct((L->Points[G->First + i].BarracksFeet() + FVector(0.f, 0.f, 2000.f) - Cam).GetSafeNormal(), Dir);
			if (C > Bc) { Bc = C; p = G->First + i; break; }
		}
		if (p >= 0) { K = PointOwner(Me, p) == F ? Defend : Take; At = L->Points[p].BarracksFeet(); }
		else if (bHit) { K = Go; At = Hit + N * 20.f; }
	}
	if (K == None) { return None; }
	D.Kind = K;
	D.At = At;
	++D.N;
	return K;
}

void EyeSquad::Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	if (!Me || Me->GetFaction() > 2) { return; }
	FSquadLocal& D = Local(Ctx);
	const int32 F = Me->GetFaction();
	// --- la squadra ---
	if (D.Side != F) { D.Side = F; D.Squad = -1; D.Wait = 3.f; D.Kind = None; D.Order = -1; }
	D.Wait -= Dt;
	D.CheckT -= Dt;
	if (D.Squad < 0 && D.Wait <= 0.f)
	{
		int32 Have[Count], Pick = 0, Most = -1;
		Sizes(Me, Have);
		for (int32 q = 0; q < Count; ++q) { if (Have[q] < Size && Have[q] > Most) { Most = Have[q]; Pick = q; } }
		D.Squad = Pick;
		UE_LOG(LogTemp, Display, TEXT("EyeSquad: entro nella squadra %s (con %d altri)"), Name(Pick), FMath::Max(0, Most));
	}
	else if (D.Squad >= 0 && D.CheckT <= 0.f)
	{
		// due entrati insieme nell'ultimo posto: si sposta chi e' arrivato dopo
		D.CheckT = 1.f;
		TArray<AEyeSurvivor*> All;
		Members(Me, All);
		if (All.Num() > Size && All.Last() == Me) { Change(Me, 1); }
	}
	if (D.Squad < 0) { return; }
	// --- i richiami degli altri: nuovi, vecchi ---
	TArray<AEyeSurvivor*> All;
	Members(Me, All);
	for (int32 i = 0; i < All.Num(); ++i)
	{
		uint8 K = 0, N = 0;
		FVector At;
		PingOf(All[i], K, N, At);
		const int32 Id = IdOf(All[i]);
		const bool bFirst = !D.Seen.Contains(Id);
		FSeen& S = D.Seen.FindOrAdd(Id);
		S.Age += Dt;
		if (!bFirst && S.N == N) { continue; }
		S.N = N;
		S.Age = 0.f;
		if (bFirst && K < Take) { S.Age = 1000.f; }   // appena arrivato: i richiami vecchi non contano, gli ordini si'
		if (K == None || S.Age > 0.f) { continue; }
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("bell"), 0.45f, K == Foe ? 1.7f : (i == 0 && K >= Take ? 1.1f : 1.4f)); }
		if (All[i] == Me) { continue; }
		const FLayout* L = EyeConquest::Get(Ctx);
		const int32 p = K >= Take ? PointAt(Ctx, At) : -1;
		const FString Who = EyeNet::NameOf(All[i]);
		if (K == Foe) { Me->ShowMessage(FString::Printf(TEXT("%s: NEMICO LI'!"), *Who), 2.5f); }
		else if (p >= 0 && L) { Me->ShowMessage(FString::Printf(TEXT("%s%s: %s %c, %s"), i == 0 ? TEXT("ORDINE DI ") : TEXT(""), *Who, K == Defend ? TEXT("DIFENDIAMO") : TEXT("PRENDIAMO"), L->Points[p].Letter, *L->Points[p].Name), 4.f, i == 0); }
		else { Me->ShowMessage(FString::Printf(TEXT("%s: ANDIAMO LI'"), *Who), 2.5f); }
	}
	// --- l'ordine eseguito ---
	{
		bool bDef = false;
		const int32 Now = OrderPoint(Me, bDef);
		if (D.Order >= 0 && D.OrderOwner != F && PointOwner(Ctx, D.Order) == F)
		{
			const FLayout* L = EyeConquest::Get(Ctx);
			if (L && !Me->IsDead() && FVector::Dist2D(Me->GetActorLocation(), L->Points[D.Order].BarracksFeet()) < 10000.f)
			{
				EyeFrontline::GiveHonor(25);
				Me->ShowMessage(FString::Printf(TEXT("ORDINE ESEGUITO: %s E' VOSTRO   +25 ONORE"), *L->Points[D.Order].Name), 5.f, true);
				UE_LOG(LogTemp, Display, TEXT("EyeSquad: ordine eseguito"));
			}
			// il capo toglie l'ordine: si passa al prossimo
			if (All.Num() > 0 && All[0] == Me && D.Kind >= Take && PointAt(Ctx, D.At) == D.Order) { D.Kind = None; ++D.N; }
			D.Order = -1;
		}
		else { D.Order = Now; }
		D.OrderOwner = D.Order >= 0 ? PointOwner(Ctx, D.Order) : -1;
	}
	// --- T (un tocco): il richiamo; P: con me. (Q e' l'abilita' della classe) ---
	D.Cool -= Dt;
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!PC || Me->IsDead() || Me->IsInMenu() || Me->IsRiding() || Me->IsShipEditing() || AEyeWar::IsGeneralWheelOpen(Ctx) || AEyeWar::IsGeneralAiming(Ctx)) { D.Hold = -1.f; return; }
	AEyeWar* War = AEyeWar::Get(Ctx);
	if (PC->WasInputKeyJustPressed(EKeys::P) && War) { War->IssueOrder(EyeGeneral::Follow); }
	if (PC->WasInputKeyJustPressed(EKeys::T)) { D.Hold = 0.f; }
	else if (D.Hold >= 0.f && PC->IsInputKeyDown(EKeys::T))
	{
		D.Hold += Dt;
		if (D.Hold > HoldTime) { D.Hold = -1.f; }   // tenuto: e' la ruota dei veicoli
	}
	if (D.Hold >= 0.f && !PC->IsInputKeyDown(EKeys::T))
	{
		D.Hold = -1.f;
		if (D.Cool > 0.f) { return; }
		D.Cool = 0.4f;
		const uint8 K = Ping(Me);
		if (K == None) { Me->ShowMessage(TEXT("RICHIAMO: GUARDA UN PUNTO, UN NEMICO O IL TERRENO"), 2.f); return; }
		// chi mi segue va dove ho detto
		int32 Sq = 0, Men = 0;
		if (const AEyeHorde* H = AEyeHorde::Get(Ctx)) { H->LedBy(Me, Sq, Men); }
		if (K != Foe && Men > 0 && War) { War->OrderAt(EyeGeneral::Attack, D.At); }
	}
}
