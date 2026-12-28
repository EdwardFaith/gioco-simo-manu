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
	const bool bFlower = Key==TEXT("DaisyBandit");
    UStaticMesh* Mesh = bFlower ? EyeAssets::Shape(TEXT("Sphere")) : LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name));
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("EyeBodies: manca SM_%s"), Name);
		Ids.Add(Key, -1);
		return -1;
	}
	UMaterialInterface* Mat = Mesh->GetMaterial(0);   // (Claude di Manu) quello del modello: M_CorpoVero (Tools/materiale_vero.py)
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
		TornOf.Add(INDEX_NONE);
		MakeGroup(Groups.AddDefaulted_GetRef(),Mesh,l,bFlower ? EyeAssets::Material(TEXT("M_TerraParticle")) : Mat,NumData);
        if (bFlower) Groups.Last().C->ComponentTags.Add(TEXT("EyeDaisy"));
	}
	Ids.Add(Key, Id);
	return Id;
}

void UEyeBodies::MakeGroup(FGroup& G, UStaticMesh* Mesh, int32 l, UMaterialInterface* Mat, int32 Num)
{
	const int32 Lods = FMath::Max(1, Mesh->GetNumLODs());
	{
		UEyeBodyISM* C = NewObject<UEyeBodyISM>(GetOwner(), NAME_None, RF_Transient);
		C->SetupAttachment(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->bUseDefaultCollision = false;
		C->SetCastShadow(l < ShadowLods);
		C->SetVisibleInRayTracing(l == 0);   // (Claude di Manu) fuori dai raggi della luce
		C->NumCustomDataFloats = Num;
		C->SetStaticMesh(Mesh);   // (Claude di Manu) ogni livello e' il suo dettaglio
		C->SetMaterial(0, Mat);
		C->SetForcedLodModel(FMath::Min(l, Lods - 1) + 1);   // 1 = il primo dettaglio
		C->SetVisibility(false);
		C->RegisterComponent();
		Comps.Add(C);
		G.C = C;
		G.Num = Num;
	}
}

void UEyeBodies::Begin(const FVector& CamWorld)
{
	Cam = GetComponentTransform().InverseTransformPosition(CamWorld);
	Box = FBox(ForceInit);
	for (FGroup& G : Groups) { G.Used = 0; }
	for (FGroup& G : Torn) { G.Used = 0; }
}

void UEyeBodies::Put(int32 Id, const FTransform& T, const FEyeBodyLook& L)
{
	if (Id < 0) { return; }
	const float D2 = FVector::DistSquared(T.GetLocation(), Cam);
	int32 l = 0;
	while (l < NumLod - 1 && D2 > FMath::Square(LodDist[l])) { ++l; }
	// Single batched flower mesh group. Fixed number of wound ordinals at every LOD.
    FGroup& Batch=Groups[Id*NumLod+l];
    if (Batch.C && Batch.C->ComponentHasTag(TEXT("EyeDaisy")))
    {
        if (Wounds) { FVector4f Holes[PieceHoles]; Pierce(Id,T,Holes); }
        auto Part=[&](FVector Pos,FVector Scale,float Angle,FLinearColor Color)
        {
            FEyeBodyLook Pixel;
            Pixel.Tint=Color*(1.f-L.Off);
            Add(Batch,FTransform(FRotator(0,0,Angle),Pos,Scale)*T,Pixel,nullptr);
        };
        Part(FVector(0,0,6),FVector(0.20,0.18,0.25),0,FLinearColor(0.005f,0.007f,0.011f));
        const int Count=D2<2500.f*2500.f ? 12 : (D2<5100.f*5100.f ? 7 : 0);
        const FLinearColor Cream(0.92f,0.87f,0.72f);
        if (!Count) Part(FVector(8,0,8),FVector(0.05,0.32,0.32),0,Cream);
        for (int j=0;j<Count;++j)
        {
            const float Angle=360.f*j/Count;
            Part(FVector(8,0,8)+FRotator(0,0,Angle).RotateVector(FVector(0,0,11)),FVector(0.024,Count==12?0.065:0.1,0.156),Angle,Cream);
        }
        Part(FVector(11,0,8),FVector(0.066,0.135,0.135),0,FLinearColor(1.f,0.48f,0.02f));
        return;
    }
    if (Wounds)
    {
        FVector4f H[PieceHoles];
		if (Pierce(Id, T, H) > 0)
		{
			// un pezzo ferito si disegna nel gruppo coi buchi; quelli sani restano dove sono sempre stati
			int32& Of = TornOf[Id * NumLod + l];
			if (Of == INDEX_NONE)
			{
				UStaticMesh* Mesh = Groups[Id * NumLod + l].C ? Groups[Id * NumLod + l].C->GetStaticMesh() : nullptr;
				// (Claude di Simo) i corpi nuovi hanno M_CorpoRicco: feriti restano di quel materiale
				const bool bRich = Mesh && Mesh->GetMaterial(0) && Mesh->GetMaterial(0)->GetFName() == TEXT("M_CorpoRicco");
				UMaterialInterface* Mat = EyeAssets::Material(bRich ? TEXT("M_CorpoRiccoRotto") : TEXT("M_CorpoRotto"));
				if (Mat && Mesh) { Of = Torn.Num(); MakeGroup(Torn.AddDefaulted_GetRef(), Mesh, l, Mat, NumData + PieceHoles * 4); }
			}
			if (Of != INDEX_NONE) { Add(Torn[Of], T, L, H); return; }
		}
	}
	Add(Groups[Id * NumLod + l], T, L, nullptr);
}

void UEyeBodies::BeginBody(TArray<FEyeWound>* InWounds, const FTransform& Root)
{
	Wounds = InWounds && InWounds->Num() > 0 ? InWounds : nullptr;
	Ord = 0;
	if (!Wounds) { return; }
	for (int32 w = 0; w < Wounds->Num() && w < 8; ++w) { WoundAt[w] = Root.TransformPosition(FVector((*Wounds)[w].P)); WoundNear[w] = FNear(); }
}

void UEyeBodies::EndBody()
{
	if (!Wounds) { return; }
	for (int32 w = 0; w < Wounds->Num() && w < 8; ++w)
	{
		FEyeWound& W = (*Wounds)[w];
		if (!W.bNew || W.R <= 0.f) { continue; }
		W.bNew = false;
		if (W.N == 0 && WoundNear[w].D < 1e8f) { W.B[W.N++] = WoundNear[w].B; }   // non toccava niente: il pezzo piu' vicino
	}
	Wounds = nullptr;
}

int32 UEyeBodies::Pierce(int32 Id, const FTransform& T, FVector4f* Out)
{
	const int32 Me = Ord++;
	int32 N = 0;
	const UStaticMesh* Mesh = nullptr;
	FBox Bx(ForceInit);
	const float Sc = FMath::Max((float)T.GetScale3D().GetAbsMax(), 0.001f);
	for (int32 w = 0; w < Wounds->Num() && w < 8; ++w)
	{
		FEyeWound& W = (*Wounds)[w];
		if (W.R <= 0.f) { continue; }
		if (!Mesh)
		{
			Mesh = Groups[Id * NumLod].C ? Groups[Id * NumLod].C->GetStaticMesh() : nullptr;
			if (!Mesh) { return 0; }
			Bx = Mesh->GetBoundingBox();
		}
		const float Big = (float)Bx.GetSize().GetMax();
		if (W.bNew)
		{
			// dove tocca questo pezzo (come EyeCarve::Hit: appena dentro la scatola del modello)
			const FVector Raw = T.InverseTransformPosition(WoundAt[w]);
			const float D = FMath::Sqrt((float)Bx.ComputeSquaredDistanceToPoint(Raw)) * Sc;
			const FVector Mid = Bx.GetCenter();
			FEyeWound::FBind B;
			B.Ord = (int16)Me; B.Id = (int16)Id; B.L = FVector3f(Mid + (Bx.GetClosestPointTo(Raw) - Mid) * 0.9f);
			if (D < W.R * 0.6f && W.N < FEyeWound::MaxBinds) { W.B[W.N++] = B; }
			else if (D < WoundNear[w].D) { WoundNear[w].D = D; WoundNear[w].B = B; }
		}
		for (int32 b = 0; b < W.N && N < PieceHoles; ++b)
		{
			if (W.B[b].Ord == Me && W.B[b].Id == Id) { Out[N++] = FVector4f(W.B[b].L, FMath::Clamp(W.R / Sc, Big * 0.03f, FMath::Max(3.f, Big * 0.4f))); }
		}
	}
	for (int32 k = N; k < PieceHoles; ++k) { Out[k] = FVector4f(0.f, 0.f, 0.f, 0.f); }
	return N;
}

void UEyeBodies::Add(FGroup& G, const FTransform& T, const FEyeBodyLook& L, const FVector4f* Holes)
{
	const int32 ND = G.Num;
	const int32 i = G.Used++;
	if (G.Xf.Num() < G.Used)
	{
		G.Xf.Add(T);
		G.Data.AddZeroed(ND);
		G.Sent.Add(-999.f); G.Sent.AddZeroed(ND - 1);
	}
	else { G.Xf[i] = T; }
	float* D = &G.Data[i * ND];
	if (Holes) { FMemory::Memcpy(D + NumData, Holes, sizeof(FVector4f) * PieceHoles); }
	D[0] = L.Tint.R; D[1] = L.Tint.G; D[2] = L.Tint.B; D[3] = L.Off; D[4] = L.Flash;
	Box += T.GetLocation();
}

void UEyeBodies::End()
{
	const FBox B = Box.IsValid ? Box.ExpandBy(600.f) : FBox(ForceInit);
	for (int32 g = 0; g < Groups.Num() + Torn.Num(); ++g)
	{
		FGroup& G = g < Groups.Num() ? Groups[g] : Torn[g - Groups.Num()];
		const int32 ND = G.Num;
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
			const float* D = &G.Data[i * ND];
			float* S = &G.Sent[i * ND];
			if (FMemory::Memcmp(D, S, sizeof(float) * ND) != 0)
			{
				FMemory::Memcpy(S, D, sizeof(float) * ND);
				C->SetCustomData(i, MakeArrayView(D, ND), false);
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
		const float Bad = S.Hurt * Mv * FMath::Max(0.f, -FMath::Cos(Mid));   // (Claude di Simo) il peso sulla gamba ferita: ci si cade sopra
		const float Ready = S.Guard * (1.f - S.Cr) * (1.f - 0.5f * Mv);
		// il bacino: camminando sale quando una gamba e' dritta, correndo ci affonda; il peso va sul piede che regge
		const float Breath = FMath::Sin(S.Clock * 1.7f), Weight = FMath::Sin(S.Clock * 0.33f) * Still * (1.f - S.Limp) * (1.f - S.Cr);
		FVector At(0.f, 0.f, Bacino);
		At.Z += (FMath::Cos(2.f * Mid) * FMath::Lerp(2.f, -4.2f, Run) - FMath::Lerp(3.f, 5.5f, Run)) * Mv;
		At.Z -= Kneel * 41.f + Creep * 17.f + FMath::Abs(Weight) * 1.2f + (0.5f + Breath * 0.35f) * Still + S.Flinch * 5.f + Bad * 7.f + S.Hurt * 2.f + Ready * 6.5f + S.Turn * Still * 1.5f;
		At.Y += -FMath::Cos(Mid) * 2.4f * Mv * (1.f - 0.6f * Run) + Weight * 3.4f;
		At.X -= S.Flinch * 4.f;
		O.Lean = S.Lean + Mv * 2.f + Run * 9.f + Creep * 14.f + Kneel * 8.f + Ready * 6.f + S.Hurt * 7.f + Bad * 6.f;
		const float Turn = O.Swing * FMath::Lerp(5.f, 8.f, Run);
		const FQuat QP = FRotator(-O.Lean * 0.42f, Turn + Ready * Still * 14.f, S.Side * 0.5f - FMath::Cos(Mid) * 1.6f * Mv + Bad * 7.f).Quaternion();
		const FTransform Whole = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(Big)) * Root;
		const FTransform Pel(QP, At);
		O.Pelvis = Pel * Whole;
		// il petto gira al contrario delle anche; il respiro; il colpo lo butta indietro
		O.Yaw = -Turn * 0.9f;   // (la guardia gira le anche, non le spalle)
		O.Chest = FTransform(FRotator(-O.Lean * 0.58f + Breath * 0.9f * Still + S.Flinch * 15.f, O.Yaw - Turn - Ready * Still * 14.f, S.Side * 0.5f + FMath::Cos(Mid) * 1.8f * Mv - Weight * 1.6f).Quaternion()) * O.Pelvis;
		O.Lean -= S.Flinch * 10.f;
		for (int32 k = 0; k < 2; ++k)
		{
			const float s = k == 0 ? -1.f : 1.f;
			float U = S.Phase / (2.f * PI) + (k == 0 ? 0.f : 0.5f);
			U -= FMath::FloorToFloat(U);
			float Reach, Up, Heel;
			if (U < Duty) { const float t = U / Duty; Reach = 1.f - 2.f * t; Up = 0.f; Heel = Ease((t - 0.6f) / 0.4f); }
			else { const float t = (U - Duty) / (1.f - Duty); Reach = 2.f * Ease(t) - 1.f; Up = FMath::Square(FMath::Sin(PI * FMath::Pow(t, 0.8f))); Heel = 1.f - Ease(t * 1.8f); }
			if (k == 1) { Reach *= 1.f - 0.45f * S.Hurt; Up *= 1.f - 0.6f * S.Hurt; }   // la gamba ferita fa mezzo passo e striscia
			const float Mark = S.Turn * Still * Up * 8.f;   // girandosi da fermo i piedi si rialzano uno alla volta
			// dove va la suola: il passo; da fermo un piede un po' avanti; in ginocchio; caduto
			FVector To(Anca.X + (k == 0 ? 8.f : -8.f) * (1.f + 0.9f * Ready) * Still + S.Dir.X * R * Reach, s * FMath::Lerp(11.f, 6.5f, Mv) + S.Dir.Y * R * Reach * 0.7f, (Up * FMath::Lerp(9.f, 27.f, Run) + Heel * FMath::Lerp(6.f, 11.f, Run)) * Mv + Mark);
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

	void Bend(const FVector& Shoulder, const FVector& Hand, const FVector& Pole, float A, float B, FQuat& Up, FQuat& Fore)
	{
		const FVector Way = Hand - Shoulder;
		const float D = FMath::Clamp(float(Way.Size()), FMath::Abs(A - B) + 1.f, A + B - 0.3f);
		const FVector Dn = Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
		const FVector Out = (Pole - Dn * FVector::DotProduct(Pole, Dn)).GetSafeNormal(UE_SMALL_NUMBER, -FVector::ForwardVector);
		const float Co = FMath::Clamp((A * A + D * D - B * B) / (2.f * A * D), -1.f, 1.f);
		const FVector U = Dn * Co + Out * FMath::Sqrt(1.f - Co * Co), F = (Dn * D - U * A).GetSafeNormal(UE_SMALL_NUMBER, Dn);
		const FVector Right = FVector::CrossProduct(-U, F).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
		Up = FRotationMatrix::MakeFromYZ(Right, -U).ToQuat();
		Fore = FRotationMatrix::MakeFromYZ(Right, -F).ToQuat();
	}

	FTransform Reach(UEyeBodies* B, int32 Upper, int32 Fore, const FTransform& Chest, bool bLeft, const FVector& Hand, const FEyeBodyLook& L)
	{
		const float S = bLeft ? -1.f : 1.f;
		const FVector Sh(Spalla.X, Spalla.Y * S, Spalla.Z);
		FQuat QU, QF;
		Bend(Sh, Hand, FVector(-0.45f, S * 0.7f, -0.6f), L1, 31.f, QU, QF);
		B->Put(Upper, FTransform(QU, Sh) * Chest, L);
		const FTransform FW = FTransform(QF, Sh + QU.RotateVector(FVector(0.f, 0.f, -L1))) * Chest;
		B->Put(Fore, FW, L);
		return FW;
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
