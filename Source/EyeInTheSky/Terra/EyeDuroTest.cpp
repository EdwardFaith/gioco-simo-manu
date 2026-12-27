// EYE IN THE SKY - (Claude di Manu) DUE PROVE.
//  -EyeCannoniTest: quante cannonate regge un incrociatore (dallo scafo e dai motori); poi si vola attorno a un incrociatore nemico,
//   venti secondi dritti e venti virando: quanti colpi prendi e quanto scudo e scafo ti restano. Con -EyeCannoniCasa: con la nave-casa.
//  -EyeAngeliTest: tre angeli (serafino, ruota, celeste) abbattuti in volo: il buco e il corpo che resta.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

namespace
{
	void Shot(const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); }

	void Cannons(AEyeTerraBase* Base, AEyeSurvivor* Me, float Dt)
	{
		static const bool bHomeShip = FParse::Param(FCommandLine::Get(), TEXT("EyeCannoniCasa"));
		static int32 Step = 0, Foe = -1, Hits0 = 0, Fired0 = 0;
		static float ST = 0.f, Yaw = 0.f;
		static AEyeWingShip* W = nullptr;
		AEyeSkyWar* Sky = AEyeSkyWar::Get(Base);
		ST += Dt;
		if (!Sky || Step >= 99) { return; }
		auto Next = [&](int32 N) { Step = N; ST = 0.f; };
		if (Step == 0 && ST > 6.f)
		{
			for (int32 i = 0; i < Sky->NumCapitals(); ++i) { if (Sky->GetCapitalSide(i) != Me->GetFaction() && !Sky->IsCapitalSinking(i)) { Foe = i; } }
			if (Foe < 0) { UE_LOG(LogTemp, Error, TEXT("EyeCannoni: nessun incrociatore nemico")); Next(90); return; }
			Next(1);
		}
		else if (Step == 1 || Step == 3)
		{
			// a 700 m dal fianco, di traverso, a 60 m/s
			const FVector C = Sky->GetCapitalCenter(Foe);
			const FVector At = C + FVector(-60000.f, Step == 1 ? 70000.f : -70000.f, 6000.f);
			Yaw = 0.f;
			if (bHomeShip)
			{
				if (Step == 1) { FVector Cab; FRotator L; if (Base->GetShipCabin(Cab, L)) { Me->Teleport(Cab); } Base->DebugLaunch(Me); if (!Base->IsFlying()) { UE_LOG(LogTemp, Error, TEXT("EyeCannoni: la nave-casa non parte")); Next(90); return; } }
				Base->DebugPlace(At, Yaw, 6000.f, Me);
			}
			else
			{
				W = AEyeWingShip::DebugCall(Me, At);
				if (W && AEyeWingShip::PilotedBy(Me) != W) { W->SitDownPublic(Me); }
				if (W) { W->Heal(); W->JumpTo(At, Yaw, 6000.f); }
			}
			Hits0 = Sky->SalvoHits;
			Fired0 = Sky->SalvosFired;
			Next(Step + 1);
		}
		else if (Step == 2 || Step == 4)
		{
			// dritti (2) o virando forte ogni secondo (4): la rotta la tiene la prova
			const bool bWeave = Step == 4;
			const float Y = bWeave ? FMath::Sin(ST * 1.9f) * 75.f : 0.f;
			const float Z = bWeave ? FMath::Cos(ST * 1.3f) * 35.f : 0.f;
			const FVector V = FRotator(Z, Y, 0.f).Vector() * 6000.f;
			if (bHomeShip) { Base->DebugPlace(Base->GetShipCenter() + V * Dt, Y, 6000.f, Me); }
			else if (W && !W->IsFallingPublic()) { W->JumpTo(W->GetPos() + V * Dt, Y, 6000.f); }
			static float Said = 0.f;
			if ((Said += Dt) > 5.f) { Said = 0.f; UE_LOG(LogTemp, Display, TEXT("EyeCannoni:   %.0f s, salve %d, scoppi addosso %d, scudo %.0f scafo %.0f"), ST, Sky->SalvosFired - Fired0, Sky->SalvoHits - Hits0, bHomeShip ? Base->GetShipShield() : (W ? W->GetShield() : 0.f), bHomeShip ? Base->GetShipHull() : (W ? W->GetHull() : 0.f)); }
			static int32 Snap = 0;
			if (Snap < Step / 2 && Sky->SalvosFired > Fired0 && ST > 4.f) { Snap = Step / 2; Shot(bWeave ? TEXT("Cannoni_virando") : TEXT("Cannoni_dritto")); }
			const bool bDown = bHomeShip ? Base->IsWrecking() : (!W || W->IsFallingPublic());
			if (ST > 20.f || bDown)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeCannoni: %s %s: %.0f s, salve %d, scoppi addosso %d, scudo %.0f scafo %.0f, abbattuta %d"), bHomeShip ? TEXT("nave-casa") : TEXT("navetta"), bWeave ? TEXT("VIRANDO") : TEXT("DRITTI"), ST, Sky->SalvosFired - Fired0, Sky->SalvoHits - Hits0, bHomeShip ? Base->GetShipShield() : (W ? W->GetShield() : 0.f), bHomeShip ? Base->GetShipHull() : (W ? W->GetHull() : 0.f), bDown ? 1 : 0);
				Next(bWeave ? 10 : 3);
			}
		}
		else if (Step == 10)
		{
			// quante cannonate della nave (quelle vere: TakeShot grande) per buttarlo giu', mirando a caso
			static int32 N = 0, In = 0;
			for (int32 k = 0; k < 6 && !Sky->IsCapitalSinking(Foe); ++k)
			{
				const FVector C = Sky->GetCapitalCenter(Foe) + FVector(FMath::FRandRange(-0.45f, 0.45f) * Sky->GetCapitalLength(Foe), 0.f, FMath::FRandRange(-2500.f, 4000.f));
				const FVector From = C + FRotator(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 60000.f;
				FVector H;
				++N;
				if (Sky->RayHit(From, (C - From).GetSafeNormal(), 120000.f, H)) { Sky->TakeShot(H, true); ++In; }
			}
			if (Sky->IsCapitalSinking(Foe) || N > 4000) { UE_LOG(LogTemp, Display, TEXT("EyeCannoni: l'incrociatore cade dopo %d cannonate a segno (%d tirate), vita %.2f"), In, N, Sky->GetCapitalHealth01(Foe)); Next(90); }
		}
		else if (Step == 90 && ST > 1.5f) { UE_LOG(LogTemp, Display, TEXT("EyeCannoni: FINE")); Step = 99; FGenericPlatformMisc::RequestExit(false); }
	}

	/** Il giocatore si mette dove il corpo A si vede: 12 direzioni, tre distanze, il punto piu' alto con la vista libera. */
	void LookAtBody(const AEyeVoxelWorld* W, AEyeSurvivor* Me, const FVector& A, float Near)
	{
		FVector Best = A + FVector(-Near, 0.f, 0.f);
		float Top = -1e9f;
		for (int32 k = 0; k < 36; ++k)
		{
			FVector Q = A + FRotator(0.f, (k % 12) * 30.f, 0.f).Vector() * Near * (1.f + 0.5f * (k / 12));
			Q.Z = W->GroundZ(Q + FVector(0.f, 0.f, 5000.f)) + 10.f;
			const FVector Eye = Q + FVector(0.f, 0.f, 165.f), Way = A + FVector(0.f, 0.f, Near * 0.15f) - Eye;
			FIntVector V; FVector H, N; float D = 0.f;
			if (W->Raycast(Eye, Way.GetSafeNormal(), Way.Size() * 0.85f, V, H, N, D)) { continue; }
			if (Q.Z > Top) { Top = Q.Z; Best = Q; }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeAngeli: guardo il corpo da %.0f m, vista libera %d"), FVector::Dist(Best, A) / 100.f, Top > -1e8f ? 1 : 0);
		Me->Teleport(Best);
		const FRotator R = (A - Best - FVector(0.f, 0.f, 165.f)).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
	}

	void Angels(AEyeTerraBase* Base, AEyeSurvivor* Me, float Dt)
	{
		static int32 Step = 0;
		static float ST = 0.f;
		static TWeakObjectPtr<AEyeTerraEnemy> E[3];
		static FVector Spot[3];
		static float Was[3];
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Base);
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Base);
		ST += Dt;
		if (!W || !D || Step >= 99) { return; }
		auto Next = [&](int32 N) { Step = N; ST = 0.f; };
		const FVector P = Me->GetActorLocation();
		if (Step == 0 && ST > 5.f)
		{
			// in campagna, fuori dalla citta': si vede bene il terreno
			Me->Teleport(FVector(P.X + 90000.f, P.Y, 9000.f));
			Next(1);
		}
		else if (Step == 1 && ST > 5.f)
		{
			static const EEyeEnemyKind K[3] = { EEyeEnemyKind::Seraph, EEyeEnemyKind::Wheel, EEyeEnemyKind::Celestial };
			for (int32 i = 0; i < 3; ++i)
			{
				FVector At = P + FVector(2600.f, (i - 1) * 1700.f, 0.f);
				At.Z = W->GroundZ(At);
				Spot[i] = At;
				Was[i] = At.Z;
				E[i] = D->SpawnEnemy(K[i], At + FVector(0.f, 0.f, 2200.f));
				if (E[i].IsValid()) { E[i]->SetTeam((uint8)(EyeTeam::FactionFirst + 1), false); }
			}
			Me->SetView(0.f, 22.f);
			Next(2);
		}
		else if (Step == 2 && ST > 1.5f) { Shot(TEXT("Angeli_1_volo")); Next(20); }
		else if (Step >= 20 && Step < 24)
		{
			// (Claude di Simo) da vicino, uno alla volta; per ultima la ruota senza meta' degli occhi e il serafino con la maschera rotta
			static TWeakObjectPtr<ACameraActor> Cam;
			static bool bShot = false;
			APlayerController* PC = Base->GetWorld()->GetFirstPlayerController();
			const int32 i = Step == 23 ? 0 : Step - 20;
			if (!PC || !E[i].IsValid()) { Next(Step == 23 ? 3 : Step + 1); return; }
			if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = Base->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); PC->SetViewTarget(Cam.Get()); }
			if (Step == 23 && ST < 0.1f && !bShot) { E[0]->DebugHurt(500.f); }
			const FVector A = E[i]->GetActorLocation(), F = i == 1 ? E[i]->GetActorRotation().Vector() : (E[i]->DebugEye() - A).GetSafeNormal2D();
			const FVector From = A + FRotator(0.f, F.Rotation().Yaw + 28.f, 0.f).Vector() * (i == 0 ? 900.f : 1150.f) + FVector(0.f, 0.f, i == 2 ? -150.f : 60.f);
			if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (A - From).Rotation()); }
			static const TCHAR* Nm[4] = { TEXT("Angeli_vicino_serafino"), TEXT("Angeli_vicino_ruota"), TEXT("Angeli_vicino_campana"), TEXT("Angeli_vicino_maschera") };
			if (ST > 2.5f && !bShot) { bShot = true; Shot(Nm[Step - 20]); }
			if (ST > 3.2f) { bShot = false; if (Step == 23) { PC->SetViewTarget(Me); Next(3); } else { Next(Step + 1); } }
		}
		else if (Step == 3 && ST > 0.4f)
		{
			for (int32 i = 0; i < 3; ++i) { if (E[i].IsValid()) { Spot[i] = E[i]->GetActorLocation(); E[i]->DebugKill(FVector(0.3f, 0.2f, -1.f)); } }
			Next(4);
		}
		else if (Step == 4 && ST > 0.9f) { Shot(TEXT("Angeli_2_cade")); Next(5); }
		else if (Step == 5 && ST > 4.f)
		{
			Me->SetView(0.f, -14.f);
			for (int32 i = 0; i < 3; ++i)
			{
				if (!E[i].IsValid()) { UE_LOG(LogTemp, Error, TEXT("EyeAngeli: %d SPARITO"), i); continue; }
				const FVector A = E[i]->GetActorLocation();
				UE_LOG(LogTemp, Display, TEXT("EyeAngeli: %d a terra %d, il suolo era a %.0f, adesso sotto di lui %.0f (buco di %.0f cm), corpo a quota %.0f"), i, E[i]->HasLandedDead() ? 1 : 0, Was[i], W->GroundZ(A + FVector(0.f, 0.f, 300.f)), Was[i] - W->GroundZ(A + FVector(0.f, 0.f, 300.f)), A.Z);
			}
			Next(6);
		}
		else if (Step == 6 && ST > 0.5f) { Shot(TEXT("Angeli_3_a_terra")); Next(7); }
		else if (Step == 7 && ST > 0.5f)
		{
			if (E[0].IsValid()) { LookAtBody(W, Me, E[0]->GetActorLocation(), 700.f); }
			Next(8);
		}
		else if (Step == 8 && ST > 1.f) { Shot(TEXT("Angeli_4_da_vicino")); Next(9); }
		else if (Step == 9 && ST > 12.f)
		{
			int32 N = 0;
			for (int32 i = 0; i < 3; ++i) { N += E[i].IsValid() ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeAngeli: %s dopo 15 secondi i corpi ancora li' sono %d su 3"), N == 3 ? TEXT("OK") : TEXT("NO"), N);
			Shot(TEXT("Angeli_5_dopo"));
			Next(10);
		}
		else if (Step == 10 && ST > 1.f)
		{
			// un angelo della battaglia nel cielo (i caccia dei Fedeli) che cade a 45 m da te
			AEyeSkyWar* Sky = AEyeSkyWar::Get(Base);
			FVector At = P + FVector(-4500.f, 0.f, 0.f);
			At.Z = W->GroundZ(At) + 6500.f;
			Spot[0] = At;
			const bool bDrop = Sky && Sky->DebugDropAngel(At);
			UE_LOG(LogTemp, Display, TEXT("EyeAngeli: caduto uno dal cielo: %d"), bDrop ? 1 : 0);
			Me->SetView(180.f, 20.f);
			Next(11);
		}
		else if (Step == 11 && ST > 1.1f) { Shot(TEXT("Angeli_6_dal_cielo")); Next(12); }
		else if (Step == 12 && ST > 7.f)
		{
			AEyeSkyWar* Sky = AEyeSkyWar::Get(Base);
			UE_LOG(LogTemp, Display, TEXT("EyeAngeli: %s corpi dal cielo rimasti a terra: %d"), Sky && Sky->Wrecks.Num() > 0 ? TEXT("OK") : TEXT("NO"), Sky ? Sky->Wrecks.Num() : 0);
			if (Sky && Sky->Wrecks.Num() > 0)
			{
				LookAtBody(W, Me, Sky->Wrecks.Last().At, 2000.f);
			}
			Next(13);
		}
		else if (Step == 13 && ST > 9.f) { Shot(TEXT("Angeli_7_cratere")); Next(14); }
		else if (Step == 14 && ST > 1.5f) { UE_LOG(LogTemp, Display, TEXT("EyeAngeli: FINE")); Step = 99; FGenericPlatformMisc::RequestExit(false); }
	}
}

void EyeDuroTest(AEyeTerraBase* Base, float Dt)
{
	static const bool bCannons = FParse::Param(FCommandLine::Get(), TEXT("EyeCannoniTest"));
	static const bool bAngels = FParse::Param(FCommandLine::Get(), TEXT("EyeAngeliTest"));
	if (!bCannons && !bAngels) { return; }
	const APlayerController* PC = Base->GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!Me || !Me->IsReady()) { return; }
	if (bCannons) { Cannons(Base, Me, Dt); } else { Angels(Base, Me, Dt); }
}
