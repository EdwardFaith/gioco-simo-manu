// EYE IN THE SKY - RETE: il corpo degli altri giocatori, come lo vedi tu.
// Il modello e' quello del sito portfolio (spolverino, cartucce in cintura), a pezzi
// con le giunture: cammina, punta l'arma dove guarda, rinculo, ricarica, piccone,
// accovacciato, seduto alla guida, morto per terra. Braccia e gambe si possono perdere.
#pragma once

#include "Terra/EyeSpiderGait.h"
#include "Terra/EyeBodyWeight.h"
#include "CoreMinimal.h"
#include "Core/EyeSpine.h"
#include "Terra/EyeMotion.h"
#include "Net/EyeStyle.h"
#include "Net/EyeSkinBody.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

/** (Claude di Simo) IL SEGNO DELLA FAZIONE (editor del corpo): tre per fazione, 0 = niente. Viaggia nel byte del visore
 *  (Visor | Mark << 4), cosi' lo vedono tutti in rete senza cambiare la posa. */
namespace EyeMarks
{
	constexpr int32 Num = 4;
	EYEINTHESKY_API const TCHAR* Name(int32 Faction, int32 Mark);
	inline int32 Pack(int32 Visor, int32 Mark) { return (Visor & 15) | ((Mark & 15) << 4); }
}

struct FEyeAvatarIn
{
	float Pitch = 0.f;
	/** cm/s sul piano */
	float Speed = 0.f;
	bool bAir = false;
	float Vertical=0.f, WallYaw=0.f, Reach=35.f, TravelYaw=0.f;
	bool bWall=false, bKick=false, bSlide=false;
	int32 Gun = 1;
	int32 Cast = -1; float CastT = 0.f;   // (Claude di Simo) il gesto dell'abilita' di classe (Terra/EyeClassCast.h)
	uint8 ArmPick = 0;     // (Claude di Simo) i robot dei Seguaci: quale delle tre armi del braccio e' in cima
	bool bNoGun = false;   // (Claude di Simo) Fnord e Fedeli: niente armi in mano
	/** EyePoseFlags */
	uint8 Flags = 0;
	/** EyeLimb */
	uint8 Lost = 0;
	float Health = -1.f;   // (Claude di Simo) 0..1; -1 = non si sa
	uint8 Bare = 0;   // (Claude di Simo) i gusci saltati (EyeLimb)
	bool bDriving = false;
	/** (Claude di Simo) al posto di guida di una nave: mani su cloche (destra) e manetta (sinistra). */
	bool bPilot = false;
	/** (Claude di Simo) seduto da passeggero: gambe piegate, ma braccia e arma libere. */
	bool bSeated = false;
	bool bHidden = false;   // dentro il carro armato
	FVector LocalVelocity = FVector::ZeroVector;
	bool bSliding = false;
	float KickPhase = 1.f, ThrowPhase = 1.f;
	bool bDual = false;   // (Claude di Manu) i Fedeli con due armi
	/** (Claude di Manu) IL CORPO UNICO: braccia e piccone sono quelli che il giocatore vede coi suoi occhi (AEyeSurvivor::PlaceRig), qui si
	 *  spengono i nostri; idem le due zampe davanti e i palpi del ragno quando colpiscono loro. */
	bool bRig = false, bRigLegs = false, bRigPalps = false;
	/** (Claude di Manu) in prima persona: a che altezza dai piedi stanno i tuoi occhi (0 = corpo visto da fuori). */
	float OwnEye = 0.f;
	/** (Claude di Manu) seduto su un veicolo (AEyeVehicle::RiderSeat): 0 no, 1 aperto, 2 sotto un tetto, 3 in piedi nel portello. */
	uint8 Seat = 0;
	float SeatScale = 1.f, LookYaw = 0.f;   // quanto si rimpicciolisce; dove guarda rispetto al veicolo
	bool bGrip = false;
	FVector Grip[2] = { FVector::ZeroVector, FVector::ZeroVector };   // le mani sul volante, nel mondo
};

#include "Terra/EyeAlive.h"
#include "UObject/StrongObjectPtr.h"

