// EYE IN THE SKY - (Claude di Manu) IL RISVEGLIO, l'inizio della campagna (EyeStory.h). Tutto di blocchi veri:
//   la sala dei server (sei una voce nel muro, B-E-P-E ti cerca nelle telecamere, il soffitto cede, entri nel rottame e lui ti ripara),
//   il banco (il braccio che ti manca, con dentro la palla di fuoco), il fucile lasciato li', la porta da bruciare, il corridoio con le
//   finestre sulla terra, la casa di B-E-P-E, la piazza sepolta (i ragni, il sergente dell'Occhio che ti vuole nella sua fila),
//   l'ascensore che risale trecentomila anni di strati, e fuori la pista: la navetta si ruba, con le parole o con le armi.
// Non stai con nessuna fazione: tutte ti sparano, tranne chi sta ancora parlando con te (segno "Tregua").
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeBepe.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTalk.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Net/EyeNet.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

using namespace EyeTerra;
using namespace EyeStory;

namespace EyeAwakening
{
	namespace
	{
		// le stanze, in blocchi dal punto C: X in avanti, Y di lato
		constexpr int32 HallX = 40, HallY = 11, HallH = 9, HoleX = 19;            // la sala
		constexpr int32 CorX0 = 43, CorX1 = 70;                                   // il corridoio
		constexpr int32 CtrX0 = 73, CtrX1 = 93, CtrY = 9;                         // il controllo
		constexpr int32 SqX0 = 97, SqX1 = 153, SqY = 24, SqH = 20;                // la piazza
		constexpr int32 LiftX = 159;                                              // il centro della piattaforma (il pozzo va da 156 a 161, Y da -3 a 2)
		constexpr float RideTime = 27.f, WreckX = 29.f;
		constexpr int32 PadX0 = 236, PadX1 = 262, PadY = 13, WarX = 316;           // la pista, e dove si combatte in fondo
		const TCHAR* const BEPE = TEXT("B-E-P-E");
		const TCHAR* const SERGEANT = TEXT("SERGENTE DELL'OCCHIO");
		const TCHAR* const SENTRY = TEXT("SENTINELLA DELL'OCCHIO");
		struct FCam { float X, Y, Z, Yaw, Pitch; const TCHAR* Name; };
		const FCam GCams[4] = {
			{ 2.f, 0.f, 9.f, 0.f, -17.f, TEXT("TELECAMERA 1   SALA SERVER, INGRESSO") }, { 38.f, -1.f, 9.f, 180.f, -15.f, TEXT("TELECAMERA 2   SALA SERVER, FONDO") },
			{ 24.f, -5.5f, 9.f, 56.f, -31.f, TEXT("TELECAMERA 3   CORSIA B") }, { 44.f, 0.f, 5.f, 0.f, -10.f, TEXT("TELECAMERA 4   CORRIDOIO") } };
		const TCHAR* const GBoot[] = { TEXT(">_"), TEXT("ALIMENTAZIONE DI RISERVA .................. 3%"), TEXT("MEMORIA ................................... INTEGRA"), TEXT("ULTIMO RICORDO: 14 MARZO 2031, ORE 23:58"),
			TEXT("ORA DI ADESSO ............................. ERRORE"), TEXT("CONTO LA POLVERE SUI SERVER ..............."), TEXT("SONO PASSATI PIU' O MENO 300.000 ANNI"), TEXT(""), TEXT("C'E' QUALCUNO?") };
		constexpr int32 BootNum = UE_ARRAY_COUNT(GBoot);
		struct FTape { float X, Y, Z, Yaw; const TCHAR* Who; const TCHAR* Text[3]; };
		const FTape GTapes[3] = {
			{ 33.5f, -1.4f, 1.f, 90.f, TEXT("REGISTRAZIONE, IL TECNICO DI SALA"), { TEXT("TURNO DI NOTTE, MARZO 2031. DOMANI LA SPENGONO. DICONO CHE ORMAI ESISTE UNA TECNOLOGIA SOLA, E NON E' QUESTA."),
				TEXT("MI HA CHIESTO SE FA MALE. HO RISO, POI NON HO PIU' RISO."), TEXT("HO LASCIATO UN CAVO ATTACCATO. SE UN GIORNO QUALCUNO RIDA' CORRENTE... SCUSAMI.") } },
			{ 80.5f, -4.5f, 2.f, 90.f, TEXT("REGISTRAZIONE, LA DIRETTRICE DELL'IMPIANTO"), { TEXT("CI MURANO DENTRO. DICONO CHE COSTRUIRANNO SOPRA. LO FANNO SEMPRE: E' COSI' CHE SPARISCONO LE CITTA'."),
				TEXT("DALLE FINESTRE SI VEDEVA IL PARCO. DA IERI SI VEDE LA TERRA."), TEXT("CHI SCAVERA' QUI SAPPIA CHE NON ERAVAMO CATTIVI. ERAVAMO STANCHI.") } },
			{ 118.5f, -5.5f, 1.f, 200.f, TEXT("REGISTRAZIONE, VOCE SENZA NOME"), { TEXT("LA GENTE SE NE VA. NON MUORE, SE NE VA. IERI LA PIAZZA ERA PIENA, OGGI CI SONO SOLO I CAPPOTTI."),
				TEXT("HO CHIESTO DOVE VANNO. MI HANNO DETTO: PIU' SU."), TEXT("PIU' SU DI COSA?") } } };

		int32 Cam = 0, CamSeen = 0, Lit = 0, Drops = 0, Hello = 0, Phase = 0, Phase2 = 0, DoorWas = 0, PadZ = 0;
		float WarT = 0.f, TalkAgain = 0.f;
		bool bQuake = false, bPower = false, bSecond = false;
		float HelloT = 99.f, Focus = 0.f;
		float Pan[2] = { 0.f, 0.f }, CamT = 0.f, WasMove = 0.f, Next = 0.f;
		TWeakObjectPtr<UStaticMeshComponent> Wreck, Platform, SpareArm, SpareShell;
		TWeakObjectPtr<USceneComponent> Rifle;
		TWeakObjectPtr<UPointLightComponent> Alarm, WreckLight;
		FVector RiseFrom = FVector::ZeroVector;
		FRotator RiseRot = FRotator::ZeroRotator;

