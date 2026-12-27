// EYE IN THE SKY - (Claude di Simo) LA PAUSA, scelta da Simo dagli esempi:
//   nella guerra infinita IL QUADRO DI GUERRA: la mappa vera del fronte, come va ogni fazione, tu e la tua classe, le voci in fila in basso;
//   altrove IL TUO SOLDATO: la telecamera esce dagli occhi e gira davanti al personaggio dove si trova, voci a sinistra e armi a destra.
// In tutte e due il personaggio e' quello vero, nel mondo (AEyeSurvivor::MenuBody): respira anche col gioco fermo.
#include "Net/EyeMenu.h"
#include "Net/EyeCharPreview.h"
#include "Net/EyeMenuInk.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyePhotoMode.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/HUD.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EyeMenuPause"

namespace
{
	const FLinearColor PBone(0.88f, 0.87f, 0.83f), PSoft(0.62f, 0.62f, 0.6f);
	FString PClock(float Sec) { const int32 S = FMath::Max(0, FMath::CeilToInt(Sec)); return FString::Printf(TEXT("%d:%02d"), S / 60, S % 60); }

	/** Disegna e basta: la mappa del fronte, le fazioni, la classe. Il mouse ci passa attraverso. */
	class SEyePauseBoard : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEyePauseBoard) : _War(false) {}
			SLATE_ARGUMENT(TWeakObjectPtr<AEyeSurvivor>, Player)
			SLATE_ARGUMENT(bool, War)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Me = A._Player; bWar = A._War; SetVisibility(EVisibility::HitTestInvisible); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(64.f, 64.f); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;
	private:
		TWeakObjectPtr<AEyeSurvivor> Me;
		bool bWar = false;
	};
}

