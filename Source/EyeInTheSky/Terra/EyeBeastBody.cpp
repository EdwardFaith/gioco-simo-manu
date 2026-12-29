// EYE IN THE SKY - (Claude di Simo) IL CORPO DEI MOSTRI GIGANTI: i cubetti, le pose, i colpi, i pezzi che si staccano. Vedi EyeBeast.h.
#include "Terra/EyeBeast.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	struct FModel { TMap<FIntVector, UEyeBlockMesh::FCell> Cells; FVector Eye = FVector::ZeroVector; float EyeR = 0.f; int32 Eyes = 0; };
	struct FBody { float Grain = 0.f; TMap<FString, FModel> Models; bool bRead = false; };

	/** Il file di cubetti di un mostro, letto una volta sola (formato in Tools/colossi_blender.py). */
	FBody& BodyOf(uint8 K)
	{
		static FBody All[AEyeBeast::NumKinds];
		static const TCHAR* File[AEyeBeast::NumKinds] = { TEXT("M1"), TEXT("M4"), TEXT("M6"), TEXT("M9"), TEXT("M7"), TEXT("M5"), TEXT("M2"), TEXT("M0"), TEXT("M3"), TEXT("M8"), TEXT("M10"), TEXT("M11"), TEXT("M12"), TEXT("M13"), TEXT("M14") };
		FBody& B = All[K];
		if (B.bRead) { return B; }
		B.bRead = true;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Colossi") / (FString(File[K]) + TEXT(".col"));
		TArray<uint8> D;
		if (!FFileHelper::LoadFileToArray(D, *Path) || D.Num() < 12 || FMemory::Memcmp(D.GetData(), "COL1", 4) != 0)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeBeast: manca il corpo %s"), *Path);
			return B;
		}
		int32 At = 4;
		auto Take = [&](void* To, int32 N) { if (At + N > D.Num()) { FMemory::Memzero(To, N); At = D.Num(); return; } FMemory::Memcpy(To, D.GetData() + At, N); At += N; };
		int32 Num = 0;
		Take(&B.Grain, 4);
		Take(&Num, 4);
		for (int32 m = 0; m < Num && m < 64 && At < D.Num(); ++m)
		{
			ANSICHAR Name[17] = {};
			int32 N = 0;
			Take(Name, 16);
			Take(&N, 4);
			FModel& M = B.Models.Add(FString(ANSI_TO_TCHAR(Name)));
			N = FMath::Clamp(N, 0, (D.Num() - At) / 11);
			M.Cells.Reserve(N);
			FBox E(ForceInit);
			for (int32 i = 0; i < N; ++i)
			{
				int16 V[3]; uint8 C[5];
				Take(V, 6);
				Take(C, 5);
				UEyeBlockMesh::FCell Cell;
				Cell.Color = FLinearColor(C[0] / 255.f, C[1] / 255.f, C[2] / 255.f);
				Cell.Emissive = C[3] / 255.f * 0.45f;
				M.Cells.Add(FIntVector(V[0], V[1], V[2]), Cell);
				if (C[4] & 1) { E += (FVector(V[0], V[1], V[2]) + 0.5f) * B.Grain; ++M.Eyes; }
			}
			if (M.Eyes) { M.Eye = E.GetCenter(); M.EyeR = E.GetExtent().GetMax() + B.Grain * 1.5f; }
		}
		return B;
	}

	/** Due ossa A e B da H a T, piegate verso Bend. */
	void Bones(const FVector& H, const FVector& T, float A, float B, const FVector& Bend, FVector& D1, FVector& D2)
	{
		FVector D = T - H;
		const float L = FMath::Clamp((float)D.Size(), FMath::Abs(A - B) + 1.f, (A + B) * 0.998f);
		D = D.GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 0, -1));
		const FVector N = (Bend - D * FVector::DotProduct(Bend, D)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const float C = FMath::Clamp((A * A + L * L - B * B) / (2.f * A * L), -1.f, 1.f);
		D1 = D * C + N * FMath::Sqrt(1.f - C * C);
		D2 = (D * L - D1 * A).GetSafeNormal();
	}

	void Leg(float Ph, float Duty, float& X, float& Up)
	{
		Ph = FMath::Frac(FMath::Frac(Ph) + 1.f);
		if (Ph < Duty) { X = 1.f - 2.f * Ph / Duty; Up = 0.f; return; }
		const float U = (Ph - Duty) / (1.f - Duty);
		X = -1.f + 2.f * FMath::SmoothStep(0.f, 1.f, U);
		Up = FMath::Sin(PI * U);
	}

	const int32 Rings = 9;                 // gli anelli del verme
	const float RingStep = 600.f;
	const float WormLong = 700.f + Rings * RingStep + 1000.f;
	// yeti: 0 bacino, 1 busto, 2 testa, poi per lato coscia, stinco, braccio, avambraccio
	enum { YHip = 0, YChest, YHead, YSide };
	// salamandra: 0 torace, 1 ventre, 2 testa, 3 mandibola, 4-7 coda, poi per zampa (davanti dx, davanti sx, dietro dx, dietro sx) coscia e zampa
	enum { SChest = 0, SBelly, SHead, SJaw, STail, SLegs = 8 };
	// regina: 0 torace, 1 addome, 2 testa, 3-4 mandibole, 5-8 braccio e falce (dx, sx), poi per zampa (tre paia) femore e zampa
	enum { QChest = 0, QBelly, QHead, QJaw, QArm = 5, QLegs = 9 };
	const FLinearColor Blood[AEyeBeast::NumKinds] = { FLinearColor(1.f, 0.5f, 0.12f), FLinearColor(0.45f, 0.85f, 1.f), FLinearColor(1.f, 0.38f, 0.06f), FLinearColor(0.2f, 0.9f, 1.f), FLinearColor(0.4f, 1.f, 0.3f), FLinearColor(0.75f, 1.f, 0.15f), FLinearColor(0.95f, 0.3f, 1.f), FLinearColor(1.f, 0.4f, 0.08f), FLinearColor(1.f, 0.8f, 0.3f), FLinearColor(0.7f, 1.f, 0.25f), FLinearColor(1.f, 0.42f, 0.08f), FLinearColor(1.f, 0.66f, 0.25f), FLinearColor(0.55f, 0.8f, 1.f), FLinearColor(0.35f, 1.f, 0.5f), FLinearColor(0.35f, 1.f, 0.8f) };
	// scorpione: 0 torace, 1 ventre, 2 testa, 3-6 braccio e chela (dx, sx), 7-11 coda, 12 pungiglione, poi quattro paia di femore e zampa
	enum { XChest = 0, XBelly, XHead, XArm, XTail = 7, XSting = 12, XLegs };
	// manta: 0 corpo, 1 testa, 2 mandibola, 3-4 ala destra, 5-6 ala sinistra, 7-9 coda
	enum { BBody = 0, BHead, BJaw, BWing, BTail = 7 };
}

// ---------------------------------------------------------------------------
// LE PARTI
// ---------------------------------------------------------------------------
int32 AEyeBeast::AddPart(const TCHAR* Model, int32 Parent, bool bLeft, bool bCanLose)
{
	const FBody& B = BodyOf(Kind);
	const int32 I = Parts.AddDefaulted();
	FPart& Q = Parts[I];
	Q.Parent = Parent;
	Q.bCanLose = bCanLose;
	Q.Pivot = NewObject<USceneComponent>(this);
	Q.Pivot->SetupAttachment(Root);
	Q.Pivot->RegisterComponent();
	Q.Mesh = EyeBlocks::NewMesh(this, Q.Pivot, FMath::Max(10.f, B.Grain), false);
	Q.Mesh->bSolidShots = true;
	if (const FModel* M = B.Models.Find(Model))
	{
		if (!bLeft) { Q.Mesh->Cells = M->Cells; }
		else { for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : M->Cells) { Q.Mesh->Cells.Add(FIntVector(C.Key.X, -1 - C.Key.Y, C.Key.Z), C.Value); } }
		if (M->Eyes) { Weak.Add({ I, bLeft ? FVector(M->Eye.X, -M->Eye.Y, M->Eye.Z) : M->Eye, M->EyeR }); }
	}
	Q.Start = Q.Mesh->Cells.Num();
	for (const TPair<FIntVector, UEyeBlockMesh::FCell>& C : Q.Mesh->Cells) { Q.Box += FVector(C.Key) * B.Grain; Q.Box += FVector(C.Key + FIntVector(1)) * B.Grain; }
	// (Claude di Manu) sopra i cubetti il modello liscio: dentro c'e' carne, ghiaccio, lava o pietra
	static const TCHAR* File[NumKinds] = { TEXT("M1"), TEXT("M4"), TEXT("M6"), TEXT("M9"), TEXT("M7"), TEXT("M5"), TEXT("M2"), TEXT("M0"), TEXT("M3"), TEXT("M8"), TEXT("M10"), TEXT("M11"), TEXT("M12"), TEXT("M13"), TEXT("M14") };
	static const FLinearColor In[NumKinds] = { FLinearColor(0.32f, 0.05f, 0.035f), FLinearColor(0.34f, 0.06f, 0.06f), FLinearColor(0.42f, 0.11f, 0.02f), FLinearColor(0.2f, 0.05f, 0.12f), FLinearColor(0.2f, 0.19f, 0.15f), FLinearColor(0.2f, 0.26f, 0.03f), FLinearColor(0.26f, 0.06f, 0.16f), FLinearColor(0.12f, 0.11f, 0.11f), FLinearColor(0.42f, 0.27f, 0.07f), FLinearColor(0.34f, 0.03f, 0.04f), FLinearColor(0.1f, 0.08f, 0.07f), FLinearColor(0.12f, 0.1f, 0.1f), FLinearColor(0.2f, 0.28f, 0.36f), FLinearColor(0.12f, 0.115f, 0.1f), FLinearColor(0.1f, 0.24f, 0.26f) };
	static const float Gl[NumKinds] = { 0.f, 0.f, 0.8f, 0.25f, 0.4f, 0.3f, 0.2f, 0.25f, 0.4f, 0.f, 0.35f, 0.2f, 0.4f, 0.15f, 0.4f };
	Q.Mesh->SetShell(EyeAssets::CloseBody(*FString::Printf(TEXT("COL_%s_%s"), File[Kind], Model)), bLeft, In[Kind], Gl[Kind]);
	Q.Mesh->BuildLater();
	return I;
}

