// EYE IN THE SKY - (Claude di Manu) IL NUCLEO E LO SCUDO DELLA CITTA': le regole in Terra/EyeCityShield.h.
#include "Terra/EyeCityShield.h"
#include "Terra/EyeBuildSite.h"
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
#include "Terra/EyeSkyWar.h"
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
		const double Unit = (S.R + S.H) / 45.0;   // (gli esagoni vengono da una quindicina di metri)
		for (int32 v = 0; v <= Nv; ++v) for (int32 u = 0; u <= Nu; ++u)
		{
			const double A = u * 2.0 * PI / Nu, B = v * HALF_PI / Nv;
			// (r/R)^3 + (z/H)^3 = 1, e sotto il primo giro un orlo dentro il terreno (le valli attorno alla citta')
			const double Zk = FMath::Pow(FMath::Sin(B), 2.0 / 3.0), Rk = FMath::Pow(FMath::Max(0.0, 1.0 - Zk * Zk * Zk), 1.0 / 3.0);
			const FVector P(FMath::Cos(A) * Rk * S.R, FMath::Sin(A) * Rk * S.R, v == 0 ? -3000.0 : Zk * S.H);
			V.Add(P);
			N.Add(FVector(FMath::Cos(A) * Rk * Rk / S.R, FMath::Sin(A) * Rk * Rk / S.R, Zk * Zk / S.H).GetSafeNormal(1e-12, FVector::UpVector));
			UV.Add(FVector2D::ZeroVector);
			C.Add(FLinearColor(v / (float)Nv, 1.f, 1.f));   // (il materiale legge qui l'altezza, 0..1)
		}
		// gli esagoni si contano dalla cima lungo la pelle: tutti uguali (prima giravano attorno, e in alto si stiravano a raggiera)
		for (int32 u = 0; u <= Nu; ++u)
		{
			double Arc = 0.0;
			for (int32 v = Nv; v >= 0; --v)
			{
				const int32 I = u + v * (Nu + 1);
				if (v < Nv) { Arc += (V[I] - V[I + Nu + 1]).Size(); }
				UV[I] = FVector2D(FMath::Cos(u * 2.0 * PI / Nu), FMath::Sin(u * 2.0 * PI / Nu)) * Arc / Unit;
			}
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
		UEyeShieldSkin::Wear(M, S.R, S.H, 2.f, FMath::Clamp(S.R / 6000.0, 1.0, 7.0))->SetStyle(S.Owner);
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
	return G <= 100 && HasCore(Ctx, City) ? G : 0;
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
	return S && S->Cores.IsValidIndex(City) && S->Cores[City] > 0 && S->Cores[City] <= 100 && HasCore(Ctx, City) && !IsCut(Ctx, City);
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
			if (AEyeWar* War = AEyeWar::Get(Ctx)) { War->SkinHit(At); }   // l'onda sulla pelle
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
	if (!L || !L->Cities.IsValidIndex(City) || !S.Cores.IsValidIndex(City) || Damage <= 0.f || !HasCore(this, City)) { return; }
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
	// L'INCURSIONE: rotto il nucleo della capitale, quella fazione ricarica i punti comando a meta' (EyeConquest::Holdings)
	if (City == HomeCity(Own)) { Announce(FString::Printf(TEXT("INCURSIONE! ROTTO IL NUCLEO DELLA CAPITALE DEI %s: PUNTI COMANDO A META' FINCHE' NON E' RIFATTO"), SideName(Own))); }
	// caduto lo scudo entra tutto l'esercito: arriva anche l'incrociatore di chi l'ha rotto
	if (AEyeSkyWar* SW = BySide >= 0 && BySide < 3 ? AEyeSkyWar::Get(this) : nullptr)
	{
		if (SW->CallCruiser(BySide, CI.Center()) && EyeNet::IsNet(this))
		{
			if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_Support(5, CI.Center(), CI.Center(), (uint8)BySide); }
		}
	}
}

