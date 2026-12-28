// EYE IN THE SKY - L'ASPETTO DELLA NAVE COMPATTA (stessa classe di EyeTerraBase.cpp).
//
// (Claude di Manu) La nave-casa e' fatta di cubetti (EyeTerraBase.cpp: scafo, stanze, esterno a cubetti per fazione).
// Qui sopra si attaccano i pezzi grandi e lisci fatti in Blender (Tools/navi_blender.py, /Game/Modelli/SM_NAV_*),
// uno stile per fazione, come nei disegni di Manu:
//  - SEGUACI (rossi): lo squalo col grande occhio rosso a prua, le ali a lama, i motori;
//  - FEDELI (oro):    due anelli d'oro con gli occhi e le rune che girano intorno allo scafo, le ali di piume di luce;
//  - FNORD (verdi):   la mosca corazzata con gli occhi a faccette, le ali trasparenti venate, sei zampe coi pattini.
// Dentro: la NAVETTA nell'hangar (sparisce quando la tua nave personale e' fuori) e le armi appese in ARMERIA.
// I pezzi seguono la nave come i cannoni dell'editor: sono figli di MountRoot (EyeShipVoyage.cpp UpdateMountModels).
// Ogni pezzo e' SOLIDO e DISTRUTTIBILE (Manu: "ogni modello in questo gioco deve essere distruttibile e non ci passi
// attraverso"): una scatola con le misure del modello (l'anello d'oro: un anello) spinge fuori chi cammina, la navetta e le
// navi (EyeSolid::PushOut); i colpi del giocatore lo prendono (RayLook in EyeSurvivor), le esplosioni e i colpi alla nave
// gli tolgono vita (BlastLook); finita la vita, o rotto il blocco dello scafo che lo tiene, SALTA: si stacca, cade fumando
// e scoppia a terra. Tornano interi quando la nave si posa in un altro posto o si rifa'.

#include "Core/EyeCarve.h"
#include "Terra/EyeShuttleBody.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeTerraBase.h"
#include "Net/EyeNet.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSurvivor.h"
#include "Core/EyeAssets.h"
#include "Core/EyeMesh.h"
#include "Terra/EyeTerraGen.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

namespace
{
	/** Le x "fisiche" (la nave come la vedi, 0 poppa .. 50 prua) -> quelle del progetto (col tratto tolto x 25..34). */
	float ProjX(float X) { return X >= 25.f ? X + 10.f : X; }

	UStaticMesh* NavModel(const FString& N)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), *N, *N));
	}
}