void AEyeBeast::AddRocks()
{
	// tre massi gia' pronti: ghiaccio, lava o roccia
	static const FLinearColor Col[NumKinds] = { FLinearColor(0.62f, 0.42f, 0.3f), FLinearColor(0.7f, 0.88f, 1.f), FLinearColor(0.3f, 0.16f, 0.12f), FLinearColor(0.3f, 0.7f, 0.8f), FLinearColor(0.4f, 0.42f, 0.35f), FLinearColor(0.7f, 0.9f, 0.15f), FLinearColor(0.8f, 0.25f, 0.95f), FLinearColor(0.12f, 0.1f, 0.1f), FLinearColor(1.f, 0.8f, 0.3f), FLinearColor(0.45f, 0.08f, 0.07f), FLinearColor(0.16f, 0.13f, 0.12f), FLinearColor(1.f, 0.66f, 0.25f), FLinearColor(0.55f, 0.8f, 1.f), FLinearColor(0.4f, 0.38f, 0.32f), FLinearColor(0.35f, 1.f, 0.8f) };
	if (Like() == Leviathan || Like() == Guardian || Like() == Scorpion) { return; }   // loro hanno il raggio
	for (int32 n = 0; n < (Like() == Queen || Like() == Manta ? 5 : 3); ++n)
	{
		FRock& R = Rocks.AddDefaulted_GetRef();
		R.Mesh = EyeBlocks::NewMesh(this, Root, Like() == Queen || Like() == Manta ? 26.f : 42.f, true);
		for (int32 x = -5; x < 5; ++x) for (int32 y = -5; y < 5; ++y) for (int32 z = -5; z < 5; ++z)
		{
			const float N = FMath::Frac(FMath::Sin(x * 12.9898f + y * 78.233f + z * 37.719f) * 43758.5453f);
			const float D = FVector(x + 0.5f, y + 0.5f, z + 0.5f).Size();
			if (D > 4.f + N * 0.9f || D < 2.2f) { continue; }
			UEyeBlockMesh::FCell C;
			C.Color = Col[Kind] * (0.75f + 0.35f * N);
			if (Like() == Salamander && N > 0.55f) { C.Color = FLinearColor(1.f, 0.5f, 0.15f); C.Emissive = 0.4f; }
			if (Like() == Hound && N > 0.6f) { C.Color = FLinearColor(1.f, 0.42f, 0.08f); C.Emissive = 0.45f; }
			if (Like() == Boneworm && N > 0.6f) { C.Color = Kind == Chain ? FLinearColor(1.f, 0.42f, 0.08f) : FLinearColor(0.65f, 0.95f, 0.22f); C.Emissive = 0.4f; }
			if (Like() == Yeti) { C.Emissive = 0.04f; }
			if (Like() == Queen || Like() == Manta) { C.Emissive = 0.35f; }
			R.Mesh->Cells.Add(FIntVector(x, y, z), C);
		}
		// (Claude di Manu) sopra i cubetti il modello vero (Tools/massi_blender.py): un pezzo di palazzo, cristalli, lava, uova, acido
		const TCHAR* Look = Like() == Yeti ? TEXT("MAS_Ghiaccio") : (Like() == Salamander || Like() == Hound || Kind == Chain ? TEXT("MAS_Lava")
			: (Like() == Boneworm ? TEXT("MAS_Uova") : (Like() == Queen ? TEXT("MAS_Acido") : (Like() == Manta ? TEXT("MAS_AcidoV") : TEXT("MAS_Calcinaccio")))));
		R.Mesh->SetShell(EyeAssets::CloseBody(Look), false, Col[Kind] * 0.5f, 0.2f);
		R.Mesh->SetVisibility(false);
		R.Mesh->BuildLater();
	}
}

void AEyeBeast::Build()
{
	bBuilt = true;
	if (Rig() == Worm)
	{
		AddPart(TEXT("Testa"));
		if (Like() != Worm) { AddPart(TEXT("Mandibola"), 0); }
		else { for (int32 k = 0; k < 4; ++k) { AddPart(TEXT("Petalo"), 0, false, true); } }
		// (Claude di Simo) dal quinto anello in giu' si tronca: cade quell'anello con tutto quello che viene dopo
		int32 Before = -1;
		for (int32 k = 0; k < Rings; ++k) { Before = AddPart(TEXT("Anello"), k > 4 ? Before : -1, false, k >= 4); }
		AddPart(TEXT("Coda"), Before, false, true);
		// gli anelli sono enormi: a meta' non ci si arriva mai prima che muoia
		for (FPart& Q : Parts) { Q.Hold = Q.Start > 2000 ? 0.92f : 0.7f; }
	}
	else if (Rig() == Yeti)
	{
		AddPart(TEXT("Bacino"));
		AddPart(TEXT("Busto"));
		AddPart(TEXT("Testa"));
		for (int32 s = 0; s < 2; ++s)
		{
			AddPart(TEXT("Coscia"), -1, s == 1);
			AddPart(TEXT("Stinco"), -1, s == 1);
			const int32 Arm = AddPart(TEXT("Braccio"), -1, s == 1, true);
			AddPart(TEXT("Avambraccio"), Arm, s == 1, true);
		}
		for (FPart& Q : Parts) { Q.Hold = 0.7f; }
	}
	else if (Like() == Queen)
	{
		AddPart(TEXT("Torace"));
		AddPart(TEXT("Addome"));
		AddPart(TEXT("Testa"));
		AddPart(TEXT("Mandibola"));
		AddPart(TEXT("Mandibola"), -1, true);
		for (int32 s = 0; s < 2; ++s) { const int32 Arm = AddPart(TEXT("Braccio"), -1, s == 1, true); AddPart(TEXT("Falce"), Arm, s == 1, true); }
		for (int32 k = 0; k < 6; ++k) { AddPart(TEXT("Femore"), -1, k % 2 == 1); AddPart(TEXT("Zampa"), -1, k % 2 == 1); }
	}
	else if (Like() == Scorpion)
	{
		AddPart(TEXT("Torace"));
		AddPart(TEXT("Ventre"));
		AddPart(TEXT("Testa"));
		for (int32 s = 0; s < 2; ++s) { const int32 Arm = AddPart(TEXT("Braccio"), -1, s == 1, true); AddPart(TEXT("Pinza"), Arm, s == 1, true); }
		for (int32 k = 0; k < 5; ++k) { AddPart(*FString::Printf(TEXT("Coda%d"), k + 1), k ? XTail + k - 1 : -1, false, true); }
		AddPart(TEXT("Pungiglione"), XSting - 1, false, true);
		for (int32 k = 0; k < 8; ++k) { AddPart(TEXT("Femore"), -1, k % 2 == 1); AddPart(TEXT("Zampa"), -1, k % 2 == 1); }
	}
	else if (Like() == Manta)
	{
		AddPart(TEXT("Corpo"));
		AddPart(TEXT("Testa"));
		AddPart(TEXT("Mandibola"));
		for (int32 s = 0; s < 2; ++s) { const int32 Wing = AddPart(TEXT("Ala1"), -1, s == 1, true); AddPart(TEXT("Ala2"), Wing, s == 1, true); }
		for (int32 k = 0; k < 3; ++k) { AddPart(*FString::Printf(TEXT("Coda%d"), k + 1), k ? BTail + k - 1 : -1, false, true); }
		LastAt = GetActorLocation();
		LastHeading = Heading;
	}
	else
	{
		AddPart(TEXT("Torace"));
		AddPart(TEXT("Ventre"));
		AddPart(TEXT("Testa"));
		AddPart(TEXT("Mandibola"));
		for (int32 k = 0; k < 4; ++k) { AddPart(*FString::Printf(TEXT("Coda%d"), k + 1), k ? STail + k - 1 : -1, false, true); }
		for (int32 k = 0; k < 4; ++k) { AddPart(TEXT("Coscia"), -1, k % 2 == 1); AddPart(TEXT("Zampa"), -1, k % 2 == 1); }
	}
	AddRocks();
	int32 N = 0;
	for (const FPart& Q : Parts) { N += Q.Start; }
	for (int32 i = 0; i < 8; ++i) { FootZ[i] = FootGoal[i] = GetActorLocation().Z; }
	UE_LOG(LogTemp, Display, TEXT("EyeBeast: %s, %d parti, %d cubetti, %d punti deboli"), NameOf(Kind), Parts.Num(), N, Weak.Num());
}

