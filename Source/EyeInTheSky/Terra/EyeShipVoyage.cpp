// EYE IN THE SKY - IL VELIERO DELLE STELLE (stessa classe di EyeTerraBase.cpp).
//
//  - ENERGIA STELLARE: le vele di luce si aprono in volo e caricano l'energia
//    (poco nel cielo, tanta nello spazio). La spinta (Shift) e il salto la spendono.
//  - VIAGGIO OLTRE LA LUCE (SISTEMA): in orbita, in plancia, guarda un pianeta del sistema e tieni J:
//    la nave entra nel tunnel e attraversa il sistema dell'Occhio (8-30 s, si vede il pianeta
//    crescere); arrivata, e' in orbita sopra quel pianeta (stessa mappa, nessun caricamento).
//    Puntare l'OCCHIO si puo': ci si avvicina, la nave brucia e viene respinta.
//  - CHIAMATA (K a piedi): la nave vuota vola da te col pilota automatico e si posa accanto.
//  - EDITOR (N, vicino alla nave posata): voli intorno alla nave, LMB metti un
//    blocco, RMB lo togli, rotella / Q-E scegli il pezzo (anche un albero intero).
//    Le modifiche partono con la nave e il ragno non le "ripara" via.
//  - CANNONI DI PRUA: in plancia, LMB spara verso il mirino (anche in prima persona).
//  - DANNI VOXEL: le cannonate pirata staccano i blocchi della nave in volo.
#include "Terra/EyeTerraBase.h"
#include "EyeHullDamage.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraDirector.h"
#include "Misc/FileHelper.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "HAL/FileManager.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ProceduralMeshComponent.h"

using namespace EyeTerra;

namespace
{
	constexpr int32 VLen = 60, VW = 20;          // come ShipLen / ShipW in EyeTerraBase.cpp
	const int32 MastX[] = { 16, 44 };   // (Claude di Simo) la nave piu' corta: due alberi
	int32 MastTop(int32 Mx) { return Mx == 44 ? 38 : 34; }

	// EDITOR: i pezzi per categoria. ARMI: sparano dal punto dove le metti (LMB in plancia). PROPULSORI: piu' veloce.
	// DIFESA: i colpi li staccano di rado (BlastShip).
	struct FEditPiece { uint8 Cat; uint8 Block; const TCHAR* Name; const TCHAR* Desc; };
	const FEditPiece Pieces[] = {
		{ 0, Chitin, TEXT("CHITINA"), TEXT("Placche del carapace Fnord") },
		{ 0, BoneRib, TEXT("COSTOLA"), TEXT("Ossa curve e nervature") },
		{ 0, FleshRed, TEXT("TESSUTO ROSSO"), TEXT("Fasci muscolari dei Seguaci") },
		{ 0, Scorched, TEXT("MEMBRANA NERA"), TEXT("Pelle scura delle ali") },
		{ 0, Marble, TEXT("AVORIO"), TEXT("Piume dei Fedeli") },
		{ 0, Plank, TEXT("TAVOLE"), TEXT("Leggere, si staccano facilmente") },
		{ 0, Bark, TEXT("TRAVE"), TEXT("Legno robusto per l'ossatura") },
		{ 0, Hull, TEXT("LAMIERA"), TEXT("Lo scafo classico della nave") },
		{ 0, GlassDark, TEXT("VETRO"), TEXT("Oblo' e cupole") },
		{ 0, Cloth, TEXT("STOFFA"), TEXT("Vele e tende") },
		{ 0, 0, TEXT("ALBERO CON PENNONE"), TEXT("Un albero intero di 22 blocchi") },
		{ 1, Steel, TEXT("ACCIAIO RINFORZATO"), TEXT("Corazza: regge 1 colpo su 2") },
		{ 1, Cladding, TEXT("CORAZZA PESANTE"), TEXT("Regge 4 colpi su 5") },
		{ 1, FusedGlass, TEXT("SCUDO DI VETRO FUSO"), TEXT("Corazza trasparente: 1 colpo su 2") },
		{ 2, Pipe, TEXT("CANNONE"), TEXT("Palla pesante, spara da qui verso il mirino") },
		{ 2, Electronics, TEXT("TORRETTA LASER"), TEXT("Colpi rapidi e veloci, spara da qui") },
		{ 3, Ember, TEXT("PROPULSORE"), TEXT("+6% di velocita' ciascuno (massimo +60%)") },
		{ 4, Lamp, TEXT("LANTERNA"), TEXT("Luce calda") },
		{ 4, NeonRed, TEXT("NEON ROSSO"), TEXT("Luce dei Seguaci") },
		{ 4, NeonGreen, TEXT("NEON VERDE"), TEXT("Luce dei Fnord") },
		{ 4, HaloGold, TEXT("ORO"), TEXT("Oro dei Fedeli") },
		{ 4, Crystal, TEXT("CRISTALLO"), TEXT("Nucleo luminoso") },
		{ 4, Sofa, TEXT("DIVANO"), TEXT("Per l'equipaggio") },
		{ 4, Crate, TEXT("CASSA"), TEXT("Stiva") },
	};
	constexpr int32 NumPieces = UE_ARRAY_COUNT(Pieces);
	const TCHAR* CatNames[] = { TEXT("SCAFO"), TEXT("DIFESA"), TEXT("ARMI"), TEXT("PROPULSORI"), TEXT("ARREDO") };
	constexpr int32 NumCats = UE_ARRAY_COUNT(CatNames);
	int32 PieceIndex(int32 Cat, int32 Pick)
	{
		int32 n = 0, Last = 0;
		for (int32 i = 0; i < NumPieces; ++i)
		{
			if (Pieces[i].Cat != Cat) { continue; }
			Last = i;
			if (n++ == Pick) { return i; }
		}
		return Last;
	}
	int32 PiecesInCat(int32 Cat) { int32 n = 0; for (const FEditPiece& P : Pieces) { n += P.Cat == Cat ? 1 : 0; } return n; }
	bool InEditBox(const FIntVector& L) { return L.X >= -12 && L.X <= VLen + 24 && L.Y >= -14 && L.Y <= VW + 13 && L.Z >= 0 && L.Z <= 44; }
}

// ----------------------------------------------------------------------
// In volo: energia, inclinazione, salto, vele, cannoni di prua
// ----------------------------------------------------------------------
void AEyeTerraBase::UpdateVoyage(float Dt, AEyeSurvivor* Me, bool bOwner)
{
	const float A = AEyeTerraSpace::SpaceAlpha(this);
	// le vele si aprono dopo il distacco; raccolgono la luce delle stelle
	SailOpen = FMath::FInterpTo(SailOpen, LaunchTime > 3.f ? 1.f : 0.f, Dt, 1.2f);
	Energy = FMath::Min(100.f, Energy + Dt * (0.6f + 4.f * A) * SailOpen);

	// GAME FEEL: la vista si allarga con la velocita' e nel salto (l'inclinazione della nave la fa UpdateFlight)
	float Kick = FMath::Min(14.f, ShipVel.Size() / 2500.f) + WarpCharge * 6.f;
	if (WarpTime >= 0.f) { Kick += 32.f * FMath::Clamp(WarpTime / 0.4f, 0.f, 1.f) * FMath::Clamp((WarpLength - WarpTime) / 0.7f, 0.f, 1.f); }
	FovKick = FMath::FInterpTo(FovKick, Kick, Dt, 4.f);

	// chi non guida vede il salto quando la nave "sparisce" di colpo verso un altro pianeta
	static double LastX = 0.0;
	if (!bOwner && FMath::Abs(ShipOffset.X - LastX) > 100000.0 && WarpTime < 0.f)
	{
		WarpTime = 1.3f;
		WarpLength = 2.6f;
		bWarpJumped = true;
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 1.f, 1.6f); }
	}
	LastX = ShipOffset.X;

	UpdateWarp(Dt, Me, bOwner);
	UpdateSails(Dt);
	UpdateHelmGuns(Dt, Me);
	UpdateFlightRepair(Dt);   // il ragno rimette i blocchi colpiti

	// la nave colpita: la mesh si rifa' (raccolte le cannonate di un attimo)
	if (BlastRemesh >= 0.f)
	{
		BlastRemesh -= Dt;
		if (BlastRemesh < 0.f && ShipMesh)
		{
			if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->BuildCellMesh(ShipCells, MeshMin, ShipMesh); }
		}
	}
}


// ----------------------------------------------------------------------
// IL RAGNO RIPARA A OGNI COLPO: in volo rimette i blocchi persi, uno alla volta (scintille dove salda)
// ----------------------------------------------------------------------
void AEyeTerraBase::UpdateFlightRepair(float Dt)
{
	if (FlightLost.Num() == 0 || bWrecking || ShipHull <= 0.f)
	{
		FlightFixAcc = 0.f;
		if (FlightLost.Num() == 0) { bFlightFixSaid = false; }
		return;
	}
	if (!bFlightFixSaid)
	{
		bFlightFixSaid = true;
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(FMath::RandBool() ? TEXT("Colpiti! Saldo io, voi tenete la rotta.") : TEXT("Buco nello scafo. Ci penso io.")); }
	}
	FlightFixAcc += Dt * 14.f;   // blocchi al secondo
	int32 Placed = 0;
	FIntVector Last = FIntVector::ZeroValue;
	while (FlightFixAcc >= 1.f && FlightLost.Num() > 0)
	{
		FlightFixAcc -= 1.f;
		TMap<FIntVector, uint8>::TIterator It = FlightLost.CreateIterator();
		const FIntVector V = It.Key();
		const uint8 T = It.Value();
		It.RemoveCurrent();
		if (ShipCells.Contains(V)) { continue; }
		ShipCells.Add(V, T);
		if (EngineKeys.Contains(V)) { ++EngineNow; }
		ShipDamage = FMath::Max(0, ShipDamage - 1);
		// lo scafo torna su in proporzione (lo conta chi guida: gli altri lo ricevono dalla rete)
		if (!bNetFollower) { ShipHull = FMath::Min(100.f, ShipHull + 250.f / FMath::Max(1, ShipCells.Num())); }
		Last = V;
		++Placed;
	}
	if (Placed == 0)
	{
		return;
	}
	if (BlastRemesh < 0.f) { BlastRemesh = 0.15f; }
	FlightFixFx -= Dt;
	if (FlightFixFx <= 0.f)
	{
		FlightFixFx = 0.1f;
		const FVector At = FlyPoint(FVector(Last) * VoxelSize + FVector(25.f));
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Sparks(At, FVector::UpVector, 8, FLinearColor(1.f, 0.7f, 0.3f), 600.f);
			FX->Flash(At, FLinearColor(0.6f, 0.8f, 1.f), 20000.f, 700.f, 0.06f);
		}
		if (FMath::FRand() < 0.35f)
		{
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(FMath::RandBool() ? TEXT("craft") : TEXT("impact_metal"), At, 0.45f, FMath::FRandRange(0.9f, 1.3f), 3000.f); }
		}
	}
	if (FlightLost.Num() == 0)
	{
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Riparata. Avanti cosi'.")); }
	}
}
bool AEyeTerraBase::WarpAimed() const
{
	const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	return Sp && AEyeTerraSpace::InOrbit(this) && Sp->GetAimedPlanet() >= 0;
}

