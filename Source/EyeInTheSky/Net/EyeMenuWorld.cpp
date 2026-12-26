// EYE IN THE SKY - (Claude di Simo) il pianeta della fazione dietro a chi si arruola: vedi EyeMenuWorld.h
#include "Net/EyeMenuWorld.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
	const TCHAR* const Side3[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
	const FVector SpotAt(-960.f, -70.f, 0.f);
	constexpr float CrashLong = 2.9f;
	constexpr float SpiderK = 1.55f;

	float Soft(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }

	/** Due ossa da H a T, col ginocchio verso l'alto. */
	void TwoBones(const FVector& H, const FVector& T, float A, float B, FVector& D1, FVector& D2)
	{
		FVector D = T - H;
		const float L = FMath::Clamp((float)D.Size(), FMath::Abs(A - B) + 1.f, (A + B) * 0.998f);
		D = D.GetSafeNormal(UE_SMALL_NUMBER, FVector(0, 0, -1));
		const FVector P = (FVector::UpVector - D * D.Z).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const float C = FMath::Clamp((A * A + L * L - B * B) / (2.f * A * L), -1.f, 1.f);
		D1 = D * C + P * FMath::Sqrt(1.f - C * C);
		D2 = (D * L - D1 * A).GetSafeNormal();
	}
}

AEyeMenuWorld::AEyeMenuWorld()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

AEyeMenuWorld* AEyeMenuWorld::Make(UWorld* World, const FVector& At)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeMenuWorld* W = World->SpawnActor<AEyeMenuWorld>(AEyeMenuWorld::StaticClass(), FTransform(At), SP);
	if (!W) { return nullptr; }
	for (int32 f = 0; f < 3; ++f) { W->Home.Add(W->Knot(W->Root, FVector::ZeroVector)); }
	return W;
}

FVector AEyeMenuWorld::GetSpot() const { return GetActorLocation() + SpotAt + FVector(0.f, 0.f, Now == 2 ? 10.f : 4.f); }

USceneComponent* AEyeMenuWorld::Knot(USceneComponent* Parent, const FVector& At)
{
	USceneComponent* C = NewObject<USceneComponent>(this);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(At);
	C->RegisterComponent();
	AddInstanceComponent(C);
	return C;
}

UStaticMeshComponent* AEyeMenuWorld::Put(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Scale, float Yaw, bool bLeft, bool bShadow)
{
	UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name));
	if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeMenuWorld: manca il modello %s"), Name); return nullptr; }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(SM);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(bShadow);
	M->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	M->SetRelativeScale3D(FVector(Scale, bLeft ? -Scale : Scale, Scale));
	M->SetForcedLodModel(1);
	M->RegisterComponent();
	AddInstanceComponent(M);
	return M;
}

UInstancedStaticMeshComponent* AEyeMenuWorld::Crowd(USceneComponent* Parent, const TCHAR* Name, int32 N, bool bShadow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetupAttachment(Parent);
	I->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_MENU_%s.SM_MENU_%s"), Name, Name)));
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetCastShadow(bShadow);
	I->RegisterComponent();
	AddInstanceComponent(I);
	for (int32 k = 0; k < N; ++k) { I->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.0001f))); }
	return I;
}

UPointLightComponent* AEyeMenuWorld::Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Parent);
	L->SetRelativeLocation(At);
	L->SetIntensity(Power);
	L->SetAttenuationRadius(Radius);
	L->SetLightColor(C);
	L->SetSourceRadius(30.f);
	L->SetCastShadows(false);
	L->RegisterComponent();
	AddInstanceComponent(L);
	return L;
}

void AEyeMenuWorld::Robot(USceneComponent* Parent, const TCHAR* F, float X, float Wide, float Speed, float Phase, bool bFloat)
{
	FWalker W;
	auto P = [&](USceneComponent* Par, const TCHAR* N, bool bLeft) { Put(Par, *FString::Printf(TEXT("GUN_%s_%s"), F, N), FVector::ZeroVector, 1.f, 0.f, bLeft); };
	W.Seat = Knot(Parent, FVector(X, 0.f, 440.f));
	P(W.Seat, TEXT("Bacino"), false);
	for (int32 s = 0; s < 2; ++s)
	{
		const bool bL = s == 0;
		W.Leg[s] = Knot(W.Seat, FVector(0.f, bL ? -95.f : 95.f, -10.f));
		P(W.Leg[s], TEXT("Coscia"), bL);
		W.Knee[s] = Knot(W.Leg[s], FVector(0.f, 0.f, -210.f));
		P(W.Knee[s], TEXT("Stinco"), bL);
		W.Ankle[s] = Knot(W.Knee[s], FVector(0.f, 0.f, -180.f));
		P(W.Ankle[s], TEXT("Piede"), bL);
	}
	W.Bust = Knot(W.Seat, FVector(0.f, 0.f, 40.f));
	P(W.Bust, TEXT("Busto"), false);
	P(Knot(W.Bust, FVector(10.f, 0.f, 235.f)), TEXT("Testa"), false);
	USceneComponent* R = Knot(W.Bust, FVector(0.f, 180.f, 175.f));
	P(R, TEXT("Braccio"), false);
	USceneComponent* Re = Knot(R, FVector(0.f, 0.f, -150.f));
	Re->SetRelativeRotation(FRotator(80.f, 0.f, 0.f));
	P(Re, TEXT("Avambraccio"), false);
	W.Arm = Knot(W.Bust, FVector(0.f, -180.f, 175.f));
	P(W.Arm, TEXT("Braccio"), true);
	P(Knot(W.Arm, FVector(0.f, 0.f, -150.f)), TEXT("Avambraccio"), true);
	W.X = X;
	W.Wide = Wide;
	W.Speed = Speed;
	W.Phase = Phase;
	W.bFloat = bFloat;
	Walkers[Parent == Home[0] ? 0 : 1].Add(W);
}

