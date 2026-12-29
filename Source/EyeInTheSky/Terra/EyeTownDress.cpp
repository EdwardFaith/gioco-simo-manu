// EYE IN THE SKY - (Claude delle costruzioni) La veste delle citta': vedi Terra/EyeTownDress.h.
#include "Terra/EyeTownDress.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Core/EyeCarve.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Tasks/Task.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"

namespace EyeTown
{
	using namespace EyeTerra;

	namespace
	{
		/** Un pezzo di una casa. T in blocchi dal centro del lotto. Mode: 0 fermo, 1 gira attorno alla sua x, 2 l'occhio che guarda, 3 dondola, 4 respira, 5 e 6 le palpebre. */
		struct FPart { int16 Name; float T[3], Q[4], S[3]; uint8 Mode; float Speed; };
#include "Terra/EyeTownDressData.inl"
		constexpr int32 NumNames = UE_ARRAY_COUNT(PieceName);
		constexpr float BlockCm = 50.f;

		int32 Slot(const FSite& S) { return FMath::Min<int32>(S.Style, 2) * 5 + FMath::Clamp(S.K + 1, 0, 4); }
		FTransform Local(const FPart& P) { return FTransform(FQuat(P.Q[0], P.Q[1], P.Q[2], P.Q[3]), FVector(P.T[0], P.T[1], P.T[2]) * BlockCm, FVector(P.S[0], P.S[1], P.S[2])); }

		FCriticalSection Gate;
		TMap<FIntVector, FSite> Marks;
		TMap<int32, FPlanPtr> Plans;       // solo sul game thread
		TMap<int32, UE::Tasks::TTask<FPlanPtr>> Baking;

