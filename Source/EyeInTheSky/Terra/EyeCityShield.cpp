// EYE IN THE SKY - (Claude di Manu) IL NUCLEO E LO SCUDO DELLA CITTA': le regole in Terra/EyeCityShield.h.
#include "Terra/EyeCityShield.h"
#include "Core/EyeAssets.h"
#include "Core/EyeMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeSpacePirates.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShieldLook.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeWingShip.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float CoreMax = 6000.f;         // quanto danno regge il nucleo
	constexpr float CoreSeeDist = 60000.f;    // il nucleo si disegna entro 600 m
	constexpr float DomeSeeDist = 260000.f;   // la cupola (solo la piu' vicina) entro 2,6 km dal bordo
	const FLinearColor ShieldBlue(0.3f, 0.6f, 1.f);

	FEyeNetConquest* CoreState(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}


	/** I cubetti del nucleo: riempiono il modello (Tools/nucleo_blender.py), si vedono nei buchi. */
	void PaintCore(UEyeBlockMesh* M, int32 Style, bool bBroken)
	{
		const FLinearColor Metal = Style == 1 ? FLinearColor(0.82f, 0.78f, 0.7f) : (Style == 2 ? FLinearColor(0.07f, 0.14f, 0.05f) : FLinearColor(0.09f, 0.075f, 0.075f));
		const FLinearColor Glow = SideColor(Style);
		const float R = M->Res;
		UEyeBlockMesh::FCell Cell;
		for (int32 z = -8; z < 46; ++z) for (int32 y = -19; y < 19; ++y) for (int32 x = -19; x < 19; ++x)
		{
			const FVector P = (FVector(x, y, z) + 0.5f) * R;
			const float D = P.Size2D();
			// il basamento, il collo, il cuore (una palla a 620 cm), la corona
			// (sempre un filo dentro al modello: se no i cubetti si vedrebbero fra gli anelli e fra le costole)
			const float Ball = FVector(P.X, P.Y, P.Z - 620.f).Size(), BallR = Style == 1 ? 145.f : 205.f;
			const bool bBase = Style == 2 ? FMath::Square(D / 435.f) + FMath::Square((P.Z + 40.f) / 160.f) < 1.f : P.Z < 180.f && D < (P.Z < 45.f ? 435.f : (P.Z < 105.f && Style == 1 ? 385.f : 325.f));
			const bool bNeck = P.Z < 430.f && D < (Style == 0 ? 155.f : 118.f);
			const bool bCrown = Style == 0 ? (P.Z > 820.f && P.Z < 1080.f && D < (P.Z < 930.f ? 115.f : 42.f)) : (Style == 2 && P.Z > 840.f && P.Z < 935.f && D < 145.f);
			if (!bBase && !bNeck && !bCrown && Ball > BallR) { continue; }
			if (bBroken)
			{
				// resta il basamento sventrato, coi bordi mangiati
				if (P.Z > 230.f - D * 0.25f + 150.f * Hash01(Hash3(x, y, 0, 77u)) || (D < 150.f && P.Z > 40.f)) { continue; }
			}
			const bool bHot = Ball < BallR;
			Cell.Color = bHot ? Glow : Metal * (0.75f + 0.4f * Hash01(Hash3(x, y, z, 5u)));
			Cell.Emissive = bHot && !bBroken ? 3.f : 0.f;
			Cell.Pattern = bHot ? 0 : 3;
			M->Cells.Add(FIntVector(x, y, z), Cell);
		}
		if (bBroken) { M->Scorch(0.75f); }
	}

	UEyeMesh* MakeCityDome(AActor* Owner, const EyeCityShield::FDome& S)
	{
		constexpr int32 Nu = 128, Nv = 32;
		TArray<FVector> V, N;
		TArray<FVector2D> UV;
		TArray<FLinearColor> C;
		TArray<int32> T;
		// (il materiale legge l'altezza in V, 0..45: gli esagoni vengono da una quindicina di metri)
		const double Around = 2.0 * PI * S.R / ((S.R + S.H) / 45.0);
		for (int32 v = 0; v <= Nv; ++v) for (int32 u = 0; u <= Nu; ++u)
		{
			const double A = u * 2.0 * PI / Nu, B = v * HALF_PI / Nv;
			// (r/R)^3 + (z/H)^3 = 1, e sotto il primo giro un orlo dentro il terreno (le valli attorno alla citta')
			const double Zk = FMath::Pow(FMath::Sin(B), 2.0 / 3.0), Rk = FMath::Pow(FMath::Max(0.0, 1.0 - Zk * Zk * Zk), 1.0 / 3.0);
			const FVector P(FMath::Cos(A) * Rk * S.R, FMath::Sin(A) * Rk * S.R, v == 0 ? -3000.0 : Zk * S.H);
			V.Add(P);
			N.Add(FVector(FMath::Cos(A) * Rk * Rk / S.R, FMath::Sin(A) * Rk * Rk / S.R, Zk * Zk / S.H).GetSafeNormal(1e-12, FVector::UpVector));
			UV.Add(FVector2D(u * Around / Nu, v * 45.0 / Nv));
			C.Add(FLinearColor::White);
		}
		for (int32 v = 0; v < Nv; ++v) for (int32 u = 0; u < Nu; ++u)
		{
			const int32 I = u + v * (Nu + 1);
			T.Append({ I, I + 1, I + Nu + 1, I + 1, I + Nu + 2, I + Nu + 1 });
		}
		UEyeMesh* M = NewObject<UEyeMesh>(Owner);
		M->SetupAttachment(Owner->GetRootComponent());
		M->SetAbsolute(true, true, true);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetVisibleInRayTracing(false);
		M->bNeverDistanceCull = true;
		M->RegisterComponent();
		M->CreateMeshSection_LinearColor(0, V, T, N, UV, C);
		M->SetWorldLocation(S.C);
		// (costruzioni) la pelle e i pezzi volanti della fazione: saette, aureole alate, sciame
		UEyeShieldSkin::Wear(M, S.R, S.H, 2.f, Around, 45.f, FMath::Clamp(S.R / 6000.0, 1.0, 7.0))->SetStyle(S.Owner);
		return M;
	}
}

