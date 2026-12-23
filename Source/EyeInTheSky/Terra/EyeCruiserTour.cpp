// EYE IN THE SKY - (Claude di Manu) LA PROVA CHE CONTA PER GLI INCROCIATORI: un giocatore vero, coi comandi veri.
// -EyeGiroTest [-EyeCap=0..2] [-EyeCasa] [-EyeCorto: solo atterra e riparte]: la navetta (o la nave-casa) atterra sulla pista, si scendono gli scaloni A PIEDI, si
// gira ogni piano, si esce dai portoni fin sul dorso dello scafo, si torna alla nave e si riparte. Ogni tappa scrive OK o
// BLOCCATO col punto esatto. Alla fine la capsula: a terra, vivo. Niente teletrasporti fra una tappa e l'altra.
// -EyeCorazzataTest [-EyeCommandTest]: il timone (con -EyeCommandTest), il reattore che salta, il ponte che cade con lo scafo.
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Space/EyeDeckPlan.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeWingShip.h"
#include "UnrealClient.h"

namespace
{
	struct FTourStop { float X, Y; int32 L; const TCHAR* Name; const TCHAR* Photo; float LookX, LookY; };
	const int32 W2 = FEyeDeckPlan::Wid;
	/** Il giro, in coordinate della nave: giu' dallo scalone di poppa fino alle macchine, su da quello di prua, i portoni, il
	 *  dorso dello scafo, l'hangar, e di nuovo sulla pista. */
	const FTourStop Tour[] = {
		{ 32, 14, 3, TEXT("pista, davanti al chiosco"), TEXT("pista"), 60, 30 },
		{ 32, 6, 3, TEXT("in cima allo scalone"), nullptr, 0, 0 },
		{ 7, 6, 2, TEXT("ponte, pianerottolo di poppa"), nullptr, 0, 0 },
		{ 7, 15, 2, TEXT("ponte, seconda rampa"), nullptr, 0, 0 },
		{ 33, 15, 1, TEXT("alloggi, fine rampa"), nullptr, 0, 0 },
		{ 31, 6, 1, TEXT("alloggi, terza rampa"), nullptr, 0, 0 },
		{ 7, 6, 0, TEXT("macchine, fondo dello scalone"), nullptr, 0, 0 },
		{ 5.5f, 22, 0, TEXT("macchine, corridoio"), TEXT("scalone"), 24, 6 },
		{ 34, 26, 0, TEXT("motori"), TEXT("motori"), 20, 46 },
		{ 58, 26, 0, TEXT("arco del reattore"), TEXT("reattore"), 80, 26 },
		{ 72, 17, 0, TEXT("attorno al reattore"), nullptr, 0, 0 },
		{ 90, 17, 0, TEXT("oltre il reattore"), nullptr, 0, 0 },
		{ 110, 26, 0, TEXT("stiva"), TEXT("stiva"), 128, 6 },
		{ 122, 30, 0, TEXT("stiva, fondo"), nullptr, 0, 0 },
		{ 154, 31, 0, TEXT("macchine, prua"), nullptr, 0, 0 },
		{ 153, 46, 0, TEXT("scalone di prua, piede"), nullptr, 0, 0 },
		{ 128, 46, 1, TEXT("alloggi, dalla prua"), nullptr, 0, 0 },
		{ 128, 40, 1, TEXT("alloggi, corridoio"), nullptr, 0, 0 },
		{ 128, 26, 1, TEXT("sala tattica"), TEXT("tattica"), 142, 10 },
		{ 102, 15, 1, TEXT("mensa"), TEXT("mensa"), 76, 44 },
		{ 57, 15, 1, TEXT("mensa, fondo"), nullptr, 0, 0 },
		{ 44, 26, 1, TEXT("camerate"), TEXT("camerate"), 20, 46 },
		{ 57, 38, 1, TEXT("mensa, l'altro lato"), nullptr, 0, 0 },
		{ 102, 38, 1, TEXT("mensa, uscita"), nullptr, 0, 0 },
		{ 128, 29, 1, TEXT("sala tattica, ritorno"), nullptr, 0, 0 },
		{ 128, 36, 1, TEXT("scalone di prua, mezza rampa"), nullptr, 0, 0 },
		{ 129.5f, 37, 1, TEXT("scalone di prua, attacco"), nullptr, 0, 0 },
		{ 153, 37, 2, TEXT("ponte, dalla prua"), nullptr, 0, 0 },
		{ 153, 30, 2, TEXT("plancia, dietro il timone"), nullptr, 0, 0 },
		{ 140, 26, 2, TEXT("plancia"), TEXT("plancia"), 154, 20 },
		{ 114, 26, 2, TEXT("plancia, verso il portone"), nullptr, 0, 0 },
		{ 114, 50, 2, TEXT("portone di destra"), nullptr, 0, 0 },
		{ 114, 57, 2, TEXT("TERRAZZA"), TEXT("terrazza"), 40, 60 },
		{ 114, W2 + 18, 2, TEXT("DORSO DELLO SCAFO"), TEXT("dorso"), 90, 30 },
		{ 114, 57, 2, TEXT("di nuovo sulla terrazza"), nullptr, 0, 0 },
		{ 114, 44, 2, TEXT("di nuovo dentro"), nullptr, 0, 0 },
		{ 112, 32, 2, TEXT("verso il pozzo"), nullptr, 0, 0 },
		{ 98, 32, 2, TEXT("arco del ponte"), TEXT("pozzo"), 80, 26 },
		{ 84, 34.5f, 2, TEXT("bordo del pozzo"), nullptr, 0, 0 },
		{ 80, 47, 2, TEXT("ARMERIA"), TEXT("armeria"), 66, 48 },
		{ 76, 34.5f, 2, TEXT("fuori dall'armeria"), nullptr, 0, 0 },
		{ 60, 32, 2, TEXT("verso l'hangar"), nullptr, 0, 0 },
		{ 46, 30, 2, TEXT("HANGAR"), TEXT("hangar"), 18, 40 },
		{ 34, 25, 2, TEXT("hangar, poppa"), nullptr, 0, 0 },
		{ -8, 25, 2, TEXT("TERRAZZA DI POPPA"), TEXT("poppa"), 30, 25 },
		{ -20, 25, 2, TEXT("dorso, a poppa"), nullptr, 0, 0 },
		{ 5.5f, 25, 2, TEXT("rientro dal portone di poppa"), nullptr, 0, 0 },
		{ 5.5f, 6, 2, TEXT("scalone verso la pista"), nullptr, 0, 0 },
		{ 32, 6, 3, TEXT("DI NUOVO SULLA PISTA"), nullptr, 0, 0 },
	};

