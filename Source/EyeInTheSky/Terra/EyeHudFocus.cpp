// EYE IN THE SKY - (Claude di Simo) un obiettivo solo alla volta: vedi EyeHudFocus.h
#include "Terra/EyeHudFocus.h"

#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	bool bForceAll = false;   // la prova: come se ALT GR fosse tenuto
	uint64 CardFrame = 0, MsgFrame = 0;
	uint64 SiegeFrame = 0;   // a fotogrammi, non a secondi: se il gioco rallenta la scheda non deve lampeggiare
	/** Il testo senza numeri: un conto alla rovescia non e' un obiettivo nuovo. */
	uint32 WordsOf(const FString& S)
	{
		uint32 H = 5381;
		for (const TCHAR C : S) { if (!FChar::IsDigit(C)) { H = H * 33 + (uint32)C; } }
		return H;
	}
}

bool EyeHudFocus::ShowAll(const APlayerController* PC) { return bForceAll || (PC && PC->IsInputKeyDown(EKeys::RightAlt)); }
void EyeHudFocus::NoteSiege() { SiegeFrame = GFrameCounter; }
bool EyeHudFocus::SiegeOn() { return SiegeFrame > 0 && GFrameCounter - SiegeFrame <= 2; }

void EyeHudFocus::NoteCard() { CardFrame = GFrameCounter; }
bool EyeHudFocus::CardOn() { return CardFrame > 0 && GFrameCounter - CardFrame <= 2; }
void EyeHudFocus::NoteMessage() { MsgFrame = GFrameCounter; }
bool EyeHudFocus::CenterBusy() { return CardOn() || (MsgFrame > 0 && GFrameCounter - MsgFrame <= 2); }

EyeHudFocus::ECard EyeHudFocus::Pick(const FString& Advice, bool bNear, bool bMission, bool bTraining, bool bMissionLive, const FString& MissionLine)
{
	const double Now = FPlatformTime::Seconds();
	static uint32 OldA = 0, OldM = 0;
	static double NewA = -100.0, NewM = -100.0;
	static ECard Was = None;
	const uint32 A = WordsOf(Advice), M = GetTypeHash(MissionLine);   // della missione contano anche i numeri: 1 / 3 e' una notizia
	if (A != OldA) { OldA = A; NewA = Now; }
	if (M != OldM) { OldM = M; NewM = Now; }
	const bool bAdvice = !Advice.IsEmpty();
	ECard C = None;
	if (SiegeOn()) { C = Siege; }
	else if (bMission && bTraining) { C = Training; }
	else if (!bAdvice) { C = bMission ? Mission : None; }
	else if (!bMission || !bMissionLive) { C = Spider; }
	else if (Now - FMath::Max(NewA, NewM) < 12.0) { C = NewA > NewM ? Spider : Mission; }
	else { C = bNear ? Spider : Mission; }
	if (C != Was)
	{
		static const TCHAR* Names[] = { TEXT("niente"), TEXT("assedio"), TEXT("addestramento"), TEXT("consiglio del ragno"), TEXT("missione") };
		UE_LOG(LogTemp, Display, TEXT("EyeHud: scheda %s"), Names[C]);
		Was = C;
	}
	// prova: -EyeSchedaTest, una foto ogni 9 secondi
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeSchedaTest"));
	static double Shot = Now;
	static int32 Shots = 0;
	if (bTest && Now - Shot > 9.0 && Shots < 6) { Shot = Now; FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeHud_%d"), Shots++), true, false); }
	if (bTest) { bForceAll = Now - Shot > 4.0 && (Shots == 2 || Shots == 5); }   // la foto 2 e la 5 con tutto acceso
	return C;
}

bool EyeHudFocus::Fresh(int32 Slot, int32 Key, float Seconds)
{
	static int32 Old[8] = { MIN_int32, MIN_int32, MIN_int32, MIN_int32, MIN_int32, MIN_int32, MIN_int32, MIN_int32 };
	static double At[8] = {};
	Slot &= 7;
	const double Now = FPlatformTime::Seconds();
	if (Old[Slot] != Key) { Old[Slot] = Key; At[Slot] = Now; }
	return Now - At[Slot] < Seconds;
}
