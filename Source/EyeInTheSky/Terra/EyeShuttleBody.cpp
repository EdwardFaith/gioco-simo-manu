// EYE IN THE SKY - (Claude di Manu) IL CORPO DELLA NAVETTA: vedi EyeShuttleBody.h.
#include "Terra/EyeShuttleBody.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeTerraGen.h"
#include "Core/EyeAssets.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	constexpr int32 Sub = 4;   // quanti cubetti per lato in un blocco da mezzo metro
	struct FBody { float Grain = 12.5f; TMap<FIntVector, UEyeBlockMesh::FCell> Cells[3]; };

	const FBody& Bodies()
	{
		static FBody B;
		static bool bRead = false;
		if (bRead) { return B; }
		bRead = true;
		TArray<uint8> D;
		if (!FFileHelper::LoadFileToArray(D, *(FPaths::ProjectContentDir() / TEXT("Colossi/N.col"))) || D.Num() < 12 || FMemory::Memcmp(D.GetData(), "COL1", 4) != 0)
		{
			UE_LOG(LogTemp, Error, TEXT("EyeShuttle: manca Colossi/N.col"));
			return B;
		}
		int32 At = 4;
		auto Take = [&](void* To, int32 N) { if (At + N > D.Num()) { FMemory::Memzero(To, N); At = D.Num(); return; } FMemory::Memcpy(To, D.GetData() + At, N); At += N; };
		int32 Num = 0;
		Take(&B.Grain, 4);
		Take(&Num, 4);
		for (int32 p = 0; p < Num && p < 3 && At < D.Num(); ++p)
		{
			ANSICHAR Name[17] = {};
			int32 N = 0;
			Take(Name, 16);
			Take(&N, 4);
			TMap<FIntVector, UEyeBlockMesh::FCell>& M = B.Cells[Name[0] == 'R' ? 0 : (Name[0] == 'O' ? 1 : 2)];
			N = FMath::Clamp(N, 0, (D.Num() - At) / 11);
			M.Reserve(N);
			for (int32 i = 0; i < N; ++i)
			{
				int16 P[3]; uint8 C[5];
				Take(P, 6);
				Take(C, 5);
				UEyeBlockMesh::FCell Cell;
				Cell.Color = FLinearColor(C[0] / 255.f, C[1] / 255.f, C[2] / 255.f);   // la potenza la rifa' il materiale
				Cell.Emissive = C[3] / 255.f * 0.45f;
				M.Add(FIntVector(P[0], P[1], P[2]), Cell);
			}
		}
		return B;
	}
}

UEyeBlockMesh* EyeShuttle::Make(AActor* Owner, USceneComponent* Parent, int32 Fac)
{
	Fac = FMath::Clamp(Fac, 0, 2);
	const FBody& B = Bodies();
	UEyeBlockMesh* M = EyeBlocks::NewMesh(Owner, Parent, B.Grain, false);
	M->Cells = B.Cells[Fac];
	static const FLinearColor In[3] = { FLinearColor(0.16f, 0.05f, 0.04f), FLinearColor(0.34f, 0.25f, 0.1f), FLinearColor(0.07f, 0.13f, 0.03f) };
	M->SetShell(EyeAssets::CloseBody(*FString::Printf(TEXT("COL_N_%c"), TEXT("ROV")[Fac])), false, In[Fac], 0.5f);
	M->Remember();
	M->BuildLater();
	return M;
}

void EyeShuttle::Coarse(TMap<FIntVector, uint8>& Out, int32 Fac)
{
	TMap<FIntVector, int32> Full;
	for (const auto& C : Bodies().Cells[FMath::Clamp(Fac, 0, 2)])
	{
		++Full.FindOrAdd(FIntVector(FMath::FloorToInt(C.Key.X / float(Sub)), FMath::FloorToInt(C.Key.Y / float(Sub)), FMath::FloorToInt(C.Key.Z / float(Sub))));
	}
	for (const TPair<FIntVector, int32>& F : Full)
	{
		// la punta di un'ala fuori dalla scatola non conta: la navetta passa dal portellone
		if (F.Key.X < 0 || F.Key.X > 11 || F.Key.Y < 0 || F.Key.Y > 7 || F.Key.Z < 0 || F.Key.Z > 5) { continue; }
		if (F.Value >= (F.Key.Z == 0 ? 4 : 12)) { Out.Add(F.Key, EyeTerra::HiddenHull); }
	}
}

void EyeShuttle::Break(UEyeBlockMesh* M, const TArray<FIntVector>& Gone, bool bFx)
{
	if (!M || !Gone.Num()) { return; }
	const FTransform T = EyeBlocks::Where(M);
	for (const FIntVector& G : Gone) { M->Blast(T.TransformPosition((FVector(G) + FVector(0.5f)) * EyeTerra::VoxelSize), 36.f, bFx); }
}
