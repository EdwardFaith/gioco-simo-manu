// EYE IN THE SKY - TERRA: chi abita il pianeta.
//
// Corpi fatti di blocchi (niente modelli di Unreal): ogni pezzo (testa,
// braccio, gamba, zampa, tentacolo) ha la sua vita. Sparagli: i pezzi si
// staccano e volano, il moncone spruzza, senza gambe si striscia. Un colpo
// forte da vicino li fa a pezzi. Calcio (E) li butta a terra; a terra si
// giustiziano (F).
//
//  - MARGHERITE DOLENTI: sagome nere con la testa a margherita bianca.
//    Piangono fra le rovine. Non attaccano. Ucciderle non porta niente.
//  - PREDONI: margherite coi petali rossi e un fucile; sparano raffiche di
//    traccianti (si schivano), si spostano di lato.
//  - SQUARTATORI: predoni con la mannaia, corrono e saltano gli ostacoli.
//  - RAGNI D'ORO: metallo dorato, otto zampe, occhi rossi; si arrampicano sui
//    muri e saltano addosso. Sanguinano olio e scintille.
//  - ESSERI CELESTIALI: meduse-angelo alte dieci metri con l'aureola e un
//    occhio enorme. Volano. Caricano un raggio di luce che SCAVA il mondo.
//    Molto forti: servono granate, il fucile lungo, o scappare.
//  - SERAFINI: sei ali di fuoco attorno a una faccia che brucia. Picchiano dal
//    cielo, lanciano palle di fuoco, bruciano chi sta vicino.
//  - RUOTE (Ofanim): due anelli pieni d'occhi che girano uno nell'altro e
//    sparano spirali di luce. Gli occhi si possono cavare.
//  - BANDITI: uomini con la maschera antigas e il fucile. Negli avamposti
//    commerciano: non sparano se non spari tu (ma ricordano). In giro e nei
//    covi, sparano. I BRUTI sono grossi, corazzati, col fucile a pompa.
//  - SOPRAVVISSUTI: gente stracciata negli avamposti e nella metro. Alcuni
//    armati. Si possono RECLUTARE: ti seguono e combattono per te.
//  - MERCANTI: negli avamposti e nella metro. [F] per commerciare.
//
// FAZIONI (Team): 0 mostri, 1 banditi, 2 sopravvissuti, 3 i tuoi alleati,
// 4 celesti. I mostri e i celesti attaccano tutti; i banditi combattono i
// mostri e (se li hai provocati) te; gli alleati combattono chi ti e' ostile.
#pragma once

#include "Terra/EyeSpiderGait.h"
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeAlive.h"
#include "Terra/EyeBodyWeight.h"
#include "UObject/StrongObjectPtr.h"
#include "EyeTerraEnemy.generated.h"

class UStaticMeshComponent;
class AEyeSurvivor;

UENUM()
enum class EEyeEnemyKind : uint8
{
	Mourner,
	Raider,
	Cutter,
	Spider,
	Celestial,
	Bandit,
	Brute,
	Civilian,
	Trader,
	Seraph,
	Wheel
};

namespace EyeTeam
{
	enum : uint8 { Monsters = 0, Bandits = 1, Civilians = 2, Allies = 3, Celestials = 4,
		// i soldati delle tre fazioni (EyeFaction + 5): si fanno la guerra fra loro
		FactionFirst = 5, FactionLast = 7,
		// GLI UOMINI TESCHIO: un esercito di morti che combatte tutti (anche te), nelle trincee dei fronti
		Skulls = 8 };
	inline bool IsFaction(uint8 T) { return T >= FactionFirst && T <= FactionLast; }
}

struct FEyeBodyPart
{
	FName Name;
	USceneComponent* Pivot = nullptr;
	TArray<UStaticMeshComponent*> Meshes;
	int32 Parent = INDEX_NONE;
	float HP = 50.f;
	float MaxHP = 50.f;
	float DamageMul = 1.f;
	bool bVital = false;       // distrutto = morto
	bool bDetachable = true;
	bool bDetached = false;
	bool bLeg = false;
	bool bArm = false;
};

struct FEyeBleeder
{
	USceneComponent* At = nullptr;
	float Time = 0.f;
	bool bDark = false;
};

UCLASS()
class EYEINTHESKY_API AEyeTerraEnemy : public APawn
{
	GENERATED_BODY()

public:
	AEyeTerraEnemy();

