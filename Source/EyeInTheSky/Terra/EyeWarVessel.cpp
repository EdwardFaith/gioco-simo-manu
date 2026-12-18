#include "Terra/EyeWarVessel.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeSeaWar.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Core/EyeAssets.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	constexpr float VS = EyeTerra::VoxelSize;

	// LA PIANTA (x da poppa a prua, per Len 84). Le paratie dividono stiva e ponte di mezzo in stanze; le scale
	// stanno fra due paratie, a destra del corridoio (y Mid-1..Mid).
	const int32 Bulkheads[] = { 12, 24, 36, 48, 60, 70 };
	constexpr int32 Stair1X = 14;          // stiva -> ponte di mezzo
	constexpr int32 Stair2X = 38;          // ponte di mezzo -> coperta (sbuca nel castello)
	constexpr int32 CastX0 = 34, CastX1 = 50;
	constexpr int32 Stair3X = 43;          // castello -> plancia
	constexpr int32 BoardX = 27;           // il varco nel parapetto e il rampino

	struct FPalette
	{
		uint8 HullB, Accent, Inner, Floor, Light, Glass, Deck;
	};
	FPalette PaletteOf(int32 Faction)
	{
		switch (Faction)
		{
		case EyeFaction::Faithful: return { Marble, HaloGold, TileWhite, Tile, Lamp, GlassDark, Plank };
		case EyeFaction::Fnord: return { Cladding, NeonGreen, ConcreteDark, ConcreteDark, NeonGreen, GlassDark, Hull };
		default: return { RustMetal, NeonRed, ScrapWall, Plank, Lamp, GlassDark, Steel };
		}
	}

	AEyeSurvivor* LocalPlayer(const UObject* Ctx)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}

	bool KeyHit(const UObject* Ctx, const FKey& K)
	{
		UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC && PC->WasInputKeyJustPressed(K);
	}
}

// ===========================================================================
// La nave
// ===========================================================================

AEyeWarVessel::AEyeWarVessel()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FIntVector AEyeWarVessel::ShipToCell(int32 X, int32 Y, int32 Z) const
{
	if (Dir > 0) { return FIntVector(X - Len / 2, Y - Wid / 2, Z); }
	return FIntVector(Len / 2 - X - 1, Wid / 2 - Y - 1, Z);
}

FVector AEyeWarVessel::ToWorld(const FVector& S) const
{
	const FVector C = Dir > 0 ? FVector(S.X - Len / 2, S.Y - Wid / 2, S.Z) : FVector(Len / 2 - S.X, Wid / 2 - S.Y, S.Z);
	return C * VS + Offset;
}

FVector AEyeWarVessel::ToShip(const FVector& World) const
{
	const FVector C = (World - Offset) / VS;
	if (Dir > 0) { return FVector(C.X + Len / 2, C.Y + Wid / 2, C.Z); }
	return FVector(Len / 2 - C.X, Wid / 2 - C.Y, C.Z);
}

void AEyeWarVessel::Put(int32 X, int32 Y, int32 Z, uint8 B)
{
	if (B == Air) { Cells.Remove(ShipToCell(X, Y, Z)); }
	else { Cells.Add(ShipToCell(X, Y, Z), B); }
}

bool AEyeWarVessel::IsSolidAt(int32 X, int32 Y, int32 Z) const
{
	const uint8* T = Cells.Find(ShipToCell(X, Y, Z));
	return T && *T;
}

bool AEyeWarVessel::IsWalkable(float X, float Y, int32 Floor) const
{
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	return IsSolidAt(IX, IY, Floor) && !IsSolidAt(IX, IY, Floor + 1) && !IsSolidAt(IX, IY, Floor + 2) && !IsSolidAt(IX, IY, Floor + 3);
}

bool AEyeWarVessel::ClearLine(const FVector2D& A, const FVector2D& B, int32 Floor) const
{
	const float D = FVector2D::Distance(A, B);
	const int32 N = FMath::Max(1, FMath::CeilToInt(D * 2.f));
	for (int32 i = 1; i < N; ++i)
	{
		const FVector2D P = FMath::Lerp(A, B, float(i) / N);
		if (IsSolidAt(FMath::FloorToInt(P.X), FMath::FloorToInt(P.Y), Floor + 3)) { return false; }
	}
	return true;
}

int32 AEyeWarVessel::FloorOf(const FVector& Feet) const
{
	if (!ContainsFeet(Feet)) { return -1; }
	const float Z = ToShip(Feet).Z;
	const int32 Floors[] = { FloorBridge, DeckZ, FloorMid, FloorLow };
	for (int32 F : Floors) { if (Z >= F + 0.6f) { return F; } }
	return FloorLow;
}

FVector AEyeWarVessel::GetCenter() const
{
	return ToWorld(FVector(Len * 0.5f, Wid * 0.5f, DeckZ));
}

bool AEyeWarVessel::ContainsFeet(const FVector& Feet) const
{
	const FVector S = ToShip(Feet);
	return S.X >= -1.5f && S.X <= Len + 1.5f && S.Y >= -8.f && S.Y <= Wid + 8.f && S.Z >= -1.f && S.Z <= 32.f;
}

bool AEyeWarVessel::HitsHull(const FVector& P) const
{
	return Cells.Contains(AEyeVoxelWorld::ToVoxel(P - Offset));
}

bool AEyeWarVessel::FindDeck(const UObject* Ctx, const FVector& Feet, FVector& OutOffset, const TMap<FIntVector, uint8>*& OutCells)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return false; }
	for (TActorIterator<AEyeWarVessel> It(W); It; ++It)
	{
		AEyeWarVessel* V = *It;
		if (!V->bSinking && V->ContainsFeet(Feet))
		{
			OutOffset = V->Offset;
			OutCells = &V->Cells;
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Costruzione
// ---------------------------------------------------------------------------

AEyeWarVessel* AEyeWarVessel::SpawnVessel(UWorld* World, EEyeVesselKind InKind, const FVector& DeckCenter, int32 InDir, int32 InFaction, int32 Seed)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeWarVessel* V = World->SpawnActor<AEyeWarVessel>(AEyeWarVessel::StaticClass(), FTransform::Identity, P);
	if (!V) { return nullptr; }
	V->Kind = InKind;
	V->Dir = InDir >= 0 ? 1 : -1;
	V->Faction = FMath::Clamp(InFaction, 0, (int32)EyeFaction::Count - 1);
	V->MaxHealth = InKind == EEyeVesselKind::Sea ? 240.f : 190.f;
	V->Health = V->MaxHealth;
	// il centro del ponte di coperta (x Len/2, y Wid/2, z DeckZ) va in DeckCenter
	V->Offset = DeckCenter - FVector(0.f, 0.f, DeckZ * VS);
	V->Home = DeckCenter;
	V->PatrolPhase = FMath::FRandRange(0.f, 6.f);
	V->NextSalvo = FMath::FRandRange(8.f, 14.f);
	V->SetActorLocation(V->Offset);
	V->Build(Seed);

	V->Mesh = NewObject<UProceduralMeshComponent>(V);
	V->Mesh->SetupAttachment(V->RootComponent);
	V->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	V->Mesh->bNeverDistanceCull = true;
	V->Mesh->RegisterComponent();
	V->Mesh->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta sulla nave
	V->Remesh();

	V->Label = NewObject<UTextRenderComponent>(V);
	V->Label->SetupAttachment(V->RootComponent);
	V->Label->SetHorizontalAlignment(EHTA_Center);
	V->Label->SetWorldSize(300.f);
	V->Label->SetTextRenderColor(EyeFaction::Color(V->Faction).ToFColor(true));
	V->Label->RegisterComponent();
	V->Label->SetRelativeLocation(V->ToWorld(FVector(V->Len * 0.5f, V->Wid * 0.5f, 34.f)) - V->Offset);

	// le luci dentro (una per stanza grande) e il faro sulla plancia
	auto AddLight = [V](const FVector& S, const FLinearColor& C, float I, float Rad)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(V);
		L->SetupAttachment(V->RootComponent);
		L->SetRelativeLocation(V->ToWorld(S) - V->Offset);
		L->SetIntensity(I);
		L->SetAttenuationRadius(Rad);
		L->SetLightColor(C);
		L->SetCastShadows(false);
		L->RegisterComponent();
		V->Lights.Add(L);
	};
	const float Mid = V->Wid * 0.5f;
	const FLinearColor Warm(1.f, 0.8f, 0.55f), Fac = EyeFaction::Color(V->Faction);
	for (float X : { 6.f, 30.f, 54.f }) { AddLight(FVector(X, Mid, FloorLow + 3.5f), FLinearColor(1.f, 0.55f, 0.3f), 9000.f, 1400.f); }
	for (float X : { 6.f, 18.f, 30.f, 42.f, 54.f, 65.f }) { AddLight(FVector(X, Mid, FloorMid + 3.5f), Warm, 8000.f, 1100.f); }
	AddLight(FVector(42.f, Mid, DeckZ + 4.f), Warm, 9000.f, 1200.f);
	AddLight(FVector(46.f, Mid, FloorBridge + 3.5f), Fac, 12000.f, 1400.f);
	AddLight(FVector(V->Len * 0.5f, Mid, DeckZ + 16.f), Fac, 80000.f, 5000.f);

	V->SpawnCrew();
	UE_LOG(LogTemp, Display, TEXT("EyeWarVessel: %s della fazione %d a %s, %d blocchi, %d marinai"), InKind == EEyeVesselKind::Sea ? TEXT("nave da guerra del mare") : TEXT("incrociatore del cielo"), V->Faction, *DeckCenter.ToString(), V->Cells.Num(), V->Crew.Num());
	return V;
}

