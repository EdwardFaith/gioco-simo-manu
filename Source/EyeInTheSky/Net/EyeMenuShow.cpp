// EYE IN THE SKY - (Claude di Simo) le scene vive dei menu: vedi EyeMenuShow.h
#include "Net/EyeMenuShow.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

#include "Net/EyeMenuGround.inl"

namespace
{
	const FVector FrontAt(0.f, -21000.f, 0.f);   // la strada in guerra, lontana dalle altre scatole
	constexpr int32 NBugs = 130, NPlumes = 70;
	const FLinearColor TraceOf[3] = { FLinearColor(1.f, 0.28f, 0.1f), FLinearColor(0.8f, 0.9f, 1.f), FLinearColor(0.35f, 1.f, 0.2f) };
}

AEyeMenuShow::AEyeMenuShow()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	War = CreateDefaultSubobject<USceneComponent>(TEXT("War"));
	War->SetupAttachment(Root);
	War->SetRelativeLocation(FrontAt);
	Posters = CreateDefaultSubobject<USceneComponent>(TEXT("Posters"));
	Posters->SetupAttachment(Root);
}

AEyeMenuShow* AEyeMenuShow::Make(UWorld* World, const FVector& At)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World->SpawnActor<AEyeMenuShow>(AEyeMenuShow::StaticClass(), FTransform(At), SP);
}

UStaticMeshComponent* AEyeMenuShow::Put(USceneComponent* Parent, const TCHAR* Name, const FVector& At, float Long, float Yaw, bool bShadow)
{
	UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_%s.SM_%s"), Name, Name));
	if (!SM) { UE_LOG(LogTemp, Warning, TEXT("EyeMenuShow: manca il modello %s"), Name); return nullptr; }
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(SM);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(bShadow);
	// Long: quanto dev'essere lungo il lato piu' grande (0 = com'e')
	const float Big = float(SM->GetBounds().BoxExtent.GetMax()) * 2.f;
	const float S = Long > 0.f && Big > 1.f ? Long / Big : 1.f;
	M->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	M->SetRelativeScale3D(FVector(S));
	M->SetForcedLodModel(1);
	M->RegisterComponent();
	AddInstanceComponent(M);
	return M;
}

UInstancedStaticMeshComponent* AEyeMenuShow::Crowd(const TCHAR* Name, int32 N)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetupAttachment(Posters);
	I->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Modelli/SM_MENU_%s.SM_MENU_%s"), Name, Name)));
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetCastShadow(true);
	I->RegisterComponent();
	AddInstanceComponent(I);
	for (int32 k = 0; k < N; ++k) { I->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.0001f))); }
	return I;
}

UPointLightComponent* AEyeMenuShow::Lamp(USceneComponent* Parent, const FVector& At, const FLinearColor& C, float Power, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Parent);
	L->SetRelativeLocation(At);
	L->SetIntensity(Power);
	L->SetAttenuationRadius(Radius);
	L->SetLightColor(C);
	L->SetSourceRadius(20.f);
	L->SetCastShadows(false);
	L->RegisterComponent();
	AddInstanceComponent(L);
	return L;
}

FVector AEyeMenuShow::Ground(float X, float Y) const
{
	const float U = FMath::Clamp((X + 5600.f) / 100.f, 0.f, 70.99f), V = FMath::Clamp((Y + 1500.f) / 100.f, 0.f, 29.99f);
	const int32 I = FMath::FloorToInt(U), J = FMath::FloorToInt(V);
	const float A = FMath::Lerp((float)FrontZ[I][J], (float)FrontZ[I + 1][J], U - I), B = FMath::Lerp((float)FrontZ[I][J + 1], (float)FrontZ[I + 1][J + 1], U - I);
	return FVector(X, Y, FMath::Lerp(A, B, V - J) + 12.f);
}

