#include "World/EyePlanet.h"
#include "World/EyeDaisyDancer.h"
#include "Combat/EyeEnemy.h"
#include "Core/EyeAssets.h"
#include "Core/EyeCharacter.h"
#include "Flight/EyeShip.h"
#include "EyeInTheSky.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Dati di un pezzo calcolati su un thread di lavoro.
struct FEyeChunkMeshData
{
	FVector Center = FVector::ZeroVector; // nello spazio del pianeta
	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
};

namespace
{
	// ------------------------------------------------------------ Palette

	struct FPlanetPalette
	{
		FLinearColor Sea, Shore, Low, High, Peak, Crystal, Sky;
	};

	const FPlanetPalette GPalettes[4] =
	{
		// 0 Parvax - la Vita: terrestre, oceani blu, foreste
		{ {0.01f, 0.05f, 0.22f}, {0.70f, 0.62f, 0.42f}, {0.08f, 0.30f, 0.06f}, {0.28f, 0.24f, 0.20f}, {0.92f, 0.92f, 0.97f}, {0.1f, 1.f, 0.6f}, {0.175f, 0.41f, 1.f} },
		// 1 Giardino delle Margherite - Edward: mari magenta, praterie viola
		{ {0.25f, 0.0f, 0.20f}, {0.16f, 0.08f, 0.16f}, {0.36f, 0.10f, 0.55f}, {0.20f, 0.09f, 0.30f}, {0.95f, 0.70f, 1.00f}, {1.f, 0.1f, 0.8f}, {0.7f, 0.25f, 1.f} },
		// 2 Placidus - la Distruzione: deserto rosso, rocce bruciate
		{ {0.12f, 0.01f, 0.00f}, {0.45f, 0.12f, 0.02f}, {0.65f, 0.22f, 0.05f}, {0.30f, 0.07f, 0.03f}, {0.08f, 0.04f, 0.04f}, {1.f, 0.4f, 0.f}, {1.f, 0.42f, 0.18f} },
		// 3 Capsula - Dio: ghiaccio sterile, bianco e oro
		{ {0.35f, 0.55f, 0.75f}, {0.85f, 0.90f, 0.95f}, {0.72f, 0.78f, 0.88f}, {0.55f, 0.60f, 0.70f}, {1.00f, 1.00f, 1.00f}, {1.f, 0.8f, 0.3f}, {0.45f, 0.7f, 1.f} },
	};

	const FPlanetPalette& GetPalette(int32 Index)
	{
		return GPalettes[FMath::Clamp(Index, 0, 3)];
	}

	// --------------------------------------------------------------- Rumore

	/** Perlin con le coordinate riportate nel periodo (256): niente perdita di precisione. */
	float Perlin(const FVector& P)
	{
		const FVector W(P.X - 256.0 * FMath::Floor(P.X / 256.0), P.Y - 256.0 * FMath::Floor(P.Y / 256.0), P.Z - 256.0 * FMath::Floor(P.Z / 256.0));
		return FMath::PerlinNoise3D(W);
	}

	// ------------------------------------------------------------ Cubo-sfera

	struct FFace { FVector N, U, V; };
	// Per ogni faccia U x V = N (verso l'esterno).
	const FFace GFaces[6] =
	{
		{ { 1, 0, 0}, { 0, 1, 0}, { 0, 0, 1} },
		{ {-1, 0, 0}, { 0,-1, 0}, { 0, 0, 1} },
		{ { 0, 1, 0}, {-1, 0, 0}, { 0, 0, 1} },
		{ { 0,-1, 0}, { 1, 0, 0}, { 0, 0, 1} },
		{ { 0, 0, 1}, { 0, 1, 0}, {-1, 0, 0} },
		{ { 0, 0,-1}, { 0, 1, 0}, { 1, 0, 0} },
	};

	/** (u,v) in [-1,1] sulla faccia -> direzione. Deformazione "tangente": pezzi quasi uguali su tutta la sfera. */
	FVector FaceToDir(int32 Face, double U, double V)
	{
		const FFace& F = GFaces[Face];
		const double CU = FMath::Tan(U * UE_DOUBLE_PI * 0.25);
		const double CV = FMath::Tan(V * UE_DOUBLE_PI * 0.25);
		return (F.N + F.U * CU + F.V * CV).GetSafeNormal();
	}

	void DirToFace(const FVector& Dir, int32& OutFace, double& OutU, double& OutV)
	{
		const FVector A = Dir.GetAbs();
		if (A.X >= A.Y && A.X >= A.Z) { OutFace = Dir.X >= 0 ? 0 : 1; }
		else if (A.Y >= A.Z)          { OutFace = Dir.Y >= 0 ? 2 : 3; }
		else                          { OutFace = Dir.Z >= 0 ? 4 : 5; }
		const FFace& F = GFaces[OutFace];
		const FVector P = Dir / FVector::DotProduct(Dir, F.N);
		OutU = FMath::Atan(FVector::DotProduct(P, F.U)) * 4.0 / UE_DOUBLE_PI;
		OutV = FMath::Atan(FVector::DotProduct(P, F.V)) * 4.0 / UE_DOUBLE_PI;
	}

	uint64 MakeKey(int32 Face, int32 Depth, uint32 X, uint32 Y)
	{
		return uint64(Face) | (uint64(Depth) << 3) | (uint64(X) << 8) | (uint64(Y) << 32);
	}

