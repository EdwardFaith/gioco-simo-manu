// EYE IN THE SKY - (Claude delle costruzioni) LA VESTE DELLE CITTA': i modelli scolpiti sopra le case e i palazzi delle fazioni.
//
// Sotto ci sono i cubi (EyeTerraGenTown.cpp): fermano, si rompono, vanno in rete come sempre. Sopra, i pezzi di Tools/case_*_blender.py.
// Il generatore, quando fa una casa, lo dice qui (EyeTown::Mark, anche da un altro thread); quando i blocchi sono arrivati si montano i pezzi.
// Una citta' ha migliaia di pezzi: quelli sani sono copie dello stesso modello in un componente solo per tipo (non pesano); diventa un pezzo
// a se' solo quello che si muove li' vicino (ingranaggi, occhi, sacche) o che ha dei buchi (EyeCarve). Troppi blocchi rotti: il pezzo crolla.
// Solo aspetto: ognuno lo disegna sul suo computer, dai blocchi, che sono uguali per tutti.
#pragma once

#include "CoreMinimal.h"
#include "InstanceDataTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "Terra/EyeTerraSculpt.h"
#include "EyeTownDress.generated.h"

class AEyeVoxelWorld;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

namespace EyeTown
{
	/** Una casa (K 0..3) o un palazzo (K -1) messi dal generatore. O: il centro a terra, in blocchi. */
	struct FSite
	{
		FVector3f O = FVector3f::ZeroVector;
		uint8 Style = 0, Turn = 0;
		int8 K = 0;
		bool operator==(const FSite& B) const { return O == B.O && Style == B.Style && Turn == B.Turn && K == B.K; }
	};
	/** Quali blocchi copre ogni pezzo (dal centro del lotto, gia' girati). Si calcola una volta per tipo, su un altro thread. */
	struct FPlan { TArray<TArray<FIntVector>> Cells; };
	typedef TSharedPtr<const FPlan, ESPMode::ThreadSafe> FPlanPtr;
	/** La prova: ogni pezzo di ogni casa trova i suoi blocchi? Torna quanti errori. */
	int32 Check();
}

UCLASS()
class UEyeTownDress : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEyeTownDress, STATGROUP_Tickables); }
	virtual bool DoesSupportWorldType(const EWorldType::Type T) const override { return T == EWorldType::Game || T == EWorldType::PIE; }
	/** Per le prove: case vestite, pezzi montati, pezzi a se', pezzi crollati. */
	FString Count() const;
	/** Per le prove, quanto pesa la veste: 0 com'e', 1 senza ombre, 2 nascosta (ma si continua a guardare i blocchi), 3 nascosta e ferma. */
	void Weigh(int32 Mode);

private:
	enum class EState : uint8 { Unseen, On, Fallen };
	struct FPiece
	{
		int32 Part = 0;                              // indice in Parts
		FTransform X;                                // nel mondo
		FPrimitiveInstanceId Id;                     // la copia nel componente del suo tipo
		TWeakObjectPtr<UStaticMeshComponent> Own;    // oppure un componente suo
		int32 Rk = -1;                               // in quale mucchio sta la copia
		TBitArray<> Lost;
		int32 NumLost = 0;
		EState State = EState::Unseen;
	};
	struct FSuit
	{
		EyeTown::FSite Site;
		EyeTown::FPlanPtr Plan;
		FIntVector O = FIntVector::ZeroValue;
		FVector At = FVector::ZeroVector;
		TArray<FPiece> Pieces;
		int32 Next = 0, Unseen = 0;
		float Dist = 1e9f;
		bool bShade = false;                         // vicina: i modelli fanno ombra. Lontana la fanno solo i cubi sotto (misurato: 7 millesimi di scheda video in meno)
	};

	UPROPERTY() TObjectPtr<AActor> Rack;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Copies;   // uno per modello, poi uno per modello specchiato; poi gli stessi, senza ombra, per le case lontane
	TMap<FIntVector, TSharedPtr<FSuit>> Suits;
	TArray<TWeakPtr<FSuit>> Near, Far;
	int32 NearAt = 0, FarAt = 0;
	float ScanT = 0.f, Clock = 0.f;
	bool bStill = false;   // ferma, per la prova del peso
	FVector View = FVector::ZeroVector;

	void Scan(AEyeVoxelWorld* W);
	void Drop(FSuit& S);
	int32 Watch(AEyeVoxelWorld* W, FSuit& S, FPiece& P, int32 Index);   // quanti blocchi ha guardato
	void Show(FSuit& S, FPiece& P);
	void Hide(FPiece& P);
	void Move(FSuit& S, float Dt);
	UInstancedStaticMeshComponent* CopiesOf(int32 Which);
};
