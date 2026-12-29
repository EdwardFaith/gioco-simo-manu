// EYE IN THE SKY - (Claude di Manu) LA PROVA DEL NUCLEO E DELLO SCUDO DELLA CITTA': -EyeNucleoTest [-EyeNucleoStile=0..2 di chi e' la citta'].
// Un mezzo vero, una navetta vera e uno scoppio vero contro la cupola; a piedi si passa; il nucleo si rompe sparando; gli operai lo rifanno.
#include "Terra/EyeCityShield.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeWingShip.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::CoreTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f, MinD = 9.f;
	static int32 Step = 0, City = -1, Shots = 0, Bad = 0;
	static FVector From = FVector::ZeroVector;
	static TWeakObjectPtr<AEyeVehicle> Car;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!L || !NS || !W || !PC || Step >= 99) { return; }
	T += Dt; ST += Dt;
	Me->bGodMode = true;
	FEyeNetConquest& S = NS->Conquest;
	auto Next = [&](int32 N) { Step = N; ST = 0.f; };
	auto At = [&](float Sec) { return ST > Sec && ST - Dt <= Sec; };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Nucleo_%02d_%s"), Shots++, N), true, false); };
	auto Say = [&](bool bOk, const FString& What) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeNucleo: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *What); };
	auto Look = [&](const FVector& P) { const FRotator R = (P - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Key = [&](const FKey& K, bool bDown) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	const int32 F = Me->GetFaction();
	if (Step == 0)
	{
		static const bool bFoto = FParse::Param(FCommandLine::Get(), TEXT("EyeNucleoFoto"));
		if (T < (bFoto ? 50.f : 20.f) || S.Cores.Num() == 0) { return; }   // (per le foto si aspetta che i modelli ci siano tutti)
		double Best = 1e30;
		int32 Style = -1;
		FParse::Value(FCommandLine::Get(), TEXT("EyeNucleoStile="), Style);
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			const FVector C = L->Cities[c].Center();
			if (IsFriendly(this, c, F) || !HasCore(this, c) || (Style >= 0 && CityGovernor(this, c) != Style)) { continue; }
			const double D = FVector::DistSquared2D(Me->GetActorLocation(), C);
			if (D < Best) { Best = D; City = c; }
		}
		if (City < 0) { UE_LOG(LogTemp, Display, TEXT("EyeNucleo: SBAGLIATO nessuna citta' nemica qui")); Step = 99; FGenericPlatformMisc::RequestExit(false); return; }
		S.Cut[City] = 0;
	}
	const FCityInfo& CI = L->Cities[City];
	const FVector Core = CI.CoreFeet(), Out = (Core - CI.Center()).GetSafeNormal2D(), Perp(-Out.Y, Out.X, 0.f);
	const EyeCityShield::FDome Dome = EyeCityShield::Shape(this, City);
	const FVector Rim = CI.Center() + Out * Dome.R;   // il bordo della cupola, dalla parte del nucleo
	auto Ground = [&](const FVector& P) { FVector Q = P; Q.Z = W->GroundZ(P); return Q; };
	// (costruzioni) spostandosi di lato il bordo e' curvo: il punto a 'Far' dalla cupola si cerca lungo il raggio, se no si parte trenta metri piu' in la'
	auto LaneDir = [&](float Of) { return (Out * Dome.R + Perp * Of).GetSafeNormal2D(); };
	auto Lane = [&](float Of, float Far) { return CI.Center() + LaneDir(Of) * (Dome.R + Far); };
	// per la prova niente giganti di guardia, e la citta' non resta tagliata fuori
	if (Step < 90) { for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { It->Destroy(); } S.Cut[City] = 0; }
	// un tratto libero di fianco al nucleo: dal largo fin dentro la cupola, senza muri ne' salti
	static int32 TanksBefore = 0;
	static float Side = 1900.f;
	static bool bSide = false;
	if (Step == 2 && !bSide)
	{
		bSide = true;
		float Best = 1e9f;
		for (int32 k = 0; k <= 48; ++k)
		{
			const float Q = 1500.f + (k / 2) * 450.f * 1.f, Of = (k & 1) ? -Q : Q;
			float Worst = 0.f, Last = 0.f;
			for (int32 i = 0; i <= 24; ++i)
			{
				const FVector P = Lane(Of, 2100.f - i * 100.f);
				const float Z = W->GroundZ(P);
				if (i) { Worst = FMath::Max(Worst, FMath::Abs(Z - Last)); }
				if (W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(P.X, P.Y, Z + 130.f))) || W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(P.X, P.Y, Z + 230.f)))) { Worst = FMath::Max(Worst, 999.f); }
				Last = Z;
			}
			if (Worst < Best - 20.f) { Best = Worst; Side = Of; }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeNucleo: tratto libero a %.0f m di fianco (gradino %.0f cm)"), Side / 100.f, Best);
	}
	const int32 By = CityGovernor(this, City) == F ? (F + 1) % 3 : F;   // (nelle foto: chi rompe non e' mai chi governa)
	auto MenInside = [&](int32 C, int32 Side) { const AEyeHorde* H = AEyeHorde::Get(this); return H ? H->CountInside(C, Side) : 0; };
	switch (Step)
	{
	case 0:
		UE_LOG(LogTemp, Display, TEXT("EyeNucleo: %s dei %s, cupola larga %.0f m e alta %.0f m, nucleo a %.0f m dal bordo (sotto zero: dentro)"), *CI.Name, SideName(CityGovernor(this, City)), Dome.R / 50.0, Dome.H / 100.0, (FVector::Dist2D(Core, CI.Center()) - Dome.R) / 100.f);
		Say(CityShield(this, City), TEXT("lo scudo della citta' nemica e' acceso"));
		Me->Teleport(Ground(Core + Out * 2300.f + Perp * 500.f) + FVector(0.f, 0.f, 200.f));
		if (FParse::Param(FCommandLine::Get(), TEXT("EyeNucleoNostri"))) { Next(11); break; }   // solo l'assalto dei soldati del computer
		if (FParse::Param(FCommandLine::Get(), TEXT("EyeNucleoFoto"))) { Next(20); break; }   // solo da guardare: onde, battito, scoppio, scudo in pezzi
		Next(1);
		break;
	case 1:   // davanti al nucleo, con la guida
		Look(Core + FVector(0.f, 0.f, 650.f));
		if (At(9.f))
		{
			FEyeSiegeView V;
			const bool bGuide = SiegeTargets(Me, V);
			Say(bGuide && V.Phase == 1 && V.Aims.Num() == 1 && V.Aims[0].Point < 0, FString::Printf(TEXT("la guida manda al nucleo (fase %d)"), V.Phase));
			Say(!CanTake(this, CI.FirstPoint, F) && CanTake(this, CI.FirstPoint + 1, F), TEXT("col nucleo in piedi le caserme si', il palazzo no"));
			float Lo = 1e9f, Hi = -1e9f;
			for (int32 k = 0; k < 16; ++k) { const float Z = W->GroundZ(Core + FRotator(0.f, k * 22.5f, 0.f).Vector() * 700.f) - Core.Z; Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z); }
			Say(Hi - Lo < 160.f, FString::Printf(TEXT("lo spiazzo e' piano (da %.0f a %.0f cm)"), Lo, Hi));
			Shot(TEXT("davanti"));
		}
		if (ST > 10.f) { Me->Teleport(Ground(Core + Out * 1050.f - Perp * 700.f) + FVector(0.f, 0.f, 60.f)); Next(2); }
		break;
	case 2:
		Look(Core + FVector(0.f, 0.f, 560.f));
		if (At(1.5f)) { Shot(TEXT("vicino")); }
		// UN MEZZO VERO: una jeep a tavoletta contro la cupola, di fianco al nucleo
		if (ST > 2.f)
		{
			From = Ground(Lane(Side, 1900.f));
			Car = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Jeep, From + FVector(0.f, 0.f, 20.f), (-LaneDir(Side)).Rotation().Yaw);
			if (Car.IsValid()) { Car->SetFactionLook(F); Me->Teleport(From + Perp * 300.f + FVector(0.f, 0.f, 60.f)); }
			MinD = 9.f;
			Next(3);
		}
		break;
	case 3:
		if (At(1.5f) && Car.IsValid()) { Car->Enter(Me); Say(Me->GetDriving() == Car.Get(), TEXT("alla guida della jeep")); }
		if (At(2.f)) { Key(EKeys::W, true); }
		if (Car.IsValid() && ST > 2.f) { MinD = FMath::Min(MinD, (float)EyeCityShield::Depth(Dome, Car->GetActorLocation())); }
		if (At(13.f)) { Shot(TEXT("jeep_ferma")); }
		if (ST > 14.f)
		{
			Key(EKeys::W, false);
			const float Went = Car.IsValid() ? FVector::Dist2D(From, Car->GetActorLocation()) / 100.f : 0.f;
			Say(MinD >= 0.99f && MinD < 1.06f, FString::Printf(TEXT("la jeep ha fatto %.0f m e resta fuori (profondita' %.3f, sotto 1 e' dentro)"), Went, MinD));
			// i colpi: una cannonata del mezzo sulla prima casa dentro finisce sulla pelle; quella di uno a piedi no
			FVector In = Rim - Out * 3500.f + FVector(0.f, 0.f, 300.f);
			const FVector Was = In;
			const bool bCar = EyeCityShield::Boom(this, In, Car.Get());
			Say(bCar && EyeCityShield::Depth(Dome, In) >= 0.99, FString::Printf(TEXT("la cannonata del mezzo si ferma sulla pelle (%.3f)"), EyeCityShield::Depth(Dome, In)));
			if (Car.IsValid()) { Car->Exit(); Car->Destroy(); }
			In = Was;
			FVector Sky = CI.Center() + FVector(3000.f, 0.f, 0.f);
			Say(EyeCityShield::FromSky(this, Sky, F) && Sky.Z > Dome.C.Z + Dome.H * 0.9, FString::Printf(TEXT("il bombardamento dal cielo scoppia a %.0f m di quota"), (Sky.Z - Dome.C.Z) / 100.0));
			FVector Own = CI.Center();
			Say(!EyeCityShield::FromSky(this, Own, CityGovernor(this, City)), TEXT("i colpi di chi governa passano"));
			Next(4);
		}
		break;
	case 4:   // A PIEDI si passa
		if (At(0.3f)) { Me->Teleport(Ground(Lane(Side, 900.f)) + FVector(0.f, 0.f, 60.f)); }
		if (At(0.6f)) { Say(EyeCityShield::Depth(Dome, Me->GetActorLocation()) > 1.0, TEXT("a piedi, parto da fuori")); }
		if (ST > 0.5f) { Look(CI.Center() + FVector(0.f, 0.f, 300.f)); }
		if (At(0.8f)) { Key(EKeys::W, true); }
		if (At(2.f)) { Shot(TEXT("a_piedi")); }
		if (ST > 8.f)
		{
			Key(EKeys::W, false);
			if (EyeCityShield::Depth(Dome, Me->GetActorLocation()) >= 1.0) { UE_LOG(LogTemp, Display, TEXT("EyeNucleo: a piedi ha fatto %.0f m"), FVector::Dist2D(Me->GetActorLocation(), Lane(Side, 900.f)) / 100.f); }
			Say(EyeCityShield::Depth(Dome, Me->GetActorLocation()) < 1.0, TEXT("a piedi si entra"));
			// LA NAVETTA: giu' in picchiata dentro la citta'
			if (AEyeWingShip* Wg = AEyeWingShip::DebugCall(Me, CI.Center() + Out * (Dome.R + 14000.f) + FVector(0.f, 0.f, Dome.H * 0.6f)))
			{
				if (AEyeWingShip::PilotedBy(Me) != Wg) { Wg->SitDownPublic(Me); }
				Wg->JumpTo(CI.Center() + Out * (Dome.R + 14000.f) + FVector(0.f, 0.f, Dome.H * 0.6f), (-Out).Rotation().Yaw, 9000.f);
			}
			MinD = 9.f;
			Next(5);
		}
		break;
	case 5:
		if (AEyeWingShip* Wg = AEyeWingShip::Mine(Me))
		{
			if (ST < 6.f) { Wg->JumpTo(Wg->GetPos(), (-Out).Rotation().Yaw, 9000.f); }   // sempre a tutta contro la cupola
			MinD = FMath::Min(MinD, (float)EyeCityShield::Depth(Dome, Wg->GetPos()));
			if (At(3.f)) { Shot(TEXT("navetta")); }
			if (ST > 6.5f)
			{
				Say(MinD >= 0.99f && MinD < 1.3f, FString::Printf(TEXT("la navetta scivola sulla cupola e non entra (%.3f)"), MinD));
				Wg->StandUpPublic(Me);
				Me->Teleport(Ground(Core + Out * 1500.f) + FVector(0.f, 0.f, 60.f));
				Next(6);
			}
		}
		else if (ST > 3.f) { Say(false, TEXT("la navetta non c'e'")); Next(6); }
		break;
	case 6:   // IL NUCLEO: si spara davvero
		if (At(0.5f)) { Me->Teleport(Ground(Core + Out * 1500.f) + FVector(0.f, 0.f, 60.f)); S.Cores[City] = 100; CoreHPF.Remove(City); if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(Core, 6000.f, F); } }
		Look(Core + FVector(0.f, 0.f, 620.f));
		if (At(1.f)) { S.Rounds.RemoveAll([](const FEyeNetCityRound& X) { return X.City == City; }); }
		// il colpo dal mirino (gli Fnord a mano non ci arrivano da qui): lo stesso giro di fucili e raggi
		if (ST > 3.f && ST < 7.f && FMath::FloorToInt(ST * 4.f) != FMath::FloorToInt((ST - Dt) * 4.f))
		{
			const FVector E = Me->GetEye(), D = Me->GetView().Vector();
			FVector H; int32 Id = -1;
			if (RayBarracks(E, D, 9000.f, H, Id, F) && (Id & CoreBit)) { AEyeWar::HitBarracks(this, Id, 40.f, H, F); }
		}
		if (At(6.f)) { Shot(TEXT("sparo")); }
		if (ST > 7.f)
		{
			const float Hp = CoreHPF.Contains(City) ? CoreHPF[City] : 6000.f;
			Say(Hp < 5999.f, FString::Printf(TEXT("sparando il nucleo cala: %.0f su 6000"), Hp));
			W->Detonate(Core + FVector(300.f, 0.f, 600.f), 420.f, 260.f, Me);
			const float Hp2 = CoreHPF.Contains(City) ? CoreHPF[City] : 6000.f;
			Say(Hp2 < Hp - 20.f, FString::Printf(TEXT("e le esplosioni gli fanno male: %.0f"), Hp2));
			Next(7);
		}
		break;
	case 7:
		Look(Core + FVector(0.f, 0.f, 620.f));
		if (At(0.6f)) { Shot(TEXT("ferito")); }
		if (At(1.f)) { DamageCore(S, City, 1e6f, F); }
		if (At(1.5f)) { Shot(TEXT("scoppio")); }
		if (At(5.f))
		{
			Shot(TEXT("rotto"));
			FEyeSiegeView V;
			SiegeTargets(Me, V);
			Say(!CityShield(this, City) && EyeCityShield::Over(this, CI.Center(), F) == nullptr, TEXT("rotto il nucleo lo scudo cade"));
			Say(V.Phase == 2, FString::Printf(TEXT("la guida passa alle caserme (fase %d)"), V.Phase));
			const int32 Gov = CityGovernor(this, City);
			Say(JobAt(City | CoreBit, Gov) == JobCore && NearestRuin(City, Core, Gov) == (City | CoreBit), TEXT("gli operai di chi difende sanno che c'e' da rifarlo"));
			if (AEyeHorde* H = AEyeHorde::Get(this, true)) { H->ClearFoes(Core, 6000.f, Gov); H->SendWorkers(City, Gov, City | CoreBit, 8, Core + Perp * 1600.f, false); }
			Next(8);
		}
		break;
	case 8:
		Look(Core + FVector(0.f, 0.f, 300.f));
		if (AEyeHorde* H = AEyeHorde::Get(this); H && FMath::FloorToInt(ST) != FMath::FloorToInt(ST - Dt)) { H->ClearFoes(Core, 4000.f, CityGovernor(this, City)); }
		if (At(12.f)) { Shot(TEXT("operai")); UE_LOG(LogTemp, Display, TEXT("EyeNucleo: dopo 12 s rifatto al %d%%"), CoreRepair(this, City)); }
		if (CityShield(this, City) || ST > 75.f)
		{
			Say(CityShield(this, City), FString::Printf(TEXT("gli operai lo rifanno in %.0f s (nella prova vanno quattro volte piu' veloci) e lo scudo torna"), ST));
			if (AEyeHorde* H = AEyeHorde::Get(this, true)) { for (uint8& K : S.Flaks) { K = 0; } H->ClearFoes(Core, 6000.f, F); H->DropIn(City, F, 36, 1, Rim + Out * 3000.f, nullptr); }   // (senza contraerea: le capsule devono arrivare)
			Next(10);
		}
		break;
	case 11:
		Look(Core + FVector(0.f, 0.f, 400.f));
		if (ST > 10.f)
		{
			if (AEyeHorde* H = AEyeHorde::Get(this, true)) { for (uint8& K : S.Flaks) { K = 0; } H->ClearFoes(Core, 6000.f, F); H->DropIn(City, F, 36, 1, Rim + Out * 3000.f, nullptr); }   // (senza contraerea: le capsule devono arrivare)
			Next(10);
		}
		break;
	case 10:
		{ static int32 Was0 = -1; if (Was0 < 0) { Was0 = AEyeHorde::Get(this) ? AEyeHorde::Get(this)->CountInside(City, F, true) : 0; TanksBefore = Was0; } }   // i carri entrati mentre lo scudo era rotto restano
		// I NOSTRI: con lo scudo su i soldati a piedi entrano e i carri no; rotto il nucleo, tutti
		Look(Core + FVector(0.f, 0.f, 400.f));
		if (AEyeHorde* H = AEyeHorde::Get(this); H && FMath::FloorToInt(ST) != FMath::FloorToInt(ST - Dt)) { H->ClearFoes(Core, 6000.f, F); }
		if (At(20.f)) { Shot(TEXT("assalto_dei_nostri")); }
		if (AEyeHorde* H = AEyeHorde::Get(this); H && FMath::FloorToInt(ST / 10.f) != FMath::FloorToInt((ST - Dt) / 10.f))
		{
			int32 Fi[4], Wo[4];
			H->FightersAndWorkersAt(Core, 1700.f, Fi, Wo);
			H->DumpSquads(F, Core);
			UE_LOG(LogTemp, Display, TEXT("EyeNucleo: a %.0f s, al nucleo %d dei nostri, resta il %d%%"), ST, Fi[F], CoreHP(this, City));
		}
		if (At(32.f)) { Shot(TEXT("assalto_dei_nostri2")); }
		if (At(26.f))
		{
			const int32 In = MenInside(City, F);
			Say(In > 0, FString::Printf(TEXT("con lo scudo su i soldati a piedi entrano (dentro %d, carri %d)"), In, AEyeHorde::Get(this)->CountInside(City, F, true)));
			Say(AEyeHorde::Get(this)->CountInside(City, F, true) <= TanksBefore, FString::Printf(TEXT("e nessun carro nuovo (prima %d)"), TanksBefore));
			DamageCore(S, City, 1e6f, F);
		}
		if (ST > 26.f && (MenInside(City, F) >= 10 || ST > 60.f))
		{
			const int32 In = MenInside(City, F);
			Say(In >= 10, FString::Printf(TEXT("rotto il nucleo l'esercito entra: %d dentro dopo %.0f s"), In, ST - 26.f));
			Next(9);
		}
		break;
	case 9:   // da lontano: la cupola intera
		if (At(0.5f)) { Me->Teleport(Ground(CI.Center() + Out * (Dome.R + 22000.f) + Perp * 9000.f) + FVector(0.f, 0.f, 60.f)); }
		Look(CI.Center() + FVector(0.f, 0.f, Dome.H * 0.45f));
		if (At(9.f)) { Shot(TEXT("cupola")); }
		if (ST > 11.f) { Next(98); }
		break;
	case 20:   // DA FUORI: tre cannonate sulla cupola, le onde
	case 22:   // lo scudo in pezzi, visto da fuori
	{
		const FVector Eye0 = Rim + Out * (Dome.R * 0.35f + 2500.f) + Perp * 2600.f;
		const FVector Skin0 = CI.Center() + Out * (Dome.R * 0.985f) + FVector(0.f, 0.f, 1500.f) - Perp * 500.f;
		static FVector Perch = FVector::ZeroVector;   // in aria, sopra i tetti (a terra si finiva dentro una trincea)
		if (At(0.2f)) { Perch = Ground(Eye0) + FVector(0.f, 0.f, 5200.f); }
		if (!Perch.IsZero()) { Me->SetActorLocation(Perch); if (UPawnMovementComponent* Mv = Me->GetMovementComponent()) { Mv->StopMovementImmediately(); } }
		if (AEyeHorde* H = AEyeHorde::Get(this); H && FMath::FloorToInt(ST) != FMath::FloorToInt(ST - Dt)) { H->ClearFoes(Me->GetActorLocation(), 9000.f, F); }
		if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; }
		if (Step == 20)
		{
			Look(Skin0 + FVector(0.f, 0.f, 300.f));
			if (At(8.f)) { Shot(TEXT("scudo_intero")); }
			if (At(9.f)) { EyeCityShield::Touch(this, Skin0, nullptr, nullptr); }
			if (At(9.35f)) { EyeCityShield::Touch(this, Skin0 + Perp * 1800.f + FVector(0.f, 0.f, 900.f), nullptr, nullptr); Shot(TEXT("onda1")); }
			if (At(9.8f)) { Shot(TEXT("onda2")); }
			if (ST > 11.f) { Next(21); }
			break;
		}
		Look(CI.Center() + Out * Dome.R * 0.6f + FVector(0.f, 0.f, Dome.H * 0.42f));
		if (At(6.f)) { S.Rounds.RemoveAll([](const FEyeNetCityRound& X) { return X.City == City; }); DamageCore(S, City, 1e6f, By); }
		for (int32 k = 0; k < 6; ++k) { if (At(6.4f + k * 0.5f)) { Shot(*FString::Printf(TEXT("in_pezzi%d"), k)); } }
		if (At(26.f)) { Shot(TEXT("incrociatore")); }
		if (ST > 27.f) { Next(98); }
		break;
	}
	case 21:   // DA VICINO: il battito, poi lo scoppio a tempi
		if (At(0.2f)) { Me->Teleport(Ground(Core + Out * 2100.f + Perp * 900.f) + FVector(0.f, 0.f, 60.f)); }
		if (AEyeHorde* H = AEyeHorde::Get(this); H && FMath::FloorToInt(ST) != FMath::FloorToInt(ST - Dt)) { H->ClearFoes(Core, 6000.f, F); }
		Look(Core + FVector(0.f, 0.f, 700.f));
		if (At(4.f)) { S.Rounds.RemoveAll([](const FEyeNetCityRound& X) { return X.City == City; }); DamageCore(S, City, 5000.f, By); }
		if (At(6.f)) { Shot(TEXT("batte1")); }
		if (At(6.25f)) { Shot(TEXT("batte2")); }
		if (At(7.f)) { DamageCore(S, City, 1e6f, By); }
		{
			static const float Sec[8] = { 7.1f, 7.3f, 7.6f, 8.1f, 8.6f, 8.85f, 9.3f, 11.f };
			for (int32 k = 0; k < 8; ++k) { if (At(Sec[k])) { Shot(*FString::Printf(TEXT("scoppio%d"), k)); } }
		}
		if (At(14.f)) { S.Cores[City] = 100; CoreHPF.Remove(City); }
		if (ST > 18.f) { Next(22); }
		break;
	case 98:
		UE_LOG(LogTemp, Display, TEXT("EyeNucleo: FINE, %d sbagliati"), Bad);
		Step = 99;
		FGenericPlatformMisc::RequestExit(false);
		break;
	}
}