void AEyeWar::CoreTick(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !S.Cores.IsValidIndex(City) || !HasCore(this, City)) { return; }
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
	// un nucleo cominciato va avanti da solo (tre minuti); rotto in battaglia o ferito, ci vogliono gli operai
	const bool bGoing = G > 100;
	if (G == 100 || (Wo[Own] == 0 && !bGoing) || Foes > Fi[Own] + 2 || S.Cut.IsValidIndex(City) && S.Cut[City]) { return; }
	if (Wo[Own] > 0) { EyeBuildSite::Working(this, S, City | CoreBit, Own); }   // (costruzioni) c'e' il costruttore della fazione
	const bool bBroken = G == 0 || G > 100;
	float& HP = CoreHPF.FindOrAdd(City, CoreMax * (G > 100 ? G - 100 : G) / 100.f);
	static const float Fast = FParse::Param(FCommandLine::Get(), TEXT("EyeNucleoTest")) ? 4.f : (FParse::Param(FCommandLine::Get(), TEXT("EyeStrategiaTest")) ? 10.f : 1.f);
	const float Hands = FMath::Max(bGoing ? 4.f : 0.f, FMath::Min(Wo[Own], 16) * EyeBuildSite::Pace(S, City | CoreBit));
	HP += CoreMax / 720.f * Hands * Fast * Dt;   // novanta secondi in otto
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
			const bool bCore = HasCore(this, c);   // (regola di Manu) solo le citta' delle fazioni
			if (bCore && D < Best) { Best = D; CoreDome = c; }
			const bool bNear = bCore && FVector::Dist2D(CI.CoreFeet(), View) < CoreSeeDist;
			if (bNear || c == CoreDome) { CoreVis.FindOrAdd(c); }
		}
		for (auto It = CoreVis.CreateIterator(); It; ++It)
		{
			const FCityInfo& CI = L->Cities[It.Key()];
			const bool bNear = HasCore(this, It.Key()) && FVector::Dist2D(CI.CoreFeet(), View) < CoreSeeDist * 1.1f;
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
				V.Crisis = 0.f; V.Beat = 0;   // il resto dello scoppio arriva a tempi (sotto)
				if (Me && EyeNet::IsClient(this)) { Me->ShowMessage(FString::Printf(TEXT("ROTTO IL NUCLEO DI %s: LO SCUDO DELLA CITTA' E' GIU'! ENTRANO NAVI E MEZZI"), *CI.Name), 4.f, true); }
				for (int32 k = 0; k < 6; ++k) { FX->Fireball(Mid + FMath::VRand() * 350.f, FMath::FRandRange(350.f, 700.f)); }
				FX->Debris(Mid, FLinearColor(0.08f, 0.07f, 0.07f), 60, FVector(0.f, 0.f, 500.f), 1800.f, 45.f);
				FX->LightShards(Mid, 60, SideColor(Own), 2200.f);
				FX->Smoke(Mid, 14, 700.f, FLinearColor(0.06f, 0.055f, 0.05f), 10.f, 160.f);
				AEyeSurvivor::Shake(this, Mid, 1.6f, 22000.f);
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
				if (Mode == 0 && HP < 25 && FMath::FRand() < 0.35f) { FX->Fireball(Mid + FMath::VRand() * 260.f, FMath::FRandRange(90.f, 170.f)); }
			}
			// IL NUCLEO FERITO BATTE: sempre piu' in fretta mano a mano che cede. Da vicino si sente e si vede
			if (Mode == 0 && HP < 100)
			{
				V.PulseT -= Dt;
				if (V.PulseT <= 0.f)
				{
					const float Hurt = 1.f - HP / 100.f;
					V.PulseT = FMath::Lerp(1.5f, 0.42f, Hurt);
					FX->Flash(Mid, SideColor(Own), FMath::Lerp(40000.f, 260000.f, Hurt), FMath::Lerp(2200.f, 5200.f, Hurt), 0.3f);
					if (Sfx) { Sfx->Play(TEXT("heartbeat"), Mid, FMath::Lerp(0.5f, 1.f, Hurt), FMath::Lerp(0.6f, 0.95f, Hurt), 7000.f); }
				}
			}
		}
		// LO SCOPPIO DEL NUCLEO A TEMPI: il lampo e l'onda sul terreno, due botti dentro, la colonna di fumo e i cubetti che piovono
		if (V.Crisis >= 0.f && FX)
		{
			static const float When[] = { 0.05f, 0.45f, 0.95f, 1.5f, 2.3f, 3.4f };
			V.Crisis += Dt;
			while (V.Beat < UE_ARRAY_COUNT(When) && V.Crisis >= When[V.Beat]) { CoreBeat(V.Beat++, Mid, Feet, Own); }
			if (V.Beat >= UE_ARRAY_COUNT(When)) { V.Crisis = -1.f; }
		}
		// LA CUPOLA: si alza dal bordo, sfarfalla quando il nucleo e' ferito
		const bool bOn = CityShield(this, It.Key);
		if (It.Key == CoreDome && !V.Dome && (bOn || V.K > 0.01f))
		{
			V.Dome = MakeCityDome(this, EyeCityShield::Shape(this, It.Key));
			V.DomeStyle = Own;
		}
		if (V.K < 0.f) { V.K = bOn ? 1.f : 0.f; }   // la prima volta: gia' com'e'
		// LO SCUDO CADE: va in pezzi un esagono alla volta, dall'alto in giu' (tre secondi), e i pezzi vicini a chi guarda piovono giu'
		if (V.bOn && !bOn && FVector::Dist2D(CI.Center(), View) < 160000.f)
		{
			V.Rompe = 0.001f;
			AEyeSurvivor::Shake(this, CI.Center(), 0.9f, CI.Radius() + 25000.f);
			if (Sfx)
			{
				Sfx->PlayFar(TEXT("explosion_far"), CI.Center(), 1.f, 1.5f, 250000.f);
				Sfx->Play(TEXT("glass_hit"), View, 0.9f, 0.45f, 6000.f);
				Sfx->Play(TEXT("collapse"), View + FVector(0.f, 0.f, 1500.f), 0.6f, 1.5f, 9000.f);
			}
		}
		V.bOn = bOn;
		if (bOn) { V.Rompe = 0.f; }
		if (V.Rompe > 0.f)
		{
			const float Was = V.Rompe;
			V.Rompe += Dt / 3.f;
			V.K = V.Rompe < 1.f ? 1.f : 0.f;
			if (FX && V.Rompe < 1.f && FMath::FloorToInt(Was * 26.f) != FMath::FloorToInt(V.Rompe * 26.f)) { DomeRain(EyeCityShield::Shape(this, It.Key), V.Rompe, View); }
			if (V.Rompe >= 1.f) { V.Rompe = 0.f; }
		}
		else { V.K = FMath::FInterpConstantTo(V.K, bOn ? 1.f : 0.f, Dt, bOn ? 0.35f : 0.8f); }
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
			Skin->Show(V.K * (V.Rompe > 0.f ? 1.f : Weak * (bMine ? 0.5f : 1.f)), V.Rompe > 0.f ? 1.f - V.Rompe : V.K, bOn);
			if (UMaterialInstanceDynamic* M = Skin->Plain()) { M->SetScalarParameterValue(TEXT("Forza"), V.K * (V.Rompe > 0.f ? 0.9f : Weak * (bMine ? 0.22f : 0.5f))); M->SetScalarParameterValue(TEXT("Sale"), V.K); SkinTo(M, V.Dome, V.Rompe); }   // i predoni
		}
	}
}

