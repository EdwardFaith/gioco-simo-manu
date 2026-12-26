// EYE IN THE SKY - (Claude di Manu) LE CASERME DELLA GUERRA GALATTICA, seconda versione.
//
// Ogni punto di una citta' (il governo, i quartieri, i forti) e' una CASERMA vera, fatta coi blocchi del mondo: il progetto sta in
// Terra/EyeBarracksPlan, il lavoro sui blocchi in Terra/EyeBarracksWorld. Qui c'e' la guerra attorno a lei. Si prendono UNA PER
// VOLTA:
//  - accanto c'e' un GENERATORE: finche' e' acceso c'e' lo SCUDO (una cupola: da fuori non passano ne' i colpi ne' i nemici);
//  - spento il generatore i muri si rompono blocco per blocco, dove li colpisci; quando ne resta meno di un terzo crolla tutto e
//    per terra rimane solo il RETTANGOLO (Terra/EyeBarracksZone.cpp);
//  - in piedi o rasa al suolo, si conquista ENTRANDO nel rettangolo e restandoci (se ci sono dentro anche nemici si ferma);
//  - gli OPERAI di chi la tiene la rifanno blocco per blocco, e riaggiustano generatore e contraerea.
// Chi ospita decide tutto (SyncBases, LiveBarracks, CaptureTick); gli altri ricevono i blocchi e lo stato (FEyeNetConquest).
#include "Terra/EyeWar.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeVehicle.h"
#include "Core/EyeAssets.h"
#include "Core/EyeMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DamageEvents.h"
#include "Terra/EyeSkyWar.h"
#include "Space/EyeSpacePirates.h"
#include "EngineUtils.h"
#include "Terra/EyeTerraBase.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float ShowDist = 32000.f;      // si disegna entro questo dal giocatore
	constexpr float HideDist = 38000.f;

	FEyeNetConquest* BarrState(const UObject* Ctx)
	{
		AEyeNetState* S = AEyeNetState::Get(Ctx);
		return S ? &S->Conquest : nullptr;
	}

	float Rnd01(int32 X, int32 Y, int32 Z, uint32 Seed) { return Hash01(Hash3(X, Y, Z, Seed)); }

	const EyeBase::FSite* SiteOf(const UObject* Ctx, int32 Point)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return nullptr; }
		const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
		return All.IsValidIndex(Point) ? &All[Point] : nullptr;
	}

	/** Chi disegna la caserma: scatole (cm, spazio della caserma: la porta guarda +X, il suolo a Z = 0) in scala. */
	struct FPainter
	{
		UEyeBlockMesh* M = nullptr;
		float S = 1.f;
		void Box(float X, float Y, float Z, float SX, float SY, float SZ, const FLinearColor& C, float Em = 0.f, uint8 Pat = 0) const
		{
			EyeBlocks::FillBox(M, FVector(X, Y, Z) * S, FVector(SX, SY, SZ) * S, C, Em, Pat);
		}
		/** Una sfera schiacciata (ellissoide) piena; bShell: solo la buccia spessa Th. */
		void Blob(float X, float Y, float Z, float RX, float RY, float RZ, const FLinearColor& C, float Em, uint8 Pat, bool bShell = false, float Th = 100.f, bool bUpperOnly = true) const
		{
			const float R = M->Res;
			const int32 X0 = FMath::FloorToInt((X - RX) * S / R), X1 = FMath::CeilToInt((X + RX) * S / R);
			const int32 Y0 = FMath::FloorToInt((Y - RY) * S / R), Y1 = FMath::CeilToInt((Y + RY) * S / R);
			const int32 Z0 = FMath::FloorToInt((bUpperOnly ? FMath::Max(0.f, Z - RZ) : Z - RZ) * S / R), Z1 = FMath::CeilToInt((Z + RZ) * S / R);
			UEyeBlockMesh::FCell Cell;
			Cell.Color = C; Cell.Emissive = Em; Cell.Pattern = Pat;
			for (int32 z = Z0; z < Z1; ++z) for (int32 y = Y0; y < Y1; ++y) for (int32 x = X0; x < X1; ++x)
			{
				const FVector P = (FVector(x, y, z) + 0.5f) * R / S;
				const float D = FMath::Sqrt(FMath::Square((P.X - X) / RX) + FMath::Square((P.Y - Y) / RY) + FMath::Square((P.Z - Z) / RZ));
				if (D > 1.f) { continue; }
				if (bShell && D < 1.f - Th / FMath::Min3(RX, RY, RZ)) { continue; }
				M->Cells.Add(FIntVector(x, y, z), Cell);
			}
		}
	};

	// ------------------------------------------------------------------
	// LE DIFESE. Spunto (solo l'idea) dalle basi di PlanetSide 2: lo SCUDO protegge l'edificio, lo alimenta un GENERATORE fuori dallo
	// scudo. Accanto, la CONTRAEREA spara alle navi.
	// ------------------------------------------------------------------
	constexpr float FlakRange = 45000.f;       // la contraerea spara alle navi entro 450 m
	constexpr float FlakCapRange = 150000.f;   // e agli incrociatori (grandi, alti 400 m) entro 1,5 km dallo scafo
	float FlakMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.25f; }
	float GenMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.35f; }

	FLinearColor FactionMetal(int32 Style)
	{
		return Style == 1 ? FLinearColor(0.82f, 0.78f, 0.7f) : (Style == 2 ? FLinearColor(0.07f, 0.14f, 0.05f) : (Style == 0 ? FLinearColor(0.07f, 0.065f, 0.07f) : FLinearColor(0.3f, 0.2f, 0.12f)));
	}

	/** Il generatore: base, quattro colonne con le bobine, il nucleo che brilla del colore della fazione. Rotto: nero, a pezzi. */
	void PaintGenerator(UEyeBlockMesh* M, int32 Style, bool bBroken)
	{
		FPainter P;
		P.M = M;
		// (Claude di Manu) quello dei predoni e' solo a cubetti: la luce azzurra come gli altri sotto assedio (Terra/EyeSiegeGuide.cpp)
		const FLinearColor Glow = Style == 3 ? FLinearColor(0.12f, 0.6f, 1.f) : SideColor(Style), Metal = FactionMetal(Style), Dark(0.03f, 0.03f, 0.035f);
		const float GE = bBroken ? 0.f : 2.5f;
		P.Box(0, 0, 40, 320, 320, 80, Dark, 0.f, 3);
		P.Box(0, 0, 110, 230, 230, 60, Metal, 0.f, 3);
		for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f })
		{
			P.Box(Sx * 85, Sy * 85, 270, 50, 50, 260, Metal, 0.f, 3);
			P.Box(Sx * 85, Sy * 85, 200, 75, 75, 30, Glow, GE, 0);
			P.Box(Sx * 85, Sy * 85, 340, 75, 75, 30, Glow, GE, 0);
		}
		if (!bBroken) { P.Blob(0, 0, 290, 70, 70, 95, Glow, 7.f, 0, false, 0.f, false); }
		P.Box(0, 0, 425, 250, 250, 40, Metal, 0.f, 3);
		P.Box(0, 0, 475, 70, 70, 60, Glow, bBroken ? 0.f : 5.f, 0);
		// le strisce di pericolo alla base (si vede da lontano che e' un bersaglio)
		for (int32 k = -2; k <= 2; ++k) { P.Box(k * 60, -165, 40, 30, 12, 70, FLinearColor(1.f, 0.7f, 0.05f), 0.6f, 0); P.Box(k * 60, 165, 40, 30, 12, 70, FLinearColor(1.f, 0.7f, 0.05f), 0.6f, 0); }
		if (bBroken)
		{
			TArray<FIntVector> Gone;
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z > 6 && Rnd01(It.Key.X, It.Key.Y, It.Key.Z, 77u) > 0.25f) { Gone.Add(It.Key); } }
			for (const FIntVector& K : Gone) { M->Cells.Remove(K); }
			M->Scorch(0.6f);
		}
	}

	/** La contraerea: la base fissa, la torretta coi due cannoni lunghi verso +X (la mesh intera gira verso il bersaglio). */
	void PaintFlak(UEyeBlockMesh* M, int32 Style)
	{
		FPainter P;
		P.M = M;
		const FLinearColor Glow = SideColor(Style), Metal = FactionMetal(Style), Dark(0.035f, 0.035f, 0.04f);
		P.Box(0, 0, 40, 380, 380, 80, Dark, 0.f, 3);
		P.Box(0, 0, 150, 170, 170, 140, Metal, 0.f, 3);
		P.Box(0, 0, 290, 280, 240, 150, Metal, 0.f, 3);
		P.Box(0, 0, 370, 290, 250, 20, Glow, 1.5f, 0);
		for (const float Sy : { -1.f, 1.f })
		{
			P.Box(260, Sy * 65, 300, 380, 45, 45, Dark, 0.f, 3);
			P.Box(460, Sy * 65, 300, 40, 55, 55, Glow, 3.f, 0);
		}
		P.Box(-120, 0, 330, 60, 160, 90, Dark, 0.f, 3);   // il radar dietro
	}

	/** (Claude di Manu) La contraerea distrutta: la torretta sventrata, i cannoni spezzati, nera di fumo. */
	void BreakFlak(UEyeBlockMesh* M)
	{
		TArray<FIntVector> Gone;
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { if (It.Key.Z > 4 && Rnd01(It.Key.X, It.Key.Y, It.Key.Z, 91u) > (It.Key.X > 8 ? 0.1f : 0.35f)) { Gone.Add(It.Key); } }
		for (const FIntVector& K : Gone) { M->Cells.Remove(K); }
		for (TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { It.Value.Emissive = 0.f; }
		M->Scorch(0.7f);
	}


	// ------------------------------------------------------------------
	// LO SCUDO: una cupola liscia a pianta quadrata con gli angoli tondi. Dentro (< 1) o fuori (> 1), nello spazio della caserma.
	// ------------------------------------------------------------------
	constexpr double DomeN = 5.0, DomeM = 3.0;
	double DomeAt(const FVector& L, const FVector2D& Sz)
	{
		const double Flat = FMath::Pow(FMath::Pow(FMath::Abs(L.X) / Sz.X, DomeN) + FMath::Pow(FMath::Abs(L.Y) / Sz.X, DomeN), DomeM / DomeN);
		return Flat + FMath::Pow(FMath::Max(0.0, L.Z) / Sz.Y, DomeM);
	}

	UEyeMesh* MakeDome(AActor* Owner, int32 Size)
	{
		const FVector2D Sz = EyeBase::ShieldOf(Size);
		constexpr int32 Nu = 96, Nv = 26;
		TArray<FVector> V, N;
		TArray<FVector2D> UV;
		TArray<FLinearColor> C;
		TArray<int32> T;
		const double Around = 8.0 * Sz.X / 100.0;   // metri attorno (circa)
		for (int32 v = 0; v <= Nv; ++v) for (int32 u = 0; u <= Nu; ++u)
		{
			const double A = u * 2.0 * PI / Nu, B = v * HALF_PI / Nv;
			const double Zk = FMath::Pow(FMath::Sin(B), 2.0 / DomeM), Rk = FMath::Pow(FMath::Max(0.0, 1.0 - FMath::Pow(Zk, DomeM)), 1.0 / DomeM);
			const double Rad = Rk / FMath::Pow(FMath::Pow(FMath::Abs(FMath::Cos(A)), DomeN) + FMath::Pow(FMath::Abs(FMath::Sin(A)), DomeN), 1.0 / DomeN);
			const FVector P(FMath::Cos(A) * Rad * Sz.X, FMath::Sin(A) * Rad * Sz.X, Zk * Sz.Y);
			// la normale: la salita della funzione
			const double E = 2.0;
			FVector G(DomeAt(P + FVector(E, 0, 0), Sz) - DomeAt(P - FVector(E, 0, 0), Sz), DomeAt(P + FVector(0, E, 0), Sz) - DomeAt(P - FVector(0, E, 0), Sz), DomeAt(P + FVector(0, 0, E), Sz) - DomeAt(P - FVector(0, 0, E), Sz));
			V.Add(P);
			N.Add(G.GetSafeNormal(1e-12, FVector::UpVector));
			UV.Add(FVector2D(u * Around / Nu, v * (Sz.Y / 100.0 + Sz.X / 100.0) / Nv));
			C.Add(FLinearColor::White);
		}
		for (int32 v = 0; v < Nv; ++v) for (int32 u = 0; u < Nu; ++u)
		{
			const int32 I = u + v * (Nu + 1);
			T.Append({ I, I + 1, I + Nu + 1, I + 1, I + Nu + 2, I + Nu + 1 });
		}
		UEyeMesh* M = NewObject<UEyeMesh>(Owner);
		M->SetupAttachment(Owner->GetRootComponent());
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		M->SetVisibleInRayTracing(false);
		M->RegisterComponent();
		M->CreateMeshSection_LinearColor(0, V, T, N, UV, C);
		M->SetMaterial(0, UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Scudo")), Owner));
		return M;
	}
}

FVector AEyeWar::GeneratorFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!L || !Si || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	const FPoint& Pt = L->Points[Point];
	return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).RotateVector(FVector(-150.f, EyeBase::SideOf(Si->Size), 0.f));
}

