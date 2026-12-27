// EYE IN THE SKY - il menu (vedi EyeMenu.h)
#include "Net/EyeMenu.h"
#include "Terra/EyeTraining.h"
#include "Terra/EyePad.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Terra/EyeLamps.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeMates.h"
#include "Terra/EyeIntro.h"
#include "Net/EyeCharPreview.h"
#include "Net/EyeMenuStage.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeTerraItems.h"
#include "Net/EyeNet.h"
#include "Net/EyePhotoMode.h"
#include "Terra/EyeTerraGen.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFlightControls.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeWingShip.h"
#include "Misc/ConfigCacheIni.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "AudioDevice.h"
#include "Terra/EyeLook.h"
#include "Kismet/GameplayStatics.h"
#include "Terra/EyeMissions.h"
#include "Terra/EyeWar.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Scalability.h"
#include "HAL/IConsoleManager.h"
#include "Camera/CameraComponent.h"

#define LOCTEXT_NAMESPACE "EyeMenu"

namespace
{
	const FLinearColor Ink(0.91f, 0.95f, 0.97f);
	const FLinearColor Dim(0.49f, 0.61f, 0.68f);
	const FLinearColor Blood(1.f, 0.24f, 0.105f);
	FSlateFontInfo Font(int32 Size, bool bBold = true)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}
}

UEyeSessions* SEyeMenu::Sessions() const
{
	return Owner.IsValid() ? UEyeSessions::Get(Owner.Get()) : nullptr;
}

void SEyeMenu::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	bPause = InArgs._Pause;
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			// il nero fra una inquadratura della guerra e l'altra
			SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([this]() { const AEyeTerraController* C = Owner.Get(); const AEyeMenuStage* St = C && !bPause && Road == EEyeMenuStyle::Cinema ? AEyeMenuStage::Find(C->GetWorld()) : nullptr; return FSlateColor(FLinearColor(0.f, 0.f, 0.f, St ? St->GetBlack() : 0.f)); })
		]
		+ SOverlay::Slot()
		[
			// (Claude di Simo) lo sfondo dello stile: ologrammi, cinema, manifesti, pausa (Net/EyeMenuStyle)
			SNew(SEyeMenuBack)
			.Style_Lambda([this]() { return Style(); })
			.Accent_Lambda([this]() { return Accent(); })
			.Column_Lambda([this]() { return IsWide() || (Style() == EEyeMenuStyle::Cinema && (Page == EPage::Campaign || Page == EPage::Multi)) ? 0.f : (Page == EPage::Controls ? 1300.f : 740.f); })
		]
		+ SOverlay::Slot()
		[
			SAssignNew(Wide, SBox).Visibility_Lambda([this]() { return IsWide() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 40.f, 30.f))
		[
			SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Text_Lambda([this]() {
				return Page == EPage::Controls ? LOCTEXT("HelpTabs", "Q / E    SCHEDA      ESC    INDIETRO") :
					(bPause ? LOCTEXT("HelpPause", "ESC    RIPRENDI O TORNA INDIETRO") : LOCTEXT("Studio", "SIMO   /   MANU"));
			}).Font(Font(12)).ColorAndOpacity(Ink)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(TAttribute<FMargin>::CreateLambda([this]() { const float V = Style() == EEyeMenuStyle::Cinema && (Page == EPage::Campaign || Page == EPage::Multi) ? 128.f : 16.f; return FMargin(72.f, V, 0.f, V); }))   // dentro le fasce del film
		[
			SNew(SBox)
			.Visibility_Lambda([this]() { return IsWide() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible; })
			.WidthOverride_Lambda([this]() { return FOptionalSize(Page == EPage::Controls ? 1150.f : 620.f); })   // i COMANDI piu' larghi
			[
				// (Claude di Manu) la colonna scorre con la rotella quando non ci sta (NUOVA PARTITA su schermi bassi)
				SAssignNew(MainScroll, SScrollBox)
				+ SScrollBox::Slot()
				[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).ColorAndOpacity(Ink)
					.Font_Lambda([this]() { return Style() == EEyeMenuStyle::Posters ? FCoreStyle::GetDefaultFontStyle("Black", 34) : Font(50); })
					.Text_Lambda([this]() { return Style() == EEyeMenuStyle::Posters && Page != EPage::Controls && Page != EPage::Options ? LOCTEXT("TitleW", "SCHEDA DI ARRUOLAMENTO") : LOCTEXT("Title", "EYE IN THE SKY"); })

				]
				+ SVerticalBox::Slot().AutoHeight().Padding(4, 0, 0, 6)
				[
					SNew(STextBlock).Font(Font(13)).ColorAndOpacity_Lambda([this]() { return FSlateColor(Accent()); })
					.Text_Lambda([this]()
					{
						if (Style() == EEyeMenuStyle::Cinema) { return LOCTEXT("SubC", "L A   C A M P A G N A"); }
						if (Style() == EEyeMenuStyle::Posters) { UEyeSessions* S = Sessions(); return FText::FromString(FString::Printf(TEXT("GUERRA INFINITA   -   %s"), EyeFaction::Name(S ? S->GetFaction() : 0))); }
						return LOCTEXT("Sub", "L A   G U E R R A   D E L L E   T R E   F A Z I O N I");
					})

				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 30)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						UEyeSessions* S = Sessions();
						const FString Name = S ? S->GetMyName() : FString();
						const FString Steam = (S && S->HasSteam()) ? FString::Printf(TEXT("STEAM: %s"), *Name.ToUpper()) : FString(TEXT("STEAM OFFLINE    /    ACCESSO VIA IP"));
						return FText::FromString(Steam);
					})
					.Font(Font(13, false)).ColorAndOpacity(Dim)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(Body, SVerticalBox)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 24, 0, 0)
				[
					SNew(STextBlock)
					.AutoWrapText(true)
					.Text_Lambda([this]() { UEyeSessions* S = Sessions(); return FText::FromString(S ? S->Status : FString()); })
					.Font(Font(15)).ColorAndOpacity(Blood)
				]
				]
			]
		]
	];
	// chi e' al timone trova i COMANDI gia' aperti sulla GUIDA
	if (AEyeTerraController* C = Owner.Get())
	{
		const AEyeSurvivor* Me = Cast<AEyeSurvivor>(C->GetPawn());
		const AEyeTerraBase* B = AEyeTerraBase::Get(C);
		if (Me && (AEyeWingShip::PilotedBy(Me) || (B && B->GetPilot() == Me))) { ControlsTab = 4; }   // la GUIDA
		else if (Me && (Me->IsRiding() || Me->GetPassengerOf())) { ControlsTab = 5; }   // i VEICOLI
	}
	ShowPage(bPause ? EPage::Pause : EPage::Main);
	if (!bPause && FParse::Param(FCommandLine::Get(), TEXT("EyeMenuNuova"))) { ShowPage(EPage::NewGame); }   // (Claude di Manu) prova: la pagina NUOVA PARTITA
	static const bool bHelmTest = FParse::Param(FCommandLine::Get(), TEXT("EyeHelmTest"));
	if (bHelmTest && bPause) { ShowPage(EPage::Controls); }
	int32 KeysTab = -1;   // -EyeKeysTab=N: la pausa si apre sui COMANDI, alla scheda N (per le foto)
	if (FParse::Value(FCommandLine::Get(), TEXT("EyeKeysTab="), KeysTab) && bPause) { if (KeysTab == 98) { ShowPage(EPage::Pause); } else if (KeysTab == 99) { ShowPage(EPage::Diary); } else
	{
		// una foto per scheda da KeysTab in poi, poi si esce (la pausa ferma il mondo: il conto lo tiene il ticker)
		ControlsTab = KeysTab;
		ShowPage(EPage::Controls);
		TWeakPtr<SEyeMenu> Weak = StaticCastSharedRef<SEyeMenu>(AsShared());
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, Step = 0](float) mutable
		{
			TSharedPtr<SEyeMenu> M = Weak.Pin();
			if (!M) { return false; }
			if (Step++ % 2 == 0) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeKeys%d.png"), M->ControlsTab), true, false); return true; }
			if (M->ControlsTab + 1 >= M->TabCount) { FPlatformMisc::RequestExit(false); return false; }
			++M->ControlsTab;
			M->ShowPage(EPage::Controls);
			return true;
		}), 0.7f);
	} }   // 99 = il diario, 98 = la pausa
}

// (Claude di Simo) un pulsante senza cornici sue: niente riquadri blu del fuoco, lo mostra gia' il menu
class SEyeButton : public SButton
{
public:
	virtual const FSlateBrush* GetFocusBrush() const override { return nullptr; }
	static const FButtonStyle* Bare()
	{
		static const FButtonStyle St = []() { FButtonStyle B; const FSlateNoResource N; B.SetNormal(N).SetHovered(N).SetPressed(N).SetDisabled(N).SetNormalPadding(FMargin(0.f)).SetPressedPadding(FMargin(0.f)); return B; }();
		return &St;
	}
};

TSharedRef<SWidget> SEyeMenu::Button(const FText& Label, TFunction<void()> OnClick, bool bBig)
{
	// (Edward) pulsanti da gioco vero: passandoci sopra si accendono di rosso e la scritta si sposta un po'
	TSharedPtr<SButton> Btn;
	TSharedRef<SWidget> W = SNew(SBox)
		.Padding(FMargin(0.f, 3.f))
		[
			SAssignNew(Btn, SEyeButton)
			.ButtonStyle(SEyeButton::Bare())
			.ContentPadding(FMargin(0.f, bBig ? 2.f : 1.f))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
		];
	TWeakPtr<SButton> WB = Btn;
	// (Claude di Simo) col mouse sopra il fuoco passa a lui: si accende un pulsante solo (mouse o tastiera/controller)
	Btn->SetOnHovered(FSimpleDelegate::CreateLambda([WB]() { if (TSharedPtr<SButton> B = WB.Pin()) { FSlateApplication::Get().SetAllUserFocus(B, EFocusCause::Mouse); } }));
	Btn->SetContent(
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor_Lambda([this, WB]()
		{
			const bool bH = WB.IsValid() && (WB.Pin()->IsHovered() || WB.Pin()->HasAnyUserFocus().IsSet());
			const FLinearColor C = Accent();
			if (Style() == EEyeMenuStyle::Cinema) { return FSlateColor(bH ? FLinearColor(1.f, 1.f, 1.f, 0.14f) : FLinearColor(0.f, 0.f, 0.f, 0.f)); }   // solo la scritta, come nei titoli di un film
			return FSlateColor(bH ? FLinearColor(C.R * 0.24f, C.G * 0.24f, C.B * 0.24f, 0.98f) : FLinearColor(C.R * 0.035f + 0.008f, C.G * 0.035f + 0.008f, C.B * 0.035f + 0.01f, 0.87f));
		})
		.Padding_Lambda([WB, bBig]() { const bool bH = WB.IsValid() && (WB.Pin()->IsHovered() || WB.Pin()->HasAnyUserFocus().IsSet()); return FMargin(bH ? 22.f : 16.f, bBig ? 8.f : 5.f, 16.f, bBig ? 8.f : 5.f); })
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0,1,16,1)
			[
				SNew(SBox).WidthOverride(3.f)
				[SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([this, WB]() {
					const auto B = WB.Pin();
					return FSlateColor(B && (B->IsHovered() || B->HasAnyUserFocus().IsSet()) ? Accent() : Accent() * FLinearColor(0.35f, 0.35f, 0.35f, 0.55f));
				})]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
			SNew(STextBlock).Text(Label).Font(Font(bBig ? 21 : 16))
			.ColorAndOpacity_Lambda([WB]() { const bool bH = WB.IsValid() && (WB.Pin()->IsHovered() || WB.Pin()->HasAnyUserFocus().IsSet()); return FSlateColor(bH ? FLinearColor(1.f, 0.95f, 0.85f) : Ink); })
			]
		]);
	PageButtons.Add(Btn);   // (Claude di Simo) tastiera e controller
	return W;
}

SEyeMenu::~SEyeMenu()
{
	if (AEyeTerraController* SPC = Owner.Get())
	{
		if (AEyeMenuStage* Stage = AEyeMenuStage::Find(SPC->GetWorld())) { Stage->Destroy(); }
	}
	if (AEyeTerraController* DPC = Owner.Get()) { if (AEyeCharPreview* CP = AEyeCharPreview::Find(DPC->GetWorld())) { CP->Destroy(); } }
	// la telecamera del menu se ne va: si torna a guardare con gli occhi del personaggio
	if (ACameraActor* C = MenuCam.Get())
	{
		if (AEyeTerraController* PC = Owner.Get()) { if (PC->GetPawn()) { PC->SetViewTarget(PC->GetPawn()); } }
		C->Destroy();
	}
}

void SEyeMenu::UpdateMenuCam(float Dt)
{
	AEyeTerraController* PC = Owner.Get();
	const bool bLookPage = Page == EPage::Look;
	if (bPause && PC && PC->GetWorld() && !bLookPage)
	{
		// (Claude di Simo) si esce dall'editor aperto in pausa: via la pedana, si torna a guardare con gli occhi del personaggio
		if (ACameraActor* C = MenuCam.Get())
		{
			if (PC->GetPawn()) { PC->SetViewTarget(PC->GetPawn()); }
			C->Destroy();
			MenuCam = nullptr;
			if (AEyeCharPreview* Old = AEyeCharPreview::Find(PC->GetWorld())) { Old->Destroy(); }
			if (PC->PlayerCameraManager) { PC->PlayerCameraManager->UpdateCamera(Dt); }
		}
		return;
	}
	if (!PC || !PC->GetWorld())
	{
		return;
	}
	const AEyeTerraBase* B = AEyeTerraBase::Get(PC);
	const bool bShip = B && B->GetShipStage() > 0;
	const APawn* Me = PC->GetPawn();
	if (!bShip && !Me)
	{
		return;
	}
	if (!MenuCam.IsValid())
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* C = PC->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, SP);
		if (!C) { return; }
		C->GetCameraComponent()->SetFieldOfView(55.f);
		C->GetCameraComponent()->bConstrainAspectRatio = false;
		MenuCam = C;
		PC->SetViewTarget(C);
	}
	MenuOrbit += Dt * 4.f;   // gradi al secondo: lenta, solenne
	const FVector Center = bShip ? B->GetShipCenter() : Me->GetActorLocation();
	// EDITOR DEL PERSONAGGIO (Claude di Simo): nelle pagine NUOVA PARTITA e "CHI SEI?" la telecamera guarda
	// il personaggio intero su una pedana alta nel cielo (fazione, vestito, classe e i 4 poteri scelti qui a sinistra)
	// (Claude di Simo) LA SALA DEGLI OLOGRAMMI e IL MURO DEI MANIFESTI (Net/EyeMenuStage)
	if (!bPause && !(Road == EEyeMenuStyle::Cinema && (bLookPage || Page == EPage::NewGame || Page == EPage::JoinSetup)))
	{
		if (AEyeMenuStage* Stage = AEyeMenuStage::Ensure(PC->GetWorld(), Center + FVector(0.f, 0.f, 20000.f)))
		{
			const bool bDesk = Road == EEyeMenuStyle::Posters && Page != EPage::War && Page != EPage::Controls && Page != EPage::Options;
			Stage->Show(Road == EEyeMenuStyle::Cinema ? EEyeMenuSet::War : Road == EEyeMenuStyle::Holo ? EEyeMenuSet::Room : (bDesk ? EEyeMenuSet::Desk : EEyeMenuSet::Wall), IsWide() ? Hot : -1);
			AEyeCharPreview* Rec = AEyeCharPreview::Find(PC->GetWorld());
			if (bDesk)
			{
				if (!Rec) { Rec = AEyeCharPreview::Ensure(PC->GetWorld(), Stage->GetRecruitSpot()); }
				if (Rec)
				{
					int32 Pw[4];
					GetStartPowers(Pw);
					Rec->SetPlain(true);
					Rec->SetLook(GetSetting(TEXT("Faction"), 0), FMath::Clamp(GetSetting(TEXT("Outfit"), 0), 0, EyeOutfits::Num - 1), Pw, EyeMarks::Pack(FMath::Clamp(GetSetting(TEXT("Kind"), 0), 0, 2) + 1, FMath::Clamp(GetSetting(TEXT("Mark"), 0), 0, EyeMarks::Num - 1)), (uint32)GetSetting(TEXT("Style"), 0));
					Stage->SetRecruit(GetSetting(TEXT("Faction"), 0), Rec->GetLookKey());
					Rec->SetActorLocation(Stage->GetRecruitSpot());
				}
			}
			else if (Rec) { Rec->Destroy(); }
			FVector SP;
			FRotator SR;
			Stage->GetView(SP, SR);
			MenuCam->SetActorLocationAndRotation(SP, SR);
			{
				// (Claude di Simo) GRIMDARK: colori spenti, ombre nere, bordi scuri, un poco di grana. Il pianeta piu' di tutti
				UCameraComponent* Lens = MenuCam->GetCameraComponent();
				FPostProcessSettings& G = Lens->PostProcessSettings;
				const bool bFilm = Road == EEyeMenuStyle::Cinema, bHolo = Road == EEyeMenuStyle::Holo;
				const int32 Fz = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2);
				static const FVector4 Cast[3] = { FVector4(1.f, 0.93f, 0.88f, 0.86f), FVector4(0.9f, 0.96f, 1.05f, 0.8f), FVector4(0.94f, 1.f, 0.9f, 0.84f) };
				const float Sat = bDesk ? (Fz == 0 ? 0.52f : 0.46f) : (bHolo ? 0.72f : (bFilm ? 0.58f : 0.6f));
				G.bOverride_ColorSaturation = G.bOverride_ColorSaturationHighlights = G.bOverride_ColorContrast = G.bOverride_ColorGain = G.bOverride_ColorGainHighlights = G.bOverride_VignetteIntensity = G.bOverride_FilmGrainIntensity = G.bOverride_AutoExposureBias = G.bOverride_LocalExposureShadowContrastScale = true;
				G.ColorSaturation = FVector4(1.f, 1.f, 1.f, Sat);
				G.ColorSaturationHighlights = FVector4(1.f, 1.f, 1.f, 1.1f);   // le braci e le luci restano vive
				G.ColorContrast = FVector4(1.f, 1.f, 1.f, bDesk ? 1.1f : 1.16f);
				G.ColorGain = bDesk ? Cast[Fz] : FVector4(0.97f, 0.99f, 1.f, bHolo ? 0.95f : 0.88f);
				G.ColorGainHighlights = FVector4(1.f, 1.f, 1.f, 1.f);
				G.VignetteIntensity = bDesk ? 0.4f : 0.6f;
				G.FilmGrainIntensity = 0.14f;
				G.AutoExposureBias = bDesk ? (Fz == 1 ? -0.55f : (Fz == 2 ? 0.f : 0.25f)) : (bHolo ? -0.2f : -0.45f);
				G.LocalExposureShadowContrastScale = 0.95f;
				Lens->PostProcessBlendWeight = 1.f;
				Lens->SetFieldOfView(FMath::FInterpTo(Lens->FieldOfView, bDesk ? 80.f : 55.f, Dt, 2.5f));
			}
			if (PC->GetViewTarget() != MenuCam.Get()) { PC->SetViewTarget(MenuCam.Get()); }
			for (int32 k = 0; k < 3; ++k) { FVector2D Px; if (PC->ProjectWorldLocationToScreen(Stage->GetChoice(k), Px)) { ChoiceAt[k] = Px / FMath::Max(0.01f, GetCachedGeometry().Scale); } }
			return;
		}
	}
	else if (AEyeMenuStage* Old = AEyeMenuStage::Find(PC->GetWorld())) { Old->Destroy(); }
	const bool bPortrait = false;   // (la campagna adesso guarda la scena vera: CinemaCam)
	if (bPortrait || bLookPage || Page == EPage::NewGame || Page == EPage::Conquest || Page == EPage::JoinSetup)
	{
		if (AEyeCharPreview* CP = AEyeCharPreview::Ensure(PC->GetWorld(), Center + FVector(0.f, 0.f, 9000.f)))
		{
			int32 Pw[4];
			GetStartPowers(Pw);
			CP->SetPlain(false);
			CP->SetLook(GetSetting(TEXT("Faction"), 0), FMath::Clamp(GetSetting(TEXT("Outfit"), 0), 0, EyeOutfits::Num - 1), Pw, EyeMarks::Pack(FMath::Clamp(GetSetting(TEXT("Kind"), 0), 0, 2) + 1, FMath::Clamp(GetSetting(TEXT("Mark"), 0), 0, EyeMarks::Num - 1)), (uint32)GetSetting(TEXT("Style"), 0));
			const FVector F = CP->GetFocus();
			const float Distance = bPortrait ? 465.f + 15.f*FMath::Sin(MenuOrbit*0.05f) : 540.f;
			const FVector CamPos = F + FVector(Distance, 0.f, bPortrait ? 18.f : 45.f);
			const FVector Fwd = (F - CamPos).GetSafeNormal();
			const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd).GetSafeNormal();
			// il personaggio sta a destra dello schermo: a sinistra c'e' il menu
			MenuCam->SetActorLocationAndRotation(CamPos, (F - Right * (bPortrait ? Distance*0.20f : 125.f) - CamPos).Rotation());
			if (PC->GetViewTarget() != MenuCam.Get()) { PC->SetViewTarget(MenuCam.Get()); }
			if (bPause)
			{
				// il mondo e' fermo: pedana e telecamera le muove il menu
				if (UGameplayStatics::IsGamePaused(PC)) { CP->Tick(Dt); }
				if (PC->PlayerCameraManager) { PC->PlayerCameraManager->UpdateCamera(Dt); }
			}
			return;
		}
	}
	else if (AEyeCharPreview* Old = AEyeCharPreview::Find(PC->GetWorld()))
	{
		Old->Destroy();
	}
	if (PC->GetViewTarget() != MenuCam.Get()) { PC->SetViewTarget(MenuCam.Get()); }
}

