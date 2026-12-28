// EYE IN THE SKY - (Claude di Simo) i soldati vivi: vedi EyeAlive.h
#include "Terra/EyeAlive.h"
#include "Terra/EyeImpact.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	float Dice(uint32 A, uint32 B) { uint32 H = A * 374761393u + B * 668265263u; H = (H ^ (H >> 13)) * 1274126177u; return float((H ^ (H >> 16)) & 0xFFFF) / 32767.5f - 1.f; }
	float Soft01(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	void Bounce(float& X, float& V, float Goal, float W, float Damp, float Dt)
	{
		// passi corti: a pochi fotogrammi al secondo la molla non scoppia
		for (float Left = FMath::Min(Dt, 0.12f); Left > 0.f; Left -= 0.016f)
		{
			const float H = FMath::Min(Left, 0.016f);
			V += ((Goal - X) * W * W - 2.f * Damp * W * V) * H;
			X += V * H;
		}
	}
}

float FEyeAlive::Snap(float T, uint32 Seed, float Sharp)
{
	const float N = FMath::FloorToFloat(T);
	const uint32 I = (uint32)(int32)N;
	return FMath::Lerp(Dice(I - 1u, Seed), Dice(I, Seed), Soft01((T - N) * Sharp));
}

void FEyeAlive::Hit(float Front, float Side, float Power)
{
	Power = FMath::Clamp(Power, 0.f, 1.f);
	PV = FMath::Clamp(PV - Front * 330.f * Power, -420.f, 420.f);
	RV = FMath::Clamp(RV + Side * 330.f * Power, -420.f, 420.f);
	DV = FMath::Min(DV + 95.f * Power, 160.f);
}

void FEyeAlive::React(uint8 Blow, float Side, float Power)
{
	uint8 Want = None;
	float Len = 0.4f;
	switch (Blow)
	{
	case EyeImpact::Blunt: case EyeImpact::Ram: case EyeImpact::Buckshot: Want = Crush; Len = 0.55f; break;
	case EyeImpact::Heavy: case EyeImpact::Rifle: case EyeImpact::Dart: case EyeImpact::Thorn: Want = Jerk; Len = 0.32f; break;
	case EyeImpact::Holy: Want = Daze; Len = 1.1f; break;
	case EyeImpact::Fire: case EyeImpact::Plasma: case EyeImpact::Swarm: Want = Flail; Len = 0.8f; break;
	case EyeImpact::Acid: case EyeImpact::Spore: Want = Fold; Len = 0.9f; break;
	case EyeImpact::Shock: case EyeImpact::Ion: Want = Shiver; Len = 0.7f; break;
	case EyeImpact::Blade: case EyeImpact::Claw: Want = Twist; Len = 0.45f; break;
	case EyeImpact::Sniper: case EyeImpact::Rail: case EyeImpact::Bolt: case EyeImpact::Beam: Want = Pierce; Len = 0.5f; break;
	default: return;
	}
	Power = FMath::Clamp(Power, 0.f, 1.f);
	const float Left = ActT < ActLen ? ActPow * (1.f - ActT / ActLen) : 0.f;
	if (Want != Act && Left > Power) { return; }   // un graffio non interrompe una mazzata
	// lo stesso colpo a raffica non ricomincia da capo: tiene viva la reazione
	ActT = Want == Act && Left > 0.f && Want != Twist && Want != Crush ? FMath::Min(ActT, ActLen * 0.25f) : 0.f;
	Act = Want; ActLen = Len; ActPow = FMath::Max(Power, Left); ActSide = Side < 0.f ? -1.f : 1.f;
}