FVector AEyeWar::FlakFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!L || !Si || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	const FPoint& Pt = L->Points[Point];
	return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).RotateVector(FVector(-150.f, -EyeBase::SideOf(Si->Size), 0.f));
}

// ----------------------------------------------------------------------
// Chi ospita: crollo, generatore, contraerea
// ----------------------------------------------------------------------
void AEyeWar::RazeBarracks(FEyeNetConquest& S, int32 Point, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0) { return; }
	const FPoint& Pt = L->Points[Point];
	const int32 Own = S.Owners[Point];
	S.Barracks[Point] = 0;
	if (S.Generators.IsValidIndex(Point)) { S.Generators[Point] = 0; }
	GenHPF.Remove(Point);
	if (FEyeNetFront* F = FrontFor(S, Point, false)) { F->Build = 0; F->Builder = -1; }
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
	{
		W->CrumbleBase(Point);
		W->SetBase(Point, Own, true);
	}
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 200; }
	}
	// chi la teneva perde un po' di truppe (erano dentro)
	const int32 GI = Pt.City * Sides + Own;
	if (S.Garrison.IsValidIndex(GI)) { S.Garrison[GI] = (uint16)FMath::Max(0, (int32)S.Garrison[GI] - 12); }
	Announce(FString::Printf(TEXT("LA CASERMA %s DEI %s E' RASA AL SUOLO: RESTA IL RETTANGOLO DA CONQUISTARE"), *Pt.Name, SideName(Own)), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: rasa al suolo la caserma %s (punto %d) dei %s, da %d"), *Pt.Name, Point, SideName(Own), BySide);
}