void SEyeMenu::OpenHangar(AEyeTerraController* PC)
{
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeTerraBase* B = AEyeTerraBase::Get(PC);
	if (!Me || !B)
	{
		return;
	}
	if (B->IsEditing())
	{
		return;
	}
	if (B->IsFlying())
	{
		Me->ShowMessage(TEXT("HANGAR: PRIMA ATTERRA CON LA NAVE (L AL TIMONE)"), 3.f, true);
		return;
	}
	if (B->GetShipStage() <= 0)
	{
		Me->ShowMessage(TEXT("HANGAR: PRIMA COSTRUISCI LA NAVE AL CANTIERE DELLA BASE"), 3.f, true);
		return;
	}
	if (FVector::Dist(Me->GetActorLocation(), B->GetShipCenter()) > 9000.f)
	{
		Me->Teleport(B->GetShipCenter() + FVector(0.f, 0.f, 1200.f));   // l'hangar e' dove sta la nave
	}
	B->ToggleEditor(Me);
}

void SEyeMenu::Resume()
{
	if (AEyeTerraController* RPC = Owner.Get()) { if (AEyeCharPreview* CP = AEyeCharPreview::Find(RPC->GetWorld())) { CP->Destroy(); } }   // via la pedana del personaggio
	if (AEyeTerraController* SPC = Owner.Get())   // (Claude di Simo) via la scena del menu
	{
		if (AEyeMenuStage* Stage = AEyeMenuStage::Find(SPC->GetWorld())) { Stage->Destroy(); }
	}
	if (ACameraActor* C = MenuCam.Get())
	{
		if (AEyeTerraController* MPC = Owner.Get()) { if (MPC->GetPawn()) { MPC->SetViewTarget(MPC->GetPawn()); } }
		C->Destroy();
		MenuCam.Reset();
	}
	if (UEyeSessions* S = Sessions())
	{
		// (Claude di Manu) chiuso con ESC dalla pagina CAMBIA FAZIONE senza confermare: torna la fazione di prima
		if (FactionBeforeChange >= 0) { S->SetFaction(FactionBeforeChange); FactionBeforeChange = -1; }
		S->bMenuDone = true;
		S->Status.Reset();
	}
	if (AEyeTerraController* PC = Owner.Get())
	{
		PC->CloseEyeMenu();   // distrugge questo widget: dopo, niente piu' "this"
	}
}

void SEyeMenu::ShowPage(EPage P)
{
	if (P != Page || P == EPage::Controls)
	{
		PageFade = 0.f;
		Body->SetRenderOpacity(0.35f);
		if (MainScroll.IsValid()) { MainScroll->ScrollToStart(); }
	}
	Page = P;
	if (P == EPage::Main) { Road = EEyeMenuStyle::Holo; }
	else if (P == EPage::Campaign) { Road = EEyeMenuStyle::Cinema; }
	else if (P == EPage::War || P == EPage::Conquest) { Road = EEyeMenuStyle::Posters; }
	Choices.Reset();
	if (Wide.IsValid()) { Wide->SetContent(SNullWidget::NullWidget); }
	PageButtons.Reset();
	bWantFocus = true;
	Body->ClearChildren();
	FoundList.Reset();
	ShownFound = -1;
	auto Add = [this](TSharedRef<SWidget> W) { Body->AddSlot().AutoHeight()[W]; };
	auto Heading = [this](const FText& T)
	{
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(STextBlock).Text(T).Font(Font(20)).ColorAndOpacity(Dim)];
	};
	TWeakObjectPtr<AEyeTerraController> PC = Owner;
	// (Manu) la grafica: ogni clic passa alla prossima (alta, media, bassa)
	auto AddGraphics = [this, &Add, P]()
	{
		const int32 G = GetGraphics();
		Add(Button(G == 2 ? LOCTEXT("Gr2", "GRAFICA: ALTA") : (G == 1 ? LOCTEXT("Gr1", "GRAFICA: MEDIA") : LOCTEXT("Gr0", "GRAFICA: BASSA (PIU' VELOCE)")),
			[this, G, P]() { const int32 N = (G + 2) % 3; SetSetting(TEXT("Grafica"), N); ApplyGraphics(N); ShowPage(P); }));
		// (Claude di Manu) il filtro su tutto il gioco: si prova con un clic (o F8 giocando)
		Add(Button(FText::FromString(FString::Printf(TEXT("FILTRO: %s"), AEyeTerraDirector::FilterName(AEyeTerraDirector::GetFilter()))),
			[this, P]() { AEyeTerraDirector::SetFilter(AEyeTerraDirector::GetFilter() + 1, true); ShowPage(P); }));
		// (Claude di Manu) come sono disegnati i cubetti (Terra/EyeLook, F9 giocando)
		Add(Button(FText::FromString(FString::Printf(TEXT("STILE: %s"), EyeLook::Name(EyeLook::Get()))),
			[this, P]() { EyeLook::Set(EyeLook::Get() + 1, true); ShowPage(P); }));
	};
	switch (P)
	{
	case EPage::Main:
		BuildMain();
		break;

	case EPage::War:
		BuildWar();
		break;

	case EPage::Campaign:
		EyeFrontline::SetWanted(false);   // la guerra normale, non il fronte
		UseFaction(false);
		// CONTINUA (il tuo personaggio e i progressi salvati) e NUOVA CAMPAGNA (da capo)
		if (HasProgress())
		{
			Add(Button(LOCTEXT("Cont", "CONTINUA"), [this]() { Resume(); }));
			Add(Button(LOCTEXT("New", "NUOVA CAMPAGNA"), [this]() { ShowPage(EPage::ConfirmNew); }));
		}
		else
		{
			Add(Button(LOCTEXT("New0", "NUOVA CAMPAGNA"), [this]() { SetSetting(TEXT("CampFaction"), 0); UseFaction(false); ShowPage(EPage::NewGame); }));
		}
		Add(Button(LOCTEXT("MultiM", "COOPERATIVA"), [this]() { ShowPage(EPage::Multi); }));
		Add(Button(LOCTEXT("LookM", "PERSONAGGIO"), [this]() { ShowPage(EPage::Look); }));
		Add(Button(LOCTEXT("HangarM", "HANGAR"), [this, PC]() { const TWeakObjectPtr<AEyeTerraController> P2 = PC; Resume(); if (P2.IsValid()) { OpenHangar(P2.Get()); } }));
		Add(Button(LOCTEXT("OptM", "OPZIONI"), [this]() { ShowPage(EPage::Options); }));
		Add(Button(LOCTEXT("BackCa", "INDIETRO"), [this]() { ShowPage(EPage::Main); }, false));
		break;

	case EPage::Multi:
		Heading(LOCTEXT("MultiH", "LA CAMPAGNA CON GLI AMICI"));
		if (HasProgress()) { Add(Button(LOCTEXT("HostC", "OSPITA E CONTINUA"), [this]() { SetSetting(TEXT("IntroPending"), 0); EyeFrontline::SetWanted(false); if (UEyeSessions* S = Sessions()) { S->Host(); } })); }
		else { Add(Button(LOCTEXT("HostM", "OSPITA UNA CAMPAGNA"), [this]() { ShowPage(EPage::NewGame); })); }
		Add(Button(LOCTEXT("Find", "TROVA PARTITE (STEAM)"), [this]() { if (UEyeSessions* S = Sessions()) { S->Find(); } ShowPage(EPage::Find); }));
		Add(Button(LOCTEXT("Ip", "ENTRA CON L'INDIRIZZO IP"), [this]() { ShowPage(EPage::Address); }));
		Add(Button(LOCTEXT("BackMu", "INDIETRO"), [this]() { ShowPage(EPage::Campaign); }, false));
		break;

	case EPage::Controls:
		AddControls();
		Add(Button(LOCTEXT("BackK", "INDIETRO"), [this]() { ShowPage(Parent(Page)); }, false));
		break;

	case EPage::Diary:
		AddDiary();
		Add(Button(LOCTEXT("BackD", "INDIETRO"), [this]() { ShowPage(EPage::Pause); }, false));
		break;

	case EPage::JoinSetup:
		// si entra nel mondo di un altro: anche qui fazione, vestito e classe (si nasce nella base della fazione)
		Heading(LOCTEXT("JoinSetupH", "PRIMA DI ENTRARE: CHI SEI?"));
		// (la fazione: nella guerra l'hai scelta dal manifesto, nella campagna non si sceglie)
		AddNewGameSetup();
		Body->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("JoinGo", "ENTRA"), [this]() { if (PendingJoin) { TFunction<void()> J = PendingJoin; J(); } })]
			+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("BackJ", "INDIETRO"), [this]() { ShowPage(Parent(Page)); })]
		];
		break;

	case EPage::Conquest:
		// (Claude di Simo) LA SCHEDA DI ARRUOLAMENTO della guerra infinita: tre fazioni, un fronte; nei posti vuoti ci sono i soldati del gioco
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 14)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Button(LOCTEXT("ConqSolo", "COMBATTI SUBITO"), [this]() { SetSetting(TEXT("IntroPending"), 0); if (UEyeSessions* S = Sessions()) { S->PlayConquestAlone(); } })]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[Button(LOCTEXT("ConqHost", "OSPITA"), [this]() { SetSetting(TEXT("IntroPending"), 0); EyeFrontline::SetWanted(true); if (UEyeSessions* S = Sessions()) { S->Host(); } }, false)]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[Button(LOCTEXT("ConqFind", "TROVA (STEAM)"), [this]() { if (UEyeSessions* S = Sessions()) { S->Find(); } ShowPage(EPage::Find); }, false)]
				+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("ConqIp", "ENTRA CON L'IP"), [this]() { ShowPage(EPage::Address); }, false)]
			]
		];
		AddNewGameSetup();
		Body->AddSlot().AutoHeight().Padding(0, 4, 0, 0)[Button(LOCTEXT("BackC", "INDIETRO: CAMBIA MANIFESTO"), [this]() { ShowPage(EPage::War); }, false)];
		break;

	case EPage::Look:
		// (Claude di Simo) IL TUO PERSONAGGIO, dal menu principale e dalla pausa: solo l'aspetto
		Heading(LOCTEXT("LookH", "IL TUO PERSONAGGIO"));
		AddLook();
		Add(Button(LOCTEXT("LookOk", "FATTO"), [this]() { ShowPage(Parent(Page)); }));
		break;

	case EPage::NewGame:
		Heading(LOCTEXT("NewH", "IL TUO PERSONAGGIO"));   // (Claude di Simo) nella campagna la fazione non si sceglie
		// (Manu) LA MISSIONE INIZIALE e' tolta ("orribile, toglila"): si comincia sempre nella capitale della fazione scelta

		AddNewGameSetup();
		Body->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("Solo", "GIOCA DA SOLO"), [this]() { SetSetting(TEXT("IntroPending"), 0); Resume(); })]
			+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("Host", "OSPITA"), [this]() { SetSetting(TEXT("IntroPending"), 0); EyeFrontline::SetWanted(false); if (UEyeSessions* S = Sessions()) { S->Host(); } })]
		];
		// (Claude di Manu) INDIETRO sotto: in fila con gli altri due usciva dalla colonna
		Body->AddSlot().AutoHeight().Padding(0, 4, 0, 0)[Button(LOCTEXT("BackN", "INDIETRO"), [this]() { ShowPage(Parent(Page)); })];
		break;

	case EPage::Find:
		Heading(LOCTEXT("FindH", "PARTITE APERTE"));
		Body->AddSlot().AutoHeight()
		[
			SNew(SBox).MaxDesiredHeight(360.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[SAssignNew(FoundList, SVerticalBox)]
			]
		];
		Add(Button(LOCTEXT("Again", "CERCA DI NUOVO"), [this]() { if (UEyeSessions* S = Sessions()) { S->Find(); } ShownFound = -1; }, false));
		Add(Button(LOCTEXT("Back", "INDIETRO"), [this]() { ShowPage(Parent(Page)); }, false));
		RebuildFound();
		break;

	case EPage::Address:
		Heading(LOCTEXT("IpH", "L'INDIRIZZO DI CHI OSPITA (SE NON USATE STEAM DEVE APRIRE LA PORTA 7777 SUL ROUTER)"));
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SAssignNew(AddressBox, SEditableTextBox)
			.Font(Font(22, false))
			.HintText(LOCTEXT("IpHint", "es. 93.41.12.7"))
			.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type How)
			{
				if (How == ETextCommit::OnEnter) { const FString A = T.ToString(); PendingJoin = [this, A]() { if (UEyeSessions* S = Sessions()) { S->JoinAddress(A); } }; ShowPage(EPage::JoinSetup); }
			})
		];
		Add(Button(LOCTEXT("Join", "AVANTI: CHI SEI?"), [this]() { const FString A = AddressBox.IsValid() ? AddressBox->GetText().ToString() : FString(); PendingJoin = [this, A]() { if (UEyeSessions* S = Sessions()) { S->JoinAddress(A); } }; ShowPage(EPage::JoinSetup); }));
		Add(Button(LOCTEXT("Back2", "INDIETRO"), [this]() { ShowPage(Parent(Page)); }, false));
		break;

	case EPage::Options:
		Heading(LOCTEXT("OptH", "OPZIONI"));
		AddOptions();
		AddGraphics();
		Add(Button(LOCTEXT("BackO", "INDIETRO"), [this]() { ShowPage(Parent(Page)); }, false));
		break;

	case EPage::ConfirmNew:
		Heading(LOCTEXT("ConfH", "NUOVA PARTITA: SI RICOMINCIA DA CAPO"));
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 16)[SNew(STextBlock).AutoWrapText(true).Font(Font(16, false)).ColorAndOpacity(Ink)
			.Text(LOCTEXT("ConfT", "Si cancellano le missioni fatte, i punti della fazione, le armi scelte e la guerra galattica. Il diario di bordo e le opzioni restano. Poi scegli di nuovo il personaggio."))];
		Add(Button(LOCTEXT("ConfY", "SI', RICOMINCIA"), [this, PC]() { ResetProgress(PC.Get()); SetSetting(TEXT("CampFaction"), 0); UseFaction(false); ShowPage(EPage::NewGame); }));
		Add(Button(LOCTEXT("ConfN", "NO, TORNA INDIETRO"), [this]() { ShowPage(EPage::Campaign); }, false));
		break;

	case EPage::ChangeFaction:
	{
		// (Claude di Manu) passare dall'altra parte a partita iniziata: si riparte da recluta, il mondo resta com'e'
		Heading(LOCTEXT("ChFH", "CAMBIA FAZIONE: SI RIPARTE DA RECLUTA"));
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(STextBlock).AutoWrapText(true).Font(Font(15, false)).ColorAndOpacity(Ink)
			.Text(LOCTEXT("ChFT", "Scegli la fazione nuova. Perdi i punti della fazione, le missioni fatte e le armi comprate; rinasci nella capitale della fazione nuova. La guerra, le citta' e la nave-casa restano come sono: sono di tutti."))];
		AddFactionPicker();
		Body->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("ChFY", "CONFERMA E RIPARTI"), [this, PC]()
			{
				UEyeSessions* S = Sessions();
				if (S && S->GetFaction() == FactionBeforeChange) { return; }   // e' la stessa: niente da fare
				const TWeakObjectPtr<AEyeTerraController> P2 = PC;
				const int32 Before = FactionBeforeChange;
				FactionBeforeChange = -1;
				Resume();   // da qui in poi niente "this": il menu si chiude
				AEyeSurvivor* Me = P2.IsValid() ? Cast<AEyeSurvivor>(P2->GetPawn()) : nullptr;
				if (Me && !Me->RestartAsFaction() && S && Before >= 0) { S->SetFaction(Before); }
			})]
			+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("ChFN", "INDIETRO"), [this]()
			{
				if (UEyeSessions* S = Sessions(); S && FactionBeforeChange >= 0) { S->SetFaction(FactionBeforeChange); }
				FactionBeforeChange = -1;
				ShowPage(EPage::Pause);
			})]
		];
		break;
	}

	case EPage::Pause:
	{
		Heading((Owner.IsValid() && Owner->GetWorld() && Owner->GetWorld()->GetNetMode() == NM_Standalone) ? LOCTEXT("PauseH1", "PAUSA: IL MONDO E' FERMO") : LOCTEXT("PauseH", "PAUSA (IN RETE IL MONDO NON SI FERMA)"));
		Add(Button(LOCTEXT("Resume", "RIPRENDI"), [this]() { Resume(); }));
		Add(Button(LOCTEXT("LookP", "PERSONAGGIO"), [this]() { ShowPage(EPage::Look); }));
		Add(Button(LOCTEXT("HangarP", "HANGAR"), [this, PC]() { const TWeakObjectPtr<AEyeTerraController> P2 = PC; Resume(); if (P2.IsValid()) { OpenHangar(P2.Get()); } }));
		Add(Button(LOCTEXT("KeysP", "COMANDI"), [this]() { ShowPage(EPage::Controls); }));
		Add(Button(LOCTEXT("PhotoP", "MODALITA' FOTO"), [this, PC]() { const TWeakObjectPtr<AEyeTerraController> P2 = PC; Resume(); if (P2.IsValid()) { EyePhoto::Open(Cast<AEyeSurvivor>(P2->GetPawn())); } }));
		Add(Button(LOCTEXT("DiaryP", "DIARIO DI BORDO"), [this]() { ShowPage(EPage::Diary); }));
		Add(Button(LOCTEXT("FactP", "CAMBIA FAZIONE"), [this]() { UEyeSessions* S = Sessions(); FactionBeforeChange = S ? S->GetFaction() : -1; ShowPage(EPage::ChangeFaction); }));
		Add(Button(LOCTEXT("OptP", "OPZIONI"), [this]() { ShowPage(EPage::Options); }));
		const UWorld* W = Owner.IsValid() ? Owner->GetWorld() : nullptr;
		const ENetMode Mode = W ? W->GetNetMode() : NM_Standalone;
		if (Mode == NM_ListenServer)
		{
			Add(Button(LOCTEXT("Invite", "INVITA AMICI (STEAM)"), [this]() { if (UEyeSessions* S = Sessions()) { S->InviteFriends(); } }));
		}
		if (Mode == NM_Standalone)
		{
			Add(Button(LOCTEXT("Open", "APRI AGLI AMICI (RICOMINCIA)"), [this]() { if (UEyeSessions* S = Sessions()) { S->Host(); } }));
		}
		Add(Button(Mode == NM_Standalone ? LOCTEXT("Menu", "TORNA AL MENU") : LOCTEXT("Leave", "ESCI DALLA PARTITA"), [this]() { if (UEyeSessions* S = Sessions()) { S->LeaveToMenu(); } }));
		Add(Button(LOCTEXT("Quit2", "ESCI DAL GIOCO"), [PC]() { if (PC.IsValid()) { UKismetSystemLibrary::QuitGame(PC.Get(), PC.Get(), EQuitPreference::Quit, false); } }));
		break;
	}
	}
}

