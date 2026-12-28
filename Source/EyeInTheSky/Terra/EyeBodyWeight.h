#pragma once
// EYE IN THE SKY - (Claude di Manu) IL PESO DEI CORPI. Manu, 28/12/2026: gambe, braccia e ali realistiche per ogni personaggio.
// Solo posa, niente regole: lo usano il giocatore visto da fuori (FEyeAvatar) e i soldati (AEyeTerraEnemy).
//   FEyeWeight  il corpo resta indietro quando parte, va oltre quando frena, si piega in curva, incassa il rinculo
//   FEyeStance  i piedi di chi ha due gambe: seguono i gradini, restano fermi quando il busto si gira e poi rifanno il passo
//   FEyeWings   le ali degli angeli: chiuse a riposo, si aprono per partire, frenare e colpire; battono forte solo quando serve
#include "CoreMinimal.h"
#include "Terra/EyeMotion.h"

namespace EyeWeight
{
	/** Molla che oscilla (Damp < 1 va oltre e torna); passi corti: a pochi fotogrammi al secondo non scoppia. */
	inline void Bounce(float& X, float& V, float Goal, float W, float Damp, float Dt)
	{
		for (float Left = FMath::Min(Dt, 0.12f); Left > 0.f; Left -= 0.012f)
		{
			const float H = FMath::Min(Left, 0.012f);
			V += ((Goal - X) * W * W - 2.f * Damp * W * V) * H;
			X += V * H;
		}
	}
}

struct FEyeWeight
{
	FRotator Body = FRotator::ZeroRotator;   // da sommare al busto
	float Dip = 0.f;                         // quanto si schiaccia (cm)
	float YawRate = 0.f;                     // gradi al secondo, smussati

	/** Vel: velocita' nel corpo (X avanti, Y destra); Yaw: dove guarda nel mondo. */
	void Tick(float Dt, int32 Faction, const FVector& Vel, float Yaw)
	{
		if (Dt <= 0.f) { return; }
		// quanto si piega, quanto e' lenta la molla, quanto rimbalza: il robot e' pesante e rigido, l'angelo galleggia, il ragno e' nervoso
		static const float Give[3] = { 0.034f, 0.050f, 0.020f }, Rate[3] = { 8.5f, 4.2f, 15.f }, Damp[3] = { 0.42f, 0.62f, 0.5f }, Turn[3] = { 0.018f, 0.075f, 0.026f }, Max[3] = { 11.f, 19.f, 8.f };
		const int32 F = FMath::Clamp(Faction, 0, 2);
		const FVector2f V(float(Vel.X), float(Vel.Y));
		if (!bSet || (V - Slow).SizeSquared() > FMath::Square(2600.f)) { bSet = true; Slow = V; LastYaw = Yaw; }
		const float R = FMath::Clamp(FRotator::NormalizeAxis(Yaw - LastYaw) / Dt, -420.f, 420.f);
		LastYaw = Yaw;
		YawRate += (R - YawRate) * EyeMotion::Blend(9.f, Dt);
		const FVector2f Push = V - Slow;                    // quanto sta accelerando
		Slow += Push * EyeMotion::Blend(5.f, Dt);
		const float Go = FMath::Clamp(V.X / 500.f, -1.f, 1.f);
		EyeWeight::Bounce(P, PV, FMath::Clamp(-Push.X * Give[F], -Max[F], Max[F]), Rate[F], Damp[F], Dt);
		EyeWeight::Bounce(L, LV, FMath::Clamp(Push.Y * Give[F] + YawRate * Turn[F] * Go, -Max[F], Max[F]), Rate[F], Damp[F], Dt);
		EyeWeight::Bounce(D, DV, 0.f, F == 0 ? 13.f : 9.f, 0.45f, Dt);
		// il busto arriva un attimo dopo le spalle: la massa che gira
		const float Lag = F == 0 ? -YawRate * 0.020f : (F == 1 ? -YawRate * 0.045f : 0.f);
		Body = FRotator(FMath::Clamp(P, -26.f, 26.f), FMath::Clamp(Lag, -12.f, 12.f), FMath::Clamp(L, -26.f, 26.f));
		Dip = FMath::Clamp(D, -4.f, 12.f);
	}
	/** Il colpo che parte: spinge il busto indietro e giu'. Power 0..1.5 */
	void Recoil(float Power, float Side = 0.f) { PV = FMath::Min(PV + 85.f * Power, 190.f); LV += Side * 38.f * Power; DV = FMath::Min(DV + 26.f * Power, 80.f); }

private:
	FVector2f Slow = FVector2f::ZeroVector;
	float P = 0.f, PV = 0.f, L = 0.f, LV = 0.f, D = 0.f, DV = 0.f, LastYaw = 0.f;
	bool bSet = false;
};

struct FEyeStance
{
	float Up[2] = { 0.f, 0.f };     // quanto e' piu' alto (o piu' basso) il terreno sotto quel piede (0 sinistro, 1 destro)
	float Drop = 0.f;               // il bacino scende finche' il piede piu' basso tocca
	float Yaw = 0.f;                // quanto sono girate le anche rispetto al busto
	bool bStep = false;             // sta rifacendo il passo per rimettersi dritto