bool AEyeWarVessel::InHull(int32 X, int32 Y, int32 Z) const
{
	if (X < 0 || X >= Len || Z < 0 || Z > DeckZ) { return false; }
	if (Z == 0 && (X < 6 || X > Len - 14)) { return false; }   // la chiglia corta
	const float Mid = Wid * 0.5f;
	float H = Mid - 0.3f;
	if (X > Len - 20) { H *= 1.f - FMath::Pow((X - (Len - 20)) / 20.f, 1.5f) * 0.85f; }   // la prua a punta
	if (X < 3) { H *= 0.9f; }
	const float T = FMath::Clamp(Z / 4.f, 0.f, 1.f);
	H *= 0.55f + 0.45f * FMath::Sqrt(T);
	return FMath::Abs(Y + 0.5f - Mid) <= H;
}

void AEyeWarVessel::Build(int32 Seed)
{
	FRandomStream R(Seed);
	Cells.Reset();
	GunSpots.Reset();
	BuildHull(R);
	BuildInterior(R);
	BuildTop(R);
}

void AEyeWarVessel::BuildHull(FRandomStream& R)
{
	const FPalette Pal = PaletteOf(Faction);
	const bool bSea = Kind == EEyeVesselKind::Sea;
	for (int32 X = 0; X < Len; ++X)
	for (int32 Y = -1; Y <= Wid; ++Y)
	for (int32 Z = 0; Z <= DeckZ; ++Z)
	{
		if (!InHull(X, Y, Z)) { continue; }
		const bool bShell = Z == DeckZ || !InHull(X + 1, Y, Z) || !InHull(X - 1, Y, Z) || !InHull(X, Y + 1, Z) || !InHull(X, Y - 1, Z) || !InHull(X, Y, Z - 1);
		if (bShell)
		{
			uint8 B = Pal.HullB;
			if (Z == DeckZ) { B = Pal.Deck; }
			else if (Z <= 1) { B = Steel; }
			else if (bSea && Z == 3) { B = RustMetal; }   // la linea di galleggiamento
			else if (Z == DeckZ - 2) { B = Pal.Accent; }   // la fascia della fazione
			else if (Z == FloorMid + 2 && X % 4 == 1 && X > 4 && X < Len - 12) { B = WindowLit; }   // gli oblo' del ponte di mezzo
			else if (R.FRand() < 0.08f) { B = Faction == 0 ? ScrapWall : Pal.HullB; }
			Put(X, Y, Z, B);
		}
		else if (Z == FloorLow || Z == FloorMid)
		{
			Put(X, Y, Z, Pal.Floor);   // i pavimenti dei piani
		}
	}
	// il parapetto sul bordo del ponte, col varco del rampino su tutti e due i lati
	for (int32 X = 0; X < Len; ++X)
	for (int32 Y = -1; Y <= Wid; ++Y)
	{
		if (!InHull(X, Y, DeckZ)) { continue; }
		const bool bEdge = !InHull(X + 1, Y, DeckZ) || !InHull(X - 1, Y, DeckZ) || !InHull(X, Y + 1, DeckZ) || !InHull(X, Y - 1, DeckZ);
		if (bEdge && !(X >= BoardX - 1 && X <= BoardX + 2)) { Put(X, Y, DeckZ + 1, Rail); }
	}
	if (Kind == EEyeVesselKind::Sky)
	{
		// INCROCIATORE: due ali corte coi motori in punta, e gli ugelli a poppa
		for (int32 X = 28; X <= 46; ++X)
		for (int32 s = 0; s < 2; ++s)
		{
			const int32 Span = 7 - (X - 28) / 4;
			for (int32 k = 1; k <= Span; ++k)
			{
				const int32 Y = s == 0 ? -k : Wid - 1 + k;
				Put(X, Y, 6, Pal.HullB);
				if (k == Span || X == 28) { Put(X, Y, 7, Pal.Accent); }
			}
		}
		for (int32 s = 0; s < 2; ++s)
		{
			const int32 Y = s == 0 ? -6 : Wid + 5;
			for (int32 X = 26; X <= 34; ++X) { for (int32 dz = 5; dz <= 7; ++dz) { Put(X, Y, dz, X == 26 ? Ember : Steel); } }
		}
		for (int32 Y = 5; Y < Wid - 5; Y += 3)
		for (int32 Z = 4; Z <= 9; Z += 3)
		{
			Put(-1, Y, Z, Ember); Put(-1, Y + 1, Z, Ember);
			Put(-1, Y, Z + 1, NeonRed); Put(-1, Y + 1, Z + 1, NeonRed);
		}
	}
	else
	{
		// NAVE DEL MARE: la chiglia d'acciaio e l'ancora sulla prua
		for (int32 X = 8; X < Len - 14; ++X) { Put(X, int32(Wid * 0.5f), -1, Steel); }
		Put(Len - 6, 2, DeckZ - 3, Steel); Put(Len - 6, 2, DeckZ - 4, Steel); Put(Len - 7, 2, DeckZ - 4, Steel);
	}
}

