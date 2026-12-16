// EYE IN THE SKY - il menu (vedi EyeMenu.h)
#include "Net/EyeMenu.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraDirector.h"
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
	{
		// la fazione: si sceglie prima di giocare (resta salvata)
		Heading(LOCTEXT("FactionH", "LA TUA FAZIONE (VEDI IL SEGNO SOLO DEI TUOI ALLEATI)"));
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
		Add(Button(LOCTEXT("Solo", "GIOCA DA SOLO"), [this]() { Resume(); }));
		Add(Button(LOCTEXT("Host", "OSPITA UNA PARTITA"), [this]() { if (UEyeSessions* S = Sessions()) { S->Host(); } }));
		Add(Button(LOCTEXT("Find", "TROVA PARTITE (STEAM)"), [this]() { if (UEyeSessions* S = Sessions()) { S->Find(); } ShowPage(EPage::Find); }));
		Add(Button(LOCTEXT("Ip", "ENTRA CON L'INDIRIZZO IP"), [this]() { ShowPage(EPage::Address); }));
		Add(Button(LOCTEXT("Quit", "ESCI"), [PC]() { if (PC.IsValid()) { UKismetSystemLibrary::QuitGame(PC.Get(), PC.Get(), EQuitPreference::Quit, false); } }));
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
				if (How == ETextCommit::OnEnter) { if (UEyeSessions* S = Sessions()) { S->JoinAddress(T.ToString()); } }
			})
		];
		Add(Button(LOCTEXT("Join", "ENTRA"), [this]() { if (UEyeSessions* S = Sessions()) { S->JoinAddress(AddressBox.IsValid() ? AddressBox->GetText().ToString() : FString()); } }));
		Add(Button(LOCTEXT("Back2", "INDIETRO"), [this]() { ShowPage(EPage::Main); }, false));
		break;

	case EPage::Pause:
	{
		Heading(LOCTEXT("PauseH", "PAUSA (IN RETE IL MONDO NON SI FERMA)"));
		Add(Button(LOCTEXT("Resume", "RIPRENDI"), [this]() { Resume(); }));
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
		FoundList->AddSlot().AutoHeight()[Button(Label, [this, i]() { if (UEyeSessions* S2 = Sessions()) { S2->JoinFound(i); } }, false)];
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
		else if (Page != EPage::Main) { ShowPage(EPage::Main); }
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, Key);
}

#undef LOCTEXT_NAMESPACE