int32 SEyePauseBoard::OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const AEyeSurvivor* P = Me.Get();
	if (!P) { return Layer; }
	const float W = Geo.GetLocalSize().X, H = Geo.GetLocalSize().Y, U = H / 1080.f;
	const int32 Mine = FMath::Clamp(P->GetFaction(), 0, 2);
	FEyeMenuInk Ink;
	Ink.U = U;
	EyeArt::FInk& I = Ink.I;
	auto Text = [&Ink](const FString& Q, float X, float Y, float Size, const FLinearColor& C, uint8 Side = 0) { Ink.Text(Q, X, Y, Size, C, Side); };
	auto Box = [&Ink](float X, float Y, float BW, float BH, const FLinearColor& C) { Ink.Box(X, Y, BW, BH, C); };

	const EyeFrontline::FGraph* G = bWar ? EyeFrontline::Graph(P) : nullptr;
	const FEyeNetFrontline* S = bWar ? EyeFrontline::State(P) : nullptr;
	const EyeConquest::FLayout* L = bWar ? EyeConquest::Get(P) : nullptr;
	if (G && S && L && L->Cities.IsValidIndex(G->City))
	{
		const EyeConquest::FCityInfo& CI = L->Cities[G->City];
		const float X0 = W * 0.045f, Y0 = H * 0.17f, Sz = FMath::Min(H * 0.62f, W * 0.36f);
		// il titolo: dove si combatte e quanto manca
		Text(CI.Name, X0, H * 0.06f, 34.f, PBone);
		const FString When = S->Stage == EyeFrontline::Alert ? FString::Printf(TEXT("ALLERTA: %s ALLA FINE"), *PClock(S->Left)) : S->Stage == EyeFrontline::Pause ? FString::Printf(TEXT("NUOVO FRONTE FRA %s"), *PClock(S->Left)) : FString::Printf(TEXT("ALLERTA FRA %s"), *PClock(S->Left));
		Text(FString::Printf(TEXT("%s   -   %s"), *EyeTerra::Planet(CI.Planet).Name, *When), X0, H * 0.06f + 50.f * U, 17.f, S->Stage == EyeFrontline::Alert ? FLinearColor(1.f, 0.55f, 0.25f) : PSoft);
		// la mappa: i punti dove stanno davvero
		EyeArt::Frame(I, Mine, X0, Y0, Sz, Sz, U, false, 0.78f);
		const FVector C = CI.Center();
		float Reach = 1.f;
		for (int32 k = 0; k < G->Num; ++k) { Reach = FMath::Max(Reach, (float)FVector::Dist2D(L->Points[G->First + k].BarracksFeet(), C)); }
		for (int32 s = 0; s < 3; ++s) { Reach = FMath::Max(Reach, (float)FVector::Dist2D(G->Camp[s], C)); }
		auto At = [&](const FVector& V) { return FVector2D(X0 + Sz * 0.5f + (V.Y - C.Y) / Reach * Sz * 0.41f, Y0 + Sz * 0.5f - (V.X - C.X) / Reach * Sz * 0.41f); };
		const float Pulse = 0.55f + 0.45f * FMath::Sin(float(FMath::Fmod(FPlatformTime::Seconds(), 1000.0)) * 4.f);
		for (int32 k = 0; k < G->Num; ++k)
		{
			for (const int32 o : G->Links[k])
			{
				if (o < k) { continue; }
				const int32 A = EyeConquest::PointOwner(P, G->First + k), B = EyeConquest::PointOwner(P, G->First + o);
				const bool bSame = A == B && A < 3;
				I.Soft(At(L->Points[G->First + k].BarracksFeet()), At(L->Points[G->First + o].BarracksFeet()), bSame ? EyeConquest::SideColor(A) : FLinearColor(0.6f, 0.6f, 0.6f, 0.3f), (bSame ? 3.5f : 1.8f) * U);
			}
		}
		for (int32 s = 0; s < 3; ++s)
		{
			const FVector2D A = At(G->Camp[s]);
			if (G->Home[s] >= 0) { I.Soft(A, At(L->Points[G->First + G->Home[s]].BarracksFeet()), EyeConquest::SideColor(s), 3.f * U); }
			EyeArt::Glyph(I, EyeArt::LogoPath(s), A, 1.5f * U, EyeConquest::SideColor(s), 2.6f * U);
		}
		bool bDefend = false;
		const int32 Go = EyeFrontline::Suggest(P, bDefend);
		for (int32 k = 0; k < G->Num; ++k)
		{
			const int32 p = G->First + k, Own = EyeConquest::PointOwner(P, p);
			const FVector2D A = At(L->Points[p].BarracksFeet());
			const FLinearColor Tone = Own < 3 ? EyeConquest::SideColor(Own) : FLinearColor(0.34f, 0.34f, 0.34f);
			const float R = 22.f * U;
			I.Disc(A, R + 4.f * U, R + 4.f * U, FLinearColor(0.f, 0.f, 0.f, 0.85f), FLinearColor(0.f, 0.f, 0.f, 0.85f), 22);
			I.Disc(A, R, R, Tone * FLinearColor(0.5f, 0.5f, 0.5f, 1.f), Tone * FLinearColor(0.32f, 0.32f, 0.32f, 1.f), 22);
			I.Arc(A, R, 0.f, 360.f, Tone, 3.f * U);
			// chi lo sta prendendo, e quanto manca
			if (const FEyeNetFront* F = EyeConquest::Front(P, p); F && F->Capper >= 0 && F->Progress > 0) { I.Arc(A, R + 9.f * U, -90.f, -90.f + 3.6f * F->Progress, EyeConquest::SideColor(F->Capper), 5.f * U); }
			if (p == Go)
			{
				I.Arc(A, R + 17.f * U, 0.f, 360.f, FLinearColor(1.f, 1.f, 1.f, 0.35f + 0.5f * Pulse), 2.5f * U);
				Text(bDefend ? TEXT("DIFENDI") : TEXT("VAI QUI"), A.X, A.Y + 42.f * U, 13.f, PBone, 1);
			}
			Text(FString::Chr(L->Points[p].Letter), A.X, A.Y - 14.f * U, 17.f, FLinearColor::White, 1);
		}
		TArray<AEyeSurvivor*> Mates;
		EyeSquad::Members(P, Mates);
		for (const AEyeSurvivor* M : Mates) { if (M && M != P) { const FVector2D A = At(M->GetActorLocation()); I.Disc(A, 7.f * U, 7.f * U, FLinearColor(0.35f, 1.f, 0.45f), FLinearColor(0.2f, 0.7f, 0.3f), 10); } }
		{
			const FVector2D A = At(P->GetActorLocation());
			const FVector F = FRotator(0.f, P->GetView().Yaw, 0.f).Vector();
			const FVector2D D(F.Y, -F.X), N(-D.Y, D.X);
			I.Tri(A + D * 17.f * U, A - D * 10.f * U + N * 10.f * U, A - D * 10.f * U - N * 10.f * U, FLinearColor::White, FLinearColor::White, FLinearColor::White);
		}
		// come va ogni fazione
		const float Bx = X0 + Sz + 34.f * U, Bw = 250.f * U;
		int32 Top = 1;
		for (int32 s = 0; s < 3; ++s) { Top = FMath::Max(Top, EyeFrontline::Worth(P, s)); }
		const int32 Wins[3] = { S->Win0, S->Win1, S->Win2 };
		for (int32 s = 0; s < 3; ++s)
		{
			const float Y = Y0 + 6.f * U + s * 88.f * U;
			const int32 V = EyeFrontline::Worth(P, s);
			Text(s == 0 ? TEXT("SEGUACI") : EyeConquest::SideName(s), Bx, Y, 17.f, EyeConquest::SideColor(s));
			Text(FString::FromInt(V), Bx + Bw, Y - 4.f * U, 22.f, PBone, 2);
			Box(Bx, Y + 32.f * U, Bw, 7.f * U, FLinearColor(0.f, 0.f, 0.f, 0.65f));
			Box(Bx, Y + 32.f * U, Bw * V / Top, 7.f * U, EyeConquest::SideColor(s));
			for (int32 k = 0; k < FMath::Min(Wins[s], 12); ++k) { I.Disc(FVector2D(Bx + (6.f + k * 17.f) * U, Y + 54.f * U), 5.f * U, 5.f * U, EyeConquest::SideColor(s), EyeConquest::SideColor(s), 10); }   // i fronti vinti
		}
		const float Ys = Y0 + 300.f * U;
		Text(FString::Printf(TEXT("%d"), P->GetKills()), Bx, Ys, 38.f, PBone);
		Text(TEXT("ABBATTUTI"), Bx, Ys + 52.f * U, 14.f, PSoft);
		Text(EyeFrontline::RankName(), Bx, Ys + 98.f * U, 20.f, PBone);
		Text(FString::Printf(TEXT("%d ONORE"), EyeFrontline::Honor()), Bx, Ys + 128.f * U, 14.f, PSoft);
	}

	// ---- a destra: la classe (o le armi della campagna) ----
	const float Rx = W * 0.955f;
	const int32 Kd = P->GetKind(), Kit = P->KitKind(), Base = Mine * 3 + Kd - 1;
	Text(Kd > 0 ? FEyeAvatar::KindName(Mine, Kd) : EyeFaction::Name(Mine), Rx, H * 0.06f, 30.f, EyeArt::Main(Mine), 2);
	float Y = H * 0.2f;
	auto Row = [&](int32 Icon, const TCHAR* Name, const TCHAR* Under, bool bShield)
	{
		const FVector2D A(Rx - 34.f * U, Y);
		EyeArt::Badge(I, Mine, Icon, A, (bShield ? 1.25f : 1.35f) * U, bShield);
		Text(Name, Rx - 84.f * U, Y - 22.f * U, 19.f, PBone, 2);
		Text(Under, Rx - 84.f * U, Y + 5.f * U, 13.f, PSoft, 2);
		Y += 84.f * U;
	};
	if (Kit > 0)
	{
		static const TCHAR* const Keys[3] = { TEXT("ARMA 1"), TEXT("ARMA 2"), TEXT("ARMA 3") };
		for (int32 k = 0; k < 3; ++k) { if (const EyeFactionShot::FAttack* A = EyeFactionShot::Get(Mine, k, Kit)) { Row(18 + Base * 3 + k, A->Name, Keys[k], false); } }
	}
	else
	{
		for (int32 k = 0; k < AEyeSurvivor::NumGuns; ++k)
		{
			const FEyeGun& Gn = P->GetGunAt(k);
			if (!Gn.bOwned) { continue; }
			const bool bNow = k == P->GetGunSlot();
			EyeArt::Glyph(I, Mine == 0 ? EyeArt::GunPath(k) : EyeArt::RitePath(Mine, k), FVector2D(Rx - 34.f * U, Y), 1.9f * U, bNow ? EyeArt::Main(Mine) : PBone, 2.4f * U);
			Text(Gn.Name, Rx - 84.f * U, Y - 12.f * U, 16.f, bNow ? EyeArt::Main(Mine) : PBone, 2);
			Y += 58.f * U;
		}
		Y += 22.f * U;
	}
	if (Kd > 0)
	{
		Row(9 + Base, FEyeClassWork::Gift(Mine, Kd).Name, TEXT("DOTE"), true);
		Row(Base, FEyeClassWork::Get(Mine, Kd).Name, bWar ? TEXT("ABILITA'  Q") : TEXT("ABILITA'  P"), true);
	}

	return Ink.Flush(Geo, Out, Layer);
}