void AEyeBeast::Place(int32 I, const FVector& L, const FQuat& Q)
{
	if (Parts.IsValidIndex(I) && !Parts[I].bGone) { Parts[I].Pivot->SetRelativeLocationAndRotation(L, Q); }
}

float AEyeBeast::Ease(int32 I, float Want, float Rate)
{
	Joint[I] = bEased ? FMath::Lerp(Joint[I], Want, EyeMotion::Blend(Rate, FrameDt)) : Want;
	return Joint[I];
}

float AEyeBeast::FootGround(int32 Foot, const FVector& World, float Dt)
{
	const float MyZ = GetActorLocation().Z;
	FootNext[Foot] -= Dt;
	if (FootNext[Foot] <= 0.f)
	{
		FootNext[Foot] = 0.12f + 0.01f * Foot;
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		const float G = W && W->IsGeneratedAt(World) ? W->GroundZ(World) : MyZ;
		FootGoal[Foot] = FMath::Abs(G - MyZ) < 350.f ? G : MyZ;
	}
	FootZ[Foot] = FMath::FInterpTo(FootZ[Foot], FootGoal[Foot], Dt, 7.f);
	return FMath::Clamp(FootZ[Foot] - MyZ, -350.f, 350.f);
}

// ---------------------------------------------------------------------------
// IL VERME: il corpo segue una strada (sotto terra, fuori, di nuovo sotto)
// ---------------------------------------------------------------------------
void AEyeBeast::WormCurve()
{
	const FVector A = GetActorLocation();
	FVector Dir = (Aim - A).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) { Dir = FRotator(0.f, Heading, 0.f).Vector(); }
	const FVector Up = FVector::UpVector;
	CurveSide = FVector::CrossProduct(Up, Dir);
	Curve.Reset();
	const float Under = WormLong + 1500.f;
	Curve.Add(A - Up * Under - Dir * 900.f);
	Curve.Add(A - Up * 1800.f - Dir * 420.f);
	auto Smooth = [&](const TArray<FVector>& K, int32 N)
	{
		for (int32 i = 0; i + 1 < K.Num(); ++i)
		{
			const FVector P0 = i ? K[i - 1] : K[i] * 2.f - K[i + 1], P3 = i + 2 < K.Num() ? K[i + 2] : K[i + 1] * 2.f - K[i];
			for (int32 j = 0; j < N; ++j)
			{
				const float t = float(j) / N;
				Curve.Add(0.5f * (2.f * K[i] + (K[i + 1] - P0) * t + (2.f * P0 - 5.f * K[i] + 4.f * K[i + 1] - P3) * t * t + (3.f * K[i] - P0 - 3.f * K[i + 1] + P3) * t * t * t));
			}
		}
		Curve.Add(K.Last());
	};
	if (State == MoveA)
	{
		// il salto: una parabola fino a dove ti ha sentito, poi giu'
		const float L = FVector::Dist2D(A, Aim), H = 900.f + L * 0.42f;
		for (int32 i = 0; i <= 28; ++i)
		{
			const float u = i / 28.f;
			Curve.Add(FMath::Lerp(A, Aim, u) + Up * (4.f * H * u * (1.f - u)));
		}
		Curve.Add(Aim - Up * 1800.f + Dir * 420.f);
		Curve.Add(Aim - Up * (Under + 3000.f) + Dir * 900.f);
	}
	else if (State == Dead)
	{
		// si abbatte sulla sabbia, lungo disteso
		const float Fall = FMath::Square(FMath::Clamp(StateT / 1.7f, 0.f, 1.f));
		TArray<FVector> K = { A, A + Dir * 350.f + Up * FMath::Lerp(1500.f, 900.f, Fall), A + Dir * FMath::Lerp(900.f, 1900.f, Fall) + Up * FMath::Lerp(2800.f, 780.f, Fall),
			A + Dir * FMath::Lerp(1900.f, 3800.f, Fall) + Up * FMath::Lerp(3400.f, 430.f, Fall), A + Dir * FMath::Lerp(2700.f, 5000.f, Fall) + Up * FMath::Lerp(3300.f, 420.f, Fall) };
		Smooth(K, 8);
	}
	else
	{
		// la torre: su dritto, poi la testa si piega verso di te e ondeggia
		const FVector Sway = CurveSide * (FMath::Sin(Clock * 0.9f) * 420.f) + Dir * (FMath::Sin(Clock * 1.3f) * 200.f);
		TArray<FVector> K = { A, A + Up * 1300.f - Dir * 120.f + Sway * 0.2f, A + Up * 2450.f + Dir * 60.f + Sway * 0.6f, A + Up * 3050.f + Dir * 750.f + Sway, A + Up * 2900.f + Dir * 1600.f + Sway * 1.2f };
		Smooth(K, 8);
	}
	CurveL.SetNum(Curve.Num());
	CurveL[0] = 0.f;
	for (int32 i = 1; i < Curve.Num(); ++i) { CurveL[i] = CurveL[i - 1] + FVector::Dist(Curve[i - 1], Curve[i]); }
}

FVector AEyeBeast::OnCurve(float S) const
{
	if (Curve.Num() < 2) { return GetActorLocation(); }
	if (S <= 0.f) { return Curve[0] + (Curve[0] - Curve[1]).GetSafeNormal() * -S; }
	for (int32 i = 1; i < Curve.Num(); ++i)
	{
		if (S <= CurveL[i]) { return FMath::Lerp(Curve[i - 1], Curve[i], (S - CurveL[i - 1]) / FMath::Max(1.f, CurveL[i] - CurveL[i - 1])); }
	}
	return Curve.Last();
}

void AEyeBeast::PoseWorm(float Dt)
{
	const bool bUnder = State != MoveA && State != MoveB && State != Dead;
	const float Low = GetActorLocation().Z - 1100.f;
	auto Show = [&](FPart& Q, bool b) { if (!Q.bGone && Q.Mesh->GetVisibleFlag() != b) { Q.Mesh->SetVisibility(b); } };
	if (bUnder) { for (FPart& Q : Parts) { Show(Q, false); } return; }
	// la bocca: chiusa sotto terra, spalancata quando sputa e quando ti cade addosso
	float Open = 8.f;
	if (State == MoveB) { Open = StateT > 1.2f ? 46.f + FMath::Sin(Clock * 2.2f) * 8.f : 14.f; }
	else if (State == MoveA) { Open = 52.f; }
	else if (State == Dead) { Open = 30.f; }
	Ease(0, Open, 5.f);
	const FVector Me = GetActorLocation();
	auto Set = [&](int32 I, float S, float Roll)
	{
		const FVector At = OnCurve(S);
		const FVector T = (OnCurve(S + 120.f) - OnCurve(S - 120.f)).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		const FQuat Q = FRotationMatrix::MakeFromXY(T, CurveSide).ToQuat() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Roll));
		Place(I, At - Me, Q);
		Show(Parts[I], At.Z > Low || State == Dead);
		return FTransform(Q, At - Me);
	};
	const FTransform H = Set(0, HeadS - 420.f, 0.f);
	const int32 First = Like() == Worm ? 5 : 2;   // dove cominciano gli anelli
	if (Like() != Worm)
	{
		Place(1, H.TransformPosition(FVector(Like() == Boneworm ? 40.f : 150.f, 0.f, Like() == Boneworm ? -200.f : -260.f)), H.GetRotation() * FQuat(FRotator(-Joint[0] * 0.85f, 0.f, 0.f)));
		Show(Parts[1], Parts[0].Mesh->GetVisibleFlag());
	}
	for (int32 k = 0; k < 4 && Like() == Worm; ++k)
	{
		const FQuat R = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(90.f * k + 45.f));
		Place(1 + k, H.TransformPosition(R.RotateVector(FVector(430.f, 0.f, 430.f))), H.GetRotation() * R * FQuat(FRotator(Joint[0], 0.f, 0.f)));
		Show(Parts[1 + k], Parts[0].Mesh->GetVisibleFlag());
	}
	for (int32 k = 0; k < Rings; ++k) { Set(First + k, HeadS - 760.f - RingStep * k, Like() == Worm ? 12.f * k : 0.f); }
	Set(First + Rings, HeadS - 760.f - RingStep * Rings, 0.f);
}

