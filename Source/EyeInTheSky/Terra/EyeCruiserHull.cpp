// EYE IN THE SKY - (Claude di Manu) LO SCAFO DEGLI INCROCIATORI, RIFATTO. Prima era vuoto, a piani da 12 m con porte che dal
// vero erano fessure, un ascensore e una botola: ci si perdeva e si restava chiusi dentro. Ora lo scafo e' PIENO (si rompe
// comunque pezzo per pezzo) e sul dorso ha una TERRAZZA PIANA su cui poggia il ponte da visitare (Space/EyeCruiserDeck.cpp).
// Qui: la terrazza, il pozzo che si apre quando il ponte nasce, chi sta in piedi sullo scafo mentre si muove, il ritorno in plancia.
#include "Terra/EyeSkyWar.h"
#include "Core/EyeAssets.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeDeckPlan.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"

namespace
{
	constexpr float HVS = EyeTerra::VoxelSize;
	constexpr float DeckHalfX = FEyeDeckPlan::Len * 0.5f * HVS, DeckHalfY = FEyeDeckPlan::Wid * 0.5f * HVS;
	constexpr float TerraceX = DeckHalfX + (FEyeDeckPlan::ApronX + FEyeDeckPlan::Kerb) * HVS + 100.f;
	constexpr float TerraceY = DeckHalfY + (FEyeDeckPlan::ApronY + FEyeDeckPlan::Kerb) * HVS + 100.f;
}

// dove mettere il ponte (x locale allo scafo): sul dorso, dove passa meno roba dei pezzi di Blender e lo scafo e' piu' piatto
float AEyeSkyWar::BestDeckX(const FEyeCapital& C, const UEyeBlockMesh* M, float HalfX, float HalfY, float Height) const
{
	TArray<FVector> Pts;
	EyeCruiser::SolidPoints(C.Parts, Pts);
	Pts.RemoveAllSwap([HalfY](const FVector& P) { return FMath::Abs(P.Y) > HalfY + 300.f || P.Z < 0.f; });
	TMap<FIntPoint, float> Tops;
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
	{
		if (FMath::Abs((It.Key.Y + 0.5f) * M->Res) > HalfY) { continue; }
		float& T = Tops.FindOrAdd(FIntPoint(It.Key.X, It.Key.Y), -1e9f);
		T = FMath::Max(T, (It.Key.Z + 1) * M->Res);
	}
	float Best = C.Hull.GetCenter().X, BestCost = 1e30f;
	int32 BestHit = 0;
	for (float X = C.Hull.Min.X + HalfX + 2000.f; X <= C.Hull.Max.X - HalfX - 2000.f; X += 500.f)
	{
		TArray<float> Z;
		for (const TPair<FIntPoint, float>& T : Tops) { if (FMath::Abs((T.Key.X + 0.5f) * M->Res - X) <= HalfX) { Z.Add(T.Value); } }
		if (Z.Num() < 4) { continue; }
		Z.Sort();
		const float F = Z[Z.Num() / 2];
		int32 Hit = 0;
		for (const FVector& P : Pts) { Hit += FMath::Abs(P.X - X) < HalfX + 300.f && P.Z > F && P.Z < F + Height + 900.f; }
		const float Cost = Hit * 50.f + (Z.Last() - Z[0]) * 0.1f + FMath::Abs(X - C.Hull.GetCenter().X) * 0.02f;
		if (Cost < BestCost) { BestCost = Cost; Best = X; BestHit = Hit; }
	}
	UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, ponte a x %.0f m dal centro (costo %.0f, punti dei pezzi che lo toccano %d)"), CapitalName(C.Side), Best / 100.f, BestCost, BestHit);
	return Best;
}