void FEyeAlive::Tick(float Dt, int32 F, uint32 Seed, float Move, float Hurt, bool bAlert, float Walk)
{
	Clock += Dt;
	Bounce(P, PV, 0.f, 14.f, 0.33f, Dt); Bounce(R, RV, 0.f, 13.f, 0.33f, Dt); Bounce(D, DV, 0.f, 11.f, 0.5f, Dt);
	const float T = Clock + (Seed % 997) * 0.173f, Rest = 1.f - FMath::Clamp(Move, 0.f, 1.f), Calm = bAlert ? 0.3f : 1.f;
	Body = Head = FRotator::ZeroRotator; Shift = FVector::ZeroVector; Jaw = 0.f; Swell = 0.f; bShut = false;
	for (float& X : Arm) { X = 0.f; }
	for (float& X : Leg) { X = 0.f; }
	// SOLDATO VERO: respira (piu' in fretta se e' ferito o ha visto qualcuno), sposta il peso da una gamba all'altra
	const float Breath = FMath::Sin(T * (1.5f + (bAlert ? 0.7f : 0.f) + 1.3f * Hurt));
	Body.Pitch += Breath * (0.7f + 0.9f * Hurt); Shift.Z += Breath * 0.5f;
	const float Lean = FMath::Clamp(FMath::Sin(T * 0.37f) * 3.f, -1.f, 1.f) * Rest * Calm;
	// ISTINTO DI FAZIONE
	if (F == 0)
	{
		// una macchina: sta ferma, poi scatta e si assesta con un tremito, come una telecamera che cerca
		const float S = T * (bAlert ? 1.1f : 0.6f), U = S - FMath::FloorToFloat(S), Ring = FMath::Exp(-U * 13.f) * FMath::Sin(U * 62.f);
		Head.Yaw = (Snap(S, Seed) * 34.f + Ring * 3.f) * Calm; Head.Pitch = (Snap(S, Seed + 5u) * 11.f + Ring * 1.6f) * Calm; Head.Roll = Snap(S * 0.5f, Seed + 9u) * 7.f * Calm;
		Body.Yaw += Snap(S * 0.5f, Seed + 3u) * 5.f * Rest * Calm; Body.Roll += Lean * 1.6f; Shift.Y += Lean * 2.f;
		for (int32 s = 0; s < 2; ++s) { Arm[s] = Snap(T * 0.45f + s * 0.4f, Seed + 20u + s) * 6.f * Rest * Calm; }
		Focus = Snap(T * 1.7f, Seed + 30u, 9.f);
		const float Bl = T * 0.23f;
		bShut = Bl - FMath::FloorToFloat(Bl) > 0.965f || (Hurt > 0.45f && Dice((uint32)(int32)(T * 12.f), Seed) > 1.f - 0.5f * Hurt);   // ferito, l'occhio sfarfalla
		if (Hurt > 0.5f) { Head.Roll += Dice((uint32)(int32)(T * 7.f), Seed + 2u) * 5.f * (Hurt - 0.4f); }
	}
	else if (F == 1)
	{
		// una statua sospesa: ondeggia come sott'acqua, la testa si inclina piano
		Body.Roll += 3.6f * FMath::Sin(T * 0.6f); Body.Pitch += 2.5f * FMath::Sin(T * 0.43f + 1.f); Body.Yaw += 3.f * FMath::Sin(T * 0.31f) * Rest;
		Shift += FVector(1.6f * FMath::Sin(T * 0.5f), 2.4f * FMath::Sin(T * 0.37f), 2.6f * FMath::Sin(T * 0.9f));
		Head.Roll = 10.f * FMath::Sin(T * 0.33f) * Calm; Head.Pitch = 4.f * FMath::Sin(T * 0.47f + 2.f); Head.Yaw = 13.f * FMath::Sin(T * 0.21f) * Calm;
	}
	else
	{
		// un insetto: la testa scatta di lato, le zampe tamburellano, il ventre pompa, non sta mai fermo
		const float S = T * (bAlert ? 2.6f : 1.5f);
		Head.Roll = Snap(S, Seed, 9.f) * 23.f * (bAlert ? 0.6f : 1.f); Head.Pitch = Snap(S, Seed + 4u, 9.f) * 10.f; Head.Yaw = Snap(S * 0.7f, Seed + 8u, 9.f) * 26.f * Calm;
		Body.Roll += Snap(T * 1.1f, Seed + 6u, 7.f) * 2.6f * Rest + 0.35f * FMath::Sin(T * 33.f); Body.Pitch += 0.3f * FMath::Sin(T * 29.f);
		Shift.Y += Lean * 2.4f;
		const float Bt = T * 0.8f; const uint32 Bi = (uint32)(int32)FMath::FloorToFloat(Bt); const float Bu = Bt - FMath::FloorToFloat(Bt);
		for (int32 i = 0; i < 6; ++i) { if (Dice(Bi * 7u + i, Seed) > 0.42f) { Leg[i] = FMath::Max(0.f, FMath::Sin(Bu * 25.1f + i)) * 12.f * Rest * Soft01((1.f - Bu) * 5.f); } }
		for (int32 s = 0; s < 2; ++s) { Arm[s] = Snap(T * 1.3f + s * 0.5f, Seed + 40u + s, 8.f) * 7.f * Rest; }
		Swell = 0.045f * FMath::Sin(T * (2.3f + (bAlert ? 1.8f : 0.f) + 3.f * Hurt)) + 0.02f * Hurt;
		Jaw = FMath::Max(0.f, FMath::Sin(T * 19.f)) * (Snap(T * 0.9f, Seed + 50u, 9.f) > 0.1f ? 1.f : 0.15f);
		const float Bl = T * 0.31f;
		bShut = Bl - FMath::FloorToFloat(Bl) > 0.96f;
	}
	// (Claude di Manu) COME CAMMINANO. I robot da umanoidi veri: il bacino passa sul piede d'appoggio, il busto gira contro le anche a mosse di
	// servomotore (parte, arriva, aspetta), ogni piede che batte fa tremare il telaio e la testa resta ferma come una telecamera stabilizzata.
	// I Fedeli non hanno passi: si inclinano nella direzione in cui planano e salgono e scendono sulle ali
	const float Go = FMath::Clamp(Move, 0.f, 1.f);
	if (F == 0 && Go > 0.02f)
	{
		auto Servo = [](float A) { return FMath::Tanh(2.3f * FMath::Sin(A)) * 1.02f; };
		const float Hu = Walk / PI + 0.25f, Hit01 = Hu - FMath::FloorToFloat(Hu), Slam = FMath::Exp(-Hit01 * 8.f) * FMath::Sin(Hit01 * 30.f) * Go;
		const float Yw = Servo(Walk) * 7.5f * Go, Rl = Servo(Walk + HALF_PI) * 2.8f * Go;
		Body.Yaw += Yw; Body.Roll += Rl; Body.Pitch += Slam * 1.7f;
		Shift.Y += Servo(Walk + HALF_PI) * 2.6f * Go; Shift.Z -= Slam * 1.5f;
		Head.Yaw = Head.Yaw * (1.f - 0.5f * Go) - Yw; Head.Roll -= Rl; Head.Pitch -= Slam * 1.7f;
		for (int32 s = 0; s < 2; ++s) { Arm[s] += Slam * 2.f; }
	}
	else if (F == 1)
	{
		const float Glide = FMath::Sin(T * 1.9f) * Go;
		Body.Pitch -= 9.f * Go; Head.Pitch += 7.f * Go;                                  // plana in avanti ma guarda dritto
		Shift.Z += 4.5f * FMath::Sin(T * 1.15f) + 2.5f * Glide; Body.Roll += 3.f * Glide;
		for (int32 s = 0; s < 2; ++s) { Arm[s] += 5.f * FMath::Sin(T * 1.15f + 0.9f + s * 0.5f) - 7.f * Go; }   // le braccia restano indietro
	}
	// ferito zoppica: cade sul lato debole a ogni passo
	const float Limp = FMath::Clamp((Hurt - 0.35f) * 1.6f, 0.f, 1.f) * FMath::Clamp(Move * 1.5f, 0.f, 1.f), Weak = Seed & 1u ? 1.f : -1.f, Step = FMath::Max(0.f, FMath::Sin(Walk) * Weak);
	Body.Roll += Weak * Step * 6.f * Limp; Shift.Z -= Step * 5.f * Limp; Body.Pitch -= 5.f * Hurt * (F == 1 ? 0.4f : 1.f);
	// CORPO FISICO: la molla del colpo preso
	const float Pc = FMath::Clamp(P, -26.f, 26.f), Rc = FMath::Clamp(R, -26.f, 26.f);
	Body.Pitch += Pc; Body.Roll += Rc; Body.Yaw += Rc * 0.5f; Shift.Z -= FMath::Clamp(D, -2.f, 14.f);
	Head.Pitch += Pc * 0.8f; Head.Roll += Rc * 0.7f;
	Arm[0] -= Pc * 0.9f - Rc * 0.5f; Arm[1] -= Pc * 0.9f + Rc * 0.5f;
	// LA REAZIONE DI QUEL COLPO: parte forte e si spegne
	if (Act == None) { return; }
	ActT += Dt;
	const float U = ActT / ActLen;
	if (U >= 1.f) { Act = None; return; }
	const float Out = FMath::Square(1.f - U), K = ActPow * Out, Bell = ActPow * FMath::Sin(PI * FMath::Min(1.f, U * 1.6f));
	switch (Act)
	{
	case Crush: Shift.Z -= 24.f * Bell; Body.Pitch -= 20.f * Bell; Head.Pitch -= 26.f * Bell; Arm[0] -= 26.f * Bell; Arm[1] -= 26.f * Bell; break;
	case Jerk: { const float S = FMath::Sin(ActT * 58.f); Body.Yaw += 13.f * S * K; Body.Pitch += 8.f * K; Head.Roll -= 16.f * S * K; Arm[0] += 20.f * S * K; Arm[1] -= 20.f * S * K; break; }
	case Daze: Body.Roll += 13.f * FMath::Sin(ActT * 7.f) * K; Body.Pitch += 9.f * FMath::Cos(ActT * 7.f) * K; Head.Roll += 26.f * FMath::Cos(ActT * 7.f) * K; Head.Pitch -= 16.f * K; Arm[0] -= 22.f * K; Arm[1] -= 22.f * K; bShut = U < 0.6f; break;
	case Flail: Arm[0] += 46.f * FMath::Sin(ActT * 21.f) * K; Arm[1] += 46.f * FMath::Sin(ActT * 21.f + 2.f) * K; Body.Yaw += 14.f * FMath::Sin(ActT * 13.f) * K; Head.Pitch += 13.f * K; break;
	case Fold: Body.Pitch -= 30.f * Bell; Shift.Z -= 9.f * Bell; Head.Pitch -= 18.f * Bell; Arm[0] += 24.f * Bell; Arm[1] += 24.f * Bell; break;
	case Shiver: { const float S = Dice((uint32)(int32)(ActT * 40.f), Seed), Z = Dice((uint32)(int32)(ActT * 40.f), Seed + 7u); Body.Roll += 9.f * S * K; Body.Pitch += 9.f * Z * K; Head.Yaw += 22.f * Z * K; Arm[0] += 24.f * S * K; Arm[1] += 24.f * Z * K; break; }
	case Twist: Body.Yaw += 44.f * ActSide * Bell; Body.Roll += 12.f * ActSide * Bell; Head.Yaw += 24.f * ActSide * Bell; break;
	default: Body.Pitch += 24.f * K; Body.Yaw += 18.f * ActSide * K; Head.Pitch += 30.f * K; Arm[1] += 34.f * K; break;
	}
}