// ----------------------------------------------------------------------
// Lo stato (tutti i computer)
// ----------------------------------------------------------------------
int32 EyeConquest::CoreHP(const UObject* Ctx, int32 City)
{
	const FEyeNetConquest* S = CoreState(Ctx);
	const int32 G = S && S->Cores.IsValidIndex(City) ? (int32)S->Cores[City] : 100;
	return G <= 100 ? G : 0;
}

int32 EyeConquest::CoreRepair(const UObject* Ctx, int32 City)
{
	const FEyeNetConquest* S = CoreState(Ctx);
	const int32 G = S && S->Cores.IsValidIndex(City) ? (int32)S->Cores[City] : 100;
	return G > 100 ? G - 100 : 0;
}

bool EyeConquest::CityShield(const UObject* Ctx, int32 City)
{
	const FEyeNetConquest* S = CoreState(Ctx);
	return S && S->Cores.IsValidIndex(City) && S->Cores[City] > 0 && S->Cores[City] <= 100 && EyeFrontline::Fights(Ctx, City) && !IsCut(Ctx, City);
}

FVector EyeConquest::FCityInfo::CoreFeet() const
{
	const FIntPoint P = FGenerator::CityCoreSpot(City);
	return FVector(P.X * (double)VoxelSize, P.Y * (double)VoxelSize, City.Ground * (double)VoxelSize);
}

// ----------------------------------------------------------------------
// La cupola
// ----------------------------------------------------------------------
namespace EyeCityShield
{
	FDome Shape(const UObject* Ctx, int32 City)
	{
		FDome D;
		const FLayout* L = EyeConquest::Get(Ctx);
		if (!L || !L->Cities.IsValidIndex(City)) { return D; }
		const FCityInfo& CI = L->Cities[City];
		D.City = City;
		D.Owner = CityGovernor(Ctx, City);
		D.C = CI.Center();
		D.R = CI.Radius() + 1000.0;
		D.H = FMath::Max((WorldHeight - CI.City.Ground) * (double)VoxelSize + 1000.0, D.R * 0.5);   // sopra il palazzo piu' alto che ci puo' stare
		return D;
	}

	const TArray<FDome>& Domes(const UObject* Ctx)
	{
		static TArray<FDome> All;
		static uint64 Frame = 0;
		static TWeakObjectPtr<const UWorld> Of;
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (Frame == GFrameCounter && Of.Get() == W) { return All; }
		Frame = GFrameCounter;
		Of = W;
		All.Reset();
		const FLayout* L = EyeConquest::Get(Ctx);
		for (int32 c = 0; L && c < L->Cities.Num(); ++c) { if (CityShield(Ctx, c)) { All.Add(Shape(Ctx, c)); } }
		return All;
	}

