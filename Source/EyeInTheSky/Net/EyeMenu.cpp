// EYE IN THE SKY - il menu (vedi EyeMenu.h)
#include "Net/EyeMenu.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArsenal.h"
#include "Misc/ConfigCacheIni.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "EyeMenu"

namespace
{
	const FLinearColor Ink(0.92f, 0.86f, 0.74f);
	const FLinearColor Dim(0.55f, 0.5f, 0.42f);
	const FLinearColor Blood(0.75f, 0.08f, 0.05f);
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
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, bPause ? 0.6f : 0.72f))
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.Padding(FMargin(110.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox)
			.WidthOverride(620.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock).Text(LOCTEXT("Title", "EYE IN THE SKY")).Font(Font(52)).ColorAndOpacity(Ink)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 30)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						UEyeSessions* S = Sessions();
						const FString Name = S ? S->GetMyName() : FString();
						const FString Steam = (S && S->HasSteam()) ? FString::Printf(TEXT("STEAM: %s"), *Name.ToUpper()) : FString(TEXT("STEAM NON COLLEGATO (SI ENTRA CON L'IP)"));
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
	];
	ShowPage(bPause ? EPage::Pause : EPage::Main);
}

TSharedRef<SWidget> SEyeMenu::Button(const FText& Label, TFunction<void()> OnClick, bool bBig)
{
	return SNew(SBox)
		.Padding(FMargin(0.f, 4.f))
		[
			SNew(SButton)
			.ButtonColorAndOpacity(FLinearColor(0.08f, 0.06f, 0.05f, 0.9f))
			.ContentPadding(FMargin(18.f, bBig ? 10.f : 6.f))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(STextBlock).Text(Label).Font(Font(bBig ? 24 : 17)).ColorAndOpacity(Ink)
			]
		];
}

void SEyeMenu::Resume()
{
	if (UEyeSessions* S = Sessions())
	{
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
	Page = P;
	Body->ClearChildren();
	FoundList.Reset();
	ShownFound = -1;
	auto Add = [this](TSharedRef<SWidget> W) { Body->AddSlot().AutoHeight()[W]; };
	auto Heading = [this](const FText& T)
	{
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[SNew(STextBlock).Text(T).Font(Font(20)).ColorAndOpacity(Dim)];
	};
	TWeakObjectPtr<AEyeTerraController> PC = Owner;
	switch (P)
	{
	case EPage::Main:
		Add(Button(LOCTEXT("New", "NUOVA PARTITA"), [this]() { ShowPage(EPage::NewGame); }));
		Add(Button(LOCTEXT("Find", "TROVA PARTITE (STEAM)"), [this]() { if (UEyeSessions* S = Sessions()) { S->Find(); } ShowPage(EPage::Find); }));
		Add(Button(LOCTEXT("Ip", "ENTRA CON L'INDIRIZZO IP"), [this]() { ShowPage(EPage::Address); }));
		Add(Button(LOCTEXT("KeysM", "COMANDI"), [this]() { ShowPage(EPage::Controls); }, false));
		Add(Button(LOCTEXT("Quit", "ESCI"), [PC]() { if (PC.IsValid()) { UKismetSystemLibrary::QuitGame(PC.Get(), PC.Get(), EQuitPreference::Quit, false); } }));
		break;

	case EPage::Controls:
		AddControls();
		Add(Button(LOCTEXT("BackK", "INDIETRO"), [this]() { ShowPage(bPause ? EPage::Pause : EPage::Main); }, false));
		break;

	case EPage::JoinSetup:
		// si entra nel mondo di un altro: anche qui fazione, vestito e classe (si nasce nella base della fazione)
		Heading(LOCTEXT("JoinSetupH", "PRIMA DI ENTRARE: CHI SEI?"));
		AddFactionPicker();
		AddNewGameSetup();
		Body->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("JoinGo", "ENTRA"), [this]() { if (PendingJoin) { TFunction<void()> J = PendingJoin; J(); } })]
			+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("BackJ", "INDIETRO"), [this]() { ShowPage(EPage::Main); })]
		];
		break;

	case EPage::NewGame:
		AddFactionPicker();
		AddNewGameSetup();
		Body->AddSlot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("Solo", "GIOCA DA SOLO"), [this]() { Resume(); })]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[Button(LOCTEXT("Host", "OSPITA"), [this]() { if (UEyeSessions* S = Sessions()) { S->Host(); } })]
			+ SHorizontalBox::Slot().AutoWidth()[Button(LOCTEXT("BackN", "INDIETRO"), [this]() { ShowPage(EPage::Main); })]
		];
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
		Add(Button(LOCTEXT("Back", "INDIETRO"), [this]() { ShowPage(EPage::Main); }, false));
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
		Add(Button(LOCTEXT("Back2", "INDIETRO"), [this]() { ShowPage(EPage::Main); }, false));
		break;

	case EPage::Pause:
	{
		Heading(LOCTEXT("PauseH", "PAUSA (IN RETE IL MONDO NON SI FERMA)"));
		Add(Button(LOCTEXT("Resume", "RIPRENDI"), [this]() { Resume(); }));
		Add(Button(LOCTEXT("KeysP", "COMANDI"), [this]() { ShowPage(EPage::Controls); }));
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
	UEyeSessions* S = Sessions();
	if (Page == EPage::Find && S && (S->GetFound().Num() != ShownFound || S->IsSearching() != bShownSearching))
	{
		RebuildFound();
	}
}

