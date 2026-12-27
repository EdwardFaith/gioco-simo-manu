// EYE IN THE SKY - (Claude di Simo) LE MORTI DEI SOLDATI, stile "cinematografico" (scelto da Simo).
//
// Ogni colpo ha la sua morte: il fucile fa barcollare e sedere, o piegarsi sulla ferita, o girare su se stessi; alla testa ci si spegne; i colpi
// forti fanno volare, sbattere e scivolare; il fuoco fa dimenare; la scossa irrigidisce. Il corpo poggia sempre sul punto piu' basso (piedi,
// ginocchia, bacino, testa: cosi' ci si puo' inginocchiare e sedere) e quando e' fermo si adatta a gradini e macerie.
// Tre corpi: chi ha le gambe (Seguaci, banditi, abitanti), i cerchi dei Fedeli (cadono come una moneta), il ragno Fnord (zampe rattrappite).
// Prova: -EyeMorteTest (Terra/EyeImpactTest.cpp).
#include "Terra/EyeTerraEnemy.h"
#include "Core/EyePose.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace EyeDeath
{
	// gradi. P busto (+ all'indietro), R di lato, Y giro sul proprio asse, H testa (+ in su) e di lato; per braccio: avanti, in fuori, gomito;
	// per gamba: avanti, ginocchio. Prima il braccio e la gamba sinistri.
	struct FKey { float T, P, R, Y, HP, HY, A0, O0, E0, A1, O1, E1, H0, K0, H1, K1; };
	constexpr int32 NumF = 15;
	enum EClip : uint8 { Sit = 0, Fold, Spin, Drop, Front, Burn, Stiff, FlyBack, LandBack, FlyFront, LandFront, NumClips };

	static const FKey KSit[] = {
		{ 0.08f, 16,  6, 12, -22, 10,  30, 20, 60,  70, 35, 40,  -6,  6,  10, 14 },
		{ 0.30f, 10, -5, -8, -10, -8,  10, 30, 50,  40, 50, 30, -28, 12,  18, 20 },
		{ 0.55f,  2,  4,  4, -28,  6,  20, 15, 70,  25, 25, 60,  20, 48, -20, 40 },
		{ 0.85f, 22,  3,  0,  -8,  0,   0, 30, 20,  10, 40, 25,  82, 50,  70, 34 },
		{ 1.12f, 83,  0,  0,  10,  0, 100, 55, 30,  60, 70, 20,  62, 88,  34, 30 },
		{ 1.22f, 78,  0,  0,  -6,  0,  90, 60, 30,  60, 74, 10,  60, 92,  30, 34 },
		{ 1.36f, 88,  1,  0,   2, 10,  70, 66, 30,  40, 70, 10,  56, 88,  10, 18 },
		{ 1.90f, 88,  3,  0,   4, 28,  40, 72, 30,  20, 60, 12,   8, 14,   2,  6 } };
	static const FKey KFold[] = {
		{ 0.10f, -18,  0,  6,  20,  0,  50, -6, 95,  46, -8, 98,  -4,  8,  12, 16 },
		{ 0.40f, -26,  6, -6, -20,  0,  45, -8, 100, 42, -8, 104, 30, 60,  -6, 48 },
		{ 0.75f,  -6, -4,  0, -34,  8,  35, -6, 100, 30, -4, 96,   4, 88,  -8, 92 },
		{ 0.98f, -16,  0,  0, -38, 10,  26,  2, 80,  16,  6, 70,   0, 90, -10, 94 },
		{ 1.36f, -89,  2,  0,   8, 26, 120, 24, 50,  10, 24, 34,   2, 18,   0, 26 },
		{ 1.46f, -84,  0,  0,  -4, 26, 130, 26, 40,  10, 28, 26,   2, 14,   0, 20 },
		{ 1.62f, -89,  2,  0,   6, 34, 158, 24, 34,   8, 26, 14,   0,  8,   0, 14 } };
	static const FKey KSpin[] = {
		{ 0.10f,  8, 10,  50,   0,  30,  80, 60, 20, -20, 40, 20,  10, 20, -10, 10 },
		{ 0.35f,  4,-12, 130, -10,  20,  60, 75, 20,  70, 70, 20, -20, 16,  26, 30 },
		{ 0.62f, 20, -8, 165, -15,   0,  60, 40, 40,  50, 40, 40,  10, 60, -10, 40 },
		{ 1.02f, 84, -4, 172,  14,   0, 140, 40, 24, 110, 50, 30,   0, 30,   0, 12 },
		{ 1.12f, 78, -2, 172,   0,   0, 150, 36, 24, 100, 50, 26,   0, 26,   0, 10 },
		{ 1.36f, 89,  0, 172,   6,  40, 164, 26, 24,  12, 30, 12,   0, 10,   0,  4 } };
	static const FKey KDrop[] = {   // alla testa: si spegne di colpo e cade su se stesso
		{ 0.05f,  8,  0,  0,  40, 14,  10,  8, 20,  20, 10, 30,   0,  4,   4,  6 },
		{ 0.24f,  4,  5,  6,  24,  6,   2,  4,  8,   4,  6, 10,  24, 50,  20, 46 },
		{ 0.48f,  6, 10, 14, -38,  0,   0,  6,  5,   2,  6,  6,  58,116,  50,108 },
		{ 0.66f, 24, 16, 20, -20, 10,  10, 24,  8,   4, 26,  8,  62,118,  48,100 },
		{ 0.92f, 86, 10, 22,   6, 40,  40, 56, 18,   8, 56, 10,  56,104,  36, 80 },
		{ 1.50f, 89,  4, 22,   2, 50,  36, 64, 20,   6, 54, 10,  20, 36,   8, 18 } };
	static const FKey KFront[] = {   // colpito alle spalle: il petto va avanti, un passo, ginocchia, faccia a terra
		{ 0.09f,  10,  0, -6,  28,  0, -40, 34, 20, -48, 40, 20, -14,  8,   8, 10 },
		{ 0.34f, -20,  5,  4,  -4,  0,  60, 40, 30, -20, 36, 20,  36, 30, -30, 20 },
		{ 0.62f, -12, -4,  0, -16,  0,  70, 24, 40,  50, 24, 40,   4, 80,  -6, 86 },
		{ 0.94f, -88,  0,  0,  18, 10, 130, 30, 40, 100, 40, 50,   0, 30,   0, 22 },
		{ 1.03f, -83,  0,  0,   0, 20, 140, 30, 34,  90, 44, 44,   0, 26,   0, 16 },
		{ 1.25f, -89,  2,  0,   6, 36, 160, 26, 26,  40, 50, 40,   0, 12,   0,  5 } };
	static const FKey KBurn[] = {
		{ 0.20f,   6,  4,  20,  16, 10, 140, 40, 40, 110, 50, 60,  20, 24, -16, 20 },
		{ 0.55f, -10, -6, -40, -10,-20,  90, 50, 80, 150, 40, 40, -20, 20,  24, 36 },
		{ 0.90f,   8,  6,  30,  22, 20, 150, 30, 50,  80, 60, 70,  22, 30, -14, 26 },
		{ 1.25f, -12, -4, -10, -24,  0,  70, 20, 100, 90, 24, 90,   2, 86,  -8, 90 },
		{ 1.70f, -86,  4,   0,  10, 20, 110, 20, 90,  70, 30, 90,  10, 40,   4, 50 },
		{ 2.40f, -84, 24,   0, -24, 20,  80,  6, 112, 60, 14, 104, 48, 84,  30, 74 } };
	static const FKey KStiff[] = {   // la scossa: rigido, trema, e va giu' tutto d'un pezzo
		{ 0.07f,   6,  0,  0, -34,  0,  40, 50, 90,  35, 55, 95,  -4,  4,   6,  8 },
		{ 0.85f,  10,  2,  4, -36,  4,  44, 50, 92,  40, 54, 92,  -4,  3,   4,  6 },
		{ 1.26f,  88,  0,  4, -10,  4,  60, 60, 80,  56, 60, 70,  14, 10,   4, 30 },
		{ 1.36f,  83,  0,  4, -14,  4,  60, 60, 74,  56, 60, 66,  14, 12,   4, 26 },
		{ 2.10f,  88,  2,  4,   4, 30,  30, 60, 20,  14, 56, 14,   8, 16,   2,  6 } };
	static const FKey KFlyBack[] = {
		{ 0.07f,  14, 0, 0, -30, 0,  60, 20, 40,  75, 25, 30,  14, 10,  26, 14 },
		{ 0.30f,  48, 0, 0, -34, 0,  98, 28, 12,  92, 34, 10,  58, 22,  40, 12 },
		{ 0.80f,  78, 0, 0, -12, 0, 112, 50, 15,  90, 60, 10,  50, 26,  66, 34 } };
	static const FKey KLandBack[] = {
		{ 0.07f, 95, 0, 0, -26,  0, 124, 56, 10, 130, 66, 10,  78, 30,  60, 22 },
		{ 0.30f, 84, 0, 0,  10,  0, 100, 70, 20,  72, 74, 10,  40, 44,  20, 16 },
		{ 0.55f, 90, 0, 0,  -2,-16,  80, 72, 24,  50, 70, 10,  18, 28,   6,  8 },
		{ 0.95f, 88, 3, 0,   3,-32,  60, 74, 26,  26, 64, 10,   6, 14,   2,  6 } };
	static const FKey KFlyFront[] = {
		{ 0.07f,  10, 0, 0,  30, 0, -50, 24, 20, -60, 30, 16, -20, 14,  -8, 20 },
		{ 0.30f, -44, 0, 0,  20, 0, -30, 50, 20, -40, 56, 14, -36, 26, -22, 14 },
		{ 0.80f, -78, 0, 0,  10, 0,  60, 60, 20,  30, 66, 14, -22, 30, -34, 20 } };
	static const FKey KLandFront[] = {
		{ 0.07f, -96, 0, 0,  26,  0, 120, 40, 40, 100, 50, 40, -34, 60, -24, 44 },
		{ 0.30f, -84, 0, 0,   0, 10, 140, 36, 34,  90, 50, 40, -10, 34,  -6, 24 },
		{ 0.55f, -90, 0, 0,  12, 24, 154, 30, 28,  60, 54, 40,  -2, 16,   0, 12 },
		{ 0.95f, -89, 2, 0,   6, 38, 162, 26, 24,  30, 50, 30,   0, 10,   0,  5 } };

	struct FClipDef { const FKey* K; int32 N; float Slam; };   // Slam: quando il corpo batte a terra
	static const FClipDef Clips[NumClips] = {
		{ KSit, UE_ARRAY_COUNT(KSit), 1.12f }, { KFold, UE_ARRAY_COUNT(KFold), 1.36f }, { KSpin, UE_ARRAY_COUNT(KSpin), 1.02f }, { KDrop, UE_ARRAY_COUNT(KDrop), 0.92f },
		{ KFront, UE_ARRAY_COUNT(KFront), 0.94f }, { KBurn, UE_ARRAY_COUNT(KBurn), 1.7f }, { KStiff, UE_ARRAY_COUNT(KStiff), 1.26f },
		{ KFlyBack, UE_ARRAY_COUNT(KFlyBack), 99.f }, { KLandBack, UE_ARRAY_COUNT(KLandBack), 99.f }, { KFlyFront, UE_ARRAY_COUNT(KFlyFront), 99.f }, { KLandFront, UE_ARRAY_COUNT(KLandFront), 99.f } };

	/** La posa al tempo T; prima della prima chiave si resta alla prima (ci pensa la sfumatura dalla posa di quando era vivo). */
	static void Sample(uint8 C, float T, float (&Out)[NumF])
	{
		const FClipDef& D = Clips[C < NumClips ? C : 0];
		int32 i = 0;
		while (i < D.N - 1 && D.K[i + 1].T <= T) { ++i; }
		const float* A = &D.K[i].P;
		const float* B = &D.K[FMath::Min(i + 1, D.N - 1)].P;
		const float Len = i + 1 < D.N ? D.K[i + 1].T - D.K[i].T : 1.f;
		const float U = FMath::Clamp((T - D.K[i].T) / Len, 0.f, 1.f);
		// il busto che cade accelera (gravita'); il resto parte e arriva morbido
		const float Soft = EyeMotion::Ease(U), Heavy = U * U;
		for (int32 k = 0; k < NumF; ++k)
		{
			const bool bFalls = k == 0 && FMath::Abs(B[0]) > FMath::Abs(A[0]) + 30.f;
			Out[k] = FMath::Lerp(A[k], B[k], bFalls ? Heavy : Soft);
		}
	}

	static uint8 Pick(uint8 Hit, bool bHeadShot, bool bBack, int32 Dice)
	{
		using namespace EyeImpact;
		const uint8 Mark = Style(Hit).Mark;
		if (bHeadShot) { return Drop; }
		if (Mark == MShock) { return Stiff; }
		if (Hit == Fire || Mark == MSwarm || (Mark == MBurn && Hit == Plasma)) { return Burn; }
		if (Mark == MAcid) { return Fold; }
		if (!bBack) { return Front; }
		if (Hit == Blade || Hit == Claw) { return Dice % 2 ? Spin : Fold; }
		if (Hit == Light || Hit == Beam) { return Dice % 3 ? Fold : Sit; }
		static const uint8 Any[3] = { Sit, Fold, Spin };
		return Any[Dice % 3];
	}
}

