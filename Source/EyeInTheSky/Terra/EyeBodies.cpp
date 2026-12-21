// EYE IN THE SKY - (Claude di Manu) i corpi fatti in Blender: vedi EyeBodies.h.
#include "Terra/EyeBodies.h"

#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"

namespace
{
	const FTransform Hidden(FQuat::Identity, FVector(0.f, 0.f, -1.0e7f), FVector(0.001f));
	constexpr int32 NumData = 5;
}

bool UEyeBodies::Ready()
{
	if (bReady < 0)
	{
		bReady = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_R_Busto.SM_R_Busto")) ? 1 : 0;
		if (!bReady) { UE_LOG(LogTemp, Warning, TEXT("EyeBodies: mancano i modelli in /Game/Modelli (si usano i blocchi)")); }
	}
	return bReady == 1;
}

int32 UEyeBodies::Piece(const TCHAR* Name)
{
	const FName Key(Name);
	if (const int32* Found = Ids.Find(Key)) { return *Found; }
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name));
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("EyeBodies: manca SM_%s"), Name);
		Ids.Add(Key, -1);
		return -1;
	}
	UMaterialInterface* Mat = EyeAssets::Material(TEXT("M_Corpo"));
	const int32 Id = Groups.Num() / NumLod;
	const int32 Lods = FMath::Max(1, Mesh->GetNumLODs());
	for (int32 l = 0; l < NumLod; ++l)
	{
		UEyeBodyISM* C = NewObject<UEyeBodyISM>(GetOwner(), NAME_None, RF_Transient);
		C->SetupAttachment(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->bUseDefaultCollision = false;
		C->SetCastShadow(l < ShadowLods);
		C->NumCustomDataFloats = NumData;
		// Il dettaglio da vicino e' condiviso con avatar e nemici. I tre
		// livelli a distanza usano sempre le mesh cotte a complessita' ridotta.
		UStaticMesh* Close = l==0 ? EyeAssets::CloseBody(Name) : nullptr;
		C->SetStaticMesh(Close ? Close : Mesh);
		C->SetMaterial(0, Mat);
		C->SetForcedLodModel(FMath::Min(l, Lods - 1) + 1);   // 1 = il primo dettaglio
		C->SetVisibility(false);
		C->RegisterComponent();
		Comps.Add(C);
		FGroup& G = Groups.AddDefaulted_GetRef();
		G.C = C;
	}
	Ids.Add(Key, Id);
	return Id;
}

void UEyeBodies::Begin(const FVector& CamWorld)
{
	Cam = GetComponentTransform().InverseTransformPosition(CamWorld);
	Box = FBox(ForceInit);
	for (FGroup& G : Groups) { G.Used = 0; }
}

void UEyeBodies::Put(int32 Id, const FTransform& T, const FEyeBodyLook& L)
{
	if (Id < 0) { return; }
	const float D2 = FVector::DistSquared(T.GetLocation(), Cam);
	int32 l = 0;
	while (l < NumLod - 1 && D2 > FMath::Square(LodDist[l])) { ++l; }
	FGroup& G = Groups[Id * NumLod + l];
	const int32 i = G.Used++;
	if (G.Xf.Num() < G.Used)
	{
		G.Xf.Add(T);
		G.Data.AddZeroed(NumData);
		G.Sent.Add(-999.f); G.Sent.AddZeroed(NumData - 1);
	}
	else { G.Xf[i] = T; }
	float* D = &G.Data[i * NumData];
	D[0] = L.Tint.R; D[1] = L.Tint.G; D[2] = L.Tint.B; D[3] = L.Off; D[4] = L.Flash;
	Box += T.GetLocation();
}

