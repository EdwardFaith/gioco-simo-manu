// EYE IN THE SKY - (Claude di Simo) GLI INGRESSI DEGLI INCROCIATORI (stessa classe di EyeSkyWar.cpp). Manu: "non trovo gli interni".
//
// Prima si entrava nello scafo solo rompendo la parete. Adesso:
//  - DUE PORTONI, uno per fianco, sul piano della plancia: un corridoio aperto con la cornice accesa del colore della fazione e
//    un BALCONE fuori, dove si arriva a piedi, col gancio o con la navetta;
//  - L'ASCENSORE dentro, vicino al portone (il pavimento acceso): F = il piano dopo; l'ultima fermata e' la PISTA sul dorso
//    (la sovrastruttura, Space/EyeSpacePirates). Dalla pista: la BOTOLA accesa accanto alla H, F = giu' nello scafo;
//  - il segnalino INGRESSO sullo schermo (EyeWarHUD) quando sei vicino e fuori;
//  - la pista si mette dove i pezzi di Blender (ponte, costole, torrette) non la attraversano.
// Tutto viene dallo scafo intero (uguale per tutti in rete), niente da mandare.
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "InputCoreTypes.h"
#include "Engine/World.h"
#include "Net/EyeNet.h"
#include "Camera/CameraActor.h"
#include "Terra/EyeSolid.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace
{
	FLinearColor DoorGlow(int32 Side) { return Side == 0 ? FLinearColor(1.f, 0.35f, 0.08f) : (Side == 1 ? FLinearColor(1.f, 0.8f, 0.3f) : FLinearColor(0.35f, 1.f, 0.25f)); }
}

FIntVector AEyeSkyWar::CellOf(const UEyeBlockMesh* M, const FVector& W)
{
	const FVector L = M->GetComponentTransform().InverseTransformPosition(W) / M->Res;
	return FIntVector(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y), FMath::FloorToInt(L.Z));
}

bool AEyeSkyWar::InsideHull(const FEyeCapital& C, const FVector& W) const
{
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	return M && C.Air.Contains(CellOf(M, W));
}

