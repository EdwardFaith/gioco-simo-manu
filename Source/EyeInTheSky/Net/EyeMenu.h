// EYE IN THE SKY - il menu: all'avvio (da solo, ospita, trova partite, entra con IP, esci)
// e in pausa con ESC (riprendi, invita amici, apri agli amici, torna al menu, esci).
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Net/EyeMenuStyle.h"

class AEyeTerraController;
class SVerticalBox;
class SEditableTextBox;

class SEyeMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEyeMenu) : _Owner(nullptr), _Pause(false) {}
		SLATE_ARGUMENT(AEyeTerraController*, Owner)
		SLATE_ARGUMENT(bool, Pause)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SEyeMenu();
	virtual bool SupportsKeyboardFocus() const override { return true; }
	/** (Claude di Simo) scheda CONTROLLER: si aspetta il pulsante con cui scambiare quello scelto. */
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Key) override;
	int32 PadPick = -1;   // contesto * 100 + pulsante
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key) override;
	virtual void Tick(const FGeometry& Geometry, const double Time, const float Dt) override;

private:
	enum class EPage : uint8 { Main, Find, Address, Pause, NewGame, Controls, JoinSetup, Diary, Multi, Options, ConfirmNew, ChangeFaction, Conquest, Look, Class, Campaign, War };
	/** (Claude di Simo) I MENU SCELTI DA SIMO: Main = campagna o guerra infinita (ologrammi); Campaign = la campagna (cinema);
	    War = i tre manifesti; Conquest = la scheda di arruolamento. Road ricorda da quale strada si e' arrivati. */
	EEyeMenuStyle Road = EEyeMenuStyle::Holo;
	EEyeMenuStyle Style() const { return bPause ? EEyeMenuStyle::Pause : Road; }
	FLinearColor Accent() const;
	bool IsWide() const { return Page == EPage::Main || Page == EPage::War || Page == EPage::Pause || Page == EPage::Look || Page == EPage::Class; }
	/** La pagina madre (INDIETRO, ESC, il tasto B). */
	EPage Parent(EPage P) const;
	EPage Home() const { return Road == EEyeMenuStyle::Cinema ? EPage::Campaign : (Road == EEyeMenuStyle::Posters ? EPage::War : EPage::Main); }
	/** La campagna e la guerra tengono ognuna la sua fazione. */
	void UseFaction(bool bWar);
	void BuildMain();
	/** (Claude di Simo) LA PAUSA (Net/EyeMenuPause.cpp): il quadro di guerra nella guerra infinita, il tuo soldato altrove. */
	void BuildPause();
	bool PauseWar() const;
	bool SoldierCam(float Dt);
	void SoldierEnd(bool bClose = false);
	bool bHudOff = false;   // (Claude di Simo) la pagina delle classi in pausa: niente schermo di gioco sotto
	bool bSoldier = false;
	float SoldierT = 0.f, SoldierYaw = 0.f, SoldierDist = 400.f;
	FVector SoldierAt = FVector::ZeroVector;
	FRotator SoldierRot = FRotator::ZeroRotator;
	void BuildWar();
	/** Una scelta grande: l'area da premere I di N, e la scritta che segue il modello 3D. */
	void AddChoice(TSharedRef<class SOverlay> Into, int32 I, int32 N, const FText& Title, const FText& Sub, const FLinearColor& Col, float Under, TFunction<void()> OnClick);
	TSharedPtr<class SBox> Wide;
	TArray<TWeakPtr<class SButton>> Choices;
	FVector2D ChoiceAt[3] = { FVector2D::ZeroVector, FVector2D::ZeroVector, FVector2D::ZeroVector };
	int32 Hot = -1, TestHot = -2;
	void MenuTest(float Dt);
	/** (Claude di Manu) CAMBIA FAZIONE: la fazione che avevi aprendo la pagina (INDIETRO la rimette). */
	int32 FactionBeforeChange = -1;
	/** (Claude di Simo) OPZIONI: volume, mouse, campo visivo, schermo, risoluzione, grafica. */
	void AddOptions();
	/** (Claude di Simo) NUOVA PARTITA: azzera i progressi salvati (missioni, punti, armi, guerra). */
	static void ResetProgress(AEyeTerraController* PC);
	static bool HasProgress();
	/** (Claude di Simo) tastiera e controller: il primo pulsante della pagina prende il fuoco */
	TArray<TWeakPtr<class SButton>> PageButtons;
	bool bWantFocus = false;
	/** (Edward) IL MENU DA GIOCO VERO: dietro, una telecamera gira lenta intorno alla nave-casa. */
	TWeakObjectPtr<class ACameraActor> MenuCam;
	float MenuOrbit = 0.f;
	void UpdateMenuCam(float Dt);
	/** L'HANGAR: chiude il menu e apre l'editor della nave (nave posata), dove nessuno ti attacca. */
	static void OpenHangar(AEyeTerraController* PC);
	/** Chi ENTRA nel mondo di un altro: prima fazione, vestito e classe, poi si entra davvero (questa). */
	TFunction<void()> PendingJoin;
	void AddFactionPicker();
	/** Il personaggio (fazione, vestito), la classe e l'editor della nave all'inizio: salvati in GameUserSettings. */
	void AddNewGameSetup();
	/** (Claude di Simo) L'ASPETTO: una riga per parte (frecce avanti e indietro), le caselle dei colori, A CASO, DI SERIE, GIRA. */
	void AddLook();
	/** Le righe si possono scorrere anche dalle prove. */
	static constexpr int32 LookRows = 13;
	static int32 LookCount(int32 Row);
	static int32 LookGet(int32 Row);
	static void LookSet(int32 Row, int32 Value);
	static const TCHAR* LookTitle(int32 Row);
	static const TCHAR* LookName(int32 Row);
	/** Dal menu di pausa: il personaggio in gioco prende l'aspetto nuovo. */
	void ApplyLookInGame();
	/** (Claude di Simo) LO SCAFFALE (l'aspetto) e LO SCHIERAMENTO (la classe): Net/EyeMenuLook.cpp. */
	void OpenLook(EPage P);
	void BuildShelf();
	void FillShelf();
	void BuildLineup();
	EPage LookFrom = EPage::Main;
	TSharedPtr<class SBox> ShelfBox;
	int32 ShelfTab = 0;
	float LookTurn = 0.f, LookTurnNow = 0.f, LookZoom = 0.f;
	/** Le scritte delle classi seguono le tre figure. */
	void PlaceKinds(class AEyeCharPreview* CP);
	void PauseTest(float Dt);
	bool LookBackSpin = false;   // prove: il personaggio e' girato di schiena
	static void SetPreviewSpin(UWorld* W, float Add);
	void AddControls();
	/** DIARIO DI BORDO: i mondi toccati e le imprese, scritti come un vecchio libro di bordo. */
	void AddDiary();
	static int32 GetSetting(const TCHAR* Key, int32 Default);
	/** (Manu) LA GRAFICA: 0 bassa, 1 media, 2 alta (salvata). Apply la mette in funzione; -EyeGrafica=N per le prove. */
