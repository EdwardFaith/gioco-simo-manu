// EYE IN THE SKY - FASE C: IL TELEFONO (tasto O) e LO ZAINO PERSO.
//
// Il telefono e' un elenco di mete: la nave-casa, la tua nave personale, lo zaino perso, gli amici
// della tua fazione (dalla rete vera), le loro navi e i pianeti del sistema. Scegli una meta e il
// gioco te la segna (a schermo, sulla mappa M; per un pianeta: il viaggio con J va li').
// Le mete si possono aggiungere in EyePhone::List.
//
// Lo zaino perso (AEyeGrave): quando muori tutto lo zaino resta li' dove sei morto, con una colonna di
// luce che si vede da lontano. Ci passi accanto e lo riprendi. Se muori di nuovo prima di
// riprenderlo, il vecchio zaino e' perso (resta solo l'ultimo). Ognuno ha il suo: non passa in rete.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Terra/EyeTerraItems.h"
#include "EyePhone.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeGrave : public AActor
{
	GENERATED_BODY()

public:
	AEyeGrave();
	virtual void Tick(float DeltaSeconds) override;

	/** Alla morte: tutto lo zaino di P va in una borsa li' dove e' morto (il vecchio zaino perso sparisce). */
	static AEyeGrave* Drop(AEyeSurvivor* P);
	/** Lo zaino perso di questo computer (nullptr: nessuno). */
	static AEyeGrave* Find(const UObject* Ctx);
	int32 CountItems() const;
	FString Describe() const;

private:
	EyeItems::FInventory Inv;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bag;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Beam;
	float Age = 0.f;
	float FullWarn = 0.f;
};

namespace EyePhone
{
	enum class EKind : uint8 { None = 0, HomeShip, MyShip, Bag, Friend, FriendShip, Planet, Naval };

	struct FDest
	{
		EKind Kind = EKind::None;
		int32 Id = -1;               // PlayerId (amici, navi), indice del pianeta
		FString Name;
		FString Info;                // "1,2 km", "VIAGGIO 19 s"...
		FVector Where = FVector::ZeroVector;
		bool bWhere = false;         // ha un posto nel mondo (i pianeti no: stanno nel cielo)
		FLinearColor Color = FLinearColor::White;
	};

	/** Tutte le mete di adesso, in ordine. */
	EYEINTHESKY_API void List(const AEyeSurvivor* P, TArray<FDest>& Out);
	/** La meta scelta (Kind, Id) com'e' adesso; false se non c'e' piu'. */
	EYEINTHESKY_API bool Resolve(const AEyeSurvivor* P, EKind Kind, int32 Id, FDest& Out);
	/** La meta scelta dal giocatore di questo computer. */
	EYEINTHESKY_API bool Current(const UObject* Ctx, FDest& Out);
	/** Il pianeta scelto nel telefono (-1 nessuno): per il viaggio con J. */
	EYEINTHESKY_API int32 TargetPlanet(const UObject* Ctx);
	EYEINTHESKY_API FString Distance(float Uu);
}
