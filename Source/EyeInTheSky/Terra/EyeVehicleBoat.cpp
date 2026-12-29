// EYE IN THE SKY - (Claude di Simo) BARCHE E SOTTOMARINI (modelli: Tools/barche_blender.py), per il mare di ABISSO (PIANETI.md).
//  - LA BARCA: W/S avanti e indietro, A/D timone, SHIFT spinge, SPAZIO frena; clic la mitragliera di prua, tasto destro le BOMBE DI
//    PROFONDITA' da poppa (affondano e scoppiano). Galleggia sulla marea; con l'acqua bassa si arena e striscia. Tre passeggeri che sparano.
//  - IL SOTTOMARINO: come la barca, piu' SPAZIO sale e CTRL scende; clic i SILURI, tasto destro un siluro che INSEGUE. Dentro si respira.
//    Un passeggero: spara lui i siluri.
//  - I PIRATI DEL MARE (MechFaction 3): barche veloci con timoniere e mitragliere. Uccisi loro, la barca e' di chi la prende.
//  - motori, elica, mitragliera, tubi e bombe si staccano a colpi; distrutti, affondano.
// Chi li mette in mare: Terra/EyeSea.cpp. Rete, posti e vita sono quelli degli altri veicoli (Terra/EyeVehicle.cpp).
#include "Terra/EyeVehicle.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyePad.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeClimate.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyePlanetRules.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;

namespace
{
	constexpr float BoatMax = 2700.f;      // cm/s: 97 km/h (con SHIFT 135)
	constexpr float SubMax = 1500.f;
	constexpr float Keel = 55.f;           // quanto pesca la barca
	constexpr float SubFloat = 215.f;      // il sottomarino a galla: la torretta e un po' di schiena fuori
	const FLinearColor Foam(0.75f, 0.86f, 0.9f);

	/** Una colonna d'acqua alta: la botta sotto o sul mare. */
	void Geyser(const UObject* Ctx, const FVector& At, float Sea, float K)
	{
		const FVector Q(At.X, At.Y, Sea);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			FX->Debris(Q, Foam, FMath::RoundToInt(26 * K), FVector(0.f, 0.f, 1500.f * K), 500.f * K, 22.f);
			FX->Smoke(Q, FMath::RoundToInt(9 * K), 260.f * K, Foam, 1.6f, 420.f);
		}
		if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(TEXT("splash"), Q, FMath::Min(1.f, K), FMath::FRandRange(0.6f, 0.8f), 14000.f); }
	}
}

void AEyeVehicle::DebugFire(bool bSecond)
{
	if (IsNaval()) { NavalFire(bSecond, AimDir(Driver.Get()), Driver.Get()); } else if (IsGunship()) { GunshipFire(bSecond); } else { FireCannon(); }
}

float AEyeVehicle::SeaZ() const { return WaterLevel * VoxelSize - 12.f + EyePlanetRules::Tide(this, PlanetAtWorld(Pos.X)); }

bool AEyeVehicle::OverSea(const FVector& At) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FIntVector V = AEyeVoxelWorld::ToVoxel(At);
	return W && EyePlanetRules::IsSea(this, W, V.X, V.Y);
}

float AEyeVehicle::GetDepth() const { return FMath::Max(0.f, SeaZ() - Pos.Z - 280.f); }

AEyeVehicle* AEyeVehicle::SpawnNaval(UWorld* World, EEyeVehicleKind InKind, int32 Faction, const FVector& Sea, float InYaw, bool bInBig)
{
	if (!World || World->GetNetMode() == NM_Client) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeVehicle* V = World->SpawnActor<AEyeVehicle>(AEyeVehicle::StaticClass(), Sea, FRotator(0.f, InYaw, 0.f), SP);
	if (!V) { return nullptr; }
	V->Kind = InKind;
	V->bBig = bInBig && InKind == EEyeVehicleKind::Boat && Faction < 3;
	V->MechFaction = (uint8)FMath::Clamp(Faction, 0, InKind == EEyeVehicleKind::Boat ? 3 : 2);
	V->Pos = Sea;
	V->Pos.Z = V->SeaZ() - (InKind == EEyeVehicleKind::Sub ? SubFloat : 0.f);
	V->Yaw = InYaw;
	V->SeaHome = V->Pos;
	V->Build();
	V->bBuilt = true;
	V->SetNetCullDistanceSquared(FMath::Square(80000.f));
	V->Net.Pos = V->Pos;
	V->Net.Yaw = InYaw;
	return V;
}

// (Claude di Simo) I MEZZI DI MARE LEGGERI (Tools/mezzi_mare_blender.py, misure di monta()): Lo Squalo sega (anche dei pirati), La Mano,
// Il Pattinatore; sott'acqua Il Palombaro, La Manta di vetrate, L'Abissale. Quale pezzo fa cosa lo dice SeaPart.
int32 AEyeVehicle::SeaPart(ESeaPart What) const
{
	//                                  spinta A, spinta B, arma A, arma B
	if (bBig) { static const int32 Bg[4] = { 3, 4, 1, 1 }; return Bg[(int32)What]; }
	static const int32 Bt[3][4] = { { 3, 4, 1, 1 }, { 3, 4, 1, 2 }, { 3, 4, 1, 1 } };
	static const int32 Sb[3][4] = { { 1, 1, 2, 3 }, { 2, 3, 0, 0 }, { 1, 1, 2, 2 } };
	return (IsSub() ? Sb : Bt)[Fz()][(int32)What];
}

/** Da dove parte il colpo (nel mondo). */
FVector AEyeVehicle::SeaMuzzle(bool bRight) const
{
	const FTransform X = Body->GetComponentTransform();
	const float S = bRight ? 1.f : -1.f;
	const int32 F = Fz();
	if (IsSub()) { return X.TransformPosition(F == 0 ? FVector(275.f, S * 178.f, 136.f) : (F == 1 ? FVector(330.f, S * 38.f, 128.f) : FVector(300.f, S * 30.f, 130.f))); }
	if (F == 0) { return Turret->GetComponentTransform().TransformPosition(FVector(94.f, S * 8.f, 14.f)); }
	if (F == 1) { return X.TransformPosition(FVector(388.f, S * 30.f, 122.f)); }
	return Turret->GetComponentTransform().TransformPosition(FVector(108.f, 0.f, -26.f));
}

const TCHAR* AEyeVehicle::SeaGunName(bool bSecond) const
{
	if (bBig) { return BigGunName(bSecond); }
	static const TCHAR* const B[3][2] = { { TEXT("MITRAGLIERA DOPPIA"), TEXT("BOMBE DI PROFONDITA'") }, { TEXT("RAGGIO DELLE DITA"), TEXT("LACRIME DI LUCE") }, { TEXT("SPUTO D'ACIDO"), TEXT("UOVA DI PROFONDITA'") } };
	static const TCHAR* const S[3][2] = { { TEXT("ARPIONI ESPLOSIVI"), TEXT("ARPIONE CHE INSEGUE") }, { TEXT("SCHEGGE DI VETRO"), TEXT("SCHEGGIA CHE INSEGUE") }, { TEXT("BOLO D'ACIDO"), TEXT("PARASSITA CHE INSEGUE") } };
	return (IsSub() ? S : B)[Fz()][bSecond ? 1 : 0];
}

