// EYE IN THE SKY - (Claude di Manu) IL CORPO DEL PROTAGONISTA NELLE SCENE (EyeDoll.h).
#include "Terra/EyeDoll.h"
#include "Core/EyeAssets.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	// le giunture di Tools/protagonista_blender.py (tutto)
	const FVector JPivot(0.f, 0.f, 90.f), JChest(0.f, 0.f, 96.f), JNeck(-1.3f, 0.f, 154.8f);
	const FVector JShoulder[2] = { FVector(-2.2f, -20.3f, 146.1f), FVector(-2.2f, 20.3f, 146.1f) };
	const FVector JHip[2] = { FVector(2.7f, -11.1f, 97.6f), FVector(2.7f, 11.1f, 97.6f) };
	constexpr float LUp = 27.7f, LFore = 27.f, LThigh = 46.8f, LShin = 47.f;

	/** Due ossa: dalla radice al punto, piegando verso Pole. Torna la giuntura di mezzo; End si accorcia se non ci arriva. */
	FVector Bend(const FVector& Root, FVector& End, const FVector& Pole, float A, float B)
	{
		FVector D = End - Root;
		float L = FMath::Max(1.f, (float)D.Size());
		const float Max = (A + B) * 0.995f, Min = FMath::Abs(A - B) + 2.f;
		if (L > Max || L < Min) { const float N = FMath::Clamp(L, Min, Max); End = Root + D * (N / L); D = End - Root; L = N; }
		const FVector X = D / L;
		const float Along = (A * A - B * B + L * L) / (2.f * L);
		FVector Side = Pole - X * FVector::DotProduct(Pole, X);
		if (Side.SizeSquared() < 1e-4) { Side = FVector::UpVector - X * X.Z; }
		return Root + X * Along + Side.GetSafeNormal() * FMath::Sqrt(FMath::Max(0.f, A * A - Along * Along));
	}
	/** Un osso che pende da Up verso Down (il modello va verso -Z), col davanti (+X) il piu' possibile verso Front. */
	FQuat Hang(const FVector& Up, const FVector& Down, const FVector& Front) { return FRotationMatrix::MakeFromZX((Up - Down).GetSafeNormal(), Front).ToQuat(); }
}

FEyeDollPose FEyeDollPose::Mix(const FEyeDollPose& A, const FEyeDollPose& B, float K)
{
	FEyeDollPose R;
	auto Rt = [K](const FRotator& X, const FRotator& Y) { return FQuat::Slerp(X.Quaternion(), Y.Quaternion(), K).Rotator(); };
	R.Pelvis = FMath::Lerp(A.Pelvis, B.Pelvis, K);
	R.Hips = Rt(A.Hips, B.Hips); R.Chest = Rt(A.Chest, B.Chest); R.Neck = Rt(A.Neck, B.Neck);
	for (int32 s = 0; s < 2; ++s) { R.Hand[s] = FMath::Lerp(A.Hand[s], B.Hand[s], K); R.Foot[s] = FMath::Lerp(A.Foot[s], B.Foot[s], K); R.Knee[s] = FMath::Lerp(A.Knee[s], B.Knee[s], K); }
	R.ElbowOut = FMath::Lerp(A.ElbowOut, B.ElbowOut, K);
	return R;
}

AEyeDoll::AEyeDoll()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