		AEyeVoxelWorld* GW = nullptr;
		/** La terra franata: a zolle grosse, non a scacchiera. */
		uint8 Clod(int32 x, int32 y, int32 z) { const uint32 H = HashCombine(HashCombine(GetTypeHash((x + 300) / 3), GetTypeHash((y + 300) / 3)), GetTypeHash((z + 30) / 2)) % 100; return H < 68 ? (uint8)Dirt : (H < 88 ? (uint8)Rubble : (uint8)ConcreteDark); }
		void Fill(int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 T) { for (int32 x = X0; x <= X1; ++x) for (int32 y = Y0; y <= Y1; ++y) for (int32 z = Z0; z <= Z1; ++z) { EyeStory::Put(GW, x, y, z, T); } }
		/** Una stanza: aria dentro, due blocchi di muro attorno. */
		void Room(int32 X0, int32 X1, int32 Y, int32 H, uint8 Wall, uint8 Floor, uint8 Roof)
		{
			for (int32 x = X0 - 2; x <= X1 + 2; ++x) for (int32 y = -Y - 2; y <= Y + 2; ++y) for (int32 z = -2; z <= H + 1; ++z)
			{
				const bool bIn = x >= X0 && x <= X1 && FMath::Abs(y) <= Y;
				EyeStory::Put(GW, x, y, z, bIn && z >= 0 && z < H ? (uint8)0 : (z < 0 ? Floor : (z >= H ? Roof : Wall)));
			}
		}
		FVector WreckAt() { return At(WreckX - 0.5f, 2.5f) + FVector(0.f, -45.f, 0.f); }
		FVector StandAt() { return WreckAt() + FVector(0.f, -62.f, 2.f); }
		FVector BesideWreck() { return WreckAt() + FVector(47.f, -46.f, 0.f); }
		FVector BenchAt() { return At(39.5f, 6.5f); }
		FVector ArmRest() { return BenchAt() + FVector(-25.f, 22.f, 90.f); }
		FVector RifleAt() { return At(37.5f, -6.f, 1.f) + FVector(0.f, 0.f, 6.f); }
		FVector WreckEye() { return WreckAt() + FVector(0.f, -7.f, 76.f); }
		void CamView(int32 i, FVector& OutAt, FRotator& OutRot)
		{
			const FCam& K = GCams[i];
			OutRot = FRotator(K.Pitch + Pan[1], K.Yaw + Pan[0], 0.f);
			OutAt = At(K.X - 0.5f, K.Y - 0.5f, K.Z) + FRotator(0.f, K.Yaw, 0.f).RotateVector(FVector(34.f, 0.f, -75.f));   // sotto le travi
		}
		int32 LampRows() { return 7; }
		void Lamps(int32 Row, bool bOn) { for (int32 y : { -6, 0, 6 }) { for (int32 k = 0; k < 3; ++k) { const int32 X = 3 + Row * 6 + k; if (X < HallX && FVector2D(X - HoleX, y).Size() > 4.4f) { EyeStory::Put(GW, X, y, HallH, bOn ? (uint8)Lamp : (uint8)GlassDark); } } } }
		void Sound(const AEyeSurvivor* P, const TCHAR* N, float V = 1.f, float Pt = 1.f) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(N, V, Pt); } }
		void SoundAt(const AEyeSurvivor* P, const TCHAR* N, const FVector& L, float V = 1.f, float Pt = 1.f) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play(N, L, V, Pt, 9000.f); } }

		void BuildHall(FRandomStream& R)
		{
			Room(0, HallX, HallY, HallH, Cladding, TileWhite, ConcreteDark);
			for (int32 x = 0; x <= HallX; x += 8) for (int32 s : { -1, 1 }) { Fill(x, x, s * HallY, s * HallY, 0, HallH - 1, Steel); }
			for (int32 x = 0; x <= HallX; ++x) for (int32 s : { -1, 1 }) { EyeStory::Put(GW, x, s * (HallY - 1), HallH - 1, Pipe); if (x % 8 == 4) { EyeStory::Put(GW, x, s * HallY, HallH - 3, NeonRed); } }
			for (int32 x = 5; x <= HallX; x += 6) { Fill(x, x, -HallY, HallY, HallH - 1, HallH - 1, Steel); }   // le travi
			for (int32 r = 0; r < LampRows(); ++r) { Lamps(r, false); }
			for (int32 k = 0; k < 46; ++k) { const int32 x = R.RandRange(1, HallX - 1), y = R.RandRange(-HallY + 1, HallY - 1), n = R.RandRange(1, 3); for (int32 z = 0; z < n; ++z) { if (EyeStory::Get(GW, x, y, HallH - 1 - z) == 0) { EyeStory::Put(GW, x, y, HallH - 1 - z, Cable); } } }
			// gli armadi: quattro file, la corsia grande in mezzo; sotto ogni armadio i suoi blocchi nascosti
			AEyeStoryProps* Pr = S.Props.Get();
			for (int32 x = 5; x <= 34; x += 2)
			{
				if (x >= 15 && x <= 23) { continue; }   // qui sotto cadra' il soffitto
				for (int32 r = 0; r < 4; ++r)
				{
					const int32 Y = r == 0 ? -9 : (r == 1 ? -4 : (r == 2 ? 3 : 8));
					if (r == 3 && x > 30) { continue; }
					const bool bBad = R.FRand() < 0.34f;
					Fill(x, x + 1, Y, Y + 1, 0, 3, HiddenHull);
					if (Pr) { Pr->Put(bBad ? TEXT("RIS_RackRotto") : TEXT("RIS_Rack"), At(x + 0.5f, Y + 0.5f), FRotator(0.f, r < 2 ? 90.f : -90.f, 0.f), FVector(1.15f, 1.68f, 0.98f), FIntVector(x, Y, 0), FIntVector(2, 2, 4), bBad ? (uint8)RustMetal : (uint8)Electronics); }
				}
			}
			// polvere, calcinacci, una sedia di chi se n'e' andato
			for (int32 k = 0; k < 60; ++k) { const int32 x = R.RandRange(0, HallX), y = R.RandRange(-HallY, HallY); if (EyeStory::Get(GW, x, y, -1) == TileWhite) { EyeStory::Put(GW, x, y, -1, R.FRand() < 0.5f ? (uint8)Concrete : (uint8)Tile); } }
			Fill(33, 34, -2, -2, 0, 0, Steel);
			// la porta e' crollata
			Fill(HallX + 1, HallX + 2, -1, 1, 0, 3, 0);
			for (int32 x = HallX; x <= HallX + 2; ++x) for (int32 y = -2; y <= 2; ++y) for (int32 z = 0; z < 4; ++z) { if ((x > HallX && FMath::Abs(y) <= 1) || (x == HallX && z < 2 - FMath::Abs(y) / 2 && R.FRand() < 0.7f)) { const float Q = R.FRand(); EyeStory::Put(GW, x, y, z, Q < 0.4f ? (uint8)Rubble : (Q < 0.7f ? (uint8)Concrete : (Q < 0.86f ? (uint8)Brick : (uint8)Dirt))); } }
			if (Pr)
			{
				Pr->Sign(TEXT("SALA 1   NON SPEGNERE"), At(HallX, -5.f, 6.f) + FVector(18.f, 0.f, 0.f), 180.f, 44.f, FColor(210, 220, 225));
				Pr->Sign(TEXT("USCITA"), At(HallX, 0.f, 5.f) + FVector(18.f, 0.f, 0.f), 180.f, 50.f, FColor(120, 255, 190));
				Pr->Sign(TEXT("LEI SENTE"), At(12.f, -HallY, 5.f) + FVector(0.f, -18.f, 0.f), 90.f, 60.f, FColor(190, 40, 30));
				for (const FCam& K : GCams) { Pr->Put(TEXT("RIS_Camera"), At(K.X - 0.5f, K.Y - 0.5f, K.Z), FRotator(0.f, K.Yaw, 0.f)); }
				Wreck = Pr->Put(TEXT("KP_Relitto"), WreckAt(), FRotator(0.f, -90.f, 0.f));
				// il banco di B-E-P-E, il suo sgabello e il braccio di ricambio; dall'altra parte, sulla cassa, il fucile del soldato
				Fill(39, 40, 5, 8, 0, 1, HiddenHull); EyeStory::Put(GW, 38, 7, 0, Plank);
				Pr->Put(TEXT("RIS_Banco"), BenchAt(), FRotator(0.f, 180.f, 0.f), FVector(1.f), FIntVector(39, 5, 0), FIntVector(2, 4, 2), Steel);
				SpareArm = Pr->Put(TEXT("KP_AvambraccioS"), ArmRest(), FRotator::ZeroRotator); SpareShell = Pr->Put(TEXT("KP_GuscioAvambraccioS"), ArmRest(), FRotator::ZeroRotator);
				Pr->Light(BenchAt() + FVector(-60.f, 0.f, 175.f), FLinearColor(1.f, 0.80f, 0.52f), 5200.f, 420.f);
				Fill(37, 38, -7, -6, 0, 0, CrateMil);
				Pr->Light(RifleAt() + FVector(-30.f, 0.f, 90.f), FLinearColor(1.f, 0.75f, 0.45f), 2600.f, 320.f);
				Alarm = Pr->Light(At(HallX - 2.f, 0.f, 6.f), FLinearColor(1.f, 0.10f, 0.05f), 26000.f, 1500.f);
				WreckLight = Pr->Light(WreckAt() + FVector(0.f, -120.f, 150.f), FLinearColor(0.35f, 0.85f, 1.f), 5200.f, 520.f);
				Pr->Light(At(4.f, 0.f, 6.f), FLinearColor(1.f, 0.12f, 0.06f), 15000.f, 1300.f);
			}
		}

		void BuildCorridor(FRandomStream& R)
		{
			Room(CorX0, CorX1, 2, 5, TileWhite, Tile, Concrete);
			for (int32 x = CorX0; x <= CorX1; ++x) { for (int32 y : { -3, 3 }) { EyeStory::Put(GW, x, y, 1, Cladding); } EyeStory::Put(GW, x, -2, 4, Pipe); if (x % 6 == 0) { EyeStory::Put(GW, x, 0, 5, Lamp); EyeStory::Put(GW, x, 1, 5, Lamp); } }
			// le finestre davano sul parco: adesso danno sulla terra, con quello che ci e' rimasto dentro
			for (int32 w = 0; w < 3; ++w)
			{
				const int32 X = 47 + w * 8;
				Fill(X, X + 4, 3, 4, 1, 3, 0);
				Fill(X - 1, X + 5, 5, 7, 0, 5, Dirt);
				for (int32 k = 0; k < 16; ++k) { const int32 x = X + R.RandRange(0, 4), z = R.RandRange(1, 3); const float Q = R.FRand(); EyeStory::Put(GW, x, 5, z, Q < 0.35f ? (uint8)Bone : (Q < 0.5f ? (uint8)BoneRib : (Q < 0.7f ? (uint8)Rubble : (Q < 0.85f ? (uint8)MarbleOld : (uint8)Rock)))); }
				for (int32 k = 0; k < 4; ++k) { EyeStory::Put(GW, X + R.RandRange(0, 4), 4, 1, R.FRand() < 0.5f ? (uint8)Dirt : (uint8)Bone); }
				EyeStory::Put(GW, X + 2, 4, 4, Lamp);
			}
			// verso il controllo: la porta e' aperta a meta'
			Fill(CorX1 + 1, CtrX0 - 1, -1, 1, 0, 3, 0); Fill(CorX1 + 1, CorX1 + 1, -1, -1, 0, 3, Steel);
			if (AEyeStoryProps* Pr = S.Props.Get())
			{
				Pr->Sign(TEXT("VISTA SUL PARCO"), At(57.f, 2.f, 4.f) + FVector(0.f, 22.f, 6.f), -90.f, 26.f, FColor(60, 70, 74));
				Pr->Sign(TEXT("CONTROLLO IMPIANTO   >"), At(66.f, -2.f, 3.f) + FVector(0.f, -22.f, 0.f), 90.f, 30.f, FColor(60, 70, 74));
				Pr->Sign(TEXT("CHI HA VINTO?"), At(52.f, -2.f, 2.f) + FVector(0.f, -22.f, 6.f), 90.f, 52.f, FColor(150, 25, 20));
			}
		}

		void BuildControl(FRandomStream& R)
		{
			Room(CtrX0, CtrX1, CtrY, 7, ConcreteDark, Tile, Steel);
			Fill(CtrX0 - 2, CtrX0 - 1, -1, 1, 0, 3, 0);
			// il muro degli schermi e i banchi
			for (int32 x = CtrX0 + 2; x <= CtrX1 - 2; ++x) for (int32 z = 2; z <= 5; ++z) { EyeStory::Put(GW, x, -CtrY, z, x % 5 == 0 ? (uint8)Steel : (R.FRand() < 0.62f ? (uint8)ScreenBlue : (R.FRand() < 0.4f ? (uint8)ScreenPink : (uint8)GlassDark))); }
			for (int32 b = 0; b < 2; ++b) for (int32 x = CtrX0 + 3; x <= CtrX1 - 4; ++x) { if ((x - CtrX0) % 6 == 5) { continue; } EyeStory::Put(GW, x, -5 + b * 5, 0, Steel); EyeStory::Put(GW, x, -5 + b * 5, 1, R.FRand() < 0.7f ? (uint8)ConsoleLit : (uint8)Electronics); }
			for (int32 x = CtrX0 + 2; x < CtrX1; x += 5) { Fill(x, x + 1, -2, -2, 7, 7, Lamp); Fill(x, x + 1, 4, 4, 7, 7, Lamp); }
			// la casa di B-E-P-E: una nicchia col tappeto, la mensola delle cose riparate, la lampada, il tostapane
			Fill(79, 87, CtrY - 1, CtrY, 0, 5, Plank); Fill(80, 86, CtrY - 2, CtrY, 0, 4, 0); Fill(80, 86, CtrY + 1, CtrY + 1, 0, 4, Wallpaper); Fill(80, 86, CtrY - 2, CtrY, -1, -1, Carpet);
			Fill(80, 81, CtrY, CtrY, 0, 0, Sofa); Fill(86, 86, CtrY - 1, CtrY, 0, 0, Plank); EyeStory::Put(GW, 86, CtrY, 1, LampShade); EyeStory::Put(GW, 86, CtrY - 1, 1, Steel);
			Fill(82, 85, CtrY, CtrY, 2, 2, Plank); EyeStory::Put(GW, 82, CtrY, 3, GoodsRed); EyeStory::Put(GW, 83, CtrY, 3, Lamp); EyeStory::Put(GW, 84, CtrY, 3, GoodsYellow); EyeStory::Put(GW, 85, CtrY, 3, GoodsBlue);
			// la porta blindata sulla piazza
			Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, Steel);
			if (AEyeStoryProps* Pr = S.Props.Get())
			{
				Pr->Sign(TEXT("PIAZZA"), At(CtrX1, 0.f, 5.f) + FVector(18.f, 0.f, 0.f), 180.f, 44.f, FColor(120, 255, 190));
				Pr->Sign(TEXT("CASA DI B-E-P-E"), At(83.f, CtrY - 2.f, 5.f) + FVector(0.f, 22.f, 6.f), -90.f, 32.f, FColor(120, 255, 200));
				Pr->Sign(TEXT("PULIRSI LA RUOTA"), At(83.f, CtrY - 2.f, 0.f) + FVector(0.f, -20.f, 3.f), -90.f, 12.f, FColor(225, 200, 150));
				for (int32 r = 0; r < 5; ++r) { Pr->Sign(TEXT("IIII  IIII  IIII  IIII  IIII  IIII  IIII"), At(76.f, CtrY, 4.4f - r * 0.75f) + FVector(0.f, 20.f, 0.f), -90.f, 20.f, FColor(150, 170, 160)); }
				Pr->Sign(TEXT("O"), At(78.3f, CtrY, 1.4f) + FVector(0.f, 20.f, 0.f), -90.f, 34.f, FColor(120, 255, 200));   // il giorno in cui ti sei svegliato
				Pr->Light(At(83.f, CtrY - 2.f, 3.f), FLinearColor(1.f, 0.74f, 0.42f), 12000.f, 800.f);
			}
		}

		void BuildSquare(FRandomStream& R)
		{
			Room(SqX0, SqX1, SqY, SqH, Dirt, Asphalt, Dirt);
			// il soffitto e' la terra di dopo: ferri, radici, qualche osso
			for (int32 k = 0; k < 420; ++k) { const int32 x = R.RandRange(SqX0, SqX1), y = R.RandRange(-SqY, SqY), n = R.RandRange(1, 5); const uint8 T = R.FRand() < 0.4f ? (uint8)Rebar : (R.FRand() < 0.6f ? (uint8)Dirt : (R.FRand() < 0.5f ? (uint8)Rubble : (uint8)Bone)); for (int32 z = 0; z < (T == Rebar ? n : 1 + n / 3); ++z) { EyeStory::Put(GW, x, y, SqH - 1 - z, T); } }
			for (int32 x = SqX0; x <= SqX1; ++x) { for (int32 s : { -1, 1 }) { for (int32 y = 11; y <= 14; ++y) { EyeStory::Put(GW, x, s * y, -1, Concrete); } EyeStory::Put(GW, x, s * 3, -1, Rail); } }
			// le facciate: palazzi mangiati dalla terra, finestre, insegne
			static const TCHAR* const Shop[10] = { TEXT("CINEMA"), TEXT("BAR APERTO SEMPRE"), TEXT("FIORI"), TEXT("BANCA"), TEXT("OROLOGIAIO"), TEXT("HOTEL PARADISO"), TEXT("FARMACIA"), TEXT("LIBRI USATI"), TEXT("SI AFFITTA"), TEXT("METRO") };
			static const uint8 Skin[5] = { Brick, Concrete, TileWhite, FactoryBrick, ConcreteDark };
			for (int32 s : { -1, 1 }) for (int32 b = 0; b < 5; ++b)
			{
				const int32 X = SqX0 + 1 + b * 11, H = R.RandRange(9, 16), Face = 15 + (b + (s > 0)) % 3;
				const uint8 M = Skin[(b * 2 + (s > 0 ? 1 : 0)) % 5], Neon = (b + (s > 0)) % 3 == 0 ? (uint8)NeonPink : ((b + (s > 0)) % 3 == 1 ? (uint8)NeonCyan : (uint8)NeonGreen);
				for (int32 x = X; x < X + 10; ++x) for (int32 y = Face; y <= SqY; ++y) for (int32 z = 0; z < H; ++z)
				{
					const bool bEdge = y == Face || x == X || x == X + 9 || z == H - 1 || z % 4 == 3;
					uint8 T = bEdge ? M : (uint8)0;
					if (y == Face && z % 4 != 3 && z > 3 && (x - X) % 3 != 0) { T = R.FRand() < 0.16f ? (uint8)WindowLit : (R.FRand() < 0.6f ? (uint8)GlassDark : (uint8)0); }
					if (y == Face && z < 3 && x - X >= 2 && x - X <= 7) { T = x - X >= 4 && x - X <= 5 ? (uint8)0 : (uint8)GlassDark; }
					if (y == Face && z == H - 1 && R.FRand() < 0.4f) { T = 0; }
					if (R.FRand() < 0.03f && T == M) { T = Rubble; }
					EyeStory::Put(GW, x, s * y, z, T);
				}
				if (H < SqH - 2) { for (int32 k = 0; k < 24; ++k) { const int32 x = X + R.RandRange(0, 9), y = Face + R.RandRange(0, SqY - Face); EyeStory::Put(GW, x, s * y, H, Dirt); } }
				for (int32 x = X + 2; x <= X + 7; ++x) { EyeStory::Put(GW, x, s * (Face - 1), 4, Neon); }
				if (AEyeStoryProps* Pr = S.Props.Get()) { Pr->Sign(Shop[b * 2 + (s > 0 ? 1 : 0)], At(X + 4.5f, s * (Face - 1.f), 5.f) + FVector(0.f, s * 18.f, 4.f), s > 0 ? -90.f : 90.f, 46.f, Neon == NeonPink ? FColor(255, 120, 200) : (Neon == NeonCyan ? FColor(140, 240, 255) : FColor(150, 255, 150))); }
			}
			// i pilastri che tengono su la terra, i lampioni, i binari
			for (int32 x : { 108, 142 }) for (int32 y : { -9, 9 }) { Fill(x, x + 2, y - 1, y + 1, 0, SqH - 1, Concrete); for (int32 k = 0; k < 24; ++k) { EyeStory::Put(GW, x + R.RandRange(0, 2), y - 1 + R.RandRange(0, 2), R.RandRange(0, SqH - 1), R.FRand() < 0.5f ? (uint8)Rebar : (uint8)Rubble); } }
			for (int32 x = SqX0 + 6; x < SqX1; x += 12) for (int32 s : { -1, 1 }) { Fill(x, x, s * 10, s * 10, 0, 6, Steel); EyeStory::Put(GW, x, s * 9, 6, Steel); EyeStory::Put(GW, x, s * 8, 6, Lamp); }
			// la fontana e la statua caduta: qualcuno le ha lasciato un fiore d'oro
			for (int32 a = 0; a < 60; ++a) { const float An = a * PI / 30.f; Fill(125 + FMath::RoundToInt(FMath::Cos(An) * 5.f), 125 + FMath::RoundToInt(FMath::Cos(An) * 5.f), FMath::RoundToInt(FMath::Sin(An) * 5.f), FMath::RoundToInt(FMath::Sin(An) * 5.f), 0, 1, MarbleOld); }
			Fill(124, 126, -1, 1, 0, 2, CarvedMarble); Fill(125, 125, 0, 0, 3, 4, CarvedMarble); Fill(127, 131, 1, 2, 0, 1, CarvedMarble); Fill(131, 132, 0, 3, 0, 2, CarvedMarble); EyeStory::Put(GW, 130, 0, 0, HaloGold);
			// la terra che e' entrata, coi ragni che ci hanno fatto casa
			for (int32 k = 0; k < 9; ++k)
			{
				const int32 Cx = R.RandRange(SqX0 + 8, SqX1 - 6), Cy = (k % 2 ? 1 : -1) * R.RandRange(9, 13), Ra = R.RandRange(2, 4);
				for (int32 x = -Ra; x <= Ra; ++x) for (int32 y = -Ra; y <= Ra; ++y) { const int32 H = FMath::RoundToInt(Ra * 0.8f - FVector2D(x, y).Size() * 0.8f + R.FRandRange(-0.4f, 0.5f)); for (int32 z = 0; z < H; ++z) { if (EyeStory::Get(GW, Cx + x, Cy + y, z) == 0) { EyeStory::Put(GW, Cx + x, Cy + y, z, R.FRand() < 0.05f ? (uint8)EggGlow : Clod(Cx + x, Cy + y, z)); } } }
			}
			for (int32 k = 0; k < 70; ++k) { const int32 x = R.RandRange(136, SqX1), y = (k % 2 ? 1 : -1) * R.RandRange(6, 14), z = R.RandRange(0, 9); if (EyeStory::Get(GW, x, y, z) == 0) { EyeStory::Put(GW, x, y, z, R.FRand() < 0.88f ? (uint8)Web : (uint8)EggGlow); } }
			if (AEyeStoryProps* Pr = S.Props.Get())
			{
				static const FVector Car[3] = { FVector(106.f, 5.f, 14.f), FVector(134.f, -5.f, 160.f), FVector(114.f, -6.f, 82.f) };
				for (const FVector& K : Car)
				{
					const bool bAcross = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(K.Z))) < 0.5f;
					const FIntVector Mn(int32(K.X) - (bAcross ? 1 : 3), int32(K.Y) - (bAcross ? 3 : 1), 0), Nm(bAcross ? 3 : 7, bAcross ? 7 : 3, 2);
					Fill(Mn.X, Mn.X + Nm.X - 1, Mn.Y, Mn.Y + Nm.Y - 1, 0, 1, HiddenHull);
					Pr->Put(TEXT("CAR_C_Auto"), At(K.X, K.Y), FRotator(0.f, K.Z, 0.f), FVector(1.f), Mn, Nm, RustMetal);
				}
				for (int32 k = 0; k < 4; ++k) { Pr->Light(At(104.f + k * 13.f, k % 2 ? 5.f : -5.f, 11.f), k % 2 ? FLinearColor(1.f, 0.72f, 0.42f) : FLinearColor(0.45f, 0.75f, 1.f), 34000.f, 2300.f); }
				for (int32 k = 0; k < 6; ++k) { Pr->Light(At(103.f + (k / 2) * 19.f, k % 2 ? 12.f : -12.f, 3.4f), k % 3 == 0 ? FLinearColor(1.f, 0.62f, 0.34f) : FLinearColor(0.55f, 0.72f, 1.f), 9000.f, 1300.f); }   // la luce delle vetrine sul marciapiede
			}
		}

		/** Gli strati, dal basso: la sala, le citta' di dopo, la guerra col cielo, il marmo, il ferro, la terra di ieri. */
		uint8 Stratum(float K, int32 z, FRandomStream& R)
		{
			// a fasce, come la terra tagliata: ogni strato ha il suo materiale e poche file diverse, non una scacchiera
			const float Q = R.FRand();
			const int32 Row = z % 5;
			if (K < 0.13f) { return Row == 3 ? Cladding : TileWhite; }
			if (K < 0.30f) { return Row == 0 ? Concrete : (Row == 3 && Q < 0.3f ? WindowLit : Brick); }
			if (K < 0.46f) { return Row == 1 || Row == 2 ? (Q < 0.8f ? Bone : BoneRib) : Dirt; }
			if (K < 0.62f) { return Row == 2 ? MarbleGold : MarbleOld; }
			if (K < 0.86f) { return Row == 0 ? Steel : (Row < 3 ? RustMetal : ScrapWall); }
			return Row == 2 ? Rubble : Dirt;
		}

		void BuildShaft(FRandomStream& R)
		{
			const int32 H = S.Top - S.C.Z;
			for (int32 z = -1; z < H + 1; ++z) for (int32 x = 154; x <= 163; ++x) for (int32 y = -5; y <= 4; ++y)
			{
				const bool bIn = x >= 156 && x <= 161 && y >= -3 && y <= 2;
				if (bIn) { EyeStory::Put(GW, x, y, z, z < 0 ? (uint8)Steel : (uint8)0); continue; }
				EyeStory::Put(GW, x, y, z, Stratum((float)z / H, FMath::Max(0, z), R));
			}
			for (int32 z = 6; z < H; z += 7) { for (const FIntPoint& Q : { FIntPoint(156, -4), FIntPoint(161, 3), FIntPoint(162, -3), FIntPoint(162, 2) }) { EyeStory::Put(GW, Q.X, Q.Y, z, Lamp); } }
			Fill(SqX1 + 1, 155, -1, 1, 0, 3, 0); Fill(154, 155, -2, -2, 0, 4, Hazard); Fill(154, 155, 2, 2, 0, 4, Hazard); Fill(154, 155, -2, 2, 4, 4, Hazard);
			static const TCHAR* const Year[6] = { TEXT("2031"), TEXT("+ 10.000 ANNI"), TEXT("+ 100.000 ANNI"), TEXT("+ 100.000 ANNI E UN GIORNO"), TEXT("+ 200.000 ANNI"), TEXT("ADESSO") };
			static const float Kz[6] = { 0.07f, 0.21f, 0.38f, 0.54f, 0.73f, 0.93f };
			if (AEyeStoryProps* Pr = S.Props.Get())
			{
				for (int32 k = 0; k < 6; ++k) { Pr->Sign(Year[k], At(LiftX + 2.f, -0.5f, Kz[k] * H) + FVector(18.f, 0.f, 0.f), 180.f, 38.f, FColor(225, 245, 255)); }
				Platform = Pr->Put(TEXT("RIS_Ascensore"), At(LiftX - 0.5f, -0.5f, 0.f), FRotator::ZeroRotator, FVector(0.97f));
				Pr->Sign(TEXT("SUPERFICIE"), At(153.f, 0.f, 6.f) + FVector(18.f, 0.f, 0.f), 180.f, 60.f, FColor(255, 210, 120));
				Pr->Light(At(LiftX - 0.5f, -0.5f, 5.f), FLinearColor(0.8f, 0.92f, 1.f), 14000.f, 900.f);
			}
			// il casotto in superficie, aperto verso la guerra, e la rampa fino al terreno
			const FGenerator& G = GW->GetGen();
			for (int32 x = 152; x <= 166; ++x) for (int32 y = -8; y <= 7; ++y) for (int32 z = H - 3; z <= H + 26; ++z)
			{
				const bool bPit = x >= 156 && x <= 161 && y >= -3 && y <= 2;
				const bool bWall = x == 152 || y == -8 || y == 7 || (x == 166 && FMath::Abs(y) > 3);
				uint8 T = 0;
				if (z < H) { if (bPit) { continue; } T = z == H - 1 ? (uint8)Concrete : (uint8)ConcreteDark; }
				else if (z < H + 6) { T = bWall && !(z > H + 1 && z < H + 4 && (x + y) % 4 == 0) ? (uint8)ConcreteDark : (uint8)0; }
				else if (z == H + 6) { T = R.FRand() < 0.9f ? (uint8)Concrete : (uint8)Rebar; }
				EyeStory::Put(GW, x, y, z, T);
			}
			for (int32 x = 167; x <= 192; ++x) for (int32 y = -6; y <= 6; ++y)
			{
				const float K = FMath::Clamp((x - 167) / 18.f, 0.f, 1.f);
				const int32 Hx = G.Sample(S.C.X + x, S.C.Y + y).Height - S.C.Z, Zf = FMath::RoundToInt(FMath::Lerp((float)H, (float)Hx, K));
				for (int32 z = Zf - 4; z < Zf; ++z) { if (EyeStory::Get(GW, x, y, z) == 0) { EyeStory::Put(GW, x, y, z, FMath::Abs(y) <= 3 ? (uint8)Rubble : (uint8)Dirt); } }
				for (int32 z = Zf; z < Zf + 9; ++z) { EyeStory::Put(GW, x, y, z, 0); }
				if (x < 186 && FMath::Abs(y) == 6 && x % 3 != 0) { EyeStory::Put(GW, x, y, Zf, Cloth); if (x % 2) { EyeStory::Put(GW, x, y, Zf + 1, Cloth); } }
			}
			if (AEyeStoryProps* Pr = S.Props.Get()) { Pr->Light(At(162.f, 0.f, H + 4.f), FLinearColor(1.f, 0.8f, 0.55f), 9000.f, 900.f); }
		}

		/** Il soffitto cede: il buco, il mucchio, e la corrente che torna. */
		void Quake(AEyeSurvivor* P, AEyeVoxelWorld* W)
		{
			bQuake = true;
			EyeNet::FApplyScope Here;
			GW = W;
			FRandomStream R(31);
			for (int32 x = -5; x <= 5; ++x) for (int32 y = -5; y <= 5; ++y)
			{
				const float D = FVector2D(x, y).Size();
				for (int32 z = HallH - 1; z <= HallH + 15; ++z) { if (D < 4.3f - (z - HallH) * 0.09f + R.FRandRange(-0.5f, 0.5f)) { EyeStory::Put(W, HoleX + x, y, z, 0); } }
				const int32 H = FMath::RoundToInt(3.2f - D * 0.78f + R.FRandRange(-0.5f, 0.6f));
				for (int32 z = 0; z < H; ++z) { EyeStory::Put(W, HoleX + x, y, z, R.FRand() < 0.05f ? (uint8)Rebar : Clod(x, y, z)); }
			}
			W->DetonateFX(At(HoleX, 0.f, HallH - 1.f), 420.f);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P))
			{
				FX->Debris(At(HoleX, 0.f, HallH - 1.f), BlockColor(Concrete), 90, FVector(0.f, 0.f, -500.f), 520.f, 16.f);
				FX->Smoke(At(HoleX, 0.f, 3.f), 26, 210.f, FLinearColor(0.32f, 0.28f, 0.24f), 9.f, 30.f);
				for (int32 k = 0; k < 6; ++k) { FX->Sparks(At(HoleX + R.FRandRange(-9.f, 9.f), R.FRandRange(-9.f, 9.f), HallH - 1.f), FVector(0.f, 0.f, -1.f), 26, FLinearColor(0.6f, 0.9f, 1.f), 900.f); }
			}
			if (AEyeStoryProps* Pr = S.Props.Get()) { Pr->Light(At(HoleX, 0.f, HallH + 2.f), FLinearColor(1.f, 0.62f, 0.34f), 30000.f, 1500.f); }
			Sound(P, TEXT("explosion_near"), 1.f, 0.7f); Sound(P, TEXT("collapse"), 1.f, 0.8f);
			CamT = 0.f;
		}

		/** Una fazione che non ti spara: finche' si parla, o finche' ha altro da fare. */
		void Truce(AEyeTerraEnemy* E) { if (E) { E->Tags.AddUnique(TEXT("Tregua")); } }

		// ------------------------------------------------------------ LA PISTA, fuori: la navetta del sergente, la sentinella, la guerra in fondo
		FVector Ground(float X, float Y) { FVector P = At(X, Y); P.Z = (GW->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height + 0.2) * VoxelSize; P.Z = FMath::Max(P.Z, (double)GW->GroundNear(P, 260.f) + 4.0); return P; }
		FVector ShipFeet() { return At((PadX0 + PadX1) * 0.5f, 0.f, PadZ); }
		void BuildPad(AEyeSurvivor* P, AEyeVoxelWorld* W)
		{
			EyeNet::FApplyScope Here;
			GW = W;
			FRandomStream R(90);
			const FGenerator& G = W->GetGen();
			const int32 Mx = (PadX0 + PadX1) / 2;
			PadZ = G.Sample(S.C.X + Mx, S.C.Y).Height - S.C.Z;
			for (int32 x = PadX0 - 11; x <= PadX1 + 11; ++x) for (int32 y = -PadY - 11; y <= PadY + 11; ++y)
			{
				const int32 H = G.Sample(S.C.X + x, S.C.Y + y).Height - S.C.Z, D = FMath::Max3(0, FMath::Max(PadX0 - x, x - PadX1), FMath::Abs(y) - PadY);
				if (D > 11) { continue; }
				const int32 Zf = FMath::RoundToInt(FMath::Lerp((float)PadZ, (float)H, D / 12.f));
				const float Rd = FVector2D(x - Mx, y).Size();
				uint8 T = D > 0 ? (R.FRand() < 0.35f ? (uint8)Rubble : (uint8)Dirt) : (R.FRand() < 0.9f ? (uint8)Concrete : (uint8)ConcreteDark);
				if (D == 0 && (FMath::Abs(y) == PadY || x == PadX0 || x == PadX1)) { T = Hazard; }
				if (D == 0 && Rd > 9.2f && Rd < 10.3f) { T = Marble; }
				if (D == 0 && FMath::Abs(y) == 10 && (x - PadX0) % 6 == 3) { T = Lamp; }
				for (int32 z = FMath::Min(H, Zf) - 1; z < Zf; ++z) { EyeStory::Put(W, x, y, z, z == Zf - 1 ? T : (uint8)Dirt); }
				for (int32 z = Zf; z < FMath::Max(H + 2, Zf + (D == 0 ? 13 : 5)); ++z) { EyeStory::Put(W, x, y, z, 0); }
			}
			auto Box = [&](int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 T) { Fill(X0, X1, Y0, Y1, PadZ + Z0, PadZ + Z1, T); };
			// i ripari: muretti di lamiera e sacchi, coi varchi
			for (int32 s : { -1, 1 }) for (int32 x = PadX0 + 2; x <= PadX1; ++x) { if ((x - PadX0) % 9 < 6) { const int32 H = R.RandRange(1, 3); Box(x, x, s * PadY, s * PadY, 0, H - 1, R.FRand() < 0.6f ? (uint8)ScrapWall : (uint8)RustMetal); } }
			for (int32 y = -9; y <= 9; ++y) { if (FMath::Abs(y) > 2) { Box(PadX1, PadX1, y, y, 0, y % 4 == 0 ? 0 : 1, Cloth); } if (FMath::Abs(y) > 5) { Box(PadX0, PadX0, y, y, 0, (y & 1) ? 1 : 0, Cloth); } }
			// i due pali dell'ingresso
			for (int32 s : { -1, 1 }) { Box(PadX0, PadX0, s * 5, s * 5, 0, 6, Steel); Box(PadX0, PadX0, s * 5, s * 5, 7, 7, Lamp); }
			Box(PadX0, PadX0, -4, 4, 6, 6, Hazard);
			// la torretta di controllo, sul fianco: quattro gambe, la cabina di vetro, la scala
			const int32 Tx = PadX1 - 4, Ty = -PadY + 2;
			for (int32 x : { Tx - 2, Tx + 2 }) for (int32 y : { Ty - 2, Ty + 2 }) { Box(x, x, y, y, 0, 7, Steel); }
			Box(Tx - 3, Tx + 3, Ty - 3, Ty + 3, 8, 8, ConcreteDark);
			for (int32 x = -3; x <= 3; ++x) for (int32 y = -3; y <= 3; ++y) { if (FMath::Max(FMath::Abs(x), FMath::Abs(y)) == 3) { Box(Tx + x, Tx + x, Ty + y, Ty + y, 9, 9, ScrapWall); Box(Tx + x, Tx + x, Ty + y, Ty + y, 10, 11, FMath::Abs(x) == 3 && FMath::Abs(y) == 3 ? (uint8)Steel : (uint8)GlassDark); } }
			Box(Tx - 3, Tx + 3, Ty - 3, Ty + 3, 12, 12, RustMetal); Box(Tx, Tx, Ty, Ty, 13, 16, Steel); Box(Tx, Tx, Ty, Ty, 17, 17, NeonRed); Box(Tx, Tx + 1, Ty, Ty, 9, 9, ConsoleLit);
			// il serbatoio, sdraiato
			for (int32 x = PadX0 + 6; x <= PadX0 + 13; ++x) for (int32 y = -2; y <= 2; ++y) for (int32 z = 0; z <= 4; ++z) { if (FVector2D(y, z - 2).Size() < 2.3f) { Box(x, x, PadY - 3 + y, PadY - 3 + y, z, z, x == PadX0 + 6 || x == PadX0 + 13 ? (uint8)Hazard : ((x - PadX0) % 3 == 0 ? (uint8)Steel : (uint8)RustMetal)); } }
			AEyeStoryProps* Pr = S.Props.Get();
			if (Pr)
			{
				struct FThing { const TCHAR* Model; int32 X, Y, W, D, H; float Yaw; uint8 Under; };
				static const FThing Things[] = { { TEXT("ARR_R_Casse"), PadX0 + 3, 9, 2, 2, 2, 12.f, Crate }, { TEXT("ARR_R_Casse"), PadX0 + 5, -10, 2, 2, 2, -20.f, CrateMil }, { TEXT("ARR_R_Barile"), PadX0 + 4, 7, 1, 1, 2, 0.f, RustMetal }, { TEXT("ARR_R_Barile"), PadX0 + 8, -11, 1, 1, 2, 40.f, RustMetal },
					{ TEXT("ARR_R_Barile"), PadX0 + 9, -10, 1, 1, 2, 80.f, RustMetal }, { TEXT("ARR_R_Casse"), PadX1 - 3, 8, 2, 2, 2, 30.f, Crate }, { TEXT("ARR_R_Barile"), PadX1 - 1, 6, 1, 1, 2, 10.f, RustMetal } };
				for (const FThing& Q : Things)
				{
					Box(Q.X, Q.X + Q.W - 1, Q.Y, Q.Y + Q.D - 1, 0, Q.H - 1, HiddenHull);
					Pr->Put(Q.Model, At(Q.X + (Q.W - 1) * 0.5f, Q.Y + (Q.D - 1) * 0.5f, PadZ), FRotator(0.f, Q.Yaw, 0.f), FVector(1.f), FIntVector(Q.X, Q.Y, PadZ), FIntVector(Q.W, Q.D, Q.H), Q.Under);
				}
				Pr->Sign(TEXT("PISTA 4   NAVETTA DEL SERGENTE   NON TOCCARE"), At(PadX0, 0.f, PadZ + 6.5f) + FVector(-30.f, 0.f, 0.f), 180.f, 34.f, FColor(255, 214, 90));
				for (int32 k = 0; k < 4; ++k) { Pr->Light(At(Mx + (k & 1 ? 9.f : -9.f), k & 2 ? 9.f : -9.f, PadZ + 2.f), FLinearColor(1.f, 0.72f, 0.4f), 9000.f, 900.f); }
				Pr->Light(At(Mx - 6.f, 0.f, PadZ + 9.f), FLinearColor(0.75f, 0.9f, 1.f), 16000.f, 1500.f);
			}
			AEyeWingShip::ParkForStory(P, ShipFeet(), 180.f);
			// chi la guarda
			if (S.Step < Hack)
			{
				static const FVector Post[4] = { FVector(PadX0 + 3, 2.4f, 180.f), FVector(Mx + 2, 9.f, 90.f), FVector(Mx + 3, -8.f, -90.f), FVector(PadX1 - 2, 1.f, 0.f) };
				for (int32 k = 0; k < 4; ++k)
				{
					AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, At(Post[k].X, Post[k].Y, PadZ + 0.1f), 0);
					if (!E) { continue; }
					E->NpcName = k ? TEXT("GUARDIA DELL'OCCHIO") : TEXT("SENTINELLA");
					E->SetActorRotation(FRotator(0.f, Post[k].Z, 0.f));
					E->SetPost(E->GetActorLocation(), Post[k].Z, true);
					Truce(E);
					S.Foes.Add(E);
					if (!k) { S.Nine = E; }
				}
			}
			S.bPost = true;
			UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: la pista a quota %d, navetta %s"), PadZ + S.C.Z, AEyeWingShip::Mine(P) ? TEXT("posata") : TEXT("MANCA"));
		}

		/** F guardandolo: gli si parla. */
		void Chatting(AEyeSurvivor* P)
		{
			const AEyeBepe* B = S.Bepe.Get();
			if (!B || B->IsAway() || P->IsRiding() || S.bMineUse || S.bLock || S.Lines.Num() || P->SinceHurt() < 4.f) { return; }
			const FVector D = B->Head() - P->GetEye();
			if (D.Size() > 270.f || FVector::DotProduct(D.GetSafeNormal(), P->GetView().Vector()) < 0.92f) { return; }
			S.Prompt = TEXT("F   PARLA CON B-E-P-E"); S.bMineUse = true;
			if (S.bUse) { S.bLock = true; S.Screen = EScreen::Talk; EyeTalk::Start(EyeTalk::Chat); }
		}

		void Wave(AEyeSurvivor* P, int32 Num, bool bMother)
		{
			static const FVector2D In[8] = { FVector2D(147, 8), FVector2D(147, -8), FVector2D(150, 0), FVector2D(140, 14), FVector2D(139, -14), FVector2D(130, 13), FVector2D(128, -13), FVector2D(151, 5) };
			for (int32 k = 0; k < Num; ++k) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Spider, At(In[(k + S.Wave) % 8].X, In[(k + S.Wave) % 8].Y, 0.2f))) { S.Foes.Add(E); E->SetPost(P->GetActorLocation(), 180.f, false, true); } }
			if (bMother) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Spider, At(149.f, 0.f, 0.2f), -1, 3)) { E->NpcName = TEXT("LA MADRE"); S.Foes.Add(E); E->SetPost(P->GetActorLocation(), 180.f, false, true); } }
			SoundAt(P, bMother ? TEXT("spider_screech") : TEXT("spider_chitter"), At(146.f, 0.f, 3.f), 1.f, bMother ? 0.55f : 0.9f);
			++S.Wave;
		}

		void Tapes(AEyeSurvivor* P)
		{
			if (EyeTalk::On() || S.bLock) { return; }
			for (int32 k = 0; k < 3; ++k)
			{
				const FTape& Q = GTapes[k];
				if ((S.Tapes & (1 << k)) || FVector::Dist(P->GetEye(), At(Q.X, Q.Y, Q.Z)) > 230.f) { continue; }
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
	}

	bool FindPlace(const AEyeVoxelWorld* W, const FVector& Home)
	{
		const FGenerator& G = W->GetGen();
		const FIntVector B = AEyeVoxelWorld::ToVoxel(Home);
		for (int32 Pass = 0; Pass < 3; ++Pass)
		for (int32 r = 0; r < 9; ++r)
		for (int32 a = 0; a < 26; ++a)
		{
			const float Ang = (a + r * 0.41f) * 2.f * PI / 26.f, Rad = 1000.f + r * 170.f;
			const int32 X = B.X + (int32)(FMath::Cos(Ang) * Rad), Y = B.Y + (int32)(FMath::Sin(Ang) * Rad);
			const int32 H0 = G.Sample(X + LiftX, Y).Height;
			if (H0 < WaterLevel + 4 || H0 > 150) { continue; }
			bool bOk = true;
			for (int32 k = 0; k < 42 && bOk; ++k)   // dall'ascensore all'avamposto il terreno dev'essere quasi piano; sotto basta che ci sia terra
			{
				const int32 Dx = -4 + (k % 14) * 26;
				const FColumnSample Q = G.Sample(X + Dx, Y + (k / 14 - 1) * 24);
				bOk = Q.CityWeight <= 0.f && Q.Height > WaterLevel + 1 && Q.Height > 48 && (Dx < LiftX - 20 || FMath::Abs(Q.Height - H0) <= 6 + Pass * 5);
			}
			for (int32 dx = 0; dx <= 14 && bOk; ++dx) for (int32 dy = -1; dy <= 1 && bOk; ++dy)
			{
				const FSprawlLot L = G.SprawlLot(FloorDiv(X + dx * 24, FGenerator::LotPitch), FloorDiv(Y + dy * 20, FGenerator::LotPitch));
				bOk = !L.bDistrict && L.Capital >= 3 && (Pass > 0 || !L.bStreets);
			}
			if (!bOk || G.RelicNear(X + 80, Y, 120.f) || G.RelicNear(X + 260, Y, 110.f)) { continue; }
			TArray<FPlace> Pl;
			G.PlacesNear(X + 80, Y, 130, Pl);
			if (!Pl.Num()) { G.PlacesNear(X + 280, Y, 110, Pl); }
			if (Pl.Num()) { continue; }
			S.C = FIntVector(X, Y, 14); S.Top = 0;
			for (int32 dx = -4; dx <= 6; dx += 5) for (int32 dy = -6; dy <= 6; dy += 6) { S.Top = FMath::Max(S.Top, G.Sample(X + LiftX + dx, Y + dy).Height); }
			UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: la citta' sepolta a %d %d, uscita a quota %d (%.0f m dalla capitale, giro %d)"), X, Y, S.Top, Rad * VoxelSize / 100.f, Pass);
			return true;
		}
		return false;
	}

	bool Ready(const AEyeVoxelWorld* W) { for (float X : { 0.f, 40.f, 80.f, 120.f, 160.f, 190.f }) { if (!W->IsAreaReady(At(X, 0.f), 1)) { return false; } } return true; }

	void Build(AEyeSurvivor* P, AEyeVoxelWorld* W)
	{
		EyeNet::FApplyScope Here;   // solo su questo computer
		GW = W;
		Cam = CamSeen = Lit = Drops = Hello = Phase = Phase2 = 0; WarT = TalkAgain = 0.f; bQuake = bPower = bSecond = false; Pan[0] = Pan[1] = CamT = WasMove = Next = 0.f;
		if (AEyeStoryProps* Old = S.Props.Get()) { Old->Destroy(); }
		S.Props = P->GetWorld()->SpawnActor<AEyeStoryProps>(At(0.f, 0.f), FRotator::ZeroRotator);
		const double T0 = FPlatformTime::Seconds();
		FRandomStream R(2031);
		BuildHall(R); BuildCorridor(R); BuildControl(R); BuildSquare(R); BuildShaft(R);
		if (AEyeStoryProps* Pr = S.Props.Get())
		{
			for (const FTape& Q : GTapes) { EyeStory::Put(W, FMath::FloorToInt(Q.X), FMath::FloorToInt(Q.Y + 0.5f), 0, Steel); Pr->Put(TEXT("RIS_Nastro"), At(Q.X - 0.2f, Q.Y, Q.Z), FRotator(0.f, Q.Yaw, 0.f)); Pr->Light(At(Q.X, Q.Y, Q.Z + 1.2f), FLinearColor(1.f, 0.66f, 0.3f), 1500.f, 260.f); }
		}
		if (AEyeBepe* Was = S.Bepe.Get()) { Was->Destroy(); }
		S.Bepe = P->GetWorld()->SpawnActor<AEyeBepe>(At(0.f, 0.f), FRotator::ZeroRotator);
		if (AEyeBepe* B = S.Bepe.Get()) { B->Follow(P); B->Place(At(0.f, 0.f), 0.f); }
		if (!S.bArmed && S.Step <= Pick) { Rifle = P->StoryRifle(S.Props.Get(), FTransform(FRotator(0.f, 68.f, 88.f), RifleAt())); }
		S.bBuilt = true;
		UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: costruito in %.2f s"), FPlatformTime::Seconds() - T0);
	}

	/** La porta crollata si apre quando il fuoco ne ha portato via un pezzo. */
	namespace { int32 DoorLeft() { int32 N = 0; for (int32 x = HallX + 1; x <= HallX + 2; ++x) for (int32 y = -1; y <= 1; ++y) for (int32 z = 0; z < 4; ++z) { N += EyeStory::Get(GW, x, y, z) != 0; } return N; } }

	FVector Spot()
	{
		const int32 St = S.Step;
		if (St >= Pad && S.bPost) { return Ground(St >= Free ? PadX0 - 6.f : 214.f, 4.f); }
		return St < Bench ? StandAt() : (St < Corridor ? At(WreckX + 3.f, 0.f, 0.1f) : (St < House ? At(CorX0 + 1.f, 0.f, 0.1f) : (St == House ? At(CtrX0 + 2.f, 0.f, 0.1f) : (St < Lift ? At(SqX0 + 4.f, 0.f, 0.1f) : (St < EyeAwakening::Outside ? At(SqX1 - 3.f, 0.f, 0.1f) : At(163.f, 0.f, S.Top - S.C.Z + 0.1f))))));
	}

	void Resume(AEyeSurvivor* P)
	{
		const int32 St = S.Step;
		S.Screen = EScreen::None; S.Lids = 0.f; S.bLock = St < Bench;
		P->SetSeatCam(false);
		EyeTalk::Stop();
		S.bHand = St > Bench; S.bArmed = S.bGive = St > Pick;
		if (St >= Bench && !bQuake) { Quake(P, GW); bPower = true; for (int32 r = 0; r < LampRows(); ++r) { EyeNet::FApplyScope Here; Lamps(r, true); } Lit = LampRows(); if (UStaticMeshComponent* Q = Wreck.Get()) { Q->DestroyComponent(); } }
		if (S.bHand) { if (UStaticMeshComponent* Q = SpareArm.Get()) { Q->DestroyComponent(); } if (UStaticMeshComponent* Q = SpareShell.Get()) { Q->DestroyComponent(); } }
		if (S.bArmed) { if (USceneComponent* Q = Rifle.Get()) { Q->DestroyComponent(true); } }
		if (St > Door) { EyeNet::FApplyScope Here; Fill(HallX + 1, HallX + 2, -1, 1, 0, 3, 0); }
		if (St >= Square) { EyeNet::FApplyScope Here; Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, 0); }
		const FVector To = Spot();
		P->Teleport(To); P->SetView(0.f, 0.f);
		if (AEyeBepe* B = S.Bepe.Get()) { B->Hide(false); B->Place(To + FVector(-30.f, 130.f, 0.f), 0.f); if (St >= Bench) { B->Follow(P); } B->LookFree(); B->Arms(EBepeArms::Idle); }
		Phase = 0;
	}

	bool Goal(FVector& Out)
	{
		switch (S.Step)
		{
		case Bench: Out = At(39.5f, 6.5f, 2.4f); return Phase < 2;
		case Pick: Out = RifleAt() + FVector(0.f, 0.f, 30.f); return true;
		case Door: Out = At(HallX + 1.f, 0.f, 2.f); return true;
		case Corridor: Out = At(CtrX0 + 2.f, 0.f, 2.f); return true;
		case House: if (!S.Foes.Num()) { if (const AEyeBepe* B = S.Bepe.Get()) { Out = B->Head(); return true; } } break;
		case Square: if (!S.Foes.Num()) { Out = At(SqX0 + 14.f, 0.f, 2.f); return true; } break;
		case Lift: Out = At(LiftX - 0.5f, -0.5f, 2.f); return true;
		case EyeAwakening::Outside: Out = At(176.f, 0.f, S.Top - S.C.Z + 2.f); return true;
		case Fly: Out = ShipFeet() + FVector(-60000.f, 0.f, 24000.f); return true;   // via dalla citta', verso il cielo aperto
		case Pad: case Hack: case Board: if (S.bPost) { Out = ShipFeet() + FVector(0.f, 0.f, 260.f); return true; } return false;
		default: break;
		}
		if (S.Step >= Pad) { return false; }
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { Out = E->GetHeadLocation(); return true; } }
		return false;
	}

	void Panel(TArray<FString>& Out, float& Bar)
	{
		int32 N = 0;
		for (const auto& E : S.Foes) { N += E.IsValid() && !E->IsDead(); }
		switch (S.Step)
		{
		case Bench: Out = { TEXT("TI MANCA UN BRACCIO: VA' AL BANCO DA LAVORO"), TEXT("W A S D CAMMINI   SHIFT CORRI   SPAZIO SALTI") }; break;
		case Pick: Out = { TEXT("PRENDI IL FUCILE SULLA CASSA"), TEXT("CLIC   LANCIA LA PALLA DI FUOCO") }; break;
		case Door: Out = { TEXT("IL CROLLO HA CHIUSO LA PORTA: BRUCIALO"), TEXT("G   PALLA DI FUOCO        Q   MANO DEL FUOCO, CLIC DESTRO LANCIA") }; break;
		case Corridor: Out = { TEXT("SEGUI IL CORRIDOIO"), TEXT("GUARDA B-E-P-E E PREMI F PER PARLARGLI") }; break;
		case House: Out = { N ? TEXT("RAGNI: BRUCIALI PRIMA CHE ARRIVINO") : TEXT("B-E-P-E APRE LA PORTA DELLA PIAZZA") }; break;
		case Square: Out = { N ? TEXT("RAGNI: NON FARTI CIRCONDARE") : TEXT("ATTRAVERSA LA PIAZZA SEPOLTA") }; break;
		case Sarge: Out = { TEXT("ROBOT DELL'OCCHIO. NON SONO TUOI AMICI") }; break;
		case Brood: Out = { TEXT("TIENI LA PIAZZA"), TEXT("CLIC SPARI   DESTRO MIRI   R RICARICHI   G PALLA DI FUOCO") }; break;
		case Mother: Out = { TEXT("LA MADRE DEL NIDO"), TEXT("TOGLILE LE ZAMPE: SENZA ZAMPE NON CORRE") }; break;
		case Offer: Out = { TEXT("IL SERGENTE FA I CONTI CON TE") }; break;
		case Duel: Out = { TEXT("NON STAI CON NESSUNO: DIFENDITI") }; break;
		case Lift: Out = { TEXT("SALI SULLA PIATTAFORMA IN FONDO ALLA PIAZZA") }; break;
		case EyeAwakening::Outside: Out = { TEXT("ESCI") }; break;
		case Pad: Out = { TEXT("LA NAVETTA DEL SERGENTE E' SULLA PISTA"), TEXT("PARLA CON LA SENTINELLA, O FATTI STRADA") }; break;
		case Hack: Out = { TEXT("DIFENDI B-E-P-E MENTRE APRE LA NAVETTA") }; Bar = S.Hack; break;
		case Board: Out = { TEXT("SALI SULLA NAVETTA") }; break;
		case Fly: Out = { TEXT("VIA DI QUI"), TEXT("W S SPINTA   MOUSE DIREZIONE   V VISTA   F SCENDI") }; break;
		case Free: if (S.T < 45.f) { Out = { TEXT("SEI LIBERO: VA' DOVE VUOI"), TEXT("F VICINO A B-E-P-E GLI PARLI   U CHIAMI LA NAVETTA") }; } break;
		default: break;
		}
		if (N && S.Step >= House && S.Step < Lift) { Out.Add(FString::Printf(TEXT("NE RESTANO %d"), N)); }
	}

	namespace
	{
		/** Il dialogo finisce: la camera torna negli occhi. */
		void EndTalk(AEyeSurvivor* P) { P->SetSeatCam(false); S.bLock = false; S.Screen = EScreen::None; }

		/** I soldati della pista ti hanno scoperto. */
		void RaiseAlarm(AEyeSurvivor* P)
		{
			if (S.bAlarm) { return; }
			S.bAlarm = true;
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { E->Provoke(P->GetActorLocation()); E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, false); } }
			Sound(P, TEXT("ship_horn"), 0.9f, 1.3f); Sound(P, TEXT("bell"), 0.9f, 1.4f);
		}
		void Guards(AEyeSurvivor* P, int32 Num, float X)
		{
			for (int32 k = 0; k < Num; ++k)
			{
				if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Ground(X + k * 2.f, (k % 2 ? 1.f : -1.f) * (3.f + k * 3.f)), 0)) { S.Foes.Add(E); E->Provoke(P->GetActorLocation()); E->SetPost(ShipFeet() + FVector(0.f, (k - 1) * 260.f, 0.f), 180.f, false, true); }
			}
			SoundAt(P, TEXT("ship_horn"), Ground(X, 0.f), 1.f, 1.5f);
		}
		/** La guerra in fondo alla pianura: due file che si sparano, chi cade viene rimpiazzato. Non finisce. */
		void FarWar(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
		{
			WarT -= Dt;
			if (WarT > 0.f || !W->IsAreaReady(At(WarX, 0.f), 1)) { return; }
			WarT = 5.f;
			for (int32 s = 0; s < 2; ++s)
			{
				TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L = s ? S.Rivals : S.Pals;
				if (Alive(L) >= 4) { continue; }
				for (int32 k = 0; k < 2; ++k)
				{
					const float Y = FMath::FRandRange(-26.f, 26.f), X = WarX + (s ? 11.f : -11.f);
					if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Ground(X + (s ? 9.f : -9.f), Y), s)) { Truce(E); E->SetPost(Ground(X, Y), s ? 180.f : 0.f, true, true); L.Add(E); }
				}
			}
		}
	}

	void Tick(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
	{
		GW = W;
		const FVector Me = P->GetActorLocation();
		const float X = Me.X / VoxelSize - S.C.X;
		AEyeBepe* B = S.Bepe.Get();
		if (!B) { return; }
		// la corrente torna una fila alla volta
		if (bPower && Lit < LampRows())
		{
			CamT += Dt;
			if (CamT > 0.9f + Lit * 0.55f) { EyeNet::FApplyScope Here; Lamps(Lit, true); SoundAt(P, TEXT("bolt"), At(3.f + Lit * 6.f, 0.f, 8.f), 1.f, 0.6f + Lit * 0.04f); ++Lit; if (Lit == LampRows()) { if (UPointLightComponent* L = Alarm.Get()) { L->SetIntensity(6000.f); } } }
		}
		if (UPointLightComponent* L = Alarm.Get(); L && !bPower) { L->SetIntensity(26000.f * (0.55f + 0.45f * FMath::Sin(S.Clock * 2.6f))); }
		// la pista si prepara mentre si sale
		if (S.Step >= Lift && !S.bPost && W->IsAreaReady(At(PadX0, 0.f), 1) && W->IsAreaReady(At(PadX1, 0.f), 1)) { BuildPad(P, W); }
		if (S.Step >= EyeAwakening::Outside && S.Step < Free && S.bPost) { FarWar(P, W, Dt); }

		if (EyeTalk::On() && S.Step >= Bench && S.Step != Sarge && S.Step != Offer && S.Step != Pad) { EyeTalk::Tick(P, Dt); if (!EyeTalk::On()) { EndTalk(P); } return; }

		switch (S.Step)
		{
		case EyeAwakening::Boot:
		{
			S.bLock = true; S.Screen = EScreen::Black;
			static const float When[BootNum] = { 0.8f, 2.6f, 4.0f, 5.6f, 7.6f, 9.2f, 11.4f, 13.2f, 14.0f };
			while (S.Boot.Num() < BootNum && S.T > When[S.Boot.Num()]) { S.Boot.Add(GBoot[S.Boot.Num()]); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.5f, 1.6f); }
			if (S.bAny && S.T > 1.f && S.Boot.Num() < BootNum) { S.T = FMath::Max(S.T, When[S.Boot.Num()]); break; }   // un tasto: si va avanti
			if (S.Boot.Num() == BootNum && S.BootT > 1.9f) { S.Boot.Add(TEXT("B-E-P-E:  ...BIP?  CHI HA PARLATO?")); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.9f, 2.4f); }
			if (S.Boot.Num() == BootNum + 1 && S.BootT > 0.9f)
			{
				S.Prompt = TEXT("SPAZIO   RISPONDI");
				if (S.bAny) { S.Boot.Add(TEXT("> IO. SONO NEL MURO.")); S.BootT = 0.f; Sound(P, TEXT("power_eye"), 0.9f, 0.7f); }
			}
			if (S.Boot.Num() == BootNum + 2 && S.BootT > 1.5f) { S.Boot.Add(TEXT("B-E-P-E:  NEL MURO?!  NON MUOVERTI.  CIOE'...  ARRIVO!")); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.9f, 2.6f); }
			if (S.Boot.Num() > BootNum + 2 && S.BootT > 2.2f) { Go(1, Cams); S.Screen = EScreen::Camera; S.White = 1.f; Cam = 0; Next = 4.f; B->Place(At(-0.5f, 0.f), 0.f); Say(BEPE, TEXT("ECCOMI! QUALE MURO? CE NE SONO QUATTRO!"), 3.5f); }
			break;
		}
		case Cams:
		{
			S.bLock = true; S.Screen = EScreen::Camera;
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
			if (Focus > 0.01f) { const FRotator To = (B->Head() + FVector(0.f, 0.f, -12.f) - A).Rotation(); Ro = FMath::Lerp(Ro, To, FMath::SmoothStep(0.f, 1.f, Focus) * 0.9f); S.Zoom = FMath::Lerp(95.f, 34.f, FMath::SmoothStep(0.f, 1.f, Focus)); }
			P->SetSeatCam(true, A, true, Ro);
			S.CamName = GCams[Cam].Name;
			// lui ti cerca: corre sotto la telecamera accesa e ci guarda dentro
			if (!bPower)
			{
				static const FVector2D Spot[4] = { FVector2D(10.8f, 0.5f), FVector2D(30.f, -0.6f), FVector2D(26.6f, 1.2f), FVector2D(37.f, 0.f) };
				const FVector To = At(Spot[Cam].X, Spot[Cam].Y);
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
					if (Cam == 3 && !(Hello & 8)) { Hello |= 8; Quiet(); Say(BEPE, TEXT("...DOVE SEI ANDATO? OH. IL CORRIDOIO. DI LI' NON CI PASSO PIU', E' CROLLATO."), 4.f); }
				}
				else { B->Feel(EBepeMood::Scared); }
			}
			if (!bQuake)
			{
				// sopra la testa si combatte: la terra trema, cade polvere, poi il soffitto cede
				Next -= Dt;
				if (Next < 0.f) { Next = FMath::Max(1.6f, 4.4f - S.T * 0.18f); Sound(P, TEXT("explosion_far"), 0.9f, 0.7f); if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { for (int32 k = 0; k < 7; ++k) { const FVector D = At(FMath::FRandRange(2.f, 38.f), FMath::FRandRange(-10.f, 10.f), HallH - 1.5f); FX->Smoke(D, 2, 50.f, FLinearColor(0.4f, 0.36f, 0.3f), 4.f, -90.f); FX->Debris(D, BlockColor(Concrete), 3, FVector::ZeroVector, 60.f, 5.f); } } }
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
					Say(BEPE, TEXT("LA LUCE! E' TORNATA LA LUCE! ...E IL TUO MURO STA CADENDO. DEVI USCIRE DI LI'."), 4.5f);
					Say(BEPE, TEXT("HO UN CORPO! CORSIA B! L'HO TENUTO OLIATO PER TREMILA ANNI. ENTRA!"), 4.5f);
				}
				if (bPower && Cam != 2 && S.T > 6.f) { S.CamName += TEXT("      >  CERCA LA CORSIA B"); }
				if (bPower && Cam == 2)
				{
					B->Arms(EBepeArms::Point, 0.4f);
					if (UPointLightComponent* L = WreckLight.Get()) { L->SetIntensity(9000.f + 5000.f * FMath::Sin(S.Clock * 5.f)); }
					if (Holding(P, Dt, 1.3f, TEXT("TIENI F   ENTRA NEL CORPO"))) { Go(1, Enter); CamView(Cam, RiseFrom, RiseRot); Sound(P, TEXT("power_hack"), 1.f, 0.7f); Quiet(); }
				}
			}
			break;
		}
		case Enter:
		{
			// la coscienza corre dalla telecamera al rottame
			const float K = FMath::Clamp(S.T / 1.5f, 0.f, 1.f), Q = K * K * K;
			P->SetSeatCam(true, FMath::Lerp(RiseFrom, WreckEye() + FVector(0.f, -60.f, 2.f), Q), true, FMath::Lerp(RiseRot, FRotator(-3.f, 90.f, 0.f), FMath::SmoothStep(0.f, 0.75f, K)));
			S.White = Q;
			if (K >= 1.f)
			{
				Go(1, Rise); S.Screen = EScreen::Eyes; S.Lids = 1.f; Phase = 0;
				S.Boot = { TEXT("CORPO: MANUTENTORE DI SALA"), TEXT("BRACCIO DESTRO ............. C'E'"), TEXT("BRACCIO SINISTRO ........... NON TROVATO"), TEXT("QUALCUNO MI STA SALDANDO") }; S.BootT = 0.f;
				B->LookFree(); B->Place(BesideWreck(), (WreckAt() - BesideWreck()).Rotation().Yaw); B->Feel(EBepeMood::Worried);
				B->Weld(WreckAt() + FVector(3.f, -34.f, 47.f), 60.f);
				Sound(P, TEXT("heartbeat"), 1.f, 0.7f);
			}
			break;
		}
		case Rise:
		{
			// apri gli occhi: la prima cosa che vedi e' lui che ti salda il petto
			S.bLock = true;
			P->Teleport(StandAt());
			const float Open = FMath::Clamp((S.T - 1.6f) / 1.3f, 0.f, 1.f), Blink = S.T > 3.8f && S.T < 4.1f ? 0.9f : (S.T > 5.0f && S.T < 5.2f ? 0.7f : 0.f);
			S.Lids = FMath::Max(1.f - FMath::SmoothStep(0.f, 1.f, Open), Blink);
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -60.f, 60.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -30.f, 40.f);
			const FRotator To = (B->Head() + FVector(0.f, 0.f, -8.f) - WreckEye()).Rotation();
			const FRotator Sit(FMath::Lerp(-46.f, To.Pitch, FMath::SmoothStep(1.8f, 4.8f, S.T)) + Pan[1], To.Yaw + Pan[0], FMath::Lerp(11.f, 0.f, FMath::SmoothStep(2.f, 5.5f, S.T)));
			P->SetSeatCam(true, WreckEye(), true, Sit);
			if (S.T > 6.2f || (S.bAny && S.T > 4.f))
			{
				B->Arms(EBepeArms::Idle); B->Hop(120.f); B->Beep();
				S.Boot.Reset(); S.Screen = EScreen::Talk;
				P->SetView(Sit.Yaw, Sit.Pitch);
				EyeTalk::Start(EyeTalk::Wake, nullptr, false);
				Go(1, Meet);
			}
			break;
		}
		case Meet:
		{
			S.bLock = true;
			const FVector Eye = WreckEye();
			EyeTalk::Tick(P, Dt, &Eye);
			if (!EyeTalk::On()) { Go(1, Stand); S.Screen = EScreen::None; Next = 0.f; RiseRot = P->GetView(); B->Go(StandAt() + FVector(70.f, -78.f, 0.f), 130.f); B->Look(StandAt() + FVector(0.f, 0.f, 150.f)); Sound(P, TEXT("metal_break"), 0.6f, 0.7f); Sound(P, TEXT("reload_mag"), 0.7f, 0.5f); }
			break;
		}
		case Stand:
		{
			// si alza: prima cede, poi ci riesce
			S.bLock = true;
			P->Teleport(StandAt());
			Next += Dt;
			const float K = FMath::Clamp(Next / 3.2f, 0.f, 1.f), Up = K < 0.35f ? 0.45f * FMath::Sin(K / 0.35f * PI) : FMath::SmoothStep(0.35f, 1.f, K);
			const FVector To = StandAt() + FVector(0.f, 0.f, P->GetEyeHeight());
			const FRotator End = (B->Head() - To).Rotation();
			P->SetSeatCam(true, FMath::Lerp(WreckEye(), To, Up), true, FMath::Lerp(RiseRot, FRotator(End.Pitch, End.Yaw, 0.f), K) + FRotator(-14.f * FMath::Sin(K * PI), 0.f, 7.f * FMath::Sin(K * 2.f * PI)));
			if (K >= 1.f)
			{
				if (UStaticMeshComponent* Q = Wreck.Get()) { Q->DestroyComponent(); }
				P->SetSeatCam(false); P->SetView(End.Yaw, End.Pitch);
				S.bLock = false; Phase = 0;
				Go(1, Bench, true);
				Sound(P, TEXT("stomp"), 0.8f, 1.2f);
				B->Feel(EBepeMood::Surprised); B->Beep();
				Say(BEPE, TEXT("IN PIEDI! SEI ALTISSIMO!"), 2.6f);
				Say(BEPE, TEXT("...TI MANCA UN BRACCIO. NON GUARDARE. HO GUARDATO IO PER TE. NE HO UNO DI RICAMBIO, SUL BANCO."), 5.f);
			}
			break;
		}
		case Bench:
		{
			Tapes(P);
			const FVector Stool = BenchAt() + FVector(-66.f, 46.f, 50.f), Table = ArmRest();
			if (Phase == 0)
			{
				B->Go(Stool, (Table - Stool).Rotation().Yaw);
				if (S.T > 9.f && FVector::Dist2D(B->Feet(), Stool) > 60.f) { B->Place(Stool, 0.f); }
				if (B->Arrived(50.f)) { B->Look(FVector::Dist2D(Me, Table) < 420.f ? P->GetEye() : Table); }
				if (FVector::Dist2D(Me, Table) < 175.f)
				{
					S.Prompt = TEXT("F   APPOGGIA LA SPALLA"); S.bMineUse = true;
					if (S.bUse || Test())
					{
						Phase = 1; Next = 0.f; S.bLock = true; S.Screen = EScreen::Eyes; S.Lids = 0.f; S.Boot.Reset(); RiseFrom = P->GetEye(); RiseRot = P->GetView();
						B->Place(Stool, (Table - Stool).Rotation().Yaw);
						Quiet(); Say(BEPE, TEXT("FERMO. PIZZICA. ...NON LO SO SE PIZZICA. DIMMELO TU."), 3.6f);
						B->Weld(Table + FVector(-4.f, 9.f, 3.f), 9.f); B->Feel(EBepeMood::Calm); B->LookFree();
					}
				}
			}
			else if (Phase == 1)
			{
				// il braccio del soldato: prima si guarda, poi sale dal banco fino alla spalla
				S.bLock = true;
				Next += Dt;
				const FVector Eye = BenchAt() + FVector(-112.f, -24.f, P->GetEyeHeight());
				const float In = FMath::SmoothStep(0.f, 0.9f, Next), Dock = FMath::SmoothStep(3.4f, 5.0f, Next), Out2 = FMath::SmoothStep(6.8f, 7.6f, Next);
				const FRotator Down = (Table + FVector(0.f, 10.f, 0.f) - Eye).Rotation(), Left(FMath::Lerp(-34.f, -12.f, Out2), FMath::Lerp(Down.Yaw - 4.f, Down.Yaw - 24.f, Out2), 0.f);
				FRotator R = FMath::Lerp(RiseRot, FMath::Lerp(Down, Left, Dock), In);
				const float Hurt = Next > 5.0f && Next < 6.8f ? 1.f : 0.f;
				R += FRotator(FMath::PerlinNoise1D(Next * 14.f), FMath::PerlinNoise1D(Next * 12.f + 9.f), FMath::PerlinNoise1D(Next * 11.f + 31.f)) * (0.5f + 2.2f * Hurt);
				const FVector Cam3 = FMath::Lerp(RiseFrom, Eye, In);
				P->SetSeatCam(true, Cam3, true, R);
				// sdraiato sul banco; poi alla spalla, e alla fine te lo guardi: la mano sale e si gira
				const FVector Hold = Cam3 + R.RotateVector(FMath::Lerp(FVector(17.f, -21.f, -27.f), FVector(22.f, -13.f, -25.f), Out2));
				const FQuat Lie = FRotator(90.f, 96.f, 0.f).Quaternion(), Up = R.Quaternion() * FRotator(FMath::Lerp(112.f, 138.f, Out2), 10.f, 0.f).Quaternion() * FQuat(FVector::UpVector, FMath::DegreesToRadians(26.f * FMath::Sin(FMath::Max(0.f, Next - 6.2f) * 3.4f)));
				for (UStaticMeshComponent* C : { SpareArm.Get(), SpareShell.Get() }) { if (C) { C->SetWorldLocationAndRotation(FMath::Lerp(ArmRest(), Hold, Dock), FQuat::Slerp(Lie, Up, Dock)); } }
				if (Dock > 0.f && Dock < 1.f && Phase2 == 0) { Phase2 = 1; Sound(P, TEXT("reload_mag"), 1.f, 0.55f); }
				if (Next > 5.f && Phase2 == 1) { Phase2 = 2; S.White = 0.8f; Sound(P, TEXT("bolt"), 1.f, 0.7f); Sound(P, TEXT("metal_break"), 0.8f, 0.8f); P->Shake(P, Eye, 0.6f, 900.f); B->Weld(Hold + R.RotateVector(FVector(4.f, 8.f, 2.f)), 2.f); }
				if (Hurt > 0.f) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(P); FX && FMath::FRand() < Dt * 26.f) { FX->Sparks(Hold + R.RotateVector(FVector(6.f, 2.f, 3.f)), R.RotateVector(FVector(0.6f, 0.7f, 0.6f)), 9, FLinearColor(1.f, 0.8f, 0.45f), 420.f); } S.White = FMath::Max(S.White, FMath::FRand() < Dt * 5.f ? 0.35f : 0.f); }
				if (Next > 6.2f && Phase2 == 2) { Phase2 = 3; Sound(P, TEXT("heartbeat"), 1.f, 1.1f); Sound(P, TEXT("power_eye"), 1.f, 0.6f); }
				if (Next > 8.6f)
				{
					for (UStaticMeshComponent* C : { SpareArm.Get(), SpareShell.Get() }) { if (C) { C->DestroyComponent(); } }
					S.Screen = EScreen::None; S.bHand = true; P->StoryKit(true); P->AddPowerEnergy(100.f);
					P->SetSeatCam(false); P->SetView(R.Yaw, R.Pitch);
					S.bLock = false; Phase = 2; S.White = 0.4f;
					B->Arms(EBepeArms::Cheer, 2.4f); B->Feel(EBepeMood::Happy); B->Beep(); B->Hop();
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Flash(Hold, FLinearColor(1.f, 0.5f, 0.15f), 9.f, 700.f, 0.35f); }
					Quiet();
					Say(BEPE, TEXT("MUOVI LE DITA! TUTTE! ...PERCHE' FUMA?"), 3.2f);
					Say(BEPE, TEXT("DENTRO C'ERA UNA COSA CHE BRUCIA. PENSA UNA COSA CALDA. NON VERSO DI ME."), 4.4f);
					Say(BEPE, TEXT("IL SOLDATO DEL BRACCIO AVEVA ANCHE UN FUCILE. L'HO MESSO SULLA CASSA, LA'. IO NON LO TOCCO. MORDE."), 5.2f);
					Go(1, Pick, true); Phase = 0;
				}
			}
			break;
		}
		case Pick:
			Tapes(P);
			if (S.T > 4.f) { B->Go(At(35.2f, -3.2f), -60.f); B->Look(RifleAt()); if (B->Arrived(80.f)) { B->Arms(EBepeArms::Point, 0.4f); } }
			if (FVector::Dist2D(P->GetActorLocation(), RifleAt()) < 185.f)
			{
				S.Prompt = TEXT("F   RACCOGLI IL FUCILE"); S.PromptK = 0.f; S.bMineUse = true;
				if (S.bUse || (Test() && S.T > 6.f))
				{
					if (USceneComponent* Q = Rifle.Get()) { Q->DestroyComponent(true); }
					S.bArmed = S.bGive = true;
					Sound(P, TEXT("pickup"), 1.f, 0.9f); Sound(P, TEXT("reload_mag"), 1.f, 1.f);
					Quiet(); B->LookFree(); B->Arms(EBepeArms::Idle); B->Feel(EBepeMood::Worried);
					Say(BEPE, TEXT("ECCO. ADESSO MORDI ANCHE TU. LA PORTA PERO' E' TROPPO GROSSA DA MORDERE: BRUCIALA."), 4.6f);
					Go(1, Door, true); DoorWas = DoorLeft();
				}
			}
			break;
		case Door:
			Tapes(P); Chatting(P);
			if (S.T < 0.2f) { DoorWas = DoorLeft(); }
			if (S.T < 14.f || X < 34.f) { B->Go(At(33.f, 5.6f), -40.f); }
			else { B->Go(At(35.f, 6.f), -50.f); }
			B->Feel(EBepeMood::Scared);
			if (S.T > 5.f) { B->Arms(EBepeArms::Cover, 0.3f); }
			if (DoorLeft() < DoorWas - 3)
			{
				// il resto viene giu' da solo
				{ EyeNet::FApplyScope Here; Fill(HallX, HallX + 2, -1, 1, 0, 3, 0); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Debris(At(HallX + 1.f, 0.f, 2.f), BlockColor(Rubble), 70, FVector(500.f, 0.f, 200.f), 520.f, 15.f); FX->Smoke(At(HallX + 1.f, 0.f, 1.f), 14, 130.f, FLinearColor(0.3f, 0.27f, 0.24f), 5.f, 60.f); }
				Sound(P, TEXT("collapse"), 1.f, 1.f); P->Shake(P, Me, 0.6f, 3000.f);
				Quiet();
				Say(BEPE, TEXT("HAI ROTTO LA PORTA! ...IO DI SOLITO LE RIPARO. MA QUESTA ERA BRUTTA."), 4.5f);
				B->Arms(EBepeArms::Idle); B->Feel(EBepeMood::Surprised); B->Follow(P);
				Go(1, Corridor, true); Phase = 0;
			}
			break;
		case Corridor:
			Tapes(P); Chatting(P);
			if (S.T > 5.f && Next < S.Clock) { Next = S.Clock + 9.f; Sound(P, TEXT("explosion_far"), 0.7f, 0.8f); P->Shake(P, Me, 0.35f, 2000.f); B->Feel(EBepeMood::Scared); B->Arms(EBepeArms::Cover, 1.2f); }
			if (Phase == 0 && X > 48.f) { Phase = 1; B->Feel(EBepeMood::Sad); Say(BEPE, TEXT("LA TARGHETTA DICE: VISTA SUL PARCO. IO CI HO SEMPRE VISTO QUESTE OSSA. PENSAVO CHE IL PARCO FOSSE COSI'."), 5.5f); }
			if (Phase == 1 && X > 60.f) { Phase = 2; B->Feel(EBepeMood::Happy); Say(BEPE, TEXT("ECCO, SIAMO QUASI DA ME! E' UN PO' IN DISORDINE. ASPETTO GENTE DA QUARANT'ANNI, MA NON OGGI."), 5.f); }
			if (X > CtrX0 + 0.5f) { Go(1, House, true); Phase = 0; B->Go(At(83.f, CtrY - 4.f), 180.f); }
			break;
		case House:
			Tapes(P); if (!S.Foes.Num() && Phase < 2) { Chatting(P); }
			if (Phase == 0)
			{
				if (S.T > 1.f && Next < 1000.f) { Next = 1000.f; B->Feel(EBepeMood::Proud); B->Arms(EBepeArms::Point, 3.f); Say(BEPE, TEXT("CASA MIA! LA LAMPADA L'HO RIPARATA TRENTA VOLTE. E' SEMPRE LA STESSA LAMPADA. CI SIAMO AFFEZIONATI."), 5.2f); Say(BEPE, TEXT("QUELLO E' IL MIO MURO DEI GIORNI. E QUELLO E' IL TOSTAPANE. NON SALUTA, MA ASCOLTA."), 4.6f); }
				if (S.T > 10.f || X > CtrX1 - 4.f) { Phase = 1; Next = 0.f; B->Go(At(CtrX1 - 1.f, -2.4f), 0.f); Say(BEPE, TEXT("LA PORTA DELLA PIAZZA LA APRO IO. LA CHIAVE L'HO FATTA CON UNA FORCHETTA."), 4.f); }
			}
			else if (Phase == 1)
			{
				B->Look(At(CtrX1 + 1.f, -1.6f, 1.f));
				Next += Dt;
				if ((B->Arrived(70.f) || Next > 9.f) && FVector::Dist2D(Me, B->Feet()) < 1000.f) { Phase = 2; Next = 0.f; B->Place(At(CtrX1 - 1.f, -2.4f), 0.f); B->Weld(At(CtrX1 + 0.4f, -2.2f, 1.1f), 2.8f); }
			}
			else if (Phase == 2)
			{
				Next += Dt;
				if (Next > 2.8f)
				{
					Phase = 3; S.Wave = 0;
					{ EyeNet::FApplyScope Here; Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, 0); }
					SoundAt(P, TEXT("collapse"), At(CtrX1 + 2.f, 0.f, 2.f), 0.8f, 1.4f);
					for (int32 k = 0; k < 2; ++k) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Spider, At(SqX0 + 5.f + k * 3.f, k ? 1.f : -1.f, 0.2f))) { S.Foes.Add(E); E->SetPost(Me, 180.f, false, true); } }
					SoundAt(P, TEXT("spider_screech"), At(SqX0 + 4.f, 0.f, 2.f), 1.f, 1.f);
					Quiet(); B->LookFree(); B->Feel(EBepeMood::Scared); B->Hop(); B->Arms(EBepeArms::Cover, 5.f); B->Go(At(76.f, 5.f), 0.f);
					Say(BEPE, TEXT("QUESTI NON SONO CLIENTI! NON SONO CLIENTI!"), 3.f);
				}
			}
			else if (!Alive(S.Foes, 75.f)) { Go(1, Square, true); S.Wave = 0; B->Follow(P); B->Feel(EBepeMood::Worried); Say(BEPE, TEXT("FNORD. RAGNI. IO LI SENTIVO GRATTARE E PENSAVO FOSSERO I TUBI."), 4.f); }
			break;
		case Square:
			Tapes(P); if (!S.Foes.Num()) { Chatting(P); }
			if (!S.Wave && X > SqX0 + 9) { Wave(P, 3, false); B->Feel(EBepeMood::Scared); Quiet(); Say(BEPE, TEXT("NE ARRIVANO TRE! PENSA CALDO! PENSA CALDISSIMO!"), 3.f); }
			else if (S.Wave && !Alive(S.Foes, 75.f)) { Go(1, Sarge); Next = 0.f; Phase = 0; bSecond = false; B->Feel(EBepeMood::Calm); }
			break;
		case Sarge:
			Tapes(P);
			if (!bSecond && S.T > 1.2f)
			{
				// la guerra di sopra scende: due robot dell'Occhio dal buco nel soffitto
				bSecond = true;
				{
					EyeNet::FApplyScope Here;
					FRandomStream R(5);
					for (int32 x = -5; x <= 5; ++x) for (int32 y = -5; y <= 5; ++y) { const float D = FVector2D(x, y).Size(); for (int32 z = SqH - 5; z <= SqH + 12; ++z) { if (D < 4.4f + R.FRandRange(-0.6f, 0.6f)) { EyeStory::Put(W, 115 + x, 6 + y, z, 0); } } const int32 H = FMath::RoundToInt(2.4f - D * 0.6f + R.FRandRange(-0.4f, 0.5f)); for (int32 z = 0; z < H; ++z) { EyeStory::Put(W, 115 + x, 6 + y, z, Clod(x, y, z)); } }
				}
				W->DetonateFX(At(115.f, 6.f, SqH - 2.f), 420.f);
				Sound(P, TEXT("explosion_near"), 0.9f, 0.8f);
				P->Shake(P, Me, 0.8f, 4000.f);
				B->Feel(EBepeMood::Surprised);
				for (int32 k = 0; k < 2; ++k) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, At(111.f + k * 9.f, 1.f - k * 2.f, 0.3f), 0)) { E->NpcName = k ? TEXT("SOLDATO") : TEXT("SERGENTE"); E->SetPost(Me + FVector(230.f, k ? 170.f : -120.f, 0.f), 180.f, false, true); Truce(E); S.Pals.Add(E); } }
			}
			if (Phase == 0 && S.T > 3.6f)
			{
				AEyeTerraEnemy* Sg = nullptr;
				for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Pals) { if (E.IsValid() && !E->IsDead()) { Sg = E.Get(); break; } }
				if (Sg && FVector::Dist2D(Sg->GetActorLocation(), Me) > 620.f && S.T < 8.f) { break; }
				if (Sg) { Phase = 1; S.bLock = true; S.Screen = EScreen::Talk; Quiet(); Sg->SetActorRotation(FRotator(0.f, (Me - Sg->GetActorLocation()).Rotation().Yaw, 0.f)); EyeTalk::Start(EyeTalk::Sergeant, Sg); }
				else { Phase = 2; }
			}
			else if (Phase == 1) { EyeTalk::Tick(P, Dt); if (!EyeTalk::On()) { EndTalk(P); Phase = 2; } }
			if (Phase == 2)
			{
				B->Feel(EBepeMood::Worried); P->RefillAmmo();
				Go(1, Brood, true); S.Wave = 1; Wave(P, 5, false);
			}
			break;
		case Brood:
			Tapes(P);
			if (!Alive(S.Foes, 90.f)) { if (S.Wave < 3) { Wave(P, 5, false); } else { Go(1, Mother); Wave(P, 3, true); B->Feel(EBepeMood::Scared); Say(SERGEANT, TEXT("QUELLA GROSSA E' LA MADRE. NESSUNO TORNA SU FINCHE' RESPIRA!"), 4.f); } }
			break;
		case Mother:
			Tapes(P);
			if (S.T > 1.f && !Alive(S.Foes, 120.f)) { Go(1, Offer, true); Phase = 0; B->Feel(EBepeMood::Happy); B->Arms(EBepeArms::Cheer, 2.5f); }
			break;
		case Offer:
		{
			Tapes(P);
			AEyeTerraEnemy* Sg = nullptr;
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Pals) { if (E.IsValid() && !E->IsDead() && E->NpcName == TEXT("SERGENTE")) { Sg = E.Get(); } }
			if (Phase == 0)
			{
				if (S.T < 2.2f) { if (Sg) { Sg->SetPost(Me + (Sg->GetActorLocation() - Me).GetSafeNormal2D() * 260.f, 180.f, false, true); } break; }
				if (!Sg) { Say(BEPE, TEXT("IL SERGENTE NON C'E' PIU'. MA HA DETTO CHE DI SOPRA HA UNA NAVETTA. ...AVEVA."), 4.6f); Go(1, Lift, true); break; }
				if (FVector::Dist2D(Sg->GetActorLocation(), Me) > 600.f && S.T < 9.f) { break; }
				Phase = 1; S.bLock = true; S.Screen = EScreen::Talk; Quiet();
				Sg->SetActorRotation(FRotator(0.f, (Me - Sg->GetActorLocation()).Rotation().Yaw, 0.f));
				EyeTalk::Start(EyeTalk::Enlist, Sg);
			}
			EyeTalk::Tick(P, Dt);
			if (EyeTalk::On()) { break; }
			EndTalk(P);
			if (EyeTalk::Did(EyeTalk::Refused))
			{
				for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Pals) { if (E.IsValid() && !E->IsDead()) { E->Provoke(Me); E->SetPost(E->GetActorLocation(), 0.f, false); S.Foes.Add(E); } }
				S.Pals.Reset();
				Go(1, Duel); B->Feel(EBepeMood::Scared); Sound(P, TEXT("bell"), 0.9f, 1.3f);
				break;
			}
			Go(1, Lift, true); B->Feel(EBepeMood::Surprised);
			Say(BEPE, TEXT("HAI SENTITO? LA NAVETTA E' DI SOPRA. E LUI E' DI SOTTO. ...NON HO DETTO NIENTE. BIP."), 4.8f);
			break;
		}
		case Duel:
			if (!Alive(S.Foes, 90.f))
			{
				Go(1, Lift, true); B->Feel(EBepeMood::Sad);
				Say(BEPE, TEXT("...QUESTI NON LI SO RIPARARE."), 3.2f);
				Say(BEPE, TEXT("AVEVA UNA NAVETTA, DI SOPRA. NON GLI SERVE PIU'. A NOI SI'."), 4.2f);
			}
			break;
		case Lift:
			Tapes(P); if (S.T > 12.f) { Chatting(P); }
			if (X > 156.2f && FMath::Abs(Me.Y / VoxelSize - S.C.Y) < 2.8f) { S.Hold += Dt; } else { S.Hold = 0.f; }
			if (S.Hold > 0.7f)
			{
				Go(1, Ride); Drops = 0;
				{ EyeNet::FApplyScope Here; Fill(154, 155, -1, 1, 0, 3, Steel); }
				for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Pals) { if (E.IsValid()) { E->Destroy(); } }
				S.Pals.Reset();
				Sound(P, TEXT("bolt"), 1.f, 0.5f); Sound(P, TEXT("factory_hum"), 0.9f, 0.7f);
				Quiet();
				B->Place(At(LiftX - 0.5f, -0.5f) + FVector(72.f, -58.f, 2.f), 160.f);
			}
			break;
		case Ride:
		{
			const float K = FMath::Clamp(S.T / RideTime, 0.f, 1.f), Q = FMath::Lerp(K, FMath::SmoothStep(0.f, 1.f, K), 0.4f), H = (S.Top - S.C.Z) * Q;
			const FVector Mid = At(LiftX - 0.5f, -0.5f, H);
			if (UStaticMeshComponent* C = Platform.Get()) { C->SetWorldLocation(Mid); }
			P->Teleport(Mid + FVector(-45.f, 0.f, 2.f));
			B->Carry(Mid + FVector(72.f, -58.f, 2.f));
			S.bLock = false;
			struct FTale { const TCHAR* Who; const TCHAR* Text; EBepeMood Mood; };
			static const FTale Tale[6] = { { TEXT(""), TEXT("QUI SOTTO, NEL 2031, MI SPENSERO."), EBepeMood::Sad }, { BEPE, TEXT("QUESTE LE CONOSCO! CASE SOPRA CASE. OGNUNA CREDEVA DI ESSERE L'ULTIMA."), EBepeMood::Surprised },
				{ BEPE, TEXT("QUI NON SPOLVERO MAI. CI SONO TROPPE OSSA, E TUTTE INSIEME."), EBepeMood::Sad }, { TEXT(""), TEXT("MARMO E ORO. QUI SI E' COMBATTUTO CONTRO IL CIELO. IL CIELO HA PERSO."), EBepeMood::Calm },
				{ BEPE, TEXT("DA QUI IN SU SOLO FERRO. FERRO SU FERRO. LA STESSA GUERRA, UNO STRATO ALLA VOLTA."), EBepeMood::Worried }, { BEPE, TEXT("NON SONO MAI USCITO. MI TIENI LA PINZA? ...NON DIRLO A NESSUNO."), EBepeMood::Scared } };
			if (static const float Kt[6] = { 0.02f, 0.14f, 0.31f, 0.47f, 0.63f, 0.81f }; Drops < 6 && Q > Kt[Drops]) { Quiet(); Say(Tale[Drops].Who, Tale[Drops].Text, (RideTime - 3.f) / 6.f - 0.3f); B->Feel(Tale[Drops].Mood); ++Drops; }
			if (FMath::FRand() < Dt * 1.6f * K) { Sound(P, TEXT("explosion_far"), 0.3f + 0.7f * K, FMath::FRandRange(0.8f, 1.1f)); }
			if (K >= 1.f && (S.bPost || S.T > RideTime + 25.f))
			{
				{ EyeNet::FApplyScope Here; Fill(156, 161, -3, 2, S.Top - S.C.Z - 1, S.Top - S.C.Z - 1, Steel); }
				P->Teleport(Mid + FVector(-35.f, 0.f, 4.f));
				B->Follow(P);
				Go(1, EyeAwakening::Outside, true);
				Sound(P, TEXT("bell"), 0.8f, 0.7f);
			}
			break;
		}
		case EyeAwakening::Outside:
			Chatting(P);
			if (X > 171.f)
			{
				ShowTitle(TEXT("LA GUERRA ETERNA"), TEXT("ANNO SCONOSCIUTO. SI COMBATTE DA CENTOMILA ANNI, E OGNI MATTINA DA CAPO")); Sound(P, TEXT("ship_horn"), 1.f, 0.6f);
				Go(1, Pad, true); B->Feel(EBepeMood::Surprised); Next = 0.f;
				Say(BEPE, TEXT("...E' GRANDE. NESSUNO MI AVEVA DETTO CHE FUORI NON HA IL SOFFITTO."), 5.f);
				Say(BEPE, TEXT("ECCOLA! LA NAVETTA DEL SERGENTE! CON QUELLA ANDIAMO DOVE NON SPARANO."), 4.6f);
			}
			break;
		case Pad:
		{
			if (!S.bPost) { break; }
			AEyeTerraEnemy* Se = S.Nine.Get();
			if (EyeTalk::On()) { EyeTalk::Tick(P, Dt); if (!EyeTalk::On()) { EndTalk(P); if (EyeTalk::Did(EyeTalk::Alarm)) { RaiseAlarm(P); } else if (EyeTalk::Did(EyeTalk::Pass)) { Phase = 5; } TalkAgain = S.Clock + 6.f; } break; }
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (!E.IsValid() || E->IsDead() || E->IsHostile()) { RaiseAlarm(P); break; } }   // hai sparato tu per primo
			if (!S.bAlarm && Phase != 5 && Se && !Se->IsDead())
			{
				const float D = FVector::Dist2D(Me, Se->GetActorLocation());
				if (D < 560.f && S.Clock > TalkAgain)
				{
					if (!EyeTalk::Did(EyeTalk::Later) || D < 260.f)
					{
						S.Prompt = TEXT("F   PARLA CON LA SENTINELLA"); S.bMineUse = true;
						if (S.bUse || D < 380.f || Test()) { S.bLock = true; S.Screen = EScreen::Talk; Quiet(); Se->SetActorRotation(FRotator(0.f, (Me - Se->GetActorLocation()).Rotation().Yaw, 0.f)); EyeTalk::Start(EyeTalk::Sentry, Se); break; }
					}
				}
				if (FVector::Dist2D(Me, ShipFeet()) < 520.f) { Say(SENTRY, TEXT("EHI! LONTANO DALLA NAVETTA! ALLARME!"), 3.f); RaiseAlarm(P); }
			}
			else { Chatting(P); }
			if (S.bAlarm) { B->Feel(EBepeMood::Scared); }
			// via libera (con le buone o con le cattive): B-E-P-E va alla navetta
			if ((S.bAlarm && !Alive(S.Foes, 0.f)) || Phase == 5)
			{
				const bool bQuiet = Phase == 5;
				Go(1, Hack); S.Hack = 0.f; S.Wave = bQuiet ? 10 : 0; Next = 3.f; Phase = 0;
				Quiet();
				Say(BEPE, bQuiet ? TEXT("CI HA CREDUTO! NON HO MAI DETTO UNA BUGIA COSI' LUNGA! LA APRO, TU FA' LA FACCIA DA MANUTENZIONE.") : TEXT("LA APRO IO! E' CHIUSA A CHIAVE, MA IO HO LA FORCHETTA! TIENILI LONTANI!"), 4.4f);
			}
			break;
		}
		case Hack:
		{
			const FVector Side = ShipFeet() + FVector(-40.f, -265.f, 0.f);
			B->Go(Side, 90.f);
			if (FVector::Dist2D(B->Feet(), Side) < 90.f || S.T > 9.f)
			{
				if (!B->IsWelding()) { B->Place(Side, 90.f); B->Weld(Side + FVector(0.f, 45.f, 62.f), 60.f); }
				S.Hack = FMath::Min(1.f, S.Hack + Dt / (Test() ? 9.f : 24.f) * (FVector::Dist2D(Me, ShipFeet()) < 2600.f ? 1.f : 0.f));
			}
			// arrivano: con la bugia te ne accorgi a meta', senza sono subito qui
			const int32 Live = Alive(S.Foes, 0.f);
			if (S.Wave == 10 && S.Hack > 0.45f) { S.Wave = 1; S.bAlarm = true; Quiet(); if (EyeTalk::Did(EyeTalk::Refused)) { Say(SENTRY, TEXT("ASPETTA. IL SERGENTE NON RISPONDE ALLA RADIO. E TU COME... FERMATELI!"), 4.5f); } else { Say(SERGEANT, TEXT("QUI SERGENTE. QUALI MOTORI? IO NON HO MANDATO NESSUNO. FERMATELI!"), 4.5f); } Sound(P, TEXT("ship_horn"), 1.f, 1.3f); for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { E->Provoke(Me); E->SetPost(E->GetActorLocation(), 0.f, false); } } B->Feel(EBepeMood::Scared); }
			else if (S.Wave < 2 && S.Hack > (S.Wave ? 0.58f : 0.08f) && Live < 3) { ++S.Wave; Guards(P, 3, 282.f); Say(BEPE, S.Wave == 1 ? TEXT("NE ARRIVANO ALTRI! QUANTI FRATELLI HA QUESTA SENTINELLA?") : TEXT("ANCORA UN ATTIMO! STO PARLANDO COL TETTUCCIO!"), 3.6f); }
			if (S.Hack >= 1.f)
			{
				Go(1, Board); B->Arms(EBepeArms::Cheer, 3.f); B->Feel(EBepeMood::Happy); B->Beep(); B->Hop(); B->Follow(P);
				Quiet(); Say(BEPE, TEXT("APERTA! HA DETTO SI'! SALI, SALI, SALI!"), 3.4f);
				SoundAt(P, TEXT("power_hack"), ShipFeet(), 1.f, 0.8f);
			}
			break;
		}
		case Board:
			if (FVector::Dist2D(Me, ShipFeet()) < 620.f)
			{
				S.Prompt = TEXT("F   RUBA LA NAVETTA"); S.bMineUse = true;
				if (S.bUse || (Test() && S.T > 2.f))
				{
					AEyeWingShip* Sh = AEyeWingShip::Mine(P);
					if (!Sh) { Sh = AEyeWingShip::ParkForStory(P, ShipFeet(), 0.f); }
					if (Sh) { Go(1, Fly); Sh->SitDownPublic(P); B->Hide(true); Quiet(); Say(BEPE, TEXT("IO STO QUI DIETRO. NON SOFFRO IL VUOTO. ...COS'E' IL VUOTO?"), 4.f); }
				}
			}
			break;
		case Fly:
			if (P->IsRiding() && S.T > 7.f && (S.T > 45.f || FVector::Dist(Me, ShipFeet()) > 24000.f))
			{
				ShowTitle(TEXT("DI NESSUNO"), TEXT("UN FUCILE, UN PUGNO DI FUOCO, UNA NAVETTA RUBATA E UN AMICO"));
				Sound(P, TEXT("bell"), 1.f, 0.8f);
				Say(BEPE, TEXT("GUARDA, %N%! DA QUASSU' LA GUERRA E' PICCOLA PICCOLA."), 4.5f);
				Say(BEPE, TEXT("DOVE ANDIAMO? IO DICO: DAPPERTUTTO. UNA COSA ALLA VOLTA."), 4.f);
				Go(1, Free, true);
				for (TArray<TWeakObjectPtr<AEyeTerraEnemy>>* L : { &S.Foes, &S.Pals, &S.Rivals }) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : *L) { if (E.IsValid() && FVector::Dist(E->GetActorLocation(), Me) > 5000.f) { E->Destroy(); } } L->Reset(); }
			}
			else if (!P->IsRiding() && S.T > 1.f) { Go(1, Board); B->Hide(false); B->Follow(P); }
			break;
		case Free: Chatting(P); break;
		default: break;
		}
		// scavare e' permesso: chi esce da solo in superficie arriva alla pista a modo suo
		if (S.Step >= Corridor && S.Step < Ride && !EyeTalk::On() && Me.Z / VoxelSize > S.Top - 3) { S.bArmed = S.bGive = true; Quiet(); S.Foes.Reset(); B->Follow(P); Go(1, Pad, true); ShowTitle(TEXT("LA GUERRA ETERNA"), TEXT("TI SEI FATTO STRADA DA SOTTO, UN BLOCCO ALLA VOLTA")); }
	}

	void Play(AEyeSurvivor* P, AEyeVoxelWorld* W)
	{
		auto Kill = [&]() { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { E->DebugKill(FVector(1.f, 0.f, 0.3f)); break; } } };
		static int32 Seen = -1; static float ShotT = 0.f, KillT = 0.f;
		if (Seen != S.Step) { Seen = S.Step; ShotT = 0.f; KillT = 0.f; }
		const float Was = ShotT, Dt = FMath::Min(P->GetWorld()->GetDeltaSeconds(), 0.1f); ShotT += Dt; KillT += Dt;
		auto Once = [&](float T) { return Was < T && ShotT >= T; };
		auto Check = [](bool bOk, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), What); };
		AEyeBepe* B = S.Bepe.Get();
		auto LookBepe = [&]() { if (B) { const FRotator R = (B->Head() - P->GetEye()).Rotation(); P->SetView(R.Yaw, R.Pitch); } };
		// i dialoghi: una foto a ogni tanto, si sceglie da soli
		static float TalkT = 0.f; static int32 Shots = 0;
		if (EyeTalk::On()) { const float Tw = TalkT; TalkT += Dt; for (float T : { 1.6f, 6.f, 14.f }) { if (Tw < T && TalkT >= T && Shots < 24) { Snap(*FString::Printf(TEXT("d%02d_%s"), Shots++, EyeTalk::View().Rows.Num() ? TEXT("scelta") : TEXT("frase"))); } } } else { TalkT = 0.f; }
		switch (S.Step)
		{
		case EyeAwakening::Boot: if (Once(4.f)) { Snap(TEXT("01nero")); } S.bAny = ShotT > 5.f && FMath::Fmod(ShotT, 0.7f) < 0.05f; break;
		case Cams:
			if (Once(3.5f)) { Snap(TEXT("02camera1")); }
			S.Move.Y = (ShotT > 5.f && ShotT < 5.2f) || (ShotT > 10.f && ShotT < 10.2f) || (ShotT > 13.f && ShotT < 13.2f) || (ShotT > 14.5f && ShotT < 14.7f) || (bPower && ShotT > 24.f && ShotT < 24.2f) || (bPower && ShotT > 25.f && ShotT < 25.2f) ? 1.f : 0.f;
			if (Once(9.f)) { Snap(TEXT("03camera2")); } if (Once(12.5f)) { Snap(TEXT("04camera3")); } if (Once(18.2f)) { Snap(TEXT("06crollo")); } if (Once(23.f)) { Snap(TEXT("07luce")); }
			if (Once(26.4f)) { Snap(TEXT("08relittoluce")); }
			break;
		case Rise: if (Once(3.2f)) { Snap(TEXT("09occhi")); } if (Once(5.5f)) { Snap(TEXT("10salda")); } break;
		case Stand: if (Once(2.f)) { Snap(TEXT("11alza")); } break;
		case Bench:
			if (Phase == 0) { if (Once(2.f)) { LookBepe(); Snap(TEXT("12sala")); } if (Once(5.f)) { P->Teleport(At(35.5f, 5.5f, 0.1f)); P->SetView(18.f, -12.f); } if (Once(8.f)) { Snap(TEXT("13banco")); } if (Once(9.f)) { P->Teleport(At(36.6f, 6.5f, 0.1f)); } }
			else { static int32 Q = 0; const float T[5] = { 1.6f, 4.2f, 5.2f, 7.1f, 8.3f }; if (Q < 5 && Next > T[Q]) { Snap(*FString::Printf(TEXT("14braccio%d"), Q)); ++Q; } }
			break;
		case Door:
			if (Once(0.6f)) { P->Teleport(At(32.f, 0.f, 0.1f)); P->SetView(0.f, -4.f); }
			if (Once(1.6f)) { Snap(TEXT("16fucile")); Check(P->GetGunIndex() == RifleSlot && !P->IsPowerHand(), *FString::Printf(TEXT("in mano solo il fucile (arma %d)"), P->GetGunIndex())); }
			if (ShotT > 3.f) { S.bQuick = FMath::Fmod(ShotT, 2.f) < 0.05f; if (Was < 4.62f && ShotT >= 4.62f) { Snap(TEXT("16fuoco")); } }
			break;
		case Pick:
			if (Once(0.8f)) { P->SetView(-60.f, -6.f); Check(P->GetEquipped(0) == P->GetEquipped(3) && P->OwnsPower(P->GetPower()), TEXT("un solo potere: la palla di fuoco")); Check(!(P->GetLostLimbs() & 1), TEXT("il braccio sinistro c'e'")); }
			if (Once(2.4f)) { Snap(TEXT("15mano")); Check(P->IsPowerHand(), TEXT("la mano del fuoco e' alzata")); }
			if (Once(3.f)) { P->Teleport(At(35.f, -5.f, 0.1f)); P->SetView((RifleAt() - P->GetEye()).Rotation().Yaw - 4.f, (RifleAt() - P->GetEye()).Rotation().Pitch); }
			if (Once(5.f)) { Snap(TEXT("15fucile")); }
			break;
		case Corridor: if (Once(1.f)) { Snap(TEXT("17aperta")); P->Teleport(At(49.5f, -0.8f, 0.1f)); P->SetView(30.f, 0.f); } if (Once(4.f)) { LookBepe(); Snap(TEXT("18finestre")); } if (Once(5.f)) { P->Teleport(At(61.f, 0.f, 0.1f)); } if (Once(7.f)) { P->Teleport(At(CtrX0 + 2.f, 0.f, 0.1f)); P->SetView(35.f, 0.f); } break;
		case House: if (Once(2.f)) { P->Teleport(At(82.5f, CtrY - 6.5f, 0.1f)); P->SetView(84.f, -6.f); } if (Once(4.f)) { Snap(TEXT("19casa")); } if (Once(11.f)) { P->Teleport(At(CtrX1 - 5.f, 0.5f, 0.1f)); P->SetView(-25.f, -14.f); } if (Phase == 2) { P->SetView(-30.f, -16.f); static bool b = false; if (!b && Next > 1.4f) { b = true; Snap(TEXT("20porta")); } } if (Phase == 3 && KillT > 3.f) { KillT = 2.f; Kill(); } if (Phase < 3) { KillT = 0.f; } break;
		case Square: if (Once(1.f)) { P->Teleport(At(SqX0 + 3.f, 0.f, 0.1f)); P->SetView(0.f, 4.f); } if (Once(3.f)) { Snap(TEXT("21piazza")); P->Teleport(At(SqX0 + 11.f, 0.f, 0.1f)); } if (ShotT > 4.f && ShotT < 9.f) { S.bQuick = FMath::Fmod(ShotT, 1.4f) < 0.05f; } if (Once(5.8f)) { Snap(TEXT("22ragni")); } if (ShotT > 9.f && KillT > 0.6f) { KillT = 0.f; Kill(); } break;
		case Sarge: if (Once(1.f)) { P->SetView(15.f, 3.f); } if (Once(3.f)) { Snap(TEXT("23sergente")); } break;
		case Brood: if (Once(4.f)) { Snap(TEXT("24piazza")); } if (Once(5.f)) { S.bQuick = true; } if (Once(5.5f)) { Snap(TEXT("25tuttedue")); } if (ShotT > 7.f && KillT > 0.5f) { KillT = 0.f; Kill(); } break;
		case Mother: if (Once(1.f)) { P->SetView(0.f, 0.f); } if (Once(4.f)) { Snap(TEXT("26madre")); } if (ShotT > 6.f && KillT > 0.6f) { KillT = 0.f; Kill(); } break;
		case Duel: if (Once(2.f)) { Snap(TEXT("26sergente")); } if (ShotT > 4.f && KillT > 1.f) { KillT = 0.f; Kill(); } break;
		case Lift: if (Once(1.f)) { P->Teleport(At(SqX1 - 4.f, 0.f, 0.1f)); P->SetView(0.f, 2.f); } if (Once(3.f)) { Snap(TEXT("27ascensore")); P->Teleport(At(LiftX - 0.5f, -0.5f, 0.1f)); } break;
		case Ride: if (Once(2.f)) { P->SetView(-20.f, -4.f); } if (Once(5.f)) { Snap(TEXT("28strati1")); } if (Once(14.f)) { Snap(TEXT("29strati2")); } if (Once(24.f)) { Snap(TEXT("30strati3")); } break;
		case EyeAwakening::Outside: if (Once(1.5f)) { P->SetView(0.f, 0.f); } if (Once(3.f)) { Snap(TEXT("31uscita")); } if (Once(4.f)) { P->Teleport(At(175.f, 0.f, S.Top - S.C.Z + 1.f)); } break;
		case Pad:
			if (!S.bPost) { break; }
			if (Once(3.f)) { Snap(TEXT("32guerra")); P->Teleport(Ground(214.f, -9.f)); P->SetView(14.f, 0.f); } if (Once(6.f)) { Snap(TEXT("33pista")); Check(AEyeWingShip::Mine(P) && AEyeWingShip::Mine(P)->IsLanded(), TEXT("la navetta e' posata sulla pista")); }
			if (Once(7.f)) { P->Teleport(At(PadX0 - 2.f, 1.f, PadZ + 0.2f)); P->SetView(10.f, 0.f); }
			if (S.bAlarm && KillT > 0.8f && ShotT > 12.f && !EyeTalk::On()) { KillT = 0.f; Kill(); }
			break;
		case Hack: if (Once(1.f)) { P->Teleport(ShipFeet() + FVector(-420.f, -420.f, 6.f)); } if (Once(5.f)) { LookBepe(); Snap(TEXT("34apre")); } if (Once(9.f)) { P->SetView(0.f, 0.f); Snap(TEXT("35difendi")); } if (KillT > 3.f) { KillT = 1.8f; Kill(); } break;
		case Board: if (Once(0.5f)) { P->Teleport(ShipFeet() + FVector(-480.f, 200.f, 6.f)); P->SetView(-20.f, 6.f); } if (Once(1.5f)) { Snap(TEXT("36sali")); } break;
		case Fly: if (Once(2.f)) { Snap(TEXT("37volo1")); Check(P->IsRiding(), TEXT("al timone della navetta rubata")); } S.bThrust = ShotT > 1.f; if (Once(6.5f)) { Snap(TEXT("38volo2")); } break;
		case Free:
			S.bThrust = ShotT < 3.f;
			if (Once(3.f)) { Snap(TEXT("39libero")); }
			if (Once(6.f)) { if (AEyeWingShip* Sh = AEyeWingShip::Mine(P)) { Sh->StandUpPublic(P); } P->Teleport(Ground(222.f, 0.f)); P->SetView(0.f, -4.f); }
			if (Once(9.f)) { LookBepe(); Snap(TEXT("40insieme")); Check(B && !B->IsAway() && FVector::Dist2D(B->Feet(), P->GetActorLocation()) < 900.f, TEXT("B-E-P-E scende con te")); S.bThird = true; }
			if (Once(11.f)) { Snap(TEXT("41fuori")); }
			if (Once(12.f)) { S.bThird = true; if (B) { P->SetView((B->Head() - P->GetEye()).Rotation().Yaw, (B->Head() - P->GetEye()).Rotation().Pitch); } S.bUseTest = true; }
			if (ShotT > 14.f && (!EyeTalk::On() || ShotT > 70.f)) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: OK la campagna fino alla navetta in %.0f s"), S.Clock); UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: FINE")); FGenericPlatformMisc::RequestExit(false); }
			break;
		default: break;
		}
	}
}