void AEyeVehicle::BuildNaval()
{
	using EyeRobot::EAnim;
	const bool bBoat = IsBoat();
	const int32 F = Fz();
	auto Part = [&](const TCHAR* N, USceneComponent* On, const FVector& At, float HP, bool bLeft = false, EAnim An = EAnim::None, float Sp = 1.f, float Am = 0.f, const FRotator& R = FRotator::ZeroRotator)
	{
		return EyeRobot::Add(Robot, this, On, N, At, R, 1.f, HP, An, Sp, Am, bLeft);
	};
	Turret = NewObject<USceneComponent>(this);
	Turret->SetupAttachment(Body);
	Turret->SetRelativeLocation(bBoat ? (F == 0 ? FVector(166.f, 0.f, 138.f) : (F == 1 ? FVector(150.f, 0.f, 90.f) : FVector(150.f, 0.f, 114.f))) : FVector(150.f, 0.f, 150.f));
	Turret->RegisterComponent();
	constexpr float Core = 1e9f;
	if (bBoat)
	{
		static const float Ln[3] = { 340.f, 330.f, 300.f }, Wd[3] = { 110.f, 150.f, 110.f };
		HalfLen = Ln[F]; HalfWid = Wd[F]; MaxSpeed = BoatMax; Accel = 1100.f; StepUp = 40.f; WheelBase = 400.f;
		MaxHealth = Health = IsPirate() ? 700.f : 1500.f;
		Seat = SeaEye(0);
		DoorLocal = FVector(-20.f, -HalfWid - 25.f, 110.f);
		if (F == 0)
		{
			Part(TEXT("MZ_R5_Scafo"), Body, FVector(0.f, 0.f, 40.f), Core);
			Part(TEXT("MZ_R1_Mitra"), Turret, FVector::ZeroVector, 9.f);
			Part(TEXT("MZ_R5_Rostro"), Body, FVector(318.f, 0.f, 84.f), 9.f);
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R5_Ala"), Body, FVector(-200.f, 80.f, 78.f), 8.f, s == 0); }
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_R5_Ala"), Body, FVector(150.f, 76.f, 76.f), 8.f, s == 0); }
			Part(TEXT("MZ_R5_Elica"), Body, FVector(-318.f, 0.f, 56.f), 8.f, false, EAnim::Spin, 24.f);
		}
		else if (F == 1)
		{
			// le dita: 1 indice e 2 medio sparano, 3 pollice e 4 anulare reggono la corsa
			auto Dito = [&](int32 k) { Part(TEXT("MZ_O5_Dito"), Body, FVector(150.f - FMath::Abs(k - 1.2f) * 12.f, -84.f + k * 56.f, 50.f), 8.f, false, EAnim::Wave, 1.1f, 4.f, FRotator(0.f, (k - 1.5f) * 5.7f, 0.f)); Robot.Parts.Last().Phase = k * 0.9f; };
			Part(TEXT("MZ_O5_Palmo"), Body, FVector::ZeroVector, Core);
			Dito(1); Dito(2);
			Part(TEXT("MZ_O5_Pollice"), Body, FVector(-20.f, 112.f, 52.f), 8.f, false, EAnim::Wave, 0.9f, 4.f, FRotator(0.f, 54.f, 0.f));
			Dito(3); Dito(0);
		}
		else
		{
			Part(TEXT("MZ_V5_Corpo"), Body, FVector::ZeroVector, Core);
			Part(TEXT("MZ_V5_Testa"), Turret, FVector::ZeroVector, 8.f);
			Part(TEXT("MZ_V5_Zampa"), Body, FVector(24.f, 34.f, 98.f), 6.f, false, EAnim::None, 1.f, 0.f, FRotator(0.f, -5.7f, 0.f));
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V5_Zampa"), Body, FVector(-46.f, 34.f, 98.f), 6.f, s == 0, EAnim::None, 1.f, 0.f, FRotator(0.f, 35.f, 0.f)); }
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V5_Zampa"), Body, FVector(92.f, 34.f, 98.f), 6.f, s == 0, EAnim::None, 1.f, 0.f, FRotator(0.f, -43.f, 0.f)); }
			Part(TEXT("MZ_V5_Zampa"), Body, FVector(24.f, 34.f, 98.f), 6.f, true, EAnim::None, 1.f, 0.f, FRotator(0.f, -5.7f, 0.f));
		}
		if (IsPirate())
		{
			// la ciurma: il timoniere e il mitragliere, coi pezzi dei predoni (le misure sono quelle di Tools/umani_blender.py)
			for (int32 k = 0; k < 2; ++k)
			{
				const FVector At = k == 0 ? FVector(-40.f, 0.f, 78.f) : FVector(96.f, 0.f, 82.f), B = At + FVector(0.f, 0.f, 96.f);
				Crew[k] = Robot.Parts.Num();
				EyeRobot::Add(Robot, this, Body, TEXT("MG_Busto"), B, FRotator::ZeroRotator, 1.f, 2.5f);
				EyeRobot::Add(Robot, this, Body, k ? TEXT("MG_FioreB") : TEXT("MG_Fiore"), B + FVector(-1.3f, 0.f, 58.8f), FRotator::ZeroRotator, 1.f, 2.5f);
				EyeRobot::Add(Robot, this, Body, TEXT("MG_Braccia"), B + FVector(0.f, 0.f, 50.1f), FRotator::ZeroRotator, 1.f, 2.5f);
				EyeRobot::Add(Robot, this, Body, TEXT("AN_Mitra"), B + FVector(14.f, 9.f, 24.f), FRotator::ZeroRotator, 1.f, 2.5f);
				for (int32 s = 0; s < 2; ++s)
				{
					const TCHAR* Side = s ? TEXT("S") : TEXT("");
					const FVector Hip = B + FVector(2.7f, s ? -11.1f : 11.1f, 1.6f);
					EyeRobot::Add(Robot, this, Body, *FString::Printf(TEXT("MG_Coscia%s"), Side), Hip, FRotator::ZeroRotator, 1.f, 2.5f);
					EyeRobot::Add(Robot, this, Body, *FString::Printf(TEXT("MG_Stinco%s"), Side), Hip - FVector(0.f, 0.f, 46.8f), FRotator::ZeroRotator, 1.f, 2.5f);
				}
			}
			for (int32 i = Crew[0]; i < Robot.Parts.Num(); ++i) { Robot.Parts[i].bSoft = true; }
		}
	}
	else
	{
		static const float Ln[3] = { 250.f, 280.f, 330.f }, Wd[3] = { 170.f, 240.f, 165.f }, Up[3] = { 194.f, 130.f, 190.f };
		HalfLen = Ln[F]; HalfWid = Wd[F]; MaxSpeed = SubMax; Accel = 700.f; StepUp = 0.f; WheelBase = 400.f; MaxHealth = Health = 2600.f;
		Seat = SeaEye(0);
		DoorLocal = FVector(-40.f, -HalfWid - 25.f, 240.f);
		const FVector C(0.f, 0.f, Up[F]);   // il centro del mezzo: Pos sta alla chiglia
		if (F == 0)
		{
			Part(TEXT("MZ_R7_Corpo"), Body, C, Core);
			Part(TEXT("MZ_R5_Elica"), Body, C + FVector(-222.f, 0.f, 0.f), 10.f, false, EAnim::Spin, 5.f);
			Part(TEXT("MZ_R7_Braccio"), Body, C + FVector(20.f, 176.f, -14.f), 10.f, false, EAnim::Wave, 0.9f, 6.f);
			Part(TEXT("MZ_R7_Carne"), Body, C + FVector(20.f, 176.f, -14.f), 9.f, true, EAnim::Wave, 1.3f, 9.f);
		}
		else if (F == 1)
		{
			Part(TEXT("MZ_O7_Corpo"), Body, C, Core);
			Part(TEXT("MZ_O7_Coda"), Body, C + FVector(-236.f, 0.f, 0.f), 6.f, false, EAnim::Wave, 1.4f, 8.f);
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_O7_Ala"), Body, C + FVector(0.f, 44.f, 4.f), 10.f, s == 0, EAnim::Flap, 1.7f, 11.f); }
		}
		else
		{
			Part(TEXT("MZ_V7_Corpo"), Body, C, Core);
			Part(TEXT("MZ_V7_Coda"), Body, C + FVector(-262.f, 0.f, 14.f), 10.f);
			Part(TEXT("MZ_V7_Mandibola"), Body, C + FVector(40.f, 0.f, -70.f), 10.f, false, EAnim::Wave, 1.5f, 7.f, FRotator(-17.f, 0.f, 0.f));
			Part(TEXT("MZ_V7_Lenza"), Body, C + FVector(110.f, 0.f, 158.f), 5.f, false, EAnim::Wave, 1.1f, 6.f);
			for (int32 s = 0; s < 2; ++s) { Part(TEXT("MZ_V7_Pinna"), Body, C + FVector(-60.f, 138.f, -30.f), 6.f, s == 0, EAnim::Flap, 2.2f, 18.f); }
		}
		for (const float Y : { -60.f, 60.f })
		{
			USpotLightComponent* Lt = NewObject<USpotLightComponent>(this);
			Lt->SetupAttachment(Body);
			Lt->SetRelativeLocationAndRotation(F == 2 ? C + FVector(316.f, Y * 0.2f, 240.f) : C + FVector(HalfLen * 0.8f, Y, 30.f), FRotator(-6.f, Y * 0.08f, 0.f));
			Lt->SetIntensity(0.f);
			Lt->SetAttenuationRadius(5200.f);
			Lt->SetInnerConeAngle(16.f);
			Lt->SetOuterConeAngle(36.f);
			Lt->SetLightColor(F == 0 ? FLinearColor(1.f, 0.85f, 0.6f) : (F == 1 ? FLinearColor(1.f, 0.96f, 0.85f) : FLinearColor(0.75f, 1.f, 0.35f)));
			Lt->SetCastShadows(false);
			Lt->RegisterComponent();
			Headlights.Add(Lt);
		}
	}
	if (!(bBoat && F == 1)) { for (EyeRobot::FPart& P : Robot.Parts) { P.Phase = 0.f; } }   // le ali di destra e di sinistra battono insieme; le dita no
	Robot.SmokeMax = 110.f;
}

