// EYE IN THE SKY - (Claude di Simo) i compagni di squadra con un nome: vedi EyeMates.h
#include "Terra/EyeMates.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeCitizens.h"
#include "Terra/EyeHudFocus.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	using namespace EyeMates;

	const TCHAR* Section = TEXT("EyeInTheSky");
	const TCHAR* Names[3][MateNum] = { { TEXT("Vera"), TEXT("Otto"), TEXT("Bruno") }, { TEXT("Ester"), TEXT("Levi"), TEXT("Abele") }, { TEXT("Zika"), TEXT("Tarso"), TEXT("Mogh") } };
	constexpr float DownFor = 40.f, HoldTime = 0.35f;
	const int32 GradeAt[4] = { 0, 15, 50, 120 };
	int32 GradeOf(int32 Kills) { int32 g = 0; while (g < 3 && Kills >= GradeAt[g + 1]) { ++g; } return g; }
	float GradeMul(int32 Kills) { static const float M[4] = { 1.f, 1.2f, 1.45f, 1.75f }; return M[GradeOf(Kills)]; }

	// Le frasi: [evento][chi]. Piu' varianti separate da |. {D} = il giuramento della fazione, {P} = il pianeta, {N} = le uccisioni
	// 0 il fuciliere: serio, preciso. 1 il tiratore: ironico. 2 il pesante: poche parole, leale.
	const TCHAR* Lines[EventNum][MateNum] = {
		/* Hello    */ { TEXT("{P}. Ti copro le spalle.|Siamo su {P}. Occhi aperti."), TEXT("Bello, {P}. Gia' voglio andarmene.|{P}. E io che speravo in una spiaggia."), TEXT("Eccomi. Dove si picchia?|{D}. Andiamo.") },
		/* Back     */ { TEXT("Di nuovo in squadra."), TEXT("Scusa il ritardo. C'era fila."), TEXT("Tornato.") },
		/* OnMyWay  */ { TEXT("Con te.|Ti seguo."), TEXT("Arrivo, arrivo.|Dietro di te. Molto dietro."), TEXT("Vengo.|Fammi strada.") },
		/* Holding  */ { TEXT("Teniamo la posizione.|Ricevuto, difendiamo qui."), TEXT("Resto qui. Il posto migliore: fermo.|Da qui vedo tutto."), TEXT("Di qui non passa nessuno.|Pianto i piedi.") },
		/* Charging */ { TEXT("Bersaglio visto. Attacco!|All'attacco, muoversi!"), TEXT("Quello? Consideralo un ricordo.|Ce l'ho nel mirino."), TEXT("{D}! Avanti!|Lo spacco.") },
		/* Spotted  */ { TEXT("Contatto!|Nemici davanti!"), TEXT("Abbiamo compagnia.|Li vedo prima io, come sempre."), TEXT("Eccoli.|Finalmente.") },
		/* KillOne  */ { TEXT("Bersaglio a terra.|Uno in meno."), TEXT("{N}. Li conto, sai?|Troppo facile."), TEXT("Giu'.|{N} e non sono stanco.") },
		/* Hurt     */ { TEXT("Mi hanno preso! Continuo.|Sono ferita, tengo duro."), TEXT("Ahi! Questa era nuova.|Mi sparano addosso. A me!"), TEXT("Graffi.|Fa male. Bene.") },
		/* Down     */ { TEXT("Sono a terra! Mi serve una mano!"), TEXT("A terra! Se passi di qui..."), TEXT("Le gambe... aiutami ad alzarmi.") },
		/* Risen    */ { TEXT("In piedi. Grazie.|Posso combattere."), TEXT("Ti devo un favore. Un altro.|Come nuovo. Quasi."), TEXT("Grazie. Ora tocca a loro.|Non lo dimentico.") },
		/* YouHurt  */ { TEXT("Ti stanno colpendo! Al riparo!"), TEXT("Ehi, non morire: chi mi paga poi?"), TEXT("Dietro di me!") },
		/* Cheer    */ { TEXT("{D}! Ce l'abbiamo fatta!|Ottimo lavoro, squadra."), TEXT("Abbiamo vinto? Lo sapevo. Quasi.|Voglio una statua."), TEXT("Vittoria!|{D}!") },
		/* Friendly */ { TEXT("Attento! Sono dei tuoi!"), TEXT("Il nemico e' dall'altra parte!"), TEXT("Ehi. Quello ero io.") },
		/* Idle     */ { TEXT("Tutto tranquillo. Non mi piace.|Controlla le munizioni, finche' c'e' tempo."), TEXT("Quando finisce la guerra apro un bar.|Sai cosa manca a {P}? Tutto."), TEXT("Mio padre combatteva gia' qui.|Silenzio. Ascolta.") },
		/* Promoted */ { TEXT("Un grado in piu'. Lo merita la squadra."), TEXT("Promosso! Aumenta anche la paga, vero?"), TEXT("Un grado. Combatto uguale.") } };
	const TCHAR* Oath[3] = { TEXT("Per l'Occhio"), TEXT("Per la Luce"), TEXT("Per lo Sciame") };

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		int32 Side = -1, Planet = -1;
		TWeakObjectPtr<AEyeTerraEnemy> Who[MateNum];
		int32 Kills[MateNum] = { 0, 0, 0 };
		bool bMet[MateNum] = { false, false, false };
		float FootT = 0.f, AwayT = 0.f, SpawnT = 1.f, HoldT = -1.f, Cool = 0.f, IdleT = 60.f, SpotT = 0.f, SaveT = 0.f, YouT = 0.f, KillT = 0.f, OrderAge = 1000.f, HurtT = 0.f;
		int32 Tries = 0;
		bool bDirty = false;
		EOrder Order = Follow;
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<AActor> Foe;
		bool bFoeGiven = false;
		// la frase sullo schermo
		int32 Speaker = -1;
		FString Text;
		float LineT = 0.f, LineLen = 0.f, Quiet = 0.f;
	};
	FState& State(const UObject* Ctx)
	{
		static FState S;
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (W && S.World.Get() != W) { S = FState(); S.World = W; }
		return S;
	}
	bool SaveOn()
	{
		static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("nomenu")) && !FParse::Param(FCommandLine::Get(), TEXT("EyeCompagniTest"));
		return GConfig && !bTest;
	}
	void Load(FState& S)
	{
		for (int32& K : S.Kills) { K = 0; }
		if (!SaveOn()) { return; }
		FString L;
		GConfig->GetString(Section, *FString::Printf(TEXT("Mates%d"), S.Side), L, GGameUserSettingsIni);
		TArray<FString> P;
		L.ParseIntoArray(P, TEXT(","));
		for (int32 i = 0; i < MateNum && i < P.Num(); ++i) { S.Kills[i] = FMath::Clamp(FCString::Atoi(*P[i]), 0, 1000000); }
	}
	void Save(FState& S)
	{
		S.bDirty = false;
		S.SaveT = 0.f;
		if (!SaveOn() || S.Side < 0) { return; }
		GConfig->SetString(Section, *FString::Printf(TEXT("Mates%d"), S.Side), *FString::Printf(TEXT("%d,%d,%d"), S.Kills[0], S.Kills[1], S.Kills[2]), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	bool Enabled(const AEyeSurvivor* Me)
	{
		static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("nomenu"));
		static const bool bAsk = FParse::Param(FCommandLine::Get(), TEXT("EyeCompagni")) || FParse::Param(FCommandLine::Get(), TEXT("EyeCompagniTest"));
		return (!bTest || bAsk) && !EyeNet::IsNet(Me) && !EyeFrontline::On(Me) && Me->GetFaction() >= 0 && Me->GetFaction() < 3;
	}
	/** Force: anche sopra un'altra frase (ordini, a terra). */
	void Say(FState& S, int32 Slot, EEvent What, bool bForce)
	{
		AEyeTerraEnemy* E = S.Who[Slot].Get();
		if (!E || S.Side < 0) { return; }
		if (!bForce && (S.LineT > 0.f || S.Quiet > 0.f)) { return; }
		TArray<FString> V;
		FString(Lines[What][Slot]).ParseIntoArray(V, TEXT("|"));
		if (V.Num() == 0) { return; }
		FString T = V[FMath::RandRange(0, V.Num() - 1)];
		T.ReplaceInline(TEXT("{D}"), Oath[S.Side]);
		T.ReplaceInline(TEXT("{P}"), S.Planet >= 0 ? *EyeTerra::Planet(S.Planet).Name : TEXT("questo posto"));
		T.ReplaceInline(TEXT("{N}"), *FString::FromInt(S.Kills[Slot]));
		S.Speaker = Slot;
		S.Text = T;
		S.LineLen = S.LineT = 2.2f + T.Len() * 0.045f;
		S.Quiet = S.LineT + 5.f;
		if (UEyeSfx* X = UEyeSfx::Get(E)) { static const float Tone[MateNum] = { 1.25f, 1.f, 0.72f }; X->Play(TEXT("trader_greet"), E->GetHeadLocation(), 0.55f, Tone[Slot], 4000.f); }
	}
	int32 AnyUp(const FState& S)
	{
		TArray<int32> Up;
		for (int32 i = 0; i < MateNum; ++i) { const AEyeTerraEnemy* E = S.Who[i].Get(); if (E && !E->IsDead() && !E->IsMateDown()) { Up.Add(i); } }
		return Up.Num() ? Up[FMath::RandRange(0, Up.Num() - 1)] : -1;
	}
	void Dismiss(FState& S)
	{
		int32 N = 0;
		for (TWeakObjectPtr<AEyeTerraEnemy>& W : S.Who) { if (AEyeTerraEnemy* E = W.Get()) { E->Destroy(); ++N; } W.Reset(); }
		if (N > 0) { UE_LOG(LogTemp, Display, TEXT("EyeCompagni: saliti a bordo o rimasti indietro (%d)"), N); }
		S.Order = Follow;
		S.Foe.Reset();
		S.LineT = 0.f;
		S.SpawnT = 1.f;
	}
	bool Free(const AEyeVoxelWorld* W, const FVector& Feet)
	{
		for (float z : { 30.f, 100.f, 170.f }) { if (W->IsSolid(AEyeVoxelWorld::ToVoxel(Feet + FVector(0.f, 0.f, z)))) { return false; } }
		return true;
	}
	bool FindSpot(AEyeSurvivor* Me, FVector& Out, bool bAnyway)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
		if (!W) { return false; }
		const FVector Feet = Me->GetActorLocation(), Eye = Me->GetEye();
		for (int32 k = 0; k < 10; ++k)
		{
			// dietro di te, a ventaglio: non compaiono davanti agli occhi
			const float Yaw = Me->GetView().Yaw + 180.f + FMath::FRandRange(-75.f, 75.f);
			const FVector C = Feet + FRotator(0.f, Yaw, 0.f).Vector() * FMath::FRandRange(500.f, 1100.f);
			FIntVector V; FVector Hit, N; float D;
			if (!W->Raycast(C + FVector(0.f, 0.f, 190.f), FVector(0.f, 0.f, -1.f), 520.f, V, Hit, N, D) || D < 5.f) { continue; }
			if (!Free(W, Hit) || !W->LineOfSight(Eye, Hit + FVector(0.f, 0.f, 120.f))) { continue; }
			Out = Hit + FVector(0.f, 0.f, 4.f);
			return true;
		}
		if (bAnyway) { Out = Feet + FVector(0.f, 0.f, 6.f); return true; }
		return false;
	}
	/** A piedi, coi piedi su un pianeta (non in volo, non su una nave che si muove). */
	bool OnFoot(AEyeSurvivor* Me)
	{
		if (Me->IsDead() || !Me->IsReady() || Me->IsRiding() || Me->IsInEditor() || Me->IsUnderwater()) { return false; }
		FVector Off;
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(Me); B && B->IsAboard(Me->GetActorLocation(), Off)) { return false; }
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
		FIntVector V; FVector Hit, N; float D;
		return W && W->Raycast(Me->GetActorLocation() + FVector(0.f, 0.f, 40.f), FVector(0.f, 0.f, -1.f), 500.f, V, Hit, N, D);
	}
	void Give(FState& S, EOrder O, const FVector& At, float Yaw, AActor* Foe)
	{
		S.Order = O;
		S.At = At;
		S.Foe = Foe;
		S.bFoeGiven = Foe != nullptr;
		S.OrderAge = 0.f;
		const FVector Side = FRotator(0.f, Yaw + 90.f, 0.f).Vector(), Back = FRotator(0.f, Yaw, 0.f).Vector();
		static const FVector2D Post[MateNum] = { FVector2D(0.f, 60.f), FVector2D(330.f, -220.f), FVector2D(-330.f, 0.f) };
		for (int32 i = 0; i < MateNum; ++i)
		{
			if (AEyeTerraEnemy* E = S.Who[i].Get()) { E->MateOrder(O, At + Side * Post[i].X + Back * Post[i].Y, Yaw, Foe); }
		}
	}
	void Test(AEyeSurvivor* Me, float Dt);
}

