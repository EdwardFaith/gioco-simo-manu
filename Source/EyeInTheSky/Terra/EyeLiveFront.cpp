// EYE IN THE SKY - (Claude di Simo) il fronte vivo: vedi EyeLiveFront.h
#include "Terra/EyeLiveFront.h"
#include "Core/EyeAssets.h"
#include "Core/EyeMesh.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeMates.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeConquest;

namespace
{
	using namespace EyeLiveFront;

	constexpr float WoundFor = 30.f, WoundNear = 4500.f;
	constexpr int32 MaxWounded = 3;

	const TCHAR* Voice[3] = { TEXT("COMANDO"), TEXT("IL CORO"), TEXT("LA REGINA") };
	// Le frasi: [evento][fazione], varianti separate da |. {N} nemici abbattuti qui, {L} il posto o il mostro, {S} feriti salvati, {P} caserme prese con te
	const TCHAR* Said[EventNum][3] = {
		/* Arrive   */ { TEXT("Ti vediamo a {L}. I nostri aspettavano te.|{L}, zona di guerra. Tieni la testa bassa."), TEXT("La Luce ti ha portato a {L}. Non e' un caso.|A {L} si combatte e si prega. Tu combatti."), TEXT("Ti sento a {L}. Lo sciame e' con te.|{L} ha un buon odore. Prendila.") },
		/* Streak   */ { TEXT("{N} nemici a terra. Qui stanno prendendo appunti.|Siamo a {N}. Continua cosi'."), TEXT("{N} anime mandate alla Luce per mano tua.|{N}. Il Coro canta il tuo nome."), TEXT("{N} prede. Lo sciame ha mangiato.|Ne conto {N}. Ancora.") },
		/* Breaks   */ { TEXT("Un loro impianto e' saltato! Lo scudo cede, entrate!|Confermato: impianto nemico distrutto."), TEXT("La loro macchina e' muta. Entrate!|Un idolo di ferro e' caduto."), TEXT("Il loro guscio e' rotto. Dentro!|Hanno perso una corazza. Mordi.") },
		/* Taken    */ { TEXT("Bandiera nostra: {L}. Ed e' merito tuo.|Preso l'obiettivo, {L}. Ottimo lavoro."), TEXT("{L}: si accendono le candele, grazie a te.|La Luce entra anche qui: {L}. C'eri tu, alla porta."), TEXT("Un nido nuovo: {L}. Hai aperto tu la strada.|{L}: roba nostra. Lo sciame ti deve questo.") },
		/* TakenFar */ { TEXT("I nostri hanno preso {L}. Tenete il passo.|Bandiera nostra: {L}."), TEXT("Anche {L} ha visto la Luce.|I Fedeli tengono {L}."), TEXT("Lo sciame avanza: {L}.|Un altro nido: {L}.") },
		/* Lost     */ { TEXT("Abbiamo perso {L}. Ripeto, abbiamo perso {L}.|{L} non risponde piu'."), TEXT("E' sceso il buio: {L}.|Ci hanno tolto {L}. Va' a riprendere cio' che e' nostro."), TEXT("Hanno rotto un nido: {L}. Fa male.|Ci hanno strappato {L}.") },
		/* City     */ { TEXT("{L} e' libera! Da qui sentiamo le urla di gioia.|{L} e' tutta nostra. Questa la raccontano ai figli."), TEXT("{L} e' salva! Suonate le campane.|Tutta {L} canta."), TEXT("{L} e' un alveare! Tutto nostro.|{L} intera. Riposa, poi ancora.") },
		/* Monster  */ { TEXT("Un attimo... hai abbattuto {L}?! Qui non ci crede nessuno.|{L} e' a terra. Lo scrivo in rosso."), TEXT("{L}: a terra. Le scritture parlavano di te?|Hai vinto {L}. Che la Luce ti guardi."), TEXT("{L} e' carne, adesso. Magnifico.|Hai ucciso {L}. Sei tu il predatore.") },
		/* Saved    */ { TEXT("Uno dei nostri torna a casa grazie a te.|Il ferito e' in piedi. Sono {S} che ti devono la vita."), TEXT("Lo hai rialzato. E' un miracolo piccolo.|{S} vite restituite. Il Coro ringrazia."), TEXT("Hai ricucito uno di noi. Lo sciame ricorda.|{S} dei miei respirano per te.") },
		/* Left     */ { TEXT("Abbiamo perso un uomo. Non arrivi sempre in tempo.|Un ferito non ce l'ha fatta."), TEXT("Un fratello e' tornato alla Luce.|Una candela si e' spenta."), TEXT("Uno di noi si e' spento.|Un guscio vuoto. Avanti.") },
		/* Report   */ { TEXT("Rapporto: {N} nemici, {P} caserme prese, {S} feriti salvati. Tutto tuo.|Il punto su di te: {N} nemici e {P} caserme. Non male."), TEXT("Il Coro tiene il conto: {N} nemici, {P} caserme, {S} salvati.|{N} nemici e {P} caserme. Il cammino e' giusto."), TEXT("Io conto: {N} prede, {P} nidi, {S} dei nostri salvati.|{N} prede e {P} nidi. Cresci in fretta.") },
		/* Fallen   */ { TEXT("Ti avevamo perso. Bentornato in ascolto.|Di nuovo in piedi. Riprova."), TEXT("La Luce ti ha rimandato indietro.|Non era la tua ora."), TEXT("Sei rinato. Lo sciame non finisce.|Un corpo nuovo. Usalo meglio.") },
		/* SeeShield  */ { TEXT("Quello ha uno scudo. Mira ai piedi, giragli attorno, o usa una granata."), TEXT("Si nasconde dietro una lastra. Colpisci ai piedi, o alle spalle."), TEXT("Ha un guscio davanti. Mordi i piedi, o la schiena.") },
		/* SeeMedic   */ { TEXT("Vedi la croce verde? E' un medico. Prima lui: lo zaino scoppia."), TEXT("Un guaritore. Finche' vive, gli altri si rialzano. Mira allo zaino."), TEXT("Quello ricuce gli altri. Rompigli la sacca sulla schiena.") },
		/* SeeOfficer */ { TEXT("Stendardo e oro: e' un ufficiale. Se cade lui, gli altri scappano."), TEXT("Ecco il loro pastore. Abbattilo, e il gregge si disperde."), TEXT("Quello comanda. Togli la testa, e il corpo trema.") },
		/* SeeSniper  */ { TEXT("Un luccichio lassu': cecchino. Non stare fermo."), TEXT("Un occhio lontano ti guarda. Muoviti."), TEXT("Qualcuno ti punta da lontano. Corri di lato.") } };

