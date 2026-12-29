// EYE IN THE SKY - (Claude di Manu) LE ARMI IN MANO AI ROBOT DEI SEGUACI. Manu, 27/12/2026: "i rossi hanno i fucili e li vedi in mano".
// Le nove armi delle classi (Terra/EyeFactionShot.cpp) restano quelle di Simo: danno, cadenza, mosse e suoni. Qui prendono il modello
// di un'arma dell'arsenale (Terra/EyeGunModels.cpp), con le due mani, la mira, il rinculo e la ricarica di quell'arma.
// Il modello sta in uno degli otto posti (FEyeGun::Body): i tre posti della classe si scambiano il modello con quelli vuoti.
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeArsenal.h"
#include "Terra/EyeFactionShot.h"
#include "Terra/EyeMotion.h"
#include "Components/SceneComponent.h"

namespace
{
	// Look: che arma impugna il corpo intero visto da fuori (0 pistola, 1 pompa, 2 mitra, 3 arma lunga da mischia, 4 precisione)
	struct FDress { const TCHAR* Weapon; int8 Look; };
	const FDress Dresses[3][3] = {
		{ { TEXT("MARTELLO DA GUERRA"), 3 }, { TEXT("MITRAGLIATRICE PESANTE"), 2 }, { TEXT("DOPPIETTA A DRAGO"), 1 } },          // Fonditore: maglio, rivettatrice, colata
		{ { TEXT("MORTAIO PORTATILE"), 1 }, { TEXT("GATLING DEL MAX"), 2 }, { TEXT("BORDATA DELL'OCCHIO"), 1 } },                 // Artigliere: obice, rotante, contraccolpo
		{ { TEXT("OCCHIO DEL GIUDIZIO"), 4 }, { TEXT("LANCIAGRANATE"), 1 }, { TEXT("PRISMA DELL'OCCHIO"), 2 } } };                // Falconiere: impulso, artiglio a razzo, fascio

	int32 FindWeapon(const TCHAR* Name)
	{
		for (int32 i = 0; i < EyeArsenal::Num(); ++i) { if (FCString::Strcmp(EyeArsenal::Get(i).Name, Name) == 0) { return i; } }
		return -1;
	}
}

void AEyeSurvivor::DressRobot()
{
	const int32 Kd = KitKind();
	const bool bWant = !bRemote && bRites && Faction == EyeFaction::Eye && Kd >= 1 && Kd <= 3 && !FEyeMorphArms::Has(Faction, Kd);   // (Claude di Simo) col braccio che si trasforma non servono
	if (!bWant && !bRobotGuns) { return; }
	bRobotGuns = bWant;
	// si riparte sempre dai modelli al loro posto
	for (int32 i = 0; i < NumGuns; ++i)
	{
		const FEyeGun& B = BaseGuns[i];
		FEyeGun& G = Guns[i];
		G.Model = B.Model; G.Muzzle = B.Muzzle; G.Moving = B.Moving; G.Hip = B.Hip; G.Ads = B.Ads; G.Body = i; G.Dress = -1;
	}
	if (bWant)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			const int32 W = FindWeapon(Dresses[Kd - 1][i].Weapon);
			if (W < 0) { continue; }
			const int32 Other = GunOfBody(EyeArsenal::Get(W).Slot);
			if (Other >= 0 && Other != i)
			{
				FEyeGun& A = Guns[i]; FEyeGun& B = Guns[Other];
				Swap(A.Model, B.Model); Swap(A.Muzzle, B.Muzzle); Swap(A.Moving, B.Moving); Swap(A.Hip, B.Hip); Swap(A.Ads, B.Ads); Swap(A.Body, B.Body);
			}
			Guns[i].Dress = W;
		}
	}
	for (int32 i = 0; i < NumGuns; ++i) { ApplyGunLook(i); }
	RefreshViewModel();
}

int32 AEyeSurvivor::BodyGun() const
{
	const int32 G = bRemote ? (int32)Pose.Gun : Current, Kd = GetKind();
	if (Faction != EyeFaction::Eye || Kd < 1 || Kd > 3) { return G; }
	return Dresses[Kd - 1][FMath::Clamp(G, 0, 2)].Look;
}

/** Il maglio si tiene a due mani: un colpo secco dall'alto, poi risale piano. */
void AEyeSurvivor::HammerPose(FVector& Off, FRotator& Rot)
{
	const FEyeGun& G = Guns[Current];
	if (G.Body != EyeArsenal::SMelee || G.bMelee || !G.Moving) { return; }
	HammerT += GetWorld()->GetDeltaSeconds();
	struct FKey { float T, Pitch, X, Y, Z; };
	static const FKey K[] = { { 0.f, 8.f, 0.f, 0.f, 0.f }, { 0.05f, 40.f, -6.f, 2.f, 9.f }, { 0.13f, -72.f, 17.f, -5.f, -3.f }, { 0.22f, -76.f, 16.f, -5.f, -5.f }, { 0.36f, -40.f, 8.f, -2.f, -3.f }, { 0.60f, 8.f, 0.f, 0.f, 0.f } };
	FKey P = K[5];
	for (int32 i = 0; i + 1 < (int32)UE_ARRAY_COUNT(K); ++i)
	{
		if (HammerT >= K[i].T && HammerT < K[i + 1].T)
		{
			const float A = EyeMotion::Ease((HammerT - K[i].T) / (K[i + 1].T - K[i].T));
			P.Pitch = FMath::Lerp(K[i].Pitch, K[i + 1].Pitch, A); P.X = FMath::Lerp(K[i].X, K[i + 1].X, A);
			P.Y = FMath::Lerp(K[i].Y, K[i + 1].Y, A); P.Z = FMath::Lerp(K[i].Z, K[i + 1].Z, A);
			break;
		}
	}
	G.Moving->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator(P.Pitch, 0.f, 0.f));
	Off += FVector(P.X, P.Y, P.Z);
	Rot.Roll += HammerT < 0.36f ? -6.f : 0.f;
}