void AEyeWarVessel::BuildInterior(FRandomStream& R)
{
	const FPalette Pal = PaletteOf(Faction);
	const int32 Mid = Wid / 2;   // il corridoio: y Mid-1 .. Mid
	// solo dentro lo scafo e non nel guscio
	auto Inner = [&](int32 X, int32 Y, int32 Z) { return InHull(X, Y, Z) && InHull(X + 1, Y, Z) && InHull(X - 1, Y, Z) && InHull(X, Y + 1, Z) && InHull(X, Y - 1, Z); };
	auto PutIn = [&](int32 X, int32 Y, int32 Z, uint8 B) { if (Inner(X, Y, Z)) { Put(X, Y, Z, B); } };
	const int32 Floors[2] = { FloorLow, FloorMid };

	// --- le paratie con la porta in mezzo (alta come una persona) ---
	for (int32 F : Floors)
	{
		for (int32 BX : Bulkheads)
		{
			for (int32 Y = 0; Y < Wid; ++Y)
			for (int32 Z = F + 1; Z <= F + 4; ++Z)
			{
				if (Y >= Mid - 1 && Y <= Mid) { continue; }   // la porta
				PutIn(BX, Y, Z, Pal.Inner);
			}
			PutIn(BX, Mid - 2, F + 2, Pal.Light);   // la luce accanto alla porta
		}
	}
	// --- le stanze: [stiva] sala macchine, magazzino, deposito / [mezzo] alloggi, mensa, armeria, infermeria, comando, santabarbara ---
	auto RoomRange = [&](int32 i, int32& X0, int32& X1)
	{
		X0 = i == 0 ? 2 : Bulkheads[i - 1] + 1;
		X1 = i < (int32)UE_ARRAY_COUNT(Bulkheads) ? Bulkheads[i] - 1 : Len - 8;
	};
	const int32 NumRooms = UE_ARRAY_COUNT(Bulkheads) + 1;
	for (int32 i = 0; i < NumRooms; ++i)
	{
		int32 X0, X1;
		RoomRange(i, X0, X1);
		// STIVA
		{
			const int32 F = FloorLow;
			if (i <= 1)
			{
				// SALA MACCHINE: due motori (acciaio, il nucleo che brucia), tubi sul soffitto
				for (int32 X = X0 + 1; X <= X1 - 1; ++X)
				{
					for (int32 s = 0; s < 2; ++s)
					{
						const int32 Y0 = s == 0 ? 2 : Mid + 3;
						for (int32 Y = Y0; Y < Y0 + 3; ++Y)
						for (int32 Z = F + 1; Z <= F + 3; ++Z)
						{
							const bool bCore = Y == Y0 + 1 && Z == F + 2 && X % 3 == 0;
							PutIn(X, Y, Z, bCore ? Ember : (Z == F + 3 ? Pipe : Steel));
						}
					}
				}
			}
			else if (i <= 3)
			{
				// MAGAZZINO: casse militari impilate lungo i fianchi
				for (int32 X = X0 + 1; X <= X1 - 1; X += 2)
				for (int32 Y : { 2, 3, Wid - 4, Wid - 3 })
				for (int32 Z = F + 1; Z <= F + 1 + R.RandRange(0, 2); ++Z) { PutIn(X, Y, Z, R.RandBool() ? CrateMil : Crate); }
			}
			else
			{
				// DEPOSITO: barili di polvere, sacchi
				for (int32 k = 0; k < 10; ++k) { PutIn(R.RandRange(X0 + 1, X1 - 1), R.RandBool() ? R.RandRange(2, Mid - 3) : R.RandRange(Mid + 2, Wid - 3), F + 1, R.RandBool() ? GoodsRed : GoodsYellow); }
			}
		}
		// PONTE DI MEZZO
		{
			const int32 F = FloorMid;
			switch (i)
			{
			case 0:
			case 1:
				// ALLOGGI: brande a due piani lungo i fianchi, armadietti
				for (int32 X = X0 + 1; X <= X1 - 1; X += 3)
				{
					for (int32 Y : { 2, 3, Wid - 4, Wid - 3 }) { PutIn(X, Y, F + 1, Sofa); PutIn(X, Y, F + 3, Cloth); PutIn(X + 1, Y, F + 3, Cloth); }
					PutIn(X + 1, 2, F + 1, Pal.Inner);
				}
				break;
			case 2:
				// MENSA: tavoli lunghi ai due lati del corridoio, il fornello
				for (int32 X = X0 + 2; X <= X1 - 2; ++X) { PutIn(X, Mid - 4, F + 1, Plank); PutIn(X, Mid + 3, F + 1, Plank); }
				PutIn(X0 + 1, 2, F + 1, Hob); PutIn(X0 + 1, 3, F + 1, Hob);
				break;
			case 3:
				// ARMERIA: rastrelliere e casse di munizioni
				for (int32 X = X0 + 1; X <= X1 - 1; ++X) { PutIn(X, 2, F + 1, CrateMil); PutIn(X, 2, F + 2, Steel); PutIn(X, Wid - 3, F + 1, CrateMil); }
				break;
			case 4:
				// INFERMERIA: lettini bianchi e una luce forte
				for (int32 X = X0 + 1; X <= X1 - 1; X += 3) { PutIn(X, 2, F + 1, TileWhite); PutIn(X, 3, F + 1, Cloth); PutIn(X, Wid - 3, F + 1, TileWhite); PutIn(X, Wid - 4, F + 1, Cloth); }
				break;
			case 5:
				// SALA COMANDO: consolle accese e il tavolo delle mappe
				for (int32 X = X0 + 1; X <= X1 - 1; ++X) { PutIn(X, 2, F + 1, ConsoleLit); PutIn(X, Wid - 3, F + 1, ConsoleLit); }
				PutIn(X0 + 3, Mid - 3, F + 1, Electronics); PutIn(X0 + 4, Mid - 3, F + 1, Electronics);
				break;
			default:
				// SANTABARBARA a prua: polvere e proiettili (attenzione ai razzi)
				for (int32 k = 0; k < 8; ++k) { PutIn(R.RandRange(X0 + 1, X1), R.RandBool() ? 2 : Wid - 3, F + 1 + R.RandRange(0, 1), GoodsYellow); }
				break;
			}
		}
	}
	// --- le scale: un gradino per blocco, e il buco nel pavimento di sopra ---
	auto Stairs = [&](int32 SX, int32 Y0, int32 FromF, int32 ToF)
	{
		const int32 Steps = ToF - FromF - 1;
		for (int32 k = 0; k < Steps; ++k)
		for (int32 Y = Y0; Y < Y0 + 2; ++Y)
		{
			for (int32 Z = FromF + 1; Z <= FromF + 1 + k; ++Z) { Put(SX + k, Y, Z, Z == FromF + 1 + k ? Pal.Floor : Pal.Inner); }
			for (int32 Z = FromF + 2 + k; Z <= ToF; ++Z) { Put(SX + k, Y, Z, Air); }   // la testa passa: via il soffitto
		}
		// davanti e dietro all'arrivo niente ostacoli
		for (int32 Y = Y0; Y < Y0 + 2; ++Y) { for (int32 Z = ToF + 1; Z <= ToF + 4; ++Z) { Put(SX + Steps, Y, Z, Air); Put(SX + Steps + 1, Y, Z, Air); } }
		for (int32 Y = Y0; Y < Y0 + 2; ++Y) { for (int32 Z = FromF + 1; Z <= FromF + 4; ++Z) { Put(SX - 1, Y, Z, Air); } }
	};
	Stairs(Stair1X, Mid + 1, FloorLow, FloorMid);
	Stairs(Stair2X, Mid + 1, FloorMid, DeckZ);
	// le lampade nel soffitto della stiva (sono nel pavimento di sopra)
	for (int32 X = 4; X < Len - 10; X += 6) { if (Inner(X, Mid - 1, FloorMid)) { Put(X, Mid - 1, FloorMid, Pal.Light); } }
}

