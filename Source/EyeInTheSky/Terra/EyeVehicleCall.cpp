// EYE IN THE SKY - (Claude di Simo) chiamare i veicoli: vedi EyeVehicleCall.h
//   -EyeChiamaTest [-EyeFz=n]: apre la ruota, chiama i mezzi uno dopo l'altro e fa le foto Chiama<fazione>_...
#include "Terra/EyeVehicleCall.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace EyeCall
{
	FInfo Info(int32 F, int32 Ride)
	{
		// velocita', corazza e posti veri (EyeVehicleModels, Gunship, Heavy, Boat): se cambiano la', cambiarli qui
		static const FInfo I[3][Num] = {
			{ { TEXT("LA MOLA"), 108.f, 600.f, 2 }, { TEXT("IL TRENO TALPA"), 34.f, 2400.f, 4 }, { TEXT("IL TRITACARNE"), 151.f, 1300.f, 2 }, { TEXT("LA FONDERIA VOLANTE"), 97.f, 9000.f, 4 },
			  { TEXT("LO SQUALO SEGA"), 97.f, 1500.f, 2 }, { TEXT("LA BALENIERA"), 54.f, 9000.f, 4 }, { TEXT("IL PALOMBARO"), 54.f, 2600.f, 2 } },
			{ { TEXT("LA LAPIDE"), 101.f, 600.f, 2 }, { TEXT("L'ALTARE IN CAMMINO"), 27.f, 2600.f, 4 }, { TEXT("IL TRONO ALATO"), 151.f, 1300.f, 2 }, { TEXT("LA BASILICA CELESTE"), 86.f, 9500.f, 4 },
			  { TEXT("LA MANO"), 97.f, 1500.f, 2 }, { TEXT("L'ARCA DALLE CENTO MANI"), 52.f, 9500.f, 4 }, { TEXT("LA MANTA DI VETRATE"), 54.f, 2600.f, 2 } },
			{ { TEXT("LA BLATTA"), 97.f, 650.f, 2 }, { TEXT("IL MILLEPIEDI"), 41.f, 2200.f, 4 }, { TEXT("LA LIBELLULA"), 151.f, 1300.f, 2 }, { TEXT("LA REGINA VOLANTE"), 108.f, 8500.f, 4 },
			  { TEXT("IL PATTINATORE"), 97.f, 1500.f, 2 }, { TEXT("IL GRANCHIO NIDO"), 45.f, 10000.f, 4 }, { TEXT("L'ABISSALE"), 54.f, 2600.f, 2 } } };
		return I[FMath::Clamp(F, 0, 2)][FMath::Clamp(Ride, 0, Num - 1)];
	}
	const TCHAR* RoleName(int32 Ride)
	{
		static const TCHAR* N[Num] = { TEXT("VELOCE"), TEXT("CORAZZATO"), TEXT("ASSALTO AEREO"), TEXT("FORTEZZA VOLANTE"), TEXT("BARCA"), TEXT("NAVE DA GUERRA"), TEXT("SOTTOMARINO") };
		return N[FMath::Clamp(Ride, 0, Num - 1)];
	}
	const TCHAR* Icon(int32 Ride)
	{
		static const TCHAR* P[Num] = {
			TEXT("O-6 4 3.5 O6 4 3.5 M-6 4 L-1 -3 H4 L6 4 M-4 -4 H0 M4 -3 L7 -5"),
			TEXT("M-10 3 H10 L8 8 H-8 Z M-6 3 V-2 H4 V3 M4 0 H11 M-3 -2 V-5 H1 V-2"),
			TEXT("M-10 -7 H8 M-1 -7 V-3 M-6 -3 H3 Q8 -2 7 4 H-3 Q-6 3 -6 -3 M-6 0 H-11 V-4 M-4 8 H7"),
			TEXT("M-11 0 L-4 -4 H6 L11 0 L6 5 H-6 Z M-3 -4 V-8 H3 V-4 M-6 5 V9 M0 5 V9 M6 5 V9"),
			TEXT("M-10 1 H11 L6 6 H-7 Z M-4 1 L-1 -5 H4 M-10 9 Q-7 7 -4 9 Q-1 11 2 9 Q5 7 8 9"),
			TEXT("M-11 2 H11 L8 7 H-8 Z M-6 2 V-3 H5 V2 M-2 -3 V-8 H2 V-3 M5 -1 H10 M-6 -1 H-10"),
			TEXT("M-10 2 Q-10 -3 -3 -3 H4 Q10 -3 10 2 Q10 7 4 7 H-3 Q-10 7 -10 2 Z M-1 -3 V-8 H3 O-5 2 1.3 O0 2 1.3 O5 2 1.3") };
		return P[FMath::Clamp(Ride, 0, Num - 1)];
	}
}