// ---------------------------------------------------------------------------
// LO YETI
// ---------------------------------------------------------------------------
void AEyeBeast::PoseYeti(float Dt)
{
	const float Tau = 2.f * PI * Phase, G = Gait, t = StateT;
	const bool bRun = Like() == Yeti && State == MoveC && t > 1.f;
	// quello che vuole la mossa: busto, testa, braccia (avanti, aperte, gomito) destra e sinistra, quanto si abbassa
	float Lean = -10.f - 6.f * G, Turn = FMath::Sin(Tau) * 7.f * G, HeadUp = 0.f, Low = 0.f, Rate = 9.f;
	float Arm[2] = { 14.f + FMath::Sin(Tau + PI) * 30.f * G, 14.f + FMath::Sin(Tau) * 30.f * G };
	float Out[2] = { 15.f, 15.f }, Elbow[2] = { 26.f, 26.f };
	const float Breath = FMath::Sin(Clock * 1.5f) * 2.f;
	switch (State)
	{
	case Warn: case Roar:
		Lean = 12.f; HeadUp = 24.f + FMath::Sin(Clock * 34.f) * 3.f; Arm[0] = Arm[1] = 45.f; Out[0] = Out[1] = 62.f; Elbow[0] = Elbow[1] = 70.f; break;
	case MoveA:   // i pugni: su, poi giu' tutti e due
		if (t < 1.f) { Lean = 16.f; HeadUp = 10.f; Arm[0] = Arm[1] = 172.f; Out[0] = Out[1] = 10.f; Elbow[0] = Elbow[1] = 25.f; Rate = 6.f; }
		else if (t < 1.9f) { Lean = -52.f; HeadUp = 30.f; Arm[0] = Arm[1] = 62.f; Out[0] = Out[1] = 4.f; Elbow[0] = Elbow[1] = 8.f; Low = 170.f; Rate = 22.f; }
		break;
	case MoveB:   // il masso: lo strappa da terra, lo alza, lo tira
		if (t < 0.6f) { Lean = -50.f; HeadUp = 25.f; Arm[0] = 55.f; Elbow[0] = 10.f; Low = 200.f; }
		else if (t < 1.35f) { Lean = 14.f; Turn = -28.f; Arm[0] = 175.f; Elbow[0] = 45.f; Out[1] = 40.f; }
		else if (t < 2.f) { Lean = -30.f; Turn = 26.f; Arm[0] = 65.f; Elbow[0] = 6.f; Out[1] = 40.f; Rate = 24.f; }
		break;
	case MoveC:
		if (!bRun) { Lean = -28.f; HeadUp = 14.f; Arm[0] = Arm[1] = -25.f; Out[0] = Out[1] = 40.f; Elbow[0] = Elbow[1] = 60.f; Low = 130.f; }
		else { Lean = -38.f; HeadUp = 24.f; Out[0] = Out[1] = 24.f; Arm[0] = 30.f + FMath::Sin(Tau + PI) * 65.f; Arm[1] = 30.f + FMath::Sin(Tau) * 65.f; Elbow[0] = Elbow[1] = 50.f; }
		break;
	case Tired:
		Lean = -30.f + FMath::Sin(Clock * 1.6f) * 6.f; Turn = FMath::Sin(Clock * 1.1f) * 12.f; HeadUp = -18.f; Arm[0] = Arm[1] = 22.f; Elbow[0] = Elbow[1] = 6.f; Out[0] = Out[1] = 12.f; Low = 180.f; break;
	case Dead: Lean = -8.f; HeadUp = -10.f; Arm[0] = 120.f; Arm[1] = 30.f; Out[0] = Out[1] = 40.f; Rate = 4.f; break;
	default: break;
	}
	if (Like() == Guardian && State == MoveB)
	{
		// il raggio: fermo sulle gambe, la testa punta dove brucia
		const FVector E = GetActorTransform().InverseTransformPosition(RayAt.IsZero() ? Aim : RayAt) - FVector(0.f, 0.f, 1650.f);
		Lean = t < 1.1f ? 8.f : -8.f; Turn = 0.f; Low = 60.f; Rate = 9.f;
		HeadUp = FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(E.Z, FMath::Max(300.0, E.Size2D()))), -50.f, 40.f);
		for (int32 s = 0; s < 2; ++s) { Arm[s] = -18.f; Out[s] = 38.f; Elbow[s] = 40.f; }
	}
	if (Like() == Guardian && State == MoveC)
	{
		// le radici: affonda i pugni e resta giu' a comandarle
		if (t < 0.8f) { Lean = 16.f; HeadUp = 10.f; Arm[0] = Arm[1] = 172.f; Out[0] = Out[1] = 10.f; Elbow[0] = Elbow[1] = 25.f; Low = 0.f; Rate = 7.f; }
		else if (t < 4.f) { Lean = -50.f; HeadUp = 34.f; Arm[0] = Arm[1] = 58.f; Out[0] = Out[1] = 8.f; Elbow[0] = Elbow[1] = 8.f; Low = 180.f; Rate = 20.f; }
	}
	Lean = Ease(0, Lean, Rate) + Breath * 0.4f; Turn = Ease(1, Turn, Rate); HeadUp = Ease(2, HeadUp, Rate); Low = Ease(3, Low, Rate);
	for (int32 s = 0; s < 2; ++s) { Arm[s] = Ease(4 + s * 3, Arm[s], Rate); Out[s] = Ease(5 + s * 3, Out[s], Rate); Elbow[s] = Ease(6 + s * 3, Elbow[s], Rate); }
	const FTransform Me = GetActorTransform();
	const float Cycle = bRun ? 1900.f : 1150.f, Duty = 0.58f;
	FVector Foot[2];
	float Mean = 0.f;
	for (int32 s = 0; s < 2; ++s)
	{
		float X, Up;
		Leg(Phase + s * 0.5f, Duty, X, Up);
		FVector F(X * Cycle * Duty * 0.5f * G - 20.f, (s ? -1.f : 1.f) * (230.f + Low * 0.4f), 0.f);
		const float Z = State == Dead ? 0.f : FootGround(s, Me.TransformPosition(F), Dt);
		Mean += Z * 0.5f;
		F.Z = Z + 400.f + Up * 220.f * G;
		Foot[s] = F;
	}
	const FVector Hip(0.f, FMath::Sin(Tau) * 45.f * G, 735.f - Low - 45.f * G + Mean + FMath::Abs(FMath::Cos(Tau)) * 45.f * G);
	const FQuat Qh(FRotator(Lean * 0.3f, -Turn * 0.6f, FMath::Sin(Tau) * 4.f * G));
	const FQuat Qc(FRotator(Lean, Turn, FMath::Sin(Tau) * -3.f * G));
	Place(YHip, Hip, Qh);
	const FVector Ch = Hip + Qh.RotateVector(FVector(0.f, 0.f, 80.f));
	Place(YChest, Ch, Qc);
	Place(YHead, Ch + Qc.RotateVector(FVector(200.f, 0.f, 700.f)), Qc * FQuat(FRotator(HeadUp - Lean * 0.75f, -Turn * 0.7f, 0.f)));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s ? -1.f : 1.f;
		const int32 L = YSide + s * 4;
		const FVector H = Hip + Qh.RotateVector(FVector(0.f, Sy * 200.f, -20.f));
		FVector D1, D2;
		// il piede a terra sta 400 sotto la caviglia del modello: lo stinco finisce sulla suola
		Bones(H, Foot[s] - FVector(0.f, 0.f, 400.f), 380.f, 400.f, FVector(1.f, Sy * 0.12f, 0.f), D1, D2);
		Place(L, H, FRotationMatrix::MakeFromZX(-D1, FVector::ForwardVector).ToQuat());
		const FQuat Flat = FQuat::Slerp(FRotationMatrix::MakeFromZX(-D2, FVector::ForwardVector).ToQuat(), FQuat::Identity, 0.35f);
		Place(L + 1, H + D1 * 380.f, Flat);
		const FVector Sh = Ch + Qc.RotateVector(FVector(40.f, Sy * 520.f, 560.f));
		const FQuat Qa = Qc * FQuat(FRotator(Arm[s], 0.f, -Sy * Out[s]));
		Place(L + 2, Sh, Qa);
		Place(L + 3, Sh + Qa.RotateVector(FVector(0.f, 0.f, -430.f)), Qa * FQuat(FRotator(Elbow[s], 0.f, 0.f)));
	}
}

