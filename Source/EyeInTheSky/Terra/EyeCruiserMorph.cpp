// EYE IN THE SKY - (Claude delle costruzioni) LA CASA BASE E' LA NAVE-CITTA' (scelta dall'utente: il serpente, la cascata di anelli, la schiusa).
//
// Le regole (dove atterra, chi la guida, quanto costa) sono del Claude di Manu: Terra/EyeCruiserBase.cpp e EyeCruiserDrive.cpp. Qui c'e' il suo aspetto:
//  - in volo si vede la nave (EyeCruiserTown::FRig) che segue C.Root; i colpi li prende una sagoma grossa, invisibile, di cubi da 4 m;
//  - tocca terra: il suolo sotto si spiana (EyeCruiserTown::Land), poi Parts.Open va da 0 a 1 e la nave si apre;
//  - aperta del tutto: i suoi blocchi entrano nel mondo, ci si cammina dentro e si rompono. Quando riparte si tolgono e si rifa' tutto al contrario.
// La posa dipende da Open e dall'orologio della guerra, uguali per tutti: in rete non passa niente in piu'.
#include "Terra/EyeCruiserTown.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"

using namespace EyeTerra;

float EyeCruiserTown::OpenTime(int32 Style) { static const float T[3] = { 14.f, 15.f, 15.f }; return T[FMath::Clamp(Style, 0, 2)]; }

namespace
{
	constexpr float FlightLap = 60.f;    // un giro del movimento in volo (secondi)
	constexpr float CloseFast = 2.f;     // a chiudersi ci mette la meta'
	constexpr float ProwRoom = 4500.f;   // fra la nave e il campo
}

/** Lo scafo di una casa base: niente si disegna qui (lo fa FRig), solo la sagoma per i colpi e le misure. */
bool AEyeSkyWar::BuildTown(FEyeCapital& C, int32 s)
{
	const EyeCruiserTown::FShip* Ship = EyeCruiserTown::Get(s);
	TArray<FIntVector> Cells;
	constexpr float Res = 400.f;
	if (!Ship || !EyeCruiserTown::HullCells(s, Res, Cells) || Cells.Num() < 100) { return false; }
	C.Side = s;
	C.FireTimer = FMath::FRandRange(1.f, 3.f);
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->RegisterComponent();
	C.Root = R;
	UEyeBlockMesh* M = EyeBlocks::NewMesh(this, R, Res, false);
	M->bGhost = true;
	static const FLinearColor Tint[3] = { FLinearColor(0.16f, 0.07f, 0.05f), FLinearColor(0.55f, 0.52f, 0.46f), FLinearColor(0.12f, 0.15f, 0.06f) };
	FBox B(ForceInit);
	for (const FIntVector& V : Cells) { UEyeBlockMesh::FCell K; K.Color = Tint[s]; M->Cells.Add(V, K); B += FVector(V) * Res; }
	M->Remember();
	C.Hull = B.ExpandBy(Res);
	C.Parts = EyeCruiser::FSet();
	C.Parts.Side = s;
	C.Parts.GroundOff = (float)-C.Hull.Min.Z + 2500.f;   // in volo la pancia sta almeno a 25 m dal suolo
	C.DeckX = 0.f; C.DeckTop = (float)C.Hull.Max.Z;
	// da dove partono i colpi e i caccia
	TArray<FTransform> P;
	Ship->Pose(0.f, 0.f, 0.f, P);
	C.Guns.Reset(); C.Hangars.Reset();
	for (const EyeCruiserTown::FPiece& X : Ship->Pieces)
	{
		const FString& N = Ship->Names[X.Name];
		const bool bGun = N.Contains(TEXT("torretta_g")) || N.Contains(TEXT("_raggio")) || N.Contains(TEXT("_mandibola")) || N.Contains(TEXT("_coda_v"));
		if (!bGun || C.Guns.Num() > 40) { continue; }
		FTransform T = X.X;
		for (int32 n = X.Node; n >= 0; n = Ship->Nodes[n].Parent) { T = T * P[n]; }
		C.Guns.Add(T.GetLocation() - Ship->Heart);
	}
	if (C.Guns.Num() < 4) { const FVector E = C.Hull.GetExtent(), Mid = C.Hull.GetCenter(); for (int32 k = 0; k < 8; ++k) { C.Guns.Add(Mid + FVector(E.X * (k / 2 - 1.5) * 0.45, E.Y * (k % 2 ? 0.8 : -0.8), 0.0)); } }
	C.Hangars.Add(FVector(C.Hull.Max.X * 0.5, C.Hull.Max.Y, 0.0)); C.Hangars.Add(FVector(C.Hull.Max.X * 0.5, C.Hull.Min.Y, 0.0));
	C.Town = MakeShared<EyeCruiserTown::FRig>();
	USceneComponent* V = NewObject<USceneComponent>(this);   // la nave da vedere sta per conto suo: a terra non segue lo scafo
	V->SetupAttachment(RootComponent);
	V->SetAbsolute(true, true, true);
	V->RegisterComponent();
	C.Town->Start(this, V, s);
	C.TownOpen = 0.f;
	UE_LOG(LogTemp, Display, TEXT("EyeNave: casa base %s: %d cubi per i colpi, %.0f x %.0f x %.0f m, %d bocche"), CapitalName(s), Cells.Num(), C.Hull.GetSize().X / 100.0, C.Hull.GetSize().Y / 100.0, C.Hull.GetSize().Z / 100.0, C.Guns.Num());
	return true;
}