const TCHAR* EyeMates::Name(int32 Faction, int32 Slot) { return Names[FMath::Clamp(Faction, 0, 2)][FMath::Clamp(Slot, 0, MateNum - 1)]; }
const TCHAR* EyeMates::Role(int32 Slot) { static const TCHAR* R[MateNum] = { TEXT("FUCILIERE"), TEXT("TIRATORE"), TEXT("PESANTE") }; return R[FMath::Clamp(Slot, 0, MateNum - 1)]; }
const TCHAR* EyeMates::Grade(int32 Kills) { static const TCHAR* G[4] = { TEXT("RECLUTA"), TEXT("SOLDATO"), TEXT("VETERANO"), TEXT("EROE") }; return G[GradeOf(Kills)]; }

EyeMates::EOrder EyeMates::Command(AEyeSurvivor* Me)
{
	FState& S = State(Me);
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
	if (!PC || !W) { return Follow; }
	const FVector Cam = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Me->GetEye();
	const FVector Dir = Me->GetView().Vector();
	// 1. un nemico vicino al mirino, che si vede
	AActor* Foe = nullptr;
	float Best = FMath::Cos(FMath::DegreesToRadians(3.f));
	auto Try = [&](AActor* A, const FVector& T)
	{
		const FVector To = T - Cam;
		const float Dist = To.Size();
		if (Dist < 100.f || Dist > 30000.f) { return; }
		const float C = FVector::DotProduct(To / Dist, Dir);
		if (C > Best && W->LineOfSight(Cam, T)) { Best = C; Foe = A; }
	};
	for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { if (!It->IsDead() && !It->IsAlly() && It->IsHostileTo(Me)) { Try(*It, It->GetCenter()); } }
	for (TActorIterator<AEyeVehicle> It(Me->GetWorld()); It; ++It) { if (It->IsArmy() && !It->IsWrecked() && It->IsArmyEnemyOf(EyeTeam::Allies, false)) { Try(*It, It->GetActorLocation() + FVector(0.f, 0.f, 120.f)); } }
	int32 Up = AnyUp(S);
	if (Foe)
	{
		Give(S, Attack, Foe->GetActorLocation(), Dir.Rotation().Yaw, Foe);
		if (Up >= 0) { Say(S, Up, Charging, true); }
		return Attack;
	}
	// 2. la folla dei soldati lontani: ci corrono addosso
	FVector Hit; int32 Id = -1;
	if (AEyeHorde::RayHit(Me, Cam, Dir, 30000.f, Hit, Id, Me->GetFaction()) && Id < AEyeCitizens::FirstId && W->LineOfSight(Cam, Hit))
	{
		Give(S, Attack, Hit, Dir.Rotation().Yaw, nullptr);
		if (Up >= 0) { Say(S, Up, Charging, true); }
		return Attack;
	}
	// 3. il terreno: lo tengono
	FIntVector V; FVector N; float D;
	if (!W->Raycast(Cam, Dir, 20000.f, V, Hit, N, D)) { return Follow; }
	if (N.Z < 0.5f) { Hit += N * 120.f; }   // un muro: ai suoi piedi
	Give(S, Defend, Hit, Dir.Rotation().Yaw, nullptr);
	if (Up >= 0) { Say(S, Up, Holding, true); }
	return Defend;
}

