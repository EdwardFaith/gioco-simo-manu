// EYE IN THE SKY - (Claude di Manu) I GENERALI IA e LA MEMORIA IN DUE.
//
// I GENERALI IA: ogni fazione ha 60 generali, "giocatori" del computer con la loro flotta. Sono numeri sulla mappa
// della guerra (li muove chi ospita, si salvano con la guerra): vanno dove la loro fazione attacca, difendono le
// citta' attaccate, bombardano le truppe nemiche dove nessuno guarda, perdono la flotta e la rifanno nella capitale.
// Dove si combatte davvero (vicino a un giocatore) diventano NAVI VERE: al massimo 6 per battaglia, divise fra le
// fazioni che ci sono (Space/EyeSpacePirates: la stessa nave delle flotte dei pirati, col nome del generale). Si
// abbattono, e il generale torna a casa a rifarsi la flotta. Nello spazio si incontrano quelli in viaggio.
// Spunto (solo l'idea) dai giochi di strategia con gli ammiragli del computer sulla mappa della galassia.
//
// LA MEMORIA IN DUE: chi e' entrato tiene una copia della storia (Saved/EyeGuerra.sav, ogni 30 s e quando esce).
// Se chi ospita esce, chi resta riparte da solo da quella copia (UEyeSessions) e l'altro rientra da lui. Quando
// uno entra, se la sua storia e' piu' recente di quella di chi ospita, si continua dalla sua.
#include "Terra/EyeWar.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Space/EyeSpacePirates.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraEnemy.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "Engine/DamageEvents.h"

using namespace EyeConquest;

namespace
{
	FEyeNetConquest* AdmState(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}

	FString AdmSavePath() { return FPaths::ProjectSavedDir() / (EyeFrontline::Playing() ? TEXT("EyeGuerraConquista.sav") : TEXT("EyeGuerra.sav")); }

	uint32 AdmHash(uint32 X)
	{
		X ^= X >> 16; X *= 0x7feb352dU; X ^= X >> 15; X *= 0x846ca68bU; X ^= X >> 16;
		return X;
	}
}

// ----------------------------------------------------------------------
// I nomi
// ----------------------------------------------------------------------
FString AEyeWar::AiGeneralName(int32 Id)
{
	static const TCHAR* Eye[] = { TEXT("VESPERO"), TEXT("MORDANTE"), TEXT("ISKARIO"), TEXT("CORVO"), TEXT("SCORIA"), TEXT("ABISSO"), TEXT("OBLIO"), TEXT("RUGGINE"), TEXT("FUMO"), TEXT("GHIGNO"), TEXT("NOTTURNO"), TEXT("CENERE") };
	static const TCHAR* Fai[] = { TEXT("AURELIO"), TEXT("SERAFINO"), TEXT("CANDIDO"), TEXT("CELESTE"), TEXT("SOLENNE"), TEXT("LUMINO"), TEXT("GLORIA"), TEXT("BENIGNO"), TEXT("ANGELICO"), TEXT("CORONATO"), TEXT("SANTINO"), TEXT("ALBA") };
	static const TCHAR* Fno[] = { TEXT("NULLO"), TEXT("ZERO"), TEXT("GRIGIO"), TEXT("SILENZIO"), TEXT("CODICE"), TEXT("ECO"), TEXT("OMBRA"), TEXT("FILO"), TEXT("NEBBIA"), TEXT("SPORA"), TEXT("BINARIO"), TEXT("CIFRA") };
	static const TCHAR* Rank[] = { TEXT("AMMIRAGLIO"), TEXT("GENERALE"), TEXT("COMANDANTE"), TEXT("GENERALE"), TEXT("CAPITANO") };
	static const TCHAR* Num[] = { TEXT(""), TEXT(" II"), TEXT(" III"), TEXT(" IV"), TEXT(" V") };
	const int32 F = GeneralFaction(Id);
	const int32 K = FMath::Abs(Id) % GeneralsPerFaction;
	const TCHAR* const* L = F == 1 ? Fai : (F == 2 ? Fno : Eye);
	return FString::Printf(TEXT("%s %s%s"), Rank[(K / 12) % 5], L[K % 12], Num[(K / 12) % 5]);
}

int32 AEyeWar::HomeCity(int32 Faction) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return -1; }
	for (int32 c = 0; c < L->Cities.Num(); ++c)
	{
		const FCityInfo& CI = L->Cities[c];
		if (CI.StartOwner == Faction && L->PlanetCities.IsValidIndex(CI.Planet) && L->PlanetCities[CI.Planet].Num() && L->PlanetCities[CI.Planet][0] == c) { return c; }
	}
	for (int32 c = 0; c < L->Cities.Num(); ++c) { if (CityOwner(this, c) == Faction) { return c; } }
	return 0;
}