	void Setup(EEyeEnemyKind InKind);
	// Prima di FinishSpawning: l'ordine dei pezzi deve coincidere su server e client.
	static void RagniTest(UObject* Ctx, class AEyeSurvivor* Me, float Dt);
	void SetClassKind(uint8 K) { ClassKind = K; }
	/** (Claude di Simo) la dote della classe del soldato, ogni tanto quando vede il nemico (chi ospita). */
	void ClassSkill(float Dt, AActor* T, bool bSee, float Dist);
	float SkillWait = 8.f;
	uint8 GetClassKind() const { return ClassKind; }
	void SetWildForm(uint8 Form) { WildForm = Kind == EEyeEnemyKind::Spider && Form <= 4 ? Form : 0; }
	bool IsWildForm() const { return WildForm != 0; }

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

	/** In rete: un colpo applicato da chi comanda, ripetuto da tutti (pezzi che volano, morte). */
	UFUNCTION(NetMulticast, Reliable) void Multicast_Hit(const FEyeNetHit& Hit);
	/** Il pezzo del corpo di una mesh (-1 nessuno) e viceversa: in rete viaggia il numero. */
	int32 GetPartOf(const UPrimitiveComponent* Mesh) const;
	UPrimitiveComponent* GetPartMesh(int32 Part) const;
	/** (Claude di Simo) un braccio o una gamba ancora attaccati, a caso (per chi li strappa). */
	UPrimitiveComponent* LimbMesh() const;

	EEyeEnemyKind GetKind() const { return Kind; }
	bool IsDead() const { return bDead; }
	float GetLife() const { return Health; }
	/** (prova) un buco a cubi nel guscio, senza danno. */
	void DebugHole(const FVector& At, float Radius);
	/** (Claude di Simo) per le prove: dove sta il pezzo grosso, se e' in aria. */
	UPrimitiveComponent* DebugTorso() const { return GetPartMesh(Torso); }
	UPrimitiveComponent* DebugHead() const { return GetPartMesh(Head); }
	bool IsFlyingBody() const { return bDead && !MoveState.bGround; }
	bool IsDown() const { return !bDead && DownTime > 0.f; }
	/** Ostile al giocatore di QUESTO computer (adesso). */
	bool IsHostile() const;
	/** (Edward) GUERRA CONDIVISA: ostile a quel giocatore? I soldati delle fazioni guardano la fazione di
	 *  CIASCUN giocatore: amici di chi e' della loro fazione, nemici degli altri (anche in rete, in due). */
	bool IsHostileTo(const AEyeSurvivor* P) const;
	bool IsInCover() const { return bCover && !bDead; }
	bool HasLandedDead() const { return SkyFall == 2; }
	FVector DebugEye() const { return Parts.IsValidIndex(Eye) && Parts[Eye].Pivot ? Parts[Eye].Pivot->GetComponentLocation() : GetActorLocation(); }
	void DebugHurt(float D) { Health -= D; }
	void DebugKill(const FVector& Dir) { Die(Dir, nullptr, 0); }
	bool IsCelestial() const { return Kind == EEyeEnemyKind::Celestial || Kind == EEyeEnemyKind::Seraph || Kind == EEyeEnemyKind::Wheel; }
	bool IsHuman() const { return Kind == EEyeEnemyKind::Bandit || Kind == EEyeEnemyKind::Brute || Kind == EEyeEnemyKind::Civilian || Kind == EEyeEnemyKind::Trader; }
	bool IsDaisy() const { return Kind == EEyeEnemyKind::Mourner || Kind == EEyeEnemyKind::Raider || Kind == EEyeEnemyKind::Cutter; }
	/** (Claude di Manu) I BANDITI sono sagome nere con la testa a margherita (Tools/margherite_blender.py), come le vecchie margherite. */
	bool HasFlower() const { return IsDaisy() || ((Kind == EEyeEnemyKind::Bandit || Kind == EEyeEnemyKind::Brute) && !EyeTeam::IsFaction(Team) && Team != EyeTeam::Skulls); }
	FLinearColor PetalColor() const { return Kind == EEyeEnemyKind::Raider || Kind == EEyeEnemyKind::Cutter ? FLinearColor(0.42f, 0.015f, 0.015f) : FLinearColor(0.78f, 0.76f, 0.7f); }
	uint8 GetTeam() const { return Team; }
	bool IsAlly() const { return Team == EyeTeam::Allies; }
	bool IsTrader() const { return Kind == EEyeEnemyKind::Trader; }
	/** Questo e quell'altro si sparano? */
	bool IsEnemyOf(const AEyeTerraEnemy* Other) const;

