// EYE IN THE SKY - (Claude di Manu) ATTERRARE DAVVERO SU UN INCROCIATORE. Prima F ti teletrasportava sul tetto e la nave
// restava a mezz'aria. Ora la NAVETTA e la NAVE-CASA scendono da sole sulla piazzola (si vede tutta la manovra), toccano,
// restano posate, ci si cammina attorno e dentro, e si riparte da li'. Se qualcuno guida l'incrociatore, viaggiano con lui.
// Le piazzole sono in Space/EyeDeckPlan.h; il ponte in Space/EyeCruiserDeck.cpp.
#include "Components/PointLightComponent.h"
#include "EngineUtils.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeDeckPlan.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeFlightControls.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	float Square90(float Yaw) { return FRotator::NormalizeAxis(FMath::RoundToFloat(Yaw / 90.f) * 90.f); }

	/** La manovra: da dove sei al punto di riposo. Sotto la pista prima si sale (uscendo di lato se sopra c'e' lo scafo),
	 *  poi ci si porta sopra la piazzola, poi giu' piano. */
	FVector DeckPath(const AEyeSkyWar* SW, int32 Cap, const FVector& Pos, const FVector& Rest, float Above, float T, float& OutSpeed)
	{
		const float DXY = FVector::Dist2D(Pos, Rest);
		if (DXY < 30.f)
		{
			OutSpeed = FMath::Clamp((Pos.Z - Rest.Z) * 1.1f, 110.f, 1800.f);
			return Rest;
		}
		const float High = Rest.Z + (DXY > 1500.f ? Above * 2.f : Above);
		OutSpeed = 5000.f;
		if (Pos.Z < Rest.Z + Above * 0.6f && T < 22.f)
		{
			FVector Hit;
			if (SW->RayHit(Pos, FVector::UpVector, High - Pos.Z + 400.f, Hit))
			{
				const FTransform H = SW->GetCapitalTransform(Cap);
				const float Side = H.InverseTransformPositionNoScale(Pos).Y >= 0.f ? 1.f : -1.f;
				return Pos + H.GetUnitAxis(EAxis::Y) * Side * 4000.f;
			}
			return FVector(Pos.X, Pos.Y, High);
		}
		OutSpeed = FMath::Clamp(DXY * 1.3f, 220.f, 7000.f);
		return FVector(Rest.X, Rest.Y, High);
	}

	void Dust(UObject* Ctx, const FVector& At, float Size)
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx)) { FX->Smoke(At, 8, Size, FLinearColor(0.55f, 0.55f, 0.58f), 2.6f, 50.f); }
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(TEXT("metal_break"), At, 0.8f, 0.7f, 9000.f); }
		AEyeSurvivor::Shake(Ctx, At, 0.35f, 6000.f);
	}
}

// ===========================================================================
// LA NAVETTA
// ===========================================================================

FVector AEyeWingShip::DeckRest(const AEyeSpacePirateShip& D) const
{
	int32 MinZ = MAX_int32;
	for (const FIntVector& L : LocalCols) { MinZ = FMath::Min(MinZ, L.Z); }
	if (MinZ == MAX_int32) { MinZ = 0; }
	return D.PadPoint(DeckPad) + FVector(0.f, 0.f, (CenterLocal().Z - MinZ) * VoxelSize + 1.f);
}

bool AEyeWingShip::StartDeckLanding(int32 Cap, AEyeSurvivor* By)
{
	const AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, Cap);
	const AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!D || !SW) { return false; }
	const int32 Pad = D->FreePad(Pos, false, this);
	if (Pad < 0)
	{
		if (By) { By->ShowMessage(TEXT("PISTA PIENA: NON C'E' UNA PIAZZOLA LIBERA"), 2.5f, true); }
		return true;
	}
	LeaveDeck();
	DeckCap = Cap; DeckPad = Pad; DeckPhase = 1; DeckT = 0.f;
	bLanding = bHyper = bAutopilot = bComing = bAutoLand = false;
	AlignCap = INDEX_NONE;
	Throttle = 0.f;
	Vel = FVector::ZeroVector;
	if (By) { By->ShowMessage(FString::Printf(TEXT("ATTERRAGGIO SULLA PISTA DI %s   |   [X] ANNULLA"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap))), 4.f, true); }
	return true;
}