// LA LUCE DEL PIANETA (Claude di Manu): il terreno al sole rimanda in su un quinto della luce. Una luce sola, dal basso, senza ombre, su un canale
// suo (1): la prendono solo gli incrociatori coi loro pezzi, di qualunque materiale. Segue il sole: di notte sparisce, in orbita e' piu' debole.
void AEyeSkyWar::PlanetBounce()
{
	static const float Much = [] { float V = 1.f; FParse::Value(FCommandLine::Get(), TEXT("EyeRimbalzo="), V); return V; }();
	if (Capitals.Num() == 0 || Much <= 0.f) { return; }
	if (!Bounce)
	{
		Bounce = NewObject<UDirectionalLightComponent>(this);
		Bounce->SetupAttachment(RootComponent);
		Bounce->SetMobility(EComponentMobility::Movable);
		Bounce->SetUsingAbsoluteRotation(true);
		Bounce->SetRelativeRotation(FRotator(82.f, 40.f, 0.f));   // verso l'alto
		Bounce->SetCastShadows(false);
		Bounce->bAtmosphereSunLight = false;
		Bounce->bAllowMegaLights = false;
		Bounce->bAffectTranslucentLighting = false;
		Bounce->VolumetricScatteringIntensity = 0.f;
		Bounce->SpecularScale = 0.25f;   // luce larga: niente puntini lucidi
		Bounce->LightingChannels.bChannel0 = false;
		Bounce->LightingChannels.bChannel1 = true;
		Bounce->SetIntensity(0.f);
		Bounce->RegisterComponent();
		TArray<USceneComponent*> Kids;
		for (const FEyeCapital& C : Capitals)
		{
			if (!C.Root) { continue; }
			C.Root->GetChildrenComponents(true, Kids);
			for (USceneComponent* S : Kids) { if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(S)) { P->SetLightingChannels(true, true, false); } }
		}
	}
	AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	if (!Sky) { return; }
	const float Up = FMath::Clamp((float)Sky->GetSunDir().Z * 1.6f + 0.12f, 0.f, 1.f);
	const float E = Much * 0.30f * Sky->GetLook().SunIntensity * Up * FMath::Lerp(1.f, 0.45f, AEyeTerraSpace::SkyAlpha(this));
	if (FMath::Abs(E - Bounce->Intensity) > 0.02f) { Bounce->SetIntensity(E); }
	const bool bOn = E > 0.03f;
	if (Bounce->IsVisible() != bOn) { Bounce->SetVisibility(bOn); }
	const FLinearColor Tint = FMath::Lerp(FLinearColor(1.f, 0.90f, 0.78f), Sky->GetLook().SunColor, 0.4f);
	if (!Bounce->GetLightColor().Equals(Tint, 0.02f)) { Bounce->SetLightColor(Tint); }
}

