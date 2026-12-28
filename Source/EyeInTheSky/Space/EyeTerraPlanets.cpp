// EYE IN THE SKY - LO SPAZIO: IL SISTEMA DELL'OCCHIO e il tunnel del viaggio oltre la luce.
//
// L'Occhio e' la stella: sta al centro, e sette pianeti gli girano intorno su orbite vere (piu'
// vicini = piu' veloci), con le loro lune (EyeTerra::SystemPos, MoonPos). Ogni corpo ha la sua
// faccia (Space/EyePlanetTex: continenti e nuvole, crateri, bande...) e il bordo acceso dell'aria.
//
// Come si tiene insieme col mondo a blocchi: le superfici sono fasce dello stesso mondo
// (PlanetCenterX). Da dove sei, il gioco calcola dove sei NEL SISTEMA (CamSys): sopra la fascia
// del pianeta di sotto, alla tua quota. Il cielo e' girato in modo che l'Occhio stia dove lo
// mette il giorno (AEyeTerraSky::GetSunDir) e le orbite lungo il suo cammino: cosi' l'Occhio
// che vedi da terra e' lo stesso che vedi dallo spazio, e i pianeti sorgono e tramontano con lui.
//
// IL VIAGGIO (J tenuto in orbita, AEyeTerraBase::UpdateWarp): la nave resta ferma sopra il suo
// pianeta, ma CamSys corre da un pianeta all'altro: il sistema ti scorre intorno, il pianeta di
// partenza rimpicciolisce e quello d'arrivo cresce fino a stare sotto di te. All'ultimo istante
// la nave passa sulla fascia nuova (il mondo e' spento in orbita): nessuno stacco.
#include "Space/EyeTerraSpace.h"
#include "Space/EyePlanetTex.h"
#include "Space/EyeGroundMap.h"
#include "Terra/EyeMoons.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyePhone.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "UnrealClient.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/EyeMesh.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 NumStreaks = 420;
	/** Da Terra l'Occhio si vede grande cosi' (AEyeTerraSky::EyeRadius / EyeDistance). */
	constexpr double EyeAngTan = 470000.0 / 2400000.0;

	/** Le basi: [0] verso l'Occhio, [1] il nord delle orbite, [2] il terzo. */
	FVector3d ToWorld(const FVector3d& V, const FVector3d S[3], const FVector3d W[3])
	{
		return W[0] * V.Dot(S[0]) + W[1] * V.Dot(S[1]) + W[2] * V.Dot(S[2]);
	}
	FVector3d ToSys(const FVector3d& V, const FVector3d S[3], const FVector3d W[3])
	{
		return S[0] * V.Dot(W[0]) + S[1] * V.Dot(W[1]) + S[2] * V.Dot(W[2]);
	}

	/** Il "nord" delle orbite nel cielo: perpendicolare al cammino dell'Occhio nel giorno (l'eclittica). */
	FVector3d OrbitNorthWorld(const FVector3d& Sun)
	{
		const FVector3d A = FVector3d(FRotator(5.f, 100.f, 0.f).Vector());
		const FVector3d B = FVector3d(FRotator(48.f, 190.f, 0.f).Vector());
		const FVector3d C = FVector3d(FRotator(5.f, 280.f, 0.f).Vector());
		FVector3d N = (B - A).Cross(C - A).GetSafeNormal();
		if (N.Z < 0.0) { N = -N; }
		N = N - Sun * N.Dot(Sun);
		return N.IsNearlyZero() ? FVector3d(0, 1, 0) : N.GetSafeNormal();
	}

	/** Una sfera liscia (raggio 50, come quella del motore) con le UV della faccia: X = longitudine, Y = dal polo nord. */
	void MakeSphere(int32 Lon, int32 Lat, TArray<FVector>& V, TArray<int32>& Tri, TArray<FVector>& N, TArray<FVector2D>& UV)
	{
		for (int32 y = 0; y <= Lat; ++y)
		{
			const float La = HALF_PI - PI * y / Lat;
			for (int32 x = 0; x <= Lon; ++x)
			{
				const float Lo = 2.f * PI * x / Lon;
				const FVector D(FMath::Cos(La) * FMath::Cos(Lo), FMath::Cos(La) * FMath::Sin(Lo), FMath::Sin(La));
				V.Add(D * 50.f);
				N.Add(D);
				UV.Add(FVector2D((float)x / Lon, (float)y / Lat));
			}
		}
		for (int32 y = 0; y < Lat; ++y)
		{
			for (int32 x = 0; x < Lon; ++x)
			{
				const int32 A = y * (Lon + 1) + x, B = A + 1, C = A + Lon + 1, D = C + 1;
				Tri.Append({ A, C, B, B, C, D });
			}
		}
	}

	/** L'anello piatto (in raggi del pianeta * 50): le bande le disegna M_Anelli. */
	void MakeRing(int32 Seg, TArray<FVector>& V, TArray<int32>& Tri, TArray<FVector>& N, TArray<FVector2D>& UV)
	{
		for (int32 i = 0; i <= Seg; ++i)
		{
			const float A = 2.f * PI * i / Seg;
			for (int32 k = 0; k < 2; ++k)
			{
				V.Add(FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * (k ? 2.26f : 1.30f) * 50.f);
				N.Add(FVector::UpVector);
				UV.Add(FVector2D((float)i / Seg, (float)k));
			}
			if (i < Seg) { const int32 B = i * 2; Tri.Append({ B, B + 1, B + 2, B + 2, B + 1, B + 3 }); }
		}
	}

	/** Il bordo dell'aria visto dallo spazio. */
	FLinearColor RimColor(int32 Planet)
	{
		const FPlanetInfo& P = EyeTerra::Planet(Planet);
		if (P.Look == (uint8)EPlanetLook::Terra) { return FLinearColor(0.35f, 0.6f, 1.f); }
		return P.Atmo;
	}
}

double AEyeTerraSpace::SystemDays() const
{
	const UWorld* W = GetWorld();
	const AGameStateBase* GS = W ? W->GetGameState() : nullptr;
	const double T = GS ? GS->GetServerWorldTimeSeconds() : (W ? W->GetTimeSeconds() : 0.0);
	const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	return 3.0 + T / FMath::Max(10.f, Sky ? Sky->DayLength : 1500.f);
}

float AEyeTerraSpace::VoyageSeconds(int32 From, int32 To) const
{
	if (To == EyeBody) { return 12.f; }
	if (!InSystem(From) || !InSystem(To)) { return 10.f; }
	if (MoonParent(From) == MoonParent(To)) { return 3.4f; }   // (Claude di Simo) fra un pianeta e le sue lune si fa presto
	const double Days = SystemDays();
	const double Dist = (SystemPos(To, Days) - SystemPos(From, Days)).Size();
	return FMath::Clamp(3.4f + 8.6f * (float)FMath::Sqrt(Dist / 3.6e8), 3.4f, 12.f);   // chiesto da Simo: meno della meta' (prima 8-30 secondi)
}

float AEyeTerraSpace::StarLight(const UObject* Ctx)
{
	const AEyeTerraSpace* S = Get(Ctx);
	return S ? S->StarLit : 1.f;
}

float AEyeTerraSpace::EyeScale(const UObject* Ctx)
{
	const AEyeTerraSpace* S = Get(Ctx);
	return S ? S->EyeScaleNow : 1.f;
}

void AEyeTerraSpace::ApplyFace(int32 Slot, EPlanetLook Look, int32 Seed, bool bSmall, const FLinearColor& Avg, const FLinearColor& Atmo, float AtmoK, float Glow)
{
	if (!BodyMids.IsValidIndex(Slot) || !BodyMids[Slot] || BodyHasTex[Slot])
	{
		return;
	}
	UMaterialInstanceDynamic* M = BodyMids[Slot];
	if (UTexture2D* T = EyePlanetTex::Get(Look, Seed, bSmall))
	{
		M->SetTextureParameterValue(TEXT("Tex"), T);
		M->SetVectorParameterValue(TEXT("Tint"), FLinearColor::White);
		M->SetScalarParameterValue(TEXT("Sea"), Look == EPlanetLook::Terra ? 1.f : 0.f);   // il canale "A" della faccia: mare o lava
		M->SetScalarParameterValue(TEXT("Glow"), Glow);
		BodyHasTex[Slot] = true;
	}
	else
	{
		M->SetVectorParameterValue(TEXT("Tint"), Avg);   // finche' la faccia non e' pronta
	}
	M->SetVectorParameterValue(TEXT("Atmo"), Atmo);
	M->SetScalarParameterValue(TEXT("AtmoK"), AtmoK);
	const bool bGas = Look == EPlanetLook::Bands || Look == EPlanetLook::Ringed || Look == EPlanetLook::Toxic;
	M->SetScalarParameterValue(TEXT("Relief"), bGas ? 0.7f : (Look == EPlanetLook::Terra ? 2.2f : 4.f));
	// le luci delle citta' di notte: dove c'e' gente e terra ferma
	M->SetScalarParameterValue(TEXT("City"), bSmall || bGas || Look == EPlanetLook::Lava || Look == EPlanetLook::Ice ? 0.f : 1.f + Seed);
}