void AEyeWingShip::LeaveDeck()
{
	if (AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, DeckCap)) { D->UnstampShip(this); }
	DeckCap = DeckPad = -1;
	DeckPhase = 0;
}

void AEyeWingShip::DeckCenters(TArray<FVector>& Out) const
{
	Out.Reset(Cells.Num());
	for (const TPair<FIntVector, uint8>& C : Cells) { Out.Add(LocalToWorld(FVector(C.Key) + FVector(0.5f))); }
}

/** true: in questo fotogramma la navetta e' affare della pista (scende, sta posata, risale). */
bool AEyeWingShip::UpdateDeck(float Dt, AEyeSurvivor* Me)
{
	if (DeckPhase == 0) { return false; }
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!SW || SW->IsCapitalSinking(DeckCap) || bComing || bFalling || HangarPhase >= 0 || DockGoal >= 0 || Dock >= 0)
	{
		LeaveDeck();   // chiamata altrove, o l'incrociatore cade: la navetta e' di nuovo libera
		return false;
	}
	AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, DeckCap);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FTransform Hull0 = SW->GetCapitalTransform(DeckCap);
	DeckT += Dt;
	if (DeckPhase == 2)
	{
		Vel = FVector::ZeroVector;
		if (Engine) { Engine->SetIntensity(0.f); }
		if (!D)
		{
			// il ponte non c'e' (qualcuno guida l'incrociatore): posata sul dorso, va con lui
			Pos = Hull0.TransformPositionNoScale(DeckLocal);
			Rot = (Hull0.GetRotation() * DeckLocalQ).Rotator();
			ApplyTransform();
			SendNet(Dt, false);
			return true;
		}
		const FVector Rest = DeckRest(*D);
		if (!D->HasShip(this) || FVector::DistSquared(Pos, Rest) > 1.f)
		{
			Pos = Rest;
			Rot = FRotator(0.f, Square90(Rot.Yaw), 0.f);
			TArray<FVector> Cs;
			DeckCenters(Cs);
			D->StampShip(this, Cs);
			DeckLocal = Hull0.InverseTransformPositionNoScale(Pos);
			DeckLocalQ = Hull0.GetRotation().Inverse() * Rot.Quaternion();
		}
		if (Me && PC && !Me->IsRiding() && !Me->IsDead() && !Me->IsInMenu() && FVector::DistSquared(Me->GetActorLocation(), Pos) < FMath::Square(700.f))
		{
			if (Time - DeckHint > 0.5f) { DeckHint = Time; Me->ShowMessage(TEXT("[F] NAVETTA: RIPARTI"), 0.6f); }
			if (PC->WasInputKeyJustPressed(EKeys::F) && Me->CheckPilotVisor()) { SitDown(Me); }
		}
		ApplyTransform();
		SendNet(Dt, false);
		return true;
	}
	if (!D) { LeaveDeck(); return false; }
	const FVector Rest = DeckRest(*D);
	const FVector Old = Pos;
	if (DeckPhase == 1)
	{
		if (bPiloted && Me && PC && DeckT > 0.4f && !Me->IsInMenu() && PC->WasInputKeyJustPressed(EKeys::X))
		{
			LeaveDeck();
			Me->ShowMessage(TEXT("ATTERRAGGIO ANNULLATO: GUIDI TU"), 1.8f);
			return false;
		}
		float Speed = 0.f;
		const FVector Way = DeckPath(SW, DeckCap, Pos, Rest, 900.f, DeckT, Speed);
		Pos = FMath::VInterpConstantTo(Pos, Way, Dt, FMath::Min(Speed, 800.f + DeckT * 4000.f));
		Rot.Yaw = FMath::FixedTurn(Rot.Yaw, Square90(Rot.Yaw), 70.f * Dt);
		Rot.Pitch = FMath::FInterpTo(Rot.Pitch, 0.f, Dt, 4.f);
		Rot.Roll = FMath::FInterpTo(Rot.Roll, 0.f, Dt, 4.f);
		if (Engine) { Engine->SetIntensity(40000.f); }
		if (FVector::DistSquared(Pos, Rest) < 1.f)
		{
			// tocca
			Pos = Rest;
			Rot = FRotator(0.f, Square90(Rot.Yaw), 0.f);
			DeckPhase = 2;
			ApplyTransform();
			Dust(this, D->PadPoint(DeckPad), 420.f);
			TArray<FVector> Cs;
			DeckCenters(Cs);
			D->StampShip(this, Cs);
			DeckLocal = Hull0.InverseTransformPositionNoScale(Pos);
			DeckLocalQ = Hull0.GetRotation().Inverse() * Rot.Quaternion();
			UE_LOG(LogTemp, Display, TEXT("EyePista: navetta posata sulla piazzola %d dopo %.1f s"), DeckPad, DeckT);
			if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted)
			{
				// il pilota scende accanto, in piedi sulla pista, e guarda verso lo scalone piu' vicino
				bPiloted = false;
				Pilot.Reset();
				P->SetRiding(false);
				// (Claude di Manu) il punto dove si scende si cerca sulla pista vera: spazio libero tutt'attorno (un metro e mezzo), vicino alla
				// navetta e dalla parte dello scalone. Prima era un punto fisso di fianco: su certe piazzole finiva dentro la navetta
				const FVector A = D->GetRoofPoint(31.f, 6.f), B = D->GetRoofPoint(D->Len - 31.f, D->Wid - 6.f);
				FVector Out = LocalToWorld(FVector(CenterLocal().X, -2.2f, 0.f));
				{
					const FVector Ps = D->ToShip(Pos);
					const FVector Go = D->ToShip(FVector::DistSquared(A, Pos) < FVector::DistSquared(B, Pos) ? A : B);
					float Best = 1e9f;
					for (int32 y = -16; y <= 16; ++y)
					{
						for (int32 x = -16; x <= 16; ++x)
						{
							const FVector C(FMath::FloorToFloat(Ps.X) + x + 0.5f, FMath::FloorToFloat(Ps.Y) + y + 0.5f, 0.f);
							const float Near = FVector::Dist2D(C, Ps);
							if (Near < 5.f || Near > 15.f) { continue; }
							const float Score = FMath::Abs(Near - 8.f) * 2.f + FVector::Dist2D(C, Go) * 0.35f;
							if (Score >= Best) { continue; }
							bool bFree = true;
							for (int32 j = -3; j <= 3 && bFree; ++j) { for (int32 i = -3; i <= 3 && bFree; ++i) { bFree = D->IsWalkable(C.X + i, C.Y + j, FEyeDeckPlan::Roof); } }
							if (bFree) { Best = Score; Out = D->GetRoofPoint(C.X, C.Y); }
						}
					}
				}
				Out.Z = D->PadPoint(DeckPad).Z + 5.f;
				P->Teleport(Out);
				P->SetView(((FVector::DistSquared(A, Out) < FVector::DistSquared(B, Out) ? A : B) - Out).Rotation().Yaw, -6.f);
				P->ShowMessage(FString::Printf(TEXT("SEI SULLA PISTA DI %s. SI SCENDE DAI DUE CHIOSCHI AZZURRI \"SCALE\""), AEyeSkyWar::CapitalName(SW->GetCapitalSide(DeckCap))), 5.f, true);
			}
			bPiloted = false;
			SendNet(0.f, true);
			return true;
		}
	}
	else
	{
		// riparte: su dritta, fuori dalla pista, poi guidi tu
		Pos.Z += FMath::Min(200.f + DeckT * 900.f, 1400.f) * Dt;
		if (Engine) { Engine->SetIntensity(50000.f); }
		if (Pos.Z > Rest.Z + 950.f)
		{
			DeckCap = DeckPad = -1;
			DeckPhase = 0;
			Vel = FVector(0.f, 0.f, 500.f);
			Throttle = 0.f;
			bHelmInit = false;
		}
	}
	if (DeckPhase != 0) { Vel = (Pos - Old) / FMath::Max(Dt, 0.001f); }
	if (AEyeSurvivor* P = Pilot.Get(); P && bPiloted) { P->Teleport(LocalToWorld(HelmLocal())); }
	ApplyTransform();
	SendNet(Dt, false);
	return true;
}