	/** Fazione e atteggiamento: per gli abitanti dei luoghi. */
	void SetTeam(uint8 InTeam, bool bInHostile);
	/** (Edward) LA GUERRA COLOSSALE: ogni bestia ha la sua fazione. Margherite (predoni, falciatori) = Seguaci
	 *  dell'Occhio, angeli (celesti, serafini, ruote) = Fedeli, ragni = Fnord. -1 = nessuna. */
	static int32 KindFaction(EEyeEnemyKind K);
	/** GUERRA DELLE FAZIONI: diventa un soldato di una fazione (0 Seguaci, 1 Fedeli, 2 Fnord), con la
	 *  divisa e l'arma della sua gente. bFriendly = della tua fazione (non ti spara, combatte con te). */
	void SetMarksman(bool bValue) { bMarksman = bValue; }
	void MakeSoldier(int32 InFaction, bool bFriendly);
	/** La fazione del soldato (-1 se non e' un soldato). */
	/** (Claude di Simo) come combatte: 0 armi, 1 magie dei Fedeli, 2 falci e acido degli Fnord (anche i compagni). */
	int32 RiteSide() const { return MateSlot >= 0 ? MateSide : GetSoldierFaction(); }
	int32 GetSoldierFaction() const { return EyeTeam::IsFaction(Team) ? Team - EyeTeam::FactionFirst : -1; }
	void SetHome(const FVector& InHome, float InRadius) { Home = InHome; HomeRadius = InRadius; bHomeSet = true; }
	/** FRONTE DI TRINCEA: il suo posto. bHold = resta li' (al riparo, sul gradino) e spara; altrimenti ci corre
	 *  sparando (l'assalto): arrivato, tiene la posizione. Yaw = dove guarda quando non ha nessuno da colpire. */
	int32 DebugModels() const { TArray<USceneComponent*> All; if (GetRootComponent()) { GetRootComponent()->GetChildrenComponents(true, All); } int32 N = 0; for (USceneComponent* C : All) { N += (C && C->ComponentHasTag(TEXT("EyeModel")) && C->IsVisible()) ? 1 : 0; } return N; }
	void DebugTearArm() { for (int32 i = 0; i < Parts.Num(); ++i) { if (Parts[i].Name == TEXT("arm_l")) { Detach(i, FVector(0, -1, 0.3f), 300.f); return; } } }
	void SetPost(const FVector& InPost, float InYaw, bool bInHold, bool bUrgent = false) { Post = InPost; PostYaw = InYaw; bPost = true; bHoldPost = bInHold; bHomeSet = false; bUrgentPost = bUrgent; }   // bUrgent (costruzioni): ci va anche se vede un nemico (una carica da togliere), e spara andando
	void ClearPost() { bPost = false; }
	/** (Claude di Manu) nei dialoghi: si gira a guardarti. */
	void FaceTo(float InYaw, float Dt) { PostYaw = InYaw; Yaw = FMath::FInterpTo(Yaw, Yaw + FRotator::NormalizeAxis(InYaw - Yaw), Dt, 7.f); }
	bool HasPost() const { return bPost; }
	bool IsHoldingPost() const { return bPost && bHoldPost; }
	/** Diventa un UOMO TESCHIO: teschio al posto della faccia, costole sul petto, ostile a tutti. */
	void MakeSkull();
	/** (Claude di Manu) un angelo antico, il guardiano di una rovina: di nessuno, piu' grande e tre volte piu' duro (Terra/EyeAncients.cpp). */
	void MakeAncient(uint64 Id);
	bool IsSkull() const { return Team == EyeTeam::Skulls; }
	void SetArmed(bool bInArmed) { bArmed = bInArmed; }
	bool IsArmed() const { return bArmed; }
	/** Diventa ostile al giocatore (gli hai sparato, hai sparato ai suoi). */
	void Provoke(const FVector& From);
	/** Recluta: ti segue e combatte per te. */
	void Recruit(AEyeSurvivor* By = nullptr);
	/** Hacking mentale: per un po' combatte per te. */
	void Hack(float Seconds);
	bool IsHacked() const { return HackTime > 0.f; }
	/** Fermo tempo: rallentato per un po'. */
	void SetSlowed(float Seconds);
	/** REAZIONI AI POTERI (Claude di Simo): il nemico si colora e si muove secondo il potere che lo ha preso. */
	enum { R_Frozen = 0, R_Burning, R_Shock, R_Vortex, R_Drain, R_Swarm, R_Num };
	void PowerReact(int32 R, float Seconds);
	bool IsReacting(int32 R) const { return R >= 0 && R < R_Num && ReactTime[R] > 0.f; }
	/** Gli alleati: aspetta qui / seguimi. */
	void ToggleWait();
	bool IsWaiting() const { return bWaiting; }
	// --- (Claude di Simo) UN COMPAGNO CON UN NOME (Terra/EyeMates.cpp): non muore, cade a terra e si rialza ---
	void MakeMate(int32 Slot, int32 Faction, float Power);
	void SetMatePower(float Power);
	int32 GetMateSlot() const { return MateSlot; }
	bool IsMateDown() const { return MateDown > 0.f; }
	float MateHealth01() const { return StartHealth > 0.f ? FMath::Clamp(Health / StartHealth, 0.f, 1.f) : 1.f; }
	bool HasTarget() const { return Target.IsValid(); }
	void MateRise();
	// --- (Claude di Simo) I FERITI (Terra/EyeLiveFront.cpp): un soldato della tua fazione che resta a terra e si puo' salvare ---
	bool IsWounded() const;
	// --- (Claude di Simo) I RUOLI (Terra/EyeRoles.cpp) ---
	enum ESoldierRole : uint8 { RoleNone = 0, RoleShield, RoleMedic, RoleOfficer, RoleSniper, RoleNum };
	void SetSoldierRole(uint8 InRole);
	uint8 GetSoldierRole() const { return SoldierRole; }
	const TCHAR* RoleName() const;
	float GetHealth() const { return Health; }
	int32 GetShotsFired() const { return ShotsFired; }
	void DebugCalm() { FireTimer = 5.f; BurstLeft = 0; WishSpeed = 0.f; Target = nullptr; }
	FString DebugAfflict() const { return FString::Printf(TEXT("vita %.0f, brucia %.1f, sciolto %.1f, inchiodato %.1f, fermo %.1f%s"), Health, DotTime, MeltTime, PinTime, HaltTime, bDead ? TEXT(", MORTO") : TEXT("")); }
	static void RoleTest(AEyeSurvivor* Me, float Dt);
	void Rescued();
	/** EyeMates::EOrder: 0 seguimi, 1 difendi At, 2 attacca Foe (o quello che c'e' in At). */
	void MateOrder(uint8 Order, const FVector& At, float InYaw, AActor* Foe);