// ---------------------------------------------------------------------------
// LA SALAMANDRA
// ---------------------------------------------------------------------------
void AEyeBeast::PoseSalamander(float Dt)
{
	const float Tau = 2.f * PI * Phase, G = Gait, t = StateT;
	float Jaw = 4.f + FMath::Sin(Clock * 1.2f) * 3.f, HeadUp = 0.f, HeadYaw = 0.f, Lift = 0.f, Rate = 8.f, Whip = 0.f, Roll = 0.f;
	const FVector To = GetActorTransform().InverseTransformPosition(Aim);
	const float Look = FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, FMath::Max(200.0, To.X))), -38.f, 38.f);
	switch (State)
	{
	case Walk: HeadYaw = Look * 0.4f; break;
	case Warn: case Roar: Jaw = 36.f; HeadUp = 24.f; Lift = 60.f; HeadYaw = Look; break;
	case MoveA: Jaw = t < 0.9f ? 12.f : 34.f; HeadUp = t < 0.9f ? 26.f : 6.f + FMath::Sin(Clock * 3.f) * 3.f; HeadYaw = Look; Lift = t < 0.9f ? 50.f : 0.f; break;
	case MoveB: Whip = t < 0.6f ? -35.f * EyeMotion::Ease(t / 0.6f) : -35.f; Lift = -60.f; HeadUp = 8.f; Rate = 16.f; break;
	case MoveC: Jaw = FMath::Frac(FMath::Max(0.f, t - 0.4f) / 0.7f) > 0.6f && t < 2.6f ? 36.f : 10.f; HeadUp = 22.f; HeadYaw = Look; Lift = 40.f; Rate = 14.f; break;
	case Tired: Jaw = 32.f + FMath::Sin(Clock * 5.f) * 5.f; HeadUp = 12.f; Lift = -120.f; break;
	case Dead: Jaw = 26.f; HeadUp = -8.f; Lift = -165.f; Roll = 14.f; Rate = 3.f; break;
	default: break;
	}
	if (Like() == Hound && State == MoveA) { HeadUp = t < 0.9f ? 14.f : -4.f; Jaw = 14.f; Lift = t < 0.9f ? 30.f : -30.f; }
	if (Like() == Hound && State == MoveC) { HeadUp = 10.f; Jaw = 30.f; Lift = -50.f + (FMath::Frac(FMath::Max(0.f, t - 1.f) / 0.7f) < 0.25f && t > 1.f && t < 2.6f ? -45.f : 0.f); }
	Jaw = Ease(0, Jaw, Rate); HeadUp = Ease(1, HeadUp, Rate); HeadYaw = Ease(2, HeadYaw, 5.f); Lift = Ease(3, Lift, Rate); Whip = Ease(4, Whip, 12.f); Roll = Ease(5, Roll, 3.f);
	const FTransform Me = GetActorTransform();
	const bool bHound = Like() == Hound;
	if (bHound && Lift < 0.f) { Lift *= 2.f; }
	const float H = bHound ? 560.f : 330.f, Cycle = 950.f, Duty = 0.6f;
	FVector Foot[4];
	float Mean = 0.f, Front = 0.f;
	for (int32 k = 0; k < 4; ++k)
	{
		const float Sy = k % 2 ? -1.f : 1.f;
		float X, Up;
		Leg(Phase + (k == 0 || k == 3 ? 0.f : 0.5f), Duty, X, Up);
		FVector F((k < 2 ? 300.f : (bHound ? -720.f : -610.f)) + X * Cycle * Duty * 0.5f * G, Sy * (bHound ? 265.f - FMath::Min(0.f, Lift) * 0.45f : 510.f - Lift * 0.5f), 0.f);
		const float Z = FootGround(k, Me.TransformPosition(F), Dt);
		Mean += Z * 0.25f;
		Front += Z * (k < 2 ? 0.5f : -0.5f);
		F.Z = Z + Up * 170.f * G;
		Foot[k] = F;
	}
	const float Tilt = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front, 900.f)), -16.f, 16.f) + Lift * 0.03f;
	const float Breath = State == Dead ? 0.f : FMath::Sin(Clock * 1.7f) * 8.f;
	const FVector Pc(0.f, FMath::Sin(Tau) * 40.f * G, H + Mean + Lift + Breath);
	const FQuat Qc(FRotator(Tilt, FMath::Sin(Tau) * 9.f * G + Whip * 0.3f, Roll));
	Place(SChest, Pc, Qc);
	const FVector Pb = Pc + Qc.RotateVector(FVector(-330.f, 0.f, 0.f));
	const FQuat Qb(FRotator(Tilt * 0.8f, FMath::Sin(Tau - 0.9f) * -10.f * G + Whip * 0.6f, Roll * 1.3f));
	Place(SBelly, Pb, Qb);
	const FVector Ph = Pc + Qc.RotateVector(FVector(400.f, 0.f, 30.f));
	const FQuat Qh = Qc * FQuat(FRotator(HeadUp, HeadYaw - FMath::Sin(Tau) * 7.f * G, 0.f));
	Place(SHead, Ph, Qh);
	Place(SJaw, Ph + Qh.RotateVector(FVector(70.f, 0.f, -75.f)), Qh * FQuat(FRotator(-Jaw, 0.f, 0.f)));
	FVector Pt = Pb + Qb.RotateVector(FVector(-780.f, 0.f, -10.f));
	float Yaw = Qb.Rotator().Yaw;
	static const float DownS[4] = { 6.f, 5.f, 2.f, 0.f }, DownH[4] = { -16.f, -6.f, 8.f, 20.f };
	const float* Down = bHound && State != Dead ? DownH : DownS;
	for (int32 k = 0; k < 4; ++k)
	{
		Yaw += FMath::Sin(Tau - 1.6f - k * 0.85f) * 13.f * G + FMath::Sin(Clock * 0.9f - k * 0.7f) * 7.f * (State == Dead ? 0.f : 1.f) + Whip * 0.55f;
		const FQuat Q(FRotator(Down[k] + Tilt * 0.5f + Lift * 0.06f, Yaw, 0.f));
		Place(STail + k, Pt, Q);
		Pt += Q.RotateVector(FVector(-430.f, 0.f, 0.f));
	}
	for (int32 k = 0; k < 4; ++k)
	{
		const float Sy = k % 2 ? -1.f : 1.f;
		const FVector Hp = k < 2 ? Pc + Qc.RotateVector(FVector(230.f, Sy * 215.f, -20.f)) : Pb + Qb.RotateVector(FVector(-310.f, Sy * 205.f, -20.f));
		FVector D1, D2;
		Bones(Hp, Foot[k], 320.f, 395.f, bHound ? FVector(k < 2 ? -1.f : 1.f, Sy * 0.12f, 0.1f) : FVector(-0.15f, Sy * 0.5f, 1.f), D1, D2);
		Place(SLegs + k * 2, Hp, FRotationMatrix::MakeFromXZ(D1, bHound ? FVector::ForwardVector : FVector::UpVector).ToQuat());
		Place(SLegs + k * 2 + 1, Hp + D1 * 320.f, FRotationMatrix::MakeFromXZ(D2, FVector(1.f, bHound ? 0.f : Sy * 0.25f, 0.f)).ToQuat());
	}
}