/** Le navette degli altri posate su una pista: solide anche qui. */
void AEyeWingShip::StampRemote(float Dt)
{
	DeckT -= Dt;
	if (DeckT > 0.f) { return; }
	DeckT = 0.5f;
	AEyeSpacePirateShip* On = nullptr;
	if (!bPiloted && FVector(NetLast.Vel).IsNearlyZero(5.f))
	{
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It) { if (It->IsCapital() && !It->IsSinking() && It->LevelAt(Pos) == FEyeDeckPlan::Roof && It->ContainsFeet(Pos)) { On = *It; break; } }
	}
	if (On)
	{
		if (!On->HasShip(this)) { TArray<FVector> Cs; DeckCenters(Cs); On->StampShip(this, Cs); DeckCap = On->GetCapitalIndex(); }
	}
	else if (DeckCap >= 0) { LeaveDeck(); }
}

// ===========================================================================
// LA NAVE-CASA
// ===========================================================================

/** Dove deve stare la nave (ShipOffset) perche' la pancia tocchi la piazzola e i suoi blocchi cadano nella griglia del ponte. */
FVector AEyeTerraBase::PadOffset(const AEyeSpacePirateShip& D, float Yaw) const
{
	const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
	auto At = [&](const FVector& L) { return ShipPivot + Q.RotateVector(L - ShipPivot); };
	const FVector Belly = FVector((ShipMin.X + ShipMax.X + 1) * 0.5f, (ShipMin.Y + ShipMax.Y + 1) * 0.5f, ShipMin.Z) * VoxelSize;
	FVector Off = D.PadPoint(0) - At(Belly);
	const FVector Corner = At(FVector(ShipMin) * VoxelSize) + Off - D.GetFrameOffset();
	Off.X += FMath::RoundToDouble(Corner.X / VoxelSize) * VoxelSize - Corner.X;
	Off.Y += FMath::RoundToDouble(Corner.Y / VoxelSize) * VoxelSize - Corner.Y;
	return Off;
}

