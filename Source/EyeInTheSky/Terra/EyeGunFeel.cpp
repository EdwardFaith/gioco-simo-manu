#include "Terra/EyeGunFeel.h"
#include "Terra/EyeMotion.h"
#include "Net/EyeNet.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShotFx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"

#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace EyeGunFeel
{
	namespace
	{
		enum EFam : uint8 { Pistol = 0, Magnum, Pump, Twin, Auto, Light, Belt, Single, Sniper, Pulse, Beam, Plasma, Storm, Dragon, Acid, Thorn, Hive, Spore, Ion, Halo, Tube, Bow, Abyss, Silent, FamNum };
		const FFeel Table[FamNum] = {
			//                          su    lato  strada    indietro giro molla torna scossa mirino
			{ TEXT("PISTOLA"),          1.0f, 0.15f, PUp,      4.f, 1.0f, 20.f,  9.f, 0.8f, SDot },
			{ TEXT("MAGNUM"),           1.8f, 0.10f, PUp,      8.f, 1.6f, 10.f,  5.f, 1.4f, SDot },
			{ TEXT("POMPA"),            1.3f, 0.35f, PLeft,    9.f, 1.0f, 12.f,  6.f, 1.4f, SWide },
			{ TEXT("DOPPIETTA"),        1.7f, 0.50f, PSnake,  11.f, 1.8f,  9.f,  5.f, 1.7f, SDouble },
			{ TEXT("FUCILE"),           1.0f, 0.40f, PRight,   4.f, 0.8f, 18.f,  7.f, 1.0f, SCross },
			{ TEXT("MITRAGLIETTA"),     0.7f, 0.70f, PSnake,   3.f, 1.4f, 26.f,  9.f, 0.8f, SCross },
			{ TEXT("MITRAGLIATRICE"),   0.8f, 0.80f, PTremble, 6.f, 0.5f, 14.f,  5.f, 1.5f, SCorner },
			{ TEXT("COLPO SINGOLO"),    1.4f, 0.12f, PUp,      6.f, 0.6f, 15.f, 10.f, 1.0f, SPrecise },
			{ TEXT("CECCHINO"),         1.8f, 0.25f, PRight,  12.f, 1.0f,  8.f,  4.f, 1.6f, SPrecise },
			{ TEXT("LASER A COLPI"),    0.5f, 0.10f, PUp,      2.f, 0.2f, 30.f, 12.f, 0.5f, SChevron },
			{ TEXT("FASCIO"),           0.15f, 0.5f, PTremble, 1.f, 0.1f, 30.f,  8.f, 0.25f, SRing },
			{ TEXT("PLASMA"),           0.8f, 0.25f, PLeft,    7.f, 0.4f, 11.f,  6.f, 0.9f, SRing },
			{ TEXT("FULMINE"),          0.6f, 1.30f, PTremble, 3.f, 2.2f, 24.f,  8.f, 1.2f, SCorner },
			{ TEXT("DRAGO"),            1.4f, 0.70f, PRight,  10.f, 1.6f,  8.f,  4.f, 1.5f, SWide },
			{ TEXT("ACIDO"),            0.6f, 0.45f, PSnake,   3.f, 1.6f, 16.f,  6.f, 0.5f, SClaw },
			{ TEXT("SPINE"),            0.6f, 0.60f, PLeft,    3.f, 1.0f, 22.f,  7.f, 0.7f, SClaw },
			{ TEXT("SCIAME"),           0.9f, 0.90f, PTremble, 6.f, 2.0f, 10.f,  5.f, 0.9f, SClaw },
			{ TEXT("SPORE"),            0.3f, 0.30f, PSnake,   2.f, 1.2f,  9.f,  5.f, 0.3f, SClaw },
			{ TEXT("IONI"),             1.5f, 0.10f, PUp,     13.f, 0.4f,  7.f,  4.f, 1.7f, SRing },
			{ TEXT("LUCE SACRA"),       0.7f, 0.10f, PNone,    5.f, 0.3f,  8.f,  5.f, 0.7f, SHalo },
			{ TEXT("LANCIAGRANATE"),    1.6f, 0.20f, PUp,     14.f, 0.8f,  7.f,  4.f, 1.6f, SCorner },
			{ TEXT("BALESTRA"),         0.4f, 0.05f, PUp,      5.f, 0.3f, 22.f, 10.f, 0.3f, SPrecise },
			{ TEXT("ANTIMATERIA"),      2.2f, 0.40f, PLeft,   15.f, 1.4f,  6.f,  3.f, 1.9f, SPrecise },
			{ TEXT("SILENZIATA"),       0.5f, 0.10f, PUp,      2.f, 0.6f, 26.f, 12.f, 0.3f, SDot },
		};

		uint8 FamFor(int32 Arsenal, int32 Slot)
		{
			using namespace EyeArsenal;
			if (Arsenal < 0 || Arsenal >= EyeArsenal::Num())
			{
				// rivoltella, pompa, mitra, piccone, precisione, fucile a raggi, lanciarazzi, doppietta
				static const uint8 Base[NumSlots] = { Magnum, Pump, Auto, Auto, Sniper, Pulse, Tube, Twin };
				return Base[FMath::Clamp(Slot, 0, (int32)NumSlots - 1)];
			}
			const FWeapon& W = EyeArsenal::Get(Arsenal);
			const FString Name(W.Name);
			if (Name.Contains(TEXT("PESANTE")) || Name.Contains(TEXT("GATLING"))) { return Belt; }
			if (Name.Contains(TEXT("MAGNUM"))) { return Magnum; }
			const uint8 Kind = EyeShotFx::KindFor(Arsenal, Slot);
			switch (Kind)
			{
			case EyeShotFx::Silenced: return Silent;
			case EyeShotFx::Pulse: return Pulse;
			case EyeShotFx::Laser: return Beam;
			case EyeShotFx::Rail: return Sniper;
			case EyeShotFx::Plasma: return W.Faction == 1 ? Halo : Plasma;
			case EyeShotFx::Lightning: return Storm;
			case EyeShotFx::Fire: return Dragon;
			case EyeShotFx::Acid: return Acid;
			case EyeShotFx::Thorn: return Thorn;
			case EyeShotFx::Swarm: return Hive;
			case EyeShotFx::Spore: return Spore;
			case EyeShotFx::Ion: return Ion;
			case EyeShotFx::Halo: return Halo;
			case EyeShotFx::Rocket: case EyeShotFx::Grenade: case EyeShotFx::Egg: return Tube;
			case EyeShotFx::Bolt: return Bow;
			case EyeShotFx::Antimatter: return Abyss;
			default: break;
			}
			switch (W.Slot)
			{
			case SPistol: return W.bAuto ? Light : Pistol;
			case SShotgun: return Pump;
			case EyeArsenal::SDouble: return Twin;   // (anche un mirino si chiama SDouble: serve il nome intero)
			case SSniper: return Sniper;
			case SExplosive: return Tube;
			default: break;
			}
			return !W.bAuto ? Single : (W.Damage <= 20.f || W.Rate >= 14.f ? Light : Auto);
		}
	}

	const FFeel& Get(int32 Arsenal, int32 Slot) { return Table[FamFor(Arsenal, Slot)]; }

	uint8 ReloadFor(int32 Arsenal, int32 Slot)
	{
		if (Arsenal >= 0 && Arsenal < EyeArsenal::Num())
		{
			const int32 F = EyeArsenal::Get(Arsenal).Faction;
			if (F == 1) { return RFloat; }   // i Fedeli: l'arma si alza da sola e gira
			if (F == 2) { return RGland; }   // i Fnord: l'arma e' viva e inghiotte
		}
		switch (FamFor(Arsenal, Slot))
		{
		case Twin: case Dragon: return RBreak;
		case Belt: return RBelt;
		case Pulse: case Beam: case Plasma: case Storm: case Ion: return RCell;
		case Tube: return RTube;
		case Bow: return RString;
		default: return Slot == EyeArsenal::SEnergy ? RCell : Slot == EyeArsenal::SDouble ? RBreak : RMag;
		}
	}

	FVector2D Path(uint8 Which, int32 Shot)
	{
		const float N = float(FMath::Max(0, Shot));
		switch (Which)
		{
		case PRight: return FVector2D(FMath::Min(N / 6.f, 1.f) * (N < 12.f ? 1.f : FMath::Cos((N - 12.f) * 0.35f)), N < 8.f ? 1.f : 0.75f);
		case PLeft: return FVector2D(-FMath::Min((N + 1.f) / 5.f, 1.f) * (N < 12.f ? 1.f : FMath::Cos((N - 12.f) * 0.35f)), N < 8.f ? 1.f : 0.75f);
		case PSnake: return FVector2D(FMath::Sin(N * 0.9f + 0.6f), 0.9f);
		case PTremble: return FVector2D(FMath::Sin(N * 2.4f) * 0.7f + FMath::Sin(N * 5.1f) * 0.5f, 0.75f + 0.35f * FMath::Sin(N * 1.7f));
		case PNone: return FVector2D(0.f, 0.8f);
		default: return FVector2D(FMath::Sin(N * 1.3f) * 0.6f, 1.f);
		}
	}

	void ReloadPose(uint8 Style, float P, FVector& Off, FRotator& Rot)
	{
		using EyeMotion::Pulse;
		const float In = FMath::SmoothStep(0.f, 0.16f, P) * (1.f - FMath::SmoothStep(0.84f, 1.f, P));
		switch (Style)
		{
		case RBreak:   // si apre in due, dentro le cartucce, lo scatto secco del polso
			Rot.Pitch += 34.f * FMath::SmoothStep(0.f, 0.14f, P) * (1.f - FMath::SmoothStep(0.76f, 0.86f, P)) - 11.f * Pulse(P, 0.78f, 0.87f, 1.f);
			Rot.Roll -= 14.f * In;
			Off.Z -= 6.f * In - 2.5f * Pulse(P, 0.32f, 0.38f, 0.46f) - 2.5f * Pulse(P, 0.52f, 0.58f, 0.66f);
			break;
		case RBelt:   // il coperchio su, il nastro dentro, una botta per chiudere
			Rot.Roll -= 38.f * In;
			Rot.Pitch -= 8.f * In - 9.f * Pulse(P, 0.8f, 0.85f, 0.95f);
			Off.Z -= 10.f * In - 3.f * Pulse(P, 0.8f, 0.84f, 0.93f);
			Off.Y += FMath::Sin(P * 60.f) * 0.5f * Pulse(P, 0.25f, 0.5f, 0.75f);
			break;
		case RCell:   // di piatto: fuori la cella, dentro l'altra, e l'arma si riaccende con un tremito
			Rot.Roll += 62.f * In;
			Rot.Yaw -= 12.f * In;
			Off.Z -= 4.f * In;
			Off.X -= 5.f * Pulse(P, 0.5f, 0.56f, 0.68f);
			Rot.Pitch += FMath::Sin(P * 140.f) * 1.3f * Pulse(P, 0.7f, 0.86f, 1.f);
			break;
		case RGland:   // la bestia inghiotte: tre conati
			Off.Z -= 5.f * In;
			Rot.Pitch += 16.f * In;
			for (int32 k = 0; k < 3; ++k)
			{
				const float A = Pulse(P, 0.2f + k * 0.2f, 0.28f + k * 0.2f, 0.4f + k * 0.2f);
				Off.X -= 4.5f * A; Rot.Pitch += 8.f * A; Rot.Roll += (k % 2 ? 7.f : -7.f) * A;
			}
			break;
		case RFloat:   // si alza sulle mani aperte e dondola piano, come in preghiera
			Off.Z -= 3.f * In - 4.f * Pulse(P, 0.2f, 0.55f, 0.85f);
			Off.X += 8.f * In;
			Rot.Pitch += 12.f * In;
			Rot.Roll += 30.f * In * FMath::Sin(P * 11.f);
			break;
		case RTube:   // la bocca in alto, il colpo giu' nel tubo
			Rot.Pitch += 40.f * In;
			Off.Z -= 12.f * In;
			Off.X -= 6.f * In;
			Off.Z -= 5.f * Pulse(P, 0.56f, 0.62f, 0.74f);
			break;
		case RString:   // il piede nella staffa, la corda tirata a due mani
			Rot.Pitch -= 13.f * In;
			Off.X += 14.f * In;
			Off.Z -= 11.f * In - 5.f * Pulse(P, 0.3f, 0.6f, 0.66f);
			break;
		default: break;
		}
	}

	const TCHAR* ReloadSound(uint8 Style)
	{
		static const TCHAR* const N[RNum] = { TEXT("reload_mag"), TEXT("ricarica_doppia"), TEXT("ricarica_nastro"), TEXT("reload_cella"), TEXT("reload_ghiandola"), TEXT("ricarica_luce"), TEXT("ricarica_tubo"), TEXT("ricarica_corda") };
		return N[Style < RNum ? Style : 0];
	}
	const TCHAR* ReadySound(uint8 Style)
	{
		static const TCHAR* const N[RNum] = { TEXT("bolt"), TEXT("pronta_doppia"), TEXT("bolt"), TEXT("pronta_cella"), TEXT("pronta_ghiandola"), TEXT("pronta_luce"), TEXT("bolt"), TEXT("pronta_corda") };
		return N[Style < RNum ? Style : 0];
	}
}