void AEyeTerraSpace::UpdatePlanets(const FVector& Cam, float A, float Dt)
{
	// i corpi del sistema: prima i pianeti (0..SystemCount-1), poi le lune
	static TArray<FIntPoint> Ids;
	if (Ids.Num() == 0)
	{
		for (int32 j = 0; j < SystemCount; ++j) { Ids.Add(FIntPoint(j, -1)); }
		for (int32 j = 0; j < SystemCount; ++j) { for (int32 m = 0; m < Planet(j).Moons; ++m) { Ids.Add(FIntPoint(j, m)); } }
	}
	if (PlanetBodies.Num() == 0)
	{
		UMaterialInterface* Face = EyeAssets::Material(TEXT("M_PlanetTex"));
		TArray<FVector> BigV, BigN, SmallV, SmallN;
		TArray<int32> BigT, SmallT;
		TArray<FVector2D> BigUV, SmallUV;
		MakeSphere(192, 96, BigV, BigT, BigN, BigUV);
		MakeSphere(64, 32, SmallV, SmallT, SmallN, SmallUV);
		for (int32 k = 0; k < Ids.Num(); ++k)
		{
			UEyeMesh* Body = NewObject<UEyeMesh>(this);
			Body->SetupAttachment(RootComponent);
			Body->SetAbsolute(true, true, true);
			const bool bMoon = Ids[k].Y >= 0;
			Body->CreateMeshSection(0, bMoon ? SmallV : BigV, bMoon ? SmallT : BigT, bMoon ? SmallN : BigN, bMoon ? SmallUV : BigUV,
				TArray<FColor>(), false);
			Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Body->SetCastShadow(false);
			Body->bNeverDistanceCull = true;
			Body->SetVisibleInRayTracing(false);
			Body->RegisterComponent();
			Body->SetVisibility(false);
			BodyMids.Add(UMaterialInstanceDynamic::Create(Face, this));
			Body->SetMaterial(0, BodyMids.Last());
			BodyHasTex.Add(false);
			PlanetBodies.Add(Body);
		}
		for (int32 j = 0; j < SystemCount; ++j)
		{
			// (Claude di Manu) prima erano una palla e un disco delle forme a cubetti, pieni: dallo spazio un pianeta con gli
			// anelli era un quadrato beige seghettato con una palla bianca sopra. Ora aria e anelli veri, lisci e trasparenti.
			UEyeMesh* Halo = NewObject<UEyeMesh>(this);
			UEyeMesh* Ring = Planet(j).bRing ? NewObject<UEyeMesh>(this) : nullptr;
			Halo->CreateMeshSection(0, BigV, BigT, BigN, BigUV, TArray<FColor>(), false);
			if (Ring)
			{
				TArray<FVector> RV, RN; TArray<int32> RT; TArray<FVector2D> RUV;
				MakeRing(256, RV, RT, RN, RUV);
				Ring->CreateMeshSection(0, RV, RT, RN, RUV, TArray<FColor>(), false);
			}
			HaloMids.Add(UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_PianetaAria")), this));
			RingMids.Add(Ring ? UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Anelli")), this) : nullptr);
			for (UEyeMesh* M : { Halo, Ring })
			{
				if (!M) { continue; }
				M->SetupAttachment(RootComponent);
				M->SetAbsolute(true, true, true);
				M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				M->bNeverDistanceCull = true;
				M->SetCastShadow(false);
				M->SetVisibleInRayTracing(false);
				M->SetMaterial(0, M == Halo ? HaloMids.Last() : RingMids.Last());
				M->SetTranslucentSortPriority(M == Halo ? -3 : -2);
				M->RegisterComponent();
				M->SetVisibility(false);
			}
			PlanetHalos.Add(Halo);
			PlanetRings.Add(Ring);
		}
		Streaks = NewObject<UInstancedStaticMeshComponent>(this);
		Streaks->SetVisibleInRayTracing(false);   // (Claude di Manu) fuori dai raggi della luce
		Streaks->SetupAttachment(RootComponent);
		Streaks->SetAbsolute(true, true, true);
		Streaks->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
		Streaks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Streaks->SetCastShadow(false);
		Streaks->bNeverDistanceCull = true;
		Streaks->RegisterComponent();
		EyeAssets::ApplyNeon(Streaks, FLinearColor(0.18f, 0.64f, 1.f), 0.f);
		FRandomStream R(777);
		for (int32 i = 0; i < NumStreaks; ++i)
		{
			const float Ang = R.FRandRange(0.f, 2.f * PI);
			const float Rad = R.FRandRange(2400.f, 14800.f);
			StreakPos.Add(FVector(R.FRandRange(-30000.f, 30000.f), FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad));
			Streaks->AddInstance(FTransform::Identity, false);
		}
		Streaks->SetVisibility(false);
	}

	// le facce: appena le texture sono pronte (si fanno in un altro thread)
	for (int32 k = 0; k < Ids.Num(); ++k)
	{
		const FPlanetInfo& P = Planet(Ids[k].X);
		if (Ids[k].Y < 0)
		{
			const bool bLava = P.Look == (uint8)EPlanetLook::Lava;
			ApplyFace(k, (EPlanetLook)P.Look, Ids[k].X, false, P.Color, RimColor(Ids[k].X), bLava ? 0.6f : 1.6f, bLava ? 8.f : 0.f);
		}
		else
		{
			ApplyFace(k, MoonLook(Ids[k].X, Ids[k].Y), 100 + Ids[k].X * 10 + Ids[k].Y, true, FLinearColor(0.5f, 0.5f, 0.5f), FLinearColor::Black, 0.f, 0.f);
		}
	}

	Marks.Reset();
	AimedPlanet = -1;
	const bool bOrbitNow = InOrbit(this);
	const int32 Here = bFree ? FreeHere : PlanetAtWorld(Cam.X);
	// la quota della camera: dalla sfera ferma (spazio libero) o la Z
	const double CamAlt = bFree ? (FVector3d(Cam) - FVector3d(FreeCenter)).Size() - FreeR : (double)Cam.Z;
	// FASE B - DECOLLO CONTINUO: salendo il suolo si piega come la sfera del pianeta che sta sotto
	// (spostamento nei materiali del suolo, Tools/build_curve_materials.py): a terra piatto come
	// sempre, dagli 800 m piano piano, a 2,5 km (orbita, mondo spento) uguale alla sfera.
	{
		if (!CurveMPC)
		{
			CurveMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Materials/MPC_Planet.MPC_Planet"));
		}
		UMaterialParameterCollectionInstance* MPI = CurveMPC ? GetWorld()->GetParameterCollectionInstance(CurveMPC) : nullptr;
		const float K = FMath::SmoothStep(80000.f, OrbitIn, (float)CamAlt);
		const float Curve = (float)(K / (2.0 * PlanetRadius(Here)));
		if (MPI && !FMath::IsNearlyEqual(Curve, LastCurve, 1e-12f))
		{
			LastCurve = Curve;
			MPI->SetScalarParameterValue(TEXT("Curve"), Curve);
		}
	}
	const AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	const FVector3d Sun = FVector3d(Sky ? Sky->GetSunDir() : FVector::UpVector).GetSafeNormal();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Look = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Vector() : FVector::ForwardVector;
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);

	// sei sulla nave-casa che viaggia? allora il sistema ti corre intorno
	bool bAboard = false;
	if (Base && PC && PC->GetPawn())
	{
		FVector Off;
		bAboard = Base->IsAboard(PC->GetPawn()->GetActorLocation(), Off);
	}
	// (Claude di Simo) anche con la navetta il pianeta ti viene incontro
	AEyeSurvivor* TripMe = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	const AEyeWingShip* Wg = TripMe ? AEyeWingShip::PilotedBy(TripMe) : nullptr;
	const bool bWingGo = Wg && Wg->JumpDone() >= 0.f && InSystem(Here);
	const bool bTrip = bWingGo || (Base && Base->IsVoyage() && bAboard && InSystem(Here));
	const double T = bWingGo ? (double)Wg->JumpDone() : bTrip ? FMath::Clamp((double)(Base->GetWarpTime() / Base->GetWarpLength()), 0.0, 1.0) : 0.0;
	const int32 Target = bWingGo ? Wg->GetJumpTarget() : bTrip ? Base->GetWarpTarget() : Here;
	bVoyage = bTrip && T > 0.02 && T < 0.98;
	if (!bTrip) { TripDir = FVector::ZeroVector; TripOff = FVector3d::ZeroVector; }

	auto HideAll = [this]()
	{
		for (UEyeMesh* M : PlanetBodies) { if (M->IsVisible()) { M->SetVisibility(false); } }
		for (UEyeMesh* M : PlanetHalos) { if (M && M->IsVisible()) { M->SetVisibility(false); } }
		for (UEyeMesh* M : PlanetRings) { if (M && M->IsVisible()) { M->SetVisibility(false); } }
	};

	if (!InSystem(Here))
	{
		// fuori dal sistema (le fasce oltre l'ultimo pianeta): solo stelle e l'Occhio piccolo, lontano
		HideAll();
		EyeScaleNow = 0.3f;
		StarLit = 0.45f;
	}
	else
	{
		const double Days = SystemDays();
		const FVector3d P0 = SystemPos(Here, Days);
		double E = 0.0;
		FVector3d P1 = P0;
		if (Target == EyeBody)
		{
			E = FMath::Sin(PI * T);                                   // si va vicinissimi e si torna indietro
			P1 = P0.GetSafeNormal() * EyeSysRadius() * 2.4;
		}
		else if (InSystem(Target) && Target != Here)
		{
			// (Claude di Manu) quanto manca si accorcia sempre della stessa parte: la partenza strappa via il tuo pianeta, la meta
			// cresce per tutta la seconda meta' del viaggio invece di spuntare nell'ultimo istante
			P1 = SystemPos(Target, Days);
			const double Far = FMath::Max((P1 - P0).Size(), 1.0), Rest = FMath::Clamp(ArriveDistance(Target) * 0.012 / Far, 1e-7, 0.2);
			const double U = T * T * (3.0 - 2.0 * T);
			E = (1.0 - FMath::Pow(Rest, U)) / (1.0 - Rest);
		}
		FVector3d B = P0 + (P1 - P0) * E;
		// (Claude di Simo) UNA LUNA CHE CADE (Terra/EyeMoons): chi ci sta sopra vede il pianeta venirgli addosso
		EyeMoons::FFall Fall;
		EyeMoons::GetFall(this, Fall);
		const double FallK = Fall.Body >= 0 ? FMath::Pow((double)Fall.T, 1.6) : 0.0;
		if (Fall.Body == Here && !bTrip)
		{
			const int32 Pa = MoonParent(Here);
			const FVector3d C = SystemPos(Pa, Days);
			B = C + (B - C).GetSafeNormal() * FMath::Lerp((B - C).Size(), PlanetRadius(Pa) * 1.12, FallK);
		}
		// le due basi: nel sistema e nel cielo (l'Occhio nella direzione del giorno)
		FVector3d S[3], W[3];
		S[0] = (-B).GetSafeNormal();
		S[1] = (FVector3d(0, 0, 1) - S[0] * S[0].Z).GetSafeNormal();
		S[2] = S[1].Cross(S[0]);
		W[0] = Sun;
		W[1] = OrbitNorthWorld(Sun);
		W[2] = W[1].Cross(W[0]);
		// dove sei rispetto al centro del pianeta di sotto (la sua sfera sta sotto la fascia: PlanetCenterX, -raggio)
		// sempre dritto sopra il centro (volando sulla fascia e' la faccia del pianeta che ti scorre sotto)
		FVector3d Off = bFree ? FVector3d(Cam) - FVector3d(FreeCenter) : FVector3d(0.0, 0.0, Cam.Z + PlanetRadius(Here));
		if (Target != EyeBody && InSystem(Target) && Target != Here)
		{
			// si esce DAVANTI alla meta, dalla parte da cui si arriva: cosi' il muso non deve mai girarsi
			FVector3d S1[3];
			S1[0] = (-P1).GetSafeNormal();
			S1[1] = (FVector3d(0, 0, 1) - S1[0] * S1[0].Z).GetSafeNormal();
			S1[2] = S1[1].Cross(S1[0]);
			const FVector3d Off1 = -ToWorld((P1 - P0).GetSafeNormal(), S1, W) * ArriveDistance(Target);
			TripOff = Off1;
			Off = Off + (Off1 - Off) * E;
		}
		CamSys = B + ToSys(Off, S, W);
		const double StarDist = CamSys.Size();
		EyeScaleNow = (float)FMath::Clamp(Planet(0).OrbitRadius / FMath::Max(StarDist, 1.0), 0.2, 2.2);

		// (Claude di Simo) LA LUCE PER LE VELE: la linea fra qui e l'Occhio passa dentro un pianeta o una luna? (sul bordo c'e' penombra)
		{
			const FVector3d HereC = CamSys - ToSys(Off, S, W);
			auto LitAt = [&](const FVector3d& From)
			{
			const double Far = From.Size();
			const FVector3d To = -From / FMath::Max(Far, 1.0);
			double Lit = 1.0;
			for (int32 k = 0; k < Ids.Num(); ++k)
			{
				if (IsMoonGone(k)) { continue; }
				const double R = Ids[k].Y < 0 ? PlanetRadius(Ids[k].X) : MoonRadius(Ids[k].X, Ids[k].Y);
				const FVector3d C = k == Here && !bTrip ? HereC : (Ids[k].Y < 0 ? SystemPos(Ids[k].X, Days) : MoonPos(Ids[k].X, Ids[k].Y, Days));
				const FVector3d V = C - From;
				const double Along = V.Dot(To);
				if (Along <= 0.0 || Along >= Far) { continue; }
				const double Miss = (V - To * Along).Size();
				Lit = FMath::Min(Lit, FMath::SmoothStep(R * 0.985, R * 1.015, Miss));
			}
			return Lit;
			};
			// vicino al suolo conta anche l'ora: di notte l'Occhio dorme (nello spazio non c'e' notte, c'e' l'ombra dei pianeti)
			const float Day = Sky ? FMath::Lerp(FMath::Clamp(Sky->GetDaylight(), 0.f, 1.f), 1.f, FMath::Clamp(A * 1.5f, 0.f, 1.f)) : 1.f;
			StarLit = (float)(LitAt(CamSys) * FMath::Clamp((double)EyeScaleNow, 0.45, 1.8)) * Day;
			static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeVeleTest"));
			static bool bTold = false;
			if (bTell && !bTold && A > 0.9f)
			{
				bTold = true;
				const double R = PlanetRadius(Here);
				UE_LOG(LogTemp, Display, TEXT("EyeVeleTest: davanti al pianeta %.2f, dietro %.2f, sul bordo %.2f, di lato %.2f"), LitAt(HereC + S[0] * R * 1.2), LitAt(HereC - S[0] * R * 1.2), LitAt(HereC - S[0] * R * 1.2 + S[1] * R), LitAt(HereC + S[1] * R * 1.2));
			}
		}

		const bool bShow = A > 0.05f || bOrbitNow || bVoyage;
		float BestAng = 1e9f;
		for (int32 k = 0; k < Ids.Num(); ++k)
		{
			const int32 j = Ids[k].X;
			const int32 m = Ids[k].Y;
			UEyeMesh* Body = PlanetBodies[k];
			UEyeMesh* Halo = m < 0 ? PlanetHalos[j].Get() : nullptr;
			UEyeMesh* Ring = m < 0 ? PlanetRings[j].Get() : nullptr;
			const FPlanetInfo& P = Planet(j);
			FVector3d Q = m < 0 ? SystemPos(j, Days) : MoonPos(j, m, Days);
			double R = m < 0 ? PlanetRadius(j) : MoonRadius(j, m);
			FVector3d V = ToWorld(Q - CamSys, S, W);
			const bool bFalling = k == Fall.Body && k != Here;
			if (bFalling)
			{
				if (Here == j && !bTrip && !bFree)
				{
					// dal pianeta: viene giu' verso il punto dello schianto, sempre piu' grande, e si consuma fino alla misura del cratere
					const double Full = (double)TileOf(j) * VoxelSize;
					FVector3d To = FVector3d(Fall.At) - FVector3d(Cam);
					To.X -= Full * FMath::RoundToDouble(To.X / Full);
					To.Y -= Full * FMath::RoundToDouble(To.Y / Full);
					const double Rend = ImpactRadius * (double)VoxelSize;
					R = FMath::Lerp(R, Rend, FMath::Min(1.0, (double)Fall.T * 1.7));   // (prima che arrivi bassa ha gia' la misura del cratere: se no ci si finisce dentro)
					To.Z += R * 0.6 + 900000.0 * FMath::Pow(1.0 - Fall.T, 1.5);
					const FVector3d From = V.Z > V.Size() * 0.3 ? V : FVector3d(V.X, V.Y, V.Size() * 0.5);   // se e' sotto l'orizzonte spunta comunque
					V = FMath::Lerp(From, To, 1.0 - FMath::Pow(1.0 - Fall.T, 3.0));   // presto sopra il punto, poi giu' dritta
				}
				else
				{
					const FVector3d C = SystemPos(j, Days);
					Q = FMath::Lerp(Q, C + (Q - C).GetSafeNormal() * PlanetRadius(j), FallK);
					V = ToWorld(Q - CamSys, S, W);
				}
			}
			// dalla luna il suo pianeta sta sempre nello stesso posto del cielo (la luna gli mostra sempre la stessa faccia)
			if (IsMoon(Here) && k == MoonParent(Here) && (!bTrip || E < 1.0))
			{
				const FVector3d Fix = FVector3d(EyeMoons::ParentDir());
				V = (Fix * (1.0 - E) + V.GetSafeNormal() * E).GetSafeNormal() * V.Size();
			}
			const double Dist = V.Size();
			// quello sotto di te come sfera solo in orbita o in viaggio (piu' in basso c'e' il mondo a blocchi)
			const bool bHereBody = k == Here;   // (Claude di Simo) i corpi sono in ordine di numero: anche le lune
			// FASE B: il tuo pianeta (fuori dal viaggio) e' una sfera VERA, grande quanto lui, col suo
			// punto piu' alto a quota 0 proprio sotto di te: da terra sta sotto il mondo a blocchi (si
			// vede solo oltre il suolo lontano), salendo il suolo curvo ci si appoggia sopra
			const bool bTrue = bHereBody && !bTrip;
			if (IsMoonGone(k) || (bTrue ? CamAlt < 0.0 : ((!bShow && !bFalling) || Dist < R * 1.001)))
			{
				if (Body->IsVisible()) { Body->SetVisibility(false); }
				if (Halo && Halo->IsVisible()) { Halo->SetVisibility(false); }
				if (Ring && Ring->IsVisible()) { Ring->SetVisibility(false); }
				continue;
			}
			const FVector Dir = FVector(V / Dist);
			if (bTrip && k == Target) { TripDir = Dir; }
			// piu' lontano dell'Occhio E dietro il suo disco: si disegna dietro di lui (che lo copre)
			const double EyeAng = FMath::Atan(EyeAngTan * EyeScaleNow) * 1.15;
			const bool bBehind = Dist > StarDist && FMath::Acos(FMath::Clamp(FVector3d(Dir).Dot(Sun), -1.0, 1.0)) < EyeAng;
			const float DrawD = bTrue ? (float)Dist : (bBehind ? BehindEyeDistance : PlanetDistance);
			const float Radius = bTrue ? (float)R : (float)(DrawD * R / Dist);   // stesso angolo visto da qui
			const FVector At = bTrue ? (bFree ? FreeCenter : FVector(Cam.X, Cam.Y, -R)) : Cam + Dir * DrawD;
			// il pianeta gira sul suo asse inclinato (i giganti piu' in fretta)
			const double Spin = 2.0 * PI * Days * (P.Look == (uint8)EPlanetLook::Bands || P.Look == (uint8)EPlanetLook::Ringed ? 2.4 : 1.0) + k;
			const FQuat Axis(FVector(1, 0, 0), FMath::DegreesToRadians(m < 0 ? P.Tilt : 5.f));
			const FQuat Q0 = Axis * FQuat(FVector(0, 0, 1), (float)Spin);
			auto Frame = [&](const FQuat& Qs)
			{
				const FVector X = FVector(ToWorld(FVector3d(Qs.GetAxisX()), S, W));
				const FVector Y = FVector(ToWorld(FVector3d(Qs.GetAxisY()), S, W));
				const FVector Z = FVector(ToWorld(FVector3d(Qs.GetAxisZ()), S, W));
				return FMatrix(X, Y, Z, FVector::ZeroVector).ToQuat();
			};
			Body->SetVisibility(true);
			FQuat Face = Frame(Q0);
			if (bHereBody)
			{
				// volando sulla fascia la faccia ti scorre sotto (X e Y del mondo = giri sulla sfera)
				const double Rr = PlanetWrapRadius(Here);   // un giro della mappa (8 km) = un giro della sfera
				// nello spazio libero la faccia resta quella di quando sei salito: la sfera e' ferma, sei tu che giri
				const double Fa = bFree ? FreeA : -(Cam.X - PlanetCenterX(Here)) / Rr;
				const double Fb = bFree ? FreeB : FMath::Fmod(Cam.Y / Rr, 2.0 * PI);
				Face = FQuat(FVector(0, 1, 0), (float)Fa) * FQuat(FVector(1, 0, 0), (float)Fb) * Face;
			}
			Body->SetWorldLocationAndRotation(At, Face);
			Body->SetWorldScale3D(FVector(Radius * 2.f / 100.f));
			// la luce: da dove sta l'Occhio rispetto a QUESTO corpo (non dal sole del motore)
			const FVector3d Lw = ToWorld((-Q).GetSafeNormal(), S, W);
			BodyMids[k]->SetVectorParameterValue(TEXT("LightDir"), FLinearColor((float)Lw.X, (float)Lw.Y, (float)Lw.Z, 0.f));
			BodyMids[k]->SetScalarParameterValue(TEXT("LightK"), 1.75f);
			const FVector Pole = FVector(ToWorld(FVector3d(Axis.GetAxisZ()), S, W));
			BodyMids[k]->SetVectorParameterValue(TEXT("Axis"), FLinearColor((float)Pole.X, (float)Pole.Y, (float)Pole.Z, 0.f));
			BodyMids[k]->SetScalarParameterValue(TEXT("RingK"), Ring ? 1.f : 0.f);
			// (Claude di Manu) il pianeta si deve vedere anche dal lato in ombra (prima dallo spazio era una palla blu scura); e da
			// vicino il bordo acceso dell'aria non deve tingere di blu tutto quello che c'e' sotto
			const float Near = bTrue ? 1.f - 0.6f * FMath::SmoothStep(500000.f, 8000000.f, (float)CamAlt) : 0.f;
			BodyMids[k]->SetScalarParameterValue(TEXT("Ambient"), FMath::Lerp(0.09f, 0.5f, Near));
			if (m < 0) { BodyMids[k]->SetVectorParameterValue(TEXT("Atmo"), P.Atmo * FMath::Lerp(1.f, 0.22f, Near)); }
			else
			{
				// (Claude di Simo) le lune non hanno aria: il bordo si accende solo mentre cadono
				BodyMids[k]->SetVectorParameterValue(TEXT("Atmo"), FLinearColor(1.f, 0.32f, 0.07f));
				BodyMids[k]->SetScalarParameterValue(TEXT("AtmoK"), bFalling ? 4.f * Fall.T : 0.f);
			}
			// (Claude di Manu) IL PIANETA VERO: sotto di te la sfera porta la mappa delle strade, dei tetti e del mare in grandezza
			// naturale; allontanandosi si sfuma nella faccia del pianeta
			float MapK = 0.f;
			if (bTrue)
			{
				FLinearColor Avg = FLinearColor::Gray;
				const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
				UTexture2D* Map = VW && CamAlt < 12000000.0 ? EyeGroundMap::Get(VW->GetGen(), k, Avg) : nullptr;
				if (Map)
				{
					MapK = 1.f - 0.75f * FMath::SmoothStep(500000.f, 6000000.f, (float)CamAlt);
					if (!bFree) { MapN = FVector::UpVector; MapX = FVector::ForwardVector; MapY = FVector::RightVector; MapAt = FVector2D(Cam.X, Cam.Y); }
					else if (CamAlt > 6000000.0)
					{
						// lontano (la mappa non si legge piu'): la si riappoggia sotto di te, cosi' scendendo arrivi dove vedi
						FVector Fl;
						FQuat Ro;
						FlatUnder(Cam, Fl, Ro);
						MapN = FVector((FVector3d(Cam) - FVector3d(FreeCenter)).GetSafeNormal());
						MapX = Ro.Inverse().RotateVector(FVector::ForwardVector);
						MapY = Ro.Inverse().RotateVector(FVector::RightVector);
						MapAt = FVector2D(Fl.X, Fl.Y);
					}
					const FVector2D Uv = EyeGroundMap::UV(k, MapAt.X, MapAt.Y);
					BodyMids[k]->SetTextureParameterValue(TEXT("MapTex"), Map);
					BodyMids[k]->SetVectorParameterValue(TEXT("MapAvg"), Avg);
					BodyMids[k]->SetVectorParameterValue(TEXT("MapX"), FLinearColor(MapX.X, MapX.Y, MapX.Z, (float)FMath::Frac(Uv.X)));
					BodyMids[k]->SetVectorParameterValue(TEXT("MapY"), FLinearColor(MapY.X, MapY.Y, MapY.Z, (float)FMath::Frac(Uv.Y)));
					BodyMids[k]->SetVectorParameterValue(TEXT("MapN"), FLinearColor(MapN.X, MapN.Y, MapN.Z, (float)(R / ((double)TileOf(k) * VoxelSize))));
				}
			}
			BodyMids[k]->SetScalarParameterValue(TEXT("MapK"), MapK);
			if (Halo)
			{
				// il guscio d'aria: sempre un poco piu' vicino al pianeta che a te (da dentro non si vedrebbe)
				const float Shell = (float)FMath::Min(1.11, 1.0 + 0.5 * (Dist - R) / R);
				const float Air = (P.Look == (uint8)EPlanetLook::Lava ? 1.5f : 2.4f) * (bTrue ? FMath::SmoothStep(OrbitIn, OrbitIn * 3.f, (float)CamAlt) * (bOrbitNow ? 1.f : 0.f) : 1.f);
				const bool bAir = P.Look != (uint8)EPlanetLook::Moon && Air > 0.01f && Shell > 1.002f;
				if (Halo->IsVisible() != bAir) { Halo->SetVisibility(bAir); }
				if (bAir)
				{
					Halo->SetWorldLocation(At);
					Halo->SetWorldScale3D(FVector(Radius * Shell * 2.f / 100.f));
					HaloMids[j]->SetVectorParameterValue(TEXT("Atmo"), RimColor(j));
					HaloMids[j]->SetVectorParameterValue(TEXT("LightDir"), FLinearColor((float)Lw.X, (float)Lw.Y, (float)Lw.Z, 0.f));
					HaloMids[j]->SetScalarParameterValue(TEXT("Shell"), Shell);
					HaloMids[j]->SetScalarParameterValue(TEXT("Forza"), Air);
				}
			}
			if (Ring)
			{
				const bool bRingOn = !bTrue || bOrbitNow;
				if (Ring->IsVisible() != bRingOn) { Ring->SetVisibility(bRingOn); }
				if (bRingOn)
				{
					const FQuat Rq = Frame(Axis);
					Ring->SetWorldLocationAndRotation(At, Rq);
					Ring->SetWorldScale3D(FVector(Radius * 2.f / 100.f));
					const FVector Ax = Rq.GetAxisX(), Ay = Rq.GetAxisY();
					const FLinearColor Ic = FMath::Lerp(P.Color, FLinearColor(0.85f, 0.76f, 0.62f), 0.6f);
					RingMids[j]->SetScalarParameterValue(TEXT("Raggio"), Radius);
					RingMids[j]->SetVectorParameterValue(TEXT("LightDir"), FLinearColor((float)Lw.X, (float)Lw.Y, (float)Lw.Z, 0.f));
					RingMids[j]->SetVectorParameterValue(TEXT("AsseX"), FLinearColor((float)Ax.X, (float)Ax.Y, (float)Ax.Z, 0.f));
					RingMids[j]->SetVectorParameterValue(TEXT("AsseY"), FLinearColor((float)Ay.X, (float)Ay.Y, (float)Ay.Z, 0.f));
					RingMids[j]->SetVectorParameterValue(TEXT("Colore"), Ic);
				}
			}
			if (bHereBody || (bTrip && k == Target) || (m >= 0 && MoonParent(Here) != j) || k == Fall.Body)
			{
				continue;   // il tuo pianeta, quello dove stai andando e le lune degli altri pianeti: niente segno
			}
			FPlanetMark Mk;
			Mk.Index = k;
			Mk.Dir = Dir;
			Mk.Radius = Radius;
			Mk.Distance = Dist - R;
			Marks.Add(Mk);
			// quello che guardi: il piu' vicino al centro della vista (entro il suo bordo + qualche grado)
			const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Look, Dir), -1.f, 1.f)));
			const float Edge = FMath::RadiansToDegrees(FMath::Atan(Radius / DrawD)) + (m < 0 ? 6.f : 4.f);
			if (Ang < Edge && Ang < BestAng)
			{
				BestAng = Ang;
				AimedPlanet = k;
			}
		}
		// FASE C: il pianeta scelto nel telefono e' la meta del viaggio anche se non lo guardi
		if (AimedPlanet < 0 && !bTrip)
		{
			const int32 Phone = EyePhone::TargetPlanet(this);
			if (Phone >= 0 && Phone != Here && InSystem(Phone) && !IsMoonGone(Phone)) { AimedPlanet = Phone; }
		}
		// l'Occhio stesso si puo' puntare (ma avvicinarsi brucia)
		if (bShow && !bTrip)
		{
			const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Look, FVector(Sun)), -1.f, 1.f)));
			const float Edge = FMath::RadiansToDegrees(FMath::Atan((float)EyeAngTan * EyeScaleNow)) + 3.f;
			if (Ang < Edge && Ang < BestAng)
			{
				AimedPlanet = EyeBody;
			}
		}
	}

	// (Claude di Simo) L'IPERVOLO SCELTO DA SIMO: niente tunnel e stelle ferme, e' il pianeta che ti viene addosso; sulla prua si apre
	// un'onda di luce del colore della fazione, che scorre lungo lo scafo e lascia la scia
	float Tunnel = 0.f;
	if (Wg)
	{
		const float J = Wg->JumpDone();
		Tunnel = J >= 0.f ? FMath::Clamp(J / 0.08f, 0.f, 1.f) * FMath::Clamp((1.f - J) / 0.14f, 0.f, 1.f) : (Wg->IsHyper() ? 0.55f : Wg->GetRouteCharge() * 0.35f);
	}
	else if (Base && Base->IsFlying())
	{
		if (Base->IsWarping())
		{
			const float WT = Base->GetWarpTime(), Len = Base->GetWarpLength();
			Tunnel = FMath::Clamp(WT / 0.4f, 0.f, 1.f) * FMath::Clamp((Len - WT) / 0.8f, 0.f, 1.f);
		}
		else { Tunnel = Base->IsHyper() ? 0.55f : Base->GetWarpCharge() * 0.35f; }
	}
	WarpBlend = FMath::FInterpTo(WarpBlend, Tunnel, Dt, Tunnel > WarpBlend ? 3.5f : 5.f);
	if (Streaks && Streaks->IsVisible()) { Streaks->SetVisibility(false); }
	{
		const bool bIn = Wg || (Base && Base->IsFlying());
		const FVector Fd = Wg ? Wg->GetActorForwardVector() : (bIn ? Base->GetShipForward() : Look);
		UpdateTunnel(Cam, Fd, EyeArt::Main(TripMe ? TripMe->GetFaction() : 0), bTrip, Dt);
	}
	// l'onda di luce lungo lo scafo si vede da fuori: dalla cabina erano righe spezzate davanti agli occhi
	const bool bInside = Wg ? Wg->IsCockpitView() : (Base && Base->IsCockpitView());
	AEyeTerraFX* WFX = AEyeTerraFX::Get(this);
	if (WFX && !bInside && WarpBlend > 0.03f && (Wg || Base))
	{
		const FVector F = Wg ? Wg->GetActorForwardVector() : Base->GetShipForward();
		const FVector C = Wg ? Wg->GetPos() : Base->GetShipCenter();
		const float R = Wg ? 700.f : Base->GetShipRadius();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, F).GetSafeNormal(), Up = FVector::CrossProduct(F, Side);
		const FLinearColor Col = EyeArt::Main(TripMe ? TripMe->GetFaction() : 0);
		const float Life = FMath::Max(Dt, 0.01f) * 1.5f, Now = (float)FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0);
		constexpr int32 Rings = 5, Seg = 20;
		for (int32 k = 0; k < Rings; ++k)
		{
			const float Q = FMath::Frac(Now * 0.9f + float(k) / Rings);
			const float Rad = R * (0.16f + 0.95f * FMath::Sqrt(Q)), K = WarpBlend * FMath::Square(1.f - Q) * FMath::Clamp(Q * 8.f, 0.f, 1.f);
			const FVector At = C + F * R * (1.25f - 2.3f * Q);
			FVector Prev = At + Side * Rad;
			for (int32 s = 1; s <= Seg; ++s)
			{
				const float A = s * 2.f * PI / Seg;
				const FVector P = At + (Side * FMath::Cos(A) + Up * FMath::Sin(A)) * Rad;
				WFX->Beam(Prev, P, Col * (1.7f * K), R * (0.007f + 0.034f * K), Life);
				Prev = P;
			}
		}
		// la scia dietro i motori
		for (int32 s = 0; s < 8; ++s)
		{
			const float A = s * PI / 4.f + 0.3f;
			const FVector P = C - F * R * 0.8f + (Side * FMath::Cos(A) + Up * FMath::Sin(A)) * R * 0.2f;
			WFX->Beam(P, P - F * R * (2.6f + 0.5f * FMath::Sin(Now * 13.f + s * 2.f)) * WarpBlend, Col * (0.9f * WarpBlend), R * 0.018f, Life);
		}
	}
}

