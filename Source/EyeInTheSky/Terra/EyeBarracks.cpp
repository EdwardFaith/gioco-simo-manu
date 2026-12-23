// EYE IN THE SKY - (Manu) LE CASERME DELLA GUERRA GALATTICA.
//
// Al posto delle bandiere, ogni punto di una citta' (il governo, i quartieri, i forti) e' una CASERMA:
//  - genera le truppe di chi la tiene (AEyeHorde::Commander: la guarnigione esce dalla sua porta);
//  - si DISTRUGGE: colpi dei giocatori, esplosioni (razzi, granate, bombardamenti) e le truppe nemiche attorno;
//  - distrutta resta in ROVINE: gli OPERAI (AEyeHorde, EyeHordeKind::Worker; l'ordine F11 del generale) la RICOSTRUISCONO
//    coi colori della loro fazione, e allora e' loro; mentre lavorano bisogna difenderli (se ci sono nemici attorno
//    il cantiere si ferma);
//  - nella battaglia a tempo di una citta' (quella di Simo, 10 minuti) le caserme in piedi danno punti a chi le tiene,
//    distruggerne una ne da' 200, ricostruirla 300.
// Ogni fazione ha la sua caserma: Seguaci = fortezza di ferro nero e rosso con l'OCCHIO sopra la porta; Fedeli = tempio
// bianco e oro con colonne e cupola; Fnord = alveare vivo verde che pulsa; predoni = baracca di lamiera e rottami.
// E' una mesh di cubetti (EyeBlocks), solo vicino al giocatore di questo computer; si sbriciola davvero coi danni.
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeVehicle.h"
#include "Engine/DamageEvents.h"
#include "Terra/EyeSkyWar.h"
#include "Space/EyeSpacePirates.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "Terra/EyeTerraBase.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "UnrealClient.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float BarrRes = 50.f;          // i cubetti della caserma (cm)
	constexpr float ShowDist = 32000.f;      // si disegna entro questo dal giocatore
	constexpr float HideDist = 38000.f;
	int32 GStyleTest = -1;   // le prove: disegna la caserma della prova con lo stile di un'altra fazione

	FEyeNetConquest* BarrState(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}

	float Rnd01(int32 X, int32 Y, int32 Z, uint32 Seed) { return Hash01(Hash3(X, Y, Z, Seed)); }

	/** Chi disegna la caserma: scatole (cm, spazio della caserma: la porta guarda +X, il suolo a Z = 0) in scala. */
	struct FPainter
	{
		UEyeBlockMesh* M = nullptr;
		float S = 1.f;
		void Box(float X, float Y, float Z, float SX, float SY, float SZ, const FLinearColor& C, float Em = 0.f, uint8 Pat = 0) const
		{
			EyeBlocks::FillBox(M, FVector(X, Y, Z) * S, FVector(SX, SY, SZ) * S, C, Em, Pat);
		}
		/** Una sfera schiacciata (ellissoide) piena; bShell: solo la buccia spessa Th. */
		void Blob(float X, float Y, float Z, float RX, float RY, float RZ, const FLinearColor& C, float Em, uint8 Pat, bool bShell = false, float Th = 100.f, bool bUpperOnly = true) const
		{
			const float R = M->Res;
			const int32 X0 = FMath::FloorToInt((X - RX) * S / R), X1 = FMath::CeilToInt((X + RX) * S / R);
			const int32 Y0 = FMath::FloorToInt((Y - RY) * S / R), Y1 = FMath::CeilToInt((Y + RY) * S / R);
			const int32 Z0 = FMath::FloorToInt((bUpperOnly ? FMath::Max(0.f, Z - RZ) : Z - RZ) * S / R), Z1 = FMath::CeilToInt((Z + RZ) * S / R);
			UEyeBlockMesh::FCell Cell;
			Cell.Color = C; Cell.Emissive = Em; Cell.Pattern = Pat;
			for (int32 z = Z0; z < Z1; ++z) for (int32 y = Y0; y < Y1; ++y) for (int32 x = X0; x < X1; ++x)
			{
				const FVector P = (FVector(x, y, z) + 0.5f) * R / S;
				const float D = FMath::Sqrt(FMath::Square((P.X - X) / RX) + FMath::Square((P.Y - Y) / RY) + FMath::Square((P.Z - Z) / RZ));
				if (D > 1.f) { continue; }
				if (bShell && D < 1.f - Th / FMath::Min3(RX, RY, RZ)) { continue; }
				M->Cells.Add(FIntVector(x, y, z), Cell);
			}
		}
		/** Toglie i cubetti nella scatola (le porte). */
		void Cut(float X, float Y, float Z, float SX, float SY, float SZ) const
		{
			const float R = M->Res;
			for (int32 z = FMath::FloorToInt((Z - SZ * 0.5f) * S / R); z < FMath::CeilToInt((Z + SZ * 0.5f) * S / R); ++z)
			for (int32 y = FMath::FloorToInt((Y - SY * 0.5f) * S / R); y < FMath::CeilToInt((Y + SY * 0.5f) * S / R); ++y)
			for (int32 x = FMath::FloorToInt((X - SX * 0.5f) * S / R); x < FMath::CeilToInt((X + SX * 0.5f) * S / R); ++x)
			{
				M->Cells.Remove(FIntVector(x, y, z));
			}
		}
	};

	// --- I SEGUACI DELL'OCCHIO: fortezza di ferro nero, le fasce rosse, le torri d'angolo, l'OCCHIO sopra la porta ---
	void PaintSeguaci(const FPainter& P)
	{
		const FLinearColor Iron(0.05f, 0.045f, 0.05f), Iron2(0.1f, 0.08f, 0.08f), Blood(0.38f, 0.03f, 0.03f), Red(1.f, 0.08f, 0.04f), Bone(0.9f, 0.86f, 0.8f);
		P.Box(0, 0, 30, 1350, 1350, 60, FLinearColor(0.12f, 0.12f, 0.13f), 0.f, 8);
		// le mura (cave) e la porta
		P.Box(-550, 0, 360, 100, 1200, 600, Iron, 0.f, 3);
		P.Box(0, -550, 360, 1200, 100, 600, Iron, 0.f, 3);
		P.Box(0, 550, 360, 1200, 100, 600, Iron, 0.f, 3);
		P.Box(550, 0, 360, 100, 1200, 600, Iron, 0.f, 3);
		P.Cut(550, 0, 260, 140, 340, 400);
		// la fascia rossa in alto e lo zoccolo rosso scuro
		for (const float Sx : { -1.f, 1.f })
		{
			P.Box(Sx * 610, 0, 560, 25, 1250, 50, Red, 2.5f, 3);
			P.Box(0, Sx * 610, 560, 1250, 25, 50, Red, 2.5f, 3);
			P.Box(Sx * 600, 0, 110, 25, 1220, 100, Blood, 0.f, 3);
			P.Box(0, Sx * 600, 110, 1220, 25, 100, Blood, 0.f, 3);
		}
		P.Cut(610, 0, 110, 60, 340, 120);
		// il tetto e la piramide nera a gradoni
		P.Box(0, 0, 700, 1250, 1250, 100, Iron2, 0.f, 3);
		P.Box(-60, 0, 800, 760, 760, 100, Iron, 0.f, 3);
		P.Box(-60, 0, 900, 500, 500, 100, Iron, 0.f, 3);
		P.Box(-60, 0, 1000, 260, 260, 100, Iron2, 0.f, 3);
		P.Box(-60, 0, 1200, 100, 100, 300, Iron, 0.f, 3);
		P.Blob(-60, 0, 1420, 90, 90, 90, Red, 5.f, 3, false, 0.f, false);
		// le torri d'angolo, a punta, con la luce rossa
		for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f })
		{
			P.Box(Sx * 560, Sy * 560, 500, 220, 220, 1000, Iron, 0.f, 3);
			P.Box(Sx * 560, Sy * 560, 1030, 160, 160, 60, Red, 3.f, 3);
			P.Box(Sx * 560, Sy * 560, 1110, 100, 100, 100, Iron2, 0.f, 3);
			P.Box(Sx * 560, Sy * 560, 1210, 50, 50, 100, Iron, 0.f, 3);
		}
		// gli stendardi rosso sangue ai lati della porta
		for (const float Sy : { -1.f, 1.f }) { P.Box(615, Sy * 380, 380, 30, 160, 420, Blood, 0.15f, 18); P.Box(620, Sy * 380, 170, 30, 160, 30, Red, 2.f, 3); }
		// la porta: gli stipiti che brillano
		for (const float Sy : { -1.f, 1.f }) { P.Box(605, Sy * 195, 260, 40, 40, 420, Red, 3.f, 3); }
		P.Box(605, 0, 480, 40, 430, 40, Red, 3.f, 3);
		// L'OCCHIO: il bianco, l'iride rossa che brilla, la pupilla
		P.Box(620, 0, 590, 40, 380, 170, Bone, 0.3f, 0);
		P.Box(640, 0, 590, 40, 190, 150, Red, 5.f, 0);
		P.Box(655, 0, 590, 40, 60, 110, FLinearColor(0.01f, 0.01f, 0.01f), 0.f, 0);
	}

	// --- I FEDELI: tempio di marmo bianco, il portico di colonne, il frontone, la cupola d'oro con l'aureola ---
	void PaintFedeli(const FPainter& P)
	{
		const FLinearColor Marble(0.88f, 0.85f, 0.78f), Marble2(0.75f, 0.72f, 0.66f), Gold(1.f, 0.76f, 0.28f), Halo(1.f, 0.9f, 0.55f);
		// gradini
		P.Box(0, 0, 25, 1400, 1300, 50, Marble2, 0.f, 4);
		P.Box(30, 0, 75, 1300, 1200, 50, Marble2, 0.f, 4);
		// la cella (cava) con la porta
		P.Box(-560, 0, 400, 100, 1000, 600, Marble, 0.f, 4);
		P.Box(-130, -450, 400, 960, 100, 600, Marble, 0.f, 4);
		P.Box(-130, 450, 400, 960, 100, 600, Marble, 0.f, 4);
		P.Box(300, 0, 400, 100, 1000, 600, Marble, 0.f, 4);
		P.Cut(300, 0, 300, 140, 300, 420);
		P.Box(330, 0, 520, 30, 340, 40, Gold, 1.f, 3);
		// il portico: quattro colonne con base e capitello d'oro
		for (const float Y : { -480.f, -160.f, 160.f, 480.f })
		{
			P.Box(560, Y, 400, 110, 110, 600, Marble, 0.f, 4);
			P.Box(560, Y, 125, 160, 160, 50, Gold, 0.3f, 3);
			P.Box(560, Y, 690, 160, 160, 50, Gold, 0.3f, 3);
		}
		// la trabeazione e il frontone a gradini
		P.Box(0, 0, 760, 1300, 1150, 80, Marble, 0.f, 4);
		P.Box(0, 0, 815, 1310, 1160, 30, Gold, 0.8f, 3);
		for (int32 k = 0; k < 5; ++k) { P.Box(610, 0, 860 + k * 50, 60, 1100 - k * 240, 50, Marble, 0.f, 4); }
		P.Box(630, 0, 900, 30, 120, 120, Gold, 2.f, 3);
		// la cupola d'oro con il lanternino e l'aureola che brilla
		P.Blob(-150, 0, 830, 470, 470, 470, Marble, 0.f, 4);
		P.Box(-150, 0, 860, 980, 980, 50, Gold, 0.6f, 3);
		P.Blob(-150, 0, 1250, 230, 230, 200, Gold, 0.5f, 3);
		P.Box(-150, 0, 1460, 70, 70, 200, Gold, 1.f, 3);
		const float R = 210.f;
		for (int32 a = 0; a < 24; ++a)
		{
			const float A = a * 2.f * PI / 24.f;
			P.Box(-150, FMath::Cos(A) * R, 1700 + FMath::Sin(A) * R, 50, 50, 50, Halo, 6.f, 0);
		}
		// le statue dorate sulle torri del portico (due ali)
		for (const float Sy : { -1.f, 1.f })
		{
			P.Box(560, Sy * 480, 860, 70, 70, 120, Gold, 0.5f, 3);
			P.Box(560, Sy * 510, 960, 40, 140, 120, Halo, 2.f, 3);
		}
	}

	// --- GLI FNORD: un alveare vivo, buccia di chitina, costole di carne, vene verdi che brillano, guglie e uova ---
	void PaintFnord(const FPainter& P)
	{
		const FLinearColor Chitin(0.05f, 0.11f, 0.04f), Flesh(0.26f, 0.36f, 0.08f), Glow(0.35f, 1.f, 0.15f), Sick(0.6f, 0.75f, 0.2f);
		P.Blob(0, 0, 0, 560, 560, 900, Chitin, 0.f, 12, true, 110.f);
		// la bocca (la porta): un tunnel verso +X con le labbra di carne
		P.Cut(480, 0, 190, 300, 320, 380);
		for (const float Sy : { -1.f, 1.f }) { P.Box(560, Sy * 190, 200, 80, 60, 400, Flesh, 0.f, 12); }
		P.Box(560, 0, 420, 80, 440, 60, Flesh, 0.f, 12);
		// le costole: anelli di carne attorno alla buccia
		for (int32 k = 0; k < 3; ++k)
		{
			const float Z = 180.f + k * 260.f;
			const float Rz = 560.f * FMath::Sqrt(FMath::Max(0.f, 1.f - FMath::Square(Z / 900.f))) + 30.f;
			for (int32 a = 0; a < 28; ++a)
			{
				const float A = a * 2.f * PI / 28.f;
				if (FMath::Abs(FMath::Sin(A)) < 0.35f && FMath::Cos(A) > 0.f && Z < 450.f) { continue; }   // la bocca
				P.Box(FMath::Cos(A) * Rz, FMath::Sin(A) * Rz, Z, 70, 70, 70, Flesh, 0.f, 12);
			}
		}
		// le vene che brillano: cubetti della buccia accesi
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : P.M->Cells)
		{
			const FIntVector K = It.Key;
			const float H = Rnd01(K.X, K.Y, K.Z, 0xF0D);
			if (It.Value.Color == Chitin && (H < 0.05f || ((K.X * 3 + K.Z) % 11 == 0 && H < 0.35f))) { It.Value.Color = Glow; It.Value.Emissive = 3.f; }
		}
		// le guglie storte con la punta accesa
		const FVector Spires[3] = { FVector(-300, -300, 1200), FVector(-260, 330, 1450), FVector(150, -360, 1050) };
		for (const FVector& Sp : Spires)
		{
			const int32 N = FMath::RoundToInt(Sp.Z / 100.f);
			for (int32 k = 0; k < N; ++k)
			{
				const float T = (float)k / N;
				const float W = FMath::Lerp(220.f, 50.f, T);
				P.Box(Sp.X * (1.f - T * 0.3f), Sp.Y * (1.f - T * 0.3f), k * 100.f + 50.f, W, W, 100, k % 3 == 2 ? Flesh : Chitin, 0.f, 12);
			}
			P.Blob(Sp.X * 0.7f, Sp.Y * 0.7f, Sp.Z + 40.f, 70, 70, 90, Glow, 5.f, 12, false, 0.f, false);
		}
		// le uova ai lati della bocca
		for (const float Sy : { -1.f, 1.f })
		{
			P.Blob(650, Sy * 420, 110, 110, 110, 150, Sick, 1.2f, 12, false, 0.f, false);
			P.Blob(560, Sy * 600, 90, 90, 90, 120, Sick, 1.2f, 12, false, 0.f, false);
		}
	}

	// --- I PREDONI: una baracca di lamiera e rottami, la torretta di legno col bidone che brucia ---
	void PaintPredoni(const FPainter& P)
	{
		const FLinearColor Rust(0.36f, 0.17f, 0.07f), Scrap(0.3f, 0.3f, 0.28f), Wood(0.33f, 0.22f, 0.12f), Haz(0.95f, 0.72f, 0.08f), Fire(1.f, 0.45f, 0.08f);
		P.Box(0, 0, 25, 1300, 1300, 50, FLinearColor(0.2f, 0.18f, 0.15f), 0.f, 5);
		// le mura a pezzi di altezze diverse
		for (int32 i = 0; i < 6; ++i)
		{
			const float T = -500.f + i * 200.f;
			const float H1 = 380.f + Rnd01(i, 1, 0, 0xBAD) * 220.f, H2 = 380.f + Rnd01(i, 2, 0, 0xBAD) * 220.f;
			const float H3 = 380.f + Rnd01(i, 3, 0, 0xBAD) * 220.f, H4 = 380.f + Rnd01(i, 4, 0, 0xBAD) * 220.f;
			P.Box(-550, T, 50 + H1 * 0.5f, 100, 200, H1, i % 2 ? Rust : Scrap, 0.f, i % 2 ? 13 : 3);
			P.Box(T, -550, 50 + H2 * 0.5f, 200, 100, H2, i % 2 ? Scrap : Rust, 0.f, i % 2 ? 3 : 13);
			P.Box(T, 550, 50 + H3 * 0.5f, 200, 100, H3, i % 2 ? Rust : Scrap, 0.f, i % 2 ? 13 : 3);
			P.Box(550, T, 50 + H4 * 0.5f, 100, 200, H4, i % 2 ? Scrap : Rust, 0.f, i % 2 ? 3 : 13);
		}
		P.Cut(550, 0, 250, 140, 320, 400);
		// il tetto di lamiera storto
		for (int32 k = 0; k < 6; ++k) { P.Box(-500 + k * 200, 0, 600 - k * 30, 200, 1180, 50, k % 2 ? Rust : Scrap, 0.f, 3); }
		// la porta a strisce di pericolo
		for (const float Sy : { -1.f, 1.f }) { P.Box(610, Sy * 190, 230, 40, 50, 360, Haz, 0.2f, 11); }
		// la torretta di legno con il bidone che brucia
		for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f }) { P.Box(-450 + Sx * 120, 450 + Sy * 120, 500, 50, 50, 1000, Wood, 0.f, 2); }
		P.Box(-450, 450, 1000, 360, 360, 50, Wood, 0.f, 2);
		P.Box(-450, 450, 1080, 100, 100, 110, Scrap, 0.f, 13);
		P.Box(-450, 450, 1160, 80, 80, 50, Fire, 5.f, 0);
		// le barricate a punte davanti
		for (const float Sy : { -1.f, 1.f }) for (int32 k = 0; k < 3; ++k) { P.Box(800, Sy * (330 + k * 150), 100, 50, 50, 200, Scrap, 0.f, 13); P.Box(800, Sy * (330 + k * 150), 100, 300, 40, 40, Rust, 0.f, 13); }
		// le casse
		P.Box(-150, -700, 75, 150, 150, 150, FLinearColor(0.4f, 0.3f, 0.16f), 0.f, 10);
		P.Box(-150, -700, 200, 100, 100, 100, FLinearColor(0.4f, 0.3f, 0.16f), 0.f, 10);
	}

	/** La caserma di una parte (cubetti nella mesh vuota). */
	void PaintBarracks(UEyeBlockMesh* M, int32 Style, float Scale)
	{
		FPainter P;
		P.M = M;
		P.S = Scale;
		switch (Style)
		{
		case 0: PaintSeguaci(P); break;
		case 1: PaintFedeli(P); break;
		case 2: PaintFnord(P); break;
		default: PaintPredoni(P); break;
		}
	}

	int32 TopZ(const UEyeBlockMesh* M)
	{
		int32 Z = 1;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { Z = FMath::Max(Z, It.Key.Z); }
		return Z;
	}

	/** Le rovine: resta il pezzo in basso, bruciato, e i calcinacci attorno. */
	void MakeRuin(UEyeBlockMesh* M, int32 Seed)
	{
		const int32 Top = TopZ(M);
		TArray<FIntVector> Gone;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
		{
			const FIntVector K = It.Key;
			const float H = Rnd01(K.X, K.Y, K.Z, (uint32)Seed);
			const float T = (float)K.Z / Top;
			const bool bKeep = T < 0.18f ? H > 0.08f : (T < 0.32f ? H > 0.45f : (T < 0.5f ? H > 0.88f : false));
			if (!bKeep) { Gone.Add(K); }
		}
		for (const FIntVector& K : Gone) { M->Cells.Remove(K); }
		M->Scorch(0.55f);
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { It.Value.Emissive = 0.f; }
		// i calcinacci
		UEyeBlockMesh::FCell Rub;
		Rub.Color = FLinearColor(0.12f, 0.11f, 0.1f);
		Rub.Pattern = 5;
		for (int32 i = 0; i < 160; ++i)
		{
			const int32 X = FMath::RoundToInt((Rnd01(i, 0, 1, Seed) - 0.5f) * 34.f), Y = FMath::RoundToInt((Rnd01(i, 0, 2, Seed) - 0.5f) * 34.f);
			const int32 Z = Rnd01(i, 0, 3, Seed) < 0.3f ? 1 : 0;
			if (!M->Cells.Contains(FIntVector(X, Y, Z))) { M->Cells.Add(FIntVector(X, Y, Z), Rub); }
		}
	}

	/** Il cantiere: la caserma nuova sale strato per strato (fino a K), attorno le impalcature. */
	void MakeSite(UEyeBlockMesh* M, float K, float Scale)
	{
		const int32 Top = TopZ(M);
		const int32 Upto = FMath::Max(1, FMath::RoundToInt(K * Top));
		TArray<FIntVector> Gone;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z > Upto) { Gone.Add(It.Key); } }
		for (const FIntVector& Kc : Gone) { M->Cells.Remove(Kc); }
		// lo strato appena posato: piu' chiaro
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z >= Upto - 1) { It.Value.Color = It.Value.Color * 1.3f + FLinearColor(0.05f, 0.05f, 0.05f, 0.f); } }
		// le impalcature: pali grigi tutt'attorno e le assi gialle ogni due metri
		const float Edge = 760.f * Scale;
		const float H = (Upto + 4) * BarrRes;
		const FLinearColor Pole(0.45f, 0.46f, 0.48f), Plank(0.95f, 0.7f, 0.1f);
		for (int32 i = -2; i <= 2; ++i)
		{
			const float T = i * Edge * 0.5f;
			for (const FVector2D& At : { FVector2D(T, -Edge), FVector2D(T, Edge), FVector2D(-Edge, T), FVector2D(Edge, T) })
			{
				if (At.X > Edge * 0.9f && FMath::Abs(At.Y) < 300.f) { continue; }   // davanti alla porta: libero
				EyeBlocks::FillBox(M, FVector(At.X, At.Y, H * 0.5f), FVector(40.f, 40.f, H), Pole, 0.f, 3);
			}
		}
		for (float Z = 200.f; Z < H; Z += 200.f)
		{
			EyeBlocks::FillBox(M, FVector(0.f, -Edge, Z), FVector(Edge * 2.f, 50.f, 25.f), Plank, 0.2f, 2);
			EyeBlocks::FillBox(M, FVector(0.f, Edge, Z), FVector(Edge * 2.f, 50.f, 25.f), Plank, 0.2f, 2);
			EyeBlocks::FillBox(M, FVector(-Edge, 0.f, Z), FVector(50.f, Edge * 2.f, 25.f), Plank, 0.2f, 2);
		}
		// le lampade da cantiere
		for (const float Sy : { -1.f, 1.f }) { EyeBlocks::FillBox(M, FVector(Edge, Sy * Edge, H + 50.f), FVector(60.f, 60.f, 60.f), FLinearColor(1.f, 0.65f, 0.1f), 6.f, 0); }
	}

	float ScaleOf(const FLayout& L, const FPoint& Pt)
	{
		return (Pt.Kind == EPointKind::Government && L.Cities[Pt.City].City.Radius > 380.f) ? 1.4f : 1.f;
	}

	// ------------------------------------------------------------------
	// (Claude di Manu) LE DIFESE DELLA CASERMA. Spunto (solo l'idea) dalle basi di PlanetSide 2: lo SCUDO protegge l'edificio,
	// lo alimenta un GENERATORE fuori dallo scudo; finche' il generatore e' acceso la caserma non si rompe. I RIPARATORI
	// (gli operai di chi la tiene) riaccendono il generatore se nessuno li ferma. Accanto, la CONTRAEREA spara alle navi.
	// Cosi' una citta' non si spiana in un minuto: prima i generatori (a terra), poi le caserme, e intanto tenere lontani
	// gli operai nemici.
	// ------------------------------------------------------------------
	constexpr float GenSide = 1350.f;       // il generatore e la contraerea: ai due fianchi della caserma (cm, per la scala)
	constexpr float FlakRange = 45000.f;    // la contraerea spara alle navi entro 450 m (Claude di Manu: prima 320)
	constexpr float FlakCapRange = 150000.f;   // e agli incrociatori (grandi, alti 400 m) entro 1,5 km dallo scafo
	float FlakMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.25f; }
	constexpr float ShieldRX = 1150.f, ShieldRZ = 1950.f;

	float GenMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.35f; }

	FLinearColor FactionMetal(int32 Style)
	{
		return Style == 1 ? FLinearColor(0.82f, 0.78f, 0.7f) : (Style == 2 ? FLinearColor(0.07f, 0.14f, 0.05f) : (Style == 0 ? FLinearColor(0.07f, 0.065f, 0.07f) : FLinearColor(0.3f, 0.2f, 0.12f)));
	}

	/** Il generatore: base, quattro colonne con le bobine, il nucleo che brilla del colore della fazione. Rotto: nero, a pezzi. */
	void PaintGenerator(UEyeBlockMesh* M, int32 Style, bool bBroken)
	{
		FPainter P;
		P.M = M;
		// (Claude di Manu) quello dei predoni e' solo a cubetti: la luce azzurra come gli altri sotto assedio (Terra/EyeSiegeGuide.cpp)
		const FLinearColor Glow = Style == 3 ? FLinearColor(0.12f, 0.6f, 1.f) : SideColor(Style), Metal = FactionMetal(Style), Dark(0.03f, 0.03f, 0.035f);
		const float GE = bBroken ? 0.f : 2.5f;
		P.Box(0, 0, 40, 320, 320, 80, Dark, 0.f, 3);
		P.Box(0, 0, 110, 230, 230, 60, Metal, 0.f, 3);
		for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f })
		{
			P.Box(Sx * 85, Sy * 85, 270, 50, 50, 260, Metal, 0.f, 3);
			P.Box(Sx * 85, Sy * 85, 200, 75, 75, 30, Glow, GE, 0);
			P.Box(Sx * 85, Sy * 85, 340, 75, 75, 30, Glow, GE, 0);
		}
		if (!bBroken) { P.Blob(0, 0, 290, 70, 70, 95, Glow, 7.f, 0, false, 0.f, false); }
		P.Box(0, 0, 425, 250, 250, 40, Metal, 0.f, 3);
		P.Box(0, 0, 475, 70, 70, 60, Glow, bBroken ? 0.f : 5.f, 0);
		// le strisce di pericolo alla base (si vede da lontano che e' un bersaglio)
		for (int32 k = -2; k <= 2; ++k) { P.Box(k * 60, -165, 40, 30, 12, 70, FLinearColor(1.f, 0.7f, 0.05f), 0.6f, 0); P.Box(k * 60, 165, 40, 30, 12, 70, FLinearColor(1.f, 0.7f, 0.05f), 0.6f, 0); }
		if (bBroken)
		{
			TArray<FIntVector> Gone;
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z > 6 && Rnd01(It.Key.X, It.Key.Y, It.Key.Z, 77u) > 0.25f) { Gone.Add(It.Key); } }
			for (const FIntVector& K : Gone) { M->Cells.Remove(K); }
			M->Scorch(0.6f);
		}
	}

	/** La contraerea: la base fissa, la torretta coi due cannoni lunghi verso +X (la mesh intera gira verso il bersaglio). */
	void PaintFlak(UEyeBlockMesh* M, int32 Style)
	{
		FPainter P;
		P.M = M;
		const FLinearColor Glow = SideColor(Style), Metal = FactionMetal(Style), Dark(0.035f, 0.035f, 0.04f);
		P.Box(0, 0, 40, 380, 380, 80, Dark, 0.f, 3);
		P.Box(0, 0, 150, 170, 170, 140, Metal, 0.f, 3);
		P.Box(0, 0, 290, 280, 240, 150, Metal, 0.f, 3);
		P.Box(0, 0, 370, 290, 250, 20, Glow, 1.5f, 0);
		for (const float Sy : { -1.f, 1.f })
		{
			P.Box(260, Sy * 65, 300, 380, 45, 45, Dark, 0.f, 3);
			P.Box(460, Sy * 65, 300, 40, 55, 55, Glow, 3.f, 0);
		}
		P.Box(-120, 0, 330, 60, 160, 90, Dark, 0.f, 3);   // il radar dietro
	}

	/** (Claude di Manu) La contraerea distrutta: la torretta sventrata, i cannoni spezzati, nera di fumo. */
	void BreakFlak(UEyeBlockMesh* M)
	{
		TArray<FIntVector> Gone;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z > 4 && Rnd01(It.Key.X, It.Key.Y, It.Key.Z, 91u) > (It.Key.X > 8 ? 0.1f : 0.35f)) { Gone.Add(It.Key); } }
		for (const FIntVector& K : Gone) { M->Cells.Remove(K); }
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { It.Value.Emissive = 0.f; }
		M->Scorch(0.7f);
	}

	/** Lo scudo: una cupola di linee d'energia attorno alla caserma (cubetti da 1 m accesi, un reticolo). */
	void PaintShield(UEyeBlockMesh* M, int32 Style, float Scale)
	{
		const float R = M->Res;
		const float RX = ShieldRX * Scale, RZ = ShieldRZ * Scale;
		const FLinearColor C = SideColor(Style) * 0.3f + FLinearColor(0.12f, 0.35f, 0.9f) * 0.7f;
		UEyeBlockMesh::FCell Cell;
		Cell.Color = C;
		Cell.Emissive = 1.4f;
		const int32 NX = FMath::CeilToInt(RX / R), NZ = FMath::CeilToInt(RZ / R);
		for (int32 z = 0; z <= NZ; ++z) for (int32 y = -NX; y <= NX; ++y) for (int32 x = -NX; x <= NX; ++x)
		{
			const FVector Pc = (FVector(x, y, z) + 0.5f) * R;
			const float D = FMath::Sqrt(FMath::Square(Pc.X / RX) + FMath::Square(Pc.Y / RX) + FMath::Square(Pc.Z / RZ));
			if (FMath::Abs(D - 1.f) > R / RX * 0.5f) { continue; }
			// un reticolo rado (linee sottili ogni 3 m): si vede che c'e', ma si vede attraverso
			const int32 Lines = (((x % 6) + 6) % 6 == 0 ? 1 : 0) + (((y % 6) + 6) % 6 == 0 ? 1 : 0) + (((z % 6) + 6) % 6 == 0 ? 1 : 0);
			if (Lines < 2) { continue; }
			M->Cells.Add(FIntVector(x, y, z), Cell);
		}
	}
}

