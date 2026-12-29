// EYE IN THE SKY - TERRA: Edward White a piedi, in prima persona.
//
// Movimento deciso e nostro (niente CharacterMovement): la scatola del corpo
// si muove contro i voxel. Corsa, scivolata, salto, scalino automatico di un
// blocco, aggrappata ai bordi. Tre armi fatte a blocchi (rivoltella, fucile a
// pompa, mitra): rinculo, pompata, ricarica a una cartuccia per volta,
// bossoli che saltano via. Calcio (E), esecuzione dei nemici a terra (F),
// granate (G), mira (tasto destro). Colpisce i blocchi (che si scheggiano e
// si rompono) e i pezzi dei corpi.
//
// Vita bassa: si muore in fretta, come in Hotline Miami. Le uccisioni di fila
// fanno la COMBO.
//
// LA ROBA (EyeSurvivorLife.cpp): H siringa, lo zaino (lo porta il ragno rosso), il PICCONE (4) che
// scava e raccoglie, il FUCILE DI PRECISIONE (5, si compra), le casse (F), i
// menu (Tab il ragno, M la mappa, F il mercante), la costruzione (B), i
// poteri (Q usa, T cambia), la torcia (L). Si muore: ci si sveglia al letto
// (o dove si e' nati) con meta' dello zaino.
#pragma once

#include "CoreMinimal.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeMorphArms.h"
#include "GameFramework/Pawn.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraItems.h"
#include "Net/EyeNetTypes.h"
#include "Net/EyeAvatar.h"
#include "EyeSurvivor.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UAudioComponent;
class USpotLightComponent;
class AEyeTerraEnemy;

/** I menu: il ragno (zaino, fabbrica, poteri, progetti), il mercante, la mappa. */
enum class EEyeMenu : uint8 { None, Spider, Trade, Map, Phone, Battles, Workers };

/** Le schede del menu del ragno. */
namespace EyeTab { enum : uint8 { Pack = 0, Craft, Powers, Build, Wardrobe, Arsenal, Num }; }

/** (Claude di Simo) IL VISORE DA PILOTA: si sceglie nell'editor del personaggio (o nell'armadio, TAB) ed e' obbligatorio
 *  per guidare le navi. Gli altri giocatori lo vedono sulla tua faccia. 0 = nessuno. */
namespace EyeVisors
{
	struct FVisor
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		FLinearColor Glass;   // il colore del vetro (acceso)
	};
	constexpr int32 Num = 5;
	inline const FVisor& Get(int32 i)
	{
		static const FVisor All[Num] = {
			{ TEXT("NESSUNO"), TEXT("Senza visore non si guida nessuna nave."), FLinearColor::Black },
			{ TEXT("VISORE AMBRA"), TEXT("Una fascia a specchio sugli occhi, luce ambra: quello dei piloti di linea."), FLinearColor(1.f, 0.55f, 0.08f) },
			{ TEXT("CASCO DA VOLO"), TEXT("Casco chiuso con la visiera azzurra e le cuffie."), FLinearColor(0.2f, 0.75f, 1.f) },
			{ TEXT("OCCHIALONI"), TEXT("Cuoio e lenti verdi, da aviatore di una volta."), FLinearColor(0.25f, 1.f, 0.35f) },
			{ TEXT("MONOCOLO TATTICO"), TEXT("Visore rosso su un occhio solo, con l'antenna."), FLinearColor(1.f, 0.12f, 0.08f) },
		};
		return All[FMath::Clamp(i, 0, Num - 1)];
	}
}

/** L'armadio del ragno: i vestiti (colore di maniche e guanti, piccoli vantaggi). */
namespace EyeOutfits
{
	struct FOutfit
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		FLinearColor Sleeve;
		FLinearColor Glove;
		int32 Teeth;     // quanto costa farlo cucire al ragno
		float Armor;     // danno subito x (1 - Armor)
		float Speed;     // velocita' x
	};
	constexpr int32 Num = 5;
	inline const FOutfit& Get(int32 i)
	{
		static const FOutfit All[Num] = {
			{ TEXT("GIACCA DA CAMPO"), TEXT("Quella con cui sei sceso nella metro."), FLinearColor(0.045f, 0.05f, 0.026f), FLinearColor(0.02f, 0.017f, 0.015f), 0, 0.f, 1.f },
			{ TEXT("TUTA DA METRO"), TEXT("Arancione, leggera: corri un po' di piu'."), FLinearColor(0.32f, 0.09f, 0.01f), FLinearColor(0.03f, 0.03f, 0.03f), 8, 0.f, 1.07f },
			{ TEXT("TELO DEL DESERTO"), TEXT("Chiaro e largo: ti muovi un filo piu' svelto."), FLinearColor(0.28f, 0.22f, 0.13f), FLinearColor(0.12f, 0.09f, 0.06f), 12, 0.f, 1.03f },
			{ TEXT("CAPPOTTO PESANTE"), TEXT("Cuoio nero imbottito: meno danni, un po' piu' lento."), FLinearColor(0.012f, 0.012f, 0.014f), FLinearColor(0.035f, 0.022f, 0.014f), 18, 0.18f, 0.95f },
			{ TEXT("SETA DEL RAGNO"), TEXT("La tesse lui per te: rossa, leggera e dura."), FLinearColor(0.3f, 0.012f, 0.01f), FLinearColor(0.015f, 0.01f, 0.01f), 30, 0.22f, 1.05f },
		};
		return All[FMath::Clamp(i, 0, Num - 1)];
	}
}

/** Cosa c'e' davanti (F). */
enum class EEyeUse : uint8 { None, Execute, Trade, Recruit, Talk, Crate, Object, Spider, Vehicle };

struct FEyeGun
{
	FString Name;
	int32 Mag = 6;
	int32 Ammo = 6;
	int32 Reserve = 30;
	int32 MaxReserve = 60;
	float Rate = 2.f;
	int32 Pellets = 1;
	float Damage = 40.f;
	float Spread = 1.f;
	int32 BlockDamage = 1;
	float Recoil = 3.f;
	float ReloadTime = 2.f;
	bool bAuto = false;
	bool bPump = false;
	bool bShellByShell = false;
	bool bMelee = false;     // il piccone
	bool bOwned = true;      // il fucile di precisione si compra
	bool bScope = false;
	bool bRite = false;      // (Claude di Simo) non e' un'arma: uno sputo o una magia (Terra/EyeFactionShot)
	/** Esplode dove colpisce (raggio in cm, 0: no): il lanciarazzi. */
	float Explode = 0.f;
	FLinearColor Tracer = FLinearColor(1.f, 0.75f, 0.35f);
	/** ARSENALE: l'arma dell'arsenale in questo posto (-1 quella di base), la striscia accesa, la portata in mischia. */
	int32 Arsenal = -1;
	/** (Claude di Manu) IL MODELLO CHE SI VEDE IN MANO: di che posto e' il modello (di solito il suo) e l'arma dell'arsenale di cui prende l'aspetto (i robot dei Seguaci: Terra/EyeRobotGuns.cpp). */
	int32 Body = 0;
	int32 Dress = -1;
	int32 Looks() const { return Arsenal >= 0 ? Arsenal : Dress; }
	bool bGlow = false;
	bool bSilent = false;
	float Reach = 260.f;
	FName Sound;
	USceneComponent* Model = nullptr;
	USceneComponent* Muzzle = nullptr;
	USceneComponent* Moving = nullptr;   // pompa / tamburo / otturatore
	FVector Hip = FVector(30, 14, -16);
	FVector Ads = FVector(22, 0, -8);
};

/** Ingressi del giocatore (tastiera o pilota automatico dei test). */
struct FEyeSurvivorInput
{
	FVector2D Move = FVector2D::ZeroVector;
	FVector2D Look = FVector2D::ZeroVector;
	bool bJump = false, bJumpPressed = false;
	bool bSprint = false;
	bool bCrouch = false, bCrouchPressed = false;
	bool bFire = false, bFirePressed = false;
	bool bAim = false;
	bool bReload = false, bKick = false, bKickHeld = false, bUse = false, bGrenade = false;
	bool bAbility = false;   // P a piedi: l'abilita' della fazione (prima V)
	bool bThirdKey = false;   // V a piedi: terza / prima persona
	bool bFactionKey = false;   // (Claude di Manu) J a piedi: rampino di tela (Fnord), due armi (Fedeli)
	bool bCallShip = false;  // K: la nave vola da te
	bool bShipEditor = false;   // N: l'editor della nave
	bool bMedkit = false, bPower = false, bNextPower = false, bTorch = false;
	bool bBuild = false, bMenuSpider = false, bMenuMap = false, bMenuPhone = false, bEscape = false;
	int32 SelectWeapon = -1;
	int32 PowerKey = -1;     // tastierino numerico 1..8: quel potere in mano
	bool bCastPower = false; // POTERI: con la mano alzata, tasto destro (o sinistro) lancia il potere
	int32 Scroll = 0;
};

