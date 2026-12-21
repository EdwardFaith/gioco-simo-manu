#pragma once
#include <cmath>

// Solo posa visiva. Tempi in secondi, distanze in cm, rotazioni in gradi.
namespace EyeMotion
{
	inline float Unit(float X) { return X < 0.f ? 0.f : (X > 1.f ? 1.f : X); }
	inline float Ease(float X) { X = Unit(X); return X*X*(3.f-2.f*X); }
	inline float Blend(float Rate, float Dt) { return 1.f-std::exp(-Rate*Dt); }
	inline float Gesture(float Phase, float Peak)
	{
		return Phase < Peak ? Ease(Phase/Peak) : Ease((1.f-Phase)/(1.f-Peak));
	}

	// Soluzione esatta della molla a smorzamento critico per un bersaglio costante.
	inline void Spring(float& Position, float& Velocity, float Target, float Rate, float Dt)
	{
		const float Offset = Position-Target;
		const float C = Velocity+Rate*Offset;
		const float E = std::exp(-Rate*Dt);
		Position = Target+(Offset+C*Dt)*E;
		Velocity = (Velocity-Rate*C*Dt)*E;
	}

	struct FStep { float Reach, Lift; };
	inline FStep Step(float Radians)
	{
		const float Cycles = Radians/6.28318530718f - 0.25f;
		const float U = Cycles-std::floor(Cycles);
		// Appoggio a velocita' costante, recupero con punta sollevata.
		if (U<0.5f) { return {1.f-4.f*U,0.f}; }
		const float T = 2.f*U-1.f;
		const float Arch = 4.f*T*(1.f-T);
		return {2.f*Ease(T)-1.f,Arch*Arch};
	}

	inline float Support(float Radians)
	{
		const float X = Radians/3.14159265359f;
		return 2.f*std::abs(X-std::floor(X+0.5f));
	}

	struct FLeg { float Hip, Knee, Ankle; };
	inline FLeg Solve(float Forward, float Down, float Thigh, float Shin)
	{
		const float Distance = std::sqrt(Forward*Forward+Down*Down);
		const float D = Distance > Thigh+Shin-0.01f ? Thigh+Shin-0.01f :
			(Distance < std::abs(Thigh-Shin)+0.01f ? std::abs(Thigh-Shin)+0.01f : Distance);
		auto Angle = [](float Cosine) { return std::acos(Cosine>1.f?1.f:(Cosine< -1.f?-1.f:Cosine)); };
		const float Hip = std::atan2(Forward,Down)+Angle((Thigh*Thigh+D*D-Shin*Shin)/(2.f*Thigh*D));
		const float Knee = -Angle((D*D-Thigh*Thigh-Shin*Shin)/(2.f*Thigh*Shin));
		return {Hip*57.29578f,Knee*57.29578f,-(Hip+Knee)*57.29578f};
	}
}