bool AEyeTerraBase::LandOnDeck(int32 Cap, AEyeSurvivor* By)
{
	const AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, Cap);
	const AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!D || !SW || !bFlying) { return false; }
	if (D->FreePad(GetShipCenter(), true, this) < 0 || GetDockedCount() > 0)
	{
		if (By) { By->ShowMessage(GetDockedCount() > 0 ? TEXT("PRIMA SGANCIA LE NAVI ATTACCATE AI FIANCHI") : TEXT("LA PIAZZOLA GRANDE E' OCCUPATA"), 3.f, true); }
		return true;
	}
	PadCap = Cap; PadPhase = 1; PadT = 0.f;
	bLanding = bLandSeek = bAutopilot = bHyper = false;
	FlySpeed = 0.f;
	if (By) { By->ShowMessage(FString::Printf(TEXT("LA NAVE-CASA SI POSA SULLA PISTA DI %s   |   [X] ANNULLA"), AEyeSkyWar::CapitalName(SW->GetCapitalSide(Cap))), 4.f, true); }
	return true;
}

void AEyeTerraBase::LeavePad()
{
	PadPhase = 0;
	PadCap = -1;
	if (AEyeSpacePirateShip* D = PadStamp.Get()) { D->UnstampShip(this); }
	PadStamp.Reset();
}

