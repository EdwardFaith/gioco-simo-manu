#include "Terra/EyeBlastFeel.h"

#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Net/EyeNet.h"
#include "Terra/EyeMotion.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "UnrealClient.h"

namespace
{
	float Stun = 0.f;                                  // quanto si e' storditi
	float NodP = 0.f, NodPV = 0.f, NodR = 0.f, NodRV = 0.f, NodY = 0.f, NodYV = 0.f;   // la testa: beccheggio, rollio, giro
	double LastRing = -100.0, LastDust = -100.0;

	// i colpi che sfiorano
	struct FPass { double At = 0.0; FVector Pos = FVector::ZeroVector; float Vol = 0.f, Side = 0.f; bool bBig = false; };
	TArray<FPass> Passing;
	float Under = 0.f, UnderHold = 0.f;                // sotto tiro
	double LastPass = -100.0;
	int32 Heard[2] = {};

	bool Off() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeNienteScoppio")); return b; }

	/** Il colore di quello che c'e' per terra (0 = niente li' sotto). */
	bool GroundTint(const AEyeVoxelWorld* W, const FVector& Pos, FLinearColor& Out)
	{
		FIntVector V = AEyeVoxelWorld::ToVoxel(Pos + FVector(0.f, 0.f, 60.f));
		for (int32 i = 0; i < 16; ++i, --V.Z)
		{
			const uint8 B = W->GetVoxel(V);
			if (B == 0) { continue; }
			Out = EyeTerra::BlockColor(B);
			const float L = Out.GetLuminance();
			if (L > 0.32f) { Out *= 0.32f / L; }        // neve e luci: la polvere non abbaglia
			Out.A = 1.f;
			return true;
		}
		return false;
	}

	/** La colonna di terra: su dritta, stretta, e poi ricade. */
	void Fountain(AEyeTerraFX* FX, const FVector& At, float Radius, float Dist, const FLinearColor& Ground)
	{
		const FLinearColor Dust = FMath::Lerp(Ground, FLinearColor(0.20f, 0.155f, 0.115f), 0.45f);
		const float R = FMath::Min(Radius, 700.f);
		const int32 Puffs = Dist < 7000.f ? 11 : 5, Clods = Dist < 4500.f ? 30 : (Dist < 9000.f ? 12 : 0);
		for (int32 i = 0; i < Puffs; ++i)
		{
			const float K = (i + 0.5f) / Puffs;             // i primi restano bassi e larghi, gli ultimi vanno in cima
			FEyeParticle P;
			const FVector D = (FVector::UpVector + FMath::VRand() * FMath::Lerp(0.55f, 0.16f, K)).GetSafeNormal();
			P.Pos = At + FVector(D.X, D.Y, 0.f) * R * 0.3f + FVector(0.f, 0.f, 20.f);
			P.Vel = D * R * FMath::Lerp(1.2f, 4.9f, K);
			P.Size = FVector(R * FMath::Lerp(0.66f, 0.52f, K) * FMath::FRandRange(0.85f, 1.2f));   // una colonna sola: gli sbuffi si toccano sempre
			P.Life = FMath::FRandRange(1.2f, 2.2f) * FMath::Lerp(1.f, 0.75f, K);
			P.Gravity = R * 1.1f;
			P.Drag = 2.0f;
			P.Color = Dust * FMath::FRandRange(0.8f, 1.25f);
			P.Emissive = FMath::Lerp(0.66f, 0.36f, K);         // in cima e' solo polvere
			P.Flags = EyeFX::Haze;
			FX->Spawn(P, false);
		}
		for (int32 i = 0; i < Clods; ++i)
		{
			FEyeParticle P;
			const FVector D = (FVector::UpVector + FMath::VRand() * 0.5f).GetSafeNormal();
			P.Pos = At + FMath::VRand() * R * 0.18f + FVector(0.f, 0.f, 30.f);
			P.Vel = D * FMath::Clamp(R * FMath::FRandRange(2.2f, 5.4f), 500.f, 2500.f);
			const float S = FMath::FRandRange(3.f, 13.f) * FMath::Clamp(R / 320.f, 0.7f, 1.6f);
			P.Size = FVector(S * FMath::FRandRange(0.9f, 1.5f), S, S * FMath::FRandRange(0.6f, 1.f));
			P.Rot = FMath::VRand().ToOrientationQuat();
			P.Spin = FMath::VRand() * FMath::FRandRange(4.f, 12.f);
			P.Life = FMath::FRandRange(3.f, 5.5f);
			P.Gravity = (float)EyeTerra::GravityAt(At.X);
			P.Drag = 0.12f;
			P.Color = Ground * FMath::FRandRange(0.55f, 1.05f);
			P.Flags = EyeFX::Collide | EyeFX::Bounce;
			FX->Spawn(P, false);
		}
	}

