#include "Net/EyeAvatar.h"
#include "Net/EyeNetTypes.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Core/EyeAssets.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

namespace
{
	const TCHAR* Cube = TEXT("Cube");
	const TCHAR* Cyl = TEXT("Cylinder");
	const TCHAR* Ball = TEXT("Sphere");
	constexpr uint32 Coat = 0x221d18, Lining = 0x3a0c0c, Shirt = 0x5a1512, Trousers = 0x18191b, Leather = 0x120e0b,
		Sole = 0x050505, Belt = 0x2c1d12, Steel = 0x8a8272, Cartridge = 0x9a1410, Brass = 0xb08a3a, Lapel = 0x2e2720,
		Skin = 0xc49070, Hair = 0x1a120c, GunMetal = 0x1a1a1e, Wood = 0x3a1a0a, Blood = 0x5a0505;

	FLinearColor HexColor(uint32 Hex)
	{
		return FLinearColor(FColor((Hex >> 16) & 255, (Hex >> 8) & 255, Hex & 255));
	}
}

USceneComponent* FEyeAvatar::Joint(USceneComponent* Parent, const FVector& At)
{
	USceneComponent* C = NewObject<USceneComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetRelativeLocation(At);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	return C;
}

UStaticMeshComponent* FEyeAvatar::Part(USceneComponent* Parent, const TCHAR* Shape, const FVector& At, const FVector& SizeCm, uint32 Hex, float Rough, float Metal, const FRotator& Rot)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
	C->SetupAttachment(Parent);
	C->SetStaticMesh(EyeAssets::Shape(Shape));
	C->SetRelativeLocationAndRotation(At, Rot);
	C->SetRelativeScale3D(SizeCm / 100.f);   // le forme base sono larghe 100 cm
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(true);
	C->RegisterComponent();
	Owner->AddInstanceComponent(C);
	EyeAssets::ApplySurface(C, HexColor(Hex), Rough, Metal);
	return C;
}

// Il corpo del sito 3D (come EyeFriend::BuildBody), con le giunture per mirare,
// accovacciarsi, sedersi e cadere.
void FEyeAvatar::Build(AActor* InOwner, USceneComponent* Parent)
{
	Owner = InOwner;
	if (!Owner || !Parent || Root)
	{
		return;
	}
	Root = Joint(Parent, FVector::ZeroVector);

	// busto: camicia, spolverino, baveri, bottoni
	Part(Root, Cube, FVector(0, 0, 124), FVector(19, 27, 50), Shirt);
	Part(Root, Cube, FVector(-11, 0, 126), FVector(4, 39, 52), Coat);
	for (const float Side : { -1.f, 1.f })
	{
		Part(Root, Cube, FVector(-1, Side * 16.5f, 126), FVector(21, 6, 52), Coat);
		Part(Root, Cube, FVector(10, Side * 11.f, 126), FVector(2, 7, 50), Coat);
		Part(Root, Cube, FVector(11, Side * 9.f, 134), FVector(1.5f, 4, 29), Lapel, 0.9f, 0.f, FRotator(0, 0, Side * 6.f));
	}
	for (int32 i = 0; i < 3; ++i)
	{
		Part(Root, Ball, FVector(10, 0, 109 + i * 10), FVector(2), Brass, 0.3f, 0.9f);
	}
	// cintura con le cartucce
	Part(Root, Cube, FVector(0, 0, 100), FVector(22, 37, 5), Belt, 0.55f);
	Part(Root, Cube, FVector(11.5f, 0, 100), FVector(2, 6, 5), Steel, 0.3f, 0.9f);
	for (int32 i = 0; i < 7; ++i)
	{
		const float Y = 5.f + i * 2.4f;
		Part(Root, Cyl, FVector(12, Y, 101), FVector(1.9f, 1.9f, 5), Cartridge, 0.45f);
		Part(Root, Cyl, FVector(12, Y, 98), FVector(2.1f, 2.1f, 1.3f), Brass, 0.3f, 0.9f);
	}
	Part(Root, Cube, FVector(0, 0, 96), FVector(19, 30, 14), Trousers);   // bacino

	// collo e testa (guarda su e giu' con la mira)
	Neck = Joint(Root, FVector(0, 0, 155));
	Part(Neck, Cyl, FVector(0, 0, 2), FVector(9, 9, 8), Skin);
	Part(Neck, Ball, FVector(0, 0, 15), FVector(22, 21, 24), Skin, 0.7f);
	Part(Neck, Ball, FVector(-2, 0, 20), FVector(23, 22, 18), Hair);
	for (const float Side : { -1.f, 1.f })
	{
		Part(Neck, Ball, FVector(10, Side * 4.f, 16), FVector(2), Sole, 0.4f);
	}

	// spalle: seguono lo sguardo, con le braccia e l'arma
	AimRoot = Joint(Root, FVector(0, 0, 148));
	Part(AimRoot, Cube, FVector(-1, 0, 2), FVector(22, 43, 9), Coat);
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		Shoulder[s] = Joint(AimRoot, FVector(0, Side * 24.f, 0));
		Part(Shoulder[s], Cyl, FVector(0, 0, -15), FVector(10, 10, 32), Coat);
		Part(Shoulder[s], Ball, FVector(0, 0, -30), FVector(9), Coat);
		Part(Shoulder[s], Cyl, FVector(0, 0, -43), FVector(8.5f, 8.5f, 27), Coat);
		Part(Shoulder[s], Ball, FVector(0, 0, -59), FVector(8, 6, 10), Leather, 0.5f);

		Tail[s] = Joint(Root, FVector(0, Side * 10.f, 100));
		Part(Tail[s], Cube, FVector(-13, Side * 1.f, -31), FVector(3, 20, 62), Coat);
		Part(Tail[s], Cube, FVector(-4, Side * 11.f, -31), FVector(17, 3, 62), Coat);
		Part(Tail[s], Cube, FVector(-11, 0, -31), FVector(1, 18, 61), Lining, 0.8f);

		Hip[s] = Joint(Root, FVector(0, Side * 9.5f, 95));
		Part(Hip[s], Cyl, FVector(0, 0, -22), FVector(16.5f, 16.5f, 44), Trousers);
		Knee[s] = Joint(Hip[s], FVector(0, 0, -44));
		Part(Knee[s], Ball, FVector(0, 0, 0), FVector(14.5f), Trousers);
		Part(Knee[s], Cyl, FVector(0, 0, -15), FVector(13.5f, 13.5f, 30), Trousers);
		Part(Knee[s], Cyl, FVector(0, 0, -36), FVector(14.5f, 14.5f, 17), Leather, 0.48f);
		Part(Knee[s], Cube, FVector(5.5f, 0, -44.5f), FVector(27, 13, 9), Leather, 0.48f);
		Part(Knee[s], Cube, FVector(5.8f, 0, -49), FVector(29, 14, 2.8f), Sole, 0.85f);
		Part(Knee[s], Ball, FVector(16.5f, 0, -45), FVector(11, 13, 9), Leather, 0.48f);
	}
	BuildGuns();
}