void AEyeWar::DamageGenerator(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Generators.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	const int32 Own = S.Owners[Point];
	if (BySide == Own || EyeConquest::IsGeneratorLocked(this, Point)) { return; }
	uint8& G = S.Generators[Point];
	if (G == 0) { return; }
	const FPoint& Pt = L->Points[Point];
	Damage *= 1.f - 0.2f * EyeConquest::WallsOf(this, Pt.City);   // le mura
	const float Max = GenMax(Pt);
	if (G > 100)
	{
		// spento e in riparazione: i colpi rovinano il lavoro degli operai
		float& Pr = GenHPF.FindOrAdd(Point, (float)(G - 100));
		Pr -= Damage / Max * 100.f;
		if (Pr <= 0.f) { G = 0; GenHPF.Remove(Point); }
		else { G = (uint8)(101 + FMath::Min(98, FMath::FloorToInt(Pr))); }
		return;
	}
	float& HP = GenHPF.FindOrAdd(Point, Max * G / 100.f);
	HP -= Damage;
	if (HP > 0.f)
	{
		G = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
		return;
	}
	// SPENTO: lo scudo cade, la caserma ora si puo' rompere
	G = 0;
	GenHPF.Remove(Point);
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 100; }
	}
	Announce(FString::Printf(TEXT("SALTATO IL GENERATORE DELLA CASERMA %s DEI %s: LO SCUDO E' GIU'!"), *Pt.Name, SideName(Own)), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: generatore spento alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
}

// (Claude di Manu) LA CONTRAEREA: si rompe da sola (colpi, razzi, esplosioni, i soldati attorno); la rifanno gli operai
void AEyeWar::InitFlaks(FEyeNetConquest& S) const
{
	const FLayout* L = EyeConquest::Get(this);
	S.Flaks.Init(100, S.Owners.Num());
	if (!L || L->Points.Num() != S.Owners.Num()) { return; }
	for (int32 p = 0; p < S.Flaks.Num(); ++p) { if (!EyeConquest::HasFlak(*L, p)) { S.Flaks[p] = 0; } }
}

void AEyeWar::DamageFlak(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Flaks.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	const int32 Own = S.Owners[Point];
	if (BySide == Own || S.Flaks[Point] == 0) { return; }
	const FPoint& Pt = L->Points[Point];
	const float Max = FlakMax(Pt);
	float& HP = FlakHPF.FindOrAdd(Point, Max * S.Flaks[Point] / 100.f);
	HP -= Damage;
	if (HP > 0.f)
	{
		S.Flaks[Point] = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
		return;
	}
	S.Flaks[Point] = 0;
	FlakHPF.Remove(Point);
	if (BySide >= 0 && BySide < Sides)
	{
		if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f) { R->Score(BySide) += 120; }
	}
	const int32 Left = EyeConquest::FlakAgainst(this, Pt.City, BySide >= 0 && BySide < 3 ? BySide : (Own == 0 ? 1 : 0));
	Announce(FString::Printf(TEXT("DISTRUTTA LA CONTRAEREA %s DEI %s! (NE RESTANO %d IN CITTA')"), *Pt.Name, SideName(Own), Left), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f);
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: contraerea distrutta alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
}

void AEyeWar::Deliver(int32 Point, int32 Side)
{
	FEyeNetConquest* S = BarrState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || !S->Owners.IsValidIndex(Point) || S->Owners[Point] != Side) { return; }
	const int32 GI = L->Points[Point].City * Sides + Side;
	if (S->Garrison.IsValidIndex(GI) && S->Garrison[GI] < 600) { S->Garrison[GI] += 4; }
}

void AEyeWar::ServerBarracksHit(int32 Point, float Damage, int32 BySide)
{
	FEyeNetConquest* S = BarrState(this);
	if (!S || !S->Owners.Num()) { return; }
	if (Point & FlakBit) { DamageFlak(*S, Point & ~FlakBit, FMath::Min(Damage, 600.f), BySide); }
	else if (Point & GenBit) { DamageGenerator(*S, Point & ~GenBit, FMath::Min(Damage, 600.f), BySide); }
	// (senza segno e' lo scudo: non si fa niente. I muri sono blocchi del mondo: AEyeVoxelWorld)
}

void AEyeWar::ServerBarracksBlast(const FVector& Center, float Radius, float Damage)
{
	FEyeNetConquest* S = BarrState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || S->Owners.Num() != L->Points.Num() || Damage <= 0.f) { return; }
	const int32 City = EyeConquest::CityAt(this, Center, 20000.f);
	if (City < 0) { return; }
	const FCityInfo& CI = L->Cities[City];
	const float Reach = Radius * 2.f + 100.f;
	// i muri li scava l'esplosione da sola; qui i generatori e le contraeree (fuori dallo scudo, da prendere vicino)
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const float Dg = FMath::Max(0.f, FVector::Dist(Center, GeneratorFeet(p) + FVector(0.f, 0.f, 250.f)) - 200.f);
		if (Dg <= Reach) { DamageGenerator(*S, p, Damage * 2.f * (1.f - Dg / Reach), -1); }
		const float Df = FMath::Max(0.f, FVector::Dist(Center, FlakFeet(p) + FVector(0.f, 0.f, 250.f)) - 250.f);
		if (Df <= Reach) { DamageFlak(*S, p, Damage * 2.f * (1.f - Df / Reach), -1); }
	}
}

// ----------------------------------------------------------------------
// Chi ospita, una volta al secondo: i blocchi e la guerra dicono la stessa cosa
// ----------------------------------------------------------------------
void AEyeWar::SyncBases(FEyeNetConquest& S)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!W || !L || S.Barracks.Num() != L->Points.Num()) { return; }
	const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
	if (All.Num() != L->Points.Num()) { return; }
	TArray<AEyeSurvivor*> Who;
	EyeNet::Survivors(this, Who);
	// quanto resta in piedi di quelle toccate
	TArray<int32> Touched = W->BaseTouched.Array();
	W->BaseTouched.Reset();
	for (int32 p : Touched)
	{
		if (!S.Barracks.IsValidIndex(p) || S.Barracks[p] == 0) { continue; }
		const EyeBase::FState St = EyeBase::StateOf(All[p], p);
		const float M = St.bRazed ? -1.f : W->MeasureBase(p, St.Style);
		if (M < 0.f) { continue; }
		if (M <= RuinAt) { RazeBarracks(S, p, -1); continue; }
		S.Barracks[p] = (uint8)FMath::Clamp(FMath::CeilToInt((M - RuinAt) / (1.f - RuinAt) * 100.f), 1, 100);
	}
	for (int32 p = 0; p < All.Num(); ++p)
	{
		const EyeBase::FState St = EyeBase::StateOf(All[p], p);
		const bool bRazed = S.Barracks[p] == 0;
		const int32 Own = FMath::Clamp((int32)S.Owners[p], 0, 3);
		if (bRazed != St.bRazed) { W->SetBase(p, Own, bRazed); continue; }
		if (St.Style == Own) { continue; }
		// ha cambiato padrone: l'edificio resta com'e' finche' c'e' qualcuno a guardarlo, poi la rifanno nel loro stile
		bool bNear = false;
		for (const AEyeSurvivor* P : Who) { bNear |= P && FVector::Dist2D(P->GetActorLocation(), L->Points[p].BarracksFeet()) < HideDist; }
		if (!bNear || bRazed) { W->SetBase(p, Own, bRazed); }
	}
}

