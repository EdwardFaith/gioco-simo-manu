// EYE IN THE SKY - (Claude di Simo) I VIAGGI NELLO SPAZIO DELLE FAZIONI: vedi EyeFactionTrip.h
//   -EyeViaggioTest -EyeFz=n [-EyeSquadra]: parte, attraversa, arriva su un altro pianeta. Foto Viaggio<f><s>_...
#include "Terra/EyeFactionTrip.h"
#include "Terra/EyeSurvivor.h"
#include "EngineUtils.h"
#include "Terra/EyeTripGate.h"
#include "Terra/EyeTripRide.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeTerraSpace.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	constexpr float Rise = 4.5f, Cross = 4.f, Fall = 5.f, High = 350000.f, CruiseSpeed = 150000.f;
	constexpr float Entry = 150000.f;     // si esce dal portale gia' sotto le nuvole: piu' su si vedrebbe la palla del pianeta da dentro
	constexpr float Timetable = 30.f, GlideFrom = 22000.f;   // il treno parte ogni 30 s; dalla cattedrale ci si lancia da 220 m
	constexpr float GateBig = 5.f;        // il portale e' enorme: si vede arrivare da lontano
	const FLinearColor TripColor[3] = { FLinearColor(1.f, 0.4f, 0.1f), FLinearColor(1.f, 0.82f, 0.35f), FLinearColor(0.4f, 1.f, 0.15f) };
	enum class EMove : uint8 { Still, Spin, Flap, Wave };
}

struct FEyeTrip::FState
{
	bool bOn = false, bSquad = false, bMine = false, bJumped = false;
	float T = 0.f, Ready = 0.f, Turn = 0.f, Down = 0.f, Hang = 0.f, Next = 0.f;
	int32 Crew = 1;
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector, Seat = FVector::ZeroVector, Drift = FVector::ZeroVector, Gate = FVector::ZeroVector, Was = FVector::ZeroVector;
	TWeakObjectPtr<AEyeSurvivor> Lead;
	TWeakObjectPtr<ACameraActor> Cam;
	TWeakObjectPtr<AEyeTripRide> Ride;
	bool bAboard = false, bRidden = false, bDue = false;
	float RideT = 0.f, Pend = 0.f;
	FVector PendTo = FVector::ZeroVector;
	int32 Car = -1, Place = 0;
	struct FPiece { TWeakObjectPtr<UStaticMeshComponent> C; FVector At; FRotator Rot; FVector Size; EMove Move; float Phase; bool bGate; };
	TArray<FPiece> Pieces;
};

FEyeTrip::FState& FEyeTrip::State(const AEyeSurvivor* S)
{
	static TMap<TWeakObjectPtr<const AEyeSurvivor>, TSharedPtr<FState>> All;
	if (All.Num() > 80) { for (auto It = All.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { It.RemoveCurrent(); } } }
	TSharedPtr<FState>& P = All.FindOrAdd(S);
	if (!P) { P = MakeShared<FState>(); }
	return *P;
}

const TCHAR* FEyeTrip::Name(int32 Faction, bool bSquad)
{
	static const TCHAR* const N[3][2] = { { TEXT("CACCIA E ANELLO DI SALTO"), TEXT("TRENO ORBITALE") }, { TEXT("ALI E AUREOLA"), TEXT("CATTEDRALE VOLANTE") }, { TEXT("UOVO DALL'ALVEARE"), TEXT("VERME STELLARE") } };
	return N[FMath::Clamp(Faction, 0, 2)][bSquad ? 1 : 0];
}

bool FEyeTrip::Allowed(const AEyeSurvivor* S)
{
	static const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("EyeViaggioTest"));
	return S && (bForce || EyeFrontline::On(S));
}

bool FEyeTrip::Busy(const AEyeSurvivor* S) { return S && State(S).bOn; }
float FEyeTrip::Cooldown(const AEyeSurvivor* S) { return FMath::Max(0.f, State(S).Ready); }

bool FEyeTrip::Start(AEyeSurvivor* S, const FVector& To, bool bSquad)
{
	if (!S || S->bRemote) { return false; }
	FState& X = State(S);
	auto No = [S](const FString& Why) { S->ShowMessage(Why, 2.f, true); UE_LOG(LogTemp, Display, TEXT("EyeViaggio: non parte: %s"), *Why); return false; };
	if (!Allowed(S)) { return No(TEXT("QUI SI VIAGGIA CON LA NAVE")); }
	if (S->bDead || X.bOn) { return false; }
	const int32 F = FMath::Clamp((int32)S->GetFaction(), 0, 2);
	if (S->Driving.IsValid() && !(F == 0 && bSquad)) { return No(TEXT("SCENDI DAL VEICOLO PER PARTIRE")); }
	const bool bRing = !bSquad && AEyeTripGate::Near(S, AEyeTripGate::Ring);
	if (F == 2 && !bSquad && EyeFrontline::On(S) && !bRing && !EyeFrontline::InOwnCamp(S) && !AEyeTripGate::Near(S, AEyeTripGate::Nest)) { return No(TEXT("L'UOVO PARTE SOLO DA UN NIDO O DAL CAMPO BASE")); }
	if (F == 0 && bSquad && X.Pend > 0.f) { X.Pend = 0.f; return No(TEXT("TRENO: PARTENZA ANNULLATA")); }
	if (X.Ready > (bRing ? Wait - 8.f : 0.f)) { return No(FString::Printf(TEXT("PRONTO FRA %.0f S"), X.Ready)); }
	if (AEyeTerraSpace::SpaceAlpha(S) > 0.2f) { return No(TEXT("SI PARTE DA TERRA")); }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	const FVector Feet = S->GetActorLocation();
	FIntVector V; FVector H, N; float D = 3000.f;
	if (W && W->Raycast(Feet + FVector(0.f, 0.f, 150.f), FVector::UpVector, 3000.f, V, H, N, D)) { return No(TEXT("SERVE IL CIELO APERTO SOPRA DI TE")); }
	if (F == 0 && bSquad && !X.bDue)
	{
		// il treno ha i suoi orari
		X.Pend = Timetable - FMath::Fmod(S->GetWorld()->GetTimeSeconds(), Timetable);
		if (X.Pend < 6.f) { X.Pend += Timetable; }
		X.PendTo = To;
		S->ShowMessage(FString::Printf(TEXT("IL TRENO PARTE FRA %.0f S: LA SQUADRA RESTI ENTRO 18 METRI"), X.Pend), 3.f, true);
		return true;
	}
	const int32 Car = Unseat(S);
	Begin(S, Feet, To, bSquad, nullptr, S->Yaw);
	X.Car = Car;
	TArray<FVector> E;
	E.Add(To); E.Add(Feet); E.Add(Feet + FRotator(0.f, S->Yaw, 0.f).Vector() * 1000.f);
	S->SendShot((uint8)(Net + (bSquad ? 1 : 0)), Feet, E);
	S->ShowMessage(Name(S->GetFaction(), bSquad), 2.f, true);
	return true;
}

