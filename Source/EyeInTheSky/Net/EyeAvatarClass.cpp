// EYE IN THE SKY - (Claude di Simo) I CORPI DELLE NOVE CLASSI: tre per fazione, ognuna col suo modello (Tools/classi_seguaci_blender.py,
// classi_fedeli_blender.py, classi_fnord_blender.py). Kind 1..3 e' la classe; 0 resta il corpo di prima, quello dei civili.
// Le giunture sono le stesse dei corpi vecchi: pose, arti persi e gusci (FEyeAvatar::Tick) funzionano uguali.
#include "Net/EyeAvatar.h"
#include "Terra/EyeMotion.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeTerraFX.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"

const FVector FEyeAvatar::PalmAt(26.f, 51.f, -4.f);

static const TCHAR* const GKind[3][3] = { { TEXT("KF_"), TEXT("KA_"), TEXT("KN_") }, { TEXT("FG_"), TEXT("FA_"), TEXT("FC_") }, { TEXT("QR_"), TEXT("QV_"), TEXT("QP_") } };

const TCHAR* FEyeAvatar::KindName(int32 F, int32 K)
{
	static const TCHAR* const N[3][4] = { { TEXT("INCURSORE"), TEXT("IL FONDITORE"), TEXT("L'ARTIGLIERE"), TEXT("IL FALCONIERE") },
		{ TEXT("SERAFINO"), TEXT("IL GIUDICE"), TEXT("L'ARCANGELO"), TEXT("IL CANTORE") }, { TEXT("CACCIATRICE"), TEXT("LA REGINA"), TEXT("LA VEDOVA"), TEXT("IL PARASSITA") } };
	return N[FMath::Clamp(F, 0, 2)][FMath::Clamp(K, 0, 3)];
}

bool FEyeAvatar::HasKind(int32 F, int32 K)
{
	return K >= 1 && K <= 3 && EyeAssets::CloseBody(*(FString(GKind[FMath::Clamp(F, 0, 2)][K - 1]) + TEXT("GuscioPetto"))) != nullptr;
}

void FEyeAvatar::BuildKind()
{
	bMesh = true;
	const FString Pre = GKind[Faction][Kind - 1];
	auto Put = [&](USceneComponent* On, const TCHAR* N, const FVector& At = FVector::ZeroVector, const FRotator& R = FRotator::ZeroRotator) { return Model(On, *(Pre + N), At, R); };
	auto Skin = [&](USceneComponent* On, const TCHAR* N, uint8 Bit, const FVector& At = FVector::ZeroVector, const TCHAR* Broken = nullptr, const FRotator& R = FRotator::ZeroRotator)
	{
		Shell(Put(On, N, At, R), Bit, Broken ? *(Pre + Broken) : nullptr);
	};
	if (Faction == EyeFaction::Eye) { BuildRobot(Put, Skin); }
	else if (Faction == EyeFaction::Faithful) { BuildAngel(Put, Skin); }
	else { BuildQueen(Put, Skin); }
	BuildAlive();
	BuildPieces();
}

namespace
{
	struct FPieceSpot { float S, X, Y, Z; };
	/** Classe (fazione * 3 + classe - 1), parte (testa, spalla, schiena), pezzo: grandezza e spostamento. Scritto da Tools/pezzi_misura.py. */
	const FPieceSpot GPieceSpot[9][3][10] = {
#include "Net/EyePezzi.inl"
	};
}