		/** La prova delle porte: una persona (2 blocchi per 2, alta 4, sale un gradino per volta) arriva da From alla sala? Side: +1 o -1, da che parte del palazzo puo' stare (cosi' la porta davanti non aiuta quella dietro). */
		bool Walk(uint8 Style, const FVector2f& From, const FIntVector& To, int32 Side, int32& Steps)
		{
			const int32 N = 128, Z0 = 20, H = Z0 + TownHeight(Style, -1) + 4;
			TBitArray<> Solid(false, N * N * H), Seen(false, N * N * H);
			TArray<uint8> Out;
			for (int32 cy = 0; cy < N; cy += ChunkSize) for (int32 cx = 0; cx < N; cx += ChunkSize)
			{
				Out.Reset(); Out.SetNumZeroed(ChunkSize * ChunkSize * WorldHeight);
				FStamp St{ Out.GetData(), cx, cy };
				FSculptor S{ St, FVector3f(N / 2, N / 2, (float)Z0), 0, 1u };
				S.Vol(FVector3f(-64.f, -64.f, 0.f), FVector3f(64.f, 64.f, 1.f), [](const FVector3f& L) -> uint8 { return L.Z < 1.f ? (uint8)Concrete : (uint8)0; });
				TownBlocks(S, PaletteOf(Style, 0), Style, -1, true);
				for (int32 z = 0; z < H; ++z) for (int32 y = 0; y < ChunkSize; ++y) for (int32 x = 0; x < ChunkSize; ++x) { if (Out[Idx(x, y, z)]) { Solid[(z * N + cy + y) * N + cx + x] = true; } }
			}
			auto At = [&](int32 x, int32 y, int32 z) { return (z * N + y) * N + x; };
			auto Fits = [&](int32 x, int32 y, int32 z)
			{
				if (x < 1 || y < 1 || z < 1 || x > N - 3 || y > N - 3 || z > H - 6) { return false; }
				bool bFloor = false;
				for (int32 b = 0; b < 2; ++b) for (int32 a = 0; a < 2; ++a) { bFloor |= Solid[At(x + a, y + b, z - 1)]; for (int32 c = 0; c < 4; ++c) { if (Solid[At(x + a, y + b, z + c)]) { return false; } } }
				return bFloor;
			};
			TArray<FIntVector> Q;
			const FIntVector A(N / 2 + FMath::RoundToInt(From.X), N / 2 + FMath::RoundToInt(From.Y), Z0 + 1);
			Steps = 0;
			for (int32 z = 0; z < 4 && !Q.Num(); ++z) { if (Fits(A.X, A.Y, A.Z + z)) { Q.Add(FIntVector(A.X, A.Y, A.Z + z)); } }
			for (int32 i = 0; i < Q.Num(); ++i)
			{
				const FIntVector V = Q[i];
				Steps = i;
				if (FMath::Abs(V.X - N / 2 - To.X) < 3 && FMath::Abs(V.Y - N / 2 - To.Y) < 3 && FMath::Abs(V.Z - Z0 - To.Z) < 3) { return true; }
				for (const FIntPoint& M : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) }) for (int32 dz = 1; dz >= -3; --dz)
				{
					const FIntVector B(V.X + M.X, V.Y + M.Y, V.Z + dz);
					if ((B.X - N / 2) * Side < -14 || !Fits(B.X, B.Y, B.Z)) { continue; }
					if (!Seen[At(B.X, B.Y, B.Z)]) { Seen[At(B.X, B.Y, B.Z)] = true; Q.Add(B); }
					break;
				}
			}
			return false;
		}

		/** I blocchi della casa rifatti da soli, in un mondo vuoto, e per ogni pezzo quali copre. */
		FPlanPtr Bake(const FSite& Si)
		{
			const int32 N = Si.K < 0 ? 128 : 64, Z0 = 20, H = Z0 + TownHeight(Si.Style, Si.K) + 4;
			const FVector3f Fr(FMath::Frac(Si.O.X), FMath::Frac(Si.O.Y), 0.f);
			TBitArray<> Solid(false, N * N * H);
			TArray<uint8> Out;
			const FPalette Pal = PaletteOf(Si.Style, 0);
			for (int32 cy = 0; cy < N; cy += ChunkSize) for (int32 cx = 0; cx < N; cx += ChunkSize)
			{
				Out.Reset(); Out.SetNumZeroed(ChunkSize * ChunkSize * WorldHeight);
				FStamp St{ Out.GetData(), cx, cy };
				FSculptor S{ St, FVector3f(N / 2 + Fr.X, N / 2 + Fr.Y, (float)Z0), Si.Turn, 1u };
				TownBlocks(S, Pal, Si.Style, Si.K, true);
				for (int32 z = 0; z < H; ++z) for (int32 y = 0; y < ChunkSize; ++y) for (int32 x = 0; x < ChunkSize; ++x) { if (Out[Idx(x, y, z)]) { Solid[(z * N + cy + y) * N + cx + x] = true; } }
			}
			auto Has = [&](const FIntVector& V) { return V.X >= 0 && V.Y >= 0 && V.Z >= 0 && V.X < N && V.Y < N && V.Z < H && Solid[(V.Z * N + V.Y) * N + V.X]; };
			TSharedRef<FPlan, ESPMode::ThreadSafe> R = MakeShared<FPlan, ESPMode::ThreadSafe>();
			const FTransform Spin(FRotator(0.f, 90.f * Si.Turn, 0.f), FVector(N / 2 + Fr.X, N / 2 + Fr.Y, Z0) * BlockCm);
			const int32 Sl = Slot(Si);
			for (int32 i = PartFirst[Sl]; i < PartFirst[Sl + 1]; ++i)
			{
				const FTransform X = Local(Parts[i]) * Spin;
				TSet<FIntVector> Set;
				for (int32 k = PieceFirst[Parts[i].Name]; k < PieceFirst[Parts[i].Name + 1]; ++k)
				{
					const FVector W = X.TransformPosition(FVector(PiecePts[k][0], PiecePts[k][1], PiecePts[k][2]) * 25.0) / BlockCm;
					const FIntVector V(FMath::FloorToInt(W.X), FMath::FloorToInt(W.Y), FMath::FloorToInt(W.Z));
					if (Has(V)) { Set.Add(V); continue; }
					// la pelle sta un po' fuori dai suoi blocchi: il piu' vicino
					float Best = 4.f; FIntVector At(-1);
					for (int32 z = -2; z <= 2; ++z) for (int32 y = -2; y <= 2; ++y) for (int32 x = -2; x <= 2; ++x)
					{
						const FIntVector Q = V + FIntVector(x, y, z); const float D = (float)FVector::DistSquared(FVector(Q) + 0.5, W);
						if (D < Best && Has(Q)) { Best = D; At = Q; }
					}
					if (At.X >= 0) { Set.Add(At); }
				}
				TArray<FIntVector>& L = R->Cells.AddDefaulted_GetRef();
				for (const FIntVector& V : Set) { L.Add(V - FIntVector(N / 2, N / 2, Z0)); }
			}
			return R;
		}

		int32 KeyOf(const FSite& S) { return Slot(S) | (S.Turn & 3) << 4 | (FMath::Frac(S.O.X) > 0.25f ? 64 : 0) | (FMath::Frac(S.O.Y) > 0.25f ? 128 : 0); }
		/** Il progetto di questa casa; vuoto finche' l'altro thread non ha finito. */
		FPlanPtr PlanOf(const FSite& S)
		{
			const int32 Key = KeyOf(S);
			if (const FPlanPtr* P = Plans.Find(Key)) { return *P; }
			if (UE::Tasks::TTask<FPlanPtr>* T = Baking.Find(Key))
			{
				if (!T->IsCompleted()) { return nullptr; }
				const FPlanPtr P = T->GetResult();
				Plans.Add(Key, P); Baking.Remove(Key);
				return P;
			}
			if (Baking.Num() < 2) { Baking.Add(Key, UE::Tasks::Launch(TEXT("EyeTownPlan"), [S]() { return Bake(S); }, UE::Tasks::ETaskPriority::BackgroundNormal)); }
			return nullptr;
		}
	}

	void Mark(uint8 Style, int32 K, const FVector3f& O, int32 Turn)
	{
		FSite S; S.O = O; S.Style = Style; S.K = (int8)K; S.Turn = (uint8)(Turn & 3);
		const FIntVector Key(FMath::FloorToInt(O.X), FMath::FloorToInt(O.Y), FMath::FloorToInt(O.Z));
		FScopeLock L(&Gate);
		if (const FSite* Old = Marks.Find(Key)) { if (*Old == S) { return; } }
		Marks.Add(Key, S);
	}

	int32 Check()
	{
		int32 Bad = 0;
		for (int32 s = 0; s < 3; ++s) for (int32 k = -1; k < 4; ++k)
		{
			FSite S; S.Style = (uint8)s; S.K = (int8)k; S.Turn = 2; S.O = FVector3f(0.5f, 0.f, 0.f);
			const double T0 = FPlatformTime::Seconds();
			const FPlanPtr P = Bake(S);
			const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
			int32 Cells = 0, Most = 0, None = 0;
			FString Names;
			for (int32 i = 0; i < P->Cells.Num(); ++i)
			{
				const FPart& Pa = Parts[PartFirst[Slot(S)] + i];
				const int32 N = P->Cells[i].Num();
				Cells += N; Most = FMath::Max(Most, N);
				const bool bMesh = EyeAssets::CloseBody(PieceName[Pa.Name]) != nullptr;
				if (!N || !bMesh) { ++None; if (!Names.Contains(PieceName[Pa.Name])) { Names += FString(TEXT(" ")) + PieceName[Pa.Name] + (bMesh ? TEXT("(senza blocchi)") : TEXT("(MANCA)")); } }
			}
			Bad += None;
			UE_LOG(LogTemp, Display, TEXT("EyeCitta: stile %d casa %d: %d pezzi, %d blocchi guardati (il piu' grande %d), preparata in %.0f ms, %s%s"), s, k, P->Cells.Num(), Cells, Most, Ms, None ? TEXT("SBAGLIATO:") : TEXT("OK"), *Names);
		}
		struct FDoor { uint8 Style; const TCHAR* Name; FVector2f From; FIntVector To; int32 Side; };
		static const FDoor Doors[] = {
			{ 0, TEXT("davanti"), { 55.f, 0.f }, { 14, 0, 1 }, 1 }, { 0, TEXT("sala delle turbine, destra"), { 30.f, 36.f }, { 0, 14, 1 }, 1 }, { 0, TEXT("sala delle turbine, sinistra"), { 30.f, -36.f }, { 0, -14, 1 }, 1 },
			{ 1, TEXT("davanti"), { 60.f, 0.f }, { 10, 0, 18 }, 1 }, { 1, TEXT("dietro"), { -60.f, 0.f }, { -10, 0, 18 }, -1 },
			{ 2, TEXT("davanti"), { 50.f, 0.f }, { 14, 0, 1 }, 1 }, { 2, TEXT("dietro"), { -50.f, 0.f }, { -14, 0, 1 }, -1 } };
		for (const FDoor& D : Doors)
		{
			int32 Steps = 0;
			const bool bOk = Walk(D.Style, D.From, D.To, D.Side, Steps);
			Bad += !bOk;
			UE_LOG(LogTemp, Display, TEXT("EyeCitta: palazzo %d, si entra %s: %s (%d posti guardati)"), D.Style, D.Name, bOk ? TEXT("OK") : TEXT("SBAGLIATO"), Steps);
		}
		return Bad;
	}
}

