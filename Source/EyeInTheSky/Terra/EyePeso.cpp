// EYE IN THE SKY - (Claude di Manu) -EyePeso: QUANTO PESA IL GIOCO, e quanto ci mette il mondo a comparire. Funziona anche nell'exe vero.
//   arrivo  : si compare in mezzo alla citta' di casa. Dopo quanto e' tutto disegnato?
//   fermo   : otto secondi fermi in strada
//   corsa   : venti secondi a 30 m/s (un'auto): il mondo sta dietro? fin dove si vede?
//   volo    : dodici secondi a 60 m/s, a 45 metri
// Alla fine Saved/EyePeso.txt. "scatti" = fotogrammi oltre 50 millesimi.
// Con -EyePesoDa=<secondi> non si muove niente: da quel momento guarda per mezzo minuto quello che succede (una battaglia) e scrive.
#include "Components/PrimitiveComponent.h"
#include "DynamicRHI.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
#include "UnrealClient.h"

namespace
{
	struct FLeg
	{
		TArray<float> Ms;
		double GT = 0, RT = 0, RHI = 0, GPU = 0, Drawn = 0;
		float DrawnMin = 1e9f;
		void Reset() { *this = FLeg(); }
		void Add(float Dt, float D)
		{
			Ms.Add(Dt * 1000.f);
			GT += FPlatformTime::ToMilliseconds(GGameThreadTime);
			RT += FPlatformTime::ToMilliseconds(GRenderThreadTime);
			RHI += FPlatformTime::ToMilliseconds(GRHIThreadTime);
			GPU += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
			Drawn += D;
			DrawnMin = FMath::Min(DrawnMin, D);
		}
		FString Say(const TCHAR* Name)
		{
			if (!Ms.Num()) { return FString::Printf(TEXT("%-8s niente\r\n"), Name); }
			TArray<float> S = Ms;
			S.Sort();
			double Sum = 0;
			int32 Bad = 0;
			for (float M : S) { Sum += M; Bad += M > 50.f; }
			const int32 N = S.Num();
			FTextureMemoryStats Tex;
			RHIGetTextureMemoryStats(Tex);
			return FString::Printf(TEXT("%-8s fps %.0f | fotogramma medio %.1f ms, 99%% %.1f, peggiore %.0f, scatti %d su %d | gioco %.1f disegno %.1f rhi %.1f scheda %.1f | si vede fino a %.0f m (minimo %.0f) | RAM %d MB | shader in preparazione %u\r\n"),
				Name, 1000.0 * N / Sum, Sum / N, S[FMath::Min(N - 1, N * 99 / 100)], S.Last(), Bad, N, GT / N, RT / N, RHI / N, GPU / N, Drawn / N / 100.0, DrawnMin / 100.f,
				(int32)(FPlatformMemory::GetStats().UsedPhysical / 1048576), PipelineStateCache::NumActivePrecacheRequests());
		}
	};
}

/** Chi si muove da un fotogramma all'altro, contato per attore e tipo di pezzo (nascosto o no). Due chiamate in due fotogrammi. */
static void Conta(UWorld* W, bool bFirst)
{
	static TMap<TWeakObjectPtr<USceneComponent>, FTransform> Was;
	struct FCount { int32 All = 0, Moved = 0, Hidden = 0, Body = 0; TSet<AActor*> Of; };
	TMap<FString, FCount> By;
	if (bFirst) { Was.Reset(); }
	for (TActorIterator<AActor> It(W); It; ++It)
	{
		TInlineComponentArray<USceneComponent*> Cs(*It);
		for (USceneComponent* C : Cs)
		{
			if (bFirst) { Was.Add(C, C->GetComponentTransform()); continue; }
			// il giocatore, ramo per ramo: chi si porta dietro tanti pezzi
			if (It->IsA<AEyeSurvivor>() && C->GetAttachParent() && C->GetNumChildrenComponents() > 0)
			{
				TArray<USceneComponent*> All;
				C->GetChildrenComponents(true, All);
				if (All.Num() >= 25) { UE_LOG(LogTemp, Display, TEXT("EyeConta: ramo %s <- %s: %d pezzi, %s, dorme %d"), *C->GetName(), *C->GetAttachParent()->GetName(), All.Num(), C->IsVisible() ? TEXT("si vede") : TEXT("nascosto"), C->IsUsingAbsoluteLocation() ? 1 : 0); }
			}
			FString Tag;
			for (const TCHAR* T : { TEXT("EyeBoxed"), TEXT("EyeModel"), TEXT("EyeDorme") }) { if (C->ComponentHasTag(T)) { Tag += TEXT(" "); Tag += T; } }
			FCount& N = By.FindOrAdd(It->GetClass()->GetName() + TEXT(" ") + C->GetClass()->GetName() + Tag);
			++N.All;
			const FTransform* Old = Was.Find(C);
			if (!Old || Old->Equals(C->GetComponentTransform(), 0.0001)) { continue; }
			++N.Moved;
			N.Of.Add(*It);
			if (!C->IsVisible() || C->bHiddenInGame) { ++N.Hidden; }
			if (const UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(C); Pr && Pr->IsQueryCollisionEnabled()) { ++N.Body; }
		}
	}
	By.ValueSort([](const FCount& A, const FCount& B) { return A.Moved > B.Moved; });
	int32 Rows = 0;
	for (const TPair<FString, FCount>& It : By)
	{
		if (It.Value.Moved > 0 && Rows++ < 24) { UE_LOG(LogTemp, Display, TEXT("EyeConta: %s: %d, mossi %d (di %d attori), nascosti %d, coi colpi %d"), *It.Key, It.Value.All, It.Value.Moved, It.Value.Of.Num(), It.Value.Hidden, It.Value.Body); }
	}
}

