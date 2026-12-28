// EYE IN THE SKY - (Claude di Simo) L'EDITOR DEL PERSONAGGIO E LA SCELTA DELLA CLASSE, scelti da Simo dagli esempi:
//   LO SCAFFALE: il personaggio grande e vicino con lo sfondo ben visibile, le categorie a destra, le scelte come figure in fila in basso;
//   LO SCHIERAMENTO: le tre classi della fazione in piedi insieme, quella scelta fa un passo avanti; sotto le sue tre armi, la dote e l'abilita'.
#include "Net/EyeMenu.h"
#include "Net/EyeAvatar.h"
#include "Net/EyeCharPreview.h"
#include "Net/EyeMenuInk.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeStyle.h"
#include "Terra/EyeClassWork.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeSurvivor.h"
#include "Brushes/SlateImageBrush.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EyeMenuLook"

namespace
{
	const FLinearColor LBone(0.88f, 0.87f, 0.83f), LSoft(0.62f, 0.62f, 0.6f);
	const FEyeStyle::EPart Shelves[9] = { FEyeStyle::Head, FEyeStyle::Pauldron, FEyeStyle::Back, FEyeStyle::Build, FEyeStyle::Pattern, FEyeStyle::Finish, FEyeStyle::ColorA, FEyeStyle::ColorB, FEyeStyle::Glow };