void AEyeTerraBase::UpdateShipLook(float Dt)
{
	if (!MountRoot) { return; }
	const FQuat YawQ = ShipDirX > 0 ? FQuat::Identity : FQuat(FVector::UpVector, PI);
	// gli anelli d'oro girano piano a terra, svelti in volo
	for (int32 i = 0; i < LookSpin.Num(); ++i)
	{
		if (UStaticMeshComponent* R = LookSpin[i]; R && R->GetAttachParent() == MountRoot)
		{
			const float A = FMath::DegreesToRadians(Time * (bFlying ? 30.f : 8.f) * (i % 2 ? -1.f : 1.f));
			R->SetRelativeRotation(YawQ * FQuat(FVector::ForwardVector, A));
		}
	}
	// i pezzi saltati che cadono; il lampo dei colpi
	for (int32 i = 0; i < LookInfo.Num(); ++i)
	{
		FLookPart& P = LookInfo[i];
		UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
		if (!C) { continue; }
		if (!P.bFalling) { continue; }
		P.FallT += Dt;
		P.Vel.Z -= 980.f * Dt;
		const FVector At = C->GetComponentLocation() + P.Vel * Dt;
		C->SetWorldLocationAndRotation(At, (P.Spin * P.FallT).Quaternion() * C->GetComponentQuat());
		if (FMath::Fmod(P.FallT, 0.15f) < Dt)
		{
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At, 1, 160.f, FLinearColor(0.12f, 0.11f, 0.1f), 3.f, 30.f); }
		}
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		if ((W && W->IsSolid(AEyeVoxelWorld::ToVoxel(At))) || P.FallT > 25.f)
		{
			// a terra: scoppia
			P.bFalling = false;
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(At, 350.f); FX->Smoke(At, 4, 300.f, FLinearColor(0.15f, 0.14f, 0.13f), 4.f, 50.f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), At, 0.8f, 1.1f, 15000.f); }
			if (AEyeVoxelWorld* WW = AEyeVoxelWorld::Get(this); WW && IsMine()) { WW->Detonate(At, 250.f, 60.f, this); }
			C->DestroyComponent();
			LookParts[P.Comp] = nullptr;
		}
	}
	LookTimer -= Dt;
	if (LookTimer > 0.f) { return; }
	LookTimer = 0.5f;
	// rotto lo scafo dove e' attaccato: il pezzo si stacca
	for (int32 i = 0; i < LookInfo.Num(); ++i)
	{
		FLookPart& P = LookInfo[i];
		if (P.bGone) { continue; }
		// (Claude di Manu) un pezzo si stacca solo se il suo blocco QUI si e' visto davvero e poi e' sparito. Dove il mondo non c'e'
		// ancora (chi entra in rete, una nave lontana) tutto risulta pieno e un attimo dopo vuoto: i pezzi "saltavano" e, cadendo,
		// facevano a pezzi la nave di chi ospita
		if (!bFlying && !LookReadyAt(P.Anchor)) { P.bAnchor = false; continue; }
		const bool bSolid = LookSolidAt(P.Anchor);
		if (P.bAnchor && !bSolid) { BreakLook(i, true); }
		else { P.bAnchor = bSolid; }
	}
	// la navetta c'e' solo se la tua nave personale e' a bordo
	if (LookShuttle)
	{
		bool bOut = IsMine() && AEyeWingShip::Mine(this) != nullptr;   // la tua navetta e' fuori
		if (!IsMine())   // (Claude di Manu) quella di un altro
		{
			if (const AEyeNetState* NS = AEyeNetState::Get(this)) { for (const FEyeNetWing& E : NS->Wings) { bOut |= E.Owner == NetOwner && E.bOut; } }
		}
		if (LookShuttle->IsVisible() == bOut) { LookShuttle->SetVisibility(!bOut, true); RefreshWalkSolids(); }
	}
	// (Claude di Manu) chi guida dalla plancia non deve avere il bulbo davanti: per chi guarda da fuori c'e' sempre
	{
		const bool bPlancia = GetPilot() && IsCockpitView() && GetShipCam() < 2;
		for (UStaticMeshComponent* C : LookEyes) { if (IsValid(C) && C->bHiddenInGame != bPlancia) { C->SetHiddenInGame(bPlancia); } }
	}
	// si rifa' tutto quando cambia la fazione, quando la nave e' finita o si e' posata altrove
	const int32 Fac = ShipStage >= EyeItems::ShipFlyStage ? FMath::Clamp(GetShipFaction(), 0, 2) : -1;
	const uint32 Sig = HashCombine(GetTypeHash(ShipOrigin), (uint32)(Fac + 1) * 31u + (ShipDirX > 0 ? 7u : 3u));
	if (Sig == LookSig) { return; }
	LookSig = Sig;
	LookFac = Fac;
	for (UPrimitiveComponent* C : LookParts) { if (C) { C->DestroyComponent(); } }
	LookParts.Reset();
	LookInfo.Reset();
	LookSpin.Reset();
	LookEyes.Reset();
	LookShuttle = nullptr;
	ShuttleSolids.Reset();
	SeatSolids.Reset();
	RefreshWalkSolids();
	if (Fac < 0) { return; }

	const TCHAR* L = Fac == 0 ? TEXT("R") : (Fac == 1 ? TEXT("O") : TEXT("V"));
	// un pezzo: nome, punto della nave (x fisica, y, z in voxel; la nave va da y 0 a 20, z 0 il fondo), rotazione nella nave,
	// scala; bMirror = il pezzo del fianco sinistro (i modelli sono fatti per il fianco destro, +Y)
	auto Put = [&](const FString& Name, const FVector& At, const FRotator& R, float S, bool bMirror) -> UStaticMeshComponent*
	{
		UStaticMesh* SM = NavModel(Name);
		if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeShipLook: manca il modello %s"), *Name); return nullptr; }
		const FRotator R2 = bMirror ? FRotator(R.Pitch, -R.Yaw, -R.Roll) : R;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(MountRoot);
		C->SetStaticMesh(SM);
		C->SetRelativeLocationAndRotation(ShipLocal(FVector(ProjX(At.X), At.Y, At.Z)), YawQ * R2.Quaternion());
		C->SetRelativeScale3D(FVector(S, bMirror ? -S : S, S));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // solido lo fa PushLook (come tutto il resto del gioco)
		C->SetCastShadow(true);
		C->SetBoundsScale(1.5f);   // la curva del pianeta (M_Corpo) li sposta un po'
		C->bNeverDistanceCull = true;
		C->RegisterComponent();
		AddInstanceComponent(C);
		FLookPart& I = LookInfo.AddDefaulted_GetRef();
		C->bForceMipStreaming = true;   // (Claude di Manu) le texture dei modelli grandi sempre intere
		I.Comp = LookParts.Add(C);
		if (Name.EndsWith(TEXT("Occhio"))) { LookEyes.Add(C); }
		I.Box = SM->GetBoundingBox();
		I.Shape = Name.EndsWith(TEXT("Anello")) ? 1 : 0;
		// la vita: i pezzi grandi reggono di piu', le armi appese poco
		I.MaxHP = I.HP = Name.EndsWith(TEXT("Anello")) ? 500.f : (Name.EndsWith(TEXT("Occhio")) ? 400.f : (Name.Contains(TEXT("Ala")) ? 300.f
			: (Name.EndsWith(TEXT("Navetta")) || Name.EndsWith(TEXT("Motore")) ? 250.f : (Name.EndsWith(TEXT("Zampa")) ? 200.f : 40.f))));
		// il blocco dello scafo che lo tiene: il piu' vicino al punto d'attacco
		const FVector A(ProjX(At.X), At.Y, At.Z);
		float BestD = 1e9f;
		for (int32 x = -4; x <= 4; ++x) for (int32 y = -4; y <= 4; ++y) for (int32 z = -4; z <= 4; ++z)
		{
			const FIntVector L(FMath::FloorToInt(A.X) + x, FMath::FloorToInt(A.Y) + y, FMath::FloorToInt(A.Z) + z);
			const float D = FVector::DistSquared(FVector(L) + FVector(0.5f), A);
			if (D < BestD && LookSolidAt(L)) { BestD = D; I.Anchor = L; I.bAnchor = true; }
		}
		return C;
	};
	// una coppia: D = quanto dal centro (y 10) verso il fianco
	auto Pair = [&](const FString& Name, float X, float D, float Z, const FRotator& R, float S)
	{
		Put(Name, FVector(X, 10.f + D, Z), R, S, false);
		Put(Name, FVector(X, 10.f - D, Z), R, S, true);
	};
	const FString P = FString::Printf(TEXT("NAV_%s_"), L);
	if (Fac == 0)
	{
		Put(P + TEXT("Occhio"), FVector(50.6f, 10.f, 3.4f), FRotator::ZeroRotator, 0.8f, false);   // l'occhio sotto il parabrezza
		Pair(P + TEXT("Ala"), 31.f, 10.f, 4.5f, FRotator::ZeroRotator, 0.85f);
		Pair(P + TEXT("Motore"), -1.f, 4.5f, 6.5f, FRotator::ZeroRotator, 1.f);
	}
	else if (Fac == 1)
	{
		for (const float X : { 7.f, 37.f })
		{
			if (UStaticMeshComponent* R = Put(P + TEXT("Anello"), FVector(X, 10.f, 7.5f), FRotator::ZeroRotator, 0.95f, false)) { LookSpin.Add(R); }
		}
		Pair(P + TEXT("AlaLuce"), 29.f, 8.5f, 13.5f, FRotator(0.f, -10.f, -18.f), 0.9f);
		Pair(P + TEXT("Motore"), -1.f, 4.5f, 6.5f, FRotator::ZeroRotator, 1.f);
	}
	else
	{
		Pair(P + TEXT("Occhio"), 46.5f, 6.5f, 9.f, FRotator::ZeroRotator, 0.9f);
		Pair(P + TEXT("Ala"), 27.f, 3.f, 14.5f, FRotator(0.f, -8.f, -14.f), 0.95f);
		for (const float X : { 6.f, 22.f, 38.f }) { Pair(P + TEXT("Zampa"), X, 7.f, 1.f, FRotator(0.f, (X - 22.f) * 1.2f, 0.f), 0.8f); }
		Pair(P + TEXT("Motore"), 6.f, 11.5f, 8.f, FRotator::ZeroRotator, 0.9f);
	}
	// LA NAVETTA A CUBETTI nell'hangar, col muso verso il portellone di destra (e' la tua nave personale: F per partire)
	if (AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this))
	{
		TMap<FIntVector, uint8> Sh;
		GetShuttleBlocks(Sh, Fac);
		UEyeBlockMesh* M = EyeShuttle::Make(this, MountRoot, Fac);
		const FQuat Q = YawQ * FRotator(0.f, 90.f, 0.f).Quaternion();
		// il centro della navetta (6, 4 dei suoi blocchi) sul centro dell'hangar, il fondo sul pavimento (z 2)
		M->SetRelativeLocationAndRotation(ShipLocal(FVector(18.f, 10.f, 2.f)) - Q.RotateVector(FVector(6.f, 4.f, 0.f) * EyeTerra::VoxelSize), Q);
		FLookPart& I = LookInfo.AddDefaulted_GetRef();
		M->bForceMipStreaming = true;
		I.Comp = LookParts.Add(M);
		I.Box = FBox(FVector(0.f, 0.f, 0.f), FVector(12.f, 8.f, 6.f) * EyeTerra::VoxelSize);
		I.MaxHP = I.HP = 300.f;
		I.Anchor = FIntVector(18, 10, 1);
		I.bAnchor = LookSolidAt(I.Anchor);
		LookShuttle = M;
		// (Claude di Manu) solida cubo per cubo per chi cammina, anche in volo: i suoi cubi cadono giusti nella griglia della nave.
		const FVector Mid = ShipLocal(FVector(18.f, 10.f, 2.f));
		auto Add = [&](int32 X, int32 Y, int32 Z) { ShuttleSolids.Add(AEyeVoxelWorld::ToVoxel(Mid + Q.RotateVector((FVector(X, Y, Z) + FVector(0.5f) - FVector(6.f, 4.f, 0.f)) * EyeTerra::VoxelSize))); };
		for (const TPair<FIntVector, uint8>& C : Sh) { Add(C.Key.X, C.Key.Y, C.Key.Z); }
		// il cruscotto e le consolle attorno al sedile (il dietro resta aperto: ci si siede da li')
		for (int32 y = 8; y <= 11; ++y) for (int32 z = 3; z <= 4; ++z)
		{
			for (int32 x = 55; x <= 56; ++x) { SeatSolids.Add(ShipToWorld(x, y, z)); }
			if (y == 8 || y == 11) { SeatSolids.Add(ShipToWorld(54, y, z)); }
		}
		RefreshWalkSolids();
	}
	// L'ARMERIA: le armi della fazione appese alla rastrelliera (parete di sinistra, x 36..42 del progetto = 26..32 fisiche)
	const TCHAR* GunL = Fac == 0 ? TEXT("AN_") : (Fac == 1 ? TEXT("AO_") : TEXT("AV_"));
	static const TCHAR* Guns[6] = { TEXT("Fucile"), TEXT("Mitra"), TEXT("Cecchino"), TEXT("Razzo"), TEXT("Pistola"), TEXT("Fucile") };
	for (int32 g = 0; g < 6; ++g)
	{
		const float X = 26.8f + (g % 2) * 3.f;
		const float Z = 3.6f + (g / 2) * 1.1f;
		Put(FString(GunL) + Guns[g], FVector(X, 2.3f, Z), FRotator(0.f, 0.f, 90.f), 1.f, false);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeShipLook: fazione %d, %d pezzi"), Fac, LookParts.Num());
}