FVector AEyeWar::GeneratorFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	const FPoint& Pt = L->Points[Point];
	return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).RotateVector(FVector(-150.f, GenSide * ScaleOf(*L, Pt), 0.f));
}

FVector AEyeWar::FlakFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	const FPoint& Pt = L->Points[Point];
	return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).RotateVector(FVector(-150.f, -GenSide * ScaleOf(*L, Pt), 0.f));
}

// ----------------------------------------------------------------------
// Il server: danni, rovine, cantieri
// ----------------------------------------------------------------------
void AEyeWar::DamageBarracks(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	const int32 Own = S.Owners[Point];
	if (BySide == Own) { return; }   // le proprie non si rompono
	// (Claude di Manu) LO SCUDO: il suo, o quello della citta' (Terra/EyeRisiko.cpp, le fasi dell'assedio)
	if (EyeConquest::IsShielded(this, Point)) { return; }
	const FPoint& Pt = L->Points[Point];
	const float Max = Pt.BarracksMaxHP();
	float& HP = BarracksHPF.FindOrAdd(Point, Max * S.Barracks[Point] / 100.f);
	HP -= Damage;
	if (HP > 0.f)
	{
		S.Barracks[Point] = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
		return;
	}
	// DISTRUTTA: rovine, il cantiere e' libero; i punti a chi l'ha buttata giu'
	S.Barracks[Point] = 0;
	BarracksHPF.Remove(Point);
	if (FEyeNetFront* F = FrontFor(S, Point, false)) { F->Capper = -1; F->Progress = 0; F->Count0 = F->Count1 = F->Count2 = F->Count3 = 0; }
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 200; }
	}
	// chi la teneva perde un po' di truppe (erano dentro)
	const int32 GI = Pt.City * Sides + Own;
	if (S.Garrison.IsValidIndex(GI)) { S.Garrison[GI] = (uint16)FMath::Max(0, (int32)S.Garrison[GI] - 12); }
	Announce(BySide >= 0 && BySide < Sides ? FString::Printf(TEXT("I %s HANNO DISTRUTTO LA CASERMA %s DEI %s!"), SideName(BySide), *Pt.Name, SideName(Own))
		: FString::Printf(TEXT("LA CASERMA %s DEI %s E' CROLLATA!"), *Pt.Name, SideName(Own)), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: distrutta la caserma %s (punto %d) dei %s, da %d"), *Pt.Name, Point, SideName(Own), BySide);
}

