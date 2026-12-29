// EYE IN THE SKY - (Claude delle costruzioni) Gli attrezzi comuni alle forme di EyeFactionHalls: blocchi, mobili che non si toccano,
// niente per aria. La fonderia sta in EyeFactionHalls.cpp, il tempio in EyeFactionTemple.cpp.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeTerraStamp.h"

namespace EyeHalls
{
	struct FKit
	{
		EyeBase::FPlan& P;
		struct FTaken { FBox2f B; int32 Z0, Z1; };
		TArray<FTaken> Taken;

		explicit FKit(EyeBase::FPlan& In) : P(In) {}
		void Start(int32 Half, int32 Top, int32 Floors);
		void Set(int32 X, int32 Y, int32 Z, uint8 T) { if (P.In(X, Y, Z)) { P.Cells[P.Id(X, Y, Z)] = T; } }
		void Box(int32 X0, int32 Y0, int32 Z0, int32 X1, int32 Y1, int32 Z1, uint8 T);
		void Pad(int32 X, int32 Y, uint8 T) { if (P.In(X, Y, 0)) { P.Pad[(X + P.Box) + (Y + P.Box) * P.W()] = T; } }
		static float Rnd(int32 A, int32 B, int32 K = 0);
		/** Lo stesso numero visto dall'altra parte: y a sinistra (S = -1) o a destra (S = 1) dell'asse. */
		static int32 Side(int32 S, int32 Y) { return S > 0 ? Y : -1 - Y; }
		/** Un mobile, se c'e' posto: appoggiato, non dentro un blocco ne' addosso a un altro. */
		bool Prop(uint8 Kind, float X, float Y, int32 Z, float Yaw);
		/** Niente blocchi per aria. Torna quanti ne ha tolti. */
		int32 Prune();
	};

	// la fonderia dei Seguaci (EyeFactionHalls.cpp)
	struct FForgeDim
	{
		int32 H, Nave, Floors, Roof, Xa, Xs, Edge, Door, DoorHigh, Top;
		float Rt, Tx, Rc;   // la torre: raggio e centro; il raggio delle ciminiere
		explicit FForgeDim(int32 Size);
		float TowerR(int32 Z) const { return Rt * (1.f - 0.32f * FMath::Clamp((Z - 8) / (float)(Top - 8), 0.f, 1.f)); }
		/** Lo spessore del muro: sotto e' piu' sottile, cosi' si gira attorno al crogiolo. */
		static float Thick(int32 Z) { return Z < 6 ? 1.6f : 2.f; }
	};

	// il tempio dei Fedeli (EyeFactionTemple.cpp)
	struct FTempleDim
	{
		int32 H, Fl, High, Sw, Xt, Cap, Bays;
		float R, Rc, Xc;     // la sala; la cella a terra e il suo centro
		explicit FTempleDim(int32 Size);
		/** Il centro dei tre anelli e il raggio di quello di fuori. */
		float HaloZ() const { return Fl + High + 1.f; }
		float HaloR() const { return R + 5.f; }
	};
	void BuildTemple(EyeBase::FPlan& P, int32 Size);
	int32 CheckTemple(const EyeBase::FPlan& P, int32 Size, const TBitArray<>& Seen);
	void TempleCradles(int32 Size, TArray<FCradle>& Out);

	// il nido dei Fnord (EyeFactionNest.cpp)
	struct FNestDim
	{
		int32 H, Door, Rise, Loft, X2, Ramp;     // meta' lato, meta' bocca, rialzo della regina, soppalco (0: non c'e'), dove comincia, le rampe
		float High, Wm, K, Xb, Xf, Qx, Egg;      // alto, meta' largo, scala della regina, coda e bocca, dove sta lei, a che distanza le uova
		explicit FNestDim(int32 Size);
		/** Quanto e' grossa la bestia in quel punto, 0..1. */
		float Wide(float X) const;
		/** Dentro il corpo, ristretto di In blocchi (negativo: allargato). */
		bool Within(float X, float Y, float Z, float In) const;
	};
	void BuildNest(EyeBase::FPlan& P, int32 Size);
	int32 CheckNest(const EyeBase::FPlan& P, int32 Size, const TBitArray<>& Seen);
	void NestCradles(int32 Size, TArray<FCradle>& Out);
	void QueenCells(int32 Size, TArray<FIntVector>& Out);
}