void AEyeWarVessel::BuildTop(FRandomStream& R)
{
	const FPalette Pal = PaletteOf(Faction);
	const int32 Mid = Wid / 2;
	const int32 Y0 = 3, Y1 = Wid - 4;
	const int32 A0 = DeckZ + 1, ATop = FloorBridge - 1;      // il piano del castello
	const int32 B0 = FloorBridge + 1, BTop = FloorBridge + 4; // la plancia
	// --- IL CASTELLO: muri, finestre, due porte (poppa e prua), il pavimento della plancia ---
	for (int32 X = CastX0; X <= CastX1; ++X)
	for (int32 Y = Y0; Y <= Y1; ++Y)
	{
		const bool bWall = X == CastX0 || X == CastX1 || Y == Y0 || Y == Y1;
		for (int32 Z = A0; Z <= ATop; ++Z)
		{
			if (!bWall) { Put(X, Y, Z, Air); continue; }
			const bool bDoor = (X == CastX0 || X == CastX1) && Y >= Mid - 1 && Y <= Mid && Z <= A0 + 3;
			if (bDoor) { Put(X, Y, Z, Air); continue; }
			Put(X, Y, Z, (Z == A0 + 2 && (X + Y) % 3 == 0) ? WindowLit : Pal.HullB);
		}
		Put(X, Y, FloorBridge, bWall ? Pal.Accent : Pal.Floor);
		// LA PLANCIA, sopra: vetri tutt'intorno, piu' larghi verso prua
		for (int32 Z = B0; Z <= BTop; ++Z)
		{
			if (!bWall) { Put(X, Y, Z, Air); continue; }
			const bool bGlass = (Z == B0 + 1 || Z == B0 + 2) && !(Y == Y0 && X == CastX0) && !(Y == Y1 && X == CastX0);
			Put(X, Y, Z, bGlass ? Pal.Glass : Pal.HullB);
		}
		Put(X, Y, BTop + 1, bWall ? Pal.Accent : Pal.HullB);   // il tetto
	}
	// la scala dal castello alla plancia, lungo il muro di sinistra
	{
		const int32 SX = Stair3X, SY = Y0 + 1;
		const int32 Steps = FloorBridge - DeckZ - 1;
		for (int32 k = 0; k < Steps; ++k)
		for (int32 Y = SY; Y < SY + 2; ++Y)
		{
			for (int32 Z = A0; Z <= DeckZ + 1 + k; ++Z) { Put(SX + k, Y, Z, Z == DeckZ + 1 + k ? Pal.Floor : Pal.Inner); }
			for (int32 Z = DeckZ + 2 + k; Z <= FloorBridge; ++Z) { Put(SX + k, Y, Z, Air); }
		}
		for (int32 Y = SY; Y < SY + 2; ++Y) { for (int32 Z = B0; Z <= BTop; ++Z) { Put(SX + Steps, Y, Z, Air); } }
	}
	// in plancia: le consolle verso prua, il timone e la poltrona del capitano, la mappa
	for (int32 Y = Y0 + 2; Y <= Y1 - 2; ++Y) { Put(CastX1 - 1, Y, B0, ConsoleLit); }
	Put(CastX1 - 3, Mid, B0, Bark); Put(CastX1 - 3, Mid - 1, B0, Bark);   // il timone
	Put(CastX0 + 3, Mid, B0, Sofa); Put(CastX0 + 3, Mid - 1, B0, Sofa);   // la poltrona del capitano
	Put(CastX0 + 6, Y1 - 2, B0, Electronics);
	// nel castello: la sala radio
	for (int32 X = CastX0 + 2; X <= CastX0 + 5; ++X) { Put(X, Y1 - 1, A0, ConsoleLit); }
	// l'antenna e il faro sul tetto
	for (int32 Z = BTop + 2; Z <= BTop + 9; ++Z) { Put(CastX0 + 4, Mid, Z, Steel); }
	Put(CastX0 + 4, Mid, BTop + 10, Pal.Light);
	for (int32 Y = Mid - 4; Y <= Mid + 3; ++Y) { Put(CastX0 + 4, Y, BTop + 7, Steel); }

	// --- IL FUMAIOLO (mare) o le prese d'aria dei motori (cielo), dietro al castello ---
	if (Kind == EEyeVesselKind::Sea)
	{
		for (int32 X = CastX0 - 6; X <= CastX0 - 3; ++X)
		for (int32 Y = Mid - 2; Y <= Mid + 1; ++Y)
		for (int32 Z = DeckZ + 1; Z <= DeckZ + 9; ++Z)
		{
			const bool bShellF = X == CastX0 - 6 || X == CastX0 - 3 || Y == Mid - 2 || Y == Mid + 1;
			if (bShellF) { Put(X, Y, Z, Z >= DeckZ + 8 ? Scorched : (Z == DeckZ + 5 ? Pal.Accent : Pal.HullB)); }
		}
	}
	else
	{
		for (int32 X = 6; X <= 12; ++X) { for (int32 Y : { 4, Wid - 5 }) { Put(X, Y, DeckZ + 1, Steel); Put(X, Y, DeckZ + 2, X == 6 ? Ember : Steel); } }
	}

	// --- LE TORRETTE: una a poppa, due a prua (base, cupola, due canne). Le bocche sono i GunSpots ---
	auto Turret = [&](int32 CX, int32 Face)
	{
		for (int32 X = CX - 2; X <= CX + 1; ++X)
		for (int32 Y = Mid - 2; Y <= Mid + 1; ++Y)
		{
			Put(X, Y, DeckZ + 1, Steel);
			Put(X, Y, DeckZ + 2, Pal.HullB);
		}
		Put(CX - 1, Mid - 1, DeckZ + 3, Pal.Accent); Put(CX, Mid, DeckZ + 3, Pal.Accent);
		for (int32 k = 1; k <= 6; ++k)
		{
			const int32 X = Face > 0 ? CX + 1 + k : CX - 2 - k;
			Put(X, Mid - 1, DeckZ + 2, Pipe);
			Put(X, Mid, DeckZ + 2, Pipe);
		}
		GunSpots.Add(FVector(Face > 0 ? CX + 8.5f : CX - 8.5f, Mid, DeckZ + 2.5f));
	};
	Turret(18, -1);
	Turret(57, 1);
	Turret(66, 1);
	// casse sul ponte, una scialuppa
	for (int32 i = 0; i < 5; ++i)
	{
		const int32 X = R.RandRange(4, 14), Y = R.RandBool() ? 2 : Wid - 3;
		if (!IsSolidAt(X, Y, DeckZ + 1) && InHull(X, Y, DeckZ)) { Put(X, Y, DeckZ + 1, R.RandBool() ? CrateMil : Crate); }
	}
	// il rampino (dove si arriva con l'arrembaggio e dove si riparte): una lanterna accanto al varco
	Put(BoardX - 2, 1, DeckZ + 1, Pal.Light);
}

void AEyeWarVessel::Remesh()
{
	if (!Mesh) { return; }
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	static const FIntVector Dirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	for (const TPair<FIntVector, uint8>& It : Cells)
	{
		const FIntVector C = It.Key;
		FLinearColor Col = BlockColor(It.Value);
		Col.A = Block(It.Value & 0x7F).Emissive;
		const FVector2D UV(BlockPattern(It.Value & 0x7F), 0.0);
		for (const FIntVector& D : Dirs)
		{
			if (Cells.Contains(C + D)) { continue; }
			const FVector N(D);
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 sgn = D.X + D.Y + D.Z;
			const int32 V0 = Verts.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = C[d] + (sgn > 0 ? 1 : 0);
				P[u] = C[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = C[v] + (k >= 2 ? 1 : 0);
				Verts.Add(P * VS);
				Normals.Add(N);
				Colors.Add(Col);
				UVs.Add(UV);
			}
			if (sgn > 0) { Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
		}
	}
	Mesh->ClearAllMeshSections();
	Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), false, false);
	Mesh->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));   // il disegno segue la nave
	bDirty = false;
	RemeshTimer = 0.15f;
}

// ---------------------------------------------------------------------------
// L'equipaggio
// ---------------------------------------------------------------------------

void AEyeWarVessel::SpawnCrew()
{
	UWorld* W = GetWorld();
	if (!W) { return; }
	FRandomStream R(GetUniqueID());
	// quanti per piano e fra quali x
	struct FPost { int32 Floor; int32 X0; int32 X1; int32 N; bool bCaptain; };
	const FPost Posts[] = {
		{ FloorLow, 2, 23, 2, false },      // sala macchine
		{ FloorLow, 37, 59, 1, false },     // magazzino
		{ FloorMid, 2, 23, 2, false },      // alloggi
		{ FloorMid, 25, 47, 2, false },     // mensa e armeria
		{ FloorMid, 49, 69, 2, false },     // infermeria e sala comando
		{ DeckZ, 4, 33, 2, false },         // coperta, a poppa
		{ DeckZ, 51, 74, 2, false },        // coperta, a prua
		{ DeckZ, CastX0 + 1, CastX1 - 1, 1, false },   // nel castello
		{ FloorBridge, CastX0 + 1, CastX1 - 2, 1, false },
		{ FloorBridge, CastX0 + 1, CastX0 + 5, 1, true },   // il capitano in plancia
	};
	for (const FPost& P : Posts)
	{
		for (int32 n = 0; n < P.N; ++n)
		{
			// un posto dove stare in piedi (si prova a caso)
			FVector2D Spot(-1.f, -1.f);
			for (int32 Try = 0; Try < 60; ++Try)
			{
				const FVector2D T(R.FRandRange(P.X0, P.X1) + 0.5f, R.FRandRange(1.f, Wid - 1.f));
				if (IsWalkable(T.X, T.Y, P.Floor)) { Spot = T; break; }
			}
			if (Spot.X < 0.f) { continue; }
			FActorSpawnParameters SP;
			SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEyeVesselCrew* C = W->SpawnActor<AEyeVesselCrew>(AEyeVesselCrew::StaticClass(), FTransform(ToWorld(FVector(Spot.X, Spot.Y, P.Floor + 1))), SP);
			if (C)
			{
				C->Init(this, Spot, P.Floor, P.bCaptain);
				Crew.Add(C);
			}
		}
	}
}

int32 AEyeWarVessel::CrewAlive() const
{
	int32 N = 0;
	for (const AEyeVesselCrew* C : Crew) { if (IsValid(C) && !C->IsDead()) { ++N; } }
	return N;
}

void AEyeWarVessel::OnCrewDied(AEyeVesselCrew* Who, AActor* Killer)
{
	if (bCaptured || CrewAlive() > 0) { return; }
	AEyeSurvivor* P = Cast<AEyeSurvivor>(Killer);
	if (!P) { P = LocalPlayer(this); }
	if (!P || !ContainsFeet(P->GetActorLocation())) { return; }   // morti sotto le cannonate: niente bottino
	bCaptured = true;
	bDisabled = true;
	GiveLoot(P);
}