// Le armi a blocchi, in mano davanti al petto: 0 rivoltella, 1 pompa, 2 mitra, 3 piccone, 4 precisione.
void FEyeAvatar::BuildGuns()
{
	const FVector Hand(34.f, 10.f, -22.f);
	for (int32 g = 0; g < 5; ++g)
	{
		Gun[g] = Joint(AimRoot, Hand);
		float Len = 40.f;
		switch (g)
		{
		case 0:   // rivoltella
			Part(Gun[g], Cube, FVector(4, 0, 0), FVector(14, 4, 6), GunMetal, 0.35f, 0.8f);
			Part(Gun[g], Cyl, FVector(2, 0, -1), FVector(6, 6, 6), GunMetal, 0.35f, 0.8f, FRotator(90, 0, 0));
			Part(Gun[g], Cube, FVector(-6, 0, -7), FVector(5, 4, 11), Wood, 0.7f, 0.f, FRotator(-15, 0, 0));
			Len = 12.f;
			break;
		case 1:   // pompa
			Part(Gun[g], Cyl, FVector(18, 0, 2), FVector(5, 5, 60), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Part(Gun[g], Cube, FVector(20, 0, -3), FVector(18, 6, 6), Wood, 0.7f);
			Part(Gun[g], Cube, FVector(-14, 0, -4), FVector(26, 6, 10), Wood, 0.7f);
			Len = 48.f;
			break;
		case 2:   // mitra
			Part(Gun[g], Cube, FVector(6, 0, 0), FVector(34, 6, 9), GunMetal, 0.4f, 0.7f);
			Part(Gun[g], Cube, FVector(8, 0, -10), FVector(5, 4, 16), GunMetal, 0.4f, 0.7f);
			Part(Gun[g], Cyl, FVector(28, 0, 2), FVector(3, 3, 14), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Len = 35.f;
			break;
		case 3:   // piccone
			Part(Gun[g], Cyl, FVector(10, 0, 8), FVector(4, 4, 70), Wood, 0.8f, 0.f, FRotator(-70, 0, 0));
			Part(Gun[g], Cube, FVector(22, 0, 38), FVector(6, 4, 46), Steel, 0.4f, 0.8f, FRotator(-70, 0, 0));
			Len = 30.f;
			break;
		default:  // precisione, col cannocchiale
			Part(Gun[g], Cyl, FVector(22, 0, 2), FVector(4, 4, 72), GunMetal, 0.35f, 0.8f, FRotator(-90, 0, 0));
			Part(Gun[g], Cube, FVector(-10, 0, -3), FVector(34, 6, 10), Wood, 0.7f);
			Part(Gun[g], Cyl, FVector(4, 0, 9), FVector(5, 5, 24), GunMetal, 0.3f, 0.9f, FRotator(-90, 0, 0));
			Len = 58.f;
			break;
		}
		Muzzle[g] = Joint(Gun[g], FVector(Len, 0.f, 2.f));
		Gun[g]->SetVisibility(false, true);
	}
}

void FEyeAvatar::Shot(int32 InGun)
{
	Kick = 1.f;
}

void FEyeAvatar::Swing()
{
	SwingT = 0.45f;
}

FVector FEyeAvatar::GetMuzzle() const
{
	if (ShownGun >= 0 && ShownGun < 5 && Muzzle[ShownGun])
	{
		return Muzzle[ShownGun]->GetComponentLocation();
	}
	return AimRoot ? AimRoot->GetComponentLocation() + AimRoot->GetForwardVector() * 40.f : (Owner ? Owner->GetActorLocation() : FVector::ZeroVector);
}

FVector FEyeAvatar::GetHead() const
{
	return Neck ? Neck->GetComponentLocation() + FVector(0, 0, 25.f) : (Owner ? Owner->GetActorLocation() + FVector(0, 0, 180.f) : FVector::ZeroVector);
}

void FEyeAvatar::LoseFX(USceneComponent* Limb, bool bArm)
{
	if (!Limb || !Owner)
	{
		return;
	}
	const FVector At = Limb->GetComponentLocation() + (bArm ? FVector(0, 0, -25.f) : FVector(0, 0, -40.f));
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(Owner))
	{
		FX->Blood(At, FVector::UpVector, 24, 500.f);
		const FVector Size = bArm ? FVector(10.f, 10.f, 55.f) : FVector(15.f, 15.f, 85.f);
		FX->Gib(At, FVector(FMath::FRandRange(-200.f, 200.f), FMath::FRandRange(-200.f, 200.f), 300.f), Size, HexColor(bArm ? Coat : Trousers), FMath::VRand().ToOrientationQuat());
	}
	if (UEyeSfx* S = UEyeSfx::Get(Owner)) { S->Play(TEXT("gib"), At, 1.f, 1.f, 4000.f); }
}

void FEyeAvatar::Tick(float Dt, const FEyeAvatarIn& In)
{
	if (!Root)
	{
		return;
	}
	Time += Dt;

	// dentro il carro armato non si vede
	if (In.bHidden != bShownHidden)
	{
		bShownHidden = In.bHidden;
		Root->SetVisibility(!bShownHidden, true);
		ShownGun = -1;   // rimette a posto braccia e arma qui sotto
		ShownLost = 0xFF;
	}
	if (bShownHidden)
	{
		return;
	}

	// braccia e gambe perse: spariscono, sangue e un pezzo che vola via
	if (In.Lost != ShownLost)
	{
		const uint8 Before = ShownLost == 0xFF ? In.Lost : ShownLost;
		const uint8 Bits[4] = { EyeLimb::ArmL, EyeLimb::ArmR, EyeLimb::LegL, EyeLimb::LegR };
		USceneComponent* Limbs[4] = { Shoulder[0], Shoulder[1], Hip[0], Hip[1] };
		for (int32 i = 0; i < 4; ++i)
		{
			const bool bLost = (In.Lost & Bits[i]) != 0;
			if (Limbs[i]) { Limbs[i]->SetVisibility(!bLost, true); }
			if (bLost && !(Before & Bits[i]) && ShownLost != 0xFF) { LoseFX(Limbs[i], i < 2); }
		}
		ShownLost = In.Lost;
		ShownGun = -1;
	}

	// l'arma in mano (niente arma senza braccio destro, o alla guida)
	const int32 WantGun = (In.Lost & EyeLimb::ArmR) || In.bDriving || (In.Flags & EyePoseFlags::Dead) ? -1 : FMath::Clamp(In.Gun, 0, 4);
	if (WantGun != ShownGun)
	{
		for (int32 g = 0; g < 5; ++g)
		{
			if (Gun[g]) { Gun[g]->SetVisibility(g == WantGun, true); }
		}
		ShownGun = WantGun;
	}

	const bool bDead = (In.Flags & EyePoseFlags::Dead) != 0;
	const bool bCrouch = (In.Flags & EyePoseFlags::Crouch) != 0;
	const bool bReload = (In.Flags & EyePoseFlags::Reload) != 0;
	DeadAlpha = FMath::FInterpTo(DeadAlpha, bDead ? 1.f : 0.f, Dt, bDead ? 5.f : 10.f);
	CrouchAlpha = FMath::FInterpTo(CrouchAlpha, bCrouch ? 1.f : 0.f, Dt, 10.f);
	ReloadAlpha = FMath::FInterpTo(ReloadAlpha, bReload ? 1.f : 0.f, Dt, 9.f);
	SitAlpha = FMath::FInterpTo(SitAlpha, In.bDriving ? 1.f : 0.f, Dt, 8.f);
	Kick = FMath::FInterpTo(Kick, 0.f, Dt, 14.f);
	SwingT = FMath::Max(0.f, SwingT - Dt);

	// camminare (senza gambe: si striscia, con una sola: saltelli)
	const float Walk = In.bAir ? 0.25f : FMath::Clamp(In.Speed / 320.f, 0.f, 1.4f);
	WalkAmount = FMath::FInterpTo(WalkAmount, Walk * (1.f - SitAlpha) * (1.f - DeadAlpha), Dt, 8.f);
	WalkPhase += FMath::Min(In.Speed, 1200.f) / 75.f * PI * Dt;
	const int32 Legs = ((In.Lost & EyeLimb::LegL) ? 0 : 1) + ((In.Lost & EyeLimb::LegR) ? 0 : 1);

	// tutto il corpo: accovacciato, seduto, senza gambe, morto (cade all'indietro)
	float Drop = CrouchAlpha * 28.f + SitAlpha * 40.f;
	if (Legs == 0) { Drop = FMath::Max(Drop, 88.f); }
	Root->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -Drop * (1.f - DeadAlpha) + DeadAlpha * 10.f), FRotator(-88.f * DeadAlpha + (Legs == 0 ? 25.f : 0.f), 0.f, 0.f));

	for (int32 s = 0; s < 2; ++s)
	{
		const float F = WalkPhase + s * PI;
		const float Swing = FMath::Sin(F) * 28.f * WalkAmount;
		const float CrouchHip = CrouchAlpha * 55.f, CrouchKnee = -CrouchAlpha * 100.f;
		const float SitHip = SitAlpha * 90.f, SitKnee = -SitAlpha * 90.f;
		if (Hip[s]) { Hip[s]->SetRelativeRotation(FRotator(Swing + CrouchHip + SitHip, 0.f, 0.f)); }
		if (Knee[s]) { Knee[s]->SetRelativeRotation(FRotator(-FMath::Max(0.f, FMath::Cos(F)) * 50.f * WalkAmount + CrouchKnee + SitKnee, 0.f, 0.f)); }
		if (Tail[s]) { Tail[s]->SetRelativeRotation(FRotator(Swing * 0.5f + SitAlpha * 70.f, 0.f, 0.f)); }
	}

	// le spalle seguono lo sguardo; il rinculo le spinge indietro, la ricarica abbassa l'arma
	const float AimPitch = FMath::Clamp(In.Pitch, -70.f, 70.f) * (1.f - DeadAlpha);
	if (AimRoot)
	{
		AimRoot->SetRelativeLocationAndRotation(FVector(-Kick * 6.f, 0.f, 148.f), FRotator(AimPitch + Kick * 8.f - ReloadAlpha * 25.f, 0.f, ReloadAlpha * 15.f));
	}
	if (Neck) { Neck->SetRelativeRotation(FRotator(AimPitch * 0.4f, 0.f, 0.f)); }
	const bool bHolding = ShownGun >= 0;
	const float Pick = SwingT > 0.f ? FMath::Sin((1.f - SwingT / 0.45f) * PI) : 0.f;
	for (int32 s = 0; s < 2; ++s)
	{
		if (!Shoulder[s]) { continue; }
		const float Free = FMath::Sin(WalkPhase + s * PI + PI) * 22.f * WalkAmount;
		float P = bHolding ? (s == 1 ? 80.f : 70.f) : -Free;
		float Y = bHolding ? (s == 1 ? 0.f : 28.f) : 0.f;
		if (In.bDriving) { P = 60.f; Y = s == 0 ? 15.f : -15.f; }
		if (ShownGun == 3) { P += Pick * 70.f; }
		Shoulder[s]->SetRelativeRotation(FRotator(P, Y, 0.f));
	}
	if (ShownGun == 3 && Gun[3])
	{
		Gun[3]->SetRelativeRotation(FRotator(Pick * 60.f, 0.f, 0.f));
	}
}