	/** Il luogo da cui viene (0 = nessuno) e il tipo di mercante. */
	UPROPERTY(Replicated) uint64 PlaceId = 0;
	UPROPERTY(Replicated) uint8 TraderKind = 0;   // 0 banditi, 1 sopravvissuti, 2 armaiolo, 3 elettricista, 4 bottegaio
	UPROPERTY(Replicated) FString NpcName;
	bool IsAlerted() const { return bAlerted; }
	FVector GetHeadLocation() const;
	FVector GetCenter() const;

	/** Calcio: spinta e (spesso) a terra. */
	void Kicked(const FVector& Dir, AActor* By);
	/** Esecuzione: il colpo di grazia (testa). */
	void Execute(AActor* By);
	// --- (Claude di Manu) LE ESECUZIONI (Terra/EyeMelee.cpp chiama, Terra/EyeTerraEnemyRip.cpp fa) ---
	enum ERip { RipArmL = 0, RipArmR, RipHead, RipSkull, RipBurst, RipChest, RipHeart, RipAll };
	/** Preso: resta li' davanti a chi lo tiene (Sec 0 = lasciato). bStand: in piedi, se no a terra. */
	void Grabbed(float Sec, AActor* By, bool bStand, bool bLift = false);   // bLift: sollevato da terra (le fatality)
	/** Strappa o sfonda un pezzo; da RipHead in poi (non RipSkull e RipChest) lo uccide. */
	void Rip(int32 Code, const FVector& Dir, AActor* By);
	/** Il contraccolpo del corpo tenuto (solo posa). */
	void Jolt(const FVector& Dir, float K);
	bool HasArm(int32 Side) const { return Arms.IsValidIndex(Side) && !Parts[Arms[Side]].bDetached; }
	bool IsCrawling() const { return bCrawling; }
	void DebugWeaken() { Health *= 0.4f; }   // (prove) da finire
	bool IsHeld() const { return HeldTime > 0.f && !bDead; }
	float Life01() const { return Health / FMath::Max3(1.f, StartHealth, FullHealth); }
	/** Una copia dei modelli di un pezzo, steso lungo -Z dall'attacco. */
	struct FPiece { UStaticMesh* Mesh = nullptr; TArray<UMaterialInterface*> Mats; TArray<float> Data; FTransform At; };
	void CopyPart(int32 Code, TArray<FPiece>& Out) const;
	/** Allerta (sentito uno sparo, colpito un compagno...). */
	void Alert(const FVector& Where);
	/** (Claude di Manu) i soldati lanciano una granata dove hanno visto il nemico l'ultima volta. */
	void ThrowGrenade(const FVector& At);

