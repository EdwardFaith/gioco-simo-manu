// EYE IN THE SKY - (Claude delle costruzioni) GLI INCROCIATORI CHE DIVENTANO CITTA': il treno dei Seguaci, gli anelli dei Fedeli, l'insetto dei Fnord.
//
// Una nave e' fatta di CORPI che si muovono (i tronconi, gli anelli, le zampe...) e di PEZZI (i modelli) attaccati ai corpi. Ogni corpo ha due strade:
//  - il VOLO, un giro che si ripete (il treno ondeggia, le ruote girano, le ali battono);
//  - LA TRASFORMAZIONE, da 0 (arriva) a 1 (e' una citta' a terra). E' la stessa dei filmati scelti: la scrive Tools/incrociatori_citta/navi_dati.py.
// La posa dipende solo da due numeri (il giro del volo e quanto e' aperta), quindi tutti i giocatori vedono la stessa cosa senza mandare altro in rete.
// I dati: Content/Colossi/Nave_R.eye, Nave_O.eye, Nave_V.eye.
#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
namespace EyeTerra { struct FColumnSample; }

class AEyeVoxelWorld;
class UPointLightComponent;
namespace EyeCruiserTown
{
	struct FKey { float T; FVector3f P; FQuat4f Q; FVector3f S; };
	struct FTrack { int32 First = 0, Num = 0; };
	/** Un corpo. bAlone: una cosa piccola che si muove da sola (una casa che cresce, una penna): non ha un componente suo, e' una copia che si sposta. */
	struct FNode { int32 Parent = -1; bool bAlone = false; int32 Morph = 0, Fly = 0; };
	struct FPiece { int32 Name = 0, Node = 0; uint8 Mode = 0; float Speed = 0.f; FTransform X; };
	/** Una casa (o il palazzo, K = -1): i suoi blocchi li fa lo scultore delle citta'. First: il primo dei suoi pezzi. */
	struct FHouse { int32 Node = 0; uint8 Style = 0; int8 K = 0; FVector3f P; FQuat4f Q; float S = 1.f; int32 First = 0; };
	/** Dove e quando si alza la polvere. Kind: 0 terra, 1 vapore, 2 luce, 3 spore. */
	struct FDust { float T = 0.f; FVector P = FVector::ZeroVector; float R = 0.f; uint8 Kind = 0; };
	struct FShake { float T = 0.f, Force = 0.f; };
	/** Una luce degli interni, attaccata a un corpo. */
	struct FLamp { int32 Node = 0; FVector P = FVector::ZeroVector; FLinearColor Color = FLinearColor::White; float Force = 0.f; };

	/** I posti dentro la nave aperta. */
	enum class ESpot : uint8 { Helm, LiftDown, LiftUp, Barracks, Workshop, Core, Respawn, Door };
	/** P in cm dal centro della nave posata, Yaw dove si guarda (o si esce). */
	struct FPlace { ESpot Kind = ESpot::Door; FVector P = FVector::ZeroVector; float Yaw = 0.f; };

	struct FShip
	{
		TArray<FString> Names;
		TArray<FNode> Nodes;
		TArray<FTrack> Tracks;
		TArray<FKey> Keys;
		TArray<FPiece> Pieces;
		TArray<FHouse> Houses;
		TArray<FDust> Dust;
		TArray<FShake> Shakes;
		TArray<FLamp> Lamps;
		TArray<FPlace> Places;
		/** La nave in volo, messa cosi' rispetto al posto dove atterra, combacia col primo istante della trasformazione. */
		FTransform Arrive;
		/** In volo: il centro della nave, rispetto alla sua origine. */
		FVector Heart = FVector::ZeroVector;

		FTransform At(int32 Track, float T) const;
		/** Tutti i corpi, ognuno rispetto a chi lo porta. Phase 0..1 il giro del volo, T la trasformazione, W quanto conta la trasformazione (0 = solo volo).
		 *  bArrive: anche in volo, scritti rispetto al posto dove atterra (se no, con W = 0, rispetto all'origine della nave in volo). */
		void Pose(float Phase, float T, float W, TArray<FTransform>& Out, bool bArrive = false) const;
	};
	/** I dati di quella fazione (letti una volta); vuoto se mancano. */
	const FShip* Get(int32 Style);