void AEyeTerraBase::RefreshWalkSolids()
{
	WalkSolids = SeatSolids;
	if (IsShuttleHome()) { WalkSolids.Append(ShuttleSolids); }
}

bool AEyeTerraBase::FreeFromSolids(FVector& Feet, const FVector& Half) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || WalkSolids.Num() == 0) { return false; }
	W->SetWalkSolids(&WalkSolids);
	bool bMoved = false;
	if (W->BoxBlocked(Feet, Half))
	{
		W->SetWalkSolids(nullptr);
		const bool bWalls = W->BoxBlocked(Feet, Half);   // incastrato anche nei muri: non e' colpa nostra
		W->SetWalkSolids(&WalkSolids);
		for (int32 R = 1; R <= 28 && !bWalls && !bMoved; ++R)
		{
			for (int32 A = 0; A < 16 && !bMoved; ++A)
			{
				const float An = A * 2.f * PI / 16.f;
				const FVector Try = Feet + FVector(FMath::Cos(An), FMath::Sin(An), 0.f) * (R * 25.f);
				// un posto libero col pavimento sotto
				if (!W->BoxBlocked(Try, Half) && W->BoxBlocked(Try - FVector(0.f, 0.f, 60.f), Half)) { Feet = Try; bMoved = true; }
			}
		}
	}
	W->SetWalkSolids(nullptr);
	return bMoved;
}

