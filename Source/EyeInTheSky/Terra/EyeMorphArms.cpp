#include "Terra/EyeMorphArms.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNetTypes.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	const TCHAR* const MorphPre[3][3] = { { TEXT("KF"), TEXT("KA"), TEXT("KN") }, { TEXT("FG"), TEXT("FA"), TEXT("FC") }, { TEXT("QR"), TEXT("QV"), TEXT("QP") } };
	const TCHAR* const MorphBit[6] = { TEXT("N"), TEXT("M"), TEXT("A"), TEXT("B"), TEXT("C"), TEXT("D") };

	FString MorphName(int32 F, int32 K, int32 W, int32 B) { return FString::Printf(TEXT("AW_%s%d_%s"), MorphPre[F][K - 1], W + 1, MorphBit[B]); }
	float Part01(float K, float From, float To) { return FMath::SmoothStep(0.f, 1.f, FMath::Clamp((K - From) / (To - From), 0.f, 1.f)); }
	/** Arriva e passa appena oltre, poi si assesta: lo scatto del metallo che va a posto. */
	float Snap(float T) { const float U = FMath::Clamp(T, 0.f, 1.f) - 1.f; return 1.f + 2.4f * U * U * U + 1.4f * U * U; }
	/** Gira e scala attorno a un punto (non attorno alla mano). */
	FTransform About(const FVector& P, const FQuat& Q, const FVector& Move = FVector::ZeroVector, const FVector& Sc = FVector(1.f)) { return FTransform(Q, P + Move - Q.RotateVector(P * Sc), Sc); }
	FQuat Turn(const FVector& Axis, float Deg) { return FQuat(Axis, FMath::DegreesToRadians(Deg)); }
}

bool FEyeMorphArms::Has(int32 F, int32 K)
{
	return F >= 0 && F <= 2 && K >= 1 && K <= 3 && EyeAssets::CloseBody(*MorphName(F, K, 0, 0)) != nullptr;
}

FVector FEyeMorphArms::Reach(int32 K, int32 W)
{
	static const FVector Ahead[3][3] = {
		{ FVector(0.f), FVector(20.f, 9.f, 3.f), FVector(6.f, 7.f, 4.f) },
		{ FVector(0.f), FVector(15.f, 11.f, 7.f), FVector(10.f, 9.f, 6.f) },
		{ FVector(0.f), FVector(8.f, 9.f, 1.f), FVector(24.f, 10.f, 2.f) } };
	return Ahead[FMath::Clamp(K, 1, 3) - 1][FMath::Clamp(W, 0, 2)];
}

FVector FEyeMorphArms::Float(int32 K, int32 W, const TCHAR* Mesh)
{
	if (K == 2 && Mesh && FString(Mesh).EndsWith(TEXT("_N"))) { return FVector::ZeroVector; }   // il bracciale dell'Arcangelo resta al polso
	static const FVector Off[3][3] = {
		{ FVector(-4.f, 0.f, 7.f), FVector(11.f, 0.f, 2.f), FVector(0.f, 0.f, 0.f) },      // lancia sopra la mano, bilancia davanti, bracciale al polso
		{ FVector(0.f, 0.f, 0.f), FVector(8.f, 0.f, 9.f), FVector(15.f, 0.f, 4.f) },      // penne sul dorso, aureola sopra le dita, stella davanti
		{ FVector(8.f, 0.f, 6.f), FVector(16.f, 0.f, 3.f), FVector(0.f, 0.f, 0.f) } };    // maschera e campana davanti, organo sul polso
	return Off[FMath::Clamp(K, 1, 3) - 1][FMath::Clamp(W, 0, 2)];
}

