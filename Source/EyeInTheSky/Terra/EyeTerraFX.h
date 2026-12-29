// EYE IN THE SKY - TERRA: gli effetti, tutti a cubetti come il mondo.
//
// Due "piscine" di istanze (InstancedStaticMesh): cubi opachi (schegge, sangue,
// pezzi di corpo, bossoli, fumo, petali, cenere) e cubi luminosi additivi
// (scintille, fiammate, traccianti, braci, schegge di luce celeste). Ogni cubo
// ha la sua fisica leggera e collide con i voxel del mondo: il sangue che cade
// SPORCA i blocchi (restano rossi), i pezzi rimbalzano e restano a terra.
// Piu' un piccolo gruppo di luci puntiformi riciclate per i lampi.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EyeTerraFX.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class AEyeVoxelWorld;

namespace EyeFX
{
	enum EFlags : uint16
	{
		Collide = 1 << 0,   // si ferma/rimbalza sui voxel
		Bounce = 1 << 1,    // rimbalza e poi resta a terra
		Stain = 1 << 2,     // sangue: sporca il blocco che tocca
		Shrink = 1 << 3,    // si rimpicciolisce con la vita
		Grow = 1 << 4,      // fumo: cresce
		AlignVel = 1 << 5,  // allungato lungo la velocita' (traccianti)
		Flutter = 1 << 6,   // petali e cenere: volteggiano
		Fade = 1 << 7,      // (luminosi) l'intensita' cala con la vita
		Sleeping = 1 << 8,  // fermo a terra
		Follow = 1 << 9,    // cenere: si ricicla attorno alla camera
		Incandescent = 1 << 11,
		Streak = 1 << 12,
		Drop = 1 << 13,      // (Claude di Manu) tondo: gocce di sangue, bossoli
		Haze = 1 << 10,     // fumo SEMITRASPARENTE (M_TerraSmoke): Emissive = opacita' iniziale, sfuma con la vita
	};
}

struct FEyeParticle
{
	FVector Pos = FVector::ZeroVector;
	FVector Vel = FVector::ZeroVector;
	FVector Size = FVector(10.f);       // uu
	FQuat Rot = FQuat::Identity;
	FVector Spin = FVector::ZeroVector; // rad/s (asse * velocita')
	float Life = 1.f;
	float MaxLife = 1.f;
	float Gravity = 980.f;
	float Drag = 0.f;
	FLinearColor Color = FLinearColor::White;
	float Emissive = 0.f;
	float Heat = 0.f;                   // solo il fumo (Haze): 1 = nasce come fuoco e si raffredda
	uint16 Flags = 0;
	bool bAlive = false;
};

UCLASS()
class EYEINTHESKY_API AEyeTerraFX : public AActor
{
	GENERATED_BODY()

public:
	AEyeTerraFX();