void EyePeso(UObject* Ctx)
{
	using namespace EyeTerra;
	UWorld* World = Ctx->GetWorld();
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	FPlace B;
	if (!Me || !W || !W->GetGen().HomeBunker(B)) { return; }
	static int32 Step = 0;
	static double Clock = 0.0, StepT = 0.0, Settled = 0.0;
	static FString Out;
	static FLeg L;
	static FVector At;
	const double Now = FPlatformTime::Seconds();
	const float Dt = Clock > 0.0 ? (float)(Now - Clock) : 0.f;
	Clock = Now;
	StepT += Dt;
	const float Drawn = W->DrawnDistance(Me->GetActorLocation());
	auto Road = [&B](double X, double Y) { return FVector((B.Center.X + X) * VoxelSize, (B.Center.Y + Y) * VoxelSize, 0.0); };
	auto Next = [&](const TCHAR* Name)
	{
		TRACE_END_REGION(Name);
		const FString Line = L.Say(Name);
		UE_LOG(LogTemp, Display, TEXT("EyePeso: %s"), *Line);
		Out += Line;
		FFileHelper::SaveStringToFile(Out, *(FPaths::ProjectSavedDir() / TEXT("EyePeso.txt")));
		L.Reset();
		StepT = 0.0;
		++Step;
	};
	auto Foto = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Peso_%s"), Name), false, false); };
	if (static const float Wait = [] { float V = -1.f; FParse::Value(FCommandLine::Get(), TEXT("EyePesoDa="), V); return V; }(); Wait >= 0.f)
	{
		if (Step == 0 && StepT > Wait) { Step = 1; StepT = 0.0; L.Reset(); }
		else if (Step > 0 && Step < 4 && Dt > 0.f) { L.Add(Dt, Drawn); if (StepT > 10.0) { Next(Step == 1 ? TEXT("guerra1") : (Step == 2 ? TEXT("guerra2") : TEXT("guerra3"))); } }
		return;
	}
	const float Full = (W->LoadRadius - 1.5f) * ChunkSize * VoxelSize;
	switch (Step)
	{
	case 0:   // il gioco e' partito, si salta in citta'
		if (!Me->IsReady() || StepT < 6.0) { return; }
		Out = FString::Printf(TEXT("pronto dopo %.1f s dall'avvio\r\n"), Now - GStartTime);
		At = Road(0, -246);
		At.Z = W->GetGen().Sample(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * VoxelSize + 60.0;
		Me->bScripted = true;
		Me->Teleport(At);
		Me->SetView(-90.f, 2.f);
		StepT = 0.0;
		Settled = 0.0;
		++Step;
		return;
	case 1:   // l'arrivo
	{
		static int32 Shot = 0;
		if (Shot < 5 && StepT > 0.5 * (1 << Shot)) { Foto(*FString::Printf(TEXT("arrivo_%03d"), 50 << Shot)); ++Shot; }
		L.Add(Dt, Drawn);
		if (Settled == 0.0 && Drawn >= Full) { Settled = StepT; }
		if ((Settled > 0.0 && StepT > 9.0) || StepT > 45.0)
		{
			Out += FString::Printf(TEXT("citta' tutta disegnata dopo %.1f s\r\n"), Settled > 0.0 ? Settled : -1.0);
			Next(TEXT("arrivo"));
		}
		return;
	}
	case 2:
	{
		static int32 Count = 0;
		if (StepT < 0.8 && StepT > 0.4 && Count < 2) { Conta(World, Count == 0); ++Count; }
		if (StepT > 1.0) { if (!L.Ms.Num()) { TRACE_BEGIN_REGION(TEXT("fermo")); } L.Add(Dt, Drawn); }
		if (StepT > 9.0) { Foto(TEXT("fermo")); Next(TEXT("fermo")); }
		return;
	}
	case 3:   // la corsa: dritti lungo la strada, all'altezza degli occhi
	case 4:
	{
		const bool bFly = Step == 4;
		if (!L.Ms.Num()) { if (bFly) { TRACE_BEGIN_REGION(TEXT("volo")); } else { TRACE_BEGIN_REGION(TEXT("corsa")); } }
		At += FVector(bFly ? 6000.0 : 0.0, bFly ? 0.0 : -3000.0, 0.0) * FMath::Min(Dt, 0.1f);
		const float G = W->GetGen().Sample(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * VoxelSize;
		At.Z = G + (bFly ? 4500.f : 300.f);
		Me->Teleport(At);
		Me->SetView(bFly ? 0.f : -90.f, bFly ? -12.f : 0.f);
		L.Add(Dt, Drawn);
		static int32 Shot = 0;
		const float When[4] = { 7.f, 15.f, 0.f, 0.f };
		if (!bFly && Shot < 2 && StepT > When[Shot]) { Foto(*FString::Printf(TEXT("corsa_%.0fs"), When[Shot])); ++Shot; }
		if (StepT > (bFly ? 12.0 : 20.0)) { Foto(bFly ? TEXT("volo") : TEXT("corsa_fine")); Next(bFly ? TEXT("volo") : TEXT("corsa")); }
		return;
	}
	case 5:
		if (StepT > 1.0) { ++Step; FGenericPlatformMisc::RequestExit(false); }
		return;
	default: return;
	}
}

/** -EyeCaricaTest: si va di corsa per la citta', poi si salta quattrocento metri piu' in la'; una foto ogni mezzo secondo. Si vede cosa compare tardi. */
void EyeCarica(UObject* Ctx)
{
	using namespace EyeTerra;
	UWorld* World = Ctx->GetWorld();
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	FPlace B;
	if (!Me || !W || !W->GetGen().HomeBunker(B) || !Me->IsReady()) { return; }
	static int32 Step = 0, Shot = 0;
	static float T = 0.f;
	static FVector At;
	T += World->GetDeltaSeconds();
	auto Put = [&]()
	{
		At.Z = W->GetGen().Sample(FMath::FloorToInt(At.X / VoxelSize), FMath::FloorToInt(At.Y / VoxelSize)).Height * VoxelSize + 160.0;
		Me->Teleport(At);
		Me->SetView(-90.f, 3.f);
	};
	if (Step == 0)
	{
		if (T < 8.f) { return; }
		At = FVector((B.Center.X) * VoxelSize, (B.Center.Y - 246.0) * VoxelSize, 0.0);
		Me->bScripted = true;
		Put();
		Step = 1;
		T = -12.f;
	}
	else if (Step == 1)
	{
		if (T < 0.f) { Put(); return; }
		At.Y -= 800.0 * FMath::Min(World->GetDeltaSeconds(), 0.1f);
		Put();
		if (T > Shot * 0.5f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Carica_a_corsa_%02d"), Shot++), false, false); }
		if (Shot >= 12) { Step = 2; T = 0.f; Shot = 0; At.Y -= 40000.0; Put(); }
	}
	else if (Step == 2)
	{
		static const float When[8] = { 0.1f, 0.4f, 0.8f, 1.3f, 2.f, 3.f, 5.f, 8.f };
		Put();
		if (Shot < 8 && T > When[Shot]) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Carica_b_salto_%02d_%.0fdecimi"), Shot, When[Shot] * 10.f), false, false); ++Shot; }
		if (T > 9.5f) { Step = 3; FGenericPlatformMisc::RequestExit(false); }
	}
}
