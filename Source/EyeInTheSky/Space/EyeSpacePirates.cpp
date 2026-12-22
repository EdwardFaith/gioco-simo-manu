#include "Space/EyeSpacePirates.h"
#include "EngineUtils.h"
#include "Net/EyeAvatar.h"
#include "Net/EyeNetTypes.h"
#include "Space/EyeTerraSpace.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeShipLanding.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Core/EyeAssets.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeWar.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "Net/EyeNet.h"
#include "Terra/EyeTerraDirector.h"

using namespace EyeTerra;

namespace
{
	constexpr float VS = EyeTerra::VoxelSize;
	constexpr float PirateBallSpeed = 6000.f;

	// (Claude di Simo) in rete
	namespace PirateNet
	{
		/** Il colpo e' mio (il mio giocatore, o una cosa sua)? */
		bool IsLocalCause(const AActor* By)
		{
			if (!By) { return false; }
			const APawn* Pw = Cast<APawn>(By);
			if (!Pw) { Pw = Cast<APawn>(By->GetOwner()); }
			if (!Pw) { Pw = By->GetInstigator(); }
			if (Pw && !Pw->IsLocallyControlled() && Cast<APawn>(Pw->GetOwner())) { Pw = Cast<APawn>(Pw->GetOwner()); }
			return Pw && Pw->IsLocallyControlled();
		}
		int32 NextNetId = 0;
	}
}

// ===========================================================================
// La nave pirata
// ===========================================================================

AEyeSpacePirateShip::AEyeSpacePirateShip()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FIntVector AEyeSpacePirateShip::ShipToCell(int32 X, int32 Y, int32 Z) const
{
	if (Dir > 0)
	{
		return FIntVector(Origin.X - Len / 2 + X, Origin.Y - Wid / 2 + Y, Origin.Z + Z);
	}
	return FIntVector(Origin.X + Len / 2 - X - 1, Origin.Y + Wid / 2 - Y - 1, Origin.Z + Z);
}

FVector AEyeSpacePirateShip::ToWorld(const FVector& S) const
{
	if (bDockedNow)
	{
		// agganciata: e' parte della nave-casa (si muove e gira con lei)
		if (const AEyeTerraBase* B = AEyeTerraBase::Get(this)) { return B->FlyPoint(B->ShipPoint(ToHomeLocal(S))); }
	}
	const FVector C = Dir > 0
		? FVector(Origin.X - Len / 2 + S.X, Origin.Y - Wid / 2 + S.Y, Origin.Z + S.Z)
		: FVector(Origin.X + Len / 2 - S.X, Origin.Y + Wid / 2 - S.Y, Origin.Z + S.Z);
	return C * VS + Offset;
}

FVector AEyeSpacePirateShip::ToShip(const FVector& World) const
{
	FVector Docked;
	if (bDockedNow && HomeLocalToShip(World, Docked)) { return Docked; }
	const FVector C = (World - Offset) / VS;
	if (Dir > 0)
	{
		return FVector(C.X - Origin.X + Len / 2, C.Y - Origin.Y + Wid / 2, C.Z - Origin.Z);
	}
	return FVector(Origin.X + Len / 2 - C.X, Origin.Y + Wid / 2 - C.Y, C.Z - Origin.Z);
}

// --- arrembaggio-megazord: la nave pirata messa nel posto del megazord, ponte allineato a quello della nave-casa ---
FVector AEyeSpacePirateShip::ToHomeLocal(const FVector& S) const
{
	// x: centrata sui 60 della nave-casa; y: centrata nei 20 del posto; z: il ponte (DeckZ) sul ponte di coperta (15)
	return FVector(S.X - 2.f, S.Y + 2.f + AEyeTerraBase::DockOffsetY(FMath::Max(DockSlot, 0)), S.Z + 6.f);
}

bool AEyeSpacePirateShip::HomeLocalToShip(const FVector& World, FVector& OutS) const
{
	const AEyeTerraBase* B = AEyeTerraBase::Get(this);
	if (!B) { return false; }
	// ShipPoint e' affine: P = A + (d, d, 1) * U * VS
	const FVector A = B->ShipPoint(FVector::ZeroVector);
	const float D = (B->ShipPoint(FVector(1.f, 0.f, 0.f)).X - A.X) >= 0.f ? 1.f : -1.f;
	const FVector P = B->FlyLocal(World) - A;
	const FVector U(P.X * D / VS, P.Y * D / VS, P.Z / VS);
	OutS = FVector(U.X + 2.f, U.Y - 2.f - AEyeTerraBase::DockOffsetY(FMath::Max(DockSlot, 0)), U.Z - 6.f);
	return true;
}

void AEyeSpacePirateShip::Put(int32 X, int32 Y, int32 Z, uint8 B)
{
	if (B == Air)
	{
		Cells.Remove(ShipToCell(X, Y, Z));
	}
	else
	{
		Cells.Add(ShipToCell(X, Y, Z), B);
	}
}

FVector AEyeSpacePirateShip::GetCenter() const
{
	return ToWorld(FVector(Len * 0.5f, Wid * 0.5f, DeckZ));
}

bool AEyeSpacePirateShip::ContainsFeet(const FVector& Feet) const
{
	const FVector S = ToShip(Feet);
	return S.X >= -2.f && S.X <= Len + 7.f && S.Y >= -2.f && S.Y <= Wid + 2.f && S.Z >= -1.f && S.Z <= DeckZ + 26.f;
}

FVector AEyeSpacePirateShip::DeckPoint(float X, float Y) const
{
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	for (int32 Z = DeckZ + 2; Z >= 0; --Z)
	{
		if (Cells.Contains(ShipToCell(IX, IY, Z)) && !Cells.Contains(ShipToCell(IX, IY, Z + 1)) && !Cells.Contains(ShipToCell(IX, IY, Z + 2)))
		{
			return ToWorld(FVector(X, Y, Z + 1));
		}
	}
	return ToWorld(FVector(X, Y, DeckZ));
}

bool AEyeSpacePirateShip::IsWalkable(float X, float Y) const
{
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	for (int32 Z = DeckZ - 1; Z <= DeckZ; ++Z)
	{
		if (Cells.Contains(ShipToCell(IX, IY, Z)) && !Cells.Contains(ShipToCell(IX, IY, Z + 1)) && !Cells.Contains(ShipToCell(IX, IY, Z + 2)) && !Cells.Contains(ShipToCell(IX, IY, Z + 3)))
		{
			return true;
		}
	}
	return false;
}

float AEyeSpacePirateShip::SideFacing(const FVector& World) const
{
	return ToShip(World).Y < Wid * 0.5f ? 2.5f : Wid - 2.5f;
}

bool AEyeSpacePirateShip::HitsHull(const FVector& P) const
{
	return Cells.Contains(AEyeVoxelWorld::ToVoxel(P - Offset));
}

