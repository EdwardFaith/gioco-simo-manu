// EYE IN THE SKY - (Claude di Manu) IL PROGETTO DELLE CASERME: edifici veri, fatti coi blocchi del mondo.
//
// Prima la caserma era un modello posato sulla strada: non ci si entrava, e perdeva pezzi solo per finta. Ora la scrive il
// generatore (in fondo a GenerateColumn), come i palazzi: ci si cammina dentro, si rompe blocco per blocco dove la colpisci,
// quello che resta appeso cade, e in rete viaggia con gli stessi pacchetti dei blocchi.
//
// Qui c'e' solo il progetto, uguale su tutti i computer e senza stato del mondo (si puo' chiamare da qualsiasi thread):
//  - Plan(stile, misura): i blocchi di una caserma, il pavimento, i mobili, le luci. Quattro stili (Seguaci, Fedeli, Fnord,
//    predoni) e quattro misure (forte, quartiere, palazzo del governo, palazzo piccolo);
//  - Sites: dove sta la caserma di ogni punto della guerra;
//  - StateOf / SetState: di che stile e' adesso, e se e' rasa al suolo (resta il pavimento: il rettangolo da conquistare).
//
// Coordinate del progetto: in voxel, lo zero e' il centro della caserma, la porta guarda verso +X, z = 0 e' il primo blocco
// sopra il pavimento.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

namespace EyeTerra { struct FStamp; }
namespace EyeConquest { enum class EPointKind : uint8; }

namespace EyeBase
{
	/** I mobili: SM_ARR_<R|O|V|P>_<nome> (Tools/arredi_blender.py). Il davanti guarda verso +X, l'origine e' a terra in mezzo.
	 *  Da Eggs in poi (Tools/dentro_caserme_blender.py) sono di una fazione sola: il nido dei Fnord, la sala di preghiera dei Fedeli,
	 *  l'officina dei Seguaci. */
	enum EProp : uint8
	{
		Bunk = 0, Locker, Table, Rack, Shelf, MapTable, Console, Desk, Throne, MedBed, Cabinet, Kitchen, Barrel, Crates, Banner,
		Chandelier, LampPost, Idol, Sofa,
		Eggs, Queen, Cocoon, Nest,                  // V: uova, l'uovo gigante, il bozzolo appeso, il nido
		Altar, Pew, Candles, Font, Censer,          // O: altare, panca, candelabro, fonte, incensiere appeso
		Bench, Cradle, Welder, Engine, Charger,     // R: banco, robot smontato, braccio che salda, motore appeso, nicchia di ricarica
		Sleep,   // (costruzioni) dove dorme chi sta in caserma, in piedi contro il muro: culla di ricarica, nicchia, alveare (SM_MOB_*, Tools/mobili_blender.py)
		NumProps
	};
	EYEINTHESKY_API const TCHAR* PropName(uint8 Kind);
	/** Mezza larghezza (x, y) e altezza del mobile, in voxel. */
	EYEINTHESKY_API FVector3f PropSize(uint8 Kind);

	struct FProp
	{
		uint8 Kind = 0;
		FVector3f At = FVector3f::ZeroVector;   // a terra (lampadari e stendardi: dove sono appesi)
		float Yaw = 0.f;
	};

	enum ESize : uint8 { SmallFort = 0, Quarter, Palace, SmallPalace, NumSizes };

	struct FPlan
	{
		int32 Half = 0;      // mezza larghezza dei muri
		int32 Box = 0;       // mezza larghezza di tutto (contrafforti, torri): i blocchi stanno in -Box..Box-1
		int32 Top = 0;       // quanti strati in alto
		int32 Floors = 2;
		int32 HallHalf = 0;  // la sala: mezza larghezza, da dove a dove (x)
		int32 HallX0 = 0, HallX1 = 0;
		TArray<uint8> Cells; // [x+Box + (y+Box)*W + z*W*W]
		TArray<uint8> Pad;   // il pavimento [x+Box + (y+Box)*W]
		TArray<int32> Solid; // gli indici dei blocchi pieni, dal basso in alto (l'ordine degli operai)
		TArray<FProp> Props;
		TArray<FVector3f> Lights;
		TArray<FVector3f> Flak;   // le quattro torrette sul tetto: il centro, coi piedi sul piano
		FORCEINLINE int32 W() const { return Box * 2; }
		FORCEINLINE bool In(int32 X, int32 Y, int32 Z) const { return X >= -Box && X < Box && Y >= -Box && Y < Box && Z >= 0 && Z < Top; }
		FORCEINLINE int32 Id(int32 X, int32 Y, int32 Z) const { return (X + Box) + (Y + Box) * W() + Z * W() * W(); }
		FORCEINLINE uint8 Get(int32 X, int32 Y, int32 Z) const { return In(X, Y, Z) ? Cells[Id(X, Y, Z)] : 0; }
		FORCEINLINE FIntVector Cell(int32 I) const { return FIntVector(I % W() - Box, (I / W()) % W() - Box, I / (W() * W())); }
	};
	EYEINTHESKY_API const FPlan& Plan(int32 Style, int32 Size);
	/** (mentre si fa il progetto) Sceglie i quattro posti delle torrette e, dove il tetto non regge, ci costruisce una piattaforma con le gambe. */
	void PlaceTurrets(FPlan& P, int32 Style, int32 Size, uint8 Floor, uint8 Leg);