	float GetCorpseAge() const { return bDead ? DeadTime : 0.f; }
	FString DeathInfo() const;   // (prova) com'e' caduto

private:
	// --- Costruzione del corpo ---
	int32 AddPart(FName Name, int32 Parent, const FVector& PivotLoc, float HP, bool bVital, bool bDetachable);
	UStaticMeshComponent* AddBox(int32 Part, const FVector& Loc, const FVector& Size, const FLinearColor& Color, float Rough = 0.7f, float Metal = 0.f, float Emissive = 0.f, const FRotator& Rot = FRotator::ZeroRotator, const TCHAR* Shape = TEXT("Cube"));
	void BuildDaisy();
	void BuildSpider();
	void BuildCelestial();
	void BuildHuman();
	void BuildSeraph();
	void BuildWheel();
	/** La divisa della fazione sopra il corpo umano (elmo, corazza, emblema). */
	void ApplyFactionLook();
	bool bFactionLook = false;
	/** (Claude di Manu) i corpi veri fatti in Blender sui pezzi del soldato (Seguaci rossi, Fedeli ad anelli, Fnord ragni):
	 *  i cubetti restano nascosti per i colpi; un pezzo staccato vola via col suo modello e il sangue. */
	void ApplyModelBody();
	// (Claude di Simo) gli angeli selvatici coi modelli veri: Terra/EyeTerraCelestial.cpp
	void ApplyCelestialModel();
	void TickCelestialModel();
	float WheelSight() const;
	TWeakObjectPtr<UStaticMeshComponent> MaskModel;
	bool bMaskBroken = false;
	TArray<int32> WheelEyes;   // la ruota: ogni occhio e' un pezzo che si puo' accecare
	/** (Claude di Simo) il ragno robot (rif. 12): modelli e propulsori verdi, vedi Terra/EyeSpiderRobot.cpp */
	void ApplySpiderModel();
	void TickSpiderModel(float Dt);
	bool JetsOn() const;
	bool StartJet(float Seconds);
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Jets;
	float JetTime = 0.f, JetRest = 0.f, JetGlow = 0.f, JetSmoke = 0.f;
	bool bNetJet = false;
	void TickModelBody(float Dt);
	UStaticMeshComponent* ModelOn(int32 PartIdx, const TCHAR* Name, const FVector& At, const FRotator& Rot = FRotator::ZeroRotator, float Scale = 1.f);
	void FlingModels(int32 PartIdx, const FVector& Dir, float Force);
	void FlingOne(USceneComponent* C, const FVector& From, const FVector& Dir, float Force);
	/** Le braccia dei Fedeli (mani di luce) e le zampe dei Fnord stanno sul busto: quelle di un lato. */
	void SideModels(int32 Side, TArray<USceneComponent*>& Out) const;
	float HeldTime = 0.f, HeldBlend = 0.f, JoltP = 0.f, JoltPV = 0.f, JoltR = 0.f, JoltRV = 0.f;
	bool bHeldUp = false, bHeldLift = false;
	float HeldLift = 0.f;
	TWeakObjectPtr<AActor> HeldBy;
	bool TickHeld(float Dt);
	void PoseHeld(float Dt);
	bool bModelBody = false;
	FEyeWeight Heavy; FEyeStance Stance; FEyeWings Plumes;   // (Claude di Manu) il peso, i piedi sui gradini, le ali: Terra/EyeBodyWeight.h
	FEyeAlive Alive; FEyeLoose Loose;   // (Claude di Simo) i soldati vivi: Terra/EyeAlive.h
	void BuildAlive(int32 F);
	void PoseAlive(float Dt);
	// (Claude di Simo) i gusci dei corpi nuovi (BreakShell)
	// Broken si tiene stretto: finche' il guscio e' intero non lo usa nessuno, la pulizia della memoria lo buttava e al primo colpo il gioco si chiudeva
	struct FModelShell { TWeakObjectPtr<UStaticMeshComponent> C; TStrongObjectPtr<UStaticMesh> Broken; int32 Part = INDEX_NONE; const TCHAR* Fly[4] = { nullptr, nullptr, nullptr, nullptr }; };
	TArray<FModelShell> ModelShells;
	TMap<int32, float> ShellGone;
	TArray<TWeakObjectPtr<USceneComponent>> ModelTails;   // le due falde del giaccone: sinistra, destra
	void ShellOn(UStaticMeshComponent* C, int32 PartIdx, const TCHAR* Broken = nullptr);
	/** Pezzo e gusci in un modello solo; al primo colpo resta Inner e i gusci volano. false: il modello unito non c'e'. */
	bool WholeOn(int32 PartIdx, const TCHAR* Whole, const TCHAR* Inner, std::initializer_list<const TCHAR*> Shells, const FVector& At, const FRotator& Rot = FRotator::ZeroRotator);
	bool BreakShell(int32 PartIdx, const FVector& Dir, float Force);
	struct FFlyModel { TWeakObjectPtr<USceneComponent> C; FVector Vel; FRotator Spin; float Time = 0.f; bool bGun = false; };
	TArray<FFlyModel> FlyModels;
	TArray<TWeakObjectPtr<USceneComponent>> ModelRings, ModelWings, ModelLegs, ModelHaloArms;
	/** (Claude di Manu) i Fnord camminano come ragni veri: ginocchia e piedi piantati (Terra/EyeSpiderGait.h). */
	TArray<TWeakObjectPtr<USceneComponent>> ModelKnees;
	FEyeSpiderGait Gait;
	void AddSpiderLeg(const TCHAR* Prefix, int32 LegKind, const FVector& Hip, float Yaw, int32 PartIdx);
	void TickSpiderLegs(float Dt);
	void ApplySkullLook();
	/** La misura dei cubetti del corpo e il rifare a blocchi busto e testa (dopo la divisa). */
	float BlockRes() const;
	void ReBlock();
	bool bSkullLook = false;
	// il posto al fronte (SetPost)
	FVector Post = FVector::ZeroVector;
	float PostYaw = 0.f;
	bool bPost = false;
	bool bHoldPost = false;
	bool bUrgentPost = false;
	/** Muove verso il posto al fronte (alla fine di Think). */
	void ThinkPost(float Dt, const FVector& Me, AActor* T, bool bSee);