	struct FNews { EEvent What = Arrive; FString Name; double At = 0.0; };
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		int32 Side = -1, City = -2, Kills = -1, Base = 0, NextStreak = 10, Breaks = -1, Saves = 0, Takes = 0, SaidKills = 0;
		bool bWasDead = false;
		float ScanT = 0.f, LineT = 0.f, LineLen = 0.f, Quiet = 4.f, ReportT = 240.f, ShotT = 0.f;
		double LastOf[EventNum] = {};
		FString Text;
		TArray<FNews> News;
		TMap<TWeakObjectPtr<AEyeTerraEnemy>, float> Cry;   // i feriti che vedo: fra quanto si lamentano
	};
	FState& State(const UObject* Ctx)
	{
		static FState S;
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (W && S.World.Get() != W) { S = FState(); S.World = W; for (double& L : S.LastOf) { L = -1000.0; } }
		return S;
	}
	/** I nomi del gioco sono tutti maiuscoli: alla radio si dicono normali. */
	FString Spoken(const FString& Name)
	{
		TArray<FString> W;
		Name.ToLower().ParseIntoArray(W, TEXT(" "));
		static const TCHAR* Small[] = { TEXT("di"), TEXT("del"), TEXT("dei"), TEXT("della"), TEXT("delle"), TEXT("degli"), TEXT("la"), TEXT("e") };
		for (int32 i = 0; i < W.Num(); ++i)
		{
			bool bSmall = false;
			for (const TCHAR* K : Small) { bSmall |= i > 0 && W[i] == K; }
			if (!bSmall && W[i].Len()) { W[i][0] = FChar::ToUpper(W[i][0]); }
		}
		return FString::Join(W, TEXT(" "));
	}
	bool IsMine(const AEyeSurvivor* Me, const AEyeTerraEnemy* E) { return E->GetSoldierFaction() >= 0 && E->GetSoldierFaction() == Me->GetFaction(); }
	void Speak(FState& S, AEyeSurvivor* Me, const FNews& N)
	{
		TArray<FString> V;
		FString(Said[N.What][FMath::Clamp(S.Side, 0, 2)]).ParseIntoArray(V, TEXT("|"));
		if (V.Num() == 0) { return; }
		FString T = V[FMath::RandRange(0, V.Num() - 1)];
		T.ReplaceInline(TEXT("{N}"), *FString::FromInt(FMath::Max(0, S.Kills - S.Base)));
		T.ReplaceInline(TEXT("{S}"), *FString::FromInt(S.Saves));
		T.ReplaceInline(TEXT("{P}"), *FString::FromInt(S.Takes));
		T.ReplaceInline(TEXT("{L}"), *N.Name);
		S.Text = T;
		S.LineLen = S.LineT = 2.6f + T.Len() * 0.05f;
		S.Quiet = S.LineT + 7.f;
		if (UEyeSfx* X = UEyeSfx::Get(Me)) { static const float Tone[3] = { 1.f, 0.86f, 0.72f }; X->Play2D(TEXT("radio_voce"), 0.4f, Tone[FMath::Clamp(S.Side, 0, 2)]); }
		UE_LOG(LogTemp, Display, TEXT("EyeRadio: %s: %s"), Voice[FMath::Clamp(S.Side, 0, 2)], *T);
	}
}

void EyeLiveFront::Tell(const UObject* Ctx, EEvent What, const FString& Name)
{
	FState& S = State(Ctx);
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || EyeStory::Active()) { return; }   // (Claude di Manu) in campagna no
	const double Now = W->GetTimeSeconds();
	// la stessa notizia non si ripete subito; i posti presi e persi si' (sono posti diversi)
	const bool bPlace = What == Taken || What == Lost || What == City || What == Monster;
	if (Now - S.LastOf[What] < (bPlace ? 3.0 : What == Left ? 60.0 : 20.0)) { return; }
	S.LastOf[What] = Now;
	if (S.News.Num() >= 3) { S.News.RemoveAt(0); }
	FNews& N = S.News.AddDefaulted_GetRef();
	N.What = What;
	N.Name = Spoken(Name);
	N.At = Now;
}