void AEyeMenuWorld::Jet(USceneComponent* Parent, const TCHAR* Name, float Scale)
{
	FJet J;
	J.Seat = Knot(Parent, FVector(0.f, 0.f, -4000.f));
	Put(J.Seat, Name, FVector::ZeroVector, Scale, 0.f, false, false);
	J.Long = 0.01f;
	Jets[Parent == Home[0] ? 0 : (Parent == Home[1] ? 1 : 2)].Add(J);
}

void AEyeMenuWorld::Man(USceneComponent* Parent, int32 Fac, int32 Job, const FVector& Mid, float Rad, float High, float Speed, float Phase)
{
	TUniquePtr<FMan> M = MakeUnique<FMan>();
	USceneComponent* Seat = Knot(Parent, Mid);
	M->Seat = Seat;
	M->Role = Job;
	M->Mid = Mid;
	M->Rad = Rad;
	M->High = High;
	M->Speed = Speed;
	M->Phase = Phase;
	M->Body.Build(this, Seat, Fac);
	Men[Fac].Add(MoveTemp(M));
}

void AEyeMenuWorld::Build(int32 Fac)
{
	bBuilt[Fac] = true;
	USceneComponent* H = Home[Fac];
	FRandomStream R(17 + Fac);
	// la scatola che tiene fuori il cielo vero
	for (int32 A = 0; A < 3; ++A)
	for (const float S : { -1.f, 1.f })
	{
		const float Half = 13500.f, T = 100.f;
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(H);
		EyeAssets::PutShape(M, TEXT("Cube"));
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		FVector At(0.f), Size(Half * 2.f + T * 2.f);
		At[A] = S * (Half + T * 0.5f);
		Size[A] = T;
		M->SetRelativeLocation(At);
		M->SetRelativeScale3D(Size / 100.f);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FLinearColor C = Fac == 0 ? FLinearColor(0.02f, 0.006f, 0.005f) : (Fac == 1 ? FLinearColor(0.035f, 0.045f, 0.065f) : FLinearColor(0.002f, 0.006f, 0.002f));
		M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Fac == 1 ? 0.15f : 0.f));
		M->SetCustomPrimitiveDataFloat(4, 1.f);
		M->SetCustomPrimitiveDataFloat(5, 0.f);
		M->RegisterComponent();
		AddInstanceComponent(M);
	}
	if (Fac == 0)
	{
		Put(H, TEXT("MENU_Terra"), FVector::ZeroVector);
		Put(H, TEXT("MENU_CieloR"), FVector::ZeroVector, 1.f, 0.f, false, false);
		Lamp(H, FVector(-7000.f, 0.f, 2400.f), FLinearColor(1.f, 0.42f, 0.27f), 1700000.f, 9000.f);
		// (Claude di Simo) luce da davanti: prima robot e carri erano sagome nere contro il cielo
		Lamp(H, FVector(-700.f, 1100.f, 1500.f), FLinearColor(1.f, 0.93f, 0.86f), 900000.f, 5200.f);
		Lamp(H, FVector(-900.f, -1300.f, 1100.f), FLinearColor(0.86f, 0.9f, 1.f), 520000.f, 4600.f);
		Lamp(H, FVector(900.f, 1700.f, 2300.f), FLinearColor(0.72f, 0.8f, 0.9f), 330000.f, 5200.f);
		Lamp(H, FVector(-2600.f, -1500.f, 1700.f), FLinearColor(0.75f, 0.7f, 0.66f), 170000.f, 3600.f);
		for (int32 k = 0; k < 3; ++k) { Pulse.Add(Lamp(H, FVector(-900.f - 1150.f * k, -1000.f, 880.f), FLinearColor(1.f, 0.62f, 0.4f), 32000.f, 1700.f)); }
		// i robot: uno fermo di guardia alla destra del soldato, due che passano dietro
		Robot(H, Side3[0], -1900.f, 0.f, 0.f, 0.f, false);
		Robot(H, Side3[0], -2900.f, 1700.f, 260.f, 0.1f, false);
		Robot(H, Side3[0], -4300.f, 2100.f, 240.f, 0.6f, false);
		auto Tank = [&](const FVector& At, float Yaw) { USceneComponent* Seat = Knot(H, At); Seat->SetRelativeRotation(FRotator(0.f, Yaw, 0.f)); for (const TCHAR* N : { TEXT("CAR_R_Scafo"), TEXT("CAR_R_Torretta"), TEXT("CAR_R_Cannone") }) { Put(Seat, N, FVector::ZeroVector); } };
		Tank(FVector(-1650.f, 330.f, 0.f), -24.f);
		Tank(FVector(-2500.f, 520.f, 0.f), -14.f);
		Tank(FVector(-3500.f, 660.f, 0.f), -8.f);
		Tank(FVector(-3300.f, -760.f, 0.f), 10.f);
		Put(H, TEXT("ARR_R_Rastrelliera"), FVector(-900.f, -330.f, 0.f), 1.f, 20.f);
		Put(H, TEXT("ARR_R_Casse"), FVector(-1330.f, 700.f, 0.f), 1.f, -30.f);
		Put(H, TEXT("TRN_Asta_R"), FVector(-1200.f, -420.f, 0.f));
		for (int32 k = 0; k < 6; ++k) { Man(H, 0, 0, FVector(-1550.f - 130.f * (k / 2), 95.f * (k % 2), 0.f), 900.f, 0.f, 210.f, 0.f); }
		for (int32 k = 0; k < 4; ++k) { Jet(H, TEXT("VOL_R_Caccia"), 1.f); }
	}
	else if (Fac == 1)
	{
		Put(H, TEXT("MENU_Corona"), FVector::ZeroVector);
		Put(H, TEXT("MENU_CieloO"), FVector::ZeroVector, 1.f, 0.f, false, false);
		Lamp(H, FVector(2500.f, -3800.f, 5200.f), FLinearColor(0.8f, 0.87f, 1.f), 3000000.f, 14000.f);
		Lamp(H, FVector(-4500.f, 3500.f, 3800.f), FLinearColor(0.55f, 0.68f, 0.9f), 1500000.f, 11000.f);
		Lamp(H, FVector(-500.f, 900.f, 1300.f), FLinearColor(0.92f, 0.95f, 1.f), 260000.f, 4200.f);
		Pulse.Add(Lamp(H, FVector(-1500.f, -500.f, 700.f), FLinearColor(0.7f, 0.85f, 1.f), 40000.f, 1800.f));
		Halo = Put(H, TEXT("MENU_Aureola"), FVector(-6800.f, -1100.f, 2050.f), 7.5f, 0.f, false, false);
		Robot(H, Side3[1], -2500.f, 0.f, 0.f, 0.f, true);
		for (int32 k = 0; k < 7; ++k) { Man(H, 1, 2, FVector(-2100.f - 260.f * k, -250.f + 150.f * (k % 3), 0.f), 420.f + 130.f * k, 330.f + 95.f * (k % 4), 210.f + 30.f * (k % 3), k * 0.9f); }
		for (int32 k = 0; k < 3; ++k) { Jet(H, TEXT("VOL_O_Caccia"), 1.f); }
		Plumes = Crowd(H, TEXT("Piuma"), 150, false);
		for (int32 k = 0; k < 150; ++k) { FBit B; B.P = FVector(R.FRandRange(-1500.f, -150.f), R.FRandRange(-620.f, 520.f), 0.f); B.Phase = R.FRand(); B.Speed = R.FRandRange(0.6f, 1.3f); B.Size = R.FRandRange(0.5f, 1.2f); PlumeBit.Add(B); }
	}
	else
	{
		Put(H, TEXT("MENU_Ossario"), FVector::ZeroVector);
		Lamp(H, FVector(-5300.f, 0.f, 1000.f), FLinearColor(0.55f, 0.85f, 0.38f), 620000.f, 7000.f);
		Lamp(H, FVector(500.f, 1100.f, 1200.f), FLinearColor(0.82f, 0.88f, 0.82f), 240000.f, 4200.f);
		Lamp(H, FVector(-900.f, 700.f, 1300.f), FLinearColor(0.85f, 0.95f, 0.8f), 520000.f, 5000.f);
		Lamp(H, FVector(-1900.f, -1000.f, 1300.f), FLinearColor(0.6f, 0.78f, 0.5f), 45000.f, 3000.f);
		Pulse.Add(Lamp(H, FVector(-1250.f, -470.f, 120.f), FLinearColor(0.3f, 1.f, 0.14f), 9000.f, 900.f));
		Pulse.Add(Lamp(H, FVector(-1300.f, 420.f, 120.f), FLinearColor(0.3f, 1.f, 0.14f), 9000.f, 900.f));
		Eggs = Crowd(H, TEXT("Uovo"), 64, true);
		for (int32 k = 0; k < 64; ++k)
		{
			FBit B;
			const float S = k % 5 < 3 ? -1.f : 1.f;
			B.P = FVector(R.FRandRange(-3600.f, -900.f), S * R.FRandRange(230.f, 780.f), -8.f);
			if (S > 0.f && B.P.X > -2100.f) { B.P.Y += 260.f; }   // davanti alla telecamera resta libero
			B.Size = R.FRandRange(0.55f, 1.35f);
			B.Yaw = R.FRandRange(0.f, 360.f);
			B.Phase = R.FRand();
			EggBit.Add(B);
		}
		Bugs = Crowd(H, TEXT("Insetto"), 110, true);
		for (int32 k = 0; k < 110; ++k) { FBit B; B.P = FVector(R.FRandRange(-2400.f, -250.f), R.FRandRange(-600.f, 600.f), 0.f); B.Yaw = R.FRandRange(0.f, 360.f); B.Size = R.FRandRange(1.f, 3.4f); B.Speed = R.FRandRange(70.f, 190.f); B.Phase = R.FRand(); BugBit.Add(B); }
		// il ragno gigante: corpo, addome, testa, otto zampe
		for (const TCHAR* N : { TEXT("COL_V_Corpo"), TEXT("COL_V_Addome"), TEXT("COL_V_Testa") }) { USceneComponent* C = Knot(H, FVector::ZeroVector); Put(C, N, FVector::ZeroVector, SpiderK / 4.6f); Bone.Add(C); }
		for (int32 k = 0; k < 8; ++k) { for (const TCHAR* N : { TEXT("COL_V_Femore"), TEXT("COL_V_Tibia") }) { USceneComponent* C = Knot(H, FVector::ZeroVector); Put(C, N, FVector::ZeroVector, SpiderK / 4.6f, 0.f, k >= 4); Bone.Add(C); } }
		Man(H, 2, 1, FVector(-1750.f, 0.f, 6.f), 520.f, 0.f, 170.f, 0.2f);
		Man(H, 2, 1, FVector(-2300.f, 0.f, 6.f), 600.f, 0.f, 190.f, 0.7f);
		for (int32 k = 0; k < 2; ++k) { Jet(H, TEXT("VOL_V_Caccia"), 0.6f); }
	}
	UE_LOG(LogTemp, Display, TEXT("EyeMenuWorld: pronto il mondo %d, %d soldati, %d robot"), Fac, Men[Fac].Num(), Walkers[Fac].Num());
}