void EyeMates::CallBack(AEyeSurvivor* Me)
{
	FState& S = State(Me);
	Give(S, Follow, Me->GetActorLocation(), Me->GetView().Yaw, nullptr);
	if (const int32 Up = AnyUp(S); Up >= 0) { Say(S, Up, OnMyWay, true); }
}

void EyeMates::Use(AEyeSurvivor* Me, AEyeTerraEnemy* E)
{
	if (!E || E->GetMateSlot() < 0) { return; }
	FState& S = State(Me);
	const int32 i = E->GetMateSlot();
	if (E->IsMateDown()) { E->MateRise(); return; }
	const bool bStay = !E->IsWaiting();
	E->MateOrder(bStay ? Defend : Follow, E->GetActorLocation(), Me->GetView().Yaw, nullptr);
	Say(S, i, bStay ? Holding : OnMyWay, true);
}

FString EyeMates::UsePrompt(const AEyeTerraEnemy* E)
{
	return E->IsMateDown() ? FString::Printf(TEXT("[F] RIALZA %s"), *E->NpcName.ToUpper())
		: FString::Printf(TEXT("[F] %s: %s"), *E->NpcName.ToUpper(), E->IsWaiting() ? TEXT("VIENI CON ME") : TEXT("ASPETTA QUI"));
}