// ----------------------------------------------------------------------
// Chi ospita: il posto e il mezzo
// ----------------------------------------------------------------------
namespace
{
	struct FOwned { float At = -1000.f; TArray<TWeakObjectPtr<AEyeVehicle>> Rides; };
	TMap<TWeakObjectPtr<AEyeSurvivor>, FOwned> GOwned;

	bool HasPeople(const AEyeVehicle* V)
	{
		if (V->HasDriver() || V->IsCarried()) { return true; }
		for (int32 s = 1; s <= V->GetPassengerSeats(); ++s) { if (V->GetPassenger(s)) { return true; } }
		return false;
	}

	/** Sulle colline: un posto un po' in pendenza ma libero (FindGunshipSpot vuole il piano). */
	bool FindRough(const UObject* Ctx, const FVector& Near, float Yaw, FVector& Out)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return false; }
		for (int32 r = 0; r < 5; ++r)
		for (int32 a = 0; a < 10; ++a)
		{
			const FVector C = Near + FRotator(0.f, Yaw + (a & 1 ? -1 : 1) * ((a + 1) / 2) * 36.f, 0.f).Vector() * (1150.f + r * 500.f);
			float Lo = 1e9f, Hi = -1e9f;
			bool bOk = true;
			for (int32 x = -1; x <= 1 && bOk; ++x)
			for (int32 y = -1; y <= 1 && bOk; ++y)
			{
				const FVector Q = C + FVector(x * 300.f, y * 300.f, 0.f);
				if (!W->IsGeneratedAt(Q)) { bOk = false; break; }
				const float Z = W->GroundZ(Q);
				Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
				bOk = Hi - Lo < 260.f && FMath::Abs(Z - Near.Z) < 900.f;
			}
			for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It && bOk; ++It) { bOk = FVector::Dist2D(It->GetActorLocation(), C) > 900.f; }
			if (bOk) { Out = FVector(C.X, C.Y, Hi + 5.f); return true; }
		}
		return false;
	}
}