using namespace EyeTown;

namespace
{
	constexpr float SuitIn = 21000.f, SuitOut = 25000.f, NearBy = 7000.f, ShadeIn = 6500.f;
	constexpr int32 LookNew = 3000, LookNear = 900, LookFar = 400;   // blocchi guardati a ogni fotogramma
	/** Fin dove (cm) si vede muovere: oltre, il pezzo resta una copia ferma. */
	float LiveAt(uint8 Mode) { switch (Mode) { case 1: return 12000.f; case 2: case 5: case 6: return 16000.f; case 3: return 7000.f; case 4: return 4000.f; default: return 0.f; } }
}

void UEyeTownDress::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FScopeLock L(&Gate);
	Marks.Reset();   // un mondo nuovo: le case vecchie non ci sono piu'
}

FString UEyeTownDress::Count() const
{
	int32 On = 0, Own = 0, Down = 0, Wait = 0, Bare = 0;
	for (const auto& It : Suits) { int32 Up = 0; for (const FPiece& P : It.Value->Pieces) { Up += P.State != EState::Fallen; } Bare += !Up; }
	for (const auto& It : Suits) { for (const FPiece& P : It.Value->Pieces) { On += P.State == EState::On; Own += P.Own.IsValid(); Down += P.State == EState::Fallen; Wait += P.State == EState::Unseen; } }
	return FString::Printf(TEXT("%d case (%d senza niente), %d pezzi montati (%d a se'), %d non montati, %d ancora da guardare"), Suits.Num(), Bare, On, Own, Down, Wait);
}