void AEyeWar::SkinTo(UMaterialInstanceDynamic* M, const UEyeMesh* Dome, float Rompe) const
{
	static const FName Slot[3] = { TEXT("Urto0"), TEXT("Urto1"), TEXT("Urto2") };
	M->SetScalarParameterValue(TEXT("Rompe"), Rompe);
	const FVector C0 = Dome->Bounds.Origin;   // (per il materiale "il centro dell'oggetto" e' quello dei bordi)
	for (int32 k = 0; k < 3; ++k)
	{
		const FVector Rel = SkinHits[k].At - C0;
		M->SetVectorParameterValue(Slot[k], FLinearColor(Rel.X, Rel.Y, Rel.Z, (float)FMath::Min(GetWorld()->GetTimeSeconds() - SkinHits[k].T, 100.0)));
	}
}

void AEyeWar::SkinHit(const FVector& At)
{
	SkinHits[SkinNext].At = At;
	SkinHits[SkinNext].T = GetWorld()->GetTimeSeconds();
	SkinNext = (SkinNext + 1) % 3;
}

/** I tempi dello scoppio del nucleo (V.Crisis). Solo da vedere: il danno e lo scudo li decide chi ospita. */
void AEyeWar::CoreBeat(int32 Beat, const FVector& Mid, const FVector& Feet, int32 Own)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	const FLinearColor Hot = SideColor(Own);
	if (!FX) { return; }
	auto Ring = [&](int32 Num, float Speed, float Size, float Life, float Up)
	{
		// la polvere che corre a terra tutt'attorno
		for (int32 k = 0; k < Num; ++k)
		{
			const FVector O = FRotator(0.f, k * 360.f / Num + FMath::FRandRange(-5.f, 5.f), 0.f).Vector();
			FEyeParticle P;
			P.Pos = Feet + O * 450.f + FVector(0.f, 0.f, FMath::FRandRange(60.f, 260.f));
			P.Vel = O * Speed * FMath::FRandRange(0.8f, 1.15f) + FVector(0.f, 0.f, Up);
			P.Size = FVector(Size * FMath::FRandRange(0.7f, 1.3f));
			P.Life = Life * FMath::FRandRange(0.8f, 1.2f);
			P.Gravity = -12.f;
			P.Drag = 1.5f;
			P.Color = FLinearColor(0.30f, 0.27f, 0.24f) * FMath::FRandRange(0.6f, 1.1f);
			P.Emissive = 0.42f;
			P.Flags = EyeFX::Haze | EyeFX::Grow;
			FX->Spawn(P, false);
		}
	};
	if (Beat == 0)
	{
		FX->Flash(Mid, FLinearColor(1.f, 0.95f, 0.85f), 900000.f, 16000.f, 0.35f);
		FX->LightShards(Mid, 90, Hot, 3800.f);
		Ring(44, 3600.f, 340.f, 3.2f, 60.f);
	}
	else if (Beat == 1 || Beat == 2)
	{
		// i colpi di dentro: ognuno da una parte
		const FVector At = Mid + FRotator(0.f, Beat * 137.f + Own * 40.f, 0.f).Vector() * 420.f - FVector(0.f, 0.f, 220.f);
		FX->Fireball(At, 620.f);
		FX->Debris(At, FLinearColor(0.10f, 0.09f, 0.085f), 34, FVector(0.f, 0.f, 700.f), 2100.f, 38.f);
		FX->Sparks(At, FVector::UpVector, 60, Hot, 2600.f);
		AEyeSurvivor::Shake(this, At, 0.8f, 9000.f);
		if (Sfx) { Sfx->Play(TEXT("explosion_near"), At, 0.9f, 0.7f + 0.12f * Beat, 24000.f); }
	}
	else if (Beat == 3)
	{
		// la botta grossa: tutto in aria
		for (int32 k = 0; k < 9; ++k) { FX->Fireball(Mid + FMath::VRand() * 420.f + FVector(0.f, 0.f, k * 130.f), FMath::FRandRange(520.f, 980.f)); }
		FX->Flash(Mid, FMath::Lerp(Hot, FLinearColor::White, 0.45f), 1200000.f, 22000.f, 0.7f);
		FX->Debris(Mid, FLinearColor(0.09f, 0.08f, 0.08f), 90, FVector(0.f, 0.f, 1500.f), 2800.f, 60.f);
		FX->Debris(Mid, Hot * 0.6f, 40, FVector(0.f, 0.f, 1800.f), 2400.f, 28.f);
		FX->LightShards(Mid, 120, Hot, 5200.f);
		Ring(60, 5200.f, 480.f, 4.5f, 90.f);
		AEyeSurvivor::Shake(this, Mid, 2.2f, 30000.f);
		if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(this); Me && FVector::Dist(Me->GetActorLocation(), Mid) < 9000.f) { Me->HitStop(0.12f); }
		if (Sfx) { Sfx->Play(TEXT("explosion_near"), Mid, 1.f, 0.42f, 45000.f); Sfx->PlayFar(TEXT("explosion_far"), Mid, 1.f, 0.42f, 400000.f); Sfx->Play(TEXT("collapse"), Mid, 1.f, 0.6f, 30000.f); }
	}
	else
	{
		// la colonna di fumo che resta, con le braci dentro
		FX->Smoke(Mid + FVector(0.f, 0.f, 300.f), 16, 900.f, FLinearColor(0.055f, 0.05f, 0.048f), 14.f, 320.f);
		FX->Sparks(Mid, FVector::UpVector, 40, FLinearColor(1.f, 0.5f, 0.15f), 1500.f);
	}
	// L'ESERCITO ENTRA: il corno e il grido di chi attaccava, da fuori verso il centro
	if (Beat == 5 && Sfx)
	{
		Sfx->PlayFar(TEXT("ship_horn"), Mid, 1.f, 0.62f, 300000.f);
		for (int32 k = 0; k < 5; ++k) { Sfx->Play(TEXT("raider_shout"), Mid + FRotator(0.f, k * 72.f, 0.f).Vector() * 3500.f, 0.8f, FMath::FRandRange(0.75f, 1.1f), 20000.f); }
	}
}

