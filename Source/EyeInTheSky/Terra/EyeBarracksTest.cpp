// EYE IN THE SKY - (Claude di Manu) LE PROVE DELLE CASERME.
//  -EyeBaseShow [-EyeBaseDove=1 forti, 2 palazzo] [-EyeBaseStile=0..3 uno solo]: foto dei quattro stili, fuori e dentro (con -EyeHordeOff).
//  -EyeCasermaTest: la vita di una caserma: scudo, crollo a pezzi, rettangolo, conquista entrando a piedi, cantiere degli operai.
//  -EyeCantiereTest: solo la seconda parte, conquistata e rasa, si chiamano gli operai.
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "UnrealClient.h"

using namespace EyeConquest;

void AEyeWar::BaseShow(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static int32 Style = 0, View = -1, City = -1, Kind = -1;
	static TArray<int32> Pts;
	const FLayout* L = EyeConquest::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || Style > 3) { return; }
	T += Dt;
	Me->bGodMode = true;
	static int32 Last = 3;
	if (Kind < 0) { Kind = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeBaseDove="), Kind); if (FParse::Value(FCommandLine::Get(), TEXT("EyeBaseStile="), Style)) { Last = Style; } }
	if (City < 0)
	{
		if (T < 14.f) { return; }
		// i forti e i quartieri stanno in casa; il palazzo grande e' uno solo per citta': si cambia stile sul posto
		City = HomeCity(Me->GetFaction());
		const FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			const EPointKind K = L->Points[p].Kind;
			if (K == (Kind == 1 ? EPointKind::Fort : (Kind == 2 ? EPointKind::Government : EPointKind::District))) { Pts.Add(p); }
		}
		if (Pts.Num() == 0) { UE_LOG(LogTemp, Display, TEXT("EyeBaseShow: nessun punto")); FGenericPlatformMisc::RequestExit(false); return; }
		T = 100.f;
	}
	const int32 p = Pts[Style % Pts.Num()];
	const EyeBase::FSite& Si = EyeBase::Sites(W->GetGen())[p];
	const EyeBase::FPlan& P = EyeBase::Plan(Style, Si.Size);
	struct FView { const TCHAR* Name; FVector3f At, Look; };
	const float H = P.Half, Hx = (P.HallX0 + P.HallX1) * 0.5f;
	const FView Views[] = {
		{ TEXT("1_davanti"), FVector3f(H + 34.f, 6.f, 4.f), FVector3f(0.f, 0.f, 14.f) },
		{ TEXT("2_angolo"), FVector3f(H + 26.f, H + 24.f, 34.f), FVector3f(0.f, 0.f, 9.f) },
		{ TEXT("3_porta"), FVector3f(H + 9.f, 0.f, 3.f), FVector3f(0.f, 0.f, 5.f) },
		{ TEXT("4_sala"), FVector3f(P.HallX1 - 1.5f, 0.f, 3.3f), FVector3f(P.HallX0, 0.f, 4.f) },
		{ TEXT("5_sala_indietro"), FVector3f(P.HallX0 + 2.f, P.HallHalf - 2.f, 3.3f), FVector3f(P.HallX1, 0.f, 4.f) },
		{ TEXT("6_lato"), FVector3f(Hx, P.HallHalf + 4.f, 3.3f), FVector3f(P.HallX1, H, 3.f) },
		{ TEXT("7_piano2"), FVector3f(Hx, H - 3.5f, 11.f), FVector3f(P.HallX1, -H, 10.f) },
		{ TEXT("8_piano2b"), FVector3f(-H + 4.5f, -H + 4.5f, 11.f), FVector3f(H, H * 0.5f, 10.f) },
		// le quattro stanze a terra, dalla porta della sala
		{ TEXT("9_davanti_sx"), FVector3f(1.5f, -P.HallHalf - 2.2f, 4.2f), FVector3f(H - 1.f, -H + 2.f, 1.5f) },
		{ TEXT("a_davanti_dx"), FVector3f(1.5f, P.HallHalf + 2.2f, 4.2f), FVector3f(H - 1.f, H - 2.f, 1.5f) },
		{ TEXT("b_dietro_sx"), FVector3f(-3.f, -P.HallHalf - 2.2f, 4.2f), FVector3f(-H + 1.f, -H + 2.f, 1.5f) },
		{ TEXT("c_dietro_dx"), FVector3f(-3.f, P.HallHalf + 2.2f, 4.2f), FVector3f(-H + 1.f, H - 2.f, 1.5f) },
		{ TEXT("d_sala_alta"), FVector3f(P.HallX0 - 4.f, 0.f, 11.f), FVector3f(P.HallX1, 0.f, 7.f) },
	};
	auto Put = [&](int32 v)
	{
		const FVector At = Si.ToWorldPos(Views[v].At), To = Si.ToWorldPos(Views[v].Look);
		Me->Teleport(At);
		const FRotator R = (To - At).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
	};
	static bool bFirst = true;
	if (View < 0)
	{
		if (T >= 100.f)
		{
			W->SetBase(p, Style, false);
			Put(0);
			T = 0.f;
		}
		if (T > (bFirst ? 12.f : 6.f)) { bFirst = false; View = 0; T = 0.f; Put(0); }
		return;
	}
	Put(View);
	// -EyeBaseRompi: si spara ai mobili mentre si guarda, per vedere i cubetti che se ne vanno
	static const bool bShoot = FParse::Param(FCommandLine::Get(), TEXT("EyeBaseRompi"));
	if (bShoot && T < 1.5f)
	{
		static int32 Hits = 0, Shots = 0;
		const FVector Eye = Si.ToWorldPos(Views[View].At);
		const FRotator Aim = (Si.ToWorldPos(Views[View].Look) - Eye).Rotation() + FRotator(FMath::FRandRange(-16.f, 12.f), FMath::FRandRange(-34.f, 34.f), 0.f);
		float Best = 4000.f;
		const int32 F = RayFurnish(Eye, Aim.Vector(), Best);
		++Shots;
		if (F >= 0) { ++Hits; HitFurnish(F, 60.f, Eye + Aim.Vector() * Best); }
		if (Shots % 200 == 0)
		{
			int32 Open = 0, Off = 0;
			for (const FFurnish& X : Furnish) { Open += X.Body.IsValid() ? 1 : 0; Off += X.bOn ? 0 : 1; }
			UE_LOG(LogTemp, Display, TEXT("EyeBaseRompi: %d colpi, %d presi; mobili aperti a cubetti %d, distrutti %d su %d"), Shots, Hits, Open, Off, Furnish.Num());
		}
	}
	if (T > 2.2f)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Base%d_%d_%s"), Kind, Style, Views[View].Name), true, false);
		T = 0.8f;
		if (++View >= UE_ARRAY_COUNT(Views))
		{
			View = -1;
			++Style;
			T = 100.f;
			if (Style > Last) { Style = 4; FGenericPlatformMisc::RequestExit(false); }
		}
		else { T = 0.f; }
		return;
	}
}