// ----------------------------------------------------------------------
// LA GUERRA
// ----------------------------------------------------------------------
void AEyeMenuShow::BuildWar()
{
	bWarBuilt = true;
	// la scatola buia che tiene fuori il giorno
	for (int32 A = 0; A < 3; ++A)
	for (const float S : { -1.f, 1.f })
	{
		const float H = 9000.f, T = 100.f;
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
		M->SetupAttachment(War);
		EyeAssets::PutShape(M, TEXT("Cube"));
		M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		FVector At(0.f), Size(H * 2.f + T * 2.f);
		At[A] = S * (H + T * 0.5f);
		Size[A] = T;
		M->SetRelativeLocation(At);
		M->SetRelativeScale3D(Size / 100.f);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCustomPrimitiveDataVector4(0, FVector4(0.004f, 0.006f, 0.011f, 0.f));
		M->SetCustomPrimitiveDataFloat(4, 1.f);
		M->SetCustomPrimitiveDataFloat(5, 0.f);
		M->RegisterComponent();
		AddInstanceComponent(M);
	}
	Put(War, TEXT("MENU_Fronte"), FVector::ZeroVector, 0.f, 0.f);
	Put(War, TEXT("MENU_Cielo"), FVector::ZeroVector, 0.f, 0.f, false);
	// la luce: la luna di taglio, le braci in fondo, i fuochi ai lati
	Lamp(War, FVector(1200.f, 1900.f, 2600.f), FLinearColor(0.45f, 0.6f, 1.f), 330000.f, 6500.f);
	Lamp(War, FVector(-2600.f, -1200.f, 2300.f), FLinearColor(0.5f, 0.62f, 1.f), 210000.f, 5200.f);
	Lamp(War, FVector(-4800.f, 0.f, 700.f), FLinearColor(1.f, 0.36f, 0.12f), 500000.f, 4200.f);
	for (const FVector2D& F : { FVector2D(-260, -660), FVector2D(-1050, 640), FVector2D(-1850, -600), FVector2D(-2900, 520), FVector2D(420, 690) })
	{
		FireAt.Add(Ground(float(F.X), float(F.Y)));
		Fires.Add(Lamp(War, FireAt.Last() + FVector(0.f, 0.f, 130.f), FLinearColor(1.f, 0.42f, 0.13f), 26000.f, 1500.f));
	}
	// i mezzi
	auto Tank = [this](const TCHAR* F, const FVector& At, float Yaw)
	{
		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetupAttachment(War);
		Seat->SetRelativeLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		Seat->RegisterComponent();
		AddInstanceComponent(Seat);
		for (const TCHAR* N : { TEXT("Scafo"), TEXT("Torretta"), TEXT("Cannone") }) { Put(Seat, *FString::Printf(TEXT("CAR_%s_%s"), F, N), FVector::ZeroVector, 0.f, 0.f); }
		Turrets.Add(Seat);
	};
	Tank(TEXT("R"), Ground(-420.f, -560.f), 176.f);
	Tank(TEXT("V"), Ground(-3000.f, -260.f), 12.f);
	Tank(TEXT("O"), Ground(-2350.f, 560.f), -8.f);
	for (int32 k = 0; k < 2; ++k) { if (UStaticMeshComponent* Bags = Put(War, TEXT("TRN_Sacchi"), Ground(-560.f, -330.f + 520.f * k) - FVector(0.f, 0.f, 24.f), 0.f, 180.f + 9.f * (k ? 1.f : -1.f))) { Bags->SetRelativeScale3D(FVector(0.75f, 0.62f, 0.55f)); } }
	Put(War, TEXT("TRN_Asta_R"), Ground(-300.f, -190.f), 0.f, 160.f);
	Put(War, TEXT("TRN_Asta_V"), Ground(-2500.f, 100.f), 0.f, 0.f);

	auto Man = [this](int32 Fac, int32 Job, const FVector2D& From, const FVector2D& To, float Speed, float Phase)
	{
		TUniquePtr<FMan> M = MakeUnique<FMan>();
		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetupAttachment(War);
		Seat->RegisterComponent();
		AddInstanceComponent(Seat);
		M->Seat = Seat;
		M->Fac = Fac;
		M->Role = Job;
		M->From = FVector(From.X, From.Y, 0.f);
		M->To = FVector(To.X, To.Y, 0.f);
		M->Speed = Speed;
		M->Phase = Phase;
		M->Go = Phase;
		M->Next = FMath::FRandRange(0.3f, 2.f);
		M->Body.Build(this, Seat, Fac);
		Men.Add(MoveTemp(M));
	};
	// i Seguaci tengono la barricata e ne arrivano altri di corsa
	Man(0, 0, { -455.f, -345.f }, { -2600.f, -200.f }, 0.f, 0.f);
	Man(0, 0, { -470.f, -120.f }, { -2600.f, 100.f }, 0.f, 0.3f);
	Man(0, 0, { -440.f, 90.f }, { -2600.f, 260.f }, 0.f, 0.6f);
	Man(0, 0, { -180.f, -430.f }, { -2200.f, -400.f }, 0.f, 0.2f);
	Man(0, 1, { 900.f, -250.f }, { -900.f, -200.f }, 470.f, 0.1f);
	Man(0, 1, { 1100.f, 60.f }, { -1000.f, 260.f }, 500.f, 0.62f);
	// i Fnord caricano
	Man(2, 1, { -3600.f, -300.f }, { -820.f, -250.f }, 640.f, 0.f);
	Man(2, 1, { -3300.f, 120.f }, { -760.f, -60.f }, 700.f, 0.3f);
	Man(2, 1, { -3700.f, 380.f }, { -900.f, 220.f }, 660.f, 0.55f);
	Man(2, 1, { -3400.f, -60.f }, { -1000.f, -420.f }, 720.f, 0.8f);
	// i Fedeli arrivano dall'alto
	Man(1, 2, { -1900.f, -330.f }, { -2500.f, 900.f }, 0.f, 0.f);
	Man(1, 2, { -2300.f, 350.f }, { -2600.f, -900.f }, 0.f, 0.5f);

	// i caccia
	for (int32 k = 0; k < 5; ++k)
	{
		static const TCHAR* L[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
		FJet J;
		J.Fac = k % 3;
		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetupAttachment(War);
		Seat->RegisterComponent();
		AddInstanceComponent(Seat);
		Put(Seat, *FString::Printf(TEXT("VOL_%s_Caccia"), L[J.Fac]), FVector::ZeroVector, 620.f, 0.f, false);
		J.Seat = Seat;
		J.Age = J.Long = 0.01f;
		Jets.Add(J);
	}
	UE_LOG(LogTemp, Display, TEXT("EyeMenuShow: la guerra e' pronta, %d soldati, %d caccia"), Men.Num(), Jets.Num());
}

void AEyeMenuShow::SetWar(bool bOn)
{
	if (bOn && !bWarBuilt) { BuildWar(); }
	if (bOn == bWar && (bOn || !bWarBuilt)) { return; }
	bWar = bOn;
	if (!bWarBuilt) { return; }
	War->SetVisibility(bOn, true);
	if (bOn) { bCut = true; ShotAge = 0.f; Shot = 0; }
}

void AEyeMenuShow::Boom(const FVector& At, float Size)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	const FVector P = War->GetComponentTransform().TransformPosition(At);
	FX->Fireball(P + FVector(0.f, 0.f, Size * 0.4f), Size);
	FX->Smoke(P + FVector(0.f, 0.f, Size), 3, Size * 0.8f, FLinearColor(0.07f, 0.06f, 0.055f), 5.f, 170.f);
	FX->Debris(P + FVector(0.f, 0.f, 30.f), FLinearColor(0.08f, 0.065f, 0.055f), 12, FVector(0.f, 0.f, 500.f), 620.f, 26.f);
	FX->Sparks(P + FVector(0.f, 0.f, 40.f), FVector::UpVector, 26, FLinearColor(1.f, 0.5f, 0.15f), 1500.f);
	FX->Flash(P + FVector(0.f, 0.f, 160.f), FLinearColor(1.f, 0.55f, 0.22f), 90.f, 2600.f, 0.45f);
	const float Dist = FVector::Dist(At, WarPos);
	Shake = FMath::Max(Shake, FMath::Clamp(1.f - Dist / 3200.f, 0.05f, 1.f) * Size / 200.f);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(Dist < 1300.f ? TEXT("explosion_near") : TEXT("explosion_far"), FMath::Clamp(0.55f - Dist / 9000.f, 0.12f, 0.45f), FMath::FRandRange(0.75f, 1.05f)); }
}

