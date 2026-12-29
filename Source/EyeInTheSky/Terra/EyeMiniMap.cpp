// EYE IN THE SKY - (Claude di Simo) LA MINIMAPPA A OLOGRAMMA, in alto a destra (stile C scelto da Simo).
//
// Un disco inclinato che gira con te: davanti = in fondo. I palazzi in rilievo vengono dai BLOCCHI VERI (un punto ogni
// otto metri, pochi per fotogramma): se un palazzo crolla si abbassa anche qui. Dove il mondo non e' caricato, dal progetto.
// Chi sta piu' in alto o sottoterra ha un'asta. Ogni fazione nemica ha il suo simbolo: OCCHIO (Seguaci), AUREOLA (Fedeli),
// INSETTO (Fnord), TESCHIO (uomini teschio), ARTIGLI (mostri e banditi). Un nemico si vede se spara, se lo vedi tu, se sta
// addosso a un compagno, o con il bonus radar; dopo resta 5 secondi. F6: normale, grande, spenta (si ricorda).
// Prova: -EyeMappaTest (foto Mappa_1..4, righe EyeMappa).
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeArt.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSquad.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyePhone.h"
#include "Space/EyeGroundMap.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "RenderUtils.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace EyeMini
{
	enum ESign : uint8 { Eye = 0, Halo, Bug, Skull, Claw };
	constexpr int32 HalfN = 14;   // caselle dal centro al bordo

	struct FCell { float Top = 0.f, Ground = 0.f, Born = -100.f; bool bGround = false; };
	struct FBlock { FVector2D A, B; float Low = 0.f, High = 0.f; float Far = 0.f; };
	struct FBlip { FVector At = FVector::ZeroVector, Vel = FVector::ZeroVector; uint8 Sign = 0; uint8 Num = 1; bool bAlly = false, bBig = false; };

	TMap<FIntPoint, FCell> Cells;
	TArray<FBlock> Blocks;
	TArray<FBlip> Blips;
	TMap<uint32, float> Seen;
	TArray<EyeGroundMap::FFarHouse> Houses;
	FVector HousesAt(1.e12);
	TWeakObjectPtr<UWorld> OfWorld;
	float CellSize = 0.f, NextScan = 0.f, NextBuild = 0.f, ScanAt = 0.f;
	int32 Turn = 0, RayTurn = 0, Mode = -1;
	bool bTestAll = false;
	double Cost = 0.0;
	int32 CostN = 0;

	FLinearColor Holo(0.16f, 0.85f, 0.72f);   // il colore della mia fazione

	FLinearColor SignColor(uint8 S) { return S <= Bug ? EyeConquest::SideColor(S) : S == Skull ? FLinearColor(0.92f, 0.92f, 0.86f) : FLinearColor(0.95f, 0.35f, 0.95f); }

	using EyeArt::FInk;

	/** Il simbolo di una fazione, largo circa 2 * K. */
	void Sign(FInk& I, uint8 S, const FVector2D& At, float K, float Th)
	{
		const FLinearColor C = SignColor(S), Dark(0.01f, 0.02f, 0.03f, 0.8f);
		I.Disc(At, K * 1.25f, K * 1.25f, Dark, Dark, 12);
		switch (S)
		{
		case Eye:   // l'occhio
			I.Path(At, K, { { -1.f, 0.f }, { -0.5f, -0.5f }, { 0.f, -0.66f }, { 0.5f, -0.5f }, { 1.f, 0.f }, { 0.5f, 0.5f }, { 0.f, 0.66f }, { -0.5f, 0.5f } }, C, Th, true);
			I.Disc(At, K * 0.3f, K * 0.3f, C, C, 8);
			break;
		case Halo:   // l'aureola e le ali
			I.Ring(At + FVector2D(0.f, -0.55f) * K, K * 0.42f, K * 0.26f, C, Th, 10);
			I.Path(At, K, { { 0.f, -0.1f }, { 0.f, 0.9f } }, C, Th, false);
			I.Path(At, K, { { 0.f, 0.3f }, { -0.95f, -0.15f }, { -0.5f, 0.75f } }, C, Th, false);
			I.Path(At, K, { { 0.f, 0.3f }, { 0.95f, -0.15f }, { 0.5f, 0.75f } }, C, Th, false);
			break;
		case Bug:   // l'insetto: corpo, antenne, zampe
			I.Quad(At + FVector2D(0.f, -0.45f) * K, At + FVector2D(0.42f, 0.2f) * K, At + FVector2D(0.f, 0.95f) * K, At + FVector2D(-0.42f, 0.2f) * K, C);
			I.Path(At, K, { { -0.1f, -0.4f }, { -0.6f, -0.95f } }, C, Th, false);
			I.Path(At, K, { { 0.1f, -0.4f }, { 0.6f, -0.95f } }, C, Th, false);
			for (const float Y : { 0.05f, 0.45f })
			{
				I.Path(At, K, { { -0.3f, Y }, { -1.f, Y - 0.3f } }, C, Th, false);
				I.Path(At, K, { { 0.3f, Y }, { 1.f, Y - 0.3f } }, C, Th, false);
			}
			break;
		case Skull:   // il teschio
			I.Disc(At + FVector2D(0.f, -0.2f) * K, K * 0.75f, K * 0.65f, C, C, 12);
			I.Quad(At + FVector2D(-0.38f, 0.3f) * K, At + FVector2D(0.38f, 0.3f) * K, At + FVector2D(0.38f, 0.85f) * K, At + FVector2D(-0.38f, 0.85f) * K, C);
			I.Disc(At + FVector2D(-0.3f, -0.15f) * K, K * 0.2f, K * 0.22f, Dark, Dark, 8);
			I.Disc(At + FVector2D(0.3f, -0.15f) * K, K * 0.2f, K * 0.22f, Dark, Dark, 8);
			break;
		default:   // tre artigli
			for (const float X : { -0.55f, 0.f, 0.55f }) { I.Path(At, K, { { X + 0.3f, -0.8f }, { X, 0.f }, { X - 0.3f, 0.8f } }, C, Th * 1.3f, false); }
			break;
		}
	}

	/** Le altezze schiacciate: fino a 25 m vere, poi sempre meno, se no una torre copre tutta la mappa. */
	float Squash(float Z)
	{
		const float A = FMath::Abs(Z);
		return FMath::Sign(Z) * (A < 2500.f ? A : 2500.f + 1500.f * FMath::Loge(1.f + (A - 2500.f) / 2500.f));
	}

	/** Il palazzo del progetto sopra quel punto (dove i blocchi non ci sono ancora). */
	float HouseTop(const FVector2D& P)
	{
		float Top = -1.e9f;
		for (const EyeGroundMap::FFarHouse& H : Houses)
		{
			const FVector2D C(HousesAt.X + H.Pos.X, HousesAt.Y + H.Pos.Y);
			if (FMath::Abs(P.X - C.X) < H.Size.X * 0.5 && FMath::Abs(P.Y - C.Y) < H.Size.Y * 0.5) { Top = FMath::Max(Top, float(H.Pos.Z + H.Size.Z)); }
		}
		return Top;
	}

	/** Pochi punti per fotogramma: prima quelli mai letti, poi si rileggono a giro (i crolli si vedono entro pochi secondi). */
	void ReadCells(const AEyeVoxelWorld* W, const FVector& Me, float Now, int32 Budget)
	{
		const FIntPoint C(FMath::FloorToInt(Me.X / CellSize), FMath::FloorToInt(Me.Y / CellSize));
		if (FVector::Dist2D(HousesAt, Me) > CellSize * 5.f)
		{
			Houses.Reset();
			HousesAt = FVector(Me.X, Me.Y, 0.0);
			EyeGroundMap::Houses(W->GetGen(), HousesAt, CellSize * (HalfN + 8), Houses);
		}
		const int32 N = HalfN * 2 + 1, All = N * N;
		int32 Left = Budget;
		for (int32 k = 0; k < All && Left > 0; ++k)
		{
			Turn = (Turn + 1) % All;
			const FIntPoint K(C.X + Turn % N - HalfN, C.Y + Turn / N - HalfN);
			FCell& E = Cells.FindOrAdd(K);
			if (Now - E.Born < 3.f) { continue; }
			const FVector P((K.X + 0.5) * CellSize, (K.Y + 0.5) * CellSize, Me.Z);
			if (!E.bGround)
			{
				const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
				E.Ground = W->GetGen().SampleNow(V.X, V.Y).Height * VoxelSize;
				E.bGround = true;
			}
			E.Top = W->IsGeneratedAt(P) ? W->GroundZ(P) : FMath::Max(E.Ground, HouseTop(FVector2D(P.X, P.Y)));
			E.Born = Now;
			--Left;
		}
		if (Cells.Num() > All * 6)
		{
			for (auto It = Cells.CreateIterator(); It; ++It) { if (FMath::Abs(It.Key().X - C.X) > HalfN + 4 || FMath::Abs(It.Key().Y - C.Y) > HalfN + 4) { It.RemoveCurrent(); } }
		}
	}

	/** Le caselle vicine alte uguali diventano un blocco solo. */
	void BuildBlocks(const FVector& Me)
	{
		Blocks.Reset();
		const FIntPoint C(FMath::FloorToInt(Me.X / CellSize), FMath::FloorToInt(Me.Y / CellSize));
		const int32 N = HalfN * 2 + 1;
		TArray<int32> H;
		TArray<float> G;
		H.Init(0, N * N);
		G.Init(0.f, N * N);
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				if (FMath::Square(i - HalfN) + FMath::Square(j - HalfN) > HalfN * HalfN) { continue; }
				const FCell* E = Cells.Find(FIntPoint(C.X + i - HalfN, C.Y + j - HalfN));
				if (!E || E->Born < 0.f || E->Top - E->Ground < 350.f) { continue; }   // le cose basse non contano
				H[j * N + i] = FMath::Max(1, FMath::RoundToInt((E->Top - E->Ground) / 400.f));
				G[j * N + i] = E->Ground;
			}
		}
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const int32 V = H[j * N + i];
				if (V == 0) { continue; }
				int32 Wd = 1, Hg = 1;
				while (i + Wd < N && Wd < 6 && H[j * N + i + Wd] == V) { ++Wd; }
				for (bool bOk = true; j + Hg < N && Hg < 6 && bOk;)
				{
					for (int32 x = 0; x < Wd; ++x) { bOk &= H[(j + Hg) * N + i + x] == V; }
					if (bOk) { ++Hg; }
				}
				for (int32 y = 0; y < Hg; ++y) { for (int32 x = 0; x < Wd; ++x) { H[(j + y) * N + i + x] = 0; } }
				FBlock& B = Blocks.AddDefaulted_GetRef();
				B.A = FVector2D(C.X + i - HalfN, C.Y + j - HalfN) * CellSize + FVector2D(60.0, 60.0);
				B.B = FVector2D(C.X + i - HalfN + Wd, C.Y + j - HalfN + Hg) * CellSize - FVector2D(60.0, 60.0);
				B.Low = G[j * N + i];
				B.High = B.Low + V * 400.f;
			}
		}
	}

	uint8 SignOf(const AEyeTerraEnemy* E)
	{
		if (E->IsSkull()) { return Skull; }
		int32 F = E->GetSoldierFaction();
		if (F < 0) { F = AEyeTerraEnemy::KindFaction(E->GetKind()); }
		return F >= 0 && F < 3 ? (uint8)F : (uint8)Claw;
	}

	/** Chi c'e' attorno: dieci volte al secondo. */
	void Scan(AEyeSurvivor* P, const AEyeVoxelWorld* W, float Range, float Now)
	{
		Blips.Reset();
		ScanAt = Now;
		const FVector Me = P->GetActorLocation(), EyeAt = P->GetEye(), Look = P->GetView().Vector();
		const int32 Mine = P->GetFaction();
		const bool bRadar = bTestAll || EyeConquest::HasBonus(P, Mine, EyeConquest::EBonus::Radar);
		TArray<FVector, TInlineAllocator<16>> Friends;
		for (TActorIterator<AEyeSurvivor> It(P->GetWorld()); It; ++It) { if (*It != P && !It->IsDead() && It->GetFaction() == Mine) { Friends.Add(It->GetActorLocation()); } }
		for (auto It = Seen.CreateIterator(); It; ++It) { if (Now - It.Value() > 5.f) { It.RemoveCurrent(); } }
		int32 Rays = 8, Asked = 0;
		RayTurn = (RayTurn + 1) % 4;
		auto Visible = [&](uint32 Id, const FVector& Body, bool bShoots)
		{
			if (bRadar) { return true; }
			if (bShoots || AEyeSpiderBot::Spots(P, Body)) { Seen.Add(Id, Now); return true; }   // (Claude di Simo) il falco vede anche dietro ai muri
			if (const float* When = Seen.Find(Id); When && Now - *When < 1.f) { return true; }
			for (const FVector& F : Friends) { if (FVector::DistSquared(F, Body) < FMath::Square(2500.0)) { Seen.Add(Id, Now); return true; } }
			const FVector To = Body - EyeAt;
			const float D = To.Size();
			if (Rays > 0 && ++Asked % 4 == RayTurn && FVector::DotProduct(To, Look) > D * 0.55f)
			{
				--Rays;
				FIntVector V;
				FVector Hit, Nr;
				float Dist = 0.f;
				if (!W->Raycast(EyeAt, To / FMath::Max(D, 1.f), D - 60.f, V, Hit, Nr, Dist)) { Seen.Add(Id, Now); return true; }
			}
			return Seen.Contains(Id);
		};
		// i vicini della stessa parte stanno in un simbolo solo (la folla e' di centinaia)
		TMap<FIntVector4, int32> Group;
		auto Put = [&](const FVector& At, const FVector& Vel, uint8 S, bool bAlly, bool bBig)
		{
			const float Q = Range * (bAlly ? 0.05f : 0.11f);
			const FIntVector4 K(FMath::FloorToInt(At.X / Q), FMath::FloorToInt(At.Y / Q), FMath::FloorToInt(At.Z / 700.0), S + (bAlly ? 10 : 0) + (bBig ? 20 : 0));
			if (const int32* I = Group.Find(K)) { Blips[*I].Num = (uint8)FMath::Min(200, Blips[*I].Num + 1); return; }
			if (Blips.Num() >= 110) { return; }
			FBlip B;
			B.At = At; B.Vel = Vel; B.Sign = S; B.bAlly = bAlly; B.bBig = bBig;
			Group.Add(K, Blips.Add(B));
		};
		const double R2 = FMath::Square((double)Range);
		for (TActorIterator<AEyeTerraEnemy> It(P->GetWorld()); It; ++It)
		{
			if (It->IsDead() || FVector::DistSquared2D(It->GetActorLocation(), Me) > R2) { continue; }
			const bool bFoe = It->IsHostileTo(P);
			if (bFoe ? !Visible(It->GetUniqueID() & 0x7fffffffu, It->GetCenter(), false) : !(It->IsAlly() || It->GetSoldierFaction() == Mine)) { continue; }
			Put(It->GetActorLocation(), It->GetVelocity(), SignOf(*It), !bFoe, bFoe && It->IsCelestial());
		}
		if (const AEyeHorde* H = AEyeHorde::Get(P))
		{
			H->MapUnits([&](uint16 Id, const FVector& Pos, const FVector& Vel, uint8 Side, uint8 Kind, bool bFires)
			{
				if (FVector::DistSquared2D(Pos, Me) > R2) { return; }
				const bool bFoe = Side != Mine;
				if (bFoe && !Visible(0x80000000u | Id, Pos + FVector(0.0, 0.0, 130.0), bFires)) { return; }
				Put(Pos, Vel, FMath::Min<uint8>(Side, 2), !bFoe, Kind == EyeHordeKind::Tank);
			});
		}
		for (TActorIterator<AEyeSurvivor> It(P->GetWorld()); It; ++It)
		{
			if (*It == P || It->IsDead() || FVector::DistSquared2D(It->GetActorLocation(), Me) > R2) { continue; }
			const bool bFoe = It->GetFaction() != Mine;
			if (bFoe && !Visible(It->GetUniqueID() & 0x7fffffffu, It->GetActorLocation() + FVector(0.0, 0.0, 120.0), false)) { continue; }
			FBlip B;
			B.At = It->GetActorLocation(); B.Vel = It->GetVelocity(); B.Sign = It->GetFaction(); B.bAlly = !bFoe; B.bBig = true;
			Blips.Add(B);
		}
		for (TActorIterator<AEyeVehicle> It(P->GetWorld()); It; ++It)
		{
			if (!It->IsArmy() || It->IsWrecked() || !EyeTeam::IsFaction(It->GetArmyTeam()) || FVector::DistSquared2D(It->GetActorLocation(), Me) > R2) { continue; }
			const int32 F = It->GetArmyTeam() - EyeTeam::FactionFirst;
			if (F != Mine && !Visible(It->GetUniqueID() & 0x7fffffffu, It->GetActorLocation() + FVector(0.0, 0.0, 250.0), false)) { continue; }
			Put(It->GetActorLocation(), It->GetVelocity(), (uint8)F, F == Mine, true);
		}
	}

	bool Shown(const UObject* Ctx, const AEyeSurvivor* P)
	{
		if (Mode < 0)
		{
			Mode = 0;
			if (GConfig) { GConfig->GetInt(TEXT("EyeInTheSky"), TEXT("Minimappa"), Mode, GGameUserSettingsIni); }
			Mode = FMath::Clamp(Mode, 0, 2);
		}
		if (Mode == 2 || !P->IsReady() || P->IsDead() || P->IsInMenu() || P->IsInEditor() || AEyeTerraSpace::InOrbit(Ctx) || AEyeWingShip::PilotedBy(P)) { return false; }
		const AEyeTerraBase* B = AEyeTerraBase::Get(Ctx);
		return !(B && B->IsFlying() && B->GetPilot() == P);
	}
}

