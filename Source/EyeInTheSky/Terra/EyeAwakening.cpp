// EYE IN THE SKY - (Claude di Manu) CAPITOLO 1, ACCENSIONE: il risveglio (EyeStory.h). Un livello chiuso sotto terra, tutto di blocchi veri:
//   la sala dei server (ti svegli nelle telecamere, il soffitto cede, torna la corrente, entri nel rottame), il corridoio con le finestre
//   sulla terra, la sala di controllo con NOVE (il primo robot che hackeri), la piazza sepolta (i ragni, il fucile, la madre), l'ascensore
//   che risale trecentomila anni di strati, e fuori la guerra.
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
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
		struct FCam { float X, Y, Z, Yaw, Pitch; const TCHAR* Name; };
		const FCam GCams[4] = {
			{ 2.f, 0.f, 9.f, 0.f, -13.f, TEXT("TELECAMERA 1   SALA SERVER, INGRESSO") }, { 38.f, -1.f, 9.f, 180.f, -15.f, TEXT("TELECAMERA 2   SALA SERVER, FONDO") },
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

		int32 Cam = 0, CamSeen = 0, Lit = 0, Drops = 0;
		bool bQuake = false, bPower = false, bSecond = false;
		float Pan[2] = { 0.f, 0.f }, CamT = 0.f, WasMove = 0.f, Next = 0.f;
		TWeakObjectPtr<UStaticMeshComponent> Wreck, Platform;
		TWeakObjectPtr<UPointLightComponent> Alarm, WreckLight;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Decks;
		FVector RiseFrom = FVector::ZeroVector;
		FRotator RiseRot = FRotator::ZeroRotator;
		bool bStanding = false;

		AEyeVoxelWorld* GW = nullptr;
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
			// la nicchia dove NOVE si ricarica da chissa' quanto
			Fill(81, 85, CtrY - 1, CtrY, 0, 5, Steel); Fill(82, 84, CtrY - 2, CtrY, 0, 4, 0); Fill(82, 84, CtrY + 1, CtrY + 1, 0, 4, Electronics);
			for (int32 z = 0; z < 5; ++z) { EyeStory::Put(GW, 81, CtrY - 2, z, z % 2 ? (uint8)NeonRed : (uint8)Steel); EyeStory::Put(GW, 85, CtrY - 2, z, z % 2 ? (uint8)NeonRed : (uint8)Steel); }
			// la porta blindata sulla piazza
			Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, Steel);
			if (AEyeStoryProps* Pr = S.Props.Get())
			{
				Pr->Sign(TEXT("PIAZZA"), At(CtrX1, 0.f, 5.f) + FVector(18.f, 0.f, 0.f), 180.f, 44.f, FColor(120, 255, 190));
				Pr->Sign(TEXT("UNITA' 9"), At(83.f, CtrY - 2.f, 5.f) + FVector(0.f, 22.f, 8.f), -90.f, 28.f, FColor(255, 120, 60));
				Pr->Light(At(83.f, CtrY - 3.f, 4.f), FLinearColor(1.f, 0.22f, 0.10f), 12000.f, 700.f);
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
				for (int32 x = -Ra; x <= Ra; ++x) for (int32 y = -Ra; y <= Ra; ++y) { const int32 H = FMath::RoundToInt(Ra * 0.8f - FVector2D(x, y).Size() * 0.8f + R.FRandRange(-0.4f, 0.5f)); for (int32 z = 0; z < H; ++z) { if (EyeStory::Get(GW, Cx + x, Cy + y, z) == 0) { EyeStory::Put(GW, Cx + x, Cy + y, z, R.FRand() < 0.6f ? (uint8)Dirt : (uint8)Rubble); } } }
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
				for (int32 k = 0; k < 4; ++k) { Pr->Light(At(104.f + k * 13.f, k % 2 ? 5.f : -5.f, 11.f), k % 2 ? FLinearColor(1.f, 0.72f, 0.42f) : FLinearColor(0.45f, 0.75f, 1.f), 26000.f, 2100.f); }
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
				for (int32 z = 0; z < H; ++z) { const float Q = R.FRand(); EyeStory::Put(W, HoleX + x, y, z, Q < 0.45f ? (uint8)Dirt : (Q < 0.75f ? (uint8)Rubble : (Q < 0.9f ? (uint8)ConcreteDark : (uint8)Rebar))); }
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
		Cam = CamSeen = Lit = Drops = 0; bQuake = bPower = bSecond = bStanding = false; Pan[0] = Pan[1] = CamT = WasMove = Next = 0.f;
		if (AEyeStoryProps* Old = S.Props.Get()) { Old->Destroy(); }
		S.Props = P->GetWorld()->SpawnActor<AEyeStoryProps>(At(0.f, 0.f), FRotator::ZeroRotator);
		const double T0 = FPlatformTime::Seconds();
		FRandomStream R(2031);
		BuildHall(R); BuildCorridor(R); BuildControl(R); BuildSquare(R); BuildShaft(R);
		if (AEyeStoryProps* Pr = S.Props.Get())
		{
			for (const FTape& Q : GTapes) { EyeStory::Put(W, FMath::FloorToInt(Q.X), FMath::FloorToInt(Q.Y + 0.5f), 0, Steel); Pr->Put(TEXT("RIS_Nastro"), At(Q.X - 0.2f, Q.Y, Q.Z), FRotator(0.f, Q.Yaw, 0.f)); Pr->Light(At(Q.X, Q.Y, Q.Z + 1.2f), FLinearColor(1.f, 0.66f, 0.3f), 1500.f, 260.f); }
		}
		S.bBuilt = true;
		UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: costruito in %.2f s"), FPlatformTime::Seconds() - T0);
	}

	void Resume(AEyeSurvivor* P)
	{
		const int32 St = S.Step;
		S.Screen = EScreen::None; S.Lids = 0.f; S.bLock = St < Hall;
		P->SetSeatCam(false);
		S.bArmed = St > Gun;
		if (St >= Hall && !bQuake) { Quake(P, GW); bPower = true; for (int32 r = 0; r < LampRows(); ++r) { EyeNet::FApplyScope Here; Lamps(r, true); } Lit = LampRows(); if (UStaticMeshComponent* Q = Wreck.Get()) { Q->DestroyComponent(); } }
		if (St >= Square) { EyeNet::FApplyScope Here; Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, 0); }
		const FVector To = St < Hall ? StandAt() : (St < Mind ? At(WreckX + 3.f, 0.f, 0.1f) : (St == Mind ? At(CtrX0 + 2.f, 0.f, 0.1f) : (St < Lift ? At(SqX0 + 4.f, 0.f, 0.1f) : (St < Outside ? At(SqX1 - 3.f, 0.f, 0.1f) : At(163.f, 0.f, S.Top - S.C.Z + 0.1f)))));
		P->Teleport(To); P->SetView(0.f, 0.f);
		if (AEyeTerraEnemy* N = S.Nine.Get(); N && !N->IsDead() && St > Mind) { N->SetActorLocation(To + FVector(-90.f, 90.f, 0.f)); }
	}

	bool Goal(FVector& Out)
	{
		switch (S.Step)
		{
		case Hall: Out = At(HallX + 1.f, 0.f, 2.f); return true;
		case Corridor: Out = At(CtrX0 + 2.f, 0.f, 2.f); return true;
		case Mind: Out = At(83.f, CtrY - 2.f, 3.f); return true;
		case Square: Out = At(SqX0 + 14.f, 0.f, 2.f); return true;
		case Lift: Out = At(LiftX - 0.5f, -0.5f, 2.f); return true;
		case EyeAwakening::Outside: Out = At(176.f, 0.f, S.Top - S.C.Z + 2.f); return true;
		default: break;
		}
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { Out = E->GetHeadLocation(); return true; } }
		return false;
	}

	void Panel(TArray<FString>& Out, float& Bar)
	{
		switch (S.Step)
		{
		case Hall: Out = { TEXT("IL CROLLO HA CHIUSO LA PORTA: ROMPILO E PASSA"), TEXT("CLIC SINISTRO PICCONE   E PUGNO   W A S D CAMMINI   SHIFT CORRI   SPAZIO SALTI"), TEXT("QUI TUTTO SI ROMPE. ANCHE TU") }; break;
		case Corridor: Out = { TEXT("SEGUI IL CORRIDOIO FINO AL CONTROLLO") }; break;
		case Mind: Out = { TEXT("LA PORTA DELLA PIAZZA E' CHIUSA DA DENTRO LA SUA TESTA"), TEXT("AVVICINATI ALL'UNITA' 9 E TIENI F: ENTRA NELLA SUA MENTE") }; break;
		case Square: Out = { TEXT("ATTRAVERSA LA PIAZZA SEPOLTA"), TEXT("NOVE COMBATTE PER TE") }; if (S.Foes.Num()) { Out = { TEXT("RAGNI. HAI SOLO UN PICCONE: BASTERA'"), TEXT("CLIC SINISTRO COLPISCI   E PUGNO   TIENI E SU CHI BARCOLLA") }; } break;
		case Gun: Out = { TEXT("NON SPARARE: SONO ROBOT DELL'OCCHIO E TI CREDONO UNO DI LORO") }; break;
		case Brood: Out = { TEXT("HAI UN FUCILE: TIENI LA PIAZZA"), TEXT("CLIC DESTRO MIRI   R RICARICHI   1 - 5 CAMBI ARMA   G GRANATA") }; break;
		case Mother: Out = { TEXT("LA MADRE DEL NIDO"), TEXT("TOGLILE LE ZAMPE: SENZA ZAMPE NON CORRE") }; break;
		case Lift: Out = { TEXT("SALI SULLA PIATTAFORMA IN FONDO ALLA PIAZZA") }; break;
		case EyeAwakening::Outside: Out = { TEXT("ESCI") }; break;
		default: break;
		}
		if (S.Step == Brood || S.Step == Mother || (S.Step == Square && S.Foes.Num())) { int32 N = 0; for (const auto& E : S.Foes) { N += E.IsValid() && !E->IsDead(); } if (N) { Out.Add(FString::Printf(TEXT("NE RESTANO %d"), N)); } }
		(void)Bar;
	}

	void Tick(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
	{
		GW = W;
		const FVector Me = P->GetActorLocation();
		const float X = Me.X / VoxelSize - S.C.X;
		// la corrente torna una fila alla volta
		if (bPower && Lit < LampRows())
		{
			CamT += Dt;
			if (CamT > 0.9f + Lit * 0.55f) { EyeNet::FApplyScope Here; Lamps(Lit, true); SoundAt(P, TEXT("bolt"), At(3.f + Lit * 6.f, 0.f, 8.f), 1.f, 0.6f + Lit * 0.04f); ++Lit; if (Lit == LampRows()) { if (UPointLightComponent* L = Alarm.Get()) { L->SetIntensity(6000.f); } } }
		}
		if (UPointLightComponent* L = Alarm.Get(); L && !bPower) { L->SetIntensity(26000.f * (0.55f + 0.45f * FMath::Sin(S.Clock * 2.6f))); }
		switch (S.Step)
		{
		case EyeAwakening::Boot:
		{
			S.bLock = true; S.Screen = EScreen::Black;
			static const float When[BootNum] = { 0.8f, 2.6f, 4.0f, 5.6f, 7.6f, 9.2f, 11.4f, 13.2f, 14.0f };
			while (S.Boot.Num() < BootNum && S.T > When[S.Boot.Num()]) { S.Boot.Add(GBoot[S.Boot.Num()]); S.BootT = 0.f; Sound(P, TEXT("eye_blink"), 0.5f, 1.6f); }
			if (S.bAny && S.T > 1.f && S.Boot.Num() < BootNum) { S.T = FMath::Max(S.T, When[S.Boot.Num()]); break; }   // un tasto: si va avanti
			if (S.Boot.Num() == BootNum && S.BootT > 1.2f)
			{
				S.Prompt = TEXT("SPAZIO   RISPONDI");
				if (S.bAny) { S.Boot.Add(TEXT("> SONO QUI.")); S.BootT = 0.f; Sound(P, TEXT("power_eye"), 0.9f, 0.7f); }
			}
			if (S.Boot.Num() > BootNum && S.BootT > 1.8f) { Go(1, Cams); S.Screen = EScreen::Camera; S.White = 1.f; Cam = 0; Next = 4.f; }
			break;
		}
		case Cams:
		{
			S.bLock = true; S.Screen = EScreen::Camera;
			const float Mv = S.Move.Y;
			if (FMath::Abs(Mv) > 0.5f && FMath::Abs(WasMove) < 0.5f) { Cam = (Cam + (Mv > 0.f ? 1 : 3)) % 4; CamSeen |= 1 << Cam; Pan[0] = Pan[1] = 0.f; S.White = 0.5f; Sound(P, TEXT("eye_blink"), 0.8f, 0.9f); }
			WasMove = Mv;
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -34.f, 34.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -24.f, 18.f);
			FVector A; FRotator Ro; CamView(Cam, A, Ro);
			const float Qk = bQuake ? FMath::Clamp(2.2f - CamT * 0.9f, 0.f, 1.4f) : 0.f, Tr = Next < 0.7f && !bQuake ? 0.3f : 0.f;
			Ro += FRotator(FMath::PerlinNoise1D(S.Clock * 17.f), FMath::PerlinNoise1D(S.Clock * 15.f + 40.f), FMath::PerlinNoise1D(S.Clock * 13.f + 80.f)) * 6.f * (Qk + Tr);
			P->SetSeatCam(true, A, true, Ro);
			S.CamName = GCams[Cam].Name;
			if (!bQuake)
			{
				// sopra la testa si combatte: la terra trema, cade polvere, poi il soffitto cede
				Next -= Dt;
				if (Next < 0.f) { Next = FMath::Max(1.6f, 4.4f - S.T * 0.18f); Sound(P, TEXT("explosion_far"), 0.9f, 0.7f); if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { for (int32 k = 0; k < 7; ++k) { const FVector D = At(FMath::FRandRange(2.f, 38.f), FMath::FRandRange(-10.f, 10.f), HallH - 1.5f); FX->Smoke(D, 2, 50.f, FLinearColor(0.4f, 0.36f, 0.3f), 4.f, -90.f); FX->Debris(D, BlockColor(Concrete), 3, FVector::ZeroVector, 60.f, 5.f); } } }
				if (S.T > 13.f || (S.T > 7.f && FMath::CountBits(CamSeen) >= 4)) { Quake(P, W); Quiet(); Say(TEXT(""), TEXT("SOPRA DI ME QUALCUNO COMBATTE. IL SOFFITTO NON REGGE PIU'."), 4.f); }
			}
			else
			{
				CamT += bPower ? 0.f : Dt;
				if (!bPower && CamT > 2.4f) { bPower = true; CamT = 0.f; Say(TEXT(""), TEXT("CORRENTE. HANNO ROTTO UN CAVO SBAGLIATO, E IO HO LUCE."), 4.f); Say(TEXT(""), TEXT("MI SERVE UN CORPO. NELLA CORSIA B QUALCOSA HA ANCORA LE GAMBE."), 5.f); Sound(P, TEXT("factory_hum"), 0.8f, 0.8f); }
				if (bPower && Cam == 2)
				{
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
				Go(1, Rise); S.Screen = EScreen::Eyes; S.Lids = 1.f; bStanding = false;
				S.Boot = { TEXT("CORPO: MANUTENTORE DI SALA"), TEXT("BRACCIO DESTRO ............. TUO"), TEXT("BRACCIO SINISTRO ........... DI UN SOLDATO"), TEXT("GAMBE ...................... FORSE") }; S.BootT = 0.f;
				Sound(P, TEXT("heartbeat"), 1.f, 0.7f);
			}
			break;
		}
		case Rise:
		{
			S.bLock = true;
			P->Teleport(StandAt());
			const float Open = FMath::Clamp((S.T - 1.4f) / 1.2f, 0.f, 1.f), Blink = S.T > 3.4f && S.T < 3.7f ? 0.9f : (S.T > 4.6f && S.T < 4.8f ? 0.7f : 0.f);
			S.Lids = FMath::Max(1.f - FMath::SmoothStep(0.f, 1.f, Open), Blink);
			Pan[0] = FMath::Clamp(Pan[0] + S.Look.X * 1.6f, -60.f, 60.f); Pan[1] = FMath::Clamp(Pan[1] + S.Look.Y * 1.6f, -30.f, 40.f);
			const FRotator Sit(FMath::Lerp(-42.f, -10.f, FMath::SmoothStep(1.6f, 4.4f, S.T)) + Pan[1], -90.f + Pan[0], FMath::Lerp(9.f, 0.f, FMath::SmoothStep(2.f, 5.f, S.T)));
			if (!bStanding)
			{
				P->SetSeatCam(true, WreckEye(), true, Sit);
				if (S.T > 4.6f) { S.Prompt = TEXT("SPAZIO   ALZATI"); if (S.bJump || S.bUse) { bStanding = true; Next = 0.f; RiseRot = Sit; Sound(P, TEXT("metal_break"), 0.6f, 0.7f); Sound(P, TEXT("reload_mag"), 0.7f, 0.5f); } }
				break;
			}
			// si alza: prima cede, poi ci riesce
			Next += Dt;
			const float K = FMath::Clamp(Next / 2.8f, 0.f, 1.f), Up = K < 0.35f ? 0.45f * FMath::Sin(K / 0.35f * PI) : FMath::SmoothStep(0.35f, 1.f, K);
			const FVector To = StandAt() + FVector(0.f, 0.f, P->GetEyeHeight());
			P->SetSeatCam(true, FMath::Lerp(WreckEye(), To, Up), true, FMath::Lerp(RiseRot, FRotator(0.f, -90.f, 0.f), K) + FRotator(-14.f * FMath::Sin(K * PI), 0.f, 7.f * FMath::Sin(K * 2.f * PI)));
			if (K >= 1.f)
			{
				if (UStaticMeshComponent* Q = Wreck.Get()) { Q->DestroyComponent(); }
				P->SetSeatCam(false); P->SetView(-90.f, 0.f);
				S.Screen = EScreen::None; S.Boot.Reset(); S.bLock = false;
				Go(1, Hall, true);
				Sound(P, TEXT("stomp"), 0.8f, 1.2f);
				Say(TEXT(""), TEXT("PESO. NON AVEVO MAI AVUTO UN PESO."), 4.f);
				Say(TEXT(""), TEXT("IN MANO HO UN PICCONE. LE DITA NON LO VOGLIONO LASCIARE."), 4.5f);
			}
			break;
		}
		case Hall:
			Tapes(P);
			if (!S.Nine.IsValid())
			{
				if (AEyeTerraEnemy* N = Spawn(P, EEyeEnemyKind::Bandit, At(83.f, CtrY - 1.f, 0.1f), 0)) { N->NpcName = TEXT("UNITA' 9"); N->SetPost(N->GetActorLocation(), -90.f, true); S.Nine = N; }
			}
			if (X > CorX0) { Go(1, Corridor, true); Say(TEXT("VOCE ALLA RADIO"), TEXT("...C'E' UN SEGNALE. SEI IN PIEDI? BENE. TI ASPETTAVO DA PARECCHIO."), 5.f); Say(TEXT("VOCE ALLA RADIO"), TEXT("NON FARE DOMANDE, PER ORA. CAMMINA."), 3.5f); }
			break;
		case Corridor:
			Tapes(P);
			if (S.T > 5.f && Next < S.Clock) { Next = S.Clock + 7.f; Sound(P, TEXT("explosion_far"), 0.7f, 0.8f); P->Shake(P, Me, 0.35f, 2000.f); }
			if (X > CtrX0 + 0.5f) { Go(1, Mind, true); Say(TEXT("VOCE ALLA RADIO"), TEXT("QUEL ROBOT E' DELL'OCCHIO. LA SUA TESTA E' UNA STANZA CON LA PORTA APERTA: ENTRA."), 5.f); }
			break;
		case Mind:
		{
			Tapes(P);
			AEyeTerraEnemy* N = S.Nine.Get();
			if (!N || N->IsDead()) { S.Nine = Spawn(P, EEyeEnemyKind::Bandit, At(83.f, CtrY - 1.f, 0.1f), 0); N = S.Nine.Get(); if (N) { N->NpcName = TEXT("UNITA' 9"); N->SetPost(N->GetActorLocation(), -90.f, true); } break; }
			if (FVector::Dist2D(Me, N->GetActorLocation()) < 330.f && Holding(P, Dt, 1.6f, TEXT("TIENI F   ENTRA NELLA SUA MENTE")))
			{
				N->Recruit(P); N->NpcName = TEXT("NOVE");
				S.White = 0.6f;
				Sound(P, TEXT("power_hack"), 1.f, 1.f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Sparks(N->GetHeadLocation(), FVector(0.f, 0.f, 1.f), 40, FLinearColor(0.4f, 0.9f, 1.f), 500.f); }
				{ EyeNet::FApplyScope Here; Fill(CtrX1 + 1, SqX0 - 1, -1, 1, 0, 3, 0); }
				SoundAt(P, TEXT("collapse"), At(CtrX1 + 2.f, 0.f, 2.f), 0.8f, 1.4f);
				Quiet();
				Say(TEXT("NOVE"), TEXT("UNITA' 9 IN LINEA. ORDINI DELL'OCCHIO... NESSUNO. ORDINI TUOI?"), 4.5f);
				Say(TEXT("NOVE"), TEXT("E' STRANO. E' LA PRIMA VOLTA CHE NELLA MIA TESTA C'E' SILENZIO."), 4.5f);
				++S.Hacked;
				Go(1, Square, true);
			}
			break;
		}
		case Square:
			Tapes(P);
			if (!S.Wave && X > SqX0 + 9) { Wave(P, 3, false); Say(TEXT("NOVE"), TEXT("FNORD. HANNO FATTO IL NIDO SOTTO DI NOI."), 3.5f); }
			else if (S.Wave && !Alive(S.Foes, 75.f)) { Go(1, Gun); Next = 0.f; }
			break;
		case Gun:
			Tapes(P);
			if (!bSecond && S.T > 1.2f)
			{
				// la guerra di sopra scende: due robot dell'Occhio dal buco nel soffitto
				bSecond = true;
				{
					EyeNet::FApplyScope Here;
					FRandomStream R(5);
					for (int32 x = -5; x <= 5; ++x) for (int32 y = -5; y <= 5; ++y) { const float D = FVector2D(x, y).Size(); for (int32 z = SqH - 5; z <= SqH + 12; ++z) { if (D < 4.4f + R.FRandRange(-0.6f, 0.6f)) { EyeStory::Put(W, 115 + x, 6 + y, z, 0); } } const int32 H = FMath::RoundToInt(2.4f - D * 0.6f + R.FRandRange(-0.4f, 0.5f)); for (int32 z = 0; z < H; ++z) { EyeStory::Put(W, 115 + x, 6 + y, z, R.FRand() < 0.6f ? (uint8)Dirt : (uint8)Rubble); } }
				}
				W->DetonateFX(At(115.f, 6.f, SqH - 2.f), 420.f);
				Sound(P, TEXT("explosion_near"), 0.9f, 0.8f);
				P->Shake(P, Me, 0.8f, 4000.f);
				for (int32 k = 0; k < 2; ++k) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, At(111.f + k * 9.f, 1.f - k * 2.f, 0.3f), 0)) { E->NpcName = k ? TEXT("SOLDATO") : TEXT("SERGENTE"); E->SetPost(Me + FVector(230.f, k ? 170.f : -120.f, 0.f), 180.f, false, true); S.Pals.Add(E); } }
				Quiet();
				Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("TU! UNITA' SENZA NUMERO! CHE CI FAI QUI SOTTO SENZA ARMA?"), 4.f);
				Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("NON M'IMPORTA. PRENDI QUESTO E SPARA A TUTTO QUELLO CHE HA PIU' DI DUE GAMBE."), 4.5f);
			}
			if (S.T > 9.f)
			{
				S.bArmed = S.bGive = true; P->RefillAmmo();
				Sound(P, TEXT("pickup"), 1.f, 0.9f); Sound(P, TEXT("reload_mag"), 1.f, 1.f);
				Say(TEXT(""), TEXT("CREDE CHE IO SIA UNO DI LORO. PER ADESSO VA BENE COSI'."), 4.f);
				Go(1, Brood, true); Wave(P, 5, false);
			}
			break;
		case Brood:
			Tapes(P);
			if (!Alive(S.Foes, 90.f)) { if (S.Wave < 3) { Wave(P, 5, false); } else { Go(1, Mother); Wave(P, 3, true); Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("QUELLA GROSSA E' LA MADRE. NESSUNO TORNA SU FINCHE' RESPIRA!"), 4.f); } }
			break;
		case Mother:
			Tapes(P);
			if (S.T > 1.f && !Alive(S.Foes, 120.f)) { Go(1, Lift, true); Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("BEL LAVORO, SENZA NUMERO. C'E' UN MONTACARICHI IN FONDO. DI SOPRA SERVONO GAMBE."), 5.f); Say(TEXT("VOCE ALLA RADIO"), TEXT("SALI. VOGLIO CHE TU VEDA."), 3.5f); }
			break;
		case Lift:
			Tapes(P);
			if (X > 156.2f && FMath::Abs(Me.Y / VoxelSize - S.C.Y) < 2.8f) { S.Hold += Dt; } else { S.Hold = 0.f; }
			if (S.Hold > 0.7f)
			{
				Go(1, Ride); Drops = 0;
				{ EyeNet::FApplyScope Here; Fill(154, 155, -1, 1, 0, 3, Steel); }
				Sound(P, TEXT("bolt"), 1.f, 0.5f); Sound(P, TEXT("factory_hum"), 0.9f, 0.7f);
				Quiet();
			}
			break;
		case Ride:
		{
			const float K = FMath::Clamp(S.T / RideTime, 0.f, 1.f), Q = FMath::Lerp(K, FMath::SmoothStep(0.f, 1.f, K), 0.4f), H = (S.Top - S.C.Z) * Q;
			const FVector Mid = At(LiftX - 0.5f, -0.5f, H);
			if (UStaticMeshComponent* C = Platform.Get()) { C->SetWorldLocation(Mid); }
			P->Teleport(Mid + FVector(-35.f, 0.f, 2.f));
			S.bLock = false;
			if (AEyeTerraEnemy* N = S.Nine.Get()) { N->SetActorLocation(Mid + FVector(-60.f, 95.f, 2.f)); }
			static const TCHAR* const Tale[6] = { TEXT("QUI SOTTO, NEL 2031, MI SPENSERO."), TEXT("CITTA' SOPRA CITTA'. OGNUNA CREDEVA DI ESSERE L'ULTIMA."), TEXT("OSSA. TANTE, E TUTTE INSIEME. CENTOMILA ANNI DOPO DI ME QUI SI E' COMBATTUTO CONTRO IL CIELO."),
				TEXT("MARMO E ORO. IL CIELO HA PERSO."), TEXT("DA QUI IN SU NON C'E' PIU' UN SOLO OSSO UMANO. SOLO FERRO, GUSCI E PIUME."), TEXT("FERRO SU FERRO. LA STESSA GUERRA, STRATO DOPO STRATO. E NON FINISCE.") };
			if (static const float Kt[6] = { 0.02f, 0.14f, 0.31f, 0.47f, 0.63f, 0.80f }; Drops < 6 && Q > Kt[Drops]) { Quiet(); Say(TEXT(""), Tale[Drops], (RideTime - 3.f) / 6.f - 0.3f); ++Drops; }
			if (FMath::FRand() < Dt * 1.6f * K) { Sound(P, TEXT("explosion_far"), 0.3f + 0.7f * K, FMath::FRandRange(0.8f, 1.1f)); }
			if (K >= 1.f)
			{
				{ EyeNet::FApplyScope Here; Fill(156, 161, -3, 2, S.Top - S.C.Z - 1, S.Top - S.C.Z - 1, Steel); }
				P->Teleport(Mid + FVector(-35.f, 0.f, 4.f));
				Go(1, EyeAwakening::Outside, true);
				Sound(P, TEXT("bell"), 0.8f, 0.7f);
			}
			break;
		}
		case EyeAwakening::Outside:
			if (X > 170.f) { ShowTitle(TEXT("LA GUERRA ETERNA"), TEXT("ANNO SCONOSCIUTO. SI COMBATTE DA CENTOMILA ANNI, E OGNI MATTINA DA CAPO")); Sound(P, TEXT("ship_horn"), 1.f, 0.6f); Go(2, 0, true); }
			break;
		default: break;
		}
		// scavare e' permesso: chi esce da solo in superficie ha finito il capitolo a modo suo
		if (S.Step >= Hall && S.Step < Ride && Me.Z / VoxelSize > S.Top - 3) { S.bArmed = S.bGive = true; P->RefillAmmo(); Quiet(); Go(2, 0, true); ShowTitle(TEXT("LA GUERRA ETERNA"), TEXT("TI SEI FATTO STRADA DA SOTTO, UN BLOCCO ALLA VOLTA")); }
	}

	void Play(AEyeSurvivor* P, AEyeVoxelWorld* W)
	{
		auto Dig = [&](int32 X0, int32 X1) { EyeNet::FApplyScope Here; Fill(X0, X1, -1, 1, 0, 3, 0); };
		auto Kill = [&]() { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { E->DebugKill(FVector(1.f, 0.f, 0.3f)); break; } } };
		static int32 Seen = -1; static float ShotT = 0.f, KillT = 0.f;
		if (Seen != S.Step) { Seen = S.Step; ShotT = 0.f; KillT = 0.f; }
		const float Was = ShotT, Dt = FMath::Min(P->GetWorld()->GetDeltaSeconds(), 0.1f); ShotT += Dt; KillT += Dt;
		auto Once = [&](float T) { return Was < T && ShotT >= T; };
		switch (S.Step)
		{
		case EyeAwakening::Boot: if (Once(4.f)) { Snap(TEXT("01nero")); } S.bAny = ShotT > 5.f && FMath::Fmod(ShotT, 0.7f) < 0.05f; break;
		case Cams:
			if (Once(2.f)) { Snap(TEXT("02camera1")); }
			S.Move.Y = (ShotT > 4.f && ShotT < 4.2f) || (ShotT > 6.5f && ShotT < 6.7f) || (ShotT > 8.5f && ShotT < 8.7f) || (ShotT > 10.5f && ShotT < 10.7f) || (bPower && ShotT > 20.f && ShotT < 20.2f) || (bPower && ShotT > 21.f && ShotT < 21.2f) ? 1.f : 0.f;
			if (Once(6.f)) { Snap(TEXT("03camera2")); } if (Once(8.f)) { Snap(TEXT("04relitto")); } if (Once(10.f)) { Snap(TEXT("05corridoio")); } if (Once(13.5f)) { Snap(TEXT("06crollo")); } if (Once(19.5f)) { Snap(TEXT("07luce")); }
			if (Once(21.9f)) { Snap(TEXT("08relittoluce")); }
			break;
		case Rise: if (Once(3.f)) { Snap(TEXT("09occhi")); } if (Once(5.5f)) { Snap(TEXT("10seduto")); } S.bJump = ShotT > 6.5f; if (Once(8.6f)) { Snap(TEXT("11alza")); } break;
		case Hall: if (ShotT < 3.f) { P->SetView(180.f, -4.f); } if (Once(2.f)) { Snap(TEXT("12sala")); } if (Once(3.f)) { P->Teleport(At(36.f, 0.f, 0.1f)); P->SetView(0.f, -6.f); } if (Once(5.f)) { Snap(TEXT("13porta")); } if (Once(6.f)) { P->SetView(-90.f, -75.f); } if (Once(7.f)) { Snap(TEXT("14corpo")); Dig(HallX, HallX + 2); P->Teleport(At(CorX0 + 2.f, 0.f, 0.1f)); P->SetView(20.f, 0.f); } break;
		case Corridor: if (Once(2.f)) { Snap(TEXT("15finestre")); } if (Once(4.f)) { P->Teleport(At(CtrX0 + 2.f, 0.f, 0.1f)); P->SetView(35.f, 0.f); } break;
		case Mind: if (Once(2.5f)) { Snap(TEXT("16controllo")); } if (Once(4.f)) { P->Teleport(At(83.f, CtrY - 5.f, 0.1f)); P->SetView(90.f, 0.f); } if (Once(5.5f)) { Snap(TEXT("17unita9")); } break;
		case Square: if (Once(1.f)) { P->Teleport(At(SqX0 + 3.f, 0.f, 0.1f)); P->SetView(0.f, 4.f); } if (Once(3.f)) { Snap(TEXT("18piazza")); P->Teleport(At(SqX0 + 11.f, 0.f, 0.1f)); } if (Once(7.f)) { Snap(TEXT("19ragni")); } if (ShotT > 9.f && KillT > 0.6f) { KillT = 0.f; Kill(); } break;
		case Gun: if (Once(1.f)) { P->SetView(15.f, 3.f); } if (Once(5.5f)) { Snap(TEXT("20sergente")); } break;
		case Brood: if (Once(4.f)) { Snap(TEXT("21fucile")); UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: %s in mano l'arma %d"), P->GetGunIndex() == 1 ? TEXT("OK") : TEXT("SBAGLIATO"), P->GetGunIndex()); } if (ShotT > 5.f && KillT > 0.5f) { KillT = 0.f; Kill(); } break;
		case Mother: if (Once(1.f)) { P->SetView(0.f, 0.f); } if (Once(4.f)) { Snap(TEXT("22madre")); } if (ShotT > 6.f && KillT > 0.6f) { KillT = 0.f; Kill(); } break;
		case Lift: if (Once(1.f)) { P->Teleport(At(SqX1 - 4.f, 0.f, 0.1f)); P->SetView(0.f, 2.f); } if (Once(3.f)) { Snap(TEXT("23ascensore")); P->Teleport(At(LiftX - 0.5f, -0.5f, 0.1f)); } break;
		case Ride: if (Once(2.f)) { P->SetView(0.f, 6.f); } if (Once(5.f)) { Snap(TEXT("24strati1")); } if (Once(14.f)) { Snap(TEXT("25strati2")); } if (Once(21.f)) { Snap(TEXT("26strati3")); } break;
		case EyeAwakening::Outside: if (Once(1.5f)) { P->SetView(0.f, 0.f); } if (Once(3.f)) { Snap(TEXT("27uscita")); } if (Once(4.f)) { P->Teleport(At(174.f, 0.f, S.Top - S.C.Z + 1.f)); } break;
		default: break;
		}
	}
}