// ---------------------------------------------------------------------------
// Costruzione
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::Setup(int32 InDir, int32 InSide, const FVector& Center, int32 Seed, bool bInCruiser)
{
	Dir = InDir >= 0 ? 1 : -1;
	Side = InSide >= 0 ? 1 : -1;
	bCruiser = bInCruiser;
	NetSeed = Seed;   // (Claude di Simo) in rete: chi entra costruisce la stessa nave
	if (bCruiser)
	{
		// l'INCROCIATORE: 64 m di scafo, 18 di larghezza, con piazzole sul ponte dove si atterra
		Len = 128; Wid = 36; DeckZ = 10;
		Health = MaxHealth = 240.f;
	}
	Offset = Center - FVector(Origin.X, Origin.Y, Origin.Z + DeckZ) * VS;
	Build(Seed);

	Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetAbsolute(true, true, true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->bNeverDistanceCull = true;
	Mesh->RegisterComponent();
	Mesh->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // il disegno segue la nave
	Mesh->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta sulla nave
	Remesh();

	Label = NewObject<UTextRenderComponent>(this);
	Label->SetupAttachment(RootComponent);
	Label->SetAbsolute(true, true, true);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(260.f);
	Label->SetTextRenderColor(FColor(255, 70, 40));
	Label->RegisterComponent();

	Lantern = NewObject<UPointLightComponent>(this);
	Lantern->SetupAttachment(RootComponent);
	Lantern->SetAbsolute(true, true, true);
	Lantern->SetIntensity(60000.f);
	Lantern->SetAttenuationRadius(3500.f);
	Lantern->SetLightColor(FLinearColor(1.f, 0.35f, 0.15f));
	Lantern->SetCastShadows(false);
	Lantern->RegisterComponent();

	SpawnCrew();
}

void AEyeSpacePirateShip::Build(int32 Seed)
{
	FRandomStream R(Seed);
	Cells.Reset();
	const float Mid = Wid * 0.5f;
	// la sagoma: mezza larghezza a una x e a una quota (si stringe verso la prua e verso la chiglia)
	auto HalfW = [&](int32 X, int32 Z) -> float
	{
		float H = Mid - 0.3f;
		const int32 BowLen = bCruiser ? 34 : 18;   // quanto si stringe la prua
		if (X > Len - BowLen) { H *= 1.f - FMath::Pow((X - (Len - BowLen)) / float(BowLen), 1.6f) * 0.88f; }
		if (X < 3) { H *= 0.88f; }
		const float T = FMath::Clamp(Z / float(DeckZ - 1), 0.f, 1.f);
		return H * (0.35f + 0.65f * FMath::Pow(T, 0.55f));
	};
	auto Inside = [&](int32 X, int32 Y, int32 Z) -> bool
	{
		if (X < 0 || X >= Len || Z < 0 || Z >= DeckZ) { return false; }
		if (Z < 2 && (X < 4 || X > Len - 10)) { return false; }   // la chiglia sale a poppa e a prua
		return FMath::Abs(Y + 0.5f - Mid) <= HalfW(X, Z);
	};

	// --- lo scafo: un guscio (ruggine, una fascia d'ossa, la chiglia d'acciaio) ---
	for (int32 X = 0; X < Len; ++X)
	{
		for (int32 Y = 0; Y < Wid; ++Y)
		{
			for (int32 Z = 0; Z < DeckZ; ++Z)
			{
				if (!Inside(X, Y, Z)) { continue; }
				const bool bShell = Z == DeckZ - 1 || !Inside(X + 1, Y, Z) || !Inside(X - 1, Y, Z) || !Inside(X, Y + 1, Z) || !Inside(X, Y - 1, Z) || !Inside(X, Y, Z - 1);
				if (!bShell) { continue; }
				uint8 B = RustMetal;
				if (Z == DeckZ - 1) { B = Plank; }
				else if (Z == DeckZ - 3) { B = Bone; }
				else if (Z <= 1) { B = Steel; }
				else if (R.FRand() < 0.18f) { B = ScrapWall; }
				Put(X, Y, Z, B);
			}
		}
	}
	// --- le murate (parapetto) sul bordo del ponte; un varco per lato in mezzo, per l'arrembaggio ---
	for (int32 X = 0; X < Len; ++X)
	{
		for (int32 Y = 0; Y < Wid; ++Y)
		{
			if (!Inside(X, Y, DeckZ - 1)) { continue; }
			const bool bEdge = !Inside(X + 1, Y, DeckZ - 1) || !Inside(X - 1, Y, DeckZ - 1) || !Inside(X, Y + 1, DeckZ - 1) || !Inside(X, Y - 1, DeckZ - 1);
			if (bEdge && !(X >= Len / 2 - 3 && X <= Len / 2 + 1))
			{
				Put(X, Y, DeckZ, Rail);
			}
		}
	}
	if (bCruiser)
	{
		// --- INCROCIATORE: il ponte e' tutto piano. Due PIAZZOLE di atterraggio (bordo rosso, fondo d'acciaio), la torre di
		// comando a poppa con le finestre, l'antenna, i cannoni sui fianchi ---
		GunXs = { 32.f, 46.f, 60.f, 74.f, 88.f, 102.f };
		const int32 Pads[2] = { Len * 36 / 100, Len * 66 / 100 };
		for (int32 P = 0; P < 2; ++P)
		{
			for (int32 X = Pads[P] - 10; X <= Pads[P] + 10; ++X)
			{
				for (int32 Y = int32(Mid) - 10; Y <= int32(Mid) + 10; ++Y)
				{
					if (!Inside(X, Y, DeckZ - 1)) { continue; }
					const bool bRim = X == Pads[P] - 10 || X == Pads[P] + 10 || Y == int32(Mid) - 10 || Y == int32(Mid) + 10;
					const bool bMark = (X == Pads[P] && FMath::Abs(Y - int32(Mid)) <= 5) || (Y == int32(Mid) && FMath::Abs(X - Pads[P]) <= 5);   // la croce al centro
					Put(X, Y, DeckZ - 1, bRim ? NeonRed : (bMark ? ConsoleLit : Steel));
				}
			}
		}
		const int32 TX0 = 8, TX1 = 22, TY0 = int32(Mid) - 6, TY1 = int32(Mid) + 5;
		for (int32 X = TX0; X <= TX1; ++X)
		{
			for (int32 Y = TY0; Y <= TY1; ++Y)
			{
				const bool bWall = X == TX0 || X == TX1 || Y == TY0 || Y == TY1;
				for (int32 Z = DeckZ; Z <= DeckZ + 6; ++Z)
				{
					uint8 B = Air;
					if (bWall)
					{
						B = (Z == DeckZ + 3 || Z == DeckZ + 4) && (X + Y) % 4 != 0 ? ConsoleLit : Steel;   // la fascia di finestre
						if (X == TX1 && Y >= int32(Mid) - 1 && Y <= int32(Mid) && Z <= DeckZ + 3) { B = Air; }   // la porta, verso prua
					}
					Put(X, Y, Z, B);
				}
				Put(X, Y, DeckZ + 7, Steel);
			}
		}
		// dentro la torre: le consolle contro la parete di poppa, la poltrona del comandante, una lampada
		for (int32 Y = TY0 + 1; Y <= TY1 - 1; ++Y) { Put(TX0 + 1, Y, DeckZ, (Y % 2) ? ConsoleLit : Electronics); Put(TX0 + 1, Y, DeckZ + 1, Electronics); }
		Put(TX0 + 4, int32(Mid) - 1, DeckZ, Sofa); Put(TX0 + 4, int32(Mid), DeckZ, Sofa); Put(TX0 + 3, int32(Mid) - 1, DeckZ + 1, Sofa); Put(TX0 + 3, int32(Mid), DeckZ + 1, Sofa);
		Put((TX0 + TX1) / 2, int32(Mid), DeckZ + 6, Lamp);
		// l'antenna sul tetto e la bandiera
		for (int32 Z = DeckZ + 8; Z <= DeckZ + 16; ++Z) { Put(TX0 + 4, int32(Mid), Z, Steel); }
		Put(TX0 + 4, int32(Mid), DeckZ + 17, NeonRed); Put(TX0 + 3, int32(Mid), DeckZ + 17, NeonRed);
		// i cannoni: tre blocchi d'acciaio sul bordo di ogni fianco
		for (float GX : GunXs)
		{
			const int32 X = int32(GX);
			for (int32 s = 0; s < 2; ++s)
			{
				int32 Y = s == 0 ? 0 : Wid - 1;
				while (!Inside(X, Y, DeckZ - 1) && Y > 0 && Y < Wid - 1) { Y += s == 0 ? 1 : -1; }
				Put(X, Y, DeckZ, Steel);
				Put(X, s == 0 ? Y + 1 : Y - 1, DeckZ, Steel);
				Put(X, s == 0 ? Y + 1 : Y - 1, DeckZ + 1, Steel);
				Put(X, s == 0 ? Y - 1 : Y + 1, DeckZ, Steel);
			}
		}
	}
	else
	{
	GunXs = { 18.f, 26.f, 37.f, 45.f };
	// --- il castello di poppa: la cabina del capitano, finestre rosse ---
	const int32 CabX0 = 1, CabX1 = 12;
	for (int32 X = CabX0; X <= CabX1; ++X)
	{
		for (int32 Y = 0; Y < Wid; ++Y)
		{
			if (!Inside(X, Y, DeckZ - 1)) { continue; }
			const bool bWall = X == CabX0 || X == CabX1 || !Inside(X, Y + 1, DeckZ - 1) || !Inside(X, Y - 1, DeckZ - 1);
			for (int32 Z = DeckZ; Z <= DeckZ + 4; ++Z)
			{
				uint8 B = Air;
				if (bWall)
				{
					B = ScrapWall;
					if (Z == DeckZ + 2 && (X % 3 == 1 || X == CabX0)) { B = NeonRed; }
					if (X == CabX1 && FMath::Abs(Y + 0.5f - Mid) < 1.6f && Z <= DeckZ + 2) { B = Air; }   // la porta
				}
				Put(X, Y, Z, B);
			}
			Put(X, Y, DeckZ + 5, Plank);
			if (bWall) { Put(X, Y, DeckZ + 6, Rail); }
		}
	}
	Put(CabX0 + 1, 1, DeckZ + 7, Lamp);
	Put(CabX0 + 1, Wid - 2, DeckZ + 7, Lamp);
	// dentro la cabina: un forziere d'oro e due casse
	Put(CabX0 + 2, int32(Mid), DeckZ, EyeTerra::Gold);
	Put(CabX0 + 2, int32(Mid) - 1, DeckZ, EyeTerra::Gold);
	Put(CabX0 + 3, 2, DeckZ, GoodsRed);
	Put(CabX0 + 3, Wid - 3, DeckZ, GoodsYellow);

	// --- il castello di prua: un gradino piu' su ---
	for (int32 X = Len - 13; X < Len; ++X)
	{
		for (int32 Y = 0; Y < Wid; ++Y)
		{
			if (Inside(X, Y, DeckZ - 1) && !Cells.Contains(ShipToCell(X, Y, DeckZ))) { Put(X, Y, DeckZ, Plank); }
		}
	}
	// lo sperone: un corno d'osso davanti alla prua
	for (int32 i = 0; i < 7; ++i)
	{
		const int32 Z = DeckZ - 2 + i / 3;
		Put(Len - 1 + i, int32(Mid), Z, Bone);
		if (i < 3) { Put(Len - 1 + i, int32(Mid) - 1, Z, Bone); }
	}
	Put(Len - 3, int32(Mid), DeckZ + 1, Lamp);

	// --- due alberi, i pennoni e le vele con l'Occhio dipinto ---
	const int32 MastX[2] = { 23, 43 };
	for (int32 m = 0; m < 2; ++m)
	{
		const int32 MX = MastX[m];
		const int32 Top = DeckZ + (m == 0 ? 22 : 19);
		for (int32 Z = DeckZ; Z <= Top; ++Z) { Put(MX, int32(Mid), Z, Bark); }
		for (int32 Z = Top + 1; Z <= Top + 2; ++Z) { Put(MX, int32(Mid), Z, NeonRed); Put(MX - 1, int32(Mid), Z, NeonRed); }   // la bandiera
		const int32 YardLo = DeckZ + 6, YardHi = Top - 2;
		for (int32 Y = 1; Y < Wid - 1; ++Y)
		{
			Put(MX, Y, YardLo, Bark);
			Put(MX, Y, YardHi, Bark);
		}
		const float CY = Mid, CZ = (YardLo + YardHi) * 0.5f;
		for (int32 Y = 1; Y < Wid - 1; ++Y)
		{
			for (int32 Z = YardLo + 1; Z < YardHi; ++Z)
			{
				const float D = FVector2D(Y + 0.5f - CY, (Z + 0.5f - CZ) * 1.25f).Size();
				uint8 B = (R.FRand() < 0.06f) ? Air : Cloth;   // vele strappate
				if (D < 1.3f) { B = NeonRed; }
				else if (D < 2.4f) { B = Iris; }
				else if (D < 4.4f) { B = Bone; }
				Put(MX + 1, Y, Z, B);
			}
		}
	}
	// --- i cannoni: quattro per fianco, canne d'acciaio che sporgono dalla murata ---
	for (int32 g = 0; g < GunXs.Num(); ++g)
	{
		const int32 X = int32(GunXs[g]);
		for (int32 s = 0; s < 2; ++s)
		{
			int32 Y = s == 0 ? 0 : Wid - 1;
			while (!Inside(X, Y, DeckZ - 1) && Y > 0 && Y < Wid - 1) { Y += s == 0 ? 1 : -1; }
			Put(X, Y, DeckZ, Steel);
			Put(X, s == 0 ? Y - 1 : Y + 1, DeckZ, Steel);
			Put(X, s == 0 ? Y + 1 : Y - 1, DeckZ, Steel);
		}
	}
	// carico sul ponte
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 X = R.RandRange(15, Len - 16);
		const int32 Y = R.RandRange(3, Wid - 4);
		if (X >= 28 && X <= 34) { continue; }
		if (!Cells.Contains(ShipToCell(X, Y, DeckZ))) { Put(X, Y, DeckZ, R.RandBool() ? GoodsBlue : GoodsYellow); }
	}
	}   // fine della parte solo delle navi pirata (il castello, i pennoni, i cannoni)

	// --- (Edward) GLI INTERNI: sottocoperta, dalla botola a meta' ponte: la sala macchine a poppa, le brande e la mensa nel
	// mezzo, l'armeria a prua. Si cammina sul pavimento di assi (z 3); le paratie hanno una porta alta 4 blocchi.
	// Le misure sono in proporzione alla lunghezza (nave pirata 64 voxel, incrociatore 128) ---
	{
		const int32 FloorZ = 2, MidY = int32(Mid), HatchX0 = bCruiser ? 78 : Len / 2 - 2, StairLen = DeckZ - 4;
		const int32 B1 = Len * 14 / 64, B2 = Len * 48 / 64;   // le due paratie
		// il bordo dello scafo a quella quota: dove stanno le brande, i tubi e le rastrelliere
		auto Edge = [&](int32 X, int32 Z, int32& Lo, int32& Hi)
		{
			Lo = -1; Hi = -1;
			for (int32 Y = 0; Y < Wid; ++Y) { if (Inside(X, Y, Z)) { if (Lo < 0) { Lo = Y; } Hi = Y; } }
		};
		auto Fill = [&](int32 X, int32 Y, int32 Z, uint8 B)
		{
			if (Inside(X, Y, Z) && !Cells.Contains(ShipToCell(X, Y, Z))) { Put(X, Y, Z, B); }
		};
		for (int32 X = 0; X < Len; ++X)
		{
			for (int32 Y = 0; Y < Wid; ++Y) { if (Inside(X, Y, FloorZ + 1)) { Fill(X, Y, FloorZ, Plank); } }
		}
		// la botola nel ponte e la scala che scende verso prua (ogni gradino un blocco piu' in basso)
		for (int32 X = HatchX0; X <= HatchX0 + StairLen; ++X) { Put(X, MidY - 1, DeckZ - 1, Air); Put(X, MidY, DeckZ - 1, Air); }
		for (int32 I = 0; I < StairLen; ++I)
		{
			for (int32 Z = FloorZ + 1; Z <= DeckZ - 2 - I; ++Z) { Put(HatchX0 + I, MidY - 1, Z, Plank); Put(HatchX0 + I, MidY, Z, Plank); }
		}
		// le paratie (poppa/mezzo e mezzo/prua) con la porta in mezzo
		for (int32 X : { B1, B2 })
		{
			for (int32 Y = 0; Y < Wid; ++Y) { for (int32 Z = FloorZ + 1; Z <= DeckZ - 2; ++Z) { Fill(X, Y, Z, ScrapWall); } }
			for (int32 Z = FloorZ + 1; Z <= FloorZ + 4; ++Z) { Put(X, MidY - 1, Z, Air); Put(X, MidY, Z, Air); }
		}
		// SALA MACCHINE (x 4..13): il nucleo, i tubi lungo i fianchi, le consolle
		for (int32 Z = FloorZ + 1; Z <= FloorZ + 3; ++Z) { for (int32 X = 8; X <= 9; ++X) { Put(X, MidY - 1, Z, Ember); Put(X, MidY, Z, Ember); } }
		for (int32 X = 5; X <= B1 - 2; ++X)
		{
			int32 Lo, Hi;
			Edge(X, FloorZ + 2, Lo, Hi);
			if (Lo < 0) { continue; }
			Fill(X, Lo + 1, FloorZ + 1, Pipe); Fill(X, Hi - 1, FloorZ + 1, Pipe);
			Fill(X, Lo + 1, FloorZ + 2, (X % 2) ? ConsoleLit : Electronics); Fill(X, Hi - 1, FloorZ + 2, (X % 2) ? Electronics : ConsoleLit);
		}
		// BRANDE (lungo i fianchi) E MENSA (a prua della scala)
		for (int32 X = B1 + 3; X < B2 - 3; X += 4)
		{
			int32 Lo, Hi;
			Edge(X, FloorZ + 2, Lo, Hi);
			if (Lo < 0) { continue; }
			for (int32 Y : { Lo + 1, Hi - 1 }) { Fill(X, Y, FloorZ + 1, Cloth); Fill(X + 1, Y, FloorZ + 1, Cloth); Fill(X + 1, Y, FloorZ + 2, Bone); }
		}
		for (int32 X = B2 - 9; X <= B2 - 7; ++X)
		{
			Fill(X, MidY - 1, FloorZ + 2, Plank); Fill(X, MidY, FloorZ + 2, Plank);
			if (X != B2 - 8) { Fill(X, MidY - 1, FloorZ + 1, Bark); Fill(X, MidY, FloorZ + 1, Bark); }
		}
		// ARMERIA E BOTTINO (oltre la seconda paratia): rastrelliere d'acciaio ai lati, casse e un mucchio d'oro in fondo
		for (int32 X = B2 + 2; X <= FMath::Min(Len - 6, B2 + 10); ++X)
		{
			int32 Lo, Hi;
			Edge(X, FloorZ + 3, Lo, Hi);
			if (Lo >= 0 && Hi - Lo > 4)
			{
				for (int32 Z = FloorZ + 1; Z <= FloorZ + 3; ++Z) { Fill(X, Lo + 1, Z, Steel); Fill(X, Hi - 1, Z, Steel); }
				Fill(X, Lo + 1, FloorZ + 4, (X % 2) ? NeonRed : Steel); Fill(X, Hi - 1, FloorZ + 4, (X % 2) ? Steel : NeonRed);
			}
		}
		for (int32 I = 0; I < 5; ++I) { Fill(B2 + 4 + I * 2, MidY - 1, FloorZ + 1, (I % 2) ? GoodsRed : GoodsBlue); Fill(B2 + 4 + I * 2, MidY, FloorZ + 1, (I % 2) ? GoodsYellow : GoodsRed); }
		Fill(B2 + 11, MidY - 1, FloorZ + 1, EyeTerra::Gold); Fill(B2 + 11, MidY, FloorZ + 1, EyeTerra::Gold); Fill(B2 + 11, MidY, FloorZ + 2, EyeTerra::Gold);
		// le lampade appese al soffitto (non sopra la scala)
		for (int32 X = 8; X < Len - 6; X += 5) { for (int32 Y : { MidY - 3, MidY + 2 }) { Fill(X, Y, DeckZ - 2, Lamp); } }
	}
    if (bCruiser)
    {
        // Six clear lanes, double tread and level approaches on both decks.
        for (int32 X=75;X<=93;++X)
        for (int32 Y=15;Y<=20;++Y)
        {
            for (int32 Z=3;Z<=DeckZ+5;++Z) { Put(X,Y,Z,Air); }
            Put(X,Y,2,Steel);
            const int32 Last=X<78?DeckZ-1:(X<90?DeckZ-2-(X-78)/2:2);
            for (int32 Z=3;Z<=Last;++Z) { Put(X,Y,Z,Z==Last && (Y==15||Y==20)?Hazard:Steel); }
            if (X>=90) { Put(X,Y,DeckZ-1,Hull); }
        }
        for (int32 X=78;X<90;++X)
        for (int32 Y:{14,21})
        {
            Put(X,Y,DeckZ-1,X%4==0?Lamp:Hazard);
            Put(X,Y,DeckZ,Rail);
        }
        for (int32 X:{28,96})
        for (int32 Y=15;Y<=20;++Y)
        for (int32 Z=3;Z<=7;++Z) { Put(X,Y,Z,Air); }
    }
}

void AEyeSpacePirateShip::Remesh()
{
	if (!Mesh)
	{
		return;
	}
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	static const FIntVector Dirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	for (const TPair<FIntVector, uint8>& It : Cells)
	{
		const FIntVector C = It.Key;
		FLinearColor Col = BlockColor(It.Value);
		Col.A = Block(It.Value).Emissive;
		const FVector2D UV(BlockPattern(It.Value), 0.0);
		for (const FIntVector& D : Dirs)
		{
			if (Cells.Contains(C + D)) { continue; }
			const FVector N(D);
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 sgn = D.X + D.Y + D.Z;
			const int32 V0 = Verts.Num();
			// Pannelli dipinti direttamente sulla faccia del voxel. La cornice,
			// i led e la griglia spariscono nello stesso remesh del blocco.
			const uint8 Surface = It.Value & 0x7F;
			const bool bDisplay = bCapital && d != 2 && (Surface==ScreenBlue || Surface==Electronics || Surface==ConsoleLit);
			const bool bPanel = bCapital && d!=2 && (Surface==Hull || Surface==Steel || Surface==MarbleGold || Surface==Chitin);
			FLinearColor FaceColor = Col;
			if (bPanel)
			{
				const float Shade = 0.79f + 0.045f * ((C.X*13+C.Y*7+C.Z*3+1)&7);
				FaceColor.R *= Shade; FaceColor.G *= Shade; FaceColor.B *= Shade;
			}
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = C[d] + (sgn > 0 ? 1 : 0);
				P[u] = C[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = C[v] + (k >= 2 ? 1 : 0);
				Verts.Add(P * VS);
				Normals.Add(N);
				Colors.Add(FaceColor);
				UVs.Add(UV);
			}
			if (sgn > 0) { Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
			if (bDisplay || (bPanel && (C.X+C.Y+C.Z)%3==0))
			{
				const FLinearColor Guide = Faction==0 ? FLinearColor(1.f,0.12f,0.025f,1.8f) :
					(Faction==1 ? FLinearColor(1.f,0.74f,0.18f,1.5f) : FLinearColor(0.13f,0.94f,0.52f,1.7f));
				const FLinearColor Ink(0.009f,0.019f,0.034f,0.f);
				auto Strip = [&](float A,float B,float Width,float Height,const FLinearColor& Tint,float Bias)
				{
					const int32 BaseVertex = Verts.Num();
					for (int32 K=0;K<4;++K)
					{
						FVector Q(C);
						Q[d] += (sgn>0 ? 1.f:0.f)+sgn*Bias;
						Q[1-d] += A + ((d==0 ? K==1 || K==2 : K>=2) ? Width:0.f);
						Q.Z += B + ((d==0 ? K>=2 : K==1 || K==2) ? Height:0.f);
						Verts.Add(Q*VS); Normals.Add(N); Colors.Add(Tint); UVs.Add(FVector2D::ZeroVector);
					}
					const int32 I=BaseVertex;
					if (sgn>0) { Tris.Append({I,I+3,I+1,I+1,I+3,I+2}); }
					else { Tris.Append({I,I+1,I+3,I+1,I+2,I+3}); }
				};
				if (bDisplay)
				{
					Strip(0.055f,0.08f,0.89f,0.84f,Ink,0.003f);
					Strip(0.12f,0.77f,0.76f,0.055f,Guide,0.007f);
					for (int32 Row=0;Row<4;++Row)
					{
						Strip(0.12f,0.2f+Row*0.125f,0.17f+0.07f*((C.X+C.Y+3*Row)&7),0.035f,Guide,0.007f);
					}
					Strip(0.83f,0.2f,0.045f,0.42f,Guide,0.007f);
				}
				else
				{
					Strip(0.02f,0.06f,0.96f,0.032f,Ink,0.003f);
					Strip(0.08f,0.11f,0.19f,0.027f,Guide,0.004f);
				}
			}
		}
	}
	Mesh->ClearAllMeshSections();
	Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), false, false);
	Mesh->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // il disegno segue la nave
	Mesh->SetWorldLocation(Offset);
	bDirty = false;
	RemeshTimer = 0.12f;
}

// ---------------------------------------------------------------------------
// La ciurma
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::SpawnCrew()
{
	if (bCrewSpawned || !GetWorld())
	{
		return;
	}
	bCrewSpawned = true;
	TArray<FVector2D> Spots = { FVector2D(19.5f, 4.5f), FVector2D(27.5f, 11.5f), FVector2D(36.5f, 5.5f), FVector2D(40.5f, 10.5f), FVector2D(48.5f, 7.5f), FVector2D(14.5f, 8.f) };
	if (bCruiser)
	{
		// l'incrociatore: il comandante nella torre di comando (l'ultimo), il resto della ciurma sparsa sul ponte
		const float MidF = Wid * 0.5f;
		Spots = { FVector2D(30.5f, MidF - 9.f), FVector2D(30.5f, MidF + 9.f), FVector2D(50.5f, MidF - 12.f), FVector2D(50.5f, MidF + 12.f), FVector2D(66.5f, MidF - 8.f), FVector2D(66.5f, MidF + 8.f),
			FVector2D(80.5f, MidF - 12.f), FVector2D(80.5f, MidF + 12.f), FVector2D(98.5f, MidF - 6.f), FVector2D(98.5f, MidF + 6.f), FVector2D(14.5f, MidF) };
	}
	if (bCapital)
	{
		// (Claude di Simo) la corazzata: guardie nel corridoio, nelle stanze e in sala macchine; il comandante in plancia (l'ultimo)
		Spots = { FVector2D(36.5f, 14.5f), FVector2D(44.5f, 6.5f), FVector2D(44.5f, 23.5f), FVector2D(56.5f, 6.5f), FVector2D(64.5f, 23.5f), FVector2D(74.5f, 14.5f),
			FVector2D(84.5f, 7.5f), FVector2D(80.5f, 20.5f), FVector2D(97.5f, 8.5f), FVector2D(97.5f, 21.5f), FVector2D(108.5f, 15.f) };
	}
	if (bCruiser || bCapital)
    {
        if (EyeNet::IsClient(this)) { return; }
        AEyeTerraDirector* Director=AEyeTerraDirector::Get(this);
        if (!Director) { bCrewSpawned=false; return; }
        for (const FVector2D& Slot:Spots)
        {
            FVector P(Slot.X,Slot.Y,0);
            for (int32 K=1;K<=48 && !IsWalkable(P.X,P.Y);++K)
            {
                P=FVector(Slot.X+K%7-3,Slot.Y+K/7-3,0);
            }
            if (!IsWalkable(P.X,P.Y)) { continue; }
            if (auto* Soldier=Director->SpawnEnemy(EEyeEnemyKind::Bandit,DeckPoint(P.X,P.Y)))
            {
                Soldier->SetOwner(this);
                Soldier->AddTickPrerequisiteActor(this);
                Soldier->MakeSoldier(Faction,bFriendly);
                Soldier->SetHome(P,4.f);
                Soldier->SetPost(P,180,true);
                Soldier->Tags.AddUnique(TEXT("FieldUnit"));
                Soldier->NpcName=FString::Printf(TEXT("Guardia %s"),EyeFaction::Name(Faction));
                DeckSoldiers.Add(Soldier);
            }
        }
        return;
    }
    const int32 NCrew = Spots.Num();
	for (int32 i = 0; i < NCrew; ++i)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEyeSpacePirate* P = GetWorld()->SpawnActor<AEyeSpacePirate>(AEyeSpacePirate::StaticClass(), FTransform(ToWorld(FVector(Spots[i].X, Spots[i].Y, DeckZ))), Params);
		if (P)
		{
			P->Init(this, Spots[i], i == NCrew - 1);
			Crew.Add(P);
		}
	}
}

