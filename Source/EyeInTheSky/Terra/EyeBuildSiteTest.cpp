// EYE IN THE SKY - (Claude delle costruzioni) LA PROVA DEI COSTRUTTORI: -EyeCostruttoriTest -EyeFaction=0|1|2.
//  Una caserma nemica cade e passa alla fazione di chi gioca, si chiamano gli operai, arriva il costruttore. Si fotografa mentre lavora, si misura se
//  un suo pezzo entra nei muri, gli si spara come farebbe un giocatore, si guarda se cade, se i lavori rallentano, se ne torna un altro e se alla fine se ne va.
//  In due: chi entra con -EyeCostruttoriSpia dice ogni tre secondi dove vede il costruttore e cosa gli manca (deve essere lo stesso di chi ospita).
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeBuildSite.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::BuildersTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f, Tell = 0.f, Slow = 0.f;
	static int32 Step = 0, Pt0 = -1, View = 0, Shots = 0, In = 0, Seen = 0, Build0 = 0;
	static FString Where;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !NS || !W || Step >= 99) { return; }
	FEyeNetConquest& S = NS->Conquest;
	T += Dt; ST += Dt;
	Me->bGodMode = true;
	const int32 F = Me->GetFaction();
	auto Next = [&](int32 N) { Step = N; ST = 0.f; };
	auto Past = [&](float X) { return ST > X && ST - Dt <= X; };
	auto Say = [&](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeCostruttoriTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Costruttori_%d_%02d_%s"), F, Shots++, N), true, false); };
	AEyeBuildSite* B = nullptr;
	for (TActorIterator<AEyeBuildSite> It(GetWorld()); It; ++It) { if (!It->Over() && (Pt0 < 0 || It->GetPlace() == Pt0)) { B = *It; break; } }
	if (EyeNet::IsClient(this))
	{
		if (S.Rigs.Num() > 0 && Pt0 < 0) { Pt0 = S.Rigs[0].Place; }
		if (Pt0 >= 0 && !(Pt0 & CoreBit)) { Me->Teleport(L->Points[Pt0].BarracksFeet() + FVector(2600.f, 1100.f, 1900.f)); }
		if (T > Tell) { Tell = T + 3.f; UE_LOG(LogTemp, Display, TEXT("EyeCostruttoriSpia: %s"), B ? *B->Tell() : TEXT("nessun costruttore")); }
		return;
	}
	if (Step == 0)
	{
		const UEyeSessions* Ses = UEyeSessions::Get(this);
		if (Ses && Ses->GetFaction() != F && T < 120.f) { T = FMath::Min(T, 12.f); static float Wait = 0.f; Wait += Dt; if (Wait < 90.f) { return; } }   // il personaggio non e' ancora entrato nel mondo
		if (T < 14.f || S.Owners.Num() == 0) { return; }
		static const bool bTwo = FParse::Param(FCommandLine::Get(), TEXT("EyeCostruttoriDue"));      // in due: si comincia quando l'altro e' entrato
		static float Since = 0.f;
		if (bTwo && (GetWorld()->GetNumPlayerControllers() < 2 || (Since += Dt) < 25.f) && T < 260.f) { return; }
		int32 City = -1;
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (IsFrontier(this, c, F) && L->Cities[c].Planet == HomePlanet(F)) { City = c; } }
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (!IsFriendly(this, c, F)) { City = c; } }
		if (City < 0) { Say(false, TEXT("nessuna citta' nemica")); Step = 99; return; }
		for (int32 p = L->Cities[City].FirstPoint; p < L->Cities[City].FirstPoint + L->Cities[City].NumPoints; ++p) { if (L->Points[p].Kind == EPointKind::District && Pt0 < 0) { Pt0 = p; } }
		if (Pt0 < 0) { Pt0 = L->Cities[City].FirstPoint + 1; }
		Me->Teleport(L->Points[Pt0].BarracksDoor() + FVector(0.f, 0.f, 200.f));
		Next(1);
		return;
	}
	const FPoint& Pt = L->Points[Pt0];
	const FVector Feet = Pt.BarracksFeet(), Out = (Pt.BarracksDoor() - Feet).GetSafeNormal2D(), Side(-Out.Y, Out.X, 0.f);
	// una macchina fotografica al posto degli occhi: niente mani, niente scritte
	static TWeakObjectPtr<ACameraActor> Cam;
	static FVector Last = FVector::ZeroVector;
	APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!Cam.IsValid()) { Cam = GetWorld()->SpawnActor<ACameraActor>(); if (UCameraComponent* CC = Cam->GetCameraComponent()) { CC->bConstrainAspectRatio = false; CC->SetFieldOfView(78.f); } GAreScreenMessagesEnabled = false; }
	if (PC) { PC->SetViewTarget(Cam.Get()); if (PC->GetHUD()) { PC->GetHUD()->bShowHUD = false; } }
	Me->SetActorHiddenInGame(true); { TArray<AActor*> Mine; Me->GetAttachedActors(Mine); for (AActor* X : Mine) { X->SetActorHiddenInGame(true); } }
	auto From = [&](const FVector& Eye, const FVector& To) { Me->Teleport(Eye - FVector(0.f, 0.f, 80.f)); Cam->SetActorLocationAndRotation(Eye, (To - Eye).Rotation()); };
	// nessuno disturba il cantiere
	static float CalmT = 0.f;
	if ((CalmT += Dt) > 1.f) { CalmT = 0.f; if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(Feet, Pt.Half + 9000.f, F); } }
	// le viste: larga dall'alto, di lato bassa, di fianco, il primo piano. Se un muro copre, si prova un po' piu' in la'
	auto Watch = [&](int32 K)
	{
		FVector C = Last.IsZero() ? Feet + FVector(0.f, 0.f, 400.f) : Last;
		if (B) { B->Spot(C); }
		Last = C;
		if (F == 1 && B && K > 0) { C.Z += 260.f; }      // la faccia, non i piedi
		static int32 WasK = -1; static float Pick = 0.f, Hold = 0.f;
		static const float Far[4] = { 3300.f, 1900.f, 1150.f, 640.f }, High[4] = { 1500.f, 420.f, 90.f, 130.f };
		const FVector To = K == 0 ? FMath::Lerp(C, Feet, 0.45f) + FVector(0.f, 0.f, 200.f) : C + FVector(0.f, 0.f, K == 1 ? 260.f : (K == 2 ? 120.f : 0.f));
		const float Base = (float)FMath::RadiansToDegrees(FMath::Atan2(C.Y - Feet.Y, C.X - Feet.X)) + (F == 1 && K >= 2 ? 180.f : 0.f);      // i cantori guardano la caserma: si fotografano da li'
		auto Eye = [&](float A) { FVector E = C + FRotator(0.f, Base + A, 0.f).Vector() * Far[K]; E.Z = C.Z + High[K]; return E; };
		auto Clear = [&](const FVector& E) { for (int32 x = -1; x < 2; ++x) { for (int32 y = -1; y < 2; ++y) { const FVector Q = E + FVector(x * 160.f, y * 160.f, 0.f); if (W->IsSolid(AEyeVoxelWorld::ToVoxel(Q)) || !W->LineOfSight(Q, C + FVector(0.f, 0.f, 150.f))) { return false; } } } return true; };
		Hold += Dt;
		if (WasK != K || (Hold > 0.6f && !Clear(Eye(Pick))))
		{
			WasK = K; Hold = 0.f;
			static const float Try[14] = { 32.f, -32.f, 58.f, -58.f, 8.f, 85.f, -85.f, 108.f, -108.f, 20.f, -20.f, 130.f, -130.f, 180.f };
			for (float A : Try) { Pick = A; if (Clear(Eye(A))) { break; } }
		}
		From(Eye(Pick), To);
	};
	const FEyeNetFront* Fr = EyeConquest::Front(this, Pt0);
	const FEyeNetRig* R = S.Rigs.FindByPredicate([](const FEyeNetRig& X) { return X.Place == Pt0; });
	int32 Men = 0, Guard = 0, Foes = 0;
	if (AEyeHorde* H = AEyeHorde::Get(this))
	{
		int32 Fi[4], Wo[4], Box[4];
		H->FightersAndWorkersAt(Feet, Pt.Half + 1300.f, Fi, Wo);
		H->CountInRect(Feet, Pt.Half + 300.f, Box);
		Men = Wo[F]; Guard = Fi[F];
		for (int32 s = 0; s < 4; ++s) { Foes += s == F ? 0 : Box[s]; }
	}
	static float Call = 0.f;
	if (Step == 6 && Men < 5 && T > Call && S.Barracks[Pt0] < 100) { Call = T + 30.f; UE_LOG(LogTemp, Display, TEXT("EyeCostruttoriTest: restano %d operai, la battaglia ne ha uccisi: ne chiamo altri (%d)"), Men, IssueOrder(EyeGeneral::Workers, Pt0) ? 1 : 0); }
	if (Step >= 2 && T > Tell) { Tell = T + 6.f; UE_LOG(LogTemp, Display, TEXT("EyeCostruttoriTest: %.0f s, fatto %d%%, resa %.2f, operai %d, soldati %d, nemici dentro %d, %s"), ST, Fr ? Fr->Build : -1, EyeBuildSite::Pace(S, Pt0), Men, Guard, Foes, B ? *B->Tell() : TEXT("nessun costruttore")); }
	if (B && Step >= 2) { ++Seen; FString Who; if (B->Buried(Who) > 0) { ++In; if (Where.Len() < 300 && !Where.Contains(Who)) { Where += Who + TEXT("; "); } } }
	switch (Step)
	{
	case 1:
		From(Feet + Out * (Pt.Half + 1500.f) + Side * 1100.f + FVector(0.f, 0.f, 2600.f), Feet);
		if (ST > 12.f)
		{
			RazeBarracks(S, Pt0, F);
			CapturePoint(S, Pt0, F);
			S.Garrison[Pt.City * Sides + F] = 150;
			if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(Feet, Pt.Half + 5000.f, F); H->DropIn(Pt.City, F, 12, 0, Pt.BarracksDoor() + Out * 800.f, nullptr); }
			Say(IssueOrder(EyeGeneral::Workers, Pt0), FString::Printf(TEXT("operai dei %s chiamati a %s"), SideName(F), *Pt.Name));
			Next(2);
		}
		break;
	case 2:   // arriva
		Watch(0);
		if (R && B) { Say(R->Side == F, FString::Printf(TEXT("arrivato il costruttore dopo %.0f s"), ST)); Next(3); }
		else if (ST > 60.f) { Say(false, TEXT("non e' arrivato nessun costruttore")); Next(9); }
		break;
	case 3:   // lavora: quattro viste, tre giri
	{
		const int32 K = FMath::Min(15, FMath::FloorToInt(ST / 2.6f));
		static const int32 Plan[16] = { 0, 0, 1, 1, 2, 3, 0, 2, 1, 3, 2, 1, 0, 2, 3, 1 };
		Watch(Plan[K]);
		if (View != K) { View = K; }
		if (FMath::Fmod(ST, 2.6f) > 2.2f && Shots <= K) { static const TCHAR* Nm[4] = { TEXT("largo"), TEXT("lavoro"), TEXT("fianco"), TEXT("vicino") }; Shot(Nm[Plan[K]]); }
		if (ST > 42.f) { Build0 = Fr ? Fr->Build : 0; Say(Build0 > 0, FString::Printf(TEXT("i muri crescono: %d%%"), Build0)); Next(4); }
		break;
	}
	case 4:   // gli si spara come un giocatore nemico (il raggio vero, il colpo vero)
	{
		if (!B) { Say(false, TEXT("sparito prima dei colpi")); Next(6); break; }
		Watch(1);
		FVector C, H;
		if (Past(2.f))
		{
			int32 Id = -1, Hits = 0;
			const uint16 Was = R ? R->Gone : 0;
			for (int32 k = 0; k < 40 && B->Spot(C); ++k)
			{
				const FVector E = C + (C - Feet).GetSafeNormal2D() * 900.f + FVector(0.f, 0.f, 120.f);
				if (RayBarracks(E, (C - E).GetSafeNormal(), 3000.f, H, Id, (F + 1) % 3) && (Id & EyeBuildSite::RigBit)) { ++Hits; HitBarracks(this, Id, 120.f, H, (F + 1) % 3); }
				R = S.Rigs.FindByPredicate([](const FEyeNetRig& X) { return X.Place == Pt0; });
				if (R && R->Gone != Was) { break; }
			}
			Say(Hits > 0 && R && R->Gone != Was, FString::Printf(TEXT("i colpi lo prendono (%d) e gli cade un pezzo (mancano %x)"), Hits, R ? R->Gone : 0));
			int32 Mine = -1; float Q = 0.f;
			Say(!RayBarracks(C + Out * 900.f, -Out, 2000.f, H, Mine, F) || !(Mine & EyeBuildSite::RigBit) || Mine < 0, TEXT("i colpi della sua fazione non lo toccano"));
			(void)Q;
		}
		if (Past(2.35f)) { Shot(TEXT("pezzo_cade")); }
		if (Past(4.f)) { Shot(TEXT("pezzo_a_terra")); }
		if (Past(5.f)) { for (int32 k = 0; k < 14 && B->Spot(C); ++k) { ServerBarracksBlast(C, 700.f, 900.f); } }
		if (F == 1 && Past(5.2f)) { for (int32 k = 0; k < 7; ++k) { HitBarracks(this, EyeBuildSite::RigBit | (k << EyeBuildSite::PartShift) | Pt0, 599.f, Feet, 2); } }      // i cantori sono lontani uno dall'altro: uno per uno
		if (Past(5.7f)) { Shot(TEXT("rotto")); }
		if (Past(9.f)) { Shot(TEXT("relitto")); Slow = EyeBuildSite::Pace(S, Pt0); Say(Slow < 0.6f, FString::Printf(TEXT("a pezzi: i lavori vanno al %.0f%%"), Slow * 100.f)); Next(5); }
		break;
	}
	case 5:   // ne arriva un altro
		Watch(0);
		if (EyeBuildSite::Pace(S, Pt0) > 0.95f) { Say(true, FString::Printf(TEXT("dopo %.0f s ne e' arrivato un altro"), ST)); Next(6); }
		else if (ST > 60.f || S.Barracks[Pt0] >= 100) { Say(S.Barracks[Pt0] >= 100, TEXT("la caserma e' finita prima che tornasse")); Next(6); }
		break;
	case 6:   // finisce, e se ne va
		Watch(ST < 10.f ? 1 : 0);
		if (Past(9.f)) { Shot(TEXT("di_nuovo")); }
		if (Past(50.f) || Past(90.f)) { Shot(TEXT("cresce")); }
		if (S.Barracks[Pt0] >= 100 || ST > 170.f) { Say(S.Barracks[Pt0] >= 100, FString::Printf(TEXT("caserma rifatta (%d)"), S.Barracks[Pt0])); Shot(TEXT("rifatta")); Next(7); }
		break;
	case 7:
		Watch(0);
		if (Past(5.f)) { Shot(TEXT("parte")); }
		if (!R || ST > 40.f) { Say(!R, FString::Printf(TEXT("finito il lavoro se n'e' andato (%.0f s)"), ST)); Next(9); }
		break;
	case 9:
		Say(Seen == 0 || In * 50 < Seen, FString::Printf(TEXT("dentro i muri per %d fotogrammi su %d (%s)"), In, Seen, *Where));
		UE_LOG(LogTemp, Display, TEXT("EyeCostruttoriTest: FINE"));
		Step = 99;
		FGenericPlatformMisc::RequestExit(false);
		break;
	default: break;
	}
}
