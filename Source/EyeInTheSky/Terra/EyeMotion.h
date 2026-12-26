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

	// --- (Astra) impulsi, colpo in mischia, stati del corpo (aria, muro, atterraggio) e passo a due segmenti uguali ---
	inline float Pulse(float t,float a,float peak,float b)
	{
		return Ease((t-a)/(peak-a))*(1.f-Ease((t-peak)/(b-peak)));
	}
	inline float Follow(float current,float target,float rate,float dt)
	{
		return target+(current-target)*std::exp(-rate*dt);
	}
	struct Attack
	{
		// (Claude di Manu) tre colpi di fila diversi: 0 di traverso dall'alto a destra, 1 di rovescio da sinistra, 2 la mazzata a due mani, 3 il montante
		float Wind,Hit,Finish;
		int Style;
		float Mix(const float (&K)[4][3]) const { return K[Style][0]*Wind+K[Style][1]*Hit+K[Style][2]*Finish; }
		explicit Attack(float remaining,int style=0) : Style(style<0||style>3?0:style)
		{
			const float t=.42f-remaining;
			Wind=Pulse(t,0,.115f,.197f);
			Hit=Pulse(t,.114f,.2f,.32f);
			Finish=Pulse(t,.195f,.28f,.42f);
		}
		float Pitch() const { static const float K[4][3]={{49,-31,-41},{16,-20,-24},{66,-40,-52},{-58,14,60}}; return Mix(K); }
		float Twist() const { static const float K[4][3]={{-30,9,34},{46,-10,-46},{-6,2,5},{-16,6,14}}; return Mix(K); }
		float Roll() const { static const float K[4][3]={{26,-12,-30},{-38,0,34},{4,0,-3},{22,-8,-26}}; return Mix(K); }
		// in prima persona: di quanto si sposta l'arma (avanti, destra, su) e di quanto gira di lato
		float Side() const { static const float K[4][3]={{-8,-6,-20},{-48,4,50},{0,0,0},{-18,4,16}}; return Mix(K); }
		float Ahead() const { static const float K[4][3]={{-6,14,7},{-3,12,4},{-8,17,9},{-4,15,7}}; return Mix(K); }
		float Right() const { static const float K[4][3]={{6,-4,-11},{-11,-2,8},{-2,-3,-3},{8,-4,-10}}; return Mix(K); }
		float Up() const { static const float K[4][3]={{5,-1,-7},{1,2,-1},{9,-2,-11},{-14,2,11}}; return Mix(K); }
	};
	struct State
	{
		float Air=0, Wall=0, Landing=0, DownSpeed=0, Rise=0, Run=0;
		bool WasAir=false;
		void Update(float dt,float vertical,bool air,bool climbing,bool sprint)
		{
			const bool freefall=air && !climbing;
			if (freefall && vertical<0) { DownSpeed=std::fmax(DownSpeed,-vertical); }
			if (!freefall)
			{
				if (WasAir && !climbing) { Landing=Unit((DownSpeed-100.f)/740.f); }
				DownSpeed=0;
			}
			WasAir=freefall;
			Landing*=std::exp(-10.f*dt);
			Air=Follow(Air,freefall?1.f:0.f,16.f,dt);
			Rise=Follow(Rise,Unit(.5f+vertical/900.f),14.f,dt);
			Wall=Follow(Wall,climbing?1.f:0.f,18.f,dt);
			Run=Follow(Run,sprint && !freefall && !climbing?1.f:0.f,9.f,dt);
		}
	};
	// Two equal links reach the ankle target. The supporting ankle travels
	// backwards at ground speed; the returning ankle clears the floor.
	struct Leg { float Hip,Knee; };
	inline Leg Step(float phase,float amount,float run,float drop,float length)
	{
		const float stride=(30.f+run*10.f)*Unit(amount);
		const float lift=std::fmax(0.f,std::cos(phase));
		const float x=stride*std::sin(phase);
		const float z=std::fmax(12.f,2.f*length-1.2f-drop-lift*lift*(17.f+run*13.f)*Unit(amount));
		const float half=std::acos(Unit(std::sqrt(x*x+z*z)/(2.f*length)))*57.29578f;
		return {std::atan2(x,z)*57.29578f+half,-2.f*half};
	}
	inline float CycleRate(float speed,float sprint)
	{
		return 6.2831853f*std::fmin(speed,1200.f)/(142.f+.21f*speed+32.f*sprint);
	}
}
