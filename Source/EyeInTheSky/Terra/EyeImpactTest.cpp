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
#include "EngineUtils.h"
#include "Net/EyeNet.h"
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
// (Claude di Simo) -EyeMorteTest [-EyeMorteChi=0 Seguaci, 1 Fedeli, 2 Fnord, 3 bandito] [-EyeMorteDado=variante]: un soldato visto di fianco,
// ucciso in sei modi (fucile al petto, leggero, pallettoni, fucile alle spalle, fuoco, scossa); la telecamera lo segue; foto Morte<chi>_<modo>_<istante>.
void EyeDeathTest(AEyeSurvivor* Me, float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
	if (!W || !D || !Me->IsReady()) { return; }
	static float T = 0.f;
	static int32 Step = 0, Shot = 0, First = 0;
	static int32 Way = [] { int32 N = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeMorteDa="), N); First = N; return N; }();   // da quale modo cominciare
	static FVector At, Look;
	static TWeakObjectPtr<AEyeTerraEnemy> E;
	static const int32 Who = [] { int32 N = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeMorteChi="), N); return N; }();
	static const uint8 Hits[6] = { EyeImpact::Rifle, EyeImpact::Light, EyeImpact::Buckshot, EyeImpact::Rifle, EyeImpact::Fire, EyeImpact::Shock };
	static const float When[6] = { 0.08f, 0.35f, 0.7f, 1.05f, 1.45f, 2.8f };
	static const bool bNet = FParse::Param(FCommandLine::Get(), TEXT("EyeMorteRete"));   // in due: il secondo giocatore guarda e fotografa (MorteR...)
	if (bNet && !Me->IsLocallyControlled()) { return; }
	const bool bWatch = EyeNet::IsClient(Me);
	Me->bGodMode = true;
	T += Dt;
	auto Film = [&]
	{
		if (E.IsValid()) { Look = E->GetActorLocation(); }
		FVector Eye = Look + FVector(60.f, -430.f, 0.f);
		Eye.Z = FMath::Max(W->GroundNear(Eye, 100.f), (float)At.Z) + 5.f;
		Me->Teleport(Eye);
		const FRotator V = (Look + FVector(60.f, 0.f, 55.f) - Eye - FVector(0.f, 0.f, 165.f)).Rotation();
		Me->SetView(V.Yaw, V.Pitch);
	};
	if (Step == 0)
	{
		if (T < 8.f) { return; }
		At = FVector(EyeTerra::PlanetCenterX(0) - 60000.0, 42000.0, 0.0);
		At.Z = W->GroundZ(At);
		Look = At;
		Me->Teleport(At + FVector(0.f, -430.f, 60.f));
		T = 0.f; Step = bWatch ? 5 : 1;
	}
	else if (Step == 5)
	{
		if (!E.IsValid())
		{
			for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { if (!It->IsDead() && FVector::Dist2D(It->GetActorLocation(), At) < 700.0 && It->DebugTorso()) { E = *It; Shot = 0; break; } }
			if (E.IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeMorteTest: vedo il soldato %d"), Way); } else { return; }
		}
		Film();
		if (Shot < 6 && E->IsDead() && E->GetCorpseAge() >= When[Shot])
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("MorteR%d_%d_%d.png"), Who, Way, Shot), false, false);
			if (++Shot == 6) { UE_LOG(LogTemp, Display, TEXT("EyeMorteTest: qui %d %s"), Way, *E->DeathInfo()); ++Way; }
		}
	}
	else if (Step == 1)
	{
		TArray<AEyeSurvivor*> All;
		if (bNet) { EyeNet::Survivors(Me, All); if (All.Num() < 2) { T = 0.f; return; } }
		if (T < (Way != First ? 0.1f : (bNet ? 24.f : 13.f)) || !W->IsGeneratedAt(At)) { return; }
		FVector P = At + FVector(0.0, (Way % 3) * 220.0, 0.0);
		P.Z = W->GroundNear(P, 200.f) + 2.f;
		E = D->SpawnEnemy(EEyeEnemyKind::Bandit, P);
		if (E.IsValid()) { if (Who < 3) { E->MakeSoldier(Who, false); } E->SetPost(P, 180.f, false); E->SetActorRotation(FRotator(0.f, 180.f, 0.f)); }
		T = 0.f; Step = 2;
	}
	else if (Step == 2)
	{
		Film();
		if (T < (bNet ? 2.f : 0.35f)) { return; }
		const FVector Dir = Way == 3 ? -FVector::ForwardVector : FVector::ForwardVector;
		if (AEyeTerraEnemy* N = E.Get())
		{
			FHitResult H;
			H.ImpactPoint = N->GetCenter();
			// -EyeMorteTesta: alla testa; -EyeMorteGradino: un gradino dove finira' la testa
			static const bool bHead = FParse::Param(FCommandLine::Get(), TEXT("EyeMorteTesta")), bStep = FParse::Param(FCommandLine::Get(), TEXT("EyeMorteGradino"));
			H.Component = bHead ? N->DebugHead() : N->DebugTorso();
			if (bStep) { for (int32 x = 4; x <= 7; ++x) { for (int32 y = -2; y <= 1; ++y) { W->SetVoxel(AEyeVoxelWorld::ToVoxel(N->GetActorLocation() + FVector(x * 50.0, y * 50.0, 25.0)), EyeTerra::Dirt); } } }
			EyeImpact::FScope Blow(Hits[Way], 1.f, Dir);
			for (int32 k = 0; k < 12 && !N->IsDead(); ++k) { N->TakeDamage(40.f, FPointDamageEvent(40.f, H, Dir, nullptr), nullptr, Me); }
		}
		T = 0.f; Shot = 0; Step = 3;
	}
	else if (Step == 3)
	{
		Film();
		if (Shot < 6 && E.IsValid() && E->GetCorpseAge() >= When[Shot]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Morte%d_%d_%d.png"), Who, Way, Shot), false, false); ++Shot; }
		if (T < 12.f && Shot < 6) { return; }
		if (Shot == 6) { ++Shot; T = bNet ? 11.f : 11.7f; if (E.IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeMorteTest: qui %d %s"), Way, *E->DeathInfo()); } return; }
		if (T < 12.f) { return; }
		if (E.IsValid()) { E->Destroy(); }
		T = 0.f; Step = 1;
		if (++Way >= 6) { UE_LOG(LogTemp, Display, TEXT("EyeMorteTest: fine")); FPlatformMisc::RequestExit(false); Step = 9; }
	}
}
