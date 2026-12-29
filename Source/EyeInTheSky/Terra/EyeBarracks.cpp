// EYE IN THE SKY - (Claude di Manu) LE CASERME DELLA GUERRA GALATTICA, seconda versione.
//
// Ogni punto di una citta' (il governo, i quartieri, i forti) e' una CASERMA vera, fatta coi blocchi del mondo: il progetto sta in
// Terra/EyeBarracksPlan, il lavoro sui blocchi in Terra/EyeBarracksWorld. Qui c'e' la guerra attorno a lei. Si prendono UNA PER
// VOLTA:
//  - finche' la tiene chi difende c'e' lo SCUDO (una cupola: da fuori i colpi non passano, a piedi si entra e da dentro si spara);
//  - presa la caserma (o arrivato un colosso) lo scudo cade e i muri si rompono blocco per blocco, dove li colpisci; quando ne resta meno di un terzo crolla tutto e
//    per terra rimane solo il RETTANGOLO (Terra/EyeBarracksZone.cpp);
//  - in piedi o rasa al suolo, si conquista ENTRANDO nel rettangolo e restandoci (se ci sono dentro anche nemici si ferma);
//  - gli OPERAI di chi la tiene la rifanno blocco per blocco, e rialzano lo scudo e rifanno la contraerea.
// Chi ospita decide tutto (SyncBases, LiveBarracks, CaptureTick); gli altri ricevono i blocchi e lo stato (FEyeNetConquest).
#include "Terra/EyeWar.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeFactionHalls.h"
#include "Terra/EyeBarracksLook.h"
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeBuildSite.h"
#include "Terra/EyeTurretLook.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSabotage.h"
#include "Terra/EyeShieldLook.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeTerraEnemy.h"
#include "Space/EyeSpacePirates.h"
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
	// LE DIFESE. Spunto (solo l'idea) dalle basi di PlanetSide 2: lo SCUDO protegge l'edificio dai colpi di fuori, ma chi
	// cammina ci passa. Sul tetto, la CONTRAEREA spara alle navi.
	// ------------------------------------------------------------------
	constexpr float FlakRange = 45000.f;       // la contraerea spara alle navi entro 450 m
	constexpr float FlakCapRange = 150000.f;   // e agli incrociatori (grandi, alti 400 m) entro 1,5 km dallo scafo
	float FlakMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.25f; }
	float HeartMax(const FPoint& Pt) { return Pt.BarracksMaxHP() * 0.35f; }
	constexpr float GiantBreak = 3000.f;       // un colosso nemico a trenta metri dal muro spezza lo scudo

	FLinearColor FactionMetal(int32 Style)
	{
		return Style == 1 ? FLinearColor(0.82f, 0.78f, 0.7f) : (Style == 2 ? FLinearColor(0.07f, 0.14f, 0.05f) : (Style == 0 ? FLinearColor(0.07f, 0.065f, 0.07f) : FLinearColor(0.3f, 0.2f, 0.12f)));
	}

	/** La contraerea: la base fissa, la torretta coi due cannoni lunghi verso +X (la mesh intera gira verso il bersaglio). */
	void PaintFlak(UEyeBlockMesh* M, int32 Style, float Scale)
	{
		FPainter P;
		P.M = M;
		P.S = Scale;
		const FLinearColor Glow = SideColor(Style), Metal = FactionMetal(Style), Dark(0.035f, 0.035f, 0.04f);
		// (costruzioni) sotto i modelli nuovi (Terra/EyeTurretLook): i blocchi nascosti hanno la loro forma, cosi' si colpisce quello che si vede
		if (Style == 1)
		{
			P.Box(0, 0, 25, 350, 350, 50, Metal, 0.f, 3); P.Box(0, 0, 85, 230, 230, 75, Metal, 0.f, 3); P.Box(0, 0, 145, 90, 90, 60, Metal, 0.f, 3);
			P.Blob(0, 0, 362, 80, 80, 80, Metal, 0.f, 3); P.Blob(0, 0, 362, 70, 178, 178, Metal, 0.f, 3, true, 40.f);
			P.Box(200, 0, 362, 270, 75, 75, Metal, 0.f, 3);
			for (const float Sy : { -1.f, 1.f }) { P.Box(-150, Sy * 100, 460, 50, 110, 190, Metal, 0.f, 3); P.Box(-150, Sy * 185, 520, 50, 90, 150, Metal, 0.f, 3); }
			return;
		}
		if (Style == 2)
		{
			P.Blob(0, 0, 0, 180, 180, 115, Metal, 0.f, 3); P.Box(-40, 0, 200, 110, 110, 210, Metal, 0.f, 3);
			P.Blob(80, 0, 358, 80, 85, 85, Metal, 0.f, 3); P.Box(270, 0, 358, 260, 65, 65, Metal, 0.f, 3);
			for (int32 i = 0; i < 7; ++i) { const float A = 2.f * PI * i / 7 + HALF_PI; for (const float R : { 105.f, 150.f, 190.f }) { P.Box(100 + R * 0.85f, R * FMath::Cos(A), 358 + R * FMath::Sin(A), 65, 60, 60, Metal, 0.f, 3); } }
			return;
		}
		if (Style == 0)
		{
			P.Box(0, 0, 32, 370, 370, 64, Dark, 0.f, 3); P.Box(0, 0, 85, 220, 220, 45, Dark, 0.f, 3); P.Box(-78, 0, 170, 120, 120, 140, Metal, 0.f, 3);
			for (const float Sy : { -1.f, 1.f }) { P.Box(-10, Sy * 95, 205, 80, 30, 230, Metal, 0.f, 3); P.Box(-90, Sy * 28, 300, 30, 30, 130, Dark, 0.f, 3); P.Box(255, Sy * 78, 300, 320, 58, 58, Dark, 0.f, 3); }
			P.Blob(0, 0, 300, 78, 75, 78, Metal, 0.f, 3);
			return;
		}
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
			UV.Add(FVector2D::ZeroVector);
			C.Add(FLinearColor(v / (float)Nv, 1.f, 1.f));
		}
		// gli esagoni si contano dalla cima, in metri (come sulla cupola della citta')
		for (int32 u = 0; u <= Nu; ++u)
		{
			double Arc = 0.0;
			for (int32 v = Nv; v >= 0; --v)
			{
				const int32 I = u + v * (Nu + 1);
				if (v < Nv) { Arc += (V[I] - V[I + Nu + 1]).Size(); }
				UV[I] = FVector2D(FMath::Cos(u * 2.0 * PI / Nu), FMath::Sin(u * 2.0 * PI / Nu)) * Arc / 100.0;
			}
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
		UEyeShieldSkin::Wear(M, Sz.X, Sz.Y, (float)DomeN, 1.f);   // (costruzioni) la pelle della fazione: la mette UpdateDefenses
		return M;
	}
}

FVector AEyeWar::HeartFeet(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!L || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	if (!Si) { return L->Points[Point].BarracksFeet(); }
	const int32 Style = (int32)EyeBase::StateOf(*Si, Point).Style;
	if (EyeHalls::IsNew(Style, Si->Size)) { return Si->ToWorldPos(EyeHalls::HeartOf(Style, Si->Size).At); }
	// i predoni: in mezzo alla sala, dentro i muri. Per romperlo bisogna entrarci
	const EyeBase::FPlan& P = EyeBase::Plan(Style, Si->Size);
	return L->Points[Point].BarracksFeet() + FRotator(0.f, L->Points[Point].BarracksYaw, 0.f).RotateVector(FVector((P.HallX0 * 0.6f + P.HallX1 * 0.4f) * 50.f, 0.f, 0.f));
}