void AEyeWarVessel::GiveLoot(AEyeSurvivor* To)
{
	FRandomStream R(GetUniqueID() * 17 + int32(Time * 10.f));
	const int32 Teeth = R.RandRange(80, 140), Pow = R.RandRange(6, 12), Cry = R.RandRange(2, 5), Scr = R.RandRange(15, 30), Gld = R.RandRange(2, 5), Med = R.RandRange(2, 4);
	To->GiveItem(EyeItems::Teeth, Teeth);
	To->GiveItem(EyeItems::Powder, Pow);
	To->GiveItem(EyeItems::Crystals, Cry);
	To->GiveItem(EyeItems::Scrap, Scr);
	To->GiveItem(EyeItems::Gold, Gld);
	To->GiveItem(EyeItems::Medkit, Med);
	To->ShowMessage(FString::Printf(TEXT("NAVE CONQUISTATA! BOTTINO: %d DENTI D'ORO, %d ORO, %d POLVERE, %d CRISTALLI, %d ROTTAMI, %d MEDICINE. F AL RAMPINO PER ANDARE VIA"), Teeth, Gld, Pow, Cry, Scr, Med), 7.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("coins"), 1.f); }
}

// ---------------------------------------------------------------------------
// I colpi
// ---------------------------------------------------------------------------

void AEyeWarVessel::TakeHit(const FVector& P, float Damage, float Radius, AActor* By)
{
	if (bSinking) { return; }
	const FIntVector Hit = AEyeVoxelWorld::ToVoxel(P - Offset);
	const uint8* T = Cells.Find(Hit);
	const FLinearColor Col = T ? BlockColor(*T) : FLinearColor(0.2f, 0.18f, 0.16f);
	int32 Removed = 0;
	const int32 Rad = FMath::Clamp(FMath::CeilToInt(Radius / VS), 0, 5);
	for (int32 X = -Rad; X <= Rad; ++X)
	for (int32 Y = -Rad; Y <= Rad; ++Y)
	for (int32 Z = -Rad; Z <= Rad; ++Z)
	{
		if (FVector(X, Y, Z).Size() > Rad + 0.3f) { continue; }
		if (Rad == 0 && FMath::FRand() > 0.3f) { continue; }   // una pallottola stacca un blocco ogni tanto
		if (Cells.Remove(Hit + FIntVector(X, Y, Z)) > 0) { ++Removed; }
	}
	if (Removed > 0) { bDirty = true; }
	Health -= (Rad == 0) ? Damage * 0.03f : Damage * 0.12f + Rad * 2.f;
	// chi e' vicino all'esplosione (anche dentro)
	if (Radius > 0.f)
	{
		for (AEyeVesselCrew* C : Crew)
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
		FX->Debris(P, Col, 3 + Removed, Vel, Rad == 0 ? 300.f : 800.f, Rad == 0 ? 6.f : 16.f);
		FX->Sparks(P, (P - GetCenter()).GetSafeNormal(), Rad == 0 ? 6 : 18, FLinearColor(1.f, 0.55f, 0.15f), 900.f);
		if (Rad > 0) { FX->Fireball(P, 120.f + Rad * 40.f); }
	}
	if (Rad > 0) { if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), P, 0.9f, FMath::FRandRange(0.8f, 1.1f), 9000.f); } }
	if (Health <= 0.f && !bDisabled) { Disable(); }
	else if (Health < -MaxHealth * 0.5f && !bSinking) { Sink(); }
}

AEyeWarVessel* AEyeWarVessel::RayHull(const UObject* Ctx, const FVector& Start, const FVector& InDir, float MaxDist, FVector& OutHit)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	const FVector Dir = InDir.GetSafeNormal();
	AEyeWarVessel* Best = nullptr;
	float BestT = MaxDist;
	for (TActorIterator<AEyeWarVessel> It(W); It; ++It)
	{
		AEyeWarVessel* S = *It;
		if (S->bSinking) { continue; }
		const FVector C = S->GetCenter();
		const float TC = FVector::DotProduct(C - Start, Dir);
		const float BR = S->GetBoundRadius();
		if (TC < -BR || TC > BestT + BR) { continue; }
		if (FVector::Dist(Start + Dir * FMath::Clamp(TC, 0.f, BestT), C) > BR) { continue; }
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

void AEyeWarVessel::BlastAll(const UObject* Ctx, const FVector& At, float Radius, float Damage, AActor* By)
{
	UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return; }
	for (TActorIterator<AEyeWarVessel> It(W); It; ++It)
	{
		AEyeWarVessel* S = *It;
		if (S->bSinking || FVector::Dist(S->GetCenter(), At) > S->GetBoundRadius() + Radius) { continue; }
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
				S->TakeHit(At, Damage, Radius, By);   // solo l'equipaggio vicino (una granata sul ponte)
				continue;
			}
		}
		S->TakeHit(P, Damage, FMath::Max(Radius, 60.f), By);
	}
}

void AEyeWarVessel::Disable()
{
	bDisabled = true;
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), GetCenter(), 1.f, 0.7f, 25000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Fireball(GetCenter() + FVector(0, 0, 300.f), 600.f); }
	if (AEyeSurvivor* P = LocalPlayer(this))
	{
		P->ShowMessage(Kind == EEyeVesselKind::Sea ? TEXT("LA NAVE DA GUERRA E' IN AVARIA! AVVICINATI E PREMI F PER L'ARREMBAGGIO") : TEXT("L'INCROCIATORE E' IN AVARIA! AVVICINATI E PREMI F PER L'ARREMBAGGIO"), 6.f, true);
	}
}

void AEyeWarVessel::DebugDisable()
{
	Health = 0.f;
	if (!bDisabled) { Disable(); }
}

void AEyeWarVessel::Sink()
{
	if (bSinking) { return; }
	bSinking = true;
	bDisabled = true;
	SinkTime = 0.f;
	for (AEyeVesselCrew* C : Crew) { if (IsValid(C)) { C->Destroy(); } }
	Crew.Reset();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(GetCenter(), 1000.f);
		FX->Flash(GetCenter(), FLinearColor(1.f, 0.5f, 0.2f), 40.f, 30000.f, 0.5f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), GetCenter(), 1.f, 0.55f, 45000.f); }
	AEyeSurvivor::Shake(this, GetCenter(), 0.8f, 15000.f);
	if (AEyeSurvivor* P = LocalPlayer(this); P && ContainsFeet(P->GetActorLocation()))
	{
		P->ShowMessage(Kind == EEyeVesselKind::Sea ? TEXT("AFFONDA! F AL RAMPINO O BUTTATI!") : TEXT("PRECIPITA! F AL RAMPINO O SALTA COL JETPACK!"), 4.f, true);
	}
	if (Label) { Label->SetText(FText::GetEmpty()); }
}

FVector AEyeWarVessel::BoardSpot() const
{
	return ToWorld(FVector(BoardX + 0.5f, Wid * 0.5f - 0.5f, DeckZ + 1.f));
}

// ---------------------------------------------------------------------------
// Il movimento, i cannoni, l'arrembaggio
// ---------------------------------------------------------------------------