// ======================================================================
// (Claude di Simo) I MENU SCELTI DA SIMO: ologrammi, cinema, manifesti
// ======================================================================
FLinearColor SEyeMenu::Accent() const
{
	switch (Style())
	{
	case EEyeMenuStyle::Holo: return FLinearColor(0.3f, 0.62f, 0.72f);
	case EEyeMenuStyle::Cinema: return FLinearColor(0.93f, 0.93f, 0.93f);
	default:   // il colore della fazione, ma spento
	{
		const FLinearColor C = EyeArt::Main(GetSetting(TEXT("Faction"), 0));
		const float Grey = C.GetLuminance();
		return FLinearColor(FMath::Lerp(C.R, Grey, 0.42f) * 0.82f, FMath::Lerp(C.G, Grey, 0.42f) * 0.82f, FMath::Lerp(C.B, Grey, 0.42f) * 0.82f);
	}
	}
}

SEyeMenu::EPage SEyeMenu::Parent(EPage P) const
{
	if (bPause) { return EPage::Pause; }
	const bool bWar = Road == EEyeMenuStyle::Posters;
	switch (P)
	{
	case EPage::Campaign: case EPage::War: return EPage::Main;
	case EPage::Conquest: return EPage::War;
	case EPage::Find: case EPage::Address: case EPage::JoinSetup: return bWar ? EPage::Conquest : EPage::Multi;
	case EPage::Multi: case EPage::NewGame: case EPage::ConfirmNew: case EPage::Look: return EPage::Campaign;
	default: return Home();
	}
}

void SEyeMenu::UseFaction(bool bWar)
{
	UEyeSessions* S = Sessions();
	if (!S) { return; }
	// la prima volta la campagna tiene la fazione che avevi
	if (GetSetting(TEXT("CampFaction"), -1) < 0) { SetSetting(TEXT("CampFaction"), S->GetFaction()); }
	const int32 F = GetSetting(bWar ? TEXT("WarFaction") : TEXT("CampFaction"), S->GetFaction());
	if (F != S->GetFaction()) { S->SetFaction(F); }
}

void SEyeMenu::AddChoice(TSharedRef<SOverlay> Into, int32 I, int32 N, const FText& Title, const FText& Sub, const FLinearColor& Col, float Under, TFunction<void()> OnClick)
{
	TSharedPtr<SButton> Btn;
	// l'area da premere: una colonna intera dello schermo
	TSharedRef<SHorizontalBox> Cols = SNew(SHorizontalBox).Visibility(EVisibility::SelfHitTestInvisible);
	for (int32 k = 0; k < N; ++k)
	{
		if (k != I) { Cols->AddSlot().FillWidth(1.f)[SNullWidget::NullWidget]; continue; }
		Cols->AddSlot().FillWidth(1.f)[SAssignNew(Btn, SEyeButton).ButtonStyle(SEyeButton::Bare()).OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })];
	}
	TWeakPtr<SButton> WB = Btn;
	Btn->SetOnHovered(FSimpleDelegate::CreateLambda([WB]() { if (TSharedPtr<SButton> B = WB.Pin()) { FSlateApplication::Get().SetAllUserFocus(B, EFocusCause::Mouse); } }));
	Into->AddSlot().Padding(FMargin(0.f, 150.f, 0.f, 90.f))[Cols];
	// la scritta: segue il punto del modello 3D
	Into->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top)
	[
		SNew(SBox).WidthOverride(640.f).Visibility(EVisibility::HitTestInvisible)
		.RenderTransform_Lambda([this, I, Under]() { return TOptional<FSlateRenderTransform>(FSlateRenderTransform(FVector2f(float(ChoiceAt[I].X) - 320.f, float(ChoiceAt[I].Y) + Under))); })
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(Title).Justification(ETextJustify::Center).ShadowOffset(FVector2D(2.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
				.Font(FCoreStyle::GetDefaultFontStyle("Black", N == 2 ? 32 : 23))
				.ColorAndOpacity_Lambda([this, I, Col]() { return FSlateColor(Hot == I ? FLinearColor::White : FMath::Lerp(Col, FLinearColor::White, 0.35f)); })
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 3, 0, 5)
			[
				SNew(SBox).HeightOverride(3.f).WidthOverride_Lambda([this, I]() { return FOptionalSize(Hot == I ? 260.f : 60.f); })
				[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Col)]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(Sub).Justification(ETextJustify::Center).AutoWrapText(true).Font(Font(13)).ColorAndOpacity(FLinearColor(0.8f, 0.83f, 0.86f))
				.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f))
			]
		]
	];
	Choices.Add(Btn);
	PageButtons.Add(Btn);
}

void SEyeMenu::BuildMain()
{
	TSharedRef<SOverlay> O = SNew(SOverlay);
	Wide->SetContent(O);
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 40, 0, 0)
	[
		SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TitleM", "EYE IN THE SKY")).Font(FCoreStyle::GetDefaultFontStyle("Black", 56)).ColorAndOpacity(Ink)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(LOCTEXT("SubM", "S C E G L I   C O M E   G I O C A R E")).Font(Font(13)).ColorAndOpacity(Accent())]
	];
	AddChoice(O, 0, 2, LOCTEXT("ChCamp", "CAMPAGNA"), LOCTEXT("ChCampS", "La storia, da solo o in cooperativa"), FLinearColor(0.16f, 0.82f, 1.f), 0.f, [this]() { ShowPage(EPage::Campaign); });
	AddChoice(O, 1, 2, LOCTEXT("ChWar", "GUERRA INFINITA"), LOCTEXT("ChWarS", "Tre fazioni, un solo fronte"), FLinearColor(1.f, 0.33f, 0.16f), 0.f, [this]() { UseFaction(true); ShowPage(EPage::War); });
	TWeakObjectPtr<AEyeTerraController> PC = Owner;
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 34)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("KeysM", "COMANDI"), [this]() { ShowPage(EPage::Controls); }, false)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("OptM2", "OPZIONI"), [this]() { ShowPage(EPage::Options); }, false)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("Quit", "ESCI"), [PC]() { if (PC.IsValid()) { UKismetSystemLibrary::QuitGame(PC.Get(), PC.Get(), EQuitPreference::Quit, false); } }, false)]]
	];
	O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(44, 0, 0, 34)
	[
		SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Dim).Visibility(EVisibility::HitTestInvisible)
		.Text_Lambda([this]() { UEyeSessions* S = Sessions(); return FText::FromString(S && !S->Status.IsEmpty() ? S->Status : (S && S->HasSteam() ? FString::Printf(TEXT("STEAM: %s"), *S->GetMyName().ToUpper()) : FString(TEXT("STEAM OFFLINE")))); })
	];
}

void SEyeMenu::BuildWar()
{
	TSharedRef<SOverlay> O = SNew(SOverlay);
	Wide->SetContent(O);
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 26, 0, 0)
	[
		SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(LOCTEXT("TitleG", "GUERRA INFINITA")).Font(FCoreStyle::GetDefaultFontStyle("Black", 44)).ColorAndOpacity(Ink)]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SNew(STextBlock).Text(LOCTEXT("SubG", "SCEGLI PER CHI COMBATTERE")).Font(Font(14)).ColorAndOpacity(FLinearColor(0.75f, 0.77f, 0.8f))]
	];
	const FText Names[3] = { LOCTEXT("Man0", "SEGUACI DELL'OCCHIO"), LOCTEXT("Man1", "FEDELI"), LOCTEXT("Man2", "FNORD") };
	const FText Subs[3] = { LOCTEXT("Man0S", "Soldati, tecnologia e mezzi da guerra"), LOCTEXT("Man1S", "Luce, ali e angeli al loro fianco"), LOCTEXT("Man2S", "Sciami, uova e agguati invisibili") };
	for (int32 f = 0; f < 3; ++f)
	{
		AddChoice(O, f, 3, Names[f], Subs[f], EyeArt::Main(f), -46.f, [this, f]() { if (UEyeSessions* S = Sessions()) { S->SetFaction(f); } SetSetting(TEXT("WarFaction"), f); ShowPage(EPage::Conquest); });
	}
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 30)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("BackW", "INDIETRO"), [this]() { ShowPage(EPage::Main); }, false)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("KeysW", "COMANDI"), [this]() { ShowPage(EPage::Controls); }, false)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(8, 0)[SNew(SBox).WidthOverride(190.f)[Button(LOCTEXT("OptW", "OPZIONI"), [this]() { ShowPage(EPage::Options); }, false)]]
	];
}

// PROVA -EyeMenuTre: una foto di ogni menu nuovo, poi si esce (le scelte salvate tornano com'erano)
void SEyeMenu::MenuTest(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuTre"));
	if (!bOn || bPause) { return; }
	static float T = 0.f;
	static int32 Step = 0;
	static int32 Old[3] = { 0, 0, 0 };
	T += Dt;
	const float At = 7.f + Step * 1.3f;
	if (T < At) { return; }
	auto Photo = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Menu_%s"), N), true, false); };
	auto Fac = [this](int32 F) { if (UEyeSessions* S = Sessions()) { S->SetFaction(F); } ShowPage(EPage::Conquest); };
	switch (Step++)
	{
	case 0: Old[0] = GetSetting(TEXT("Faction"), 0); Old[1] = GetSetting(TEXT("CampFaction"), -1); Old[2] = GetSetting(TEXT("WarFaction"), 0); TestHot = -1; break;
	case 1: Photo(TEXT("1_scelta")); break;
	case 2: TestHot = 1; break;
	case 3: Photo(TEXT("2_guerra_accesa")); break;
	case 4: ShowPage(EPage::Campaign); break;
	case 5: Photo(TEXT("3_campagna")); break;
	case 6: case 7: break;
	case 8: ShowPage(EPage::Multi); break;
	case 9: Photo(TEXT("4_cooperativa")); break;
	case 10: ShowPage(EPage::Look); break;
	case 11: Photo(TEXT("5_personaggio")); break;
	case 12: ShowPage(EPage::War); TestHot = -1; break;
	case 13: Photo(TEXT("6_manifesti")); break;
	case 14: TestHot = 1; break;
	case 15: Photo(TEXT("7_manifesto_fedeli")); TestHot = 2; break;
	case 16: break;
	case 17: Photo(TEXT("7_manifesto_fnord")); TestHot = 0; break;
	case 18: break;
	case 19: Photo(TEXT("7_manifesto_seguaci")); break;
	case 20: Fac(0); TestHot = -1; break;
	case 21: Photo(TEXT("8_crollo")); break;
	case 22: case 23: break;
	case 24: Photo(TEXT("8_scheda_seguaci")); break;
	case 25: Fac(1); break;
	case 26: break;
	case 27: Photo(TEXT("8_scheda_fedeli")); break;
	case 28: Fac(2); break;
	case 29: break;
	case 30: Photo(TEXT("8_scheda_fnord")); break;
	case 31: ShowPage(EPage::Options); break;
	case 32: Photo(TEXT("9_opzioni")); break;
	case 33: ShowPage(Parent(Page)); UE_LOG(LogTemp, Display, TEXT("EyeMenuTre: INDIETRO dalle opzioni %s"), Page == EPage::War ? TEXT("OK") : TEXT("SBAGLIATO")); ShowPage(Parent(Page)); UE_LOG(LogTemp, Display, TEXT("EyeMenuTre: INDIETRO dai manifesti %s"), Page == EPage::Main ? TEXT("OK") : TEXT("SBAGLIATO")); break;
	case 34:
		if (UEyeSessions* S = Sessions()) { S->SetFaction(Old[0]); }
		SetSetting(TEXT("CampFaction"), Old[1]); SetSetting(TEXT("WarFaction"), Old[2]);
		UE_LOG(LogTemp, Display, TEXT("EyeMenuTre: finita"));
		break;
	case 35: FGenericPlatformMisc::RequestExit(false); break;
	default: break;
	}
}

void SEyeMenu::AddDiary()
{
	// il libro di bordo: carta vecchia, inchiostro scuro, una riga per impresa
	const FLinearColor Paper(0.78f, 0.7f, 0.55f, 0.95f);
	const FLinearColor Ink2(0.16f, 0.1f, 0.06f);
	const FLinearColor InkRed(0.45f, 0.08f, 0.05f);
	TSharedRef<SVerticalBox> Book = SNew(SVerticalBox);
	auto Line = [&](const FString& S, bool bTitle = false)
	{
		Book->AddSlot().AutoHeight().Padding(0, bTitle ? 10 : 3, 0, bTitle ? 4 : 3)
		[
			SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(S)).Font(Font(bTitle ? 17 : 14, bTitle)).ColorAndOpacity(bTitle ? InkRed : Ink2)
		];
	};
	const int32 Seen = GetSetting(TEXT("Diario.Pianeti"), 0);
	TArray<FString> Worlds;
	for (int32 i = 0; i < 30; ++i)
	{
		if (Seen & (1 << i)) { Worlds.Add(EyeTerra::Planet(i).Name); }
	}
	auto N = [](const TCHAR* K) { return GetSetting(K, 0); };
	Line(TEXT("LIBRO DI BORDO DELLA NAVE"), true);
	Line(Worlds.Num() == 0 ? FString(TEXT("Nessun mondo toccato, ancora. La nave aspetta nel cantiere."))
		: FString::Printf(TEXT("Mondi su cui ho posato la nave (%d di 10): %s."), Worlds.Num(), *FString::Join(Worlds, TEXT(", "))));
	Line(FString::Printf(TEXT("Atterraggi: %d."), N(TEXT("Diario.Atterraggi"))));
	Line(TEXT("IMPRESE"), true);
	Line(FString::Printf(TEXT("Navi nemiche mandate a fondo: %d."), N(TEXT("Diario.Navi"))));
	Line(FString::Printf(TEXT("Tane nascoste vinte: %d.   Giganti abbattuti: %d.   Mostri dei pianeti: %d."), N(TEXT("Diario.Tane")), N(TEXT("Diario.Giganti")), N(TEXT("Diario.Mostri"))));
	Line(FString::Printf(TEXT("Nemici caduti sotto i miei colpi: %d."), N(TEXT("Diario.Uccisioni"))));
	Line(FString::Printf(TEXT("Poteri scagliati con la mano: %d.   Combinazioni riuscite: %d.   Ranghi saliti: %d."), N(TEXT("Diario.Poteri")), N(TEXT("Diario.Combo")), N(TEXT("Diario.Ranghi"))));
	Line(TEXT("PERDITE"), true);
	const int32 Deaths = N(TEXT("Diario.Morti"));
	Line(Deaths == 0 ? FString(TEXT("Non sono mai morto. Il ragno dice che e' fortuna.")) : FString::Printf(TEXT("Sono morto %d volte. Il ragno mi ha sempre ripescato."), Deaths));
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)
	[
		SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paper).Padding(FMargin(28.f, 18.f))
		[
			Book
		]
	];
}

void SEyeMenu::RebuildFound()
{
	UEyeSessions* S = Sessions();
	if (!FoundList.IsValid() || !S) { return; }
	FoundList->ClearChildren();
	ShownFound = S->GetFound().Num();
	bShownSearching = S->IsSearching();
	if (S->IsSearching())
	{
		FoundList->AddSlot().AutoHeight()[SNew(STextBlock).Text(LOCTEXT("Searching", "CERCO...")).Font(Font(18)).ColorAndOpacity(Dim)];
		return;
	}
	for (int32 i = 0; i < S->GetFound().Num(); ++i)
	{
		const UEyeSessions::FFound& F = S->GetFound()[i];
		const FText Label = FText::FromString(FString::Printf(TEXT("ENTRA DA %s   (%d/%d, %d ms)"), *F.Host, F.Players, F.MaxPlayers, F.Ping));
		FoundList->AddSlot().AutoHeight()[Button(Label, [this, i]() { PendingJoin = [this, i]() { if (UEyeSessions* S2 = Sessions()) { S2->JoinFound(i); } }; ShowPage(EPage::JoinSetup); }, false)];
	}
}

