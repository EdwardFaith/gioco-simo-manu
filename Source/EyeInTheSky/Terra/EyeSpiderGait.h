#pragma once
// EYE IN THE SKY - (Claude di Manu) LE ZAMPE DEI FNORD COME QUELLE DI UN RAGNO VERO. Manu, 27/12/2026.
// Ogni zampa ha l'anca e il ginocchio. Il piede sta PIANTATO nel mondo mentre il corpo ci passa sopra; quando resta troppo indietro la
// zampa scatta in avanti, alta e veloce, e si ripianta. Tre zampe per volta, alternate, le davanti un attimo prima delle dietro.
// Da fermo ogni tanto una zampa tasta il terreno. Lo usano il giocatore (FEyeAvatar), i soldati (AEyeTerraEnemy) e, senza memoria, la folla (Solve).
#include "CoreMinimal.h"
#include "Terra/EyeMotion.h"

namespace EyeSpider
{
	/** Le misure della zampa (Tools/cacciatrice_blender.py: GINOCCHIO e la punta) con la scala di ogni classe: 0 la cacciatrice, 1 Regina, 2 Vedova, 3 Parassita. */
	struct FGeom
	{
		FVector2f Knee, Tip; float A0, B0, La, Lb;
		explicit FGeom(int32 Kind)
		{
			static const FVector2f G[4] = { FVector2f(1.f, 1.f), FVector2f(1.176f, 0.9918f), FVector2f(0.92f, 0.9904f), FVector2f(0.80f, 1.0178f) };
			const FVector2f S = G[FMath::Clamp(Kind, 0, 3)];
			Knee = FVector2f(48.f, 52.f) * S; Tip = FVector2f(84.f, -73.f) * S;
			const FVector2f T = Tip - Knee;
			La = Knee.Size(); Lb = T.Size();
			A0 = FMath::RadiansToDegrees(FMath::Atan2(Knee.Y, Knee.X)); B0 = FMath::RadiansToDegrees(FMath::Atan2(T.Y, T.X));
		}
	};
	inline const FGeom& Geom(int32 Kind) { static const FGeom G[4] = { FGeom(0), FGeom(1), FGeom(2), FGeom(3) }; return G[FMath::Clamp(Kind, 0, 3)]; }
	inline float Side(int32 i) { return i < 3 ? -1.f : 1.f; }
	/** Dove guarda la zampa a riposo (gradi). */
	inline float RestYaw(int32 i) { static const float A[3] = { 46.f, 96.f, 141.f }; return Side(i) * A[i % 3]; }

	struct FPose { FRotator Hip = FRotator::ZeroRotator; float Knee = 0.f; };
	/** Dal piede (rispetto all'anca) agli angoli: il ginocchio sta sempre in alto. */
	inline FPose Solve(const FGeom& G, const FVector& Foot, float RestYawDeg)
	{
		FPose P;
		const float H = float(Foot.Size2D()), Z = float(Foot.Z);
		const float Yaw = H > 6.f ? FMath::RadiansToDegrees(FMath::Atan2(float(Foot.Y), float(Foot.X))) : RestYawDeg;
		const float D = FMath::Clamp(FMath::Sqrt(H * H + Z * Z), FMath::Abs(G.Lb - G.La) + 2.f, G.La + G.Lb - 1.f);
		const float Up = FMath::Atan2(Z, H) + FMath::Acos(FMath::Clamp((G.La * G.La + D * D - G.Lb * G.Lb) / (2.f * G.La * D), -1.f, 1.f));
		const FVector2f K(G.La * FMath::Cos(Up), G.La * FMath::Sin(Up));
		const float Low = FMath::RadiansToDegrees(FMath::Atan2(Z - K.Y, H - K.X));
		const float Fem = FMath::RadiansToDegrees(Up) - G.A0;
		P.Hip = FRotator(Fem, Yaw, 0.f); P.Knee = FRotator::NormalizeAxis(Low - G.B0 - Fem);
		return P;
	}
}

