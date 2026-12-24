// EYE IN THE SKY - L'ATTERRAGGIO VERO (vedi EyeShipLanding.h).
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSolid.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Pawn.h"

using namespace EyeTerra;

namespace EyeLanding
{
	bool Crushable(uint8 T)
	{
		return T != 0 && T != 255 && Block(T).Hits != 255;
	}

	bool FindPad(const UObject* Ctx, const TArray<FColumn>& Cols, int32& OutPad)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W || Cols.Num() == 0) { return false; }
		TArray<int32> Tops;
		Tops.Reserve(Cols.Num());
		int32 Sea = 0;
		for (const FColumn& Col : Cols)
		{
			const FIntPoint C = Col.XY;
			const FColumnSample S = W->GetGen().Sample(C.X, C.Y);
			if (S.Height <= WaterLevel + 1) { ++Sea; }
			const int32 Ground = FMath::Max(S.Height, WaterLevel) - 1;   // l'ultimo voxel del suolo vero
			int32 Top = Ground;
			for (int32 z = Col.Bottom; z >= FMath::Max(1, Ground - 6); --z)
			{
				if (W->IsSolid(FIntVector(C.X, C.Y, z))) { Top = z; break; }
			}
			// alberi, palazzi, massi (piu' di 4 m sopra il suolo) non sono la piazzola: si schiacciano
			Tops.Add(Top > Ground + 8 ? Ground : Top);
		}
		if (Sea * 2 > Cols.Num()) { return false; }
		Tops.Sort();
		OutPad = Tops[Tops.Num() / 2];
		return true;
	}

	int32 CrushSlab(UObject* Ctx, const TArray<FColumn>& Cols, int32 Below, int32 Above, int32 Pad, const FVector& Center, int32 MaxDebris)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return 0; }
		TArray<TPair<FIntVector, uint8>> Gone;
		for (const FColumn& Col : Cols)
		{
			const FIntPoint C = Col.XY;
			for (int32 z = FMath::Max(Col.Bottom - Below, Pad + 1); z <= Col.Bottom + Above; ++z)
			{
				const FIntVector V(C.X, C.Y, z);
				const uint8 T = W->GetVoxel(V);
				if (!Crushable(T)) { continue; }
				Gone.Add({ V, T });
				W->SetVoxel(V, 0);   // passa dalla rete: gli altri vedono lo stesso schianto
			}
		}
		if (Gone.Num() > 0)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
			{
				const int32 N = FMath::Min(MaxDebris, Gone.Num());
				for (int32 i = 0; i < N; ++i)
				{
					const TPair<FIntVector, uint8>& It = Gone[FMath::RandRange(0, Gone.Num() - 1)];
					const FVector P = AEyeVoxelWorld::VoxelCenter(It.Key);
					FVector Out = (P - Center).GetSafeNormal2D();
					if (Out.IsNearlyZero()) { Out = FMath::VRand().GetSafeNormal2D(); }
					FX->Debris(P, BlockColor(It.Value), 1, Out * 1400.f + FVector(0.f, 0.f, 700.f), 700.f, 22.f);
				}
				if (FMath::FRand() < 0.5f)
				{
					const TPair<FIntVector, uint8>& It = Gone[FMath::RandRange(0, Gone.Num() - 1)];
					FX->Smoke(AEyeVoxelWorld::VoxelCenter(It.Key), 3, 220.f, FLinearColor(0.45f, 0.4f, 0.35f), 3.f, 80.f);
				}
			}
		}
		return Gone.Num();
	}

	void Touchdown(UObject* Ctx, const FVector& At, float Size)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			// l'anello di polvere che scappa da sotto la pancia
			for (int32 i = 0; i < 18; ++i)
			{
				const float A = i * (2.f * PI / 18.f);
				const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
				FX->Smoke(At + D * Size * 0.6f, 2, 300.f, FLinearColor(0.5f, 0.45f, 0.4f), 4.f, 40.f);
				FX->Debris(At + D * Size * 0.5f, FLinearColor(0.35f, 0.3f, 0.25f), 1, D * 1800.f + FVector(0.f, 0.f, 500.f), 600.f, 18.f);
			}
		}
		AEyeSurvivor::Shake(Ctx, At, 1.6f, 9000.f);
		// il nome del pianeta in grande, per chi e' a bordo (o li' vicino)
		if (UWorld* Wd = Ctx ? Ctx->GetWorld() : nullptr)
		{
			if (APlayerController* PC = Wd->GetFirstPlayerController())
			{
				if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn()); Me && FVector::Dist(Me->GetActorLocation(), At) < Size * 3.f + 4000.f) { Me->ShowPlanetTitle(); }
			}
		}
		if (UEyeSfx* S = UEyeSfx::Get(Ctx))
		{
			S->Play(TEXT("metal_break"), At, 1.f, 0.55f, 20000.f);
			S->Play(TEXT("explosion_far"), At, 0.7f, 0.6f, 20000.f);
		}
	}

	void CrushPawns(AActor* Ship, const FVector& Center, float Radius, TFunctionRef<bool(const FVector&)> InBox)
	{
		UWorld* World = Ship ? Ship->GetWorld() : nullptr;
		if (!World) { return; }
		TArray<APawn*> Hit;
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			APawn* P = *It;
			if (!P || P == Ship || P->IsActorBeingDestroyed() || Cast<AEyeSurvivor>(P)) { continue; }   // i giocatori no
			const FVector L = P->GetActorLocation();
			if (FVector::DistSquared2D(L, Center) < Radius * Radius && InBox(L)) { Hit.Add(P); }
		}
		for (APawn* P : Hit)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ship)) { FX->Blood(P->GetActorLocation(), FVector::UpVector, 20, 900.f); }
			P->TakeDamage(5000.f, FDamageEvent(), nullptr, Ship);
		}
	}
}