class EYEINTHESKY_API FEyeAvatar
{
public:
	/** Faction: EyeFaction (i Fnord sono insetti alieni, i modelli fatti in Blender: Content/Fnord). */
	// (Claude di Simo) InOutfit: l'editor del personaggio. -1 = come prima (solo la fazione).
	void Build(AActor* InOwner, USceneComponent* Parent, int32 InFaction = 0, int32 InOutfit = -1, int32 InVisor = 0, uint32 InStyle = 0);
	/** Toglie il corpo (per rifarlo con un'altra fazione). */
	void Destroy();
	int32 GetFaction() const { return Faction; }
	/** (Claude di Simo) LE NOVE CLASSI (Net/EyeAvatarClass.cpp): 1..3; 0 = il corpo di prima, quello dei civili. Viaggia nel posto del vecchio visore. */
	int32 GetKind() const { return Kind; }
	static const TCHAR* KindName(int32 F, int32 K);
	static bool HasKind(int32 F, int32 K);
	/** Da terra al punto che AEyeVehicle::RiderSeat mette sul sedile. */
	static float SeatLift(int32 F) { return F == 1 ? 118.f : (F == 2 ? 78.f : 87.f); }
	bool IsBuilt() const { return Root != nullptr; }
	/** (Claude di Manu) fatto coi modelli veri: guardando in basso si vede questo corpo. */
	bool HasModels() const { return Root != nullptr && bMesh; }
	/** Un pezzo che chi lo indossa vede coi suoi occhi: tutto, meno testa, braccia e armi (quelle sono in primo piano). */
	bool OwnerSees(const USceneComponent* C) const;
	void Tick(float Dt, const FEyeAvatarIn& In);
	/** Ha sparato (rinculo). */
	void Shot(int32 Gun);
	/** (Claude di Manu) I BUCHI A CUBETTI sul corpo (Net/EyeWounds.cpp). Body: dove sta e dove guarda il giocatore. */
	void SetHoles(const TArray<uint32>& Holes, const FTransform& Body);
	static uint32 PackHole(const FVector& L, float R);
	static FVector UnpackHole(uint32 H, float& R);
	/** Colpo di piccone / calcio. */
	void Swing();
	/** (Claude di Manu) a mani nude: 0 destro, 1 gancio sinistro, 2 montante, 3 calcio, 4 tutte le braccia insieme (Terra/EyeMelee.cpp). */
	void Melee(int32 Limb);
	/** La bocca dell'arma in mano (per i traccianti). */
	FVector GetMuzzle() const;
	/** (Claude di Manu) dove sono le spalle (e come sono girate): da qui partono le braccia vere del giocatore. */
	FTransform RigFrame() const { return AimRoot ? AimRoot->GetComponentTransform() : FTransform::Identity; }
	/** Dove sono attaccate le zampe davanti del ragno (0 sinistra, 1 destra) e i palpi. */
	FVector RigLeg(int32 Right) const { const USceneComponent* L = Scythe[Right ? 1 : 0] ? Scythe[Right ? 1 : 0] : SpiderLeg[Right ? 3 : 0]; return L ? L->GetComponentLocation() : RigFrame().GetLocation(); }
	FVector RigPalp(int32 Right) const { const USceneComponent* L = Wing[Right ? 1 : 0]; return L ? L->GetComponentLocation() : RigFrame().GetLocation(); }
	/** La testa (per il nome sopra). */
	FVector GetHead() const;

private:
	USceneComponent* Joint(USceneComponent* Parent, const FVector& At);
	UStaticMeshComponent* Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough = 0.85f, float Metal = 0.f, const FRotator& Rot = FRotator::ZeroRotator);
	void BuildGuns();
	/** Il jetpack dei Seguaci. */
	void BuildGear();
	/** (Claude di Simo) il visore da pilota (EyeVisors) sulla faccia. */
	void BuildVisor();
	/** (Claude di Simo) il segno della fazione (ali, aureola, zampe da ragno...). */
	void BuildMark();
	/** (Claude di Simo) L'EDITOR DEL PERSONAGGIO coi pezzi di Tools/aspetto_blender.py: ogni scelta e' un modello vero, per tutte e tre
	 *  le fazioni. false = mancano i modelli (restano i pezzi vecchi). */
	bool BuildLook();
	/** I pezzi scelti nell'editor (Tools/pezzi_blender.py) sulle nove classi: testa, spalle, schiena. I posti sono misurati: non toccano il corpo. */
	void BuildPieces();
	struct FPiece { UStaticMeshComponent* C = nullptr; uint8 Limb = 0; };
	TArray<FPiece> Pieces;
	FEyeStyle Style;
	bool bLook = false;
	void BuildHuman();
	void BuildFnord();
	// (Claude di Manu) i corpi fatti in Blender (/Game/Modelli): il soldato rosso vero e il Fedele ad anelli d'occhi
	UStaticMeshComponent* Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At = FVector::ZeroVector, const FRotator& Rot = FRotator::ZeroRotator, const FVector& Scale = FVector(1.f));
	void BuildRedBody();
	void BuildSoul();
	void BuildKind();
	void BuildHero();   // (Claude di Manu) il protagonista della campagna (Tools/protagonista_blender.py)
	bool bHero = false;
	void BuildRobot(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin);
	void BuildAngel(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin);
	void BuildQueen(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin);
	void TurnDrum(float Dt, int32 Pick);
	bool HoldGun(int32 Arm, float Reload);
	void TickKind(float Dt, const FEyeAvatarIn& In);
	int32 Kind = 0, ArmPick = 0;
	float CoreZ = 118.f, DrumYaw = 0.f, ArmOut[3] = { 0.f, 0.f, 0.f };
	FEyeAlive Living; FEyeLoose Loose;   // (Claude di Simo) i corpi vivi: Terra/EyeAlive.h
	float WasHealth = -1.f;
	void BuildAlive();
	void Struck(float Power);
	USceneComponent* Drum = nullptr;
	USceneComponent* ArmSlot[3] = { nullptr, nullptr, nullptr };
	USceneComponent* Blade[2] = { nullptr, nullptr };
	USceneComponent* Mask[3] = { nullptr, nullptr, nullptr };
	static const FVector PalmAt;   // il palmo della mano destra della statua, dalla spalla
	void BuildRings();
	void BuildSpiderBody();   // (Claude di Manu) il Fnord coi modelli: ragno con sei zampe
	/** Un pezzo del Fnord (OBJ da Blender) sulla giuntura. */
	class UEyeMesh* FnordPart(USceneComponent* Parent, const TCHAR* Name, uint32 Hex, float Rough, float Metal, const FVector& At = FVector::ZeroVector, const FRotator& Rot = FRotator::ZeroRotator, const FVector& Scale = FVector(1.f));
	void LoseFX(USceneComponent* Limb, bool bArm);
	/** (Claude di Simo) I GUSCI: intero e' il corpo bello, colpito perde quel pezzo e sotto c'e' la rovina. Broken = il modello che prende il suo
	 *  posto (nessuno: il pezzo sparisce e si vede quello che copriva). */
	// (Claude di Manu) Full e Broken si tengono stretti: il modello che in quel momento non e' addosso non lo usa nessuno, la pulizia della memoria lo buttava e al primo colpo il gioco si chiudeva
	struct FShell { UStaticMeshComponent* C = nullptr; TStrongObjectPtr<UStaticMesh> Full, Broken; uint8 Bits = 0; bool bUnder = false; };   // bUnder: al contrario, si vede solo a guscio rotto
	TArray<FShell> Shells;
	uint8 ShownBare = 0;
	bool bBareKnown = false;
	void Shell(UStaticMeshComponent* C, uint8 Bits, const TCHAR* Broken = nullptr);
	void ShowBare(uint8 Bare, uint8 Lost);
	void BreakFX(const FShell& Sh);
	/** L'anima dei Fedeli: aloni bianchi e oro senza bordi e una luce; piu' il marmo e' rotto, piu' brillano. */
	TArray<UStaticMeshComponent*> Soul;
	class UPointLightComponent* SoulLight = nullptr;
	void TickSoul(bool bOwn);
	/** (Claude di Manu) i pezzi a forme lisce attaccati a J (elmo, zaino, visore, segno, piccone) diventano cubetti da 2,5 cm. */
	void Cubes(USceneComponent* J);

	/** (Claude di Manu) il corpo unico segue le giunture (dopo ogni posa). */
	void PoseSkin(bool bOwn, uint8 Lost, float Dt);
	FEyeSkinBody SkinBody;
	TArray<UStaticMeshComponent*> OldArms;   // le braccia a pezzi: servono solo all'ombra di chi le indossa
	float HoldBlend = 0.f;

	AActor* Owner = nullptr;
	USceneComponent* Root = nullptr;     // ai piedi: si accovaccia, cade
	USceneComponent* Neck = nullptr;
	USceneComponent* AimRoot = nullptr;  // alle spalle: segue lo sguardo
	USceneComponent* Shoulder[2] = { nullptr, nullptr };   // 0 sinistra, 1 destra
	USceneComponent* Hip[2] = { nullptr, nullptr };
	USceneComponent* Knee[2] = { nullptr, nullptr };
	USceneComponent* Tail[2] = { nullptr, nullptr };
	USceneComponent* Wing[2] = { nullptr, nullptr };   // Fnord
	TArray<USceneComponent*> AllComps;
	TArray<uint32> ShownHoles;
	TArray<const USceneComponent*> Face;   // elmo e visore del Fedele (stanno sul nucleo): chi li indossa non se li vede davanti
	int32 Faction = 0;
	int32 Outfit = -1, Visor = 0, Mark = 0;
	uint32 Coat = 0x221d18, Lining = 0x3a0c0c, Shirt = 0x5a1512, Trousers = 0x18191b, Lapel = 0x2e2720, Emblem = 0xc01010;
	float SmoothSpeed = 0.f, SmoothPitch = 0.f, Breath = 0.f, Lean = 0.f;
	USceneComponent* Gun[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
	USceneComponent* Muzzle[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
	int32 ShownGun = -1;
	// (Claude di Manu) la seconda arma dei Fedeli, nella mano di luce sinistra
	USceneComponent* Dual = nullptr;
	int32 DualOf = -1;
	bool bLeft = false;
	float KickL = 0.f;
	void UpdateDual(bool bWant, float Dt);
	uint8 ShownLost = 0;
	bool bShownHidden = false;
	bool bRigOn = false;
	float RingPhase = 0.f;
	float WalkPhase = 0.f, WalkAmount = 0.f;
	FEyeSpine Spine;
	float TravelFront = 0.f, TravelSide = 0.f, SlideBlend = 0.f;
	float Kick = 0.f, SwingT = 0.f, SwingAgo = 9.f;
	float MeleeT = 0.f;
	int32 MeleeLimb = 0;
	float FoldK = 1.f;      // ali e zampe raccolte sul sedile
	int32 SwingStyle = 0;   // (Claude di Manu) i tre colpi di fila (Terra/EyeMotion.h)
	float DeadAlpha = 0.f, CrouchAlpha = 0.f, ReloadAlpha = 0.f, SitAlpha = 0.f;
	float Time = 0.f;
	bool bMesh = false;                        // corpo fatto coi modelli (non coi cubi)
	UStaticMeshComponent* Holding = nullptr;   // le due braccia che tengono l'arma (il soldato rosso)
	int8 ShownTwo = -1;
	USceneComponent* Core = nullptr;           // il nucleo del Fedele
	USceneComponent* Rings[3] = { nullptr, nullptr, nullptr };
	USceneComponent* GoldWing[6] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };   // alte, medie, basse: destra e sinistra
	USceneComponent* Elbow[2] = { nullptr, nullptr };   // il gomito del soldato rosso
	USceneComponent* SpiderLeg[6] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
	/** (Claude di Manu) le ginocchia del ragno e i piedi piantati nel mondo (Terra/EyeSpiderGait.h). */
	USceneComponent* SpiderKnee[6] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
	FEyeSpiderGait Gait;
	FEyeWeight Heavy; FEyeStance Stance; FEyeWings Plumes;   // (Claude di Manu) il peso, i piedi sui gradini, le ali: Terra/EyeBodyWeight.h
	FVector LastRoot = FVector::ZeroVector, RootVel = FVector::ZeroVector;
	void BuildSpiderLeg(int32 i, const TCHAR* Prefix);
	void TickSpiderLegs(float Dt, const FEyeAvatarIn& In, float Air, float Wall, const float (&Raise)[6]);
	bool bSpider = false;
	EyeMotion::State Motion;
	float WingBeat=0.f, ClimbAngle=0.f, FootKick=0.f;
	bool bKicking=false;
	USceneComponent* HaloArm[4]={nullptr,nullptr,nullptr,nullptr};
	/** (Claude di Simo) le due falci della vedova: spalla e gomito (0 sinistra, 1 destra). */
	USceneComponent* Scythe[2] = { nullptr, nullptr };
	USceneComponent* ScytheLow[2] = { nullptr, nullptr };
};