void AEyeWarVessel::UpdateMove(float Dt, AEyeSurvivor* P)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const bool bAboard = P && !P->IsDead() && ContainsFeet(P->GetActorLocation());
	FVector Want = FVector::ZeroVector;
	if (Kind == EEyeVesselKind::Sky)
	{
		if (!bDisabled && P && !bAboard)
		{
			// di fianco al giocatore, 70 m sopra il suolo, avanti e indietro lungo la sua rotta
			const float SideY = (GetUniqueID() % 2 == 0) ? 1.f : -1.f;
			FVector T = P->GetActorLocation() + FVector(FMath::Sin(Time * 0.05f + PatrolPhase) * 6000.f, SideY * 7500.f, 0.f);
			const float G = (W && W->IsGeneratedAt(T)) ? W->GroundZ(T) : P->GetActorLocation().Z;
			T.Z = FMath::Max(G, (float)P->GetActorLocation().Z) + 7000.f + DeckZ * VS;
			Want = (T - GetCenter()) * 0.4f;
			if (Want.Size() > 1100.f) { Want = Want.GetSafeNormal() * 1100.f; }
		}
		if (bSinking) { Want = Vel + FVector(0.f, 0.f, -1500.f * Dt); }   // precipita
	}
	else
	{
		if (!bDisabled)
		{
			// avanti e indietro sul mare, vicino a dove e' nata
			PatrolPhase += Dt * 0.035f;
			const FVector T = Home + FVector(FMath::Sin(PatrolPhase) * 7000.f, 0.f, 0.f);
			Want = FVector((T - GetCenter()).X * 0.3f, 0.f, 0.f);
			Want.X = FMath::Clamp<double>(Want.X, -380.0, 380.0);
		}
		// galleggia: la chiglia (z 0) un metro sotto il pelo del mare, dondola; affondando va giu'
		const float Keel = WaterLevel * VS - 100.f + FMath::Sin(Time * 0.7f) * 18.f - (bSinking ? SinkTime * SinkTime * 12.f : 0.f);
		Want.Z = (Keel - Offset.Z) * 2.f;
	}
	Vel = bSinking && Kind == EEyeVesselKind::Sky ? Want : FMath::Lerp(Vel, Want, FMath::Clamp(Dt * 1.5f, 0.f, 1.f));
	const FVector Delta = Vel * Dt;
	if (bAboard && !Delta.IsNearlyZero())
	{
		P->SetActorLocation(P->GetActorLocation() + Delta);   // chi e' a bordo viaggia con la nave
	}
	Offset += Delta;
	SetActorLocation(Offset);
	// il cielo: precipitata a terra, esplode
	if (Kind == EEyeVesselKind::Sky && bSinking && !bCrashed && W)
	{
		const FVector C = GetCenter();
		const bool bGround = W->IsGeneratedAt(C) && C.Z - DeckZ * VS < W->GroundZ(C) + 200.f;
		if (bGround || SinkTime > 20.f)
		{
			bCrashed = true;
			if (EyeNet::IsClient(this)) { W->DetonateFX(C, 1100.f); } else { W->Detonate(C - FVector(0, 0, DeckZ * VS), 1100.f, 300.f, this); }
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(C, 20, 600.f, FLinearColor(0.1f, 0.09f, 0.08f), 10.f, 300.f); }
			Destroy();
		}
	}
}

void AEyeWarVessel::UpdateGuns(float Dt, AEyeSurvivor* P)
{
	if (bDisabled || bSinking || !P || P->IsDead() || ContainsFeet(P->GetActorLocation()))
	{
		return;
	}
	const FVector PP = P->GetActorLocation();
	if (FVector::Dist(PP, GetCenter()) > (Kind == EEyeVesselKind::Sea ? 26000.f : 30000.f)) { return; }
	if (const AEyeTerraDirector* D = AEyeTerraDirector::Get(this); D && (D->IsGrace() || D->IsSafeZone(PP, 4000.f))) { return; }
	if (P->IsShipEditing()) { return; }
	NextSalvo -= Dt;
	if (NextSalvo > 0.f) { return; }
	NextSalvo = FMath::FRandRange(9.f, 14.f);
	AEyeSkyWar* Sky = AEyeSkyWar::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	for (int32 i = 0; i < GunSpots.Num(); ++i)
	{
		const FVector Muzzle = ToWorld(GunSpots[i]);
		if (FX)
		{
			FX->Flash(Muzzle, FLinearColor(1.f, 0.55f, 0.2f), 20.f, 3000.f, 0.15f);
			FX->Smoke(Muzzle, 4, 220.f, FLinearColor(0.3f, 0.28f, 0.26f), 3.f, 40.f);
			FX->Tracer(Muzzle, PP + FMath::VRand() * 1500.f + FVector(0, 0, 3000.f), FLinearColor(1.f, 0.6f, 0.25f), 20000.f, 8.f);
		}
		if (S) { S->Play(TEXT("naval_gun"), Muzzle, 1.f, FMath::FRandRange(0.7f, 0.85f), 30000.f); }
		// la granata arriva vicino a te (l'artiglieria del cielo: fischio, poi la terra salta)
		if (Sky) { Sky->CallArtillery(PP, 700.f, 3000.f, 2.4f + i * 0.5f); }
	}
}

void AEyeWarVessel::UpdateBoarding(AEyeSurvivor* P)
{
	if (!P || P->IsDead() || P->IsInMenu() || P->IsShipEditing()) { return; }
	const FVector PP = P->GetActorLocation();
	const bool bAboard = ContainsFeet(PP);
	if (!KeyHit(this, EKeys::F)) { return; }
	if (bAboard)
	{
		// F al rampino: si torna da dove si e' venuti (o alla nave-casa, se vola)
		if (FVector::Dist(PP, BoardSpot()) > 350.f) { return; }
		const AEyeTerraBase* B = AEyeTerraBase::Get(this);
		AEyeTerraSpace* Space = AEyeTerraSpace::Get(this);
		if (B && B->IsFlying() && Space) { Space->ReturnHome(P); }
		else { P->Teleport(BoardFrom.IsZero() ? Home + FVector(0.f, 0.f, -DeckZ * VS - 2000.f) : BoardFrom); }
		P->ShowMessage(TEXT("IL RAMPINO TI RIPORTA INDIETRO"), 2.f);
		return;
	}
	if (bSinking) { return; }
	const float Range = bDisabled ? 15000.f : 6000.f;
	const float Dist = FMath::Max(0.f, (float)FVector::Dist(PP, GetCenter()) - Len * 0.5f * VS);
	if (Dist > Range) { return; }
	if (P->IsRiding() || P->GetDriving())
	{
		P->ShowMessage(TEXT("ARREMBAGGIO: PRIMA ALZATI DAL TIMONE / SCENDI DAL VEICOLO"), 2.f);
		return;
	}
	BoardFrom = PP;
	bBoardedOnce = true;
	P->Teleport(BoardSpot());
	P->ShowMessage(FString::Printf(TEXT("ARREMBAGGIO! %d NEMICI A BORDO. LE SCALE SCENDONO AI PONTI DI SOTTO, IL CAPITANO E' IN PLANCIA. F QUI AL RAMPINO PER ANDARE VIA"), CrewAlive()), 6.f, true);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("raider_shout"), GetCenter(), 1.f, 0.9f, 8000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Tracer(BoardFrom, BoardSpot(), FLinearColor(0.8f, 0.8f, 0.8f), 30000.f, 4.f); }
}

void AEyeWarVessel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	if (bSinking) { SinkTime += Dt; }
	AEyeSurvivor* P = LocalPlayer(this);
	UpdateMove(Dt, P);
	if (!IsValid(this) || IsActorBeingDestroyed()) { return; }
	UpdateGuns(Dt, P);
	UpdateBoarding(P);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);

	// in avaria: fumo e fuoco dai buchi
	FxTimer -= Dt;
	if ((bDisabled || Health < MaxHealth * 0.5f) && FX && FxTimer <= 0.f)
	{
		FxTimer = bDisabled ? 0.3f : 0.7f;
		const FVector At = ToWorld(FVector(FMath::FRandRange(6.f, Len - 8.f), FMath::FRandRange(2.f, Wid - 2.f), DeckZ + 1.f));
		FX->Smoke(At, 1, 260.f, FLinearColor(0.07f, 0.07f, 0.07f), 6.f, 180.f);
		if ((bDisabled || bSinking) && FMath::FRand() < 0.3f) { FX->Fireball(At, 110.f); }
	}
	// conquistata e lasciata: dopo un po' salta in aria
	if (bCaptured && !bSinking)
	{
		LeftTime = (P && ContainsFeet(P->GetActorLocation())) ? 0.f : LeftTime + Dt;
		if (LeftTime > 25.f) { Sink(); }
	}
	// il mare: affondata del tutto, sparisce
	if (bSinking && Kind == EEyeVesselKind::Sea && SinkTime > 30.f)
	{
		Destroy();
		return;
	}

	RemeshTimer -= Dt;
	if (bDirty && RemeshTimer <= 0.f) { Remesh(); }
	if (Label && !bSinking)
	{
		if (P)
		{
			const FVector To = P->GetActorLocation() + FVector(0, 0, 150.f) - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
		}
		const TCHAR* What = Kind == EEyeVesselKind::Sea ? TEXT("NAVE DA GUERRA") : TEXT("INCROCIATORE");
		FString Text;
		if (bCaptured) { Text = FString::Printf(TEXT("%s CONQUISTATO"), What); }
		else if (bDisabled) { Text = FString::Printf(TEXT("%s IN AVARIA - F: ARREMBAGGIO  (NEMICI %d)"), What, CrewAlive()); }
		else
		{
			const int32 Bars = FMath::CeilToInt(FMath::Clamp(Health / MaxHealth, 0.f, 1.f) * 10.f);
			Text = FString::Printf(TEXT("%s DEI %s  "), What, EyeFaction::Name(Faction)) + FString::ChrN(Bars, TEXT('|')) + FString::ChrN(10 - Bars, TEXT('.'));
		}
		Label->SetText(FText::FromString(Text));
	}
}

