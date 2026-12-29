// (Claude di Simo) Vedi EyeSolid.h
#include "Terra/EyeSolid.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeTerraPlaces.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeSpaceStation.h"
#include "Space/EyeTerraSpace.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

bool EyeSolid::PushFromShape(const UStaticMeshComponent* M, FVector& Center, float Radius)
{
	if (!M || !M->GetStaticMesh() || !M->IsVisible()) { return false; }
	const FTransform T = M->GetComponentTransform();
	const FVector E = T.GetScale3D().GetAbs() * 50.f;   // le forme base sono grandi 100
	const FQuat Q = T.GetRotation();
	FVector L = Q.UnrotateVector(Center - T.GetLocation());
	const float R = Radius;
	// via subito se e' lontano
	if (FMath::Abs(L.X) > E.X + R || FMath::Abs(L.Y) > E.Y + R || FMath::Abs(L.Z) > E.Z + R) { return false; }
	const FName Name = M->GetStaticMesh()->GetFName();
	FVector Out = L;
	if (Name == TEXT("Sphere"))
	{
		const FVector N(L.X / (E.X + R), L.Y / (E.Y + R), L.Z / (E.Z + R));
		const float K = N.Size();
		if (K >= 1.f) { return false; }
		Out = K < KINDA_SMALL_NUMBER ? FVector(0, 0, E.Z + R) : L / K;
	}
	else if (Name == TEXT("Cylinder") || Name == TEXT("Cone"))
	{
		// asse lungo Z; il cono ha la punta in alto (+Z) e la base in basso
		const float F = Name == TEXT("Cone") ? FMath::Clamp((E.Z - L.Z) / (2.f * E.Z), 0.f, 1.f) : 1.f;
		const float Rx = E.X * F + R, Ry = E.Y * F + R;
		const float K = FMath::Sqrt(FMath::Square(L.X / Rx) + FMath::Square(L.Y / Ry));
		if (K >= 1.f) { return false; }
		const float Axial = E.Z + R - FMath::Abs(L.Z);
		const float Radial = (1.f - K) * 0.5f * (Rx + Ry);
		if (Axial < Radial) { Out.Z = (L.Z >= 0.f ? 1.f : -1.f) * (E.Z + R); }
		else if (K < KINDA_SMALL_NUMBER) { Out.X = Rx; }
		else { Out.X = L.X / K; Out.Y = L.Y / K; }
	}
	else
	{
		// scatola: fuori dalla faccia piu' vicina
		const FVector P(E.X + R - FMath::Abs(L.X), E.Y + R - FMath::Abs(L.Y), E.Z + R - FMath::Abs(L.Z));
		if (P.X <= P.Y && P.X <= P.Z) { Out.X = (L.X >= 0.f ? 1.f : -1.f) * (E.X + R); }
		else if (P.Y <= P.Z) { Out.Y = (L.Y >= 0.f ? 1.f : -1.f) * (E.Y + R); }
		else { Out.Z = (L.Z >= 0.f ? 1.f : -1.f) * (E.Z + R); }
	}
	Center = T.GetLocation() + Q.RotateVector(Out);
	return true;
}