/** Gli occhi di chi guida (0) e degli altri, nel corpo del mezzo. */
FVector AEyeVehicle::SeaEye(int32 S) const
{
	if (bBig) { return BigEye(S); }
	static const FVector B[3][2] = { { FVector(62, 0, 178), FVector(-38, 0, 178) }, { FVector(-20, 0, 170), FVector(66, 50, 150) }, { FVector(52, 0, 220), FVector(-44, 0, 226) } };
	static const FVector U[3] = { FVector(196, 0, 214), FVector(150, 0, 196), FVector(236, 0, 176) };
	return IsSub() ? U[Fz()] : B[Fz()][S == 0 ? 0 : 1];
}

/** Le zampe del Pattinatore battono l'acqua con la corsa; la coda dell'Abissale batte di lato. */
void AEyeVehicle::AnimateSea(float Dt)
{
	if (!IsNaval() || bBig || bWrecked || Fz() != 2) { return; }
	SeaT += Dt * (1.2f + FMath::Abs(Speed) / 260.f);
	const float K = FMath::Clamp(FMath::Abs(Speed) / 900.f, 0.f, 1.f);
	auto Put = [this](int32 i, const FRotator& Add) { if (GunPart(i)) { Robot.Parts[i].C->SetRelativeRotation(FRotator(Robot.Parts[i].Rot.Pitch + Add.Pitch, Robot.Parts[i].Rot.Yaw + Add.Yaw, Robot.Parts[i].Rot.Roll + Add.Roll)); } };
	if (IsSub()) { Put(1, FRotator(0.f, FMath::Sin(SeaT * 1.6f) * (9.f + 17.f * K), 0.f)); return; }
	static const int32 Leg[6] = { 2, 3, 4, 5, 6, 7 };
	for (int32 k = 0; k < 6; ++k)
	{
		const bool bLeft = Leg[k] == 3 || Leg[k] == 5 || Leg[k] == 7;
		const float A = SeaT + (Leg[k] == 2 || Leg[k] == 7 ? 0.f : PI);   // le zampe di mezzo remano, le altre reggono
		const float R = Leg[k] == 2 || Leg[k] == 7 ? 26.f : 6.f;
		Put(Leg[k], FRotator(0.f, FMath::Sin(A) * R * K * (bLeft ? -1.f : 1.f), FMath::Max(0.f, FMath::Cos(A)) * -R * 0.35f * K * (bLeft ? -1.f : 1.f)));
	}
}

int32 AEyeVehicle::CrewAlive() const
{
	int32 N = 0;
	for (const int32 c : Crew) { N += c >= 0 && GunPart(c) ? 1 : 0; }
	return N;
}

/** Il mitragliere o il timoniere colpito a morte cade tutto intero, non un pezzo per volta. */
void AEyeVehicle::TickCrew()
{
	if (!IsPirate() || !HasAuthority()) { return; }
	for (const int32 c : Crew)
	{
		if (c < 0) { continue; }
		bool bAny = false, bAll = true;
		for (int32 i = c; i < c + 8; ++i) { const bool bGone = !GunPart(i); bAny |= bGone; bAll &= bGone; }
		if (bAny && !bAll) { for (int32 i = c; i < c + 8; ++i) { EyeRobot::Break(Robot, i, true); } }
	}
}

/** Lo scafo in At tocca blocchi pieni? Il fondo della barca no: con l'acqua bassa si arena (SettleNaval). */
bool AEyeVehicle::NavalSolid(const FVector& At, FVector* OutHit) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FRotator R(0.f, Yaw, 0.f);
	const bool bSub = IsSub();
	if (bBig)
	{
		const bool bCrab = Fz() == 2;   // il Granchio: le zampe passano dove il corpo no
		for (int32 x = -5; x <= 5; ++x)
		for (int32 y = -2; y <= 2; ++y)
		for (int32 z = 0; z < 3; ++z)
		{
			const FVector Q = At + R.RotateVector(FVector(x * 0.2f * HalfLen, y * 0.5f * HalfWid * (FMath::Abs(x) > 3 ? 0.4f : 0.95f), (bCrab ? 0.f : (bGrounded ? -120.f : -170.f)) + z * 150.f));
			if (W->IsGeneratedAt(Q) && W->IsSolid(AEyeVoxelWorld::ToVoxel(Q))) { if (OutHit) { *OutHit = Q; } return true; }
		}
		return false;
	}
	for (const float X : { -1.f, -0.6f, -0.2f, 0.2f, 0.6f, 1.f })
	for (const float Y : { -1.f, 0.f, 1.f })
	for (int32 k = 0; k < 3; ++k)
	{
		const float Z = bSub ? 40.f + k * 105.f : (bGrounded ? 12.f : -22.f) + k * 52.f;   // a galla sente anche i blocchi appena sotto il pelo dell'acqua
		const FVector Q = At + R.RotateVector(FVector(X * HalfLen, Y * HalfWid * (FMath::Abs(X) > 0.9f ? 0.35f : 0.95f), Z));
		if (W->IsGeneratedAt(Q) && W->IsSolid(AEyeVoxelWorld::ToVoxel(Q))) { if (OutHit) { *OutHit = Q; } return true; }
	}
	if (bSub)
	{
		const FVector Q = At + FVector(0.f, 0.f, 345.f);   // la cima
		if (W->IsGeneratedAt(Q) && W->IsSolid(AEyeVoxelWorld::ToVoxel(Q))) { if (OutHit) { *OutHit = Q; } return true; }
	}
	return false;
}

/** Dove poggerebbe in At (il fondale piu' alto sotto la chiglia). */
float AEyeVehicle::NavalRest(const FVector& At) const
{
	const FRotator R(0.f, Yaw, 0.f);
	float G = -1e9f;
	for (const FVector& Q : { FVector(bBig ? HalfLen * 0.75f : 330.f, 0.f, 0.f), FVector(bBig ? -HalfLen * 0.75f : -330.f, 0.f, 0.f), FVector(0.f, bBig ? HalfWid * 0.7f : 90.f, 0.f), FVector(0.f, bBig ? -HalfWid * 0.7f : -90.f, 0.f) })
	{
		bool bHit = false;
		const float Z = GroundAt(At + R.RotateVector(Q), At.Z + 40.f, bHit);
		if (bHit) { G = FMath::Max(G, Z); }
	}
	return G + (IsSub() ? -15.f : bBig ? -BigLow() : Keel);
}

void AEyeVehicle::NavalBump(const FVector& At, float Lost)
{
	if (HitTimer > 0.f || Lost < 350.f) { return; }
	HitTimer = 0.5f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), At, FMath::Min(1.f, Lost / 2000.f), 0.55f, 5000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, 14, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	AEyeSurvivor::Shake(this, At, FMath::Min(1.f, Lost / 3000.f), 2500.f);
	if (Lost > 1300.f) { TakeDamage((Lost - 1300.f) * 0.09f + 20.f, FDamageEvent(), nullptr, nullptr); }
}

