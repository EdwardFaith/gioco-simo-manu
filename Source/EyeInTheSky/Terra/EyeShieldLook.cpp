// EYE IN THE SKY - (Claude delle costruzioni) Gli scudi e i loro generatori: vedi Terra/EyeShieldLook.h.
#include "Terra/EyeShieldLook.h"
#include "Core/EyeAssets.h"
#include "Core/EyeCarve.h"
#include "Core/EyeMesh.h"
#include "Net/EyeNet.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSkyCraft.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
#include "EyeShieldCells.inl"

	// gli stessi snodi di Tools/generatori_blender.py (SNODI): li' una misura controlla che i pezzi, muovendosi, non si tocchino mai
	const FVector EyeAt(0.f, 0.f, 620.f), HeadAt(0.f, 0.f, 950.f), YokeAt(0.f, 0.f, 868.f), RingAt(0.f, 0.f, 676.f), HaloAt(0.f, 0.f, 1040.f), CombAt(0.f, 0.f, 560.f);

	FQuat Deg(const FVector& Axis, float D) { return FQuat(Axis, FMath::DegreesToRadians(D)); }

	void Fill(UEyeBlockMesh* M, const int8* C, int32 Num, const FLinearColor& Color)
	{
		UEyeBlockMesh::FCell Cell;
		Cell.Pattern = 3;
		for (int32 i = 0; i + 3 < Num; i += 4)
		{
			for (int32 z = 0; z < C[i + 3]; ++z)
			{
				const float K = FMath::Frac(FMath::Sin(C[i] * 12.99f + C[i + 1] * 78.23f + z * 37.72f) * 43758.55f);
				Cell.Color = Color * (0.75f + 0.4f * K);
				M->Cells.Add(FIntVector(C[i], C[i + 1], C[i + 2] + z), Cell);
			}
		}
	}
}

// ----------------------------------------------------------------------
// Il generatore
// ----------------------------------------------------------------------
UEyeGenerator* UEyeGenerator::Of(const USceneComponent* M)
{
	if (M) { for (USceneComponent* C : M->GetAttachChildren()) { if (UEyeGenerator* G = Cast<UEyeGenerator>(C)) { return G; } } }
	return nullptr;
}

int32 UEyeGenerator::Add(const TCHAR* Name, const FVector& At)
{
	const int32 I = EyeRobot::Add(Set, GetOwner(), this, *FString::Printf(TEXT("GEN_%c_%s"), TEXT("ROV")[Style], Name), At, FRotator::ZeroRotator, 1.f, 1.f);
	if (I < 0) { UE_LOG(LogTemp, Warning, TEXT("EyeScudi: manca il modello GEN_%c_%s"), TEXT("ROV")[Style], Name); }
	return I;
}

void UEyeGenerator::Mount(UEyeBlockMesh* M, int32 InStyle, bool bInBroken)
{
	UEyeGenerator* G = NewObject<UEyeGenerator>(M->GetOwner());
	G->Style = FMath::Clamp(InStyle, 0, 2);
	G->bBroken = bInBroken;
	G->Block = M;
	G->SetupAttachment(M);
	G->RegisterComponent();
	G->T = FMath::FRandRange(0.f, 60.f);
	const FLinearColor Body[3] = { FLinearColor(0.09f, 0.075f, 0.075f), FLinearColor(0.7f, 0.66f, 0.6f), FLinearColor(0.16f, 0.06f, 0.05f) };
	const FVector O = FVector::ZeroVector;
	switch (G->Style)
	{
	case 0: bInBroken ? Fill(M, CelleRotteR, UE_ARRAY_COUNT(CelleRotteR), Body[0]) : Fill(M, CelleR, UE_ARRAY_COUNT(CelleR), Body[0]); break;
	case 1: bInBroken ? Fill(M, CelleRotteO, UE_ARRAY_COUNT(CelleRotteO), Body[1]) : Fill(M, CelleO, UE_ARRAY_COUNT(CelleO), Body[1]); break;
	default: bInBroken ? Fill(M, CelleRotteV, UE_ARRAY_COUNT(CelleRotteV), Body[2]) : Fill(M, CelleV, UE_ARRAY_COUNT(CelleV), Body[2]); break;
	}
	if (bInBroken) { G->Add(TEXT("Rotto"), O); }
	else if (G->Style == 0)
	{
		G->Add(TEXT("Torre"), O); G->Add(TEXT("Occhio"), EyeAt); G->Add(TEXT("Testa"), HeadAt);
		G->Add(TEXT("Saette1"), O); G->Add(TEXT("Saette2"), O); G->Add(TEXT("Saette3"), O);
	}
	else if (G->Style == 1)
	{
		G->Add(TEXT("Base"), O); G->Add(TEXT("Campana"), YokeAt); G->Add(TEXT("Anima"), YokeAt); G->Add(TEXT("Cerchio"), RingAt); G->Add(TEXT("Aureola"), HaloAt);
	}
	else { G->Add(TEXT("Base"), O); G->Add(TEXT("Favo"), CombAt); }
	const bool bModel = G->Set.Parts.Num() > 0;
	G->Set.SmokeMax = 300.f;
	M->bGhost = bModel;               // i cubetti prendono i colpi e fermano chi cammina, ma si vede il modello
	M->SetHiddenInGame(bModel);
	M->SetCastShadow(!bModel);
	if (!bInBroken)
	{
		const float S = M->GetComponentScale().X;
		UPointLightComponent* L = NewObject<UPointLightComponent>(M->GetOwner());
		L->SetupAttachment(G);
		L->SetRelativeLocation(G->Style == 1 ? FVector(0.f, 0.f, 430.f) : (G->Style == 2 ? FVector(330.f, 0.f, 600.f) : FVector(260.f, 0.f, 760.f)));
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetLightColor(G->Style == 1 ? FLinearColor(1.f, 0.78f, 0.45f) : (G->Style == 2 ? FLinearColor(0.45f, 1.f, 0.12f) : FLinearColor(1.f, 0.45f, 0.18f)));
		L->SetAttenuationRadius(1700.f * S);
		L->SetCastShadows(false);
		L->MaxDrawDistance = 14000.f;
		L->MaxDistanceFadeRange = 2500.f;
		L->RegisterComponent();
		G->Lamp = L;
	}
	G->TickComponent(0.f, LEVELTICK_All, nullptr);
}