// una volta sola, alla nascita: il dorso si spiana sotto il ponte e il dentro prende i colori della fazione (si vede dai buchi)
void AEyeSkyWar::SolidCapital(FEyeCapital& C)
{
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || M->Cells.Num() < 100) { return; }
	const float Res = M->Res;
	C.DeckX = BestDeckX(C, M, TerraceX, TerraceY, FEyeDeckPlan::Storey * 2.f * HVS);
	auto InX = [&](int32 X) { return (X + 1) * Res > C.DeckX - TerraceX && X * Res < C.DeckX + TerraceX; };
	auto InY = [&](int32 Y) { return (Y + 1) * Res > -TerraceY && Y * Res < TerraceY; };
	TMap<FIntPoint, int32> Tops;
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
	{
		if (!InX(It.Key.X) || !InY(It.Key.Y)) { continue; }
		int32& T = Tops.FindOrAdd(FIntPoint(It.Key.X, It.Key.Y), MIN_int32);
		T = FMath::Max(T, It.Key.Z + 1);
	}
	if (Tops.Num() < 4) { return; }
	TArray<int32> Z;
	Tops.GenerateValueArray(Z);
	Z.Sort();
	const int32 Top = Z[Z.Num() / 2];
	int32 Cut = 0, Added = 0;
	for (auto It = M->Cells.CreateIterator(); It; ++It) { if (It.Key().Z >= Top && InX(It.Key().X) && InY(It.Key().Y)) { It.RemoveCurrent(); ++Cut; } }
	for (const TPair<FIntPoint, int32>& T : Tops)
	{
		if (T.Value >= Top) { continue; }
		const UEyeBlockMesh::FCell Like = M->Cells.FindChecked(FIntVector(T.Key.X, T.Key.Y, T.Value - 1));
		for (int32 z = T.Value; z < Top; ++z) { M->Cells.Add(FIntVector(T.Key.X, T.Key.Y, z), Like); ++Added; }
	}
	// (le luci piccole erano un cubetto solo che sporgeva: sulla pelle liscia diventavano bernoccoli gialli. Le finestre le fa M_Scafo)
	{
		TArray<FIntVector> Knobs;
		static const FIntVector Six[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
		{
			int32 Near = 0;
			for (const FIntVector& D : Six) { Near += M->Cells.Contains(It.Key + D) ? 1 : 0; }
			if (Near <= 2) { Knobs.Add(It.Key); }
		}
		for (const FIntVector& X : Knobs) { M->Cells.Remove(X); }
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, tolti %d cubetti isolati"), CapitalName(C.Side), Knobs.Num());
	}
	C.DeckTop = Top * Res;
	C.bTerrace = true;
	// il dentro: scuro con le vene accese
	const FLinearColor Dark = C.Side == 0 ? FLinearColor(0.10f, 0.05f, 0.045f) : (C.Side == 1 ? FLinearColor(0.30f, 0.24f, 0.13f) : FLinearColor(0.14f, 0.05f, 0.07f));
	const FLinearColor Lit = C.Side == 0 ? FLinearColor(1.f, 0.28f, 0.08f) : (C.Side == 1 ? FLinearColor(1.f, 0.78f, 0.3f) : FLinearColor(0.35f, 1.f, 0.3f));
	for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
	{
		const FIntVector K = It.Key;
		if (!M->Cells.Contains(K + FIntVector(1, 0, 0)) || !M->Cells.Contains(K - FIntVector(1, 0, 0)) || !M->Cells.Contains(K + FIntVector(0, 1, 0))
			|| !M->Cells.Contains(K - FIntVector(0, 1, 0)) || !M->Cells.Contains(K + FIntVector(0, 0, 1)) || !M->Cells.Contains(K - FIntVector(0, 0, 1))) { continue; }
		const bool bLit = ((uint32(K.X * 73856093) ^ uint32(K.Y * 19349663) ^ uint32(K.Z * 83492791)) & 7) == 0;
		It.Value.Color = bLit ? Lit : Dark;
		It.Value.Emissive = bLit ? 1.2f : 0.f;
		It.Value.Pattern = 0;
	}
	// i cubetti da 4 m sono fatti di pezzi da 1 m: sono quelli che si staccano (Terra/EyeBlocks)
	M->Fine = 4;
	M->Remember();
	// LA PELLE: da fuori e' una nave vera, liscia, con le sue lamiere; i cubetti si vedono dove la rompi. La terrazza del ponte resta dritta
	if (UMaterialInterface* Sk = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaPelle")) ? nullptr : EyeAssets::Material(TEXT("M_Scafo")))
	{
		const double T0 = FPlatformTime::Seconds();
		M->SetSkin(Sk, C.Side, FBox(FVector(C.DeckX - TerraceX - Res, -TerraceY - Res, C.DeckTop - 1.f), FVector(C.DeckX + TerraceX + Res, TerraceY + Res, C.DeckTop + 1.f)));
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, pelle fatta in %.0f ms"), CapitalName(C.Side), (FPlatformTime::Seconds() - T0) * 1000.0);
	}
	else { M->Bevel(); M->Remember(); }
	M->Rebuild();
	UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: %s, terrazza a %.0f m sopra il centro (%d cubetti spianati, %d aggiunti)"), CapitalName(C.Side), C.DeckTop / 100.f, Cut, Added);
}

FVector AEyeSkyWar::GetDeckTop(int32 i) const
{
	if (!Capitals.IsValidIndex(i) || !Capitals[i].Root) { return FVector::ZeroVector; }
	return Capitals[i].Root->GetComponentTransform().TransformPosition(FVector(Capitals[i].DeckX, 0.f, Capitals[i].DeckTop));
}

bool AEyeSkyWar::IsDeckReady(int32 i) const
{
	if (!Capitals.IsValidIndex(i)) { return false; }
	const FEyeCapital& C = Capitals[i];
	if (!C.Root || !C.bTerrace || C.bSinking || C.bBase || i >= 3 || CommandCap == i || (!bNetCopy && !C.bHeld) || C.CallT > 0.f) { return false; }   // in missione no
	if (C.bDeck) { return true; }
	if (bNetCopy)
	{
		// chi e' entrato: lo scafo deve essere arrivato dove lo tiene chi ospita, e nessuno lo guida
		const AEyeNetState* NS = AEyeNetState::Get(this);
		if (!NS || !NS->Sky.Caps.IsValidIndex(i) || NS->Sky.Caps[i].Commander >= 0 || FVector::DistSquared(NS->Sky.Caps[i].Pos, C.Root->GetComponentLocation()) > 9.f) { return false; }
	}
	else if (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0) { return false; }
	const FRotator R = C.Root->GetComponentRotation();
	const float Y = FRotator::NormalizeAxis(R.Yaw);
	const float Off = FMath::Min(FMath::Abs(Y), FMath::Abs(180.f - FMath::Abs(Y)));
	return Off < 0.3f && FMath::Abs(R.Pitch) < 0.3f && FMath::Abs(R.Roll) < 0.3f;
}

/** Il ponte nasce: dallo scafo spariscono i cubetti dove stanno i due piani di sotto (tornano quando il ponte se ne va). */
bool AEyeSkyWar::MakeDeck(int32 i, FVector& OutTop, int32& OutDir)
{
	if (!IsDeckReady(i)) { return false; }
	FEyeCapital& C = Capitals[i];
	UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M) { return false; }
	OutDir = FMath::Abs(FRotator::NormalizeAxis(C.Root->GetComponentRotation().Yaw)) < 90.f ? 1 : -1;
	if (!C.bDeck)
	{
		// dritto al millimetro
		const FRotator Flat(0.f, OutDir > 0 ? 0.f : 180.f, 0.f);
		FVector At = C.Root->GetComponentLocation();
		if (bNetCopy) { At = AEyeNetState::Get(this)->Sky.Caps[i].Pos; } else { C.HeldRot = Flat; }
		C.Root->SetWorldLocationAndRotation(At, Flat);
		TArray<FIntVector> Pit;
		const float Res = M->Res, Low = C.DeckTop - FEyeDeckPlan::Floor(2) * HVS;
		for (int32 x = FMath::FloorToInt((C.DeckX - DeckHalfX) / Res); x * Res < C.DeckX + DeckHalfX; ++x)
		for (int32 y = FMath::FloorToInt(-DeckHalfY / Res); y * Res < DeckHalfY; ++y)
		for (int32 z = FMath::FloorToInt(Low / Res); z * Res < C.DeckTop; ++z) { Pit.Add(FIntVector(x, y, z)); }
		C.DeckCarved.Reset();
		M->Take(Pit, C.DeckCarved);
		C.bDeck = true;
		UE_LOG(LogTemp, Display, TEXT("EyeSkyWar: ponte su %s, dorso a %.0f m sopra il centro, pozzo di %d cubetti, prua %d"), CapitalName(C.Side), C.DeckTop / 100.f, C.DeckCarved.Num(), OutDir);
	}
	OutTop = GetDeckTop(i);
	return true;
}

