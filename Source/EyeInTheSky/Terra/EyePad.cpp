// EYE IN THE SKY - (Claude di Simo) il controller: vedi EyePad.h
#include "Terra/EyePad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeVehicle.h"
#include "Space/EyeTerraSpace.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

namespace
{
	using namespace EyePad;

	// Hold = il tasto resta giu' finche' tieni; Tap2 = un tocco fa un tasto, tenere ne fa un altro
	enum EKind : uint8 { KNone, KHold, KTap2, KSprint, KCrouch, KCast };
	struct FBind { EKind Kind = KNone; FKey Tap, Hold; const TCHAR* TapText = TEXT(""); const TCHAR* HoldText = TEXT(""); bool bCastTap = false, bCrouchTap = false; };

	FBind H(const FKey& K, const TCHAR* T) { FBind B; B.Kind = KHold; B.Tap = K; B.TapText = T; return B; }
	FBind T2(const FKey& K, const TCHAR* T, const FKey& K2, const TCHAR* Tk) { FBind B; B.Kind = KTap2; B.Tap = K; B.TapText = T; B.Hold = K2; B.HoldText = Tk; return B; }
	FBind Cast() { FBind B; B.Kind = KCast; B.TapText = TEXT("abilita' della classe (campagna: lancia il potere)"); return B; }
	FBind CastWheel() { FBind B = T2(FKey(), TEXT("abilita' della classe (campagna: lancia il potere)"), EKeys::Q, TEXT("(campagna) ruota dei poteri")); B.bCastTap = true; return B; }
	FBind Sprint() { FBind B; B.Kind = KSprint; B.Tap = EKeys::LeftShift; B.TapText = TEXT("corri"); return B; }
	FBind Crouch() { FBind B; B.Kind = KCrouch; B.Tap = EKeys::C; B.TapText = TEXT("abbassati, scivola"); return B; }
	FBind CrouchOr(const FKey& K, const TCHAR* Tk) { FBind B = T2(EKeys::C, TEXT("abbassati, scivola"), K, Tk); B.bCrouchTap = true; return B; }

	FBind GMap[3][CtxNum][Num];
	bool GWar = false;   // guerra eterna: niente poteri, i loro pulsanti sono le abilita' della classe
	bool GMade = false;