// ---------------------------------------------------------------------------
// LA REGINA DELL'ALVEARE
// ---------------------------------------------------------------------------
void AEyeBeast::PoseQueen(float Dt)
{
	const float Tau = 2.f * PI * Phase, G = Gait, t = StateT;
	const FVector To = GetActorTransform().InverseTransformPosition(Aim);
	const float Look = FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, FMath::Max(200.0, To.X))), -40.f, 40.f);
	const bool bAir = State == MoveC && t > 0.9f && t < 2.05f;
	float HeadUp = 0.f, HeadYaw = Look * 0.6f, Lift = 0.f, Jaw = 10.f + FMath::Sin(Clock * 6.f) * 6.f, Belly = -8.f, Lean = 0.f, Roll = 0.f, Rate = 9.f;
	float Arm[2] = { 48.f, 48.f }, Blade[2] = { -66.f, -66.f }, Out[2] = { 24.f, 24.f };
	for (int32 s = 0; s < 2; ++s) { Arm[s] += FMath::Sin(Tau + s * PI) * 6.f * G + FMath::Sin(Clock * 1.4f + s) * 3.f; }
	auto Raise = [&](int32 s) { Arm[s] = 80.f; Blade[s] = -28.f; Out[s] = 26.f; };
	auto Strike = [&](int32 s) { Arm[s] = -6.f; Blade[s] = -14.f; Out[s] = -4.f; };
	switch (State)
	{
	case Warn: case Roar: HeadUp = 26.f; Jaw = 48.f; Lift = 110.f; Lean = 14.f; Raise(0); Raise(1); Belly = 6.f; break;
	case MoveA:   // destra, sinistra, tutte e due
		Lean = 8.f; Rate = 24.f;
		if (t < 2.f) { Raise(0); Raise(1); }
		if ((t > 0.76f && t < 1.05f) || (t > 1.76f && t < 2.1f)) { Strike(0); Lean = -10.f; }
		if ((t > 1.21f && t < 1.5f) || (t > 1.76f && t < 2.1f)) { Strike(1); Lean = -10.f; }
		break;
	case MoveB:   // l'acido: la pancia si alza e pompa
		Belly = -30.f + FMath::Sin(t * 17.f) * 5.f; HeadUp = 30.f; Jaw = 50.f; Lean = 10.f; Lift = 60.f; break;
	case MoveC:
		if (t < 0.9f) { Lift = -190.f; Lean = 8.f; Belly = 8.f; Raise(0); Raise(1); }
		else if (bAir) { Lift = 40.f; Lean = t < 1.4f ? 14.f : -12.f; Raise(0); Raise(1); Belly = -14.f; Rate = 14.f; }
		else { Lift = -230.f; Strike(0); Strike(1); Rate = 24.f; }
		break;
	case Tired: Lift = -150.f; HeadUp = -14.f; Jaw = 30.f + FMath::Sin(Clock * 5.f) * 8.f; Belly = -20.f + FMath::Sin(Clock * 2.2f) * 4.f; Arm[0] = Arm[1] = 12.f; Blade[0] = Blade[1] = -46.f; break;
	case Dead: Lift = -250.f; HeadUp = -16.f; Roll = 12.f; Jaw = 40.f; Belly = 6.f; Arm[0] = 20.f; Arm[1] = 60.f; Blade[0] = -40.f; Blade[1] = -110.f; Rate = 4.f; break;
	default: break;
	}
	HeadUp = Ease(0, HeadUp, Rate); HeadYaw = Ease(1, HeadYaw, 6.f); Lift = Ease(2, Lift, Rate); Jaw = Ease(3, Jaw, 14.f); Belly = Ease(4, Belly, Rate); Lean = Ease(5, Lean, Rate); Roll = Ease(6, Roll, 3.f);
	for (int32 s = 0; s < 2; ++s) { Arm[s] = Ease(7 + s * 3, Arm[s], Rate); Blade[s] = Ease(8 + s * 3, Blade[s], Rate); Out[s] = Ease(9 + s * 3, Out[s], Rate); }
	const float Curl = Ease(13, State == Dead ? 1.f : 0.f, 2.5f);
	const FTransform Me = GetActorTransform();
	static const float Reach[3] = { 640.f, -60.f, -760.f }, HipX[3] = { 180.f, -20.f, -220.f };
	const float Cycle = 900.f, Duty = 0.6f;
	FVector Foot[6];
	float Mean = 0.f, Front = 0.f;
	for (int32 k = 0; k < 6; ++k)
	{
		const int32 i = k / 2;
		const float Sy = k % 2 ? -1.f : 1.f;
		float X, Up;
		Leg(Phase + ((i + k % 2) % 2 ? 0.5f : 0.f), Duty, X, Up);   // tre zampe per volta
		FVector F(Reach[i] + X * Cycle * Duty * 0.5f * G, Sy * (i == 1 ? 900.f : 790.f), 0.f);
		const float Z = FootGround(k, Me.TransformPosition(F), Dt);
		Mean += Z / 6.f;
		if (i != 1) { Front += Z * (i == 0 ? 0.5f : -0.5f); }
		F.Z = Z + Up * 190.f * G + (bAir ? 120.f : 0.f);
		Foot[k] = FMath::Lerp(F, FVector(Reach[i] * 0.5f, Sy * 480.f, 380.f + i * 60.f), Curl);
	}
	const float Tilt = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front, 1400.f)), -16.f, 16.f) + Lean;
	const FVector Pc(0.f, FMath::Sin(Tau) * 20.f * G, 440.f + Mean + Lift + (State == Dead ? 0.f : FMath::Sin(Clock * 1.8f) * 10.f + FMath::Abs(FMath::Sin(Tau)) * 22.f * G));
	const FQuat Qc(FRotator(Tilt, FMath::Sin(Tau) * 4.f * G, Roll));
	Place(QChest, Pc, Qc);
	Place(QBelly, Pc + Qc.RotateVector(FVector(-290.f, 0.f, 30.f)), Qc * FQuat(FRotator(Belly, FMath::Sin(Tau - 0.8f) * -6.f * G + FMath::Sin(Clock * 0.8f) * 3.f, 0.f)));
	const FVector Hd = Pc + Qc.RotateVector(FVector(330.f, 0.f, 40.f));
	const FQuat Qh = Qc * FQuat(FRotator(HeadUp - 6.f, HeadYaw, 0.f));
	Place(QHead, Hd, Qh);
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s ? -1.f : 1.f;
		Place(QJaw + s, Hd + Qh.RotateVector(FVector(250.f, Sy * 80.f, -60.f)), Qh * FQuat(FRotator(0.f, Sy * Jaw * 0.7f, 0.f)));
		const FVector Sh = Pc + Qc.RotateVector(FVector(240.f, Sy * 190.f, 60.f));
		const FQuat Qa = Qc * FQuat(FRotator(Arm[s], Sy * Out[s], 0.f));
		Place(QArm + s * 2, Sh, Qa);
		Place(QArm + s * 2 + 1, Sh + Qa.RotateVector(FVector(420.f, 0.f, 0.f)), Qa * FQuat(FRotator(Blade[s], -Sy * Out[s] * 0.6f, 0.f)));
	}
	for (int32 k = 0; k < 6; ++k)
	{
		const float Sy = k % 2 ? -1.f : 1.f;
		const FVector Hp = Pc + Qc.RotateVector(FVector(HipX[k / 2], Sy * 180.f, -40.f));
		FVector D1, D2;
		Bones(Hp, Foot[k], 480.f, 820.f, FVector(0.f, Sy * 0.25f, 1.f), D1, D2);
		Place(QLegs + k * 2, Hp, FRotationMatrix::MakeFromXZ(D1, FVector::UpVector).ToQuat());
		Place(QLegs + k * 2 + 1, Hp + D1 * 480.f, FRotationMatrix::MakeFromXZ(D2, FVector(0.f, Sy, 0.3f)).ToQuat());
	}
}

// ---------------------------------------------------------------------------
// LA MANTA DEL CIELO: beccheggio, virata e battito d'ali si ricavano da come si sposta (uguale per tutti)
// ---------------------------------------------------------------------------
void AEyeBeast::PoseManta(float Dt)
{
	const float t = StateT;
	const FVector Now = GetActorLocation(), V = (Now - LastAt) / FMath::Max(0.001f, Dt);
	const float TurnRate = FMath::FindDeltaAngleDegrees(LastHeading, Heading) / FMath::Max(0.001f, Dt);
	LastAt = Now;
	LastHeading = Heading;
	const bool bGround = State == Tired && t > 1.5f, bDive = State == MoveA && t > 1.f && t < 2.5f;
	float Pitch = V.Size2D() > 200.f ? FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(V.Z, V.Size2D())), -50.f, 35.f) : 0.f;
	float Bank = FMath::Clamp(TurnRate * 0.7f, -38.f, 38.f), Flap = V.Z > 150.f ? 30.f : 15.f, Beats = V.Z > 150.f ? 7.f : 3.6f, Up = 6.f, Sweep = 0.f, Jaw = 6.f, HeadUp = -Pitch * 0.4f, Rate = 5.f;
	switch (State)
	{
	case Warn: case Roar: Jaw = 44.f; HeadUp = 18.f; Flap = 34.f; Beats = 8.f; break;
	case MoveA:
		if (t < 1.f) { Pitch = 26.f; Flap = 38.f; Beats = 9.f; Jaw = 40.f; HeadUp = 0.f; }
		else if (bDive) { Flap = 3.f; Up = 26.f; Sweep = 34.f; Jaw = 40.f; HeadUp = 12.f; Rate = 9.f; }
		else { Flap = 32.f; Beats = 8.f; }
		break;
	case MoveB: Flap = 20.f; Beats = 5.f; HeadUp = -14.f; Jaw = 20.f; break;
	case Tired:
		Pitch = bGround ? 12.f + FMath::Sin(Clock * 1.4f) * 2.f : -6.f; Bank = IsDowned() ? 9.f : 0.f; Flap = bGround ? (IsDowned() ? 13.f : 3.f) : 36.f; Beats = bGround ? 5.f : 9.f; Up = bGround ? -10.f : 14.f; Sweep = bGround ? 16.f : 0.f;
		HeadUp = bGround ? -16.f + FMath::Sin(Clock * 1.1f) * 6.f : 6.f; Jaw = bGround ? 24.f + FMath::Sin(Clock * 4.f) * 7.f : 14.f; break;
	case Dead: Pitch = bSlammed ? -4.f : -34.f; Bank = bSlammed ? 14.f : 60.f; Flap = 0.f; Up = bSlammed ? -8.f : 42.f; Sweep = 20.f; Jaw = 34.f; HeadUp = -10.f; break;
	default: break;
	}
	Pitch = Ease(0, Pitch, Rate); Bank = Ease(1, Bank, 3.f); Flap = Ease(2, Flap, 4.f); Up = Ease(3, Up, Rate); Sweep = Ease(4, Sweep, Rate); Jaw = Ease(5, Jaw, 9.f); HeadUp = Ease(6, HeadUp, 5.f); Beats = Ease(7, Beats, 4.f);
	FlapT += Beats * Dt;
	const float Beat1 = FMath::Sin(FlapT), Beat2 = FMath::Sin(FlapT - 0.9f);
	const FQuat Qb(FRotator(Pitch, 0.f, Bank));
	const FVector Pb(0.f, 0.f, -Beat1 * Flap * 1.6f);
	Place(BBody, Pb, Qb);
	const FVector Hd = Pb + Qb.RotateVector(FVector(540.f, 0.f, 40.f));
	const FVector To = GetActorTransform().InverseTransformPosition(Aim);
	const float Look = Ease(8, State == Dead ? 0.f : FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, FMath::Max(300.0, To.X))), -35.f, 35.f), 3.f);
	const FQuat Qh = Qb * FQuat(FRotator(HeadUp, Look, 0.f));
	Place(BHead, Hd, Qh);
	Place(BJaw, Hd + Qh.RotateVector(FVector(70.f, 0.f, -70.f)), Qh * FQuat(FRotator(-Jaw, 0.f, 0.f)));
	for (int32 s = 0; s < 2; ++s)
	{
		// rollio negativo = la punta destra sale
		const float Sy = s ? -1.f : 1.f, A1 = Up + Beat1 * Flap, A2 = Beat2 * Flap * 0.9f - Up * 0.6f;
		const FVector Sh = Pb + Qb.RotateVector(FVector(180.f, Sy * 230.f, 60.f));
		const FQuat Q1 = Qb * FQuat(FRotator(0.f, Sy * Sweep, 0.f)) * FQuat(FRotator(0.f, 0.f, -Sy * A1));
		Place(BWing + s * 2, Sh, Q1);
		Place(BWing + s * 2 + 1, Sh + Q1.RotateVector(FVector(-20.f, Sy * 780.f, 0.f)), Q1 * FQuat(FRotator(0.f, Sy * Sweep * 0.8f, -Sy * A2)));
	}
	FVector Pt = Pb + Qb.RotateVector(FVector(-600.f, 0.f, 0.f));
	FQuat Qt = Qb;
	for (int32 k = 0; k < 3; ++k)
	{
		Qt = Qt * FQuat(FRotator(FMath::Sin(FlapT - 1.2f - k * 0.8f) * 7.f - Pitch * 0.2f, FMath::Sin(Clock * 1.1f - k * 0.8f) * 8.f + Bank * 0.25f, 0.f));
		Place(BTail + k, Pt, Qt);
		Pt += Qt.RotateVector(FVector(-410.f, 0.f, 0.f));
	}
}