void AEyeVehicle::DriveNaval(float Dt)
{
	AEyeSurvivor* P = Driver.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bSub = IsSub();
	if (PrimaryActorTick.TickInterval > 0.f) { SetActorTickInterval(0.f); }   // le onde non si fermano
	float Thr = 0.f, St = 0.f, Up = 0.f;
	bool bBoost = false, bBrake = false;
	RocketT = FMath::Max(0.f, RocketT - Dt);
	if ((SeaCheckT -= Dt) <= 0.f) { SeaCheckT = 0.25f; bAfloat = OverSea(Pos); }
	if (P && PC && !P->IsInMenu())
	{
		auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
		Thr = EyePad::Axis(PC, EKeys::W, EKeys::S);
		St = EyePad::Axis(PC, EKeys::D, EKeys::A);
		bBoost = Down(EKeys::LeftShift);
		if (bSub) { Up = (Down(EKeys::SpaceBar) ? 1.f : 0.f) - (Down(EKeys::LeftControl) ? 1.f : 0.f); }
		else { bBrake = Down(EKeys::SpaceBar); }
		if (PC->WasInputKeyJustPressed(EKeys::V)) { ToggleView(P); }
		if (HitTimer <= 0.f && PC->WasInputKeyJustPressed(EKeys::F)) { Exit(); return; }
		if (Down(EKeys::LeftMouseButton) && Reload <= 0.f)
		{
			if (bSub && GetPassenger(1)) { if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) { P->ShowMessage(TEXT("I SILURI LI LANCIA IL PASSEGGERO"), 1.5f); } }
			else { NavalFire(false, AimDir(P), P); }
		}
		if (Down(EKeys::RightMouseButton) && RocketT <= 0.f) { NavalFire(true, AimDir(P), P); }
	}
	if (bScriptDrive && P) { Thr = ScriptThrottle; St = ScriptSteer; Up = bSub ? ScriptUp : 0.f; }
	FVector Aim = FVector::ZeroVector;
	if (P) { Aim = AimDir(P); }
	else if (bSub) { if (const AEyeSurvivor* G = GetPassenger(1)) { Aim = AimDir(G); } else { Up = 1.f; } }   // nessuno dentro: torna a galla
	else if (IsPirate()) { ThinkPirate(Dt, Thr, St, Aim); bBoost = true; }

	const bool bEngA = GunPart(SeaPart(ESeaPart::PushA)), bEngB = GunPart(SeaPart(ESeaPart::PushB));
	const int32 Eng = (bEngA ? 1 : 0) + (bEngB ? 1 : 0);
	const float Power = Eng == 2 ? 1.f : (Eng == 1 ? 0.6f : 0.3f);
	const float Lean = !bSub && Eng == 1 ? (bEngA ? 1.f : -1.f) : 0.f;   // un motore solo tira da un lato

	const FVector Was(GVel.X, GVel.Y, 0.f);
	Steer = FMath::FInterpTo(Steer, St, Dt, 3.5f);
	const float Move01 = FMath::Clamp(Was.Size() / 900.f, 0.f, 1.f);
	const float DYaw = (Steer * (bBig ? 9.f + 15.f * Move01 : bSub ? 22.f + 26.f * Move01 : 14.f + 58.f * Move01) + Lean * 6.f * Move01) * (Speed < -50.f ? -1.f : 1.f) * Dt * (bGrounded && !(bBig && Fz() == 2) ? 0.3f : 1.f);
	const float OldYaw = Yaw;
	Yaw = FRotator::NormalizeAxis(Yaw + DYaw);
	if (DYaw != 0.f && NavalSolid(Pos)) { Yaw = OldYaw; }

	// lo scafo taglia l'acqua per il lungo e scivola di lato: girando si derapa
	const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector(), Rt(-Fwd.Y, Fwd.X, 0.f);
	float Along = FVector::DotProduct(Was, Fwd), Side = FVector::DotProduct(Was, Rt);
	const float Top = (bSub ? SubMax : bBig ? MaxSpeed : BoatMax) * Power * (bBoost && Thr > 0.f ? (bSub ? 1.25f : 1.4f) : 1.f) * (IsPirate() && !P ? 0.72f : 1.f) * (bGrounded ? (bBig && Fz() == 2 ? 0.7f : 0.12f) : 1.f);
	const float Want = Thr > 0.f ? Thr * Top : Thr * Top * 0.4f;
	Along = FMath::FInterpTo(Along, Want, Dt, bGrounded ? 6.f : (bBrake ? 2.6f : (FMath::Abs(Thr) > 0.f ? 0.85f : 0.45f)));
	Side = FMath::FInterpTo(Side, 0.f, Dt, bGrounded ? 6.f : 1.7f);
	const float VZ = bSub && bAfloat ? FMath::FInterpTo(GVel.Z, Up * 620.f, Dt, 1.8f) : 0.f;
	GVel = Fwd * Along + Rt * Side + FVector(0.f, 0.f, VZ);
	Speed = Along;

	const FVector Step = GVel * Dt;
	FVector Next = Pos + Step, Hit = Pos;
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (W && !W->IsGeneratedAt(Next + Fwd * FMath::Sign(Along) * HalfLen)) { Next = Pos; GVel *= 0.8f; }   // il mondo li' non c'e' ancora: aspetta
	if (NavalSolid(Next, &Hit) && !NavalSolid(Pos))
	{
		FVector Try = Pos;
		for (const FVector& A : { FVector(0.f, 0.f, Step.Z), FVector(Step.X, 0.f, 0.f), FVector(0.f, Step.Y, 0.f) }) { if (!NavalSolid(Try + A)) { Try += A; } }
		const FVector Real = (Try - Pos) / FMath::Max(Dt, 0.001f);
		NavalBump(Hit, (GVel - Real).Size());
		Next = Try; GVel = Real;
	}
	else if (!bSub && bGrounded && NavalRest(Next) > FMath::Max(NavalRest(Pos) + 5.f, SeaZ() + (bBig && Fz() == 2 ? 520.f : 40.f))) { Next = Pos; GVel = FVector::ZeroVector; }   // non va in montagna
	// altre barche e veicoli
	FVector HitAt; AActor* Who = nullptr;
	if (FVector::DistSquared2D(Next, Pos) > 0.01f && ActorBlocks(Next, HitAt, Who))
	{
		const float Force = FMath::Abs(Speed);
		if (AEyeVehicle* O = Cast<AEyeVehicle>(Who))
		{
			if (Force > 700.f && HitTimer <= 0.f) { EyeImpact::FScope Blow(EyeImpact::Ram, Force / 900.f, Fwd); O->TakeDamage(Force * 0.11f, FDamageEvent(), P ? P->GetController() : nullptr, this); }
			if (O->IsNaval()) { O->GVel += Fwd * Along * 0.5f; }
			Next = FVector(Pos.X, Pos.Y, Next.Z);
			GVel = FVector(GVel.X * -0.25f, GVel.Y * -0.25f, GVel.Z);
			NavalBump(HitAt, Force);
		}
	}
	// giganti, incrociatori, navi: tre sfere lungo lo scafo
	const float Ln3 = bBig ? HalfLen * 0.7f : 330.f, Rd3 = bBig ? HalfWid * 0.8f : 110.f;
	for (const float X : { Ln3, 0.f, -Ln3 })
	{
		const FVector C0 = Next + Fwd * X + FVector(0.f, 0.f, bSub ? 150.f : 70.f);
		FVector C = C0, N = FVector::ZeroVector;
		if (EyeSolid::PushOut(this, C, Rd3, this, &N))
		{
			const FVector D = (C - C0).GetClampedToMaxSize(300.f);
			Next += FVector(D.X, D.Y, bSub ? D.Z : 0.f);
			const FVector Nn = D.GetSafeNormal();
			const float Into = -FVector::DotProduct(GVel, Nn);
			if (Into > 0.f) { GVel += Nn * Into * 1.2f; NavalBump(C0, Into); }
		}
	}
	if (FVector Sn; EyeCityShield::Wall(this, Pos, Next, HalfLen, SideNow(), true, &Sn))   // (Claude di Manu) lo scudo della citta'
	{
		const float Into = -FVector::DotProduct(GVel, Sn);
		if (Into > 0.f) { GVel += Sn * Into * 1.1f; }
		EyeCityShield::Touch(this, Next - Sn * HalfLen, Driver.Get(), TEXT("LE NAVI"));
	}
	Pos = Next;
	// finita dentro i blocchi (la marea, un crollo): dopo un attimo si sposta nel posto libero piu' vicino
	StuckT = NavalSolid(Pos) ? StuckT + Dt : 0.f;
	if (StuckT > 0.6f)
	{
		StuckT = 0.f;
		bool bOut = false;
		for (int32 r = 1; r <= 8 && !bOut; ++r) { for (int32 a = 0; a < 12 && !bOut; ++a) { const FVector Q = Pos + FRotator(0.f, a * 30.f, 0.f).Vector() * r * 80.f; if (!NavalSolid(Q) && OverSea(Q)) { Pos = Q; bOut = true; } } }
	}

	// la mitragliera (e la direzione dei siluri) segue chi mira
	const FRotator Local = Aim.IsNearlyZero() ? FRotator::ZeroRotator : (Aim.Rotation() - FRotator(0.f, Yaw, 0.f)).GetNormalized();
	TurretYaw = FMath::FixedTurn(TurretYaw, bSub ? Local.Yaw : FMath::Clamp(Local.Yaw, -150.f, 150.f), 300.f * Dt);
	GunPitch = FMath::FInterpTo(GunPitch, FMath::Clamp(Local.Pitch, bSub ? -70.f : -24.f, 65.f), Dt, 10.f);
	if (Turret) { Turret->SetRelativeRotation(FRotator(GunPitch, TurretYaw, 0.f)); }

	// si inclina: la prua si alza prendendo velocita', il fianco va giu' in curva
	const float K = FMath::Abs(Along) / (bSub ? SubMax : BoatMax);
	const float Now = GetWorld()->GetTimeSeconds();
	const float Sea = (bSub ? FMath::Clamp(1.f - GetDepth() / 300.f, 0.f, 1.f) * 0.5f : 1.f) * (1.f + 1.6f * EyeClimate::Storm(this, PlanetAtWorld(Pos.X))) * (bGrounded ? 0.f : 1.f);
	const float WantP = bSub ? FMath::Clamp(GVel.Z / 620.f * 14.f, -16.f, 16.f) : FMath::Clamp(Along / BoatMax * 6.5f + (Thr > 0.f ? 2.f : 0.f), -3.f, 9.f) * (bGrounded ? 0.f : 1.f);
	const float Rock = bBig ? 0.35f : 1.f;   // i pesanti dondolano poco
	Pitch = FMath::FInterpTo(Pitch, WantP * Rock + Rock * Sea * (1.f + K) * 1.5f * FMath::Sin(Now * (1.1f + 1.8f * K) + Pos.X * 0.002f), Dt, 3.f);
	Roll = FMath::FInterpTo(Roll, Steer * (bBig ? -4.f : bSub ? 7.f : 15.f) * K + Lean * 4.f * Rock + Rock * Sea * 2.2f * FMath::Sin(Now * 0.83f + Pos.Y * 0.002f), Dt, 3.f);
	if (bSub && Robot.Parts.IsValidIndex(1)) { Robot.Parts[1].Phase += Along / 90.f * Dt; }
	TickCrew();
	TickLook(Dt);
	if (P || (IsPirate() && CrewAlive() > 0)) { NavalNoise(Dt, Thr); }
	for (USpotLightComponent* L : Headlights) { if (L) { L->SetIntensity(HasDriver() && GetDepth() > 60.f ? 160000.f : 0.f); } }
}

