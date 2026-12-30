// EYE IN THE SKY - (Claude di Manu) LA CITTA' DI SOTTO, la seconda meta' del primo capitolo (EyeStory.h, TRAMA.md parte 3).
// Sei libero: B-E-P-E ti dice le vie, tu scegli. Il Pozzo (l'ascensore dei Seguaci: gli menti, o te lo prendi), la torre (in cima la
// terra e' sottile), il parcheggio (la rampa e' franata: accanto c'e' un gasometro), o scavi dove vuoi. I Seguaci sono robot che non
// capiscono: ti fermano, ci parli, gli racconti quello che vuoi, e poi fanno il protocollo di istruzione. Le armi di chi cade si prendono.
// Sopra c'e' la loro basetta: tre bersagli, la base che salta, la nave che B-E-P-E apre, e la radio con chi lo guida.
// Il posto lo scrive Terra/EyeDeepCity.cpp; il risveglio sta in Terra/EyeAwakening.cpp.
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeBepe.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeDoll.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeShots.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTalk.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Net/EyeNet.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"

using namespace EyeTerra;
using namespace EyeStory;
using namespace EyeAwakening;

namespace EyeDescent
{
	namespace
	{
		constexpr float TopH = EyeDeep::Top - EyeDeep::Floor;   // la superficie, contata dalle strade di sotto
		constexpr float LiftTime = 25.f;
		AEyeVoxelWorld* DW = nullptr;

		// ------------------------------------------------------------ le squadre
		enum class EMood : uint8 { Calm, Halt, Talk, Grace, Pass, Fight };
		struct FSquad
		{
			TArray<TWeakObjectPtr<AEyeTerraEnemy>> L;   // il primo e' chi parla
			TArray<float> Hp;
			int32 Node = 0;                              // il dialogo (0: non parlano)
			FVector A = FVector::ZeroVector, B = FVector::ZeroVector;   // la ronda
			float Yaw = 0.f, T = 0.f, March = 0.f;
			EMood Mood = EMood::Calm;
			int32 Gun = -1;                              // l'arma che lascia chi comanda
			bool bTold = false;
		};
		TArray<FSquad> Squads;
		struct FLoot { FVector At; int32 Gun = -1; TWeakObjectPtr<USceneComponent> Model; TWeakObjectPtr<UPointLightComponent> Lamp; };
		TArray<FLoot> Loot;
		TArray<TWeakObjectPtr<AEyeTerraEnemy>> Corpses;

		TWeakObjectPtr<UStaticMeshComponent> Platform;
		TArray<TWeakObjectPtr<UPointLightComponent>> BaseLights;
		int32 Talker = -1, Tales = 0, Stage = 0, Waves = 0, FilmN = 0, GasFull = 0, GenFull = 0, AntFull = 0, TankFull = 0;
		float Ambient = 8.f, Truce = -1.f, Reinf = 30.f, SafeT = 0.f, HeldT = 0.f, Hint = 0.f;
		int32 RampTold = 0;   // quante cose ha gia' detto sulla rampa
		bool bDressed = false, bMustered = false, bGasGone = false, bBaseUp = false, bQuietBase = false, bHigh = false, bRadioDone = false, bAway = true, bLifted = false;
		float ShipT = 0.f;
		FVector ShipHome = FVector::ZeroVector;
		FVector Safe = FVector::ZeroVector, CamDeck = FVector::ZeroVector;

		void PutU(int32 U, int32 V, int32 H, uint8 T) { EyeStory::Put(DW, U + EyeDeep::StoryU, V - EyeDeep::StoryV, H + EyeDeep::Floor - EyeDeep::StoryZ, T); }
		uint8 GetU(int32 U, int32 V, int32 H) { return EyeStory::Get(DW, U + EyeDeep::StoryU, V - EyeDeep::StoryV, H + EyeDeep::Floor - EyeDeep::StoryZ); }
		FIntVector Cell(int32 U, int32 V, int32 H) { return FIntVector(U + EyeDeep::StoryU, V - EyeDeep::StoryV, H + EyeDeep::Floor - EyeDeep::StoryZ); }
		FVector2D MyUv(const FVector& P) { return FVector2D(P.X / VoxelSize - S.C.X - EyeDeep::StoryU, P.Y / VoxelSize - S.C.Y + EyeDeep::StoryV); }
		FVector ShipFeet() { return Uv(EyeDeep::PadU, EyeDeep::PadV, TopH); }
		FVector Cabin(float H) { return Uv(EyeDeep::LiftU, EyeDeep::LiftV, H); }
		void Bomb(const FVector& A, float R, float D, AActor* By) { S.bOwnBomb = true; DW->Detonate(A, R, D, By); S.bOwnBomb = false; }
		void Mark(AEyeTerraEnemy* E, bool bTruce) { if (!E) { return; } if (bTruce) { E->Tags.AddUnique(TEXT("Tregua")); } else { E->Tags.Remove(TEXT("Tregua")); } }
		int32 Count(const FIntVector& Lo, const FIntVector& Hi, uint8 T = 0) { int32 N = 0; for (int32 u = Lo.X; u <= Hi.X; ++u) for (int32 v = Lo.Y; v <= Hi.Y; ++v) for (int32 h = Lo.Z; h <= Hi.Z; ++h) { const uint8 Q = GetU(u, v, h); N += T ? Q == T : Q != 0; } return N; }

