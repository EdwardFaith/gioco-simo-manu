// EYE IN THE SKY - (Claude di Simo) la SAGOMA del mezzo che guidi e la lista delle armi (Terra/EyeVehicleHud.h).
#include "Terra/EyeVehicleHud.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeConquest.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"

#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
	const FLinearColor RideBone(0.9f, 0.945f, 0.96f), RideDim(0.54f, 0.67f, 0.72f, 0.94f), RideHot(1.f, 0.72f, 0.25f), RideSafe(0.42f, 0.86f, 0.8f);   // intero: sempre verde acqua (il rosso vuol dire rotto, anche per i rossi)

	/** Il colore del danno: il colore del mezzo, giallo, arancio, rosso. */
	FLinearColor HurtColor(const FLinearColor& Base, float H)
	{
		const FLinearColor Ye(0.98f, 0.8f, 0.15f), Re(1.f, 0.13f, 0.08f);
		if (H < 0.12f) { return Base; }
		return H < 0.5f ? FMath::Lerp(Base, Ye, (H - 0.12f) / 0.38f) : FMath::Lerp(Ye, Re, FMath::Min(1.f, (H - 0.5f) / 0.4f));
	}
	float Glow(float Now, float At, float Len) { return FMath::Clamp(1.f - (Now - At) / Len, 0.f, 1.f); }
}