void FEyeTrip::Heard(AEyeSurvivor* S, const FEyeNetShot& Shot)
{
	if (!S || Shot.Ends.Num() < 3 || State(S).bOn) { return; }
	const bool bSquad = Shot.Gun == Net + 1;
	const FVector To = Shot.Ends[0], From = Shot.Ends[1];
	const float Turn = (FVector(Shot.Ends[2]) - From).Rotation().Yaw;
	Begin(S, From, To, bSquad, nullptr, Turn);
	// la squadra: chi gioca qui, se e' della stessa fazione ed e' vicino, sale anche lui
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(S);
	if (bSquad && Me && Me != S && Allowed(Me) && !Me->bDead && (S->GetFaction() == 0 || !Me->Driving.IsValid()) && !State(Me).bOn && Me->GetFaction() == S->GetFaction() && FVector::Dist(Me->GetActorLocation(), From) < 1800.f)
	{
		const int32 Car = Unseat(Me);
		Begin(Me, From, To, true, S, Turn);
		State(Me).Car = Car;
		Me->ShowMessage(FString::Printf(TEXT("%s: PARTI CON LA SQUADRA"), Name(Me->GetFaction(), true)), 2.f, true);
	}
}

void FEyeTrip::Begin(AEyeSurvivor* S, const FVector& From, const FVector& To, bool bSquad, AEyeSurvivor* Lead, float Turn)
{
	FState& X = State(S);
	const float Keep = X.Ready;
	X = FState();
	X.Ready = Keep;
	X.bOn = true; X.bSquad = bSquad; X.bMine = !S->bRemote; X.From = From; X.To = To; X.Turn = Turn; X.Lead = Lead;
	TArray<AEyeSurvivor*> Men;
	EyeNet::Survivors(S, Men);
	int32 Seat = 0;
	for (AEyeSurvivor* O : Men) { if (O && O != S && O->GetFaction() == S->GetFaction() && FVector::Dist(O->GetActorLocation(), From) < 1800.f) { ++X.Crew; if (Lead && O->GetUniqueID() < S->GetUniqueID()) { ++Seat; } } }
	X.Place = Lead ? Seat + 1 : 0;
	if (S->GetFaction() == 1 && !bSquad) { AEyeTripGate::Place(S, AEyeTripGate::Halo, From, Turn, X.bMine, To, 1.f + 0.25f * FMath::Min(X.Crew - 1, 6)); }
	if (Lead) { X.Seat = FVector(-170.f - 110.f * (Seat / 2), Seat % 2 ? 90.f : -90.f, 0.f); }
	else { Build(S, X); }
	if (X.bMine)
	{
		if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(S)) { Sp->SetWingTrip(true); }   // niente orbita libera: si resta nel mondo dei pianeti in fila
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		ACameraActor* Cam = S->GetWorld()->SpawnActor<ACameraActor>(S->Camera->GetComponentLocation(), S->Camera->GetComponentRotation(), SP);
		APlayerController* PC = Cast<APlayerController>(S->GetController());
		if (Cam && PC) { Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(95.f); PC->SetViewTargetWithBlend(Cam, 0.5f); X.Cam = Cam; }
		S->ShieldTime = FMath::Max(S->ShieldTime, 16.f);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(S)) { static const TCHAR* const Go[3] = { TEXT("explosion_far"), TEXT("arm_tromba"), TEXT("arm_uovo") }; Sfx->PlayFar(Go[FMath::Clamp(S->GetFaction(), 0, 2)], From, 1.f, 0.6f, 60000.f); }
	UE_LOG(LogTemp, Display, TEXT("EyeViaggio: fazione %d, squadra %d, dal pianeta %d al %d, a bordo %d"), S->GetFaction(), bSquad ? 1 : 0, EyeTerra::PlanetAtWorld(From.X), EyeTerra::PlanetAtWorld(To.X), X.Crew);
}

