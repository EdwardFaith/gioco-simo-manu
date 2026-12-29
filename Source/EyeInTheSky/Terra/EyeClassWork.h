// EYE IN THE SKY - (Claude di Simo) LE ABILITA' E LE DOTI DELLE NOVE CLASSI (decise da Simo il 27/12/2026): ogni classe ha tre armi (EyeFactionShot,
// EyeClassKit), UNA abilita' (Q; nella campagna P) e UNA dote che lavora da sola. L'abilita' comincia con un gesto (EyeClassCast): la carica, il
// colpo, il ritorno, e lo vedono tutti. Chi la lancia fa i danni; gli altri computer ricevono un FEyeNetShot (Gun = Net + abilita'): un solo punto
// = comincia la carica, due = e' partita. Torretta e uovo poggiano su un blocco vero invisibile: rotto quello, vanno in pezzi.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AEyeTerraEnemy;
struct FEyeNetShot;

struct EYEINTHESKY_API FEyeClassWork
{
	struct FInfo { const TCHAR* Name; const TCHAR* Desc; float Cooldown; };
	static constexpr uint8 Net = 233;      // 233..241: le 9 abilita'
	static constexpr int32 Num = 9;
	static constexpr uint8 NetTag = 242;
	static constexpr uint8 NetThread = 243;
	static constexpr uint8 NetLast = 243;   // il segno del Falconiere per la squadra, il filo del Giudice

	/** L'abilita' della classe, e la sua dote. */
	static const FInfo& Get(int32 Faction, int32 Kind);
	static const FInfo& Gift(int32 Faction, int32 Kind);
	static float Cooldown(const AEyeSurvivor* S);
	/** Quanto resta accesa, da 1 a 0. */
	static float Duration(const AEyeSurvivor* S);
	/** Ogni fotogramma, per ogni giocatore (anche quelli degli altri computer). */
	static void Tick(AEyeSurvivor* S, float Dt);
	/** La mossa in corso (Terra/EyeClassCast.h): quale abilita' e da quanto; false = nessuna. */
	static bool CastOf(const AEyeSurvivor* S, int32& Code, float& T);
	/** La vista che si stringe durante la carica, e le due bande scure (0..1). */
	static float Zoom(const AEyeSurvivor* S);
	static float Bars(const AEyeSurvivor* S);
	/** Mimetizzato: il corpo intero non si vede (resta un tremolio). */
	static bool Unseen(const AEyeSurvivor* S);
	/** E' arrivata dalla rete l'abilita' di un altro. */
	static void Heard(AEyeSurvivor* S, const FEyeNetShot& Shot);
	/** Le doti: quanto cresce il danno di chi colpisce Who. */
	static float Hit(AEyeSurvivor* By, AActor* Who, float Damage);
	/** Qualcuno ti ha ferito (Damage: prima degli sconti). */
	static void Hurt(AEyeSurvivor* S, AActor* By, float Damage);
	/** Un nemico ucciso da S, su ogni computer. */
	static void Killed(AEyeSurvivor* S, const FVector& At);
	/** S ha rotto un blocco. */
	static void Broke(AEyeSurvivor* S);
	/** S ha sparato adesso (il ritmo del Cantore). */
	static void Fired(AEyeSurvivor* S);
	/** Il cerchio del ritmo sul mirino: Phase 0..1 (1 = la battuta), Flash 1..0 dopo un colpo a tempo. */
	static bool Beat(const AEyeSurvivor* S, float& Phase, float& Flash, int32& Combo, bool& bChoir);
	static void Harm(AEyeSurvivor* S, const FVector& At, float R, float Damage, uint8 Blow, float Force);
	static AActor* Foe(AEyeSurvivor* S, const FVector& At, float R, bool bSee);

private:
	struct FThing;
	struct FState;
	static FState& State(const AEyeSurvivor* S);
	/** La carica: parte il gesto, l'abilita' arriva quando finisce. */
	static bool Start(AEyeSurvivor* S, int32 Code);
	static bool Cast(AEyeSurvivor* S, int32 Code);
	static void Begin(AEyeSurvivor* S, int32 Code, const FVector& From, const FVector& At, const FVector& Dir, bool bMine);
	static void Charge(AEyeSurvivor* S, int32 Code, float T, float Dt);
	static void EndThing(AEyeSurvivor* S, FThing& T);
	static void Work(AEyeSurvivor* S, FThing& T, float Dt);
	static void Bind(AEyeSurvivor* S, AActor* Who);
	static void Patch(AEyeSurvivor* S, float Life, bool bPlate);
	static void Test(AEyeSurvivor* S);
	static void Film(AEyeSurvivor* S, float Dt);
	static void TestKeys(AEyeSurvivor* S);
	static void TestNet(AEyeSurvivor* S);
};