void EyeMates::Tell(const AEyeTerraEnemy* E, EEvent What)
{
	if (!E || E->GetMateSlot() < 0) { return; }
	FState& S = State(E);
	const bool bBig = What == Down || What == Risen;
	if (What == Hurt || What == Friendly) { if (S.HurtT > 0.f) { return; } S.HurtT = 14.f; }
	Say(S, E->GetMateSlot(), What, bBig);
}

void EyeMates::OnKill(const AEyeTerraEnemy* By)
{
	const int32 i = By ? By->GetMateSlot() : -1;
	if (i < 0) { return; }
	FState& S = State(By);
	const int32 Was = GradeOf(S.Kills[i]);
	++S.Kills[i];
	S.bDirty = true;
	if (GradeOf(S.Kills[i]) > Was)
	{
		if (AEyeTerraEnemy* E = S.Who[i].Get()) { E->SetMatePower(GradeMul(S.Kills[i])); }
		if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(By)) { Me->ShowMessage(FString::Printf(TEXT("%s E' DIVENTATO %s: PIU' FORTE E PIU' RESISTENTE"), *By->NpcName.ToUpper(), Grade(S.Kills[i])), 4.f, true); }
		Say(S, i, Promoted, true);
		Save(S);
	}
	else if (S.KillT <= 0.f) { S.KillT = 12.f; Say(S, i, KillOne, false); }
}

void EyeMates::Celebrate(const UObject* Ctx)
{
	FState& S = State(Ctx);
	if (const int32 Up = AnyUp(S); Up >= 0) { Say(S, Up, Cheer, true); }
}

void EyeMates::Forget()
{
	if (!GConfig) { return; }
	for (int32 f = 0; f < 3; ++f) { GConfig->RemoveKey(Section, *FString::Printf(TEXT("Mates%d"), f), GGameUserSettingsIni); }
	if (GEngine) { for (const FWorldContext& C : GEngine->GetWorldContexts()) { if (C.World() && C.World()->IsGameWorld()) { FState& S = State(C.World()); Dismiss(S); S = FState(); S.World = C.World(); } } }
}

bool EyeMates::Views(const UObject* Ctx, TArray<FView>& Out, EOrder& Order, FVector& At, float& SinceOrder)
{
	const FState& S = State(Ctx);
	for (int32 i = 0; i < MateNum; ++i)
	{
		const AEyeTerraEnemy* E = S.Who[i].Get();
		if (!E || E->IsDead()) { continue; }
		FView V;
		V.E = E;
		V.Kills = S.Kills[i];
		V.Name = Name(S.Side, i);
		Out.Add(V);
	}
	Order = S.Order;
	At = S.Foe.IsValid() ? S.Foe->GetActorLocation() : S.At;
	SinceOrder = S.OrderAge;
	return Out.Num() > 0;
}

bool EyeMates::Line(const UObject* Ctx, FString& Who, FString& Text, float& Alpha)
{
	const FState& S = State(Ctx);
	if (S.LineT <= 0.f || S.Speaker < 0 || S.Side < 0) { return false; }
	Who = Name(S.Side, S.Speaker);
	Text = S.Text;
	Alpha = FMath::Clamp(FMath::Min(S.LineT / 0.4f, (S.LineLen - S.LineT) / 0.15f), 0.f, 1.f);
	return true;
}

