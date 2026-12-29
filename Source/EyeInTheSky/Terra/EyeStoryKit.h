// EYE IN THE SKY - (Claude di Manu) GLI ATTREZZI DELLA CAMPAGNA, condivisi da EyeStory.cpp e EyeAwakening.cpp: lo stato, le frasi, le cose nel mondo.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeStoryKit.generated.h"

class AEyeBepe;
class AEyeSurvivor;
class AEyeTerraEnemy;
class AEyeVoxelWorld;
class UPointLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
enum class EEyeEnemyKind : uint8;

/** I modelli della storia sopra i loro blocchi nascosti: rompi un blocco e il modello va in pezzi, sotto ci sono i cubetti. */
UCLASS(NotPlaceable, Transient)
class AEyeStoryProps : public AActor
{
	GENERATED_BODY()
public:
	AEyeStoryProps();
	virtual void Tick(float Dt) override;
	UStaticMeshComponent* Put(const TCHAR* Model, const FVector& At, const FRotator& Rot, const FVector& Scale = FVector(1.f), const FIntVector& Min = FIntVector::ZeroValue, const FIntVector& Num = FIntVector::ZeroValue, uint8 Under = 0);
	UTextRenderComponent* Sign(const FString& Text, const FVector& At, float Yaw, float Size, const FColor& C);
	UPointLightComponent* Light(const FVector& At, const FLinearColor& C, float Power, float Radius);
private:
	struct FProp { TWeakObjectPtr<UStaticMeshComponent> C; FIntVector Min, Num; uint8 Under = 0; };
	struct FSign { TWeakObjectPtr<UTextRenderComponent> C; FIntVector On; };
	TArray<FProp> Props;
	TArray<FSign> Signs;
	int32 Next = 0, NextSign = 0;
};

namespace EyeStory
{
	enum class EScreen : uint8 { None, Black, Camera, Eyes, Talk };
	constexpr int32 RifleSlot = 2;   // il solo fucile della campagna (AEyeSurvivor::Guns)
	struct FLine { FString Who, Text; FLinearColor C = FLinearColor::White; float Sec = 4.f; };

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		bool bAsked = false, bOn = false, bWasDead = false;
		int32 Chapter = 0, Step = 0;
		float T = 0.f, Hold = 0.f, Clock = 0.f;
		// il posto: C e' il primo blocco d'aria all'ingresso della sala dei server, si va verso +X; Top il piano dell'uscita in superficie
		FIntVector C = FIntVector::ZeroValue;
		int32 Top = 0;
		bool bBuilt = false, bPost = false;
		TWeakObjectPtr<AEyeStoryProps> Props;
		TWeakObjectPtr<AEyeBepe> Bepe;
		TWeakObjectPtr<AEyeTerraEnemy> Nine;   // la sentinella della pista
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Foes, Pals, Rivals;
		int32 Wave = 0;
		float Hack = 0.f;
		bool bAlarm = false;
		// quello che hai: il braccio col fuoco (bHand), il fucile (bArmed). Nient'altro
		bool bHand = false;
		float Zoom = 0.f;   // l'obiettivo delle telecamere (0: quello di sempre)
		float Quick = 0.f, Mend = 0.f, MendSay = 0.f;
		bool bMend = false;
		// lo schermo
		EScreen Screen = EScreen::Black;
		TArray<FString> Boot;
		float BootT = 0.f, White = 0.f, Lids = 0.f;
		FString CamName;
		TArray<FLine> Lines;
		float LineT = 0.f;
		FString Title, Sub;
		float TitleT = -1.f;
		FString Prompt;
		float PromptK = 0.f;
		// i comandi di questo fotogramma
		FVector2D Move = FVector2D::ZeroVector, Look = FVector2D::ZeroVector;
		bool bUse = false, bJump = false, bAny = false;
		bool bLock = true, bThird = false, bMineUse = false, bPromptOn = false, bArmed = false, bGive = false;
		bool bQuick = false, bThrust = false, bUseTest = false;   // solo la prova
		uint8 Tapes = 0;   // le registrazioni ascoltate
	};
	extern FState S;

	bool Test();
	FVector At(float X, float Y, float Z = 0.f);
	void Put(AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z, uint8 T);
	uint8 Get(const AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z);
	/** Una frase nei sottotitoli (in fila). Who vuoto: la tua coscienza. */
	void Say(const TCHAR* Who, const TCHAR* Text, float Sec = 0.f);
	void Quiet();
	void ShowTitle(const TCHAR* Big, const TCHAR* Small);
	/** Si passa a un altro passo (e lo si ricorda se e' un punto da cui si puo' ripartire). */
	void Go(int32 Chapter, int32 Step, bool bRemember = false);
	/** TIENI F: vero quando hai finito di tenerlo. */
	bool Holding(const AEyeSurvivor* P, float Dt, float Sec, const TCHAR* What);
	AEyeTerraEnemy* Spawn(AEyeSurvivor* P, EEyeEnemyKind Kind, const FVector& Feet, int32 Soldier = -1, uint8 Wild = 0);
	/** Quanti ne restano vivi (toglie i morti dalla lista); dopo Limit secondi quelli incastrati cadono da soli. */
	int32 Alive(TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L, float Limit = 0.f);
	void Snap(const TCHAR* Name);
}

/** Il risveglio, fino alla navetta rubata (Terra/EyeAwakening.cpp). */
namespace EyeAwakening
{
	enum EStep : int32 { Load = 0, Boot, Cams, Enter, Rise, Meet, Stand, Bench, Pick, Door, Corridor, House, Square, Sarge, Brood, Mother, Offer, Duel, Lift, Ride, Outside, Pad, Hack, Board, Fly, Free };
	bool FindPlace(const AEyeVoxelWorld* W, const FVector& Home);
	bool Ready(const AEyeVoxelWorld* W);
	void Build(AEyeSurvivor* P, AEyeVoxelWorld* W);
	void Tick(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt);
	bool Goal(FVector& Out);
	void Panel(TArray<FString>& Out, float& Bar);
	/** Da dove si riparte (morto, o ripreso il gioco). */
	FVector Spot();
	void Resume(AEyeSurvivor* P);
	/** La prova: fa quello che farebbe chi gioca. */
	void Play(AEyeSurvivor* P, AEyeVoxelWorld* W);
}