void SEyeMenu::Tick(const FGeometry& Geometry, const double Time, const float Dt)
{
	SCompoundWidget::Tick(Geometry, Time, Dt);
	// (Claude di Simo) la scelta grande sotto il mouse, o quella col fuoco
	{
		int32 Over = -1, Foc = -1;
		for (int32 k = 0; k < Choices.Num(); ++k) { if (TSharedPtr<SButton> B = Choices[k].Pin()) { if (B->IsHovered()) { Over = k; } if (B->HasAnyUserFocus().IsSet()) { Foc = k; } } }
		Hot = TestHot > -2 ? TestHot : (Over >= 0 ? Over : Foc);
	}
	UpdateMenuCam(Dt);
	MenuTest(Dt);
	if (PageFade < 1.f)
	{
		PageFade = FMath::Min(1.f, PageFade + Dt * 6.f);
		Body->SetRenderOpacity(1.f - 0.65f * FMath::Square(1.f - PageFade));
	}
	// (Claude di Simo) TASTIERA E CONTROLLER: il primo pulsante della pagina prende il fuoco (frecce/croce per muoversi, INVIO/A per scegliere)
	if (bWantFocus)
	{
		for (const TWeakPtr<SButton>& B : PageButtons)
		{
			if (TSharedPtr<SButton> Bp = B.Pin()) { FSlateApplication::Get().SetAllUserFocus(Bp, EFocusCause::Navigation); bWantFocus = false; break; }
		}
	}
	// PROVA (Claude di Simo) -EyeMenuShots: foto del menu principale, delle opzioni, della conferma e della pausa (ferma)
	static const bool bMenuShots = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuShots"));
	if (bMenuShots)
	{
		static float MT = 0.f; static int32 MS = 0;
		MT += Dt;
		auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); UE_LOG(LogTemp, Display, TEXT("EyeMenuShots: foto %s"), N); };
		if (MS == 0 && MT > 14.f) { MS = 1; UE_LOG(LogTemp, Display, TEXT("EyeMenuShots: progressi salvati %d, bottoni %d"), HasProgress() ? 1 : 0, PageButtons.Num()); Shot(TEXT("Menu_Main")); }
		else if (MS == 1 && MT > 15.f) { MS = 2; ShowPage(EPage::Options); }
		else if (MS == 2 && MT > 16.f) { MS = 3; Shot(TEXT("Menu_Options")); }
		else if (MS == 3 && MT > 17.f) { MS = 4; ShowPage(EPage::ConfirmNew); }
		else if (MS == 4 && MT > 18.f) { MS = 5; Shot(TEXT("Menu_Confirm")); }
		else if (MS == 5 && MT > 19.f && Owner.IsValid()) { MS = 6; bPause = true; ShowPage(EPage::Pause); UGameplayStatics::SetGamePaused(Owner.Get(), true); }
		else if (MS == 6 && MT > 20.5f && Owner.IsValid()) { MS = 7; Shot(TEXT("Menu_Pause")); const TSharedPtr<SWidget> F = FSlateApplication::Get().GetUserFocusedWidget(0); UE_LOG(LogTemp, Display, TEXT("EyeMenuShots: mondo fermo %d, fuoco su un bottone %d"), UGameplayStatics::IsGamePaused(Owner.Get()) ? 1 : 0, (F.IsValid() && F->GetType() == FName(TEXT("SButton"))) ? 1 : 0); }
		else if (MS == 7 && MT > 22.f) { MS = 8; ShowPage(EPage::Look); }   // l'editor del personaggio aperto dalla pausa (mondo fermo)
		else if (MS == 8 && MT > 25.f) { MS = 9; Shot(TEXT("Menu_LookPausa")); }
		else if (MS == 9 && MT > 26.f) { MS = 10; ShowPage(EPage::Pause); }
		else if (MS == 10 && MT > 27.f) { MS = 11; Shot(TEXT("Menu_DopoLook")); }
		else if (MS == 11 && MT > 28.f) { MS = 12; FPlatformMisc::RequestExit(false); }
	}
	// PROVA (Claude di Simo) -EyeCharTest: l'editor del personaggio, una foto per 4 classi; alla fine rimette le scelte di prima
	static const bool bCharTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCharTest"));
	if (bCharTest && !bPause)
	{
		static float CT = 0.f;
		static int32 Step = 0;
		static int32 SavedOutfit = 0, SavedP[4] = { 1, 4, 5, 8 };
		static int32 SavedFac = 0, SavedMark = 0;
		CT += Dt;
		static const int32 Outfits[4] = { 0, 1, 2, 4 };
		static const TCHAR* Names[4] = { TEXT("Uno"), TEXT("Due"), TEXT("Tre"), TEXT("Quattro") };
		if (Step == 0 && CT > 12.f)
		{
			SavedOutfit = GetSetting(TEXT("Outfit"), 0);
			SavedFac = GetSetting(TEXT("Faction"), 0);
			SavedMark = GetSetting(TEXT("Mark"), 0);
			GetStartPowers(SavedP);
			SetSetting(TEXT("StartPower0"), EyeItems::P_Fire); SetSetting(TEXT("StartPower1"), EyeItems::P_Frost);
			SetSetting(TEXT("StartPower2"), EyeItems::P_Bolt); SetSetting(TEXT("StartPower3"), EyeItems::P_Swarm);
			ShowPage(EPage::NewGame);
			Step = 1;
			CT = 0.f;
		}
		else if (Step >= 1 && Step <= 8 && CT > 1.6f)
		{
			const int32 I = (Step - 1) / 2;
			if (Step % 2 == 1) { SetSetting(TEXT("Outfit"), Outfits[I]); SetSetting(TEXT("Mark"), 1 + I % 3); static const int32 Facs[4] = { 0, 2, 1, 2 }; if (UEyeSessions* Se = Sessions()) { Se->SetFaction(Facs[I]); } ShowPage(EPage::NewGame); }   // (Claude di Simo) anche fazione e segno
			else { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeChar_%s"), Names[I]), true, false); UE_LOG(LogTemp, Display, TEXT("EyeCharTest: foto %s"), Names[I]); }
			++Step;
			CT = Step % 2 == 0 ? 0.f : 1.2f;   // dopo il cambio aspetta, dopo la foto passa subito al prossimo
		}
		else if (Step == 9 && CT > 1.f)
		{
			SetSetting(TEXT("Outfit"), SavedOutfit);
			SetSetting(TEXT("Mark"), SavedMark);
			if (UEyeSessions* Se = Sessions()) { Se->SetFaction(SavedFac); }
			for (int32 k = 0; k < 4; ++k) { SetSetting(*FString::Printf(TEXT("StartPower%d"), k), SavedP[k]); }
			UE_LOG(LogTemp, Display, TEXT("EyeCharTest: fine, scelte rimesse com'erano"));
			FGenericPlatformMisc::RequestExit(false);
			Step = 10;
		}
	}
	// PROVA (Claude di Simo) -EyeLookTest: ogni scelta dell'editor, per ogni fazione, deve cambiare davvero il corpo (pezzi, misure o
	// colori); poi due aspetti per fazione in foto, davanti e dietro (EyeLook_<fazione>_<n>). Alla fine rimette le scelte di prima.
	static const bool bLookTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLookTest"));
	if (bLookTest && !bPause && Owner.IsValid())
	{
		static float LT = 0.f;
		static int32 St = 0, Fc = 0, Rw = 0, Vl = 0, Bad = 0, Tried = 0, Shots = 0;
		static int32 Old[5] = { 0, 0, 0, 2, 0 };
		static TMap<FString, int32> Seen;
		LT += Dt;
		auto Zero = []() { SetSetting(TEXT("Style"), 0); SetSetting(TEXT("Outfit"), 0); SetSetting(TEXT("Mark"), 0); SetSetting(TEXT("Kind"), 0); };
		auto SetFac = [this](int32 F) { if (UEyeSessions* Se = Sessions()) { Se->SetFaction(F); } };
		if (St == 0 && LT > 10.f)
		{
			Old[0] = GetSetting(TEXT("Style"), 0); Old[1] = GetSetting(TEXT("Outfit"), 0); Old[2] = GetSetting(TEXT("Mark"), 0); Old[3] = GetSetting(TEXT("Kind"), 0); Old[4] = GetSetting(TEXT("Faction"), 0);
			ShowPage(EPage::Look); SetFac(0); Zero(); St = 1; LT = 0.f;
		}
		else if (St == 1 && LT > 1.f)
		{
			// una scelta per giro: il corpo l'ha gia' rifatto UpdateMenuCam qui sopra
			if (AEyeCharPreview* CP = AEyeCharPreview::Find(Owner->GetWorld()))
			{
				FString Sig;
				TInlineComponentArray<UStaticMeshComponent*> Cs(CP);
				for (const UStaticMeshComponent* C : Cs)
				{
					if (!C->GetStaticMesh() || !C->GetMaterial(0) || !C->GetMaterial(0)->GetName().StartsWith(TEXT("M_Corpo"))) { continue; }
					Sig += C->GetStaticMesh()->GetName() + C->GetMaterial(0)->GetName() + C->GetComponentScale().ToCompactString();
					for (const float X : C->GetCustomPrimitiveData().Data) { Sig += FString::SanitizeFloat(X); }
				}
				++Tried;
				if (const int32* Same = Seen.Find(Sig))
				{
					++Bad;
					UE_LOG(LogTemp, Warning, TEXT("EyeLookTest: fazione %d, %s: la scelta %d e' uguale alla %d"), Fc, LookTitle(Rw), Vl, *Same);
				}
				Seen.Add(Sig, Vl);
			}
			if (++Vl >= LookCount(Rw)) { Vl = 0; Seen.Reset(); Zero(); if (++Rw >= LookRows) { Rw = 0; if (++Fc >= 3) { St = 2; Fc = 0; LT = -1.f; UE_LOG(LogTemp, Display, TEXT("EyeLookTest: %d scelte provate, %d che non cambiano niente"), Tried, Bad); } else { SetFac(Fc); } } }
			else { LookSet(Rw, Vl); }
		}
		else if (St == 2)
		{
			static const uint8 L[6][13] = {   // testa spalle schiena vestito segno visore corpo disegno finitura colori
				{ 1, 1, 1, 3, 3, 3, 2, 0, 0, 0, 0, 0, 3 }, { 0, 0, 0, 1, 1, 1, 0, 1, 2, 9, 12, 8, 8 },
				{ 5, 2, 0, 4, 1, 0, 0, 0, 3, 0, 0, 0, 6 }, { 0, 0, 1, 2, 2, 2, 3, 4, 0, 10, 14, 11, 8 },
				{ 4, 1, 0, 0, 3, 3, 2, 5, 2, 2, 14, 6, 5 }, { 5, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 8 } };
			if (LT < 0.f || Shots >= 12) { if (Shots >= 12 && LT > 1.f) { St = 3; } }
			else if (LT < 100.f) { for (int32 r = 0; r < LookRows; ++r) { LookSet(r, L[Shots / 2][r]); } SetFac(Shots / 4); if (Shots % 2) { SetPreviewSpin(Owner->GetWorld(), 180.f); } LT = 200.f; }
			else if (LT > 202.5f)
			{
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeLook_%d_%d%s"), Shots / 4, (Shots / 2) % 2, Shots % 2 ? TEXT("_dietro") : TEXT("")), true, false);
				if (Shots % 2) { Shots++; LT = -0.6f; LookBackSpin = true; } else { ++Shots; LT = -0.6f; }
			}
			if (LookBackSpin && LT > -0.3f) { LookBackSpin = false; SetPreviewSpin(Owner->GetWorld(), -180.f); }
		}
		else if (St == 3)
		{
			St = 4;
			SetSetting(TEXT("Style"), Old[0]); SetSetting(TEXT("Outfit"), Old[1]); SetSetting(TEXT("Mark"), Old[2]); SetSetting(TEXT("Kind"), Old[3]); SetFac(Old[4]);
			UE_LOG(LogTemp, Display, TEXT("EyeLookTest: fine, scelte rimesse com'erano"));
			FGenericPlatformMisc::RequestExit(false);
		}
	}
	// PROVA (Claude di Manu) -EyeMenuNuova: la pagina NUOVA PARTITA in cima e in fondo (scorre?), poi esce
	// (Claude di Simo) prova: la pagina CONQUISTA, la foto, e si parte come col pulsante GIOCA DA SOLO
	static const bool bConqTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuConquista"));
	if (bConqTest && !bPause)
	{
		static int32 CN = 0;
		++CN;
		if (CN == 60) { ShowPage(EPage::War); ShowPage(EPage::Conquest); }
		if (CN == 200) { FScreenshotRequest::RequestScreenshot(TEXT("EyeFronte_menu"), true, false); }
		if (CN == 260) { if (UEyeSessions* S = Sessions()) { S->PlayConquestAlone(); } return; }
	}
	static const bool bNewTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuNuova"));
	if (bNewTest && !bPause)
	{
		static float NT = 0.f;
		const float Was = NT;
		NT += Dt;
		if (Was < 20.f && NT >= 20.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMenuNuova_su"), true, false); }
		if (Was < 21.f && NT >= 21.f && MainScroll.IsValid()) { MainScroll->ScrollToEnd(); UE_LOG(LogTemp, Display, TEXT("EyeMenuNuova: scorre fino a %.0f"), MainScroll->GetScrollOffsetOfEnd()); }
		if (Was < 23.f && NT >= 23.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMenuNuova_giu"), true, false); }
		if (Was < 25.f && NT >= 25.f) { FGenericPlatformMisc::RequestExit(false); }
	}
	// PROVA (Edward) -EyeMenuTest: foto del menu, poi il pulsante HANGAR
	static const bool bMenuTest = FParse::Param(FCommandLine::Get(), TEXT("EyeMenuTest"));
	if (bMenuTest && !bPause)
	{
		static float MT = 0.f;
		const float Was = MT;
		MT += Dt;
		if (Was < 30.f && MT >= 30.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMenu"), true, false); UE_LOG(LogTemp, Display, TEXT("EyeMenuTest: foto del menu, telecamera %d"), MenuCam.IsValid() ? 1 : 0); }
		if (Was < 32.f && MT >= 32.f)
		{
			const TWeakObjectPtr<AEyeTerraController> P2 = Owner;
			UE_LOG(LogTemp, Display, TEXT("EyeMenuTest: premo HANGAR"));
			Resume();
			if (P2.IsValid()) { OpenHangar(P2.Get()); }
			return;
		}
	}
	UEyeSessions* S = Sessions();
	if (Page == EPage::Find && S && (S->GetFound().Num() != ShownFound || S->IsSearching() != bShownSearching))
	{
		RebuildFound();
	}
}

FReply SEyeMenu::OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Key)
{
	if (PadPick >= 0)
	{
		const int32 B = EyePad::BtnOf(Key.GetKey());
		if (B >= 0) { EyePad::SwapButtons((EyePad::ECtx)(PadPick / 100), PadPick % 100, B); }
		if (B >= 0 || Key.GetKey() == EKeys::Escape) { PadPick = -1; ShowPage(EPage::Controls); return FReply::Handled(); }
	}
	return SCompoundWidget::OnPreviewKeyDown(Geometry, Key);
}

FReply SEyeMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key)
{
	if (Page == EPage::Controls && TabCount > 0 && !Key.IsRepeat())
	{
		const FKey K = Key.GetKey();
		const bool bNext = K == EKeys::E || K == EKeys::Gamepad_RightShoulder;
		if (bNext || K == EKeys::Q || K == EKeys::Gamepad_LeftShoulder)
		{
			ControlsTab = (ControlsTab + (bNext ? 1 : TabCount - 1)) % TabCount;
			ShowPage(EPage::Controls);
			return FReply::Handled();
		}
	}
	if (Key.GetKey() == EKeys::Escape || Key.GetKey() == EKeys::Gamepad_FaceButton_Right || Key.GetKey() == EKeys::Gamepad_Special_Right)
	{
		if (Page == EPage::Pause) { Resume(); }
		else if (bPause) { ShowPage(EPage::Pause); }
		else if (Page != EPage::Main) { ShowPage(Parent(Page)); }
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, Key);
}

// ----------------------------------------------------------------------
// NUOVA PARTITA: il personaggio (fazione qui sopra, vestito), la classe, l'editor della nave
// ----------------------------------------------------------------------
int32 SEyeMenu::GetSetting(const TCHAR* Key, int32 Default)
{
	int32 V = Default;
	if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), Key, V, GGameUserSettingsIni); }
	return V;
}

int32 SEyeMenu::GetGraphics()
{
	int32 Test = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("EyeGrafica="), Test)) { return FMath::Clamp(Test, 0, 2); }
	return FMath::Clamp(GetSetting(TEXT("Grafica"), 2), 0, 2);
}

void SEyeMenu::ApplyGraphics(int32 Level)
{
	// alta = com'era sempre stato. Media e bassa tolgono ombre, luce riflessa, fumo e risoluzione interna (la scheda video);
	// il mondo, i soldati e quanto si vede lontano restano uguali
	static int32 Applied = -1;
	Level = FMath::Clamp(Level, 0, 2);
	if (Level == Applied) { return; }
	Applied = Level;
	Scalability::FQualityLevels Q;
	Q.SetFromSingleQualityLevel(Level + 1);
	Q.SetViewDistanceQuality(3);
	Q.SetTextureQuality(Level == 0 ? 2 : 3);
	Q.ResolutionQuality = 100.f;   // la risoluzione la governa DynamicRes, qui sotto
	Scalability::SetQualityLevels(Q, true);
	auto Set = [](const TCHAR* Name, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Name)) { C->Set(V, ECVF_SetByCode); } };
	static const float MinP[3] = { 50.f, 66.f, 85.f }, MaxP[3] = { 67.f, 83.f, 100.f }, FogZ[3] = { 48.f, 64.f, 96.f }, ShadowBias[3] = { 1.f, 0.f, -1.f };
	Set(TEXT("r.DynamicRes.MinScreenPercentage"), MinP[Level]);
	Set(TEXT("r.DynamicRes.MaxScreenPercentage"), MaxP[Level]);
	Set(TEXT("r.VolumetricFog.GridSizeZ"), FogZ[Level]);
	Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), ShadowBias[Level]);
	// (Claude di Manu) l'ombra e' netta vicino a chi la fa e si sfuma lontano: piu' raggi, meno grana
	static const float Rays[3] = { 4.f, 8.f, 12.f }, Steps[3] = { 4.f, 5.f, 7.f };
	Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), Rays[Level]);
	Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), Steps[Level]);
	// (Claude di Manu) LUCE VERA: alta e media usano i raggi della scheda video (Lumen, MegaLights, ombre virtuali); la bassa resta
	// quella di prima, senza, cosi' chi ha il computer lento non perde niente
	const float Rays3 = Level >= 1 ? 1.f : 0.f;
	Set(TEXT("r.RayTracing.Enable"), Rays3);
	Set(TEXT("r.Lumen.HardwareRayTracing"), Rays3);
	Set(TEXT("r.MegaLights.EnableForProject"), Rays3);
	Set(TEXT("r.Shadow.Virtual.Enable"), Rays3);
	static const int32 Lamps[3] = { 8, 20, 36 };
	AEyeLamps::MaxLights = Lamps[Level];
	UE_LOG(LogTemp, Display, TEXT("EyeGrafica: livello %d, raggi %d, tutte le luci con l'ombra %d"), Level, int32(Rays3), AEyeLamps::AllShadows() ? 1 : 0);
}