void FEyeAvatar::BuildPieces()
{
	const int32 K = Faction * 3 + Kind - 1, Hd = Style.V[FEyeStyle::Head], Sh = Style.V[FEyeStyle::Pauldron], Bk = Style.V[FEyeStyle::Back];
	const TCHAR F = TEXT("ROV")[Faction];
	static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	USceneComponent* Trunk = Core ? Core : Root;
	auto Put = [&](USceneComponent* On, const FString& Name, const FPieceSpot& P, const FVector& At, bool bFlip, uint8 Bits, uint8 Limb)
	{
		UStaticMeshComponent* C = On ? Model(On, *Name, At + FVector(P.X, bFlip ? -P.Y : P.Y, P.Z), FRotator::ZeroRotator, FVector(P.S)) : nullptr;
		if (C) { Shell(C, Bits); Pieces.Add({ C, Limb }); }
		return C;
	};
	if (Hd && Neck)
	{
		const TArray<USceneComponent*> Was = Neck->GetAttachChildren();
		if (Put(Neck, FString::Printf(TEXT("PZ_%c_Testa%d"), F, Hd), GPieceSpot[K][0][Hd - 1], FVector::ZeroVector, false, EyeLimb::Head, EyeLimb::Head))
		{
			// il guscio della classe lascia il posto; la testa rovinata resta sotto e si vede solo quando il pezzo si rompe
			for (USceneComponent* W : Was)
			{
				UStaticMeshComponent* M = Cast<UStaticMeshComponent>(W);
				if (!M) { continue; }
				if (Shells.RemoveAll([M](const FShell& X) { return X.C == M; })) { M->SetStaticMesh(nullptr); continue; }
				Shell(M, EyeLimb::Head);
				Shells.Last().bUnder = true;
				M->SetHiddenInGame(true);
			}
		}
	}
	for (int32 s = 0; s < 2 && Sh; ++s)
	{
		const bool bLeftArm = Faction == 1 ? s == 1 : s == 0;
		if (Faction == 0 && Kind == 2 && !bLeftArm) { continue; }   // sulla destra l'Artigliere ha l'obice
		const uint8 Arm = bLeftArm ? EyeLimb::ArmL : EyeLimb::ArmR;
		USceneComponent* On = Faction == 0 ? (Elbow[s] ? Elbow[s]->GetAttachParent() : nullptr) : (Faction == 1 ? HaloArm[s * 2] : Root);
		FVector At = FVector::ZeroVector;
		if (Faction == 2) { At = FVector(0.f, 0.f, 78.f) + FVector(16.f, bLeftArm ? -15.f : 15.f, 44.f) * Big[Kind - 1]; }
		Put(On, FString::Printf(TEXT("PZ_%c_Spalla%d%s"), F, Sh, bLeftArm ? TEXT("S") : TEXT("")), GPieceSpot[K][1][Sh - 1], At, bLeftArm, Arm, Arm);
	}
	if (Bk)
	{
		const FVector At = Faction == 0 ? FVector(0.f, 0.f, 130.f) : (Faction == 1 ? FVector(0.f, 0.f, 22.f) : FVector(0.f, 0.f, 78.f) + FVector(8.f, 0.f, 44.f) * Big[Kind - 1]);
		Put(Trunk, FString::Printf(TEXT("PZ_%c_Schiena%d"), F, Bk), GPieceSpot[K][2][Bk - 1], At, false, EyeLimb::Back, 0);
	}
}

/** I pezzetti che pendono e molleggiano (Terra/EyeAlive.cpp), sulle giunture del giocatore. */
void FEyeAvatar::BuildAlive()
{
	static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	const FVector Chest(0.f, 0.f, Faction == 0 ? 96.f : (Faction == 1 ? 0.f : 78.f));
	Loose.Build(Faction, Kind, [&](uint8 Where, const TCHAR* Mesh, const FVector& At, const FRotator& Rot, float Scale) -> UStaticMeshComponent*
	{
		USceneComponent* Trunk = Core ? Core : Root;
		if ((Where == FEyeLoose::Head && Style.V[FEyeStyle::Head]) || (Where == FEyeLoose::Chest && At.X < 4.f && (Style.V[FEyeStyle::Back] || Style.V[FEyeStyle::Pauldron]))) { return nullptr; }   // i pendagli non entrano nei pezzi scelti
		switch (Where)
		{
		case FEyeLoose::Head: return Neck ? Model(Neck, Mesh, At, Rot, FVector(Scale)) : nullptr;
		case FEyeLoose::Belly: return Model(Trunk, Mesh, Chest + FVector(-26.f, 0.f, 2.f) * Big[Kind - 1] + At, Rot, FVector(Scale));
		case FEyeLoose::HandR: case FEyeLoose::HandL: { USceneComponent* A = HaloArm[Where == FEyeLoose::HandR ? 0 : 2]; return A ? Model(A, Mesh, At, Rot, FVector(Scale)) : nullptr; }
		case FEyeLoose::WingR: case FEyeLoose::WingL:
		{
			const int32 s = Where == FEyeLoose::WingR ? 0 : 1;
			return GoldWing[s] ? Model(GoldWing[s], Mesh, FRotator(0.f, s ? -16.f : 16.f, 0.f).RotateVector(At), Rot, FVector(Scale)) : nullptr;
		}
		default: return Model(Trunk, Mesh, Chest + At, Rot, FVector(Scale));
		}
	});
}