bool AEyeTerraBase::LookReadyAt(const FIntVector& L) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	return W && W->IsGeneratedAt(AEyeVoxelWorld::VoxelCenter(ShipToWorld(L.X, L.Y, L.Z)));
}

bool AEyeTerraBase::LookSolidAt(const FIntVector& L) const
{
	const FIntVector V = ShipToWorld(L.X, L.Y, L.Z);
	if (bFlying) { return ShipCells.Contains(V); }
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	return W && W->IsSolid(V);
}

void AEyeTerraBase::BreakLook(int32 i, bool bFx)
{
	if (!LookInfo.IsValidIndex(i) || LookInfo[i].bGone) { return; }
	FLookPart& P = LookInfo[i];
	UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
	P.bGone = true;
	P.HP = 0.f;
	if (!C) { return; }
	if (C == LookShuttle) { LookShuttle = nullptr; RefreshWalkSolids(); }
	LookSpin.Remove(Cast<UStaticMeshComponent>(C));
	// si stacca dalla nave e cade: la spinta dell'esplosione, la velocita' della nave, un giro storto
	const FVector At = C->Bounds.Origin;
	C->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	P.bFalling = true;
	P.FallT = 0.f;
	P.Vel = (bFlying ? GetShipVelocity() : FVector::ZeroVector) + (At - GetShipCenter()).GetSafeNormal() * 900.f + FVector(0.f, 0.f, 500.f);
	P.Spin = FRotator(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-60.f, 60.f)) * 0.02f;
	if (bFx)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Fireball(At, 300.f);
			FX->Sparks(At, FVector::UpVector, 20, FLinearColor(1.f, 0.6f, 0.2f), 1500.f);
			FX->Flash(At, FLinearColor(1.f, 0.5f, 0.15f), 25.f, 6000.f, 0.3f);
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 1.f, 0.8f, 15000.f); }
		AEyeSurvivor::Shake(this, At, 0.4f, 6000.f);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeShipLook: il pezzo %d e' saltato"), i);
}