void UEyeTownDress::Weigh(int32 Mode)
{
	bStill = Mode == 3;
	if (!Rack) { return; }
	TInlineComponentArray<UStaticMeshComponent*> All(Rack);
	for (UStaticMeshComponent* C : All) { C->SetVisibility(Mode < 2); const int32 At = Copies.IndexOfByPredicate([C](const TObjectPtr<UInstancedStaticMeshComponent>& O) { return O.Get() == C; }); C->SetCastShadow(Mode == 0 && At < NumNames * 2); }
}

/** Il mucchio di un pezzo. I pezzi specchiati (scala negativa) stanno in un mucchio loro, specchiato tutto intero: il motore sceglie il verso delle facce per componente, non per copia. */
static int32 RackOf(const FTransform& X, int32 Name) { return Name + (X.GetDeterminant() < 0.f ? NumNames : 0); }

UInstancedStaticMeshComponent* UEyeTownDress::CopiesOf(int32 Which)
{
	const int32 Name = Which % NumNames;
	const bool bMirror = (Which / NumNames) & 1, bShade = Which < NumNames * 2;
	if (!Rack)
	{
		FActorSpawnParameters Sp; Sp.ObjectFlags |= RF_Transient;
		Rack = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Sp);
		if (!Rack) { return nullptr; }
		USceneComponent* Root = NewObject<USceneComponent>(Rack);
		Rack->SetRootComponent(Root);
		Root->RegisterComponent();
		Copies.SetNum(NumNames * 4);
	}
	if (!Copies[Which])
	{
		UStaticMesh* SM = EyeAssets::CloseBody(PieceName[Name]);
		if (!SM) { return nullptr; }
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(Rack);
		C->SetupAttachment(Rack->GetRootComponent());
		C->SetStaticMesh(SM);
		if (bMirror) { C->SetRelativeScale3D(FVector(1.f, -1.f, 1.f)); }
		C->SetCastShadow(bShade);
		C->SetAffectDynamicIndirectLighting(false);   // la luce che rimbalza la fanno i cubi sotto: il motore rifotografava 300 pezzi per volta, 22-45 millesimi a fotogramma
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // solidi sono i blocchi sotto
		C->SetMobility(EComponentMobility::Movable);
		C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;   // la curva del pianeta (nel materiale) non deve far rifare le ombre a ogni fotogramma
		C->RegisterComponent();
		Copies[Which] = C;
	}
	return Copies[Which];
}