uint8 AEyeVehicle::CallFor(AEyeSurvivor* P, int32 Ride, float& OutMeters)
{
	OutMeters = 0.f;
	if (!P || P->IsDead() || !P->HasAuthority() || Ride < 0 || Ride >= EyeCall::Num) { return EyeCall::Dead; }
	UWorld* World = P->GetWorld();
	const float Now = World->GetTimeSeconds();
	for (auto It = GOwned.CreateIterator(); It; ++It)
	{
		if (It.Key().IsValid()) { continue; }
		// il giocatore e' uscito: i suoi mezzi vuoti vanno via con lui
		for (const TWeakObjectPtr<AEyeVehicle>& V : It.Value().Rides) { if (V.IsValid() && !HasPeople(V.Get())) { V->Destroy(); } }
		It.RemoveCurrent();
	}
	FOwned& Own = GOwned.FindOrAdd(P);
	if (Now >= Own.At && Now - Own.At < EyeCall::Wait) { return EyeCall::Early; }
	const int32 F = FMath::Clamp((int32)P->GetFaction(), 0, 2);
	const float Face = P->GetActorRotation().Yaw;
	const FVector Me = P->GetActorLocation(), Fwd = FRotator(0.f, Face, 0.f).Vector();
	const bool bHeavy = Ride == 3 || Ride == 5;
	FVector At = Me;
	float Turn = Face + 90.f;
	if (EyeCall::IsSea(Ride))
	{
		const float Deep = bHeavy ? 480.f : (Ride == 6 ? 420.f : 160.f), Near = bHeavy ? 1900.f : 700.f;
		if (!FindSea(P, Me, Near, 6000.f, Deep, true, At, Turn) && !FindSea(P, Me, Near, 12000.f, Deep, false, At, Turn)) { return EyeCall::NoSea; }
	}
	else
	{
		// davanti a te, ma mai addosso: 11 metri almeno (le fortezze 22)
		bool bFound = false;
		const float Clear = bHeavy ? 2200.f : 1100.f;
		for (const float A : { 0.f, 35.f, -35.f, 80.f, -80.f, 140.f, -140.f })
		{
			if (FindGunshipSpot(P, Me + FRotator(0.f, Face + A, 0.f).Vector() * Clear * 1.3f, At, bHeavy) && FVector::Dist2D(At, Me) >= Clear) { bFound = true; break; }
		}
		if (!bFound && (bHeavy || !FindRough(P, Me, Face, At))) { return EyeCall::NoRoom; }
	}
	if (EyeCityShield::Over(P, At, F)) { return EyeCall::Shield; }
	AEyeVehicle* V = nullptr;
	switch (Ride)
	{
	case 0: V = Spawn(World, EEyeVehicleKind::Jeep, At, Turn); break;
	case 1: V = Spawn(World, EEyeVehicleKind::Tank, At, Turn); break;
	case 2: V = SpawnGunship(World, F, At, Turn); break;
	case 3: V = SpawnGunship(World, F, At, Turn, true); break;
	case 4: V = SpawnNaval(World, EEyeVehicleKind::Boat, F, At, Turn); break;
	case 5: V = SpawnNaval(World, EEyeVehicleKind::Boat, F, At, Turn, true); break;
	default: V = SpawnNaval(World, EEyeVehicleKind::Sub, F, At, Turn); break;
	}
	if (!V) { return EyeCall::NoRoom; }
	if (V->IsLand()) { V->SetFactionLook(F); }   // la fazione di chi chiama, non di chi ospita
	V->Arrive = (uint8)(F + 1);
	V->SetNetCullDistanceSquared(FMath::Square(90000.f));
	V->ForceNetUpdate();
	// quello di prima va via, se e' vuoto
	for (const TWeakObjectPtr<AEyeVehicle>& O : Own.Rides) { if (O.IsValid() && !HasPeople(O.Get())) { O->Destroy(); } }
	Own.Rides.RemoveAll([](const TWeakObjectPtr<AEyeVehicle>& O) { return !O.IsValid() || O->IsActorBeingDestroyed(); });
	Own.Rides.Add(V);
	Own.At = Now;
	OutMeters = FVector::Dist2D(V->GetActorLocation(), Me) / 100.f;
	UE_LOG(LogTemp, Display, TEXT("EyeChiama: %s per %s (fazione %d) a %.0f m"), V->GetKindName(), *P->GetName(), F, OutMeters);
	return EyeCall::Ok;
}

void AEyeTerraController::Server_CallVehicle_Implementation(uint8 Ride)
{
	float M = 0.f;
	const uint8 Code = AEyeVehicle::CallFor(Cast<AEyeSurvivor>(GetPawn()), Ride, M);
	Client_VehicleCalled(Ride, Code, M);
}

void AEyeTerraController::Client_VehicleCalled_Implementation(uint8 Ride, uint8 Code, float Meters)
{
	if (AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn())) { P->VehicleCalled(Ride, Code, Meters); }
}

void AEyeSurvivor::VehicleCalled(int32 Ride, uint8 Code, float Meters)
{
	const TCHAR* Name = EyeCall::Info(Faction, Ride).Name;
	switch (Code)
	{
	case EyeCall::Ok:
		CarReadyAt = GetWorld()->GetTimeSeconds() + EyeCall::Wait;
		ShowMessage(FString::Printf(TEXT("%s ARRIVA A %.0f m DA TE"), Name, Meters), 3.f);
		break;
	case EyeCall::Early: ShowMessage(TEXT("UN MEZZO E' APPENA ARRIVATO: ASPETTA QUALCHE SECONDO"), 2.f); break;
	case EyeCall::NoSea: ShowMessage(FString::Printf(TEXT("%s: CHIAMALO VICINO ALL'ACQUA PROFONDA"), Name), 3.f); break;
	case EyeCall::NoRoom: ShowMessage(FString::Printf(TEXT("%s: QUI NON C'E' SPAZIO, VAI ALL'APERTO"), Name), 3.f); break;
	case EyeCall::Shield: ShowMessage(TEXT("LO SCUDO DELLA CITTA' NON FA SCENDERE I MEZZI: ROMPETE IL NUCLEO SUL BORDO"), 3.5f); break;
	default: break;
	}
}