/** Chi guida la nave: true se in questo fotogramma e' la pista a muoverla. */
bool AEyeTerraBase::UpdatePad(float Dt, AEyeSurvivor* R)
{
	if (PadPhase == 0) { return false; }
	const AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!SW || SW->IsCapitalSinking(PadCap) || bSummoned || bLanding || bWrecking || WarpTime >= 0.f) { LeavePad(); return false; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	auto Hit = [&](const FKey& K) { return R && PC && bSeated && !R->IsInMenu() && PC->WasInputKeyJustPressed(K); };
	const AEyeSpacePirateShip* D = AEyeSpacePirateShip::OfCapital(this, PadCap);
	const FTransform Hull0 = SW->GetCapitalTransform(PadCap);
	const FVector OldOff = ShipOffset;
	const FQuat OldQ = ShipQuat;
	const float OldYaw = ShipYaw;
	PadT += Dt;
	ShipPitch = FMath::FInterpTo(ShipPitch, 0.f, Dt, 4.f);
	ShipRoll = FMath::FInterpTo(ShipRoll, 0.f, Dt, 4.f);
	UpdateFeel(Dt, true);
	const float Flat = FMath::Abs(FRotator::NormalizeAxis(ShipYaw)) < 90.f ? 0.f : 180.f;
	if (PadPhase == 2 && !D)
	{
		// qualcuno guida l'incrociatore: la casa resta posata sul dorso e va con lui
		ShipPitch = ShipRoll = 0.f; ResetFeel();
		ShipYaw = FRotator::NormalizeAxis(Hull0.Rotator().Yaw + PadRelYaw);
		MakeShipQuat();
		ShipOffset += Hull0.TransformPositionNoScale(PadLocal) - GetShipCenter();
	}
	else if (!D) { LeavePad(); return false; }
	else if (PadPhase == 2)
	{
		ShipPitch = ShipRoll = 0.f; ResetFeel();
		ShipYaw = Flat;
		MakeShipQuat();
		ShipOffset = PadOffset(*D, Flat);
		PadLocal = Hull0.InverseTransformPositionNoScale(GetShipCenter());
		PadRelYaw = FRotator::NormalizeAxis(ShipYaw - Hull0.Rotator().Yaw);
		if (Hit(EKeys::SpaceBar) || Hit(EKeys::W)) { PadPhase = 3; PadT = 0.f; R->ShowMessage(TEXT("SI RIPARTE"), 1.5f, true); }
		else if (bSeated && R && Time - PadHint > 5.f) { PadHint = Time; R->ShowMessage(TEXT("POSATA SULLA PISTA. [F] ALZATI: ESCI DAI PORTELLONI DELL'HANGAR   |   [SPAZIO] RIPARTI"), 4.5f); }
	}
	else if (PadPhase == 1)
	{
		if (PadT > 0.4f && Hit(EKeys::X)) { LeavePad(); R->ShowMessage(TEXT("ATTERRAGGIO ANNULLATO: GUIDI TU"), 1.8f); return false; }
		ShipYaw = FMath::FixedTurn(ShipYaw, Flat, 45.f * Dt);
		MakeShipQuat();
		const FVector Rest = PadOffset(*D, Flat);
		const FVector Shift = GetShipCenter() - ShipOffset;   // la manovra si fa col centro della nave
		float Speed = 0.f;
		const FVector Goal = DeckPath(SW, PadCap, GetShipCenter(), Rest + Shift, 1500.f, PadT, Speed);
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(ShipYaw, Flat)) > 1.f && FVector::Dist2D(ShipOffset, Rest) < 30.f) { Speed = 0.f; }   // prima dritta, poi giu'
		ShipOffset = FMath::VInterpConstantTo(ShipOffset, Goal - Shift, Dt, FMath::Min(Speed, 600.f + PadT * 3000.f));
		if (FVector::DistSquared(ShipOffset, Rest) < 1.f && FMath::Abs(FMath::FindDeltaAngleDegrees(ShipYaw, Flat)) < 1.f)
		{
			PadPhase = 2;
			PadHint = Time - 5.f;
			ShipOffset = Rest;
			ShipYaw = Flat;
			MakeShipQuat();
			Dust(this, D->PadPoint(0), 900.f);
			UE_LOG(LogTemp, Display, TEXT("EyePista: nave-casa posata dopo %.1f s"), PadT);
		}
	}
	else
	{
		MakeShipQuat();
		ShipOffset.Z += FMath::Min(150.f + PadT * 700.f, 1500.f) * Dt;
		if (ShipOffset.Z > PadOffset(*D, Flat).Z + 1700.f) { LeavePad(); ShipVel = FVector(0.f, 0.f, 400.f); }
	}
	if (PadPhase != 0) { ShipVel = PadPhase == 2 ? FVector::ZeroVector : (ShipOffset - OldOff) / FMath::Max(Dt, 0.001f); }
	FlySpeed = 0.f;
	CarryAboard(OldOff, OldQ, OldYaw);
	UpdateShipVisual(Dt);
	if (R && bSeated)
	{
		FVector Cab; FRotator Look;
		GetShipCabin(Cab, Look);
		R->Teleport(FlyPoint(Cab));
	}
	SendNetShip(Dt, false);
	return true;
}

