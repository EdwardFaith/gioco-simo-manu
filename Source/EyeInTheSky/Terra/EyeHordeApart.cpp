// EYE IN THE SKY - (Claude di Manu) NESSUNO ENTRA DENTRO A NESSUNO: i soldati della folla, quelli veri, i giocatori e i mezzi si fanno
// largo. Ogni corpo e' un cerchio; chi si tocca si sposta piano di lato (mai dentro un muro), i mezzi e i relitti sono scatole piene.
#include "Terra/EyeHorde.h"

#include "Terra/EyeBeast.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "EngineUtils.h"

void AEyeHorde::KeepApart(float Dt)
{
	struct FBody { FVector P; FVector2D Push = FVector2D::ZeroVector; float R = 38.f, Tall = 180.f; int32 Unit = -1; AEyeTerraEnemy* E = nullptr; bool bFixed = false; };
	static TArray<FBody> B;
	static TMap<FIntPoint, TArray<int32, TInlineAllocator<8>>> Cells;
	B.Reset(); Cells.Reset();
	constexpr float Cell = 300.f;
	TArray<AEyeSurvivor*> Players;
	EyeNet::Survivors(this, Players);
	for (AEyeSurvivor* S : Players)
	{
		if (!S || S->IsDead() || S->IsRiding()) { continue; }
		FBody& X = B.AddDefaulted_GetRef(); X.P = S->GetActorLocation() - FVector(0, 0, S->GetSimpleCollisionHalfHeight()); X.R = 40.f; X.bFixed = true;
	}
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsCelestial() || It->IsHidden() || It->GetAttachParentActor()) { continue; }
		FBody& X = B.AddDefaulted_GetRef();
		X.E = *It;
		X.P = It->GetActorLocation() - FVector(0, 0, It->GetSimpleCollisionHalfHeight());
		X.R = It->GetSoldierFaction() == 1 && EyeTeam::IsFaction(It->GetTeam()) ? 85.f : FMath::Clamp(It->GetSimpleCollisionRadius(), 44.f, 90.f);   // i Fedeli hanno gli anelli e le ali: piu' spazio
	}
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		const FUnit& U = Units[i];
		if (!U.bUsed || !U.bAlive || U.Real.IsValid() || U.RealTank.IsValid()) { continue; }
		FBody& X = B.AddDefaulted_GetRef();
		X.Unit = i; X.P = U.Pos;
		if (U.Kind == EyeHordeKind::Tank) { X.R = 280.f; X.Tall = 260.f; }
		else if (U.Side == 1) { X.R = 85.f; }
		else if (U.Kind == EyeHordeKind::Heavy) { X.R = 55.f; }
	}
	auto Key = [](const FVector& P) { return FIntPoint(FMath::FloorToInt(P.X / Cell), FMath::FloorToInt(P.Y / Cell)); };
	for (int32 i = 0; i < B.Num(); ++i) { Cells.FindOrAdd(Key(B[i].P)).Add(i); }
	for (int32 i = 0; i < B.Num(); ++i)
	{
		const FIntPoint C = Key(B[i].P);
		const int32 Reach = B[i].R > 100.f ? 2 : 1;
		for (int32 dx = -Reach; dx <= Reach; ++dx) for (int32 dy = -Reach; dy <= Reach; ++dy)
		{
			const TArray<int32, TInlineAllocator<8>>* L = Cells.Find(C + FIntPoint(dx, dy));
			if (!L) { continue; }
			for (int32 j : *L)
			{
				// ogni coppia una volta sola: la guarda il piu' grosso (cerca piu' lontano), a pari il primo
				if (j == i || B[j].R > B[i].R || (B[j].R == B[i].R && j < i)) { continue; }
				if (B[i].bFixed && B[j].bFixed) { continue; }
				const FVector D = B[j].P - B[i].P;
				if (D.Z > B[i].Tall || D.Z < -B[j].Tall) { continue; }
				const float Need = B[i].R + B[j].R, Now = (float)D.Size2D();
				if (Now >= Need) { continue; }
				const FVector2D N = Now > 1.f ? FVector2D(D.X, D.Y) / Now : FVector2D(FMath::Cos(i * 2.4f), FMath::Sin(i * 2.4f));
				// chi pesa di piu' si sposta di meno; il giocatore non lo sposta nessuno
				const float Wi = B[i].bFixed ? 0.f : (B[j].bFixed ? 1.f : FMath::Square(B[j].R) / (FMath::Square(B[i].R) + FMath::Square(B[j].R)));
				B[i].Push -= N * (Need - Now) * Wi;
				B[j].Push += N * (Need - Now) * (1.f - Wi);
			}
		}
	}
	TArray<AEyeVehicle*> Cars;
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsHidden()) { Cars.Add(*It); } }
	TArray<AEyeGiant*> Giants;
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { Giants.Add(*It); }
	TArray<AEyeBeast*> Beasts;
	for (TActorIterator<AEyeBeast> It(GetWorld()); It; ++It) { Beasts.Add(*It); }
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const AEyeSkyWar* Sky = AEyeSkyWar::Get(this);
	const AEyeWar* War = AEyeWar::Get(this);
	for (FBody& X : B)
	{
		if (X.bFixed) { continue; }
		FVector Out = X.P + FVector(X.Push.X, X.Push.Y, 0.0);
		if (X.R < 100.f)
		{
			for (const AEyeVehicle* V : Cars) { if (FVector::DistSquared2D(V->GetActorLocation(), Out) < FMath::Square(900.f)) { AEyeVehicle::PushOut(this, Out, X.R); break; } }
			auto Big = [&](auto* G)
			{
				if (FVector::DistSquared2D(G->GetActorLocation(), Out) > FMath::Square(6000.f)) { return; }
				FVector Mid = Out + FVector(0, 0, 90.f);
				const FVector Was = Mid;
				if (G->PushBody(Mid, X.R)) { Out.X += Mid.X - Was.X; Out.Y += Mid.Y - Was.Y; }
			};
			for (AEyeGiant* G : Giants) { Big(G); }
			for (AEyeBeast* G : Beasts) { Big(G); }
			if (War)
			{
				// (Claude di Manu) il generatore, le torrette e l'asta della bandiera: pieni anche per i soldati
				FVector Mid = Out + FVector(0, 0, 90.f);
				const FVector Was = Mid;
				if (War->PushBarracks(Mid, X.R, this)) { Out.X += Mid.X - Was.X; Out.Y += Mid.Y - Was.Y; }
			}
			if (Sky && Sky->WreckNear(Out))
			{
				// i relitti caduti dal cielo: ci girano attorno anche loro
				FVector Mid = Out + FVector(0, 0, 90.f);
				const FVector Was = Mid;
				if (Sky->PushHull(Mid, X.R, -1)) { Out.X += Mid.X - Was.X; Out.Y += Mid.Y - Was.Y; }
			}
		}
		FVector D = Out - X.P; D.Z = 0.0;
		const double Len = D.Size2D();
		if (Len < 1.0) { continue; }
		// piano (niente scatti), ma da dentro un mezzo si esce in fretta
		D *= FMath::Min(1.0, FMath::Min(Len * 8.0, 700.0) * Dt / Len);
		const FVector To = X.P + D;
		if (X.E)
		{
			const float H = X.E->GetSimpleCollisionHalfHeight(), R = X.E->GetSimpleCollisionRadius();
			if (W && W->BoxBlocked(To + FVector(0, 0, 4.f), FVector(R, R, H - 4.f))) { continue; }
			X.E->SetActorLocation(X.E->GetActorLocation() + D);
		}
		else
		{
			FUnit& U = Units[X.Unit];
			if (W && W->IsGeneratedAt(To) && !Walled(U.Pos, U.Pos.Z) && Walled(To, U.Pos.Z)) { continue; }
			U.Pos.X = To.X; U.Pos.Y = To.Y;
		}
	}
	// -EyeApartLog: quante coppie sono ancora una dentro l'altra
	static const bool bLog = FParse::Param(FCommandLine::Get(), TEXT("EyeApartLog"));
	static float LogT = 0.f;
	if (bLog && (LogT -= Dt) <= 0.f)
	{
		LogT = 5.f;
		int32 Deep = 0, Car = 0;
		for (const FBody& X : B)
		{
			if (X.Push.Size() > X.R) { ++Deep; }
			if (X.R < 100.f && !X.bFixed) { FVector T = X.P; if (AEyeVehicle::PushOut(this, T, 0.f)) { ++Car; } }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeApart: %d corpi, %d ancora dentro ad altri, %d dentro a un mezzo"), B.Num(), Deep, Car);
	}
}