	void MakeMap()
	{
		if (GMade) { return; }
		GMade = true;
		for (int32 L = 0; L < 3; ++L)
		{
			FBind* F = GMap[L][Foot];
			F[Up] = T2(EKeys::V, TEXT("prima / terza persona"), EKeys::T, TEXT("ruota dei veicoli"));
			F[Down] = T2(EKeys::H, TEXT("medicina"), EKeys::Comma, TEXT("ordine alla squadra (guerra eterna: con me)"));
			F[Left] = T2(EKeys::P, TEXT("richiamo alla squadra (campagna: abilita' della classe)"), EKeys::End, TEXT("con me"));
			F[Right] = T2(EKeys::U, TEXT("compagno di fazione"), EKeys::K, TEXT("nave (campagna), RAGNATELA (Fnord nella guerra eterna)"));
			F[View] = T2(EKeys::M, TEXT("mappa"), EKeys::Tab, TEXT("zaino e poteri"));
			F[L3] = Sprint();
			F[RT] = H(EKeys::LeftMouseButton, TEXT("attacca"));
			F[X] = T2(EKeys::R, TEXT("ricarica"), EKeys::F, TEXT("usa, sali, apri"));
			// A: CLASSICA
			F[LT] = H(EKeys::RightMouseButton, TEXT("mira"));
			F[LB] = CastWheel();
			F[RB] = H(EKeys::G, TEXT("granata"));
			F[R3] = H(EKeys::E, TEXT("mischia, esecuzione"));
			F[A] = H(EKeys::SpaceBar, TEXT("salta"));
			F[B] = CrouchOr(EKeys::L, TEXT("torcia"));
			F[Y] = T2(EKeys::MouseScrollUp, TEXT("arma dopo"), EKeys::Y, TEXT("ruota delle armi"));
			if (L == 1)
			{
				F[LB] = H(EKeys::SpaceBar, TEXT("salta"));
				F[RB] = H(EKeys::E, TEXT("mischia, esecuzione"));
				F[R3] = Crouch();
				F[A] = CastWheel();
				F[B] = T2(EKeys::G, TEXT("granata"), EKeys::L, TEXT("torcia"));
			}
			if (L == 2)
			{
				F[LT] = Cast();
				F[LB] = T2(EKeys::T, TEXT("granata (campagna: potere dopo)"), EKeys::Q, TEXT("(campagna) ruota dei poteri"));
				F[RB] = T2(EKeys::MouseScrollUp, TEXT("arma dopo"), EKeys::Y, TEXT("ruota delle armi"));
				F[R3] = H(EKeys::RightMouseButton, TEXT("mira"));
				F[B] = CrouchOr(EKeys::G, TEXT("granata"));
				F[Y] = T2(EKeys::E, TEXT("mischia, esecuzione"), EKeys::L, TEXT("torcia"));
			}
			// alla guida: a terra e in barca
			FBind* D = GMap[L][Drive];
			D[RT] = H(EKeys::W, TEXT("accelera"));
			D[LT] = H(EKeys::S, TEXT("frena, retromarcia"));
			D[RB] = H(EKeys::LeftMouseButton, TEXT("spara"));
			D[LB] = H(EKeys::RightMouseButton, TEXT("seconda arma"));
			D[A] = H(EKeys::LeftShift, TEXT("turbo"));
			D[B] = H(EKeys::SpaceBar, TEXT("freno a mano"));
			D[X] = T2(EKeys::R, TEXT("ricarica"), EKeys::F, TEXT("scendi"));
			D[Up] = H(EKeys::V, TEXT("prima / terza persona"));
			D[Down] = H(EKeys::LeftAlt, TEXT("guardati intorno"));
			D[View] = T2(EKeys::M, TEXT("mappa"), EKeys::Tab, TEXT("zaino e poteri"));
			// volanti, sottomarini, gundam: A su, B giu'
			FBind* V = GMap[L][Air];
			for (int32 b = 0; b < Num; ++b) { V[b] = D[b]; }
			V[A] = H(EKeys::SpaceBar, TEXT("sali, salta"));
			V[B] = H(EKeys::LeftControl, TEXT("scendi, immergiti"));
			V[L3] = H(EKeys::LeftShift, TEXT("turbo"));
			// al timone della nave
			FBind* N = GMap[L][Fly];
			N[RT] = H(EKeys::LeftMouseButton, TEXT("spara"));
			N[LT] = H(EKeys::RightMouseButton, TEXT("aggancia il bersaglio"));
			N[LB] = H(EKeys::A, TEXT("rolla a sinistra"));
			N[RB] = H(EKeys::D, TEXT("rolla a destra"));
			N[A] = H(EKeys::SpaceBar, TEXT("sali"));
			N[B] = H(EKeys::LeftControl, TEXT("scendi"));
			N[Y] = H(EKeys::LeftShift, TEXT("postbruciatore"));
			N[X] = T2(EKeys::L, TEXT("atterra"), EKeys::F, TEXT("lascia il timone, esci"));
			N[L3] = H(EKeys::J, TEXT("ipervolo (tieni: viaggio)"));
			N[Up] = H(EKeys::V, TEXT("prima / terza persona"));
			N[Down] = H(EKeys::X, TEXT("freno di colpo"));
			N[Left] = H(EKeys::Q, TEXT("bordata a sinistra"));
			N[Right] = H(EKeys::E, TEXT("bordata a destra"));
			N[R3] = H(EKeys::LeftAlt, TEXT("guardati intorno"));
			N[View] = T2(EKeys::M, TEXT("carta stellare"), EKeys::B, TEXT("elenco delle battaglie"));
			// l'editor della nave
			FBind* E = GMap[L][Edit];
			E[RT] = H(EKeys::LeftMouseButton, TEXT("metti un pezzo"));
			E[LT] = H(EKeys::RightMouseButton, TEXT("togli"));
			E[LB] = H(EKeys::Q, TEXT("pezzo prima"));
			E[RB] = H(EKeys::E, TEXT("pezzo dopo"));
			E[A] = H(EKeys::SpaceBar, TEXT("sali"));
			E[B] = H(EKeys::LeftControl, TEXT("scendi"));
			E[X] = H(EKeys::R, TEXT("stile"));
			E[Y] = H(EKeys::G, TEXT("salva"));
			E[L3] = H(EKeys::LeftShift, TEXT("piu' veloce"));
			E[View] = H(EKeys::N, TEXT("esci dall'editor"));
			E[Up] = H(EKeys::One, TEXT("scafo"));
			E[Right] = H(EKeys::Two, TEXT("difesa"));
			E[Down] = H(EKeys::Three, TEXT("armi"));
			E[Left] = H(EKeys::Four, TEXT("propulsori"));
			// a terra, da morto
			FBind* M = GMap[L][Dead];
			M[A] = H(EKeys::F, TEXT("rinasci"));
			M[X] = H(EKeys::F, TEXT("rinasci"));
			M[Up] = H(EKeys::W, TEXT("squadra prima")); M[Down] = H(EKeys::S, TEXT("squadra dopo"));
			M[Left] = H(EKeys::A, TEXT("posto prima")); M[Right] = H(EKeys::D, TEXT("posto dopo"));
			// nei menu del gioco: la levetta muove il puntatore
			FBind* U = GMap[L][Menus];
			U[A] = H(EKeys::LeftMouseButton, TEXT("scegli")); U[RT] = H(EKeys::LeftMouseButton, TEXT("scegli"));
			U[X] = H(EKeys::RightMouseButton, TEXT("togli"));
			U[B] = H(EKeys::Escape, TEXT("chiudi")); U[View] = H(EKeys::Escape, TEXT("chiudi"));
			U[LB] = H(EKeys::Q, TEXT("scheda prima")); U[RB] = H(EKeys::E, TEXT("scheda dopo"));
			U[Up] = H(EKeys::MouseScrollUp, TEXT("scorri su")); U[Down] = H(EKeys::MouseScrollDown, TEXT("scorri giu'"));
			U[Left] = H(EKeys::Left, TEXT("sinistra")); U[Right] = H(EKeys::Right, TEXT("destra"));
			U[Y] = H(EKeys::F, TEXT("usa"));
		}
	}