float AEyeTerraBase::VoyageLength(int32 Target) const
{
	const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	return Sp ? Sp->VoyageSeconds(PlanetAtWorld(GetShipCenter().X), Target) : 10.f;
}

void AEyeTerraBase::UpdateWarp(float Dt, AEyeSurvivor* Me, bool bOwner)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const float A = AEyeTerraSpace::SpaceAlpha(this);
	if (WarpTime >= 0.f)
	{
		WarpTime += Dt;
		// (Claude di Simo) ANNULLARE IL VIAGGIO: X o BACKSPACE al timone, prima del salto. La nave resta dov'e'
		{
			const bool bHelmNow = Me && bSeated && Rider.Get() == Me && bOwner && !Me->IsInMenu();
			if (bHelmNow && !bWarpJumped && WarpTarget != EyeBody && Me && FMath::Fmod(WarpTime, 2.f) < Dt) { Me->ShowMessage(TEXT("X O BACKSPACE: ANNULLA IL VIAGGIO"), 1.6f, false); }
			if (bHelmNow && (!bWarpJumped || WarpTarget == EyeBody) && PC && (PC->WasInputKeyJustPressed(EKeys::X) || PC->WasInputKeyJustPressed(EKeys::BackSpace)))
			{
				WarpTime = -1.f;
				WarpCharge = 0.f;
				bWarpJumped = true;
				ShipVel = GetShipForward() * 2000.f;
				FovKick = 0.f;
				SendNetShip(0.f, true);
				Me->ShowMessage(TEXT("VIAGGIO ANNULLATO"), 2.f, true);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(GetShipCenter() + GetShipForward() * 2500.f, FLinearColor(0.7f, 0.85f, 1.f), 30.f, 6000.f, 0.3f); }
				UE_LOG(LogTemp, Display, TEXT("EyeShip: viaggio annullato"));
				return;
			}
		}
		AEyeSurvivor::Shake(this, GetShipCenter(), Dt * 0.25f, 8000.f);   // (Edward) un fremito, non un terremoto
		const bool bLong = WarpLength > 3.f;
		// VERSO L'OCCHIO: a meta' viaggio si e' vicinissimi, la nave brucia; poi l'Occhio la respinge
		if (WarpTarget == EyeBody)
		{
			const float Heat = FMath::Clamp(1.f - FMath::Abs(WarpTime / WarpLength - 0.5f) / 0.22f, 0.f, 1.f);
			if (Heat > 0.f)
			{
				AEyeSurvivor::Shake(this, GetShipCenter(), Dt * 1.5f * Heat, 8000.f);
				if (bOwner) { DamageShip(Dt * 14.f * Heat, GetShipCenter() + GetShipForward() * 1500.f); }
				if (Me && FMath::Fmod(WarpTime, 2.f) < Dt) { Me->ShowMessage(TEXT("L'OCCHIO TI BRUCIA! LA NAVE VIENE RESPINTA"), 2.f, true); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && FMath::FRand() < Dt * 8.f * Heat)
				{
					FX->Flash(GetShipCenter() + FMath::VRand() * 1500.f, FLinearColor(1.f, 0.5f, 0.15f), 30.f, 5000.f, 0.3f);
				}
			}
			bWarpJumped = true;   // nessun pianeta d'arrivo: si torna dove si era
		}
		if (bOwner && !bWarpJumped && WarpTime >= (bLong ? WarpLength - 0.2f : 1.3f))
		{
			// il salto: la nave (e chi c'e' dentro) passa sopra l'altro pianeta, alla stessa quota
			bWarpJumped = true;
			const FVector OldOff = ShipOffset;
			const FQuat OldQ = ShipQuat;
			const double Delta = PlanetCenterX(WarpTarget) - GetShipCenter().X + FMath::FRandRange(-20000.f, 20000.f);
			ShipOffset.X += Delta;
			CarryAboard(OldOff, OldQ, ShipYaw);
			if (AEyeSurvivor* R = Rider.Get()) { if (bSeated) { FVector Cab; FRotator Lk; GetShipCabin(Cab, Lk); R->Teleport(FlyPoint(Cab)); } }
			SendNetShip(0.f, true);
			const FPlanetInfo& P = Planet(WarpTarget);
			if (Me) { Me->ShowMessage(FString::Printf(TEXT("%s - %s"), *P.Name, *P.Desc), 6.f, true); }
		}
		if (WarpTime >= WarpLength)
		{
			WarpTime = -1.f;
			if (bOwner) { ShipVel = GetShipForward() * 3000.f; }
			// IL COLPO ALL'USCITA: lampo, scossa forte, il pianeta davanti
			AEyeSurvivor::Shake(this, GetShipCenter(), 0.35f, 20000.f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(GetShipCenter() + GetShipForward() * 3000.f, FLinearColor(0.7f, 0.85f, 1.f), 80.f, 12000.f, 0.5f); FX->LightShards(GetShipCenter() + GetShipForward() * 2500.f, 60, FLinearColor(0.7f, 0.85f, 1.f), 6000.f); }
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("explosion_far"), 0.8f, 0.6f); }
		}
		return;
	}
	const bool bHelm = Me && bSeated && Rider.Get() == Me && bOwner && !Me->IsInMenu();
	const bool bJ = bHelm && PC && PC->IsInputKeyDown(EKeys::J);
	if (bHelm && PC && PC->WasInputKeyJustPressed(EKeys::J))
	{
		AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
		if (A < 0.5f || !Sp || Sp->GetAimedPlanet() < 0)
		{
			// solo l'ipervelocita' (la accende UpdateFlight)
		}
		else if (!AEyeTerraSpace::InOrbit(this))
		{
			Me->ShowMessage(TEXT("PER IL VIAGGIO FRA I PIANETI SALI IN ORBITA (SOPRA 2,5 KM)"), 2.5f, true);
		}
		else if (GetEngineHealth() < 0.25f)
		{
			Me->ShowMessage(TEXT("MOTORI DISTRUTTI: NIENTE VIAGGIO. SCENDI A TERRA E FALLI RIPARARE AL RAGNO"), 2.5f, true);
		}
		else if (UEyeSfx* S = UEyeSfx::Get(this))
		{
			S->Play2D(TEXT("eye_whisper"), 0.8f, 0.5f);
		}
	}
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	const int32 Aimed = Sp ? Sp->GetAimedPlanet() : -1;
	// (Edward) ANDARE SUGLI ALTRI PIANETI: prima ci volavi incontro e non arrivavi mai (sono lontanissimi, si
	// raggiungono solo col viaggio). Ora: in orbita, muso sul pianeta + IPERVELOCITA' per 2 secondi = si parte
	// da soli; oppure J tenuto come prima. L'energia stellare non blocca piu' il viaggio (se c'e', si consuma).
	static float AutoHold = 0.f;
	static int32 LastHint = -1;
	const bool bCanGo = bHelm && A >= 0.5f && Aimed >= 0 && Aimed != EyeBody && AEyeTerraSpace::InOrbit(this) && GetEngineHealth() >= 0.25f;
	AutoHold = (bCanGo && bHyper) ? AutoHold + Dt : 0.f;
	if (bCanGo && Aimed != LastHint && Me)
	{
		Me->ShowMessage(FString::Printf(TEXT("%s: TIENI IL MUSO SOPRA E VAI IN IPERVELOCITA' (O TIENI J) PER ANDARCI"), *BodyName(Aimed)), 3.5f, true);
	}
	LastHint = bCanGo ? Aimed : -1;
	// puntato ma ancora troppo basso: dillo, invece di non fare niente
	if (bHelm && bHyper && A >= 0.5f && Aimed >= 0 && Aimed != EyeBody && !AEyeTerraSpace::InOrbit(this) && Me && FMath::Fmod(Time, 3.f) < Dt)
	{
		Me->ShowMessage(FString::Printf(TEXT("PER ANDARE SU %s SALI ANCORA: SOPRA 2,5 KM (MUSO IN SU)"), *BodyName(Aimed)), 2.5f, true);
	}
	if (AutoHold > 0.f && bCanGo && Me && FMath::Fmod(AutoHold, 1.f) < Dt) { Me->ShowMessage(FString::Printf(TEXT("ROTTA SU %s..."), *BodyName(Aimed)), 1.f, true); }
	if ((bJ || AutoHold > 2.f) && A >= 0.5f && Aimed >= 0 && AEyeTerraSpace::InOrbit(this) && GetEngineHealth() >= 0.25f)
	{
		WarpCharge = AutoHold > 2.f ? 1.f : FMath::Min(1.f, WarpCharge + Dt / 1.5f);
		AutoHold = 0.f;
		AEyeSurvivor::Shake(this, GetShipCenter(), Dt * 0.6f * WarpCharge, 8000.f);   // la carica: la nave trema sempre di piu'
		WarpTarget = Aimed;
		if (WarpCharge >= 1.f)
		{
			WarpTime = 0.f;
			WarpLength = VoyageLength(Aimed);
			WarpCharge = 0.f;
			bWarpJumped = false;
			bHyper = false;
			Energy = FMath::Max(0.f, Energy - 30.f);
			Me->ShowMessage(FString::Printf(TEXT("VIAGGIO VERSO %s: %d SECONDI"), *BodyName(Aimed), FMath::RoundToInt(WarpLength)), 3.f, true);
			SendNetShip(0.f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 1.f, 1.5f); S->Play2D(TEXT("explosion_far"), 0.6f, 0.4f); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(GetShipCenter(), FLinearColor(0.6f, 0.8f, 1.f), 60.f, 9000.f, 0.6f); }
		}
	}
	else
	{
		WarpCharge = FMath::Max(0.f, WarpCharge - Dt * 1.5f);
	}
}

// ----------------------------------------------------------------------
// Le vele di luce: si gonfiano col vento delle stelle
// ----------------------------------------------------------------------
void AEyeTerraBase::ClearSails()
{
	for (UStaticMeshComponent* S : Sails) { if (S) { S->DestroyComponent(); } }
	Sails.Reset();
	SailBase.Reset();
	SailOpen = 0.f;
}

void AEyeTerraBase::BuildSails()
{
	ClearSails();
	if (!ShipMesh)
	{
		return;
	}
	for (int32 Mx : MastX)
	{
		const int32 Top = MastTop(Mx);
		// l'albero c'e' davvero? (i pennoni li ha messi il ragno o l'editor)
		if (!ShipCells.Contains(ShipToWorld(Mx, 9, 22)) || !ShipCells.Contains(ShipToWorld(Mx, 0, 22)))
		{
			continue;
		}
		struct FSail { float Z0, Z1, Half; };
		for (const FSail& S : { FSail{ 23.f, Top - 6.f, 13.f }, FSail{ Top - 5.f, Top - 1.f, 10.f } })
		{
			const float H = (S.Z1 - S.Z0) * VoxelSize;
			const float Wd = S.Half * 2.f * VoxelSize;
			const FVector Loc = ShipLocal(FVector(Mx + 2.4f, 10.f, (S.Z0 + S.Z1) * 0.5f)) - LaunchStart;
			UStaticMeshComponent* M = Box(ShipMesh, Loc, FVector(120.f, Wd, H), (GetShipFaction() == 0 ? FLinearColor(0.12f, 0.03f, 0.03f) : (GetShipFaction() == 1 ? FLinearColor(0.95f, 0.9f, 0.75f) : FLinearColor(0.55f, 0.65f, 0.5f))), 0.9f, 0.f, 0.3f, FRotator::ZeroRotator, TEXT("Sphere"));
			M->SetCastShadow(false);
			M->bNeverDistanceCull = true;
			Sails.Add(M);
			SailBase.Add(FVector(Wd, H, 0.f));
		}
	}
}