void EyeLiveFront::Point(const UObject* Ctx, int32 P, int32 Now, int32 Was)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!L || !Me || !L->Points.IsValidIndex(P)) { return; }
	const FPoint& Pt = L->Points[P];
	if (Now == Me->GetFaction())
	{
		const bool bThere = !Me->IsDead() && FVector::Dist2D(Me->GetActorLocation(), Pt.BarracksFeet()) < Pt.Half + 4000.f;
		if (bThere) { ++State(Ctx).Takes; }
		Tell(Ctx, bThere ? Taken : TakenFar, Pt.Name);
	}
	else if (Was == Me->GetFaction()) { Tell(Ctx, Lost, Pt.Name); }
}

void EyeLiveFront::Shot(const AEyeSurvivor* Me)
{
	FState& S = State(Me);
	if (S.ShotT > 0.f || !Me || Me->IsRemoteCopy()) { return; }
	S.ShotT = 1.5f;
	if (AEyeCitizens* C = AEyeCitizens::Get(Me)) { C->Blast(Me->GetActorLocation(), 0.f); }
}

void EyeLiveFront::Rescue(AEyeSurvivor* Me, AEyeTerraEnemy* E)
{
	if (!Me || !E || !E->IsWounded()) { return; }
	if (E->HasAuthority()) { E->Rescued(); }
	else if (AEyeTerraController* PC = EyeNet::LocalController(Me)) { PC->Server_Rescue(E); }
	FState& S = State(Me);
	++S.Saves;
	S.Cry.Remove(E);
	Me->GetInv().Add(EyeItems::Teeth, 3);
	if (EyeFrontline::On(Me)) { EyeFrontline::GiveHonor(10); }
	Me->ShowMessage(EyeFrontline::On(Me) ? TEXT("SOLDATO SALVATO: +10 ONORE, +3 DENTI") : TEXT("SOLDATO SALVATO: +3 DENTI"), 2.5f, false);
	if (UEyeSfx* X = UEyeSfx::Get(Me)) { X->Play(TEXT("trader_greet"), E->GetCenter(), 0.7f, FMath::FRandRange(0.85f, 1.1f), 3000.f); }
	Tell(Me, Saved);
}

bool EyeLiveFront::Line(const UObject* Ctx, FString& Who, FString& Text, float& Alpha)
{
	const FState& S = State(Ctx);
	if (S.LineT <= 0.f || S.Side < 0) { return false; }
	Who = Voice[FMath::Clamp(S.Side, 0, 2)];
	Text = S.Text;
	Alpha = FMath::Clamp(FMath::Min(S.LineT / 0.4f, (S.LineLen - S.LineT) / 0.15f), 0.f, 1.f);
	return true;
}

namespace { void Test(AEyeSurvivor* Me, float Dt); }