void AEyeWarVessel::EndPlay(const EEndPlayReason::Type Reason)
{
	for (AEyeVesselCrew* C : Crew) { if (IsValid(C)) { C->Destroy(); } }
	Crew.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------------------
// LA FLOTTA: quando arrivano e quando se ne vanno
// ---------------------------------------------------------------------------

void AEyeWarVessel::TickFleet(const UObject* Ctx, float Dt, const FVector& PlayerPos)
{
	UWorld* World = Ctx ? Ctx->GetWorld() : nullptr;
	if (!World || EyeNet::IsClient(Ctx)) { return; }
	static TWeakObjectPtr<UWorld> LastWorld;
	static float SkyTimer = 0.f, SeaTimer = 0.f;
	if (LastWorld.Get() != World)
	{
		LastWorld = World;
		SkyTimer = 150.f;   // il primo incrociatore dopo un paio di minuti e mezzo
		SeaTimer = 20.f;
	}
	AEyeSurvivor* P = LocalPlayer(Ctx);
	if (!P || !P->IsReady()) { return; }
	const int32 PlayerFaction = P->GetFaction();
	auto EnemyFaction = [PlayerFaction]() { int32 F = FMath::RandRange(0, (int32)EyeFaction::Count - 2); if (F >= PlayerFaction) { ++F; } return F; };
	const AEyeSeaWar* Sea = AEyeSeaWar::Get(Ctx);
	const bool bSeaOn = Sea && Sea->IsActive();
	int32 NSky = 0, NSea = 0;
	for (TActorIterator<AEyeWarVessel> It(World); It; ++It)
	{
		AEyeWarVessel* V = *It;
		const bool bAboard = V->ContainsFeet(PlayerPos);
		const float D = FVector::Dist2D(V->GetCenter(), PlayerPos);
		// troppo lontane (e nessuno a bordo): via
		if (!bAboard && !V->bSinking && (D > 70000.f || (V->Kind == EEyeVesselKind::Sea && !bSeaOn && D > 30000.f)))
		{
			V->Destroy();
			continue;
		}
		(V->Kind == EEyeVesselKind::Sea ? NSea : NSky) += 1;
	}
	// PROVA -EyeVesselTest: un incrociatore e (se c'e' il mare) una nave da guerra subito, e l'arrembaggio
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeVesselTest"));
	if (bTest)
	{
		static float T = 0.f;
		static TWeakObjectPtr<AEyeWarVessel> TV;
		const float Was = T;
		T += Dt;
		if (Was < 3.f && T >= 3.f)
		{
			TV = SpawnVessel(World, EEyeVesselKind::Sky, PlayerPos + FVector(6000.f, 0.f, 7000.f + DeckZ * VS), 1, EnemyFaction(), 7);
			if (bSeaOn) { SpawnVessel(World, EEyeVesselKind::Sea, Sea->GetSeaCenter() + FVector(0.f, 0.f, (WaterLevel + DeckZ) * VS), 1, EnemyFaction(), 8); }
		}
		if (Was < 6.f && T >= 6.f && TV.IsValid())
		{
			P->Teleport(TV->BoardSpot());
			UE_LOG(LogTemp, Display, TEXT("EyeVesselTest: a bordo %d, piano %d, nemici %d, blocchi %d"), TV->ContainsFeet(P->GetActorLocation()) ? 1 : 0, TV->FloorOf(P->GetActorLocation()), TV->CrewAlive(), TV->Cells.Num());
			FScreenshotRequest::RequestScreenshot(TEXT("EyeVessel_Deck"), true, false);
		}
		if (Was < 9.f && T >= 9.f && TV.IsValid())
		{
			// giu' per le scale: nel ponte di mezzo
			P->Teleport(TV->ToWorld(FVector(Stair2X - 2.5f, TV->Wid / 2.f, FloorMid + 1.f)));
			UE_LOG(LogTemp, Display, TEXT("EyeVesselTest: ponte di mezzo, piano %d (atteso %d)"), TV->FloorOf(P->GetActorLocation()), FloorMid);
			FScreenshotRequest::RequestScreenshot(TEXT("EyeVessel_Mid"), true, false);
		}
		if (Was < 12.f && T >= 12.f && TV.IsValid())
		{
			for (AEyeVesselCrew* C : TV->Crew) { if (IsValid(C)) { C->Kill(P); } }
			UE_LOG(LogTemp, Display, TEXT("EyeVesselTest: equipaggio ucciso, conquistata %d"), TV->IsCaptured() ? 1 : 0);
		}
		if (Was < 14.f && T >= 14.f) { FPlatformMisc::RequestExit(false); }
		return;
	}
	// non nei primi minuti, non a casa, non in orbita, non nell'hangar
	const AEyeTerraDirector* Dir = AEyeTerraDirector::Get(Ctx);
	const bool bCalm = !Dir || Dir->IsGrace() || Dir->IsSafeZone(PlayerPos, 8000.f) || !Dir->bSpawning || AEyeTerraSpace::InOrbit(Ctx) || P->IsShipEditing();
	SkyTimer -= Dt;
	if (NSky == 0 && SkyTimer <= 0.f && !bCalm)
	{
		SkyTimer = FMath::FRandRange(240.f, 420.f);
		const FVector Far = PlayerPos + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * 20000.f;
		AEyeWarVessel* V = SpawnVessel(World, EEyeVesselKind::Sky, Far + FVector(0.f, 0.f, 7000.f + DeckZ * VS), FMath::RandBool() ? 1 : -1, EnemyFaction(), FMath::Rand());
		if (V) { P->ShowMessage(FString::Printf(TEXT("UN INCROCIATORE DEI %s IN ARRIVO!"), EyeFaction::Name(V->GetFaction())), 4.f, true); }
	}
	SeaTimer -= Dt;
	if (bSeaOn && NSea == 0 && SeaTimer <= 0.f && !(Dir && Dir->IsGrace()))
	{
		SeaTimer = FMath::FRandRange(150.f, 260.f);
		const FVector C = Sea->GetSeaCenter() + FVector(FMath::FRandRange(-4000.f, 4000.f), FMath::FRandRange(-4000.f, 4000.f), 0.f);
		SpawnVessel(World, EEyeVesselKind::Sea, FVector(C.X, C.Y, (WaterLevel + DeckZ) * VS - 100.f), FMath::RandBool() ? 1 : -1, EnemyFaction(), FMath::Rand());
	}
}

// ===========================================================================
// L'equipaggio
// ===========================================================================

AEyeVesselCrew::AEyeVesselCrew()
{
	PrimaryActorTick.bCanEverTick = true;
	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetBoxExtent(FVector(30.f, 30.f, 90.f));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	RootComponent = Body;
	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Body);
}

UStaticMeshComponent* AEyeVesselCrew::Part(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Em)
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