/** Un colpo preso: non si sa da dove, il corpo si piega indietro; a volte un pezzetto si stacca. */
void FEyeAvatar::Struck(float Power)
{
	const float Side = FMath::FRandRange(-0.8f, 0.8f);
	Living.Hit(-0.8f, Side, Power); Loose.Hit(FVector(-0.8f, Side, 0.f), Power);
	if (FMath::FRand() > 0.35f * Power) { return; }
	if (UStaticMeshComponent* Off = Loose.Break())
	{
		Off->SetVisibility(false);
		if (AEyeTerraFX* FX = Owner ? AEyeTerraFX::Get(Owner) : nullptr) { FX->Debris(Off->GetComponentLocation(), Faction == 0 ? FLinearColor(0.16f, 0.14f, 0.12f) : (Faction == 1 ? FLinearColor(0.9f, 0.75f, 0.4f) : FLinearColor(0.12f, 0.06f, 0.08f)), 5, FVector(0.f, 0.f, 200.f), 260.f, 3.f); }
	}
}

/** I SEGUACI: macchine guidate dall'Occhio. Nel braccio destro gira un tamburo con tre armi. */
void FEyeAvatar::BuildRobot(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin)
{
	const FVector O = FVector::ZeroVector, Chest(0.f, 0.f, 96.f);
	const FRotator R0 = FRotator::ZeroRotator;
	Put(Root, TEXT("Busto"), Chest, R0);
	Skin(Root, TEXT("GuscioPetto"), EyeLimb::Chest, Chest, nullptr, R0);
	Skin(Root, TEXT("GuscioSchiena"), EyeLimb::Back, Chest, nullptr, R0);
	Neck = Joint(Root, FVector(-1.3f, 0.f, 154.8f));
	Put(Neck, TEXT("Testa"), O, R0);
	Skin(Neck, TEXT("GuscioTesta"), EyeLimb::Head, O, nullptr, R0);
	AimRoot = Joint(Root, FVector(0.f, 0.f, 148.f));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? -1.f : 1.f;
		const FString L = s == 0 ? TEXT("S") : TEXT("");
		auto Limb = [&](USceneComponent* J, const TCHAR* N, uint8 Bit) { Put(J, *(FString(N) + L), O, R0); Skin(J, *(FString(TEXT("Guscio")) + N + L), Bit, O, nullptr, R0); };
		const uint8 Arm = s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR, Leg = s == 0 ? EyeLimb::LegL : EyeLimb::LegR;
		Shoulder[s] = Joint(AimRoot, FVector(-2.2f, Side * 20.3f, -1.9f));
		USceneComponent* Out = Joint(Shoulder[s], O);
		Out->SetRelativeRotation(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Side * 7.f)));
		Limb(Out, TEXT("Braccio"), Arm);
		Elbow[s] = Joint(Out, FVector(0.f, 0.f, -27.7f));
		Limb(Elbow[s], TEXT("Avambraccio"), Arm);
		Hip[s] = Joint(Root, FVector(2.7f, Side * 11.1f, 97.6f));
		Limb(Hip[s], TEXT("Coscia"), Leg);
		Knee[s] = Joint(Hip[s], FVector(0.f, 0.f, -46.8f));
		Limb(Knee[s], TEXT("Stinco"), Leg);
	}
	// (Claude di Manu) niente tamburo sul braccio: il robot impugna le armi con le due mani (BuildGuns, HoldGun)
}