	/** Dentro una casa, una caserma, un bunker: il colpo di fuori fa cadere la polvere dal soffitto. */
	void CeilingDust(AEyeTerraFX* FX, const AEyeVoxelWorld* W, const FVector& Eye, float Strength)
	{
		for (int32 i = 0; i < 7; ++i)
		{
			const FVector Off2(FMath::FRandRange(-420.f, 420.f), FMath::FRandRange(-420.f, 420.f), 0.f);
			if (Off2.SizeSquared() < FMath::Square(90.f)) { continue; }          // non negli occhi
			FIntVector V = AEyeVoxelWorld::ToVoxel(Eye + Off2);
			if (W->GetVoxel(V) != 0) { continue; }
			int32 Up = 0;
			while (Up < 14 && W->GetVoxel(V) == 0) { ++V.Z; ++Up; }
			if (Up >= 14) { continue; }                                          // li' c'e' il cielo
			const FVector From(Eye.X + Off2.X, Eye.Y + Off2.Y, V.Z * EyeTerra::VoxelSize - 14.f);
			FLinearColor C = FMath::Lerp(EyeTerra::BlockColor(W->GetVoxel(V)), FLinearColor(0.30f, 0.27f, 0.23f), 0.6f); C.A = 1.f;
			for (int32 k = 0; k < 2; ++k)
			{
				FEyeParticle P;
				P.Pos = From + FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), -k * 16.f);
				P.Vel = FVector(FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-14.f, 14.f), -FMath::FRandRange(70.f, 170.f));
				P.Size = FVector(FMath::FRandRange(26.f, 52.f) * (0.7f + 0.5f * Strength));
				P.Life = FMath::FRandRange(1.3f, 2.4f);
				P.Gravity = 110.f; P.Drag = 1.1f; P.Color = C; P.Emissive = 0.24f + 0.2f * Strength;
				P.Flags = EyeFX::Haze;
				FX->Spawn(P, false);
			}
			for (int32 k = 0; k < 3; ++k)
			{
				FEyeParticle P;
				const float S = FMath::FRandRange(1.2f, 4.f);
				P.Pos = From + FMath::VRand() * 10.f;
				P.Vel = FMath::VRand() * 40.f; P.Size = FVector(S); P.Rot = FMath::VRand().ToOrientationQuat(); P.Spin = FMath::VRand() * 6.f;
				P.Life = FMath::FRandRange(2.f, 4.f); P.Gravity = (float)EyeTerra::GravityAt(From.X); P.Color = C * 0.8f; P.Flags = EyeFX::Collide | EyeFX::Bounce;
				FX->Spawn(P, false);
			}
		}
	}
}

float EyeBlast::Shock() { return Stun; }
FRotator EyeBlast::Head() { return FRotator(NodP, NodY, NodR); }