/** FAZIONI (Terra/EyeSurvivorFaction.cpp): un pezzo del modello col suo colore di base, per ricolorarlo per fazione. */
struct FEyeSkinRec
{
	TWeakObjectPtr<UStaticMeshComponent> C;
	FLinearColor Color;
	float Em = 0.f, Rough = 0.5f, Metal = 0.f;
	uint8 Tag = 0;   // 1 arma, 2 mani e braccia, 3 corpo
};

/** COMBINAZIONI DEI POTERI: i segni che un potere lascia su un nemico (congelato, in fiamme, mangiato dallo sciame). */
struct FEyePowerMark
{
	TWeakObjectPtr<AEyeTerraEnemy> E;
	float T[3] = { 0.f, 0.f, 0.f };
};

/** (Manu) La guerra galattica: il pianeta di casa e' sicuro finche' nessun'altra parte ci combatte (Terra/EyeWar.cpp). */
EYEINTHESKY_API bool EyeWarHomeSafe(const class AEyeSurvivor* P);

namespace EyeFactionShot { struct FAttack; }

UCLASS()
class EYEINTHESKY_API AEyeSurvivor : public APawn
{
	GENERATED_BODY()

public:
	AEyeSurvivor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;

	/** Scossa della camera per tutti i sopravvissuti vicini. */
	static void Shake(const UObject* Ctx, const FVector& Pos, float Strength, float Radius);

	static constexpr int32 NumGuns = 8;   // rivoltella, pompa, mitra, piccone, precisione, raggio, lanciarazzi, doppietta

	// --- Stato per HUD e direttore ---
	float GetHealth() const { return Health; }
	const FEyeGun& GetGunAt(int32 i) const { return Guns[FMath::Clamp(i, 0, NumGuns - 1)]; }
	float GetAimAlpha() const { return AimAlpha; }
	bool IsDead() const { return bDead; }
	/** (Claude di Simo) da quanti secondi non ti colpiscono. */
	float SinceHurt() const { return Time - LastHurt; }
	bool IsReady() const { return bWorldReady; }
	const FEyeGun& GetGun() const { return Guns[Current]; }
	int32 GetGunIndex() const { return Current; }
	int32 GetGrenades() const { return Grenades; }
	bool IsReloading() const { return ReloadTimer > 0.f; }
	float GetNeedle() const { return NeedleT; }
	float GetWebWait() const { return WebWait / FMath::Max(0.1f, WebMax); }
	float ReloadProgress() const
	{
		const float Remaining = GetGun().bShellByShell ? ShellTimer : ReloadTimer;
		return IsReloading() ? FMath::Clamp(1.f - Remaining / FMath::Max(0.01f, ReloadPhaseDuration), 0.f, 1.f) : 0.f;
	}
	float GetSpread() const { return CurrentSpread; }
	int32 GetGunSlot() const { return Current; }
	FVector GetEye() const;
	float GetViewYaw() const { return Yaw; }
	float GetViewPitch() const { return Pitch; }
	/** (Claude di Simo) l'altezza degli occhi dai piedi (senza la telecamera da fuori). */
	float GetEyeHeight() const { return EyeHeight; }
	FRotator GetView() const { return FRotator(Pitch, Yaw, 0.f); }
	/** (Claude di Simo) dove guarda davvero: il mio sguardo, o quello che arriva dalla rete per gli altri giocatori. */
	FRotator GetAnyView() const { return bRemote ? FRotator(Pose.Pitch, Pose.Yaw, 0.f) : GetView(); }
	FVector GetFeet() const { return GetActorLocation(); }
	FVector GetVelocity() const override { return Vel; }
	float GetHitMarker() const { return HitMarker; }
	bool GetHitMarkerKill() const { return bHitMarkerKill; }
	/** I colpi della nave (cannoni, bordate) mettono il segno sul mirino come le armi. */
	void MarkHit(bool bKill);
	/** (Claude di Simo) IL PESO DEL COLPO: What 0 colpito, 1 arto strappato, 2 ucciso. Un suono solo per volta (il piu' importante), le mani che si
	 *  fermano un attimo, la vista che si stringe. Da soli si ferma anche il mondo; in rete solo quello che vedi tu. */
	void HitFeel(uint8 Blow, float Damage, int32 What);
	void UpdateHitFeel(float Dt);
	int32 FeelWhat = -1;
	uint8 FeelBlow = 0;
	float FeelDamage = 0.f, FeelWait = 0.f, ArmHold = 0.f, FeelPunch = 0.f;
	/** GAME FEEL: un istante quasi fermo sui colpi grossi (solo in partita da soli: in rete il tempo e' di tutti). */
	void HitStop(float Seconds);
	/** DIARIO DI BORDO: i conti che restano fra una partita e l'altra (Net/EyeMenu: pagina DIARIO). */
	static void DiaryAdd(const TCHAR* Key, int32 Add = 1);
	/** L'OCCHIO TI GUARDA: si spalanca dopo le imprese grosse. */
	void EyeNotice();
	/** COMBINAZIONI: segni sui nemici e la scritta grande quando due poteri si sommano. */
	enum { PM_Frozen = 0, PM_Burning = 1, PM_Swarmed = 2 };
	void MarkEnemy(AEyeTerraEnemy* E, int32 Kind, float Secs);
	bool HasMark(const AEyeTerraEnemy* E, int32 Kind) const;
	void ClearMark(const AEyeTerraEnemy* E, int32 Kind);
	void PowerCombo(const TCHAR* Name, const FVector& At, const FLinearColor& C);
	void Shatter(AEyeTerraEnemy* E);
	void UpdatePowerMarks(float Dt);
	void FireCombos(const FVector& At, float Rad);
	const FString& GetPowerComboText() const { return PowerComboText; }
	float GetPowerComboTime() const { return PowerComboTime; }
	FLinearColor GetPowerComboColor() const { return PowerComboColor; }
	/** RETE: i poteri viaggiano come "colpi" con questo numero + il potere (vedi Multicast_Shot). */
	static constexpr uint8 PowerNetBase = 210;
	/** Un potere lanciato da un altro giocatore: effetti per tutti, e chi ospita lo applica ai nemici. */
	void PlayRemotePower(int32 Pw, const FVector& From, const FVector& At);
	/** LOCK ON (tasto destro alla guida): la nave nemica agganciata. */
	bool IsLockedOn() const { return bLockOn; }
	bool GetLockTarget(FVector& OutPos, FVector& OutVel) const { OutPos = LockPos; OutVel = LockVel; return bLockOn; }
	/** Dove mirare da From perche' un colpo a ProjSpeed (piu' la velocita' di chi spara) prenda il bersaglio agganciato. */
	bool LockAim(const FVector& From, const FVector& ShooterVel, float ProjSpeed, FVector& OutPoint) const;
	void UpdateLockOn(float Dt);
	float GetDamageFlash() const { return DamageFlash; }
	FVector GetDamageFrom() const { return DamageFrom; }
	bool IsUnderwater() const;
	bool IsInWater() const { return bInWater; }
	bool IsCrouching() const { return bCrouched; }
	int32 GetScore() const { return Score; }
	int32 GetCombo() const { return Combo; }
	float GetComboTime() const { return ComboTimer; }
	const FString& GetComboWord() const { return ComboWord; }
	int32 GetKills() const { return Kills; }
	/** (Claude di Manu) chi si puo' finire adesso con E (Terra/EyeMelee.cpp). */
	AEyeTerraEnemy* GetExecuteTarget() const { return MeleeMark.Get(); }
	/** Il pezzo strappato ce l'ha in mano lui: non deve anche volare via. */
	bool HoldsTrophy() const { return Trophy != nullptr; }
	/** Il sangue schizzato sugli occhi (0..1), di chi, e come sono sparse le gocce. */
	float GetMeleeSplash() const { return MeleeSplash; }
	int32 GetSplashKind() const { return MeleeSplashKind; }
	int32 GetSplashSeed() const { return MeleeSeed; }
	bool IsExecuting() const { return ExecTime > 0.f; }
	/** (Claude di Manu) la fatality o il pasto (E tenuto): lo schermo si fa da cinema. E un corpo da mangiare vicino a un Fnord ferito. */
	bool IsFatality() const;
	float FatalityTime() const { return ExecT; }
	FString FatalityName() const;
	bool HasMealNear() const { return bMealNear; }
	bool StartMeal();

	/** Testo in mezzo allo schermo. */
	void ShowMessage(const FString& Text, float Seconds = 3.f, bool bBig = false);
	const FString& GetMessage() const { return Message; }
	float GetMessageTime() const { return MessageTime; }
	bool IsMessageBig() const { return bMessageBig; }

	void AddKill(int32 Points, const FString& How, bool bInnocent = false);
	void GiveAmmo(int32 Gun, int32 Amount);
	void GiveGrenades(int32 N) { Grenades = FMath::Min(6, Grenades + N); }
	void Heal(float H) { Health = FMath::Min(100.f, Health + H); }
	/** Fissare l'Occhio: brucia la vista, fa male. */
	void Glare(float Dt);
	float GetGlare() const { return GlareAmount; }