/** (Claude di Manu) Le due mani del robot sull'arma: la destra all'impugnatura, la sinistra sotto la canna; ricaricando la sinistra scende al caricatore. */
bool FEyeAvatar::HoldGun(int32 s, float Reload)
{
	if (!Kind || Faction != EyeFaction::Eye || ShownGun < 0 || !Gun[ShownGun] || !Shoulder[s] || !Elbow[s]) { return false; }
	const bool bLong = ShownGun == 3;
	FVector At = s == 1 ? (bLong ? FVector(0.f, 0.f, -10.f) : FVector(-5.f, 0.f, -5.f)) : (bLong ? FVector(8.f, 0.f, 8.f) : FVector(ShownGun == 0 ? -2.f : 15.f, -1.f, ShownGun == 0 ? -7.f : -3.f));
	if (s == 0) { At = FMath::Lerp(At, FVector(4.f, -5.f, -17.f + 4.f * FMath::Sin(Time * 11.f)), Reload); }
	const FVector G = Gun[ShownGun]->GetRelativeTransform().TransformPosition(At) - Shoulder[s]->GetRelativeLocation();
	const float L1 = FMath::Max(10.f, (float)Elbow[s]->GetRelativeLocation().Size()), L2 = L1 * 1.18f, Fl = FVector2D(G.X, G.Y).Size();
	const EyeMotion::FLeg Arm = EyeMotion::Solve(Fl, -G.Z, L1, L2);
	const float Th = FMath::RadiansToDegrees(FMath::Atan2(Fl, -(float)G.Z));
	Shoulder[s]->SetRelativeRotation(FRotator(2.f * Th - Arm.Hip, FMath::RadiansToDegrees(FMath::Atan2(G.Y, G.X)), 0.f));
	Elbow[s]->SetRelativeRotation(FRotator(-Arm.Knee, 0.f, 0.f));
	return true;
}

/** I FEDELI: la statua viva. Il corpo sta sul nucleo che ondeggia; le ali, l'aureola e le mani sono quelle del Serafino. */
void FEyeAvatar::BuildAngel(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin)
{
	const FVector O = FVector::ZeroVector;
	const FRotator R0 = FRotator::ZeroRotator;
	CoreZ = Kind == 1 ? 132.f : (Kind == 2 ? 128.f : 118.f);
	Core = Joint(Root, FVector(0.f, 0.f, CoreZ));
	Put(Core, TEXT("Corpo"), O, R0);
	Skin(Core, TEXT("GuscioPetto"), EyeLimb::Chest, O, nullptr, R0);
	Skin(Core, TEXT("GuscioSchiena"), EyeLimb::Back, O, nullptr, R0);
	if (Kind != 2)
	{
		Rings[1] = Joint(Core, FVector(0.f, 0.f, -10.f));
		Skin(Rings[1], TEXT("GuscioGonna"), EyeLimb::LegL | EyeLimb::LegR, FVector(0.f, 0.f, 10.f), nullptr, R0);
	}
	Neck = Joint(Core, FVector(-1.43f, 0.f, 52.28f));
	Model(Neck, TEXT("S_Testa"));
	Skin(Neck, TEXT("GuscioTesta"), EyeLimb::Head, O, nullptr, R0);
	AimRoot = Joint(Root, FVector(0.f, 0.f, 148.f));
	for (int32 s = 0; s < 2; ++s)
	{
		const float Side = s == 0 ? 1.f : -1.f;      // 0 a destra, come HaloArm
		const uint8 Arm = s == 0 ? EyeLimb::ArmR : EyeLimb::ArmL, Leg = s == 0 ? EyeLimb::LegR : EyeLimb::LegL;
		USceneComponent* A = HaloArm[s * 2] = Joint(Core, FVector(-2.42f, Side * 22.33f, 42.7f));
		Shell(Model(A, s == 0 ? TEXT("S_Braccio") : TEXT("S_BraccioS")), Arm, s == 0 ? TEXT("S_BraccioRotto") : TEXT("S_BraccioRottoS"));
		Skin(A, s == 0 ? TEXT("GuscioSpalla") : TEXT("GuscioSpallaS"), Arm, O, nullptr, R0);
		const FVector Palm(PalmAt.X, Side * PalmAt.Y, PalmAt.Z);
		if (Kind == 1) { MorphOld.Add(Put(A, s == 0 ? TEXT("Lancia") : TEXT("Bilancia"), Palm, s == 0 ? FRotator(62.f, 0.f, 0.f) : R0)); }
		if (Kind == 2)
		{
			MorphOld.Add(Put(A, TEXT("Anello"), Palm, R0));   // (con le armi nuove i due anelli non servono piu')
			GoldWing[s] = Joint(Core, FVector(-13.f, Side * 7.f, 38.f));
			Skin(GoldWing[s], s == 0 ? TEXT("Ala") : TEXT("AlaS"), Leg, O, s == 0 ? TEXT("AlaOssa") : TEXT("AlaOssaS"), FRotator(0.f, Side * 16.f, 0.f));
			GoldWing[2 + s] = Joint(Core, FVector(-15.f, Side * 7.f, 14.f));
			Put(GoldWing[2 + s], s == 0 ? TEXT("AlaBassa") : TEXT("AlaBassaS"), O, FRotator(0.f, Side * 24.f, 0.f));
			Blade[s] = Joint(Core, FVector(-2.f, Side * 7.f, -16.f));
			Put(Blade[s], s == 0 ? TEXT("Gamba") : TEXT("GambaS"), O, R0);
			Skin(Blade[s], s == 0 ? TEXT("GuscioGamba") : TEXT("GuscioGambaS"), Leg, O, nullptr, R0);
		}
	}
	if (Kind == 1) { Rings[0] = Joint(Core, FVector(-24.f, 0.f, 66.f)); Put(Rings[0], TEXT("Aureola"), O, R0); }
	if (Kind == 3)
	{
		Skin(Core, TEXT("Organo"), EyeLimb::Back, O, TEXT("OrganoRotto"), R0);
		for (int32 i = 0; i < 3; ++i) { Mask[i] = Joint(Core, O); Put(Mask[i], TEXT("Maschera"), O, R0); }
	}
	BuildSoul();
}