void SEyeMenu::GetStartPowers(int32 Out[4])
{
	// all'inizio: Salto, Fulmine, Fiamma, Gelo (come AEyeSurvivor::Equipped)
	static const int32 Def[4] = { EyeItems::P_Blink, EyeItems::P_Bolt, EyeItems::P_Fire, EyeItems::P_Frost };
	uint32 Used = 0;
	for (int32 k = 0; k < 4; ++k)
	{
		int32 P = GetSetting(*FString::Printf(TEXT("StartPower%d"), k), Def[k]);
		if (P < 0 || P >= EyeItems::P_Num || (Used & (1u << P))) { P = -1; }
		Out[k] = P;
		if (P >= 0) { Used |= 1u << P; }
	}
	for (int32 k = 0; k < 4; ++k)   // un posto vuoto o doppio: il primo potere libero
	{
		if (Out[k] >= 0) { continue; }
		for (int32 P = 0; P < EyeItems::P_Num; ++P) { if (!(Used & (1u << P))) { Out[k] = P; Used |= 1u << P; break; } }
	}
}

void SEyeMenu::SetSetting(const TCHAR* Key, int32 Value)
{
	if (!GConfig) { return; }
	GConfig->SetInt(TEXT("EyeInTheSky"), Key, Value, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}


void SEyeMenu::AddFactionPicker()
{
	// la fazione: si sceglie prima di giocare (resta salvata); si nasce nella sua base
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(STextBlock).Text(LOCTEXT("FactionH", "LA TUA FAZIONE (SI NASCE NELLA SUA BASE; VEDI IL SEGNO SOLO DEI TUOI ALLEATI)")).Font(Font(20)).ColorAndOpacity(Dim)];
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 f = 0; f < EyeFaction::Count; ++f)
	{
		Row->AddSlot().AutoWidth().Padding(0, 0, 8, 0)
		[
			SNew(SButton)
			.ButtonColorAndOpacity_Lambda([this, f]() { UEyeSessions* S = Sessions(); return (S && S->GetFaction() == f) ? FLinearColor(0.35f, 0.08f, 0.05f, 0.95f) : FLinearColor(0.08f, 0.06f, 0.05f, 0.9f); })
			.ContentPadding(FMargin(12.f, 6.f))
			.OnClicked_Lambda([this, f]() { if (UEyeSessions* S = Sessions()) { S->SetFaction(f); } if (Page == EPage::NewGame || Page == EPage::Conquest || Page == EPage::JoinSetup) { ShowPage(Page); } return FReply::Handled(); })
			[
				SNew(STextBlock)
				.Text(FText::FromString(EyeFaction::Name(f)))
				.Font(Font(15))
				.ColorAndOpacity(FSlateColor(EyeFaction::Color(f)))
			]
		];
	}
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[Row];
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 18)
	[
		SNew(STextBlock)
		.AutoWrapText(true)
		.Text_Lambda([this]()
		{
			UEyeSessions* S = Sessions();
			const int32 F = S ? S->GetFaction() : 0;
			const TCHAR* Desc = F == EyeFaction::Fnord ? TEXT("I FNORD (VERDI): RAGNI DI CHITINA, TORRI D'OSSA, RAGNATELE. SALTO ALTISSIMO; CAMMINA CONTRO UN MURO PER ARRAMPICARTI.")
				: (F == EyeFaction::Faithful ? TEXT("I FEDELI (ORO): MARMO BIANCO E ORO, ANELLI D'OCCHI. TIENI SPAZIO IN ARIA PER FLUTTUARE, PIANO, VERSO L'ALTO.") : TEXT("I SEGUACI DELL'OCCHIO (ROSSI): CARNE E METALLO ROSSO, ALI NERE, L'OCCHIO SUL PETTO. SALTO LUNGO; TIENI SPAZIO IN ARIA PER PLANARE."));
			return FText::FromString(Desc);
		})
		.Font(Font(12, false)).ColorAndOpacity(Dim)
	];
}
void SEyeMenu::AddNewGameSetup()
{
	auto Pick = [](const FString& Label, TFunction<bool()> IsOn, TFunction<void()> OnClick, const FLinearColor& Col) -> TSharedRef<SWidget>
	{
		return SNew(SButton)
			.ButtonColorAndOpacity_Lambda([IsOn]() { return IsOn() ? FLinearColor(0.35f, 0.08f, 0.05f, 0.95f) : FLinearColor(0.08f, 0.06f, 0.05f, 0.9f); })
			.ContentPadding(FMargin(10.f, 5.f))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(12)).ColorAndOpacity(FSlateColor(Col))
			];
	};
	auto Small = [this](const FString& T, const FLinearColor& C, int32 Size)
	{
		Body->AddSlot().AutoHeight().Padding(0, 2, 0, 4)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(T)).Font(Font(Size, Size > 13)).ColorAndOpacity(C)];
	};

	AddLook();
	// I 4 POTERI INIZIALI (Claude di Simo): clicca un posto, poi il potere da metterci. Si vedono come sfere intorno al personaggio.
	Small(TEXT("I 4 POTERI INIZIALI, SOLO PER LA CAMPAGNA (TASTIERINO 1-4 E RUOTA CON Q; SI CAMBIANO ANCHE DOPO, TAB > POTERI)"), Dim, 15);
	{
		TSharedRef<SWrapBox> Slots = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f));
		for (int32 s = 0; s < 4; ++s)
		{
			Slots->AddSlot()
			[
				SNew(SButton)
				.ButtonColorAndOpacity_Lambda([this, s]() { return EditPowerSlot == s ? FLinearColor(0.55f, 0.5f, 0.45f, 0.95f) : FLinearColor(0.08f, 0.06f, 0.05f, 0.9f); })
				.ContentPadding(FMargin(12.f, 6.f))
				.OnClicked_Lambda([this, s]() { EditPowerSlot = s; return FReply::Handled(); })
				[
					SNew(STextBlock).Font(Font(13))
					.Text_Lambda([s]() { int32 P[4]; GetStartPowers(P); return FText::FromString(FString::Printf(TEXT("%d  %s"), s + 1, EyeItems::PowerName(P[s]))); })
					.ColorAndOpacity_Lambda([s]() { int32 P[4]; GetStartPowers(P); const FLinearColor C = EyeItems::PowerColor(P[s]); return FSlateColor(FLinearColor(C.R * 0.6f + 0.4f, C.G * 0.6f + 0.4f, C.B * 0.6f + 0.4f)); })
				]
			];
		}
		Body->AddSlot().AutoHeight()[Slots];
		TSharedRef<SWrapBox> Row = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(5.f, 5.f));
		for (int32 p = 0; p < EyeItems::P_Num; ++p)
		{
			const FLinearColor C = EyeItems::PowerColor(p);
			Row->AddSlot()[Pick(EyeItems::PowerName(p),
				[this, p]() { int32 P[4]; GetStartPowers(P); return P[FMath::Clamp(EditPowerSlot, 0, 3)] == p; },
				[this, p]()
				{
					// nel posto scelto; se era gia' in un altro posto, i due si scambiano
					int32 P[4]; GetStartPowers(P);
					const int32 S = FMath::Clamp(EditPowerSlot, 0, 3);
					for (int32 k = 0; k < 4; ++k) { if (k != S && P[k] == p) { P[k] = P[S]; } }
					P[S] = p;
					for (int32 k = 0; k < 4; ++k) { SetSetting(*FString::Printf(TEXT("StartPower%d"), k), P[k]); }
					EditPowerSlot = (S + 1) % 4;   // si passa al posto dopo
				},
				FLinearColor(C.R * 0.6f + 0.4f, C.G * 0.6f + 0.4f, C.B * 0.6f + 0.4f))];
		}
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[Row];
	}
	// LA NAVE: l'editor si apre appena entri in gioco
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		Pick(TEXT("APRI L'EDITOR DELLA NAVE ALL'INIZIO"), []() { return GetSetting(TEXT("StartEditor"), 1) != 0; }, []() { SetSetting(TEXT("StartEditor"), GetSetting(TEXT("StartEditor"), 1) != 0 ? 0 : 1); }, Ink)
	];
}

// ----------------------------------------------------------------------
// (Claude di Simo) L'ASPETTO DEL PERSONAGGIO. Ogni riga cambia un modello vero o un colore, per tutte e tre le fazioni.
// Righe: 0 testa, 1 spalle, 2 schiena, 3 vestito, 4 segno, 5 visore, 6 corporatura, 7 disegno, 8 finitura; poi i tre colori a caselle.
// ----------------------------------------------------------------------
namespace
{
	enum { L_Head, L_Shoulder, L_Back, L_Dress, L_Mark, L_Visor, L_Build, L_Pattern, L_Finish, L_ColorA, L_ColorB, L_Glow, L_Deco, L_Num };
	int32 StylePart(int32 Row)
	{
		switch (Row)
		{
		case L_Head: return FEyeStyle::Head;
		case L_Shoulder: return FEyeStyle::Pauldron;
		case L_Back: return FEyeStyle::Back;
		case L_Build: return FEyeStyle::Build;
		case L_Pattern: return FEyeStyle::Pattern;
		case L_Finish: return FEyeStyle::Finish;
		case L_ColorA: return FEyeStyle::ColorA;
		case L_ColorB: return FEyeStyle::ColorB;
		case L_Glow: return FEyeStyle::Glow;
		case L_Deco: return FEyeStyle::Deco;
		default: return -1;
		}
	}
}

int32 SEyeMenu::LookCount(int32 Row)
{
	const int32 P = StylePart(Row);
	// le decorazioni: solo quelle dei gradi gia' presi (la prova le guarda tutte)
	static const bool bAll = FParse::Param(FCommandLine::Get(), TEXT("EyeLookTest"));
	if (Row == L_Deco && !bAll) { return EyeFrontline::Rank() + 1; }
	return P >= 0 ? FEyeStyle::Count(P) : (Row == L_Dress ? EyeOutfits::Num : (Row == L_Mark ? EyeMarks::Num : 3));   // L_Visor: le tre classi della fazione (il visore non c'e' piu')
}

int32 SEyeMenu::LookGet(int32 Row)
{
	const int32 P = StylePart(Row);
	if (P >= 0) { return FMath::Min<int32>(FEyeStyle::Unpack((uint32)GetSetting(TEXT("Style"), 0)).V[P], LookCount(Row) - 1); }
	const int32 V = Row == L_Dress ? GetSetting(TEXT("Outfit"), 0) : (Row == L_Mark ? GetSetting(TEXT("Mark"), 0) : GetSetting(TEXT("Kind"), 0));
	return FMath::Clamp(V, 0, LookCount(Row) - 1);
}

void SEyeMenu::LookSet(int32 Row, int32 Value)
{
	const int32 N = LookCount(Row), V = ((Value % N) + N) % N, P = StylePart(Row);
	if (P >= 0)
	{
		FEyeStyle S = FEyeStyle::Unpack((uint32)GetSetting(TEXT("Style"), 0));
		S.V[P] = (uint8)V;
		SetSetting(TEXT("Style"), (int32)S.Pack());
	}
	else { SetSetting(Row == L_Dress ? TEXT("Outfit") : (Row == L_Mark ? TEXT("Mark") : TEXT("Kind")), V); }
}

const TCHAR* SEyeMenu::LookTitle(int32 Row)
{
	const int32 P = StylePart(Row);
	return P >= 0 ? FEyeStyle::Title(P) : (Row == L_Dress ? TEXT("VESTITO") : (Row == L_Mark ? TEXT("SEGNO DELLA FAZIONE") : TEXT("CLASSE")));
}

const TCHAR* SEyeMenu::LookName(int32 Row)
{
	const int32 P = StylePart(Row), V = LookGet(Row), Fac = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, (int32)EyeFaction::Count - 1);
	if (P >= 0) { return FEyeStyle::Name(P, V, Fac); }
	return Row == L_Dress ? EyeOutfits::Get(V).Name : (Row == L_Mark ? EyeMarks::Name(Fac, V) : FEyeAvatar::KindName(Fac, V + 1));
}

void SEyeMenu::ApplyLookInGame()
{
	if (!bPause || !Owner.IsValid()) { return; }
	if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(Owner->GetPawn())) { Me->ReloadLook(); }
}

void SEyeMenu::SetPreviewSpin(UWorld* W, float Add)
{
	if (AEyeCharPreview* CP = W ? AEyeCharPreview::Find(W) : nullptr) { CP->Spin = FMath::Fmod(CP->Spin + Add, 360.f); }
}

void SEyeMenu::AddLook()
{
	auto Mini = [](const FText& T, TFunction<void()> OnClick, float W) -> TSharedRef<SWidget>
	{
		return SNew(SBox).WidthOverride(W)
		[
			// la scritta sta sopra il pulsante, non dentro: i margini del pulsante tagliavano le frecce
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SButton).ButtonColorAndOpacity(FLinearColor(0.16f, 0.13f, 0.12f, 0.95f)).OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0.f, 3.f)[SNew(STextBlock).Text(T).Font(Font(13)).ColorAndOpacity(Ink).Visibility(EVisibility::HitTestInvisible)]
		];
	};
	// le azioni veloci
	TSharedRef<SHorizontalBox> Top = SNew(SHorizontalBox);
	Top->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Mini(LOCTEXT("LkRnd", "A CASO"), [this]()
	{
		FEyeStyle Rnd = FEyeStyle::Random();
		Rnd.V[FEyeStyle::Deco] = (uint8)LookGet(L_Deco);   // la decorazione resta quella scelta
		SetSetting(TEXT("Style"), (int32)Rnd.Pack());
		SetSetting(TEXT("Outfit"), FMath::RandRange(0, EyeOutfits::Num - 1));
		SetSetting(TEXT("Mark"), FMath::RandRange(0, EyeMarks::Num - 1));
		SetSetting(TEXT("Kind"), FMath::RandRange(0, 2));
		ApplyLookInGame();
	}, 110.f)];
	Top->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Mini(LOCTEXT("LkZero", "TOGLI TUTTO"), [this]()
	{
		SetSetting(TEXT("Style"), 0); SetSetting(TEXT("Outfit"), 0); SetSetting(TEXT("Mark"), 0);
		ApplyLookInGame();
	}, 140.f)];
	Top->AddSlot().AutoWidth().Padding(0, 0, 8, 0)[Mini(LOCTEXT("LkSpin", "GIRA"), [this]() { SetPreviewSpin(Owner.IsValid() ? Owner->GetWorld() : nullptr, 60.f); }, 100.f)];
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Top];

	// (Claude di Simo) per prima la classe; teste, spalle, vestiti e segni erano fatti per i corpi vecchi: le classi hanno il loro modello
	static const int32 Rows[] = { L_Visor, L_Build, L_Pattern, L_Finish };
	for (const int32 R : Rows)
	{
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 3)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(200.f)[SNew(STextBlock).Text(FText::FromString(LookTitle(R))).Font(Font(13)).ColorAndOpacity(Dim)]]
			+ SHorizontalBox::Slot().AutoWidth()[Mini(LOCTEXT("LkPrev", "<"), [this, R]() { LookSet(R, LookGet(R) - 1); ApplyLookInGame(); }, 34.f)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(300.f).HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Ink)
					.Text_Lambda([R]() { return FText::FromString(FString::Printf(TEXT("%s   %d/%d"), LookName(R), LookGet(R) + 1, LookCount(R))); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()[Mini(LOCTEXT("LkNext", ">"), [this, R]() { LookSet(R, LookGet(R) + 1); ApplyLookInGame(); }, 34.f)]
		];
		if (R != L_Visor) { continue; }
		// (Claude di Simo) che cosa sa fare la classe scelta
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SNew(STextBlock).AutoWrapText(true).Font(Font(12, false)).ColorAndOpacity(Ink)
			.Text_Lambda([]()
			{
				const int32 Fc = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2), Kd = FMath::Clamp(LookGet(L_Visor) + 1, 1, 3);
				FString Arms;
				for (int32 i = 0; i < 3; ++i) { if (const EyeFactionShot::FAttack* A = EyeFactionShot::Get(Fc, i, Kd)) { Arms += (i ? TEXT("  -  ") : TEXT("")) + FString(A->Name); } }
				const FEyeClassWork::FInfo& Ab = FEyeClassWork::Get(Fc, Kd);
				const FEyeClassWork::FInfo& Gf = FEyeClassWork::Gift(Fc, Kd);
				return FText::FromString(FString::Printf(TEXT("ARMI: %s\nABILITA' (Q) %s: %s\nDOTE %s: %s"), *Arms, Ab.Name, Ab.Desc, Gf.Name, Gf.Desc));
			})
		];
	}
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		SNew(STextBlock).AutoWrapText(true).Font(Font(11, false)).ColorAndOpacity(Dim)
		.Text_Lambda([]()
		{
			const int32 Rk = EyeFrontline::Rank();
			return FText::FromString(Rk >= 8 ? FString(TEXT("SEI GENERALE: HAI TUTTE LE DECORAZIONI.")) : FString::Printf(TEXT("SEI %s, %d ONORE. LA PROSSIMA DECORAZIONE, %s, A %d ONORE (SI GUADAGNA NELLA CONQUISTA)."),
				EyeFrontline::RankName(), EyeFrontline::Honor(), FEyeStyle::Name(FEyeStyle::Deco, Rk + 1, 0), EyeFrontline::RankAt(Rk + 1)));
		})
	];
	for (int32 R = L_ColorA; R < L_Deco; ++R)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 c = 0; c < LookCount(R); ++c)
		{
			const FLinearColor Col = c == 0 ? FLinearColor(0.02f, 0.02f, 0.025f) : FEyeStyle::Swatch(c);
			Row->AddSlot().AutoWidth().Padding(0, 0, 3, 0)
			[
				// la cornice bianca dice quale e' scelta
				SNew(SBorder).Padding(2.f).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([R, c]() { return LookGet(R) == c ? FLinearColor::White : FLinearColor(0.f, 0.f, 0.f, 0.f); })
				[
					SNew(SBorder).Padding(0.f).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Col)
					[
						SNew(SBox).WidthOverride(30.f).HeightOverride(24.f)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[SNew(SButton).ButtonColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.f)).OnClicked_Lambda([this, R, c]() { LookSet(R, c); ApplyLookInGame(); return FReply::Handled(); })]
							+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Text(c == 0 ? LOCTEXT("LkNone", "X") : FText::GetEmpty()).Font(Font(11)).ColorAndOpacity(Dim).Visibility(EVisibility::HitTestInvisible)]
						]
					]
				]
			];
		}
		Body->AddSlot().AutoHeight().Padding(0, 4, 0, 2)
		[
			SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Dim)
			.Text_Lambda([R]() { return FText::FromString(FString::Printf(TEXT("%s:  %s"), LookTitle(R), LookName(R))); })
		];
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[Row];
	}
	Body->AddSlot().AutoHeight().Padding(0, 4, 0, 12)
	[
		SNew(STextBlock).AutoWrapText(true).Font(Font(11, false)).ColorAndOpacity(Dim)
		.Text(LOCTEXT("LkNote", "E' SOLO ESTETICA (IL VESTITO DA' ANCHE UN PO' DI PROTEZIONE O VELOCITA'). GLI ALTRI GIOCATORI TI VEDONO COSI'."))
	];
}

