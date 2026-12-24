#include "Terra/EyeClimate.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeTerraSpace.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"

using namespace EyeTerra;

namespace
{
	struct FWeather
	{
		float Ash = 0.f;                                   // quante particelle (0..1)
		FLinearColor Color = FLinearColor(0.45f, 0.43f, 0.4f);
		FVector Wind = FVector::ZeroVector;                // uu/s
		float Fall = 1.f;                                  // quanto cadono (negativo: salgono)
		float Size = 1.f;
		float Glow = 0.f;
		float Fog = 1.f;                                   // per quanto si moltiplica la nebbia
	};

	FWeather WeatherOf(int32 Pl, float S)
	{
		FWeather W;
		switch (Pl)
		{
		case 0:   // TERRA: piove (Terra/EyeRain), con un po' di cenere; nelle tempeste storta dal vento
			W.Ash = 0.18f + 0.1f * S; W.Color = FLinearColor(0.42f, 0.4f, 0.38f); W.Fall = 1.4f + S; W.Wind = FVector(250.f, 120.f, 0.f) * S; W.Fog = 1.f + 0.6f * S;
			break;
		case 1:   // RUGGINE: tempeste di sabbia (si vede poco, nient'altro)
			W.Ash = 0.15f + 0.85f * S; W.Color = FLinearColor(0.75f, 0.38f, 0.18f); W.Fall = 0.15f; W.Size = 1.3f; W.Wind = FVector(1100.f, 350.f, 0.f) * (0.2f + S); W.Fog = 1.f + 5.f * S;
			break;
		case 2:   // GRAN BANDA: spore luminose che salgono dalla giungla, nebbia sotto le nubi
			W.Ash = 0.5f; W.Color = FLinearColor(0.35f, 1.f, 0.7f); W.Glow = 1.2f; W.Fall = -0.3f; W.Size = 0.7f; W.Fog = 1.25f + 0.4f * S;
			break;
		case 3:   // CORONA: polvere d'oro nell'aria limpida, sotto gli anelli
			W.Ash = 0.25f; W.Color = FLinearColor(1.f, 0.82f, 0.4f); W.Glow = 0.6f; W.Fall = 0.3f; W.Wind = FVector(150.f, 0.f, 0.f); W.Fog = 0.6f;
			break;
		case 4:   // GELO: neve (bufera quando c'e' tempesta)
			W.Ash = 0.7f + 0.3f * S; W.Color = FLinearColor(0.92f, 0.95f, 1.f); W.Glow = 0.3f; W.Fall = 0.9f + S; W.Size = 1.1f; W.Wind = FVector(200.f, 600.f, 0.f) * S; W.Fog = 1.2f + 1.5f * S;
			break;
		case 5:   // VELO: la foschia gialla e tossica
			W.Ash = 0.7f; W.Color = FLinearColor(0.85f, 0.78f, 0.3f); W.Fall = 0.15f; W.Size = 1.2f; W.Fog = 2.5f + S;
			break;
		case 6:   // BRACE: lapilli (le eruzioni sono le sue tempeste)
			W.Ash = 0.45f + 0.55f * S; W.Color = FLinearColor(1.f, 0.35f, 0.08f); W.Glow = 3.f; W.Fall = 1.5f + 1.5f * S; W.Fog = 1.4f + S;
			break;
		case 7:   // SELVA: polline e umido
			W.Ash = 0.3f; W.Color = FLinearColor(0.6f, 0.8f, 0.35f); W.Glow = 0.4f; W.Fall = 0.2f; W.Size = 0.7f; W.Fog = 1.3f;
			break;
		case 8:   // OSSARIO: l'aria pesante, nebbia densa e polvere d'ossa
			W.Ash = 0.5f; W.Color = FLinearColor(0.7f, 0.6f, 0.58f); W.Fall = 0.2f; W.Fog = 3.f;
			break;
		case 9:   // ABISSO: tempeste marine (pioggia di traverso)
			W.Ash = 0.05f; W.Color = FLinearColor(0.6f, 0.7f, 0.82f); W.Fall = 4.f + 3.f * S; W.Size = 0.7f; W.Wind = FVector(700.f, 200.f, 0.f) * S; W.Fog = 1.f + 2.f * S;
			break;
		case 10:  // FORGIA: faville e fuliggine degli altiforni
			W.Ash = 0.5f + 0.4f * S; W.Color = FLinearColor(1.f, 0.4f, 0.12f); W.Glow = 1.2f; W.Fall = 0.5f; W.Wind = FVector(260.f, 90.f, 0.f); W.Fog = 1.5f;
			break;
		case 11:  // MIRAGGIO: sabbia chiara portata dal vento
			W.Ash = 0.3f + 0.6f * S; W.Color = FLinearColor(0.95f, 0.82f, 0.55f); W.Fall = 0.12f; W.Wind = FVector(650.f, 200.f, 0.f) * (0.3f + S); W.Fog = 0.9f + 2.f * S;
			break;
		case 12:  // TEMPESTA: piove sempre, coi lampi
			W.Ash = 0.05f; W.Fog = 1.4f + S;
			break;
		case 13:  // CINERARIA: cenere che cade come neve
			W.Ash = 0.95f; W.Color = FLinearColor(0.5f, 0.49f, 0.44f); W.Fall = 0.8f; W.Size = 1.15f; W.Fog = 1.6f;
			break;
		case 14:  // AURORA: cristalli di ghiaccio sospesi
			W.Ash = 0.4f; W.Color = FLinearColor(0.7f, 1.f, 0.92f); W.Glow = 0.8f; W.Fall = 0.2f; W.Size = 0.7f; W.Fog = 0.8f;
			break;
		default:
			W.Ash = 0.5f;
			break;
		}
		return W;
	}

