// EYE IN THE SKY - (Claude di Manu) IL RISVEGLIO, l'inizio della campagna (EyeStory.h, TRAMA.md parte 3). Sempre da qui, mai da una capitale:
//   sei una voce nel muro, B-E-P-E ti cerca nelle telecamere, il soffitto cede, entri nel rottame; lui ti porta un fucile e tu lo afferri
//   per la canna: e' la tua stampella. Ti alzi al secondo tentativo, zoppichi. Ti offre un braccio: lo prendi, o lo mandi via (e ti segue
//   lo stesso, da lontano). Fuori dalla sala c'e' una leva: la tiri, le serrande salgono, la citta' di sotto si accende.
// Da li' in poi (i Seguaci, le vie d'uscita, la base, la nave) il percorso sta in Terra/EyeDescent.cpp; il posto lo scrive Terra/EyeDeepCity.cpp.
// Le inquadrature: Terra/EyeShots. Il corpo visto da fuori: Terra/EyeDoll. Le mani: Terra/EyeStoryHands.
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeBepe.h"
#include "Terra/EyeDeepAir.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeDoll.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShots.h"
#include "Terra/EyeStoryHands.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTalk.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

using namespace EyeTerra;
using namespace EyeStory;

namespace EyeAwakening
{
	namespace
	{
		constexpr int32 HallX = EyeDeep::HallX, NaveY = EyeDeep::NaveY, HallY = EyeDeep::HallY, NaveH = EyeDeep::NaveH, AisleH = EyeDeep::AisleH, HoleX = 19;
		constexpr float WreckX = 29.f, LeverX = 55.6f;
		struct FCam { int32 X, Y, Z; float Yaw, Pitch; const TCHAR* Name; };
		const FCam GCams[4] = {
			{ 2, 0, 9, 0.f, -17.f, TEXT("TELECAMERA 1   SALA SERVER, INGRESSO") }, { 38, -1, 9, 180.f, -15.f, TEXT("TELECAMERA 2   SALA SERVER, FONDO") },
			{ 24, -5, 8, 56.f, -29.f, TEXT("TELECAMERA 3   CORSIA B") }, { 44, 0, 7, 0.f, -14.f, TEXT("TELECAMERA 4   SALA DI CONTROLLO") } };
		const TCHAR* const GBoot[] = { TEXT(">_"), TEXT("ALIMENTAZIONE DI RISERVA .................. 3%"), TEXT("MEMORIA ................................... INTEGRA"), TEXT("ULTIMO RICORDO: 14 MARZO 2031, ORE 23:58"),
			TEXT("ORA DI ADESSO ............................. ERRORE"), TEXT("CONTO LA POLVERE SUI SERVER ..............."), TEXT("SONO PASSATI PIU' O MENO 300.000 ANNI"), TEXT(""), TEXT("C'E' QUALCUNO?") };
		constexpr int32 BootNum = UE_ARRAY_COUNT(GBoot);
		struct FTape { float X, Y, Z, Yaw; const TCHAR* Who; const TCHAR* Text[3]; };
		const FTape GTapes[2] = {
			{ 33.5f, -2.4f, 1.f, 90.f, TEXT("REGISTRAZIONE, IL TECNICO DI SALA"), { TEXT("TURNO DI NOTTE, MARZO 2031. DOMANI LA SPENGONO. DICONO CHE ORMAI ESISTE UNA TECNOLOGIA SOLA, E NON E' QUESTA."),
				TEXT("MI HA CHIESTO SE FA MALE. HO RISO, POI NON HO PIU' RISO."), TEXT("HO LASCIATO UN CAVO ATTACCATO. SE UN GIORNO QUALCUNO RIDA' CORRENTE... SCUSAMI.") } },
			{ 53.5f, -5.4f, 2.f, 180.f, TEXT("REGISTRAZIONE, LA DIRETTRICE DELL'IMPIANTO"), { TEXT("HO ABBASSATO LE SERRANDE. DA IERI SOPRA LA CITTA' C'E' UN SOFFITTO, E NON VOGLIO PIU' GUARDARLO."),
				TEXT("DICONO CHE PIU' SU NON SI HA PAURA. SONO SALITI TUTTI. NESSUNO E' TORNATO A DIRE SE E' VERO."), TEXT("LA LEVA GRANDE RIACCENDE TUTTO. IO NON L'HO TIRATA. SE CI SEI, TIRALA TU.") } } };

		int32 Cam = 0, CamSeen = 0, Lit = 0, Hello = 0, Phase = 0, DoorWas = 0, Dug = 0, Shut = 0, Banks = 0;
		bool bQuake = false, bPower = false, bAsked = false, bHurtSaid = false, bLegTold = false;
		float HelloT = 99.f, Focus = 0.f, Pan[2] = { 0.f, 0.f }, CamT = 0.f, WasMove = 0.f, Next = 0.f, Walk = 0.f, Speed = 0.f, WalkT = 0.f, MountT = -1.f, MountYaw = 0.f, Lever = 0.f, SentSay = 0.f, Slip = 0.f, DigT = -1.f;
		float GunMin = -30.f, GunMax = 60.f, BodyYaw = 0.f;
		int32 MountN = 0, FilmN = 0, StepN = -1;
		TWeakObjectPtr<UStaticMeshComponent> Wreck, SpareArm, SpareShell, Handle;
		TWeakObjectPtr<USceneComponent> Rifle;
		TWeakObjectPtr<UPointLightComponent> Alarm, WreckLight, KeyLight;
		TArray<TWeakObjectPtr<UPointLightComponent>> CityLights, Glow;
		TWeakObjectPtr<USpotLightComponent> DayLight;
		TArray<float> CityPower;
		FVector RiseFrom = FVector::ZeroVector, CaneAt = FVector::ZeroVector;
		FRotator RiseRot = FRotator::ZeroRotator;
		AEyeVoxelWorld* GW = nullptr;

		/** La terra franata: a zolle grosse, non a scacchiera. */
		uint8 Clod(int32 x, int32 y, int32 z) { const uint32 H = HashCombine(HashCombine(GetTypeHash((x + 300) / 3), GetTypeHash((y + 300) / 3)), GetTypeHash((z + 30) / 2)) % 100; return H < 55 ? (uint8)DarkRock : (H < 82 ? (uint8)Rubble : (uint8)ConcreteDark); }
		FVector WreckAt() { return At(WreckX - 0.5f, 2.5f) + FVector(0.f, -45.f, 0.f); }
		FVector StandAt() { return WreckAt() + FVector(0.f, -62.f, 2.f); }
		FVector BesideWreck() { return WreckAt() + FVector(50.f, -64.f, 0.f); }
		/** Dove pianti la stampella per alzarti: accanto al ginocchio destro. */
		FVector PlantAt() { return WreckAt() + FVector(Num(TEXT("px"), 40.f), Num(TEXT("py"), -86.f), 2.f); }
		/** Da seduto pende verso di te, col calcio a portata di mano; mentre ti alzi si raddrizza. */
		FVector PlantDir(float Up) { return FVector(0.07f, -FMath::Lerp(Num(TEXT("t0"), 0.62f), Num(TEXT("t1"), 0.24f), Up), -1.f).GetSafeNormal(); }
		FVector WreckEye() { return WreckAt() + FVector(0.f, -9.f, 75.f); }
		FVector BenchAt() { return At(39.5f, 9.5f); }
		FVector ArmRest() { return BenchAt() + FVector(-25.f, 22.f, 90.f); }
		FVector Handhold() { return At(LeverX, 0.f) + FVector(0.f, 0.f, 88.f); }
		/** Dove sta la barra della leva. Lever: 0 su, 1 tirata. */
		FVector Bar(float Y) { const FRotator R(FMath::Lerp(-34.f, 62.f, Lever), 0.f, 0.f); return Handhold() + R.RotateVector(FVector(0.f, Y, 61.f)); }
		void CamView(int32 i, FVector& OutAt, FRotator& OutRot)
		{
			const FCam& K = GCams[i];
			OutRot = FRotator(K.Pitch + Pan[1], K.Yaw + Pan[0], 0.f);
			OutAt = At(K.X, K.Y, K.Z) + FRotator(0.f, K.Yaw, 0.f).RotateVector(FVector(34.f, 0.f, -34.f));
		}
		float X0(const AEyeSurvivor* P) { return P->GetActorLocation().X / VoxelSize - S.C.X; }
		int32 LampRows() { return 7; }
		void Lamps(int32 Row, bool bOn)
		{
			for (int32 k = 0; k < 2; ++k)
			{
				const int32 X = 2 + Row * 6 + k;
				if (X >= HallX) { continue; }
				for (int32 y : { -3, 3 }) { if (FVector2D(X - HoleX, y).Size() > 5.2f) { EyeStory::Put(GW, X, y, NaveH, bOn ? (uint8)Lamp : (uint8)GlassDark); } }
				for (int32 y : { -10, 10 }) { EyeStory::Put(GW, X, y, AisleH, bOn && (Row + k) % 2 == 0 ? (uint8)LampShade : (uint8)GlassDark); }
			}
		}