int32 AEyeSpacePirateShip::CrewAlive() const
{
    if (bCruiser || bCapital)
    {
        int32 Alive=0;
        if (EyeNet::IsClient(this))
        {
            // (Claude di Manu) chi e' entrato non ha la lista (la guarnigione la mette chi ospita): conta i soldati veri a bordo
            for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It) { if (!It->IsDead() && It->GetSoldierFaction()==Faction && ContainsFeet(It->GetActorLocation())) { ++Alive; } }
            return Alive;
        }
        for (const auto& Unit:DeckSoldiers) { if (Unit.IsValid() && !Unit->IsDead()) { ++Alive; } }
        return Alive;
    }
	int32 N = 0;
	for (const AEyeSpacePirate* P : Crew)
	{
		if (IsValid(P) && !P->IsDead()) { ++N; }
	}
	return N;
}

void AEyeSpacePirateShip::OnCrewDied(AEyeSpacePirate* Who, AActor* Killer)
{
	if (bCaptured || CrewAlive() > 0)
	{
		return;
	}
	AEyeSurvivor* P = Cast<AEyeSurvivor>(Killer);
	if (!P)
	{
		if (AEyeTerraSpace* S = AEyeTerraSpace::Get(this)) { P = S->GetPlayer(); }
	}
	if (!P || !ContainsFeet(P->GetActorLocation()))
	{
		return;   // la ciurma e' morta sotto le cannonate: niente arrembaggio, niente bottino
	}
	bCaptured = true;
	bDisabled = true;
	if (P->IsLocallyControlled()) { GiveLoot(P); }
	else
	{
		// (Claude di Simo) in rete l'ha presa chi e' entrato: il bottino lo prende lui sul suo (ClientSync); qui sparisce l'oro
		TArray<FIntVector> Gold2;
		for (const TPair<FIntVector, uint8>& C : Cells) { if ((C.Value & 0x7F) == EyeTerra::Gold) { Gold2.Add(C.Key); } }
		for (const FIntVector& C : Gold2) { RemoveCell(C); }
		bDirty = true;
	}
}

void AEyeSpacePirateShip::GiveLoot(AEyeSurvivor* To)
{
	FRandomStream R(GetUniqueID() * 31 + int32(Time * 10.f));
	const int32 K = bCapital ? 3 : 1;   // (Claude di Simo) la corazzata ha la stiva piena
	const int32 Teeth = R.RandRange(30, 60) * K;
	const int32 Pow = R.RandRange(3, 7) * K;
	const int32 Cry = R.RandRange(1, 3) * K;
	const int32 Scr = R.RandRange(6, 12) * K;
	const int32 Gld = R.RandRange(1, 3) * K;
	To->GiveItem(EyeItems::Teeth, Teeth);
	To->GiveItem(EyeItems::Powder, Pow);
	To->GiveItem(EyeItems::Crystals, Cry);
	To->GiveItem(EyeItems::Scrap, Scr);
	To->GiveItem(EyeItems::Gold, Gld);
	To->ShowMessage(FString(bCapital ? TEXT("CORAZZATA CONQUISTATA! ") : TEXT("NAVE CONQUISTATA! ")) + FString::Printf(TEXT("BOTTINO: %d DENTI D'ORO, %d ORO, %d POLVERE, %d CRISTALLI, %d ROTTAMI"), Teeth, Gld, Pow, Cry, Scr) + (bCapital ? TEXT(". ORA FAI SALTARE IL REATTORE") : TEXT("")), 6.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("coins"), 1.f); }
	// l'oro della cabina sparisce: e' nello zaino
	TArray<FIntVector> Gold2;
	for (const TPair<FIntVector, uint8>& C : Cells) { if ((C.Value & 0x7F) == EyeTerra::Gold) { Gold2.Add(C.Key); } }
	for (const FIntVector& C : Gold2) { RemoveCell(C); }
	bDirty = true;
}

void AEyeSpacePirateShip::OnBoarded()
{
	bBoarded = true;
	LeftTime = 0.f;
    if (bCruiser || bCapital) { return; }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("raider_shout"), GetCenter(), 1.f, 0.9f, 8000.f); }
}

// ---------------------------------------------------------------------------
// ARREMBAGGIO COME IL MEGAZORD: rampini, accosto, i blocchi entrano nella nave-casa
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::StartGrapple(int32 Slot)
{
	if (bGrapple || bDockedNow || bSinking || Slot < 0 || Slot > 1)
	{
		return;
	}
	DockSlot = Slot;
	bGrapple = true;
	GrappleT = 0.f;
	Vel = FVector::ZeroVector;
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play2D(TEXT("whistle"), 0.7f, 1.2f);
		S->Play(TEXT("metal_break"), GetCenter(), 0.8f, 1.3f, 9000.f);
	}
}

void AEyeSpacePirateShip::UpdateGrapple(float Dt)
{
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	if (!B || !B->CanDock())
	{
		// la nave-casa si posa o precipita: i rampini si strappano
		bGrapple = false;
		DockSlot = -1;
		return;
	}
	GrappleT += Dt;
	// dove deve andare il centro del ponte: il posto del megazord, accanto alla nave-casa
	const FVector Want = B->FlyPoint(B->ShipPoint(ToHomeLocal(FVector(Len * 0.5f, Wid * 0.5f, DeckZ))));
	const FVector Now = GetCenter();
	const float D = FVector::Dist(Want, Now);
	Offset += (Want - Now).GetClampedToMaxSize(FMath::Max(1500.f, D * 2.2f) * Dt);
	// le cime dei rampini, tese fra le due murate
	RopeFx -= Dt;
	if (RopeFx <= 0.f)
	{
		RopeFx = 0.12f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			for (const float X : { 14.f, 32.f, 50.f })
			{
				const FVector From = B->FlyPoint(B->ShipPoint(FVector(X - 2.f, DockSlot == 0 ? 0.f : 19.f, 16.f)));
				const FVector To = ToWorld(FVector(X, DockSlot == 0 ? Wid - 0.5f : 0.5f, DeckZ + 1.f));
				FX->Tracer(From, To, FLinearColor(0.5f, 0.35f, 0.2f), 9000.f, 4.f);
			}
		}
	}
	if (D < 80.f || GrappleT > 6.f)
	{
		// TOCCATI: i blocchi della nave pirata entrano nella nave-casa (come una nave del megazord)
		TMap<FIntVector, uint8> Source;
		for (const TPair<FIntVector, uint8>& C : Cells)
		{
			const FIntVector K = C.Key;
			const FIntVector S = Dir > 0
				? FIntVector(K.X - Origin.X + Len / 2, K.Y - Origin.Y + Wid / 2, K.Z - Origin.Z)
				: FIntVector(Origin.X + Len / 2 - 1 - K.X, Origin.Y + Wid / 2 - 1 - K.Y, K.Z - Origin.Z);
			// nel sistema della nave del megazord (il posto lo aggiunge la nave-casa)
			Source.Add(FIntVector(S.X - 2, S.Y + 2, S.Z + 6), C.Value);
		}
		bGrapple = false;
		bDockedNow = true;
		B->SetDockSource(DockSlot, &Source);
		if (Mesh) { Mesh->SetVisibility(false); }
		if (UEyeSfx* S = UEyeSfx::Get(this))
		{
			S->Play(TEXT("metal_break"), Want, 1.f, 0.7f, 12000.f);
			S->Play(TEXT("raider_shout"), Want, 1.f, 0.9f, 8000.f);
		}
		AEyeSurvivor::Shake(this, Want, 0.7f, 9000.f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Want, FLinearColor(1.f, 0.6f, 0.25f), 30.f, 9000.f, 0.3f); }
		if (AEyeTerraSpace* Sp = AEyeTerraSpace::Get(this))
		{
			if (AEyeSurvivor* P = Sp->GetPlayer()) { P->ShowMessage(TEXT("AGGANCIATA COI RAMPINI! LE NAVI SONO UNA: ATTRAVERSA LA PASSERELLA, ALL'ARREMBAGGIO!"), 5.f, true); }
		}
	}
}

void AEyeSpacePirateShip::UndockFromHome()
{
	if (!bDockedNow && !bGrapple)
	{
		return;
	}
	const FVector Was = GetCenter();
	AEyeTerraBase* B = AEyeTerraBase::Get(this);
	if (bDockedNow && B) { B->SetDockSource(DockSlot, nullptr); }
	bDockedNow = false;
	bGrapple = false;
	DockSlot = -1;
	// torna una nave a se', li' dov'era (dritta lungo X, come sempre)
	Offset += Was - GetCenter();
	bDirty = true;
	if (Mesh) { Mesh->SetVisibility(true); }
}

// ---------------------------------------------------------------------------
// Combattimento
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::TakeCannonball(const FVector& P, bool bByPlayer)
{
	if (bPuppet)
	{
		// (Claude di Simo) in rete: il buco lo fa chi ospita (e lo manda a tutti); qui solo il botto
		if (bByPlayer) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_PirateHit(NetId, 0, P - Offset, 0.f, 0.f); } }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(P, 220.f); }
		return;
	}
	if (bCapital) { TakeHit(P, 60.f, 150.f, nullptr); return; }   // Danni localizzati anche al ponte.
	const FIntVector Hit = AEyeVoxelWorld::ToVoxel(P - Offset);
	const uint8* T = Cells.Find(Hit);
	const FLinearColor Col = T ? BlockColor(*T) : FLinearColor(0.2f, 0.1f, 0.05f);
	int32 Removed = 0;
	for (int32 X = -2; X <= 2; ++X)
	{
		for (int32 Y = -2; Y <= 2; ++Y)
		{
			for (int32 Z = -2; Z <= 2; ++Z)
			{
				const FIntVector D(X, Y, Z);
				if (FVector(D).Size() > 1.7f + FMath::FRand() * 0.6f) { continue; }
				if (RemoveCell(Hit + D)) { ++Removed; }
			}
		}
	}
	bDirty = true;
	Health -= 14.f;   // (Edward) prima ci volevano troppe bordate
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(P, 220.f);
		FX->Debris(P, Col, 14 + Removed, Vel, 900.f, 18.f);
		FX->Sparks(P, (P - GetCenter()).GetSafeNormal(), 20, FLinearColor(1.f, 0.55f, 0.15f), 1400.f);
		FX->Smoke(P, 3, 180.f, FLinearColor(0.18f, 0.17f, 0.16f), 4.f, 30.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("explosion_far"), P, 1.f, FMath::FRandRange(0.85f, 1.1f), 20000.f);
		S->Play(TEXT("metal_break"), P, 0.8f, FMath::FRandRange(0.9f, 1.1f), 8000.f);
	}
	if (Health <= 0.f && !bDisabled)
	{
		Disable();
	}
	else if (Health < -40.f && !bSinking)
	{
		Sink(true);
	}
}

void AEyeSpacePirateShip::TakeHit(const FVector& P, float Damage, float Radius, AActor* By)
{
	if (bSinking) { return; }
	if (bPuppet)
	{
		// (Claude di Simo) in rete: i colpi miei li manda chi e' entrato a chi ospita; gli altri li fa gia' chi ospita
		if (PirateNet::IsLocalCause(By)) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_PirateHit(NetId, 1, P - Offset, Damage, Radius); } }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P, (P - GetCenter()).GetSafeNormal(), Radius > 0.f ? 16 : 6, FLinearColor(1.f, 0.55f, 0.15f), 900.f); }
		return;
	}
	if (bCapital && EyeNet::IsClient(this))
	{
		if (!By || PirateNet::IsLocalCause(By))
		{
			if (AEyeTerraController* PC = EyeNet::LocalController(this)) { PC->Server_DeckImpact(CapIndex,P,Damage,Radius); }
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P,(P-GetCenter()).GetSafeNormal(),6,FLinearColor(1.f,0.5f,0.15f),700.f); }
		return;
	}
	if (By && By->IsA(AEyeSurvivor::StaticClass())) { bProvoked = true; }   // (Claude di Simo) l ha colpita un giocatore
	const FIntVector Hit = AEyeVoxelWorld::ToVoxel(P - Offset);
	const uint8* T = Cells.Find(Hit);
	const FLinearColor Col = T ? BlockColor(*T) : FLinearColor(0.2f, 0.1f, 0.05f);
	int32 Removed = 0;
	bool bCore = false;   // (Claude di Simo) ha preso il reattore della corazzata
	const int32 R = FMath::Clamp(FMath::CeilToInt(Radius / 50.f), 0, 5);
	for (int32 X = -R; X <= R; ++X)
	for (int32 Y = -R; Y <= R; ++Y)
	for (int32 Z = -R; Z <= R; ++Z)
	{
		if (FVector(X, Y, Z).Size() > R + 0.3f) { continue; }
		if (bCapital)
		{
			const uint8* V = Cells.Find(Hit + FIntVector(X,Y,Z));
			if (!V) { continue; }
			if ((*V & 0x7F) == JellyGlow)
			{
				bCore = true;
				if (R == 0) { continue; }
			}
		}
		// una pallottola stacca un blocco ogni tanto (lo scafo e' di legno e lamiera)
		if (!bCapital && R == 0 && FMath::FRand() > 0.35f) { continue; }
		if (RemoveCell(Hit + FIntVector(X, Y, Z))) { ++Removed; }
	}
	if (Removed > 0) { bDirty = true; }
	// I danni locali aprono brecce. Solo il nucleo provoca la reazione a catena.
	if (bCapital)
	{
		if (bCore && !bBreach)
		{
			ReactorHP -= (R == 0) ? Damage : Damage * 3.f + R * 20.f;
			if (AEyeSkyWar* Fleet = AEyeSkyWar::Get(this)) { Fleet->RecordCore(CapIndex,ReactorHP); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(P, (P - GetReactorPoint()).GetSafeNormal(), 20, FLinearColor(0.4f, 1.f, 0.9f), 1400.f); }
			if (ReactorHP <= 0.f)
			{
				bBreach = true;
				BreachLeft = 20.f;
				AlarmT = 0.f;
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(GetReactorPoint(), 400.f); FX->Flash(GetReactorPoint(), FLinearColor(1.f, 0.3f, 0.1f), 60.f, 8000.f, 0.6f); }
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), GetReactorPoint(), 1.f, 0.7f, 20000.f); }
			}
			else if (AEyeSurvivor* Sv = Cast<AEyeSurvivor>(By))
			{
				Sv->ShowMessage(FString::Printf(TEXT("REATTORE: %d%%"), FMath::Max(1, FMath::RoundToInt(ReactorHP / 4.5f))), 0.8f, false);
			}
		}
		Health = MaxHealth;
	}
	// i colpi piccoli fanno poco allo scafo, le esplosioni molto
	Health -= bCapital ? 0.f : ((R == 0) ? Damage * 0.04f : Damage * 0.12f + R * 2.f);
	// la ciurma vicina all'esplosione
	if (Radius > 0.f)
    {
        for (auto Unit:DeckSoldiers)
        {
            if (!Unit.IsValid() || Unit->IsDead()) { continue; }
            const float Dist=FVector::Dist(Unit->GetActorLocation()+FVector(0,0,95),P);
            if (Dist<Radius) { Unit->TakeDamage(Damage*(1.f-Dist/Radius),FDamageEvent(),nullptr,By); }
        }
        for (AEyeSpacePirate* C : Crew)
		{
			if (!IsValid(C) || C->IsDead()) { continue; }
			const float D = FVector::Dist(C->GetActorLocation(), P);
			if (D < Radius * 1.3f)
			{
				FPointDamageEvent Ev;
				Ev.Damage = Damage * (1.f - D / (Radius * 1.3f));
				Ev.ShotDirection = (C->GetActorLocation() - P).GetSafeNormal();
				C->TakeDamage(Ev.Damage, Ev, nullptr, By);
			}
		}
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Debris(P, Col, 3 + Removed, Vel, R == 0 ? 300.f : 700.f, R == 0 ? 6.f : 14.f);
		FX->Sparks(P, (P - GetCenter()).GetSafeNormal(), R == 0 ? 6 : 16, FLinearColor(1.f, 0.55f, 0.15f), 900.f);
	}
	if (Health <= 0.f && !bDisabled)
	{
		Disable();
	}
	else if (Health < -40.f && !bSinking)
	{
		Sink(true);
	}
}