FVector UEyeGenerator::ChargeSpot(int32 K) const
{
	// dove si pianta la carica: sul gradino davanti, dalla parte da cui arriva chi attacca (X)
	const float A = FMath::DegreesToRadians(-30.f + 30.f * K);
	return GetComponentTransform().TransformPosition(FVector(FMath::Cos(A) * 420.f, FMath::Sin(A) * 420.f, 70.f));
}

void UEyeGenerator::Turn(int32 I, const FQuat& Q, float Grow)
{
	if (!Set.Parts.IsValidIndex(I) || Set.Parts[I].bGone || !Set.Parts[I].C) { return; }
	Set.Parts[I].C->SetRelativeRotation(Q);
	if (Grow != 1.f) { Set.Parts[I].C->SetRelativeScale3D(FVector(Grow)); }
}

void UEyeGenerator::Spark(const FVector& At, float Damage)
{
	for (EyeRobot::FPart& P : Set.Parts)
	{
		if (P.bGone || !P.C || FVector::DistSquared(P.C->Bounds.Origin, At) > FMath::Square(P.C->Bounds.SphereRadius + 60.f)) { continue; }
		P.Flash = 1.f;
		EyeCarve::Hit(P.C, At, FMath::Clamp(Damage * 0.5f, 12.f, 90.f) * GetComponentScale().X);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		const FLinearColor C = Style == 1 ? FLinearColor(0.6f, 0.57f, 0.5f) : (Style == 2 ? FLinearColor(0.2f, 0.05f, 0.03f) : FLinearColor(0.12f, 0.06f, 0.04f));
		FX->Debris(At, C, Damage > 60.f ? 8 : 3, FVector(0.f, 0.f, 200.f), 500.f, Damage > 60.f ? 22.f : 12.f);
	}
}

void UEyeGenerator::Shatter()
{
	if (bBroken || bFlying) { return; }
	bFlying = true;
	DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	for (int32 i = 0; i < Set.Parts.Num(); ++i)
	{
		EyeRobot::FPart& P = Set.Parts[i];
		// il corpo lo mostra gia' il relitto; quello che sta sospeso salta in aria
		const bool bFly = (Style == 0 && i == 2) || (Style == 1 && i >= 3) || (Style == 2 && i == 1);
		if (bFly) { EyeRobot::Break(Set, i, false); }
		else if (P.C) { P.C->SetVisibility(false); }
	}
	if (Lamp.IsValid()) { Lamp->DestroyComponent(); }
	T = 0.f;
}

void UEyeGenerator::Clear()
{
	EyeSkyCraft::Destroy(Set);
	if (Lamp.IsValid()) { Lamp->DestroyComponent(); }
	DestroyComponent();
}