// ----------------------------------------------------------------------
// Il mirino: una forma per famiglia, col colore dell'arma
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawSight(AEyeSurvivor* P, float CX, float CY)
{
	using namespace EyeGunFeel;
	const FEyeGun& G = P->GetGun();
	const FFeel& Feel = EyeGunFeel::Get(G.Arsenal, P->GetGunSlot());
	const float Dim = P->IsReloading() ? 0.35f : 0.9f;
	FLinearColor C = FMath::Lerp(FLinearColor(0.95f, 0.92f, 0.85f), G.Tracer, 0.35f);
	C.A = Dim;
	const FLinearColor Edge(0.f, 0.f, 0.f, 0.7f * Dim);
	const float Gap = (6.f + P->GetSpread() * 7.f) * U, L = 7.f * U;
	auto Line = [&](float X0, float Y0, float X1, float Y1, float W = 2.f)
	{
		DrawLine(CX + X0, CY + Y0, CX + X1, CY + Y1, Edge, W + 2.f);
		DrawLine(CX + X0, CY + Y0, CX + X1, CY + Y1, C, W);
	};
	auto Arc = [&](float R, float From, float To, int32 N)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const float A = FMath::DegreesToRadians(FMath::Lerp(From, To, float(i) / N)), B = FMath::DegreesToRadians(FMath::Lerp(From, To, float(i + 1) / N));
			Line(FMath::Cos(A) * R, FMath::Sin(A) * R, FMath::Cos(B) * R, FMath::Sin(B) * R, 1.5f);
		}
	};
	auto Dot = [&](float S) { DrawRect(Edge, CX - S - 1.f, CY - S - 1.f, S * 2.f + 2.f, S * 2.f + 2.f); DrawRect(C, CX - S, CY - S, S * 2.f, S * 2.f); };
	switch (Feel.Sight)
	{
	case SDot: Dot(1.5f * U); Line(-Gap - L, 0.f, -Gap, 0.f); Line(Gap, 0.f, Gap + L, 0.f); break;
	case SWide: Dot(1.f); Arc(Gap * 1.5f + 8.f * U, -40.f, 40.f, 6); Arc(Gap * 1.5f + 8.f * U, 140.f, 220.f, 6); break;
	case SDouble: { const float R = Gap + 9.f * U; Dot(1.f); for (float s : { -1.f, 1.f }) { Line(s * R, -R * 0.7f, s * R, R * 0.7f); Line(s * R, -R * 0.7f, s * (R - 5.f * U), -R * 0.7f); Line(s * R, R * 0.7f, s * (R - 5.f * U), R * 0.7f); } break; }
	case SCorner: { const float R = Gap + 7.f * U; Dot(1.f); for (float x : { -1.f, 1.f }) { for (float y : { -1.f, 1.f }) { Line(x * R, y * R, x * (R - L), y * R); Line(x * R, y * R, x * R, y * (R - L)); } } break; }
	case SRing: Dot(1.5f); Arc(Gap + 5.f * U, 0.f, 360.f, 18); break;
	case SPrecise: Dot(1.f); Line(0.f, Gap, 0.f, Gap + L * 1.8f, 1.5f); Line(-Gap - L * 1.8f, 0.f, -Gap, 0.f, 1.5f); Line(Gap, 0.f, Gap + L * 1.8f, 0.f, 1.5f); break;
	case SChevron: Line(0.f, 0.f, -L, L); Line(0.f, 0.f, L, L); Line(-Gap - L, -Gap * 0.4f, -Gap, -Gap * 0.4f); Line(Gap, -Gap * 0.4f, Gap + L, -Gap * 0.4f); break;
	case SClaw: Dot(1.f); for (int32 k = 0; k < 3; ++k) { const float A = FMath::DegreesToRadians(90.f + k * 120.f), B = A + 0.5f, R = Gap + 3.f * U; Line(FMath::Cos(A) * R, FMath::Sin(A) * R, FMath::Cos(B) * (R + L), FMath::Sin(B) * (R + L)); } break;
	case SHalo: Dot(1.5f); Arc(Gap + 6.f * U, 200.f, 340.f, 9); Line(0.f, Gap, 0.f, Gap + L); break;
	default: Dot(1.f); Line(0.f, -Gap - L, 0.f, -Gap); Line(0.f, Gap, 0.f, Gap + L); Line(-Gap - L, 0.f, -Gap, 0.f); Line(Gap, 0.f, Gap + L, 0.f); break;
	}
}