	/** La figura di una scelta: corpo, disegno, finitura o colore. */
	class SEyeLookCard : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEyeLookCard) : _Part(0), _Choice(0), _Size(104.f) {}
			SLATE_ARGUMENT(int32, Part)
			SLATE_ARGUMENT(int32, Choice)
			SLATE_ARGUMENT(float, Size)
			SLATE_ATTRIBUTE(FLinearColor, Tint)
			SLATE_ATTRIBUTE(int32, Side)
			SLATE_ATTRIBUTE(bool, On)
			SLATE_ATTRIBUTE(bool, Over)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Part = A._Part; Choice = A._Choice; Side = A._Size; Fac = A._Side; Tint = A._Tint; On = A._On; Over = A._Over; SetVisibility(EVisibility::HitTestInvisible); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Side, Side); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			FEyeMenuInk K;
			const float W = Geo.GetLocalSize().X, H = Geo.GetLocalSize().Y, R = W * 0.34f;
			const FVector2D C(W * 0.5f, H * 0.5f);
			const FLinearColor T = Tint.Get(FLinearColor::White), Low = T * FLinearColor(0.35f, 0.35f, 0.35f, 1.f);
			const bool bOn = On.Get(false), bOver = Over.Get(false);
			K.Box(0.f, 0.f, W, H, bOn ? T * FLinearColor(0.2f, 0.2f, 0.2f, 0.92f) : FLinearColor(0.012f, 0.013f, 0.017f, bOver ? 0.95f : 0.78f));
			const float B = bOn ? 4.f : 1.5f;
			const FLinearColor Edge = bOn ? FLinearColor::White : (bOver ? T : FLinearColor(0.4f, 0.4f, 0.4f, 0.5f));
			K.Box(0.f, 0.f, W, B, Edge); K.Box(0.f, H - B, W, B, Edge); K.Box(0.f, 0.f, B, H, Edge); K.Box(W - B, 0.f, B, H, Edge);
			switch (Part)
			{
			case FEyeStyle::Head: case FEyeStyle::Pauldron: case FEyeStyle::Back:
			{
				if (Choice == 0) { K.I.Ring(C, R, R, LSoft, 2.f, 24); K.I.Line(C + FVector2D(-R, R) * 0.7f, C + FVector2D(R, -R) * 0.7f, LSoft, 2.f); break; }
				// la foto del pezzo vero: un foglio per fazione, dieci colonne, tre righe (Tools/pezzi_blender.py: icone)
				const int32 F = FMath::Clamp(Fac.Get(0), 0, 2);
				static TStrongObjectPtr<UTexture2D> Sheet[3];
				static FSlateBrush Br[3];
				if (!Sheet[F].IsValid())
				{
					Sheet[F] = TStrongObjectPtr<UTexture2D>(LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Modelli/T_Pezzi_%c.T_Pezzi_%c"), TEXT("ROV")[F], TEXT("ROV")[F])));
					Br[F].SetResourceObject(Sheet[F].Get()); Br[F].ImageSize = FVector2D(1920.f, 576.f); Br[F].DrawAs = ESlateBrushDrawType::Image;
				}
				if (!Sheet[F].IsValid()) { break; }
				const FVector2f A((Choice - 1) / 10.f, (Part - FEyeStyle::Head) / 3.f);
				Br[F].SetUVRegion(FBox2f(A, A + FVector2f(0.1f, 1.f / 3.f)));
				const int32 Pic = K.Flush(Geo, Out, Layer) + 1;
				FSlateDrawElement::MakeBox(Out, Pic, Geo.ToPaintGeometry(FVector2f(W - 10.f, H - 10.f), FSlateLayoutTransform(FVector2f(5.f, 5.f))), &Br[F], ESlateDrawEffect::None, FLinearColor::White);
				return Pic + 1;
			}
			case FEyeStyle::Build:
			{
				// una sagoma con le stesse proporzioni che avra' il corpo
				static const float Wide[4] = { 1.f, 0.72f, 1.42f, 0.95f }, Tall[4] = { 1.f, 1.f, 1.f, 1.2f };
				const float X = Wide[Choice & 3] * W * 0.01f, Y = Tall[Choice & 3] * H * 0.0078f, Foot = H * 0.87f;
				auto P = [&](float A, float Z) { return FVector2D(C.X + A * X, Foot - Z * Y); };
				K.I.Disc(P(0.f, 88.f), 7.f * W * 0.01f, 8.f * Y, T, T, 14);
				K.I.Quad(P(-17.f, 78.f), P(17.f, 78.f), P(10.f, 42.f), P(-10.f, 42.f), T);
				for (const float S : { -1.f, 1.f })
				{
					K.I.Quad(P(S * 17.f, 78.f), P(S * 24.f, 74.f), P(S * 23.f, 38.f), P(S * 18.f, 38.f), Low);
					K.I.Quad(P(S * 1.f, 42.f), P(S * 11.f, 42.f), P(S * 11.f, 0.f), P(S * 4.f, 0.f), Low);
				}
				break;
			}
			case FEyeStyle::Pattern:
			{
				const float X0 = W * 0.16f, Y0 = H * 0.16f, Z = W * 0.68f;
				K.Box(X0, Y0, Z, Z, T * FLinearColor(0.45f, 0.45f, 0.45f, 1.f));
				auto At = [&](float X, float Y) { return FVector2D(X0 + X * Z, Y0 + Y * Z); };
				const FLinearColor Lit = FMath::Lerp(T, FLinearColor::White, 0.45f);
				switch (Choice)
				{
				case 1: for (int32 k = 0; k < 4; ++k) { K.I.Quad(At(0.f, k * 0.25f), At(1.f, k * 0.25f), At(1.f, k * 0.25f + 0.12f), At(0.f, k * 0.25f + 0.12f), T); } break;
				case 2: for (const FVector4f& M : { FVector4f(0.25f, 0.25f, 0.2f, 0.13f), FVector4f(0.72f, 0.36f, 0.22f, 0.16f), FVector4f(0.36f, 0.66f, 0.26f, 0.15f), FVector4f(0.8f, 0.82f, 0.16f, 0.12f) }) { K.I.Disc(At(M.X, M.Y), M.Z * Z, M.W * Z, Low, Low, 9); } break;
				case 3:
					for (int32 r = 0; r < 4; ++r) { for (int32 c = 0; c < 4; ++c)
					{
						const FVector2D Q = At(0.14f + c * 0.24f + (r & 1 ? 0.12f : 0.f), 0.14f + r * 0.24f);
						if (Q.X < X0 + Z * 0.95f) { K.I.Ring(Q, Z * 0.12f, Z * 0.12f, T, 2.f, 6); }
					} }
					break;
				case 4: K.I.Path(At(0.f, 0.f), Z, { { 0.5, 0.0 }, { 0.42, 0.28 }, { 0.58, 0.5 }, { 0.44, 0.74 }, { 0.52, 1.0 } }, Lit, 3.f, false); K.I.Path(At(0.f, 0.f), Z, { { 0.42, 0.28 }, { 0.16, 0.44 }, { 0.1, 0.66 } }, Lit, 2.f, false); K.I.Path(At(0.f, 0.f), Z, { { 0.58, 0.5 }, { 0.84, 0.62 }, { 0.9, 0.86 } }, Lit, 2.f, false); break;
				case 5: for (int32 r = 0; r < 4; ++r) { for (int32 c = 0; c < 4; ++c) { K.I.Arc(At(0.14f + c * 0.24f, 0.06f + r * 0.24f), Z * 0.12f, 0.f, 180.f, T, 2.5f); } } break;
				case 6: K.I.Path(At(0.f, 0.f), Z, { { 0.0, 0.25 }, { 0.35, 0.25 }, { 0.5, 0.42 }, { 1.0, 0.42 } }, Lit, 2.5f, false); K.I.Path(At(0.f, 0.f), Z, { { 0.0, 0.7 }, { 0.25, 0.7 }, { 0.4, 0.85 }, { 1.0, 0.85 } }, Lit, 2.5f, false); K.I.Disc(At(0.5f, 0.42f), 5.f, 5.f, Lit, Lit, 10); K.I.Disc(At(0.4f, 0.85f), 5.f, 5.f, Lit, Lit, 10); break;
				case 7: for (int32 k = 0; k < 12; ++k) { K.I.Quad(At(0.f, k / 12.f), At(1.f, k / 12.f), At(1.f, (k + 1) / 12.f), At(0.f, (k + 1) / 12.f), FMath::Lerp(T, Low * FLinearColor(0.4f, 0.4f, 0.4f, 1.f), k / 11.f)); } break;
				default: K.Box(X0, Y0, Z, Z, T); break;
				}
				break;
			}
			case FEyeStyle::Finish:
			{
				const FLinearColor Mid = Choice == 1 ? T * FLinearColor(0.6f, 0.6f, 0.6f, 1.f) : T;
				K.I.Disc(C, R, R, Mid, Choice == 3 ? FLinearColor(0.75f, 0.78f, 0.82f) : Low, 26);
				if (Choice == 3) { K.I.Disc(C + FVector2D(0.f, R * 0.25f), R * 0.86f, R * 0.3f, FLinearColor(0.02f, 0.02f, 0.03f), Mid, 22); }
				if (Choice != 1) { const float G = Choice == 0 ? 0.2f : 0.34f; const FLinearColor Lit(1.f, 1.f, 1.f, Choice == 0 ? 0.35f : 0.95f); K.I.Disc(C - FVector2D(R * 0.32f, R * 0.4f), R * G, R * G * 0.7f, Lit, FLinearColor(1.f, 1.f, 1.f, 0.f), 14); }
				break;
			}
			default:
				if (Choice == 0) { K.I.Ring(C, R, R, LSoft, 2.f, 24); K.I.Line(C + FVector2D(-R, R) * 0.7f, C + FVector2D(R, -R) * 0.7f, LSoft, 2.f); }
				else { const FLinearColor S = FEyeStyle::Swatch(Choice); K.I.Disc(C, R, R, Part == FEyeStyle::Glow ? FMath::Lerp(S, FLinearColor::White, 0.6f) : S, S, 26); K.I.Ring(C, R, R, FLinearColor(1.f, 1.f, 1.f, 0.25f), 1.5f, 26); }
				break;
			}
			return K.Flush(Geo, Out, Layer);
		}
	private:
		int32 Part = 0, Choice = 0;
		float Side = 104.f;
		TAttribute<FLinearColor> Tint;
		TAttribute<int32> Fac;
		TAttribute<bool> On, Over;
	};

	/** Le tre armi, la dote e l'abilita' della classe scelta. */
	class SEyeKitBoard : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SEyeKitBoard) {}
			SLATE_ATTRIBUTE(int32, Faction)
			SLATE_ATTRIBUTE(int32, Kind)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { Fac = A._Faction; Kd = A._Kind; SetVisibility(EVisibility::HitTestInvisible); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1500.f, 168.f); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geo, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const int32 F = FMath::Clamp(Fac.Get(0), 0, 2), K = FMath::Clamp(Kd.Get(1), 1, 3), Base = F * 3 + K - 1;
			FEyeMenuInk P;
			const float W = Geo.GetLocalSize().X;
			P.Box(0.f, 0.f, W, 150.f, FLinearColor(0.f, 0.f, 0.f, 0.42f));
			// tre armi strette, poi dote e abilita' larghe (con la spiegazione)
			for (int32 i = 0; i < 3; ++i)
			{
				const float X = W * (0.065f + i * 0.13f);
				P.I.Disc(FVector2D(X, 58.f), 44.f, 44.f, FLinearColor(0.f, 0.f, 0.f, 0.6f), FLinearColor(0.f, 0.f, 0.f, 0.35f), 24);
				EyeArt::Badge(P.I, F, 18 + Base * 3 + i, FVector2D(X, 58.f), 1.75f, false);
				if (const EyeFactionShot::FAttack* A = EyeFactionShot::Get(F, i, K)) { P.Text(A->Name, X, 112.f, 14.f, LBone, 1); }
			}
			for (int32 i = 0; i < 2; ++i)
			{
				const float X = W * (0.44f + i * 0.29f);
				const FEyeClassWork::FInfo& N = i ? FEyeClassWork::Get(F, K) : FEyeClassWork::Gift(F, K);
				EyeArt::Badge(P.I, F, i ? Base : 9 + Base, FVector2D(X, 58.f), 1.7f, true);
				P.Text(i ? TEXT("ABILITA'  Q") : TEXT("DOTE, SEMPRE ATTIVA"), X + 54.f, 12.f, 11.f, EyeArt::Main(F));
				P.Text(N.Name, X + 54.f, 30.f, 17.f, LBone);
				// la spiegazione va a capo da sola
				TArray<FString> Words;
				FString(N.Desc).ParseIntoArray(Words, TEXT(" "));
				FString Row;
				float Y = 60.f;
				for (const FString& Wd : Words)
				{
					if (Row.Len() + Wd.Len() > 38) { P.Text(Row, X + 54.f, Y, 11.f, LSoft); Y += 18.f; Row.Reset(); }
					Row += (Row.IsEmpty() ? TEXT("") : TEXT(" ")) + Wd;
				}
				P.Text(Row, X + 54.f, Y, 11.f, LSoft);
			}
			return P.Flush(Geo, Out, Layer);
		}
	private:
		TAttribute<int32> Fac, Kd;
	};

	/** Il mestiere della classe in due parole. */
	const TCHAR* Trade(int32 F, int32 K)
	{
		static const TCHAR* const T[9] = { TEXT("COSTRUISCE E DIFENDE"), TEXT("CANNONATE DA FERMO"), TEXT("SEGNA E SPARA DA LONTANO"), TEXT("PUNISCE CHI LO COLPISCE"), TEXT("VOLA E COLPISCE DALL'ALTO"), TEXT("COLPISCE A TEMPO DI MUSICA"), TEXT("COMANDA LO SCIAME"), TEXT("AGGUATI INVISIBILI"), TEXT("SI NUTRE DEI NEMICI") };
		return T[FMath::Clamp(F, 0, 2) * 3 + FMath::Clamp(K, 0, 2)];
	}
}