namespace
{
	/** La forma solida di un pezzo, nelle misure del modello: la scatola (un po' stretta, i modelli non sono pieni) o l'anello. */
	bool LocalPush(const FBox& B0, uint8 Shape, FVector& L, float R)
	{
		if (Shape == 1)
		{
			// l'anello d'oro attorno all'asse X: raggio 560, il tubo ~60
			const FVector2D YZ(L.Y, L.Z);
			const float D = YZ.Size();
			if (D < 1.f) { return false; }
			const FVector OnRing(0.f, L.Y / D * 560.f, L.Z / D * 560.f);
			const FVector Off = L - OnRing;
			const float Dist = Off.Size();
			const float Need = 60.f + R;
			if (Dist >= Need || Dist < 0.01f) { return false; }
			L = OnRing + Off / Dist * Need;
			return true;
		}
		if (!B0.IsValid) { return false; }
		const FVector Ctr = B0.GetCenter(), Ext = B0.GetExtent() * 0.85f;
		const FVector Q = L - Ctr;
		const FVector Cl(FMath::Clamp(Q.X, -Ext.X, Ext.X), FMath::Clamp(Q.Y, -Ext.Y, Ext.Y), FMath::Clamp(Q.Z, -Ext.Z, Ext.Z));
		const FVector D = Q - Cl;
		const float Dist = D.Size();
		if (Dist >= R) { return false; }
		if (Dist > 0.01f) { L = Ctr + Cl + D / Dist * R; return true; }
		// dentro: fuori dalla faccia piu' vicina
		const FVector In(Ext.X - FMath::Abs(Q.X), Ext.Y - FMath::Abs(Q.Y), Ext.Z - FMath::Abs(Q.Z));
		FVector N = FVector::ZeroVector;
		float Pen = 0.f;
		if (In.X <= In.Y && In.X <= In.Z) { N.X = Q.X >= 0.f ? 1.f : -1.f; Pen = In.X; }
		else if (In.Y <= In.Z) { N.Y = Q.Y >= 0.f ? 1.f : -1.f; Pen = In.Y; }
		else { N.Z = Q.Z >= 0.f ? 1.f : -1.f; Pen = In.Z; }
		L += N * (Pen + R);
		return true;
	}
}