void AEyeMenuShow::TickWar(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const FTransform WT = War->GetComponentTransform();
	// ---- i soldati
	for (TUniquePtr<FMan>& MP : Men)
	{
		FMan& M = *MP;
		USceneComponent* Seat = M.Seat.Get();
		if (!Seat || !M.Body.IsBuilt()) { continue; }
		FEyeAvatarIn A;
		A.Gun = 1;
		FVector At = M.From, Face = (M.To - M.From).GetSafeNormal2D();
		bool bShoot = true;
		if (M.Role == 1)
		{
			const float Long = FVector::Dist2D(M.From, M.To);
			M.Go += Dt * M.Speed / FMath::Max(1.f, Long);
			if (M.Down > 0.f)
			{
				M.Down -= Dt;
				A.bHidden = true;
				bShoot = false;
				if (M.Down <= 0.f) { M.Go = 0.f; }
			}
			else if (M.Go >= 1.f)
			{
				// arrivati: i Fnord saltano sulle mine, i Seguaci spariscono nel fumo di una cannonata poco oltre
				Boom(Ground(float(M.To.X) - (M.Fac == 0 ? 160.f : 0.f), float(M.To.Y)), M.Fac == 2 ? 170.f : 230.f);
				M.Down = FMath::FRandRange(0.8f, 2.4f);
				A.bHidden = true;
				bShoot = false;
			}
			const float K = FMath::Clamp(M.Go, 0.f, 1.f);
			At = FMath::Lerp(M.From, M.To, K);
			At.Y += 70.f * FMath::Sin(K * 9.f + M.Phase * 20.f);
			Face = (FVector(M.To.X - M.From.X, (M.To.Y - M.From.Y) + 630.f * FMath::Cos(K * 9.f + M.Phase * 20.f), 0.f)).GetSafeNormal2D();
			At = Ground(float(At.X), float(At.Y));
			A.Speed = M.Speed;
			A.LocalVelocity = FVector(M.Speed, 0.f, 0.f);
			A.Flags = M.Fac == 0 ? 0 : EyePoseFlags::Sprint;
		}
		else if (M.Role == 2)
		{
			At = Ground(float(At.X), float(At.Y)) + FVector(90.f * FMath::Sin(Age * 0.4f + M.Phase * 6.f), 130.f * FMath::Sin(Age * 0.55f + M.Phase * 9.f), 330.f + 60.f * FMath::Sin(Age * 0.9f + M.Phase * 4.f));
			A.bAir = true;
			A.Pitch = -14.f;
			A.Flags = EyePoseFlags::Aim;
		}
		else
		{
			At = Ground(float(At.X), float(At.Y));
			// spara un po', poi si abbassa dietro ai sacchi
			const float C = FMath::Frac(Age * 0.13f + M.Phase);
			A.Flags = EyePoseFlags::Aim;
			if (C > 0.68f) { A.Flags = uint8(EyePoseFlags::Crouch | EyePoseFlags::Reload); bShoot = false; }
		}
		Seat->SetRelativeLocationAndRotation(At, FRotator(0.f, Face.Rotation().Yaw, 0.f));
		M.Next -= Dt;
		if (bShoot && M.Next <= 0.f && FX)
		{
			if (M.Burst <= 0) { M.Burst = FMath::RandRange(3, 7); }
			--M.Burst;
			M.Next = M.Burst > 0 ? 0.11f : FMath::FRandRange(0.5f, 1.7f);
			M.Body.Shot(1);
			const float High = M.Fac == 2 ? 80.f : 140.f;
			const FVector Muzzle = At + Face * 95.f + FVector(0.f, 0.f, High);
			const FVector End = Muzzle + (Face + FVector(0.f, FMath::FRandRange(-0.05f, 0.05f), M.Role == 2 ? -0.2f : FMath::FRandRange(-0.015f, 0.04f))) * 2600.f;
			FX->Tracer(WT.TransformPosition(Muzzle), WT.TransformPosition(End), TraceOf[M.Fac], 14000.f, 2.5f);
			FX->Flash(WT.TransformPosition(Muzzle), TraceOf[M.Fac], 7.f, 420.f, 0.05f);
		}
		M.Body.Tick(Dt, A);
	}
	// ---- i carri sparano
	NextTank -= Dt;
	if (NextTank <= 0.f && Turrets.Num() > 0)
	{
		NextTank = FMath::FRandRange(2.2f, 4.5f);
		const int32 k = FMath::RandRange(0, Turrets.Num() - 1);
		const FVector F = Turrets[k]->GetRelativeRotation().Vector(), Gun = Turrets[k]->GetRelativeLocation() + F * 420.f + FVector(0.f, 0.f, 215.f);
		const FVector Hit = Ground(float(Gun.X + F.X * FMath::FRandRange(900.f, 1900.f)), float(FMath::Clamp(Gun.Y + FMath::FRandRange(-260.f, 420.f), -640.0, 640.0)));
		if (FX)
		{
			FX->Shell(WT.TransformPosition(Gun), WT.TransformPosition(Hit), FLinearColor(1.f, 0.7f, 0.35f), 16000.f, 12.f);
			FX->Flash(WT.TransformPosition(Gun), FLinearColor(1.f, 0.7f, 0.4f), 60.f, 1600.f, 0.12f);
			FX->Smoke(WT.TransformPosition(Gun), 3, 60.f, FLinearColor(0.3f, 0.28f, 0.26f), 1.6f, 60.f);
		}
		Boom(Hit, 210.f);
	}
	// ---- le cannonate da lontano
	NextBoom -= Dt;
	if (NextBoom <= 0.f)
	{
		NextBoom = FMath::FRandRange(0.7f, 2.3f);
		const bool bFar = FMath::FRand() < 0.6f;
		Boom(Ground(bFar ? FMath::FRandRange(-5000.f, -2400.f) : FMath::FRandRange(-2000.f, -1100.f), FMath::FRandRange(-620.f, 620.f)), bFar ? 330.f : 200.f);
	}
	// ---- i fuochi e il loro fumo
	SmokeT -= Dt;
	const bool bPuff = SmokeT <= 0.f;
	if (bPuff) { SmokeT = 0.16f; }
	for (int32 k = 0; k < Fires.Num(); ++k)
	{
		Fires[k]->SetIntensity(22000.f + 13000.f * FMath::PerlinNoise1D(Age * 5.f + k * 13.f) + 5000.f * FMath::Sin(Age * 21.f + k));
		if (bPuff && FX)
		{
			const FVector P = WT.TransformPosition(FireAt[k]);
			FX->Sparks(P + FVector(0.f, 0.f, 40.f), FVector::UpVector, 2, FLinearColor(1.f, 0.45f, 0.12f), 420.f);
			if (FMath::FRand() < 0.3f) { FX->Fireball(P + FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 30.f), 42.f); }
			if (FMath::FRand() < 0.16f) { FX->Smoke(P + FVector(0.f, 0.f, 160.f), 1, 95.f, FLinearColor(0.05f, 0.045f, 0.04f), 6.f, 210.f); }
		}
	}
	// ---- i caccia
	for (FJet& J : Jets)
	{
		J.Age += Dt;
		if (J.Age >= J.Long)
		{
			J.Age = 0.f;
			J.Long = FMath::FRandRange(4.5f, 8.f);
			const float S = FMath::RandBool() ? 1.f : -1.f;
			J.A = FVector(FMath::FRandRange(-5200.f, -2500.f), S * 5200.f, FMath::FRandRange(1300.f, 2900.f));
			J.B = FVector(FMath::FRandRange(-4800.f, 200.f), -S * 5200.f, FMath::FRandRange(1100.f, 2900.f));
		}
		const float K = J.Age / J.Long;
		const FVector P = FMath::Lerp(J.A, J.B, K) + FVector(0.f, 0.f, 260.f * FMath::Sin(K * 7.f));
		if (USceneComponent* Seat = J.Seat) { Seat->SetRelativeLocationAndRotation(P, FRotator((J.B - J.A).Rotation().Pitch, (J.B - J.A).Rotation().Yaw, 24.f * FMath::Sin(K * 7.f))); }
		if (FX && FMath::Frac(J.Age * 0.45f) < 0.35f && FMath::FRand() < Dt * 14.f)
		{
			const FVector F = (J.B - J.A).GetSafeNormal();
			FX->Tracer(WT.TransformPosition(P + F * 350.f), WT.TransformPosition(P + F * 4200.f + FVector(0.f, 0.f, -350.f)), TraceOf[J.Fac], 20000.f, 9.f);
		}
	}
	// ---- le inquadrature
	constexpr float Long = 10.f;
	ShotAge += Dt;
	if (ShotAge > Long) { ShotAge = 0.f; Shot = (Shot + 1) % 3; bCut = true; }
	const float K = ShotAge / Long;
	if (Shot == 0) { WarPos = FVector(430.f - 190.f * K, 40.f + 40.f * K, 330.f - 30.f * K); WarLook = FVector(-1500.f, 40.f, 150.f); }          // dietro la barricata
	else if (Shot == 1) { WarPos = FVector(-900.f + 60.f * K, 560.f - 90.f * K, 95.f); WarLook = FVector(-2100.f, 210.f, 260.f); }       // rasoterra, i Fnord che caricano
	else { WarPos = FVector(900.f - 500.f * K, 420.f, 1050.f - 160.f * K); WarLook = FVector(-3600.f, 500.f, 760.f); }                   // dall'alto, la citta' che brucia
	WarLook -= WarPos;
	Shake = FMath::FInterpTo(Shake, 0.f, Dt, 3.2f);
	WarPos += FVector(FMath::PerlinNoise1D(Age * 13.f), FMath::PerlinNoise1D(Age * 14.f + 7.f), FMath::PerlinNoise1D(Age * 15.f + 3.f)) * (1.5f + 20.f * Shake);
	Black = FMath::Clamp(FMath::Max(1.f - ShotAge / 0.5f, 1.f - (Long - ShotAge) / 0.5f), 0.f, 1.f);
}