	void SplitKey(uint64 Key, int32& Face, int32& Depth, uint32& X, uint32& Y)
	{
		Face = int32(Key & 7);
		Depth = int32((Key >> 3) & 31);
		X = uint32((Key >> 8) & 0xFFFFFF);
		Y = uint32((Key >> 32) & 0xFFFFFF);
	}

	uint64 KeyAt(const FVector& Dir, int32 Depth)
	{
		int32 Face; double U, V;
		DirToFace(Dir, Face, U, V);
		const int32 N = 1 << Depth;
		const uint32 X = (uint32)FMath::Clamp(FMath::FloorToInt((U + 1.0) * 0.5 * N), 0, N - 1);
		const uint32 Y = (uint32)FMath::Clamp(FMath::FloorToInt((V + 1.0) * 0.5 * N), 0, N - 1);
		return MakeKey(Face, Depth, X, Y);
	}

	FVector KeyCenterDir(uint64 Key)
	{
		int32 Face, Depth; uint32 X, Y;
		SplitKey(Key, Face, Depth, X, Y);
		const double Size = 2.0 / (1 << Depth);
		return FaceToDir(Face, -1.0 + (X + 0.5) * Size, -1.0 + (Y + 0.5) * Size);
	}

	uint64 ParentKey(uint64 Key)
	{
		int32 Face, Depth; uint32 X, Y;
		SplitKey(Key, Face, Depth, X, Y);
		return MakeKey(Face, Depth - 1, X >> 1, Y >> 1);
	}

	constexpr int32 GChunkQuads = 32;

	/** Calcola un pezzo: griglia (N+1)^2 + bordo per le normali + "gonna" contro le fessure tra dettagli diversi. */
	TSharedPtr<FEyeChunkMeshData> BuildChunkData(const FEyePlanetShape& Shape, uint64 Key)
	{
		int32 Face, Depth; uint32 X, Y;
		SplitKey(Key, Face, Depth, X, Y);
		const int32 N = GChunkQuads;
		const double Size = 2.0 / (1 << Depth);
		const double U0 = -1.0 + X * Size;
		const double V0 = -1.0 + Y * Size;

		TSharedPtr<FEyeChunkMeshData> Out = MakeShared<FEyeChunkMeshData>();
		Out->Center = KeyCenterDir(Key) * Shape.Radius;

		const int32 G = N + 3; // con un anello di bordo
		TArray<FVector> P, D;
		TArray<float> H, Det;
		P.SetNumUninitialized(G * G);
		D.SetNumUninitialized(G * G);
		H.SetNumUninitialized(G * G);
		Det.SetNumUninitialized(G * G);
		for (int32 j = 0; j < G; ++j)
		{
			for (int32 i = 0; i < G; ++i)
			{
				const int32 k = j * G + i;
				D[k] = FaceToDir(Face, U0 + Size * (i - 1) / N, V0 + Size * (j - 1) / N);
				P[k] = D[k] * Shape.SurfaceRadius(D[k], &H[k], &Det[k]) - Out->Center;
			}
		}

		const int32 Inner = (N + 1) * (N + 1);
		Out->Verts.Reserve(Inner + 4 * (N + 1));
		Out->Normals.Reserve(Inner + 4 * (N + 1));
		Out->Colors.Reserve(Inner + 4 * (N + 1));
		Out->UVs.Reserve(Inner + 4 * (N + 1));
		for (int32 j = 0; j <= N; ++j)
		{
			for (int32 i = 0; i <= N; ++i)
			{
				const int32 k = (j + 1) * G + (i + 1);
				FVector Normal = FVector::CrossProduct(P[k + 1] - P[k - 1], P[k + G] - P[k - G]).GetSafeNormal();
				if (FVector::DotProduct(Normal, D[k]) < 0.0)
				{
					Normal = -Normal;
				}
				const float Slope = 1.f - FMath::Max(0.f, (float)FVector::DotProduct(Normal, D[k]));
				Out->Verts.Add(P[k]);
				Out->Normals.Add(Normal);
				Out->Colors.Add(Shape.BiomeColor(H[k], Slope, Det[k]));
				Out->UVs.Add(FVector2D(double(i) / N, double(j) / N));
			}
		}

		auto Idx = [N](int32 i, int32 j) { return j * (N + 1) + i; };
		Out->Tris.Reserve(N * N * 6 + 4 * N * 6);
		for (int32 j = 0; j < N; ++j)
		{
			for (int32 i = 0; i < N; ++i)
			{
				const int32 A = Idx(i, j), B = Idx(i + 1, j), C = Idx(i, j + 1), E = Idx(i + 1, j + 1);
				// Per Unreal la faccia davanti ha (P2-P0)x(P1-P0) verso l'esterno.
				Out->Tris.Append({ A, C, B,  B, C, E });
			}
		}

		// Gonna: una striscia che scende verso il centro lungo i 4 bordi.
		const double Arc = Shape.Radius * UE_DOUBLE_HALF_PI / (1 << Depth);
		const double SkirtDepth = Arc / N * 3.0;
		auto AddSkirt = [&](auto&& EdgeIndex)
		{
			const int32 First = Out->Verts.Num();
			for (int32 s = 0; s <= N; ++s)
			{
				const int32 e = EdgeIndex(s);
				// Copie: non si aggiunge a un array un suo stesso elemento (potrebbe riallocarsi).
				const FVector V = Out->Verts[e];
				const FVector Normal = Out->Normals[e];
				const FLinearColor Color = Out->Colors[e];
				const FVector2D UV = Out->UVs[e];
				Out->Verts.Add(V - (V + Out->Center).GetSafeNormal() * SkirtDepth);
				Out->Normals.Add(Normal);
				Out->Colors.Add(Color);
				Out->UVs.Add(UV);
			}
			for (int32 s = 0; s < N; ++s)
			{
				const int32 e0 = EdgeIndex(s), e1 = EdgeIndex(s + 1);
				const int32 s0 = First + s, s1 = First + s + 1;
				Out->Tris.Append({ e0, s0, e1,  e1, s0, s1 });
			}
		};
		AddSkirt([&](int32 s) { return Idx(s, 0); });
		AddSkirt([&](int32 s) { return Idx(s, N); });
		AddSkirt([&](int32 s) { return Idx(0, s); });
		AddSkirt([&](int32 s) { return Idx(N, s); });
		return Out;
	}