void UEyeTownDress::Hide(FPiece& P)
{
	if (P.Id.IsValid()) { if (UInstancedStaticMeshComponent* C = Copies.IsValidIndex(P.Rk) ? Copies[P.Rk].Get() : nullptr) { C->RemoveInstanceById(P.Id); } P.Id = FPrimitiveInstanceId(); }
	if (UStaticMeshComponent* C = P.Own.Get()) { C->DestroyComponent(); }
	P.Own = nullptr;
}

/** Mette il pezzo nel modo giusto: copia nel mucchio se e' sano e fermo, componente suo se si muove qui vicino o ha dei buchi. */
void UEyeTownDress::Show(FSuit& S, FPiece& P)
{
	const FPart& Pa = Parts[P.Part];
	const bool bOwn = P.NumLost > 0 || (Pa.Mode && FVector::DistSquared(P.X.GetLocation(), View) < FMath::Square(LiveAt(Pa.Mode) * (P.Own.IsValid() ? 1.15f : 1.f)));
	const int32 Rk = RackOf(P.X, Pa.Name) + (S.bShade ? 0 : NumNames * 2);
	if (bOwn ? P.Own.IsValid() : P.Id.IsValid() && P.Rk == Rk) { return; }
	UInstancedStaticMeshComponent* Many = CopiesOf(Rk);
	if (!Many) { return; }
	Hide(P);
	P.Rk = Rk;
	if (!bOwn) { P.Id = Many->AddInstanceById(FTransform(P.X.ToMatrixWithScale() * Many->GetComponentTransform().ToMatrixWithScale().Inverse()), false); return; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Rack);
	C->SetupAttachment(Rack->GetRootComponent());
	C->SetStaticMesh(Many->GetStaticMesh());
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetAffectDynamicIndirectLighting(false);
	C->SetWorldTransform(P.X);
	C->ShadowCacheInvalidationBehavior = EShadowCacheInvalidationBehavior::Rigid;
	C->RegisterComponent();
	P.Own = C;
}

void UEyeTownDress::Drop(FSuit& S)
{
	for (FPiece& P : S.Pieces) { Hide(P); }
}