	// ------------------------------------------------------------------ opzioni
	struct FOptDef { const TCHAR* Key; const TCHAR* Name; int32 Def, Lo, Hi, Step; };
	const FOptDef Defs[OptNum] = {
		{ TEXT("PadConfig"), TEXT("CONFIGURAZIONE"), 0, 0, 2, 1 },
		{ TEXT("PadSens"), TEXT("SENSIBILITA' DI MIRA"), 100, 20, 300, 10 },
		{ TEXT("PadSensGuida"), TEXT("SENSIBILITA' MEZZI E NAVI"), 100, 20, 300, 10 },
		{ TEXT("PadInverti"), TEXT("ASSE VERTICALE"), 0, 0, 1, 1 },
		{ TEXT("PadMorta"), TEXT("ZONA MORTA LEVETTE"), 18, 5, 40, 1 },
		{ TEXT("PadMancino"), TEXT("LEVETTE"), 0, 0, 1, 1 },
		{ TEXT("PadVibra"), TEXT("VIBRAZIONE"), 100, 0, 100, 10 },
		{ TEXT("PadMira"), TEXT("AIUTO ALLA MIRA"), 50, 0, 100, 25 } };
	int32 GOpt[OptNum];
	uint8 GPerm[CtxNum][Num];
	bool GLoaded = false;

