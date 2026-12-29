#include "Terra/EyeTerraBase.h"
#include "Terra/EyeStory.h"   // (Claude di Manu) in campagna non sei di nessuno: SideOf
#include "Terra/EyeCityShield.h"
#include "Terra/EyePad.h"
#include "Terra/EyeMotion.h"
#include "EyeHullDamage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSkyWar.h"
#include "Misc/FileHelper.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeWingShip.h"
#include "Terra/EyeFlightControls.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeSpiderBot.h"
#include "UnrealClient.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeTerraItems.h"
#include "Core/EyeAssets.h"
#include "Space/EyeTerraSpace.h"   // SPAZIO
#include "Net/EyeNet.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeMesh.h"
#include "EngineUtils.h"
#include "Engine/DamageEvents.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void EyeBattleJumpTest(AEyeTerraBase* Base, float Dt);   // Terra/EyeBattleJump.cpp
void EyeDuroTest(AEyeTerraBase* Base, float Dt);   // Terra/EyeDuroTest.cpp

using namespace EyeTerra;
using namespace EyeItems;

namespace
{
	constexpr int32 PadX = 80, PadY = 46;
	/** La nave-casa: 60 x 20 x 14 voxel (30 m x 10 m x 7 m). x 0 poppa .. 59 prua.
	 *  Un ponte solo, un gradino da terra; un corridoio di 4 m (y 6..13) libero da poppa a prua;
	 *  fra le stanze archi di 4 x 3,5 m; la porta sul fianco e' di 3 x 3 m. */
	constexpr int32 ShipLen = 60, ShipW = 20;
	constexpr int32 Deck = 1;              // il pavimento; si cammina da z 2 in su
	constexpr int32 TaperFrom = ShipLen - 13;
	constexpr int32 AisleLo = 6, AisleHi = 13;
	constexpr int32 DoorX0 = 14, DoorX1 = 21;   // (Claude di Manu) i PORTELLONI dell'hangar, uno per fianco: 4 m di largo

	/** La sagoma della nave: dentro lo scafo? Una sezione tonda (pancia stretta, fianchi dritti,
	 *  dorso a cupola) che a prua si stringe, si abbassa e si alza: un muso a goccia. */
	bool InHull(int32 X, int32 Y, int32 Z)
	{
		if (X < 0 || X >= ShipLen) { return false; }
		int32 Lo, Hi;
		switch (Z)
		{
		case 0: Lo = 3; Hi = 16; break;
		case 1: case 2: case 3: case 4: case 5: case 6: case 7: Lo = 0; Hi = 19; break;
		case 8: case 9: Lo = (X>11 && X<24) ? 0 : 1; Hi = 19-Lo; break;
		case 10: Lo = 2; Hi = 17; break;
		case 11: Lo = 3; Hi = 16; break;
		case 12: Lo = 5; Hi = 14; break;
		case 13: Lo = 7; Hi = 12; break;
		default: return false;
		}
		const int32 T = FMath::Max(0, X - TaperFrom);
		Lo += (T * 2) / 3;
		Hi -= (T * 2) / 3;
		if (Z > 13 - (T * 3) / 5 || Z < T / 6) { return false; }
		// la poppa: il ventre sale verso gli ugelli
		if (X <= 1 && Z == 0) { return false; }
		return Y >= Lo && Y <= Hi;
	}
	bool IsShell(int32 X, int32 Y, int32 Z)
	{
		return InHull(X, Y, Z) && (!InHull(X + 1, Y, Z) || !InHull(X - 1, Y, Z) || !InHull(X, Y + 1, Z) || !InHull(X, Y - 1, Z) || !InHull(X, Y, Z + 1) || !InHull(X, Y, Z - 1));
	}
	bool IsInside(int32 X, int32 Y, int32 Z) { return InHull(X, Y, Z) && !IsShell(X, Y, Z); }
	/** (Claude di Manu) I due portelloni dell'hangar (y 0 e y 19): otto blocchi di largo, sei di alto. Per uscire e per abbordare. */
	bool IsDoor(int32 X, int32 Y, int32 Z) { return (Y == 0 || Y == ShipW - 1) && X >= DoorX0 && X <= DoorX1 && Z > Deck && Z <= Deck + 6; }
	/** Le pareti fra le stanze (x) con l'arco in mezzo. */
	constexpr int32 Walls[] = { 11, 24, 35, 43, 49 };
	bool IsWallDoor(int32 Y, int32 Z) { return Y >= AisleLo && Y <= AisleHi && Z > Deck && Z <= Deck + 7; }
	/** Le stanze, da poppa a prua. (Claude di Manu) La nave compatta, un piano solo (niente ponte ne' cassero):
	 *  Engine = SALA MOTORI, Workshop = HANGAR con la navetta e i portelloni, Kitchen = ARMERIA (sinistra) e MENSA (destra),
	 *  Bedroom = ALLOGGI (branda) e GUARDAROBA, Cockpit = PLANCIA. Living (x 25..34) e' il tratto tolto (ShipGap). */
	enum class ERoom : uint8 { Engine, Workshop, Living, Kitchen, Bedroom, Cockpit };
	ERoom RoomAt(int32 X)
	{
		if (X < 11) { return ERoom::Engine; }
		if (X < 24) { return ERoom::Workshop; }
		if (X < 35) { return ERoom::Living; }
		if (X < 43) { return ERoom::Kitchen; }
		if (X < 49) { return ERoom::Bedroom; }
		return ERoom::Cockpit;
	}
}

AEyeTerraBase::AEyeTerraBase()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

UStaticMeshComponent* AEyeTerraBase::Box(USceneComponent* Parent, const FVector& Loc, const FVector& Size, const FLinearColor& C, float Rough, float Metal, float Em, const FRotator& Rot, const TCHAR* Shape)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	EyeAssets::PutShape(M, Shape);
	M->SetMaterial(0, EyeAssets::Material(TEXT("M_TerraBody")));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(Size / 100.f);
	EyeAssets::Smooth(M);   // (Claude di Manu) spigoli smussati veri
	M->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, Em));
	M->SetCustomPrimitiveDataFloat(4, Rough);
	M->SetCustomPrimitiveDataFloat(5, Metal);
	M->RegisterComponent();
	return M;
}

FVector AEyeTerraBase::ObjectSize(int32 B) const
{
	switch (B)
	{
	case B_Campfire: return FVector(120, 120, 60);
	case B_Bed: return FVector(220, 110, 60);
	case B_Chest: return FVector(110, 70, 70);
	case B_Turret: return FVector(100, 100, 170);
	case B_Shipyard: return FVector(PadX * VoxelSize, PadY * VoxelSize, 40);
	case B_Gate: return FVector(50, 300, 300);
	case B_Wire: return FVector(80, 220, 80);
	case B_Searchlight: return FVector(90, 90, 220);
	case B_HeavyTurret: return FVector(170, 170, 170);
	default: return FVector(100);
	}
}

bool AEyeTerraBase::CanPlace(int32 B, const FVector& Ground) const
{
	if (Ground.Z < (WaterLevel + 1) * VoxelSize)
	{
		return false;
	}
	if (B == B_Shipyard && Shipyard != INDEX_NONE)
	{
		return false;   // un cantiere solo
	}
	const FVector Size = ObjectSize(B);
	for (const FEyeBaseObject& O : Objects)
	{
		const FVector OS = ObjectSize(O.Type);
		const float Need = (FMath::Max(Size.X, Size.Y) + FMath::Max(OS.X, OS.Y)) * 0.45f;
		if (FVector::Dist2D(O.Pos, Ground) < Need) { return false; }
	}
	return true;
}

bool AEyeTerraBase::Place(int32 B, const FVector& Ground, float Yaw)
{
	if (!CanPlace(B, Ground))
	{
		return false;
	}
	PlaceFree(B, Ground, Yaw);
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnBuilt(B); }   // (Claude di Simo) solo quello che costruisci tu, non la base montata dal gioco
	return true;
}

void AEyeTerraBase::PlaceFree(int32 B, const FVector& Ground, float Yaw)
{
	FEyeBaseObject O;
	O.Type = (uint8)B;
	O.Pos = Ground;
	O.Yaw = Yaw;
	if (B == B_Chest) { O.Store.SetNumZeroed(EyeItems::Num); }
	if (B == B_Turret) { O.Ammo = 80; }
	if (B == B_HeavyTurret) { O.Ammo = 60; }
	const int32 I = Objects.Add(O);
	if (B == B_Shipyard)
	{
		Shipyard = I;
		StampPad(Objects[I]);
	}
	if (B == B_Gate)
	{
		// l'anta di traverso a chi la piazza: lungo X del mondo se guardavi lungo Y
		FEyeBaseObject& G = Objects[I];
		const float Rad = FMath::DegreesToRadians(G.Yaw);
		G.bAlongX = FMath::Abs(FMath::Sin(Rad)) > FMath::Abs(FMath::Cos(Rad));
		G.Pad = AEyeVoxelWorld::ToVoxel(G.Pos + FVector(0, 0, 10.f));
		G.Yaw = G.bAlongX ? -90.f : 0.f;   // cosi' la Y locale corre lungo l'anta, verso + del mondo
		const FVector C = AEyeVoxelWorld::VoxelCenter(G.Pad);
		G.Pos = FVector(C.X, C.Y, G.Pos.Z);
		SetGate(G, false);
	}
	BuildVisual(Objects[I]);
}

UStaticMeshComponent* AEyeTerraBase::Model(USceneComponent* Parent, const TCHAR* Name, const FVector& At, const FQuat& Rot)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	M->SetupAttachment(Parent);
	M->SetStaticMesh(EyeAssets::CloseBody(Name));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetRelativeLocationAndRotation(At, Rot);
	M->RegisterComponent();
	return M;
}

void AEyeTerraBase::BuildVisual(FEyeBaseObject& O)
{
	USceneComponent* R = NewObject<USceneComponent>(this);
	R->SetupAttachment(RootComponent);
	R->SetAbsolute(true, true, true);
	R->SetWorldLocationAndRotation(O.Pos, FRotator(0.f, O.Yaw, 0.f));
	R->RegisterComponent();
	O.Root = R;
	switch (O.Type)
	{
	case B_Campfire:
	{
		// pietre, ceppi, brace, treppiede e pentola (Blender); qui le fiamme e la luce
		FRandomStream Rs((int32)(O.Pos.X * 7.f + O.Pos.Y));
		Model(R, TEXT("COS_Falo"));
		for (int32 i = 0; i < 5; ++i)
		{
			// le fiamme: lingue a cono, l'anima gialla, il bordo arancio
			const bool bCore = i < 2;
			UStaticMeshComponent* F = Box(R, FVector(Rs.FRandRange(-9.f, 9.f), Rs.FRandRange(-9.f, 9.f), 30.f), FVector(20, 20, 40),
				bCore ? FLinearColor(1.f, 0.75f, 0.25f) : FLinearColor(1.f, 0.32f, 0.05f), 0.5f, 0.f, bCore ? 40.f : 22.f, FRotator(0, i * 45.f, 0), TEXT("Cone"));
			F->SetCastShadow(false);
			O.Flames.Add(F);
		}
		O.Light = NewObject<UPointLightComponent>(this);
		O.Light->SetupAttachment(R);
		O.Light->SetRelativeLocation(FVector(0, 0, 125));
		O.Light->SetIntensity(13000.f);
		O.Light->SetAttenuationRadius(2400.f);
		O.Light->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
		O.Light->RegisterComponent();
		break;
	}
	case B_Bed:
	{
		Model(R, TEXT("COS_Branda"));
		break;
	}
	case B_Chest:
	{
		Model(R, TEXT("COS_Baule"));
		break;
	}
	case B_Turret:
	case B_HeavyTurret:
	{
		const bool bHeavy = O.Type == B_HeavyTurret;
		// (Claude di Simo) una per fazione: ferro rosso e occhio, marmo e oro, chitina
		static const TCHAR* F[3] = { TEXT("R"), TEXT("O"), TEXT("V") };
		O.LookFac = (int8)FMath::Clamp(GetShipFaction(), 0, 2);
		Model(R, *FString::Printf(TEXT("COS_%s_%s"), F[O.LookFac], bHeavy ? TEXT("PesPiede") : TEXT("TorPiede")));
		USceneComponent* H = NewObject<USceneComponent>(this);
		H->SetupAttachment(R);
		H->SetRelativeLocation(FVector(0, 0, bHeavy ? 118.f : 122.f));
		H->RegisterComponent();
		O.Head = H;
		Model(H, *FString::Printf(TEXT("COS_%s_%s"), F[O.LookFac], bHeavy ? TEXT("PesTesta") : TEXT("TorTesta")));
		break;
	}
	case B_Gate:
	{
		// i pali e l'anta sono blocchi (si rompono, fermano chi arriva); qui la spia sopra il palo
		const float Side = 3.f * VoxelSize;
		O.Lens = Box(R, FVector(0, -Side, 6.f * VoxelSize + 12.f), FVector(16, 16, 16), FLinearColor(1.f, 0.15f, 0.05f), 0.3f, 0.f, 30.f, FRotator::ZeroRotator, TEXT("Sphere"));
		Box(R, FVector(0, Side - VoxelSize, 6.f * VoxelSize + 12.f), FVector(16, 16, 16), FLinearColor(1.f, 0.6f, 0.1f), 0.3f, 0.f, 20.f, FRotator::ZeroRotator, TEXT("Sphere"));
		break;
	}
	case B_Wire:
	{
		Model(R, TEXT("COS_Filo"));
		break;
	}
	case B_Searchlight:
	{
		Model(R, TEXT("COS_FaroPiede"));
		USceneComponent* H = NewObject<USceneComponent>(this);
		H->SetupAttachment(R);
		H->SetRelativeLocation(FVector(0, 0, 172));
		H->RegisterComponent();
		O.Head = H;
		Model(H, TEXT("COS_FaroTesta"));
		O.Lens = Box(H, FVector(29, 0, 0), FVector(50, 50, 3), FLinearColor(1.f, 0.95f, 0.8f), 0.1f, 0.f, 2.f, FRotator(-90.f, 0.f, 0.f), TEXT("Cylinder"));
		O.Lens->SetCastShadow(false);
		O.Spot = NewObject<USpotLightComponent>(this);
		O.Spot->SetupAttachment(H);
		O.Spot->SetRelativeLocation(FVector(34, 0, 0));
		O.Spot->SetIntensity(0.f);
		O.Spot->SetAttenuationRadius(6000.f);
		O.Spot->SetInnerConeAngle(5.f);
		O.Spot->SetOuterConeAngle(11.f);
		O.Spot->SetLightColor(FLinearColor(1.f, 0.95f, 0.85f));
		O.Spot->SetCastShadows(true);
		O.Spot->RegisterComponent();
		break;
	}
	case B_Shipyard:
	{
		// il terminale al bordo della piattaforma: la colonnina, lo schermo inclinato, la tastiera, l'antenna
		const FVector T(-(PadX * 0.5f + 1.5f) * VoxelSize, 0.f, 0.f);
		Model(R, TEXT("COS_Terminale"), T);
		Box(R, T + FVector(-10, 28, 232), FVector(7, 7, 7), FLinearColor(1.f, 0.1f, 0.05f), 0.3f, 0.f, 30.f, FRotator::ZeroRotator, TEXT("Sphere"));
		O.Light = NewObject<UPointLightComponent>(this);
		O.Light->SetupAttachment(R);
		O.Light->SetRelativeLocation(FVector(0, 0, 700));
		O.Light->SetIntensity(90000.f);
		O.Light->SetAttenuationRadius(3000.f);
		O.Light->SetLightColor(FLinearColor(0.8f, 0.9f, 1.f));
		O.Light->RegisterComponent();
		break;
	}
	default:
		break;
	}
}

// ----------------------------------------------------------------------
// Il cantiere: la piattaforma e la nave, blocco per blocco
// ----------------------------------------------------------------------
FIntVector AEyeTerraBase::ShipToWorld(int32 X, int32 Y, int32 Z) const
{
	// (Claude di Simo) PIU' CORTA: il tratto x 25..34 del progetto non c'e' (da x 35 in poi tutto scala di 10)
	const int32 MX = X > 34 ? X - 10 : (X >= 25 ? 24 : X);
	return ShipOrigin + FIntVector(MX * ShipDirX, Y * ShipDirX, Z);
}

void AEyeTerraBase::StampPad(FEyeBaseObject& O)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W)
	{
		return;
	}
	// la piattaforma sempre lungo X; il terminale dalla parte del giocatore
	const FIntVector C = AEyeVoxelWorld::ToVoxel(O.Pos - FVector(0, 0, 10));
	ShipDirX = FMath::Cos(FMath::DegreesToRadians(O.Yaw)) >= 0.f ? -1 : 1;
	O.Yaw = ShipDirX > 0 ? 180.f : 0.f;   // il terminale a -X se la nave guarda a +X
	const FIntVector P0 = C - FIntVector(PadX / 2, PadY / 2, 0);
	O.Pad = P0;
	for (int32 x = 0; x < PadX; ++x)
	for (int32 y = 0; y < PadY; ++y)
	{
		// sotto: pietra fino al primo pieno (non riempie le stanze di sotto: il bunker); sopra: aria (spiana)
		for (int32 z = -1; z >= -6; --z)
		{
			const FIntVector V = P0 + FIntVector(x, y, z);
			if (W->IsSolid(V)) { break; }
			W->SetVoxel(V, Rock);
		}
		const bool bEdge = x == 0 || y == 0 || x == PadX - 1 || y == PadY - 1;
		W->SetVoxel(P0 + FIntVector(x, y, 0), bEdge ? ((x + y) % 2 ? NeonGreen : Steel) : (((x / 3) + (y / 3)) % 2 ? Steel : Hull));
		for (int32 z = 1; z < 26; ++z) { W->SetVoxel(P0 + FIntVector(x, y, z), 0); }
	}
	// quattro pali con la luce
	for (int32 c = 0; c < 4; ++c)
	{
		const int32 x = (c % 2) ? PadX - 1 : 0, y = (c / 2) ? PadY - 1 : 0;
		for (int32 z = 1; z <= 9; ++z) { W->SetVoxel(P0 + FIntVector(x, y, z), z == 9 ? Lamp : Steel); }
	}
	// la gru: un portale sopra la poppa
	const int32 GX = ShipDirX > 0 ? 1 : PadX - 2;
	for (int32 z = 1; z <= 23; ++z)
	{
		W->SetVoxel(P0 + FIntVector(GX, 1, z), (z % 6 == 5) ? Hazard : RustMetal);
		W->SetVoxel(P0 + FIntVector(GX, PadY - 2, z), (z % 6 == 5) ? Hazard : RustMetal);
	}
	for (int32 y = 1; y <= PadY - 2; ++y) { W->SetVoxel(P0 + FIntVector(GX, y, 23), (y % 4 == 0) ? Lamp : RustMetal); }
	// l'origine della nave: poppa verso la gru, prua verso il lato opposto
	ShipOrigin = ShipDirX > 0 ? P0 + FIntVector(9, (PadY - ShipW) / 2, 1) : P0 + FIntVector(PadX - 10, PadY - 1 - (PadY - ShipW) / 2, 1);
	// la posizione dell'oggetto (per il terminale): il centro della piattaforma
	O.Pos = W->VoxelCenter(C) + FVector(0, 0, VoxelSize * 0.5f);
}

FVector AEyeTerraBase::ShipLocal(const FVector& U) const
{
	// un punto continuo della nave (in voxel locali) -> mondo
	const FVector O = FVector(ShipOrigin) * VoxelSize;
	FVector U2 = U;
	if (U2.X >= 35.f) { U2.X -= 10.f; } else if (U2.X > 25.f) { U2.X = 25.f; }   // (Claude di Simo) la nave piu' corta
	return O + FVector(ShipDirX > 0 ? U2.X : 1.f - U2.X, ShipDirX > 0 ? U2.Y : 1.f - U2.Y, U2.Z) * VoxelSize;
}

namespace
{
	/** Gli oblo', il lucernario e il parabrezza: dove la lamiera diventa vetro. */
	bool IsWindow(int32 X, int32 Y, int32 Z)
	{
		if (!IsShell(X, Y, Z) || IsDoor(X, Y, Z)) { return false; }
		const ERoom R = RoomAt(X);
		// il parabrezza: tutta la cupola della plancia, con due montanti
		// (Edward) LA CUPOLA: tutta la prua sopra il cruscotto e' vetro aperto (si vede davanti, ai lati e in alto)
		if (R == ERoom::Cockpit) { return Z >= Deck + 3 && X >= 51; }
		const bool bSide = !InHull(X, Y - 1, Z) || !InHull(X, Y + 1, Z);
		if (bSide && Z >= Deck + 3 && Z <= Deck + 5 && R != ERoom::Engine && (X % 5 >= 1 && X % 5 <= 3)) { return true; }
		// il lucernario sopra il soggiorno
		return Z == 13 && R == ERoom::Living && X >= 27 && X <= 32;
	}
	/** Il rivestimento interno delle pareti lunghe. */
	uint8 LiningFor(ERoom R, int32 Z)
	{
		switch (R)
		{
		case ERoom::Engine: return Z == Deck + 4 ? Pipe : Steel;
		case ERoom::Workshop: return Z == Deck + 1 ? Hazard : ScrapWall;
		case ERoom::Living: case ERoom::Bedroom: return Z == Deck + 1 ? Plank : Wallpaper;
		case ERoom::Kitchen: return Z <= Deck + 3 ? TileWhite : Tile;
		default: return Electronics;
		}
	}
	uint8 FloorFor(ERoom R, int32 X, int32 Y)
	{
		switch (R)
		{
		case ERoom::Engine: return ((X + Y) % 2) ? Steel : Hazard;
		case ERoom::Workshop: return ((X / 2 + Y / 2) % 2) ? Steel : Hull;
		case ERoom::Kitchen: return ((X + Y) % 2) ? TileWhite : Tile;
		case ERoom::Cockpit: return Steel;
		default: return Plank;
		}
	}
}

void AEyeTerraBase::ShipStageBlocks(int32 Stage, TArray<FEyeShipVox>& Out) const
{
	const int32 OutStart = Out.Num();
	ShipStageBlocksRaw(Stage, Out);
	const int32 Fac = GetShipFaction();
	for (int32 i = Out.Num() - 1; i >= OutStart; --i)
	{
		if (ShipGap(Out[i].L.X)) { Out.RemoveAt(i, EAllowShrinking::No); continue; }
		if (Stage != 2) { Out[i].T = ShipTint(Out[i].T, Fac); }
		else if (Out[i].T==Wallpaper || Out[i].T==ScrapWall || Out[i].T==Plank || Out[i].T==Bark)
		{
			Out[i].T = ShipTint(Out[i].T==Bark ? Bark : Plank,Fac);
		}
	}
}

