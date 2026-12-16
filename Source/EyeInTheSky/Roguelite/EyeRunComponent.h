// EYE IN THE SKY - stato della run (roguelite).
// Crediti, armi possedute, catalogo del Discount Spaziale, ciclo di Edward.
// Vive sul PlayerController: quando muori il livello si ricarica e tutto
// questo sparisce (permadeath). Solo il contatore dei cicli e' salvato su disco.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EyeRunComponent.generated.h"

class AEyePlayerController;
class AEyeCharacter;
struct FEyeRunState;

UENUM(BlueprintType)
enum class EEyeShopItem : uint8
{
	Teleport,
	TimeStop,
	MindHack,
	Syringe,
	Shotgun,
	Smg,
	Count UMETA(Hidden)
};

struct FEyeShopEntry
{
	EEyeShopItem Item;
	const TCHAR* Name;
	const TCHAR* Pitch;
	int32 Price;
	bool bConsumable;
};

UCLASS(ClassGroup = (Eye), meta = (BlueprintSpawnableComponent))
class EYEINTHESKY_API UEyeRunComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEyeRunComponent();

	/** Inizia una nuova run: avanza il ciclo di Edward e lo salva. */
	void BeginRun(bool bShopRun);

	void AddCredits(int32 Amount, const FString& Reason, bool bKill = false);
	int32 GetCredits() const { return Credits; }
	int32 GetCycle() const { return Cycle; }
	int32 GetKills() const { return Kills; }

	/** Catalogo del Discount Spaziale. */
	static TConstArrayView<FEyeShopEntry> GetCatalog();

	/** Prezzo con lo sconto della stazione (DiscountItem = -1 nessuno sconto). */
	static int32 GetPrice(int32 Index, int32 DiscountItem, int32 DiscountPercent);

	/** true se l'oggetto e' gia' tuo (non consumabile) o al massimo (siringhe). */
	bool IsOwned(int32 Index) const;

	/** Prova a comprare. Ritorna il messaggio da mostrare. */
	FString Buy(int32 Index, int32 DiscountItem, int32 DiscountPercent);

	/** Armi possedute a piedi; 1/2/3 per cambiarle fuori dallo shop. */
	bool HasWeapon(int32 WeaponIndex) const { return OwnedWeapons[FMath::Clamp(WeaponIndex, 0, 2)]; }

	/** Il corpo di Edward esiste solo dopo il primo atterraggio: quello che compri
	 prima viene consegnato quando scendi dalla nave. */
	void ApplyToBody(AEyeCharacter* Body);

	/** Cambio di livello: salva tutto (anche poteri e siringhe del corpo) e lo riprende. */
	void SaveTo(FEyeRunState& Out) const;
	void LoadFrom(const FEyeRunState& In);

	/** true nella run vera (Universo e livelli abbordati), false nelle stanze di prova. */
	bool IsInRun() const { return Cycle > 0; }
	int32 GetSyringes() const;

	UPROPERTY(EditAnywhere, Category = "Eye|Run")
	int32 StartingCredits = 30;

	UPROPERTY(EditAnywhere, Category = "Eye|Run")
	int32 MaxSyringes = 3;

private:
	AEyePlayerController* GetPC() const;

	int32 Credits = 0;
	int32 Cycle = 0;
	int32 Kills = 0;
	bool OwnedWeapons[3] = { true, false, false };
	int32 PendingSyringes = 0;
	int32 PendingWeapon = 0;
};
