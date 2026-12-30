// EYE IN THE SKY - (Claude delle costruzioni) PROVA: GLI INCROCIATORI CHE DIVENTANO CITTA' (Terra/EyeCruiserTown.h).
// -EyeNave=0,1,2 (Seguaci, Fedeli, Fnord): cerca un posto piano, monta la nave, la fotografa in volo, durante la trasformazione e a terra, e misura quanto pesa.
// -EyeNaveTempi=v,0,0.3,1: solo quei momenti (v = in volo). -EyeNavePeso: a ogni momento anche senza la nave. -EyeCityHour=0.4: l'ora.
#include "Terra/EyeCruiserTownTour.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

// il gioco vero (Shipping) non tiene un registro: le prove scrivono anche in Saved/EyeProva.txt
#define NAVE_DICE(Fmt, ...) { const FString Riga = FString::Printf(Fmt, ##__VA_ARGS__); UE_LOG(LogTemp, Display, TEXT("%s"), *Riga); FFileHelper::SaveStringToFile(Riga + LINE_TERMINATOR, *(FPaths::ProjectSavedDir() / TEXT("EyeProva.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); }

using namespace EyeTerra;
static bool NaveThin(uint8 T) { T &= 0x7F; return T == 0 || T == Web || T == Cable || T == Rebar; }
using namespace EyeTerra;

/** Il posto piu' piano qui attorno: un cerchio di Radius cm con poco dislivello. */
FVector UEyeCruiserTownTour::FindFlat(const AEyeVoxelWorld* W, const FVector& Near, float Radius) const
{
	FVector Best = Near; double Least = 1e18;
	for (int32 i = 0; i < 700; ++i)
	{
		const double A = i * 2.399963, D = 9000.0 + 7000.0 * FMath::Sqrt((double)i);
		const FVector C = Near + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 0.0);
		int32 Lo = 9999, Hi = -9999;
		for (int32 k = 0; k < 41 && Hi - Lo < Least + 1; ++k)
		{
			const double B = k * 2.399963, R = Radius * FMath::Sqrt(k / 40.0);
			const int32 H = W->SampleAt(C + FVector(FMath::Cos(B) * R, FMath::Sin(B) * R, 0.0)).Height;
			Lo = FMath::Min(Lo, H); Hi = FMath::Max(Hi, H);
		}
		int32 Town = 0;      // lontano dalle citta': la loro cupola copriva le foto
		for (int32 k = 0; k < 40 && Hi - Lo < Least; ++k) { const double B = k * 2.399963, R = Radius * 2.6 * FMath::Sqrt((k + 1) / 40.0); const EyeTerra::FColumnSample Sm = W->SampleAt(C + FVector(FMath::Cos(B) * R, FMath::Sin(B) * R, 0.0)); Town += Sm.CityWeight > 0.05f ? 20 : (Sm.Urban > 0.3f ? 1 : 0); }
		const double Bad = (Hi - Lo) + (Lo < 40 ? 100.0 : 0.0) + i * 0.004 + Town * 0.5;
		if (Bad < Least) { Least = Bad; Best = FVector(C.X, C.Y, Hi * VoxelSize); }
	}
	NAVE_DICE(TEXT("EyeNave: posto %s, dislivello %.0f blocchi"), *Best.ToCompactString(), Least);
	return Best;
}