	/** Dove sta la caserma di un punto della guerra (stesso indice di EyeConquest::FLayout::Points). */
	struct FSite
	{
		FIntPoint At = FIntPoint::ZeroValue;
		int32 Ground = 0;
		uint8 Size = Quarter;
		uint8 Turn = 0;      // quarti di giro: 0 la porta verso +X, 1 +Y, 2 -X
		uint8 Start = 3;     // chi la tiene all'inizio della guerra
		FORCEINLINE FIntPoint ToLocal(int32 X, int32 Y) const
		{
			const int32 Dx = X - At.X, Dy = Y - At.Y;
			return Turn == 0 ? FIntPoint(Dx, Dy) : (Turn == 1 ? FIntPoint(Dy, -1 - Dx) : FIntPoint(-1 - Dx, -1 - Dy));
		}
		FORCEINLINE FIntVector ToWorld(const FIntVector& L) const
		{
			return Turn == 0 ? FIntVector(At.X + L.X, At.Y + L.Y, Ground + L.Z) : (Turn == 1 ? FIntVector(At.X - 1 - L.Y, At.Y + L.X, Ground + L.Z) : FIntVector(At.X - 1 - L.X, At.Y - 1 - L.Y, Ground + L.Z));
		}
		/** Un punto del progetto (voxel, anche a meta') nel mondo (uu). */
		FVector ToWorldPos(const FVector3f& L) const
		{
			const FVector2f D = Turn == 0 ? FVector2f(L.X, L.Y) : (Turn == 1 ? FVector2f(-L.Y, L.X) : FVector2f(-L.X, -L.Y));
			return FVector(At.X + D.X, At.Y + D.Y, Ground + L.Z) * EyeTerra::VoxelSize;
		}
		float Yaw() const { return Turn * 90.f; }
	};
	EYEINTHESKY_API const TArray<FSite>& Sites(const EyeTerra::FGenerator& Gen);
	/** La caserma il cui rettangolo comprende questo voxel (-1 nessuna). Extra: quanto piu' largo (voxel). */
	EYEINTHESKY_API int32 PointAt(const EyeTerra::FGenerator& Gen, int32 X, int32 Y, int32 Extra = 0);

	/** Com'e' adesso la caserma del punto: lo stile (0..3) e se e' rasa al suolo. */
	struct FState { uint8 Style = 3; bool bRazed = false; };
	EYEINTHESKY_API FState StateOf(const FSite& S, int32 Point);
	EYEINTHESKY_API void SetState(int32 Point, const FState& St);
	/** Un mondo nuovo: tutte come all'inizio della guerra. */
	EYEINTHESKY_API void Reset();
	/** Cresce a ogni SetState: chi generava una colonna intanto la deve ricontrollare. */
	EYEINTHESKY_API uint32 Serial();

	/** Il blocco che ci va in quel voxel (dentro il rettangolo, z da Ground - 1 in su). */
	EYEINTHESKY_API uint8 Want(const FSite& S, const FPlan& P, bool bRazed, int32 X, int32 Y, int32 Z);
	/** Scrive le caserme che toccano la colonna (dal generatore). */
	void Stamp(EyeTerra::FStamp& St, int32 X0, int32 Y0, const EyeTerra::FGenerator& Gen);

	/** Dove stanno il generatore e la contraerea rispetto al centro (di lato, cm) e quanto e' grande lo scudo (x = y, z). */
	EYEINTHESKY_API float SideOf(int32 Size);
	EYEINTHESKY_API FVector2D ShieldOf(int32 Size);
	/** La misura della caserma di un punto, in una citta' larga cosi' (voxel). */
	EYEINTHESKY_API int32 SizeFor(EyeConquest::EPointKind Kind, float CityRadius);
	/** Mezzo lato del rettangolo da conquistare (cm). */
	EYEINTHESKY_API float RectOf(int32 Size);
}