	double Depth(const FDome& D, const FVector& P, double Pad)
	{
		const FVector L = P - D.C;
		const double r = L.Size2D() / (D.R + Pad), z = FMath::Max(0.0, L.Z) / (D.H + Pad);
		return r * r * r + z * z * z;
	}

	const FDome* Over(const UObject* Ctx, const FVector& P, int32 Side)
	{
		for (const FDome& D : Domes(Ctx)) { if (D.Owner != Side && Depth(D, P) < 1.0) { return &D; } }
		return nullptr;
	}

	void Paint(UEyeBlockMesh* M, int32 Owner, bool bBroken)
	{
		const int32 St = Owner == 1 || Owner == 2 ? Owner : 0;
		// (costruzioni) i generatori scelti da Simo: torre del fulmine, campana dell'anima, alveare. Il nucleo di prima resta se manca il modello
		if (EyeAssets::CloseBody(*FString::Printf(TEXT("GEN_%c_%s"), TEXT("ROV")[St], bBroken ? TEXT("Rotto") : (St == 0 ? TEXT("Torre") : TEXT("Base"))))) { UEyeGenerator::Mount(M, St, bBroken); return; }
		PaintCore(M, St, bBroken);
		const FLinearColor In[3] = { FLinearColor(0.5f, 0.05f, 0.02f), FLinearColor(0.8f, 0.55f, 0.15f), FLinearColor(0.12f, 0.45f, 0.06f) };
		if (!bBroken) { M->SetShell(EyeAssets::CloseBody(*FString::Printf(TEXT("NUC_%c"), TEXT("ROV")[St])), false, In[St], 1.2f); }
	}

	bool Wall(const UObject* Ctx, const FVector& From, FVector& To, float Radius, int32 Side, bool bFlat, FVector* N)
	{
		if (Side < 0) { return false; }
		// gli scudi delle caserme: solo per i mezzi, i soldati a piedi ci passano
		if (Radius > 200.f && AEyeWar::ShieldWall(Ctx, From, To, Radius, Side, bFlat, N)) { return true; }
		for (const FDome& D : Domes(Ctx))
		{
			if (D.Owner == Side || Depth(D, To, Radius) >= 1.0 || Depth(D, From, Radius) < 0.96) { continue; }   // (chi e' gia' dentro ci resta, e puo' uscire)
			const FVector L = To - D.C;
			const double R = D.R + Radius, H = D.H + Radius;
			FVector Dir = L.GetSafeNormal2D();
			if (Dir.IsNearlyZero()) { Dir = FVector::ForwardVector; }
			if (bFlat)
			{
				const double z = FMath::Clamp(L.Z / H, 0.0, 0.999);
				const double Want = R * FMath::Pow(1.0 - z * z * z, 1.0 / 3.0);
				To = FVector(D.C.X + Dir.X * Want, D.C.Y + Dir.Y * Want, To.Z);
			}
			else
			{
				// verso fuori lungo la salita della funzione: di fianco spinge di lato, da sopra verso l'alto
				const double r = L.Size2D() / R, z = FMath::Max(0.0, L.Z) / H;
				Dir = (Dir * (r * r / R) + FVector(0.0, 0.0, z * z / H)).GetSafeNormal(1e-14, FVector::UpVector);
				double Lo = 0.0, Hi = 200.0;
				while (Hi < 1e6 && Depth(D, To + Dir * Hi, Radius) < 1.0) { Lo = Hi; Hi *= 2.0; }
				for (int32 i = 0; i < 14; ++i) { const double M = (Lo + Hi) * 0.5; if (Depth(D, To + Dir * M, Radius) < 1.0) { Lo = M; } else { Hi = M; } }
				To += Dir * Hi;
			}
			if (N) { *N = Dir; }
			return true;
		}
		return false;
	}

