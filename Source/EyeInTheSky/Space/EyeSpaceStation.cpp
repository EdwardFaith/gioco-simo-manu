// EYE IN THE SKY - LA BASE SPAZIALE DEI MERCANTI (Claude di Simo). Vedi EyeSpaceStation.h.
#include "Space/EyeSpaceStation.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraEnemy.h"
#include "Core/EyeAssets.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"

using namespace EyeTerra;

namespace
{
	constexpr float StVS = EyeTerra::VoxelSize;
	constexpr int32 StN = AEyeSpaceStation::Size;
	constexpr int32 StDZ = AEyeSpaceStation::DeckZ;
	// la piazzola e la sala (in celle)
	constexpr int32 PadX0 = 7, PadX1 = 37, PadY0 = 33, PadY1 = 63;
	constexpr int32 HallX0 = 46, HallX1 = 88, HallY0 = 22, HallY1 = 74, HallTop = StDZ + 9;
	// le quattro bancarelle: x del centro, lato (0 sud, 1 nord), tipo di mercante
	struct FStStall { int32 X; int32 SideN; uint8 Kind; uint8 Goods; };
	const FStStall StStalls[4] = {
		{ 57, 0, 2, GoodsRed },      // l'armaiolo
		{ 77, 0, 3, GoodsBlue },     // l'elettricista
		{ 57, 1, 4, GoodsYellow },   // il bottegaio
		{ 77, 1, 5, Electronics },   // il mercante spaziale
	};
	// il mercante sta fra il muro e il banco; il banco e' a 5 celle dal muro
	float StTraderY(const FStStall& S) { return S.SideN ? HallY1 - 2.5f : HallY0 + 2.5f; }
	int32 StCounterY(const FStStall& S) { return S.SideN ? HallY1 - 5 : HallY0 + 5; }
}

AEyeSpaceStation::AEyeSpaceStation()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

float AEyeSpaceStation::PriceScale(int32 InPlanet)
{
	const float H = FMath::Frac(FMath::Sin(InPlanet * 12.9898f + 3.1f) * 43758.5453f);
	return 0.8f + 0.45f * FMath::Abs(H);
}

void AEyeSpaceStation::Setup(int32 InPlanet, const FVector& Center)
{
	Planet = InPlanet;
	Offset = Center - FVector(StN * 0.5f, StN * 0.5f, StDZ) * StVS;
	Build();

	Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetAbsolute(true, true, true);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->bNeverDistanceCull = true;
	Mesh->RegisterComponent();
	Mesh->SetCustomPrimitiveDataFloat(9, 1.f);   // niente curva del pianeta
	Remesh();

	Label = NewObject<UTextRenderComponent>(this);
	Label->SetupAttachment(RootComponent);
	Label->SetAbsolute(true, true, true);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(520.f);
	Label->SetTextRenderColor(FColor(120, 255, 140));
	Label->SetText(FText::FromString(FString::Printf(TEXT("BASE SPAZIALE %s - MERCANTI"), *BodyName(Planet))));
	Label->SetWorldLocation(CellToWorld(FVector(67.f, 48.f, StDZ + 26.f)));
	Label->RegisterComponent();

	Beacon = NewObject<UPointLightComponent>(this);
	Beacon->SetupAttachment(RootComponent);
	Beacon->SetAbsolute(true, true, true);
	Beacon->SetIntensity(400000.f);
	Beacon->SetAttenuationRadius(9000.f);
	Beacon->SetLightColor(FLinearColor(0.3f, 1.f, 0.4f));
	Beacon->SetCastShadows(false);
	Beacon->SetWorldLocation(CellToWorld(FVector(67.5f, 48.5f, StDZ + 22.f)));
	Beacon->RegisterComponent();

	HallLight = NewObject<UPointLightComponent>(this);
	HallLight->SetupAttachment(RootComponent);
	HallLight->SetAbsolute(true, true, true);
	HallLight->SetIntensity(80000.f);
	HallLight->SetAttenuationRadius(3200.f);
	HallLight->SetLightColor(FLinearColor(1.f, 0.8f, 0.55f));
	HallLight->SetCastShadows(false);
	HallLight->SetWorldLocation(CellToWorld(FVector(67.f, 48.f, StDZ + 7.f)));
	HallLight->RegisterComponent();

	// il faro bianco sopra la piazzola
	PadLight = NewObject<UPointLightComponent>(this);
	PadLight->SetupAttachment(RootComponent);
	PadLight->SetAbsolute(true, true, true);
	PadLight->SetIntensity(150000.f);
	PadLight->SetAttenuationRadius(4000.f);
	PadLight->SetLightColor(FLinearColor(0.85f, 0.9f, 1.f));
	PadLight->SetCastShadows(false);
	PadLight->SetWorldLocation(CellToWorld(FVector((PadX0 + PadX1) * 0.5f, (PadY0 + PadY1) * 0.5f, StDZ + 24.f)));
	PadLight->RegisterComponent();

	SpawnTraders();
}