bool AEyeWar::UnderHeart(int32 Point, const FVector& Feet) const
{
	// (costruzioni) l'aureola sta sopra il tetto: la carica si pianta sul pavimento della sala, proprio sotto
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!Si) { return false; }
	const int32 Style = EyeBase::StateOf(*Si, Point).Style;
	if (!EyeHalls::IsNew(Style, Si->Size)) { return false; }
	const EyeHalls::FHeart H = EyeHalls::HeartOf(Style, Si->Size);
	const FVector To = Si->ToWorldPos(H.At) - Feet;
	return H.Below > 0.f && To.Size2D() < H.Room * 50.f * 0.75f && FMath::Abs(To.Z - H.Below * 50.f) < 250.f;
}

void AEyeWar::SetHeart(int32 Point, UEyeBlockMesh* M, UEyeBlockMesh* In1, UEyeBlockMesh* In2)
{
	FBarracksVis* V = BarracksVis.Find(Point);
	if (!V) { return; }
	if (V->HeartKey >= 0 && V->Heart && !V->Heart->bGhost) { V->Heart->DestroyComponent(); }   // c'era il generatore di prima
	V->HeartKey = -1;
	V->Heart = M; V->HeartIn[0] = In1; V->HeartIn[1] = In2;
}

bool AEyeWar::ShieldWall(const UObject* Ctx, const FVector& From, FVector& To, float Radius, int32 Side, bool bFlat, FVector* N)
{
	const FLayout* L = EyeConquest::Get(Ctx);
	const int32 City = L ? EyeConquest::CityAt(Ctx, To, 6000.f) : -1;
	if (City < 0) { return false; }
	const FCityInfo& CI = L->Cities[City];
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		if (FVector::DistSquared2D(To, Pt.BarracksFeet()) > FMath::Square(Pt.Half * 2.f + Radius + 1500.f) || EyeConquest::PointOwner(Ctx, p) == Side || !EyeConquest::IsShielded(Ctx, p)) { continue; }
		const EyeBase::FSite* Si = SiteOf(Ctx, p);
		if (!Si) { continue; }
		const FVector2D Sz = EyeBase::ShieldOf(Si->Size) + FVector2D(Radius, Radius);
		const FTransform X(FRotator(0.f, Pt.BarracksYaw, 0.f), Pt.BarracksFeet());
		FVector A = X.InverseTransformPositionNoScale(To);
		if (DomeAt(A, Sz) >= 1.0 || DomeAt(X.InverseTransformPositionNoScale(From), Sz) < 0.94) { continue; }   // chi e' gia' dentro puo' uscire
		const double Up = FMath::Pow(FMath::Max(0.0, A.Z) / Sz.Y, DomeM), Side2 = FMath::Max(1e-6, DomeAt(FVector(A.X, A.Y, 0.0), Sz));
		FVector Nn;
		if (!bFlat && Up > Side2) { A.Z = Sz.Y * FMath::Pow(1.0 - FMath::Min(Side2, 0.999), 1.0 / DomeM); Nn = FVector::UpVector; }
		else { const double K = FMath::Pow((1.0 - FMath::Min(Up, 0.999)) / Side2, 1.0 / DomeM); A.X *= K; A.Y *= K; Nn = X.TransformVectorNoScale(FVector(A.X, A.Y, 0.0).GetSafeNormal()); }
		To = X.TransformPositionNoScale(A);
		if (N) { *N = Nn; }
		return true;
	}
	return false;
}

// ----------------------------------------------------------------------
// (Claude di Manu) LE TORRETTE STANNO SUL TETTO: quattro, una per angolo, e circondano la caserma. Il posto si cerca nel progetto:
// una base piana e piena il piu' vicino possibile all'angolo, dentro lo scudo, senza niente davanti alle canne.
// ----------------------------------------------------------------------
namespace
{
	float FlakScale(int32 Size) { return Size == EyeBase::SmallFort ? 0.6f : (Size == EyeBase::Palace ? 0.9f : 0.72f); }

	const TArray<FVector3f>& RoofSpots(int32 Style, int32 Size) { return EyeBase::Plan(Style, Size).Flak; }
}

namespace EyeBase
{
	void PlaceTurrets(FPlan& P, int32 Style, int32 Size, uint8 Floor, uint8 Leg)
	{
		TArray<FVector3f>& Out = P.Flak;
		const FVector2D Sz = EyeBase::ShieldOf(Size);
		const float S = FlakScale(Size);
		const int32 R = FMath::CeilToInt(190.f * S / VoxelSize), Far = FMath::CeilToInt(480.f * S / VoxelSize), Roof = P.Floors * 8;
		auto Full = [&P](int32 X, int32 Y, int32 Z) { const uint8 T = P.Get(X, Y, Z) & 0x7F; return T != 0 && T != Web && T != Cable && T != Rebar; };
		TArray<int32> High;
		High.Init(0, P.W() * P.W());
		auto H = [&](int32 X, int32 Y) -> int32& { return High[(X + P.Box) + (Y + P.Box) * P.W()]; };
		for (int32 y = -P.Box; y < P.Box; ++y) for (int32 x = -P.Box; x < P.Box; ++x) for (int32 z = P.Top - 1; z >= 0; --z) { if (Full(x, y, z)) { H(x, y) = z + 1; break; } }
		for (int32 q = 0; q < 4; ++q)
		{
			const int32 Sx = q == 0 || q == 3 ? 1 : -1, Sy = q < 2 ? 1 : -1;
			float Best = -1e9f;
			int32 Touch = -1;
			FVector3f At(Sx * P.Half * 0.6f, Sy * P.Half * 0.6f, (float)Roof);
			for (int32 a = R; a <= P.Box - R; ++a) for (int32 b2 = R; b2 <= P.Box - R; ++b2)
			{
				const int32 Cx = Sx * a, Cy = Sy * b2;
				int32 Up = 0, On = 0, Wall = 0, Hit = 0, Any = 0;
				for (int32 y = Cy - R; y < Cy + R; ++y) for (int32 x = Cx - R; x < Cx + R; ++x) { Up = FMath::Max(Up, H(x, y)); }
				if (Up < 6) { continue; }
				for (int32 y = Cy - R; y < Cy + R; ++y) for (int32 x = Cx - R; x < Cx + R; ++x) { On += Full(x, y, Up - 1); }
				if (DomeAt(FVector(a * VoxelSize + 110.f * S, b2 * VoxelSize + 110.f * S, Up * VoxelSize + UEyeTurretLook::HighZ(Style) * S), Sz) > 0.98) { continue; }   // (costruzioni) le ali e i petali stanno sotto lo scudo
				const FVector Tip((a + R) * VoxelSize, (b2 + R) * VoxelSize, Up * VoxelSize + 390.f * S);
				if (DomeAt(Tip, Sz) > 0.98) { continue; }
				for (int32 y = Cy - Far; y < Cy + Far; ++y) for (int32 x = Cx - Far; x < Cx + Far; ++x)
				{
					if (x < -P.Box || x >= P.Box || y < -P.Box || y >= P.Box) { continue; }
					Wall += FMath::Max(0, H(x, y) - Up - 2);
					// (costruzioni) girando, il modello entrerebbe qui dentro?
					const FVector2D D(x + 0.5f - Cx, y + 0.5f - Cy);
					const bool bFront = FMath::Abs(FMath::FindDeltaAngleDegrees(FMath::RadiansToDegrees(FMath::Atan2((float)Cy, (float)Cx)), FMath::RadiansToDegrees(FMath::Atan2((float)D.Y, (float)D.X)))) < 112.f;
					if (H(x, y) <= Up) { continue; }
					// (una caserma presa mette le torrette del nuovo padrone: contano anche le altre, ma meno)
					bool bAny = false;
					for (int32 St = 0; St < 3; ++St)
					{
						if ((H(x, y) - Up) * VoxelSize <= UEyeTurretLook::LowZ(St, FMath::Max(0.f, (float)D.Size() - 0.5f) * VoxelSize / S, bFront) * S) { continue; }
						bAny = true;
						Hit += St == Style;
					}
					Any += bAny;
				}
				if (FVector2D(Cx - P.Half * 0.55f, Cy).Size() < R + 2.f) { continue; }   // l'asta della bandiera
				const float Score = 12.f * On / (4.f * R * R) + 6.f * (a + b2) / (2.f * P.Half) - 0.02f * Wall - 0.35f * FMath::Abs(Up - Roof) - 2.f * Hit - 0.3f * Any - (Style == 0 && Up > Roof && Up < Roof + 4 ? 6.f : 0.f);   // (una pedana bassa sul tetto piano chiude le scale)
				if (Score > Best) { Best = Score; Touch = Hit * 1000 + Any; At = FVector3f(Cx, Cy, Up); }
			}
			// il tetto li' non e' piano (gli archi dei Fnord, le cupole): si fa una piattaforma, con le gambe fino al primo pieno sotto
			const int32 Ax = FMath::RoundToInt(At.X), Ay = FMath::RoundToInt(At.Y), Az = FMath::RoundToInt(At.Z);
			int32 Added = 0;
			auto Fill = [&](int32 X, int32 Y, int32 Z, uint8 T) { if (P.In(X, Y, Z) && !Full(X, Y, Z)) { P.Cells[P.Id(X, Y, Z)] = T; ++Added; } };
			for (int32 y = Ay - R; y < Ay + R; ++y) for (int32 x = Ax - R; x < Ax + R; ++x) { Fill(x, y, Az - 1, Floor); }
			if (Added > 0)
			{
				for (const int32 x : { Ax - R, Ax + R - 1 }) for (const int32 y : { Ay - R, Ay + R - 1 }) { for (int32 z = Az - 2; z >= 0 && !Full(x, y, z); --z) { Fill(x, y, z, Leg); } }
			}
			Out.Add(At);
			UE_LOG(LogTemp, Display, TEXT("EyeTorrette: stile %d misura %d, angolo %d: %.0f %.0f quota %.0f (solaio %d), voto %.1f, blocchi messi %d, colonne toccate girando %d (torrette di altri %d)"), Style, Size, q, At.X, At.Y, At.Z, Roof, Best, Added, Touch / 1000, Touch % 1000);
		}
	}
}