void UEyeGenerator::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	if (bFlying)
	{
		T += Dt;
		EyeRobot::Tick(Set, Dt, this);
		if (T > 12.f) { Clear(); }
		return;
	}
	if (!Block.IsValid() || GetAttachParent() != Block.Get()) { Clear(); return; }   // chi l'aveva montato l'ha tolto
	const bool bShow = Block->GetVisibleFlag();
	const bool bSeen = Dt <= 0.f || (Set.Parts.Num() && Set.Parts[0].C && Set.Parts[0].C->WasRecentlyRendered(0.6f));
	EyeRobot::Tick(Set, Dt, this);
	if (bBroken)
	{
		if (Set.Parts.Num() && Set.Parts[0].C && Set.Parts[0].C->GetVisibleFlag() != bShow) { Set.Parts[0].C->SetVisibility(bShow); }
		return;
	}
	if (!bSeen) { return; }
	T += Dt;
	// ferito: annerisce a poco a poco
	Shown = FMath::FInterpTo(Shown, Life, Dt, 2.f);
	for (EyeRobot::FPart& P : Set.Parts) { if (P.C && !P.bGone) { P.C->SetCustomPrimitiveDataFloat(3, 0.42f * (1.f - Shown)); } }
	const float S = GetComponentScale().X, Bad = 1.f - Shown;
	float Light = 1.f;
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector View = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : GetComponentLocation();
	const float Far = FVector::Dist(View, GetComponentLocation());
	HumT -= Dt;
	if (Style == 0)
	{
		// la testa gira, l'occhio segue chi si avvicina a scatti, le saette saltano da un palo all'altro
		Turn(2, Deg(FVector::ZAxisVector, FMath::Fmod(T * 11.f, 360.f)));
		LookT -= Dt;
		if (LookT <= 0.f)
		{
			LookT = FMath::FRandRange(0.35f, 1.6f);
			const FVector To = GetComponentTransform().InverseTransformPosition(View) - EyeAt;
			const bool bLook = Far < 9000.f && To.X > 0.f;
			WantYaw = FMath::Clamp(bLook ? (float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) + FMath::FRandRange(-2.f, 2.f) : FMath::FRandRange(-26.f, 26.f), -28.f, 28.f);
			WantPitch = FMath::Clamp(bLook ? (float)FMath::RadiansToDegrees(FMath::Atan2(To.Z, To.Size2D())) : FMath::FRandRange(-10.f, 6.f), -18.f, 18.f);
		}
		Yaw = FMath::FInterpTo(Yaw, WantYaw, Dt, 9.f);
		Pitch = FMath::FInterpTo(Pitch, WantPitch, Dt, 9.f);
		Turn(1, (FRotator(Pitch, Yaw, 0.f)).Quaternion());
		BoltT -= Dt;
		if (BoltT <= 0.f)
		{
			const bool bRest = FMath::FRand() < 0.14f + 0.55f * Bad;
			BoltT = bRest ? FMath::FRandRange(0.05f, 0.25f + Bad) : FMath::FRandRange(0.035f, 0.13f);
			Bolt = bRest ? -1 : (Bolt + FMath::RandRange(1, 2)) % 3;
			for (int32 k = 0; k < 3; ++k) { if (Set.Parts.IsValidIndex(3 + k) && Set.Parts[3 + k].C) { Set.Parts[3 + k].C->SetVisibility(k == Bolt); } }
			if (Bolt >= 0 && HumT <= 0.f && Sfx) { HumT = FMath::FRandRange(0.5f, 1.3f); Sfx->Play(TEXT("hit_brucia"), GetComponentLocation() + FVector(0.f, 0.f, 800.f * S), 0.45f, FMath::FRandRange(1.5f, 2.1f), 4500.f * S + 700.f); }
		}
		Light = Bolt >= 0 ? FMath::FRandRange(0.75f, 1.25f) : 0.22f;
	}
	else if (Style == 1)
	{
		// la campana dondola, l'anima la segue (piu' larga, mai contro), i cerchi girano, l'aureola respira
		const float Was = Bell;
		Bell = FMath::Sin(T * 1.25f) * 6.5f + Bad * 1.4f * FMath::Sin(T * 7.f);
		Bell = FMath::Clamp(Bell, -7.f, 7.f);
		Turn(1, Deg(FVector::XAxisVector, Bell));
		Turn(2, Deg(FVector::XAxisVector, Bell * 1.35f));
		Turn(3, Deg(FVector::ZAxisVector, FMath::Fmod(T * 13.f, 360.f)) * Deg(FVector::XAxisVector, 3.f));
		Turn(4, Deg(FVector::ZAxisVector, FMath::Fmod(T * -9.f, 360.f)) * Deg(FVector::XAxisVector, 4.f));
		if (Was < 6.f && Bell >= 6.f && HumT <= 0.f && Sfx) { HumT = 9.f; Sfx->Play(TEXT("bell"), GetComponentLocation() + FVector(0.f, 0.f, 600.f * S), 0.35f, 0.62f - 0.12f * Bad, 6000.f * S + 800.f); }
		Light = 0.85f + 0.15f * FMath::Sin(T * 1.9f) + 0.1f * FMath::Sin(T * 5.3f);
	}
	else
	{
		// il favo respira: piu' in fretta quando e' ferito
		Bell += Dt * (1.15f + 1.6f * Bad);
		Turn(1, FQuat::Identity, 1.0121f + 0.012f * FMath::Sin(Bell) + 0.0008f * FMath::Sin(Bell * 3.1f));
		if (HumT <= 0.f && Sfx) { HumT = FMath::FRandRange(4.f, 9.f); Sfx->Play(TEXT("spider_chitter"), GetComponentLocation() + FVector(0.f, 0.f, 500.f * S), 0.3f, FMath::FRandRange(0.55f, 0.75f), 4000.f * S + 700.f); }
		Light = 0.8f + 0.2f * FMath::Sin(Bell);
	}
	if (Lamp.IsValid()) { Lamp->SetIntensity((Style == 0 ? 95.f : 60.f) * Light * (1.f - 0.6f * Bad) * S); }
}