	// --- Sopravvivenza (EyeSurvivorLife.cpp) ---
	/** Mette nello zaino quanto ci sta; ritorna quanti ne ha presi. */
	/** (Claude di Manu) Tutte le armi piene (cassa delle munizioni, geniere). */
	void RefillAmmo();
	int32 GiveItem(int32 Item, int32 N);
	EyeItems::FInventory& GetInv() { return Inv; }
	const EyeItems::FInventory& GetInv() const { return Inv; }
	bool HasUpgrade(int32 Recipe) const { return (Upgrades & (1u << Recipe)) != 0; }
	bool OwnsPower(int32 Power) const { return (PowersOwned & (1u << Power)) != 0; }
	int32 GetPower() const { return CurrentPower; }
	int32 GetPowerLevel() const { return PowerLevel; }
	float GetPowerCooldown() const { return PowerCD[FMath::Clamp(CurrentPower, 0, 11)]; }
	float GetPowerCooldownOf(int32 Pw) const { return PowerCD[FMath::Clamp(Pw, 0, 11)]; }
	/** ENERGIA dei poteri: una barra sola (0..100) che si ricarica da sola e con le uccisioni. */
	float GetPowerEnergy() const { return PowerEnergy; }
	float GetEnergyFlash() const { return EnergyFlash; }
	bool CanAffordPower(int32 Pw) const { return PowerEnergy >= CastCost(Pw) && PowerCD[FMath::Clamp(Pw, 0, 11)] <= 0.f; }
	// POTENZIAMENTI (Claude di Simo): ogni potere cresce usandolo. Rango 0..3; ogni rango e' piu' forte e costa meno, al III un effetto suo.
	static constexpr int32 MaxPowerRank = 3;
	int32 GetPowerRank(int32 Pw) const { return PowerRank[FMath::Clamp(Pw, 0, 11)]; }
	float GetPowerXP(int32 Pw) const { return PowerXP[FMath::Clamp(Pw, 0, 11)]; }
	static float RankXP(int32 Rank);   // esperienza che serve per arrivare a quel rango
	float GetRankProgress(int32 Pw) const;   // 0..1 verso il prossimo rango
	float CastCost(int32 Pw) const { return EyeItems::PowerCost(Pw) * (1.f - 0.12f * GetPowerRank(Pw)); }
	float PowerLv(int32 Pw) const { return (float)(PowerLevel + GetPowerRank(Pw)); }   // la forza di quel potere
	void GainPowerXP(int32 Pw, float Amount);
	const FString& GetRankUpText() const { return RankUpText; }
	float GetRankUpTime() const { return RankUpTime; }
	FLinearColor GetRankUpColor() const { return RankUpColor; }
	static const TCHAR* RankPerk(int32 Pw);   // cosa fa in piu' al rango III
	void AddPowerEnergy(float E) { PowerEnergy = FMath::Clamp(PowerEnergy + E, 0.f, 100.f); }
	/** POTERI STILE BIOSHOCK: la mano al posto dell'arma (Q), la ruota dei poteri (tieni Q). */
	bool IsPowerHand() const { return bPowerHand; }
	bool IsPowerWheelOpen() const { return bPowerWheelOpen || bCarWheel; }
	/** (Claude di Simo) LA RUOTA DEI VEICOLI (tieni T; Terra/EyeVehicleCall). */
	bool IsCarWheelOpen() const { return bCarWheel; }
	int32 GetCarPick() const { return CarPick; }
	float GetCarWait() const;
	void CallVehicle(int32 Ride);
	void VehicleCalled(int32 Ride, uint8 Code, float Meters);
	int32 GetPowerWheelPick() const { return PowerWheelPick; }
	void SetPowerHand(bool bOn);
	/** ATTERRAGGIO: il nome del pianeta in grande, per qualche secondo (solo i pianeti, niente nomi delle zone). */
	void ShowPlanetTitle();
	float GetTitleAlpha() const { return TitleTime < 0.f ? 0.f : (TitleTime < 1.f ? TitleTime : (TitleTime > 4.5f ? FMath::Max(0.f, (6.f - TitleTime) / 1.5f) : 1.f)); }
	const FString& GetTitleName() const { return TitleName; }
	const FString& GetTitleSub() const { return TitleSub; }
	float GetShieldTime() const { return ShieldTime; }
	float GetCastFlash() const { return CastFlash; }
	float GetEyeVision() const { return EyeVision; }
	void SeeThrough(float Seconds) { EyeVision = FMath::Max(EyeVision, Seconds); }   // (Claude di Simo) il Tempio dell'Occhio
	bool IsTorchOn() const { return bTorchOn; }
	/** Si puo' fabbricare? Ritorna "" se si', altrimenti perche' no. */
	FString CraftProblem(int32 Recipe) const;
	bool Craft(int32 Recipe);
	bool Buy(const EyeItems::FOffer& Offer);
	bool Sell(int32 Item, int32 N);
	// menu
	EEyeMenu GetMenu() const { return Menu; }
	bool IsInMenu() const { return Menu != EEyeMenu::None; }
	void OpenMenu(EEyeMenu M, AEyeTerraEnemy* Trader = nullptr);
	void CloseMenu();
	AEyeTerraEnemy* GetTrader() const { return TradePartner.Get(); }
	int32 MenuTab = 0;
	// costruzione
	bool IsBuilding() const { return bBuildMode; }
	int32 GetBlueprint() const { return Blueprint; }
	void SetBlueprint(int32 B);
	/** Dal menu del ragno: scegli il progetto ed entra in costruzione. */
	void StartBuilding(int32 B);
	/** Dal menu del ragno: il potere che usi con Q. */
	void SelectPower(int32 P);
	/** 4 POTERI EQUIPAGGIATI (Claude di Simo): solo questi vanno nella ruota, sul tastierino 1-4 e con T / rotella. */
	static constexpr int32 NumEquip = 4;
	int32 GetEquipped(int32 Slot) const { return Equipped[FMath::Clamp(Slot, 0, NumEquip - 1)]; }
	int32 EquipSlotOf(int32 Pw) const;   // -1 se non e' equipaggiato
	bool IsEquipped(int32 Pw) const { return EquipSlotOf(Pw) >= 0; }
	/** Mette quel potere in quel posto; se era gia' in un altro posto i due si scambiano. */
	void EquipPower(int32 Slot, int32 Pw);
	/** I 4 POTERI INIZIALI scelti nell'editor del personaggio (StartPower0..3 in GameUserSettings). */
	void ApplyStartPowers();
	/** (Claude di Simo) I POTERI SALVATI: ranghi, livello e i 4 scelti restano alla partita dopo (Terra/EyePowerSave.cpp). */
	void SavePowers();
	void LoadPowers();
	void ForgetPowers();   // NUOVA PARTITA
	void TickPowerSave(float Dt);
	bool PowerSaveOn() const;
	bool bPowersDirty = false;
	float PowerSaveTimer = 0.f;
	int32 MenuEquipSlot = 0;   // nel menu POTERI: il posto che stai cambiando
	/** L'armadio: indossa un vestito (se non e' tuo, il ragno lo cuce per i denti). */
	bool WearOutfit(int32 O);
	int32 GetOutfit() const { return Outfit; }
	bool OwnsOutfit(int32 O) const { return (OutfitsOwned & (1u << O)) != 0; }
	/** (Claude di Simo) il visore da pilota (EyeVisors): 0 nessuno. Si salva nelle impostazioni ("Visor"). */
	int32 GetVisor() const { return Visor; }   // adesso e' LA CLASSE (1..3): FEyeAvatar::KindName
	void SetVisor(int32 V);
	/** La classe che vale adesso: 1..3, o 0 per il corpo e le armi di prima (i Seguaci nella campagna). */
	int32 GetKind() const;
	/** Le tre armi della classe: 1..3 nella guerra eterna, 0 dove restano gli otto attacchi di prima (la campagna). */
	int32 KitKind() const;
	/** Ripara un veicolo o cura un compagno, anche su un altro computer. */
	void MendActor(AActor* Who, float Much, const FVector& At);
	/** Segna un bersaglio: prende piu' danni da chi l'ha segnato. */
	void TagFoe(AActor* Who, float Secs, bool bTell = true);   // bTell: lo dice anche alla squadra
	float TagBonus(const AActor* Who) const;
	/** (Claude di Simo) rilegge l'aspetto scelto nell'editor del personaggio (dal menu di pausa). */
	void ReloadLook();
	/** I colori scelti anche sulle mani e sulle gambe in prima persona. */
	void PaintFirstPerson();
	/** Si puo' guidare una nave? Senza visore: avviso grande e false. */
	bool CheckPilotVisor();
	bool GetBuildGhost(FVector& OutPos, FVector& OutSize, bool& bOutOk) const;
	// cosa c'e' davanti
	const FString& GetUsePrompt() const { return UsePrompt; }
	/** Risvegliarsi dopo la morte: al letto (se c'e'), con meta' dello zaino. */
	void Respawn();
	/** (Claude di Simo) IL RICHIAMO (K tenuto 3 s): il faro della fazione ti riporta nella capitale, la nave torna da sola. */
	void RecallToCapital();
	float RecallHold = 0.f;
	double RecallReadyAt = 0.0;
	/** (Claude di Manu) CAMBIO DI FAZIONE a partita iniziata: la fazione nuova e' gia' scelta (UEyeSessions::SetFaction);
	 *  si riparte da zero (punti, missioni, armi di base) nella capitale della fazione nuova. false: non ora (in navetta). */
	bool RestartAsFaction();
	/** All'inizio, nella metro: il fuoco, il letto nella tenda, il baule. */
	void MakeStartCamp();
	bool bCampMade = false;
	/** Il punto dove si rinasce senza letto. */
	FVector GetBirthPoint() const { return BirthPoint; }
	/** La nave e' esplosa nello spazio: si muore (lo zaino non resta nel vuoto) e si rinasce nella base della fazione. */
	void DieInSpace(const FVector& From) { bSpaceDeath = true; Die(From); }
	/** (Claude di Simo) prove: morire qui (come un colpo mortale). */
	void UpdateUiTest();
	void UpdateRideTest();
	void UpdateDuoTest();   // (Claude di Simo) -EyeDuoTest: le novita' in due
	void UpdateShipShotTest();
	void DebugDie() { Die(GetActorLocation() + FVector(200.f, 0.f, 0.f)); }
	/** (Claude di Simo) prove: la telecamera messa a mano (ogni fotogramma), per fotografare la cabina e il pilota. */
	/** (Claude di Simo) la cabina di un gigante o di una corazzata: gli occhi li' (o da fuori, bExternal), senza arma in mano. */
	void SetSeatCam(bool bOn, const FVector& At = FVector::ZeroVector, bool bExternal = false, const FRotator& Rot = FRotator::ZeroRotator) { bSeatCam = bOn; SeatCamAt = At; bSeatCamExternal = bExternal; SeatCamRot = Rot; }
	bool bRideCam = false;   // (Claude di Simo) la terza persona nei veicoli (Terra/EyeVehicle::ChaseEye)
	bool bSeatCam = false;
	bool bSeatCamExternal = false;
	bool bSeatCamHid = false;
	FVector SeatCamAt = FVector::ZeroVector;
	FRotator SeatCamRot = FRotator::ZeroRotator;
	void DebugCamera(bool bOn, const FVector& At = FVector::ZeroVector, const FRotator& Look = FRotator::ZeroRotator) { bDebugCam = bOn; DebugCamAt = At; DebugCamLook = Look; }
	bool bDebugCam = false;
	/** (Claude di Simo) LA MODALITA' FOTO (Net/EyePhotoMode.cpp): da fuori, corpo intero, niente arma davanti. */
	void PhotoBegin();
	void PhotoEnd();
	void PhotoHideMe(bool bHide);
	/** (Claude di Simo) il corpo intero nella pausa, che respira anche col mondo fermo (dopo PhotoBegin). */
	void MenuBody(float Dt);
	bool bPhotoMode = false;
	bool bPhotoHide = false;
	uint8 PhotoViewWas = 0;   // 1 a piedi in terza, 2 nave-casa in terza, 4 navetta dalla cabina
	FVector DebugCamAt = FVector::ZeroVector;
	FRotator DebugCamLook = FRotator::ZeroRotator;
	/** Apre una cassa (blocco): il bottino nello zaino, il resto per terra. */
	void LootCrate(const FIntVector& V, uint8 Type, bool bBroken);
	/** Il bottino trovato finora (per le prove e il ragno). */
	int32 CratesOpened = 0;
	int32 Crafted = 0;