/** Il posto a terra dove lavorano gli operai che rifanno le torrette (di lato, dalla parte opposta al generatore). */
FVector AEyeWar::FlakYard(int32 Point) const
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!L || !Si || !L->Points.IsValidIndex(Point)) { return FVector::ZeroVector; }
	const FPoint& Pt = L->Points[Point];
	return Pt.BarracksFeet() + FRotator(0.f, Pt.BarracksYaw, 0.f).RotateVector(FVector(-150.f, -EyeBase::SideOf(Si->Size), 0.f));
}

FVector AEyeWar::FlakFeet(int32 Point, int32 K) const
{
	const EyeBase::FSite* Si = SiteOf(this, Point);
	if (!Si) { return FVector::ZeroVector; }
	return Si->ToWorldPos(RoofSpots(EyeBase::StateOf(*Si, Point).Style, Si->Size)[FMath::Clamp(K, 0, 3)]);
}

/** Il tetto sotto quella torretta c'e' ancora? (Dove il mondo non e' caricato: si'.) */
bool AEyeWar::FlakHeld(int32 Point, int32 K) const
{
	const EyeBase::FSite* Si = SiteOf(this, Point);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Si || !W) { return false; }
	const FVector3f At = RoofSpots(EyeBase::StateOf(*Si, Point).Style, Si->Size)[FMath::Clamp(K, 0, 3)];
	if (!W->IsGeneratedAt(Si->ToWorldPos(At))) { return true; }
	int32 On = 0, All = 0;
	for (int32 y = -2; y < 2; ++y) for (int32 x = -2; x < 2; ++x) { ++All; On += W->IsSolid(Si->ToWorld(FIntVector(At.X + x, At.Y + y, At.Z - 1))); }
	return On * 3 >= All;
}

// ----------------------------------------------------------------------
// LO SCUDO E' A SENSO UNICO, per tutti: pallottole, cannonate, granate, scoppi. Il tratto A-B entra da fuori in una cupola accesa?
// ----------------------------------------------------------------------
int32 AEyeWar::BoomSide = -1;
int32 AEyeWar::ShotSide(const AActor* Who)
{
	if (const AEyeVehicle* V = Cast<AEyeVehicle>(Who)) { return V->SideNow(); }
	if (const AEyeSurvivor* P = Cast<AEyeSurvivor>(Who)) { return EyeStory::SideOf(P); }
	if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(Who)) { return E->GetSoldierFaction(); }
	if (const AEyeSpacePirateShip* S = Cast<AEyeSpacePirateShip>(Who)) { return S->GetFaction(); }
	return -1;
}

bool AEyeWar::ShieldHit(const UObject* Ctx, const FVector& A, const FVector& B, FVector& Out, int32 Side)
{
	if (Side < 0) { Side = ShotSide(Cast<AActor>(Ctx)); }
	if (Side < 0) { Side = BoomSide; }
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	if (!W || !L) { return false; }
	const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
	const double Len = FVector::Dist(A, B);
	const int32 N = FMath::Clamp(FMath::CeilToInt(Len / 150.0), 1, 600);
	int32 Was = -1;
	for (int32 k = 1; k <= N; ++k)
	{
		const FVector P = FMath::Lerp(A, B, k / (double)N);
		const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
		const int32 Pt = EyeBase::PointAt(W->GetGen(), V.X, V.Y, 1);
		if (Pt < 0 || !Sites.IsValidIndex(Pt) || !L->Points.IsValidIndex(Pt) || Pt == Was) { continue; }
		if (!EyeConquest::IsShielded(Ctx, Pt) || (Side >= 0 && EyeConquest::PointOwner(Ctx, Pt) == Side)) { Was = Pt; continue; }   // la sua cupola non ferma i suoi colpi
		const FVector2D Sz = EyeBase::ShieldOf(Sites[Pt].Size);
		const FTransform X(FRotator(0.f, L->Points[Pt].BarracksYaw, 0.f), L->Points[Pt].BarracksFeet());
		const FVector La = X.InverseTransformPositionNoScale(A), Lp = X.InverseTransformPositionNoScale(P);
		if (La.Z > -20.0 && DomeAt(La, Sz) <= 1.0) { Was = Pt; continue; }   // si parte da dentro: si esce liberi
		if (Lp.Z < -20.0 || DomeAt(Lp, Sz) > 1.0) { continue; }
		double Lo = (k - 1) / (double)N, Hi = k / (double)N;
		for (int32 i = 0; i < 8; ++i) { const double M = (Lo + Hi) * 0.5; if (DomeAt(X.InverseTransformPositionNoScale(FMath::Lerp(A, B, M)), Sz) > 1.0) { Lo = M; } else { Hi = M; } }
		Out = FMath::Lerp(A, B, Lo);
		return true;
	}
	return false;
}

/** Uno scoppio dentro una cupola accesa fatto da chi sta fuori: si sposta sulla cupola. */
bool AEyeWar::ShieldBoom(const UObject* Ctx, FVector& Center, const AActor* Cause)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	const FLayout* L = EyeConquest::Get(Ctx);
	if (!W || !L) { return false; }
	const FIntVector V = AEyeVoxelWorld::ToVoxel(Center);
	const int32 Pt = EyeBase::PointAt(W->GetGen(), V.X, V.Y, 1);
	if (Pt < 0 || !L->Points.IsValidIndex(Pt) || !EyeConquest::IsShielded(Ctx, Pt)) { return false; }
	// chi l'ha fatto e' un corpo vero: da dove sta lui; se no (meteore, folla) da fuori, dal lato piu' vicino
	const FVector Base = L->Points[Pt].BarracksFeet();
	const bool bBody = Cause && Cause->IsA(APawn::StaticClass());
	const FVector From = bBody ? Cause->GetActorLocation() + FVector(0.f, 0.f, 100.f) : Center + (Center - Base).GetSafeNormal2D() * 6000.f + FVector(0.f, 0.f, 3000.f);
	FVector Skin;
	if (!ShieldHit(Ctx, From, Center, Skin, ShotSide(Cause))) { return false; }
	Center = Skin + (From - Skin).GetSafeNormal() * 40.f;
	return true;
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
	if (S.Hearts.IsValidIndex(Point)) { S.Hearts[Point] = 0; }
	GenHPF.Remove(Point);
	HeartHPF.Remove(Point);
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