// (Claude di Simo) il disegno del controller nella scheda CONTROLLER
namespace
{
	class SPadDrawing : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPadDrawing) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&) {}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(420.f, 220.f); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FLinearColor Edge(0.38f, 1.f, 0.91f), Soft(0.55f, 0.62f, 0.62f);
			auto Line = [&](const TArray<FVector2D>& P, const FLinearColor& C, float W) { FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), P, ESlateDrawEffect::None, C, true, W); };
			auto Ring = [&](float X, float Y, float R, const FLinearColor& C) { TArray<FVector2D> P; for (int32 i = 0; i <= 24; ++i) { const float A = i * 2.f * PI / 24.f; P.Add(FVector2D(X + R * FMath::Cos(A), Y + R * FMath::Sin(A))); } Line(P, C, 2.f); };
			auto Txt = [&](const TCHAR* S, float X, float Y) { FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(FVector2D(80.f, 20.f), FSlateLayoutTransform(FVector2D(X, Y))), FString(S), FCoreStyle::GetDefaultFontStyle("Bold", 10), ESlateDrawEffect::None, FLinearColor::White); };
			Line({ { 120, 45 }, { 300, 45 }, { 345, 60 }, { 385, 150 }, { 385, 190 }, { 365, 205 }, { 340, 195 }, { 290, 150 }, { 130, 150 }, { 80, 195 }, { 55, 205 }, { 35, 190 }, { 35, 150 }, { 75, 60 }, { 120, 45 } }, Edge, 2.5f);
			Line({ { 85, 40 }, { 92, 28 }, { 150, 28 }, { 155, 40 } }, Edge, 2.f); Line({ { 265, 40 }, { 270, 28 }, { 328, 28 }, { 335, 40 } }, Edge, 2.f);
			Line({ { 100, 22 }, { 104, 6 }, { 138, 6 }, { 142, 22 } }, Edge, 2.f); Line({ { 278, 22 }, { 282, 6 }, { 316, 6 }, { 320, 22 } }, Edge, 2.f);
			Ring(120, 85, 20, Edge); Ring(255, 125, 20, Edge); Ring(180, 85, 6, Soft); Ring(240, 85, 6, Soft);
			Ring(310, 105, 10, Edge); Ring(332, 85, 10, Edge); Ring(288, 85, 10, Edge); Ring(310, 65, 10, Edge);
			Line({ { 158, 108 }, { 172, 108 }, { 172, 118 }, { 182, 118 }, { 182, 130 }, { 172, 130 }, { 172, 140 }, { 158, 140 }, { 158, 130 }, { 148, 130 }, { 148, 118 }, { 158, 118 }, { 158, 108 } }, Edge, 2.f);
			Txt(TEXT("LT"), 113, 6); Txt(TEXT("RT"), 291, 6); Txt(TEXT("LB"), 113, 27); Txt(TEXT("RB"), 291, 27);
			Txt(TEXT("A"), 305.5f, 97); Txt(TEXT("B"), 328, 77); Txt(TEXT("X"), 284, 77); Txt(TEXT("Y"), 306, 57);
			Txt(TEXT("VIEW"), 164, 62); Txt(TEXT("START"), 222, 62);
			return Layer + 1;
		}
	};
}