void AEyeWar::DamageGenerator(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Generators.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	const int32 Own = S.Owners[Point];
	if (BySide == Own || EyeConquest::IsGeneratorLocked(this, Point)) { return; }
	uint8& G = S.Generators[Point];
	if (G == 0) { return; }
	const FPoint& Pt = L->Points[Point];
	Damage *= 1.f - 0.2f * EyeConquest::WallsOf(this, Pt.City);   // le mura
	const float Max = GenMax(Pt);
	if (G > 100)
	{
		// spento e in riparazione: i colpi rovinano il lavoro degli operai
		float& Pr = GenHPF.FindOrAdd(Point, (float)(G - 100));
		Pr -= Damage / Max * 100.f;
		if (Pr <= 0.f) { G = 0; GenHPF.Remove(Point); }
		else { G = (uint8)(101 + FMath::Min(98, FMath::FloorToInt(Pr))); }
		return;
	}
	float& HP = GenHPF.FindOrAdd(Point, Max * G / 100.f);
	HP -= Damage;
	if (HP > 0.f)
	{
		G = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
		return;
	}
	// SPENTO: lo scudo cade, la caserma ora si puo' rompere
	G = 0;
	GenHPF.Remove(Point);
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 100; }
	}
	Announce(FString::Printf(TEXT("SALTATO IL GENERATORE DELLA CASERMA %s DEI %s: LO SCUDO E' GIU'!"), *Pt.Name, SideName(Own)), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: generatore spento alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
}