	/** Per i test: guida automatica (niente tastiera). */
	bool bScripted = false;
	FEyeSurvivorInput Scripted;
	bool bGodMode = false;
	void SetView(float InYaw, float InPitch) { Yaw = InYaw; Pitch = InPitch; }
	void Teleport(const FVector& Feet);
	void DebugJump() { Vel.Z = 620.f; MoveState.bGround = false; }
	/** (Claude di Manu) LA CAPSULA: il terreno asciutto piu' vicino sotto di te, e ci scendi frenando. false: solo mare. */
	bool PodToGround();
	bool bPodFall = false;
	/** (Claude di Simo) lasciato dal mezzo che ti ha portato (Terra/EyeFrontDrop). */
	void DropFrom() { Vel = FVector(0.f, 0.f, -200.f); bPodFall = true; }
	float DeckLeft = -100.f;   // (Claude di Manu) quando sei stato l'ultima volta su una nave: se cadi di sotto ti prende la capsula
	/** A bordo della nave che decolla: niente gravita', ti porta lei. */
	void SetRiding(bool b) { bRiding = b; Vel = FVector::ZeroVector; }
	/** (Claude di Simo) dopo la missione iniziale: la fazione scelta nel campo dei generali, si rinasce nella sua capitale. */
	void BeginAfterIntro();
	bool IsRiding() const { return bRiding; }
	/** Al volante (jeep, auto, carro): ti porta il veicolo, le armi in tasca. */
	void SetDriving(class AEyeVehicle* V);
	class AEyeVehicle* GetDriving() const { return Driving.Get(); }
	/** (Claude di Simo) PASSEGGERO: seduto al posto Seat (1..) di un veicolo guidato da un altro (null: scendi). */
	void SetPassenger(class AEyeVehicle* V, int32 Seat);
	class AEyeVehicle* GetPassengerOf() const { return PassengerOf.Get(); }
	int32 GetPassengerSeat() const { return PassengerSeat; }
	/** Sul carro, al posto del cannoniere: torretta e cannone sono suoi. */
	bool IsTankGunner() const;

	// --- RETE (Net/EyeNet): ogni computer comanda il suo giocatore; gli altri sono "copie" ---
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Uno sparo di questo giocatore, visto dagli altri (traccianti, vampata, suono). */
	UFUNCTION(NetMulticast, Unreliable) void Multicast_Shot(const FEyeNetShot& Shot);
	/** Dove sono e cosa faccio, 20 volte al secondo (chi gioca -> server -> tutti). */
	UFUNCTION(Server, Unreliable) void Server_Pose(const FEyeNetPose& P);
	/** (Claude di Simo) SELVA: gli alberi con gli occhi mi hanno visto. */
	UFUNCTION(Server, Reliable) void Server_ForestSaw();
	/** Vero: questo e' un altro giocatore, copiato dalla rete. */
	bool IsRemoteCopy() const { return bRemote; }
	/** L'ultima posa arrivata dalla rete (solo per gli altri giocatori). */
	const FEyeNetPose& GetPose() const { return Pose; }
	bool HasBody() const { return Avatar.IsBuilt(); }
	/** La testa (per il nome sopra la copia). */
	FVector GetNameAnchor() const;
	/** Braccia e gambe perse (EyeLimb). */
	uint8 GetLostLimbs() const { return LostLimbs; }
	/** La fazione (EyeFaction): la sceglie chi gioca nel menu; per gli altri arriva con la posa. */
	uint8 GetFaction() const { return Faction; }
	/** FASE C: la meta scelta nel telefono (EyePhone::EKind, Id). */
	uint8 GetPhoneKind() const { return PhoneKind; }
	int32 GetPhoneId() const { return PhoneId; }
	void SetPhoneTarget(uint8 Kind, int32 Id) { PhoneKind = Kind; PhoneId = Id; }
	/** La ruota delle armi (tenendo la rotella del mouse): aperta? quale arma indica? */
	bool IsWheelOpen() const { return bWheelOpen; }
	int32 GetWheelPick() const { return WheelPick; }
	/** RUOTA: un'arma per tipo; dalla ruota cambi modello dentro la famiglia (pistole, fucili, precisione...). */
	void CycleFamily(int32 Slot, int32 Dir);
	/** Che modello della famiglia hai in quel posto (Index 1..Count). */
	void GetFamilyInfo(int32 Slot, int32& OutIndex, int32& OutCount) const;
	/** Un cannone della nave-casa sparato a mano: gli altri vedono la palla. */
	void SendCannonShot(const FVector& Muzzle, const FVector& Velocity);
	/** La siringa e la rinascita riattaccano tutto. */
	void RestoreLimbs();