/** Dove si posa: il centro dietro al campo, girata di quarti di giro (la porta verso la citta'). Riempie BaseRest e BaseYaw: dove sta lo scafo quando tocca terra. */
void AEyeSkyWar::TownRest(FEyeCapital& C, const FVector& To)
{
	const EyeCruiserTown::FShip* Ship = EyeCruiserTown::Get(C.Side);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Ship || !W) { return; }
	const double R = EyeCruiserTown::Radius(C.Side) * VoxelSize;
	const FVector Mid = C.BaseAt - To * (R + ProwRoom);
	EyeCruiserTown::FLanded L;
	L.Style = (uint8)C.Side;
	L.Turn = (uint8)(FMath::RoundToInt(FRotator::ClampAxis(To.Rotation().Yaw) / 90.f) & 3);
	L.O = FIntVector(FMath::FloorToInt(Mid.X / VoxelSize), FMath::FloorToInt(Mid.Y / VoxelSize), 0);
	// la quota: quella del campo se si puo', per camminarci in piano; se no la media di quello che c'e' sotto
	double Sum = 0.0;
	for (int32 k = 0; k < 40; ++k) { const double A = k * 2.399963, D = R / VoxelSize * FMath::Sqrt(k / 40.0); Sum += FMath::Max(W->GetGen().Sample(L.O.X + FMath::RoundToInt(FMath::Cos(A) * D), L.O.Y + FMath::RoundToInt(FMath::Sin(A) * D)).Height, WaterLevel + 2); }
	const int32 Camp = W->GetGen().Sample(FMath::FloorToInt(C.BaseAt.X / VoxelSize), FMath::FloorToInt(C.BaseAt.Y / VoxelSize)).Height;
	L.O.Z = FMath::Clamp(FMath::RoundToInt(FMath::Clamp(Sum / 40.0, Camp - 8.0, Camp + 8.0)), WaterLevel + 2, WorldHeight - 60);
	// quella di prima se ne va tutta: senza la nave da vedere i suoi blocchi sarebbero invisibili
	if (C.TownSite.bHull) { C.TownSite.bHull = false; EyeCruiserTown::Land(AEyeVoxelWorld::Get(this), C.TownSite); }
	C.bTownDown = C.bTownRuin = false;
	C.TownSite = L;
	const FTransform Rest = FTransform(Ship->Heart) * Ship->Arrive * L.Where();
	C.BaseRest = Rest.GetLocation();
	C.BaseYaw = (float)Rest.Rotator().Yaw;
	UE_LOG(LogTemp, Display, TEXT("EyeNave: la casa base dei %s si apre a %s, girata %d, %.0f m dietro al campo"), EyeConquest::SideName(C.Side), *L.O.ToString(), L.Turn, (R + ProwRoom) / 100.0);
}

