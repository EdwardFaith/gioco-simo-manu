// EYE IN THE SKY - (Claude di Simo) TRE REGOLE DELLA GUERRA INFINITA scelte da Simo (27 dicembre 2026):
//  1. OGNI PUNTO IN TRE MOMENTI: spegni il generatore, entra e prendi, resisti al contrattacco (HoldDone). I punti di nessuno si prendono subito.
//  2. LA SVOLTA: chi sta perdendo riempie una barra; piena, arriva il colosso (Seguaci), il giudizio (Fedeli) o lo sciame (Fnord).
//  3. IL GRAN FINALE: negli ultimi due minuti dell'allerta il palazzo vale cinque e lo possono prendere tutti; poi i migliori delle tre fazioni.
// Decide chi ospita; lo stato e' in FEyeNetFrontline e FEyeNetFront.
#include "Terra/EyeFrontline.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeGiant.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeAvatar.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeConquest;

namespace
{
	constexpr float HoldTime = 30.f;     // quanto si resiste
	constexpr float TurnTime = 60.f;     // quanto dura la svolta
	struct FTurn
	{
		TWeakObjectPtr<UWorld> World;
		TMap<int32, float> Hold;
		float Bar[3] = { 0.f, 0.f, 0.f };
		float Beat = 0.f;
		bool bFinal = false;
		TWeakObjectPtr<AEyeGiant> Giant;
		FVector Rise = FVector::ZeroVector;
		bool bRise = false;
	};
	FTurn& Turn(const UObject* Ctx) { static FTurn T; if (T.World.Get() != Ctx->GetWorld()) { T = FTurn(); T.World = Ctx->GetWorld(); } return T; }
	/** Prova -EyeSvoltaTest: la barra della mia fazione corre, mi porta li' davanti e poi nella caserma. */
	bool Fast() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeSvoltaTest")); return b; }
	uint8& BarOf(FEyeNetFrontline& F, int32 s) { return s == 0 ? F.Turn0 : (s == 1 ? F.Turn1 : F.Turn2); }
}

bool EyeFrontline::Finale(const UObject* Ctx)
{
	const FEyeNetFrontline* S = State(Ctx);
	return S && S->Stage == Alert && S->Left <= FinaleTime;
}

const TCHAR* EyeFrontline::TurnName(int32 Side) { return Side == 0 ? TEXT("IL COLOSSO") : Side == 1 ? TEXT("IL GIUDIZIO") : TEXT("LO SCIAME"); }

int32 EyeFrontline::Heat(const AEyeSurvivor* P)
{
	const FGraph* G = P ? Graph(P) : nullptr;
	const FLayout* L = P ? EyeConquest::Get(P) : nullptr;
	if (!G || !L) { return 0; }
	if (Finale(P)) { return 2; }
	for (int32 i = 0; i < G->Num; ++i)
	{
		const FEyeNetFront* F = Front(P, G->First + i);
		if (!F || FVector::DistSquared2D(L->Points[G->First + i].BarracksFeet(), P->GetActorLocation()) > FMath::Square(7000.0)) { continue; }
		if (F->Hold > 0) { return 2; }
		if (F->Capper >= 0 && F->Progress > 0) { return 1; }
	}
	return 0;
}