void AEyeTerraBase::ShipStageBlocksRaw(int32 Stage, TArray<FEyeShipVox>& Out) const
{
	auto Put = [&Out](int32 X, int32 Y, int32 Z, uint8 T) { Out.Add({ FIntVector(X, Y, Z), T }); };
	const int32 F = Deck + 1;   // il primo strato d'aria sopra il pavimento
	switch (Stage)
	{
	case 0:   // CHIGLIA: i pattini d'atterraggio, la chiglia, le costole, il ponte, gli scalini
	{
		for (int32 lx : { 5, 27, 45 })
		{
			for (int32 ly : { 1, 17 })
			{
				for (int32 dx = 0; dx < 3; ++dx) for (int32 dy = 0; dy < 2; ++dy) { if (!InHull(lx + dx, ly + dy, 0)) { Put(lx + dx, ly + dy, 0, Steel); } }
			}
		}
		for (int32 x = 0; x < ShipLen; ++x)
		for (int32 y = 0; y < ShipW; ++y)
		for (int32 z = 0; z <= 13; ++z)
		{
			if (IsShell(x, y, z) && !IsDoor(x, y, z) && (x % 3 == 0 || z <= 1 || z >= 12)) { Put(x, y, z, Hull); }
			else if (IsInside(x, y, z) && z == Deck) { Put(x, y, z, FloorFor(RoomAt(x), x, y)); }
		}
		// davanti alla porta: due file di gradini larghi quanto la porta, e i corrimano ai lati
		for (const int32 Out : { -1, ShipW })   // (Claude di Manu) i gradini davanti a tutti e due i portelloni
		{
			const int32 S = Out < 0 ? -1 : 1;
			for (int32 x = DoorX0; x <= DoorX1; ++x) { Put(x, Out, 0, Steel); Put(x, Out + S, 0, Hazard); }
			for (const int32 y : { Out, Out + S }) { Put(DoorX0 - 1, y, 0, Steel); Put(DoorX0 - 1, y, 1, Hazard); Put(DoorX1 + 1, y, 0, Steel); Put(DoorX1 + 1, y, 1, Hazard); }
		}
		break;
	}
	case 1:   // SCAFO: le lamiere, gli oblo', il parabrezza, la cornice della porta
		for (int32 x = 0; x < ShipLen; ++x)
		for (int32 y = 0; y < ShipW; ++y)
		for (int32 z = 0; z <= 13; ++z)
		{
			if (!IsShell(x, y, z) || IsDoor(x, y, z)) { continue; }
			uint8 T = Hull;
			if (IsWindow(x, y, z))
			{
				// il parabrezza e' aperto (si vede il mondo dal posto di guida), con una traversa e due montanti;
				// gli oblo' restano vetro scuro
				// la cupola della plancia: aperta, con solo la spina dorsale in alto e un arco sopra il posto di guida
				T = RoomAt(x) == ERoom::Cockpit ? (((y == 9 || y == 10) && z >= 10) || (x == 54 && z >= 11) ? Steel : Air) : GlassDark;
			}
			const bool bDoorSide = (y == 0 || y == ShipW - 1);
			if (bDoorSide && (x == DoorX0 - 1 || x == DoorX1 + 1) && z > Deck && z <= Deck + 7) { T = Hazard; }
			if (bDoorSide && x >= DoorX0 && x <= DoorX1 && z == Deck + 7) { T = Hazard; }
			// IL VELIERO: i fianchi sono fasciame di legno (tavole e travi scure a corsi), una cinta d'oro sotto il dorso
			if (T == Hull && x >= 2)
			{
				const bool bSide = !InHull(x, y - 1, z) || !InHull(x, y + 1, z);
				if (bSide && z >= 1 && z <= 9) { T = ((x+z/2)%6==0 || z==2) ? Bark : Plank; }
				else if (bSide && z == 10) { T = HaloGold; }
				else if (z == 0) { T = Bark; }
			}
			Put(x, y, z, T);
		}
		break;
	case 2:   // INTERNI: la casa
	{
		for (int32 x = 1; x < ShipLen - 1; ++x)
		for (int32 y = 1; y < ShipW - 1; ++y)
		for (int32 z = F; z <= 12; ++z)
		{
			if (!IsInside(x, y, z)) { continue; }
			const ERoom R = RoomAt(x);
			bool bWall = false;
			for (int32 Wx : Walls) { bWall |= (x == Wx); }
			if (bWall)
			{
				if (IsWallDoor(y, z)) { continue; }
				const bool bFrame = (y == AisleLo - 1 || y == AisleHi + 1) && z <= Deck + 8;
				const bool bLintel = z == Deck + 8 && y >= AisleLo && y <= AisleHi;
				const bool bSteel = (x == 11 || x == 24 || x == 49);
				Put(x, y, z, (bFrame || bLintel) ? (bSteel ? Hazard : Bark) : (bSteel ? Steel : Plank));
				continue;
			}
			// il rivestimento delle pareti lunghe (non davanti agli oblo' e alla porta)
			const bool bLining = (y == 1 || y == ShipW - 2) && z <= Deck + 7 && !IsWindow(x, y == 1 ? 0 : ShipW - 1, z) && !IsDoor(x, y == 1 ? 0 : ShipW - 1, z);
			if (bLining && R != ERoom::Cockpit) { Put(x, y, z, LiningFor(R, z)); continue; }
			// le luci sul soffitto, lungo il corridoio
			if (!IsInside(x, y, z + 1) && x % 4 == 2 && (y == 9 || y == 10) && R != ERoom::Cockpit) { Put(x, y, z, LampShade); }
		}
		// Nervature della volta e guide di luce incassate nel pavimento.
		const int32 Culture=GetShipFaction();
		const uint8 Trace=Culture==0 ? NeonRed : (Culture==1 ? Lamp : EggGlow);
		const uint8 Vault=Culture==0 ? Scorched : (Culture==1 ? HaloGold : Chitin);
		for (int32 x=4;x<50;++x)
		{
			for (int32 y : {6,13}) { Put(x,y,Deck,(x%6==0 || x%6==1) ? Trace : Vault); }
			if (x%5!=3) { continue; }
			for(int32 y=2;y<=17;++y)
			{
				const int32 H=8+FMath::Min(3,FMath::Min(y-2,17-y));
				Put(x,y,H,(y==5 || y==14) ? Trace : (y==9 || y==10 ? Vault : Bark));
				if (H<11) { Put(x,y,H+1,Bark); }
			}
		}
		// (Claude di Manu) L'HANGAR (x 12..23): un portellone per fianco (x 14..21), la piazzola della navetta in mezzo
		// (la navetta e' il modello di Terra/EyeShipLook.cpp), le rastrelliere degli attrezzi contro la paratia di poppa,
		// la gru sul soffitto, il ragno sulla sua piazzola. Il pavimento davanti ai portelloni resta libero.
		for (int32 x = 13; x <= 23; ++x)
		for (int32 y = 4; y <= 15; ++y)
		{
			const bool bEdge = x == 13 || x == 23 || y == 4 || y == 15;
			if (bEdge) { Put(x, y, Deck, ((x + y) % 2) ? Hazard : Steel); }
			else if ((x == 14 || x == 22) && (y == 5 || y == 14)) { Put(x, y, Deck, Trace); }
		}
		for (int32 y : { 2, 3, 16, 17 })
		{
			for (int32 z = F; z <= F + 4; ++z) { Put(12, y, z, (y == 2 || y == 17 || z % 2 == 0) ? Steel : ((z + y) % 3 == 0 ? GoodsRed : (z % 3 == 0 ? GoodsBlue : CrateMil))); }
		}
		for (int32 x = 13; x <= 23; ++x) { for (int32 y : { 9, 10 }) { if (IsInside(x, y, 11) && !IsInside(x, y, 12)) { Put(x, y, 11, x % 3 == 0 ? Hazard : Pipe); } } }
		for (int32 z = 9; z <= 10; ++z) { Put(18, 9, z, Steel); }
		for (int32 x = 22; x <= 23; ++x) for (int32 y = 1; y <= 2; ++y) { Put(x, y, Deck, Hazard); }   // la piazzola del ragno
		for (int32 x = 22; x <= 23; ++x) { Put(x, 18, F, CrateMil); Put(x, 17, F, Crate); }
		// L'ARMERIA (x 36..42, a sinistra): rastrelliere a muro (le armi vere le appende EyeShipLook), casse di munizioni,
		// il banco delle classi; LA MENSA (a destra): fornello, lavello, pensili, la dispensa-frigo
		for (int32 x = 36; x <= 42; ++x)
		{
			for (int32 z = F; z <= F + 5; ++z) { Put(x, 1, z, (x % 3 == 0) ? Steel : (z == F + 1 || z == F + 3 ? Rail : Electronics)); }
			Put(x, 2, F, x % 2 ? CrateMil : Steel);
		}
		Put(39, 3, F, Steel); Put(39, 3, F + 1, ConsoleLit); Put(40, 3, F, Steel); Put(40, 3, F + 1, Electronics);   // il banco delle classi
		for (int32 x = 36; x <= 41; ++x)
		{
			Put(x, 17, F, x == 38 ? Hob : (x == 39 ? TileWhite : Steel));
			Put(x, 17, F + 4, Plank);
		}
		for (int32 y = 16; y <= 17; ++y) for (int32 z = F; z <= F + 4; ++z) { Put(42, y, z, z == F + 2 ? Steel : TileWhite); }
		for (int32 x = 37; x <= 38; ++x) { Put(x, 14, F, Plank); Put(x, 15, F, Plank); }
		// GLI ALLOGGI (x 44..48): la branda a destra; IL GUARDAROBA a sinistra: armadio a ante col colore della fazione,
		// lo specchio in mezzo, il manichino con la corazza
		for (int32 x = 44; x <= 47; ++x)
		for (int32 y = 14; y <= 17; ++y)
		{
			Put(x, y, F, Bark);
			if (x == 44) { Put(x, y, F + 1, Bark); }
			else { Put(x, y, F + 1, x == 45 ? TileWhite : Cloth); }
		}
		Put(48, 17, F, Plank); Put(48, 17, F + 1, LampShade);
		for (int32 x = 44; x <= 48; ++x)
		for (int32 z = F; z <= F + 5; ++z)
		{
			const bool bMirror = x == 46 && z >= F + 1 && z <= F + 4;
			Put(x, 1, z, z == F + 5 ? Trace : (bMirror ? GlassDark : (x == 44 || x == 48 ? Bark : Cloth)));
		}
		Put(47, 3, F, Steel); Put(47, 3, F + 1, Steel); Put(47, 3, F + 2, Hull); Put(47, 3, F + 3, Hull); Put(47, 3, F + 4, Steel);   // il manichino
		for (int32 x = 44; x <= 48; ++x) for (int32 y = AisleLo; y <= AisleHi; ++y) { Put(x, y, Deck, Carpet); }
		// la CARTA STELLARE in plancia, a destra dietro i sedili
		Put(50, 13, F, Steel); Put(50, 14, F, Steel); Put(50, 13, F + 1, ScreenBlue); Put(50, 14, F + 1, ConsoleLit);
		// PLANCIA (x 50..58): le consolle sotto il parabrezza, i due sedili ai lati del corridoio, il pannello in alto
		// (Edward) LA PLANCIA NUOVA: il cruscotto a due piani sotto la cupola, il posto di guida in mezzo,
		// le consolle dei braccioli, due sedili per chi viaggia; davanti al pilota niente che copra la vista
		for (int32 x = 57; x < ShipLen; ++x)
		for (int32 y = 1; y < ShipW - 1; ++y)
		{
			if (!IsInside(x, y, F)) { continue; }
			Put(x, y, F, Electronics);
			// (Claude di Simo) davanti al sedile (y 5..14) la fila alta non c'e' piu': il cruscotto e' quello della cabina standard
			if (x == 57 && IsInside(x, y, F + 1) && (y < 5 || y > 14)) { Put(x, y, F + 1, (y % 3 == 0) ? ConsoleLit : Electronics); }
		}
		// (Edward) il corridoio (y 6..13) resta LIBERO fino al cruscotto: si passa dalla camera alla plancia senza
		// inciampare. Ai lati: le consolle e i sedili di chi viaggia; il pilota sta in piedi al timone in mezzo
		for (int32 x = 53; x <= 55; ++x) { for (int32 y : { 4, 15 }) { if (IsInside(x, y, F)) { Put(x, y, F, Steel); Put(x, y, F + 1, x == 55 ? ConsoleLit : Electronics); } } }
		for (int32 y : { 3, 16 }) { if (IsInside(51, y, F)) { Put(51, y, F, Sofa); Put(51, y, F + 1, Sofa); } }
		// LA SEDIA DEL PILOTA: il pilota si siede nel punto di GetShipCabin (x 54, y 10, sul pavimento, fra i voxel 53/54 e 9/10).
		// Seduta alta un blocco (50 cm, dove stanno i fianchi del corpo seduto), schienale dietro (x 52), braccioli ai lati.
		// Il corpo del pilota segue l'inclinazione della nave (EyeSurvivor::TickRemote), quindi non si stacca dalla sedia in volo.
		// (Claude di Simo) la sedia a blocchi e i suoi braccioli non ci sono piu': al loro posto la CABINA DI GUIDA
		// standard (Terra/EyeCockpit, UpdateCockpit), con sedile, cloche, manetta e cruscotto, uguale per tutte le navi
		break;
	}
	case 3:   // MOTORI: la sala macchine, gli ugelli, le ali, la deriva
	{
		for (int32 x = 2; x <= 10; ++x)
		{
			for (int32 y : { 2, 17 })
			{
				Put(x, y, F, (x % 2) ? RustMetal : Electronics);
				Put(x, y, F + 1, (x % 3 == 0) ? ConsoleLit : RustMetal);
				Put(x, y, F + 2, Pipe);
			}
			for (int32 y = 2; y <= 17; ++y) { if (IsInside(x, y, 11) && !IsInside(x, y, 12)) { Put(x, y, 11, Pipe); } }
		}
		// due turbine ai lati del corridoio
		for (int32 y : { 3, 15 })
		{
			for (int32 x = 3; x <= 9; ++x) for (int32 dy = 0; dy < 2; ++dy) for (int32 z = F; z <= F + 3; ++z)
			{
				const bool bRing = (x % 2 == 1);
				Put(x, y + dy, z, bRing ? Steel : (z == F + 1 ? Ember : RustMetal));
			}
		}
		// I motori e gli organi esterni sono generati insieme, una cella alla volta.
		// (Claude di Manu) la nave compatta non ha piu' il ponte di coperta ne' il cassero (ShipDeckBlocks resta, non usato)
		ShipRigBlocks(Out, GetShipFaction());
		break;
	}
	case 4:   // NUCLEO CELESTE: il cuore di cristallo, l'oro, il neon
	{
		// il nucleo: un cuore di cristallo in una gabbia di tubi e d'oro, in fondo alla sala macchine
		for (int32 y = AisleLo + 1; y <= AisleHi - 1; ++y)
		for (int32 z = F; z <= F + 5; ++z)
		{
			const bool bCore = (y >= 8 && y <= 11) && (z >= F + 1 && z <= F + 3);
			const bool bCage = (y == AisleLo + 1 || y == AisleHi - 1) || z == F || z == F + 5;
			if (bCore) { Put(2, y, z, Crystal); Put(3, y, z, (z == F + 2) ? Crystal : Pipe); }
			else if (bCage) { Put(2, y, z, (z == F || z == F + 5) ? HaloGold : Pipe); Put(3, y, z, (y == AisleLo + 1 || y == AisleHi - 1) ? Pipe : HaloGold); }
		}
		for (int32 x = 1; x < TaperFrom; ++x)
		{
			// le luci di via lungo i fianchi, una ogni due metri
			if (x % 4 == 0 && IsShell(x, 0, 8) && !IsWindow(x, 0, 8) && !IsDoor(x, 0, 8)) { Put(x, 0, 8, NeonRed); }
			if (x % 4 == 0 && IsShell(x, ShipW - 1, 8) && !IsWindow(x, ShipW - 1, 8)) { Put(x, ShipW - 1, 8, NeonGreen); }
			// la striscia d'oro sul dorso
			if (IsShell(x, 9, 13) && !IsWindow(x, 9, 13)) { Put(x, 9, 13, HaloGold); Put(x, 10, 13, HaloGold); }
		}
		break;
	}
	default:
		break;
	}
}

void AEyeTerraBase::ShipDeckBlocks(TArray<FEyeShipVox>& Out) const
{
	// Coordinate della nave: x 0 poppa .. 59 prua, y 0..19, il dorso dello scafo finisce a z 13.
	//  - PONTE DI COPERTA a z 14 (si cammina da z 15), x 0..48, con le murate alte 1 m;
	//  - sotto, fra scafo tondo e ponte, il fasciame dritto (fianchi da galeone);
	//  - la SCALA vera: dall'officina (x 12, y 14..15) sale verso prua fino al ponte (esce a x 24);
	//  - il CASSERO a poppa (x 0..11, z 15..19): la cabina del capitano (carta stellare, armeria, branda);
	//  - sopra, il CASSERETTO (z 20): timone, campana, cannocchiale; ci si sale dalla scaletta a y 1..2.
	auto Put = [&Out](int32 X, int32 Y, int32 Z, uint8 T) { Out.Add({ FIntVector(X, Y, Z), T }); };
	constexpr int32 DeckZ = 14, DeckEnd = 48, CasX = 11, RoofZ = 20;
	// Il dorso si stringe a prua. Le costole partono dalla volta e salgono a filo del ponte.
	for (int32 x=0;x<=DeckEnd;++x)
	{
		const int32 Inset = x<=11 ? 0 : FMath::Max(0,(x-39)/2);
		for (int32 y=Inset; y<ShipW-Inset; ++y)
		{
			const int32 D=FMath::Min(y,ShipW-1-y)-Inset;
			if (D<=1 || x%5==1 || x==0)
			{
				for (int32 z=10;z<DeckZ;++z)
				{
					if (!InHull(x,y,z) && (D>0 || z>=12 || x<=11)) { Put(x,y,z,z==12 ? Bark : Hull); }
				}
			}
			const bool Spine=(y==9 || y==10);
			Put(x,y,DeckZ,D==0 ? Bark : (Spine ? (x%5==0 ? Lamp : GlassDark) : ((x+y/3)%6==1 ? Hull : Plank)));
			if (x>CasX && (D==0 || x==DeckEnd))
			{
				Put(x,y,DeckZ+1,Hull);
				Put(x,y,DeckZ+2,(x%8==0 && D==0) ? Lamp : Bark);
			}
		}
	}
	// LA SCALA: sale verso prua lungo y 14..15, dal pavimento dell'officina (z 2) al ponte (z 15)
	for (int32 k = 0; k <= 11; ++k)
	{
		const int32 X = 12 + k;
		for (int32 y = 14; y <= 15; ++y)
		{
			for (int32 z = 2; z <= 2 + k; ++z) { Put(X, y, z, z == 2 + k ? Plank : Bark); }
			// sopra i gradini alti: il soffitto, il dorso e il ponte si aprono (la tromba della scala)
			if (k >= 4) { for (int32 z = 3 + k; z <= DeckZ; ++z) { Put(X, y, z, 0); } }
		}
	}
	// la ringhiera attorno alla tromba della scala, sul ponte (aperta verso prua, dove si esce)
	for (int32 x = 15; x <= 23; ++x) { Put(x, 13, DeckZ + 1, Bark); Put(x, 13, DeckZ + 2, Bark); Put(x, 16, DeckZ + 1, Bark); Put(x, 16, DeckZ + 2, Bark); }
	for (int32 y = 13; y <= 16; ++y) { Put(15, y, DeckZ + 1, Bark); Put(15, y, DeckZ + 2, y == 13 || y == 16 ? Lamp : Bark); }
	// IL CASSERO: pareti, finestre, porta verso prua, tetto
	for (int32 x = 0; x <= CasX; ++x)
	for (int32 y = 0; y < ShipW; ++y)
	for (int32 z = DeckZ + 1; z <= RoofZ; ++z)
	{
		const bool bWall = x == 0 || x == CasX || y == 0 || y == ShipW - 1;
		if (z == RoofZ) { Put(x, y, z, (x == 0 || x == CasX || y == 0 || y == ShipW - 1) ? Bark : Plank); continue; }
		if (!bWall) { continue; }
		const bool bDoor = x == CasX && y >= 8 && y <= 11 && z <= DeckZ + 4;
		if (bDoor) { continue; }
		const bool bCorner = (x == 0 || x == CasX) && (y == 0 || y == ShipW - 1);
		const bool bWindow = !bCorner && (z == DeckZ + 2 || z == DeckZ + 3) && ((x == 0 && y % 3 != 0) || ((y == 0 || y == ShipW - 1) && x % 3 != 0 && x > 1 && x < CasX - 1));
		Put(x, y, z, bWindow ? GlassDark : (bCorner || z == DeckZ + 1 ? Bark : Plank));
	}
	// la porta: cornice d'oro
	for (int32 z = DeckZ + 1; z <= DeckZ + 5; ++z) { Put(CasX, 7, z, HaloGold); Put(CasX, 12, z, HaloGold); }
	// dentro: le lanterne al soffitto, la carta stellare, l'armeria, la branda, il tappeto
	Put(3, 9, RoofZ - 1, Lamp); Put(8, 10, RoofZ - 1, Lamp);
	for (int32 x = 2; x <= 9; ++x) for (int32 y = 7; y <= 12; ++y) { Put(x, y, DeckZ, Carpet); }
	for (int32 x = 5; x <= 7; ++x) for (int32 y = 8; y <= 11; ++y) { Put(x, y, DeckZ + 1, Bark); Put(x, y, DeckZ + 2, (x == 6 && (y == 9 || y == 10)) ? ConsoleLit : Plank); }
	for (int32 y = 2; y <= 6; ++y)
	{
		Put(1, y, DeckZ + 1, Steel); Put(1, y, DeckZ + 2, (y % 2) ? NeonRed : Steel); Put(1, y, DeckZ + 3, (y % 2) ? Steel : GoodsRed); Put(1, y, DeckZ + 4, Steel);
	}
	for (int32 x = 1; x <= 4; ++x) for (int32 y = 15; y <= 18; ++y) { Put(x, y, DeckZ + 1, Bark); Put(x, y, DeckZ + 2, x == 1 ? TileWhite : Cloth); }
	// IL CASSERETTO (sopra il cassero): parapetto, lanterne, timone, campana, cannocchiale
	for (int32 x = 0; x <= CasX; ++x)
	for (int32 y = 0; y < ShipW; ++y)
	{
		const bool bEdge = x == 0 || x == CasX || y == 0 || y == ShipW - 1;
		if (!bEdge || (x == CasX && (y == 1 || y == 2))) { continue; }
		const bool bCorner = (x == 0 || x == CasX) && (y == 0 || y == ShipW - 1);
		Put(x, y, RoofZ + 1, bCorner ? Lamp : Bark);
	}
	Put(7, 9, RoofZ + 1, Bark); Put(7, 10, RoofZ + 1, Bark);
	Put(7, 8, RoofZ + 2, Bark); Put(7, 9, RoofZ + 2, HaloGold); Put(7, 10, RoofZ + 2, HaloGold); Put(7, 11, RoofZ + 2, Bark);
	Put(7, 9, RoofZ + 3, Bark); Put(7, 10, RoofZ + 3, Bark);
	for (int32 z = RoofZ + 1; z <= RoofZ + 4; ++z) { Put(10, 2, z, Bark); }
	Put(10, 3, RoofZ + 4, Bark); Put(10, 3, RoofZ + 3, HaloGold);
	Put(1, 9, RoofZ + 1, Steel); Put(1, 9, RoofZ + 2, Steel); Put(1, 10, RoofZ + 2, Steel);
	// la scaletta dal ponte al casseretto, lungo la murata di sinistra (y 1..2), sale verso poppa
	for (int32 k = 0; k <= 5; ++k)
	{
		const int32 X = 17 - k;
		for (int32 y = 1; y <= 2; ++y) { for (int32 z = DeckZ + 1; z <= DeckZ + 1 + k; ++z) { Put(X, y, z, z == DeckZ + 1 + k ? Plank : Bark); } }
	}
}

void AEyeTerraBase::RebuildShipExpected()
{
	ShipExpected.Reset();
	HoleOrder.Reset();
	TArray<FEyeShipVox> L;
	for (int32 s = 0; s < ShipStage; ++s)
	{
		L.Reset();
		ShipStageBlocks(s, L);
		for (const FEyeShipVox& V : L)
		{
			if (V.T) { ShipExpected.Add(V.L, V.T); }
			else { ShipExpected.Remove(V.L); }   // un buco voluto (la scala che scende sottocoperta)
		}
	}
	// l'EDITOR: i blocchi messi o tolti a mano (0 = tolto, e il ragno non lo rimette)
	for (const TPair<FIntVector, uint8>& C : ShipCustom)
	{
		if (C.Value) { ShipExpected.Add(C.Key, C.Value); }
		else { ShipExpected.Remove(C.Key); }
	}
}

int32 AEyeTerraBase::FindShipDamage(TArray<FEyeShipVox>* Out) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return 0; }
	int32 N = 0;
	for (const TPair<FIntVector, uint8>& It : ShipExpected)
	{
		if ((W->GetVoxel(ShipToWorld(It.Key.X, It.Key.Y, It.Key.Z)) & 0x7F) != It.Value)
		{
			++N;
			if (Out) { Out->Add({ It.Key, It.Value }); }
		}
	}
	return N;
}

void AEyeTerraBase::StartShipWork(int32 Stage)
{
	Work.Reset();
	if (Stage >= 0) { ShipStageBlocks(Stage, Work); }
	else { FindShipDamage(&Work); }
	// dal basso in alto, da poppa a prua: si vede crescere
	Work.StableSort([](const FEyeShipVox& A, const FEyeShipVox& B) { return A.L.Z != B.L.Z ? A.L.Z < B.L.Z : (A.L.X != B.L.X ? A.L.X < B.L.X : A.L.Y < B.L.Y); });
	WorkStage = Stage;
	WorkTotal = FMath::Max(1, Work.Num());
	WorkDone = 0;
	WorkAcc = 0.f;
	bShipWork = true;
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		Bot->Say(Stage >= 0 ? FString::Printf(TEXT("Ci penso io: %s. Tu tienimi lontani i guai."), ShipStageName(Stage)) : FString::Printf(TEXT("La nave e' ferita: %d pezzi da rimettere. Saldo io."), Work.Num()));
	}
}

void AEyeTerraBase::UpdateShipWork(float Dt)
{
	if (!bShipWork) { return; }
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this);
	if (!W) { return; }
	if (Work.Num() == 0)
	{
		bShipWork = false;
		if (WorkStage >= 0)
		{
			ShipStage = FMath::Max(ShipStage, WorkStage + 1);
			RebuildShipExpected();
			if (WorkStage == 2) { MakeShipTV(); }
			if (AEyeSurvivor* P = Cast<AEyeSurvivor>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				P->ShowMessage(FString::Printf(TEXT("NAVE: %s FATTO (%d/%d)"), ShipStageName(WorkStage), ShipStage, ShipStages), 3.f, true);
			}
			if (Bot) { Bot->OnShipStage(ShipStage); }
		}
		else if (Bot) { Bot->Say(TEXT("Riparata. Come nuova, quasi.")); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("build"), 1.f, 0.7f); }
		ShipDamage = 0;
		return;
	}
	// il ragno deve essere li': salda dal fianco della nave, col laser
	const FEyeShipVox& Next = Work[0];
	const FVector WeldAt = ShipLocal(FVector(Next.L) + FVector(0.5f));
	const FVector Spot = ShipLocal(FVector(FMath::Clamp(Next.L.X + 0.5f, -2.f, ShipLen + 1.f), Next.L.Y > ShipW / 2 ? ShipW + 5.f : -5.f, 0.f));
	bool bNear = true;
	if (Bot)
	{
		Bot->Weld(Spot, WeldAt);
		bNear = FVector::Dist2D(Bot->GetActorLocation(), Spot) < 700.f;
	}
	WorkAcc += Dt * (bNear ? (WorkStage != -1 ? 150.f : 30.f) : (WorkStage == -2 ? 80.f : 12.f));
	int32 Placed = 0;
	while (WorkAcc >= 1.f && Work.Num() > 0)
	{
		WorkAcc -= 1.f;
		const FEyeShipVox V = Work[0];
		Work.RemoveAt(0, EAllowShrinking::No);
		W->SetVoxel(ShipToWorld(V.L.X, V.L.Y, V.L.Z), V.T);
		++WorkDone;
		++Placed;
	}
	WorkFx -= Dt;
	if (Placed > 0 && WorkFx <= 0.f)
	{
		WorkFx = 0.12f;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Sparks(WeldAt, FVector::UpVector, 10, FLinearColor(1.f, 0.7f, 0.3f), 700.f);
			FX->Flash(WeldAt, FLinearColor(0.6f, 0.8f, 1.f), 20000.f, 900.f, 0.08f);
		}
		if (FMath::FRand() < 0.3f)
		{
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(FMath::FRand() < 0.5f ? TEXT("craft") : TEXT("impact_metal"), WeldAt, 0.45f, FMath::FRandRange(0.9f, 1.3f), 3000.f); }
		}
	}
}

void AEyeTerraBase::MakeShipTV()
{
	if (ShipTV) { return; }
	// le luci calde di casa, una per stanza
	for (float X : { 5.f, 17.5f, 29.5f, 39.5f, 46.f, 54.f })
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(RootComponent);
		L->SetAbsolute(true, true, true);
		L->SetWorldLocation(ShipLocal(FVector(X, 10.f, 10.f)));
		L->SetIntensity(X < 8.f ? 9000.f : 7000.f);
		L->SetAttenuationRadius(1100.f);
		L->SetLightColor(X < 8.f ? FLinearColor(0.6f, 0.8f, 1.f) : FLinearColor(1.f, 0.78f, 0.5f));
		L->SetCastShadows(false);
		L->RegisterComponent();
		ShipLights.Add(L);
	}
	// la TV del soggiorno: sul mobile, contro la parete lunga, guarda il divano
	if (false)   // (Claude di Simo) niente soggiorno nella nave piu' corta
	if (AEyeTerraPlaces* Pl = nullptr; Pl)
	{
		const FVector At = ShipLocal(FVector(30.f, 17.9f, 4.2f));
		ShipTV = Pl->AddFixedScreen(At, FRotator(0.f, ShipDirX > 0 ? -90.f : 90.f, 0.f), FVector2D(170.f, 96.f));
	}
}

int32 AEyeTerraBase::GetShipWorkPercent() const
{
	return bShipWork ? FMath::Clamp(WorkDone * 100 / WorkTotal, 0, 99) : 100;
}

bool AEyeTerraBase::GetShipRoom(int32 Room, FVector& OutPos, FRotator& OutLook) const
{
	// per le prove e per il ragno: dove stare in ogni stanza, e dove guardare
	if (Shipyard == INDEX_NONE) { return false; }
	struct FView { FVector From, To; };
	static const FView Views[] = {
		{ FVector(10.f, 6.5f, 2.f), FVector(3.f, 10.f, 4.5f) },     // 0 sala macchine, verso il nucleo
		{ FVector(13.f, 9.f, 2.f), FVector(18.f, 18.f, 3.5f) },     // 1 officina, verso il banco
		{ FVector(29.5f, 4.6f, 2.f), FVector(30.f, 18.f, 4.f) },    // 2 soggiorno, dal divano verso la TV
		{ FVector(36.5f, 9.f, 2.f), FVector(40.f, 18.f, 3.f) },     // 3 cucina
		{ FVector(48.f, 8.f, 2.f), FVector(45.f, 16.f, 2.5f) },     // 4 camera, verso il letto
		{ FVector(50.6f, 10.f, 2.f), FVector(60.f, 10.f, 5.f) },    // 5 plancia
		{ FVector(18.f, -14.f, 0.f), FVector(18.f, 2.f, 4.f) },     // 6 fuori, davanti alla porta
		{ FVector(-14.f, -40.f, 0.f), FVector(30.f, 10.f, 6.f) },   // 7 la nave intera, di tre quarti
		{ FVector(40.f, -22.f, 0.f), FVector(30.f, -1.f, 6.f) },    // 8 il fianco del soggiorno
		{ FVector(-14.f, 60.f, 0.f), FVector(30.f, 10.f, 6.f) },    // 9 tre quarti, dall'altro fianco
		{ FVector(76.f, -34.f, 0.f), FVector(30.f, 10.f, 6.f) },    // 10 tre quarti, da prua
		{ FVector(76.f, 54.f, 0.f), FVector(30.f, 10.f, 6.f) },     // 11 tre quarti, da prua, l'altro fianco
	};
	const FView& V = Views[FMath::Clamp(Room, 0, (int32)UE_ARRAY_COUNT(Views) - 1)];
	OutPos = ShipLocal(V.From);
	OutLook = (ShipLocal(V.To) - (OutPos + FVector(0, 0, 160.f))).Rotation();
	return true;
}

FString AEyeTerraBase::ShipStageProblem(const AEyeSurvivor* By) const

{
	if (ShipStage >= ShipStages) { return FString(); }
	if (!By || !By->GetInv().Has(ShipStageCost(ShipStage)))
	{
		return FString::Printf(TEXT("SERVE: %s"), *Describe(ShipStageCost(ShipStage)));
	}
	return FString();
}

bool AEyeTerraBase::GetShipCabin(FVector& OutPos, FRotator& OutLook) const
{
	if (Shipyard == INDEX_NONE)
	{
		return false;
	}
	// in plancia, fra i due sedili, davanti alle consolle
	OutPos = ShipLocal(FVector(54.f, 10.f, Deck + 1.f));
	OutLook = FRotator(-4.f, ShipDirX > 0 ? 0.f : 180.f, 0.f);
	return true;
}

bool AEyeTerraBase::GetRespawnSpot(FVector& OutPos, float& OutYaw) const
{
	FVector Cab;
	FRotator Look;
	if (ShipStage < ShipStages || bWrecking || bLastLandWreck || ShipHull <= 0.f || !GetShipCabin(Cab, Look)) { return false; }
	// come alzarsi dal timone: due passi verso poppa, dentro la nave (in volo la nave ti porta con se')
	// (Claude di Manu) erano 125 cm: ti svegliavi col naso contro lo schienale; da qui si vede tutta la plancia
	OutPos = FlyPoint(Cab + FVector(-ShipDirX * 4.4f * VoxelSize, 0.f, 4.f));
	OutYaw = Look.Yaw + (bFlying ? ShipYaw : 0.f);
	return true;
}

bool AEyeTerraBase::GetPilotEye(FVector& OutPos) const
{
	FVector Cab;
	FRotator Look;
	if (!bFlying || !GetShipCabin(Cab, Look))
	{
		return false;
	}
	// seduto: la testa a 1,5 m dal pavimento della plancia, "in su" come la nave (anche in virata)
	OutPos = FlyPoint(Cab) + ShipQuat.GetUpVector() * 150.f;
	// (Claude di Simo) con la cabina standard: gli occhi del pilota seduto sul suo sedile
	if (Cockpit.IsBuilt()) { OutPos = Cockpit.GetEye(); }
	// (Claude di Manu) le telecamere fuori dallo scafo (x fisica -> progetto: dalla 25 in su +10)
	if (ShipCamIdx > 0)
	{
		static const FVector CamAt[4] = { FVector::ZeroVector, FVector(64.5f, 10.f, 7.8f), FVector(40.f, 10.f, -1.8f), FVector(-5.f, 10.f, 16.f) };
		OutPos = FlyPoint(ShipLocal(CamAt[FMath::Clamp(ShipCamIdx, 1, 3)]));
	}
	return true;
}