void AEyeSkyWar::ClearDeck(int32 i)
{
	if (!Capitals.IsValidIndex(i) || !Capitals[i].bDeck) { return; }
	FEyeCapital& C = Capitals[i];
	C.bDeck = false;
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root); M && !C.bSinking) { M->Give(C.DeckCarved); }
	C.DeckCarved.Empty();
}

// i segnalini dell'HUD: la pista per chi vola, i portoni per chi e' a piedi li' fuori
void AEyeSkyWar::GetEntrances(const FVector& From, TArray<FEyeEntrance>& Out) const
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const bool bFlying = Me && Me->IsRiding();
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		if (!C.Root || C.bSinking || C.bBase || !C.bTerrace || !C.Root->IsVisible() || CommandCap == i || C.CallT > 0.f) { continue; }
		const FVector Top = GetDeckTop(i);
		if (FVector::DistSquared(Top, From) > FMath::Square(bFlying ? 200000.f : 60000.f)) { continue; }
		const AEyeSpacePirateShip* D = C.bDeck ? AEyeSpacePirateShip::OfCapital(this, i) : nullptr;
		if (D && D->ContainsFeet(From))
		{
			// gia' a bordo: da dentro la strada per uscire
			FVector At; FString Name;
			if (D->WayOut(From, At, Name)) { Out.Add({ At, C.Side, Name }); }
			continue;
		}
		if (bFlying || !D) { Out.Add({ Top + FVector(0.f, 0.f, 1500.f), C.Side, FString(CapitalName(C.Side)) + TEXT(": PISTA") }); continue; }
		// il portone piu' vicino a chi e' in piedi sullo scafo
		float Best = 1e12f; FVector At = Top;
		for (const AEyeSpacePirateShip::FGate& G : D->GetGates()) { const FVector W = D->ToWorld(FVector(G.X, G.Y, D->DeckZ + 4.f)); const float Q = FVector::DistSquared(W, From); if (Q < Best) { Best = Q; At = W; } }
		Out.Add({ At, C.Side, FString(TEXT("INGRESSO")) });
	}
}