struct FEyeSpiderGait
{
	FVector Foot[6], From[6], To[6];      // nel mondo
	float Swing[6] = { -1.f, -1.f, -1.f, -1.f, -1.f, -1.f };   // -1 piantata, 0..1 in volo
	float High[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	EyeSpider::FPose Out[6];
	float Bob = 0.f, BobV = 0.f, Tap = 2.f, Len = 0.16f;
	int32 Turn = 0;
	bool bSet = false;
	/** Quanto il corpo si inclina col terreno sotto i sei piedi (gradi), da dare al corpo PRIMA di chiamare Tick. */
	FRotator Tilt = FRotator::ZeroRotator;

	/** Frame: il corpo nel mondo (compresa la scala). Hips: le sei anche in quel corpo. Floor: a che altezza del corpo sta il terreno.
	    Ground(P, Z): l'altezza vera del terreno sotto P, se c'e'. Air: 0 a terra, 1 in volo. */
	void Tick(float Dt, const FTransform& Frame, const FVector (&Hips)[6], float Floor, const FVector& Vel, int32 Kind, float Air, float Clock, TFunctionRef<bool(const FVector&, float&)> Ground)
	{
		const EyeSpider::FGeom& G = EyeSpider::Geom(Kind);
		const float Sc = FMath::Max(0.1f, float(Frame.GetScale3D().X)), Speed = float(Vel.Size());
		const bool bFlat = Frame.GetUnitAxis(EAxis::Z).Z > 0.8;
		FVector Rest[6];
		float Far[2] = { 0.f, 0.f };
		bool bFly[2] = { false, false };
		for (int32 i = 0; i < 6; ++i)
		{
			const float Y = FMath::DegreesToRadians(EyeSpider::RestYaw(i));
			Rest[i] = Frame.TransformPosition(FVector(Hips[i].X + FMath::Cos(Y) * G.Tip.X, Hips[i].Y + FMath::Sin(Y) * G.Tip.X, Floor));
			if (!bSet || FVector::DistSquared(Foot[i], Rest[i]) > FMath::Square(320.f * Sc)) { Foot[i] = Rest[i]; Swing[i] = -1.f; }
			const int32 T = Team(i);
			if (Swing[i] > -1.f) { bFly[T] = true; } else { Far[T] = FMath::Max(Far[T], float(FVector::Dist(Foot[i], Rest[i]))); }
		}
		bSet = true;
		if (Air > 0.6f) { for (int32 i = 0; i < 6; ++i) { Foot[i] = Rest[i]; Swing[i] = -1.f; } }
		else if (!bFly[0] && !bFly[1])
		{
			// tocca all'altro terzetto; da fermo solo se si e' girato o spinto
			const int32 T = Far[Turn] > 8.f * Sc ? Turn : 1 - Turn;
			Len = FMath::Lerp(0.19f, 0.088f, FMath::Clamp(Speed / 650.f, 0.f, 1.f));
			if (Far[T] > (Speed > 25.f ? FMath::Clamp(Speed * Len * 0.30f, 5.f, 30.f) : 15.f) * Sc)
			{
				for (int32 i = 0; i < 6; ++i) { if (Team(i) == T) { Lift(i, 0.f - 0.16f * (i % 3), Rest[i], Vel, bFlat, Ground, Sc); } }
				Turn = 1 - T; Tap = FMath::FRandRange(1.2f, 4.f);
			}
			else if ((Tap -= Dt) < 0.f)
			{
				// tasta il terreno con una zampa sola, piu' spesso con quelle davanti
				const int32 i = (FMath::RandBool() ? 0 : FMath::RandRange(0, 2)) + (FMath::RandBool() ? 3 : 0);
				Len = 0.24f; Lift(i, 0.f, Rest[i] + Frame.TransformVectorNoScale(FVector(FMath::FRandRange(-6.f, 16.f), FMath::FRandRange(-9.f, 9.f), 0.f)) * Sc, FVector::ZeroVector, bFlat, Ground, Sc);
				Tap = FMath::FRand() < 0.4f ? 0.3f : FMath::FRandRange(1.f, 4.5f);
			}
		}
		const FVector Up = Frame.GetUnitAxis(EAxis::Z);
		for (int32 i = 0; i < 6; ++i)
		{
			if (Swing[i] > -1.f)
			{
				Swing[i] += Dt / Len;
				const float U = FMath::Clamp(Swing[i], 0.f, 1.f);
				// si stacca di scatto, passa alta, pugnala il terreno
				Foot[i] = FMath::Lerp(From[i], To[i], EyeMotion::Ease(U)) + Up * High[i] * FMath::Pow(FMath::Sin(PI * FMath::Pow(U, 0.8f)), 0.85f);
				if (Swing[i] >= 1.f) { Swing[i] = -1.f; Foot[i] = To[i]; BobV -= 9.f + High[i] * 0.25f; }
			}
			FVector L = Frame.InverseTransformPosition(Foot[i]);
			if (Air > 0.01f)
			{
				// in volo: raccolte, che remano piano
				const float Y = FMath::DegreesToRadians(EyeSpider::RestYaw(i) * 0.96f), R = G.Tip.X * 0.86f;
				L = FMath::Lerp(L, FVector(Hips[i].X + FMath::Cos(Y) * R, Hips[i].Y + FMath::Sin(Y) * R, Hips[i].Z - 38.f + 9.f * FMath::Sin(Clock * 7.f + i * 1.7f)), Air);
			}
			Out[i] = EyeSpider::Solve(G, L - Hips[i], EyeSpider::RestYaw(i));
		}
		EyeMotion::Spring(Bob, BobV, 0.f, 16.f, Dt);
		Slope(Dt, Frame, bFlat && Air < 0.3f);
	}

private:
	float TiltP = 0.f, TiltPV = 0.f, TiltR = 0.f, TiltRV = 0.f;
	/** Il piano che passa meglio per i sei piedi: davanti piu' alti = il muso sale, destra piu' alta = si inclina a sinistra. */
	void Slope(float Dt, const FTransform& Frame, bool bOn)
	{
		float P = 0.f, R = 0.f;
		if (bOn)
		{
			const FVector Fw = Frame.GetUnitAxis(EAxis::X).GetSafeNormal2D(), Rt(-Fw.Y, Fw.X, 0.f);
			FVector C = FVector::ZeroVector, At[6];
			for (int32 i = 0; i < 6; ++i) { At[i] = Swing[i] > -1.f ? To[i] : Foot[i]; C += At[i] / 6.f; }
			float XX = 1.f, XZ = 0.f, YY = 1.f, YZ = 0.f;
			for (const FVector& A : At)
			{
				const FVector V = A - C;
				const float X = float(V | Fw), Y = float(V | Rt), Z = float(V.Z);
				XX += X * X; XZ += X * Z; YY += Y * Y; YZ += Y * Z;
			}
			P = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(XZ / XX)) * 0.85f, -28.f, 28.f);
			R = FMath::Clamp(-FMath::RadiansToDegrees(FMath::Atan(YZ / YY)) * 0.85f, -24.f, 24.f);
		}
		EyeMotion::Spring(TiltP, TiltPV, P, 9.f, Dt); EyeMotion::Spring(TiltR, TiltRV, R, 9.f, Dt);
		Tilt = FRotator(TiltP, 0.f, TiltR);
	}
	static int32 Team(int32 i) { return (i % 3 + (i >= 3 ? 1 : 0)) % 2; }
	void Lift(int32 i, float Late, const FVector& Rest, const FVector& Vel, bool bFlat, TFunctionRef<bool(const FVector&, float&)> Ground, float Sc)
	{
		From[i] = Foot[i];
		To[i] = Rest + Vel * Len * 1.55f;   // dove sara' il corpo quando il piede tocca, piu' mezzo passo
		float Z = 0.f;
		if (bFlat && Ground(To[i], Z) && FMath::Abs(Z - To[i].Z) < 70.f * Sc) { To[i].Z = Z; }
		High[i] = (9.f + 0.20f * FMath::Min(float(FVector::Dist(From[i], To[i])), 120.f)) * Sc + FMath::Max(0.f, float(To[i].Z - From[i].Z)) * 0.6f;
		Swing[i] = FMath::Min(Late, -0.0001f) > -0.9f ? FMath::Min(Late, -0.0001f) : -0.9f;
	}
};