void AEyeSpaceStation::Put(int32 X, int32 Y, int32 Z, uint8 B)
{
	Coarse.Reset();
	if (B == Air) { Cells.Remove(FIntVector(X, Y, Z)); }
	else { Cells.Add(FIntVector(X, Y, Z), B); }
}

void AEyeSpaceStation::Build()
{
	Cells.Reset();
	const float C = (StN - 1) * 0.5f;
	auto OnDeck = [C](int32 X, int32 Y) { return X >= 1 && Y >= 1 && X <= StN - 2 && Y <= StN - 2 && FMath::Abs(X - C) + FMath::Abs(Y - C) < StN * 0.82f; };

	// --- SOTTO: lo scafo a cono, vuoto dentro, con una fascia di finestre e le luci ---
	for (int32 Z = 0; Z < StDZ - 1; ++Z)
	{
		const float R = 16.f + Z * 3.6f;
		for (int32 X = 0; X < StN; ++X)
		{
			for (int32 Y = 0; Y < StN; ++Y)
			{
				const float D = FVector2D(X - C, Y - C).Size();
				if (D > R) { continue; }
				if (Z > 0 && D < R - 1.8f) { continue; }   // solo il guscio (e il fondo)
				uint8 B = Hull;
				if (Z == 4 || Z == 5) { const float A = FMath::Atan2(Y - C, X - C); B = FMath::Frac(A * 6.f / PI) < 0.6f ? WindowLit : Hull; }
				if (Z == 0 && D < 4.f) { B = Lamp; }
				Put(X, Y, Z, B);
			}
		}
	}
	// --- IL PONTE: un quadrato con gli angoli tagliati, le righe di servizio, il parapetto e le luci del bordo ---
	for (int32 X = 0; X < StN; ++X)
	{
		for (int32 Y = 0; Y < StN; ++Y)
		{
			if (!OnDeck(X, Y)) { continue; }
			const bool bEdge = !OnDeck(X + 1, Y) || !OnDeck(X - 1, Y) || !OnDeck(X, Y + 1) || !OnDeck(X, Y - 1);
			uint8 B = (X % 12 == 0 || Y % 12 == 0) ? TileWhite : Steel;
			if (bEdge) { B = ((X + Y) % 8 == 0) ? Lamp : Hull; }
			Put(X, Y, StDZ - 1, B);
			if (bEdge) { Put(X, Y, StDZ, Rail); }
		}
	}
	// --- LA PIAZZOLA: bordo giallo e nero, croce accesa, e un varco nel parapetto per arrivarci ---
	for (int32 X = PadX0; X <= PadX1; ++X)
	{
		for (int32 Y = PadY0; Y <= PadY1; ++Y)
		{
			const bool bRim = X == PadX0 || X == PadX1 || Y == PadY0 || Y == PadY1;
			const int32 CX = (PadX0 + PadX1) / 2, CY = (PadY0 + PadY1) / 2;
			const bool bMark = (X == CX && FMath::Abs(Y - CY) <= 7) || (Y == CY && FMath::Abs(X - CX) <= 7);
			Put(X, Y, StDZ - 1, bRim ? Hazard : (bMark ? ConsoleLit : Steel));
		}
	}
	// --- LA SALA DEL MERCATO ---
	for (int32 X = HallX0; X <= HallX1; ++X)
	{
		for (int32 Y = HallY0; Y <= HallY1; ++Y)
		{
			const bool bWall = X == HallX0 || X == HallX1 || Y == HallY0 || Y == HallY1;
			Put(X, Y, StDZ - 1, bWall ? Hull : ((X + Y) % 2 ? Carpet : TileWhite));
			for (int32 Z = StDZ; Z < HallTop; ++Z)
			{
				uint8 B = Air;
				if (bWall)
				{
					B = Hull;
					if ((Z == StDZ + 4 || Z == StDZ + 5) && (X + Y) % 3 != 0) { B = WindowLit; }   // la fascia di finestre
					if (X == HallX0 && Y >= 45 && Y <= 51 && Z <= StDZ + 4) { B = Air; }           // la porta, verso la piazzola
				}
				Put(X, Y, Z, B);
			}
			// il tetto: lamiera, un lucernario e le lampade
			uint8 Roof = Hull;
			if (X > HallX0 + 6 && X < HallX1 - 6 && Y > HallY0 + 12 && Y < HallY1 - 12) { Roof = GlassDark; }
			if (!bWall && X % 7 == 0 && Y % 7 == 0) { Roof = Lamp; }
			Put(X, Y, HallTop, Roof);
		}
	}
	// la cornice della porta accesa
	for (int32 Z = StDZ; Z <= StDZ + 5; ++Z) { Put(HallX0, 44, Z, NeonGreen); Put(HallX0, 52, Z, NeonGreen); }
	for (int32 Y = 44; Y <= 52; ++Y) { Put(HallX0, Y, StDZ + 5, NeonGreen); }
	// le bancarelle: il banco con la merce, l'insegna accesa sul muro dietro
	for (const FStStall& S : StStalls)
	{
		const int32 CY = StCounterY(S);
		for (int32 X = S.X - 4; X <= S.X + 4; ++X)
		{
			Put(X, CY, StDZ, Plank);
			if ((X + S.X) % 2 == 0) { Put(X, CY, StDZ + 1, S.Goods); }
		}
		for (int32 d = 1; d <= 4; ++d) { Put(S.X - 4, CY + (S.SideN ? d : -d), StDZ, Plank); Put(S.X + 4, CY + (S.SideN ? d : -d), StDZ, Plank); }   // i fianchi del banco
		const int32 WY = S.SideN ? HallY1 : HallY0;
		for (int32 X = S.X - 3; X <= S.X + 3; ++X) { Put(X, WY, StDZ + 7, S.Kind == 5 ? NeonGreen : NeonRed); }
	}
	// in mezzo alla sala: i divani per chi aspetta
	for (int32 X = 63; X <= 71; ++X) { Put(X, 47, StDZ, Sofa); Put(X, 50, StDZ, Sofa); }
	// --- SOPRA: l'antenna col faro ---
	for (int32 Z = HallTop + 1; Z <= StDZ + 21; ++Z) { Put(67, 48, Z, Steel); }
	for (int32 X = 64; X <= 70; ++X) { Put(X, 48, StDZ + 17, Steel); }
	Put(67, 48, StDZ + 22, NeonGreen);
	Put(64, 48, StDZ + 18, Lamp);
	Put(70, 48, StDZ + 18, Lamp);
	// --- I BRACCI coi pannelli solari, sui due lati della piazzola ---
	for (int32 X = 4; X <= 40; ++X)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const int32 Y = s == 0 ? 20 : 76;
			Put(X, Y, StDZ + 4, Steel);
			if (X % 6 != 0) { for (int32 d = -3; d <= 3; ++d) { Put(X, Y + d, StDZ + 5, d == 0 ? Steel : GlassDark); } }
		}
	}
	for (int32 s = 0; s < 2; ++s) { for (int32 Z = StDZ; Z <= StDZ + 4; ++Z) { Put(40, s == 0 ? 20 : 76, Z, Steel); } }
}