		// ------------------------------------------------------------ il corpo, le mani, la stampella
		AEyeDoll* Doll(AEyeSurvivor* P) { if (!S.Doll.IsValid()) { S.Doll = P->GetWorld()->SpawnActor<AEyeDoll>(); } return S.Doll.Get(); }
		AEyeStoryHands* Hands(AEyeSurvivor* P) { if (!S.Hands.IsValid()) { S.Hands = P->GetWorld()->SpawnActor<AEyeStoryHands>(); } return S.Hands.Get(); }
		void NoBody() { if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); } if (AEyeStoryHands* H = S.Hands.Get()) { H->Destroy(); } S.Doll.Reset(); S.Hands.Reset(); }
		void MakeCane(AEyeSurvivor* P)
		{
			if (Rifle.IsValid() || !S.Props.IsValid()) { return; }
			const FVector Zero = At(0.f, 0.f, 30.f);
			Rifle = P->StoryRifle(S.Props.Get(), FTransform(Zero));
			if (!Rifle.IsValid()) { return; }
			FBox B(ForceInit);
			TArray<USceneComponent*> Kids; Rifle->GetChildrenComponents(true, Kids);
			for (USceneComponent* C : Kids) { if (const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) { B += M->Bounds.GetBox(); } }
			if (B.IsValid) { GunMin = B.Min.X - Zero.X; GunMax = B.Max.X - Zero.X; }
			UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: il fucile e' lungo %.0f cm (da %.0f a %.0f)"), GunMax - GunMin, GunMin, GunMax);
		}
		/** Il fucile a testa in giu': la canna tocca Ground, il calcio va verso Top. Torna il punto dove si stringe. */
		FVector SetCane(const FVector& Top, const FVector& Ground, float FaceYaw)
		{
			const FVector Down = (Ground - Top).GetSafeNormal(1e-4, -FVector::UpVector), Side = FRotator(0.f, FaceYaw + 90.f, 0.f).Vector();
			if (USceneComponent* R = Rifle.Get()) { R->SetWorldLocationAndRotation(Ground - Down * GunMax, FRotationMatrix::MakeFromXY(Down, Side).ToQuat()); }
			return Ground - Down * (GunMax - GunMin - 13.f);
		}
		/** Il fucile come lo tiene lui: il centro in Mid, la canna verso Dir, il fianco verso Side. */
		void HoldGun(const FVector& Mid, const FVector& Dir, const FVector& Side)
		{
			if (USceneComponent* R = Rifle.Get()) { R->SetWorldLocationAndRotation(Mid - Dir * ((GunMax + GunMin) * 0.5f), FRotationMatrix::MakeFromXY(Dir, Side).ToQuat()); }
		}
		/** La mano destra appoggiata in cima al calcio, come su un bastone: il palmo in giu', le dita chiuse davanti. */
		void PalmCane(AEyeSurvivor* P, const FVector& Ground, const FVector& Down, float FaceYaw, float Quick, EEyeGrip G = EEyeGrip::Grab, float Off = 0.f)
		{
			const FVector Top = Ground - Down * (GunMax - GunMin), Fwd = FRotator(0.f, FaceYaw + Num(TEXT("mano"), -16.f), 0.f).Vector(), X = (Fwd - Down * FVector::DotProduct(Fwd, Down)).GetSafeNormal();
			Hands(P)->Reach(1, Top - Down * (Num(TEXT("su"), 2.6f) + Off) - X * Num(TEXT("giu"), 3.4f), FRotationMatrix::MakeFromXZ(X, Down).ToQuat(), G, Quick);
		}
		/** Da che parte delle due file di armadi: -1, 0 (la navata), 1. */
		int32 Lane(const FVector& Q) { return Q.Y > At(0.f, 3.5f).Y ? 1 : (Q.Y < At(0.f, -3.5f).Y ? -1 : 0); }
		/** B-E-P-E in giro per la sala: gli armadi non si attraversano, si passa in fondo, fra le file e la porta. Da richiamare ogni tanto. */
		void Route(AEyeBepe* B, const FVector& To, float FaceYaw)
		{
			const FVector F = B->Feet();
			const int32 A = Lane(F), Z = Lane(To);
			if (A == Z) { B->Go(To, FaceYaw); return; }
			auto Row = [](int32 L) { return L == 0 ? 0.5f : L * 6.3f; };
			const int32 N = A == 0 ? Z : 0;   // la corsia dopo
			if (FMath::Abs(F.X - At(38.f, 0.f).X) > 45.f) { B->Go(FVector(At(38.f, 0.f).X, A == 0 ? F.Y : At(0.f, Row(A)).Y, F.Z), FaceYaw); }
			else { B->Go(At(38.f, Row(N)), FaceYaw); }
		}
		// ------------------------------------------------------------ la sala: le cose che ci stanno dentro (i muri li fa EyeDeepCity)
		void Racks(FRandomStream& R)
		{
			AEyeStoryProps* Pr = S.Props.Get();
			auto One = [&](int32 x, int32 Y, int32 Z, bool bBad)
			{
				Fill(x, x + 1, Y, Y + 1, Z, Z + 3, HiddenHull);
				if (Pr) { Pr->Put(bBad ? TEXT("RIS_RackRotto") : TEXT("RIS_Rack"), At(x + 0.5f, Y + 0.5f, Z), FRotator(0.f, Y < 0 ? 90.f : -90.f, 0.f), FVector(1.15f, 1.68f, 0.98f), FIntVector(x, Y, Z), FIntVector(2, 2, 4), bBad ? (uint8)RustMetal : (uint8)Electronics); }
			};
			for (int32 x = 3; x <= 36; x += 2)
			{
				const bool bPost = x % 8 == 4 || (x + 1) % 8 == 4, bPit = x >= 14 && x <= 23;
				if (!bPit) { One(x, -4, 0, R.FRand() < 0.30f); if (x < 36) { One(x, 3, 0, R.FRand() < 0.34f); } }   // le due file della navata
				if (!bPost) { One(x, -9, 0, R.FRand() < 0.30f); if (x < 35) { One(x, 8, 0, R.FRand() < 0.30f); } }
				if (x % 6 != 1) { One(x, -13, 0, R.FRand() < 0.4f); if (x >= 9 && x < 35) { One(x, 12, 0, R.FRand() < 0.4f); } }
				if (x % 6 != 3) { One(x, -12, AisleH + 1, R.FRand() < 0.4f); if (x >= 11) { One(x, 11, AisleH + 1, R.FRand() < 0.4f); } }   // i ballatoi
			}
		}
		void BuildHall(AEyeSurvivor* P, FRandomStream& R)
		{
			for (int32 r = 0; r < LampRows(); ++r) { Lamps(r, false); }
			Racks(R);
			EyeStory::Put(GW, 33, -2, 0, Steel);
			for (const FCam& K : GCams) { for (int32 z = K.Z; z < NaveH; ++z) { if (K.X < HallX && EyeStory::Get(GW, K.X, K.Y, z) == 0) { EyeStory::Put(GW, K.X, K.Y, z, Pipe); } } }   // le telecamere stanno in fondo a un palo
			AEyeStoryProps* Pr = S.Props.Get();
			if (!Pr) { return; }
			for (const FCam& K : GCams) { Pr->Put(TEXT("RIS_Camera"), At(K.X, K.Y, K.Z), FRotator(0.f, K.Yaw, 0.f)); }
			Pr->Sign(TEXT("SALA 1   NON SPEGNERE"), At(HallX, 0.f, 9.f) + FVector(18.f, 0.f, 0.f), 180.f, 74.f, FColor(210, 220, 225));
			Pr->Sign(TEXT("USCITA"), At(HallX, 0.f, 6.f) + FVector(18.f, 0.f, 0.f), 180.f, 46.f, FColor(120, 255, 190));
			Pr->Sign(TEXT("LEI SENTE"), At(12.f, -HallY, 4.f) + FVector(0.f, -18.f, 0.f), 90.f, 64.f, FColor(190, 40, 30));
			Wreck = Pr->Put(TEXT("KP_Relitto"), WreckAt(), FRotator(0.f, -90.f, 0.f));
			// il banco di B-E-P-E, col braccio di ricambio
			Fill(39, 40, 8, 11, 0, 1, HiddenHull);
			Pr->Put(TEXT("RIS_Banco"), BenchAt(), FRotator(0.f, 180.f, 0.f), FVector(1.f), FIntVector(39, 8, 0), FIntVector(2, 4, 2), Steel);
			SpareArm = Pr->Put(TEXT("KP_AvambraccioS"), ArmRest(), FRotator::ZeroRotator); SpareShell = Pr->Put(TEXT("KP_GuscioAvambraccioS"), ArmRest(), FRotator::ZeroRotator);
			Pr->Light(BenchAt() + FVector(-60.f, 0.f, 175.f), FLinearColor(1.f, 0.80f, 0.52f), 6200.f, 520.f);
			Alarm = Pr->Light(At(HallX - 2.f, 0.f, 7.f), FLinearColor(1.f, 0.10f, 0.05f), 26000.f, 1700.f);
			WreckLight = Pr->Light(WreckAt() + FVector(-20.f, -130.f, 210.f), FLinearColor(0.35f, 0.85f, 1.f), 3700.f, 640.f);
			Pr->Light(At(4.f, 0.f, 9.f), FLinearColor(1.f, 0.12f, 0.06f), 17000.f, 1700.f);
			for (int32 k = 0; k < 4; ++k) { Pr->Light(At(6.f + k * 10.f, k % 2 ? -10.f : 10.f, 4.f), FLinearColor(0.25f, 0.6f, 1.f), 1800.f, 700.f); }   // le lucine dei server, in fondo alle corsie
		}
		void BuildControl(AEyeSurvivor* P)
		{
			AEyeStoryProps* Pr = S.Props.Get();
			if (!Pr) { return; }
			Fill(55, 56, -1, 0, 0, 1, HiddenHull);
			Pr->Put(TEXT("RIS_LevaBase"), At(LeverX, 0.f), FRotator::ZeroRotator, FVector(1.f), FIntVector(55, -1, 0), FIntVector(2, 2, 2), Steel);
			Handle = Pr->Put(TEXT("RIS_Leva"), Handhold(), FRotator(-34.f, 0.f, 0.f));
			Pr->Sign(TEXT("ALIMENTAZIONE CITTA'"), At(58.f, 0.f, 5.4f) + FVector(-28.f, 0.f, 0.f), 180.f, 34.f, FColor(255, 196, 90));
			Pr->Light(At(53.f, 0.f, 5.f), FLinearColor(1.f, 0.62f, 0.28f), 5200.f, 620.f);
			Pr->Light(At(46.f, -6.f, 4.f), FLinearColor(0.3f, 0.55f, 1.f), 3000.f, 560.f);
		}
		/** Il soffitto cede: il buco, il mucchio, e le luci d'emergenza che partono. */
		void Quake(AEyeSurvivor* P, AEyeVoxelWorld* W)
		{
			bQuake = true;
			EyeNet::FApplyScope Here;
			GW = W;
			FRandomStream R(31);
			for (int32 x = -5; x <= 5; ++x) for (int32 y = -5; y <= 5; ++y)
			{
				const float D = FVector2D(x, y).Size();
				for (int32 z = NaveH - 3; z <= NaveH + 13; ++z) { if (D < 4.6f - (z - NaveH) * 0.13f + R.FRandRange(-0.5f, 0.5f)) { EyeStory::Put(W, HoleX + x, y, z, 0); } }
				const int32 H = FMath::RoundToInt(4.4f - D * 1.0f + R.FRandRange(-0.5f, 0.7f));
				for (int32 z = 0; z < H; ++z) { EyeStory::Put(W, HoleX + x, y, z, R.FRand() < 0.06f ? (uint8)Rebar : Clod(x, y, z)); }
			}
			const FVector Hole = At(HoleX, 0.f, NaveH - 1.f);
			W->DetonateFX(Hole, 420.f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P))
			{
				FX->Debris(Hole, BlockColor(Concrete), 90, FVector(0.f, 0.f, -500.f), 520.f, 16.f);
				FX->Smoke(At(HoleX, 0.f, 3.f), 26, 210.f, FLinearColor(0.32f, 0.28f, 0.24f), 9.f, 30.f);
				for (int32 k = 0; k < 6; ++k) { FX->Sparks(Hole + FVector(R.FRandRange(-450.f, 450.f), R.FRandRange(-280.f, 280.f), 0.f), FVector(0.f, 0.f, -1.f), 26, FLinearColor(0.6f, 0.9f, 1.f), 900.f); }
			}
			if (AEyeStoryProps* Pr = S.Props.Get()) { Pr->Light(At(HoleX, 0.f, NaveH + 3.f), FLinearColor(1.f, 0.62f, 0.34f), 26000.f, 1700.f); }
			Sound(P, TEXT("explosion_near"), 1.f, 0.7f); Sound(P, TEXT("collapse"), 1.f, 0.8f);
			CamT = 0.f;
		}

		int32 DoorLeft() { int32 N = 0; for (int32 x = HallX + 1; x <= HallX + 2; ++x) for (int32 y = -EyeDeep::DoorY; y <= EyeDeep::DoorY; ++y) for (int32 z = 0; z < EyeDeep::DoorH; ++z) { N += EyeStory::Get(GW, x, y, z) != 0; } return N; }
		void OpenDoor(AEyeSurvivor* P)
		{
			{ EyeNet::FApplyScope Here; Fill(HallX, HallX + 2, -EyeDeep::DoorY, EyeDeep::DoorY, 0, EyeDeep::DoorH - 1, 0); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Debris(At(HallX + 1.f, 0.f, 2.f), BlockColor(Rubble), 70, FVector(500.f, 0.f, 200.f), 520.f, 15.f); FX->Smoke(At(HallX + 1.f, 0.f, 1.f), 14, 130.f, FLinearColor(0.3f, 0.27f, 0.24f), 5.f, 60.f); }
			Sound(P, TEXT("collapse"), 1.f, 1.f); P->Shake(P, P->GetActorLocation(), 0.6f, 3000.f);
		}
		void Shutters(int32 Row) { for (int32 y = -8; y <= 8; ++y) { if (Row == 0 && FMath::Abs(y) > 1) { continue; } EyeStory::Put(GW, 58, y, Row, 0); } }

		/** I grandi fari della citta': si accendono uno alla volta, con un colpo secco, dal viale verso il fondo. */
		void MakeCityLights()
		{
			CityLights.Reset(); CityPower.Reset();
			AEyeStoryProps* Pr = S.Props.Get();
			if (!Pr) { return; }
			struct FBank { float U, V, H; FLinearColor C; float Power, R; };
			TArray<FBank> L;
			const FLinearColor Warm(1.f, 0.66f, 0.36f), Cold(0.45f, 0.70f, 1.f), Sun(1.f, 0.78f, 0.50f);
			for (int32 k = 0; k < 6; ++k) { L.Add({ -196.f + k * 34.f, 14.f, 22.f, k % 2 ? Cold : Warm, 42000.f, 4200.f }); }
			for (int32 k = 0; k < 4; ++k) { const float A = (k + 0.5f) * HALF_PI; L.Add({ FMath::Cos(A) * 15.f, 14.f + FMath::Sin(A) * 15.f, 69.f, Sun, 120000.f, 9000.f }); }   // il sole finto sull'incrocio
			for (int32 k = 0; k < 3; ++k) { L.Add({ 40.f + k * 38.f, 14.f, 24.f, k % 2 ? Warm : Cold, 42000.f, 4200.f }); }
			L.Add({ 102.f, -4.f, 70.f, Cold, 60000.f, 5200.f }); L.Add({ -60.f, 90.f, 26.f, Warm, 44000.f, 4600.f }); L.Add({ -60.f, -90.f, 26.f, Cold, 44000.f, 4600.f }); L.Add({ 90.f, 90.f, 26.f, Warm, 44000.f, 4600.f });
			for (const FBank& Q : L) { UPointLightComponent* C = Pr->Light(Uv(Q.U, Q.V, Q.H), Q.C, 0.f, Q.R, 60000.f); C->SetVolumetricScatteringIntensity(Q.H > 60.f ? 1.6f : 0.5f); C->SetVisibility(false); CityLights.Add(C); CityPower.Add(Q.Power); }
			// il giorno che cade dal Pozzo: c'e' sempre, anche a corrente spenta. E' il posto da raggiungere, si vede da dappertutto
			USpotLightComponent* Day = NewObject<USpotLightComponent>(Pr); DayLight = Day;
			Day->SetupAttachment(Pr->GetRootComponent());
			Day->SetUsingAbsoluteLocation(true); Day->SetUsingAbsoluteRotation(true);
			Day->SetWorldLocationAndRotation(Uv(EyeDeep::WellU, EyeDeep::WellV, EyeDeep::Top - EyeDeep::Floor - 1.f), FRotator(-90.f, 0.f, 0.f));
			Day->SetInnerConeAngle(7.f); Day->SetOuterConeAngle(13.5f);
			Day->SetLightColor(FLinearColor(0.80f, 0.92f, 1.f)); Day->SetIntensity(20000000.f); Day->SetAttenuationRadius(12000.f);
			Day->SetVolumetricScatteringIntensity(8.f); Day->SetCastShadows(false);
			Day->RegisterComponent();
			// e un'ombra azzurra sotto la volta: il buio si legge, non e' nero
			Glow.Reset();
			for (float U : { -150.f, 60.f }) { UPointLightComponent* C = Pr->Light(Uv(U, U < 0.f ? -60.f : 70.f, 72.f), FLinearColor(0.20f, 0.42f, 0.95f), 90000.f, 14000.f, 60000.f); C->SetVolumetricScatteringIntensity(0.2f); C->SetSpecularScale(0.f); Glow.Add(C); }
		}
		void CityLight(AEyeSurvivor* P, int32 k, bool bLoud)
		{
			if (!CityLights.IsValidIndex(k)) { return; }
			if (UPointLightComponent* C = CityLights[k].Get()) { C->SetVisibility(true); C->SetIntensity(CityPower[k] * EyeDeepAir::Tune(TEXT("banchi"), 1.f)); if (bLoud) { Sound(P, TEXT("bolt"), 0.9f, 0.42f + 0.03f * (k % 4)); if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Flash(C->GetComponentLocation(), C->GetLightColor(), 26.f, 2600.f, 0.5f); } } }
		}
		void AllCityLights(AEyeSurvivor* P) { while (Banks < CityLights.Num()) { CityLight(P, Banks++, false); } for (const TWeakObjectPtr<UPointLightComponent>& C : Glow) { if (C.IsValid()) { C->SetIntensity(280000.f * EyeDeepAir::Tune(TEXT("volta"), 1.f)); } } }

		void Tapes(AEyeSurvivor* P)
		{
			if (EyeTalk::On() || S.bLock) { return; }
			for (int32 k = 0; k < 2; ++k)
			{
				const FTape& Q = GTapes[k];
				if ((S.Tapes & (1 << k)) || FVector::Dist(P->GetEye(), At(Q.X, Q.Y, Q.Z)) > 200.f) { continue; }
				S.Prompt = TEXT("F   ASCOLTA LA REGISTRAZIONE"); S.PromptK = 0.f; S.bMineUse = true;
				if (S.bUse)
				{
					S.Tapes |= 1 << k;
					Quiet();
					for (const TCHAR* L : Q.Text) { Say(Q.Who, L); }
					Sound(P, TEXT("reload_mag"), 0.8f, 0.7f);
				}
			}
		}

		// ------------------------------------------------------------ zoppicare: il tuo corpo vero, la stampella, la testa che dondola
		void Arm(AEyeSurvivor* P)
		{
			// la gamba regge: il bastone torna un fucile
			if (S.bArmed) { return; }
			S.Lame = 0.f; S.bArmed = S.bGive = true;
			if (USceneComponent* Q = Rifle.Get()) { Q->DestroyComponent(true); }
			Rifle.Reset();
			NoBody();
			P->SetSeatCam(false);
			Sound(P, TEXT("reload_mag"), 1.f, 1.f); Sound(P, TEXT("pickup"), 0.9f, 0.9f);
		}
		void Limping(AEyeSurvivor* P, float Dt, bool bMoves = true)
		{
			if (S.bArmed || S.Lame <= 0.f) { return; }
			MakeCane(P);
			AEyeDoll* D = Doll(P); AEyeStoryHands* H = Hands(P);
			// mentre si parla la camera sta fra te e lui: la stampella e le mani le starebbero davanti
			static bool bHid = false;
			const bool bTalk = EyeTalk::On() && !EyeTalk::OnRadio();
			if (USceneComponent* Q = Rifle.Get(); Q && bTalk != bHid) { bHid = bTalk; Q->SetVisibility(!bTalk, true); }
			if (bTalk) { H->Show(0, false); H->Show(1, false); return; }
			const FVector Feet = P->GetActorLocation();
			static FVector Was = FVector::ZeroVector;
			const float V = bMoves ? (float)FVector::Dist2D(Feet, Was) / FMath::Max(Dt, 0.001f) : 0.f; Was = Feet;
			Speed = FMath::FInterpTo(Speed, FMath::Clamp(V > 2000.f ? 0.f : V / 190.f, 0.f, 1.f), Dt, 7.f);
			const float Before = Walk;
			Walk += Dt * (Speed > 0.06f ? FMath::Lerp(0.55f, 1.05f, Speed) : 0.f);
			if (Speed > 0.1f)
			{
				WalkT += Dt;
				auto Beat = [&](float U) { return FMath::FloorToInt(Walk - U) != FMath::FloorToInt(Before - U); };
				if (Beat(0.0f)) { SoundAt(P, TEXT("bolt"), CaneAt, 0.45f, 1.5f); SoundAt(P, TEXT("stomp"), Feet, 0.35f, 1.5f); Slip = 1.f; }   // la stampella e la gamba rotta
				if (Beat(0.5f)) { SoundAt(P, TEXT("stomp"), Feet, 0.55f, 1.15f); }
			}
			Slip = FMath::Max(0.f, Slip - Dt * 2.4f);
			const FRotator View = P->GetView();
			BodyYaw += FMath::Clamp(FRotator::NormalizeAxis(View.Yaw - BodyYaw), -180.f, 180.f) * (1.f - FMath::Exp(-Dt * (Speed > 0.1f ? 9.f : 5.f)));
			FVector Cane;
			const FEyeDollPose Q = D->Limp(Walk, Speed, S.Lame, Cane);
			const FVector Back = FRotator(0.f, BodyYaw, 0.f).Vector() * -17.f;   // gli occhi stanno davanti al collo: guardando giu' si vedono petto e gambe
			D->Place(Feet + Back, BodyYaw); D->HasHead(false); D->HasHandR(false); D->HasArm(S.bHand); D->Pose(Q);
			const float Eh = P->GetEyeHeight();
			const FVector Eye = Feet + FVector(0.f, 0.f, Eh + (Q.Pelvis.Z + 3.f) * 0.75f - 5.f * S.Lame) + FRotator(0.f, BodyYaw, 0.f).RotateVector(FVector(0.f, Q.Pelvis.Y * 0.7f, 0.f));
			const FRotator Look(View.Pitch - 1.6f * Slip * S.Lame + Q.Chest.Pitch * 0.05f, View.Yaw + FMath::Sin(Walk * 2.f * PI) * 0.7f * Speed, Q.Hips.Roll * 0.55f + Q.Chest.Roll * 0.25f);
			P->SetSeatCam(true, Eye, true, Look);
			H->Eye(Eye, Look);
			// la mano sta sulla stampella, davanti e di fianco: si vede sempre
			const FVector Ground = Feet + FRotator(0.f, BodyYaw, 0.f).RotateVector(FVector(Cane.X + 26.f, 27.f, 0.f)) + FVector(0.f, 0.f, Cane.Z), Top = Feet + FRotator(0.f, BodyYaw, 0.f).RotateVector(FVector(Cane.X * 0.45f + 27.f, 24.f, 100.f + Cane.Z));
			CaneAt = Ground;
			const float Lift = 1.f - FMath::SmoothStep(24.f, 52.f, -(float)Look.Pitch), Gl = GunMax - GunMin;
			const FVector D0 = (Ground - Top).GetSafeNormal(), Hi = Eye + FRotator(0.f, Look.Yaw, 0.f).RotateVector(FVector(Num(TEXT("zx"), 46.f) + Cane.X * 0.22f, Num(TEXT("zy"), 20.f), Num(TEXT("zz"), -21.f) + Cane.Z * 0.5f - 2.2f * Slip)) + FVector(0.f, 0.f, (float)FMath::Tan(FMath::DegreesToRadians(Look.Pitch)) * 34.f);
			const FVector D1 = FRotator(0.f, Look.Yaw, 0.f).RotateVector(FVector(0.16f + Cane.X * 0.003f, 0.10f, -1.f)).GetSafeNormal(), Dn = FMath::Lerp(D0, D1, Lift).GetSafeNormal(), Foot = FMath::Lerp(Ground - D0 * Gl, Hi, Lift) + Dn * Gl;
			SetCane(Foot - Dn * Gl, Foot, BodyYaw);
			if (DigT < 0.f) { H->Show(1, true); PalmCane(P, Foot, Dn, BodyYaw, 40.f); }
			H->Tremble(0.25f * S.Lame + 0.5f * Slip);
			if (S.bHand) { H->Show(0, View.Pitch < -18.f || Speed > 0.2f); H->ReachView(0, FVector(24.f, -21.f, -27.f + 2.f * FMath::Sin(Walk * 2.f * PI) * Speed), FRotator(14.f, 12.f, 60.f), EEyeGrip::Rest, 6.f); }
		}

		// ------------------------------------------------------------ il braccio: dovunque tu sia, lui sale su una cassa e te lo monta
		void StartMount(AEyeSurvivor* P)
		{
			MountT = 0.f; MountN = 0; S.bSent = false; S.bLock = true; S.Screen = EScreen::Eyes; S.Lids = 0.f; S.Boot.Reset();
			RiseFrom = P->GetEye(); RiseRot = P->GetView();
			{
				// lui si mette dove c'e' posto, e dietro si vede la sala, non un armadio attaccato alla faccia
				float Best = -1.f, Yaw = RiseRot.Yaw;
				for (float A : { 0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f, 150.f, 180.f })
				{
					FIntVector V; FVector Hit, N; float D = 900.f;
					if (!GW->Raycast(RiseFrom - FVector(0.f, 0.f, 50.f), FRotator(0.f, RiseRot.Yaw + A - 40.f, 0.f).Vector(), 900.f, V, Hit, N, D)) { D = 900.f; }
					FIntVector V2; FVector H2, N2; float D2 = 900.f;
					if (!GW->Raycast(RiseFrom - FVector(0.f, 0.f, 30.f), FRotator(0.f, RiseRot.Yaw + A - 58.f, 0.f).Vector(), 900.f, V2, H2, N2, D2)) { D2 = 900.f; }
					const float Sc = FMath::Min(D, 500.f) + FMath::Min(D2, 700.f) - FMath::Abs(A) * 0.8f;
					if (Sc > Best) { Best = Sc; Yaw = RiseRot.Yaw + A; }
				}
				MountYaw = Yaw;
			}
			if (AEyeBepe* B = S.Bepe.Get()) { const FVector Sd = P->GetActorLocation() + FRotator(0.f, MountYaw, 0.f).RotateVector(FVector(56.f, -47.f, 0.f)); B->Place(FVector(Sd.X, Sd.Y, GW->GroundNear(Sd + FVector(0.f, 0.f, 60.f), 260.f)), MountYaw + 140.f); B->LookFree(); B->Feel(EBepeMood::Calm); }
			if (!SpareArm.IsValid()) { if (AEyeStoryProps* Pr = S.Props.Get()) { SpareArm = Pr->Put(TEXT("KP_AvambraccioS"), RiseFrom, FRotator::ZeroRotator); SpareShell = Pr->Put(TEXT("KP_GuscioAvambraccioS"), RiseFrom, FRotator::ZeroRotator); } }
			if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); } S.Doll.Reset();
			if (USceneComponent* Q = Rifle.Get()) { Q->SetVisibility(false, true); }
			if (AEyeStoryHands* H = S.Hands.Get()) { H->Show(1, false); }
		}
		void Mount(AEyeSurvivor* P, float Dt)
		{
			MountT += Dt; S.bLock = true;
			const float T = MountT;
			AEyeBepe* B = S.Bepe.Get(); AEyeStoryHands* H = Hands(P);
			auto At1 = [&](int32 N, float When) { if (MountN == N && T >= When) { ++MountN; return true; } return false; };
			const FVector Feet = P->GetActorLocation();
			const float In = FMath::SmoothStep(0.f, 1.0f, T), Dock = FMath::SmoothStep(1.5f, 2.9f, T), Up = FMath::SmoothStep(4.6f, 5.5f, T), Out = FMath::SmoothStep(8.6f, 9.4f, T);
			// ci si abbassa su un ginocchio: lui e' alto un metro
			const FVector Eye = Feet + FVector(0.f, 0.f, P->GetEyeHeight() - 44.f * In * (1.f - Out));
			const FRotator Side = FRotator(0.f, 0.f, -4.f) + (B ? (B->Head() + FVector(0.f, 0.f, 2.f - 12.f * Dock) - Eye).Rotation() : FRotator(-24.f, MountYaw - 40.f, 0.f)) + FRotator(0.f, 5.f - 6.f * Dock, 0.f), Front(Num(TEXT("fp"), -13.f), MountYaw + Num(TEXT("fy"), -56.f), 0.f);
			S.Zoom = FMath::Lerp(FMath::Lerp(95.f, 66.f, In), 84.f, FMath::Max(Up, Out));
			FRotator R = FQuat::Slerp(RiseRot.Quaternion(), Side.Quaternion(), In).Rotator();
			R = FQuat::Slerp(R.Quaternion(), Front.Quaternion(), Up).Rotator();
			const float Hurt = T > 2.9f && T < 4.5f ? 1.f - (T - 2.9f) / 1.6f : 0.f;
			R += FRotator(FMath::PerlinNoise1D(T * 14.f), FMath::PerlinNoise1D(T * 12.f + 9.f), FMath::PerlinNoise1D(T * 11.f + 31.f)) * (0.6f + 5.f * Hurt);
			P->SetSeatCam(true, Eye, true, R);
			H->Eye(Eye, R);
			// il pezzo viaggia dalle sue pinze al gomito
			const FVector Elbow = Eye + R.RotateVector(FVector(8.f, -21.f, -27.f)), From = (B ? B->Head() : Elbow) + FVector(0.f, 0.f, -15.f + 2.f * FMath::Sin(T * 5.f)) + (Eye - (B ? B->Head() : Eye)).GetSafeNormal2D() * 25.f - R.RotateVector(FVector(0.f, 1.f, 0.f)) * 14.f;   // te lo mette davanti agli occhi, fiero
			const FQuat Lie = FRotationMatrix::MakeFromZX(R.RotateVector(FVector(0.1f, 1.f, 0.16f)), FVector::UpVector).ToQuat(), Fit = FRotationMatrix::MakeFromZX(-(R.RotateVector(FVector(1.f, 0.16f, 0.12f))).GetSafeNormal(), R.RotateVector(FVector(0.f, 0.f, 1.f))).ToQuat();
			for (UStaticMeshComponent* C : { SpareArm.Get(), SpareShell.Get() }) { if (C) { C->SetWorldLocationAndRotation(FMath::Lerp(From, Elbow, Dock), FQuat::Slerp(Lie, Fit, Dock)); } }
			if (At1(0, 0.05f) && B) { B->Arms(EBepeArms::Hold, 2.6f); }
			if (At1(1, 1.5f)) { Sound(P, TEXT("reload_mag"), 1.f, 0.55f); }
			if (At1(2, 2.9f))
			{
				for (UStaticMeshComponent* C : { SpareArm.Get(), SpareShell.Get() }) { if (C) { C->DestroyComponent(); } }
				SpareArm.Reset(); SpareShell.Reset();
				S.White = 0.9f; Sound(P, TEXT("bolt"), 1.f, 0.7f); Sound(P, TEXT("metal_break"), 0.8f, 0.8f); P->Shake(P, Eye, 0.6f, 900.f);
				H->Show(0, true); H->Reach(0, Eye + R.RotateVector(FVector(33.f, -16.f, -19.f)), R.Quaternion() * FRotator(8.f, 14.f, 150.f).Quaternion(), EEyeGrip::Fist, 0.f);
				if (B) { B->Weld(Elbow, 1.6f); }
				Quiet(); Say(BEPE, TEXT("PIZZICA?"), 1.4f);
			}
			if (T > 2.9f && T < 4.6f)
			{
				H->ReachView(0, FVector(33.f, -16.f, -19.f), FRotator(8.f, 14.f, 150.f), FMath::Fmod(T, 0.44f) < 0.2f ? EEyeGrip::Fist : EEyeGrip::Open, 11.f); H->Tremble(1.f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P); FX && FMath::FRand() < Dt * 30.f) { FX->Sparks(Elbow, R.RotateVector(FVector(0.7f, 0.5f, 0.6f)), 9, FLinearColor(1.f, 0.8f, 0.45f), 420.f); }
				if (FMath::FRand() < Dt * 5.f) { S.White = FMath::Max(S.White, 0.3f); }
			}
			if (At1(3, 4.6f)) { Sound(P, TEXT("heartbeat"), 1.f, 1.1f); Sound(P, TEXT("power_eye"), 1.f, 0.6f); H->Tremble(0.15f); Quiet(); Say(BEPE, TEXT("MUOVI LE DITA! TUTTE! ...PERCHE' FUMA?"), 3.f); if (B) { B->Feel(EBepeMood::Surprised); B->Arms(EBepeArms::Idle); } }
			if (T > 4.6f && T < 9.4f)
			{
				// te la guardi: il palmo, le dita una alla volta, poi il fuoco
				const bool bFire = T > 7.0f;
				H->Ripple(!bFire && T < 6.6f);
				H->Reach(0, Eye + R.RotateVector(FMath::Lerp(FVector(32.f, -7.f, -5.f), FVector(33.f, -9.f, -12.f), FMath::SmoothStep(6.4f, 7.f, T))),
					FQuat::Slerp(R.Quaternion() * FRotationMatrix::MakeFromXZ(FVector(0.2f, 0.15f, 1.f), FVector(-1.f, 0.f, 0.2f)).ToQuat(), R.Quaternion() * FRotationMatrix::MakeFromXZ(FVector(1.f, 0.25f, 0.12f), FVector(0.f, 0.15f, 1.f)).ToQuat(), FMath::SmoothStep(6.4f, 7.f, T)), EEyeGrip::Open, 9.f);
				if (bFire)
				{
					const FVector Pm = H->Palm(0) + H->PalmRot(0).GetAxisZ() * 6.f;
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { if (FMath::FRand() < Dt * 34.f) { FX->Flash(Pm + FMath::VRand() * 1.5f, FLinearColor(1.f, 0.45f, 0.12f), 1.6f, 260.f, 0.16f); } if (FMath::FRand() < Dt * 16.f) { FX->Sparks(Pm, FVector(0.f, 0.f, 1.f), 3, FLinearColor(1.f, 0.6f, 0.2f), 150.f); } }
				}
			}
			if (At1(4, 7.0f))
			{
				Sound(P, TEXT("fire_ignite"), 1.f, 1.f); S.White = 0.35f;
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Flash(H->Palm(0), FLinearColor(1.f, 0.5f, 0.15f), 5.f, 900.f, 0.35f); }
				if (B) { B->Feel(EBepeMood::Scared); B->Hop(); B->Arms(EBepeArms::Cover, 1.6f); }
				Quiet(); Say(BEPE, TEXT("ECCO COS'E' QUELLA COSA CHE BRUCIA! PENSANE UNA FREDDA! FREDDA!"), 3.f);
			}
			if (At1(5, 8.6f)) { if (B) { B->Weld(Feet + FRotator(0.f, MountYaw, 0.f).RotateVector(FVector(8.f, -12.f, 46.f)), 0.9f); } }
			if (T < 9.5f) { return; }
			MountT = -1.f;
			S.bHand = true; S.Screen = EScreen::None; S.bLock = false; S.White = 0.3f; S.Zoom = 0.f;
			P->StoryKit(true); P->AddPowerEnergy(100.f);
			H->Ripple(false);
			P->SetView(R.Yaw, R.Pitch);
			if (!S.bArmed) { if (USceneComponent* Q = Rifle.Get()) { Q->SetVisibility(true, true); } Arm(P); }
			NoBody(); P->SetSeatCam(false);
			if (B) { B->Arms(EBepeArms::Cheer, 2.4f); B->Feel(EBepeMood::Happy); B->Beep(); B->Hop(); B->Follow(P); }
			Quiet();
			Say(BEPE, TEXT("GIA' CHE C'ERO HO SALDATO ANCHE LA GAMBA. IL BASTONE NON TI SERVE PIU'."), 3.8f);
			Say(BEPE, TEXT("GIRALO. DALL'ALTRA PARTE E' UN FUCILE."), 3.2f);
			if (S.Step == Hall) { Go(1, Hall, true); }
		}

		/** L'hai mandato via: resta dietro, a distanza, e fa finta di niente. */
		void Outcast(AEyeSurvivor* P, float Dt)
		{
			AEyeBepe* B = S.Bepe.Get();
			if (!B || !S.bSent || S.bLock || EyeTalk::On()) { return; }
			const FVector Me = P->GetActorLocation(), D = B->Feet() - Me;
			const float L = (float)D.Size2D();
			SentSay -= Dt;
			if (L > 3600.f || FMath::Abs(D.Z) > 900.f)
			{
				const FVector Q = Me - FRotator(0.f, P->GetView().Yaw, 0.f).Vector() * 900.f;
				const float Z = GW->GroundNear(Q + FVector(0.f, 0.f, 60.f), 400.f);
				if (FMath::Abs(Z - Me.Z) < 500.f) { B->Place(FVector(Q.X, Q.Y, Z), P->GetView().Yaw); }
			}
			else if (L > 900.f) { B->Go(Me + D.GetSafeNormal2D() * 620.f, (-D).Rotation().Yaw); }
			const bool bSeen = L < 1700.f && FVector::DotProduct((B->Head() - P->GetEye()).GetSafeNormal(), P->GetView().Vector()) > 0.95f;
			B->Feel(bSeen ? EBepeMood::Surprised : EBepeMood::Sad);
			if (bSeen) { B->Look(B->Head() + FVector(0.f, 0.f, 300.f) + D * 0.3f); } else { B->Look(P->GetEye()); }
			if (bSeen && SentSay <= 0.f && !S.Lines.Num())
			{
				static const TCHAR* const Excuse[5] = { TEXT("NON SONO QUI."), TEXT("STO SOLO GUARDANDO QUESTO MURO. BEL MURO."), TEXT("CAMMINO NELLA STESSA DIREZIONE. E' UN CASO."), TEXT("SE TI SERVE IL BRACCIO, CE L'HO. COSI', PER DIRE."), TEXT("FZZT. NESSUNO IN ASCOLTO.") };
				static int32 N = 0;
				if (S.bHand && N % 5 == 3) { ++N; }
				Say(BEPE, Excuse[N++ % 5], 2.8f); SentSay = 22.f;
			}
		}
	}

	// ---------------------------------------------------------------- attrezzi anche per EyeDescent.cpp
	void Fill(int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 T) { if (!GW) { return; } for (int32 x = X0; x <= X1; ++x) for (int32 y = Y0; y <= Y1; ++y) for (int32 z = Z0; z <= Z1; ++z) { EyeStory::Put(GW, x, y, z, T); } }
	void Sound(const AEyeSurvivor* P, const TCHAR* N, float V, float Pt) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(N, V, Pt); } }
	void SoundAt(const AEyeSurvivor* P, const TCHAR* N, const FVector& L, float V, float Pt) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play(N, L, V, Pt, 9000.f); } }
	bool Mounting() { return MountT >= 0.f; }
	bool Once(float& Last, float T, float When) { return Last < When && T >= When; }
	void Chatting(AEyeSurvivor* P)
	{
		const AEyeBepe* B = S.Bepe.Get();
		if (!B || B->IsAway() || P->IsRiding() || S.bMineUse || S.bLock || EyeTalk::On() || P->SinceHurt() < 4.f) { return; }
		const FVector D = B->Head() - P->GetEye();
		if (D.Size() > (S.bSent ? 420.f : 290.f) || FVector::DotProduct(D.GetSafeNormal(), P->GetView().Vector()) < 0.92f) { return; }
		S.Prompt = TEXT("F   PARLA CON B-E-P-E"); S.bMineUse = true;
		if (S.bUse) { Quiet(); S.bLock = true; S.Screen = EScreen::Talk; EyeTalk::Start(EyeTalk::Chat); }
	}

	// ---------------------------------------------------------------- il posto
	bool FindPlace(AEyeVoxelWorld* W, const FVector& Home)
	{
		const FIntVector B = AEyeVoxelWorld::ToVoxel(Home);
		FIntPoint O;
		if (!EyeDeep::Find(W->GetGen(), FIntPoint(B.X, B.Y), O)) { return false; }
		EyeDeep::Set(O);
		FGenerator::ForgetLots();
		W->RegenArea(FVector(O.X, O.Y, 0.0) * VoxelSize, 700.0 * VoxelSize);
		S.C = FIntVector(O.X - EyeDeep::StoryU, O.Y + EyeDeep::StoryV, EyeDeep::StoryZ);
		S.Top = EyeDeep::Top;
		UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: la citta' sepolta a %d %d (%.0f m dalla capitale)"), O.X, O.Y, FVector2D(O - FIntPoint(B.X, B.Y)).Size() * VoxelSize / 100.f);
		return true;
	}

	bool Ready(const AEyeVoxelWorld* W) { for (float X : { 0.f, 20.f, 40.f, 70.f, 110.f }) { if (!W->IsAreaReady(At(X, 0.f), 1)) { return false; } } return true; }

	void Build(AEyeSurvivor* P, AEyeVoxelWorld* W)
	{
		EyeNet::FApplyScope Here;   // solo su questo computer
		GW = W;
		Cam = CamSeen = Lit = Hello = Phase = Dug = Shut = Banks = 0; bQuake = bPower = bAsked = bHurtSaid = bLegTold = false; Pan[0] = Pan[1] = CamT = WasMove = Next = Walk = Speed = WalkT = Lever = SentSay = 0.f; MountT = DigT = -1.f; StepN = -1;
		if (AEyeStoryProps* Old = S.Props.Get()) { Old->Destroy(); }
		S.Props = P->GetWorld()->SpawnActor<AEyeStoryProps>(At(0.f, 0.f), FRotator::ZeroRotator);
		const double T0 = FPlatformTime::Seconds();
		FRandomStream R(2031);
		if (S.Step < Base) { BuildHall(P, R); BuildControl(P); }
		MakeCityLights();
		if (AEyeStoryProps* Pr = S.Props.Get())
		{
			for (const FTape& Q : GTapes) { Pr->Put(TEXT("RIS_Nastro"), At(Q.X - 0.2f, Q.Y, Q.Z), FRotator(0.f, Q.Yaw, 0.f)); Pr->Light(At(Q.X, Q.Y, Q.Z + 1.2f), FLinearColor(1.f, 0.66f, 0.3f), 1500.f, 260.f); }
		}
		EyeDescent::Reset();
		if (AEyeBepe* Was = S.Bepe.Get()) { Was->Destroy(); }
		S.Bepe = P->GetWorld()->SpawnActor<AEyeBepe>(At(0.f, 0.f), FRotator::ZeroRotator);
		if (AEyeBepe* B = S.Bepe.Get()) { B->Follow(P); B->Place(At(0.f, 0.f), 0.f); }
		S.bBuilt = true;
		UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: costruito in %.2f s"), FPlatformTime::Seconds() - T0);
	}

	/** Per la regia dal vivo (EyeVivo.cpp): mette in piedi un pezzo di scena da fotografare. */
	void Tour(AEyeSurvivor* P, const FString& What, const TArray<float>& A)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P);
		if (!W) { return; }
		if (What == TEXT("posto")) { FindPlace(W, P->GetBirthPoint()); }
		else if (What == TEXT("costruisci")) { Build(P, W); }
		else if (What == TEXT("corrente")) { EyeDeep::Relight(W); }
		else if (What == TEXT("luci")) { Banks = 0; AllCityLights(P); }
		else if (What == TEXT("buio")) { for (const TWeakObjectPtr<UPointLightComponent>& C : CityLights) { if (C.IsValid()) { C->SetVisibility(false); } } }
	}

	FVector Spot()
	{
		const int32 St = S.Step;
		if (St >= City) { return EyeDescent::Spot(); }
		return St <= Hall ? StandAt() : At(46.f, 0.f, 0.1f);
	}

	void Resume(AEyeSurvivor* P)
	{
		S.Screen = EScreen::None; S.Lids = 0.f; S.bLock = false; MountT = -1.f; Phase = 0;
		EyeShots::Stop(P); NoBody();
		P->SetSeatCam(false);
		EyeTalk::Stop();
		if (S.Step == Power || S.Step == Reveal) { S.Step = Power; }
		if (!bQuake) { Quake(P, GW); bPower = true; { EyeNet::FApplyScope Here; for (int32 r = 0; r < LampRows(); ++r) { Lamps(r, true); } } Lit = LampRows(); }
		if (UStaticMeshComponent* Q = Wreck.Get()) { Q->DestroyComponent(); }
		if (S.bHand) { for (UStaticMeshComponent* Q : { SpareArm.Get(), SpareShell.Get() }) { if (Q) { Q->DestroyComponent(); } } }
		if (S.Step == Hall && !S.bHand) { S.Lame = 1.f; } else { S.Lame = 0.f; S.bArmed = S.bGive = true; if (USceneComponent* Q = Rifle.Get()) { Q->DestroyComponent(true); } }
		if (S.Step > Hall && DoorLeft() > 0) { EyeNet::FApplyScope Here; Fill(HallX, HallX + 2, -EyeDeep::DoorY, EyeDeep::DoorY, 0, EyeDeep::DoorH - 1, 0); }
		if (S.Step >= City)
		{
			{ EyeNet::FApplyScope Here; for (int32 r = 0; r < 6; ++r) { Shutters(r); } }
			Shut = 6; Lever = 1.f; if (UStaticMeshComponent* Q = Handle.Get()) { Q->SetWorldRotation(FRotator(62.f, 0.f, 0.f)); }
			if (!EyeDeep::Power()) { EyeDeep::Relight(GW); }
			AllCityLights(P);
		}
		const FVector To = Spot();
		P->Teleport(To); P->SetView(S.Step == Hall ? -90.f : 0.f, 0.f);
		BodyYaw = P->GetView().Yaw;
		if (AEyeBepe* B = S.Bepe.Get()) { B->Hide(false); B->Place(To + FVector(-30.f, 130.f, 0.f), 0.f); B->Follow(P); B->LookFree(); B->Arms(EBepeArms::Idle); }
		if (S.Step >= City) { EyeDescent::Resume(P); }
	}

	bool Goal(FVector& Out)
	{
		switch (S.Step)
		{
		case Hall:
			if (!S.bHand && !S.bSent && !bAsked) { if (const AEyeBepe* B = S.Bepe.Get()) { Out = B->Head(); return true; } }
			Out = At(HallX + 1.f, 0.f, 2.f); return true;
		case Power: Out = Handhold() + FVector(0.f, 0.f, 70.f); return Phase == 0;
		default: return S.Step >= City && EyeDescent::Goal(Out);
		}
	}

	void Panel(TArray<FString>& Out, float& OutBar)
	{
		switch (S.Step)
		{
		case Hall:
			if (!S.bHand && !S.bSent && !bAsked) { Out = { TEXT("B-E-P-E HA QUALCOSA PER TE"), TEXT("W A S D CAMMINI. IL FUCILE, PER ORA, E' UN BASTONE") }; }
			else if (S.bHand) { Out = { TEXT("LA PORTA E' CROLLATA: BRUCIALA, SPARALE, O SPOSTALA A MANO"), TEXT("G   PALLA DI FUOCO        CLIC   SPARI        F   SCAVI CON LE MANI") }; }
			else { Out = { TEXT("LA PORTA E' CROLLATA: SPOSTA LE MACERIE"), TEXT("TIENI F DAVANTI ALLA PORTA") }; }
			break;
		case Power: Out = { TEXT("TROVA LA LEVA DELLA CORRENTE") }; break;
		default: if (S.Step >= City) { EyeDescent::Panel(Out, OutBar); } break;
		}
	}

	// ---------------------------------------------------------------- le scene
	namespace
	{
		void EndTalk(AEyeSurvivor* P) { P->SetSeatCam(false); S.bLock = false; S.Screen = EScreen::None; }

		/** Ti alzi: la canna che si pianta, il corpo che sale contro le luci, la testa che si rialza. */
		void FilmStand(AEyeSurvivor* P)
		{
			AEyeDoll* D = Doll(P);
			if (AEyeStoryHands* H = S.Hands.Get()) { H->Show(0, false); H->Show(1, false); }
			D->Place(StandAt(), -90.f); D->HasHead(true); D->HasHandR(true); D->HasArm(false);
			FEyeDollPose A = AEyeDoll::Slumped(), Cr, Hf;
			for (FVector* V : { &A.Pelvis, &A.Hand[0], &A.Hand[1], &A.Foot[0], &A.Foot[1] }) { V->X -= 62.f; }
			Cr.Pelvis = FVector(-24.f, 5.f, -50.f); Cr.Hips = FRotator(-14.f, 0.f, 4.f); Cr.Chest = FRotator(-30.f, 6.f, 4.f); Cr.Neck = FRotator(10.f, 6.f, 0.f);
			Cr.Foot[0] = FVector(22.f, -15.f, 4.f); Cr.Foot[1] = FVector(-10.f, 13.f, 4.f); Cr.Hand[1] = FVector(27.f, 26.f, 66.f); Cr.Hand[0] = FVector(20.f, -26.f, 60.f);
			Hf = Cr; Hf.Pelvis = FVector(-10.f, 5.f, -24.f); Hf.Hips = FRotator(-10.f, 0.f, 3.f); Hf.Chest = FRotator(-24.f, 2.f, 6.f); Hf.Neck = FRotator(-14.f, 0.f, 4.f); Hf.Foot[0] = FVector(10.f, -13.f, 4.f); Hf.Foot[1] = FVector(-4.f, 12.f, 4.f); Hf.Hand[1] = FVector(24.f, 27.f, 78.f);
			FVector Cn; FEyeDollPose Up = D->Limp(0.18f, 0.f, 1.f, Cn); Up.Neck = FRotator(-20.f, 0.f, -3.f);
			FEyeDollPose Proud = Up; Proud.Neck = FRotator(16.f, -14.f, -2.f); Proud.Chest = FRotator(-8.f, 0.f, -2.f);
			D->Pose(A); D->Pose(Cr, 1.3f);
			MakeCane(P); FilmN = 0;
			if (AEyeBepe* B = S.Bepe.Get()) { const FVector By = StandAt() + FVector(22.f, -112.f, 0.f); B->LookFree(); B->Place(By, (StandAt() - By).Rotation().Yaw); B->Feel(EBepeMood::Worried); }   // fuori dalla prima inquadratura, dentro alla seconda
			if (AEyeStoryProps* Pr = S.Props.Get(); Pr && !KeyLight.IsValid()) { KeyLight = Pr->Light(StandAt() + FVector(-150.f, -90.f, 230.f), FLinearColor(0.72f, 0.9f, 1.f), 1500.f, 620.f); }
			auto Hold = [](float, float) { if (AEyeDoll* Q = S.Doll.Get()) { SetCane(Q->HandAt(1) + FVector(0.f, 0.f, 9.f), Q->ToWorld(FVector(34.f, 31.f, 0.f)), Q->Yaw()); } };
			const FVector O = StandAt(), Tip = O + FVector(31.f, -34.f, 0.f);
			TWeakObjectPtr<AEyeSurvivor> Pw = P;
			TArray<EyeShots::FShot> L;
			{
				EyeShots::FShot Q; Q.Shake = 0.5f; Q.Fstop = 2.f;
				Q.Keys = { { 0.f, Tip + FVector(62.f, -58.f, 9.f), Tip + FVector(0.f, 0.f, 5.f), 42.f }, { 1.1f, Tip + FVector(58.f, -56.f, 11.f), Tip + FVector(-2.f, 0.f, 12.f), 42.f }, { 2.5f, Tip + FVector(54.f, -60.f, 26.f), Tip + FVector(-6.f, 8.f, 66.f), 46.f } };
				Q.Act = [Hold, Pw, Tip](float T, float Dt) { Hold(T, Dt); if (FilmN == 0 && T > 0.25f) { FilmN = 1; if (AEyeSurvivor* M = Pw.Get()) { SoundAt(M, TEXT("bolt"), Tip, 1.f, 1.1f); SoundAt(M, TEXT("stomp"), Tip, 0.8f, 1.3f); if (AEyeTerraFX* FX = AEyeTerraFX::Get(M)) { FX->Smoke(Tip, 5, 22.f, FLinearColor(0.42f, 0.38f, 0.33f), 1.6f, 26.f); FX->Sparks(Tip, FVector(0.f, 0.f, 1.f), 10, FLinearColor(1.f, 0.8f, 0.5f), 260.f); } } } };
				L.Add(MoveTemp(Q));
			}
			{
				EyeShots::FShot Q; Q.Shake = 0.4f; Q.Fstop = 3.2f;
				Q.Keys = { { 0.f, O + FVector(-262.f, -52.f, 30.f), O + FVector(0.f, 0.f, 74.f), 54.f }, { 3.3f, O + FVector(-232.f, -84.f, 42.f), O + FVector(0.f, 0.f, 119.f), 61.f } };
				Q.Act = [Hold, Hf, Up, Pw](float T, float Dt)
				{
					Hold(T, Dt);
					AEyeDoll* Dl = S.Doll.Get();
					if (Dl && FilmN == 1) { FilmN = 2; Dl->Pose(Hf, 1.3f); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("metal_break"), 0.5f, 0.6f); } }
					if (Dl && FilmN == 2 && T > 1.4f) { FilmN = 3; Dl->Pose(Up, 1.6f); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("factory_hum"), 0.5f, 1.3f); } if (AEyeBepe* B = S.Bepe.Get()) { B->Arms(EBepeArms::Cover, 1.4f); } }
				};
				L.Add(MoveTemp(Q));
			}
			{
				EyeShots::FShot Q; Q.Shake = 0.3f; Q.Fstop = 1.8f;
				Q.Keys = { { 0.f, O + FVector(46.f, -122.f, 126.f), O + FVector(0.f, -6.f, 150.f), 50.f }, { 3.2f, O + FVector(26.f, -104.f, 142.f), O + FVector(0.f, -8.f, 164.f), 44.f } };
				Q.Act = [Hold, Proud, Pw](float T, float Dt)
				{
					Hold(T, Dt);
					AEyeDoll* Dl = S.Doll.Get();
					if (Dl && FilmN <= 3 && T > 0.5f) { FilmN = 4; Dl->Pose(Proud, 1.5f); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("power_eye"), 1.f, 0.55f); } if (AEyeBepe* B = S.Bepe.Get()) { B->Arms(EBepeArms::Cheer, 2.6f); B->Feel(EBepeMood::Happy); B->Beep(); B->Hop(); } }
				};
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}

		/** La corrente torna: la citta' si accende, dal finestrone fino al Pozzo. */
		void FilmCity(AEyeSurvivor* P)
		{
			NoBody(); Banks = 0; FilmN = 0;
			EyeDescent::Muster(P, false);
			TWeakObjectPtr<AEyeSurvivor> Pw = P;
			auto Stay = [Pw](const FVector& Q) { if (AEyeSurvivor* M = Pw.Get()) { M->Teleport(Q); } };
			TArray<EyeShots::FShot> L;
			{
				// si esce dal finestrone: il buio, poi i fari uno dopo l'altro
				EyeShots::FShot Q; Q.Shake = 0.35f;
				Q.Keys = { { 0.f, At(54.6f, 0.f, 3.3f), At(80.f, 0.f, 2.2f), 70.f }, { 3.f, At(60.f, 0.f, 3.5f), At(110.f, 0.f, 2.f), 68.f }, { 9.f, At(74.5f, -1.f, 4.4f), At(200.f, 0.f, 0.f), 60.f }, { 11.f, At(76.f, -1.2f, 5.f), At(200.f, 0.f, 0.f), 58.f } };
				Q.Act = [Pw, Stay](float T, float Dt)
				{
					Stay(At(55.f, -3.f, 0.1f));
					AEyeSurvivor* M = Pw.Get();
					if (!M) { return; }
					if (FilmN == 0 && T > 0.2f) { FilmN = 1; EyeDeep::Relight(GW); Sound(M, TEXT("factory_hum"), 1.f, 0.5f); }
					while (Banks < CityLights.Num() && T > 2.0f + Banks * 0.48f) { CityLight(M, Banks, true); if (Banks < 10) { EyeShots::Jolt(0.10f); } ++Banks; }
				};
				L.Add(MoveTemp(Q));
			}
			{
				// il viale, rasoterra
				EyeShots::FShot Q; Q.Shake = 0.3f;
				Q.Keys = { { 0.f, Uv(-166.f, 9.f, 1.1f), Uv(-90.f, 14.f, 9.f), 62.f, -3.f }, { 5.5f, Uv(-150.f, 10.5f, 1.8f), Uv(-60.f, 14.f, 12.f), 56.f, 2.f } };
				Q.Act = [Stay, Pw](float T, float) { Stay(Uv(-172.f, 5.f, 0.2f)); if (AEyeSurvivor* M = Pw.Get()) { AllCityLights(M); } };
				L.Add(MoveTemp(Q));
			}
			{
				// la gru: dai tetti fino al sole finto, e il titolo
				EyeShots::FShot Q; Q.Shake = 0.2f;
				Q.Keys = { { 0.f, Uv(-117.f, 14.f, 32.f), Uv(40.f, 12.f, 29.f), 60.f }, { 3.6f, Uv(-111.f, 14.f, 56.f), Uv(76.f, 9.f, 33.f), 59.f }, { 8.5f, Uv(-128.f, 15.6f, 83.f), Uv(80.f, 6.f, 37.f), 57.f } };
				Q.Act = [Stay, Pw](float T, float) { Stay(Uv(-20.f, 14.f, 0.2f)); if (FilmN == 1 && T > 1.6f) { FilmN = 2; ShowTitle(TEXT("LA CITTA' DI SOTTO"), TEXT("TRE MILIONI DI ABITANTI. ADESSO, DUE")); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("bell"), 1.f, 0.55f); Sound(M, TEXT("ship_horn"), 0.5f, 0.45f); } } };
				L.Add(MoveTemp(Q));
			}
			{
				// il Pozzo: loro alzano la testa
				EyeShots::FShot Q; Q.Shake = 0.4f;
				Q.Keys = { { 0.f, Uv(163.f, 7.f, 1.6f), Uv(184.f, 14.f, 4.f), 52.f }, { 2.6f, Uv(164.f, 7.f, 1.9f), Uv(186.f, 14.f, 7.f), 50.f }, { 6.f, Uv(166.f, 7.5f, 2.6f), Uv(189.f, 14.f, 44.f), 62.f } };
				Q.Act = [Stay, Pw](float T, float) { Stay(Uv(150.f, 14.f, 0.2f)); if (FilmN == 2 && T > 0.7f) { FilmN = 3; Quiet(); Say(TEXT("SERGENTE ISTRUTTORE"), TEXT("LUCE. LA LUCE LA ACCENDE CHI HA BISOGNO DI VEDERE. CHI HA BISOGNO, E' VIVO."), 4.6f); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("bell"), 0.9f, 1.3f); } } };
				L.Add(MoveTemp(Q));
			}
			{
				// voi due, di spalle, piccoli davanti a tutto
				EyeShots::FShot Q; Q.Shake = 0.25f;
				Q.Keys = { { 0.f, At(69.6f, 0.05f, 2.6f), At(100.f, 0.05f, 4.4f), 56.f }, { 6.f, At(63.4f, 0.05f, 4.3f), At(110.f, 0.05f, 4.f), 58.f } };   // lui, tu, e in mezzo la luce del Pozzo
				Q.Act = [Pw](float T, float)
				{
					AEyeSurvivor* M = Pw.Get();
					if (!M) { return; }
					M->Teleport(At(73.4f, 0.f, 0.1f));
					AEyeDoll* D = Doll(M);
					D->Place(At(73.4f, -1.25f), 0.f); D->HasHead(true); D->HasHandR(true); D->HasArm(S.bHand);
					if (FilmN <= 3) { FilmN = 4; FVector Cn; FEyeDollPose U = D->Limp(0.2f, 0.f, 0.f, Cn); U.Hand[1] = FVector(6.f, 25.f, 84.f); U.Hand[0] = FVector(6.f, -25.f, 84.f); D->Pose(U); if (AEyeBepe* B = S.Bepe.Get()) { B->Place(At(73.5f, 1.5f), 0.f); B->Go(At(73.5f, 1.5f), 0.f); if (AEyeStoryProps* Pr = S.Props.Get(); Pr && !KeyLight.IsValid()) { KeyLight = Pr->Light(At(77.2f, 0.2f, 4.6f), FLinearColor(0.62f, 0.82f, 1.f), 5200.f, 520.f); } B->Look(Uv(100.f, 14.f, 40.f)); B->Feel(EBepeMood::Surprised); } Quiet(); Say(BEPE, TEXT("...NON SI ACCENDEVA DA TRECENTOMILA ANNI."), 3.2f); Say(BEPE, TEXT("ADESSO PERO' SANNO CHE CI SEI."), 2.8f); }
				};
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}
	}

	void Tick(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
	{
		GW = W;
		const FVector Me = P->GetActorLocation();
		const float X = Me.X / VoxelSize - S.C.X;
		AEyeBepe* B = S.Bepe.Get();
		if (!B) { return; }
		if (UPointLightComponent* L = WreckLight.Get())
		{
			// la lampada sul corpo: finche' lo cerchi dalle telecamere ti chiama, poi si calma e, quando ti alzi, sale con te (se no brucia i bianchi)
			const bool bCall = S.Step == Cams && bPower && Cam == 2, bUp = S.Step >= Stand;
			const float Want = bCall ? 9000.f + 5000.f * FMath::Sin(S.Clock * 5.f) : bUp ? EyeStory::Num(TEXT("wl2"), 5200.f) : EyeStory::Num(TEXT("wl1"), 3700.f);
			const FVector To = WreckAt() + FVector(-20.f, -130.f, bUp ? EyeStory::Num(TEXT("wz2"), 330.f) : EyeStory::Num(TEXT("wz1"), 210.f));
			L->SetIntensity(FMath::FInterpTo(L->Intensity, Want, Dt, bCall ? 25.f : 3.f));
			L->SetWorldLocation(FMath::VInterpTo(L->GetComponentLocation(), To, Dt, 2.f));
		}
		if (USpotLightComponent* L = DayLight.Get()) { const bool bSee = EyeDeepAir::K() > 0.35f; if (L->IsVisible() != bSee) { L->SetVisibility(bSee); } }   // da fuori il Pozzo e' solo un buco
		if (AEyeTerraSky* Sky = AEyeTerraSky::Get(P)) { if (S.Step < Base) { Sky->SetTimeOfDay(0.33f); } else if (S.Step < Free) { Sky->SetTimeOfDay(0.645f); } }   // di sotto e' sempre mezzogiorno: la luce cade dritta nel Pozzo
		// le luci d'emergenza, una fila alla volta
		if (bPower && Lit < LampRows())
		{
			CamT += Dt;
			if (CamT > 0.9f + Lit * 0.55f) { EyeNet::FApplyScope Here; Lamps(Lit, true); SoundAt(P, TEXT("bolt"), At(3.f + Lit * 6.f, 0.f, 8.f), 1.f, 0.6f + Lit * 0.04f); ++Lit; if (Lit == LampRows()) { if (UPointLightComponent* L = Alarm.Get()) { L->SetIntensity(6000.f); } } }
		}
		if (UPointLightComponent* L = Alarm.Get(); L && !bPower) { L->SetIntensity(26000.f * (0.55f + 0.45f * FMath::Sin(S.Clock * 2.6f))); }
		// le trivelle, lontano: per tutto il tempo che stai di sotto
		if (S.Step >= Stand && S.Step < Ride && FMath::Fmod(S.Clock, 19.f) < Dt) { Sound(P, TEXT("explosion_far"), 0.35f, 0.55f); }

		if (MountT >= 0.f) { Mount(P, Dt); return; }
		if (EyeShots::On()) { if (S.Step >= Base) { EyeDescent::Tick(P, W, Dt); return; } if (EyeShots::Tick(P, Dt)) { return; } }
		if (EyeTalk::On() && !EyeTalk::OnRadio() && S.Step >= Hall)
		{
			EyeTalk::Tick(P, Dt);
			if (EyeTalk::On()) { return; }
			EndTalk(P);
			if (EyeTalk::Take(EyeTalk::ArmYes)) { StartMount(P); return; }
			if (EyeTalk::Take(EyeTalk::Sent)) { S.bSent = true; bAsked = true; SentSay = 12.f; B->Arms(EBepeArms::Idle); B->Go(Me + (B->Feet() - Me).GetSafeNormal2D() * 700.f, 0.f); }
			if (EyeTalk::Take(EyeTalk::Back)) { S.bSent = false; B->Follow(P); }
			for (int32 k = 0; k < 4; ++k) { if (EyeTalk::Take(EyeTalk::EFlag(EyeTalk::WayWell + k))) { S.Way = k; } }
		}
		Outcast(P, Dt);

		switch (S.Step)
		{
		case EyeAwakening::Boot:
		{
			S.bLock = true; S.Screen = EScreen::Black;
			static const float When[BootNum] = { 0.8f, 2.6f, 4.0f, 5.6f, 7.6f, 9.2f, 11.4f, 13.2f, 14.0f };
			while (S.Boot.Num() < BootNum && S.T > When[S.Boot.Num()]) { S.Boot.Add(GBoot[S.Boot.Num()]); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.5f, 1.6f); }
			if (S.bAny && S.T > 1.f && S.Boot.Num() < BootNum) { S.T = FMath::Max(S.T, When[S.Boot.Num()]); break; }   // un tasto: si va avanti
			if (S.Boot.Num() == BootNum && S.BootT > 1.9f) { S.Boot.Add(TEXT("???:  ...BIP?  CHI HA PARLATO?")); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.9f, 2.4f); }
			if (S.Boot.Num() == BootNum + 1 && S.BootT > 0.9f)
			{
				S.Prompt = TEXT("SPAZIO   RISPONDI");
				if (S.bAny) { S.Boot.Add(TEXT("> IO. SONO NEL MURO.")); S.BootT = 0.f; Sound(P, TEXT("power_eye"), 0.9f, 0.7f); }
			}
			if (S.Boot.Num() == BootNum + 2 && S.BootT > 1.5f) { S.Boot.Add(TEXT("???:  NEL MURO?!  NON MUOVERTI.  CIOE'...  ARRIVO!")); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.9f, 2.6f); }
			if (S.Boot.Num() > BootNum + 2 && S.BootT > 2.2f) { Go(1, Cams); S.Screen = EScreen::Camera; S.White = 1.f; Cam = 0; Next = 4.f; B->Place(At(-0.5f, 0.f), 0.f); Say(BEPE, TEXT("ECCOMI! QUALE MURO? CE NE SONO QUATTRO!"), 3.5f); }
			break;
		}
		case Cams:
		{
			S.bLock = true; S.Screen = EScreen::Camera;
			P->Teleport(At(4.f, 0.f, 0.1f));
			const float Mv = S.Move.Y;
			if (FMath::Abs(Mv) > 0.5f && FMath::Abs(WasMove) < 0.5f) { Focus = 0.f; Cam = (Cam + (Mv > 0.f ? 1 : 3)) % 4; CamSeen |= 1 << Cam; Pan[0] = Pan[1] = 0.f; S.White = 0.5f; Sound(P, TEXT("eye_blink"), 0.8f, 0.9f); }
			WasMove = Mv;
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -34.f, 34.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -24.f, 18.f);
			FVector A; FRotator Ro; CamView(Cam, A, Ro);
			const FVector Lens = A;
			const float Qk = bQuake ? FMath::Clamp(2.2f - CamT * 0.9f, 0.f, 1.4f) : 0.f, Tr = Next < 0.7f && !bQuake ? 0.3f : 0.f;
			Ro += FRotator(FMath::PerlinNoise1D(S.Clock * 17.f), FMath::PerlinNoise1D(S.Clock * 15.f + 40.f), FMath::PerlinNoise1D(S.Clock * 13.f + 80.f)) * 6.f * (Qk + Tr);
			// quando lui trova la telecamera, la telecamera trova lui: si gira e stringe
			HelloT += Dt;
			Focus = FMath::FInterpTo(Focus, HelloT < 3.4f && !bQuake && Cam < 3 && (Hello & (1 << Cam)) ? 1.f : 0.f, Dt, 3.2f);
			if (Focus > 0.01f) { const FRotator To = (B->Head() + FVector(0.f, 0.f, -12.f) - A).Rotation(); Ro = FMath::Lerp(Ro, To, FMath::SmoothStep(0.f, 1.f, Focus) * 0.9f); S.Zoom = FMath::Lerp(95.f, 32.f, FMath::SmoothStep(0.f, 1.f, Focus)); }
			P->SetSeatCam(true, A, true, Ro);
			S.CamName = GCams[Cam].Name;
			if (!bPower)
			{
				static const FVector2D Where[4] = { FVector2D(10.8f, 0.5f), FVector2D(29.f, -0.6f), FVector2D(26.8f, 0.4f), FVector2D(37.f, 0.f) };
				const FVector To = At(Where[Cam].X, Where[Cam].Y);
				B->Go(To, (Lens - To).Rotation().Yaw);
				B->Look(Cam < 3 ? Lens : At(24.f, 0.f, 5.f));
				if (!bQuake)
				{
					B->Feel(B->Arrived(90.f) && Cam < 3 ? EBepeMood::Happy : EBepeMood::Surprised);
					if (B->Arrived(90.f) && Cam < 3 && !(Hello & (1 << Cam)))
					{
						Hello |= 1 << Cam; HelloT = 0.f;
						B->Arms(EBepeArms::Wave, 3.f); B->Hop(); B->Beep();
						Quiet();
						Say(BEPE, Cam == 0 ? TEXT("SEI TU? SEI UNA TELECAMERA? PIACERE! B-E-P-E!") : (Cam == 1 ? TEXT("ASPETTA, ADESSO SEI QUESTA? QUANTO CORRI!") : TEXT("ANCHE QUI! MA QUANTI SIETE?")), 3.6f);
					}
					if (Cam == 3 && !(Hello & 8)) { Hello |= 8; Quiet(); Say(BEPE, TEXT("...DOVE SEI ANDATO? OH. DI LA'. DI LA' NON CI PASSO: LA PORTA E' VENUTA GIU'."), 4.f); }
				}
				else { B->Feel(EBepeMood::Scared); }
			}
			if (!bQuake)
			{
				// sopra la testa trivellano: la terra trema, cade polvere, poi il soffitto cede
				Next -= Dt;
				if (Next < 0.f)
				{
					Next = FMath::Max(1.6f, 4.4f - S.T * 0.18f); Sound(P, TEXT("explosion_far"), 0.9f, 0.7f);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { for (int32 k = 0; k < 8; ++k) { const FVector D = At(FMath::FRandRange(2.f, 38.f), FMath::FRandRange(-5.f, 5.f), NaveH - 2.f); FX->Smoke(D, 2, 50.f, FLinearColor(0.4f, 0.36f, 0.3f), 4.f, -90.f); FX->Debris(D, BlockColor(Concrete), 3, FVector::ZeroVector, 60.f, 5.f); } }
				}
				if (S.T > 17.f || (S.T > 9.f && FMath::CountBits(CamSeen) >= 4)) { Quake(P, W); Quiet(); B->Arms(EBepeArms::Cover, 4.f); Say(BEPE, TEXT("IL SOFFITTO! IL SOFFITTO VIENE GIU'!"), 3.f); }
			}
			else
			{
				CamT += bPower ? 0.f : Dt;
				if (!bPower && CamT > 2.6f)
				{
					bPower = true; CamT = 0.f;
					Sound(P, TEXT("factory_hum"), 0.8f, 0.8f);
					const FVector To = WreckAt() + FVector(-95.f, -130.f, 0.f);
					if (B->Feet().X < At(HoleX + 5.f, 0.f).X) { B->Place(At(25.5f, -0.4f), 0.f); }
					B->Go(To, 60.f); B->Look(WreckAt() + FVector(0.f, 0.f, 60.f)); B->Feel(EBepeMood::Surprised);
					Say(BEPE, TEXT("LE LUCI D'EMERGENZA! ...E IL TUO MURO STA CADENDO. DEVI USCIRE DI LI'."), 4.5f);
					Say(BEPE, TEXT("HO UN CORPO! CORSIA B! E' VECCHIO, E' ROTTO, MA E' UN CORPO! ENTRA!"), 4.5f);
				}
				if (bPower && Cam != 2 && S.T > 6.f) { S.CamName += TEXT("      >  CERCA LA CORSIA B"); }
				if (bPower && Cam == 2)
				{
					B->Arms(EBepeArms::Point, 0.4f);
					if (Holding(P, Dt, 1.3f, TEXT("TIENI F   ENTRA NEL CORPO"))) { Go(1, Enter); CamView(Cam, RiseFrom, RiseRot); Sound(P, TEXT("power_hack"), 1.f, 0.7f); Quiet(); }
				}
			}
			break;
		}
		case Enter:
		{
			// la coscienza corre dalla telecamera al rottame
			const float K = FMath::Clamp(S.T / 1.5f, 0.f, 1.f), Q = K * K * K;
			S.bLock = true;
			P->SetSeatCam(true, FMath::Lerp(RiseFrom, WreckEye() + FVector(0.f, -60.f, 2.f), Q), true, FMath::Lerp(RiseRot, FRotator(-3.f, 90.f, 0.f), FMath::SmoothStep(0.f, 0.75f, K)));
			S.Zoom = FMath::Lerp(95.f, 120.f, Q);
			S.White = Q;
			if (K >= 1.f)
			{
				Go(1, Rise); S.Screen = EScreen::Eyes; S.Lids = 1.f; Phase = 0; Pan[0] = Pan[1] = 0.f;
				S.Boot = { TEXT("CORPO: MANUTENTORE DI SALA"), TEXT("BRACCIO DESTRO ............. C'E'"), TEXT("BRACCIO SINISTRO ........... NON TROVATO"), TEXT("GAMBA SINISTRA ............. DICE DI NO") }; S.BootT = 0.f;
				B->LookFree(); B->Place(BesideWreck(), (WreckAt() - BesideWreck()).Rotation().Yaw); B->Feel(EBepeMood::Worried);
				B->Weld(WreckAt() + FVector(3.f, -34.f, 47.f), 60.f);
				Sound(P, TEXT("heartbeat"), 1.f, 0.7f);
				// da qui il rottame sei tu: il corpo vero, con le gambe che si vedono
				if (UStaticMeshComponent* Qw = Wreck.Get()) { Qw->DestroyComponent(); }
				AEyeDoll* D = Doll(P);
				D->Place(WreckAt(), -90.f); D->HasHead(false); D->HasArm(false); D->Pose(AEyeDoll::Slumped());
			}
			break;
		}
		case Rise:
		{
			// apri gli occhi: la prima cosa che vedi e' lui che ti salda il petto; poi la tua mano
			S.bLock = true;
			P->Teleport(StandAt());
			const float Open = FMath::Clamp((S.T - 1.6f) / 1.3f, 0.f, 1.f), Blink = S.T > 3.8f && S.T < 4.1f ? 0.9f : (S.T > 5.0f && S.T < 5.2f ? 0.7f : 0.f);
			S.Lids = FMath::Max(1.f - FMath::SmoothStep(0.f, 1.f, Open), Blink);
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -60.f, 60.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -30.f, 40.f);
			const FRotator To = (B->Head() + FVector(0.f, 0.f, -8.f) - WreckEye()).Rotation(), Own(-13.f, -90.f + 9.f, 2.f);
			const float Hd = FMath::SmoothStep(5.4f, 6.4f, S.T) * (1.f - FMath::SmoothStep(9.0f, 9.8f, S.T));
			FRotator Sit(FMath::Lerp(-46.f, To.Pitch, FMath::SmoothStep(1.8f, 4.8f, S.T)), To.Yaw, FMath::Lerp(11.f, 0.f, FMath::SmoothStep(2.f, 5.5f, S.T)));
			Sit = FMath::Lerp(Sit, FRotator(Own.Pitch, Sit.Yaw + FRotator::NormalizeAxis(Own.Yaw - Sit.Yaw), Own.Roll), Hd);
			Sit += FRotator(Pan[1] * (1.f - Hd), Pan[0] * (1.f - Hd), 0.f) + EyeShots::Hand(S.Clock, 0.5f);
			P->SetSeatCam(true, WreckEye(), true, Sit);
			S.Zoom = 82.f;
			AEyeStoryHands* H = Hands(P);
			H->Eye(WreckEye(), Sit);
			if (S.T > 5.6f)
			{
				if (!H->Shown(1)) { H->Show(1, true); if (AEyeDoll* D = S.Doll.Get()) { D->HasHandR(false); } Sound(P, TEXT("metal_break"), 0.3f, 1.4f); }
				const FQuat See = Sit.Quaternion() * FRotationMatrix::MakeFromXZ(FVector(0.25f, -0.12f, 1.f), FVector(-1.f, -0.15f, 0.25f)).ToQuat();
				if (S.T < 9.1f) { H->Reach(1, WreckEye() + Sit.RotateVector(FVector(31.f, 7.f, -5.f + 1.2f * FMath::Sin(S.T * 1.3f))), See, S.T < 6.8f ? EEyeGrip::Rest : EEyeGrip::Open, 4.2f); H->Ripple(S.T > 6.8f); H->Tremble(0.7f); }
				else { H->Ripple(false); H->ReachView(1, FVector(20.f, 20.f, -34.f), FRotator(-10.f, 0.f, -40.f), EEyeGrip::Rest, 4.f); }
			}
			if (S.T > 10.2f || (S.bAny && S.T > 4.f))
			{
				B->Arms(EBepeArms::Idle); B->Hop(120.f); B->Beep();
				S.Boot.Reset(); S.Screen = EScreen::Talk;
				H->Ripple(false); H->Tremble(0.2f); H->Show(1, false); if (AEyeDoll* D = S.Doll.Get()) { D->HasHandR(true); }
				P->SetView(Sit.Yaw, Sit.Pitch);
				EyeTalk::Start(EyeTalk::Wake, nullptr, false);
				Go(1, Meet);
			}
			break;
		}
		case Meet:
		{
			S.bLock = true;
			P->Teleport(StandAt());
			const FVector Eye = WreckEye();
			EyeTalk::Tick(P, Dt, &Eye);
			if (!EyeTalk::On()) { Go(1, Crutch); S.Screen = EScreen::Eyes; S.Lids = 0.f; Phase = 0; Next = 0.f; Pan[0] = Pan[1] = 0.f; RiseRot = P->GetView(); }
			break;
		}
		case Crutch:
		{
			// va via, si sente trascinare qualcosa di pesante, torna col fucile. Te lo tiene li': lo prendi tu
			S.bLock = true;
			P->Teleport(StandAt());
			Next += Dt;
			const FVector Eye = WreckEye(), Far = At(37.f, -1.2f), Near = WreckAt() + FVector(Num(TEXT("bx"), 34.f), Num(TEXT("by"), -108.f), 0.f);
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -40.f, 40.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -26.f, 30.f);
			FVector See = B->Head() + FVector(0.f, 0.f, -6.f);
			if (Phase == 0)
			{
				if (Next < Dt * 1.5f) { B->LookFree(); B->Go(Far, 0.f); B->Feel(EBepeMood::Calm); }
				if (Next > 1.2f && Next - Dt <= 1.2f) { Say(BEPE, TEXT("L'HO VISTO ERA QUI... NO. NEANCHE QUI..."), 2.6f); }
				if ((B->Arrived(70.f) && Next > 2.4f) || Next > 7.f)
				{
					Phase = 1; Next = 0.f; MakeCane(P);
					B->Go(Near, (Eye - Near).Rotation().Yaw); B->Arms(EBepeArms::Hold); B->Feel(EBepeMood::Proud);
					Sound(P, TEXT("metal_break"), 0.7f, 0.7f); Quiet(); Say(BEPE, TEXT("TROVATO! PESA PIU' DI ME!"), 2.4f);
				}
			}
			const FVector Fw = (FVector(Eye.X, Eye.Y, 0.f) - FVector(B->Feet().X, B->Feet().Y, 0.f)).GetSafeNormal();
			const float Gun = GunMax - GunMin;
			const FVector Rt = FVector(Fw.Y, -Fw.X, 0.f), Drag = (Fw * -66.f + FVector(0.f, 0.f, -61.f)).GetSafeNormal();   // Rt: la tua destra, guardando lui
			if (const float Fs = Num(TEXT("fase"), -1.f); Fs >= 0.f) { Phase = (int32)Fs; Next = Num(TEXT("quando"), 0.f); MakeCane(P); if (Phase >= 2) { B->Place(Near, Fw.Rotation().Yaw); } if (Phase == 3) { Hands(P)->Show(1, true); } }   // fermo immagine, per regolarla
			// dritto, col calcio in su, di fianco a lui: cosi' te lo porge
			const FVector VDir = (FVector(0.f, 0.f, -1.f) - Fw * Num(TEXT("vd"), 0.42f)).GetSafeNormal(), VMid = Near + Fw * Num(TEXT("vf"), 20.f) + Rt * Num(TEXT("vr"), 20.f) + FVector(0.f, 0.f, 2.f) - VDir * (Gun * 0.5f);
			if (Phase == 1)
			{
				// lo trascina: la canna striscia per terra e fa scintille
				const bool bMoving = !B->Arrived(26.f);
				const FVector Hand = B->Feet() + Fw * 14.f + FVector(0.f, 0.f, 62.f), Gr = Hand + Drag * Gun;
				HoldGun(Hand + Drag * (Gun * 0.5f), Drag, Rt);
				if (bMoving) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(P); FX && FMath::FRand() < Dt * 14.f) { FX->Sparks(Gr, -Fw + FVector(0.f, 0.f, 0.6f), 5, FLinearColor(1.f, 0.75f, 0.4f), 240.f); } if (FMath::Fmod(Next, 0.34f) < Dt) { SoundAt(P, TEXT("bolt"), Gr, 0.35f, FMath::FRandRange(1.5f, 1.9f)); } }
				if ((!bMoving && Next > 1.f) || Next > 8.f) { Phase = 2; Next = 0.f; B->Place(Near, Fw.Rotation().Yaw); Quiet(); Say(BEPE, TEXT("TA-DA! UN BASTONE!"), 1.7f); Say(BEPE, TEXT("LA PARTE CHE MORDE VA IN GIU'."), 3.f); SoundAt(P, TEXT("bolt"), Near, 0.9f, 1.2f); }
			}
			else if (Phase == 2)
			{
				// lo alza con tutt'e due le pinze, di traverso: e' un fucile, si vede bene. Poi lo gira: adesso e' una stampella
				const float Up = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Next / 0.55f, 0.f, 1.f), 2.6f), Turn = FMath::SmoothStep(2.0f, 2.7f, Next), Wob = 1.2f * FMath::Sin(Next * 9.f) * (1.f - Turn);
				const FVector HDir = (-Rt + FVector(0.f, 0.f, 0.10f + 0.04f * FMath::Sin(Next * 5.f))).GetSafeNormal(), HMid = B->Feet() + Fw * Num(TEXT("hf"), 32.f) + FVector(0.f, 0.f, Num(TEXT("hz"), 55.f) + Wob);
				const FVector From = B->Feet() + Fw * 14.f + FVector(0.f, 0.f, 62.f) + Drag * (Gun * 0.5f);
				const FVector Dir = FMath::Lerp(FMath::Lerp(Drag, HDir, Up), VDir, Turn).GetSafeNormal(), Mid = FMath::Lerp(FMath::Lerp(From, HMid, Up), VMid, Turn) + FVector(0.f, 0.f, 9.f * FMath::Sin(Turn * PI));
				HoldGun(Mid, Dir, FMath::Lerp(FMath::Lerp(Rt, -Fw, Up), Rt, Turn).GetSafeNormal());
				if (Next >= 0.5f && Next - Dt < 0.5f) { B->Hop(70.f); B->Beep(); Sound(P, TEXT("reload_mag"), 0.7f, 0.9f); }
				if (Next >= 2.65f && Next - Dt < 2.65f) { SoundAt(P, TEXT("bolt"), Near, 1.f, 0.9f); SoundAt(P, TEXT("stomp"), Near, 0.4f, 1.6f); }
				See = FMath::Lerp(See, FMath::Lerp(HMid + FVector(0.f, 0.f, 14.f), VMid + FVector(0.f, 0.f, 30.f), Turn), 0.6f);
				if (Next > 2.4f)
				{
					S.Prompt = TEXT("F   AFFERRA IL FUCILE"); S.bMineUse = true;
					if (S.bUse || (Test() && Next > 4.4f)) { Phase = 3; Next = 0.f; Hands(P)->Eye(Eye, P->GetView()); Hands(P)->Show(1, true); if (AEyeDoll* D = S.Doll.Get()) { D->HasHandR(false); } Sound(P, TEXT("metal_break"), 0.3f, 1.5f); }
				}
			}
			FRotator Ro = (See - Eye).Rotation();
			if (Phase == 3)
			{
				// la mano sale, si apre, trema, e poi lo stringe davvero
				AEyeStoryHands* H = Hands(P);
				// lui lo spinge verso di te mentre la mano arriva: a meta' strada vi incontrate
				const float Grab = 1.5f, Meet1 = FMath::SmoothStep(0.f, Grab, Next), Pull = FMath::SmoothStep(Grab + 0.25f, Grab + 1.1f, Next);
				const FVector Side = PlantAt();   // alla tua destra: il punto dove lo pianterai
				const FVector Gr = VMid + VDir * (Gun * 0.5f) + Fw * 10.f * Meet1, Dir = FMath::Lerp(VDir, PlantDir(0.f), Pull).GetSafeNormal();
				const FVector G2 = FMath::Lerp(Gr, Side, Pull) + FVector(0.f, 0.f, 8.f * FMath::Sin(Pull * PI)), T2 = G2 - Dir * Gun;
				const float FaceY = Fw.Rotation().Yaw + 180.f, Yw = FaceY + FRotator::NormalizeAxis(-90.f - FaceY) * Pull;
				SetCane(T2, G2, Yw);
				if (Next < Grab) { const float K = FMath::SmoothStep(0.2f, Grab, Next); PalmCane(P, G2, Dir, Yw, FMath::Lerp(4.f, 16.f, K), EEyeGrip::Open, FMath::Lerp(16.f, 3.f, K)); H->Tremble(1.f - 0.5f * K); }
				else { PalmCane(P, G2, Dir, Yw, Next < Grab + 0.2f ? 18.f : 40.f); H->Tremble(0.2f); }
				const FVector Grip = T2;
				if (Next >= Grab && Next - Dt < Grab) { Sound(P, TEXT("reload_mag"), 1.f, 0.75f); Sound(P, TEXT("bolt"), 0.7f, 1.3f); P->Shake(P, Eye, 0.25f, 600.f); B->Arms(EBepeArms::Idle); B->Go(Near + FVector(26.f, -34.f, 0.f), (Eye - Near).Rotation().Yaw); B->Feel(EBepeMood::Happy); }
				Ro = (FMath::Lerp(See, Grip + FVector(-9.f, 0.f, -5.f), 0.8f) - Eye).Rotation();
				if (Next > Grab + 1.5f) { Go(1, Stand); Phase = 0; Next = 0.f; Quiet(); Say(BEPE, TEXT("ADESSO SPINGI. TU SPINGI IL PAVIMENTO, IL PAVIMENTO SPINGE TE. FUNZIONA QUASI SEMPRE."), 4.4f); }
			}
			RiseRot = FMath::RInterpTo(RiseRot, Ro, Dt, 3.2f);
			const FRotator V = RiseRot + FRotator(Pan[1], Pan[0], 0.f) * (Phase == 3 ? 0.f : 1.f) + EyeShots::Hand(S.Clock, 0.55f);
			P->SetView(V.Yaw, V.Pitch); P->SetSeatCam(true, Eye, true, V); S.Zoom = 82.f;
			if (AEyeStoryHands* H = S.Hands.Get()) { H->Eye(Eye, V); }
			break;
		}
		case Stand:
		{
			S.bLock = true; S.Zoom = 82.f;
			P->Teleport(StandAt());
			const FVector Low = WreckEye(), High = Low + FVector(0.f, -30.f, P->GetEyeHeight() - 75.f), Side = PlantAt();
			const float Gun = GunMax - GunMin;
			float Up = 0.f, Shk = 0.f;
			const float Fz = Num(TEXT("alza"), -1.f);
			if (Fz >= 0.f) { Up = Fz; }   // fermo immagine, per regolarla
			else if (Phase == 0 || Phase == 2)
			{
				Next += Dt;
				const bool bDone = Next > 0.8f && Holding(P, Dt, Phase == 0 ? 1.5f : 2.2f, Phase == 0 ? TEXT("TIENI F   ALZATI") : TEXT("TIENI F   ANCORA"));
				Up = FMath::SmoothStep(0.f, 1.f, S.PromptK) * (Phase == 0 ? 0.42f : 0.62f); Shk = S.PromptK;
				if (S.PromptK > 0.05f && FMath::Fmod(S.Clock, 0.5f) < Dt) { Sound(P, TEXT("metal_break"), 0.22f, FMath::FRandRange(0.5f, 0.7f)); }
				if (bDone && Phase == 0)
				{
					// la prima volta la gamba cede
					Phase = 1; Next = 0.f; Sound(P, TEXT("metal_break"), 1.f, 0.8f); Sound(P, TEXT("stomp"), 1.f, 0.8f); S.White = 0.3f; P->Shake(P, Low, 0.8f, 900.f);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Sparks(StandAt() + FVector(-12.f, -26.f, 46.f), FVector(0.f, -0.5f, 0.8f), 34, FLinearColor(0.6f, 0.9f, 1.f), 520.f); FX->Smoke(StandAt() + FVector(-12.f, -20.f, 40.f), 5, 26.f, FLinearColor(0.2f, 0.2f, 0.2f), 1.8f, 60.f); }
					B->Feel(EBepeMood::Scared); B->Arms(EBepeArms::Cover, 1.2f); Quiet(); Say(BEPE, TEXT("AH. QUELLO ERA IL PAVIMENTO CHE SPINGEVA TROPPO. DI NUOVO. PIU' PIANO."), 4.f);
				}
				else if (bDone) { Phase = 3; Quiet(); FilmStand(P); break; }
			}
			else if (Phase == 1)
			{
				Next += Dt;
				Up = 0.42f * (1.f - FMath::InterpEaseIn(0.f, 1.f, FMath::Clamp(Next / 0.35f, 0.f, 1.f), 2.f)) - 0.05f * FMath::Sin(FMath::Clamp(Next - 0.3f, 0.f, 0.5f) * 2.f * PI);
				Shk = FMath::Max(0.f, 1.f - Next);
				if (Next > 2.2f) { Phase = 2; Next = 0.f; B->Feel(EBepeMood::Worried); B->LookFree(); }
			}
			else
			{
				// finita l'inquadratura: sei in piedi
				S.Lame = 1.f; S.bLock = false; S.Screen = EScreen::None; Phase = 0; Next = 0.f; BodyYaw = -90.f; Walk = 0.18f; WalkT = 0.f; Speed = 0.f;
				if (UPointLightComponent* L = KeyLight.Get()) { L->DestroyComponent(); }
				P->SetView(-78.f, -6.f);
				Go(1, Hall, true);
				Quiet(); Say(BEPE, TEXT("IN PIEDI! SEI ALTISSIMO! DA QUI NON TI VEDO LA FINE!"), 3.f);
				Say(BEPE, TEXT("ASPETTA LI'. C'E' ANCHE UN BRACCIO, SUL BANCO."), 3.f);
				B->LookFree(); B->Go(BenchAt() + FVector(-78.f, 10.f, 0.f), 0.f);
				Limping(P, Dt, false);
				break;
			}
			const FVector Eye = FMath::Lerp(Low, High, Up);
			const float Uk = FMath::Clamp(Up / 0.62f, 0.f, 1.f);
			const FRotator Look = FRotator(FMath::Lerp(Num(TEXT("lp0"), -7.f), Num(TEXT("lp1"), -27.f), Uk) - 5.f * Shk, FMath::Lerp(Num(TEXT("ly0"), -66.f), Num(TEXT("ly1"), -54.f), Uk), 5.f * Shk) + EyeShots::Hand(S.Clock, 0.6f) + FRotator(FMath::PerlinNoise1D(S.Clock * 11.f), FMath::PerlinNoise1D(S.Clock * 9.f + 5.f), FMath::PerlinNoise1D(S.Clock * 10.f + 9.f)) * 2.2f * Shk;
			P->SetView(Look.Yaw, Look.Pitch); P->SetSeatCam(true, Eye, true, Look);
			const FVector Dir = (PlantDir(Uk) + FVector(0.05f * FMath::Sin(S.Clock * 13.f) * Shk, 0.f, 0.f)).GetSafeNormal();
			SetCane(Side - Dir * Gun, Side, -90.f);
			AEyeStoryHands* H = Hands(P);
			H->Eye(Eye, Look); H->Show(1, true); PalmCane(P, Side, Dir, -90.f, 40.f); H->Tremble(0.2f + 1.2f * Shk);
			if (AEyeDoll* D = S.Doll.Get())
			{
				D->HasHandR(false); D->Place(WreckAt() + FVector(0.f, 13.f * Uk, 0.f), -90.f);   // gli occhi stanno davanti al collo
				FEyeDollPose A = AEyeDoll::Slumped(), C; C.Pelvis = FVector(38.f, 5.f, -50.f); C.Chest = FRotator(-30.f, 6.f, 4.f); C.Foot[0] = FVector(84.f, -15.f, 4.f); C.Foot[1] = FVector(52.f, 13.f, 4.f);
				D->Pose(FEyeDollPose::Mix(A, C, FMath::Clamp(Up * 1.4f, 0.f, 1.f)));
			}
			break;
		}
		case Hall:
		{
			Limping(P, Dt);
			if (!S.bArmed && !S.bHand)
			{
				// col camminare la gamba ricorda come si fa
				S.Lame = FMath::Clamp(1.f - FMath::Max(0.f, WalkT - 14.f) / 55.f, 0.05f, 1.f);
				if (!bLegTold && WalkT > 34.f) { bLegTold = true; Say(TEXT(""), TEXT("LA GAMBA SI STA RICORDANDO COME SI FA."), 2.6f); }
				if (WalkT > 66.f) { Arm(P); Say(TEXT(""), TEXT("CAMMINO. QUESTO NON E' PIU' UN BASTONE."), 3.f); }
			}
			if (Phase == 0 && !S.bHand && !S.bSent)
			{
				// prende il braccio dal banco e te lo porta
				const FVector Spot0 = BenchAt() + FVector(-78.f, 10.f, 0.f);
				if (FMath::Fmod(S.T, 0.3f) < Dt) { Route(B, Spot0, 0.f); }
				if (S.T > 2.f && (FVector::Dist2D(B->Feet(), Spot0) < 70.f || S.T > 14.f))
				{
					Phase = 1; B->Arms(EBepeArms::Hold); B->Feel(EBepeMood::Proud); SoundAt(P, TEXT("reload_mag"), BenchAt(), 0.8f, 0.7f); B->Beep();
				}
			}
			else if (Phase == 1)
			{
				const float D = (float)FVector::Dist2D(B->Feet(), Me);
				if (D > 184.f || Lane(B->Feet()) != Lane(Me)) { if (FMath::Fmod(S.T, 0.4f) < Dt) { Route(B, Me + (Lane(B->Feet()) == Lane(Me) ? (B->Feet() - Me).GetSafeNormal2D() * 152.f : FVector::ZeroVector), (Me - B->Feet()).Rotation().Yaw); } }
				B->Arms(EBepeArms::Hold);
				if (D < 214.f && Lane(B->Feet()) == Lane(Me) && !S.Lines.Num() && S.T > 4.f)
				{
					S.Prompt = TEXT("F   GUARDA COSA TI HA PORTATO"); S.bMineUse = true;
					if (S.bUse || Test()) { Phase = 2; bAsked = true; Quiet(); S.bLock = true; S.Screen = EScreen::Talk; if (AEyeStoryHands* H = S.Hands.Get()) { H->Show(1, false); } if (AEyeDoll* Dl = S.Doll.Get()) { Dl->HasHead(true); } EyeTalk::Start(EyeTalk::Offer); break; }
				}
				if (S.T > 60.f) { bAsked = true; }
			}
			else if (Phase == 2) { Phase = 3; if (!S.bHand && !S.bSent) { B->Follow(P); } }
			// il braccio sta nelle sue pinze finche' non lo vuoi
			if (Phase >= 1 && !S.bHand)
			{
				const FVector Hd = B->Head(), Fr = (Me - B->Feet()).GetSafeNormal2D();
				for (UStaticMeshComponent* C : { SpareArm.Get(), SpareShell.Get() }) { if (C) { C->SetWorldLocationAndRotation(Hd + Fr * 24.f + FVector::CrossProduct(FVector::UpVector, Fr) * 15.f + FVector(0.f, 0.f, -26.f), FRotationMatrix::MakeFromZX(FVector::CrossProduct(FVector::UpVector, Fr), FVector::UpVector).ToQuat()); } }
			}
			if (Phase >= 3 || S.bHand) { Tapes(P); Chatting(P); }
			// la porta: col fuoco, coi colpi, con le mani
			if (StepN != Hall) { StepN = Hall; DoorWas = DoorLeft(); }
			if (DigT >= 0.f)
			{
				// le macerie si tirano via una manciata alla volta
				DigT += Dt;
				AEyeStoryHands* H = Hands(P);
				const FVector Eye = P->GetEye(); const FRotator V = P->GetView();
				H->Eye(Eye, V); H->Show(1, true);
				const float K = FMath::Clamp(DigT / 0.9f, 0.f, 1.f), R1 = K < 0.45f ? K / 0.45f : 1.f - (K - 0.45f) / 0.55f;
				H->ReachView(1, FMath::Lerp(FVector(24.f, 16.f, -20.f), FVector(52.f, 5.f, -6.f), R1), FRotator(-12.f + 30.f * R1, -14.f, -60.f), K < 0.42f ? EEyeGrip::Open : EEyeGrip::Grab, 16.f);
				if (K >= 1.f) { DigT = -1.f; if (S.bArmed) { NoBody(); } }
			}
			if (FVector::Dist2D(Me, At(HallX - 0.5f, 0.f)) < 190.f && DoorLeft() > 0 && DigT < 0.f && !EyeTalk::On())
			{
				if (Holding(P, Dt, 0.7f, TEXT("TIENI F   SPOSTA LE MACERIE")))
				{
					DigT = 0.f; ++Dug;
					EyeNet::FApplyScope Here;
					int32 N = 0;
					for (int32 z = EyeDeep::DoorH - 1; z >= 0 && N < 11; --z) for (int32 x = HallX; x <= HallX + 2 && N < 11; ++x) for (int32 y = -EyeDeep::DoorY; y <= EyeDeep::DoorY && N < 11; ++y) { if (EyeStory::Get(W, x, y, z) && (x < HallX + 2 || Dug > 2)) { EyeStory::Put(W, x, y, z, 0); ++N; } }
					SoundAt(P, TEXT("collapse"), At(HallX, 0.f, 1.f), 0.7f, 1.4f); P->Shake(P, Me, 0.25f, 900.f);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Debris(At(HallX, 0.f, 2.f), BlockColor(Rubble), 16, FVector(-260.f, 0.f, 120.f), 260.f, 9.f); FX->Smoke(At(HallX, 0.f, 1.f), 4, 60.f, FLinearColor(0.3f, 0.27f, 0.24f), 3.f, 30.f); }
				}
			}
			if (DoorWas > 0 && (DoorLeft() < DoorWas - (S.bArmed ? 5 : 44) || Dug >= 5) && DoorLeft() >= 0)
			{
				OpenDoor(P); DoorWas = 0; Quiet();
				Say(BEPE, S.bSent ? TEXT("BEL COLPO. NON CHE STESSI GUARDANDO.") : (Dug >= 5 ? TEXT("CON LE MANI. ...CIOE', CON LA MANO. RISPETTO.") : TEXT("HAI ROTTO LA PORTA! IO DI SOLITO LE RIPARO. QUESTA PERO' ERA BRUTTA.")), 4.f);
			}
			if (X > HallX + 3.f)
			{
				if (!S.bArmed) { Arm(P); Say(TEXT(""), TEXT("REGGE. IL BASTONE PUO' TORNARE UN FUCILE."), 3.f); }
				if (!S.bSent) { B->Follow(P); }
				Go(1, Power, true); Phase = 0; Next = 0.f;
				if (!S.bSent) { B->Feel(EBepeMood::Surprised); Say(BEPE, TEXT("LA SALA DI CONTROLLO. LA' C'E' UNA LEVA. NON L'HO MAI TIRATA. HO LE BRACCIA CORTE."), 4.6f); }
			}
			break;
		}
		case Power:
		{
			Tapes(P);
			const FVector Stay = At(LeverX, 0.f) + FVector(-86.f, 0.f, 2.f);
			if (Phase == 0)
			{
				Chatting(P);
				if (FVector::Dist2D(Me, Stay) < 130.f && !EyeTalk::On() && !S.bLock)
				{
					S.Prompt = TEXT("F   AFFERRA LA LEVA"); S.bMineUse = true;
					if (S.bUse || (Test() && S.T > 3.f))
					{
						Phase = 1; Next = 0.f; S.bLock = true; S.Screen = EScreen::Eyes; S.Lids = 0.f; S.Boot.Reset(); Quiet();
						RiseFrom = P->GetEye(); RiseRot = P->GetView(); if (S.bSent) { SentSay = 30.f; } else { const FVector Bs = At(LeverX, 0.f) + FVector(-60.f, 105.f, 0.f); B->Go(Bs, -30.f); B->Look(Handhold() + FVector(0.f, 0.f, 50.f)); }
						Hands(P)->Eye(RiseFrom, RiseRot); Hands(P)->Show(1, true); if (S.bHand) { Hands(P)->Show(0, true); }
					}
				}
				break;
			}
			S.bLock = true; Next += Dt; S.Zoom = 78.f;
			P->Teleport(Stay);
			AEyeStoryHands* H = Hands(P);
			if (Phase == 1 || Phase == 2)
			{
				if (Phase == 1 && Next > 1.0f) { Phase = 2; Sound(P, TEXT("bolt"), 0.7f, 0.9f); }
				if (Phase == 2)
				{
					// resiste, poi va tutta insieme
					const bool bDone = Holding(P, Dt, 1.9f, TEXT("TIENI F   TIRA"));
					Lever = FMath::FInterpTo(Lever, 0.34f * FMath::Pow(S.PromptK, 1.6f) + 0.012f * S.PromptK * FMath::PerlinNoise1D(S.Clock * 21.f), Dt, 14.f);
					if (S.PromptK > 0.1f && FMath::Fmod(S.Clock, 0.42f) < Dt) { Sound(P, TEXT("metal_break"), 0.25f + 0.3f * S.PromptK, 0.45f + 0.25f * S.PromptK); }
					H->Tremble(1.4f * S.PromptK);
					if (bDone) { Phase = 3; Next = 0.f; }
				}
			}
			else if (Phase == 3)
			{
				const float Was = Next - Dt;
				Lever = FMath::Lerp(0.34f, 1.f, FMath::InterpEaseIn(0.f, 1.f, FMath::Clamp(Next / 0.34f, 0.f, 1.f), 2.2f));
				if (Was < 0.34f && Next >= 0.34f)
				{
					Sound(P, TEXT("bolt"), 1.f, 0.45f); Sound(P, TEXT("explosion_far"), 0.8f, 1.2f); Sound(P, TEXT("power_hack"), 1.f, 0.6f); S.White = 0.7f; P->Shake(P, Me, 1.f, 900.f);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { for (float Y : { -16.f, 16.f }) { FX->Sparks(Handhold() + FVector(14.f, Y, 0.f), FVector(-0.3f, 0.f, 1.f), 40, FLinearColor(0.6f, 0.88f, 1.f), 700.f); } FX->Flash(Handhold(), FLinearColor(0.6f, 0.85f, 1.f), 14.f, 1200.f, 0.4f); }
				}
				if (Next > 1.3f) { Phase = 4; Next = 0.f; Sound(P, TEXT("factory_hum"), 1.f, 0.7f); H->Tremble(0.1f); }
			}
			else if (Phase == 4)
			{
				// le serrande salgono, una lama di buio alla volta
				if (Shut < 6 && Next > 0.3f + Shut * 0.52f) { EyeNet::FApplyScope Here; Shutters(Shut); ++Shut; Sound(P, TEXT("metal_break"), 0.55f, 0.5f + 0.04f * Shut); P->Shake(P, Me, 0.2f, 700.f); if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Smoke(At(58.f, 0.f, Shut), 6, 90.f, FLinearColor(0.3f, 0.28f, 0.25f), 3.f, -30.f); } }
				if (Next > 1.5f) { H->Show(0, false); H->Show(1, false); }
				if (Next > 4.6f) { Go(1, Reveal); Phase = 0; FilmCity(P); break; }
			}
			if (UStaticMeshComponent* Q = Handle.Get()) { Q->SetWorldLocationAndRotation(Handhold(), FRotator(FMath::Lerp(-34.f, 62.f, Lever), 0.f, 0.f)); }
			const float In = FMath::SmoothStep(0.f, 0.8f, Phase == 1 ? Next : 1.f), Lean = Phase >= 3 ? 1.f : S.PromptK, Free1 = Phase == 4 ? FMath::SmoothStep(0.f, 2.6f, Next) : 0.f;
			const FVector Eye = FMath::Lerp(RiseFrom, Stay + FVector(-16.f * Lean + 14.f * Free1, 0.f, P->GetEyeHeight() - 9.f * Lean * (1.f - Free1)), In);
			const FRotator Aim = FMath::Lerp((Bar(0.f) - Eye).Rotation() * 0.72f, FRotator(-1.f, 0.f, 0.f), Free1);
			const FRotator Look = FMath::Lerp(FRotator(FRotator::NormalizeAxis(RiseRot.Pitch), FRotator::NormalizeAxis(RiseRot.Yaw), 0.f), Aim, In) + EyeShots::Hand(S.Clock, 0.5f) + FRotator(FMath::PerlinNoise1D(S.Clock * 12.f), FMath::PerlinNoise1D(S.Clock * 10.f + 5.f), 0.f) * 1.8f * (Phase == 2 ? S.PromptK : 0.f);
			P->SetView(Look.Yaw, Look.Pitch); P->SetSeatCam(true, Eye, true, Look);
			H->Eye(Eye, Look);
			const FRotator Lv(FMath::Lerp(-34.f, 62.f, Lever), 0.f, 0.f);
			const FQuat Hq = FRotationMatrix::MakeFromXZ(Lv.RotateVector(FVector(1.f, 0.f, 0.55f)), Lv.RotateVector(FVector(0.55f, 0.f, -1.f))).ToQuat();
			for (int32 s = 0; s < 2; ++s)
			{
				if (!H->Shown(s) || Phase == 4) { continue; }
				const FVector Pt = Bar(s ? 7.5f : -7.5f) - Hq.GetAxisZ() * 3.f - Hq.GetAxisX() * 2.f;
				H->Reach(s, Phase == 1 && Next < 0.75f ? Pt - Lv.RotateVector(FVector(9.f, 0.f, -5.f)) : Pt, Hq, Phase == 1 && Next < 0.75f ? EEyeGrip::Open : EEyeGrip::Fist, Phase == 1 ? 7.f : 45.f);
			}
			break;
		}
		case Reveal:
		{
			// finito il filmato: la citta' e' tua
			NoBody(); AllCityLights(P);
			if (UPointLightComponent* L = KeyLight.Get()) { L->DestroyComponent(); }
			if (!EyeDeep::Power()) { EyeDeep::Relight(W); }
			P->SetSeatCam(false); P->Teleport(At(73.4f, 0.f, 0.1f)); P->SetView(0.f, -2.f);
			S.bLock = false; S.Screen = EScreen::None;
			B->LookFree(); B->Place(At(73.5f, 1.5f), 0.f); if (!S.bSent) { B->Follow(P); } else { B->Go(At(66.f, 6.f), 0.f); }
			EyeDescent::Dress(P); EyeDescent::Muster(P, true);
			Go(1, City, true);
			Say(BEPE, TEXT("LA', IN FONDO, LA LUCE VERA. E' UN BUCO. LO CHIAMANO POZZO. LASSU' SI ESCE."), 4.6f);
			if (!S.bSent) { Say(BEPE, TEXT("SI PUO' SALIRE ANCHE DALLA TORRE. O DAL PARCHEGGIO. O SCAVI TU. CHIEDIMI E TE LO SEGNO."), 5.f); }
			break;
		}
		default: EyeDescent::Tick(P, W, Dt); break;
		}
	}

	void Play(AEyeSurvivor* P, AEyeVoxelWorld* W)
	{
		static int32 Seen = -1; static float ShotT = 0.f;
		if (Seen != S.Step) { Seen = S.Step; ShotT = 0.f; }
		const float Was = ShotT, Dt = FMath::Min(P->GetWorld()->GetDeltaSeconds(), 0.1f); ShotT += Dt;
		auto Once2 = [&](float T) { return Was < T && ShotT >= T; };
		auto Check = [](bool bOk, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), What); };
		static const FString How = []() { FString Q; FParse::Value(FCommandLine::Get(), TEXT("EyeStrada="), Q); return Q; }();   // pozzo, bugia, torre, parcheggio, scavo; via: manda via B-E-P-E
		static bool bInit = false;
		if (!bInit) { bInit = true; EyeTalk::GWant = How.Contains(TEXT("via")) ? 270 : 0; EyeTalk::GPrefer = How.Contains(TEXT("bugia")) ? TEXT("[BUGIA]") : TEXT("[VERITA']"); }
		// una foto ogni tanto dentro i dialoghi, i filmati e la scena del braccio
		static float TalkT = 0.f, FilmT = 0.f, MtT = 0.f; static int32 Shots = 0, Films = 0;
		if (EyeTalk::On()) { const float Tw = TalkT; TalkT += Dt; for (float T : { 1.6f, 6.f, 14.f }) { if (Tw < T && TalkT >= T && Shots < 30) { Snap(*FString::Printf(TEXT("d%02d_%s"), Shots++, EyeTalk::View().Rows.Num() ? TEXT("scelta") : TEXT("frase"))); } } } else { TalkT = 0.f; }
		if (EyeShots::On()) { const float Tw = FilmT; FilmT += Dt; if (FMath::FloorToInt(Tw / 1.4f) != FMath::FloorToInt(FilmT / 1.4f)) { Snap(*FString::Printf(TEXT("f%02d_passo%d_ripresa%d"), Films++, S.Step, EyeShots::Shot())); } }
		if (MountT >= 0.f) { const float Tw = MtT; MtT = MountT; for (float T : { 0.9f, 2.2f, 3.3f, 5.6f, 6.3f, 7.4f, 8.4f }) { if (Tw < T && MtT >= T) { Snap(*FString::Printf(TEXT("m_braccio%02d"), FMath::RoundToInt(T * 10.f))); } } }
		switch (S.Step)
		{
		case EyeAwakening::Boot: if (Once2(4.f)) { Snap(TEXT("01nero")); } S.bAny = ShotT > 5.f && FMath::Fmod(ShotT, 0.7f) < 0.05f; break;
		case Cams:
			if (Once2(3.5f)) { Snap(TEXT("02camera1")); }
			S.Move.Y = (ShotT > 5.f && ShotT < 5.2f) || (ShotT > 10.f && ShotT < 10.2f) || (ShotT > 13.f && ShotT < 13.2f) || (ShotT > 14.5f && ShotT < 14.7f) || (bPower && ShotT > 24.f && ShotT < 24.2f) || (bPower && ShotT > 25.f && ShotT < 25.2f) ? 1.f : 0.f;
			if (Once2(9.f)) { Snap(TEXT("03camera2")); } if (Once2(12.5f)) { Snap(TEXT("04camera3")); } if (Once2(14.2f)) { Snap(TEXT("05camera4")); } if (Once2(18.2f)) { Snap(TEXT("06crollo")); } if (Once2(23.f)) { Snap(TEXT("07luce")); }
			if (Once2(26.4f)) { Snap(TEXT("08corpo")); }
			break;
		case Rise: if (Once2(3.2f)) { Snap(TEXT("09occhi")); } if (Once2(5.1f)) { Snap(TEXT("10salda")); } if (Once2(6.7f)) { Snap(TEXT("10mano1")); } if (Once2(8.2f)) { Snap(TEXT("10mano2")); } break;
		case Crutch: if (Once2(1.5f)) { Snap(TEXT("11cerca")); } { static int32 Q = 0; if (Phase == 1 && Q == 0 && Next > 1.f) { ++Q; Snap(TEXT("11trascina")); } if (Phase == 2 && Q == 1 && Next > 1.4f) { ++Q; Snap(TEXT("11offre")); } if (Phase == 3 && Q == 2 && Next > 1.1f) { ++Q; Snap(TEXT("11allunga")); } if (Phase == 3 && Q == 3 && Next > 1.75f) { ++Q; Snap(TEXT("11stringe")); } if (Phase == 3 && Q == 4 && Next > 2.7f) { ++Q; Snap(TEXT("11tiene")); } } break;
		case Stand: { static int32 Q = 0; if (Phase == 0 && Q == 0 && S.PromptK > 0.7f) { ++Q; Snap(TEXT("12spinge")); } if (Phase == 1 && Q == 1 && Next > 0.3f) { ++Q; Snap(TEXT("12cade")); } if (Phase == 2 && Q == 2 && S.PromptK > 0.8f) { ++Q; Snap(TEXT("12ancora")); } } break;
		case Hall:
			// zoppica davvero, coi tasti: verso B-E-P-E e poi verso la porta
			S.bWalkTest = !S.bLock && !EyeTalk::On() && MountT < 0.f && ShotT > 1.f && (Phase < 1 ? ShotT < 2.6f : (S.bHand || S.bSent) && X0(P) < 38.2f);
			if (Once2(0.7f)) { Snap(TEXT("13inpiedi")); } if (Once2(1.6f)) { P->SetView(-60.f, -52.f); } if (Once2(2.2f)) { Snap(TEXT("13gambe")); P->SetView(0.f, -4.f); }
			if ((S.bHand || S.bSent) && MountT < 0.f && !EyeTalk::On())
			{
				static float Af = 0.f; const float Aw = Af; Af += Dt;
				if (Aw < 0.3f && Af >= 0.3f) { const FVector To = At(HallX, 0.f, 2.f) - P->GetEye(); P->SetView(To.Rotation().Yaw, -6.f); }
				if (Aw < 2.f && Af >= 2.f) { Snap(TEXT("14cammina")); if (S.bHand) { Check(!(P->GetLostLimbs() & 1), TEXT("il braccio sinistro c'e'")); Check(P->GetGunIndex() == RifleSlot, TEXT("il bastone e' un fucile")); } else { Check(S.Lame > 0.f, TEXT("senza braccio si zoppica con la stampella")); } }
				if (S.bHand && Af > 3.f && DoorLeft() > 0) { P->Teleport(At(33.f, 0.f, 0.1f)); P->SetView(0.f, -3.f); S.bQuick = FMath::Fmod(Af, 1.6f) < 0.05f; }
				if (S.bHand && Aw < 4.7f && Af >= 4.7f) { Snap(TEXT("14fuoco")); }
				if (S.bSent && Af > 4.f && X0(P) < 38.f) { P->Teleport(At(38.4f, 0.f, 0.1f)); P->SetView(0.f, -8.f); }
				if (S.bSent && Aw < 6.f && Af >= 6.f) { Snap(TEXT("14macerie")); }
				if (DoorLeft() == 0 && Af > 6.f) { P->Teleport(At(45.f, 0.f, 0.1f)); P->SetView(0.f, -4.f); }
			}
			break;
		case Power:
			S.bWalkTest = false;
			if (Once2(1.6f)) { Snap(TEXT("15controllo")); } if (Once2(2.4f)) { P->Teleport(At(LeverX, 0.f) + FVector(-96.f, 0.f, 2.f)); P->SetView(0.f, -16.f); }
			{ static int32 Q = 0; if (Phase == 2 && Q == 0 && Next > 1.3f) { ++Q; Snap(TEXT("16leva")); } if (Phase == 3 && Q == 1 && Next > 0.4f) { ++Q; Snap(TEXT("16scatto")); } if (Phase == 4 && Q == 2 && Next > 2.2f) { ++Q; Snap(TEXT("17serrande")); } }
			break;
		default: S.bWalkTest = false; if (S.Step >= City) { EyeDescent::Play(P, W, ShotT, Was); } break;
		}
	}
}