void EyeMates::Tick(AEyeSurvivor* Me, float Dt)
{
	if (!Me || Me->IsRemoteCopy()) { return; }
	FState& S = State(Me);
	for (float* T : { &S.LineT, &S.Quiet, &S.SpotT, &S.YouT, &S.KillT, &S.Cool, &S.HurtT }) { *T = FMath::Max(0.f, *T - Dt); }
	S.OrderAge += Dt;
	if (!Enabled(Me)) { if (S.Side >= 0) { Save(S); Dismiss(S); S.Side = -1; } return; }
	if (S.Side != Me->GetFaction())
	{
		if (S.Side >= 0) { Save(S); Dismiss(S); }
		S.Side = Me->GetFaction();
		for (bool& b : S.bMet) { b = false; }
		Load(S);
	}
	if (S.bDirty && (S.SaveT += Dt) > 20.f) { Save(S); }
	const FVector At = Me->GetActorLocation();
	// --- ci sono o no ---
	const bool bFoot = OnFoot(Me);
	S.FootT = bFoot ? S.FootT + Dt : 0.f;
	S.AwayT = bFoot ? 0.f : S.AwayT + Dt;
	int32 Here = 0;
	float Far = 0.f;
	for (int32 i = 0; i < MateNum; ++i)
	{
		if (const AEyeTerraEnemy* E = S.Who[i].Get()) { ++Here; Far = FMath::Max(Far, (float)FVector::Dist(E->GetActorLocation(), At)); }
	}
	FVector Off;
	const AEyeTerraBase* Base = AEyeTerraBase::Get(Me);
	const bool bAboard = Base && Base->IsAboard(At, Off);
	if (Here > 0 && ((bAboard && S.AwayT > 1.f) || (S.AwayT > 2.f && Far > 7000.f) || Far > 45000.f)) { Dismiss(S); return; }   // saliti a bordo con te
	const int32 Planet = EyeTerra::PlanetAtWorld(At.X);
	S.SpawnT -= Dt;
	if (S.FootT > 2.f && S.SpawnT <= 0.f && Here < MateNum && !Me->IsInMenu())
	{
		// uno alla volta: un soldato vero costa 10 ms
		S.SpawnT = 0.5f;
		int32 i = 0;
		while (i < MateNum && S.Who[i].IsValid()) { ++i; }
		FVector Spot;
		AEyeTerraDirector* D = AEyeTerraDirector::Get(Me);
		if (i < MateNum && D && FindSpot(Me, Spot, ++S.Tries > 8))
		{
			S.Tries = 0;
			if (AEyeTerraEnemy* E = D->SpawnEnemy(i == 2 ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, Spot))
			{
				E->SetMarksman(i == 1);
				E->MakeSoldier(S.Side, true);
				E->Recruit(Me);
				E->NpcName = Name(S.Side, i);
				E->MakeMate(i, S.Side, GradeMul(S.Kills[i]));
				E->SetActorRotation(FRotator(0.f, Me->GetView().Yaw, 0.f));
				S.Who[i] = E;
				UE_LOG(LogTemp, Display, TEXT("EyeCompagni: %s (%s, %s, %d uccisioni) a %.0f m"), *E->NpcName, Role(i), Grade(S.Kills[i]), S.Kills[i], FVector::Dist(Spot, At) / 100.f);
				if (S.Order != Follow) { Give(S, S.Order, S.At, Me->GetView().Yaw, S.Foe.Get()); }
				if (Here == MateNum - 1)
				{
					if (S.Planet != Planet) { S.Planet = Planet; Say(S, AnyUp(S) >= 0 ? AnyUp(S) : 0, Hello, false); }
				}
				else if (S.bMet[i] && Here > 0) { Say(S, i, Back, false); }
				S.bMet[i] = true;
			}
		}
	}
	if (Here == 0) { S.HoldT = -1.f; return; }

	// un compagno appiccicato alla telecamera non si vede (le ali dei Fedeli riempivano lo schermo in un cunicolo)
	if (const APlayerController* C = Cast<APlayerController>(Me->GetController()); C && C->PlayerCameraManager)
	{
		const FVector Cam = C->PlayerCameraManager->GetCameraLocation();
		for (int32 i = 0; i < MateNum; ++i)
		{
			AEyeTerraEnemy* E = S.Who[i].Get();
			if (!E) { continue; }
			const float D = FVector::Dist(E->GetCenter(), Cam), In = S.Side == 1 ? 200.f : 95.f;
			const bool bHide = E->IsHidden() ? D < In * 1.25f : D < In;
			if (bHide != E->IsHidden() && !E->IsMateDown()) { E->SetActorHiddenInGame(bHide); }
			else if (E->IsMateDown() && E->IsHidden()) { E->SetActorHiddenInGame(false); }
		}
	}

	// --- l'ordine finito? ---
	if (S.Order == Attack)
	{
		bool bOver = false;
		if (S.bFoeGiven)
		{
			const AActor* A = S.Foe.Get();
			const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A);
			const AEyeVehicle* V = Cast<AEyeVehicle>(A);
			bOver = !A || (E && E->IsDead()) || (V && V->IsWrecked()) || FVector::Dist(A->GetActorLocation(), At) > 35000.f;
		}
		else if (S.OrderAge > 6.f)
		{
			// sono arrivati e non c'e' piu' nessuno
			bool bBusy = false;
			for (const TWeakObjectPtr<AEyeTerraEnemy>& W : S.Who) { const AEyeTerraEnemy* E = W.Get(); bBusy |= E && !E->IsMateDown() && (E->IsAlerted() || FVector::Dist2D(E->GetActorLocation(), S.At) > 900.f); }
			bOver = !bBusy || S.OrderAge > 60.f;
		}
		if (bOver)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeCompagni: attacco finito dopo %.0f s, tornano"), S.OrderAge);
			Give(S, Follow, At, 0.f, nullptr);
		}
	}

	// --- parlano da soli ---
	bool bFight = false;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& W : S.Who) { const AEyeTerraEnemy* E = W.Get(); bFight |= E && E->IsAlerted() && E->HasTarget(); }
	const int32 Up = AnyUp(S);
	if (Up >= 0)
	{
		if (bFight && S.SpotT <= 0.f) { Say(S, Up, Spotted, false); }
		if (bFight) { S.SpotT = 25.f; S.IdleT = FMath::Max(S.IdleT, 45.f); }   // di nuovo solo dopo 25 s di calma
		if (!Me->IsDead() && Me->GetHealth() < 30.f && S.YouT <= 0.f) { S.YouT = 40.f; Say(S, Up, YouHurt, true); }
		S.IdleT -= Dt;
		if (S.IdleT <= 0.f)
		{
			S.IdleT = FMath::FRandRange(100.f, 200.f);
			const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Me);
			if (!bFight && !(Bot && Bot->GetLineAlpha() > 0.f)) { Say(S, Up, Idle, false); }
		}
	}

	// --- il tasto X ---
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!PC || Me->IsDead() || Me->IsInMenu() || Me->IsRiding() || Me->IsInEditor() || Me->IsShipEditing() || AEyeWar::IsGeneralWheelOpen(Me) || AEyeWar::IsGeneralAiming(Me)) { S.HoldT = -1.f; }
	// per gli Fnord X e' la ragnatela: l'ordine e' ALT + X. La virgola e' quello che manda il controller
	else if ((PC->WasInputKeyJustPressed(EKeys::X) && (Me->GetFaction() != 2 || PC->IsInputKeyDown(EKeys::LeftAlt) || PC->IsInputKeyDown(EKeys::RightAlt))) || PC->WasInputKeyJustPressed(EKeys::Comma)) { S.HoldT = 0.f; }
	else if (S.HoldT >= 0.f && (PC->IsInputKeyDown(EKeys::X) || PC->IsInputKeyDown(EKeys::Comma)))
	{
		S.HoldT += Dt;
		if (S.HoldT > HoldTime) { S.HoldT = -1.f; CallBack(Me); }
	}
	else if (S.HoldT >= 0.f)
	{
		S.HoldT = -1.f;
		if (S.Cool <= 0.f)
		{
			S.Cool = 0.4f;
			const EOrder O = Command(Me);
			if (O == Follow) { Me->ShowMessage(TEXT("ORDINE: GUARDA UN NEMICO O IL TERRENO"), 2.f); }
			else if (UEyeSfx* X = UEyeSfx::Get(Me)) { X->Play2D(TEXT("bell"), 0.4f, O == Attack ? 1.7f : 1.3f); }
		}
	}
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCompagniTest"));
	if (bTest) { Test(Me, Dt); }
}