const TCHAR* AEyeTerraBase::GetShipCamName() const
{
	static const TCHAR* Names[4] = { TEXT("PLANCIA"), TEXT("CAM 1 PRUA"), TEXT("CAM 2 SOTTO"), TEXT("CAM 3 POPPA") };
	return Names[FMath::Clamp(ShipCamIdx, 0, 3)];
}

FRotator AEyeTerraBase::GetShipCamTurn() const
{
	switch (ShipCamIdx)
	{
	case 2: return FRotator(-35.f, 0.f, 0.f);    // sotto: davanti e in giu', per posarsi
	case 3: return FRotator(-12.f, 180.f, 0.f);  // poppa: indietro, chi ti insegue
	default: return FRotator::ZeroRotator;
	}
}

bool AEyeTerraBase::GetSeat(FVector& OutFloor, FQuat& OutRot) const
{
	FVector Cab;
	FRotator Look;
	if (Shipyard == INDEX_NONE || !GetShipCabin(Cab, Look)) { return false; }
	// il sedile guarda verso la prua: nel sistema del decollo e' +X o -X, in volo lo gira la nave
	const FQuat Face = FRotator(0.f, ShipDirX > 0 ? 0.f : 180.f, 0.f).Quaternion();
	OutFloor = FlyPoint(Cab);
	OutRot = bFlying ? ShipQuat * Face : Face;
	return true;
}

void AEyeTerraBase::UpdateCockpit(float Dt)
{
	FVector Cab;
	FRotator Look;
	const bool bHas = Shipyard != INDEX_NONE && ShipStage >= 3 && GetShipCabin(Cab, Look);
	if (!bHas)
	{
		Cockpit.SetVisible(false);
		return;
	}
	const int32 CkFac = FMath::Clamp(GetShipFaction(), 0, 2);
	if (Cockpit.IsBuilt() && Cockpit.GetFaction() != CkFac) { Cockpit.Destroy(); }
	if (!Cockpit.IsBuilt()) { Cockpit.Build(this, RootComponent, FEyeCockpit::HomeShip, FLinearColor(1.f, 0.42f, 0.1f), CkFac); }
	Cockpit.SetVisible(true);
	FVector Floor; FQuat Q;
	GetSeat(Floor, Q);
	Cockpit.Place(Floor, Q);
	const float Thr = FMath::Clamp(FlySpeed / 9000.f, 0.f, 1.f);
	// (Claude di Manu) la cloche segue i COMANDI (quanto si sta girando), non quanto la nave e' gia' inclinata; chi guarda da un altro PC la ricava
	FVector2D Stick(FMath::Clamp(PitchSpin / 45.f, -1.f, 1.f), FMath::Clamp(YawSpin / 60.f + RollSpin / 120.f, -1.f, 1.f));
	if (!bSeated || Stick.IsNearlyZero(0.01f)) { Stick = FVector2D(FMath::Clamp(ShipPitch / 60.f, -1.f, 1.f), FMath::Clamp(ShipRoll / 45.f, -1.f, 1.f)); }
	Cockpit.Tick(Dt, Stick, bHyper ? 1.f : Thr, bSeated && bFlying);
}

void AEyeTerraBase::BuildStartShip(const FVector& Ground, float Yaw, int32 Stages)
{
	if (Shipyard == INDEX_NONE)
	{
		PlaceFree(B_Shipyard, Ground, Yaw);
	}
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	TArray<FEyeShipVox> L;
	while (ShipStage < FMath::Min(Stages, (int32)ShipStages) && W)
	{
		L.Reset();
		ShipStageBlocks(ShipStage, L);
		{
			EyeNet::FApplyScope NoNet;   // (Claude di Manu) in rete gli altri la mettono da se' (StampCopy)
			for (const FEyeShipVox& V : L) { W->ApplyRemoteVoxel(ShipToWorld(V.L.X, V.L.Y, V.L.Z), V.T); }
		}
		++ShipStage;
	}
	LoadShipDesign();   // (Claude di Simo) i pezzi messi con l'editor nelle partite prima
	RebuildShipExpected();
	MakeShipTV();
	UE_LOG(LogTemp, Display, TEXT("EyeTerraBase: nave a %s, tappe %d, pavimento pieno %d"), *(FVector(ShipOrigin) * VoxelSize).ToString(), ShipStage, (W && W->IsSolid(ShipOrigin - FIntVector(0, 0, 1))) ? 1 : 0);
}

void AEyeTerraBase::DebugDamageShip()
{
	// le prove: una cannonata sul fianco, poi il ragno ripara
	if (Shipyard == INDEX_NONE) { return; }
	if (AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this)) { W->Detonate(ShipLocal(FVector(30.f, -0.5f, 5.f)), 220.f, 0.f, this); }
	ShipDamage = FindShipDamage(nullptr);
	if (ShipDamage > 0) { StartShipWork(-1); }
}

// ----------------------------------------------------------------------
// [F]
// ----------------------------------------------------------------------
int32 AEyeTerraBase::FindUsable(const FVector& Eye, const FVector& Dir, FString& OutPrompt) const
{
	// prima le cose della nave (cassero, cucina, casseretto): indici -10, -11...
	if (const int32 Spot = FindShipSpot(Eye, Dir, OutPrompt); Spot != INDEX_NONE)
	{
		return -10 - Spot;
	}
	int32 Best = INDEX_NONE;
	float BestD = 300.f;
	for (int32 i = 0; i < Objects.Num(); ++i)
	{
		const FEyeBaseObject& O = Objects[i];
		FVector At = O.Pos + FVector(0, 0, 50);
		if (O.Type == B_Shipyard)
		{
			// il terminale; e, a nave finita, anche la plancia
			At = O.Root ? O.Root->GetComponentTransform().TransformPosition(FVector(-(PadX * 0.5f + 1.5f) * VoxelSize, 0.f, 100.f)) : At;
			FVector Cab;
			FRotator Look;
			if (bFlying) { continue; }
			if (ShipStage >= ShipFlyStage && GetShipCabin(Cab, Look) && FVector::Dist(FlyPoint(Cab) + FVector(0, 0, 100), Eye) < 260.f)
			{
				OutPrompt = ShipStage >= ShipStages ? TEXT("[F] DECOLLA (VERSO LO SPAZIO)") : TEXT("[F] DECOLLA (SUL PIANETA)");
				return i;
			}
		}
		const FVector To = At - Eye;
		const float D = To.Size();
		if (D < BestD && FVector::DotProduct(To.GetSafeNormal(), Dir) > 0.6f)
		{
			BestD = D;
			Best = i;
		}
	}
	if (Best == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	const FEyeBaseObject& O = Objects[Best];
	if (O.bBroken) { OutPrompt = TEXT("ROTTO DALLE ESPLOSIONI: [F] RIPARA (3 RISORSE)"); return Best; }   // (Claude di Simo)
	switch (O.Type)
	{
	case B_Campfire: OutPrompt = TEXT("[F] SCALDATI (+25 VITA)"); break;
	case B_Bed: OutPrompt = TEXT("[F] DORMI (QUI TI SVEGLI SE MUORI)"); break;
	case B_Chest:
	{
		int32 N = 0;
		for (int32 c : O.Store) { N += c; }
		OutPrompt = N > 0 ? FString::Printf(TEXT("[F] RIPRENDI (%d COSE DENTRO)"), N) : FString(TEXT("[F] METTI DENTRO LE RISORSE"));
		break;
	}
	case B_Turret: OutPrompt = FString::Printf(TEXT("[F] RICARICA (4 RISORSE)   COLPI %d"), O.Ammo); break;
	case B_HeavyTurret: OutPrompt = FString::Printf(TEXT("[F] RICARICA (6 RISORSE)   COLPI %d"), O.Ammo); break;
	case B_Gate: OutPrompt = O.bOpen ? TEXT("[F] CHIUDI IL CANCELLO") : TEXT("[F] APRI IL CANCELLO"); break;
	case B_Wire: OutPrompt = TEXT("FILO SPINATO: CHI CI PASSA SANGUINA"); break;
	case B_Searchlight: OutPrompt = O.bOpen ? TEXT("[F] FARO: SOLO DI NOTTE") : TEXT("[F] FARO: SEMPRE ACCESO"); break;
	case B_Shipyard:
		if (bShipWork) { OutPrompt = FString::Printf(TEXT("IL RAGNO STA %s: %d%%"), WorkStage >= 0 ? TEXT("COSTRUENDO") : TEXT("RIPARANDO"), GetShipWorkPercent()); }
		else if (ShipDamage > 0) { OutPrompt = FString::Printf(TEXT("[F] IL RAGNO RIPARA LA NAVE (%d PEZZI, GRATIS). VOLA ANCHE COSI'"), ShipDamage); }
		else
		{
			OutPrompt = ShipStage < ShipStages
				? FString::Printf(TEXT("[F] IL RAGNO COSTRUISCE %d/%d: %s  (%s)"), ShipStage + 1, ShipStages, ShipStageName(ShipStage), *Describe(ShipStageCost(ShipStage)))
				: FString(TEXT("LA NAVE E' PRONTA: SALI DALLA RAMPA, LA PLANCIA E' A PRUA"));
			if (ShipStage >= ShipFlyStage && ShipStage < ShipStages && !bShipWork && ShipDamage == 0) { OutPrompt += TEXT("   (VOLA GIA': SALI IN PLANCIA)"); }
		}
		break;
	default: break;
	}
	return Best;
}

void AEyeTerraBase::Use(int32 Index, AEyeSurvivor* By)
{
	if (Index <= -10)
	{
		UseShipSpot(-10 - Index, By);
		return;
	}
	if (!Objects.IsValidIndex(Index) || !By)
	{
		return;
	}
	FEyeBaseObject& O = Objects[Index];
	UEyeSfx* S = UEyeSfx::Get(this);
	FInventory& Inv = By->GetInv();
	// (Claude di Simo) rotto: prima si ripara
	if (O.bBroken)
	{
		if (!Inv.Pay({ { Scrap, 3 } })) { By->ShowMessage(TEXT("SERVONO 3 RISORSE PER RIPARARLO"), 1.5f); return; }
		RepairObject(O);
		By->ShowMessage(TEXT("RIPARATO"), 1.5f);
		if (S) { S->Play(TEXT("impact_metal"), O.Pos, 0.7f, 1.2f, 3000.f); }
		return;
	}
	switch (O.Type)
	{
	case B_Campfire:
	{
		By->Heal(25.f);
		By->ShowMessage(TEXT("AL CALDO DEL FUOCO: +25 VITA"), 2.f);
		if (S) { S->Play2D(TEXT("eat"), 0.6f, 0.7f); }
		break;
	}
	case B_Bed:
	{
		AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
		if (Sky && Sky->IsNight())
		{
			Sky->SetTimeOfDay(0.02f);
			By->Heal(100.f);
			By->ShowMessage(TEXT("HAI DORMITO FINO ALL'ALBA. L'OCCHIO SI APRE."), 3.f, false);
		}
		else
		{
			By->Heal(25.f);
			By->ShowMessage(TEXT("UN PISOLINO. SI DORME SOLO DI NOTTE."), 2.f);
		}
		if (S) { S->Play2D(TEXT("heal"), 0.6f, 0.6f); }
		break;
	}
	case B_Chest:
	{
		// un baule di prima, con dentro ancora qualcosa: si svuota (i materiali vanno alla fazione)
		for (int32 i = 0; i < O.Store.Num(); ++i) { if (O.Store[i] > 0) { By->GiveItem(i, O.Store[i]); O.Store[i] = 0; } }
		// (Claude di Manu) LA CASSA DELLE MUNIZIONI: si riempiono le armi, le paga la fazione
		if (!Inv.Pay({ { Scrap, 10 } })) { By->ShowMessage(Inv.Missing({ { Scrap, 10 } }), 1.5f); break; }
		By->RefillAmmo();
		By->ShowMessage(TEXT("ARMI RIFORNITE (10 RISORSE)"), 2.f);
		if (S) { S->Play2D(TEXT("crate_open"), 0.7f, 0.8f); }
		break;
	}
	case B_Turret:
		if (!Inv.Pay({ { Scrap, 4 } })) { By->ShowMessage(TEXT("SERVONO 4 RISORSE"), 1.5f); break; }
		O.Ammo += 60;
		By->ShowMessage(TEXT("TORRETTA: +60 COLPI"), 1.5f);
		if (S) { S->Play2D(TEXT("reload_mag"), 0.8f); }
		break;
	case B_HeavyTurret:
		if (!Inv.Pay({ { Scrap, 6 } })) { By->ShowMessage(TEXT("SERVONO 6 RISORSE"), 1.5f); break; }
		O.Ammo += 80;
		By->ShowMessage(TEXT("MITRAGLIERA: +80 COLPI"), 1.5f);
		if (S) { S->Play2D(TEXT("reload_mag"), 0.9f, 0.8f); }
		break;
	case B_Gate:
		SetGate(O, !O.bOpen);
		if (S) { S->Play(TEXT("impact_metal"), O.Pos, 0.8f, O.bOpen ? 0.7f : 0.55f, 3000.f); S->Play(TEXT("metal_break"), O.Pos, 0.35f, 1.4f, 3000.f); }
		break;
	case B_Searchlight:
		O.bOpen = !O.bOpen;
		if (S) { S->Play2D(TEXT("weapon_switch"), 0.6f, 0.7f); }
		break;
	case B_Shipyard:
	{
		// in plancia si decolla sempre: qualche lamiera ammaccata non ferma la nave
		if (!bFlying && !bShipWork)
		{
			FVector Cab;
			FRotator Look;
			if (ShipStage >= ShipFlyStage && GetShipCabin(Cab, Look) && FVector::Dist(FlyPoint(Cab) + FVector(0, 0, 100), By->GetEye()) < 260.f && By->CheckPilotVisor())
			{
				Launch(By);
				break;
			}
		}
		if (bShipWork)
		{
			By->ShowMessage(FString::Printf(TEXT("IL RAGNO STA LAVORANDO: %d%%"), GetShipWorkPercent()), 1.5f);
			break;
		}
		if (ShipDamage > 0)
		{
			// le riparazioni le fa il ragno, gratis: la nave e' casa tua
			StartShipWork(-1);
			break;
		}
		if (bFlying)
		{
			By->ShowMessage(TEXT("LA NAVE E' IN VOLO"), 1.5f);
			break;
		}
		if (ShipStage >= ShipStages)
		{
			By->ShowMessage(TEXT("SALI A BORDO: LA PLANCIA E' A PRUA"), 2.f);
			break;
		}
		const FString Why = ShipStageProblem(By);
		if (!Why.IsEmpty())
		{
			By->ShowMessage(Why, 2.5f);
			if (S) { S->Play2D(TEXT("empty"), 0.6f); }
			break;
		}
		Inv.Pay(ShipStageCost(ShipStage));
		StartShipWork(ShipStage);
		By->ShowMessage(FString::Printf(TEXT("IL RAGNO COSTRUISCE: %s"), ShipStageName(ShipStage)), 3.f, true);
		if (S) { S->Play2D(TEXT("build"), 1.f, 0.7f); S->Play2D(TEXT("metal_break"), 0.5f, 1.3f); }
		break;
	}
	default:
		break;
	}
}

bool AEyeTerraBase::GetBed(FVector& Out) const
{
	return GetObjectLocation(B_Bed, Out);
}

bool AEyeTerraBase::Has(int32 B) const
{
	for (const FEyeBaseObject& O : Objects) { if (O.Type == B) { return true; } }
	return false;
}

bool AEyeTerraBase::GetObjectLocation(int32 B, FVector& Out) const
{
	for (int32 i = Objects.Num() - 1; i >= 0; --i)
	{
		if (Objects[i].Type == B) { Out = Objects[i].Pos; return true; }
	}
	return false;
}

bool AEyeTerraBase::IsNear(int32 B, const FVector& P, float Radius) const
{
	for (const FEyeBaseObject& O : Objects)
	{
		if (O.Type == B && FVector::Dist(O.Pos, P) < Radius) { return true; }
	}
	return false;
}

// ----------------------------------------------------------------------
// Torrette
// ----------------------------------------------------------------------
void AEyeTerraBase::UpdateTurret(FEyeBaseObject& O, float Dt)
{
	if (!O.Head)
	{
		return;
	}
	const bool bHeavy = O.Type == B_HeavyTurret;
	O.Timer -= Dt;
	const FVector Gun = O.Head->GetComponentLocation();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const int32 TeamId = GetShipFaction();
	if (O.Timer <= -0.25f || (O.Target.IsValid() && O.Timer <= 0.f))
	{
		// un bersaglio ogni mezzo secondo: il piu' vicino che ti e' ostile
		O.Timer = 0.f;
		AActor* Best = nullptr;
		float BestD = bHeavy ? 5200.f : 3500.f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || (It->GetSoldierFaction() >= 0 ? It->GetSoldierFaction() == TeamId : !It->IsHostile())) { continue; }
			const float D = FVector::Dist(It->GetCenter(), Gun);
			if (D < BestD && W && W->LineOfSight(Gun, It->GetCenter())) { BestD = D; Best = *It; }
		}
		for (TActorIterator<AEyeSurvivor> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || EyeStory::SideOf(*It) == TeamId) { continue; }
			const FVector Chest = It->GetActorLocation() + FVector(0,0,95);
			const float Dist = FVector::Dist(Chest,Gun);
			if (Dist < BestD && W && W->LineOfSight(Gun,Chest)) { BestD = Dist; Best = *It; }
		}
		O.Target = Best;
	}
	AEyeTerraEnemy* T = Cast<AEyeTerraEnemy>(O.Target.Get());
	AEyeSurvivor* Pilot = Cast<AEyeSurvivor>(O.Target.Get());
	if ((!T || T->IsDead()) && (!Pilot || Pilot->IsDead() || EyeStory::SideOf(Pilot) == TeamId))
	{
		O.Head->SetRelativeRotation(FRotator(0.f, Time * 20.f, 0.f));
		return;
	}
	const FVector AimPoint = T ? T->GetCenter() : Pilot->GetActorLocation() + FVector(0,0,95);
	const FVector To = (AimPoint - Gun).GetSafeNormal();
	const FRotator Want = To.Rotation() - FRotator(0.f, O.Yaw, 0.f);
	O.Head->SetRelativeRotation(FMath::RInterpTo(O.Head->GetRelativeRotation(), FRotator(Want.Pitch, Want.Yaw, 0.f), Dt, bHeavy ? 4.f : 8.f));
	// spara solo quando la canna e' (quasi) sul bersaglio
	const bool bAimed = FVector::DotProduct(O.Head->GetForwardVector(), To) > 0.97f;
	if (O.Timer <= 0.f && O.Ammo > 0 && bAimed)
	{
		O.Timer = bHeavy ? 0.13f : 0.18f;
		--O.Ammo;
		const float Side = bHeavy ? ((++O.Shot % 2) ? 12.f : -12.f) : 0.f;
		const FVector Muzzle = Gun + O.Head->GetForwardVector() * (bHeavy ? 140.f : 104.f) + O.Head->GetRightVector() * Side;
		if (AEyeTerraDirector* D = AEyeTerraDirector::Get(this))
		{
			D->FireBullet(Muzzle, FMath::VRandCone(To, FMath::DegreesToRadians(bHeavy ? 0.9f : 1.5f)) * (bHeavy ? 8000.f : 6000.f), bHeavy ? 38.f : 20.f, this, FLinearColor(1.f, 0.85f, 0.3f), 0.f, TeamId);
		}
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Flash(Muzzle, FLinearColor(1.f, 0.7f, 0.3f), bHeavy ? 50000.f : 30000.f, bHeavy ? 1100.f : 800.f, 0.05f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(bHeavy ? TEXT("torretta_pesante") : TEXT("torretta"), Muzzle, bHeavy ? 0.85f : 0.65f, FMath::FRandRange(0.97f, 1.03f), bHeavy ? 16000.f : 12000.f); }
	}
}

// ----------------------------------------------------------------------
// Le fortificazioni: cancello, filo spinato, faro
// ----------------------------------------------------------------------
void AEyeTerraBase::SetGate(FEyeBaseObject& O, bool bOpen)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	O.bOpen = bOpen;
	auto Cell = [&O](int32 I, int32 Z) { return O.Pad + (O.bAlongX ? FIntVector(I, 0, Z) : FIntVector(0, I, Z)); };
	// i due pali (sempre), l'architrave con le strisce
	for (int32 z = -1; z <= 5; ++z)
	{
		W->SetVoxel(Cell(-3, z), z == 5 ? Hazard : Steel);
		W->SetVoxel(Cell(2, z), z == 5 ? Hazard : Steel);
	}
	for (int32 i = -2; i <= 1; ++i) { W->SetVoxel(Cell(i, 5), (i % 2) ? Hazard : Steel); }
	// l'anta: lamiera blindata con una fascia gialla; aperta = aria
	for (int32 i = -2; i <= 1; ++i)
	for (int32 z = 0; z <= 4; ++z)
	{
		W->SetVoxel(Cell(i, z), bOpen ? (uint8)Air : (z == 2 ? (uint8)Hazard : (uint8)Hull));
	}
	if (O.Lens)
	{
		const FLinearColor C = bOpen ? FLinearColor(0.15f, 1.f, 0.25f) : FLinearColor(1.f, 0.15f, 0.05f);
		O.Lens->SetCustomPrimitiveDataVector4(0, FVector4(C.R, C.G, C.B, 30.f));
	}
}

void AEyeTerraBase::UpdateWire(FEyeBaseObject& O, float Dt)
{
	O.Timer -= Dt;
	if (O.Timer > 0.f || !O.Root) { return; }
	O.Timer = 0.4f;
	const FTransform T = O.Root->GetComponentTransform();
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (It->IsDead() || !It->IsHostile()) { continue; }
		const FVector L = T.InverseTransformPosition(It->GetActorLocation());
		if (FMath::Abs(L.X) < 75.f && FMath::Abs(L.Y) < 115.f && L.Z > -60.f && L.Z < 140.f)
		{
			It->TakeDamage(9.f, FDamageEvent(), nullptr, this);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(It->GetCenter(), FVector::UpVector, 4, FLinearColor(0.6f, 0.05f, 0.03f), 300.f); }
		}
	}
}

void AEyeTerraBase::UpdateSearchlight(FEyeBaseObject& O, float Dt)
{
	if (!O.Head || !O.Spot) { return; }
	AEyeTerraSky* Sky = AEyeTerraSky::Get(this);
	const bool bOn = O.bOpen || (Sky && Sky->IsNight());
	const float Want = bOn ? 600000.f : 0.f;
	const float Now = FMath::FInterpTo(O.Spot->Intensity, Want, Dt, 3.f);
	O.Spot->SetIntensity(Now);
	if (O.Lens) { O.Lens->SetCustomPrimitiveDataVector4(0, FVector4(1.f, 0.95f, 0.8f, 2.f + 60.f * Now / 600000.f)); }
	if (!bOn) { return; }
	// insegue chi arriva (il piu' vicino, ostile, entro 50 m), se no spazza piano
	O.Timer -= Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const FVector Eye = O.Head->GetComponentLocation();
	if (O.Timer <= 0.f)
	{
		O.Timer = 0.6f;
		AActor* Best = nullptr;
		float BestD = 5000.f;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			if (It->IsDead() || !It->IsHostile()) { continue; }
			const float D = FVector::Dist(It->GetCenter(), Eye);
			if (D < BestD && W && W->LineOfSight(Eye, It->GetCenter())) { BestD = D; Best = *It; }
		}
		O.Target = Best;
	}
	FRotator WantRot;
	if (const AEyeTerraEnemy* T = Cast<AEyeTerraEnemy>(O.Target.Get()))
	{
		WantRot = (T->GetCenter() - Eye).Rotation() - FRotator(0.f, O.Yaw, 0.f);
	}
	else
	{
		WantRot = FRotator(-12.f + FMath::Sin(Time * 0.37f) * 5.f, FMath::Sin(Time * 0.21f + O.Pos.X) * 80.f, 0.f);
	}
	O.Head->SetRelativeRotation(FMath::RInterpTo(O.Head->GetRelativeRotation(), FRotator(WantRot.Pitch, WantRot.Yaw, 0.f), Dt, 2.5f));
}

// ----------------------------------------------------------------------
// Il decollo
// ----------------------------------------------------------------------
void AEyeTerraBase::Launch(AEyeSurvivor* By)
{
	if (bLaunching || bFlying || ShipStage < ShipFlyStage || bShipWork)
	{
		return;
	}
	// (Claude di Manu) LE CHIAVI: ognuno fa decollare la sua
	if (!IsMine())
	{
		if (By) { By->ShowMessage(TEXT("QUESTA NAVE E' DI UN ALTRO GENERALE: LA TUA LA CHIAMI CON U"), 3.f, true); }
		return;
	}
	RebuildShipExpected();
	LaunchCells();
	if (!bFlying)
	{
		return;
	}
	++NetLaunchSeq;
	Rider = By;
	if (By)
	{
		By->CloseMenu();
		SitDown(By);
		By->ShowMessage(TEXT("LA CASA SI ALZA. MOUSE PRUA, A/D VIRATA, W ACCELERA, S FRENA, SHIFT SPINTA, J IPERVELOCITA', L ATTERRA. ATTENTO: GLI SCHIANTI LA ROMPONO"), 7.f, true);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), 1.f, 1.f); }
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->OnLaunch(); }
	SendNetShip(0.f, true);
}