	void SavePerm()
	{
		if (!GConfig) { return; }
		for (int32 c = 0; c <= Fly; ++c)
		{
			FString S;
			for (int32 b = 0; b < Num; ++b) { S.AppendChar(TCHAR('a' + GPerm[c][b])); }
			GConfig->SetString(TEXT("EyeInTheSky"), *FString::Printf(TEXT("PadTasti%d"), c), *S, GGameUserSettingsIni);
		}
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	void Load()
	{
		if (GLoaded) { return; }
		GLoaded = true;
		MakeMap();
		for (int32 c = 0; c < CtxNum; ++c) { for (int32 b = 0; b < Num; ++b) { GPerm[c][b] = (uint8)b; } }
		for (int32 o = 0; o < OptNum; ++o)
		{
			GOpt[o] = Defs[o].Def;
			if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), Defs[o].Key, GOpt[o], GGameUserSettingsIni); }
			GOpt[o] = FMath::Clamp(GOpt[o], Defs[o].Lo, Defs[o].Hi);
		}
		for (int32 c = 0; c <= Fly && GConfig; ++c)
		{
			FString S;
			if (!GConfig->GetString(TEXT("EyeInTheSky"), *FString::Printf(TEXT("PadTasti%d"), c), S, GGameUserSettingsIni) || S.Len() != Num) { continue; }
			// vale solo se e' davvero uno scambio: ogni pulsante una volta sola
			uint32 Seen = 0;
			for (int32 b = 0; b < Num; ++b) { const int32 V = S[b] - 'a'; if (V >= 0 && V < Num) { Seen |= 1u << V; } }
			if (Seen == (1u << Num) - 1) { for (int32 b = 0; b < Num; ++b) { GPerm[c][b] = (uint8)(S[b] - 'a'); } }
		}
	}
	const FBind& BindOf(ECtx C, int32 B)
	{
		Load();
		const int32 L = GOpt[Layout], W = GPerm[C][B];
		const FBind& Bn = GMap[L][C][W];
		if (!GWar || C != Foot) { return Bn; }
		static const FBind One = H(EKeys::Q, TEXT("abilita' della classe")), Two = H(EKeys::G, TEXT("granata")),
			Call = T2(EKeys::T, TEXT("richiamo alla squadra"), EKeys::P, TEXT("con me")), Med = T2(EKeys::H, TEXT("medicina"), EKeys::P, TEXT("con me"));
		if (Bn.Kind == KCast || Bn.bCastTap) { return One; }
		if (L == 2 && W == LB) { return Two; }
		return W == Left ? Call : W == Down ? Med : Bn;
	}

	// ------------------------------------------------------------------ stato
	struct FBtnState { bool bDown = false, bStale = false, bHolding = false; float T = 0.f, HoldT = 0.f, Pulse = 0.f; };
	FBtnState GBtn[Num];
	FVector2D GStick[2];         // sinistra, destra (grezze)
	float GTrig[2] = { 0.f, 0.f };
	bool GActive = false, GInject = false, GCast = false, GRun = false, GDuck = false;
	ECtx GCtx = Foot;
	TSet<FKey> GHeld;
	TWeakObjectPtr<APlayerController> GPC;
	FVector2D GCursor = FVector2D::ZeroVector;
	float GTurn = 0.f;
	constexpr float HoldAt = 0.2f;

	FVector2D Stick(int32 I)
	{
		const FVector2D V = GStick[(GOpt[EyePad::Swap] != 0) ? 1 - I : I];
		const float Z = GOpt[Dead0] / 100.f, S = V.Size();
		return S <= Z ? FVector2D::ZeroVector : V / S * FMath::Min(1.f, (S - Z) / (0.97f - Z));
	}

	ECtx ContextOf(const AEyeSurvivor* P)
	{
		if (!P) { return Menus; }
		if (P->IsDead()) { return Dead; }
		if (P->IsInMenu()) { return Menus; }
		if (P->IsShipEditing()) { return Edit; }
		if (P->IsRiding() || AEyeTerraSpace::OwnsHelmKeys(P)) { return Fly; }
		if (const AEyeVehicle* V = P->GetDriving())
		{
			const EEyeVehicleKind K = V->GetKind();
			return K == EEyeVehicleKind::Mech || K == EEyeVehicleKind::Gunship || K == EEyeVehicleKind::Sub ? Air : Drive;
		}
		return Foot;
	}

	void Send(APlayerController* PC, const FKey& K, EInputEvent E)
	{
		const ULocalPlayer* LP = PC->GetLocalPlayer();
		FViewport* VP = LP && LP->ViewportClient ? LP->ViewportClient->Viewport : nullptr;
		TGuardValue<bool> Guard(GInject, true);
		PC->InputKey(FInputKeyEventArgs(VP, FInputDeviceId::CreateFromInternalId(0), K, E, E == IE_Pressed ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
	}
	void ReleaseAll(APlayerController* PC)
	{
		if (PC) { for (const FKey& K : GHeld) { Send(PC, K, IE_Released); } }
		GHeld.Empty();
		GRun = GDuck = GCast = false;
		for (FBtnState& S : GBtn) { S.bStale = S.bDown; S.bHolding = false; S.Pulse = 0.f; S.T = 0.f; }
	}
	void PadTest(APlayerController* PC, float Dt);
}

int32 EyePad::BtnOf(const FKey& K)
{
	static const FKey Keys[Num] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
		EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
		EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_Special_Left };
	for (int32 i = 0; i < Num; ++i) { if (Keys[i] == K) { return i; } }
	return -1;
}

void EyePad::OnKey(const FInputKeyEventArgs& Args)
{
	if (GInject) { return; }
	Load();
	const FKey& K = Args.Key;
	if (!K.IsGamepadKey())
	{
		// un tasto vero o il mouse mosso davvero: si torna a tastiera e mouse
		if (K.IsAnalog() ? FMath::Abs(Args.AmountDepressed) > 3.f : Args.Event == IE_Pressed) { GActive = false; }
		return;
	}
	const float V = Args.AmountDepressed;
	if (K == EKeys::Gamepad_LeftX) { GStick[0].X = V; }
	else if (K == EKeys::Gamepad_LeftY) { GStick[0].Y = V; }
	else if (K == EKeys::Gamepad_RightX) { GStick[1].X = V; }
	else if (K == EKeys::Gamepad_RightY) { GStick[1].Y = V; }
	else if (K == EKeys::Gamepad_LeftTriggerAxis) { GTrig[0] = V; }
	else if (K == EKeys::Gamepad_RightTriggerAxis) { GTrig[1] = V; }
	else if (const int32 B = BtnOf(K); B >= 0 && (Args.Event == IE_Pressed || Args.Event == IE_Released))
	{
		GBtn[B].bDown = Args.Event == IE_Pressed;
	}
	if (K.IsAnalog() ? FMath::Abs(V) > 0.35f : Args.Event == IE_Pressed) { GActive = true; }
}

bool EyePad::IsActive() { return GActive; }