void EyeBlast::Tick(const UObject* Ctx, float Dt)
{
	// in circa due secondi torna tutto a posto: prima in fretta, la coda piano
	Stun = FMath::Max(0.f, Stun - Dt * (0.22f + 0.55f * Stun));
	EyeMotion::Spring(NodP, NodPV, 0.f, 9.f, Dt);
	EyeMotion::Spring(NodR, NodRV, 0.f, 8.f, Dt);
	EyeMotion::Spring(NodY, NodYV, 0.f, 9.f, Dt);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!Me || Me->IsDead()) { Stun = 0.f; Under = 0.f; Passing.Reset(); return; }
	// -EyeSibiloTest: una raffica che passa accanto alla testa, una cannonata sopra, e uno sparo lontano che non deve fischiare
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSibiloTest"));
	if (bTest)
	{
		static int32 St = 0;
		static double T0 = 0.0;
		const double W = Ctx->GetWorld()->GetTimeSeconds();
		const FRotator VR(0.f, Me->GetViewYaw(), 0.f);
		const FVector E = Me->GetEye(), Fw = VR.Vector(), Rt = FRotationMatrix(VR).GetUnitAxis(EAxis::Y);
		AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
		if (W > 20.0 && FX && W > T0 + 0.12 && St < 14)
		{
			T0 = W;
			const float Sd = St % 2 ? 120.f : -160.f;
			if (St < 10) { FX->Tracer(E + Fw * 6000.f + Rt * Sd * 2.f + FVector(0, 0, 60.f), E - Fw * 3000.f + Rt * Sd * 0.5f, FLinearColor(1.f, 0.6f, 0.3f), 32000.f, 2.4f); }
			else if (St == 10) { FX->Shell(E + Fw * 9000.f + FVector(0, 0, 900.f), E - Fw * 9000.f + FVector(0, 0, 900.f), FLinearColor(1.f, 0.6f, 0.3f), 9000.f, 12.f); }
			else if (St == 11) { FX->Tracer(E + Fw * 6000.f + Rt * 1500.f, E - Fw * 3000.f + Rt * 1500.f, FLinearColor(1.f, 0.6f, 0.3f), 32000.f, 2.4f); }
			if (St == 9) { FScreenshotRequest::RequestScreenshot(TEXT("Sibilo"), true, false); }
			++St;
		}
		else if (St == 14 && W > T0 + 2.5) { UE_LOG(LogTemp, Display, TEXT("EyeSibiloTest: suonati piccoli %d (servono 8-10), grossi %d (serve 1), sotto tiro adesso %.2f: %s"), Heard[0], Heard[1], Under, Heard[0] >= 8 && Heard[0] <= 10 && Heard[1] == 1 ? TEXT("OK") : TEXT("SBAGLIATO")); ++St; FGenericPlatformMisc::RequestExit(false); }
	}
	UnderHold -= Dt;
	if (UnderHold <= 0.f) { Under = FMath::Max(0.f, Under - Dt * 0.55f); }
	const double Now = Ctx->GetWorld()->GetTimeSeconds();
	for (int32 i = Passing.Num() - 1; i >= 0; --i)
	{
		const FPass P = Passing[i];
		if (Now < P.At) { continue; }
		Passing.RemoveAtSwap(i);
		++Heard[P.bBig ? 1 : 0];
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play(P.bBig ? TEXT("sibilo_grosso") : TEXT("sibilo"), P.Pos, P.Vol, FMath::FRandRange(0.9f, 1.12f), P.bBig ? 16000.f : 2600.f); }
		if (!P.bBig) { NodRV += P.Side * 26.f * P.Vol; NodPV -= 15.f * P.Vol; NodYV += P.Side * 9.f * P.Vol; }   // uno scatto piccolo, dalla parte opposta
	}
}

float EyeBlast::Press() { return Under; }