float AEyeTerraHUD::MiniDrop() const
{
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(GetOwningPawn());
	return P && EyeMini::Shown(this, P) ? (EyeMini::Mode == 1 ? 372.f : 252.f) * U : 0.f;
}

void AEyeTerraHUD::DrawMiniMap(AEyeSurvivor* P)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(EyeDrawMiniMap);
	using namespace EyeMini;
	const float Now = GetWorld()->GetTimeSeconds();
	if (OfWorld != GetWorld()) { OfWorld = GetWorld(); Cells.Reset(); Seen.Reset(); Blips.Reset(); Blocks.Reset(); HousesAt = FVector(1.e12); NextScan = NextBuild = 0.f; }
	if (PlayerOwner && P->IsReady() && !P->IsInMenu() && PlayerOwner->WasInputKeyJustPressed(EKeys::F6))
	{
		Shown(this, P);
		Mode = (Mode + 1) % 3;
		if (GConfig) { GConfig->SetInt(TEXT("EyeInTheSky"), TEXT("Minimappa"), Mode, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
		static const TCHAR* Said[] = { TEXT("MINIMAPPA: NORMALE"), TEXT("MINIMAPPA: GRANDE"), TEXT("MINIMAPPA: SPENTA (F6 LA RIMETTE)") };
		P->ShowMessage(Said[Mode], 2.f, false);
	}
	MiniMapTest(P);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || !Shown(this, P)) { return; }
	const double T0 = FPlatformTime::Seconds();
	const int32 Fac = P->GetFaction();
	Holo = EyeArt::Main(Fac);
	const bool bRide = P->GetDriving() || P->IsTankGunner() || AEyeGiant::PilotedBy(this, P);
	const float Range = bRide ? 22400.f : 11200.f;
	if (CellSize != Range / HalfN) { CellSize = Range / HalfN; Cells.Reset(); Blocks.Reset(); HousesAt = FVector(1.e12); NextScan = NextBuild = 0.f; }
	const FVector Me = P->GetActorLocation();
	ReadCells(W, Me, Now, 45);
	if (Now >= NextBuild) { NextBuild = Now + 0.25f; BuildBlocks(Me); }
	if (Now >= NextScan) { NextScan = Now + 0.1f; Scan(P, W, Range, Now); }

	const float Big = Mode == 1 ? 1.5f : 1.f;
	const float R = 128.f * U * Big, CX = Canvas->ClipX - R - 26.f * U, CY = 24.f * U + 148.f * U * Big;
	constexpr float Tilt = 0.62f, Lift = 0.72f;
	const FIntVector MyV = AEyeVoxelWorld::ToVoxel(Me);
	const FCell* Under = Cells.Find(FIntPoint(FMath::FloorToInt(Me.X / CellSize), FMath::FloorToInt(Me.Y / CellSize)));
	const float Floor = Under && Under->bGround ? Under->Ground : float(MyV.Z) * VoxelSize;
	const bool bBelow = Me.Z < Floor - 300.f;
	const float Yaw = FMath::DegreesToRadians(P->GetView().Yaw), Cs = FMath::Cos(Yaw), Sn = FMath::Sin(Yaw);
	// il mondo -> davanti (Y) e destra (X), in raggi della mappa
	auto Flat = [&](double X, double Y) { const float Dx = (X - Me.X) / Range, Dy = (Y - Me.Y) / Range; return FVector2D(-Dx * Sn + Dy * Cs, Dx * Cs + Dy * Sn); };
	auto Scr = [&](const FVector2D& F, float Z) { return FVector2D(CX + F.X * R, CY - F.Y * R * Tilt - Squash(Z - Floor) / Range * R * Lift); };
	auto Fade01 = [](const FVector2D& F) { return FMath::Clamp((1.06f - (float)F.Size()) * 4.f, 0.f, 1.f); };

	// il disegno si rifa' 30 volte al secondo, non a ogni fotogramma (costava piu' di un millisecondo)
	static FInk Ink;
	static double InkAt = -1.0;
	static FVector4f InkFor(0.f, 0.f, 0.f, 0.f);
	static int32 Foes = 0;
	const FVector4f For(CX, CY, R, float(Fac * 2 + (bBelow ? 1 : 0)));
	if (T0 - InkAt > 1.0 / 33.0 || T0 < InkAt || InkFor != For)
	{
	InkAt = T0;
	InkFor = For;
	Foes = 0;
	Ink.T.Reset();
	Ink.T.Reserve(Blocks.Num() * 20 + 600);
	// il disco, i cerchi e il bordo
	Ink.Disc(FVector2D(CX, CY), R * 1.04f, R * 1.04f * Tilt, EyeArt::Dark(Fac).CopyWithNewOpacity(0.62f), EyeArt::Dark(Fac).CopyWithNewOpacity(0.42f), 40);
	Ink.Ring(FVector2D(CX, CY), R * 1.04f, R * 1.04f * Tilt, Holo * FLinearColor(1, 1, 1, 0.8f), 2.f * U, 40);
	Ink.Ring(FVector2D(CX, CY), R * 0.5f, R * 0.5f * Tilt, Holo * FLinearColor(1, 1, 1, 0.22f), 1.2f * U, 28);
	// la cornice della fazione: angoli squadrati, raggi, spine
	{
		const FVector2D O(CX, CY);
		const FLinearColor E = Holo.CopyWithNewOpacity(0.8f);
		if (Fac == 1) { Ink.Ring(O, R * 1.09f, R * 1.09f * Tilt, Holo.CopyWithNewOpacity(0.4f), 1.f * U, 40); for (int32 k = 0; k < 32; ++k) { const float A = k * PI / 16.f, L = (k & 1) ? 1.13f : 1.18f; const FVector2D D(FMath::Cos(A) * R, FMath::Sin(A) * R * Tilt); Ink.Soft(O + D * 1.09f, O + D * L, E, 1.4f * U); } }
		else if (Fac == 2) { for (int32 k = 0; k < 12; ++k) { const float A = k * PI / 6.f + 0.2f; const FVector2D D(FMath::Cos(A) * R, FMath::Sin(A) * R * Tilt), Q(FMath::Cos(A + 0.09f) * R, FMath::Sin(A + 0.09f) * R * Tilt); Ink.Soft(O + D * 1.04f, O + Q * 1.16f, E, 3.f * U); } }
		else { const float X = R * 1.1f, Y = R * 0.76f, L = 26.f * U; for (const float Sx : { -1.f, 1.f }) { for (const float Sy : { -1.f, 1.f }) { Ink.Poly({ O + FVector2D(Sx * (X - L), Sy * Y), O + FVector2D(Sx * X, Sy * Y), O + FVector2D(Sx * X, Sy * (Y - L)) }, E, 2.6f * U); } } }
	}
	// lo sguardo
	{
		const FVector2D O(CX, CY);
		const FLinearColor A(0.8f, 1.f, 0.95f, 0.2f), Z(0.8f, 1.f, 0.95f, 0.f);
		Ink.Tri(O, O + FVector2D(-0.62f * R, -0.78f * R * Tilt), O + FVector2D(0.62f * R, -0.78f * R * Tilt), A, Z, Z);
	}
	// i palazzi, dal piu' lontano al piu' vicino
	for (FBlock& B : Blocks) { B.Far = Flat((B.A.X + B.B.X) * 0.5, (B.A.Y + B.B.Y) * 0.5).Y; }
	Blocks.Sort([](const FBlock& A, const FBlock& B) { return A.Far > B.Far; });
	const float Dim = bBelow ? 0.35f : 1.f;   // sottoterra i palazzi si fanno leggeri
	for (const FBlock& B : Blocks)
	{
		const FVector2D F[4] = { Flat(B.A.X, B.A.Y), Flat(B.B.X, B.A.Y), Flat(B.B.X, B.B.Y), Flat(B.A.X, B.B.Y) };
		const float A = Fade01((F[0] + F[2]) * 0.5f) * Dim;
		if (A <= 0.02f) { continue; }
		FVector2D Lo[4], Hi[4];
		for (int32 k = 0; k < 4; ++k) { Lo[k] = Scr(F[k], B.Low); Hi[k] = Scr(F[k], B.High); }
		const float Tall = FMath::Clamp((B.High - B.Low) / 6000.f, 0.f, 1.f);
		const FLinearColor Edge = Holo * FLinearColor(1, 1, 1, (0.45f + 0.35f * Tall) * A);
		for (int32 k = 0; k < 4; ++k)
		{
			const int32 n = (k + 1) & 3;
			if ((F[k].Y + F[n].Y) * 0.5f > (F[0].Y + F[2].Y) * 0.5f) { continue; }   // solo le facce verso di noi
			const float Lum = 0.17f + 0.08f * (k & 1);
			const FLinearColor Side(Holo.R * Lum, Holo.G * Lum, Holo.B * Lum, 0.6f * A);
			Ink.Quad(Lo[k], Lo[n], Hi[n], Hi[k], Side);
			Ink.Line(Lo[k], Hi[k], Edge * FLinearColor(1, 1, 1, 0.6f), U);
			Ink.Line(Lo[n], Hi[n], Edge * FLinearColor(1, 1, 1, 0.6f), U);
		}
		const float Roof = 0.3f + 0.22f * Tall;
		Ink.Quad(Hi[0], Hi[1], Hi[2], Hi[3], FLinearColor(Holo.R * Roof, Holo.G * Roof, Holo.B * Roof, 0.62f * A));
		for (int32 k = 0; k < 4; ++k) { Ink.Line(Hi[k], Hi[(k + 1) & 3], Edge, U); }
	}
	// chi c'e': prima gli amici, sopra i nemici
	const float Ago = FMath::Clamp(Now - ScanAt, 0.f, 0.3f);
	const FLinearColor Blue(0.35f, 0.65f, 1.f);
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (const FBlip& B : Blips)
		{
			if (B.bAlly != (Pass == 0)) { continue; }
			const FVector At = B.At + B.Vel * Ago;
			const FVector2D F = Flat(At.X, At.Y);
			if (F.SizeSquared() > 1.f) { continue; }
			const FVector2D Foot = Scr(F, Floor), Dot = Scr(F, At.Z);
			const FLinearColor C = B.bAlly ? Blue : SignColor(B.Sign);
			if (FMath::Abs(At.Z - Floor) > 350.0)
			{
				Ink.Line(Foot, Dot, C * FLinearColor(1, 1, 1, 0.75f), 1.4f * U);
				Ink.Disc(Foot, 3.f * U, 2.f * U, C * FLinearColor(1, 1, 1, 0.6f), C * FLinearColor(1, 1, 1, 0.6f), 6);
			}
			if (B.bAlly)
			{
				const float K = (B.bBig ? 5.5f : 3.f) * U;
				Ink.Disc(Dot, K, K, C, C, 10);
				if (B.bBig) { Ink.Ring(Dot, K + 1.5f * U, K + 1.5f * U, FLinearColor::White, 1.2f * U, 12); }
				continue;
			}
			++Foes;
			const float K = (B.bBig ? 11.f : 8.f + FMath::Min(2.5f, B.Num * 0.25f)) * U * (Mode == 1 ? 1.2f : 1.f);
			Sign(Ink, B.Sign, Dot, K, 1.8f * U);
			if (B.bBig) { Ink.Path(Dot, K * 1.35f, { { -1.f, -1.f }, { 1.f, -1.f }, { 1.f, 1.f }, { -1.f, 1.f } }, C, 1.5f * U, true); }
		}
	}
	// dove andare: lontano resta sul bordo, nella sua direzione
	auto Mark = [&](const FVector& At, const FLinearColor& C, bool bShip)
	{
		FVector2D F = Flat(At.X, At.Y);
		const bool bOut = F.Size() > 0.97f;
		if (bOut) { F = F.GetSafeNormal() * 0.97f; }
		const FVector2D Foot = Scr(F, Floor), Dot = bOut ? Foot : Scr(F, At.Z) - FVector2D(0.f, 10.f * U);
		Ink.Line(Foot, Dot, C, 1.5f * U);
		const float K = 7.f * U;
		if (bShip) { Ink.Tri(Dot + FVector2D(0.f, -K), Dot + FVector2D(K, K * 0.8f), Dot + FVector2D(-K, K * 0.8f), C, C, C); return; }
		Ink.Quad(Dot + FVector2D(0.f, -K), Dot + FVector2D(K, 0.f), Dot + FVector2D(0.f, K), Dot + FVector2D(-K, 0.f), C);
	};
	if (const AEyeTerraBase* Ship = AEyeTerraBase::Mine(this); Ship && !Ship->GetShipCenter().IsZero()) { Mark(Ship->GetShipCenter(), FLinearColor(0.4f, 1.f, 0.6f), true); }
	const FLinearColor Gold(1.f, 0.72f, 0.2f);
	EyePhone::FDest Goal;
	if (EyePhone::Resolve(P, (EyePhone::EKind)P->GetPhoneKind(), P->GetPhoneId(), Goal) && Goal.bWhere) { Mark(Goal.Where, Gold, false); }
	FVector Wp;
	FString WpL;
	if (const AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this); Bot && Bot->GetWaypoint(Wp, WpL)) { Mark(Wp, Gold, false); }
	if (bPin) { Mark(PinPos, FLinearColor(1.f, 0.35f, 0.9f), false); }
	TArray<EyeSquad::FPing> Pn;
	EyeSquad::Pings(P, Pn);
	for (const EyeSquad::FPing& Z : Pn) { Mark(Z.At, Z.Kind == EyeSquad::Foe ? FLinearColor(1.f, 0.25f, 0.15f) : FLinearColor(0.3f, 1.f, 1.f), false); }
	// io: la freccia, alla mia altezza
	{
		const FVector2D O(CX, CY), M = Scr(FVector2D::ZeroVector, Me.Z);
		if ((O - M).SizeSquared() > FMath::Square(4.f * U)) { Ink.Line(O, M, FLinearColor(1, 1, 1, 0.8f), 1.5f * U); Ink.Disc(O, 3.f * U, 2.f * U, FLinearColor::White, FLinearColor::White, 6); }
		const float K = 9.f * U;
		const FVector2D A = M + FVector2D(0.f, -K), B = M + FVector2D(K * 0.7f, K * 0.7f), C = M + FVector2D(0.f, K * 0.3f), D = M + FVector2D(-K * 0.7f, K * 0.7f);
		Ink.Tri(A, B, C, FLinearColor::White, FLinearColor::White, FLinearColor::White);
		Ink.Tri(A, C, D, FLinearColor::White, FLinearColor::White, FLinearColor::White);
	}
	}
	FCanvasTriangleItem Item(Ink.T, GWhiteTexture);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);

	// i punti della Conquista, con la lettera
	if (const EyeFrontline::FGraph* G = EyeFrontline::On(this) ? EyeFrontline::GraphOf(this, EyeFrontline::Here(EyeNet::LocalSurvivor(this))) : nullptr)
	{
		if (const EyeConquest::FLayout* L = EyeConquest::Get(this))
		{
			for (int32 i = 0; i < G->Num; ++i)
			{
				const FVector At = L->Points[G->First + i].BarracksFeet();
				FVector2D F = Flat(At.X, At.Y);
				const bool bOut = F.Size() > 0.95f;
				if (bOut) { F = F.GetSafeNormal() * 0.95f; }
				const FVector2D D = Scr(F, Floor);
				const int32 Own = EyeConquest::PointOwner(this, G->First + i);
				const float K = (bOut ? 7.f : 10.f) * U;
				DrawRect(Own < 3 ? EyeConquest::SideColor(Own) : FLinearColor(0.35f, 0.35f, 0.35f), D.X - K, D.Y - K, K * 2.f, K * 2.f);
				Text(FString::Chr(L->Points[G->First + i].Letter), D.X, D.Y - K, FLinearColor::Black, K / 22.f, true);
			}
		}
	}
	// il nord e la scala
	{
		const FVector2D N = Scr(FVector2D(Sn, Cs) * 1.04f, Floor);
		DrawRect(FLinearColor(0.01f, 0.04f, 0.05f, 0.85f), N.X - 9.f * U, N.Y - 10.f * U, 18.f * U, 20.f * U);
		Text(TEXT("N"), N.X, N.Y - 10.f * U, Holo, 0.5f * U, true);
	}
	Text(bBelow ? FString(TEXT("SOTTOTERRA")) : FString::Printf(TEXT("%.0f m"), Range / 100.f), CX, CY + R * Tilt + 8.f * U, Holo, 0.42f * U, true);
	Cost += FPlatformTime::Seconds() - T0;
	++CostN;
	if (bTestAll || FParse::Param(FCommandLine::Get(), TEXT("EyeMappaTest")))
	{
		static float Say = 0.f;
		if (Now > Say)
		{
			Say = Now + 4.f;
			int32 Kinds[5] = {};
			for (const FBlip& B : Blips) { if (!B.bAlly) { ++Kinds[FMath::Min<int32>(B.Sign, 4)]; } }
			UE_LOG(LogTemp, Display, TEXT("EyeMappa: %d blocchi, %d triangoli, %.3f ms, nemici visti %d (occhio %d aureola %d insetto %d teschio %d artigli %d), segni %d, raggio %.0f m, sottoterra %d"),
				Blocks.Num(), Ink.T.Num(), Cost / FMath::Max(1, CostN) * 1000.0, Foes, Kinds[0], Kinds[1], Kinds[2], Kinds[3], Kinds[4], Blips.Num(), Range / 100.f, bBelow ? 1 : 0);
			Cost = 0.0;
			CostN = 0;
		}
	}
}