void AEyeMenuWorld::Open(int32 Fac, bool bCrash, const float* PosterY)
{
	if (Fac != Now)
	{
		if (Fac >= 0 && !bBuilt[Fac]) { Build(Fac); }
		for (int32 f = 0; f < 3; ++f) { Home[f]->SetVisibility(f == Fac, true); }
		Now = Fac;
		Kick = 0.f;
	}
	if (Fac < 0) { if (Wall) { Wall->SetVisibility(false); } for (UStaticMeshComponent* M : Sheets) { if (M) { M->SetVisibility(false); } } return; }
	if (!Wall)
	{
		Wall = Crowd(Root, TEXT("Concio"), 24 * 8, true);
		static const TCHAR* N[3] = { TEXT("MENU_Manifesto_R"), TEXT("MENU_Manifesto_O"), TEXT("MENU_Manifesto_V") };
		for (int32 f = 0; f < 3; ++f) { Sheets.Add(Put(Root, N[f], FVector::ZeroVector)); }
	}
	Wall->SetVisibility(bCrash);
	for (UStaticMeshComponent* M : Sheets) { if (M) { M->SetVisibility(bCrash); } }
	if (!bCrash) { Crash = 99.f; return; }
	// IL MURO: i pezzi al loro posto, ognuno sa quando e dove volera'
	Crash = 0.f;
	bBoomed = false;
	BlastY = PosterY[Fac];
	FRandomStream R(FMath::Rand());
	Chunks.Reset();
	for (int32 j = 0; j < 8; ++j)
	for (int32 i = 0; i < 24; ++i)
	{
		FChunk C;
		C.P = FVector(0.f, (i - 11.5f) * 62.f, 26.f + 52.f * j);
		const FVector D = C.P - FVector(-170.f, BlastY, 130.f);
		const float Far = float(D.Size());
		C.Wait = 0.5f + (Far - 170.f) / 2100.f;
		C.V = D.GetSafeNormal() * (1250.f / (0.75f + Far / 420.f)) * R.FRandRange(0.7f, 1.35f) + FVector(0.f, 0.f, R.FRandRange(60.f, 300.f));
		C.Spin = FRotator(R.FRandRange(-320.f, 320.f), R.FRandRange(-200.f, 200.f), R.FRandRange(-320.f, 320.f));
		// ai lati resta in piedi un moncone
		C.bStay = FMath::Abs(C.P.Y - BlastY) > 470.f + R.FRandRange(-60.f, 60.f) && C.P.Z < 330.f - R.FRandRange(0.f, 190.f);
		if (j == 7 && R.FRand() < 0.4f) { C.P.Z = -900.f; C.bStay = true; }
		Chunks.Add(C);
	}
	for (int32 f = 0; f < 3; ++f)
	{
		SheetMove[f] = FChunk();
		SheetMove[f].P = FVector(10.f, PosterY[f], 42.f);
		SheetMove[f].Wait = 0.5f + FMath::Abs(PosterY[f] - BlastY) / 2100.f;
		SheetMove[f].V = FVector(R.FRandRange(300.f, 480.f), (PosterY[f] - BlastY) * 1.9f + (f == Fac ? -420.f : 0.f) + R.FRandRange(-160.f, 160.f), R.FRandRange(260.f, 460.f));
		SheetMove[f].Spin = FRotator(R.FRandRange(-190.f, 190.f), R.FRandRange(-90.f, 90.f), R.FRandRange(-150.f, 150.f));
	}
}