// ----------------------------------------------------------------------
// I pezzetti che pendono
// ----------------------------------------------------------------------
void FEyeLoose::Build(int32 F, int32 Kind, FPut Put)
{
	const int32 K = FMath::Clamp(Kind, 1, 3) - 1;
	auto Add = [&](uint8 Where, const TCHAR* Mesh, const FVector& At, uint8 Type, float Soft = 1.f, const FRotator& Rot = FRotator::ZeroRotator, float Scale = 1.f)
	{
		UStaticMeshComponent* C = Put(Where, Mesh, At, Rot, Scale);
		if (!C) { return; }
		C->SetCastShadow(false); C->SetCullDistance(3600.f);
		FBit& B = L.AddDefaulted_GetRef();
		B.C = C; B.Rest = Rot.Quaternion(); B.Type = Type; B.Soft = Soft; B.Scale = Scale; B.Where = Where;
		if (Type == Lid) { C->SetVisibility(false); }
	};
	if (F == 0)
	{
		static const FVector Ant[3] = { FVector(-7.f, 7.f, 16.f), FVector(-6.f, 7.f, 12.f), FVector(-6.f, 0.f, 17.f) }, Eye[3] = { FVector(7.6f, 0.f, 6.5f), FVector(7.4f, -2.6f, 4.6f), FVector(6.4f, 0.f, 9.f) };
		static const TCHAR* const Ir[3] = { TEXT("KF_Iride"), TEXT("KA_Iride"), TEXT("KN_Iride") };
		static const TCHAR* const Ot[3] = { TEXT("KF_Otturatore"), TEXT("KA_Otturatore"), TEXT("KN_Otturatore") };
		Add(Chest, TEXT("AL_CaviLunghi"), FVector(-19.f, 9.f, 10.f), Hang, 1.f, FRotator(-8.f, 0.f, 0.f));
		Add(Chest, TEXT("AL_CaviCorti"), FVector(-17.f, -11.f, 16.f), Hang, 0.8f, FRotator(-6.f, 0.f, 0.f));
		Add(Head, TEXT("AL_AntennaFerro"), Ant[K], Stand, 0.45f);
		Add(Head, Ir[K], Eye[K], Iris); Add(Head, Ot[K], Eye[K], Lid);
	}
	else if (F == 1)
	{
		static const TCHAR* const Sc[3] = { TEXT("AL_ScheggiaA"), TEXT("AL_ScheggiaB"), TEXT("AL_ScheggiaB") };
		static const float Turn[3] = { 20.f, 140.f, 255.f };
		// i pezzi d'aureola galleggiano dietro la testa
		for (int32 i = 0; i < 3; ++i) { Add(Chest, Sc[i], FVector(-28.f - 1.5f * i, 0.f, 66.f), Stand, 0.35f, FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Turn[i])).Rotator()); }
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sd = s ? -1.f : 1.f;
			Add(s ? HandL : HandR, TEXT("AL_Nastro"), FVector(22.f, Sd * 43.f, -5.f), Hang, 1.5f);
			if (K == 0) { Add(Chest, TEXT("AL_NastroLungo"), FVector(-17.f, Sd * 11.f, 40.f), Hang, 1.2f, FRotator(-17.f, 0.f, 0.f)); }
			if (K == 1)
			{
				Add(Chest, TEXT("AL_Nastro"), FVector(-9.f, Sd * 10.f, -8.f), Hang, 1.4f, FRotator(-10.f, 0.f, 0.f));
				static const FVector Pl[3] = { FVector(-14.f, 60.f, 44.f), FVector(-17.f, 98.f, 48.f), FVector(-20.f, 130.f, 34.f) };
				for (const FVector& U : Pl) { Add(s ? WingL : WingR, TEXT("AL_Piuma"), FVector(U.X, U.Y * Sd, U.Z), Hang, 0.8f); }
			}
		}
	}
	else
	{
		static const FVector Big[3] = { FVector(1.12f, 1.18f, 1.12f), FVector(0.92f, 0.74f, 1.14f), FVector(0.80f, 0.86f, 0.74f) };
		static const float Gut[3] = { 1.62f, 0.72f, 0.62f };
		static const TCHAR* const Pa[3] = { TEXT("QR_Palpebre"), TEXT("QV_Palpebre"), TEXT("QP_Palpebre") };
		const FVector S = Big[K];
		const float M = S.GetMin();
		for (int32 s = 0; s < 2; ++s)
		{
			const float Sd = s ? -1.f : 1.f;
			Add(Head, s ? TEXT("AL_AntennaS") : TEXT("AL_Antenna"), FVector(9.f, Sd * 5.5f, 19.f) * S, Stand, 0.9f, FRotator::ZeroRotator, M);
			Add(Head, s ? TEXT("AL_CheliceroS") : TEXT("AL_Chelicero"), FVector(12.f, Sd * 7.f, -1.f) * S, s ? JawL : JawR, 1.f, FRotator(0.f, Sd * 14.f, 0.f), M);
		}
		Add(Belly, TEXT("AL_Cresta"), FVector(-20.2f, 0.f, 36.5f) * Gut[K], Stand, 0.35f, FRotator::ZeroRotator, Gut[K]);
		Add(Head, Pa[K], FVector::ZeroVector, Lid);
	}
}