AEyeSpacePirateShip* AEyeSpacePirateShip::RayHull(const UObject* Ctx, const FVector& Start, const FVector& Dir, float MaxDist, FVector& OutHit)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	AEyeSpacePirateShip* Best = nullptr;
	float BestT = MaxDist;
	for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It)
	{
		AEyeSpacePirateShip* S = *It;
		if (S->IsSinking()) { continue; }
		// prima il conto veloce: il raggio passa vicino alla nave?
		const FVector C = S->GetCenter();
		const float TC = FVector::DotProduct(C - Start, Dir);
		const float BR = S->GetBoundRadius();
		if (TC < -BR || TC > BestT + BR) { continue; }
		if (FVector::Dist(Start + Dir * FMath::Clamp(TC, 0.f, BestT), C) > BR) { continue; }
		// poi a passi di 20 cm dentro la sfera
		const float T0 = FMath::Max(0.f, TC - BR), T1 = FMath::Min(BestT, TC + BR);
		for (float T = T0; T <= T1; T += 20.f)
		{
			const FVector P = Start + Dir * T;
			if (S->HitsHull(P))
			{
				BestT = T;
				Best = S;
				OutHit = P;
				break;
			}
		}
	}
	return Best;
}

void AEyeSpacePirateShip::BlastAll(const UObject* Ctx, const FVector& At, float Radius, float Damage, AActor* By)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It)
	{
		AEyeSpacePirateShip* S = *It;
		if (S->IsSinking() || FVector::Dist(S->GetCenter(), At) > S->GetBoundRadius() + Radius) { continue; }
		// il punto dello scafo piu' vicino all'esplosione (o l'esplosione stessa, se e' dentro)
		FVector P = At;
		if (!S->HitsHull(P))
		{
			const FVector D = (S->GetCenter() - At).GetSafeNormal();
			bool bTouch = false;
			for (float T = 0.f; T <= Radius; T += 25.f)
			{
				if (S->HitsHull(At + D * T)) { P = At + D * T; bTouch = true; break; }
			}
			if (!bTouch)
			{
				// solo la ciurma (ad es. una granata sul ponte)
				S->TakeHit(At, Damage, Radius, By);
				continue;
			}
		}
		S->TakeHit(P, Damage, FMath::Max(Radius, 60.f), By);
	}
}

void AEyeSpacePirateShip::SetFaction(int32 F, bool bInFriendly)
{
	Faction = FMath::Clamp(F, 0, 2);
	bFriendly = bInFriendly;
	if (Label)
	{
		const FLinearColor C = EyeFaction::Color(Faction);
		Label->SetTextRenderColor(C.ToFColor(true));
	}
	if (Lantern) { Lantern->SetLightColor(EyeFaction::Color(Faction)); }
	// (Edward) LO SCAFO DELLA FAZIONE: stessa nave a blocchi, i colori della sua gente
	//   Seguaci dell'Occhio: ferro arrugginito, ossa e l'Occhio rosso (com'era)
	//   Fedeli: marmo bianco e oro, vele bianche con l'aureola
	//   Fnord: lamiera nera, rinforzi scuri e luci verdi acide
	if (Faction != 0 && !bRecolored)
	{
		bRecolored = true;
		for (TPair<FIntVector, uint8>& It : Cells)
		{
			uint8& B = It.Value;
			if (Faction == 1)
			{
				switch (B)
				{
				case RustMetal: B = Marble; break;
				case ScrapWall: B = TileWhite; break;
				case Bone: B = HaloGold; break;
				case Steel: B = Gold; break;
				case NeonRed: B = IrisGold; break;
				case Iris: B = Gold; break;
				case Bark: B = Marble; break;
				default: break;
				}
			}
			else
			{
				switch (B)
				{
				case RustMetal: B = Hull; break;
				case ScrapWall: B = Cladding; break;
				case Bone: B = NeonGreen; break;
				case NeonRed: B = NeonGreen; break;
				case Iris: B = ToxicGoo; break;
				case Cloth: B = LeafDark; break;
				case Plank: B = ConcreteDark; break;
				default: break;
				}
			}
		}
		Remesh();
	}
}

void AEyeSpacePirateShip::SetGeneral(int32 Id, const FVector& Station, const FString& Name, bool bWar)
{
	GeneralId = Id;
	GenStation = Station;
	GenName = Name;
	if (bWar && !bFriendly) { bProvoked = true; }   // in battaglia e' guerra: spara per prima
}

AEyeSpacePirateShip* AEyeSpacePirateShip::FindFoe(float Range) const
{
	AEyeSpacePirateShip* Best = nullptr;
	float BestD = Range;
	for (TActorIterator<AEyeSpacePirateShip> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->IsSinking() || It->GetFaction() == Faction || It->IsDockedToHome() || It->IsCapital()) { continue; }
		const float D = FVector::Dist(It->GetCenter(), GetCenter());
		if (D < BestD) { BestD = D; Best = *It; }
	}
	return Best;
}

void AEyeSpacePirateShip::Disable()
{
	bDisabled = true;
	if (Lantern) { Lantern->SetLightColor(FLinearColor(1.f, 0.15f, 0.05f)); }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), GetCenter(), 1.f, 0.7f, 20000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(GetCenter() + FVector(0, 0, 200.f), 500.f); }
	if (AEyeTerraSpace* S = AEyeTerraSpace::Get(this))
	{
		if (AEyeSurvivor* P = S->GetPlayer())
		{
			P->ShowMessage(TEXT("LA NAVE PIRATA E' IN AVARIA! ALZATI DALLA PLANCIA E PREMI F PER L'ARREMBAGGIO"), 6.f, true);
		}
	}
}

void AEyeSpacePirateShip::DebugDisable()
{
	Health = 0.f;
	if (!bDisabled) { Disable(); }
}

void AEyeSpacePirateShip::Sink(bool bLoud)
{
	if (bSinking)
	{
		return;
	}
	bSinking = true;
	SinkTime = 0.f;
	// (Claude di Manu) era la nave di un generale IA: il generale e' sconfitto (torna a casa a rifarsi la flotta)
	if (GeneralId >= 0 && !bPuppet) { if (AEyeWar* W = AEyeWar::Get(this)) { W->OnGeneralShipSunk(GeneralId); } }
	if (AEyeTerraSpace* S = AEyeTerraSpace::Get(this))
	{
		AEyeSurvivor* P = S->GetPlayer();
		if (P && ContainsFeet(P->GetActorLocation()))
		{
			S->ReturnHome(P);
		}
	}
	// era agganciata alla nave-casa: prima si stacca (i suoi blocchi escono dalla nave-casa)
	UndockFromHome();
	for (AEyeSpacePirate* C : Crew)
	{
		if (IsValid(C)) { C->Destroy(); }
	}
	Crew.Reset();
    for (auto Unit:DeckSoldiers) { if (Unit.IsValid()) { Unit->Destroy(); } }
    DeckSoldiers.Reset();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(GetCenter(), bLoud ? 900.f : 600.f);
		FX->Flash(GetCenter(), FLinearColor(1.f, 0.5f, 0.2f), 40.f, 30000.f, 0.5f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), GetCenter(), 1.f, 0.6f, 40000.f); }
	AEyeSurvivor::Shake(this, GetCenter(), 0.8f, 12000.f);
	if (Label) { Label->SetText(FText::GetEmpty()); }
}

void AEyeSpacePirateShip::FireBroadside()
{
	ShotsQueued = GunXs.Num();
	ShotTimer = 0.f;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("bandit_shout"), GetCenter(), 1.f, 0.8f, 9000.f); }
}

// ---------------------------------------------------------------------------
// Il volo
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::UpdateSail(float Dt)
{
	AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
	FVector HC(0), HF(0), HR(0);
	const bool bHome = Space && Space->GetHomeShip(HC, HF, HR);
	FVector Want = FVector::ZeroVector;
	// (Claude di Manu) LA NAVE DI UN GENERALE sopra una battaglia: caccia le navi nemiche, attacca la nave-casa nemica vicina,
	// se no fa la guardia girando attorno al suo posto
	const bool bBattleGen = IsBattleGeneral() && !bDisabled;
	AEyeSpacePirateShip* SailFoe = (!bDisabled && (bFriendly || !bHome || bBattleGen)) ? FindFoe(bBattleGen ? 40000.f : 30000.f) : nullptr;
	const bool bChaseHome = bBattleGen && !SailFoe && !bFriendly && bHome && FVector::Dist(HC, GenStation) < 35000.f;
	if (bBattleGen && !SailFoe && !bChaseHome)
	{
		const float Ph = Time * 0.06f + GeneralId * 1.7f;
		const FVector Target = GenStation + FVector(FMath::Cos(Ph) * 5000.f, FMath::Sin(Ph) * 5000.f, FMath::Sin(Time * 0.3f) * 400.f);
		Want = (Target - GetCenter()) * 0.8f;
		if (Want.Size() > 2600.f) { Want = Want.GetSafeNormal() * 2600.f; }
	}
	else if (SailFoe)
	{
		// (Edward) a caccia del pirata dell'altra fazione: gli si affianca e lo cannoneggia
		const FVector Target = SailFoe->GetCenter() + FVector(0.f, (float)Side * 4200.f, 300.f);
		Want = (Target - GetCenter()) * 1.2f;
		if (Want.Size() > 3200.f) { Want = Want.GetSafeNormal() * 3200.f; }
		Want += SailFoe->GetVel();
	}
	else if (bHome && !bDisabled)
	{
		// si affianca, un po' avanti e indietro, e insegue la nave-casa (gli amici ti scortano un po' piu' in la')
		const FVector Target = HC + HR * Side * ((bFriendly ? 6000.f : 3800.f) + (bCruiser ? 2800.f : 0.f)) + HF * FMath::Sin(Time * 0.21f) * 1500.f + FVector(0, 0, FMath::Sin(Time * 0.37f) * 300.f);
		const FVector Err = Target - GetCenter();
		Want = Err * 1.2f;
		const float Max = 3200.f;
		if (Want.Size() > Max) { Want = Want.GetSafeNormal() * Max; }
		// la stessa velocita' della nave-casa (misurata), piu' l'inseguimento
		if (bHaveHC && Dt > 0.f)
		{
			const FVector Now = (HC - LastHC) / Dt;
			// un salto (OrbitShift, passaggio dal bordo) non e' velocita'
			if (Now.Size() < 60000.f) { HomeVel = FMath::Lerp(HomeVel, Now, FMath::Clamp(Dt * 6.f, 0.f, 1.f)); }
		}
		Want += HomeVel;
	}
	if (bHome) { LastHC = HC; bHaveHC = true; } else { bHaveHC = false; }
	// INCROCIATORE ALLEATO: se e' il momento scende a posarsi sul pianeta (e poi riparte)
	if (bCruiser && bFriendly && !bDisabled && !bSinking && !bDockedNow && !bGrapple)
	{
		FVector LandWant;
		if (UpdateLanding(Dt, LandWant))
		{
			Want = LandWant;
			if (LandState == ELand::Landed) { Vel = FVector::ZeroVector; }
		}
	}
	const float Acc = bDisabled ? 0.6f : 4.f;
	Vel = FMath::Lerp(Vel, Want, FMath::Clamp(Acc * Dt, 0.f, 1.f));
	if (bSinking)
	{
		Vel.Z -= 980.f * Dt;
	}

	const FVector Delta = Vel * Dt + ((bSinking || LandState == ELand::Landed) ? FVector::ZeroVector : FVector(0, 0, FMath::Sin(Time * 1.1f) * 0.6f));
	// chi e' sul ponte viaggia con la nave
	if (Space && !bSinking)
	{
		if (AEyeSurvivor* P = Space->GetPlayer())
		{
			if (ContainsFeet(P->GetActorLocation()))
			{
				P->SetActorLocation(P->GetActorLocation() + Delta);
			}
		}
	}
	Offset += Delta;
}

// ---------------------------------------------------------------------------
// INCROCIATORE ALLEATO: l'atterraggio che schiaccia tutto, le truppe che scendono
// ---------------------------------------------------------------------------

void AEyeSpacePirateShip::BuildFootprint(TArray<EyeLanding::FColumn>& Out, int32& MinBottom) const
{
	TMap<FIntPoint, int32> Low;
	MinBottom = INT_MAX;
	for (const TPair<FIntVector, uint8>& C : Cells)
	{
		const FIntVector V = AEyeVoxelWorld::ToVoxel((FVector(C.Key) + FVector(0.5f)) * VS + Offset);
		int32& B = Low.FindOrAdd(FIntPoint(V.X, V.Y), INT_MAX);
		B = FMath::Min(B, V.Z);
		MinBottom = FMath::Min(MinBottom, V.Z);
	}
	Out.Reset();
	Out.Reserve(Low.Num());
	for (const TPair<FIntPoint, int32>& L : Low) { Out.Add({ L.Key, L.Value }); }
}

bool AEyeSpacePirateShip::UpdateLanding(float Dt, FVector& OutWant)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	const FVector Center = GetCenter();
	const bool bAtmo = AEyeTerraSpace::SpaceAlpha(this) < 0.3f && !W->IsSuspended() && W->IsGeneratedAt(Center);
	const float KeelZ = ToWorld(FVector(Len * 0.5f, Wid * 0.5f, 0.f)).Z;
	const float GroundUU = bAtmo ? W->GroundZ(Center) : 0.f;

	if (LandState == ELand::None)
	{
		LandWait += Dt;
		if (bLandDone || !bAtmo || LandWait < 25.f) { return false; }
		const FIntVector V = AEyeVoxelWorld::ToVoxel(Center);
		if (W->GetGen().Sample(V.X, V.Y).Height <= EyeTerra::WaterLevel + 1) { LandWait = 15.f; return false; }   // sul mare no: riprova fra poco
		const float Dist = KeelZ - GroundUU;
		if (Dist < 3000.f || Dist > 200000.f) { LandWait = 15.f; return false; }
		LandState = ELand::Descend;
		LandPad = INT_MIN;
		CrushTimer = 0.f;
		UE_LOG(LogTemp, Display, TEXT("EyeCruiser: scende, chiglia a %.0f m dal suolo"), Dist / 100.f);
		if (AEyeTerraSpace* S = AEyeTerraSpace::Get(this))
		{
			if (AEyeSurvivor* P = S->GetPlayer()) { P->ShowMessage(FString::Printf(TEXT("L'INCROCIATORE DEI %s SCENDE A TERRA PER FAR SBARCARE LE TRUPPE: STAI LONTANO DAL SUO PUNTO DI ATTERRAGGIO"), EyeFaction::Name(Faction)), 6.f, true); }
		}
	}

	if (LandState == ELand::Descend)
	{
		if (!bAtmo) { LandState = ELand::None; bLandDone = true; return false; }   // il mondo non c'e' piu': rinuncia
		const float Dist = KeelZ - GroundUU;
		FVector Want(0.f, 0.f, -FMath::Clamp(Dist * 0.35f, 220.f, 1500.f));
		if (Dist < 3000.f)
		{
			// vicino al suolo: si sceglie la piazzola e si schiaccia quello che sta sotto, 10 volte al secondo
			CrushTimer -= Dt;
			if (CrushTimer <= 0.f)
			{
				CrushTimer = 0.1f;
				TArray<EyeLanding::FColumn> Cols;
				int32 MinB;
				BuildFootprint(Cols, MinB);
				if (LandPad == INT_MIN && !EyeLanding::FindPad(this, Cols, LandPad)) { LandState = ELand::None; bLandDone = true; return false; }
				const int32 Gone = EyeLanding::CrushSlab(this, Cols, 2, DeckZ, LandPad, Center, 30);
				CrushedTotal += Gone;
				if (Gone > 0)
				{
					AEyeSurvivor::Shake(this, Center, 0.5f, 9000.f);
					if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), Center - FVector(0.f, 0.f, 600.f), 0.9f, FMath::FRandRange(0.5f, 0.75f), 20000.f); }
				}
				else if (MinB <= LandPad + 2)
				{
					// toccato il suolo vero: si posa, con il botto e la polvere; chi sta sotto muore
					TSet<FIntPoint> Foot;
					for (const EyeLanding::FColumn& C : Cols) { Foot.Add(C.XY); }
					const int32 Pad = LandPad;
					auto InBox = [&Foot, Pad](const FVector& P) { const FIntVector V = AEyeVoxelWorld::ToVoxel(P); return Foot.Contains(FIntPoint(V.X, V.Y)) && V.Z > Pad - 3; };
					EyeLanding::CrushPawns(this, Center, Len * VS * 0.6f, InBox);
					EyeLanding::Touchdown(this, FVector(Center.X, Center.Y, (LandPad + 1) * VS), Len * VS * 0.3f);
					LandState = ELand::Landed;
					LandTimer = 0.f;
					UE_LOG(LogTemp, Display, TEXT("EyeCruiser: posato sul suolo (piazzola %d), blocchi schiacciati %d"), LandPad, CrushedTotal);
				}
			}
			Want.Z = FMath::Max(Want.Z, -260.f);   // piano, mentre schiaccia
		}
		OutWant = Want;
		return true;
	}

	if (LandState == ELand::Landed)
	{
		LandTimer += Dt;
		if (LandTimer > 3.f && !bTroopsOut) { bTroopsOut = true; DeployTroops(); }
		if (LandTimer > 50.f) { LandState = ELand::Ascend; LandTimer = 0.f; UE_LOG(LogTemp, Display, TEXT("EyeCruiser: riparte")); }
		OutWant = FVector::ZeroVector;
		return true;
	}

	// Ascend: riparte verso l'alto, poi torna a scortare la nave-casa
	LandTimer += Dt;
	if (LandTimer > 14.f) { LandState = ELand::None; bLandDone = true; return false; }
	OutWant = FVector(0.f, 0.f, FMath::Clamp(LandTimer * 160.f, 0.f, 1500.f));
	return true;
}