void SEyeMenu::OpenLook(EPage P)
{
	if (Page != EPage::Look && Page != EPage::Class) { LookFrom = Page; }
	ShowPage(P);
}

/** Le figure della categoria aperta. */
void SEyeMenu::FillShelf()
{
	if (!ShelfBox.IsValid()) { return; }
	const int32 Part = Shelves[FMath::Clamp(ShelfTab, 0, 8)], N = FEyeStyle::Count(Part);
	auto Now = []() { return FEyeStyle::Unpack((uint32)GetSetting(TEXT("Style"), 0)); };
	const float Size = N > 14 ? 78.f : N > 10 ? 118.f : 108.f;
	TSharedRef<SWrapBox> Row = SNew(SWrapBox).PreferredSize(1500.f).HAlign(HAlign_Center);
	for (int32 c = 0; c < N; ++c)
	{
		TSharedPtr<SButton> Btn;
		TSharedRef<SOverlay> Card = SNew(SOverlay)
			+ SOverlay::Slot()[SAssignNew(Btn, SButton).ButtonColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.f)).OnClicked_Lambda([this, Part, c, Now]()
			{
				FEyeStyle S = Now();
				S.V[Part] = (uint8)c;
				SetSetting(TEXT("Style"), (int32)S.Pack());
				ApplyLookInGame();
				return FReply::Handled();
			})];
		const TWeakPtr<SButton> WB = Btn;
		Card->AddSlot()
		[
			SNew(SEyeLookCard).Part(Part).Choice(c).Size(Size)
				.Side_Lambda([]() { return GetSetting(TEXT("Faction"), 0); })
			.Tint_Lambda([Now]() { const FEyeStyle S = Now(); return S.V[FEyeStyle::ColorA] ? FEyeStyle::Swatch(S.V[FEyeStyle::ColorA]) : EyeArt::Main(FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2)); })
			.On_Lambda([Now, Part, c]() { return Now().V[Part] == c; })
			.Over_Lambda([WB]() { const TSharedPtr<SButton> B = WB.Pin(); return B && (B->IsHovered() || B->HasAnyUserFocus().IsSet()); })
		];
		Row->AddSlot().Padding(5.f)[Card];
	}
	ShelfBox->SetContent(Row);
}