	bool Shot(const UObject* Ctx, const FVector& A, const FVector& B, int32 Side, FVector& Out)
	{
		for (const FDome& D : Domes(Ctx))
		{
			if (D.Owner == Side || Depth(D, A) < 1.0) { continue; }
			// lontano dalla cupola non si guarda neanche
			const double Far = D.R + D.H;
			const FVector Q = FMath::ClosestPointOnSegment(D.C, A, B);
			if (FVector::DistSquared(Q, D.C) > Far * Far) { continue; }
			const FVector Ab = B - A;
			const double Len = Ab.Size(), T0 = FMath::Max(0.0, FVector::Dist(A, Q) - Far), T1 = FMath::Min(Len, FVector::Dist(A, Q) + Far);
			const FVector Dir = Ab / FMath::Max(1.0, Len);
			const double Step = 400.0;
			for (double T = T0; ; T = FMath::Min(T + Step, T1))
			{
				if (Depth(D, A + Dir * T) < 1.0)
				{
					double Lo = FMath::Max(0.0, T - Step), Hi = T;
					for (int32 i = 0; i < 10; ++i) { const double M = (Lo + Hi) * 0.5; if (Depth(D, A + Dir * M) < 1.0) { Hi = M; } else { Lo = M; } }
					Out = A + Dir * Lo;
					return true;
				}
				if (T >= T1) { break; }
			}
		}
		return false;
	}

	bool FromSky(const UObject* Ctx, FVector& At, int32 Side)
	{
		FVector Skin;
		if (!Shot(Ctx, At + FVector(0.f, 0.f, 80000.f), At, Side, Skin)) { return false; }
		At = Skin;
		Touch(Ctx, Skin, nullptr, nullptr);
		return true;
	}

	bool Heavy(const UObject* Ctx, const AActor* Who, FVector& From, int32& Side)
	{
		if (const AEyeVehicle* V = Cast<AEyeVehicle>(Who)) { From = V->GetActorLocation() + FVector(0.f, 0.f, 150.f); Side = V->SideNow(); return true; }
		if (const AEyeSpacePirateShip* S = Cast<AEyeSpacePirateShip>(Who)) { From = S->GetCenter(); Side = S->GetFaction(); return true; }
		if (Who && Who->IsA(AEyeWingShip::StaticClass())) { From = Who->GetActorLocation(); Side = -1; return true; }
		const AEyeSurvivor* P = Cast<AEyeSurvivor>(Who);
		if (!P) { return false; }
		Side = (int32)P->GetFaction();
		if (const AEyeVehicle* V = P->GetDriving()) { From = V->GetActorLocation() + FVector(0.f, 0.f, 150.f); return true; }
		if (const AEyeWingShip* W = AEyeWingShip::PilotedBy(P)) { From = W->GetActorLocation(); return true; }
		if (const AEyeTerraBase* B = AEyeTerraBase::Near(Ctx, P->GetActorLocation()); B && B->IsFlying() && FVector::Dist(B->GetShipCenter(), P->GetActorLocation()) < 6000.f) { From = P->GetActorLocation(); return true; }   // i cannoni di bordo
		return false;
	}

	bool Boom(const UObject* Ctx, FVector& Center, const AActor* Cause)
	{
		bool bIn = false;
		for (const FDome& D : Domes(Ctx)) { bIn |= Depth(D, Center) < 1.0; }
		if (!bIn) { return false; }
		FVector From, Skin;
		int32 Side = -1;
		if (!Heavy(Ctx, Cause, From, Side) || !Shot(Ctx, From, Center, Side, Skin)) { return false; }
		Center = Skin + (From - Skin).GetSafeNormal() * 60.f;
		Touch(Ctx, Skin, Cast<AEyeSurvivor>(Cause), TEXT("I COLPI"));
		return true;
	}

	void Touch(const UObject* Ctx, const FVector& At, const AEyeSurvivor* Who, const TCHAR* What)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		if (!W) { return; }
		static double FxAt = -1.0, SayAt = -100.0;
		const double Now = W->GetTimeSeconds();
		if (Now < FxAt - 1.0) { FxAt = SayAt = -100.0; }   // un'altra partita
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx); FX && Now - FxAt > 0.12)
		{
			FxAt = Now;
			const FLinearColor Hue = AEyeWar::DomeTouched(Ctx, At);   // (costruzioni) la pelle risponde li', col colore della fazione
			FX->Sparks(At, FVector::UpVector, 14, Hue, 1400.f);
			FX->Flash(At, Hue, 9.f, 1800.f, 0.16f);
			if (UEyeSfx* S = UEyeSfx::Get(Ctx)) { S->Play(TEXT("build"), At, 0.5f, 1.7f, 12000.f); }
		}
		if (!Who || !What || Now - SayAt < 5.0 || Who != EyeNet::LocalSurvivor(Ctx)) { return; }
		SayAt = Now;
		const_cast<AEyeSurvivor*>(Who)->ShowMessage(FString::Printf(TEXT("LO SCUDO DELLA CITTA' FERMA %s: A PIEDI SI PASSA, OPPURE ROMPETE IL NUCLEO"), What), 4.f, true);
	}
}

