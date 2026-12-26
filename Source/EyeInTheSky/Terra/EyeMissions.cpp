// EYE IN THE SKY - L'INIZIO GUIDATO e LE MISSIONI DI FAZIONE (vedi EyeMissions.h).
#include "Terra/EyeMissions.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeSfx.h"
#include "Space/EyeTerraSpace.h"
#include "Space/EyeSpacePirates.h"
#include "Net/EyeNetTypes.h"
#include "EngineUtils.h"
#include "Misc/ConfigCacheIni.h"

namespace EyeMissions
{
	namespace
	{
		enum class EKind : uint8 { Tutorial, Kills, Siege, Crates, Pirate, Planet };

		// l'inizio guidato: un passo alla volta
		enum ETut : int32 { T_Ship = 0, T_Helm, T_Space, T_Pirate, T_Planet, T_Done };

		struct FState
		{
			bool bInit = false;
			int32 Tut = T_Ship;
			EKind Kind = EKind::Tutorial;
			int32 Goal = 0;        // quanti ne servono
			int32 Start = 0;       // il contatore quando e' cominciata
			int32 Have = 0;        // a che punto sei
			int32 Reward = 0;      // denti d'oro
			int32 Planet = 0;      // la missione "pianeta": dove eri quando e' cominciata
			int32 Points = 0;      // punti della tua fazione
			int32 Done = 0;        // missioni fatte
			float Pause = 0.f;     // dopo una missione, un attimo prima della prossima
			float Check = 0.f;
			bool bPirateSeen = false;
		};
		FState S;

		const TCHAR* Section = TEXT("EyeInTheSky");

		void Save()
		{
			if (!GConfig) { return; }
			GConfig->SetInt(Section, TEXT("TutorialStep"), S.Tut, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("FactionPoints"), S.Points, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}

		void Load()
		{
			S.bInit = true;
			if (GConfig)
			{
				GConfig->GetInt(Section, TEXT("TutorialStep"), S.Tut, GGameUserSettingsIni);
				GConfig->GetInt(Section, TEXT("FactionPoints"), S.Points, GGameUserSettingsIni);
			}
			S.Tut = FMath::Clamp(S.Tut, 0, (int32)T_Done);
			// le prove automatiche ricominciano sempre da capo (e non scrivono niente)
			if (FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { S.Tut = T_Ship; }
			S.Kind = S.Tut < T_Done ? EKind::Tutorial : EKind::Kills;
			S.Pause = S.Tut < T_Done ? 0.f : 4.f;
			if (S.Tut >= T_Done) { S.Kind = EKind::Tutorial; S.Goal = -1; }   // la prima missione si sceglie dopo la pausa
		}

		bool AnyPirateBeaten(const UWorld* W)
		{
			for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It)
			{
				if (It->IsDisabled() || It->IsCaptured() || It->IsSinking()) { return true; }
			}
			return false;
		}

		int32 PlanetOf(const AEyeSurvivor* P)
		{
			return EyeTerra::PlanetAtWorld(P->GetActorLocation().X);
		}

		void Celebrate(AEyeSurvivor* P, const FString& Text, int32 Teeth, int32 Pts)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeMissions: %s (passo %d, missioni %d)"), *Text, S.Tut, S.Done);
			if (Teeth > 0) { P->GiveItem(EyeItems::Teeth, Teeth); }
			S.Points += Pts;
			P->ShowMessage(Teeth > 0 ? FString::Printf(TEXT("%s  +%d DENTI D'ORO  +%d PUNTI %s"), *Text, Teeth, Pts, EyeFaction::Name(P->GetFaction())) : Text, 4.f, true);
			if (UEyeSfx* Sfx = UEyeSfx::Get(P))
			{
				Sfx->Play2D(TEXT("coins"), 1.f);
				Sfx->Play2D(TEXT("bell"), 0.7f, 1.2f);
			}
			if (!FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { Save(); }
		}

		void PickMission(AEyeSurvivor* P)
		{
			// a giro, con un po' di caso: cosi' si fa un po' di tutto (guerra, raccolta, spazio, viaggi)
			const int32 R = (S.Done + FMath::RandRange(0, 4)) % 5;
			S.Kind = (EKind)((int32)EKind::Kills + R);
			S.Have = 0;
			switch (S.Kind)
			{
			case EKind::Kills:    S.Goal = FMath::RandRange(5, 10); S.Start = P->GetKills(); S.Reward = S.Goal * 8; break;
			case EKind::Siege:    S.Goal = FMath::RandRange(2, 4);  S.Start = AEyeWar::MyBreaks; S.Reward = S.Goal * 30; break;
			case EKind::Crates:   S.Goal = FMath::RandRange(2, 4);  S.Start = P->CratesOpened; S.Reward = S.Goal * 15; break;
			case EKind::Pirate:   S.Goal = 1; S.bPirateSeen = false; S.Reward = 90; break;
			case EKind::Planet:   S.Goal = 1; S.Planet = PlanetOf(P); S.Reward = 120; break;
			default: break;
			}
			P->ShowMessage(TEXT("NUOVA MISSIONE PER LA TUA FAZIONE (IN ALTO A SINISTRA)"), 3.f);
		}

		FString TutLine(int32 T)
		{
			switch (T)
			{
			case T_Ship:   return TEXT("1/5  SALI SULLA TUA NAVE (SUL TETTO DELLA BASE, O U PER CHIAMARLA)");
			case T_Helm:   return TEXT("2/5  AL TIMONE: F IN PLANCIA (O AL TIMONE DELLA TUA NAVE)");
			case T_Space:  return TEXT("3/5  DECOLLA E SALI FINO ALLO SPAZIO (TIENI SPAZIO)");
			case T_Pirate: return TEXT("4/5  METTI IN AVARIA UNA NAVE PIRATA (Q ED E: LE BORDATE)");
			case T_Planet: return TEXT("5/5  UN ALTRO PIANETA: IN PLANCIA GUARDALO E TIENI J");
			default:       return FString();
			}
		}
	}