void UEyeTownDress::Scan(AEyeVoxelWorld* W)
{
	for (auto It = Suits.CreateIterator(); It; ++It)
	{
		FSuit& S = *It.Value();
		S.Dist = (float)FVector::Dist2D(S.At, View);
		bool bKeep = S.Dist < SuitOut && !W->IsSuspended() && W->IsGeneratedAt(S.At);
		if (bKeep) { FScopeLock L(&Gate); const FSite* M = Marks.Find(It.Key()); bKeep = M && *M == S.Site; }
		if (!bKeep) { Drop(S); It.RemoveCurrent(); }
	}
	if (!W->IsSuspended())
	{
		TArray<TPair<FIntVector, FSite>> New;
		{
			FScopeLock L(&Gate);
			for (const auto& M : Marks) { if (!Suits.Contains(M.Key) && FVector::DistSquared2D(FVector(M.Value.O) * BlockCm, View) < FMath::Square(SuitIn)) { New.Add(M); } }
		}
		New.Sort([this](const TPair<FIntVector, FSite>& X, const TPair<FIntVector, FSite>& Y) { return FVector::DistSquared2D(FVector(X.Value.O) * BlockCm, View) < FVector::DistSquared2D(FVector(Y.Value.O) * BlockCm, View); });
		int32 Left = 4;
		for (const auto& M : New)
		{
			const FVector At = FVector(M.Value.O) * BlockCm;
			if (!W->IsGeneratedAt(At)) { continue; }
			const FPlanPtr Plan = PlanOf(M.Value);
			if (!Plan) { continue; }
			TSharedPtr<FSuit> S = MakeShared<FSuit>();
			S->Site = M.Value; S->Plan = Plan; S->O = M.Key; S->At = At; S->Dist = (float)FVector::Dist2D(At, View);
			S->bShade = S->Dist < ShadeIn + (M.Value.K < 0 ? 2600.f : 0.f);
			const FTransform Spin(FRotator(0.f, 90.f * M.Value.Turn, 0.f), At);
			const int32 Sl = Slot(M.Value);
			S->Pieces.SetNum(PartFirst[Sl + 1] - PartFirst[Sl]);
			S->Unseen = S->Pieces.Num();
			for (int32 i = 0; i < S->Pieces.Num(); ++i) { FPiece& P = S->Pieces[i]; P.Part = PartFirst[Sl] + i; P.X = Local(Parts[P.Part]) * Spin; P.Lost.Init(false, Plan->Cells[i].Num()); }
			Suits.Add(M.Key, S);
			if (--Left <= 0) { break; }
		}
	}
	Near.Reset(); Far.Reset();
	for (const auto& It : Suits)
	{
		const float Wide = It.Value->Site.K < 0 ? 2600.f : 1200.f;
		(It.Value->Dist < NearBy + Wide ? Near : Far).Add(It.Value);
		// l'ombra dei modelli si accende avvicinandosi e si spegne allontanandosi (con un po' di gioco, per non andare avanti e indietro)
		const bool bShade = It.Value->Dist < ShadeIn + (It.Value->Site.K < 0 ? 2600.f : 0.f) + (It.Value->bShade ? 1500.f : 0.f);
		if (bShade != It.Value->bShade) { It.Value->bShade = bShade; for (FPiece& P : It.Value->Pieces) { if (P.State == EState::On && P.Id.IsValid()) { Show(*It.Value, P); } } }
		// chi si muove passa da copia a pezzo suo quando ci si avvicina, e torna copia quando ci si allontana
		if (It.Value->Dist < 19000.f) { for (FPiece& P : It.Value->Pieces) { if (Parts[P.Part].Mode && P.State == EState::On) { Show(*It.Value, P); } } }
	}
}