bool EyeSolid::PushOut(const UObject* Ctx, FVector& Center, float Radius, const AActor* Ignore, FVector* OutNormal, AActor** OutWho)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World) { return false; }
	const FVector Start = Center;
	bool bAny = false;
	for (int32 Pass = 0; Pass < 2; ++Pass)   // due giri: fra due pezzi vicini non si resta incastrati
	{
		bool bPass = false;
		for (TActorIterator<AEyeGiant> It(World); It; ++It)
		{
			if (*It == Ignore || It->IsPilotedBy(Ctx)) { continue; }   // il gigante che guidi non ti spinge
			if (It->PushBody(Center, Radius)) { bPass = true; if (OutWho) { *OutWho = *It; } }   // chi ti ha spinto (sopra un gigante: ti porta)
		}
		for (TActorIterator<AEyeBeast> It(World); It; ++It) { if (*It != Ignore && It->PushBody(Center, Radius)) { bPass = true; } }   // (Claude di Simo) i mostri giganti
		if (AEyeSkyWar* SW = AEyeSkyWar::Get(Ctx))
		{
			// dentro una corazzata (l'interno): il suo scafo non spinge
			int32 Inside = -1;
			for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It)
			{
				if (It->IsCapital() && !It->IsSinking() && It->ContainsFeet(Center)) { Inside = It->GetCapitalIndex(); break; }
			}
			bPass |= SW->PushHull(Center, Radius, Inside);
		}
		// (Claude di Manu) i pezzi della nave-casa (occhio, ali, anelli, zampe, motori, la navetta nell'hangar): solidi
		// per tutti tranne che per la nave-casa stessa (la sua sfera di volo li contiene)
		{
			TArray<AEyeTerraBase*> Fleet;
			AEyeTerraBase::All(Ctx, Fleet);
			for (const AEyeTerraBase* HB : Fleet)
			{
				if (Ctx == HB) { continue; }
				if (Cast<AEyeTerraBase>(Ctx)) { bPass |= HB->PushHull(Center, Radius); }   // (Claude di Manu) due navi-casa si urtano
				bPass |= HB->PushLook(Center, Radius);
				if (Radius < 300.f && HB->IsMine()) { bPass |= HB->PushObjects(Center, Radius); }
			}
		}
		// (Claude di Manu) le navette a cubetti in volo (non per la nave-casa, non per chi la guida, non per se stessa)
		if (!Cast<AEyeTerraBase>(Ctx))
		{
			const AEyeSurvivor* Walker = Cast<AEyeSurvivor>(Ctx);
			if (!Walker || !Walker->IsRiding())
			{
				for (TActorIterator<AEyeWingShip> It(World); It; ++It) { if (*It != Ctx) { bPass |= It->PushSolid(Center, Radius); } }
			}
		}
		// (Claude di Manu) i generatori, le contraeree e gli scudi delle caserme (Terra/EyeBarracks.cpp)
		if (const AEyeWar* War = AEyeWar::Get(Ctx)) { bPass |= War->PushBarracks(Center, Radius, Ctx); }
		if (AEyeTerraPlaces* Pl = AEyeTerraPlaces::Get(Ctx)) { bPass |= Pl->PushWonders(Center, Radius); }   // (Claude di Manu) le meraviglie sospese
		// (Claude di Manu) il ponte degli incrociatori per le navi grandi: scatole (chi cammina ha la sua griglia di blocchi)
		if (Radius >= 300.f && !Cast<AEyeSurvivor>(Ctx))
		{
			for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It) { if (It->IsCapital()) { bPass |= It->PushShip(Center, Radius); } }
		}
		// (Claude di Manu) e il ponte di un incrociatore precipitato, per chi e' piccolo: blocco per blocco
		if (Radius < 300.f || Cast<AEyeSurvivor>(Ctx))
		{
			for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It) { if (It->IsCapital() && It->IsSinking()) { bPass |= It->PushWreck(Center, FMath::Min(Radius, 300.f)); } }
		}
		// (Claude di Manu) le navi dei pirati e dei generali: solide per tutto quello che vola
		if (Radius >= 150.f && !Cast<AEyeSurvivor>(Ctx))
		{
			for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It) { if (*It != Ctx) { bPass |= It->PushHullBox(Center, Radius); } }
		}
		// (Claude di Simo) la base spaziale dei mercanti: solida per navetta e nave-casa (chi cammina ci sta sopra col suo pavimento)
		if (Radius >= 300.f)
		{
			if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(Ctx)) { if (const AEyeSpaceStation* St = Sp->GetStation()) { bPass |= St->PushSphere(Center, Radius); } }
		}
		bAny |= bPass;
		if (!bPass) { break; }
	}
	if (OutNormal) { *OutNormal = (Center - Start).GetSafeNormal(); }
	return bAny;
}

