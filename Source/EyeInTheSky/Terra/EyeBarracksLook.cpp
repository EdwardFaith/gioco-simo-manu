// EYE IN THE SKY - (Claude di Simo) Il modello delle caserme: vedi Terra/EyeBarracksLook.h.
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSkyCraft.h"
#include "Terra/EyeTerraFX.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	struct FPlace { const TCHAR* Name; float X, Y, Z, Yaw, Scale; };

	// le stesse misure di POSTI in Tools/caserme_blender.py (cm, porta verso +X). Il primo pezzo sono i muri: cadono solo alla fine.
	const FPlace GPlaceR[] = {
		{ TEXT("Muri"), 0, 0, 0, 0, 1 }, { TEXT("Torre"), 560, 560, 0, 0, 1 }, { TEXT("Torre"), 560, -560, 0, 0, 1 }, { TEXT("Torre"), -560, 560, 0, 0, 1 },
		{ TEXT("Torre"), -560, -560, 0, 0, 1 }, { TEXT("Tetto"), -60, 0, 745, 0, 1 }, { TEXT("Occhio"), 622, 0, 590, 0, 1 } };
	const FPlace GPlaceO[] = {
		{ TEXT("Muri"), 0, 0, 0, 0, 1 }, { TEXT("Colonna"), 560, 480, 98, 0, 1 }, { TEXT("Colonna"), 560, -480, 98, 0, 1 }, { TEXT("Colonna"), 560, 160, 98, 0, 1 },
		{ TEXT("Colonna"), 560, -160, 98, 0, 1 }, { TEXT("Frontone"), 560, 0, 720, 0, 1 }, { TEXT("Cupola"), -150, 0, 762, 0, 1 } };
	const FPlace GPlaceV[] = {
		{ TEXT("Muri"), 0, 0, 0, 0, 1 }, { TEXT("Guglia"), -300, -300, 0, 225, 1 }, { TEXT("Guglia"), -260, 330, 0, 128, 1.2f }, { TEXT("Guglia"), 150, -360, 0, -67, 0.88f },
		{ TEXT("Uova"), 640, 480, 0, 0, 1 }, { TEXT("Uova"), 610, -510, 0, 200, 1 }, { TEXT("Corona"), 0, 0, 850, 0, 1 } };

	constexpr float FileScale = 4.f;   // i file sono a 1/4

	/** I muri (in cm, senza scala): qui i cubetti restano anche se cade il pezzo che ci sta sopra. */
	bool InWalls(int32 Style, const FVector& P)
	{
		if (Style == 2) { return FMath::Square(P.X / 580.f) + FMath::Square(P.Y / 580.f) + FMath::Square(P.Z / 920.f) <= 1.f; }
		if (Style == 1) { return P.X > -620.f && P.X < 360.f && FMath::Abs(P.Y) < 510.f && P.Z < 760.f; }
		return FMath::Abs(P.X) < 610.f && FMath::Abs(P.Y) < 610.f && P.Z < 750.f;
	}
}

void FEyeBarracksLook::Clear()
{
	for (int32 i = 0; i < Num; ++i) { EyeSkyCraft::Destroy(Set[i]); Style[i] = -1; }
}

void FEyeBarracksLook::Show(AActor* Owner, UEyeBlockMesh* M, EWhat What, int32 InStyle, float Scale, bool bUp)
{
	EyeRobot::FSet& S = Set[What];
	if (!bUp)
	{
		// giu': il modello va in pezzi e sotto si vedono le rovine (o il cantiere) a cubetti
		EyeRobot::BreakAll(S, false);
		M->bGhost = false;
		M->SetHiddenInGame(false);
		M->SetCastShadow(true);
		return;
	}
	if (What == House) { LastHit = FVector::ZeroVector; }
	if (InStyle != Style[What])
	{
		EyeSkyCraft::Destroy(S);
		Style[What] = InStyle;
		if (InStyle >= 0 && InStyle <= 2)
		{
			const TCHAR* F = InStyle == 1 ? TEXT("O") : (InStyle == 2 ? TEXT("V") : TEXT("R"));
			if (What == House)
			{
				const TArrayView<const FPlace> Places = InStyle == 1 ? MakeArrayView(GPlaceO) : (InStyle == 2 ? MakeArrayView(GPlaceV) : MakeArrayView(GPlaceR));
				for (const FPlace& Pl : Places)
				{
					const int32 I = EyeRobot::Add(S, Owner, M, *FString::Printf(TEXT("CAS_%s_%s"), F, Pl.Name), FVector(Pl.X, Pl.Y, Pl.Z) * Scale, FRotator(0.f, Pl.Yaw, 0.f), FileScale * Scale * Pl.Scale, 1.f);
					if (I < 0) { EyeSkyCraft::Destroy(S); break; }   // manca un modello: restano i cubetti
				}
			}
			else
			{
				EyeRobot::Add(S, Owner, M, *FString::Printf(TEXT("CAS_%s_%s"), F, What == Flak ? TEXT("Contraerea") : (What == Shield ? TEXT("Scudo") : TEXT("Generatore"))), FVector::ZeroVector, FRotator::ZeroRotator, FileScale * (What == Shield ? Scale : 1.f), 1.f);
				if (What == Shield && S.Parts.Num()) { S.Parts[0].C->SetCastShadow(false); }
			}
		}
	}
	else { EyeSkyCraft::Fix(S); }
	const bool bModel = S.Parts.Num() > 0;
	S.SmokeMax = 150.f;   // pezzi grandi: senza limite il fumo copre tutta la caserma
	M->bGhost = bModel;
	M->SetHiddenInGame(bModel);
	M->SetCastShadow(!bModel);
}

