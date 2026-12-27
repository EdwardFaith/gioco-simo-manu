// EYE IN THE SKY - (Claude di Simo) le pose delle abilita' delle classi: vedi EyeClassCast.h
#include "Terra/EyeClassCast.h"

namespace EyeCast
{
	namespace
	{
		struct FKey { float LUp, LOut, RUp, ROut, Body, Twist, Drop, Rise, Head; };
		struct FMove { float Wind, Back; FKey A, B; };   // A = la carica, B = quando parte
		const FMove GMoves[Num] = {
			// SEGUACI
			/* Torretta     */ { 0.55f, 0.85f, {  20,  20, 168,  14,  15, -22,  0,  0,  10 }, {  40, 30,  22,  4, -34,  16, 36,  0, -10 } },   // pugno a terra
			/* Bombardam.   */ { 0.65f, 1.30f, {  96, -24,  92,   0,  -7,   0, 46,  0,   0 }, {  96, -24,  90,  0,   3,   0, 46,  0,   0 } },   // in ginocchio, punta
			/* Falco        */ { 0.45f, 0.80f, {  96, -32,  28,  22,   9,  26,  6,  0, -12 }, { 168, 18,  18, 26,   5, -16,  0,  0,  28 } },   // lo lancia dal braccio
			// FEDELI
			/* Spade        */ { 0.85f, 1.10f, { 166,  30, 166,  30,  16,   0,  0, 46,  26 }, {  34, 52,  34, 52, -15,   0,  0, 30, -16 } },   // le chiama e le fa cadere
			/* Colonna      */ { 0.80f, 4.90f, { 168,  12, 168,  12,  18,   0,  0, 30,  30 }, {  96,  18, 150, 30,  -6,  14,  0, 40,   0 } },   // raccoglie il sole in alto, poi lo guida con la mano
			/* Coro         */ { 0.55f, 5.60f, {  90, -20,  90, -20, -10,   0,  0, 15, -16 }, { 122, 60, 122, 60,  14,   0,  0, 46,  22 } },   // canta sospeso
			// FNORD
			/* Uovo         */ { 0.85f, 0.80f, {  62,  50,  62,  50,  27,   0,  0,  0,  16 }, {  30, 40,  30, 40, -21,   0, 24,  0, -10 } },   // si gonfia e depone
			/* Mimetismo    */ { 0.40f, 0.70f, { 152, -30, 152, -30,  -8,   0, 10,  0,  20 }, {  40, 40,  40, 40, -10,   0, 24,  0,   0 } },   // il manto scende
			/* Parassita    */ { 0.40f, 0.80f, {  40,  40,  40,  40, -15,   0, 28,  0,   0 }, {  96, 20,  96, 20, -40,   0,  0, 26,  10 } } }; // il balzo
		const FMove& Move(int32 Code) { return GMoves[FMath::Clamp(Code, 0, Num - 1)]; }
		float Ease(float T) { return FMath::SmoothStep(0.f, 1.f, T); }
	}

	float Wind(int32 Code) { return Move(Code).Wind; }
	float Length(int32 Code) { return Move(Code).Wind + Move(Code).Back; }