float AEyeSurvivor::GetCarWait() const { return FMath::Max(0.f, CarReadyAt - GetWorld()->GetTimeSeconds()); }

void AEyeSurvivor::CallVehicle(int32 Ride)
{
	if (GetCarWait() > 0.f) { ShowMessage(FString::Printf(TEXT("PROSSIMO MEZZO FRA %.0f S"), FMath::CeilToFloat(GetCarWait())), 2.f); return; }
	if (AEyeTerraController* PC = Cast<AEyeTerraController>(GetController())) { PC->Server_CallVehicle((uint8)Ride); }
}

// ----------------------------------------------------------------------
// L'ARRIVO, su tutti i computer. Seguaci: calato con le catene. Fedeli: si compone pezzo per pezzo. Fnord: esce da un uovo.
// ----------------------------------------------------------------------
bool AEyeVehicle::TickArrive(float Dt)
{
	if (Arrive == 0 && ArriveT < 0.f) { return false; }
	if (!bBuilt) { return false; }
	const int32 F = FMath::Clamp((int32)(Arrive ? Arrive : ArriveWas) - 1, 0, 2);
	const FVector At = HasAuthority() || Net.Pos.IsZero() ? Pos : FVector(Net.Pos);
	const FRotator Face(0.f, HasAuthority() ? Yaw : Net.Yaw, 0.f);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	const float R = FMath::Max(HalfLen, 200.f);
	if (ArriveT < 0.f)
	{
		ArriveT = 0.f; ArriveWas = Arrive;
		if (IsLand() && !Rig) { SetFactionLook(MechFaction); }   // chi e' entrato: subito il modello giusto
		SetActorTickInterval(0.f);
		if (F == 0)
		{
			// l'argano volante e le quattro catene (corte: niente fili fino al cielo)
			ArriveRig = NewObject<USceneComponent>(this);
			ArriveRig->SetupAttachment(GetRootComponent());
			ArriveRig->RegisterComponent();
			const FVector Winch(0.f, 0.f, R * 1.1f + 700.f);
			Box(ArriveRig, Winch, FVector(260.f, 180.f, 80.f), FLinearColor(0.09f, 0.05f, 0.035f), 0.5f, 0.7f, 0.f)->RegisterComponent();
			Box(ArriveRig, Winch + FVector(0.f, 0.f, 60.f), FVector(120.f, 320.f, 36.f), FLinearColor(0.05f, 0.05f, 0.055f), 0.5f, 0.8f, 0.f)->RegisterComponent();
			for (int32 i = 0; i < 4; ++i)
			{
				const FVector C((i & 1 ? 1.f : -1.f) * HalfLen * 0.6f, (i & 2 ? 1.f : -1.f) * HalfWid * 0.7f, FMath::Min(BodyTop(), 700.f) * 0.7f);
				const FVector D = Winch - C;
				const int32 Links = 9;
				for (int32 k = 0; k < Links; ++k)
				{
					UStaticMeshComponent* L = Box(ArriveRig, C + D * ((k + 0.5f) / Links), FVector(D.Size() / Links * 0.92f, 26.f, 8.f), FLinearColor(0.2f, 0.18f, 0.16f), 0.4f, 0.85f, 0.f);
					L->SetRelativeRotation(FRotationMatrix::MakeFromX(D).ToQuat() * FQuat(FVector(1.f, 0.f, 0.f), k & 1 ? HALF_PI : 0.f));
					L->RegisterComponent();
				}
			}
		}
		if (F == 1)
		{
			for (const EyeRobot::FPart& P : Robot.Parts) { ArriveScale.Add(P.C ? P.C->GetRelativeScale3D() : FVector::OneVector); if (P.C) { P.C->SetRelativeScale3D(FVector(0.001f)); } }
			if (S) { S->Play(TEXT("celestial_charge"), At, 1.f, 1.1f, 12000.f); }
		}
		if (F == 2)
		{
			if (UStaticMesh* Egg = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_MENU_Uovo.SM_MENU_Uovo")))
			{
				ArriveEgg = NewObject<UStaticMeshComponent>(this);
				ArriveEgg->SetupAttachment(GetRootComponent());
				ArriveEgg->SetAbsolute(true, true, true);
				ArriveEgg->SetStaticMesh(Egg);
				ArriveEgg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				ArriveEgg->RegisterComponent();
			}
			if (S) { S->Play(TEXT("arm_uovo"), At, 1.f, 0.6f, 9000.f); }
		}
	}
	const float T0 = ArriveT;
	ArriveT += Dt;
	const float K = FMath::Clamp(ArriveT / EyeCall::ArriveLen, 0.f, 1.f);
	FVector Off = FVector::ZeroVector;
	if (F == 0)
	{
		const float Fall = FMath::Clamp(ArriveT / (EyeCall::ArriveLen - 0.4f), 0.f, 1.f);
		Off.Z = 4200.f * FMath::Square(1.f - Fall);
		Off.X = 26.f * FMath::Sin(ArriveT * 3.f) * (1.f - Fall);
		// posato: le catene si sganciano e l'argano se ne va in su
		if (ArriveRig && K >= 0.86f) { ArriveRig->SetRelativeLocation(FVector(0.f, 0.f, (K - 0.86f) * 30000.f)); }
		const float Land = EyeCall::ArriveLen - 0.4f;
		if (T0 < Land && ArriveT >= Land)
		{
			if (FX)
			{
				for (int32 i = 0; i < 10; ++i) { FX->Smoke(At + FRotator(0.f, i * 36.f, 0.f).Vector() * R * 0.8f + FVector(0, 0, 30.f), 1, 70.f, FLinearColor(0.35f, 0.32f, 0.28f), 1.6f, 40.f); }
				FX->Sparks(At + FVector(0, 0, 40.f), FVector::UpVector, 24, FLinearColor(1.f, 0.55f, 0.2f), 900.f);
			}
			if (S) { S->Play(TEXT("impact_metal"), At, 1.f, 0.55f, 12000.f); S->Play(TEXT("land"), At, 1.f, 0.6f, 9000.f); }
		}
	}
	else if (F == 1)
	{
		const int32 N = ArriveScale.Num();
		for (int32 i = 0; i < N && i < Robot.Parts.Num(); ++i)
		{
			USceneComponent* C = Robot.Parts[i].C;
			if (!C) { continue; }
			const float Start = 0.72f * i / FMath::Max(1, N), Kp = FMath::Clamp((K - Start) / 0.26f, 0.f, 1.f), Was = FMath::Clamp((T0 / EyeCall::ArriveLen - Start) / 0.26f, 0.f, 1.f);
			C->SetRelativeScale3D(ArriveScale[i] * FMath::Max(0.001f, FMath::InterpEaseOut(0.f, 1.f, Kp, 2.5f)));
			if (Was <= 0.f && Kp > 0.f && FX) { FX->LightShards(C->GetComponentLocation(), 5, FLinearColor(1.f, 0.85f, 0.45f), 350.f); }
		}
		if (FX)
		{
			// un alone bianco e oro che gira attorno e si stringe
			const float Rr = R * FMath::Lerp(1.35f, 0.9f, K);
			for (int32 i = 0; i < 4; ++i)
			{
				const float A = ArriveT * 5.f + i * PI * 0.5f + FMath::FRandRange(-0.4f, 0.4f);
				FEyeParticle P;
				P.Pos = At + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, FMath::FRandRange(20.f, FMath::Min(BodyTop(), 900.f)));
				P.Vel = FVector(-FMath::Sin(A), FMath::Cos(A), 0.35f) * 420.f;
				P.Size = FVector(FMath::FRandRange(6.f, 15.f)); P.Life = 0.7f; P.Gravity = 0.f; P.Drag = 0.8f;
				P.Color = i & 1 ? FLinearColor(1.f, 0.96f, 0.85f) : FLinearColor(1.f, 0.72f, 0.25f); P.Emissive = 8.f; P.Flags = EyeFX::Shrink;
				FX->Spawn(P, true);
			}
		}
		if (T0 < EyeCall::ArriveLen * 0.95f && ArriveT >= EyeCall::ArriveLen * 0.95f)
		{
			if (FX) { FX->Flash(At + FVector(0, 0, 200.f), FLinearColor(1.f, 0.88f, 0.6f), 16.f, 1800.f, 0.3f); }
			if (S) { S->Play(TEXT("arm_aureola"), At, 1.f, 0.7f, 9000.f); }
		}
	}
	else
	{
		constexpr float Hatch = 1.7f;
		const float Out = FMath::Clamp((ArriveT - Hatch) / 0.6f, 0.f, 1.f);
		SetActorScale3D(FVector(FMath::Max(0.02f, FMath::InterpEaseOut(0.f, 1.f, Out, 2.f))));
		if (ArriveEgg)
		{
			const FBoxSphereBounds B = ArriveEgg->GetStaticMesh()->GetBounds();
			const float Grow = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(ArriveT / 0.8f, 0.f, 1.f), 2.f), Beat = 1.f + 0.05f * FMath::Sin(ArriveT * ArriveT * 14.f);
			const float Sc = FMath::Min(R * 0.75f, 520.f) / FMath::Max(1.f, float(B.BoxExtent.Z)) * FMath::Max(0.01f, Grow) * Beat;
			ArriveEgg->SetWorldScale3D(FVector(Sc));
			ArriveEgg->SetWorldLocationAndRotation(At - FVector(0.f, 0.f, float(B.Origin.Z - B.BoxExtent.Z) * Sc + 20.f) - FVector(B.Origin.X, B.Origin.Y, 0.f) * Sc, FRotator(4.f * FMath::Sin(ArriveT * 21.f), 0.f, 4.f * FMath::Cos(ArriveT * 17.f)));
			if (T0 < Hatch && ArriveT >= Hatch)
			{
				if (FX)
				{
					const FVector C = At + FVector(0, 0, FMath::Min(R * 0.7f, 450.f));
					FX->Debris(C, FLinearColor(0.2f, 0.32f, 0.08f), 26, FVector(0, 0, 350.f), 850.f, 34.f);
					FX->Debris(C, FLinearColor(0.42f, 0.95f, 0.15f), 22, FVector(0, 0, 450.f), 700.f, 14.f);
				}
				if (S) { S->Play(TEXT("hit_acido"), At, 1.f, 0.6f, 8000.f); S->Play(TEXT("spider_chitter"), At, 1.f, 0.6f, 9000.f); }
				ArriveEgg->DestroyComponent();
				ArriveEgg = nullptr;
			}
		}
		if (FX && ArriveT < 0.8f) { FX->Debris(At + FMath::VRand() * R * 0.3f, FLinearColor(0.13f, 0.1f, 0.07f), 1, FVector(0, 0, 250.f), 200.f, 20.f); }   // la terra che si apre
	}
	SetActorLocationAndRotation(At + Off, Face);
	if (ArriveT < EyeCall::ArriveLen) { return true; }
	// fatto
	for (int32 i = 0; i < ArriveScale.Num() && i < Robot.Parts.Num(); ++i) { if (Robot.Parts[i].C) { Robot.Parts[i].C->SetRelativeScale3D(ArriveScale[i]); } }
	ArriveScale.Empty();
	if (ArriveEgg) { ArriveEgg->DestroyComponent(); ArriveEgg = nullptr; }
	if (ArriveRig)
	{
		TArray<USceneComponent*> Bits;
		ArriveRig->GetChildrenComponents(true, Bits);
		for (USceneComponent* B : Bits) { B->DestroyComponent(); }
		ArriveRig->DestroyComponent();
		ArriveRig = nullptr;
	}
	SetActorScale3D(FVector::OneVector);
	SetActorLocationAndRotation(At, Face);
	if (HasAuthority()) { Arrive = 0; ArriveT = -1.f; }
	else if (Arrive == 0) { ArriveT = -1.f; }
	else { ArriveT = EyeCall::ArriveLen; ArriveDone = true; }
	return false;
}