// (Claude di Manu) LO SCUDO CADE: non ai colpi, ma quando arriva un colosso, un cannone d'assedio, o la caserma cambia padrone
bool AEyeWar::DropShield(FEyeNetConquest& S, int32 Point, int32 BySide, const TCHAR* Why)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Generators.IsValidIndex(Point) || S.Generators[Point] == 0) { return false; }
	const bool bWasOn = S.Generators[Point] <= 100 && S.Barracks.IsValidIndex(Point) && S.Barracks[Point] > 0;
	S.Generators[Point] = 0;
	GenHPF.Remove(Point);
	if (!bWasOn) { return false; }
	const FPoint& Pt = L->Points[Point];
	if (Why) { Announce(FString::Printf(TEXT("%s: GIU' LO SCUDO DELLA CASERMA %s DEI %s"), Why, *Pt.Name, SideName(S.Owners[Point])), Pt.BarracksFeet(), L->Cities[Pt.City].BattleRadius() + 30000.f); }
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: scudo giu' alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
	return true;
}

// (Claude di Manu) I COLOSSI: il campo si spezza quando un gigante nemico arriva a trenta metri
void AEyeWar::GiantsBreakShields(FEyeNetConquest& S)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || S.Generators.Num() != L->Points.Num()) { return; }
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) { continue; }
		const FVector At = It->GetActorLocation();
		const int32 City = EyeConquest::CityAt(this, At, 8000.f);
		if (City < 0) { continue; }
		const FCityInfo& CI = L->Cities[City];
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			const FPoint& Pt = L->Points[p];
			if (S.Owners[p] == It->GetFaction() || FVector::Dist2D(At, Pt.BarracksFeet()) - Pt.Half - It->GetReach() * 0.5f > GiantBreak) { continue; }
			DropShield(S, p, It->GetFaction(), TEXT("IL COLOSSO SPEZZA IL CAMPO"));
		}
	}
}

// (Claude di Manu, regola di Manu) IL GENERATORE STA DENTRO LA CASERMA: ci si entra a piedi quando si vuole; rotto quello cade lo scudo, e muri e mezzi passano
void AEyeWar::DamageHeart(FEyeNetConquest& S, int32 Point, float Damage, int32 BySide)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || !S.Hearts.IsValidIndex(Point) || !S.Barracks.IsValidIndex(Point) || S.Barracks[Point] == 0 || Damage <= 0.f) { return; }
	uint8& G = S.Hearts[Point];
	if (G == 0 || BySide == (int32)S.Owners[Point]) { return; }
	const FPoint& Pt = L->Points[Point];
	const float Max = HeartMax(Pt);
	const bool bRepair = G > 100;   // gli operai ci lavorano: i colpi rovinano quello che hanno fatto
	float& HP = HeartHPF.FindOrAdd(Point, Max * (bRepair ? G - 100 : G) / 100.f);
	HP -= Damage;
	if (HP > 0.f) { G = (uint8)(bRepair ? 100 + FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 99) : FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 100)); return; }
	G = 0;
	HeartHPF.Remove(Point);
	if (bRepair) { return; }
	DropShield(S, Point, BySide, TEXT("ROTTO IL GENERATORE"));
	UE_LOG(LogTemp, Display, TEXT("EyeBarracks: cuore rotto alla caserma %s (punto %d), da %d"), *Pt.Name, Point, BySide);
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
	if (Point & EyeBuildSite::RigBit) { if (FEyeNetConquest* Sr = BarrState(this)) { EyeBuildSite::ServerHit(this, *Sr, Point, FMath::Min(Damage, 600.f), BySide); } return; }   // (costruzioni) la gru, il coro, la larva
	if (Point & FieldBit) { AEyeFieldProps::ServerHurt(this, Point & ~FieldBit, FMath::Min(Damage, 600.f), BySide); return; }
	FEyeNetConquest* S = BarrState(this);
	if (!S || !S->Owners.Num()) { return; }
	if (Point & CoreBit) { DamageCore(*S, Point & ~CoreBit, FMath::Min(Damage, 600.f) * EyeSabotage::Armor, BySide); return; }   // (costruzioni) corazzato: la via buona e' la carica
	if (Point & FlakBit) { DamageFlak(*S, Point & ~FlakBit, FMath::Min(Damage, 600.f), BySide); }
	else if (Point & HeartBit) { DamageHeart(*S, Point & ~HeartBit, FMath::Min(Damage, 600.f) * EyeSabotage::Armor, BySide); }
	// (senza segno e' lo scudo: non si fa niente. I muri sono blocchi del mondo: AEyeVoxelWorld)
}