/** Alla morte: che caduta e', la posa di quando era vivo, e l'arma che scappa di mano. */
void AEyeTerraEnemy::StartDeath(int32 Style)
{
	if (IsCelestial() || Kind == EEyeEnemyKind::Spider) { return; }
	FDeathPose& D = Death;
	D = FDeathPose();
	D.bOn = true;
	const float G = FMath::Max(60.f, (float)EyeTerra::GravityAt(GetActorLocation().X));
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector L = GetActorLocation();
	const bool bHigh = !MoveState.bGround && W && !Cast<APawn>(GetOwner()) && L.Z - W->GroundNear(L, 60.f) > 140.f;
	D.bFly = Vel.Z > G * 0.2f || bHigh;
	static const int32 Forced = [] { int32 N = -1; FParse::Value(FCommandLine::Get(), TEXT("EyeMorteDado="), N); return N; }();   // (prova) sempre la stessa variante
	D.Dice = (uint8)(Forced >= 0 ? Forced : FMath::RandRange(0, 5));
	D.Clip = D.bFly ? (bFallBack ? EyeDeath::FlyBack : EyeDeath::FlyFront) : EyeDeath::Pick(DeadHit, Style == 1, bFallBack, D.Dice);
	if (Body) { D.BodyAt = Body->GetRelativeLocation(); D.BodyRot = Body->GetRelativeRotation().Quaternion(); }
	for (const FEyeBodyPart& P : Parts) { D.Was.Add(P.Pivot ? P.Pivot->GetRelativeRotation().Quaternion() : FQuat::Identity); }
	for (const auto& R : ModelRings) { D.RingWas.Add(R.IsValid() ? R->GetRelativeRotation().Quaternion() : FQuat::Identity); }
	DropGun();
}