	// --- L'ABILITA' DELLA FAZIONE E L'ARSENALE (Terra/EyeArsenal) ---
	/** Mette un'arma dell'arsenale nel suo posto (-1: rimette quella di base del posto Slot). */
	bool EquipArsenal(int32 Weapon, int32 Slot = -1);
	/** Sei sulla nave-casa (o a due passi)? Li' si cambia l'arsenale. */
	bool IsAtShip() const;
	float GetAbilityCooldown() const { return AbilityCD; }
	float GetAbilityTime() const { return AbilityTime; }
	bool IsCloaked() const { return Faction == 2 && AbilityTime > 0.f; }
	float GetJetFuel() const { return JetFuel; }
	/** L'editor della nave (AEyeTerraBase): si vola libero, niente armi. */
	void SetShipEditing(bool b) { bShipEditing = b; Vel = FVector::ZeroVector; RefreshViewModel(); }
	/** Le scelte del menu NUOVA PARTITA (classe, vestito, editor della nave all'inizio). */
	void ApplyStartChoices();
	/** Il cannocchiale del cassero: F lo prende e lo lascia (anche muovendosi). */
	void ToggleSpyglass() { bSpyglass = !bSpyglass; }
	bool IsSpyglass() const { return bSpyglass; }
	bool IsShipEditing() const { return bShipEditing; }
	/** (Claude di Simo) Negli EDITOR (hangar/editor della nave, menu iniziale col personaggio): i nemici non ti attaccano e non ti coprono la visuale. */
	bool IsInEditor() const;
	/** Sul PIANETA DI CASA della tua fazione (Terra = Seguaci, Corona = Fedeli, Ossario = Fnord). */
	bool IsOnHomePlanet() const;
	/** Al sicuro dai nemici: negli editor o sul pianeta di casa. I nemici non ti scelgono come bersaglio e i loro colpi non fanno male. */
	// (Manu) la guerra galattica: casa non e' piu' sicura se il nemico ci e' sbarcato (Terra/EyeWar.cpp)
	bool IsSafeFromEnemies() const { return IsInEditor() || (IsOnHomePlanet() && EyeWarHomeSafe(this)); }

private:
	// rete
	UPROPERTY(Replicated) FEyeNetPose Pose;
	UPROPERTY() TObjectPtr<class UCapsuleComponent> HitBox;
	FEyeAvatar Avatar;
	bool bNetDecided = false;
	bool bRemote = false;
	float PoseClock = 0.f;
	FVector RemoteLastPos = FVector::ZeroVector;
	TWeakObjectPtr<AActor> LastHitBy;
	void DecideNetRole();
	void BecomeLocal();
	/** La base della propria fazione: dove si nasce (vedi FGenerator::FactionBases). */
	void ChooseBirthPoint();
	void BecomeRemote();
	void TickRemote(float Dt);
	void SendPose(float Dt);
	void SendShot(uint8 GunId, const FVector& Muzzle, const TArray<FVector>& Ends);
	// braccia e gambe
	uint8 LostLimbs = 0;
	uint8 BareParts = 0;   // (Claude di Simo) i gusci saltati: li' il prossimo colpo stacca
	float BareAt[7] = { -9.f, -9.f, -9.f, -9.f, -9.f, -9.f, -9.f };   // quando
	float ShellHurt[7] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	/** Un colpo sul pezzo Part (0..3 arti, 4 testa, 5 petto, 6 schiena): vero se il guscio c'era ancora, o e' appena saltato. */
	bool HurtShell(int32 Part, float Damage);
	// (Claude di Manu) i buchi a cubetti sul corpo (Net/EyeWounds.cpp)
	TArray<uint32> Holes;
	float HoleCloseIn = 0.f;
	void AddHole(const FVector& World, float Damage);
	void TickHoles(float Dt);
	void HolesTest(float Dt);
	uint8 Faction = 0;
	bool bWheelOpen = false;
	FVector2D WheelAim = FVector2D::ZeroVector;
	int32 WheelPick = -1;
	float LimbHealth[4] = { 45.f, 45.f, 45.f, 45.f };
	void HurtLimb(int32 Limb, float Damage);
	void LoseLimb(int32 Limb);
	void ApplyLimbsToInput();