void AEyeTerraBase::UpdateSails(float Dt)
{
	const int32 SailFac = GetShipFaction();
	const float A = AEyeTerraSpace::SpaceAlpha(this);
	const float Speed = ShipVel.Size();
	for (int32 i = 0; i < Sails.Num(); ++i)
	{
		UStaticMeshComponent* M = Sails[i];
		if (!M) { continue; }
		const FVector B = SailBase[i];
		const float Flutter = FMath::PerlinNoise1D(Time * 2.3f + i * 3.1f) * 0.12f;
		const float Belly = (0.25f + 0.75f * SailOpen) * (0.75f + 0.25f * FMath::Min(1.f, Speed / 6000.f)) + Flutter;
		M->SetRelativeScale3D(FVector(1.2f * FMath::Max(0.1f, Belly), B.X / 100.f, B.Y / 100.f * FMath::Max(0.12f, SailOpen)));
		// la luce: d'oro mentre raccolgono (piu' forte nello spazio), bianca nel salto
		const float Glow = WarpTime >= 0.f ? 2.5f : (0.05f + 0.45f * A * SailOpen + WarpCharge * 1.5f);
		// (Claude di Simo) il colore della fazione: rosso sangue (Seguaci), oro (Fedeli), verde ragnatela (Fnord)
		static const FLinearColor FacSail[3] = { FLinearColor(0.9f, 0.12f, 0.08f), FLinearColor(1.f, 0.82f, 0.4f), FLinearColor(0.35f, 1.f, 0.4f) };
		const FLinearColor C = WarpTime >= 0.f ? FLinearColor(0.75f, 0.85f, 1.f) : FacSail[SailFac];
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Glow));
	}
}

// ----------------------------------------------------------------------
// I cannoni di prua: in plancia, LMB, verso il mirino
// ----------------------------------------------------------------------
void AEyeTerraBase::UpdateHelmGuns(float Dt, AEyeSurvivor* Me)
{
	HelmGunReady -= Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!Me || !PC || !bSeated || Rider.Get() != Me || Me->IsInMenu() || WarpTime >= 0.f || !PC->IsInputKeyDown(EKeys::LeftMouseButton) || HelmGunReady > 0.f)
	{
		return;
	}
	AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	if (!Sp || !PC->PlayerCameraManager)
	{
		return;
	}
	HelmGunReady = 0.32f;
	const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Look = PC->PlayerCameraManager->GetCameraRotation().Vector();
	// dove punta il mirino: il primo blocco (o lontano lontano)
	FVector Target = Eye + Look * 80000.f;
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		FIntVector V;
		FVector Hit, N;
		float D = 0.f;
		if (W->Raycast(Eye + Look * 3000.f, Look, 60000.f, V, Hit, N, D)) { Target = Hit; }
	}
	// LOCK ON: col bersaglio agganciato si mira dove sara' (il tasto destro, AEyeSurvivor::UpdateLockOn)
	const bool bLocked = Me->LockAim(GetShipCenter(), ShipVel, 16000.f, Target);
	// EDITOR: le armi messe dal giocatore sparano DAL LORO PUNTO verso il mirino (i cannoni di prua solo se non ce ne sono)
	{
		TArray<FIntVector> Cannons, Lasers;
		GetLiveMounts(Cannons, Lasers);
		if (bFlying && Cannons.Num() + Lasers.Num() > 0)   // a terra le armi montate tacciono (la nave e' fatta di voxel veri)
		{
			AEyeTerraFX* FX = AEyeTerraFX::Get(this);
			UEyeSfx* S = UEyeSfx::Get(this);
			// i laser: veloci e rapidi; i cannoni: una bordata ogni 3 colpi dei laser
			++HelmGunSide;
			HelmGunReady = Lasers.Num() > 0 ? 0.14f : 0.45f;
			auto FireFrom = [&](const FIntVector& L, bool bLaser)
			{
				const FVector From = FlyPoint(ShipLocal(FVector(L) + FVector(0.5f)));
				FVector Aim = Target;
				if (bLocked) { Me->LockAim(From, ShipVel, bLaser ? 34000.f : 16000.f, Aim); }
				const FVector Dir = (Aim - From).GetSafeNormal();
				const FVector Vel = Dir * (bLaser ? 34000.f : 16000.f) + ShipVel;
				Sp->FireCannonball(From + Dir * 120.f, Vel, true);
				if (FX) { FX->Flash(From + Dir * 60.f, bLaser ? FLinearColor(1.f, 0.2f, 0.15f) : FLinearColor(1.f, 0.6f, 0.25f), bLaser ? 6.f : 12.f, bLaser ? 900.f : 1600.f, 0.08f); }
				if (FX && !bLaser) { FX->Smoke(From + Dir * 80.f, 2, 120.f, FLinearColor(0.35f, 0.33f, 0.31f), 2.f, 20.f); }
				if (S) { S->Play(bLaser ? TEXT("shot_laser") : TEXT("naval_gun"), From, bLaser ? 0.5f : 0.9f, FMath::FRandRange(1.0f, 1.2f), 12000.f); }
				if (EyeNet::IsNet(this)) { Me->SendCannonShot(From + Dir * 120.f, Vel); }
			};
			// ogni colpo: fino a 4 laser a turno; i cannoni tutti insieme ogni 3 turni
			for (int32 i = 0; i < FMath::Min(4, Lasers.Num()); ++i) { FireFrom(Lasers[(HelmGunSide * 4 + i) % Lasers.Num()], true); }
			if (Cannons.Num() > 0 && (Lasers.Num() == 0 || HelmGunSide % 3 == 0))
			{
				for (int32 i = 0; i < FMath::Min(6, Cannons.Num()); ++i) { FireFrom(Cannons[(HelmGunSide + i) % Cannons.Num()], false); }
				AEyeSurvivor::Shake(this, Eye, 0.18f, 3000.f);
			}
			return;
		}
	}
	HelmGunSide = 1 - HelmGunSide;
	const FVector From = FlyPoint(ShipLocal(FVector(VLen + 0.5f, HelmGunSide ? 4.f : 15.f, 7.f)));
	const FVector Dir = (Target - From).GetSafeNormal();
	const FVector Vel = Dir * 16000.f + ShipVel;
	Sp->FireCannonball(From + Dir * 150.f, Vel, true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(From, FLinearColor(1.f, 0.6f, 0.25f), 12.f, 1600.f, 0.12f);
		FX->Smoke(From + Dir * 80.f, 2, 120.f, FLinearColor(0.35f, 0.33f, 0.31f), 2.f, 20.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), From, 0.9f, FMath::FRandRange(1.0f, 1.2f), 12000.f); }
	AEyeSurvivor::Shake(this, Eye, 0.18f, 3000.f);
	if (EyeNet::IsNet(this)) { Me->SendCannonShot(From + Dir * 150.f, Vel); }
	// MEGAZORD: sparano anche i cannoni di prua delle navi agganciate
	for (int32 s = 0; s < 4; ++s)
	{
		if (!IsDocked(s)) { continue; }
		const FVector F2 = FlyPoint(ShipLocal(FVector(VLen + 0.5f, DockOffsetY(s) + (HelmGunSide ? 4.f : 15.f), 7.f)));
		const FVector D2 = (Target - F2).GetSafeNormal();
		Sp->FireCannonball(F2 + D2 * 150.f, D2 * 16000.f + ShipVel, true);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(F2, FLinearColor(1.f, 0.6f, 0.25f), 10.f, 1400.f, 0.12f); }
		if (EyeNet::IsNet(this)) { Me->SendCannonShot(F2 + D2 * 150.f, D2 * 16000.f + ShipVel); }
	}
}

// ----------------------------------------------------------------------
// Le cannonate nella nave in volo: i blocchi saltano via
// ----------------------------------------------------------------------
void AEyeTerraBase::BlastShip(const FVector& WorldPos, float Radius)
{
	if (!bFlying || !ShipMesh)
	{
		return;
	}
	BlastLook(WorldPos, Radius, Radius * 0.5f);   // (Claude di Manu) anche i pezzi (occhio, ali, anelli...)
	// (Claude di Simo) LO SCUDO: finche' regge, nessun blocco salta (il colpo lo prende lui)
	if (ShipShield > 0.f)
	{
		if (IsShipOwner()) { DamageShip(Radius / 25.f, WorldPos); } else { ShieldTakes(0.f, WorldPos); }
		return;
	}
	const FVector L = FlyLocal(WorldPos);
	const int32 R = FMath::CeilToInt(Radius / VoxelSize);
	const FIntVector C = AEyeVoxelWorld::ToVoxel(L);
	int32 Lost = 0;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	for (int32 x = -R; x <= R; ++x)
	for (int32 y = -R; y <= R; ++y)
	for (int32 z = -R; z <= R; ++z)
	{
		const FIntVector V = C + FIntVector(x, y, z);
		if (FVector(x, y, z).Size() * VoxelSize > Radius) { continue; }
		if (ShipCells.Contains(V) && EyeHullDamage::Detach(ShipCells,FlightLost,V,FMath::FRand()))
		{
			if (FX && Lost < 6)
			{
				FX->Smoke(FlyPoint(FVector(V) * VoxelSize + FVector(25.f)), 1, 60.f, FLinearColor(0.25f, 0.22f, 0.2f), 1.5f, 30.f);
			}
			if (EngineKeys.Contains(V)) { --EngineNow; }   // FASE D: un pezzo di motore
			++Lost;
		}
	}
	if (Lost > 0)
	{
		if (BlastRemesh < 0.f || BlastRemesh > 0.08f) { BlastRemesh = 0.08f; }
		ShipDamage += Lost;
		// FASE D: ogni blocco perso e' scafo perso, in proporzione alla nave (perdere 2/5 dei blocchi = distrutta);
		// lo conta chi guida (DamageShip lo manda in rete)
		DamageShip(Lost * 250.f / FMath::Max(1, ShipCells.Num() + Lost), WorldPos);
	}
}

