// EYE IN THE SKY - LA GUERRA A CORRIDOIO (Claude di Manu): I FRONTI IN CAMPAGNA.
//
// Fra due citta' accanto (una strada del corridoio, Terra/EyeConquest) tenute da parti diverse c'e' sempre un FRONTE:
// due linee di trincee coi sacchi di sabbia una davanti all'altra, con la terra di nessuno in mezzo. Le squadre che le
// tengono le manda la folla (AEyeHorde::Commander, chi ospita); qui le trincee si disegnano su ogni computer, vicino a
// chi gioca (sono uguali dappertutto: vengono dalla forma della guerra e da chi governa le citta').
#include "Terra/EyeWar.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeTerraFX.h"
#include "Core/EyeAssets.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	bool GTestFront = false;   // -EyeCorridoioTest: all'inizio della guerra i fronti non ci sono ancora, se ne finge uno su ogni strada
	constexpr float FrontViewDist = 70000.f;   // le trincee si disegnano entro 700 m

	/** Un pezzo di trincea (7,8 m): fuori il modello coi sacchi veri e il filo spinato (Tools/trincea_blender.py), sotto i
	 *  cubetti da 20 cm che fermano chi cammina e i colpi, e si staccano uno per uno. Due feritoie. */
	void PaintTrench(UEyeBlockMesh* M)
	{
		const FLinearColor Sand(0.42f, 0.35f, 0.22f), Sand2(0.35f, 0.29f, 0.19f), Wood(0.20f, 0.125f, 0.065f), Iron(0.2f, 0.13f, 0.09f);
		EyeBlocks::FillBox(M, FVector(0.f, 0.f, 60.f), FVector(160.f, 780.f, 120.f), Sand, 0.f, 3);
		EyeBlocks::FillBox(M, FVector(-10.f, 0.f, 150.f), FVector(100.f, 740.f, 60.f), Sand2, 0.f, 3);
		// i paletti del filo spinato davanti (verso il nemico: +X); il filo si scavalca
		for (int32 k = -3; k <= 3; ++k)
		{
			EyeBlocks::FillBox(M, FVector(700.f + (k & 1) * 60.f, k * 120.f, 70.f), FVector(20.f, 20.f, 140.f), Iron, 0.f, 0);
		}
		for (const float Y : { -150.f, 120.f })
		{
			for (int32 x = -5; x <= 4; ++x) for (int32 y = -2; y <= 2; ++y) for (int32 z = 6; z <= 9; ++z)
			{
				M->Cells.Remove(FIntVector(x, FMath::RoundToInt(Y / M->Res) + y, z));
			}
		}
		EyeBlocks::FillBox(M, FVector(-140.f, 90.f, 30.f), FVector(60.f, 90.f, 60.f), Wood, 0.f, 0);   // la cassa dietro
	}
}