void SEyeMenu::BuildShelf()
{
	TSharedRef<SOverlay> O = SNew(SOverlay);
	Wide->SetContent(O);
	O->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(64.f, 44.f, 0.f, 0.f)
	[
		SNew(STextBlock).Text(LOCTEXT("Title", "IL TUO PERSONAGGIO")).Font(FCoreStyle::GetDefaultFontStyle("Black", 30)).ColorAndOpacity(LBone).ShadowOffset(FVector2D(2.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f)).Visibility(EVisibility::HitTestInvisible)
	];
	// le categorie a destra
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 k = 0; k < 9; ++k)
	{
		List->AddSlot().AutoHeight()
		[
			SNew(SBorder).Padding(FMargin(0.f, 0.f, 5.f, 0.f)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor_Lambda([this, k]() { return FSlateColor(ShelfTab == k ? Accent() : FLinearColor(0.f, 0.f, 0.f, 0.f)); })
			[SNew(SBox).WidthOverride(330.f)[Button(FText::FromString(FEyeStyle::Title(Shelves[k])), [this, k]() { ShelfTab = k; FillShelf(); }, false)]]
		];
	}
	auto Small = [&](const FText& T, TFunction<void()> F, float Top) { List->AddSlot().AutoHeight().Padding(0.f, Top, 5.f, 0.f)[SNew(SBox).WidthOverride(330.f)[Button(T, MoveTemp(F), false)]]; };
	Small(LOCTEXT("Spin", "GIRA"), [this]() { LookTurn += 60.f; SetPreviewSpin(Owner.IsValid() ? Owner->GetWorld() : nullptr, 60.f); }, 26.f);
	Small(LOCTEXT("Rnd", "A CASO"), [this]()
	{
		FEyeStyle R = FEyeStyle::Random();
		SetSetting(TEXT("Style"), (int32)R.Pack());
		ApplyLookInGame();
	}, 0.f);
	Small(LOCTEXT("Zero", "COM'ERA IN ORIGINE"), [this]() { SetSetting(TEXT("Style"), 0); ApplyLookInGame(); }, 0.f);
	Small(LOCTEXT("Kind", "CLASSE"), [this]() { OpenLook(EPage::Class); }, 26.f);
	Small(LOCTEXT("Done", "FATTO"), [this]() { ShowPage(Parent(Page)); }, 0.f);
	O->AddSlot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0.f, 0.f, 48.f, 150.f)[List];
	// lo scaffale in basso, col nome della scelta sopra
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 64.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ColorAndOpacity(LBone).ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.9f)).Visibility(EVisibility::HitTestInvisible)
			.Text_Lambda([this]()
			{
				const int32 Part = Shelves[FMath::Clamp(ShelfTab, 0, 8)], F = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2);
				return FText::FromString(FString::Printf(TEXT("%s:  %s"), FEyeStyle::Title(Part), FEyeStyle::Name(Part, FEyeStyle::Unpack((uint32)GetSetting(TEXT("Style"), 0)).V[Part], F)));
			})
		]
		+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ShelfBox, SBox)]
	];
	FillShelf();
}