FString AEyeTerraEnemy::DeathInfo() const
{
	return FString::Printf(TEXT("colpo %d caduta %d volo %d atterrato %d busto %.0f quota %.0f armi a terra %d pos %.0f %.0f %.0f"), DeadHit, Death.Clip, Death.bFly, Death.bLanded, Death.Pitch, Death.Z, FlyModels.Num(), GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z);
}

void AEyeTerraEnemy::DropGun()
{
	if (Weapon == INDEX_NONE || !Parts.IsValidIndex(Weapon) || !Parts[Weapon].Pivot || Parts[Weapon].bDetached || GetOwner()) { return; }
	TArray<USceneComponent*> Ch;
	Parts[Weapon].Pivot->GetChildrenComponents(false, Ch);
	const FVector Side = FMath::VRand().GetSafeNormal2D();
	for (USceneComponent* C : Ch)
	{
		UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(C);
		if (!Prim || !Prim->GetVisibleFlag()) { continue; }
		const UStaticMeshComponent* SM = Cast<UStaticMeshComponent>(Prim);
		if (SM && SM->GetStaticMesh() && SM->GetStaticMesh()->GetName().Contains(TEXT("V_Braccia"))) { continue; }   // le braccia dell'insetto restano attaccate
		if (UEyeBlockMesh* B = Cast<UEyeBlockMesh>(Prim)) { EyeBlocks::Sleep(B); }
		Prim->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Prim->SetUsingAbsoluteLocation(true); Prim->SetUsingAbsoluteRotation(true); Prim->SetUsingAbsoluteScale(true);
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FFlyModel M;
		M.C = Prim;
		M.bGun = true;
		M.Vel = FVector(Vel.X, Vel.Y, 0.f) * 0.45f + Side * 110.f + FVector(0.f, 0.f, 170.f + FMath::Max(0.f, (float)Vel.Z) * 0.5f);
		M.Spin = FRotator(FMath::FRandRange(-260.f, 260.f), FMath::FRandRange(-160.f, 160.f), FMath::FRandRange(-120.f, 120.f));
		FlyModels.Add(M);
	}
}

