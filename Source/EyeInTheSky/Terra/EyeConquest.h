// EYE IN THE SKY - LA GUERRA GALATTICA (Claude di Manu): LA MAPPA DELLA CONQUISTA.
//
// La galassia sono i 15 pianeti del sistema dell'Occhio (EyeTerra::SystemCount). Ogni pianeta ha le sue CITTA' ENORMI
// (FGenerator::WarCities, quante dipende dal pianeta). Ogni citta' ha i suoi PUNTI:
//  - il PALAZZO DEL GOVERNO, nella piazza in mezzo: chi lo tiene governa la citta';
//  - i QUARTIERI, agli incroci delle strade attorno al centro;
//  - i FORTI DI CINTURA, fuori dalle case (le vecchie basi tipo PlanetSide, EPlace::WarBase).
// Prendi TUTTI i punti di una citta' = la citta' e' tua; tutte le citta' di un pianeta = il pianeta e' tuo.
// All'inizio ogni fazione tiene tutto il suo pianeta-casa (Terra i Seguaci, Corona i Fedeli, Ossario gli Fnord);
// le citta' degli altri 12 pianeti sono dei PREDONI (parte 3) e vanno colonizzate.
//
// Qui c'e' solo la FORMA della guerra (uguale su tutti i computer, dal seme del mondo) e le domande sullo stato
// (chi tiene cosa: AEyeNetState::Conquest, deciso da chi ospita in Terra/EyeWar).
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

struct FEyeNetFront;

namespace EyeConquest
{
	/** Le parti della guerra: 0..2 le fazioni (EyeFaction), 3 i predoni (chi tiene le citta' non colonizzate). */
	constexpr int32 Neutral = 3;
	constexpr int32 Sides = 4;

	enum class EPointKind : uint8 { Government, District, Fort };

	/** (Claude di Manu) Quello che una citta' da' a chi la tiene (Terra/EyeRisiko.cpp). */
	enum class EBonus : uint8 { None, Capital, Factory, Hangar, Radar, Hospital, Mine, Cannon };
	/** Il potere di un pianeta tenuto per intero. */
	enum EPower : int32 { Levy = 0, Shields, Fleet, Treasure };
	inline int32 PlanetPower(int32 Planet) { return Planet % 4; }

	struct FPoint
	{
		int32 City = 0;
		EPointKind Kind = EPointKind::District;
		FIntPoint Center = FIntPoint::ZeroValue;   // voxel
		int32 Ground = 0;                          // voxel
		FString Name;
		TCHAR Letter = TEXT('A');
		/** Il piede della bandiera (mondo). */
		FVector Feet() const;
		/** La cima dell'asta (mondo). */
		FVector FlagTop() const;
		/** Quanto e' larga la zona della bandiera (uu): chi c'e' dentro conta per la conquista. */
		float ZoneRadius() const { return Kind == EPointKind::Government ? 1700.f : (Kind == EPointKind::Fort ? 1300.f : 1400.f); }
		// (Manu) LA CASERMA del punto (Terra/EyeBarracks.cpp): genera le truppe di chi la tiene, si distrugge, gli operai la rifanno
		/** Il centro della caserma (voxel: un angolo di voxel, la caserma e' larga un numero pari di blocchi). */
		FIntPoint Barracks = FIntPoint::ZeroValue;
		/** Dove guarda la porta (gradi): verso la strada. */
		float BarracksYaw = 0.f;
		/** (Claude di Manu) Mezzo lato del rettangolo da conquistare (cm): Terra/EyeBarracksPlan.h. */
		float Half = 1075.f;
		/** Questo punto del mondo sta dentro il rettangolo (muri compresi, a qualsiasi piano)? */
		bool Contains(const FVector& At) const;
		/** Il centro della caserma al suolo (mondo). */
		FVector BarracksFeet() const;
		/** Davanti alla porta, dove escono le truppe (mondo). */
		FVector BarracksDoor() const;
		/** Quanto regge (danno: spari, esplosioni, truppe). */
		float BarracksMaxHP() const { return Kind == EPointKind::Government ? 5200.f : (Kind == EPointKind::Fort ? 4200.f : 3200.f); }
	};