// ----------------------------------------------------------------------
// All'inizio della guerra: 60 per fazione, sparsi nelle citta' di casa
// ----------------------------------------------------------------------
void AEyeWar::InitGenerals(FEyeNetConquest& S) const
{
	const FLayout* L = EyeConquest::Get(this);
	S.AiGenerals.Reset();
	S.AiGenerals.SetNum(GeneralsPerFaction * 3);
	if (!L || L->Cities.Num() == 0) { return; }
	for (int32 F = 0; F < 3; ++F)
	{
		TArray<int32> Mine;
		for (int32 c = 0; c < L->Cities.Num(); ++c) { if (L->Cities[c].StartOwner == F) { Mine.Add(c); } }
		if (Mine.Num() == 0) { Mine.Add(HomeCity(F)); }
		for (int32 k = 0; k < GeneralsPerFaction; ++k)
		{
			FEyeNetGeneral& G = S.AiGenerals[F * GeneralsPerFaction + k];
			G.City = (int16)Mine[k % Mine.Num()];
			G.To = -1;
			G.Travel = 0;
			G.Fleet = 100;
			G.Wins = 0;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeAdmirals: %d generali IA (%d per fazione)"), S.AiGenerals.Num(), GeneralsPerFaction);
}

// ----------------------------------------------------------------------
// La strategia dei generali (chi ospita, ogni 5 s)
// ----------------------------------------------------------------------
void AEyeWar::UpdateAiGenerals(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || L->Cities.Num() == 0 || S.AiGenerals.Num() != GeneralsPerFaction * 3) { return; }
	const int32 NC = L->Cities.Num();
	// dove vuole andare ogni fazione: le sue offensive (prima quella ordinata dai giocatori), le sue citta' attaccate
	TArray<int32> Attack[3], Defend[3];
	for (int32 F = 0; F < 3; ++F) { if (S.Order.IsValidIndex(F) && L->Cities.IsValidIndex(S.Order[F])) { Attack[F].Add(S.Order[F]); } }
	for (const FEyeNetOffensive& O : S.Offensives) { if (O.Faction < 3 && L->Cities.IsValidIndex(O.City)) { Attack[O.Faction].AddUnique(O.City); } }
	for (int32 c = 0; c < NC; ++c)
	{
		const int32 Own = CityOwner(this, c);
		if (Own < 0 || Own > 2) { continue; }
		for (int32 s = 0; s < Sides; ++s) { if (s != Own && S.Garrison.IsValidIndex(c * Sides + s) && S.Garrison[c * Sides + s] > 0) { Defend[Own].AddUnique(c); break; } }
	}
	// quanti generali stanno andando (o sono) in ogni citta'
	TArray<int32> Assigned;
	Assigned.SetNumZeroed(NC * 3);
	for (int32 i = 0; i < S.AiGenerals.Num(); ++i)
	{
		const FEyeNetGeneral& G = S.AiGenerals[i];
		const int32 C = G.To >= 0 ? G.To : G.City;
		if (G.Fleet > 0 && L->Cities.IsValidIndex(C)) { ++Assigned[C * 3 + GeneralFaction(i)]; }
	}
	for (int32 i = 0; i < S.AiGenerals.Num(); ++i)
	{
		FEyeNetGeneral& G = S.AiGenerals[i];
		const int32 F = GeneralFaction(i);
		if (!L->Cities.IsValidIndex(G.City)) { G.City = (int16)HomeCity(F); G.To = -1; }
		if (G.To >= 0)
		{
			// in viaggio: sullo stesso pianeta in fretta, verso un altro pianeta piu' piano
			const bool bSame = L->Cities[G.City].Planet == L->Cities[G.To].Planet;
			G.Travel = (uint8)FMath::Min(100, G.Travel + (bSame ? 34 : 12));
			if (G.Travel >= 100) { G.City = G.To; G.To = -1; G.Travel = 0; }
			continue;
		}
		if (GenShips.Contains(i)) { continue; }   // e' una nave vera in battaglia: decide la battaglia
		// la flotta si rifa' nelle citta' della sua fazione (da zero ci vogliono un paio di minuti)
		if (G.Fleet < 100 && CityOwner(this, G.City) == F) { G.Fleet = (uint8)FMath::Min(100, G.Fleet + (G.Fleet < 40 ? 4 : 2)); }
		if (G.Fleet < 50 || FMath::FRand() > 0.15f) { continue; }
		// sceglie dove andare: prima gli attacchi (fino a 5 generali per citta'), poi le difese (fino a 3)
		int32 Pick = -1;
		float BestScore = -1.f;
		auto Consider = [&](int32 C, int32 Cap, float Bonus)
		{
			if (C == G.City || Assigned[C * 3 + F] >= Cap) { return; }
			const bool bSame = L->Cities[C].Planet == L->Cities[G.City].Planet;
			const float Sc = Bonus + (bSame ? 2.f : 0.f) + FMath::FRand();
			if (Sc > BestScore) { BestScore = Sc; Pick = C; }
		};
		for (int32 C : Attack[F]) { Consider(C, 5, 3.f); }
		for (int32 C : Defend[F]) { Consider(C, 3, 2.f); }
		if (Pick < 0 && CityOwner(this, G.City) != F && FMath::FRand() < 0.3f) { Pick = HomeCity(F); if (Pick == G.City) { Pick = -1; } }   // solo in casa d'altri: torna
		if (Pick >= 0)
		{
			--Assigned[G.City * 3 + F];
			++Assigned[Pick * 3 + F];
			G.To = (int16)Pick;
			G.Travel = 0;
		}
	}
	// LE BATTAGLIE DEI GENERALI dove nessuno guarda: si cannoneggiano fra loro e bombardano le truppe nemiche
	TArray<int32> Here[3];
	for (int32 c = 0; c < NC; ++c)
	{
		if (Live.Contains(c)) { continue; }
		for (int32 F = 0; F < 3; ++F) { Here[F].Reset(); }
		for (int32 i = 0; i < S.AiGenerals.Num(); ++i)
		{
			const FEyeNetGeneral& G = S.AiGenerals[i];
			if (G.To < 0 && G.City == c && G.Fleet > 0) { Here[GeneralFaction(i)].Add(i); }
		}
		const int32 Tot = Here[0].Num() + Here[1].Num() + Here[2].Num();
		if (Tot == 0) { continue; }
		for (int32 F = 0; F < 3; ++F)
		{
			if (Here[F].Num() == 0) { continue; }
			const int32 Foes = Tot - Here[F].Num();
			// le bombe sulle truppe nemiche (anche i predoni)
			for (int32 s = 0; s < Sides; ++s)
			{
				if (s == F || !S.Garrison.IsValidIndex(c * Sides + s)) { continue; }
				uint16& Gs = S.Garrison[c * Sides + s];
				Gs = (uint16)FMath::Max(0, (int32)Gs - FMath::Min(6, Here[F].Num()));
			}
			if (Foes == 0) { continue; }
			for (int32 i : Here[F])
			{
				FEyeNetGeneral& G = S.AiGenerals[i];
				const float Hit = FMath::Clamp(FMath::FRandRange(3.f, 9.f) * Foes / FMath::Max(1, Here[F].Num()), 1.f, 25.f);
				const int32 NF = FMath::Max(0, (int32)G.Fleet - FMath::RoundToInt(Hit));
				G.Fleet = (uint8)NF;
				if (NF == 0)
				{
					// sconfitto: un nemico qui prende la vittoria, lui torna a casa a rifarsi la flotta
					const int32 Ef = (F + 1 + FMath::RandRange(0, 1)) % 3;
					const int32 Winner = Here[Ef].Num() ? Here[Ef][FMath::RandRange(0, Here[Ef].Num() - 1)] : (Here[(Ef + 1) % 3].Num() ? Here[(Ef + 1) % 3][0] : -1);
					if (Winner >= 0 && Winner != i) { S.AiGenerals[Winner].Wins = (uint16)FMath::Min(60000, S.AiGenerals[Winner].Wins + 1); }
					G.City = (int16)HomeCity(F);
					G.To = -1;
					G.Travel = 0;
				}
			}
		}
	}
}

// ----------------------------------------------------------------------
// Le navi vere dei generali dove si combatte davvero (chi ospita)
// ----------------------------------------------------------------------
void AEyeWar::LiveGeneralShips(FEyeNetConquest& S, float Dt)
{
	GenShipT -= Dt;
	if (GenShipT > 0.f) { return; }
	GenShipT = 1.f;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.AiGenerals.Num() != GeneralsPerFaction * 3) { return; }
	static const bool bNoGen = FParse::Param(FCommandLine::Get(), TEXT("EyeNoGeneralShips"));
	if (bNoGen) { return; }
	AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
	// quelle che ci sono: la battaglia qui e' finita (o non c'e' piu' nessuno a guardare)? Tornano numeri
	for (auto It = GenShips.CreateIterator(); It; ++It)
	{
		AEyeSpacePirateShip* Sh = It.Value().Get();
		if (!Sh || Sh->IsSinking()) { It.RemoveCurrent(); continue; }
		if (!S.AiGenerals.IsValidIndex(It.Key())) { Sh->Destroy(); It.RemoveCurrent(); continue; }
		FEyeNetGeneral& G = S.AiGenerals[It.Key()];
		if (G.To < 0 && G.Fleet > 0 && Live.Contains(G.City)) { continue; }
		G.Fleet = (uint8)FMath::Clamp(FMath::RoundToInt(Sh->GetHealth01() * 100.f), 10, 100);
		Sh->Destroy();
		It.RemoveCurrent();
	}
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const int32 MyF = Me ? (int32)Me->GetFaction() : -1;
	for (int32 C : Live)
	{
		if (!L->Cities.IsValidIndex(C)) { continue; }
		TArray<int32> ByF[3];
		int32 Already = 0;
		for (int32 i = 0; i < S.AiGenerals.Num(); ++i)
		{
			const FEyeNetGeneral& G = S.AiGenerals[i];
			if (G.To >= 0 || G.City != C || G.Fleet < 20) { continue; }
			ByF[GeneralFaction(i)].Add(i);
			if (GenShips.Contains(i)) { ++Already; }
		}
		const int32 K = (ByF[0].Num() ? 1 : 0) + (ByF[1].Num() ? 1 : 0) + (ByF[2].Num() ? 1 : 0);
		if (K == 0) { continue; }
		// solo dove si combatte: generali di due fazioni, o truppe nemiche in citta' (una sola fazione di generali: 3 navi)
		int32 Quota = MaxGeneralShips / FMath::Max(1, K);
		if (K == 1)
		{
			const int32 Own = CityOwner(this, C);
			bool bFight = false;
			for (int32 s = 0; s < Sides && !bFight; ++s) { bFight = s != Own && S.Garrison.IsValidIndex(C * Sides + s) && S.Garrison[C * Sides + s] > 0; }
			Quota = bFight ? MaxGeneralShips / 2 : 0;
		}
		// 6 navi al massimo, divise fra le fazioni che ci sono (due: 3 e 3, tre: 2 a testa)
		const FCityInfo& CI = L->Cities[C];
		for (int32 F = 0; F < 3; ++F)
		{
			TArray<int32>& Li = ByF[F];
			Li.Sort([&S](int32 A, int32 B) { return S.AiGenerals[A].Fleet > S.AiGenerals[B].Fleet; });
			int32 Have = 0;
			for (int32 i : Li) { if (GenShips.Contains(i)) { ++Have; } }
			// arrivate altre fazioni: quelle in piu' tornano numeri (fanno posto)
			for (int32 n = Li.Num() - 1; n >= 0 && Have > Quota; --n)
			{
				TWeakObjectPtr<AEyeSpacePirateShip>* W = GenShips.Find(Li[n]);
				if (!W) { continue; }
				if (AEyeSpacePirateShip* Sh = W->Get()) { S.AiGenerals[Li[n]].Fleet = (uint8)FMath::Clamp(FMath::RoundToInt(Sh->GetHealth01() * 100.f), 10, 100); Sh->Destroy(); }
				GenShips.Remove(Li[n]);
				--Have;
				--Already;
			}
			for (int32 n = 0; n < Li.Num() && Have < Quota && Already < MaxGeneralShips; ++n)
			{
				const int32 Id = Li[n];
				if (GenShips.Contains(Id)) { continue; }
				// il posto di guardia: attorno alla citta', dal lato della sua fazione, alto sopra i tetti
				const int32 Slot = Have + F * 2;
				const float A = (F * 120.f + Have * 38.f + (float)(AdmHash(C * 31u + F) % 40u)) * PI / 180.f;
				const FVector Dir2(FMath::Cos(A), FMath::Sin(A), 0.f);
				const FVector Station = CI.Center() + Dir2 * (CI.Radius() * 0.45f + 4000.f) + FVector(0.f, 0.f, 11000.f + (Slot % 3) * 2200.f);
				const FVector At = Station + Dir2 * 22000.f + FVector(0.f, 0.f, 3000.f);   // arriva da lontano
				FActorSpawnParameters SP;
				SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				AEyeSpacePirateShip* Sh = GetWorld()->SpawnActor<AEyeSpacePirateShip>(AEyeSpacePirateShip::StaticClass(), FTransform(At), SP);
				if (!Sh) { continue; }
				Sh->Setup(Dir2.X >= 0.f ? -1 : 1, Dir2.Y >= 0.f ? -1 : 1, At, (int32)(AdmHash(Id * 7919u + 13u) & 0x7fffffff), false);
				Sh->SetFaction(F, F == MyF);
				Sh->SetGeneral(Id, Station, AiGeneralName(Id), true);
				Sh->Health = Sh->MaxHealth * FMath::Clamp(S.AiGenerals[Id].Fleet / 100.f, 0.3f, 1.f);
				if (Space) { Space->AddNetPirate(Sh); }
				GenShips.Add(Id, Sh);
				++Have;
				++Already;
				Announce(FString::Printf(TEXT("ARRIVA LA NAVE DEL %s DEI %s"), *AiGeneralName(Id), SideName(F)), Station, CI.BattleRadius() + 40000.f);
				UE_LOG(LogTemp, Display, TEXT("EyeAdmirals: nave del generale %d (%s, fazione %d) sopra la citta' %s"), Id, *AiGeneralName(Id), F, *CI.Name);
			}
		}
	}
}