	// i pericoli: un colpo ogni tanto, un messaggio ogni tanto
	float HazardAcc = 0.f;
	float HazardMsg = 0.f;
	float HeatCheck = 0.f;
	bool bNearHeat = false;

	bool Sheltered(const UObject* Ctx, AEyeSurvivor* P)
	{
		if (P->IsRiding()) { return true; }
		if (AEyeWingShip::PilotedBy(P)) { return true; }
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(Ctx))
		{
			FVector Off;
			if (B->IsFlying() && B->IsAboard(P->GetActorLocation(), Off)) { return true; }
		}
		return false;
	}

	/** Un fuoco vicino (braci, lampade, fornelli): su Gelo scalda. */
	bool NearHeat(const UObject* Ctx, const FVector& At)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return false; }
		const FIntVector C = AEyeVoxelWorld::ToVoxel(At);
		for (int32 z = -2; z <= 3; ++z)
		for (int32 y = -6; y <= 6; y += 2)
		for (int32 x = -6; x <= 6; x += 2)
		{
			const uint8 T = W->GetVoxel(C + FIntVector(x, y, z)) & 0x7F;
			if (T == Ember || T == Lamp || T == LampShade || T == Hob) { return true; }
		}
		return false;
	}
}

namespace EyeClimate
{
	float Storm(const UObject* Ctx, int32 Planet)
	{
		const UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
		const double T = World ? World->GetTimeSeconds() : 0.0;
		// ogni pianeta col suo ciclo: una tempesta ogni qualche minuto, per circa un quarto del tempo
		const double Ph = T / (150.0 + Planet * 23.0) + Planet * 1.7;
		const float Wave = 0.5f + 0.5f * (float)FMath::Sin(2.0 * PI * Ph);
		static const bool bForce = FParse::Param(FCommandLine::Get(), TEXT("EyeStorm"));
		static const bool bCalm = FParse::Param(FCommandLine::Get(), TEXT("EyeSereno"));   // le prove col sole
		return bCalm ? 0.f : (bForce ? 1.f : FMath::SmoothStep(0.55f, 0.85f, Wave));
	}

	// (Claude di Manu) chi e' bagnato: quanto piove di solito, quanto in tempesta, quanto resta bagnato il suolo
	static FVector3f Water(int32 Pl)
	{
		switch (Pl)
		{
		case 0: return FVector3f(0.5f, 1.f, 1.f);       // Terra
		case 2: return FVector3f(0.f, 0.35f, 0.6f);     // Gran Banda: giungla umida
		case 3: return FVector3f(0.f, 0.f, 0.35f);      // Corona: vasche d'acqua rimaste sul marmo
		case 5: return FVector3f(0.f, 0.f, 0.3f);       // Velo
		case 7: return FVector3f(0.25f, 0.6f, 0.8f);    // Selva
		case 8: return FVector3f(0.f, 0.3f, 0.5f);      // Ossario
		case 9: return FVector3f(0.35f, 1.f, 1.f);      // Abisso
		case 10: return FVector3f(0.f, 0.f, 0.35f);     // Forgia: olio per terra
		case 12: return FVector3f(0.75f, 1.f, 1.f);     // Tempesta
		default: return FVector3f::ZeroVector;
		}
	}
	float Rain(const UObject* Ctx, int32 Planet) { static const bool bCalm = FParse::Param(FCommandLine::Get(), TEXT("EyeSereno")); if (bCalm) { return 0.f; } const FVector3f R = Water(Planet); return FMath::Lerp(R.X, R.Y, Storm(Ctx, Planet)); }
	float Wetness(const UObject* Ctx, int32 Planet) { return Water(Planet).Z; }
	bool Lightning(int32 Planet) { return Planet == 0 || Planet == 9 || Planet == 12; }

	FString WeatherName(int32 Planet, float S)
	{
		const bool bStorm = S > 0.5f;
		switch (Planet)
		{
		case 0: return bStorm ? TEXT("TEMPORALE") : TEXT("PIOGGIA");
		case 1: return bStorm ? TEXT("TEMPESTA DI SABBIA") : TEXT("VENTO ROSSO");
		case 2: return TEXT("SPORE E NEBBIA");
		case 3: return TEXT("SERENO, POLVERE D'ORO");
		case 4: return bStorm ? TEXT("BUFERA DI NEVE") : TEXT("NEVE");
		case 5: return TEXT("ARIA TOSSICA");
		case 6: return bStorm ? TEXT("ERUZIONE") : TEXT("LAPILLI");
		case 7: return TEXT("UMIDO");
		case 8: return TEXT("ARIA PESANTE");
		case 9: return bStorm ? TEXT("TEMPESTA MARINA") : TEXT("PIOGGIA SUL MARE");
		case 10: return TEXT("FAVILLE E FULIGGINE");
		case 11: return bStorm ? TEXT("TEMPESTA DI SABBIA") : TEXT("VENTO CHIARO");
		case 12: return bStorm ? TEXT("TEMPORALE") : TEXT("PIOGGIA SENZA FINE");
		case 13: return TEXT("CENERE");
		case 14: return TEXT("CRISTALLI NELL'ARIA");
		default: return TEXT("");
		}
	}