void SEyeMenu::AddControls()
{
	// I COMANDI: a schede, ogni tasto disegnato come un tasto vero; l'ultima scheda sono le impostazioni di volo
	struct FKeyRow { const TCHAR* Key; const TCHAR* Desc; };
	static const TCHAR* Tabs[] = { TEXT("A PIEDI"), TEXT("COMBATTIMENTO"), TEXT("POTERI"), TEXT("SULLA NAVE"), TEXT("GUIDA"), TEXT("VEICOLI"), TEXT("SPAZIO"), TEXT("HANGAR E ABBORDAGGI"), TEXT("EDITOR"), TEXT("COSA SUCCEDE SE..."), TEXT("GUERRA"), TEXT("IMPOSTAZIONI"), TEXT("CONTROLLER") };
	TabCount = static_cast<int32>(UE_ARRAY_COUNT(Tabs));
	ControlsTab = FMath::Clamp(ControlsTab, 0, TabCount - 1);
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
	[
		SNew(STextBlock).Text(FText::FromString(FString::Printf(
			TEXT("COMANDI    %02d / %02d      %s          Q / E   o   LB / RB    Cambia scheda"),
			ControlsTab + 1, TabCount, Tabs[ControlsTab]))).AutoWrapText(true).Font(Font(14)).ColorAndOpacity(Ink)
	];
	// una riga sotto le schede: a cosa serve la scheda
	static const TCHAR* Intros[] = {
		TEXT("Combatti, conquista e costruisci: ogni territorio preso rende piu' forte la tua fazione."),
		TEXT("Ogni fazione ha armi sue. Il mirino e' pulito: le armi sono fatte per non coprire la vista."),
		TEXT("La mano prende il posto dell'arma, cambia forma e colore col potere, e lo lancia col tasto destro."),
		TEXT("Dall'hangar alla plancia, tutto su un piano. Avvicinati alle postazioni e premi F."),
		TEXT("Si mira con la nave. Vale per la nave-casa e per la tua navetta."),
		TEXT("Tieni T a piedi: la RUOTA DEI VEICOLI chiama il mezzo che vuoi. F per salire. In ogni veicolo V cambia fra prima e terza persona, e il gioco ricorda la scelta."),
		TEXT("Sopra i 2,5 km sei in orbita: il pianeta diventa una sfera e ci puoi volare intorno. Guarda lo SCANNER 3D in alto a destra."),
		TEXT("La navetta nell'hangar, l'atterraggio sugli incrociatori e gli abbordaggi."),
		TEXT("Si apre vicino alla nave posata (N). Metti blocchi, corazza, armi e propulsori dove vuoi."),
		TEXT("Le regole del mondo, in breve: cosa succede nelle situazioni importanti."),
		TEXT("La guerra fra le tre fazioni: citta', caserme con gli scudi, generali con le navi, gundam. Il tuo posto e' fra i soldati della tua fazione."),
		TEXT("Come risponde la nave in volo. Le scelte restano salvate."),
		TEXT("Scegli una delle tre configurazioni e regola tutto. Per spostare un comando clicca la sua riga e poi premi sul controller il pulsante con cui scambiarlo."),
	};
	static_assert(UE_ARRAY_COUNT(Intros) == UE_ARRAY_COUNT(Tabs), "una riga di spiegazione per scheda");
	static const FKeyRow Foot[] = {
		{ TEXT("W A S D"), TEXT("muoversi") }, { TEXT("SPAZIO"), TEXT("salto") }, { TEXT("SPAZIO in aria"), TEXT("la tua fazione: Seguaci jetpack e planata, Fedeli volo lento verso l'alto, Fnord vela di seta per planare lontano; i Fnord si arrampicano camminando contro un muro") }, { TEXT("SPAZIO due volte (Fnord)"), TEXT("diventi uno SCIAME: voli dove guardi, passi dai buchi, i proiettili fanno poco ma le esplosioni ti disperdono; attraversa i nemici per morderli. Due volte ancora e ti ricomponi") }, { TEXT("SPAZIO in acqua"), TEXT("tienilo premuto per nuotare verso l'alto") }, { TEXT("SHIFT"), TEXT("corsa") }, { TEXT("CTRL  /  C"), TEXT("accucciarsi (correndo: scivolata)") },
		{ TEXT("F"), TEXT("usa: porte, casse, sedili, botola, armeria, timone...") },
		{ TEXT("V"), TEXT("prima / terza persona: a piedi e in ogni veicolo, gundam, colosso e nave") },
		{ TEXT("tieni ALT"), TEXT("ti guardi intorno senza girarti") }, { TEXT("tieni ALT GR"), TEXT("mostra in basso i tasti utili in quel momento, a piedi e in ogni veicolo") },
		{ TEXT("H"), TEXT("siringa: +60 vita. Se perdi una parte del corpo sanguini: i Seguaci prendono i circuiti dai nemici abbattuti, i Fedeli stanno fermi 10 secondi, i Fnord mangiano i nemici, vivi o morti (E tenuto)") }, { TEXT("L"), TEXT("torcia") }, { TEXT("TAB  /  I"), TEXT("menu del compagno: zaino, poteri, arsenale...") },
		{ TEXT("O"), TEXT("telefono: segna dove andare (obiettivo, zaino perso, amici)") },
		{ TEXT("M"), TEXT("MAPPA 3D del pianeta: si sblocca la prima volta che entri nella sua atmosfera") },
		{ TEXT("F6"), TEXT("MINIMAPPA 3D: normale, grande, spenta. Occhio = Seguaci, aureola = Fedeli, insetto = Fnord, teschio = uomini teschio, artigli = mostri; l'asta dice quanto stanno in alto o sottoterra") },
		{ TEXT("nella mappa"), TEXT("trascina o A D W S = gira il globo,  rotella = zoom,  Q / E = gli altri pianeti,  clic = metti il puntino,  destro = toglilo") },
		{ TEXT("nella mappa (Conquista)"), TEXT("IL VIAGGIO DELLA TUA FAZIONE verso il pianeta scelto: INVIO da soli, BACKSPACE con la squadra (chi ti sta vicino parte con te). In discesa W A S D sceglie dove cadere") },
		{ TEXT("I VIAGGI"), TEXT("Seguaci caccia e anello di salto, treno orbitale; Fedeli ali e aureola, cattedrale volante; Fnord uovo dall'alveare, verme stellare") },
		{ TEXT("B"), TEXT("costruisci: il clic piazza e l'arma non spara (tasto destro, 1-8 o B per riprenderla)") }, { TEXT("K"), TEXT("nella campagna chiama la TUA nave: si teletrasporta sopra di te e atterra accanto") },
		{ TEXT("tieni K 3 secondi"), TEXT("RICHIAMO: torni alla capitale della tua fazione") },
		{ TEXT("N"), TEXT("editor della nave (vicino alla nave posata)") }, { TEXT("Z"), TEXT("MODALITA' FOTO: telecamera libera, filtri, sfondo sfocato; da soli il mondo si ferma") },
		{ TEXT("nella MODALITA' FOTO"), TEXT("CLIC / INVIO scatta, ROTELLA zoom, Q / E inclina, F filtro, B sfondo, C nasconde te, H nasconde le scritte, R da capo, O apre la cartella") },
		{ TEXT("F8  /  F9"), TEXT("cambia filtro  /  cambia stile dei cubetti (levigato, ruvido, piatto)") }, { TEXT("F10"), TEXT("lista degli amici") },
		{ TEXT("ESC"), TEXT("pausa (qui trovi sempre questi comandi)") },
	};
	static const FKeyRow Fight[] = {
		{ TEXT("MOUSE SINISTRO"), TEXT("attacca: i SEGUACI sparano, i FEDELI lanciano magie dalle mani, gli FNORD sputano acido o usano le falci") }, { TEXT("MOUSE DESTRO"), TEXT("mira (il cecchino guarda nel mirino)") }, { TEXT("R"), TEXT("ricarica") },
		{ TEXT("1 - 8  /  ROTELLA"), TEXT("campagna: cambia arma, magia o sputo") },
		{ TEXT("tieni T"), TEXT("RUOTA DEI VEICOLI: chiama uno dei 7 mezzi della tua fazione (barche e sottomarini vicino all'acqua); uno alla volta, ogni 20 secondi") },
		{ TEXT("FEDELI (campagna)"), TEXT("la luce buca i muri (il 5 fino a 12 m) e colpisce chi c'e' dietro; il 4 sono le mani sacre") },
		{ TEXT("FNORD (campagna)"), TEXT("il 4 sono le falci; l'acido cade ad arco e lascia pozze che bruciano e mangiano i blocchi") },
		 { TEXT("tieni CLIC CENTRALE  /  Y"), TEXT("ruota delle armi: scegli col mouse e lascia; dentro la ruota clic SINISTRO / DESTRO cambia modello della stessa famiglia") },
		{ TEXT("G"), TEXT("granata") }, { TEXT("E"), TEXT("pugni e calci di fila; su un nemico ferito, a terra o di spalle: ESECUZIONE. TIENI PREMUTO: la FATALITY del tuo personaggio (anche tasto laterale del mouse)") }, { TEXT("Q"), TEXT("nella campagna: la mano dei POTERI al posto dell'arma (scheda POTERI)") },
		{ TEXT("Q"), TEXT("nella GUERRA ETERNA: l'ABILITA' della tua classe (la classe si sceglie nel personaggio). La dote lavora da sola") },
		{ TEXT("P"), TEXT("la stessa abilita' nella campagna, dove Q sono i poteri") },
		{ TEXT("1 - 3  /  ROTELLA"), TEXT("guerra eterna: le TRE ARMI della classe. I Seguaci girano il tamburo nel braccio destro") },
		{ TEXT("IL FONDITORE"), TEXT("Maglio (sfonda i muri), Rivettatrice, Colata: getto di metallo, MIRANDO diventa un muro. Dote RATTOPPO: rompendo ti ripari. Abilita' TORRETTA per 45 secondi") },
		{ TEXT("L'ARTIGLIERE"), TEXT("Obice, Rotante (deve scaldarsi), Contraccolpo che butta via tutti. Dote PIANTATO: da fermo +20% danni e nessuno ti sposta. Abilita' BOMBARDAMENTO") },
		{ TEXT("IL FALCONIERE"), TEXT("Impulso da lontano, Artiglio a razzo che torna, Fascio: ripara gli amici e brucia i nemici. Dote OCCHIO DEL FALCO: chi colpisci prende +35% da tutta la squadra. Abilita' FALCO DA CACCIA") },
		{ TEXT("IL GIUDICE"), TEXT("Lancia che trapassa i muri e torna, Bilancia, Catene che fermano 2 secondi. Dote OCCHIO PER OCCHIO: chi ti ferisce prende meta' del danno. Abilita' PIOGGIA DI SPADE") },
		{ TEXT("L'ARCANGELO"), TEXT("sempre in volo, resta lontano. Piume lama, Aureola tagliente che torna, Stella cadente. Dote VENTO SACRO: colpendo in volo ricarichi le ali. Abilita' COLONNA DI SOLE: segue dove guardi") },
		{ TEXT("IL CANTORE"), TEXT("Voce che passa i muri, Campana che rimbalza, Organo a cinque note. Dote A TEMPO: spara quando il CERCHIO D'ORO si chiude sul mirino, +25% danni e guarisci. Abilita' CORO: 6 secondi, a tempo guarisci il doppio") },
		{ TEXT("LA REGINA"), TEXT("Falci reali in cerchio, Larve che rincorrono, Seta che blocca i nemici o ti tira ai muri. Dote COVATA: da ogni ucciso nasce una larva amica. Abilita' UOVO DI SOLDATI") },
		{ TEXT("LA VEDOVA"), TEXT("Doppie falci, Filo tagliente fra due punti, Dardo velenoso. Dote AGGUATO: il primo colpo di spalle o da invisibile vale sei volte. Abilita' MIMETISMO per 9 secondi") },
		{ TEXT("IL PARASSITA"), TEXT("Falce uncinata che succhia vita, Bava acida, Zecche. Dote SI NUTRE: il danno che fai ti cura e fa ricrescere gli arti. Abilita' PARASSITA: entri in un nemico e combatte per te 20 secondi") },
		{ TEXT("U"), TEXT("chiama / manda via il compagno di fazione") }, { TEXT("V"), TEXT("terza / prima persona") },
		{ TEXT("J"), TEXT("solo Fnord, IL FILO DI SETA: fino a 80 m, anche su nemici e veicoli; CTRL dondola, SPAZIO si stacca") },
		{ TEXT("L'IMPATTO"), TEXT("ogni colpo spinge a modo suo: pompa, cecchino ed esplosioni scaraventano via, sulle lune ancora piu' lontano") },
		{ TEXT("SEGNALINI"), TEXT("vedi solo quelli degli alleati della tua fazione") },
	};
	static const FKeyRow Pow[] = {
		{ TEXT("SOLO CAMPAGNA"), TEXT("i poteri ci sono solo nella campagna: nella guerra eterna si usa l'abilita' della classe (Q)") },
		{ TEXT("Q (un tocco)"), TEXT("alzi la mano del potere al posto dell'arma; un altro tocco e torna l'arma") },
		{ TEXT("tieni Q"), TEXT("RUOTA DEI POTERI: i 4 equipaggiati, muovi il mouse sul potere e lascia Q") },
		{ TEXT("MOUSE DESTRO"), TEXT("LANCIA il potere (il SINISTRO riprende l'arma e spara)") },
		{ TEXT("ROTELLA  /  T (un tocco)"), TEXT("con la mano alzata: il potere dopo") },
		{ TEXT("TASTIERINO 1 - 4"), TEXT("uno dei 4 POTERI EQUIPAGGIATI subito in mano (li scegli col Tab, scheda POTERI)") }, { TEXT("1 - 8  /  RUOTA ARMI"), TEXT("riprendi un'arma") },
		{ TEXT("L'OCCHIO"), TEXT("vedi i vivi attraverso i muri") }, { TEXT("SALTO DI LUCE"), TEXT("ti lanci dove guardi") },
		{ TEXT("FERMO TEMPO"), TEXT("i nemici rallentano, tu no") }, { TEXT("HACKING MENTALE"), TEXT("chi guardi combatte per te") },
		{ TEXT("FULMINE"), TEXT("una scarica che salta fino a 3 nemici e li stordisce") }, { TEXT("FIAMMA"), TEXT("una palla di fuoco: esplode e rompe i blocchi") },
		{ TEXT("TELECINESI"), TEXT("un'onda che scaglia via chi hai davanti") }, { TEXT("SCIAME"), TEXT("insetti che divorano un nemico e passano al prossimo") },
		{ TEXT("GELO"), TEXT("un soffio di ghiaccio a cono: chi prende resta quasi fermo") }, { TEXT("VORTICE"), TEXT("un buco viola che risucchia i nemici e poi esplode") },
		{ TEXT("SCUDO"), TEXT("una bolla che ferma quasi tutti i colpi per qualche secondo") }, { TEXT("SANGUISUGA"), TEXT("un filo rosso: la vita del nemico passa a te") },
		{ TEXT("COMBO  GELO + TELECINESI"), TEXT("FRANTUMATO: il nemico congelato va in pezzi (anche col FULMINE)") }, { TEXT("COMBO  GELO + FIAMMA"), TEXT("SCIOLTO: il ghiaccio esplode in vapore bollente") },
		{ TEXT("COMBO  VORTICE + FULMINE"), TEXT("TEMPESTA: la scarica colpisce tutti quelli risucchiati") }, { TEXT("COMBO  VORTICE + FIAMMA"), TEXT("TORNADO DI FUOCO: il vortice brucia ed esplode molto piu' forte") },
		{ TEXT("COMBO  SCIAME + FIAMMA"), TEXT("SCIAME IN FIAMME: gli insetti bruciano e il fuoco salta ai vicini") }, { TEXT("OGNI COMBO"), TEXT("+15 energia e un attimo di rallentatore") },
		{ TEXT("ENERGIA"), TEXT("una barra sola per tutti i poteri: ognuno ne consuma un po', risale da sola e con ogni uccisione") }, { TEXT("LA MANO"), TEXT("brilla quando hai energia per il potere in mano, si spegne quando non basta") },
		{ TEXT("RANGHI"), TEXT("ogni potere cresce usandolo: piu' nemici colpisci, prima sale. Rango I, II, III: piu' forte e costa meno") }, { TEXT("RANGO III"), TEXT("un effetto in piu' per ogni potere: lo leggi nella ruota (tieni Q) sotto il potere scelto") },
	};
	static const FKeyRow Ship[] = {
		{ TEXT("F in plancia"), TEXT("prendi il timone o consulta la carta stellare") }, { TEXT("F ai cannoni"), TEXT("spari a mano dai fianchi") },
		{ TEXT("F in hangar"), TEXT("parti con la navetta personale") }, { TEXT("U in navetta"), TEXT("rientri da solo nell'hangar (entro 150 m dalla nave-casa)") },
		{ TEXT("ARMERIA"), TEXT("a sinistra dopo l'hangar, cambia le armi") }, { TEXT("MENSA"), TEXT("a destra, un rancio caldo ti rimette in forze") },
		{ TEXT("ALLOGGI"), TEXT("riposa sulla branda o cambia aspetto al guardaroba") },
		{ TEXT("P"), TEXT("pilota automatico") }, { TEXT("L"), TEXT("atterra (la nave si raddrizza e scende dritta)") }, { TEXT("V"), TEXT("terza / prima persona") },
		{ TEXT("F di nuovo"), TEXT("ti alzi dal timone: resti a bordo e la nave resta sospesa") },
	};
	static const FKeyRow Fly[] = {
		{ TEXT("MOUSE"), TEXT("la PRUA: la nave gira dove muovi il mouse, la camera e i cannoni di prua la seguono") },
		{ TEXT("tieni ALT"), TEXT("sguardo libero: ti guardi intorno senza girare la nave (K lo tiene acceso o lo spegne)") },
		{ TEXT("W"), TEXT("spinta avanti") }, { TEXT("S"), TEXT("frena, poi va indietro") },
		{ TEXT("A / D"), TEXT("rollio e virata (oppure di lato: scheda IMPOSTAZIONI)") }, { TEXT("FRECCE SU / GIU'"), TEXT("prua su e giu' senza mouse") },
		{ TEXT("SPAZIO  /  CTRL"), TEXT("sali  /  scendi") }, { TEXT("SHIFT"), TEXT("postbruciatore (consuma l'energia stellare)") },
		{ TEXT("X"), TEXT("freno d'emergenza: si ferma di colpo a qualsiasi velocita'") }, { TEXT("nessun tasto"), TEXT("la nave resta sospesa in aria (cambiabile)") },
		{ TEXT("J"), TEXT("ipervelocita' (in orbita 3 km/s)  -  tieni J guardando un pianeta: viaggio (30 energia). X lo annulla") },
		{ TEXT("MOUSE SINISTRO"), TEXT("cannoni di prua, o le armi montate nell'editor: mira il ROMBO rosso davanti al nemico (AGGANCIATO)") }, { TEXT("Q  /  E"), TEXT("bordate a sinistra / destra (nello spazio)") },
		{ TEXT("B"), TEXT("BATTAGLIE: l'elenco delle citta' dove si combatte, scegli e ci salti (INVIO = la prima)") },
		{ TEXT("LA SAGOMA"), TEXT("in basso a sinistra: scafo, scudo (l'anello), energia e velocita'. L'arma che spara si accende; a destra armi e ricarica") },
		{ TEXT("P  /  L  /  V"), TEXT("pilota automatico  /  atterra  /  terza o prima persona") },
	};
	static const FKeyRow Ride[] = {
		{ TEXT("tieni T"), TEXT("LA RUOTA: scegli uno dei 7 mezzi della tua fazione col mouse e lascia. Arriva accanto a te; quello di prima va via se e' vuoto. Un'altra chiamata dopo 20 secondi") },
		{ TEXT("F"), TEXT("sali  /  scendi. Se c'e' gia' chi guida sali come passeggero. Ci sale solo chi e' della stessa fazione") }, { TEXT("V"), TEXT("prima  /  terza persona, in ogni veicolo e anche da passeggero") },
		{ TEXT("LA SAGOMA"), TEXT("in basso a sinistra: che veicolo e', dove e' rotto (rosso), quanta corazza resta. L'arma che spara si accende") },
		{ TEXT("LE ARMI"), TEXT("in basso a destra: il tasto di ognuna e la barra della ricarica") },
		{ TEXT("VELOCE"), TEXT("LA MOLA, LA LAPIDE, LA BLATTA: W / S gas e freno, A / D sterza, SPAZIO freno a mano, SHIFT spinge, CLIC spara; un amico siede dietro") },
		{ TEXT("CORAZZATO"), TEXT("IL TRENO TALPA, L'ALTARE IN CAMMINO, IL MILLEPIEDI: W / S avanti e indietro, A / D gira, il MOUSE mira, CLIC il cannone. Con un amico a bordo il cannone e' suo") },
		{ TEXT("GUNDAM"), TEXT("W / S cammina, A / D gira, tieni CLIC cannone del braccio, SPAZIO salto a reazione") },
		{ TEXT("ASSALTO AEREO"), TEXT("IL TRITACARNE, IL TRONO ALATO, LA LIBELLULA: SPAZIO / CTRL su e giu', W / S vola, A / D gira, SHIFT spinge, CLIC prima arma, DESTRO seconda. Si scende a terra") },
		{ TEXT("FORTEZZA VOLANTE"), TEXT("LA FONDERIA VOLANTE, LA BASILICA CELESTE, LA REGINA VOLANTE: come l'assalto aereo ma enorme; quattro posti, DESTRO lascia la salva") },
		{ TEXT("BARCA"), TEXT("LO SQUALO SEGA, LA MANO, IL PATTINATORE: W / S e A / D, SHIFT spinge, SPAZIO frena, CLIC prima arma, DESTRO bombe di profondita' da poppa") },
		{ TEXT("NAVE DA GUERRA"), TEXT("LA BALENIERA, L'ARCA DALLE CENTO MANI, IL GRANCHIO NIDO: come la barca, con quattro posti; CLIC prua, DESTRO la salva. Il Granchio cammina anche sulla spiaggia") },
		{ TEXT("SOTTOMARINO"), TEXT("IL PALOMBARO, LA MANTA DI VETRATE, L'ABISSALE: SPAZIO sale, CTRL scende, W / S e A / D, CLIC siluri, DESTRO siluro che insegue. Con un amico a bordo i siluri sono suoi") },
		{ TEXT("COLOSSO"), TEXT("F vicino ai piedi per salire in testa: W / S cammina, A / D gira, tieni CLIC l'arma") },
		{ TEXT("INCROCIATORE"), TEXT("in plancia: W / S velocita', A / D rotta, SPAZIO / CTRL quota, CLIC bordata dove guardi. A terra diventa un carro armato immenso") },
		{ TEXT("PASSEGGERO"), TEXT("CLIC: ti sporgi e spari con la tua arma (nel carro usi il cannone), F scendi") },
		{ TEXT("NAVE E NAVETTA"), TEXT("i loro tasti sono nella scheda GUIDA") },
	};
	static const FKeyRow Space[] = {
		{ TEXT("SCANNER 3D"), TEXT("in alto a destra: l'ellisse e' il piano della nave, ogni punto sta dove si trova davvero; l'asta dice se e' sopra o sotto di te") },
		{ TEXT("COLORI"), TEXT("rosso nemici, verde alleati, arancio pericoli, turchese obiettivi, blu i pianeti (sul bordo, con la distanza sotto)") },
		{ TEXT("METEORITI"), TEXT("si spaccano quando ci vai contro o gli spari: lo scafo si graffia appena") },
		{ TEXT("PATTUGLIE"), TEXT("le navi delle fazioni nemiche ti cacciano: Q / E le bordate, mouse sinistro i cannoni di prua") },
		{ TEXT("LUNE"), TEXT("mappe piccole con la gravita' bassa: tieni J guardandone una. Conquista la base al centro e la tua fazione ha il suo bonus") },
		{ TEXT("F al quadro della luna"), TEXT("se e' vostra la GUIDI: A D W S il punto sul pianeta, SPAZIO parte. In 45 secondi cade e lascia un cratere (le capitali hanno lo scudo)") },
		{ TEXT("MOSTRI GIGANTI"), TEXT("uno per pianeta, dopo un minuto che sei a terra. RUGGINE: il verme sente i passi, stai fermo e non ti trova; spara nella gola. GELO: lo yeti, mira al cuore di ghiaccio e fallo sbattere sui palazzi. BRACE: la salamandra, colpiscila quando riprende fiato. VELO: la regina, spara alle uova e stai fuori dalle nubi. SELVA: il guardiano, l'occhio dopo il raggio. ABISSO: il leviatano, stai lontano dalla riva e mira alla gola. GRAN BANDA: la manta vola, spara alla sacca sotto la pancia o staccale un'ala") },
		{ TEXT("LUNE E NEMICI"), TEXT("sbarcano sulle vostre lune: andate alla base e uccideteli prima che scada il tempo. Se ne fanno cadere una, prendete la sua base e deviatela") },
		{ TEXT("ATMOSFERA"), TEXT("entrando nell'aria di un pianeta nuovo si sblocca la sua MAPPA 3D (M)") },
	};
	static const FKeyRow Mega[] = {
		{ TEXT("K a piedi"), TEXT("la TUA nave arriva e atterra; F vicino: al timone") },
		{ TEXT("F in hangar"), TEXT("parti con la navetta dal portellone") },
		{ TEXT("U in navetta"), TEXT("vicino alla nave-casa (150 m): rientra da sola nell'hangar") },
		{ TEXT("F vicino a un incrociatore"), TEXT("atterri sulla sua pista: se e' amico visiti, se e' nemico lo ABBORDI") },
		{ TEXT("X  /  SPAZIO"), TEXT("X annulla l'atterraggio sulla pista, SPAZIO o W riparte") },
		{ TEXT("NAVI PIRATA"), TEXT("quando si agganciano al fianco, attraversa la passerella a meta' ponte: conquistala e il bottino e' tuo") },
		{ TEXT("BASI"), TEXT("si nasce nella base della propria fazione; a nord il piazzale, una piazzola per nave") },
	};
	static const FKeyRow Edit[] = {
		{ TEXT("W A S D  SPAZIO  CTRL"), TEXT("vola intorno alla nave (SHIFT piu' veloce)") }, { TEXT("MOUSE SINISTRO"), TEXT("metti un pezzo") }, { TEXT("MOUSE DESTRO"), TEXT("togli") },
		{ TEXT("1 - 5"), TEXT("categoria: SCAFO, DIFESA, ARMI, PROPULSORI, ARREDO") }, { TEXT("ROTELLA  /  Q E"), TEXT("cambia pezzo") },
		{ TEXT("ARMI"), TEXT("cannoni e laser sparano dal punto dove li metti (mouse sinistro in plancia, in volo)") }, { TEXT("PROPULSORI"), TEXT("+6% di velocita' ciascuno, fino a +60%; fanno fiamma quando tieni W") },
		{ TEXT("DIFESA"), TEXT("corazza: acciaio e vetro fuso reggono meta' dei colpi, il rivestimento l'80%") }, { TEXT("R"), TEXT("lo stile di armi e propulsori") }, { TEXT("G"), TEXT("SALVA: diventa la tua nave predefinita") }, { TEXT("6  7  8"), TEXT("monta il modello salvato 1, 2 o 3") },
		{ TEXT("N"), TEXT("esci dall'editor") },
	};
	static const FKeyRow What[] = {
		{ TEXT("ATTERRI"), TEXT("il nome del pianeta compare in grande e il DIARIO DI BORDO (menu di pausa) lo segna") },
		{ TEXT("SCHIVI DI UN PELO"), TEXT("un meteorite sfiorato a tutta velocita' da' spinta ed energia stellare") },
		{ TEXT("VELE"), TEXT("si caricano alla luce dell'Occhio: piu' sei vicino, piu' in fretta. Dietro un pianeta, di notte o sotto la pioggia quasi niente") },
		{ TEXT("MUORI A PIEDI"), TEXT("ti svegli nel tuo letto (o dove sei nato); lo zaino resta dove sei caduto: il telefono (O) lo ritrova") },
		{ TEXT("LA NAVE ESPLODE NELLO SPAZIO"), TEXT("se te la distruggono in battaglia in orbita muori e rinasci nella base della tua fazione; lo zaino resta con te e la nave torna da sola") },
		{ TEXT("TI SCHIANTI"), TEXT("lo scafo si ammacca e il ragno lo rattoppa piano piano; se finisci dentro il pianeta il ragno tira fuori la nave") },
		{ TEXT("I COMANDI NON RISPONDONO"), TEXT("scafo a zero: la nave precipita ma il ragno ripara i comandi in 3 secondi. Se tocchi terra prima, e' uno schianto") },
		{ TEXT("IL TUO PIANETA-BASE"), TEXT("e' sicuro: pochi nemici, niente ondate ne' guerra. Ma ha 5 TANE NASCOSTE e in una dorme il suo boss (Mastino di Ferro, Scorpione d'Oro, Millepiedi d'Ossa): il ragno ti avvisa quando sei vicino") },
		{ TEXT("GLI ALTRI PIANETI"), TEXT("sono campi di battaglia fra le tre fazioni: roccaforti da conquistare, trincee, eserciti e carri armati") },
		{ TEXT("GELO  VELO  BRACE"), TEXT("la barra a sinistra cala: nave e tue citta' la ricaricano (Gelo: fuochi; Brace: ombra). Ghiaccio sottile, gas verde, bombe di lava") },
		{ TEXT("SELVA  GRAN BANDA"), TEXT("le piante bruciano, si tagliano e ricrescono. Su Selva abbassati: gli alberi con gli occhi avvisano i nemici") },
		{ TEXT("ABISSO"), TEXT("55 secondi di ossigeno sott'acqua, e la marea sale e scende. Barca e sottomarino della tua fazione sono ormeggiati vicino a te (telefono, O). Attento ai PIRATI DEL MARE: uccisi loro, la barca e' tua") },
	};

	// (Claude di Manu) LA GUERRA: tutto quello che serve per capire una battaglia
	static const FKeyRow War[] = {
		{ TEXT("COME SI VINCE UNA CITTA'"), TEXT("1) rompi il GENERATORE di una caserma: cade il suo scudo  2) entra nel rettangolo di luce e restaci finche' si riempie  3) presi i quartieri, il palazzo") },
		{ TEXT("SCUDO  /  GENERATORE"), TEXT("la bolla blu ferma i colpi alla caserma; il GENERATORE accanto (con la sua barra di vita) si rompe a colpi, granate e poteri") },
		{ TEXT("F7"), TEXT("OPERAI: scegli cosa riparare o ricostruire (INVIO = il primo lavoro). Difendili: riaccendono anche i generatori") },
		{ TEXT("ANTIAEREA"), TEXT("le torrette accanto alle caserme sparano alle navi delle altre fazioni: scendi a terra o abbattile") },
		{ TEXT("CARRI ARMATI"), TEXT("li fermi con razzi, granate, poteri, e dall'alto con i cannoni della tua nave") },
		{ TEXT("GENERALI IA"), TEXT("60 per fazione, ognuno con la sua nave. In una battaglia ne arrivano al massimo 6, divisi fra le fazioni presenti") },
		{ TEXT("NAVI DEI GENERALI"), TEXT("affondarne una manda il generale a casa a rifarsi la flotta; nello spazio li incontri in viaggio") },
		{ TEXT("GUNDAM"), TEXT("ogni fazione ne ha uno di guardia alla capitale. F per salire (solo la tua fazione): i tasti sono nella scheda VEICOLI") },
		{ TEXT("VOLANTI DA GUERRA"), TEXT("ogni fazione ne ha di pronti alle basi. F per salire: i tasti sono nella scheda VEICOLI. Gli amici sparano dai portelloni") },
		{ TEXT("BLOC MAIUSC"), TEXT("tieni premuto: la ruota degli ordini del generale (squadre, rinforzi, carri, bombardamenti, assalto). Attacco e bombardamenti: poi clic sinistro dove li vuoi. Il destro annulla. Assalto: scegli la citta' sulla mappa") },
		{ TEXT("M  >  GUERRA GALATTICA"), TEXT("il tabellone della guerra: ogni 3 minuti arrivano armate da mettere, alzi mura e attacchi una citta' accanto") },
		{ TEXT("CAMBIA FAZIONE"), TEXT("dal menu di pausa, quando vuoi: riparti da recluta (zaino e grado da zero), la guerra va avanti") },
		{ TEXT("CONQUISTA"), TEXT("menu MULTIGIOCATORE > CONQUISTA: tre fazioni, un fronte solo. Prendi i punti COLLEGATI al tuo campo (cerchiati di giallo), segui il segno") },
		{ TEXT("ALLERTA"), TEXT("ogni 70 minuti, per 20 minuti: chi alla fine ha piu' punti vince il pianeta (il palazzo vale doppio) e il fronte si sposta su un altro") },
		{ TEXT("A  /  D da caduto"), TEXT("nella Conquista: scegli dove rinascere: al campo base, in un punto vostro collegato o accanto a un compagno di squadra") }, { TEXT("W  /  S da caduto"), TEXT("nella Conquista: cambi squadra (ALFA, BRAVO, CHARLIE, DELTA, 5 giocatori l'una)") },
		{ TEXT("ALT GR"), TEXT("tienilo premuto: tutti i pannelli insieme (obiettivo, missione, punti comando, citta') e i tasti. Di solito si vede solo la scheda che conta adesso") },
		{ TEXT("I GRADI"), TEXT("nella Conquista l'onore ti fa salire da recluta a generale: ogni grado sblocca una DECORAZIONE (menu, ASPETTO) che vedono tutti") },
		{ TEXT("GLI EVENTI"), TEXT("nella Conquista, ogni pochi minuti: il MOSTRO del pianeta entra in citta', o PEZZI DI LUNA cadono su un punto e lo liberano. Chi vince ha i rinforzi") },
		{ TEXT("X  (da soli)"), TEXT("ORDINE alla tua squadra: su un nemico ATTACCATE, sul terreno DIFENDETE li'. Tieni X: CON ME. F su un compagno: aspetta qui, o lo rialzi se e' a terra") },
		{ TEXT("T (un tocco)"), TEXT("nella guerra eterna: RICHIAMO alla squadra su quello che guardi (un punto, un nemico, un posto). Se sei il capo, un punto diventa l'ORDINE di tutti") },
		{ TEXT("P"), TEXT("nella guerra eterna: CON ME, i soldati del gioco vicini ti seguono; poi un tocco di T li manda dove guardi") },
		{ TEXT("IN DUE"), TEXT("chi ospita tiene la guerra; se esce, la storia continua dall'altro, e chi rientra la ritrova") },
	};

	// le schede
	TSharedRef<SWrapBox> TabRow = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f));
	for (int32 t = 0; t < UE_ARRAY_COUNT(Tabs); ++t)
	{
		const bool bOn = t == ControlsTab;
		TSharedPtr<SButton> TabButton;
		TabRow->AddSlot()
		[
			SAssignNew(TabButton, SButton)
			.ButtonColorAndOpacity(bOn ? FLinearColor(0.02f, 0.28f, 0.30f, 1.f) : FLinearColor(0.02f, 0.05f, 0.08f, 0.95f))
			.ContentPadding(FMargin(12.f, 6.f))
			.OnClicked_Lambda([this, t]() { ControlsTab = t; ShowPage(EPage::Controls); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(FText::FromString(Tabs[t])).Font(Font(13)).ColorAndOpacity(bOn ? FLinearColor::White : Ink)
			]
		];
		if (bOn) { PageButtons.Insert(TWeakPtr<SButton>(TabButton), 0); }
	}
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 10)[TabRow];

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto Rows = [&List](const FKeyRow* R, int32 N)
	{
		for (int32 i = 0; i < N; ++i)
		{
			List->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(270.f)
					[
						SNew(SBorder)
						.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
						.BorderBackgroundColor(FLinearColor(0.018f, 0.089f, 0.12f, 1.f))
						.Padding(FMargin(10.f, 5.f))
						.HAlign(HAlign_Center)
						[
							SNew(STextBlock).WrapTextAt(246.f).Justification(ETextJustify::Center).Text(FText::FromString(R[i].Key)).Font(Font(12)).ColorAndOpacity(FLinearColor(0.38f, 1.f, 0.91f))
						]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(14, 0, 0, 0)
				[
					SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(R[i].Desc)).Font(Font(13, false)).ColorAndOpacity(Ink)
				]
			];
		}
	};
	// una riga delle impostazioni: nome, valore, e i bottoni per cambiarlo
	auto Setting = [this, &List](const FString& Name, const FString& Value, const FString& Hint, TFunction<void()> Prev, TFunction<void()> Next)
	{
		auto Arrow = [this](const TCHAR* L, TFunction<void()> Fn) -> TSharedRef<SWidget>
		{
			return SNew(SButton)
				.ButtonColorAndOpacity(FLinearColor(0.12f, 0.09f, 0.07f, 0.95f))
				.ContentPadding(FMargin(12.f, 4.f))
				.OnClicked_Lambda([this, Fn]() { Fn(); EyeFlight::Reload(); ShowPage(EPage::Controls); return FReply::Handled(); })
				[SNew(STextBlock).Text(FText::FromString(L)).Font(Font(14)).ColorAndOpacity(Ink)];
		};
		List->AddSlot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(300.f)[SNew(STextBlock).Text(FText::FromString(Name)).Font(Font(14)).ColorAndOpacity(Ink)]]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Arrow(TEXT("<"), Prev)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0)
			[
				SNew(SBox).WidthOverride(250.f).HAlign(HAlign_Center)[SNew(STextBlock).Text(FText::FromString(Value)).Font(Font(14)).ColorAndOpacity(FLinearColor(1.f, 0.85f, 0.55f))]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Arrow(TEXT(">"), Next)]
		];
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Hint)).Font(Font(11, false)).ColorAndOpacity(Dim)];
	};
	auto Flip = [](const TCHAR* Key, int32 Def) { return [Key, Def]() { SetSetting(Key, GetSetting(Key, Def) != 0 ? 0 : 1); }; };

	List->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Intros[ControlsTab])).Font(Font(13, false)).ColorAndOpacity(Dim)];
	switch (ControlsTab)
	{
	case 0: Rows(Foot, UE_ARRAY_COUNT(Foot)); break;
	case 1: Rows(Fight, UE_ARRAY_COUNT(Fight)); break;
	case 2: Rows(Pow, UE_ARRAY_COUNT(Pow)); break;
	case 3: Rows(Ship, UE_ARRAY_COUNT(Ship)); break;
	case 4: Rows(Fly, UE_ARRAY_COUNT(Fly)); break;
	case 5: Rows(Ride, UE_ARRAY_COUNT(Ride)); break;
	case 6: Rows(Space, UE_ARRAY_COUNT(Space)); break;
	case 7: Rows(Mega, UE_ARRAY_COUNT(Mega)); break;
	case 8: Rows(Edit, UE_ARRAY_COUNT(Edit)); break;
	case 9: Rows(What, UE_ARRAY_COUNT(What)); break;
	case 10: Rows(War, UE_ARRAY_COUNT(War)); break;
	case 12:
	{
		for (int32 o = 0; o < EyePad::OptNum; ++o)
		{
			const EyePad::EOpt O = (EyePad::EOpt)o;
			Setting(EyePad::OptName(O), EyePad::OptValue(O), o == 0 ? FString(EyePad::LayoutDesc(EyePad::Get(O))) : FString(),
				[O]() { EyePad::Step(O, -1); }, [O]() { EyePad::Step(O, 1); });
		}
		List->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8)[SNew(SPadDrawing)];
		static const TCHAR* Heads[] = { TEXT("A PIEDI"), TEXT("ALLA GUIDA (TERRA E BARCHE)"), TEXT("IN ARIA E SOTT'ACQUA (VOLANTI, SOTTOMARINI, GUNDAM)"), TEXT("AL TIMONE DELLA NAVE") };
		for (int32 c = 0; c <= EyePad::Fly; ++c)
		{
			List->AddSlot().AutoHeight().Padding(0, 12, 0, 4)[SNew(STextBlock).Text(FText::FromString(Heads[c])).Font(Font(15)).ColorAndOpacity(FLinearColor(1.f, 0.85f, 0.55f))];
			for (int32 b = 0; b < EyePad::Num; ++b)
			{
				const FString W = EyePad::What((EyePad::ECtx)c, b);
				if (W.IsEmpty()) { continue; }
				const int32 Id = c * 100 + b;
				List->AddSlot().AutoHeight().Padding(0, 2)
				[
					SNew(SButton).ButtonColorAndOpacity(PadPick == Id ? FLinearColor(0.02f, 0.28f, 0.30f, 1.f) : FLinearColor(0.02f, 0.05f, 0.08f, 0.95f)).ContentPadding(FMargin(8.f, 4.f))
					.OnClicked_Lambda([this, Id]() { PadPick = PadPick == Id ? -1 : Id; ShowPage(EPage::Controls); return FReply::Handled(); })
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(210.f)[SNew(STextBlock).Text(FText::FromString(EyePad::BtnName(b))).Font(Font(13)).ColorAndOpacity(FLinearColor(0.38f, 1.f, 0.91f))]]
						+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(PadPick == Id ? FString(TEXT("PREMI IL PULSANTE CON CUI SCAMBIARLO  (ESC annulla)")) : W)).Font(Font(13, false)).ColorAndOpacity(Ink)]
					]
				];
			}
		}
		static const FKeyRow PadRest[] = {
			{ TEXT("LEVETTA SINISTRA"), TEXT("cammina, sterza; in volo spinta e virata. Poca corsa = piano") }, { TEXT("LEVETTA DESTRA"), TEXT("guarda e mira") },
			{ TEXT("NELLE RUOTE"), TEXT("tieni il pulsante della ruota, punta una levetta sullo spicchio e lascia") },
			{ TEXT("NEI MENU DEL GIOCO"), TEXT("la levetta muove il puntatore, A sceglie, B chiude, LB / RB cambiano scheda, la croce scorre") },
			{ TEXT("START"), TEXT("pausa") }, { TEXT("SOLO DA TASTIERA"), TEXT("costruire (B), telefono (O), editor della nave (N), modalita' foto (Z), ordini del generale (BLOC MAIUSC)") } };
		Rows(PadRest, UE_ARRAY_COUNT(PadRest));
		List->AddSlot().AutoHeight().Padding(0, 10)[Button(LOCTEXT("PadReset", "RIMETTI I PULSANTI ORIGINALI"), [this]() { EyePad::ResetButtons(); PadPick = -1; ShowPage(EPage::Controls); }, false)];
		break;
	}
	default:
	{
		const EyeFlight::FSettings& FS = EyeFlight::Get();
		const int32 Sens = FMath::RoundToInt(FS.Sens * 100.f);
		Setting(TEXT("SENSIBILITA' DEL MOUSE IN VOLO"), FString::Printf(TEXT("%d %%"), Sens), TEXT("Quanto gira la prua per ogni movimento del mouse."),
			[Sens]() { SetSetting(TEXT("FlySens"), FMath::Max(20, Sens - 10)); }, [Sens]() { SetSetting(TEXT("FlySens"), FMath::Min(300, Sens + 10)); });
		Setting(TEXT("ASSE VERTICALE"), FS.bInvertY ? TEXT("INVERTITO (DA AVIATORE)") : TEXT("NORMALE"), TEXT("Invertito: mouse in su = prua in giu', come una cloche."),
			Flip(TEXT("FlyInvert"), 0), Flip(TEXT("FlyInvert"), 0));
		Setting(TEXT("TASTI A / D"), FS.bStrafeAD ? TEXT("SPOSTAMENTO DI LATO") : TEXT("ROLLIO E VIRATA"), TEXT("Di lato: la nave scivola a destra e sinistra (utile per schivare mirando)."),
			Flip(TEXT("FlyStrafe"), 0), Flip(TEXT("FlyStrafe"), 0));
		Setting(TEXT("SENZA TASTI LA NAVE"), FS.bHover ? TEXT("RESTA SOSPESA") : TEXT("MANTIENE LA VELOCITA'"), TEXT("Sospesa: lasciando W si ferma in aria, come i caccia di PlanetSide 2."),
			Flip(TEXT("FlyHover"), 1), Flip(TEXT("FlyHover"), 1));
		break;
	}
	}
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
	[
		SNew(SBox).MaxDesiredHeight(520.f)[SNew(SScrollBox) + SScrollBox::Slot()[List]]
	];
}