void FEyeBarracksLook::Damage(UEyeBlockMesh* M, int32 HP, float Scale, bool bFx)
{
	EyeRobot::FSet& S = Set[House];
	const int32 N = S.Parts.Num() - 1;
	if (N <= 0 || S.Parts[0].bGone) { return; }
	// il primo pezzo cade sotto il 90% di vita, l'ultimo al 20%
	const int32 Want = HP >= 90 ? 0 : FMath::Clamp(1 + FMath::FloorToInt((90 - HP) / 70.f * (N - 1)), 1, N);
	int32 Gone = 0;
	for (int32 i = 1; i <= N; ++i) { Gone += S.Parts[i].bGone ? 1 : 0; }
	if (Gone >= Want) { return; }
	bool bCut = false;
	for (; Gone < Want; ++Gone)
	{
		int32 Pick = -1;
		float Best = 1e18f;
		for (int32 i = 1; i <= N; ++i)
		{
			if (S.Parts[i].bGone || !S.Parts[i].C) { continue; }
			const float D = LastHit.IsZero() ? (float)i : FVector::Dist(S.Parts[i].C->Bounds.Origin, LastHit);
			if (D < Best) { Best = D; Pick = i; }
		}
		if (Pick < 0) { break; }
		// i cubetti nascosti di quel pezzo (non i muri): li' non si sbatte piu'
		const FBox B = S.Parts[Pick].C->GetStaticMesh()->GetBoundingBox().TransformBy(FTransform(FRotator(S.Parts[Pick].Rot), S.Parts[Pick].Loc, S.Parts[Pick].Scale));
		for (auto It = M->Cells.CreateIterator(); It; ++It)
		{
			const FVector P = (FVector(It.Key()) + 0.5f) * M->Res;
			if (B.IsInsideOrOn(P) && !InWalls(Style[House], P / Scale)) { It.RemoveCurrent(); bCut = true; }
		}
		EyeRobot::Break(S, Pick, bFx);
		if (!bFx) { S.Parts[Pick].bFalling = false; S.Parts[Pick].C->SetVisibility(false); }
	}
	if (bCut) { M->Rebuild(); }
}

void FEyeBarracksLook::Spark(EWhat What, const FVector& At, float Damage)
{
	if (What == House) { LastHit = At; }
	EyeRobot::FSet& S = Set[What];
	EyeRobot::Hit(S, At, 60.f, 0.f);   // solo il lampo: la vita la decide chi ospita
	if (!S.Parts.Num() || !S.Parts[0].C) { return; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(S.Parts[0].C))
	{
		const FLinearColor C = Style[What] == 1 ? FLinearColor(0.6f, 0.57f, 0.5f) : (Style[What] == 2 ? FLinearColor(0.06f, 0.14f, 0.04f) : FLinearColor(0.12f, 0.04f, 0.04f));
		FX->Debris(At, C, Damage > 60.f ? 8 : 3, FVector(0.f, 0.f, 200.f), 500.f, Damage > 60.f ? 22.f : 12.f);
	}
}

void FEyeBarracksLook::Tick(float Dt, UObject* Ctx)
{
	for (EyeRobot::FSet& S : Set) { if (S.Parts.Num()) { EyeRobot::Tick(S, Dt, Ctx); } }
}