void EyeBlast::Whizz(const UObject* Ctx, const FVector& From, const FVector& To, float Speed, bool bBig)
{
	if (Off() || Speed < (bBig ? 3000.f : 10000.f)) { return; }
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!Me || Me->IsDead() || Me->IsRiding()) { return; }
	const FVector Eye = Me->GetEye(), D = To - From;
	const double Len = D.Size();
	if (Len < 600.0) { return; }
	const FVector Dir = D / Len;
	const double Along = FVector::DotProduct(Eye - From, Dir);
	if (Along < (bBig ? 2500.0 : 500.0) || Along > Len - 60.0) { return; }   // parte da qui, o si ferma prima: non passa
	const FVector Q = From + Dir * Along;
	const double M = FVector::Dist(Q, Eye), Reach = bBig ? 4200.0 : 330.0;
	if (M > Reach) { return; }
	const double Now = Ctx->GetWorld()->GetTimeSeconds();
	if (Now - LastPass < (bBig ? 0.25 : 0.055) || Passing.Num() > 6) { return; }
	LastPass = Now;
	FPass P;
	const float K = 1.f - (float)(M / Reach);
	const FRotator V(0.f, Me->GetViewYaw(), 0.f);
	const FVector Away = (Eye - Q).GetSafeNormal();
	// il soffio grosso ha il suo momento a mezzo secondo dall'inizio: si fa partire prima
	P.At = Now + FMath::Max(0.0, Along / Speed - (bBig ? 0.5 : 0.03));
	P.Pos = Eye + (Q - Eye).GetClampedToMaxSize(bBig ? 1800.f : 330.f);
	P.Vol = FMath::Lerp(0.35f, 1.f, K);
	P.Side = (float)FVector::DotProduct(Away, FRotationMatrix(V).GetUnitAxis(EAxis::Y));
	P.bBig = bBig;
	Passing.Add(P);
	// chi spara da dietro di solito e' dei tuoi: pesa meno
	const float Foe = FVector::DotProduct(Dir, V.Vector()) > 0.5f ? 0.3f : 1.f;
	Under = FMath::Min(1.f, Under + (bBig ? 0.2f : 0.15f) * K * Foe);
	UnderHold = 0.7f;
	static const bool bSay = FParse::Param(FCommandLine::Get(), TEXT("EyeSibiloDi"));
	if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeSibilo: %s a %.0f cm, sotto tiro %.2f (suonati piccoli %d, grossi %d)"), bBig ? TEXT("grosso") : TEXT("piccolo"), M, Under, Heard[0], Heard[1]); }
}

void EyeBlast::Boom(const UObject* Ctx, const FVector& Pos, float Radius)
{
	if (Off() || Radius < 145.f) { return; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx);
	if (!FX || !W || !Me) { return; }
	const FVector Eye = Me->GetEye();
	const float D = FVector::Dist(Pos, Eye);
	if (D < 16500.f)
	{
		const float Z = W->GroundZ(Pos);
		FLinearColor Ground;
		if (FMath::Abs(Pos.Z - Z) < Radius * 1.4f && Z > EyeTerra::WaterLevel * EyeTerra::VoxelSize && GroundTint(W, FVector(Pos.X, Pos.Y, Z), Ground)) { Fountain(FX, FVector(Pos.X, Pos.Y, Z), Radius, D, Ground); }
	}
	if (Me->IsDead() || Me->IsRiding()) { return; }
	const double Now = Ctx->GetWorld()->GetTimeSeconds();
	const float Shake = FMath::Clamp(1.f - D / (Radius * 9.f + 1500.f), 0.f, 1.f);
	if (Shake > 0.05f && Radius >= 200.f && Now - LastDust > 0.4)
	{
		LastDust = Now;
		CeilingDust(FX, W, Eye, Shake);
	}
	// la botta addosso: solo da vicino (Simo: si deve sempre capire che cosa succede), un muro in mezzo ne ferma due terzi
	float K = FMath::Clamp(1.f - D / FMath::Min(Radius * 2.6f + 250.f, 2600.f), 0.f, 1.f);
	if (K <= 0.04f) { return; }
	{
		int32 Wall = 0;
		const int32 Steps = FMath::Clamp(FMath::CeilToInt(D / 40.f), 1, 60);
		for (int32 i = 2; i < Steps - 2; ++i) { Wall += W->GetVoxel(AEyeVoxelWorld::ToVoxel(FMath::Lerp(Eye, Pos, (float)i / Steps))) != 0 ? 1 : 0; }
		if (Wall > 1) { K *= 0.35f; }
	}
	Stun = FMath::Min(0.9f, FMath::Max(Stun, K) + K * 0.15f);
	const FVector Away = (Eye - Pos).GetSafeNormal();
	const FRotator V(0.f, Me->GetViewYaw(), 0.f);
	const float Side = FVector::DotProduct(Away, FRotationMatrix(V).GetUnitAxis(EAxis::Y)), Back = FVector::DotProduct(Away, V.Vector());
	NodPV += -Back * 95.f * K; NodRV += Side * 120.f * K; NodYV += Side * 45.f * K;   // la testa va dalla parte opposta allo scoppio
	if (K > 0.42f && Now - LastRing > 5.0)
	{
		LastRing = Now;
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("orecchie"), FMath::Lerp(0.25f, 0.7f, K)); }
	}
}