	/** La strada fino alla tappa, girando attorno a muri e arredi come fa chi gioca (sullo stesso piano; gli scaloni si fanno
	 *  dritti). Falso: non c'e' strada, cioe' una trappola vera. Se la tappa e' dentro un arredo si va li' accanto. */
	bool FindWay(const AEyeSpacePirateShip* D, const FVector& Feet, FVector2D Goal, int32 L, TArray<FVector2D>& Out)
	{
		Out.Reset();
		const int32 X0 = -30, Y0 = -30, NX = FEyeDeckPlan::Len + 60, NY = FEyeDeckPlan::Wid + 60;
		TArray<uint8> Ok; Ok.SetNumZeroed(NX * NY);
		for (int32 y = 0; y < NY; ++y) { for (int32 x = 0; x < NX; ++x) { Ok[x + y * NX] = D->IsWalkable(X0 + x + 0.5f, Y0 + y + 0.5f, L) ? 1 : 0; } }
		TArray<uint8> Free = Ok;   // con lo spazio per le spalle
		for (int32 y = 1; y < NY - 1; ++y) { for (int32 x = 1; x < NX - 1; ++x) { const int32 I = x + y * NX; Free[I] = Ok[I] && Ok[I - 1] && Ok[I + 1] && Ok[I - NX] && Ok[I + NX] ? 1 : 0; } }
		const FVector C = D->ToShip(Feet);
		int32 From = -1; float Bd = 1e9f;
		for (int32 I = 0; I < NX * NY; ++I) { const float Q = FVector2D::DistSquared(FVector2D(X0 + I % NX + 0.5, Y0 + I / NX + 0.5), FVector2D(C)); if (Free[I] && Q < Bd) { Bd = Q; From = I; } }
		if (From < 0 || Bd > 25.f) { return false; }
		TArray<int32> Prev; Prev.Init(-1, NX * NY);
		TArray<int32> Q; Q.Add(From); Prev[From] = From;
		int32 To = From; float Best = 1e9f;
		for (int32 h = 0; h < Q.Num(); ++h)
		{
			const int32 I = Q[h], x = I % NX, y = I / NX;
			const float Dg = FVector2D::DistSquared(FVector2D(X0 + x + 0.5, Y0 + y + 0.5), Goal);
			if (Dg < Best) { Best = Dg; To = I; }
			for (int32 k = 0; k < 8; ++k)
			{
				static const int32 Dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, Dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
				const int32 xx = x + Dx[k], yy = y + Dy[k];
				if (xx < 0 || yy < 0 || xx >= NX || yy >= NY) { continue; }
				const int32 J = xx + yy * NX;
				if (!Free[J] || Prev[J] >= 0 || (k > 3 && (!Free[xx + y * NX] || !Free[x + yy * NX]))) { continue; }
				Prev[J] = I; Q.Add(J);
			}
		}
		if (Best > 81.f) { return false; }
		for (int32 I = To; ; I = Prev[I]) { Out.Insert(FVector2D(X0 + I % NX + 0.5, Y0 + I / NX + 0.5), 0); if (Prev[I] == I) { break; } }
		// raddrizzata: si toglie una curva se si passa anche dritti
		auto Clear = [&](const FVector2D& A, const FVector2D& B) { const int32 N = FMath::CeilToInt(FVector2D::Distance(A, B) * 2.0); for (int32 i = 0; i <= N; ++i) { const FVector2D P = FMath::Lerp(A, B, i / FMath::Max(1.0, (double)N)); if (!Free[FMath::FloorToInt(P.X - X0) + FMath::FloorToInt(P.Y - Y0) * NX]) { return false; } } return true; };
		for (int32 i = 0; i + 2 < Out.Num(); ++i) { int32 j = Out.Num() - 1; while (j > i + 1 && !Clear(Out[i], Out[j])) { --j; } Out.RemoveAt(i + 1, j - i - 1); }
		return true;
	}