/** I FNORD: lo scheletro della cacciatrice, alla scala della classe (SCALA in Tools/classi_fnord_blender.py). */
void FEyeAvatar::BuildQueen(TFunctionRef<UStaticMeshComponent*(USceneComponent*, const TCHAR*, const FVector&, const FRotator&)> Put, TFunctionRef<void(USceneComponent*, const TCHAR*, uint8, const FVector&, const TCHAR*, const FRotator&)> Skin)
{
	bSpider = true;
	static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
	const FVector K = Big[Kind - 1], C(0.f, 0.f, 78.f), Waist = C + FVector(-26.f, 0.f, 2.f) * K, O = FVector::ZeroVector;
	const FRotator R0 = FRotator::ZeroRotator;
	Put(Root, TEXT("Corpo"), C, R0);
	Skin(Root, TEXT("GuscioPetto"), EyeLimb::Chest, C, nullptr, R0);
	Skin(Root, TEXT("GuscioDorso"), EyeLimb::Back, C, nullptr, R0);
	Skin(Root, TEXT("GuscioAnche"), EyeLimb::Chest, C, nullptr, R0);
	UStaticMeshComponent* Gut = Put(Root, TEXT("Addome"), Waist, R0);
	Loose.Pump(Gut);
	Skin(Root, TEXT("GuscioVentre"), EyeLimb::Chest, Waist, nullptr, R0);
	if (Shells.Num()) { Loose.Pump(Shells.Last().C); }
	Skin(Root, TEXT("GuscioCoda"), EyeLimb::Back, Waist, nullptr, R0);
	if (Shells.Num()) { Loose.Pump(Shells.Last().C); }
	if (Kind == 1) { Skin(Root, TEXT("GuscioUovaD"), EyeLimb::LegR | EyeLimb::Back, Waist, nullptr, R0); Skin(Root, TEXT("GuscioUovaS"), EyeLimb::LegL | EyeLimb::Back, Waist, nullptr, R0); }
	if (Kind == 2) { Skin(Root, TEXT("GuscioManto"), EyeLimb::Back, C, nullptr, R0); }
	Neck = Joint(Root, C + FVector(44.f, 0.f, 62.f) * K);
	Put(Neck, TEXT("Testa"), O, R0);
	Skin(Neck, TEXT("GuscioTesta"), EyeLimb::Head, O, nullptr, R0);
	static const float A[3] = { 50.f, 92.f, 138.f };
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 sd = i < 3 ? -1 : 1, k = i % 3;
		const float Ar = FMath::DegreesToRadians(A[k]);
		SpiderLeg[i] = Joint(Root, C + FVector(21.f * FMath::Cos(Ar) + 1.f, sd * 17.5f * FMath::Sin(Ar), -5.f) * K);
		SpiderLeg[i]->SetRelativeRotation(FRotator(0.f, sd * A[k], 0.f));
		BuildSpiderLeg(i, GKind[Faction][Kind - 1]);
	}
	AimRoot = Joint(Root, FVector(13.f, 0.f, 73.f));
	for (int32 s = 0; s < 2; ++s)
	{
		Scythe[s] = Joint(Root, C + FVector(32.f, s == 0 ? -14.f : 14.f, 31.f) * K);
		Skin(Scythe[s], TEXT("Braccio"), s == 0 ? EyeLimb::ArmL : EyeLimb::ArmR, O, TEXT("BraccioOssa"), R0);
		ScytheLow[s] = Joint(Scythe[s], FVector(15.f, 0.f, 29.f) * K);
		MorphOld.Add(Put(ScytheLow[s], TEXT("Arma"), O, R0));
	}
}

