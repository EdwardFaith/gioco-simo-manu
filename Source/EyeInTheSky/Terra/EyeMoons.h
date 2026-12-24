// EYE IN THE SKY - (Claude di Simo) LE LUNE: di chi sono, che bonus danno, e come si guidano fino a farle cadere.
// Vedi EyeMoons.cpp. Il suolo e la base: Terra/EyeTerraGenMoon.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

class AEyeSurvivor;
struct FEyeNetConquest;

namespace EyeMoons
{
	/** Che cosa da' una luna a chi la tiene. Da Radar in poi sono gli stessi bonus delle citta' (EyeConquest::EBonus). */
	enum EGift : uint8 { Men, Goods, Radar, Factory, Hangar, Hospital, NumGifts };
	constexpr int32 MenPerMoon = 80;
	constexpr int32 GoodsPerMoon = 40;
	/** Quanto ci mette a cadere (secondi). */
	float FallSeconds();   // 45 (-EyeLunaCade=N per le prove)

	inline EGift GiftOf(int32 Body) { return (EGift)((Body - EyeTerra::SystemCount) % NumGifts); }
	EYEINTHESKY_API FString GiftText(int32 Body);
	/** "LA LUNA PERLA" (quella della Terra si chiama solo LUNA). */
	inline FString TitleOf(int32 Body) { const FString N = EyeTerra::Planet(Body).Name; return N == TEXT("LUNA") ? FString(TEXT("LA LUNA")) : TEXT("LA LUNA ") + N; }
	/** Di chi e' la luna: 0..2, 3 nessuno (i predoni), -1 non c'e' piu'. Le lune dei tre pianeti-casa nascono della loro fazione. */
	EYEINTHESKY_API int32 OwnerOf(const UObject* Ctx, int32 Body);
	/** L'Id di un luogo e' la base di una luna? (-1 no) */
	inline int32 BodyOfPlace(uint64 Id) { return (Id >> 56) == 0x4D ? (int32)(Id & 0xFFFF) : -1; }
	int32 ArmiesOf(const UObject* Ctx, int32 Side);
	int32 GoodsOf(const UObject* Ctx, int32 Side);
	/** I bit dei bonus (EyeConquest::EBonus) che le lune danno a questa fazione. */
	int32 PerksOf(const UObject* Ctx, int32 Side);

	/** La luna che sta cadendo (Body -1: nessuna), dove cadra' (mondo, al suolo) e a che punto e' (0..1). */
	struct FFall { int32 Body = -1; FVector At = FVector::ZeroVector; float T = 0.f; int32 Side = 3; float Length = 45.f; };
	EYEINTHESKY_API bool GetFall(const UObject* Ctx, FFall& Out);
	/** Dalla luna il suo pianeta sta sempre qui nel cielo. */
	inline FVector ParentDir() { return FVector(0.80, 0.0, 0.60); }

	/** Su tutti i computer, a ogni fotogramma (AEyeWar::Tick): crateri, comandi della luna, lo schianto. */
	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	/** Il giocatore di questo computer e' al quadro di comando della luna. */
	EYEINTHESKY_API bool IsDriving();
	struct FView { bool bDriving = false; bool bFalling = false; int32 Body = -1, Planet = 0; FVector2D Aim = FVector2D::ZeroVector; float Left = 0.f; FString Prompt; };
	const FView& GetView();
	/** Il punto (voxel dal centro del pianeta) piu' vicino dove una luna puo' cadere: lo scudo delle capitali la devia. */
	EYEINTHESKY_API FIntPoint Allowed(const UObject* Ctx, int32 Planet, FIntPoint At, bool* bPushed = nullptr);
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);   // -EyeLuneTest
}
