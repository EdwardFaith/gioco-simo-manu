// EYE IN THE SKY - (Claude di Manu) PROVA: IL GIRO DELLA CITTA' SOTTO (Terra/EyeDeepCity.h).
// -EyeSepoltaTest: accende il posto, aspetta che sia caricato, fotografa la citta' spenta, rida' la corrente e la rifotografa.
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraSky.h"
#include "Terra/EyeVoxelWorld.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

void EyeDeepTour(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	struct FShot { const TCHAR* Name; float U, V, Z, Yaw, Pitch; bool bLit; float Hour; };
	static const FShot Shots[] = {
		{ TEXT("a_terrazza_spenta"), -220.f, 14.f, 28.f, 0.f, -4.f, false, 0.33f },
		{ TEXT("b_terrazza"), -220.f, 14.f, 28.f, 0.f, -4.f, true, 0.33f },
		{ TEXT("c_alto"), -150.f, -90.f, 74.f, 32.f, -22.f, true, 0.33f },
		{ TEXT("d_viale"), -170.f, 12.f, 3.6f, 0.f, 6.f, true, 0.33f },
		{ TEXT("e_carrozza"), -150.f, 20.f, 3.6f, -8.f, 14.f, true, 0.33f },
		{ TEXT("f_canale"), 2.f, -34.f, 4.f, 72.f, 8.f, true, 0.33f },
		{ TEXT("g_pozzo"), 140.f, 13.f, 4.f, 2.f, 16.f, true, 0.33f },
		{ TEXT("h_sottopozzo"), 176.f, 0.f, 3.6f, 30.f, 58.f, true, 0.33f },
		{ TEXT("i_torre"), 60.f, 40.f, 4.f, -50.f, 34.f, true, 0.33f },
		{ TEXT("l_sala"), -289.f, 14.f, 28.f, 0.f, 2.f, true, 0.33f },
		{ TEXT("m_controllo"), -248.f, 10.f, 27.6f, 20.f, 0.f, true, 0.33f },
		{ TEXT("n_parcheggio"), -40.f, 118.f, 4.f, 92.f, 4.f, true, 0.33f },
		{ TEXT("o_rampa"), -46.f, 166.f, 4.f, 60.f, 12.f, true, 0.33f },
		{ TEXT("p_base"), 140.f, -60.f, 142.f, 35.f, -14.f, true, 0.60f },
		{ TEXT("q_base_dentro"), 162.f, 14.f, 127.f, 0.f, 0.f, true, 0.60f },
		{ TEXT("r_montagna"), 520.f, -260.f, 150.f, 150.f, -8.f, true, 0.60f } };
	static float T = 0.f, StopT = 0.f;
	static int32 Stop = -1;
	static bool bSet = false;
	T += Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !W || T < 6.f) { return; }
	const FGenerator& G = W->GetGen();
	EyeDeep::FSite S;
	if (!bSet)
	{
		bSet = true;
		const FIntVector B = AEyeVoxelWorld::ToVoxel(Me->GetBirthPoint());
		FIntPoint O;
		if (!EyeDeep::Find(G, FIntPoint(B.X, B.Y), O)) { UE_LOG(LogTemp, Error, TEXT("EyeSotto: nessun posto")); return; }
		EyeDeep::Set(O); FGenerator::ForgetLots();
		W->RegenArea(FVector(O.X, O.Y, 0.0) * VoxelSize, 700.0 * VoxelSize);
		Me->bGodMode = true;
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController())) { PC->ConsoleCommand(TEXT("r.MotionBlurQuality 0")); if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; } }
		Stop = 0; StopT = 0.f;
	}
	if (!EyeDeep::Get(S) || Stop < 0) { return; }
	if (Stop >= UE_ARRAY_COUNT(Shots)) { UE_LOG(LogTemp, Display, TEXT("EyeSotto: FINE DEL GIRO")); FPlatformMisc::RequestExit(false); return; }
	const FShot& K = Shots[Stop];
	const FVector At((S.O.X + K.U + 0.5) * VoxelSize, (S.O.Y + K.V + 0.5) * VoxelSize, (EyeDeep::Floor + K.Z) * VoxelSize);
	StopT += Dt;
	if (AEyeTerraSky* Sky = AEyeTerraSky::Get(Ctx)) { Sky->SetTimeOfDay(K.Hour); }
	Me->Teleport(At - FVector(0.f, 0.f, 160.f));
	Me->SetSeatCam(true, At, true, FRotator(K.Pitch, K.Yaw, 0.f));
	static double Since = 0.0;
	if (K.bLit && !EyeDeep::Power())
	{
		EyeDeep::Relight(W); Since = FPlatformTime::Seconds(); StopT = -1.f;
	}
	const bool bReady = W->IsAreaReady(At, 4) && W->RenewLeft(At, 200.0 * VoxelSize) == 0;
	if (!bReady && StopT < 60.f) { if (StopT > 0.f) { StopT = FMath::Max(StopT - Dt * 0.7f, 0.f); } return; }
	if (Since > 0.0) { UE_LOG(LogTemp, Display, TEXT("EyeSotto: la luce e' tornata dappertutto in %.1f s"), FPlatformTime::Seconds() - Since); Since = 0.0; StopT = 0.f; }
	static bool bShot = false;
	if (!bShot && StopT > 5.f) { bShot = true; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeSotto_%s"), K.Name), false, false); }
	if (bShot && StopT > 5.6f) { UE_LOG(LogTemp, Display, TEXT("EyeSotto: %s, un fotogramma in %.1f ms"), K.Name, Dt * 1000.f); bShot = false; ++Stop; StopT = 0.f; }
}