FReply SEyeMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key)
{
	if (Key.GetKey() == EKeys::Escape)
	{
		if (Page == EPage::Pause) { Resume(); }
		else if (bPause) { ShowPage(EPage::Pause); }
		else if (Page != EPage::Main) { ShowPage(EPage::Main); }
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
			.OnClicked_Lambda([this, f]() { if (UEyeSessions* S = Sessions()) { S->SetFaction(f); } return FReply::Handled(); })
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
			const TCHAR* Desc = F == EyeFaction::Fnord ? TEXT("I FNORD: INSETTI ALIENI. CHITINA, ALI, OCCHI ROSSI.")
				: (F == EyeFaction::Faithful ? TEXT("I FEDELI: TONACHE CHIARE E ORO. CREDONO ANCORA.") : TEXT("I SEGUACI DELL'OCCHIO: NERO E ROSSO, L'OCCHIO SUL PETTO."));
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

	// IL PERSONAGGIO: il vestito (tutti disponibili da subito)
	Small(TEXT("IL TUO PERSONAGGIO: IL VESTITO"), Dim, 15);
	{
		TSharedRef<SWrapBox> Row = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f));
		for (int32 o = 0; o < EyeOutfits::Num; ++o)
		{
			const EyeOutfits::FOutfit& F = EyeOutfits::Get(o);
			Row->AddSlot()[Pick(F.Name, [o]() { return GetSetting(TEXT("Outfit"), 0) == o; }, [o]() { SetSetting(TEXT("Outfit"), o); }, FLinearColor(F.Sleeve.R * 2.f + 0.5f, F.Sleeve.G * 2.f + 0.45f, F.Sleeve.B * 2.f + 0.4f))];
		}
		Body->AddSlot().AutoHeight()[Row];
		Body->AddSlot().AutoHeight().Padding(0, 2, 0, 10)
		[
			SNew(STextBlock).AutoWrapText(true).Font(Font(11, false)).ColorAndOpacity(Dim)
			.Text_Lambda([]() { return FText::FromString(EyeOutfits::Get(GetSetting(TEXT("Outfit"), 0)).Desc); })
		];
	}
	// LA CLASSE (come in PlanetSide 2): si cambia anche dopo, sulla nave
	Small(TEXT("LA CLASSE (SI CAMBIA ANCHE SULLA NAVE: ARMERIA DEL CASSERO O TAB)"), Dim, 15);
	{
		TSharedRef<SWrapBox> Row = SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6.f, 6.f));
		for (int32 c = 0; c < EyeClass::Num; ++c)
		{
			const EyeClass::FInfo& I = EyeClass::Get(c);
			Row->AddSlot()[Pick(I.Name, [c]() { return GetSetting(TEXT("Class"), 1) == c; }, [c]() { SetSetting(TEXT("Class"), c); }, FLinearColor(I.Color.R * 0.6f + 0.4f, I.Color.G * 0.6f + 0.4f, I.Color.B * 0.6f + 0.4f))];
		}
		Body->AddSlot().AutoHeight()[Row];
		Body->AddSlot().AutoHeight().Padding(0, 2, 0, 10)
		[
			SNew(STextBlock).AutoWrapText(true).Font(Font(11, false)).ColorAndOpacity(Dim)
			.Text_Lambda([]()
			{
				const EyeClass::FInfo& I = EyeClass::Get(FMath::Clamp(GetSetting(TEXT("Class"), 1), 0, (int32)EyeClass::Num - 1));
				return FText::FromString(FString::Printf(TEXT("%s  ABILITA' (V): %s.  DANNI PRESI %d%%, VELOCITA' %d%%"), I.Desc, I.Ability, FMath::RoundToInt(I.Armor * 100.f), FMath::RoundToInt(I.Speed * 100.f)));
			})
		];
	}
	// LA NAVE: l'editor si apre appena entri in gioco
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
	[
		Pick(TEXT("APRI L'EDITOR DELLA NAVE ALL'INIZIO"), []() { return GetSetting(TEXT("StartEditor"), 1) != 0; }, []() { SetSetting(TEXT("StartEditor"), GetSetting(TEXT("StartEditor"), 1) != 0 ? 0 : 1); }, Ink)
	];
}