/** Ogni fotogramma, tutti i computer: la nave da vedere, la trasformazione, i blocchi. */
void AEyeSkyWar::TownTick(int32 i, float Dt)
{
	FEyeCapital& C = Capitals[i];
	if (!C.Town || !C.Root) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const EyeCruiserTown::FShip* Ship = EyeCruiserTown::Get(C.Side);
	if (!Ship || !W) { return; }
	const AEyeNetState* N = AEyeNetState::Get(this);
	const float Clock = N ? N->Conquest.Clock : Time;
	const bool bHere = C.bBase || C.bSinking;
	if (C.bBase) { C.bTownRuin = false; }
	else if (C.bSinking && C.bTownDown && C.TownSite.bHull) { C.bTownRuin = true; }   // abbattuta a terra: resta il relitto, finche' non ne arriva un'altra
	{
		// si intravede anche nella foschia lontana: a terra col piede coperto, in volo tutta
		const bool bLow = C.bTownRuin || (bHere && C.bBase && !C.bFlying && C.bTouched);
		if (C.bTownRuin || (bHere && C.Town->IsReady())) { EyeCruiserTown::Beacon(i, bLow ? C.TownSite.Where().GetLocation() : C.Root->GetComponentLocation(), FMath::Max(EyeCruiserTown::Reach(C.Side), 340.f) * VoxelSize, bLow ? (float)C.TownSite.Where().GetLocation().Z + 600.f : -1.0e7f); }
		else { EyeCruiserTown::Beacon(i, FVector::ZeroVector, 0.f, 0.f); }
	}
	if (C.bTownRuin && !C.Town->IsReady()) { if (C.Town->Step(0.0025)) { C.Town->Show(true); C.Town->Pose(C.TownSite.Where(), 0.f, 1.f, 1.f); } return; }
	if (C.bTownRuin) { C.TownBite += Dt; if (C.TownBite > 0.12f) { C.TownBite = 0.f; C.Town->Bite(W, C.TownSite); } return; }
	if (!C.Town->IsReady() && bHere) { C.Town->Step(0.0025); }   // si monta mentre arriva
	C.Town->Show(bHere);
	if (!bHere) { if (C.bTownDown) { C.bTownDown = false; C.TownSite.bHull = false; EyeCruiserTown::Land(W, C.TownSite); } C.TownOpen = 0.f; return; }

	const float Was = C.TownOpen, Open = C.bSinking ? 0.f : C.Parts.Open;
	const bool bGround = C.bBase && !C.bFlying && C.bTouched;
	C.TownOpen = Open;
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	// il suolo si spiana poco prima di toccare, sotto la polvere
	const bool bFlat = C.bBase && !C.bFlying && C.BaseT > C.LandT - 5.f;
	const bool bHull = bGround && Open >= 0.999f;
	if ((bFlat && !C.bTownDown) || (C.bTownDown && bHull != C.TownSite.bHull))
	{
		const bool bSwap = bHull != C.TownSite.bHull;
		C.bTownDown = true;
		C.TownSite.bHull = bHull;
		EyeCruiserTown::Land(W, C.TownSite);
		if (bSwap)
		{
			if (M) { if (bHull) { M->Cells.Reset(); M->Left.Reset(); M->StartCells = 0; } else { M->Restore(); M->StartCells = M->Cells.Num(); } }   // a terra i colpi li prendono i blocchi veri
			if (!bHull) { C.Town->Heal(); TownPushOut(C, TEXT("LA CASA BASE RIPARTE: SEI FUORI")); }   // se no resterebbe a mezz'aria
			UE_LOG(LogTemp, Display, TEXT("EyeNave: %s, i blocchi della nave %s"), CapitalName(C.Side), bHull ? TEXT("entrano nel mondo") : TEXT("si tolgono: riparte"));
		}
	}
	if (C.bFlying) { C.bTownDown = false; }   // la prossima volta il suolo si spiana di nuovo, dove si posa
	// la posa
	const float Phase = FMath::Frac(Clock / FlightLap);
	const float W0 = bGround || Open > 0.f ? 1.f : FMath::SmoothStep(C.LandT - 6.f, C.LandT, C.bBase && !C.bFlying ? C.BaseT : 0.f);
	if (bGround || Open > 0.f)
	{
		C.TownBlend = FMath::Min(1.f, C.TownBlend + Dt / 2.f);
		C.Town->Pose(C.TownSite.Where(), Phase, Open, FMath::Max(W0, C.TownBlend));
	}
	else
	{
		// la radice della nave sta al suo centro (Heart). Avvicinandosi la posa del volo diventa quella dell'inizio della trasformazione
		C.TownBlend = FMath::Max(0.f, FMath::Max(W0, C.TownBlend - Dt / 3.f));
		const FTransform At = FTransform(-Ship->Heart) * FTransform(C.Root->GetComponentQuat(), C.Root->GetComponentLocation());
		C.Town->Pose(Ship->Arrive.Inverse() * At, Phase, 0.f, C.TownBlend, true);   // (il "posto dove atterra" va in giro con la nave)
	}
	if (bHull) { TownLift(C); }
	if (bHull) { C.TownBite += Dt; if (C.TownBite > 0.12f) { C.TownBite = 0.f; C.Town->Bite(W, C.TownSite); } }
	// a terra si abbatte rompendola: ogni blocco perso toglie un po' di vita allo scafo (lo decide chi ospita)
	if (const int32 Lost = C.Town->TakeLost(); Lost > 0 && bHull && !bNetCopy && !EyeNet::IsClient(this)) { C.HP -= Lost * 0.012f; if (C.HP <= 0.f) { BlowCapital(i); return; } }
	if (Was == Open) { return; }

	// la polvere, il vapore, la luce, le spore; e il terreno che trema
	const FTransform G = C.TownSite.Where();
	const FVector Eye = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetFocalLocation() : G.GetLocation();
	if (FVector::Dist2D(Eye, G.GetLocation()) > 250000.0) { return; }
	const float A = FMath::Min(Was, Open), B = FMath::Max(Was, Open);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	static const FLinearColor Tint[4] = { FLinearColor(0.17f, 0.145f, 0.11f), FLinearColor(0.42f, 0.41f, 0.40f), FLinearColor(0.75f, 0.70f, 0.52f), FLinearColor(0.16f, 0.20f, 0.07f) };
	for (const EyeCruiserTown::FDust& D : Ship->Dust)
	{
		if (D.T < A || D.T >= B || !FX) { continue; }
		FX->Smoke(G.TransformPosition(D.P), D.R > 3000.f ? 3 : 2, FMath::Clamp(D.R, 300.f, 5000.f), Tint[FMath::Min<int32>(D.Kind, 3)], D.Kind == 0 ? 7.f : 4.f, D.Kind == 1 ? 500.f : 160.f);
	}
	for (const EyeCruiserTown::FShake& D : Ship->Shakes)
	{
		if (D.T < A || D.T >= B) { continue; }
		AEyeSurvivor::Shake(this, G.GetLocation(), FMath::Clamp(D.Force, 0.1f, 1.f), 60000.f);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), G.GetLocation(), FMath::Clamp(0.35f + D.Force * 0.5f, 0.3f, 0.9f), C.Side == 1 ? 0.75f : 0.45f, 160000.f); }
	}
	// chi sta dove si posa un pezzo: fuori dal cerchio, non schiacciato dentro (nota 309)
	if (Open > Was) { TownPushOut(C, TEXT("LA NAVE SI APRE: ALLONTANATI, SI ENTRA QUANDO HA FINITO")); }
}