	void PressKey(APlayerController* PC, const FKey& K, bool bDown) { if (PC) { PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f)); } }
}

void EyeCruiserTour(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f, ST = 0.f, Best = 0.f, StuckT = 0.f, KeyT = -1.f;
	static int32 Step = 0, Cap = -1, At = 0, Ok = 0, Bad = 0, Shots = 0;
	static FKey Held;
	static bool bHome = false;
	static FVector Last = FVector::ZeroVector;
	static TWeakObjectPtr<ACameraActor> Cam;
	T += Dt; ST += Dt;
	if (!Me || Step >= 99) { return; }
	UWorld* World = Ctx->GetWorld();
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSkyWar* SW = AEyeSkyWar::Get(Ctx);
	AEyeTerraBase* Base = AEyeTerraBase::Get(Ctx);
	AEyeWingShip* W = AEyeWingShip::Mine(Ctx);
	AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(Ctx, Cap);
	auto Next = [&](int32 S) { Step = S; ST = 0.f; };
	auto Shot = [&](const FString& N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Giro%d_%02d_%s"), Cap, Shots++, *N), true, false); };
	auto Finish = [&](const TCHAR* Why) { UE_LOG(LogTemp, Display, TEXT("EyeGiro: FINE incrociatore %d (%s): tappe %d OK, %d BLOCCATE, vita %.0f"), Cap, Why, Ok, Bad, Me->GetHealth()); Step = 99; FGenericPlatformMisc::RequestExit(false); };
	auto Press = [&](const FKey& K) { Held = K; KeyT = 0.12f; PressKey(PC, K, true); };
	auto Look = [&](const FVector& From, const FVector& To)
	{
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		if (Cam.IsValid() && PC) { Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); PC->SetViewTarget(Cam.Get()); }
	};
	if (KeyT > 0.f) { KeyT -= Dt; if (KeyT <= 0.f) { PressKey(PC, Held, false); } }
	Me->Heal(100.f);   // sugli incrociatori nemici la guarnigione spara: qui si provano le gambe
	if (!SW) { if (T > 60.f) { Finish(TEXT("manca la guerra del cielo")); } return; }
	const FVector Top = Cap >= 0 ? SW->GetDeckTop(Cap) : FVector::ZeroVector;
	switch (Step)
	{
	case 0:
		if (T > 15.f && SW->NumCapitals() > 0)
		{
			bHome = FParse::Param(FCommandLine::Get(), TEXT("EyeCasa"));
			Cap = 0;
			FParse::Value(FCommandLine::Get(), TEXT("EyeCap="), Cap);
			Cap = FMath::Clamp(Cap, 0, SW->NumCapitals() - 1);
			if (bHome)
			{
				FVector Cab; FRotator R;
				if (!Base || !Base->GetShipCabin(Cab, R)) { if (T > 40.f) { Finish(TEXT("niente nave-casa")); } break; }
				Me->Teleport(Cab);
				Base->DebugLaunch(Me);
			}
			else
			{
				W = AEyeWingShip::DebugCall(Me, Me->GetActorLocation() + FVector(0.f, 0.f, 3000.f));
				if (!W) { Finish(TEXT("niente navetta")); break; }
				W->SitDownPublic(Me);
			}
			UE_LOG(LogTemp, Display, TEXT("EyeGiro: si parte per l'incrociatore %d (%s), %s"), Cap, AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap)), bHome ? TEXT("con la nave-casa") : TEXT("con la navetta"));
			Next(1);
		}
		break;
	case 1:
		if (ST > (bHome ? 6.f : 1.f))
		{
			// 280 m di fianco, un po' sotto la pista: la manovra la deve fare tutta lei
			const FVector From = SW->GetCapitalCenter(Cap) + FVector(4000.f, 28000.f, 2000.f);
			if (bHome) { Base->DebugSetShipOffset(Base->GetShipOffset() + From - Base->GetShipCenter()); } else { W->ParkAt(From, 30.f); W->DebugFly(FVector(0.f, -10.f, 0.f)); }
			Next(2);
		}
		break;
	case 2:
		if (ST > 1.5f) { Press(EKeys::F); Next(3); }
		break;
	case 3:
		{
			const bool bDown = bHome ? Base->GetPadPhase() == 2 && Base->IsOnPad() : W && W->GetDeckCap() == Cap;
			if (Shots == 0 && ST > 4.f && D) { Shot(TEXT("arrivo")); }
			if (bDown && D)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: OK ATTERRATO dopo %.1f s, in piedi %d, piedi a %.0f cm dalla pista"), ST, Me->IsRiding() ? 0 : 1, Me->GetActorLocation().Z - D->PadPoint(0).Z);
				Next(bHome ? 20 : 4);
			}
			else if (ST > 60.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: BLOCCATO: non atterra. ponte %d, fase casa %d, navetta %d occupata %d, a %.0f m dalla pista"), D ? 1 : 0, Base ? Base->GetPadPhase() : -1, W ? W->GetDeckCap() : -9, W && W->IsDeckBusy() ? 1 : 0, FVector::Dist(bHome ? Base->GetShipCenter() : (W ? W->GetPos() : Top), Top) / 100.f);
				Finish(TEXT("non atterra"));
			}
		}
		break;
	case 4:
		if (ST < 0.2f && D) { Look(D->ToWorld(FVector(20.f, -40.f, 62.f)), D->ToWorld(FVector(60.f, 26.f, 31.f))); }
		if (ST > 2.f && ST - Dt <= 2.f) { Shot(TEXT("posata")); }
		if (ST > 2.6f)
		{
			if (PC) { PC->SetViewTarget(Me); }
			Me->bScripted = true;
			Me->Scripted = FEyeSurvivorInput();
			At = 0; Best = 1e9f; StuckT = 0.f; Last = Me->GetActorLocation();
			Next(FParse::Param(FCommandLine::Get(), TEXT("EyeCorto")) ? 7 : 5);
		}
		break;
	case 5:
		{
			// si cammina: avanti dritti verso la tappa, con la vista
			if (!D) { Finish(TEXT("il ponte e' sparito")); break; }
			const FTourStop& S = Tour[At];
			const FVector Feet = Me->GetActorLocation();
			static int32 WayFor = -1;
			// di lato l'oro non ha scafo: chi salta giu' dalla terrazza deve finire nella capsula, vivo. Poi il giro riprende da dentro
			if (Me->bPodFall && At > 0)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: OK CADUTO alla tappa %d %s: la capsula l'ha preso, vita %.0f, si riprende da bordo"), At, S.Name, Me->GetHealth());
				if (FCString::Strnicmp(Tour[At].Name, TEXT("dorso"), 5) == 0) { ++Ok; ++At; } else if (FCString::Strnicmp(Tour[At - 1].Name, TEXT("dorso"), 5) != 0) { ++Bad; }
				Me->bPodFall = false;
				Next(13);
				break;
			}
			static float UpT = 0.f;
			static int32 UpFor = -1;
			if (UpFor != At) { UpFor = At; UpT = 0.f; }
			if (At > 0 && FCString::Strnicmp(Tour[At - 1].Name, TEXT("dorso"), 5) == 0 && Feet.Z < D->ToWorld(FVector(0.f, 0.f, FEyeDeckPlan::Floor(2))).Z - 130.f && UpT < 6.f)
			{
				// giu' dallo scafo: si risale con F, come dice la scritta
				Me->Scripted.Move = FVector2D::ZeroVector;
				Me->Scripted.bJump = Me->Scripted.bJumpPressed = false;
				WayFor = -1; Best = 1e9f; StuckT = 0.f;   // tornato su, la strada si cerca da capo
				if (FMath::FloorToInt(UpT) != FMath::FloorToInt(UpT + Dt)) { Press(EKeys::F); }
				UpT += Dt;
				break;
			}
			static TArray<FVector2D> Way;
			if (WayFor != At)
			{
				WayFor = At;
				Way.Reset();
				const bool bFlat = D->LevelAt(Feet) == S.L && FMath::Abs(Feet.Z - D->ToWorld(FVector(S.X, S.Y, FEyeDeckPlan::Floor(S.L))).Z) < 120.f;
				if (bFlat && FCString::Strnicmp(S.Name, TEXT("dorso"), 5) != 0 && !FindWay(D, Feet, FVector2D(S.X, S.Y), S.L, Way)) { UE_LOG(LogTemp, Display, TEXT("EyeGiro: BLOCCATO: nessuna strada per la tappa %d %s"), At, S.Name); }
				if (Way.Num() > 1) { Way.RemoveAt(0); }
			}
			const FVector2D Aim = Way.Num() ? Way[0] : FVector2D(S.X, S.Y);
			const FVector Goal = D->ToWorld(FVector(Aim.X, Aim.Y, FEyeDeckPlan::Floor(S.L)));
			const float Dist = FVector::Dist2D(Feet, Goal);
			if (Way.Num() > 1 && Dist < 45.f) { Way.RemoveAt(0); Best = 1e9f; StuckT = 0.f; break; }
			Me->SetView((Goal - Feet).Rotation().Yaw, -4.f);
			Me->Scripted.Move = FVector2D(1.f, 0.f);
			Me->Scripted.bSprint = Dist > 600.f;
			if (Dist < Best - 20.f) { Best = Dist; StuckT = 0.f; } else { StuckT += Dt; }
			// fuori, sui blocchi dello scafo, si salta come fa chi gioca
			Me->Scripted.bJumpPressed = Me->Scripted.bJump = FCString::Strnicmp(S.Name, TEXT("dorso"), 5) == 0 && StuckT > 0.6f && FMath::Fmod(StuckT, 1.f) < 0.2f;
			// arrivato = alla TAPPA, non a una curva della strada (prima una curva a meno di 60 cm valeva come arrivo: OK falsi)
			const bool bHere = Way.Num() <= 1 && Dist < 60.f;
			// sceso di corsa dalle scale si arriva ancora per aria: ci si ferma, si aspetta di toccare e poi si guarda la quota
			static float AirT = 0.f;
			if (bHere && Feet.Z - Goal.Z > 20.f && AirT < 1.f)
			{
				if (AirT <= 0.f) { UE_LOG(LogTemp, Display, TEXT("EyeGiro: tappa %d %s, arrivo %+.0f cm per aria"), At, S.Name, Feet.Z - Goal.Z); }
				AirT += FMath::Max(Dt, 0.001f);
				Me->Scripted.Move = FVector2D::ZeroVector; Me->Scripted.bSprint = false; StuckT = 0.f;
				break;
			}
			if (!bHere) { AirT = 0.f; }
			if (bHere || StuckT > 5.f)
			{
				const FVector C = D->ToShip(Feet);
				const float DZ = Feet.Z - Goal.Z;
				// la tappa puo' stare dentro un arredo: ci si ferma li' accanto, mai piu' lontano di 2 m
				const float Far = FVector2D::Distance(FVector2D(C.X, C.Y), FVector2D(S.X, S.Y)) * 0.5f;
				const bool bGood = bHere && FMath::Abs(DZ) < 60.f && Far < 2.f;
				bGood ? ++Ok : ++Bad;
				AirT = 0.f;
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s tappa %d %s (nave %.1f %.1f %.1f, a %.1f m, quota %+.0f cm, livello %d %s, a bordo %d)"), bGood ? TEXT("OK") : TEXT("BLOCCATO"), At, S.Name, C.X, C.Y, C.Z, Far, DZ, D->LevelAt(Feet), D->RoomName(Feet), D->ContainsFeet(Feet) ? 1 : 0);
				if (!bGood) { Me->SetView((Goal - Feet).Rotation().Yaw, -15.f); Me->Scripted.Move = FVector2D::ZeroVector; Shot(FString::Printf(TEXT("BLOCCATO%d"), At)); Next(13); break; }
				Best = 1e9f; StuckT = 0.f;
				if (S.Photo) { Me->Scripted.Move = FVector2D::ZeroVector; Me->Scripted.bSprint = false; Next(6); break; }
				if (++At >= UE_ARRAY_COUNT(Tour)) { Next(7); }
			}
		}
		break;
	case 6:
		{
			const FTourStop& S = Tour[At];
			if (D) { Me->SetView((D->ToWorld(FVector(S.LookX, S.LookY, 0.f)) - Me->GetActorLocation()).Rotation().Yaw, -3.f); }
			if (S.Photo && ST > 0.9f && ST - Dt <= 0.9f) { Shot(S.Photo); }
			if (ST > 1.5f) { if (++At >= UE_ARRAY_COUNT(Tour)) { Next(7); } else { Next(5); } }
		}
		break;
	case 13:
		if (ST > 0.4f && D)
		{
			Me->Teleport(D->ToWorld(FVector(Tour[At].X, Tour[At].Y, FEyeDeckPlan::Floor(Tour[At].L))) + FVector(0.f, 0.f, 8.f));
			Best = 1e9f; StuckT = 0.f;
			Next(6);
		}
		break;
	case 7:
		{
			// alla navetta: a piedi, poi F
			if (bHome) { Next(22); break; }
			if (!W) { Finish(TEXT("navetta sparita")); break; }
			const FVector Feet = Me->GetActorLocation();
			Me->SetView((W->GetPos() - Feet).Rotation().Yaw, -4.f);
			Me->Scripted.Move = FVector2D(FVector::Dist2D(Feet, W->GetPos()) > 450.f ? 1.f : 0.f, 0.f);
			if (Me->Scripted.Move.X == 0.f || ST > 14.f)
			{
				Me->Scripted.Move = FVector2D::ZeroVector;
				Me->bScripted = false;
				Shot(TEXT("allanavetta"));
				Press(EKeys::F);
				Last = W->GetPos();
				Next(8);
			}
		}
		break;
	case 8:
		if (ST > 7.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s RIPARTITO con F: al comando %d, salita di %.0f m, libera %d"), W && AEyeWingShip::PilotedBy(Me) == W && !W->IsDeckBusy() && W->GetPos().Z > Last.Z + 700.f ? TEXT("OK") : TEXT("BLOCCATO"),
				AEyeWingShip::PilotedBy(Me) ? 1 : 0, W ? (W->GetPos().Z - Last.Z) / 100.f : -1.f, W && !W->IsDeckBusy() ? 1 : 0);
			if (W) { Last = W->GetPos(); }
			Next(88);
		}
		break;
	case 88:
		// senza toccare niente deve restare sospesa li' sopra (lo scafo non la deve sparare via)
		if (ST > 4.f)
		{
			const float Off = W ? FVector::Dist(W->GetPos(), Last) / 100.f : -1.f;
			UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s SOSPESA sopra la pista: in 4 s si e' spostata di %.1f m"), Off >= 0.f && Off < 15.f ? TEXT("OK") : TEXT("BLOCCATO"), Off);
			Next(9);
		}
		break;
	case 9:
		// la capsula: dalle macchine a terra
		if (W && AEyeWingShip::PilotedBy(Me)) { W->StandUpPublic(Me); }
		if (D) { Me->Teleport(D->StationPoint(3) + FVector(0.f, 0.f, 5.f)); }
		Next(10);
		break;
	case 10:
		if (ST > 1.f) { Me->SetView(D ? D->DeckYaw() + 180.f : 0.f, 0.f); }
		if (ST > 1.8f && ST - Dt <= 1.8f) { Shot(TEXT("capsule")); }
		if (ST > 2.5f) { Press(EKeys::F); Next(11); }
		break;
	case 11:
		if (ST > 14.f)
		{
			const bool bDeck = D && D->ContainsFeet(Me->GetActorLocation());
			UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s CAPSULA: a bordo %d, scendendo %d, vita %.0f, quota %.0f"), !bDeck && !Me->bPodFall && !Me->IsDead() ? TEXT("OK") : TEXT("BLOCCATO"), bDeck ? 1 : 0, Me->bPodFall ? 1 : 0, Me->GetHealth(), Me->GetActorLocation().Z);
			Shot(TEXT("aterra"));
			Next(12);
		}
		break;
	case 12:
		if (ST > 1.5f) { Finish(TEXT("giro completo")); }
		break;
	// ---- con la nave-casa: dall'hangar alla pista e ritorno, coi gradini ----
	case 20:
		if (ST < 0.2f && D) { Look(D->ToWorld(FVector(30.f, -50.f, 70.f)), D->ToWorld(FVector(80.f, 26.f, 36.f))); }
		if (ST > 2.f && ST - Dt <= 2.f) { Shot(TEXT("casaposata")); }
		if (ST > 2.6f)
		{
			if (PC) { PC->SetViewTarget(Me); }
			Base->DebugStandUp(Me);
			Me->bScripted = true;
			Me->Scripted = FEyeSurvivorInput();
			Me->Teleport(Base->HangarPoint(FVector(17.5f, 10.f, 2.05f)));   // nell'hangar della nave-casa
			Next(21);
		}
		break;
	case 21:
	case 23:
		{
			const bool bOut = Step == 21;
			const FVector Goal = Base->HangarPoint(FVector(17.5f, bOut ? 28.f : 14.f, 2.f));
			const FVector Feet = Me->GetActorLocation();
			Me->SetView((Goal - Feet).Rotation().Yaw, -5.f);
			Me->Scripted.Move = FVector2D(1.f, 0.f);
			const bool bHere = FVector::Dist2D(Goal, Feet) < 70.f;
			if (ST > 1.2f && ST - Dt <= 1.2f) { Shot(bOut ? TEXT("casaesco") : TEXT("casarientro")); }
			if (bHere || ST > 12.f)
			{
				bHere ? ++Ok : ++Bad;
				const FVector C = D ? D->ToShip(Feet) : FVector::ZeroVector;
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s %s (nave %.1f %.1f %.1f)"), bHere ? TEXT("OK") : TEXT("BLOCCATO"), bOut ? TEXT("dalla nave-casa alla pista, coi gradini") : TEXT("dalla pista dentro la nave-casa"), C.X, C.Y, C.Z);
				Me->Scripted.Move = FVector2D::ZeroVector;
				if (bOut) { At = 0; Best = 1e9f; StuckT = 0.f; Next(22); } else { Next(24); }
			}
		}
		break;
	case 22:
		if (ST > 1.f)
		{
			Shot(TEXT("accantoallacasa"));
			Me->Scripted.Move = FVector2D::ZeroVector;
			Next(23);
		}
		break;
	case 24:
		{
			FVector Cab; FRotator R;
			if (ST < 0.1f && Base->GetShipCabin(Cab, R)) { Me->bScripted = false; Me->Teleport(Base->FlyPoint(Cab)); }
			if (ST > 1.f && ST - Dt <= 1.f) { Press(EKeys::F); }
			if (ST > 3.f && ST - Dt <= 3.f) { Last = Base->GetShipCenter(); Press(EKeys::SpaceBar); }
			if (ST > 10.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeGiro: %s NAVE-CASA RIPARTITA: al comando %d, salita di %.0f m, fase %d"), Base->GetPilot() == Me && Base->GetPadPhase() == 0 && Base->GetShipCenter().Z > Last.Z + 1200.f ? TEXT("OK") : TEXT("BLOCCATO"), Base->GetPilot() == Me ? 1 : 0, (Base->GetShipCenter().Z - Last.Z) / 100.f, Base->GetPadPhase());
				Finish(TEXT("giro con la nave-casa"));
			}
		}
		break;
	}
	if (T > 320.f) { Finish(TEXT("tempo scaduto")); }
}