void AEyeWar::UpdateFronts(float Dt, AEyeSurvivor* Me)
{
	FrontScanT -= Dt;
	if (FrontScanT > 0.f) { return; }
	FrontScanT = 1.5f;
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	TSet<int64> Want;
	// una linea: sette pezzi a mezzaluna che guardano Dir2, con lo stendardo di Side
	auto Dig = [&](TArray<UEyeBlockMesh*>& Vis, const FVector& Mid, const FVector& Dir2, int32 Side)
	{
		const FVector Perp(-Dir2.Y, Dir2.X, 0.f);
		for (int32 k = -3; k <= 3; ++k)
		{
			FVector At = Mid + Perp * (k * 780.f) + Dir2 * (FMath::Abs(k) * 140.f);   // un po' a mezzaluna
			At.Z = W->GroundZ(At);
			UEyeBlockMesh* M = EyeBlocks::NewMesh(this, GetRootComponent(), 20.f, true);
			if (!M) { continue; }
			M->SetWorldLocationAndRotation(At, Dir2.Rotation());
			PaintTrench(M);
			M->SetShell(EyeAssets::CloseBody(TEXT("TRN_Sacchi")), false, FLinearColor(0.30f, 0.23f, 0.14f), 0.f);
			M->Rebuild();
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Vis.Add(M);
			if (k != 0) { continue; }
			// l'asta con lo stendardo di chi la tiene
			UEyeBlockMesh* A = EyeBlocks::NewMesh(this, GetRootComponent(), 20.f, true);
			if (!A) { continue; }
			A->SetWorldLocationAndRotation(At, Dir2.Rotation());
			EyeBlocks::FillBox(A, FVector(-120.f, 0.f, 300.f), FVector(20.f, 20.f, 600.f), FLinearColor(0.20f, 0.125f, 0.065f), 0.f, 0);
			EyeBlocks::FillBox(A, FVector(-120.f, 100.f, 460.f), FVector(20.f, 180.f, 260.f), SideColor(Side), 0.f, 0);
			A->SetShell(EyeAssets::CloseBody(Side == EyeFaction::Faithful ? TEXT("TRN_Asta_O") : (Side == EyeFaction::Fnord ? TEXT("TRN_Asta_V") : TEXT("TRN_Asta_R"))), false, SideColor(Side) * 0.5f, 0.f);
			A->Rebuild();
			A->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Vis.Add(A);
		}
	};
	// (guerra infinita) il corridoio di ogni fazione
	if (const EyeFrontline::FGraph* G = Me ? EyeFrontline::GraphOf(this, EyeFrontline::Here(Me)) : nullptr; G && W && Me)
	{
		const int32 Gov = CityGovernor(this, G->City);
		for (int32 s = 0; s < 3; ++s) for (int32 k = 0; k < EyeFrontline::NumLines; ++k)
		{
			const FVector& At = G->Line[s][k];
			if (!G->Has[s]) { continue; }
			if (FVector::Dist2D(At, Me->GetActorLocation()) > FrontViewDist || !W->IsGeneratedAt(At)) { continue; }
			const bool bHeld = k < EyeFrontline::Lines(this, s, G->City);
			const int32 Side = bHeld ? s : Gov;
			const int64 Dir8 = FMath::RoundToInt(FRotator::ClampAxis(G->CampYaw[s]) * 0.5f);   // (Claude di Manu) se l'incrociatore atterra da un'altra parte le trincee si rifanno la'
			const int64 Key = (1LL << 50) | (Dir8 << 32) | ((int64)G->City << 16) | (s << 8) | (k << 4) | Side;
			Want.Add(Key);
			if (FrontVis.Contains(Key)) { continue; }
			const FVector Out = (G->Camp[s] - G->Line[s][0]).GetSafeNormal2D();
			Dig(FrontVis.Add(Key), At, bHeld ? -Out : Out, Side);   // presa: i sacchi si girano verso la citta'
		}
	}
	else if (L && W && Me && !Me->IsDead() && IsRunning(this))
	{
		const FVector P = Me->GetActorLocation();
		const int32 Z = ZoneAt(this, P);
		if (Z >= 0)
		{
			// la citta' dove sei e quelle accanto: tutti i loro fronti vicini
			TArray<int32> Near;
			Near.Add(Z);
			for (int32 o : L->Cities[Z].Roads) { Near.AddUnique(o); }
			for (int32 c : Near)
			{
				const int32 Gov = CityGovernor(this, c);
				for (int32 o : L->Cities[c].Roads)
				{
					int32 G2 = CityGovernor(this, o);
					if (GTestFront && G2 == Gov) { G2 = (Gov + 1) % EyeFaction::Count; }
					if (G2 == Gov) { continue; }
					FVector Front, Dir;
					if (!FrontAt(*L, c, o, Front, Dir)) { continue; }
					if (WrapDist2D(Front, P) > FrontViewDist) { continue; }
					const FVector Here = P + WrapDelta(P, Front);   // dalla parte giusta della mappa che si avvolge
					if (!W->IsGeneratedAt(Here)) { continue; }      // il terreno li' non c'e' ancora: si riprova
					const int64 Key = ((int64)c * 4096 + o) * 16 + Gov * 4 + G2;
					Want.Add(Key);
					if (FrontVis.Contains(Key)) { continue; }
					// le due linee: chi tiene la citta' dietro, l'altro davanti; tre pezzi ognuna, che seguono il terreno
					TArray<UEyeBlockMesh*>& Vis = FrontVis.Add(Key);
					for (int32 Line = 0; Line < 2; ++Line)
					{
						const int32 Side = Line == 0 ? Gov : G2;
						const FVector Dir2 = Line == 0 ? Dir : -Dir;   // ognuno guarda verso l'altro
						const FVector Mid = Here + Dir * (Line == 0 ? -FrontBack : FrontAhead);
						Dig(Vis, Mid, Dir2, Side);
					}
				}
			}
		}
	}
	// via quelle lontane (o di un fronte che non c'e' piu')
	for (auto It = FrontVis.CreateIterator(); It; ++It)
	{
		if (Want.Contains(It.Key())) { continue; }
		for (UEyeBlockMesh* M : It.Value()) { if (M) { M->DestroyComponent(); } }
		It.RemoveCurrent();
	}
}

int32 AEyeWar::RayTrench(const FVector& Start, const FVector& Dir, float& Best) const
{
	int32 Hit = -1, n = 0;
	for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis)
	{
		for (const UEyeBlockMesh* M : It.Value)
		{
			const int32 I = n++;
			float D = 0.f;
			if (!M || FVector::DistSquared(M->GetComponentLocation(), Start) > FMath::Square((double)Best + 1200.0)) { continue; }
			if (M->Ray(Start, Dir, Best, D) && D < Best) { Best = D; Hit = I; }
		}
	}
	return Hit;
}