// ----------------------------------------------------------------------
// K: la nave vola da te
// ----------------------------------------------------------------------
void AEyeTerraBase::CallShip(AEyeSurvivor* By)
{
	if (!By)
	{
		return;
	}
	if (ShipStage < 4 || bShipWork)
	{
		By->ShowMessage(ShipStage < 4 ? TEXT("LA NAVE NON VOLA ANCORA (SERVONO I MOTORI)") : TEXT("IL RAGNO STA LAVORANDO ALLA NAVE"), 2.5f);
		return;
	}
	if (bEditing)
	{
		return;
	}
	const FVector Me = By->GetActorLocation();
	FVector Off;
	if (bFlying && IsAboard(Me, Off))
	{
		By->ShowMessage(TEXT("SEI GIA' SULLA NAVE"), 1.5f);
		return;
	}
	if (bFlying && bSeated)
	{
		By->ShowMessage(TEXT("LA GUIDA UN ALTRO: CHIEDIGLI UN PASSAGGIO"), 2.f);
		return;
	}
	if (!bFlying && FVector::Dist2D(Me, GetShipCenter()) < 3000.f)
	{
		By->ShowMessage(TEXT("LA NAVE E' GIA' QUI"), 1.5f);
		return;
	}
	if (!bFlying)
	{
		Launch(nullptr);
		if (!bFlying) { return; }
	}
	else
	{
		bNetFollower = false;
		ClaimTime = Time;
	}
	Summoner = By;
	bSummoned = true;
	bLanding = false;
	bAutopilot = false;
	// si posa a 38 m da te, di fianco (dove guardi a destra)
	const FVector Side = FRotationMatrix(FRotator(0.f, By->GetView().Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	SummonSpot = Me + Side * 3800.f;
	LandTries = 0;
	FVector Free;   // (Claude di Simo) il posto piano e libero piu' vicino a te (non sul pendio o sui palazzi)
	if (FindLandingSpot(SummonSpot, 0.f, Free) && FVector::Dist2D(Free, Me) > 2500.f) { SummonSpot = FVector(Free.X, Free.Y, SummonSpot.Z); }
	// CHIAMATA = TELETRASPORTO (voluto): la nave sparisce da dov'era e ricompare sopra di te, poi si posa accanto
	if (FVector::Dist2D(GetShipCenter(), SummonSpot) > 1500.f)
	{
		const FVector OldOff = ShipOffset;
		const FQuat OldQ = ShipQuat;
		const FVector Delta = SummonSpot + FVector(0.f, 0.f, 9000.f) - GetShipCenter();
		ShipOffset += FVector(Delta.X - 6000.f, Delta.Y, Delta.Z < -30000.f ? Delta.Z : FMath::Max(0.f, Delta.Z));   // dallo spazio scende sopra di te
		CarryAboard(OldOff, OldQ, ShipYaw);
		WarpTime = 1.3f;
		WarpLength = 2.6f;
		bWarpJumped = true;
	}
	By->ShowMessage(TEXT("LA NAVE SI TELETRASPORTA DA TE E SI POSA ACCANTO"), 3.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.7f, 1.2f); }
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Arrivo. Tienimi un posto libero.")); }
	SendNetShip(0.f, true);
}

// ----------------------------------------------------------------------
// Il ragno monta gli alberi e le vele sulle navi fatte prima del veliero
// ----------------------------------------------------------------------
// ----------------------------------------------------------------------
// L'EDITOR DELLA NAVE
// ----------------------------------------------------------------------
int32 AEyeTerraBase::GetEditBlock() const
{
	return Pieces[FMath::Clamp(EditPick, 0, NumPieces - 1)].Block;
}

FString AEyeTerraBase::GetEditBlockName() const
{
	return Pieces[FMath::Clamp(EditPick, 0, NumPieces - 1)].Name;
}

bool AEyeTerraBase::GetEditGhost(FVector& OutPos, bool& bOutRemove) const
{
	OutPos = EditGhostPos;
	bOutRemove = bEditRemove;
	return bEditing && bEditGhost;
}

void AEyeTerraBase::ToggleEditor(AEyeSurvivor* By)
{
	if (!By)
	{
		return;
	}
	if (bEditing)
	{
		bEditing = false;
		EditCloseTime = Time;
		By->SetShipEditing(false);
		if (EditGhostMesh) { EditGhostMesh->SetVisibility(false); }
		FVector Cab;
		FRotator Look;
		if (GetShipCabin(Cab, Look)) { By->Teleport(Cab + FVector(-ShipDirX * 2.5f * VoxelSize, 0.f, 4.f)); }
		By->ShowMessage(TEXT("EDITOR CHIUSO: LE MODIFICHE PARTONO CON LA NAVE"), 2.5f, true);
		return;
	}
	if (Time - EditCloseTime < 0.4f)
	{
		return;   // appena chiuso con N: non si riapre con lo stesso tasto
	}
	if (bFlying || ShipStage <= 0)
	{
		By->ShowMessage(TEXT("L'EDITOR SI APRE CON LA NAVE POSATA"), 2.f);
		return;
	}
	if (FVector::Dist(By->GetActorLocation(), GetShipCenter()) > 9000.f)
	{
		By->ShowMessage(TEXT("AVVICINATI ALLA NAVE PER L'EDITOR (N)"), 2.f);
		return;
	}
	bEditing = true;
	EditOpenTime = Time;
	Editor = By;
	By->SetShipEditing(true);
	By->Teleport(ShipLocal(FVector(VLen * 0.5f, -22.f, 24.f)));
	By->SetView(ShipDirX > 0 ? 90.f : -90.f, -25.f);
	By->ShowMessage(TEXT("HANGAR: QUI NESSUNO TI ATTACCA"), 2.f);
}

void AEyeTerraBase::UpdateEditor(float Dt)
{
	if (!bEditing)
	{
		return;
	}
	AEyeSurvivor* E = Editor.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!E || E->IsDead() || bFlying || !PC || !W)
	{
		bEditing = false;
		if (E) { E->SetShipEditing(false); }
		if (EditGhostMesh) { EditGhostMesh->SetVisibility(false); }
		return;
	}
	if (E->IsInMenu())
	{
		return;
	}
	if (PC->WasInputKeyJustPressed(EKeys::N) && Time - EditOpenTime > 0.3f)
	{
		ToggleEditor(E);
		return;
	}
	{
		// EDITOR: 1-5 la categoria, rotella / Q-E il pezzo della categoria
		const FKey CatKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
		for (int32 c = 0; c < NumCats; ++c) { if (PC->WasInputKeyJustPressed(CatKeys[c])) { EditCat = c; EditPickInCat = 0; } }
		const int32 InCat = FMath::Max(1, PiecesInCat(EditCat));
		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollUp) || PC->WasInputKeyJustPressed(EKeys::E)) { EditPickInCat = (EditPickInCat + 1) % InCat; }
		if (PC->WasInputKeyJustPressed(EKeys::MouseScrollDown) || PC->WasInputKeyJustPressed(EKeys::Q)) { EditPickInCat = (EditPickInCat + InCat - 1) % InCat; }
		EditPickInCat = FMath::Clamp(EditPickInCat, 0, InCat - 1);
		EditPick = PieceIndex(EditCat, EditPickInCat);
		if (PC->WasInputKeyJustPressed(EKeys::R)) { EditStyle = (EditStyle + 1) % NumMountStyles; }   // (Claude di Simo) R: lo stile di armi e motori
		if (PC->WasInputKeyJustPressed(EKeys::G)) { SaveDefaultDesign(E); }   // (Claude di Simo) G: SALVA come nave predefinita
		// (Claude di Simo) 6-7-8: monta il modello 1-2-3 salvato (e diventa la nave predefinita)
		if (PC->WasInputKeyJustPressed(EKeys::Six)) { SwitchShipSlot(0, E); }
		if (PC->WasInputKeyJustPressed(EKeys::Seven)) { SwitchShipSlot(1, E); }
		if (PC->WasInputKeyJustPressed(EKeys::Eight)) { SwitchShipSlot(2, E); }
	}

	const FVector Eye = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : E->GetActorLocation();
	const FVector Look = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Vector() : FVector::ForwardVector;
	FIntVector V;
	FVector Hit, N;
	float D = 0.f;
	bEditGhost = W->Raycast(Eye, Look, 4000.f, V, Hit, N, D);
	bEditRemove = PC->IsInputKeyDown(EKeys::RightMouseButton);
	auto ToLocal = [this](const FIntVector& WV) { const int32 LX = (WV.X - ShipOrigin.X) * ShipDirX; return FIntVector(LX >= 25 ? LX + 10 : LX, (WV.Y - ShipOrigin.Y) * ShipDirX, WV.Z - ShipOrigin.Z); };
	const FIntVector Place = V + FIntVector(FMath::RoundToInt(N.X), FMath::RoundToInt(N.Y), FMath::RoundToInt(N.Z));
	if (!EditGhostMesh)
	{
		EditGhostMesh = Box(RootComponent, FVector::ZeroVector, FVector(54.f), FLinearColor(0.3f, 1.f, 0.4f), 0.5f, 0.f, 4.f);
		EditGhostMesh->SetAbsolute(true, true, true);
		EditGhostMesh->SetWorldScale3D(FVector(0.54f));
		EditGhostMesh->SetCastShadow(false);
	}
	const FIntVector GV = bEditRemove ? V : Place;
	EditGhostPos = W->VoxelCenter(GV);
	EditGhostMesh->SetVisibility(bEditGhost);
	EditGhostMesh->SetWorldLocation(EditGhostPos);
	const bool bInside = InEditBox(ToLocal(GV));
	const FLinearColor CatCol[] = { FLinearColor(0.3f, 1.f, 0.4f), FLinearColor(0.35f, 0.6f, 1.f), FLinearColor(1.f, 0.35f, 0.2f), FLinearColor(1.f, 0.65f, 0.1f), FLinearColor(0.9f, 0.5f, 1.f) };
	const FLinearColor GC = !bInside ? FLinearColor(0.4f, 0.4f, 0.4f) : (bEditRemove ? FLinearColor(1.f, 0.2f, 0.1f) : CatCol[FMath::Clamp(EditCat, 0, 4)]);
	EditGhostMesh->SetCustomPrimitiveDataVector4(0, FVector4(GC.R, GC.G, GC.B, 4.f));
	if (!bEditGhost)
	{
		return;
	}
	const bool bPlace = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	const bool bRemove = PC->WasInputKeyJustReleased(EKeys::RightMouseButton) || (bEditRemove && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton));
	if (!bPlace && !bRemove)
	{
		return;
	}
	if (!bInside)
	{
		E->ShowMessage(TEXT("FUORI DALLA NAVE (TROPPO LONTANO DAL SUO POSTO)"), 1.5f);
		return;
	}
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	auto PutOne = [&](const FIntVector& WV, uint8 T)
	{
		const FIntVector L = ToLocal(WV);
		if (!InEditBox(L)) { return; }
		if (T && W->IsSolid(WV)) { return; }
		W->SetVoxel(WV, T);
		ApplyShipEdit(L, T, (uint8)EditStyle, true);   // (Claude di Simo) segnato, salvato e mandato agli altri
	};
	if (bRemove && !bPlace)
	{
		if (W->IsSolid(V))
		{
			PutOne(V, 0);
			if (FX) { FX->Sparks(W->VoxelCenter(V), N, 10, FLinearColor(1.f, 0.4f, 0.2f), 600.f); }
			if (S) { S->Play2D(TEXT("block_break"), 0.6f, 1.1f); }
		}
	}
	else
	{
		const uint8 T = (uint8)GetEditBlock();
		if (T)
		{
			PutOne(Place, T);
		}
		else
		{
			// un albero intero: 2x2 per 22 blocchi, col pennone largo in alto
			for (int32 z = 0; z < 22; ++z) for (int32 dx = 0; dx < 2; ++dx) for (int32 dy = 0; dy < 2; ++dy) { PutOne(Place + FIntVector(dx, dy, z), Bark); }
			for (int32 y = -10; y <= 11; ++y) { PutOne(Place + FIntVector(0, y, 15), Bark); PutOne(Place + FIntVector(1, y, 15), Bark); }
			PutOne(Place + FIntVector(0, 0, 22), Lamp);
		}
		if (FX) { FX->Sparks(W->VoxelCenter(Place), N, 8, FLinearColor(0.4f, 1.f, 0.5f), 500.f); }
		if (S) { S->Play2D(TEXT("build"), 0.5f, 1.3f); }
	}
	RebuildShipExpected();
}