// (Claude di Manu) LA CONTRAEREA: si rompe da sola (colpi, razzi, esplosioni, i soldati attorno); la rifanno gli operai
void AEyeWar::InitFlaks(FEyeNetConquest& S) const
{
	const FLayout* L = EyeConquest::Get(this);
	S.Flaks.Init(100, S.Owners.Num());
	if (!L || L->Points.Num() != S.Owners.Num()) { return; }
	for (int32 p = 0; p < S.Flaks.Num(); ++p) { if (!EyeConquest::HasFlak(*L, p)) { S.Flaks[p] = 0; } }
}

void AEyeWar::DamageFlak(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Flaks.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	const int32 Own = S.Owners[Point];
	if (BySide == Own || S.Flaks[Point] == 0) { return; }
	const FPoint& Pt = L->Points[Point];
	const float Max = FlakMax(Pt);
	float& HP = FlakHPF.FindOrAdd(Point, Max * S.Flaks[Point] / 100.f);
	HP -= Damage;
	if (HP > 0.f)
	{
		S.Flaks[Point] = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
		return;
	}
	S.Flaks[Point] = 0;
	FlakHPF.Remove(Point);
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 120; }
	}
	const int32 Left = EyeConquest::FlakAgainst(this, Pt.City, BySide >= 0 && BySide < 3 ? BySide : (Own == 0 ? 1 : 0));
	Announce(FString::Printf(TEXT("DISTRUTTA LA CONTRAEREA %s DEI %s! (NE RESTANO %d IN CITTA')"), *Pt.Name, SideName(Own), Left), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: contraerea distrutta alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
}

void AEyeWar::Deliver(int32 Point, int32 Side)
{
	FEyeNetConquest* S = BarrState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || !S->Owners.IsValidIndex(Point) || S->Owners[Point] != Side || !S->Barracks.IsValidIndex(Point)) { return; }
	if (S->Barracks[Point] > 0 && S->Barracks[Point] < 100)
	{
		S->Barracks[Point] = (uint8)FMath::Min(100, S->Barracks[Point] + 8);
		BarracksHPF.Remove(Point);
	}
	const int32 GI = L->Points[Point].City * Sides + Side;
	if (S->Garrison.IsValidIndex(GI) && S->Garrison[GI] < 600) { S->Garrison[GI] += 4; }
}

void AEyeWar::ServerBarracksHit(int32 Point, float Damage, int32 BySide)
{
	FEyeNetConquest* S = BarrState(this);
	if (!S || !S->Owners.Num()) { return; }
	if (Point & FlakBit) { DamageFlak(*S, Point & ~FlakBit, FMath::Min(Damage, 600.f), BySide); return; }   // (Claude di Manu) la contraerea
	if (Point & GenBit) { DamageGenerator(*S, Point & ~GenBit, FMath::Min(Damage, 600.f), BySide); return; }   // (Claude di Manu) il generatore
	DamageBarracks(*S, Point, FMath::Min(Damage, 600.f), BySide);
}

void AEyeWar::ServerBarracksBlast(const FVector& Center, float Radius, float Damage)
{
	FEyeNetConquest* S = BarrState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || S->Owners.Num() != L->Points.Num() || Damage <= 0.f) { return; }
	const int32 City = EyeConquest::CityAt(this, Center, 20000.f);
	if (City < 0) { return; }
	const FCityInfo& CI = L->Cities[City];
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		const float Size = 800.f * ScaleOf(*L, Pt);
		const float D = FMath::Max(0.f, FVector::Dist(Center, Pt.BarracksFeet() + FVector(0.f, 0.f, 400.f)) - Size);
		const float Reach = Radius * 2.f + 100.f;
		if (D > Reach) { continue; }
		// le esplosioni sono la cosa che rompe di piu' le caserme (chi ha sparato non si sa: nessuno e' immune tranne nessuno)
		const float F = 1.f - D / Reach;
		DamageBarracks(*S, p, Damage * 3.f * F, -1);
	}
	// (Claude di Manu) e i generatori degli scudi (fuori dalla cupola: un bersaglio piccolo, da prendere vicino)
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const float D = FMath::Max(0.f, FVector::Dist(Center, GeneratorFeet(p) + FVector(0.f, 0.f, 250.f)) - 200.f);
		const float Reach = Radius * 2.f + 100.f;
		if (D > Reach) { continue; }
		DamageGenerator(*S, p, Damage * 2.f * (1.f - D / Reach), -1);
	}
	// (Claude di Manu) e le contraeree (anche loro fuori dalla cupola)
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const float D = FMath::Max(0.f, FVector::Dist(Center, FlakFeet(p) + FVector(0.f, 0.f, 250.f)) - 250.f);
		const float Reach = Radius * 2.f + 100.f;
		if (D > Reach) { continue; }
		DamageFlak(*S, p, Damage * 2.f * (1.f - D / Reach), -1);
	}
}

void AEyeWar::LiveBarracks(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !L->Cities.IsValidIndex(City) || S.Barracks.Num() != L->Points.Num()) { return; }
	const FCityInfo& CI = L->Cities[City];
	FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; });
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		int32 Fi[4], Wo[4];
		H->FightersAndWorkersAt(Pt.BarracksFeet(), 2600.f * ScaleOf(*L, Pt), Fi, Wo);
		const int32 Own = S.Owners[p];
		if (S.Barracks[p] > 0)
		{
			// i soldati nemici attorno la prendono a colpi (piu' sono, piu' fa male; i difensori li tengono lontani)
			int32 Att = 0, Best = -1;
			for (int32 s = 0; s < Sides; ++s) { if (s != Own) { Att += Fi[s]; if (Best < 0 || Fi[s] > Fi[Best]) { Best = s; } } }
			const float Push = Att - Fi[Own] * 0.5f;
			// (Claude di Manu) con lo scudo acceso i nemici se la prendono col generatore; spento, con la caserma
			const bool bShield = S.Generators.IsValidIndex(p) && S.Generators[p] > 0 && S.Generators[p] <= 100;
			if (Att > 0 && Push > 0.f)
			{
				if (bShield) { DamageGenerator(S, p, FMath::Min(Push, 40.f) * 4.f * Dt, Best); }
				else { DamageBarracks(S, p, FMath::Min(Push, 40.f) * 5.f * Dt, Best); }
				DamageFlak(S, p, FMath::Min(Push, 40.f) * 2.f * Dt, Best);   // (Claude di Manu) e la contraerea
			}
			// (Claude di Manu) gli operai rimettono in piedi anche la contraerea (dopo il generatore)
			if (S.Flaks.IsValidIndex(p) && S.Flaks[p] < 100 && EyeConquest::HasFlak(*L, p) && Wo[Own] > 0 && Att <= Fi[Own] + 2 && S.Generators.IsValidIndex(p) && S.Generators[p] == 100)
			{
				const float Max = FlakMax(Pt);
				float& HP = FlakHPF.FindOrAdd(p, Max * S.Flaks[p] / 100.f);
				HP = FMath::Min(Max, HP + Max * 0.006f * FMath::Min(Wo[Own], 8) * Dt);
				const uint8 Was = S.Flaks[p];
				S.Flaks[p] = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
				if (S.Flaks[p] >= 100) { FlakHPF.Remove(p); }
				if (Was == 0) { Announce(FString::Printf(TEXT("GLI OPERAI DEI %s RIMETTONO IN PIEDI LA CONTRAEREA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f); }
			}
			// I RIPARATORI: gli operai di chi la tiene, attorno, riparano il generatore (se i nemici non sono troppi)
			// (sotto assedio, passata la prima fase, non si riaccendono piu')
			if (S.Barracks[p] > 0 && S.Generators.IsValidIndex(p) && S.Generators[p] != 100 && Wo[Own] > 0 && Att <= Fi[Own] + 2 && !(R && R->Winner == 255 && R->Phase >= 2))
			{
				uint8& G = S.Generators[p];
				const float Rate = 0.4f * FMath::Min(Wo[Own], 8) * Dt * (FParse::Param(FCommandLine::Get(), TEXT("EyeBarracksTest")) ? 4.f : 1.f);   // % al secondo
				if (G == 0 || G > 100)
				{
					float& Pr = GenHPF.FindOrAdd(p, G > 100 ? (float)(G - 100) : 0.f);
					Pr += Rate;
					if (Pr >= 100.f)
					{
						G = 100;
						GenHPF.Remove(p);
						Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIACCESO LO SCUDO DELLA CASERMA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
					}
					else { G = (uint8)(101 + FMath::Min(98, FMath::FloorToInt(Pr))); }
				}
				else
				{
					const float Max = GenMax(Pt);
					float& HP = GenHPF.FindOrAdd(p, Max * G / 100.f);
					HP = FMath::Min(Max, HP + Max * Rate * 2.f / 100.f);
					G = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
					if (G >= 100) { GenHPF.Remove(p); }
				}
			}
			continue;
		}
		// LE ROVINE: il cantiere di chi ha piu' operai qui (fermo se ci sono nemici armati attorno)
		int32 B = -1;
		for (int32 s = 0; s < Sides; ++s) { if (Wo[s] > 0 && (B < 0 || Wo[s] > Wo[B])) { B = s; } }
		FEyeNetFront* F = FrontFor(S, p, B >= 0);
		if (!F) { continue; }
		F->Count0 = (uint8)FMath::Min(Wo[0], 255); F->Count1 = (uint8)FMath::Min(Wo[1], 255); F->Count2 = (uint8)FMath::Min(Wo[2], 255); F->Count3 = (uint8)FMath::Min(Wo[3], 255);
		if (B < 0) { continue; }
		int32 Foes = 0;
		for (int32 s = 0; s < Sides; ++s) { if (s != B) { Foes += Fi[s]; } }
		if (F->Capper != B)
		{
			// un altro cantiere: si ricomincia (quello di prima l'hanno cacciato)
			F->Capper = (int8)B;
			F->Progress = 0;
			BarracksHPF.Add(p, 0.f);
		}
		if (Foes > Fi[B] + 2) { continue; }   // (Manu) i nemici lo fermano, ma se i tuoi soldati attorno sono di piu' si lavora
		float& Pr = BarracksHPF.FindOrAdd(p, (float)F->Progress);
		Pr += (0.8f + 0.25f * FMath::Min(Wo[B], 12)) * Dt * (FParse::Param(FCommandLine::Get(), TEXT("EyeBarracksTest")) ? 4.f : 1.f);
		F->Progress = (uint8)FMath::Clamp(FMath::FloorToInt(Pr), 0, 100);
		if (Pr < 100.f) { continue; }
		// FINITA: e' di chi l'ha costruita, coi suoi colori, e genera le sue truppe
		SetPointOwner(S, p, B);
		if (R && R->Left > 0.f) { R->Score(B) += 300; }
		const int32 GI = City * Sides + B;
		if (S.Garrison.IsValidIndex(GI)) { S.Garrison[GI] = (uint16)FMath::Min(65000, (int32)S.Garrison[GI] + 24); }
		Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO COSTRUITO LA LORO CASERMA: %s"), SideName(B), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeBarracks: ricostruita la caserma %s (punto %d) dai %s"), *Pt.Name, p, SideName(B));
	}
}