	TWeakObjectPtr<class AEyeVehicle> Driving;
	TWeakObjectPtr<class AEyeVehicle> PassengerOf;
	int32 PassengerSeat = 0;
	float PassengerTime = 0.f;
	float PassengerEyeH = 160.f;
	void UpdatePassenger(float Dt);
	void ReadInput(float Dt);
	void UpdateMovement(float Dt);
	void UpdateCamera(float Dt);
	void UpdateWeapon(float Dt);
	void UpdateViewModel(float Dt);
	void UpdateGrenades(float Dt);
	void UpdateExecution(float Dt);
	void Fire();
	/** (Claude di Simo) GLI ATTACCHI DI FAZIONE (Terra/EyeFactionShot): Fnord e Fedeli non hanno armi, i posti 1-8 sono sputi e magie. */
	bool NoGuns() const { return Faction == 1 || Faction == 2 || (IsRobot() && !bRobotGuns); }
	/** (Claude di Simo) I ROBOT DEI SEGUACI (Terra/EyeRobotArms.cpp): un Seguace con una classe; le armi stanno nel braccio destro. */
	bool IsRobot() const { return Faction == 0 && GetKind() > 0; }
	/** (Claude di Manu) i robot impugnano armi vere, una per ogni attacco della classe (Terra/EyeRobotGuns.cpp). */
	void DressRobot();
	bool bRobotGuns = false;
	float HammerT = 1.f;          // da quanto il maglio e' partito
	void HammerPose(FVector& Off, FRotator& Rot);
	int32 BodyGun() const;        // che arma fa vedere il corpo intero (FEyeAvatarIn::Gun)
	FEyeMorphArms Morph;   // (Claude di Simo) le armi che si trasformano
	void BuildFpDrum();
	void UpdateFpDrum(float Dt);
	void ArmPose(int32 s, FVector& At, FRotator& Rot) const;
	void CastArm(const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& NetEnds, bool& bHit, bool& bKill);
	void ArmLook(const EyeFactionShot::FAttack& A, const FVector& Muzzle, const FVector& End, int32 Pellet);
	bool FriendRide(const class AEyeVehicle* V) const;
	void UpdateTags(float Dt);
	struct FTagged { TWeakObjectPtr<AActor> Who; float Until = 0.f; };
	TArray<FTagged> Tagged;
	float TagTick = 0.f, DrumTurn = 0.f, DrumOut[3] = { 1.f, 0.f, 0.f };
	int32 PourCount = 0, LookKind = -1, KitSeen = -1;
	FIntVector PourBase = FIntVector::ZeroValue, PourSide = FIntVector(1, 0, 0);   // il muro che si rapprende
	float PourUntil = 0.f;
	void PourWall(const FVector& Spot);
	TWeakObjectPtr<USceneComponent> FpDrum, FpArm[3];
	friend class AEyeTripRide;     // a bordo dei mezzi di squadra (Terra/EyeTripRide.cpp)
	friend class AEyeTripGate;     // anelli, nidi, aureole (Terra/EyeTripGate.cpp)
	friend struct FEyeTrip;        // i viaggi nello spazio delle fazioni (Terra/EyeFactionTrip.cpp)
	friend struct FEyeClassKit;    // le armi delle classi che volano (Terra/EyeClassKit.cpp)
	friend struct FEyeClassWork;   // le abilita' delle classi (Terra/EyeClassWork.cpp)
	void TakeAttacks(int32 F);
	FVector RiteMuzzle() const;
	void CastPellet(const FEyeGun& G, const FVector& Muzzle, const FVector& Eye, const FVector& Dir, int32 Pellet, TArray<FVector>& NetEnds, bool& bHit, bool& bKill);
	void RiteHeard(const struct FEyeNetShot& Shot);
	void UpdateBlobs(float Dt);
	void RitePose(int32 s, FVector& At, FRotator& Rot) const;
	void RiteTest();
	void CallTest();
	bool bCarWheel = false;
	int32 CarPick = -1;
	float PadCast = 0.f;
	float CarHeld = -1.f, CarReadyAt = -1.f;
	FVector2D CarAim = FVector2D::ZeroVector;
	/** Un colpo dritto: 0 niente, 1 un blocco, 2 qualcuno, 3 qualcosa di grosso (veicolo, nave), 4 una caserma o uno schermo. Da' lui il danno di G. */
	int32 StrikeRay(const FVector& Eye, const FVector& Dir, float Range, const FEyeGun& G, bool bHitBlocks, const TArray<AActor*>& Skip, FVector& End, FVector& VNormal, bool& bAnyKill, AActor*& OutWho);
	struct FAcidBlob { FVector Pos, Vel; float Damage = 0.f, Pool = 0.f, Life = 5.f, Boom = 0.f; bool bOnlyShow = false; };
	TArray<FAcidBlob> Blobs;
	bool bRites = false, RiteHand = true, bNoFinish = false;
	float RiteKick[2] = { 0.f, 0.f };
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RiteOrb[2];
	void StartReload();
	void DoKick();
	void ThrowGrenade();
	void SwitchTo(int32 Index);
	void Footstep(float Volume);
	void Die(const FVector& From);
	void BuildViewModel();
	/** Le armi: visibile solo quella in mano (mai due insieme), in rendering "prima persona" (non entrano nei muri). */
	void RefreshViewModel();
	/** Il corpo intero: guardando in basso vedi gambe e bacino, il resto fa solo l'ombra. Cammina, si accovaccia, scivola. */
	void BuildBody();
	void UpdateBody(float Dt);
	UPROPERTY() TObjectPtr<USceneComponent> BodyRoot;
	USceneComponent* BodyLegs = nullptr;
	USceneComponent* BodyPelvis = nullptr;
	USceneComponent* BodyTorso = nullptr;
	USceneComponent* BodyHip[2] = { nullptr, nullptr };
	USceneComponent* BodyKnee[2] = { nullptr, nullptr };
	USceneComponent* BodyAnkle[2] = { nullptr, nullptr };
	USceneComponent* BodyArm[2] = { nullptr, nullptr };
	float LegPhase = 0.f, LegAmp = 0.f, LegYaw = 0.f, BodyCrouch = 0.f;
	USceneComponent* Part(USceneComponent* Parent, const FVector& Loc, const FRotator& Rot = FRotator::ZeroRotator);
	UStaticMeshComponent* Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Rough = 0.6f, float Metal = 0.f, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void BuildHands(USceneComponent* Gun, const FVector& Grip, const FVector& Fore, float ForeR);
	// FAZIONI: armi, braccia e corpo diversi per Seguaci (tecnologia), Fedeli (occulto), Fnord (bio-insetto)
	uint8 BuildTag = 0;
	TArray<FEyeSkinRec> SkinRecs;
	TArray<TPair<TWeakObjectPtr<USceneComponent>, uint8>> HandBones;   // 0 mano destra, 1 avambraccio destro, 2 mano sinistra, 3 avambraccio sinistro
	TArray<TWeakObjectPtr<USceneComponent>> FactionExtras;
	// (Claude di Manu) LE GAMBE IN PRIMA PERSONA coi modelli: le zampe del ragno Fnord (animate in UpdateBody) e le scatole nascoste
	TArray<TWeakObjectPtr<USceneComponent>> FpSpiderLegs;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> FpLegHidden;
	void ApplyFpLegs(int32 F);
	int32 LookFaction = -1;
	// (Claude di Simo) I MODELLI UNICI DELLE ARMI DELL'ARSENALE (Terra/EyeGunModels.cpp): il modello base del posto
	// si nasconde e al suo posto c'e' quello dell'arma (mani e linea di mira restano dove sono)
	void RebuildGunKit(int32 Slot);
	void ShowBaseGun(int32 Slot, bool bShow);
	void UpdateGunKits(float Dt);
	int32 GunOfBody(int32 Body) const;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> GunKits;
	TArray<TArray<TWeakObjectPtr<UPrimitiveComponent>>> KitHidden;
	TArray<FVector> BaseMuzzle;
	float KitCheck = 0.f;
	TArray<TWeakObjectPtr<USceneComponent>> KitSpin, KitSlide;   // i pezzi che si muovono: il tamburo o le canne che girano, la pompa che scorre
	TArray<FVector> KitSlideAt;
	TArray<TWeakObjectPtr<USceneComponent>> KitMag;   // (Claude di Manu) il caricatore, che esce e rientra ricaricando
	TArray<FVector> KitMagAt;
	/** (Claude di Manu) LE MANI CHE LAVORANO (Terra/EyeGunHands.cpp): caricatore, cartucce, otturatore, pompa, e l'arma che si rigira quando stai fermo. */
	void AnimateGunHands(float Dt);
	TMap<TWeakObjectPtr<USceneComponent>, FTransform> HandHome;
	TWeakObjectPtr<UStaticMeshComponent> HandShell;
	float InspectTime = 0.f, IdleTime = 0.f, KickYaw = 0.f, KickYawV = 0.f, KickRoll = 0.f, KickRollV = 0.f, KickSide = 0.f;
	float KitSpinSpeed = 0.f, KitSpinAngle = 0.f;
	float GunShowcaseYaw = 0.f;   // la prova -EyeGunModelTest mostra l arma di fianco
	int32 PowerExtrasStart = 0;
	/** (Claude di Manu) le mani in prima persona fatte in Blender (/Game/Modelli/SM_FP<N|O|V>_*): al posto delle scatole. */
	void ApplyFpHands(int32 F);
	/** (Claude di Simo) le mani in prima persona col guscio saltato: stesse giunture, si cambia solo il modello. */
	void ShowFpBare();
	uint8 FpBareShown = 0;
	float ScytheRest[2] = { 0.f, 0.f };   // le falci basse ai lati (0 giu' .. 1 al loro posto)
	float SpitRaise = 0.f;   // (Claude di Manu) quanto le braccia che sputano sono alzate
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SpitDrop[2];
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SpitArm[2];   // la zampa intera che sputa, con le sacche (Tools/spruzzi_blender.py)
	void ShowSpitArm(int32 i, bool bSpit);
	USceneComponent* FpHand(USceneComponent* Parent, const TCHAR* S, const FVector& At, const FQuat& Q, float Scale, bool bMirror, const float Curl[4], float Thumb, float ArmPitch, float ArmYaw, float ArmLen = 0.5f, bool bWrap = false);
	/** (Claude di Manu) come si tiene il piccone; per le prove -EyePresa=n_n_n... (x = lascia com'e'). */
	/** (Claude di Manu) LE BRACCIA INTERE in prima persona: da ogni mano sull'arma al gomito e alla spalla, che sta fuori dallo schermo. */
	void UpdateFpArms();
	struct FFpArm { TWeakObjectPtr<USceneComponent> Hand, Fore, Upper; bool bRight = false; bool bUp = false; FVector Shift = FVector::ZeroVector; };
	TArray<FFpArm> FpArms;
	static float Presa(int32 i);   // dove iniziano, in FactionExtras, i pezzi di fazione della mano dei poteri
	void ApplyFactionLook(int32 F);
	void UpdateFactionLook();
	bool bSeaColumn = true;   // sotto i piedi c'e' il mare (non una buca sulla terraferma)
	float SeaCheck = 0.f;
	UStaticMeshComponent* Cyl(USceneComponent* Parent, const FVector& Loc, float Len, float Dia, const FLinearColor& Color, float Rough = 0.5f, float Metal = 0.f, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator);
	/** Dove appare sullo schermo un punto dell'arma (disegnata col suo campo visivo), al campo visivo della camera. */
	FVector GunToView(const FVector& WorldPos) const;
	static constexpr float GunFov = 70.f;
	AEyeTerraEnemy* FindExecuteTarget() const;
	// sopravvivenza
	void UpdateLife(float Dt);
	void UpdateMenus(float Dt);
	void UpdateBuild(float Dt);
	void UpdatePowers(float Dt);
	void UpdateUse(float Dt);
	void DoUse();
	void UsePower();
	void UseMedkit();
	void Swing();
	void UpdateSwing(float Dt);
	EEyeUse FindUse(AActor*& OutActor, FIntVector& OutVoxel) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> ViewRoot;
	UPROPERTY() TObjectPtr<USceneComponent> Boot;
	UPROPERTY() TObjectPtr<USceneComponent> LeftArm;
	UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleLight;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GrenadeMeshes;
	UPROPERTY() TObjectPtr<UAudioComponent> Heartbeat;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SleeveParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GloveParts;
	int32 Outfit = 0;
	uint32 OutfitsOwned = 1;
	void ApplyOutfit();
	int32 Visor = 1;   // la classe, 1..3
	/** (Claude di Simo) il segno della fazione (EyeMarks), dall'editor del corpo. */
	int32 Mark = 0;
	/** (Claude di Simo) l'aspetto unico (Net/EyeStyle.h) e quello con cui e' stato fatto il corpo. */
	uint32 Style = 0, SelfBodyStyle = 0;
	/** (Claude di Simo) il tuo corpo, visto da fuori (vista della nave da dietro): seduto in cabina col visore. */
	UPROPERTY() TObjectPtr<USceneComponent> SelfBodyRoot;
	bool bSelfBodyBuilt = false;
	bool bTestCrouch = false, bTestWalk = false;   // solo per le prove: resta accovacciato
	float BodyQuiet = 0.f;   // ogni tanto si controlla che il corpo in prima persona non faccia ombra (la fa quello vero)
	bool bFreeLookShown = false;
	int32 SelfBodyLook = -1;   // vestito/classe/visore con cui e' stato fatto (se cambiano si rifa')
	void UpdateSelfBody(float Dt);