	uint32 HashKey(uint64 Key, int32 Seed)
	{
		return HashCombine(GetTypeHash(Key), GetTypeHash(Seed));
	}
}

// ================================================================ Forma

float FEyePlanetShape::Continental(const FVector& UnitDir) const
{
	// Rumore frattale (colline) + creste (catene montuose).
	const FVector P = UnitDir * 1.7 + NoiseOffset;
	float Value = 0.f, Amp = 1.f, Norm = 0.f;
	double Freq = 1.0;
	for (int32 Octave = 0; Octave < 6; ++Octave)
	{
		Value += Amp * Perlin(P * Freq);
		Norm += Amp;
		Amp *= 0.5f;
		Freq *= 2.1;
	}
	Value /= Norm;

	float Ridge = 1.f - FMath::Abs(Perlin(P * 2.6 + FVector(31.7)));
	Ridge *= Ridge;

	return Value * 1.8f + Ridge * 0.45f * FMath::Max(0.f, Value + 0.1f);
}

double FEyePlanetShape::SurfaceRadius(const FVector& UnitDir, float* OutH, float* OutDetail) const
{
	const float H = Continental(UnitDir);
	if (OutH)
	{
		*OutH = H;
	}
	double R = Radius * (1.0 + MountainHeight * FMath::Max(H, SeaLevel));

	// Colline locali: in metri veri, indipendenti dalla grandezza del pianeta.
	// Spariscono sotto il mare (il mare resta piatto).
	const float Land = FMath::SmoothStep(SeaLevel, SeaLevel + 0.04f, H);
	float Detail = 0.f;
	if (Land > 0.f || OutDetail)
	{
		const FVector P = UnitDir * (Radius / DetailWavelength) + DetailOffset;
		float Amp = 1.f, Norm = 0.f;
		double Freq = 1.0;
		for (int32 Octave = 0; Octave < 9; ++Octave)
		{
			Detail += Amp * Perlin(P * Freq);
			Norm += Amp;
			Amp *= Octave < 2 ? 0.55f : 0.42f;
			Freq *= 2.03;
		}
		Detail /= Norm;
		// Piu' aspre in montagna, dolci in pianura.
		R += Land * DetailAmplitude * Detail * (1.f + 1.5f * FMath::Clamp(H, 0.f, 1.f));
	}
	if (OutDetail)
	{
		*OutDetail = Detail;
	}
	return R;
}

FLinearColor FEyePlanetShape::BiomeColor(float H, float Slope, float Detail) const
{
	const FPlanetPalette& Pal = GetPalette(Palette);
	if (H <= SeaLevel)
	{
		return Pal.Sea;
	}
	const float Above = H - SeaLevel;
	FLinearColor Col;
	if (Above < 0.03f)
	{
		Col = Pal.Shore;
	}
	else if (H < 0.45f)
	{
		Col = FLinearColor::LerpUsingHSV(Pal.Low, Pal.High, FMath::Clamp((H - SeaLevel) / (0.45f - SeaLevel) + Detail * 0.4f, 0.f, 1.f));
	}
	else if (H < 0.6f)
	{
		Col = FLinearColor::LerpUsingHSV(Pal.High, Pal.Peak, (H - 0.45f) / 0.15f);
	}
	else
	{
		Col = Pal.Peak;
	}
	// Pendii ripidi: roccia nuda.
	if (Slope > 0.12f && H < 0.6f)
	{
		Col = FLinearColor::LerpUsingHSV(Col, Pal.High * 0.7f, FMath::Clamp((Slope - 0.12f) * 4.f, 0.f, 1.f));
	}
	// Variazione leggera: niente distese di colore piatto.
	return Col * (0.85f + 0.3f * FMath::Clamp(Detail + 0.5f, 0.f, 1.f));
}

FLinearColor FEyePlanetShape::CrystalColor() const { return GetPalette(Palette).Crystal; }
FLinearColor FEyePlanetShape::RockColor() const { return GetPalette(Palette).High * 0.6f; }
FLinearColor FEyePlanetShape::SkyColor() const { return GetPalette(Palette).Sky; }

// ================================================================ Attore