void AEyeTerraBase::LaunchCells()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || bFlying)
	{
		return;
	}
	// ogni computer stacca la sua nave (e' uguale per tutti): i blocchi tolti non viaggiano in rete
	EyeNet::FApplyScope NoNet;
	TArray<FIntVector> Cells;
	// (Claude di Manu) dove il mondo non e' caricato ogni blocco risulta pieno: li' la nave si fa dal progetto, se no si porta via la terra
	bool bHere = true;
	for (const int32 Px : { -12, ShipLen / 2, ShipLen + 24 }) for (const int32 Py : { -14, ShipW + 13 }) { bHere &= W->IsGeneratedAt(AEyeVoxelWorld::VoxelCenter(ShipToWorld(Px, Py, 4))); }
	ShipCells.Reset();
	EngineKeys.Reset();
	ShipMin = FIntVector(INT_MAX);
	ShipMax = FIntVector(INT_MIN);
	for (int32 x = -12; bHere && x <= ShipLen + 24; ++x)
	for (int32 y = -14; y <= ShipW + 13; ++y)
	for (int32 z = 0; z <= 44; ++z)
	{
		if (ShipGap(x)) { continue; }   // (Claude di Simo) il tratto tolto della nave piu' corta
		const FIntVector V = ShipToWorld(x, y, z);
		// solo la nave (e quello che ci hai messo dentro, e quello che hai aggiunto con l'editor): non la terra su cui e' posata
		if (W->IsSolid(V) && (ShipExpected.Contains(FIntVector(x, y, z)) || InHull(x, y, z)))
		{
			Cells.Add(V);
			// i blocchi della nave restano "veri" per chi ci cammina dentro mentre vola
			ShipCells.Add(V, W->GetVoxel(V));
			if (x < 11) { EngineKeys.Add(V); }   // FASE D: la poppa (sala macchine e ugelli) sono i motori
			ShipMin = FIntVector(FMath::Min(ShipMin.X, V.X), FMath::Min(ShipMin.Y, V.Y), FMath::Min(ShipMin.Z, V.Z));
			ShipMax = FIntVector(FMath::Max(ShipMax.X, V.X), FMath::Max(ShipMax.Y, V.Y), FMath::Max(ShipMax.Z, V.Z));
		}
	}
	FVector Origin;
	if (Cells.Num() < ShipExpected.Num() / 2 && (!IsMine() || !bHere))
	{
		// RETE: la nave-casa di chi ospita e' posata dove qui il mondo non e' ancora caricato (un'altra base):
		// la si fa dal progetto, cosi' chi entra la vede partire e volare
		for (const TPair<FIntVector, uint8>& E : ShipExpected) { W->ApplyRemoteVoxel(ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z), 0); }
		ShipCells.Reset();
		EngineKeys.Reset();
		ShipMin = FIntVector(INT_MAX);
		ShipMax = FIntVector(INT_MIN);
		for (const TPair<FIntVector, uint8>& E : ShipExpected)
		{
			const FIntVector V = ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z);
			ShipCells.Add(V, E.Value);
			if (E.Key.X < 11) { EngineKeys.Add(V); }
			ShipMin = FIntVector(FMath::Min(ShipMin.X, V.X), FMath::Min(ShipMin.Y, V.Y), FMath::Min(ShipMin.Z, V.Z));
			ShipMax = FIntVector(FMath::Max(ShipMax.X, V.X), FMath::Max(ShipMax.Y, V.Y), FMath::Max(ShipMax.Z, V.Z));
		}
		UE_LOG(LogTemp, Display, TEXT("RETE: una nave-casa e' lontana (%d blocchi qui): la faccio dal progetto (%d)"), Cells.Num(), ShipCells.Num());
		ShipMesh = W->MeshFromCells(ShipCells, Origin);
	}
	else
	{
		ShipMesh = W->DetachToMesh(Cells, Origin);
	}
	// il disegno dei blocchi segue la nave (M_VoxelShip: coordinate locali), non scorre quando vola
	if (ShipMesh) { if (UMaterialInterface* SM = EyeAssets::Material(TEXT("M_VoxelShip"))) { ShipMesh->SetMaterial(0, SM); } ShipMesh->SetCustomPrimitiveDataFloat(11, 1.f); }   // (11: e' la nave del giocatore, cubetti da 6 cm e onda di luce)
	if (!ShipMesh)
	{
		ShipCells.Reset();
		return;
	}
	// FASE D: i motori interi sono i piu' che si sono visti (se riparti senza riparare restano rotti)
	EngineNow = EngineKeys.Num();
	EngineBase = FMath::Max(EngineBase, EngineNow);
	bEngineWarned = false;
	MeshMin = ShipMin;   // l'angolo della mesh resta questo anche quando il megazord la allarga
	DockMask = 0;
	for (int32 s = 0; s < 4; ++s) { DockAdded[s].Reset(); DockRemoved[s].Reset(); }
	FlightLost.Reset();   // quello che manca ancora lo ripara il ragno a terra (o si stacca col decollo)
	bFlightFixSaid = false;
	bLaunching = true;
	bFlying = true;
	bAutopilot = false;
	bLanding = false;
	bCeilingSaid = false;
	bSeated = false;
	LaunchTime = 0.f;
	LaunchStart = ShipMesh->GetComponentLocation();
	ShipOffset = FVector::ZeroVector;
	ShipVel = FVector::ZeroVector;
	ShipYaw = 0.f;
	ShipPitch = 0.f;
	ShipRoll = 0.f;
	ResetFeel();
	bHyper = false;
	ShipQuat = FQuat::Identity;
	ShipPivot = (FVector(ShipMin) + FVector(ShipMax) + FVector(1.f)) * 0.5f * VoxelSize;
	// la pelle esterna (i blocchi piu' in fuori lungo x, y e z): sono quelli che urtano il mondo
	{
		TMap<FIntPoint, FIntPoint> AlongX, AlongY, AlongZ;   // min e max per ogni riga
		auto Grow = [](TMap<FIntPoint, FIntPoint>& M, const FIntPoint& K, int32 V)
		{
			if (FIntPoint* E = M.Find(K)) { E->X = FMath::Min(E->X, V); E->Y = FMath::Max(E->Y, V); }
			else { M.Add(K, FIntPoint(V, V)); }
		};
		for (const TPair<FIntVector, uint8>& C : ShipCells)
		{
			Grow(AlongX, FIntPoint(C.Key.Y, C.Key.Z), C.Key.X);
			Grow(AlongY, FIntPoint(C.Key.X, C.Key.Z), C.Key.Y);
			Grow(AlongZ, FIntPoint(C.Key.X, C.Key.Y), C.Key.Z);
		}
		SkinPts.Reset();
		for (const TPair<FIntVector, uint8>& C : ShipCells)
		{
			const FIntVector& V = C.Key;
			const FIntPoint& X = AlongX[FIntPoint(V.Y, V.Z)];
			const FIntPoint& Y = AlongY[FIntPoint(V.X, V.Z)];
			const FIntPoint& Z = AlongZ[FIntPoint(V.X, V.Y)];
			if (V.X == X.X || V.X == X.Y || V.Y == Y.X || V.Y == Y.Y || V.Z == Z.X || V.Z == Z.Y)
			{
				SkinPts.Add(AEyeVoxelWorld::VoxelCenter(V));
			}
		}
		constexpr int32 MaxSkin = 1500;
		if (SkinPts.Num() > MaxSkin)
		{
			const int32 Step = SkinPts.Num() / MaxSkin + 1;
			TArray<FVector> Few;
			for (int32 i = 0; i < SkinPts.Num(); i += Step) { Few.Add(SkinPts[i]); }
			SkinPts = MoveTemp(Few);
		}
	}
	ShipHull = 100.f; ShipShield = 100.f;
	bWrecking = false;
	bLastLandWreck = false;
	FlySpeed = 0.f;
	CrashCooldown = 0.f;
	WreckTimer = -1.f;
	ControlFix = -1.f;
	EngineLight = NewObject<UPointLightComponent>(this);
	EngineLight->SetupAttachment(ShipMesh);
	EngineLight->SetRelativeLocation(ShipLocal(FVector(-9.f, ShipW * 0.5f, 6.f)) - LaunchStart);
	if (ShipTV) { ShipTV->SetVisibility(false, true); }
	for (UPointLightComponent* L : ShipLights) { if (L) { L->SetVisibility(false); } }
	EngineLight->SetIntensity(0.f);
	EngineLight->SetAttenuationRadius(8000.f);
	EngineLight->SetLightColor(FLinearColor(1.f, 0.45f, 0.15f));
	EngineLight->RegisterComponent();
	BuildSails();   // il veliero apre le vele di luce
}

void AEyeTerraBase::MakeShipQuat()
{
	// beccheggio e rollio sono "della prua": se la nave guarda -X i loro segni nel mondo si invertono
	const float Dir = ShipDirX >= 0 ? 1.f : -1.f;
	ShipQuat = NetTurn * FRotator((ShipPitch + FeelPitch) * Dir, ShipYaw, (ShipRoll + FeelRoll) * Dir).Quaternion();
}

void AEyeTerraBase::UpdateFeel(float Dt, bool bCalm)
{
	// (Claude di Manu) IL PESO: accelerando alza il muso, frenando lo abbassa, spinta di lato si corica; ferma in aria dondola appena.
	// Una molla poco smorzata: arriva, passa un filo oltre e torna
	const FVector Acc = (ShipVel - FeelVel) / FMath::Max(Dt, 0.001f);
	FeelVel = ShipVel;
	float WantP = 0.f, WantR = 0.f;
	if (!bCalm)
	{
		const FVector Fw = GetShipForward(), Rt = FVector::CrossProduct(FVector::UpVector, Fw).GetSafeNormal();
		WantP = FMath::Clamp(FVector::DotProduct(Acc, Fw) / 9000.f * 4.5f, -7.f, 5.f);
		WantR = FMath::Clamp(FVector::DotProduct(Acc, Rt) / 6000.f * 5.f, -6.f, 6.f);
		const float Still = 1.f - FMath::Clamp(ShipVel.Size() / 1500.f, 0.f, 1.f);
		WantP += Still * 0.5f * FMath::Sin(Time * 0.9f);
		WantR += Still * 0.8f * FMath::Sin(Time * 0.63f + 1.f);
	}
	const float W = bCalm ? 5.f : 3.6f, Z = bCalm ? 1.f : 0.6f;
	const int32 N = FMath::Clamp(FMath::CeilToInt(Dt / 0.02f), 1, 6);
	const float H = Dt / N;
	for (int32 i = 0; i < N; ++i)
	{
		FeelPitchV += (W * W * (WantP - FeelPitch) - 2.f * Z * W * FeelPitchV) * H; FeelPitch += FeelPitchV * H;
		FeelRollV += (W * W * (WantR - FeelRoll) - 2.f * Z * W * FeelRollV) * H; FeelRoll += FeelRollV * H;
	}
	if (bCalm && FMath::Abs(FeelPitch) + FMath::Abs(FeelRoll) < 0.08f) { FeelPitch = FeelRoll = FeelPitchV = FeelRollV = 0.f; }
}

FVector AEyeTerraBase::FlyPoint(const FVector& L) const
{
	if (!bFlying)
	{
		return L;
	}
	return ShipPivot + ShipQuat.RotateVector(L - ShipPivot) + ShipOffset;
}

FVector AEyeTerraBase::FlyLocal(const FVector& World) const
{
	if (!bFlying)
	{
		return World;
	}
	return ShipPivot + ShipQuat.UnrotateVector(World - ShipOffset - ShipPivot);
}

bool AEyeTerraBase::GetParkedBox(FVector& Min, FVector& Max) const
{
	if (bFlying || ShipExpected.Num() == 0) { return false; }
	FBox& B = ParkBox;   // (si rifa' solo se la nave si sposta o cambia)
	FIntVector& KeyAt = ParkKey;
	int32& KeyN = ParkN;
	const FIntVector At = ShipToWorld(0, 0, 0);
	if (At != KeyAt || KeyN != ShipExpected.Num())
	{
		KeyAt = At;
		KeyN = ShipExpected.Num();
		B = FBox(ForceInit);
		for (const TPair<FIntVector, uint8>& E : ShipExpected) { B += FVector(ShipToWorld(E.Key.X, E.Key.Y, E.Key.Z)) * VoxelSize; }
	}
	Min = B.Min;
	Max = B.Max + FVector(VoxelSize);
	return true;
}

FVector AEyeTerraBase::GetShipCenter() const
{
	return FlyPoint(ShipLocal(FVector(ShipLen * 0.5f, ShipW * 0.5f, 6.f)));
}

FVector AEyeTerraBase::GetShipForward() const
{
	const FVector Bow = (ShipLocal(FVector(1.f, 0.f, 0.f)) - ShipLocal(FVector::ZeroVector)).GetSafeNormal2D();
	return ShipQuat.RotateVector(Bow);
}

float AEyeTerraBase::GetShipAltitude() const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!bFlying || !W) { return 0.f; }
	const FVector P = LaunchStart + ShipOffset;
	// nello spazio libero la quota e' dalla sfera del pianeta (puoi esserci anche sotto)
	FVector FreeC;
	double FreeR;
	if (AEyeTerraSpace::GetFreeOrbit(this, FreeC, FreeR)) { return (float)((FVector3d(P) - FVector3d(FreeC)).Size() - FreeR); }
	const EyeTerra::FColumnSample S = W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize));
	return P.Z - FMath::Max(S.Height, WaterLevel) * VoxelSize;
}

bool AEyeTerraBase::IsAboard(const FVector& WorldFeet, FVector& OutOffset) const
{
	if (!bFlying)
	{
		return false;
	}
	OutOffset = ShipOffset;
	const FIntVector V = AEyeVoxelWorld::ToVoxel(FlyLocal(WorldFeet));
	return V.X >= ShipMin.X - 1 && V.X <= ShipMax.X + 1 && V.Y >= ShipMin.Y - 1 && V.Y <= ShipMax.Y + 1 && V.Z >= ShipMin.Z - 1 && V.Z <= ShipMax.Z + 4;
}

bool AEyeTerraBase::TouchesGround(const FIntVector& Off) const
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	for (const TPair<FIntVector, uint8>& C : ShipCells)
	{
		const FIntVector Below = C.Key - FIntVector(0, 0, 1);
		if (ShipCells.Contains(Below)) { continue; }   // solo la pancia
		if (W->IsSolid(Below + Off) || W->IsSolid(C.Key + Off)) { return true; }
	}
	return false;
}

void AEyeTerraBase::Land(const FIntVector& Off, bool bWreck)
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	// MEGAZORD: prima di posarsi le navi agganciate si staccano (restano in aria, libere)
	for (int32 s = 3; s >= 0; --s) { if (IsDocked(s)) { MergeDock(s, false); } }
	{
		// i blocchi tornano nel mondo, dove la nave e' arrivata (ogni computer li rimette da se')
		EyeNet::FApplyScope NoNet;
		for (const TPair<FIntVector, uint8>& C : ShipCells) { W->ApplyRemoteVoxel(C.Key + Off, C.Value); }   // (Claude di Manu) anche dove il mondo qui non e' ancora caricato
	}
	ShipCells.Reset();
	ShipOrigin += Off;
	const FVector Move = FVector(Off) * VoxelSize;
	ClearSails();
	bSummoned = false;
	WarpTime = -1.f;
	WarpCharge = 0.f;
	if (MountRoot && ShipMesh && MountRoot->GetAttachParent()==ShipMesh.Get())
    {
        MountRoot->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        MountRoot->SetAbsolute(true,true,true);
        MountRoot->AttachToComponent(RootComponent,FAttachmentTransformRules::KeepWorldTransform);
        MountRoot->SetWorldTransform(FTransform::Identity);
        MountTimer=0.f;
    }
    if (ShipMesh) { ShipMesh->DestroyComponent(); ShipMesh = nullptr; }
	if (EngineLight) { EngineLight->DestroyComponent(); EngineLight = nullptr; }
	for (UPointLightComponent* L : ShipLights)
	{
		if (L) { L->SetWorldLocation(L->GetComponentLocation() + Move); L->SetVisibility(true); }
	}
	if (ShipTV) { ShipTV->SetWorldLocation(ShipTV->GetComponentLocation() + Move); ShipTV->SetVisibility(true, true); }
	// chi cammina dentro scende con lei, nello stesso posto della casa
	{
		TArray<AEyeSurvivor*> All;
		EyeNet::Survivors(this, All);
		for (AEyeSurvivor* S : All)
		{
			FVector Dummy;
			if (S && !S->IsRemoteCopy() && !(bSeated && S == Rider.Get()) && IsAboard(S->GetActorLocation(), Dummy))
			{
				S->SetActorLocation(FlyLocal(S->GetActorLocation()) + Move + FVector(0, 0, 4.f));
			}
		}
	}
	bFlying = false;
	bLaunching = false;
	bAutopilot = false;
	bLanding = false;
	ShipVel = FVector::ZeroVector;
	ShipOffset = FVector::ZeroVector;
	ShipYaw = 0.f;
	ShipPitch = 0.f;
	ShipRoll = 0.f;
	ResetFeel();
	bHyper = false;
	ShipQuat = FQuat::Identity;
	LastLandOff = Off;
	AEyeSurvivor* R = Rider.Get();
	if (R && bSeated)
	{
		FVector Cab;
		FRotator Look;
		GetShipCabin(Cab, Look);
		bSeated = false;
		R->SetRiding(false);
		R->Teleport(Cab + FVector(-ShipDirX * 2.5f * VoxelSize, 0.f, 4.f));
	}
	bSeated = false;
	bWrecking = false;
	ControlFix = -1.f;
	bLastLandWreck = bWreck;
	FlySpeed = 0.f;
	const FVector At = ShipLocal(FVector(ShipLen * 0.5f, ShipW * 0.5f, 0.f));
	if (bWreck)
	{
		// il relitto: a chi e' qui vicino lo dice lo schermo, il botto lo sentono tutti
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn()); Me && FVector::Dist(Me->GetActorLocation(), At) < 20000.f)
			{
				Me->ShowMessage(TEXT("LA NAVE SI E' SCHIANTATA. IL RAGNO RACCOGLIE I PEZZI E LA RIPARA"), 5.f, true);
			}
		}
		AEyeSurvivor::Shake(this, At, 2.5f, 15000.f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Smoke(At, 30, 260.f, FLinearColor(0.14f, 0.13f, 0.12f), 6.f, 600.f);
			FX->Fireball(At + FVector(0, 0, 300.f), 700.f);
		}
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), At, 1.f, 0.6f, 40000.f); S->Play2D(TEXT("metal_break"), 1.f, 0.45f); }
		if (AEyeSpiderBot* Bot = IsMine() ? AEyeSpiderBot::Get(this) : nullptr) { Bot->Say(TEXT("Che botta. Raccolgo i pezzi e saldo, voi non toccate niente.")); }
		if (IsMine()) { WreckTimer = 0.8f; }   // chi la guidava la spacca (i blocchi viaggiano in rete)
	}
	else
	{
		if (R) { R->ShowMessage(TEXT("ATTERRATI. LA CASA E' QUI, ORA. (F IN PLANCIA PER RIPARTIRE)"), 4.f, true); R->ShowPlanetTitle(); }
		AEyeSurvivor::Shake(this, At, 0.6f, 6000.f);
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(At, 14, 120.f, FLinearColor(0.32f, 0.29f, 0.26f), 3.f, 400.f); }
		if (UEyeSfx* S = UEyeSfx::Get(this)) { if (IsMine()) { S->Play2D(TEXT("metal_break"), 0.8f, 0.6f); } else { S->Play(TEXT("metal_break"), At, 1.f, 0.6f, 15000.f); } }
		if (AEyeSpiderBot* Bot = IsMine() ? AEyeSpiderBot::Get(this) : nullptr) { Bot->Say(TEXT("Posati. Casa nuova, stessa casa.")); }
	}
	if (IsMine())
	{
		SendNetShip(0.f, true);   // gli altri la posano nello stesso punto
	}
}

void AEyeTerraBase::SitDown(AEyeSurvivor* By)
{
	FVector Cab;
	FRotator Look;
	if (!By || !GetShipCabin(Cab, Look)) { return; }
	if (!IsMine())
	{
		By->ShowMessage(TEXT("AL TIMONE CI STA IL SUO GENERALE: QUI SEI OSPITE"), 3.f, true);   // (Claude di Manu) ognuno guida la sua
		return;
	}
	bSeated = true;
	Rider = By;
	// (Claude di Simo) CHI SI SIEDE COMANDA: la chiamata (K) e l'atterraggio da sola finiscono qui (prima continuava a scendere)
	bSummoned = false;
	bLanding = false;
	bLandSeek = false;
	FlySpeed = FMath::Max(0.f, FVector::DotProduct(ShipVel, GetShipForward()));   // riparte alla velocita' che aveva
	By->SetRiding(true);
	By->Teleport(FlyPoint(Cab));
	By->SetView(Look.Yaw + ShipYaw, Look.Pitch);
}

void AEyeTerraBase::StandUp(AEyeSurvivor* By)
{
	FVector Cab;
	FRotator Look;
	if (!By || !GetShipCabin(Cab, Look)) { return; }
	bSeated = false;
	By->SetRiding(false);
	// un passo indietro dalla consolle, verso poppa: dentro la nave, che ti porta con se'
	By->Teleport(FlyPoint(Cab + FVector(-ShipDirX * 2.5f * VoxelSize, 0.f, 4.f)));
	By->ShowMessage(bAutopilot ? TEXT("L'AUTOPILOTA TIENE LA ROTTA. GIRA PER CASA") : TEXT("SEI IN PIEDI: LA NAVE RALLENTA E SI FERMA IN ARIA"), 3.f);
	SendNetShip(0.f, true);
}

void AEyeTerraBase::CarryAboard(const FVector& OldOffset, const FQuat& OldQuat, float OldYaw)
{
	// la vista di chi e' a bordo gira con la prua (il beccheggio e il rollio li aggiunge la telecamera)
	const float DYaw = FMath::FindDeltaAngleDegrees(OldYaw, ShipYaw);
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (AEyeSurvivor* S : All)
	{
		// le copie degli altri le muove la loro posa; il pilota lo rimette in plancia la nave
		if (!S || S->IsRemoteCopy() || (bSeated && S == Rider.Get()))
		{
			continue;
		}
		const FVector P = S->GetActorLocation();
		const FVector L = ShipPivot + OldQuat.UnrotateVector(P - OldOffset - ShipPivot);
		const FIntVector V = AEyeVoxelWorld::ToVoxel(L);
		if (V.X < ShipMin.X - 1 || V.X > ShipMax.X + 1 || V.Y < ShipMin.Y - 1 || V.Y > ShipMax.Y + 1 || V.Z < ShipMin.Z - 1 || V.Z > ShipMax.Z + 4)
		{
			continue;
		}
		S->SetActorLocation(ShipPivot + ShipQuat.RotateVector(L - ShipPivot) + ShipOffset);
		if (FMath::Abs(DYaw) > 0.0001f && !(bHelmMouse && S == GetPilot()))   // chi guida col mouse guarda gia' la prua
		{
			S->SetView(S->GetView().Yaw + DYaw, S->GetView().Pitch);
		}
	}
}

// ----------------------------------------------------------------------
// RETE: chi guida muove la nave; gli altri la copiano e ci salgono
// ----------------------------------------------------------------------
bool AEyeTerraBase::IsShipOwner() const { return NetOwner < 0; }   // (Claude di Manu) ognuno comanda la sua, sempre

FEyeNetShip AEyeTerraBase::MakeNetShip() const
{
	FEyeNetShip S;
	S.bFlying = bFlying;
	S.Launch = (uint8)(NetLaunchSeq & 255);
	S.Offset = ShipOffset;
	S.Yaw = ShipYaw;
	S.Pitch = ShipPitch + FeelPitch;
	S.Roll = ShipRoll + FeelRoll;
	S.bHyper = bHyper;
	S.Vel = ShipVel;
	S.Owner = EyeNet::LocalPlayerId(this);
	S.Stage = (uint8)(ShipStage >= ShipFlyStage ? ShipStage : 0);
	S.Fac = (uint8)GetShipFaction();
	S.Origin = ShipOrigin;
	S.DirX = (int8)ShipDirX;
	S.Space = (int8)(bFlying ? ShipSpace : -1);
	S.bSeated = bSeated;
	S.LandOff = LastLandOff;
	S.Hull = (uint8)FMath::Clamp(FMath::RoundToInt(ShipHull), 0, 100);
	S.Shield = (uint8)FMath::Clamp(FMath::RoundToInt(ShipShield), 0, 100);
	S.bWreck = bWrecking || bLastLandWreck;
	// SISTEMA: il viaggio fra i pianeti (chi e' a bordo vede lo stesso sistema che corre)
	S.Warp = WarpTime >= 0.f && WarpLength > 3.f ? (int16)WarpTarget : (int16)-1;
	S.WarpT = WarpTime;
	S.WarpLen = WarpLength;
	return S;
}

void AEyeTerraBase::SendNetShip(float Dt, bool bForce)
{
	if (!EyeNet::IsNet(this) || !IsMine() || EyeNet::LocalPlayerId(this) < 0)
	{
		return;
	}
	NetSendClock += Dt;
	if (!bForce && NetSendClock < 0.1f)
	{
		return;
	}
	NetSendClock = 0.f;
	const FEyeNetShip S = MakeNetShip();
	if (!EyeNet::IsClient(this))
	{
		if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->SetShip(S); }
	}
	else if (AEyeTerraController* PC = EyeNet::LocalController(this))
	{
		PC->Server_Ship(S);
	}
}

void AEyeTerraBase::ApplyNetShip(const FEyeNetShip& In)
{
	FEyeNetShip S = In;
	const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.05f);
	if (S.bFlying)
	{
		if (!bFlying)
		{
			LaunchCells();
			if (!bFlying) { return; }
			NetLaunchSeq = S.Launch;
			UE_LOG(LogTemp, Display, TEXT("RETE: la nave-casa e' decollata con un altro pilota: la seguo"));
			if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("ship_launch"), GetShipCenter(), 1.f, 1.f, 30000.f); }
		}
		const FVector OldOff = ShipOffset;
		const FQuat OldQ = ShipQuat;
		const float OldYaw = ShipYaw;
		// (Claude di Manu) il padrone puo' essere in orbita mentre io sono a terra (o il contrario): le sue coordinate si portano nel
		// mio spazio. Se sono a bordo e' il contrario: sono io che passo nello spazio della nave
		NetTurn = FQuat::Identity;
		if (LocalAboard()) { AEyeTerraSpace::FollowSpace(this, S.Space); }
		else
		{
			FVector C = ShipPivot + FVector(In.Offset);
			if (AEyeTerraSpace::Rebase(this, S.Space, C, NetTurn))
			{
				S.Offset = C - ShipPivot;
				S.Vel = NetTurn.RotateVector(FVector(In.Vel));
			}
		}
		// lo stato arriva a scatti: tra uno e l'altro la nave va avanti con la sua velocita' (niente
		// tremolio per chi sta a bordo), poi si corregge piano verso dove dovrebbe essere
		if (!FVector(In.Offset).Equals(NetLastOffset, 0.5f))
		{
			NetLastOffset = FVector(In.Offset);
			NetAge = 0.f;
		}
		else
		{
			NetAge = FMath::Min(NetAge + Dt, 0.5f);
		}
		const FVector Target = FVector(S.Offset) + FVector(S.Vel) * (0.05f + NetAge);
		const FVector Predicted = ShipOffset + FVector(S.Vel) * Dt;
		// in ipervelocita' si salta piu' lontano prima di "teletrasportarla"
		ShipOffset = FVector::Dist(Predicted, Target) > (S.bHyper ? 600000.f : 4000.f) ? Target : FMath::VInterpTo(Predicted, Target, Dt, 6.f);
		ShipVel = S.Vel;
		bHyper = S.bHyper;
		ShipHull = S.Hull;
		ShipShield = S.Shield;
		// SISTEMA: il viaggio lo fa il pilota; qui si segue il suo orologio
		if (S.Warp >= 0 && S.WarpT < S.WarpLen - 0.3f && (WarpTime < 0.f || WarpTarget != S.Warp || FMath::Abs(WarpTime - S.WarpT) > 1.f))
		{
			WarpTarget = S.Warp;
			WarpLength = S.WarpLen;
			WarpTime = S.WarpT;
			bWarpJumped = true;
		}
		else if (S.Warp < 0 && WarpTime >= 0.f && WarpLength > 3.f)
		{
			WarpTime = -1.f;   // (Claude di Simo) il pilota ha annullato il viaggio (o e' finito): qui si smette di correre
		}
		if (S.bWreck && !bWrecking)
		{
			bWrecking = true;
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
			{
				FVector Dummy;
				if (AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn()); Me && IsAboard(Me->GetActorLocation(), Dummy))
				{
					Me->ShowMessage(TEXT("LA NAVE E' DISTRUTTA E PRECIPITA! TENETEVI!"), 4.f, true);
				}
			}
		}
		const float K = FMath::Min(1.f, Dt * 12.f);
		ShipYaw += FMath::FindDeltaAngleDegrees(ShipYaw, S.Yaw) * K;
		ShipPitch += (S.Pitch - ShipPitch) * K;
		ShipRoll += (S.Roll - ShipRoll) * K;
		FeelPitch = FeelRoll = 0.f;   // arrivano gia' nei numeri di chi guida
		MakeShipQuat();
		CarryAboard(OldOff, OldQ, OldYaw);
	}
	else if (bFlying)
	{
		UE_LOG(LogTemp, Display, TEXT("RETE: la nave-casa di %d atterra"), NetOwner);
		NetTurn = FQuat::Identity;
		Land(S.Origin - ShipOrigin, S.bWreck);
		bNetStamped = true;
	}
}

void AEyeTerraBase::UpdateLaunch(float Dt)
{
	if (!IsMine()) { if (bFlying) { UpdateFlight(Dt); } return; }
	// (Claude di Manu) il computer di bordo e il salto nella battaglia
	if (APlayerController* BPC = GetWorld()->GetFirstPlayerController())
	{
		if (AEyeSurvivor* BMe = Cast<AEyeSurvivor>(BPC->GetPawn()); BattleKey(BMe)) { BMe->OpenMenu(EEyeMenu::Battles); }
	}
	UpdateBattleJump(Dt);
	EyeBattleJumpTest(this, Dt);
	EyeDuroTest(this, Dt);
	if (!bFlying)
	{
		return;
	}
	UpdateFlight(Dt);
}

void AEyeTerraBase::UpdateShipVisual(float Dt)
{
	const float Speed = ShipVel.Size();
	// la mesh sta ESATTAMENTE dove sono i blocchi "veri" della nave: niente tremolio a caso (prima al
	// decollo la casa saltellava ogni fotogramma e i blocchi sembravano andare per conto loro).
	// Il rombo del decollo lo senti nella telecamera, non nei muri.
	ShipMesh->SetWorldLocationAndRotation(FlyPoint(LaunchStart), ShipQuat);
	if (EngineLight) { EngineLight->SetIntensity((0.35f + FMath::Min(1.f, Speed / 3000.f) + (bHyper ? 1.5f : 0.f)) * 40000.f); }
	if (EngineLight) { EngineLight->SetLightColor(bHyper ? FLinearColor(0.45f, 0.7f, 1.f) : FLinearColor(1.f, 0.45f, 0.15f)); }
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const float SpaceA = AEyeTerraSpace::SpaceAlpha(this);
	if (FX)
	{
		// scarico dei motori: fumo solo nell'aria e solo piano, una fiammata ogni tanto (non a raffica)
		const FVector Exhaust = FlyPoint(ShipLocal(FVector(-7.f, FMath::RandBool() ? 5.5f : 14.5f, 6.f)));
		if (SpaceA < 0.5f && Speed < 8000.f && FMath::FRand() < 0.2f + Speed / 8000.f) { FX->Smoke(Exhaust - FVector(0, 0, 60), 1, 70.f + Speed * 0.02f, FLinearColor(0.3f, 0.28f, 0.26f), 2.5f, 60.f); }
		if (!bHyper && FMath::FRand() < FMath::Min(0.15f, Speed / 40000.f)) { FX->Fireball(Exhaust, 60.f + FMath::Min(Speed, 12000.f) * 0.006f); }
		// IPERVELOCITA': scie di luce che ti sfrecciano accanto
		if (bHyper && Speed > 8000.f)
		{
			const FVector Dir = ShipVel.GetSafeNormal();
			const FVector Center = GetShipCenter();
			for (int32 i = 0; i < 4; ++i)
			{
				FVector Side = FVector::CrossProduct(Dir, FMath::VRand()).GetSafeNormal();
				if (Side.IsNearlyZero()) { Side = FVector::UpVector; }
				const FVector From = Center + Dir * FMath::FRandRange(6000.f, 14000.f) + Side * FMath::FRandRange(2500.f, 7000.f);
				FX->Tracer(From, From - Dir * FMath::FRandRange(6000.f, 12000.f), FLinearColor(0.55f, 0.8f, 1.f), 90000.f, 5.f);
			}
		}
	}
	if (LaunchTime < 3.f) { AEyeSurvivor::Shake(this, FlyPoint(LaunchStart), Dt * 2.f, 6000.f); }
	// (Edward) in ipervelocita' niente scossa continua: la visuale impazziva, soprattutto per chi e' dentro
	// scafo rovinato: fuma; distrutta: brucia e lascia la scia mentre cade
	if (FX && SkinPts.Num() > 0 && (bWrecking || ShipHull < 50.f))
	{
		const float Rate = bWrecking ? 0.9f : (ShipHull < 25.f ? 0.4f : 0.15f);
		if (FMath::FRand() < Rate)
		{
			const FVector P = FlyPoint(SkinPts[FMath::RandRange(0, SkinPts.Num() - 1)]);
			FX->Smoke(P, 1, bWrecking ? 180.f : 90.f, FLinearColor(0.1f, 0.09f, 0.08f), bWrecking ? 4.f : 2.5f, 120.f);
			if (bWrecking && FMath::FRand() < 0.35f) { FX->Fireball(P, 220.f); }
		}
		if (bWrecking) { AEyeSurvivor::Shake(this, GetShipCenter(), Dt * 1.5f, 5000.f); }
	}
}

