// EYE IN THE SKY - (Claude di Simo) LE ARMI DELLE NOVE CLASSI che volano, tornano, rimbalzano, strisciano (decise da Simo il 27/12/2026).
// Ogni classe ha tre armi (la tabella e' in EyeFactionShot::Get). Qui ci sono quelle che non sono un colpo dritto: l'artiglio a razzo, la lancia,
// la bilancia, le catene, le piume, l'aureola, la stella cadente, la voce, la campana, l'organo, le larve, la seta, il filo, il dardo, le zecche.
// Chi spara fa i danni; gli altri computer ricevono FEyeNetShot (Gun = NetArm, Arsenal = il posto) e fanno volare la stessa cosa.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
struct FEyeGun;
namespace EyeFactionShot { struct FAttack; }

struct EYEINTHESKY_API FEyeClassKit
{
	/** Quest'arma la fa volare EyeClassKit. */
	static bool Mine(uint8 Act);
	/** Un colpo di chi gioca qui. Ends: quello che serve agli altri per rifarlo. */
	static void Shoot(AEyeSurvivor* S, const EyeFactionShot::FAttack& A, const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& Ends, bool& bHit, bool& bKill);
	/** Lo stesso colpo di un altro giocatore, arrivato dalla rete. */
	static void Heard(AEyeSurvivor* S, const EyeFactionShot::FAttack& A, const FVector& Muzzle, const TArray<FVector>& Ends);
	/** Quello che e' in volo. Su ogni computer, per ogni giocatore. */
	static void Tick(AEyeSurvivor* S, float Dt);
	/** Una larva che corre dai nemici (l'arma e la covata della Regina). */
	static void Larva(AEyeSurvivor* S, const FVector& At, const FVector& Vel, float Damage, bool bMine);
	/** La covata: dove e' morto un nemico nasce una larva (al prossimo fotogramma). */
	static void Hatch(AEyeSurvivor* S, const FVector& At, bool bMine);
	/** Le falci degli Fnord dopo il colpo: il cerchio della Regina, gli arti della Vedova, la vita del Parassita. */
	static void Blades(AEyeSurvivor* S, int32 Hits, const FVector& Dir);
	/** Quanto e' veloce, quanto fa male e quanto e' largo il colpo di falce della classe. */
	static void BladeOf(const AEyeSurvivor* S, float& Speed, float& Edge, float& Reach, float& Fan);
	static int32 Flying(const AEyeSurvivor* S);
	/** LA RAGNATELA di ogni Fnord (X o J): un nemico resta nel bozzolo, un muro o un veicolo ti tira a se'. */
	static void Web(AEyeSurvivor* S);
	static void WebHeard(AEyeSurvivor* S, const FVector& Muzzle, const FVector& End);
	/** LA RIVETTATRICE: il rivetto rovente resta piantato; il terzo addosso allo stesso nemico li fa scoppiare tutti. */
	static void PinRivet(AEyeSurvivor* S, AActor* Who, const FVector& At, const FVector& Dir, bool bMine);
	/** LE CATENE: chi e' legato con altri passa loro meta' del dolore. */
	static void Shared(AEyeSurvivor* S, AActor* Who, float Damage);
	/** Un anello che si allarga. */
	static void Ripple(class AEyeTerraFX* FX, const FVector& At, const FVector& Dir, float R, float Grow, const FLinearColor& C, float Life);

private:
	struct FFly;
	struct FKit;
	static FKit& Kit(const AEyeSurvivor* S);
	static FFly& Add(AEyeSurvivor* S, uint8 Act, const FVector& Pos, const FVector& Vel, float Life, float Damage, bool bMine, const TCHAR* Mesh, float Scale);
	static void Fly(AEyeSurvivor* S, FFly& T, float Dt);
	static void Wave(AEyeSurvivor* S, const FVector& From, const FVector& Dir, float Damage, bool bMine, bool bThird);
};