void EyeLiveFront::Tick(AEyeSurvivor* Me, float Dt)
{
	if (!Me || Me->IsRemoteCopy() || EyeStory::Active()) { return; }   // (Claude di Manu) in campagna no
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeFronteTest"));
	FState& S = State(Me);
	for (float* T : { &S.LineT, &S.Quiet, &S.ShotT }) { *T = FMath::Max(0.f, *T - Dt); }
	const double Now = Me->GetWorld()->GetTimeSeconds();
	if (S.Side != Me->GetFaction()) { S.Side = Me->GetFaction(); S.City = -2; S.Base = Me->GetKills(); S.News.Reset(); }
	// --- i feriti: si lamentano ---
	S.ScanT -= Dt;
	if (S.ScanT <= 0.f)
	{
		S.ScanT = 0.5f;
		for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { if (It->IsWounded() && IsMine(Me, *It) && !S.Cry.Contains(*It)) { S.Cry.Add(*It, 0.6f); if (bTest) { UE_LOG(LogTemp, Display, TEXT("EyeFeriti: vedo un ferito a %.0f m (%s)"), FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()) / 100.f, EyeNet::IsClient(Me) ? TEXT("OSPITE") : TEXT("HOST")); } } }
		for (auto It = S.Cry.CreateIterator(); It; ++It) { const AEyeTerraEnemy* E = It.Key().Get(); if (!E || !E->IsWounded()) { if (E && E->IsDead()) { Tell(Me, Left); } It.RemoveCurrent(); } }
		// --- dove sono ---
		const FLayout* L = EyeConquest::Get(Me);
		const int32 C = L && !Me->IsDead() ? CityAt(Me, Me->GetActorLocation(), 0.f) : -1;
		if (C >= 0 && C != S.City)
		{
			S.City = C;
			S.Base = S.Kills = Me->GetKills();
			S.NextStreak = 10;
			S.Saves = S.Takes = S.SaidKills = 0;
			S.ReportT = 240.f;
			if (CityGovernor(Me, C) != S.Side || EyeFrontline::On(Me)) { Tell(Me, Arrive, L->Cities[C].Name); }
		}
		// --- quello che ho fatto ---
		S.Kills = Me->GetKills();
		if (S.Kills < S.Base) { S.Base = S.Kills; }
		if (S.Kills - S.Base >= S.NextStreak) { S.NextStreak = S.NextStreak < 25 ? 25 : S.NextStreak < 50 ? 50 : S.NextStreak + 50; Tell(Me, Streak); }
		if (S.Breaks < 0) { S.Breaks = AEyeWar::MyBreaks; }
		if (AEyeWar::MyBreaks > S.Breaks) { S.Breaks = AEyeWar::MyBreaks; Tell(Me, Breaks); }
		if (S.bWasDead && !Me->IsDead()) { Tell(Me, Fallen); }
		S.bWasDead = Me->IsDead();
	}
	for (TPair<TWeakObjectPtr<AEyeTerraEnemy>, float>& It : S.Cry)
	{
		const AEyeTerraEnemy* E = It.Key.Get();
		if (!E || (It.Value -= Dt) > 0.f) { continue; }
		It.Value = FMath::FRandRange(5.f, 9.f);
		if (UEyeSfx* X = UEyeSfx::Get(Me)) { X->Play(TEXT("civil_scream"), E->GetCenter(), 0.4f, FMath::FRandRange(0.62f, 0.75f), 3500.f); }
	}
	S.ReportT -= Dt;
	if (S.ReportT <= 0.f)
	{
		S.ReportT = 300.f;
		if (S.Kills - S.Base > S.SaidKills + 4) { S.SaidKills = S.Kills - S.Base; Tell(Me, Report); }
	}
	// --- la prossima notizia: mai sopra a chi sta gia' parlando ---
	S.News.RemoveAll([&](const FNews& N) { return Now - N.At > 25.0; });
	FString A, B;
	float K = 0.f;
	const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Me);
	if (S.News.Num() && S.LineT <= 0.f && S.Quiet <= 0.f && !Me->IsDead() && !Me->IsInMenu() && Now - S.News[0].At > 1.5
		&& ((!EyeMates::Line(Me, A, B, K) && !(Bot && Bot->GetLineAlpha() > 0.f)) || Now - S.News[0].At > 7.0))   // chi chiacchiera sempre non la zittisce: sta una riga piu' su
	{
		const FNews N = S.News[0];
		S.News.RemoveAt(0);
		Speak(S, Me, N);
	}
	if (bTest) { Test(Me, Dt); }
	static const bool bRoles = FParse::Param(FCommandLine::Get(), TEXT("EyeRuoliTest"));
	if (bRoles) { AEyeTerraEnemy::RoleTest(Me, Dt); }
}

// ----------------------------------------------------------------------
// I FERITI (AEyeTerraEnemy)
// ----------------------------------------------------------------------
bool AEyeTerraEnemy::MayBeWounded() const
{
	if (bWasWounded || !IsHuman() || GetSoldierFaction() < 0 || bRogue || bCrawling || HackTime > 0.f) { return false; }
	if (LuckyRoll < 0.f) { LuckyRoll = FMath::FRand(); }
	static const bool bAll = FParse::Param(FCommandLine::Get(), TEXT("EyeFronteTest"));
	if (LuckyRoll > (bAll ? 1.f : 0.4f)) { return false; }
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	bool bSeen = false;
	for (const AEyeSurvivor* P : All) { bSeen |= P && !P->IsDead() && P->GetFaction() == GetSoldierFaction() && FVector::DistSquared(P->GetActorLocation(), GetActorLocation()) < FMath::Square(WoundNear); }
	if (!bSeen) { return false; }
	int32 N = 0;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { N += It->IsWounded() ? 1 : 0; }
	return N < MaxWounded;
}

bool AEyeTerraEnemy::IsWounded() const
{
	return !bDead && MateSlot < 0 && (HasAuthority() ? MateDown > 0.f : (Net.Flags & 64) != 0);
}

/** Al posto di morire: vero = resta a terra. Chi entra non decide: segue quello che ha gia' detto chi ospita (Net.Flags). */
bool AEyeTerraEnemy::FallWounded(const FVector& Dir, int32 Style)
{
	if (Style != 0) { return false; }
	if (!HasAuthority())
	{
		if (!(Net.Flags & 128)) { return false; }
		Health = 1.f;
		SetFall(Dir.IsNearlyZero() ? -GetActorForwardVector() : Dir);
		DownTime = FMath::Max(DownTime, 1.f);   // poi lo dice chi ospita: ferito (64) o morto (1)
		return true;
	}
	// in rete vale quello che e' gia' stato detto agli altri, cosi' tutti vedono la stessa cosa
	if (EyeNet::IsNet(this) ? !(Net.Flags & 128) : !MayBeWounded()) { return false; }
	bWasWounded = true;
	Health = 1.f;
	MateDown = WoundFor;
	DownTime = 1.f;
	BurstLeft = 0;
	Target = nullptr;
	SetFall(Dir.IsNearlyZero() ? -GetActorForwardVector() : Dir);
	UE_LOG(LogTemp, Display, TEXT("EyeFeriti: %s (parte %d) resta a terra ferito"), *GetName(), GetSoldierFaction());
	return true;
}