int32 AEyeTerraBase::CountShipHits(FVector& OutAt) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return 0; }
	// (Claude di Manu) IN ORBITA (spazio libero) si vola intorno alla sfera: di lato o sotto la Z e' negativa, e i blocchi del
	// mondo li' non c'entrano. Prima "sotto il fondo del mondo" contava come roccia: appena usciti dall'atmosfera la nave
	// risultava tutta dentro la roccia e si disintegrava nel vuoto. Contro il pianeta ci pensa EyeFlight::SweepGround.
	FVector OrbC;
	double OrbR;
	if (AEyeTerraSpace::GetFreeOrbit(this, OrbC, OrbR)) { return 0; }
	int32 N = 0;
	FVector Sum = FVector::ZeroVector;
	for (const FVector& L : SkinPts)
	{
		if (!ShipCells.Contains(AEyeVoxelWorld::ToVoxel(L))) { continue; }
		const FVector P = FlyPoint(L);
		const FIntVector V = AEyeVoxelWorld::ToVoxel(P);
		if (V.Z >= WorldHeight) { continue; }
		// sotto il fondo del mondo conta come roccia; le colonne non ancora fatte (255) no
		const uint8 T = V.Z < 0 ? 1 : W->GetVoxel(V);
		if (T != 0 && T != 255)
		{
			Sum += P;
			++N;
		}
	}
	if (N > 0) { OutAt = Sum / N; }
	return N;
}

void AEyeTerraBase::DamageShip(float Amount, const FVector& At, bool bCollision)
{
	if (!bFlying || bWrecking || Amount <= 0.f || !IsShipOwner() || Time < JumpSafe)
	{
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeShip: colpita (%.1f, urto %d) a quota %.0f m, scudo %.0f, scafo %.0f"), Amount, bCollision ? 1 : 0, AEyeTerraSpace::AltitudeOf(this, GetShipCenter()) / 100.f, ShipShield, ShipHull);   // (Claude di Manu) chi la rompe
	if (ShipShield <= 0.f || bCollision) { BlastLook(At, 400.f, Amount * 4.f); }   // (Claude di Manu) i pezzi vicini al colpo
	// (Claude di Simo) LO SCUDO: finche' regge, i colpi (non gli urti) non toccano lo scafo
	if (!bCollision && ShieldTakes(Amount, At)) { SendNetShip(0.f, true); return; }
	Amount /= 1.f + 0.5f * GetDockedCount();   // MEGAZORD: lo scafo piu' grosso regge di piu'
	Amount *= 0.6f;   // (Claude di Simo) FACILE: la nave regge di piu
	const float Was = ShipHull;
	ShipHull = FMath::Max(0.f, ShipHull - Amount);
	// a ogni urto il ragno si mette a rattoppare (UpdateFlight: lo scafo risale piano, se la nave non e' dentro il pianeta)
	if (bCollision) { HullFixDelay = 1.f; }
	if (ShipHull <= 0.f)
	{
		StartWreck(bCollision);
		return;
	}
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
	{
		if (Was >= 50.f && ShipHull < 50.f) { Bot->Say(TEXT("Scafo a meta'. Piano con le manovre.")); }
		else if (Was >= 25.f && ShipHull < 25.f) { Bot->Say(TEXT("Scafo quasi andato! Ancora un colpo e cadiamo.")); }
	}
	SendNetShip(0.f, true);
}

void AEyeTerraBase::StartWreck(bool bCollision)
{
	if (!bFlying || bWrecking)
	{
		return;
	}
	bHyper = false;
	bAutopilot = false;
	bLanding = false;
	FlySpeed = 0.f;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeSurvivor* R = Rider.Get();
	FVector Dummy;
	const bool bMeAboard = Me && (R == Me || IsAboard(Me->GetActorLocation(), Dummy));
	const FVector Center = GetShipCenter();
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		for (int32 i = 0; i < 4 && SkinPts.Num() > 0; ++i) { FX->Fireball(FlyPoint(SkinPts[FMath::RandRange(0, SkinPts.Num() - 1)]), 500.f); }
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("explosion_near"), Center, 1.f, 0.7f, 40000.f); }
	AEyeSurvivor::Shake(this, Center, 2.f, 8000.f);

	// NELLO SPAZIO la nave esplode: chi e' a bordo muore e rinasce nella base della sua fazione; la nave resta
	// ferma (rimessa in sesto) e alla rinascita vola da te come quando la chiami (AEyeSurvivor::Respawn). Claude di Simo.
	// (solo se colpita in battaglia: dopo un urto o uno schianto precipita e il ragno la ripara, vedi sotto)
	if (!bCollision && (AEyeTerraSpace::InOrbit(this) || AEyeTerraSpace::AltitudeOf(this, Center) > AEyeTerraSpace::OrbitOut))
	{
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			for (int32 i = 0; i < 10 && SkinPts.Num() > 0; ++i) { FX->Fireball(FlyPoint(SkinPts[FMath::RandRange(0, SkinPts.Num() - 1)]), 900.f); }
		}
		if (R && bSeated) { R->SetRiding(false); }
		bSeated = false;
		bWrecking = false;
		ShipHull = 60.f;
		ShipVel = FVector::ZeroVector;
		if (bMeAboard && !Me->IsDead())
		{
			Me->ShowMessage(TEXT("LA NAVE ESPLODE NEL VUOTO!"), 3.f, true);
			Me->DieInSpace(Center);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeShip: nave esplosa nello spazio (a bordo: %d)"), bMeAboard ? 1 : 0);
		SendNetShip(0.f, true);
		return;
	}

	// NELL'ATMOSFERA i comandi saltano e la nave precipita, ma il ragno corre a riparli: fra 3 secondi si guida di
	// nuovo (il pilota resta al suo posto). Se tocca terra prima, si schianta come prima.
	bWrecking = true;
	ShipHull = 0.f;
	ControlFix = 3.f;
	if (bMeAboard)
	{
		Me->ShowMessage(TEXT("I COMANDI NON RISPONDONO! IL RAGNO LI STA RIPARANDO..."), 3.f, true);
	}
	if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Perdiamo quota! Tengo io i cavi: tre secondi e ti ridò i comandi!")); }
	SendNetShip(0.f, true);
}

void AEyeTerraBase::WreckAftermath()
{
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || bFlying || Shipyard == INDEX_NONE)
	{
		return;
	}
	// il relitto si spacca: un'esplosione in mezzo e squarci sui fianchi (blocchi veri: viaggiano in rete)
	W->Detonate(ShipLocal(FVector(ShipLen * 0.45f, ShipW * 0.5f, 6.f)), 380.f, 30.f, this);
	for (int32 i = 0; i < 6; ++i)
	{
		const float Y = FMath::RandBool() ? FMath::FRandRange(-0.5f, 3.f) : FMath::FRandRange(ShipW - 3.f, ShipW + 0.5f);
		W->Carve(ShipLocal(FVector(FMath::FRandRange(2.f, ShipLen - 3.f), Y, FMath::FRandRange(2.f, 12.f))), FMath::FRandRange(180.f, 320.f), true, 30);
	}
	// il ragno comincia subito a rimetterla in sesto (poi si riparte dalla plancia)
	ShipDamage = FindShipDamage(nullptr);
	if (ShipDamage > 0 && !bShipWork) { StartShipWork(-1); }
}