bool SEyeMenu::PauseWar() const { return bPause && Owner.IsValid() && EyeFrontline::On(Owner.Get()); }

void SEyeMenu::BuildPause()
{
	const bool bWar = PauseWar();
	const TWeakObjectPtr<AEyeTerraController> PC = Owner;
	const UWorld* Wd = PC.IsValid() ? PC->GetWorld() : nullptr;
	const ENetMode Mode = Wd ? Wd->GetNetMode() : NM_Standalone;
	TArray<TPair<FText, TFunction<void()>>> Rows;
	auto Add = [&Rows](const FText& T, TFunction<void()> F) { Rows.Emplace(T, MoveTemp(F)); };
	Add(LOCTEXT("Resume", "RIPRENDI"), [this]() { Resume(); });
	Add(LOCTEXT("Look", "PERSONAGGIO"), [this]() { OpenLook(EPage::Look); });
	Add(LOCTEXT("Kind", "CLASSE"), [this]() { OpenLook(EPage::Class); });
	if (!bWar) { Add(LOCTEXT("Hangar", "HANGAR"), [this, PC]() { const TWeakObjectPtr<AEyeTerraController> P2 = PC; Resume(); if (P2.IsValid()) { OpenHangar(P2.Get()); } }); }
	Add(LOCTEXT("Keys", "COMANDI"), [this]() { ShowPage(EPage::Controls); });
	Add(LOCTEXT("Opt", "OPZIONI"), [this]() { ShowPage(EPage::Options); });
	Add(LOCTEXT("Photo", "FOTO"), [this, PC]() { const TWeakObjectPtr<AEyeTerraController> P2 = PC; Resume(); if (P2.IsValid()) { EyePhoto::Open(Cast<AEyeSurvivor>(P2->GetPawn())); } });
	Add(LOCTEXT("Diary", "DIARIO"), [this]() { ShowPage(EPage::Diary); });
	Add(LOCTEXT("Fact", "CAMBIA FAZIONE"), [this]() { UEyeSessions* S = Sessions(); FactionBeforeChange = S ? S->GetFaction() : -1; ShowPage(EPage::ChangeFaction); });
	if (Mode == NM_ListenServer) { Add(LOCTEXT("Invite", "INVITA AMICI"), [this]() { if (UEyeSessions* S = Sessions()) { S->InviteFriends(); } }); }
	if (Mode == NM_Standalone) { Add(LOCTEXT("Open", "APRI AGLI AMICI"), [this]() { if (UEyeSessions* S = Sessions()) { S->Host(); } }); }
	Add(Mode == NM_Standalone ? LOCTEXT("Menu", "TORNA AL MENU") : LOCTEXT("Leave", "ESCI DALLA PARTITA"), [this]() { if (UEyeSessions* S = Sessions()) { S->LeaveToMenu(); } });
	Add(LOCTEXT("Quit", "CHIUDI IL GIOCO"), [PC]() { if (PC.IsValid()) { UKismetSystemLibrary::QuitGame(PC.Get(), PC.Get(), EQuitPreference::Quit, false); } });

	TSharedRef<SOverlay> O = SNew(SOverlay);
	Wide->SetContent(O);
	O->AddSlot()[SNew(SEyePauseBoard).Player(PC.IsValid() ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr).War(bWar)];
	if (bWar)
	{
		TSharedRef<SWrapBox> Line = SNew(SWrapBox).PreferredSize(1900.f).HAlign(HAlign_Center);
		for (TPair<FText, TFunction<void()>>& R : Rows) { Line->AddSlot().Padding(1.f, 0.f)[Button(R.Key, R.Value, false)]; }
		O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 66.f)[Line];
	}
	else
	{
		TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
		for (TPair<FText, TFunction<void()>>& R : Rows) { List->AddSlot().AutoHeight()[SNew(SBox).WidthOverride(380.f)[Button(R.Key, R.Value)]]; }
		O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(72.f, 0.f, 0.f, 0.f)[List];
	}
}