void AEyeWar::OnGeneralShipSunk(int32 Id)
{
	if (EyeNet::IsClient(this)) { return; }
	FEyeNetConquest* S = AdmState(this);
	GenShips.Remove(Id);
	if (!S || !S->AiGenerals.IsValidIndex(Id)) { return; }
	FEyeNetGeneral& G = S->AiGenerals[Id];
	const int32 F = GeneralFaction(Id);
	const int32 Where = G.City;
	G.Fleet = 0;
	G.City = (int16)HomeCity(F);
	G.To = -1;
	G.Travel = 0;
	const FLayout* L = EyeConquest::Get(this);
	const FVector At = (L && L->Cities.IsValidIndex(Where)) ? L->Cities[Where].Center() : FVector::ZeroVector;
	Announce(FString::Printf(TEXT("ABBATTUTA LA NAVE DEL %s DEI %s! TORNA A CASA A RIFARSI LA FLOTTA"), *AiGeneralName(Id), SideName(F)), At, At.IsZero() ? 0.f : 120000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeAdmirals: abbattuta la nave del generale %d"), Id);
}

int32 AEyeWar::PickTravelingGeneral(int32 Faction) const
{
	const FEyeNetConquest* S = AdmState(this);
	if (!S || Faction < 0 || Faction > 2 || S->AiGenerals.Num() != GeneralsPerFaction * 3) { return -1; }
	TArray<int32> Moving, Any;
	for (int32 k = 0; k < GeneralsPerFaction; ++k)
	{
		const int32 i = Faction * GeneralsPerFaction + k;
		const FEyeNetGeneral& G = S->AiGenerals[i];
		if (G.Fleet < 30 || GenShips.Contains(i)) { continue; }
		(G.To >= 0 ? Moving : Any).Add(i);
	}
	const TArray<int32>& Li = Moving.Num() ? Moving : Any;
	return Li.Num() ? Li[FMath::RandRange(0, Li.Num() - 1)] : -1;
}

void AEyeWar::GeneralsAlive(int32 Out[3]) const
{
	Out[0] = Out[1] = Out[2] = 0;
	if (const FEyeNetConquest* S = AdmState(this))
	{
		for (int32 i = 0; i < S->AiGenerals.Num(); ++i) { if (S->AiGenerals[i].Fleet > 0) { ++Out[GeneralFaction(i)]; } }
	}
}

// ----------------------------------------------------------------------
// LA MEMORIA IN DUE
// ----------------------------------------------------------------------
void AEyeWar::ClientStory(float Dt)
{
	const FEyeNetConquest* S = AdmState(this);
	if (!S || S->Owners.Num() == 0 || S->Story == 0) { return; }
	if (EyeFrontline::On(this)) { return; }   // (Claude di Simo) la Conquista e' di chi ospita
	if (!bStoryChecked)
	{
		bStoryChecked = true;
		TArray<uint8> Data;
		FEyeNetConquest Mine;
		if (FFileHelper::LoadFileToArray(Data, *AdmSavePath()) && LoadBytes(Data, Mine) && Mine.Story > S->Story + 30)
		{
			// la mia storia e' piu' recente: la mando a chi ospita, si continua da li'
			if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_OfferWar(Data); }
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { Me->ShowMessage(TEXT("LA TUA STORIA E' LA PIU' RECENTE: SI CONTINUA DA LI'"), 5.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeStory: la mia storia (%lld) e' piu' recente di quella di chi ospita (%lld): la mando"), Mine.Story, S->Story);
			StorySaveT = 25.f;   // prima di salvare la copia aspetto che chi ospita l'abbia presa
		}
		else { UE_LOG(LogTemp, Display, TEXT("EyeStory: si continua la storia di chi ospita (%lld)"), S->Story); }
		return;
	}
	StorySaveT -= Dt;
	if (StorySaveT > 0.f) { return; }
	StorySaveT = 30.f;
	if (!bStoryBackup)
	{
		// la prima volta: la mia guerra da solo resta da parte (EyeGuerra-da-solo.sav), poi tengo la copia della storia comune
		bStoryBackup = true;
		const FString Solo = FPaths::ProjectSavedDir() / TEXT("EyeGuerra-da-solo.sav");
		if (IFileManager::Get().FileExists(*AdmSavePath()) && !IFileManager::Get().FileExists(*Solo)) { IFileManager::Get().Copy(*Solo, *AdmSavePath()); }
	}
	Save();
	UE_LOG(LogTemp, Display, TEXT("EyeStory: copia della storia comune salvata"));
}

void AEyeWar::ServerOfferWar(const TArray<uint8>& Data)
{
	if (EyeNet::IsClient(this)) { return; }
	FEyeNetConquest* SP = AdmState(this);
	FEyeNetConquest N;
	if (!SP || !LoadBytes(Data, N)) { UE_LOG(LogTemp, Warning, TEXT("EyeStory: storia arrivata non valida")); return; }
	if (N.Story <= SP->Story + 30) { UE_LOG(LogTemp, Display, TEXT("EyeStory: la storia arrivata (%lld) non e' piu' recente della mia (%lld)"), N.Story, SP->Story); return; }
	for (TPair<int32, TWeakObjectPtr<AEyeSpacePirateShip>>& It : GenShips) { if (It.Value.IsValid()) { It.Value->Destroy(); } }
	GenShips.Reset();
	*SP = N;
	BuildLeft.Reset();
	TakeF.Reset();
	GenHPF.Reset();
	Waves.Reset();
	SaveTimer = 2.f;
	Announce(TEXT("SI CONTINUA LA STORIA PIU' RECENTE: QUELLA DI CHI E' APPENA ENTRATO"));
	UE_LOG(LogTemp, Display, TEXT("EyeStory: presa la storia di chi e' entrato (%lld)"), N.Story);
}

void AEyeTerraController::Server_OfferWar_Implementation(const TArray<uint8>& Data)
{
	if (Data.Num() > 256 * 1024) { return; }
	if (AEyeWar* W = AEyeWar::Get(this)) { W->ServerOfferWar(Data); }
}

// ----------------------------------------------------------------------
// -EyeGeneralsTest: nella capitale arrivano i generali di due fazioni nemiche e uno amico; le navi vere (al massimo 6,
// divise), una abbattuta (il generale torna a casa), la storia salvata e riletta
// ----------------------------------------------------------------------
void AEyeWar::GeneralsTest(float Dt, AEyeSurvivor* Me)
{
	GenTestT += Dt;
	FEyeNetConquest* S = AdmState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || GenTestT < 10.f || S->AiGenerals.Num() != GeneralsPerFaction * 3) { return; }
	const int32 Mine = (int32)Me->GetFaction();
	const int32 C = HomeCity(Mine);
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Gen_%s"), N), true, false); };
	auto Look = [Me](const FVector& At) { const FRotator R = (At - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
	static float T0 = 0.f;
	if (GenTestStep == 0)
	{
		const FCityInfo& CI = L->Cities[C];
		Me->Teleport(CI.Center() + FVector(CI.Radius() + 2500.f, 0.f, 200.f));   // fuori dalle case: si vede il cielo
		int32 Put[3] = { 0, 0, 0 };
		const int32 Want[3] = { Mine == 0 ? 2 : 4, Mine == 1 ? 2 : 4, Mine == 2 ? 2 : 4 };
		for (int32 i = 0; i < S->AiGenerals.Num(); ++i)
		{
			const int32 F = GeneralFaction(i);
			if (Put[F] >= Want[F]) { continue; }
			FEyeNetGeneral& G = S->AiGenerals[i];
			G.City = (int16)C; G.To = -1; G.Travel = 0; G.Fleet = 100;
			++Put[F];
		}
		int32 Alive[3];
		GeneralsAlive(Alive);
		UE_LOG(LogTemp, Display, TEXT("EyeGeneralsTest: generali vivi %d %d %d; nella citta' %s: %d %d %d"), Alive[0], Alive[1], Alive[2], *CI.Name, Put[0], Put[1], Put[2]);
		T0 = GenTestT; ++GenTestStep;
	}
	else if (GenTestStep == 1 && GenTestT - T0 > 8.f)
	{
		int32 Per[3] = { 0, 0, 0 };
		AEyeSpacePirateShip* First = nullptr;
		for (const TPair<int32, TWeakObjectPtr<AEyeSpacePirateShip>>& It : GenShips) { if (It.Value.IsValid()) { ++Per[GeneralFaction(It.Key)]; if (!First) { First = It.Value.Get(); } } }
		UE_LOG(LogTemp, Display, TEXT("EyeGeneralsTest: navi vere %d (fazioni %d %d %d, massimo %d)"), GenShips.Num(), Per[0], Per[1], Per[2], MaxGeneralShips);
		if (First) { Look(First->GetCenter()); }
		T0 = GenTestT; ++GenTestStep;
	}
	else if (GenTestStep == 2 && GenTestT - T0 > 1.f) { Shot(TEXT("1navi")); T0 = GenTestT; ++GenTestStep; }
	else if (GenTestStep == 3 && GenTestT - T0 > 12.f)
	{
		Shot(TEXT("2battaglia"));
		for (const TPair<int32, TWeakObjectPtr<AEyeSpacePirateShip>>& It : GenShips)
		{
			if (AEyeSpacePirateShip* Sh = It.Value.Get()) { UE_LOG(LogTemp, Display, TEXT("EyeGeneralsTest: %s vita %.0f%%"), *AiGeneralName(It.Key), Sh->GetHealth01() * 100.f); }
		}
		// ne abbatto una
		for (const TPair<int32, TWeakObjectPtr<AEyeSpacePirateShip>>& It : GenShips)
		{
			if (AEyeSpacePirateShip* Sh = It.Value.Get())
			{
				const int32 Id = It.Key;
				Sh->Sink(true);
				UE_LOG(LogTemp, Display, TEXT("EyeGeneralsTest: abbattuta la nave di %s: flotta %d, citta' %d (casa %d)"), *AiGeneralName(Id), S->AiGenerals[Id].Fleet, S->AiGenerals[Id].City, HomeCity(GeneralFaction(Id)));
				break;
			}
		}
		T0 = GenTestT; ++GenTestStep;
	}
	else if (GenTestStep == 4 && GenTestT - T0 > 3.f)
	{
		S->Story = FDateTime::UtcNow().ToUnixTimestamp();
		Save();
		TArray<uint8> Data;
		FEyeNetConquest N;
		const bool bOk = FFileHelper::LoadFileToArray(Data, *AdmSavePath()) && LoadBytes(Data, N);
		int32 Same = 0;
		for (int32 i = 0; bOk && i < N.AiGenerals.Num() && i < S->AiGenerals.Num(); ++i) { Same += (N.AiGenerals[i].City == S->AiGenerals[i].City && N.AiGenerals[i].Fleet == S->AiGenerals[i].Fleet) ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeGeneralsTest: salvata e riletta %d (%d byte), generali %d uguali %d, storia %lld"), bOk ? 1 : 0, Data.Num(), N.AiGenerals.Num(), Same, N.Story);
		T0 = GenTestT; ++GenTestStep;
	}
	else if (GenTestStep == 5 && GenTestT - T0 > 1.f) { FGenericPlatformMisc::RequestExit(false); }
}

// ----------------------------------------------------------------------
// (Claude di Manu) I GUNDAM DELLE FAZIONI (Terra/EyeVehicle: il tipo Mech): uno per fazione, davanti al palazzo del governo
// della sua capitale. Senza pilota fa la guardia e spara agli stranieri; lo guida chi e' della sua fazione. Distrutto,
// dopo 5 minuti ne arriva un altro. Li fa nascere chi ospita (sono veicoli: arrivano a tutti).
// ----------------------------------------------------------------------
FVector AEyeWar::MechPost(int32 Faction) const
{
	const FLayout* L = EyeConquest::Get(this);
	const int32 C = HomeCity(Faction);
	if (!L || !L->Cities.IsValidIndex(C)) { return FVector::ZeroVector; }
	const FCityInfo& CI = L->Cities[C];
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		if (Pt.Kind == EPointKind::Government) { return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).Vector() * (Pt.Half + 1600.f) + FRotator(0.f, Pt.BarracksYaw + 90.f, 0.f).Vector() * 900.f; }
	}
	return CI.Center();
}

void AEyeWar::UpdateMechs(float Dt)
{
	MechT -= Dt;
	if (MechT > 0.f) { return; }
	MechT = 3.f;
	static const bool bNo = FParse::Param(FCommandLine::Get(), TEXT("EyeNoMechs"));
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (bNo || !W || !EyeConquest::Get(this)) { return; }
	AEyeVehicle* Have[3] = { nullptr, nullptr, nullptr };
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->IsMech()) { Have[FMath::Clamp(It->GetMechFaction(), 0, 2)] = *It; } }
	TArray<AEyeSurvivor*> Players;
	EyeNet::Survivors(this, Players);
	// (Claude di Simo) LE CANNONIERE: una per fazione. Quella della fazione di chi ospita alla sua base (accanto al deposito), le altre
	// vicino al gundam della loro capitale. Distrutta o lasciata sola lontano, dopo 5 minuti ne arriva una nuova al suo posto.
	AEyeVehicle* Gun[3] = { nullptr, nullptr, nullptr };
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (It->IsGunship()) { Gun[FMath::Clamp(It->GetMechFaction(), 0, 2)] = *It; } }
	static const bool bGunTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCannonieraTest"));
	for (int32 F = 0; F < 3 && !bGunTest; ++F)
	{
		if (AEyeVehicle* V = Gun[F])
		{
			bool bSomeone = V->HasDriver();
			for (const AEyeSurvivor* P : Players) { if (P && FVector::Dist2D(P->GetActorLocation(), V->GetActorLocation()) < 30000.f) { bSomeone = true; } }
			GunWreckT[F] = V->IsWrecked() ? GunWreckT[F] + 3.f : 0.f;
			GunAloneT[F] = bSomeone ? 0.f : GunAloneT[F] + 3.f;
			if (GunWreckT[F] >= 300.f || GunAloneT[F] >= 300.f) { V->Destroy(); GunWreckT[F] = GunAloneT[F] = 0.f; }
			continue;
		}
		FVector Post = MechPost(F);
		EyeTerra::FPlace HB;
		if (W->GetGen().HomeBunker(HB) && (int32)HB.Faction == F) { Post = FVector((HB.Center.X + 140.f) * EyeTerra::VoxelSize, (HB.Center.Y - 20.f) * EyeTerra::VoxelSize, HB.Ground * EyeTerra::VoxelSize); }
		if (Post.IsZero()) { continue; }
		bool bNear = false;
		for (const AEyeSurvivor* P : Players) { if (P && FVector::Dist2D(P->GetActorLocation(), Post) < 20000.f) { bNear = true; } }
		FVector Ground;
		if (!bNear || !AEyeVehicle::FindGunshipSpot(this, Post, Ground)) { continue; }
		if (AEyeVehicle::SpawnGunship(GetWorld(), F, Ground, 180.f)) { UE_LOG(LogTemp, Display, TEXT("EyeGunship: la cannoniera dei %s e' pronta a %s (%.0f m dal suo posto)"), SideName(F), *Ground.ToCompactString(), FVector::Dist2D(Ground, Post) / 100.f); }
	}
	for (int32 F = 0; F < 3; ++F)
	{
		if (AEyeVehicle* V = Have[F])
		{
			if (!V->IsWrecked()) { MechWreckT[F] = 0.f; continue; }
			MechWreckT[F] += 3.f;
			if (MechWreckT[F] < 300.f) { continue; }
			V->Destroy();   // il rottame se lo portano via: ne arriva un altro
			MechWreckT[F] = 0.f;
			continue;
		}
		const FVector Post = MechPost(F);
		if (Post.IsZero()) { continue; }
		// solo se qualcuno e' vicino (li' il mondo e' pronto, se no cadrebbe nel vuoto)
		bool bNear = false;
		for (const AEyeSurvivor* P : Players) { if (P && FVector::Dist2D(P->GetActorLocation(), Post) < 25000.f) { bNear = true; } }
		if (!bNear || !W->IsGeneratedAt(Post) || !W->IsAreaReady(Post, 1)) { continue; }
		FVector Ground = Post;
		Ground.Z = W->GroundZ(Post) + 5.f;
		const float Yaw = (EyeConquest::Get(this)->Cities[HomeCity(F)].Center() - Post).Rotation().Yaw + 180.f;   // guarda fuori dalla citta'
		if (AEyeVehicle* V = AEyeVehicle::SpawnMech(GetWorld(), F, Ground, Yaw))
		{
			V->MakeArmy(EyeTeam::FactionFirst + F, true, Ground, SideColor(F));
			UE_LOG(LogTemp, Display, TEXT("EyeMech: il gundam dei %s e' di guardia alla capitale (%s)"), SideName(F), *Ground.ToCompactString());
		}
	}
}