// ---------------------------------------------------------------------------
// LO SCORPIONE D'ORO: otto zampe, le chele, la coda che si arrotola sopra la schiena
// ---------------------------------------------------------------------------
void AEyeBeast::PoseScorpion(float Dt)
{
	const float Tau = 2.f * PI * Phase, G = Gait, t = StateT;
	const FVector To = GetActorTransform().InverseTransformPosition(Aim);
	const float Look = FMath::Clamp((float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, FMath::Max(300.0, To.X))), -35.f, 35.f);
	// la coda: a riposo, che colpisce, che mira, a terra
	static const float Rest[6] = { -35.f, -65.f, -95.f, -125.f, -150.f, -172.f }, Hit[6] = { -60.f, -95.f, -130.f, -160.f, -178.f, -205.f },
		Beam[6] = { -28.f, -55.f, -88.f, -122.f, -150.f, -186.f }, Limp[6] = { 12.f, 20.f, 14.f, 5.f, 0.f, 0.f };
	const float* Tail = Rest;
	float Lift = 0.f, Lean = 0.f, Roll = 0.f, Rate = 9.f, TailRate = 7.f, TailYaw = Look * 0.12f;
	float Yaw[2] = { 42.f, 42.f }, Up[2] = { 6.f, 6.f };
	for (int32 s = 0; s < 2; ++s) { Yaw[s] += FMath::Sin(Tau + s * PI) * 6.f * G; Up[s] += FMath::Sin(Clock * 1.5f + s * 1.7f) * 4.f; }
	auto Raise = [&](int32 s) { Yaw[s] = 34.f; Up[s] = 44.f; };
	auto Strike = [&](int32 s) { Yaw[s] = 6.f; Up[s] = -14.f; };
	switch (State)
	{
	case Warn: case Roar: Lift = 90.f; Lean = 12.f; Raise(0); Raise(1); break;
	case MoveA:   // chela destra, chela sinistra, pungiglione
		Rate = 22.f;
		if (t < 1.45f) { Raise(0); Raise(1); }
		if (t > 0.76f && t < 1.05f) { Strike(0); }
		if (t > 1.21f && t < 1.5f) { Strike(1); }
		if (t > 1.72f && t < 2.2f) { Tail = Hit; TailRate = 26.f; Lean = -9.f; Lift = -60.f; }
		break;
	case MoveB: Tail = Beam; TailYaw = Look * 0.2f; Lean = -5.f; Lift = -50.f; Yaw[0] = Yaw[1] = 58.f; break;
	case MoveC:
		if (t < 1.f) { Lean = -14.f; Yaw[0] = Yaw[1] = 20.f + FMath::Sin(t * 26.f) * 22.f; Up[0] = Up[1] = -18.f; }
		else { Lean = 16.f; Raise(0); Raise(1); Rate = 20.f; }
		break;
	case Tired: Lift = -210.f; Lean = -4.f; Yaw[0] = Yaw[1] = 62.f; Up[0] = Up[1] = -8.f; Tail = Limp; TailRate = 3.f; break;
	case Dead: Lift = -290.f; Roll = 10.f; Yaw[0] = 70.f; Yaw[1] = 48.f; Up[0] = Up[1] = -10.f; Tail = Limp; TailRate = 2.5f; Rate = 3.5f; break;
	default: break;
	}
	Lift = Ease(0, Lift, Rate); Lean = Ease(1, Lean, Rate); Roll = Ease(2, Roll, 3.f); TailYaw = Ease(3, TailYaw, 4.f);
	for (int32 s = 0; s < 2; ++s) { Yaw[s] = Ease(4 + s * 2, Yaw[s], Rate); Up[s] = Ease(5 + s * 2, Up[s], Rate); }
	const float Curl = Ease(14, State == Dead ? 1.f : 0.f, 2.f);
	const float HeadYaw = Ease(15, State == Dead ? 0.f : Look * 0.5f, 5.f);
	const FTransform Me = GetActorTransform();
	static const float Reach[4] = { 560.f, 160.f, -300.f, -760.f }, HipX[4] = { 170.f, 20.f, -130.f, -260.f };
	const float Cycle = 900.f, Duty = 0.6f;
	FVector Foot[8];
	float Mean = 0.f, Front = 0.f;
	for (int32 k = 0; k < 8; ++k)
	{
		const int32 i = k / 2;
		const float Sy = k % 2 ? -1.f : 1.f;
		float X, High;
		Leg(Phase + ((i + k % 2) % 2 ? 0.5f : 0.f) + i * 0.06f, Duty, X, High);
		FVector F(Reach[i] + X * Cycle * Duty * 0.5f * G, Sy * (i == 0 || i == 3 ? 980.f : 1100.f), 0.f);
		const float Z = FootGround(k, Me.TransformPosition(F), Dt);
		Mean += Z / 8.f;
		if (i == 0 || i == 3) { Front += Z * (i == 0 ? 0.5f : -0.5f); }
		F.Z = Z + High * 180.f * G;
		Foot[k] = FMath::Lerp(F, FVector(Reach[i] * 0.6f, Sy * 620.f, 60.f), Curl);
	}
	const float Tilt = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Front, 1300.f)), -16.f, 16.f) + Lean;
	const FVector Pc(0.f, FMath::Sin(Tau) * 16.f * G, 420.f + Mean + Lift + (State == Dead ? 0.f : FMath::Sin(Clock * 1.6f) * 8.f + FMath::Abs(FMath::Sin(Tau)) * 18.f * G));
	const FQuat Qc(FRotator(Tilt, FMath::Sin(Tau) * 3.f * G, Roll));
	Place(XChest, Pc, Qc);
	const FVector Pb = Pc + Qc.RotateVector(FVector(-300.f, 0.f, 10.f));
	const FQuat Qb = Qc * FQuat(FRotator(FMath::Sin(Clock * 1.6f) * 1.5f, FMath::Sin(Tau - 0.8f) * -4.f * G, 0.f));
	Place(XBelly, Pb, Qb);
	Place(XHead, Pc + Qc.RotateVector(FVector(390.f, 0.f, 10.f)), Qc * FQuat(FRotator(0.f, HeadYaw, 0.f)));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Sy = s ? -1.f : 1.f;
		const FQuat Qa = Qc * FQuat(FRotator(Up[s], Sy * Yaw[s], 0.f));
		const FVector Sh = Pc + Qc.RotateVector(FVector(290.f, Sy * 230.f, 0.f));
		Place(XArm + s * 2, Sh, Qa);
		Place(XArm + s * 2 + 1, Sh + Qa.RotateVector(FVector(440.f, 0.f, 0.f)), Qa * FQuat(FRotator(-Up[s] * 0.5f, -Sy * Yaw[s] * 1.25f, 0.f)));
	}
	FVector Pt = Pb + Qb.RotateVector(FVector(-560.f, 0.f, 40.f));
	for (int32 k = 0; k < 6; ++k)
	{
		const float A = Ease(8 + k, Tail[k], TailRate) + (State == Dead ? 0.f : FMath::Sin(Clock * 1.3f - k * 0.5f) * 2.5f);
		const FQuat Q = Qb * FQuat(FRotator(0.f, TailYaw * (k + 1) + FMath::Sin(Clock * 0.8f - k * 0.4f) * 3.f, 0.f)) * FQuat(FRotator(A, 0.f, 0.f));
		Place(XTail + k, Pt, Q);
		Pt += Q.RotateVector(FVector(-330.f, 0.f, 0.f));
	}
	for (int32 k = 0; k < 8; ++k)
	{
		const float Sy = k % 2 ? -1.f : 1.f;
		const FVector Hp = Pc + Qc.RotateVector(FVector(HipX[k / 2], Sy * 250.f, -30.f));
		FVector D1, D2;
		Bones(Hp, Foot[k], 480.f, 820.f, FVector(0.f, Sy * 0.25f, 1.f), D1, D2);
		Place(XLegs + k * 2, Hp, FRotationMatrix::MakeFromXZ(D1, FVector::UpVector).ToQuat());
		Place(XLegs + k * 2 + 1, Hp + D1 * 480.f, FRotationMatrix::MakeFromXZ(D2, FVector(0.f, Sy, 0.3f)).ToQuat());
	}
}