// i portoni: dal piano della plancia, dove si arriva camminando dalla poltrona, il muro piu' sottile verso ogni fianco
void AEyeSkyWar::CarveDoors(FEyeCapital& C, UEyeBlockMesh* M, TSet<FIntVector>& Air)
{
	if (!C.bHasSeat) { return; }
	const int32 Fz = C.SeatCell.Z;
	auto Stand = [&](const FIntVector& K) { return M->Cells.Contains(K) && Air.Contains(K + FIntVector(0, 0, 1)) && Air.Contains(K + FIntVector(0, 0, 2)); };
	// le celle del piano raggiungibili dalla poltrona
	TSet<FIntVector> Reach;
	TArray<FIntVector> Q{ C.SeatCell };
	Reach.Add(C.SeatCell);
	while (Q.Num())
	{
		const FIntVector K = Q.Pop(EAllowShrinking::No);
		for (const FIntVector& D : { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0) })
		{
			if (!Reach.Contains(K + D) && Stand(K + D)) { Reach.Add(K + D); Q.Add(K + D); }
		}
	}
	// i pezzi di Blender, in cubetti dello scafo: davanti al portone non ce ne devono stare
	TSet<FIntVector> Busy;
	{
		TArray<FVector> Pts;
		EyeCruiser::SolidPoints(C.Parts, Pts);
		for (const FVector& P : Pts) { Busy.Add(FIntVector(FMath::FloorToInt(P.X / M->Res), FMath::FloorToInt(P.Y / M->Res), FMath::FloorToInt(P.Z / M->Res))); }
	}
	const FLinearColor Glow = DoorGlow(C.Side);
	for (int32 s = -1; s <= 1; s += 2)
	{
		FIntVector Best(0);
		int32 BestOut = 0;
		float BestCost = 1e30f;
		for (const FIntVector& K : Reach)
		{
			if (Stand(K + FIntVector(0, s, 0)) || !Stand(K + FIntVector(1, 0, 0)) || !Stand(K + FIntVector(-1, 0, 0))) { continue; }   // l'ultima cella prima del muro, larga tre
			int32 Out = 0;   // l'ultimo cubetto pieno verso fuori, piu' uno
			int32 Hit = 0;
			for (int32 d = 1; d < 60; ++d)
			for (int32 dx = -1; dx <= 1; ++dx)
			for (int32 dz = 1; dz <= 2; ++dz)
			{
				if (M->Cells.Contains(K + FIntVector(dx, s * d, dz))) { Out = d; }
			}
			for (int32 d = 1; d <= Out + 5; ++d) for (int32 dx = -1; dx <= 1; ++dx) for (int32 dz = 0; dz <= 2; ++dz) { Hit += Busy.Contains(K + FIntVector(dx, s * d, dz)); }
			const float Cost = Out * 2.f + Hit * 6.f + FMath::Abs(K.X - C.SeatCell.X) * 0.4f;
			if (Cost < BestCost) { BestCost = Cost; Best = K; BestOut = Out; }
		}
		if (BestCost > 1e29f) { continue; }
		UEyeBlockMesh::FCell Lit, Deck;
		Lit.Color = Glow; Lit.Emissive = 4.f;
		Deck.Color = FLinearColor(0.2f, 0.2f, 0.22f); Deck.Emissive = 0.3f;
		for (int32 d = 1; d <= BestOut + 3; ++d)
		for (int32 dx = -2; dx <= 2; ++dx)
		{
			const FIntVector K = Best + FIntVector(dx, s * d, 0);
			const bool bEdge = FMath::Abs(dx) == 2;
			if (!bEdge)
			{
				for (int32 dz = 1; dz <= 2; ++dz) { M->Cells.Remove(K + FIntVector(0, 0, dz)); if (d <= BestOut) { Air.Add(K + FIntVector(0, 0, dz)); } }
				M->Cells.Add(K, Deck);   // il corridoio e il balcone
				if (d == BestOut) { M->Cells.Add(K + FIntVector(0, 0, 3), Lit); }   // l'architrave acceso
			}
			else if (d == BestOut) { for (int32 dz = 0; dz <= 3; ++dz) { M->Cells.Add(K + FIntVector(0, 0, dz), Lit); } }   // gli stipiti accesi
			else if (d > BestOut) { M->Cells.Add(K, Lit); }   // i bordi del balcone
		}
		FEyeDoor& D = C.Doors.AddDefaulted_GetRef();
		D.In = (FVector(Best) + FVector(0.5f, 0.5f, 1.f)) * M->Res + FVector(0, 0, 10.f);
		D.Out = (FVector(Best + FIntVector(0, s * (BestOut + 2), 0)) + FVector(0.5f, 0.5f, 1.f)) * M->Res + FVector(0, 0, 10.f);
		D.Cell = Best;
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, portone %d in %s, corridoio di %d cubetti, costo %.1f"), CapitalName(C.Side), s, *Best.ToString(), BestOut, BestCost);
	}
	// l'ascensore: la colonna vicino al primo portone con piu' piani dove stare in piedi
	if (C.Doors.Num())
	{
		TMap<FIntPoint, TArray<int32>> Cols;
		for (const FIntVector& K : Reach)
		{
			if (FMath::Abs(K.X - C.SeatCell.X) <= 1 && FMath::Abs(K.Y - C.SeatCell.Y) <= 1) { continue; }
			TArray<int32>& L = Cols.Add(FIntPoint(K.X, K.Y));
			for (int32 z = Fz - 60; z <= Fz + 60; ++z) { if (Stand(FIntVector(K.X, K.Y, z))) { L.Add(z); } }
		}
		float BestS = -1e30f;
		for (const TPair<FIntPoint, TArray<int32>>& It : Cols)
		{
			const float D = FVector2D::Distance(FVector2D(It.Key), FVector2D(C.Doors[0].Cell.X, C.Doors[0].Cell.Y));
			if (D < 1.5f) { continue; }   // non proprio sulla soglia
			const float Sc = It.Value.Num() * 6.f - D;
			if (Sc > BestS) { BestS = Sc; C.LiftCell = It.Key; C.LiftFloors = It.Value; }
		}
		C.LiftHome = FMath::Max(0, C.LiftFloors.Find(Fz));
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, ascensore in %s, piani %d (il portone al %d)"), CapitalName(C.Side), *C.LiftCell.ToString(), C.LiftFloors.Num(), C.LiftHome + 1);
	}
}

