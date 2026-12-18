// EYE IN THE SKY - IL VELIERO DELLE STELLE (stessa classe di EyeTerraBase.cpp).
//
//  - ENERGIA STELLARE: le vele di luce si aprono in volo e caricano l'energia
//    (poco nel cielo, tanta nello spazio). La spinta (Shift) e il salto la spendono.
//  - VIAGGIO OLTRE LA LUCE (SISTEMA): in orbita, in plancia, guarda un pianeta del sistema e tieni J:
//    la nave entra nel tunnel e attraversa il sistema dell'Occhio (8-30 s, si vede il pianeta
//    crescere); arrivata, e' in orbita sopra quel pianeta (stessa mappa, nessun caricamento).
//    Puntare l'OCCHIO si puo': ci si avvicina, la nave brucia e viene respinta.
//  - CHIAMATA (K a piedi): la nave vuota vola da te col pilota automatico e si posa accanto.
//  - EDITOR / HANGAR (N vicino alla nave posata, o HANGAR dal menu): una copia della nave in una stanza
//    chiusa sopra il mondo (li' niente la rompe); uscendo le modifiche vanno sulla nave vera e si salvano
//    (Saved/EyeShipEditor.txt). Voli intorno alla nave, LMB metti un
//    blocco, RMB lo togli, rotella / Q-E scegli il pezzo (anche un albero intero).
//    Le modifiche partono con la nave e il ragno non le "ripara" via.
//  - CANNONI DI PRUA: in plancia, LMB spara verso il mirino (anche in prima persona).
//  - DANNI VOXEL: le cannonate pirata staccano i blocchi della nave in volo.
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraGen.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"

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
	const int32 MastX[] = { 16, 31, 44 };
	int32 MastTop(int32 Mx) { return Mx == 31 ? 40 : 36; }

	// EDITOR: i pezzi per categoria. ARMI: sparano dal punto dove le metti (LMB in plancia). PROPULSORI: piu' veloce.
	// DIFESA: i colpi li staccano di rado (BlastShip).
	struct FEditPiece { uint8 Cat; uint8 Block; const TCHAR* Name; const TCHAR* Desc; };
	const FEditPiece Pieces[] = {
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
		{ 4, NeonGreen, TEXT("NEON VERDE"), TEXT("Luce degli Fnord") },
		{ 4, HaloGold, TEXT("ORO"), TEXT("Oro dei Fedeli") },
		{ 4, Crystal, TEXT("CRISTALLO"), TEXT("Brilla, non si rompe") },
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
	bool InEditBox(const FIntVector& L) { return L.X >= -12 && L.X <= VLen + 14 && L.Y >= -14 && L.Y <= VW + 13 && L.Z >= 0 && L.Z <= 44; }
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
	BlastRemesh = FMath::Max(BlastRemesh, 0.15f);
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
			UStaticMeshComponent* M = Box(ShipMesh, Loc, FVector(120.f, Wd, H), FLinearColor(0.9f, 0.82f, 0.62f), 0.9f, 0.f, 0.3f, FRotator::ZeroRotator, TEXT("Sphere"));
			M->SetCastShadow(false);
			M->bNeverDistanceCull = true;
			Sails.Add(M);
			SailBase.Add(FVector(Wd, H, 0.f));
		}
	}
}