/** Il mezzo: i pezzi stanno attorno ai piedi di chi parte (X avanti). bGate: il portale, fermo nello spazio. */
void FEyeTrip::Build(AEyeSurvivor* S, FState& T)
{
	auto Add = [&](const TCHAR* N, const FVector& At, const FRotator& R = FRotator::ZeroRotator, const FVector& Size = FVector::OneVector, EMove M = EMove::Still, float Ph = 0.f, bool bGate = false)
	{
		UStaticMesh* SM = EyeAssets::CloseBody(N);
		if (!SM) { return; }
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(S);
		C->SetStaticMesh(SM); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetWorldScale3D(bGate ? Size * GateBig : Size); C->SetWorldLocation(S->GetActorLocation() + At); C->RegisterComponent();
		if (bGate) { C->SetVisibility(false); }
		T.Pieces.Add({ C, At, R, Size, M, Ph, bGate });
	};
	const int32 F = FMath::Clamp(S->GetFaction(), 0, 2);
	const float Wide = 1.f + 0.25f * FMath::Min(T.Crew - 1, 6);
	if (F == 0)
	{
		if (!T.bSquad)
		{
			// il caccia: ci si sta in piedi sul dorso, agganciati
			Add(TEXT("NAV_R_Navetta"), FVector(0.f, 0.f, -210.f));
			for (int32 s = -1; s <= 1; s += 2) { Add(TEXT("COS_R_Motore"), FVector(-420.f, s * 190.f, -90.f), FRotator(0.f, 180.f, 0.f), FVector(1.6f)); }
		}
		else
		{
			// (Simo: "tienile piu' vicine e compatte") il vagone e' lungo 351: uno ogni 340, e il treno resta un corpo solo
			Add(TEXT("MZ_R2_Motrice"), FVector(588.f, 0.f, -290.f)); Add(TEXT("MZ_R2_Trivella"), FVector(834.f, 0.f, -162.f), FRotator::ZeroRotator, FVector::OneVector, EMove::Spin, 0.f);
			for (int32 i = 0; i < 6; ++i) { Add(TEXT("MZ_R2_Vagone"), FVector(160.f - 340.f * i, 0.f, -290.f)); }
			for (int32 i = 0; i < 6; ++i) { Add(TEXT("MZ_R2_Vagone"), FVector(330.f - 340.f * i, 0.f, -272.f), FRotator::ZeroRotator, FVector(0.3f, 0.86f, 0.86f)); }   // il mantice fra un vagone e l'altro
			for (int32 i = 0; i < 6; ++i) { if (i != 1) { Add(TEXT("MZ_R2_Torre"), FVector(160.f - 340.f * i, 0.f, -85.f), FRotator(0.f, i % 2 ? 90.f : -90.f, 0.f)); } }
		}
		// l'anello militare: motori in cerchio
		for (int32 i = 0; i < 18; ++i) { const float A = 2.f * PI * i / 18.f; Add(TEXT("COS_R_Motore"), FVector(0.f, FMath::Cos(A), FMath::Sin(A)) * 2300.f, FRotationMatrix::MakeFromX(FVector(0.f, -FMath::Cos(A), -FMath::Sin(A))).Rotator(), FVector(6.f), EMove::Still, 0.f, true); }
	}
	else if (F == 1)
	{
		if (!T.bSquad) { for (int32 k = 0; k < 6; ++k) { const float Sd = k % 2 ? -1.f : 1.f; Add(TEXT("FA_Ala"), FVector(-18.f, Sd * 14.f, 130.f + 26.f * (k / 2)), FRotator(-14.f + 22.f * (k / 2), Sd * 10.f, 0.f), FVector(2.3f, Sd * 2.3f, 2.3f) * (1.f - 0.12f * (k / 2)), EMove::Flap, 0.4f * (k / 2)); } }
		else
		{
			const FVector O(0.f, 0.f, -1010.f);
			Add(TEXT("MZ_O4_Navata"), O);
			for (int32 s = -1; s <= 1; s += 2)
			{
				Add(TEXT("MZ_O4_Ala"), O + FVector(330.f, s * 300.f, 520.f), FRotator(0.f, s * 5.7f, 0.f), FVector(1.f, s, 1.f), EMove::Flap, 0.f);
				Add(TEXT("MZ_O4_Ala"), O + FVector(-420.f, s * 300.f, 520.f), FRotator(0.f, s * -6.9f, 0.f), FVector(1.f, s, 1.f), EMove::Flap, 0.7f);
				for (const float Xx : { 720.f, -760.f }) { Add(TEXT("MZ_O4_Campanile"), O + FVector(Xx, s * 330.f, 330.f), FRotator::ZeroRotator, FVector(1.f, s, 1.f)); }
			}
			Add(TEXT("MZ_O4_Rosone"), O + FVector(850.f, 0.f, 760.f), FRotator::ZeroRotator, FVector::OneVector, EMove::Spin, 0.f);
		}
		Add(TEXT("EV_O_Aureola"), FVector::ZeroVector, FRotator::ZeroRotator, FVector(38.f * Wide), EMove::Spin, 0.f, true);
	}
	else if (!T.bSquad)
	{
		Add(TEXT("MENU_Uovo"), FVector(0.f, 0.f, -30.f), FRotator::ZeroRotator, FVector(1.6f), EMove::Wave, 0.f);
		for (int32 i = 0; i < 12; ++i) { const float A = 2.f * PI * i / 12.f; Add(TEXT("QR_GuscioUovaD"), FVector(0.f, FMath::Cos(A), FMath::Sin(A)) * 1500.f, FRotator(0.f, 0.f, 30.f * i), FVector(11.f), EMove::Wave, i * 0.5f, true); }
	}
	else
	{
		// il verme: si viaggia aggrappati dietro la testa
		Add(TEXT("COL_M9_Testa"), FVector(520.f, 0.f, -420.f), FRotator::ZeroRotator, FVector::OneVector, EMove::Wave, 0.f);
		for (int32 i = 0; i < 9; ++i) { Add(TEXT("COL_M9_Anello"), FVector(120.f - 420.f * i, 0.f, -420.f), FRotator::ZeroRotator, FVector(1.f - 0.05f * i), EMove::Wave, 0.5f + i * 0.55f); }
		Add(TEXT("COL_M9_Coda"), FVector(-3660.f, 0.f, -420.f), FRotator::ZeroRotator, FVector(0.6f), EMove::Wave, 5.6f);
		for (int32 i = 0; i < 16; ++i) { const float A = 2.f * PI * i / 16.f; Add(TEXT("COL_M9_Mandibola"), FVector(0.f, FMath::Cos(A), FMath::Sin(A)) * 2300.f, FRotationMatrix::MakeFromX(FVector(0.35f, -FMath::Cos(A), -FMath::Sin(A))).Rotator(), FVector(3.f), EMove::Still, 0.f, true); }
	}
}

