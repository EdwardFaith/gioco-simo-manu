#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CSHUD.generated.h"

class UFont;

// Interfaccia disegnata direttamente sul Canvas (niente asset UMG da mantenere).
UCLASS()
class CORSARISTELLARI_API ACSHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Txt(const FString& Str, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale, int32 Align = 0);
	void Bar(float X, float Y, float W, float H, float Frac, const FLinearColor& Color);
	void Marker(const FVector& World, const FLinearColor& Color, const FString& Label, float Size, bool bClampToEdge);
	void Radar(class ACSGameMode* G, class ACSPlayerShip* P);
	void Overlay(const TArray<FString>& Lines, const FLinearColor& TitleColor, float Alpha);
	void DrawShipHUD(class ACSGameMode* G, class ACSPlayerShip* P);
	void DrawFootHUD(class ACSGameMode* G, class ACSPlayerShip* P);
	void DrawInventory(class ACSGameMode* G, class ACSPlayerShip* P);
	void DrawEquip(class ACSGameMode* G, class ACSPlayerShip* P);
	void Panel(float X, float Y, float W, float H);

	float S = 1.f;  // scala UI rispetto a 1080p
	float ScreenW = 1920.f;
	float ScreenH = 1080.f;
};