	void Adjust(const UObject* Ctx, AEyeSurvivor* Player, float Dt, float& InOutFogDensity, float& InOutAsh, FLinearColor& InOutAshColor)
	{
		if (!Player || Player->IsRemoteCopy()) { return; }
		const FVector At = Player->GetActorLocation();
		const int32 Pl = PlanetAtWorld(At.X);
		// fuori dall'aria (in alto, nello spazio) niente tempo
		const float Alt = AEyeTerraSpace::AltitudeOf(Ctx, At);
		const float InAir = 1.f - FMath::SmoothStep(90000.f, 150000.f, Alt);
		if (!InSystem(Pl) || IsMoon(Pl) || InAir <= 0.f)
		{
			InOutAsh = 0.f;
			return;
		}
		const float S = Storm(Ctx, Pl);
		const FWeather W = WeatherOf(Pl, S);
		InOutFogDensity *= FMath::Lerp(1.f, W.Fog, InAir);
		InOutAsh = W.Ash * InAir;   // il pianeta decide quante particelle
		InOutAshColor = W.Color;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
		{
			const float K = FMath::Min(1.f, Dt * 0.7f);
			FX->AshWind = FMath::Lerp(FX->AshWind, W.Wind, K);
			FX->AshFall = FMath::Lerp(FX->AshFall, W.Fall, K);
			FX->AshSize = FMath::Lerp(FX->AshSize, W.Size, K);
			FX->AshGlow = FMath::Lerp(FX->AshGlow, W.Glow, K);
		}

		// --- I PERICOLI (solo Gelo, Velo, Brace) ---
		if (Player->IsDead() || Player->IsInMenu()) { return; }
		HazardMsg -= Dt;
		HeatCheck -= Dt;
		float Hurt = 0.f;
		FString Why;
		const bool bShelter = Sheltered(Ctx, Player);
		if (Pl == 4 && !bShelter)
		{
			if (HeatCheck <= 0.f) { HeatCheck = 0.5f; bNearHeat = NearHeat(Ctx, At); }
			if (!bNearHeat) { Hurt = 1.2f + 1.2f * S; Why = TEXT("FREDDO! CERCA UN FUOCO (BRACI, LAMPADE) O TORNA IN NAVE"); }
		}
		else if (Pl == 5 && !bShelter)
		{
			Hurt = 1.f; Why = TEXT("ARIA TOSSICA! RESTA POCO FUORI DALLA NAVE");
		}
		else if (Pl == 6)
		{
			// la lava sotto i piedi ustiona sempre; il caldo solo allo scoperto
			const AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(Ctx);
			const uint8 Under = VW ? (VW->GetVoxel(AEyeVoxelWorld::ToVoxel(At - FVector(0, 0, 30.f))) & 0x7F) : 0;
			if (Under == Ember) { Hurt = 14.f; Why = TEXT("LAVA! ESCI SUBITO"); }
			else if (!bShelter) { Hurt = 0.8f + 1.2f * S; Why = TEXT("CALDO ESTREMO: NON RESTARE TROPPO ALLO SCOPERTO"); }
		}
		if (Hurt <= 0.f) { HazardAcc = 0.f; return; }
		HazardAcc += Hurt * Dt;
		if (HazardAcc >= 1.f)
		{
			const float D = FMath::FloorToFloat(HazardAcc);
			HazardAcc -= D;
			// per ora non uccide: il freddo, il veleno e il caldo si fermano a 20 (la lava no)
			const bool bLava = Hurt > 10.f;
			if (bLava || Player->GetHealth() - D > 20.f)
			{
				Player->TakeDamage(D, FDamageEvent(), nullptr, nullptr);
			}
		}
		if (HazardMsg <= 0.f)
		{
			HazardMsg = 7.f;
			Player->ShowMessage(Why, 2.5f, false);
		}
	}
}

namespace EyeClimate
{
	float ExposureBias(const UObject* Ctx, const FVector& At)
	{
		const int32 Pl = PlanetAtWorld(At.X);
		const float Alt = AEyeTerraSpace::AltitudeOf(Ctx, At);
		const float InAir = 1.f - FMath::SmoothStep(90000.f, 150000.f, Alt);
		switch (Pl)
		{
		case 2: return -1.1f * InAir;   // GRAN BANDA: giungla luminosa, cielo chiaro
		case 3: return -0.3f * InAir;   // CORONA: polvere d'oro, aria limpida
		default: return 0.f;
		}
	}
}