void FEyeTrip::Finish(AEyeSurvivor* S, FState& T, bool bArrived)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	const FVector At = S->GetActorLocation();
	const int32 F = FMath::Clamp(S->GetFaction(), 0, 2);
	if (bArrived && !T.Lead.IsValid())
	{
		if (FX)
		{
			FX->Flash(At + FVector(0.f, 0.f, 200.f), TripColor[F], 40.f, 4000.f, 0.5f);
			if (F == 1) { FX->LightShards(At + FVector(0.f, 0.f, 100.f), 60, TripColor[1], 900.f); }
			else { FX->Debris(At, F == 0 ? FLinearColor(0.2f, 0.18f, 0.16f) : FLinearColor(0.2f, 0.3f, 0.08f), 60, FVector(0.f, 0.f, 500.f), 900.f, 22.f); FX->Smoke(At, 12, 120.f, FLinearColor(0.3f, 0.27f, 0.22f), 2.5f, 160.f); }
		}
		if (UEyeSfx* Sfx = UEyeSfx::Get(S)) { Sfx->PlayFar(F == 1 ? TEXT("arm_tromba") : TEXT("explosion_far"), At, 1.f, 0.7f, 60000.f); }
		// l'uovo e il verme sfondano il terreno; dall'uovo escono i soldati
		if (T.bMine && W && F == 2) { W->Detonate(At + FRotator(0.f, T.Turn, 0.f).Vector() * 700.f + FVector(0.f, 0.f, 40.f), T.bSquad ? 620.f : 380.f, 260.f, S); }
		if ((F == 2 || (F == 1 && !T.bSquad)) && S->HasAuthority())
		{
			const APlayerController* Host = S->GetWorld()->GetFirstPlayerController();
			const AEyeSurvivor* Hm = Host ? Cast<AEyeSurvivor>(Host->GetPawn()) : nullptr;
			if (AEyeTerraDirector* Dr = AEyeTerraDirector::Get(S)) { 
				const bool bPals = !Hm || Hm->GetFaction() == F;
				if (F == 2 && T.bSquad) { for (int32 k = 0; k < 3; ++k) { const FVector Out = At + FRotator(0.f, T.Turn + 120.f * k, 0.f).Vector() * 1300.f; Dr->SpawnSquad(F, Out, At, bPals, 3); if (FX) { FX->Debris(Out, FLinearColor(0.2f, 0.16f, 0.1f), 30, FVector(0.f, 0.f, 500.f), 700.f, 24.f); } } }   // le tre uscite del verme
				else { Dr->SpawnSquad(F, At, At, bPals, F == 2 ? 5 : FMath::Min(1 + T.Crew, 6)); }   // l'aureola: piu' si e' a pregare, piu' arrivano
			}
		}
	}
	for (FState::FPiece& P : T.Pieces) { if (P.C.IsValid()) { P.C->DestroyComponent(); } }
	T.Pieces.Reset();
	if (T.bMine)
	{
		if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(S)) { Sp->SetWingTrip(false); }
		if (APlayerController* PC = Cast<APlayerController>(S->GetController())) { PC->SetViewTargetWithBlend(S, 0.35f); }
		if (T.Cam.IsValid()) { T.Cam->SetLifeSpan(1.f); }
		S->Vel = FVector::ZeroVector;
		if (bArrived && T.bSquad && F == 1) { S->DropFrom(); }   // dalla cattedrale ci si lancia
		if (bArrived && !T.bSquad && F != 1 && W)
		{
			// la porta che resta qui: la mette chi arriva, gli altri la ricevono
			const float Yw = FMath::GridSnap(T.Turn, 90.f);
			FVector G = At + FRotator(0.f, Yw, 0.f).Vector() * (F == 0 ? 900.f : -650.f);
			G.X = (FMath::FloorToDouble(G.X / EyeTerra::VoxelSize) + 0.5) * EyeTerra::VoxelSize; G.Y = (FMath::FloorToDouble(G.Y / EyeTerra::VoxelSize) + 0.5) * EyeTerra::VoxelSize;
			G.Z = W->GroundNear(FVector(G.X, G.Y, At.Z), 160.f);
			AEyeTripGate::Place(S, F == 0 ? AEyeTripGate::Ring : AEyeTripGate::Nest, G, Yw, true);
			TArray<FVector> E;
			E.Add(G); E.Add(G + FRotator(0.f, Yw, 0.f).Vector() * 1000.f);
			S->SendShot(AEyeTripGate::NetTake, G, E);
		}
		if (bArrived && T.Car >= 0) { S->CarReadyAt = 0.f; S->CallVehicle(T.Car); }   // il treno scarica il tuo mezzo
		if (bArrived) { const EyeTerra::FPlanetInfo& P = EyeTerra::Planet(EyeTerra::PlanetAtWorld(At.X)); S->ShowMessage(P.Name, 4.f, true); }
		UE_LOG(LogTemp, Display, TEXT("EyeViaggio: fine, arrivato %d sul pianeta %d a %s"), bArrived ? 1 : 0, EyeTerra::PlanetAtWorld(At.X), *At.ToCompactString());
	}
	T.bOn = false; T.Ready = Wait;
}