// ---------------------------------------------------------------------------
// Lo scafo si muove: chi ci sta in piedi va con lui (prima restava indietro, o non lo faceva raddrizzare)
// ---------------------------------------------------------------------------
void AEyeSkyWar::MoveCapital(int32 i, const FVector& Pos, const FRotator& Rot)
{
	FEyeCapital& C = Capitals[i];
	const FTransform Old = C.Root->GetComponentTransform();
	C.Root->SetWorldLocationAndRotation(Pos, Rot);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);   // ognuno muove il suo giocatore
	if (!Me || Me->IsDead() || Me->IsRiding() || (Old.GetLocation() - Pos).IsNearlyZero(0.01) && Old.GetRotation().AngularDistance(Rot.Quaternion()) < 1e-6) { return; }
	const FVector L = Old.InverseTransformPositionNoScale(Me->GetActorLocation());
	if (!C.Hull.ExpandBy(FVector(600.f, 600.f, 3500.f)).IsInside(L) || FVector::DistSquared(Old.GetLocation(), Pos) > FMath::Square(5000.f)) { return; }
	const FVector W = C.Root->GetComponentTransform().TransformPositionNoScale(L);
	Me->SetActorLocation(W);
	const FRotator V = Me->GetView();
	Me->SetView(V.Yaw + FRotator::NormalizeAxis(Rot.Yaw - Old.Rotator().Yaw), V.Pitch);
}

void AEyeSkyWar::CrushUnder(const FEyeCapital& C)
{
	const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
	if (!M || bNetCopy || C.SinkT < 0.5f) { return; }
	const FTransform T = C.Root->GetComponentTransform();
	for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || It->IsRiding() || It->GetDriving()) { continue; }
		const FVector L = T.InverseTransformPositionNoScale(It->GetActorLocation() + FVector(0.f, 0.f, 100.f));
		if (!C.Hull.IsInside(L)) { continue; }
		// proprio dentro il ferro: il pezzo dove sta il petto e quelli attorno sono pieni (sul bordo spinge fuori EyeSolid)
		bool bIn = M->SolidAt(L);
		for (int32 a = 0; a < 3 && bIn; ++a) { FVector D(0.f); D[a] = 90.f; bIn = M->SolidAt(L + D) && M->SolidAt(L - D); }
		if (bIn) { UE_LOG(LogTemp, Display, TEXT("EyeRelitto: un giocatore schiacciato sotto lo scafo")); It->TakeDamage(5000.f, FDamageEvent(), nullptr, this); }
	}
}

bool AEyeSkyWar::InWreckIron(const FVector& Feet) const
{
	for (const FEyeCapital& C : Capitals)
	{
		if (!C.Root || !C.Root->IsVisible() || (!C.bSinking && !C.bCrashed)) { continue; }
		const FTransform T = C.Root->GetComponentTransform();
		if (!C.Hull.ExpandBy(200.f).IsInside(T.InverseTransformPositionNoScale(Feet))) { continue; }
		const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
		for (const float Hz : { 40.f, 100.f, 160.f }) { if (M && M->SolidAt(T.InverseTransformPositionNoScale(Feet + FVector(0.f, 0.f, Hz)))) { return true; } }
	}
	return false;
}