// ----------------------------------------------------------------------
// Il nucleo: la vita e gli operai (chi ospita)
// ----------------------------------------------------------------------
void AEyeWar::DamageCore(FEyeNetConquest& S, int32 City, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !S.Cores.IsValidIndex(City) || Damage <= 0.f || !EyeFrontline::Fights(this, City)) { return; }
	const int32 Own = CityGovernor(this, City);
	uint8& G = S.Cores[City];
	if (G == 0 || BySide == Own) { return; }
	const bool bRepair = G > 100;   // ci stanno lavorando: i colpi rovinano quello che hanno fatto
	float& HP = CoreHPF.FindOrAdd(City, CoreMax * (bRepair ? G - 100 : G) / 100.f);
	HP -= Damage;
	if (HP > 0.f) { const int32 Pc = FMath::CeilToInt(HP / CoreMax * 100.f); G = (uint8)(bRepair ? 100 + FMath::Clamp(Pc, 1, 99) : FMath::Clamp(Pc, 1, 100)); return; }
	G = 0;
	CoreHPF.Remove(City);
	if (bRepair) { return; }
	const FCityInfo& CI = L->Cities[City];
	if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; }); R && R->Left > 0.f)
	{
		R->Left += TakeTime;
		if (R->Attacker < Sides) { R->Score(R->Attacker) += 400; }
	}
	Announce(FString::Printf(TEXT("ROTTO IL NUCLEO DI %s: LO SCUDO DELLA CITTA' E' GIU'! ENTRANO NAVI E MEZZI"), *CI.Name), CI.CoreFeet(), CI.BattleRadius() + 60000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeNucleo: rotto il nucleo di %s dei %s, da %d"), *CI.Name, SideName(Own), BySide);
}

void AEyeWar::CoreTick(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !S.Cores.IsValidIndex(City) || !EyeFrontline::Fights(this, City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	const FVector At = CI.CoreFeet();
	const int32 Own = CityGovernor(this, City);
	int32 Fi[4], Wo[4], Foes = 0, Best = -1;
	H->FightersAndWorkersAt(At, 1700.f, Fi, Wo);
	for (int32 s = 0; s < Sides; ++s) { if (s != Own) { Foes += Fi[s]; if (Best < 0 || Fi[s] > Fi[Best]) { Best = s; } } }
	// i soldati nemici attorno lo prendono a colpi
	const float Push = Foes - Fi[Own] * 0.5f;
	if (Foes > 0 && Push > 0.f) { DamageCore(S, City, FMath::Min(Push, 40.f) * 4.f * Dt, Best); }
	uint8& G = S.Cores[City];
	if (G == 100 || Wo[Own] == 0 || Foes > Fi[Own] + 2 || S.Cut.IsValidIndex(City) && S.Cut[City]) { return; }
	const bool bBroken = G == 0 || G > 100;
	float& HP = CoreHPF.FindOrAdd(City, CoreMax * (G > 100 ? G - 100 : G) / 100.f);
	static const float Fast = FParse::Param(FCommandLine::Get(), TEXT("EyeNucleoTest")) ? 4.f : 1.f;
	HP += CoreMax / 720.f * FMath::Min(Wo[Own], 16) * Fast * Dt;   // novanta secondi in otto
	if (HP < CoreMax)
	{
		const int32 Pc = FMath::FloorToInt(HP / CoreMax * 100.f);
		G = (uint8)(bBroken ? 101 + FMath::Clamp(Pc, 0, 98) : FMath::Clamp(Pc, 1, 99));
		return;
	}
	G = 100;
	CoreHPF.Remove(City);
	if (!bBroken) { return; }
	Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIFATTO IL NUCLEO: LO SCUDO DI %s E' DI NUOVO SU"), SideName(Own), *CI.Name), At, CI.BattleRadius() + 60000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeNucleo: rifatto il nucleo di %s dai %s"), *CI.Name, SideName(Own));
}

// Dove si lavora: al centro della caserma, o al nucleo
int32 AEyeWar::JobCity(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || Point < 0) { return -1; }
	if (Point & CoreBit) { const int32 C = Point & ~CoreBit; return L->Cities.IsValidIndex(C) ? C : -1; }
	return L->Points.IsValidIndex(Point) ? L->Points[Point].City : -1;
}

