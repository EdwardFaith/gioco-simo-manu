// EYE IN THE SKY - LA GUERRA A CORRIDOIO (Claude di Manu): I FRONTI IN CAMPAGNA.
//
// Fra due citta' accanto (una strada del corridoio, Terra/EyeConquest) tenute da parti diverse c'e' sempre un FRONTE:
// due linee di trincee coi sacchi di sabbia una davanti all'altra, con la terra di nessuno in mezzo. Le squadre che le
// tengono le manda la folla (AEyeHorde::Commander, chi ospita); qui le trincee si disegnano su ogni computer, vicino a
// chi gioca (sono uguali dappertutto: vengono dalla forma della guerra e da chi governa le citta').
#include "Terra/EyeWar.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float FrontViewDist = 70000.f;   // le trincee si disegnano entro 700 m

	/** Un pezzo di trincea (6 m): sacchi di sabbia su due file, una cassa di munizioni; la bandierina sul pezzo di mezzo. */
	void PaintTrench(UEyeBlockMesh* M, int32 Side, bool bFlag, uint32 Seed)
	{
		const FLinearColor Sand(0.72f, 0.63f, 0.44f), Sand2(0.62f, 0.54f, 0.37f), Wood(0.30f, 0.20f, 0.11f), Iron(0.25f, 0.24f, 0.23f);
		EyeBlocks::FillBox(M, FVector(0.f, 0.f, 60.f), FVector(160.f, 780.f, 120.f), Sand, 0.f, 3);
		EyeBlocks::FillBox(M, FVector(10.f, 0.f, 150.f), FVector(120.f, 740.f, 60.f), Sand2, 0.f, 3);
		// i paletti del filo spinato davanti (verso il nemico: +X)
		for (int32 k = -3; k <= 3; ++k)
		{
			EyeBlocks::FillBox(M, FVector(700.f + (k & 1) * 60.f, k * 120.f, 70.f), FVector(20.f, 20.f, 140.f), Wood, 0.f, 0);
		}
		EyeBlocks::FillBox(M, FVector(730.f, 0.f, 110.f), FVector(10.f, 800.f, 10.f), Iron, 0.f, 0);
		EyeBlocks::FillBox(M, FVector(730.f, 0.f, 50.f), FVector(10.f, 800.f, 10.f), Iron, 0.f, 0);
		// i buchi per sparare (feritoie): due sacchi in meno in alto
		for (const float Y : { -150.f, 120.f })
		{
			for (int32 x = -3; x <= 3; ++x) for (int32 y = -2; y <= 2; ++y) for (int32 z = 5; z <= 7; ++z)
			{
				M->Cells.Remove(FIntVector(x, FMath::RoundToInt(Y / M->Res) + y, z + 2));
			}
		}
		// la cassa dietro
		const float CY = (Hash01(Seed) - 0.5f) * 400.f;
		EyeBlocks::FillBox(M, FVector(-140.f, CY, 25.f), FVector(60.f, 90.f, 50.f), Wood, 0.f, 0);
		if (bFlag)
		{
			const FLinearColor C = SideColor(Side);
			EyeBlocks::FillBox(M, FVector(-120.f, 0.f, 300.f), FVector(20.f, 20.f, 600.f), FLinearColor(0.08f, 0.08f, 0.09f), 0.f, 0);
			EyeBlocks::FillBox(M, FVector(-120.f, 100.f, 540.f), FVector(10.f, 180.f, 110.f), C, 0.6f, 0);
		}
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
	if (L && W && Me && !Me->IsDead() && IsRunning(this))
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
					const int32 G2 = CityGovernor(this, o);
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
					const FVector Perp(-Dir.Y, Dir.X, 0.f);
					for (int32 Line = 0; Line < 2; ++Line)
					{
						const int32 Side = Line == 0 ? Gov : G2;
						const FVector Dir2 = Line == 0 ? Dir : -Dir;   // ognuno guarda verso l'altro
						const FVector Mid = Here + Dir * (Line == 0 ? -FrontBack : FrontAhead);
						for (int32 k = -3; k <= 3; ++k)
						{
							FVector At = Mid + Perp * (k * 780.f) + Dir2 * (FMath::Abs(k) * 140.f);   // un po' a mezzaluna
							At.Z = W->GroundZ(At);
							UEyeBlockMesh* M = EyeBlocks::NewMesh(this, GetRootComponent(), 20.f, true);
							if (!M) { continue; }
							M->SetWorldLocationAndRotation(At, Dir2.Rotation());
							PaintTrench(M, Side, k == 0, (uint32)(Key * 7 + k + Line * 31));
							M->Rebuild();
							M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
							Vis.Add(M);
						}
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
		for (int32 c = 0; c < L->Cities.Num() && FrontP.IsZero(); ++c)
		{
			if (!IsFriendly(this, c, F)) { continue; }
			for (int32 o : L->Cities[c].Roads)
			{
				if (IsFriendly(this, o, F) || CityGovernor(this, o) == CityGovernor(this, c)) { continue; }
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
	else if (TestStep == 3 && TestTime > 36.f) { TestStep = 4; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Fronte"), true, false); }
	else if (TestStep == 4 && TestTime > 37.f) { TestStep = 5; Me->OpenMenu(EEyeMenu::Map); }
	else if (TestStep == 5 && TestTime > 39.f) { TestStep = 6; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Mappa"), true, false); }
	else if (TestStep == 6 && TestTime > 40.f)
	{
		TestStep = 7;
		Me->CloseMenu();
		if (OutCity >= 0) { Land(L->Cities[OutCity].Center(), 40000.f); UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: vado a %s (fuori dal corridoio)"), *L->Cities[OutCity].Name); }
	}
	else if (TestStep == 7 && TestTime > 48.f)
	{
		TestStep = 8;
		if (OutCity >= 0) { Land(L->Cities[OutCity].Center(), 2500.f); }
		const bool bOk = IssueOrder(EyeGeneral::Reinforce);
		UE_LOG(LogTemp, Display, TEXT("EyeCorridoioTest: rinforzi fuori dal corridoio -> %s"), bOk ? TEXT("PARTITI (sbagliato)") : TEXT("rifiutati (giusto)"));
	}
	else if (TestStep == 8 && TestTime > 49.f) { TestStep = 9; FScreenshotRequest::RequestScreenshot(TEXT("EyeCorridoio_Fuori"), true, false); }
	else if (TestStep == 9 && TestTime > 51.f) { TestStep = 10; FGenericPlatformMisc::RequestExit(false); }
}