bool AEyeSkyWar::WreckNear(const FVector& P) const
{
	for (const FEyeCapital& C : Capitals) { if (C.bCrashed && C.Root && C.Hull.ExpandBy(300.f).IsInside(C.Root->GetComponentTransform().InverseTransformPositionNoScale(P))) { return true; } }
	for (const FSkyWreck& Wr : Wrecks) { if (Wr.Dead <= 0.f && Wr.Root && FVector::DistSquared(Wr.Root->GetComponentLocation(), P) < FMath::Square(2800.f)) { return true; } }
	return false;
}

// ---------------------------------------------------------------------------
// Le navi dei pirati e dei generali passavano dentro la plancia mentre ci camminavi: ora il ponte e lo scafo sono pieni anche per loro
// ---------------------------------------------------------------------------
bool AEyeSkyWar::KeepClear(FVector& Center, float Radius) const
{
	bool bMoved = false;
	for (const FEyeCapital& C : Capitals)
	{
		if (!C.Root || !C.Root->IsVisible()) { continue; }
		const FTransform T = C.Root->GetComponentTransform();
		FVector L = T.InverseTransformPositionNoScale(Center);
		if (!C.Hull.ExpandBy(Radius + 3000.f).IsInside(L)) { continue; }
		// il ponte da visitare con la sua pista: una scatola, dal dorso a 30 m piu' su
		if (C.bTerrace)
		{
			const float HX = TerraceX + Radius, HY = TerraceY + Radius;
			const float Lo = C.DeckTop - 1500.f - Radius, Hi = C.DeckTop + 3000.f + Radius * 0.5f;
			const float DX = L.X - C.DeckX;
			if (FMath::Abs(DX) < HX && FMath::Abs(L.Y) < HY && L.Z > Lo && L.Z < Hi)
			{
				// fuori dalla parte piu' vicina, mai verso il basso (li' c'e' lo scafo)
				const float Up = Hi - L.Z, SideY = HY - FMath::Abs(L.Y), SideX = HX - FMath::Abs(DX);
				if (Up <= SideY && Up <= SideX) { L.Z = Hi; }
				else if (SideY <= SideX) { L.Y = L.Y < 0.f ? -HY : HY; }
				else { L.X = C.DeckX + (DX < 0.f ? -HX : HX); }
				Center = T.TransformPositionNoScale(L);
				bMoved = true;
			}
		}
		bMoved |= EyeSolid::PushFromBlocks(EyeBlocks::MeshOf(C.Root), Center, FMath::Min(Radius, 1600.f));
	}
	return bMoved;
}

