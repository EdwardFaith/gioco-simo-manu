// EYE IN THE SKY - (Claude di Simo) il mare di Abisso (Terra/EyeSea.h).
#include "Terra/EyeSea.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Camera/CameraActor.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 SeaPlanet = 9;
	constexpr float Step = 2.f;

	struct FSea
	{
		TWeakObjectPtr<UWorld> World;
		float T = 0.f, PirateT = 45.f, LookT = 0.f;
		TMap<TWeakObjectPtr<AEyeVehicle>, float> Lost;        // da quanto e' affondata o sola
		TSet<TWeakObjectPtr<AEyeVehicle>> Paid, Told;
		int32 ToldSide = -1;
	};
	FSea& Data(const UObject* Ctx)
	{
		static FSea S;
		if (S.World.Get() != Ctx->GetWorld()) { S = FSea(); S.World = Ctx->GetWorld(); }
		return S;
	}
	bool Testing() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeBarcheTest")); return b; }

	/** (prova) Il primo mare fondo e largo attorno al centro di Abisso: uguale su tutti i computer. */
	FVector DeepSea(const AEyeVoxelWorld* W)
	{
		const int32 CX = FMath::RoundToInt(PlanetCenterX(SeaPlanet) / VoxelSize);
		for (int32 r = 400; r < 4000; r += 24)
		for (int32 a = 0; a < 48; ++a)
		{
			const float An = 2.f * PI * a / 48.f;
			const int32 QX = CX + FMath::RoundToInt(FMath::Cos(An) * r), QY = FMath::RoundToInt(FMath::Sin(An) * r);
			bool bDeep = true;
			for (int32 k = 0; k < 9 && bDeep; ++k) { bDeep = W->GetGen().SampleNow(QX + (k % 3 - 1) * 45, QY + (k / 3 - 1) * 45).Height < WaterLevel - 11; }
			if (bDeep) { return FVector(QX * VoxelSize, QY * VoxelSize, WaterLevel * VoxelSize + 60.f); }
		}
		return FVector::ZeroVector;
	}
	int32 TestPart() { static const int32 P = [] { int32 K = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeBarcheParte="), K); return K; }(); return P; }   // 1 barca, 2 sottomarino, 3 pirati, 4 gli arrivi veri (0: da 1 a 3)

	/** Chi ospita: ormeggi e pirati. */
	void Host(UObject* Ctx, FSea& S)
	{
		TArray<AEyeSurvivor*> All, Ps;
		EyeNet::Survivors(Ctx, All);
		for (AEyeSurvivor* P : All) { if (P && !P->IsDead() && PlanetAtWorld(P->GetActorLocation().X) == SeaPlanet && P->GetActorLocation().Z < 30000.f) { Ps.Add(P); } }
		auto Near = [&](const FVector& At) { float D = 1e9f; for (const AEyeSurvivor* P : Ps) { D = FMath::Min(D, FVector::Dist2D(P->GetActorLocation(), At)); } return D; };
		TArray<AEyeVehicle*> Fleet;
		int32 Pirates = 0;
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It; ++It)
		{
			AEyeVehicle* V = *It;
			if (!V->IsNaval()) { continue; }
			const bool bPirate = V->IsPirate(), bEmpty = bPirate && V->CrewAlive() == 0;
			const bool bLost = V->IsWrecked() || (!V->HasDriver() && Near(V->GetActorLocation()) > (bPirate ? 45000.f : 60000.f)) || (bEmpty && !V->HasDriver());
			float& L = S.Lost.FindOrAdd(V);
			L = bLost ? L + Step : 0.f;
			if (L > (V->IsWrecked() ? 60.f : (bEmpty ? 240.f : 40.f))) { S.Lost.Remove(V); V->Destroy(); continue; }
			if (V->IsWrecked()) { continue; }
			if (bPirate) { Pirates += bEmpty ? 0 : 1; } else { Fleet.Add(V); }
		}
		if (Ps.Num() == 0) { return; }
		// una barca e un sottomarino per ogni fazione che gioca qui
		for (AEyeSurvivor* P : Ps)
		{
			if (P->GetDriving() || P->GetPassengerOf()) { continue; }
			const int32 F = (int32)P->GetFaction();
			for (int32 w = 0; w < 3; ++w)   // la barca, il sottomarino, la nave pesante
			{
				const EEyeVehicleKind K = w == 1 ? EEyeVehicleKind::Sub : EEyeVehicleKind::Boat;
				const bool bHeavy = w == 2;
				if (Fleet.ContainsByPredicate([&](const AEyeVehicle* V) { return V->GetKind() == K && V->GetMechFaction() == F && V->IsBig() == bHeavy; })) { continue; }
				FVector At; float Yaw = 0.f;
				const float Deep = bHeavy ? 480.f : K == EEyeVehicleKind::Sub ? 420.f : 160.f;
				if (!AEyeVehicle::FindSea(Ctx, P->GetActorLocation(), 1200.f, 16000.f, Deep, true, At, Yaw) && !AEyeVehicle::FindSea(Ctx, P->GetActorLocation(), 1200.f, 16000.f, Deep, false, At, Yaw)) { continue; }
				if (AEyeVehicle* V = AEyeVehicle::SpawnNaval(Ctx->GetWorld(), K, F, At, Yaw, bHeavy)) { Fleet.Add(V); UE_LOG(LogTemp, Display, TEXT("EyeSea: %s in mare a %.0f m da chi gioca"), V->GetKindName(), FVector::Dist2D(At, P->GetActorLocation()) / 100.f); }
			}
		}
		// i pirati: solo se qualcuno sta sull'acqua o a due passi
		if ((S.PirateT -= Step) > 0.f) { return; }
		S.PirateT = 5.f;
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		for (AEyeSurvivor* P : Ps)
		{
			const AEyeVehicle* On = P->GetDriving() ? P->GetDriving() : P->GetPassengerOf();
			const bool bAtSea = On && On->IsNaval();
			if (Pirates >= (bAtSea ? 2 : 1) || (On && !bAtSea) || !W) { continue; }
			const FIntVector V = AEyeVoxelWorld::ToVoxel(P->GetActorLocation());
			bool bCoast = bAtSea;
			for (int32 k = 0; k < 8 && !bCoast; ++k) { const FVector D = FRotator(0.f, k * 45.f, 0.f).Vector() * 70.f; bCoast = EyePlanetRules::IsSea(Ctx, W, V.X + FMath::RoundToInt(D.X), V.Y + FMath::RoundToInt(D.Y)); }
			FVector At; float Yaw = 0.f;
			if (!bCoast || !AEyeVehicle::FindSea(Ctx, P->GetActorLocation(), 11000.f, 19000.f, 160.f, false, At, Yaw)) { continue; }
			if (AEyeVehicle::SpawnNaval(Ctx->GetWorld(), EEyeVehicleKind::Boat, 3, At, Yaw)) { UE_LOG(LogTemp, Display, TEXT("EyeSea: pirati del mare a %.0f m"), FVector::Dist2D(At, P->GetActorLocation()) / 100.f); }
			S.PirateT = FMath::FRandRange(110.f, 170.f);
			break;
		}
	}
}