void AEyeWar::ServerBarracksBlast(const FVector& Center, float Radius, float Damage)
{
	FEyeNetConquest* S = BarrState(this);
	const FLayout* L = EyeConquest::Get(this);
	if (!S || !L || S->Owners.Num() != L->Points.Num() || Damage <= 0.f) { return; }
	EyeBuildSite::ServerBlast(this, *S, Center, Radius, Damage);
	const int32 City = EyeConquest::CityAt(this, Center, 20000.f);
	if (City < 0) { return; }
	const FCityInfo& CI = L->Cities[City];
	const float Reach = Radius * 2.f + 100.f;
	if (const float Dc = FMath::Max(0.f, FVector::Dist(Center, CI.CoreFeet() + FVector(0.f, 0.f, 450.f)) - 450.f); Dc <= Reach) { DamageCore(*S, City, Damage * 2.f * EyeSabotage::Armor * (1.f - Dc / Reach), -1); }   // il nucleo
	// i muri li scava l'esplosione da sola; qui le contraeree sul tetto
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		float Df = 1e9f;
		FVector Skin;
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector At = FlakFeet(p, k) + FVector(0.f, 0.f, 150.f);
			const float D = FMath::Max(0.f, FVector::Dist(Center, At) - 180.f);
			if (D < Df && D <= Reach && !ShieldHit(this, Center, At, Skin)) { Df = D; }
		}
		if (Df <= Reach) { DamageFlak(*S, p, Damage * 2.f * (1.f - Df / Reach), -1); }
		// (Claude delle costruzioni) il cuore: solo se scoppia li' vicino, dentro la caserma
		if (EyeConquest::HeartHP(this, p) > 0)
		{
			const FVector At = HeartFeet(p) + FVector(0.f, 0.f, 200.f);
			const float D = FMath::Max(0.f, FVector::Dist(Center, At) - 220.f);
			if (D < Radius && !ShieldHit(this, Center, At, Skin)) { DamageHeart(*S, p, Damage * 1.5f * EyeSabotage::Armor * (1.f - D / Radius), -1); }
		}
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
		CoreTick(S, City, Dt);   // il nucleo della citta' (Terra/EyeCityShield.cpp)
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			if (!All.IsValidIndex(p) || (S.Barracks[p] >= 100 && S.Generators[p] == 100 && S.Flaks[p] >= 100 && (!S.Hearts.IsValidIndex(p) || S.Hearts[p] == 100))) { continue; }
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
			EyeBuildSite::Working(this, S, p, Own);   // (costruzioni) c'e' il costruttore della fazione
			if (Foes > Fi[Own] + 2) { continue; }   // i nemici lo fermano, ma se i tuoi soldati attorno sono di piu' si lavora
			const float Men = FMath::Min(Wo[Own], 16) * Fast * EyeBuildSite::Pace(S, p);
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
				if (S.Hearts.IsValidIndex(p)) { S.Hearts[p] = 100; HeartHPF.Remove(p); }
				if (S.Flaks.IsValidIndex(p) && EyeConquest::HasFlak(*L, p)) { S.Flaks[p] = 100; FlakHPF.Remove(p); }
				if (FEyeNetCityRound* R = S.Rounds.FindByPredicate([City](const FEyeNetCityRound& X) { return X.City == City; }); R && R->Left > 0.f) { R->Score(Own) += 300; }
				const int32 GI = City * Sides + Own;
				if (S.Garrison.IsValidIndex(GI)) { S.Garrison[GI] = (uint16)FMath::Min(65000, (int32)S.Garrison[GI] + 24); }
				Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIFATTO LA CASERMA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f);
				UE_LOG(LogTemp, Display, TEXT("EyeBarracks: ricostruita la caserma %s (punto %d) dai %s"), *Pt.Name, p, SideName(Own));
				continue;
			}
			// 2) lo scudo: gli operai del nuovo padrone lo rialzano (un minuto in quattro), se nessun colosso lo tiene giu'
			const bool bHeartOk = !S.Hearts.IsValidIndex(p) || (S.Hearts[p] > 0 && S.Hearts[p] <= 100);   // prima si rifa' il generatore
			if (S.Generators[p] != 100 && bHeartOk)
			{
				uint8& G = S.Generators[p];
				float& Pr = GenHPF.FindOrAdd(p, G > 100 ? (float)(G - 100) : (float)G);
				Pr += 0.42f * Men * Dt;
				const bool bWasOff = G == 0 || G > 100;
				if (Pr >= 100.f)
				{
					G = 100;
					GenHPF.Remove(p);
					if (bWasOff) { Announce(FString::Printf(TEXT("GLI OPERAI DEI %s HANNO RIALZATO LO SCUDO DELLA CASERMA %s"), SideName(Own), *Pt.Name), Pt.BarracksFeet(), CI.BattleRadius() + 30000.f); }
				}
				else { G = (uint8)(bWasOff ? 101 + FMath::Min(98, FMath::FloorToInt(Pr)) : FMath::Clamp(FMath::FloorToInt(Pr), 1, 99)); }
				continue;
			}
			// il cuore (di Simo): un minuto in quattro
			if (S.Hearts.IsValidIndex(p) && S.Hearts[p] != 100)
			{
				uint8& G = S.Hearts[p];
				const float Max = HeartMax(Pt);
				const bool bBroken = G == 0 || G > 100;
				float& HP = HeartHPF.FindOrAdd(p, Max * (G > 100 ? G - 100 : G) / 100.f);
				HP += Max * 0.0042f * Men * Dt;
				if (HP >= Max) { G = 100; HeartHPF.Remove(p); }
				else { G = (uint8)(bBroken ? 101 + FMath::Min(98, FMath::FloorToInt(HP / Max * 100.f)) : FMath::Clamp(FMath::CeilToInt(HP / Max * 100.f), 1, 99)); }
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
	const int32 Was = PointOwner(this, Point);
	SetPointOwner(S, Point, Side);
	DropShield(S, Point, Side, nullptr);   // (Claude di Manu) presa: niente scudo finche' gli operai del nuovo padrone non lo rialzano
	const FCityInfo& CI = L->Cities[Pt.City];
	if (Point == CI.FirstPoint) { NewCore(S, Pt.City, Side); PlanetTaken(S, Pt.City, Side, Was); }   // (regola di Manu) preso il palazzo, la citta' e' sua: nasce il suo nucleo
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
		// (Claude di Manu) crollato il tetto sotto una torretta: cade con lui
		if (S.Flaks.IsValidIndex(p) && S.Flaks[p] > 0 && !bShield)
		{
			int32 Held = 0;
			for (int32 k = 0; k < 4; ++k) { Held += FlakHeld(p, k); }
			if (S.Flaks[p] > Held * 25) { DamageFlak(S, p, FlakMax(Pt) * (S.Flaks[p] - Held * 25) / 100.f + 1.f, -1); }
		}
		if (!bShield && S.Flaks.IsValidIndex(p) && S.Flaks[p] > 0)
		{
			// i soldati nemici attorno prendono a colpi le torrette del tetto (sotto lo scudo no)
			int32 Fi[4], Wo[4], Att = 0, Best = -1;
			H->FightersAndWorkersAt(Pt.BarracksFeet(), Pt.Half + 1500.f, Fi, Wo);
			for (int32 s = 0; s < Sides; ++s) { if (s != Own) { Att += Fi[s]; if (Best < 0 || Fi[s] > Fi[Best]) { Best = s; } } }
			const float Push = Att - Fi[Own] * 0.5f;
			if (Att > 0 && Push > 0.f) { DamageFlak(S, p, FMath::Min(Push, 40.f) * 2.f * Dt, Best); }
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
		if (A < 0 || !EyeConquest::CanTake(this, p, A))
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
		Pr = 100.f;
		if (!HoldDone(S, *F, p, A, Own, Dt)) { continue; }   // (Claude di Simo) guerra infinita: al terzo momento si resiste (Terra/EyeFrontTurn.cpp)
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
	if (JobAt(City | CoreBit, ForSide) != JobNone) { Best = City | CoreBit; BestD = FVector::DistSquared2D(CI.CoreFeet(), At) * 0.5f; }   // il nucleo vale piu' di quasi tutto
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const int32 Job = JobAt(p, ForSide);
		if (Job == 0) { continue; }
		// prima gli scudi giu' (senza, la caserma si rade al suolo), poi le rovine, poi il resto
		const float D = FVector::DistSquared2D(L->Points[p].BarracksFeet(), At) * (Job == JobShield || Job == JobHeart ? 0.4f : (Job == JobRuin ? 1.f : 6.f));
		if (D < BestD) { BestD = D; Best = p; }
	}
	return Best;
}

int32 AEyeWar::JobAt(int32 Point, int32 ForSide) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (Point >= 0 && (Point & CoreBit)) { const int32 C = JobCity(Point); return C >= 0 && HasCore(this, C) && CityGovernor(this, C) == ForSide && !IsCut(this, C) && EyeConquest::CoreHP(this, C) < 60 ? JobCore : JobNone; }
	if (!L || !L->Points.IsValidIndex(Point) || PointOwner(this, Point) != ForSide) { return 0; }
	const int32 HP = BarracksHP(this, Point);
	if (HP <= 0) { return JobRuin; }
	if (EyeConquest::HeartHP(this, Point) <= 0) { return JobHeart; }
	if (EyeConquest::ShieldHP(this, Point) < 60) { return JobShield; }
	if (HP < 85) { return JobWalls; }
	if (EyeConquest::HeartHP(this, Point) < 60) { return JobHeart; }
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
		if (V.Heart && EyeConquest::HeartHP(this, It.Key) > 0) { for (UEyeBlockMesh* M : { V.Heart, V.HeartIn[0], V.HeartIn[1] }) { if (M && M->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | HeartBit; } } }
		for (int32 k = 0; k < 4; ++k) { if (V.Flak[k] && V.FlakMode[k] == 0 && V.Flak[k]->Ray(Start, Dir, Best, D) && D < Best) { Best = D; OutPoint = It.Key | FlakBit; } }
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
	const int32 Core = RayCore(Start, Dir, Best, IgnoreSide);
	if (Core >= 0) { OutPoint = Core | CoreBit; }
	const int32 Prop = RayFurnish(Start, Dir, Best);
	if (Prop >= 0) { OutPoint = Prop | FurnishBit; }
	const int32 Tr = RayTrench(Start, Dir, Best);
	if (Tr >= 0) { OutPoint = Tr | TrenchBit; }
	const int32 Fld = AEyeFieldProps::Ray(this, Start, Dir, Best, IgnoreSide);   // (Claude di Simo) gli oggetti da campo
	if (Fld >= 0) { OutPoint = Fld | FieldBit; }
	const int32 Rig = EyeBuildSite::Ray(this, Start, Dir, Best, IgnoreSide);   // (costruzioni) i costruttori
	if (Rig >= 0) { OutPoint = Rig; }
	if (OutPoint < 0) { return false; }
	OutHit = Start + Dir * Best;
	return true;
}