bool EyeSolid::PushFromBlocks(const UEyeBlockMesh* M, FVector& Center, float Radius)
{
	if (!M || !(M->bGhost ? M->GetVisibleFlag() : M->IsVisible()) || M->Cells.Num() == 0) { return false; }
	// (Claude di Manu) chi e' piccolo tocca i pezzi veri (passa da un buco di 2 m); una nave grande i cubetti grossi
	const float Res = M->Fine > 1 && Radius > M->PieceSize() * 5.f ? M->Res : M->PieceSize();
	const FTransform T = M->GetComponentTransform();
	FVector L = T.InverseTransformPositionNoScale(Center);
	const FIntVector A(FMath::FloorToInt((L.X - Radius) / Res), FMath::FloorToInt((L.Y - Radius) / Res), FMath::FloorToInt((L.Z - Radius) / Res));
	const FIntVector B(FMath::FloorToInt((L.X + Radius) / Res), FMath::FloorToInt((L.Y + Radius) / Res), FMath::FloorToInt((L.Z + Radius) / Res));
	if ((B.X - A.X + 1) * (B.Y - A.Y + 1) * (B.Z - A.Z + 1) > 4000) { return false; }
	bool bPushed = false;
	for (int32 x = A.X; x <= B.X; ++x) for (int32 y = A.Y; y <= B.Y; ++y) for (int32 z = A.Z; z <= B.Z; ++z)
	{
		if (!(M->Fine > 1 && Res < M->Res ? M->SolidAt((FVector(x, y, z) + 0.5f) * Res) : M->Cells.Contains(FIntVector(x, y, z)))) { continue; }
		const FVector Lo = FVector(x, y, z) * Res, Hi = Lo + FVector(Res);
		const FVector Cl(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
		const FVector D = L - Cl;
		const float Dist = D.Size();
		if (Dist >= Radius) { continue; }
		if (Dist < KINDA_SMALL_NUMBER)
		{
			// dentro il cubetto: fuori dalla faccia piu' vicina
			const FVector In(FMath::Min(L.X - Lo.X, Hi.X - L.X), FMath::Min(L.Y - Lo.Y, Hi.Y - L.Y), FMath::Min(L.Z - Lo.Z, Hi.Z - L.Z));
			const FVector Mid = (Lo + Hi) * 0.5f;
			if (In.Z <= In.X && In.Z <= In.Y) { L.Z = (L.Z >= Mid.Z ? Hi.Z + Radius : Lo.Z - Radius); }
			else if (In.X <= In.Y) { L.X = (L.X >= Mid.X ? Hi.X + Radius : Lo.X - Radius); }
			else { L.Y = (L.Y >= Mid.Y ? Hi.Y + Radius : Lo.Y - Radius); }
		}
		else
		{
			L = Cl + D / Dist * Radius;
		}
		bPushed = true;
	}
	if (bPushed) { Center = T.TransformPositionNoScale(L); }
	return bPushed;
}

bool EyeSolid::Sweep(const UObject* Ctx, FVector& Pos, const FVector& Move, float Radius, FVector* OutNormal)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const FVector A = Pos, B = Pos + Move;
	const float Len = Move.Size();
	// c'e' qualcosa di solido vicino al tratto? (se no, un controllo solo alla fine)
	bool bNear = false;
	if (World && Len > Radius * 0.5f)
	{
		for (TActorIterator<AEyeGiant> It(World); It && !bNear; ++It)
		{
			bNear = FMath::PointDistToSegment(It->GetActorLocation(), A, B) < 9000.f + Radius;
		}
		for (TActorIterator<AEyeBeast> It(World); It && !bNear; ++It) { bNear = !It->IsHiddenUnder() && FMath::PointDistToSegment(It->GetActorLocation(), A, B) < 9000.f + Radius; }
		if (const AEyeSkyWar* SW = AEyeSkyWar::Get(Ctx); SW && !bNear)
		{
			const int32 Cap = SW->FindCapitalNear((A + B) * 0.5f, Len * 0.5f + 45000.f + Radius);
			bNear = Cap >= 0 && FMath::PointDistToSegment(SW->GetCapitalCenter(Cap), A, B) < 45000.f + Radius;
			bNear = bNear || SW->CraftNear(A, B, Radius);   // (Claude di Manu) caccia, relitti e navi da sbarco
		}
		if (!bNear)
		{
			if (const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(Ctx); Sp && Sp->GetStation())
			{
				bNear = FMath::PointDistToSegment(Sp->GetStation()->GetCenter(), A, B) < 6000.f + Radius;
			}
		}
	}
	const int32 Steps = bNear ? FMath::Clamp(FMath::CeilToInt(Len / (Radius * 0.5f)), 1, 300) : 1;
	static const bool bDbgS = FParse::Param(FCommandLine::Get(), TEXT("EyeSchiantoTest"));
	if (bDbgS && Len > 500.f) { UE_LOG(LogTemp, Display, TEXT("EyeSchianto: tratto %.0f cm, vicino %d, passi %d, raggio %.0f, da %s"), Len, bNear ? 1 : 0, Steps, Radius, *A.ToCompactString()); }
	for (int32 s = 1; s <= Steps; ++s)
	{
		FVector C = A + Move * (float(s) / Steps);
		FVector N;
		if (PushOut(Ctx, C, Radius, nullptr, &N))
		{
			if (bDbgS) { UE_LOG(LogTemp, Display, TEXT("EyeSchianto: COLPITO al passo %d/%d in %s, spinta %s"), s, Steps, *C.ToCompactString(), *N.ToCompactString()); }
			Pos = C;
			if (OutNormal) { *OutNormal = N; }
			return true;
		}
	}
	Pos = B;
	return false;
}