/** Quello che gli operai fanno al secondo: una caserma intera in 110 secondi se sono in otto. */
void AEyeWar::BuildTick(FEyeNetConquest& S, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !H || !W || S.Barracks.Num() != L->Points.Num()) { return; }
	const TArray<EyeBase::FSite>& All = EyeBase::Sites(W->GetGen());
	TArray<AEyeSurvivor*> Who;
	EyeNet::Survivors(this, Who);
	W->BuildKeepOut.Reset();
	for (const AEyeSurvivor* P : Who) { if (P) { W->BuildKeepOut.Add(P->GetActorLocation() - FVector(0.f, 0.f, P->GetSimpleCollisionHalfHeight())); } }
	static const float Fast = FParse::Param(FCommandLine::Get(), TEXT("EyeCasermaTest")) ? 6.f : (FParse::Param(FCommandLine::Get(), TEXT("EyeCantiereTest")) ? 2.f : 1.f);
	for (int32 City : Live)
	{
		const FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (!All.IsValidIndex(p) || (S.Barracks[p] >= 100 && S.Generators[p] == 100 && S.Flaks[p] >= 100)) { continue; }
			const FPoint& Pt = L->Points[p];
			const int32 Own = FMath::Clamp((int32)S.Owners[p], 0, 3);
			int32 Fi[4], Wo[4];
			H->FightersAndWorkersAt(Pt.BarracksFeet(), Pt.Half + 1300.f, Fi, Wo);
			FEyeNetFront* F = FrontFor(S, p, Wo[Own] > 0);
			if (!F) { continue; }
			if (Wo[Own] == 0) { F->Builder = -1; continue; }
			// li ferma solo chi entra nel rettangolo (non chi passa per la strada accanto)
			int32 Foes = 0, In[4];
			H->CountInRect(Pt.BarracksFeet(), Pt.Half + 300.f, In);
			for (int32 s = 0; s < Sides; ++s) { if (s != Own) { Foes += In[s]; } }
			F->Builder = (int8)Own;
			if (Foes > Fi[Own] + 2) { continue; }   // i nemici lo fermano, ma se i tuoi soldati attorno sono di piu' si lavora
			const float Men = FMath::Min(Wo[Own], 16) * Fast;
			// 1) i muri
			if (S.Barracks[p] < 100)
			{
				const EyeBase::FState St = EyeBase::StateOf(All[p], p);
				const int32 Style = St.bRazed ? Own : St.Style;
				const EyeBase::FPlan& P = EyeBase::Plan(Style, All[p].Size);
				float& Do = BuildLeft.FindOrAdd(p);
				Do += P.Solid.Num() / 880.f * Men * Dt;
				const int32 Num = FMath::FloorToInt(Do);
				if (Num <= 0) { continue; }
				Do -= Num;
				FVector At = FVector::ZeroVector;
				const int32 Left = W->BuildBase(p, Style, Num, &At);
				if (Left < 0) { continue; }
				const float Up = 1.f - FMath::Max(0, Left - Num) / (float)FMath::Max(1, P.Solid.Num());
				F->Build = (uint8)FMath::Clamp(FMath::FloorToInt(Up * 100.f), 0, 99);
				if (Left > Num) { continue; }
				// FINITA
				const bool bWas = S.Barracks[p] == 0;
				S.Barracks[p] = 100;
				F->Build = 0;
				BuildLeft.Remove(p);
				W->SetBase(p, Style, false);
				if (!bWas) { continue; }
				S.Generators[p] = 100;
				GenHPF.Remove(p);
				if (S.Flaks.IsValidIndex(p) && EyeConquest::HasFlak(*L, p)) { S.Flaks[p] = 100; FlakHPF.Remove(p); }
				if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; }); R && R->Left > 0.f) { R->Score(Own) += 300; }
				const int32 GI = City * Sides + Own;
				if (S.Garrison.IsValidIndex(GI)) { S.Garrison[GI] = (uint16)FMath::Min(65000, (int32)S.Garrison[GI] + 24); }
				Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIFATTO LA CASERMA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
				UE_LOG(LogTemp, Display, TEXT("EyeBarracks: ricostruita la caserma %s (punto %d) dai %s"), *Pt.Name, p, SideName(Own));
				continue;
			}
			// 2) il generatore (un minuto in quattro)
			if (S.Generators[p] != 100)
			{
				uint8& G = S.Generators[p];
				if (G == 0 || G > 100)
				{
					float& Pr = GenHPF.FindOrAdd(p, G > 100 ? (float)(G - 100) : 0.f);
					Pr += 0.42f * Men * Dt;
					if (Pr >= 100.f)
					{
						G = 100;
						GenHPF.Remove(p);
						Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIACCESO LO SCUDO DELLA CASERMA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
					}
					else { G = (uint8)(101 + FMath::Min(98, FMath::FloorToInt(Pr))); }
				}
				else
				{
					const float Max = GenMax(Pt);
					float& HP = GenHPF.FindOrAdd(p, Max * G / 100.f);
					HP = FMath::Min(Max, HP + Max * 0.0084f * Men * Dt);
					G = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
					if (G >= 100) { GenHPF.Remove(p); }
				}
				continue;
			}
			// 3) la contraerea
			if (S.Flaks.IsValidIndex(p) && S.Flaks[p] < 100 && EyeConquest::HasFlak(*L, p))
			{
				const float Max = FlakMax(Pt);
				float& HP = FlakHPF.FindOrAdd(p, Max * S.Flaks[p] / 100.f);
				HP = FMath::Min(Max, HP + Max * 0.006f * Men * Dt);
				const uint8 Was = S.Flaks[p];
				S.Flaks[p] = (uint8)FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100);
				if (S.Flaks[p] >= 100) { FlakHPF.Remove(p); }
				if (Was == 0) { Announce(FString::Printf(TEXT("GLI OPERAI DEI %s RIMETTONO IN PIEDI LA CONTRAEREA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f); }
			}
		}
	}
}