/** La presa e' al 100%: e' finita davvero? Al terzo momento bisogna resistere; intanto chi perde il punto manda uomini. */
bool AEyeWar::HoldDone(FEyeNetConquest& S, FEyeNetFront& F, int32 Point, int32 Taker, int32 Own, float Dt)
{
	if (!EyeFrontline::On(this) || Own >= Sides || (Own > 2 && !Fast())) { return true; }
	FTurn& D = Turn(this);
	const FLayout* L = EyeConquest::Get(this);
	const FPoint& Pt = L->Points[Point];
	float& Left = D.Hold.FindOrAdd(Point, -1.f);
	if (Left < 0.f)
	{
		Left = HoldTime;
		const FVector Out = (Pt.BarracksDoor() - Pt.BarracksFeet()).GetSafeNormal2D();
		if (AEyeHorde* H = AEyeHorde::Get(this))
		{
			S.Garrison[Pt.City * Sides + Own] = (uint16)FMath::Min(400, S.Garrison[Pt.City * Sides + Own] + 12);
			H->DropIn(Pt.City, Own, 12, 0, Pt.BarracksDoor() + Out * 3200.f, nullptr);
		}
		Announce(FString::Printf(TEXT("I %s CONTRATTACCANO %s: I %s DEVONO RESISTERE %d SECONDI"), SideName(Own), *Pt.Name, SideName(Taker), (int32)HoldTime), Pt.BarracksFeet(), 30000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeSvolta: %s, i %s resistono ai %s"), *Pt.Name, SideName(Taker), SideName(Own));
	}
	Left -= Dt;
	F.Hold = (uint8)FMath::Clamp(FMath::CeilToInt(Left), 0, 255);
	if (Left > 0.f) { return false; }
	F.Hold = 0;
	D.Hold.Remove(Point);
	UE_LOG(LogTemp, Display, TEXT("EyeSvolta: %s preso dai %s"), *Pt.Name, SideName(Taker));
	return true;
}

/** Una volta al secondo, chi ospita. */
void AEyeWar::FrontTurn(FEyeNetConquest& S, const int32 Val[3])
{
	const FLayout* L = EyeConquest::Get(this);
	const EyeFrontline::FGraph* G = EyeFrontline::Graph(this);
	AEyeNetState* N = AEyeNetState::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !G || !N || !W) { return; }
	FEyeNetFrontline& F = N->Frontline;
	FTurn& D = Turn(this);
	// chi ha mollato la presa ricomincia da capo
	for (auto It = D.Hold.CreateIterator(); It; ++It)
	{
		FEyeNetFront* Fr = FrontFor(S, It.Key(), false);
		if (!Fr || Fr->Capper < 0 || Fr->Progress < 55) { if (Fr) { Fr->Hold = 0; } It.RemoveCurrent(); }
	}
	// il gran finale
	const bool bFinal = EyeFrontline::Finale(this);
	if (bFinal != D.bFinal)
	{
		D.bFinal = bFinal;
		if (bFinal)
		{
			S.Generators[G->First] = 0;
			for (int32 s = 0; s < 3; ++s) { uint16& Men = S.Garrison[F.City * Sides + s]; Men = (uint16)FMath::Min(400, Men + 30); Waves.FindOrAdd(F.City * Sides + s) += 30; }
			Announce(TEXT("GRAN FINALE: DUE MINUTI, TUTTI AL PALAZZO! VALE CINQUE PUNTI"), L->Cities[F.City].Center(), 200000.f);
			UE_LOG(LogTemp, Display, TEXT("EyeSvolta: gran finale"));
		}
	}
	if (F.Stage == EyeFrontline::Pause) { D.Bar[0] = D.Bar[1] = D.Bar[2] = 0.f; F.Turn0 = F.Turn1 = F.Turn2 = 0; F.TurnSide = 255; return; }
	const bool bFast = Fast();
	AEyeSurvivor* Mine = EyeNet::LocalSurvivor(this);
	const int32 Top = FMath::Max3(Val[0], Val[1], Val[2]);
	// la svolta in corso
	if (F.TurnSide < 3)
	{
		F.TurnLeft -= 1.f;
		const int32 s = F.TurnSide;
		const FVector At = F.TurnAt;
		D.Beat -= 1.f;
		if (D.bRise && s == 0 && F.TurnLeft > 15.f && W->IsGeneratedAt(D.Rise))
		{
			D.bRise = false;
			D.Rise.Z = W->GroundZ(D.Rise);
			D.Giant = AEyeGiant::SpawnAt(GetWorld(), D.Rise, (At - D.Rise).Rotation().Yaw, 0);
			F.TurnLeft = FMath::Max(F.TurnLeft, 40.f);
		}
		if (bFast && Mine && Mine->IsReady())
		{
			const int32 Sec = FMath::RoundToInt(TurnTime - F.TurnLeft);
			const FPoint& Tp = L->Points[F.TurnPoint];
			const FVector Side = (G->Camp[s] - At).GetSafeNormal2D();
			if (Sec == 2) { FVector To = At + Side * (Tp.Half + 9500.f) + FVector(-Side.Y, Side.X, 0.f) * 2500.f; To.Z = W->GroundZ(To) + 1500.f; Mine->SetActorLocation(To); Mine->SetView((At - To).Rotation().Yaw, 2.f); }
			if (AEyeGiant* Big = D.Giant.Get(); s == 0 && Big && Sec > 2 && Sec < 20)
			{
				const FVector Feet = Big->GetActorLocation();
				FVector To = Feet + (Feet - At).GetSafeNormal2D() * 5200.f + FVector(-Side.Y, Side.X, 0.f) * 3000.f;
				To.Z = W->GroundZ(To) + 30.f;
				if (Sec % 5 == 4) { Mine->SetActorLocation(To); }
				Mine->SetView((Feet - Mine->GetActorLocation()).Rotation().Yaw, 16.f);
			}
			if (Sec == 5 || Sec == 11 || Sec == 18) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Svolta%d_%02d"), s, Sec), true, false); }
			if (Sec == 22) { Mine->SetActorLocation(Tp.BarracksFeet() + FVector(0.f, 0.f, 40.f)); }
			if (Sec == 45 || Sec == 58) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Svolta%d_%02d"), s, Sec), true, false); }
			Mine->Heal(100.f);
		}
		if (D.Beat <= 0.f && F.TurnLeft > 6.f)
		{
			D.Beat = 7.f;
			const FVector Spot = At + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(600.f, 2600.f);
			if (s == 1)   // il giudizio: colpi dal cielo attorno al punto, a ondate
			{
				if (AEyeHorde* H = AEyeHorde::Get(this)) { H->PlaySupport(1, Spot + FVector(0.f, 0.f, 6000.f), Spot, s, false); }
				if (EyeNet::IsNet(this)) { N->Multicast_Support(1, Spot + FVector(0.f, 0.f, 6000.f), Spot, (uint8)s); }
			}
			else if (s == 2) { TurnBrood(s, Spot, 5); }   // lo sciame: a ondate dal terreno
		}
		if (F.TurnLeft <= 0.f)
		{
			F.TurnSide = 255;
			if (AEyeGiant* Gi = D.Giant.Get(); Gi && !Gi->IsDead() && !Gi->IsPiloted()) { Gi->Destroy(); }
			UE_LOG(LogTemp, Display, TEXT("EyeSvolta: finita quella dei %s"), SideName(s));
		}
		return;
	}
	for (int32 s = 0; s < 3; ++s)
	{
		// circa quattro minuti con un punto di svantaggio, meno se si perde di piu'
		D.Bar[s] = FMath::Clamp(D.Bar[s] + (Val[s] < Top || (bFast && Mine && Mine->IsReady() && Mine->GetFaction() == s) ? 100.f / 240.f * (0.7f + 0.3f * (Top - Val[s])) * (bFast ? 12.f : 1.f) : -0.25f), 0.f, 100.f);
		BarOf(F, s) = (uint8)D.Bar[s];
		if (D.Bar[s] < 100.f) { continue; }
		// dove: il punto di chi e' in testa che si puo' prendere, il piu' vicino a un proprio giocatore
		int32 Best = -1; float Bd = 1e30f;
		TArray<AEyeSurvivor*> Who;
		EyeNet::Survivors(this, Who);
		for (int32 i = 0; i < G->Num; ++i)
		{
			const int32 p = G->First + i;
			if (!EyeFrontline::CanTake(this, p, s)) { continue; }
			float Dd = PointOwner(this, p) < 3 ? 1e6f : 3e6f;
			for (const AEyeSurvivor* P : Who) { if (P && P->GetFaction() == s) { Dd = FMath::Min(Dd, (float)FVector::Dist2D(P->GetActorLocation(), L->Points[p].BarracksFeet())); } }
			if (Dd < Bd) { Bd = Dd; Best = p; }
		}
		if (Best < 0) { D.Bar[s] = 90.f; continue; }
		const FPoint& Pt = L->Points[Best];
		const FVector Out = (G->Camp[s] - Pt.BarracksFeet()).GetSafeNormal2D();
		D.Bar[s] = 0.f; BarOf(F, s) = 0;
		F.TurnSide = (uint8)s; F.TurnLeft = TurnTime; F.TurnAt = Pt.BarracksFeet(); F.TurnPoint = (int16)Best;
		D.Beat = 2.f;
		S.Generators[Best] = 0;   // lo scudo cade: la strada e' aperta
		uint16& Men = S.Garrison[F.City * Sides + s];
		Men = (uint16)FMath::Min(400, Men + 24);
		if (AEyeHorde* H = AEyeHorde::Get(this)) { H->DropIn(F.City, s, 24, 0, Pt.BarracksFeet() + Out * (Pt.Half + 3000.f), nullptr); }
		if (s == 0)
		{
			D.Giant = nullptr;
			D.Rise = Pt.BarracksFeet() + Out * (Pt.Half + 5500.f);
			D.bRise = true;   // arriva appena la zona e' caricata (qui sopra, ogni secondo)
		}
		Announce(FString::Printf(TEXT("SVOLTA! %s DEI %s SU %s"), EyeFrontline::TurnName(s), SideName(s), *Pt.Name), Pt.BarracksFeet(), 200000.f);
		UE_LOG(LogTemp, Display, TEXT("EyeSvolta: %s dei %s su %s"), EyeFrontline::TurnName(s), SideName(s), *Pt.Name);
		break;
	}
}

