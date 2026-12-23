// EYE IN THE SKY - (Claude di Simo) LA MODALITA' FOTO. Vedi EyePhotoMode.h.
#include "Net/EyePhotoMode.h"
#include "Net/EyeNet.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeVoxelWorld.h"
#include "Camera/CameraActor.h"
#include "Containers/Ticker.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "UnrealClient.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWeakWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr int32 NumLooks = 8;
	const TCHAR* LookName(int32 I)
	{
		static const TCHAR* N[NumLooks] = { TEXT("NATURALE"), TEXT("CALDO"), TEXT("FREDDO"), TEXT("BIANCO E NERO"), TEXT("SEPPIA"), TEXT("EPICO"), TEXT("SBIADITO"), TEXT("ACCESO") };
		return N[I];
	}
	const TCHAR* BlurName(int32 I)
	{
		static const TCHAR* N[3] = { TEXT("NO"), TEXT("LEGGERO"), TEXT("FORTE") };
		return N[I];
	}
}

class SEyePhoto : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyePhoto) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AEyeSurvivor>, Player)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Me = Args._Player;
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()   // il lampo dello scatto
			[
				SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).Visibility(EVisibility::HitTestInvisible)
				.ColorAndOpacity_Lambda([this]() { return FSlateColor(FLinearColor(1.f, 1.f, 1.f, FMath::Square(Flash) * 0.7f)); })
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(20)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.01f, 0.013f, 0.02f, 0.78f)).Padding(FMargin(22, 12))
				.Visibility_Lambda([this]() { return bHelp ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).ColorAndOpacity(FLinearColor(1.f, 0.78f, 0.35f)).Text_Lambda([this]() { return FText::FromString(StateLine()); }) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 6, 0, 0)
					[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11)).Justification(ETextJustify::Center).ColorAndOpacity(FLinearColor(0.85f, 0.88f, 0.92f))
						.Text(FText::FromString(TEXT("CLIC / INVIO  scatta      MOUSE  guarda      W A S D  muovi      SPAZIO / CTRL  su, giu'      SHIFT  veloce\nROTELLA  zoom      Q / E  inclina      F  filtro      B  sfondo sfocato      FRECCE SU / GIU'  luce      C  nascondi te stesso\nR  da capo      O  apri la cartella      H  nascondi queste scritte      Z / ESC  esci"))) ]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 40, 0, 0)
			[
				SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.01f, 0.013f, 0.02f, 0.78f)).Padding(FMargin(18, 8))
				.Visibility_Lambda([this]() { return NoteTime > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 13)).ColorAndOpacity(FLinearColor::White).Text_Lambda([this]() { return FText::FromString(Note); }) ]
			]
		];
		SetVisibility(EVisibility::Visible);
		SetCursor(EMouseCursor::None);
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	FReply Grab() { return FReply::Handled().SetUserFocus(AsShared(), EFocusCause::SetDirectly).CaptureMouse(AsShared()).UseHighPrecisionMouseMovement(AsShared()); }
	virtual FReply OnFocusReceived(const FGeometry&, const FFocusEvent&) override { return FReply::Handled().CaptureMouse(AsShared()).UseHighPrecisionMouseMovement(AsShared()); }
	virtual void OnFocusLost(const FFocusEvent&) override { Keys.Reset(); }

	virtual FReply OnMouseMove(const FGeometry&, const FPointerEvent& E) override
	{
		if (!HasMouseCapture()) { return FReply::Handled(); }
		const float K = 0.09f * FMath::Clamp(Fov / 80.f, 0.15f, 1.f);   // con lo zoom si guarda piu' piano
		Rot.Yaw += E.GetCursorDelta().X * K;
		Rot.Pitch = FMath::Clamp(Rot.Pitch - E.GetCursorDelta().Y * K, -89.0, 89.0);
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
	{
		// il primo clic dopo essere tornati alla finestra la riprende soltanto
		if (HasMouseCapture() && E.GetEffectingButton() == EKeys::LeftMouseButton) { Shoot(); }
		return Grab();
	}
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& G, const FPointerEvent& E) override { return OnMouseButtonDown(G, E); }
	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
	virtual FReply OnMouseWheel(const FGeometry&, const FPointerEvent& E) override
	{
		FovWant = FMath::Clamp(FovWant * (E.GetWheelDelta() > 0.f ? 0.9f : 1.f / 0.9f), 8.f, 115.f);
		return FReply::Handled();
	}
	virtual FReply OnKeyUp(const FGeometry&, const FKeyEvent& E) override { Keys.Remove(E.GetKey()); return FReply::Handled(); }
	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& E) override
	{
		const FKey K = E.GetKey();
		Keys.Add(K);
		if (E.IsRepeat()) { return FReply::Handled(); }
		if (K == EKeys::Z || K == EKeys::Escape || K == EKeys::Gamepad_FaceButton_Right) { bWantClose = true; }
		else if (K == EKeys::Enter || K == EKeys::Gamepad_FaceButton_Bottom) { Shoot(); }
		else if (K == EKeys::F) { Look = (Look + 1) % NumLooks; }
		else if (K == EKeys::B) { Blur = (Blur + 1) % 3; }
		else if (K == EKeys::H) { bHelp = !bHelp; }
		else if (K == EKeys::C) { bHideMe = !bHideMe; if (Me.IsValid()) { Me->PhotoHideMe(bHideMe); } }
		else if (K == EKeys::R) { ResetView(); }
		else if (K == EKeys::O)
		{
			IFileManager::Get().MakeDirectory(*EyePhoto::Folder(), true);
			FPlatformProcess::ExploreFolder(*EyePhoto::Folder());
		}
		return FReply::Handled();
	}

	bool Begin()
	{
		AEyeSurvivor* P = Me.Get();
		APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
		if (!PC || !PC->PlayerCameraManager) { return false; }
		if (AHUD* H = PC->GetHUD()) { bHudWas = H->bShowHUD; H->bShowHUD = false; }
		P->PhotoBegin();   // si vede il corpo intero, niente arma sospesa davanti
		Fov = FovWant = FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle(), 30.f, 100.f);
		FActorSpawnParameters SP;
		SP.ObjectFlags |= RF_Transient;
		Cam = P->GetWorld()->SpawnActor<ACameraActor>(PC->PlayerCameraManager->GetCameraLocation(), PC->PlayerCameraManager->GetCameraRotation(), SP);
		return Cam.IsValid();
	}

	void End()
	{
		AEyeSurvivor* P = Me.Get();
		APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
		if (PC)
		{
			if (bPaused) { UGameplayStatics::SetGamePaused(PC, false); }
			if (AHUD* H = PC->GetHUD()) { H->bShowHUD = bHudWas; }
			PC->SetViewTarget(P);
		}
		if (P) { P->PhotoEnd(); }
		if (Cam.IsValid()) { Cam->Destroy(); }
	}

	/** Un passo di telecamera: tempo VERO, perche' il mondo puo' essere fermo. */
	void Step(float Dt)
	{
		AEyeSurvivor* P = Me.Get();
		APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
		if (!PC || !Cam.IsValid() || P->IsDead()) { bWantClose = true; return; }
		Flash = FMath::Max(0.f, Flash - Dt * 4.f);
		NoteTime = FMath::Max(0.f, NoteTime - Dt);
		ShootWait = FMath::Max(0.f, ShootWait - Dt);
		// qualche fotogramma perche' il corpo intero prenda il suo posto, poi si parte dalla vista di adesso e il mondo si ferma
		if (++Frames < 5) { return; }
		if (Frames == 5)
		{
			ResetView();
			PC->SetViewTarget(Cam.Get());
			if (P->GetWorld()->GetNetMode() == NM_Standalone) { bPaused = UGameplayStatics::SetGamePaused(PC, true); }
		}
		auto Down = [this](const FKey& K) { return Keys.Contains(K) ? 1.f : 0.f; };
		const FRotationMatrix M(Rot);
		FVector Want = M.GetUnitAxis(EAxis::X) * (Down(EKeys::W) - Down(EKeys::S)) + M.GetUnitAxis(EAxis::Y) * (Down(EKeys::D) - Down(EKeys::A))
			+ FVector::UpVector * (Down(EKeys::SpaceBar) - Down(EKeys::LeftControl));
		const bool bShip = Range > 10000.f;
		Want = Want.GetClampedToMaxSize(1.0) * (bShip ? 2600.f : 420.f) * (Down(EKeys::LeftShift) > 0.f ? 4.f : 1.f);
		Vel = FMath::VInterpTo(Vel, Want, Dt, 9.f);
		Offset = (Offset + Vel * Dt).GetClampedToMaxSize(Range);
		Rot.Roll = FMath::Clamp(Rot.Roll + (Down(EKeys::E) - Down(EKeys::Q)) * 40.f * Dt, -90.0, 90.0);
		Light = FMath::Clamp(Light + (Down(EKeys::Up) - Down(EKeys::Down)) * 1.5f * Dt, -3.f, 3.f);
		Fov = FMath::FInterpTo(Fov, FovWant, Dt, 12.f);
		// segue chi fotografa: in rete la nave continua ad andare
		Cam->SetActorLocationAndRotation(P->GetActorLocation() + Offset, Rot);
		ApplyLook(P);
		if (bPaused) { PC->PlayerCameraManager->UpdateCamera(Dt); }
	}

	void ResetView()
	{
		AEyeSurvivor* P = Me.Get();
		APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
		if (!PC) { return; }
		if (Frames <= 5)
		{
			StartOffset = PC->PlayerCameraManager->GetCameraLocation() - P->GetActorLocation();
			StartRot = PC->PlayerCameraManager->GetCameraRotation();
			const bool bNet = P->GetWorld()->GetNetMode() != NM_Standalone;
			const bool bShip = StartOffset.Size() > 1500.f;   // la vista da dietro la nave
			Range = bShip ? 40000.f : (bNet ? 3000.f : 9000.f);   // in rete vicino: non e' un drone spia
			Range = FMath::Max(Range, (float)StartOffset.Size() + 100.f);
		}
		Offset = StartOffset;
		Rot = StartRot;
		if (Frames > 5) { Rot.Roll = 0.f; FovWant = 80.f; Light = 0.f; Look = 0; Blur = 0; }
		Vel = FVector::ZeroVector;
	}

	void ApplyLook(AEyeSurvivor* P)
	{
		UCameraComponent* C = Cam->GetCameraComponent();
		C->bConstrainAspectRatio = false;
		C->SetFieldOfView(Fov);
		FPostProcessSettings S;
		auto Grade = [&S](float Sat, float Con, const FLinearColor& Gain)
		{
			S.bOverride_ColorSaturation = S.bOverride_ColorContrast = S.bOverride_ColorGain = true;
			S.ColorSaturation = FVector4(Sat, Sat, Sat, 1.f);
			S.ColorContrast = FVector4(Con, Con, Con, 1.f);
			S.ColorGain = FVector4(Gain.R, Gain.G, Gain.B, 1.f);
		};
		auto Vignette = [&S](float V) { S.bOverride_VignetteIntensity = true; S.VignetteIntensity = V; };
		switch (Look)
		{
		case 1: Grade(1.05f, 1.06f, FLinearColor(1.16f, 1.f, 0.78f)); break;
		case 2: Grade(0.9f, 1.08f, FLinearColor(0.8f, 0.98f, 1.2f)); break;
		case 3: Grade(0.f, 1.18f, FLinearColor(1.f, 1.f, 1.f)); Vignette(0.45f); break;
		case 4: Grade(0.f, 1.05f, FLinearColor(1.2f, 0.98f, 0.7f)); Vignette(0.6f); break;
		case 5: Grade(0.85f, 1.3f, FLinearColor(1.08f, 1.f, 0.92f)); Vignette(0.7f); break;
		case 6: Grade(0.6f, 0.85f, FLinearColor(1.08f, 1.06f, 1.02f)); Vignette(0.f); break;
		case 7: Grade(1.4f, 1.12f, FLinearColor(1.f, 1.f, 1.f)); break;
		default: break;
		}
		if (FMath::Abs(Light) > 0.01f)
		{
			const float L = FMath::Pow(2.f, Light);
			S.bOverride_SceneColorTint = true;
			S.SceneColorTint = FLinearColor(L, L, L);
		}
		S.bOverride_MotionBlurAmount = true;
		S.MotionBlurAmount = 0.f;
		S.bOverride_DepthOfFieldFocalDistance = S.bOverride_DepthOfFieldFstop = S.bOverride_DepthOfFieldSensorWidth = true;
		S.DepthOfFieldFocalDistance = 0.f;   // niente sfocato
		if (Blur > 0)
		{
			Focus = FMath::FInterpTo(Focus, FocusDistance(P), 0.1f, 4.f);
			S.DepthOfFieldFocalDistance = Focus;
			S.DepthOfFieldFstop = Blur == 1 ? 2.8f : 1.f;
			S.DepthOfFieldSensorWidth = 70.f;
		}
		C->PostProcessSettings = S;
		C->PostProcessBlendWeight = 1.f;
	}

	/** A fuoco cio' che sta al centro: i blocchi, i modelli, o te stesso. */
	float FocusDistance(AEyeSurvivor* P) const
	{
		const FVector At = Cam->GetActorLocation(), Dir = Rot.Vector();
		float Best = 30000.f;
		FHitResult Hit;
		FCollisionQueryParams Q(NAME_None, true);
		if (P->GetWorld()->LineTraceSingleByChannel(Hit, At, At + Dir * Best, ECC_Visibility, Q)) { Best = Hit.Distance; }
		if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P))
		{
			FIntVector V; FVector HP, HN; float D = 0.f;
			if (W->Raycast(At, Dir, FMath::Min(Best, 8000.f), V, HP, HN, D)) { Best = FMath::Min(Best, D); }
		}
		if (!bHideMe)
		{
			const FVector Chest = P->GetActorLocation() + FVector(0.f, 0.f, 110.f);
			const float Along = FVector::DotProduct(Chest - At, Dir);
			if (Along > 0.f && FVector::Dist(Chest, At + Dir * Along) < 100.f) { Best = FMath::Min(Best, Along); }
		}
		return FMath::Max(30.f, Best);
	}

	void Shoot()
	{
		if (ShootWait > 0.f || Frames < 8) { return; }
		ShootWait = 0.4f;
		IFileManager::Get().MakeDirectory(*EyePhoto::Folder(), true);
		const FString Name = FString::Printf(TEXT("Foto_%s.png"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H-%M-%S-%s")));
		LastFile = EyePhoto::Folder() / Name;
		FScreenshotRequest::RequestScreenshot(LastFile, false, false);   // solo il mondo: niente scritte
		++Shots;
		Flash = 1.f;
		Note = TEXT("FOTO SALVATA: ") + Name + TEXT("     (O  APRE LA CARTELLA)");
		NoteTime = 3.f;
	}

	FString StateLine() const
	{
		return FString::Printf(TEXT("MODALITA' FOTO%s     ZOOM %.1fx     FILTRO %s     SFONDO SFOCATO %s     LUCE %+.1f"),
			bPaused ? TEXT("") : TEXT("  (IN RETE IL MONDO NON SI FERMA)"), 80.f / FMath::Max(Fov, 1.f), LookName(Look), BlurName(Blur), Light);
	}

	virtual void Tick(const FGeometry& G, const double Now, const float Dt) override
	{
		SCompoundWidget::Tick(G, Now, Dt);
		if (!bWantClose) { Step(FMath::Min(Dt, 0.1f)); }
	}

	TWeakObjectPtr<AEyeSurvivor> Me;
	TWeakObjectPtr<ACameraActor> Cam;
	TSet<FKey> Keys;
	FVector Offset = FVector::ZeroVector, StartOffset = FVector::ZeroVector, Vel = FVector::ZeroVector;
	FRotator Rot = FRotator::ZeroRotator, StartRot = FRotator::ZeroRotator;
	float Range = 9000.f, Fov = 80.f, FovWant = 80.f, Light = 0.f, Focus = 500.f, Flash = 0.f, NoteTime = 0.f, ShootWait = 0.f;
	int32 Look = 0, Blur = 0, Frames = 0, Shots = 0;
	bool bHelp = true, bHideMe = false, bPaused = false, bHudWas = true, bWantClose = false;
	FString Note, LastFile;
};

namespace
{
	TSharedPtr<SEyePhoto> GPhoto;
	TSharedPtr<SWidget> GPhotoOverlay;
	FTSTicker::FDelegateHandle GPhotoTick;
}

FString EyePhoto::Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Foto")); }

bool EyePhoto::IsOpen() { return GPhoto.IsValid(); }

bool EyePhoto::Open(AEyeSurvivor* Me)
{
	APlayerController* PC = Me ? Cast<APlayerController>(Me->GetController()) : nullptr;
	if (GPhoto.IsValid() || !PC || !PC->IsLocalController() || Me->IsRemoteCopy() || Me->IsDead() || !GEngine || !GEngine->GameViewport) { return false; }
	TSharedRef<SEyePhoto> P = SNew(SEyePhoto).Player(Me);
	if (!P->Begin()) { P->End(); return false; }
	GPhoto = P;
	GPhotoOverlay = SNew(SWeakWidget).PossiblyNullContent(P);
	GEngine->GameViewport->AddViewportWidgetContent(GPhotoOverlay.ToSharedRef(), 60);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(P);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->FlushPressedKeys();
	// si chiude da qui e non dal widget, che non deve distruggersi mentre lavora
	GPhotoTick = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
	{
		if (GPhoto.IsValid() && (GPhoto->bWantClose || !GPhoto->Me.IsValid())) { EyePhoto::Close(); }
		return true;
	}));
	UE_LOG(LogTemp, Display, TEXT("EyeFoto: aperta"));
	return true;
}