FVector AEyeWar::JobFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const int32 City = JobCity(Point);
	if (City < 0) { return FVector::ZeroVector; }
	return (Point & CoreBit) ? L->Cities[City].CoreFeet() : L->Points[Point].BarracksFeet();
}

float AEyeWar::JobHalf(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	return Point >= 0 && (Point & CoreBit) ? 480.f : (L && L->Points.IsValidIndex(Point) ? L->Points[Point].Half : 1010.f);
}

FString AEyeWar::JobName(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const int32 City = JobCity(Point);
	if (City < 0) { return FString(); }
	return (Point & CoreBit) ? FString::Printf(TEXT("NUCLEO DI %s"), *L->Cities[City].Name) : L->Points[Point].Name;
}

// ----------------------------------------------------------------------
// Il disegno (tutti i computer): il nucleo vicino, e la cupola della citta' piu' vicina
// ----------------------------------------------------------------------
void AEyeWar::UpdateCores(float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !IsRunning(this)) { return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	FVector View = Me ? Me->GetActorLocation() : FVector::ZeroVector;
	if (PC && PC->PlayerCameraManager) { View = PC->PlayerCameraManager->GetCameraLocation(); }
	CoreScanT -= Dt;
	if (CoreScanT <= 0.f)
	{
		CoreScanT = 0.5f;
		CoreDome = -1;
		float Best = DomeSeeDist;
		for (int32 c = 0; c < L->Cities.Num(); ++c)
		{
			const FCityInfo& CI = L->Cities[c];
			const float D = FVector::Dist2D(CI.Center(), View) - CI.Radius();
			const bool bFront = !EyeFrontline::Fights(this, c);
			if (!bFront && D < Best) { Best = D; CoreDome = c; }
			const bool bNear = !bFront && FVector::Dist2D(CI.CoreFeet(), View) < CoreSeeDist;
			if (bNear || c == CoreDome) { CoreVis.FindOrAdd(c); }
		}
		for (auto It = CoreVis.CreateIterator(); It; ++It)
		{
			const FCityInfo& CI = L->Cities[It.Key()];
			const bool bNear = EyeFrontline::Fights(this, It.Key()) && FVector::Dist2D(CI.CoreFeet(), View) < CoreSeeDist * 1.1f;
			FCoreVis& V = It.Value();
			if (!bNear && V.M) { V.M->DestroyComponent(); V.M = nullptr; V.Mode = -1; }
			if (It.Key() != CoreDome && V.Dome) { V.Dome->DestroyComponent(); V.Dome = nullptr; }
			if (!bNear && It.Key() != CoreDome) { It.RemoveCurrent(); }
		}
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	for (TPair<int32, FCoreVis>& It : CoreVis)
	{
		const FCityInfo& CI = L->Cities[It.Key];
		FCoreVis& V = It.Value;
		const int32 Own = CityGovernor(this, It.Key), HP = CoreHP(this, It.Key), Rep = CoreRepair(this, It.Key);
		const FVector Feet = CI.CoreFeet(), Mid = Feet + FVector(0.f, 0.f, 620.f);
		const int32 Mode = HP > 0 ? 0 : 1;
		if (FVector::Dist2D(Feet, View) < CoreSeeDist && (!V.M || V.Mode != Mode || V.Style != Own))
		{
			const int32 Was = V.Mode;
			if (UEyeGenerator* G = Was == 0 && Mode == 1 ? UEyeGenerator::Of(V.M) : nullptr) { G->Shatter(); }
			if (V.M) { V.M->DestroyComponent(); }
			V.M = EyeBlocks::NewMesh(this, GetRootComponent(), 25.f, true);
			V.M->SetWorldLocationAndRotation(Feet, (Feet - CI.Center()).GetSafeNormal2D().Rotation());   // l'occhio guarda fuori, da dove arriva chi attacca
			EyeCityShield::Paint(V.M, Own, Mode == 1);
			V.M->Rebuild();
			V.Mode = Mode;
			V.Style = Own;
			if (Was == 0 && Mode == 1 && FX)
			{
				for (int32 k = 0; k < 6; ++k) { FX->Fireball(Mid + FMath::VRand() * 350.f, FMath::FRandRange(350.f, 700.f)); }
				FX->Debris(Mid, FLinearColor(0.08f, 0.07f, 0.07f), 60, FVector(0.f, 0.f, 500.f), 1800.f, 45.f);
				FX->LightShards(Mid, 60, SideColor(Own), 2200.f);
				FX->Smoke(Mid, 14, 700.f, FLinearColor(0.06f, 0.055f, 0.05f), 10.f, 160.f);
				AEyeSurvivor::Shake(this, Mid, 1.6f, 14000.f);
				if (Sfx) { Sfx->Play(TEXT("explosion_near"), Mid, 1.f, 0.55f, 30000.f); Sfx->PlayFar(TEXT("explosion_far"), Mid, 1.f, 0.6f, 300000.f); }
			}
			else if (Was == 1 && Mode == 0 && FX) { FX->Flash(Mid, SideColor(Own), 30.f, 4000.f, 1.f); if (Sfx) { Sfx->Play(TEXT("bell"), Mid, 1.f, 0.8f, 30000.f); } }
		}
		if (UEyeGenerator* G = Mode == 0 ? UEyeGenerator::Of(V.M) : nullptr) { G->SetLife(HP * 0.01f); }
		if (V.M && FX)
		{
			V.FxT -= Dt;
			if (V.FxT <= 0.f)
			{
				V.FxT = 0.25f;
				if (Mode == 1) { FX->Smoke(Feet + FVector(0.f, 0.f, 200.f), 1, 260.f, FLinearColor(0.05f, 0.05f, 0.05f), 5.f, 150.f); if (Rep > 0) { FX->Sparks(Feet + FVector(FMath::FRandRange(-350.f, 350.f), FMath::FRandRange(-350.f, 350.f), 200.f + Rep * 6.f), FVector::UpVector, 6, FLinearColor(1.f, 0.7f, 0.3f), 500.f); } }
				else if (HP < 50) { FX->Smoke(Mid, 1, 220.f, FLinearColor(0.07f, 0.07f, 0.07f), 4.f, 140.f); FX->Sparks(Mid + FMath::VRand() * 300.f, FVector::UpVector, 8, SideColor(Own), 900.f); }
			}
		}
		// LA CUPOLA: si alza dal bordo, sfarfalla quando il nucleo e' ferito
		const bool bOn = CityShield(this, It.Key);
		if (It.Key == CoreDome && !V.Dome && (bOn || V.K > 0.01f))
		{
			V.Dome = MakeCityDome(this, EyeCityShield::Shape(this, It.Key));
			V.DomeStyle = Own;
		}
		if (V.K < 0.f) { V.K = bOn ? 1.f : 0.f; }   // la prima volta: gia' com'e'
		if (V.bOn && !bOn && FX && FVector::Dist2D(CI.Center(), View) < 120000.f)
		{
			const EyeCityShield::FDome D = EyeCityShield::Shape(this, It.Key);
			for (int32 k = 0; k < 24; ++k)
			{
				const FVector O = FRotator(0.f, k * 15.f, 0.f).Vector();
				const double Up = 0.15 + 0.2 * (k % 4), Side = FMath::Pow(1.0 - Up * Up * Up, 1.0 / 3.0);
				FX->LightShards(D.C + O * D.R * Side + FVector(0.0, 0.0, D.H * Up), 12, UEyeShieldSkin::Color(V.DomeStyle), 2500.f);
			}
			FX->Flash(D.C + FVector(0.0, 0.0, D.H * 0.8), UEyeShieldSkin::Color(V.DomeStyle), 40.f, 30000.f, 0.6f);
			if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), D.C, 1.f, 1.5f, 200000.f); }
		}
		V.bOn = bOn;
		V.K = FMath::FInterpConstantTo(V.K, bOn ? 1.f : 0.f, Dt, bOn ? 0.35f : 0.8f);
		if (!V.Dome) { continue; }
		UEyeShieldSkin* Skin = UEyeShieldSkin::Of(V.Dome);
		V.DomeStyle = Own;
		if (Skin) { Skin->SetStyle(Own); }
		const bool bSee = V.K > 0.01f;
		if (V.Dome->GetVisibleFlag() != bSee) { V.Dome->SetVisibility(bSee); }
		if (Skin)
		{
			const float Weak = HP > 0 && HP < 40 ? 0.6f + 0.4f * FMath::Sin(Time * 19.f) * FMath::Sin(Time * 6.1f) : 1.f;
			const bool bMine = Me && (int32)Me->GetFaction() == Own;
			Skin->Show(V.K * Weak * (bMine ? 0.5f : 1.f), V.K, bOn);
		}
	}
}