void AEyeTerraBase::UpdateSails(float Dt)
{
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
		const FLinearColor C = WarpTime >= 0.f ? FLinearColor(0.75f, 0.85f, 1.f) : FLinearColor(0.95f, 0.8f, 0.5f);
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
		if (const uint8* T = ShipCells.Find(V))
		{
			// il nucleo e il pavimento della plancia reggono (la nave non si spezza in due)
			if (*T == Crystal) { continue; }
			// EDITOR, DIFESA: la corazza regge (la pesante quasi sempre)
			if ((*T == Steel || *T == FusedGlass) && FMath::FRand() < 0.5f) { continue; }
			if (*T == Cladding && FMath::FRand() < 0.8f) { continue; }
			if (FX && Lost < 6)
			{
				FX->Smoke(FlyPoint(FVector(V) * VoxelSize + FVector(25.f)), 1, 60.f, FLinearColor(0.25f, 0.22f, 0.2f), 1.5f, 30.f);
			}
			FlightLost.Add(V, *T);   // il ragno lo rimette
			ShipCells.Remove(V);
			if (EngineKeys.Contains(V)) { --EngineNow; }   // FASE D: un pezzo di motore
			++Lost;
		}
	}
	if (Lost > 0)
	{
		BlastRemesh = FMath::Max(BlastRemesh, 0.08f);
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
void AEyeTerraBase::CheckRefit()
{
	if (bRefitChecked || bFlying || bShipWork || bLaunching || ShipStage < 4 || Time < 6.f)
	{
		return;
	}
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || !W->IsGeneratedAt(ShipLocal(FVector(31.f, 9.f, 30.f))))
	{
		return;
	}
	bRefitChecked = true;
	if (W->GetVoxel(ShipToWorld(31, 9, 30)) != Bark && !ShipCustom.Contains(FIntVector(31, 9, 30)))
	{
		StartShipWork(-1);
		WorkStage = -2;
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Monto gli alberi e le vele di luce: diventa un veliero delle stelle.")); }
	}
}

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

namespace
{
	// L'HANGAR: una stanza chiusa 300 m sopra la nave, sopra il tetto del mondo a blocchi (256 blocchi = 128 m):
	// niente terreno, niente nemici, niente esplosioni. Dentro c'e' una copia della nave.
	constexpr float HangarZ = 30000.f;
	const FIntVector RoomMin(-15, -17, -1), RoomMax(VLen + 16, VW + 16, 48);   // in blocchi della nave (pareti comprese)

	// il raggio del mouse contro la copia della nave (in blocchi della nave); sotto z 0 c'e' il pavimento dell'hangar
	bool HangarRay(const TMap<FIntVector, uint8>& Cells, const FVector& P, const FVector& InDir, float MaxT, FIntVector& OutV, FVector& OutN)
	{
		const FVector Dir = InDir.GetSafeNormal();
		if (Dir.IsNearlyZero()) { return false; }
		FIntVector V(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), FMath::FloorToInt(P.Z));
		const int32 Step[3] = { Dir.X > 0 ? 1 : -1, Dir.Y > 0 ? 1 : -1, Dir.Z > 0 ? 1 : -1 };
		double TMax[3], TDelta[3];
		for (int32 a = 0; a < 3; ++a)
		{
			if (FMath::Abs(Dir[a]) < 1e-9) { TMax[a] = 1e30; TDelta[a] = 1e30; continue; }
			const double Next = (Step[a] > 0) ? (V[a] + 1) : V[a];
			TMax[a] = (Next - P[a]) / Dir[a];
			TDelta[a] = FMath::Abs(1.0 / Dir[a]);
		}
		int32 LastAxis = -1;
		double T = 0.0;
		for (int32 It = 0; It < 600 && T <= MaxT; ++It)
		{
			const uint8* C = Cells.Find(V);
			if ((C && *C) || V.Z < 0)
			{
				OutV = V;
				OutN = FVector::ZeroVector;
				if (LastAxis >= 0) { OutN[LastAxis] = -Step[LastAxis]; }
				else { OutN.Z = 1.f; }
				return true;
			}
			const int32 A = (TMax[0] < TMax[1]) ? (TMax[0] < TMax[2] ? 0 : 2) : (TMax[1] < TMax[2] ? 1 : 2);
			T = TMax[A];
			TMax[A] += TDelta[A];
			V[A] += Step[A];
			LastAxis = A;
		}
		return false;
	}
}