// ======================================================================
// LA NAVE-CASA (stessa classe di EyeTerraBase.cpp): L, o la chiamata K, la fanno posare
// ======================================================================
bool AEyeTerraBase::CrushLanding(const FIntVector& Off)
{
	// l'impronta: per ogni colonna della nave, la sua pancia
	TMap<FIntPoint, int32> Low;
	int32 Top = INT_MIN;
	for (const TPair<FIntVector, uint8>& C : ShipCells)
	{
		const FIntVector V = C.Key + Off;
		int32& B = Low.FindOrAdd(FIntPoint(V.X, V.Y), INT_MAX);
		B = FMath::Min(B, V.Z);
		Top = FMath::Max(Top, V.Z);
	}
	TArray<EyeLanding::FColumn> Cols;
	Cols.Reserve(Low.Num());
	for (const TPair<FIntPoint, int32>& L : Low) { Cols.Add({ L.Key, L.Value }); }
	const FVector Center = GetShipCenter();
	const float Span = FVector(ShipMax - ShipMin).Size2D() * VoxelSize;
	const FIntPoint At(Off.X, Off.Y);
	auto InBox = [&Low, Top, this](const FVector& P)
	{
		const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
		return Low.Contains(FIntPoint(V.X, V.Y)) && V.Z > LandPadZ - 3 && V.Z <= Top + 2;
	};
	if (LandPadZ == INT_MIN || LandPadAt != At)
	{
		// il primo tocco: si sceglie la piazzola (il suolo vero, non il tetto o l'albero toccato)
		if (!EyeLanding::FindPad(this, Cols, LandPadZ))
		{
			LandPadZ = INT_MIN;
			return false;
		}
		LandPadAt = At;
		EyeLanding::CrushPawns(this, Center, Span, InBox);
	}
	// SCHIACCIA: quello che sta sotto la pancia (e sopra la piazzola) salta via mentre la nave scende
	const int32 Gone = EyeLanding::CrushSlab(this, Cols, 3, 1, LandPadZ, Center, 30);
	if (Gone > 0)
	{
		const float Now = GetWorld()->GetTimeSeconds();
		if (Now - LastCrushSfx > 0.35f)
		{
			LastCrushSfx = Now;
			AEyeSurvivor::Shake(this, Center, 0.5f, 9000.f);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), Center - FVector(0.f, 0.f, 600.f), 0.9f, FMath::FRandRange(0.5f, 0.75f), 20000.f); }
		}
		return true;
	}
	// toccato il suolo vero: si posa, con il botto e la polvere
	EyeLanding::CrushPawns(this, Center, Span, InBox);
	EyeLanding::Touchdown(this, FVector(Center.X, Center.Y, (LandPadZ + 1) * VoxelSize), Span * 0.6f);
	LandPadZ = INT_MIN;
	return false;
}