int32 AEyeWar::NearestRuin(int32 City, const FVector& At, int32 ForSide) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City)) { return -1; }
	const FCityInfo& CI = L->Cities[City];
	int32 Best = -1;
	float BestD = 1e18f;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), At);
		if (BarracksHP(this, p) > 0)
		{
			// (Claude di Manu) anche i generatori spenti o malridotti delle proprie caserme: prima di tutto (senza scudo la caserma cade)
			if (PointOwner(this, p) != ForSide || EyeConquest::GeneratorHP(this, p) >= 60) { continue; }
			D *= 0.4f;
		}
		else if (PointOwner(this, p) == ForSide) { D *= 0.6f; }   // prima le proprie
		if (D < BestD) { BestD = D; Best = p; }
	}
	(void)ForSide;
	return Best;
}

// ----------------------------------------------------------------------
// I colpi e la solidita' (tutti i computer: le caserme disegnate qui)
// ----------------------------------------------------------------------
bool AEyeWar::RayBarracks(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit, int32& OutPoint, int32 IgnoreSide) const
{
	float Best = MaxDist;
	OutPoint = -1;
	for (const TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const FBarracksVis& V = It.Value;
		if (!V.Mesh || V.Mode != 0) { continue; }   // le rovine e i cantieri non si colpiscono
		if (PointOwner(this, It.Key) == IgnoreSide) { continue; }
		float D = 0.f;
		if (V.Mesh->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key; }
		// (Claude di Manu) il generatore acceso: il punto col segno GenBit
		if (V.Gen && V.GenMode == 0 && V.Gen->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | GenBit; }
		// (Claude di Manu) la contraerea in piedi: col segno FlakBit
		if (V.Flak && V.FlakMode == 0 && V.Flak->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | FlakBit; }
	}
	if (OutPoint < 0) { return false; }
	OutHit = Start + Dir * Best;
	return true;
}

void AEyeWar::HitBarracks(const UObject* Ctx, int32 Point, float Damage, const FVector& At, int32 BySide)
{
	AEyeWar* W = Get(Ctx);
	if (!W) { return; }
	// subito: le schegge e un buchetto nel muro (il danno vero lo decide chi ospita)
	const bool bGen = (Point & GenBit) != 0;
	const bool bFlak = (Point & FlakBit) != 0;
	const int32 P = Point & ~(GenBit | FlakBit);
	const bool bShielded = !bGen && !bFlak && EyeConquest::IsShielded(Ctx, P);
	if (FBarracksVis* V = W->BarracksVis.Find(P))
	{
		// (Claude di Simo) col modello i cubetti sono nascosti: niente buchi invisibili, schegge e lampo sul pezzo
		const FEyeBarracksLook::EWhat What = bFlak ? FEyeBarracksLook::Flak : (bGen ? FEyeBarracksLook::Generator : FEyeBarracksLook::House);
		if (V->Look && V->Look->Has(What)) { if (!bShielded) { V->Look->Spark(What, At, Damage); } }
		else if (bFlak) { if (V->Flak) { V->Flak->Blast(At, Damage > 60.f ? 35.f : 18.f, true); } }
		else if (bGen) { if (V->Gen) { V->Gen->Blast(At, Damage > 60.f ? 35.f : 18.f, true); } }
		else if (!bShielded && V->Mesh) { V->Mesh->Blast(At, Damage > 60.f ? 70.f : 30.f, true); }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
	{
		if (bShielded)
		{
			// (Claude di Manu) il colpo si spegne sullo scudo: lampo azzurro
			FX->Sparks(At, FVector::UpVector, 8, FLinearColor(0.3f, 0.6f, 1.f), 900.f);
			FX->Flash(At, FLinearColor(0.3f, 0.6f, 1.f), 6.f, 500.f, 0.12f);
			if (W->Time - W->ShieldMsgT > 5.f)
			{
				W->ShieldMsgT = W->Time;
				if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx)) { Me->ShowMessage(EyeConquest::GeneratorHP(Ctx, P) > 0 ? TEXT("SCUDO ATTIVO: PRIMA DISTRUGGI IL GENERATORE ACCANTO ALLA CASERMA (IL PILONE CHE BRILLA)")
					: (EyeConquest::CityShield(Ctx, EyeConquest::Get(Ctx)->Points[P].City) ? TEXT("LO SCUDO DELLA CITTA' REGGE: SPEGNI TUTTI I GENERATORI, POI QUELLO DEL PALAZZO") : TEXT("IL PALAZZO NON SI BUTTA GIU': ENTRATE NELLA PIAZZA E ALZATE LA BANDIERA")), 3.5f, true); }
			}
		}
		else { FX->Sparks(At, FVector::UpVector, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	}
	if (EyeNet::IsClient(Ctx))
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1000 - (Point * 4 + FMath::Clamp(BySide, 0, 3)), Damage, At, false, 0.f); }
		return;
	}
	W->ServerBarracksHit(Point, Damage, BySide);
}

bool AEyeWar::PushBarracks(FVector& Center, float Radius) const
{
	bool bAny = false;
	for (const TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const FBarracksVis& V = It.Value;
		if (!V.Mesh) { continue; }
		if (FVector::Dist2D(V.Mesh->GetComponentLocation(), Center) > 2400.f + Radius) { continue; }
		bAny |= EyeSolid::PushFromBlocks(V.Mesh, Center, Radius);
		// (Claude di Manu) anche il generatore e la contraerea
		if (V.Mode == 0 && V.Gen) { bAny |= EyeSolid::PushFromBlocks(V.Gen, Center, Radius); }
		if (V.Mode == 0 && V.Flak) { bAny |= EyeSolid::PushFromBlocks(V.Flak, Center, Radius); }
	}
	return bAny;
}