	struct FCityInfo
	{
		int32 Planet = 0;
		EyeTerra::FCity City;
		FString Name;
		int32 FirstPoint = 0;
		int32 NumPoints = 0;
		/** Di chi e' all'inizio della guerra. */
		int32 StartOwner = Neutral;
		/** Il centro (mondo, al livello delle strade). */
		FVector Center() const;
		/** (Claude di Manu) Il piede del nucleo, sul bordo della citta' (mondo). */
		FVector CoreFeet() const;
		/** Il raggio delle case (uu). */
		float Radius() const { return City.Radius * EyeTerra::VoxelSize; }
		/** Fin dove arriva la battaglia (uu): case, forti, campi attorno. */
		float BattleRadius() const { return (City.Radius + 420.f) * EyeTerra::VoxelSize; }
		// (Claude di Manu) IL CORRIDOIO: le citta' "accanto"
		/** Le STRADE: le citta' vicine dello stesso pianeta (grafo dei vicini relativi: nessuna citta' in mezzo). */
		TArray<int32> Roads;
		/** I PONTI ORBITALI (solo le citta' di sbarco): le citta' di sbarco dei pianeti vicini d'orbita. */
		TArray<int32> Sky;
		/** CITTA' DI SBARCO: poca contraerea, collegata ai pianeti vicini (1-2 per pianeta, le piu' piccole). */
		bool bLanding = false;
		/** (Claude di Manu) il bonus di questa citta'. */
		EBonus Bonus = EBonus::None;
	};

	struct FLayout
	{
		TArray<FCityInfo> Cities;
		TArray<FPoint> Points;
		/** Le citta' di ogni pianeta: PlanetCities[p] = indici in Cities. */
		TArray<TArray<int32>> PlanetCities;
	};

	/** La forma della guerra (calcolata una volta per seme, sul primo che la chiede). */
	EYEINTHESKY_API const FLayout& Layout(const EyeTerra::FGenerator& Gen);
	/** Quella del mondo in gioco (nullptr se il mondo non c'e' ancora). */
	EYEINTHESKY_API const FLayout* Get(const UObject* Ctx);