void AEyeMenuWorld::React()
{
	if (Now < 0 || Crash < CrashLong) { return; }
	Kick = 1.f;
	UEyeSfx* S = UEyeSfx::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (Now == 0)
	{
		// il robot di guardia pesta il piede
		Shake = FMath::Max(Shake, 0.5f);
		if (FX) { FX->Smoke(GetActorLocation() + FVector(-1850.f, -480.f, 30.f), 5, 120.f, FLinearColor(0.3f, 0.25f, 0.22f), 1.8f, 60.f); }
		if (S) { S->Play2D(TEXT("explosion_far"), 0.16f, 0.6f); }
	}
	else if (S) { S->Play2D(Now == 1 ? TEXT("heal") : TEXT("eye_whisper"), 0.2f, Now == 1 ? 1.2f : 2.f); }
}

void AEyeMenuWorld::TickWall(float Dt)
{
	if (!Wall || Crash > 14.f) { return; }
	const float Was = Crash;
	Crash += Dt;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector At = GetActorLocation();
	if (Was < 0.12f && Crash >= 0.12f)
	{
		// prima le crepe e la polvere
		if (FX) { FX->Smoke(At + FVector(25.f, BlastY, 150.f), 3, 60.f, FLinearColor(0.35f, 0.31f, 0.28f), 1.2f, 20.f); FX->Sparks(At + FVector(20.f, BlastY, 170.f), FVector::ForwardVector, 16, FLinearColor(1.f, 0.7f, 0.4f), 500.f); }
		Shake = 0.3f;
	}
	if (!bBoomed && Crash >= 0.5f)
	{
		bBoomed = true;
		Shake = 1.f;
		if (FX)
		{
			FX->Fireball(At + FVector(-90.f, BlastY, 150.f), 120.f);
			FX->Flash(At + FVector(120.f, BlastY, 190.f), Now == 2 ? FLinearColor(0.5f, 1.f, 0.3f) : (Now == 1 ? FLinearColor(0.85f, 0.93f, 1.f) : FLinearColor(1.f, 0.6f, 0.3f)), 130.f, 2400.f, 0.5f);
			FX->Debris(At + FVector(30.f, BlastY, 160.f), FLinearColor(0.2f, 0.11f, 0.08f), 26, FVector(420.f, 0.f, 200.f), 620.f, 15.f);
			for (int32 k = -3; k <= 3; ++k) { FX->Smoke(At + FVector(-20.f, BlastY + k * 130.f, 60.f + 50.f * (k & 1)), 2, 130.f, FLinearColor(0.4f, 0.36f, 0.33f), 2.4f, 40.f); }
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("explosion_near"), 0.6f, 0.8f); }
	}
	TArray<FTransform> T;
	T.Reserve(Chunks.Num());
	auto Fly = [&](FChunk& C, float Floor)
	{
		if (C.bStay || Crash < C.Wait) { return; }
		C.V.Z -= 980.f * Dt;
		C.P += C.V * Dt;
		C.R += C.Spin * Dt;
		if (C.P.Z < Floor && C.V.Z < 0.f && C.P.Z > -200.f)
		{
			C.P.Z = Floor;
			C.V = FVector(C.V.X * 0.45f, C.V.Y * 0.45f, -C.V.Z * 0.24f);
			C.Spin *= 0.35f;
			if (C.V.SizeSquared() < 900.f) { C.V = FVector::ZeroVector; C.Spin = FRotator::ZeroRotator; }
		}
	};
	for (FChunk& C : Chunks)
	{
		Fly(C, 16.f);
		const float Tr = Crash < C.Wait && Crash > 0.12f ? 1.6f : 0.f;
		T.Emplace(C.R.Quaternion(), C.P + FVector(FMath::FRandRange(0.f, Tr), 0.f, 0.f), FVector::OneVector);
	}
	Wall->BatchUpdateInstancesTransforms(0, T, false, true, true);
	for (int32 f = 0; f < 3 && Sheets.IsValidIndex(f); ++f)
	{
		// i fogli volano come carta: cadono piano e sbandano
		FChunk& C = SheetMove[f];
		if (Crash >= C.Wait) { C.V.Z += 620.f * Dt; C.V *= FMath::Exp(-0.7f * Dt); }
		Fly(C, 6.f);
		if (Sheets[f]) { Sheets[f]->SetRelativeLocationAndRotation(C.P, C.R); }
	}
}