int32 AEyeWar::DebugNearestBarracks(const FVector& P, bool bStanding) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return -1; }
	int32 Best = -1;
	float BestD = 1e18f;
	for (int32 p = 0; p < L->Points.Num(); ++p)
	{
		if (bStanding && BarracksHP(this, p) <= 0) { continue; }
		const float D = FVector::DistSquared(L->Points[p].BarracksFeet(), P);
		if (D < BestD) { BestD = D; Best = p; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Il disegno (tutti i computer)
// ----------------------------------------------------------------------
void AEyeWar::UpdateBarracks(float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || L->Points.Num() == 0) { return; }
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBarracksTest"));
	if (bTest && Me) { BarracksTest(Dt, Me); }
	static const bool bLookTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCasermeTest"));
	if (bLookTest && Me) { LookTest(Dt, Me); }
	const FVector View = Me ? Me->GetActorLocation() : FVector::ZeroVector;
	// quali caserme si disegnano: quelle vicine (ogni mezzo secondo)
	BarrScanT -= Dt;
	if (BarrScanT <= 0.f && Me)
	{
		BarrScanT = 0.5f;
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			const float D = FVector::Dist2D(L->Points[p].BarracksFeet(), View);
			if (D < ShowDist && !BarracksVis.Contains(p)) { BarracksVis.Add(p); }
		}
		for (auto It = BarracksVis.CreateIterator(); It; ++It)
		{
			if (FVector::Dist2D(L->Points[It.Key()].BarracksFeet(), View) > HideDist)
			{
				if (It.Value().Look) { It.Value().Look->Clear(); }
				for (UEyeBlockMesh* M : { It.Value().Mesh, It.Value().Gen, It.Value().Shield, It.Value().Flak }) { if (M) { M->DestroyComponent(); } }
				It.RemoveCurrent();
			}
		}
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	int32 Rebuilds = 0;
	for (TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const int32 p = It.Key;
		FBarracksVis& V = It.Value;
		const FPoint& Pt = L->Points[p];
		const int32 HP = BarracksHP(this, p);
		const int32 Own = PointOwner(this, p);
		const FEyeNetFront* F = EyeConquest::Front(this, p);
		const bool bSite = HP <= 0 && F && F->Capper >= 0 && F->Progress > 0;
		const int32 Mode = HP > 0 ? 0 : (bSite ? 2 : 1);
		const int32 Style = (GStyleTest >= 0 && p == BarrTestPoint) ? GStyleTest : (bSite ? F->Capper : Own);
		const int32 Shown = bSite ? (F->Progress / 5) * 5 : -1;
		const float Scale = ScaleOf(*L, Pt);
		if (!V.Mesh)
		{
			V.Mesh = EyeBlocks::NewMesh(this, GetRootComponent(), BarrRes, true);
			V.Mesh->SetWorldLocationAndRotation(Pt.BarracksFeet(), FRotator(0.f, Pt.BarracksYaw, 0.f));
			V.Look = MakeShared<FEyeBarracksLook>();   // (Claude di Simo) il modello di Blender
		}
		if ((V.Mode != Mode || V.Style != Style || V.ShownBuild != Shown) && Rebuilds < 2)
		{
			++Rebuilds;
			const int32 Was = V.Mode;
			V.Mesh->Cells.Reset();
			PaintBarracks(V.Mesh, Style, Scale);
			V.Mesh->Remember();
			if (Mode == 1) { MakeRuin(V.Mesh, p * 31 + 7); }
			else if (Mode == 2) { MakeSite(V.Mesh, Shown / 100.f, Scale); }
			V.Mesh->Rebuild();
			V.Start = V.Mesh->NumCells();
			V.Look->Show(this, V.Mesh, FEyeBarracksLook::House, Style, Scale, Mode == 0);
			if (Mode == 0) { V.Look->Damage(V.Mesh, HP, Scale, false); }
			// il crollo: le esplosioni, il fumo; la fine del cantiere: la luce della fazione
			const FVector C = Pt.BarracksFeet() + FVector(0.f, 0.f, 400.f * Scale);
			if (Was == 0 && Mode == 1 && FX)
			{
				for (int32 k = 0; k < 6; ++k) { FX->Fireball(C + FMath::VRand() * FVector(600.f, 600.f, 300.f), FMath::FRandRange(300.f, 600.f)); }
				FX->Smoke(C, 14, 520.f, FLinearColor(0.12f, 0.11f, 0.1f), 9.f, 110.f);
				FX->Debris(C, FLinearColor(0.2f, 0.18f, 0.16f), 30, FVector(0.f, 0.f, 600.f), 900.f, 60.f);
				if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), C, 1.f, 0.7f, 60000.f); Sfx->Play(TEXT("explosion_near"), C, 1.f, 0.8f, 8000.f); }
			}
			else if (Was == 2 && Mode == 0 && FX)
			{
				FX->Flash(C, SideColor(Style), 30.f, 3000.f, 1.2f);
				FX->LightShards(C + FVector(0.f, 0.f, 300.f), 40, SideColor(Style), 900.f);
			}
			V.Mode = Mode;
			V.Style = Style;
			V.ShownBuild = Shown;
		}
		UpdateDefenses(V, p, Dt, Me);   // (Claude di Manu) generatore, scudo, contraerea
		V.Look->Tick(Dt, this);
		if (V.Mode != 0) { continue; }
		// in piedi: si sbriciola man mano che perde vita (a colpi di cubetti che volano), poi fumo e fuoco
		const float Want = 0.45f + 0.55f * HP / 100.f;
		V.FxT -= Dt;
		if (V.FxT > 0.f) { continue; }
		V.FxT = 0.15f;
		const bool bLook = V.Look->Has(FEyeBarracksLook::House);
		if (bLook) { V.Look->Damage(V.Mesh, HP, Scale, true); }   // (Claude di Simo) cadono torri, colonne, guglie
		if (!bLook && V.Start > 0 && (float)V.Mesh->NumCells() / V.Start > Want + 0.01f)
		{
			// un pezzo dall'alto: il cubetto piu' alto fra alcuni a caso
			FIntVector Pick(0, 0, -1);
			const int32 N = V.Mesh->Cells.Num();
			for (int32 Try = 0; Try < 6 && N > 0; ++Try)
			{
				int32 K = FMath::RandRange(0, N - 1);
				for (auto CIt = V.Mesh->Cells.CreateConstIterator(); CIt; ++CIt) { if (K-- == 0) { if (CIt.Key().Z > Pick.Z) { Pick = CIt.Key(); } break; } }
			}
			if (Pick.Z >= 0)
			{
				const FVector W = V.Mesh->GetComponentTransform().TransformPosition((FVector(Pick) + 0.5f) * BarrRes);
				V.Mesh->Blast(W, FMath::FRandRange(90.f, 160.f), true);
				if (FX && FMath::FRand() < 0.4f) { FX->Fireball(W, 160.f); }
			}
		}
		else if (HP >= 100 && V.Mesh->NumCells() < V.Start * 0.97f)
		{
			// la vita e' tornata piena (caserma nuova): torna intera
			V.Mode = -1;
		}
		if (HP < 65 && FX && FMath::FRand() < 0.35f)
		{
			FX->Smoke(Pt.BarracksFeet() + FVector(FMath::FRandRange(-400.f, 400.f), FMath::FRandRange(-400.f, 400.f), 700.f * Scale), 2, 300.f, FLinearColor(0.09f, 0.085f, 0.08f), 5.f, 140.f);
			if (HP < 35) { FX->Fireball(Pt.BarracksFeet() + FVector(FMath::FRandRange(-450.f, 450.f), FMath::FRandRange(-450.f, 450.f), FMath::FRandRange(200.f, 650.f) * Scale), 120.f); }
		}
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE DIFESE (tutti i computer): il generatore, lo scudo, la contraerea che spara alla nave di chi gioca qui
// ----------------------------------------------------------------------
void AEyeWar::UpdateDefenses(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(p)) { return; }
	const FPoint& Pt = L->Points[p];
	if (V.Mode != 0)
	{
		// rovine o cantiere: niente difese (si rifanno con la caserma)
		for (UEyeBlockMesh* M : { V.Gen, V.Shield, V.Flak }) { if (M) { M->SetVisibility(false); } }
		if (V.Look && V.GenMode != -1)
		{
			for (EyeRobot::FPart& Sp : V.Look->Set[FEyeBarracksLook::Shield].Parts) { if (Sp.C) { Sp.C->SetVisibility(false); } }
			// (Claude di Simo) crollano con la caserma
			EyeRobot::BreakAll(V.Look->Set[FEyeBarracksLook::Generator], true);
			EyeRobot::BreakAll(V.Look->Set[FEyeBarracksLook::Flak], true);
		}
		V.bShieldOn = false;
		V.GenMode = -1;
		V.GenStyle = -1;
		return;
	}
	const int32 Own = PointOwner(this, p);
	const int32 Style = (GStyleTest >= 0 && p == BarrTestPoint) ? GStyleTest : Own;
	const int32 GHP = EyeConquest::GeneratorHP(this, p);
	const int32 GMode = GHP > 0 ? 0 : 1;
	const float Scale = ScaleOf(*L, Pt);
	auto Make = [&](UEyeBlockMesh*& M, float Res, const FVector& At)
	{
		if (M) { return; }
		M = EyeBlocks::NewMesh(this, GetRootComponent(), Res, true);
		M->SetWorldLocationAndRotation(At, FRotator(0.f, Pt.BarracksYaw, 0.f));
	};
	Make(V.Gen, 25.f, GeneratorFeet(p));
	Make(V.Flak, 25.f, FlakFeet(p));
	Make(V.Shield, 50.f, Pt.BarracksFeet());
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	if (V.GenMode != GMode || V.GenStyle != Style)
	{
		const int32 Was = V.GenMode;
		V.Gen->Cells.Reset();
		PaintGenerator(V.Gen, Style, GMode == 1);
		V.Gen->Remember();
		V.Gen->Rebuild();
		V.Look->Show(this, V.Gen, FEyeBarracksLook::Generator, Style, Scale, GMode == 0);
		if (V.GenStyle != Style)
		{
			V.FlakMode = -1;   // (Claude di Manu) la contraerea si ridipinge sotto, col suo stato
			V.Shield->Cells.Reset();
			PaintShield(V.Shield, Style, Scale);
			V.Shield->Rebuild();
			V.Look->Show(this, V.Shield, FEyeBarracksLook::Shield, Style, Scale, true);   // (Claude di Simo) la rete sottile al posto dei cubetti
			V.Shield->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		const FVector GC = GeneratorFeet(p) + FVector(0.f, 0.f, 280.f);
		if (Was == 0 && GMode == 1 && FX)
		{
			FX->Fireball(GC, 380.f);
			FX->Sparks(GC, FVector::UpVector, 24, FLinearColor(0.3f, 0.6f, 1.f), 1200.f);
			FX->Flash(Pt.BarracksFeet() + FVector(0.f, 0.f, 900.f * Scale), FLinearColor(0.3f, 0.6f, 1.f), 12.f, 2500.f, 0.4f);   // lo scudo si spegne
			if (Sfx) { Sfx->Play(TEXT("explosion_near"), GC, 1.f, 1.2f, 9000.f); }
		}
		else if (Was == 1 && GMode == 0 && FX)
		{
			FX->Flash(GC, SideColor(Style), 20.f, 2500.f, 0.8f);
			if (Sfx) { Sfx->Play(TEXT("build"), GC, 0.8f, 0.7f, 6000.f); }
		}
		V.GenMode = GMode;
		V.GenStyle = Style;
	}
	V.Gen->SetVisibility(true);
	// (Claude di Manu) LA CONTRAEREA: in piedi o distrutta (si rompe da sola)
	const bool bFlakHere = EyeConquest::HasFlak(*L, p);
	const int32 FMode = EyeConquest::FlakHP(this, p) > 0 ? 0 : 1;
	if (bFlakHere && V.FlakMode != FMode)
	{
		const int32 WasF = V.FlakMode;
		V.Flak->Cells.Reset();
		PaintFlak(V.Flak, Style);
		if (FMode == 1) { BreakFlak(V.Flak); }
		V.Flak->Rebuild();
		V.Look->Show(this, V.Flak, FEyeBarracksLook::Flak, Style, Scale, FMode == 0);
		if (WasF < 0) { V.FlakYaw = Pt.BarracksYaw; }
		const FVector FC = FlakFeet(p) + FVector(0.f, 0.f, 300.f);
		if (WasF == 0 && FMode == 1 && FX)
		{
			FX->Fireball(FC, 420.f);
			FX->Smoke(FC, 8, 500.f, FLinearColor(0.05f, 0.05f, 0.05f), 8.f, 120.f);
			if (Sfx) { Sfx->Play(TEXT("explosion_near"), FC, 1.f, 0.9f, 12000.f); }
		}
		V.FlakMode = FMode;
	}
	V.Flak->SetVisibility(bFlakHere);
	// lo scudo: acceso col generatore; sfarfalla quando il generatore e' quasi rotto
	// (Claude di Manu) o quello della citta' (il generatore del palazzo); accerchiata: spento
	bool bShow = !EyeConquest::IsCut(this, Pt.City) && (GMode == 0 || (EyeConquest::CityShield(this, Pt.City) && Own == CityGovernor(this, Pt.City)));
	if (bShow && GMode == 0 && GHP < 30) { bShow = FMath::FRand() > 0.3f; }
	for (EyeRobot::FPart& Sp : V.Look->Set[FEyeBarracksLook::Shield].Parts) { if (Sp.C) { Sp.C->SetVisibility(bShow); } }
	if (bShow != V.bShieldOn) { V.Shield->SetVisibility(bShow); V.bShieldOn = bShow; }

	// LA CONTRAEREA: spara alla nave che guida il giocatore di questo computer, se e' di un'altra fazione
	if (!V.Flak || !bFlakHere || V.FlakMode != 0) { return; }
	AEyeWingShip* WS = Me ? AEyeWingShip::PilotedBy(Me) : nullptr;
	AEyeTerraBase* HB = AEyeTerraBase::Get(this);
	FVector Tgt = FVector::ZeroVector;
	bool bHas = false;
	AEyeVehicle* GunV = nullptr;
	if (WS) { Tgt = WS->GetActorLocation(); bHas = true; }
	else if (Me && Me->GetDriving() && Me->GetDriving()->IsGunship()) { GunV = Me->GetDriving(); Tgt = GunV->GetActorLocation() + FVector(0.f, 0.f, 200.f); bHas = true; }   // (Claude di Simo) la cannoniera
	else if (Me && HB && HB->IsFlying() && HB->GetPilot() == Me) { Tgt = HB->GetShipCenter(); bHas = true; }
	const FVector Base = FlakFeet(p) + FVector(0.f, 0.f, 300.f);
	bool bFoe = Me && !Me->IsDead() && Own != (int32)Me->GetFaction();
	if (bHas && (!bFoe || (Tgt - Base).Size() > FlakRange || (Tgt - Base).Z < 800.f)) { bHas = false; }
	// (Claude di Manu) chi ospita: se la nave del giocatore non c'e', spara alle navi dei generali (e ai pirati) delle altre fazioni
	AEyeSpacePirateShip* ShipTgt = nullptr;
	if (!bHas && !EyeNet::IsClient(this) && Own >= 0 && Own < 3)
	{
		float BestD = FlakRange;
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
		{
			if (It->IsSinking() || It->IsDisabled() || It->IsCapital() || It->IsDockedToHome() || It->GetFaction() == Own) { continue; }
			const FVector D = It->GetCenter() - Base;
			if (D.Z < 800.f || D.Size() > BestD) { continue; }
			BestD = D.Size();
			ShipTgt = *It;
		}
		if (ShipTgt) { Tgt = ShipTgt->GetCenter(); bHas = true; bFoe = true; }
	}
	// (Claude di Manu) e agli INCROCIATORI delle altre fazioni sopra la citta' (chi ospita: i buchi vanno in rete da soli)
	int32 CapTgt = -1;
	AEyeSkyWar* SkyW = (!bHas && !EyeNet::IsClient(this) && Own >= 0 && Own < 3) ? AEyeSkyWar::Get(this) : nullptr;
	if (SkyW)
	{
		float BestD = FlakCapRange;
		for (int32 i = 0; i < SkyW->NumCapitals(); ++i)
		{
			if (SkyW->GetCapitalSide(i) == Own || SkyW->IsCapitalSinking(i)) { continue; }
			const FVector D = SkyW->GetCapitalCenter(i) - Base;
			const float Dist = D.Size() - SkyW->GetCapitalLength(i) * 0.4f;
			if (D.Z < 800.f || Dist > BestD) { continue; }
			BestD = Dist;
			CapTgt = i;
		}
		if (CapTgt >= 0)
		{
			// mira a un punto dello scafo (non sempre al centro: i colpi lo bucano dappertutto)
			const FTransform X = SkyW->GetCapitalTransform(CapTgt);
			const float HalfL = SkyW->GetCapitalLength(CapTgt) * 0.45f;
			Tgt = SkyW->GetCapitalCenter(CapTgt) + X.GetUnitAxis(EAxis::X) * FMath::FRandRange(-HalfL, HalfL);
			bHas = true;
			bFoe = true;
		}
	}
	const FVector To = Tgt - Base;
	if (!bHas || !bFoe || To.Size() > (CapTgt >= 0 ? FlakCapRange + 40000.f : FlakRange) || To.Z < 800.f)
	{
		V.FlakYaw += Dt * 6.f;   // gira piano, cerca
		V.Flak->SetWorldRotation(FRotator(0.f, V.FlakYaw, 0.f));
		return;
	}
	V.FlakYaw = FMath::FixedTurn(V.FlakYaw, To.Rotation().Yaw, 140.f * Dt);
	V.Flak->SetWorldRotation(FRotator(0.f, V.FlakYaw, 0.f));
	V.FlakWarnT -= Dt;
	if (V.FlakWarnT <= 0.f && !ShipTgt && CapTgt < 0)
	{
		V.FlakWarnT = 15.f;
		Me->ShowMessage(FString::Printf(TEXT("CONTRAEREA DEI %s! ALLONTANATI, O FAI CADERE LA CASERMA %s"), SideName(Own), *Pt.Name), 3.f, true);
	}
	V.FlakT -= Dt;
	if (V.FlakT > 0.f) { return; }
	V.FlakT = FMath::FRandRange(0.9f, 1.6f);
	const FVector Muzzle = V.Flak->GetComponentTransform().TransformPosition(FVector(480.f, 0.f, 300.f));
	// la granata scoppia vicino alla nave: piu' e' lontana, piu' sbaglia
	const float D = To.Size();
	const FVector Burst = Tgt + FMath::VRand() * FMath::FRandRange(0.f, CapTgt >= 0 ? 600.f : 350.f + D * 0.035f);
	if (FX)
	{
		FX->Flash(Muzzle, FLinearColor(1.f, 0.7f, 0.3f), 10.f, 1200.f, 0.1f);
		FX->Smoke(Muzzle, 1, 160.f, FLinearColor(0.2f, 0.2f, 0.2f), 1.5f, 40.f);
		FEyeParticle Pc;
		Pc.Pos = Burst;
		Pc.Size = FVector(420.f);
		Pc.Life = Pc.MaxLife = 0.16f;
		Pc.Gravity = 0.f;
		Pc.Color = FLinearColor(1.f, 0.75f, 0.35f);
		Pc.Emissive = 60.f;
		Pc.Flags = EyeFX::Grow | EyeFX::Fade;
		FX->Spawn(Pc, true);
		FX->Smoke(Burst, 2, 520.f, FLinearColor(0.04f, 0.04f, 0.04f), 5.f, 0.f);
	}
	if (Sfx) { Sfx->Play(TEXT("flak"), Burst, 0.8f, FMath::FRandRange(0.85f, 1.15f), 20000.f); }
	if (CapTgt >= 0 && SkyW) { SkyW->OnExplosion(Burst, 200.f); }   // (Manu) granata piccola: l'incrociatore la regge   // (Claude di Manu) le granate sullo scafo dell'incrociatore lo bucano
	else if (FVector::Dist(Burst, Tgt) < 700.f)
	{
		// (Claude di Manu) piu' forte di prima: atterrare in una citta' nemica senza prima rompere le contraeree e' difficile
		if (ShipTgt) { ShipTgt->TakeHit(Burst, 30.f, 220.f, this); }
		else if (WS) { WS->TakeHit(13.f, Burst); }
		else if (GunV)
		{
			FHitResult GH;
			GH.ImpactPoint = GH.Location = Burst;
			GunV->TakeDamage(110.f, FPointDamageEvent(110.f, GH, (Tgt - Burst).GetSafeNormal(), nullptr), nullptr, this);
		}
		else if (HB && HB->IsShipOwner()) { HB->DamageShip(7.f, Burst); }
	}
}

