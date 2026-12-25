// EYE IN THE SKY - il menu: all'avvio (da solo, ospita, trova partite, entra con IP, esci)
// e in pausa con ESC (riprendi, invita amici, apri agli amici, torna al menu, esci).
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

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
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Key) override;
	virtual void Tick(const FGeometry& Geometry, const double Time, const float Dt) override;

private:
	enum class EPage : uint8 { Main, Find, Address, Pause, NewGame, Controls, JoinSetup, Diary, Multi, Options, ConfirmNew, ChangeFaction, Conquest, Look };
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
	static constexpr int32 LookRows = 12;
	static int32 LookCount(int32 Row);
	static int32 LookGet(int32 Row);
	static void LookSet(int32 Row, int32 Value);
	static const TCHAR* LookTitle(int32 Row);
	static const TCHAR* LookName(int32 Row);
	/** Dal menu di pausa: il personaggio in gioco prende l'aspetto nuovo. */
	void ApplyLookInGame();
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