// ----------------------------------------------------------------------
// SPAZIO LIBERO: sopra i 2,7 km la sfera del pianeta si ferma nel mondo (com'era in quel momento)
// e ci si vola intorno, anche sotto, come in No Man's Sky. Riscendendo sotto i 2,4 km il punto della
// sfera che hai sotto diventa il suo posto nel mondo a blocchi: tu (e la nave che guidi o su cui
// stai) ci venite portati, girati in modo che "giu'" torni giu'.
// ----------------------------------------------------------------------
bool AEyeTerraSpace::GetFreeOrbit(const UObject* Ctx, FVector& OutCenter, double& OutRadius)
{
	AEyeTerraSpace* S = Get(Ctx);
	if (!S || !S->bFree) { return false; }
	OutCenter = S->FreeCenter;
	OutRadius = S->FreeR;
	return true;
}

float AEyeTerraSpace::AltitudeOf(const UObject* Ctx, const FVector& P)
{
	FVector C;
	double R;
	if (GetFreeOrbit(Ctx, C, R)) { return (float)((FVector3d(P) - FVector3d(C)).Size() - R); }
	return P.Z;
}

namespace
{
	/** G(a,b): la faccia della sfera (come in FlatUnder). */
	FQuat SphereFace(double A, double B) { return FQuat(FVector(0, 1, 0), (float)A) * FQuat(FVector(1, 0, 0), (float)B); }
	/** Un punto della sfera -> il suo posto nel mondo a blocchi, scegliendo la copia della mappa piu' vicina a Near. */
	void SphereToFlat(int32 Here, const FVector& P, const FVector& Near, FVector& OutFlat, FQuat& OutRot)
	{
		const double R = PlanetRadius(Here), Rw = PlanetWrapRadius(Here);
		const FVector3d D = FVector3d(P) - FVector3d(PlanetCenterX(Here), 0.0, -R);
		const FVector M = FVector(D.GetSafeNormal());
		const float SY = FQuat(FVector(0, 1, 0), -1.f).RotateVector(FVector::UpVector).X / FMath::Sin(1.f);
		const float TX = FQuat(FVector(1, 0, 0), -1.f).RotateVector(FVector::UpVector).Y / FMath::Sin(1.f);
		double A = FMath::Asin(FMath::Clamp(M.X / SY, -1.f, 1.f));
		double B = FMath::Atan2(M.Y / TX, M.Z);
		auto Flat = [&](double Aa, double Bb)
		{
			const double Y = (double)WrapAround(FMath::RoundToInt(Bb * Rw / VoxelSize), 0, TileOf(Here)) * VoxelSize;
			return FVector(PlanetCenterX(Here) - Aa * Rw, Y, D.Size() - R);
		};
		const double A2 = A >= 0.0 ? PI - A : -PI - A, B2 = FMath::UnwindRadians(B + PI);
		if (FVector::DotProduct(SphereFace(A2, B2).Inverse().RotateVector(FVector::UpVector), M) > 0.999f
			&& FVector::DistSquared2D(Flat(A2, B2), Near) < FVector::DistSquared2D(Flat(A, B), Near)) { A = A2; B = B2; }
		OutFlat = Flat(A, B);
		OutRot = SphereFace(A, B);
	}
}