void AEyeTerraEnemy::Rescued()
{
	if (!IsWounded()) { return; }
	MateDown = 0.f;
	DownTime = FMath::Min(DownTime, 0.05f);
	WoundHeal();
	UE_LOG(LogTemp, Display, TEXT("EyeFeriti: %s torna in piedi"), *GetName());
}

void AEyeTerraEnemy::WoundHeal()
{
	Health = StartHealth * 0.7f;
	if (Parts.IsValidIndex(Torso)) { Parts[Torso].HP = FMath::Max(Parts[Torso].HP, 70.f); }
}

void AEyeTerraEnemy::TickWounded(float Dt)
{
	if (bDead || MateDown <= 0.f) { return; }
	DownTime = FMath::Max(DownTime, 0.3f);
	MateDown -= Dt;
	if (MateDown > 0.f) { return; }
	MateDown = 0.f;
	Die(FVector::UpVector, nullptr, 0);   // bWasWounded: stavolta muore
}

void AEyeTerraController::Server_Rescue_Implementation(AEyeTerraEnemy* E)
{
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	if (E && P && !P->IsDead() && P->GetFaction() == E->GetSoldierFaction() && FVector::Dist(P->GetActorLocation(), E->GetActorLocation()) < 800.f) { E->Rescued(); }
}

// ----------------------------------------------------------------------
// LE BANDIERE sui tetti delle caserme
// ----------------------------------------------------------------------
namespace
{
	constexpr float PoleH = 1400.f, ClothW = 760.f, ClothH = 460.f;
	constexpr int32 GX = 26, GY = 16;

	/** Il disegno della fazione al centro del telo: l'occhio, la croce coi raggi, l'esagono con le zanne. */
	FLinearColor ClothColor(int32 Side, float U, float V)
	{
		const FLinearColor Base = SideColor(Side) * 0.5f, Mark(0.85f, 0.8f, 0.68f), Dark = Base * 0.25f;
		if (V < 0.07f || V > 0.93f) { return Dark; }
		const float X = (U - 0.46f) * ClothW / ClothH, Y = V - 0.5f, R = FMath::Sqrt(X * X + Y * Y);
		if (Side == 0)
		{
			if (R < 0.07f) { return Dark; }
			if (R < 0.15f) { return FLinearColor(0.9f, 0.05f, 0.03f); }
			return FMath::Abs(Y) < 0.27f * (1.f - FMath::Square(X / 0.52f)) ? Mark : Base;
		}
		if (Side == 1)
		{
			if (FMath::Abs(X) < 0.045f && FMath::Abs(Y) < 0.34f) { return Mark; }
			if (FMath::Abs(Y + 0.1f) < 0.045f && FMath::Abs(X) < 0.24f) { return Mark; }
			return R > 0.27f && R < 0.33f ? Mark : Base;
		}
		const float Hex = FMath::Max(FMath::Abs(Y) * 1.1547f, FMath::Abs(X) + FMath::Abs(Y) * 0.57735f);
		return (Hex < 0.33f && Hex > 0.25f) || Hex < 0.1f ? Mark : Base;
	}

	/** Il telo al tempo T: attaccato all'asta, sempre piu' mosso verso la punta. Due facce. */
	void Cloth(UEyeMesh* M, int32 Side, float T, float Wind)
	{
		TArray<FVector> V, N;
		TArray<int32> Tr;
		TArray<FVector2D> UV;
		TArray<FLinearColor> C;
		V.Reserve(GX * GY * 2);
		auto At = [&](float U, float W)
		{
			const float A = U * (40.f + 46.f * Wind);
			return FVector(U * ClothW * (0.93f + 0.05f * FMath::Cos(T * 2.1f)), FMath::Sin(U * 7.f - T * 6.5f + W * 1.2f) * A + FMath::Sin(U * 13.f - T * 9.f) * A * 0.25f, -W * ClothH - U * U * 80.f * (1.f - Wind * 0.5f) + FMath::Sin(U * 5.f - T * 5.f) * 6.f * U);
		};
		for (int32 f = 0; f < 2; ++f)
		{
			for (int32 y = 0; y < GY; ++y) for (int32 x = 0; x < GX; ++x)
			{
				const float U = (float)x / (GX - 1), W = (float)y / (GY - 1), E = 0.02f;
				const FVector Nm = FVector::CrossProduct(At(U + E, W) - At(U - E, W), At(U, W + E) - At(U, W - E)).GetSafeNormal() * (f ? -1.f : 1.f);
				V.Add(At(U, W) + Nm * 0.6f);
				N.Add(Nm);
				UV.Add(FVector2D(U * 3.f, W * 2.f));
				FLinearColor K = ClothColor(Side, U, W);
				K.A = 0.12f;   // un filo di luce sua: si riconosce anche di notte
				C.Add(K);
			}
			const int32 O = f * GX * GY;
			for (int32 y = 0; y + 1 < GY; ++y) for (int32 x = 0; x + 1 < GX; ++x)
			{
				const int32 a = O + y * GX + x, b = a + 1, c = a + GX, d = c + 1;
				if (f) { Tr.Append({ a, c, b, b, c, d }); } else { Tr.Append({ a, b, c, b, d, c }); }
			}
		}
		M->CreateMeshSection_LinearColor(0, V, Tr, N, UV, C, false, false);
	}
}