AEyePlanet::AEyePlanet()
{
	PrimaryActorTick.bCanEverTick = true;

	Surface = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Surface"));
	Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Surface;

	Atmosphere = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Surface);
	Atmosphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Atmosphere->SetCastShadow(false);
	Atmosphere->bNeverDistanceCull = true;

	Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(Surface);
	Sky->TransformMode = ESkyAtmosphereTransformMode::PlanetCenterAtComponentTransform;
	Sky->SetVisibility(false);
}

void AEyePlanet::MakeShape()
{
	FRandomStream Stream(Seed);
	Shape.Radius = Radius;
	Shape.MountainHeight = MountainHeight;
	Shape.SeaLevel = SeaLevel;
	Shape.DetailAmplitude = HillHeight;
	Shape.Palette = Palette;
	Shape.NoiseOffset = FVector(Stream.FRandRange(-500.f, 500.f), Stream.FRandRange(-500.f, 500.f), Stream.FRandRange(-500.f, 500.f));
	Shape.DetailOffset = FVector(Stream.FRandRange(-100.f, 100.f), Stream.FRandRange(-100.f, 100.f), Stream.FRandRange(-100.f, 100.f));

	// Profondita' massima: pezzi da ~100 m (un vertice ogni ~3 m).
	MaxDepth = FMath::Clamp(FMath::CeilToInt(FMath::Log2(Radius * UE_HALF_PI / 10000.f)), 2, 16);
}

void AEyePlanet::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MakeShape();
	BuildEditorPreview();

	// Alone visto da lontano: sfera dell'engine (diametro 100) grande quanto l'atmosfera.
	Atmosphere->SetStaticMesh(EyeAssets::Shape(TEXT("Sphere")));
	Atmosphere->SetRelativeScale3D(FVector((Radius + FMath::Max(AtmosphereKm, 3.f) * 100000.f) / 50.f));
	if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(EyeAssets::Material(TEXT("M_Atmosphere")), this))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Shape.SkyColor());
		MID->SetScalarParameterValue(TEXT("Intensity"), 1.2f);
		Atmosphere->SetMaterial(0, MID);
	}
}

void AEyePlanet::BuildEditorPreview()
{
	// Le 6 facce al dettaglio piu' basso, tutte in un componente.
	Surface->ClearAllMeshSections();
	for (int32 Face = 0; Face < 6; ++Face)
	{
		const TSharedPtr<FEyeChunkMeshData> Data = BuildChunkData(Shape, MakeKey(Face, 0, 0, 0));
		for (FVector& V : Data->Verts)
		{
			V += Data->Center;
		}
		Surface->CreateMeshSection_LinearColor(Face, Data->Verts, Data->Tris, Data->Normals, Data->UVs, Data->Colors, TArray<FProcMeshTangent>(), false);
		Surface->SetMaterial(Face, EyeAssets::Material(TEXT("M_PlanetSurface")));
	}
}

void AEyePlanet::BeginPlay()
{
	Super::BeginPlay();
	MakeShape();
	SurfaceMaterial = EyeAssets::Material(TEXT("M_PlanetSurface"));

	// A runtime l'anteprima sparisce: il terreno vero lo fanno i pezzi.
	Surface->ClearAllMeshSections();

	// Cielo vero, centrato sul pianeta (un solo cielo acceso alla volta: quello del pianeta piu' vicino).
	if (AtmosphereKm > 0.f)
	{
		const float RayKm = AtmosphereKm * 0.25f;
		Sky->SetBottomRadius(Radius / 100000.f);
		Sky->SetAtmosphereHeight(AtmosphereKm);
		Sky->SetRayleighScattering(Shape.SkyColor());
		Sky->SetRayleighExponentialDistribution(RayKm);
		Sky->SetRayleighScatteringScale(0.0331f * 8.f / RayKm * 0.6f);
		Sky->SetMieExponentialDistribution(AtmosphereKm * 0.06f);
		Sky->SetMieScatteringScale(0.004f * 1.2f / (AtmosphereKm * 0.06f));
		Sky->SetGroundAlbedo(Shape.RockColor().ToFColor(true));
	}

	SpawnInhabitants();
	UE_LOG(LogEye, Log, TEXT("Pianeta '%s' (seed %d): raggio %.0f km, dettaglio max livello %d (pezzi da %.0f m)."),
		*PlanetName, Seed, Radius / 100000.f, MaxDepth, Radius * UE_HALF_PI / (1 << MaxDepth) / 100.f);
}

void AEyePlanet::EndPlay(const EEndPlayReason::Type Reason)
{
	// Aspetta i calcoli ancora in volo (usano solo dati copiati, ma meglio chiudere pulito).
	for (TMap<uint64, FEyeTerrainChunk>* Map : { &Chunks, &Colliders })
	{
		for (TPair<uint64, FEyeTerrainChunk>& Pair : *Map)
		{
			if (Pair.Value.bPending)
			{
				Pair.Value.Task.Wait();
			}
		}
	}
	Super::EndPlay(Reason);
}

void AEyePlanet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();
	FVector CameraWorld = GetActorLocation() + FVector(0, 0, Radius * 3.0);
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		CameraWorld = Cam->GetCameraLocation();
	}
	const FVector CameraLocal = CameraWorld - GetActorLocation();

	if (Now >= NextLodUpdate)
	{
		NextLodUpdate = Now + 0.15;
		UpdateTerrain(CameraLocal);
		UpdateSky(CameraWorld);
	}
	if (Now >= NextColliderUpdate)
	{
		NextColliderUpdate = Now + 0.2;
		UpdateColliders(Now);
		UpdateProps(CameraLocal, Now);
	}

	// Ogni frame: raccogli i pezzi pronti (con un limite, niente scatti).
	int32 Budget = 12;
	FinishChunks(Colliders, true, Budget);
	Budget = FMath::Max(Budget, 6);
	FinishChunks(Chunks, false, Budget);

	KeepPawnsAboveGround();
}