		AEyeTerraEnemy* Robot(AEyeSurvivor* P, const FVector& Feet, float Yaw, const TCHAR* Name, bool bTruce)
		{
			AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Feet + FVector(0.f, 0.f, 8.f), 0);   // 0: l'Occhio
			if (!E) { return nullptr; }
			E->NpcName = Name;
			E->SetActorRotation(FRotator(0.f, Yaw, 0.f));
			E->SetPost(E->GetActorLocation(), Yaw, true);
			Mark(E, bTruce);
			return E;
		}
		FSquad& Squad(AEyeSurvivor* P, const TCHAR* Boss, int32 Node, int32 Gun, const FVector& At0, float Yaw, std::initializer_list<FVector2D> Others)
		{
			FSquad& Q = Squads.AddDefaulted_GetRef();
			Q.Node = Node; Q.Gun = Gun; Q.A = Q.B = At0; Q.Yaw = Yaw;
			if (AEyeTerraEnemy* E = Robot(P, At0, Yaw, Boss, true)) { Q.L.Add(E); Q.Hp.Add(E->GetHealth()); }
			int32 k = 0;
			for (const FVector2D& O : Others)
			{
				const FVector F = At0 + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(O.X, O.Y, 0.f));
				if (AEyeTerraEnemy* E = Robot(P, F, Yaw, k++ ? TEXT("SEGUACE DELL'OCCHIO") : TEXT("UNITA' QUATTRO"), true)) { Q.L.Add(E); Q.Hp.Add(E->GetHealth()); }
			}
			return Q;
		}
		AEyeTerraEnemy* Boss(const FSquad& Q) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead()) { return E.Get(); } } return nullptr; }
		bool Sees(const AEyeTerraEnemy* E, const FVector& Eye)
		{
			const FVector From = E->GetActorLocation() + FVector(0.f, 0.f, 70.f), D = Eye - From;
			const float L = (float)D.Size();
			if (L < 120.f) { return true; }
			FIntVector Vx; FVector Hit, Nm; float Dist = 0.f;
			return !DW->Raycast(From, D / L, L - 60.f, Vx, Hit, Nm, Dist);
		}
		void Fight(AEyeSurvivor* P, FSquad& Q)
		{
			if (Q.Mood == EMood::Fight) { return; }
			Q.Mood = EMood::Fight; Q.T = 0.f;
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead()) { Mark(E.Get(), false); E->Provoke(P->GetActorLocation()); E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, false); } }
			Sound(P, TEXT("bell"), 0.8f, 1.35f);
		}
		void Stand(FSquad& Q, const FVector& Me, float Dt)
		{
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead()) { E->FaceTo((Me - E->GetActorLocation()).Rotation().Yaw, Dt); } }
		}
		void Hold(FSquad& Q) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead()) { E->SetPost(E->GetActorLocation(), E->GetActorRotation().Yaw, true); } } }

		void Drop(AEyeSurvivor* P, const FVector& At0, int32 Gun)
		{
			if (Gun < 0 || (S.GunsMask & (1 << Gun)) || !S.Props.IsValid()) { return; }
			for (const FLoot& Q : Loot) { if (Q.Gun == Gun) { return; } }
			FLoot Q; Q.Gun = Gun;
			Q.At = FVector(At0.X, At0.Y, DW->GroundNear(At0 + FVector(0.f, 0.f, 60.f), 400.f) + 6.f);
			S.CopyGun = Gun;
			Q.Model = P->StoryRifle(S.Props.Get(), FTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 82.f), Q.At));
			S.CopyGun = RifleSlot;
			Q.Lamp = S.Props->Light(Q.At + FVector(0.f, 0.f, 70.f), FLinearColor(0.45f, 1.f, 0.8f), 1500.f, 260.f);
			Loot.Add(Q);
		}
		const TCHAR* GunName(int32 G) { switch (G) { case 1: return TEXT("IL FUCILE A POMPA"); case 3: return TEXT("IL PICCONE"); case 5: return TEXT("IL FUCILE A RAGGI"); case 6: return TEXT("IL LANCIARAZZI"); default: return TEXT("L'ARMA"); } }
		void TakeLoot(AEyeSurvivor* P)
		{
			if (S.bLock || EyeTalk::On() && !EyeTalk::OnRadio() || S.bMineUse) { return; }
			const FVector Me = P->GetActorLocation();
			for (int32 k = 0; k < Loot.Num(); ++k)
			{
				FLoot& Q = Loot[k];
				if (FVector::Dist(Me, Q.At) > 210.f) { continue; }
				S.Prompt = FString::Printf(TEXT("F   PRENDI %s"), GunName(Q.Gun)); S.bMineUse = true;
				if (!S.bUse && !Test()) { return; }
				S.GunsMask |= 1 << Q.Gun; S.WantGun = Q.Gun;
				if (USceneComponent* C = Q.Model.Get()) { C->DestroyComponent(true); }
				if (UPointLightComponent* C = Q.Lamp.Get()) { C->DestroyComponent(); }
				Sound(P, TEXT("reload_mag"), 1.f, 0.9f); Sound(P, TEXT("pickup"), 0.9f, 1.f);
				static bool bTold = false;
				Say(TEXT(""), Q.Gun == 3 ? TEXT("UN PICCONE. LA TERRA E' TERRA: ADESSO POSSO PASSARE DOVE VOGLIO.") : TEXT("ERA SUA. ADESSO E' MIA."), 2.8f);
				if (!bTold && Q.Gun != 3) { bTold = true; Say(TEXT(""), TEXT("1, 2, 3: CAMBIO ARMA."), 2.6f); }
				Loot.RemoveAt(k);
				return;
			}
		}

		// ------------------------------------------------------------ i dialoghi coi Seguaci: cosa succede dopo
		void Talked(AEyeSurvivor* P, FSquad& Q)
		{
			AEyeTerraEnemy* E = Boss(Q);
			Q.bTold = true; Q.T = 0.f;
			if (EyeTalk::Take(EyeTalk::Pass)) { Q.Mood = EMood::Pass; S.bPassed = true; Hold(Q); Say(BEPE, S.bSent ? TEXT("HA FUNZIONATO. ...NON CHE STESSI ASCOLTANDO.") : TEXT("CI HA CREDUTO. SALI, SALI, PRIMA CHE GLI VENGA UN PENSIERO."), 3.2f); return; }
			if (EyeTalk::Take(EyeTalk::OneLess))
			{
				for (int32 k = 1; k < Q.L.Num(); ++k)
				{
					AEyeTerraEnemy* O = Q.L[k].Get();
					if (!O || O->IsDead() || !E) { continue; }
					const FVector D = (O->GetActorLocation() - E->GetActorLocation()).GetSafeNormal();
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Flash(E->GetActorLocation() + D * 80.f + FVector(0.f, 0.f, 40.f), FLinearColor(1.f, 0.5f, 0.2f), 8.f, 900.f, 0.15f); FX->Sparks(O->GetActorLocation() + FVector(0.f, 0.f, 40.f), D, 60, FLinearColor(1.f, 0.7f, 0.3f), 800.f); }
					SoundAt(P, TEXT("explosion_near"), O->GetActorLocation(), 0.8f, 1.5f);
					O->DebugKill(D);
					break;
				}
				Q.Mood = EMood::Grace; Q.T = 6.f; Hold(Q); return;   // quattro secondi di vantaggio
			}
			if (EyeTalk::Take(EyeTalk::Broken))
			{
				if (E) { if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Sparks(E->GetActorLocation() + FVector(0.f, 0.f, 60.f), FVector::UpVector, 80, FLinearColor(1.f, 0.7f, 0.3f), 700.f); } SoundAt(P, TEXT("explosion_near"), E->GetActorLocation(), 0.8f, 1.6f); E->DebugKill(FVector(0.f, 0.f, 1.f)); }
				Say(TEXT("SEGUACE DELL'OCCHIO"), TEXT("ISTRUTTORE ASSENTE. LEZIONE SOSPESA. ATTENDERE UN ISTRUTTORE."), 3.6f);
				Q.Mood = EMood::Pass; Hold(Q); return;
			}
			if (EyeTalk::Take(EyeTalk::Early)) { Q.Mood = EMood::Grace; Q.T = 0.f; Hold(Q); if (!S.bSent) { Say(BEPE, TEXT("DIECI SECONDI! CORRI! O SPARA! DECIDI TU, MA VELOCE!"), 3.f); } return; }
			Fight(P, Q);
		}

		void Patrols(AEyeSurvivor* P, float Dt)
		{
			const FVector Me = P->GetActorLocation(), Eye = P->GetEye();
			Ambient -= Dt;
			for (int32 i = 0; i < Squads.Num(); ++i)
			{
				FSquad& Q = Squads[i];
				// chi cade lascia l'arma; chi viene colpito smette di parlare
				bool bHit = false;
				for (int32 k = 0; k < Q.L.Num(); ++k)
				{
					AEyeTerraEnemy* E = Q.L[k].Get();
					if (!E) { continue; }
					if (E->IsDead())
					{
						if (!Corpses.Contains(E)) { Corpses.Add(E); if (k == 0) { Drop(P, E->GetActorLocation(), Q.Gun); } if (Q.Mood != EMood::Pass && Q.Mood != EMood::Grace) { bHit = true; } }
						continue;
					}
					if (Q.Hp.IsValidIndex(k) && E->GetHealth() < Q.Hp[k] - 0.5f) { bHit = true; }
				}
				AEyeTerraEnemy* E = Boss(Q);
				if (!E) { continue; }
				if (bHit && Q.Mood != EMood::Fight && Q.Mood != EMood::Talk) { Fight(P, Q); if (Q.Node == EyeTalk::Camp) { S.bPassed = false; } continue; }
				const float D = (float)FVector::Dist(E->GetActorLocation(), Me);
				Q.T += Dt;
				switch (Q.Mood)
				{
				case EMood::Calm:
				{
					if (Q.A != Q.B)
					{
						// la ronda: avanti e indietro, in fila
						Q.March -= Dt;
						if (Q.March <= 0.f)
						{
							Q.March = 1.2f;
							if (FVector::Dist2D(E->GetActorLocation(), Q.B) < 260.f) { Swap(Q.A, Q.B); }
							const FVector Dir = (Q.B - E->GetActorLocation()).GetSafeNormal2D();
							int32 n = 0;
							for (const TWeakObjectPtr<AEyeTerraEnemy>& W : Q.L) { if (W.IsValid() && !W->IsDead()) { W->SetPost(FMath::Lerp(E->GetActorLocation(), Q.B, 0.f) + Dir * (420.f - n * 230.f) + FVector::CrossProduct(FVector::UpVector, Dir) * ((n % 2) * 160.f), Dir.Rotation().Yaw, true); ++n; } }
						}
					}
					if (Ambient < 0.f && D < 2600.f && D > 1000.f && !S.Lines.Num())
					{
						static const TCHAR* const Mutter[6] = { TEXT("LEZIONE UNO: L'OCCHIO VEDE. RIPETERE. LEZIONE UNO: L'OCCHIO VEDE."), TEXT("FORME DI VITA TROVATE OGGI: ZERO. OTTIMO LAVORO. CONTINUARE."), TEXT("DOMANDA: PERCHE' CERCHIAMO? RISPOSTA: SI CERCA."),
							TEXT("LA LUCE E' ACCESA. NESSUNO HA CHIESTO LA LUCE."), TEXT("HO ISTRUITO QUELLA MACCHINA. NON HA RISPOSTO. L'HO DISTRUTTA."), TEXT("TURNO DI GUARDIA NUMERO UN MILIONE E SEI. NIENTE DA SEGNALARE.") };
						static int32 N = 0;
						Say(*E->NpcName, Mutter[N++ % 6], 3.6f); Ambient = FMath::FRandRange(16.f, 26.f);
					}
					if (D < (Q.Node ? 1050.f : 1500.f) && !S.bLock && !EyeTalk::On() && Sees(E, Eye))
					{
						Q.Mood = EMood::Halt; Q.T = 0.f; Hold(Q);
						if (!Q.Node) { Say(*E->NpcName, TEXT("GAS. FORMA DI VITA VICINO AL GAS. ISTRUZIONE ABBREVIATA."), 3.f); }
						else { Quiet(); Say(*E->NpcName, TEXT("ALT. FERMO LI'. IDENTIFICARSI."), 2.6f); }
						SoundAt(P, TEXT("bell"), E->GetActorLocation(), 0.6f, 1.6f);
						if (AEyeBepe* B = S.Bepe.Get()) { B->Feel(EBepeMood::Scared); }
					}
					break;
				}
				case EMood::Halt:
					Stand(Q, Me, Dt);
					if (!Q.Node) { if (Q.T > 2.6f) { Fight(P, Q); } break; }
					if (D > 2400.f) { Q.Mood = EMood::Calm; break; }
					if (S.bLock || EyeTalk::On()) { break; }
					S.Prompt = TEXT("F   PARLACI"); S.bMineUse = true;
					if (S.bUse || D < 420.f || (Test() && Q.T > 1.5f))
					{
						Q.Mood = EMood::Talk; Talker = i; S.bLock = true; S.Screen = EScreen::Talk; Quiet();
						if (D > 520.f) { const FVector To = Me + (E->GetActorLocation() - Me).GetSafeNormal2D() * 300.f; E->SetPost(To, (Me - To).Rotation().Yaw, true, true); }
						EyeTalk::Start(Q.Node, E);
						break;
					}
					if (Q.T > 11.f) { Say(*E->NpcName, TEXT("SILENZIO: SINTOMO DI VITA. DISTRUGGERE."), 2.8f); Fight(P, Q); }
					break;
				case EMood::Talk: Stand(Q, Me, Dt); break;
				case EMood::Grace:
					Stand(Q, Me, Dt);
					if (Q.T > 10.f) { Say(*E->NpcName, TEXT("TEMPO SCADUTO. DISTRUGGERE."), 2.4f); Fight(P, Q); }
					break;
				case EMood::Pass: if (D < 1200.f) { Stand(Q, Me, Dt); } break;
				case EMood::Fight:
					// non ti trovano piu': si torna a insegnare
					if (Q.T > 8.f && D > 6500.f && Q.Node) { Q.Mood = EMood::Calm; for (int32 k = 0; k < Q.L.Num(); ++k) { if (Q.L[k].IsValid()) { Mark(Q.L[k].Get(), true); if (Q.Hp.IsValidIndex(k)) { Q.Hp[k] = Q.L[k]->GetHealth(); } } } }
					break;
				default: break;
				}
			}
		}
		bool AnyFight(const FVector& Me, float R) { for (const FSquad& Q : Squads) { if (Q.Mood == EMood::Fight || Q.Mood == EMood::Halt) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead() && FVector::Dist(E->GetActorLocation(), Me) < R) { return true; } } } } return false; }

		// ------------------------------------------------------------ il gasometro e la frana
		void GasBlast(AEyeSurvivor* P)
		{
			bGasGone = true;
			const FVector G = Uv(EyeDeep::GasU, EyeDeep::GasV, 10.f), F = Uv(EyeDeep::RampU, 156.f, 3.f);
			Bomb(G, 620.f, 160.f, nullptr); DW->DetonateFX(F, 520.f);
			{
				EyeNet::FApplyScope Here;
				FRandomStream R(77);
				for (int32 u = EyeDeep::RampU - 5; u <= EyeDeep::RampU + 5; ++u) for (int32 v = 151; v <= 163; ++v) for (int32 h = 0; h < 8; ++h)
				{
					const float D = FMath::Abs(u + 0.5f - EyeDeep::RampU);
					if (h >= (D < 3.6f ? 0 : 2) + (int32)(R.FRand() * 1.5f) && D < 5.2f && h < 7) { PutU(u, v, h, 0); }
				}
			}
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P))
			{
				FX->Flash(G, FLinearColor(1.f, 0.55f, 0.2f), 60.f, 9000.f, 1.2f);
				FX->Smoke(G, 40, 420.f, FLinearColor(0.14f, 0.12f, 0.11f), 12.f, 260.f); FX->Smoke(F, 26, 240.f, FLinearColor(0.3f, 0.27f, 0.24f), 8.f, 60.f);
				FX->Debris(F, BlockColor(Rubble), 90, FVector(300.f, -500.f, 500.f), 900.f, 16.f);
			}
			Sound(P, TEXT("explosion_near"), 1.f, 0.6f); Sound(P, TEXT("collapse"), 1.f, 0.6f); P->Shake(P, P->GetActorLocation(), 1.6f, 9000.f); S.White = FVector::Dist(G, P->GetActorLocation()) < 4000.f ? 0.5f : 0.f;
			Quiet(); Say(BEPE, TEXT("IO NON TI HO DETTO NIENTE. ...PERO' ADESSO LA RAMPA E' LIBERA."), 4.f);
			S.Way = 2;
		}
		void GasWatch(AEyeSurvivor* P)
		{
			if (bGasGone || !DW->IsAreaReady(Uv(EyeDeep::GasU, EyeDeep::GasV), 0)) { return; }
			auto Shell = [&]() { int32 N = 0; for (int32 k = 0; k < 24; ++k) for (int32 j = -3; j <= 3; ++j) { const float A = k * PI / 12.f, E = j * 0.36f; for (float R : { 6.4f }) { N += GetU(FMath::RoundToInt(EyeDeep::GasU + FMath::Cos(A) * FMath::Cos(E) * R - 0.5f), FMath::RoundToInt(EyeDeep::GasV + FMath::Sin(A) * FMath::Cos(E) * R - 0.5f), FMath::RoundToInt(10.f + FMath::Sin(E) * R - 0.5f)) != 0; } } return N; };
			const int32 N = Shell();
			if (!GasFull) { GasFull = FMath::Max(1, N); return; }
			if (N < GasFull - 3) { GasBlast(P); }
		}

		// ------------------------------------------------------------ L'ASCENSORE
		void Deck(float H) { if (UStaticMeshComponent* C = Platform.Get()) { C->SetWorldLocation(Cabin(H)); } }
		/** Dove sta la cabina: S.T va da 0 a LiftTime. */
		void RideMove(AEyeSurvivor* P, float Dt)
		{
			S.Hold = FMath::Min(LiftTime, S.Hold + Dt);
			const float K = S.Hold / LiftTime, Q = FMath::Lerp(K, FMath::SmoothStep(0.f, 1.f, K), 0.5f), H = TopH * Q;
			Deck(H);
			P->Teleport(Cabin(H) + FVector(-40.f, 0.f, 2.f));
			if (AEyeBepe* B = S.Bepe.Get()) { if (!S.bSent) { B->Carry(Cabin(H) + FVector(70.f, -60.f, 2.f)); } }
			if (AEyeDoll* D = S.Doll.Get()) { D->Place(Cabin(H) + FVector(-40.f, 0.f, 0.f), 0.f); }
		}
		void StartRide(AEyeSurvivor* P)
		{
			Go(1, Ride); S.Hold = 0.f; Tales = 0; Quiet();
			Sound(P, TEXT("bolt"), 1.f, 0.6f); Sound(P, TEXT("factory_hum"), 1.f, 0.9f); P->Shake(P, P->GetActorLocation(), 0.5f, 900.f);
			// la prima ripresa: dal fondo del Pozzo, verso il cielo
			if (!S.Doll.IsValid()) { S.Doll = P->GetWorld()->SpawnActor<AEyeDoll>(); }
			if (AEyeDoll* D = S.Doll.Get()) { FVector Cn; D->Place(Cabin(0.f), 0.f); D->HasHead(true); D->HasHandR(true); D->HasArm(S.bHand); FEyeDollPose U = D->Limp(0.2f, 0.f, 0.f, Cn); U.Neck = FRotator(24.f, 0.f, 0.f); U.Hand[1] = FVector(8.f, 25.f, 84.f); U.Hand[0] = FVector(8.f, -25.f, 84.f); D->Pose(U); }
			TWeakObjectPtr<AEyeSurvivor> Pw = P;
			TArray<EyeShots::FShot> L;
			{
				EyeShots::FShot Q; Q.Shake = 0.4f;
				Q.Keys = { { 0.f, Uv(192.f, 31.f, 2.6f), Cabin(3.f), 56.f }, { 2.4f, Uv(191.4f, 30.f, 2.6f), Cabin(14.f), 62.f }, { 5.6f, Uv(190.6f, 28.f, 2.6f), Cabin(74.f), 74.f } };
				Q.Act = [Pw](float T, float Dt) { if (AEyeSurvivor* M = Pw.Get()) { RideMove(M, Dt); } };
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}

		// ------------------------------------------------------------ LA BASE
		void BuildPad(AEyeSurvivor* P)
		{
			EyeNet::FApplyScope Here;
			S.bPost = true;
			GenFull = Count(FIntVector(EyeDeep::GenU - 1, EyeDeep::GenV - 1, (int32)TopH), FIntVector(EyeDeep::GenU + 1, EyeDeep::GenV + 1, (int32)TopH + 6));
			AntFull = Count(FIntVector(EyeDeep::AntU - 3, EyeDeep::AntV - 3, (int32)TopH), FIntVector(EyeDeep::AntU + 3, EyeDeep::AntV + 3, (int32)TopH + 9));
			TankFull = Count(FIntVector(EyeDeep::TankU - 7, EyeDeep::TankV - 4, (int32)TopH), FIntVector(EyeDeep::TankU + 7, EyeDeep::TankV + 3, (int32)TopH + 7));
			AEyeWingShip::ParkForStory(P, ShipFeet(), 180.f);
			AEyeStoryProps* Pr = S.Props.Get();
			if (Pr)
			{
				struct FThing { const TCHAR* Model; int32 U, V, W, D, H; float Yaw; uint8 Under; };
				static const FThing Things[] = { { TEXT("ARR_R_Casse"), 176, 24, 2, 2, 2, 12.f, Crate }, { TEXT("ARR_R_Casse"), 222, 30, 2, 2, 2, -20.f, CrateMil }, { TEXT("ARR_R_Barile"), 224, 28, 1, 1, 2, 0.f, RustMetal }, { TEXT("ARR_R_Barile"), 225, 29, 1, 1, 2, 40.f, RustMetal },
					{ TEXT("ARR_R_Barile"), 178, 41, 1, 1, 2, 80.f, RustMetal }, { TEXT("ARR_R_Barile"), 180, 42, 1, 1, 2, 10.f, RustMetal }, { TEXT("ARR_R_Casse"), 215, -10, 2, 2, 2, 30.f, Crate }, { TEXT("ARR_R_Casse"), 232, 0, 2, 2, 2, 8.f, CrateMil } };
				for (const FThing& Q : Things)
				{
					for (int32 u = 0; u < Q.W; ++u) for (int32 v = 0; v < Q.D; ++v) for (int32 h = 0; h < Q.H; ++h) { PutU(Q.U + u, Q.V + v, (int32)TopH + h, HiddenHull); }
					Pr->Put(Q.Model, Uv(Q.U + (Q.W - 1) * 0.5f, Q.V + (Q.D - 1) * 0.5f, TopH), FRotator(0.f, Q.Yaw, 0.f), FVector(1.f), Cell(Q.U, Q.V, (int32)TopH), FIntVector(Q.W, Q.D, Q.H), Q.Under);
				}
				Pr->Sign(TEXT("BASE DI ISTRUZIONE 9"), Uv(EyeDeep::BaseU0, EyeDeep::WellV, TopH + 6.5f) + FVector(-30.f, 0.f, 0.f), 180.f, 60.f, FColor(255, 214, 90));
				for (int32 k = 0; k < 4; ++k) { Pr->Light(Uv(EyeDeep::PadU + (k & 1 ? 9.f : -9.f), EyeDeep::PadV + (k & 2 ? 9.f : -9.f), TopH + 2.f), FLinearColor(1.f, 0.72f, 0.4f), 9000.f, 900.f); }
				BaseLights.Reset();
				BaseLights.Add(Pr->Light(Uv(EyeDeep::GenU, EyeDeep::GenV - 9.f, TopH + 5.f), FLinearColor(1.f, 0.2f, 0.12f), 9000.f, 1500.f, 30000.f));
				BaseLights.Add(Pr->Light(Uv(EyeDeep::AntU, EyeDeep::AntV, TopH + 34.f), FLinearColor(1.f, 0.12f, 0.08f), 40000.f, 2200.f, 60000.f));
				BaseLights.Add(Pr->Light(Uv(EyeDeep::TankU, EyeDeep::TankV - 6.f, TopH + 5.f), FLinearColor(1.f, 0.7f, 0.3f), 14000.f, 1200.f, 30000.f));
			}
			UE_LOG(LogTemp, Display, TEXT("EyeDiscesa: la base e' pronta (nucleo %d, antenna %d, serbatoio %d), nave %s"), GenFull, AntFull, TankFull, AEyeWingShip::Mine(P) ? TEXT("posata") : TEXT("MANCA"));
		}
		void Garrison(AEyeSurvivor* P)
		{
			bBaseUp = true;
			struct FPost { float U, V, H, Yaw; const TCHAR* Name; int32 Gun; };
			static const FPost Posts[] = { { 163.f, 12.f, 0.f, 180.f, TEXT("GUARDIA DEL VARCO"), 6 }, { 163.f, 17.f, 0.f, 180.f, TEXT("SEGUACE DELL'OCCHIO"), -1 }, { 208.f, 37.f, 0.f, -90.f, TEXT("CUSTODE DEL GENERATORE"), -1 }, { 214.f, 37.f, 0.f, -90.f, TEXT("SEGUACE DELL'OCCHIO"), -1 },
				{ 206.f, -13.f, 0.f, 90.f, TEXT("VOCE DELL'ANTENNA"), 5 }, { 178.f, 42.f, 0.f, -60.f, TEXT("SEGUACE DELL'OCCHIO"), -1 }, { 236.f, 11.f, 0.f, 180.f, TEXT("GUARDIA DELLA NAVE"), 1 }, { 236.f, 18.f, 0.f, 180.f, TEXT("SEGUACE DELL'OCCHIO"), -1 },
				{ 181.f, -14.f, 0.f, 60.f, TEXT("SEGUACE DELL'OCCHIO"), -1 } };
			FSquad& Q = Squads.AddDefaulted_GetRef();
			Q.Mood = EMood::Pass;
			for (const FPost& K : Posts)
			{
				if (AEyeTerraEnemy* E = Robot(P, Uv(K.U, K.V, TopH + K.H), K.Yaw, K.Name, true)) { Q.L.Add(E); Q.Hp.Add(E->GetHealth()); }
			}
			Truce = bQuietBase ? 32.f : 0.f;
		}
		void WakeBase(AEyeSurvivor* P)
		{
			Truce = -1.f;
			for (FSquad& Q : Squads) { if (Q.Mood == EMood::Pass) { Fight(P, Q); } }
			Sound(P, TEXT("ship_horn"), 1.f, 1.3f); Sound(P, TEXT("bell"), 1.f, 1.4f);
		}
		void More(AEyeSurvivor* P, int32 Num, const FVector& To)
		{
			FSquad& Q = Squads.AddDefaulted_GetRef();
			Q.Mood = EMood::Fight;
			for (int32 k = 0; k < Num; ++k) { if (AEyeTerraEnemy* E = Robot(P, Uv(EyeDeep::BaseU0 - 12.f - 3.f * k, EyeDeep::WellV + (k - 1) * 3.f, TopH), 0.f, TEXT("RINFORZO DELL'OCCHIO"), false)) { E->Provoke(P->GetActorLocation()); E->SetPost(To, 0.f, false, true); Q.L.Add(E); Q.Hp.Add(E->GetHealth()); } }
			SoundAt(P, TEXT("ship_horn"), Uv(EyeDeep::BaseU0, EyeDeep::WellV, TopH), 1.f, 1.5f);
		}
		int32 BaseAlive() { int32 N = 0; for (const FSquad& Q : Squads) { if (Q.Mood != EMood::Fight) { continue; } for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { N += E.IsValid() && !E->IsDead() && E->GetActorLocation().Z > Uv(0.f, 0.f, TopH - 8.f).Z; } } return N; }
		FVector TargetAt(int32 k) { return k == 0 ? Uv(EyeDeep::GenU, EyeDeep::GenV, TopH + 3.f) : (k == 1 ? Uv(EyeDeep::AntU, EyeDeep::AntV, TopH + 4.f) : Uv(EyeDeep::TankU, EyeDeep::TankV, TopH + 4.f)); }
		void BlowTarget(AEyeSurvivor* P, int32 k)
		{
			if (S.Blown & (1 << k)) { return; }
			S.Blown |= 1 << k;
			const FVector At0 = TargetAt(k);
			Bomb(At0, k == 2 ? 520.f : 420.f, 180.f, nullptr);
			if (AEyeTerraFX* FX = AEyeTerraFX::Get(P))
			{
				FX->Flash(At0, k == 0 ? FLinearColor(0.7f, 0.9f, 1.f) : FLinearColor(1.f, 0.55f, 0.2f), 40.f, 6000.f, 0.8f); FX->Smoke(At0, 26, 260.f, FLinearColor(0.13f, 0.12f, 0.11f), 10.f, 240.f); FX->Sparks(At0, FVector::UpVector, 120, k == 0 ? FLinearColor(0.6f, 0.9f, 1.f) : FLinearColor(1.f, 0.7f, 0.3f), 1500.f);
			}
			if (k == 1) { EyeNet::FApplyScope Here; for (int32 u = -3; u <= 3; ++u) for (int32 v = -3; v <= 3; ++v) for (int32 h = 0; h < 33; ++h) { if (h > 2 || FMath::Max(FMath::Abs(u), FMath::Abs(v)) < 3) { PutU(EyeDeep::AntU + u, EyeDeep::AntV + v, (int32)TopH + h, 0); } } if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { for (int32 h = 6; h < 32; h += 5) { FX->Debris(Uv(EyeDeep::AntU, EyeDeep::AntV, TopH + h), BlockColor(Steel), 22, FVector(260.f, 160.f, 60.f), 380.f, 14.f); } } }
			if (BaseLights.IsValidIndex(k)) { if (UPointLightComponent* L = BaseLights[k].Get()) { L->DestroyComponent(); } }
			Sound(P, TEXT("explosion_near"), 1.f, 0.75f); Sound(P, k == 1 ? TEXT("metal_break") : TEXT("collapse"), 1.f, 0.7f); P->Shake(P, P->GetActorLocation(), 1.1f, 9000.f);
			if (Truce >= 0.f) { WakeBase(P); }
			Quiet();
			const int32 N = FMath::CountBits(S.Blown);
			if (N < 3) { Say(BEPE, k == 0 ? TEXT("IL GENERATORE! ADESSO SONO AL BUIO ANCHE LORO!") : (k == 1 ? TEXT("L'ANTENNA! NON POSSONO PIU' CHIAMARE NESSUNO!") : TEXT("IL SERBATOIO! CHE BEL ROSSO!")), 3.f); }
		}
		void Targets(AEyeSurvivor* P, float Dt)
		{
			static float Look = 0.f;
			const FVector Me = P->GetActorLocation();
			// a mano: si stacca tutto, si apre la valvola
			static const TCHAR* const How[3] = { TEXT("TIENI F   STRAPPA I CAVI DEL GENERATORE"), TEXT("TIENI F   MANDA IN CORTO L'ANTENNA"), TEXT("TIENI F   APRI LA VALVOLA E DAGLI FUOCO") };
			for (int32 k = 0; k < 3; ++k)
			{
				if ((S.Blown & (1 << k)) || S.bMineUse) { continue; }
				const FVector2D U = MyUv(Me);
				const float D = k == 2 ? FMath::Max(FMath::Abs(U.X - EyeDeep::TankU) - 7.f, FMath::Abs(U.Y - EyeDeep::TankV) - 4.f) : FMath::Max(FMath::Abs(U.X - (k ? EyeDeep::AntU : EyeDeep::GenU)), FMath::Abs(U.Y - (k ? EyeDeep::AntV : EyeDeep::GenV))) - (k ? 1.f : 2.f);
				if (D > 3.2f || FMath::Abs(Me.Z - Uv(0.f, 0.f, TopH).Z) > 300.f) { continue; }
				if (Holding(P, Dt, 2.6f, How[k])) { BlowTarget(P, k); }
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(P); FX && S.PromptK > 0.05f && FMath::FRand() < Dt * 14.f) { FX->Sparks(P->GetEye() + P->GetView().Vector() * 90.f + FVector(0.f, 0.f, -30.f), FVector::UpVector, 8, FLinearColor(0.6f, 0.9f, 1.f), 360.f); }
			}
			if ((Look -= Dt) > 0.f || !S.bPost) { return; }
			Look = 0.4f;
			if (!(S.Blown & 1) && GenFull > 0 && Count(FIntVector(EyeDeep::GenU - 1, EyeDeep::GenV - 1, (int32)TopH), FIntVector(EyeDeep::GenU + 1, EyeDeep::GenV + 1, (int32)TopH + 6)) < GenFull * 0.72f) { BlowTarget(P, 0); }
			if (!(S.Blown & 2) && AntFull > 0 && Count(FIntVector(EyeDeep::AntU - 3, EyeDeep::AntV - 3, (int32)TopH), FIntVector(EyeDeep::AntU + 3, EyeDeep::AntV + 3, (int32)TopH + 9)) < AntFull * 0.76f) { BlowTarget(P, 1); }
			if (!(S.Blown & 4) && TankFull > 0 && Count(FIntVector(EyeDeep::TankU - 7, EyeDeep::TankV - 4, (int32)TopH), FIntVector(EyeDeep::TankU + 7, EyeDeep::TankV + 3, (int32)TopH + 7)) < TankFull * 0.95f) { BlowTarget(P, 2); }
		}

		/** Fuori: la prima volta che si vede il cielo. L'Occhio sta basso, dietro la base (l'ora la tiene Terra/EyeAwakening.cpp). */
		void FilmSurface(AEyeSurvivor* P)
		{
			FilmN = 0;
			TWeakObjectPtr<AEyeSurvivor> Pw = P;
			TArray<EyeShots::FShot> L;
			// uscito da un'altra parte: la stessa scena, ma dove sei tu
			FVector Mine = Cabin(TopH) + FVector(-34.f, 24.f, 0.f), Pal = Cabin(TopH) + FVector(52.f, 30.f, 2.f);
			const FVector Sun = FRotator(0.f, 262.f, 0.f).Vector(), Rt(-Sun.Y, Sun.X, 0.f);
			FVector CamA = FVector::ZeroVector;
			if (!bLifted)
			{
				Mine = P->GetActorLocation(); Mine.Z = DW->GroundNear(Mine + FVector(0.f, 0.f, 60.f), 300.f);
				Pal = Mine + Rt * 95.f; Pal.Z = DW->GroundNear(Pal + FVector(0.f, 0.f, 120.f), 400.f);
				const FVector Hd = Mine + FVector(0.f, 0.f, 150.f);
				for (const FVector2D& O : { FVector2D(-300.f, 110.f), FVector2D(-300.f, -110.f), FVector2D(-210.f, 60.f), FVector2D(-210.f, -60.f), FVector2D(-130.f, 40.f) })
				{
					FVector C = Mine + Sun * O.X + Rt * O.Y; C.Z = FMath::Max(DW->GroundNear(C + FVector(0.f, 0.f, 200.f), 600.f) + 45.f, Mine.Z + 45.f);
					FIntVector V; FVector Hit, N; float Ds = 0.f;
					CamA = C;
					if (!DW->Raycast(C, (Hd - C).GetSafeNormal(), (float)FVector::Dist(C, Hd) - 40.f, V, Hit, N, Ds)) { break; }
				}
			}
			{
				// l'ascensore si ferma. Loro due alzano la testa, e la camera con loro
				EyeShots::FShot Q; Q.Shake = 0.3f; Q.Fstop = 5.6f;
				Q.Keys = { { 0.f, Uv(196.6f, 30.6f, TopH + 1.4f), Uv(187.f, 14.f, TopH + 2.8f), 48.f }, { 2.6f, Uv(196.8f, 31.2f, TopH + 1.5f), Uv(186.6f, 12.5f, TopH + 4.f), 50.f }, { 7.2f, Uv(196.8f, 32.4f, TopH + 1.9f), Uv(184.f, 2.f, TopH + 13.5f), 64.f } };
				if (!bLifted) { Q.Keys = { { 0.f, CamA, Mine + FVector(0.f, 0.f, 110.f), 56.f }, { 2.6f, CamA + FVector(0.f, 0.f, 6.f), Mine + Sun * 60.f + FVector(0.f, 0.f, 150.f), 57.f }, { 7.2f, CamA + FVector(0.f, 0.f, 20.f) - Sun * 20.f, Mine + Sun * 900.f + FVector(0.f, 0.f, 420.f), 66.f } }; }
				Q.Act = [Pw, Mine, Pal](float T, float)
				{
					AEyeSurvivor* M = Pw.Get();
					if (!M) { return; }
					if (!S.Doll.IsValid()) { S.Doll = M->GetWorld()->SpawnActor<AEyeDoll>(); }
					AEyeDoll* D = S.Doll.Get(); AEyeBepe* B = S.Bepe.Get();
					if (FilmN == 0)
					{
						FilmN = 1; if (bLifted) { Deck(TopH); }
						if (D) { FVector Cn; D->Place(Mine, bLifted ? -86.f : -98.f); D->HasHead(true); D->HasHandR(true); D->HasArm(S.bHand); FEyeDollPose U = D->Limp(0.2f, 0.f, 0.f, Cn); U.Neck = FRotator(-6.f, 0.f, 0.f); U.Hand[1] = FVector(8.f, 25.f, 84.f); U.Hand[0] = FVector(8.f, -25.f, 84.f); D->Pose(U); }
						if (B && !S.bSent) { const FVector By = Pal; B->Hide(false); B->LookFree(); B->Place(By, -86.f); B->Go(By, -86.f); B->Feel(EBepeMood::Worried); }
						Sound(M, TEXT("bolt"), 1.f, 0.6f);
					}
					if (FilmN == 1 && T > 1.6f)
					{
						FilmN = 2;
						if (D) { FVector Cn; FEyeDollPose U = D->Limp(0.2f, 0.f, 0.f, Cn); U.Neck = FRotator(30.f, 6.f, 0.f); U.Chest = FRotator(5.f, 0.f, 0.f); U.Hand[1] = FVector(10.f, 27.f, 86.f); U.Hand[0] = FVector(10.f, -27.f, 86.f); D->Pose(U, 2.4f); }
						if (B) { B->Look(Uv(184.f, -30.f, TopH + 22.f)); B->Feel(EBepeMood::Scared); }
						Sound(M, TEXT("eye_whisper"), 1.f, 0.6f); Sound(M, TEXT("heartbeat"), 0.8f, 0.6f);
						if (!S.bSent) { Say(BEPE, TEXT("QUELLO E' IL CIELO."), 2.f); Say(BEPE, TEXT("E QUELLO... QUELLO E' L'OCCHIO. NON SALUTARLO."), 3.4f); }
					}
				};
				L.Add(MoveTemp(Q));
			}
			{
				// la base dall'alto, con le ombre lunghe
				EyeShots::FShot Q; Q.Shake = 0.25f;
				Q.Keys = { { 0.f, Uv(213.f, 84.f, TopH + 18.f), Uv(204.f, 0.f, TopH + 9.f), 62.f }, { 6.f, Uv(217.f, 100.f, TopH + 40.f), Uv(206.f, 0.f, TopH + 9.f), 60.f } };
				Q.Act = [Pw](float T, float) { if (FilmN == 2 && T > 0.5f) { FilmN = 3; ShowTitle(TEXT("LA SUPERFICIE"), TEXT("BASE DI ISTRUZIONE 9. NESSUN ALLIEVO E' MAI STATO PROMOSSO")); if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("ship_horn"), 0.9f, 0.5f); } } };
				L.Add(MoveTemp(Q));
			}
			{
				// la nave, controluce
				EyeShots::FShot Q; Q.Shake = 0.3f; Q.Fstop = 4.f;
				Q.Keys = { { 0.f, Uv(255.f, 34.f, TopH + 1.5f), Uv(245.f, 14.f, TopH + 4.4f), 58.f }, { 4.8f, Uv(249.5f, 32.f, TopH + 1.9f), Uv(245.f, 14.f, TopH + 5.2f), 52.f } };
				Q.Act = [](float T, float) { if (FilmN == 3 && T > 0.4f) { FilmN = 4; if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); } S.Doll.Reset(); Quiet(); Say(BEPE, TEXT("LA VEDI, QUELLA? E' UNA NAVE. LORO NON SANNO GUIDARLA. LA LUCIDANO."), 4.f); } };
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}

		/** Salta tutto: tre botti piccoli, uno grande, e la base non c'e' piu'. */
		void FilmBlast(AEyeSurvivor* P)
		{
			FilmN = 0;
			TWeakObjectPtr<AEyeSurvivor> Pw = P;
			const FVector Shelter = Uv(EyeDeep::PadU - 4.f, EyeDeep::PadV + 14.f, TopH + 0.1f);
			auto Boom = [Pw](float U, float V, float H, float R, float K)
			{
				AEyeSurvivor* M = Pw.Get();
				if (!M) { return; }
				const FVector B = Uv(U, V, TopH + H);
				Bomb(B, R, 0.f, nullptr);
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(M)) { FX->Flash(B, FLinearColor(1.f, 0.55f, 0.22f), 30.f * K, 5000.f * K, 0.7f); FX->Smoke(B, 18, 300.f * K, FLinearColor(0.12f, 0.11f, 0.10f), 11.f, 320.f); FX->Debris(B, BlockColor(RustMetal), 40, FVector(0.f, 0.f, 700.f), 900.f, 18.f); FX->Sparks(B, FVector::UpVector, 90, FLinearColor(1.f, 0.7f, 0.3f), 1800.f); }
				Sound(M, TEXT("explosion_near"), 1.f, FMath::FRandRange(0.6f, 0.85f)); EyeShots::Jolt(0.5f * K);
			};
			TArray<EyeShots::FShot> L;
			{
				EyeShots::FShot Q; Q.Shake = 0.5f;
				Q.Keys = { { 0.f, Uv(228.f, 86.f, TopH + 18.f), Uv(200.f, 6.f, TopH + 8.f), 60.f }, { 5.2f, Uv(233.f, 97.f, TopH + 27.f), Uv(200.f, 6.f, TopH + 10.f), 62.f } };
				Q.Act = [Pw, Boom, Shelter](float T, float)
				{
					if (AEyeSurvivor* M = Pw.Get()) { M->Teleport(Shelter); }
					struct FB { float T, U, V, H, R, K; };
					static const FB Bs[] = { { 0.6f, 168.f, -20.f, 2.f, 380.f, 0.8f }, { 1.3f, 168.f, -8.f, 2.f, 380.f, 0.8f }, { 2.0f, 200.f, 40.f, 2.f, 360.f, 0.9f }, { 2.6f, 164.f, -26.f, 8.f, 420.f, 1.f }, { 3.2f, 188.f, 34.f, 1.f, 380.f, 1.f }, { 3.8f, 211.f, 47.f, 3.f, 560.f, 1.7f } };
					while (FilmN < 6 && T >= Bs[FilmN].T) { const FB& B = Bs[FilmN++]; Boom(B.U, B.V, B.H, B.R, B.K); }
				};
				L.Add(MoveTemp(Q));
			}
			{
				// da vicino alla nave: tu, di spalle, e quello che resta
				EyeShots::FShot Q; Q.Shake = 0.35f;
				Q.Keys = { { 0.f, Uv(236.4f, 47.f, TopH + 1.9f), Uv(211.f, -3.f, TopH + 9.f), 60.f }, { 5.4f, Uv(237.6f, 50.f, TopH + 2.6f), Uv(211.f, -3.f, TopH + 11.f), 58.f } };
				Q.Act = [Pw, Boom](float T, float)
				{
					AEyeSurvivor* M = Pw.Get();
					if (!M) { return; }
					if (FilmN == 6)
					{
						FilmN = 7;
						if (!S.Doll.IsValid()) { S.Doll = M->GetWorld()->SpawnActor<AEyeDoll>(); }
						if (AEyeDoll* D = S.Doll.Get()) { FVector Cn; D->Place(Uv(231.5f, 40.f, TopH), 243.f); D->HasHead(true); D->HasHandR(true); D->HasArm(S.bHand); FEyeDollPose U = D->Limp(0.2f, 0.f, 0.f, Cn); U.Hand[1] = FVector(8.f, 25.f, 84.f); U.Hand[0] = FVector(8.f, -25.f, 84.f); D->Pose(U); }
						if (AEyeBepe* B = S.Bepe.Get()) { S.bSent = false; B->Hide(false); B->Place(Uv(233.8f, 39.2f, TopH), 243.f); B->Go(Uv(233.8f, 39.2f, TopH), 243.f); B->Look(Uv(206.f, 0.f, TopH + 10.f)); B->Feel(EBepeMood::Surprised); }
						for (FSquad& Sq : Squads) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Sq.L) { if (E.IsValid() && !E->IsDead() && E->GetActorLocation().Z > Uv(0.f, 0.f, TopH - 8.f).Z) { E->DebugKill(FVector(0.5f, 0.f, 0.6f)); } } }
						Say(BEPE, TEXT("...HAI DISTRUTTO UNA SCUOLA."), 2.2f); Say(BEPE, TEXT("BRAVO."), 1.6f);
					}
					if (FilmN == 7 && T > 1.2f) { FilmN = 8; Boom(186.f, 14.f, 4.f, 420.f, 1.4f); }
				};
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}
	}

	namespace
	{
		/** Il decollo: i motori che si accendono, la nave che esce dal fumo davanti all'Occhio, e poi via. */
		FVector LiftPath(float T, FRotator& R)
		{
			// T: secondi dall'accensione. Prima trema, poi sale dritta, poi alza il muso e parte
			const float Up = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp((T - 1.6f) / 5.4f, 0.f, 1.f), 2.2f), Go1 = FMath::Square(FMath::Max(0.f, T - 5.8f));
			const float Yaw = 180.f + 36.f * FMath::SmoothStep(2.6f, 6.2f, T), Pitch = 20.f * FMath::SmoothStep(4.6f, 7.2f, T);
			R = FRotator(Pitch, Yaw, 9.f * FMath::Sin(FMath::Clamp((T - 2.6f) / 3.6f, 0.f, 1.f) * PI) + 0.5f * FMath::Sin(T * 31.f) * FMath::Clamp(3.f - T, 0.f, 1.f));
			return ShipHome + FVector(0.f, 0.f, 1700.f * Up + 2.2f * FMath::Sin(T * 37.f) * FMath::Clamp(3.f - T, 0.f, 1.f)) + R.Vector() * 900.f * Go1;
		}
		void FilmFlight(AEyeSurvivor* P, AEyeWingShip* Sh)
		{
			FilmN = 0; ShipHome = Sh->GetPos(); ShipT = 0.f;
			TWeakObjectPtr<AEyeSurvivor> Pw = P; TWeakObjectPtr<AEyeWingShip> Sw = Sh;
			const FVector Foot = ShipFeet();
			if (AEyeBepe* B = S.Bepe.Get()) { B->Hide(true); }   // e' gia' salito
			auto Move = [Pw, Sw, Foot](float Dt)
			{
				AEyeSurvivor* M = Pw.Get(); AEyeWingShip* Q = Sw.Get();
				if (!M || !Q) { return; }
				ShipT += Dt;
				FRotator R, R2; const FVector A = LiftPath(ShipT, R), Bk = LiftPath(ShipT - 0.05f, R2);
				Q->StoryPose(A, R, (A - Bk) / 0.05f);
				M->Teleport(Foot + FVector(0.f, 420.f, 10.f));
				if (AEyeTerraFX* FX = AEyeTerraFX::Get(M); FX && ShipT > 0.9f && ShipT < 6.f && FMath::FRand() < Dt * 26.f)
				{
					const FVector Rd = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
					FX->Smoke(Foot + Rd * 160.f, 2, 150.f, FLinearColor(0.42f, 0.38f, 0.34f), 5.f, 40.f); FX->Debris(Foot + Rd * 120.f, BlockColor(Rubble), 2, Rd * 700.f + FVector(0.f, 0.f, 120.f), 160.f, 4.f);
				}
				if (ShipT < 5.f) { EyeShots::Jolt(0.10f + 0.10f * FMath::Clamp(ShipT - 1.f, 0.f, 1.f)); }
			};
			TArray<EyeShots::FShot> L;
			{
				EyeShots::FShot Q; Q.Shake = 0.35f; Q.Fstop = 3.f;
				Q.Keys = { { 0.f, Uv(EyeDeep::PadU + 10.f, EyeDeep::PadV - 8.f, TopH + 1.3f), Uv(EyeDeep::PadU + 3.f, EyeDeep::PadV, TopH + 2.8f), 58.f }, { 2.5f, Uv(EyeDeep::PadU + 8.6f, EyeDeep::PadV - 9.6f, TopH + 1.6f), Uv(EyeDeep::PadU + 1.f, EyeDeep::PadV, TopH + 3.2f), 52.f } };
				Q.Act = [Move, Pw](float T, float Dt) { Move(Dt); if (AEyeSurvivor* M = Pw.Get()) { if (FilmN == 0) { FilmN = 1; Sound(M, TEXT("reload_mag"), 1.f, 0.5f); Say(BEPE, TEXT("IO STO QUI DIETRO. NON TOCCARE QUEL BOTTONE. ...NEANCHE QUELLO."), 3.2f); } if (FilmN == 1 && T > 0.8f) { FilmN = 2; Sound(M, TEXT("ship_launch"), 1.f, 0.9f); Sound(M, TEXT("power_eye"), 0.8f, 0.5f); } } };
				L.Add(MoveTemp(Q));
			}
			{
				EyeShots::FShot Q; Q.Shake = 0.5f;
				Q.Keys = { { 0.f, Uv(252.f, 42.f, TopH + 1.7f), Uv(246.f, 14.f, TopH + 6.f), 60.f }, { 2.f, Uv(252.f, 42.4f, TopH + 1.8f), Uv(246.f, 14.f, TopH + 10.f), 61.f }, { 4.4f, Uv(252.f, 43.f, TopH + 2.f), Uv(246.f, 14.f, TopH + 19.f), 64.f } };
				Q.Act = [Move, Pw](float T, float Dt) { Move(Dt); if (FilmN == 2 && T > 0.2f) { FilmN = 3; if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("ship_horn"), 0.7f, 0.7f); Sound(M, TEXT("collapse"), 0.6f, 0.5f); } } };
				L.Add(MoveTemp(Q));
			}
			{
				// ti passa sopra la testa: dietro, la base che fuma
				EyeShots::FShot Q; Q.Shake = 0.5f;
				Q.Keys = { { 0.f, Uv(160.f, -45.f, TopH + 64.f), Uv(246.f, 14.f, TopH + 34.f), 58.f }, { 2.6f, Uv(157.f, -45.f, TopH + 64.f), Uv(246.f, 14.f, TopH + 34.f), 66.f } };
				Q.Follow = [Sw]() { return Sw.IsValid() ? Sw->GetPos() : ShipFeet(); };
				Q.Act = [Move, Pw](float T, float Dt) { Move(Dt); if (FilmN == 3) { FilmN = 4; if (AEyeSurvivor* M = Pw.Get()) { Sound(M, TEXT("jet_pass"), 1.f, 0.8f); } } };
				L.Add(MoveTemp(Q));
			}
			EyeShots::Play(P, MoveTemp(L));
		}
	}

	// ---------------------------------------------------------------- da fuori
	void Reset()
	{
		Squads.Reset(); Loot.Reset(); Corpses.Reset(); BaseLights.Reset(); Platform.Reset();
		Talker = -1; Tales = Stage = Waves = FilmN = GasFull = GenFull = AntFull = TankFull = 0;
		Ambient = 8.f; Truce = -1.f; Reinf = 30.f; SafeT = HeldT = Hint = 0.f; Safe = FVector::ZeroVector;
		RampTold = 0;
		bDressed = bMustered = bGasGone = bBaseUp = bQuietBase = bHigh = bRadioDone = bLifted = false; bAway = true;
	}

	void Muster(AEyeSurvivor* P, bool bAll)
	{
		DW = AEyeVoxelWorld::Get(P);
		if (!DW) { return; }
		if (!Squads.Num()) { Squad(P, TEXT("SERGENTE ISTRUTTORE"), EyeTalk::Camp, 5, Uv(178.f, 14.f, 0.f), 180.f, { FVector2D(-60.f, -240.f), FVector2D(-40.f, 250.f), FVector2D(-420.f, 90.f) }); }
		if (!bAll || bMustered) { return; }
		bMustered = true;
		{ FSquad& Q = Squad(P, TEXT("ISTRUTTORE 7"), EyeTalk::Patrol, 1, Uv(-104.f, 15.f, 0.f), 180.f, { FVector2D(-230.f, 120.f), FVector2D(-460.f, 0.f) }); Q.A = Uv(-48.f, 15.f, 0.f); Q.B = Uv(-150.f, 15.f, 0.f); }
		Squad(P, TEXT("ISTRUTTORE 3"), EyeTalk::Lesson, -1, Uv(100.f, 3.f, 0.f), -90.f, { FVector2D(-260.f, -200.f), FVector2D(-260.f, 60.f), FVector2D(-260.f, 320.f) });
		Squad(P, TEXT("GUARDIA DEL GAS"), 0, -1, Uv(-33.f, 138.f, 0.f), -90.f, { FVector2D(0.f, 420.f) });
	}

	void Dress(AEyeSurvivor* P)
	{
		DW = AEyeVoxelWorld::Get(P);
		AEyeStoryProps* Pr = S.Props.Get();
		if (bDressed || !DW || !Pr) { return; }
		bDressed = true;
		EyeNet::FApplyScope Here;
		Platform = Pr->Put(TEXT("RIS_Ascensore"), Cabin(0.f), FRotator::ZeroRotator, FVector(1.f));
		if (UStaticMeshComponent* C = Platform.Get()) { C->SetCullDistance(60000.f); }
		// le macchine lasciate sul viale, com'erano quel giorno
		struct FCar { float U, V, Yaw; };
		static const FCar Cars[] = { { -176.f, 7.f, 4.f }, { -160.f, 21.f, 172.f }, { -138.f, 6.f, -8.f }, { -112.f, 22.f, 186.f }, { -84.f, 6.f, 12.f }, { -66.f, 21.f, 178.f }, { -34.f, 7.f, -4.f }, { 38.f, 21.f, 170.f }, { 60.f, 7.f, 6.f }, { 120.f, 22.f, 184.f }, { 146.f, 6.f, -14.f }, { 8.f, 52.f, 88.f }, { 20.f, -34.f, -86.f }, { -52.f, 132.f, 84.f } };
		for (const FCar& K : Cars)
		{
			const int32 U = FMath::RoundToInt(K.U), V = FMath::RoundToInt(K.V);
			const bool bAlong = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(K.Yaw))) < 0.6f;
			const FIntPoint Half = bAlong ? FIntPoint(4, 2) : FIntPoint(2, 4);
			bool bFree = DW->IsAreaReady(Uv(K.U, K.V), 0);
			for (int32 u = -Half.X; u < Half.X && bFree; ++u) for (int32 v = -Half.Y; v < Half.Y && bFree; ++v) { bFree = GetU(U + u, V + v, -1) != 0 && GetU(U + u, V + v, 0) == 0 && GetU(U + u, V + v, 1) == 0; }
			if (!bFree) { continue; }
			for (int32 u = -Half.X; u < Half.X; ++u) for (int32 v = -Half.Y; v < Half.Y; ++v) for (int32 h = 0; h < 2; ++h) { PutU(U + u, V + v, h, HiddenHull); }
			Pr->Put(TEXT("CAR_C_Auto"), Uv(U - 0.5f, V - 0.5f, 0.f), FRotator(0.f, K.Yaw, 0.f), FVector(1.f), Cell(U - Half.X, V - Half.Y, 0), FIntVector(Half.X * 2, Half.Y * 2, 2), RustMetal);
		}
		// la rampa del parcheggio: chi stava uscendo e' rimasto li'. In salita, storte come il pavimento
		struct FStuck { int32 K, Q; float Turn; bool bDown; };
		static const FStuck Stuck[] = { { 0, 2, 7.f, false }, { 1, 1, -5.f, false }, { 1, 3, 9.f, true }, { 2, 2, -8.f, false }, { 3, 1, 4.f, false }, { 3, 3, -6.f, false }, { 4, 2, 11.f, true }, { 5, 3, 5.f, false }, { 6, 1, -9.f, false } };
		for (const FStuck& K : Stuck)
		{
			const FIntPoint C(EyeDeep::RampU + (K.Q == 1 ? 11 : (K.Q == 3 ? -11 : 0)), EyeDeep::RampV + (K.Q == 2 ? 11 : 0)), Half = K.Q == 2 ? FIntPoint(4, 2) : FIntPoint(2, 4);
			if (!DW->IsAreaReady(Uv(C.X, C.Y), 0)) { continue; }
			int32 Lo = 9999, Hi = -1;
			for (int32 u = -Half.X; u < Half.X; ++u) for (int32 v = -Half.Y; v < Half.Y; ++v)
			{
				const float X = C.X + u + 0.5f - EyeDeep::RampU, Y = C.Y + v + 0.5f - EyeDeep::RampV;
				const int32 H = FMath::FloorToInt(16.f * (K.K + FMath::Frac(FMath::Atan2(X, -Y) / (2.f * PI) + 1.f)));
				for (int32 h = H; h < H + 2; ++h) { if (!GetU(C.X + u, C.Y + v, h)) { PutU(C.X + u, C.Y + v, h, HiddenHull); } }
				Lo = FMath::Min(Lo, H); Hi = FMath::Max(Hi, H + 2);
			}
			const float Up = K.Q == 1 ? 90.f : (K.Q == 2 ? 180.f : -90.f);
			Pr->Put(TEXT("CAR_C_Auto"), Uv(C.X - 0.5f, C.Y - 0.5f, 16.f * (K.K + K.Q * 0.25f) - 0.2f), FRotator(K.bDown ? -13.f : 13.f, Up + K.Turn + (K.bDown ? 180.f : 0.f), 0.f), FVector(1.f), Cell(C.X - Half.X, C.Y - Half.Y, Lo), FIntVector(Half.X * 2, Half.Y * 2, Hi - Lo), RustMetal, true);
		}
		for (int32 k = 0; k < 7; ++k)
		{
			static const FColor Tint[] = { FColor(255, 214, 150), FColor(90, 235, 255), FColor(255, 110, 200), FColor(255, 214, 150), FColor(110, 255, 150), FColor(255, 90, 80), FColor(90, 235, 255) };
			Pr->Sign(FString::Printf(TEXT("-%d"), 7 - k), Uv(EyeDeep::RampU - 0.5f, EyeDeep::RampV + 14.4f, 16.f * k + 16.6f), -90.f, 150.f, Tint[k]);
		}
		// il campo sotto il Pozzo
		struct FThing { const TCHAR* Model; int32 U, V, W, D, H; float Yaw; uint8 Under; };
		static const FThing Things[] = { { TEXT("ARR_R_Casse"), 180, 22, 2, 2, 2, 12.f, Crate }, { TEXT("ARR_R_Casse"), 176, 5, 2, 2, 2, -24.f, CrateMil }, { TEXT("ARR_R_Barile"), 179, 6, 1, 1, 2, 0.f, RustMetal }, { TEXT("ARR_R_Barile"), 183, 23, 1, 1, 2, 40.f, RustMetal }, { TEXT("ARR_R_Casse"), -30, 141, 2, 2, 2, 30.f, CrateMil } };
		for (const FThing& Q : Things)
		{
			bool bFree = DW->IsAreaReady(Uv(Q.U, Q.V), 0);
			for (int32 u = 0; u < Q.W && bFree; ++u) for (int32 v = 0; v < Q.D && bFree; ++v) { bFree = GetU(Q.U + u, Q.V + v, 0) == 0 && GetU(Q.U + u, Q.V + v, -1) != 0; }
			if (!bFree) { continue; }
			for (int32 u = 0; u < Q.W; ++u) for (int32 v = 0; v < Q.D; ++v) for (int32 h = 0; h < Q.H; ++h) { PutU(Q.U + u, Q.V + v, h, HiddenHull); }
			Pr->Put(Q.Model, Uv(Q.U + (Q.W - 1) * 0.5f, Q.V + (Q.D - 1) * 0.5f, 0.f), FRotator(0.f, Q.Yaw, 0.f), FVector(1.f), Cell(Q.U, Q.V, 0), FIntVector(Q.W, Q.D, Q.H), Q.Under);
		}
		Pr->Light(Uv(178.f, 14.f, 6.f), FLinearColor(1.f, 0.72f, 0.4f), 22000.f, 1500.f, 30000.f);
		// un piccone, in fondo alla scala: chi vuole scava da subito
		Drop(P, Uv(-201.f, 20.f, 0.2f), 3);
	}

	FVector Spot()
	{
		if (S.Step >= Base && S.Step < Free) { return Uv(EyeDeep::BaseU0 - 16.f, EyeDeep::WellV, TopH + 0.2f); }
		if (S.Step >= Free) { return Uv(EyeDeep::PadU - 20.f, EyeDeep::PadV, TopH + 0.2f); }
		return Safe.IsZero() ? At(73.4f, 0.f, 0.1f) : Safe;
	}

	void Resume(AEyeSurvivor* P)
	{
		DW = AEyeVoxelWorld::Get(P);
		if (!DW) { return; }
		EyeTalk::Stop(); Talker = -1;
		if (S.Step == Ride) { S.Step = City; }
		if (S.Step == Blast || S.Step == Hack || S.Step == Board || S.Step == Fly) { S.Step = FMath::CountBits(S.Blown) >= 3 ? (int32)Hack : (int32)Base; S.Hack = 0.f; Waves = 0; }
		Deck(0.f);
		if (S.Step != City) { Dress(P); }   // in citta' lo fa il passo, quando le strade sono tutte arrivate: prima non ci sarebbe dove posarle
		if (S.Step == City) { Muster(P, true); for (FSquad& Q : Squads) { if (Q.Mood != EMood::Pass) { Q.Mood = EMood::Calm; for (int32 k = 0; k < Q.L.Num(); ++k) { if (Q.L[k].IsValid()) { Mark(Q.L[k].Get(), true); if (Q.Hp.IsValidIndex(k)) { Q.Hp[k] = Q.L[k]->GetHealth(); } } } } } }
		if (S.Step == Base)
		{
			// la guarnigione torna al suo posto; quello che hai gia' rotto resta rotto
			for (FSquad& Q : Squads) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid()) { E->Destroy(); } } }
			Squads.Reset(); bBaseUp = false; bQuietBase = false; Stage = 1; Reinf = 30.f;
			P->SetView(0.f, 0.f);
		}
	}

	bool Goal(FVector& Out)
	{
		switch (S.Step)
		{
		case City:
			if (S.Way == 0) { Out = Cabin(2.f); return true; }
			if (S.Way == 1) { const FVector2D U = MyUv(CamDeck); Out = U.X > 80.f && U.X < 126.f && U.Y > -48.f && U.Y < -3.f ? Uv(102.f, -26.f, TopH - 3.f) : Uv(102.f, -5.f, 3.f); return true; }
			if (S.Way == 2) { Out = bGasGone ? Uv(EyeDeep::RampU, 158.f, 3.f) : Uv(EyeDeep::GasU, EyeDeep::GasV, 10.f); return true; }
			return false;
		case Base:
		{
			float Best = 1e9f;
			for (int32 k = 0; k < 3; ++k) { if (S.Blown & (1 << k)) { continue; } const float D = (float)FVector::Dist(TargetAt(k), CamDeck); if (D < Best) { Best = D; Out = TargetAt(k) + FVector(0.f, 0.f, 200.f); } }
			return Best < 1e8f;
		}
		case Hack: case Board: Out = ShipFeet() + FVector(0.f, 0.f, 260.f); return true;
		case Fly: Out = ShipFeet() + FVector(-60000.f, 0.f, 24000.f); return true;
		default: return false;
		}
	}

	void Panel(TArray<FString>& Out, float& Bar)
	{
		switch (S.Step)
		{
		case City:
			switch (S.Way)
			{
			case 0: Out = { TEXT("SALI IN SUPERFICIE: IL POZZO DEI SEGUACI") }; break;
			case 1: Out = { TEXT("SALI IN SUPERFICIE: IN CIMA ALLA TORRE, POI SCAVA") }; break;
			case 2: Out = { bGasGone ? TEXT("SALI IN SUPERFICIE: LA RAMPA E' LIBERA") : TEXT("SALI IN SUPERFICIE: LIBERA LA RAMPA DEL PARCHEGGIO") }; break;
			default: Out = { TEXT("SALI IN SUPERFICIE, A MODO TUO") }; break;
			}
			if (S.T < 80.f) { Out.Add(S.bSent ? TEXT("B-E-P-E E' QUI DIETRO. NON DIRGLI CHE LO SAI") : TEXT("F VICINO A B-E-P-E: CHIEDIGLI LE ALTRE VIE")); }
			break;
		case Base:
			Out = { FString::Printf(TEXT("DISTRUGGI LA BASE   %d DI 3"), FMath::CountBits(S.Blown)) };
			if (!(S.Blown & 1)) { Out.Add(TEXT("IL GENERATORE")); } if (!(S.Blown & 2)) { Out.Add(TEXT("L'ANTENNA: FINCHE' C'E', CHIAMANO RINFORZI")); } if (!(S.Blown & 4)) { Out.Add(TEXT("IL SERBATOIO")); }
			if (Truce > 0.f) { Bar = FMath::Clamp(Truce / 32.f, 0.f, 1.f); }
			break;
		case Hack: Out = { TEXT("B-E-P-E APRE LA NAVE: TIENILI LONTANI") }; Bar = S.Hack; break;
		case Board: Out = { TEXT("SALI SULLA NAVE") }; break;
		case Fly: Out = { TEXT("VIA DI QUI"), TEXT("W S SPINTA   MOUSE DIREZIONE   V VISTA   F SCENDI") }; break;
		case Free: if (S.T < 45.f) { Out = { TEXT("SEI LIBERO: VA' DOVE VUOI"), TEXT("F VICINO A B-E-P-E GLI PARLI   U CHIAMI LA NAVE") }; } break;
		default: break;
		}
	}

	void Tick(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
	{
		DW = W;
		const FVector Me = P->GetActorLocation();
		CamDeck = Me;
		AEyeBepe* B = S.Bepe.Get();
		if (!B) { return; }
		if (S.Step >= Base && !S.bPost && S.Step < Free && W->IsAreaReady(ShipFeet(), 1) && W->IsAreaReady(Uv(EyeDeep::TankU, EyeDeep::TankV), 0)) { BuildPad(P); }
		if (S.Step == Ride && !S.bPost && W->IsAreaReady(ShipFeet(), 1)) { BuildPad(P); }
		if (EyeShots::On() && EyeShots::Tick(P, Dt)) { return; }
		// un dialogo coi Seguaci e' appena finito (la camera l'ha gia' resa Terra/EyeAwakening.cpp)
		if (Talker >= 0 && !EyeTalk::On()) { const int32 k = Talker; Talker = -1; if (Squads.IsValidIndex(k) && Squads[k].Mood == EMood::Talk) { Talked(P, Squads[k]); } }
		if (EyeTalk::OnRadio()) { EyeTalk::Tick(P, Dt); }

		switch (S.Step)
		{
		case City:
		{
			if (!bDressed && W->IsAreaReady(Uv(-150.f, 14.f), 1) && W->IsAreaReady(Uv(EyeDeep::RampU, EyeDeep::RampV), 1) && W->IsAreaReady(Uv(180.f, 14.f), 1) && (S.T > 60.f || (W->RenewLeft(Uv(-10.f, 0.f), 178.f * VoxelSize) == 0 && W->RenewLeft(Uv(95.f, 0.f), 178.f * VoxelSize) == 0))) { Dress(P); }   // quando le strade hanno finito di riaccendersi
			Patrols(P, Dt);
			TakeLoot(P);
			GasWatch(P);
			if (S.bLock || EyeTalk::On()) { break; }
			const FVector2D U = MyUv(Me);
			// dove rinascere: l'ultimo posto tranquillo
			SafeT -= Dt;
			if (SafeT < 0.f) { SafeT = 3.f; if (P->SinceHurt() > 6.f && FMath::Abs(P->GetVelocity().Z) < 40.f && !AnyFight(Me, 3500.f)) { Safe = Me + FVector(0.f, 0.f, 4.f); } }
			// quello che lui dice guardandosi attorno
			Hint -= Dt;
			if (Hint < 0.f && !S.Lines.Num() && !AnyFight(Me, 5000.f))
			{
				Hint = 6.f;
				struct FSee { float U, V, R; const TCHAR* Text; };
				static const FSee See[] = { { -150.f, 14.f, 30.f, TEXT("LE MACCHINE SONO ANCORA IN CODA. ASPETTANO IL VERDE.") }, { 0.f, 14.f, 34.f, TEXT("QUELLO LASSU' ERA IL SOLE. LO ACCENDEVANO ALLE SETTE. LA DOMENICA ALLE NOVE.") }, { 90.f, 14.f, 26.f, TEXT("LA TORRE. IN CIMA C'ERA UN RISTORANTE CHE GIRAVA. HA SMESSO DI GIRARE, LUI.") },
					{ -46.f, 130.f, 26.f, TEXT("ECCO IL PARCHEGGIO. E QUELLA PALLA GIALLA E' GAS. LO DICO COSI', PER CONVERSARE.") }, { -20.f, 80.f, 26.f, TEXT("QUI C'ERA L'ACQUA. ADESSO C'E' QUASI ACQUA.") }, { 160.f, 14.f, 22.f, TEXT("PIANO. QUELLO CON LA VOCE GROSSA E' IL SERGENTE. A LUI PIACE CHI RIPETE.") } };
				static uint32 Seen = 0;
				for (int32 k = 0; k < (int32)UE_ARRAY_COUNT(See); ++k) { if (!(Seen & (1u << k)) && FVector2D(U.X - See[k].U, U.Y - See[k].V).Size() < See[k].R) { Seen |= 1u << k; if (!S.bSent) { Say(BEPE, See[k].Text); Hint = 20.f; } break; } }
			}
			// la rampa e' lunga: ogni tanto dice la sua
			if (!S.bSent && RampTold < 3 && !S.Lines.Num() && FVector2D(U.X - EyeDeep::RampU, U.Y - EyeDeep::RampV).Size() < 15.f)
			{
				struct FStep1 { float H; const TCHAR* Text; EBepeMood Mood; };
				static const FStep1 Up[3] = { { 7.f, TEXT("SETTE PIANI DI PARCHEGGIO. E NESSUNO SI RICORDAVA MAI DOVE."), EBepeMood::Calm }, { 33.f, TEXT("GUARDA DI LA', DOVE MANCA IL MURO. DA QUI SEMBRA QUASI CHE DORMA."), EBepeMood::Sad }, { 88.f, TEXT("SENTI? ARIA. ARIA VERA. ...CREDO. NON HO IL NASO."), EBepeMood::Happy } };
				const float Hh = (float)(Me.Z - Uv(0.f, 0.f, 0.f).Z) / VoxelSize;
				if (Hh > Up[RampTold].H) { Say(BEPE, Up[RampTold].Text, 4.f); B->Feel(Up[RampTold].Mood); ++RampTold; }
			}
			Chatting(P);
			// l'ascensore: tuo se il sergente ci ha creduto, o se non c'e' piu' nessuno a dirti di no
			if (FMath::Abs(U.X - EyeDeep::LiftU) < 3.2f && FMath::Abs(U.Y - EyeDeep::LiftV) < 3.2f && FMath::Abs(Me.Z - Cabin(0.f).Z) < 200.f && Squads.Num())
			{
				const FSquad& Q = Squads[0];
				const bool bFree = S.bPassed || !Boss(Q) || Q.Mood == EMood::Pass || Q.Mood == EMood::Grace;
				if (bFree || Q.Mood == EMood::Fight)
				{
					S.Prompt = TEXT("F   FAI SALIRE L'ASCENSORE"); S.bMineUse = true;
					if (S.bUse || (Test() && HeldT > 1.5f)) { HeldT = 0.f; bQuietBase = S.bPassed; StartRide(P); break; }
				}
				HeldT += Dt;
			}
			// fuori, in qualunque modo ci sei arrivato
			const FVector2D Sc = U;
			const int32 H = W->GetGen().Sample(FMath::FloorToInt(Me.X / VoxelSize), FMath::FloorToInt(Me.Y / VoxelSize)).Height;
			if (Me.Z / VoxelSize > EyeDeep::Floor + 70 && Me.Z / VoxelSize > H - 1.5f && !EyeDeep::Inside(AEyeVoxelWorld::ToVoxel(Me + FVector(0.f, 0.f, 60.f))))
			{
				UE_LOG(LogTemp, Display, TEXT("EyeDiscesa: fuori a %.0f %.0f dopo %.0f s"), Sc.X, Sc.Y, S.T);
				Go(1, Base, true); Stage = 0;
			}
			break;
		}
		case Ride:
		{
			RideMove(P, Dt);
			if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); S.Doll.Reset(); }
			S.bLock = false;
			const float K = S.Hold / LiftTime;
			struct FTale { float K; const TCHAR* Who; const TCHAR* Text; EBepeMood Mood; };
			static const FTale Tale[4] = { { 0.24f, BEPE, TEXT("GUARDA GIU'. L'ULTIMA VOLTA CHE QUALCUNO E' SALITO DI QUI ERANO TRE MILIONI."), EBepeMood::Sad }, { 0.42f, TEXT(""), TEXT("CASE SOPRA CASE. OGNUNA CREDEVA DI ESSERE L'ULTIMA."), EBepeMood::Calm },
				{ 0.60f, BEPE, TEXT("LASSU' HANNO UNA BASE. PICCOLA. UN GENERATORE, UN'ANTENNA, UN SERBATOIO. E UNA NAVE."), EBepeMood::Worried }, { 0.82f, BEPE, TEXT("NON GUARDARE SUBITO IN ALTO. LA PRIMA VOLTA FA UN PO' IMPRESSIONE."), EBepeMood::Scared } };
			if (Tales < 4 && K > Tale[Tales].K) { Quiet(); if (S.bSent && *Tale[Tales].Who) { ++Tales; } else { Say(Tale[Tales].Who, Tale[Tales].Text, 4.2f); B->Feel(Tale[Tales].Mood); ++Tales; } }
			if (K >= 1.f && (S.bPost || S.T > LiftTime + 25.f))
			{
				{ EyeNet::FApplyScope Here; for (int32 u = EyeDeep::LiftU - 6; u <= EyeDeep::LiftU + 5; ++u) for (int32 v = EyeDeep::LiftV - 3; v <= EyeDeep::LiftV + 3; ++v) { if (!GetU(u, v, (int32)TopH - 1)) { PutU(u, v, (int32)TopH - 1, Steel); } } }
				P->Teleport(Cabin(TopH) + FVector(-40.f, 0.f, 8.f));
				if (!S.bSent) { B->Follow(P); }
				bLifted = true;
				Sound(P, TEXT("bell"), 0.8f, 0.7f);
				Go(1, Base, true); Stage = 0;
			}
			break;
		}
		case Base:
		{
			if (!S.bPost) { break; }
			if (Stage == 0) { Stage = 1; HeldT = 0.f; Quiet(); if (!bBaseUp) { Garrison(P); } FilmSurface(P); break; }
			if (!bBaseUp) { Garrison(P); }
			if (Stage == 1)
			{
				Stage = 2; Quiet();
				if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); } S.Doll.Reset();
				B->LookFree(); if (!S.bSent) { B->Follow(P); }
				if (Truce > 0.f) { Say(TEXT("GUARDIA DEL VARCO"), TEXT("UNITA' ISTRUITA: BENVENUTA IN SUPERFICIE. PROCEDURA DI BENVENUTO: DISTRUZIONE. TRA TRENTA SECONDI."), 5.5f); Say(BEPE, TEXT("TRENTA SECONDI SONO TANTI. SE LI USI BENE."), 3.f); }
				else { Say(BEPE, TEXT("TRE COSE LI TENGONO IN PIEDI: IL GENERATORE, L'ANTENNA E IL SERBATOIO. TOGLIGLIELE."), 4.6f); }
			}
			Patrols(P, Dt); TakeLoot(P);
			if (Truce >= 0.f) { Truce -= Dt; if (Truce <= 0.f && FVector::Dist2D(Me, Uv(205.f, 14.f, TopH)) < 4200.f) { Quiet(); if (bQuietBase) { Say(TEXT("GUARDIA DEL VARCO"), TEXT("TRENTA SECONDI. DISTRUGGERE."), 2.6f); } WakeBase(P); } else { Truce = FMath::Max(Truce, 0.f); } }
			Targets(P, Dt);
			// l'antenna chiama
			if (!(S.Blown & 2) && Truce < 0.f) { Reinf -= Dt; if (Reinf < 0.f && Waves < 3 && BaseAlive() < 6) { Reinf = 42.f; ++Waves; More(P, 2, Uv(196.f, 34.f, TopH)); Say(BEPE, TEXT("L'ANTENNA LI STA CHIAMANDO! FINCHE' C'E' QUELLA, NE ARRIVANO ALTRI!"), 3.4f); } }
			if (!S.bMineUse && P->SinceHurt() > 6.f) { Chatting(P); }
			if (FMath::CountBits(S.Blown) >= 3 && S.T > 2.f) { HeldT += Dt; if (HeldT > 1.6f) { Go(1, Blast); Quiet(); FilmBlast(P); } }
			break;
		}
		case Blast:
		{
			// finito il botto: la nave
			if (AEyeDoll* D = S.Doll.Get()) { D->Destroy(); } S.Doll.Reset();
			P->Teleport(Uv(243.f, 27.5f, TopH + 0.2f)); P->SetView(-90.f, 4.f);
			S.bSent = false; B->LookFree();
			Go(1, Hack); S.Hack = 0.f; Waves = 0; Quiet();
			Say(BEPE, TEXT("LA NAVE LA APRO IO. E' CHIUSA A CHIAVE, MA HO UNA FORCHETTA. TU GUARDA IL VARCO!"), 4.4f);
			break;
		}
		case Hack:
		{
			if (!S.bPost) { break; }
			const FVector Side = ShipFeet() + FVector(-40.f, 265.f, 0.f);
			B->Go(Side, -90.f);
			TakeLoot(P);
			for (FSquad& Q : Squads) { if (Q.Mood == EMood::Pass) { Fight(P, Q); } }
			if (FVector::Dist2D(B->Feet(), Side) < 90.f || S.T > 9.f)
			{
				if (!B->IsWelding()) { B->Place(Side, -90.f); B->Weld(Side + FVector(0.f, -45.f, 62.f), 60.f); }
				S.Hack = FMath::Min(1.f, S.Hack + Dt / (Test() ? 9.f : 24.f) * (FVector::Dist2D(Me, ShipFeet()) < 3000.f ? 1.f : 0.f));
			}
			if (Waves < 2 && S.Hack > (Waves ? 0.55f : 0.08f) && BaseAlive() < 3) { ++Waves; More(P, 3, ShipFeet() + FVector(-700.f, 0.f, 0.f)); Say(BEPE, Waves == 1 ? TEXT("NE ARRIVANO ALTRI! NON HANNO CAPITO CHE LA SCUOLA E' FINITA!") : TEXT("ANCORA UN ATTIMO! STO PARLANDO COL TETTUCCIO!"), 3.6f); }
			if (S.Hack >= 1.f)
			{
				Go(1, Board); B->Arms(EBepeArms::Cheer, 3.f); B->Feel(EBepeMood::Happy); B->Beep(); B->Hop(); B->Follow(P);
				Quiet(); Say(BEPE, TEXT("APERTA! HA DETTO SI'! SALI, SALI, SALI!"), 3.4f);
				SoundAt(P, TEXT("power_hack"), ShipFeet(), 1.f, 0.8f);
			}
			break;
		}
		case Board:
			if (FVector::Dist2D(Me, ShipFeet()) < 640.f)
			{
				S.Prompt = TEXT("F   PRENDI LA NAVE"); S.bMineUse = true;
				if (S.bUse || (Test() && S.T > 2.f))
				{
					AEyeWingShip* Sh = AEyeWingShip::Mine(P);
					if (!Sh) { Sh = AEyeWingShip::ParkForStory(P, ShipFeet(), 0.f); }
					if (Sh) { Go(1, Fly); B->Hide(true); Quiet(); bAway = false; FilmFlight(P, Sh); }
				}
			}
			break;
		case Fly:
			// finito il filmato ti ritrovi ai comandi, gia' in volo
			if (!bAway)
			{
				bAway = true;
				if (AEyeWingShip* Sh = AEyeWingShip::Mine(P))
				{
					FRotator R; const FVector A = LiftPath(FMath::Max(ShipT, 8.6f), R);
					Sh->StoryPose(A, R, FVector::ZeroVector); Sh->SitDownPublic(P); Sh->JumpTo(A, R.Yaw, 4200.f);
				}
				S.T = 0.1f;
				Say(BEPE, TEXT("TIRA SU IL MUSO E NON FERMARTI. NON GUARDARLO NEGLI OCCHI. NELL'OCCHIO."), 3.6f);
				break;
			}
			// in volo la voce cambia: non e' piu' il robottino che parla
			if (P->IsRiding())
			{
				if (!bRadioDone && S.T > 9.f && !EyeTalk::On()) { bRadioDone = true; Quiet(); Sound(P, TEXT("eye_blink"), 0.8f, 0.6f); EyeTalk::Call(EyeTalk::Radio); }
				if ((bRadioDone && !EyeTalk::On()) || S.T > 240.f)
				{
					EyeTalk::Stop();
					ShowTitle(TEXT("DI NESSUNO"), TEXT("FINE DEL PRIMO CAPITOLO"));
					Sound(P, TEXT("bell"), 1.f, 0.8f); Sound(P, TEXT("ship_horn"), 0.7f, 0.5f);
					Go(1, Free, true);
					for (FSquad& Q : Squads) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && FVector::Dist(E->GetActorLocation(), Me) > 5000.f) { E->Destroy(); } } }
					Squads.Reset();
				}
			}
			else if (S.T > 1.f && !bRadioDone) { Go(1, Board); B->Hide(false); B->Follow(P); }
			break;
		case Free: Chatting(P); TakeLoot(P); break;
		default: break;
		}
	}

	// ---------------------------------------------------------------- la prova
	void Play(AEyeSurvivor* P, AEyeVoxelWorld* W, float T, float Was)
	{
		static const FString How = []() { FString Q; FParse::Value(FCommandLine::Get(), TEXT("EyeStrada="), Q); return Q; }();
		static float KillT = 0.f;
		static int32 Leg = 0; static float LegT = 0.f;
		const float Dt = T - Was; KillT += Dt; LegT += Dt;
		auto Once1 = [&](float X) { return Was < X && T >= X; };
		auto Check = [](bool bOk, const TCHAR* What) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: %s %s"), bOk ? TEXT("OK") : TEXT("SBAGLIATO"), What); };
		auto Kill = [&](float R) { for (FSquad& Q : Squads) { if (Q.Mood != EMood::Fight) { continue; } for (const TWeakObjectPtr<AEyeTerraEnemy>& E : Q.L) { if (E.IsValid() && !E->IsDead() && FVector::Dist(E->GetActorLocation(), P->GetActorLocation()) < R) { E->DebugKill(FVector(1.f, 0.f, 0.3f)); return true; } } } return false; };
		auto Next1 = [&]() { ++Leg; LegT = 0.f; };
		AEyeBepe* B = S.Bepe.Get();
		if (S.Step != City) { Leg = 0; }
		switch (S.Step)
		{
		case City:
		{
			if (EyeTalk::On() || S.bLock) { LegT = 0.f; break; }
			const bool bTower = How.Contains(TEXT("torre")), bPark = How.Contains(TEXT("parcheggio")), bDig = How.Contains(TEXT("scavo"));
			auto Hop1 = [&](float U, float V, float H, float Yw, float Pt) { P->Teleport(Uv(U, V, H + 0.2f)); P->SetView(Yw, Pt); Next1(); };
			switch (Leg)
			{
			case 0: if (LegT > 2.f) { Snap(TEXT("20terrazza")); Check(EyeDeep::Power(), TEXT("la corrente e' tornata")); Hop1(-201.f, 21.f, 0.f, 20.f, -20.f); } break;
			case 1: if (LegT > 3.f) { Check((S.GunsMask & 8) != 0, TEXT("preso il piccone")); Snap(TEXT("21viale")); Hop1(-160.f, 14.f, 0.f, 0.f, 2.f); } break;
			case 2: if (LegT > 2.f) { Snap(TEXT("22pattuglia")); if (AEyeTerraEnemy* E = Squads.Num() > 1 ? Boss(Squads[1]) : nullptr) { const FVector D = E->GetActorLocation() + FVector(-820.f, 0.f, 0.f); P->Teleport(FVector(D.X, D.Y, Uv(0.f, 0.f, 0.2f).Z)); P->SetView(0.f, 0.f); } else { Check(false, TEXT("la pattuglia c'e'")); } Next1(); } break;
			case 3:   // si parla (da solo), poi si combatte
				if (LegT > 1.f) { static bool b = false; if (!b) { b = true; Snap(TEXT("23protocollo")); } }
				if (LegT > 3.f && KillT > 0.8f) { KillT = 0.f; Kill(6000.f); }
				if (LegT > 16.f) { Check(Squads.Num() > 1 && Squads[1].bTold, TEXT("con la pattuglia si e' parlato")); if (Loot.Num()) { P->Teleport(Loot[0].At + FVector(-60.f, 0.f, 6.f)); P->SetView(0.f, -30.f); } Next1(); }
				break;
			case 4: if (LegT > 3.f) { Snap(TEXT("24arma")); Check((S.GunsMask & 2) != 0, TEXT("presa l'arma dell'istruttore")); if (bTower) { Leg = 20; LegT = 0.f; } else if (bPark) { Leg = 30; LegT = 0.f; } else if (bDig) { Leg = 40; LegT = 0.f; } else { Hop1(20.f, 14.f, 0.f, 0.f, 6.f); } } break;
			case 5: if (LegT > 2.5f) { Snap(TEXT("25incrocio")); Hop1(150.f, 14.f, 0.f, 0.f, 6.f); } break;
			case 6: if (LegT > 2.5f) { Snap(TEXT("26pozzo")); Hop1(169.f, 14.f, 0.f, 0.f, 2.f); } break;
			case 7:
				if (LegT > 3.f && KillT > 0.7f) { KillT = 0.f; Kill(6000.f); }
				if (LegT > 13.f) { Check(Squads.Num() > 0 && Squads[0].bTold, TEXT("col sergente si e' parlato")); if (How.Contains(TEXT("bugia"))) { Check(S.bPassed, TEXT("il sergente ci ha creduto")); } P->Teleport(Cabin(0.f) + FVector(0.f, 0.f, 6.f)); P->SetView(180.f, 10.f); Next1(); }
				break;
			// ---- la torre
			case 20: P->Teleport(Uv(100.f, 12.f, 0.2f)); P->SetView(-90.f, 24.f); Next1(); break;
			case 21: if (LegT > 2.f) { Snap(TEXT("25torre")); } if (LegT > 3.f && KillT > 0.7f) { KillT = 0.f; Kill(6000.f); } if (LegT > 12.f) { float Hh = 118.f; while (Hh > 20.f && !GetU(102, -26, (int32)Hh - 1)) { Hh -= 1.f; } UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: il tetto della torre e' a %.0f su %.0f"), Hh, TopH); P->Teleport(Uv(102.f, -26.f, Hh + 0.2f)); P->SetView(150.f, -14.f); Next1(); } break;
			case 22: if (LegT > 2.5f) { Snap(TEXT("26dallatorre")); Next1(); } break;
			case 23: case 41:
			{
				// scava dritto in su, un blocco alla volta
				const FVector2D U = MyUv(P->GetActorLocation()); const int32 u = FMath::FloorToInt(U.X), v = FMath::FloorToInt(U.Y); const int32 h = FMath::FloorToInt((P->GetActorLocation().Z - Uv(0.f, 0.f, 0.f).Z) / VoxelSize);
				if (LegT > 0.12f) { LegT = 0.f; for (int32 a = -1; a <= 1; ++a) for (int32 b = -1; b <= 1; ++b) for (int32 c = 0; c < 6; ++c) { PutU(u + a, v + b, h + c, 0); } PutU(u, v, h, Rubble); P->Teleport(Uv((float)u, (float)v, h + 1.2f)); }
				break;
			}
			// ---- il parcheggio
			case 30: P->Teleport(Uv(-46.f, 120.f, 0.2f)); P->SetView(60.f, 8.f); Next1(); break;
			case 31: if (LegT > 2.f && LegT - Dt <= 2.f) { Snap(TEXT("25gas")); } if (LegT > 4.f && KillT > 0.7f) { KillT = 0.f; Kill(6000.f); } if (LegT > 10.f) { EyeNet::FApplyScope Here; for (int32 a = -8; a <= 8; ++a) for (int32 h = 6; h < 14; ++h) for (int32 b = -8; b < -3; ++b) { PutU(EyeDeep::GasU + a, EyeDeep::GasV + b, h, 0); } Next1(); } break;
			case 32: if (LegT > 1.2f && LegT - Dt <= 1.2f) { Snap(TEXT("26scoppio")); } if (LegT > 5.f) { Check(bGasGone, TEXT("il gasometro e' scoppiato")); Check(GetU(EyeDeep::RampU, 157, 1) == 0 && GetU(EyeDeep::RampU, 155, 1) == 0, TEXT("la rampa e' libera")); P->Teleport(Uv(EyeDeep::RampU, 158.f, 1.f)); P->SetView(90.f, 0.f); Next1(); } break;
			case 33: if (LegT > 2.f) { Snap(TEXT("27rampa")); Next1(); } break;
			case 34:
			{
				// sale la chiocciola davvero, un passo alla volta: dove non si passa resta fermo e lo dice
				static float A = -90.f; static FVector Last = FVector::ZeroVector; static float Stuck = 0.f;
				A += Dt * 26.f;
				const FVector Q = Uv(EyeDeep::RampU + FMath::Cos(FMath::DegreesToRadians(A)) * 7.2f, EyeDeep::RampV + FMath::Sin(FMath::DegreesToRadians(A)) * 7.2f, 0.f);   // dalla parte di dentro: in fuori ci sono le auto
				const FVector M = P->GetActorLocation();
				const float Z = W->GroundNear(FVector(Q.X, Q.Y, M.Z + 20.f), 180.f);   // poco sopra i piedi: piu' in alto, verso la cima, si finisce nel solaio
				if (FMath::Abs(Z - M.Z) < 170.f) { P->Teleport(FVector(Q.X, Q.Y, Z + 4.f)); P->SetView(A + 90.f, 6.f); Stuck = 0.f; } else { Stuck += Dt; if (Stuck > 3.f) { Check(false, *FString::Printf(TEXT("la rampa si interrompe a %.0f gradi, quota %.0f"), A, (M.Z - Uv(0.f, 0.f, 0.f).Z) / VoxelSize)); Leg = 41; LegT = 0.f; } }
				if (FMath::FloorToInt(LegT / 8.f) != FMath::FloorToInt((LegT - Dt) / 8.f)) { Snap(*FString::Printf(TEXT("28rampa%.0f"), LegT)); }
				break;
			}
			// ---- lo scavo
			case 40: P->Teleport(Uv(-150.f, 60.f, 0.2f)); P->SetView(90.f, 20.f); Leg = 41; LegT = 0.f; break;
			default: break;
			}
			break;
		}
		case Ride: for (float X : { 1.2f, 4.5f, 9.f, 15.f, 21.f }) { if (Once1(X)) { Snap(*FString::Printf(TEXT("30sale%02.0f"), X)); } } if (Once1(6.5f)) { P->SetView(180.f, -28.f); } if (Once1(17.f)) { P->SetView(0.f, 40.f); } break;
		case Base:
		{
			if (Stage < 2) { break; }
			static float Bt = 0.f; const float Bw = Bt; Bt += Dt;
			auto Once3 = [&](float X) { return Bw < X && Bt >= X; };
			if (Once3(0.6f)) { P->Teleport(Uv(176.f, 14.f, TopH + 0.2f)); P->SetView(20.f, 2.f); }
			if (Once3(2.f)) { Snap(TEXT("33base")); Check(AEyeWingShip::Mine(P) && AEyeWingShip::Mine(P)->IsLanded(), TEXT("la nave e' posata")); if (How.Contains(TEXT("bugia"))) { Check(Truce > 0.f, TEXT("la bugia vale ancora in superficie")); } }
			if (Bt > 4.f && KillT > 1.4f) { KillT = 0.f; Kill(9000.f); }
			if (Once3(5.f)) { P->Teleport(Uv(208.f, 44.f, TopH + 0.2f)); P->SetView(40.f, 0.f); } if (Once3(6.f)) { Snap(TEXT("34generatore")); }
			if (Once3(11.f)) { Check((S.Blown & 1) != 0, TEXT("il generatore e' saltato")); Snap(TEXT("35bum")); P->Teleport(Uv(207.f, -20.f, TopH + 0.2f)); P->SetView(0.f, 30.f); } if (Once3(12.f)) { Snap(TEXT("36antenna")); }
			if (Once3(17.f)) { Check((S.Blown & 2) != 0, TEXT("l'antenna e' caduta")); P->Teleport(Uv(172.f, 42.f, TopH + 0.2f)); P->SetView(90.f, 0.f); } if (Once3(18.f)) { Snap(TEXT("37serbatoio")); }
			break;
		}
		case Hack: if (Once1(2.f)) { P->SetView(-150.f, 4.f); } if (Once1(5.f)) { if (B) { const FRotator R = (B->Head() - P->GetEye()).Rotation(); P->SetView(R.Yaw, R.Pitch); } Snap(TEXT("40apre")); } if (Once1(9.f)) { P->SetView(180.f, 0.f); Snap(TEXT("41difendi")); } if (KillT > 2.4f) { KillT = 0.f; Kill(9000.f); } break;
		case Board: if (Once1(0.5f)) { P->Teleport(ShipFeet() + FVector(-480.f, 200.f, 6.f)); P->SetView(-20.f, 6.f); } if (Once1(1.5f)) { Snap(TEXT("42sali")); } break;
		case Fly: if (Once1(2.f)) { Snap(TEXT("43volo1")); } if (Once1(13.f)) { Check(P->IsRiding(), TEXT("al timone della nave rubata")); } S.bThrust = T > 1.f && T < 16.f; if (Once1(6.5f)) { Snap(TEXT("44volo2")); } if (Once1(14.f)) { Snap(TEXT("45radio1")); } if (Once1(24.f)) { Snap(TEXT("46radio2")); } break;
		case Free:
			S.bThrust = false;
			if (Once1(3.f)) { Snap(TEXT("47fine")); }
			if (Once1(6.f)) { if (AEyeWingShip* Sh = AEyeWingShip::Mine(P)) { Sh->StandUpPublic(P); } P->Teleport(Uv(EyeDeep::PadU - 20.f, EyeDeep::PadV, TopH + 1.f)); P->SetView(0.f, -4.f); }
			if (Once1(9.f)) { if (B) { const FRotator R = (B->Head() - P->GetEye()).Rotation(); P->SetView(R.Yaw, R.Pitch); } Snap(TEXT("48insieme")); Check(B && !B->IsAway() && FVector::Dist2D(B->Feet(), P->GetActorLocation()) < 900.f, TEXT("B-E-P-E scende con te")); S.bThird = true; }
			if (Once1(11.f)) { Snap(TEXT("49fuori")); }
			if (T > 13.f) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: OK il primo capitolo in %.0f s"), S.Clock); UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: FINE")); FGenericPlatformMisc::RequestExit(false); }
			break;
		default: break;
		}
	}
}