/** Una caserma passa di mano: in piedi o rasa al suolo, resta com'e'. */
void AEyeWar::CapturePoint(FEyeNetConquest& S, int32 Point, int32 Side)
{
	const FLayout* L = EyeConquest::Get(this);
	const FPoint& Pt = L->Points[Point];
	SetPointOwner(S, Point, Side);
	const FCityInfo& CI = L->Cities[Pt.City];
	if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([&Pt](const FEyeNetCityRound& X) { return X.City == Pt.City; }); R && R->Left > 0.f)
	{
		R->Score(Side) += 250;
		if (R->Attacker == Side) { R->Left += TakeTime; }
	}
	// i rinforzi di chi avanza escono dalla caserma appena presa
	if (Side < 3 && S.Reserve.IsValidIndex(Side))
	{
		const int32 Men = FMath::Min(24, S.Reserve[Side]);
		S.Reserve[Side] -= Men;
		uint16& G = S.Garrison[Pt.City * Sides + Side];
		G = (uint16)FMath::Min(65000, (int32)G + Men);
	}
	Announce(FString::Printf(TEXT("I %s HANNO CONQUISTATO %s"), SideName(Side), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
}

void AEyeWar::LiveBarracks(FEyeNetConquest& S, int32 City, float Dt)
{
	const FLayout* L = EyeConquest::Get(this);
	AEyeHorde* H = AEyeHorde::Get(this);
	if (!L || !H || !L->Cities.IsValidIndex(City) || S.Barracks.Num() != L->Points.Num()) { return; }
	const FCityInfo& CI = L->Cities[City];
	TArray<AEyeSurvivor*> Who;
	EyeNet::Survivors(this, Who);
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		const int32 Own = S.Owners[p];
		const bool bShield = EyeConquest::IsShielded(this, p);
		if (bShield || (S.Flaks.IsValidIndex(p) && S.Flaks[p] > 0))
		{
			// i soldati nemici attorno: prima spengono il generatore, intanto prendono a colpi la contraerea
			int32 Fi[4], Wo[4], Att = 0, Best = -1;
			H->FightersAndWorkersAt(Pt.BarracksFeet(), Pt.Half + 1500.f, Fi, Wo);
			for (int32 s = 0; s < Sides; ++s) { if (s != Own) { Att += Fi[s]; if (Best < 0 || Fi[s] > Fi[Best]) { Best = s; } } }
			const float Push = Att - Fi[Own] * 0.5f;
			if (Att > 0 && Push > 0.f)
			{
				if (bShield) { DamageGenerator(S, p, FMath::Min(Push, 40.f) * 4.f * Dt, Best); }
				DamageFlak(S, p, FMath::Min(Push, 40.f) * 2.f * Dt, Best);
			}
		}
		// LA CONQUISTA: chi sta dentro il rettangolo (un giocatore vale tre soldati)
		int32 In[4];
		H->CountInRect(Pt.BarracksFeet(), Pt.Half, In);
		for (const AEyeSurvivor* P : Who) { if (P && !P->IsDead() && Pt.Contains(P->GetActorLocation())) { In[FMath::Clamp((int32)P->GetFaction(), 0, 2)] += 3; } }
		int32 A = -1, Second = 0;
		for (int32 s = 0; s < Sides; ++s) { if (s != Own && In[s] > 0 && (A < 0 || In[s] > In[A])) { A = s; } }
		for (int32 s = 0; s < Sides; ++s) { if (s != Own && s != A) { Second = FMath::Max(Second, In[s]); } }
		FEyeNetFront* F = FrontFor(S, p, A >= 0);
		if (!F) { continue; }
		F->Count0 = (uint8)FMath::Min(In[0], 255); F->Count1 = (uint8)FMath::Min(In[1], 255); F->Count2 = (uint8)FMath::Min(In[2], 255); F->Count3 = (uint8)FMath::Min(In[3], 255);
		float& Pr = TakeF.FindOrAdd(p, (float)F->Progress);
		if (A < 0 || bShield || !EyeConquest::CanTake(this, p, A))
		{
			// nessuno (o non si puo' ancora): torna indietro piano
			Pr = FMath::Max(0.f, Pr - 4.f * Dt);
			F->Progress = (uint8)FMath::FloorToInt(Pr);
			if (Pr <= 0.f) { F->Capper = -1; TakeF.Remove(p); }
			continue;
		}
		if (F->Capper != A)
		{
			// un'altra parte: prima si cancella quello che avevano fatto gli altri
			if (F->Capper >= 0 && Pr > 0.f) { Pr = FMath::Max(0.f, Pr - 10.f * Dt); F->Progress = (uint8)FMath::FloorToInt(Pr); continue; }
			F->Capper = (int8)A;
			Pr = 0.f;
		}
		if (In[Own] > 0 || Second >= In[A]) { continue; }   // ci sono dentro anche gli altri: si ferma
		Pr += (3.5f + 0.5f * FMath::Min(In[A], 12)) * Dt;   // un giocatore da solo: 20 secondi
		F->Progress = (uint8)FMath::Clamp(FMath::FloorToInt(Pr), 0, 100);
		if (Pr < 100.f) { continue; }
		TakeF.Remove(p);
		if (p == CI.FirstPoint && !EyeFrontline::On(this)) { TakeCity(S, City, A); }   // il palazzo: cade tutta la citta'
		else { CapturePoint(S, p, A); }
	}
}

int32 AEyeWar::NearestRuin(int32 City, const FVector& At, int32 ForSide) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City)) { return -1; }
	const FCityInfo& CI = L->Cities[City];
	int32 Best = -1;
	float BestD = 1e18f;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const int32 Job = JobAt(p, ForSide);
		if (Job == 0) { continue; }
		// prima i generatori spenti (senza scudo la caserma cade), poi le rovine, poi il resto
		const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), At) * (Job == JobGenerator ? 0.4f : (Job == JobRuin ? 1.f : 6.f));
		if (D < BestD) { BestD = D; Best = p; }
	}
	return Best;
}

int32 AEyeWar::JobAt(int32 Point, int32 ForSide) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || PointOwner(this, Point) != ForSide) { return 0; }
	const int32 HP = BarracksHP(this, Point);
	if (HP <= 0) { return JobRuin; }
	if (EyeConquest::GeneratorHP(this, Point) < 60) { return JobGenerator; }
	if (HP < 85) { return JobWalls; }
	if (EyeConquest::HasFlak(*L, Point) && EyeConquest::FlakHP(this, Point) < 60) { return JobFlak; }
	return 0;
}

// ----------------------------------------------------------------------
// I colpi e la solidita' (tutti i computer: le difese disegnate qui; i muri sono blocchi del mondo)
// ----------------------------------------------------------------------
bool AEyeWar::RayBarracks(const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit, int32& OutPoint, int32 IgnoreSide) const
{
	float Best = MaxDist;
	OutPoint = -1;
	for (const TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const FBarracksVis& V = It.Value;
		if (PointOwner(this, It.Key) == IgnoreSide) { continue; }
		float D = 0.f;
		if (V.Gen && V.GenMode == 0 && V.Gen->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | GenBit; }
		if (V.Flak && V.FlakMode == 0 && V.Flak->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | FlakBit; }
		if (V.Pole && V.Pole->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | FlagBit; }
		// lo scudo: ferma i colpi che entrano (non quelli di chi e' dentro)
		if (!V.bShieldOn || !V.Dome) { continue; }
		const EyeBase::FSite* Si = SiteOf(this, It.Key);
		if (!Si) { continue; }
		const FVector2D Sz = EyeBase::ShieldOf(Si->Size);
		const FTransform X = V.Dome->GetComponentTransform();
		const FVector A = X.InverseTransformPosition(Start), Dl = X.InverseTransformVectorNoScale(Dir);
		if (DomeAt(A, Sz) <= 1.0) { continue; }
		const double Far = FMath::Sqrt(2.0) * Sz.X + Sz.Y;
		const double Mid = -FVector::DotProduct(A, Dl);
		if (Mid + Far < 0.0 || Mid - Far > Best || (A + Dl * Mid).SizeSquared() > Far * Far) { continue; }
		for (double T = FMath::Max(0.0, Mid - Far); T < FMath::Min((double)Best, Mid + Far); T += 60.0)
		{
			if (DomeAt(A + Dl * T, Sz) > 1.0) { continue; }
			if ((A + Dl * T).Z < -20.0) { break; }
			double Lo = FMath::Max(0.0, T - 60.0), Hi = T;
			for (int32 k = 0; k < 7; ++k) { const double M = (Lo + Hi) * 0.5; if (DomeAt(A + Dl * M, Sz) > 1.0) { Lo = M; } else { Hi = M; } }
			if (Lo < Best) { Best = Lo; OutPoint = It.Key; }
			break;
		}
	}
	const int32 Prop = RayFurnish(Start, Dir, Best);
	if (Prop >= 0) { OutPoint = Prop | FurnishBit; }
	const int32 Tr = RayTrench(Start, Dir, Best);
	if (Tr >= 0) { OutPoint = Tr | TrenchBit; }
	if (OutPoint < 0) { return false; }
	OutHit = Start + Dir * Best;
	return true;
}