// ----------------------------------------------------------------------
// I mezzi: che parti hanno e quali armi
// ----------------------------------------------------------------------
void AEyeVehicle::FillRide(FEyeRideInfo& I) const
{
	const float Now = GetWorld()->GetTimeSeconds();
	SyncZones();
	const float Zf = GetZone(ZFront), Zb = GetZone(ZBack), Zl = GetZone(ZLeft), Zr = GetZone(ZRight), Zt = GetZone(ZTop);
	I.Name = GetKindName();
	I.Hull = GetHealth01();
	I.Kmh = IsGunship() ? GVel.Size() * 0.036f : GetSpeedKmh();
	const float Main = Glow(Now, ShotAt[0], 0.35f);
	auto Tire = [&I](float X, float Y, float W, float H, float Deg) { I.Rect(X - W, Y - H, X + W, Y + H, 0.f, Deg, FVector2D(X, Y)).bPlain = true; };
	switch (Kind)
	{
	case EEyeVehicleKind::Jeep:
	case EEyeVehicleKind::Sedan:
	{
		const bool bCar = Kind == EEyeVehicleKind::Sedan;
		const float W = bCar ? 0.4f : 0.36f;
		for (const float Sg : { -1.f, 1.f }) { Tire(Sg * (W + 0.07f), -0.55f, 0.075f, 0.17f, Steer); Tire(Sg * (W + 0.07f), 0.55f, 0.075f, 0.17f, 0.f); }
		I.Poly({ FVector2D(-W * 0.8f, -0.92f), FVector2D(W * 0.8f, -0.92f), FVector2D(W, -0.72f), FVector2D(W, -0.36f), FVector2D(-W, -0.36f), FVector2D(-W, -0.72f) }, Zf);
		I.Rect(-W, -0.33f, -0.02f, 0.42f, Zl);
		I.Rect(0.02f, -0.33f, W, 0.42f, Zr);
		I.Poly({ FVector2D(-W, 0.45f), FVector2D(W, 0.45f), FVector2D(W, 0.8f), FVector2D(W * 0.85f, 0.9f), FVector2D(-W * 0.85f, 0.9f), FVector2D(-W, 0.8f) }, Zb);
		break;
	}
	case EEyeVehicleKind::Tank:
	{
		I.Rect(-0.62f, -0.82f, -0.4f, 0.82f, Zl);
		I.Rect(0.4f, -0.82f, 0.62f, 0.82f, Zr);
		I.Poly({ FVector2D(-0.28f, -0.86f), FVector2D(0.28f, -0.86f), FVector2D(0.37f, -0.7f), FVector2D(0.37f, -0.02f), FVector2D(-0.37f, -0.02f), FVector2D(-0.37f, -0.7f) }, Zf);
		I.Rect(-0.37f, 0.01f, 0.37f, 0.8f, Zb);
		const FVector2D C(0.f, 0.05f);
		FEyeRidePart& Gun = I.Rect(-0.06f, -1.12f, 0.06f, -0.2f, Zt, TurretYaw, C);
		Gun.bWeapon = true; Gun.Fire = Main;
		I.Poly({ FVector2D(-0.2f, -0.28f), FVector2D(0.2f, -0.28f), FVector2D(0.29f, -0.08f), FVector2D(0.24f, 0.38f), FVector2D(-0.24f, 0.38f), FVector2D(-0.29f, -0.08f) }, Zt, TurretYaw, C);
		I.Gun(TEXT("CANNONE"), TEXT("CLIC"), 1.f - GetReload01(), Main);
		break;
	}
	case EEyeVehicleKind::Mech:
	{
		// di spalle: la sua destra e' la tua destra
		auto Cut = [this](int32 k) { return MechCut[k] >= 0 && Robot.Parts.IsValidIndex(MechCut[k]) && Robot.Parts[MechCut[k]].bGone; };
		for (const float Sg : { -1.f, 1.f }) { I.Rect(Sg * 0.23f - 0.13f, 0.22f, Sg * 0.23f + 0.13f, 0.58f, Zb); I.Poly({ FVector2D(Sg * 0.24f - 0.12f, 0.61f), FVector2D(Sg * 0.24f + 0.12f, 0.61f), FVector2D(Sg * 0.24f + 0.17f, 0.98f), FVector2D(Sg * 0.24f - 0.17f, 0.98f) }, Zb); }
		I.Poly({ FVector2D(-0.4f, -0.58f), FVector2D(0.4f, -0.58f), FVector2D(0.27f, 0.18f), FVector2D(-0.27f, 0.18f) }, Zf);
		I.Poly({ FVector2D(-0.1f, -0.95f), FVector2D(0.1f, -0.95f), FVector2D(0.15f, -0.74f), FVector2D(0.1f, -0.62f), FVector2D(-0.1f, -0.62f), FVector2D(-0.15f, -0.74f) }, Zt).bGone = Cut(2);
		I.Rect(-0.65f, -0.58f, -0.44f, -0.12f, Zl).bGone = Cut(1);
		I.Rect(-0.65f, -0.09f, -0.47f, 0.34f, Zl).bGone = Cut(0) || Cut(1);
		I.Rect(0.44f, -0.58f, 0.65f, -0.12f, Zr);
		FEyeRidePart& Gun = I.Poly({ FVector2D(0.47f, -0.09f), FVector2D(0.74f, -0.09f), FVector2D(0.7f, 0.5f), FVector2D(0.51f, 0.5f) }, Zr);
		Gun.bWeapon = true; Gun.Fire = Main;
		I.Gun(TEXT("CANNONE DEL BRACCIO"), TEXT("CLIC"), 1.f - GetReload01(), Main);
		break;
	}
	case EEyeVehicleKind::Gunship:
	{
		const float Rkt = Glow(Now, ShotAt[1], 0.35f);
		auto Hp = [this](int32 k) { return Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f; };
		for (const float Sg : { -1.f, 1.f })
		{
			const int32 Eng = Sg < 0.f ? 4 : 5, Pod = Sg < 0.f ? 2 : 3;
			I.Rect(Sg * 0.38f - 0.2f, -0.2f, Sg * 0.38f + 0.2f, -0.04f, Sg < 0.f ? Zl : Zr);
			I.Disc(Sg * 0.72f, -0.1f, 0.24f, Hp(Eng)).bGone = !GunPart(Eng);
			FEyeRidePart& P = I.Rect(Sg * 0.33f - 0.08f, -0.5f, Sg * 0.33f + 0.08f, -0.22f, Hp(Pod));
			P.bWeapon = true; P.bGone = !GunPart(Pod); P.Fire = RocketSide == (Sg > 0.f) ? Rkt : 0.f;
		}
		FEyeRidePart& Gun = I.Rect(-0.05f, -1.08f, 0.05f, -0.8f, Hp(1), TurretYaw, FVector2D(0.f, -0.75f));
		Gun.bWeapon = true; Gun.bGone = !GunPart(1); Gun.Fire = Main;
		I.Poly({ FVector2D(-0.08f, -0.9f), FVector2D(0.08f, -0.9f), FVector2D(0.19f, -0.6f), FVector2D(0.19f, -0.22f), FVector2D(-0.19f, -0.22f), FVector2D(-0.19f, -0.6f) }, Zf);
		I.Rect(-0.19f, -0.19f, 0.19f, 0.35f, FMath::Max(Zt, FMath::Max(Zl, Zr)));
		I.Poly({ FVector2D(-0.14f, 0.38f), FVector2D(0.14f, 0.38f), FVector2D(0.06f, 0.95f), FVector2D(-0.06f, 0.95f) }, Zb);
		I.Alt = GetAltitude() / 100.f;
		I.Gun(TEXT("MITRAGLIERA"), TEXT("CLIC"), 1.f, Main, !GunPart(1));
		I.Gun(TEXT("RAZZI"), TEXT("DESTRO"), 1.f - RocketT / 0.45f, Rkt, !GunPart(2) && !GunPart(3));
		break;
	}
	case EEyeVehicleKind::Boat:
	case EEyeVehicleKind::Sub:
	{
		const float Sec = Glow(Now, ShotAt[1], 0.45f);
		auto Hp = [this](int32 k) { return Robot.Parts.IsValidIndex(k) ? FMath::Clamp(1.f - Robot.Parts[k].HP / FMath::Max(1.f, Robot.Parts[k].MaxHP), 0.f, 1.f) : 0.f; };
		if (IsBoat())
		{
			for (const float Sg : { -1.f, 1.f }) { const int32 k = Sg < 0.f ? 3 : 4; I.Rect(Sg * 0.15f - 0.09f, 0.9f, Sg * 0.15f + 0.09f, 1.08f, Hp(k)).bGone = !GunPart(k); }
			I.Poly({ FVector2D(0.f, -1.f), FVector2D(0.22f, -0.68f), FVector2D(0.3f, -0.32f), FVector2D(-0.3f, -0.32f), FVector2D(-0.22f, -0.68f) }, Zf);
			I.Rect(-0.3f, -0.29f, -0.01f, 0.5f, Zl);
			I.Rect(0.01f, -0.29f, 0.3f, 0.5f, Zr);
			I.Rect(-0.28f, 0.53f, 0.28f, 0.87f, Zb);
			FEyeRidePart& Rack = I.Rect(-0.16f, 0.6f, 0.16f, 0.82f, Hp(2));
			Rack.bWeapon = true; Rack.bGone = !GunPart(2); Rack.Fire = Sec;
			FEyeRidePart& Gun = I.Rect(-0.045f, -0.98f, 0.045f, -0.5f, Hp(1), TurretYaw, FVector2D(0.f, -0.55f));
			Gun.bWeapon = true; Gun.bGone = !GunPart(1); Gun.Fire = Main;
			if (bGrounded) { I.Status = TEXT("INCAGLIATA"); }
			I.Gun(TEXT("MITRAGLIERA"), TEXT("CLIC"), 1.f, Main, !GunPart(1));
			I.Gun(TEXT("BOMBE DI PROFONDITA'"), TEXT("DESTRO"), 1.f - RocketT / 1.5f, Sec, !GunPart(2));
		}
		else
		{
			I.Rect(-0.2f, 0.98f, 0.2f, 1.06f, Hp(1)).bGone = !GunPart(1);
			for (const float Sg : { -1.f, 1.f })
			{
				const int32 Tb = Sg < 0.f ? 2 : 3, Fin = Sg < 0.f ? 4 : 5;
				I.Poly({ FVector2D(Sg * 0.18f, 0.6f), FVector2D(Sg * 0.5f, 0.74f), FVector2D(Sg * 0.5f, 0.88f), FVector2D(Sg * 0.14f, 0.86f) }, Hp(Fin)).bGone = !GunPart(Fin);
				FEyeRidePart& B = I.Rect(Sg * 0.34f - 0.06f, -0.42f, Sg * 0.34f + 0.06f, 0.2f, Hp(Tb));
				B.bWeapon = true; B.bGone = !GunPart(Tb); B.Fire = RocketSide == (Sg > 0.f) ? FMath::Max(Main, Sec) : 0.f;
			}
			I.Poly({ FVector2D(-0.1f, -1.f), FVector2D(0.1f, -1.f), FVector2D(0.24f, -0.78f), FVector2D(0.25f, -0.35f), FVector2D(-0.25f, -0.35f), FVector2D(-0.24f, -0.78f) }, Zf);
			I.Rect(-0.25f, -0.32f, 0.25f, 0.4f, FMath::Max(Zl, Zr));
			I.Poly({ FVector2D(-0.25f, 0.43f), FVector2D(0.25f, 0.43f), FVector2D(0.08f, 0.95f), FVector2D(-0.08f, 0.95f) }, Zb);
			I.Disc(0.f, 0.02f, 0.13f, Zt);
			I.Alt = GetDepth() / 100.f;
			I.Status = GetDepth() > 60.f ? TEXT("PROFONDITA'") : TEXT("IN SUPERFICIE");
			I.Gun(TEXT("SILURI"), TEXT("CLIC"), 1.f - Reload / 1.1f, Main, !GunPart(2) && !GunPart(3));
			I.Gun(TEXT("SILURO CHE INSEGUE"), TEXT("DESTRO"), 1.f - RocketT / 5.f, Sec, !GunPart(2) && !GunPart(3));
		}
		break;
	}
	default: break;
	}
	if (Kind == EEyeVehicleKind::Mech || IsGunship() || IsNaval() || bArmy) { I.Color = EyeConquest::SideColor(Kind == EEyeVehicleKind::Mech || IsGunship() || IsNaval() ? (int32)MechFaction : FMath::Clamp((int32)ArmyTeam - (int32)EyeTeam::FactionFirst, 0, 2)); }
}