// il pavimento dell'ascensore acceso (dopo i colori della fazione di EyeCruiserInside)
void AEyeSkyWar::PaintLift(FEyeCapital& C, UEyeBlockMesh* M)
{
	for (const int32 z : C.LiftFloors)
	{
		if (UEyeBlockMesh::FCell* K = M->Cells.Find(FIntVector(C.LiftCell.X, C.LiftCell.Y, z))) { K->Color = FLinearColor(0.1f, 0.8f, 1.f); K->Emissive = 5.f; K->Pattern = 0; }
	}
}

FVector AEyeSkyWar::LiftWorld(const FEyeCapital& C, int32 Floor) const
{
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || !C.LiftFloors.IsValidIndex(Floor)) { return FVector::ZeroVector; }
	return M->GetComponentTransform().TransformPosition((FVector(C.LiftCell.X, C.LiftCell.Y, C.LiftFloors[Floor]) + FVector(0.5f, 0.5f, 1.f)) * M->Res) + FVector(0, 0, 10.f);
}

bool AEyeSkyWar::LiftAt(int32 i, int32 Floor, FVector& Out) const
{
	if (!Capitals.IsValidIndex(i) || !Capitals[i].LiftFloors.IsValidIndex(Floor)) { return false; }
	const FEyeCapital& C = Capitals[i];
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || !M->Cells.Contains(FIntVector(C.LiftCell.X, C.LiftCell.Y, C.LiftFloors[Floor]))) { return false; }   // il pavimento bucato: la fermata non c'e' piu'
	Out = LiftWorld(C, Floor);
	return true;
}

bool AEyeSkyWar::EnterHull(int32 i, AEyeSurvivor* P)
{
	if (!P || !Capitals.IsValidIndex(i)) { return false; }
	const FEyeCapital& C = Capitals[i];
	for (int32 k = 0; k < C.LiftFloors.Num(); ++k)   // la fermata del portone; se e' rotta, una qualunque
	{
		FVector To;
		if (!LiftAt(i, (C.LiftHome + k) % C.LiftFloors.Num(), To)) { continue; }
		P->Teleport(To);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("metal_break"), 0.35f, 1.6f); }
		P->ShowMessage(TEXT("DENTRO LO SCAFO. IL PAVIMENTO AZZURRO E' L'ASCENSORE (F: ALTRO PIANO). PLANCIA A PRUA, PORTONI AI FIANCHI"), 6.f, true);
		LiftCool = 0.4f;
		return true;
	}
	P->ShowMessage(TEXT("L'ASCENSORE E' DISTRUTTO: ENTRA DAI PORTONI AI FIANCHI"), 3.f);
	return false;
}