/** -EyeSeguiTest: la prova in due. Chi entra sta accanto al compagno finche' parte; se resta un'aureola ci cammina dentro. */
static void FollowTest(AEyeSurvivor* S, bool bOn)
{
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSeguiTest"));
	static float Next = 0.f, Last = 0.f;
	static bool bWas = false;
	if (!bTest) { return; }
	const float Now = S->GetWorld()->GetTimeSeconds();
	if (bWas != bOn) { bWas = bOn; UE_LOG(LogTemp, Display, TEXT("EyeSeguiTest: in viaggio %d, a %s"), bOn ? 1 : 0, *S->GetActorLocation().ToCompactString()); if (!bOn) { Last = Now; } }
	if (Last > 0.f && Now > Last + 4.f) { Last = 1e9f; UE_LOG(LogTemp, Display, TEXT("EyeSeguiTest: arrivato, pianeta %d"), EyeTerra::PlanetAtWorld(S->GetActorLocation().X)); FScreenshotRequest::RequestScreenshot(TEXT("Segui_arrivo"), true, false); }
	if (bOn || Last > 0.f || Now < Next) { return; }
	Next = Now + 1.f;
	if (const AEyeTripGate* G = AEyeTripGate::Near(S, AEyeTripGate::Halo, 3000.f)) { UE_LOG(LogTemp, Display, TEXT("EyeSeguiTest: entro nell'aureola")); S->Teleport(G->GetActorLocation() + FVector(40.f, 40.f, 20.f)); return; }
	for (TActorIterator<AEyeSurvivor> It(S->GetWorld()); It; ++It)
	{
		if (*It == S || It->GetFaction() != S->GetFaction()) { continue; }
		const FVector At = It->GetActorLocation();
		if (!FEyeTrip::Busy(*It) && FVector::Dist(At, S->GetActorLocation()) > 500.f && AEyeTerraSpace::SpaceAlpha(*It) < 0.1f) { S->Teleport(At + FVector(0.f, 150.f, 30.f)); }
	}
}