void AEyeTerraBase::UpdateFlight(float Dt)
{
	if (!bFlying || !ShipMesh)
	{
		return;
	}
	LaunchTime += Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeSurvivor* R = Rider.Get();
	auto Down = [PC](const FKey& K) { return PC && PC->IsInputKeyDown(K); };
	auto Hit = [PC](const FKey& K) { return PC && PC->WasInputKeyJustPressed(K); };
	bool bOwner = IsShipOwner();

	// sedersi / alzarsi alla plancia (F), vista (V), atterraggio (L), autopilota (P)
	FVector Cab;
	FRotator Look;
	GetShipCabin(Cab, Look);
	if (Me && LaunchTime > 1.5f && !Me->IsInMenu())
	{
		if (bSeated && R==Me && PadPhase==0 && (Hit(EKeys::F) || Hit(EKeys::L)))
        {
            if (AEyeTerraSpace* Region=AEyeTerraSpace::Get(this); Region && Region->TryBridge(Me,this))
            {
                bLanding=false; bLandSeek=false; bAutopilot=false; bHyper=false;
                FlySpeed=0.f; ShipVel=FVector::ZeroVector;
                return;
            }
        }
        if (bSeated && R == Me && Hit(EKeys::F))
		{
			StandUp(Me);
		}
		else if (!bSeated && !Me->IsRiding() && ((Hit(EKeys::F) && FVector::Dist(Me->GetActorLocation(), FlyPoint(Cab)) < 260.f) || WheelRequest.Get() == Me))
		{
			WheelRequest.Reset();   // dal timone del casseretto: si va in plancia
			if (bWrecking)
			{
				Me->ShowMessage(TEXT("I COMANDI NON RISPONDONO: IL RAGNO LI STA RIPARANDO..."), 2.f, true);
			}
			else if (!bOwner)
			{
				// (Claude di Manu) LE CHIAVI: ogni generale guida la sua
				Me->ShowMessage(TEXT("LA GUIDA SOLO IL SUO GENERALE: FAI DA EQUIPAGGIO (F AI CANNONI), LA TUA LA CHIAMI CON U"), 3.f, true);
			}
			else if (!Me->CheckPilotVisor())
			{
				// (Claude di Simo) senza visore non si guida: l'avviso lo spiega
			}
			else
			{
				// la prendi tu: da qui in poi la muove questo computer
				SitDown(Me);
				R = Me;
				SendNetShip(0.f, true);
			}
		}
		if (bSeated && R == Me && Hit(EKeys::V))
		{
			// (Claude di Manu) V: CAM PRUA -> CAM SOTTO -> CAM POPPA -> PLANCIA -> DA FUORI -> CAM PRUA
			if (bThirdPerson) { bThirdPerson = false; ShipCamIdx = 0; }   // (Claude di Manu) prima la plancia coi comandi, poi le telecamere
			else if (ShipCamIdx == 3) { bThirdPerson = true; }
			else { ++ShipCamIdx; }
			Me->ShowMessage(bThirdPerson ? TEXT("VISTA DA FUORI") : FString::Printf(TEXT("%s (V CAMBIA)"), GetShipCamName()), 1.4f);
		}
		if (bSeated && R == Me && PadPhase == 0 && Hit(EKeys::L))
		{
			bLanding = !bLanding;
			bAutopilot = false;
			bLandSeek = false;
			Me->ShowMessage(bLanding ? TEXT("ATTERRAGGIO: LA CASA SI RADDRIZZA, SCENDE DRITTA E SI POSA") : TEXT("ATTERRAGGIO ANNULLATO"), 2.5f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.6f, bLanding ? 0.7f : 1.1f); }
		}
		if (bOwner && Hit(EKeys::P))
		{
			bLanding = false;
			bAutopilot = !bAutopilot;
			AutoDir = Me->GetView().Vector().GetSafeNormal2D();
			if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this))
			{
				FVector Wp;
				FString Lb;
				if (Bot->GetWaypoint(Wp, Lb)) { AutoDir = (Wp - (LaunchStart + ShipOffset)).GetSafeNormal2D(); }
			}
			Me->ShowMessage(bAutopilot ? TEXT("AUTOPILOTA INSERITO") : TEXT("AUTOPILOTA SPENTO: GUIDI TU"), 2.5f, true);
			if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.6f, bAutopilot ? 1.3f : 0.8f); }
		}
	}

	// (Claude di Simo) mentre scende da sola: W, S o Spazio e la guidi tu
	if (bLanding && bSeated && R && R == Me && bOwner && !Me->IsInMenu() && (Hit(EKeys::W) || Hit(EKeys::S) || Hit(EKeys::SpaceBar)))
	{
		bLanding = false;
		bLandSeek = false;
		Me->ShowMessage(TEXT("ATTERRAGGIO ANNULLATO: GUIDI TU (L PER POSARTI)"), 2.f, true);
	}

	// in rete, se la guida un altro: si copia la sua nave
	if (!bOwner)
	{
		if (const AEyeNetState* NS = AEyeNetState::Get(this)) { if (const FEyeNetShip* S = NS->FindShip(NetOwner)) { ApplyNetShip(*S); } }
		if (bFlying && ShipMesh) { UpdateVoyage(Dt, LocalAboard() ? Me : nullptr, false); UpdateShipVisual(Dt); }
		return;
	}

	if (UpdatePad(Dt, R)) { return; }   // (Claude di Manu) sulla pista di un incrociatore (Terra/EyeDeckLanding.cpp)
	// la spinta che vuoi
	FVector Want = FVector::ZeroVector;
	float MaxSpeed = 2800.f;
	float TurnTo = TNumericLimits<float>::Max();   // l'imbardata verso cui girare la prua
	float PitchTo = 0.f;                           // il beccheggio voluto (di base: dritta)
	const float Alt = GetShipAltitude();
	const float SpaceScale = AEyeTerraSpace::SpeedScale(this);
	constexpr float MaxPitch = 80.f;
	bool bManual = false;    // la guida a mano: niente "mani invisibili" che la tengono su, ci si puo' schiantare
	float Bank = 0.f;        // A/D: rollio in piu' in virata
	CrashCooldown -= Dt;
	WarnTimer -= Dt;
	if (bWrecking)
	{
		bLanding = false;
		bAutopilot = false;
		// il ragno ripara i comandi mentre si cade: poi si guida di nuovo (scafo rattoppato)
		if (ControlFix > 0.f)
		{
			ControlFix -= Dt;
			if (ControlFix <= 0.f)
			{
				ControlFix = -1.f;
				bWrecking = false;
				ShipHull = 35.f;
				ShipVel.Z = FMath::Max(ShipVel.Z, -600.f);   // riprende quota piano, senza strappi
				if (Me) { Me->ShowMessage(R == Me ? TEXT("IL RAGNO HA RIPARATO I COMANDI: RIPRENDI LA GUIDA!") : TEXT("IL RAGNO HA RIPARATO I COMANDI: TORNA IN PLANCIA (F)"), 3.f, true); }
				if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Fatto! Comandi rimessi. Scafo rattoppato, ma non farci l'abitudine.")); }
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.7f, 1.2f); }
				UE_LOG(LogTemp, Display, TEXT("EyeShip: il ragno ha riparato i comandi (quota %.0f)"), Alt);
				SendNetShip(0.f, true);
			}
		}
	}
	// SCHIANTI (Claude di Simo): finita DENTRO il pianeta (a tutta velocita' succedeva), il ragno la tira fuori sopra il
	// suolo; fuori dal pianeta, dopo ogni urto il ragno rattoppa lo scafo piano piano (anche mentre precipita)
	if (LaunchTime > 2.5f && WarpTime < 0.f)
	{
		// (Claude di Simo) mentre si posa no: sui pendii la piazzola sta anche piu' in basso del suolo sotto il centro, e il ragno la
		// riportava su all'infinito (lo guarda LandWatchdog)
		const bool bInside = Alt < -400.f && !bLanding;
		InsideTime = bInside ? InsideTime + Dt : 0.f;
		if (InsideTime > 0.4f)
		{
			InsideTime = 0.f;
			const FVector OldOffIn = ShipOffset;
			FVector Up = FVector::UpVector;
			FVector FreeC;
			double FreeR;
			if (AEyeTerraSpace::GetFreeOrbit(this, FreeC, FreeR)) { Up = (GetShipCenter() - FreeC).GetSafeNormal(); }
			ShipOffset += Up * (-Alt + 2500.f);
			ShipVel = Up * 400.f;
			FlySpeed = 0.f;
			CarryAboard(OldOffIn, ShipQuat, ShipYaw);
			if (R && bSeated) { R->Teleport(FlyPoint(Cab)); }
			if (Me) { Me->ShowMessage(TEXT("LA NAVE ERA FINITA DENTRO IL PIANETA: IL RAGNO L'HA TIRATA FUORI"), 3.f, true); }
			UE_LOG(LogTemp, Display, TEXT("EyeShip: fuori dal pianeta (era a quota %.0f)"), Alt);
			SendNetShip(0.f, true);
		}
		// (Claude di Simo) lo scudo si ricarica 4 s dopo l'ultimo colpo (in 10 s e' pieno)
		if (ShieldDelay > 0.f) { ShieldDelay -= Dt; }
		else if (ShipShield < 100.f && !bWrecking) { ShipShield = FMath::Min(100.f, ShipShield + 10.f * Dt); }
		if (HullFixDelay > 0.f && !bInside)
		{
			HullFixDelay -= Dt;
			if (HullFixDelay <= 0.f)
			{
				HullFixDelay = 0.f;
				static float LastFixSay = -100.f;
				if (Time - LastFixSay > 20.f)
				{
					LastFixSay = Time;
					if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Botta presa. Rattoppo io lo scafo, tu pensa a guidare.")); }
				}
			}
		}
		else if (HullFixDelay == 0.f && !bInside && !bWrecking)
		{
			ShipHull = FMath::Min(100.f, ShipHull + 6.f * Dt);   // un punto ogni sesto di secondo
			if (ShipHull >= 100.f) { HullFixDelay = -1.f; }
			// IL RAGNO SI VEDE: corre sullo scafo e salda, con le scintille
			static float WeldT = 0.f;
			WeldT -= Dt;
			if (WeldT <= 0.f)
			{
				WeldT = 0.45f;
				const FVector Spot = GetShipCenter() + FMath::VRand() * FMath::Min(GetShipRadius() * 0.35f, 900.f) + FVector(0.f, 0.f, 250.f);
				if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Weld(Spot, Spot); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(Spot, FVector::UpVector, 12, FLinearColor(1.f, 0.85f, 0.4f), 700.f); }
			}
		}
		// DANNI VISIBILI: sotto il 60% lo scafo fuma, sotto il 30% prende anche fuoco
		if (ShipHull < 60.f && !bInside)
		{
			static float SmokeT = 0.f;
			SmokeT -= Dt;
			if (SmokeT <= 0.f)
			{
				SmokeT = ShipHull < 30.f ? 0.08f : 0.18f;
				const FVector Spot = GetShipCenter() + FMath::VRand() * FMath::Min(GetShipRadius() * 0.3f, 800.f);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
				{
					FX->Smoke(Spot, 1, 160.f + (60.f - ShipHull) * 4.f, FLinearColor(0.12f, 0.11f, 0.1f), 2.5f, 60.f);
					if (ShipHull < 30.f)
					{
						FX->Sparks(Spot, FVector::UpVector, 6, FLinearColor(1.f, 0.5f, 0.15f), 900.f);
						if (FMath::FRand() < 0.3f) { FX->Flash(Spot, FLinearColor(1.f, 0.45f, 0.1f), 5.f, 900.f, 0.15f); }
					}
				}
			}
		}
	}
	LandWatchdog(Dt);
	if (LaunchTime < 2.5f)
	{
		// si stacca dal cantiere: dritta, liscia, senza scatti
		const float U = FMath::Clamp(LaunchTime / 2.f, 0.f, 1.f);
		Want = FVector(0, 0, 1400.f * U * U * (3.f - 2.f * U));
		bHyper = false;
	}
	else if (bWrecking)
	{
		// distrutta: niente motori, cade di muso girando su se stessa
		bHyper = false;
		PitchTo = -30.f;
		Want = ShipVel;
	}
	else if (WarpTime >= 0.f)
	{
		// OLTRE LA LUCE: la nave tira dritta (il salto vero lo fa UpdateWarp). SISTEMA: nel VIAGGIO lungo
		// la nave resta quasi ferma sopra il suo pianeta: a correre e' il sistema intorno (EyeTerraPlanets.cpp)
		const float WarpSpeed = WarpLength > 3.f ? 1500.f : 60000.f;
		Want = GetShipForward() * WarpSpeed;
		MaxSpeed = WarpSpeed;
		// (Claude di Manu) il muso resta sulla meta per tutto il viaggio, e i comandi con lui: all'arrivo non c'e' nessuno scatto
		if (const AEyeTerraSpace* VSp = AEyeTerraSpace::Get(this); VSp && IsVoyage() && !VSp->GetTripDir().IsZero())
		{
			const FRotator To = VSp->GetTripDir().Rotation();
			TurnTo = To.Yaw;
			PitchTo = FMath::Clamp(To.Pitch, -MaxPitch, MaxPitch);
			HelmYaw = TurnTo;
			HelmPitch = PitchTo;
			if (bSeated && R && IsMine() && !EyeFlight::FreeLook(PC)) { R->SetView(HelmYaw, HelmPitch); }
		}
	}
	else if (bSummoned && !bLanding)
	{
		// CHIAMATA (K): vola da chi l'ha chiamata, alta sopra il terreno, poi si posa accanto
		const FVector Here = GetShipCenter();
		FVector To = SummonSpot - Here;
		To.Z = 0.f;
		const float Dist = To.Size();
		Want = To.GetSafeNormal() * FMath::Min(9000.f * SpaceScale, 600.f + Dist * 1.2f);
		Want.Z = Alt < 5000.f ? 1500.f : (Alt > 12000.f ? -2500.f : 0.f);
		MaxSpeed = 9000.f * SpaceScale;
		if (Dist > 1500.f) { TurnTo = To.Rotation().Yaw; }
		if (Dist < 1600.f)
		{
			bLanding = true;
			if (AEyeSurvivor* Sm = Summoner.Get()) { Sm->ShowMessage(TEXT("LA NAVE E' ARRIVATA: SI POSA"), 2.5f, true); }
		}
	}
	else if (bLanding)
	{
		// (Claude di Manu) sopra una citta' nemica con lo scudo acceso non si scende: ci resterebbe appoggiata
		if (const AEyeSurvivor* By = R ? R : EyeNet::LocalSurvivor(this); By && !bLandSeek && EyeCityShield::Over(this, GetShipCenter() * FVector(1.f, 1.f, 0.f) + FVector(0.f, 0.f, 3000.f), (int32)By->GetFaction()))
		{
			bLanding = bSummoned = false;
			EyeCityShield::Touch(this, GetShipCenter() - FVector(0.f, 0.f, 1700.f), By, TEXT("LA NAVE"));
		}
		// prima si raddrizza (i blocchi tornano nel mondo dritti), poi scende dritta
		bHyper = false;
		TurnTo = 0.f;
		const bool bStraight = FMath::Abs(FMath::FindDeltaAngleDegrees(ShipYaw, 0.f)) < 0.5f && FMath::Abs(ShipPitch) < 0.5f && FMath::Abs(ShipRoll) < 0.5f;
		Want = FVector(0.f, 0.f, !bStraight ? 0.f : (Alt > 60000.f ? -12000.f : (Alt > 2500.f ? -2200.f : -260.f)));
		if (Alt < 3500.f && !IsGroundLoaded()) { Want.Z = 0.f; }   // (Claude di Simo) aspetta che il terreno sotto si carichi
		MaxSpeed = 12000.f;
		if (bLandSeek)
		{
			// (Claude di Simo) verso la terra piu' vicina, dritta e a quota sicura; arrivata sopra, scende
			const FVector To = LandSeekSpot - (LaunchStart + ShipOffset);
			const double D2 = FVector(To.X, To.Y, 0.0).Size();
			if (D2 > 600.0)
			{
				Want = FVector(To.X, To.Y, 0.0).GetSafeNormal() * FMath::Min(9000.0, 400.0 + D2 * 0.8);
				Want.Z = Alt < 6000.f ? 1500.f : (Alt > 40000.f ? -4000.f : 0.f);
			}
			else
			{
				bLandSeek = false;
				ShipVel.X = ShipVel.Y = 0.f;
			}
		}
	}
	else if (bAutopilot)
	{
		bHyper = false;
		Want = AutoDir * 3200.f;
		Want.Z = Alt < 4500.f ? 600.f : (Alt > 7000.f ? -300.f : 0.f);   // tiene la quota (45-70 m dal suolo)
		MaxSpeed = 3400.f;
		TurnTo = AutoDir.Rotation().Yaw;
	}
	else if (bSeated && R && !R->IsInMenu())
	{
		// come un caccia spaziale: la PRUA va dove guardi col mouse (anche in su e in giu'), e la nave
		// vola dove punta la prua, con lo slancio che ha. Chi e' dentro si inclina con lei.
		bManual = true;
		// COME PLANETSIDE 2 (Terra/EyeFlightControls): il MOUSE e' la prua, la camera sta sulla prua e i cannoni
		// di prua sparano li'. ALT tenuto: sguardo libero. A/D rollio e virata (o di lato, nelle impostazioni).
		const EyeFlight::FSettings& FS = EyeFlight::Get();
		if (!bHelmInit) { HelmYaw = ShipYaw; HelmPitch = ShipPitch; bHelmInit = true; bHelmFree = false; R->SetView(HelmYaw, HelmPitch); }
		const bool bFreeLook = EyeFlight::FreeLook(PC);   // (Claude di Simo) ALT tenuto o K
		EyeFlight::SteerWithMouse(R, bFreeLook, HelmYaw, HelmPitch, MaxPitch, bHelmFree);
		const float AD = EyePad::Axis(PC, EKeys::D, EKeys::A);
		const float Nose = (Down(EKeys::Up) ? 1.f : 0.f) - (Down(EKeys::Down) ? 1.f : 0.f);
		const float Strafe = FS.bStrafeAD ? AD : 0.f;
		if (!FS.bStrafeAD) { HelmYaw += AD * 55.f * Dt; }   // rollio: la nave si inclina e vira
		HelmPitch = FMath::Clamp(HelmPitch + Nose * 45.f * Dt, -MaxPitch, MaxPitch);
		if (!bFreeLook && (AD != 0.f || Nose != 0.f)) { R->SetView(HelmYaw, HelmPitch); }
		Bank = FS.bStrafeAD ? AD * 15.f : AD * 38.f;
		// (Claude di Manu) rotta presa con J: il timone va da solo sulla meta (X, S o J la lasciano)
		if (RouteTo >= 0)
		{
			bool bBlocked = false;
			const AEyeTerraSpace* RSp = AEyeTerraSpace::Get(this);
			const FVector To = RSp ? RSp->GetDirTo(RouteTo, bBlocked) : FVector::ZeroVector;
			if (Hit(EKeys::X) || Hit(EKeys::S) || Hit(EKeys::BackSpace)) { DropRoute(R, TEXT("ROTTA ANNULLATA")); }
			else if (!To.IsZero())
			{
				HelmYaw = To.Rotation().Yaw;
				HelmPitch = FMath::Clamp(To.Rotation().Pitch, -MaxPitch, MaxPitch);
				if (!bFreeLook) { R->SetView(HelmYaw, HelmPitch); }
				Bank = 0.f;
			}
		}
		TurnTo = HelmYaw;
		PitchTo = HelmPitch;
		if (Hit(EKeys::J))   // J: ipervelocita' (tenuto su un pianeta, nello spazio: il salto istantaneo)
		{
			if (RouteTo >= 0) { DropRoute(R, TEXT("ROTTA ANNULLATA")); }
			else if (!bHyper && TakeRoute(R)) {}   // (Claude di Manu) c'e' un pianeta davanti: si prende la rotta
			else if (!bHyper && Alt < 3000.f)
			{
				R->ShowMessage(TEXT("TROPPO VICINO AL SUOLO PER L'IPERVELOCITA'"), 2.f, true);
			}
			else
			{
				bHyper = !bHyper;
				R->ShowMessage(bHyper ? TEXT("IPERVELOCITA'! (J PER USCIRE)") : TEXT("IPERVELOCITA' SPENTA"), 1.8f, true);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("ship_launch"), bHyper ? 0.9f : 0.5f, bHyper ? 1.5f : 0.7f); }
			}
		}
		const bool bBoost = Down(EKeys::LeftShift) && Energy > 0.5f;   // la spinta brucia l'energia stellare
		if (bBoost && Down(EKeys::W)) { Energy = FMath::Max(0.f, Energy - 2.2f * Dt); }
		// IN ORBITA (sopra 8 km, mondo spento) l'ipervelocita' va a 3,2 km/s: un pianeta (60 km) in meno di
		// mezzo minuto. Piu' giu' resta a 900 m/s (sotto c'e' il mondo da caricare).
		const bool bOrbit = AEyeTerraSpace::InOrbit(this);
		MaxSpeed = bHyper ? (bOrbit ? 320000.f : 30000.f * SpaceScale) : (bBoost ? 12000.f : 4500.f) * SpaceScale;   // SPAZIO: nel vuoto corre di piu'
		if (bBoost && bOrbit && !bHyper) { MaxSpeed *= 2.f; }
		// (Claude di Manu) lontano dal pianeta la corsa e' piu' veloce, e rallenta da sola man mano che ci si avvicina
		if (bHyper && bOrbit) { MaxSpeed *= FMath::Clamp(AEyeTerraSpace::AltitudeOf(this, GetShipCenter()) / 1500000.f, 1.f, 5.f); }
		MaxSpeed *= 1.f + 0.15f * GetDockedCount();   // MEGAZORD: ogni nave agganciata spinge
		const FEyeShipStats ShipSt = GetShipStats();
		if (!bHyper) { MaxSpeed *= 1.f + ShipSt.SpeedBonus; }   // EDITOR: i propulsori messi dal giocatore
		if (ShipSt.Thrusters > 0 && Down(EKeys::W)) { UpdateThrusterFx(Dt, bBoost); }
		// FASE D: con i motori rotti va piano (e l'ipervelocita' non parte)
		const float Eng = GetEngineHealth();
		MaxSpeed *= 0.3f + 0.7f * Eng;
		if (bHyper && Eng < 0.25f)
		{
			bHyper = false;
			if (R) { R->ShowMessage(TEXT("MOTORI DISTRUTTI: NIENTE IPERVELOCITA'"), 2.f, true); }
		}
		// la spinta (PlanetSide 2): W avanti, S frena e poi va indietro, senza tasti resta SOSPESA (o tiene la velocita')
		if (Down(EKeys::X)) { FlySpeed = 0.f; bHyper = false; bHelmBrake = true; ShipVel = FVector::ZeroVector; if (Hit(EKeys::X)) { AEyeSurvivor::Shake(this, GetShipCenter(), 0.6f, 6000.f); R->ShowMessage(TEXT("FERMA!"), 0.8f, true); } }   // X: FERMA DI COLPO, anche in ipervelocita'
		else if (RouteTo >= 0) { FlySpeed = FMath::FInterpTo(FlySpeed, 2500.f, Dt, 2.5f); }   // si allinea quasi ferma, coi motori che caricano
		else if (bHyper && FlySpeed > MaxSpeed) { FlySpeed = FMath::FInterpConstantTo(FlySpeed, MaxSpeed, Dt, 400000.f); }   // rientro: frena di colpo
		else if (bHyper) { FlySpeed = FMath::FInterpConstantTo(FlySpeed, MaxSpeed, Dt, bOrbit ? FMath::Max(90000.f, MaxSpeed * 0.45f) : 20000.f); }   // in ipervelocita' corre da sola
		else if (Down(EKeys::W)) { FlySpeed = FMath::FInterpConstantTo(FlySpeed, MaxSpeed, Dt, bBoost ? 9000.f : 2600.f); }
		else if (Down(EKeys::X)) { FlySpeed = 0.f; bHyper = false; bHelmBrake = true; ShipVel = FVector::ZeroVector; if (Hit(EKeys::X)) { AEyeSurvivor::Shake(this, GetShipCenter(), 0.6f, 6000.f); } }   // X: FERMA DI COLPO, a qualsiasi velocita'
		else if (Down(EKeys::S)) { FlySpeed = FMath::FInterpConstantTo(FlySpeed, -1500.f * SpaceScale, Dt, FlySpeed > 0.f ? 30000.f : 2500.f); bHelmBrake = FlySpeed > 0.f; }
		else if (FS.bHover) { FlySpeed = FMath::FInterpConstantTo(FlySpeed, 0.f, Dt, FlySpeed > 6000.f ? FMath::Max(9000.f, FlySpeed * 1.4f) : 2600.f); }   // (Claude di Manu) uscendo dalla corsa frena in un paio di secondi
		else { FlySpeed = FMath::FInterpConstantTo(FlySpeed, FMath::Max(FlySpeed, 0.f), Dt, 1800.f); }
		Want = GetShipForward() * FlySpeed;
		if (Strafe != 0.f)
		{
			const FVector Right = FVector::CrossProduct(FVector::UpVector, GetShipForward()).GetSafeNormal();
			Want += Right * Strafe * 2600.f * SpaceScale;
		}
		if (bBoost && FlySpeed > 6000.f) { AEyeSurvivor::Shake(this, GetShipCenter(), Dt * 0.8f, 4000.f); }
		// Spazio / Ctrl: su e giu' dritti (con Shift a razzo)
		if (Down(EKeys::SpaceBar)) { Want.Z += bBoost ? 32000.f * SpaceScale : 3000.f; }   // a razzo verso l'orbita
		if (Down(EKeys::LeftControl) || Down(EKeys::C)) { Want.Z -= bBoost ? 20000.f * SpaceScale : 3000.f; }
	}
	else
	{
		bHyper = false;   // nessuno al timone: si ferma e si raddrizza
	}
	if (!bSeated) { bHelmInit = false; RouteTo = -1; }   // chi si risiede riparte dalla prua com'e'
	bHelmMouse = bManual;
	if (!bManual)
	{
		FlySpeed = FMath::Max(0.f, FVector::DotProduct(ShipVel, GetShipForward()));   // se ti siedi, riparte da qui
	}
	// vicino al suolo la prua non punta giu' troppo (a mano invece si': sta a te tirare su)
	if (Alt < 6000.f && !bManual && !bWrecking) { PitchTo = FMath::Max(PitchTo, -15.f - 45.f * FMath::Clamp((Alt - 1500.f) / 4500.f, 0.f, 1.f)); }
	// accelera con peso, ma la spinta verticale e' forte
	const FVector OldOff = ShipOffset;
	const FQuat OldQ = ShipQuat;
	const float OldYaw = ShipYaw;
	const float OldPitch = ShipPitch;
	const float OldRoll = ShipRoll;
	if (bWrecking)
	{
		// cade: la gravita' tira giu', l'aria frena il resto
		FVector OrbC;
		double OrbR;
		const FVector Su = AEyeTerraSpace::GetFreeOrbit(this, OrbC, OrbR) ? (GetShipCenter() - OrbC).GetSafeNormal() : FVector::UpVector;   // in orbita "giu'" e' verso la sfera
		ShipVel -= Su * (EyeTerra::GravityAt(GetShipCenter().X) * Dt);   // (Edward) gravita' vera
		ShipVel.X *= 1.f - 0.35f * Dt;
		ShipVel.Y *= 1.f - 0.35f * Dt;
	}
	else
	{
		// a mano la nave segue la prua in fretta (poca deriva); da sola ha piu' peso
		// FASE D: con meno di meta' dei motori la nave non regge il suo peso: scende (a motori morti
		// neanche Spazio la tiene su: cade piano, si puo' solo guidarla verso terra)
		const float EngNow = GetEngineHealth();
		if (EngNow < 0.45f && LaunchTime > 2.5f && !bLanding && WarpTime < 0.f)
		{
			Want.Z -= (0.45f - EngNow) / 0.45f * 3500.f;
			if (!bEngineWarned)
			{
				bEngineWarned = true;
				if (APlayerController* WPC = GetWorld()->GetFirstPlayerController())
				{
					if (AEyeSurvivor* WMe = Cast<AEyeSurvivor>(WPC->GetPawn())) { WMe->ShowMessage(TEXT("MOTORI COLPITI! LA NAVE PERDE QUOTA: PORTALA A TERRA"), 4.f, true); }
				}
				if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("I motori sono a pezzi. Scendiamo, che li rimetto a posto.")); }
			}
		}
		// in frenata (S, X) la nave morde l'aria: si ferma in un attimo
		const float Grip = bHelmBrake ? (Down(EKeys::X) ? 14.f : 7.f) : (bManual ? 3.f : (Want.Size() > 9000.f ? 2.2f : 1.4f));
		ShipVel = FMath::VInterpTo(ShipVel, Want, Dt, WarpTime >= 0.f ? 4.f : (bHyper ? 1.6f : Grip));
		bHelmBrake = false;
	}
	// a mano: avviso se stai per piantarti nel terreno
	if (bManual && R && WarnTimer <= 0.f && ShipVel.Z < -600.f && Alt + ShipVel.Z * 1.5f < 0.f)
	{
		WarnTimer = 1.2f;
		R->ShowMessage(TEXT("TERRENO! TIRA SU!"), 1.f, true);
		if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play2D(TEXT("bot_talk"), 0.7f, 1.6f); }
	}
	// non entra nel terreno: la nave inclinata scende di piu' con la coda (o la prua)
	const float MinAlt = 1200.f + FMath::Abs(FMath::Sin(FMath::DegreesToRadians(ShipPitch))) * ShipLen * VoxelSize * 0.5f + FMath::Abs(FMath::Sin(FMath::DegreesToRadians(ShipRoll))) * ShipW * VoxelSize * 0.5f;
	if (LaunchTime > 2.5f && !bLanding && !bManual && !bWrecking)
	{
		if (Alt < MinAlt) { ShipVel.Z = FMath::Max(ShipVel.Z, (MinAlt - Alt) * 2.f); }
		// in picchiata veloce: frena prima di toccare
		if (ShipVel.Z < 0.f && Alt + ShipVel.Z * 0.8f < MinAlt)
		{
			ShipVel.Z = FMath::Max(ShipVel.Z, (MinAlt - Alt) / 0.8f);
			if (bHyper) { bHyper = false; if (R) { R->ShowMessage(TEXT("SUOLO! IPERVELOCITA' SPENTA"), 1.5f, true); } }
		}
	}
	// (Claude di Manu, chiesto da Manu) niente piu' tetto a 600 m senza il nucleo celeste: la nave che vola esce sempre dal cielo
	// NON SI ENTRA NEL PIANETA: anche a 3 km/s il tratto di questo fotogramma si controlla tutto (Terra/EyeFlightControls)
	if (LaunchTime > 2.5f && !bLanding && !bWrecking && WarpTime < 0.f)
	{
		const float Impact = EyeFlight::SweepGround(this, LaunchStart + ShipOffset, ShipVel, Dt, MinAlt * 0.5f, false);
		if (Impact > 0.f)
		{
			FlySpeed = FMath::Min(FlySpeed, ShipVel.Size());
			if (bHyper) { bHyper = false; if (R) { R->ShowMessage(TEXT("SUOLO! IPERVELOCITA' SPENTA"), 1.5f, true); } }
			if (Impact > 2500.f && CrashCooldown <= 0.f)
			{
				CrashCooldown = 0.6f;
				const FVector At = GetShipCenter() - FVector(0.f, 0.f, MinAlt * 0.5f);
				AEyeSurvivor::Shake(this, At, FMath::Min(2.5f, Impact / 3000.f), 9000.f);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 1.f, 0.6f, 20000.f); }
				if (AEyeVoxelWorld* WW = AEyeVoxelWorld::Get(this)) { WW->DetonateFX(At, 600.f); }
				DamageShip(FMath::Min(40.f, (Impact - 2500.f) / 300.f), At, true);
				if (R && bSeated) { R->ShowMessage(FString::Printf(TEXT("SCHIANTO! SCAFO %d%%"), FMath::RoundToInt(ShipHull)), 2.f, true); }
			}
		}
	}
	const FVector ShipWas = GetShipCenter();
	ShipOffset += ShipVel * Dt;
	// (Claude di Manu) LO SCUDO DELLA CITTA': la nave-casa ci scivola sopra
	if (const AEyeSurvivor* By = bFlying && !bWrecking ? (R ? R : EyeNet::LocalSurvivor(this)) : nullptr)
	{
		const FVector Now = GetShipCenter();
		FVector To = Now, Sn;
		if (FVector::DistSquared(ShipWas, Now) < FMath::Square(60000.0) && EyeCityShield::Wall(this, ShipWas, To, 1700.f, (int32)By->GetFaction(), false, &Sn))
		{
			ShipOffset += To - Now;
			const float Into = -FVector::DotProduct(ShipVel, Sn);
			if (Into > 0.f) { ShipVel += Sn * Into * 1.1f; }
			bHyper = false;
			EyeCityShield::Touch(this, To - Sn * 1700.f, By, TEXT("LA NAVE"));
		}
	}
	// (Claude di Simo) GIGANTI E CORAZZATE SONO SOLIDI anche per la nave-casa: tre sfere dalla poppa alla prua
	if (bFlying)
	{
		const FVector Fw = GetShipForward();
		// (Claude di Simo) prima tutto il tratto del fotogramma (a passi corti), come la navetta: veloce non si passa attraverso
		{
			const FVector MoveS = ShipVel * Dt;
			const FVector End = GetShipCenter();
			FVector P = End - MoveS;
			FVector SN;
			if (EyeSolid::Sweep(this, P, MoveS, 800.f, &SN))
			{
				ShipOffset += P - End;
				const float Into = -FVector::DotProduct(ShipVel, SN);
				if (Into > 0.f)
				{
					if (AEyeSkyWar* RSW = AEyeSkyWar::Get(this)) { RSW->Ram(P - SN * 800.f, Into); }   // (Claude di Manu) l'urto stacca i pezzi dell'incrociatore
					ShipVel += SN * Into * 1.2f;
					if (Into > 2500.f) { AEyeSurvivor::Shake(this, P, FMath::Min(2.5f, Into / 3000.f), 9000.f); if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), P, 1.f, 0.6f, 20000.f); } DamageShip(FMath::Min(25.f, (Into - 2500.f) / 400.f), P, true); }
				}
			}
		}
		for (const float Along : { -900.f, 0.f, 900.f })
		{
			const FVector C0 = GetShipCenter() + Fw * Along;
			FVector C = C0, N;
			if (!EyeSolid::PushOut(this, C, 800.f, nullptr, &N)) { continue; }
			ShipOffset += C - C0;
			const float Into = -FVector::DotProduct(ShipVel, N);
			if (Into > 0.f)
			{
				if (AEyeSkyWar* RSW = AEyeSkyWar::Get(this)) { RSW->Ram(C - N * 800.f, Into); }
				ShipVel += N * Into * 1.2f;
				if (Into > 2500.f) { AEyeSurvivor::Shake(this, C0, FMath::Min(2.5f, Into / 3000.f), 9000.f); if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), C0, 1.f, 0.6f, 20000.f); } DamageShip(FMath::Min(25.f, (Into - 2500.f) / 400.f), C0, true); }
			}
		}
	}
	// la prua gira (a mano: imbardata fino a 100 gradi al secondo, beccheggio 80), e in virata si piega
	const float YawMax = bManual ? 100.f : 60.f;
	const float PitchMax = bManual ? 80.f : 45.f;
	const float Resp = bManual ? 5.5f : 4.f;
	const float TurnAcc = bManual ? 330.f : 110.f;   // (Claude di Manu) parte e si ferma con peso (EyeFlight::Turn)
	float YawRate = 0.f;
	if (TurnTo != TNumericLimits<float>::Max())
	{
		const float Now = GetShipForward().Rotation().Yaw;
		const float D = bLanding ? FMath::FindDeltaAngleDegrees(ShipYaw, 0.f) : FMath::FindDeltaAngleDegrees(Now, TurnTo);
		const float Step = EyeFlight::Turn(D, YawSpin, YawMax, TurnAcc, Resp, Dt);
		ShipYaw += Step;
		YawRate = Step / FMath::Max(Dt, 0.001f);
		if (bLanding && FMath::Abs(FMath::FindDeltaAngleDegrees(ShipYaw, 0.f)) < 0.5f) { ShipYaw = 0.f; }
	}
	else { YawSpin = 0.f; }
	if (bWrecking) { ShipYaw += 14.f * Dt; }   // il relitto gira su se stesso
	const float PStep = EyeFlight::Turn(PitchTo - ShipPitch, PitchSpin, PitchMax, TurnAcc * 0.85f, Resp, Dt);
	ShipPitch = FMath::Clamp(ShipPitch + PStep, -MaxPitch, MaxPitch);
	const float RollTo = bLanding ? 0.f : (bWrecking ? 38.f : FMath::Clamp(YawRate * 0.5f + Bank, -55.f, 55.f));
	EyeMotion::Spring(ShipRoll, RollSpin, RollTo, bManual ? 6.f : 3.5f, Dt);
	if (bLanding && FMath::Abs(ShipPitch) < 0.5f) { ShipPitch = 0.f; }
	if (bLanding && FMath::Abs(ShipRoll) < 0.5f) { ShipRoll = RollSpin = 0.f; }
	UpdateFeel(Dt, bLanding || bWrecking || LaunchTime < 2.5f || WarpTime >= 0.f);
	MakeShipQuat();

	// SCHIANTI: la pelle della nave tocca il mondo (palazzi, montagne) o va sotto il terreno / il mare
	if (LaunchTime > 2.5f && !bLanding)
	{
		FVector At = FVector::ZeroVector;
		const int32 Hits = CountShipHits(At);
		const float AltNow = GetShipAltitude();
		if (bWrecking)
		{
			if (Hits > 0 || AltNow < 80.f)
			{
				// il relitto tocca terra: i blocchi tornano nel mondo dove e' caduto
				FIntVector Off(FMath::RoundToInt(ShipOffset.X / VoxelSize), FMath::RoundToInt(ShipOffset.Y / VoxelSize), FMath::FloorToInt(ShipOffset.Z / VoxelSize));
				// si posa sopra quello che ha colpito (non dentro la roccia: chi e' a bordo resterebbe murato)
				if (const AEyeVoxelWorld* WW = AEyeVoxelWorld::Get(this))
				{
					for (int32 Up = 0; Up < 40; ++Up)
					{
						bool bInside = false;
						for (const TPair<FIntVector, uint8>& C : ShipCells)
						{
							const uint8 T = WW->GetVoxel(C.Key + Off);
							if (T != 0 && T != 255) { bInside = true; break; }
						}
						if (!bInside) { break; }
						++Off.Z;
					}
				}
				CarryAboard(OldOff, OldQ, OldYaw);   // chi e' dentro cade con lei fino all'ultimo
				Land(Off, true);
				return;
			}
		}
		else if (Hits > 0 || AltNow < -150.f)
		{
			if (Hits == 0) { At = GetShipCenter() - FVector(0.f, 0.f, 300.f); }
			const float Speed = ShipVel.Size();
			const FVector Dir = ShipVel.GetSafeNormal();
			// non si entra nei muri: torna dove era un attimo fa
			ShipOffset = OldOff;
			ShipYaw = OldYaw;
			ShipPitch = OldPitch;
			ShipRoll = OldRoll;
			MakeShipQuat();
			AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			if (CrashCooldown <= 0.f && Speed > 700.f)
			{
				// lo SCHIANTO: sfonda quello che trova (palazzi, rocce) e la nave si ammacca
				CrashCooldown = 0.4f;
				const float Rad = FMath::Clamp(200.f + Speed * 0.08f, 280.f, 950.f);
				if (W && Hits > 0) { W->Carve(At + Dir * Rad * 0.3f, Rad, true, 50); }
				if (W) { W->DetonateFX(At, Rad * 0.7f); }
				AEyeSurvivor::Shake(this, At, FMath::Min(2.5f, Speed / 3000.f), 9000.f);
				if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), At, 1.f, 0.6f, 20000.f); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Sparks(At, -Dir, 40, FLinearColor(1.f, 0.6f, 0.2f), 2500.f); }
				const bool bPlow = false;   // niente piu' "passa attraverso": ad alta velocita' finiva dentro il pianeta
				if (bPlow)
				{
					ShipVel *= 0.6f;
				}
				else
				{
					ShipVel = -ShipVel * 0.3f;
					ShipVel.Z = FMath::Max(ShipVel.Z, 600.f);
				}
				FlySpeed = bPlow ? ShipVel.Size() : 0.f;
				DamageShip((Speed - 700.f) / 120.f, At, true);
				if (R && bSeated && !bWrecking)
				{
					R->ShowMessage(FString::Printf(TEXT("SCHIANTO! SCAFO %d%%"), FMath::RoundToInt(ShipHull)), 2.f, true);
				}
			}
			else
			{
				// striscia (o subito dopo un urto): se corre ancora, sfonda un po'; se no si stacca
				if (W && Hits > 0 && Speed > 2500.f) { W->Carve(At + Dir * 150.f, 320.f, true, 6); }
				ShipVel *= Speed > 2500.f ? 0.85f : 0.4f;
				ShipVel.Z = FMath::Max(ShipVel.Z, 250.f);
				FlySpeed = FMath::Min(FlySpeed, ShipVel.Size());
				ShipOffset.Z += 30.f;
			}
		}
	}
	// chi cammina dentro viaggia con la nave, e si inclina con lei (non scivola piu' fuori)
	CarryAboard(OldOff, OldQ, OldYaw);
	// si posa: appena un blocco della pancia tocca qualcosa, la nave torna blocchi nel mondo
	if (bLanding && !bLandSeek && ShipVel.Z < 0.f && ShipYaw == 0.f && ShipPitch == 0.f && ShipRoll == 0.f)
	{
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		const FVector P = LaunchStart + ShipOffset;
		if (W && W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height <= WaterLevel + 1)
		{
			// (Claude di Simo) sotto c'e' il mare (dopo un viaggio si arriva spesso sul mare ai bordi del pianeta):
			// invece di annullare, la nave cerca la terra piu' vicina, ci vola sopra da sola e poi si posa
			bool bFound = false;
			const int32 MyPlanet = EyeTerra::PlanetAtWorld(P.X);
			for (int32 Ring = 1; Ring <= 200 && !bFound; ++Ring)
			{
				const double Rad = Ring * 40.0 * VoxelSize;
				for (int32 a = 0; a < 32; ++a)
				{
					const double Ang = (a + (Ring % 2) * 0.5) * (2.0 * PI / 32.0);
					const FVector Q = P + FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 0.0);
					if (EyeTerra::PlanetAtWorld(Q.X) != MyPlanet) { continue; }
					if (W->GetGen().Sample(FMath::FloorToInt(Q.X / VoxelSize), FMath::FloorToInt(Q.Y / VoxelSize)).Height > WaterLevel + 5)
					{
						// un po' piu' dentro la terra, cosi' tutta la pancia sta sul solido
						LandSeekSpot = Q + (Q - P).GetSafeNormal2D() * 1500.f;
						bFound = true;
						break;
					}
				}
			}
			if (bFound)
			{
				bLandSeek = true;
				if (R) { R->ShowMessage(FString::Printf(TEXT("SOTTO C'E' IL MARE: LA NAVE VOLA DA SOLA ALLA TERRA PIU' VICINA (%.1f KM) E SI POSA"), FVector::Dist2D(P, LandSeekSpot) / 100000.f), 3.f, true); }
				UE_LOG(LogTemp, Display, TEXT("EyeShip: mare sotto la nave, si va alla terra a %.0f m"), FVector::Dist2D(P, LandSeekSpot) / 100.f);
			}
			else
			{
				bLanding = false;
				if (R) { R->ShowMessage(TEXT("NON SUL MARE: CERCA TERRA"), 2.5f, true); }
			}
		}
		else
		{
			const FIntVector Off(FMath::RoundToInt(ShipOffset.X / VoxelSize), FMath::RoundToInt(ShipOffset.Y / VoxelSize), FMath::FloorToInt(ShipOffset.Z / VoxelSize));
			// ATTERRAGGIO VERO: alberi, tetti, massi sotto la pancia si schiacciano; si posa solo sul suolo vero
			if (IsGroundLoaded() && TouchesGround(Off) && !CrushLanding(Off))
			{
				Land(Off);
				return;
			}
		}
	}
	UpdateVoyage(Dt, Me, true);
	if (!bFlying)
	{
		return;
	}
	UpdateShipVisual(Dt);
	if (R && bSeated)
	{
		R->Teleport(FlyPoint(Cab));
	}
	SendNetShip(Dt, false);
	// SPAZIO: abbastanza in alto il cielo diventa spazio, nella stessa mappa (AEyeTerraSpace):
	// niente piu' cambio di livello verso Universe.
	SpaceTimer = 0.f;
}

void AEyeTerraBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Dt = FMath::Min(DeltaSeconds, 0.05f);
	Time += Dt;
	if (!IsMine()) { TickCopy(Dt); return; }   // (Claude di Manu) la nave di un altro (Terra/EyeShipNet.cpp)
	UpdateFleet(Dt);
	// le navi personali (la tua e quelle degli altri) e il megazord
	NaveFotoTest();
	static const bool bAtterraTest = FParse::Param(FCommandLine::Get(), TEXT("EyeAtterraTest"));
	if (bAtterraTest) { AtterraTest(Dt); }
	AEyeWingShip::UpdateAll(this);
	SyncDocks();
	SyncPad(Dt);
	AEyeVoxelWorld* GW = AEyeVoxelWorld::Get(this);
	static const bool bCosTest = FParse::Param(FCommandLine::Get(), TEXT("EyeCostruzioniTest"));
	if (bCosTest) { CostruzioniTest(Dt); }
	// (Claude di Simo) prova -EyeBaseHPTest: un botto vicino a ogni torretta, poi la riparazione
	static const bool bHPTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBaseHPTest"));
	if (bHPTest && GW)
	{
		static float HT = 0.f; static int32 HS = 0;
		HT += Dt;
		if (HS == 0 && HT > 18.f)
		{
			HS = 1;
			int32 N = 0;
			for (const FEyeBaseObject& O : Objects) { if (O.Type == B_Turret || O.Type == B_HeavyTurret) { ++N; GW->Detonate(O.Pos + FVector(80.f, 0.f, 100.f), 400.f, 260.f, nullptr); } }
			UE_LOG(LogTemp, Display, TEXT("EyeBaseHPTest: botti vicino a %d torrette"), N);
		}
		if (HS == 1 && HT > 20.f)
		{
			HS = 2;
			int32 Br = 0, Tot = 0;
			for (FEyeBaseObject& O : Objects) { if (O.Type == B_Turret || O.Type == B_HeavyTurret) { ++Tot; Br += O.bBroken ? 1 : 0; UE_LOG(LogTemp, Display, TEXT("EyeBaseHPTest: torretta vita %.0f"), O.HP); } }
			UE_LOG(LogTemp, Display, TEXT("EyeBaseHPTest: torrette rotte %d di %d"), Br, Tot);
			for (FEyeBaseObject& O : Objects) { if (O.bBroken) { RepairObject(O); } }
			Br = 0;
			for (const FEyeBaseObject& O : Objects) { Br += O.bBroken ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeBaseHPTest: dopo la riparazione rotte %d"), Br);
			FPlatformMisc::RequestExit(false);
		}
	}
	// (Claude di Simo) prova -EyeBaseShotTest: pallottole nemiche contro una torretta finche' si rompe (poi resta rotta: -EyeBaseShotCheck)
	static const bool bShotTest = FParse::Param(FCommandLine::Get(), TEXT("EyeBaseShotTest"));
	static const bool bShotCheck = FParse::Param(FCommandLine::Get(), TEXT("EyeBaseShotCheck"));
	if ((bShotTest || bShotCheck) && GW)
	{
		static float ST = 0.f; static int32 SS = 0;
		ST += Dt;
		if (bShotTest && SS == 0 && ST > 22.f)
		{
			SS = 1;
			for (FEyeBaseObject& O : Objects)
			{
				if (O.Type != B_Turret) { continue; }
				int32 Shots = 0; FVector H;
				const FVector To = O.Pos + FVector(0.f, 0.f, 100.f), From = To + FVector(1500.f, 300.f, 40.f);
				while (!O.bBroken && Shots < 200) { ShotObjects(From, To + (To - From).GetSafeNormal() * 200.f, 12.f, H); ++Shots; }
				UE_LOG(LogTemp, Display, TEXT("EyeBaseShotTest: torretta rotta %d dopo %d pallottole"), O.bBroken ? 1 : 0, Shots);
				break;
			}
		}
		if (SS < 2 && ST > (bShotTest ? 24.f : 26.f))
		{
			SS = 2;
			int32 Br = 0; for (const FEyeBaseObject& O : Objects) { Br += O.bBroken ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeBaseShotTest: pezzi rotti ora %d"), Br);
			FPlatformMisc::RequestExit(false);
		}
	}
	if (BrokenLoadTimer > 0.f && Objects.Num() > 0 && (BrokenLoadTimer -= Dt) <= 0.f) { LoadBrokenObjects(); }   // (Claude di Simo) i pezzi rotti della partita prima
	for (FEyeBaseObject& O : Objects)
	{
		// la gravita': senza nulla sotto, l'oggetto cade fino al primo appoggio (il cantiere e i blocchi
		// costruiti sono voxel: quelli crollano col mondo)
		if (GW && O.Root && O.Type != B_Shipyard && O.Type != B_ConcreteBlock && O.Type != B_SteelPlate && !(bFlying || bLaunching))
		{
			O.FallCheck -= Dt;
			if (O.FallVel > 0.f || O.FallCheck <= 0.f)
			{
				O.FallCheck = 0.3f;
				const FVector Below = O.Pos - FVector(0, 0, 8.f);
				bool bSupported = false;
				for (const FVector& Off : { FVector::ZeroVector, FVector(20, 0, 0), FVector(-20, 0, 0), FVector(0, 20, 0), FVector(0, -20, 0) })
				{
					bSupported |= GW->IsSolid(AEyeVoxelWorld::ToVoxel(Below + Off));
				}
				if (!bSupported && GW->IsGeneratedAt(O.Pos))
				{
					O.FallVel = FMath::Min(O.FallVel + 1500.f * Dt, 3000.f);
					FVector NewPos = O.Pos - FVector(0, 0, O.FallVel * Dt);
					// si ferma sul primo blocco
					const FIntVector V = AEyeVoxelWorld::ToVoxel(NewPos - FVector(0, 0, 1.f));
					if (GW->IsSolid(V))
					{
						NewPos.Z = (V.Z + 1) * VoxelSize;
						if (O.FallVel > 600.f)
						{
							if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("impact_metal"), NewPos, FMath::Min(1.f, O.FallVel / 2000.f), 0.7f, 3000.f); }
							if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(NewPos + FVector(0, 0, 20), 3, 40.f, FLinearColor(0.3f, 0.28f, 0.25f), 1.5f, 40.f); }
						}
						O.FallVel = 0.f;
					}
					O.Root->SetWorldLocation(O.Root->GetComponentLocation() + (NewPos - O.Pos));
					O.Pos = NewPos;
				}
				else
				{
					O.FallVel = 0.f;
				}
			}
		}
		// (Claude di Simo) rotto: non funziona, fuma
		if (O.bBroken)
		{
			O.Timer -= Dt;
			if (O.Timer <= 0.f) { O.Timer = 0.6f; if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(O.Pos + FVector(0, 0, 80), 2, 20.f, FLinearColor(0.1f, 0.1f, 0.1f), 2.f, 120.f); } }
			continue;
		}
		switch (O.Type)
		{
		case B_Campfire:
			if (O.Light) { O.Light->SetIntensity(13000.f + FMath::PerlinNoise1D(Time * 6.f + O.Pos.X) * 7000.f); }
			for (int32 i = 0; i < O.Flames.Num(); ++i)
			{
				const float F = 0.7f + 0.4f * FMath::Abs(FMath::Sin(Time * (5.f + i) + i * 1.7f));
				O.Flames[i]->SetRelativeScale3D(FVector(0.2f * F, 0.2f * F, 0.45f * F + 0.1f));
				O.Flames[i]->SetRelativeRotation(FRotator(0.f, Time * 90.f * (i % 2 ? 1.f : -1.f) + i * 45.f, 0.f));
			}
			O.Timer -= Dt;
			if (O.Timer <= 0.f)
			{
				O.Timer = 0.5f;
				// un filo di fumo fine, ma solo all'aperto (sotto un tetto, nel bunker, passerebbe attraverso il soffitto)
				AEyeVoxelWorld* VW = AEyeVoxelWorld::Get(this);
				const bool bOpenSky = VW && VW->LineOfSight(O.Pos + FVector(0, 0, 90), O.Pos + FVector(0, 0, 900));
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(this); FX && bOpenSky) { FX->Smoke(O.Pos + FVector(0, 0, 70), 2, 4.f, FLinearColor(0.16f, 0.15f, 0.14f), 1.8f, 130.f); }
			}
			break;
		case B_Turret:
		case B_HeavyTurret:
			if (O.Root && O.LookFac != GetShipFaction())
			{
				// hai cambiato fazione: la torretta si veste come te
				TArray<USceneComponent*> Old;
				O.Root->GetChildrenComponents(true, Old);
				for (USceneComponent* C : Old) { if (C) { C->DestroyComponent(); } }
				O.Root->DestroyComponent();
				O.Head = nullptr;
				BuildVisual(O);
			}
			UpdateTurret(O, Dt);
			break;
		case B_Wire:
			UpdateWire(O, Dt);
			break;
		case B_Searchlight:
			UpdateSearchlight(O, Dt);
			break;
		case B_Shipyard:
			if (O.Light) { O.Light->SetIntensity(60000.f + (ShipStage >= ShipStages ? FMath::Sin(Time * 3.f) * 40000.f : 0.f)); }
			break;
		default:
			break;
		}
	}
	if (WreckTimer > 0.f)
	{
		WreckTimer -= Dt;
		if (WreckTimer <= 0.f)
		{
			WreckTimer = -1.f;
			WreckAftermath();
		}
	}
	UpdateShipWork(Dt);
	// i danni alla nave (esplosioni, picconate): li conta ogni tanto, se sei vicino
	DamageTimer -= Dt;
	if (DamageTimer <= 0.f && Shipyard != INDEX_NONE && ShipStage > 0 && !bShipWork && !bLaunching)
	{
		DamageTimer = 2.f;
		const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
		if (P && FVector::Dist(P->GetActorLocation(), Objects[Shipyard].Pos) < 9000.f)
		{
			const int32 Was = ShipDamage;
			ShipDamage = FindShipDamage(nullptr);
			// IL RAGNO RIPARA A OGNI COLPO: a terra parte da solo appena vede un buco
			if (ShipDamage > 0 && !bShipWork && !bFlying && !bEditing && ShipStage >= ShipStages)
			{
				StartShipWork(-1);
			}
			else if (ShipDamage > 20 && Was == 0)
			{
				if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Hanno colpito la nave. Al terminale, F: la riparo io.")); }
			}
		}
	}

	UpdateEditor(Dt);
	UpdateLaunch(Dt);
	// dopo il volo: i modelli seguono la nave senza restare indietro di un fotogramma (Astra)
	UpdateMountModels(Dt);   // (Claude di Simo) i modelli veri di cannoni, laser e propulsori
	UpdateShipLook(Dt);      // (Claude di Manu) i modelli della nave compatta (occhio, ali, anelli, zampe, navetta)
	UpdateCockpit(Dt);
	if (!bFlying)
	{
		// posata: l'energia si ricarica piano col sole del giorno
		SailLight = AEyeTerraSpace::StarLight(this);
		Energy = FMath::Min(100.f, Energy + Dt * (0.1f + 0.4f * SailLight));
		FovKick = FMath::FInterpTo(FovKick, 0.f, Dt, 3.f);
	}
}

void AEyeTerraBase::OrbitShift(const FVector& Pivot, const FVector& NewPivot, const FQuat& Rot)
{
	// SPAZIO LIBERO: dal punto della sfera al suo posto nel mondo a blocchi; chi e' a bordo viene con lei
	if (!bFlying) { return; }
	const FVector OldOffset = ShipOffset;
	const FQuat OldQuat = ShipQuat;
	const float OldYaw = ShipYaw;
	const FVector C = GetShipCenter();
	const FVector NewC = NewPivot + Rot.RotateVector(C - Pivot);
	const FVector Fw = GetShipForward();
	ShipOffset += NewC - C;
	ShipVel = Rot.RotateVector(ShipVel);
	const float DYaw = FMath::FindDeltaAngleDegrees(Fw.Rotation().Yaw, Rot.RotateVector(Fw).Rotation().Yaw);
	ShipYaw += DYaw;
	HelmYaw += DYaw;
	MakeShipQuat();
	CarryAboard(OldOffset, OldQuat, OldYaw);
	if (AEyeSurvivor* P = GetPilot())
	{
		if (bHelmMouse) { P->SetView(HelmYaw, HelmPitch); }   // la vista del pilota e' la prua
		P->Teleport(NewPivot + Rot.RotateVector(P->GetActorLocation() - Pivot));
	}
}

void AEyeTerraBase::SpaceImpact(const FVector& Normal, float Push)
{
	// rimbalza: la parte di velocita' contro il sasso si gira e si smorza, poi una spinta via
	const float Into = FVector::DotProduct(ShipVel, Normal);
	if (Into < 0.f) { ShipVel -= Normal * Into * 1.5f; }
	ShipVel += Normal * Push;
	FlySpeed = 0.f;
	bHyper = false;
}

float AEyeTerraBase::GetShipRadius() const
{
	return FMath::Max3(ShipMax.X - ShipMin.X, ShipMax.Y - ShipMin.Y, ShipMax.Z - ShipMin.Z) * VoxelSize * 0.45f;
}

// (Claude di Simo) LO SCUDO della nave-casa: prende il colpo al posto dello scafo, con un lampo azzurro
bool AEyeTerraBase::ShieldTakes(float Amount, const FVector& At)
{
	ShieldDelay = 4.f;
	if (ShipShield <= 0.f)
	{
		return false;
	}
	const bool bWasUp = ShipShield > 0.f;
	ShipShield = FMath::Max(0.f, ShipShield - Amount * 1.5f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Flash(At, FLinearColor(0.3f, 0.7f, 1.f), 14.f, 2600.f, 0.25f);
		FX->Sparks(At, (At - GetShipCenter()).GetSafeNormal(), 18, FLinearColor(0.4f, 0.8f, 1.f), 1200.f);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("explosion_near"), At, 0.5f, 1.5f, 9000.f); }
	if (bWasUp && ShipShield <= 0.f)
	{
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(this)) { Bot->Say(TEXT("Scudo giu'! Ora i colpi bucano lo scafo.")); }
	}
	return true;
}

// ----------------------------------------------------------------------
// (Claude di Simo) LA VITA INVISIBILE DEI PEZZI DELLA BASE
// Torrette, mitragliere, fari, cancelli, filo spinato e fuoco: le esplosioni vicine consumano la loro vita; a zero saltano
// (botto, fumo) e smettono di funzionare finche' non li ripari (F, 3 rottami). Il cantiere no. Letto e cassa rotti
// si ribaltano, ma non perdi ne' le tue cose ne' il posto dove ti svegli.
// ----------------------------------------------------------------------
float AEyeTerraBase::ObjectMaxHP(uint8 Type)
{
	switch (Type)
	{
	case B_Turret: return 300.f;
	case B_HeavyTurret: return 500.f;
	case B_Searchlight: return 160.f;
	case B_Gate: return 450.f;
	case B_Wire: return 120.f;
	case B_Campfire: return 80.f;
	case B_Chest: return 260.f;   // rotti si riparano: quello che c'e' dentro resta
	case B_Bed: return 200.f;
	default: return -1.f;
	}
}

void AEyeTerraBase::BlastObjects(const FVector& Center, float Radius, float Damage)
{
	if (bFlying || bLaunching) { return; }
	for (FEyeBaseObject& O : Objects)
	{
		const float Max = ObjectMaxHP(O.Type);
		if (Max <= 0.f || O.bBroken || !O.Root) { continue; }
		const float D = FVector::Dist(O.Pos + FVector(0, 0, 60.f), Center);
		const float Reach = Radius + 150.f;
		if (D > Reach) { continue; }
		if (O.HP < 0.f) { O.HP = Max; }
		O.HP -= Damage * FMath::Lerp(1.f, 0.3f, D / Reach) * 1.5f;
		if (O.HP <= 0.f) { BreakObject(O); SaveBrokenObjects(); }
	}
}

void AEyeTerraBase::BreakObject(FEyeBaseObject& O)
{
	O.bBroken = true;
	O.HP = 0.f;
	O.Target = nullptr;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(O.Pos + FVector(0, 0, 80.f), 160.f);
		FX->Smoke(O.Pos + FVector(0, 0, 60.f), 8, 80.f, FLinearColor(0.12f, 0.11f, 0.1f), 4.f, 160.f);
	}
	if (UEyeSfx* S = UEyeSfx::Get(this)) { S->Play(TEXT("metal_break"), O.Pos, 1.f, 0.8f, 6000.f); }
	switch (O.Type)
	{
	case B_Turret:
	case B_HeavyTurret:
		if (O.Head) { O.Head->SetRelativeRotation(FRotator(-35.f, O.Head->GetRelativeRotation().Yaw, 12.f)); }   // la canna giu', storta
		break;
	case B_Searchlight:
		if (O.Spot) { O.Spot->SetIntensity(0.f); }
		if (O.Lens) { O.Lens->SetCustomPrimitiveDataVector4(0, FVector4(0.2f, 0.2f, 0.2f, 0.f)); }
		break;
	case B_Gate:
		if (!O.bOpen) { SetGate(O, true); }   // il cancello sfondato resta aperto
		break;
	case B_Chest:
	case B_Bed:
		if (O.Root) { O.Root->SetWorldRotation(FRotator(6.f, O.Yaw, 14.f)); }   // sfondato, storto
		break;
	case B_Campfire:
		if (O.Light) { O.Light->SetIntensity(0.f); }
		for (UStaticMeshComponent* F : O.Flames) { if (F) { F->SetVisibility(false); } }
		break;
	default:
		break;
	}
	UE_LOG(LogTemp, Display, TEXT("EyeBaseHP: rotto il pezzo %d a %s"), O.Type, *O.Pos.ToString());
}

// (Claude di Simo) SOLIDI: una scatola girata come il pezzo (il fuoco e il filo spinato no: ci si passa, e si paga)
bool AEyeTerraBase::PushObjects(FVector& Center, float Radius) const
{
	if (bFlying || bLaunching) { return false; }
	bool bAny = false;
	for (const FEyeBaseObject& O : Objects)
	{
		FVector H = FVector::ZeroVector, Off = FVector::ZeroVector;   // mezze misure e spostamento
		switch (O.Type)
		{
		case B_Turret: H = FVector(30, 30, 72); break;
		case B_HeavyTurret: H = FVector(76, 76, 68); break;
		case B_Chest: H = FVector(52, 32, 30); break;
		case B_Bed: H = FVector(104, 49, 26); break;
		case B_Searchlight: H = FVector(26, 26, 98); break;
		case B_Shipyard: H = FVector(30, 45, 62); Off = FVector(-(PadX * 0.5f + 1.5f) * VoxelSize, 0.f, 0.f); break;
		default: continue;
		}
		if (FVector::DistSquared2D(O.Pos, Center) > FMath::Square(H.Size2D() + Radius + Off.Size2D())) { continue; }
		const FTransform T(FRotator(0.f, O.Yaw, 0.f), O.Pos);
		FVector L = T.InverseTransformPosition(Center) - Off - FVector(0.f, 0.f, H.Z);
		const FVector Q(FMath::Clamp(L.X, -H.X, H.X), FMath::Clamp(L.Y, -H.Y, H.Y), FMath::Clamp(L.Z, -H.Z, H.Z));
		const FVector D = L - Q;
		const float Len = D.Size();
		if (Len >= Radius) { continue; }
		if (Len > 0.01f) { L = Q + D * (Radius / Len); }
		else
		{
			// il centro e' dentro: esce dal lato piu' vicino (mai da sotto)
			const float X = H.X - FMath::Abs(L.X), Y = H.Y - FMath::Abs(L.Y), Z = H.Z - L.Z;
			if (Z <= X && Z <= Y) { L.Z = H.Z + Radius; }
			else if (X < Y) { L.X = (L.X < 0.f ? -1.f : 1.f) * (H.X + Radius); }
			else { L.Y = (L.Y < 0.f ? -1.f : 1.f) * (H.Y + Radius); }
		}
		Center = T.TransformPosition(L + Off + FVector(0.f, 0.f, H.Z));
		bAny = true;
	}
	return bAny;
}

void AEyeTerraBase::RepairObject(FEyeBaseObject& O)
{
	O.bBroken = false;
	O.HP = ObjectMaxHP(O.Type);
	O.Timer = 0.f;
	if ((O.Type == B_Chest || O.Type == B_Bed) && O.Root) { O.Root->SetWorldRotation(FRotator(0.f, O.Yaw, 0.f)); }
	if (O.Type == B_Campfire) { for (UStaticMeshComponent* F : O.Flames) { if (F) { F->SetVisibility(true); } } }
	if ((O.Type == B_Turret || O.Type == B_HeavyTurret) && O.Head) { O.Head->SetRelativeRotation(FRotator::ZeroRotator); }
	SaveBrokenObjects();
}

// (Claude di Simo) LE PALLOTTOLE NEMICHE rovinano i pezzi della base: un cilindro attorno a ogni pezzo (largo 1 m, alto 2 m)
bool AEyeTerraBase::ShotObjects(const FVector& A, const FVector& B, float Damage, FVector& OutHit)
{
	if (bFlying || bLaunching || Damage <= 0.f) { return false; }
	float Best = 2.f;
	FEyeBaseObject* Hit = nullptr;
	for (FEyeBaseObject& O : Objects)
	{
		const float Max = ObjectMaxHP(O.Type);
		if (Max <= 0.f || O.bBroken || !O.Root) { continue; }
		const FVector C = O.Pos + FVector(0.f, 0.f, 100.f);
		const FVector P = FMath::ClosestPointOnSegment(C, A, B);
		if (FVector::Dist2D(P, C) > 70.f || FMath::Abs(P.Z - C.Z) > 110.f) { continue; }
		const float T = (B - A).SizeSquared() > 1.f ? FVector::DotProduct(P - A, B - A) / (B - A).SizeSquared() : 0.f;
		if (T < Best) { Best = T; Hit = &O; OutHit = P; }
	}
	if (!Hit) { return false; }
	if (Hit->HP < 0.f) { Hit->HP = ObjectMaxHP(Hit->Type); }
	Hit->HP -= Damage;
	if (Hit->HP <= 0.f) { BreakObject(*Hit); SaveBrokenObjects(); }
	return true;
}

namespace
{
	FString BrokenPath() { return FPaths::ProjectSavedDir() / TEXT("EyeBaseRotti.sav"); }
	bool BrokenSaveOn(const UObject* Ctx)
	{
		const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
		return W && W->GetNetMode() != NM_Client && !FParse::Param(FCommandLine::Get(), TEXT("EyeCostruzioniTest")) && !FParse::Param(FCommandLine::Get(), TEXT("EyeBaseHPTest"));
	}
}

void AEyeTerraBase::SaveBrokenObjects() const
{
	if (!BrokenSaveOn(this) || BrokenLoadTimer > 0.f) { return; }   // prima del caricamento non si scrive (si perderebbe il file)
	FString S;
	for (const FEyeBaseObject& O : Objects)
	{
		if (O.bBroken) { S += FString::Printf(TEXT("%d %d %d %d\n"), (int32)O.Type, FMath::RoundToInt(O.Pos.X), FMath::RoundToInt(O.Pos.Y), FMath::RoundToInt(O.Pos.Z)); }
	}
	FFileHelper::SaveStringToFile(S, *BrokenPath());
}

void AEyeTerraBase::LoadBrokenObjects()
{
	if (!BrokenSaveOn(this)) { return; }
	FString S;
	if (!FFileHelper::LoadFileToString(S, *BrokenPath())) { return; }
	TArray<FString> Lines;
	S.ParseIntoArrayLines(Lines);
	int32 N = 0;
	for (const FString& Ln : Lines)
	{
		TArray<FString> P;
		Ln.ParseIntoArrayWS(P);
		if (P.Num() < 4) { continue; }
		const uint8 T = (uint8)FCString::Atoi(*P[0]);
		const FVector At(FCString::Atof(*P[1]), FCString::Atof(*P[2]), FCString::Atof(*P[3]));
		for (FEyeBaseObject& O : Objects)
		{
			if (O.Type == T && !O.bBroken && FVector::Dist(O.Pos, At) < 120.f) { BreakObject(O); ++N; break; }
		}
	}
	UE_LOG(LogTemp, Display, TEXT("EyeBaseHP: %d pezzi della base ancora rotti dalla partita prima"), N);
}

// ======================================================================
// Organismi di fazione, con lo stesso sistema di coordinate degli slot salvati.
int32 AEyeTerraBase::GetShipFaction() const
{
	if (!IsMine()) { return FMath::Clamp(NetFac, 0, 2); }
	if (ShipFac >= 0) { return FMath::Clamp(ShipFac, 0, 2); }
	if (const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (const AEyeSurvivor* Me = Cast<AEyeSurvivor>(PC->GetPawn())) { return FMath::Clamp((int32)Me->GetFaction(), 0, 2); }
	}
	return 0;
}

uint8 AEyeTerraBase::ShipTint(uint8 T, int32 Fac)
{
	switch (Fac)
	{
	case 0:
		if (T == Plank) { return Scorched; }
		if (T == Bark) { return FleshRed; }
		if (T == HaloGold) { return NeonRed; }
		if (T == Lamp) { return Ember; }
		if (T == Hull) { return FleshDark; }
		return T;
	case 1:
		if (T == Plank) { return Marble; }
		if (T == Bark) { return MarbleOld; }
		if (T == Hull) { return TileWhite; }
		return T;
	default:
		if (T == Plank) { return Chitin; }
		if (T == Bark) { return BoneRib; }
		if (T == Hull) { return Chitin; }
		if (T == HaloGold) { return NeonGreen; }
		if (T == Lamp) { return EggGlow; }
		return T;
	}
}

void AEyeTerraBase::ShipRigBlocks(TArray<FEyeShipVox>& Out, int32 Fac) const
{
	// (Claude di Manu) L'ESTERNO A CUBETTI della nave compatta, uno per fazione (disegni "navi occhio/angelo/fnord").
	// Coordinate fisiche continue (x 0 poppa .. 49 prua, il tratto tolto non c'e'); solo qui si torna a quelle del progetto.
	// Sono celle vere: la rete, i colpi e l'editor le vedono. I pezzi grandi e lisci (l'occhio, le ali, gli anelli, gli occhi
	// a faccette, le zampe, i motori) sono modelli fatti in Blender (Tools/navi_blender.py) attaccati da Terra/EyeShipLook.cpp.
	TMap<FIntVector, uint8> Tissue;
	const uint8 Skin = Fac == 0 ? Scorched : (Fac == 1 ? Marble : Chitin);
	const uint8 Rib = Fac == 0 ? FleshRed : (Fac == 1 ? HaloGold : BoneRib);
	const uint8 Light = Fac == 0 ? NeonRed : (Fac == 1 ? Lamp : EggGlow);
	auto Cell = [&](int32 X, int32 Y, int32 Z, uint8 T)
	{
		if (X < -9 || X > 56 || Y < -8 || Y > 27 || Z < 0 || Z > 30) { return; }
		if (X>=13 && X<=22 && (Y<=0 || Y>=19) && Z<=8) { return; } // i portelloni restano liberi
		if (X>=39 && Y>=6 && Y<=13 && Z>=3 && Z<=10) { return; } // cono visivo della plancia
		Tissue.Add(FIntVector(X>=25 ? X+10 : X,Y,Z),T);
	};
	auto Orb = [&](FVector P, FVector Radii, uint8 T)
	{
		const FIntVector C(FMath::RoundToInt(P.X),FMath::RoundToInt(P.Y),FMath::RoundToInt(P.Z));
		const int32 N = FMath::CeilToInt(Radii.GetMax());
		for (int32 i=-N;i<=N;++i) for (int32 j=-N;j<=N;++j) for (int32 k=-N;k<=N;++k)
		{
			const FIntVector V=C+FIntVector(i,j,k);
			if (((FVector(V)-P)/Radii).SizeSquared()<=1.001) { Cell(V.X,V.Y,V.Z,T); }
		}
	};
	auto Strand = [&](FVector A, FVector Control, FVector B, float Wide, float Tip, uint8 T)
	{
		const int32 N=FMath::Max(1,FMath::CeilToInt(2.2*(FVector::Dist(A,Control)+FVector::Dist(Control,B))));
		for (int32 i=0;i<=N;++i)
		{
			const float U=float(i)/N;
			const FVector P=FMath::Lerp(FMath::Lerp(A,Control,U),FMath::Lerp(Control,B,U),U);
			Orb(P,FVector(FMath::Lerp(Wide,Tip,U)),T);
		}
	};
	// le prese dei motori a poppa (i motori veri sono i modelli): due anelli col canale di luce
	for (int32 Sign : {-1,1})
	{
		const int32 Cy = Sign<0 ? 5 : 14;
		for (int32 X=-2; X<=0; ++X)
		for (int32 j=-3;j<=3;++j) for (int32 k=-3;k<=3;++k)
		{
			const float R=FMath::Sqrt(float(j*j+k*k));
			if (R>3.2f) { continue; }
			Cell(X,Cy+j,6+k,R<1.6f ? Light : (X==-2 ? Rib : Skin));
		}
	}
	if (Fac==0)
	{
		// LO SQUALO DEI SEGUACI. La pinna dorsale alta e storta all'indietro, col bordo di carne e la punta accesa.
		for (int32 X=12; X<=34; ++X)
		{
			const float U=(X-12)/22.f;
			const int32 H=FMath::RoundToInt(10.f*FMath::Sin(PI*FMath::Pow(U,0.7f))*(1.f-0.35f*U));
			for (int32 Z=13; Z<=13+H; ++Z)
			{
				const bool bEdge = Z==13+H || X==34;
				for (int32 Y : {9,10}) { Cell(X-(Z-13)/2,Y,Z,bEdge ? Rib : ((X+Z)%5==0 ? FleshDark : Skin)); }
			}
		}
		Orb(FVector(18,9.5,23),FVector(1.2f),Light);
		// le BRANCHIE dietro l'occhio: cinque fessure di carne che brillano, per fianco
		for (int32 Sign : {-1,1})
		{
			const int32 Y = Sign<0 ? -1 : 20;
			for (int32 J=0;J<5;++J)
			{
				const int32 X=36-J*2;
				for (int32 Z=3; Z<=8; ++Z) { Cell(X,Y,Z,(Z==3 || Z==8) ? Rib : (Z%2 ? Light : FleshRed)); }
				Cell(X+1,Y,5,FleshDark); Cell(X+1,Y,6,FleshDark);
			}
			// gli OCCHI di guardia lungo i fianchi
			for (int32 X : {8,26})
			{
				const FVector C(X,Sign<0 ? -0.6f : 19.6f,9);
				Orb(C,FVector(1.5f,0.8f,1.5f),FleshDark);
				Orb(C+FVector(0,Sign*0.7f,0),FVector(0.9f,0.5f,0.9f),Light);
				Cell(FMath::RoundToInt(C.X),Sign<0 ? -2 : 21,9,Pupil);
			}
			// le placche corazzate sopra i fianchi, a squame
			for (int32 X=2; X<=36; X+=4)
			{
				Strand(FVector(X,Sign<0 ? 1 : 18,11),FVector(X-1,Sign<0 ? -0.5f : 19.5f,10),FVector(X-2,Sign<0 ? -0.6f : 19.6f,8),0.8f,0.6f,(X/4)%2 ? FleshDark : Skin);
			}
			// la pinna pettorale bassa (sotto le ali)
			Strand(FVector(30,Sign<0 ? 0 : 19,3),FVector(26,Sign<0 ? -4 : 23,2),FVector(20,Sign<0 ? -6 : 25,1),1.3f,0.6f,Skin);
		}
		// la coda: due lame verticali sopra e sotto i motori
		Strand(FVector(4,9.5,13),FVector(-2,9.5,17),FVector(-7,9.5,22),1.4f,0.7f,Skin);
		Orb(FVector(-7,9.5,22),FVector(0.9f),Light);
	}
	else if (Fac==1)
	{
		// L'ANGELO DEI FEDELI. Cresta d'oro sul dorso a piume, cornici d'oro sui fianchi, due guglie a poppa.
		for (int32 X=4; X<=36; X+=3)
		{
			const float H=3.f+2.5f*FMath::Sin((X-4)/32.f*PI);
			Strand(FVector(X,9.5,13),FVector(X-1.5f,9.5,13+H*0.6f),FVector(X-3,9.5,13+H),0.9f,0.55f,(X/3)%2 ? HaloGold : Marble);
		}
		for (int32 Sign : {-1,1})
		{
			const float Y = Sign<0 ? -0.5f : 19.5f;
			for (int32 X=1; X<=38; ++X) { if (X<13 || X>22) { Cell(X,FMath::RoundToInt(Y),10,(X%4==0) ? Lamp : HaloGold); } }
			Strand(FVector(1,Sign<0 ? 3 : 16,12),FVector(-1,Sign<0 ? 3 : 16,18),FVector(-3,Sign<0 ? 3 : 16,24),1.1f,0.5f,HaloGold);
			Orb(FVector(-3,Sign<0 ? 3 : 16,24),FVector(1.1f),Lamp);
			// le sei rune accese sotto la cornice
			for (int32 X : {4,9,26,31,35,38}) { Cell(X,Sign<0 ? -1 : 20,7,Lamp); }
		}
		// l'aureola sopra la plancia
		for (int32 i=0;i<40;++i)
		{
			const float A=2.f*PI*i/40.f;
			Cell(FMath::RoundToInt(38+0.f),FMath::RoundToInt(9.5f+5.5f*FMath::Cos(A)),FMath::RoundToInt(17+2.2f*FMath::Sin(A)),i%5==0 ? Lamp : HaloGold);
		}
		for (int32 Z=13; Z<=15; ++Z) { Cell(38,9,Z,HaloGold); Cell(38,10,Z,HaloGold); }
	}
	else
	{
		// LA MOSCA DEI FNORD. Corazza a piastre sul dorso, l'addome a segmenti dietro, le antenne e le mandibole a prua.
		for (int32 X=2; X<=38; X+=4)
		{
			for (int32 Y=3; Y<=16; ++Y)
			{
				const int32 D=FMath::Min(Y-3,16-Y);
				const int32 Z=14+FMath::Min(2,D/2);
				Cell(X,Y,Z,(Y==3 || Y==16) ? BoneRib : Chitin);
				Cell(X+1,Y,Z,(Y==9 || Y==10) ? Light : Chitin);
				if (D>=2) { Cell(X+2,Y,Z-1,Chitin); }
			}
		}
		// l'addome a poppa, sopra i motori: tre anelli gonfi con le strisce che brillano
		for (int32 J=0;J<3;++J)
		{
			const float X=-1.f-J*2.6f;
			Orb(FVector(X,9.5f,12),FVector(1.6f,6.f-J*1.3f,4.5f-J*0.9f),Chitin);
			for (int32 Y=5+J; Y<=14-J; Y+=2) { Cell(FMath::RoundToInt(X)-1,Y,16-J,Light); }
		}
		Orb(FVector(-9,9.5f,12),FVector(1.4f,2.f,1.8f),BoneRib);
		// le antenne e le mandibole
		for (int32 Sign : {-1,1})
		{
			const float Y = Sign<0 ? 7.f : 12.f;
			Strand(FVector(44,Y,11),FVector(50,Y+Sign*3.f,17),FVector(55,Y+Sign*6.f,19),0.7f,0.5f,BoneRib);
			Orb(FVector(55,Y+Sign*6.f,19),FVector(0.8f),Light);
			Strand(FVector(47,Sign<0 ? 6.f : 13.f,2),FVector(52,Sign<0 ? 5.f : 14.f,1),FVector(55,Sign<0 ? 8.f : 11.f,1),1.1f,0.6f,BoneRib);
			// le sacche verdi lungo i fianchi
			for (int32 X : {6,28,34}) { Orb(FVector(X,Sign<0 ? -0.6f : 19.6f,9),FVector(1.4f,0.8f,1.2f),Light); }
		}
	}
	for (const auto& Entry : Tissue) { Out.Add({Entry.Key,Entry.Value}); }
}