// -EyeMechTest: i tre gundam in fila davanti a te (foto), poi sali sul tuo, cammini, salti e spari (foto, log)
void AEyeWar::MechTest(float Dt, AEyeSurvivor* Me)
{
	MechTestT += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || MechTestT < 14.f) { return; }
	static TWeakObjectPtr<AEyeVehicle> Mechs[3];
	static FVector Start;
	static float T0 = 0.f;
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mech_%s"), N), true, false); };
	const int32 Mine = (int32)Me->GetFaction();
	if (MechTestStep == 0)
	{
		const FVector Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector(), Rt = FRotator(0.f, Me->GetView().Yaw + 90.f, 0.f).Vector();
		for (int32 F = 0; F < 3; ++F)
		{
			FVector At = Me->GetActorLocation() + Fw * 2600.f + Rt * (F - 1) * 600.f;
			At.Z = W->GroundZ(At) + 5.f;
			Mechs[F] = AEyeVehicle::SpawnMech(GetWorld(), F, At, Me->GetView().Yaw + 180.f);
		}
		Me->SetView(Me->GetView().Yaw, 8.f);
		UE_LOG(LogTemp, Display, TEXT("EyeMechTest: tre gundam %d %d %d"), Mechs[0].IsValid() ? 1 : 0, Mechs[1].IsValid() ? 1 : 0, Mechs[2].IsValid() ? 1 : 0);
		T0 = MechTestT; ++MechTestStep;
	}
	else if (MechTestStep == 1 && MechTestT - T0 > 3.f) { Shot(TEXT("1tre")); T0 = MechTestT; ++MechTestStep; }
	else if (MechTestStep == 2 && MechTestT - T0 > 1.f)
	{
		// uno di un'altra fazione non ti fa salire; il tuo si'
		AEyeVehicle* Other = Mechs[(Mine + 1) % 3].Get();
		if (Other) { Other->Enter(Me); }
		UE_LOG(LogTemp, Display, TEXT("EyeMechTest: sul gundam di un'altra fazione: salito %d (deve essere 0)"), Me->GetDriving() == Other ? 1 : 0);
		if (AEyeVehicle* V = Mechs[Mine].Get()) { V->Enter(Me); Start = V->GetActorLocation(); }
		UE_LOG(LogTemp, Display, TEXT("EyeMechTest: sul mio gundam: salito %d"), (Mechs[Mine].IsValid() && Me->GetDriving() == Mechs[Mine].Get()) ? 1 : 0);
		if (AEyeVehicle* V = Mechs[Mine].Get()) { V->SetScripted(1.f, 0.2f); }
		T0 = MechTestT; ++MechTestStep;
	}
	else if (MechTestStep == 3 && MechTestT - T0 > 4.f)
	{
		AEyeVehicle* V = Mechs[Mine].Get();
		Shot(TEXT("2guida"));
		if (V) { UE_LOG(LogTemp, Display, TEXT("EyeMechTest: ha camminato %.0f m"), FVector::Dist2D(Start, V->GetActorLocation()) / 100.f); V->SetScripted(0.f, 0.f); V->FireCannon(); }
		T0 = MechTestT; ++MechTestStep;
	}
	else if (MechTestStep == 4 && MechTestT - T0 > 0.15f) { Shot(TEXT("3cannone")); T0 = MechTestT; ++MechTestStep; }
	else if (MechTestStep == 5 && MechTestT - T0 > 2.f)
	{
		if (AEyeVehicle* V = Mechs[Mine].Get()) { V->Exit(); }
		// li guardo da fuori, di lato
		if (AEyeVehicle* V = Mechs[Mine].Get())
		{
			FVector At = V->GetActorLocation() + V->GetActorRightVector() * 1800.f + V->GetActorForwardVector() * 900.f;
			At.Z = W->GroundZ(At) + 5.f;
			Me->Teleport(At);
			const FRotator R = (V->GetActorLocation() + FVector(0, 0, 450.f) - Me->GetEye()).Rotation();
			Me->SetView(R.Yaw, R.Pitch);
		}
		T0 = MechTestT; ++MechTestStep;
	}
	else if (MechTestStep == 6 && MechTestT - T0 > 1.5f) { Shot(TEXT("4fianco")); T0 = MechTestT; ++MechTestStep; }
	else if (MechTestStep == 7 && MechTestT - T0 > 1.f)
	{
		// un nemico lo prende a cannonate finche' crolla
		if (AEyeVehicle* V = Mechs[(Mine + 1) % 3].Get())
		{
			for (int32 i = 0; i < 40 && !V->IsWrecked(); ++i) { FPointDamageEvent Ev; Ev.Damage = 120.f; Ev.HitInfo.ImpactPoint = V->GetActorLocation() + FVector(0, 0, 300.f + i * 10.f); V->TakeDamage(120.f, Ev, nullptr, Me); }
			UE_LOG(LogTemp, Display, TEXT("EyeMechTest: il gundam nemico distrutto %d"), V->IsWrecked() ? 1 : 0);
		}
		T0 = MechTestT; ++MechTestStep;
	}
	else if (MechTestStep == 8 && MechTestT - T0 > 1.f) { Shot(TEXT("5rottame")); T0 = MechTestT; ++MechTestStep; }
	else if (MechTestStep == 9 && MechTestT - T0 > 1.f) { FGenericPlatformMisc::RequestExit(false); }
}