void UEyeCruiserTownTour::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bEnd) { return; }
	Clock += Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W || Clock < 14.f) { return; }
	float Hour = 0.4f;
	FParse::Value(FCommandLine::Get(), TEXT("EyeCityHour="), Hour);
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(this)) { Sky->SetTimeOfDay(Hour); }
	static const bool bWeigh = FParse::Param(FCommandLine::Get(), TEXT("EyeNavePeso"));
	if (Styles.Num() == 0)
	{
		FString L; FParse::Value(FCommandLine::Get(), TEXT("EyeNave="), L, false);
		TArray<FString> Bits; L.ParseIntoArray(Bits, TEXT(","));
		for (const FString& B : Bits) { Styles.Add(FCString::Atoi(*B)); }
		if (!FParse::Value(FCommandLine::Get(), TEXT("EyeNaveTempi="), L, false)) { L = TEXT("v,0,0.2,0.35,0.5,0.62,0.74,0.86,1,p"); }
		L.ParseIntoArray(Times, TEXT(","));
		PC->ConsoleCommand(TEXT("r.VSync 0")); PC->ConsoleCommand(TEXT("t.MaxFPS 0")); PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0"));
		if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
		Me->bGodMode = true;
		Me->SetShipEditing(true);
		const FVector Flat = FindFlat(W, Me->GetActorLocation(), 21000.f);
		Site.O = FIntVector(FMath::FloorToInt(Flat.X / VoxelSize), FMath::FloorToInt(Flat.Y / VoxelSize), FMath::RoundToInt(Flat.Z / VoxelSize));
		FParse::Value(FCommandLine::Get(), TEXT("EyeNaveGiro="), Site.Turn);
		Ground = Site.Where();
	}
	if (Cur < 0 || Shot >= Times.Num())
	{
		++Cur; Shot = 0; bBuilt = false; Step = 0; ShotT = 0.f; Frames = 0; Sum = Worst = BuildMs = BuildWorst = 0.0;
		Rig.Clear();
		if (Holder.IsValid()) { Holder->Destroy(); }
		if (Cur >= Styles.Num()) { bEnd = true; NAVE_DICE(TEXT("EyeNave: fine")); FGenericPlatformMisc::RequestExit(false); return; }
		AActor* A = GetWorld()->SpawnActor<AActor>();
		USceneComponent* R = NewObject<USceneComponent>(A);
		A->SetRootComponent(R); R->SetMobility(EComponentMobility::Movable); R->RegisterComponent();
		Holder = A;
		if (LandT >= 0.f) { Site.bHull = false; EyeCruiserTown::Land(W, Site); }   // quella di prima se n'e' andata: resta l'impronta
		LandT = -1.f; bBombed = false;
		if (!Rig.Start(A, R, Styles[Cur])) { UE_LOG(LogTemp, Error, TEXT("EyeNave: SBAGLIATO, la nave %d non parte"), Styles[Cur]); Shot = Times.Num(); return; }
	}
	const int32 St = Styles[Cur];
	if (!bBuilt)
	{
		const double T0 = FPlatformTime::Seconds();
		bBuilt = Rig.Step(0.004);
		const double M = (FPlatformTime::Seconds() - T0) * 1000.0;
		BuildMs += M; BuildWorst = FMath::Max(BuildWorst, M); ++Frames;
		if (bBuilt) { NAVE_DICE(TEXT("EyeNave: %d montata: %d componenti, %d pezzi, %.0f ms in %d fotogrammi (il peggiore %.0f)"), St, Rig.NumComponents(), Rig.Ship->Pieces.Num(), BuildMs, Frames, BuildWorst); Frames = 0; }
		return;
	}
	// le stesse riprese dei filmati (in blocchi)
	static const TArray<FView> Views[3] = {
		{ { -1.f, FVector(700, -760, 300), FVector(20, 0, 190) }, { 0.f, FVector(1010, -420, 380), FVector(120, -120, 260) }, { 0.34f, FVector(960, 60, 380), FVector(0, 0, 150) }, { 0.62f, FVector(900, 330, 330), FVector(0, 0, 84) }, { 1.f, FVector(790, 330, 390), FVector(0, 4, 66) }, { 2.f, FVector(190, 60, 8), FVector(-240, -30, 52) } },
		{ { -1.f, FVector(560, -900, 330), FVector(0, 0, 440) }, { 0.f, FVector(660, -960, 330), FVector(0, 0, 440) }, { 0.28f, FVector(1160, -300, 250), FVector(0, 0, 360) }, { 0.55f, FVector(1130, 180, 270), FVector(0, 0, 320) }, { 0.72f, FVector(1040, 330, 320), FVector(0, 0, 210) }, { 1.f, FVector(850, 330, 400), FVector(0, 0, 84) }, { 2.f, FVector(400, 250, 9), FVector(20, 60, 100) } },
		{ { -1.f, FVector(800, -500, 300), FVector(40, 0, 352) }, { 0.f, FVector(760, -560, 300), FVector(-120, 10, 330) }, { 0.32f, FVector(780, -120, 170), FVector(0, 0, 170) }, { 0.55f, FVector(800, 210, 330), FVector(0, 0, 120) }, { 1.f, FVector(860, 420, 620), FVector(30, 6, 44) }, { 2.f, FVector(294, -82, 8), FVector(150, 20, 66) } } };
	// gli interni, da dentro (come nelle prove dei modelli): i0, i1, i2
	static const FView Inside[3][3] = {
		{ { 0.f, FVector(34, 14, 6), FVector(-4, -2, 13) }, { 0.f, FVector(20, 7, 155.5), FVector(-14, -1, 157) }, { 0.f, FVector(92, 16, 6), FVector(30, 0, 14) } },
		{ { 0.f, FVector(131, 227, 6.5), FVector(35, 250, 11) }, { 0.f, FVector(150, 110, 7), FVector(0, 0, 40) }, { 0.f, FVector(14, -6, 97.5), FVector(-3, 0, 100) } },
		{ { 0.f, FVector(40, -14, 6), FVector(-86, 2, 34) }, { 0.f, FVector(170, 22, 6), FVector(214, 0, 14) }, { 0.f, FVector(92, 150, 8), FVector(74, 98, 9) } } };
	// per le strade e sui tetti: k0, k1, k2
	static const FView Streets[3][3] = {
		{ { 0.f, FVector(25, -246, 77), FVector(62, -196, 82) }, { 0.f, FVector(92, -180, 96), FVector(30, -232, 76) }, { 0.f, FVector(92, -142, 8), FVector(60, -196, 42) } },
		{ { 0.f, FVector(222, -12, 67), FVector(140, 4, 96) }, { 0.f, FVector(352, -34, 40), FVector(250, 6, 46) }, { 0.f, FVector(136, 60, 96), FVector(20, 0, 160) } },
		{ { 0.f, FVector(77, 29, 96), FVector(-50, 0, 118) }, { 0.f, FVector(220, 51, 40), FVector(160, 14, 88) }, { 0.f, FVector(-202, -19, 93), FVector(-50, 0, 112) } } };
	const FString& Tm = Times[Shot];
	const bool bStreet = Tm.StartsWith(TEXT("k"));
	const int32 In = bStreet || Tm.StartsWith(TEXT("i")) ? FMath::Clamp(FCString::Atoi(*Tm.Mid(1)), 0, 2) : -1;
	// v in volo, un numero = quanto e' aperta, p da terra senza blocchi. Coi blocchi nel mondo: t dall'alto, q da terra, b dopo una bomba
	const bool bBomb = Tm == TEXT("b"), bLand = Tm == TEXT("t") || Tm == TEXT("q") || bBomb || In >= 0, bFly = Tm == TEXT("v"), bNear = Tm == TEXT("p") || Tm == TEXT("q") || bBomb;
	const float T = bFly ? -1.f : (bNear ? 2.f : (bLand ? 1.f : FCString::Atof(*Tm)));
	if (bLand && LandT < 0.f)
	{
		// prima ci si mette nel mezzo e si aspetta il mondo com'era: cosi' il fotogramma peggiore di dopo e' davvero quello dell'atterraggio
		static float Pre = 0.f; Pre += Dt;
		const FVector Mid = Ground.GetLocation() + FVector(0.0, 0.0, 6000.0);
		Me->SetActorLocation(Mid); W->Focus = Mid; ShotT = 0.f;
		if (Pre < 4.f || (Pre < 40.f && (!W->IsGeneratedAt(Mid) || W->GetPendingCount() > 0))) { return; }
		Pre = 0.f;
		Site.Style = (uint8)St; Site.bHull = true;
		const double T0 = FPlatformTime::Seconds();
		EyeCruiserTown::Land(W, Site);
		LandT = 0.f;
		NAVE_DICE(TEXT("EyeNave: %d atterrata, chiederlo costa %.0f ms"), St, (FPlatformTime::Seconds() - T0) * 1000.0);
		NAVE_DICE(TEXT("EyeNave: prima di atterrare memoria %.1f GB"), FPlatformMemory::GetStats().UsedVirtual / 1073741824.0);
		return;
	}
	if (LandT >= 0.f && LandT < 1000.f)
	{
		LandT += Dt; ShotT = 0.f; Step = 0;
		static float Slow = 0.f; static double Tick = 0.0; const double Tn = FPlatformTime::Seconds(); static int32 Over = 0; if (LandT < 0.12f || Tick <= 0.0) { Slow = 0.f; Over = 0; } else { const float Ms1 = (float)((Tn - Tick) * 1000.0); Slow = FMath::Max(Slow, Ms1); Over += Ms1 > 60.f ? 1 : 0; if (Ms1 > 120.f) { NAVE_DICE(TEXT("EyeNave: scatto di %.0f ms a %.2f s (gioco %.0f, disegno %.0f, scheda video %.0f)"), Ms1, LandT, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); } } Tick = Tn;
		bool bAll = true;
		for (int32 a = 0; a < 16; ++a) { const double An = a * PI / 8.0, Rr = FMath::Min(EyeCruiserTown::Radius(St), 340.f) * VoxelSize; bAll &= W->IsGeneratedAt(Ground.GetLocation() + FVector(FMath::Cos(An) * Rr, FMath::Sin(An) * Rr, 500.0)); }
		if (LandT > 1.f && ((bAll && W->RenewLeft(Ground.GetLocation(), EyeCruiserTown::Radius(St) * VoxelSize) == 0 && W->GetPendingCount() == 0) || LandT > 60.f))
		{
			NAVE_DICE(TEXT("EyeNave: %d il mondo e' pronto in %.1f s (fotogramma peggiore %.0f ms, %d oltre 60), ancora in coda %d; memoria %.1f GB"), St, LandT, Slow, Over, W->GetPendingCount(), FPlatformMemory::GetStats().UsedVirtual / 1073741824.0);
			LandT = 1000.f;
			Walk(W, St);
		}
	}
	if (LandT >= 1000.f) { BiteT += Dt; if (BiteT > 0.1f) { BiteT = 0.f; const double B0 = FPlatformTime::Seconds(); const int32 Was = Rig.NumTorn(); Rig.Bite(W, Site); if (Rig.NumTorn() != Was) { NAVE_DICE(TEXT("EyeNave: %d pezzi bucati (%.1f ms)"), Rig.NumTorn(), (FPlatformTime::Seconds() - B0) * 1000.0); } } }
	const TArray<FView>& V = Views[FMath::Clamp(St, 0, 2)];
	int32 k = 0;
	while (k + 1 < V.Num() - 1 && V[k + 1].T <= T) { ++k; }
	const float U = FMath::Clamp((T - V[k].T) / FMath::Max(0.001f, V[k + 1].T - V[k].T), 0.f, 1.f);
	{ const bool bLow = !bFly && T >= 0.3f; EyeCruiserTown::Beacon(99, bFly ? Ground.GetLocation() + Rig.Ship->Heart : Ground.GetLocation(), FMath::Max(EyeCruiserTown::Reach(St), 340.f) * VoxelSize, bLow ? (float)Ground.GetLocation().Z + 600.f : -1.0e7f); }
	const FView* Se = In >= 0 ? &(bStreet ? Streets : Inside)[FMath::Clamp(St, 0, 2)][In] : nullptr;
	const FVector From = Ground.TransformPosition((Se ? Se->From : bNear ? V.Last().From : FMath::Lerp(V[k].From, V[k + 1].From, U)) * VoxelSize), At = Ground.TransformPosition((Se ? Se->At : bNear ? V.Last().At : FMath::Lerp(V[k].At, V[k + 1].At, U)) * VoxelSize);
	FVector Eye = From;
	if (bNear && W->IsGeneratedAt(Eye)) { Eye.Z = FMath::Max(Eye.Z, W->GroundZ(Eye) + 190.0); }
	if (LandT >= 0.f && LandT < 1000.f) { Eye = Ground.GetLocation() + FVector(0.0, 0.0, 6000.0); }   // finche' si carica si sta nel mezzo: il mondo si fa attorno a chi gioca
	Me->SetActorLocation(Eye);
	W->Focus = Eye;      // senza, il mondo restava caricato dov'era partita la prova
	if (bBomb && !bBombed && LandT >= 1000.f && ShotT > 1.f)
	{
		bBombed = true;
		FIntVector Hv; FVector Hp, N; float D = 0.f;
		for (int32 i = -1; i <= 1; ++i)
		{
			const FVector Dir = FRotator(0.f, i * 9.f, 0.f).RotateVector((At - Eye).GetSafeNormal());
			if (W->Raycast(Eye, Dir, 30000.f, Hv, Hp, N, D)) { W->Detonate(Eye + Dir * D, 520.f, 400.f, nullptr); NAVE_DICE(TEXT("EyeNave: %d bomba a %.0f m su un blocco %d"), St, D / 100.f, W->GetVoxel(Hv) & 0x7F); }
		}
	}
	const FRotator Look = (At - Eye).Rotation();
	Me->SetView(Look.Yaw, Look.Pitch);
	const double T0 = FPlatformTime::Seconds();
	// in volo il giro dura un minuto; durante la trasformazione si muove un poco avanti e indietro, per pesarla davvero in movimento
	if (bFly) { Rig.Pose(Ground, FMath::Fmod(Clock / 60.f, 1.f), 0.f, 0.f); }
	else { Rig.Pose(Ground, 0.f, FMath::Clamp(T >= 1.f ? 1.f : T + 0.002f * FMath::Sin(Clock * 9.f), 0.f, 1.f), 1.f); }
	const double Now = FPlatformTime::Seconds();
	ShotT += Dt;
	const bool bReady = ShotT > 3.5f && ((W->GetPendingCount() == 0 && (Eye.Z < Ground.GetLocation().Z + 7500.0 || W->IsFarReady())) || ShotT > 30.f);   // dall'alto si aspetta anche il suolo lontano
	if (bReady && Step == 0) { Step = 1; ShotT = 100.f; Frames = 0; Sum = Worst = PoseMs = 0.0; for (auto& M : Ms) { M.Reset(); } }
	if (Step == 2 && ShotT > 99.2f) { Rig.Show(false); }   // la foto e' gia' fatta
	if (Step > 0 && ShotT >= 100.f)
	{
		if (Frames > 2) { Sum += (Now - Last) * 1000.0; Worst = FMath::Max(Worst, (Now - Last) * 1000.0); PoseMs += (Now - T0) * 1000.0; Ms[0].Add((float)FPlatformTime::ToMilliseconds(GGameThreadTime)); Ms[1].Add((float)FPlatformTime::ToMilliseconds(GRenderThreadTime)); Ms[2].Add((float)FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())); }
		++Frames;
	}
	Last = Now;
	if (Step == 0 || ShotT < 102.2f || Frames < 6) { return; }
	float M[3];
	for (int32 i = 0; i < 3; ++i) { Ms[i].Sort(); M[i] = Ms[i].Num() ? Ms[i][Ms[i].Num() / 2] : 0.f; }
	const int32 Nf = FMath::Max(1, Frames - 3);
	NAVE_DICE(TEXT("EyeNave: %d a %-4s %s %.1f FPS (peggiore %.0f ms), posa %.2f ms, gioco %.1f, disegno %.1f, scheda video %.1f; mondo fino a %.0f m, suolo lontano %d; memoria %.1f GB"), St, *Tm, Step == 1 ? TEXT("con la nave  ") : TEXT("senza la nave"), 1000.0 * Nf / FMath::Max(Sum, 1.0), Worst, PoseMs / Nf, M[0], M[1], M[2], W->DrawnDistance(Eye) / 100.f, W->IsFarReady() ? 1 : 0, FPlatformMemory::GetStats().UsedVirtual / 1073741824.0);
	static const bool bMem = FParse::Param(FCommandLine::Get(), TEXT("EyeNaveMemoria"));   // di che cosa e' piena la scheda video
	if (bMem && Step == 1 && GEngine) { GEngine->Exec(W->GetWorld(), TEXT("rhi.DumpMemory")); GEngine->Exec(W->GetWorld(), TEXT("rhi.DumpResourceMemory 45 Transient=yes")); }
	if (Step == 1)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Nave_%d_%s"), St, *Tm.Replace(TEXT("."), TEXT(""))), false, false);
		if (bWeigh) { Step = 2; ShotT = 99.f; Frames = 0; Sum = Worst = PoseMs = 0.0; for (auto& Q : Ms) { Q.Reset(); } return; }
	}
	Rig.Show(true);
	Step = 0; ShotT = 0.f; Frames = 0; ++Shot;
}