void AEyeVehicle::NavalNoise(float Dt, float Thr)
{
	const float K = FMath::Clamp(FMath::Abs(Speed) / (IsSub() ? SubMax : BoatMax), 0.f, 1.f);
	if ((HumTimer -= Dt) <= 0.f)
	{
		HumTimer = 0.6f;
		if (UEyeSfx* S = UEyeSfx::Get(this))
		{
			const float Tone = IsSub() ? 0.35f + 0.2f * K : 0.95f + 0.6f * K + 0.1f * FMath::Abs(Thr);
			if (Driver.IsValid()) { S->Play2D(TEXT("factory_hum"), 0.18f + 0.2f * K, Tone); }
			else { S->Play(TEXT("factory_hum"), Pos, 0.7f, Tone, 9000.f); }
		}
	}
}

/** La scia: si vede su tutti i computer. */
void AEyeVehicle::NavalWake(float Dt)
{
	if (bGrounded || FMath::Abs(Speed) < 350.f || (FlyFx -= Dt) > 0.f) { return; }
	FlyFx = 0.07f;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	const FVector Fw = GetActorForwardVector(), R = GetActorRightVector();
	const float K = FMath::Clamp(FMath::Abs(Speed) / BoatMax, 0.f, 1.3f);
	if (IsSub())
	{
		if (GetDepth() > 30.f) { FX->Smoke(Pos - Fw * 620.f + FVector(0.f, 0.f, 150.f), 1, 45.f, Foam, 1.4f, 120.f); return; }   // le bolle
		FX->Smoke(FVector(Pos.X, Pos.Y, SeaZ() + 10.f) + Fw * 380.f + R * FMath::FRandRange(-120.f, 120.f), 1, 90.f, Foam, 0.8f, 40.f);
		return;
	}
	const float Z = SeaZ() + 12.f;
	FX->Debris(FVector(Pos.X, Pos.Y, Z) + Fw * 260.f + R * (FMath::RandBool() ? 130.f : -130.f), Foam, 3, FVector(0.f, 0.f, 260.f * K) - Fw * 200.f * K, 160.f, 5.f);
	for (const float S : { -1.f, 1.f })
	{
		const FVector Bow = FVector(Pos.X, Pos.Y, Z) + Fw * 230.f + R * S * 150.f;
		FX->Smoke(Bow, 1, 18.f + 26.f * K, Foam, 0.45f, 90.f + 160.f * K);
	}
	FX->Smoke(FVector(Pos.X, Pos.Y, Z) - Fw * 540.f + R * FMath::FRandRange(-90.f, 90.f), 1, 45.f + 45.f * K, Foam, 0.9f, 60.f + 110.f * K);
}

/** Il pelo dell'acqua, il fondale, l'affondamento, e l'occhio di chi guida. */
void AEyeVehicle::SettleNaval(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const bool bSub = IsSub();
	if (W && W->IsGeneratedAt(Pos))
	{
		const float Now = GetWorld()->GetTimeSeconds(), Sea = SeaZ();
		if ((SeaCheckT -= Dt) <= 0.f) { SeaCheckT = 0.25f; bAfloat = OverSea(Pos); }
		const float Rest = NavalRest(Pos);
		if (bWrecked)
		{
			// AFFONDA: giu' piano, su un fianco, fino al fondo
			if (bAfloat && Pos.Z > Rest)
			{
				Pos.Z = FMath::Max(Rest, Pos.Z - FMath::Min(260.f, 40.f + (SinkT += Dt) * 45.f) * Dt);
				Roll = FMath::FInterpTo(Roll, 38.f, Dt, 0.4f);
				Pitch = FMath::FInterpTo(Pitch, -16.f, Dt, 0.4f);
				if ((FlyFx -= Dt) <= 0.f) { FlyFx = 0.25f; if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(FVector(Pos.X, Pos.Y, Sea + 5.f) + FMath::VRand() * FVector(260.f, 160.f, 0.f), 1, 90.f, Foam, 1.2f, 60.f); } }
			}
		}
		else if (bSub)
		{
			const float Hi = Sea - SubFloat + (GetDepth() < 40.f ? 6.f * FMath::Sin(Now * 0.9f + Pos.X * 0.002f) : 0.f);
			if (!bAfloat) { VertVel -= 980.f * Dt; Pos.Z += VertVel * Dt; } else { VertVel = 0.f; }
			if (Pos.Z > Hi && bAfloat) { Pos.Z = FMath::FInterpTo(Pos.Z, Hi, Dt, 5.f); GVel.Z = FMath::Min(GVel.Z, 0.f); }
			bGrounded = Pos.Z < Rest + 4.f;
			if (Pos.Z < Rest) { Pos.Z = FMath::FInterpTo(Pos.Z, Rest, Dt, 8.f); VertVel = 0.f; GVel.Z = FMath::Max(GVel.Z, 0.f); }
			bGrounded &= !bAfloat;   // sul fondale si muove lo stesso
		}
		else
		{
			const float Wave = (7.f * FMath::Sin(Now * 0.9f + Pos.X * 0.002f) + 4.f * FMath::Sin(Now * 1.7f + Pos.Y * 0.003f)) * (1.f + 1.2f * EyeClimate::Storm(this, PlanetAtWorld(Pos.X)));
			const float Water = bAfloat ? Sea + Wave : -1e9f;
			const float Target = FMath::Max(Water, Rest);
			bGrounded = Rest > Water - 3.f && Pos.Z < Rest + 25.f;
			if (Pos.Z > Target + 40.f)
			{
				VertVel -= 980.f * Dt; Pos.Z = FMath::Max(Target, Pos.Z + VertVel * Dt);
				if (Pos.Z <= Target + 1.f && VertVel < -300.f && bAfloat) { Geyser(this, Pos, Sea, 0.7f); }
			}
			else { VertVel = 0.f; Pos.Z = FMath::FInterpTo(Pos.Z, Target, Dt, 6.f); }
		}
	}
	SetActorLocationAndRotation(Pos, FRotator(0.f, Yaw, 0.f));
	if (Body) { Body->SetRelativeRotation(FRotator(Pitch, 0.f, Roll)); }
	NavalWake(Dt);
	if (AEyeSurvivor* P = Driver.Get()) { P->Teleport((Body ? Body->GetComponentTransform() : GetActorTransform()).TransformPosition(Seat) - FVector(0.f, 0.f, P->GetEyeHeight())); }
}