void AEyeWar::HitBarracks(const UObject* Ctx, int32 Point, float Damage, const FVector& At, int32 BySide)
{
	AEyeWar* W = Get(Ctx);
	if (!W) { return; }
	if (Point & TrenchBit) { W->HitTrench(Point & ~TrenchBit, Damage, At); return; }
	if (Point & FlagBit) { W->HitFlag(Point & ~FlagBit, Damage, At); return; }
	if (Point & FurnishBit) { W->HitFurnish(Point & ~FurnishBit, Damage, At); return; }
	const bool bGen = (Point & GenBit) != 0, bFlak = (Point & FlakBit) != 0;
	const int32 P = Point & ~(GenBit | FlakBit);
	AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
	if (!bGen && !bFlak)
	{
		// sullo scudo: il colpo si spegne con un lampo azzurro, e si dice cosa fare
		if (FX)
		{
			FX->Sparks(At, FVector::UpVector, 8, FLinearColor(0.3f, 0.6f, 1.f), 900.f);
			FX->Flash(At, FLinearColor(0.3f, 0.6f, 1.f), 6.f, 500.f, 0.12f);
		}
		if (W->Time - W->ShieldMsgT > 5.f)
		{
			W->ShieldMsgT = W->Time;
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx)) { Me->ShowMessage(EyeConquest::IsGeneratorLocked(Ctx, P) ? TEXT("LO SCUDO DEL PALAZZO: PRIMA CONQUISTATE LE CASERME DELLA CITTA'") : TEXT("SCUDO ACCESO: SPEGNI IL GENERATORE ACCANTO (LA MACCHINA CHE BRILLA)"), 3.5f, true); }
		}
		return;
	}
	if (FBarracksVis* V = W->BarracksVis.Find(P))
	{
		// (Claude di Simo) col modello i cubetti sono nascosti: niente buchi invisibili, schegge e lampo sul pezzo
		const FEyeBarracksLook::EWhat What = bFlak ? FEyeBarracksLook::Flak : FEyeBarracksLook::Generator;
		UEyeBlockMesh* M = bFlak ? V->Flak : V->Gen;
		if (V->Look && V->Look->Has(What)) { V->Look->Spark(What, At, Damage); }
		else if (M) { M->Blast(At, Damage > 60.f ? 35.f : 18.f, true); }
	}
	if (FX) { FX->Sparks(At, FVector::UpVector, 5, FLinearColor(1.f, 0.7f, 0.3f), 700.f); }
	if (EyeNet::IsClient(Ctx))
	{
		if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1000 - (Point * 4 + FMath::Clamp(BySide, 0, 3)), Damage, At, false, 0.f, 0, 100, FVector::ZeroVector); }
		return;
	}
	W->ServerBarracksHit(Point, Damage, BySide);
}

bool AEyeWar::PushBarracks(FVector& Center, float Radius, const UObject* Who) const
{
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(Who);
	bool bAny = P && PushFurnish(Center, Radius);
	if (P) { bAny |= PushTrench(Center, Radius); }
	for (const TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const FBarracksVis& V = It.Value;
		if (!V.Gen || FVector::Dist2D(V.Gen->GetComponentLocation(), Center) > 6000.f + Radius) { continue; }
		bAny |= EyeSolid::PushFromBlocks(V.Gen, Center, Radius);
		if (V.Flak) { bAny |= EyeSolid::PushFromBlocks(V.Flak, Center, Radius); }
		if (V.Pole) { bAny |= EyeSolid::PushFromBlocks(V.Pole, Center, Radius); }
		// lo scudo tiene fuori i giocatori nemici a piedi
		if (!P || !V.bShieldOn || !V.Dome || P->GetFaction() == PointOwner(this, It.Key)) { continue; }
		const EyeBase::FSite* Si = SiteOf(this, It.Key);
		if (!Si) { continue; }
		const FVector2D Sz = EyeBase::ShieldOf(Si->Size) + FVector2D(Radius, Radius);
		const FTransform X = V.Dome->GetComponentTransform();
		FVector L = X.InverseTransformPosition(Center);
		const double D = DomeAt(L, Sz);
		if (D >= 1.0 || L.Z < -300.0) { continue; }
		// fuori dal lato piu' vicino
		const double K = FMath::Pow(FMath::Max(1e-6, 1.0 - FMath::Pow(FMath::Clamp(L.Z / Sz.Y, 0.0, 0.98), DomeM)), 1.0 / DomeM);
		const double Flat = FMath::Pow(FMath::Pow(FMath::Abs(L.X) / Sz.X, DomeN) + FMath::Pow(FMath::Abs(L.Y) / Sz.X, DomeN), 1.0 / DomeN);
		if (Flat < 0.02) { L.X = Sz.X; }
		else { L.X *= K / Flat; L.Y *= K / Flat; }
		Center = X.TransformPosition(L);
		bAny = true;
	}
	return bAny;
}

int32 AEyeWar::DebugNearestBarracks(const FVector& P, bool bStanding) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L) { return -1; }
	int32 Best = -1;
	float BestD = 1e18f;
	for (int32 p = 0; p < L->Points.Num(); ++p)
	{
		if (bStanding && BarracksHP(this, p) <= 0) { continue; }
		const float D = FVector::DistSquared(L->Points[p].BarracksFeet(), P);
		if (D < BestD) { BestD = D; Best = p; }
	}
	return Best;
}

// ----------------------------------------------------------------------
// Il disegno (tutti i computer)
// ----------------------------------------------------------------------
void AEyeWar::HideBase(FBarracksVis& V)
{
	if (V.Look) { V.Look->Clear(); }
	DropFlag(V, false);
	for (UEyeBlockMesh* M : { V.Gen, V.Flak, V.Rect }) { if (M) { M->DestroyComponent(); } }
	if (V.Dome) { V.Dome->DestroyComponent(); }
	for (UStaticMeshComponent* C : V.Lights) { if (C) { C->DestroyComponent(); } }
}