// (Claude di Simo) la prova -EyeNaveFoto (con -EyeFaction=N): la nave-casa da fianco, da prua, poi il compagno da vicino
void AEyeTerraBase::NaveFotoTest()
{
	// Prova isolata dei tre progetti. Nessuna cella viene scritta nel mondo o negli slot.
	static const bool bOrganic = FParse::Param(FCommandLine::Get(),TEXT("EyeOrganics"));
	if (bOrganic)
	{
		auto* World = AEyeVoxelWorld::Get(this);
		auto* Controller = GetWorld()->GetFirstPlayerController();
		if (!Controller || !Controller->GetPawn() || !World || Time<9.f) { return; }
		static TWeakObjectPtr<ACameraActor> Camera;
		static TWeakObjectPtr<UEyeMesh> Preview;
		static float Next=0.f;
		static int32 Step=0;
		static FVector Anchor;
		if (!Camera.IsValid())
		{
			Camera=GetWorld()->SpawnActor<ACameraActor>();
			if (!Camera.IsValid()) { return; }
			Camera->GetCameraComponent()->SetFieldOfView(57.f);
			Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
			Anchor=Controller->GetPawn()->GetActorLocation()+FVector(0,0,7500);
			Preview=NewObject<UEyeMesh>(this);
			Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Preview->SetWorldLocation(Anchor);
			Preview->RegisterComponent();
			Preview->SetMaterial(0,EyeAssets::Material(TEXT("M_VoxelShip")));
			Step=0; Next=0.f;
		}
		if (!Preview.IsValid()) { return; }
		Controller->SetViewTarget(Camera.Get());
		if (Time<Next) { return; }
		if (Step>=12) { FPlatformMisc::RequestExit(false); return; }
		const int32 FactionIndex=Step/4;
		const FVector Focus=Anchor+FVector(25,10,14)*VoxelSize;
		if (Step%4==0)
		{
			TMap<FIntVector,uint8> Design, Cells;
			const int32 Before=ShipFac;
			ShipFac=FactionIndex;
			GetDefaultShipBlocks(Design);
			ShipFac=Before;
			FString Dump;
			for (const auto& Entry : Design)
			{
				FIntVector L=Entry.Key;
				if (L.X>=35) { L.X-=10; }
				Cells.Add(L,Entry.Value);
				Dump+=FString::Printf(TEXT("%d %d %d %d\n"),L.X,L.Y,L.Z,int32(Entry.Value));
			}
			FFileHelper::SaveStringToFile(Dump,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Nave%d.txt"),FactionIndex)));
			// Esercita lo stesso distacco del combattimento su ogni singola cella.
			TMap<FIntVector,uint8> Copy=Cells, Debris;
			bool bOK=true;
			for (const auto& Entry : Cells)
			{
				const FIntVector Key=Entry.Key;
				const int32 Count=Copy.Num();
				bOK &= EyeHullDamage::Detach(Copy,Debris,Key,0.99f);
				bOK &= !EyeHullDamage::Detach(Copy,Debris,Key,0.99f);
				bOK &= Copy.Num()==Count-1 && !Copy.Contains(Key) && Debris.FindRef(Key)==Entry.Value;
			}
			bOK &= Copy.IsEmpty() && Debris.Num()==Cells.Num() && Cells.Num()>0;
			FFileHelper::SaveStringToFile(bOK ? TEXT("PASS") : TEXT("FAIL"),*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Danni%d.txt"),FactionIndex)));
			Preview->ClearAllMeshSections();
			World->BuildCellMesh(Cells,FIntVector::ZeroValue,Preview.Get());
		}
		if (Step%2==0)
		{
			const FVector Eye=Focus+(Step%4==0 ? FVector(2400,-3500,1800) : FVector(-2300,-3400,2100));
			Camera->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
			Next=Time+2.2f;
		}
		else
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Organica%d_%d"),FactionIndex,(Step%4)/2),false,false);
			Next=Time+0.5f;
		}
		++Step;
		return;
	}

	CittaFotoTest();
	NavettaTest();
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeNaveFoto"));
	if (!bOn || Shipyard == INDEX_NONE) { return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	if (!Me) { return; }
	static int32 Ph = 0;
	auto LookFrom = [&](const FVector& From, const FVector& At)
	{
		Me->Teleport(From);
		const FRotator R = (At - From).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
	};
	const FVector Mid = ShipLocal(FVector(26.f, 10.f, 12.f));
	const int32 F = GetShipFaction();
	if (Ph == 0 && Time > 45.f) { LookFrom(ShipLocal(FVector(20.f, -62.f, 30.f)), Mid); ++Ph; }
	else if (Ph == 1 && Time > 45.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_fianco"), F), true, false); ++Ph; }
	else if (Ph == 2 && Time > 47.f) { LookFrom(ShipLocal(FVector(95.f, -40.f, 26.f)), ShipLocal(FVector(40.f, 10.f, 14.f))); ++Ph; }
	else if (Ph == 3 && Time > 47.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_prua"), F), true, false); ++Ph; }
	// (Claude di Manu) la nave compatta: da poppa in alto, poi dentro (hangar con la navetta, armeria, plancia)
	else if (Ph == 4 && Time > 49.f) { LookFrom(ShipLocal(FVector(-30.f, 45.f, 28.f)), ShipLocal(FVector(28.f, 10.f, 8.f))); ++Ph; }
	else if (Ph == 5 && Time > 49.3f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_poppa"), F), true, false); ++Ph; }
	else if (Ph == 6 && Time > 51.f) { LookFrom(ShipLocal(FVector(23.f, 2.5f, 2.f)) + FVector(0, 0, 100.f), ShipLocal(FVector(16.f, 12.f, 3.5f))); ++Ph; }
	else if (Ph == 7 && Time > 51.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_hangar"), F), true, false); ++Ph; }
	else if (Ph == 8 && Time > 53.f) { LookFrom(ShipLocal(FVector(42.f, 12.f, 2.f)) + FVector(0, 0, 100.f), ShipLocal(FVector(37.f, 1.5f, 4.5f))); ++Ph; }
	else if (Ph == 9 && Time > 53.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_armeria"), F), true, false); ++Ph; }
	else if (Ph == 10 && Time > 55.f) { LookFrom(ShipLocal(FVector(47.f, 4.f, 2.f)) + FVector(0, 0, 100.f), ShipLocal(FVector(46.f, 1.f, 4.f))); ++Ph; }
	else if (Ph == 11 && Time > 55.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_guardaroba"), F), true, false); ++Ph; }
	else if (Ph == 12 && Time > 57.f)
	{
		// (Claude di Manu) i pezzi sono solidi? (una sfera messa dentro ogni scatola deve uscire) e si rompono? (salta il primo)
		int32 Solid = 0, Boxes = 0;
		for (const FLookPart& P : LookInfo)
		{
			const UPrimitiveComponent* C = LookParts.IsValidIndex(P.Comp) ? LookParts[P.Comp].Get() : nullptr;
			if (!C || P.Shape != 0) { continue; }
			++Boxes;
			FVector X = C->Bounds.Origin;
			if (PushLook(X, 40.f)) { ++Solid; }
		}
		LookFrom(ShipLocal(FVector(20.f, -62.f, 30.f)), Mid);
		if (LookInfo.Num() > 0) { BlastLook(LookParts[LookInfo[0].Comp] ? LookParts[LookInfo[0].Comp]->Bounds.Origin : Mid, 200.f, 100000.f); }
		Me->ShowMessage(FString::Printf(TEXT("PROVA PEZZI: %d SU %d SOLIDI, IL PRIMO SALTA"), Solid, Boxes), 6.f, true);
		++Ph;
	}
	else if (Ph == 13 && Time > 58.2f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_rotto"), F), true, false); ++Ph; }
	// (Claude di Manu) la navetta a cubetti: dall'hangar (foto), poi parte dal portellone (foto da dietro)
	else if (Ph == 14 && Time > 60.f) { LookFrom(ShipLocal(FVector(23.f, 2.5f, 2.f)) + FVector(0, 0, 100.f), ShipLocal(FVector(18.f, 10.f, 4.f))); ++Ph; }
	else if (Ph == 15 && Time > 60.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_navetta"), F), true, false); ++Ph; }
	// (Claude di Manu) dove ci si risveglia a bordo dopo la morte: il posto del pilota visto da dietro
	else if (Ph == 16 && Time > 61.f) { FVector Spot; float SY = 0.f; if (GetRespawnSpot(Spot, SY)) { Me->Teleport(Spot); Me->SetView(SY, 0.f); } ++Ph; }
	else if (Ph == 17 && Time > 63.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_risveglio"), F), true, false); ++Ph; }
	else if (Ph == 18 && Time > 64.f) { Me->Teleport(ShipLocal(FVector(18.f, 2.5f, 2.05f))); AEyeWingShip::LaunchFromHangar(Me); ++Ph; }
	else if (Ph == 19 && Time > 69.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeNave_%d_partenza"), F), true, false); ++Ph; }
	else if (Ph == 20 && Time > 70.f) { FPlatformMisc::RequestExit(false); ++Ph; }
}

// (Claude di Manu) -EyeNavettaTest: dentro l'hangar si cammina contro la navetta da quattro lati, a terra e poi in volo. Non ci si entra.
void AEyeTerraBase::NavettaTest()
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeNavettaTest"));
	if (!bOn || Shipyard == INDEX_NONE) { return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W) { return; }
	static int32 Ph = 0, Bad = 0;
	static float T0 = 0.f;
	static bool bAir = false;
	if (Ph == 0 && Time > 30.f) { Ph = 1; T0 = Time; }
	if (Ph < 1 || Ph > 8) { return; }
	const int32 Side = (Ph - 1) % 4;
	static FVector From[4];
	if (From[0].IsZero())
	{
		// da ogni parte il primo posto libero col pavimento sotto
		const FVector M0 = ShipLocal(FVector(18.f, 10.f, 2.05f)), Hf(30.f, 30.f, 88.f);
		W->SetWalkSolids(&ShuttleSolids);
		for (int32 i = 0; i < 4; ++i)
		{
			From[i] = M0;
			for (float Best = 1.e9f, R = 100.f; R < 600.f; R += 12.f) for (float A = -40.f; A <= 40.f; A += 5.f)
			{
				const float An = FMath::DegreesToRadians(i * 90.f + A);
				const FVector Q = M0 + FVector(FMath::Cos(An), FMath::Sin(An), 0.f) * R;
				if (R < Best && !W->BoxBlocked(Q, Hf) && W->BoxBlocked(Q - FVector(0, 0, 40.f), Hf)) { Best = R + 1.f; From[i] = Q; R = FMath::Max(R, R); }
				if (Best < 1.e8f && R > Best + 60.f) { break; }
			}
		}
		W->SetWalkSolids(nullptr);
	}
	auto Local = [this](const FVector& P) { return IsFlying() ? FlyLocal(P) : P; };
	const FVector Mid = ShipLocal(FVector(18.f, 10.f, 2.f));
	if (Time - T0 < 0.05f || T0 == Time) { Me->Teleport(IsFlying() ? FlyPoint(From[Side]) : From[Side]); }
	const FVector Feet = Me->GetActorLocation(), Aim = IsFlying() ? FlyPoint(Mid) : Mid;
	Me->SetView((Aim - Feet).Rotation().Yaw, -12.f);
	Me->bScripted = true;
	Me->Scripted = FEyeSurvivorInput();
	Me->Scripted.Move = FVector2D(1.f, Time - T0 > 2.f ? 0.4f : 0.f);
	if (Time - T0 > 0.4f)
	{
		// dentro un cubo della navetta? (col corpo un filo piu' stretto)
		W->SetWalkSolids(&ShuttleSolids);
		const FVector L = Local(Feet);
		const bool bIn = W->BoxBlocked(L + FVector(0, 0, 4.f), FVector(24.f, 24.f, 60.f));
		W->SetWalkSolids(nullptr);
		const bool bWall = W->BoxBlocked(L + FVector(0, 0, 4.f), FVector(24.f, 24.f, 60.f));
		if (bIn && !bWall) { ++Bad; }
	}
	if (Time - T0 > 2.6f)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeNavettaTest: %s lato %d: fermo a %.0f cm dal centro, da (%s) a (%s), partenza %s (%d cubi, dentro %d fotogrammi)"), bAir ? TEXT("IN VOLO") : TEXT("A TERRA"), Side, FVector::Dist2D(Local(Feet), Mid), *((From[Side] - Mid) / EyeTerra::VoxelSize).ToCompactString(), *((Local(Feet) - Mid) / EyeTerra::VoxelSize).ToCompactString(),
			W->BoxBlocked(From[Side], FVector(28.f, 28.f, 88.f)) ? TEXT("DENTRO UN MURO") : TEXT("libera"), ShuttleSolids.Num(), Bad);
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Navetta_%d_%d"), bAir ? 1 : 0, Side), false, false);
		++Ph; T0 = Time + 0.3f;
		if (Ph == 5) { bAir = true; T0 = Time + 12.f; DebugLaunch(Me); DebugStandUp(Me); }
		if (Ph == 9) { UE_LOG(LogTemp, Display, TEXT("EyeNavettaTest: %s"), Bad ? TEXT("SBAGLIATO, ci si entra") : TEXT("GIUSTO, e' solida")); FPlatformMisc::RequestExit(false); }
	}
}

// (Claude di Manu) la prova -EyeSottoTest [-EyeFaction=n] (circa 60 s): fogna, galleria, scala e stazione della metro, tombino, foto Sotto<n>_*;
// e si controlla che in ognuno di questi posti si possa stare in piedi (due metri d'aria sopra un pavimento)
void AEyeTerraBase::SottoTest()
{
	using namespace EyeTerra;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W) { return; }
	struct FView { const TCHAR* Name; FVector From, At; };
	static TArray<FView> Views;
	static int32 I = -1;
	static float Next = 14.f;
	static bool bWait = false;
	constexpr float V = VoxelSize;
	if (Time < Next) { return; }
	const FGenerator& G = W->GetGen();
	if (I < 0)
	{
		const FVector P = Me->GetActorLocation() / V;
		const FIntPoint A0(FloorDiv((int32)P.X, FGenerator::LotPitch), FloorDiv((int32)P.Y, FGenerator::LotPitch));
		auto Street = [&](int32 X, int32 Y) { const FColumnSample S = G.Sample(X, Y); return S.CityWeight > 0.5f ? S.CityGround : S.StreetZ; };
		auto Add = [&](const TCHAR* N, float X, float Y, float Z, float X2, float Y2, float Z2) { Views.Add({ N, FVector(X, Y, Z) * V, FVector(X2, Y2, Z2) * V }); };
		bool bSewer = false, bTube = false;
		for (int32 r = 0; r < 60 && !(bSewer && bTube); ++r)
		for (int32 dy = -r; dy <= r; ++dy)
		for (int32 dx = -r; dx <= r; ++dx)
		{
			if (FMath::Max(FMath::Abs(dx), FMath::Abs(dy)) != r || (bSewer && bTube)) { continue; }
			const int32 LX = A0.X + dx, LY = A0.Y + dy, X = LX * FGenerator::LotPitch, Y = LY * FGenerator::LotPitch;
			const bool bWide = FGenerator::StreetW(LX) > FGenerator::StreetWidth;
			if (bWide ? bTube : bSewer) { continue; }
			// due lotti di fila, tutti strade della citta' infinita, col tombino o la scala nel primo
			bool bOk = Mod(Y, bWide ? 192 : 128) == 0;
			for (int32 k = 0; k < 2 && bOk; ++k) { const FSprawlLot L = G.SprawlLot(LX, LY + k); bOk = L.bStreets && !L.bDistrict && L.Collapsed < 0.3f && L.CraterR <= 0.f; }
			if (!bOk) { continue; }
			const int32 Gs = G.UnderZ(true, X, bWide ? 28 : 14, Y + 58);
			if (Gs < 44) { continue; }
			if (bWide)
			{
				bTube = true;
				Add(TEXT("4_galleria"), X + 14 + 9.5f, Y + 58.f, Gs - 28, X + 6.f, Y + 100.f, Gs - 23);
				Add(TEXT("5_binari"), X + 14.5f, Y + 62.f, Gs - 30, X + 14.5f, Y + 110.f, Gs - 24);
				Add(TEXT("6_scala"), X + 14 + 9.5f, Y + 29.f, G.UnderZ(true, X, 28, Y + 29) - 28, X + 14 + 9.5f, Y + 46.f, Gs - 14);
				Add(TEXT("7_uscita"), X + 14 + 9.5f, Y + 70.f, Street(X + 14, Y + 70), X + 14 + 9.5f, Y + 50.f, Gs + 2);
			}
			else
			{
				bSewer = true;
				Add(TEXT("1_fogna"), X + 7 + 3.5f, Y + 48.f, G.UnderZ(true, X, 14, Y + 48) - 11, X + 7, Y + 80.f, Gs - 10);
				Add(TEXT("2_tombino"), X + 7 + 3.5f, Y + 22.f, G.UnderZ(true, X, 14, Y + 22) - 11, X + 7 + 3.f, Y + 38.f, Gs - 6);
			}
		}
		TArray<FPlace> Near;
		G.PlacesNear((int32)P.X, (int32)P.Y, 2600, Near);
		const FPlace* M = nullptr;
		for (const FPlace& Pl : Near) { if (Pl.Type == EPlace::Metro && (!M || (FVector2D(Pl.Center) - FVector2D(P)).Size() < (FVector2D(M->Center) - FVector2D(P)).Size())) { M = &Pl; } }
		if (M)
		{
			const float X = M->Center.X - 7, Y0 = M->Center.Y - 7 + M->Ground - M->Floor, Z = M->Floor;
			Add(TEXT("8_stazione"), X - 22.f, Y0 + 2.5f, Z, X + 20.f, Y0 + 20.f, Z + 5);
			Add(TEXT("9_banchina"), X + 5.f, Y0 + 26.5f, Z, X + 4.f, Y0, Z + 5);
			Add(TEXT("10_ingresso"), X + 4.5f, M->Center.Y - 7 - 14.f, M->Ground, X + 4.5f, M->Center.Y, M->Ground + 3);
		}
		UE_LOG(LogTemp, Display, TEXT("EyeSottoTest: %d viste, fogna %d, metro %d, stazione %d"), Views.Num(), bSewer ? 1 : 0, bTube ? 1 : 0, M ? 1 : 0);
	}
	else if (Views.IsValidIndex(I) && !bWait)
	{
		const FIntVector F = AEyeVoxelWorld::ToVoxel(Views[I].From + FVector(0, 0, 5));
		int32 Free = 0;
		while (Free < 6 && !W->IsSolid(F + FIntVector(0, 0, Free))) { ++Free; }
		const bool bFloor = W->IsSolid(F - FIntVector(0, 0, 1)) || W->IsSolid(F - FIntVector(0, 0, 2));
		UE_LOG(LogTemp, Display, TEXT("EyeSottoTest: %s: aria %d blocchi, pavimento %d -> %s"), Views[I].Name, Free, bFloor ? 1 : 0, Free >= 4 && bFloor ? TEXT("OK") : TEXT("SBAGLIATO"));
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Sotto%d_%s"), Me->GetFaction(), Views[I].Name), true, false);
		bWait = true;   // la foto parte, poi ci si sposta
		Next = Time + 0.4f;
		return;
	}
	bWait = false;
	if (++I >= Views.Num()) { FPlatformMisc::RequestExit(false); Next = 1e9f; return; }
	Me->SetRiding(true);
	Me->Teleport(Views[I].From + FVector(0, 0, 4));
	const FRotator R = (Views[I].At - Views[I].From - FVector(0, 0, 160)).Rotation();
	Me->SetView(R.Yaw, R.Pitch);
	Next = Time + 4.2f;
}

// (Claude di Simo) la prova -EyeCittaFoto: un cratere enorme visto dall'alto, poi la capitale della tua fazione dall'alto
void AEyeTerraBase::CittaFotoTest()
{
	static const bool bSotto = FParse::Param(FCommandLine::Get(), TEXT("EyeSottoTest"));
	if (bSotto) { SottoTest(); return; }
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaFoto"));
	if (!bOn) { return; }
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W) { return; }
	static int32 Ph = 0;
	const float V = EyeTerra::VoxelSize;
	static FVector Start = FVector::ZeroVector;
	static FIntPoint Lot(0, 0);
	if (Start.IsZero() && Time > 40.f) { Start = Me->GetActorLocation(); }
	auto Look = [&](const FVector& From, const FVector& At)
	{
		Me->SetRiding(true);   // niente gravita': resta lassu' mentre il mondo si carica
		Me->Teleport(From);
		const FRotator R = (At - From).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
	};
	if (Ph == 0 && Time > 40.f)
	{
		const FVector P = Me->GetActorLocation() / V;
		const int32 Cell = EyeTerra::FGenerator::BigCraterCell;
		const int32 PX = EyeTerra::FloorDiv((int32)P.X, Cell), PY = EyeTerra::FloorDiv((int32)P.Y, Cell);
		EyeTerra::FGenerator::FBigCrater Best;
		float BestD = 1e9f;
		int32 N = 0;
		for (int32 y = PY - 8; y <= PY + 8; ++y)
		for (int32 x = PX - 8; x <= PX + 8; ++x)
		{
			const EyeTerra::FGenerator::FBigCrater K = W->GetGen().BigCrater(x, y);
			if (K.R <= 0.f) { continue; }
			++N;
			const float D = FVector2f(K.C.X - P.X, K.C.Y - P.Y).Size();
			if (D < BestD) { BestD = D; Best = K; }
		}
		UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: %d crateri enormi qui attorno; il piu' vicino a %.0f m, raggio %.0f m"), N, BestD * V / 100.f, Best.R * V / 100.f);
		if (Best.R > 0.f)
		{
			const FVector C(Best.C.X * V, Best.C.Y * V, Best.Ground * V);
			Look(C + FVector(-Best.R * 1.25f * V, -Best.R * 0.5f * V, Best.R * 0.9f * V), C);
		}
		++Ph;
	}
	else if (Ph == 1 && Time > 52.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeCratere"), true, false); ++Ph; }
	else if (Ph == 2 && Time > 54.f)
	{
		EyeTerra::FCity Cap;
		const FVector P = Me->GetActorLocation() / V;
		const EyeTerra::FGenerator& G = W->GetGen();
		TArray<EyeTerra::FPlace> Bases;
		G.FactionBases(Bases);
		for (const EyeTerra::FPlace& B : Bases)
		{
			if (B.Faction == Me->GetFaction() && B.BaseIndex == 0 && G.FindCity(B.Center.X, B.Center.Y, Cap)) { break; }
		}
		const FVector C(Cap.Center.X * V, Cap.Center.Y * V, Cap.Ground * V);
		UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: la capitale (fazione %d) a %s"), (int32)Cap.Capital, *C.ToString());
		Look(C + FVector(-Cap.Radius * 0.55f * V, -Cap.Radius * 0.55f * V, 170.f * V), C + FVector(0, 0, 40.f * V));
		++Ph;
	}
	else if (Ph == 3 && Time > 66.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeCapitale"), true, false); ++Ph; }
	else if (Ph == 4 && Time > 68.f)
	{
		// (Claude di Simo) GLI INTERNI E IL SOTTOSUOLO: un palazzo (scala e stanze), una fogna, la metro
		const EyeTerra::FGenerator& G = W->GetGen();
		const FIntPoint A0(EyeTerra::FloorDiv((int32)(Start.X / V), EyeTerra::FGenerator::LotPitch), EyeTerra::FloorDiv((int32)(Start.Y / V), EyeTerra::FGenerator::LotPitch));
		bool bFound = false;
		for (int32 r = 0; r < 30 && !bFound; ++r)
		for (int32 dy = -r; dy <= r && !bFound; ++dy)
		for (int32 dx = -r; dx <= r && !bFound; ++dx)
		{
			const EyeTerra::FSprawlLot L = G.SprawlLot(A0.X + dx, A0.Y + dy);
			const EyeTerra::FBuilding& B = L.B;
			if (!L.bStreets || L.bDistrict || !B.bValid || B.Scene || B.Height < 20 || B.Max.X - B.Min.X < 20 || B.Max.Y - B.Min.Y < 20 || L.Collapsed > 0.2f) { continue; }
			Lot = FIntPoint(A0.X + dx, A0.Y + dy);
			const FVector From((B.Min.X + 14.5f) * V, (B.Min.Y + 7.5f) * V, (B.Ground + 7 + 2) * V + 60.f);
			Look(From, FVector((B.Min.X + 5.f) * V, (B.Min.Y + 3.5f) * V, (B.Ground + 7 + 2) * V));
			UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: dentro un palazzo (lotto %d,%d, alto %d)"), Lot.X, Lot.Y, B.Height);
			bFound = true;
		}
		Ph = bFound ? 5 : 6;
		if (!bFound) { UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: nessun palazzo adatto qui attorno")); }
	}
	else if (Ph == 5 && Time > 80.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeInterno"), true, false); ++Ph; }
	else if (Ph == 6 && Time > 82.f)
	{
		const EyeTerra::FGenerator& G = W->GetGen();
		const int32 SWx = EyeTerra::FGenerator::StreetW(Lot.X);
		const int32 X = Lot.X * EyeTerra::FGenerator::LotPitch + SWx / 2, Y = Lot.Y * EyeTerra::FGenerator::LotPitch + 40;
		const EyeTerra::FColumnSample Cs = G.Sample(X, Y);
		const int32 Gs = Cs.CityWeight > 0.5f ? Cs.CityGround : Cs.Height;
		Look(FVector((X + 0.5f) * V, (Y + 0.5f) * V, (Gs - 12) * V + 60.f), FVector((X + 0.5f) * V, (Y + 30.5f) * V, (Gs - 11) * V));
		UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: nella fogna a %d,%d (strada a %d)"), X, Y, Gs);
		++Ph;
	}
	else if (Ph == 7 && Time > 94.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeFogna"), true, false); ++Ph; }
	else if (Ph == 8 && Time > 96.f)
	{
		const EyeTerra::FGenerator& G = W->GetGen();
		int32 AX = Lot.X;
		while (EyeTerra::FGenerator::StreetW(AX) == EyeTerra::FGenerator::StreetWidth) { ++AX; }
		const int32 X = AX * EyeTerra::FGenerator::LotPitch + EyeTerra::FGenerator::StreetW(AX) / 2 + 9, Y = Lot.Y * EyeTerra::FGenerator::LotPitch + 40;
		const EyeTerra::FColumnSample Cs = G.Sample(X, Y);
		const int32 Gs = Cs.CityWeight > 0.5f ? Cs.CityGround : Cs.Height;
		Look(FVector((X + 0.5f) * V, (Y + 0.5f) * V, (Gs - 28) * V + 20.f), FVector((X - 14.5f) * V, (Y + 40.5f) * V, (Gs - 25) * V));
		UE_LOG(LogTemp, Display, TEXT("EyeCittaFoto: nella metro a %d,%d (strada a %d)"), X, Y, Gs);
		++Ph;
	}
	else if (Ph == 9 && Time > 108.f) { FScreenshotRequest::RequestScreenshot(TEXT("EyeMetro"), true, false); ++Ph; }
	else if (Ph == 10 && Time > 110.f) { FPlatformMisc::RequestExit(false); ++Ph; }
}