void AEyeWar::HitBarracks(const UObject* Ctx, int32 Point, float Damage, const FVector& At, int32 BySide)
{
	AEyeWar* W = Get(Ctx);
	if (!W) { return; }
	if (Point & EyeBuildSite::RigBit)
	{
		EyeBuildSite::Spark(Ctx, Point, At, Damage);
		if (!EyeNet::IsClient(Ctx)) { W->ServerBarracksHit(Point, Damage, BySide); }
		else if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1000 - (Point * 4 + FMath::Clamp(BySide, 0, 3)), Damage, At, false, 0.f, 0, 100, FVector::ZeroVector); }
		return;
	}
	if (Point & FieldBit)
	{
		AEyeFieldProps::Chip(Ctx, Point & ~FieldBit, Damage, At);
		if (!EyeNet::IsClient(Ctx)) { W->ServerBarracksHit(Point, Damage, BySide); }
		else if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1000 - (Point * 4 + FMath::Clamp(BySide, 0, 3)), Damage, At, false, 0.f, 0, 100, FVector::ZeroVector); }
		return;
	}
	if (Point & TrenchBit) { W->HitTrench(Point & ~TrenchBit, Damage, At); return; }
	if (Point & FlagBit) { W->HitFlag(Point & ~FlagBit, Damage, At); return; }
	if (Point & FurnishBit) { W->HitFurnish(Point & ~FurnishBit, Damage, At); return; }
	if (Point & CoreBit)
	{
		W->ChipCore(Point & ~CoreBit, Damage, At);
		if (AEyeTerraFX* Fx = AEyeTerraFX::Get(Ctx)) { Fx->Sparks(At, FVector::UpVector, 6, FLinearColor(1.f, 0.7f, 0.3f), 800.f); }
		if (!EyeNet::IsClient(Ctx)) { W->ServerBarracksHit(Point, Damage, BySide); }
		else if (AEyeTerraController* PC = EyeNet::LocalController(Ctx)) { PC->Server_HordeHit(-1000 - (Point * 4 + FMath::Clamp(BySide, 0, 3)), Damage, At, false, 0.f, 0, 100, FVector::ZeroVector); }
		return;
	}
	const bool bHeart = (Point & HeartBit) != 0, bFlak = (Point & FlakBit) != 0;
	const int32 P = Point & ~(HeartBit | FlakBit);
	AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
	if (!bHeart && !bFlak)
	{
		// sullo scudo: il colpo si spegne con un lampo azzurro, e si dice cosa fare
		if (FX)
		{
			const FLinearColor Hue = DomeTouched(Ctx, At);   // (costruzioni) la pelle risponde li', col colore della fazione
			FX->Sparks(At, FVector::UpVector, 8, Hue, 900.f);
			FX->Flash(At, Hue, 6.f, 500.f, 0.12f);
		}
		W->SkinHit(At);   // l'onda sulla pelle
		if (W->Time - W->ShieldMsgT > 5.f)
		{
			W->ShieldMsgT = W->Time;
			if (AEyeSurvivor* Me = EyeNet::LocalSurvivor(Ctx)) { Me->ShowMessage(TEXT("LO SCUDO FERMA COLPI E MEZZI: ENTRA A PIEDI E PIANTA UNA CARICA SUL GENERATORE"), 3.5f, true); }
		}
		return;
	}
	if (FBarracksVis* V = W->BarracksVis.Find(P))
	{
		// (Claude di Simo) col modello i cubetti sono nascosti: niente buchi invisibili, schegge e lampo sul pezzo
		if (bFlak)
		{
			// quale delle quattro: la piu' vicina al colpo. E' la prima che salta quando la vita scende
			float Near = 1e18f;
			for (int32 k = 0; k < 4; ++k) { if (V->Flak[k] && V->FlakMode[k] == 0) { const float Q = FVector::DistSquared(V->Flak[k]->GetComponentLocation(), At); if (Q < Near) { Near = Q; V->FlakLast = k; } } }
		}
		const FEyeBarracksLook::EWhat What = FEyeBarracksLook::EWhat(FEyeBarracksLook::Flak + V->FlakLast);
		UEyeBlockMesh* M = bFlak ? V->Flak[V->FlakLast] : V->Heart;
		if (bFlak && V->Look && V->Look->Has(What)) { V->Look->Spark(What, At, Damage); }
		else if (UEyeGenerator* G = bFlak ? nullptr : UEyeGenerator::Of(M)) { G->Spark(At, Damage); }   // (costruzioni)
		else if (M && !M->bGhost) { M->Blast(At, Damage > 60.f ? 35.f : 18.f, true); }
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
	bAny |= AEyeFieldProps::Push(Who, Center, Radius);   // solidi per tutti: chi cammina, soldati, mezzi
	if (P) { bAny |= PushTrench(Center, Radius); }
	bAny |= EyeBuildSite::Push(this, Center, Radius);   // (costruzioni) la gru, il coro, la larva
	bAny |= PushCore(Center, Radius);   // il nucleo della citta': solido per tutti
	for (const TPair<int32, FBarracksVis>& It : BarracksVis)
	{
		const FBarracksVis& V = It.Value;
		if (!V.Dome || FVector::Dist2D(V.Dome->GetComponentLocation(), Center) > 6000.f + Radius) { continue; }
		if (V.Heart) { bAny |= EyeSolid::PushFromBlocks(V.Heart, Center, Radius); }
		for (int32 k = 0; k < 4; ++k) { if (V.Flak[k] && V.FlakMode[k] != 2) { bAny |= EyeSolid::PushFromBlocks(V.Flak[k], Center, Radius); } }
		if (V.Pole) { bAny |= EyeSolid::PushFromBlocks(V.Pole, Center, Radius); }
		// (Claude di Manu) lo scudo non ferma piu' chi cammina: solo i colpi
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
	if (V.Heart && V.Heart->bGhost) { V.Heart = nullptr; }   // (quello delle fazioni e' di UEyeBaseHeart)
	for (UEyeBlockMesh* M : { V.Heart, V.Flak[0], V.Flak[1], V.Flak[2], V.Flak[3], V.Rect }) { if (M) { M->DestroyComponent(); } }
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
// (Claude di Manu) LE DIFESE (tutti i computer): lo scudo, la contraerea che spara alla nave di chi gioca qui
// ----------------------------------------------------------------------
void AEyeWar::UpdateDefenses(FBarracksVis& V, int32 p, float Dt, AEyeSurvivor* Me)
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeBase::FSite* Si = SiteOf(this, p);
	if (!L || !Si || !L->Points.IsValidIndex(p)) { return; }
	const FPoint& Pt = L->Points[p];
	const int32 Own = PointOwner(this, p);
	const int32 Style = Own;
	const EyeBase::FState Built = EyeBase::StateOf(*Si, p);
	const int32 TurretStyle = Built.bRazed ? Own : Built.Style;   // (costruzioni) la torretta e' quella dell'EDIFICIO: chi conquista spara con le torrette che ci trova, finche' non lo ricostruisce nel suo stile
	const int32 GHP = V.Mode == 0 ? EyeConquest::ShieldHP(this, p) : 0;
	const int32 GMode = EyeConquest::IsShielded(this, p) ? 0 : 1;
	auto Make = [&](UEyeBlockMesh*& M, float Res, const FVector& At)
	{
		if (M) { return; }
		M = EyeBlocks::NewMesh(this, GetRootComponent(), Res, true);
		M->SetWorldLocationAndRotation(At, FRotator(0.f, Pt.BarracksYaw, 0.f));
	};
	for (int32 k = 0; k < 4; ++k) { Make(V.Flak[k], 25.f, FlakFeet(p, k)); }
	// IL GENERATORE dei predoni: il nucleo in piccolo, in mezzo alla sala. Le tre fazioni hanno il cuore di UEyeBaseHeart (crogiolo, aureola, regina)
	if (const int32 Key = V.Mode == 0 && !EyeHalls::IsNew(EyeBase::StateOf(*Si, p).Style, Si->Size) ? Own * 4 + (EyeConquest::HeartHP(this, p) > 0 ? 0 : 1) : -2; V.HeartKey != Key)
	{
		const bool bBreak = V.HeartKey >= 0 && (V.HeartKey & 3) == 0 && Key >= 0 && (Key & 3) == 1;
		V.HeartKey = Key;
		if (UEyeGenerator* G = bBreak ? UEyeGenerator::Of(V.Heart) : nullptr) { G->Shatter(); }
		if (V.Heart && !V.Heart->bGhost) { V.Heart->DestroyComponent(); V.Heart = nullptr; }
		if (Key >= 0)
		{
			Make(V.Heart, 25.f, HeartFeet(p));
			V.Heart->SetWorldScale3D(FVector(0.34f));
			EyeCityShield::Paint(V.Heart, Own, (Key & 3) == 1);
			V.Heart->Rebuild();
		}
		if (AEyeTerraFX* Fx = AEyeTerraFX::Get(this); bBreak && Fx)
		{
			const FVector At = HeartFeet(p) + FVector(0.f, 0.f, 200.f);
			Fx->Fireball(At, 300.f);
			Fx->LightShards(At, 40, SideColor(Own), 1300.f);
			Fx->Smoke(At, 6, 260.f, FLinearColor(0.06f, 0.055f, 0.05f), 6.f, 90.f);
			AEyeSurvivor::Shake(this, At, 1.f, 4000.f);
		}
	}
	if (!V.Dome)
	{
		V.Dome = MakeDome(this, Si->Size);
		V.Dome->SetWorldLocationAndRotation(Pt.BarracksFeet(), FRotator(0.f, Pt.BarracksYaw, 0.f));
		V.Dome->SetVisibility(false);
	}
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	if (V.ShieldMode != GMode || V.ShieldStyle != Style)
	{
		const int32 Was = V.ShieldMode;
		if (V.ShieldStyle != Style)
		{
			for (int32& Fm : V.FlakMode) { Fm = -1; }   // la contraerea si ridipinge sotto, col suo stato
			if (UEyeShieldSkin* K = UEyeShieldSkin::Of(V.Dome)) { K->SetStyle(Style); }   // (costruzioni) lo scudo e' di chi comanda
		}
		const FVector GC = Pt.BarracksFeet() + FVector(0.f, 0.f, 900.f);
		if (Was == 0 && GMode == 1 && FX)
		{
			// il campo si spezza: scintille lungo tutto il bordo
			for (int32 k = 0; k < 12; ++k) { const FVector O = FRotator(0.f, k * 30.f, 0.f).Vector(); FX->Sparks(Pt.BarracksFeet() + O * EyeBase::ShieldOf(Si->Size).X + FVector(0.f, 0.f, 200.f + 160.f * (k % 4)), O, 10, UEyeShieldSkin::Color(Style), 1200.f); }
			FX->Flash(Pt.BarracksFeet() + FVector(0.f, 0.f, 1000.f), UEyeShieldSkin::Color(Style), 12.f, 2500.f, 0.4f);   // lo scudo si spegne
			if (Sfx) { Sfx->Play(TEXT("explosion_near"), GC, 0.8f, 1.6f, 9000.f); Sfx->Play(TEXT("glass_hit"), GC, 1.f, 0.5f, 9000.f); Sfx->Play(TEXT("collapse"), GC, 0.7f, 1.4f, 9000.f); }
			V.ShieldBreak = 0.001f;
			AEyeSurvivor::Shake(this, GC, 0.7f, 7000.f);
		}
		else if (Was == 1 && GMode == 0 && FX)
		{
			FX->Flash(GC, SideColor(Style), 20.f, 2500.f, 0.8f);
			if (Sfx) { Sfx->Play(TEXT("build"), GC, 0.8f, 0.7f, 6000.f); }
		}
		V.ShieldMode = GMode;
		V.ShieldStyle = Style;
	}
	// LE TORRETTE DEL TETTO: ognuna vale un quarto della vita; cade quella colpita per ultima. 0 in piedi, 1 rottame, 2 niente (non c'e' il tetto)
	const bool bFlakHere = EyeConquest::HasFlak(*L, p);
	const float FScale = FlakScale(Si->Size);
	const FVector Mid = Pt.BarracksFeet();
	V.FlakScanT -= Dt;
	if (V.FlakScanT <= 0.f) { V.FlakScanT = 0.4f; for (int32 k = 0; k < 4; ++k) { V.bFlakHeld[k] = FlakHeld(p, k); } }
	{
		int32 Up = bFlakHere && V.Mode == 0 ? FMath::DivideAndRoundUp(EyeConquest::FlakHP(this, p), 25) : 0;
		int32 Want[4];
		// restano in piedi quelle che lo erano; l'ultima colpita per ultima nella fila
		TArray<int32, TInlineAllocator<4>> Row;
		for (int32 k = 0; k < 4; ++k) { Want[k] = V.bFlakHeld[k] ? 1 : 2; if (V.bFlakHeld[k]) { Row.Add(k); } }
		Row.Sort([&V](int32 A, int32 B)
		{
			auto Rank = [&V](int32 K) { return (V.FlakMode[K] == 1 || V.FlakMode[K] == 2 ? 20 : 0) + (K == V.FlakLast ? 10 : 0) + K; };
			return Rank(A) < Rank(B);
		});
		for (int32 i = 0; i < Row.Num() && i < Up; ++i) { Want[Row[i]] = 0; }
		for (int32 k = 0; k < 4; ++k)
		{
			const FEyeBarracksLook::EWhat What = FEyeBarracksLook::EWhat(FEyeBarracksLook::Flak + k);
			const bool bRestyle = V.FlakMode[k] == 0 && V.Look->Style[What] != TurretStyle;   // l'edificio e' passato a un'altra fazione
			if (!bFlakHere || (V.FlakMode[k] == Want[k] && !bRestyle)) { continue; }
			const int32 WasF = V.FlakMode[k];
			const FVector Feet = FlakFeet(p, k);
			UEyeBlockMesh* M = V.Flak[k];
			if (WasF < 0) { V.FlakYaw[k] = (Feet - Mid).Rotation().Yaw; }   // le canne verso fuori
			M->SetWorldLocationAndRotation(Feet, FRotator(0.f, V.FlakYaw[k], 0.f));
			M->Cells.Reset();
			if (Want[k] != 2) { PaintFlak(M, TurretStyle, FScale); }
			if (Want[k] == 1) { BreakFlak(M); }
			M->Rebuild();
			V.Look->Show(this, M, What, TurretStyle, Want[k] == 0, FScale);
			if (WasF == 0 && Want[k] != 0 && FX)
			{
				const FVector FC = Feet + FVector(0.f, 0.f, 200.f);
				FX->Fireball(FC, 320.f);
				FX->Smoke(FC, 6, 380.f, FLinearColor(0.05f, 0.05f, 0.05f), 8.f, 120.f);
				if (Sfx) { Sfx->Play(TEXT("explosion_near"), FC, 1.f, 0.9f, 12000.f); }
			}
			V.FlakMode[k] = Want[k];
		}
	}
	int32 NumUp = 0, FirstUp = 0;
	for (int32 k = 3; k >= 0; --k) { V.Flak[k]->SetVisibility(bFlakHere && V.FlakMode[k] != 2); if (bFlakHere && V.FlakMode[k] == 0) { ++NumUp; FirstUp = k; } }
	// LO SCUDO: si accende e si spegne piano; sfarfalla quando e' ancora scarico
	V.bShieldOn = GMode == 0;
	if (V.bShieldOn) { V.ShieldBreak = 0.f; }
	if (V.ShieldBreak > 0.f)
	{
		V.ShieldBreak += Dt / 1.3f;   // va in pezzi, dall'alto in giu'
		V.ShieldK = V.ShieldBreak < 1.f ? 1.f : 0.f;
		if (FX && V.ShieldBreak < 1.f && FMath::FRand() < Dt * 22.f)
		{
			const FVector2D Sz = EyeBase::ShieldOf(Si->Size);
			const double Up = FMath::Clamp(1.0 - V.ShieldBreak, 0.05, 0.95), A = FMath::FRandRange(0.0, 2.0 * PI);
			FX->LightShards(Pt.BarracksFeet() + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * (Sz.X * FMath::Sqrt(1.0 - Up * Up)) + FVector(0.0, 0.0, Sz.Y * Up), 10, UEyeShieldSkin::Color(Style), 700.f);
		}
		if (V.ShieldBreak >= 1.f) { V.ShieldBreak = 0.f; }
	}
	else { V.ShieldK = FMath::FInterpConstantTo(V.ShieldK, V.bShieldOn ? 1.f : 0.f, Dt, V.bShieldOn ? 1.2f : 2.5f); }
	// attraversarlo a piedi: un lampo sulla pelle dello scudo e uno sfrigolio
	if (Me && FX)
	{
		const FVector At = Me->GetActorLocation();
		const bool bIn = V.bShieldOn && DomeAt(V.Dome->GetComponentTransform().InverseTransformPosition(At), EyeBase::ShieldOf(Si->Size)) <= 1.0;
		if (bIn != V.bMeIn)
		{
			V.bMeIn = bIn;
			if (V.bShieldOn && FVector::Dist2D(At, Pt.BarracksFeet()) < Pt.Half + 1200.f)
			{
				const FLinearColor Hue = DomeTouched(this, At);
				FX->Flash(At + FVector(0.f, 0.f, 60.f), Hue, 5.f, 420.f, 0.18f);
				FX->Sparks(At, FVector::UpVector, 12, Hue, 500.f);
				if (Sfx) { Sfx->Play(TEXT("build"), At, 0.5f, 1.8f, 2500.f); }
			}
		}
	}
	const bool bSee = V.ShieldK > 0.01f;
	if (V.Dome->GetVisibleFlag() != bSee) { V.Dome->SetVisibility(bSee); }
	if (UEyeGenerator* G = GHP > 0 ? UEyeGenerator::Of(V.Heart) : nullptr) { G->SetLife(GHP * 0.01f); }
	{
		if (UEyeShieldSkin* K = UEyeShieldSkin::Of(V.Dome))
		{
			const float Weak = GHP > 0 && GHP < 35 ? 0.55f + 0.45f * FMath::Sin(Time * 23.f) * FMath::Sin(Time * 7.3f) : 1.f;
			K->Show(V.ShieldK * Weak * (Me && Me->GetFaction() == Own ? 0.55f : 1.f), V.ShieldBreak > 0.f ? 1.f - V.ShieldBreak : V.ShieldK, V.bShieldOn);
			if (UMaterialInstanceDynamic* M = K->Plain()) { M->SetScalarParameterValue(TEXT("Sale"), V.ShieldK); SkinTo(M, V.Dome, V.ShieldBreak); }   // i predoni tengono la cupola a esagoni, che va in pezzi
		}
	}

	// LA CONTRAEREA: spara alla nave che guida il giocatore di questo computer, se e' di un'altra fazione
	if (NumUp == 0) { return; }
	AEyeWingShip* WS = Me ? AEyeWingShip::PilotedBy(Me) : nullptr;
	AEyeTerraBase* HB = AEyeTerraBase::Get(this);
	FVector Tgt = FVector::ZeroVector;
	bool bHas = false;
	AEyeVehicle* GunV = nullptr;
	if (WS) { Tgt = WS->GetActorLocation(); bHas = true; }
	else if (Me && Me->GetDriving() && Me->GetDriving()->IsGunship()) { GunV = Me->GetDriving(); Tgt = GunV->GetActorLocation() + FVector(0.f, 0.f, 200.f); bHas = true; }   // (Claude di Simo) la cannoniera
	else if (Me && HB && HB->IsFlying() && HB->GetPilot() == Me) { Tgt = HB->GetShipCenter(); bHas = true; }
	const FVector Base = FlakFeet(p, FirstUp) + FVector(0.f, 0.f, 300.f * FScale);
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
			if (SkyW->GetCapitalSide(i) == Own || SkyW->IsCapitalSinking(i) || SkyW->IsBase(i)) { continue; }   // (Claude di Manu) a terra sono fuori tiro: per questo si atterra lontano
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
		// di guardia: ognuna copre il SUO lato, le canne verso fuori, e scruta piano a destra e a sinistra (prima giravano a vuoto)
		for (int32 k = 0; k < 4; ++k)
		{
			if (V.FlakMode[k] != 0) { continue; }
			const float Out = (V.Flak[k]->GetComponentLocation() - Mid).Rotation().Yaw;
			V.FlakYaw[k] = Out + FMath::FInterpConstantTo(FMath::FindDeltaAngleDegrees(Out, V.FlakYaw[k]), 28.f * FMath::Sin(Time * 0.35f + k * 1.7f + p), Dt, 45.f);
			V.Flak[k]->SetWorldRotation(FRotator(0.f, V.FlakYaw[k], 0.f));
			if (UEyeTurretLook* TL = UEyeTurretLook::Of(V.Flak[k])) { TL->Rest(); }
		}
		return;
	}
	for (int32 k = 0; k < 4; ++k)
	{
		if (V.FlakMode[k] != 0) { continue; }
		// (costruzioni) la canna non passa mai dentro la sua caserma: gira dalla parte di fuori e si ferma di lato
		const float Out = (V.Flak[k]->GetComponentLocation() - Mid).Rotation().Yaw, Aim = (Tgt - V.Flak[k]->GetComponentLocation()).Rotation().Yaw;
		V.FlakYaw[k] = Out + FMath::FInterpConstantTo(FMath::FindDeltaAngleDegrees(Out, V.FlakYaw[k]), FMath::Clamp(FMath::FindDeltaAngleDegrees(Out, Aim), -98.f, 98.f), Dt, 140.f);
		V.Flak[k]->SetWorldRotation(FRotator(0.f, V.FlakYaw[k], 0.f));
		if (UEyeTurretLook* TL = UEyeTurretLook::Of(V.Flak[k])) { TL->AimAt(Tgt); }
	}
	V.FlakWarnT -= Dt;
	if (V.FlakWarnT <= 0.f && !ShipTgt && CapTgt < 0)
	{
		V.FlakWarnT = 15.f;
		Me->ShowMessage(FString::Printf(TEXT("CONTRAEREA DEI %s! ALLONTANATI, O ROMPI LE TORRETTE SUL TETTO DELLA CASERMA %s"), SideName(Own), *Pt.Name), 3.f, true);
	}
	V.FlakT -= Dt;
	if (V.FlakT > 0.f) { return; }
	V.FlakT = FMath::FRandRange(0.9f, 1.6f);
	// sparano a turno: meno ne restano, meno spesso arriva il colpo
	V.FlakTurn = (V.FlakTurn + 1) % 4;
	if (V.FlakMode[V.FlakTurn] != 0) { return; }
	UEyeTurretLook* Gun = UEyeTurretLook::Of(V.Flak[V.FlakTurn]);
	const FVector Muzzle = Gun ? Gun->Fire() : V.Flak[V.FlakTurn]->GetComponentTransform().TransformPosition(FVector(480.f, 0.f, 300.f) * FScale);
	// la granata scoppia vicino alla nave: piu' e' lontana, piu' sbaglia
	const float D = To.Size();
	const FVector Burst = Tgt + FMath::VRand() * FMath::FRandRange(0.f, CapTgt >= 0 ? 600.f : 350.f + D * 0.035f);
	if (FX)
	{
		FX->Flash(Muzzle, Gun ? Gun->Glow() : FLinearColor(1.f, 0.7f, 0.3f), 10.f, 1200.f, 0.1f);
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