void AEyeWar::HitTrench(int32 I, float Damage, const FVector& At)
{
	for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis)
	{
		if (I >= It.Value.Num()) { I -= It.Value.Num(); continue; }
		FVector C;
		if (UEyeBlockMesh* M = It.Value[I]) { M->HitCell(At, Damage, M->CellTough(), true, C); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(At, FLinearColor(0.42f, 0.35f, 0.22f), 5, FVector::ZeroVector, 260.f, 5.f); }
		return;
	}
}

void AEyeWar::BlastTrench(const FVector& Center, float Radius)
{
	for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis)
	{
		for (UEyeBlockMesh* M : It.Value) { if (M && FVector::Dist(M->GetComponentLocation(), Center) < Radius + 1200.f) { M->Blast(Center, Radius, true); } }
	}
}

bool AEyeWar::PushTrench(FVector& Center, float Radius) const
{
	bool bAny = false;
	for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis)
	{
		for (const UEyeBlockMesh* M : It.Value) { if (M && FVector::Dist2D(M->GetComponentLocation(), Center) < 1200.f + Radius) { bAny |= EyeSolid::PushFromBlocks(M, Center, Radius); } }
	}
	return bAny;
}

// ----------------------------------------------------------------------
// PROVA -EyeCorridoioTest: il corridoio nel registro, la mappa (foto), un fronte in campagna (foto),
// gli aiuti chiesti fuori dal corridoio (rifiutati, foto), poi esce
// ----------------------------------------------------------------------
void AEyeWar::CorridorTest(float Dt, AEyeSurvivor* Me)
{
	TestTime += Dt;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !IsRunning(this)) { return; }
	const int32 F = (int32)Me->GetFaction();
	auto LookAt = [&](const FVector& P) { const FVector D = P - Me->GetEye(); Me->SetView(D.Rotation().Yaw, FMath::Clamp(D.Rotation().Pitch, -80.f, 60.f)); };
	static FVector FrontP = FVector::ZeroVector, FrontD = FVector::ForwardVector;
	static int32 OutCity = -1;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	auto Land = [&](FVector At, float Up) { At.Z = (W && W->IsGeneratedAt(At) ? W->GroundZ(At) : 30000.f) + Up; Me->Teleport(At); };
	if (TestStep == 0 && TestTime > 16.f)
	{
		TestStep = 1;
		int32 Fr = 0, Front = 0, Out = 0, Lands = 0;
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			Lands += L->Cities[c].bLanding ? 1 : 0;
			if (IsFriendly(this, c, F)) { ++Fr; } else if (IsFrontier(this, c, F)) { ++Front; } else { ++Out; }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: fazione %d, citta' amiche %d, al fronte %d, fuori %d, di sbarco %d"), F, Fr, Front, Out, Lands);
		// un fronte vero: una nostra citta' e quella accanto da prendere (sulla strada); e sullo stesso pianeta una citta' fuori
		// (se nessuna nostra citta' ne ha uno, il fronte di altri due)
		for (int32 Any = 0; Any < 2; ++Any) for (int32 c = 0; c < L->Cities.Num() && FrontP.IsZero(); ++c)
		{
			if (!Any && !IsFriendly(this, c, F)) { continue; }
			for (int32 o : L->Cities[c].Roads)
			{
				if (!Any && (IsFriendly(this, o, F) || CityGovernor(this, o) == CityGovernor(this, c))) { continue; }
				GTestFront |= Any != 0;
				FVector At, Dir;
				if (!FrontAt(*L, c, o, At, Dir)) { continue; }
				FrontP = At; FrontD = Dir;
				for (int32 x : L->PlanetCities[L->Cities[c].Planet]) { if (!IsFriendly(this, x, F) && !IsFrontier(this, x, F)) { OutCity = x; break; } }
				UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: fronte fra %s e %s (pianeta %d), citta' fuori: %s"), *L->Cities[c].Name, *L->Cities[o].Name, L->Cities[c].Planet, OutCity >= 0 ? *L->Cities[OutCity].Name : TEXT("-"));
				break;
			}
		}
		if (!FrontP.IsZero()) { Land(FrontP - FrontD * (FrontBack + 2200.f) + FVector(-FrontD.Y, FrontD.X, 0.f) * 1200.f, 40000.f); }
	}
	else if (TestStep == 1 && TestTime > 24.f)
	{
		TestStep = 2;   // il terreno ormai c'e': giu' a terra
		Land(FrontP - FrontD * (FrontBack + 2200.f) + FVector(-FrontD.Y, FrontD.X, 0.f) * 1200.f, 250.f);
	}
	else if (TestStep == 2 && TestTime > 34.f)
	{
		TestStep = 3;
		int32 Vis = 0;
		for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis)
		{
			Vis += It.Value.Num();
			if (It.Value.Num() > 10 && It.Value[10])
			{
				const FVector T = It.Value[10]->GetComponentLocation();
				UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: trincea nemica a %s, io a %s (%.0f m), cubetti %d, visibile %d"), *T.ToCompactString(), *Me->GetActorLocation().ToCompactString(),
					FVector::Dist(T, Me->GetActorLocation()) / 100.f, It.Value[10]->NumCells(), It.Value[10]->IsVisible() ? 1 : 0);
				LookAt(T + FVector(0.f, 0.f, 100.f));
			}
		}
		const int32 Z = ZoneAt(this, Me->GetActorLocation());
		FString Why;
		const bool bOk = CanCallHelp(this, Me->GetActorLocation(), F, &Why);
		UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: al fronte: trincee %d pezzi (%d fronti), zona %s, aiuti %d %s"), Vis, FrontVis.Num(), Z >= 0 ? *L->Cities[Z].Name : TEXT("-"), bOk ? 1 : 0, *Why);
	}
	else if (TestStep == 3 && TestTime > 36.f)
	{
		TestStep = 4; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Fronte"), true, false);
	}
	else if ((TestStep == 4 && TestTime > 37.f) || (TestStep == 21 && TestTime > 40.f) || (TestStep == 23 && TestTime > 43.f))
	{
		// da vicino, dietro la trincea: intera, poi con un buco; e ci si sbatte contro
		UEyeBlockMesh* M = nullptr;
		for (const TPair<int64, TArray<UEyeBlockMesh*>>& It : FrontVis) { if (It.Value.Num() > 4) { M = It.Value[4]; break; } }
		if (M)
		{
			const FTransform X = M->GetComponentTransform();
			if (TestStep == 21)
			{
				const int32 Was = M->NumCells();
				FVector Hit; int32 Pt = -1;
				const bool bHit = RayBarracks(X.TransformPositionNoScale(FVector(-500.f, 40.f, 90.f)), X.GetUnitAxis(EAxis::X), 2000.f, Hit, Pt, -1);
				if (bHit) { HitBarracks(this, Pt, 500.f, Hit, F); }
				const int32 One = M->NumCells();
				BlastTrench(X.TransformPositionNoScale(FVector(-60.f, -40.f, 130.f)), 110.f);
				FVector C = X.TransformPositionNoScale(FVector(-70.f, 250.f, 60.f)); const FVector C0 = C;
				const bool bPush = PushTrench(C, 40.f);
				UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: trincea %d cubetti, colpita %d (trincea %d) -> %d, granata -> %d; spinge fuori %d di %.0f cm"), Was, bHit ? 1 : 0, Pt >= 0 && (Pt & TrenchBit) ? 1 : 0, One, M->NumCells(), bPush ? 1 : 0, FVector::Dist(C, C0));
			}
			Me->Teleport(X.TransformPositionNoScale(TestStep == 23 ? FVector(1300.f, 500.f, 120.f) : FVector(-620.f, -330.f, 120.f)));
			LookAt(X.TransformPositionNoScale(FVector(0.f, 0.f, 120.f)));
		}
		TestStep = TestStep == 4 ? 20 : (TestStep == 21 ? 22 : 24);
	}
	else if (TestStep == 20 && TestTime > 39.f) { TestStep = 21; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Trincea"), true, false); }
	else if (TestStep == 22 && TestTime > 42.f) { TestStep = 23; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Trincea_buco"), true, false); }
	else if (TestStep == 24 && TestTime > 45.f) { TestStep = 25; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Trincea_davanti"), true, false); }
	else if (TestStep == 25 && TestTime > 46.f) { TestStep = 5; Me->OpenMenu(EEyeMenu::Map); }
	else if (TestStep == 5 && TestTime > 48.f) { TestStep = 6; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Mappa"), true, false); }
	else if (TestStep == 6 && TestTime > 49.f)
	{
		TestStep = 7;
		Me->CloseMenu();
		if (OutCity >= 0) { Land(L->Cities[OutCity].Center(), 40000.f); UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: vado a %s (fuori dal corridoio)"), *L->Cities[OutCity].Name); }
	}
	else if (TestStep == 7 && TestTime > 56.f)
	{
		TestStep = 8;
		if (OutCity >= 0) { Land(L->Cities[OutCity].Center(), 2500.f); }
		const bool bOk = IssueOrder(EyeGeneral::Reinforce);
		UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: rinforzi fuori dal corridoio -> %s"), bOk ? TEXT("PARTITI (sbagliato)") : TEXT("rifiutati (giusto)"));
	}
	else if (TestStep == 8 && TestTime > 58.f) { TestStep = 9; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Fuori"), true, false); }
	else if (TestStep == 9 && TestTime > 60.f) { TestStep = 10; FGenericPlatformMisc::RequestExit(false); }
}