void AEyeSpaceStation::Remesh()
{
	if (!Mesh) { return; }
	TArray<FVector> Verts, Normals;
	TArray<int32> Tris;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	static const FIntVector Dirs[6] = { FIntVector(1, 0, 0), FIntVector(-1, 0, 0), FIntVector(0, 1, 0), FIntVector(0, -1, 0), FIntVector(0, 0, 1), FIntVector(0, 0, -1) };
	for (const TPair<FIntVector, uint8>& It : Cells)
	{
		const FIntVector Cl = It.Key;
		FLinearColor Col = BlockColor(It.Value);
		Col.A = Block(It.Value).Emissive;
		const FVector2D UV(BlockPattern(It.Value), 0.0);
		for (const FIntVector& D : Dirs)
		{
			if (Cells.Contains(Cl + D)) { continue; }
			const FVector Nm(D);
			const int32 d = (D.X != 0) ? 0 : (D.Y != 0 ? 1 : 2);
			const int32 u = (d + 1) % 3, v = (d + 2) % 3;
			const int32 sgn = D.X + D.Y + D.Z;
			const int32 V0 = Verts.Num();
			for (int32 k = 0; k < 4; ++k)
			{
				FVector P;
				P[d] = Cl[d] + (sgn > 0 ? 1 : 0);
				P[u] = Cl[u] + ((k == 1 || k == 2) ? 1 : 0);
				P[v] = Cl[v] + (k >= 2 ? 1 : 0);
				Verts.Add(P * StVS);
				Normals.Add(Nm);
				Colors.Add(Col);
				UVs.Add(UV);
			}
			if (sgn > 0) { Tris.Append({ V0, V0 + 3, V0 + 1, V0 + 1, V0 + 3, V0 + 2 }); }
			else { Tris.Append({ V0, V0 + 1, V0 + 3, V0 + 1, V0 + 2, V0 + 3 }); }
		}
	}
	Mesh->ClearAllMeshSections();
	Mesh->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), false, false);
	Mesh->SetMaterial(0, EyeAssets::Material(TEXT("M_VoxelShip")));
	Mesh->SetWorldLocation(Offset);
}

