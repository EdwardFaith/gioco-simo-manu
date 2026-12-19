// EYE IN THE SKY - LA BASE SPAZIALE DEI MERCANTI (Claude di Simo).
//
// Una per pianeta: entrando in orbita (spazio libero) compare a ~1,5 km di distanza, a 3,3 km di quota, e sparisce
// quando si scende. E' fatta di blocchi come le navi pirata (si cammina con la stessa cornice: AEyeTerraSpace::FindDeck):
//  - la PIAZZOLA d'atterraggio (bordo giallo e nero): F dalla navetta vicino alla base = ci scendi sopra;
//    dalla plancia della nave-casa vicina, F = scendi; sulla piazzola, F = torni alla navetta (o alla nave-casa);
//  - la SALA DEL MERCATO: quattro bancarelle (armaiolo, elettricista, bottegaio e il MERCANTE SPAZIALE, che ripara la
//    nave-casa e vende i materiali della nave). I prezzi cambiano da pianeta a pianeta;
//  - sotto, lo scafo a cono con le finestre accese; sopra, l'antenna col faro verde.
// Qui nessuno spara: i colpi non la rompono.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeSpaceStation.generated.h"

class UProceduralMeshComponent;
class UTextRenderComponent;
class UPointLightComponent;
class AEyeTerraEnemy;

UCLASS()
class EYEINTHESKY_API AEyeSpaceStation : public AActor
{
	GENERATED_BODY()

public:
	AEyeSpaceStation();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Costruisce la base del pianeta Planet col centro del ponte in Center (mondo). */
	void Setup(int32 InPlanet, const FVector& Center);

	/** La cornice per camminarci (come le navi pirata): mondo = cella * 50 + Offset. */
	const TMap<FIntVector, uint8>& GetCells() const { return Cells; }
	FVector GetFrameOffset() const { return Offset; }
	bool ContainsFeet(const FVector& Feet) const;
	/** I piedi sul primo pavimento sotto la quota in (X, Y) della base (in celle). */
	FVector DeckPoint(float X, float Y) const;
	FVector GetCenter() const;
	/** Il centro della piazzola (dove si scende e da dove si riparte). */
	FVector GetPad() const;
	/** La porta della sala del mercato (per guardarla appena scesi). */
	FVector GetHallDoor() const;
	int32 GetPlanet() const { return Planet; }
	int32 NumTraders() const;
	/** Per le prove: il mercante della bancarella i (0 armaiolo, 1 elettricista, 2 bottegaio, 3 spaziale) e dove stare davanti al banco. */
	AEyeTerraEnemy* GetTrader(int32 i) const { return Traders.IsValidIndex(i) ? Traders[i].Get() : nullptr; }
	FVector GetShopSpot(int32 i, float& OutYaw) const;

	/** La base i cui piedi ci stanno sopra (nullptr se nessuna). */
	static AEyeSpaceStation* FindAt(const UObject* Ctx, const FVector& Feet);
	/** (Claude di Simo) La base e' solida: spinge fuori una sfera (navetta, nave-casa). true se l'ha spinta. */
	bool PushSphere(FVector& Center, float Radius) const;
	/** Quanto costa la roba su questo pianeta (0,8 .. 1,25). */
	static float PriceScale(int32 Planet);
	/** I prezzi di un mercante: quelli del suo pianeta se sta in una base spaziale, se no 1. */
	static float TraderPriceScale(const AEyeTerraEnemy* Trader);
	/** Il segno messo sui mercanti delle basi (PlaceId): da li' si ricava il pianeta. */
	static constexpr uint64 TraderTag = 0xFEED0000ull;

	static constexpr int32 Size = 96;    // lato della base (celle da 50 cm)
	static constexpr int32 DeckZ = 10;   // i piedi sul ponte

private:
	void Build();
	void Remesh();
	void Put(int32 X, int32 Y, int32 Z, uint8 B);
	void SpawnTraders();
	FVector CellToWorld(const FVector& C) const { return Offset + C * 50.f; }

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY() TObjectPtr<UPointLightComponent> Beacon;
	UPROPERTY() TObjectPtr<UPointLightComponent> HallLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> PadLight;
	TArray<TWeakObjectPtr<AEyeTerraEnemy>> Traders;
	TMap<FIntVector, uint8> Cells;
	mutable TSet<FIntVector> Coarse;   // (Claude di Simo) blocchi da 8 celle occupati (per la spinta fuori, veloce)
	FVector Offset = FVector::ZeroVector;
	int32 Planet = 0;
	float Time = 0.f;
};