	static AEyeTerraFX* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaSeconds) override;

	/** Generico. bGlow = cubo luminoso additivo. */
	void Spawn(const FEyeParticle& P, bool bGlow);

	// --- Ricette ---
	void Debris(const FVector& Pos, const FLinearColor& Color, int32 Count, const FVector& BaseVel, float Speed, float Size);
	void Blood(const FVector& Pos, const FVector& Dir, int32 Count, float Speed, float Spread = 0.6f, bool bDark = false);
	void Gib(const FVector& Pos, const FVector& Vel, const FVector& Size, const FLinearColor& Color, const FQuat& Rot, float Life = 45.f);
	void Petals(const FVector& Pos, int32 Count, const FLinearColor& Color);
	void Sparks(const FVector& Pos, const FVector& Dir, int32 Count, const FLinearColor& Color, float Speed = 900.f);
	void Smoke(const FVector& Pos, int32 Count, float Size, const FLinearColor& Color, float Life = 4.f, float Rise = 60.f);
	void Tracer(const FVector& From, const FVector& To, const FLinearColor& Color, float Speed = 30000.f, float Width = 3.f);
	void Casing(const FVector& Pos, const FVector& Vel, bool bShell);
	void Fireball(const FVector& Pos, float Radius);
	void Flash(const FVector& Pos, const FLinearColor& Color, float Intensity, float Radius, float Life);
	void Beam(const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float Life);
	/** (Claude di Manu) I COLPI DEGLI INCROCIATORI. Lance: un filo di luce con cubetti che gli girano attorno; Shell: un grappolo di cubi
	 *  roventi che vola. Larghi da lontano, sottili dove ti passano vicino: prima erano scatole piene, da vicino lastre bianche. */
	void Lance(const FVector& From, const FVector& To, const FLinearColor& Color, float Width, float Life);
	void Shell(const FVector& From, const FVector& To, const FLinearColor& Color, float Speed, float Width);
	/** (Claude di Manu) UN GETTO D'ACQUA in pressione, da chiamare a ogni fotogramma: acqua polverizzata che corre, gocce che ricadono, la spruzzata dove batte. */
	void WaterJet(const FVector& From, const FVector& To, const FVector& Normal, bool bHit, float Width, float Dt);
	void LightShards(const FVector& Pos, int32 Count, const FLinearColor& Color, float Speed);

	/** (Claude di Manu) Chi gioca e' al chiuso dentro un incrociatore: gli scoppi della battaglia di fuori non passano le pareti (ne' luce ne' fumo).
	 *  Reach: fin dove arriva quell'effetto. true: non si disegna. */
	bool ShutOut(const FVector& Pos, float Reach) const;

	int32 GetAliveCount() const { return AliveSolid + AliveGlow; }

	/** Cenere che cade attorno a questo punto (la camera). */
	FVector AshCenter = FVector::ZeroVector;
	FLinearColor AshColor = FLinearColor(0.45f, 0.43f, 0.4f);
	float AshDensity = 1.f;
	// CLIMI (EyeClimate): vento, quanto cade in fretta, quanto e' grande e quanto brilla (neve, sabbia, spore, lapilli)
	FVector AshWind = FVector::ZeroVector;
	float AshFall = 1.f;
	float AshSize = 1.f;
	float AshGlow = 0.f;
	FLinearColor AppliedAshColor = FLinearColor(-1.f, 0.f, 0.f);
	float AppliedAshGlow = -1.f;

private:
	struct FPool
	{
		TArray<FEyeParticle> Parts;
		TArray<FTransform> Xf;
		TArray<uint8> Dirty, Sent;
		int32 Cursor = 0;
		bool bCustomDirty = false;
	};

	void InitPool(FPool& Pool, UInstancedStaticMeshComponent* ISM, int32 Count);
	void UpdatePool(FPool& Pool, UInstancedStaticMeshComponent* ISM, float Dt, AEyeVoxelWorld* World, int32& OutAlive);
	void SpawnIn(FPool& Pool, UInstancedStaticMeshComponent* ISM, const FEyeParticle& P);
	void UpdateAsh(float Dt);
	void UpdateLights(float Dt);
	void UpdateShelter(float Dt);
	/** Quanto e' lontano dalle stanze dell'incrociatore dove sta chi gioca (0 = dentro). */
	float FromRooms(const FVector& Pos) const;
	TWeakObjectPtr<class AEyeSpacePirateShip> Shelter;
	float ShelterT = 0.f;

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SolidISM;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> GlowISM;
	/** (Claude di Manu) I colpi, i raggi e le scintille: un filo di luce con l'alone (Tools/build_bagliore_material.py), non piu' scatole accese. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HaloISM;
	FPool HaloPool;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> AshISM;
	/** Il fumo: cubetti semitrasparenti (si vede attraverso, anche negli arrembaggi e nelle cannonate). */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HazeISM;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;

	/** (Claude di Manu) Le gocce di sangue e i bossoli: tondi, non dadini. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DropISM;
	FPool Solid, Glow, HazePool, DropPool;
	TArray<float> LightLife, LightMaxLife, LightPeak;
	struct FEmberBed { FVector At; float Remaining, Duration, Size, Delay; };
	TArray<FEmberBed> EmberBeds;
	int32 LightCursor = 0;
	TArray<FVector> AshPos;
	TArray<FVector> AshVel;
	int32 AshShown = MaxAsh;
	int32 AliveSolid = 0, AliveGlow = 0;
	int32 StainsThisFrame = 0;
	uint32 FrameCount = 0;
	float Time = 0.f;

	static constexpr int32 MaxSolid = 5000;
	static constexpr int32 MaxGlow = 2500;
	static constexpr int32 MaxAsh = 700;
	static constexpr int32 MaxHaze = 1500;
	static constexpr int32 MaxDrop = 1400;
};
