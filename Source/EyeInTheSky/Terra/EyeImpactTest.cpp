// (Claude di Simo) -EyeImpattoTest: un bandito per ogni tipo di colpo, in fila, su Terra e poi su una luna: quanto vola, quanto in alto,
// per quanto tempo (Saved/Impatti.txt, foto Impatti_*). Suona anche tutte le voci delle armi: chi manca finisce nel log ("Suono mancante").
#include "Terra/EyeArsenal.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVoxelWorld.h"

#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void EyeImpactTest(AEyeSurvivor* Me, float Dt)
{
	using namespace EyeTerra;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
	UEyeSfx* S = UEyeSfx::Get(Me);
	if (!W || !D || !S || !Me->IsReady()) { return; }
	struct FTry { FString Name; uint8 Hit; float Force; float Damage; TWeakObjectPtr<AEyeTerraEnemy> E; FVector From = FVector::ZeroVector; float Top = 0.f, Air = 0.f; };
	static TArray<FTry> Tries;
	static float T = 0.f;
	static int32 Step = 0, Where = 0;
	static FVector At;
	static FString Out;
	Me->bGodMode = true;
	T += Dt;
	const int32 Bodies[2] = { 0, MoonBody(0, 0) };
	auto Next = [] { T = 0.f; ++Step; };
	auto Floor = [&](const FVector& P) { return FVector(P.X, P.Y, W->GetGen().SampleNow(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height * VoxelSize); };
	switch (Step)
	{
	case 0:
		if (T < 8.f) { return; }
		for (int32 s = 0; s < EyeArsenal::NumSlots; ++s) { S->Play2D(EyeArsenal::ShotSound(-1, s), 0.1f); }
		for (int32 i = 0; i < EyeArsenal::Num(); ++i) { S->Play2D(EyeArsenal::ShotSound(i, 0), 0.1f); }
		for (int32 s = 0; s < 4; ++s)
		{
			for (int32 k = 0; k < EyeHordeKind::Num; ++k) { S->Play2D(EyeImpact::SoldierShot(s, k), 0.1f); }
			for (const TCHAR* B : { TEXT("vei_carro"), TEXT("vei_gundam"), TEXT("vei_mitragliera") }) { S->Play2D(EyeImpact::VehicleShot(B, s), 0.1f); }
			S->Play2D(EyeImpact::ShipShot(s), 0.1f);
		}
		for (const TCHAR* N : { TEXT("vei_razzo"), TEXT("torretta"), TEXT("torretta_pesante"), TEXT("reload_cella"), TEXT("reload_ghiandola"), TEXT("hit_carne"), TEXT("hit_tonfo"), TEXT("hit_brucia"), TEXT("hit_scossa"), TEXT("hit_acido"), TEXT("hit_corazza") }) { S->Play2D(N, 0.1f); }
		for (int32 i = 0; i < EyeArsenal::Num(); ++i)
		{
			const EyeArsenal::FWeapon& G = EyeArsenal::Get(i);
			UE_LOG(LogTemp, Display, TEXT("EyeImpatto arma %s: colpo %s forza %.2f suono %s"), G.Name, EyeImpact::Style(EyeImpact::HitFor(i, G.Slot)).Name, EyeImpact::ForceFor(G.Damage, G.Pellets), *EyeArsenal::ShotSound(i, G.Slot).ToString());
		}
		Next();
		break;
	case 1:
		At = Floor(Where ? AEyeTerraPlaces::PlaceLocation(FGenerator::MoonBaseOf(Bodies[1])) + FVector(-9000.0, -5000.0, 0.0) : FVector(PlanetCenterX(Bodies[0]) - 60000.0, 42000.0, 0.0));
		Me->Teleport(At + FVector(-1500.f, 0.f, 150.f));
		Me->SetView(0.f, 4.f);
		Next();
		break;
	case 2:
	{
		if (T < 16.f) { return; }
		Tries.Reset();
		int32 n = 0;
		for (uint8 h = EyeImpact::Light; h < EyeImpact::Num; ++h, ++n)
		{
			FTry& R = Tries.AddDefaulted_GetRef();
			R.Hit = h; R.Name = EyeImpact::Style(h).Name;
			R.Force = h == EyeImpact::Shell ? EyeImpact::VehicleForce(h, 160.f) : 1.f;
			R.Damage = 125.f;
			const FVector P = W->IsGeneratedAt(At) ? At + FVector(0, (n - 12) * (Where ? 130.0 : 40.0), 0) : At;
			R.E = D->SpawnEnemy(EEyeEnemyKind::Bandit, FVector(P.X, P.Y, W->GroundZ(P) + 5.f));
		}
		Next();
		break;
	}
	case 3:
		if (T < 0.8f) { return; }
		UE_LOG(LogTemp, Display, TEXT("EyeImpatto posto %d: At %s, giocatore %s, primo %s"), Where, *At.ToString(), *Me->GetActorLocation().ToString(), Tries[0].E.IsValid() ? *Tries[0].E->GetActorLocation().ToString() : TEXT("sparito"));
		for (FTry& R : Tries)
		{
			AEyeTerraEnemy* E = R.E.Get();
			if (!E) { continue; }
			R.From = E->GetActorLocation();
			FHitResult H;
			H.ImpactPoint = E->GetCenter();
			H.Component = E->DebugTorso();
			EyeImpact::FScope Blow(R.Hit, R.Force, FVector::ForwardVector);
			for (int32 k = 0; k < 6 && !E->IsDead(); ++k) { E->TakeDamage(R.Damage, FPointDamageEvent(R.Damage, H, FVector::ForwardVector, nullptr), nullptr, Me); }
		}
		Next();
		break;
	case 4:
	{
		static int32 ShotOf = -1;
		const bool bShot = ShotOf == Where;
		if (!bShot && T > 0.33f) { ShotOf = Where; FScreenshotRequest::RequestScreenshot(Where ? TEXT("Impatti_luna.png") : TEXT("Impatti_terra.png"), true, false); }
		for (FTry& R : Tries)
		{
			if (const AEyeTerraEnemy* E = R.E.Get()) { R.Top = FMath::Max(R.Top, float(E->GetActorLocation().Z - R.From.Z)); if (E->IsFlyingBody()) { R.Air += Dt; } }
		}
		if (T < (Where ? 14.f : 5.f)) { return; }
		Out += FString::Printf(TEXT("%s, gravita' %.0f\r\n"), *Planet(Bodies[Where]).Name, GravityOf(Bodies[Where]));
		for (const FTry& R : Tries)
		{
			const AEyeTerraEnemy* E = R.E.Get();
			Out += E ? FString::Printf(TEXT("  %-16s morto %d  indietro %6.1f m  alto %5.1f m  in aria %4.1f s\r\n"), *R.Name, E->IsDead() ? 1 : 0, (E->GetActorLocation().X - R.From.X) / 100.0, R.Top / 100.f, R.Air) : FString::Printf(TEXT("  %-16s sparito\r\n"), *R.Name);
			if (R.E.IsValid()) { R.E->Destroy(); }
		}
		if (++Where < 2) { Step = 1; T = 0.f; return; }
		FFileHelper::SaveStringToFile(Out + S->Report(), *(FPaths::ProjectSavedDir() / TEXT("Impatti.txt")));
		UE_LOG(LogTemp, Display, TEXT("EyeImpattoTest: fine"));
		FPlatformMisc::RequestExit(false);
		Next();
		break;
	}
	default: break;
	}
}

// (Claude di Simo) -EyeMorteTest: un soldato per fazione visto di fianco, ucciso in quattro modi (fucile al petto, colpo leggero, pompa, alle
// spalle); foto in sequenza Morte_<modo>_<istante>.png, per vedere come cadono.
void EyeDeathTest(AEyeSurvivor* Me, float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
	if (!W || !D || !Me->IsReady()) { return; }
	static float T = 0.f;
	static int32 Step = 0, Way = 0, Shot = 0;
	static FVector At;
	static TWeakObjectPtr<AEyeTerraEnemy> E[3];
	static const uint8 Hits[4] = { EyeImpact::Rifle, EyeImpact::Light, EyeImpact::Buckshot, EyeImpact::Rifle };
	static const float When[5] = { 0.02f, 0.2f, 0.45f, 0.9f, 2.6f };
	Me->bGodMode = true;
	T += Dt;
	if (Step == 0)
	{
		if (T < 8.f) { return; }
		At = FVector(EyeTerra::PlanetCenterX(0) - 60000.0, 42000.0, 0.0);
		At.Z = W->GroundZ(At);
		Me->Teleport(At + FVector(150.f, -850.f, 60.f));
		T = 0.f; Step = 1;
	}
	else if (Step == 1)
	{
		if (T < (Way ? 0.3f : 14.f)) { return; }
		if (!W->IsGeneratedAt(At)) { return; }
		for (int32 i = 0; i < 3; ++i)
		{
			FVector P = At + FVector((i - 1) * 420.0, 0.0, 0.0);
			P.Z = W->GroundZ(P) + 4.f;
			E[i] = D->SpawnEnemy(EEyeEnemyKind::Bandit, P);
			if (E[i].IsValid()) { E[i]->MakeSoldier(i, false); E[i]->SetPost(P, 180.f, false); E[i]->SetActorRotation(FRotator(0.f, 180.f, 0.f)); }
		}
		T = 0.f; Step = 2;
	}
	else if (Step == 2)
	{
		FVector Eye = At + FVector(150.f, -850.f, 0.f);
		Eye.Z = W->GroundZ(Eye) + 10.f;
		Me->Teleport(Eye);
		Me->SetView(90.f, -6.f);
		if (T < 0.7f) { return; }
		const FVector Dir = Way == 3 ? -FVector::ForwardVector : FVector::ForwardVector;
		for (auto& X : E)
		{
			AEyeTerraEnemy* N = X.Get();
			if (!N) { continue; }
			N->SetActorRotation(FRotator(0.f, 180.f, 0.f));
			FHitResult H;
			H.ImpactPoint = N->GetCenter();
			H.Component = N->DebugTorso();
			EyeImpact::FScope Blow(Hits[Way], 1.f, Dir);
			for (int32 k = 0; k < 8 && !N->IsDead(); ++k) { N->TakeDamage(60.f, FPointDamageEvent(60.f, H, Dir, nullptr), nullptr, Me); }
		}
		T = 0.f; Shot = 0; Step = 3;
	}
	else if (Step == 3)
	{
		if (Shot < 5 && T >= When[Shot]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Morte_%d_%d.png"), Way, Shot), false, false); ++Shot; }
		if (T < 3.f) { return; }
		for (auto& X : E) { if (X.IsValid()) { X->Destroy(); } }
		T = 0.f; Step = 1;
		if (++Way >= 4) { UE_LOG(LogTemp, Display, TEXT("EyeMorteTest: fine")); FPlatformMisc::RequestExit(false); Step = 9; }
	}
}