void AEyeSpacePirateShip::DeployTroops()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeTerraDirector* Director = AEyeTerraDirector::Get(this);
	if (!W || !Director) { return; }
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("ship_horn"), GetCenter(), 1.f, 0.6f, 30000.f); }
	// il portello: si scende dai due fianchi, a meta' scafo; la meta' e' un punto 80 m davanti alla prua
	FVector Goal = ToWorld(FVector(Len + 160.f, Wid * 0.5f, 0.f));
	if (W->IsGeneratedAt(Goal)) { Goal.Z = W->GroundZ(Goal); }
	int32 Out = 0;
	for (int32 i = 0; i < 10; ++i)
	{
		// fuori dallo scafo, sul suolo della piazzola (non sul ponte): l'altezza e' quella dove si e' posata
		const float Y = (i % 2 == 0) ? -7.f : Wid + 7.f;
		FVector At = ToWorld(FVector(Len * 0.5f + (i / 2 - 2) * 3.f, Y, 0.f));
		if (!W->IsGeneratedAt(At)) { continue; }
		At.Z = (LandPad != INT_MIN) ? (LandPad + 1) * VS + 4.f : W->GroundZ(At) + 2.f;
		if (AEyeTerraEnemy* E = Director->SpawnEnemy((i % 4 == 0) ? EEyeEnemyKind::Brute : EEyeEnemyKind::Bandit, At))
		{
			E->MakeSoldier(Faction, true);
			E->SetHome(Goal, 3000.f);
			E->Alert(Goal);
			++Out;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeCruiser: sbarco, %d soldati della fazione %d"), Out, Faction);
	if (AEyeTerraSpace* S = AEyeTerraSpace::Get(this))
	{
		if (AEyeSurvivor* P = S->GetPlayer()) { P->ShowMessage(FString::Printf(TEXT("SBARCO! %d SOLDATI DEI %s SCENDONO DALL'INCROCIATORE"), Out, EyeFaction::Name(Faction)), 5.f, true); }
	}
}

void AEyeSpacePirateShip::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	if (bPuppet) { TickPuppet(Dt); }   // (Claude di Simo) in rete: la muove chi ospita
	else if (bGrapple) { UpdateGrapple(Dt); }
	else if (bDockedNow)
	{
		// agganciata: ferma nel posto del megazord; se la nave-casa si posa o precipita, si stacca e salta in aria
		const AEyeTerraBase* HB = AEyeTerraBase::Get(this);
		if (!HB || !HB->CanDock()) { Sink(false); }
	}
	else if (!bCapital) { UpdateSail(Dt); }

	AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
	AEyeSurvivor* P = Space ? Space->GetPlayer() : nullptr;
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	if ((bCapital || bCruiser) && !bCrewSpawned && !bSinking) { SpawnCrew(); }
    if (bCapital) { UpdateCapital(Dt, P); }   // (Claude di Simo) l'interno della corazzata

	// le bordate
	if (!bDisabled && !bSinking && Space && !bCapital && !bPuppet)   // (Claude di Simo) i pupazzi: le bordate le manda chi ospita
	{
		FVector HC(0), HF(0), HR(0);
		// il bersaglio: la nave-casa (se e' nemica), se no un pirata di un'altra fazione
		bool bAim = false;
		FVector AimAt = FVector::ZeroVector;
		const bool bDefend = bCruiser && !bFriendly && P && !P->IsDead() && !ContainsFeet(P->GetActorLocation())
			&& FVector::Dist(GetCenter(), P->GetActorLocation()) < 9500.f;
		if (bDefend) { bAim = true; AimAt = P->GetActorLocation() + FVector(0,0,90); }
		else if (!bFriendly && (bCruiser || bProvoked) && Space->GetHomeShip(HC, HF, HR) && FVector::Dist(HC, GetCenter()) < 9000.f) { bAim = true; AimAt = HC; }
		else if (AEyeSpacePirateShip* Foe = FindFoe(12000.f)) { bAim = true; AimAt = Foe->GetCenter(); }
		if (!bAim) { ShotsQueued = 0; }
		if (bAim && Time > NextBroadside)
		{
			NextBroadside = Time + (bDefend ? 3.2f : FMath::FRandRange(5.5f, 7.5f));
			BroadsideAt = AimAt;
			FireBroadside();
		}
		if (bAim) { BroadsideAt = AimAt; }
		if (ShotsQueued > 0)
		{
			ShotTimer -= Dt;
			if (ShotTimer <= 0.f)
			{
				ShotTimer = 0.16f;
				const int32 g = FMath::Clamp(GunXs.Num() - ShotsQueued, 0, FMath::Max(0, GunXs.Num() - 1));
				--ShotsQueued;
				const float Y = SideFacing(BroadsideAt) < Wid * 0.5f ? -1.5f : Wid + 1.5f;
				const FVector Muzzle = ToWorld(FVector((GunXs.IsValidIndex(g) ? GunXs[g] : Len * 0.5f) + 0.5f, Y, DeckZ + 0.5f));
				const FVector Aim = BroadsideAt + (bDefend ? 0.08f : 1.f) * FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-500.f, 500.f), FMath::FRandRange(-250.f, 300.f));
				const FVector D = (Aim - Muzzle).GetSafeNormal();
				Space->FireCannonball(Muzzle, D * PirateBallSpeed + Vel, false, this);
				if (NetId != 0 && EyeNet::IsNet(this)) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_PirateFire(NetId, Muzzle, D * PirateBallSpeed + Vel); } }   // (Claude di Simo)
				if (FX)
				{
					FX->Flash(Muzzle, FLinearColor(1.f, 0.4f, 0.15f), 12.f, 1600.f, 0.15f);
					FX->Smoke(Muzzle, 3, 130.f, FLinearColor(0.3f, 0.28f, 0.26f), 2.5f, 20.f);
				}
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), Muzzle, 1.f, FMath::FRandRange(0.8f, 0.95f), 14000.f); }
			}
		}
	}

	// in avaria: fumo e fiamme dai buchi
	FxTimer -= Dt;
	if ((bDisabled || Health < 50.f) && FX && FxTimer <= 0.f && !bSinking)
	{
		FxTimer = bDisabled ? 0.25f : 0.6f;
		const FVector At = ToWorld(FVector(FMath::FRandRange(8.f, Len - 8.f), FMath::FRandRange(2.f, Wid - 2.f), DeckZ + 1.f));
		FX->Smoke(At, 1, 220.f, FLinearColor(0.08f, 0.08f, 0.08f), 5.f, 160.f);
		if (bDisabled && FMath::FRand() < 0.3f) { FX->Fireball(At, 90.f); }
	}

	// conquistata e lasciata: salta in aria
	if (bCaptured && !bSinking && !bCapital && !bPuppet)
	{
		const bool bOn = P && ContainsFeet(P->GetActorLocation());
		LeftTime = bOn ? 0.f : LeftTime + Dt;
		if (LeftTime > 4.f) { Sink(true); }
	}

	if (bSinking)
	{
		SinkTime += Dt;
		if (FX && FMath::FRand() < 0.5f)
		{
			FX->Fireball(ToWorld(FVector(FMath::FRandRange(0.f, Len), FMath::FRandRange(0.f, Wid), FMath::FRandRange(0.f, DeckZ))), 160.f);
		}
		if (SinkTime > 9.f)
		{
			Destroy();
			return;
		}
	}

	// (Claude di Simo) in rete: i blocchi tolti qui li vedono tutti
	if (PendingCells.Num() > 0)
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this); NS && NetId != 0) { NS->Multicast_PirateCells(NetId, PendingCells); }
		PendingCells.Reset();
	}
	RemeshTimer -= Dt;
	if (bDirty && RemeshTimer <= 0.f)
	{
		Remesh();
	}
	else if (Mesh)
	{
		Mesh->SetWorldLocation(Offset);
	}
	if (Lantern && !bCapital) { Lantern->SetWorldLocation(ToWorld(FVector(Len * 0.5f, Wid * 0.5f, DeckZ + 8.f))); }
	if (Label && !bSinking && !bCapital)
	{
		Label->SetWorldLocation(ToWorld(FVector(Len * 0.5f, Wid * 0.5f, DeckZ + 30.f)));
		if (P)
		{
			const FVector To = P->GetActorLocation() + FVector(0, 0, 150.f) - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
		}
		FString Text;
		if (bCaptured) { Text = TEXT("CONQUISTATA"); }
		else if (GeneralId >= 0 && !bDisabled)
		{
			// (Claude di Manu) il nome del generale e la sua fazione
			const int32 Bars = FMath::CeilToInt(GetHealth01() * 10.f);
			Text = FString::Printf(TEXT("%s - %s%s  "), *GenName, EyeFaction::Name(Faction), bFriendly ? TEXT(" (ALLEATO)") : TEXT("")) + FString::ChrN(Bars, TEXT('|')) + FString::ChrN(10 - Bars, TEXT('.'));
		}
		else if (bFriendly && !bDisabled) { Text = bCruiser ? FString::Printf(TEXT("INCROCIATORE %s - ALLEATO: SI ATTERRA SUL PONTE"), EyeFaction::Name(Faction)) : FString::Printf(TEXT("PIRATI %s (TUA FAZIONE)"), EyeFaction::Name(Faction)); }
		else if (bDisabled) { Text = bCruiser ? FString::Printf(TEXT("INCROCIATORE IN AVARIA - F: ARREMBAGGIO  (EQUIPAGGIO %d)"), CrewAlive()) : FString::Printf(TEXT("IN AVARIA - F: ARREMBAGGIO  (PIRATI %d)"), CrewAlive()); }
		else
		{
			const int32 Bars = FMath::CeilToInt(GetHealth01() * 10.f);
			Text = (bCruiser ? FString::Printf(TEXT("INCROCIATORE %s  "), EyeFaction::Name(Faction)) : FString::Printf(TEXT("PIRATI %s  "), EyeFaction::Name(Faction))) + FString::ChrN(Bars, TEXT('|')) + FString::ChrN(10 - Bars, TEXT('.'));
		}
		Label->SetText(FText::FromString(Text));
	}
}

void AEyeSpacePirateShip::EndPlay(const EEndPlayReason::Type Reason)
{
	for (AEyeSpacePirate* C : Crew)
	{
		if (IsValid(C)) { C->Destroy(); }
	}
	Crew.Reset();
    for (auto Unit:DeckSoldiers) { if (Unit.IsValid()) { Unit->Destroy(); } }
    DeckSoldiers.Reset();
	Super::EndPlay(Reason);
}

// ===========================================================================
// Un pirata della ciurma
// ===========================================================================

AEyeSpacePirate::AEyeSpacePirate()
{
	PrimaryActorTick.bCanEverTick = true;
	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetBoxExtent(FVector(30.f, 30.f, 90.f));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Body;
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Body);
}

UStaticMeshComponent* AEyeSpacePirate::Part(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::Shape(TEXT("Cube")));
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocation(Loc);
	M->SetRelativeScale3D(Size / 100.f);
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, 0.7f);
	M->SetCustomPrimitiveDataFloat(5, 0.1f);
	M->RegisterComponent();
	return M;
}

void AEyeSpacePirate::Init(AEyeSpacePirateShip* InShip, const FVector2D& InPos, bool bInCaptain)
{
	Ship = InShip;
	Pos = InPos;
	WanderTo = InPos;
	bCaptain = bInCaptain;
	Health = bCaptain ? 120.f : 60.f;
	NextShot = FMath::FRandRange(1.5f, 3.f);
	// il corpo: stivali, gambe, giacca, fascia, testa, cappello (il capitano: tricorno rosso e lanterna)
	const bool bMarine = InShip->IsCruiser() || InShip->IsCapital();
	const float S = bCaptain ? 1.15f : 1.f;
	Visual->SetRelativeScale3D(FVector(S));
	Visual->SetRelativeLocation(FVector(0, 0, -90.f * S));
	if (bMarine) { Destroy(); return; }
	const FLinearColor Coat = bCaptain ? FLinearColor(0.25f, 0.02f, 0.02f) : FLinearColor(FMath::FRandRange(0.03f, 0.08f), 0.04f, FMath::FRandRange(0.02f, 0.06f));
	Part(Visual, FVector(0, -12, 18), FVector(24, 18, 36), FLinearColor(0.02f, 0.015f, 0.01f));
	Part(Visual, FVector(0, 12, 18), FVector(24, 18, 36), FLinearColor(0.02f, 0.015f, 0.01f));
	Part(Visual, FVector(0, -11, 58), FVector(18, 16, 48), FLinearColor(0.12f, 0.09f, 0.06f));
	Part(Visual, FVector(0, 11, 58), FVector(18, 16, 48), FLinearColor(0.12f, 0.09f, 0.06f));
	Part(Visual, FVector(0, 0, 112), FVector(30, 46, 64), Coat);
	Part(Visual, FVector(1, 0, 88), FVector(32, 48, 8), FLinearColor(0.5f, 0.05f, 0.03f));
	Part(Visual, FVector(0, -30, 110), FVector(14, 14, 56), Coat);
	Part(Visual, FVector(0, 30, 110), FVector(14, 14, 56), Coat);
	Part(Visual, FVector(0, 0, 160), FVector(26, 26, 28), FLinearColor(0.35f, 0.25f, 0.18f));
	Part(Visual, FVector(13, -6, 164), FVector(4, 7, 5), FLinearColor(1.f, 0.1f, 0.05f), 4.f);   // l'occhio rosso
	Part(Visual, FVector(13, 6, 164), FVector(4, 8, 6), FLinearColor(0.01f, 0.01f, 0.01f));      // la benda
	Part(Visual, FVector(0, 0, 180), FVector(40, 40, 8), bCaptain ? FLinearColor(0.35f, 0.02f, 0.02f) : FLinearColor(0.03f, 0.03f, 0.03f));
	Part(Visual, FVector(0, 0, 190), FVector(24, 24, 16), bCaptain ? FLinearColor(0.35f, 0.02f, 0.02f) : FLinearColor(0.03f, 0.03f, 0.03f));
	Part(Visual, FVector(30, 30, 104), FVector(60, 8, 8), FLinearColor(0.03f, 0.03f, 0.035f));   // il trombone
	
	if (bCaptain)
	{
		Part(Visual, FVector(0, -28, 140), FVector(30, 12, 6), FLinearColor(1.f, 0.75f, 0.2f), 1.5f);   // spallina d'oro
	}
}

void AEyeSpacePirate::Shoot(AEyeSurvivor* P)
{
	const FVector From = GetActorLocation() + FVector(0, 0, 25.f) + GetActorForwardVector() * 50.f;
	const FVector To = P->GetActorLocation() + FVector(0, 0, FMath::FRandRange(60.f, 160.f));
	const float Dist = FVector::Dist(From, To);
    const float HitChance = FMath::Clamp(0.75f - Dist / 6000.f, 0.25f, 0.7f);
	const bool bHit = FMath::FRand() < HitChance;
	const FVector End = bHit ? To : To + FMath::VRand() * 140.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(From, End, FLinearColor(1.f, 0.4f, 0.2f), 20000.f, 3.f);
		FX->Flash(From, FLinearColor(1.f, 0.6f, 0.3f), 6.f, 500.f, 0.08f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("shot_enemy"), From, 1.f, FMath::FRandRange(0.9f, 1.1f), 6000.f); }
	if (bHit)
	{
		P->TakeDamage(bCaptain ? 14.f : 10.f, FPointDamageEvent(10.f, FHitResult(), (End - From).GetSafeNormal(), nullptr), nullptr, this);
	}
}