UStaticMeshComponent* AEyeDoll::Piece(const TCHAR* Name)
{
	UStaticMesh* M = EyeAssets::CloseBody(*FString::Printf(TEXT("KP_%s"), Name));
	if (!M) { return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(RootComponent);
	C->SetAbsolute(true, true, true);
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	Parts.Add(C);
	return C;
}

void AEyeDoll::Set(const FBone& B, const FVector& L, const FQuat& Q, bool bShow)
{
	const FTransform W(FRotator(0.f, Face, 0.f).Quaternion(), At);
	const FTransform T = FTransform(Q, L) * W;
	for (int32 i = B.First; i < B.First + B.Num; ++i)
	{
		if (!Parts.IsValidIndex(i) || !Parts[i]) { continue; }
		Parts[i]->SetWorldTransform(T);
		if (Parts[i]->IsVisible() != bShow) { Parts[i]->SetVisibility(bShow); }
	}
}

void AEyeDoll::Pose(const FEyeDollPose& P, float Sec)
{
	Want = P; From = Now; BlendSec = Sec; BlendT = 0.f;
	if (Sec <= 0.f) { Now = P; }
}

FVector AEyeDoll::HeadAt() const { return HeadP; }

void AEyeDoll::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Parts.Num())
	{
		auto Bone = [&](FBone& B, std::initializer_list<const TCHAR*> L) { B.First = Parts.Num(); for (const TCHAR* N : L) { Piece(N); } B.Num = Parts.Num() - B.First; };
		Bone(Trunk, { TEXT("Busto"), TEXT("GuscioPetto") }); Bone(Scarf, { TEXT("GuscioSchiena") });
		Bone(Skull, { TEXT("Testa"), TEXT("GuscioTesta") });
		Bone(Up[0], { TEXT("BraccioS"), TEXT("GuscioBraccioS") }); Bone(Up[1], { TEXT("Braccio"), TEXT("GuscioBraccio") });
		Bone(Fore[0], { TEXT("AvambraccioS"), TEXT("GuscioAvambraccioS") }); Bone(Fore[1], { TEXT("Avambraccio"), TEXT("GuscioAvambraccio") });
		Bone(Thigh[0], { TEXT("CosciaS"), TEXT("GuscioCosciaS") }); Bone(Thigh[1], { TEXT("Coscia"), TEXT("GuscioCoscia") });
		Bone(Shin[0], { TEXT("StincoS"), TEXT("GuscioStincoS") }); Bone(Shin[1], { TEXT("Stinco"), TEXT("GuscioStinco") });
		Bone(Rag[0], { TEXT("TeloS") }); Bone(Rag[1], { TEXT("TeloD") });
	}
	Clock += Dt;
	if (BlendT < BlendSec) { BlendT += Dt; Now = FEyeDollPose::Mix(From, Want, FMath::SmoothStep(0.f, 1.f, FMath::Clamp(BlendT / BlendSec, 0.f, 1.f))); }
	else { Now = Want; }
	Solve();
}

void AEyeDoll::Solve()
{
	const FQuat Hips = Now.Hips.Quaternion(), Chest = Hips * Now.Chest.Quaternion(), Neck = Chest * Now.Neck.Quaternion();
	const FVector Piv = JPivot + Now.Pelvis;
	auto OnChest = [&](const FVector& J) { return Piv + Chest.RotateVector(J - JPivot); };
	Set(Trunk, OnChest(JChest), Chest); Set(Scarf, OnChest(JChest), Chest, bHead);   // la schiena ha la sciarpa: coi tuoi occhi starebbe davanti alla faccia
	const FVector Nk = OnChest(JNeck);
	Set(Skull, Nk, Neck, bHead);
	HeadP = ToWorld(Nk + Neck.RotateVector(FVector(8.f, 0.f, 11.f)));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sd = s ? 1.f : -1.f;
		Set(Rag[s], OnChest(FVector(0.f, 0.f, 96.f)), Chest, bHead);   // coi tuoi occhi lo scialle starebbe davanti alla faccia
		// il braccio
		const FVector Sh = OnChest(JShoulder[s]);
		FVector Wr = Now.Hand[s];
		const FVector Pole = Chest.RotateVector(FVector(-0.7f, Sd * Now.ElbowOut, -0.45f));
		const FVector El = Bend(Sh, Wr, Pole, LUp, LFore);
		const bool bHas = s ? bArmR : bArmL;
		Set(Up[s], Sh, Hang(Sh, El, Chest.GetAxisX()), s ? bArmR : true);
		Set(Fore[s], El, Hang(El, Wr, Chest.GetAxisX()), bHas);
		Wrist[s] = ToWorld(Wr);
		// la gamba
		const FVector Hp = Piv + Hips.RotateVector(JHip[s] - JPivot);
		FVector An = Now.Foot[s];
		const FVector Kn = Bend(Hp, An, Now.Knee[s], LThigh, LShin);
		const FVector Fwd = Now.Knee[s].GetSafeNormal();
		Set(Thigh[s], Hp, Hang(Hp, Kn, Fwd));
		Set(Shin[s], Kn, Hang(Kn, An, Fwd));
	}
}