int32 AEyeTerraSpace::FreePlanet(const UObject* Ctx)
{
	const AEyeTerraSpace* S = Get(Ctx);
	return S && S->bFree ? S->FreeHere : -1;
}

bool AEyeTerraSpace::Rebase(const UObject* Ctx, int32 From, FVector& P, FQuat& OutTurn)
{
	OutTurn = FQuat::Identity;
	const AEyeTerraSpace* S = Get(Ctx);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!S || !Me) { return false; }
	const int32 To = S->bFree ? S->FreeHere : -1;
	const FVector My = Me->GetActorLocation();
	bool bAny = false;
	if (From >= 0 && To < 0 && InSystem(From))
	{
		// lui e' in orbita, io nel mondo a blocchi: lo vedo in alto, sopra il suo posto
		FVector F; FQuat R;
		SphereToFlat(From, P, My, F, R);
		P = F;
		OutTurn = R;
		bAny = true;
	}
	else if (From < 0 && To >= 0)
	{
		if (PlanetAtWorld(P.X) != To) { return false; }   // su un altro pianeta
		// lui e' nel mondo a blocchi, io in orbita: lo vedo sul suo punto della sfera
		const double Rw = PlanetWrapRadius(To);
		OutTurn = SphereFace(-(P.X - PlanetCenterX(To)) / Rw, FMath::Fmod(P.Y / Rw, 2.0 * PI)).Inverse();
		P = S->FreeCenter + OutTurn.RotateVector(FVector::UpVector) * (S->FreeR + P.Z);
		return true;
	}
	else if (To >= 0) { return false; }
	// la mappa si ripete: la copia piu' vicina a me (uno di qua e uno di la' dal bordo si vedono vicini)
	const int32 Pl = PlanetAtWorld(My.X);
	if (InSystem(Pl) && PlanetAtWorld(P.X) == Pl)
	{
		const double Full = (double)TileOf(Pl) * VoxelSize;
		const double Dx = FMath::RoundToDouble((My.X - P.X) / Full) * Full, Dy = FMath::RoundToDouble((My.Y - P.Y) / Full) * Full;
		if (Dx != 0.0 || Dy != 0.0) { P.X += Dx; P.Y += Dy; bAny = true; }
	}
	return bAny;
}