// ----------------------------------------------------------------------
// Cosa resta addosso a chi sopravvive (tutti i computer; la vita la tocca solo chi ospita)
// ----------------------------------------------------------------------
void AEyeTerraEnemy::Afflict(uint8 Hit, float Damage, AActor* By)
{
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(By);
	if (!P || bDead || IsWounded() || !IsHostileTo(P)) { return; }
	const bool bBig = IsCelestial() || BodyMass() < 0.4f;   // i giganti bruciano, ma non si fermano
	const double Clock = GetWorld()->GetTimeSeconds();
	auto Burn = [&](float K, float Sec, int32 R) { DotRate = FMath::Min(DotRate + Damage * K, 28.f); DotTime = Sec; DotHit = Hit; PowerReact(R, Sec); };
	switch (Hit)
	{
	case EyeImpact::Fire: Burn(0.09f, 3.5f, R_Burning); break;
	case EyeImpact::Plasma: case EyeImpact::Holy: Burn(0.05f, 2.f, R_Burning); break;
	case EyeImpact::Beam: case EyeImpact::Rail:   // il raggio scalda: se insisti, prende fuoco
		HeatOn = (Clock - HeatAt > 1.2 ? 0.f : HeatOn) + Damage;
		HeatAt = Clock;
		if (HeatOn > 90.f) { Burn(0.06f, 2.f, R_Burning); }
		break;
	case EyeImpact::Swarm: Burn(0.10f, 3.f, R_Swarm); break;   // le larve continuano a mordere
	case EyeImpact::Acid: case EyeImpact::Spore: MeltTime = 4.f; PowerReact(R_Swarm, 1.2f); break;   // la corazza si scioglie: ogni colpo dopo fa di piu'
	case EyeImpact::Thorn: case EyeImpact::Bolt: case EyeImpact::Dart: if (!bBig) { PinTime = 1.6f; } break;   // inchiodato
	case EyeImpact::Void: if (!bBig) { HaltTime = FMath::Max(HaltTime, 1.f); } PowerReact(R_Vortex, 1.f); break;
	case EyeImpact::Ion: if (!bBig) { HaltTime = FMath::Max(HaltTime, 1.5f); } PowerReact(R_Shock, 1.5f); break;
	case EyeImpact::Shock:
	{
		if (!bBig) { HaltTime = FMath::Max(HaltTime, 0.7f); }
		PowerReact(R_Shock, 0.9f);
		if (Clock - ArcAt < 0.25) { break; }   // tre fulmini insieme fanno un salto solo
		ArcAt = Clock;
		AEyeTerraEnemy* Next = nullptr;
		double Best = FMath::Square(750.0);
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			const double D = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
			if (*It != this && !It->bDead && It->IsHostileTo(P) && D < Best) { Best = D; Next = *It; }
		}
		if (!Next) { break; }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FVector A = GetCenter();
			const FVector B = Next->GetCenter();
			for (int32 k = 1; k <= 5; ++k) { const FVector C = k == 5 ? B : FMath::Lerp(GetCenter(), B, k / 5.f) + FMath::VRand() * 38.f; FX->Beam(A, C, FLinearColor(0.55f, 0.8f, 1.f), 4.f, 0.14f); A = C; }
		}
		Next->ArcAt = Clock;   // e non torna indietro
		Next->PowerReact(R_Shock, 0.7f);
		if (HasAuthority())
		{
			FPointDamageEvent Ev;
			Ev.Damage = Damage * 0.5f;
			Ev.ShotDirection = (Next->GetCenter() - GetCenter()).GetSafeNormal();
			Ev.HitInfo.ImpactPoint = Next->GetCenter();
			Ev.HitInfo.Component = Next->DebugTorso();
			EyeImpact::FScope Jump(EyeImpact::Light, 0.4f, Ev.ShotDirection);
			Next->TakeDamage(Damage * 0.5f, Ev, nullptr, By);
			Next->HaltTime = FMath::Max(Next->HaltTime, 0.5f);
		}
		break;
	}
	default: break;
	}
}