	// --- Danni ---
	void HitPart(int32 Part, float Damage, const FVector& Point, const FVector& Dir, bool bExplosive);
	void Detach(int32 Part, const FVector& Dir, float Force);
	void CheckLegs();
	void Gib(const FVector& Dir, float Force);
	void Die(const FVector& Dir, AActor* Killer, int32 Style);
	void BleedFX(const FVector& Point, const FVector& Dir, int32 Count);

	// --- Comportamento ---
	void Think(float Dt, AEyeSurvivor* Player);
	void ThinkCelestial(float Dt, AEyeSurvivor* Player);
	void ThinkSeraph(float Dt, AEyeSurvivor* Player);
	void ThinkWheel(float Dt, AEyeSurvivor* Player);
	void ChooseTarget(AEyeSurvivor* Player);
	void Move(float Dt);
	void Animate(float Dt);
	void FireBurstShot(AActor* At);
	void FireShotgun(AActor* At);
	bool CanSee(AActor* At) const;
	/** Vola verso un punto (i celesti). */
	void Fly(float Dt, const FVector& To, float MaxSpeed, float Response);

	UPROPERTY(Replicated) EEyeEnemyKind Kind = EEyeEnemyKind::Raider;
	UPROPERTY(Replicated) uint8 WildForm = 0;
	/** (Claude di Simo) la classe del soldato, 1..3 (0: il corpo di prima). La decide chi ospita. */
	UPROPERTY(Replicated) uint8 ClassKind = 0;
	bool ApplyClassBody(int32 F, const int32 (&ArmIdx)[2], const int32 (&ForeIdx)[2], const int32 (&LegIdx)[2], const int32 (&ShinIdx)[2]);
	float WildRest = 0.f;
	TArray<int32> Crest;
	UPROPERTY(Replicated) uint8 Team = EyeTeam::Monsters;
	/** Per i soldati di una fazione vuol dire "ostile a chi NON e' della mia fazione" (vedi IsHostileTo). */
	UPROPERTY(Replicated) bool bHostileToPlayer = true;
	/** Un soldato colpito da uno della sua stessa fazione: da li' e' ostile a tutti. */
	UPROPERTY(Replicated) bool bRogue = false;
	UPROPERTY(Replicated) bool bArmed = true;
	// --- Rete ---
	/** Lo stato per chi non lo comanda (posizione, direzione, a terra, morto...). */
	UPROPERTY(Replicated) FEyeNetEnemy Net;
	uint8 SeenAttack = 0;
	int32 MateSlot = -1, MateSide = 0;
	float MatePower = 1.f, MateDown = 0.f, MateCalm = 0.f;
	bool bWasWounded = false, bNetWounded = false;
	UPROPERTY(Replicated) uint8 SoldierRole = 0;
	UPROPERTY(Transient) TObjectPtr<class UEyeBlockMesh> RoleGear;
	uint8 GearShown = 0;
	float ShieldHP = 0.f, RoleT = 0.5f, Spurred = 0.f, PanicTime = 0.f, SightT = 0.f, CareTime = 0.f;
	FVector SightAt = FVector::ZeroVector;
	FVector PanicFrom = FVector::ZeroVector;
	void BuildGear();
	void BreakGear(const FLinearColor& Color);
	bool RoleBlocks(float& Damage, const FVector& Point, const FVector& Dir, bool bExplosive);
	void OfficerDown();
	void TickRole(float Dt);
	void RoleAfterThink(float Dt);
	// --- (Claude di Simo) cosa resta addosso dopo un colpo (Terra/EyeGunFeel.cpp) ---
	float DotTime = 0.f, DotRate = 0.f, MeltTime = 0.f, PinTime = 0.f, HaltTime = 0.f, HeatOn = 0.f;
	double HeatAt = -10.0, ArcAt = -10.0;
	uint8 DotHit = 0;
	void Afflict(uint8 Hit, float Damage, AActor* By);
	void TickAfflict(float Dt);
	mutable float LuckyRoll = -1.f;
	bool MayBeWounded() const;
	bool FallWounded(const FVector& Dir, int32 Style);
	void WoundHeal();
	void TickWounded(float Dt);
	TWeakObjectPtr<AActor> MateFoe;
	float MateHurt(float Damage, const FVector& Dir, AActor* By);
	void MateFall(const FVector& Dir);
	void TickMate(float Dt);
	float LastAttackTimer = 0.f;
	/** Chi l'ha colpito per ultimo (a lui il merito dell'uccisione). */
	TWeakObjectPtr<AActor> LastHitBy;
	/** Chi l'ha reclutato (lo segue). */
	TWeakObjectPtr<AEyeSurvivor> Leader;
	/** Su chi entra: si muove coi dati che arrivano, senza pensare. */
	void TickRemote(float Dt);
	void WriteNet();
	bool bHomeSet = false;
	float HomeRadius = 1500.f;
	float HackTime = 0.f;
	float SlowTime = 0.f;
	// REAZIONI AI POTERI
	float ReactTime[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	float ReactSpin = 0.f;
	int32 ReactLast = 0;
	bool bReactOverlay = false;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> ReactMID;
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> ReactBlockMID;
	TMap<TWeakObjectPtr<UMeshComponent>, TWeakObjectPtr<UMaterialInterface>> ReactSaved;   // il materiale dei blocchi, da rimettere
	void UpdateReactions(float Dt);
	bool bWaiting = false;
	uint8 TeamBeforeHack = 0;
	bool bHostileBeforeHack = true;
	TWeakObjectPtr<AActor> Target;
	float TargetTimer = 0.f;
	float VolleyTimer = 3.f;
	float SwoopTime = 0.f;
	float AuraTimer = 0.f;
	float SpinAngle = 0.f;
	TArray<int32> Rings;      // la ruota: i due anelli (pezzi)
	TArray<int32> Wings;      // il serafino: sei ali
	TArray<FEyeBodyPart> Parts;
	TMap<const UPrimitiveComponent*, int32> PartOfMesh;
	TArray<FEyeBleeder> Bleeders;
	int32 Torso = INDEX_NONE, Head = INDEX_NONE, Weapon = INDEX_NONE, Eye = INDEX_NONE;
	TArray<int32> Legs, Arms;

	UPROPERTY() TObjectPtr<USceneComponent> Body;   // tutto il corpo (si inclina, cade)

	FVector Vel = FVector::ZeroVector;
	FVector Half = FVector(30.f, 30.f, 180.f);
	FEyeMoveResult MoveState;
	FVector WishDir = FVector::ZeroVector;
	float WishSpeed = 0.f;
	float Yaw = 0.f;
	bool bMarksman = false;
	float ScopeTime = 0.f;
	float AimBlend = 0.f;
	// (Claude di Simo) IL CORPO DEL SOLDATO VERO (PoseHands): dove punta, quanto si gira, come parte e frena, il colpo da che parte, il caricatore
	float AimTilt = 0.f, TurnBlend = 0.f, LastYaw = 0.f, ReloadAnim = 0.f, HitFront = 0.f, HitSide = 0.f, HurtBlend = 0.f, FullHealth = 1.f;
	FVector2f GaitVel = FVector2f::ZeroVector, GaitTilt = FVector2f::ZeroVector;
	int32 ShotsFired = 0;
	bool bReloadClick = false;
	void PoseHands(float Dt, float Run, float Move);
	float RifleKick = 0.f;
	float DetourTime = 0.f;
	FVector DetourDir = FVector::ZeroVector;
	float WalkPhase = 0.f;
	float WingPhase = 0.f, ModelSpeed = 0.f;
	float AnimMove = 0.f;      // quanto cammina, smorzato (niente scatti fra fermo e corsa)
	// lontano, nel fumo: l'animazione si aggiorna di rado, i pezzi non prendono colpi
	float AnimSkipDt = 0.f;
	int32 AnimFrame = 0;
	bool bFarAway = false;
	void SetPartsCollision(bool bOn);
	/**
	 * (Manu) I CORPI LEGGERI: fatta la mesh a cubetti, le scatole nascoste servono solo per i colpi. Un soldato ne aveva piu' di
	 * cento, e spostarle tutte a ogni passo costava un terzo del fotogramma: restano le piu' grosse (4 per il busto, 2 per gli altri pezzi).
	 */
	void SlimParts();
	/** (Claude di Manu) GLI ANGELI ABBATTUTI: precipitano, fanno un cratere e il corpo resta li' (0 in volo, 1 cade, 2 a terra). */
	uint8 SkyFall = 0;
	FVector SkyVel = FVector::ZeroVector;
	FRotator SkyTurn = FRotator::ZeroRotator;
	float SkyLow = 200.f, SkyRest = 0.f;
	void FallFromSky(float Dt);
	float SlimTimer = 0.6f;   // un attimo dopo la nascita: prima arriva la divisa (MakeSoldier, MakeSkull)
	float Health = 100.f;

	bool bDead = false;
	bool bAlerted = false;
	bool bClimbing = false;
	float WallBlend=0.f, WallHeading=0.f, WingClock=0.f;
	bool bCrawling = false;
	float DeadTime = 0.f;
	float DownTime = 0.f;
	float FlinchTime = 0.f;
	float HitHold = 0.f;   // (Claude di Simo) fermo un attimo sul colpo: tanto piu' quanto pesa
	float StateTime = 0.f;
	float FireTimer = 0.f;
	int32 BurstLeft = 0;
	float BurstTimer = 0.f;
	float AttackTimer = 0.f;
	float LeapTime = 0.f;
	float SideTimer = 0.f;
	// (Edward) IA nuova dei soldati: riparo dietro i blocchi, sporgersi a sparare, ritirata da feriti
	FVector CoverPoint = FVector::ZeroVector;
	bool bCover = false;
	float CoverTimer = 0.f;
	float StartHealth = 0.f;
	bool FindCover(const FVector& From, const FVector& Threat, FVector& Out) const;
	void ThinkSoldier(float Dt, const FVector& Me, AActor* T, bool bSee, float DistLast, const FVector& Fwd, const FVector& Side);
	float SideSign = 1.f;
	float VoiceTimer = 0.f;
	float SeenTimer = 0.f;
	// (Claude di Manu) L'AI DEI SOLDATI: da quanto non vedono il bersaglio, le granate, chi aggira
	float UnseenTime = 0.f;
	float GrenadeTimer = 6.f;
	/** Mentre un soldato chiama i compagni (per non chiamarsi a catena). */
	static bool bCallingMates;
	// (Claude di Simo) L'IMPATTO DEI COLPI (Terra/EyeImpact): chi muore vola via secondo il colpo, chi resta vivo barcolla o finisce a terra
	bool bFallBack = false;      // cade di schiena (colpito davanti)
	float AirTurn = 0.f, AirSpin = 0.f, AirBlend = 0.f;
	float HitSum = 0.f, KnockRest = 0.f;
	double ThumpAt = 0.0;
	uint8 DeadHit = 0, Bounces = 0;
	float DeadScale = 1.f, DeckHigh = 0.f;
	FVector DeckVel = FVector::ZeroVector;
	bool bOverboard = false;
	float BodyMass() const;
	void SetFall(const FVector& Dir);
	void DeadFx(float Dt);
	float FallAngle = 0.f;
	// (Claude di Simo) LE MORTI (Terra/EyeDeath.cpp)
	struct FDeathPose
	{
		bool bOn = false, bFly = false, bLanded = false, bSlam = false;
		uint8 Clip = 0, Dice = 0;
		float T = 0.f, Pitch = 0.f, LandPitch = 0.f, Z = 0.f, LookT = 0.f, WantHead = 0.f, WantFeet = 0.f, GHead = 0.f, GFeet = 0.f;
		FVector BodyAt = FVector::ZeroVector;
		FQuat BodyRot = FQuat::Identity;
		TArray<FQuat> Was, RingWas;   // le giunture di quando era vivo
	} Death;
	void StartDeath(int32 Style);
	void PoseDeath(float Dt);
	void DropGun();
	FVector FallDir = FVector::ForwardVector;
	FVector Home = FVector::ZeroVector;
	FVector WanderTarget = FVector::ZeroVector;
	// (Claude di Manu) IL COMPITO di chi e' armato e non ha un posto fisso: la ronda attorno a cio' che difende, o la marcia
	// sul punto nemico piu' vicino. Niente piu' giri a caso.
	void ThinkDuty(float Dt, const FVector& Me);
	FVector DutyCenter = FVector::ZeroVector;
	float DutyRadius = 0.f;
	float DutyTimer = 0.f;      // fra quanto riguarda la mappa della guerra
	float DutyWait = 0.f;       // la sosta alla tappa: guarda fuori
	int32 DutyLeg = -1;
	bool bDutyAssault = false;
	FVector LastSeen = FVector::ZeroVector;
	float HoverHeight = 1500.f;

	// celeste: il raggio
	int32 BeamPhase = 0;       // 0 niente, 1 mira, 2 fuoco
	float BeamTime = 0.f;
	FVector BeamAim = FVector::ZeroVector;
	FVector BeamDir = FVector::ForwardVector;
	float BeamCooldown = 4.f;
	UPROPERTY() TObjectPtr<class UPointLightComponent> Glow;
};