void FEyeTrip::Tick(AEyeSurvivor* S, float Dt)
{
	if (!S || !S->GetWorld()) { return; }
	FState& X = State(S);
	if (!S->bRemote) { Test(S); FollowTest(S, X.bOn); }
	if (!X.bOn)
	{
		X.Ready = FMath::Max(0.f, X.Ready - Dt);
		if (X.Pend > 0.f && !S->bRemote)
		{
			const float Before = X.Pend;
			X.Pend -= Dt;
			if (S->bDead) { X.Pend = 0.f; }
			else if (X.Pend <= 0.f) { X.Pend = 0.f; X.bDue = true; Start(S, X.PendTo, true); X.bDue = false; }
			else if (FMath::FloorToInt(Before / 5.f) != FMath::FloorToInt(X.Pend / 5.f)) { S->ShowMessage(FString::Printf(TEXT("IL TRENO PARTE FRA %.0f S"), FMath::CeilToFloat(X.Pend)), 1.6f, true); }
		}
		return;
	}
	if (S->bDead) { Finish(S, X, false); return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(S);
	AEyeTerraFX* FX = AEyeTerraFX::Get(S);
	const int32 F = FMath::Clamp(S->GetFaction(), 0, 2);
	if (X.bSquad && !X.bRidden && X.T >= Rise && Aboard(S, X, FMath::Min(S->GetWorld()->GetDeltaSeconds(), 1.f))) { return; }   // il tempo vero: uguale per tutti
	X.T += Dt; X.Next -= Dt;
	const FVector Fwd = FRotator(0.f, X.Turn, 0.f).Vector();
	const FVector Top = X.From + FVector(0.f, 0.f, High) + Fwd * (High * 0.35f);
	const FVector Gate = Top + Fwd * (CruiseSpeed * Cross);
	// dove sta, a questo punto del viaggio
	FVector At = S->GetActorLocation();
	float Pitch = 0.f;
	if (X.bMine)
	{
		const bool bHang = X.bJumped;
		if (X.T < Rise)
		{
			const float K = FMath::Max(0.f, X.T - 0.9f) / (Rise - 0.9f), H = K * K * K;
			At = X.From + FVector(0.f, 0.f, 140.f * FMath::SmoothStep(0.f, 0.9f, X.T)) + (Top - X.From) * H;
			Pitch = 62.f * FMath::SmoothStep(0.f, 0.35f, K) * (1.f - FMath::SmoothStep(0.75f, 1.f, K));
		}
		else if (X.T < Rise + Cross) { At = Gate - Fwd * (CruiseSpeed * Cross * FMath::Square(1.f - (X.T - Rise) / Cross)); }   // si rallenta verso il portale
		else
		{
			if (!bHang)
			{
				X.bJumped = true;
				if (FX) { FX->Flash(Gate, TripColor[F], 80.f, 12000.f, 0.4f); }
				S->SetActorLocation(X.To + FVector(0.f, 0.f, Entry));
				if (W) { W->Focus = X.To; }
			}
			// la discesa: si guida coi tasti del movimento; se il mondo di sotto non e' pronto si aspetta in alto
			const FVector Side(-Fwd.Y, Fwd.X, 0.f);
			X.Drift += (Fwd * S->In.Move.X + Side * S->In.Move.Y) * (9000.f * Dt);
			X.Drift = X.Drift.GetClampedToMaxSize(30000.f);
			FVector Spot = X.To + X.Drift;
			if (AEyeSurvivor* L = X.Lead.Get()) { if (EyeTerra::PlanetAtWorld(L->GetActorLocation().X) == EyeTerra::PlanetAtWorld(X.To.X)) { Spot.X = L->GetActorLocation().X; Spot.Y = L->GetActorLocation().Y; } }
			const bool bReady = W && W->IsGeneratedAt(FVector(Spot.X, Spot.Y, W->GroundZ(Spot) + 50.f));
			if (bReady || X.Down < 0.86f || X.Hang > 14.f) { X.Down = FMath::Min(1.f, X.Down + Dt / Fall); } else { X.Hang += Dt; }
			const float Ground = W ? W->GroundZ(Spot) : 0.f, K = X.Down;
			At = FVector(Spot.X, Spot.Y, Ground + (F == 1 && X.bSquad ? GlideFrom : 30.f) + Entry * FMath::Pow(1.f - K, 2.6f));
			Pitch = -58.f * (1.f - FMath::SmoothStep(0.8f, 1.f, K));
			if (K >= 1.f)
			{
				S->Teleport(FVector(Spot.X, Spot.Y, F == 1 && X.bSquad ? Ground + GlideFrom : Ground + 12.f) + FRotator(0.f, X.Turn, 0.f).RotateVector(X.Seat));
				Finish(S, X, true);
				return;
			}
		}
		S->SetActorLocation(At + FRotator(0.f, X.Turn, 0.f).RotateVector(X.Seat));
		S->Vel = FVector::ZeroVector;
		if (W) { W->Focus = S->GetActorLocation(); }
		AEyeSurvivor::Shake(S, At, Dt * (X.T < Rise ? 0.5f : 0.2f), 6000.f);
		// la telecamera gira attorno al mezzo, si guarda col mouse
		if (ACameraActor* Cam = X.Cam.Get())
		{
			const float Far = X.bSquad ? (F == 0 ? 1700.f : F == 1 ? 3600.f : 2900.f) : (F == 0 ? 1300.f : 620.f);
			const FRotator Look(FMath::Clamp(S->Pitch + (X.T < Rise ? 8.f : 0.f), -80.f, 60.f), S->Yaw, 0.f);
			FVector Eye = At + FVector(0.f, 0.f, 120.f) - Look.Vector() * Far;
			if (W && X.T < 1.6f) { Eye.Z = FMath::Max(Eye.Z, float(X.From.Z) + 60.f); }
			Cam->SetActorLocationAndRotation(Eye, Look);
		}
	}
	else
	{
		// un altro giocatore: si segue la sua posizione, che arriva dalla rete
		const FVector Go = At - X.Was;
		Pitch = Go.SizeSquared() > 100.f ? FMath::Clamp(Go.Rotation().Pitch, -65.f, 65.f) : 0.f;
		if (FMath::Abs(Go.X) > 2000000.f) { X.bJumped = true; }
		if (X.T > Rise + Cross + Fall + 16.f || (X.bJumped && X.T > Rise + Cross + 1.f && W && At.Z < W->GroundZ(At) + (F == 1 && X.bSquad ? GlideFrom - 1000.f : 60.f))) { Finish(S, X, true); return; }
	}
	X.Was = At;
	if (X.Lead.IsValid()) { return; }
	// il mezzo e il portale
	const FQuat Body = FRotator(Pitch, X.Turn, 0.f).Quaternion();
	const bool bGateOn = X.T > Rise - 0.6f && !X.bJumped;
	for (FState::FPiece& P : X.Pieces)
	{
		UStaticMeshComponent* C = P.C.Get();
		if (!C) { continue; }
		FVector Loc = P.At;
		FQuat Q = P.Rot.Quaternion();
		if (P.Move == EMove::Spin) { Q = FQuat(FVector::ForwardVector, X.T * (P.bGate ? 0.6f : 7.f)) * Q; }
		else if (P.Move == EMove::Flap) { Q = FQuat(FVector::ForwardVector, FMath::DegreesToRadians((P.Size.Y < 0.f ? 1.f : -1.f) * 24.f * FMath::Sin(X.T * 5.f - P.Phase))) * Q; }
		else if (P.Move == EMove::Wave) { Loc += FVector(0.f, 24.f * FMath::Sin(X.T * 2.4f - P.Phase), 34.f * FMath::Sin(X.T * 3.1f - P.Phase)) * (F == 2 && X.bSquad ? 2.6f : 0.35f); }
		if (P.bGate)
		{
			if (C->IsVisible() != bGateOn) { C->SetVisibility(bGateOn); }
			C->SetWorldLocationAndRotation(Gate + FRotator(0.f, X.Turn, 0.f).RotateVector(Loc * GateBig), FRotator(0.f, X.Turn, 0.f).Quaternion() * Q);
		}
		else { C->SetWorldLocationAndRotation(At + Body.RotateVector(Loc), Body * Q); }
	}
	if (FX && X.Next <= 0.f)
	{
		X.Next = 0.04f;
		const FVector Back = At - Body.GetForwardVector() * (X.bSquad ? 1500.f : 420.f);
		if (F == 0 && X.bSquad) { for (int32 s = -1; s <= 1; s += 2) { const FVector R = At + Body.GetRightVector() * (s * 130.f) - Body.GetUpVector() * 300.f; FX->Beam(R - Body.GetForwardVector() * 6000.f, R + Body.GetForwardVector() * 24000.f, TripColor[0], 9.f, 0.06f); } }
		FX->Sparks(Back, -Body.GetForwardVector(), 4, TripColor[F], 1500.f);
		if (X.T < Rise) { FX->Smoke(Back, 1, X.bSquad ? 160.f : 70.f, F == 1 ? FLinearColor(0.9f, 0.8f, 0.55f, 0.5f) : FLinearColor(0.3f, 0.29f, 0.27f), 1.6f, 30.f); }
		// il fuoco del rientro
		if (X.bJumped && X.Down > 0.25f && X.Down < 0.9f) { FX->Fireball(At + Body.GetForwardVector() * (X.bSquad ? 1200.f : 300.f), X.bSquad ? 260.f : 90.f); }
	}
}

int32 FEyeTrip::Unseat(AEyeSurvivor* S)
{
	AEyeVehicle* V = S->Driving.Get();
	if (!V) { return -1; }
	const int32 Ride = V->GetKind() == EEyeVehicleKind::Jeep ? 0 : V->GetKind() == EEyeVehicleKind::Tank ? 1 : V->IsGunship() ? (V->IsBig() ? 3 : 2) : -1;
	V->Exit();
	return Ride;
}

bool FEyeTrip::Join(AEyeSurvivor* S, const FVector& To)
{
	if (!S || S->bRemote || S->bDead || !Allowed(S) || State(S).bOn || S->Driving.IsValid()) { return false; }
	const FVector Feet = S->GetActorLocation();
	Begin(S, Feet, To, false, nullptr, S->Yaw);
	TArray<FVector> E;
	E.Add(To); E.Add(Feet); E.Add(Feet + FRotator(0.f, S->Yaw, 0.f).Vector() * 1000.f);
	S->SendShot(Net, Feet, E);
	return true;
}

/** La traversata: il mezzo da vicino (AEyeTripRide), tutti a piedi. Il viaggio aspetta a X.T = Rise. */
bool FEyeTrip::Aboard(AEyeSurvivor* S, FState& X, float Dt)
{
	X.RideT += Dt;
	const int32 F = FMath::Clamp((int32)S->GetFaction(), 0, 2);
	auto Show = [&X](bool b) { for (FState::FPiece& P : X.Pieces) { if (!P.bGate && P.C.IsValid()) { P.C->SetVisibility(b); } } };
	APlayerController* PC = X.bMine ? Cast<APlayerController>(S->GetController()) : nullptr;
	if (!X.bAboard)
	{
		if (AEyeSurvivor* L = X.Lead.Get()) { X.Ride = State(L).Ride; }
		if (!X.Ride.IsValid() && (!X.Lead.IsValid() || X.RideT > 1.5f)) { X.Ride = AEyeTripRide::Open(S, X.From, F); }
		if (!X.Ride.IsValid()) { if (X.RideT > 3.f) { X.bRidden = true; } return !X.bRidden; }
		X.bAboard = true;
		Show(false);
		if (X.bMine)
		{
			S->Teleport(X.Ride->Spot(X.Place));
			S->Vel = FVector::ZeroVector;
			S->SetView(0.f, 0.f);
			S->ShieldTime = FMath::Min(S->ShieldTime, 2.f);
			if (PC) { PC->SetViewTargetWithBlend(S, 0.2f); }
		}
		return true;
	}
	if (X.Ride.IsValid() && X.RideT < AEyeTripRide::Len) { return true; }
	// si arriva al portale: di nuovo la vista da fuori
	if (!X.Lead.IsValid() && X.Ride.IsValid()) { X.Ride->Close(); }
	X.Ride = nullptr;
	X.bRidden = true;
	X.T = Rise;
	Show(true);
	if (X.bMine)
	{
		S->ShieldTime = FMath::Max(S->ShieldTime, 16.f);
		if (PC && X.Cam.IsValid()) { PC->SetViewTargetWithBlend(X.Cam.Get(), 0.2f); }
	}
	return false;
}

void FEyeTrip::Hands(AEyeSurvivor* S)
{
	if (!S || S->bRemote || S->bDead) { return; }
	FState& X = State(S);
	AEyeTripRide* R = X.bAboard && !X.bRidden ? X.Ride.Get() : nullptr;
	if (!R) { return; }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeViaggioTest"));
	if (bTest)
	{
		// la prova: guarda, va alla torretta dalla parte del primo volante, lo abbatte; il secondo scarica gli assalitori; cammina
		static int32 St = 0;
		const float Q = X.RideT;
		auto Foto = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Traversata%d_%s"), (int32)S->GetFaction(), N), true, false); };
		if (St == 0 && Q > 2.f) { Foto(TEXT("1_ponte")); ++St; }
		else if (St == 1 && Q > 3.f) { S->SetView(180.f, -4.f); ++St; }
		else if (St == 2 && Q > 4.2f) { Foto(TEXT("2_dietro")); ++St; }
		else if (St == 3 && Q > 5.f) { S->Teleport(R->GetActorLocation() + FVector(800.f, S->GetFaction() == 1 ? 450.f : S->GetFaction() == 0 ? 160.f : 300.f, 5.f)); ++St; }
		else if (St == 4 && Q > 6.f) { S->In.bUse = true; ++St; }
		else if (St == 5) { const FRotator L = (R->RaidAt() - S->GetEye()).Rotation(); S->SetView(L.Yaw, L.Pitch); if (Q > 8.f) { S->In.bFire = true; } if (Q > 9.f) { Foto(TEXT("3_torretta")); ++St; } }
		else if (St == 6) { const FRotator L = (R->RaidAt() - S->GetEye()).Rotation(); S->SetView(L.Yaw, L.Pitch); S->In.bFire = Q < 14.f; if (Q > 15.f) { S->In.bUse = true; ++St; } }
		else if (St == 7 && Q > 22.f) { S->SetView(-90.f, 0.f); ++St; }
		else if (St == 8 && Q > 25.6f) { Foto(TEXT("4_assalto")); ++St; }
		else if (St == 9) { S->SetView(-100.f, -3.f); S->In.Move.X = Q < 27.5f ? 0.6f : 0.f; if (Q > 28.f) { Foto(TEXT("5_a_bordo")); UE_LOG(LogTemp, Display, TEXT("EyeViaggioTest: a bordo, piedi %.0f sopra il ponte, a terra %d"), S->GetActorLocation().Z - R->GetActorLocation().Z, S->MoveState.bGround ? 1 : 0); ++St; } }
		else if (St == 10 && Q > 33.f) { S->Teleport(R->GetActorLocation() + FVector(0.f, 2500.f, 20.f)); ++St; }
		else if (St == 11 && Q > 38.f) { UE_LOG(LogTemp, Display, TEXT("EyeViaggioTest: dopo la caduta, piedi %.0f sopra il ponte"), S->GetActorLocation().Z - R->GetActorLocation().Z); ++St; }
	}
	R->Hands(S);
}

void FEyeTrip::Prompt(AEyeSurvivor* S)
{
	const FState& X = State(S);
	if (const AEyeTripRide* R = X.bAboard && !X.bRidden ? X.Ride.Get() : nullptr) { const FString P = R->Prompt(S); if (!P.IsEmpty()) { S->UsePrompt = P; } }
}

void FEyeTrip::Fired(AEyeSurvivor* S)
{
	const FState& X = State(S);
	if (AEyeTripRide* R = X.bAboard && !X.bRidden ? X.Ride.Get() : nullptr) { R->Fired(S); }
}

void FEyeTrip::Test(AEyeSurvivor* S)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeViaggioTest"));
	if (!bOn) { return; }
	static int32 Step = 0, Fz = 0;
	static float Wait2 = 20.f;
	static const bool bSquad = FParse::Param(FCommandLine::Get(), TEXT("EyeSquadra"));
	const float Tm = S->GetWorld()->GetTimeSeconds();
	S->Health = 100.f; S->bGodMode = true;
	if (Tm < Wait2) { return; }
	const FState& X = State(S);
	auto Foto = [&](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Viaggio%d%d_%s"), Fz, bSquad ? 1 : 0, N), false, false); };
	switch (Step)
	{
	case 0: FParse::Value(FCommandLine::Get(), TEXT("EyeFz="), Fz); if (UEyeSessions* TS = const_cast<UEyeSessions*>(UEyeSessions::Get(S))) { TS->SetFaction(Fz); } S->Pitch = -8.f; Wait2 = Tm + 1.5f; break;
	case 1:
	{
		// in due: si aspetta che il compagno sia arrivato qui
		static const bool bPal = FParse::Param(FCommandLine::Get(), TEXT("EyeAttendi"));
		if (bPal) { bool bHere = false; for (TActorIterator<AEyeSurvivor> It(S->GetWorld()); It; ++It) { bHere |= *It != S && It->GetFaction() == S->GetFaction() && FVector::Dist(It->GetActorLocation(), S->GetActorLocation()) < 900.f; } if (!bHere && Tm < 160.f) { return; } }
		// sotto un tetto: ci si sposta finche' si vede il cielo
		static int32 Try = 0;
		if (const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(S)) { FIntVector V; FVector H, N; float D = 3000.f; if (Try < 12 && VW->Raycast(S->GetActorLocation() + FVector(0.f, 0.f, 150.f), FVector::UpVector, 3000.f, V, H, N, D)) { const FVector P = S->GetActorLocation() + FRotator(0.f, 50.f * Try++, 0.f).Vector() * 900.f; S->Teleport(FVector(P.X, P.Y, VW->GroundNear(P + FVector(0.f, 0.f, 200.f), 600.f) + 20.f)); Wait2 = Tm + 1.f; return; } }
		const int32 Here = EyeTerra::PlanetAtWorld(S->GetActorLocation().X), To = (Here + 2) % EyeTerra::SystemCount;
		const bool bGo = Start(S, FVector(EyeTerra::PlanetCenterX(To) + 60000.f, 40000.f, 0.f), bSquad);   // fuori da UE_LOG: nell'eseguibile i log spariscono
		UE_LOG(LogTemp, Display, TEXT("EyeViaggioTest: partenza %d dal pianeta %d"), bGo ? 1 : 0, Here);
		Wait2 = Tm + 1.6f; if (State(S).Pend > 0.f) { State(S).Pend = 0.1f; } break;
	}
	case 2: Foto(TEXT("1_partenza")); Wait2 = Tm + 1.8f; break;
	case 3: Foto(TEXT("2_salita")); Wait2 = Tm + 2.f; break;
	case 4: if (X.bOn && X.T < Rise + 2.2f) { return; } Foto(TEXT("3_portale")); Wait2 = Tm + 3.f; break;
	case 5: Foto(TEXT("4_discesa")); Wait2 = Tm + 1.f; break;
	case 6: if (X.bOn && Tm < (FParse::Param(FCommandLine::Get(), TEXT("EyeAttendi")) ? 280.f : 170.f)) { return; } Wait2 = Tm + 2.5f; break;
	case 7: Foto(TEXT("5_arrivo")); UE_LOG(LogTemp, Display, TEXT("EyeViaggioTest: ora sul pianeta %d, piedi a %.0f, suolo a %.0f"), EyeTerra::PlanetAtWorld(S->GetActorLocation().X), S->GetActorLocation().Z, AEyeVoxelWorld::Get(S) ? AEyeVoxelWorld::Get(S)->GroundZ(S->GetActorLocation()) : 0.f); Wait2 = Tm + 1.f; break;
	case 8: Wait2 = Tm + (FParse::Param(FCommandLine::Get(), TEXT("EyeAttendi")) ? 50.f : 0.1f); break;   // in due: si aspetta che arrivi anche il compagno
	default: UE_LOG(LogTemp, Display, TEXT("EyeViaggioTest: fine")); FGenericPlatformMisc::RequestExit(false); Wait2 = Tm + 99.f; break;
	}
	++Step;
}