/** Il tamburo gira finche' l'arma scelta e' in cima, distesa; le altre due si ripiegano indietro. */
void FEyeAvatar::TurnDrum(float Dt, int32 Pick)
{
	if (!Drum) { return; }
	ArmPick = FMath::Clamp(Pick, 0, 2);
	const float R = Kind == 3 ? 3.9f : 5.2f, Turn = FMath::FindDeltaAngleDegrees(DrumYaw, -120.f * ArmPick);
	DrumYaw = Dt > 100.f ? -120.f * ArmPick : FRotator::NormalizeAxis(DrumYaw + FMath::Clamp(Turn, -520.f * Dt, 520.f * Dt));
	Drum->SetRelativeRotation(FRotator(0.f, DrumYaw, 0.f));
	for (int32 i = 0; i < 3; ++i)
	{
		if (!ArmSlot[i]) { continue; }
		ArmOut[i] = Dt > 100.f ? (i == ArmPick ? 1.f : 0.f) : FMath::FInterpConstantTo(ArmOut[i], i == ArmPick ? 1.f : 0.f, Dt, 4.5f);
		const float K = FMath::SmoothStep(0.f, 1.f, ArmOut[i]), G = FMath::DegreesToRadians(120.f * i);
		ArmSlot[i]->SetRelativeLocation(FVector(FMath::Cos(G), FMath::Sin(G), 0.f) * R * FMath::Lerp(1.6f, 1.1f, K) + FVector(0.f, 0.f, -3.f));
		ArmSlot[i]->SetRelativeRotation(FRotator(0.f, 120.f * i, 0.f).Quaternion() * FRotator(118.f * (1.f - K), 0.f, 0.f).Quaternion());
		ArmSlot[i]->SetRelativeScale3D(FVector(FMath::Lerp(0.62f, 1.f, K)));
	}
}

/** Le armi che si trasformano sul corpo intero: al posto dell'avambraccio dei robot, davanti alla mano dei Fedeli, zampe intere dei Fnord. */
void FEyeAvatar::BuildMorph()
{
	if (!FEyeMorphArms::Has(Faction, Kind)) { return; }
	if (Faction == EyeFaction::Eye && Elbow[1])
	{
		for (USceneComponent* C : Elbow[1]->GetAttachChildren()) { MorphOld.Add(::Cast<UStaticMeshComponent>(C)); }
	}
	for (int32 s = 0; s < 2; ++s)
	{
		if (Faction != EyeFaction::Fnord || !Scythe[s]) { continue; }
		for (USceneComponent* C : Scythe[s]->GetAttachChildren()) { MorphOld.Add(::Cast<UStaticMeshComponent>(C)); }
		MorphLimb[s] = Joint(Scythe[s], FVector::ZeroVector);
	}
	if (Faction == EyeFaction::Faithful && HaloArm[0]) { MorphLimb[0] = Joint(HaloArm[0], PalmAt); }   // l'arma sta nel palmo ma guarda sempre avanti, dritta
	const bool bOk = Morph.Build(Faction, Kind, [&](int32 W, int32 Side, const TCHAR* Mesh, FTransform& Base) -> UStaticMeshComponent*
	{
		USceneComponent* On = nullptr;
		if (Faction == EyeFaction::Eye) { On = Elbow[1]; Base = FTransform(FRotationMatrix::MakeFromXZ(FVector(0.f, 0.f, -1.f), FVector(-1.f, 0.f, 0.f)).ToQuat(), FVector(0.f, 0.f, -25.f)); }
		else if (Faction == EyeFaction::Faithful) {
			const bool bCuff = Kind == 2 && FString(Mesh).EndsWith(TEXT("_N"));   // il bracciale segue il polso, il resto la mira
			On = bCuff ? HaloArm[0] : MorphLimb[0];
			Base = FTransform(FQuat(FVector::ForwardVector, PI), (bCuff ? PalmAt : FVector(6.f, 0.f, 4.f)) + FEyeMorphArms::Float(Kind, W, Mesh) * 1.4f, FVector(bCuff ? 1.f : 1.3f));
		}
		else { On = MorphLimb[Side ? 0 : 1]; const float Sc = Kind == 2 ? 0.85f : 1.05f; Base = FTransform(FQuat::Identity, FVector(104.f * (Kind == 2 ? 1.35f : 1.f), 0.f, 14.f) * Sc, FVector(Sc, Side ? -Sc : Sc, Sc)); }
		UStaticMeshComponent* C = On ? Model(On, Mesh, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1.f)) : nullptr;
		if (C) { C->SetRelativeTransform(Base); C->SetVisibility(On->IsVisible(), false); }
		return C;
	});
	if (bOk) { for (UStaticMeshComponent* C : MorphOld) { if (C) { C->SetHiddenInGame(true); } } }
}

