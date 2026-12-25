// EYE IN THE SKY - (Claude di Manu) i corpi fatti in Blender: vedi EyeBodies.h.
#include "Terra/EyeBodies.h"

#include "Core/EyeAssets.h"
#include "Terra/EyeMotion.h"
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
	// (Claude di Manu) -EyeVeri: la prova dei modelli lisci con le texture vere (Tools/materiale_vero.py)
	static const bool bTrue = FParse::Param(FCommandLine::Get(), TEXT("EyeVeri"));
	UStaticMesh* Mesh = bTrue ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Lisci/SM_%s.SM_%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	const bool bSmooth = Mesh != nullptr;
	if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name)); }
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("EyeBodies: manca SM_%s"), Name);
		Ids.Add(Key, -1);
		return -1;
	}
	UMaterialInterface* Mat = EyeAssets::Material(bSmooth ? TEXT("M_CorpoVero") : TEXT("M_Corpo"));
	const int32 Id = Groups.Num() / NumLod;
	const int32 Lods = FMath::Max(1, Mesh->GetNumLODs());
	if (static const bool bProbe = FParse::Param(FCommandLine::Get(), TEXT("EyeLodColori")); bProbe && Mesh->GetRenderData())
	{
		for (int32 l = 0; l < Lods; ++l)
		{
			const FStaticMeshLODResources& R = Mesh->GetRenderData()->LODResources[l];
			const FColorVertexBuffer& Cb = R.VertexBuffers.ColorVertexBuffer;
			FVector3f Sum(0.f); const int32 Nv = Cb.GetNumVertices();
			for (int32 v = 0; v < Nv; ++v) { const FColor K = Cb.VertexColor(v); Sum += FVector3f(K.R, K.G, K.B); }
			Sum /= FMath::Max(1, Nv);
			UE_LOG(LogTemp, Display, TEXT("EyeLodColori %s L%d vertici %d colori %d uv %d medio %.0f %.0f %.0f"), Name, l, R.GetNumVertices(), Nv, (int32)R.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords(), Sum.X, Sum.Y, Sum.Z);
		}
	}
	for (int32 l = 0; l < NumLod; ++l)
	{
		UEyeBodyISM* C = NewObject<UEyeBodyISM>(GetOwner(), NAME_None, RF_Transient);
		C->SetupAttachment(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->bUseDefaultCollision = false;
		C->SetCastShadow(l < ShadowLods);
		C->NumCustomDataFloats = NumData;
		C->SetStaticMesh(Mesh);   // (Claude di Manu) ogni livello e' la sua grana di cubetti (2,5 - 5 - 10 - 20 cm)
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
	void Stand(const FTransform& Root, const FStance& S, float Big, FPose& O)
	{
		using namespace EyeMotion;
		const float Mv = Ease(S.Speed / 90.f), Run = Unit((S.Speed - 180.f) / 240.f), Still = 1.f - Mv;
		const float Kneel = S.Cr * Still, Creep = S.Cr * Mv;
		// quanto dura l'appoggio in un giro: camminando un piede e' sempre a terra, correndo c'e' il volo
		const float Duty = FMath::Lerp(0.60f, 0.38f, Run);
		const float R = FMath::Min(Duty * Cycle(S.Speed) * 0.5f, 50.f) * Mv;
		const float Mid = S.Phase - PI * Duty;   // 0 = la gamba sinistra e' dritta sotto il corpo
		O.Swing = FMath::Cos(S.Phase) * Mv;
		O.Run = Run;
		// il bacino: camminando sale quando una gamba e' dritta, correndo ci affonda; il peso va sul piede che regge
		const float Breath = FMath::Sin(S.Clock * 1.7f), Weight = FMath::Sin(S.Clock * 0.33f) * Still * (1.f - S.Limp) * (1.f - S.Cr);
		FVector At(0.f, 0.f, Bacino);
		At.Z += (FMath::Cos(2.f * Mid) * FMath::Lerp(2.f, -4.2f, Run) - FMath::Lerp(3.f, 5.5f, Run)) * Mv;
		At.Z -= Kneel * 41.f + Creep * 17.f + FMath::Abs(Weight) * 1.2f + (0.5f + Breath * 0.35f) * Still + S.Flinch * 5.f;
		At.Y += -FMath::Cos(Mid) * 2.4f * Mv * (1.f - 0.6f * Run) + Weight * 3.4f;
		At.X -= S.Flinch * 4.f;
		O.Lean = S.Lean + Mv * 2.f + Run * 9.f + Creep * 14.f + Kneel * 8.f;
		const float Turn = O.Swing * FMath::Lerp(5.f, 8.f, Run);
		const FQuat QP = FRotator(-O.Lean * 0.42f, Turn, S.Side * 0.5f - FMath::Cos(Mid) * 1.6f * Mv).Quaternion();
		const FTransform Whole = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Big)) * Root;
		const FTransform Pel(QP, At);
		O.Pelvis = Pel * Whole;
		// il petto gira al contrario delle anche; il respiro; il colpo lo butta indietro
		O.Yaw = -Turn * 0.9f;
		O.Chest = FTransform(FRotator(-O.Lean * 0.58f + Breath * 0.9f * Still + S.Flinch * 15.f, O.Yaw - Turn, S.Side * 0.5f + FMath::Cos(Mid) * 1.8f * Mv - Weight * 1.6f).Quaternion()) * O.Pelvis;
		O.Lean -= S.Flinch * 10.f;
		for (int32 k = 0; k < 2; ++k)
		{
			const float s = k == 0 ? -1.f : 1.f;
			float U = S.Phase / (2.f * PI) + (k == 0 ? 0.f : 0.5f);
			U -= FMath::FloorToFloat(U);
			float Reach, Up, Heel;
			if (U < Duty) { const float t = U / Duty; Reach = 1.f - 2.f * t; Up = 0.f; Heel = Ease((t - 0.6f) / 0.4f); }
			else { const float t = (U - Duty) / (1.f - Duty); Reach = 2.f * Ease(t) - 1.f; Up = FMath::Square(FMath::Sin(PI * FMath::Pow(t, 0.8f))); Heel = 1.f - Ease(t * 1.8f); }
			// dove va la suola: il passo; da fermo un piede un po' avanti; in ginocchio; caduto
			FVector To(Anca.X + (k == 0 ? 8.f : -8.f) * Still + S.Dir.X * R * Reach, s * FMath::Lerp(11.f, 6.5f, Mv) + S.Dir.Y * R * Reach * 0.7f, (Up * FMath::Lerp(9.f, 27.f, Run) + Heel * FMath::Lerp(6.f, 11.f, Run)) * Mv);
			To = FMath::Lerp(To, k == 0 ? FVector(-45.f, -11.f, 9.f) : FVector(34.f, 13.f, 0.f), Kneel);
			To = FMath::Lerp(To, k == 0 ? FVector(12.f, -17.f, 9.f) : FVector(-9.f, 21.f, 2.f), S.Limp);
			const FVector Hip = At + QP.RotateVector(FVector(Anca.X, Anca.Y * s, Anca.Z));
			FVector Way = To - Hip;
			const float D = FMath::Clamp(float(Way.Size()), 20.f, LC + LS - 0.5f);
			const FVector Dn = Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
			Way = Dn * D;
			// il ginocchio guarda avanti (e un filo in fuori)
			FVector Fw = QP.RotateVector(FVector(1.f, s * 0.12f, 0.f));
			Fw = (Fw - Dn * FVector::DotProduct(Fw, Dn)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			const float Co = FMath::Clamp((LC * LC + D * D - LS * LS) / (2.f * LC * D), -1.f, 1.f), Si = FMath::Sqrt(1.f - Co * Co);
			const FVector Th = Dn * Co + Fw * Si, Knee = Hip + Th * LC, Sh = (Hip + Way - Knee).GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
			const FVector Right = FVector::CrossProduct(-Dn, Fw);
			O.Leg[k][0] = FTransform(FRotationMatrix::MakeFromYZ(Right, -Th).ToQuat(), Hip) * Whole;
			O.Leg[k][1] = FTransform(FRotationMatrix::MakeFromYZ(Right, -Sh).ToQuat(), Knee) * Whole;
		}
	}

	void Legs(UEyeBodies* B, int32 Coscia, int32 CosciaS, int32 Stinco, int32 StincoS, const FPose& P, const FEyeBodyLook& L)
	{
		B->Put(CosciaS, P.Leg[0][0], L);
		B->Put(StincoS, P.Leg[0][1], L);
		B->Put(Coscia, P.Leg[1][0], L);
		B->Put(Stinco, P.Leg[1][1], L);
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
}
