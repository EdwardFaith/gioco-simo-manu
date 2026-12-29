// EYE IN THE SKY - (Claude di Manu) la zona iniziale del multigiocatore: vedi EyeTraining.h.
#include "Terra/EyeTraining.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeBleeding.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace EyeTraining
{
	namespace
	{
		// il campo, in blocchi dal centro: si va da X0 a X1; i muri di traverso dividono le prove
		constexpr int32 X0 = -44, X1 = 44, Side = 17, WallH = 6;
		constexpr int32 GateA = -26, GateB = -8, GateC = 8, GateD = 27;
		constexpr float LeaveAt = 9000.f, HoldTime = 8.f, PageTime = 7.f;

		enum EStep : int32 { Off = 0, Load, Walk, Shoot, Break, Hurt, Heal, Take, Learn, Exit, Over };
		struct FState
		{
			TWeakObjectPtr<UWorld> World;
			bool bAsked = false;
			int32 Step = Off;
			float T = 0.f, Hold = 0.f;
			int32 Page = 0;
			FIntVector C = FIntVector::ZeroValue;   // il centro: il primo blocco d'aria
			bool bDown[3] = { false, false, false };
			bool bTest = false;
		};
		FState S;

		const TCHAR* Section = TEXT("EyeInTheSky");
		bool Test() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeAddestramentoTest")); return b; }

		void Remember(bool bDone)
		{
			if (Test() || !GConfig) { return; }
			GConfig->SetInt(Section, TEXT("Addestrato"), bDone ? 1 : 0, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}

		bool Wanted(const AEyeSurvivor* P)
		{
			if (Test()) { return true; }
			if (!EyeNet::IsNet(P) || EyeFrontline::On(P) || FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { return false; }
			int32 Done = 0;
			if (GConfig) { GConfig->GetInt(Section, TEXT("Addestrato"), Done, GGameUserSettingsIni); }
			return Done == 0;
		}

		/** Un punto del campo (mondo): X in avanti, Y di lato, in blocchi. */
		FVector At(float X, float Y, float Z = 0.f) { return FVector((S.C.X + X + 0.5f) * VoxelSize, (S.C.Y + Y + 0.5f) * VoxelSize, (S.C.Z + Z) * VoxelSize); }
		int32 AheadOf(const AEyeSurvivor* P) { return FMath::FloorToInt(P->GetActorLocation().X / VoxelSize) - S.C.X; }

		/** Dove: in piano, fuori dalla citta', sempre lo stesso posto per la stessa capitale (chi e' della stessa fazione lo trova uguale). */
		bool FindPlace(const AEyeVoxelWorld* W, const FVector& Home)
		{
			const FGenerator& G = W->GetGen();
			const FIntVector B = AEyeVoxelWorld::ToVoxel(Home);
			for (int32 Pass = 0; Pass < 2; ++Pass)
			for (int32 r = 0; r < 8; ++r)
			for (int32 a = 0; a < 24; ++a)
			{
				const float Ang = (a + r * 0.37f) * 2.f * PI / 24.f, Rad = 900.f + r * 150.f;
				const int32 X = B.X + (int32)(FMath::Cos(Ang) * Rad), Y = B.Y + (int32)(FMath::Sin(Ang) * Rad);
				const FColumnSample M = G.Sample(X, Y);
				if (M.Height <= WaterLevel + 2) { continue; }
				bool bOk = true;
				for (int32 k = 0; k < 15 && bOk; ++k)
				{
					const FColumnSample Q = G.Sample(X + (k % 5 - 2) * 21, Y + (k / 5 - 1) * 18);
					bOk = FMath::Abs(Q.Height - M.Height) <= (Pass ? 9 : 5) && Q.CityWeight <= 0.f && Q.Height > WaterLevel + 1;
				}
				for (int32 dy = -1; dy <= 1 && bOk; ++dy) for (int32 dx = -2; dx <= 2 && bOk; ++dx)
				{
					const FSprawlLot L = G.SprawlLot(FloorDiv(X + dx * 22, FGenerator::LotPitch), FloorDiv(Y + dy * 18, FGenerator::LotPitch));
					bOk = !L.bDistrict && L.Capital >= 3 && (Pass > 0 || !L.bStreets);
				}
				if (!bOk || G.RelicNear(X, Y, 110.f)) { continue; }
				TArray<FPlace> Pl;
				G.PlacesNear(X, Y, 130, Pl);
				if (Pl.Num()) { continue; }
				S.C = FIntVector(X, Y, M.Height);
				UE_LOG(LogTemp, Display, TEXT("EyeAddestra: il campo a %d %d %d (%.0f m dalla capitale, giro %d)"), X, Y, M.Height, Rad * VoxelSize / 100.f, Pass);
				return true;
			}
			return false;
		}

		void Put(AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z, uint8 T) { W->SetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z), T); }
		uint8 Get(const AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z) { return W->GetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z)) & 0x7F; }

		constexpr uint8 WhiteFlag = Cloth;
		void Flag(AEyeVoxelWorld* W, uint8 T) { for (int32 y = 1; y <= 5; ++y) for (int32 z = 8; z <= 11; ++z) { Put(W, 17, y, z, T); } }

		constexpr int32 DollX = -12;
		int32 DollY(int32 k) { return (k - 1) * 9; }
		/** Un manichino: gambe, busto largo tre, braccia, testa coll'occhio acceso. */
		template<class F> void EachDoll(int32 k, F&& Do)
		{
			const int32 Y = DollY(k);
			for (int32 z = 0; z < 2; ++z) { Do(Y - 1, z, 0); Do(Y + 1, z, 0); }
			for (int32 z = 2; z < 4; ++z) { for (int32 y = -1; y <= 1; ++y) { Do(Y + y, z, 1); } }
			Do(Y, 4, 2);
		}

		void Build(AEyeVoxelWorld* W, int32 Faction)
		{
			EyeNet::FApplyScope Here;   // ognuno se lo costruisce da se', sempre uguale: non passa dalla rete
			const uint8 Wall = Faction == 1 ? MarbleGold : (Faction == 2 ? BoneRib : ConcreteDark);
			const uint8 Trim = Faction == 1 ? HaloGold : (Faction == 2 ? Chitin : FleshRed);
			const uint8 Floor = Faction == 1 ? Tile : (Faction == 2 ? Moss : Concrete);
			const uint8 Glow = Faction == 1 ? Lamp : (Faction == 2 ? NeonGreen : NeonRed);
			for (int32 x = X0 - 3; x <= X1 + 3; ++x)
			for (int32 y = -Side - 3; y <= Side + 3; ++y)
			{
				const bool bIn = x >= X0 && x <= X1 && FMath::Abs(y) <= Side;
				for (int32 z = 0; z <= 56; ++z) { Put(W, x, y, z, 0); }
				Put(W, x, y, -1, bIn ? (FMath::Abs(y) <= 1 ? Trim : Floor) : (uint8)Dirt);   // la striscia al centro dice da che parte si va
				for (int32 z = -2; z >= -10; --z) { if (Get(W, x, y, z) == 0) { Put(W, x, y, z, Dirt); } }
				if (!bIn) { continue; }
				const bool bRim = x == X0 || x == X1 || FMath::Abs(y) == Side;
				const bool bCross = x == GateA || x == GateB || x == GateC || x == GateD;
				if (!bRim && !bCross) { continue; }
				const bool bPost = bRim && ((x - X0) % 11 == 0 || (bCross && FMath::Abs(y) == Side));
				const bool bDoor = (bCross || x == X1) && FMath::Abs(y) <= 3;
				for (int32 z = 0; z < WallH + (bPost ? 2 : 0); ++z)
				{
					uint8 T = z == WallH - 1 ? Trim : Wall;
					if (bPost && z == WallH + 1) { T = Glow; }
					if (bDoor && z < 5) { T = x == GateB ? (uint8)Brick : (uint8)0; }   // la seconda porta e' murata: si passa rompendo
					if (T) { Put(W, x, y, z, T); }
				}
			}
			// i tre manichini, davanti a un muretto che ferma i colpi
			for (int32 k = 0; k < 3; ++k) { EachDoll(k, [&](int32 y, int32 z, int32 Part) { Put(W, DollX, y, z, Part == 2 ? NeonRed : (Part == 1 ? Cloth : Plank)); }); }
			// i rottami coi circuiti (seguaci), il cerchio del punto con l'asta, la piazzola d'uscita
			if (Faction == 0) { for (int32 k = 0; k < 2; ++k) { const int32 Wx = 1 + k * 4, Wy = k ? 7 : -7; Put(W, Wx, Wy, 0, ScrapWall); Put(W, Wx + 1, Wy, 0, Electronics); Put(W, Wx, Wy + 1, 0, RustMetal); } }
			for (int32 a = 0; a < 72; ++a) { const float An = a * PI / 36.f; Put(W, 17 + FMath::RoundToInt(FMath::Cos(An) * 6.f), FMath::RoundToInt(FMath::Sin(An) * 6.f), -1, Glow); }
			for (int32 z = 0; z < 12; ++z) { Put(W, 17, 0, z, Steel); }
			Flag(W, WhiteFlag);
			for (int32 x = 37; x <= 42; ++x) for (int32 y = -3; y <= 3; ++y) { Put(W, x, y, -1, Glow); }
			EyeBleeding::ClearWrecks();
			UE_LOG(LogTemp, Display, TEXT("EyeAddestra: campo costruito (fazione %d)"), Faction);
		}

		void Go(int32 Step, AEyeSurvivor* P)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeAddestra: passo %d dopo %.1f s"), Step, S.T);
			S.Step = Step; S.T = 0.f; S.Hold = 0.f; S.Page = 0;
			if (Step > Walk) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(TEXT("pickup"), 0.9f, 1.3f); } }
		}

		void Finish(AEyeSurvivor* P, bool bWon)
		{
			UE_LOG(LogTemp, Display, TEXT("EyeAddestra: %s"), bWon ? TEXT("VINTO, si va nella capitale") : TEXT("lasciato, si resta qui"));
			S.Step = Over; S.T = 0.f;
			Remember(true);
			EyeBleeding::ClearWrecks();
			if (!bWon)
			{
				P->ShowMessage(TEXT("HAI LASCIATO IL CAMPO: SEI NELLA GUERRA. TIENI K PER ANDARE NELLA TUA CAPITALE"), 6.f, true);
				return;
			}
			FVector To = P->GetBirthPoint();
			if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P); W && To.Z <= 0.f) { To.Z = W->GroundZ(To) + 4.f; }
			P->Teleport(To);
			P->SetView(50.f, 0.f);
			P->Heal(100.f);
			EyeReward::Show(P, EyeReward::Good, TEXT("ADDESTRAMENTO VINTO"), FString::Printf(TEXT("BENVENUTO NELLA CAPITALE. ORA COMBATTI PER I %s"), EyeFaction::Name(P->GetFaction())), FLinearColor(1.f, 0.78f, 0.25f), 50, TEXT("DENTI D'ORO"));
			P->GiveItem(EyeItems::Teeth, 50);
			if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(P)) { Bot->Say(TEXT("Eccoci nella capitale. A nord gli hangar e la torre, a ovest ospedale e caserme, a est mercato e mezzi, a sud la piazza del governo. Sotto la nave c'e' il tuo bunker.")); }
			if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(TEXT("ship_launch"), 0.7f, 1.5f); }
		}

		void Begin(AEyeSurvivor* P) { P->Teleport(At(X0 + 6, 0.f, 0.1f)); P->SetView(0.f, 0.f); }

		/** La prova: fa quello che farebbe chi gioca, e fotografa ogni passo. */
		void Play(AEyeSurvivor* P, AEyeVoxelWorld* W)
		{
			static int32 Shown = -1, Shots = 0;
			static const bool bQuit = FParse::Param(FCommandLine::Get(), TEXT("EyeAddestraVia"));
			if (Shown != S.Step && S.T > 1.6f)
			{
				Shown = S.Step;
				FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Addestra_%d_%d"), P->GetFaction(), S.Step), true, false);
			}
			if (S.Step == Over)
			{
				if (S.T > 6.f && Shots == 0)
				{
					Shots = 1;
					const float D = FVector::Dist2D(P->GetActorLocation(), P->GetBirthPoint()) / 100.f;
					UE_LOG(LogTemp, Display, TEXT("EyeAddestra: FINE %s (dalla capitale %.0f m, arti persi %d, sangue %d, vita %.0f)"), (bQuit ? D > 200.f : D < 30.f) && !EyeBleeding::IsBleeding() ? TEXT("OK") : TEXT("SBAGLIATO"), D, P->GetLostLimbs(), EyeBleeding::IsBleeding() ? 1 : 0, P->GetHealth());
				}
				return;
			}
			if (S.T < 3.f) { return; }
			switch (S.Step)
			{
			case Walk:  P->Teleport(At(GateA + 3, 0.f, 0.1f)); break;
			case Shoot: if (bQuit) { P->Teleport(At(0.f, 220.f, 40.f)); } else { for (int32 k = 0; k < 3; ++k) { EachDoll(k, [&](int32 y, int32 z, int32) { if (z > 1) { W->SetVoxel(FIntVector(S.C.X + DollX, S.C.Y + y, S.C.Z + z), 0); } }); } } break;
			case Break: for (int32 y = -1; y <= 1; ++y) for (int32 z = 0; z < 4; ++z) { W->SetVoxel(FIntVector(S.C.X + GateB, S.C.Y + y, S.C.Z + z), 0); } P->Teleport(At(GateB + 3, 0.f, 0.1f)); break;
			case Heal:
				if (P->GetFaction() == 0) { P->Teleport(At(S.T < 6.f ? 1.f : 5.f, S.T < 6.f ? -5.f : 5.f, 0.1f)); }
				else if (P->GetFaction() == 2 && !P->IsExecuting()) { P->Teleport(At(1.f, -5.f, 0.1f)); P->StartMeal(); }
				break;
			case Take:  P->Teleport(At(14.f, 0.f, 0.1f)); break;
			case Learn: P->Teleport(At(GateD + 4, 0.f, 0.1f)); break;
			case Exit:  P->Teleport(At(39.f, 0.f, 0.1f)); break;
			default: break;
			}
		}
	}

	// la CAMPAGNA (Terra/EyeStory.h) passa di qui: il riquadro, la meta e il silenzio degli altri servono anche a lei
	bool Active() { return (S.Step > Off && S.Step < Over) || EyeStory::Active(); }
	void Forget() { Remember(false); S = FState(); EyeStory::Forget(); }

	void Tick(AEyeSurvivor* P, float Dt)
	{
		EyeStory::Tick(P, Dt);
		if (EyeStory::Active()) { return; }
		if (!P || !P->GetWorld() || !P->IsReady()) { return; }
		if (S.World.Get() != P->GetWorld()) { S = FState(); S.World = P->GetWorld(); }
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P);
		if (!W) { return; }
		S.T += Dt;
		if (!S.bAsked)
		{
			if (S.T < 0.5f) { return; }
			S.bAsked = true;
			if (!Wanted(P)) { return; }
			if (!FindPlace(W, P->GetBirthPoint())) { UE_LOG(LogTemp, Warning, TEXT("EyeAddestra: nessun posto in piano, si parte dalla capitale")); return; }
			Go(Load, P);
			P->ShowMessage(TEXT("TI PORTANO AL CAMPO D'ADDESTRAMENTO..."), 4.f, true);
		}
		if (Test() && Active()) { P->bGodMode = S.Step != Hurt && S.Step != Heal; }
		if (S.Step == Over) { if (Test()) { Play(P, W); } return; }
		if (!Active()) { return; }

		if (S.Step == Load)
		{
			// il campo si prepara: si resta sospesi sopra finche' il terreno non c'e' tutto
			P->Teleport(At(X0 + 6, 0.f, 3.f));
			const bool bThere = W->IsAreaReady(At(0.f, 0.f), 2) && W->IsAreaReady(At(X0, 0.f), 1) && W->IsAreaReady(At(X1, 0.f), 1);
			if (bThere) { Build(W, P->GetFaction()); Begin(P); Go(Walk, P); }
			else if (S.T > 60.f) { UE_LOG(LogTemp, Warning, TEXT("EyeAddestra: il terreno non arriva, si va nella capitale")); Finish(P, true); }
			return;
		}
		// morto li' dentro: si riprende dal campo, dallo stesso passo
		static bool bWasDead = false;
		if (P->IsDead()) { bWasDead = true; return; }
		if (bWasDead) { bWasDead = false; Begin(P); return; }

		const FVector Me = P->GetActorLocation();
		if (FVector::Dist2D(Me, At(0.f, 0.f)) > LeaveAt) { Finish(P, false); return; }
		const int32 X = AheadOf(P);
		switch (S.Step)
		{
		case Walk: if (X > GateA) { Go(Shoot, P); } break;
		case Shoot:
		{
			int32 Down = 0;
			for (int32 k = 0; k < 3; ++k)
			{
				if (!S.bDown[k])
				{
					int32 Lost = 0;
					EachDoll(k, [&](int32 y, int32 z, int32) { Lost += Get(W, DollX, y, z) == 0; });
					if (Lost >= 3)
					{
						S.bDown[k] = true;
						if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Debris(At(DollX, DollY(k), 2.f), BlockColor(Cloth), 14, FVector(0, 0, 200.f), 300.f, 12.f); }
						EyeNet::FApplyScope Here;
						EachDoll(k, [&](int32 y, int32 z, int32) { Put(W, DollX, y, z, 0); });
						if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play(TEXT("metal_break"), At(DollX, DollY(k), 2.f), 1.f, 1.f, 6000.f); }
					}
				}
				Down += S.bDown[k];
			}
			if (Down == 3 || X > GateB) { Go(X > GateB ? Hurt : Break, P); }
			break;
		}
		case Break: if (X > GateB) { Go(Hurt, P); } break;
		case Hurt:
			// una mina vera: si impara a curarsi curandosi
			if (S.T < 1.f) { break; }
			if (EyeBleeding::Maim(P))
			{
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Fireball(Me + FVector(120.f, -120.f, 20.f), 180.f); }
				if (P->GetFaction() != 1) { EyeBleeding::AddWreck(At(1.f, -7.f)); EyeBleeding::AddWreck(At(5.f, 7.f)); }
				P->Heal(100.f);
				Go(Heal, P);
			}
			else if (S.T > 12.f) { Go(Take, P); }
			break;
		case Heal:
			if (!P->GetLostLimbs() && !EyeBleeding::IsBleeding()) { Go(Take, P); }
			break;
		case Take:
			if (FVector::Dist2D(Me, At(17.f, 0.f)) < 6.5f * VoxelSize)
			{
				S.Hold += Dt;
				if (S.Hold >= HoldTime)
				{
					{
						EyeNet::FApplyScope Here;
						Flag(W, P->GetFaction() == 1 ? HaloGold : (P->GetFaction() == 2 ? NeonGreen : NeonRed));
					}
					P->ShowMessage(TEXT("PUNTO PRESO: LA BANDIERA E' TUA"), 3.f, true);
					Go(Learn, P);
				}
			}
			else { S.Hold = FMath::Max(0.f, S.Hold - Dt); }
			break;
		case Learn:
			S.Hold += Dt;
			if (S.Hold >= PageTime) { S.Hold = 0.f; if (++S.Page >= 5) { Go(Exit, P); } }
			break;
		case Exit: if (X >= 37 && FMath::Abs(Me.Y / VoxelSize - S.C.Y) < 5.f) { Finish(P, true); } break;
		default: break;
		}
		if (Test()) { Play(P, W); }
	}

	bool GetGoal(FVector& Out)
	{
		if (EyeStory::Active()) { return EyeStory::GetGoal(Out); }
		switch (S.Step)
		{
		case Walk:  Out = At(GateA + 1, 0.f, 2.f); return true;
		case Shoot: for (int32 k = 0; k < 3; ++k) { if (!S.bDown[k]) { Out = At(DollX, DollY(k), 3.f); return true; } } return false;
		case Break: Out = At(GateB, 0.f, 2.f); return true;
		case Take:  Out = At(17.f, 0.f, 3.f); return true;
		case Exit:  Out = At(39.f, 0.f, 2.f); return true;
		default: return false;
		}
	}

	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar)
	{
		Out.Reset();
		OutBar = -1.f;
		if (EyeStory::Active()) { return EyeStory::GetPanel(P, OutTitle, Out, OutBar); }
		if (!Active() || !P) { return false; }
		const int32 F = P->GetFaction();
		OutTitle = FString::Printf(TEXT("ADDESTRAMENTO  %d / 7"), FMath::Clamp(S.Step - Load - (S.Step > Hurt ? 1 : 0), 1, 7));
		switch (S.Step)
		{
		case Load: Out = { TEXT("IL CAMPO SI PREPARA...") }; break;
		case Walk:
			Out = { TEXT("SEGUI LA STRISCIA A TERRA FINO ALLA PRIMA PORTA"), TEXT("W A S D CAMMINI   SHIFT CORRI   SPAZIO SALTI   CTRL TI ABBASSI"),
				F == 1 ? TEXT("SPAZIO TENUTO IN ARIA: VOLI") : (F == 2 ? TEXT("CONTRO UN MURO CONTINUI A CAMMINARE: TI ARRAMPICHI") : TEXT("SPAZIO TENUTO MENTRE CADI: PLANI")) };
			break;
		case Shoot: Out = { TEXT("ABBATTI I TRE MANICHINI"), TEXT("CLIC SINISTRO COLPISCI DA LONTANO   E COLPISCI DA VICINO   ROTELLA CAMBI ATTACCO   P ABILITA' DELLA CLASSE"), TEXT("OGNI NEMICO SI ROMPE A PEZZI: SENZA GAMBE CADE") }; break;
		case Break: Out = { F == 2 ? TEXT("LA PORTA E' MURATA: SCAVA CON LE ZAMPE (E) E PASSA") : TEXT("LA PORTA E' MURATA: ROMPI I MATTONI E PASSA"), TEXT("TUTTO QUELLO CHE VEDI SI PUO' ROMPERE: MURI, PALAZZI, VEICOLI, NAVI") }; break;
		case Hurt: Out = { TEXT("ATTENTO A DOVE METTI I PIEDI...") }; break;
		case Heal: Out = { TEXT("HAI PERSO UN BRACCIO E SANGUINI: SE NON TI CURI MUORI"), EyeBleeding::HowTo(F),
			F == 0 ? TEXT("QUI CI SONO DUE ROTTAMI: IL PRIMO FERMA IL SANGUE, IL SECONDO RIFA' IL BRACCIO") : TEXT("IN BATTAGLIA FALLO AL RIPARO") }; break;
		case Take:
			Out = { TEXT("PRENDI IL PUNTO: RESTA NEL CERCHIO ATTORNO ALLA BANDIERA"), TEXT("IN GUERRA E' UGUALE, MA PRIMA SPEGNI IL GENERATORE: E' LUI CHE TIENE ACCESO LO SCUDO"), TEXT("DA DENTRO LO SCUDO SI SPARA FUORI, DA FUORI NON SI SPARA DENTRO") };
			OutBar = S.Hold / HoldTime;
			break;
		case Learn:
			switch (S.Page)
			{
			case 0: Out = { TEXT("TRE FAZIONI, UNA GUERRA SOLA: SEGUACI ROSSI, FEDELI ORO, FNORD VERDI"), FString::Printf(TEXT("TU COMBATTI PER I %s"), EyeFaction::Name(F)), TEXT("I BANDITI SONO SINTETICI: NEMICI DI TUTTI") }; break;
			case 1: Out = { TEXT("OGNI CITTA' HA DEI PUNTI: PRENDILI TUTTI E LA CITTA' E' DELLA TUA FAZIONE"), TEXT("DA UNA CITTA' TUA SI ATTACCA QUELLA ACCANTO. M: LA MAPPA DELLA GUERRA") }; break;
			case 2: Out = { TEXT("OGNI GIOCATORE E' UN GENERALE CON LA SUA NAVE. IL MONDO E' LO STESSO PER TUTTI"), TEXT("STESSA FAZIONE: ALLEATI. FAZIONE DIVERSA: NEMICI"), TEXT("QUELLO CHE ROMPI O CONQUISTI LO VEDONO ANCHE GLI ALTRI") }; break;
			case 3: Out = { TEXT("BLOC MAIUSC TENUTO: GLI ORDINI AI TUOI SOLDATI"), TEXT("TIENI T: CHIAMI UN VEICOLO. F: SALI. SOLO QUELLI DELLA TUA FAZIONE, QUELLI NEMICI SI DISTRUGGONO") }; break;
			default: Out = { TEXT("LA TUA NAVE TI ASPETTA NELLA CAPITALE: PORTA NELLO SPAZIO E SUGLI ALTRI PIANETI"), TEXT("TIENI K 3 SECONDI: TORNI NELLA CAPITALE DA OVUNQUE") }; break;
			}
			OutBar = (S.Page + S.Hold / PageTime) / 5.f;
			break;
		case Exit: Out = { TEXT("SALI SULLA PIAZZOLA ACCESA IN FONDO: TI PORTANO NELLA CAPITALE"), TEXT("LI' COMINCIA IL GIOCO") }; break;
		default: break;
		}
		if (S.Step != Load && S.Step != Exit) { Out.Add(TEXT("NON TI SERVE? ESCI DAL CAMPO E SEI SUBITO NELLA GUERRA")); }
		return true;
	}
}