// ----------------------------------------------------------------------
// I MANIFESTI
// ----------------------------------------------------------------------
void AEyeMenuShow::BuildPosters()
{
	Bugs = Crowd(TEXT("Insetto"), NBugs);
	Plumes = Crowd(TEXT("Piuma"), NPlumes);
	FRandomStream R(41);
	for (int32 k = 0; k < NBugs; ++k)
	{
		FBug B;
		B.Ang = R.FRandRange(0.f, 360.f);
		B.Phase = R.FRand();
		B.Speed = R.FRandRange(0.55f, 1.4f);
		B.Size = R.FRandRange(1.1f, 2.7f);
		B.bFly = k % 7 == 0;
		BugList.Add(B);
	}
	for (int32 k = 0; k < NPlumes; ++k)
	{
		FBug B;
		B.Ang = R.FRandRange(-190.f, 190.f);
		B.Rad = R.FRandRange(26.f, 190.f);
		B.Phase = R.FRand();
		B.Speed = R.FRandRange(0.7f, 1.3f);
		B.Size = R.FRandRange(0.5f, 1.15f);
		PlumeList.Add(B);
	}
	Halo = Put(Posters, TEXT("MENU_Aureola"), FVector::ZeroVector, 0.f, 0.f, false);
	for (int32 k = 0; k < 3; ++k)
	{
		Drones.Add(Put(Posters, TEXT("MENU_Drone"), FVector::ZeroVector, 0.f, 180.f));
		UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(this);
		L->SetupAttachment(Posters);
		EyeAssets::PutShape(L, TEXT("Cube"));
		L->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
		L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		L->SetCastShadow(false);
		L->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 0.12f, 0.05f, 14.f));
		L->SetCustomPrimitiveDataFloat(4, 0.5f);
		L->SetCustomPrimitiveDataFloat(5, 0.f);
		L->RegisterComponent();
		AddInstanceComponent(L);
		Rays.Add(L);
	}
	static const FLinearColor Tint[3] = { FLinearColor(1.f, 0.1f, 0.04f), FLinearColor(0.72f, 0.85f, 1.f), FLinearColor(0.2f, 1.f, 0.12f) };
	for (int32 f = 0; f < 3; ++f)
	{
		for (const float S : { -1.f, 1.f }) { Tints.Add(Lamp(Posters, FVector(210.f, PosterAt[f] + S * 150.f, 170.f), Tint[f], 0.f, 1100.f)); }
	}
}