/** Dove si scende: in acqua di fianco, o sulla riva se e' li' accanto. */
FVector AEyeVehicle::NavalExit() const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector R = FRotator(0.f, Yaw, 0.f).RotateVector(FVector(0.f, 1.f, 0.f));
	const float Sea = SeaZ();
	FVector Best = Pos + FVector(0.f, 0.f, BodyTop() + 40.f);
	float BestScore = -1e9f;
	for (const float S : { -1.f, 1.f })
	{
		FVector Q = Pos + R * S * (HalfWid + 95.f);
		bool bHit = false;
		const float G = GroundAt(Q, Pos.Z + (IsSub() ? 300.f : 130.f), bHit);
		const float Swim = OverSea(Q) ? (IsSub() ? FMath::Min(Pos.Z + 180.f, Sea - 95.f) : Sea - 95.f) : -1e9f;
		Q.Z = FMath::Max(bHit ? G + 4.f : -1e9f, Swim);
		if (Q.Z < -1e8f || !W || W->IsSolid(AEyeVoxelWorld::ToVoxel(Q + FVector(0.f, 0.f, 30.f))) || W->IsSolid(AEyeVoxelWorld::ToVoxel(Q + FVector(0.f, 0.f, 150.f)))) { continue; }
		const float Score = bHit && G > Sea - 130.f ? 1.f : 0.f;   // meglio dove si tocca
		if (Score > BestScore) { BestScore = Score; Best = Q; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Le armi
// ----------------------------------------------------------------------
/** Il nemico (barca, sottomarino, mostro) piu' vicino alla linea di tiro: lo insegue il siluro del tasto destro. */
AActor* AEyeVehicle::SeaTarget(const FVector& From, const FVector& Dir, int32 Side) const
{
	AActor* Best = nullptr;
	float BestS = 0.8f;   // dentro una quarantina di gradi
	auto See = [&](AActor* A, const FVector& C)
	{
		const float D = FVector::Dist(From, C);
		if (D > 28000.f || D < 100.f) { return; }
		const float S = FVector::DotProduct((C - From) / D, Dir) - D / 28000.f * 0.1f;
		if (S > BestS) { BestS = S; Best = A; }
	};
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (*It != this && It->IsNaval() && !It->IsWrecked() && (int32)It->MechFaction != Side) { See(*It, It->Pos + FVector(0.f, 0.f, It->IsSub() ? 150.f : 0.f)); } }
	for (TActorIterator<AEyeBeast> It(GetWorld()); It; ++It) { if (!It->IsDead()) { See(*It, It->GetActorLocation()); } }
	return Best;
}

void AEyeVehicle::Launch(const FVector& From, const FVector& Vel, bool bCharge, bool bReal, AActor* Who, AActor* Chase)
{
	FSeaShot S;
	S.At = From; S.Vel = Vel; S.bCharge = bCharge; S.bReal = bReal; S.Who = Who; S.Chase = Chase;
	if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, bCharge ? TEXT("/Game/Modelli/SM_SIL_N_Bomba.SM_SIL_N_Bomba") : TEXT("/Game/Modelli/SM_SIL_N_Siluro.SM_SIL_N_Siluro")))
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetupAttachment(RootComponent);
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetStaticMesh(SM);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetWorldLocationAndRotation(From, Vel.Rotation());
		C->RegisterComponent();
		S.C = C;
	}
	Shots.Add(S);
}

/** Clic (bSecond: tasto destro). Lo chiama solo chi muove il mezzo; gli altri vedono il colpo da Net.Shots e Net.Shots2. */
void AEyeVehicle::NavalFire(bool bSecond, const FVector& Dir, AActor* Who)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (bBig) { BigFire(bSecond, Dir, Who); return; }
	if (!W || !Turret || (bSecond ? RocketT : Reload) > 0.f) { return; }
	AEyeSurvivor* P = Cast<AEyeSurvivor>(Who);
	const int32 Side = P ? (int32)P->GetFaction() : (int32)MechFaction;
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	auto Broken = [&](const TCHAR* T) { if (P && P == Driver.Get() && HitTimer <= 0.f) { HitTimer = 1.f; P->ShowMessage(T, 1.5f, true); } };
	ShotAt[bSecond ? 1 : 0] = GetWorld()->GetTimeSeconds();
	if (IsSub())
	{
		const bool bA = GunPart(SeaPart(ESeaPart::GunA)), bB = GunPart(SeaPart(ESeaPart::GunB));
		if (!bA && !bB) { Broken(*FString::Printf(TEXT("%s: L'ARMA E' SALTATA"), SeaGunName(false))); return; }
		RocketSide = !RocketSide;
		if (bA != bB) { RocketSide = bA; }   // A sta a destra
		const FVector From = SeaMuzzle(RocketSide);
		AActor* Chase = bSecond ? SeaTarget(From, Dir, Side) : nullptr;
		if (bSecond && !Chase) { RocketT = 0.6f; ShotAt[1] = -100.f; if (P) { P->ShowMessage(TEXT("NESSUN BERSAGLIO DA INSEGUIRE LAGGIU'"), 1.5f); } return; }
		if (bSecond) { RocketT = 5.f; ++Net.Shots2; SeenShots2 = Net.Shots2; } else { Reload = 1.1f; ++Net.Shots; SeenShots = Net.Shots; }
		Launch(From, Dir * (bSecond ? 2600.f : 3900.f), false, true, Who, Chase);
		if (S) { S->Play(TEXT("vei_razzo"), From, 0.7f, 0.55f, 12000.f); }
		if (FX) { FX->Smoke(From, 3, 60.f, Foam, 1.2f, 80.f); }
		return;
	}
	if (bSecond)
	{
		RocketT = 1.5f; ++Net.Shots2; SeenShots2 = Net.Shots2;
		DropCharge(true, Who);
		return;
	}
	if (!GunPart(SeaPart(ESeaPart::GunA)) && !GunPart(SeaPart(ESeaPart::GunB))) { Broken(*FString::Printf(TEXT("%s: L'ARMA E' SALTATA"), SeaGunName(false))); return; }
	Reload = IsPirate() && !P ? 0.16f : 0.1f;
	GunBarrel = !GunBarrel;
	const FVector From = SeaMuzzle(GunBarrel);
	const FVector D = FMath::VRandCone(Dir, FMath::DegreesToRadians(P ? 0.5f : 2.4f));
	float Len = GunshipRay(From, D, 40000.f, Side);
	// l'acqua ferma le pallottole
	const float Sea = SeaZ();
	bool bWater = false;
	if (D.Z < 0.f && From.Z > Sea) { const float T = (Sea - From.Z) / D.Z; if (T < Len - 60.f && OverSea(From + D * T)) { Len = T; bWater = true; } }
	const FVector End = From + D * Len;
	++Net.Shots; SeenShots = Net.Shots;
	NavalGunFx(From, End, P != nullptr && P == Driver.Get());
	const uint8 ShotHit = EyeImpact::VehicleHit(MechFaction, EyeImpact::Heavy);
	EyeImpact::FScope Blow(ShotHit, EyeImpact::VehicleForce(ShotHit, 70.f), D);
	if (bWater) { if (FX) { FX->Smoke(End, 1, 45.f, Foam, 0.6f, 260.f); } return; }
	if (Len > 39000.f) { return; }
	float VD = 0.f;
	if (AEyeVehicle* V = RayHit(this, From, D, Len + 30.f, VD, this))
	{
		FHitResult H; H.ImpactPoint = H.Location = From + D * VD;
		V->TakeDamage(P ? 26.f : 9.f, FPointDamageEvent(26.f, H, D, nullptr), P ? P->GetController() : nullptr, Who);
	}
	else if (GunBarrel) { W->Detonate(End, P ? 95.f : 70.f, P ? 70.f : 11.f, Who); }   // un colpo su due scoppia (in rete viaggiano le esplosioni)
	else if (FX) { FX->Sparks(End, -D, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
}

void AEyeVehicle::NavalGunFx(const FVector& From, const FVector& End, bool bMine)
{
	const FLinearColor C = MechFaction == 3 ? FLinearColor(1.f, 0.6f, 0.2f) : EyeConquest::SideColor(MechFaction);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Tracer(From, End, C, 45000.f, 6.f); FX->Flash(From, C, 10.f, 700.f, 0.05f); }
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		const FName N = EyeImpact::VehicleShot(TEXT("vei_mitragliera"), MechFaction);
		if (bMine) { S->Play2D(N, 0.5f, FMath::FRandRange(0.97f, 1.04f)); } else { S->Play(N, From, 0.6f, FMath::FRandRange(0.94f, 1.04f), 14000.f); }
	}
}