bool FEyeMorphArms::Build(int32 InFaction, int32 InKind, TFunctionRef<UStaticMeshComponent*(int32, int32, const TCHAR*, FTransform&)> Make)
{
	Reset();
	if (!Has(InFaction, InKind)) { return false; }
	Faction = InFaction; Kind = InKind;
	for (int32 W = 0; W < 3; ++W)
	{
		float Far = -1000.f;
		for (int32 S = 0; S < (Faction == EyeFaction::Fnord ? 2 : 1); ++S)
		{
			for (int32 B = 0; B < 6; ++B)
			{
				const FString Name = MorphName(Faction, Kind, W, B);
				UStaticMesh* Sm = EyeAssets::CloseBody(*Name);
				if (!Sm) { continue; }
				FPart P;
				UStaticMeshComponent* C = Make(W, S, *Name, P.Base);
				if (!C) { continue; }
				const FBox Box = Sm->GetBoundingBox();
				P.C = C; P.Weapon = (uint8)W; P.Side = (uint8)S; P.Bit = (uint8)B; P.Mid = Box.GetCenter(); P.bHidden = true;
				C->SetHiddenInGame(true);
				At[W][S] = P.Base;
				if (Faction != EyeFaction::Fnord && B < 2 && Box.Max.X > Far) { Far = Box.Max.X; Tip[W] = FVector(Far, P.Mid.Y, P.Mid.Z); }
				Parts.Add(MoveTemp(P));
			}
		}
	}
	return IsOn();
}

float FEyeMorphArms::Busy() const { return Shown < 0 ? 0.f : FMath::Sin(PI * FMath::Clamp(Out[Shown], 0.f, 1.f)); }

bool FEyeMorphArms::Muzzle(int32 W, int32 S, FVector& Where) const
{
	for (const FPart& P : Parts)
	{
		const UStaticMeshComponent* C = P.C.Get();
		if (P.Weapon != W || P.Side != S || !C || !C->GetAttachParent() || !C->IsVisible()) { continue; }
		Where = C->GetAttachParent()->GetComponentTransform().TransformPosition(P.Base.TransformPosition(Tip[W]));
		return true;
	}
	return false;
}