void AEyeGiant::FillRide(FEyeRideInfo& I) const
{
	auto Hurt = [this](int32 p) { return Parts.IsValidIndex(p) && Parts[p].Mesh && Parts[p].Start > 0 ? FMath::Clamp((1.f - (float)Parts[p].Mesh->NumCells() / Parts[p].Start) / 0.5f, 0.f, 1.f) : 0.f; };
	auto Gone = [this](int32 p) { return !Parts.IsValidIndex(p) || Parts[p].bGone; };
	auto Set = [&](FEyeRidePart& A, int32 p, bool bArm) { A.bGone = Gone(p); A.Hurt = Hurt(p); A.bWeapon = bArm; if (bArm) { A.Fire = FMath::Clamp((BeamCool - 0.55f) / 0.45f, 0.f, 1.f); } };
	I.Name = GetGiantName();
	I.Hull = GetHealth();
	I.Color = EyeConquest::SideColor(Faction);
	I.Kmh = GaitWeight * (Faction == 2 ? 800.f : 650.f) * 0.036f;
	if (Faction == 2)
	{
		for (int32 i = 0; i < 8; ++i)
		{
			// dall'alto: quattro zampe per lato (prima le destre), a ventaglio
			const float Sg = i < 4 ? 1.f : -1.f;
			const float A0 = FMath::DegreesToRadians(-52.f + (i % 4) * 35.f);
			const FVector2D In0(Sg * FMath::Cos(A0) * 0.26f, FMath::Sin(A0) * 0.26f - 0.02f), Mid(Sg * FMath::Cos(A0) * 0.62f, FMath::Sin(A0) * 0.7f - 0.02f), Out0(Sg * FMath::Cos(A0) * 0.95f, FMath::Sin(A0) * 1.05f + 0.04f);
			auto Bar = [&I](const FVector2D& A, const FVector2D& B, float W0, float W1) -> FEyeRidePart& { const FVector2D N = FVector2D(-(B - A).Y, (B - A).X).GetSafeNormal(); return I.Poly({ A - N * W0, B - N * W1, B + N * W1, A + N * W0 }, 0.f); };
			Set(Bar(In0, Mid, 0.055f, 0.05f), SLeg + i * 2, false);
			Set(Bar(Mid, Out0, 0.045f, 0.02f), SLeg + i * 2 + 1, false);
		}
		Set(I.Disc(0.f, 0.42f, 0.3f, 0.f), Chest, false);
		Set(I.Disc(0.f, -0.02f, 0.25f, 0.f), Body, false);
		Set(I.Disc(0.f, -0.38f, 0.16f, 0.f), Head, true);
	}
	else
	{
		// di spalle; s 0 = destra
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sg = s == 0 ? 1.f : -1.f;
			const int32 L = BLeg + s * BSide, A = BArm + s * BSide;
			Set(I.Rect(Sg * 0.18f - 0.1f, 0.2f, Sg * 0.18f + 0.1f, 0.54f, 0.f), L, false);
			Set(I.Rect(Sg * 0.2f - 0.09f, 0.57f, Sg * 0.2f + 0.09f, 0.88f, 0.f), L + 1, false);
			Set(I.Rect(Sg * 0.22f - 0.13f, 0.91f, Sg * 0.22f + 0.13f, 1.f, 0.f), L + 2, false);
			Set(I.Rect(Sg * 0.5f - 0.09f, -0.6f, Sg * 0.5f + 0.09f, -0.16f, 0.f), A, false);
			Set(I.Rect(Sg * 0.55f - 0.09f, -0.13f, Sg * 0.55f + 0.09f, 0.38f, 0.f), A + 1, true);
		}
		Set(I.Rect(-0.27f, -0.02f, 0.27f, 0.17f, 0.f), Body, false);
		Set(I.Poly({ FVector2D(-0.38f, -0.62f), FVector2D(0.38f, -0.62f), FVector2D(0.27f, -0.05f), FVector2D(-0.27f, -0.05f) }, 0.f), Chest, false);
		Set(I.Disc(0.f, -0.78f, 0.14f, 0.f), Head, true);
	}
	I.Gun(TEXT("TUTTE LE ARMI"), TEXT("CLIC"), 1.f - BeamCool, FMath::Clamp((BeamCool - 0.55f) / 0.45f, 0.f, 1.f));
}