/** Il corpo di chi e' morto: al posto delle pose di quando era vivo. */
void AEyeTerraEnemy::PoseDeath(float Dt)
{
	using namespace EyeDeath;
	FDeathPose& D = Death;
	if (!Body) { return; }
	D.T += Dt;
	const float Size = Body->GetRelativeScale3D().X;
	// chi volava ha toccato terra
	if (D.bFly && !D.bLanded && DeadTime > 0.1f && (MoveState.bGround || Bounces > 0))
	{
		D.bLanded = true;
		D.T = 0.f;
		// resta dalla parte in cui e' caduto: schiena o faccia a terra
		D.LandPitch = FRotator::NormalizeAxis(D.Pitch + AirTurn * (bFallBack ? 1.f : -1.f));
		D.Clip = D.LandPitch >= 0.f ? LandBack : LandFront;
		AirTurn = AirSpin = 0.f;
		D.Was.Reset();
		for (const FEyeBodyPart& P : Parts) { D.Was.Add(P.Pivot ? P.Pivot->GetRelativeRotation().Quaternion() : FQuat::Identity); }
	}
	const float In = EyeMotion::Ease(D.T / 0.09f);   // dalla posa di prima
	const bool bDown = !D.bFly || D.bLanded;
	const float RelYaw = FRotator::NormalizeAxis(FallDir.Rotation().Yaw + (bFallBack ? 180.f : 0.f) - Yaw);
	const FQuat Face(FVector::UpVector, FMath::DegreesToRadians(RelYaw));
	auto Tilt = [&](float P, float R, float Y) { return Face * FRotator(P, 0.f, 0.f).Quaternion() * FRotator(0.f, 0.f, R).Quaternion() * FRotator(0.f, Y, 0.f).Quaternion(); };
	auto Slam = [&](float Speed)
	{
		if (D.bSlam) { return; }
		D.bSlam = true;
		if (!D.bFly && !GetOwner()) { EyeImpact::Thud(this, GetActorLocation(), FVector::UpVector, Speed, true); }
	};
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	// il corpo intero al suo posto: il punto At (del corpo) a quota Z sopra i piedi
	auto Put = [&](const FVector& At, float Z, const FQuat& Q, float Weight)
	{
		const FQuat Qf = Weight < 1.f ? FQuat::Slerp(D.BodyRot, Q, Weight) : Q;
		const FVector Pf = FVector(0.f, 0.f, Z) - Qf.RotateVector(At * Size);
		EyePose::Set(Body, Weight < 1.f ? FMath::Lerp(D.BodyAt, Pf, Weight) : Pf, Qf);
	};
	const float Dying = D.bLanded ? 1.f : EyeMotion::Ease(DeadTime / 0.09f);
	const float Turned = AirTurn * (bFallBack ? 1.f : -1.f);

	if (ModelRings.Num() > 0 || (GetSoldierFaction() == 1 && ModelHaloArms.Num() > 0))   // (solo il Giudice ha l'aureola intera)
	{
		// ---- I FEDELI: la luce si spegne, i cerchi cadono di taglio, girano come una moneta e si coricano uno dentro l'altro ----
		const float t = D.T, Tip = D.bFly ? (D.bLanded ? EyeMotion::Unit(t / 0.35f) : 0.f) : FMath::Square(EyeMotion::Unit((t - 0.5f) / 0.5f));
		const float From = D.bLanded ? D.LandPitch : (D.bFly ? FMath::Min(40.f, t * 140.f) : 16.f * EyeMotion::Ease(t / 0.3f));
		const float Done = D.bFly ? (D.bLanded ? t - 0.35f : -1.f) : t - 1.f;
		const float Ring = Done > 0.f ? FMath::Exp(-3.6f * Done) : 0.f;
		const float Lay = (D.bLanded ? D.LandPitch >= 0.f : bFallBack) ? 88.f : -88.f;
		D.Pitch = FMath::Lerp(D.bLanded ? From : From * FMath::Sign(Lay), Lay, Tip) - Ring * 13.f * FMath::Abs(FMath::Sin(Done * 13.f)) * FMath::Sign(Lay);
		const float Roll = Ring * 9.f * FMath::Sin(Done * 11.f);
		const float C = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(D.Pitch))), Sn = FMath::Sqrt(FMath::Max(0.f, 1.f - C * C));
		const float Rest = (61.f * C + 22.f * Sn) * Size;
		const float Sink = 118.f * Size - 0.5f * 981.f * FMath::Square(FMath::Max(0.f, t - 0.05f));
		const float Z = D.bFly ? FMath::Lerp(Rest, 92.f * Size, D.bLanded ? 0.f : 1.f) : FMath::Max(Rest, Sink);
		D.Z = D.bFly ? FMath::FInterpTo(D.Z > 0.f ? D.Z : 118.f * Size, Z, Dt, 14.f) : Z;
		if (Tip >= 1.f) { Slam(320.f); }
		Put(FVector(0.f, 0.f, 118.f), D.Z, Tilt(D.Pitch + Turned, Roll, 0.f), Dying);
		const float Flat = EyeMotion::Ease(D.bFly ? (D.bLanded ? t / 0.4f : 0.f) : (t - 0.45f) / 0.55f);
		for (int32 k = 0; k < ModelRings.Num(); ++k)
		{
			USceneComponent* R = ModelRings[k].Get();
			if (!R || R->IsUsingAbsoluteRotation() || !D.RingWas.IsValidIndex(k)) { continue; }
			// (Claude di Simo) l'aureola rallenta, si ferma e resta appoggiata dietro la testa
			const float Slow = 1.4f * (1.f - FMath::Exp(-2.4f * DeadTime));
			EyePose::Set(R, FMath::Lerp(FVector(-27.f, 0.f, 96.f), FVector(-15.f, 0.f, 92.f), Flat), D.RingWas[k] * FQuat(FVector::ForwardVector, Slow));
		}
		for (int32 k = 0; k < ModelWings.Num(); ++k)
		{
			USceneComponent* Wg = ModelWings[k].Get();
			if (!Wg || Wg->IsUsingAbsoluteRotation()) { continue; }
			const float Side = Wg->GetRelativeLocation().Y < 0.f ? -1.f : 1.f;
			const float Close = EyeMotion::Ease((DeadTime - 0.05f - (Side > 0.f ? 0.1f : 0.f)) / 0.7f), Beat = FMath::Exp(-3.f * DeadTime) * FMath::Sin(DeadTime * 26.f) * 16.f;
			// le ali alte si chiudono lungo i fianchi, quelle sotto si adagiano
			const float Low = -(k < 2 ? 52.f + (D.Dice % 3) * 7.f * Side : (k < 4 ? 24.f : 6.f));
			EyePose::Turn(Wg, FRotator(0.f, 0.f, Side * (Close * Low + Beat)));
		}
		// le mani di luce si aprono e restano stese
		static const float Base[4] = { 38.f, -20.f, -38.f, 20.f };
		for (int32 j = 0; j < ModelHaloArms.Num() && j < 4; ++j)
		{
			USceneComponent* Arm = ModelHaloArms[j].Get();
			if (!Arm || Arm->IsUsingAbsoluteRotation()) { continue; }
			const float Limp = EyeMotion::Ease((DeadTime - 0.1f - j * 0.05f) / 0.8f);
			EyePose::Turn(Arm, FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Base[j] + (j < 2 ? 1.f : -1.f) * (j % 2 ? 12.f : 26.f) * Limp)) * FRotator(0.f, (j < 2 ? 24.f : -24.f) * Limp, 0.f).Quaternion());
		}
		if (FX && DeadTime < 1.6f && FMath::FRand() < Dt * 14.f * (1.6f - DeadTime)) { FX->LightShards(GetActorLocation() + FVector(0.f, 0.f, D.Z), 2, FLinearColor(1.f, 0.85f, 0.5f), 160.f); }
		return;
	}

	if (ModelLegs.Num() == 6)
	{
		// ---- GLI FNORD: le zampe cedono, si ribalta sulla schiena (o resta schiacciato) e le zampe si rattrappiscono ----
		const float t = D.T, Sgn = D.Dice & 1 ? 1.f : -1.f;
		const bool bOver = D.bLanded && FMath::Abs(D.LandPitch) > 90.f;   // atterrato gia' sulla schiena
		const bool bFlip = D.Dice % 3 != 0 || D.bFly;
		const float Go = D.bFly ? (D.bLanded ? 0.f : 99.f) : 0.38f, Len = 0.55f;
		const float U = EyeMotion::Ease((t - Go) / Len), Hop = bFlip && t > Go && t < Go + Len ? FMath::Sin(PI * (t - Go) / Len) : 0.f;
		const float Roll = bOver ? Sgn * 5.f * U : bFlip ? Sgn * 176.f * U : Sgn * 9.f * EyeMotion::Ease((t - 0.2f) / 0.3f);
		const float Side = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Roll)));
		const float Rest = (FMath::Lerp(19.f, 22.f, U) + Side * 10.f + Hop * 26.f) * Size;
		const float Sink = 78.f * Size - 0.5f * 981.f * FMath::Square(FMath::Max(0.f, t - 0.04f));
		const float Z = D.bFly && !D.bLanded ? 64.f * Size : (D.bFly ? Rest : FMath::Max(Rest, Sink));
		D.Z = D.bFly ? FMath::FInterpTo(D.Z > 0.f ? D.Z : 78.f * Size, Z, Dt, 14.f) : Z;
		D.Pitch = D.bFly ? (D.bLanded ? FMath::Lerp(D.LandPitch, bOver ? 180.f * FMath::Sign(D.LandPitch) : 0.f, EyeMotion::Ease(t / 0.25f)) : 20.f * EyeMotion::Unit(t / 0.2f)) : -7.f * U;
		if (t > Go + Len * 0.9f) { Slam(260.f); }
		Put(FVector(0.f, 0.f, 78.f), D.Z, Tilt(D.Pitch + Turned, Roll, 0.f), Dying);
		const float Curl = EyeMotion::Ease((t - Go - (bFlip ? 0.35f : 0.5f)) / 0.8f), Jerks = FMath::Exp(-1.5f * DeadTime);
		static const float A[3] = { 50.f, 92.f, 138.f };
		for (int32 i = 0; i < 6; ++i)
		{
			USceneComponent* Zm = ModelLegs[i].Get();
			if (!Zm || Zm->IsUsingAbsoluteRotation()) { continue; }
			const float s = i < 3 ? -1.f : 1.f;
			const int32 k = i % 3;
			const float Give = EyeMotion::Ease(DeadTime / 0.26f) * (50.f + 6.f * k);   // il corpo scende, le zampe si aprono
			const float Shut = bFlip ? -66.f - 6.f * ((i * 7) % 3) : 44.f + 5.f * ((i * 5) % 3);
			const float Twitch = Jerks * FMath::Sin(DeadTime * (19.f + i * 2.3f) + i * 1.9f) * 17.f;
			EyePose::Turn(Zm, FRotator(FMath::Lerp(Give, Shut, Curl) + Twitch, s * FMath::Lerp(A[k], 92.f + (A[k] - 92.f) * 0.55f, Curl) + Twitch * 0.4f, 0.f));
			// (Claude di Manu) il ginocchio si chiude verso la pancia, come fanno i ragni morti
			if (ModelKnees.IsValidIndex(i)) { if (USceneComponent* Kn = ModelKnees[i].Get()) { EyePose::Turn(Kn, FRotator(-10.f * EyeMotion::Ease(DeadTime / 0.26f) - 46.f * Curl + Twitch * 0.8f, 0.f, 0.f)); } }
		}
		if (Parts.IsValidIndex(Weapon) && Parts[Weapon].Pivot) { EyePose::Turn(Parts[Weapon].Pivot, FRotator(FMath::Lerp(0.f, bFlip ? -34.f : 24.f, EyeMotion::Ease(DeadTime / 0.6f)) + Jerks * FMath::Sin(DeadTime * 23.f) * 9.f, 0.f, 0.f)); }
		if (Head != INDEX_NONE && !Parts[Head].bDetached) { EyePose::Turn(Parts[Head].Pivot, FRotator(-22.f * EyeMotion::Ease(DeadTime / 0.5f), Sgn * 16.f * Curl, 0.f)); }
		return;
	}

	// ---- CHI HA LE GAMBE ----
	float V[NumF];
	const float Rush = D.bLanded ? 1.f : 0.94f + 0.05f * (D.Dice % 4);   // non tutti allo stesso ritmo
	Sample(D.Clip, D.T * Rush, V);
	const uint8 Mark = EyeImpact::Style(DeadHit).Mark;
	const float Shake = Mark == EyeImpact::MShock ? FMath::Clamp(1.8f - DeadTime, 0.f, 1.f) : (D.Clip == Burn ? 0.55f * FMath::Clamp(2.4f - DeadTime, 0.f, 1.f) : 0.f);
	const bool bMirror = (D.Dice & 1) != 0;   // meta' delle volte dall'altra parte
	const float Mir = bMirror ? -1.f : 1.f;
	if (bMirror) { Swap(V[5], V[8]); Swap(V[6], V[9]); Swap(V[7], V[10]); Swap(V[11], V[13]); Swap(V[12], V[14]); }
	if (D.bLanded) { V[0] = FMath::Lerp(D.LandPitch, V[0], EyeMotion::Ease(D.T / 0.2f)); }
	D.Pitch = V[0];
	if (D.T * Rush >= Clips[D.Clip].Slam) { Slam(300.f); }

	// quando e' disteso e fermo: com'e' il terreno sotto la testa e sotto i piedi
	const FVector Me = GetActorLocation();
	const float Lying = FMath::Abs(V[0]) > 70.f && bDown && MoveState.bGround ? 1.f : 0.f;
	const FVector Up2D = Face.RotateVector(FVector(V[0] > 0.f ? -1.f : 1.f, 0.f, 0.f));   // dalla parte della testa
	if (Lying > 0.f && !GetOwner() && (D.LookT -= Dt) <= 0.f)
	{
		D.LookT = Vel.Size2D() > 40.f ? 0.1f : 0.7f;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			const FVector Dir = FRotator(0.f, Yaw, 0.f).RotateVector(Up2D);
			D.WantHead = FMath::Clamp(W->GroundNear(Me + Dir * 70.f * Size, 75.f) - (float)Me.Z, -55.f, 55.f);
			D.WantFeet = FMath::Clamp(W->GroundNear(Me - Dir * 72.f * Size, 75.f) - (float)Me.Z, -55.f, 55.f);
		}
	}
	D.GHead = FMath::FInterpTo(D.GHead, Lying > 0.f ? D.WantHead : 0.f, Dt, 8.f);
	D.GFeet = FMath::FInterpTo(D.GFeet, Lying > 0.f ? D.WantFeet : 0.f, Dt, 8.f);
	const float Sign = V[0] > 0.f ? 1.f : -1.f;
	const float SlopeH = FMath::RadiansToDegrees(FMath::Atan2(D.GHead, 72.f * Size)), SlopeF = FMath::RadiansToDegrees(FMath::Atan2(D.GFeet, 72.f * Size));
	V[0] -= Sign * SlopeH;
	V[11] += Sign * (SlopeH + SlopeF);
	V[13] += Sign * (SlopeH + SlopeF);

	// la gamba che ha ancora un tremito, qualche volta
	if (D.Dice == 2 && DeadTime > 2.1f && DeadTime < 2.7f) { V[12] += 9.f * FMath::Square(FMath::Sin((DeadTime - 2.1f) * 15.f)); }

	const float T = DeadTime;
	float Hip[2], Knee[2];
	for (int32 i = 0; i < 2; ++i)
	{
		Hip[i] = V[11 + i * 2] + Shake * FMath::Sin(T * 37.f + i * 2.f) * 14.f;
		Knee[i] = FMath::Max(0.f, V[12 + i * 2] + Shake * 12.f * (1.f + FMath::Sin(T * 31.f + i)));
	}
	const FQuat Q = Tilt(V[0] + Turned, V[1] * Mir, V[2] * Mir);

	// il punto piu' basso tocca terra: h e' la quota del bacino
	const FVector Pelvis(0.f, 0.f, 92.f);
	float High = 0.f;
	auto Foot = [&](const FVector& P, float R, float Ground) { High = FMath::Max(High, Ground + R * Size - (float)Q.RotateVector((P - Pelvis) * Size).Z); };
	Foot(Pelvis, 11.f, 0.f);
	for (const float Sd : { -1.f, 1.f }) { Foot(FVector(0.f, Sd * 15.f, 142.f), 10.f, D.GHead * 0.7f); }
	if (Head != INDEX_NONE && !Parts[Head].bDetached) { Foot(FVector(0.f, 0.f, 166.f), 11.f, D.GHead); }
	for (int32 i = 0; i < Legs.Num() && i < 2; ++i)
	{
		if (Parts[Legs[i]].bDetached) { continue; }
		const FVector H0(0.f, i == 0 ? -10.f : 10.f, 92.f);
		const FVector Kn = H0 + FRotator(Hip[i], 0.f, 0.f).RotateVector(FVector(0.f, 0.f, -44.f));
		Foot(Kn, 7.f, D.GFeet * 0.5f);
		bool bShin = false;
		for (const FEyeBodyPart& P : Parts) { bShin |= P.Parent == Legs[i] && !P.bDetached; }
		if (!bShin) { continue; }
		const FRotator Sh(Hip[i] - Knee[i], 0.f, 0.f);
		Foot(Kn + Sh.RotateVector(FVector(-4.f, 0.f, -45.f)), 4.f, D.GFeet);
		Foot(Kn + Sh.RotateVector(FVector(14.f, 0.f, -45.f)), 4.f, D.GFeet);
	}
	High = FMath::Lerp(High, 80.f * Size, D.bFly ? AirBlend : 0.f);   // in volo gira attorno al centro
	D.Z = High;
	Put(Pelvis, High, Q, Dying);

	auto Joint = [&](int32 I, const FRotator& R)
	{
		if (!Parts.IsValidIndex(I) || Parts[I].bDetached || !Parts[I].Pivot) { return; }
		const FQuat W = R.Quaternion();
		EyePose::Turn(Parts[I].Pivot, In < 1.f && D.Was.IsValidIndex(I) ? FQuat::Slerp(D.Was[I], W, In) : W);
	};
	for (int32 i = 0; i < Legs.Num() && i < 2; ++i)
	{
		Joint(Legs[i], FRotator(Hip[i], 0.f, 0.f));
		for (int32 c = 0; c < Parts.Num(); ++c) { if (Parts[c].Parent == Legs[i]) { Joint(c, FRotator(-Knee[i], 0.f, 0.f)); } }
	}
	for (int32 i = 0; i < Arms.Num() && i < 2; ++i)
	{
		const float S = i == 0 ? -1.f : 1.f;
		const float* A = &V[5 + i * 3];
		Joint(Arms[i], FRotator(A[0] + Shake * FMath::Sin(T * 41.f + i * 3.f) * 26.f, 0.f, S * (A[1] + Shake * FMath::Sin(T * 33.f + i) * 16.f)));
		for (int32 c = 0; c < Parts.Num(); ++c) { if (Parts[c].Parent == Arms[i]) { Joint(c, FRotator(A[2], 0.f, 0.f)); } }
	}
	if (Torso != INDEX_NONE) { EyePose::Place(Parts[Torso].Pivot, FVector(0.f, 0.f, 96.f)); Joint(Torso, FRotator::ZeroRotator); }
	Joint(Head, FRotator(V[3], V[4] * Mir, 0.f));

	// i Seguaci sono mezzi macchina: le lame sulla schiena si chiudono e il petto fa scintille
	if (bModelBody)
	{
		for (int32 k = 0; k < ModelWings.Num(); ++k)
		{
			USceneComponent* Wg = ModelWings[k].Get();
			if (!Wg || Wg->IsUsingAbsoluteRotation()) { continue; }
			const float Side = Wg->GetRelativeLocation().Y < 0.f ? -1.f : 1.f;
			EyePose::Turn(Wg, FRotator(0.f, 0.f, Side * 10.f * EyeMotion::Ease((DeadTime - 0.1f) / 0.6f)));
		}
		if (FX && DeadTime < 3.f && FMath::FRand() < Dt * 5.f * (1.f - DeadTime / 3.f)) { FX->Sparks(Parts[Torso].Pivot->GetComponentTransform().TransformPosition(FVector(10.f, 0.f, 34.f)), FVector::UpVector, 5, FLinearColor(1.f, 0.55f, 0.15f), 420.f); }
	}
}