// ----------------------------------------------------------------------
// Il soldato che e' un compagno
// ----------------------------------------------------------------------
void AEyeTerraEnemy::MakeMate(int32 Slot, int32 Faction, float Power)
{
	MateSlot = Slot;
	MateSide = Faction;
	MateDown = 0.f;
	SetMatePower(Power);
	Health = StartHealth;
}

void AEyeTerraEnemy::SetMatePower(float Power)
{
	MatePower = Power;
	const float Full = (Kind == EEyeEnemyKind::Brute ? 420.f : 220.f) * Power;
	Health += FMath::Max(0.f, Full - StartHealth);
	StartHealth = Full;
	Health = FMath::Min(Health, StartHealth);
}

float AEyeTerraEnemy::MateHurt(float Damage, const FVector& Dir, AActor* By)
{
	if (MateDown > 0.f) { return 0.f; }
	if (Cast<AEyeSurvivor>(By)) { EyeMates::Tell(this, EyeMates::Friendly); return 0.f; }   // i tuoi colpi non gli fanno niente
	if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(By); E && !E->IsDead())
	{
		if (E->IsAlly()) { return 0.f; }
		if (!MateFoe.IsValid() && IsEnemyOf(E)) { Target = const_cast<AEyeTerraEnemy*>(E); }
	}
	Health -= Damage;
	MateCalm = 0.f;
	FlinchTime = 0.18f;
	BleedFX(GetCenter() - Dir * 20.f, Dir, FMath::Clamp((int32)(Damage / 5.f), 4, 14));
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_flesh"), GetCenter(), 0.8f, FMath::FRandRange(0.85f, 1.15f), 4000.f); }
	if (Health <= 0.f) { MateFall(Dir); return Damage; }
	if (Health < StartHealth * 0.45f) { EyeMates::Tell(this, EyeMates::Hurt); }
	Alert(By ? By->GetActorLocation() : GetActorLocation() - Dir * 1000.f);
	return Damage;
}

void AEyeTerraEnemy::MateFall(const FVector& Dir)
{
	if (MateDown > 0.f) { return; }
	Health = 1.f;
	MateDown = 40.f;
	DownTime = MateDown;
	BurstLeft = 0;
	Target = nullptr;
	SetFall(Dir.IsNearlyZero() ? -GetActorForwardVector() : Dir);
	EyeMates::Tell(this, EyeMates::Down);
	UE_LOG(LogTemp, Display, TEXT("EyeCompagni: %s e' a terra"), *NpcName);
}

void AEyeTerraEnemy::MateRise()
{
	if (MateDown <= 0.f) { return; }
	MateDown = 0.f;
	DownTime = FMath::Min(DownTime, 0.05f);
	Health = StartHealth * 0.6f;
	EyeMates::Tell(this, EyeMates::Risen);
	UE_LOG(LogTemp, Display, TEXT("EyeCompagni: %s si rialza"), *NpcName);
}

void AEyeTerraEnemy::TickMate(float Dt)
{
	if (MateSlot < 0 || bDead) { return; }
	if (MateDown > 0.f)
	{
		MateDown -= Dt;
		DownTime = FMath::Max(DownTime, 0.2f);
		if (MateDown <= 0.f) { MateDown = 0.1f; MateRise(); }
		return;
	}
	MateCalm += Dt;
	if (MateCalm > 6.f) { Health = FMath::Min(StartHealth, Health + StartHealth * 0.05f * Dt); }
	if (AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(MateFoe.Get()); E && E->IsDead()) { MateFoe.Reset(); }
}

void AEyeTerraEnemy::MateOrder(uint8 Order, const FVector& At, float InYaw, AActor* Foe)
{
	MateFoe = Foe;
	bWaiting = Order != EyeMates::Follow;   // non ti corre dietro
	if (Order == EyeMates::Follow)
	{
		ClearPost();
		bAlerted = false;
		Target = nullptr;
	}
	else if (Foe)
	{
		ClearPost();
		Target = Foe;
		Alert(Foe->GetActorLocation());
	}
	else { SetPost(At, InYaw, false); }
}