	FEyeSurvivorInput In;
	FEyeGun Guns[NumGuns];
	// l'arsenale
	FEyeGun BaseGuns[NumGuns];
	FEyeGun GunsKept[NumGuns];   // le armi dei Seguaci, mentre si gioca con un'altra fazione
	bool bShipEditing = false;
	bool bAfterShip = false;
	bool bChoicesApplied = false;
	bool bStartEditorDone = false;
	float StartEditorTimer = -1.f;
	float Spyglass = 0.f;          // il cannocchiale sul cassero (0 spento, 1 tutto zoom)
	bool bSpyglass = false;
	float AbilityCD = 0.f;
	float AbilityTime = 0.f;
	float JetFuel = 1.f;
	/** (Claude di Simo) IL VOLO LENTO DEI FEDELI: quanto ne resta (0..1), si ricarica a terra. */
	float FloatFuel = 1.f;
	// (Claude di Manu) I MOVIMENTI NUOVI DELLE FAZIONI: il rampino di tela dei Fnord (J). La picchiata dei
	// Seguaci e le due armi dei Fedeli le ha tolte Simo
	bool bGrapple = false;
	FVector GrapplePt = FVector::ZeroVector;
	float GrappleT = 0.f;
	// (Claude di Manu) Terra/EyeFactionMoves.cpp
	float GrappleFly = 0.f, GrappleLen = 0.f, GrappleRope = 0.f, GrappleStuck = 0.f, GrappleSafe = -1.f;   // il filo vola, poi tira
	FVector GrappleVel = FVector::ZeroVector, GrappleLocal = FVector::ZeroVector;
	TWeakObjectPtr<AActor> GrappleOn;   // attaccato a un nemico, a un veicolo, a un gigante
	uint8 RemoteMove = 0;
	float MipClock = 0.f;
	void UpdateFactionJump(float Dt, bool bGround, bool bLocked, bool bDeck);
	bool ThrowWeb();
	void DropWeb(bool bLeap);
	void WebLine(const FVector& From, const FVector& To, float Tight, float Dt);
	// (Claude di Simo) IL VOLO DEI FNORD: vela di seta e sciame (Terra/EyeFnordFlight.cpp)
	bool bSwarm = false, bSail = false;
	float SwarmFuel = 1.f, SwarmOpen = 0.f, SwarmBite = 0.f, LastJumpTap = -10.f;
	FVector SwarmVel = FVector::ZeroVector;
	UPROPERTY() TObjectPtr<class UEyeSwarmBody> SwarmBody;
	void UpdateFnordFlight(float Dt, bool bGround, bool bCan);
	void DrawFnordFlight(float Dt, bool bIsSwarm, bool bIsSail, const FVector& Feet, const FQuat& Q, const FVector& Speed, bool bOwn);
	void SilkSail(const FVector& Feet, const FQuat& Q, float Dt);
	void EndSwarm(const TCHAR* Why);
	void FnordFlightTest(float Dt);
	/** (Claude di Simo) IL PICCONE DEI SEGUACI (Terra/EyeDig.cpp): apre buche vere, una galleria a ogni colpo. */
	bool Digs() const;
	int32 DigBlow(const FVector& At, const FVector& Normal, const FVector& Fwd);
	void DigTest(float Dt);
	int32 DigCount = 0;
	float DigSecs = 0.f;
	float DualKick = 0.f, DualKickV = 0.f, DualRoll = 0.f, DualRollV = 0.f, DualAlpha = 0.f;
	bool bDualGuns = false;
	bool bThirdPerson = false;   // (Manu) V: la vista da dietro, si vede il corpo intero (lo stesso che vede l'amico)
	FVector ThirdCam = FVector::ZeroVector;
	bool bThirdShown = false, bScopeHid = false;
	int32 DualFor = -1;
	int32 DualShot = 0;
	UPROPERTY() TObjectPtr<USceneComponent> DualRoot;
	void BuildDualGun();
public:
	bool IsDualGuns() const { return bDualGuns; }
	bool IsSwarm() const { return bSwarm; }
	float GetSwarmFuel() const { return SwarmFuel; }
	/** (Claude di Simo) il movimento della fazione in corso: 1 planata (Seguaci), 2 volo lento (Fedeli), 3 arrampicata (Fnord). */
	uint8 GetFactionMove() const { return FactionMove; }
	float GetFloatFuel() const { return FloatFuel; }
private:
	uint8 FactionMove = 0;
	EyeMotion::State FirstMotion;
	float SurfaceYaw=0.f, SurfaceReach=35.f;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GunAccents;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PickHead;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Blade;
	void UseAbility();
	void UpdateAbility(float Dt);
	void ApplyGunLook(int32 Slot);
	void SaveLoadout() const;
	void LoadLoadout();
	int32 Current = 1;
	int32 Grenades = 3;

	// Movimento
	FVector Vel = FVector::ZeroVector;
	FEyeMoveResult MoveState;
	float Yaw = 0.f, Pitch = 0.f;
	bool bCrouched = false, bSliding = false, bSprinting = false, bInWater = false;
	float CoyoteTime = 0.f, JumpBuffer = 0.f;
	float EyeHeight = 160.f;
	/** (Edward) al timone il personaggio si aggiorna DOPO la nave: la vista in plancia non resta indietro. */
	bool bTickAfterShip = false;
	float StepSmooth = 0.f;
	float LandDip = 0.f, LandDipVel = 0.f;
	float BobPhase = 0.f, BobAmount = 0.f;
	float StepDistance = 0.f;
	float FallSpeed = 0.f;
	float AirTime = 0.f;
	float SlideTime = 0.f;
	float Fov = 95.f;
	float Lean = 0.f;

	// Armi
	float FireCooldown = 0.f;
	float PumpTimer = 0.f;
	float ReloadTimer = 0.f;
	float ReloadPhaseDuration = 0.f;
	float SprintA = 0.f;
	float SprintRate = 0.f, SlidePose = 0.f, AirPose = 0.f;
	float StrafePose = 0.f, StrafeRate = 0.f;
	float ShellTimer = 0.f;
	float SwitchTimer = 0.f;
	float Kick = 0.f, KickVel = 0.f;
	float CurrentSpread = 1.f;
	// (Claude di Simo) mani piu' sciolte: il clic e il cambio d'arma dati un attimo prima non si perdono, l'arma messa via si ricarica da sola
	float FireBuf = 0.f, GunAway[NumGuns] = {};
	int32 NextGun = -1;
	float GunHeat = 0.f;                       // la Rotante e il Fascio: 0 freddi, 1 roventi
	float NeedleT = 0.f;                       // quanto e' carico l'ago della Regina
	float WebWait = 0.f, WebMax = 1.f, WebbedT = 0.f;   // la ragnatela: attesa; preso in quella di un altro
	float ClimbT = 0.f; FVector ClimbDir = FVector::ForwardVector;   // gli Fnord sul muro
	float AimAlpha = 0.f;
	float RecoilPitch = 0.f;
	// (Claude di Simo) IL CARATTERE DELLE ARMI (Terra/EyeGunFeel): di lato, e quanti colpi di fila
	float RecoilYaw = 0.f;
	int32 GunStreak = 0;
	void GunFeelTest(float Dt);
	// (Claude di Simo) in piedi sopra un gigante: lui cammina e ti porta (dove eri, visto dal gigante)
	TWeakObjectPtr<AActor> RideOn;
	FVector RideLocal = FVector::ZeroVector, RideFeet = FVector::ZeroVector;
	float FlashTime = 0.f;
	FVector2D SwayLag = FVector2D::ZeroVector;
	float KickTime = 0.f;
	bool bKickHit = false;
	float GrenadeAnim = 0.f;

	// Esecuzioni
	UPROPERTY() TObjectPtr<AEyeTerraEnemy> ExecTarget;
	float ExecTime = 0.f;
	int32 ExecStomps = 0;        // quanti attimi della mossa sono gia' passati
	// --- (Claude di Manu) IL CORPO A CORPO (Terra/EyeMelee.cpp): i colpi di E, le esecuzioni, le mani e la gamba ---
	int32 ExecStyle = 0, LastFin = -1;
	float KickHold = -1.f;
	bool bKickSent = false, bMealNear = false;
	FVector MealAt = FVector::ZeroVector;
	void KickKey(bool bPressed, bool bHeld, float Dt);
	void StartFatality(AEyeTerraEnemy* T);
	void UpdateMeal(float Dt);
	void FatalFX(uint8 What, const FVector& At, const FVector& Fwd, bool bDark);
	float ExecT = 0.f, ExecLen = 1.f, ExecHold = 0.f;
	bool bExecKilled = false;
	FVector ExecPush = FVector::ZeroVector;
	float MeleeTime = 0.f, MeleeLast = -9.f, MeleeHold = 0.f, MeleeUp = 0.f, MeleeStain = 0.f, MeleeSplash = 0.f, MeleeLook = 0.f;
	int32 MeleeMove = 0, MeleeSplashKind = 0, MeleeSeed = 0;
	bool bMeleeHit = false, bMeleeNext = false;
	TWeakObjectPtr<AEyeTerraEnemy> MeleeMark;
	UPROPERTY() TObjectPtr<USceneComponent> MeleeHand[4];   // sinistra a pugno, sinistra che afferra, destra a pugno, destra che afferra
	FVector MeleeAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FRotator MeleeRot[2] = { FRotator::ZeroRotator, FRotator::ZeroRotator };
	bool MeleeOpen[2] = { false, false };
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> MeleeGore;
	UPROPERTY() TObjectPtr<USceneComponent> Heart;
	UPROPERTY() TObjectPtr<USceneComponent> Trophy;
	struct FThrown { TWeakObjectPtr<USceneComponent> C; FVector Vel = FVector::ZeroVector; FRotator Spin = FRotator::ZeroRotator; float Time = 0.f; bool bRest = false; };
	TArray<FThrown> Thrown;
	// le braccia in piu': sei mani di luce (Fedeli), quattro zampe e i cheliceri (Fnord)
	UPROPERTY() TObjectPtr<USceneComponent> Extra[6];
	TWeakObjectPtr<USceneComponent> ExtraHand[6];
	int8 ExtraOpen[6] = { -1, -1, -1, -1, -1, -1 };
	int32 ExtraFor = 0;
	void CurlExtra(int32 i, bool bGrab);
	void BuildMeleeRig(const TCHAR* S);
	void StainHands(int32 Kind);
	void StartFinisher(AEyeTerraEnemy* T, int32 Which = -1);
	void EndFinisher();
	void FinisherBeat(AEyeTerraEnemy* T, uint8 What, const FVector& Fwd);
	void TakeTrophy(AEyeTerraEnemy* T, int32 Code);
	void DropTrophy(float Speed);
	void MeleeNet(int32 Limb);
	void Lunge();
	AEyeTerraEnemy* MeleeAimAt(float Reach) const;
	TWeakObjectPtr<AEyeTerraEnemy> MeleePull;
	float MeleePullT = 0.f;
	void UpdateMelee(float Dt);
	void MeleeCamera(FVector& Off, FRotator& Rot) const;
	bool PickPose(FVector& At, FRotator& Rot) const;
	float PoseMeleeRig(float Dt);
	// --- (Claude di Manu) IL CORPO UNICO: le braccia, il piccone e le mosse che vedi coi tuoi occhi sono le stesse che gli altri (e tu in
	//     terza persona) vedono sul corpo: lo stesso modello attaccato alle spalle (EyeMelee.cpp, in fondo) ---
	bool bRigOut = false;
	float RigRest = 1.f, RigPitch = 0.f, RigSay = 0.f;
	int32 RigSaid = -99;
	TWeakObjectPtr<AEyeTerraEnemy> RigFoe;
	void BuildPick();
	bool RigBusy() const;
	void SetRigOut(bool bOut);
	void PaintRig();
	void PlaceRig(const FQuat& Body, float Dt);
	void RootLegs(bool bOnBody);
	void UpdateRemoteRig(float Dt, struct FEyeAvatarIn& A);
	void RigNet(int32 Kind, int32 Index);
	void RigHeard(const struct FEyeNetShot& Shot);
	void SayPick(float Dt);
	void UpdateThrown(float Dt);
	void MeleeTest();
	/** Il colpo che prende tutto quello che sta nell'arco (piccone e pugni): quanti ne ha presi. */
	int32 MeleeSweep(float Dmg, float Reach, float FanK, bool bFist);