void SEyeMenu::AddControls()
{
	static const TCHAR* Lines[] = {
		TEXT("A PIEDI"),
		TEXT("WASD muoversi   SPAZIO salto   SHIFT corsa   CTRL accucciarsi"),
		TEXT("MOUSE SINISTRO spara   DESTRO mira   R ricarica   1-8 o ROTELLA armi   tieni CLIC CENTRALE o Y: ruota delle armi"),
		TEXT("F usa (porte, casse, sedili, botola, armeria, timone...)   G granata   E calcio"),
		TEXT("Q potere   T cambia potere   V abilita' della classe   Z mangia   X bevi   H medicina   L torcia"),
		TEXT("TAB o I menu del ragno (zaino, classe, arsenale...)   M mappa   B costruisci   ESC pausa"),
		TEXT("K la nave vola da te   N editor della nave (vicino alla nave posata)"),
		TEXT(""),
		TEXT("SULLA NAVE"),
		TEXT("F in plancia o al timone del casseretto: guida   F ai cannoni sui fianchi: spara a mano"),
		TEXT("SCALA dall'officina al ponte di coperta, scaletta al casseretto (campana, cannocchiale, timone)"),
		TEXT("CASSERO: carta stellare, armeria (classe), branda   CUCINA: fornello (cuoce la carne), dispensa"),
		TEXT("P pilota automatico   L atterra   V terza / prima persona"),
		TEXT(""),
		TEXT("LA TUA NAVE E IL MEGAZORD"),
		TEXT("U a piedi: la TUA nave arriva e atterra (chi ospita: la nave-casa; chi entra: la sua nave)   F vicino: al timone"),
		TEXT("BASI DELLE FAZIONI: si nasce nella base della propria fazione; a nord il piazzale, una piazzola per nave"),
		TEXT("U al timone vicino alla nave-casa in volo (o U a bordo di lei): AGGANCIO, le navi diventano una"),
		TEXT("U da agganciato: ti sganci e riparti   ogni nave agganciata: piu' velocita', scafo e cannoni"),
		TEXT(""),
		TEXT("ALLA GUIDA"),
		TEXT("MOUSE prua   A/D virata   W/S velocita'   SHIFT spinta (energia)   SPAZIO/CTRL su e giu'"),
		TEXT("J ipervelocita' (in orbita, sopra 8 km, 3 km/s)   tieni J su un pianeta: salto istantaneo"),
		TEXT("MOUSE SINISTRO cannoni di prua   Q/E bordate a sinistra/destra (nello spazio)"),
		TEXT(""),
		TEXT("EDITOR DELLA NAVE"),
		TEXT("WASD/SPAZIO/CTRL vola   MOUSE SINISTRO metti   DESTRO togli   ROTELLA o Q/E pezzo   N esci"),
	};
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const TCHAR* L : Lines)
	{
		const FString S(L);
		const bool bHead = S == TEXT("A PIEDI") || S == TEXT("SULLA NAVE") || S == TEXT("ALLA GUIDA") || S == TEXT("LA TUA NAVE E IL MEGAZORD") || S == TEXT("EDITOR DELLA NAVE");
		List->AddSlot().AutoHeight().Padding(0, bHead ? 6 : 1, 0, 1)
		[
			SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(L)).Font(Font(bHead ? 15 : 11, bHead)).ColorAndOpacity(bHead ? Blood : Ink)
		];
	}
	Body->AddSlot().AutoHeight().Padding(0, 0, 0, 10)
	[
		SNew(SBox).MaxDesiredHeight(480.f)[SNew(SScrollBox) + SScrollBox::Slot()[List]]
	];
}

#undef LOCTEXT_NAMESPACE