void AEyeSkyWar::UpdateLift(float Dt, AEyeSurvivor* P)
{
	LiftCool -= Dt;
	if (!P || P->IsDead() || P->IsRiding() || CommandCap >= 0) { return; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		if (!C.Root || C.bSinking || C.LiftFloors.Num() == 0 || FVector::DistSquared(P->GetActorLocation(), C.Root->GetComponentLocation()) > FMath::Square(45000.f)) { continue; }
		for (int32 f = 0; f < C.LiftFloors.Num(); ++f)
		{
			FVector At;
			if (!LiftAt(i, f, At) || FVector::DistSquared(P->GetActorLocation(), At) > FMath::Square(260.f)) { continue; }
			// il piano dopo che c'e' ancora; dopo l'ultimo la pista (se c'e'), poi si ricomincia
			int32 Next = -1;
			FVector To = FVector::ZeroVector;
			for (int32 n = f + 1; n < C.LiftFloors.Num() && Next < 0; ++n) { if (LiftAt(i, n, To)) { Next = n; } }
			const bool bRoof = Next < 0 && C.bDeck && !C.RoofHatch.IsZero();
			if (Next < 0 && !bRoof) { for (int32 n = 0; n < f && Next < 0; ++n) { if (LiftAt(i, n, To)) { Next = n; } } }
			if (Next < 0 && !bRoof) { return; }
			if (LiftHint <= 0.f)
			{
				LiftHint = 0.5f;
				P->ShowMessage(bRoof ? FString::Printf(TEXT("[F] ASCENSORE: PIANO %d DI %d, SALI SULLA PISTA"), f + 1, C.LiftFloors.Num()) : FString::Printf(TEXT("[F] ASCENSORE: PIANO %d DI %d, VAI AL %d"), f + 1, C.LiftFloors.Num(), Next + 1), 0.6f);
			}
			LiftHint -= Dt;
			if (LiftCool <= 0.f && PC && !P->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::F))
			{
				LiftCool = 0.4f;
				P->Teleport(bRoof ? C.RoofHatch : To);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("metal_break"), 0.35f, 1.6f); }
			}
			return;
		}
	}
	LiftHint = 0.f;
}

void AEyeSkyWar::SetRoofHatch(int32 i, const FVector& Feet)
{
	if (!Capitals.IsValidIndex(i)) { return; }
	FEyeCapital& C = Capitals[i];
	C.RoofHatch = Feet;
	if (!C.HatchLamp && !Feet.IsZero())
	{
		C.HatchLamp = NewObject<USceneComponent>(this);
		C.HatchLamp->SetupAttachment(RootComponent);
		C.HatchLamp->SetAbsolute(true, true, true);
		C.HatchLamp->RegisterComponent();
		Cyl(C.HatchLamp, FVector(0, 0, 3.f), 6.f, 170.f, FLinearColor(0.1f, 0.8f, 1.f), 6.f, FRotator::ZeroRotator);
	}
	if (C.HatchLamp) { C.HatchLamp->SetVisibility(!Feet.IsZero(), true); C.HatchLamp->SetWorldLocation(Feet - FVector(0, 0, 5.f)); }
}

void AEyeSkyWar::GetEntrances(const FVector& From, TArray<FEyeEntrance>& Out) const
{
	for (const FEyeCapital& C : Capitals)
	{
		if (!C.Root || C.bSinking || !C.Root->IsVisible() || FVector::DistSquared(C.Root->GetComponentLocation(), From) > FMath::Square(110000.f) || InsideHull(C, From)) { continue; }
		const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
		if (!M) { continue; }
		for (const FEyeDoor& D : C.Doors) { Out.Add({ M->GetComponentTransform().TransformPosition(D.Out + FVector(0, 0, 300.f)), C.Side, TEXT("INGRESSO") }); }
		if (C.bDeck && !C.RoofHatch.IsZero()) { Out.Add({ C.RoofHatch + FVector(0, 0, 200.f), C.Side, TEXT("BOTOLA") }); }
	}
}