/** La telecamera davanti al personaggio. Falso: non si puo' (morto, su un mezzo, al timone, chiuso fra i muri): resta la vista di prima. */
bool SEyeMenu::SoldierCam(float Dt)
{
	AEyeTerraController* PC = Owner.Get();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	const bool bCan = bPause && (Page == EPage::Pause || Page == EPage::Look) && Me && Me->IsReady() && !Me->IsDead() && !Me->IsRiding() && !Me->GetDriving() && !Me->GetPassengerOf() && !Me->IsInEditor();
	if (!bCan) { return false; }
	const FVector Feet = Me->GetActorLocation(), Chest = Feet + FVector(0.f, 0.f, 105.f);
	if (!bSoldier)
	{
		// il lato piu' libero: prima davanti di tre quarti, poi gli altri
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Me);
		float Best = 0.f;
		for (const float A : { -24.f, 24.f, -58.f, 58.f, 0.f, 100.f, -100.f, 150.f, 180.f })
		{
			const FVector D = FRotator(3.f, Me->GetView().Yaw + A, 0.f).Vector();
			FIntVector Vx; FVector Hit, N; float Far = 0.f;
			const float Free = W && W->Raycast(Chest, D, 520.f, Vx, Hit, N, Far) ? Far - 30.f : 480.f;
			if (Free > Best + 40.f) { Best = Free; SoldierYaw = Me->GetView().Yaw + A; SoldierDist = FMath::Min(480.f, Free); }
			if (Best >= 470.f) { break; }
		}
		if (Best < 210.f) { return false; }
		bSoldier = true;
		SoldierT = 0.f;
		Me->PhotoBegin();
		SoldierAt = Me->GetEye();
		SoldierRot = Me->GetView();
		if (AHUD* Hd = PC->GetHUD()) { Hd->bShowHUD = false; }
	}
	PC->GetWorld()->bIsCameraMoveableWhenPaused = true;   // senza, a mondo fermo la telecamera che si muove riempie tutto di puntini
	SoldierT = FMath::Min(1.f, SoldierT + Dt * 1.6f);
	if (!MenuCam.IsValid())
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SP.ObjectFlags |= RF_Transient;
		ACameraActor* C = PC->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(SoldierRot, SoldierAt), SP);
		if (!C) { return false; }
		C->GetCameraComponent()->bConstrainAspectRatio = false;
		MenuCam = C;
	}
	const float K = FMath::InterpEaseOut(0.f, 1.f, SoldierT, 3.f), Turn = 2.5f * FMath::Sin(float(FMath::Fmod(FPlatformTime::Seconds(), 1000.0)) * 0.4f);
	const bool bLook = Page == EPage::Look;
	LookZoom = FMath::FInterpTo(LookZoom, bLook ? 1.f : 0.f, Dt, 5.f);
	LookTurnNow = FMath::FInterpTo(LookTurnNow, bLook ? LookTurn : 0.f, Dt, 5.f);
	const FVector D = FRotator(3.f, SoldierYaw + Turn + LookTurnNow, 0.f).Vector();
	float Far2 = FMath::Lerp(SoldierDist, FMath::Min(SoldierDist, 400.f), LookZoom);
	if (const AEyeVoxelWorld* W2 = AEyeVoxelWorld::Get(Me))   // girando attorno, mai dentro a un muro
	{
		FIntVector Vx; FVector Hit, N; float Stop = 0.f;
		if (W2->Raycast(Chest, D, Far2 + 30.f, Vx, Hit, N, Stop)) { Far2 = FMath::Max(120.f, Stop - 30.f); }
	}
	const FVector To = Chest + D * Far2;
	const FVector Fwd = -D, Right = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal();
	// nella guerra il personaggio sta piu' a destra: a sinistra c'e' la mappa
	// i corpi delle classi sono alti (corna, aureole, zampe): tutto intero, e nell'aspetto piu' su per lasciare posto allo scaffale
	const bool bTall = PauseWar();
	const FVector Look = Chest + FVector(0.f, 0.f, FMath::Lerp(bTall ? (Me->GetFaction() == 1 ? 42.f : 16.f) : -4.f, bTall ? (Me->GetFaction() == 1 ? 2.f : -14.f) : -28.f, LookZoom)) - Right * Far2 * FMath::Lerp(PauseWar() ? 0.24f : 0.05f, -0.05f, LookZoom);
	const FRotator Rt = (Look - To).Rotation();
	MenuCam->SetActorLocationAndRotation(FMath::Lerp(SoldierAt, To, K), FMath::Lerp(SoldierRot.Quaternion(), Rt.Quaternion(), K).GetNormalized());
	UCameraComponent* Lens = MenuCam->GetCameraComponent();
	const float Tall = FMath::Lerp(bTall ? 345.f : 285.f, bTall ? 400.f : 320.f, LookZoom);   // quanti cm si vedono in altezza
	Lens->SetFieldOfView(FMath::Lerp(GetFov(), FMath::Clamp(2.f * FMath::RadiansToDegrees(FMath::Atan(Tall * 16.f / 18.f / FMath::Max(120.f, Far2))), 50.f, 88.f), K));
	Lens->PostProcessSettings.bOverride_VignetteIntensity = true;
	Lens->PostProcessSettings.VignetteIntensity = 0.55f;
	if (PC->GetViewTarget() != MenuCam.Get()) { PC->SetViewTarget(MenuCam.Get()); }
	Me->MenuBody(Dt);
	if (UGameplayStatics::IsGamePaused(PC) && PC->PlayerCameraManager) { PC->PlayerCameraManager->UpdateCamera(Dt); }
	return true;
}

