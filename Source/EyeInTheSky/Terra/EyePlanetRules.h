// EYE IN THE SKY - (Claude di Simo) LE REGOLE SPECIALI DEI PIANETI (decise con Simo, PIANETI.md).
//
// GELO: il calore si consuma (fuochi, tetti e nave lo ridanno); il ghiaccio sottile dei laghi si rompe sotto chi ci resta fermo.
// VELO: i filtri della maschera; sacche di gas che esplodono con spari e botte. BRACE: il fresco (ombra e nave); nelle eruzioni cadono bombe di
// lava, e la lava scioglie i blocchi che tocca. GRAN BANDA e SELVA: le piante bruciano, si tagliano a colpi di lama e ricrescono; su Selva gli
// alberi con gli occhi, se ti guardano a lungo, dicono ai nemici dove sei. OSSARIO: la carne ricresce. ABISSO: ossigeno e maree.
//
// RETE: ogni computer fa le regole attorno al suo giocatore e i blocchi viaggiano da soli (AEyeVoxelWorld::SetVoxel, Detonate). Le sacche di gas
// e le maree sono uguali per tutti (posto e orologio comuni).
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
class AEyeVoxelWorld;

namespace EyePlanetRules
{
	/** L'orologio uguale per tutti i computer della partita. */
	double Clock(const UObject* Ctx);
	/** ABISSO: di quanto e' salito o sceso il mare adesso (uu; 0 sugli altri pianeti). */
	float Tide(const UObject* Ctx, int32 Planet);
	/** Fin dove arriva il mare: sotto questa quota (voxel) la colonna e' allagata. Su GELO anche i laghi ghiacciati, dove il ghiaccio e' rotto. */
	bool IsSea(const UObject* Ctx, const AEyeVoxelWorld* W, int32 X, int32 Y);
	/** L'acqua di Terra e degli altri brucia; quella di Abisso e' mare vero, quella di Gelo toglie il calore. */
	bool IsToxicWater(int32 Planet);

	/** La protezione di chi gioca qui: la consuma e dice quanta vita si perde adesso (Floor = sotto quella vita non scende). */
	float Protect(const UObject* Ctx, AEyeSurvivor* Me, float Dt, int32 Planet, float Storm, bool bShelter, bool bNearHeat, FString& Why, float& Floor);
	/** La barra dell'HUD; falso se qui non serve. */
	bool Meter(const AEyeSurvivor* Me, FString& Label, FLinearColor& Color, float& Value);

	void Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt);
	/** Un blocco e' cambiato (da AEyeVoxelWorld::SetVoxel). */
	void OnVoxel(AEyeVoxelWorld* W, const FIntVector& V, uint8 Old, uint8 New);
	/** Un colpo da A a B: il gas esplode, il fuoco accende le piante (Hit = EyeImpact::EHit). */
	void OnShot(AEyeVoxelWorld* W, const FVector& A, const FVector& B, uint8 Hit);
	void OnBoom(AEyeVoxelWorld* W, const FVector& At, float Radius);
	/** Un colpo di lama: falcia le piante attorno. */
	void OnBlade(AEyeVoxelWorld* W, const FVector& At);
	/** SELVA: la foresta ha visto questo giocatore (chi ospita). */
	void ForestSaw(AEyeSurvivor* Who);
	/** Prova: -EyeRegoleTest -EyeRegola=0..7. */
	void Test(UObject* Ctx, AEyeSurvivor* Me, float Dt);
}