/** Dopo la posa comune: i pezzi che hanno solo le classi. */
void FEyeAvatar::TickKind(float Dt, const FEyeAvatarIn& In)
{
	if (!Kind) { return; }
	TurnDrum(Dt, In.ArmPick);
	if (In.bMorph && !Morph.IsOn() && !bMorphTried) { bMorphTried = true; BuildMorph(); }
	if (Morph.IsOn())
	{
		ArmPick = FMath::Clamp<int32>(In.ArmPick, 0, 2);
		for (int32 s = 0; s < 2; ++s) { if (MorphLimb[s] && ScytheLow[s]) { MorphLimb[s]->SetRelativeRotation(FRotator(-14.f + 0.7f * ScytheLow[s]->GetRelativeRotation().Pitch, 0.f, 0.f)); } }
		if (Faction == EyeFaction::Faithful && MorphLimb[0] && Root) { MorphLimb[0]->SetWorldRotation(Root->GetComponentQuat() * FRotator(SmoothPitch, 0.f, 0.f).Quaternion()); }
		FEyeMorphIn M;
		M.Pick = In.ArmPick; M.Kick[0] = M.Kick[1] = Kick; M.Ammo = In.Ammo; M.Aim = (In.Flags & EyePoseFlags::Aim) ? 1.f : 0.f;
		if (In.Flags & EyePoseFlags::Reload) { MorphLoad += Dt; M.Reload = FMath::Clamp(MorphLoad / 1.4f, 0.f, 1.f); } else { MorphLoad = 0.f; }
		Morph.Tick(Dt, M);
	}
	for (int32 s = 0; s < 2; ++s)
	{
		if (!Blade[s]) { continue; }
		// i piedi dell'Arcangelo sono lame: restano indietro nel volo, si incrociano appena
		const bool bShow = !(In.Lost & (s == 0 ? EyeLimb::LegR : EyeLimb::LegL));
		if (Blade[s]->IsVisible() != bShow) { Blade[s]->SetVisibility(bShow, true); }
		Blade[s]->SetRelativeRotation(FRotator(-FMath::Min(SmoothSpeed, 900.f) * 0.045f - FootKick * (s ? 0.f : -120.f) + FMath::Sin(Time * 1.4f + s * 1.3f) * 3.f, 0.f, (s == 0 ? -1.f : 1.f) * 2.5f));
	}
	static const FVector At[3] = { FVector(14.f, -58.f, 44.f), FVector(14.f, 60.f, 58.f), FVector(14.f, 52.f, -8.f) };
	for (int32 i = 0; i < 3; ++i)
	{
		if (!Mask[i]) { continue; }
		const float T = Time * (0.9f + 0.17f * i) + i * 2.f;
		Mask[i]->SetRelativeLocation(At[i] + FVector(FMath::Sin(T * 0.7f) * 6.f + Kick * 14.f, FMath::Cos(T * 0.8f) * 5.f, FMath::Sin(T) * 7.f));
		Mask[i]->SetRelativeRotation(FRotator(SmoothPitch * 0.4f, -At[i].Y * 0.4f + FMath::Sin(T * 0.6f) * 9.f, FMath::Sin(T * 0.9f) * 8.f));
		if (Mask[i]->IsVisible() == (In.OwnEye > 0.f)) { Mask[i]->SetVisibility(In.OwnEye <= 0.f, true); }
	}
}