	/** Foot: i due piedi nel mondo, all'altezza del suolo dell'attore. Ground(P, Z): l'altezza vera li' sotto. */
	void Tick(float Dt, const FVector (&Foot)[2], float FeetZ, float BodyYaw, float Speed, bool bGround, TFunctionRef<bool(const FVector&, float&)> Ground)
	{
		float Want[2] = { 0.f, 0.f };
		if (bGround)
		{
			for (int32 s = 0; s < 2; ++s)
			{
				float Z = FeetZ;
				if (Ground(Foot[s], Z) && FMath::Abs(Z - FeetZ) < 62.f) { Want[s] = FMath::Clamp(Z - FeetZ, -34.f, 46.f); }
			}
		}
		for (int32 s = 0; s < 2; ++s) { Up[s] += (Want[s] - Up[s]) * EyeMotion::Blend(Want[s] > Up[s] ? 20.f : 12.f, Dt); }
		Drop += (FMath::Max(0.f, -FMath::Min(Want[0], Want[1])) - Drop) * EyeMotion::Blend(10.f, Dt);
		// da fermo i piedi restano dove sono; oltre 38 gradi rifa' il passo
		if (!bSet || !bGround || Speed > 45.f) { Hold = BodyYaw; bStep = false; bSet = true; }
		float Off = FRotator::NormalizeAxis(Hold - BodyYaw);
		if (FMath::Abs(Off) > 62.f) { Off = FMath::Sign(Off) * 62.f; Hold = BodyYaw + Off; }
		if (FMath::Abs(Off) > 38.f) { bStep = true; }
		if (bStep)
		{
			Hold = BodyYaw + Off * (1.f - EyeMotion::Blend(9.f, Dt));
			if (FMath::Abs(Off) < 4.f) { bStep = false; }
		}
		Yaw += (FMath::Clamp(Off, -40.f, 40.f) - Yaw) * EyeMotion::Blend(18.f, Dt);
	}
	void Reset() { *this = FEyeStance(); }

private:
	float Hold = 0.f;
	bool bSet = false;
};

struct FEyeWings
{
	float Heave = 0.f;   // il corpo sale quando le ali spingono giu' (cm)

	/** Speed: orizzontale; Climb: verticale; Strike: 0..1 sta colpendo; bAlert: ha visto qualcuno. */
	void Tick(float Dt, float Speed, float Climb, float Air, float Strike, bool bAlert, bool bDead)
	{
		const float Brake = FMath::Clamp((Was - Speed) / 260.f, 0.f, 1.f);        // sta frenando: ali aperte contro l'aria
		const float Start = FMath::Clamp((Speed - Was) / 260.f, 0.f, 1.f);        // sta partendo: battiti forti
		Was += (Speed - Was) * EyeMotion::Blend(3.2f, Dt);
		const float Go = FMath::Clamp(Speed / 600.f, 0.f, 1.f), Up = FMath::Clamp(Climb / 420.f, 0.f, 1.f);
		const float Want = bDead ? 0.f : FMath::Clamp(FMath::Max3(bAlert ? 0.48f : 0.16f, 0.35f + 0.35f * Go, Air * 0.85f) + 0.5f * Brake + 0.4f * Start + 0.45f * Strike, 0.f, 1.15f);
		EyeWeight::Bounce(Open, OpenV, Want, Want > Open ? 8.5f : 4.6f, 0.58f, Dt);
		// in planata le ali stanno larghe e quasi ferme: si fatica solo per salire e partire
		const float Work = bDead ? 0.f : FMath::Clamp(0.20f + 0.22f * Go + 0.9f * Up + 0.85f * Start + 0.5f * Brake + 0.3f * Air, 0.f, 1.f);
		Effort += (Work - Effort) * EyeMotion::Blend(4.f, Dt);
		Beat = FMath::Fmod(Beat + Dt * (1.5f + 8.2f * Effort), 200.f * PI);
		Heave = -3.2f * Effort * Wave(0) * (0.4f + 0.6f * Open);
		Speed01 = Go;
	}
	/** L'ala: Side +1 destra, -1 sinistra; Tier 0 alta, 1 media, 2 bassa; Own: ognuno i suoi tempi. */
	FQuat Pose(float Side, float Tier) const
	{
		const float B = Wave(Tier), Shut = 1.f - FMath::Clamp(Open, 0.f, 1.15f);
		// chiuse: raccolte dietro la schiena con le punte in giu'; aperte: larghe, le basse un po' meno
		const float Lift = B * (3.5f + 23.f * Effort) * (1.f - 0.2f * Tier) * (0.35f + 0.65f * Open) + 11.f * Open - 13.f * Shut * (1.f - 0.25f * Tier);
		const float Back = 34.f * Shut - 6.f * Open + 7.f * Speed01 - 5.f * Effort * WaveLead(Tier);   // girano in avanti spingendo giu'
		const float Tip = 9.f * Effort * WaveLead(Tier);                                              // la pala si inclina col battito
		return FRotator(Tip, Side * Back, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * Lift));
	}
	float OpenNow() const { return Open; }
	void Seed(float S) { Beat = S; }

private:
	float Beat = 0.f, Open = 0.3f, OpenV = 0.f, Effort = 0.2f, Was = 0.f, Speed01 = 0.f;
	/** Giu' di forza, su piano; ogni piano parte un soffio dopo: le piume non si incrociano. */
	float Wave(float Tier) const { const float X = Beat - Tier * 0.42f; return FMath::Sin(X + 0.55f * FMath::Sin(X)); }
	float WaveLead(float Tier) const { return FMath::Cos(Beat - Tier * 0.42f); }
};
