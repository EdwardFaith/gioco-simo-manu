// EYE IN THE SKY - L'EDITOR DEL PERSONAGGIO (Claude di Simo): il personaggio intero su una pedana
// illuminata, che gira piano, mentre nel menu NUOVA PARTITA (o "CHI SEI?") scegli fazione, vestito,
// classe (l'equipaggiamento si vede addosso) e i 4 poteri iniziali (le sfere che gli girano intorno).
// Lo crea e lo inquadra il menu (Net/EyeMenu.cpp, UpdateMenuCam); sparisce quando si entra in gioco.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Net/EyeAvatar.h"
#include "EyeCharPreview.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class EYEINTHESKY_API AEyeCharPreview : public AActor
{
	GENERATED_BODY()

public:
	AEyeCharPreview();
	virtual void Tick(float Dt) override;

	/** Quello che c'e' gia', o uno nuovo in At. */
	static AEyeCharPreview* Ensure(UWorld* World, const FVector& At);
	static AEyeCharPreview* Find(UWorld* World);
	/** Rifa il personaggio solo se qualcosa e' cambiato. Powers: i 4 poteri iniziali. */
	void SetLook(int32 InFaction, int32 InOutfit, const int32 InPowers[4], int32 InVisor = 0, uint32 InStyle = 0);
	/** Il punto da guardare (il petto del personaggio). */
	FVector GetFocus() const { return GetActorLocation() + FVector(0.f, 0.f, 98.f); }
	/** (Claude di Simo) senza la scena della fazione dietro: sta gia' in un'altra scena (il muro dei manifesti). */
	void SetPlain(bool bIn);
	/** (Claude di Simo) LO SCHIERAMENTO: le tre classi in piedi insieme, la scelta (0..2) un passo avanti; -1: uno solo, come sempre. Prima di SetLook. */
	void SetLineup(int32 InChosen);
	/** Sopra la testa della classe K. */
	FVector GetHead(int32 K) const;
	/** Un numero che cambia quando cambia l'aspetto (la scena dietro risponde). */
	uint32 GetLookKey() const { return HashCombine(Style, GetTypeHash(Outfit * 4096 + Visor)); }
	/** Il giro in piu' chiesto dal menu (frecce): gradi. */
	float Spin = 0.f;

private:
	UStaticMeshComponent* Glow(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, const FLinearColor& Color, float Emissive);
	/** (Claude di Simo) L'EDITOR DEL CORPO PER FAZIONE: dietro al personaggio la scena della sua fazione. */
	void BuildStage(int32 Fac);
	UPROPERTY() TObjectPtr<USceneComponent> StageRoot;
	int32 StageFac = -1;
	bool bPlain = false;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PlainOff;

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> Turn;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ring;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Orbs;
	UPROPERTY() TObjectPtr<UPointLightComponent> KeyLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> RimLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> FillLight;
	FEyeAvatar Avatar;
	FEyeAvatar Rank[3];
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Spots;
	int32 Chosen = -1;
	bool bRankUp = false;
	float Ahead[3] = { 0.f, 0.f, 0.f };
	int32 Faction = -1, Outfit = -1, Visor = 0;
	uint32 Style = 0;
	int32 Powers[4] = { -1, -1, -1, -1 };
	float Age = 0.f;
};