// -EyeBarracksTest: la caserma piu' vicina alla capitale: in piedi, presa a colpi, distrutta, gli operai che la ricostruiscono
void AEyeWar::BarracksTest(float Dt, AEyeSurvivor* Me)
{
	BarrTestT += Dt;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || BarrTestT < 12.f) { return; }
	const int32 Fac = (int32)Me->GetFaction();
	auto Shot = [Fac](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("F%d_Barr_%s"), Fac, N), true, false); };
	auto Look = [Me](const FVector& At) { const FRotator R = (At - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	static float T0 = 0.f;
	auto Stand = [&](int32 p, float Dist, float Side)
	{
		const FPoint& Pt = L->Points[p];
		const float A = FMath::DegreesToRadians(Pt.BarracksYaw + Side);
		const FVector Feet = Pt.BarracksFeet() + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Dist + FVector(0.f, 0.f, 30.f);
		Me->Teleport(Feet);
		Look(Pt.BarracksFeet() + FVector(0.f, 0.f, 450.f));
	};
	if (BarrTestStep == 0)
	{
		if (APlayerController* TPC = Cast<APlayerController>(Me->GetController())) { TPC->DisableInput(TPC); TPC->ConsoleCommand(TEXT("r.MotionBlurQuality 0")); }   // le prove: niente mouse e tastiera
		Me->bGodMode = true;   // (i predoni attorno al forte lo uccidevano: la citta' smetteva di essere viva)
		// una caserma di un'altra fazione (cosi' si puo' colpire)
		const FVector From = Me->GetActorLocation();
		float Best = 1e18f;
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			if (PointOwner(this, p) == Fac || BarracksHP(this, p) <= 0 || !EyeConquest::HasFlak(*L, p)) { continue; }   // (con la contraerea: si prova anche quella)
			const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), From);
			if (D < Best) { Best = D; BarrTestPoint = p; }
		}
		if (BarrTestPoint < 0) { UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: nessuna caserma nemica")); FGenericPlatformMisc::RequestExit(false); return; }
		Stand(BarrTestPoint, 2250.f, 45.f);
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: caserma %s dei %s (punto %d)"), *L->Points[BarrTestPoint].Name, SideName(PointOwner(this, BarrTestPoint)), BarrTestPoint);
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 1 && BarrTestT - T0 > 8.f) { Stand(BarrTestPoint, 2250.f, 45.f); Shot(TEXT("0intera")); T0 = BarrTestT; ++BarrTestStep; }
	else if (BarrTestStep == 2 && BarrTestT - T0 > 1.f)
	{
		// a colpi: il giocatore spara davvero al muro (il raggio la deve trovare)
		const FPoint& Pt = L->Points[BarrTestPoint];
		FVector Hit; int32 Pp = -1;
		const FVector Eye = Me->GetEye();
		const bool bRay = RayBarracks(Eye, (Pt.BarracksFeet() + FVector(0, 0, 300.f) - Eye).GetSafeNormal(), 10000.f, Hit, Pp, Fac);
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: il raggio la trova %d (punto %d)"), bRay ? 1 : 0, Pp);
		for (int32 k = 0; k < 30 && bRay; ++k) { HitBarracks(this, Pp, 60.f, Hit + FMath::VRand() * 200.f, Fac); }
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: con lo scudo acceso la vita resta %d"), BarracksHP(this, BarrTestPoint));
		// (Claude di Manu) il generatore: a colpi (il raggio lo deve trovare), poi spento del tutto
		FVector GHit; int32 Gp = -1;
		const FVector GAt = GeneratorFeet(BarrTestPoint) + FVector(0, 0, 250.f);
		const bool bGRay = RayBarracks(Eye, (GAt - Eye).GetSafeNormal(), 10000.f, GHit, Gp, Fac);
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: il raggio trova il generatore %d (punto %d, segno %d)"), bGRay ? 1 : 0, Gp & ~GenBit, (Gp & GenBit) ? 1 : 0);
		for (int32 k = 0; k < 10 && bGRay; ++k) { HitBarracks(this, Gp, 60.f, GHit, Fac); }
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: generatore %d dopo 10 colpi"), EyeConquest::GeneratorHP(this, BarrTestPoint));
		// (Claude di Simo) col modello: colpi alla contraerea da ogni lato e chi entra nei muri viene spinto fuori
		{
			int32 FHit = 0, Solid = 0, Door = 0;
			const FVector FAt = FlakFeet(BarrTestPoint) + FVector(0.f, 0.f, 280.f);
			for (int32 k = 0; k < 12; ++k)
			{
				const FVector D = FRotator(0.f, k * 30.f, 0.f).Vector();
				FVector H2; int32 P2 = -1;
				if (RayBarracks(FAt - D * 900.f, D, 1500.f, H2, P2, Fac) && (P2 & FlakBit)) { ++FHit; }
			}
			const float Sc = ScaleOf(*L, Pt);
			for (int32 k = 0; k < 4; ++k)
			{
				FVector C = Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw + 45.f + k * 90.f, 0.f).Vector() * 780.f * Sc + FVector(0.f, 0.f, 250.f);
				if (PushBarracks(C, 60.f)) { ++Solid; }
			}
			for (int32 k = 0; k < 6; ++k)
			{
				FVector C = Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).Vector() * (850.f - k * 150.f) * Sc + FVector(0.f, 0.f, 220.f);
				if (!PushBarracks(C, 45.f)) { ++Door; }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: contraerea colpita %d/12, angoli solidi %d/4, porta libera %d/6, modelli %d"), FHit, Solid, Door, BarracksVis[BarrTestPoint].Look->Has(FEyeBarracksLook::House) ? 1 : 0);
		}
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 3 && BarrTestT - T0 > 1.f)
	{
		Shot(TEXT("0bscudo"));
		if (FEyeNetConquest* GS = BarrState(this); GS && !EyeNet::IsClient(this)) { DamageGenerator(*GS, BarrTestPoint, 1e6f, -1); }
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: generatore spento (%d), scudo giu'"), EyeConquest::GeneratorHP(this, BarrTestPoint));
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 4 && BarrTestT - T0 > 2.f)
	{
		Shot(TEXT("0cgeneratore"));
		if (!EyeNet::IsClient(this)) { ServerBarracksBlast(L->Points[BarrTestPoint].BarracksFeet() + FVector(500.f, 0.f, 300.f), 600.f, 300.f); }
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: vita %d dopo spari ed esplosione"), BarracksHP(this, BarrTestPoint));
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 5 && BarrTestT - T0 > 3.f) { Shot(TEXT("1ferita")); T0 = BarrTestT; ++BarrTestStep; }
	else if (BarrTestStep == 6)
	{
		if (!EyeNet::IsClient(this)) { ServerBarracksBlast(L->Points[BarrTestPoint].BarracksFeet() + FVector(0.f, 0.f, 300.f), 1200.f, 2000.f); }
		if (BarracksHP(this, BarrTestPoint) <= 0) { UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: distrutta")); T0 = BarrTestT; ++BarrTestStep; }
	}
	else if (BarrTestStep == 7 && BarrTestT - T0 > 0.4f && BarrTestT - T0 < 0.6f) { Shot(TEXT("2crollo")); }
	else if (BarrTestStep == 7 && BarrTestT - T0 > 6.f)
	{
		Stand(BarrTestPoint, 2250.f, 45.f);
		Shot(TEXT("3rovine"));
		// gli operai della mia fazione, e due squadre per difenderli
		if (!EyeNet::IsClient(this))
		{
			if (AEyeHorde* H = AEyeHorde::Get(this))
			{
				const FPoint& Pt = L->Points[BarrTestPoint];
				H->SendWorkers(Pt.City, Fac, BarrTestPoint, 8, Pt.BarracksDoor() + FVector(0.f, 1500.f, 0.f), true);
				H->DropIn(Pt.City, Fac, 24, 0, Pt.BarracksFeet() + FVector(2500.f, 0.f, 0.f), nullptr);
			}
		}
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 8)
	{
		// la prova: ogni 4 s una pulizia (esplosioni sui nemici attorno al cantiere, non sui miei)
		static float ClearT = 0.f;
		if (!EyeNet::IsClient(this) && BarrTestT - ClearT > 4.f)
		{
			ClearT = BarrTestT;
			if (AEyeHorde* H = AEyeHorde::Get(this))
			{
				const FVector Ctr = L->Points[BarrTestPoint].BarracksFeet();
				for (int32 s = 0; s < Sides; ++s)
				{
					if (s == Fac) { continue; }
					for (int32 k = 0; k < 14; ++k)
					{
						FVector U;
						if (H->NearestUnit(Ctr + FMath::VRand() * FVector(3000.f, 3000.f, 0.f), s, U) && FVector::Dist2D(U, Ctr) < 7000.f && FVector::Dist2D(U, Ctr) > 300.f) { H->ServerHit(-1, 400.f, U, true, 150.f); }
					}
				}
			}
			Stand(BarrTestPoint, 2250.f, 45.f);
		}
		const FEyeNetFront* F = EyeConquest::Front(this, BarrTestPoint);
		static float LogT = 0.f;
		if (BarrTestT - LogT > 2.f) { LogT = BarrTestT; UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: cantiere %d%% (operai %d/%d/%d/%d)"), F ? F->Progress : -1, F ? F->Count0 : 0, F ? F->Count1 : 0, F ? F->Count2 : 0, F ? F->Count3 : 0); }
		if (F && F->Progress >= 30 && F->Progress < 70) { static float SeenT = -1.f; if (SeenT < 0.f) { SeenT = BarrTestT; Stand(BarrTestPoint, 2250.f, 45.f); } if (BarrTestT - SeenT > 0.6f) { Shot(TEXT("4cantiere")); T0 = BarrTestT; ++BarrTestStep; } }
		else if (F && F->Progress >= 70) { Shot(TEXT("4cantiere")); T0 = BarrTestT; ++BarrTestStep; }
		else if (BarrTestT - T0 > 90.f) { UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: il cantiere non va avanti")); Shot(TEXT("4fermo")); FGenericPlatformMisc::RequestExit(false); }
	}
	else if (BarrTestStep == 9 && BarracksHP(this, BarrTestPoint) > 0 && BarrTestT - T0 > 1.f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeBarracksTest: rifatta, ora e' dei %s"), SideName(PointOwner(this, BarrTestPoint)));
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 10 && BarrTestT - T0 > 2.f) { Stand(BarrTestPoint, 2250.f, 45.f); T0 = BarrTestT; ++BarrTestStep; }
	else if (BarrTestStep == 11 && BarrTestT - T0 > 1.f) { Shot(TEXT("5nuova")); T0 = BarrTestT; ++BarrTestStep; }
	else if (BarrTestStep >= 12 && BarrTestStep <= 15 && BarrTestT - T0 > 2.f)
	{
		// gli stili delle quattro fazioni, sulla stessa caserma (da davanti, la porta)
		const int32 Style = BarrTestStep - 12;
		if (GStyleTest != Style) { GStyleTest = Style; Stand(BarrTestPoint, 2250.f, 45.f); T0 = BarrTestT - 1.f; return; }
		Shot(*FString::Printf(TEXT("6stile_%d"), Style));
		T0 = BarrTestT;
		++BarrTestStep;
	}
	else if (BarrTestStep == 16 && BarrTestT - T0 > 1.f)
	{
		// (Claude di Manu) le difese da vicino: il generatore (a destra) e la contraerea (a sinistra), la cupola dello scudo
		GStyleTest = -1;
		const FPoint& Pt = L->Points[BarrTestPoint];
		const FVector Fw = FRotator(0.f, Pt.BarracksYaw, 0.f).Vector();
		Me->Teleport(Pt.BarracksFeet() + Fw * 4200.f + FVector(0.f, 0.f, 60.f));
		Look(Pt.BarracksFeet() + FVector(0.f, 0.f, 500.f));
		T0 = BarrTestT; ++BarrTestStep;
	}
	else if (BarrTestStep == 17 && BarrTestT - T0 > 2.f) { Shot(TEXT("7difese")); T0 = BarrTestT; ++BarrTestStep; }
	else if (BarrTestStep == 18 && BarrTestT - T0 > 1.f) { FGenericPlatformMisc::RequestExit(false); }
}

// (Claude di Simo) -EyeCasermeTest (circa 40 s, va con -RenderOffscreen): la caserma nemica di quartiere piu' vicina con lo stile delle
// tre fazioni, fotografata da una telecamera (insieme, contraerea, generatore); poi ferita (cadono i pezzi) e distrutta.
void AEyeWar::LookTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static TWeakObjectPtr<ACameraActor> Cam;
	const float Was = T;
	T += Dt;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || T < 8.f) { return; }
	auto At = [&](float S) { return Was < S && T >= S; };
	if (BarrTestPoint < 0)
	{
		Me->bGodMode = true;
		float Best = 1e18f;
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			if (PointOwner(this, p) == (int32)Me->GetFaction() || BarracksHP(this, p) <= 0 || L->Points[p].Kind != EPointKind::District || !EyeConquest::HasFlak(*L, p)) { continue; }
			const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), Me->GetActorLocation());
			if (D < Best) { Best = D; BarrTestPoint = p; }
		}
		if (BarrTestPoint < 0) { UE_LOG(LogTemp, Display, TEXT("EyeCasermeTest: nessuna caserma")); FGenericPlatformMisc::RequestExit(false); return; }
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
	}
	const FPoint& Pt = L->Points[BarrTestPoint];
	const FTransform X(FRotator(0.f, Pt.BarracksYaw, 0.f), Pt.BarracksFeet());
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !Cam.IsValid()) { return; }
	if (At(8.f + 0.01f) || FMath::Fmod(T, 2.f) < Dt) { Me->Teleport(X.TransformPosition(FVector(1500.f, 900.f, 60.f))); }
	const TCHAR* Names[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
	FVector From(2500.f, -1500.f, 1150.f), To(0.f, 0.f, 520.f);
	const float T1 = 14.f, Step = 5.f, T2 = T1 + Step * 3.f;
	for (int32 s = 0; s < 3; ++s)
	{
		const float A = T1 + s * Step;
		if (T < A || T >= A + Step) { continue; }
		GStyleTest = s;
		if (T > A + 2.4f && T <= A + 3.7f) { From = FVector(900.f, -1900.f, 420.f); To = FVector(-150.f, -1350.f, 260.f); }
		else if (T > A + 3.7f) { From = FVector(700.f, 1900.f, 420.f); To = FVector(-150.f, 1350.f, 260.f); }
		if (At(A + 2.2f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_1"), Names[s]), false, false); }
		if (At(A + 3.5f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_2contraerea"), Names[s]), false, false); }
		if (At(A + 4.8f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_3generatore"), Names[s]), false, false); }
	}
	FEyeNetConquest* S = BarrState(this);
	FBarracksVis* V = BarracksVis.Find(BarrTestPoint);
	if (S && V && V->Look && T >= T2)
	{
		static int32 St = 0;
		const float B = T2 + St * 7.f;
		GStyleTest = St;
		auto Alive = [&]() { return EyeRobot::Alive(V->Look->Set[FEyeBarracksLook::House]); };
		if (At(B + 0.8f)) { DamageGenerator(*S, BarrTestPoint, 1e6f, -1); V->Look->LastHit = X.TransformPosition(FVector(600.f, -600.f, 700.f)); }
		if (At(B + 1.f)) { DamageBarracks(*S, BarrTestPoint, Pt.BarracksMaxHP() * 0.45f, -1); }
		if (At(B + 1.7f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_4ferita"), Names[St]), false, false); }
		if (At(B + 3.8f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_5ferita"), Names[St]), false, false); UE_LOG(LogTemp, Display, TEXT("EyeCasermeTest: %s vita %d, pezzi in piedi %d di %d"), Names[St], BarracksHP(this, BarrTestPoint), Alive(), V->Look->Set[FEyeBarracksLook::House].Parts.Num()); }
		if (At(B + 4.f)) { DamageBarracks(*S, BarrTestPoint, 1e6f, -1); }
		if (At(B + 6.2f))
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCaserme_%s_6rovine"), Names[St]), false, false);
			UE_LOG(LogTemp, Display, TEXT("EyeCasermeTest: %s distrutta, pezzi in piedi %d, cubetti nascosti %d"), Names[St], Alive(), V->Mesh->bGhost ? 1 : 0);
		}
		if (At(B + 6.6f))
		{
			// rifatta: deve tornare intera
			S->Barracks[BarrTestPoint] = 100; S->Generators[BarrTestPoint] = 100; S->Flaks[BarrTestPoint] = 100;
			BarracksHPF.Remove(BarrTestPoint); GenHPF.Remove(BarrTestPoint);
			if (++St >= 3) { FGenericPlatformMisc::RequestExit(false); }
		}
	}
	Cam->SetActorLocationAndRotation(X.TransformPosition(From), (X.TransformPosition(To) - X.TransformPosition(From)).Rotation());
	if (PC->GetViewTarget() != Cam.Get()) { PC->SetViewTarget(Cam.Get()); }
}