// dove mettere la pista (x locale allo scafo): sul dorso, dove passa meno roba dei pezzi di Blender e lo scafo e' piu' piatto
float AEyeSkyWar::BestDeckX(const FEyeCapital& C, const UEyeBlockMesh* M, float HalfX, float HalfY, float Height) const
{
	TArray<FVector> Pts;
	EyeCruiser::SolidPoints(C.Parts, Pts);
	Pts.RemoveAllSwap([HalfY](const FVector& P) { return FMath::Abs(P.Y) > HalfY + 300.f || P.Z < 0.f; });
	TMap<FIntPoint, float> Tops;
	const TMap<FIntVector, UEyeBlockMesh::FCell>& Cells = M->Original.Num() ? M->Original : M->Cells;
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : Cells)
	{
		if (FMath::Abs((It.Key.Y + 0.5f) * M->Res) > HalfY) { continue; }
		float& T = Tops.FindOrAdd(FIntPoint(It.Key.X, It.Key.Y), -1e9f);
		T = FMath::Max(T, (It.Key.Z + 1) * M->Res);
	}
	float Best = C.Hull.GetCenter().X, BestCost = 1e30f;
	for (float X = C.Hull.Min.X + HalfX + 2000.f; X <= C.Hull.Max.X - HalfX - 2000.f; X += 500.f)
	{
		TArray<float> Z;
		for (const TPair<FIntPoint, float>& T : Tops) { if (FMath::Abs((T.Key.X + 0.5f) * M->Res - X) <= HalfX) { Z.Add(T.Value); } }
		if (Z.Num() < 4) { continue; }
		Z.Sort();
		const float F = Z[Z.Num() / 2];
		int32 Hit = 0;
		for (const FVector& P : Pts) { Hit += FMath::Abs(P.X - X) < HalfX + 900.f && P.Z > F && P.Z < F + Height + 900.f; }
		const float Cost = Hit * 50.f + (Z.Last() - Z[0]) * 0.1f + FMath::Abs(X - C.Hull.GetCenter().X) * 0.02f;
		if (Cost < BestCost) { BestCost = Cost; Best = X; }
	}
	UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, pista a x %.0f m dal centro (costo %.0f)"), CapitalName(C.Side), Best / 100.f, BestCost);
	return Best;
}