// ----------------------------------------------------------------------
void AEyeSurvivor::CallTest()
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeChiamaTest")), bSpy = FParse::Param(FCommandLine::Get(), TEXT("EyeChiamaSpia"));
	const float Tm = GetWorld()->GetTimeSeconds();
	if (bSpy && !bRemote)
	{
		// l'altro computer: vede arrivare i mezzi chiamati dall'altro?
		static TMap<TWeakObjectPtr<AEyeVehicle>, int32> Seen;
		static float Next = 0.f;
		if (Tm < Next) { return; }
		Next = Tm + 0.5f;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It)
		{
			if (!It->IsArriving()) { continue; }
			int32& N = Seen.FindOrAdd(*It);
			if (++N > 4) { continue; }
			UE_LOG(LogTemp, Display, TEXT("EyeChiamaSpia: vedo arrivare %s a %.0f m, attimo %d, pezzi %d"), It->GetKindName(), FVector::Dist(It->GetActorLocation(), GetActorLocation()) / 100.f, N, It->DebugParts());
			const FVector To = It->GetActorLocation() - GetActorLocation();
			SetView(To.Rotation().Yaw, FMath::Clamp(float(To.Rotation().Pitch), -10.f, 30.f));
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ChiamaSpia_%d_%d"), It->GetMechFaction(), N), true, false);
		}
		return;
	}
	if (!bOn || bRemote) { return; }
	static int32 Fz = 0, Ride = -1, Sub = 0;
	static float Wait = 22.f, T0 = 0.f;
	static TWeakObjectPtr<AEyeVehicle> V;
	bGodMode = true; Health = 100.f;
	if (V.IsValid() && Ride >= 0 && !GetDriving())
	{
		const FVector To = V->GetActorLocation() + FVector(0, 0, 250.f) - GetActorLocation();
		SetView(To.Rotation().Yaw, FMath::Clamp(float(To.Rotation().Pitch), -10.f, 40.f));
	}
	if (Tm < Wait) { return; }
	auto Foto = [](const FString& N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Chiama%d_%s"), Fz, *N), true, false); };
	if (Ride == -1)
	{
		if (Sub == 0) { FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz); if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(this))) { TS->SetFaction(Fz); } Sub = 1; Wait = Tm + 3.f; return; }
		if (Sub == 1) { bCarWheel = true; CarPick = 2; Sub = 2; Wait = Tm + 0.6f; return; }
		if (Sub == 2) { Foto(TEXT("ruota")); Sub = 3; Wait = Tm + 0.4f; return; }
		bCarWheel = false; Ride = 0; Sub = 0; Wait = Tm + 0.5f;
		return;
	}
	if (Ride >= EyeCall::Num) { UE_LOG(LogTemp, Display, TEXT("EyeChiamaTest: fine")); FGenericPlatformMisc::RequestExit(false); Wait = Tm + 99.f; return; }
	if (Sub == 0)
	{
		CallVehicle(Ride); T0 = Tm; Sub = 1; Wait = Tm + 0.5f;
		return;
	}
	if (Sub == 1)
	{
		V = nullptr;
		int32 Mine = 0;
		for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->IsArriving()) { V = *It; ++Mine; } }
		UE_LOG(LogTemp, Display, TEXT("EyeChiamaTest: %s -> %s, in arrivo %d"), EyeCall::Info(Fz, Ride).Name, V.IsValid() ? V->GetKindName() : TEXT("niente"), Mine);
		if (!V.IsValid()) { ++Ride; Sub = 0; Wait = Tm + (GetCarWait() > 0.f ? GetCarWait() + 0.5f : 0.5f); return; }
		Sub = 2; Wait = Tm + 0.05f;
		return;
	}
	if (Sub < 6) { Foto(FString::Printf(TEXT("%d_%d"), Ride, Sub - 2)); ++Sub; Wait = Tm + (Sub == 6 ? 0.9f : 0.6f); return; }
	if (Sub == 6)
	{
		if (V.IsValid() && V->IsArriving()) { return; }
		if (V.IsValid()) { V->Enter(this); }
		Sub = 7; Wait = Tm + 1.2f;
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeChiamaTest: arrivato %d, salito %d, attesa %.0f s, scala %.2f"), V.IsValid() && !V->IsArriving() ? 1 : 0, GetDriving() && GetDriving() == V.Get() ? 1 : 0, GetCarWait(), V.IsValid() ? V->GetActorScale3D().X : 0.f);
	if (GetDriving()) { GetDriving()->Exit(); }
	V = nullptr;
	++Ride; Sub = 0; Wait = Tm + GetCarWait() + 0.6f;
}
