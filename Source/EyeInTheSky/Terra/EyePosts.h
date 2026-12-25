// EYE IN THE SKY - (Claude di Manu) I luoghi della conquista: avamposti, torri, metro. Vedi EyePosts.cpp.
#pragma once
#include "CoreMinimal.h"
#include "Terra/EyeTerraGen.h"

class AEyeSurvivor;
struct FEyeNetConquest;

namespace EyePosts
{
	enum EKind : uint8 { None, Camp, Tower, Moon, Prize };
	constexpr int32 HirePrice = 150;   // denti d'oro

	EKind KindOf(EyeTerra::EPlace T);
	/** Di chi e' il luogo (-1 nessuno). */
	int32 OwnerOf(const UObject* Ctx, uint64 Id);
	/** Quanti luoghi di quel tipo tiene una fazione (in una zona, o dappertutto con City -1). */
	int32 Count(const FEyeNetConquest& S, int32 Side, EKind Kind, int32 City = -1);
	int32 ArmiesOf(const FEyeNetConquest& S, int32 Side);
	int32 HelpFor(const FEyeNetConquest& S, int32 Side, int32 City);

	/** Il riquadro del luogo dove sta il giocatore. */
	bool GetPanel(const AEyeSurvivor* Me, FString& Title, FString& Line, float& Progress, int32& Owner);
	bool CanHire(const AEyeSurvivor* Me);
	void Hire(AEyeSurvivor* Me);

	/** Le linee della metro dalla citta' dove sta il giocatore. */
	struct FLine { int32 City = -1; FString Name; int32 Owner = -1; FVector At = FVector::ZeroVector; };
	void MetroLines(const AEyeSurvivor* Me, TArray<FLine>& Out);
	void Ride(AEyeSurvivor* Me, const FLine& To);
}
