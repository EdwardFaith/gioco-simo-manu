// EYE IN THE SKY - TERRA: (Claude di Simo) LA MISSIONE INIZIALE (ordini di Manu, nota 136 punto 4).
//
// Partita nuova (da solo o ospitando): hai rubato una nave; un guasto accende il salto e ti butta nel sistema della
// guerra; precipiti e ti schianti in un campo. Nel campo ci sono tre generali morti, uno per fazione: prendi il corpo
// di uno (F) ed entri nella sua fazione; poi ti svegli nella sua capitale (li' si fa il campo, la nave-casa...).
// Il menu iniziale sta nella casa diroccata accanto al campo. Nella pagina NUOVA PARTITA si puo' saltare.
// Chi entra nel mondo di un altro non la fa (sceglie la fazione nel menu come prima).
// Prova: -EyeIntroTest (con -nomenu): fa tutto da sola, sceglie il generale dei Fedeli, foto EyeIntro_*.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeIntro.generated.h"

class AEyeSurvivor;
class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class EYEINTHESKY_API AEyeIntro : public AActor
{
	GENERATED_BODY()

public:
	AEyeIntro();
	static AEyeIntro* Get(const UObject* Ctx);
	/** La crea (solo da solo o chi ospita, se la missione non e' stata saltata). */
	static AEyeIntro* Ensure(AEyeSurvivor* Me);
	/** Vero mentre la missione tiene il giocatore (niente campo, niente base: prima si sceglie il generale). */
	static bool HoldsCamp(const UObject* Ctx);
	/** Vero mentre si vola o si sceglie il generale (il giocatore e' gia' nel mondo, ma senza base). */
	static bool Running(const UObject* Ctx);
	/** Il menu iniziale: la telecamera nella casa diroccata, guarda il campo. */
	static bool GetMenuView(const UObject* Ctx, FVector& OutPos, FRotator& OutRot);
	/** Nel menu NUOVA PARTITA: la missione iniziale si fa (impostazione "Intro", 1 = si'). */
	static bool IsWanted();

	virtual void Tick(float DeltaSeconds) override;

private:
	enum class EStep : uint8 { Setup, Menu, Fly, Choose, Done };
	EStep Step = EStep::Setup;
	float StepT = 0.f;
	FVector Field = FVector::ZeroVector;      // il centro del campo (a terra)
	FVector House = FVector::ZeroVector;      // la casa diroccata (il pavimento)
	bool bBuilt = false;
	bool bTest = false;
	int32 Said = -1;

	bool FindField(AEyeSurvivor* Me);
	void BuildField();
	void SpawnGenerals();
	void BuildShip();
	void UpdateFly(float Dt, AEyeSurvivor* Me);
	void UpdateChoose(float Dt, AEyeSurvivor* Me);
	void Choose(AEyeSurvivor* Me, int32 Fac);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));

	/** I tre generali (0 Seguaci, 1 Fedeli, 2 Fnord): dove giacciono. */
	FVector GenAt[3];
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Generals;
	/** La nave rubata: ti sta attorno mentre voli, poi resta schiantata nel campo. */
	UPROPERTY() TObjectPtr<USceneComponent> Ship;
	UPROPERTY() TObjectPtr<UPointLightComponent> Fire;
};