void AEyeTerraSpace::EnterSphere(int32 Here, double A, double B, const FVector2D& Flat)
{
	FreeHere = Here;
	FreeR = PlanetRadius(Here);
	EntryA = A;
	EntryB = B;
	FreeA = FreeB = FreeY0 = 0.0;
	FreeCenter = FVector(PlanetCenterX(Here), 0.f, (float)-FreeR);
	const FQuat GI = SphereFace(A, B).Inverse();
	bFree = true;
	MapN = GI.RotateVector(FVector::UpVector);
	MapX = GI.RotateVector(FVector::ForwardVector);
	MapY = GI.RotateVector(FVector::RightVector);
	MapAt = Flat;
}

double AEyeTerraSpace::ArriveDistance(int32 Target)
{
	const double R = PlanetRadius(Target);
	return R + FMath::Max(R * 0.3, 700000.0);   // almeno 7 km sopra: le lune sono piccole
}

FVector AEyeTerraSpace::GetDirTo(int32 Index, bool& bBlocked) const
{
	bBlocked = false;
	for (const FPlanetMark& M : Marks)
	{
		if (M.Index != Index) { continue; }
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC && PC->PlayerCameraManager)
		{
			const FVector3d Cam = FVector3d(PC->PlayerCameraManager->GetCameraLocation());
			const int32 Here = bFree ? FreeHere : PlanetAtWorld(Cam.X);
			const double R = bFree ? FreeR : PlanetRadius(Here);
			const FVector3d To = (bFree ? FVector3d(FreeCenter) : FVector3d(Cam.X, Cam.Y, -R)) - Cam;
			const double Along = To.Dot(FVector3d(M.Dir));
			bBlocked = Along > 0.0 && (To - FVector3d(M.Dir) * Along).Size() < R * 0.998;
		}
		return M.Dir;
	}
	return FVector::ZeroVector;
}