/** Una persona (2 blocchi per 2, alta 4, sale un gradino per volta) parte da fuori: dove arriva? Scrive una mappa (Saved/NaveCammino_N.pgm): piu' chiaro = piu' in alto. */
void UEyeCruiserTownTour::Walk(const AEyeVoxelWorld* W, int32 Style) const
{
	int32 R = FMath::CeilToInt(EyeCruiserTown::Radius(Style)) + 4;
	for (int32 k = 0; k < 8; ++k) for (int32 j = 0; j < EyeCruiserTown::NumSpots(Style, (EyeCruiserTown::ESpot)k); ++j) { FTransform X; if (EyeCruiserTown::CruiserSpot(Site, (EyeCruiserTown::ESpot)k, j, X)) { R = FMath::Max(R, FMath::CeilToInt(FVector::Dist2D(X.GetLocation(), Site.Where().GetLocation()) / VoxelSize) + 8); } }   // qualche uscita dei mezzi sta appena fuori dal cerchio
	const int32 N = 2 * R, Z0 = Site.O.Z - 2, H = WorldHeight - Z0;
	TBitArray<> Solid(false, N * N * H), Seen(false, N * N * H);
	auto At = [&](int32 x, int32 y, int32 z) { return (z * N + y) * N + x; };
	int32 Hull = 0, Real = 0;
	TBitArray<> Here(false, N * N);      // dove il mondo e' caricato; altrove si finge un piano
	for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x) { Here[y * N + x] = W->IsGeneratedAt((FVector(Site.O + FIntVector(x - R, y - R, 0)) + 0.5) * VoxelSize); }
	for (int32 z = 0; z < H; ++z) for (int32 y = 0; y < N; ++y) for (int32 x = 0; x < N; ++x)
	{
		if (!Here[y * N + x]) { if (z < 2) { Solid[At(x, y, z)] = true; } continue; }
		const uint8 V = W->GetVoxel(Site.O + FIntVector(x - R, y - R, z + Z0 - Site.O.Z)) & 0x7F;
		if (V && !NaveThin(V)) { Solid[At(x, y, z)] = true; if (z >= 2) { ++(V == HiddenHull ? Hull : Real); } }
	}
	auto Fits = [&](int32 x, int32 y, int32 z)
	{
		if (x < 1 || y < 1 || z < 1 || x > N - 3 || y > N - 3 || z > H - 6) { return false; }
		bool bFloor = false;
		for (int32 b = 0; b < 2; ++b) for (int32 a = 0; a < 2; ++a) { bFloor |= Solid[At(x + a, y + b, z - 1)]; for (int32 c = 0; c < 4; ++c) { if (Solid[At(x + a, y + b, z + c)]) { return false; } } }
		return bFloor;
	};
	TArray<FIntVector> Q;
	for (int32 i = 2; i < N - 3; ++i) { for (const FIntPoint& E : { FIntPoint(i, 2), FIntPoint(i, N - 4), FIntPoint(2, i), FIntPoint(N - 4, i) }) { if (Fits(E.X, E.Y, 2) && !Seen[At(E.X, E.Y, 2)]) { Seen[At(E.X, E.Y, 2)] = true; Q.Add(FIntVector(E.X, E.Y, 2)); } } }
	TArray<uint8> Map; Map.SetNumZeroed(N * N);
	TMap<int32, int32> Levels;
	auto Near = [&](const FVector& P, FIntVector& Out, bool bSeen)
	{
		const FIntVector C(FMath::RoundToInt(P.X / VoxelSize) - Site.O.X + R - 1, FMath::RoundToInt(P.Y / VoxelSize) - Site.O.Y + R - 1, FMath::RoundToInt(P.Z / VoxelSize) - Z0);
		for (int32 r = 0; r < 4; ++r) for (int32 z = -2; z <= 2; ++z) for (int32 y = -r; y <= r; ++y) for (int32 x = -r; x <= r; ++x)
		{
			Out = C + FIntVector(x, y, z);
			if (Fits(Out.X, Out.Y, Out.Z) && (!bSeen || Seen[At(Out.X, Out.Y, Out.Z)])) { return true; }
		}
		return false;
	};
	const int32 Lifts = FMath::Min(EyeCruiserTown::NumSpots(Style, EyeCruiserTown::ESpot::LiftDown), EyeCruiserTown::NumSpots(Style, EyeCruiserTown::ESpot::LiftUp));
	TSet<int32> Taken;
	auto Ride = [&]()   // arrivati dappertutto a piedi: adesso si prende un ascensore a cui si arriva
	{
		for (int32 n = 0; n < Lifts; ++n)
		{
			FTransform X; FIntVector V;
			if (Taken.Contains(n) || !EyeCruiserTown::CruiserSpot(Site, EyeCruiserTown::ESpot::LiftDown, n, X) || !Near(X.GetLocation(), V, true) || !EyeCruiserTown::CruiserSpot(Site, EyeCruiserTown::ESpot::LiftUp, n, X) || !Near(X.GetLocation(), V, false)) { continue; }
			Taken.Add(n);
			if (!Seen[At(V.X, V.Y, V.Z)]) { Seen[At(V.X, V.Y, V.Z)] = true; Q.Add(V); return true; }
		}
		return false;
	};
	for (int32 i = 0; i < Q.Num() || Ride(); ++i)
	{
		const FIntVector V = Q[i];
		uint8& M = Map[V.X + N * (N - 1 - V.Y)];
		M = FMath::Max(M, (uint8)FMath::Min(255, 40 + (V.Z - 2) * 2));
		++Levels.FindOrAdd((V.Z - 2) / 10);
		for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) }) for (int32 dz = 1; dz >= -3; --dz)
		{
			const FIntVector B(V.X + D.X, V.Y + D.Y, V.Z + dz);
			if (!Fits(B.X, B.Y, B.Z)) { continue; }
			if (!Seen[At(B.X, B.Y, B.Z)]) { Seen[At(B.X, B.Y, B.Z)] = true; Q.Add(B); }
			break;
		}
	}
	FString S;
	Levels.KeySort([](int32 A, int32 B) { return A < B; });
	for (const auto& L : Levels) { S += FString::Printf(TEXT(" %d-%d m:%d"), L.Key * 5, L.Key * 5 + 5, L.Value); }
	NAVE_DICE(TEXT("EyeNave: %d cammino: %d posti raggiunti a piedi;%s. Blocchi nascosti %d, veri %d"), Style, Q.Num(), *S, Hull, Real);
	static const TCHAR* const Names[] = { TEXT("plancia"), TEXT("ascensore giu'"), TEXT("ascensore su"), TEXT("caserma"), TEXT("officina"), TEXT("cuore"), TEXT("rinascita"), TEXT("porta") };
	for (int32 k = 0; k < 8; ++k)
	{
		int32 Ok = 0; const int32 Num = EyeCruiserTown::NumSpots(Style, (EyeCruiserTown::ESpot)k);
		for (int32 j = 0; j < Num; ++j) { FTransform X; FIntVector V; Ok += EyeCruiserTown::CruiserSpot(Site, (EyeCruiserTown::ESpot)k, j, X) && Near(X.GetLocation(), V, true) ? 1 : 0; }
		if (Num && k != (int32)EyeCruiserTown::ESpot::Core) { NAVE_DICE(TEXT("EyeNave: %d posto %s: ci si arriva a piedi in %d su %d%s"), Style, Names[k], Ok, Num, Ok == Num ? TEXT("") : TEXT("  SBAGLIATO")); }
	}
	NAVE_DICE(TEXT("EyeNave: %d ascensori presi: %d su %d"), Style, Taken.Num(), Lifts);
	// le case: ci si entra? Bastano dodici posti raggiunti vicino al centro, sul pavimento o al piano della porta
	int32 In = 0, All = 0; FString No;
	FTransform X; int32 K = 0;
	for (int32 h = 0; EyeCruiserTown::HouseAt(Site, h, X, K); ++h)
	{
		const double Sc = X.GetScale3D().X;
		if (Sc < 0.05) { continue; }
		const FIntVector C(FMath::FloorToInt(X.GetLocation().X / VoxelSize) - Site.O.X + R, FMath::FloorToInt(X.GetLocation().Y / VoxelSize) - Site.O.Y + R, FMath::RoundToInt(X.GetLocation().Z / VoxelSize) - Z0);
		if (C.Z + 30 >= H) { continue; }   // sopra il tetto del mondo non ci sono blocchi
		const int32 Rad = FMath::RoundToInt((K < 0 ? 26.0 : 6.0) * Sc), Want = K < 0 ? 150 : 12;   // nel palazzo in mezzo c'e' la colonna: si guarda la sala attorno, dove c'e' un soffitto
		auto Roof = [&](const FIntVector& V) { if (K >= 0) { return true; } for (int32 z = V.Z + 4; z < H; ++z) { if (Solid[At(V.X, V.Y, z)]) { return true; } } return false; };
		int32 Got = 0;
		for (int32 z = -1; z < FMath::RoundToInt(20.0 * Sc); ++z) for (int32 y = -Rad; y <= Rad; ++y) for (int32 x = -Rad; x <= Rad; ++x) { const FIntVector V = C + FIntVector(x, y, z); if (V.X > 0 && V.Y > 0 && V.Z > 0 && V.X < N && V.Y < N && V.Z < H && Seen[At(V.X, V.Y, V.Z)] && Roof(V)) { ++Got; } }
		++All; In += Got >= Want ? 1 : 0;
		if (Got < Want) { No += FString::Printf(TEXT(" n%d(tipo %d a %d %d %d)"), h, K, C.X - R, C.Y - R, C.Z - 2); }
	}
	NAVE_DICE(TEXT("EyeNave: %d case in cui si entra: %d su %d%s%s"), Style, In, All, No.IsEmpty() ? TEXT("") : TEXT(". No:"), *No.Left(900));
	TArray<uint8> F;
	const FString Head = FString::Printf(TEXT("P5\n%d %d\n255\n"), N, N);
	for (const TCHAR C : Head) { F.Add((uint8)C); }
	F.Append(Map);
	FFileHelper::SaveArrayToFile(F, *(FPaths::ProjectSavedDir() / FString::Printf(TEXT("NaveCammino_%d.pgm"), Style)));
}