	// --- A TERRA (Terra/EyeCruiserGround.cpp) ---
	/** Una nave atterrata. O: il blocco al centro della nave, sul primo strato d'aria (coordinate del mondo). Turn: quarti di giro.
	 *  bHull: ci sono i suoi blocchi. Senza, resta solo il suolo spianato (mentre si apre, e l'impronta dopo che e' ripartita). */
	struct FLanded
	{
		uint8 Style = 0, Turn = 0;
		bool bHull = false;
		FIntVector O = FIntVector::ZeroValue;
		bool operator==(const FLanded& B) const { return Style == B.Style && Turn == B.Turn && bHull == B.bHull && O == B.O; }
		/** Dove sta il centro della nave, e come e' girata. */
		FTransform Where() const { return FTransform(FRotator(0.f, 90.f * Turn, 0.f), FVector(O) * 50.0); }
	};
	/** Un posto della nave (il numero Index di quel tipo), gia' nel mondo e gia' girato: la poltrona in plancia, da dove escono soldati e mezzi, il cuore, le porte...
	 *  Falso se non c'e'. La nave dev'essere aperta (FEyeCapital::TownSite.bHull) perche' ci sia il pavimento. */
	bool CruiserSpot(const FLanded& L, ESpot Kind, int32 Index, FTransform& Out);
	int32 NumSpots(int32 Style, ESpot Kind);
	/** Le case (e il palazzo) sulla nave aperta: dove sta il pavimento, e che casa e' (-1 il palazzo). Falso se il numero non c'e'. */
	bool HouseAt(const FLanded& L, int32 Index, FTransform& Out, int32& K);
	void SetLanded(const TArray<FLanded>& In);
	void GetLanded(TArray<FLanded>& Out);
	/** Mette (o cambia) una nave atterrata e rifa' il mondo li', senza buchi: ogni computer lo fa per conto suo con gli stessi numeri. */
	void Land(AEyeVoxelWorld* W, const FLanded& S);
	/** Le navi da lasciar intravedere nella foschia lontana. Id: chi lo dice; Low: sotto questa quota (mondo) restano coperte. Radius 0: tolta. */
	void Beacon(int32 Id, const FVector& Center, float Radius, float Low);
	/** Le due piu' vicine, rispetto alla camera (xyz, raggio), e Low = quota bassa e forza di ognuna. */
	void Beacons(const FVector& Cam, FVector4* Two, FVector4& Low);
	/** Legge i dati delle tre navi in disparte, prima che servano (a leggerli sul momento il gioco si ferma mezzo secondo). */
	void Warm();
	/** Quanto ci mette ad aprirsi, in secondi (i filmati scelti). */
	float OpenTime(int32 Style);
	/** La sagoma della nave in volo, in cubi da Res cm attorno al suo centro (Heart): per i colpi. */
	bool HullCells(int32 Style, float Res, TArray<FIntVector>& Out);
	/** Quanto e' largo il cerchio spianato, e quanto e' largo il terreno che cambia (blocchi dal centro). */
	float Radius(int32 Style);
	float RedoRadius(int32 Style);
	/** Fin dove arrivano i suoi blocchi, anche quelli in alto (le ali degli angeli sporgono dal cerchio). */
	float Reach(int32 Style);
	/** Per il generatore: il suolo spianato in quel punto; i blocchi di una colonna. */
	bool GroundAt(int32 X, int32 Y, EyeTerra::FColumnSample& S);
	/** Vero se quel punto (in blocchi) sta sotto una nave atterrata: li' non ci sono piu' ne' case ne' rovine. */
	bool Covers(int32 X, int32 Y);
	void StampShips(uint8* Out, int32 X0, int32 Y0, EyeTerra::FColumnSample* Samples);

	/** La nave da vedere, montata sotto Root. */
	struct FRig
	{
		const FShip* Ship = nullptr;
		int32 Style = 0;
		TWeakObjectPtr<USceneComponent> Root;
		/** Comincia. Poi Step finche' non dice vero: monta pochi pezzi per fotogramma. */
		bool Start(AActor* Owner, USceneComponent* InRoot, int32 InStyle);
		bool Step(double MaxSeconds);
		bool IsReady() const { return Ship && NextGroup >= Groups.Num(); }
		/** Mette la nave in X, in quella posa. */
		void Pose(const FTransform& X, float Phase, float T, float W, bool bArrive = false);
		void Show(bool bOn);
		void Clear();
		int32 NumComponents() const { return Made; }
		/** A terra: guarda quali blocchi della nave sono stati rotti e apre i buchi nei modelli. Ogni tanto (non serve a ogni fotogramma). */
		void Bite(AEyeVoxelWorld* W, const FLanded& L);
		void Heal();
		int32 NumTorn() const { return Torn; }
		/** Quanti blocchi ha perso dall'ultima volta che lo si e' chiesto. */
		int32 TakeLost() { const int32 N = Lost; Lost = 0; return N; }
	private:
		struct FGroup
		{
			int32 Host = -1, Name = 0;      // il corpo che li porta, il modello
			bool bMirror = false;
			TArray<FTransform> X;           // rispetto al corpo che li porta (o al corpo piccolo, se Own >= 0)
			TArray<int32> Own;              // il corpo piccolo che muove questa copia, -1 nessuno
			bool bMoves = false;
			TArray<int32> Torn;             // le copie bucate: le disegna un pezzo a parte
			TWeakObjectPtr<UStaticMeshComponent> C;
		};
		/** Una copia di un modello sulla nave aperta, coi suoi buchi. */
		struct FCopy
		{
			int32 Group = 0, Item = 0;
			FMatrix M = FMatrix::Identity;
			FBox Box;
			TArray<FVector> Holes;
			TWeakObjectPtr<UStaticMeshComponent> C;
			TWeakObjectPtr<class UVolumeTexture> Tex;
			TArray<uint8> Gone;
			FIntVector Lo = FIntVector::ZeroValue, Dim = FIntVector::ZeroValue;
			float Res = 50.f;
		};
		TArray<FCopy> Boxes;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Extra;
		TArray<FIntVector> Bites;
		TMap<FIntPoint, TSet<int32>> Told;
		FLanded Site;
		int32 Torn = 0, Lost = 0;
		void Carve(FCopy& Q);
		TArray<FGroup> Groups;
		TArray<TWeakObjectPtr<USceneComponent>> Bodies;
		TArray<FTransform> Now, Was;
		TArray<bool> Seen;
		TArray<TWeakObjectPtr<UPointLightComponent>> Lamps;
		bool bLampsOn = false;
		int32 NextGroup = 0, Made = 0;
		bool bShown = true;
		FTransform Alone(int32 Node, int32 Host) const;
		void Push(FGroup& G, bool bAll);
	};
}