// ------------------------------------------------------------- Terreno

void AEyePlanet::UpdateTerrain(const FVector& CameraLocal)
{
	// Quadtree: dividi i pezzi vicini alla camera.
	DesiredLeaves.Reset();
	TArray<TPair<double, uint64>> Missing;
	TFunction<void(uint64)> Visit = [&](uint64 Key)
	{
		int32 Face, Depth; uint32 X, Y;
		SplitKey(Key, Face, Depth, X, Y);
		const FVector Dir = KeyCenterDir(Key);
		const FVector Center = Dir * Shape.SurfaceRadius(Dir);
		const double Arc = Radius * UE_DOUBLE_HALF_PI / (1 << Depth);
		const double Dist = FVector::Dist(CameraLocal, Center);
		if (Depth < MaxDepth && Dist < Arc * SplitFactor)
		{
			for (uint32 c = 0; c < 4; ++c)
			{
				Visit(MakeKey(Face, Depth + 1, X * 2 + (c & 1), Y * 2 + (c >> 1)));
			}
			return;
		}
		DesiredLeaves.Add(Key);
		if (!Chunks.Contains(Key))
		{
			Missing.Add({ Depth * 1e12 + Dist, Key }); // prima i pezzi grossi, poi i vicini
		}
	};
	for (int32 Face = 0; Face < 6; ++Face)
	{
		Visit(MakeKey(Face, 0, 0, 0));
	}

	// Chiedi i pezzi mancanti.
	Missing.Sort([](const TPair<double, uint64>& A, const TPair<double, uint64>& B) { return A.Key < B.Key; });
	int32 Budget = MaxTasksInFlight - GetPendingCount();
	for (const TPair<double, uint64>& M : Missing)
	{
		if (Budget <= 0)
		{
			break;
		}
		RequestChunk(Chunks, M.Value, false, Budget);
	}

	// Togli i pezzi che non servono piu', ma solo quando chi li sostituisce e' pronto (niente buchi).
	TArray<uint64> ToRemove;
	for (TPair<uint64, FEyeTerrainChunk>& Pair : Chunks)
	{
		if (!Pair.Value.bPending && !DesiredLeaves.Contains(Pair.Key) && IsCovered(Pair.Key, DesiredLeaves))
		{
			ToRemove.Add(Pair.Key);
		}
	}
	for (uint64 Key : ToRemove)
	{
		ReleaseChunk(Chunks[Key], false);
		Chunks.Remove(Key);
	}
}

bool AEyePlanet::IsCovered(uint64 Key, const TSet<uint64>& Desired) const
{
	auto Ready = [this](uint64 K)
	{
		const FEyeTerrainChunk* C = Chunks.Find(K);
		return C && C->bReady;
	};

	// Un antenato desiderato copre tutto il pezzo.
	int32 Face, Depth; uint32 X, Y;
	SplitKey(Key, Face, Depth, X, Y);
	for (uint64 A = Key; Depth > 0; --Depth)
	{
		A = ParentKey(A);
		if (Desired.Contains(A))
		{
			return Ready(A);
		}
	}

	// Altrimenti lo coprono i discendenti desiderati: devono essere tutti pronti.
	TFunction<bool(uint64)> Desc = [&](uint64 K) -> bool
	{
		if (Desired.Contains(K))
		{
			return Ready(K);
		}
		int32 F, D; uint32 CX, CY;
		SplitKey(K, F, D, CX, CY);
		if (D >= MaxDepth)
		{
			return true;
		}
		for (uint32 c = 0; c < 4; ++c)
		{
			if (!Desc(MakeKey(F, D + 1, CX * 2 + (c & 1), CY * 2 + (c >> 1))))
			{
				return false;
			}
		}
		return true;
	};
	return Desc(Key);
}

void AEyePlanet::RequestChunk(TMap<uint64, FEyeTerrainChunk>& Map, uint64 Key, bool bCollision, int32& Budget)
{
	FEyeTerrainChunk& Chunk = Map.Add(Key);
	Chunk.bPending = true;
	Chunk.bReady = false;
	Chunk.LastWanted = GetWorld()->GetTimeSeconds();
	const FEyePlanetShape ShapeCopy = Shape;
	Chunk.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [ShapeCopy, Key]() { return BuildChunkData(ShapeCopy, Key); });
	--Budget;
}