void AEyeWar::BaseTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, ST = 0.f, Boom = 0.f;
	static int32 Step = 0, Pt0 = -1, LastHP = 101, Booms = 0;
	static TWeakObjectPtr<AEyeGiant> Big;
	const FLayout* L = EyeConquest::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!L || !W || !NS || !PC || Step >= 99) { return; }
	FEyeNetConquest& S = NS->Conquest;
	T += Dt; ST += Dt;
	Me->bGodMode = true;
	const int32 F = Me->GetFaction();
	auto Next = [&](int32 N) { Step = N; ST = 0.f; };
	auto Shot = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Caserma_%s"), N), true, false); };
	auto Key = [&](const FKey& K, bool bDown) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); };
	auto Say = [&](bool bOk, const FString& M) { UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), *M); };
	auto Past = [&](float X) { return ST > X && ST - Dt <= X; };
	if (EyeNet::IsClient(this))
	{
		// (in due, chi entra) sta sopra la stessa caserma e misura: deve vedere gli stessi muri di chi ospita
		static float Tell = 0.f;
		static int32 Seen = -1;
		if (T < 14.f || S.Owners.Num() == 0 || T < Tell) { return; }
		Tell = T + 6.f;
		if (Pt0 < 0) { for (const FEyeNetFront& Fr : S.Fronts) { if (Fr.Builder >= 0 || S.Barracks[Fr.Point] == 0) { Pt0 = Fr.Point; } } }
		for (int32 p = 0; p < S.Barracks.Num() && Pt0 < 0; ++p) { if (S.Barracks[p] == 0) { Pt0 = p; } }
		if (Pt0 < 0) { UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: (chi entra) nessuna caserma rasa ancora")); return; }
		const EyeBase::FSite& Si = EyeBase::Sites(W->GetGen())[Pt0];
		Me->Teleport(L->Points[Pt0].BarracksFeet() + FVector(3200.f, 1100.f, 2600.f));
		const FRotator R = (L->Points[Pt0].BarracksFeet() - Me->GetEye()).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
		const EyeBase::FState St = EyeBase::StateOf(Si, Pt0);
		const FEyeNetFront* Fr = EyeConquest::Front(this, Pt0);
		UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: (chi entra) %s dei %s, muri %d%%, cantiere %d%%, blocchi che vedo %.0f%%, rasa %d, stile %d"), *L->Points[Pt0].Name, SideName(S.Owners[Pt0]), S.Barracks[Pt0], Fr ? Fr->Build : -1,
			W->MeasureBase(Pt0, S.Owners[Pt0]) * 100.f, St.bRazed ? 1 : 0, (int32)St.Style);
		if (S.Barracks[Pt0] / 100 != Seen) { Seen = S.Barracks[Pt0] / 100; Shot(Seen ? TEXT("due_rifatta") : TEXT("due_rasa")); }
		return;
	}
	if (Step == 0)
	{
		if (T < 14.f || S.Owners.Num() == 0) { return; }
		// la prima citta' nemica accanto: un quartiere
		int32 City = -1;
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (IsFrontier(this, c, F) && L->Cities[c].Planet == HomePlanet(F)) { City = c; } }
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (!IsFriendly(this, c, F)) { City = c; } }
		if (City < 0) { Say(false, TEXT("nessuna citta' nemica")); Step = 99; return; }
		for (int32 p = L->Cities[City].FirstPoint; p < L->Cities[City].FirstPoint + L->Cities[City].NumPoints; ++p) { if (L->Points[p].Kind == EPointKind::District && Pt0 < 0) { Pt0 = p; } }
		if (Pt0 < 0) { Pt0 = L->Cities[City].FirstPoint + 1; }
		UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: %s, %s dei %s"), *L->Cities[City].Name, *L->Points[Pt0].Name, SideName(S.Owners[Pt0]));
		Me->Teleport(L->Points[Pt0].BarracksDoor() + FVector(0.f, 0.f, 200.f));
		if (FParse::Param(FCommandLine::Get(), TEXT("EyeCantiereTest")))
		{
			Next(10);
			return;
		}
		Next(1);
		return;
	}
	const FPoint& Pt = L->Points[Pt0];
	const EyeBase::FSite& Si = EyeBase::Sites(W->GetGen())[Pt0];
	const FVector Feet = Pt.BarracksFeet(), Out = (Pt.BarracksDoor() - Feet).GetSafeNormal2D();
	const FVector Far = Feet + Out * (Pt.Half + 1500.f) + FVector(-Out.Y, Out.X, 0.f) * 1100.f + FVector(0.f, 0.f, 2600.f);
	auto Look = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	auto Watch = [&](const FVector& To) { Me->Teleport(Far); Look(To); };   // dall'alto: niente palazzi davanti
	switch (Step)
	{
	case 10:
		// (-EyeCantiereTest) caricato il mondo: la caserma cade e passa a noi
		Watch(Feet);
		if (ST > 12.f)
		{
			RazeBarracks(S, Pt0, F);
			CapturePoint(S, Pt0, F);
			S.Garrison[Pt.City * Sides + F] = 150;
			// come in una battaglia vera: per prenderla chi la difendeva e' caduto, e i nostri sono li' attorno
			if (AEyeHorde* H = AEyeHorde::Get(this))
			{
				const int32 N = H->ClearFoes(Feet, Pt.Half + 5000.f, F);
				H->DropIn(Pt.City, F, 24, 0, Pt.BarracksDoor() + Out * 800.f, nullptr);
				UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: presa, caduti %d difensori"), N);
			}
			LastHP = 0;
			Next(5);
		}
		break;
	case 1:
		// lo scudo: si vede, ferma i colpi, ma a piedi si passa
		if (ST > 8.f && ST < 14.f) { Watch(Feet + FVector(0.f, 0.f, 500.f)); }
		if (Past(13.f)) { Shot(TEXT("1_scudo")); }
		if (Past(14.f)) { Me->Teleport(Feet + Out * (EyeBase::ShieldOf(Si.Size).X + 500.f) + FVector(0.f, 0.f, 100.f)); }
		if (ST > 14.5f && ST < 18.f) { Look(Feet + FVector(0.f, 0.f, 100.f)); if (Past(14.6f)) { Key(EKeys::W, true); } }
		if (Past(18.f))
		{
			Key(EKeys::W, false);
			const FVector D = Me->GetActorLocation() - Feet;
			Say(IsShielded(this, Pt0) && FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) < Pt.Half + 150.f, FString::Printf(TEXT("con lo scudo acceso si entra a piedi: arrivato a %.0f cm dal centro (bordo %.0f)"), FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)), Pt.Half));
			const uint8 Was = S.Barracks[Pt0];
			W->Detonate(Feet + Out * (Pt.Half - 130.f) + FVector(0.f, 0.f, 500.f), 400.f, 500.f, Me);
			SyncBases(S);
			Say(S.Barracks[Pt0] == Was, FString::Printf(TEXT("con lo scudo acceso i muri non si rompono: %d%%"), S.Barracks[Pt0]));
			Shot(TEXT("1_dentro"));
			// i colpi: da fuori no, da dentro si'
			FVector Sk;
			const FVector In = Feet + FVector(0.f, 0.f, 500.f), Ex = Feet + Out * (Pt.Half + 3000.f) + FVector(0.f, 0.f, 500.f);
			Say(ShieldHit(this, Ex, In, Sk) && !ShieldHit(this, In, Ex, Sk), TEXT("i colpi da fuori si fermano, da dentro escono"));
			{
				const int32 Boss = EyeConquest::PointOwner(this, Pt0);
				Say(!ShieldHit(this, Ex, In, Sk, Boss) && ShieldHit(this, Ex, In, Sk, (Boss + 1) % 3), TEXT("chi e' della casa spara attraverso la sua cupola, gli altri no"));
			}
			// i mezzi no; il generatore sta nella sala: rotto quello, giu' lo scudo
			{ const FVector Rim = Feet + Out * (EyeBase::ShieldOf(Si.Size).X + 900.f); FVector Go = Feet + Out * EyeBase::ShieldOf(Si.Size).X * 0.8f, Foot = Go; Say(EyeCityShield::Wall(this, Rim, Go, 400.f, F, true) && !EyeCityShield::Wall(this, Rim, Foot, 60.f, F, true), TEXT("i mezzi restano fuori, a piedi si passa")); }
			{
				const FVector He = HeartFeet(Pt0);
				FVector Hp;
				int32 What = -1;
				RayBarracks(He + Out * 260.f + FVector(0.f, 0.f, 200.f), -Out, 600.f, Hp, What, F);
				Say(Pt.Contains(He) && What == (Pt0 | HeartBit), FString::Printf(TEXT("il generatore e' dentro e si colpisce (%d)"), What));
				Me->Teleport(He + Out * 520.f + FVector(0.f, 0.f, 120.f));
				Look(He + FVector(0.f, 0.f, 170.f));
			}
			Next(11);
		}
		break;
	case 11:
		Look(HeartFeet(Pt0) + FVector(0.f, 0.f, 170.f));
		if (Past(1.5f)) { Shot(TEXT("1b_generatore")); }
		if (Past(2.f)) { int32 n = 0; while (HeartHP(this, Pt0) > 0 && n < 400) { HitBarracks(this, Pt0 | HeartBit, 100.f, HeartFeet(Pt0) + Out * 60.f + FVector(0.f, 0.f, 200.f), F); ++n; } Say(!IsShielded(this, Pt0), FString::Printf(TEXT("rotto il generatore (%d colpi da 100) cade lo scudo"), n)); }
		if (Past(3.f)) { Shot(TEXT("1c_rotto")); }
		if (Past(4.f))
		{
			S.Hearts[Pt0] = S.Generators[Pt0] = 100;   // di nuovo intera, per il colosso
			// un colosso NOSTRO a trenta metri dal muro
			{ FVector P = Feet + Out * (Pt.Half + 2000.f); P.Z = W->GroundZ(P); Big = AEyeGiant::SpawnAt(GetWorld(), P, 0.f, F); }
			Next(2);
		}
		break;
	case 2:
	{
		// si rompe a pezzi: esplosioni a caso sui muri che ci sono
		Watch(Feet + FVector(0.f, 0.f, 500.f));
		if (AEyeGiant* Gi = Big.Get()) { FVector P = Feet + Out * (Pt.Half + 3000.f); P.Z = Gi->GetActorLocation().Z; Gi->SetActorLocation(P); }   // (nascendo si sposta lontano dai palazzi)
		if (Past(2.5f)) { Say(!IsShielded(this, Pt0), TEXT("arrivato un colosso lo scudo cade")); Shot(TEXT("2_scudo_giu")); if (AEyeGiant* Gi = Big.Get()) { Gi->Destroy(); } }
		if (ST < 3.f) { return; }
		Boom -= Dt;
		if (Boom <= 0.f && S.Barracks[Pt0] > 0)
		{
			Boom = 0.12f;
			const EyeBase::FPlan& P = EyeBase::Plan(EyeBase::StateOf(Si, Pt0).Style, Si.Size);
			for (int32 k = 0; k < 30; ++k)
			{
				const FIntVector V = Si.ToWorld(P.Cell(P.Solid[FMath::RandRange(0, P.Solid.Num() - 1)]));
				if (!W->IsSolid(V)) { continue; }
				W->Detonate(AEyeVoxelWorld::VoxelCenter(V), 260.f, 200.f, Me);
				++Booms;
				break;
			}
		}
		if (S.Barracks[Pt0] / 20 != LastHP / 20) { LastHP = S.Barracks[Pt0]; UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: dopo %d esplosioni ne resta il %d%%"), Booms, LastHP); if (LastHP < 70 && LastHP > 0) { Shot(TEXT("3_mezza_rotta")); } }
		if (S.Barracks[Pt0] == 0 || ST > 90.f)
		{
			Say(S.Barracks[Pt0] == 0, FString::Printf(TEXT("rasa al suolo dopo %d esplosioni"), Booms));
			Next(3);
		}
		break;
	}
	case 3:
		if (ST < 9.9f) { Watch(Feet); }
		if (Past(1.f)) { Shot(TEXT("4_crollo")); }
		if (Past(9.f)) { Shot(TEXT("5_rettangolo")); }
		if (Past(10.f))
		{
			int32 Left = 0;
			const EyeBase::FPlan& P = EyeBase::Plan(0, Si.Size);
			for (int32 I : P.Solid) { const FIntVector C = P.Cell(I); if (C.Z > 0) { const uint8 V = W->GetVoxel(Si.ToWorld(C)); Left += V != 0 && V != 255 ? 1 : 0; } }
			Say(Left < 40, FString::Printf(TEXT("sul rettangolo restano %d blocchi"), Left));
			// si entra A PIEDI
			FVector Go = Pt.BarracksDoor() + Out * 300.f;
			for (int32 k = 0; k < 4; ++k)   // dal lato dove le bombe non hanno sfondato la strada
			{
				FVector C = Feet + Out.RotateAngleAxis(k * 90.f, FVector::UpVector) * (Pt.Half + 560.f);
				C.Z = Feet.Z;
				const float Gz = W->GroundNear(C, 150.f);
				UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: lato %d, terra %.0f cm rispetto alla caserma"), k, Gz - Feet.Z);
				if (FMath::Abs(Gz - Feet.Z) < 160.f) { Go = C; break; }
			}
			Me->Teleport(Go + FVector(0.f, 0.f, 120.f));
			Next(4);
		}
		break;
	case 4:
		if (ST > 0.6f && !Pt.Contains(Me->GetActorLocation()) && ST < 12.f) { Look(Feet + FVector(0.f, 0.f, 100.f)); }
		if (Past(0.8f)) { Key(EKeys::W, true); }
		if (ST > 1.5f && ST < 4.f && !Pt.Contains(Me->GetActorLocation())) { Key(EKeys::SpaceBar, FMath::Fmod(ST, 0.8f) < 0.3f); }   // il bordo del cratere si salta
		if (Past(4.f)) { Key(EKeys::W, false); Key(EKeys::SpaceBar, false); Say(Pt.Contains(Me->GetActorLocation()), FString::Printf(TEXT("entrato a piedi nel rettangolo (a %.0f m dal centro, %.0f cm sotto)"), FVector::Dist2D(Me->GetActorLocation(), Feet) / 100.f, Feet.Z - Me->GetActorLocation().Z)); if (!Pt.Contains(Me->GetActorLocation())) { FVector In = Feet; In.Z = W->GroundZ(Feet) + 120.f; Me->Teleport(In); } }
		if (Past(10.f)) { Shot(TEXT("6_conquisto")); }
		// i difensori vivi dentro il rettangolo fermano la conquista (e' la regola): vanno tolti di mezzo
		{ static float Next2 = 0.f; if (ST > 4.f && S.Owners[Pt0] != F && T > Next2) { Next2 = T + 1.5f; AEyeHorde::Blast(this, Feet + FVector(0.f, 0.f, 150.f), Pt.Half * 1.5f, 400.f, Me); if (AEyeHorde* H = AEyeHorde::Get(this)) { H->ClearFoes(Feet, Pt.Half + 400.f, F); } } }   // e chi e' gia' un soldato vero, vicino al giocatore
		if (S.Owners[Pt0] == F || ST > 60.f)
		{
			Say(S.Owners[Pt0] == F && S.Barracks[Pt0] == 0, FString::Printf(TEXT("conquistata in %.0f s, e resta rasa (%d)"), ST, S.Barracks[Pt0]));
			Next(5);
		}
		break;
	case 5:
		if (Past(1.f)) { Me->OpenMenu(EEyeMenu::Workers); }
		if (Past(3.f)) { Shot(TEXT("7_menu_operai")); }
		if (Past(4.f))
		{
			Me->CloseMenu();
			Say(JobAt(Pt0, F) == JobRuin && IssueOrder(EyeGeneral::Workers, Pt0), TEXT("operai chiamati"));
		}
		if (ST > 4.5f) { Watch(Feet + FVector(0.f, 0.f, 400.f)); }
		if (const FEyeNetFront* Fr = EyeConquest::Front(this, Pt0); Fr && Fr->Build >= 45 && LastHP != 777) { LastHP = 777; Shot(TEXT("8_cantiere")); UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: il cantiere e' al %d%% dopo %.0f s"), Fr->Build, ST); }
		{
			static float Tell = 0.f;
			if (AEyeHorde* H = AEyeHorde::Get(this); H && ST > Tell)
			{
				Tell = ST + 8.f;
				int32 Fi[4], Wo[4], In[4];
				H->FightersAndWorkersAt(Feet, Pt.Half + 1300.f, Fi, Wo);
				H->CountInRect(Feet, Pt.Half + 300.f, In);
				const FEyeNetFront* Fr = EyeConquest::Front(this, Pt0);
				UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: %.0f s, di %s, operai al cantiere %d, soldati attorno %d/%d/%d/%d, dentro %d/%d/%d/%d, fatto %d%%"), ST, SideName(S.Owners[Pt0]), Wo[F], Fi[0], Fi[1], Fi[2], Fi[3], In[0], In[1], In[2], In[3], Fr ? Fr->Build : -1);
			}
		}
		if (S.Barracks[Pt0] >= 100 || ST > 110.f)
		{
			Say(S.Barracks[Pt0] >= 100 && S.Generators[Pt0] == 100, FString::Printf(TEXT("ricostruita in %.0f s: muri %d%%, scudo %d"), ST, S.Barracks[Pt0], S.Generators[Pt0]));
			Next(6);
		}
		break;
	case 6:
		Watch(Feet + FVector(0.f, 0.f, 500.f));
		if (Past(4.f)) { Shot(TEXT("9_rifatta")); }
		if (ST > 6.f)
		{
			const float M = W->MeasureBase(Pt0, EyeBase::StateOf(Si, Pt0).Style);
			Say(M > 0.97f && EyeBase::StateOf(Si, Pt0).Style == F, FString::Printf(TEXT("i blocchi ci sono tutti (%.0f%%), stile %d"), M * 100.f, (int32)EyeBase::StateOf(Si, Pt0).Style));
			UE_LOG(LogTemp, Display, TEXT("EyeCasermaTest: FINE"));
			Step = 99;
			FGenericPlatformMisc::RequestExit(false);
		}
		break;
	default: break;
	}
}