// -EyeAITest: quattro banditi davanti a te. Uno ti vede e chiama gli altri (log); poi uno ti tira una granata (foto in volo e scoppio)
void AEyeWar::AITest(float Dt, AEyeSurvivor* Me)
{
	AITestT += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	if (!W || !D || AITestT < 14.f) { return; }
	static TArray<TWeakObjectPtr<AEyeTerraEnemy>> Foes;
	static float T0 = 0.f;
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("AI_%s"), N), true, false); };
	const FVector Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector(), Rt = FRotator(0.f, Me->GetView().Yaw + 90.f, 0.f).Vector();
	if (AITestStep == 0)
	{
		for (int32 k = 0; k < 4; ++k)
		{
			FVector At = Me->GetActorLocation() + Fw * (1700.f + (k / 2) * 300.f) + Rt * ((k % 2) ? 250.f : -250.f);
			At.Z = W->GroundZ(At) + 5.f;
			if (AEyeTerraEnemy* E = D->SpawnEnemy(EEyeEnemyKind::Bandit, At)) { E->SetTeam(EyeTeam::Bandits, true); Foes.Add(E); }
		}
		Me->SetView(Me->GetView().Yaw, -4.f);
		T0 = AITestT; ++AITestStep;
	}
	else if (AITestStep == 1 && AITestT - T0 > 1.5f)
	{
		if (Foes.Num() > 0 && Foes[0].IsValid()) { Foes[0]->Alert(Me->GetActorLocation()); }
		int32 N = 0;
		for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Foes) { N += (E.IsValid() && E->IsAlerted()) ? 1 : 0; }
		UE_LOG(LogTemp, Display, TEXT("EyeAITest: uno ha visto, in allarme %d su %d (chiama i compagni)"), N, Foes.Num());
		T0 = AITestT; ++AITestStep;
	}
	else if (AITestStep == 2 && AITestT - T0 > 1.f)
	{
		FVector At = Me->GetActorLocation() + Fw * 500.f;
		if (Foes.Num() > 1 && Foes[1].IsValid()) { Foes[1]->ThrowGrenade(At); }
		T0 = AITestT; ++AITestStep;
	}
	else if (AITestStep == 3 && AITestT - T0 > 0.5f) { Shot(TEXT("1granata")); T0 = AITestT; ++AITestStep; }
	else if (AITestStep == 4 && AITestT - T0 > 0.95f) { Shot(TEXT("2scoppio")); T0 = AITestT; ++AITestStep; }
	else if (AITestStep == 5 && AITestT - T0 > 6.f)
	{
		Shot(TEXT("3combattono"));
		UE_LOG(LogTemp, Display, TEXT("EyeAITest: vita dopo la granata e lo scontro %.0f"), Me->GetHealth());
		T0 = AITestT; ++AITestStep;
	}
	else if (AITestStep == 6 && AITestT - T0 > 1.f) { FGenericPlatformMisc::RequestExit(false); }
}