	struct FGrenade
	{
		FVector Pos;
		FVector Vel;
		float Fuse;
		UStaticMeshComponent* Mesh;
	};
	TArray<FGrenade> Live;

	// Vita
	float Health = 100.f;
	bool bDead = false;
	float DeadTime = 0.f;
	float LastHurt = -100.f;
	float DamageFlash = 0.f;
	FVector DamageFrom = FVector::ZeroVector;
	float WaterHurt = 0.f;
	float BuriedT = 0.f;   // (Claude di Simo) da quanto sei dentro il terreno o sotto il mondo
	float Trauma = 0.f;
	float ShakeTime = 0.f;
	float GlareAmount = 0.f;

	// Combo e messaggi
	int32 Score = 0, Combo = 0, Kills = 0;
	float ComboTimer = 0.f;
	FString ComboWord;
	float HitMarker = 0.f;
	bool bHitMarkerKill = false;
	FString Message;
	float MessageTime = 0.f;
	bool bMessageBig = false;

	bool bWorldReady = false;
	float ReadyWait = 0.f;
	float Time = 0.f;

	// Sopravvivenza
	EyeItems::FInventory Inv;
	uint8 PhoneKind = 0;
	int32 PhoneId = -1;
	uint32 Upgrades = 0;
	uint32 PowersOwned = 0xFFFu;   // TUTTI SBLOCCATI (chiesto): i dodici poteri
	int32 Equipped[4] = { EyeItems::P_Blink, EyeItems::P_Bolt, EyeItems::P_Fire, EyeItems::P_Frost };   // all'inizio: Salto, Fulmine, Fiamma, Gelo
	int32 CurrentPower = EyeItems::P_Blink;
	int32 PowerLevel = 1;
	int32 PowerRank[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	float PowerXP[12] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	FString RankUpText;
	float RankUpTime = 0.f;
	FLinearColor RankUpColor = FLinearColor::White;
	float PowerCD[12] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };   // ogni potere il suo tempo
	// la mano dei poteri
	bool bPowerHand = false;
	bool bPowerWheelOpen = false;
	FVector2D PowerWheelAim = FVector2D::ZeroVector;
	int32 PowerWheelPick = -1;
	float QHeld = -1.f;
	float CastAnim = 0.f;
	float HandRaise = 0.f;
	int32 HandShownPower = -1;
	TWeakObjectPtr<class AEyeTerraEnemy> SwarmTarget;
	float SwarmTime = 0.f;
	TArray<FVector4> FireBalls;   // FIAMMA: dove esplode (xyz) e fra quanto (w)
	// GELO, VORTICE, SCUDO, SANGUISUGA
	FVector VortexPos = FVector::ZeroVector;
	float VortexTime = 0.f;
	float ShieldTime = 0.f;
	TWeakObjectPtr<class AEyeTerraEnemy> DrainTarget;
	float DrainTime = 0.f;
	float CastFlash = 0.f;   // il bordo dello schermo del colore del potere, appena lanciato
	float HandSwap = 0.f;     // la mano che gira cambiando potere
	float CastLen = 0.35f;    // quanto dura il gesto del lancio (ogni potere il suo)
	float HandIdle = 0.f;     // ogni tanto la mano fa un gesto da sola
	// EDITOR: i nemici vicini spariscono dalla visuale (solo su questo schermo) finche' sei nell'editor
	TArray<TWeakObjectPtr<class UPrimitiveComponent>> EditorHidden;
	float EditorHideWait = 0.f;
	bool bSafeTestEditor = false;   // solo la prova -EyeSafeTest: fa finta di essere nell'editor
	bool bSafeTestAway = false;     // solo la prova -EyeSafeTest: fa finta di essere lontano da casa
	void UpdateEditorView(float Dt);
	float PowerEnergy = 100.f;
	float EnergyWait = 0.f;   // dopo un lancio la barra aspetta un attimo prima di risalire
	float EnergyFlash = 0.f;   // la barra lampeggia rossa quando non basta
	TArray<FEyePowerMark> PowerMarks;
	FString PowerComboText;
	float PowerComboTime = 0.f;
	FLinearColor PowerComboColor = FLinearColor::White;
	bool bVortexFire = false;   // TORNADO DI FUOCO: una fiamma e' finita nel vortice
	FString TitleName, TitleSub;
	float TitleTime = -1.f;
	float LastTitle = -100.f;
	float CamPrevYaw = 0.f, CamPrevSpd = 0.f, CamBank = 0.f, CamBankShip = 0.f;   // GAME FEEL: la camera della nave
	double HitStopUntil = 0.0;
	bool bLockOn = false;
	FVector LockPos = FVector::ZeroVector, LockVel = FVector::ZeroVector;
	TWeakObjectPtr<AActor> LockActor;   // la nave pirata (i caccia non sono attori: si seguono per posizione)
	UPROPERTY() TObjectPtr<USceneComponent> PowerHand;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PowerGlow;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> PowerFingers;
	UPROPERTY() TObjectPtr<USceneComponent> PowerOrb;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PowerMotes;   // le particelle del potere sulla mano (fiamme, brina, scintille...)
	void BuildPowerHand();
	void UpdatePowerHand(float Dt);
	void UpdateSwarm(float Dt);
	float EyeVision = 0.f;
	bool bTorchOn = false;
	UPROPERTY() TObjectPtr<USpotLightComponent> Torch;
	EEyeMenu Menu = EEyeMenu::None;
	TWeakObjectPtr<AEyeTerraEnemy> TradePartner;
	bool bBuildMode = false;
	int32 Blueprint = 0;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ghost;
	FString UsePrompt;
	EEyeUse UseKind = EEyeUse::None;
	TWeakObjectPtr<AActor> UseActor;
	FIntVector UseVoxel = FIntVector::ZeroValue;
	float SwingTime = 0.f;
	bool bSpaceDeath = false;   // morto nello spazio: si rinasce nella base della fazione, non nel letto
	bool bSwingHit = false;
	int32 SwingStyle = 0;               // (Claude di Manu) quale dei tre colpi
	float SwingHold = 0.f, SwingLast = -9.f;   // l'arma si pianta un attimo in quello che prende; quando e' partito l'ultimo colpo
	void SwingImpact(const FVector& At, const FVector& Fwd, const FLinearColor& Chip, bool bFlesh);
	FVector BirthPoint = FVector::ZeroVector;
	float BirthYaw = 0.f;
	int32 BirthFaction = 0;
	bool bRiding = false;
	FVector ShipCam = FVector::ZeroVector;   // la camera da fuori, alla plancia
	// (Claude di Manu) LA CAMERA DELLA NAVE CON LE MOLLE: gira dopo la nave (se ne vede il fianco in virata), resta indietro quando parte,
	// le viene addosso quando frena; in cabina la testa va dove la spinge l'accelerazione
	FQuat ShipCamQ = FQuat::Identity;
	float ShipCamBack = 0.f, ShipCamBackV = 0.f;
	FVector HeadG = FVector::ZeroVector, HeadGV = FVector::ZeroVector, HeadVel = FVector::ZeroVector;
	FVector HeadPush(float Dt, const FVector& ShipVel, const FQuat& ShipQ);
	// le mani del pilota sulla cloche e sulla manetta (solo dalla cabina, solo le tue)
	TWeakObjectPtr<USceneComponent> CabinHand[2];
	void UpdateCabinHands();
	bool bShipCamOn = false;
	bool bCockpitCam = false;   // (Edward) alla guida in prima persona: nella cabina sulla prua
};