void SEyeMenu::BuildLineup()
{
	TSharedRef<SOverlay> O = SNew(SOverlay);
	Wide->SetContent(O);
	const int32 F = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2);
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 30.f, 0.f, 0.f)
	[
		SNew(STextBlock).Text(LOCTEXT("ClassT", "SCEGLI LA TUA CLASSE")).Font(FCoreStyle::GetDefaultFontStyle("Black", 32)).ColorAndOpacity(LBone).ShadowOffset(FVector2D(2.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f)).Visibility(EVisibility::HitTestInvisible)
	];
	for (int32 k = 0; k < 3; ++k)
	{
		AddChoice(O, k, 3, FText::FromString(FEyeAvatar::KindName(F, k + 1)), FText::FromString(Trade(F, k)), EyeArt::Main(F), -92.f, [this, k]() { SetSetting(TEXT("Kind"), k); ApplyLookInGame(); });
	}
	O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 22.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SEyeKitBoard)
			.Faction_Lambda([]() { return GetSetting(TEXT("Faction"), 0); })
			.Kind_Lambda([]() { return FMath::Clamp(GetSetting(TEXT("Kind"), 0), 0, 2) + 1; })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 4.f, 0.f, 0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[SNew(SBox).WidthOverride(220.f)[Button(LOCTEXT("ClassLook", "ASPETTO"), [this]() { OpenLook(EPage::Look); }, false)]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(8.f, 0.f)[SNew(SBox).WidthOverride(220.f)[Button(LOCTEXT("ClassOk", "FATTO"), [this]() { ShowPage(Parent(Page)); }, false)]]
		]
	];
}

/** Nelle pagine della partita nuova: due pulsanti al posto delle righe di prima. */
void SEyeMenu::AddLook()
{
	const int32 F = FMath::Clamp(GetSetting(TEXT("Faction"), 0), 0, 2), K = FMath::Clamp(GetSetting(TEXT("Kind"), 0), 0, 2);
	Body->AddSlot().AutoHeight()[Button(FText::FromString(FString::Printf(TEXT("CLASSE: %s"), FEyeAvatar::KindName(F, K + 1))), [this]() { OpenLook(EPage::Class); })];
	Body->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[Button(LOCTEXT("LookB", "ASPETTO DEL PERSONAGGIO"), [this]() { OpenLook(EPage::Look); })];
}

#undef LOCTEXT_NAMESPACE
