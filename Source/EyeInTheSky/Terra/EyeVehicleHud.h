// EYE IN THE SKY - (Claude di Simo) IL QUADRO DEL MEZZO CHE GUIDI, stile "SAGOMA" (scelto con Simo).
//
// Lo schermo resta libero: in basso a sinistra la SAGOMA del mezzo (dall'alto, o di spalle per i robot) con ogni parte
// colorata secondo il danno, l'arma che spara che si accende e la velocita'; in basso a destra le ARMI con il tasto e la
// ricarica. Vale per jeep, auto, carro, gundam, cannoniera, colossi, navetta e nave-casa (Terra/EyeVehicleHud.cpp).
#pragma once

#include "CoreMinimal.h"

/** Una parte della sagoma: un poligono convesso (-1..1, Y in giu'). */
struct FEyeRidePart
{
	TArray<FVector2D> P;
	float Hurt = 0.f;       // 0 nuova, 1 distrutta
	float Fire = 0.f;       // 1 sta sparando adesso
	bool bGone = false;     // saltata via
	bool bWeapon = false;
	bool bPlain = false;    // solo disegno (ruote, vele)
};

struct FEyeRideGun
{
	FString Name, Key;
	float Ready = 1.f;      // 1 carica
	float Fire = 0.f;
	bool bGone = false;
};

struct FEyeRideInfo
{
	FString Name, Status;
	FLinearColor Color = FLinearColor(0.48f, 0.94f, 0.85f);
	float Hull = 1.f;       // 0..1
	float Shield = -1.f;    // 0..1 (-1: non ce l'ha)
	float Energy = -1.f;
	float Kmh = 0.f;
	float Alt = -1.f;       // metri (-1: sta a terra)
	bool bAlarm = false;
	TArray<FEyeRidePart> Parts;
	TArray<FEyeRideGun> Guns;

	FEyeRidePart& Poly(std::initializer_list<FVector2D> L, float Hurt, float RotDeg = 0.f, const FVector2D& Pivot = FVector2D::ZeroVector)
	{
		FEyeRidePart& A = Parts.AddDefaulted_GetRef();
		A.Hurt = Hurt;
		for (const FVector2D& V : L) { A.P.Add(Pivot + (V - Pivot).GetRotated(RotDeg)); }
		return A;
	}
	FEyeRidePart& Rect(float X0, float Y0, float X1, float Y1, float Hurt, float RotDeg = 0.f, const FVector2D& Pivot = FVector2D::ZeroVector)
	{
		return Poly({ FVector2D(X0, Y0), FVector2D(X1, Y0), FVector2D(X1, Y1), FVector2D(X0, Y1) }, Hurt, RotDeg, Pivot);
	}
	FEyeRidePart& Disc(float X, float Y, float R, float Hurt, int32 N = 12)
	{
		FEyeRidePart& A = Parts.AddDefaulted_GetRef();
		A.Hurt = Hurt;
		for (int32 i = 0; i < N; ++i) { const float An = 2.f * PI * (i + 0.5f) / N; A.P.Add(FVector2D(X + FMath::Cos(An) * R, Y + FMath::Sin(An) * R)); }
		return A;
	}
	void Gun(const TCHAR* InName, const TCHAR* Key, float Ready, float Fire, bool bGone = false)
	{
		FEyeRideGun& G = Guns.AddDefaulted_GetRef();
		G.Name = InName; G.Key = Key; G.Ready = FMath::Clamp(Ready, 0.f, 1.f); G.Fire = FMath::Clamp(Fire, 0.f, 1.f); G.bGone = bGone;
	}
};