// ----------------------------------------------------------------------
// (Claude di Simo) LE OPZIONI e la NUOVA PARTITA
// ----------------------------------------------------------------------
namespace
{
	// letti una volta e tenuti qui (il mouse li chiede a ogni fotogramma)
	bool GOptLoaded = false;
	int32 GOptVolume = 100, GOptMusic = 60, GOptSens = 100, GOptFov = 95;
	void LoadOpts()
	{
		if (GOptLoaded || !GConfig) { return; }
		GOptLoaded = true;
		GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Volume"), GOptVolume, GGameUserSettingsIni);
		GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Musica"), GOptMusic, GGameUserSettingsIni);
		GOptMusic = FMath::Clamp(GOptMusic, 0, 100);
		GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("MouseSens"), GOptSens, GGameUserSettingsIni);
		GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Fov"), GOptFov, GGameUserSettingsIni);
		GOptVolume = FMath::Clamp(GOptVolume, 0, 100);
		GOptSens = FMath::Clamp(GOptSens, 20, 300);
		GOptFov = FMath::Clamp(GOptFov, 70, 120);
	}
}

float SEyeMenu::GetVolume() { LoadOpts(); return GOptVolume / 100.f; }
float SEyeMenu::GetMusic() { LoadOpts(); return GOptMusic / 100.f; }
float SEyeMenu::GetMouseSens() { LoadOpts(); return GOptSens / 100.f; }
float SEyeMenu::GetFov() { LoadOpts(); return (float)GOptFov; }

void SEyeMenu::ApplyOptions()
{
	LoadOpts();
	if (GEngine)
	{
		if (FAudioDeviceHandle AD = GEngine->GetMainAudioDevice()) { AD->SetTransientPrimaryVolume(GOptVolume / 100.f); }
	}
}

bool SEyeMenu::HasProgress()
{
	if (!GConfig) { return false; }
	int32 V = -1;
	if (GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("TutorialStep"), V, GGameUserSettingsIni) && V > 0) { return true; }
	if (GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("FactionPoints"), V, GGameUserSettingsIni) && V > 0) { return true; }
	FString L;
	if (GConfig->GetString(TEXT("EyeInTheSky"), TEXT("PowerXP"), L, GGameUserSettingsIni) && !L.IsEmpty()) { return true; }
	return GConfig->GetString(TEXT("EyeInTheSky"), TEXT("Loadout"), L, GGameUserSettingsIni) && !L.IsEmpty();
}

void SEyeMenu::ResetProgress(AEyeTerraController* PC)
{
	if (GConfig)
	{
		for (const TCHAR* K : { TEXT("TutorialStep"), TEXT("FactionPoints"), TEXT("Loadout"), TEXT("PowerXP"), TEXT("PowerLevel") }) { GConfig->RemoveKey(TEXT("EyeInTheSky"), K, GGameUserSettingsIni); }
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	if (PC) { if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn())) { Me->ForgetPowers(); } }   // (Claude di Simo) anche i ranghi dei poteri
	EyeMissions::Restart();
	EyeTraining::Forget();   // (Claude di Manu) anche il campo d'addestramento
	EyeMates::Forget();   // (Claude di Simo) i compagni tornano reclute
	// la guerra galattica da capo (decide chi ospita: qui si e' sempre da soli o si ospita)
	IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / TEXT("EyeGuerra.sav")), false, false, true);
	IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / TEXT("EyeNave.sav")), false, false, true);   // (Claude di Simo) anche la nave dell'editor
	IFileManager::Get().Delete(*(FPaths::ProjectSavedDir() / TEXT("EyeBaseRotti.sav")), false, false, true);   // (Claude di Simo) e i pezzi rotti della base
	if (PC) { if (AEyeWar* W = AEyeWar::Get(PC)) { if (PC->HasAuthority()) { W->ResetWar(); } } }
	UE_LOG(LogTemp, Display, TEXT("EyeMenu: nuova partita, progressi azzerati"));
}

void SEyeMenu::AddOptions()
{
	LoadOpts();
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[Button(LOCTEXT("OPad", "CONTROLLER: CONFIGURAZIONI E PULSANTI"), [this]() { ControlsTab = 12; ShowPage(EPage::Controls); }, false)];
	// una riga: il nome, < il valore >
	auto Row = [this](const FText& Name, TFunction<FString()> Value, TFunction<void(int32)> Step)
	{
		Body->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(260.f)[SNew(STextBlock).Text(Name).Font(Font(17)).ColorAndOpacity(Dim)]]
			+ SHorizontalBox::Slot().AutoWidth()[Button(FText::FromString(TEXT("<")), [Step]() { Step(-1); }, false)]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(230.f).HAlign(HAlign_Center)[SNew(STextBlock).Text_Lambda([Value]() { return FText::FromString(Value()); }).Font(Font(18)).ColorAndOpacity(Ink)]]
			+ SHorizontalBox::Slot().AutoWidth()[Button(FText::FromString(TEXT(">")), [Step]() { Step(1); }, false)]
		];
	};
	Row(LOCTEXT("OVol", "VOLUME"), []() { return FString::Printf(TEXT("%d%%"), GOptVolume); },
		[](int32 D) { GOptVolume = FMath::Clamp(GOptVolume + D * 10, 0, 100); SetSetting(TEXT("Volume"), GOptVolume); ApplyOptions(); });
	Row(LOCTEXT("OMus", "MUSICA"), []() { return GOptMusic > 0 ? FString::Printf(TEXT("%d%%"), GOptMusic) : FString(TEXT("SPENTA")); },
		[](int32 D) { GOptMusic = FMath::Clamp(GOptMusic + D * 10, 0, 100); SetSetting(TEXT("Musica"), GOptMusic); });
	Row(LOCTEXT("OSens", "SENSIBILITA' MOUSE"), []() { return FString::Printf(TEXT("%.1f"), GOptSens / 100.f); },
		[](int32 D) { GOptSens = FMath::Clamp(GOptSens + D * 10, 20, 300); SetSetting(TEXT("MouseSens"), GOptSens); });
	Row(LOCTEXT("OFov", "CAMPO VISIVO"), []() { return FString::Printf(TEXT("%d GRADI"), GOptFov); },
		[](int32 D) { GOptFov = FMath::Clamp(GOptFov + D * 5, 70, 120); SetSetting(TEXT("Fov"), GOptFov); });
	Row(LOCTEXT("OWin", "SCHERMO"), []()
		{
			const UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			const EWindowMode::Type M = GS ? GS->GetFullscreenMode() : EWindowMode::Windowed;
			return FString(M == EWindowMode::Fullscreen ? TEXT("SCHERMO INTERO") : (M == EWindowMode::WindowedFullscreen ? TEXT("SENZA BORDI") : TEXT("FINESTRA")));
		},
		[](int32 D)
		{
			UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			if (!GS) { return; }
			static const EWindowMode::Type Modes[3] = { EWindowMode::Windowed, EWindowMode::WindowedFullscreen, EWindowMode::Fullscreen };
			int32 i = 0;
			for (int32 k = 0; k < 3; ++k) { if (Modes[k] == GS->GetFullscreenMode()) { i = k; } }
			GS->SetFullscreenMode(Modes[(i + D + 3) % 3]);
			GS->ApplySettings(false);
		});
	Row(LOCTEXT("ORes", "RISOLUZIONE"), []()
		{
			const UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			const FIntPoint R = GS ? GS->GetScreenResolution() : FIntPoint(1920, 1080);
			return FString::Printf(TEXT("%d x %d"), R.X, R.Y);
		},
		[](int32 D)
		{
			UGameUserSettings* GS = GEngine ? GEngine->GetGameUserSettings() : nullptr;
			if (!GS) { return; }
			TArray<FIntPoint> All;
			UKismetSystemLibrary::GetSupportedFullscreenResolutions(All);
			All.RemoveAll([](const FIntPoint& R) { return R.X < 1024 || R.Y < 600; });
			if (All.Num() == 0) { return; }
			All.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y < B.X * B.Y; });
			int32 i = All.IndexOfByKey(GS->GetScreenResolution());
			i = i == INDEX_NONE ? (D > 0 ? 0 : All.Num() - 1) : FMath::Clamp(i + D, 0, All.Num() - 1);
			GS->SetScreenResolution(All[i]);
			GS->ApplySettings(false);
		});
}

#undef LOCTEXT_NAMESPACE