namespace EyeSea
{
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
	{
		if (!Ctx || !Ctx->GetWorld()) { return; }
		if (Testing() && Me) { Test(Ctx, Me, Dt); }
		FSea& S = Data(Ctx);
		S.T += Dt;
		if (S.T >= Step) { S.T = 0.f; if (!EyeNet::IsClient(Ctx) && (!Testing() || TestPart() == 4)) { Host(Ctx, S); } }
		if ((S.LookT -= Dt) > 0.f || !Me || Me->IsDead()) { return; }
		S.LookT = 0.5f;
		if (PlanetAtWorld(Me->GetActorLocation().X) != SeaPlanet) { S.ToldSide = -1; return; }
		// avvisi e premi: ogni computer per il suo giocatore
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It; ++It)
		{
			AEyeVehicle* V = *It;
			if (!V->IsNaval()) { continue; }
			const float D = FVector::Dist2D(V->GetActorLocation(), Me->GetActorLocation());
			if (!V->IsPirate())
			{
				if (V->GetMechFaction() == (int32)Me->GetFaction() && S.ToldSide != V->GetMechFaction() && D < 25000.f && !V->IsWrecked() && !Me->GetDriving())
				{
					S.ToldSide = V->GetMechFaction();
					Me->ShowMessage(TEXT("NEL MARE QUI VICINO CI SONO LA BARCA E IL SOTTOMARINO DELLA TUA FAZIONE: LI TROVI NEL TELEFONO (O)"), 6.f);
				}
				continue;
			}
			const bool bBeaten = V->IsWrecked() || (V->DebugParts() > 5 && V->CrewAlive() == 0);
			if (!bBeaten && D < 14000.f && !S.Told.Contains(V))
			{
				S.Told.Add(V);
				Me->ShowMessage(TEXT("PIRATI DEL MARE!"), 3.f, true);
			}
			if (bBeaten && !S.Paid.Contains(V))
			{
				S.Paid.Add(V);
				if (S.Told.Contains(V) && D < 20000.f)
				{
					Me->GiveItem(EyeItems::Teeth, 25);
					Me->ShowMessage(V->IsWrecked() ? TEXT("PIRATI AFFONDATI  +25 DENTI D'ORO") : TEXT("PIRATI UCCISI  +25 DENTI D'ORO. LA LORO BARCA E' TUA"), 4.f, true);
				}
			}
		}
	}

	// ---------------------------------------------------------------------------------------------------------------
	// PROVA -EyeBarcheTest: le quattro barche in fila, guida, scia, mitragliera, bombe, sottomarino che scende e lancia, riva, pirati, danni.
	// In rete chi entra guarda quella di chi ospita.
	// ---------------------------------------------------------------------------------------------------------------
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
	{
		static float T = 0.f, Yaw0 = 0.f, Top = 0.f, Low = 0.f, Z0 = 0.f;
		static int32 Ph = 0, In = 0, N = 0, MaxShots = 0;
		static FVector Goal = FVector::ZeroVector, Sea = FVector::ZeroVector, Start = FVector::ZeroVector;
		static TWeakObjectPtr<AEyeVehicle> B[4], U[3];
		static TWeakObjectPtr<ACameraActor> Cam;
		const float Was = T;
		T += Dt;
		UWorld* World = Ctx->GetWorld();
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		APlayerController* PC = World->GetFirstPlayerController();
		if (T < 12.f || !W || !PC) { return; }
		auto At = [&](float S) { return Was < S && T >= S; };
		auto Shot = [&](const TCHAR* Nm) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeBarche_%s%s"), Nm, EyeNet::IsClient(Ctx) ? TEXT("_rete") : TEXT("")), true, false); };
		auto Look = [&](const FVector& From, const FVector& To)
		{
			if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
			if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } }
		};
		Me->bGodMode = true;
		if (EyeNet::IsClient(Ctx))
		{
			AEyeVehicle* V = nullptr;
			for (TActorIterator<AEyeVehicle> It(World); It; ++It) { if (It->IsNaval() && It->HasDriver()) { V = *It; } }
			static int32 K = 0;
			if (V && V->DebugShots() > MaxShots) { MaxShots = V->DebugShots(); UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: (chi entra) vedo %d colpi in viaggio di %s"), MaxShots, V->GetKindName()); }
			if (Goal.IsZero()) { Goal = DeepSea(W); }
			if (!V && !Me->GetPassengerOf()) { Me->Teleport(Goal + FVector(0.f, 0.f, 150.f)); W->Focus = Goal; }
			if (FMath::FloorToInt(Was / 3.f) != FMath::FloorToInt(T / 3.f))
			{
				int32 Nav = 0; for (TActorIterator<AEyeVehicle> It(World); It; ++It) { Nav += It->IsNaval() ? 1 : 0; }
				UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: (chi entra) mezzi navali %d; %s guidata a %.0f m, %.0f km/h, profondita' %.1f m, colpi in viaggio %d, pezzi %d/%d"), Nav, V ? V->GetKindName() : TEXT("nessuna"), V ? FVector::Dist(V->GetActorLocation(), Me->GetActorLocation()) / 100.f : 0.f, V ? V->GetSpeedKmh() : 0.f, V ? V->GetDepth() / 100.f : 0.f, V ? V->DebugShots() : 0, V ? V->DebugAlive() : 0, V ? V->DebugParts() : 0);
				if (V && !Me->GetPassengerOf() && ++K == 2) { V->Enter(Me); UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: (chi entra) salito come passeggero %d"), Me->GetPassengerOf() ? 1 : 0); }
				if (V && (K == 2 || K == 4)) { Shot(K == 2 ? TEXT("A") : TEXT("B")); if (Me->GetPassengerOf()) { ++K; } }
			}
			return;
		}
		const int32 F = (int32)Me->GetFaction();
		const FVector X = FRotator(0.f, Yaw0, 0.f).Vector(), Y(-X.Y, X.X, 0.f);
		if (Ph == 0)
		{
			if (World->GetNetMode() == NM_ListenServer) { TArray<AEyeSurvivor*> Ps; EyeNet::Survivors(Ctx, Ps); if (Ps.Num() < 2 && T < 90.f) { T = 12.f; return; } }
			Goal = DeepSea(W);
			UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: mare fondo %s, a %.0f m"), Goal.IsZero() ? TEXT("NON trovato") : *Goal.ToCompactString(), FVector::Dist2D(Goal, Me->GetActorLocation()) / 100.f);
			if (Goal.IsZero()) { FGenericPlatformMisc::RequestExit(false); return; }
			Ph = 1; T = 20.f; return;
		}
		if (Ph == 1)
		{
			Me->Teleport(Goal);
			W->Focus = Goal;
			if (World->GetNetMode() == NM_ListenServer && N < 2400)
			{
				++N;   // si aspetta che anche chi entra sia arrivato fin qui
				TArray<AEyeSurvivor*> Ps; EyeNet::Survivors(Ctx, Ps);
				for (const AEyeSurvivor* P : Ps) { if (FVector::Dist2D(P->GetActorLocation(), Goal) > 20000.f) { T = 20.f; } }
			}
			if (TestPart() == 4)
			{
				if (FMath::FloorToInt(Was / 10.f) != FMath::FloorToInt(T / 10.f)) { FString L; for (TActorIterator<AEyeVehicle> It(World); It; ++It) { if (It->IsNaval()) { L += FString::Printf(TEXT(" %s %.0f m %.0f km/h;"), It->GetKindName(), FVector::Dist2D(It->GetActorLocation(), Goal) / 100.f, It->GetSpeedKmh()); } } UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: in mare:%s"), *L); }
				if (T > 85.f) { FGenericPlatformMisc::RequestExit(false); }
				return;
			}
			if (T < 26.f) { return; }
			float Yw = 0.f;
			if (!AEyeVehicle::FindSea(Ctx, Goal, 0.f, 6000.f, 420.f, false, Sea, Yw)) { if (T > 50.f) { UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: il mare non si carica")); FGenericPlatformMisc::RequestExit(false); } return; }
			Ph = 2; T = 100.f;
			for (int32 f = 0; f < 4; ++f) { B[f] = AEyeVehicle::SpawnNaval(World, EEyeVehicleKind::Boat, f, Sea + FVector(0.f, (f - 1.5f) * 750.f, 0.f), 25.f); }
			for (int32 f = 0; f < 3; ++f) { U[f] = AEyeVehicle::SpawnNaval(World, EEyeVehicleKind::Sub, f, Sea + FVector(-1900.f, (f - 1.f) * 900.f, 0.f), 25.f); }
			for (int32 f = 0; f < 4; ++f) { if (!B[f].IsValid() || (f < 3 && !U[f].IsValid())) { UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: manca un mezzo")); return; } }
			UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: pezzi barche %d %d %d %d, sottomarini %d %d %d, pirati a bordo %d"), B[0]->DebugParts(), B[1]->DebugParts(), B[2]->DebugParts(), B[3]->DebugParts(), U[0]->DebugParts(), U[1]->DebugParts(), U[2]->DebugParts(), B[3]->CrewAlive());
			return;
		}
		AEyeVehicle* V = B[F].Get();
		AEyeVehicle* Su = U[F].Get();
		if (!V || !Su) { return; }
		const int32 Part = TestPart();
		static bool bJump = Part > 1;
		if (bJump) { bJump = false; T = Part == 2 ? 120.95f : 148.95f; if (B[3].IsValid()) { B[3]->Destroy(); } PC->SetViewTarget(Me); Ph = 3; return; }
		if ((Part == 1 && T > 121.5f) || (Part == 2 && T > 149.6f)) { FGenericPlatformMisc::RequestExit(false); return; }
		if (T < 105.f)
		{
			if (T < 103.f) { Look(Sea + FVector(2300.f, -500.f, 620.f), Sea + FVector(-200.f, 0.f, 80.f)); } else { Look(Sea + FVector(-350.f, -2300.f, 700.f), Sea + FVector(-1900.f, 100.f, 100.f)); }
			if (At(102.5f)) { Shot(TEXT("1fila")); }
			if (At(104.5f)) { Shot(TEXT("2sub")); if (B[3].IsValid()) { B[3]->Destroy(); } }
			return;
		}
		if (At(105.f) || Ph == 2)
		{
			Ph = 3;
			AEyeVehicle* O = B[(F + 1) % 3].Get();
			if (O) { O->Enter(Me); }
			const bool bWrong = Me->GetDriving() != nullptr;
			V->Enter(Me);
			PC->SetViewTarget(Me);
			Start = V->GetActorLocation();
			UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: su quella degli altri %d (deve essere 0), sulla mia %d, scafo sull'acqua %.0f cm"), bWrong ? 1 : 0, Me->GetDriving() == V ? 1 : 0, V->GetActorLocation().Z - V->SeaZ());
			V->SetScripted(1.f, 0.f);
		}
		// --- la barca ---
		if (T < 121.f)
		{
			Me->SetView(V->GetActorRotation().Yaw + (T < 113.f ? 20.f : 0.f), -9.f);
			Top = FMath::Max(Top, V->GetSpeedKmh());
			++N; In += V->NavalSolid(V->GetActorLocation()) ? 1 : 0;
			if (At(108.f)) { Shot(TEXT("3corre")); }
			if (At(109.f)) { V->SetScripted(1.f, 0.8f); }
			if (T > 110.f && T < 114.f && V->DebugReady(false)) { V->DebugFire(false); }
			if (At(111.5f)) { Shot(TEXT("4spara")); }
			if (At(113.f)) { V->SetScripted(1.f, 0.f); V->ToggleView(Me); }
			if (At(113.6f)) { Shot(TEXT("5dentro")); }
			if (At(114.f)) { V->ToggleView(Me); }
			if (T > 114.f && T < 118.f && V->DebugReady(true)) { V->DebugFire(true); }
			if (T > 114.f) { Me->SetView(V->GetActorRotation().Yaw + 180.f, -8.f); }
			MaxShots = FMath::Max(MaxShots, V->DebugShots());
			if (At(117.6f)) { Shot(TEXT("6bombe")); }
			if (At(120.5f))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: barca %.0f m, massima %.0f km/h, in viaggio %d bombe, dentro i blocchi %d su %d, vita %.0f%%, arenata %d"), FVector::Dist2D(Start, V->GetActorLocation()) / 100.f, Top, MaxShots, In, N, V->GetHealth01() * 100.f, V->IsAground() ? 1 : 0);
				V->Exit();
				UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: sceso a %.1f m, %.0f cm sopra il mare"), FVector::Dist2D(Me->GetActorLocation(), V->GetActorLocation()) / 100.f, Me->GetActorLocation().Z - V->SeaZ());
			}
			return;
		}
		// --- il sottomarino ---
		if (At(121.f)) { Su->Enter(Me); Su->SetScripted(0.6f, 0.f); Su->SetScriptUp(-1.f); Z0 = Su->GetActorLocation().Z; Low = Z0; In = N = 0; MaxShots = 0; Top = 0.f; UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: sul sottomarino %d"), Me->GetDriving() == Su ? 1 : 0); }
		if (T < 140.f)
		{
			if (Me->GetDriving() == Su) { Me->SetView(Su->GetActorRotation().Yaw + 25.f, -6.f); }
			Low = FMath::Min(Low, Su->GetActorLocation().Z);
			Top = FMath::Max(Top, Su->GetSpeedKmh());
			++N; In += Su->NavalSolid(Su->GetActorLocation()) ? 1 : 0;
			if (At(125.f)) { Shot(TEXT("7sotto")); UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: sotto di %.1f m, telecamera sott'acqua %d"), Su->GetDepth() / 100.f, Me->IsUnderwater() ? 1 : 0); }
			if (At(125.5f)) { Su->SetScriptUp(0.f); }
			if (T > 126.f && T < 130.f && Su->DebugReady(false)) { Su->DebugFire(false); }
			MaxShots = FMath::Max(MaxShots, Su->DebugShots());
			if (At(127.4f)) { Shot(TEXT("8siluro")); }
			if (At(130.f)) { Su->ToggleView(Me); }
			if (At(130.8f)) { Shot(TEXT("9dentro")); }
			if (At(131.f)) { Su->ToggleView(Me); Su->SetScriptUp(1.f); }
			if (At(138.f)) { Shot(TEXT("10emerge")); }
			if (At(139.f))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: sottomarino sceso di %.1f m, massima %.0f km/h, siluri in viaggio %d, dentro i blocchi %d su %d, vita %.0f%%, tornato a galla %d"), (Z0 - Low) / 100.f, Top, MaxShots, In, N, Su->GetHealth01() * 100.f, Su->GetDepth() < 30.f ? 1 : 0);
				Su->SetScripted(0.f, 0.f);
				// il siluro che insegue, contro la barca di un'altra fazione
				AEyeVehicle* O = B[(F + 1) % 3].Get();
				if (O) { const FVector D = (O->GetActorLocation() - Su->GetActorLocation()).GetSafeNormal(); Su->NavalFire(true, D, Me); UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: siluro che insegue lanciato %d verso una barca a %.0f m"), Su->DebugShots(), FVector::Dist(O->GetActorLocation(), Su->GetActorLocation()) / 100.f); }
			}
			return;
		}
		// --- i pirati contro di me, in barca ---
		if (At(149.f))
		{
			if (AEyeVehicle* O = B[(F + 1) % 3].Get()) { UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: la barca inseguita ha vita %.0f%%, pezzi %d di %d"), O->GetHealth01() * 100.f, O->DebugAlive(), O->DebugParts()); }
			Su->Exit();
			V->Enter(Me); V->SetScripted(0.5f, 0.35f);
			FVector P; float Yw = 0.f;
			if (AEyeVehicle::FindSea(Ctx, V->GetActorLocation(), 3000.f, 9000.f, 160.f, false, P, Yw)) { B[3] = AEyeVehicle::SpawnNaval(World, EEyeVehicleKind::Boat, 3, P, Yw); }
			UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: pirati %d, a %.0f m, la mia vita %.0f%%"), B[3].IsValid() ? 1 : 0, FVector::Dist2D(P, V->GetActorLocation()) / 100.f, V->GetHealth01() * 100.f);
		}
		AEyeVehicle* Pi = B[3].Get();
		if (T > 149.f && Pi)
		{
			const FVector D = (Pi->GetActorLocation() - V->GetActorLocation()).GetSafeNormal();
			if (T < 170.f) { Me->SetView(D.Rotation().Yaw, -6.f); }
			if (FMath::FloorToInt(Was / 4.f) != FMath::FloorToInt(T / 4.f)) { UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: pirati a %.0f m, %.0f km/h, la mia vita %.0f%%"), FVector::Dist2D(Pi->GetActorLocation(), V->GetActorLocation()) / 100.f, Pi->GetSpeedKmh(), V->GetHealth01() * 100.f); }
			if (At(158.f)) { Shot(TEXT("11pirati")); }
			if (At(166.f)) { Look(Pi->GetActorLocation() + Pi->GetActorForwardVector() * 900.f + Pi->GetActorRightVector() * 700.f + FVector(0.f, 0.f, 330.f), Pi->GetActorLocation() + FVector(0.f, 0.f, 110.f)); }
			if (T > 166.f && T < 167.f) { Look(Pi->GetActorLocation() + Pi->GetActorForwardVector() * 900.f + Pi->GetActorRightVector() * 700.f + FVector(0.f, 0.f, 330.f), Pi->GetActorLocation() + FVector(0.f, 0.f, 110.f)); }
			if (At(166.6f)) { Shot(TEXT("12ciurma")); }
			if (At(168.f)) { PC->SetViewTarget(Me); }
			if (At(170.f))
			{
				// a fucilate: prima la ciurma, poi la barca
				int32 Hits = 0;
				for (; Hits < 60 && Pi->CrewAlive() > 0; ++Hits)
				{
					FHitResult H; H.ImpactPoint = H.Location = Pi->GetActorTransform().TransformPosition(Hits % 2 ? FVector(-78.f, -44.f, 160.f) : FVector(176.f, 0.f, 160.f));
					Pi->TakeDamage(26.f, FPointDamageEvent(26.f, H, FVector::ForwardVector, nullptr), nullptr, Me);
				}
				UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: ciurma viva %d dopo %d colpi, vita della barca %.0f%%"), Pi->CrewAlive(), Hits, Pi->GetHealth01() * 100.f);
			}
			if (At(173.f)) { V->Exit(); Pi->Enter(Me); UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: la barca vuota dei pirati e' mia %d"), Me->GetDriving() == Pi ? 1 : 0); }
			if (At(174.f)) { Pi->Exit(); Pi->TakeDamage(5000.f, FDamageEvent(), nullptr, Me); Start = Pi->GetActorLocation(); }
			if (T > 174.f) { Look(Start + FVector(1100.f, 700.f, 520.f), Start); }
			if (At(177.f)) { Shot(TEXT("13affonda")); }
			if (At(182.f)) { UE_LOG(LogTemp, Display, TEXT("EyeBarcheTest: affondata %d, scesa di %.1f m"), Pi->IsWrecked() ? 1 : 0, (Start.Z - Pi->GetActorLocation().Z) / 100.f); }
		}
		if (At(183.f)) { FGenericPlatformMisc::RequestExit(false); }
	}
}