FVector AEyeTerraSpace::Arrive(int32 Target, const FVector& From)
{
	// il punto della sfera della meta da cui si arriva, e il suo posto sulla mappa (come in FlatUnder, con la faccia ferma)
	const double Dist = ArriveDistance(Target), Rw = PlanetWrapRadius(Target);
	const FVector M = TripOff.IsNearlyZero() ? FVector::UpVector : FVector(TripOff.GetSafeNormal());
	const float SY = FQuat(FVector(0, 1, 0), -1.f).RotateVector(FVector::UpVector).X / FMath::Sin(1.f);
	const float TX = FQuat(FVector(1, 0, 0), -1.f).RotateVector(FVector::UpVector).Y / FMath::Sin(1.f);
	const double A = FMath::Asin(FMath::Clamp(M.X / SY, -1.f, 1.f)), B = FMath::Atan2(M.Y / TX, M.Z);
	const double Y = (double)WrapAround(FMath::RoundToInt(B * Rw / VoxelSize), 0, TileOf(Target)) * VoxelSize;
	EnterSphere(Target, A, B, FVector2D(PlanetCenterX(Target) - A * Rw, Y));
	bOrbit = true;
	Settle = 3;
	UE_LOG(LogTemp, Display, TEXT("EyeIperguida: fuori davanti al pianeta %d, a %.0f km dal suolo"), Target, (Dist - FreeR) / 100000.0);
	ArrivedFrom = From;
	ArrivedAt = FreeCenter + M * Dist;
	return ArrivedAt;
}

void AEyeTerraSpace::UpdateTunnel(const FVector& Cam, const FVector& Fwd, const FLinearColor& Col, bool bTravel, float Dt)
{
	if (!TunnelMesh)
	{
		UMaterialInterface* Mat = EyeAssets::Material(TEXT("M_Iperguida"));
		if (!Mat) { return; }
		TunnelMesh = NewObject<UEyeMesh>(this);
		TArray<FVector> V, N; TArray<int32> Tr; TArray<FVector2D> UV;
		constexpr int32 Seg = 64, Len = 12;
		for (int32 y = 0; y <= Len; ++y) for (int32 x = 0; x <= Seg; ++x)
		{
			// una botte lunga: stretta davanti e dietro, larga dove stai tu
			const float A = x * 2.f * PI / Seg, Q = (float)y / Len, Rad = FMath::Lerp(9000.f, 30000.f, FMath::Sin(PI * FMath::Clamp(Q * 0.86f + 0.14f, 0.f, 1.f)));
			const FVector D(0.f, FMath::Cos(A), FMath::Sin(A));
			const int32 J = V.Add(D * Rad + FVector(FMath::Lerp(-90000.f, 320000.f, Q), 0.f, 0.f)); N.Add(-D); UV.Add(FVector2D((float)x / Seg, Q));
			if (x && y) { Tr.Append({ J - Seg - 2, J - Seg - 1, J, J - Seg - 2, J, J - 1 }); }
		}
		TunnelMesh->SetupAttachment(RootComponent);
		TunnelMesh->SetAbsolute(true, true, true);
		TunnelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TunnelMesh->SetCastShadow(false);
		TunnelMesh->bNeverDistanceCull = true;
		TunnelMesh->SetVisibleInRayTracing(false);
		TunnelMesh->SetTranslucentSortPriority(4);
		TunnelMesh->RegisterComponent();
		TunnelMesh->CreateMeshSection(0, V, Tr, N, UV, TArray<FColor>(), false);
		TunnelMat = UMaterialInstanceDynamic::Create(Mat, this);
		TunnelMesh->SetMaterial(0, TunnelMat);
	}
	const bool bOn = WarpBlend > 0.01f;
	if (TunnelMesh->IsVisible() != bOn) { TunnelMesh->SetVisibility(bOn); }
	if (!bOn) { TunnelSpeed = 0.f; return; }
	TunnelSpeed = FMath::FInterpTo(TunnelSpeed, bTravel ? 1.f : 0.32f, Dt, 1.8f);
	TunnelRun = FMath::Fmod(TunnelRun + TunnelSpeed * Dt, 1000.f);
	TunnelMesh->SetWorldLocationAndRotation(Cam, Fwd.Rotation());
	TunnelMat->SetVectorParameterValue(TEXT("Colore"), FLinearColor(Col.R, Col.G, Col.B, WarpBlend));
	TunnelMat->SetScalarParameterValue(TEXT("Corsa"), TunnelRun);
	TunnelMat->SetScalarParameterValue(TEXT("Lungo"), TunnelSpeed);   // piu' corre, piu' i fili si allungano
}

void AEyeTerraSpace::FollowSpace(const UObject* Ctx, int32 Space)
{
	AEyeTerraSpace* S = Get(Ctx);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!S || !Me || (S->bFree ? S->FreeHere : -1) == Space) { return; }
	if (Space < 0 || !InSystem(Space)) { S->bFree = false; S->bOrbit = false; }
	else
	{
		FVector F; FQuat R;
		SphereToFlat(Space, Me->GetActorLocation(), FVector(S->MapAt, 0.f), F, R);
		S->EnterSphere(Space, -(F.X - PlanetCenterX(Space)) / PlanetWrapRadius(Space), F.Y / PlanetWrapRadius(Space), FVector2D(F.X, F.Y));
	}
	UE_LOG(LogTemp, Display, TEXT("EyeFreeOrbit: seguo la nave su cui sto (spazio %d)"), Space);
}