/** Porta fuori dal cerchio chi gioca su questo computer, se ci sta dentro. */
void AEyeSkyWar::TownPushOut(const FEyeCapital& C, const TCHAR* Why)
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W || Me->IsDead() || Me->IsRiding()) { return; }
	const FTransform G = C.TownSite.Where();
	const FVector L = G.InverseTransformPositionNoScale(Me->GetActorLocation());
	const double R = EyeCruiserTown::Radius(C.Side) * VoxelSize;
	if (L.Size2D() > R || L.Z > 14000.0 || L.Z < -3000.0) { return; }
	const FVector Out = L.Size2D() > 100.0 ? L.GetSafeNormal2D() : FVector::ForwardVector;
	FVector To = G.TransformPositionNoScale(Out * (R + 900.0));
	To.Z = W->IsGeneratedAt(To) ? W->GroundZ(To) + 4.0 : G.GetLocation().Z + 300.0;
	Me->Teleport(To);
	Me->ShowMessage(Why, 3.f, true);
}

/** Chi entra in partita (o arriva qui) dopo che una casa base e' stata abbattuta a terra: trova il relitto, coi buchi che ha. */
void AEyeSkyWar::TownRuin(FEyeCapital& C, const FVector& Camp, const FVector& To)
{
	C.Offset = FVector(0.f, 0.f, 90000.f);
	if (!BuildTown(C, C.Side)) { return; }
	C.BaseAt = Camp;
	C.BaseYaw = (float)To.Rotation().Yaw;
	TownRest(C, To);
	C.TownSite.bHull = C.bTownDown = C.bTownRuin = true;
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root)) { M->Cells.Reset(); M->Left.Reset(); M->StartCells = 0; }
	C.Root->SetWorldLocation(FVector(0.f, 0.f, 9.0e7f)); C.Root->SetVisibility(false, true);
	EyeCruiserTown::Land(AEyeVoxelWorld::Get(this), C.TownSite);
	UE_LOG(LogTemp, Display, TEXT("EyeNave: il relitto della casa base dei %s era gia' qui"), EyeConquest::SideName(C.Side));
}