void AEyeSpaceStation::SpawnTraders()
{
	UWorld* World = GetWorld();
	if (!World) { return; }
	for (const FStStall& S : StStalls)
	{
		const FVector At = DeckPoint(S.X + 0.5f, StTraderY(S)) + FVector(0.f, 0.f, 2.f);
		const FTransform Xf(FRotator(0.f, S.SideN ? -90.f : 90.f, 0.f), At);   // guarda verso il banco
		AEyeTerraEnemy* E = World->SpawnActorDeferred<AEyeTerraEnemy>(AEyeTerraEnemy::StaticClass(), Xf, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!E) { continue; }
		E->Setup(EEyeEnemyKind::Trader);
		E->SetTeam(EyeTeam::Civilians, false);
		E->SetArmed(false);
		E->PlaceId = TraderTag + (uint64)Planet;
		E->TraderKind = S.Kind;
		UGameplayStatics::FinishSpawningActor(E, Xf);
		E->SetHome(At, 50.f);
		// la base non e' nel mondo a blocchi: il mercante sta fermo al suo banco (niente gravita', niente passi)
		E->SetActorTickEnabled(false);
		E->SetActorLocationAndRotation(At, Xf.GetRotation());
		Traders.Add(E);
	}
}

int32 AEyeSpaceStation::NumTraders() const
{
	int32 Num = 0;
	for (const TWeakObjectPtr<AEyeTerraEnemy>& T : Traders) { if (T.IsValid()) { ++Num; } }
	return Num;
}

void AEyeSpaceStation::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TWeakObjectPtr<AEyeTerraEnemy>& T : Traders) { if (T.IsValid()) { T->Destroy(); } }
	Traders.Reset();
	Super::EndPlay(Reason);
}

bool AEyeSpaceStation::ContainsFeet(const FVector& Feet) const
{
	const FVector L = (Feet - Offset) / StVS;
	return L.X >= -3.f && L.X <= StN + 3.f && L.Y >= -3.f && L.Y <= StN + 3.f && L.Z >= -1.f && L.Z <= StDZ + 30.f;
}

FVector AEyeSpaceStation::DeckPoint(float X, float Y) const
{
	const int32 IX = FMath::FloorToInt(X), IY = FMath::FloorToInt(Y);
	for (int32 Z = HallTop - 1; Z >= 0; --Z)
	{
		if (Cells.Contains(FIntVector(IX, IY, Z)) && !Cells.Contains(FIntVector(IX, IY, Z + 1)) && !Cells.Contains(FIntVector(IX, IY, Z + 2)))
		{
			return CellToWorld(FVector(X, Y, Z + 1));
		}
	}
	return CellToWorld(FVector(X, Y, StDZ));
}

FVector AEyeSpaceStation::GetCenter() const { return CellToWorld(FVector(StN * 0.5f, StN * 0.5f, StDZ)); }
FVector AEyeSpaceStation::GetPad() const { return DeckPoint((PadX0 + PadX1) * 0.5f + 0.5f, (PadY0 + PadY1) * 0.5f + 0.5f); }
FVector AEyeSpaceStation::GetHallDoor() const { return DeckPoint(HallX0 - 1.5f, 48.5f); }