	FEyeCastPose At(int32 Code, float T)
	{
		FEyeCastPose P;
		if (Code < 0 || Code >= Num || T < 0.f || T > Length(Code)) { return P; }
		const FMove& M = Move(Code);
		// il colpo parte secco (un decimo di secondo), va un po' oltre e torna
		const float After = T - M.Wind, Raw = FMath::Clamp(After / 0.10f, 0.f, 1.f);
		P.Hit = Ease(Raw);
		const float Over = After > 0.10f ? 0.16f * FMath::Exp(-7.f * (After - 0.10f)) * FMath::Cos(17.f * (After - 0.10f)) : 0.16f * Raw;
		const float H = P.Hit + (After > 0.f ? Over : 0.f);
		P.K = Ease(FMath::Clamp(T / (M.Wind * 0.6f), 0.f, 1.f)) * Ease(FMath::Clamp((Length(Code) - T) / 0.35f, 0.f, 1.f));
		// in carica si tira ancora indietro piano, e trema di forza alla fine
		const float Pull = 1.f + 0.10f * FMath::Clamp(T / M.Wind, 0.f, 1.f), Tremble = After < 0.f ? 1.6f * FMath::Square(FMath::Clamp(T / M.Wind, 0.f, 1.f)) : 0.f;
		auto Mix = [&](float A, float B) { return FMath::Lerp(A * (After < 0.f ? Pull : 1.1f), B, H); };
		P.Up[0] = Mix(M.A.LUp, M.B.LUp) + Tremble * FMath::Sin(T * 71.f); P.Up[1] = Mix(M.A.RUp, M.B.RUp) + Tremble * FMath::Sin(T * 67.f + 1.f);
		P.Out[0] = FMath::Lerp(M.A.LOut, M.B.LOut, H); P.Out[1] = FMath::Lerp(M.A.ROut, M.B.ROut, H);
		P.Body = Mix(M.A.Body, M.B.Body); P.Twist = Mix(M.A.Twist, M.B.Twist);
		P.Drop = FMath::Max(0.f, FMath::Lerp(M.A.Drop, M.B.Drop, H)); P.Rise = FMath::Max(0.f, FMath::Lerp(M.A.Rise, M.B.Rise, H));
		if (M.Back > 3.f && After > 0.f) { P.Rise += 5.f * FMath::Sin(After * 2.2f); P.Up[0] += 6.f * FMath::Sin(After * 3.1f); P.Up[1] += 6.f * FMath::Sin(After * 3.1f + 0.5f); P.Head = 6.f * FMath::Sin(After * 6.2f); }
		P.Head += FMath::Lerp(M.A.Head, M.B.Head, H);
		return P;
	}

	FVector ArmDir(float Up, float Out, float Side)
	{
		const float U = FMath::DegreesToRadians(Up), O = FMath::DegreesToRadians(Out);
		// aprire un braccio alzato o abbassato lo porta comunque di lato
		return FVector(FMath::Sin(U) * FMath::Cos(O), Side * FMath::Sin(O) * FMath::Max(0.35f, FMath::Abs(FMath::Sin(U))), -FMath::Cos(U)).GetSafeNormal();
	}

	void Hand(const FEyeCastPose& P, int32 Side01, FVector& At, FRotator& Rot)
	{
		if (P.K <= 0.001f) { return; }
		const float Side = Side01 ? 1.f : -1.f;
		const FVector D = ArmDir(P.Up[Side01], P.Out[Side01], Side), Base = ArmDir(82.f, 6.f, Side);
		// il braccio gira attorno alla spalla: una quarantina di cm sullo schermo, mai dentro l'occhio
		FVector Off = (D - Base) * FVector(20.f, 26.f, 27.f);
		Off.X = FMath::Max(Off.X, -9.f); Off.Z = FMath::Clamp(Off.Z, -14.f, 22.f); Off.Z -= P.Drop * 0.10f; Off.X += P.Body * -0.12f;
		At += Off * P.K;
		Rot.Pitch += FMath::Clamp((P.Up[Side01] - 82.f) * 0.55f, -42.f, 46.f) * P.K;
		Rot.Yaw += Side * P.Out[Side01] * 0.42f * P.K;
		Rot.Roll += P.Twist * 0.25f * P.K;
	}

	float Zoom(int32 Code, float T)
	{
		if (Code < 0 || T < 0.f || T > Length(Code)) { return 1.f; }
		const float W = Wind(Code);
		if (T < W) { return FMath::Lerp(1.f, 0.90f, Ease(T / W)); }
		return 1.f + 0.07f * FMath::Exp(-4.5f * (T - W));
	}

	float Bars(int32 Code, float T)
	{
		if (Code < 0 || T < 0.f) { return 0.f; }
		const float W = Wind(Code);
		return Ease(FMath::Clamp(T / (W * 0.7f), 0.f, 1.f)) * Ease(FMath::Clamp((W + 0.75f - T) / 0.4f, 0.f, 1.f));
	}
}