// ----------------------------------------------------------------------
// La pelle dello scudo
// ----------------------------------------------------------------------
FLinearColor UEyeShieldSkin::Color(int32 InStyle)
{
	return InStyle == 1 ? FLinearColor(1.f, 0.72f, 0.35f) : (InStyle == 2 ? FLinearColor(0.35f, 0.9f, 0.1f) : (InStyle == 0 ? FLinearColor(1.f, 0.42f, 0.14f) : FLinearColor(0.3f, 0.6f, 1.f)));
}

UEyeShieldSkin* UEyeShieldSkin::Of(const USceneComponent* InDome)
{
	if (InDome) { for (USceneComponent* C : InDome->GetAttachChildren()) { if (UEyeShieldSkin* K = Cast<UEyeShieldSkin>(C)) { return K; } } }
	return nullptr;
}

UEyeShieldSkin* UEyeShieldSkin::Wear(UEyeMesh* InDome, double InR, double InH, float InSquare, float U, float V, float InBig)
{
	UEyeShieldSkin* K = NewObject<UEyeShieldSkin>(InDome->GetOwner());
	K->Dome = InDome;
	K->R = InR; K->H = InH; K->Square = InSquare; K->UMax = U; K->VMax = V; K->Big = InBig;
	K->SetupAttachment(InDome);
	K->RegisterComponent();
	return K;
}

void UEyeShieldSkin::SetStyle(int32 InStyle)
{
	if (!Dome.IsValid() || Style == InStyle) { return; }
	Style = InStyle;
	const bool bMine = Style >= 0 && Style <= 2;
	// i predoni e chi non ha fazione tengono la cupola di prima, azzurra
	Skin = UMaterialInstanceDynamic::Create(EyeAssets::Material(bMine ? *FString::Printf(TEXT("M_Scudo%c"), TEXT("ROV")[Style]) : TEXT("M_Scudo")), GetOwner());
	Dome->SetMaterial(0, Skin);
	if (Skin && bMine)
	{
		Skin->SetVectorParameterValue(TEXT("Mis UV"), FLinearColor(UMax, VMax, 0.f, 0.f));
		Skin->SetVectorParameterValue(TEXT("Misure"), FLinearColor(R * 0.01, Big, (R + H) * 0.008, 0.f));   // (lungo la pelle: circa otto decimi di raggio + altezza)
	}
	else if (Skin) { Skin->SetVectorParameterValue(TEXT("Colore"), FLinearColor(0.3f, 0.45f, 0.8f)); }
	if (Fly.IsValid()) { Fly->DestroyComponent(); }
	Fly = nullptr;
	Wings = nullptr;
	SwapT = 0.f;
	if (Style != 1 && Style != 2) { return; }
	Wings = UMaterialInstanceDynamic::Create(EyeAssets::Material(Style == 1 ? TEXT("M_ScudoAureole") : TEXT("M_ScudoSciame")), GetOwner());
	UStaticMesh* SM = EyeAssets::CloseBody(Style == 1 ? TEXT("SCU_O_Lontano") : TEXT("SCU_V_Lontano"));
	if (!Wings || !SM) { UE_LOG(LogTemp, Warning, TEXT("EyeScudi: mancano i pezzi volanti dello stile %d"), Style); return; }
	// (lo sciame della citta' e' piu' fitto di un ingrandimento: insetti grossi la meta' di quanto crescerebbero)
	Wings->SetVectorParameterValue(TEXT("Misure"), FLinearColor(R * 0.01, Style == 2 ? FMath::Sqrt(Big) : Big, H * 0.01, Square));
	Wings->SetScalarParameterValue(TEXT("Su"), Up);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(GetOwner());
	C->SetupAttachment(this);
	C->SetStaticMesh(SM);
	C->SetMaterial(0, Wings);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetVisibleInRayTracing(false);
	C->bAffectDynamicIndirectLighting = false;
	C->bNeverDistanceCull = true;
	C->SetBoundsScale(1.25f * FMath::Max(R / 2000.0, H / 1500.0));   // il modello e' su una cupola di venti metri: la scheda video lo porta alla misura vera
	C->SetVisibility(false);
	C->RegisterComponent();
	Fly = C;
	bNear = false;
}