// ---------------------------------------------------------------------------
// Dallo scafo si risale sempre: il dorso scende a gradoni da 4 m e dalla terrazza si puo' saltare giu'
// ---------------------------------------------------------------------------
void AEyeSkyWar::UpdateClimbBack()
{
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!Me || !PC || Me->IsDead() || Me->IsRiding() || Me->GetDriving() || Me->IsInMenu()) { return; }
	const FVector Feet = Me->GetActorLocation();
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		if (!C.Root || C.bSinking || !C.bDeck || C.CallT > 0.f || CommandCap == i) { continue; }
		const FVector Lc = C.Root->GetComponentTransform().InverseTransformPositionNoScale(Feet);
		if (!C.Hull.ExpandBy(400.f).IsInside(Lc)) { continue; }
		const AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, i);
		const UEyeBlockMesh* M = EyeBlocks::MeshOf(C.Root);
		if (!D || !M || D->ContainsFeet(Feet) && D->LevelAt(Feet) == FEyeDeckPlan::Roof) { return; }
		const float Terrace = D->ToWorld(FVector(0.f, 0.f, FEyeDeckPlan::Floor(2))).Z;
		// in piedi sullo scafo (non dentro il ponte), e piu' in basso di un salto dalla terrazza
		if (Feet.Z > Terrace - 130.f || !(M->SolidAt(Lc - FVector(0.f, 0.f, 45.f)) || M->SolidAt(Lc - FVector(0.f, 0.f, 90.f)) || M->SolidAt(Lc - FVector(0.f, 0.f, 220.f)))) { return; }   // (anche a meta' di un salto)
		const FVector S = D->ToShip(Feet);
		if (S.X > 0.f && S.X < D->Len && S.Y > 0.f && S.Y < D->Wid) { return; }   // e' nei piani di sotto: la' ci sono le scale
		if (Time - ClimbHint > 0.5f) { ClimbHint = Time; Me->ShowMessage(TEXT("[F] RISALI SULLA TERRAZZA"), 0.6f); }
		if (!PC->WasInputKeyJustPressed(EKeys::F)) { return; }
		// il punto libero della terrazza piu' vicino
		float Best = 1e12f;
		FVector At = FVector::ZeroVector;
		for (int32 y = -FEyeDeckPlan::ApronY + 3; y < D->Wid + FEyeDeckPlan::ApronY - 3; ++y)
		{
			for (int32 x = -FEyeDeckPlan::ApronX + 3; x < D->Len + FEyeDeckPlan::ApronX - 3; ++x)
			{
				if (x > -4 && x < D->Len + 4 && y > -4 && y < D->Wid + 4) { continue; }
				const float Q = FMath::Square(x + 0.5f - S.X) + FMath::Square(y + 0.5f - S.Y);
				if (Q < Best && D->IsWalkable(x + 0.5f, y + 0.5f, 2)) { Best = Q; At = D->ToWorld(FVector(x + 0.5f, y + 0.5f, FEyeDeckPlan::Floor(2))); }
			}
		}
		if (Best < 1e11f)
		{
			Me->Teleport(At + FVector(0.f, 0.f, 8.f));
			Me->SetView((D->ToWorld(FVector(D->Len * 0.5f, D->Wid * 0.5f, 0.f)) - At).Rotation().Yaw, 0.f);
			UE_LOG(LogTemp, Display, TEXT("EyePista: risalito dallo scafo sulla terrazza (era %.0f cm piu' sotto)"), Terrace - Feet.Z);
		}
		return;
	}
}

// ---------------------------------------------------------------------------
// Lasciato il comando: si resta a guardare da fuori finche' lo scafo e' dritto e il ponte e' tornato, poi in plancia
// ---------------------------------------------------------------------------
void AEyeSkyWar::UpdateSeating(float Dt)
{
	AEyeSurvivor* P = Seating.Get();
	if (!P) { return; }
	SeatingT += Dt;
	const bool bOk = Capitals.IsValidIndex(SeatingCap) && Capitals[SeatingCap].Root;
	AEyeSpacePirateShip* In = bOk ? AEyeSpacePirateShip::OfCapital(this, SeatingCap) : nullptr;
	const bool bLost = !bOk || Capitals[SeatingCap].bSinking || P->IsDead();
	if (!In && !bLost && SeatingT < 16.f)
	{
		const FVector Pos = Capitals[SeatingCap].Root->GetComponentLocation();
		const FVector Look = P->GetView().Vector();
		P->Teleport(GetDeckTop(SeatingCap) + FVector(0.f, 0.f, 400.f));
		P->SetSeatCam(true, Pos - Look * 60000.f + FVector(0.f, 0.f, 12000.f), true, Look.Rotation());
		return;
	}
	Seating.Reset();
	P->SetRiding(false);
	P->SetSeatCam(false);
	if (P->IsDead()) { return; }
	if (In && !bLost)
	{
		const FVector Fwd = FRotator(0.f, In->DeckYaw(), 0.f).Vector();
		P->Teleport(In->GetCaptainSeat() - Fwd * 160.f);
		P->SetView(In->DeckYaw(), -5.f);
		P->ShowMessage(TEXT("DI NUOVO IN PLANCIA. [F] SULLA POLTRONA PER RIPRENDERE IL COMANDO"), 3.f, true);
	}
	else if (bLost) { P->PodToGround(); P->ShowMessage(TEXT("L'INCROCIATORE CADE: LA CAPSULA TI PORTA A TERRA"), 4.f, true); }
	else { P->Teleport(GetDeckTop(SeatingCap) + FVector(0.f, 0.f, 20.f)); }
}