// ----------------------------------------------------------------------
// Lo schermo: i nomi sulla testa, l'ordine, le righe della vita (solo quando serve), le parole
// ----------------------------------------------------------------------
void AEyeTerraHUD::DrawMates(AEyeSurvivor* P)
{
	using namespace EyeMates;
	TArray<FView> All;
	EOrder Order;
	FVector At;
	float Since;
	if (!Views(this, All, Order, At, Since)) { return; }
	const float SW = Canvas->ClipX, SH = Canvas->ClipY;
	const FLinearColor Green(0.45f, 1.f, 0.5f), Red(1.f, 0.35f, 0.2f), Bone(0.92f, 0.9f, 0.82f);
	const FVector Eye = P->GetEye(), Fwd = P->GetView().Vector();
	bool bShow = Since < 6.f || EyeHudFocus::ShowAll(PlayerOwner);
	for (const FView& V : All)
	{
		bShow |= V.E->IsMateDown() || V.E->MateHealth01() < 0.6f;
		const FVector Head = V.E->GetHeadLocation() + FVector(0.f, 0.f, 45.f);
		const FVector To = Head - Eye;
		const float D = To.Size();
		if (V.E->IsMateDown()) { DrawMarker(P, V.E->GetCenter(), FString::Printf(TEXT("%s A TERRA"), *V.Name.ToUpper()), Red); continue; }
		if (D > 4000.f || D < 60.f || FVector::DotProduct(To / D, Fwd) < 0.9f) { continue; }
		const FVector2D S(Project(Head));
		const float A = FMath::Clamp((4000.f - D) / 1200.f, 0.f, 0.9f), Sz = 0.66f * U, NW = TextWidth(V.Name, Sz);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * A), S.X - NW * 0.5f - 7.f * U, S.Y - 20.f * U, NW + 14.f * U, 25.f * U);
		Text(V.Name, S.X - NW * 0.5f, S.Y - 18.f * U, FLinearColor(Green.R, Green.G, Green.B, A), Sz);
	}
	if (Order == Attack || (Order == Defend && (Since < 8.f || FVector::Dist(At, Eye) > 3500.f))) { DrawMarker(P, At + FVector(0.f, 0.f, 330.f), Order == Attack ? TEXT("ATTACCATE") : TEXT("DIFENDETE"), Order == Attack ? Red : Green); }
	if (bShow)
	{
		const float Row = 25.f * U, W = 270.f * U, X = 40.f * U, H = Row * (All.Num() + 1) + 10.f * U, Y = SH * 0.70f - H;
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.62f), X, Y, W, H);
		static const TCHAR* Doing[] = { TEXT("CON TE"), TEXT("DIFENDONO"), TEXT("ATTACCANO") };
		Text(FString::Printf(TEXT("LA SQUADRA: %s"), Doing[Order]), X + 10.f * U, Y + 4.f * U, Green, 0.5f * U);
		for (int32 i = 0; i < All.Num(); ++i)
		{
			const FView& V = All[i];
			const float Yr = Y + Row * (i + 1) + 5.f * U, HP = V.E->IsMateDown() ? 0.f : V.E->MateHealth01();
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X + 10.f * U, Yr + 18.f * U, W - 20.f * U, 3.f * U);
			DrawRect(HP > 0.35f ? Green : Red, X + 10.f * U, Yr + 18.f * U, (W - 20.f * U) * HP, 3.f * U);
			Text(V.Name, X + 10.f * U, Yr, Bone, 0.5f * U);
			const FString R = V.E->IsMateDown() ? FString(TEXT("A TERRA")) : FString::Printf(TEXT("%s  %d"), Grade(V.Kills), V.Kills);
			Text(R, X + W - 10.f * U - TextWidth(R, 0.44f * U), Yr + 1.f * U, V.E->IsMateDown() ? Red : Bone * 0.8f, 0.44f * U);
		}
	}
	// le parole: sopra a quelle del compagno (Veggente, Serafino, ragno)
	FString Who, Said;
	float A;
	const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(P);
	const bool bBot = Bot && Bot->GetLineAlpha() > 0.f && !Bot->GetLine().IsEmpty();   // (Claude di Simo) una voce sola in basso: prima il compagno
	if (!bBot && EyeMates::Line(this, Who, Said, A))
	{
		const float Y = SH - 225.f * U, Sz = 0.72f * U;
		const FString N = Who.ToUpper() + TEXT(":  ");
		const float NW = TextWidth(N, Sz), W = NW + TextWidth(Said, Sz), X = (SW - W) * 0.5f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f * A), X - 22.f * U, Y - 8.f * U, W + 44.f * U, 42.f * U);
		Text(N, X, Y, FLinearColor(Green.R, Green.G, Green.B, A), Sz);
		Text(Said, X + NW, Y, FLinearColor(Bone.R, Bone.G, Bone.B, A), Sz);
	}
}

