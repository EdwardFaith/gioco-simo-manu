// EYE IN THE SKY - (Claude di Manu) IL RETTANGOLO DA CONQUISTARE.
//
// Attorno a ogni caserma, per terra, c'e' una cornice che brilla del colore di chi la tiene: resta anche quando la caserma e' rasa
// al suolo, e dice dove entrare. Mentre la conquisti la cornice si riempie del tuo colore partendo dalla porta; se si puo'
// prendere (scudo giu') dagli angoli salgono quattro fasci di luce che si vedono da lontano.
#include "Terra/EyeBlocks.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeWar.h"

#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/Canvas.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"

using namespace EyeConquest;

namespace
{
	constexpr float Cube = 25.f;   // i cubetti della cornice

	/** Il giro della cornice: 0 davanti alla porta (+X), 1 dietro, uguale dalle due parti. */
	float Along(float X, float Y, float H)
	{
		const float A = FMath::Abs(FMath::Atan2(Y / H, X / H)) / PI;
		return FMath::Clamp(A, 0.f, 1.f);
	}
}

void AEyeWar::UpdateRect(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	const FPoint& Pt = L->Points[p];
	const FEyeNetFront* F = EyeConquest::Front(this, p);
	const int32 Own = PointOwner(this, p), Mine = Me ? (int32)Me->GetFaction() : -1;
	const int32 Taker = F && F->Capper >= 0 && F->Progress > 0 ? F->Capper : -1;
	const float Want = Taker >= 0 ? F->Progress / 100.f : 0.f;
	V.RectK = Want < V.RectK - 0.5f ? Want : FMath::FInterpTo(V.RectK, Want, Dt, 6.f);
	const FTransform X(FRotator(0.f, Pt.BarracksYaw, 0.f), Pt.BarracksFeet());

	// --- la cornice ---
	const int32 Key = Own + (Taker + 1) * 8 + FMath::RoundToInt(V.RectK * 60.f) * 64;
	if (!V.Rect)
	{
		V.Rect = EyeBlocks::NewMesh(this, GetRootComponent(), Cube, true);
		V.Rect->SetWorldTransform(X);
		V.Rect->SetCastShadow(false);
	}
	if (V.RectKey != Key)
	{
		V.RectKey = Key;
		V.Rect->Cells.Reset();
		const int32 N = FMath::RoundToInt(Pt.Half / Cube);
		UEyeBlockMesh::FCell A, B;
		A.Color = SideColor(Own);
		A.Emissive = 2.2f;
		B.Color = SideColor(FMath::Max(0, Taker));
		B.Emissive = 4.5f;
		for (int32 i = -N; i < N; ++i) for (int32 w = 0; w < 2; ++w)
		{
			for (const FIntVector& C : { FIntVector(i, -N + w, 0), FIntVector(i, N - 1 - w, 0), FIntVector(-N + w, i, 0), FIntVector(N - 1 - w, i, 0) })
			{
				V.Rect->Cells.Add(C, Taker >= 0 && Along((C.X + 0.5f) * Cube, (C.Y + 0.5f) * Cube, Pt.Half) < V.RectK ? B : A);
			}
		}
		V.Rect->Rebuild();
	}

	// --- i veli sui lati e i fasci agli angoli ---
	if (!V.Lights[0])
	{
		for (int32 i = 0; i < 8; ++i)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetupAttachment(RootComponent);
			C->SetAbsolute(true, true, true);
			C->SetStaticMesh(EyeAssets::Shape(i < 4 ? TEXT("Cube") : TEXT("Cylinder")));
			C->SetMaterial(0, UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Faro")), this));
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->bNeverDistanceCull = true;
			C->SetVisibleInRayTracing(false);
			C->RegisterComponent();
			V.Lights[i] = C;
		}
	}
	// si puo' prendere adesso (da chi gioca qui)? allora si accende
	const bool bOpen = Mine >= 0 && Mine < 3 && Own != Mine && !IsShielded(this, p) && CanTake(this, p, Mine);
	const bool bHot = Taker >= 0;
	const float Pulse = 0.75f + 0.25f * FMath::Sin(Time * 4.f);
	const FLinearColor C = SideColor(bHot ? Taker : Own);
	for (int32 i = 0; i < 8; ++i)
	{
		UStaticMeshComponent* B = V.Lights[i];
		const bool bBeam = i >= 4;
		const float Tall = bBeam ? 900.f : (bHot || bOpen ? 420.f : 170.f);
		const bool bShow = !bBeam || bHot || bOpen || V.Mode == 1;
		if (B->GetVisibleFlag() != bShow) { B->SetVisibility(bShow); }
		if (!bShow) { continue; }
		const float Sx = (i & 1) ? 1.f : -1.f, Sy = (i & 2) ? 1.f : -1.f;
		FVector At, Sc;
		if (bBeam) { At = FVector(Sx * Pt.Half, Sy * Pt.Half, Tall * 0.5f); Sc = FVector(0.7f, 0.7f, Tall / 100.f); }
		else if (i & 2) { At = FVector(0.f, Sx * Pt.Half, Tall * 0.5f); Sc = FVector(Pt.Half / 50.f, 0.05f, Tall / 100.f); }
		else { At = FVector(Sx * Pt.Half, 0.f, Tall * 0.5f); Sc = FVector(0.05f, Pt.Half / 50.f, Tall / 100.f); }
		B->SetWorldLocationAndRotation(X.TransformPosition(At), X.GetRotation());
		B->SetWorldScale3D(Sc);
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(B->GetMaterial(0)))
		{
			M->SetVectorParameterValue(TEXT("Colore"), C);
			M->SetScalarParameterValue(TEXT("Alto"), Tall);
			M->SetScalarParameterValue(TEXT("Forza"), bBeam ? (bHot || bOpen ? 1.6f * Pulse : 0.6f) : (bHot || bOpen ? 1.5f * Pulse : 0.7f));
		}
	}
}