void EyePad::Tick(APlayerController* PC, float Dt)
{
	if (!PC || !PC->IsLocalController()) { return; }
	Load();
	if (GPC.Get() != PC) { ReleaseAll(nullptr); GPC = PC; }
	PadTest(PC, Dt);
	AEyeSurvivor* P = Cast<AEyeSurvivor>(PC->GetPawn());
	const AEyeTerraController* TC = Cast<AEyeTerraController>(PC);
	if (TC && TC->IsEyeMenuOpen())   // il menu vero (Slate) legge il controller da solo
	{
		if (GHeld.Num() > 0) { ReleaseAll(PC); }
		for (FBtnState& S : GBtn) { S.bDown = S.bStale = false; }
		return;
	}
	GWar = P && EyeFrontline::On(P);
	const ECtx C = ContextOf(P);
	if (C != GCtx) { ReleaseAll(PC); GCtx = C; GCursor = FVector2D::ZeroVector; }   // chi tiene un pulsante lo deve lasciare: X sale, non sale e riscende

	TSet<FKey> Want;
	const FVector2D L = Stick(0), R = Stick(1);
	for (int32 b = 0; b < Num; ++b)
	{
		FBtnState& S = GBtn[b];
		const FBind& Bn = BindOf(C, b);
		if (S.bStale) { if (!S.bDown) { S.bStale = false; } continue; }
		const bool bNew = S.bDown && S.T <= 0.f, bUp = !S.bDown && S.T > 0.f;
		const float Was = S.T;
		S.T = S.bDown ? S.T + FMath::Clamp(Dt, 0.001f, 0.05f) : 0.f;   // a scatti un tocco resta un tocco
		S.Pulse = FMath::Max(0.f, S.Pulse - Dt);
		switch (Bn.Kind)
		{
		case KHold: if (S.bDown) { Want.Add(Bn.Tap); } break;
		case KSprint: if (bNew) { GRun = !GRun; } break;
		case KCrouch: if (bNew) { GDuck = !GDuck; } break;
		case KCast: if (bNew) { GCast = true; } break;
		case KTap2:
			if (bUp && Was < HoldAt)
			{
				if (Bn.bCastTap) { GCast = true; }
				else if (Bn.bCrouchTap) { GDuck = !GDuck; }
				else { S.Pulse = 0.06f; }
			}
			if (S.bDown && S.T >= HoldAt) { if (!S.bHolding) { S.HoldT = 0.f; } S.bHolding = true; }
			if (S.bHolding)
			{
				S.HoldT += Dt;
				Want.Add(Bn.Hold);
				// le ruote si aprono dopo 0,22 s: lasciando troppo presto il tasto varrebbe come un tocco
				if (!S.bDown && S.HoldT > 0.3f) { S.bHolding = false; Want.Remove(Bn.Hold); }
			}
			if (S.Pulse > 0.f) { Want.Add(Bn.Tap); }
			break;
		default: break;
		}
	}
	// le levette
	if (C == Menus || C == Dead)
	{
		if (C == Menus && P && (L.SizeSquared() > 0.f || R.SizeSquared() > 0.f))
		{
			float MX = 0.f, MY = 0.f;
			int32 W = 0, Hh = 0;
			PC->GetViewportSize(W, Hh);
			if (GCursor.IsZero()) { GCursor = PC->GetMousePosition(MX, MY) ? FVector2D(MX, MY) : FVector2D(W * 0.5f, Hh * 0.5f); }
			const FVector2D V = L.SizeSquared() > R.SizeSquared() ? L : R;
			GCursor += FVector2D(V.X, -V.Y) * V.Size() * Hh * 1.1f * Dt;
			GCursor = FVector2D(FMath::Clamp(GCursor.X, 0.0, double(W - 1)), FMath::Clamp(GCursor.Y, 0.0, double(Hh - 1)));
			PC->SetMouseLocation(FMath::RoundToInt(GCursor.X), FMath::RoundToInt(GCursor.Y));
		}
		else { GCursor = FVector2D::ZeroVector; }
	}
	else
	{
		const bool bGas = C == Drive || C == Air;   // qui avanti e indietro li fanno i grilletti
		if (!bGas && L.Y > 0.25f) { Want.Add(EKeys::W); }
		if (!bGas && L.Y < -0.25f) { Want.Add(EKeys::S); }
		if (L.X > 0.25f) { Want.Add(EKeys::D); }
		if (L.X < -0.25f) { Want.Add(EKeys::A); }
	}
	if (C == Foot)
	{
		if (GRun && L.Size() < 0.4f) { GRun = false; }
		if (GRun) { Want.Add(EKeys::LeftShift); }
		if (GDuck && Want.Contains(EKeys::SpaceBar)) { GDuck = false; }
		if (GDuck) { Want.Add(EKeys::C); }
	}
	// solo le differenze
	for (auto It = GHeld.CreateIterator(); It; ++It) { if (!Want.Contains(*It)) { Send(PC, *It, IE_Released); It.RemoveCurrent(); } }
	for (const FKey& K : Want) { if (K.IsValid() && !GHeld.Contains(K)) { Send(PC, K, IE_Pressed); GHeld.Add(K); } }
}