void AEyeWingShip::FillRide(FEyeRideInfo& I) const
{
	const float H = 1.f - GetHull() / 100.f;
	const float Fire = GunReady > 0.f ? FMath::Clamp((GunReady - 0.05f) / 0.25f, 0.f, 1.f) : 0.f;
	const float Br = FMath::Clamp((BroadsideReady - 0.8f) / 0.4f, 0.f, 1.f);
	I.Name = TEXT("NAVETTA");
	I.Hull = GetHull() / 100.f;
	I.Shield = GetShield() / 100.f;
	I.Kmh = Vel.Size() * 0.036f;
	I.bAlarm = GetHull() < 25.f;
	if (bHyper) { I.Status = TEXT("IPERVELOCITA'"); }
	else if (bLanding || IsDeckBusy()) { I.Status = TEXT("ATTERRAGGIO"); }
	else if (bAutopilot) { I.Status = TEXT("AUTOPILOTA"); }
	for (const float Sg : { -1.f, 1.f })
	{
		I.Poly({ FVector2D(Sg * 0.24f, -0.2f), FVector2D(Sg * 0.72f, 0.3f), FVector2D(Sg * 0.72f, 0.52f), FVector2D(Sg * 0.24f, 0.45f) }, H);
		FEyeRidePart& G = I.Rect(Sg * 0.16f - 0.045f, -0.98f, Sg * 0.16f + 0.045f, -0.55f, H);
		G.bWeapon = true; G.Fire = GunSide == (Sg < 0.f ? 1 : 0) ? Fire : 0.f;
		FEyeRidePart& B = I.Rect(Sg * 0.78f - 0.05f, 0.22f, Sg * 0.78f + 0.05f, 0.56f, H);
		B.bWeapon = true; B.Fire = LastSide == (Sg < 0.f ? -1 : 1) ? Br : 0.f;
		I.Rect(Sg * 0.13f - 0.1f, 0.68f, Sg * 0.13f + 0.1f, 0.86f, H);
	}
	I.Poly({ FVector2D(-0.09f, -0.72f), FVector2D(0.09f, -0.72f), FVector2D(0.21f, -0.3f), FVector2D(0.21f, 0.65f), FVector2D(-0.21f, 0.65f), FVector2D(-0.21f, -0.3f) }, H);
	I.Gun(TEXT("CANNONI DI PRUA"), TEXT("CLIC"), 1.f - GunReady / 0.3f, Fire);
	I.Gun(TEXT("BORDATE"), TEXT("Q / E"), 1.f - BroadsideReady / 1.2f, Br);
}

