// EYE IN THE SKY - (Claude di Manu) -EyeAudioTest: si va in strada, nell'hangar e nel bunker, si cammina, si spara con l'arma vera, si
// fanno esplodere cose vicine e lontane, e si REGISTRA quello che uscirebbe dalle casse (Saved/BouncedWavFiles/EyeAudio_*.wav).
// Da lanciare con -DeterministicAudio al posto di -nosound: il suono si calcola tutto ma dalle casse non esce niente. Con la scheda vera, e nel
// gioco impacchettato: -EyeZitto. Alla fine Saved/EyeSuoni.txt dice quanti suoni ci sono nel gioco e quante versioni di ognuno.
#include "AudioMixerBlueprintLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"

void EyeAudioTest(UObject* Ctx, float Dt)
{
	using namespace EyeTerra;
	UWorld* World = Ctx->GetWorld();
	APlayerController* PC = World->GetFirstPlayerController();
	AEyeSurvivor* Me = PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	UEyeSfx* S = UEyeSfx::Get(Ctx);
	FPlace B;
	if (!Me || !W || !S || !W->GetGen().HomeBunker(B)) { return; }
	static float T = 0.f, ST = 0.f;
	static int32 Scene = -1, Beat = 0;
	static double Clock = 0.0;
	const double NowReal = FApp::GetCurrentTime();
	Dt = Clock > 0.0 ? (float)FMath::Clamp(NowReal - Clock, 0.0, 0.5) : 0.f;
	Clock = NowReal;   // il tempo vero: la registrazione non rallenta col gioco
	T += Dt;
	// (Claude di Simo) -EyeSuoniPianeti [-EyeFinoA=N]: si va su ogni pianeta (all'aperto, poi sott'acqua su ABISSO) e si registra quello che si sente
	static const bool bWorlds = FParse::Param(FCommandLine::Get(), TEXT("EyeSuoniPianeti"));
	if (bWorlds)
	{
		static const int32 From = [] { int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeScena="), V); return V; }();
		static const int32 To = [] { int32 V = 15; FParse::Value(FCommandLine::Get(), TEXT("EyeFinoA="), V); return V; }();
		static int32 k = From - 1;
		static float At = 1e9f;
		static bool bRec = false;
		FApp::SetUnfocusedVolumeMultiplier(1.f);
		if (T < 12.f) { return; }
		At += Dt;
		Me->Heal(100.f);
		if (At > 5.f && !bRec && k >= From && k <= To) { bRec = true; UAudioMixerBlueprintLibrary::StartRecordingOutput(Ctx, 20.f); }
		if (At < 19.f) { return; }
		if (k >= From)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeSuoniPianeti %d %s: %s"), k, k >= SystemCount ? TEXT("SOTTO") : *Planet(k).Name, *S->Ambience());
			UAudioMixerBlueprintLibrary::StopRecordingOutput(Ctx, EAudioRecordingExportType::WavFile, FString::Printf(TEXT("EyePianeta_%02d"), k), TEXT(""));
		}
		if (++k > To) { UE_LOG(LogTemp, Display, TEXT("EyeSuoniPianeti: fine")); FGenericPlatformMisc::RequestExit(false); return; }
		At = 0.f;
		bRec = false;
		const bool bSea = k == SystemCount;   // 15 = sott'acqua; da 16 in su le lune
		const int32 Body = bSea ? 9 : (k > SystemCount ? k - 1 : k), Cx = (int32)(PlanetCenterX(Body) / VoxelSize);
		for (int32 i = 0; i < 4000; ++i)
		{
			const float R = 60.f + i * 0.8f, A = i * 2.4f;
			const int32 X = Cx + FMath::RoundToInt(FMath::Cos(A) * R), Y = FMath::RoundToInt(FMath::Sin(A) * R);
			const FColumnSample C = W->GetGen().SampleNow(X, Y);
			if (bSea ? C.Height > WaterLevel - 14 : (C.Height < WaterLevel + 2 || C.CityWeight > 0.05f)) { continue; }
			Me->Teleport(FVector(X * VoxelSize + 50.f, Y * VoxelSize + 50.f, (bSea ? WaterLevel - 6 : C.Height + 2) * VoxelSize));
			break;
		}
		return;
	}
	static const int32 First = [] { int32 V = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeScena="), V); return V; }();
	static const int32 Last = [] { int32 V = 3; FParse::Value(FCommandLine::Get(), TEXT("EyeFinoA="), V); return V; }();
	if (Scene < First - 1) { Scene = First - 1; ST = 1e9f; }
	FApp::SetUnfocusedVolumeMultiplier(1.f);
	if (T < 12.f) { return; }
	// -EyeSolo: ogni suono da solo, uno ogni due secondi e mezzo (EyeAudio_singoli.wav)
	static const bool bSolo = FParse::Param(FCommandLine::Get(), TEXT("EyeSolo"));
	if (bSolo)
	{
		static const TCHAR* const One[] = { TEXT("pump"), TEXT("shot_shotgun"), TEXT("shot_rifle"), TEXT("shot_pistol"), TEXT("shot_enemy"), TEXT("explosion_near"), TEXT("explosion_far"), TEXT("naval_gun"), TEXT("metal_break"), TEXT("block_break"), TEXT("impact_metal"), TEXT("step_stone"), TEXT("step_metal"), TEXT("jet_pass"), TEXT("collapse") };
		static const int32 Num = [] { int32 V = 99; FParse::Value(FCommandLine::Get(), TEXT("EyeQuanti="), V); return FMath::Min<int32>(V, UE_ARRAY_COUNT(One)); }();
		static int32 k = -1;
		if (k < 0) { k = 0; ST = 0.f; UAudioMixerBlueprintLibrary::StartRecordingOutput(Ctx, 60.f); }
		ST += Dt;
		if (k < Num && ST > 0.5f + k * 2.5f)
		{
			S->bLetIn = true;
			if (k == 6) { S->PlayFar(One[k], Me->GetEye() + FVector(9000.f, 0.f, 0.f), 1.f, 1.f, 60000.f); }
			else if (k % 2) { S->Play2D(One[k]); }
			else { S->Play(One[k], Me->GetEye() + FVector(600.f, 0.f, 0.f), 1.f, 1.f, 12000.f); }
			S->bLetIn = k == 6;   // quello lontano arriva dopo
			++k;
		}
		if (k == Num && ST > 0.5f + Num * 2.5f + 2.f)
		{
			++k;
			UAudioMixerBlueprintLibrary::StopRecordingOutput(Ctx, EAudioRecordingExportType::WavFile, TEXT("EyeAudio_singoli"), TEXT(""));
			UE_LOG(LogTemp, Display, TEXT("EyeAudioTest: fine"));
			FGenericPlatformMisc::RequestExit(false);
		}
		return;
	}
	struct FScene { const TCHAR* Name; float X, Y, Z, LX, LY; };
	static const FScene Scenes[] = { { TEXT("strada"), 0, -246, 1, 0, -420 }, { TEXT("hangar"), -120, 76, 1, -150, 79 }, { TEXT("bunker"), 0, 0, -9, 10, 0 }, { TEXT("folla"), 0, -66, 1, 0, -176 } };
	auto V = [&B](float X, float Y, float Z) { return FVector((B.Center.X + X) * VoxelSize, (B.Center.Y + Y) * VoxelSize, (B.Ground + Z) * VoxelSize); };
	const float Len = 15.f;
	if (Scene < 0 || ST > Len)
	{
		if (Scene >= First)
		{
			UAudioMixerBlueprintLibrary::StopRecordingOutput(Ctx, EAudioRecordingExportType::WavFile, FString::Printf(TEXT("EyeAudio_%s"), Scenes[Scene].Name), TEXT(""));
			UE_LOG(LogTemp, Display, TEXT("EyeAudioTest: registrata %s"), Scenes[Scene].Name);
		}
		++Scene;
		ST = 0.f;
		Beat = 0;
		if (Scene > Last || Scene >= UE_ARRAY_COUNT(Scenes)) { FFileHelper::SaveStringToFile(S->Report(), *(FPaths::ProjectSavedDir() / TEXT("EyeSuoni.txt"))); UE_LOG(LogTemp, Display, TEXT("EyeAudioTest: fine")); FGenericPlatformMisc::RequestExit(false); T = -1e9f; return; }
		Me->Teleport(V(Scenes[Scene].X, Scenes[Scene].Y, Scenes[Scene].Z));
		return;
	}
	const float Was = ST;
	ST += Dt;
	const FScene& C = Scenes[Scene];
	if (Was <= 0.f)
	{
		const FRotator R = (V(C.LX, C.LY, C.Z + 3.f) - Me->GetEye()).Rotation();
		Me->SetView(R.Yaw, R.Pitch);
		Me->bScripted = true;
	}
	if (Was < 1.5f && ST >= 1.5f) { UAudioMixerBlueprintLibrary::StartRecordingOutput(Ctx, Len); }
	auto At = [&](float Sec) { return Was < Sec && ST >= Sec; };
	const FVector Eye = Me->GetEye();
	const FVector F = (V(C.LX, C.LY, C.Z) - V(C.X, C.Y, C.Z)).GetSafeNormal2D(), Side = FVector(-F.Y, F.X, 0.f);
	Me->Scripted.Move = (Scene < 3 && ST > 3.f && ST < 6.f) ? FVector2D(ST < 4.5f ? 1.f : -1.f, 0.f) : FVector2D::ZeroVector;   // tre secondi di passi
	Me->Scripted.bFire = Scene < 3 && ST > 6.2f && ST < 9.f;                                       // l'arma vera
	Me->Scripted.bFirePressed = Me->Scripted.bFire && FMath::Fmod(ST, 0.95f) < Dt;
	if (Scene < 3)
	{
		if (At(9.6f)) { S->Play(TEXT("shot_enemy"), Eye + F * 2200.f + Side * 900.f, 0.9f, 1.f, 15000.f); }
		if (At(10.f)) { S->Play(TEXT("flyby"), Eye + Side * 120.f, 0.9f, 1.f, 1500.f); S->Play(TEXT("impact_stone"), Eye - F * 300.f, 0.9f, 1.f, 5000.f); }
		if (At(10.5f)) { S->Play(TEXT("metal_break"), Eye + F * 900.f - Side * 500.f, 1.f, 1.f, 8000.f); }
		if (At(11.3f)) { S->Play(TEXT("explosion_near"), Eye + F * 1700.f, 1.f, 1.f, 12000.f); }
		if (At(13.f)) { S->PlayFar(TEXT("explosion_far"), Eye + F * 16000.f + Side * 9000.f, 1.f, 1.f, 60000.f); }
	}
	else if (ST > 3.f && ST < 12.f && FMath::FloorToInt(ST * 14.f) != Beat)   // la mischia: non deve gracchiare
	{
		Beat = FMath::FloorToInt(ST * 14.f);
		const FVector P = Eye + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(800.f, 6000.f);
		S->Play(Beat % 3 ? TEXT("shot_enemy") : TEXT("shot_rifle"), P, 0.9f, 1.f, 15000.f);
		if (Beat % 5 == 0) { S->Play(TEXT("metal_break"), P, 1.f, 1.f, 8000.f); }
		if (Beat % 14 == 0) { S->Play(TEXT("explosion_near"), P, 1.f, 1.f, 12000.f); }
		if (Beat % 20 == 0) { S->Play(TEXT("naval_gun"), P, 1.f, 1.f, 14000.f); }
	}
}