float EyePad::Axis(const APlayerController* PC, const FKey& Pos, const FKey& Neg)
{
	const float Keys = (PC->IsInputKeyDown(Pos) ? 1.f : 0.f) - (PC->IsInputKeyDown(Neg) ? 1.f : 0.f);
	if (!GActive || GCtx == Menus || GCtx == Dead) { return Keys; }
	const FVector2D L = Stick(0);
	float V = 0.f;
	if (Pos == EKeys::D) { V = L.X; }
	else if (Pos == EKeys::W)
	{
		if (GCtx != Drive && GCtx != Air) { V = L.Y; }
		else
		{
			for (int32 b = 0; b < Num; ++b)
			{
				// un grilletto dosa il gas; se il gas e' finito su un altro pulsante vale tutto o niente
				const FBind& Bn = BindOf(GCtx, b);
				const float Amt = b == LT || b == RT ? FMath::Max(GTrig[b == RT ? 1 : 0], 0.f) : (GBtn[b].bDown ? 1.f : 0.f);
				if (GBtn[b].bStale) { continue; }
				if (Bn.Tap == Pos) { V += Amt; }
				if (Bn.Tap == Neg) { V -= Amt; }
			}
		}
	}
	else { return Keys; }
	return FMath::Abs(V) > 0.02f ? FMath::Clamp(V, -1.f, 1.f) : Keys;
}

FVector2D EyePad::WheelStick()
{
	if (!GActive) { return FVector2D::ZeroVector; }
	const FVector2D L = Stick(0), R = Stick(1), V = R.SizeSquared() >= L.SizeSquared() ? R : L;
	return V.Size() > 0.4f ? V : FVector2D::ZeroVector;
}

bool EyePad::TakeCast() { const bool b = GCast; GCast = false; return b; }

FVector2D EyePad::LookDegrees(AEyeSurvivor* Me, float Dt, float Zoom)
{
	if (!GActive || !Me || GCtx == Menus || GCtx == Dead) { GTurn = 0.f; return FVector2D::ZeroVector; }
	const FVector2D R = Stick(1);
	const float S = R.Size();
	const bool bRide = GCtx != Foot && GCtx != Edit;
	// a fondo corsa accelera: preciso quando muovi poco, veloce quando ti giri
	GTurn = S > 0.92f ? FMath::Min(1.f, GTurn + Dt * 2.5f) : 0.f;
	const float K = FMath::Pow(S, 1.8f) * GOpt[bRide ? SensFly : SensLook] / 100.f * Zoom;
	FVector2D Out = S > 0.f ? R / S * K * FVector2D(170.f + 110.f * GTurn, 115.f) * Dt : FVector2D::ZeroVector;
	if (GOpt[InvertY]) { Out.Y = -Out.Y; }
	if (bRide || GOpt[Aim] == 0) { return Out; }
	// AIUTO ALLA MIRA: sul nemico la vista rallenta e lo segue un po'. Mai da fermi: non mira da solo
	static TWeakObjectPtr<AEyeTerraEnemy> Tgt;
	static FVector2D Last;
	static float Look = 0.f;
	const FVector Eye = Me->GetEye(), Dir = FRotator(Me->GetViewPitch(), Me->GetViewYaw(), 0.f).Vector();
	auto Chest = [](const AEyeTerraEnemy* E) { return E->GetActorLocation() + FVector(0.f, 0.f, 25.f); };
	if ((Look -= Dt) <= 0.f)
	{
		Look = 0.12f;
		AEyeTerraEnemy* Best = nullptr;
		float BestDot = FMath::Cos(FMath::DegreesToRadians(5.f));
		for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It)
		{
			if (It->IsDead() || It->IsAlly()) { continue; }
			const FVector To = Chest(*It) - Eye;
			const float D = To.Size();
			if (D < 100.f || D > 7000.f) { continue; }
			const float Dot = float(FVector::DotProduct(To / D, Dir));
			if (Dot > BestDot) { BestDot = Dot; Best = *It; }
		}
		if (Best)
		{
			FHitResult Hit;
			FCollisionQueryParams Q(NAME_None, false, Me);
			Q.AddIgnoredActor(Best);
			if (Me->GetWorld()->LineTraceSingleByChannel(Hit, Eye, Chest(Best), ECC_Visibility, Q)) { Best = nullptr; }
		}
		if (Best != Tgt.Get()) { Tgt = Best; if (Best) { const FRotator A = (Chest(Best) - Eye).Rotation(); Last = FVector2D(A.Yaw, A.Pitch); } }
	}
	if (Tgt.IsValid() && !Tgt->IsDead())
	{
		const float Pow = GOpt[Aim] / 100.f;
		const FRotator A = (Chest(Tgt.Get()) - Eye).Rotation();
		const FVector2D Moved(FRotator::NormalizeAxis(A.Yaw - Last.X), FRotator::NormalizeAxis(A.Pitch - Last.Y));
		Last = FVector2D(A.Yaw, A.Pitch);
		Out *= 1.f - 0.55f * Pow;
		if ((S > 0.f || Stick(0).Size() > 0.f) && Moved.Size() < 6.f) { Out += Moved * 0.5f * Pow; }
	}
	return Out;
}