void AEyeSpacePirate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeSpacePirateShip* S = Ship.Get();
	if (!S)
	{
		Destroy();
		return;
	}
	if (bDead)
	{
		// steso sul ponte, poi giu' nel vuoto
		DeadTime += Dt;
		SetActorLocation(S->ToWorld(FVector(Pos.X, Pos.Y, S->DeckZ)) + FVector(0, 0, 18.f));
		Visual->SetRelativeRotation(FRotator(FMath::Min(DeadTime * 400.f, 88.f), 0.f, 0.f));
		if (DeadTime > 12.f) { Destroy(); }
		return;
	}
	if (bNetPose)
	{
		// (Claude di Simo) pupazzo: cammina dove dice chi ospita
		const FVector2D Old = Pos;
		Pos = FMath::Vector2DInterpTo(Pos, NetPos, Dt, 8.f);
		Yaw = FMath::FixedTurn(Yaw, NetYaw, 540.f * Dt);
		SetActorLocationAndRotation(S->DeckPoint(Pos.X, Pos.Y) + FVector(0, 0, 90.f * (bCaptain ? 1.15f : 1.f)), FRotator(0.f, Yaw, 0.f));
		Visual->SetRelativeLocation(FVector(0, 0, -90.f * (bCaptain ? 1.15f : 1.f) + FMath::Abs(FMath::Sin(Time * 9.f)) * (FVector2D::Distance(Old, Pos) > 0.001f ? 5.f : 0.f)));
		return;
	}
	AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
	AEyeSurvivor* P = Space ? Space->GetPlayer() : nullptr;
	// (Claude di Simo) in rete chi ospita guarda tutti i giocatori: il piu' vicino a bordo
	if (EyeNet::IsNet(this))
	{
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		float BestD = 1e12f;
		for (AEyeSurvivor* O : All)
		{
			if (!O || O->IsDead() || !S->ContainsFeet(O->GetActorLocation())) { continue; }
			const float D = FVector::DistSquared(O->GetActorLocation(), GetActorLocation());
			if (D < BestD) { BestD = D; P = O; }
		}
	}
	const bool bAboard = P && !P->IsDead() && S->ContainsFeet(P->GetActorLocation()) && (!S->IsCapital() || FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 1900.f);   // (Claude di Simo) nella corazzata: solo da vicino

	// camminare: verso il giocatore se e' a bordo, se no qua e la' sul ponte
	FVector2D Goal = WanderTo;
	if (bAboard)
	{
		const FVector PS = S->ToShip(P->GetActorLocation());
		const FVector2D PP(PS.X, PS.Y);
		const float D = FVector2D::Distance(PP, Pos);
		Goal = D > 9.f ? PP : Pos + (Pos - PP).GetSafeNormal() * (D < 5.f ? 1.f : 0.f);
	}
	else
	{
		WanderTimer -= Dt;
		if (WanderTimer <= 0.f)
		{
			WanderTimer = FMath::FRandRange(2.f, 5.f);
			WanderTo = Pos + FVector2D(FMath::FRandRange(-6.f, 6.f), FMath::FRandRange(-3.f, 3.f));
		}
	}
	const FVector2D To = Goal - Pos;
	const float Speed = (bAboard ? 5.f : 2.f) * Dt;   // voxel al secondo
	if (To.Size() > 0.3f)
	{
		const FVector2D Step = To.GetSafeNormal() * FMath::Min(Speed, To.Size());
		const FVector2D Next = Pos + Step;
		if (S->IsWalkable(Next.X, Next.Y)) { Pos = Next; }
		else if (S->IsWalkable(Pos.X + Step.X, Pos.Y)) { Pos.X += Step.X; }
		else if (S->IsWalkable(Pos.X, Pos.Y + Step.Y)) { Pos.Y += Step.Y; }
		else { WanderTimer = 0.f; }
	}
	const FVector Feet = S->DeckPoint(Pos.X, Pos.Y);
	SetActorLocation(Feet + FVector(0, 0, 90.f * (bCaptain ? 1.15f : 1.f)));
	FVector Look = bAboard ? P->GetActorLocation() - GetActorLocation() : S->ToWorld(FVector(Goal.X, Goal.Y, S->DeckZ)) - S->ToWorld(FVector(Pos.X, Pos.Y, S->DeckZ));
	Look.Z = 0.f;
	if (Look.SizeSquared() > 1.f)
	{
		Yaw = FMath::FixedTurn(Yaw, Look.Rotation().Yaw, 360.f * Dt);
	}
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	Visual->SetRelativeLocation(FVector(0, 0, -90.f * (bCaptain ? 1.15f : 1.f) + FMath::Abs(FMath::Sin(Time * 9.f)) * (To.Size() > 0.3f ? 5.f : 0.f)));

	// sparare: solo a chi sale a bordo, e dopo un attimo per accorgersene
	SeenTime = bAboard ? SeenTime + Dt : 0.f;
	NextShot -= Dt;
	if (bAboard && SeenTime > 1.2f && NextShot <= 0.f && !S->IsFriendly())
	{
		NextShot = FMath::FRandRange(1.4f, 2.6f);
		Shoot(P);
	}
	if (bAboard && FMath::FRand() < Dt * 0.08f)
	{
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("raider_shout"), GetActorLocation(), 0.8f, FMath::FRandRange(0.8f, 1.1f), 3000.f); }
	}
}

float AEyeSpacePirate::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || Damage <= 0.f)
	{
		return 0.f;
	}
	if (AEyeSpacePirateShip* NS = Ship.Get(); NS && NS->IsPuppet())
	{
		// (Claude di Simo) in rete: il colpo lo conta chi ospita
		AActor* Cause = (EventInstigator && EventInstigator->GetPawn()) ? EventInstigator->GetPawn() : DamageCauser;
		if (PirateNet::IsLocalCause(Cause)) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_PirateCrewHit(NS->GetNetId(), NS->CrewIndexOf(this), Damage); } }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(GetActorLocation() + FVector(0, 0, 40.f), FVector::UpVector, 10, 350.f); }
		return Damage;
	}
	Health -= Damage;
	FVector HitPoint = GetActorLocation() + FVector(0, 0, 40.f);
	FVector HitDir = FVector::UpVector;
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PE = static_cast<const FPointDamageEvent&>(Event);
		HitDir = PE.ShotDirection;
		if (!PE.HitInfo.ImpactPoint.IsNearlyZero()) { HitPoint = PE.HitInfo.ImpactPoint; }
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(HitPoint, -HitDir, 10, 350.f); }
	SeenTime = 5.f;
	if (Health <= 0.f)
	{
		AActor* Killer = DamageCauser;
		if (EventInstigator && EventInstigator->GetPawn()) { Killer = EventInstigator->GetPawn(); }
		else if (DamageCauser && DamageCauser->GetOwner()) { Killer = DamageCauser->GetOwner(); }
		DebugKill(Killer);
	}
	else if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("hurt"), GetActorLocation(), 0.8f, 0.8f, 3000.f);
	}
	return Damage;
}

void AEyeSpacePirate::DebugKill(AActor* By)
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	Health = 0.f;
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("human_death"), GetActorLocation(), 1.f, 0.85f, 4000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(GetActorLocation(), FVector::UpVector, 24, 500.f); }
	if (AEyeSpacePirateShip* S = Ship.Get())
	{
		S->OnCrewDied(this, By);
	}
}

// ===========================================================================
// (Claude di Simo) L'INTERNO DI UNA CORAZZATA DEL CIELO (Terra/EyeSkyWar)
// 120 x 30 celle (60 x 15 m), ferma dentro lo scafo gigante. Da poppa a prua:
//   HANGAR (x 1-28: la piazzola dove scendi dalla navetta) | CORRIDOIO centrale con, ai lati, CAMERATE e ARMERIA
//   (casse e l'oro del bottino) | la SALA DEL REATTORE (x 50-69, tutta la larghezza: il nucleo acceso al centro)
//   | MACCHINE e MENSA | la PLANCIA (x 91-118: consolle, la poltrona del comandante, il vetro di prua).
// ===========================================================================

namespace
{
	constexpr int32 CapRoof = 8;   // il soffitto: DeckZ + 8 (otto celle d'aria, 4 m)
	constexpr int32 CapReactorX = 60, CapReactorY = 15;
}

void AEyeSpacePirateShip::SetupCapital(const FVector& Center, int32 InSide, int32 InCap)
{
	bCapital = true;
	CapIndex = InCap;
	Dir = 1;
	Side = 1;
	Faction = InSide;
	// (Claude di Manu) l'incrociatore della TUA fazione: la ciurma e' amica (non spara, la lasci stare)
	if (const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this)) { bFriendly = (int32)Me->GetFaction() == InSide; }
	Len = 120; Wid = 30; DeckZ = 10;
	Health = MaxHealth = 1000.f;
	GunXs.Reset();
	Offset = Center - FVector(Origin.X, Origin.Y, Origin.Z + DeckZ) * VS;
	BuildCapital();

	Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetAbsolute(true, true, true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->bNeverDistanceCull = true;
	Mesh->RegisterComponent();
	Mesh->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));
	Mesh->SetCustomPrimitiveDataFloat(9, 1.f);
	Remesh();

	Label = NewObject<UTextRenderComponent>(this);   // dentro lo scafo non si vede: resta vuota
	Label->SetupAttachment(RootComponent);
	Label->SetAbsolute(true, true, true);
	Label->RegisterComponent();

	// la luce calda del reattore (le lampade del soffitto fanno il resto)
	Lantern = NewObject<UPointLightComponent>(this);
	Lantern->SetupAttachment(RootComponent);
	Lantern->SetAbsolute(true, true, true);
	Lantern->SetIntensity(120000.f);
	Lantern->SetAttenuationRadius(2600.f);
	Lantern->SetLightColor(InSide == 0 ? FLinearColor(1.f, 0.45f, 0.15f) : (InSide == 2 ? FLinearColor(0.4f, 1.f, 0.3f) : FLinearColor(0.45f, 0.8f, 1.f)));
	Lantern->SetCastShadows(false);
	Lantern->RegisterComponent();
	// Punti luce ancorati a celle distruttibili.
	for (int32 k = 0; k < 5; ++k)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetAbsolute(true, true, true);
		L->SetIntensity(0.f);
		L->SetAttenuationRadius(1120.f);
		L->SetLightColor(FLinearColor(0.9f, 0.92f, 1.f));
		L->SetCastShadows(false);
		CabinLights.Add(L);
		L->RegisterComponent();
	}
	InstallSigns();
	SpawnCrew();
}

void AEyeSpacePirateShip::BuildCapital()
{
	Cells.Reset();
	const bool bRed = Faction == 0;
	// (Manu) dentro la balena degli Fnord: pareti di carne e vene verdi accese
	const uint8 Wall = bRed ? RustMetal : (Faction == 2 ? FleshDark : TileWhite);
	const uint8 Trim = bRed ? NeonRed : (Faction == 2 ? NeonGreen : ConsoleLit);
	const uint8 Floor = Steel;
	const int32 Top = DeckZ + CapRoof;
	auto Fill = [this](int32 X0, int32 X1, int32 Y0, int32 Y1, int32 Z0, int32 Z1, uint8 B)
	{
		for (int32 X = X0; X <= X1; ++X) for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 Z = Z0; Z <= Z1; ++Z) { Put(X, Y, Z, B); }
	};
	// --- il guscio: pavimento, soffitto con le lampade, pareti esterne con la fascia luminosa ---
	for (int32 X = 0; X < Len; ++X)
	{
		for (int32 Y = 0; Y < Wid; ++Y)
		{
			Put(X, Y, DeckZ - 1, (X % 10 == 0 || Y % 10 == 0) ? Hull : Floor);
			Put(X, Y, Top, (X % 6 == 3 && Y % 6 == 3) ? Lamp : Hull);
			const bool bOuter = X == 0 || X == Len - 1 || Y == 0 || Y == Wid - 1;
			if (!bOuter) { continue; }
			for (int32 Z = DeckZ; Z < Top; ++Z) { Put(X, Y, Z, Z == DeckZ + 6 ? Trim : Wall); }
		}
	}
	// --- le pareti interne (con le porte) ---
	auto WallX = [&](int32 X, int32 Y0, int32 Y1, int32 DoorY0, int32 DoorY1)
	{
		for (int32 Y = Y0; Y <= Y1; ++Y) for (int32 Z = DeckZ; Z < Top; ++Z) { Put(X, Y, Z, (Y >= DoorY0 && Y <= DoorY1 && Z <= DeckZ + 4) ? Air : Wall); }
	};
	auto WallY = [&](int32 Y, int32 X0, int32 X1, int32 DoorX0, int32 DoorX1)
	{
		for (int32 X = X0; X <= X1; ++X) for (int32 Z = DeckZ; Z < Top; ++Z) { Put(X, Y, Z, (X >= DoorX0 && X <= DoorX1 && Z <= DeckZ + 4) ? Air : Wall); }
	};
	WallX(29, 1, Wid - 2, 12, 17);    // hangar | corridoio
	WallX(50, 1, Wid - 2, 12, 17);    // corridoio | reattore
	WallX(70, 1, Wid - 2, 12, 17);    // reattore | macchine
	WallX(90, 1, Wid - 2, 12, 17);    // macchine | plancia
	WallY(11, 30, 49, 38, 41);        // camerate (sud) | corridoio
	WallY(18, 30, 49, 38, 41);        // armeria (nord) | corridoio
	WallY(11, 71, 89, 78, 81);        // macchine (sud)
	WallY(18, 71, 89, 78, 81);        // mensa (nord)
	// le cornici accese sulle porte
	for (int32 X : { 29, 50, 70, 90 }) { for (int32 Z = DeckZ; Z <= DeckZ + 5; ++Z) { Put(X, 11, Z, Trim); Put(X, 18, Z, Trim); } }

	// --- HANGAR: la piazzola, il portellone (vetro scuro, a poppa), le casse ---
	for (int32 X = 6; X <= 23; ++X)
	{
		for (int32 Y = 7; Y <= 22; ++Y)
		{
			const bool bRim = X == 6 || X == 23 || Y == 7 || Y == 22;
			const bool bMark = (X == 14 || X == 15) && Y >= 11 && Y <= 18;
			Put(X, Y, DeckZ - 1, bRim ? Hazard : (bMark ? ConsoleLit : Steel));
		}
	}
	// (Claude di Manu) il portellone di poppa e' APERTO: si esce a piedi sullo scafo dell'incrociatore
	for (int32 Y = 4; Y <= Wid - 5; ++Y) { for (int32 Z = DeckZ; Z <= DeckZ + 6; ++Z) { Put(0, Y, Z, (Z == DeckZ + 6 || Y == 4 || Y == Wid - 5) ? Hazard : Air); } }
	Fill(2, 3, 2, 3, DeckZ, DeckZ + 1, CrateMil); Fill(2, 2, 4, 4, DeckZ, DeckZ, CrateMil);
	// (Claude di Manu) LA PISTA SUL TETTO (sopra l'hangar): ci si posa con la navetta. Bordo a strisce, la H accesa, le luci
	for (int32 X = 1; X <= 27; ++X)
	{
		for (int32 Y = 1; Y <= Wid - 2; ++Y)
		{
			const bool bRim = X == 1 || X == 27 || Y == 1 || Y == Wid - 2;
			const bool bH = ((Y == 9 || Y == 10 || Y == 19 || Y == 20) && X >= 8 && X <= 20) || ((X == 14 || X == 15) && Y >= 9 && Y <= 20);
			Put(X, Y, Top, bRim ? ((X + Y) % 2 ? Hazard : Lamp) : (bH ? Trim : Hull));
		}
	}
	// la BOTOLA nell'angolo del tetto e la SCALA che scende nell'hangar (gradini da mezzo metro: si salgono camminando)
	for (int32 X = 21; X <= 24; ++X) { for (int32 Y = 2; Y <= 5; ++Y) { Put(X, Y, Top, Air); } }
	for (int32 k = 0; k <= 8; ++k) { Fill(17 + k, 17 + k, 2, 5, DeckZ, DeckZ + k, k == 8 ? Hull : Steel); }
	for (int32 X = 20; X <= 25; ++X) { Put(X, 6, Top + 1, Rail); }   // la ringhiera attorno alla botola
	for (int32 Y = 1; Y <= 6; ++Y) { Put(20, Y, Top + 1, Rail); }
	Fill(25, 27, 25, 27, DeckZ, DeckZ + 1, Crate); Fill(2, 4, 25, 27, DeckZ, DeckZ, CrateMil);

	// Due corsie continue. Una porta laterale per compartimento permette di
	// entrare in plancia senza attraversare il corridoio centrale sorvegliato.
	for (int32 Lane : { 8, 19 })
	{
		for (int32 X : { 29, 50, 70, 90 })
		{
			Fill(X,X,Lane,Lane+2,DeckZ,DeckZ+4,Air);
			Fill(X,X,Lane,Lane+2,DeckZ+5,DeckZ+5,Lane == 8 ? NeonCyan : Hazard);
		}
		for (int32 X = 24; X < 104; ++X)
		{
			Put(X,Lane,DeckZ-1,Lane == 8 ? NeonCyan : Hazard);
			if (X % 8 == 0) { Put(X,Lane+1,Top,Lamp); }
		}
	}
	// Baie di carico, cavalletti, centrale di lancio a doppio schermo.
	for (int32 Y : { 8, 21 })
	{
		for (int32 X = 3; X <= 20; ++X)
		{
			for (int32 S : {-1,1}) { Put(X,Y+S*4,DeckZ-1,X % 4 ? Hazard : Lamp); }
		}
	}
	Fill(26,27,13,16,DeckZ,DeckZ+1,Steel);
	Fill(26,26,13,16,DeckZ+2,DeckZ+2,ScreenBlue);
	Fill(24,25,13,16,DeckZ-1,DeckZ-1,NeonCyan);
	// La seconda scala in plancia riporta sul tetto senza rifare il percorso.
	for (int32 K = 0; K <= 8; ++K)
	{
		Fill(99+K,99+K,4,6,DeckZ,DeckZ+K,Steel);
		if (K >= 3 && K < 8) { Fill(99+K,99+K,4,6,Top,Top,Air); }
		Put(99+K,5,DeckZ+K,Trim);
	}
	for (int32 X = 28; X < 110; ++X) { Put(X,8,Top,X % 6 ? Hazard : Lamp); }
	// Le sagome vengono inserite dopo le postazioni.

	// --- CAMERATE (sud): le brande a castello ---
	for (int32 X = 32; X <= 47; X += 3)
	{
		Fill(X, X + 1, 2, 5, DeckZ, DeckZ, Cloth); Fill(X, X + 1, 2, 5, DeckZ + 2, DeckZ + 2, Cloth);
		Put(X, 2, DeckZ + 1, Steel); Put(X, 5, DeckZ + 1, Steel);
	}
	// --- ARMERIA (nord): rastrelliere, casse militari e l'ORO del bottino ---
	for (int32 X = 32; X <= 48; X += 2) { Fill(X, X, Wid - 3, Wid - 2, DeckZ, DeckZ + 3, Steel); Put(X, Wid - 3, DeckZ + 2, Electronics); }
	Fill(33, 35, 23, 24, DeckZ, DeckZ + 1, CrateMil); Fill(44, 46, 23, 24, DeckZ, DeckZ + 1, CrateMil);
	Fill(39, 41, 23, 24, DeckZ, DeckZ, Gold); Put(40, 23, DeckZ + 1, Gold);

	// --- IL REATTORE: il nucleo acceso al centro, la ringhiera intorno, i tubi fino al soffitto ---
	for (int32 X = CapReactorX - 6; X <= CapReactorX + 6; ++X)
	{
		for (int32 Y = CapReactorY - 6; Y <= CapReactorY + 6; ++Y)
		{
			const float D = FVector2D(X - CapReactorX + 0.5f, Y - CapReactorY + 0.5f).Size();
			if (D < 2.2f) { for (int32 Z = DeckZ; Z < Top; ++Z) { Put(X, Y, Z, (Z == DeckZ || Z == Top - 1) ? Hull : JellyGlow); } }
			else if (D < 3.2f) { Put(X, Y, DeckZ, Hazard); }
			else if (D >= 5.f && D < 5.9f && Y >= 11 && Y <= 18) { Put(X, Y, DeckZ, Rail); }
		}
	}
	for (int32 k = 0; k < 4; ++k)
	{
		const int32 PX = CapReactorX + (k % 2 ? 4 : -4), PY = CapReactorY + (k / 2 ? 3 : -3);
		for (int32 Z = DeckZ; Z < Top; ++Z) { Put(PX, PY, Z, Pipe); }
	}
	// le consolle di controllo contro le pareti della sala
	for (int32 X = 54; X <= 66; X += 4) { Put(X, 1, DeckZ, ConsoleLit); Put(X, 1, DeckZ + 1, Electronics); Put(X, Wid - 2, DeckZ, ConsoleLit); Put(X, Wid - 2, DeckZ + 1, Electronics); }

	// La corsia nord resta libera anche sotto i tavoli della mensa.
	// --- MACCHINE (sud): tubi e motori; MENSA (nord): i tavoloni ---
	for (int32 X = 72; X <= 88; X += 4) { Fill(X, X + 1, 2, 4, DeckZ, DeckZ + 3, Pipe); Put(X, 3, DeckZ + 4, Electronics); }
	for (int32 X = 73; X <= 86; X += 6) { Fill(X, X + 3, 22, 23, DeckZ, DeckZ, Plank); Fill(X, X + 3, 22, 22, DeckZ, DeckZ, Sofa); Fill(X, X + 3, 24, 24, DeckZ, DeckZ, Sofa); }

	// --- LA PLANCIA: il vetro di prua, le consolle, il tavolo della mappa, la poltrona del comandante ---
	for (int32 Y = 2; Y <= Wid - 3; ++Y) { for (int32 Z = DeckZ + 1; Z <= DeckZ + 6; ++Z) { Put(Len - 1, Y, Z, GlassDark); } }
	for (int32 Y = 3; Y <= Wid - 4; ++Y) { Put(Len - 3, Y, DeckZ, (Y % 2) ? ConsoleLit : Electronics); }
	for (int32 X = 93; X <= 112; ++X) { Put(X, 1, DeckZ, Electronics); Put(X, Wid - 2, DeckZ, Electronics); if (X % 3 == 0) { Put(X, 1, DeckZ + 1, ConsoleLit); Put(X, Wid - 2, DeckZ + 1, ConsoleLit); } }
	Fill(100, 104, 13, 16, DeckZ, DeckZ, ConsoleLit);   // il tavolo della mappa
	Put(110, 14, DeckZ, Sofa); Put(110, 15, DeckZ, Sofa); Put(111, 14, DeckZ + 1, Sofa); Put(111, 15, DeckZ + 1, Sofa);   // la poltrona
	// la bandiera della flotta sopra la porta della plancia
	for (int32 Y = 12; Y <= 17; ++Y) { Put(91, Y, DeckZ + 6, Trim); Put(91, Y, DeckZ + 7, Trim); }
	StyleDeck();
	ParkCargo(0);
	ApplyDeckDamage();
	bDirty = true;
}

