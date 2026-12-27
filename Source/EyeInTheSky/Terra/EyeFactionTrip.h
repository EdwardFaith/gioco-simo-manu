// EYE IN THE SKY - (Claude di Simo) I VIAGGI NELLO SPAZIO, uno da soli e uno di squadra per fazione (scelti da Simo il 26/12/2026: "falli tutti").
//   Seguaci: 1A il caccia e l'anello di salto     1B il treno corazzato sulle rotaie di luce
//   Fedeli:  2A le ali e l'aureola gigante         2B la cattedrale volante
//   Fnord:   3A il verme stellare (di squadra)     3B l'uovo sparato dall'alveare (da soli)
// Si parte dalla mappa 3D (M) nella Conquista: pianeta scelto e puntino. La nave madre resta alla campagna.
// Ogni computer muove il SUO giocatore; gli altri sentono la partenza (FEyeNetShot, Gun = Net) e vedono il mezzo attorno a lui. In quello di
// squadra chi e' della fazione entro 18 metri parte insieme.
#pragma once

#include "CoreMinimal.h"

class AEyeSurvivor;
struct FEyeNetShot;

struct EYEINTHESKY_API FEyeTrip
{
	static constexpr uint8 Net = 251;      // 251 da soli, 252 di squadra
	static constexpr float Wait = 45.f;
	static const TCHAR* Name(int32 Faction, bool bSquad);
	static bool Allowed(const AEyeSurvivor* S);
	/** Parte verso quel punto (di un altro pianeta o di questo). Falso: non si puo', e dice perche'. */
	static bool Start(AEyeSurvivor* S, const FVector& To, bool bSquad);
	static bool Busy(const AEyeSurvivor* S);
	static float Cooldown(const AEyeSurvivor* S);
	static void Tick(AEyeSurvivor* S, float Dt);
	static void Heard(AEyeSurvivor* S, const FEyeNetShot& Shot);

private:
	struct FState;
	static FState& State(const AEyeSurvivor* S);
	static void Begin(AEyeSurvivor* S, const FVector& From, const FVector& To, bool bSquad, AEyeSurvivor* Lead, float Turn);
	static void Build(AEyeSurvivor* S, FState& T);
	static void Finish(AEyeSurvivor* S, FState& T, bool bArrived);
	static void Test(AEyeSurvivor* S);
};
