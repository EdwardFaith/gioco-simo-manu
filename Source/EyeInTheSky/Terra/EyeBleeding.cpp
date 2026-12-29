// EYE IN THE SKY - (Claude di Manu) le ferite e le cure di ogni fazione: vedi EyeBleeding.h.
#include "Terra/EyeBleeding.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace EyeBleeding
{
	namespace
	{
		constexpr float StandTime = 10.f, Reach = 190.f, CircuitLife = 35.f;
		constexpr uint8 AllLimbs = EyeLimb::Arms | EyeLimb::Legs;

		struct FState
		{
			TWeakObjectPtr<UWorld> World;
			uint8 Limbs = 0;
			bool bBleed = false;
			float Drip = 0.f, Look = 0.f, Still = 0.f;
			TMap<uint16, float> Taken;                        // i caduti della folla gia' frugati (il numero si riusa: scade)
			TSet<TWeakObjectPtr<AEyeTerraEnemy>> TakenReal;
			TArray<FVector> Wrecks;
		};
		FState S;

		void Mend(AEyeSurvivor* P, const TCHAR* Text)
		{
			S.bBleed = false;
			P->ShowMessage(Text, 3.f, false);
			if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(TEXT("heal"), 0.9f); }
		}

		/** I circuiti di un nemico abbattuto a portata di mano: presi (una volta sola per corpo). */
		bool TakeCircuit(const AEyeSurvivor* P, FVector& OutAt, float Rad = Reach, AEyeTerraEnemy** OutBody = nullptr, bool bTake = true)
		{
			const FVector At = P->GetActorLocation();
			const float Now = P->GetWorld()->GetTimeSeconds();
			for (int32 i = 0; i < S.Wrecks.Num(); ++i)
			{
				if (FVector::Dist(S.Wrecks[i], At) < Rad) { OutAt = S.Wrecks[i]; if (bTake) { S.Wrecks.RemoveAt(i); } return true; }
			}
			for (TActorIterator<AEyeTerraEnemy> It(P->GetWorld()); It; ++It)
			{
				if (!It->IsDead() || It->GetSoldierFaction() == P->GetFaction() || S.TakenReal.Contains(*It)) { continue; }
				if (FVector::Dist(It->GetActorLocation(), At) > Rad) { continue; }
				if (bTake) { S.TakenReal.Add(*It); }
				if (OutBody) { *OutBody = *It; }
				OutAt = It->GetActorLocation();
				return true;
			}
			for (auto It = S.Taken.CreateIterator(); It; ++It) { if (Now - It->Value > 90.f) { It.RemoveCurrent(); } }
			if (AEyeHorde* H = AEyeHorde::Get(P))
			{
				uint16 Id = 0;
				if (H->FallenNear(At, Rad, P->GetFaction(), [](uint16 K) { return S.Taken.Contains(K); }, Id, OutAt)) { if (bTake) { S.Taken.Add(Id, Now); if (OutBody) { H->Eaten(Id); } } return true; }
			}
			return false;
		}
	}

	bool IsBleeding() { return S.bBleed; }
	float SelfHealTo(const AEyeSurvivor* P) { return S.bBleed ? 0.f : 35.f; }
	bool FindMeal(const AEyeSurvivor* P, FVector& OutAt, AEyeTerraEnemy** OutBody, bool bTake) { return TakeCircuit(P, OutAt, 240.f, OutBody, bTake); }
	void Fed(AEyeSurvivor* P, float Life, bool bLimbs)
	{
		const bool bBled = S.bBleed;
		S.bBleed = false;
		if (bLimbs && P->GetLostLimbs()) { P->RestoreLimbs(); }
		P->Heal(Life);
		if (bBled) { P->ShowMessage(TEXT("MANGIATO: SANGUE FERMATO"), 2.f, false); }
	}
	void AddWreck(const FVector& At) { S.Wrecks.Add(At); }
	void ClearWrecks() { S.Wrecks.Reset(); }

	FString HowTo(int32 Faction)
	{
		switch (Faction)
		{
		case 0:  return TEXT("PRENDI I CIRCUITI DAI NEMICI ABBATTUTI: PASSA SOPRA AI CORPI");
		case 1:  return TEXT("RESTA FERMO 10 SECONDI: TORNANO VITA E PARTI DEL CORPO");
		default: return TEXT("TIENI PREMUTO E SU UN NEMICO, VIVO O MORTO: LO MANGI E TI RIFAI");
		}
	}

	void Tick(AEyeSurvivor* P, float Dt)
	{
		if (!P || !P->GetWorld()) { return; }
		if (S.World.Get() != P->GetWorld()) { S = FState(); S.World = P->GetWorld(); }
		if (P->IsDead()) { S.bBleed = false; S.Limbs = P->GetLostLimbs() & AllLimbs; S.Still = 0.f; return; }
		const uint8 Limbs = P->GetLostLimbs() & AllLimbs;
		if (Limbs & ~S.Limbs) { S.bBleed = true; S.Look = 0.f; }
		if (!Limbs) { S.bBleed = false; }
		S.Limbs = Limbs;

		// il sangue: piu' parti mancano, piu' in fretta se ne va la vita
		if (S.bBleed && !P->bGodMode)
		{
			const int32 N = FMath::CountBits(Limbs);
			P->Heal(-(1.2f + 0.8f * N) * Dt);
			S.Drip -= Dt;
			if (S.Drip <= 0.f)
			{
				S.Drip = 0.45f;
				const FRotator Y(0.f, P->GetActorRotation().Yaw, 0.f);
				const float Z = (Limbs & EyeLimb::Arms) ? 115.f : 55.f, Sd = (Limbs & (EyeLimb::ArmL | EyeLimb::LegL)) ? -24.f : 24.f;
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Blood(P->GetActorLocation() + Y.RotateVector(FVector(0.f, Sd, Z)), Y.RotateVector(FVector(0.f, Sd, -10.f)).GetSafeNormal(), 5, 160.f); }
			}
			if (P->GetHealth() <= 0.5f)
			{
				P->ShowMessage(TEXT("SEI MORTO DISSANGUATO"), 4.f, true);
				P->TakeDamage(200.f, FDamageEvent(), nullptr, nullptr);
				return;
			}
		}

		const bool bNeed = Limbs || S.bBleed || P->GetHealth() < 99.f;
		const int32 F = P->GetFaction();
		if (F == 0 && bNeed && !P->IsRiding())
		{
			S.Look -= Dt;
			FVector From;
			// a chi sta quasi bene i corpi li lascia li': serviranno dopo
			if (S.Look <= 0.f && (Limbs || S.bBleed || P->GetHealth() < 75.f))
			{
				S.Look = 0.35f;
				if (TakeCircuit(P, From))
				{
					S.Look = 0.7f;
					P->Heal(CircuitLife);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Sparks(From + FVector(0, 0, 40), FVector::UpVector, 14, FLinearColor(0.3f, 0.8f, 1.f)); }
					if (S.bBleed) { Mend(P, Limbs ? TEXT("CIRCUITI: SANGUE FERMATO. PRENDINE ALTRI PER RIFARE LE PARTI CHE MANCANO") : TEXT("CIRCUITI: SANGUE FERMATO")); }
					else if (Limbs) { P->RestoreLimbs(); Mend(P, TEXT("CIRCUITI: PARTI DEL CORPO RIFATTE")); }
					else { Mend(P, TEXT("CIRCUITI: +35 VITA")); }
				}
			}
		}
		if (F == 1 && bNeed && !P->IsRiding() && P->GetVelocity().Size() < 12.f)
		{
			S.Still += Dt;
			if (S.Still >= StandTime)
			{
				S.Still = 0.f;
				if (P->GetLostLimbs()) { P->RestoreLimbs(); }
				P->Heal(100.f);
				Mend(P, TEXT("LA LUCE TI HA RIFATTO: VITA E CORPO INTERI"));
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->LightShards(P->GetActorLocation() + FVector(0, 0, 90), 24, FLinearColor(1.f, 0.85f, 0.4f), 350.f); }
			}
		}
		else { S.Still = 0.f; }
	}

	bool GetPanel(const AEyeSurvivor* P, TArray<FString>& Out, float& OutBar)
	{
		Out.Reset();
		OutBar = -1.f;
		if (!P || P->IsDead() || EyeStory::Active()) { return false; }   // (Claude di Manu) in campagna no
		const uint8 L = P->GetLostLimbs() & AllLimbs;
		static const TCHAR* Names[4] = { TEXT("BRACCIO SINISTRO"), TEXT("BRACCIO DESTRO"), TEXT("GAMBA SINISTRA"), TEXT("GAMBA DESTRA") };
		FString Miss;
		for (int32 i = 0; i < 4; ++i) { if (L & (1 << i)) { Miss += (Miss.IsEmpty() ? TEXT("") : TEXT(", ")) + FString(Names[i]); } }
		if (S.bBleed) { Out.Add(TEXT("STAI SANGUINANDO")); }
		if (!Miss.IsEmpty()) { Out.Add(TEXT("TI MANCA: ") + Miss); }
		if (P->GetFaction() == 1 && S.Still > 1.f)
		{
			Out.Add(FString::Printf(TEXT("FERMO COSI': ANCORA %.0f S"), FMath::Max(StandTime - S.Still, 0.f)));
			OutBar = S.Still / StandTime;
		}
		else if (Out.Num() || (P->GetHealth() < 50.f && P->GetFaction() != 2)) { Out.Add(HowTo(P->GetFaction())); }
		return Out.Num() > 0;
	}

	bool Maim(AEyeSurvivor* P)
	{
		if (P->GetLostLimbs() & EyeLimb::ArmL) { return true; }
		static float Next = 0.f;
		const float Now = P->GetWorld()->GetTimeSeconds();
		if (Now < Next && Next - Now < 2.f) { return false; }
		Next = Now + 0.9f;   // in due tempi, come un colpo vero: prima il guscio, poi il braccio
		const FRotator Y(0.f, P->GetView().Yaw, 0.f);
		FPointDamageEvent E;
		E.Damage = 80.f;
		E.ShotDirection = Y.RotateVector(FVector(0.f, 1.f, 0.f));
		E.HitInfo.ImpactPoint = P->GetActorLocation() + Y.RotateVector(FVector(0.f, -26.f, 118.f));
		P->Heal(100.f);
		P->TakeDamage(80.f, E, nullptr, nullptr);
		return (P->GetLostLimbs() & EyeLimb::ArmL) != 0;
	}
}