	void Restart()
	{
		S = FState();
		S.bInit = true;
	}

	void Tick(AEyeSurvivor* P, float Dt)
	{
		if (!P || P->IsDead() || !P->GetWorld())
		{
			return;
		}
		if (!S.bInit) { Load(); }
		// (Claude di Manu) l'ADDESTRAMENTO e' tolto (Manu: "orribile, toglila"): si parte subito con le missioni della fazione
		if (S.Tut < T_Done) { S.Tut = T_Done; S.Goal = -1; }
		S.Check -= Dt;
		if (S.Check > 0.f) { return; }
		S.Check = 0.25f;   // quattro controlli al secondo bastano
		const UWorld* W = P->GetWorld();
		AEyeTerraBase* Base = AEyeTerraBase::Get(P);

		// --- l'inizio guidato ---
		if (S.Tut < T_Done)
		{
			FVector Off;
			bool bNext = false;
			switch (S.Tut)
			{
			case T_Ship:   bNext = (Base && Base->IsAboard(P->GetActorLocation(), Off)) || P->IsRiding(); break;
			case T_Helm:   bNext = (Base && Base->IsPiloting()) || P->IsRiding(); break;
			case T_Space:  bNext = AEyeTerraSpace::SpaceAlpha(P) > 0.85f; break;
			case T_Pirate: bNext = AnyPirateBeaten(W); break;
			case T_Planet: bNext = PlanetOf(P) != 0; break;
			default: break;
			}
			if (bNext)
			{
				++S.Tut;
				if (S.Tut >= T_Done)
				{
					Celebrate(P, TEXT("ADDESTRAMENTO FINITO! ORA LA TUA FAZIONE TI DA' DELLE MISSIONI"), 100, 50);
					S.Pause = 5.f;
					S.Goal = -1;
				}
				else
				{
					Celebrate(P, TEXT("FATTO!"), 15, 0);
					P->ShowMessage(TutLine(S.Tut), 4.f);
				}
			}
			return;
		}

		// --- le missioni della fazione ---
		if (S.Pause > 0.f)
		{
			S.Pause -= 0.25f;
			return;
		}
		if (S.Goal < 0) { PickMission(P); return; }
		switch (S.Kind)
		{
		case EKind::Kills:    S.Have = P->GetKills() - S.Start; break;
		case EKind::Siege:    S.Have = AEyeWar::MyBreaks - S.Start; break;
		case EKind::Crates:   S.Have = P->CratesOpened - S.Start; break;
		case EKind::Pirate:   S.Have = AnyPirateBeaten(W) ? 1 : 0; break;
		case EKind::Planet:   S.Have = PlanetOf(P) != S.Planet ? 1 : 0; break;
		default: break;
		}
		S.Have = FMath::Max(S.Have, 0);
		if (S.Have >= S.Goal)
		{
			++S.Done;
			Celebrate(P, TEXT("MISSIONE COMPIUTA!"), S.Reward, 10 + S.Reward / 4);
			S.Pause = 6.f;
			S.Goal = -1;
		}
	}

	bool InTraining() { return S.bInit && S.Tut < T_Done; }
	bool IsLive() { return S.bInit && S.Tut >= T_Done && S.Pause <= 0.f && S.Goal >= 0; }

	bool GetPanel(FString& OutTitle, FString& OutLine, float& OutProgress)
	{
		if (!S.bInit)
		{
			return false;
		}
		OutProgress = -1.f;
		if (S.Tut < T_Done)
		{
			OutTitle = TEXT("ADDESTRAMENTO");
			OutLine = TutLine(S.Tut);
			OutProgress = (float)S.Tut / (float)T_Done;
			return true;
		}
		OutTitle = FString::Printf(TEXT("MISSIONE DI FAZIONE   (PUNTI %d)"), S.Points);
		if (S.Pause > 0.f || S.Goal < 0)
		{
			OutLine = TEXT("IN ATTESA DI ORDINI...");
			return true;
		}
		switch (S.Kind)
		{
		case EKind::Kills:    OutLine = FString::Printf(TEXT("ELIMINA I NEMICI DELLA FAZIONE: %d / %d"), S.Have, S.Goal); break;
		case EKind::Siege:    OutLine = FString::Printf(TEXT("SPEGNI GENERATORI O ABBATTI CASERME: %d / %d"), S.Have, S.Goal); break;
		case EKind::Crates:   OutLine = FString::Printf(TEXT("PRENDI LE CASSE DEI NEMICI: %d / %d"), S.Have, S.Goal); break;
		case EKind::Pirate:   OutLine = TEXT("METTI IN AVARIA O CONQUISTA UNA NAVE PIRATA NELLO SPAZIO"); break;
		case EKind::Planet:   OutLine = TEXT("ESPLORA UN ALTRO PIANETA (IN PLANCIA: GUARDALO E TIENI J)"); break;
		default: break;
		}
		OutLine += FString::Printf(TEXT("   PREMIO %d DENTI"), S.Reward);
		OutProgress = S.Goal > 0 ? FMath::Clamp((float)S.Have / (float)S.Goal, 0.f, 1.f) : -1.f;
		return true;
	}
}