void AEyeTerraBase::ToggleEditor(AEyeSurvivor* By, bool bAnywhere)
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
		const int32 Changed = HangarEdits.Num();
		CloseHangarRoom();
		By->Teleport(HangarReturn);
		By->ShowMessage(Changed > 0 ? FString::Printf(TEXT("HANGAR CHIUSO: %d BLOCCHI CAMBIATI, LA NAVE E' PRONTA (E SALVATA)"), Changed) : FString(TEXT("HANGAR CHIUSO")), 3.f, true);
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
	if (!bAnywhere && FVector::Dist(By->GetActorLocation(), GetShipCenter()) > 9000.f)
	{
		By->ShowMessage(TEXT("AVVICINATI ALLA NAVE PER L'EDITOR (N)"), 2.f);
		return;
	}
	bEditing = true;
	EditOpenTime = Time;
	Editor = By;
	HangarReturn = By->GetActorLocation();
	OpenHangarRoom();
	By->SetShipEditing(true);
	By->Teleport(HangarBase + FVector(VLen * 0.5f, -12.f, 20.f) * VoxelSize);
	By->SetView(90.f, -25.f);
	By->ShowMessage(TEXT("HANGAR: QUI LA NAVE NON SI ROMPE. N PER USCIRE"), 3.f);
}

void AEyeTerraBase::OpenHangarRoom()
{
	CloseHangarRoom();
	HangarEdits.Reset();
	CollectShipCells(HangarCells);
	// sopra la nave vera (lo stesso pezzo di mondo resta caricato), oltre il tetto del mondo a blocchi
	const FVector C = GetShipCenter();
	HangarBase = FVector(C.X - VLen * 0.5f * VoxelSize, C.Y - VW * 0.5f * VoxelSize, HangarZ);
	RebuildHangarMesh();

	// la stanza: pavimento, soffitto, quattro pareti, strisce di luce e lampade
	const FVector Lo = HangarBase + FVector(RoomMin) * VoxelSize;
	const FVector Hi = HangarBase + FVector(RoomMax + FIntVector(1, 1, 1)) * VoxelSize;
	const FVector Mid = (Lo + Hi) * 0.5f;
	const FVector Sz = Hi - Lo;
	constexpr float Th = 200.f;
	auto Wall = [&](const FVector& At, const FVector& Size, const FLinearColor& Col, float Em)
	{
		UStaticMeshComponent* M = Box(RootComponent, FVector::ZeroVector, FVector(100.f), Col, 0.6f, 0.5f, Em);
		M->SetAbsolute(true, true, true);
		M->SetWorldLocation(At);
		M->SetWorldScale3D(Size / 100.f);
		HangarRoom.Add(M);
	};
	const FLinearColor Metal(0.16f, 0.17f, 0.19f), Floor(0.1f, 0.1f, 0.11f), Stripe(0.9f, 0.65f, 0.1f);
	Wall(FVector(Mid.X, Mid.Y, Lo.Z + VoxelSize - Th * 0.5f), FVector(Sz.X, Sz.Y, Th), Floor, 0.f);   // il pavimento (sotto la nave, z 0)
	Wall(FVector(Mid.X, Mid.Y, Hi.Z + Th * 0.5f), FVector(Sz.X, Sz.Y, Th), Metal, 0.f);
	Wall(FVector(Lo.X - Th * 0.5f, Mid.Y, Mid.Z), FVector(Th, Sz.Y + Th * 2.f, Sz.Z + Th * 2.f), Metal, 0.f);
	Wall(FVector(Hi.X + Th * 0.5f, Mid.Y, Mid.Z), FVector(Th, Sz.Y + Th * 2.f, Sz.Z + Th * 2.f), Metal, 0.f);
	Wall(FVector(Mid.X, Lo.Y - Th * 0.5f, Mid.Z), FVector(Sz.X, Th, Sz.Z + Th * 2.f), Metal, 0.f);
	Wall(FVector(Mid.X, Hi.Y + Th * 0.5f, Mid.Z), FVector(Sz.X, Th, Sz.Z + Th * 2.f), Metal, 0.f);
	// strisce gialle sul pavimento attorno alla nave, file di luci sul soffitto
	const float FloorTop = Lo.Z + VoxelSize + 2.f;
	const FVector S0 = HangarBase + FVector(-3.f, -3.f, 0.f) * VoxelSize, S1 = HangarBase + FVector(VLen + 3.f, VW + 3.f, 0.f) * VoxelSize;
	Wall(FVector((S0.X + S1.X) * 0.5f, S0.Y, FloorTop), FVector(S1.X - S0.X, 40.f, 4.f), Stripe, 0.3f);
	Wall(FVector((S0.X + S1.X) * 0.5f, S1.Y, FloorTop), FVector(S1.X - S0.X, 40.f, 4.f), Stripe, 0.3f);
	Wall(FVector(S0.X, (S0.Y + S1.Y) * 0.5f, FloorTop), FVector(40.f, S1.Y - S0.Y, 4.f), Stripe, 0.3f);
	Wall(FVector(S1.X, (S0.Y + S1.Y) * 0.5f, FloorTop), FVector(40.f, S1.Y - S0.Y, 4.f), Stripe, 0.3f);
	for (int32 k = 0; k < 4; ++k)
	{
		const float Y = FMath::Lerp(Lo.Y, Hi.Y, (k + 0.5f) / 4.f);
		Wall(FVector(Mid.X, Y, Hi.Z - 10.f), FVector(Sz.X * 0.9f, 60.f, 20.f), FLinearColor(0.9f, 0.95f, 1.f), 8.f);
	}
	for (int32 i = 0; i < 3; ++i)
	for (int32 j = 0; j < 2; ++j)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetAbsolute(true, true, true);
		L->SetWorldLocation(FVector(FMath::Lerp(Lo.X, Hi.X, (i + 0.5f) / 3.f), FMath::Lerp(Lo.Y, Hi.Y, (j + 0.5f) / 2.f), Hi.Z - 300.f));
		L->SetIntensity(60000.f);
		L->SetAttenuationRadius(5000.f);
		L->SetLightColor(FLinearColor(0.9f, 0.95f, 1.f));
		L->SetCastShadows(false);
		L->RegisterComponent();
		HangarRoom.Add(L);
	}
}

