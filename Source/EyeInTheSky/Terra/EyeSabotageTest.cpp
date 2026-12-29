// EYE IN THE SKY - (Claude delle costruzioni) LA PROVA DEL SABOTAGGIO: -EyeSabotaggioTest [-EyeSabotaggioStile=0..2 di chi e' la citta'].
// Coi tasti veri: si pianta sul nucleo e scoppia; si pianta sul cuore di una caserma e i soldati corrono a toglierla; si ripianta e la si difende;
// se ne toglie una dal proprio nucleo. In due: chi entra ha -EyeSabotaggioTest, chi ospita -EyeSabotaggioCasa (tiene lontani i nemici e basta).
#include "Terra/EyeSabotage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/App.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::SabotageTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f;
	static int32 Step = 0, City = -1, Point = -1, Bad = 0, Shots = 0, Most = 0;
	static bool bSaw = false;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!L || !NS || !W || !PC || Step >= 99) { return; }
	const bool bHost = !EyeNet::IsClient(this);
	T += Dt; ST += Dt;
	Me->bGodMode = true;
	FEyeNetConquest& S = NS->Conquest;
	const int32 F = Me->GetFaction();
	auto Next = [&](int32 N) { Step = N; ST = 0.f; bSaw = false; Most = 0; };
	auto At = [&](float Sec) { return ST > Sec && ST - Dt <= Sec; };
	auto Every = [&](float Sec) { return FMath::FloorToInt(ST / Sec) != FMath::FloorToInt((ST - Dt) / Sec); };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sabotaggio_%02d_%s"), Shots++, N), true, false); };
	auto Say = [&](bool bOk, const FString& What) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *What); };
	auto Look = [&](const FVector& P) { const FRotator R = (P - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Key = [&](bool bDown) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::F, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	auto Calm = [&](const FVector& C) { if (bHost && Every(0.5f)) { if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(C, 6000.f, F); } for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (It->GetSoldierFaction() != F && FVector::DistSquared(It->GetActorLocation(), C) < FMath::Square(3500.f)) { It->Destroy(); } } } };
	auto Find = [&](int32 Id) { return S.Sabotages.FindByPredicate([Id](const FEyeNetSabotage& X) { return X.Id == Id; }); };
	static const bool bHouse = FParse::Param(FCommandLine::Get(), TEXT("EyeSabotaggioCasa"));
	if (bHouse)   // CHI OSPITA, nella prova in due: va a vedere la carica piantata dall'altro, tiene lontano chi la toglie (tranne la seconda volta) e fotografa
	{
		static int32 Seen = 0, LastId = -1; static FVector Where; static bool bThere = false; static float After = 0.f;
		const FEyeNetSabotage* X = S.Sabotages.Num() ? &S.Sabotages[0] : nullptr;
		if (X && !bThere)
		{
			++Seen; LastId = X->Id; Where = X->At; bThere = true; ST = 0.f;
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioCasa: vedo la carica %d dell'altro giocatore (%s), mancano %d s"), Seen, (LastId & CoreBit) ? TEXT("nucleo") : TEXT("cuore"), X->Left);
			const FVector Q = Where + FVector(X->N).GetSafeNormal2D() * 900.f; Me->Teleport(FVector(Q.X, Q.Y, W->GroundZ(Q) + 60.f));
		}
		if (X && Seen != 2) { Calm(Where); }
		if (!X && bThere) { bThere = false; After = 4.f; UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioCasa: la carica %d non c'e' piu' dopo %.0f s; vita del generatore %d"), Seen, ST, (LastId & CoreBit) ? CoreHP(this, LastId & ~CoreBit) : HeartHP(this, LastId & ~HeartBit)); Shot(TEXT("casa_via")); }
		if (bThere || After > 0.f) { Look(Where + FVector(0.f, 0.f, 60.f)); }
		if (After > 0.f) { After -= Dt; if (After <= 0.f) { Shot(TEXT("casa_dopo")); } }
		if (bThere && At(3.f)) { Shot(TEXT("casa_carica")); }
		return;
	}
	auto Spot = [&]() { const FVector H = HeartFeet(Point); for (float Z = 0.f; Z < 3000.f; Z += 25.f) { if (UnderHeart(Point, H - FVector(0.f, 0.f, Z))) { return H - FVector(0.f, 0.f, Z + 240.f); } } return H; };   // ai piedi del cuore, o sul pavimento sotto l'aureola
	if (Step == 0)
	{
		const UEyeSessions* Ses = UEyeSessions::Get(this);
		if (Ses && Ses->GetFaction() != F && T < 120.f) { T = FMath::Min(T, 18.f); static float Wait = 0.f; Wait += Dt; if (Wait < 90.f) { return; } }   // il personaggio non e' ancora entrato nel mondo
		if (T < (bHost ? 22.f : 80.f) || S.Cores.Num() == 0) { return; }   // (in due: chi ospita deve aver finito di caricare)
		double Best = 1e30;
		int32 Style = -1;
		FParse::Value(FCommandLine::Get(), TEXT("EyeSabotaggioStile="), Style);
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			if (IsFriendly(this, c, F) || (Style >= 0 && CityGovernor(this, c) != Style) || S.Cores[c] != 100 || !HasCore(this, c)) { continue; }
			const double D = FVector::DistSquared2D(Me->GetActorLocation(), L->Cities[c].Center());
			if (D < Best) { Best = D; City = c; }
		}
		if (City < 0)
		{
			int32 Gov[5] = {}, Full = 0;
			for (int32 c = 0; c < L->Cities.Num(); ++c) { ++Gov[FMath::Clamp(CityGovernor(this, c), 0, 4)]; Full += S.Cores[c] == 100 ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: io sono dei %s; citta' %d %d %d, altri %d, nuclei interi %d su %d"), SideName(F), Gov[0], Gov[1], Gov[2], Gov[3] + Gov[4], Full, S.Cores.Num());
			Say(false, TEXT("nessuna citta' nemica")); Step = 99; FGenericPlatformMisc::RequestExit(false); return; }
		UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: %s, dei %s; io sono dei %s"), *L->Cities[City].Name, SideName(CityGovernor(this, City)), SideName(F));
	}
	const FCityInfo& CI = L->Cities[City];
	const FVector Core = CI.CoreFeet(), Out = (Core - CI.Center()).GetSafeNormal2D();
	const int32 CoreId = City | CoreBit;
	if (bHost && S.Cut.IsValidIndex(City)) { S.Cut[City] = 0; }
	switch (Step)
	{
	case 0:
		if (FParse::Param(FCommandLine::Get(), TEXT("EyeScudiFoto"))) { Next(50); break; }
		Me->Teleport(Core + Out * 1500.f + FVector(0.f, 0.f, 150.f)); Next(1); break;
	case 50:   // SOLO LE FOTO degli scudi: da lontano, sulla pelle, un colpo, quando cade; poi quello di una caserma
	{
		const EyeCityShield::FDome D = EyeCityShield::Shape(this, City);
		const FVector Side(-Out.Y, Out.X, 0.f), Rim = CI.Center() + Out * D.R;
		static TWeakObjectPtr<ACameraActor> Cam;   // una macchina fotografica al posto degli occhi: niente mani e niente scritte
		static FVector Eye;
		if (!Cam.IsValid()) { Cam = GetWorld()->SpawnActor<ACameraActor>(); if (UCameraComponent* CC = Cam->GetCameraComponent()) { CC->bConstrainAspectRatio = false; CC->SetFieldOfView(80.f); } GAreScreenMessagesEnabled = false; }
		PC->SetViewTarget(Cam.Get());
		Me->SetActorHiddenInGame(true); { TArray<AActor*> Mine; Me->GetAttachedActors(Mine); for (AActor* X : Mine) { X->SetActorHiddenInGame(true); } }   // niente armi in mezzo alla foto
		if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; }
		auto Stand = [&](const FVector& P, float Up) { FVector Q = P; Q.Z = W->GroundZ(P) + Up; Me->Teleport(Q); Eye = Q + FVector(0.f, 0.f, 170.f); };
		auto Aim = [&](const FVector& P) { Me->SetView((P - Me->GetEye()).Rotation().Yaw, 0.f); Cam->SetActorLocationAndRotation(Eye, (P - Eye).Rotation()); };
		static float SumDt = 0.f; static int32 Frames = 0;
		Calm(Me->GetActorLocation());
		// quanto costa la pelle: dallo stesso punto, con e senza
		static float BareDt = 0.f; static int32 Bare = 0;
		auto Hide = [&](bool bHide) { for (TPair<int32, FCoreVis>& It : CoreVis) { if (It.Value.Dome) { It.Value.Dome->SetHiddenInGame(bHide, true); } } for (TPair<int32, FBarracksVis>& It : BarracksVis) { if (It.Value.Dome) { It.Value.Dome->SetHiddenInGame(bHide, true); } } };
		// (un secondo si' e uno no: appena arrivati il mondo si sta ancora costruendo, e la misura non deve dipendere da chi viene prima)
		if (ST > 5.f && ST < 13.f)
		{
			const int32 Sec = FMath::FloorToInt(ST); const float Part = ST - Sec;
			if (FMath::FloorToInt(ST - Dt) != Sec) { Hide((Sec & 1) != 0); }
			if (Part > 0.35f) { if (Sec & 1) { BareDt += FApp::GetDeltaTime(); ++Bare; } else { SumDt += FApp::GetDeltaTime(); ++Frames; } }
		}
		if (At(13.f)) { Hide(false); }
		if (ST <= Dt * 1.5f) { Stand(Rim + Out * 14000.f + Side * 5000.f, 60.f); Eye.Z += 5200.f; }
		if (ST < 15.f) { Aim(CI.Center() + FVector(0.f, 0.f, D.H * 0.35f)); }
		if (At(14.f)) { Shot(TEXT("citta_lontano")); }
		if (At(15.f)) { UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: davanti alla citta' %.1f fotogrammi al secondo, senza scudi %.1f"), Frames / FMath::Max(SumDt, 0.01f), Bare / FMath::Max(BareDt, 0.01f)); Stand(Rim + Out * 1500.f + Side * 2600.f, 60.f); }
		if (ST > 15.f && ST < 24.f) { Aim(Rim + Side * 1200.f + FVector(0.f, 0.f, 900.f)); }
		if (At(21.f)) { Shot(TEXT("citta_pelle")); }
		if (At(21.5f) || At(21.8f) || At(22.1f)) { FVector H; int32 I; const FVector E = Eye, Dr = Cam->GetActorForwardVector(); FVector To = E; for (int32 k = 0; k < 400 && EyeCityShield::Depth(D, To) > 1.0; ++k) { To += Dr * 20.f; } AEyeWar::DomeTouched(this, To); (void)H; (void)I; }
		if (At(22.3f)) { Shot(TEXT("citta_colpo")); }
		if (At(24.f)) { Stand(Core + Out * 1700.f + Side * 900.f, 60.f); }
		if (ST > 24.f && ST < 38.f) { Aim(Core + FVector(0.f, 0.f, 560.f)); }
		if (At(29.f)) { Shot(TEXT("generatore_lontano")); Stand(Core + Out * 1050.f + Side * 250.f, 60.f); }
		if (At(32.f)) { Shot(TEXT("generatore_vicino")); }
		if (At(33.f)) { DamageCore(S, City, 1e7f, F); }
		if (At(33.35f)) { Shot(TEXT("salta")); }
		if (At(34.2f)) { Shot(TEXT("cade")); }
		
		if (At(38.f))
		{
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints && Point < 0; ++p) { if (HeartHP(this, p) > 0 && PointOwner(this, p) != F) { Point = p; } }
			if (Point < 0) { Next(98); break; }
			const FRotator Y(0.f, L->Points[Point].BarracksYaw, 0.f);
			Stand(L->Points[Point].BarracksFeet() + Y.RotateVector(FVector(5200.f, 2600.f, 0.f)), 60.f); Eye.Z = L->Points[Point].BarracksFeet().Z + 1500.f;
		}
		if (ST > 38.f && ST < 60.f && Point >= 0) { Aim(L->Points[Point].BarracksFeet() + FVector(0.f, 0.f, 900.f)); }
		if (At(50.f)) { Shot(TEXT("caserma_scudo")); }
		if (At(51.f)) { Stand(L->Points[Point].BarracksFeet() + FRotator(0.f, L->Points[Point].BarracksYaw, 0.f).RotateVector(FVector(4000.f, 700.f, 0.f)), 60.f); }
		if (At(56.f)) { Shot(TEXT("caserma_scudo_vicino")); }
		if (At(57.f)) { DamageHeart(S, Point, 1e7f, F); }
		if (At(57.8f)) { Shot(TEXT("caserma_scudo_cade")); }
		if (At(60.f)) { Stand(Core + Out * 1050.f + Side * 250.f, 60.f); }   // il fumo se n'e' andato: il relitto
		if (ST > 60.f) { Aim(Core + FVector(0.f, 0.f, 420.f)); }
		if (At(68.f)) { Shot(TEXT("relitto")); }
		if (ST > 70.f) { Next(98); }
		break;
	}
	case 1:   // IL NUCLEO
		Calm(Core);
		if (ST < 10.f) { Look(Core + FVector(0.f, 0.f, 520.f)); }
		if (At(9.f)) { Shot(TEXT("generatore")); }
		if (At(10.f)) { FVector P = Core + Out * 690.f; P.Z = W->GroundZ(P) + 40.f; Me->Teleport(P); }
		if (ST > 10.f) { Look(Core + Out * 420.f + FVector(0.f, 0.f, 90.f)); }
		if (At(12.f)) { Key(true); }
		if (At(13.f)) { Shot(TEXT("pianto")); }
		if (At(15.f)) { Key(false); }
		if (At(16.5f)) { Say(Find(CoreId) != nullptr, TEXT("tenendo premuto F la carica e' sul nucleo")); if (!Find(CoreId)) { Next(4); break; } Next(2); }
		break;
	case 2:
		Calm(Core);
		if (const FEyeNetSabotage* X = Find(CoreId)) { bSaw = true; if (ST < 4.f) { Look(X->At); } else { Look(Core + FVector(0.f, 0.f, 500.f)); } }
		if (At(2.f)) { Shot(TEXT("carica")); }
		if (At(3.f)) { Me->Teleport(Me->GetActorLocation() + Out * 900.f + FVector(0.f, 0.f, 40.f)); }
		if (At(6.f)) { const FEyeNetSabotage* X = Find(CoreId); Say(X && X->Left < 14, FString::Printf(TEXT("il conto scende (%d)"), X ? X->Left : -1)); }
		if (bSaw && !Find(CoreId) && Most == 0) { Most = 1; Say(ST > 15.f, FString::Printf(TEXT("sparita dopo %.0f s da quando ho lasciato il tasto"), ST)); ST = 100.f; }
		if (At(100.3f)) { Shot(TEXT("scoppio")); }
		if (At(104.f)) { Shot(TEXT("rotto")); Say(!CityShield(this, City), TEXT("saltato il nucleo, lo scudo della citta' e' giu'")); Next(3); }
		if (ST > 30.f && ST < 90.f) { Say(false, TEXT("la carica non e' scoppiata")); Next(3); }
		break;
	case 3:   // IL CUORE DI UNA CASERMA: qui i difensori devono arrivare
		if (Point < 0)
		{
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints && Point < 0; ++p) { if (HeartHP(this, p) > 0 && PointOwner(this, p) != F) { Point = p; } }
			if (Point < 0) { Say(false, TEXT("nessuna caserma nemica col cuore")); Next(6); break; }
			UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: caserma %s"), *L->Points[Point].Name);
			Me->Teleport(L->Points[Point].BarracksFeet() + FRotator(0.f, L->Points[Point].BarracksYaw, 0.f).Vector() * 2600.f + FVector(0.f, 0.f, 200.f));
		}
		if (ST < 11.f) { Calm(Spot()); }   // (poi no: la squadra dell'allarme deve poter arrivare)
		if (At(9.f)) { Me->Teleport(Spot() + FRotator(0.f, L->Points[Point].BarracksYaw, 0.f).Vector() * 480.f + FVector(0.f, 0.f, 60.f)); }
		if (ST > 9.f) { Look(Spot() + FVector(0.f, 0.f, 130.f)); }
		if (At(11.5f)) { Key(true); }
		if (At(14.5f))
		{
			Key(false);
			const FEyeNetSabotage* X = Find(Point | HeartBit);
			Say(X != nullptr, FString::Printf(TEXT("la carica e' sul cuore della caserma (a %.0f cm dal centro, io a %.0f)"), X ? FVector::Dist2D(X->At, Spot()) : -1.f, FVector::Dist2D(Me->GetActorLocation(), Spot())));
			Shot(TEXT("caserma"));
			if (!X) { Next(6); break; }
			Next(4);
		}
		break;
	case 4:   // non la difendo
	{
		if (Point < 0) { Next(3); break; }
		const FEyeNetSabotage* X = Find(Point | HeartBit);
		if (X) { bSaw = true; Look(X->At); }
		if (Every(3.f) && X) { int32 Fi[4] = {}, Wo[4] = {}, Fj[4] = {}; const int32 Own = PointOwner(this, Point); if (AEyeHorde* H = AEyeHorde::Get(this)) { UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: %s"), *H->WhereAre(Own, X->At)); H->FightersAndWorkersAt(X->At, 420.f, Fi, Wo); H->FightersAndWorkersAt(X->At, 3500.f, Fj, Wo); } if (Own >= 0 && Own < 4) { UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: mancano %d s, difensori accanto %d, entro 35 m %d, mani sopra %d"), X->Left, Fi[Own], Fj[Own], X->bPulled ? 1 : 0); } }
		if (At(8.f)) { Shot(TEXT("difensori")); }
		if ((bSaw && !X) || ST > 24.f) { Say(HeartHP(this, Point) > 0, FString::Printf(TEXT("senza difesa i soldati la tolgono (dopo %.0f s) e il cuore vive"), ST)); Next(HeartHP(this, Point) > 0 ? 5 : 6); }
		break;
	}
	case 5:   // di nuovo, e stavolta la difendo
		Calm(Spot());
		if (ST < 4.f) { Look(Spot() + FVector(0.f, 0.f, 130.f)); }
		if (At(0.2f)) { Me->Teleport(Spot() + FRotator(0.f, L->Points[Point].BarracksYaw, 0.f).Vector() * 480.f + FVector(0.f, 0.f, 60.f)); }   // (la battaglia lo puo' aver spinto via)
		if (At(0.3f) || At(0.9f) || At(1.6f) || At(3.f)) { const FVector D = Me->GetActorLocation() - Spot(); UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: a %.1f s io sono a %.0f %.0f %.0f dal cuore, velocita' %.0f"), ST, D.X, D.Y, D.Z, Me->GetVelocity().Size()); }
		if (At(1.7f)) { Key(true); }
		if (At(4.6f)) { Key(false); Say(Find(Point | HeartBit) != nullptr, FString::Printf(TEXT("ripiantata (io a %.0f cm, %s%s)"), FVector::Dist2D(Me->GetActorLocation(), Spot()), Me->IsDead() ? TEXT("morto") : TEXT("vivo"), HeartHP(this, Point) > 0 ? TEXT("") : TEXT(", cuore gia' rotto"))); }
		if (Find(Point | HeartBit)) { bSaw = true; }
		if (ST > 5.f && bSaw && !Find(Point | HeartBit) && Most == 0) { Most = 1; ST = 100.f; }
		if (At(100.4f)) { Shot(TEXT("cuore_scoppio")); }
		if (At(103.f)) { Say(HeartHP(this, Point) == 0, TEXT("difesa venti secondi: il cuore e' rotto")); Shot(TEXT("cuore_rotto")); Next(6); }
		if (ST > 40.f && ST < 90.f) { Say(false, TEXT("non e' scoppiata")); Next(6); }
		break;
	case 6:   // DALLA PARTE DI CHI DIFENDE: una carica nemica sul nostro nucleo
	{
		const int32 Home = HomeCity(F);
		if (!bHost || !L->Cities.IsValidIndex(Home)) { Next(98); break; }
		const FVector C = L->Cities[Home].CoreFeet(), O = (C - L->Cities[Home].Center()).GetSafeNormal2D();
		if (At(0.1f) || ST <= Dt * 1.5f) { Me->Teleport(C + O * 1300.f + FVector(0.f, 0.f, 150.f)); }
		if (At(12.f))
		{
			FEyeNetSabotage& X = S.Sabotages.AddDefaulted_GetRef();
			X.Id = Home | CoreBit; X.Side = (uint8)((F + 1) % 3); X.At = C + O * 440.f + FVector(0.f, 0.f, 80.f); X.N = O; X.Fuse = 20.f; X.bLive = true;
			if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(C, 3000.f, -1); }
			FVector P = C + O * 690.f; P.Z = W->GroundZ(P) + 40.f; Me->Teleport(P);
		}
		if (ST > 12.f) { Look(C + O * 440.f + FVector(0.f, 0.f, 80.f)); }
		if (At(13.f)) { Key(true); }
		if (At(14.f)) { Shot(TEXT("la_tolgo")); }
		if (At(17.f)) { Key(false); Say(!Find(Home | CoreBit) && S.Cores[Home] == 100, TEXT("tenendo premuto F tolgo la carica dal nostro nucleo")); Next(98); }
		break;
	}
	case 98:
		UE_LOG(LogTemp, Display, TEXT("EyeSabotaggioTest: FINE, %d sbagliati"), Bad);
		Step = 99;
		FGenericPlatformMisc::RequestExit(false);
		break;
	}
}