void EyePad::Buzz(float Strong, float Seconds)
{
	Load();
	if (!GActive || GOpt[Rumble] == 0 || !GPC.IsValid()) { return; }
	GPC->PlayDynamicForceFeedback(FMath::Clamp(Strong, 0.f, 1.f) * GOpt[Rumble] / 100.f, Seconds, Strong > 0.35f, true, Strong > 0.35f, true);
}

// ----------------------------------------------------------------------
int32 EyePad::Get(EOpt O) { Load(); return GOpt[O]; }

void EyePad::Step(EOpt O, int32 D)
{
	Load();
	const FOptDef& Df = Defs[O];
	int32 V = GOpt[O] + D * Df.Step;
	if (O == Layout) { V = (V + 3) % 3; }
	else if (Df.Hi == 1) { V = 1 - GOpt[O]; }
	GOpt[O] = FMath::Clamp(V, Df.Lo, Df.Hi);
	if (GConfig) { GConfig->SetInt(TEXT("EyeInTheSky"), Df.Key, GOpt[O], GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	if (O == Rumble) { GActive = true; Buzz(0.7f, 0.25f); }   // si sente subito quanto e' forte
}

const TCHAR* EyePad::OptName(EOpt O) { return Defs[O].Name; }

FString EyePad::OptValue(EOpt O)
{
	const int32 V = Get(O);
	switch (O)
	{
	case Layout: return LayoutName(V);
	case InvertY: return V ? TEXT("INVERTITO") : TEXT("NORMALE");
	case EyePad::Swap: return V ? TEXT("SCAMBIATE (MANCINI)") : TEXT("NORMALI");
	case Rumble: case Aim: return V > 0 ? FString::Printf(TEXT("%d%%"), V) : FString(TEXT("SPENTO"));
	default: return FString::Printf(TEXT("%d%%"), V);
	}
}

const TCHAR* EyePad::LayoutName(int32 L)
{
	static const TCHAR* N[3] = { TEXT("A - CLASSICA"), TEXT("B - POLLICI SULLE LEVETTE"), TEXT("C - POTERI IN MANO") };
	return N[FMath::Clamp(L, 0, 2)];
}
const TCHAR* EyePad::LayoutDesc(int32 L)
{
	static const TCHAR* N[3] = { TEXT("Come gli sparatutto piu' famosi: la impari subito."), TEXT("Salti, colpisci e ti abbassi senza staccare i pollici dalle levette."), TEXT("L'arma sul grilletto destro e il potere sul sinistro, pronti insieme.") };
	return N[FMath::Clamp(L, 0, 2)];
}
const TCHAR* EyePad::BtnName(int32 B)
{
	static const TCHAR* N[Num] = { TEXT("A"), TEXT("B"), TEXT("X"), TEXT("Y"), TEXT("LB"), TEXT("RB"), TEXT("LT"), TEXT("RT"), TEXT("LEVETTA SINISTRA"), TEXT("LEVETTA DESTRA"),
		TEXT("CROCE SU"), TEXT("CROCE GIU'"), TEXT("CROCE SINISTRA"), TEXT("CROCE DESTRA"), TEXT("VIEW") };
	return N[FMath::Clamp(B, 0, Num - 1)];
}

FString EyePad::What(ECtx C, int32 B)
{
	const FBind& Bn = BindOf(C, B);
	if (Bn.Kind == KNone) { return FString(); }
	return Bn.Kind == KTap2 ? FString::Printf(TEXT("%s   -   tieni: %s"), Bn.TapText, Bn.HoldText) : FString(Bn.TapText);
}

void EyePad::SwapButtons(ECtx C, int32 B1, int32 B2)
{
	Load();
	if (C > Fly || B1 < 0 || B2 < 0 || B1 >= Num || B2 >= Num || B1 == B2) { return; }
	::Swap(GPerm[C][B1], GPerm[C][B2]);
	if (C == Drive) { ::Swap(GPerm[Air][B1], GPerm[Air][B2]); }   // mezzi di terra e volanti insieme
	SavePerm();
}

void EyePad::ResetButtons()
{
	Load();
	for (int32 c = 0; c < CtxNum; ++c) { for (int32 b = 0; b < Num; ++b) { GPerm[c][b] = (uint8)b; } }
	SavePerm();
}

FString EyePad::CastLabel()
{
	if (!GActive) { return FString(); }
	for (int32 b = 0; b < Num; ++b) { const FBind& Bn = BindOf(GCtx, b); if (Bn.Kind == KCast || Bn.bCastTap) { return BtnName(b); } }
	return FString();
}

FString EyePad::Label(const FString& Key)
{
	if (!GActive) { return FString(); }
	struct FName2 { const TCHAR* N; FKey K; };
	static const FName2 Names[] = { { TEXT("SPAZIO"), EKeys::SpaceBar }, { TEXT("SHIFT"), EKeys::LeftShift }, { TEXT("CTRL"), EKeys::LeftControl }, { TEXT("CLIC"), EKeys::LeftMouseButton }, { TEXT("DESTRO"), EKeys::RightMouseButton },
		{ TEXT("TAB"), EKeys::Tab }, { TEXT("ESC"), EKeys::Escape }, { TEXT("ALT"), EKeys::LeftAlt } };
	if (Key == TEXT("WASD") || Key == TEXT("W A S D")) { return TEXT("LEVETTA"); }
	if (Key == TEXT("MOUSE")) { return TEXT("LEVETTA DESTRA"); }
	FKey K;
	for (const FName2& N : Names) { if (Key == N.N) { K = N.K; } }
	if (!K.IsValid() && Key.Len() == 1) { K = FKey(*Key); }
	if (!K.IsValid()) { return FString(); }
	if (GCtx == Foot && K == EKeys::LeftControl) { K = EKeys::C; }
	for (int32 b = 0; b < Num; ++b)
	{
		const FBind& Bn = BindOf(GCtx, b);
		if (Bn.Kind != KNone && Bn.Tap == K) { return BtnName(b); }
		if (Bn.Kind == KTap2 && Bn.Hold == K) { return FString::Printf(TEXT("TIENI %s"), BtnName(b)); }
	}
	if (GCtx != Drive && GCtx != Air && (K == EKeys::W || K == EKeys::S)) { return TEXT("LEVETTA"); }
	return FString();
}

// ----------------------------------------------------------------------
namespace
{
	void PadTest(APlayerController* PC, float Dt)
	{
		static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyePadTest"));
		if (!bOn) { return; }
		static float T = -26.f;
		static int32 Lay = 0, Btn = 0, Ph = 0;
		static TSet<FKey> Saw;
		static bool bCastSeen = false;
		T += Dt;
		auto Hit = [PC](const FKey& K, EInputEvent E, float V) { PC->InputKey(FInputKeyEventArgs(nullptr, FInputDeviceId::CreateFromInternalId(0), K, E, V, false, FPlatformTime::Cycles64())); };
		static const FKey Keys[Num] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder,
			EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_Special_Left };
		if (T < 0.f) { return; }
		if (Lay >= 3)
		{
			// le levette: cammina e gira
			static FVector From;
			static float Yaw0 = 0.f;
			const AEyeSurvivor* P = Cast<AEyeSurvivor>(PC->GetPawn());
			if (!P) { return; }
			if (Ph == 0) { From = P->GetActorLocation(); Yaw0 = P->GetViewYaw(); Ph = 1; T = 0.f; GOpt[Layout] = Defs[Layout].Def; }
			Hit(EKeys::Gamepad_LeftY, IE_Axis, T < 2.f ? 0.6f : 0.f); Hit(EKeys::Gamepad_RightX, IE_Axis, T < 2.f ? 0.5f : 0.f);
			if (T > 2.3f)
			{
				UE_LOG(LogTemp, Display, TEXT("EyePadTest: levette: camminato %.0f cm, girato %.0f gradi, controller attivo %d"), FVector::Dist2D(From, P->GetActorLocation()), FRotator::NormalizeAxis(P->GetViewYaw() - Yaw0), GActive ? 1 : 0);
				FGenericPlatformMisc::RequestExit(false);
				T = -99.f;
			}
			return;
		}
		GOpt[Layout] = Lay;
		for (const FKey& K : GHeld) { Saw.Add(K); }
		bCastSeen |= GCast;
		const bool bLong = Ph >= 2;
		if (Ph == 0 || Ph == 2) { Saw.Empty(); bCastSeen = false; Hit(Keys[Btn], IE_Pressed, 1.f); ++Ph; T = 0.f; return; }
		if (T > (bLong ? 0.7f : 0.08f) && GBtn[Btn].bDown) { Hit(Keys[Btn], IE_Released, 0.f); }
		if (T < (bLong ? 0.95f : 0.35f)) { return; }
		FString Out;
		for (const FKey& K : Saw) { Out += K.ToString() + TEXT(" "); }
		UE_LOG(LogTemp, Display, TEXT("EyePadTest: %s, contesto %d, %s %s -> %s%s"), LayoutName(Lay), (int32)GCtx, bLong ? TEXT("tieni") : TEXT("tocca"), BtnName(Btn), *Out, bCastSeen ? TEXT("POTERE") : TEXT(""));
		++Ph; T = 0.f;
		if (Ph >= 4)
		{
			Ph = 0;
			if (AEyeSurvivor* P = Cast<AEyeSurvivor>(PC->GetPawn())) { P->CloseMenu(); }
			if (++Btn >= Num) { Btn = 0; ++Lay; }
		}
	}
}