int32 AEyeWar::RayCore(const FVector& Start, const FVector& Dir, float& Best, int32 IgnoreSide) const
{
	int32 Hit = -1;
	for (const TPair<int32, FCoreVis>& It : CoreVis)
	{
		float D = 0.f;
		if (!It.Value.M || It.Value.Mode != 0 || CityGovernor(this, It.Key) == IgnoreSide) { continue; }
		if (It.Value.M->Ray(Start, Dir, Best, D) && D < Best) { Best = D; Hit = It.Key; }
	}
	return Hit;
}

bool AEyeWar::PushCore(FVector& Center, float Radius) const
{
	bool bAny = false;
	for (const TPair<int32, FCoreVis>& It : CoreVis)
	{
		if (It.Value.M && FVector::DistSquared(It.Value.M->GetComponentLocation(), Center) < FMath::Square(1800.f + Radius)) { bAny |= EyeSolid::PushFromBlocks(It.Value.M, Center, Radius); }
	}
	return bAny;
}

/** (costruzioni) Un colpo sulla pelle di uno scudo, citta' o caserma: l'anello si allarga da li'. Ritorna il colore della fazione. */
FLinearColor AEyeWar::DomeTouched(const UObject* Ctx, const FVector& At)
{
	const AEyeWar* W = AEyeWar::Get(Ctx);
	UEyeShieldSkin* Best = nullptr;
	double Gap = 1500.0;
	auto Look = [&](const USceneComponent* D, double R, double H)
	{
		UEyeShieldSkin* K = D && D->GetVisibleFlag() ? UEyeShieldSkin::Of(D) : nullptr;
		if (!K) { return; }
		const FVector L = At - D->GetComponentLocation();
		const double G = FMath::Abs(FMath::Pow(FMath::Pow(L.Size2D() / R, 3.0) + FMath::Pow(FMath::Max(0.0, L.Z) / H, 3.0), 1.0 / 3.0) - 1.0) * R;
		if (G < Gap) { Gap = G; Best = K; }
	};
	if (W)
	{
		for (const TPair<int32, FCoreVis>& It : W->CoreVis) { if (It.Value.Dome) { const EyeCityShield::FDome D = EyeCityShield::Shape(W, It.Key); Look(It.Value.Dome, D.R, D.H); } }
		for (const TPair<int32, FBarracksVis>& It : W->BarracksVis) { if (It.Value.Dome) { const FBoxSphereBounds B = It.Value.Dome->Bounds; Look(It.Value.Dome, B.BoxExtent.X, B.BoxExtent.Z * 2.0); } }
	}
	if (Best) { Best->Hit(At); return UEyeShieldSkin::Color(Best->GetStyle()); }
	return ShieldBlue;
}

void AEyeWar::ChipCore(int32 City, float Damage, const FVector& At)
{
	if (FCoreVis* V = CoreVis.Find(City); V && V->M && V->Mode == 0)
	{
		if (UEyeGenerator* G = UEyeGenerator::Of(V->M)) { G->Spark(At, Damage); }
		else { V->M->Blast(At, Damage > 60.f ? 60.f : 26.f, true); }
	}
}

/** Le esplosioni: i cubetti saltano qui, il danno lo conta chi ospita. */
void AEyeWar::BlastCores(const FVector& Center, float Radius)
{
	for (TPair<int32, FCoreVis>& It : CoreVis)
	{
		if (It.Value.M && It.Value.Mode == 0 && FVector::DistSquared(It.Value.M->GetComponentLocation() + FVector(0.f, 0.f, 500.f), Center) < FMath::Square(Radius + 900.f))
		{
			if (UEyeGenerator* G = UEyeGenerator::Of(It.Value.M)) { G->Spark(Center, FMath::Min(Radius, 180.f)); }
			else { It.Value.M->Blast(Center, Radius * 0.55f, true); }
		}
	}
}