void AEyePlanet::FinishChunks(TMap<uint64, FEyeTerrainChunk>& Map, bool bCollision, int32& Budget)
{
	TArray<uint64> Drop;
	for (TPair<uint64, FEyeTerrainChunk>& Pair : Map)
	{
		if (Budget <= 0)
		{
			break;
		}
		FEyeTerrainChunk& Chunk = Pair.Value;
		if (!Chunk.bPending || !Chunk.Task.IsCompleted())
		{
			continue;
		}
		Chunk.bPending = false;
		--Budget;

		// Non serve piu' (la camera si e' spostata mentre lo calcolavamo)?
		if (!bCollision && !DesiredLeaves.Contains(Pair.Key))
		{
			Drop.Add(Pair.Key);
			continue;
		}

		const TSharedPtr<FEyeChunkMeshData> Data = Chunk.Task.GetResult();
		UProceduralMeshComponent* Mesh = AcquireMesh(bCollision);
		Mesh->SetRelativeLocation(Data->Center);
		Mesh->CreateMeshSection_LinearColor(0, Data->Verts, Data->Tris, Data->Normals, Data->UVs, Data->Colors, TArray<FProcMeshTangent>(), bCollision);
		if (!bCollision)
		{
			int32 Face, Depth; uint32 X, Y;
			SplitKey(Pair.Key, Face, Depth, X, Y);
			Mesh->SetMaterial(0, SurfaceMaterial);
			Mesh->SetCastShadow(Depth >= MaxDepth - 5); // solo i pezzi vicini fanno ombra
			Mesh->SetVisibility(true);
		}
		Chunk.Mesh = Mesh;
		Chunk.bReady = true;
		Chunk.Task = {};
	}
	for (uint64 Key : Drop)
	{
		Map.Remove(Key);
	}
}

UProceduralMeshComponent* AEyePlanet::AcquireMesh(bool bCollision)
{
	TArray<TObjectPtr<UProceduralMeshComponent>>& Free = bCollision ? FreeColliders : FreeMeshes;
	if (Free.Num() > 0)
	{
		return Free.Pop(EAllowShrinking::No);
	}
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(Surface);
	Mesh->bUseAsyncCooking = true;
	Mesh->bUseComplexAsSimpleCollision = true;
	if (bCollision)
	{
		// Tessera invisibile: solo collisione.
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		Mesh->SetVisibility(false);
		Mesh->SetCastShadow(false);
	}
	else
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->bNeverDistanceCull = true;
	}
	Mesh->RegisterComponent();
	RuntimeComponents.Add(Mesh);
	return Mesh;
}

void AEyePlanet::ReleaseChunk(FEyeTerrainChunk& Chunk, bool bCollision)
{
	if (UProceduralMeshComponent* Mesh = Chunk.Mesh.Get())
	{
		Mesh->ClearAllMeshSections();
		Mesh->SetVisibility(false);
		(bCollision ? FreeColliders : FreeMeshes).Add(Mesh);
	}
	Chunk.Mesh = nullptr;
	Chunk.bReady = false;
}

// ----------------------------------------------------------- Collisione

void AEyePlanet::UpdateColliders(double Now)
{
	// Tessere di collisione al massimo dettaglio (3x3) attorno a chi sta vicino al suolo.
	const double TileArc = Radius * UE_DOUBLE_HALF_PI / (1 << MaxDepth);
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		APawn* Pawn = *It;
		if (!Cast<AEyeCharacter>(Pawn) && !Cast<AEyeShip>(Pawn))
		{
			continue;
		}
		const FVector Local = Pawn->GetActorLocation() - GetActorLocation();
		const FVector Up = Local.GetSafeNormal();
		if (Local.Size() - Shape.SurfaceRadius(Up) > 50000.0) // piu' di 500 m d'altezza: niente
		{
			continue;
		}
		FVector T1, T2;
		Up.FindBestAxisVectors(T1, T2);
		for (int32 dy = -1; dy <= 1; ++dy)
		{
			for (int32 dx = -1; dx <= 1; ++dx)
			{
				const FVector Dir = (Up * Radius + (T1 * dx + T2 * dy) * TileArc * 0.8).GetSafeNormal();
				const uint64 Key = KeyAt(Dir, MaxDepth);
				if (FEyeTerrainChunk* Existing = Colliders.Find(Key))
				{
					Existing->LastWanted = Now;
				}
				else
				{
					int32 Budget = 1;
					RequestChunk(Colliders, Key, true, Budget);
				}
			}
		}
	}

	// Via le tessere che nessuno calpesta da un po'.
	TArray<uint64> Old;
	for (TPair<uint64, FEyeTerrainChunk>& Pair : Colliders)
	{
		if (!Pair.Value.bPending && Now - Pair.Value.LastWanted > 4.0)
		{
			Old.Add(Pair.Key);
		}
	}
	for (uint64 Key : Old)
	{
		ReleaseChunk(Colliders[Key], true);
		Colliders.Remove(Key);
	}
}

void AEyePlanet::KeepPawnsAboveGround()
{
	// Rete di sicurezza: se la tessera non era ancora pronta e qualcuno e' sprofondato, rimettilo sopra.
	for (TActorIterator<AEyeCharacter> It(GetWorld()); It; ++It)
	{
		AEyeCharacter* C = *It;
		if (C->IsDead())
		{
			continue;
		}
		const FVector Local = C->GetActorLocation() - GetActorLocation();
		if (Local.SizeSquared() > FMath::Square(Radius * 1.2))
		{
			continue;
		}
		const FVector Up = Local.GetSafeNormal();
		const float Half = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const double Ground = Shape.SurfaceRadius(Up);
		if (Local.Size() - Half < Ground - 150.0)
		{
			C->SetActorLocation(GetActorLocation() + Up * (Ground + Half + 30.0), false, nullptr, ETeleportType::TeleportPhysics);
			C->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		}
	}
}

// ------------------------------------------------------------- Oggetti