public:
	static int32 GetGraphics();
	static void ApplyGraphics(int32 Level);
	/** (Claude di Simo) le OPZIONI salvate: volume (0..1), sensibilita' del mouse (x), campo visivo (gradi). Apply le mette in funzione. */
	static float GetVolume();
	static float GetMusic();
	static float GetMouseSens();
	static float GetFov();
	static void ApplyOptions();
private:
	static void SetSetting(const TCHAR* Key, int32 Value);
	void ShowPage(EPage P);
	void RebuildFound();
	TSharedRef<SWidget> Button(const FText& Label, TFunction<void()> OnClick, bool bBig = true);
	class UEyeSessions* Sessions() const;
	void Resume();

	TWeakObjectPtr<AEyeTerraController> Owner;
	bool bPause = false;
	EPage Page = EPage::Main;
	TSharedPtr<SVerticalBox> Body;
	TSharedPtr<class SScrollBox> MainScroll;   // (Claude di Manu) la colonna che scorre
	TSharedPtr<SVerticalBox> FoundList;
	float PageFade = 0.f;
	int32 TabCount = 0;
	int32 ControlsTab = 0;   // la scheda aperta nella pagina COMANDI
	int32 EditPowerSlot = 0;   // EDITOR DEL PERSONAGGIO: il posto (1-4) dei poteri iniziali che stai cambiando
	/** I 4 poteri iniziali salvati (StartPower0..3), sempre validi e diversi fra loro. */
	static void GetStartPowers(int32 Out[4]);
	TSharedPtr<SEditableTextBox> AddressBox;
	int32 ShownFound = -1;
	bool bShownSearching = false;
};