// Strutture, luci e arredi condividono la griglia dei danni e delle collisioni.
void AEyeSpacePirateShip::StyleDeck()
{
	const bool bChapel = Faction == 1, bNest = Faction == 2;
	const uint8 Frame = bChapel ? MarbleGold : (bNest ? BoneRib : Hull);
	const uint8 Light = bChapel ? HaloGold : (bNest ? EggGlow : NeonRed);
	const uint8 Rib = bChapel ? Marble : (bNest ? Chitin : Steel);
	const uint8 Inlay = bChapel ? Crystal : (bNest ? Vein : NeonCyan);
	for (int32 X : { 15,39,69,80,104 }) { Put(X,15,DeckZ+7,Lamp); }
	// La volta non e' una superficie piatta. Costole asimmetriche, archi di
	// marmo o travi a cassone. Quattro celle libere sopra ogni passaggio.
	for (int32 X : { 4,12,27,32,38,46,53,67,74,81,87,94,111,116 })
	{
		for (int32 S : {-1,1})
		{
			for (int32 D=0; D<14; ++D)
			{
				const int32 Y = S<0 ? 1+D : 28-D;
				const int32 Arch = bNest ? (D + (X%3) + (S>0?1:0))/3 : (bChapel ? D/4 : FMath::Min(2,D));
				const int32 Low = FMath::Clamp(4+Arch,4,7);
				// Niente pilastri nel vano scale o nelle porte.
				if ((X==27 && D>=11) || (X==38 && (Y==11 || Y==18))) { continue; }
				for (int32 H=Low; H<8; ++H)
					Put(X,Y,DeckZ+H,H==Low && (D==3 || D==10 || D==13) ? Light : (H==Low?Frame:Rib));
				if (D==0 && (X==4 || X==27 || X==53 || X==67 || X==94 || X==111))
					for (int32 H=0;H<Low;++H) { Put(X,Y,DeckZ+H,H==2?Inlay:Frame); }
			}
		}
	}
	// L'asse della navata, i cavi in canalina e le luci radenti.
	for (int32 X=2;X<118;++X)
	{
		for (int32 Y : { 12,17 })
		{
			if (X<51 || X>69)
			{
				Put(X,Y,DeckZ+7,X%5==0 ? Light : (bNest?Vein:Cable));
				if (X>28 && X<95) { Put(X,Y,DeckZ-1,X%4==0 ? Inlay : Frame); }
			}
		}
		for (int32 Y : { 0,29 })
		{
			if (X%12>=3 && X%12<=8)
			{
				for (int32 H=3; H<=5; ++H) { Put(X,Y,DeckZ+H,bNest ? (H==4?Vein:FleshRed) : GlassDark); }
				Put(X,Y,DeckZ+2,X%3==0 ? Light : Rib);
			}
		}
	}
	// Fari di attracco e meccanismi sopra i due mezzi.
	for (int32 Y : {8,21})
	{
		for (int32 X=3;X<=19;++X) { Put(X,Y,DeckZ+7,X%4==0?Lamp:Frame); }
		for (int32 X : {5,17}) for (int32 S : {-1,1})
		{
			Put(X,Y+3*S,DeckZ+6,Inlay);
			Put(X,Y+3*S,DeckZ+5,Hazard);
		}
	}
	// Camera del nucleo: due corone sfalsate, tre profili e quattro condotti.
	for (int32 A=-7;A<=7;++A) for (int32 B=-7;B<=7;++B)
	{
		const int32 D2 = A*A+B*B;
		const int32 X = 60+A, Y=15+B;
		if (D2>=36 && D2<=48) { Put(X,Y,DeckZ+7,(A+B)%3?Frame:Light); }
		if (D2>=12 && D2<=18)
		{
			Put(X,Y,DeckZ+5+(bNest && A>0?1:0),(A*B)%2?Inlay:Rib);
			Put(X,Y,DeckZ-1,Light);
		}
		if (D2>=36 && D2<=47 && Y>=11 && Y<=18) { Put(X,Y,DeckZ-1,Hazard); }
	}
	// Guardiole ai due lati del vetro di prua. Le mensole lasciano visibile il panorama.
	for (int32 S : {-1,1}) for (int32 I=0; I<7; ++I)
	{
		const int32 Y = S<0?3+I:26-I;
		const int32 X = 115-I/2;
		Put(X,Y,DeckZ,Frame);
		Put(X,Y,DeckZ+1,I%3 ? Electronics : Inlay);
		if (I%3==0) { Put(X+1,Y,DeckZ+2,ScreenBlue); }
	}
	// Postazioni: croce luminosa in infermeria, distributore a bande in armeria.
	for (int32 Y : {3,26}) for (int32 X=37;X<=42;++X)
	{
		for (int32 H=0;H<=4;++H)
		{
			const bool bCross = (X==39 || X==40 || H==2) && H>0;
			Put(X,Y,DeckZ+H, Y==3 ? (bCross?NeonGreen:TileWhite) : (H==2?GoodsYellow:Hull));
		}
	}
	for (int32 X=37;X<=42;++X) for (int32 H=0;H<=3;++H)
	{
		Put(X,5,DeckZ+H,Air);
		Put(X,4,DeckZ+H,Air);
	}
	Put(39,4,DeckZ+1,ScreenBlue);
	Put(39,25,DeckZ+1,ConsoleLit);
	// Un emblema di fazione sul fondo della plancia: iride, aureola o nido.
	for (int32 A=-5;A<=5;++A) for (int32 B=-2;B<=2;++B)
	{
		const int32 Shape = A*A+4*B*B;
		if (bChapel && Shape>=16 && Shape<=25) { Put(119,15+A,DeckZ+4+B,HaloGold); }
		if (bNest && ((A+6)%3==0 && FMath::Abs(B)<=1)) { Put(119,15+A,DeckZ+4+B,B==0?EggGlow:Chitin); }
		if (!bNest && !bChapel && Shape<=20) { Put(119,15+A,DeckZ+4+B,A==0?Pupil:(Shape<8?Iris:NeonRed)); }
	}
}

int32 AEyeSpacePirateShip::ServiceAt(const FVector& Feet) const
{
	for (int32 I=0; I<2; ++I)
	{
		if (FVector::DistSquared(Feet,ToWorld(FVector(39.5f,I==0?6.f:22.f,DeckZ))) < 128.f*128.f) { return I; }
	}
	return -1;
}

void AEyeSpacePirateShip::UseService(AEyeSurvivor* P, int32 Station)
{
	if (!P || Station<0 || Station>1 || bBreach || bSinking || ServiceAt(P->GetActorLocation())!=Station) { return; }
	if (!HasBlock(39,Station==0?4:25,1)) { P->ShowMessage(TEXT("POSTAZIONE DISTRUTTA"),2.f); return; }
	if (ServiceReady[Station]>Time)
	{
		P->ShowMessage(FString::Printf(TEXT("RICARICA TRA %d s"),FMath::CeilToInt(ServiceReady[Station]-Time)),1.5f);
		return;
	}
	if (Station==0)
	{
		if (P->GetHealth()>=100.f) { P->ShowMessage(TEXT("SALUTE AL MASSIMO"),1.5f); return; }
		P->Heal(35.f);
		P->ShowMessage(TEXT("INFERMERIA  /  CURA COMPLETATA"),2.f);
	}
	else
	{
		const FEyeGun& Weapon = P->GetGun();
		if (Weapon.bMelee || Weapon.Reserve>=Weapon.MaxReserve) { P->ShowMessage(TEXT("SELEZIONA UN'ARMA DA RIFORNIRE"),1.5f); return; }
		P->GiveAmmo(P->GetGunIndex(),Weapon.Mag);
		P->ShowMessage(TEXT("ARMERIA  /  RISERVA RIFORNITA"),2.f);
	}
	ServiceReady[Station] = Time+45.f;
}

// Lo stesso inventario resta nello scafo anche quando la sovrastruttura
// viene ricreata. In stiva i mezzi sono voxel solidi, a terra attori guidabili.
void AEyeSpacePirateShip::ParkCargo(int32 Count)
{
	if (ParkedCount == Count) { return; }
	if (Count > 0 && Count < 5 && ParkedCount >= 0) { ParkedCount=Count; return; }
	const int32 Previous = ParkedCount;
	ParkedCount = Count;
	const uint8 Paint = Faction == 0 ? RustMetal : (Faction == 1 ? TileWhite : FleshDark);
	for (int32 Bay = 0; Bay < 2; ++Bay)
	{
		if (Previous >= 0 && ((Previous >= 5+Bay) == (Count >= 5+Bay))) { continue; }
		const bool bHeavy = Bay == 1;
		const int32 Y = bHeavy ? 21 : 8;
		auto Part = [&](int32 X0,int32 X1,int32 A,int32 B,int32 Z0,int32 Z1,uint8 Material)
		{
			for (int32 X=X0;X<=X1;++X) for (int32 D=A;D<=B;++D) for (int32 H=Z0;H<=Z1;++H)
				Put(X,Y+D,DeckZ+H,Material);
		};
		Part(3,18,-3,3,0,4,Air);
		if (bHeavy) { Part(13,14,0,1,5,5,Air); }
		if (Count >= 5 + Bay) { continue; }
		if (bHeavy)
		{
			for (int32 S : {-3,3}) { Part(6,18,S,S,0,1,Hull); }
			Part(6,18,-2,2,1,2,Paint);
			Part(10,15,-2,2,3,4,Steel);
			Part(3,10,0,0,4,4,Pipe);
			Part(13,14,0,1,5,5,ConsoleLit);
		}
		else
		{
			Part(7,15,-1,1,1,1,Paint);
			Part(7,9,-1,1,2,2,Steel);
			Part(10,10,-1,1,2,3,GlassDark);
			Part(10,14,-1,1,4,4,Paint);
			for (int32 S : {-1,1})
			{
				Part(14,14,S,S,2,3,Steel);
				Part(7,7,S,S,2,2,Lamp);
				for (int32 X : {8,13}) { Part(X,X+1,S*2,S*2,0,1,Hull); }
			}
		}
	}
	bDirty = true;
}

FVector AEyeSpacePirateShip::GetHangarPoint() const { return DeckPoint(12.5f, 15.f); }
FVector AEyeSpacePirateShip::GetRoofPoint(float X, float Y) const { return ToWorld(FVector(X, Y, DeckZ + CapRoof + 1)); }
FVector AEyeSpacePirateShip::GetReactorPoint() const { return ToWorld(FVector(CapReactorX + 0.5f, CapReactorY + 0.5f, DeckZ + 2.f)); }

void AEyeSpacePirateShip::InstallSigns()
{
	const FColor Accent = Faction==0 ? FColor(255,132,90) : (Faction==1 ? FColor(255,222,140) : FColor(130,255,190));
	auto Sign = [&](const TCHAR* NameText, int32 X, int32 Y, int32 H, float Angle, float Size)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(RootComponent);
		T->SetAbsolute(true,true,true);
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(Size);
		T->SetTextRenderColor(Accent);
		T->SetText(FText::FromString(NameText));
		T->SetCastShadow(false);
		const FRotator Facing(0.f,Angle,0.f);
		const FVector Local = FVector(X+0.5f,Y+0.5f,DeckZ+H+0.5f) + Facing.Vector()*0.54f;
		T->SetWorldLocationAndRotation(ToWorld(Local),Facing);
		T->RegisterComponent();
		DeckSigns.Add(T);
		SignSupports.Add(ShipToCell(X,Y,DeckZ+H));
		SignLocations.Add(Local);
	};
	Sign(TEXT("01   /   HANGAR"),29,15,5,0.f,21.f);
	Sign(TEXT("02   /   ALLOGGI"),29,15,5,180.f,21.f);
	Sign(TEXT("03   /   REATTORE"),50,15,5,180.f,21.f);
	Sign(TEXT("04   /   MACCHINE"),70,15,5,180.f,21.f);
	Sign(TEXT("05   /   PLANCIA"),90,15,5,180.f,21.f);
	Sign(TEXT("INFERMERIA"),39,11,5,90.f,19.f);
	Sign(TEXT("ARMERIA"),39,18,5,-90.f,19.f);
	Sign(TEXT("MENSA"),80,18,5,-90.f,19.f);
	Sign(TEXT("SBARCO"),26,14,2,180.f,14.f);
}