AEyeSpaceStation* AEyeSpaceStation::FindAt(const UObject* Ctx, const FVector& Feet)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	if (!W) { return nullptr; }
	for (TActorIterator<AEyeSpaceStation> It(W); It; ++It)
	{
		if (It->ContainsFeet(Feet)) { return *It; }
	}
	return nullptr;
}

void AEyeSpaceStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	// il faro lampeggia, la scritta guarda la camera
	if (Beacon) { Beacon->SetIntensity(FMath::Frac(Time * 0.7f) < 0.15f ? 900000.f : 120000.f); }
	if (Label)
	{
		if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector To = Cam->GetCameraLocation() - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
		}
	}
}

float AEyeSpaceStation::TraderPriceScale(const AEyeTerraEnemy* Trader)
{
	if (!Trader || (Trader->PlaceId & 0xFFFFFFFF0000ull) != TraderTag) { return 1.f; }
	return PriceScale(int32(Trader->PlaceId & 0xFFFFull));
}

FVector AEyeSpaceStation::GetShopSpot(int32 i, float& OutYaw) const
{
	const FStStall& S = StStalls[FMath::Clamp(i, 0, 3)];
	OutYaw = S.SideN ? 90.f : -90.f;
	return DeckPoint(S.X + 0.5f, S.SideN ? StCounterY(S) - 2.5f : StCounterY(S) + 3.5f);
}

bool AEyeSpaceStation::PushSphere(FVector& Center, float Radius) const
{
	if (Cells.Num() == 0) { return false; }
	constexpr float Res = 50.f;
	constexpr int32 CB = 8;   // celle per blocco grosso
	if (Coarse.Num() == 0)
	{
		for (const TPair<FIntVector, uint8>& C : Cells)
		{
			Coarse.Add(FIntVector(FMath::FloorToInt(C.Key.X / (float)CB), FMath::FloorToInt(C.Key.Y / (float)CB), FMath::FloorToInt(C.Key.Z / (float)CB)));
		}
	}
	FVector L = Center - Offset;
	const FIntVector A(FMath::FloorToInt((L.X - Radius) / Res), FMath::FloorToInt((L.Y - Radius) / Res), FMath::FloorToInt((L.Z - Radius) / Res));
	const FIntVector B(FMath::FloorToInt((L.X + Radius) / Res), FMath::FloorToInt((L.Y + Radius) / Res), FMath::FloorToInt((L.Z + Radius) / Res));
	bool bPushed = false;
	for (int32 bx = FMath::FloorToInt(A.X / (float)CB); bx <= FMath::FloorToInt(B.X / (float)CB); ++bx)
	for (int32 by = FMath::FloorToInt(A.Y / (float)CB); by <= FMath::FloorToInt(B.Y / (float)CB); ++by)
	for (int32 bz = FMath::FloorToInt(A.Z / (float)CB); bz <= FMath::FloorToInt(B.Z / (float)CB); ++bz)
	{
		if (!Coarse.Contains(FIntVector(bx, by, bz))) { continue; }
		for (int32 x = FMath::Max(A.X, bx * CB); x <= FMath::Min(B.X, bx * CB + CB - 1); ++x)
		for (int32 y = FMath::Max(A.Y, by * CB); y <= FMath::Min(B.Y, by * CB + CB - 1); ++y)
		for (int32 z = FMath::Max(A.Z, bz * CB); z <= FMath::Min(B.Z, bz * CB + CB - 1); ++z)
		{
			if (!Cells.Contains(FIntVector(x, y, z))) { continue; }
			const FVector Lo = FVector(x, y, z) * Res, Hi = Lo + FVector(Res);
			const FVector Cl(FMath::Clamp(L.X, Lo.X, Hi.X), FMath::Clamp(L.Y, Lo.Y, Hi.Y), FMath::Clamp(L.Z, Lo.Z, Hi.Z));
			const FVector D = L - Cl;
			const float Dist = D.Size();
			if (Dist >= Radius) { continue; }
			if (Dist < KINDA_SMALL_NUMBER)
			{
				// il centro dentro un cubetto: fuori dalla parte da cui si e' piu' vicini all'esterno della base
				const FVector Mid = FVector(StN * 0.5f, StN * 0.5f, StDZ) * Res;
				const FVector Dir = (L - Mid).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
				L = Cl + Dir * Radius;
			}
			else
			{
				L = Cl + D / Dist * Radius;
			}
			bPushed = true;
		}
	}
	if (bPushed) { Center = Offset + L; }
	return bPushed;
}