void SEyeMenu::PlaceKinds(AEyeCharPreview* CP)
{
	AEyeTerraController* PC = Owner.Get();
	if (!CP || !PC) { return; }
	for (int32 k = 0; k < 3; ++k) { FVector2D Px; if (PC->ProjectWorldLocationToScreen(CP->GetHead(k), Px)) { ChoiceAt[k] = Px / FMath::Max(0.01f, GetCachedGeometry().Scale); } }
}

/** PROVA -EyePausaFoto: una foto della pausa, dello scaffale (due categorie) e dello schieramento, poi si torna in gioco. */
void SEyeMenu::PauseTest(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyePausaFoto"));
	if (!bOn || !bPause) { return; }
	static float Age = 0.f, At = 2.5f;
	static int32 St = 0;
	Age += Dt;
	if (Age < At) { return; }
	const int32 F = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2);
	auto Photo = [this, F](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Pausa_%s%d_%s"), PauseWar() ? TEXT("guerra") : TEXT("campagna"), F, N), true, false); };
	switch (St++)
	{
	case 0: Photo(TEXT("1_pausa")); At = Age + 0.8f; break;
	case 1: OpenLook(EPage::Look); At = Age + 3.f; break;
	case 2: Photo(TEXT("2_disegni")); At = Age + 0.8f; break;
	case 3: ShelfTab = 3; FillShelf(); LookTurn = 60.f; At = Age + 2.5f; break;
	case 4: Photo(TEXT("3_colori")); At = Age + 0.8f; break;
	case 5: OpenLook(EPage::Class); At = Age + 4.f; break;
	case 6: Photo(TEXT("4_classi")); At = Age + 0.8f; break;
	case 7: UE_LOG(LogTemp, Display, TEXT("EyePausa: finita, mondo fermo %d"), Owner.IsValid() && UGameplayStatics::IsGamePaused(Owner.Get()) ? 1 : 0); Resume(); break;
	default: break;
	}
}

void SEyeMenu::SoldierEnd(bool bClose)
{
	if (AEyeTerraController* Oc = Owner.Get(); Oc && (bClose || Page != EPage::Class))
	{
		if (bHudOff && Oc->GetHUD()) { Oc->GetHUD()->bShowHUD = true; }
		bHudOff = false;
	}
	if (bClose && Owner.IsValid() && Owner->GetWorld()) { Owner->GetWorld()->bIsCameraMoveableWhenPaused = false; }
	if (!bSoldier) { return; }
	bSoldier = false;
	AEyeTerraController* PC = Owner.Get();
	if (!PC) { return; }
	if (AHUD* Hd = PC->GetHUD()) { Hd->bShowHUD = true; }
	if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn())) { Me->PhotoEnd(); PC->SetViewTarget(Me); }
	if (ACameraActor* C = MenuCam.Get()) { C->Destroy(); }
	MenuCam = nullptr;
}

#undef LOCTEXT_NAMESPACE
