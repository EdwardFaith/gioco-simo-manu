// EYE IN THE SKY - (Claude di Simo) LE ABILITA' DELLE NOVE CLASSI, approvate da Simo il 27/12/2026: due per classe (P un tocco, P tenuto) e
// quello che ogni classe fa da sola (i marchi del Giudice, il ritmo del Cantore, l'agguato della Vedova...).
// Chi le lancia fa i danni; gli altri computer ricevono un FEyeNetShot (Gun = Net + abilita') e fanno vedere la stessa cosa. Quello che
// nasce sul mondo (i soldati dell'uovo) lo crea solo chi ospita. Torretta, uovo e nido poggiano su un blocco vero: rotto quello, finiscono.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AEyeTerraEnemy;
struct FEyeNetShot;

struct EYEINTHESKY_API FEyeClassWork
{
	struct FInfo { const TCHAR* Name; const TCHAR* Desc; float Cooldown; };
	static constexpr uint8 Net = 233;      // 233..250: le 18 abilita'
	static constexpr int32 Num = 18;

	/** L'abilita' Which (0 o 1) della classe. */
	static const FInfo& Get(int32 Faction, int32 Kind, int32 Which);
	static float Cooldown(const AEyeSurvivor* S, int32 Which);
	static float Duration(const AEyeSurvivor* S, int32 Which);
	/** Ogni fotogramma, per ogni giocatore (anche quelli degli altri computer). */
	static void Tick(AEyeSurvivor* S, float Dt);
	/** E' arrivata dalla rete l'abilita' di un altro. */
	static void Heard(AEyeSurvivor* S, const FEyeNetShot& Shot);
	/** Le doti passive: quanto cresce il danno di chi colpisce E. */
	static float Hit(AEyeSurvivor* By, AEyeTerraEnemy* E, float Damage);

private:
	struct FThing;
	struct FState;
	static FState& State(const AEyeSurvivor* S);
	static bool Cast(AEyeSurvivor* S, int32 Code);
	static void Begin(AEyeSurvivor* S, int32 Code, const FVector& From, const FVector& At, const FVector& Dir, bool bMine);
	static void Work(AEyeSurvivor* S, FThing& T, float Dt);
	static void Harm(AEyeSurvivor* S, const FVector& At, float R, float Damage, uint8 Blow, float Force);
	static AActor* Foe(AEyeSurvivor* S, const FVector& At, float R, bool bSee);
	static void Test(AEyeSurvivor* S);
};