void AEyeMenuShow::SetPosters(bool bOn, const FVector& WallAt, const float* Y, const float* Warm)
{
	if (!bOn && !Bugs) { return; }
	Posters->SetWorldLocation(WallAt);
	for (int32 f = 0; f < 3; ++f) { PosterAt[f] = Y[f]; Glow[f] = bOn ? Warm[f] : 0.f; }
	if (!Bugs) { BuildPosters(); }
	if (bPosters != bOn) { bPosters = bOn; Posters->SetVisibility(bOn, true); }
}

void AEyeMenuShow::TickPosters(float Dt)
{
	// il suono della fazione, una volta, quando ci si passa sopra
	int32 Hot = -1;
	for (int32 f = 0; f < 3; ++f) { if (Glow[f] > 0.35f && (Hot < 0 || Glow[f] > Glow[Hot])) { Hot = f; } }
	if (Hot != LastHot)
	{
		LastHot = Hot;
		static const TCHAR* Snd[3] = { TEXT("jet_pass"), TEXT("heal"), TEXT("eye_whisper") };
		if (UEyeSfx* S = Hot >= 0 ? UEyeSfx::Get(this) : nullptr) { S->Play2D(Snd[Hot], 0.35f, Hot == 0 ? 0.7f : Hot == 1 ? 0.8f : 2.2f); }
	}
	for (int32 k = 0; k < Tints.Num(); ++k)
	{
		const int32 f = k / 2;
		const float Beat = f == 0 ? 0.55f + 0.45f * FMath::Square(FMath::Sin(Age * 3.1f + (k & 1) * 1.5f)) : f == 1 ? 0.92f + 0.08f * FMath::Sin(Age * 1.3f) : 0.8f + 0.2f * FMath::PerlinNoise1D(Age * 3.f + k);
		Tints[k]->SetIntensity((f == 1 ? 15000.f : 11000.f) * Glow[f] * Beat);
	}
	// ---- FNORD: escono da dietro il foglio e corrono sul muro; qualcuno vola verso di te
	{
		TArray<FTransform> T;
		T.Reserve(BugList.Num());
		const float G = Glow[2];
		for (FBug& B : BugList)
		{
			// finche' il cursore e' li' continuano a uscire; poi scappano tutti
			B.Rad += Dt * B.Speed * (G > 0.3f ? 62.f : 210.f);
			const float Far = 330.f + 120.f * B.Phase;
			if (B.Rad > Far && G > 0.3f) { B.Rad = -60.f * FMath::FRand(); B.Ang = FMath::FRandRange(0.f, 360.f); }
			const float On = FMath::Clamp(G * 2.2f - B.Phase * 0.8f, 0.f, 1.f) * FMath::Clamp(B.Rad / 25.f, 0.f, 1.f) * FMath::Clamp((Far - B.Rad) / 50.f, 0.f, 1.f);
			const float Wig = 26.f * FMath::Sin(B.Rad * 0.035f + B.Phase * 40.f);
			const float A = FMath::DegreesToRadians(B.Ang + Wig), A2 = FMath::DegreesToRadians(B.Ang + 26.f * FMath::Sin((B.Rad + 4.f) * 0.035f + B.Phase * 40.f));
			// si parte dal bordo del foglio (mezza larghezza 84, mezza altezza 118)
			auto Spot = [&](float An, float R) { const float Cy = FMath::Cos(An), Sz = FMath::Sin(An), Edge = 1.f / FMath::Max(FMath::Abs(Cy) / 78.f, FMath::Abs(Sz) / 112.f); return FVector(0.f, PosterAt[2] + Cy * (Edge + R), 172.f + Sz * (Edge + R)); };
			FVector P = Spot(A, B.Rad), Q = Spot(A2, B.Rad + 4.f);
			P.X = Q.X = 3.f;
			FVector Up(1.f, 0.f, 0.f);
			if (P.Z < 8.f) { P.X += (8.f - P.Z); Q.X += (8.f - Q.Z) ; P.Z = Q.Z = 8.f; Up = FVector::UpVector; }   // arrivati in fondo camminano sul marciapiede
			if (B.bFly)
			{
				const float Fl = FMath::Clamp(B.Rad / 120.f, 0.f, 1.f);
				P += FVector(150.f * Fl * (0.6f + B.Phase), 0.f, 24.f * FMath::Sin(Age * 6.f + B.Phase * 30.f) * Fl);
				Q = P + FVector(6.f * Fl, Q.Y - P.Y + 0.01f, 2.f);
				Up = FVector(0.4f, 0.f, 0.9f);
			}
			const FQuat Rot = FRotationMatrix::MakeFromXZ((Q - P).GetSafeNormal(), Up).ToQuat();
			const float Trot = 1.f + 0.05f * FMath::Sin(Age * 34.f * B.Speed + B.Phase * 9.f);
			T.Emplace(Rot, P, FVector(FMath::Max(0.0001f, B.Size * On)) * FVector(Trot, 2.f - Trot, 1.f));
		}
		Bugs->BatchUpdateInstancesTransforms(0, T, false, true, true);
	}
	// ---- FEDELI: l'aureola si apre dietro al manifesto e cadono le piume
	{
		const float G = Glow[1];
		TArray<FTransform> T;
		for (FBug& B : PlumeList)
		{
			B.Phase = FMath::Frac(B.Phase + Dt * B.Speed * 0.13f);
			const float Z = 400.f - 420.f * B.Phase, Sw = Age * 1.1f * B.Speed + B.Ang;
			const FVector P(B.Rad + 26.f * FMath::Cos(Sw), PosterAt[1] + B.Ang + 38.f * FMath::Sin(Sw), Z);
			const float On = FMath::Clamp(G * 1.6f, 0.f, 1.f) * FMath::Clamp(B.Phase * 9.f, 0.f, 1.f) * FMath::Clamp((1.f - B.Phase) * 14.f, 0.f, 1.f);
			T.Emplace(FRotator(24.f * FMath::Sin(Sw * 1.3f), Sw * 40.f, 38.f * FMath::Cos(Sw)).Quaternion(), P, FVector(FMath::Max(0.0001f, B.Size * On)));
		}
		Plumes->BatchUpdateInstancesTransforms(0, T, false, true, true);
		if (Halo)
		{
			Halo->SetVisibility(bPosters && G > 0.02f);
			Halo->SetRelativeLocation(FVector(8.f, PosterAt[1], 200.f));
			Halo->SetRelativeRotation(FRotator(0.f, 0.f, Age * 7.f));
			Halo->SetRelativeScale3D(FVector(1.f, 1.f, 1.f) * FMath::Max(0.01f, 1.22f * FMath::InterpEaseOut(0.f, 1.f, G, 2.4f)) * (1.f + 0.012f * FMath::Sin(Age * 2.2f)));
		}
	}
	// ---- SEGUACI: i droni si alzano e passano il muro col laser
	for (int32 k = 0; k < Drones.Num(); ++k)
	{
		const float G = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Glow[0] * 1.3f - 0.12f * k, 0.f, 1.f), 2.f);
		if (!Drones[k]) { continue; }
		const bool bOn = bPosters && G > 0.02f;
		if (Drones[k]->IsVisible() != bOn) { Drones[k]->SetVisibility(bOn); Rays[k]->SetVisibility(bOn); }
		if (!bOn) { continue; }
		const float S = k == 0 ? 1.f : -1.f, Bob = Age * 1.9f + k * 2.1f;
		const FVector Home(k == 2 ? 185.f : 95.f, PosterAt[0] + (k == 2 ? 10.f : S * 128.f) + 9.f * FMath::Sin(Bob * 0.7f), (k == 2 ? 262.f : 214.f - 70.f * k) + 7.f * FMath::Sin(Bob));
		const FVector P = FMath::Lerp(Home + FVector(60.f, 0.f, -330.f), Home, G);
		// il laser spazza il manifesto dall'alto in basso
		const FVector Hit(14.f, PosterAt[0] + 66.f * FMath::Sin(Age * 1.7f + k * 2.f), 172.f + 96.f * FMath::Sin(Age * 0.9f + k * 1.7f));
		const FVector D = Hit - P;
		Drones[k]->SetRelativeLocationAndRotation(P, FRotator(D.Rotation().Pitch * 0.6f, D.Rotation().Yaw, 5.f * FMath::Sin(Bob)));
		Drones[k]->SetRelativeScale3D(FVector(1.35f));
		Rays[k]->SetRelativeLocationAndRotation(P + D * 0.5f, D.Rotation());
		Rays[k]->SetRelativeScale3D(FVector(D.Size() / 100.f, 0.013f * G, 0.013f * G));
	}
}

void AEyeMenuShow::Tick(float Dt)
{
	Super::Tick(Dt);
	Dt = FMath::Min(Dt, 0.1f);
	Age += Dt;
	if (bWar) { TickWar(Dt); }
	if (bPosters) { TickPosters(Dt); }
}