int32 UEyeTownDress::Watch(AEyeVoxelWorld* W, FSuit& S, FPiece& P, int32 Index)
{
	const TArray<FIntVector>& Cells = S.Plan->Cells[Index];
	if (!Cells.Num()) { if (P.State == EState::Unseen) { P.State = EState::On; --S.Unseen; Show(S, P); } return 1; }
	int32 Gone = 0, New = 0;
	FVector Hole[6];
	const bool bFirst = P.State == EState::Unseen;
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		const uint8 T = W->GetVoxel(S.O + Cells[i]);
		if (T == 255) { return Cells.Num(); }   // non ancora caricato
		const bool bLost = (T & 0x7F) == EyeTerra::Air;
		Gone += bLost;
		if (bLost && !P.Lost[i])
		{
			const FVector H = (FVector(S.O + Cells[i]) + 0.5) * EyeTerra::VoxelSize;
			bool bFree = New < 6;
			for (int32 k = 0; k < New && bFree; ++k) { bFree = FVector::DistSquared(H, Hole[k]) > 90.0 * 90.0; }   // una bomba: pochi buchi, non sessanta
			if (bFree) { Hole[New++] = H; }
			P.Lost[i] = true;
		}
		else if (!bLost && P.Lost[i]) { P.Lost[i] = false; }
	}
	const float Share = 1.f - Gone / (float)Cells.Num();
	const int32 Was = P.NumLost;
	P.NumLost = Gone;
	if (bFirst) { --S.Unseen; }
	if (P.State != EState::On)
	{
		if (Share < (bFirst ? 0.72f : 0.94f)) { if (bFirst) { P.State = EState::Fallen; } return Cells.Num(); }
		P.State = EState::On;
		Show(S, P);
	}
	else if (Share < 0.62f)
	{
		// troppi blocchi in meno: il pezzo crolla, e i blocchi nascosti che copriva non restano a fermare la gente
		const FBoxSphereBounds Bo = EyeAssets::CloseBody(PieceName[Parts[P.Part].Name]) ? EyeAssets::CloseBody(PieceName[Parts[P.Part].Name])->GetBounds().TransformBy(P.X) : FBoxSphereBounds(P.X.GetLocation(), FVector(100.f), 100.f);
		P.State = EState::Fallen;
		Hide(P);
		TArray<FIntVector> Hulls;
		for (const FIntVector& V : Cells) { if ((W->GetVoxel(S.O + V) & 0x7F) == EyeTerra::HiddenHull) { Hulls.Add(S.O + V); } }
		if (Hulls.Num()) { W->ShowHulls(Hulls, false); }
		const FLinearColor Col = S.Site.Style == 1 ? FLinearColor(0.42f, 0.41f, 0.40f) : (S.Site.Style == 2 ? FLinearColor(0.085f, 0.055f, 0.038f) : FLinearColor(0.09f, 0.07f, 0.06f));
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(Bo.Origin, Col, FMath::Clamp(FMath::RoundToInt(Bo.SphereRadius * 0.06f), 8, 30), FVector(0.f, 0.f, 120.f), 420.f, FMath::Clamp(Bo.SphereRadius * 0.07f, 9.f, 30.f));
			FX->Smoke(Bo.Origin, 2, FMath::Min(320.f, Bo.SphereRadius * 0.6f), Col * 0.6f, 3.5f, 40.f);
		}
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play(TEXT("block_break"), Bo.Origin, 1.f, 0.6f, 6000.f); }
		return Cells.Num();
	}
	if (Gone != Was)
	{
		Show(S, P);
		if (UStaticMeshComponent* C = P.Own.Get())
		{
			if (Gone < Was) { EyeCarve::Heal(C); }
			for (int32 k = 0; k < New; ++k) { EyeCarve::Hit(C, Hole[k], 62.f); }
		}
	}
	return Cells.Num();
}

void UEyeTownDress::Move(FSuit& S, float Dt)
{
	for (FPiece& P : S.Pieces)
	{
		const FPart& Pa = Parts[P.Part];
		UStaticMeshComponent* C = Pa.Mode ? P.Own.Get() : nullptr;
		if (!C) { continue; }
		const float Ph = (P.Part * 37 % 64) * 0.1f + (S.O.X + S.O.Y) * 0.07f;
		switch (Pa.Mode)
		{
		case 1: C->SetWorldTransform(FTransform(FQuat(FVector::ForwardVector, FMath::DegreesToRadians(FMath::Fmod(Clock * Pa.Speed, 360.f)))) * P.X); break;
		case 2:
		{
			// guarda chi gli sta davanti, a scatti come un occhio vero; se non c'e' nessuno vaga
			const FVector To = View - P.X.GetLocation(), Fwd = P.X.GetUnitAxis(EAxis::X);
			const float Beat = Clock * 0.7f + Ph, Jump = FMath::FloorToFloat(Beat);
			FVector Dir = To.GetSafeNormal();
			if ((Dir | Fwd) < 0.1f || To.SizeSquared() > FMath::Square(16000.0)) { Dir = (Fwd + P.X.GetUnitAxis(EAxis::Y) * 0.45 * FMath::Sin(Jump * 2.3f) + FVector(0.0, 0.0, 0.22 * FMath::Sin(Jump * 3.7f) - 0.15)).GetSafeNormal(); }
			else { Dir = (Dir + P.X.GetUnitAxis(EAxis::Y) * 0.03 * FMath::Sin(Jump * 5.1f)).GetSafeNormal(); }
			const float Off = FMath::Acos(FMath::Clamp((float)(Dir | Fwd), -1.f, 1.f)), Max = 0.62f;
			if (Off > Max) { Dir = FMath::Lerp(Fwd, Dir, Max / Off).GetSafeNormal(); }
			const FQuat Want = FQuat::FindBetweenNormals(Fwd, Dir) * P.X.GetRotation();
			C->SetWorldRotation(FQuat::Slerp(C->GetComponentQuat(), Want, FMath::Min(1.f, Dt * 7.f)));
			break;
		}
		case 3: C->SetWorldTransform(FTransform(FQuat(FVector::RightVector, 0.040f * FMath::Sin(Clock * Pa.Speed * 2.6f + Ph)) * FQuat(FVector::ForwardVector, 0.026f * FMath::Sin(Clock * Pa.Speed * 1.9f + Ph * 1.7f))) * P.X); break;
		case 4: { const float K = FMath::Sin(Clock * Pa.Speed * 2.4f + Ph), Kk = K * FMath::Abs(K); C->SetWorldTransform(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1.f + 0.13f * Kk, 1.f + 0.035f * Kk, 1.f + 0.035f * Kk)) * P.X); break; }
		default:
		{
			// le palpebre: ogni tanto l'Occhio le chiude un attimo
			const float T = FMath::Fmod(Clock + (S.O.X & 7), 6.5f), Shut = FMath::Max(FMath::Exp(-FMath::Square((T - 0.30f) / 0.13f)), 0.10f + 0.05f * FMath::Sin(Clock * 0.6f));
			C->SetWorldTransform(FTransform(FQuat(FVector::RightVector, FMath::DegreesToRadians(29.f * Shut))) * P.X);
			break;
		}
		}
	}
}