void AEyeTerraBase::FillRide(FEyeRideInfo& I) const
{
	const float H = 1.f - ShipHull / 100.f;
	TArray<FIntVector> Cannons, Lasers;
	GetLiveMounts(Cannons, Lasers);
	const bool bMounts = Cannons.Num() + Lasers.Num() > 0;
	const float Len = !bMounts ? 0.32f : (Lasers.Num() > 0 ? 0.14f : 0.45f);
	const float Fire = Glow(GetWorld()->GetTimeSeconds(), HelmShotAt, 0.3f);
	I.Name = TEXT("NAVE-CASA");
	I.Hull = ShipHull / 100.f;
	I.Shield = ShipShield / 100.f;
	I.Energy = Energy / 100.f;
	I.Kmh = GetShipSpeed() * 0.036f;
	I.Alt = GetShipAltitude() / 100.f;
	I.bAlarm = IsWrecking() || ShipHull < 25.f;
	I.Status = IsWrecking() ? TEXT("PRECIPITA!") : IsLanding() ? TEXT("ATTERRAGGIO") : IsAutopilot() ? TEXT("AUTOPILOTA") : IsHyper() ? TEXT("IPERVELOCITA'")
		: (!IsWarping() && Energy < 60.f && GetSailLight() <= 0.3f) ? TEXT("VELE IN OMBRA") : TEXT("");
	const AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this);
	const float RL = Sp ? Sp->GetBroadside01(-1) : 1.f, RR = Sp ? Sp->GetBroadside01(1) : 1.f;
	float Br = 0.f;
	for (const float Sg : { -1.f, 1.f })
	{
		const float Rd = Sg < 0.f ? RL : RR;
		const float Bf = Rd < 0.2f ? 1.f - Rd / 0.2f : 0.f;
		Br = FMath::Max(Br, Bf);
		for (int32 k = 0; k < 4; ++k) { FEyeRidePart& B = I.Rect(Sg * 0.46f - 0.09f, -0.24f + k * 0.21f, Sg * 0.46f + 0.09f, -0.13f + k * 0.21f, H); B.bWeapon = true; B.Fire = Bf; }
		FEyeRidePart& G = I.Rect(Sg * 0.12f - 0.045f, -1.04f, Sg * 0.12f + 0.045f, -0.72f, H);
		G.bWeapon = true; G.Fire = Fire;
		I.Rect(Sg * 0.18f - 0.12f, 0.8f, Sg * 0.18f + 0.12f, 0.98f, 1.f - GetEngineHealth());   // i motori
	}
	I.Poly({ FVector2D(-0.05f, -0.92f), FVector2D(0.05f, -0.92f), FVector2D(0.33f, -0.42f), FVector2D(0.35f, 0.3f), FVector2D(0.27f, 0.77f), FVector2D(-0.27f, 0.77f), FVector2D(-0.35f, 0.3f), FVector2D(-0.33f, -0.42f) }, H);
	I.Gun(!bMounts ? TEXT("CANNONI DI PRUA") : (Cannons.Num() == 0 ? TEXT("LASER") : (Lasers.Num() == 0 ? TEXT("CANNONI MONTATI") : TEXT("CANNONI E LASER"))), TEXT("CLIC"), 1.f - FMath::Max(0.f, HelmGunReady) / Len, Fire);
	I.Gun(TEXT("BORDATA SINISTRA"), TEXT("Q"), RL, RL < 0.2f ? 1.f - RL / 0.2f : 0.f);
	I.Gun(TEXT("BORDATA DESTRA"), TEXT("E"), RR, RR < 0.2f ? 1.f - RR / 0.2f : 0.f);
}