/** Un'ondata dello sciame: ragni dal terreno (mai troppi insieme). */
void AEyeWar::TurnBrood(int32 Side, const FVector& At, int32 Num)
{
	AEyeTerraDirector* Dr = AEyeTerraDirector::Get(this);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Dr || !W || !W->IsGeneratedAt(At)) { return; }
	const AEyeSurvivor* Local = EyeNet::LocalSurvivor(this);
	const bool bFoe = !Local || (int32)Local->GetFaction() != Side;
	for (int32 i = 0; i < Num; ++i)
	{
		FVector P = At + FRotator(0.f, i * 360.f / Num, 0.f).Vector() * 320.f;
		P.Z = W->GroundZ(P) + 4.f;
		if (AEyeTerraEnemy* E = Dr->SpawnEnemy(EEyeEnemyKind::Spider, P)) { E->SetTeam((uint8)(EyeTeam::FactionFirst + Side), bFoe); }
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Debris(P, FLinearColor(0.13f, 0.1f, 0.07f), 6, FVector(0.f, 0.f, 350.f), 260.f, 22.f); }
	}
}

/** Finita l'allerta: ogni computer dice quanto ha fatto il suo giocatore, chi ospita tiene il migliore di ogni fazione. */
void AEyeTerraController::Server_FrontScore_Implementation(int32 Points)
{
	AEyeNetState* N = AEyeNetState::Get(this);
	const AEyeSurvivor* P = Cast<AEyeSurvivor>(GetPawn());
	if (!N || !P || N->Frontline.Stage != EyeFrontline::Pause) { return; }
	const int32 F = FMath::Clamp((int32)P->GetFaction(), 0, 2);
	FEyeNetBest& B = F == 0 ? N->Frontline.Best0 : (F == 1 ? N->Frontline.Best1 : N->Frontline.Best2);
	if (B.Name.IsEmpty() || B.bBot || Points > B.Points) { B.Name = EyeNet::NameOf(P); B.Points = FMath::Clamp(Points, 0, 9999); B.Kind = (uint8)FMath::Clamp(P->GetKind(), 1, 3); B.bBot = false; }
}

void EyeFrontline::FillBest(FEyeNetFrontline& F)
{
	static const TCHAR* Names[3][3] = { { TEXT("CALDERA 7"), TEXT("BULLONE"), TEXT("ALTOFORNO") }, { TEXT("SORELLA SELCE"), TEXT("FRATE LUME"), TEXT("VELO D'ORO") }, { TEXT("TARLA"), TEXT("SPINA LUNGA"), TEXT("LA MUTA") } };
	for (int32 s = 0; s < 3; ++s)
	{
		FEyeNetBest& B = s == 0 ? F.Best0 : (s == 1 ? F.Best1 : F.Best2);
		const int32 r = FMath::RandHelper(3);
		B.Name = Names[s][r]; B.Points = 8 + FMath::RandHelper(14); B.Kind = (uint8)(1 + r); B.bBot = true;
	}
}