void AEyeTerraSpace::UpdateFreeOrbit(const FVector& Cam)
{
	const AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (Base && !Base->IsMine() && Base->IsFlying()) { return; }   // (Claude di Manu) a bordo della nave di un altro: decide lei (FollowSpace)
	const bool bTrip = bWingTrip;   // i viaggi di fazione stanno nel mondo dei pianeti in fila
	// (Claude di Manu) con l'iperguida si resta nello spazio in cui si e': a cambiarlo ci pensa Arrive, alla fine
	const AEyeSurvivor* Fly = GetPlayer();
	const AEyeWingShip* FlyW = Fly ? AEyeWingShip::PilotedBy(Fly) : nullptr;
	if (Settle > 0 || (Base && Base->IsVoyage()) || (FlyW && FlyW->IsJumping())) { return; }
	if (!bFree)
	{
		const int32 Here = PlanetAtWorld(Cam.X);
		if (bTrip || !InSystem(Here) || Cam.Z < OrbitIn + 20000.f) { return; }
		if (const AEyeSurvivor* FP = GetPlayer())
		{
			if (FP->GetActorLocation().Z < OrbitIn) { return; }   // appena rinato a terra: la camera e' ancora su
			// (Manu) appena saltati su un altro pianeta: finche' la camera non e' arrivata anche lei non si sceglie la sfera
			if (FVector::DistSquared(FP->GetActorLocation(), Cam) > FMath::Square(300000.0)) { return; }
		}
		// (Claude di Simo) LO SPAZIO LIBERO E' UGUALE PER TUTTI: la sfera sta sempre nello stesso posto (centro del pianeta
		// in X, Y = 0, sotto di 1 raggio) con la faccia ferma, e chi sale viene portato nel punto della sfera sopra la sua
		// zona della mappa (come quando si scende, all'incontrario). Prima la sfera nasceva sotto la camera di ognuno: in due
		// ognuno aveva il suo spazio e l'altro (e la base spaziale) si vedeva nel posto sbagliato.
		FreeHere = Here;
		FreeR = PlanetRadius(Here);
		const double Rw = PlanetWrapRadius(Here);
		EntryA = -(Cam.X - PlanetCenterX(Here)) / Rw;
		EntryB = FMath::Fmod(Cam.Y / Rw, 2.0 * PI);
		FreeA = 0.0;
		FreeB = 0.0;
		FreeY0 = 0.0;
		FreeCenter = FVector(PlanetCenterX(Here), 0.f, (float)-FreeR);
		const FQuat GI = (FQuat(FVector(0, 1, 0), (float)EntryA) * FQuat(FVector(1, 0, 0), (float)EntryB)).Inverse();
		const FVector N = GI.RotateVector(FVector::UpVector);
		const FVector NewCam = FreeCenter + N * (float)(FreeR + Cam.Z);
		bFree = true;
		MapN = N;
		MapX = GI.RotateVector(FVector::ForwardVector);
		MapY = GI.RotateVector(FVector::RightVector);
		MapAt = FVector2D(Cam.X, Cam.Y);
		ShiftForOrbit(Cam, NewCam, GI);
		UE_LOG(LogTemp, Display, TEXT("EyeFreeOrbit: spazio libero intorno al pianeta %d (raggio %.0f km), salito da a %.2f b %.2f"), Here, FreeR / 100000.0, EntryA, EntryB);
		return;
	}
	const double Alt = (FVector3d(Cam) - FVector3d(FreeCenter)).Size() - FreeR;
	if (bTrip || Alt < OrbitIn - 10000.f)
	{
		LeaveFreeOrbit(Cam);
	}
}

void AEyeTerraSpace::ForgetFreeOrbit(const UObject* Ctx)
{
	if (AEyeTerraSpace* S = Get(Ctx)) { S->bFree = false; UE_LOG(LogTemp, Display, TEXT("EyeFreeOrbit: lasciato (rinascita a terra)")); }
}

bool AEyeTerraSpace::FlatUnder(const FVector& Cam, FVector& OutFlat, FQuat& OutRot) const
{
	const FVector3d D = FVector3d(Cam) - FVector3d(FreeCenter);
	const double Alt = D.Size() - FreeR;
	const FVector N = FVector(D.GetSafeNormal());
	// la faccia di quando sei salito: G(a,b) = giro intorno a Y (a) per giro intorno a X (b)
	auto G = [](double A, double B) { return FQuat(FVector(0, 1, 0), (float)A) * FQuat(FVector(1, 0, 0), (float)B); };
	const FQuat GA = G(FreeA, FreeB);
	const FVector M = GA.Inverse().RotateVector(N);   // il punto sotto di te, sul corpo del pianeta
	// G(a,b)^-1 su = giro X(-b) di giro Y(-a) di su: x = sY sin a, (y, z) = (tX sin b, cos b) cos a
	const float SY = FQuat(FVector(0, 1, 0), -1.f).RotateVector(FVector::UpVector).X / FMath::Sin(1.f);
	const float TX = FQuat(FVector(1, 0, 0), -1.f).RotateVector(FVector::UpVector).Y / FMath::Sin(1.f);
	double A = FMath::Asin(FMath::Clamp(M.X / SY, -1.f, 1.f));
	double B = FMath::Atan2(M.Y / TX, M.Z);
	// ogni punto della sfera e' DUE punti della mappa avvolta: si prende quello piu' vicino a dove eri salito
	{
		auto Dot = [&](double Aa, double Bb) { return FVector::DotProduct(G(Aa, Bb).Inverse().RotateVector(FVector::UpVector), M); };
		auto Wd = [](double D) { return FMath::Abs(FMath::UnwindRadians(D)); };
		const double A2 = A >= 0.0 ? PI - A : -PI - A;
		const double B2 = FMath::UnwindRadians(B + PI);
		if (Dot(A2, B2) > 0.999f && Wd(A2 - EntryA) + Wd(B2 - EntryB) < Wd(A - EntryA) + Wd(B - EntryB)) { A = A2; B = B2; }
	}
	// PIANETI FINITI: la sfera e' la mappa avvolta (a in -90..90 gradi = meta' mappa in X, b un giro = tutta in Y)
	const double Rw = PlanetWrapRadius(FreeHere);
	FVector Flat;
	Flat.X = (float)(PlanetCenterX(FreeHere) - A * Rw);
	double Y = B * Rw;
	Y = (double)WrapAround(FMath::RoundToInt(Y / VoxelSize), 0, TileOf(FreeHere)) * VoxelSize;

	Flat.Y = (float)Y;
	Flat.Z = (float)FMath::Max(Alt, 30000.0);
	OutFlat = Flat;
	const FQuat Rot = G(A, B) * GA.Inverse();
	const float Err = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(G(A, B).Inverse().RotateVector(FVector::UpVector), M), -1.f, 1.f)));

	OutRot = Rot;
	return Err < 5.f;
}

void AEyeTerraSpace::LeaveFreeOrbit(const FVector& Cam)
{
	FVector Flat;
	FQuat Rot;
	FlatUnder(Cam, Flat, Rot);
	// (Claude di Manu) da soli si scende proprio sul punto che si vede sotto (la mappa vera appoggiata sulla sfera).
	// In due resta il posto della sfera: cosi' chi scende insieme arriva insieme.
	if (!EyeNet::IsNet(this))
	{
		const FVector N = FVector((FVector3d(Cam) - FVector3d(FreeCenter)).GetSafeNormal());
		if (FVector::DotProduct(N, MapN) > 0.6f)
		{
			const FVector X = (MapX - N * FVector::DotProduct(MapX, N)).GetSafeNormal();
			const FVector Y = FVector::CrossProduct(N, X);
			Flat.X = (float)(MapAt.X + FVector::DotProduct(N, MapX) * FreeR);
			Flat.Y = (float)(MapAt.Y + FVector::DotProduct(N, MapY) * FreeR);
			const double C0 = PlanetCenterX(FreeHere);
			Flat.X = (float)(C0 + (double)WrapAround(FMath::RoundToInt((Flat.X - C0) / VoxelSize), 0, TileOf(FreeHere)) * VoxelSize);
			Flat.Y = (float)((double)WrapAround(FMath::RoundToInt(Flat.Y / VoxelSize), 0, TileOf(FreeHere)) * VoxelSize);
			Rot = FMatrix(X, Y, N, FVector::ZeroVector).ToQuat().Inverse();
		}
	}
	bFree = false;
	// (Claude di Simo) via la sfera = subito il mondo a blocchi: prima restava spento fino a 2,1 km e scendendo piano (a piedi
	// dalla base spaziale, navetta lenta) il pianeta era invisibile per molti secondi, coi soldati a mezz'aria
	bOrbit = false;
	UE_LOG(LogTemp, Display, TEXT("EyeFreeOrbit: giu' nel mondo a blocchi a X %.1f km Y %.1f km quota %.1f km"), Flat.X / 100000.f, Flat.Y / 100000.f, Flat.Z / 100000.f);
	ShiftForOrbit(Cam, Flat, Rot);
}

void AEyeTerraSpace::ShiftForOrbit(const FVector& Cam, const FVector& NewCam, const FQuat& Rot)
{
	AEyeSurvivor* P = GetPlayer();
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (!P) { return; }
	if (Base && Base->IsFlying())
	{
		FVector Off;
		if (Base->GetPilot() == P || Base->IsAboard(P->GetActorLocation(), Off))
		{
			// (Claude di Simo) la nave-casa la sposta chi la guida (senza pilota: chi ospita); chi ci sta sopra viene con lei
			if (Base->IsMine()) { Base->OrbitShift(Cam, NewCam, Rot); }
			return;
		}
	}
	if (AEyeWingShip* WS = AEyeWingShip::PilotedBy(P))
	{
		WS->OrbitShift(Cam, NewCam, Rot);
		return;
	}
	P->Teleport(NewCam + Rot.RotateVector(P->GetActorLocation() - Cam));
}