void AEyeVehicle::DropCharge(bool bReal, AActor* Who)
{
	const FVector Fw = GetActorForwardVector();
	Launch(Body->GetComponentTransform().TransformPosition(FVector(-430.f, 0.f, 130.f)), Fw * (Speed * 0.3f - 420.f) + FVector(0.f, 0.f, 420.f), true, bReal, Who, nullptr);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), Pos, 0.8f, 0.5f, 5000.f); }
}

/** I siluri e le bombe in viaggio: su tutti i computer si vedono, ma fanno male solo dove sono partiti (bReal). */
void AEyeVehicle::TickShots(float Dt)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const float Sea = SeaZ();
	for (int32 i = Shots.Num() - 1; i >= 0; --i)
	{
		FSeaShot& S = Shots[i];
		S.Age += Dt;
		const bool bWet = S.At.Z < Sea && OverSea(S.At);
		if (bWet && !S.bWet) { S.bWet = true; S.WetT = 0.f; if (S.bCharge) { Geyser(this, S.At, Sea, 0.35f); } }
		if (bWet) { S.WetT += Dt; }
		const FVector Old = S.At;
		if (S.bCharge)
		{
			if (bWet) { S.Vel = FMath::VInterpTo(S.Vel, FVector(0.f, 0.f, -420.f), Dt, 3.f); } else { S.Vel.Z -= 980.f * Dt; }
		}
		else
		{
			const float V = S.Vel.Size();
			if (AActor* A = S.Chase.Get())
			{
				const AEyeVehicle* AV = Cast<AEyeVehicle>(A);
				const FVector To = A->GetActorLocation() + FVector(0.f, 0.f, AV && AV->IsSub() ? 150.f : -20.f) - S.At;
				S.Vel = FMath::VInterpConstantTo(S.Vel.GetSafeNormal(), To.GetSafeNormal(), Dt, 1.5f).GetSafeNormal() * V;
			}
			// corre sott'acqua: fuori ricade, e il pelo del mare lo tiene giu'
			if (!bWet) { S.Vel.Z -= 1400.f * Dt; }
			else if (S.At.Z > Sea - 45.f && S.Vel.Z > 0.f) { S.Vel.Z = 0.f; S.Vel = S.Vel.GetSafeNormal() * V; }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { if (FMath::FRand() < Dt * 22.f) { FX->Smoke(S.At, 1, 30.f, Foam, 1.3f, 70.f); } }
		}
		const FVector D = S.Vel.GetSafeNormal();
		float Len = S.Vel.Size() * Dt;
		bool bBoom = S.Age > (S.bCharge ? 7.f : 9.f) || (S.bCharge && S.WetT > 3.2f);
		AEyeVehicle* Direct = nullptr;
		if (W)
		{
			FIntVector V; FVector H, N; float Hd = 0.f;
			if (W->Raycast(S.At, D, Len + 20.f, V, H, N, Hd)) { Len = FMath::Max(0.f, Hd - 10.f); bBoom = true; }
		}
		float VD = 0.f;
		if (S.Age > 0.15f || !S.bCharge) { if (AEyeVehicle* V = RayHit(this, S.At, D, Len + 60.f, VD, S.bCharge && S.Age > 1.f ? nullptr : this)) { Direct = V; Len = FMath::Min(Len, VD); bBoom = true; } }
		S.At += D * Len;
		if (S.bCharge && S.bWet)
		{
			for (TActorIterator<AEyeVehicle> It(GetWorld()); It && !bBoom; ++It) { if (*It != this && It->IsSub() && !It->IsWrecked() && FVector::Dist(It->Pos + FVector(0.f, 0.f, 150.f), S.At) < 420.f) { bBoom = true; Direct = *It; } }
		}
		for (TActorIterator<AEyeBeast> It(GetWorld()); It && !bBoom; ++It) { if (!It->IsDead() && FVector::Dist(It->GetActorLocation(), S.At) < 420.f) { bBoom = true; } }
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It && !bBoom && !S.bCharge; ++It) { if (!It->IsDead() && !It->IsAlly() && FVector::Dist(It->GetCenter(), S.At) < 130.f) { bBoom = true; } }
		if (S.C.IsValid()) { S.C->SetWorldLocationAndRotation(S.At, S.bCharge ? FRotator(S.Age * 160.f, Yaw, 0.f) : S.Vel.Rotation()); }
		if (!bBoom) { continue; }
		const FSeaShot Done = S;
		if (S.C.IsValid()) { S.C->DestroyComponent(); }
		Shots.RemoveAt(i);
		if (Done.bWet || Done.At.Z < Sea + 150.f) { Geyser(this, Done.At, Sea, Done.bCharge ? 1.2f : 1.f); }
		if (!Done.bReal || !W) { continue; }
		AActor* Who = Done.Who.Get();
		EyeImpact::FScope Blow(EyeImpact::VehicleHit(MechFaction, EyeImpact::Blast), 1.3f, D);
		if (Direct && Direct != this)
		{
			FHitResult H; H.ImpactPoint = H.Location = Done.At;
			const float Dm = Who == this ? 90.f : (Done.bCharge ? 420.f : 480.f);
			Direct->TakeDamage(Dm, FPointDamageEvent(Dm, H, D, nullptr), Who ? Who->GetInstigatorController() : nullptr, Who);
		}
		W->Detonate(Done.At, Done.bCharge ? 360.f : 300.f, Who == this ? 40.f : 170.f, Who ? Who : this);
	}
}

/** I colpi di chi guida da un altro computer (FollowNet). */
void AEyeVehicle::FollowShots()
{
	if (!Turret || !Body) { SeenShots = Net.Shots; SeenShots2 = Net.Shots2; return; }
	const FVector Dir = Turret->GetForwardVector();
	if (Net.Shots != SeenShots)
	{
		SeenShots = Net.Shots;
		ShotAt[0] = GetWorld()->GetTimeSeconds();
		if (IsSub()) { RocketSide = !RocketSide; Launch(SeaMuzzle(RocketSide), Dir * 3900.f, false, false, nullptr, nullptr); }
		else
		{
			GunBarrel = !GunBarrel;
			const FVector M = SeaMuzzle(GunBarrel);
			NavalGunFx(M, M + Dir * GunshipRay(M, Dir, 15000.f, (int32)MechFaction), false);
		}
	}
	if (Net.Shots2 != SeenShots2)
	{
		SeenShots2 = Net.Shots2;
		ShotAt[1] = GetWorld()->GetTimeSeconds();
		if (IsSub()) { const FVector From = SeaMuzzle(true); Launch(From, Dir * 2600.f, false, false, nullptr, SeaTarget(From, Dir, (int32)MechFaction)); }
		else { DropCharge(false, nullptr); }
	}
}

// ----------------------------------------------------------------------
// I PIRATI DEL MARE (chi ospita)
// ----------------------------------------------------------------------
/** Laggiu' si naviga? (acqua abbastanza fonda, niente blocchi per la larghezza dello scafo) */
bool AEyeVehicle::SeaFree(const FVector& At) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FIntVector V = AEyeVoxelWorld::ToVoxel(At);
	const float Sea = SeaZ();
	if (!W || W->GetGen().SampleNow(V.X, V.Y).Height * VoxelSize > Sea - 90.f) { return false; }
	const FVector Rt = FRotationMatrix(FRotator(0.f, (At - Pos).Rotation().Yaw, 0.f)).GetUnitAxis(EAxis::Y);
	for (const float Y : { -200.f, 0.f, 200.f })
	{
		const FVector Q = At + Rt * Y;
		for (const float Z : { -40.f, 30.f, 110.f }) { if (W->IsGeneratedAt(Q) && W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Q.X, Q.Y, Sea + Z)))) { return false; } }
	}
	return true;
}