void UEyeBodies::End()
{
	const FBox B = Box.IsValid ? Box.ExpandBy(600.f) : FBox(ForceInit);
	for (FGroup& G : Groups)
	{
		UEyeBodyISM* C = G.C;
		if (!C) { continue; }
		const int32 N = FMath::Max(G.Used, G.Prev);
		if (N == 0) { continue; }
		// i posti nuovi
		const int32 Have = C->GetInstanceCount();
		if (Have < G.Used)
		{
			TArray<FTransform> More; More.Init(Hidden, G.Used - Have);
			C->AddInstances(More, false, false, false);
		}
		for (int32 i = G.Used; i < G.Prev; ++i) { G.Xf[i] = Hidden; }
		// i dati si mandano solo se sono cambiati
		for (int32 i = 0; i < G.Used; ++i)
		{
			const float* D = &G.Data[i * NumData];
			float* S = &G.Sent[i * NumData];
			if (FMemory::Memcmp(D, S, sizeof(float) * NumData) != 0)
			{
				FMemory::Memcpy(S, D, sizeof(float) * NumData);
				C->SetCustomData(i, MakeArrayView(D, NumData), false);
			}
		}
		C->LocalBox = B;
		C->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(G.Xf.GetData(), N), false, false, true);
		if (C->IsVisible() != (G.Used > 0)) { C->SetVisibility(G.Used > 0); }
		G.Prev = G.Used;
	}
}

namespace EyeBody
{
	FTransform Pelvis(const FTransform& Root, float Walk, float Cr, float Lean, float Big)
	{
		const float Z = Bacino - Cr * 34.f + FMath::Abs(Walk) * 2.5f;
		FTransform T(FRotator(-Lean, 0.f, 0.f).Quaternion(), FVector(0.f, 0.f, Z * Big), FVector(Big));
		return T * Root;
	}

	FTransform Chest(const FTransform& Pelvis, float Walk)
	{
		return FTransform(FRotator(FMath::Abs(Walk) * 1.5f, -Walk * 5.f, Walk * 2.f).Quaternion()) * Pelvis;
	}

	FTransform Arm(UEyeBodies* B, int32 Upper, int32 Fore, const FTransform& Chest, bool bLeft, float Swing, float Elbow, float Out, const FEyeBodyLook& L)
	{
		const float S = bLeft ? -1.f : 1.f;
		const FVector Sh(Spalla.X, Spalla.Y * S, Spalla.Z);
		const FQuat QU = FRotator(Swing, 0.f, 0.f).Quaternion() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(S * Out));
		B->Put(Upper, FTransform(QU, Sh) * Chest, L);
		const FTransform F(QU * FRotator(Elbow, 0.f, 0.f).Quaternion(), Sh + QU.RotateVector(FVector(0.f, 0.f, -L1)));
		const FTransform FW = F * Chest;
		B->Put(Fore, FW, L);
		return FW;   // l'avambraccio: la mano e' a (0, 0, -31) qui
	}

	void Legs(UEyeBodies* B, int32 Coscia, int32 CosciaS, int32 Stinco, int32 StincoS, const FTransform& Pelvis, float Walk, float Cr, float Lean, const FEyeBodyLook& L)
	{
		// il bacino e' piegato in avanti di Lean: le gambe no (si aggiunge la piega al contrario)
		for (int32 s = -1; s <= 1; s += 2)
		{
			const bool bLeft = s < 0;
			const float W = (bLeft ? Walk : -Walk) * 30.f;
			// accucciato: la sinistra in ginocchio (coscia giu', stinco indietro), la destra avanti
			const float Swing = W * (1.f - Cr) + (bLeft ? -10.f : 70.f) * Cr + Lean;
			const float Knee = (-4.f - FMath::Max(0.f, -W) * 0.9f - FMath::Max(0.f, W) * 0.25f) * (1.f - Cr) + (bLeft ? -85.f : -75.f) * Cr;
			const FVector Hip(Anca.X, Anca.Y * s, Anca.Z);
			const FQuat QT = FRotator(Swing, 0.f, 0.f).Quaternion();
			const FTransform Thigh(QT, Hip);
			const FTransform Shin(FRotator(Swing + Knee, 0.f, 0.f).Quaternion(), Hip + QT.RotateVector(FVector(0.f, 0.f, -LC)));
			B->Put(bLeft ? CosciaS : Coscia, Thigh * Pelvis, L);
			B->Put(bLeft ? StincoS : Stinco, Shin * Pelvis, L);
		}
	}
}
