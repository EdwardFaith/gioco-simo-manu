// EYE IN THE SKY - (Claude di Simo) la prova della Conquista: -EyeConquista -EyeConquistaTest (anche in due, uno con ?listen).
#include "Terra/EyeFrontline.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

void EyeFrontline::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0, Aim = -1, Shot = 0, Before = 0;
	const FEyeNetFrontline* S = State(Ctx);
	const FGraph* G = Graph(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!S || !G || !L || !W || !N || !Me->IsReady()) { return; }
	const bool bGuest = EyeNet::IsClient(Ctx);
	const TCHAR* Who = bGuest ? TEXT("C") : TEXT("H");
	const int32 F = Me->GetFaction();
	auto Snap = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeFronte_%s_%s"), Who, Name), true, false); ++Shot; };
	auto Next = [&]() { ++Step; T = 0.f; };
	auto State2 = [&]() { FString O; for (int32 i = 0; i < G->Num; ++i) { O += FString::Printf(TEXT("%c%d "), L->Points[G->First + i].Letter, PointOwner(Ctx, G->First + i)); } return O; };
	static float LogT = 0.f;
	LogT += Dt;
	if (LogT > 10.f)
	{
		LogT = 0.f;
		int32 Tanks = 0;
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It; ++It) { ++Tanks; }
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: giro %d fase %d, mancano %.0f s, punti %s, valgono %d %d %d, truppe %d %d %d, mezzi %d, vita %.0f"), Who, S->Round, S->Stage, S->Left, *State2(), Worth(Ctx, 0), Worth(Ctx, 1), Worth(Ctx, 2),
			Garrison(Ctx, S->City, 0), Garrison(Ctx, S->City, 1), Garrison(Ctx, S->City, 2), Tanks, Me->GetHealth());
	}
	T += Dt;
	// parti brevi: 1 campo, punto, morte; 2 allerta e fronte nuovo; 3 si guarda la guerra dei soldati
	static const int32 Part = [](){ int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeConquistaParte="), V); return V; }();
	if (Part == 1 && Step == 6) { Step = 10; T = 0.f; }
	if (Part == 2 && Step == 0 && T > 6.f) { Step = 6; T = 0.f; Me->bGodMode = true; }
	if (Part == 3)
	{
		static float Look = 0.f;
		Me->bGodMode = true;
		Look += Dt;
		if (T > 6.f && Step == 0) { Step = 1; Me->Teleport(L->Points[G->First + G->Home[(F + 1) % 3]].BarracksDoor() + FVector(0.f, 0.f, 4.f)); }
		if (Look > 10.f)
		{
			Look = 0.f;
			FString O;
			for (int32 i = 0; i < G->Num; ++i) { if (const FEyeNetFront* Fr = EyeConquest::Front(Ctx, G->First + i)) { O += FString::Printf(TEXT("%c: %d/%d/%d chi %d %d%%  "), L->Points[G->First + i].Letter, Fr->Count0, Fr->Count1, Fr->Count2, Fr->Capper, Fr->Progress); } }
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: dentro i rettangoli %s"), Who, *O);
		}
		if (T > 40.f && Step == 1) { Step = 2; Snap(TEXT("7guerra")); }
		if (T > 100.f) { FGenericPlatformMisc::RequestExit(false); }
		return;
	}
	switch (Step)
	{
	case 0:   // sono arrivato al campo?
		if (T < 6.f || !W->IsAreaReady(Me->GetActorLocation(), 2)) { if (T > 60.f) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: campo mai pronto"), Who); Next(); } return; }
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: fazione %d, dal mio campo %.0f m, nel mio campo %d, danni al campo %.0f (deve essere 0), sotto i piedi %.0f cm"), Who, F, FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) / 100.f, InOwnCamp(Me),
			Me->TakeDamage(10.f, FDamageEvent(), nullptr, W), Me->GetActorLocation().Z - W->GroundNear(Me->GetActorLocation(), 100.f));
		Snap(TEXT("1campo"));
		Next();
		break;
	case 1:   // un punto collegato e uno no
	{
		if (T < 2.f) { return; }
		Aim = -1;
		int32 Far = -1;
		for (int32 i = 1; i < G->Num; ++i)
		{
			const int32 p = G->First + i;
			if (CanTake(Ctx, p, F) && PointOwner(Ctx, p) == Neutral && Aim < 0) { Aim = p; }
			if (PointOwner(Ctx, p) != F && !Linked(Ctx, p, F)) { Far = p; }
		}
		bool bDef = false;
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: collegato %d, non collegato %d (prendibile %d: deve essere 0), consigliato %d"), Who, Aim, Far, Far >= 0 ? CanTake(Ctx, Far, F) : -1, Suggest(Me, bDef));
		if (Aim < 0) { Step = 4; T = 0.f; return; }
		Me->Teleport(L->Points[Aim].BarracksDoor() + FVector(0.f, 0.f, 4.f));
		Me->SetView((L->Points[Aim].BarracksFeet() - L->Points[Aim].BarracksDoor()).Rotation().Yaw, 5.f);
		Next();
		break;
	}
	case 2:
		if (T > 5.f) { Snap(TEXT("2punto")); Me->bGodMode = true; Me->Teleport(L->Points[Aim].BarracksFeet() + FVector(0.f, 0.f, 120.f)); Next(); }
		break;
	case 3:   // si sta dentro finche' e' nostro
		if (PointOwner(Ctx, Aim) == F || T > 45.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: punto preso %d in %.0f s, onore %d, posti dove rinascere: "), Who, PointOwner(Ctx, Aim) == F, T, Honor());
			TArray<int32> C;
			SpawnChoices(Me, C);
			for (int32 p : C) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s:   %s"), Who, *SpawnName(Ctx, p)); }
			Snap(TEXT("3preso"));
			Me->bGodMode = false;
			Next();
		}
		break;
	case 4:   // si muore e si sceglie dove rinascere
		if (T < 3.f) { return; }
		Me->TakeDamage(100000.f, FDamageEvent(), nullptr, nullptr);
		Before = SpawnPick(Me);
		MovePick(Me, 1);
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: morto %d, proposto %s, scelto %s"), Who, Me->IsDead(), *SpawnName(Ctx, Before), *SpawnName(Ctx, SpawnPick(Me)));
		Before = SpawnPick(Me);
		Next();
		break;
	case 5:
		if (T > 2.5f && Shot < 4) { Shot = 4; Snap(TEXT("4morto")); }
		if (!Me->IsDead() || T > 20.f)
		{
			const FVector To = Before < 0 ? G->Camp[F] : L->Points[Before].BarracksDoor();
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: rinato %d dopo %.0f s a %.0f m da dove ho scelto"), Who, !Me->IsDead(), T, FVector::Dist2D(Me->GetActorLocation(), To) / 100.f);
			Me->bGodMode = true;
			Next();
		}
		break;
	case 6:   // l'allerta, poi il fronte nuovo
		if (S->Stage == Alert) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: allerta vista"), Who); T = 0.f; ++Step; }
		else if (T > 90.f) { Step = 10; T = 0.f; }
		break;
	case 7:
		if (T > 3.f) { Snap(TEXT("5allerta")); Before = S->Round; Next(); }
		break;
	case 8:
		if (S->Round != Before && T > 5.f) { T = 0.f; ++Step; }
		else if (T > 100.f) { Step = 10; T = 0.f; }
		break;
	case 9:
		if (T > 12.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: nuovo fronte %s su %s, dal mio campo %.0f m, vittorie %d %d %d, onore %d"), Who, *L->Cities[S->City].Name, *Planet(L->Cities[S->City].Planet).Name, FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) / 100.f, S->Win0, S->Win1, S->Win2, Honor());
			Snap(TEXT("6nuovo"));
			Next();
		}
		break;
	default:
		if (T > (bGuest ? 1.f : 5.f)) { FGenericPlatformMisc::RequestExit(false); }
		break;
	}
}
