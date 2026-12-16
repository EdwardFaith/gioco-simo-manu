// EYE IN THE SKY - HUD provvisorio disegnato a codice (niente widget da creare).
// Mirino, i 3 poteri con le ricariche, nemici rimasti, schermate di morte/vittoria.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EyeHUD.generated.h"

UCLASS()
class EYEINTHESKY_API AEyeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawPowerBar(float X, float Y, const FString& Label, float Ready, bool bActive, const FLinearColor& Color);
	void DrawCentered(const FString& Text, float Y, const FLinearColor& Color, float Scale);
	void DrawShop(class AEyePlayerController* PC, const class AEyeDiscountStation* Station);
	void DrawFighterMarkers(class AEyePlayerController* PC, class AEyeShip* Ship);
	/** Segnaposti di navigazione: pianeti, villaggi, Discount, cattedrali. */
	void DrawNavMarkers(class AEyePlayerController* PC, bool bInShip);
	void DrawNavMarker(const FVector& World, const FString& Label, const FLinearColor& Color, const FVector& From);
};