void AEyePlanet::UpdateProps(const FVector& CameraLocal, double Now)
{
	const int32 CellDepth = FMath::Max(1, MaxDepth - 3);
	const double CellArc = Radius * UE_DOUBLE_HALF_PI / (1 << CellDepth);
	const FVector Up = CameraLocal.GetSafeNormal();
	const double Altitude = CameraLocal.Size() - Shape.SurfaceRadius(Up);

	if (Altitude < 400000.0) // sotto i 4 km
	{
		FVector T1, T2;
		Up.FindBestAxisVectors(T1, T2);
		for (int32 dy = -2; dy <= 2; ++dy)
		{
			for (int32 dx = -2; dx <= 2; ++dx)
			{
				const FVector Dir = (Up * Radius + (T1 * dx + T2 * dy) * CellArc * 0.7).GetSafeNormal();
				const uint64 Key = KeyAt(Dir, CellDepth);
				if (FEyePropCell* Existing = PropCells.Find(Key))
				{
					Existing->LastWanted = Now;
					continue;
				}

				// Nuova cella: sassi e cristalli sempre uguali per quel posto.
				FEyePropCell& Cell = PropCells.Add(Key);
				Cell.LastWanted = Now;
				const FVector CellCenter = KeyCenterDir(Key) * Radius;
				FRandomStream Stream((int32)HashKey(Key, Seed));
				int32 Face, Depth; uint32 X, Y;
				SplitKey(Key, Face, Depth, X, Y);
				const double Size = 2.0 / (1 << Depth);

				auto MakeHism = [&](bool bCrystal)
				{
					UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
					H->SetupAttachment(Surface);
					H->SetRelativeLocation(CellCenter);
					H->SetStaticMesh(EyeAssets::Shape(bCrystal ? TEXT("Cone") : TEXT("Cube")));
					H->SetCollisionProfileName(TEXT("BlockAll"));
					if (bCrystal)
					{
						H->ComponentTags.Add(TEXT("EyeMinable"));
					}
					H->RegisterComponent();
					if (bCrystal)
					{
						EyeAssets::ApplyNeon(H, Shape.CrystalColor(), 6.f);
					}
					else
					{
						EyeAssets::ApplySurface(H, Shape.RockColor(), 0.9f, 0.f);
					}
					RuntimeComponents.Add(H);

					TArray<FTransform> Instances;
					const int32 Count = bCrystal ? CrystalsPerCell : RocksPerCell;
					const FVector MinScale = bCrystal ? FVector(1.5f, 1.5f, 6.f) : FVector(1.f, 1.f, 0.6f);
					const FVector MaxScale = bCrystal ? FVector(5.f, 5.f, 25.f) : FVector(8.f, 8.f, 5.f);
					const float Sink = bCrystal ? 0.1f : 0.3f;
					for (int32 i = 0; i < Count; ++i)
					{
						const FVector PDir = FaceToDir(Face, -1.0 + (X + Stream.FRand()) * Size, -1.0 + (Y + Stream.FRand()) * Size);
						const FVector Scale(Stream.FRandRange(MinScale.X, MaxScale.X), Stream.FRandRange(MinScale.Y, MaxScale.Y), Stream.FRandRange(MinScale.Z, MaxScale.Z));
						const FQuat Tilt = FQuat(FVector(Stream.FRandRange(-0.3f, 0.3f), Stream.FRandRange(-0.3f, 0.3f), 1.f).GetSafeNormal(), Stream.FRandRange(0.f, 2.f * PI));
						float H0 = 0.f;
						const double R = Shape.SurfaceRadius(PDir, &H0);
						if (H0 <= SeaLevel + 0.02f)
						{
							continue; // niente sott'acqua
						}
						const FVector Pos = PDir * (R - Sink * Scale.Z * 100.0) - CellCenter;
						Instances.Add(FTransform(FRotationMatrix::MakeFromZ(PDir).ToQuat() * Tilt, Pos, Scale));
					}
					H->AddInstances(Instances, false);
					return H;
				};
				Cell.Crystals = MakeHism(true);
				Cell.Rocks = MakeHism(false);
			}
		}
	}

	TArray<uint64> Old;
	for (TPair<uint64, FEyePropCell>& Pair : PropCells)
	{
		if (Now - Pair.Value.LastWanted > 6.0)
		{
			Old.Add(Pair.Key);
		}
	}
	for (uint64 Key : Old)
	{
		FEyePropCell& Cell = PropCells[Key];
		for (UHierarchicalInstancedStaticMeshComponent* H : { Cell.Crystals.Get(), Cell.Rocks.Get() })
		{
			if (H)
			{
				RuntimeComponents.Remove(H);
				H->DestroyComponent();
			}
		}
		PropCells.Remove(Key);
	}
}

// ---------------------------------------------------------------- Cielo

void AEyePlanet::UpdateSky(const FVector& CameraWorld)
{
	// Un solo cielo vero alla volta: quello del pianeta piu' vicino, se ci sei abbastanza vicino.
	float Altitude = 0.f;
	const bool bShow = AtmosphereKm > 0.f && FindNearest(GetWorld(), CameraWorld, &Altitude) == this && Altitude < Radius * 3.f;
	if (Sky->IsVisible() != bShow)
	{
		Sky->SetVisibility(bShow);
		Atmosphere->SetVisibility(!bShow);
	}
}

// -------------------------------------------------------------- Abitanti