// ----------------------------------------------------------------------
// Il disegno
// ----------------------------------------------------------------------
bool AEyeTerraHUD::DrawRide(AEyeSurvivor* P)
{
	if (!P || P->IsDead()) { RideOf = nullptr; return false; }
	FEyeRideInfo I;
	TArray<TPair<FString, FString>> Keys;
	const AActor* What = nullptr;
	bool bGuns = true;
	const AEyeVehicle* Veh = P->GetDriving();
	const bool bPass = !Veh && P->GetPassengerOf();
	if (bPass) { Veh = P->GetPassengerOf(); }
	const AEyeWingShip* Wing = AEyeWingShip::PilotedBy(P);
	const AEyeTerraBase* Home = AEyeTerraBase::Get(this);
	const AEyeGiant* Giant = AEyeGiant::PilotedBy(this, P);
	const TPair<FString, FString> View(TEXT("V"), TEXT("CAMBIA VISTA"));
	if (Veh)
	{
		What = Veh;
		Veh->FillRide(I);
		if (bPass)
		{
			bGuns = P->IsTankGunner();
			if (bGuns) { Keys.Add({ TEXT("CLIC"), Veh->IsSub() ? TEXT("SILURI") : TEXT("CANNONE") }); } else { Keys.Add({ TEXT("CLIC"), TEXT("TI SPORGI E SPARI") }); }
			Keys.Add({ TEXT("F"), TEXT("SCENDI") });
		}
		else if (Veh->IsBoat()) { Keys = { { TEXT("W/S A/D"), TEXT("NAVIGA") }, { TEXT("SHIFT"), TEXT("SPINGE") }, { TEXT("SPAZIO"), TEXT("FRENA") }, { TEXT("F"), TEXT("SCENDI") } }; }
		else if (Veh->IsSub()) { Keys = { { TEXT("SPAZIO/CTRL"), TEXT("SU E GIU'") }, { TEXT("W/S A/D"), TEXT("NAVIGA") }, { TEXT("SHIFT"), TEXT("SPINGE") }, { TEXT("F"), TEXT("SCENDI") } }; }
		else if (Veh->IsGunship()) { Keys = { { TEXT("SPAZIO/CTRL"), TEXT("SU E GIU'") }, { TEXT("W/S A/D"), TEXT("VOLA E GIRA") }, { TEXT("SHIFT"), TEXT("SPINGE") }, { TEXT("F"), TEXT("SCENDI (A TERRA)") } }; }
		else if (Veh->IsMech()) { Keys = { { TEXT("W/S"), TEXT("CAMMINA") }, { TEXT("A/D"), TEXT("GIRA") }, { TEXT("SPAZIO"), TEXT("SALTO A REAZIONE") }, { TEXT("F"), TEXT("SCENDI") } }; }
		else if (Veh->GetKind() == EEyeVehicleKind::Tank) { Keys = { { TEXT("W/S"), TEXT("AVANTI/INDIETRO") }, { TEXT("A/D"), TEXT("GIRA") }, { TEXT("F"), TEXT("SCENDI") } }; }
		else { Keys = { { TEXT("W/S"), TEXT("GAS/FRENO") }, { TEXT("A/D"), TEXT("STERZA") }, { TEXT("SPAZIO"), TEXT("FRENO A MANO") }, { TEXT("SHIFT"), TEXT("SPINGE") }, { TEXT("F"), TEXT("SCENDI") } }; }
		Keys.Insert(View, 0);
	}
	else if (Giant)
	{
		What = Giant;
		Giant->FillRide(I);
		Keys = { View, { TEXT("W/S"), TEXT("CAMMINA") }, { TEXT("A/D"), TEXT("GIRA") }, { TEXT("F"), TEXT("SCENDI") } };
	}
	else if (Wing) { What = Wing; Wing->FillRide(I); }   // i tasti li dice gia' la riga della navetta
	else if (Home && Home->IsFlying() && Home->GetPilot() == P)
	{
		What = Home;
		Home->FillRide(I);
		Keys = { View, { TEXT("MOUSE"), TEXT("PRUA") }, { TEXT("W/S"), TEXT("VELOCITA'") }, { TEXT("SHIFT"), TEXT("SPINTA") }, { TEXT("J"), TEXT("SALTO") }, { TEXT("P"), TEXT("AUTOPILOTA") }, { TEXT("L"), TEXT("ATTERRA") }, { TEXT("F"), TEXT("ALZATI") } };
	}
	if (!What) { RideOf = nullptr; return false; }

	const float Now = GetWorld()->GetTimeSeconds();
	if (RideOf != What) { RideOf = What; RideSince = Now; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const float Blink = 0.5f + 0.5f * FMath::Sin(Now * 9.f);

	auto Tri = [this](const TArray<FVector2D>& V, const FLinearColor& C)
	{
		for (int32 i = 2; i < V.Num(); ++i)
		{
			FCanvasTriangleItem T(V[0], V[i - 1], V[i], GWhiteTexture);
			T.SetColor(C);
			T.BlendMode = SE_BLEND_Translucent;
			Canvas->DrawItem(T);
		}
	};
	auto Edge = [this](const FVector2D& A, const FVector2D& B, const FLinearColor& C, float Th)
	{
		FCanvasLineItem L(A, B);
		L.SetColor(C);
		L.LineThickness = Th;
		L.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(L);
	};

	// --- LA SAGOMA, in basso a sinistra, sopra la vita ---
	const float X0 = 26.f * U, W = 250.f * U, Y1 = SH - 164.f * U, H = 262.f * U, Y0 = Y1 - H;
	const float R = 88.f * U, CX = X0 + 100.f * U, CY = Y0 + 128.f * U;
	EyeArt::Panel(Canvas, P->GetFaction(), X0, Y0, W, H, U, 0.55f);   // la cornice della tua fazione
	if (I.bAlarm) { DrawRect(FLinearColor(1.f, 0.15f, 0.1f, Blink), X0, Y0, 3.f * U, H); }
	{
		const float NS = 0.52f * U * FMath::Min(1.f, (W - 24.f * U) / FMath::Max(1.f, TextWidth(I.Name, 0.52f * U)));
		Text(I.Name, X0 + 14.f * U, Y0 + 5.f * U, RideBone, NS);
	}
	for (const FEyeRidePart& A : I.Parts)
	{
		TArray<FVector2D> V;
		for (const FVector2D& Q : A.P) { V.Add(FVector2D(CX + Q.X * R, CY + Q.Y * R)); }
		if (A.bGone)
		{
			// saltata: resta il contorno rosso
			for (int32 i = 0; i < V.Num(); ++i) { Edge(V[i], V[(i + 1) % V.Num()], FLinearColor(1.f, 0.13f, 0.08f, 0.35f + 0.35f * Blink), 1.5f * U); }
			continue;
		}
		FLinearColor C = A.bPlain ? RideDim : HurtColor(RideSafe, A.Hurt);
		FLinearColor Fill = C * (A.bPlain ? 0.35f : (A.bWeapon ? 0.8f : 0.45f));
		Fill.A = 0.92f;
		if (A.Hurt > 0.85f && !A.bPlain) { Fill *= 0.6f + 0.4f * Blink; Fill.A = 0.92f; }
		if (A.Fire > 0.f)
		{
			// l'arma che spara si accende, con un alone
			const FLinearColor Lit(1.f, 0.93f, 0.7f);
			Fill = FMath::Lerp(Fill, Lit, A.Fire);
			C = FMath::Lerp(C, RideHot, A.Fire);
			FVector2D M = FVector2D::ZeroVector;
			for (const FVector2D& Q : V) { M += Q; }
			M /= FMath::Max(1, V.Num());
			TArray<FVector2D> Big;
			for (const FVector2D& Q : V) { Big.Add(M + (Q - M) + (Q - M).GetSafeNormal() * 9.f * U * A.Fire); }
			Tri(Big, FLinearColor(1.f, 0.6f, 0.15f, 0.4f * A.Fire));
		}
		Tri(V, Fill);
		C.A = 0.95f;
		for (int32 i = 0; i < V.Num(); ++i) { Edge(V[i], V[(i + 1) % V.Num()], C, 1.2f * U); }
	}
	if (I.Shield >= 0.f)
	{
		// lo scudo: un anello attorno alla nave, che si consuma
		const int32 N = 48;
		for (int32 i = 0; i < N; ++i)
		{
			const float A0 = -HALF_PI + 2.f * PI * i / N, A1 = -HALF_PI + 2.f * PI * (i + 0.8f) / N;
			const bool bOn = (i + 0.5f) / N < I.Shield;
			const FVector2D C0(CX, CY + 2.f * U);
			Edge(C0 + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R * 1.07f, C0 + FVector2D(FMath::Cos(A1), FMath::Sin(A1)) * R * 1.07f, bOn ? FLinearColor(0.35f, 0.75f, 1.f, 0.95f) : FLinearColor(0.35f, 0.75f, 1.f, 0.15f), 2.5f * U);
		}
	}
	{
		// a destra della sagoma: scafo in %, quota; sotto la velocita' e lo stato
		const float TX = X0 + W - 12.f * U;
		auto Right = [&](const FString& S, float Y, const FLinearColor& C, float Sc) { Text(S, TX - TextWidth(S, Sc), Y, C, Sc); };
		Right(FString::Printf(TEXT("%d%%"), FMath::CeilToInt(I.Hull * 100.f)), Y0 + 34.f * U, HurtColor(RideBone, 1.f - I.Hull), 0.62f * U);
		Right(I.Shield >= 0.f ? TEXT("SCAFO") : TEXT("CORAZZA"), Y0 + 58.f * U, RideDim, 0.42f * U);
		const FString Sp = FString::Printf(TEXT("%d"), FMath::RoundToInt(I.Kmh));
		Text(Sp, X0 + 14.f * U, Y1 - 36.f * U, RideBone, 0.9f * U);
		Text(TEXT("km/h"), X0 + 20.f * U + TextWidth(Sp, 0.9f * U), Y1 - 26.f * U, RideDim, 0.5f * U);
		if (I.Alt >= 0.f && I.Alt < 100000.f) { Right(FString::Printf(TEXT("%d m"), FMath::RoundToInt(I.Alt)), Y1 - 28.f * U, RideDim, 0.45f * U); }
		if (!I.Status.IsEmpty()) { Right(I.Status, Y1 - 52.f * U, I.bAlarm ? FLinearColor(1.f, 0.25f, 0.15f) : RideHot, 0.46f * U); }
		if (I.Energy >= 0.f)
		{
			// l'energia stellare: una colonnina, col segno del salto (30)
			const float EH = 120.f * U, EX = TX - 8.f * U, EY = Y0 + 86.f * U;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), EX, EY, 8.f * U, EH);
			DrawRect(I.Energy >= 0.3f ? FLinearColor(1.f, 0.8f, 0.35f) : FLinearColor(0.9f, 0.15f, 0.1f), EX, EY + EH * (1.f - I.Energy), 8.f * U, EH * I.Energy);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.7f), EX - 3.f * U, EY + EH * 0.7f, 14.f * U, 1.5f * U);
		}
	}

	// --- LE ARMI, in basso a destra ---
	if (bGuns)
	{
		const float RW = 300.f * U, RH = 42.f * U, RX = SW - 40.f * U - RW;
		float Y = SH - 44.f * U - RH * I.Guns.Num();
		for (const FEyeRideGun& G : I.Guns)
		{
			const FLinearColor C = G.bGone ? FLinearColor(1.f, 0.2f, 0.12f) : (G.Fire > 0.f ? FMath::Lerp(RideSafe, RideHot, G.Fire) : RideSafe);
			DrawRect(FMath::Lerp(FLinearColor(0.006f, 0.014f, 0.023f, 0.5f), FLinearColor(0.5f, 0.27f, 0.04f, 0.8f), G.Fire), RX, Y, RW, RH - 6.f * U);
			DrawRect(C, RX, Y, 3.f * U, RH - 6.f * U);
			const float KW = KeyCap(G.Key, RX + 12.f * U, Y + 6.f * U, 0.42f * U);
			Text(G.Name, RX + 22.f * U + KW, Y + 5.f * U, G.bGone ? RideDim * 0.7f : (G.Fire > 0.3f ? FLinearColor::White : RideBone), 0.52f * U);
			if (G.bGone) { Text(TEXT("SALTATA"), RX + RW - 10.f * U - TextWidth(TEXT("SALTATA"), 0.4f * U), Y + 8.f * U, C, 0.4f * U); }
			else
			{
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), RX + 3.f * U, Y + RH - 10.f * U, RW - 3.f * U, 4.f * U);
				DrawRect(G.Ready >= 1.f ? C : RideDim, RX + 3.f * U, Y + RH - 10.f * U, (RW - 3.f * U) * G.Ready, 4.f * U);
			}
			Y += RH;
		}
	}

	// --- i comandi: solo appena sali, o tenendo ALT GR ---
	const bool bAlt = PlayerOwner && PlayerOwner->IsInputKeyDown(EKeys::RightAlt);
	if (Keys.Num() > 0 && (bAlt || Now - RideSince < 8.f)) { KeyHints(Keys, SW * 0.5f, SH - 50.f * U, 0.48f * U); }
	return true;
}