	// --- lo stato (AEyeNetState::Conquest): valgono su tutti i computer ---
	/** La guerra e' partita (c'e' lo stato)? */
	EYEINTHESKY_API bool IsRunning(const UObject* Ctx);
	EYEINTHESKY_API int32 PointOwner(const UObject* Ctx, int32 Point);
	/** (Manu) La vita della caserma del punto, 0..100 (0 = distrutta: rovine o cantiere). */
	EYEINTHESKY_API int32 BarracksHP(const UObject* Ctx, int32 Point);
	/** (Claude di Manu) Lo scudo della caserma, 0..100 (0 = giu': la caserma si puo' rompere), e quanto l'hanno ricaricato gli operai, 0..99. */
	EYEINTHESKY_API int32 ShieldHP(const UObject* Ctx, int32 Point);
	EYEINTHESKY_API int32 ShieldRepair(const UObject* Ctx, int32 Point);
	/** (Claude di Manu, per Simo) Il cuore della caserma, 0..100 (0 = rotto), e quanto l'hanno rifatto gli operai, 0..99. */
	EYEINTHESKY_API int32 HeartHP(const UObject* Ctx, int32 Point);
	EYEINTHESKY_API int32 HeartRepair(const UObject* Ctx, int32 Point);
	/** (Claude di Manu) IL NUCLEO DELLA CITTA' (Terra/EyeCityShield.cpp): la vita 0..100 (0 = rotto), quanto l'hanno rifatto gli operai 0..99,
	 *  e se lo scudo della citta' e' acceso. */
	EYEINTHESKY_API int32 CoreHP(const UObject* Ctx, int32 City);
	EYEINTHESKY_API int32 CoreRepair(const UObject* Ctx, int32 City);
	EYEINTHESKY_API bool CityShield(const UObject* Ctx, int32 City);
	/** (regola di Manu) IL NUCLEO CE L'HANNO SOLO LE FAZIONI: le capitali e le citta' che conquistano. Quelle dei predoni hanno solo le caserme. */
	EYEINTHESKY_API bool HasCore(const UObject* Ctx, int32 City);
	/** (Claude di Manu) Quello che una fazione possiede nel sistema solare, e cosa le da' in battaglia (Terra/EyeHoldings.cpp). */
	struct EYEINTHESKY_API FHoldings
	{
		int32 Planets = 0, Cities = 0, Front = 0;   // pianeti interi, citta' governate, punti del fronte collegati
		bool bRaided = false;                       // le hanno rotto il nucleo della capitale: punti comando a meta'
		int32 Grant() const;                        // guerra infinita: i punti comando che arrivano a ogni giocatore ogni dieci minuti
		int32 PerMinute() const;                    // campagna: punti comando al minuto
		int32 MaxPoints(bool bFrontline) const;     // quanti se ne tengono da parte
		int32 Squads() const;                       // squadre (da 12) a ogni chiamata di rinforzi
		int32 Tanks() const;                        // carri a ogni chiamata
		int32 MaxReserve() const;                   // la riserva della fazione, e quanto cresce ogni dieci secondi (guerra infinita)
		int32 ReserveGrow() const;
	};
	EYEINTHESKY_API FHoldings Holdings(const UObject* Ctx, int32 Side, bool bFresh = false);
	/** Ogni quanto arrivano i punti comando in guerra infinita (secondi), e fra quanto i prossimi (uguale per tutti: viene dall'orologio della guerra). */
	constexpr float GrantEvery = 600.f;
	EYEINTHESKY_API float NextGrant(const UObject* Ctx);
	/** La caserma e' protetta (dal suo generatore o dallo scudo della citta')? Il palazzo sempre: ci si alza la bandiera. */
	EYEINTHESKY_API bool IsShielded(const UObject* Ctx, int32 Point);
	/** Chi tiene la citta': la parte che ha tutti i punti; -1 se e' divisa (contesa). */
	EYEINTHESKY_API int32 CityOwner(const UObject* Ctx, int32 City);
	/** Chi governa (chi tiene il palazzo del governo; se non c'e', chi ha piu' punti). */
	EYEINTHESKY_API int32 CityGovernor(const UObject* Ctx, int32 City);
	/** Quanti punti della citta' tiene ogni parte. */
	EYEINTHESKY_API void CityShares(const UObject* Ctx, int32 City, int32 Out[Sides]);
	/** Chi tiene il pianeta: la parte che ha tutte le citta'; -1 se e' conteso. */
	EYEINTHESKY_API int32 PlanetOwner(const UObject* Ctx, int32 Planet);
	/** Quanti punti di ogni parte su un pianeta (Planet -1 = tutta la galassia). */
	EYEINTHESKY_API void PlanetShares(const UObject* Ctx, int32 Planet, int32 Out[Sides]);
	/** Le truppe di una parte in una citta'. */
	EYEINTHESKY_API int32 Garrison(const UObject* Ctx, int32 City, int32 Side);
	/** La citta' la cui battaglia comprende questo punto (mondo); -1 nessuna. */
	EYEINTHESKY_API int32 CityAt(const UObject* Ctx, const FVector& At, float Extra = 0.f);
	// --- (Claude di Manu) LA GUERRA A CORRIDOIO (decisa da Manu, nota 142) ---
	// Ogni zona del pianeta appartiene alla citta' piu' vicina. Una citta' e' AMICA se la tua parte ne tiene il palazzo
	// del governo (o tutti i punti). Gli AIUTI (ordini, rinforzi, carri, bombardamenti, operai, incrociatore) si chiamano
	// solo nelle zone amiche o in quelle ACCANTO a una amica (strada o ponte orbitale). Fuori: ci vai e conquisti a mano.
	// Le fazioni IA seguono la stessa regola per le offensive.
	/** La citta' e' amica della parte Side? */
	EYEINTHESKY_API bool IsFriendly(const UObject* Ctx, int32 City, int32 Side);
	/** Non amica, ma accanto a una amica (Side ci puo' mandare aiuti e offensive)? */
	EYEINTHESKY_API bool IsFrontier(const UObject* Ctx, int32 City, int32 Side);
	/** Amica o accanto: nel corridoio. */
	inline bool InCorridor(const UObject* Ctx, int32 City, int32 Side) { return IsFriendly(Ctx, City, Side) || IsFrontier(Ctx, City, Side); }
	/** Due citta' sono accanto (strada o ponte orbitale)? */
	EYEINTHESKY_API bool AreLinked(const FLayout& L, int32 A, int32 B);
	/** La zona (citta') di un punto del mondo: la citta' piu' vicina del pianeta; -1 nello spazio o senza citta'. */
	EYEINTHESKY_API int32 ZoneAt(const UObject* Ctx, const FVector& At);
	/** La distanza a terra fra due punti dello stesso pianeta (la mappa si avvolge). */
	EYEINTHESKY_API float WrapDist2D(const FVector& A, const FVector& B);
	/** Il passo (con l'avvolgimento) da A verso B sullo stesso pianeta: B' = A + WrapDelta(A, B). */
	EYEINTHESKY_API FVector WrapDelta(const FVector& A, const FVector& B);
	/** (Claude di Manu) IL FRONTE IN CAMPAGNA fra la citta' City e quella accanto Other (strada): dove sta (a terra Z = 0)
	 *  e la direzione da City verso Other. Le trincee di chi tiene City stanno dietro (-Dir), quelle dell'altro davanti. */
	EYEINTHESKY_API bool FrontAt(const FLayout& L, int32 City, int32 Other, FVector& OutAt, FVector& OutDir);
	/** Si possono chiamare aiuti qui? Se no, Why dice perche' (da mostrare al giocatore). */
	EYEINTHESKY_API bool CanCallHelp(const UObject* Ctx, const FVector& At, int32 Side, FString* Why = nullptr);