// ----------------------------------------------------------------------
// EDITOR: categorie, statistiche, armi e propulsori messi dal giocatore
// ----------------------------------------------------------------------
int32 AEyeTerraBase::NumEditCategories() { return NumCats; }

const TCHAR* AEyeTerraBase::EditCategoryName(int32 Cat) { return CatNames[FMath::Clamp(Cat, 0, NumCats - 1)]; }

void AEyeTerraBase::GetEditPieces(int32 Cat, TArray<FString>& OutNames, TArray<FString>& OutDesc, TArray<uint8>& OutBlocks) const
{
	for (const FEditPiece& P : Pieces)
	{
		if (P.Cat != Cat) { continue; }
		OutNames.Add(P.Name);
		OutDesc.Add(P.Desc);
		OutBlocks.Add(P.Block ? P.Block : (uint8)Bark);
	}
}

FEyeShipStats AEyeTerraBase::GetShipStats() const
{
	FEyeShipStats S;
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		if (!C.Value) { continue; }
		// in volo contano solo i pezzi ancora attaccati
		if (bFlying && !ShipCells.Contains(ShipToWorld(C.Key.X, C.Key.Y, C.Key.Z))) { continue; }
		++S.Blocks;
		switch (C.Value)
		{
		case Steel: case FusedGlass: ++S.Armor; break;
		case Cladding: ++S.HeavyArmor; break;
		case Pipe: ++S.Cannons; break;
		case Electronics: ++S.Lasers; break;
		case Ember: ++S.Thrusters; break;
		default: break;
		}
	}
	S.SpeedBonus = FMath::Min(0.6f, S.Thrusters * 0.06f);
	return S;
}

void AEyeTerraBase::GetLiveMounts(TArray<FIntVector>& OutCannons, TArray<FIntVector>& OutLasers, TArray<FIntVector>* OutThrusters) const
{
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		if (C.Value != Pipe && C.Value != Electronics && C.Value != Ember) { continue; }
		if (bFlying && !ShipCells.Contains(ShipToWorld(C.Key.X, C.Key.Y, C.Key.Z))) { continue; }
		if (C.Value == Pipe) { OutCannons.Add(C.Key); }
		else if (C.Value == Electronics) { OutLasers.Add(C.Key); }
		else if (OutThrusters) { OutThrusters->Add(C.Key); }
	}
}

void AEyeTerraBase::UpdateThrusterFx(float Dt, bool bBoost)
{
	// i propulsori messi con l'editor: fiamme dietro, a ogni spinta
	ThrustGlow = bBoost ? 1.f : FMath::Max(ThrustGlow, 0.7f);   // (Claude di Simo) gli ugelli si accendono
	ThrusterFx -= Dt;
	if (ThrusterFx > 0.f) { return; }
	ThrusterFx = bBoost ? 0.05f : 0.1f;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	TArray<FIntVector> C, L, T;
	GetLiveMounts(C, L, &T);
	const FVector Back = -GetShipForward();
	for (int32 i = 0; i < FMath::Min(8, T.Num()); ++i)
	{
		const FVector P = FlyPoint(ShipLocal(FVector(T[i]) + FVector(0.5f))) + Back * 40.f;
		FX->Flash(P, bBoost ? FLinearColor(0.5f, 0.75f, 1.f) : FLinearColor(1.f, 0.55f, 0.15f), bBoost ? 8.f : 5.f, 700.f, 0.1f);
		FX->Smoke(P + Back * 60.f, 1, 60.f, FLinearColor(1.f, 0.5f, 0.15f), 0.4f, 0.f);
	}
}

void AEyeTerraBase::DebugEditorFill()
{
	int32 DebugK = 0;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// sopra il blocco piu' alto della colonna (x, y) della nave
	auto Top = [&](int32 X, int32 Y, uint8 T)
	{
		for (int32 Z = 43; Z >= 0; --Z)
		{
			if (W->IsSolid(ShipToWorld(X, Y, Z)))
			{
				const FIntVector L(X, Y, Z + 1);
				W->SetVoxel(ShipToWorld(L.X, L.Y, L.Z), T);
				ApplyShipEdit(L, T, (uint8)(DebugK++ % NumMountStyles), true);   // (Claude di Simo) come un pezzo vero: tutti gli stili, salvato e in rete
				return;
			}
		}
	};
	for (int32 y : { 5, VW - 6 }) { Top(VLen - 10, y, Pipe); Top(VLen - 14, y, Pipe); Top(VLen - 18, y, Electronics); }
	for (int32 y = 4; y < VW - 4; y += 3) { Top(1, y, Ember); }
	for (int32 x = 20; x < 40; x += 2) { Top(x, 0, Cladding); Top(x, VW - 1, Steel); }
	EditCat = 2;
	EditPickInCat = 0;
	EditPick = PieceIndex(2, 0);
	RebuildShipExpected();
}


// ----------------------------------------------------------------------
// (Claude di Simo) I MODELLI VERI DI CANNONI, LASER E PROPULSORI
// Il blocco messo con l'editor resta (e' il pezzo che si rompe), ma sopra ci si monta il modello, sulla faccia che guarda
// fuori dalla nave. Ogni pezzo ha uno STILE (tasto R nell'editor):
//  0 DELLA TUA FAZIONE (Seguaci, Fedeli o Fnord, secondo chi sei)
//  1 SEGUACI: ferro scuro e rosso, canne tonde coi cerchi di rinforzo, l'occhio rosso acceso;
//  2 FEDELI: bianco e oro, canne squadrate coperte, finiture d'oro, la luce calda;
//  3 FNORD: guscio d'insetto scuro, forme tonde e gonfie, doppie canne con la luce verde;
//  4 PESANTE: grosso e grigio, canne doppie spesse, corazza a blocchi;
//  5 ROTTAMI: ruggine e pezzi di recupero, storto, legato con le fasce.
// I pezzi stanno su MountRoot: a terra fermo, in volo segue la nave (la stessa trasformazione di FlyPoint).
// ----------------------------------------------------------------------
FString AEyeTerraBase::MountStyleName(int32 S)
{
	static const TCHAR* N[NumMountStyles] = { TEXT("DELLA FAZIONE DELLA NAVE"), TEXT("SEGUACI"), TEXT("FEDELI"), TEXT("FNORD"), TEXT("PESANTE"), TEXT("ROTTAMI") };
	return N[FMath::Clamp(S, 0, NumMountStyles - 1)];
}