/** Dentro un rettangolo: cosa sta succedendo, in grande al centro in basso. */
void AEyeTerraHUD::DrawRectangle(AEyeSurvivor* P)
{
	const AEyeWar* War = AEyeWar::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!War || !L || !P || P->IsDead() || P->IsInMenu() || !IsRunning(this)) { return; }
	const int32 Mine = P->GetFaction(), City = CityAt(this, P->GetActorLocation(), 0.f);
	if (City < 0 || Mine > 2) { return; }
	const FCityInfo& CI = L->Cities[City];
	int32 In = -1;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { if (L->Points[p].Contains(P->GetActorLocation())) { In = p; } }
	if (In < 0) { return; }
	const FPoint& Pt = L->Points[In];
	const FEyeNetFront* F = EyeConquest::Front(this, In);
	const int32 Own = PointOwner(this, In);
	FString Big, Small;
	float Full = -1.f;
	FLinearColor C = SideColor(Mine);
	const FLinearColor Bad(1.f, 0.35f, 0.2f);
	if (Own != Mine)
	{
		int32 Foes = 0;
		if (F) { const int32 N[4] = { F->Count0, F->Count1, F->Count2, F->Count3 }; for (int32 s = 0; s < 4; ++s) { Foes += s != Mine ? N[s] : 0; } }
		Full = F && F->Capper == Mine ? F->Progress / 100.f : 0.f;
		if (IsShielded(this, In)) { Big = TEXT("SCUDO ACCESO"); Small = TEXT("SPEGNI IL GENERATORE QUI FUORI, DI FIANCO"); C = Bad; }
		else if (EyeFrontline::On(this) && !CanTake(this, In, Mine)) { Big = TEXT("PUNTO NON COLLEGATO"); Small = TEXT("PRIMA PRENDI QUELLO IN MEZZO: LE LINEE SULLA PIANTINA"); C = Bad; }
		else if (!CanTake(this, In, Mine)) { Big = TEXT("PRIMA LE CASERME"); Small = TEXT("IL PALAZZO SI PRENDE PER ULTIMO"); C = Bad; }
		else if (Foes > 0) { Big = FString::Printf(TEXT("CONQUISTA FERMA  %d%%"), FMath::RoundToInt(Full * 100.f)); Small = FString::Printf(TEXT("NEMICI DENTRO IL RETTANGOLO: %d. ELIMINALI"), Foes); C = Bad; }
		else if (F && F->Hold > 0) { Big = FString::Printf(TEXT("RESISTI  %d S"), F->Hold); Small = TEXT("CONTRATTACCANO: NON USCIRE DAL RETTANGOLO"); Full = 1.f - F->Hold / 30.f; }
		else { Big = FString::Printf(TEXT("STAI CONQUISTANDO  %d%%"), FMath::RoundToInt(Full * 100.f)); Small = TEXT("RESTA DENTRO IL RETTANGOLO"); }
	}
	else
	{
		if (F && F->Hold > 0 && F->Capper >= 0 && F->Capper != Mine) { Big = FString::Printf(TEXT("ANCORA %d S E LA PERDETE"), F->Hold); Small = TEXT("CACCIALI DAL RETTANGOLO"); Full = F->Hold / 30.f; C = Bad; }
		else if (F && F->Capper >= 0 && F->Capper != Mine && F->Progress > 0) { Big = FString::Printf(TEXT("I %s LA STANNO PRENDENDO  %d%%"), SideName(F->Capper), F->Progress); Small = TEXT("CACCIALI DAL RETTANGOLO"); Full = F->Progress / 100.f; C = SideColor(F->Capper); }
		else if (F && F->Builder == Mine && F->Build > 0) { Big = FString::Printf(TEXT("CANTIERE  %d%%"), F->Build); Small = TEXT("GLI OPERAI RICOSTRUISCONO: DIFENDILI"); Full = F->Build / 100.f; }
		else if (BarracksHP(this, In) <= 0) { Big = TEXT("RASA AL SUOLO"); Small = F && F->Builder == Mine ? TEXT("GLI OPERAI SONO ARRIVATI") : TEXT("F7: CHIAMA GLI OPERAI A RICOSTRUIRLA"); }
		else { return; }
	}
	const float SW = Canvas->ClipX, SH = Canvas->ClipY, W = 520.f * U, X = SW * 0.5f - W * 0.5f, Y = SH - 268.f * U;
	DrawRect(FLinearColor(0.004f, 0.01f, 0.016f, 0.72f), X, Y, W, (Full >= 0.f ? 92.f : 72.f) * U);
	DrawRect(C, X, Y, W, 3.f * U);
	Text(Pt.Name, SW * 0.5f, Y + 8.f * U, FLinearColor(0.7f, 0.67f, 0.6f), 0.44f * U, true);
	Text(Big, SW * 0.5f, Y + 22.f * U, C, 0.8f * U, true);
	Text(Small, SW * 0.5f, Y + 50.f * U, FLinearColor(0.92f, 0.9f, 0.84f), 0.52f * U, true);
	if (Full >= 0.f)
	{
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.15f), X + 20.f * U, Y + 76.f * U, W - 40.f * U, 9.f * U);
		DrawRect(C, X + 20.f * U, Y + 76.f * U, (W - 40.f * U) * FMath::Clamp(Full, 0.f, 1.f), 9.f * U);
	}
}