void AEyeMenuWorld::TickSpider(float Dt)
{
	if (Bone.Num() < 19) { return; }
	// cammina avanti e indietro in fondo alla sala; quando il personaggio cambia si alza e guarda
	constexpr float K = SpiderK, A = 300.f * K, B = 470.f * K, Cycle = 620.f;
	const float Go = Age * 0.085f, Y = 120.f + 620.f * FMath::Sin(Go), Dir = FMath::Cos(Go);
	const float Yaw = 90.f * FMath::Clamp(Dir * 3.f, -1.f, 1.f);
	const FVector Me(-3700.f, Y, 0.f);
	const FQuat Q(FRotator(0.f, Yaw, 0.f));
	const float Phase = 620.f * FMath::Sin(Go) / Cycle * (Dir >= 0.f ? 1.f : -1.f);
	auto Set = [&](int32 I, const FVector& L, const FQuat& R) { Bone[I]->SetRelativeLocationAndRotation(Me + Q.RotateVector(L), Q * R); };
	const FVector Pb(0.f, 0.f, 300.f * K + 14.f * FMath::Sin(Age * 1.3f) + 120.f * Kick);
	const FQuat Qb(FRotator(2.f * FMath::Sin(Age * 1.1f) + 9.f * Kick, 0.f, 1.5f * FMath::Sin(Age * 0.9f)));
	Set(0, Pb, Qb);
	Set(1, Pb + Qb.RotateVector(FVector(-140.f, 0.f, 10.f) * K), Qb * FQuat(FRotator(8.f + 2.f * FMath::Sin(Age * 1.7f), 0.f, 0.f)));
	Set(2, Pb + Qb.RotateVector(FVector(150.f, 0.f, 8.f) * K), Qb * FQuat(FRotator(-6.f, FMath::Clamp(-Yaw, -55.f, 55.f) * (0.35f + 0.65f * Kick), 0.f)));
	static const float LegYaw[4] = { 52.f, 18.f, -18.f, -52.f };
	for (int32 i = 0; i < 8; ++i)
	{
		const int32 k = i % 4;
		const float Sy = i < 4 ? 1.f : -1.f;
		const FVector Hip = FVector(105.f - 68.f * k, Sy * 120.f, -6.f) * K;
		const float Ph = FMath::Frac(FMath::Frac(Phase + ((k + i / 4) % 2) * 0.5f + k * 0.04f) + 1.f);
		constexpr float Duty = 0.66f;
		float X = 1.f - 2.f * Ph / Duty, Up = 0.f;
		if (Ph >= Duty) { const float U = (Ph - Duty) / (1.f - Duty); X = -1.f + 2.f * FMath::SmoothStep(0.f, 1.f, U); Up = FMath::Sin(PI * U); }
		FVector Foot = FVector(Hip.X, Hip.Y, 0.f) + FRotator(0.f, Sy * (90.f - LegYaw[k]), 0.f).Vector() * 410.f * K;
		Foot.X += X * Cycle * Duty * 0.5f;
		Foot.Z = Up * 150.f;
		const FVector H = Pb + Qb.RotateVector(Hip);
		FVector D1, D2;
		TwoBones(H, Foot, A, B, D1, D2);
		Set(3 + i * 2, H, FRotationMatrix::MakeFromXZ(D1, FVector::UpVector).ToQuat());
		Set(4 + i * 2, H + D1 * A, FRotationMatrix::MakeFromXZ(D2, FVector(D2.X, D2.Y, 0.f).GetSafeNormal() + FVector(0.f, 0.f, 0.2f)).ToQuat());
	}
}