void EyePhoto::Close()
{
	if (!GPhoto.IsValid()) { return; }
	FTSTicker::GetCoreTicker().RemoveTicker(GPhotoTick);
	const TSharedPtr<SEyePhoto> P = GPhoto;
	GPhoto.Reset();
	P->End();
	if (GEngine && GEngine->GameViewport && GPhotoOverlay.IsValid()) { GEngine->GameViewport->RemoveViewportWidgetContent(GPhotoOverlay.ToSharedRef()); }
	GPhotoOverlay.Reset();
	if (AEyeSurvivor* Me = P->Me.Get())
	{
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController()))
		{
			PC->SetInputMode(FInputModeGameOnly());
			PC->bShowMouseCursor = false;
			PC->FlushPressedKeys();
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeFoto: chiusa, %d foto"), P->Shots);
}

// -EyeFotoTest (da soli) e -EyeFotoDuoTest (chi ospita, in due): tasti veri, passati alla finestra come farebbe la tastiera
void EyePhoto::TickTest(AEyeSurvivor* Me, float)
{
	static const bool bDuo = FParse::Param(FCommandLine::Get(), TEXT("EyeFotoDuoTest"));
	static const bool bSolo = FParse::Param(FCommandLine::Get(), TEXT("EyeFotoTest"));
	static bool bStarted = false;
	if ((!bDuo && !bSolo) || bStarted || !Me->IsReady() || Me->GetWorld()->GetTimeSeconds() < (bDuo ? 45.f : 14.f)) { return; }
	if (bDuo && EyeNet::IsClient(Me)) { return; }
	// -EyeFotoNave: prima si parte al timone della nave-casa, in prima persona
	static const bool bShip = FParse::Param(FCommandLine::Get(), TEXT("EyeFotoNave"));
	if (bShip)
	{
		static bool bUp = false;
		AEyeTerraBase* B = AEyeTerraBase::Get(Me);
		FVector Cab; FRotator Lk;
		if (!bUp && B && B->GetShipCabin(Cab, Lk)) { Me->Teleport(Cab); B->DebugLaunch(Me); B->DebugSetThirdPerson(false); bUp = true; }
		if (Me->GetWorld()->GetTimeSeconds() < 24.f) { return; }
	}
	bStarted = true;
	// Z premuto come dalla tastiera: Slate, la finestra del gioco, il giocatore
	FSlateApplication::Get().SetAllUserFocusToGameViewport();
	FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Z, FModifierKeysState(), 0, false, 0, 0));
	FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(EKeys::Z, FModifierKeysState(), 0, false, 0, 0));
	static TWeakObjectPtr<AEyeSurvivor> Who;
	Who = Me;
	static FVector At0 = Me->GetActorLocation();
	static float World0 = Me->GetWorld()->GetTimeSeconds();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float Dt)
	{
		static float T = 0.f;
		static int32 S = 0;
		T += Dt;
		AEyeSurvivor* P = Who.Get();
		if (!P) { return false; }
		auto Key = [](const FKey& K, bool bDown)
		{
			const FKeyEvent E(K, FModifierKeysState(), 0, false, 0, 0);
			if (bDown) { FSlateApplication::Get().ProcessKeyDownEvent(E); } else { FSlateApplication::Get().ProcessKeyUpEvent(E); }
		};
		auto Tap = [&Key](const FKey& K) { Key(K, true); Key(K, false); };
		auto Say = [P](const TCHAR* What)
		{
			const APlayerController* PC = Cast<APlayerController>(P->GetController());
			UE_LOG(LogTemp, Display, TEXT("EyeFotoTest: %s: mondo avanti di %.2f s, io spostato di %.0f cm, camera a %.0f cm da me, fov %.0f, in pausa %d, HUD %d, foto %d, file %d"), What,
				P->GetWorld()->GetTimeSeconds() - World0, FVector::Dist(P->GetActorLocation(), At0), GPhoto.IsValid() ? GPhoto->Offset.Size() : 0.f, GPhoto.IsValid() ? GPhoto->Fov : 0.f,
				UGameplayStatics::IsGamePaused(P) ? 1 : 0, PC && PC->GetHUD() && PC->GetHUD()->bShowHUD ? 1 : 0, GPhoto.IsValid() ? GPhoto->Shots : 0,
				GPhoto.IsValid() && IFileManager::Get().FileExists(*GPhoto->LastFile) ? 1 : 0);
			if (const AEyeTerraBase* B = AEyeTerraBase::Get(P); B && B->IsFlying()) { UE_LOG(LogTemp, Display, TEXT("EyeFotoTest:    al timone %d, nave vista da fuori %d"), B->GetPilot() == P ? 1 : 0, B->IsThirdPerson() ? 1 : 0); }
		};
		auto Next = [](float Wait) { T = -Wait; ++S; };
		if (T < 0.f) { return true; }
		if (S == 0) { Next(2.f); }
		else if (S < 11 && !GPhoto.IsValid()) { UE_LOG(LogTemp, Display, TEXT("EyeFotoTest: ERRORE, non aperta al passo %d"), S); FPlatformMisc::RequestExit(false); return false; }
		else if (S == 1) { Say(TEXT("aperta")); FScreenshotRequest::RequestScreenshot(TEXT("EyeFoto_Scritte"), true, false); Next(0.6f); }
		else if (S == 2)
		{
			// il mouse: 200 punti a destra e poi indietro
			const double Y0 = GPhoto->Rot.Yaw;
			const FVector2f At(400.f, 300.f);
			auto Move = [&At](float X) { FSlateApplication::Get().ProcessMouseMoveEvent(FPointerEvent(0, 0, At + FVector2f(X, 0.f), At, FVector2f(X, 0.f), TSet<FKey>(), FModifierKeysState())); };
			Move(200.f);
			UE_LOG(LogTemp, Display, TEXT("EyeFotoTest: tastiera alla finestra %d, mouse preso %d, sguardo girato di %.1f gradi"), GPhoto->HasKeyboardFocus() ? 1 : 0, GPhoto->HasMouseCapture() ? 1 : 0, GPhoto->Rot.Yaw - Y0);
			GPhoto->Rot.Yaw = Y0;
			Tap(EKeys::Enter);
			Next(1.f);
		}
		else if (S == 3)
		{
			Say(TEXT("prima foto"));
			// di fronte, sfondo sfocato: il ritratto
			const FVector F = FRotator(0.f, P->GetView().Yaw + 62.f, 0.f).Vector();   // di lato: davanti c'e' il ragno
			if (GPhoto->Range < 20000.f) { GPhoto->Offset = F * 300.f + FVector(0.f, 0.f, 150.f); }
			GPhoto->Rot = (FVector(0.f, 0.f, 115.f) - GPhoto->Offset).Rotation();
			GPhoto->FovWant = 55.f;
			Tap(EKeys::B); Tap(EKeys::B);
			Next(2.f);
		}
		else if (S == 4) { Tap(EKeys::Enter); Next(1.f); }
		else if (S == 5) { for (int32 k = 0; k < 3; ++k) { Tap(EKeys::F); } Tap(EKeys::B); Next(1.f); }
		else if (S == 6) { Tap(EKeys::Enter); Next(1.f); }
		else if (S == 7) { Tap(EKeys::C); Tap(EKeys::F); Tap(EKeys::F); Key(EKeys::S, true); Key(EKeys::SpaceBar, true); Next(1.5f); }
		else if (S == 8) { Key(EKeys::S, false); Key(EKeys::SpaceBar, false); GPhoto->FovWant = 80.f; Next(1.5f); }
		else if (S == 9) { Tap(EKeys::Enter); Next(1.f); }
		else if (S == 10) { Say(TEXT("ultima foto")); Tap(EKeys::Z); Next(1.5f); }
		else if (S == 11) { Say(IsOpen() ? TEXT("ANCORA APERTA") : TEXT("chiusa")); FScreenshotRequest::RequestScreenshot(TEXT("EyeFoto_Dopo"), true, false); Next(1.5f); }
		else { FPlatformMisc::RequestExit(false); return false; }
		return true;
	}));
}