/** I pezzi dello scudo che cadono: quelli vicini a chi guarda, all'altezza dove la cupola si sta rompendo adesso. */
void AEyeWar::DomeRain(const EyeCityShield::FDome& D, float Rompe, const FVector& View)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if (!FX) { return; }
	const FLinearColor Hue = UEyeShieldSkin::Color(D.Owner);   // (costruzioni) i pezzi hanno il colore della fazione
	const double Face = FMath::Atan2(View.Y - D.C.Y, View.X - D.C.X);
	for (int32 k = 0; k < 7; ++k)
	{
		const double Up = FMath::Clamp(1.05 - Rompe * 1.1 + FMath::FRandRange(-0.25, 0.25), 0.03, 0.98);
		const double Side = FMath::Pow(1.0 - Up * Up * Up, 1.0 / 3.0), A = Face + FMath::FRandRange(-0.9, 0.9);
		const FVector P = D.C + FVector(FMath::Cos(A) * Side * D.R, FMath::Sin(A) * Side * D.R, Up * D.H);
		FX->LightShards(P, 14, Hue, 1600.f);
		for (int32 j = 0; j < 5; ++j)
		{
			// le schegge larghe, che volteggiano giu'
			FEyeParticle S;
			S.Pos = P + FMath::VRand() * 700.f;
			S.Vel = FMath::VRand() * 500.f;
			S.Size = FVector(FMath::FRandRange(60.f, 170.f), FMath::FRandRange(50.f, 130.f), 6.f);
			S.Rot = FMath::VRand().ToOrientationQuat();
			S.Spin = FMath::VRand() * 4.f;
			S.Life = FMath::FRandRange(2.2f, 4.2f);
			S.Gravity = 620.f;
			S.Drag = 0.35f;
			S.Color = Hue;
			S.Emissive = 5.f;
			S.Flags = EyeFX::Fade;
			FX->Spawn(S, true);
		}
	}
	if (Rompe < 0.5f) { FX->Flash(FVector(View.X, View.Y, D.C.Z + D.H * 0.7), Hue, 200000.f, 20000.f, 0.25f); }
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