FEyeDollPose AEyeDoll::Slumped()
{
	// Tools/protagonista_blender.py: RELITTO
	FEyeDollPose P;
	P.Pelvis = FVector(0.f, 0.f, -82.f);
	P.Chest = FRotator(-16.f, 5.f, 0.f); P.Neck = FRotator(-40.f, 12.f, 10.f);
	P.Hand[0] = FVector(6.f, -34.f, 10.f); P.Hand[1] = FVector(16.f, 32.f, 8.f);
	P.Foot[0] = FVector(88.f, -26.f, 6.f); P.Foot[1] = FVector(44.f, 24.f, 5.f);
	P.Knee[0] = FVector(0.2f, -0.3f, 1.f); P.Knee[1] = FVector(0.3f, 0.35f, 1.f);
	return P;
}

FEyeDollPose AEyeDoll::Limp(float Phase, float Speed, float Lame, FVector& Cane) const
{
	// Phase: un giro e' un passo intero (stampella e gamba sinistra insieme, poi la destra). Lame: 1 zoppica forte, 0 cammina
	const float K = FMath::Frac(Phase), W = FMath::Clamp(Speed, 0.f, 1.f), St = FMath::Lerp(26.f, 20.f, Lame) * W;
	auto Leg = [&](float U, FVector& F, float Side, float Lift)
	{
		U = FMath::Frac(U);
		const float Plant = 0.62f;
		if (U < Plant) { F = FVector(FMath::Lerp(St, -St, U / Plant), Side * 11.f, 4.f); }
		else { const float V = (U - Plant) / (1.f - Plant); F = FVector(FMath::Lerp(-St, St, FMath::SmoothStep(0.f, 1.f, V)), Side * 11.f, 4.f + FMath::Sin(V * PI) * Lift * W); }
	};
	FEyeDollPose P;
	Leg(K, P.Foot[0], -1.f, FMath::Lerp(11.f, 4.f, Lame));   // la sinistra e' quella rotta: striscia
	Leg(K + 0.5f, P.Foot[1], 1.f, 12.f);
	const float Bear = 0.5f + 0.5f * FMath::Cos((K - 0.18f) * 2.f * PI);   // quando il peso e' sulla gamba rotta
	P.Pelvis = FVector(3.f * W, 5.f * Lame * (Bear * 2.f - 1.f) * W + 3.f * Lame, -3.f - 6.f * Lame * Bear * W - 2.f * FMath::Abs(FMath::Sin(K * 2.f * PI)) * W + FMath::Sin(Clock * 1.6f) * 0.5f);
	P.Hips = FRotator(0.f, 5.f * FMath::Sin(K * 2.f * PI) * W, 5.f * Lame * Bear * W);
	P.Chest = FRotator(-7.f - 9.f * Lame - 4.f * Lame * Bear * W + FMath::Sin(Clock * 1.6f) * 0.8f, -6.f * FMath::Sin(K * 2.f * PI) * W, 4.f * Lame - 6.f * Lame * Bear * W);
	P.Neck = FRotator(8.f + 7.f * Lame, 0.f, -2.f * Lame);
	// la stampella va avanti insieme alla gamba rotta e resta piantata finche' ci si passa sopra
	{
		const float U = FMath::Frac(K + 0.04f), Pl = 0.60f;
		const float X = U < Pl ? FMath::Lerp(St + 8.f, -St + 6.f, U / Pl) : FMath::Lerp(-St + 6.f, St + 8.f, FMath::SmoothStep(0.f, 1.f, (U - Pl) / (1.f - Pl)));
		const float Z = U < Pl ? 0.f : FMath::Sin((U - Pl) / (1.f - Pl) * PI) * 12.f * W;
		Cane = FVector(X + 6.f, 33.f, Z);
		P.Hand[1] = FVector(X * 0.45f + 10.f, 29.f, 82.f + Z * 0.8f - 3.f * Bear * Lame * W);
	}
	// la sinistra (se c'e') dondola larga, per l'equilibrio
	P.Hand[0] = FVector(6.f + 13.f * FMath::Sin(K * 2.f * PI) * W, -30.f - 8.f * Lame, 88.f + 8.f * Lame);
	return P;
}
