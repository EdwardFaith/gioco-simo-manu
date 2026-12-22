// EYE IN THE SKY - (Claude di Manu) PROVA DELLA CONQUISTA (-EyeRisikoTest -EyeWarReset -EyeTurno=20, da soli):
// in una citta' dei nemici accanto alle nostre si passano le quattro fasi dell'assedio, una foto per fase; poi la mappa
// della guerra, il pezzo accerchiato (una citta' tagliata fuori perde gli scudi) e qualche migliaio di dadi.
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

void AEyeWar::RisikoTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, Wait = 0.f;
	static int32 Step = 0, City = -1;
	T += Dt;
	Wait += Dt;
	AEyeNetState* NS = AEyeNetState::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!NS || !L || NS->Conquest.Turn < 1 || T < 12.f) { return; }
	FEyeNetConquest& S = NS->Conquest;
	const int32 F = Me->GetFaction();
	Me->bGodMode = true;   // (se muore la battaglia non e' piu' "viva" e le fasi non si provano)
	auto Next = [&]() { ++Step; Wait = 0.f; };
	auto Shot = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Risiko_%s"), Name), true, false); };
	auto Go = [&](const FVector& At, const FVector& Look)
	{
		FVector P = At;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && W->IsGeneratedAt(P)) { P.Z = W->GroundZ(P) + 100.f; }
		Me->Teleport(P);
		const FRotator R = (Look - P).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
	};
	// dalla quarta fase: niente difensori ne' rinforzi, qui si prova la bandiera e non la mira
	static float Sweep = 0.f;
	Sweep -= Dt;
	if (Step >= 7 && Step <= 8 && Sweep <= 0.f)
	{
		Sweep = 1.f;
		S.Offensives.Reset();
		for (int32 s = 0; s < Sides; ++s) { if (s != F) { S.Garrison[City * Sides + s] = 0; } }
		AEyeHorde::Blast(this, L->Cities[City].Center(), 200000.f, 1e6f, nullptr);
	}
	auto PhaseNow = [&]() { int32 D = 0, N = 0; const int32 Ph = Siege(this, City, F, D, N); return FString::Printf(TEXT("%d (%d su %d)"), Ph, D, N); };
	if (Step == 0)
	{
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (IsFrontier(this, c, F) && L->Cities[c].Planet == HomePlanet(F)) { City = c; } }
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (IsFrontier(this, c, F)) { City = c; } }
		if (City < 0) { UE_LOG(LogTemp, Error, TEXT("EyeRisikoTest: nessuna citta' accanto")); FGenericPlatformMisc::RequestExit(false); return; }
		const FCityInfo& CI = L->Cities[City];
		for (int32 k = 0; k < 3; ++k) { UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: %s armate %d risorse %d, a turno +%d e +%d, bonus %x"), SideName(k), S.Reserve[k], S.Goods[k], ArmiesPerTurn(S, k), GoodsPerTurn(S, k), S.Perks[k]); }
		const int32 Was = S.Reserve[F];
		int32 Own = -1;
		for (int32 c = 0; c < L->Cities.Num() && Own < 0; ++c) { if (AreLinked(*L, c, City) && IsFriendly(this, c, F)) { Own = c; } }
		const bool bWall = Own >= 0 && BuildWalls(S, F, Own);
		const int32 Put = Own >= 0 ? Place(S, F, Own, PlaceStep) : 0;
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: messe %d armate a %s (riserva %d -> %d), mura %d, uomini per attaccare %d"), Put, Own >= 0 ? *L->Cities[Own].Name : TEXT("-"), Was, S.Reserve[F], bWall ? 1 : 0, CanMuster(S, F, City));
		const bool b1 = Attack(S, F, City, true), b2 = Attack(S, F, City, true);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: attacco a %s (%s): partito %d, il secondo nello stesso turno %d (deve essere 0)"), *CI.Name, BonusName(CI.Bonus), b1 ? 1 : 0, b2 ? 1 : 0);
		if (b1) { S.Offensives.Last().Arrive = S.Clock + 1.f; }
		const FVector Pf = L->Points[CI.FirstPoint + 1].BarracksFeet();
		Go(Pf + FVector(3200.f, 2600.f, 0.f), Pf);
		Next();
	}
	else if (Step == 1 && Wait > 14.f)
	{
		const int32 p = L->Cities[City].FirstPoint;
		S.Reserve[F] += 100;
		// il palazzo prima degli altri: non si deve poter toccare
		DamageGenerator(S, p, 1e6f, F);
		DamageBarracks(S, p + 1, 1e6f, F);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: fase %s, generatore del palazzo %d (deve essere 100), caserma %d (deve essere 100)"), *PhaseNow(), (int32)S.Generators[p], (int32)S.Barracks[p + 1]);
		Shot(TEXT("1_generatori"));
		Next();
	}
	else if (Step == 2 && Wait > 1.f)
	{
		const FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint + 1; p < CI.FirstPoint + CI.NumPoints; ++p) { DamageGenerator(S, p, 1e6f, F); }
		DamageBarracks(S, CI.FirstPoint + 1, 1e6f, F);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: spenti i generatori: fase %s, caserma sotto lo scudo della citta' %d (deve essere 100)"), *PhaseNow(), (int32)S.Barracks[CI.FirstPoint + 1]);
		Next();
	}
	else if (Step == 3 && Wait > 3.f) { Shot(TEXT("2_scudo")); Next(); }
	else if (Step == 4 && Wait > 1.f)
	{
		DamageGenerator(S, L->Cities[City].FirstPoint, 1e6f, F);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: spento il palazzo: fase %s"), *PhaseNow());
		Next();
	}
	else if (Step == 5 && Wait > 3.f) { Shot(TEXT("3_caserme")); Next(); }
	else if (Step == 6 && Wait > 1.f)
	{
		const FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { DamageBarracks(S, p, 1e6f, F); }
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: caserme giu': fase %s, palazzo in piedi %d (deve essere 100)"), *PhaseNow(), (int32)S.Barracks[CI.FirstPoint]);
		const FVector Pf = L->Points[CI.FirstPoint].Feet();
		Go(Pf + FVector(900.f, 700.f, 0.f), Pf);
		// niente difensori: qui si prova la bandiera, non la mira
		S.Garrison[City * Sides + CityGovernor(this, City)] = 0;
		Next();
	}
	else if (Step == 7 && Wait > 8.f) { Shot(TEXT("4_bandiera")); Next(); }
	else if (Step == 8 && (CityOwner(this, City) == F || Wait > 45.f))
	{
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: dopo %.0f s la citta' e' dei %s (deve essere dei %s)"), Wait, SideName(CityOwner(this, City)), SideName(F));
		Next();
	}
	else if (Step == 9 && Wait > 1.f) { Me->OpenMenu(EEyeMenu::Map); TestMapPage = 1; Next(); }
	else if (Step == 10 && Wait > 2.f) { Shot(TEXT("5_mappa")); Next(); }
	else if (Step == 11 && Wait > 1.f)
	{
		Me->CloseMenu();
		TestMapPage = -1;
		// ACCERCHIATA: una citta' nostra su un pianeta lontano, senza strade verso casa
		int32 Far = -1;
		for (int32 c = 0; c < L->Cities.Num(); ++c) { if (L->Cities[c].StartOwner == Neutral && !IsFriendly(this, c, F) && !IsFrontier(this, c, F)) { Far = c; } }
		if (Far >= 0)
		{
			for (int32 p = L->Cities[Far].FirstPoint; p < L->Cities[Far].FirstPoint + L->Cities[Far].NumPoints; ++p) { S.Owners[p] = (uint8)F; }
			UpdateSupply(S);
			UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: %s isolata: accerchiata %d, scudo %d, armate messe %d (devono essere 1 0 0); casa accerchiata %d (0)"), *L->Cities[Far].Name, IsCut(this, Far) ? 1 : 0, IsShielded(this, L->Cities[Far].FirstPoint + 1) ? 1 : 0, Place(S, F, Far, 50), IsCut(this, HomeCity(F)) ? 1 : 0);
		}
		// i dadi: 300 contro 300, con e senza mura
		for (int32 Wall = 0; Wall <= 3; Wall += 3)
		{
			int32 Won = 0;
			const uint8 Keep = S.Walls[City];
			S.Walls[City] = (uint8)Wall;
			const int32 Def = CityGovernor(this, City), Att = Def == 0 ? 1 : 0;
			for (int32 k = 0; k < 400; ++k)
			{
				int32 M[4] = { 0, 0, 0, 0 };
				M[Att] = M[Def] = 300;
				for (int32 g = 0; g < 500 && M[Att] > 0 && M[Def] > 0; ++g) { RollDice(S, City, M); }
				Won += M[Def] == 0 ? 1 : 0;
			}
			S.Walls[City] = Keep;
			UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: 300 contro 300, mura %d: l'attacco vince %d volte su 100"), Wall, Won / 4);
		}
		// i luoghi: un avamposto e una torre nostri, il cannone sulla citta' della zona, le linee della metro
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			const FVector C = L->Cities[City].Center();
			TArray<FPlace> Near;
			W->GetGen().PlacesNear(FMath::FloorToInt(C.X / VoxelSize), FMath::FloorToInt(C.Y / VoxelSize), 6000, Near);
			const int32 Was = ArmiesPerTurn(S, F);
			bool bCamp = false, bTower = false;
			for (const FPlace& P : Near)
			{
				const EyePosts::EKind K = EyePosts::KindOf(P.Type);
				if (K == EyePosts::Camp && !bCamp) { bCamp = true; TakePost(S, P, F, true); }
				if (K == EyePosts::Tower && !bTower && !IsFriendly(this, ZoneAt(this, AEyeTerraPlaces::PlaceLocation(P)), F)) { bTower = true; TakePost(S, P, F, false); }
			}
			const int32 Zone = bTower ? S.Posts.Last().City : -1;
			for (const FEyeNetPost& X : S.Posts) { UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: luogo tipo %d zona %d di %d"), X.Kind, X.City, X.Owner); }
			const int32 Tc = S.Posts.IndexOfByPredicate([](const FEyeNetPost& X) { return X.Kind == EyePosts::Tower; });
			const int32 Tz = Tc >= 0 ? S.Posts[Tc].City : -1;
			if (Tz >= 0) { S.Garrison[Tz * Sides + CityGovernor(this, Tz)] = 200; }
			FireTowers(S);
			UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: %d luoghi vicino, armate a turno %d -> %d (+15 con un avamposto), la guarnigione sotto la torre %d (180), zona %d"), Near.Num(), Was, ArmiesPerTurn(S, F), Tz >= 0 ? S.Garrison[Tz * Sides + CityGovernor(this, Tz)] : -1, Zone);
			TArray<EyePosts::FLine> Lines;
			Me->Teleport(C + FVector(0.f, 0.f, 500.f));
			EyePosts::MetroLines(Me, Lines);
			FString Ln;
			for (const EyePosts::FLine& X : Lines) { Ln += FString::Printf(TEXT(" %s (%s)"), *X.Name, SideName(X.Owner)); }
			UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: dalla metro di %s:%s"), *L->Cities[City].Name, *Ln);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: fine, turno %d, %.0f s"), S.Turn, T);
		Next();
	}
	else if (Step == 12 && Wait > 1.f) { FGenericPlatformMisc::RequestExit(false); Next(); }
}
