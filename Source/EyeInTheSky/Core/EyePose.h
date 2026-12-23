// EYE IN THE SKY - (Claude di Manu) UNA POSA, UN COLPO SOLO.
// Muovere una giuntura di Unreal ricalcola subito tutto quello che ci pende; un soldato ne muove quindici, una dentro l'altra, e poi
// si sposta: ogni pezzo veniva ricalcolato quattro o cinque volte a fotogramma. Qui le giunture si scrivono e basta (Turn, Place),
// e alla fine del blocco (FOnce) si ricalcola tutto una volta sola.
#pragma once

#include "Components/SceneComponent.h"

namespace EyePose
{
	inline uint32 Writes = 0;   // quante giunture sono cambiate davvero (solo filo di gioco)
	inline void Turn(USceneComponent* C, const FRotator& R)
	{
		if (C && !C->GetRelativeRotation().Equals(R, 0.02)) { C->SetRelativeRotation_Direct(R); ++Writes; }
	}
	inline void Turn(USceneComponent* C, const FQuat& Q) { Turn(C, Q.Rotator()); }
	inline void Place(USceneComponent* C, const FVector& P)
	{
		if (C && !C->GetRelativeLocation().Equals(P, 0.01)) { C->SetRelativeLocation_Direct(P); ++Writes; }
	}
	template<class TRot> void Set(USceneComponent* C, const FVector& P, const TRot& R) { Place(C, P); Turn(C, R); }
	/** gira di altri R (come AddRelativeRotation) */
	inline void Add(USceneComponent* C, const FRotator& R)
	{
		if (C) { C->SetRelativeRotation_Direct((R.Quaternion() * C->GetRelativeRotation().Quaternion()).Rotator()); ++Writes; }
	}
	/** gira di altri Q attorno ai propri assi (come AddLocalRotation) */
	inline void Spin(USceneComponent* C, const FQuat& Q)
	{
		if (C) { C->SetRelativeRotation_Direct((C->GetRelativeRotation().Quaternion() * Q).Rotator()); ++Writes; }
	}

	/** Finche' esiste, il corpo si sposta e le giunture si scrivono senza ricalcolare niente; alla fine, tutto insieme. */
	struct FOnce
	{
		struct FEnd
		{
			USceneComponent* Root;
			FTransform Was;
			uint32 Before = Writes;
			// se la radice si e' mossa i figli sono gia' aggiornati (con le giunture nuove); se no si fa adesso, se serve
			~FEnd() { if (Writes != Before && IsValid(Root) && Root->IsRegistered() && Root->GetComponentTransform().Equals(Was, UE_SMALL_NUMBER)) { Root->UpdateComponentToWorld(); } }
		} End;
		FScopedMovementUpdate Move;
		explicit FOnce(USceneComponent* Root) : End{ Root, Root->GetComponentTransform() }, Move(Root, EScopedUpdate::DeferredUpdates) {}
	};
}