// ----------------------------------------------------------------------
// PIANETI FINITI: la mappa e' 8 x 8 km; chi passa il bordo (sul mare) va dall'altra parte, con la nave
// che guida o su cui sta. Il mondo oltre il bordo e' la copia (EyeTerra::WrapVoxel), quindi non si vede il salto.
// ----------------------------------------------------------------------
void AEyeTerraSpace::UpdateWrap()
{
	if (bFree) { return; }
	AEyeSurvivor* P = GetPlayer();
	if (!P || P->IsRemoteCopy()) { return; }
	AEyeTerraBase* Base = AEyeTerraBase::Get(this);
	if (Base && Base->IsVoyage()) { return; }
	FVector At = P->GetActorLocation();
	int32 Who = 0;   // 0 a piedi, 1 nave-casa, 2 la tua nave
	AEyeWingShip* WS = nullptr;
	FVector Off;
	if (Base && Base->IsFlying() && (Base->GetPilot() == P || Base->IsAboard(At, Off)))
	{
		if (!Base->IsMine()) { return; }   // la nave la sposta il suo padrone: tu vieni con lei
		At = Base->GetShipCenter();
		Who = 1;
	}
	else if ((WS = AEyeWingShip::PilotedBy(P)) != nullptr)
	{
		At = WS->GetActorLocation();
		Who = 2;
	}
	const int32 Pl = PlanetAtWorld(At.X);
	if (!InSystem(Pl)) { return; }
	const double Half = (TileOf(Pl) / 2 + 64) * (double)VoxelSize;   // 32 m oltre il bordo: niente avanti e indietro
	const double Full = (double)TileOf(Pl) * VoxelSize;
	const double Lx = At.X - PlanetCenterX(Pl);
	FVector D = FVector::ZeroVector;
	if (Lx > Half) { D.X = -Full; } else if (Lx < -Half) { D.X = Full; }
	if (At.Y > Half) { D.Y = -Full; } else if (At.Y < -Half) { D.Y = Full; }
	if (D.IsZero()) { return; }
	if (Who == 1) { Base->OrbitShift(At, At + D, FQuat::Identity); }
	else if (Who == 2) { WS->OrbitShift(At, At + D, FQuat::Identity); }
	else { P->Teleport(P->GetActorLocation() + D); }
	UE_LOG(LogTemp, Display, TEXT("EyeWrap: passato il bordo del pianeta %d (%s): ora a X %.2f km, Y %.2f km dal centro"), Pl, Who == 1 ? TEXT("nave-casa") : (Who == 2 ? TEXT("nave personale") : TEXT("a piedi")), (At.X + D.X - PlanetCenterX(Pl)) / 100000.0, (At.Y + D.Y) / 100000.0);
}

void AEyeTerraSpace::UpdateWrapTest(float Dt)
{
	// -EyeWrapTest: il bordo visto da vicino (foto), il passaggio a piedi, e che la mappa si ripeta uguale
	WrapTestTime += Dt;
	AEyeSurvivor* P = GetPlayer();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W) { return; }
	const double Half = PlanetTile / 2 * (double)VoxelSize;
	auto Ground = [W](double X, double Y) { return (double)FMath::Max(W->GetGen().Sample(FMath::FloorToInt(X / VoxelSize), FMath::FloorToInt(Y / VoxelSize)).Height, WaterLevel) * VoxelSize; };
	auto Look = [P](const FVector& At)
	{
		const FVector Eye = P->GetActorLocation() + FVector(0, 0, 160.f);
		const FRotator R = (At - Eye).Rotation();
		P->SetView(R.Yaw, R.Pitch);
	};
	if (WrapTestStep == 0 && WrapTestTime > 20.f)
	{
		// la ripetizione: lo stesso punto preso dentro e una mappa piu' in la' (X e Y)
		int32 Same = 0, Tot = 0;
		for (int32 i = 0; i < 40; ++i)
		{
			const int32 X = -7000 + i * 357, Y = -6000 + i * 311;
			const int32 A = W->GetGen().Sample(X, Y).Height;
			Same += (A == W->GetGen().Sample(X + PlanetTile, Y).Height && A == W->GetGen().Sample(X, Y - PlanetTile).Height) ? 1 : 0;
			++Tot;
		}
		int32 SeaEdge = 0;
		for (int32 i = 0; i < 40; ++i) { SeaEdge += W->GetGen().Sample(PlanetTile / 2 - 20, -7800 + i * 400).Height <= WaterLevel ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeWrapTest: mappa ripetuta uguale %d/%d, mare sul bordo %d/40"), Same, Tot, SeaEdge);
		// sulla costa, guardando il bordo (oltre: la costa dall'altra parte)
		const double X = Half - 900.0 * VoxelSize;
		P->Teleport(FVector(X, 0.0, Ground(X, 0.0) + 300.0));
		WrapTestStep = 1;
	}
	else if (WrapTestStep == 1)
	{
		Look(FVector(Half + 900.0 * VoxelSize, 0.0, WaterLevel * VoxelSize));
		if (WrapTestTime > 30.f)
		{
			FScreenshotRequest::RequestScreenshot(TEXT("EyeEdge"), true, false);
			WrapTestStep = 2;
		}
	}
	else if (WrapTestStep == 2 && WrapTestTime > 31.f)
	{
		// oltre il bordo di 40 m, sul mare: deve ritrovarsi dall'altra parte
		P->Teleport(FVector(Half + 4000.0, 1000.0, WaterLevel * VoxelSize + 2500.0));
		WrapTestStep = 3;
	}
	else if (WrapTestStep == 3 && WrapTestTime > 33.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWrapTest: dopo il bordo a X %.2f km (atteso circa -3.96), Y %.2f km"), P->GetActorLocation().X / 100000.f, P->GetActorLocation().Y / 100000.f);
		Look(P->GetActorLocation() + FVector(100000.f, 0.f, -8000.f));
		WrapTestStep = 4;
	}
	else if (WrapTestStep == 4 && WrapTestTime > 40.f)
	{
		FScreenshotRequest::RequestScreenshot(TEXT("EyeEdge2"), true, false);
		WrapTestStep = 5;
	}
	else if (WrapTestStep == 5 && WrapTestTime > 41.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeWrapTest: fine"));
		FGenericPlatformMisc::RequestExit(false);
	}
}

void AEyeTerraSpace::UpdatePlanetTour(float Dt)
{
	// -EyePlanetTour: si salta su ognuno dei 10 pianeti, nel punto che mostra meglio il suo ambiente, e si fa una foto
	WrapTestTime += Dt;
	AEyeSurvivor* P = GetPlayer();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!P || !W || WrapTestTime < 18.f) { return; }
	// -EyeTourOnly=278: solo quei pianeti
	static FString Only = [] { FString S; FParse::Value(FCommandLine::Get(), TEXT("EyeTourOnly="), S); return S; }();
	const int32 Idx = WrapTestStep / 2;
	const int32 Count = Only.IsEmpty() ? SystemCount : Only.Len();
	const int32 Pl = (Idx < Count) ? (Only.IsEmpty() ? Idx : (Only[Idx] - TCHAR('0'))) : SystemCount;
	if (Pl >= SystemCount)
	{
		UE_LOG(LogTemp, Display, TEXT("EyePlanetTour: fine"));
		FGenericPlatformMisc::RequestExit(false);
		return;
	}
	const float T = WrapTestTime - 18.f - Idx * 12.f;
	if (WrapTestStep % 2 == 0 && T >= 0.f)
	{
		// il punto: asciutto e, se c'e', col segno del pianeta (lava, ghiaccio, oro, ossa, coralli...)
		const int32 CX = FMath::RoundToInt(PlanetCenterX(Pl) / VoxelSize);
		FIntPoint Best(CX + 900, 900);
		int32 BestScore = -1;
		for (int32 j = 0; j < 30 && BestScore < 3; ++j)
		for (int32 i = 0; i < 30 && BestScore < 3; ++i)
		{
			const int32 X = CX - 5200 + i * 359 + (Pl == 0 ? 2500 : 0), Y = -5200 + j * 359;
			const FColumnSample S = W->GetGen().Sample(X, Y);
			if (S.Height <= WaterLevel + 2 || S.CityWeight > 0.3f) { continue; }
			int32 Score = 1;
			const uint8 Tp = S.Top;
			if ((Pl == 6 && Tp == Ember) || (Pl == 4 && Tp == Ice) || (Pl == 3 && Tp == HaloGold) || (Pl == 8 && Tp == Bone) || (Pl == 9 && Tp == Coral) || (Pl == 2 && Tp == JellyGlow) || (Pl == 1 && Tp == DarkRock) || (Pl == 5 && Tp == Sand) || (Pl == 7 && Tp == Moss)) { Score = 3; }
			if (Score > BestScore) { BestScore = Score; Best = FIntPoint(X, Y); }
		}
		const FColumnSample S = W->GetGen().Sample(Best.X, Best.Y);
		// un po' indietro e in alto, per vedere il posto (e non caderci dentro se e' lava)
		P->Teleport(FVector((Best.X - 60) * (double)VoxelSize, Best.Y * (double)VoxelSize, (W->GetGen().Sample(Best.X - 60, Best.Y).Height + 3) * (double)VoxelSize));
		TourHealth = P->GetHealth();
		UE_LOG(LogTemp, Display, TEXT("EyePlanetTour: %d %s, punto %d (bioma %d, top %d) tempo: %s"), Pl, *Planet(Pl).Name, BestScore, (int32)S.Biome, (int32)S.Top,
			*EyeClimate::WeatherName(Pl, EyeClimate::Storm(this, Pl)));
		++WrapTestStep;
	}
	else if (WrapTestStep % 2 == 1)
	{
		P->SetView(0.f, (Pl == 2 || Pl == 7 || Pl == 8) ? 12.f : -10.f);   // le meraviglie stanno in alto
		if (T >= 10.f)
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyePlanet%d"), Pl), true, false);
			UE_LOG(LogTemp, Display, TEXT("EyePlanetTour: %d vita %.0f -> %.0f, quota %.0f m"), Pl, TourHealth, P->GetHealth(), P->GetActorLocation().Z / 100.f);
			++WrapTestStep;
		}
	}
}