// ----------------------------------------------------------------------
// (Claude di Simo) DOVE POSARSI, E COSA FARE SE NON CI SI RIESCE
// ----------------------------------------------------------------------
bool AEyeTerraBase::FindLandingSpot(const FVector& Near, float MinDist, FVector& Out) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const int32 MyPlanet = PlanetAtWorld(Near.X);
	float BestCost = 1e30f;
	for (int32 Ring = 0; Ring <= 24; ++Ring)
	{
		const double Rad = MinDist + Ring * 1200.0;
		if (Rad * 0.004 > BestCost) { break; }   // piu' lontano non puo' piu' vincere
		const int32 N = Ring == 0 && MinDist < 1.f ? 1 : 16;
		for (int32 a = 0; a < N; ++a)
		{
			const double Ang = (a + (Ring % 2) * 0.5) * (2.0 * UE_DOUBLE_PI / N);
			const FVector P = Near + FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 0.0);
			if (PlanetAtWorld(P.X) != MyPlanet) { continue; }
			// nove punti sotto la nave: niente mare, poco dislivello, niente palazzi
			int32 Lo = INT_MAX, Hi = INT_MIN, Built = 0;
			bool bSea = false;
			for (int32 i = -2; i <= 2 && !bSea; ++i) for (int32 j = -1; j <= 1 && !bSea; ++j)
			{
				const FVector Q = P + FVector(i * (ShipMax.X - ShipMin.X + 1) * VoxelSize * 0.27, j * (ShipMax.Y - ShipMin.Y + 1) * VoxelSize * 0.55, 0.0);
				const int32 H = W->GetGen().Sample(FMath::FloorToInt(Q.X / VoxelSize), FMath::FloorToInt(Q.Y / VoxelSize)).Height;
				bSea = H <= WaterLevel + 1;
				Lo = FMath::Min(Lo, H);
				Hi = FMath::Max(Hi, H);
				if (W->IsGeneratedAt(Q) && W->GroundZ(Q) > (H + 8) * VoxelSize) { ++Built; }
			}
			if (bSea) { continue; }
			const float Cost = (Hi - Lo) * 3.f + Built * 8.f + Rad * 0.004f;
			if (Cost >= BestCost) { continue; }
			// caserme, giganti, incrociatori: se spingono via la nave non ci si posa
			bool bPush = false;
			for (const float Z : { 700.f, 2000.f })
			{
				for (const float Along : { -900.f, 0.f, 900.f }) { FVector C(P.X + Along, P.Y, Hi * VoxelSize + Z); bPush |= EyeSolid::PushOut(this, C, 800.f); }
			}
			if (bPush) { continue; }
			BestCost = Cost;
			Out = FVector(P.X, P.Y, Hi * VoxelSize);
		}
	}
	return BestCost < 1e29f;
}

