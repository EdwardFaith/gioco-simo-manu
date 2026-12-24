// EYE IN THE SKY - (Claude di Manu) PROVA DELLA CONQUISTA (-EyeRisikoTest -EyeWarReset -EyeTurno=20, da soli):
// in una citta' dei nemici accanto alle nostre si passano le quattro fasi dell'assedio, una foto per fase; poi la mappa
// della guerra, il pezzo accerchiato (una citta' tagliata fuori perde gli scudi) e qualche migliaio di dadi.
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeGiant.h"
#include "EngineUtils.h"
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
	// dalla terza fase: niente difensori ne' rinforzi, qui si prova il rettangolo e non la mira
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
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: fase %s, generatore del palazzo %d (deve essere 100), scudo della prima caserma %d (1), palazzo prendibile %d (0)"), *PhaseNow(), (int32)S.Generators[p], IsShielded(this, p + 1) ? 1 : 0, CanTake(this, p, F) ? 1 : 0);
		Shot(TEXT("1_generatori"));
		Next();
	}
	else if (Step == 2 && Wait > 1.f)
	{
		DamageGenerator(S, L->Cities[City].FirstPoint + 1, 1e6f, F);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: spento il primo generatore: scudo %d (0), gli altri scudi %d (1)"), IsShielded(this, L->Cities[City].FirstPoint + 1) ? 1 : 0, IsShielded(this, L->Cities[City].FirstPoint + 2) ? 1 : 0);
		Next();
	}
	else if (Step == 3 && Wait > 3.f) { Shot(TEXT("2_scudo")); Next(); }
	else if (Step == 4 && Wait > 1.f)
	{
		int32 Done = 0, Total = 0;
		Siege(this, City, F, Done, Total);
		for (int32 k = 0; k < Total; ++k) { CapturePoint(S, L->Cities[City].FirstPoint + 1 + k, F); }
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: prese %d caserme: fase %s (deve essere 2)"), Total, *PhaseNow());
		Next();
	}
	else if (Step == 5 && Wait > 3.f) { Shot(TEXT("3_caserme")); Next(); }
	else if (Step == 6 && Wait > 1.f)
	{
		const FCityInfo& CI = L->Cities[City];
		DamageGenerator(S, CI.FirstPoint, 1e6f, F);
		UE_LOG(LogTemp, Display, TEXT("EyeRisikoTest: scudo del palazzo giu': fase %s (deve essere 3), prendibile %d (1)"), *PhaseNow(), CanTake(this, CI.FirstPoint, F) ? 1 : 0);
		Go(L->Points[CI.FirstPoint].BarracksFeet() + FVector(100.f, 60.f, 60.f), L->Points[CI.FirstPoint].BarracksDoor());
		// niente difensori: qui si prova il rettangolo, non la mira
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

// -EyeLuoghiTest (circa 70 s): i luoghi della conquista come li vive il giocatore: la metro fino a una citta' nemica, il
// mercante della banchina, un avamposto assoldato, una torre presa stando li', il gigante di guardia a una citta' che vale.
void AEyeWar::LuoghiTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, Wait = 0.f;
	static int32 Step = 0;
	static FPlace Place;
	T += Dt;
	Wait += Dt;
	AEyeNetState* NS = AEyeNetState::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!NS || !L || !W || NS->Conquest.Turn < 1 || T < 12.f) { return; }
	const int32 F = Me->GetFaction();
	Me->bGodMode = true;
	auto Next = [&]() { ++Step; Wait = 0.f; };
	auto Shot = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Luoghi_%s"), Name), true, false); };
	auto Trader = [&](bool bMetro)
	{
		AEyeTerraEnemy* Best = nullptr;
		float BestD = 9000.f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->NpcName.IsEmpty() || (It->TraderKind >= 2) != bMetro) { continue; }
			const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation());
			if (D < BestD) { BestD = D; Best = *It; }
		}
		return Best;
	};
	auto Find = [&](EyePosts::EKind Kind)
	{
		TArray<FPlace> Near;
		const FVector At = Me->GetActorLocation();
		W->GetGen().PlacesNear(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize), 6000, Near);
		float BestD = 1e30f;
		bool bOk = false;
		for (const FPlace& P : Near)
		{
			const float D = FVector::Dist2D(AEyeTerraPlaces::PlaceLocation(P), At);
			if (EyePosts::KindOf(P.Type) == Kind && D < BestD) { BestD = D; Place = P; bOk = true; }
		}
		return bOk;
	};
	auto GoPlace = [&]() { const FVector C = AEyeTerraPlaces::PlaceLocation(Place); FVector P = C + FVector(-Place.Radius * VoxelSize * 0.8f, 0.f, 300.f); if (W->IsGeneratedAt(P)) { P.Z = W->GroundZ(P) + 120.f; } Me->Teleport(P); Me->SetView((C - P).Rotation().Yaw, 5.f); };
	auto Panel = [&]() { FString A, B; float Pr = 0.f; int32 O = -1; const bool b = EyePosts::GetPanel(Me, A, B, Pr, O); return b ? FString::Printf(TEXT("[%s | %s | %.2f | di %d]"), *A, *B, Pr, O) : FString(TEXT("[niente]")); };
	if (Step == 0)
	{
		TArray<EyePosts::FLine> Lines;
		EyePosts::MetroLines(Me, Lines);
		const EyePosts::FLine* To = Lines.FindByPredicate([F](const EyePosts::FLine& X) { return X.Owner != F; });
		if (!To && Lines.Num()) { To = &Lines[0]; }
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: %d linee della metro da qui"), Lines.Num());
		if (To) { EyePosts::Ride(Me, *To); }
		Next();
	}
	else if (Step == 1 && Wait > 9.f)
	{
		AEyeTerraEnemy* E = Trader(true);
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: banchina a %s, sottoterra di %.0f m, mercante %s"), *Me->GetActorLocation().ToString(), (W->GroundZ(Me->GetActorLocation()) - Me->GetActorLocation().Z) / 100.f, E ? *E->NpcName : TEXT("nessuno"));
		Shot(TEXT("1_metro"));
		Next();
	}
	else if (Step == 2 && Wait > 0.6f) { if (AEyeTerraEnemy* E = Trader(true)) { Me->OpenMenu(EEyeMenu::Trade, E); } Next(); }
	else if (Step == 3 && Wait > 1.5f) { Shot(TEXT("2_mercante_metro")); Next(); }
	else if (Step == 4 && Wait > 0.6f)
	{
		Me->CloseMenu();
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: avamposto trovato %d"), Find(EyePosts::Camp) ? 1 : 0);
		GoPlace();
		Next();
	}
	else if (Step == 5 && Wait > 9.f) { GoPlace(); UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: %s pannello %s"), PlaceName(Place.Type), *Panel()); Shot(TEXT("3_avamposto")); Next(); }
	else if (Step == 6 && Wait > 0.6f) { AEyeTerraEnemy* E = Trader(false); UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: mercante dell'avamposto %s"), E ? *E->NpcName : TEXT("nessuno")); if (E) { Me->OpenMenu(EEyeMenu::Trade, E); } Next(); }
	else if (Step == 7 && Wait > 1.5f) { Shot(TEXT("4_assolda")); Next(); }
	else if (Step == 8 && Wait > 0.6f)
	{
		Me->CloseMenu();
		Me->GetInv().Add(EyeItems::Teeth, EyePosts::HirePrice);
		const int32 Had = Me->GetInv().Get(EyeItems::Teeth);
		EyePosts::Hire(Me);
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: assoldato, ora e' di %d (deve essere %d), denti %d -> %d"), EyePosts::OwnerOf(this, Place.Id), F, Had, Me->GetInv().Get(EyeItems::Teeth));
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: torre trovata %d"), Find(EyePosts::Tower) ? 1 : 0);
		GoPlace();
		Next();
	}
	else if (Step == 9 && Wait > 8.f) { GoPlace(); UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: %s pannello %s"), PlaceName(Place.Type), *Panel()); Next(); }
	else if (Step == 10)
	{
		// si levano gli ostili, poi si conta quanto ci mette a cambiare padrone
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostile() && FVector::Dist2D(It->GetActorLocation(), Me->GetActorLocation()) < 30000.f) { It->Destroy(); } }
		static bool bShot = false;
		if (Wait > 7.f && !bShot) { bShot = true; Shot(TEXT("5_torre")); }
		if (EyePosts::OwnerOf(this, Place.Id) == F || Wait > 22.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: torre di %d dopo %.0f s (deve essere %d), pannello %s"), EyePosts::OwnerOf(this, Place.Id), Wait, F, *Panel()); Next(); }
	}
	else if (Step == 11)
	{
		int32 City = -1;
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (L->Cities[c].Bonus == EBonus::Capital && !IsFriendly(this, c, F) && CityGovernor(this, c) != Neutral) { City = c; } }
		if (City >= 0) { const FCityInfo& CI = L->Cities[City]; Me->Teleport(CI.Center() + FVector(-(CI.BattleRadius() + 20000.f), 0.f, 3000.f)); Me->SetView(0.f, 0.f); }
		Next();
	}
	else if (Step == 12 && Wait > 12.f)
	{
		int32 N = 0;
		float D = -1.f;
		for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { if (!It->IsDead()) { ++N; D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()); Me->SetView((It->GetActorLocation() - Me->GetActorLocation()).Rotation().Yaw, 5.f); } }
		UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: giganti di guardia %d, a %.0f m"), N, D / 100.f);
		Next();
	}
	else if (Step == 13 && Wait > 1.f) { Shot(TEXT("6_gigante")); Next(); }
	else if (Step == 14 && Wait > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuoghiTest: fine, %.0f s"), T); FGenericPlatformMisc::RequestExit(false); Next(); }
}