void AEyeTerraBase::UpdateMountModels(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	if (!MountRoot)
	{
		MountRoot = NewObject<USceneComponent>(this);
		MountRoot->SetupAttachment(RootComponent);
		MountRoot->SetAbsolute(true, true, true);
		MountRoot->RegisterComponent();
	}
	// Mount coordinates use the construction grid. The mesh origin is LaunchStart on that grid.
    if (bFlying && ShipMesh)
    {
        if (MountRoot->GetAttachParent()!=ShipMesh.Get())
        {
            MountRoot->SetAbsolute(false,false,false);
            MountRoot->AttachToComponent(ShipMesh,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            MountRoot->SetRelativeTransform(FTransform(FQuat::Identity,-LaunchStart));
            MountTimer=0.f;
        }
    }
    else
    {
        MountRoot->SetAbsolute(true,true,true);
        MountRoot->SetWorldTransform(FTransform::Identity);
    }
	// la luce degli ugelli
	ThrustGlow = FMath::Max(0.f, ThrustGlow - Dt * 2.5f);
	const float Glow = bFlying ? 1.5f + 10.f * ThrustGlow : 0.6f;
	for (UStaticMeshComponent* G : MountGlows) { if (G) { G->SetCustomPrimitiveDataFloat(3, Glow); } }
	MountTimer -= Dt;
	if (MountTimer > 0.f) { return; }
	MountTimer = 0.4f;
	SyncShipEdits();   // (Claude di Simo) in rete: i pezzi dell'editor uguali per tutti
	// lo stile "della tua fazione"
	int32 MyStyle = 1;
	if (const APlayerController* PC0 = GetWorld()->GetFirstPlayerController())
	{
		if (const AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC0->GetPawn())) { MyStyle = 1 + FMath::Clamp((int32)Me->GetFaction(), 0, 2); }
	}
	// (Claude di Simo) in rete conta la fazione di chi possiede la nave-casa (chi ospita): tutti la vedono uguale
	if (const AEyeNetState* NSf = AEyeNetState::Get(this); NSf && NSf->HostFaction >= 0 && GetWorld()->GetNetMode() != NM_Standalone) { MyStyle = 1 + FMath::Clamp((int32)NSf->HostFaction, 0, 2); }
	LastAutoStyle = MyStyle;
	// cosa c'e' da montare (in volo solo i pezzi ancora attaccati)
	TArray<TPair<FIntVector, uint8>> Mounts;
	uint32 Sig = (uint32)MyStyle * 977u;
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		if (C.Value != Pipe && C.Value != Electronics && C.Value != Ember) { continue; }
		if (bFlying && !ShipCells.Contains(ShipToWorld(C.Key.X, C.Key.Y, C.Key.Z))) { continue; }
		Mounts.Add(C);
		const uint8* St = MountStyle.Find(C.Key);
		Sig = HashCombine(Sig, GetTypeHash(C.Key) ^ (C.Value * 2654435761u) ^ ((St ? *St : 0) * 40503u));
	}
	// (Claude di Simo) se qualche pezzo non si poteva ancora montare (la zona non era caricata) si riprova ogni 2 s
	if (Sig == MountSig && Mounts.Num() == MountN && (MountSkipped == 0 || (MountRetry -= 0.4f) > 0.f)) { return; }
	MountRetry = 2.f;
	MountSkipped = 0;
	MountSig = Sig;
	MountN = Mounts.Num();
	for (UStaticMeshComponent* M : MountParts) { if (M) { M->DestroyComponent(); } }
	MountParts.Reset();
	MountGlows.Reset();
	auto Solid = [&](const FIntVector& L)
	{
		const FIntVector V = ShipToWorld(L.X, L.Y, L.Z);
		return bFlying ? ShipCells.Contains(V) : W->IsSolid(V);
	};
	const float V = VoxelSize;
	// un pezzo: forma, centro, asse lungo, misure in voxel (larghezza, larghezza, lunghezza), colore, luce, metallo
	auto Part = [&](const TCHAR* Shape, const FVector& At, const FVector& Axis, const FVector& Size, const FLinearColor& Col, float Em, float Metal = 0.9f, bool bGlow = false, float Twist = 0.f)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(MountRoot);
		M->SetStaticMesh(EyeAssets::CubeShape(Shape));
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FQuat Q = FRotationMatrix::MakeFromZ(Axis).ToQuat();
		if (Twist != 0.f) { Q = FQuat(Axis, FMath::DegreesToRadians(Twist)) * Q; }
		M->SetRelativeLocationAndRotation(At, Q);
		M->SetRelativeScale3D(Size * V / 100.f);
		M->SetCustomPrimitiveDataVector4(0, FVector4(Col.R, Col.G, Col.B, Em));
		M->SetCustomPrimitiveDataFloat(4, bGlow ? 0.2f : (Metal > 0.5f ? 0.35f : 0.75f));   // ruvidita'
		M->SetCustomPrimitiveDataFloat(5, bGlow ? 0.f : Metal);                               // metallo
		M->SetCastShadow(!bGlow);
		M->RegisterComponent();
		MountParts.Add(M);
		if (bGlow) { MountGlows.Add(M); }
		return M;
	};
	static const FIntVector Dirs[6] = { FIntVector(0, 0, 1), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 0, -1) };
	// i colori di ogni stile: corpo, scuro, finitura, luce
	struct FPal { FLinearColor Body, Dark, Trim, Light; float Metal; };
	static const FPal Pal[NumMountStyles] = {
		{ FLinearColor(0.16f, 0.17f, 0.19f), FLinearColor(0.06f, 0.06f, 0.07f), FLinearColor(0.7f, 0.08f, 0.05f), FLinearColor(1.f, 0.15f, 0.08f), 0.9f },
		{ FLinearColor(0.16f, 0.17f, 0.19f), FLinearColor(0.06f, 0.06f, 0.07f), FLinearColor(0.7f, 0.08f, 0.05f), FLinearColor(1.f, 0.15f, 0.08f), 0.9f },   // SEGUACI
		{ FLinearColor(0.82f, 0.8f, 0.74f), FLinearColor(0.35f, 0.33f, 0.3f), FLinearColor(0.85f, 0.62f, 0.2f), FLinearColor(1.f, 0.8f, 0.4f), 0.6f },       // FEDELI
		{ FLinearColor(0.07f, 0.1f, 0.06f), FLinearColor(0.03f, 0.04f, 0.03f), FLinearColor(0.2f, 0.32f, 0.12f), FLinearColor(0.3f, 1.f, 0.35f), 0.25f },     // FNORD
		{ FLinearColor(0.3f, 0.31f, 0.3f), FLinearColor(0.12f, 0.12f, 0.12f), FLinearColor(0.85f, 0.6f, 0.1f), FLinearColor(1.f, 0.55f, 0.15f), 0.85f },      // PESANTE
		{ FLinearColor(0.36f, 0.2f, 0.1f), FLinearColor(0.16f, 0.1f, 0.06f), FLinearColor(0.45f, 0.38f, 0.28f), FLinearColor(1.f, 0.6f, 0.2f), 0.4f } };      // ROTTAMI
	for (const TPair<FIntVector, uint8>& Mo : Mounts)
	{
		const FIntVector L = Mo.Key;
		const uint8* StP = MountStyle.Find(L);
		const int32 St = (StP && *StP > 0 && *StP < NumMountStyles) ? *StP : MyStyle;
		const FPal& P = Pal[St];
		const FVector C0 = ShipLocal(FVector(L) + FVector(0.5f));
		auto WorldDir = [&](const FIntVector& D) { return (ShipLocal(FVector(L) + FVector(0.5f) + FVector(D)) - C0).GetSafeNormal(); };
		const FVector Fwd = WorldDir(FIntVector(1, 0, 0));
		if (!bFlying && !W->IsGeneratedAt(W->VoxelCenter(ShipToWorld(L.X, L.Y, L.Z)))) { ++MountSkipped; continue; }   // la zona non c'e' ancora: si riprova
		// la faccia che guarda fuori (i propulsori preferiscono dietro, le armi sopra e di lato)
		int32 Face = -1;
		if (Mo.Value == Ember && !Solid(L + FIntVector(-1, 0, 0))) { Face = 4; }
		for (int32 d = 0; d < 6 && Face < 0; ++d) { if (!Solid(L + Dirs[d])) { Face = d; } }
		if (Face < 0) { continue; }   // tutto coperto: non si vede
		const FVector N = WorldDir(Dirs[Face]);
		const FVector Out = C0 + N * (0.5f * V);   // il centro della faccia
		const FVector Aim = (FMath::Abs(FVector::DotProduct(N, Fwd)) > 0.7f) ? N : Fwd;
		const FVector Side = FVector::CrossProduct(N, Aim).GetSafeNormal().IsNearlyZero() ? FRotationMatrix::MakeFromZ(N).GetScaledAxis(EAxis::Y) : FVector::CrossProduct(N, Aim).GetSafeNormal();
		const FVector Crook = (Aim + N * 0.12f + Side * 0.08f).GetSafeNormal();   // ROTTAMI: la canna storta
		if (Mo.Value == Pipe)
		{
			// ===== IL CANNONE =====
			const FVector Base = Out + N * (0.18f * V);
			const FVector Breech = Base + N * (0.34f * V);
			switch (St)
			{
			case 2:   // FEDELI: torretta squadrata, canna coperta da una camicia, bande d'oro, la bocca a corona
				Part(TEXT("Cube"), Base, N, FVector(0.95f, 0.95f, 0.36f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cube"), Base + N * (0.2f * V), N, FVector(0.75f, 0.75f, 0.08f), P.Trim, 0.f, 1.f);
				Part(TEXT("Cube"), Breech + Aim * (0.55f * V), Aim, FVector(0.42f, 0.42f, 1.5f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Aim * (1.45f * V), Aim, FVector(0.22f, 0.22f, 0.5f), P.Dark, 0.f, 0.9f);
				for (float t : { 0.1f, 0.6f, 1.15f }) { Part(TEXT("Cube"), Breech + Aim * (t * V), Aim, FVector(0.46f, 0.46f, 0.06f), P.Trim, 0.f, 1.f); }
				Part(TEXT("Cylinder"), Breech + Aim * (1.72f * V), Aim, FVector(0.38f, 0.38f, 0.12f), P.Trim, 0.f, 1.f);
				Part(TEXT("Sphere"), Base + N * (0.32f * V) - Aim * (0.3f * V), N, FVector(0.2f), P.Light, 6.f);   // il sigillo acceso
				break;
			case 3:   // FNORD: guscio tondo, due canne gonfie affiancate, le bocche verdi
				Part(TEXT("Sphere"), Base + N * (0.05f * V), N, FVector(1.f, 1.f, 0.6f), P.Body, 0.f, P.Metal);
				Part(TEXT("Sphere"), Breech, N, FVector(0.6f, 0.6f, 0.5f), P.Trim, 0.f, P.Metal);
				for (float s : { -1.f, 1.f })
				{
					const FVector B = Breech + Side * (s * 0.17f * V);
					Part(TEXT("Cylinder"), B + Aim * (0.8f * V), Aim, FVector(0.18f, 0.18f, 1.5f), P.Body, 0.f, P.Metal);
					Part(TEXT("Sphere"), B + Aim * (0.45f * V), Aim, FVector(0.26f, 0.26f, 0.35f), P.Trim, 0.f, P.Metal);
					Part(TEXT("Sphere"), B + Aim * (1.1f * V), Aim, FVector(0.24f, 0.24f, 0.3f), P.Trim, 0.f, P.Metal);
					Part(TEXT("Sphere"), B + Aim * (1.55f * V), Aim, FVector(0.2f), P.Light, 7.f);
				}
				break;
			case 4:   // PESANTE: corazza a blocchi, due canne spesse, freno di bocca
				Part(TEXT("Cube"), Base + N * (0.05f * V), N, FVector(1.f, 1.f, 0.5f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cube"), Breech - Aim * (0.05f * V), Aim, FVector(0.8f, 0.6f, 0.7f), P.Dark, 0.f, P.Metal);
				for (float s : { -1.f, 1.f })
				{
					const FVector B = Breech + Side * (s * 0.2f * V);
					Part(TEXT("Cylinder"), B + Aim * (0.95f * V), Aim, FVector(0.3f, 0.3f, 1.8f), P.Body, 0.f, P.Metal);
					Part(TEXT("Cube"), B + Aim * (1.82f * V), Aim, FVector(0.38f, 0.38f, 0.22f), P.Dark, 0.f, P.Metal);
				}
				Part(TEXT("Cube"), Breech + N * (0.3f * V), N, FVector(0.5f, 0.12f, 0.1f), P.Trim, 0.f, 0.5f);   // la striscia gialla
				break;
			case 5:   // ROTTAMI: un tubo storto su una cassa, le fasce attorno
				Part(TEXT("Cube"), Base, N, FVector(0.9f, 0.8f, 0.36f), P.Dark, 0.f, 0.1f, false, 8.f);
				Part(TEXT("Cylinder"), Breech + Crook * (0.85f * V), Crook, FVector(0.32f, 0.32f, 1.7f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Crook * (0.4f * V), Crook, FVector(0.38f, 0.38f, 0.1f), P.Trim, 0.f, 0.f);
				Part(TEXT("Cylinder"), Breech + Crook * (1.2f * V), Crook, FVector(0.37f, 0.37f, 0.1f), P.Trim, 0.f, 0.f);
				Part(TEXT("Cube"), Base + N * (0.25f * V) + Side * (0.3f * V), N, FVector(0.25f, 0.12f, 0.3f), P.Trim, 0.f, 0.f, false, 20.f);
				break;
			default:  // SEGUACI: torretta tonda, culatta, canna coi cerchi, bocca larga, l'occhio rosso
				Part(TEXT("Cylinder"), Base, N, FVector(0.95f, 0.95f, 0.36f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Base + N * (0.2f * V), N, FVector(0.7f, 0.7f, 0.08f), P.Trim, 0.f, 0.6f);
				Part(TEXT("Cube"), Breech - Aim * (0.1f * V), Aim, FVector(0.46f, 0.46f, 0.55f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Aim * (0.95f * V), Aim, FVector(0.3f, 0.3f, 1.8f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Aim * (0.45f * V), Aim, FVector(0.4f, 0.4f, 0.12f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Aim * (1.15f * V), Aim, FVector(0.38f, 0.38f, 0.1f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Breech + Aim * (1.86f * V), Aim, FVector(0.46f, 0.46f, 0.2f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Sphere"), Breech - Aim * (0.1f * V) + N * (0.3f * V), N, FVector(0.16f), P.Light, 8.f);
				break;
			}
		}
		else if (Mo.Value == Electronics)
		{
			// ===== IL LASER =====
			const FVector Base = Out + N * (0.12f * V);
			const FVector Hub = Base + N * (0.3f * V);
			switch (St)
			{
			case 2:   // FEDELI: un'antenna d'avorio con tre dischi d'oro e la gemma
				Part(TEXT("Cylinder"), Base, N, FVector(0.8f, 0.8f, 0.24f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cube"), Hub, Aim, FVector(0.36f, 0.36f, 0.5f), P.Trim, 0.f, 1.f);
				Part(TEXT("Cylinder"), Hub + Aim * (1.f * V), Aim, FVector(0.14f, 0.14f, 1.9f), P.Body, 0.f, P.Metal);
				for (float t : { 0.5f, 0.95f, 1.4f }) { Part(TEXT("Cylinder"), Hub + Aim * (t * V), Aim, FVector(0.44f - t * 0.12f, 0.44f - t * 0.12f, 0.04f), P.Trim, 0.f, 1.f); }
				Part(TEXT("Sphere"), Hub + Aim * (1.98f * V), Aim, FVector(0.22f, 0.22f, 0.32f), P.Light, 9.f);
				break;
			case 3:   // FNORD: un pungiglione: segmenti a uovo sempre piu' piccoli, la punta verde
				Part(TEXT("Sphere"), Base + N * (0.05f * V), N, FVector(0.85f, 0.85f, 0.45f), P.Body, 0.f, P.Metal);
				for (int32 k = 0; k < 4; ++k)
				{
					const float s = 0.5f - k * 0.09f;
					Part(TEXT("Sphere"), Hub + Aim * ((0.15f + k * 0.42f) * V), Aim, FVector(s, s, s * 1.4f), k % 2 ? P.Trim : P.Body, 0.f, P.Metal);
				}
				Part(TEXT("Cone"), Hub + Aim * (1.9f * V), Aim, FVector(0.18f, 0.18f, 0.4f), P.Light, 8.f);
				break;
			case 4:   // PESANTE: un blocco con quattro canne sottili e le bobine
				Part(TEXT("Cube"), Base, N, FVector(0.9f, 0.9f, 0.3f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cube"), Hub + Aim * (0.2f * V), Aim, FVector(0.62f, 0.62f, 0.7f), P.Dark, 0.f, P.Metal);
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector Off = Side * ((k % 2 ? 0.14f : -0.14f) * V) + N * ((k < 2 ? 0.14f : -0.14f) * V);
					Part(TEXT("Cylinder"), Hub + Off + Aim * (1.15f * V), Aim, FVector(0.1f, 0.1f, 1.5f), P.Body, 0.f, P.Metal);
					Part(TEXT("Sphere"), Hub + Off + Aim * (1.92f * V), Aim, FVector(0.12f), P.Light, 8.f);
				}
				Part(TEXT("Cylinder"), Hub + Aim * (0.65f * V), Aim, FVector(0.5f, 0.5f, 0.1f), P.Trim, 0.f, 0.6f);
				break;
			case 5:   // ROTTAMI: una lampada legata a un palo, i fili
				Part(TEXT("Cube"), Base, N, FVector(0.7f, 0.7f, 0.24f), P.Dark, 0.f, 0.1f, false, 14.f);
				Part(TEXT("Cylinder"), Hub + Crook * (0.8f * V), Crook, FVector(0.14f, 0.14f, 1.6f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Hub + Crook * (1.6f * V), Crook, FVector(0.3f, 0.3f, 0.25f), P.Trim, 0.f, 0.3f);
				Part(TEXT("Sphere"), Hub + Crook * (1.75f * V), Crook, FVector(0.22f), FLinearColor(0.4f, 0.9f, 1.f), 6.f);
				Part(TEXT("Cylinder"), Hub + Crook * (0.6f * V) + Side * (0.12f * V), Crook, FVector(0.04f, 0.04f, 1.f), FLinearColor(0.6f, 0.1f, 0.05f), 0.f, 0.f);
				break;
			default:  // SEGUACI: base, snodo, canna sottile, anelli accesi, la punta
				Part(TEXT("Cube"), Base, N, FVector(0.8f, 0.8f, 0.24f), P.Body, 0.f, P.Metal);
				Part(TEXT("Sphere"), Hub, N, FVector(0.5f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Hub + Aim * (0.95f * V), Aim, FVector(0.16f, 0.16f, 1.9f), FLinearColor(0.55f, 0.57f, 0.6f), 0.f, 1.f);
				Part(TEXT("Cylinder"), Hub + Aim * (0.65f * V), Aim, FVector(0.32f, 0.32f, 0.07f), P.Light, 5.f);
				Part(TEXT("Cylinder"), Hub + Aim * (1.3f * V), Aim, FVector(0.3f, 0.3f, 0.07f), P.Light, 5.f);
				Part(TEXT("Sphere"), Hub + Aim * (1.92f * V), Aim, FVector(0.2f), P.Light, 9.f);
				break;
			}
		}
		else
		{
			// ===== IL PROPULSORE: la luce dentro si accende quando la nave spinge =====
			const FLinearColor Fire = St == 3 ? FLinearColor(0.3f, 1.f, 0.4f) : (St == 2 ? FLinearColor(1.f, 0.85f, 0.5f) : FLinearColor(1.f, 0.5f, 0.12f));
			switch (St)
			{
			case 2:   // FEDELI: ugello liscio a imbuto con le corone d'oro
				Part(TEXT("Cylinder"), Out + N * (0.1f * V), N, FVector(0.9f, 0.9f, 0.2f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cone"), Out + N * (0.55f * V), -N, FVector(1.f, 1.f, 0.75f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Out + N * (0.3f * V), N, FVector(0.72f, 0.72f, 0.05f), P.Trim, 0.f, 1.f);
				Part(TEXT("Cylinder"), Out + N * (0.9f * V), N, FVector(1.02f, 1.02f, 0.06f), P.Trim, 0.f, 1.f);
				Part(TEXT("Cylinder"), Out + N * (0.93f * V), N, FVector(0.85f, 0.85f, 0.03f), Fire, 0.6f, 0.f, true);
				break;
			case 3:   // FNORD: una sacca che pulsa, con la bocca verde
				Part(TEXT("Sphere"), Out + N * (0.3f * V), N, FVector(0.95f, 0.95f, 0.8f), P.Body, 0.f, P.Metal);
				Part(TEXT("Sphere"), Out + N * (0.5f * V), N, FVector(0.75f, 0.75f, 0.55f), P.Trim, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Out + N * (0.72f * V), N, FVector(0.5f, 0.5f, 0.12f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Sphere"), Out + N * (0.76f * V), N, FVector(0.42f, 0.42f, 0.12f), Fire, 0.6f, 0.f, true);
				break;
			case 4:   // PESANTE: due ugelli grossi su una piastra
				Part(TEXT("Cube"), Out + N * (0.1f * V), N, FVector(1.f, 1.f, 0.2f), P.Dark, 0.f, P.Metal);
				for (float s : { -1.f, 1.f })
				{
					const FVector B = Out + Side * (s * 0.25f * V);
					Part(TEXT("Cylinder"), B + N * (0.45f * V), N, FVector(0.46f, 0.46f, 0.6f), P.Body, 0.f, P.Metal);
					Part(TEXT("Cylinder"), B + N * (0.78f * V), N, FVector(0.52f, 0.52f, 0.08f), P.Trim, 0.f, 0.6f);
					Part(TEXT("Cylinder"), B + N * (0.8f * V), N, FVector(0.38f, 0.38f, 0.03f), Fire, 0.6f, 0.f, true);
				}
				break;
			case 5:   // ROTTAMI: un bidone con la bocca annerita
				Part(TEXT("Cylinder"), Out + N * (0.4f * V), N, FVector(0.8f, 0.8f, 0.8f), P.Body, 0.f, P.Metal, false, 10.f);
				Part(TEXT("Cylinder"), Out + N * (0.2f * V), N, FVector(0.84f, 0.84f, 0.07f), P.Trim, 0.f, 0.f);
				Part(TEXT("Cylinder"), Out + N * (0.6f * V), N, FVector(0.84f, 0.84f, 0.07f), P.Trim, 0.f, 0.f);
				Part(TEXT("Cylinder"), Out + N * (0.81f * V), N, FVector(0.6f, 0.6f, 0.03f), Fire, 0.6f, 0.f, true);
				break;
			default:  // SEGUACI: gola stretta, campana larga, bordo, alette
				Part(TEXT("Cylinder"), Out + N * (0.12f * V), N, FVector(0.9f, 0.9f, 0.24f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Out + N * (0.36f * V), N, FVector(0.55f, 0.55f, 0.3f), P.Dark, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Out + N * (0.66f * V), N, FVector(0.85f, 0.85f, 0.32f), P.Body, 0.f, P.Metal);
				Part(TEXT("Cylinder"), Out + N * (0.9f * V), N, FVector(1.05f, 1.05f, 0.16f), P.Trim, 0.f, 0.6f);
				Part(TEXT("Cylinder"), Out + N * (0.92f * V), N, FVector(0.8f, 0.8f, 0.04f), Fire, 0.6f, 0.f, true);
				for (int32 k = 0; k < 4; ++k)
				{
					const FVector S4 = FRotationMatrix::MakeFromZ(N).GetScaledAxis(k % 2 ? EAxis::X : EAxis::Y) * (k < 2 ? 1.f : -1.f);
					Part(TEXT("Cube"), Out + N * (0.3f * V) + S4 * (0.48f * V), N, FVector(0.08f, 0.08f, 0.5f), P.Dark, 0.f, P.Metal);
				}
				break;
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("EyeMounts: %d pezzi montati per %d armi e motori (%d in zone non caricate)"), MountParts.Num(), Mounts.Num(), MountSkipped);
}

// ----------------------------------------------------------------------
// (Claude di Simo) L'EDITOR SALVATO E IN RETE
// Ogni pezzo messo o tolto passa da ApplyShipEdit: va in ShipCustom (e lo stile in MountStyle), chi ospita (o chi gioca da
// solo) lo scrive in Saved/EyeNave.sav e lo rimette alla partita dopo (LoadShipDesign, quando la nave nasce); in rete chi
// ospita tiene la lista in AEyeNetState::ShipEdits e chi e' entrato la copia, cosi' tutti vedono gli stessi modelli.
// ----------------------------------------------------------------------
namespace
{
	FString ShipDesignPath() { return FPaths::ProjectSavedDir() / TEXT("EyeNave.sav"); }
	FString DefaultDesignPath() { return FPaths::ProjectSavedDir() / TEXT("EyeNavePredefinita.sav"); }   // (Claude di Simo) la nave SALVATA
	FString SlotPath(int32 Slot) { return FPaths::ProjectSavedDir() / FString::Printf(TEXT("EyeNaveModello%d.sav"), Slot + 1); }   // (Claude di Simo) i modelli
	FString SlotChoicePath() { return FPaths::ProjectSavedDir() / TEXT("EyeNaveModelloScelto.txt"); }
	bool ReadLayout(const FString& Text, TArray<FEyeNetShipEdit>& Out)
	{
		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines);
		for (const FString& Ln : Lines)
		{
			TArray<FString> P;
			Ln.ParseIntoArrayWS(P);
			if (P.Num() < 5 || Out.Num() >= 3000) { continue; }
			FEyeNetShipEdit E;
			E.X = (int16)FCString::Atoi(*P[0]); E.Y = (int16)FCString::Atoi(*P[1]); E.Z = (int16)FCString::Atoi(*P[2]);
			E.T = (uint8)FCString::Atoi(*P[3]); E.Style = (uint8)FCString::Atoi(*P[4]);
			Out.Add(E);
		}
		return Out.Num() > 0;
	}
}

void AEyeTerraBase::ApplyShipEdit(const FIntVector& L, uint8 T, uint8 Style, bool bSend)
{
	ShipCustom.Add(L, T);
	if (T == Pipe || T == Electronics || T == Ember) { MountStyle.Add(L, Style); }
	else { MountStyle.Remove(L); }
	++ShipEditVer;
	MountTimer = 0.f;   // i modelli subito
	const UWorld* Wd = GetWorld();
	if (Wd && Wd->GetNetMode() == NM_Client)
	{
		if (bSend)
		{
			if (AEyeTerraController* PC = EyeNet::LocalController(this))
			{
				FEyeNetShipEdit E;
				E.X = (int16)L.X; E.Y = (int16)L.Y; E.Z = (int16)L.Z; E.T = T; E.Style = Style;
				PC->Server_ShipEdit(E);
			}
		}
		return;
	}
	if (T) { ShipExpected.Add(L,T); } else { ShipExpected.Remove(L); }   // arrivato da chi e' entrato: anche il ragno deve saperlo
	SaveShipDesign();
}

void AEyeTerraBase::SaveShipDesign() const
{
	if (FParse::Param(FCommandLine::Get(), TEXT("EyeEditorTest"))) { return; }   // le prove non toccano la nave vera
	FString S;
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		const uint8* St = MountStyle.Find(C.Key);
		S += FString::Printf(TEXT("%d %d %d %d %d\n"), C.Key.X, C.Key.Y, C.Key.Z, (int32)C.Value, St ? (int32)*St : 0);
	}
	FFileHelper::SaveStringToFile(S, *ShipDesignPath());
}

// (Claude di Simo) SALVA: i pezzi messi con l'editor (gli stessi di EyeNave.sav) vanno anche in EyeNavePredefinita.sav, che
// "nuova partita" non cancella. Funziona uguale per chi ospita e per chi e' entrato: ognuno la salva sul suo computer
// (chi e' entrato ha la copia dei pezzi di chi ospita) e la ritrova quando gioca da solo o ospita.
void AEyeTerraBase::SaveDefaultDesign(AEyeSurvivor* By)
{
	FString S;
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		const uint8* St = MountStyle.Find(C.Key);
		S += FString::Printf(TEXT("%d %d %d %d %d\n"), C.Key.X, C.Key.Y, C.Key.Z, (int32)C.Value, St ? (int32)*St : 0);
	}
	const bool bOk = FFileHelper::SaveStringToFile(S, *DefaultDesignPath());
	if (!bShipSlotRead) { FString Ch; if (FFileHelper::LoadFileToString(Ch, *SlotChoicePath())) { ShipSlot = FMath::Clamp(FCString::Atoi(*Ch), 0, 2); } bShipSlotRead = true; }
	FFileHelper::SaveStringToFile(S, *SlotPath(ShipSlot));   // (Claude di Simo) e nel modello scelto
	FFileHelper::SaveStringToFile(FString::FromInt(ShipSlot), *SlotChoicePath());
	DefaultSavedAt = Time;
	UE_LOG(LogTemp, Display, TEXT("EyeNave: SALVATA come predefinita, %d pezzi (%s)"), ShipCustom.Num(), bOk ? TEXT("ok") : TEXT("ERRORE"));
	if (By && !bOk)   // se va bene lo dice l'HUD dell'editor
	{
		By->ShowMessage(bOk ? FString::Printf(TEXT("NAVE SALVATA: E' LA TUA NAVE PREDEFINITA (%d PEZZI)"), ShipCustom.Num()) : FString(TEXT("NON SONO RIUSCITO A SALVARE LA NAVE")), 3.f, false);
	}
}

void AEyeTerraBase::LoadShipDesign()
{
	const UWorld* Wd = GetWorld();
	if (!Wd || Wd->GetNetMode() == NM_Client) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	FString S;
	// (Claude di Simo) la nave di questa partita; se non c'e' (partita nuova) quella SALVATA come predefinita
	const bool bThis = FFileHelper::LoadFileToString(S, *ShipDesignPath());
	if (!W || (!bThis && !FFileHelper::LoadFileToString(S, *DefaultDesignPath()))) { return; }
	if (!bThis) { UE_LOG(LogTemp, Display, TEXT("EyeNave: partita nuova, uso la nave predefinita salvata")); }
	TArray<FString> Lines;
	S.ParseIntoArrayLines(Lines);
	int32 N = 0;
	for (const FString& Ln : Lines)
	{
		TArray<FString> P;
		Ln.ParseIntoArrayWS(P);
		if (P.Num() < 5) { continue; }
		const FIntVector L(FCString::Atoi(*P[0]), FCString::Atoi(*P[1]), FCString::Atoi(*P[2]));
		const uint8 T = (uint8)FCString::Atoi(*P[3]);
		if (!InEditBox(L) || ShipGap(L.X)) { continue; }   // (Claude di Simo) i pezzi nel tratto tolto (nave piu' corta) non si rimettono
		W->SetVoxel(ShipToWorld(L.X, L.Y, L.Z), T);
		ShipCustom.Add(L, T);
		if (T == Pipe || T == Electronics || T == Ember) { MountStyle.Add(L, (uint8)FMath::Clamp(FCString::Atoi(*P[4]), 0, NumMountStyles - 1)); }
		++N;
	}
	++ShipEditVer;
	RebuildShipExpected();
	UE_LOG(LogTemp, Display, TEXT("EyeNave: rimessi %d pezzi dell'editor salvati"), N);
}

void AEyeTerraBase::SyncShipEdits()
{
	const UWorld* Wd = GetWorld();
	AEyeNetState* NS = AEyeNetState::Get(this);
	if (!Wd || !NS || Wd->GetNetMode() == NM_Standalone) { return; }
	if (Wd->GetNetMode() != NM_Client)
	{
		// chi ospita: la lista per tutti
		if (ShipEditSent == ShipEditVer) { return; }
		ShipEditSent = ShipEditVer;
		NS->ShipEdits.Reset();
		for (const TPair<FIntVector, uint8>& C : ShipCustom)
		{
			if (NS->ShipEdits.Num() >= 6000) { break; }
			const uint8* St = MountStyle.Find(C.Key);
			FEyeNetShipEdit E;
			E.X = (int16)C.Key.X; E.Y = (int16)C.Key.Y; E.Z = (int16)C.Key.Z; E.T = C.Value; E.Style = St ? *St : 0;
			NS->ShipEdits.Add(E);
		}
		UE_LOG(LogTemp, Log, TEXT("EyeNetEdits: chi ospita manda %d pezzi dell'editor"), NS->ShipEdits.Num());
		NS->ForceNetUpdate();
		return;
	}
	// chi e' entrato: copia la lista di chi ospita
	uint32 Sig = NS->ShipEdits.Num();
	for (const FEyeNetShipEdit& E : NS->ShipEdits) { Sig = HashCombine(Sig, (uint32)(E.X * 73856093) ^ (uint32)(E.Y * 19349663) ^ (uint32)(E.Z * 83492791) ^ (E.T << 8) ^ E.Style); }
	if (Sig == NetEditSig) { return; }
	NetEditSig = Sig;
	int32 NMounts = 0;
	for (const FEyeNetShipEdit& E : NS->ShipEdits) { NMounts += (E.T == Pipe || E.T == Electronics || E.T == Ember) ? 1 : 0; }
	UE_LOG(LogTemp, Log, TEXT("EyeNetEdits: chi entra riceve %d pezzi dell'editor (%d armi e motori)"), NS->ShipEdits.Num(), NMounts);
	ShipCustom.Reset();
	MountStyle.Reset();
	for (const FEyeNetShipEdit& E : NS->ShipEdits)
	{
		const FIntVector L(E.X, E.Y, E.Z);
		ShipCustom.Add(L, E.T);
		if (E.T == Pipe || E.T == Electronics || E.T == Ember) { MountStyle.Add(L, E.Style); }
	}
	RebuildShipExpected();
}

// ----------------------------------------------------------------------
// (Claude di Simo) I MODELLI DELLA NAVE: tre modelli salvati, si passa dall'uno all'altro nell'editor (6-7-8).
// Il modello montato diventa la nave predefinita (EyeNavePredefinita.sav): le partite nuove partono da li'.
// In rete chi e' entrato manda il modello a chi ospita (Server_ShipLayout), che lo monta per tutti.
// ----------------------------------------------------------------------
bool AEyeTerraBase::IsShipSlotUsed(int32 Slot) const
{
	return IFileManager::Get().FileSize(*SlotPath(Slot)) > 0;
}

void AEyeTerraBase::SwitchShipSlot(int32 Slot, AEyeSurvivor* By)
{
	Slot = FMath::Clamp(Slot, 0, 2);
	FString S;
	TArray<FEyeNetShipEdit> L;
	const bool bHave = FFileHelper::LoadFileToString(S, *SlotPath(Slot)) && ReadLayout(S, L);
	ShipSlot = Slot;
	bShipSlotRead = true;
	SlotChangedAt = Time;
	bSlotWasEmpty = !bHave;
	FFileHelper::SaveStringToFile(FString::FromInt(ShipSlot), *SlotChoicePath());
	if (bHave) { FFileHelper::SaveStringToFile(S, *DefaultDesignPath()); }   // e' la nave predefinita, da ora
	UE_LOG(LogTemp, Display, TEXT("EyeNave: modello %d (%d pezzi%s)"), Slot + 1, L.Num(), bHave ? TEXT("") : TEXT(", vuoto: la nave di base"));
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play2D(TEXT("build"), 0.7f, 0.9f); }
	const UWorld* Wd = GetWorld();
	if (Wd && Wd->GetNetMode() == NM_Client)
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_ShipLayout(L); }
		return;
	}
	ApplyShipLayout(L);
}

void AEyeTerraBase::ApplyShipLayout(const TArray<FEyeNetShipEdit>& InPieces)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// la nave di base (senza l'editor), per rimettere a posto i pezzi del modello di prima
	TMap<FIntVector, uint8> Base;
	TArray<FEyeShipVox> Stage;
	for (int32 s = 0; s < ShipStage; ++s)
	{
		Stage.Reset();
		ShipStageBlocks(s, Stage);
		for (const FEyeShipVox& V : Stage) { if (V.T) { Base.Add(V.L, V.T); } else { Base.Remove(V.L); } }
	}
	TMap<FIntVector, const FEyeNetShipEdit*> New;
	for (const FEyeNetShipEdit& E : InPieces)
	{
		const FIntVector L(E.X, E.Y, E.Z);
		if (InEditBox(L)) { New.Add(L, &E); }
	}
	int32 Back = 0, Put = 0;
	TArray<FIntVector> Old;
	ShipCustom.GetKeys(Old);
	for (const FIntVector& L : Old)
	{
		if (New.Contains(L)) { continue; }
		const uint8* B = Base.Find(L);
		W->SetVoxel(ShipToWorld(L.X, L.Y, L.Z), B ? *B : 0);
		ShipCustom.Remove(L);
		MountStyle.Remove(L);
		++Back;
	}
	for (const TPair<FIntVector, const FEyeNetShipEdit*>& It : New)
	{
		const FIntVector L = It.Key;
		const uint8 T = It.Value->T;
		W->SetVoxel(ShipToWorld(L.X, L.Y, L.Z), T);
		ShipCustom.Add(L, T);
		if (T == Pipe || T == Electronics || T == Ember) { MountStyle.Add(L, (uint8)FMath::Clamp((int32)It.Value->Style, 0, NumMountStyles - 1)); }
		else { MountStyle.Remove(L); }
		++Put;
	}
	++ShipEditVer;
	MountTimer = 0.f;
	RebuildShipExpected();
	SaveShipDesign();
	UE_LOG(LogTemp, Display, TEXT("EyeNave: montato un modello, %d pezzi messi, %d rimessi come la nave di base"), Put, Back);
}

void AEyeTerraController::Server_ShipLayout_Implementation(const TArray<FEyeNetShipEdit>& InPieces)
{
	if (AEyeTerraBase* B = AEyeTerraBase::Get(this)) { B->ApplyShipLayout(InPieces); }
}