// ----------------------------------------------------------------------
// La prova: -nomenu -EyeCompagniTest
// ----------------------------------------------------------------------
namespace
{
	void Test(AEyeSurvivor* Me, float Dt)
	{
		static int32 Step = 0;
		static float T = 0.f;
		static FVector Aim;
		static TWeakObjectPtr<AEyeTerraEnemy> Foe;
		FState& S = State(Me);
		T += Dt;
		auto Next = [&]() { ++Step; T = 0.f; };
		auto Snap = [&](const TCHAR* N)
		{
			// chi c'e' davanti alla faccia
			for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { const float D = FVector::Dist(It->GetActorLocation(), Me->GetActorLocation()); if (D < 1200.f) { UE_LOG(LogTemp, Display, TEXT("EyeCompagniTest: vicino %s '%s' tipo %d parte %d a %.1f m"), *It->GetName(), *It->NpcName, (int32)It->GetKind(), (int32)It->GetTeam(), D / 100.f); } }
			for (float y = -25.f; y <= 25.f; y += 5.f)
			{
				FVector H; int32 Id = -1;
				if (AEyeHorde::RayHit(Me, Me->GetEye() - FVector(0.f, 0.f, 50.f), FRotator(0.f, Me->GetView().Yaw + y, 0.f).Vector(), 500.f, H, Id)) { UE_LOG(LogTemp, Display, TEXT("EyeCompagniTest: folla %d (%s) a %.1f m, %.0f gradi"), Id, Id >= AEyeCitizens::FirstId ? TEXT("cittadino") : TEXT("soldato"), FVector::Dist(H, Me->GetEye()) / 100.f, y); }
			}
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeCompagni_%s"), N), true, false);
		};
		auto Dist = [&](const FVector& To) { FString L; for (const auto& W : S.Who) { L += W.IsValid() ? FString::Printf(TEXT("%.0f m  "), FVector::Dist2D(W->GetActorLocation(), To) / 100.f) : FString(TEXT("manca  ")); } return L; };
		auto LookAt = [&](const FVector& To) { const FRotator R = (To - Me->GetEye()).Rotation(); Me->SetView(R.Yaw, R.Pitch); };
		auto Verdict = [](bool b, const TCHAR* What, const FString& More) { UE_LOG(LogTemp, Display, TEXT("EyeCompagniTest: %s %s (%s)"), b ? TEXT("OK") : TEXT("BLOCCATO"), What, *More); };
		auto Key = [](bool bDown)
		{
			if (!FSlateApplication::IsInitialized()) { return; }
			const FKeyEvent Ev(EKeys::X, FModifierKeysState(), 0, false, 0, 0);
			if (bDown) { FSlateApplication::Get().ProcessKeyDownEvent(Ev); } else { FSlateApplication::Get().ProcessKeyUpEvent(Ev); }
		};
		bool bAll = true;
		for (const auto& W : S.Who) { bAll &= W.IsValid(); }
		switch (Step)
		{
		case 0:
			if (bAll && T > 3.f) { Verdict(true, TEXT("ci sono tutti e tre"), Dist(Me->GetActorLocation())); Me->SetView(Me->GetView().Yaw + 180.f, -4.f); Next(); }
			else if (T > 25.f) { Verdict(false, TEXT("ci sono tutti e tre"), Dist(Me->GetActorLocation())); Next(); }
			break;
		case 1:
			if (T < 0.7f && S.Who[0].IsValid()) { LookAt(S.Who[0]->GetHeadLocation()); }
			if (T > 0.8f) { Snap(TEXT("1_squadra")); Me->SetView(Me->GetView().Yaw + 90.f, -9.f); Next(); }
			break;
		case 2:
			if (T > 0.8f && T - Dt <= 0.8f) { Key(true); }
			else if (T > 0.9f && T - Dt <= 0.9f) { Key(false); }
			else if (T > 1.1f) { const EOrder O = S.Order; Aim = S.At; Verdict(O == Defend, TEXT("ordine: difendete"), FString::Printf(TEXT("a %.0f m"), FVector::Dist2D(Aim, Me->GetActorLocation()) / 100.f)); Next(); }
			break;
		case 3:
			if (T > 9.f)
			{
				int32 In = 0;
				for (const auto& W : S.Who) { In += W.IsValid() && FVector::Dist2D(W->GetActorLocation(), Aim) < 800.f ? 1 : 0; }
				Verdict(In >= 2, TEXT("sono arrivati al posto"), Dist(Aim));
				Snap(TEXT("2_difendono"));
				Next();
			}
			break;
		case 4:
			if (T > 0.5f)
			{
				FVector At;
				if (AEyeTerraDirector* D = AEyeTerraDirector::Get(Me); D && FindSpot(Me, At, true))
				{
					Foe = D->SpawnEnemy(EEyeEnemyKind::Bandit, At);
					if (Foe.IsValid()) { Foe->SetTeam(EyeTeam::Bandits, true); LookAt(Foe->GetCenter()); }
				}
				Next();
			}
			break;
		case 5:
			if (Foe.IsValid() && T < 0.4f) { LookAt(Foe->GetCenter()); }
			else if (T >= 0.4f) { const EOrder O = Command(Me); Verdict(O == Attack, TEXT("ordine: attaccate"), S.Foe == Foe ? TEXT("proprio lui") : TEXT("un altro")); Next(); }
			break;
		case 6:
			if (T > 1.2f && T - Dt <= 1.2f) { Snap(TEXT("3_attaccano")); }
			if (!Foe.IsValid() || Foe->IsDead() || T > 20.f)
			{
				Verdict(!Foe.IsValid() || Foe->IsDead(), TEXT("nemico abbattuto"), FString::Printf(TEXT("in %.1f s, uccisioni %d %d %d"), T, S.Kills[0], S.Kills[1], S.Kills[2]));
				if (AEyeTerraEnemy* E = S.Who[0].Get()) { FPointDamageEvent Ev; Ev.Damage = 900.f; Ev.ShotDirection = FVector::ForwardVector; E->TakeDamage(900.f, Ev, nullptr, Foe.Get()); }
				Next();
			}
			break;
		case 7:
			if (S.Who[0].IsValid() && T > 0.8f) { LookAt(S.Who[0]->GetCenter()); }
			if (T > 2.f)
			{
				Verdict(S.Who[0].IsValid() && !S.Who[0]->IsDead() && S.Who[0]->IsMateDown(), TEXT("a terra ma vivo"), Dist(Me->GetActorLocation()));
				Snap(TEXT("4_a_terra"));
				Next();
			}
			break;
		case 8:
			if (T > 0.5f) { Use(Me, S.Who[0].Get()); Next(); }
			break;
		case 9:
			if (T > 2.5f) { Verdict(S.Who[0].IsValid() && !S.Who[0]->IsDown() && S.Who[0]->MateHealth01() > 0.5f, TEXT("rialzato"), S.Who[0].IsValid() ? FString::Printf(TEXT("vita %.0f%%"), S.Who[0]->MateHealth01() * 100.f) : FString()); Key(true); Next(); }
			break;
		case 10:
			if (T > 0.6f && T - Dt <= 0.6f) { Key(false); Verdict(S.Order == Follow && S.OrderAge < 0.6f, TEXT("X tenuto: con me"), FString::Printf(TEXT("ordine %d da %.1f s"), (int32)S.Order, S.OrderAge)); }
			if (T > 7.f)
			{
				int32 In = 0;
				for (const auto& W : S.Who) { In += W.IsValid() && FVector::Dist2D(W->GetActorLocation(), Me->GetActorLocation()) < 1500.f ? 1 : 0; }
				Verdict(In >= 2, TEXT("di nuovo con me"), Dist(Me->GetActorLocation()));
				Snap(TEXT("5_con_me"));
				Next();
			}
			break;
		case 11:
			if (T > 1.f && S.Who[1].IsValid())
			{
				S.Kills[1] = 14;
				OnKill(S.Who[1].Get());
				FState R;
				R.Side = S.Side;
				Load(R);
				Verdict(S.Kills[1] == 15 && GradeOf(15) == 1 && R.Kills[1] == 15, TEXT("promosso e salvato"), FString::Printf(TEXT("%s, riletto %d"), Grade(S.Kills[1]), R.Kills[1]));
				Forget();
				Load(R);
				Verdict(R.Kills[1] == 0, TEXT("nuova partita: di nuovo reclute"), FString::FromInt(R.Kills[1]));
			}
			if (T > 1.f) { UE_LOG(LogTemp, Display, TEXT("EyeCompagniTest: FINE")); FPlatformMisc::RequestExit(false); Next(); }
			break;
		default: break;
		}
	}
}