void UEyeShieldSkin::Show(float Forza, float Sale, bool bInOn)
{
	Force = Forza;
	if (!bLive) { bLive = true; Up = bInOn ? 1.f : 0.f; }
	bOn = bInOn;
	if (!Skin) { return; }
	Skin->SetScalarParameterValue(TEXT("Forza"), Forza);
	Skin->SetScalarParameterValue(TEXT("Sale"), Sale);
}

void UEyeShieldSkin::Hit(const FVector& At)
{
	if (!Dome.IsValid()) { return; }
	const FVector L = Dome->GetComponentTransform().InverseTransformPosition(At);
	Hits[NextHit] = FVector4f(L.X, L.Y, L.Z, 0.f);
	NextHit = (NextHit + 1) % 4;
}

void UEyeShieldSkin::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Type, Fn);
	if (!Dome.IsValid() || GetAttachParent() != Dome.Get())
	{
		if (Fly.IsValid()) { Fly->DestroyComponent(); }
		DestroyComponent();
		return;
	}
	static const FName HitName[4] = { TEXT("Colpo1"), TEXT("Colpo2"), TEXT("Colpo3"), TEXT("Colpo4") };
	for (int32 k = 0; k < 4 && Skin && Style <= 2; ++k)
	{
		if (Hits[k].W > 2.f) { continue; }
		Skin->SetVectorParameterValue(HitName[k], FLinearColor(Hits[k].X, Hits[k].Y, Hits[k].Z, Hits[k].W));
		Hits[k].W += Dt;
		if (Hits[k].W > 2.f) { Skin->SetVectorParameterValue(HitName[k], FLinearColor(0.f, 0.f, 0.f, 9.f)); }
	}
	// le aureole cadono e lo sciame si disperde piu' piano della pelle
	Up = FMath::FInterpConstantTo(Up, bOn ? 1.f : 0.f, Dt, bOn ? 0.5f : 0.45f);
	UStaticMeshComponent* C = Fly.Get();
	if (!C || !Wings) { return; }
	const bool bSee = bLive && Up > 0.01f;
	if (C->GetVisibleFlag() != bSee) { C->SetVisibility(bSee); }
	if (!bSee) { return; }
	Wings->SetScalarParameterValue(TEXT("Su"), Up);
	Wings->SetScalarParameterValue(TEXT("Forza"), FMath::Clamp(Force * 1.5f, 0.15f, 1.f));
	SwapT -= Dt;
	if (SwapT > 0.f) { return; }
	SwapT = 0.4f;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->PlayerCameraManager) { return; }
	// da vicino il modello pieno, da lontano quello semplice
	const FVector L = Dome->GetComponentTransform().InverseTransformPosition(PC->PlayerCameraManager->GetCameraLocation());
	const double Q = FMath::Pow(FMath::Pow(L.Size2D() / R, 3.0) + FMath::Pow(FMath::Max(0.0, L.Z) / H, 3.0), 1.0 / 3.0), Gap = FMath::Abs(Q - 1.0) * FMath::Min(R, H);
	const bool bWant = Gap < (bNear ? 5500.0 : 4500.0) * FMath::Sqrt(Big);
	if (bWant == bNear) { return; }
	bNear = bWant;
	const TCHAR* Name = Style == 1 ? (bNear ? TEXT("SCU_O") : TEXT("SCU_O_Lontano")) : (bNear ? TEXT("SCU_V") : TEXT("SCU_V_Lontano"));
	if (UStaticMesh* SM = EyeAssets::CloseBody(Name)) { C->SetStaticMesh(SM); C->SetMaterial(0, Wings); }
}