/** Vero se e' alla poltrona in plancia di questa nave, aperta. */
bool AEyeSkyWar::TownSeat(int32 i, const AEyeSurvivor* Me) const
{
	const FEyeCapital& C = Capitals[i];
	FTransform X;
	return Me && C.Town && C.TownSite.bHull && EyeCruiserTown::CruiserSpot(C.TownSite, EyeCruiserTown::ESpot::Helm, 0, X)
		&& FVector::Dist2D(Me->GetActorLocation(), X.GetLocation()) < 260.0 && FMath::Abs(Me->GetActorLocation().Z - X.GetLocation().Z) < 350.0;
}

/** Gli ascensori, a coppie: il primo porta in plancia, gli altri sui tetti. [F] in fondo sale, [F] in cima scende. Li prende chiunque ci arrivi, anche un nemico. */
void AEyeSkyWar::TownLift(const FEyeCapital& C)
{
	using namespace EyeCruiserTown;
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me || Me->IsDead() || Me->IsRiding() || Me->IsInMenu() || FVector::Dist2D(Me->GetActorLocation(), C.TownSite.Where().GetLocation()) > (Reach(C.Side) + 40.0) * VoxelSize) { return; }
	const int32 Num = FMath::Min(NumSpots(C.Side, ESpot::LiftDown), NumSpots(C.Side, ESpot::LiftUp));
	for (int32 n = 0; n < Num; ++n)
	{
		FTransform X[2];
		if (!CruiserSpot(C.TownSite, ESpot::LiftDown, n, X[0]) || !CruiserSpot(C.TownSite, ESpot::LiftUp, n, X[1])) { continue; }
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector D = Me->GetActorLocation() - X[k].GetLocation();
			if (D.SizeSquared2D() > 300.0 * 300.0 || FMath::Abs(D.Z) > 350.0) { continue; }
			Me->ShowMessage(n == 0 ? (k == 0 ? TEXT("[F] SALI ALLA PLANCIA") : TEXT("[F] SCENDI DALLA PLANCIA")) : (k == 0 ? TEXT("[F] SALI SUI TETTI") : TEXT("[F] SCENDI IN PIAZZA")), 0.4f);
			const APlayerController* PC = Cast<APlayerController>(Me->GetController());
			if (!PC || !PC->WasInputKeyJustPressed(EKeys::F)) { return; }
			Me->Teleport(X[1 - k].GetLocation() + FVector(0.0, 0.0, 6.0));
			Me->SetView((float)X[1 - k].Rotator().Yaw, 0.f);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("factory_hum"), 0.6f, C.Side == 1 ? 1.4f : 0.7f); }
			return;
		}
	}
}

/** Tocca terra: il tuono, la polvere tutt'attorno, i soldati che ci stavano sotto. */
void AEyeSkyWar::TownTouch(int32 i)
{
	FEyeCapital& C = Capitals[i];
	const FTransform G = C.TownSite.Where();
	const double R = EyeCruiserTown::Radius(C.Side) * VoxelSize;
	AEyeSurvivor::Shake(this, G.GetLocation(), 1.f, 90000.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { for (int32 k = 0; k < 14; ++k) { const double A = k * 2.0 * PI / 14.0; FX->Smoke(G.GetLocation() + FVector(FMath::Cos(A) * R * 0.8, FMath::Sin(A) * R * 0.8, 500.0), 2, 4200.f, FLinearColor(0.16f, 0.14f, 0.11f), 8.f, 200.f); } }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->PlayFar(TEXT("explosion_far"), G.GetLocation(), 0.9f, 0.42f, 260000.f); }
	if (!bNetCopy && !EyeNet::IsClient(this)) { const FVector O = G.GetLocation(); EyeLanding::CrushPawns(this, O, R, [&](const FVector& P) { return FVector::Dist2D(P, O) < R && P.Z < O.Z + 9000.0; }); }
}