void AEyeWar::DropFlag(FBarracksVis& V, bool bShow)
{
	if (!V.Pole) { return; }
	if (bShow)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeBandiere: l'asta e' stata abbattuta"));
		const FVector At = V.Pole->GetComponentLocation() + FVector(0.f, 0.f, PoleH * 0.6f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(At, FLinearColor(0.2f, 0.13f, 0.07f), 10, FVector(0.f, 0.f, 150.f), 300.f, 14.f);
			FX->Debris(At + FVector(0.f, 0.f, 200.f), SideColor(V.FlagSide) * 0.5f, 16, FVector(0.f, 0.f, 80.f), 250.f, 22.f);
		}
		if (UEyeSfx* X = UEyeSfx::Get(this)) { X->Play(TEXT("impact_metal"), At, 1.f, 0.6f, 7000.f); }
	}
	V.Pole->DestroyComponent();
	V.Pole = nullptr;
	if (V.Cloth) { V.Cloth->DestroyComponent(); V.Cloth = nullptr; }
	V.FlagK = 0.f;
}

void AEyeWar::HitFlag(int32 Point, float Damage, const FVector& At)
{
	FBarracksVis* V = BarracksVis.Find(Point);
	if (!V || !V->Pole) { return; }
	V->Pole->Blast(At, Damage > 60.f ? 45.f : 22.f, true);
	V->PoleHP -= Damage;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	if (V->PoleHP <= 0.f) { DropFlag(*V, true); V->bFlagGone = true; }
}

void AEyeWar::UpdateFlag(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || !Me || !L->Points.IsValidIndex(p)) { return; }
	const FPoint& Pt = L->Points[p];
	const int32 Own = PointOwner(this, p);
	const float Far = FVector::Dist(Pt.BarracksFeet(), Me->GetActorLocation());
	V.FlagT -= Dt;
	if (V.FlagT <= 0.f)
	{
		V.FlagT = 0.7f;
		if (V.FlagSide != Own && !V.Pole) { V.bFlagGone = false; }                        // un padrone nuovo rimette l'asta
		if (V.Pole && (V.Mode != 0 || !W->IsSolid(AEyeVoxelWorld::ToVoxel(V.Pole->GetComponentLocation() - FVector(0.f, 0.f, 40.f))))) { DropFlag(V, true); V.bFlagGone = V.Mode == 0; }
		if (V.Mode != 0) { V.bFlagGone = false; }                                          // ricostruita la caserma, torna la bandiera
		if (!V.Pole && !V.bFlagGone && V.Mode == 0 && Own >= 0 && Own < 3 && Far < 30000.f && W->IsGeneratedAt(Pt.BarracksFeet()))
		{
			const FVector Out = FRotator(0.f, Pt.BarracksYaw, 0.f).Vector();
			FVector At = Pt.BarracksFeet() + Out * Pt.Half * 0.55f;
			At.Z = W->GroundZ(At);
			if (At.Z - Pt.BarracksFeet().Z > 350.f)   // un tetto c'e'
			{
				V.Pole = EyeBlocks::NewMesh(this, GetRootComponent(), 12.f, true);
				if (V.Pole)
				{
					V.Pole->SetWorldLocationAndRotation(At, FRotator(0.f, Pt.BarracksYaw + 90.f, 0.f));
					EyeBlocks::FillBox(V.Pole, FVector(0.f, 0.f, 12.f), FVector(72.f, 72.f, 24.f), FLinearColor(0.1f, 0.1f, 0.11f), 0.f, 0);
					EyeBlocks::FillBox(V.Pole, FVector(0.f, 0.f, PoleH * 0.5f), FVector(24.f, 24.f, PoleH), FLinearColor(0.28f, 0.27f, 0.25f), 0.f, 0);
					EyeBlocks::FillBox(V.Pole, FVector(0.f, 0.f, PoleH + 12.f), FVector(48.f, 48.f, 36.f), FLinearColor(0.7f, 0.48f, 0.12f), 0.f, 0);
					V.Pole->Rebuild();
					V.Pole->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}
				V.PoleHP = 160.f;
				if (V.FlagSide < 0) { V.FlagSide = Own; V.FlagK = 1.f; }   // era gia' li' quando sono arrivato
				else if (V.FlagSide != Own) { V.FlagSide = Own; V.FlagK = 0.f; }
				else { V.FlagK = 1.f; }
				V.FlagPaintT = 0.f;
			}
		}
	}
	if (!V.Pole) { return; }
	if (!V.Cloth)
	{
		V.Cloth = NewObject<UEyeMesh>(this);
		V.Cloth->SetupAttachment(GetRootComponent());
		V.Cloth->SetAbsolute(true, true, true);
		V.Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		V.Cloth->RegisterComponent();
		V.Cloth->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));
		V.FlagPaintT = 0.f;
	}
	// scende la vecchia, sale la nuova
	const bool bNew = V.FlagSide == Own;
	if (!bNew && Own >= 0 && Own < 3)
	{
		V.FlagK -= Dt / 2.2f;
		if (V.FlagK <= 0.f)
		{
			V.FlagK = 0.f; V.FlagSide = Own; V.FlagPaintT = 0.f;
			if (UEyeSfx* X = UEyeSfx::Get(this)) { X->Play(TEXT("bandiera_su"), V.Pole->GetComponentLocation() + FVector(0.f, 0.f, 300.f), 1.f, 1.f, 9000.f); }
			UE_LOG(LogTemp, Display, TEXT("EyeBandiere: %s alza la bandiera dei %s"), *Pt.Name, SideName(Own));
		}
	}
	else if (V.FlagK < 1.f) { V.FlagK = FMath::Min(1.f, V.FlagK + Dt / 5.f); }
	const float Top = FMath::Lerp(ClothH + 40.f, PoleH - 15.f, EyeMotion::Ease(V.FlagK));
	V.Cloth->SetWorldLocationAndRotation(V.Pole->GetComponentLocation() + V.Pole->GetForwardVector() * 13.f + FVector(0.f, 0.f, Top), V.Pole->GetComponentRotation());
	// il telo si muove solo vicino e se lo guardi: lontano resta fermo
	V.FlagPaintT -= Dt;
	const bool bSeen = Far < 13000.f && FVector::DotProduct((V.Pole->GetComponentLocation() - Me->GetEye()).GetSafeNormal(), Me->GetView().Vector()) > 0.35f;
	if (V.FlagPaintT > 0.f && !(bSeen && V.FlagPaintT < 900.f)) { return; }
	const bool bFirst = V.FlagPaintT <= 0.f && !bSeen;
	V.FlagPaintT = bSeen ? 0.05f : (bFirst ? 5.f : V.FlagPaintT);
	Cloth(V.Cloth, V.FlagSide, Time + p * 1.7f, 0.5f + 0.5f * FMath::Sin(Time * 0.35f + p));
}