void AEyeSpacePirateShip::DeckLighting()
{
	for (int32 I=0;I<DeckSigns.Num();++I)
	{
		DeckSigns[I]->SetVisibility(Cells.Contains(SignSupports[I]));
		DeckSigns[I]->SetWorldLocation(ToWorld(SignLocations[I]));
	}
	const int32 Nodes[] = {15,39,69,80,104};
	const FLinearColor Hue = Faction==0 ? FLinearColor(1.f,0.12f,0.04f) :
		(Faction==1 ? FLinearColor(1.f,0.72f,0.32f) : FLinearColor(0.13f,1.f,0.44f));
	const float Pulse = 0.5f+0.5f*FMath::Sin(Time*2.6f);
	const bool bAlert = bBreach || bSinking;
	for (int32 K=0; K<CabinLights.Num(); ++K)
	{
		UPointLightComponent* L = CabinLights[K];
		const int32 X = Nodes[K];
		const bool bOn = HasBlock(X,15,7);
		L->SetVisibility(bOn);
		if (!bOn) { continue; }
		L->SetWorldLocation(ToWorld(FVector(X+0.5f,15.5f,DeckZ+5.7f)));
		L->SetLightColor(bAlert ? FLinearColor(1.f,0.03f,0.01f) : (K%2 ? Hue : FLinearColor(0.45f,0.78f,1.f)));
		L->SetIntensity(bAlert ? 12000.f+90000.f*Pulse : 57000.f+5000.f*Pulse);
	}
	if (Lantern && !bAlert)
	{
		Lantern->SetIntensity(74000.f + 42000.f*Pulse);
		Lantern->SetLightColor(Hue);
	}
}

void AEyeSpacePirateShip::ApplyDeckDamage()
{
	AEyeSkyWar* Fleet = AEyeSkyWar::Get(this);
	const FEyeCapital* State = Fleet ? Fleet->DeckState(CapIndex) : nullptr;
	if (!State) { return; }
	ReactorHP = State->CoreHP;
	if (ReactorHP<=0.f && !bBreach) { bBreach=true; BreachLeft=20.f; AlarmT=0.f; }
	if (AppliedRevision==State->DeckRevision) { return; }
	AppliedRevision=State->DeckRevision;
	for (int32 I=0;I<State->DeckDamage.Num();++I)
	{
		const uint64 Word=State->DeckDamage[I];
		if (!Word) { continue; }
		for (int32 B=0;B<64;++B)
		{
			if (!(Word & (uint64(1)<<B))) { continue; }
			const int32 N=I*64+B;
			if (Cells.Remove(ShipToCell(N%120,(N/120)%30,DeckZ-1+N/3600))) { bDirty=true; }
		}
	}
}

void AEyeSpacePirateShip::UpdateCapital(float Dt, AEyeSurvivor* P)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	// (Claude di Simo) LA CABINA DI GUIDA sulla plancia (come quella della nave-casa): qui ci si siede e si guida
	{
		const AEyeSkyWar* CSW = AEyeSkyWar::Get(this);
		const bool bCmd = CSW && P && CSW->IsCommanding(P);
		if (!CapCockpit.IsBuilt() && RootComponent) { CapCockpit.Build(this, RootComponent, FEyeCockpit::HomeShip, Faction == 0 ? FLinearColor(1.f, 0.45f, 0.15f) : FLinearColor(0.45f, 0.8f, 1.f)); }
		CapCockpit.Place(DeckPoint(107.5f, 15.f), FQuat::Identity);
		CapCockpit.SetVisible(HelmOnline());
		if (HelmOnline()) { CapCockpit.Tick(Dt, FVector2D::ZeroVector, bCmd ? 1.f : 0.f, bCmd); }
	}
	if (Lantern) { Lantern->SetWorldLocation(GetReactorPoint() + FVector(0, 0, 150.f)); }
	// la corazzata del cielo e' precipitata da sola (cannonate dell'altra flotta): l'interno se ne va con lei
	AEyeSkyWar* SW = AEyeSkyWar::Get(this);
	if (!bSinking && !bBreach && SW && SW->IsCapitalSinking(CapIndex)) { Sink(true); return; }
	if (SW && !bBreach && !bSinking) { ParkCargo(SW->CargoSent(CapIndex)); ApplyDeckDamage(); }
	DeckLighting();
	if (!bBreach) { return; }
	BreachLeft -= Dt;
	AlarmT -= Dt;
	const bool bOn = P && ContainsFeet(P->GetActorLocation());
	if (Lantern) { Lantern->SetIntensity(FMath::Frac(Time * 1.5f) < 0.5f ? 400000.f : 40000.f); Lantern->SetLightColor(FLinearColor(1.f, 0.15f, 0.05f)); }
	if (AlarmT <= 0.f)
	{
		AlarmT = 1.f;
		if (bOn) { P->ShowMessage(FString::Printf(TEXT("EVACUAZIONE! ESCI SUBITO: PREMI F (TORNI ALLA NAVETTA)   %d"), FMath::Max(0, FMath::CeilToInt(BreachLeft))), 1.1f, true); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), GetReactorPoint(), 1.f, 0.6f, 9000.f); }
		if (FX) { FX->Fireball(GetReactorPoint() + FMath::VRand() * 300.f, 160.f); }
		AEyeSurvivor::Shake(this, GetReactorPoint(), 0.35f, 6000.f);
	}
	if (BreachLeft <= 0.f)
	{
		if (SW) { SW->BlowCapital(CapIndex); }
		Sink(true);
	}
}

// (Claude di Simo) LA CORAZZATA GUIDATA: la poltrona del comandante, e l'interno che segue lo scafo (senza rifare la mesh)
FVector AEyeSpacePirateShip::GetCaptainSeat() const { return DeckPoint(107.5f, 15.f) + FVector(0.f, 0.f, 5.f); }

void AEyeSpacePirateShip::ShiftCapital(const FVector& Delta)
{
	if (Delta.IsNearlyZero()) { return; }
	Offset += Delta;
	if (Mesh) { Mesh->AddWorldOffset(Delta); }
}

// ===========================================================================
// (Claude di Simo) LE NAVI PIRATA IN RETE (vedi Terra/EyeGiantNet.h)
// ===========================================================================

bool AEyeSpacePirateShip::RemoveCell(const FIntVector& C)
{
	if (Cells.Remove(C) == 0) { return false; }
	if (bCapital)
	{
		const FIntVector D = C - ShipToCell(0,0,DeckZ-1);
		if (AEyeSkyWar* Fleet = AEyeSkyWar::Get(this)) { Fleet->RecordDeckHit(CapIndex,D.X+120*D.Y+3600*D.Z); }
	}
	if (NetId != 0 && !bPuppet && EyeNet::IsNet(this) && PendingCells.Num() < 6000)
	{
		PendingCells.Add((int16)C.X); PendingCells.Add((int16)C.Y); PendingCells.Add((int16)C.Z);
	}
	return true;
}

void AEyeSpacePirateShip::ApplyNetCells(const TArray<int16>& In)
{
	int32 Removed = 0;
	for (int32 i = 0; i + 2 < In.Num(); i += 3)
	{
		if (Cells.Remove(FIntVector(In[i], In[i + 1], In[i + 2])) > 0) { ++Removed; }
	}
	if (Removed > 0) { bDirty = true; }
}

void AEyeSpacePirateShip::PuppetFire(const FVector& From, const FVector& InVel)
{
	if (AEyeTerraSpace* Space = AEyeTerraSpace::Get(this)) { Space->FireCannonball(From, InVel, false, this); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(From, FLinearColor(1.f, 0.4f, 0.15f), 12.f, 1600.f, 0.15f);
		FX->Smoke(From, 3, 130.f, FLinearColor(0.3f, 0.28f, 0.26f), 2.5f, 20.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("naval_gun"), From, 1.f, FMath::FRandRange(0.8f, 0.95f), 14000.f); }
}

void AEyeSpacePirateShip::TickPuppet(float Dt)
{
	if (bGrapple) { UpdateGrapple(Dt); return; }
	if (bDockedNow) { return; }
	// chi e' sul ponte (guardato PRIMA di muovere la nave) viaggia con lei
	AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
	AEyeSurvivor* P = Space ? Space->GetPlayer() : nullptr;
	const bool bOn = P && !bSinking && ContainsFeet(P->GetActorLocation());
	const FVector Old = Offset;
	const bool bJump = FVector::Dist(Offset, NetOffset) > 20000.f;
	Offset = bJump ? NetOffset : FMath::VInterpTo(Offset, NetOffset, Dt, 6.f);
	Vel = Dt > 0.f ? (Offset - Old) / Dt : FVector::ZeroVector;
	if (bOn) { P->SetActorLocation(P->GetActorLocation() + (Offset - Old)); }
}

AEyeSpacePirateShip* AEyeSpacePirateShip::FindByNetId(const UObject* Ctx, int32 Id)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W || Id == 0) { return nullptr; }
	for (TActorIterator<AEyeSpacePirateShip> It(W); It; ++It) { if (It->NetId == Id) { return *It; } }
	return nullptr;
}

void AEyeSpacePirateShip::PublishNet(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	AEyeNetState* NS = AEyeNetState::Get(Ctx);
	if (!World || !NS) { return; }
	TArray<FEyeNetPirate> L;
	for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It)
	{
		AEyeSpacePirateShip* S = *It;
		if (S->bCapital || S->bPuppet) { continue; }   // gli interni delle corazzate li fa ognuno (Terra/EyeSkyWar)
		if (S->NetId == 0) { S->NetId = ++PirateNet::NextNetId; }
		FEyeNetPirate E;
		E.Id = S->NetId;
		E.Seed = S->NetSeed;
		E.Dir = (int8)S->Dir;
		E.Side = (int8)S->Side;
		E.bCruiser = S->bCruiser;
		E.Faction = (int8)S->Faction;
		E.Offset = S->Offset;
		E.Flags = (S->bDisabled ? 1 : 0) | (S->bSinking ? 2 : 0) | (S->bCaptured ? 4 : 0) | (S->bGrapple ? 8 : 0) | (S->bDockedNow ? 16 : 0) | (S->bProvoked ? 32 : 0);
		E.DockSlot = (int8)S->DockSlot;
		E.Health = (uint8)FMath::Clamp(FMath::RoundToInt(S->GetHealth01() * 255.f), 0, 255);
		E.General = (int16)S->GeneralId;
		for (const AEyeSpacePirate* C : S->Crew)
		{
			if (!IsValid(C) || C->IsDead()) { E.Crew.Add(-32768); E.Crew.Add(0); E.Crew.Add(0); continue; }
			E.Crew.Add((int16)FMath::Clamp(FMath::RoundToInt(C->GetDeckPos().X * 20.f), -32000, 32000));
			E.Crew.Add((int16)FMath::Clamp(FMath::RoundToInt(C->GetDeckPos().Y * 20.f), -32000, 32000));
			E.Crew.Add((int16)FMath::RoundToInt(FRotator::NormalizeAxis(C->GetYaw())));
		}
		L.Add(MoveTemp(E));
	}
	NS->Pirates = MoveTemp(L);
}

void AEyeSpacePirateShip::ClientSync(UObject* Ctx)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	const AEyeNetState* NS = AEyeNetState::Get(Ctx);
	AEyeTerraSpace* Space = AEyeTerraSpace::Get(Ctx);
	if (!World || !NS || !Space) { return; }
	AEyeSurvivor* Me = Space->GetPlayer();
	TSet<int32> Seen;
	for (const FEyeNetPirate& E : NS->Pirates)
	{
		Seen.Add(E.Id);
		AEyeSpacePirateShip* S = FindByNetId(Ctx, E.Id);
		if (!S)
		{
			if (E.Flags & 2) { continue; }   // affonda gia': non la si fa nascere adesso
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			S = World->SpawnActor<AEyeSpacePirateShip>(AEyeSpacePirateShip::StaticClass(), FTransform(FVector(E.Offset)), SP);
			if (!S) { continue; }
			S->NetId = E.Id;
			S->bPuppet = true;
			S->Setup(E.Dir, E.Side, FVector(E.Offset), E.Seed, E.bCruiser);
			S->Offset = E.Offset;
			S->SetFaction(E.Faction, Me && Me->GetFaction() == E.Faction);
			Space->AddNetPirate(S);
			UE_LOG(LogTemp, Display, TEXT("EyePirateNet: arriva la nave pirata %d (seme %d, celle %d)"), E.Id, E.Seed, S->Cells.Num());
		}
		S->NetOffset = E.Offset;
		S->Health = E.Health / 255.f * S->MaxHealth;
		if (E.General >= 0 && S->GeneralId < 0) { S->SetGeneral(E.General, FVector::ZeroVector, AEyeWar::AiGeneralName(E.General), false); }   // (Claude di Manu)
		if (E.Flags & 32) { S->bProvoked = true; }
		if ((E.Flags & 8) && !S->bGrapple && !S->bDockedNow && E.DockSlot >= 0) { S->StartGrapple(E.DockSlot); }
		if ((E.Flags & 1) && !S->bDisabled) { S->Disable(); }
		if ((E.Flags & 4) && !S->bCaptured)
		{
			S->bCaptured = true;
			S->bDisabled = true;
			if (Me && S->ContainsFeet(Me->GetActorLocation())) { S->GiveLoot(Me); }   // l'hai presa tu: il bottino e' tuo
		}
		if ((E.Flags & 2) && !S->bSinking) { S->Sink(true); }
		for (int32 i = 0; i * 3 + 2 < E.Crew.Num(); ++i)
		{
			AEyeSpacePirate* C = S->GetCrewAt(i);
			if (!IsValid(C) || C->IsDead()) { continue; }
			if (E.Crew[i * 3] == -32768) { C->DebugKill(nullptr); continue; }
			C->SetNetPose(FVector2D(E.Crew[i * 3] / 20.f, E.Crew[i * 3 + 1] / 20.f), (float)E.Crew[i * 3 + 2]);
		}
	}
	for (TActorIterator<AEyeSpacePirateShip> It(World); It; ++It)
	{
		if (It->bPuppet && !It->bSinking && !Seen.Contains(It->NetId))
		{
			// chi ospita l'ha lasciata indietro: se ci sono sopra torno a casa
			if (Me && It->ContainsFeet(Me->GetActorLocation())) { Space->ReturnHome(Me); }
			It->Destroy();
		}
	}
}

void AEyeSpacePirate::NetDamage(float Damage, AActor* By)
{
	FPointDamageEvent Ev;
	Ev.Damage = FMath::Min(Damage, 300.f);
	Ev.ShotDirection = FVector::UpVector;
	TakeDamage(Ev.Damage, Ev, nullptr, By);
}

void AEyeNetState::Multicast_PirateCells_Implementation(int32 Id, const TArray<int16>& InCells)
{
	if (HasAuthority()) { return; }
	if (AEyeSpacePirateShip* S = AEyeSpacePirateShip::FindByNetId(this, Id)) { S->ApplyNetCells(InCells); }
}

void AEyeNetState::Multicast_PirateFire_Implementation(int32 Id, FVector_NetQuantize From, FVector_NetQuantize InVel)
{
	if (HasAuthority()) { return; }
	if (AEyeSpacePirateShip* S = AEyeSpacePirateShip::FindByNetId(this, Id)) { S->PuppetFire(From, InVel); }
}

void AEyeTerraController::Server_PirateHit_Implementation(int32 Id, uint8 Kind, FVector_NetQuantize10 Local, float Damage, float Radius)
{
	AEyeSpacePirateShip* S = AEyeSpacePirateShip::FindByNetId(this, Id);
	if (!S || S->IsSinking()) { return; }
	const FVector At = FVector(Local) + S->GetFrameOffset();
	if (Kind == 0) { S->TakeCannonball(At, false); S->Provoke(); }
	else { S->TakeHit(At, FMath::Min(Damage, 500.f), FMath::Min(Radius, 600.f), GetPawn()); }
}

void AEyeTerraController::Server_PirateCrewHit_Implementation(int32 Id, int32 Index, float Damage)
{
	AEyeSpacePirateShip* S = AEyeSpacePirateShip::FindByNetId(this, Id);
	if (AEyeSpacePirate* C = S ? S->GetCrewAt(Index) : nullptr) { C->NetDamage(Damage, GetPawn()); }
}

void AEyeTerraController::Server_PirateGrapple_Implementation(int32 Id, int32 Slot)
{
	if (AEyeSpacePirateShip* S = AEyeSpacePirateShip::FindByNetId(this, Id)) { S->StartGrapple(Slot); S->OnBoarded(); }
}