void FEyeLoose::Tick(float Dt, const FEyeAlive& A, const FVector& Vel, const FQuat& Turn, bool bHead, float Time)
{
	const FVector V = Turn.UnrotateVector(Vel).GetClampedToMaxSize(1600.f);
	int32 i = 0;
	for (FBit& B : L)
	{
		++i;
		UStaticMeshComponent* C = B.C.Get();
		if (!C || C->IsUsingAbsoluteRotation()) { continue; }   // volato via
		if (B.bOff) { if (C->IsVisible()) { C->SetVisibility(false); } continue; }
		if (B.Type == Belly2) { C->SetRelativeScale3D(FVector(1.f + 0.5f * A.Swell, 1.f + A.Swell, 1.f + A.Swell)); continue; }
		if (B.Type == Lid) { const bool bOn = A.bShut && bHead; if (C->IsVisible() != bOn) { C->SetVisibility(bOn); } continue; }
		if (B.Type == Iris) { C->SetRelativeScale3D(FVector(1.f, 1.f + 0.13f * A.Focus, 1.f + 0.13f * A.Focus) * B.Scale); continue; }   // mette a fuoco
		if (B.Type == JawL || B.Type == JawR) { C->SetRelativeRotation((B.Rest.Rotator() + FRotator(0.f, (B.Type == JawR ? 1.f : -1.f) * (A.Jaw * 13.f - 5.f), 0.f)).Quaternion()); continue; }
		// resta indietro quando ti muovi, e il vento lo muove da fermo. Chi pende resta dritto anche se il corpo si piega
		const float Up = B.Type == Stand ? 1.f : -1.f, W = B.Type == Stand ? 15.f : 9.f;
		const float Gx = -V.X * 0.00085f * B.Soft + 0.05f * B.Soft * FMath::Sin(Time * 1.9f + i * 1.7f) + (B.Type == Hang ? -FMath::DegreesToRadians(A.Body.Pitch) * 0.8f : 0.f);
		const float Gy = -V.Y * 0.00085f * B.Soft + 0.05f * B.Soft * FMath::Sin(Time * 1.4f + i * 2.3f) + (B.Type == Hang ? FMath::DegreesToRadians(A.Body.Roll) * 0.6f : 0.f);
		Bounce(B.X, B.XV, FMath::Clamp(Gx, -0.95f, 0.95f), W, 0.2f, Dt); Bounce(B.Y, B.YV, FMath::Clamp(Gy, -0.95f, 0.95f), W, 0.2f, Dt);
		B.X = FMath::Clamp(B.X, -1.3f, 1.3f); B.Y = FMath::Clamp(B.Y, -1.3f, 1.3f);
		if (B.Type == Hang && B.Where == Chest) { B.X = FMath::Min(B.X, 0.12f); }   // i cavi e i nastri della schiena non entrano nel corpo
		C->SetRelativeRotation(FQuat::FindBetweenNormals(FVector(0.f, 0.f, Up), FVector(B.X, B.Y, Up).GetSafeNormal()) * B.Rest);
	}
}

void FEyeLoose::Hit(const FVector& Dir, float Power)
{
	for (FBit& B : L) { B.XV += float(Dir.X) * 9.f * Power * B.Soft; B.YV += float(Dir.Y) * 9.f * Power * B.Soft; }
}

UStaticMeshComponent* FEyeLoose::Break()
{
	TArray<int32> Can;
	for (int32 i = 0; i < L.Num(); ++i) { if (!L[i].bOff && L[i].C.IsValid() && (L[i].Type == Hang || L[i].Type == Stand || L[i].Type == JawL || L[i].Type == JawR) && L[i].C->IsVisible()) { Can.Add(i); } }
	if (!Can.Num()) { return nullptr; }
	FBit& B = L[Can[FMath::RandRange(0, Can.Num() - 1)]];
	B.bOff = true;
	return B.C.Get();
}

void FEyeLoose::Mend() { for (FBit& B : L) { if (B.bOff && B.C.IsValid()) { B.bOff = false; B.C->SetVisibility(true); } } }