/** Su ogni computer: la casa e' posata su una pista? Allora i suoi blocchi entrano nella griglia del ponte e si cammina
 *  da dentro la nave alla pista senza cambiare regole. Davanti ai portelloni dell'hangar compaiono i gradini. */
void AEyeTerraBase::SyncPad(float Dt)
{
	PadSync -= Dt;
	if (PadSync > 0.f) { return; }
	PadSync = 0.25f;
	AEyeSpacePirateShip* On = nullptr;
	if (bFlying && ShipCells.Num() > 0 && ShipVel.IsNearlyZero(5.f) && PadPhase != 1 && PadPhase != 3)
	{
		const float Flat = FMath::Abs(FRotator::NormalizeAxis(ShipYaw)) < 90.f ? 0.f : 180.f;
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(ShipYaw, Flat)) < 0.5f)
		{
			for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
			{
				if (It->IsCapital() && !It->IsSinking() && FVector::DistSquared(PadOffset(**It, Flat), ShipOffset) < 225.f) { On = *It; break; }
			}
		}
	}
	AEyeSpacePirateShip* Was = PadStamp.Get();
	if (Was && Was != On) { Was->UnstampShip(this); }
	PadStamp = On;
	if (!On || (Was == On && On->HasShip(this) && PadCells == ShipCells.Num() + WalkSolids.Num())) { return; }
	PadCells = ShipCells.Num() + WalkSolids.Num();
	TArray<FVector> Cs, Steps;
	Cs.Reserve(ShipCells.Num() + WalkSolids.Num());
	for (const FIntVector& C : WalkSolids) { Cs.Add(FlyPoint((FVector(C) + FVector(0.5f)) * VoxelSize)); }   // (Claude di Manu) la navetta e il cruscotto
	for (const TPair<FIntVector, uint8>& C : ShipCells) { Cs.Add(FlyPoint((FVector(C.Key) + FVector(0.5f)) * VoxelSize)); }
	const float Floor = On->PadPoint(0).Z;
	const int32 Up = FMath::Clamp(FMath::RoundToInt((HangarPoint(FVector(17.f, 10.f, 2.f)).Z - Floor) / VoxelSize), 0, 8);
	for (int32 K = 1; K < Up; ++K) for (int32 X = 14; X <= 21; ++X) for (int32 H = 0; H < Up - K; ++H) for (const float Y : { 0.5f - K, 19.5f + K })
	{
		FVector P = HangarPoint(FVector(X + 0.5f, Y, 2.f));
		P.Z = Floor + (H + 0.5f) * VoxelSize;
		Steps.Add(P);
	}
	On->StampShip(this, Cs, &Steps);
	UE_LOG(LogTemp, Display, TEXT("EyePista: nave-casa solida sul ponte, %d blocchi, soglia dell'hangar a %d gradini"), Cs.Num(), Up);
}