// PROVA -EyeMappaTest: un nemico per simbolo attorno, uno in alto e uno sotto; prima solo quelli visti davvero, poi tutti
void AEyeTerraHUD::MiniMapTest(AEyeSurvivor* P)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeMappaTest"));
	static float T = 0.f;
	static int32 Step = 0;
	if (!bOn || !P->IsReady() || P->IsDead()) { return; }
	T += GetWorld()->GetDeltaSeconds();
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Mappa_%s"), N), true, false); };
	auto Next = [&](float At) { if (T > At) { ++Step; return true; } return false; };
	const FVector Me = P->GetActorLocation();
	const FRotator Y(0.f, P->GetView().Yaw, 0.f);
	switch (Step)
	{
	case 0:
		if (Next(8.f))
		{
			P->bGodMode = true;
			EyeMini::Mode = 0;
			AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
			const FVector Spots[] = { FVector(2500, 900, 30), FVector(3000, -1500, 1500), FVector(-1800, 2200, 30), FVector(-2500, -2600, -900), FVector(1200, -500, 30) };
			for (int32 i = 0; D && i < 5; ++i)
			{
				AEyeTerraEnemy* E = D->SpawnEnemy(i == 4 ? EEyeEnemyKind::Spider : EEyeEnemyKind::Bandit, Me + Y.RotateVector(Spots[i]));
				if (!E) { continue; }
				if (i < 4) { E->MakeSoldier(i % 3, false); }
				E->DebugCalm();
			}
		}
		break;
	case 1: EyeMini::bTestAll = true; if (Next(8.5f)) { Shot(TEXT("2_tutti")); } break;
	case 2: if (Next(10.f)) { EyeMini::bTestAll = false; } break;
	case 3: if (Next(14.f)) { Shot(TEXT("1_visti")); } break;
	case 4: if (Next(15.f)) { EyeMini::Mode = 1; } break;
	case 5: if (Next(18.f)) { Shot(TEXT("3_grande")); } break;
	case 6: if (Next(19.f)) { EyeMini::Mode = 0; if (AEyeVehicle* V = AEyeVehicle::Spawn(GetWorld(), EEyeVehicleKind::Jeep, Me + Y.RotateVector(FVector(500.f, 0.f, 20.f)), Y.Yaw)) { V->Enter(P); } } break;
	case 7: if (Next(25.f)) { Shot(TEXT("4_mezzo")); } break;
	case 8: if (Next(27.f)) { FGenericPlatformMisc::RequestExit(false); } break;
	default: break;
	}
}