// -EyeSolidiTest (circa 40 s): per ogni incrociatore i pezzi spingono fuori? i portoni sono aperti? si cammina dal balcone all'ascensore?
void AEyeSkyWar::SolidTest(float Dt, AEyeSurvivor* Me)
{
	CruiserTestT += Dt;
	if (CruiserTestT < 10.f || !Me) { return; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	static TWeakObjectPtr<ACameraActor> Cam;
	if (!Cam.IsValid()) { FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP); }
	if (PC && PC->InputEnabled()) { PC->DisableInput(PC); }
	auto Look = [&](const FVector& From, const FVector& At) { Cam->SetActorLocationAndRotation(From, (At - From).Rotation()); if (PC && PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); } };
	const float T = CruiserTestT - 10.f;
	const int32 Ci = CruiserTestStep / 3, Ph = CruiserTestStep % 3;
	if (Ci > 2) { if (T > 9 * 2.5f + 1.f) { FPlatformMisc::RequestExit(false); } return; }
	if (!Capitals.IsValidIndex(Ci)) { return; }
	const FEyeCapital& C = Capitals[Ci];
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || C.Doors.Num() == 0) { UE_LOG(LogTemp, Error, TEXT("EyeSolidi: incrociatore %d senza portoni"), Ci); ++CruiserTestStep; return; }
	const FTransform X = M->GetComponentTransform();
	const FEyeDoor& D = C.Doors.Last();
	const float Sg = D.Out.Y > D.In.Y ? 1.f : -1.f;
	if (Ph == 0) { Look(X.TransformPosition(D.Out + FVector(-4500.f, Sg * 6500.f, 2200.f)), X.TransformPosition(D.Out)); }
	else if (Ph == 1) { Look(X.TransformPosition(D.In + FVector(600.f, -Sg * 300.f, 350.f)), LiftWorld(C, C.LiftHome) + FVector(0, 0, 80.f)); }
	else { Look(X.TransformPosition(FVector(C.DeckX - 9000.f, -14000.f, C.Hull.Max.Z + 6000.f)), X.TransformPosition(FVector(C.DeckX, 0.f, C.Hull.Max.Z * 0.6f))); }
	if (T < CruiserTestStep * 2.5f + 2.f) { return; }
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeSolidi_%d_%s"), Ci, Ph == 0 ? TEXT("portone") : (Ph == 1 ? TEXT("dentro") : TEXT("dorso"))), true, false);
	++CruiserTestStep;
	if (Ph != 0) { return; }
	// i pezzi: dal punto pieno piu' vicino alla camera di ogni pezzo una sfera di 40 cm deve uscire; e un raggio lo deve prendere
	int32 Solid = 0, Total = 0, Rays = 0;
	for (const EyeCruiser::FPart& P : C.Parts.Parts)
	{
		if (P.bGone || !P.C) { continue; }
		++Total;
		const FVector O = P.C->Bounds.Origin;
		FVector Found = FVector::ZeroVector;
		for (int32 k = 0; k < 60 && Found.IsZero(); ++k)
		{
			const FVector Dr = FMath::VRand(), St = O - Dr * P.C->Bounds.SphereRadius;
			float B = P.C->Bounds.SphereRadius * 2.f;
			if (EyeCruiser::RayPart(P, St, Dr, B)) { Found = St + Dr * (B + 60.f); }
		}
		if (Found.IsZero()) { UE_LOG(LogTemp, Warning, TEXT("EyeSolidi: raggio a vuoto su %s (forma %d)"), EyeCruiser::PartName(P.Kind), EyeCruiser::HasShape(P) ? 1 : 0); continue; }
		++Rays;
		FVector Pu = Found;
		if (PushHull(Pu, 40.f, -1) && FVector::Dist(Pu, Found) > 1.f) { ++Solid; } else if (InsideHull(C, Found)) { ++Solid; }
	}
	// il corridoio: una persona (40 cm) dal balcone fino all'ascensore, senza che niente la spinga
	int32 Blocked = 0;
	const int32 N = 60;
	for (int32 k = 0; k <= N; ++k)
	{
		FVector W = X.TransformPosition(FMath::Lerp(D.Out, D.In, float(k) / N)) + FVector(0, 0, 100.f);
		if (PushHull(W, 40.f, -1)) { ++Blocked; }
	}
	BestDeckX(C, M, 3025.f, 775.f, 550.f);   // (solo per il log: la pista dove andrebbe)
	// la botola: giu' all'ascensore, e lo spazio per stare in piedi a ogni fermata
	const FVector Was = Me->GetActorLocation();
	const bool bIn = EnterHull(Ci, Me);
	const bool bInAir = InsideHull(C, Me->GetActorLocation() + FVector(0, 0, 60.f));
	int32 Free = 0;
	for (int32 f = 0; f < C.LiftFloors.Num(); ++f) { FVector L; if (LiftAt(Ci, f, L)) { FVector L2 = L + FVector(0, 0, 100.f); Free += !PushHull(L2, 40.f, -1); } }
	Me->Teleport(Was);
	UE_LOG(LogTemp, Display, TEXT("EyeSolidi: botola %d, dentro lo scafo %d, fermate libere %d su %d"), bIn ? 1 : 0, bInAir ? 1 : 0, Free, C.LiftFloors.Num());
	FVector S0 = GetSeatWorld(Ci) + FVector(0, 0, 100.f), S1 = S0;
	const bool bSeatPush = PushHull(S1, 40.f, -1);
	UE_LOG(LogTemp, Display, TEXT("EyeSolidi: %s, pezzi %d, presi dal raggio %d, solidi %d; corridoio bloccato in %d punti su %d; poltrona spinta %d; piani ascensore %d"),
		CapitalName(C.Side), Total, Rays, Solid, Blocked, N + 1, bSeatPush ? 1 : 0, C.LiftFloors.Num());
}