void AEyeVesselCrew::Init(AEyeWarVessel* InShip, const FVector2D& InPos, int32 InFloor, bool bInCaptain)
{
	Ship = InShip;
	Pos = InPos;
	WanderTo = InPos;
	Floor = InFloor;
	bCaptain = bInCaptain;
	Health = bCaptain ? 160.f : 70.f;
	NextShot = FMath::FRandRange(1.f, 2.5f);
	Yaw = FMath::FRandRange(0.f, 360.f);
	// la divisa della fazione: Seguaci rosso scuro e acciaio, Fedeli bianco e oro, Fnord nero e verde acido
	const int32 F = InShip ? InShip->GetFaction() : 0;
	const FLinearColor Coat = F == EyeFaction::Faithful ? FLinearColor(0.8f, 0.78f, 0.72f) : (F == EyeFaction::Fnord ? FLinearColor(0.03f, 0.04f, 0.03f) : FLinearColor(0.25f, 0.03f, 0.03f));
	const FLinearColor Trim = EyeFaction::Color(F);
	const FLinearColor Pants(0.06f, 0.06f, 0.07f), Skin(0.55f, 0.4f, 0.32f), Gun(0.03f, 0.03f, 0.035f);
	const float S = bCaptain ? 1.15f : 1.f;
	Visual->SetRelativeScale3D(FVector(S));
	Visual->SetRelativeLocation(FVector(0, 0, -90.f * S));
	Part(Visual, FVector(0, -12, 18), FVector(24, 18, 36), Pants);
	Part(Visual, FVector(0, 12, 18), FVector(24, 18, 36), Pants);
	Part(Visual, FVector(0, -11, 58), FVector(18, 16, 48), Pants);
	Part(Visual, FVector(0, 11, 58), FVector(18, 16, 48), Pants);
	Part(Visual, FVector(0, 0, 112), FVector(30, 46, 64), Coat);
	Part(Visual, FVector(1, 0, 88), FVector(32, 48, 8), Trim, 0.5f);   // la cintura col colore della fazione
	Part(Visual, FVector(0, -30, 110), FVector(14, 14, 56), Coat);
	Part(Visual, FVector(0, 30, 110), FVector(14, 14, 56), Coat);
	Part(Visual, FVector(0, 0, 160), FVector(26, 26, 28), F == EyeFaction::Fnord ? FLinearColor(0.1f, 0.25f, 0.08f) : Skin);
	Part(Visual, FVector(13, 0, 164), FVector(4, 18, 5), Trim, 3.f);   // gli occhiali / la visiera
	Part(Visual, FVector(0, 0, 178), FVector(32, 32, 12), bCaptain ? Trim : Coat * 0.6f, bCaptain ? 1.f : 0.f);   // l'elmetto (il capitano: il berretto)
	Part(Visual, FVector(32, 22, 108), FVector(64, 8, 10), Gun);   // il fucile
	if (bCaptain) { Part(Visual, FVector(0, -28, 140), FVector(30, 12, 6), FLinearColor(1.f, 0.75f, 0.2f), 1.5f); }
}

void AEyeVesselCrew::Shoot(AEyeSurvivor* P)
{
	const FVector From = GetActorLocation() + FVector(0, 0, 20.f) + GetActorForwardVector() * 60.f;
	const FVector To = P->GetActorLocation() + FVector(0, 0, FMath::FRandRange(60.f, 160.f));
	const float Dist = FVector::Dist(From, To);
	const float HitChance = FMath::Clamp(0.7f - Dist / 5000.f, 0.15f, 0.65f);
	const bool bHit = FMath::FRand() < HitChance;
	const FVector End = bHit ? To : To + FMath::VRand() * 150.f;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Tracer(From, End, FLinearColor(1.f, 0.45f, 0.2f), 20000.f, 3.f);
		FX->Flash(From, FLinearColor(1.f, 0.6f, 0.3f), 6.f, 500.f, 0.08f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("shot_enemy"), From, 1.f, FMath::FRandRange(0.9f, 1.1f), 6000.f); }
	if (bHit)
	{
		const float Dmg = bCaptain ? 14.f : 9.f;
		P->TakeDamage(Dmg, FPointDamageEvent(Dmg, FHitResult(), (End - From).GetSafeNormal(), nullptr), nullptr, this);
	}
}

void AEyeVesselCrew::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	AEyeWarVessel* S = Ship.Get();
	if (!S)
	{
		Destroy();
		return;
	}
	const float Sc = bCaptain ? 1.15f : 1.f;
	if (bDead)
	{
		DeadTime += Dt;
		SetActorLocation(S->ToWorld(FVector(Pos.X, Pos.Y, Floor + 1.f)) + FVector(0, 0, 18.f));
		Visual->SetRelativeRotation(FRotator(FMath::Min(DeadTime * 400.f, 88.f), 0.f, 0.f));
		if (DeadTime > 40.f) { Destroy(); }
		return;
	}
	AEyeSurvivor* P = LocalPlayer(this);
	const bool bAlive = P && !P->IsDead();
	const bool bAboard = bAlive && S->ContainsFeet(P->GetActorLocation());
	// ti vede: sei sul suo piano e non c'e' una parete in mezzo; dal ponte vede anche chi si avvicina da fuori
	bool bSees = false;
	FVector2D PP2 = Pos;
	if (bAboard)
	{
		const FVector PS = S->ToShip(P->GetActorLocation());
		PP2 = FVector2D(PS.X, PS.Y);
		bSees = S->FloorOf(P->GetActorLocation()) == Floor && FVector2D::Distance(PP2, Pos) < 40.f && S->ClearLine(Pos, PP2, Floor);
	}
	else if (bAlive && Floor == AEyeWarVessel::DeckZ && !S->IsSinking())
	{
		bSees = FVector::Dist(P->GetActorLocation(), GetActorLocation()) < 3500.f;
	}
	if (S->IsSinking()) { bSees = false; }

	// camminare: verso di te se ti vede e sei a bordo (non troppo vicino), se no in giro nella sua stanza
	FVector2D Goal = WanderTo;
	if (bSees && bAboard)
	{
		const float D = FVector2D::Distance(PP2, Pos);
		Goal = D > 8.f ? PP2 : Pos + (Pos - PP2).GetSafeNormal() * (D < 4.f ? 1.f : 0.f);
	}
	else
	{
		WanderTimer -= Dt;
		if (WanderTimer <= 0.f)
		{
			WanderTimer = FMath::FRandRange(2.f, 5.f);
			WanderTo = Pos + FVector2D(FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-3.f, 3.f));
		}
	}
	const FVector2D To = Goal - Pos;
	const float Speed = (bSees ? 5.f : 1.8f) * Dt;   // blocchi al secondo
	if (To.Size() > 0.3f)
	{
		const FVector2D Step = To.GetSafeNormal() * FMath::Min(Speed, To.Size());
		const FVector2D Next = Pos + Step;
		if (S->IsWalkable(Next.X, Next.Y, Floor)) { Pos = Next; }
		else if (S->IsWalkable(Pos.X + Step.X, Pos.Y, Floor)) { Pos.X += Step.X; }
		else if (S->IsWalkable(Pos.X, Pos.Y + Step.Y, Floor)) { Pos.Y += Step.Y; }
		else { WanderTimer = 0.f; WanderTo = Pos; }
	}
	SetActorLocation(S->ToWorld(FVector(Pos.X, Pos.Y, Floor + 1.f)) + FVector(0, 0, 90.f * Sc));
	FVector Look = bSees ? P->GetActorLocation() - GetActorLocation() : S->ToWorld(FVector(Goal.X, Goal.Y, Floor)) - S->ToWorld(FVector(Pos.X, Pos.Y, Floor));
	Look.Z = 0.f;
	if (Look.SizeSquared() > 1.f) { Yaw = FMath::FixedTurn(Yaw, Look.Rotation().Yaw, 360.f * Dt); }
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	Visual->SetRelativeLocation(FVector(0, 0, -90.f * Sc + FMath::Abs(FMath::Sin(Time * 9.f)) * (To.Size() > 0.3f ? 5.f : 0.f)));

	// sparare: dopo un attimo per accorgersene
	SeenTime = bSees ? SeenTime + Dt : 0.f;
	NextShot -= Dt;
	if (bSees && SeenTime > 0.9f && NextShot <= 0.f)
	{
		NextShot = FMath::FRandRange(1.2f, 2.4f);
		Shoot(P);
	}
	if (bSees && FMath::FRand() < Dt * 0.1f)
	{
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("raider_shout"), GetActorLocation(), 0.8f, FMath::FRandRange(0.8f, 1.1f), 3000.f); }
	}
}

float AEyeVesselCrew::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || Damage <= 0.f) { return 0.f; }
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
		Kill(Killer);
	}
	else if (UEyeSfx* S = UEyeSfx::Get(this))
	{
		S->Play(TEXT("hurt"), GetActorLocation(), 0.8f, 0.8f, 3000.f);
	}
	return Damage;
}

void AEyeVesselCrew::Kill(AActor* By)
{
	if (bDead) { return; }
	bDead = true;
	Health = 0.f;
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("human_death"), GetActorLocation(), 1.f, 0.85f, 4000.f); }
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Blood(GetActorLocation(), FVector::UpVector, 24, 500.f); }
	if (AEyeWarVessel* S = Ship.Get()) { S->OnCrewDied(this, By); }
}