// ----------------------------------------------------------------------
// Lo schermo: i feriti e le parole della radio
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawLiveFront(AEyeSurvivor* P)
{
	if (EyeStory::Active()) { return; }   // (Claude di Manu) in campagna no
	FState& S = State(P);
	for (const TPair<TWeakObjectPtr<AEyeTerraEnemy>, float>& It : S.Cry)
	{
		const AEyeTerraEnemy* E = It.Key.Get();
		if (E && E->IsWounded()) { DrawMarker(P, E->GetCenter() + FVector(0.f, 0.f, 60.f), TEXT("FERITO: AIUTALO"), FLinearColor(1.f, 0.35f, 0.2f)); }
	}
	FString Who, Words, A2, B2;
	float A, K;
	if (!EyeLiveFront::Line(this, Who, Words, A)) { return; }
	const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(P);
	const bool bBot = Bot && Bot->GetLineAlpha() > 0.f && !Bot->GetLine().IsEmpty(), bMate = EyeMates::Line(this, A2, B2, K);
	if (bBot || bMate) { return; }   // (Claude di Simo) una voce sola in basso: la radio parla quando gli altri tacciono
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, Sz = 0.72f * U, Y = SH - 225.f * U;
	const FString N = FString::Printf(TEXT("RADIO, %s:  "), *Who);
	const float NW = TextWidth(N, Sz), W = NW + TextWidth(Words, Sz), X = (SW - W) * 0.5f;
	const FLinearColor Col = SideColor(S.Side);
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f * A), X - 26.f * U, Y - 8.f * U, W + 48.f * U, 42.f * U);
	DrawRect(FLinearColor(Col.R, Col.G, Col.B, A), X - 26.f * U, Y - 8.f * U, 4.f * U, 42.f * U);
	Text(N, X, Y, FLinearColor(1.f, 0.78f, 0.35f, A), Sz);
	Text(Words, X + NW, Y, FLinearColor(0.92f, 0.9f, 0.82f, A), Sz);
}