void AEyeVehicle::ThinkPirate(float Dt, float& Thr, float& St, FVector& Aim)
{
	const int32 Men = CrewAlive();
	if (Men == 0 || !HasAuthority()) { return; }
	const bool bHelm = GunPart(Crew[0]), bGunner = GunPart(Crew[1]);
	if ((PirateThink -= Dt) <= 0.f)
	{
		PirateThink = 0.3f;
		// chi c'e' in mare qui attorno (chi nuota sott'acqua non lo vedono; il sottomarino lo sentono)
		Prey = nullptr;
		float BestD = 26000.f;
		TArray<AEyeSurvivor*> Ps;
		EyeNet::Survivors(this, Ps);
		for (AEyeSurvivor* S : Ps)
		{
			if (!S || S->IsDead()) { continue; }
			const AEyeVehicle* On = S->GetDriving() ? S->GetDriving() : S->GetPassengerOf();
			const FVector At = S->GetActorLocation();
			if (At.Z > SeaZ() + 6000.f || (!On && At.Z < SeaZ() - 190.f)) { continue; }
			const float D = FVector::Dist2D(At, Pos);
			if (D < BestD) { BestD = D; Prey = S; }
		}
		// dove andare: attorno alla preda, o in giro vicino a casa
		FVector Goal;
		if (AEyeSurvivor* S = Prey.Get())
		{
			const FVector To = (S->GetActorLocation() - Pos).GetSafeNormal2D();
			const FVector Tan = FVector(-To.Y, To.X, 0.f) * (GetUniqueID() & 1 ? 1.f : -1.f);
			const float D = FVector::Dist2D(S->GetActorLocation(), Pos);
			Goal = Pos + (D > 4200.f ? To : (D < 2200.f ? Tan * 0.8f - To * 0.7f : Tan + To * 0.15f)) * 2000.f;
		}
		else
		{
			const float A = GetWorld()->GetTimeSeconds() * 0.12f + (GetUniqueID() % 7);
			Goal = SeaHome + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * 3500.f;
		}
		// il timone: la direzione libera piu' vicina a quella voluta
		const float WantYaw = (Goal - Pos).Rotation().Yaw;
		float Best = 1e9f;
		PirateYaw = Yaw + 180.f; bPirateStuck = true;
		for (int32 k = -6; k <= 6; ++k)
		{
			const FVector Dr = FRotator(0.f, Yaw + k * 28.f, 0.f).Vector();
			int32 Free = 0;
			while (Free < 4 && SeaFree(Pos + Dr * (600.f + 400.f * Free))) { ++Free; }
			if (Free == 0) { continue; }
			const float C = (4 - Free) * 45.f + FMath::Abs(FRotator::NormalizeAxis(WantYaw - Yaw - k * 28.f)) + FMath::Abs(k) * 4.f;
			if (C < Best) { Best = C; PirateYaw = Yaw + k * 28.f; bPirateStuck = false; }
		}
	}
	if (bHelm && PirateBack > 0.f) { PirateBack -= Dt; Thr = -1.f; St = GetUniqueID() & 1 ? 1.f : -1.f; }   // incastrati: indietro girando
	else if (bHelm)
	{
		const float Turn = FRotator::NormalizeAxis(PirateYaw - Yaw);
		St = FMath::Clamp(Turn / 25.f, -1.f, 1.f);
		Thr = bPirateStuck ? -0.6f : (FMath::Abs(Turn) > 80.f ? 0.45f : (Prey.IsValid() ? 1.f : 0.4f));
		PirateStop = FMath::Abs(Speed) < 90.f ? PirateStop + Dt : 0.f;
		if (PirateStop > 1.6f) { PirateStop = 0.f; PirateBack = 1.8f; }
	}
	AEyeSurvivor* S = Prey.Get();
	if (!S || !Turret) { return; }
	const AEyeVehicle* On = S->GetDriving() ? S->GetDriving() : S->GetPassengerOf();
	const bool bDeep = On && On->IsSub() && On->GetDepth() > 40.f;
	const float D = FVector::Dist2D(S->GetActorLocation(), Pos);
	if (bDeep)
	{
		// sopra il sottomarino: giu' le bombe
		if (bHelm && D < 1500.f && RocketT <= 0.f) { NavalFire(true, FVector::ForwardVector, this); RocketT = 6.f; }
		return;
	}
	const FVector To = (On ? On->Pos + FVector(0.f, 0.f, On->IsSub() ? 250.f : 90.f) : S->GetActorLocation() + FVector(0.f, 0.f, 90.f)) - GetMuzzle();
	Aim = To.GetSafeNormal();
	if (!bGunner || !GunPart(1) || D > 13000.f) { return; }
	BurstT -= Dt;
	if (BurstT < -1.1f) { BurstT = FMath::FRandRange(1.6f, 2.6f); }   // una raffica di un secondo, poi ricarica
	if (BurstT < 0.f && Reload <= 0.f && FMath::Abs(FRotator::NormalizeAxis(TurretYaw + Yaw - Aim.Rotation().Yaw)) < 9.f)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		FIntVector V; FVector H, N; float Hd = 0.f;
		if (W && !W->Raycast(GetMuzzle(), Aim, To.Size() - 100.f, V, H, N, Hd)) { NavalFire(false, Aim, this); } else { Reload = 0.4f; }
	}
}

/** Un tratto di mare vicino a Near (fra MinR e MaxR), fondo almeno Depth e largo quanto uno scafo. bShore: con la riva a due passi. */
bool AEyeVehicle::FindSea(const UObject* Ctx, const FVector& Near, float MinR, float MaxR, float Depth, bool bShore, FVector& Out, float& OutYaw)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!W) { return false; }
	const float Sea = WaterLevel * VoxelSize - 12.f + EyePlanetRules::Tide(Ctx, PlanetAtWorld(Near.X)), Low = WaterLevel * VoxelSize - 110.f;   // fondo anche con la bassa marea
	auto Bed = [&](const FVector& Q) { const FIntVector V = AEyeVoxelWorld::ToVoxel(Q); return W->GetGen().SampleNow(V.X, V.Y).Height * VoxelSize; };
	float BestD = 1e9f;
	for (int32 t = 0; t < 70; ++t)
	{
		const FVector C = FVector(Near.X, Near.Y, Sea) + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(MinR, MaxR);
		const float D = FVector::Dist2D(C, Near);
		if (D > BestD || PlanetAtWorld(C.X) != PlanetAtWorld(Near.X) || !W->IsGeneratedAt(C) || Bed(C) > Low - Depth) { continue; }
		float LandYaw = 0.f; bool bLand = false, bOk = true;
		for (int32 a = 0; a < 8 && bOk; ++a)
		{
			const FVector Dr = FRotator(0.f, a * 45.f, 0.f).Vector();
			for (const float R : { 300.f, 620.f })
			{
				const FVector Q = C + Dr * R;
				for (float Z = Sea - FMath::Min(Depth, 420.f); Z < Sea + 200.f && bOk; Z += 50.f) { bOk = W->IsGeneratedAt(Q) && !W->IsSolid(AEyeVoxelWorld::ToVoxel(FVector(Q.X, Q.Y, Z))); }
			}
			if (!bLand && (Bed(C + Dr * 1400.f) > Sea + 20.f || Bed(C + Dr * 2300.f) > Sea + 20.f)) { bLand = true; LandYaw = a * 45.f; }
		}
		if (!bOk || (bShore && !bLand)) { continue; }
		for (TActorIterator<AEyeVehicle> It(Ctx->GetWorld()); It && bOk; ++It) { bOk = FVector::Dist2D(It->GetActorLocation(), C) > It->HalfLen + 800.f; }
		if (!bOk) { continue; }
		BestD = D; Out = C; OutYaw = bLand ? LandYaw + 180.f : (Near - C).Rotation().Yaw;
	}
	return BestD < 1e8f;
}