	/** (Claude di Manu) LA CONTRAEREA del punto: c'e'? (Nelle citta' di sbarco solo al palazzo del governo.) */
	EYEINTHESKY_API bool HasFlak(const FLayout& L, int32 Point);
	/** La sua vita 0..100 (0: distrutta, o la caserma e' in rovina, o non c'e'). */
	EYEINTHESKY_API int32 FlakHP(const UObject* Ctx, int32 Point);
	/** Quante contraeree in piedi nella citta' sparano alla parte Side (quelle delle altre parti). */
	EYEINTHESKY_API int32 FlakAgainst(const UObject* Ctx, int32 City, int32 Side);

	/** Il punto conteso (se lo e'): nullptr se tranquillo. */
	EYEINTHESKY_API const ::FEyeNetFront* Front(const UObject* Ctx, int32 Point);

	// --- (Claude di Manu) LA CONQUISTA A TURNI (Terra/EyeRisiko.cpp) ---
	EYEINTHESKY_API const TCHAR* BonusName(EBonus B);
	EYEINTHESKY_API const TCHAR* BonusText(EBonus B);
	EYEINTHESKY_API const TCHAR* PowerName(int32 Power);
	void AssignBonuses(FLayout& L);
	/** La fazione ha almeno una citta' (rifornita) con questo bonus / un pianeta intero con questo potere? */
	EYEINTHESKY_API bool HasBonus(const UObject* Ctx, int32 Side, EBonus B);
	EYEINTHESKY_API bool HasPower(const UObject* Ctx, int32 Side, int32 Power);
	/** La citta' e' tagliata fuori dai suoi (niente rinforzi ne' scudi)? */
	EYEINTHESKY_API bool IsCut(const UObject* Ctx, int32 City);
	EYEINTHESKY_API int32 WallsOf(const UObject* Ctx, int32 City);
	EYEINTHESKY_API int32 GoodsOf(const UObject* Ctx, int32 Side);

	/** La parte Side puo' prendere questo punto adesso (il palazzo solo con meta' delle altre caserme)? Lo scudo e' a parte. */
	EYEINTHESKY_API bool CanTake(const UObject* Ctx, int32 Point, int32 Side);
	/** A che fase dell'assedio e' la parte Side in questa citta' (0: la citta' e' sua) e quanto manca:
	 *  1 il nucleo (Done = quanto e' rotto, su 100); 2 le caserme, una per volta; 3 dentro il palazzo. Le caserme si possono prendere anche prima. */
	EYEINTHESKY_API int32 Siege(const UObject* Ctx, int32 City, int32 Side, int32& Done, int32& Total);
	EYEINTHESKY_API const TCHAR* PhaseName(int32 Phase);
	/** Il punto e' quello che serve adesso a chi assedia (lo usano le squadre e il segnalino del giocatore)? */
	EYEINTHESKY_API bool IsSiegeTarget(const UObject* Ctx, int32 City, int32 Side, int32 Point);

	/** Il nome e il colore di una parte. */
	EYEINTHESKY_API const TCHAR* SideName(int32 Side);
	EYEINTHESKY_API FLinearColor SideColor(int32 Side);
	/** Il pianeta-casa di una fazione (Terra, Corona, Ossario). */
	inline int32 HomePlanet(int32 Faction) { return Faction == 1 ? 3 : (Faction == 2 ? 8 : 0); }
	/** La distanza fra due pianeti nel sistema (per le rotte delle offensive): differenza delle orbite, in unita' di 1e8 uu. */
	EYEINTHESKY_API float OrbitGap(int32 A, int32 B);
}