void EyeTownTour(UWorld* World, float Dt);   // la prova (Terra/EyeTownTour.cpp)

void UEyeTownDress::Tick(float Dt)
{
	Super::Tick(Dt);
	EyeTownTour(GetWorld(), Dt);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	static const bool bOff = FParse::Param(FCommandLine::Get(), TEXT("EyeSenzaVeste"));
	if (!W || bOff || GetWorld()->GetNetMode() == NM_DedicatedServer) { return; }
	static const bool bCheck = FParse::Param(FCommandLine::Get(), TEXT("EyeCittaProva"));
	if (bCheck) { static bool bDone = false; if (!bDone) { bDone = true; const int32 Bad = EyeTown::Check(); UE_LOG(LogTemp, Display, TEXT("EyeCitta: controllo finito, %d errori"), Bad); } }
	if (bStill) { return; }
	Clock += Dt;
	ScanT -= Dt;
	if (ScanT <= 0.f)
	{
		ScanT = 0.25f;
		if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) { FRotator R; PC->GetPlayerViewPoint(View, R); Scan(W); }
		if (bCheck) { static int32 N = 0; if (++N % 40 == 0) { UE_LOG(LogTemp, Display, TEXT("EyeCitta: %s"), *Count()); } }
	}
	else if (const APlayerController* PC = GetWorld()->GetFirstPlayerController()) { FRotator R; PC->GetPlayerViewPoint(View, R); }
	int32 LeftNew = LookNew;
	auto Round = [&](TArray<TWeakPtr<FSuit>>& L, int32& At, int32 Left)
	{
		// prima i pezzi mai guardati (la casa appena arrivata si veste subito), poi un giro continuo
		for (const TWeakPtr<FSuit>& Q : L)
		{
			const TSharedPtr<FSuit> S = Q.Pin();
			if (!S || S->Unseen <= 0) { continue; }
			for (int32 i = 0; i < S->Pieces.Num() && LeftNew > 0; ++i) { if (S->Pieces[i].State == EState::Unseen) { LeftNew -= Watch(W, *S, S->Pieces[i], i); } }
		}
		for (int32 k = 0; k < 64 && Left > 0 && L.Num(); ++k)
		{
			At = (At + 1) % L.Num();
			const TSharedPtr<FSuit> S = L[At].Pin();
			for (int32 i = 0; S && i < 6 && S->Pieces.Num(); ++i) { S->Next = (S->Next + 1) % S->Pieces.Num(); if (S->Pieces[S->Next].State != EState::Unseen) { Left -= Watch(W, *S, S->Pieces[S->Next], S->Next); } }
		}
	};
	Round(Near, NearAt, LookNear);
	Round(Far, FarAt, LookFar);
	for (const auto& It : Suits) { if (It.Value->Dist < 19000.f) { Move(*It.Value, Dt); } }
}