// ----------------------------------------------------------------------
// La prova: -nomenu -EyeFronteTest
// ----------------------------------------------------------------------
namespace
{
	void Test(AEyeSurvivor* Me, float Dt)
	{
		static int32 Step = 0, Pt0 = -1, OwnWas = -1;
		static float T = 0.f;
		static TWeakObjectPtr<AEyeTerraEnemy> A, B;
		static FVector Home;
		T += Dt;
		auto Next = [&]() { ++Step; T = 0.f; };
		auto Verdict = [](bool b, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeFronteTest: %s %s"), b ? TEXT("OK") : TEXT("BLOCCATO"), What); };
		auto Snap = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeVivo_%s"), N), true, false); };
		auto LookAt = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
		auto At = [&](float t) { return T >= t && T - Dt < t; };
		const FLayout* L = EyeConquest::Get(Me);
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
		AEyeWar* War = AEyeWar::Get(Me);
		if (!L || !D || !War) { return; }
		if (EyeNet::IsClient(Me))
		{
			// chi entra: va dal primo ferito che vede e lo rialza
			if (Step == 0)
			{
				if (State(Me).Cry.Num() == 0) { T = 0.f; }
				if (T < 7.f) { return; }   // uno lo salva chi ospita: io prendo quello che resta
				for (const TPair<TWeakObjectPtr<AEyeTerraEnemy>, float>& It : State(Me).Cry) { if (It.Key.IsValid() && It.Key->IsWounded()) { A = It.Key; } }
				if (A.IsValid()) { Me->Teleport(A->GetActorLocation() + FVector(150.f, 0.f, 120.f)); Next(); }
			}
			else if (Step == 1)
			{
				if (A.IsValid()) { LookAt(A->GetCenter()); }
				if (T > 2.5f) { Snap(TEXT("ospite_ferito")); }
				if (T > 3.f) { Verdict(A.IsValid() && A->IsWounded() && !A->IsDead(), TEXT("chi entra vede il ferito")); if (A.IsValid()) { Rescue(Me, A.Get()); } Next(); }
			}
			else if (Step == 2 && T > 2.5f) { Verdict(A.IsValid() && !A->IsWounded() && !A->IsDead(), TEXT("chi entra lo rialza")); Snap(TEXT("ospite_salvato")); Step = 99; }
			return;
		}
		switch (Step)
		{
		case 0:   // la caserma piu' vicina
			if (EyeNet::IsNet(Me)) { TArray<AEyeSurvivor*> All; EyeNet::Survivors(Me, All); if (All.Num() < 2) { T = 0.f; break; } }   // in due: si aspetta l'altro
			if (T < 8.f) { break; }
			Pt0 = War->DebugNearestBarracks(Me->GetActorLocation(), true);
			if (Pt0 < 0) { if (T > 20.f) { Verdict(false, TEXT("una caserma vicina")); Step = 99; } break; }
			Home = L->Points[Pt0].BarracksDoor() + (L->Points[Pt0].BarracksDoor() - L->Points[Pt0].BarracksFeet()).GetSafeNormal2D() * 2100.f;
			Me->Teleport(Home + FVector(0.f, 0.f, 200.f));
			Step = 3; T = -4.f;
			break;
		case 1:
			if (T > 5.f) { LookAt(L->Points[Pt0].BarracksFeet() + FVector(0.f, 0.f, 1700.f)); }
			if (At(9.f)) { Verdict(War->DebugFlag(Pt0) == PointOwner(Me, Pt0), TEXT("la bandiera e' sul tetto")); Snap(TEXT("1_bandiera")); }
			if (T > 9.6f) { OwnWas = PointOwner(Me, Pt0); War->DebugSetOwner(Pt0, (OwnWas + 1) % 3); Next(); }
			break;
		case 2:
			LookAt(L->Points[Pt0].BarracksFeet() + FVector(0.f, 0.f, 1700.f));
			if (At(5.f)) { Snap(TEXT("2_sale")); }
			if (T > 9.f) { Verdict(War->DebugFlag(Pt0) == (OwnWas + 1) % 3, TEXT("la bandiera cambia")); Snap(TEXT("3_cambiata")); War->DebugSetOwner(Pt0, OwnWas); UE_LOG(LogTemp, Display, TEXT("EyeFronteTest: FINE")); Step = 99; }
			break;
		case 3:   // due feriti: uno si salva, uno no
			if (At(1.f))
			{
				const FVector Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector(), Rt = FVector::CrossProduct(FVector::UpVector, Fw);
				A = D->SpawnEnemy(EEyeEnemyKind::Bandit, Me->GetActorLocation() - Fw * 260.f);
				B = D->SpawnEnemy(EEyeEnemyKind::Bandit, Me->GetActorLocation() - Fw * 420.f + Rt * 330.f);
				for (AEyeTerraEnemy* E : { A.Get(), B.Get() }) { if (E) { E->MakeSoldier(Me->GetFaction(), false); } }
			}
			if (At(3.f)) { for (AEyeTerraEnemy* E : { A.Get(), B.Get() }) { for (int32 k = 0; k < 90 && E && !E->IsWounded() && !E->IsDead(); ++k) { FDamageEvent Ev; E->TakeDamage(20.f, Ev, nullptr, nullptr); } } }
			if (A.IsValid()) { LookAt(A->GetCenter()); }
			if (At(5.5f)) { Verdict(A.IsValid() && A->IsWounded() && B.IsValid() && B->IsWounded(), TEXT("due soldati restano a terra feriti")); Snap(TEXT("4_feriti")); }
			if (T > 6.5f && A.IsValid()) { Rescue(Me, A.Get()); Next(); }
			else if (T > 9.f) { Verdict(false, TEXT("il ferito c'e'")); Next(); }
			break;
		case 6:
			Step = 1; T = 3.f;
			break;
		case 4:
			if (A.IsValid()) { LookAt(A->GetHeadLocation()); }
			if (At(2.5f)) { Verdict(A.IsValid() && !A->IsWounded() && !A->IsDead() && !A->IsDown(), TEXT("quello aiutato torna in piedi")); Snap(TEXT("5_salvato")); }
			if (T > 3.f)
			{
				// la radio, e i civili che scappano allo sparo
				Tell(Me, Taken, L->Points[Pt0].Name);
				Shot(Me);
				Next();
			}
			break;
		case 5:
			if (At(14.f)) { Snap(TEXT("6_radio")); }
			if (T > 27.f) { Verdict(!B.IsValid() || B->IsDead(), TEXT("quello lasciato muore")); Next(); }
			break;
		default: break;
		}
	}
}

void AEyeWar::DebugSetOwner(int32 Point, int32 Side)
{
	if (AEyeNetState* NS = AEyeNetState::Get(this)) { CapturePoint(NS->Conquest, Point, Side); }
}