// ----------------------------------------------------------------------
// -EyeSoldatiTest [-EyeSoldatiGuarda]: la battaglia dei soldati da sola, vista dall'alto. Quanti sono, cosa fanno, se prendono le caserme.
// ----------------------------------------------------------------------
void AEyeWar::SoldiersTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f, LogT = 0.f, ShotT = 0.f;
	static int32 City = -1, Most = 0, Taken = 0, Shots = 0, Foe = 0;
	static TArray<uint8> Was;
	const FLayout* L = EyeConquest::Get(this);
	AEyeNetState* NS = AEyeNetState::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !NS || !H || T < 0.f) { return; }
	FEyeNetConquest& S = NS->Conquest;
	T += Dt;
	Me->bGodMode = true;
	const int32 F = Me->GetFaction();
	if (City < 0)
	{
		if (T < 14.f || S.Owners.Num() == 0) { return; }
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (IsFrontier(this, c, F) && L->Cities[c].Planet == HomePlanet(F)) { City = c; } }
		for (int32 c = 0; c < L->Cities.Num() && City < 0; ++c) { if (!IsFriendly(this, c, F)) { City = c; } }
		if (City < 0) { UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: SBAGLIATO nessuna citta' nemica")); T = -1.f; return; }
		Foe = CityGovernor(this, City);
		S.Garrison[City * Sides + F] = 600;
		S.Garrison[City * Sides + Foe] = 400;
		Was = S.Owners;
		T = 100.f;
		UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: %s, %d punti, tenuta dai %s"), *L->Cities[City].Name, L->Cities[City].NumPoints, SideName(Foe));
	}
	// si guarda dall'alto la caserma che stanno attaccando
	const FCityInfo& CI = L->Cities[City];
	int32 Look = CI.FirstPoint + 1;
	FVector From = FVector::ZeroVector;
	if (!H->AttackOn(City, F, Look, From)) { H->AttackOn(City, Foe, Look, From); }
	const FPoint& Pt = L->Points[Look];
	const FVector Feet = Pt.BarracksFeet(), Out = (Pt.BarracksDoor() - Feet).GetSafeNormal2D();
	// tre posti di guardia, uno ogni 11 secondi: dietro chi attacca, davanti al portone, di lato
	const int32 Cam = Shots % 3;
	const FVector Side(-Out.Y, Out.X, 0.f), Come = (From.IsNearlyZero() ? Out : (From - Feet).GetSafeNormal2D());
	const FVector Eye = Feet + (Cam == 0 ? Come * (Pt.Half + 3600.f) : (Cam == 1 ? Out * (Pt.Half + 2300.f) + Side * 500.f : Side * (Pt.Half + 1900.f) + Out * 1500.f)) + FVector(0.f, 0.f, Cam == 0 ? 1500.f : 900.f);
	Me->Teleport(Eye);
	const FRotator R = (Feet + (Cam == 1 ? Out * (Pt.Half + 300.f) : Come * (Pt.Half * 0.7f)) - Me->GetEye()).Rotation();
	Me->SetView(R.Yaw, R.Pitch);
	Most = FMath::Max(Most, H->NumAlive());
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		if (S.Owners[p] == Was[p]) { continue; }
		++Taken;
		UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: dopo %.0f s i %s hanno preso %s ai %s"), T - 100.f, SideName(S.Owners[p]), *L->Points[p].Name, SideName(Was[p]));
		Was[p] = S.Owners[p];
	}
	LogT -= Dt;
	if (LogT <= 0.f)
	{
		LogT = 6.f;
		int32 N[4];
		H->AliveIn(City, N);
		UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: %.0f s, in campo %d (qui %d/%d/%d/%d) %s"), T - 100.f, H->NumAlive(), N[0], N[1], N[2], N[3], *H->DebugPlan());
		UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: %s"), *H->DebugDuties());
	}
	ShotT += Dt;
	if (ShotT > 11.f && Shots < 14) { ShotT = 0.f; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Soldati_%02d"), Shots++), true, false); }
	static float Len = 0.f;
	if (Len <= 0.f) { Len = 170.f; FParse::Value(FCommandLine::Get(), TEXT("EyeSoldatiSec="), Len); }
	if (T > 100.f + Len)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeSoldatiTest: %s al massimo %d soldati in campo; caserme prese %d; %s"), Most <= 310 && Taken > 0 ? TEXT("OK") : TEXT("SBAGLIATO"), Most, Taken, *H->DebugStats());
		T = -1.f;
		FGenericPlatformMisc::RequestExit(false);
	}
}