bool AEyeTerraBase::IsGroundLoaded() const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FVector C = GetShipCenter();
	const double Hx = (ShipMax.X - ShipMin.X + 2) * VoxelSize * 0.5, Hy = (ShipMax.Y - ShipMin.Y + 2) * VoxelSize * 0.5;
	for (int32 i = -1; i <= 1; ++i) for (int32 j = -1; j <= 1; ++j) { if (!W->IsGeneratedAt(C + FVector(i * Hx, j * Hy, 0.0))) { return false; } }
	return true;
}

void AEyeTerraBase::LandWatchdog(float Dt)
{
	if (!bLanding) { LandTime = 0.f; if (!bSummoned) { LandTries = 0; } return; }
	if (bLandSeek || GetShipAltitude() > 3000.f) { LandTime = 0.f; return; }
	LandTime += Dt;
	if (LandTime < 22.f) { return; }   // da 25 m a 2,6 m/s: una discesa normale ne dura una decina
	LandTime = 0.f;
	LandPadZ = INT_MIN;
	FVector Spot;
	if (++LandTries <= 3 && FindLandingSpot(GetShipCenter(), 6000.f * LandTries, Spot))
	{
		LandSeekSpot = Spot - GetShipCenter() + (LaunchStart + ShipOffset);
		bLandSeek = true;
		if (AEyeSurvivor* Me = Rider.IsValid() ? Rider.Get() : Summoner.Get()) { Me->ShowMessage(TEXT("QUI NON SI POSA: LA NAVE CERCA UN POSTO LIBERO POCO PIU' IN LA'"), 4.f, true); }
	}
	else
	{
		// niente da fare: resta ferma in aria, pronta (F in plancia, o K per richiamarla da un'altra parte)
		bLanding = false;
		bSummoned = false;
		LandTries = 0;
		if (AEyeSurvivor* Me = Rider.IsValid() ? Rider.Get() : Summoner.Get()) { Me->ShowMessage(TEXT("QUI LA NAVE NON PUO' POSARSI: ASPETTA IN ARIA. SPOSTATI E RICHIAMALA (K)"), 5.f, true); }
	}
	UE_LOG(LogTemp, Display, TEXT("EyeShip: non riesce a posarsi (tentativo %d), cerca un altro posto: %d"), LandTries, bLandSeek ? 1 : 0);
}