// ---------------------------------------------------------------------------
// I COLPI E I PEZZI
// ---------------------------------------------------------------------------
int32 AEyeBeast::BlastPart(int32 I, const FVector& Local, float Radius)
{
	if (!Parts.IsValidIndex(I) || !Parts[I].Mesh || Parts[I].bGone) { return 0; }
	return Parts[I].Mesh->Blast(EyeBlocks::Where(Parts[I].Mesh).TransformPosition(Local), Radius + 0.37f, true);
}

int32 AEyeBeast::Blast(const FVector& World, float Radius, TArray<uint8>* Out)
{
	int32 Lost = 0;
	const uint16 R = (uint16)FMath::Clamp(FMath::RoundToInt(Radius), 30, 900);
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const FPart& Q = Parts[i];
		if (!Q.Mesh || Q.bGone || !Q.Mesh->GetVisibleFlag() || Q.Mesh->Cells.Num() == 0) { continue; }
		const FVector L = EyeBlocks::Where(Q.Mesh).InverseTransformPosition(World);
		if (Q.Box.ComputeSquaredDistanceToPoint(L) > FMath::Square((float)R)) { continue; }
		const int16 V[3] = { (int16)FMath::RoundToInt(L.X), (int16)FMath::RoundToInt(L.Y), (int16)FMath::RoundToInt(L.Z) };
		const int32 N = BlastPart(i, FVector(V[0], V[1], V[2]), R);
		if (N <= 0) { continue; }
		Lost += N;
		if (Out)
		{
			Out->Add((uint8)i);
			for (const int16 S : V) { Out->Add((uint8)(uint16(S) & 255)); Out->Add((uint8)(uint16(S) >> 8)); }
			Out->Add((uint8)(R & 255));
			Out->Add((uint8)(R >> 8));
		}
	}
	return Lost;
}

void AEyeBeast::NetBlastFromHost(const TArray<uint8>& Hits)
{
	if (State == Dead) { return; }
	for (int32 i = 0; i + 8 < Hits.Num(); i += 9)
	{
		auto Num = [&](int32 k) { return (uint16)(Hits[i + k] | (Hits[i + k + 1] << 8)); };
		BlastPart(Hits[i], FVector((int16)Num(1), (int16)Num(3), (int16)Num(5)), Num(7));
	}
	CheckParts();
}

void AEyeBeast::NetHit(const FVector& At, float Damage, AActor* By, bool bBlast)
{
	if (State == Dead || IsHiddenUnder() || !bBuilt) { return; }
	const float R = bBlast ? FMath::Clamp(Damage * 0.7f, 90.f, 320.f) : FMath::Clamp(45.f + Damage * 1.1f, 60.f, 200.f);
	// il punto debole: prima di staccare i cubetti
	bool bWeak = false;
	for (const FWeak& K : Weak)
	{
		if (Parts[K.Part].bGone) { continue; }
		bWeak |= FVector::Dist(EyeBlocks::Where(Parts[K.Part].Mesh).TransformPosition(K.At), At) < K.R + (bBlast ? R * 0.5f : 40.f);
	}
	TArray<uint8> Hits;
	const bool bNet = NetId != 0 && EyeNet::IsNet(this);
	const int32 Lost = Blast(At, R, bNet ? &Hits : nullptr);
	if (Lost <= 0 && bBlast) { return; }
	if (bNet && Hits.Num() > 0) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_BeastBlast(NetId, Hits); } }
	const float Took = Damage * (bWeak ? 3.f : 1.f) * (State == Tired ? 1.25f : 1.f);
	HP -= Took;
	// (Conquista) chi gli ha fatto piu' male
	if (const AEyeSurvivor* Who = Cast<AEyeSurvivor>(By); Who && Who->GetFaction() < 3) { HurtBy[Who->GetFaction()] += Took; }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, FVector::UpVector, bWeak ? 26 : 7, Blood[Kind], bWeak ? 1700.f : 800.f); if (bWeak) { FX->Flash(At, Blood[Kind], 18.f, 1400.f, 0.1f); } }
	if (bWeak && HurtT <= 0.f) { HurtT = 1.6f; Cry(1.35f, 0.7f); }
	CheckParts();
	if (HP <= 0.f) { Go(Dead); Die(); }
}

uint32 AEyeBeast::GoneMask() const
{
	uint32 M = 0;
	for (int32 i = 0; i < Parts.Num() && i < 32; ++i) { if (Parts[i].bGone) { M |= 1u << i; } }
	return M;
}

void AEyeBeast::CheckParts()
{
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		if (Parts[i].bCanLose && !Parts[i].bGone && Parts[i].Start > 0 && Parts[i].Mesh->Cells.Num() < Parts[i].Start * Parts[i].Hold) { Sever(i); }
	}
}

void AEyeBeast::Sever(int32 I)
{
	if (!Parts.IsValidIndex(I) || Parts[I].bGone) { return; }
	TArray<int32> Fam = { I };
	for (int32 n = 0; n < Fam.Num(); ++n) { for (int32 i = 0; i < Parts.Num(); ++i) { if (Parts[i].Parent == Fam[n] && !Parts[i].bGone) { Fam.AddUnique(i); } } }
	for (const int32 i : Fam)
	{
		FPart& Q = Parts[i];
		Q.bGone = Q.bFalling = true;
		Q.FallT = 0.f;
		Q.Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Q.Vel = (Q.Mesh->GetComponentLocation() - GetActorLocation()).GetSafeNormal2D() * 500.f + FVector(0.f, 0.f, 500.f);
		Q.Spin = FRotator(FMath::FRandRange(-50.f, 50.f), FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-50.f, 50.f));
	}
	Cry(1.5f);
	UE_LOG(LogTemp, Display, TEXT("EyeBeast: %s perde %d pezzi (il %d)"), NameOf(Kind), Fam.Num(), I);
}

void AEyeBeast::TickFalling(float Dt)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	for (FPart& Q : Parts)
	{
		if (!Q.bFalling || !W) { continue; }
		Q.FallT += Dt;
		const FTransform T = Q.Mesh->GetComponentTransform();
		const FVector C = T.TransformPosition(Q.Box.GetCenter());
		const float Half = FMath::Min3(Q.Box.GetExtent().X, Q.Box.GetExtent().Y, Q.Box.GetExtent().Z);
		if (Q.Vel.IsZero())
		{
			if (Q.FallT > 45.f) { Q.Mesh->AddWorldOffset(FVector(0.f, 0.f, -70.f * Dt)); }
			if (Q.FallT > 60.f) { Q.bFalling = false; Q.Mesh->SetVisibility(false); }
			continue;
		}
		Q.Vel.Z -= 980.f * Dt;
		Q.Mesh->SetWorldLocationAndRotation(T.GetLocation() + Q.Vel * Dt, T.GetRotation() * FQuat(Q.Spin * Dt));
		if (Q.Vel.Z < 0.f && C.Z - Half < W->GroundZ(C))
		{
			Q.Vel = FVector::ZeroVector;
			AEyeSurvivor::Shake(this, C, 0.5f, 5000.f);
			Dust(C - FVector(0.f, 0.f, Half), 5, 200.f);
		}
	}
}

bool AEyeBeast::PushBody(FVector& Center, float Radius) const
{
	if (IsHiddenUnder() || !bBuilt || FVector::DistSquared2D(GetActorLocation(), Center) > FMath::Square(11000.f + Radius)) { return false; }
	bool bAny = false;
	for (const FPart& Q : Parts)
	{
		if (!Q.Mesh || !Q.Mesh->GetVisibleFlag() || Q.Mesh->Cells.Num() == 0 || (Q.bFalling && !Q.Vel.IsZero())) { continue; }
		const FTransform T = Q.Mesh->GetComponentTransform();
		FVector L = T.InverseTransformPositionNoScale(Center);
		if (Q.Box.ComputeSquaredDistanceToPoint(L) >= Radius * Radius) { continue; }
		if (Radius < 180.f) { bAny |= EyeSolid::PushFromBlocks(Q.Mesh, Center, Radius); continue; }
		// una nave: basta la scatola della parte, un po' stretta
		const FVector O = Q.Box.GetCenter(), E = Q.Box.GetExtent() * 0.8f;
		FVector D = L - O;
		const FVector Cl(FMath::Clamp(D.X, -E.X, E.X), FMath::Clamp(D.Y, -E.Y, E.Y), FMath::Clamp(D.Z, -E.Z, E.Z));
		const float Dist = FVector::Dist(D, Cl);
		if (Dist >= Radius) { continue; }
		D = Dist > 1.f ? Cl + (D - Cl) / Dist * Radius : FVector(D.X, D.Y, E.Z + Radius);
		Center = T.TransformPositionNoScale(O + D);
		bAny = true;
	}
	return bAny;
}
