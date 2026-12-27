// EYE IN THE SKY - (Claude di Simo) LE POSE DELLE ABILITA' DELLE CLASSI (animazioni "spettacolari", scelte da Simo il 27/12/2026).
// Ogni abilita' ha una carica, il momento in cui parte e il ritorno. Una tabella sola per il corpo intero (Net/EyeAvatar), le mani in prima
// persona, la telecamera e i soldati: chi guarda vede la stessa mossa di chi la fa. Code = 0..8 (vedi EyeClassWork).
#pragma once

#include "CoreMinimal.h"

struct FEyeCastPose
{
	float K = 0.f;                        // quanto conta la posa (0 = niente)
	float Up[2] = { 0.f, 0.f };           // braccio sinistro e destro: 0 giu', 90 avanti, 180 in alto
	float Out[2] = { 0.f, 0.f };          // quanto si apre di lato
	float Body = 0.f, Twist = 0.f;        // busto: + indietro, - avanti
	float Drop = 0.f, Rise = 0.f;         // si piega sulle gambe, si alza da terra (cm)
	float Head = 0.f;
	float Hit = 0.f;                      // 0 in carica, 1 da quando parte
};

namespace EyeCast
{
	constexpr int32 Num = 9;
	/** Quanto dura la carica: l'abilita' parte quando finisce. */
	EYEINTHESKY_API float Wind(int32 Code);
	/** Tutta la mossa, dal primo gesto al ritorno. */
	EYEINTHESKY_API float Length(int32 Code);
	EYEINTHESKY_API FEyeCastPose At(int32 Code, float T);
	/** La direzione di un braccio di lunghezza 1 (X avanti, Y a destra, Z in alto). Side: -1 sinistro, 1 destro. */
	EYEINTHESKY_API FVector ArmDir(float Up, float Out, float Side);
	/** Le mani in prima persona: sposta la posa di riposo (telecamera: X avanti, Y a destra, Z in alto). */
	EYEINTHESKY_API void Hand(const FEyeCastPose& P, int32 Side01, FVector& At, FRotator& Rot);
	/** Di quanto si stringe la vista (1 = normale) e quanto entrano le due bande scure (0..1). */
	EYEINTHESKY_API float Zoom(int32 Code, float T);
	EYEINTHESKY_API float Bars(int32 Code, float T);
}
