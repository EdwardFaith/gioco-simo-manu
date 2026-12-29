// EYE IN THE SKY - (Claude di Simo) GLI ATTACCHI DI FAZIONE, chiesti da Simo.
//
// FNORD: niente armi ne' braccia. Le falci sono l'arma principale (posto 4), da lontano sputano acido: vola ad arco e dove cade lascia una
// pozza che brucia chi ci sta dentro e scioglie i blocchi. FEDELI: niente armi. Dalle due mani partono magie di luce che bucano i muri e
// colpiscono chi c'e' dietro. SEGUACI: armi e piccone, come prima. Ogni posto (1-8) e' un attacco diverso, al posto dell'arma.
// I soldati fanno le stesse cose: AEyeTerraDirector::FireRite. Le pozze stanno in AEyeTerraDirector (SpillAcid).
#pragma once

#include "CoreMinimal.h"

class AEyeVoxelWorld;

namespace EyeFactionShot
{
	struct FAttack
	{
		const TCHAR* Name;
		float Rate; int32 Pellets; float Damage; float Spread; bool bAuto; int32 Mag; float Reload; float Recoil;
		float Pierce;   // Fedeli: quanti cm di muro buca
		float Hole;     // Fedeli: quanto e' largo il buco (raggio)
		float Throw;    // Fnord: a che velocita' parte lo sputo
		float Pool;     // Fnord: il raggio della pozza
		float Explode;
		float Zoom;     // il campo visivo mirando (0: quello normale)
		uint8 Kind;     // EyeShotFx::EKind
		const TCHAR* Sound;
		uint8 Act = 0;   // le classi (Terra/EyeRobotArms.cpp, Terra/EyeClassKit.cpp): cosa fa quest'arma
	};
	/** Le armi nel braccio dei robot: Shoot un colpo dritto, le altre sono mosse loro. */
	enum EAct : uint8 { Shoot = 0, Hammer, Pour, Lob, Push, Tag, Claw, Mend,
		LanceThrow, Scale, Chains, Feather, HaloBlade, StarFall, Voice, Bell, Organ,          // Fedeli
		Blades, LarvaRun, Silk, Wire, Dart, Spit, TickBug, Needle, Rivet, Gatling, NumAct };                          // Fnord
	/** L'attacco di quel posto, o niente se si usano le armi. Kind: la classe (1..3, vedi AEyeSurvivor::KitKind): tre armi e basta. */
	EYEINTHESKY_API const FAttack* Get(int32 Faction, int32 Slot, int32 Kind = 0);
	EYEINTHESKY_API FLinearColor ArmColor(uint8 Act);
	/** Che colpo e' per chi lo prende (EyeImpact::EHit). */
	EYEINTHESKY_API uint8 ArmBlow(uint8 Act);
	EYEINTHESKY_API FLinearColor Color(int32 Faction);

	/** La luce buca il muro da At verso Dir. Quanti cm ha attraversato, o -1 se il muro e' piu' spesso di Max (o non si rompe). */
	EYEINTHESKY_API float Bore(AEyeVoxelWorld* W, const FVector& At, const FVector& Dir, float Max, float Radius);

	/** Per la rete (FEyeNetShot::Gun). */
	constexpr uint8 NetHoly = 230, NetAcid = 231, NetArm = 232, NetWeb = 244;
	inline uint8 NetFor(int32 Faction) { return Faction == 1 ? NetHoly : (Faction == 2 ? NetAcid : NetArm); }
	constexpr float AcidGravity = 700.f;
}
