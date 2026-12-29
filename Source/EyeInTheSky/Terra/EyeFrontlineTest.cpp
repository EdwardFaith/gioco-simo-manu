// EYE IN THE SKY - (Claude di Simo) la prova della Conquista: -EyeConquista -EyeConquistaTest (anche in due, uno con ?listen).
#include "Terra/EyeFrontline.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeConvoy.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

void EyeFrontline::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0, Aim = -1, Shot = 0, Before = 0;
	const FEyeNetFrontline* S = State(Ctx);
	const FGraph* G = Graph(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeNetState* N = AEyeNetState::Get(Ctx);
	if (!S || !G || !L || !W || !N || !Me->IsReady()) { return; }
	const bool bGuest = EyeNet::IsClient(Ctx);
	const TCHAR* Who = bGuest ? TEXT("C") : TEXT("H");
	const int32 F = Me->GetFaction();
	auto Snap = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeFronte_%s_%s"), Who, Name), true, false); ++Shot; };
	auto Next = [&]() { ++Step; T = 0.f; };
	auto State2 = [&]() { FString O; for (int32 i = 0; i < G->Num; ++i) { O += FString::Printf(TEXT("%c%d "), L->Points[G->First + i].Letter, PointOwner(Ctx, G->First + i)); } return O; };
	static float LogT = 0.f;
	LogT += Dt;
	if (LogT > 10.f)
	{
		LogT = 0.f;
		int32 Tanks = 0;
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It; ++It) { ++Tanks; }
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: giro %d fase %d, mancano %.0f s, punti %s, valgono %d %d %d, truppe %d %d %d, mezzi %d, vita %.0f"), Who, S->Round, S->Stage, S->Left, *State2(), Worth(Ctx, 0), Worth(Ctx, 1), Worth(Ctx, 2),
			Garrison(Ctx, S->City, 0), Garrison(Ctx, S->City, 1), Garrison(Ctx, S->City, 2), Tanks, Me->GetHealth());
	}
	T += Dt;
	static const bool bBirth = FParse::Param(FCommandLine::Get(), TEXT("EyeNascitaTest"));
	if (bBirth)   // (Claude di Manu) si nasce nella capitale, INVIO porta al fronte, da morti si rinasce li'
	{
		static int32 B = 0;
		const float Away = FVector::Dist2D(Me->GetActorLocation(), L->Cities[S->City].Center()) / 100.f;
		const int32 Here = CityAt(Ctx, Me->GetActorLocation(), 8000.f);
		auto Key = [](bool bDown) { FSlateApplication::Get().SetAllUserFocusToGameViewport(); const FKeyEvent Ev(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0); if (bDown) { FSlateApplication::Get().ProcessKeyDownEvent(Ev); } else { FSlateApplication::Get().ProcessKeyUpEvent(Ev); } };
		auto Log = [&](const TCHAR* What, bool bOk) { UE_LOG(LogTemp, Display, TEXT("EyeNascita %s: %s %s (fazione %d, citta' %s di %d, dal fronte %.0f m, vita %.0f)"), Who, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), What, F, Here >= 0 ? *L->Cities[Here].Name : TEXT("-"), Here >= 0 ? CityGovernor(Ctx, Here) : -1, Away, Me->GetHealth()); };
		// il volume vero del motore, dopo il caricamento (da provare con -ini:GameUserSettings:[EyeInTheSky]:Volume=0 e -DeterministicAudio)
		static float VolT = 0.f; VolT += Dt;
		if (VolT > 10.f)
		{
			VolT = 0.f;
			if (FAudioDeviceHandle AD = GEngine->GetMainAudioDevice()) { FAudioDevice* Dev = AD.GetAudioDevice(); FAudioThread::RunCommandOnAudioThread([Dev]() { UE_LOG(LogTemp, Display, TEXT("EyeNascita: volume del motore %.2f"), Dev->GetTransientPrimaryVolume()); }); }
		}
		if (B == 0 && T > 14.f) { Log(TEXT("nato nella sua capitale"), AtHome(Me) && Here >= 0 && L->Cities[Here].City.Capital == F); Snap(TEXT("nascita1")); B = 1; T = 0.f; }
		else if (B == 1 && T > 2.f) { Key(true); B = 2; T = 0.f; }
		else if (B == 2 && T > 0.2f) { Key(false); B = 3; T = 0.f; }
		else if (B == 3 && T > 16.f) { Log(TEXT("INVIO: al campo del fronte"), !AtHome(Me) && FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) < 6000.f); Snap(TEXT("nascita2")); Me->TakeDamage(9999.f, FDamageEvent(), nullptr, nullptr); B = 4; T = 0.f; }
		else if (B == 4 && T > 14.f) { Log(TEXT("morto e rinato al fronte"), !Me->IsDead() && Away < 2500.f); B = 5; T = 0.f; }
		else if (B == 5 && T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeNascita %s: FINE"), Who); B = 6; if (!EyeNet::IsNet(Ctx)) { FGenericPlatformMisc::RequestExit(false); } }
		return;
	}
	static const bool bConvoy = FParse::Param(FCommandLine::Get(), TEXT("EyeConvoglioTest"));
	static const bool bWarEnd = FParse::Param(FCommandLine::Get(), TEXT("EyeFineGuerraTest"));
	if (bWarEnd) { return; }   // (Claude di Manu) la fine della guerra: AEyeWar::WarEndTest
	if (bConvoy) { EyeConvoy::Test(Ctx, Me, Dt); return; }   // (Claude di Manu) i convogli
	static const bool bTrench = FParse::Param(FCommandLine::Get(), TEXT("EyeTrinceaTest"));
	if (bTrench) { if (!bGuest) { TrenchTest(Ctx, Me, Dt); } return; }   // (Claude di Manu) il corridoio
	// parti brevi: 1 campo, punto, morte; 2 allerta e fronte nuovo; 3 si guarda la guerra dei soldati
	static const int32 Part = [](){ int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeConquistaParte="), V); return V; }();
	if (Part == 1 && Step == 6) { Step = 10; T = 0.f; }
	if (Part == 2 && Step == 0 && T > 6.f) { Step = 6; T = 0.f; Me->bGodMode = true; }
	if (Part == 3)
	{
		static float Look = 0.f;
		Me->bGodMode = true;
		Look += Dt;
		if (T > 6.f && Step == 0) { Step = 1; Me->Teleport(L->Points[G->First + G->Home[(F + 1) % 3]].BarracksDoor() + FVector(0.f, 0.f, 4.f)); }
		if (Look > 10.f)
		{
			Look = 0.f;
			FString O;
			for (int32 i = 0; i < G->Num; ++i) { if (const FEyeNetFront* Fr = EyeConquest::Front(Ctx, G->First + i)) { O += FString::Printf(TEXT("%c: %d/%d/%d chi %d %d%%  "), L->Points[G->First + i].Letter, Fr->Count0, Fr->Count1, Fr->Count2, Fr->Capper, Fr->Progress); } }
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: dentro i rettangoli %s"), Who, *O);
		}
		if (T > 40.f && Step == 1) { Step = 2; Snap(TEXT("7guerra")); }
		if (T > 100.f) { FGenericPlatformMisc::RequestExit(false); }
		return;
	}
	if (Part == 5)   // gli eventi (con -EyeEventoOgni=8): il mostro, poi la luna; chi entra guarda soltanto
	{
		static float Total = 0.f;
		static int32 P5 = 0, Was = -1, Ends = -1, Men0 = 0;
		Total += Dt;
		if (S->Event != Was || S->EventN != Ends)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeEventoTest %s: evento %d, finiti %d, vincitore %d, punto %d di %d, onore %d, uomini %d, risorse %d"), Who, S->Event, S->EventN, S->EventWinner, S->EventPoint, S->EventPoint >= 0 ? PointOwner(Ctx, S->EventPoint) : -1, Honor(), Garrison(Ctx, S->City, F), GoodsOf(Ctx, F));
			Was = S->Event; Ends = S->EventN; T = 0.f;
			if (bGuest && S->Event) { Snap(S->Event == Beast ? TEXT("14mostro") : (S->Event == MoonComing ? TEXT("15luna") : TEXT("16libero"))); }
		}
		if (Total > 135.f) { UE_LOG(LogTemp, Display, TEXT("EyeEventoTest %s: TEMPO SCADUTO al passo %d"), Who, P5); FGenericPlatformMisc::RequestExit(false); return; }
		Me->bGodMode = true;
		if (S->EventN >= (FParse::Param(FCommandLine::Get(), TEXT("EyeEventoLuna")) ? 1 : 2) && T > 4.f) { FGenericPlatformMisc::RequestExit(false); return; }
		if (bGuest) { return; }
		const FVector To = S->EventAt + FVector(0.f, 0.f, 900.f) - Me->GetEye();
		if (S->Event == Beast)
		{
			AEyeBeast* B = nullptr;
			for (TActorIterator<AEyeBeast> It(Ctx->GetWorld()); It; ++It) { B = *It; }
			Me->SetView(To.Rotation().Yaw, To.Rotation().Pitch);
			if (P5 == 0 && T > 4.f) { Snap(TEXT("14mostro")); P5 = 1; }
			if (P5 == 1 && T > 6.f && B) { B->SetLifeForTest(20.f); P5 = 2; }
			if (P5 == 2 && B) { B->TakeDamage(60.f, FDamageEvent(), nullptr, Me); }   // finche' e' sotto terra non vale
		}
		else if (S->Event == MoonComing)
		{
			if (P5 < 3)
			{
				P5 = 3;
				const FVector C = L->Cities[S->City].Center();
				FVector At = S->EventAt + ((C - S->EventAt).GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : (C - S->EventAt).GetSafeNormal2D()) * 15000.f;
				At.Z = W->GetGen().SampleNow(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * VoxelSize + 9000.f;
				Me->Teleport(At);
				Me->SetRiding(true);   // fermo in aria, per la foto
			}
			Me->SetView(To.Rotation().Yaw, To.Rotation().Pitch);
			if (P5 == 3 && S->EventLeft < 10.f) { Snap(TEXT("15luna")); P5 = 4; }
			if (P5 == 4 && S->EventLeft < 6.f) { Snap(TEXT("15luna2")); P5 = 5; }
		}
		else if (S->Event == MoonFell)
		{
			if (P5 < 6)
			{
				P5 = 6;
				Me->SetRiding(false);
				Snap(TEXT("16libero"));
				// di chi ospita: collegato apposta, per poterlo prendere
				if (AEyeNetState* NS = AEyeNetState::Get(Ctx)) { for (int32 i = 0; i < G->Num; ++i) { if (G->First + i != S->EventPoint) { NS->Conquest.Owners[G->First + i] = (uint8)F; } } }
			}
			if (P5 == 6 && T > 2.f) { Me->Teleport(L->Points[S->EventPoint].BarracksFeet() + FVector(0.f, 0.f, 150.f)); P5 = 7; }
		}
		return;
	}
	if (Part == 4)   // le squadre: chi ospita (il capo) ordina un punto, chi entra lo vede, muore e rinasce accanto a lui
	{
		static float Total = 0.f;
		static int32 P4 = 0;
		Total += Dt;
		if (Total > 105.f) { UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: TEMPO SCADUTO al passo %d"), Who, P4); FGenericPlatformMisc::RequestExit(false); return; }
		TArray<AEyeSurvivor*> Team;
		EyeSquad::Members(Me, Team);
		static const bool bAlone = FParse::Param(FCommandLine::Get(), TEXT("EyeSolo"));
		if (P4 == 0)
		{
			if (T < 7.f || !W->IsAreaReady(Me->GetActorLocation(), 2) || (!bAlone && Team.Num() < 2)) { return; }
			UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: squadra %s, siamo in %d, capo %s, io %s"), Who, EyeSquad::Name(EyeSquad::Of(Me)), Team.Num(), *EyeNet::NameOf(Team[0]), *EyeNet::NameOf(Me));
			P4 = 1; T = 0.f;
			return;
		}
		if (Team.Num() == 0) { return; }
		bool bDef = false;
		if (bAlone)   // da soli, coi tasti veri: P (i soldati mi seguono), un tocco (ci vanno), un tocco su un punto (ordine)
		{
			auto Key = [](bool bDown, const FKey& K)
			{
				FSlateApplication::Get().SetAllUserFocusToGameViewport();
				const FKeyEvent Ev(K, FModifierKeysState(), 0, false, 0, 0);
				if (bDown) { FSlateApplication::Get().ProcessKeyDownEvent(Ev); } else { FSlateApplication::Get().ProcessKeyUpEvent(Ev); }
			};
			AEyeHorde* H = AEyeHorde::Get(Ctx);
			int32 Sq = 0, Men = 0;
			H->LedBy(Me, Sq, Men);
			TArray<EyeSquad::FPing> Pn;
			EyeSquad::Pings(Me, Pn);
			if (P4 == 1 && T > 2.f) { Me->bGodMode = true; H->DropIn(S->City, F, 16, 0, Me->GetActorLocation() + FVector(600.f, 0.f, 0.f), nullptr); P4 = 2; T = 0.f; }
			else if (P4 == 2 && T > 9.f) { Me->SetView(G->CampYaw[F], -12.f); Key(true, EKeys::P); P4 = 3; T = 0.f; }
			else if (P4 == 3 && T > 1.f) { Key(false, EKeys::P); P4 = 4; T = 0.f; }
			else if (P4 == 4 && T > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeSquadTest S: P premuto: soldati con me %d (squadre %d), richiami %d (deve essere 0)"), Men, Sq, Pn.Num()); Snap(TEXT("11conme")); P4 = 5; T = 0.f; }
			else if (P4 == 5 && T > 1.f) { Key(true, EKeys::T); P4 = 6; T = 0.f; }
			else if (P4 == 6 && T > 0.15f) { Key(false, EKeys::T); P4 = 7; T = 0.f; }
			else if (P4 == 7 && T > 1.2f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest S: T toccato: richiami %d, tipo %d, a %.0f m, ultimo ordine %d (attacca e' %d)"), Pn.Num(), Pn.Num() ? Pn[0].Kind : -1, Pn.Num() ? FVector::Dist(Pn[0].At, Me->GetActorLocation()) / 100.f : 0.f, AEyeWar::Get(Ctx)->GetLastOrder(), EyeGeneral::Attack);
				Snap(TEXT("12qui"));
				Aim = G->First;
				const FRotator R = (L->Points[Aim].BarracksFeet() + FVector(0.f, 0.f, 2000.f) - Me->GetEye()).Rotation();
				Me->SetView(R.Yaw, R.Pitch);
				P4 = 8; T = 0.f;
			}
			else if (P4 == 8 && T > 1.f) { Key(true, EKeys::T); P4 = 9; T = 0.f; }
			else if (P4 == 9 && T > 0.15f) { Key(false, EKeys::T); P4 = 10; T = 0.f; }
			else if (P4 == 10 && T > 1.2f)
			{
				const int32 O = EyeSquad::OrderPoint(Me, bDef);
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest S: T sul palazzo: ordine %d (deve essere %d)"), O, Aim);
				{ H->DebugUnit((F + 1) % 3, 0, Me->GetActorLocation() + FRotator(0.f, G->CampYaw[F], 0.f).Vector() * 1100.f); }
				P4 = 11; T = 0.f;
			}
			else if (P4 == 11 && T > 0.3f)
			{
				FVector E = FVector::ZeroVector;
				H->NearestUnit(Me->GetActorLocation(), (F + 1) % 3, E);
				Me->SetView((E + FVector(0.f, 0.f, 110.f) - Me->GetEye()).Rotation().Yaw, (E + FVector(0.f, 0.f, 110.f) - Me->GetEye()).Rotation().Pitch);
				const uint8 K = EyeSquad::Ping(Me);
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest S: guardo un nemico a %.0f m: richiamo %d (2 nemico)"), FVector::Dist(E, Me->GetActorLocation()) / 100.f, K);
				P4 = 12; T = 0.f;
			}
			else if (P4 == 12 && T > 0.6f) { Snap(TEXT("13nemico")); P4 = 13; T = 0.f; }
			else if (P4 == 13 && T > 3.f) { FGenericPlatformMisc::RequestExit(false); }
			return;
		}
		if (Team[0] == Me)   // il capo
		{
			if (P4 == 1 && T > 4.f)
			{
				Aim = G->First + G->Home[F];
				for (int32 i = 0; i < G->Num; ++i) { if (CanTake(Ctx, G->First + i, F)) { Aim = G->First + i; break; } }
				const FRotator R = (L->Points[Aim].BarracksFeet() + FVector(0.f, 0.f, 2000.f) - Me->GetEye()).Rotation();
				Me->SetView(R.Yaw, R.Pitch);
				P4 = 2; T = 0.f;
			}
			else if (P4 == 2 && T > 0.5f)
			{
				const uint8 K = EyeSquad::Ping(Me);
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: richiamo %d (3 prendere) sul punto %c"), Who, K, L->Points[Aim].Letter);
				P4 = 3; T = 0.f;
			}
			else if (P4 == 3 && T > 1.5f)
			{
				const int32 O = EyeSquad::OrderPoint(Me, bDef);
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: ordine %d (deve essere %d), consigliato %d"), Who, O, Aim, Suggest(Me, bDef));
				Snap(TEXT("8ordine"));
				P4 = 4; T = 0.f;
			}
			else if (P4 == 4 && T > (bAlone ? 4.f : 27.f))
			{
				if (Team.Num() > 1) { const FVector To = Team[1]->GetActorLocation() - Me->GetActorLocation(); Me->SetView(To.Rotation().Yaw, -4.f); }
				Snap(TEXT("9compagno"));
				P4 = 5; T = 0.f;
			}
			else if (P4 == 5 && T > 2.f)
			{
				Before = Honor();
				Me->bGodMode = true;
				Me->Teleport(L->Points[Aim].BarracksFeet() + FVector(0.f, 0.f, 120.f));
				if (AEyeWar* War = AEyeWar::Get(Ctx)) { War->IssueOrder(EyeGeneral::Follow); }
				P4 = 6; T = 0.f;
			}
			else if (P4 == 6 && (PointOwner(Ctx, Aim) == F || T > 45.f) && T > 6.f)
			{
				int32 Sq = 0, Men = 0;
				if (const AEyeHorde* H = AEyeHorde::Get(Ctx)) { H->LedBy(Me, Sq, Men); }
				UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: punto preso %d, onore +%d (50 punto, 25 ordine), ordine adesso %d, soldati con me %d"), Who, PointOwner(Ctx, Aim) == F, Honor() - Before, EyeSquad::OrderPoint(Me, bDef), Men);
				Snap(TEXT("10preso"));
				P4 = 7; T = 0.f;
			}
			else if (P4 == 7 && T > 6.f) { FGenericPlatformMisc::RequestExit(false); }
			return;
		}
		if (P4 == 1)
		{
			const int32 O = EyeSquad::OrderPoint(Me, bDef);
			if (O < 0) { return; }
			TArray<EyeSquad::FPing> Pn;
			EyeSquad::Pings(Me, Pn);
			UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: vedo l'ordine: punto %c, da %s, richiami %d, consigliato %d"), Who, L->Points[O].Letter, *Pn[0].Who, Pn.Num(), Suggest(Me, bDef));
			P4 = 2; T = 0.f;
		}
		else if (P4 == 2 && T > 2.f) { Snap(TEXT("8ordine")); P4 = 3; T = 0.f; }
		else if (P4 == 3 && T > 2.f)
		{
			Me->TakeDamage(100000.f, FDamageEvent(), nullptr, nullptr);
			Me->TakeDamage(100000.f, FDamageEvent(), nullptr, Me);
			P4 = 4; T = 0.f;
		}
		else if (P4 == 4 && T > 2.f)
		{
			TArray<int32> C;
			SpawnChoices(Me, C);
			for (int32 k = 0; k < C.Num() && SpawnPick(Me) > EyeSquad::MateBase; ++k) { MovePick(Me, 1); }
			UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: morto %d, posti %d, scelto %s"), Who, Me->IsDead(), C.Num(), *SpawnName(Ctx, SpawnPick(Me)));
			Snap(TEXT("9morto"));
			P4 = 5; T = 0.f;
		}
		else if (P4 == 5 && !Me->IsDead())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: rinato dopo %.0f s a %.1f m dal capo, sotto i piedi %.0f cm"), Who, T, FVector::Dist(Me->GetActorLocation(), Team[0]->GetActorLocation()) / 100.f, Me->GetActorLocation().Z - W->GroundNear(Me->GetActorLocation(), 100.f));
			const FVector To = Team[0]->GetActorLocation() - Me->GetActorLocation();
			Me->SetView(To.Rotation().Yaw, -4.f);
			P4 = 6; T = 0.f;
		}
		else if (P4 == 6 && T > 3.f)
		{
			Snap(TEXT("10rinato"));
			const int32 Was = EyeSquad::Of(Me);
			P4 = 7; T = 0.f;
			UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: ancora nella squadra %s"), Who, EyeSquad::Name(Was));
		}
		else if (P4 == 7 && T > 3.f) { EyeSquad::Change(Me, 1); UE_LOG(LogTemp, Display, TEXT("EyeSquadTest %s: cambio, ora %s"), Who, EyeSquad::Name(EyeSquad::Of(Me))); P4 = 8; T = 0.f; }
		else if (P4 == 8 && T > 2.f) { FGenericPlatformMisc::RequestExit(false); }
		return;
	}
	switch (Step)
	{
	case 0:   // sono arrivato al campo?
		if (T < 6.f || !W->IsAreaReady(Me->GetActorLocation(), 2)) { if (T > 60.f) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: campo mai pronto"), Who); Next(); } return; }
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: fazione %d, dal mio campo %.0f m, nel mio campo %d, danni al campo %.0f (deve essere 0), sotto i piedi %.0f cm"), Who, F, FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) / 100.f, InOwnCamp(Me),
			Me->TakeDamage(10.f, FDamageEvent(), nullptr, W), Me->GetActorLocation().Z - W->GroundNear(Me->GetActorLocation(), 100.f));
		Snap(TEXT("1campo"));
		Next();
		break;
	case 1:   // un punto collegato e uno no
	{
		if (T < 2.f) { return; }
		Aim = -1;
		int32 Far = -1;
		for (int32 i = 1; i < G->Num; ++i)
		{
			const int32 p = G->First + i;
			if (CanTake(Ctx, p, F) && PointOwner(Ctx, p) == Neutral && Aim < 0) { Aim = p; }
			if (PointOwner(Ctx, p) != F && !Linked(Ctx, p, F)) { Far = p; }
		}
		bool bDef = false;
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: collegato %d, non collegato %d (prendibile %d: deve essere 0), consigliato %d"), Who, Aim, Far, Far >= 0 ? CanTake(Ctx, Far, F) : -1, Suggest(Me, bDef));
		if (Aim < 0) { Step = 4; T = 0.f; return; }
		Me->Teleport(L->Points[Aim].BarracksDoor() + FVector(0.f, 0.f, 4.f));
		Me->SetView((L->Points[Aim].BarracksFeet() - L->Points[Aim].BarracksDoor()).Rotation().Yaw, 5.f);
		Next();
		break;
	}
	case 2:
		if (T > 5.f) { Snap(TEXT("2punto")); Me->bGodMode = true; Me->Teleport(L->Points[Aim].BarracksFeet() + FVector(0.f, 0.f, 120.f)); Next(); }
		break;
	case 3:   // si sta dentro finche' e' nostro
		if (PointOwner(Ctx, Aim) == F || T > 45.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: punto preso %d in %.0f s, onore %d, posti dove rinascere: "), Who, PointOwner(Ctx, Aim) == F, T, Honor());
			TArray<int32> C;
			SpawnChoices(Me, C);
			for (int32 p : C) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s:   %s"), Who, *SpawnName(Ctx, p)); }
			Snap(TEXT("3preso"));
			Me->bGodMode = false;
			Next();
		}
		break;
	case 4:   // si muore e si sceglie dove rinascere
		if (T < 3.f) { return; }
		Me->TakeDamage(100000.f, FDamageEvent(), nullptr, nullptr);
		Before = SpawnPick(Me);
		MovePick(Me, 1);
		UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: morto %d, proposto %s, scelto %s"), Who, Me->IsDead(), *SpawnName(Ctx, Before), *SpawnName(Ctx, SpawnPick(Me)));
		Before = SpawnPick(Me);
		Next();
		break;
	case 5:
		if (T > 2.5f && Shot < 4) { Shot = 4; Snap(TEXT("4morto")); }
		if (!Me->IsDead() || T > 20.f)
		{
			const FVector To = Before < 0 ? G->Camp[F] : L->Points[Before].BarracksDoor();
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: rinato %d dopo %.0f s a %.0f m da dove ho scelto"), Who, !Me->IsDead(), T, FVector::Dist2D(Me->GetActorLocation(), To) / 100.f);
			Me->bGodMode = true;
			Next();
		}
		break;
	case 6:   // l'allerta, poi il fronte nuovo
		if (S->Stage == Alert) { UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: allerta vista"), Who); T = 0.f; ++Step; }
		else if (T > 90.f) { Step = 10; T = 0.f; }
		break;
	case 7:
		if (T > 3.f) { Snap(TEXT("5allerta")); Before = S->Round; Next(); }
		break;
	case 8:
		if (S->Round != Before && T > 5.f) { T = 0.f; ++Step; }
		else if (T > 100.f) { Step = 10; T = 0.f; }
		break;
	case 9:
		if (T > 12.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeConquistaTest %s: nuovo fronte %s su %s, dal mio campo %.0f m, vittorie %d %d %d, onore %d"), Who, *L->Cities[S->City].Name, *Planet(L->Cities[S->City].Planet).Name, FVector::Dist2D(Me->GetActorLocation(), G->Camp[F]) / 100.f, S->Win0, S->Win1, S->Win2, Honor());
			Snap(TEXT("6nuovo"));
			Next();
		}
		break;
	default:
		if (T > (bGuest ? 1.f : 5.f)) { FGenericPlatformMisc::RequestExit(false); }
		break;
	}
}