bool AEyeTerraBase::PushLook(FVector& Center, float Radius) const
{
	bool bAny = false;
	for (const FLookPart& P : LookInfo)
	{
		if (P.bGone) { continue; }
		const UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
		if (!C || !C->IsVisible()) { continue; }
		if (C == LookShuttle && Radius < 100.f) { continue; }   // chi cammina la trova nei blocchi (GetWalkSolids)
		if (FVector::DistSquared(C->Bounds.Origin, Center) > FMath::Square(C->Bounds.SphereRadius + Radius)) { continue; }
		const FTransform T = C->GetComponentTransform();
		const float S = FMath::Max(0.01f, T.GetScale3D().GetAbsMax());
		FVector L = T.InverseTransformPosition(Center);
		if (LocalPush(P.Box, P.Shape, L, Radius / S)) { Center = T.TransformPosition(L); bAny = true; }
	}
	return bAny;
}

int32 AEyeTerraBase::RayLook(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist) const
{
	int32 Best = -1;
	OutDist = MaxDist;
	for (int32 i = 0; i < LookInfo.Num(); ++i)
	{
		const FLookPart& P = LookInfo[i];
		if (P.bGone) { continue; }
		const UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
		if (!C || !C->IsVisible() || FMath::PointDistToLine(C->Bounds.Origin, Dir, Start) > C->Bounds.SphereRadius) { continue; }
		const float T0 = FMath::Max(0.f, FVector::DotProduct(C->Bounds.Origin - Start, Dir) - C->Bounds.SphereRadius);
		const float T1 = FMath::Min(OutDist, FVector::DotProduct(C->Bounds.Origin - Start, Dir) + C->Bounds.SphereRadius);
		// a passi di 25 cm dentro la sfera del pezzo: dove la sua forma solida comincia
		const FTransform T = C->GetComponentTransform();
		const float S = FMath::Max(0.01f, T.GetScale3D().GetAbsMax());
		for (float D = T0; D <= T1; D += 25.f)
		{
			FVector L = T.InverseTransformPosition(Start + Dir * D);
			if (LocalPush(P.Box, P.Shape, L, 1.f / S)) { OutDist = D; Best = i; break; }
		}
	}
	return Best;
}

void AEyeTerraBase::HitLook(int32 i, float Damage, const FVector& At)
{
	if (!LookInfo.IsValidIndex(i) || LookInfo[i].bGone || Damage <= 0.f) { return; }
	FLookPart& P = LookInfo[i];
	P.HP -= Damage;
	P.Flash = 1.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, (At - GetShipCenter()).GetSafeNormal(), 6, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	if (LookParts.IsValidIndex(P.Comp)) { EyeCarve::Hit(Cast<UStaticMeshComponent>(LookParts[P.Comp].Get()), At, FMath::Clamp(Damage * 1.5f, 40.f, 300.f)); }   // (Claude di Manu) si vedono i cubi dentro
	if (LookParts.IsValidIndex(P.Comp)) { if (UEyeBlockMesh* BM = Cast<UEyeBlockMesh>(LookParts[P.Comp].Get())) { BM->Blast(At, FMath::Clamp(Damage * 0.8f, 14.f, 160.f)); } }
	if (P.HP <= 0.f) { BreakLook(i, true); }
}

void AEyeTerraBase::BlastLook(const FVector& At, float Radius, float Damage)
{
	for (int32 i = 0; i < LookInfo.Num(); ++i)
	{
		const FLookPart& P = LookInfo[i];
		const UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
		if (P.bGone || !C || !C->IsVisible()) { continue; }
		const float D = FVector::Dist(At, C->Bounds.Origin) - C->Bounds.SphereRadius * 0.6f;
		if (D > Radius) { continue; }
		HitLook(i, Damage * (D <= 0.f ? 1.f : 0.5f), At);
	}
}

void AEyeTerraBase::GetShuttleBlocks(TMap<FIntVector, uint8>& Out, int32 Fac)
{
	// 12 blocchi di lungo (x, muso a +X), 8 di largo (y, ali comprese: passa dal portellone), 6 di alto (z)
	EyeShuttle::Coarse(Out, Fac);
}