// -EyeAtterraTest (circa 70 s): 1) atterraggio forzato sul pendio piu' ripido vicino (prima si bloccava); 2) chiamata K normale;
// 3) seduto ai comandi mentre scende da sola: deve smettere; 4) il giocatore dentro il terreno e sotto il mondo: torna su
void AEyeTerraBase::AtterraTest(float Dt)
{
	static float T = 0.f, T0 = 0.f, MinAlt = 1e9f, Z0 = 0.f;
	static int32 Step = 0;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W || !Me->IsReady()) { return; }
	T += Dt;
	if (PC->InputEnabled()) { PC->DisableInput(PC); }
	static float LogT = 0.f;
	LogT += Dt;
	const float Alt = GetShipAltitude();
	auto Say = [&](const TCHAR* S) { UE_LOG(LogTemp, Display, TEXT("EyeAtterra t=%.0f: %s (in volo %d, scende %d, cerca %d, chiamata %d, quota %.0f, minima %.0f)"), T, S, bFlying ? 1 : 0, bLanding ? 1 : 0, bLandSeek ? 1 : 0, bSummoned ? 1 : 0, Alt, MinAlt); };
	if (LogT > 4.f && bFlying) { LogT = 0.f; Say(TEXT("...")); }
	if (bFlying && bLanding) { MinAlt = FMath::Min(MinAlt, Alt); }
	auto StartDown = [&](const FVector& Spot)
	{
		if (!bFlying) { Launch(nullptr); }
		LaunchTime = 3.f;
		ShipOffset += FVector(Spot.X, Spot.Y, Spot.Z + 2600.f) - GetShipCenter();
		ShipVel = FVector::ZeroVector;
		bLanding = true; bLandSeek = false; bSummoned = true; Summoner = Me; LandTime = 0.f; LandTries = 0; LandPadZ = INT_MIN; MinAlt = 1e9f;
		T0 = T;
	};
	if (Step == 0 && T > 10.f && T0 == 0.f)
	{
		// la nave intera, su una cima vicina (e il giocatore li', cosi' il mondo si carica)
		T0 = T;
		FVector G = Me->GetActorLocation() + FVector(6000.f, 0.f, 0.f);
		G.Z = W->GroundZ(G);
		DebugBuildShip(G, 0.f);
	}
	else if (Step == 0 && T0 > 0.f && T > T0 + 5.f)
	{
		FVector Steep = GetShipCenter();
		int32 Best = -1;
		for (int32 x = -60; x <= 60; x += 2) for (int32 y = -60; y <= 60; y += 2)
		{
			const FVector P = GetShipCenter() + FVector(x * 500.0, y * 500.0, 0.0);
			auto H = [&](double dx) { return W->GetGen().Sample(FMath::FloorToInt((P.X + dx) / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height; };
			const int32 C = H(0.0), A = H(-900.0), B = H(900.0);
			if (FMath::Min3(A, B, C) <= WaterLevel + 2) { continue; }
			const int32 D = C - FMath::Min(A, B) + (C - FMath::Max(A, B));   // una cima: il centro alto, i lati bassi
			if (D > Best) { Best = D; Steep = FVector(P.X, P.Y, C * VoxelSize); }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeAtterra: cima con dislivello %d in %s"), Best, *Steep.ToCompactString());
		Me->Teleport(Steep + FVector(0, 4000.f, 6000.f));   // carica il mondo li'
		StartDown(Steep);
		Say(TEXT("1 scende sulla cima"));
		Step = 1;
	}
	else if (Step == 1 && (!bFlying || T > T0 + 50.f)) { Say(bFlying ? TEXT("1 FALLITO: non si e' posata") : TEXT("1 OK: posata")); T0 = T; Step = 2; }
	else if (Step == 2 && T > T0 + 1.5f)
	{
		Me->Teleport(Me->GetActorLocation() + FVector(9000.f, 0.f, 300.f));
		CallShip(Me);
		Say(TEXT("2 chiamata"));
		MinAlt = 1e9f; T0 = T; Step = 3;
	}
	else if (Step == 3 && (!bFlying || T > T0 + 50.f)) { Say(bFlying ? TEXT("2 FALLITO") : TEXT("2 OK: posata")); T0 = T; Step = 4; }
	else if (Step == 4 && T > T0 + 1.f) { StartDown(GetShipCenter()); SitDown(Me); Z0 = GetShipCenter().Z; Step = 5; }
	else if (Step == 5 && T > T0 + 4.f)
	{
		Say(bFlying && !bLanding && !bSummoned && FMath::Abs(GetShipCenter().Z - Z0) < 600.f ? TEXT("3 OK: ai comandi non scende piu' da sola") : TEXT("3 FALLITO"));
		StandUp(Me);
		const FVector P = Me->GetActorLocation() + FVector(8000.f, 0.f, 0.f);
		Me->Teleport(FVector(P.X, P.Y, W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * VoxelSize - 1500.f));
		T0 = T; Step = 6;
	}
	else if ((Step == 6 || Step == 7) && T > T0 + 4.f)
	{
		const FVector F = Me->GetActorLocation();
		const bool bOut = F.Z > 0.f && !W->BoxBlocked(F + FVector(0, 0, 5.f), FVector(20.f, 20.f, 100.f));
		UE_LOG(LogTemp, Display, TEXT("EyeAtterra: %d %s: giocatore a %s"), Step - 2, bOut ? TEXT("OK: riportato fuori") : TEXT("FALLITO"), *F.ToCompactString());
		if (Step == 7) { FPlatformMisc::RequestExit(false); }
		Me->Teleport(FVector(F.X, F.Y, -5000.f));
		T0 = T; ++Step;
	}
}