void AEyeMenuWorld::Tick(float Dt)
{
	Super::Tick(Dt);
	if (Now < 0) { return; }
	Dt = FMath::Min(Dt, 0.1f);
	Age += Dt;
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 1.5f);
	Shake = FMath::FInterpTo(Shake, 0.f, Dt, 2.6f);
	TickWall(Dt);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FVector Me = GetActorLocation();

	// ---- i robot
	for (int32 n = 0; n < Walkers[Now].Num(); ++n)
	{
		FWalker& W = Walkers[Now][n];
		const bool bWalk = W.Speed > 1.f;
		const float Turn = bWalk ? W.Wide / W.Speed : 1.f;
		const float C = FMath::Frac(Age / (Turn * 4.f) + W.Phase);           // un giro: di la' e ritorno
		const float Y = bWalk ? W.Wide * (C < 0.5f ? 4.f * C - 1.f : 3.f - 4.f * C) : -520.f;
		W.Yaw = FMath::FInterpTo(W.Yaw, bWalk ? (C < 0.5f ? 90.f : -90.f) : (W.bFloat ? 8.f : 12.f), Dt, 2.f);
		const float Ph = Age * 2.6f + W.Phase * 7.f;
		float Low = 0.f;
		for (int32 s = 0; s < 2; ++s)
		{
			FRotator Hip(0.f), Knee(0.f), Ankle(0.f);
			if (W.bFloat) { Hip.Pitch = s == 0 ? -9.f : 6.f; Knee.Pitch = -26.f - 3.f * FMath::Sin(Age); Ankle.Pitch = -30.f; }
			else
			{
				const EyeMotion::FStep St = EyeMotion::Step(Ph + (s == 0 ? 0.f : PI));
				const float Lift = bWalk ? St.Lift * 64.f : (s == 0 ? 95.f * FMath::Sin(PI * FMath::Clamp(Kick * 1.4f - 0.4f, 0.f, 1.f)) : 0.f);
				const EyeMotion::FLeg L = EyeMotion::Solve(bWalk ? 170.f * St.Reach : 0.f, 372.f - Lift, 210.f, 180.f);
				Hip.Pitch = L.Hip; Knee.Pitch = L.Knee; Ankle.Pitch = L.Ankle;
				Low = 18.f;
			}
			W.Leg[s]->SetRelativeRotation(Hip);
			W.Knee[s]->SetRelativeRotation(Knee);
			W.Ankle[s]->SetRelativeRotation(Ankle);
		}
		const float Bob = bWalk ? 7.f * FMath::Cos(Ph * 2.f) : 2.f * FMath::Sin(Age * 0.9f);
		W.Seat->SetRelativeLocationAndRotation(FVector(W.X, Y, (W.bFloat ? 560.f + 34.f * FMath::Sin(Age * 0.7f) - 160.f * Kick : 440.f - Low + Bob)), FRotator(bWalk ? -3.f : 0.f, W.Yaw, bWalk ? 1.5f * FMath::Sin(Ph) : 0.f));
		W.Bust->SetRelativeRotation(FRotator(0.f, bWalk ? 5.f * FMath::Sin(Ph) : 16.f * FMath::Sin(Age * 0.32f) * (1.f - Kick), 0.f));
		W.Arm->SetRelativeRotation(FRotator(bWalk ? 22.f * FMath::Sin(Ph) : 4.f * FMath::Sin(Age * 0.8f), 0.f, -7.f));
	}

	// ---- i soldati, gli angeli
	for (TUniquePtr<FMan>& MP : Men[Now])
	{
		FMan& M = *MP;
		USceneComponent* Seat = M.Seat.Get();
		if (!Seat || !M.Body.IsBuilt()) { continue; }
		FEyeAvatarIn A;
		A.Gun = 1;
		FVector P = M.Mid;
		float Yaw = 0.f;
		if (M.Role == 2)
		{
			const float G = Age * M.Speed / M.Rad + M.Phase;
			P += FVector(M.Rad * 0.8f * FMath::Cos(G), M.Rad * FMath::Sin(G), M.High + 60.f * FMath::Sin(Age * 0.8f + M.Phase));
			Yaw = FMath::RadiansToDegrees(FMath::Atan2(M.Rad * FMath::Cos(G), -M.Rad * 0.8f * FMath::Sin(G)));
			A.bAir = true;
		}
		else
		{
			const float Long = M.Rad * 2.f / M.Speed, C = FMath::Frac(Age / (Long * 2.f) + M.Phase);
			P.Y += M.Rad * (C < 0.5f ? 4.f * C - 1.f : 3.f - 4.f * C);
			Yaw = C < 0.5f ? 90.f : -90.f;
			A.Speed = M.Speed;
			A.LocalVelocity = FVector(M.Speed, 0.f, 0.f);
		}
		Seat->SetRelativeLocationAndRotation(P, FRotator(0.f, Yaw, 0.f));
		M.Body.Tick(Dt, A);
	}

	// ---- quelli che passano in cielo
	for (FJet& J : Jets[Now])
	{
		J.Age += Dt;
		if (J.Age >= J.Long)
		{
			J.Age = 0.f;
			J.Long = Now == 2 ? FMath::FRandRange(7.f, 11.f) : FMath::FRandRange(4.f, 9.f);
			const float S = FMath::RandBool() ? 1.f : -1.f, W = Now == 2 ? 1300.f : 6000.f;
			J.A = FVector(FMath::FRandRange(-6500.f, -3200.f), S * W, FMath::FRandRange(900.f, Now == 2 ? 1300.f : 2400.f));
			J.B = FVector(FMath::FRandRange(-6000.f, -2400.f), -S * W, FMath::FRandRange(900.f, Now == 2 ? 1300.f : 2400.f));
		}
		const float K = J.Age / J.Long;
		const FRotator D = (J.B - J.A).Rotation();
		J.Seat->SetRelativeLocationAndRotation(FMath::Lerp(J.A, J.B, K) + FVector(0.f, 0.f, 160.f * FMath::Sin(K * 6.f)), FRotator(D.Pitch, D.Yaw, 22.f * FMath::Sin(K * 6.f)));
	}

	PuffT -= Dt;
	const bool bPuff = PuffT <= 0.f;
	if (bPuff) { PuffT = 0.35f; }
	if (Now == 0)
	{
		for (int32 k = 0; k < Pulse.Num() && k < 3; ++k) { if (Pulse[k]->GetAttachParent() == Home[0]) { Pulse[k]->SetIntensity(32000.f * (FMath::Frac(Age * 0.31f + k * 0.37f) < 0.03f ? 0.3f : 1.f)); } }
		if (bPuff && FX) { FX->Sparks(Me + FVector(FMath::FRandRange(-2600.f, -900.f), FMath::FRandRange(-800.f, 800.f), 700.f), FVector(0.f, 0.f, -1.f), 2, FLinearColor(1.f, 0.42f, 0.12f), 120.f); }
	}
	else if (Now == 1)
	{
		if (Halo) { Halo->SetRelativeRotation(FRotator(0.f, 0.f, Age * 2.2f)); Halo->SetRelativeScale3D(FVector(7.5f * (1.f + 0.05f * Kick))); }
		TArray<FTransform> T;
		for (int32 k = 0; k < PlumeBit.Num(); ++k)
		{
			FBit& B = PlumeBit[k];
			B.Phase = FMath::Frac(B.Phase + Dt * B.Speed * (0.075f + 0.12f * Kick));
			const float Sw = Age * B.Speed + k;
			// una parte cade sempre, il resto solo quando il personaggio cambia
			const float On = (k % 4 == 0 ? 1.f : FMath::Clamp(Kick * 2.f, 0.f, 1.f)) * FMath::Clamp((1.f - B.Phase) * 12.f, 0.f, 1.f) * FMath::Clamp(B.Phase * 12.f, 0.f, 1.f);
			T.Emplace(FRotator(24.f * FMath::Sin(Sw * 1.3f), Sw * 35.f, 38.f * FMath::Cos(Sw)).Quaternion(), B.P + FVector(24.f * FMath::Cos(Sw), 44.f * FMath::Sin(Sw), 620.f * (1.f - B.Phase)), FVector(FMath::Max(0.0001f, B.Size * On)));
		}
		if (Plumes) { Plumes->BatchUpdateInstancesTransforms(0, T, false, true, true); }
	}
	else
	{
		TickSpider(Dt);
		TArray<FTransform> T;
		for (const FBit& B : EggBit)
		{
			const float Beat = FMath::Pow(FMath::Max(0.f, FMath::Sin(Age * 1.5f + B.Phase * 6.28f)), 6.f);
			const float W = B.Size * (1.f + 0.05f * Beat + 0.2f * Kick);
			T.Emplace(FRotator(0.f, B.Yaw, 3.f * FMath::Sin(Age * 11.f + B.Phase * 20.f) * (0.2f * Beat + Kick)).Quaternion(), B.P, FVector(W, W, B.Size * (1.f - 0.04f * Beat + 0.08f * Kick)));
		}
		if (Eggs) { Eggs->BatchUpdateInstancesTransforms(0, T, false, true, true); }
		T.Reset();
		for (int32 k = 0; k < BugBit.Num(); ++k)
		{
			FBit& B = BugBit[k];
			B.Yaw += Dt * 70.f * FMath::PerlinNoise1D(Age * 0.8f + k * 3.7f);
			const float Go = B.Speed * (FMath::PerlinNoise1D(Age * 0.5f + k * 9.1f) > -0.15f ? 1.f : 0.f) * (1.f + 2.f * Kick);
			B.P += FRotator(0.f, B.Yaw, 0.f).Vector() * Go * Dt;
			// non sotto ai piedi di chi si arruola, e non oltre la sala
			if (B.P.X > -200.f || B.P.X < -2700.f || FMath::Abs(B.P.Y) > 700.f) { B.Yaw = float((FVector(-1300.f, 0.f, 0.f) - B.P).Rotation().Yaw); }
			if (FVector::DistSquared2D(B.P, SpotAt) < 8100.f) { B.Yaw = float((B.P - SpotAt).Rotation().Yaw); }
			T.Emplace(FRotator(0.f, B.Yaw + 5.f * FMath::Sin(Age * 26.f + k), 0.f).Quaternion(), B.P + FVector(0.f, 0.f, 10.f), FVector(B.Size));
		}
		if (Bugs) { Bugs->BatchUpdateInstancesTransforms(0, T, false, true, true); }
		for (UPointLightComponent* L : Pulse) { if (L && L->GetAttachParent() == Home[2]) { L->SetIntensity(7000.f + 5000.f * FMath::Sin(Age * 1.5f) + 26000.f * Kick); } }
		if (bPuff && FX) { FX->Smoke(Me + FVector(FMath::FRandRange(-3200.f, -1300.f), FMath::FRandRange(-700.f, 700.f), 30.f), 1, 190.f, FLinearColor(0.16f, 0.26f, 0.12f), 4.f, 22.f); }
	}

	// ---- LA TELECAMERA: ferma davanti al muro, poi passa nel buco e si ferma sul soldato
	const FVector A0(735.f, 0.f, 190.f), L0 = FVector(0.f, 0.f, 172.f) - A0;
	const FVector A1 = SpotAt + FVector(310.f, 115.f + 6.f * FMath::Sin(Age * 0.23f), 128.f), L1(-640.f, 36.f, 0.f);
	const float K = Soft(0.95f, CrashLong, Crash);
	Pos = FMath::Lerp(A0 + FVector(0.f, BlastY * 0.5f * Soft(0.f, 0.5f, Crash) * (1.f - K), 0.f), A1, K);
	if (K > 0.f && K < 1.f) { Pos.Y = FMath::Lerp(BlastY * 0.5f * (1.f - K), (float)A1.Y, K); }
	Look = FMath::Lerp(L0 + FVector(0.f, BlastY * 0.3f, 0.f), L1, K);
	Pos += FVector(FMath::PerlinNoise1D(Age * 17.f), FMath::PerlinNoise1D(Age * 18.f + 7.f), FMath::PerlinNoise1D(Age * 19.f + 3.f)) * 24.f * Shake;
}