void AEyeTerraBase::RebuildHangarMesh()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	if (!HangarMesh)
	{
		HangarMesh = NewObject<UProceduralMeshComponent>(this);
		HangarMesh->SetupAttachment(RootComponent);
		HangarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HangarMesh->SetAbsolute(true, true, true);
		HangarMesh->RegisterComponent();
		HangarMesh->bNeverDistanceCull = true;
		HangarMesh->SetMaterial(0, W->GetVoxelMaterial());
	}
	const FIntVector Min(-20, -20, -2);
	HangarMesh->SetWorldLocation(HangarBase + FVector(Min) * VoxelSize);
	HangarMesh->ClearAllMeshSections();
	W->BuildCellMesh(HangarCells, Min, HangarMesh);
	HangarMesh->SetVisibility(true);
}

void AEyeTerraBase::CloseHangarRoom()
{
	// le modifiche passano alla nave vera (anche in rete: SetVoxel), poi si salva tutto su file
	if (HangarEdits.Num() > 0)
	{
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			for (const TPair<FIntVector, uint8>& E : HangarEdits)
			{
				W->SetVoxel(ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z), E.Value);
			}
		}
		RebuildShipExpected();
		ShipDamage = FindShipDamage(nullptr);
		SaveShipCustom();
		HangarEdits.Reset();
	}
	for (USceneComponent* C : HangarRoom) { if (C) { C->DestroyComponent(); } }
	HangarRoom.Reset();
	if (HangarMesh)
	{
		HangarMesh->ClearAllMeshSections();
		HangarMesh->SetVisibility(false);
	}
	HangarCells.Reset();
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
		CloseHangarRoom();
		if (E) { E->SetShipEditing(false); if (!E->IsDead()) { E->Teleport(HangarReturn); } }
		if (EditGhostMesh) { EditGhostMesh->SetVisibility(false); }
		return;
	}
	{
		// nell'hangar si vola, ma non si esce dalle pareti
		const FVector Lo = HangarBase + FVector(RoomMin + FIntVector(1, 1, 1)) * VoxelSize;
		const FVector Hi = HangarBase + FVector(RoomMax - FIntVector(1, 1, 4)) * VoxelSize;
		const FVector P = E->GetActorLocation();
		const FVector Q(FMath::Clamp(P.X, Lo.X, Hi.X), FMath::Clamp(P.Y, Lo.Y, Hi.Y), FMath::Clamp(P.Z, Lo.Z, Hi.Z));
		if (!Q.Equals(P, 1.f)) { E->Teleport(Q); }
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
	}

	const FVector Eye = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : E->GetActorLocation();
	const FVector Look = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation().Vector() : FVector::ForwardVector;
	// tutto avviene sulla COPIA nell'hangar, in coordinate della nave (V, Place, GV sono gia' "locali")
	FIntVector V;
	FVector N;
	bEditGhost = HangarRay(HangarCells, (Eye - HangarBase) / VoxelSize, Look, 4000.f / VoxelSize, V, N);
	bEditRemove = PC->IsInputKeyDown(EKeys::RightMouseButton);
	const FIntVector Place = V + FIntVector(FMath::RoundToInt(N.X), FMath::RoundToInt(N.Y), FMath::RoundToInt(N.Z));
	if (!EditGhostMesh)
	{
		EditGhostMesh = Box(RootComponent, FVector::ZeroVector, FVector(54.f), FLinearColor(0.3f, 1.f, 0.4f), 0.5f, 0.f, 4.f);
		EditGhostMesh->SetAbsolute(true, true, true);
		EditGhostMesh->SetWorldScale3D(FVector(0.54f));
		EditGhostMesh->SetCastShadow(false);
	}
	const FIntVector GV = bEditRemove ? V : Place;
	EditGhostPos = HangarBase + (FVector(GV) + FVector(0.5f)) * VoxelSize;
	EditGhostMesh->SetVisibility(bEditGhost);
	EditGhostMesh->SetWorldLocation(EditGhostPos);
	const bool bInside = InEditBox(GV);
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
	auto IsFull = [this](const FIntVector& L) { const uint8* C = HangarCells.Find(L); return C && *C; };
	auto PutOne = [&](const FIntVector& L, uint8 T)
	{
		if (!InEditBox(L)) { return; }
		if (T && IsFull(L)) { return; }
		if (T) { HangarCells.Add(L, T); }
		else { HangarCells.Remove(L); }
		HangarEdits.Add(L, T);
		ShipCustom.Add(L, T);
	};
	auto Center = [this](const FIntVector& L) { return HangarBase + (FVector(L) + FVector(0.5f)) * VoxelSize; };
	if (bRemove && !bPlace)
	{
		if (IsFull(V))
		{
			PutOne(V, 0);
			if (FX) { FX->Sparks(Center(V), N, 10, FLinearColor(1.f, 0.4f, 0.2f), 600.f); }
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
		if (FX) { FX->Sparks(Center(Place), N, 8, FLinearColor(0.4f, 1.f, 0.5f), 500.f); }
		if (S) { S->Play2D(TEXT("build"), 0.5f, 1.3f); }
	}
	RebuildShipExpected();
	RebuildHangarMesh();
	SaveShipCustom();   // anche se il gioco si chiude dentro l'hangar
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
				ShipCustom.Add(L, T);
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
	SaveShipCustom();
	if (bEditing) { CollectShipCells(HangarCells); RebuildHangarMesh(); }
}