// ---------------------------------------------------------------------------
// Il timone, il reattore, la caduta
// ---------------------------------------------------------------------------
void EyeCapitalTest(UObject* Ctx, float Dt)
{
	static float T = 0.f, ST = 0.f;
	static int32 Step = 0, Cap = -1;
	static FVector Mark = FVector::ZeroVector;
	static TWeakObjectPtr<ACameraActor> Cam;
	T += Dt; ST += Dt;
	UWorld* World = Ctx->GetWorld();
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeSkyWar* SW = AEyeSkyWar::Get(Ctx);
	if (!Me || !SW || Step >= 99) { return; }
	Me->Heal(100.f);
	AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(Ctx, Cap);
	auto Next = [&](int32 S) { Step = S; ST = 0.f; };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	auto Finish = [&]() { UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: fine")); Step = 99; FGenericPlatformMisc::RequestExit(false); };
	auto Look = [&](const FVector& From, const FVector& To)
	{
		if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
		if (Cam.IsValid()) { Cam->SetActorLocationAndRotation(From, (To - From).Rotation()); PC->SetViewTarget(Cam.Get()); }
	};
	if (T > 210.f) { UE_LOG(LogTemp, Error, TEXT("EyeCapitalTest: tempo scaduto, fase %d"), Step); Finish(); return; }
	switch (Step)
	{
	case 0:
		if (T > 18.f && SW->NumCapitals() > 0)
		{
			Cap = 0;
			for (int32 I = 0; I < SW->NumCapitals(); ++I) { if (SW->GetCapitalSide(I) == (int32)Me->GetFaction()) { Cap = I; } }
			FParse::Value(FCommandLine::Get(), TEXT("EyeCap="), Cap);
			AEyeWingShip* W = AEyeWingShip::DebugCall(Me, SW->GetCapitalCenter(Cap) + FVector(0.f, 0.f, 12000.f));
			if (!W) { Finish(); return; }
			W->SitDownPublic(Me);
			Next(1);
		}
		break;
	case 1:
		// l'incrociatore segue la quota del giocatore finche' non lo vede in volo vicino: solo allora sta fermo e ci si mette di fianco
		if (ST > 1.f && ST - Dt <= 1.f) { if (AEyeWingShip* W = AEyeWingShip::Mine(Ctx)) { W->ParkAt(SW->GetCapitalCenter(Cap) + FVector(4000.f, 28000.f, 2000.f), 30.f); } }
		if (ST > 2.5f)
		{
			if (AEyeWingShip* W = AEyeWingShip::Mine(Ctx))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: L a %.0f m dal centro dell'incrociatore %d, vicino c'e' il %d, ponte %d"), FVector::Dist(W->GetPos(), SW->GetCapitalCenter(Cap)) / 100.f, Cap, SW->FindCapitalNear(W->GetPos(), 45000.f), D ? 1 : 0);
				W->DebugKey(TEXT('L'), Me);
				UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: dopo L, navetta: %s"), *W->DebugDeck());
			}
			Next(2);
		}
		break;
	case 2:
		if (D && !Me->IsRiding() && D->ContainsFeet(Me->GetActorLocation()))
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: OK sulla pista dopo %.0f s, guarnigione %d"), ST, D->CrewAlive());
			Me->Teleport(D->GetCaptainSeat() - FRotator(0.f, D->DeckYaw(), 0.f).Vector() * 200.f);
			Me->SetView(D->DeckYaw(), 0.f);
			Next(FParse::Param(FCommandLine::Get(), TEXT("EyeCommandTest")) ? 3 : 7);
		}
		else if (FMath::FloorToInt(ST / 5.f) != FMath::FloorToInt((ST - Dt) / 5.f))
		{
			const AEyeWingShip* W = AEyeWingShip::Mine(Ctx);
			UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: in attesa da %.0f s: ponte %d, a cavallo %d, a bordo %d, navetta: %s"), ST, D ? 1 : 0, Me->IsRiding() ? 1 : 0, D && D->ContainsFeet(Me->GetActorLocation()) ? 1 : 0, W ? *W->DebugDeck() : TEXT("nessuna"));
		}
		break;
	case 3:
		if (ST > 2.f) { Shot(TEXT("EyeCapital_timone")); Mark = SW->GetCapitalCenter(Cap); SW->TakeCommand(Cap, Me); SW->DebugCommandInput(1.f, 0.6f, false); Next(4); }
		break;
	case 4:
		if (ST > 6.f && ST - Dt <= 6.f) { Shot(TEXT("EyeCapital_comando")); }
		if (ST > 12.f)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCommandTest: %s al comando %d, fatti %.0f m"), SW->IsCommanding(Me) ? TEXT("OK") : TEXT("NO"), SW->IsCommanding(Me) ? 1 : 0, FVector::Dist(SW->GetCapitalCenter(Cap), Mark) / 100.f);
			SW->DebugCommandInput(0.f, 0.f, false);
			SW->LeaveCommand();
			Next(5);
		}
		break;
	case 5:
		if (D && D->ContainsFeet(Me->GetActorLocation()) && !Me->IsRiding())
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCommandTest: OK di nuovo in plancia dopo %.1f s, a %.0f cm dalla poltrona, navetta sulla pista %d"), ST, FVector::Dist(Me->GetActorLocation(), D->GetCaptainSeat()), AEyeWingShip::Mine(Ctx) && AEyeWingShip::Mine(Ctx)->GetDeckCap() == Cap ? 1 : 0);
			Next(6);
		}
		else if (ST > 40.f) { UE_LOG(LogTemp, Display, TEXT("EyeCommandTest: NO, non torna in plancia (ponte %d, a cavallo %d)"), D ? 1 : 0, Me->IsRiding() ? 1 : 0); Next(6); }
		break;
	case 6:
		if (ST > 2.f) { Shot(TEXT("EyeCapital_plancia")); Next(7); }
		break;
	case 7:
		if (ST > 1.5f && D)
		{
			// col fucile vero, sparando dalla sala: si mira il nucleo e si tiene premuto
			Me->Teleport(D->DeckPoint(67.f, 26.f, 0) + FVector(0.f, 0.f, 5.f));
			Next(77);
		}
		break;
	case 77:
		if (D)
		{
			const FRotator Aim = (D->GetReactorPoint() - Me->GetEye()).Rotation();
			Me->SetView(Aim.Yaw, Aim.Pitch);
			Me->bScripted = true;
			Me->Scripted.bFire = ST > 1.f;
			Me->Scripted.bFirePressed = ST > 1.f && FMath::Fmod(ST, 1.2f) < Dt;
			Me->Scripted.bReload = FMath::Fmod(ST, 9.f) > 7.5f && FMath::Fmod(ST - Dt, 9.f) <= 7.5f;
			if (ST > 3.f && ST - Dt <= 3.f) { Shot(TEXT("EyeCapital_reattore")); }
			if (D->IsBreached() || ST > 40.f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: %s reattore rotto col fucile dopo %.0f s"), D->IsBreached() ? TEXT("OK") : TEXT("NO"), ST);
				Me->Scripted = FEyeSurvivorInput();
				Me->bScripted = false;
				Next(D->IsBreached() ? 8 : 78);
			}
		}
		break;
	case 78:
		// il resto si prova lo stesso: il nucleo a colpi diretti
		if (D)
		{
			for (int32 N = 0; N < 80 && !D->IsBreached(); ++N) { D->TakeHit(D->GetReactorPoint() + FVector(0.f, -60.f, 0.f), 40.f, 0.f, Me); }
			Next(8);
		}
		break;
	case 8:
		if (ST > 4.f && ST - Dt <= 4.f) { Shot(TEXT("EyeCapital_allarme")); }
		if (ST > 6.f && D) { Me->Teleport(D->StationPoint(3) + FVector(0.f, 0.f, 5.f)); Next(9); }
		break;
	case 9:
		if (ST > 1.f && D) { D->UseService(Me, D->ServiceAt(Me->GetActorLocation())); Next(10); }
		break;
	case 10:
		if (SW->IsCapitalSinking(Cap) && ST > 1.f) { Mark = SW->GetCapitalCenter(Cap); Next(11); }
		break;
	case 11:
		{
			const FVector C = SW->GetCapitalCenter(Cap);
			Look(Mark + FVector(12000.f, -30000.f, 9000.f), C);
			if (ST > 2.f && ST - Dt <= 2.f) { Shot(TEXT("EyeCapital_cade1")); }
			if (ST > 7.f && ST - Dt <= 7.f) { Shot(TEXT("EyeCapital_cade2")); }
			if (ST > 9.f)
			{
				int32 Hung = 0;
				for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It) { if (It->IsCapital() && It->IsSinking()) { Hung = It->GetRootComponent()->GetAttachParent() ? 1 : 0; } }
				UE_LOG(LogTemp, Display, TEXT("EyeCapitalTest: %s cade: giu' di %.0f m, ponte attaccato allo scafo %d, giocatore vivo %d"), Hung ? TEXT("OK") : TEXT("NO"), (Mark.Z - C.Z) / 100.f, Hung, Me->IsDead() ? 0 : 1);
				Finish();
			}
		}
		break;
	}
}