void AEyeWar::UpdateBarracks(float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || L->Points.Num() == 0) { return; }
	const FVector View = Me ? Me->GetActorLocation() : FVector::ZeroVector;
	// quali caserme si disegnano: quelle vicine (ogni mezzo secondo)
	BarrScanT -= Dt;
	if (BarrScanT <= 0.f && Me)
	{
		BarrScanT = 0.5f;
		for (int32 p = 0; p < L->Points.Num(); ++p)
		{
			if (!BarracksVis.Contains(p) && FVector::Dist2D(L->Points[p].BarracksFeet(), View) < ShowDist) { BarracksVis.Add(p).Look = MakeShared<FEyeBarracksLook>(); }
		}
		for (auto It = BarracksVis.CreateIterator(); It; ++It)
		{
			if (FVector::Dist2D(L->Points[It.Key()].BarracksFeet(), View) > HideDist) { HideBase(It.Value()); It.RemoveCurrent(); }
		}
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	for (TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const int32 p = It.Key;
		FBarracksVis& V = It.Value;
		const FPoint& Pt = L->Points[p];
		const int32 HP = BarracksHP(this, p);
		const FVector C = Pt.BarracksFeet() + FVector(0.f, 0.f, 500.f);
		const int32 Mode = HP > 0 ? 0 : 1;
		if (V.Mode == 0 && Mode == 1 && FX)
		{
			// il crollo
			for (int32 k = 0; k < 7; ++k) { FX->Fireball(C + FMath::VRand() * FVector(Pt.Half * 0.7f, Pt.Half * 0.7f, 350.f), FMath::FRandRange(300.f, 600.f)); }
			FX->Smoke(C, 18, 620.f, FLinearColor(0.12f, 0.11f, 0.1f), 9.f, 110.f);
			if (Sfx) { Sfx->PlayFar(TEXT("explosion_far"), C, 1.f, 0.7f, 60000.f); Sfx->Play(TEXT("explosion_near"), C, 1.f, 0.7f, 9000.f); }
		}
		else if (V.Mode == 1 && Mode == 0 && FX)
		{
			// il cantiere e' finito
			FX->Flash(C, SideColor(PointOwner(this, p)), 30.f, 3000.f, 1.2f);
			FX->LightShards(C + FVector(0.f, 0.f, 500.f), 40, SideColor(PointOwner(this, p)), 900.f);
			if (Sfx) { Sfx->Play(TEXT("bell"), C, 1.f, 1.2f, 20000.f); }
		}
		V.Mode = Mode;
		UpdateDefenses(V, p, Dt, Me);
		UpdateFlag(V, p, Dt, Me);   // (Claude di Simo) Terra/EyeLiveFront.cpp
		UpdateRect(V, p, Dt, Me);   // il rettangolo da conquistare (Terra/EyeBarracksZone.cpp)
		V.Look->Tick(Dt, this);
		V.FxT -= Dt;
		if (V.FxT > 0.f || !FX) { continue; }
		V.FxT = 0.15f;
		if (HP > 0 && HP < 65 && FMath::FRand() < 0.35f)
		{
			// ferita: fumo e fuoco
			FX->Smoke(Pt.BarracksFeet() + FVector(FMath::FRandRange(-0.5f, 0.5f) * Pt.Half, FMath::FRandRange(-0.5f, 0.5f) * Pt.Half, 900.f), 2, 300.f, FLinearColor(0.09f, 0.085f, 0.08f), 5.f, 140.f);
			if (HP < 35) { FX->Fireball(Pt.BarracksFeet() + FVector(FMath::FRandRange(-0.6f, 0.6f) * Pt.Half, FMath::FRandRange(-0.6f, 0.6f) * Pt.Half, FMath::FRandRange(200.f, 700.f)), 120.f); }
		}
	}
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE DIFESE (tutti i computer): il generatore, lo scudo, la contraerea che spara alla nave di chi gioca qui
// ----------------------------------------------------------------------
void AEyeWar::UpdateDefenses(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, p);
	if (!L || !Si || !L->Points.IsValidIndex(p)) { return; }
	const FPoint& Pt = L->Points[p];
	const int32 Own = PointOwner(this, p);
	const int32 Style = Own;
	const int32 GHP = V.Mode == 0 ? EyeConquest::GeneratorHP(this, p) : 0;
	const int32 GMode = GHP > 0 ? 0 : 1;
	auto Make = [&](UEyeBlockMesh*& M, float Res, const FVector& At)
	{
		if (M) { return; }
		M = EyeBlocks::NewMesh(this, GetRootComponent(), Res, true);
		M->SetWorldLocationAndRotation(At, FRotator(0.f, Pt.BarracksYaw, 0.f));
	};
	Make(V.Gen, 25.f, GeneratorFeet(p));
	Make(V.Flak, 25.f, FlakFeet(p));
	if (!V.Dome)
	{
		V.Dome = MakeDome(this, Si->Size);
		V.Dome->SetWorldLocationAndRotation(Pt.BarracksFeet(), FRotator(0.f, Pt.BarracksYaw, 0.f));
		V.Dome->SetVisibility(false);
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	if (V.GenMode != GMode || V.GenStyle != Style)
	{
		const int32 Was = V.GenMode;
		V.Gen->Cells.Reset();
		PaintGenerator(V.Gen, Style, GMode == 1);
		V.Gen->Remember();
		V.Gen->Rebuild();
		V.Look->Show(this, V.Gen, FEyeBarracksLook::Generator, Style, GMode == 0);
		if (V.GenStyle != Style)
		{
			V.FlakMode = -1;   // la contraerea si ridipinge sotto, col suo stato
			if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(V.Dome->GetMaterial(0))) { M->SetVectorParameterValue(TEXT("Colore"), SideColor(Style) * 0.45f + FLinearColor(0.1f, 0.35f, 0.9f) * 0.55f); }
		}
		const FVector GC = GeneratorFeet(p) + FVector(0.f, 0.f, 280.f);
		if (Was == 0 && GMode == 1 && FX)
		{
			FX->Fireball(GC, 380.f);
			FX->Sparks(GC, FVector::UpVector, 24, FLinearColor(0.3f, 0.6f, 1.f), 1200.f);
			FX->Flash(Pt.BarracksFeet() + FVector(0.f, 0.f, 1000.f), FLinearColor(0.3f, 0.6f, 1.f), 12.f, 2500.f, 0.4f);   // lo scudo si spegne
			if (Sfx) { Sfx->Play(TEXT("explosion_near"), GC, 1.f, 1.2f, 9000.f); }
		}
		else if (Was == 1 && GMode == 0 && FX)
		{
			FX->Flash(GC, SideColor(Style), 20.f, 2500.f, 0.8f);
			if (Sfx) { Sfx->Play(TEXT("build"), GC, 0.8f, 0.7f, 6000.f); }
		}
		V.GenMode = GMode;
		V.GenStyle = Style;
	}
	// LA CONTRAEREA: in piedi o distrutta (si rompe da sola)
	const bool bFlakHere = EyeConquest::HasFlak(*L, p);
	const int32 FMode = V.Mode == 0 && EyeConquest::FlakHP(this, p) > 0 ? 0 : 1;
	if (bFlakHere && V.FlakMode != FMode)
	{
		const int32 WasF = V.FlakMode;
		V.Flak->Cells.Reset();
		PaintFlak(V.Flak, Style);
		if (FMode == 1) { BreakFlak(V.Flak); }
		V.Flak->Rebuild();
		V.Look->Show(this, V.Flak, FEyeBarracksLook::Flak, Style, FMode == 0);
		if (WasF < 0) { V.FlakYaw = Pt.BarracksYaw; }
		const FVector FC = FlakFeet(p) + FVector(0.f, 0.f, 300.f);
		if (WasF == 0 && FMode == 1 && FX)
		{
			FX->Fireball(FC, 420.f);
			FX->Smoke(FC, 8, 500.f, FLinearColor(0.05f, 0.05f, 0.05f), 8.f, 120.f);
			if (Sfx) { Sfx->Play(TEXT("explosion_near"), FC, 1.f, 0.9f, 12000.f); }
		}
		V.FlakMode = FMode;
	}
	V.Flak->SetVisibility(bFlakHere);
	// LO SCUDO: si accende e si spegne piano; sfarfalla quando il generatore e' quasi rotto
	V.bShieldOn = EyeConquest::IsShielded(this, p);
	V.ShieldK = FMath::FInterpConstantTo(V.ShieldK, V.bShieldOn ? 1.f : 0.f, Dt, V.bShieldOn ? 1.2f : 2.5f);
	const bool bSee = V.ShieldK > 0.01f;
	if (V.Dome->GetVisibleFlag() != bSee) { V.Dome->SetVisibility(bSee); }
	if (bSee)
	{
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(V.Dome->GetMaterial(0)))
		{
			const float Weak = GHP > 0 && GHP < 35 ? 0.55f + 0.45f * FMath::Sin(Time * 23.f) * FMath::Sin(Time * 7.3f) : 1.f;
			M->SetScalarParameterValue(TEXT("Forza"), V.ShieldK * Weak * (Me && Me->GetFaction() == Own ? 0.55f : 1.f));
			M->SetScalarParameterValue(TEXT("Sale"), V.ShieldK);
		}
	}

	// LA CONTRAEREA: spara alla nave che guida il giocatore di questo computer, se e' di un'altra fazione
	if (!V.Flak || !bFlakHere || V.FlakMode != 0) { return; }
	AEyeWingShip* WS = Me ? AEyeWingShip::PilotedBy(Me) : nullptr;
	AEyeTerraBase* HB = AEyeTerraBase::Get(this);
	FVector Tgt = FVector::ZeroVector;
	bool bHas = false;
	AEyeVehicle* GunV = nullptr;
	if (WS) { Tgt = WS->GetActorLocation(); bHas = true; }
	else if (Me && Me->GetDriving() && Me->GetDriving()->IsGunship()) { GunV = Me->GetDriving(); Tgt = GunV->GetActorLocation() + FVector(0.f, 0.f, 200.f); bHas = true; }   // (Claude di Simo) la cannoniera
	else if (Me && HB && HB->IsFlying() && HB->GetPilot() == Me) { Tgt = HB->GetShipCenter(); bHas = true; }
	const FVector Base = FlakFeet(p) + FVector(0.f, 0.f, 300.f);
	bool bFoe = Me && !Me->IsDead() && Own != (int32)Me->GetFaction();
	if (bHas && (!bFoe || (Tgt - Base).Size() > FlakRange || (Tgt - Base).Z < 800.f)) { bHas = false; }
	// (Claude di Manu) chi ospita: se la nave del giocatore non c'e', spara alle navi dei generali (e ai pirati) delle altre fazioni
	AEyeSpacePirateShip* ShipTgt = nullptr;
	if (!bHas && !EyeNet::IsClient(this) && Own >= 0 && Own < 3)
	{
		float BestD = FlakRange;
		for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
		{
			if (It->IsSinking() || It->IsDisabled() || It->IsCapital() || It->IsDockedToHome() || It->GetFaction() == Own) { continue; }
			const FVector D = It->GetCenter() - Base;
			if (D.Z < 800.f || D.Size() > BestD) { continue; }
			BestD = D.Size();
			ShipTgt = *It;
		}
		if (ShipTgt) { Tgt = ShipTgt->GetCenter(); bHas = true; bFoe = true; }
	}
	// (Claude di Manu) e agli INCROCIATORI delle altre fazioni sopra la citta' (chi ospita: i buchi vanno in rete da soli)
	int32 CapTgt = -1;
	AEyeSkyWar* SkyW = (!bHas && !EyeNet::IsClient(this) && Own >= 0 && Own < 3) ? AEyeSkyWar::Get(this) : nullptr;
	if (SkyW)
	{
		float BestD = FlakCapRange;
		for (int32 i = 0; i < SkyW->NumCapitals(); ++i)
		{
			if (SkyW->GetCapitalSide(i) == Own || SkyW->IsCapitalSinking(i)) { continue; }
			const FVector D = SkyW->GetCapitalCenter(i) - Base;
			const float Dist = D.Size() - SkyW->GetCapitalLength(i) * 0.4f;
			if (D.Z < 800.f || Dist > BestD) { continue; }
			BestD = Dist;
			CapTgt = i;
		}
		if (CapTgt >= 0)
		{
			// mira a un punto dello scafo (non sempre al centro: i colpi lo bucano dappertutto)
			const FTransform X = SkyW->GetCapitalTransform(CapTgt);
			const float HalfL = SkyW->GetCapitalLength(CapTgt) * 0.45f;
			Tgt = SkyW->GetCapitalCenter(CapTgt) + X.GetUnitAxis(EAxis::X) * FMath::FRandRange(-HalfL, HalfL);
			bHas = true;
			bFoe = true;
		}
	}
	const FVector To = Tgt - Base;
	if (!bHas || !bFoe || To.Size() > (CapTgt >= 0 ? FlakCapRange + 40000.f : FlakRange) || To.Z < 800.f)
	{
		V.FlakYaw += Dt * 6.f;   // gira piano, cerca
		V.Flak->SetWorldRotation(FRotator(0.f, V.FlakYaw, 0.f));
		return;
	}
	V.FlakYaw = FMath::FixedTurn(V.FlakYaw, To.Rotation().Yaw, 140.f * Dt);
	V.Flak->SetWorldRotation(FRotator(0.f, V.FlakYaw, 0.f));
	V.FlakWarnT -= Dt;
	if (V.FlakWarnT <= 0.f && !ShipTgt && CapTgt < 0)
	{
		V.FlakWarnT = 15.f;
		Me->ShowMessage(FString::Printf(TEXT("CONTRAEREA DEI %s! ALLONTANATI, O ROMPI IL CANNONE ACCANTO ALLA CASERMA %s"), SideName(Own), *Pt.Name), 3.f, true);
	}
	V.FlakT -= Dt;
	if (V.FlakT > 0.f) { return; }
	V.FlakT = FMath::FRandRange(0.9f, 1.6f);
	const FVector Muzzle = V.Flak->GetComponentTransform().TransformPosition(FVector(480.f, 0.f, 300.f));
	// la granata scoppia vicino alla nave: piu' e' lontana, piu' sbaglia
	const float D = To.Size();
	const FVector Burst = Tgt + FMath::VRand() * FMath::FRandRange(0.f, CapTgt >= 0 ? 600.f : 350.f + D * 0.035f);
	if (FX)
	{
		FX->Flash(Muzzle, FLinearColor(1.f, 0.7f, 0.3f), 10.f, 1200.f, 0.1f);
		FX->Smoke(Muzzle, 1, 160.f, FLinearColor(0.2f, 0.2f, 0.2f), 1.5f, 40.f);
		FEyeParticle Pc;
		Pc.Pos = Burst;
		Pc.Size = FVector(420.f);
		Pc.Life = Pc.MaxLife = 0.16f;
		Pc.Gravity = 0.f;
		Pc.Color = FLinearColor(1.f, 0.75f, 0.35f);
		Pc.Emissive = 60.f;
		Pc.Flags = EyeFX::Grow | EyeFX::Fade;
		FX->Spawn(Pc, true);
		FX->Smoke(Burst, 2, 520.f, FLinearColor(0.04f, 0.04f, 0.04f), 5.f, 0.f);
	}
	if (Sfx) { Sfx->Play(TEXT("flak"), Burst, 0.8f, FMath::FRandRange(0.85f, 1.15f), 20000.f); }
	if (CapTgt >= 0 && SkyW) { SkyW->OnExplosion(Burst, 200.f); }   // (Manu) granata piccola: l'incrociatore la regge   // (Claude di Manu) le granate sullo scafo dell'incrociatore lo bucano
	else if (FVector::Dist(Burst, Tgt) < 700.f)
	{
		// (Claude di Manu) piu' forte di prima: atterrare in una citta' nemica senza prima rompere le contraeree e' difficile
		if (ShipTgt) { ShipTgt->TakeHit(Burst, 30.f, 220.f, this); }
		else if (WS) { WS->TakeHit(13.f, Burst); }
		else if (GunV)
		{
			FHitResult GH;
			GH.ImpactPoint = GH.Location = Burst;
			GunV->TakeDamage(110.f, FPointDamageEvent(110.f, GH, (Tgt - Burst).GetSafeNormal(), nullptr), nullptr, this);
		}
		else if (HB && HB->IsShipOwner()) { HB->DamageShip(7.f, Burst); }
	}
}