void AEyePlanet::SpawnInhabitants()
{
	// Il "villaggio": un punto asciutto e pianeggiante a caso, dal lato del giorno
	// (il sole e' fermo: dall'altra parte e' sempre notte).
	FVector ToSun = FVector::ZeroVector;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (It->GetLightComponent() && It->GetLightComponent()->IsUsedAsAtmosphereSunLight())
		{
			ToSun = -It->GetActorForwardVector();
		}
	}
	FRandomStream Stream(Seed * 31 + 5);
	for (int32 Tries = 0; Tries < 2000; ++Tries)
	{
		VillageDir = Stream.GetUnitVector();
		const float H = Shape.Continental(VillageDir);
		const bool bDay = ToSun.IsZero() || FVector::DotProduct(VillageDir, ToSun) > 0.35f || Tries > 1500;
		if (bDay && H > SeaLevel + 0.05f && H < 0.3f)
		{
			break;
		}
	}
	bHasVillage = DancerCount > 0 || GuardCount > 0;
	if (!bHasVillage)
	{
		return;
	}

	FVector TangentX, TangentY;
	VillageDir.FindBestAxisVectors(TangentX, TangentY);
	auto PointAround = [&](float Dist, float Angle)
	{
		const FVector Offset = (TangentX * FMath::Cos(Angle) + TangentY * FMath::Sin(Angle)) * Dist;
		return (VillageDir * Radius + Offset).GetSafeNormal();
	};

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Cerchio di ballerini.
	const FVector VillageWorld = GetSurfacePoint(VillageDir);
	for (int32 i = 0; i < DancerCount; ++i)
	{
		const FVector Dir = PointAround(900.f, 2.f * PI * i / DancerCount);
		const FVector Pos = GetSurfacePoint(Dir);
		const FVector ToCenter = FVector::VectorPlaneProject(VillageWorld - Pos, Dir).GetSafeNormal();
		const FRotator Rot = FRotationMatrix::MakeFromZX(Dir, ToCenter).Rotator();
		if (AEyeDaisyDancer* D = GetWorld()->SpawnActor<AEyeDaisyDancer>(Pos, Rot, Params))
		{
			D->SetPhase(i * 0.37f);
		}
	}

	// Apostoli di guardia, un po' piu' lontani (le tessere di collisione li seguono).
	for (int32 i = 0; i < GuardCount; ++i)
	{
		const FVector Dir = PointAround(Stream.FRandRange(2500.f, 4500.f), Stream.FRandRange(0.f, 2.f * PI));
		const FVector Pos = GetSurfacePoint(Dir) + Dir * 150.f;
		const FRotator Rot = FRotationMatrix::MakeFromZ(Dir).Rotator();
		if (AEyeEnemy* E = GetWorld()->SpawnActor<AEyeEnemy>(Pos, Rot, Params))
		{
			E->GetCharacterMovement()->SetGravityDirection(-Dir);
		}
	}
}

// ---------------------------------------------------------------- Utilita'

FVector AEyePlanet::GetUp(const FVector& WorldLocation) const
{
	return (WorldLocation - GetActorLocation()).GetSafeNormal();
}

FVector AEyePlanet::GetSurfacePoint(const FVector& WorldDirection) const
{
	const FVector Dir = WorldDirection.GetSafeNormal();
	return GetActorLocation() + Dir * Shape.SurfaceRadius(Dir);
}

float AEyePlanet::GetAltitude(const FVector& WorldLocation) const
{
	const FVector Rel = WorldLocation - GetActorLocation();
	return Rel.Size() - Shape.SurfaceRadius(Rel.GetSafeNormal());
}

AEyePlanet* AEyePlanet::FindNearest(const UWorld* World, const FVector& Location, float* OutAltitude)
{
	AEyePlanet* Best = nullptr;
	float BestAlt = TNumericLimits<float>::Max();
	if (World)
	{
		for (TActorIterator<AEyePlanet> It(World); It; ++It)
		{
			// Prima una stima veloce (sfera), il rumore solo se serve.
			const float Rough = FVector::Dist(Location, It->GetActorLocation()) - It->Radius * (1.f + It->MountainHeight * 2.5f) - It->HillHeight * 2.5f;
			if (Rough > BestAlt)
			{
				continue;
			}
			const float Alt = It->GetAltitude(Location);
			if (Alt < BestAlt)
			{
				BestAlt = Alt;
				Best = *It;
			}
		}
	}
	if (OutAltitude)
	{
		*OutAltitude = BestAlt;
	}
	return Best;
}

int32 AEyePlanet::GetVisibleChunkCount() const
{
	int32 N = 0;
	for (const TPair<uint64, FEyeTerrainChunk>& Pair : Chunks)
	{
		N += Pair.Value.bReady ? 1 : 0;
	}
	return N;
}

int32 AEyePlanet::GetColliderCount() const
{
	int32 N = 0;
	for (const TPair<uint64, FEyeTerrainChunk>& Pair : Colliders)
	{
		N += Pair.Value.bReady ? 1 : 0;
	}
	return N;
}

int32 AEyePlanet::GetPendingCount() const
{
	int32 N = 0;
	for (const TMap<uint64, FEyeTerrainChunk>* Map : { &Chunks, &Colliders })
	{
		for (const TPair<uint64, FEyeTerrainChunk>& Pair : *Map)
		{
			N += Pair.Value.bPending ? 1 : 0;
		}
	}
	return N;
}