void FEyeMorphArms::Tick(float Dt, const FEyeMorphIn& In)
{
	if (!IsOn()) { return; }
	Time += Dt;
	const int32 Want = FMath::Clamp(In.Pick, 0, 2);
	if (Shown < 0) { Shown = Want; Out[Want] = 1.f; }
	Shown = Want;
	const bool bEye = Faction == EyeFaction::Eye, bHoly = Faction == EyeFaction::Faithful;
	// la lancia e l'aureola volano via davvero: tornano a schegge quando sono di nuovo pronte
	const bool bGone = bHoly && In.Ammo <= 0 && ((Kind == 1 && Want == 0) || (Kind == 2 && Want == 1));
	float Busiest = 0.f;
	for (int32 W = 0; W < 3; ++W) { if (W != Want) { Out[W] = FMath::Max(0.f, Out[W] - Dt / (bEye ? 0.20f : 0.16f)); bGrow[W] = false; Busiest = FMath::Max(Busiest, Out[W]); } }
	if (bGone) { Out[Want] = 0.f; }
	else if (Busiest < 0.35f) { bGrow[Want] = true; Out[Want] = FMath::Min(1.f, Out[Want] + Dt / (bEye ? 0.42f : (bHoly ? 0.46f : 0.50f))); }
	const float Kr = In.Kick[1], Hot = FMath::Max(Kr, In.Charge);
	Speed = FMath::FInterpTo(Speed, Hot > 0.25f ? 1.f : 0.f, Dt, Hot > 0.25f ? 9.f : 1.6f);
	Spin = FMath::Fmod(Spin + Dt * (40.f + 1900.f * Speed), 3600.f);
	const float Load = In.Reload < 0.f ? 0.f : FMath::Sin(PI * FMath::Clamp(In.Reload, 0.f, 1.f));
	const FVector X = FVector::ForwardVector, Y = FVector::RightVector, Z = FVector::UpVector;

	for (FPart& P : Parts)
	{
		UStaticMeshComponent* C = P.C.Get();
		if (!C) { continue; }
		const int32 W = P.Weapon, B = P.Bit, Pl = B - 2;
		const float K = Out[W], Kk = Faction == EyeFaction::Fnord ? In.Kick[P.Side == 0 ? 1 : 0] : Kr;
		const bool bHusk = Faction == EyeFaction::Fnord && Pl >= 0;
		const bool bHide = K <= 0.001f || (bHusk && (K >= 1.f || !bGrow[W]));
		if (bHide != P.bHidden) { P.bHidden = bHide; C->SetHiddenInGame(bHide); }
		if (bHide) { continue; }
		FTransform T = FTransform::Identity;

		// ---- ferma e sparando: ogni arma ha il suo movimento
		if (bEye)
		{
			const int32 Id = (Kind - 1) * 3 + W;
			if (B == 1)
			{
				switch (Id)
				{
				case 0: T = FTransform(X * (15.f * FMath::Sin(PI * FMath::Min(1.f, Kk * 1.25f)) - 5.f * In.Charge)); break;                      // la pressa batte
				case 1: T = FTransform(X * (-4.f * Kk)); break;                                                                                   // il pistone
				case 2: T = About(P.Mid, FQuat::Identity, FVector::ZeroVector, FVector(1.f + 0.05f * FMath::Sin(Time * 7.f) + 0.10f * Kk)); break; // il metallo che bolle
				case 3: T = FTransform(X * (-10.f * Kk)); break;                                                                                  // la canna rincula
				case 4: T = About(P.Mid, Turn(X, Spin), X * (-1.2f * Kk)); break;                                                                 // le sei canne girano
				case 5: T = FTransform(X * (-7.f * Kk)); break;
				case 6: T = About(P.Mid, Turn(X, 12.f * Kk), X * (-3.f * Kk)); break;
				case 7: T = About(P.Mid, FQuat::Identity, X * (Kk > 0.12f ? 30.f : -2.f * Load), FVector(Kk > 0.12f ? 0.001f : 1.f)); break;     // la mano parte col razzo
				default: T = About(P.Mid, Turn(X, Spin * 0.25f), FVector::ZeroVector, FVector(1.f, 1.f + 0.16f * Speed, 1.f + 0.16f * Speed)); break;
				}
			}
			// ricaricando le piastre si aprono un poco e l'arma respira calore
			const float Vent = FMath::Max(Load * 0.75f, 0.10f * Speed);
			float Open = Vent;
			if (K < 1.f)
			{
				const float Q = bGrow[W] ? K : K * 0.8f;
				Open = FMath::Max(Open, Part01(Q, 0.f, 0.32f) * (1.f - Part01(Q, 0.70f + 0.05f * FMath::Max(Pl, 0), 0.96f)));
				if (B < 2)
				{
					// il cuore scorre fuori dall'avambraccio e si incastra; il pezzo mobile arriva un attimo dopo, girando
					const float In01 = B == 0 ? Snap(Part01(Q, 0.12f, 0.72f)) : Snap(Part01(Q, 0.36f, 0.92f));
					const FVector Root(-24.f, 0.f, 0.f);
					T = T * About(Root, Turn(X, (B == 0 ? -80.f : 200.f) * (1.f - In01)), X * (B == 0 ? -5.f : -16.f) * (1.f - In01), FVector(FMath::Lerp(0.42f, 1.f, In01), FMath::Lerp(0.55f, 1.f, In01), FMath::Lerp(0.55f, 1.f, In01)));
				}
			}
			if (Pl >= 0)
			{
				const float G = FMath::DegreesToRadians(-90.f * Pl);   // nel gioco Y e' allo specchio di Blender
				const FVector Dir(0.f, FMath::Cos(G), FMath::Sin(G)), Hinge = FVector(P.Mid.X - 9.f, 0.f, 0.f) + Dir * 6.f;
				T = T * About(Hinge, FQuat(FVector::CrossProduct(X, Dir), FMath::DegreesToRadians(46.f * Open)), Dir * (3.2f * Open));
			}
		}
		else if (bHoly)
		{
			const int32 Id = (Kind - 1) * 3 + W;
			const float Bob = FMath::Sin(Time * 1.7f + B * 0.8f);
			switch (Id)
			{
			case 0: T = FTransform(X * (-10.f * In.Charge)); break;
			case 1:
				if (B == 1) { T = About(P.Mid, Turn(Z, Time * 70.f)); }
				if (Pl >= 0) { T = FTransform(FVector(0.f, 0.f, (Pl % 2 ? -1.f : 1.f) * (1.1f * FMath::Sin(Time * 1.3f) + 1.6f * Kk))); }   // i piatti si inclinano
				break;
			case 2: if (Pl >= 0) { T = About(FVector(-8.f, 0.f, 0.f), Turn(Y, 3.f * Bob) * Turn(Z, 3.f * FMath::Cos(Time * 1.3f + B)), FVector::ZeroVector, FVector(1.f + 0.7f * Kk, 1.f, 1.f)); } break;
			case 3: if (B > 0) { const float Fan = Kk * FMath::Clamp(1.f - 0.15f * FMath::Abs(P.Mid.Y), 0.3f, 1.f); T = FTransform(Turn(Y, -1.5f * Bob), X * (6.f * Fan)); } break;
			case 4: if (B == 1) { T = About(P.Mid, Turn(Z, Time * 220.f + Spin)); } break;
			case 5:
				if (B == 1) { T = About(P.Mid, Turn(Z, Time * 60.f), FVector::ZeroVector, FVector(1.f + 0.05f * Bob + 0.35f * Kk)); }
				if (Pl >= 0) { T = About(P.Mid, Turn(Pl == 0 ? Z : (Pl == 1 ? Y : X), Time * (45.f + 25.f * Pl))); }
				break;
			case 6: T = About(P.Mid, Turn(Y, 2.f * FMath::Sin(Time * 1.2f)), Pl >= 0 ? (P.Mid - FVector(12.f, 0.f, 0.f)).GetSafeNormal() * (3.f * Kk) : X * (4.f * Kk)); break;
			case 7: T = About(FVector(13.f, 0.f, 12.f), Turn(Y, (6.f + (B == 1 ? 14.f : 0.f)) * FMath::Sin(Time * 2.2f) * (0.4f + 0.6f * Speed) - 18.f * Kk)); break;
			default: if (B > 0) { T = FTransform(P.Mid.GetSafeNormal() * (2.5f * FMath::Max(0.f, FMath::Sin(Kk * 9.f - B)))); } break;
			}
			if (K < 1.f)
			{
				// le schegge: girano strette attorno alla mano, poi ognuna trova il suo posto con uno scatto
				const float L = Snap(Part01(K, 0.10f + 0.07f * B, 0.72f + 0.05f * B)), Far = 1.f - L;
				const float A = B * 60.f + (bGrow[W] ? -1.f : 1.f) * 420.f * Far;
				const FVector Orbit = Turn(X, A).RotateVector(FVector(0.f, 0.f, 13.f + 2.f * B)) + X * (6.f - 4.f * B + 3.f * Far);
				T = T * About(P.Mid, Turn(FVector(0.4f, 0.7f, 0.5f).GetSafeNormal(), 300.f * Far), (Orbit - P.Mid) * Far, FVector(FMath::Lerp(0.16f, 1.f, L)));
			}
		}
		else
		{
			// tutto cio' che e' vivo respira; allo sparo si strizza
			const float Br = 0.025f * FMath::Sin(Time * 2.6f + P.Side * 1.7f + W);
			if (B == 1 && !(Kind == 2 && W == 0)) { T = About(P.Mid, FQuat::Identity, FVector::ZeroVector, FVector(1.f + Br - 0.05f * Kk, 1.f + 1.6f * Br - 0.18f * Kk + 0.22f * In.Charge, 1.f + 1.6f * Br - 0.18f * Kk + 0.22f * In.Charge)); }
			if (B == 1 && Kind == 2 && W == 0) { T = About(FVector(-82.f, 0.f, 22.f), Turn(Y, 2.5f * FMath::Sin(Time * 1.9f + P.Side) - 9.f * Kk)); }   // la seconda lama si apre
			if (K < 1.f)
			{
				const FVector Root(-84.f, 0.f, 8.f);
				if (B < 2)
				{
					// la zampa nuova si gonfia sotto la pelle vecchia
					const float G = bGrow[W] ? Part01(K, 0.05f, 0.80f) : Part01(K, 0.f, 0.9f), Wet = 1.f + 0.10f * FMath::Sin(G * PI);
					T = T * About(Root, Turn(X, 14.f * FMath::Sin(K * 40.f) * (1.f - G)), FVector::ZeroVector, FVector(FMath::Lerp(0.72f, 1.f, G), FMath::Lerp(0.38f, Wet, G), FMath::Lerp(0.38f, Wet, G)));
				}
				else
				{
					const float Crack = Part01(K, 0.22f, 0.60f), Fall = FMath::Square(FMath::Max(0.f, K - 0.45f) / 0.55f), Sd = P.Mid.Y >= 0.f ? 1.f : -1.f;
					T = About(FVector(P.Mid.X - 20.f, 0.f, P.Mid.Z - 4.f), Turn(X, -Sd * (55.f * Crack + 70.f * Fall)) * Turn(Y, -30.f * Fall), FVector(-6.f * Fall, Sd * (7.f * Crack + 16.f * Fall), -75.f * Fall), FVector(1.f, 1.f - 0.3f * Fall, 1.f - 0.3f * Fall));
				}
			}
		}
		C->SetRelativeTransform(T * P.Base);
	}
}