void AEyeTerraEnemy::TickAfflict(float Dt)
{
	MeltTime = FMath::Max(0.f, MeltTime - Dt);
	PinTime = FMath::Max(0.f, PinTime - Dt);
	HaltTime = FMath::Max(0.f, HaltTime - Dt);
	if (DotTime <= 0.f) { return; }
	DotTime -= Dt;
	if (bDead || IsWounded() || DotTime <= 0.f) { DotTime = DotRate = 0.f; return; }
	EyeImpact::Smoulder(this, DotHit, GetCenter(), 0.3f, Dt);
	if (!HasAuthority()) { return; }
	Health -= DotRate * Dt;
	if (Health <= 0.f)
	{
		EyeImpact::FScope Hold(DotHit, 0.3f);
		Die(-GetActorForwardVector(), LastHitBy.Get(), 0);
	}
}

// ----------------------------------------------------------------------
// La prova: -nomenu -EyeArmiTest
// ----------------------------------------------------------------------
void AEyeSurvivor::GunFeelTest(float Dt)
{
	static int32 Step = 0, W = -1, Shots = 0, Bad = 0;
	static float T = 0.f, Top = 0.f, Lo = 0.f, Hi = 0.f;
	static uint8 Seen = 0;
	static FVector Home;
	static TMap<FString, FString> Marks;
	static TWeakObjectPtr<AEyeTerraEnemy> E[8];
	T += Dt;
	static bool bGuest = false;
	if (bGuest && HasAuthority()) { return; }   // rimasto solo dopo la prova in due
	if (!HasAuthority())   // chi entra: colpisce col fuoco e con la scossa, e guarda cosa torna da chi ospita
	{
		static float Before = 0.f;
		bGuest = true;
		if (T > 14.f && Step < 6)
		{
			if (Step % 2 == 0)
			{
				AEyeTerraEnemy* Pick = nullptr;
				double Best = FMath::Square(40000.0);
				for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
				{
					const double Far = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
					if (!It->IsDead() && It->GetLife() > 30.f && It->IsHostileTo(this) && !It->IsCelestial() && Far < Best) { Best = Far; Pick = *It; }
				}
				if (!Pick) { return; }
				E[0] = Pick;
				Before = T;
				UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: chi entra, prima -> %s"), *Pick->DebugAfflict());
				FPointDamageEvent Ev;
				Ev.Damage = 12.f;
				Ev.ShotDirection = (Pick->GetCenter() - GetActorLocation()).GetSafeNormal();
				Ev.HitInfo.ImpactPoint = Pick->GetCenter();
				Ev.HitInfo.Component = Pick->DebugTorso();
				EyeImpact::FScope Sc(Step == 2 ? EyeImpact::Shock : EyeImpact::Fire, 0.5f, Ev.ShotDirection);
				Pick->TakeDamage(12.f, Ev, nullptr, this);
				++Step;
			}
			else if (T > Before + 0.6f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: chi entra, dopo -> %s"), E[0].IsValid() ? *E[0]->DebugAfflict() : TEXT("sparito"));
				++Step;
			}
		}
		return;
	}
	auto Verdict = [](bool b, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: %s %s"), b ? TEXT("OK") : TEXT("BLOCCATO"), What); };
	auto Snap = [](const FString& N) { FScreenshotRequest::RequestScreenshot(TEXT("EyeArmi_") + N, true, false); };
	auto Give = [&](int32 i)
	{
		const EyeArsenal::FWeapon& A = EyeArsenal::Get(i);
		if (A.Faction >= 0) { Faction = (uint8)A.Faction; }
		for (int32 c = 0; c < EyeClass::Num; ++c) { if (A.Classes & (1 << c)) { Class = (uint8)c; break; } }
		const bool b = EquipArsenal(i);
		Current = A.Slot;
		RefreshViewModel();
		ReloadTimer = SwitchTimer = PumpTimer = FireCooldown = 0.f;
		RecoilPitch = RecoilYaw = 0.f;
		GunStreak = 0;
		return b;
	};
	switch (Step)
	{
	case 0:
		if (T < 9.f) { break; }
		SetView(Yaw, 25.f);
		Step = 1; T = 0.f; W = -1;
		break;
	case 1:   // ogni arma: otto colpi di fila, dove va la mira
		if (W >= 0 && Shots < 8)
		{
			FEyeGun& G = Guns[Current];
			G.Ammo = G.Mag;
			FireCooldown = -0.01f;
			Fire();
			++Shots;
			Top = FMath::Max(Top, RecoilPitch); Lo = FMath::Min(Lo, RecoilYaw); Hi = FMath::Max(Hi, RecoilYaw);
			break;
		}
		if (W >= 0)
		{
			const EyeGunFeel::FFeel& F = EyeGunFeel::Get(W, Current);
			UE_LOG(LogTemp, Display, TEXT("EyeArmiTest arma %s: %s, su %.1f, lato %.1f..%.1f, ricarica %d, mirino %d"), EyeArsenal::Get(W).Name, F.Name, Top, Lo, Hi, EyeGunFeel::ReloadFor(W, Current), F.Sight);
			if (Top > 30.f || Hi - Lo > 40.f || Top <= 0.f) { ++Bad; }
			Marks.Add(F.Name, FString::Printf(TEXT("%d %d %.2f"), F.Path, F.Sight, F.Back));
		}
		do { ++W; } while (W < EyeArsenal::Num() && EyeArsenal::Get(W).Slot == EyeArsenal::SMelee);
		Shots = 0; Top = Lo = Hi = 0.f;
		if (W < EyeArsenal::Num()) { if (!Give(W)) { ++Bad; } break; }
		{
			TSet<FString> Unique;
			for (const TPair<FString, FString>& M : Marks) { Unique.Add(M.Value); }
			Verdict(Bad == 0, TEXT("tutte le armi sparano e il rinculo e' ragionevole"));
			Verdict(Unique.Num() == Marks.Num(), *FString::Printf(TEXT("%d famiglie, %d diverse"), Marks.Num(), Unique.Num()));
		}
		Step = 2; T = 0.f; W = -1;
		break;
	case 2:   // una foto a meta' di ogni ricarica, e una col mirino
	{
		if (W < 0 || T > 2.f)
		{
			do { ++W; } while (W < EyeArsenal::Num() && (EyeArsenal::Get(W).Slot == EyeArsenal::SMelee || Guns[EyeArsenal::Get(W).Slot].bShellByShell || (Seen & (1 << EyeGunFeel::ReloadFor(W, EyeArsenal::Get(W).Slot)))));
			if (W >= EyeArsenal::Num()) { Verdict(FMath::CountBits((uint64)Seen) >= 7, *FString::Printf(TEXT("ricariche viste: %d"), (int32)FMath::CountBits((uint64)Seen))); Step = 3; T = 0.f; break; }
			Give(W);
			if (Guns[Current].bShellByShell) { T = 3.f; break; }
			Seen |= 1 << EyeGunFeel::ReloadFor(W, Current);
			T = 0.f;
		}
		if (T >= 0.7f && T - Dt < 0.7f) { Snap(FString::Printf(TEXT("mirino_%d"), EyeGunFeel::ReloadFor(W, Current))); }
		if (T >= 0.9f && T - Dt < 0.9f) { Guns[Current].Ammo = 0; Guns[Current].ReloadTime = 1.f; StartReload(); }
		if (T >= 1.35f && T - Dt < 1.35f) { Snap(FString::Printf(TEXT("ricarica_%d"), EyeGunFeel::ReloadFor(W, Current))); }
		break;
	}
	case 3:   // cosa resta addosso
	{
		static const uint8 Hits[7] = { EyeImpact::Fire, EyeImpact::Shock, EyeImpact::Light, EyeImpact::Acid, EyeImpact::Bolt, EyeImpact::Swarm, EyeImpact::Beam };
		AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
		const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector(), Rt = FVector::CrossProduct(FVector::UpVector, Fw);
		if (T - Dt <= 0.f)
		{
			Home = GetActorLocation();
			for (int32 i = 0; i < 7; ++i) { E[i] = D->SpawnEnemy(EEyeEnemyKind::Bandit, Home + Fw * 900.f + Rt * (i * 230.f - 690.f) + FVector(0.f, 0.f, 20.f)); if (E[i].IsValid()) { E[i]->MakeSoldier((Faction + 1) % 3, false); } }
		}
		SetView(Yaw, -3.f);
		for (int32 i = 0; i < 7; ++i) { if (E[i].IsValid()) { E[i]->DebugCalm(); } }
		if (T >= 0.15f && T - Dt < 0.15f)
		{
			for (int32 i = 0; i < 7; ++i) { UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: prima, %s -> %s"), EyeImpact::Style(Hits[i]).Name, E[i].IsValid() ? *E[i]->DebugAfflict() : TEXT("non c'e'")); }
			for (int32 i = 0; i < 7; ++i)
			{
				if (i == 2 || !E[i].IsValid()) { continue; }
				FPointDamageEvent Ev;
				Ev.Damage = i == 6 ? 14.f : 20.f;
				Ev.ShotDirection = Fw;
				Ev.HitInfo.ImpactPoint = E[i]->GetCenter();
				Ev.HitInfo.Component = E[i]->DebugTorso();
				for (int32 k = 0; k < (i == 6 ? 8 : 1); ++k) { EyeImpact::FScope Sc(Hits[i], 0.6f, Fw); E[i]->TakeDamage(Ev.Damage, Ev, nullptr, this); }
			}
			for (int32 i = 0; i < 7; ++i) { UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: %s -> %s"), EyeImpact::Style(Hits[i]).Name, E[i].IsValid() ? *E[i]->DebugAfflict() : TEXT("non c'e'")); }
		}
		if (T >= 0.6f && T - Dt < 0.6f) { Snap(TEXT("effetti")); }
		if (T >= 1.6f) { for (int32 i = 0; i < 7; ++i) { UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: dopo, %s -> %s"), EyeImpact::Style(Hits[i]).Name, E[i].IsValid() ? *E[i]->DebugAfflict() : TEXT("morto")); } UE_LOG(LogTemp, Display, TEXT("EyeArmiTest: FINE")); Step = 4; T = 0.f; }
		break;
	}
	default: if (T > 1.f && Step == 4) { Step = 5; FPlatformMisc::RequestExit(false); } break;
	}
}
