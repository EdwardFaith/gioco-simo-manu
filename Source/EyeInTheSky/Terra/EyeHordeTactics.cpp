// EYE IN THE SKY - (Claude di Manu) LA TESTA DEI SOLDATI: pochi (al massimo 280 in campo) ma organizzati.
//
//  - Chi attacca prende una caserma alla volta: le squadre si radunano fuori tiro, poi partono insieme. Ognuna ha il suo ruolo:
//    i guastatori spengono il generatore, una squadra copre col fuoco da lontano, le altre entrano dal portone nel rettangolo
//    e lo tengono finche' la caserma e' loro. Una resta di guardia, il resto passa alla prossima. Se un giocatore della loro
//    parte sta attaccando una caserma, vanno ad aiutarlo li'.
//  - Chi difende tiene ogni caserma con una squadra (quattro dentro la sala, gli altri attorno), le altre corrono dove attaccano.
//  - I rinforzi escono dal portone delle caserme in piedi, una squadra dopo l'altra; chi non ne ha arriva dal bordo o dal cielo.
//  - Attorno alle caserme i soldati girano gli angoli, passano dalla porta, si fermano ai muri; lo scudo tiene fuori i nemici.
#include "Terra/EyeBarracksPlan.h"
#include "Terra/EyeBaseHeart.h"
#include "Terra/EyeCityShield.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeFieldProps.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Net/EyeNet.h"

using namespace EyeTerra;
using namespace EyeConquest;

namespace
{
	constexpr float VS = VoxelSize;
	constexpr float RallyDist = 5600.f;   // il raduno: dal centro della caserma
	constexpr float FireDist = 3400.f;    // la squadra che copre

	/** Il segmento A-B passa dentro il quadrato |x|,|y| < H? */
	bool Crosses(const FVector2D& A, const FVector2D& B, double H)
	{
		double T0 = 0.0, T1 = 1.0;
		const FVector2D D = B - A;
		for (int32 a = 0; a < 2; ++a)
		{
			if (FMath::Abs(D[a]) < 1e-6) { if (FMath::Abs(A[a]) >= H) { return false; } continue; }
			double P = (-H - A[a]) / D[a], Q = (H - A[a]) / D[a];
			if (P > Q) { Swap(P, Q); }
			T0 = FMath::Max(T0, P);
			T1 = FMath::Min(T1, Q);
		}
		return T0 < T1;
	}
	/** La sala della caserma del punto (dal progetto): dove sta la gente dentro. Coordinate in cm, la porta verso +X. */
	struct FHall { double X0 = -200.0, X1 = 700.0, Y = 300.0; };
	FHall HallOf(const UObject* Ctx, int32 Point)
	{
		FHall H;
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
		if (!W) { return H; }
		const TArray<EyeBase::FSite>& Sites = EyeBase::Sites(W->GetGen());
		if (!Sites.IsValidIndex(Point)) { return H; }
		const EyeBase::FPlan& P = EyeBase::Plan(EyeBase::StateOf(Sites[Point], Point).Style, Sites[Point].Size);
		H.X0 = P.HallX0 * VS;
		H.X1 = P.HallX1 * VS;
		H.Y = P.HallHalf * VS;
		return H;
	}
	FTransform BaseFrame(const FPoint& Pt) { return FTransform(FRotator(0.f, Pt.BarracksYaw, 0.f), Pt.BarracksFeet()); }
	double Walls(const FPoint& Pt) { return Pt.Half - 2.5 * VS; }   // mezza larghezza dei muri
}

// ----------------------------------------------------------------------
// Il piano d'attacco di una parte in una citta' (ogni 3 s, dal comandante)
// ----------------------------------------------------------------------
void AEyeHorde::PlanAttack(int32 City, int32 Side)
{
	const FLayout* L = EyeConquest::Get(this);
	const AEyeWar* War = AEyeWar::Get(this);
	if (!L || !War || !L->Cities.IsValidIndex(City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	FAttack& A = Attacks.FindOrAdd(City * Sides + Side);
	TArray<int32> Sq;
	int32 Men = 0;
	FVector Mean = FVector::ZeroVector;
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		const FSquad& Q = Squads[q];
		if (!Q.bUsed || Q.Members == 0 || Q.City != City || Q.Side != Side || Q.Mode != Attack || Q.Leader.IsValid()) { continue; }
		Sq.Add(q);
		Men += Q.Members;
		Mean += Q.Anchor * Q.Members;
	}
	if (Sq.IsEmpty()) { A = FAttack(); return; }
	Mean /= FMath::Max(1, Men);

	// --- le squadre ridotte a pochi uomini si uniscono a un'altra ---
	for (int32 a = Sq.Num() - 1; a > 0; --a)
	{
		FSquad& Q = Squads[Sq[a]];
		if (Q.bTanks || Q.Members > 4) { continue; }
		int32 Into = -1;
		for (int32 b = 0; b < Sq.Num() && Into < 0; ++b)
		{
			const FSquad& O = Squads[Sq[b]];
			if (b != a && !O.bTanks && O.Members + Q.Members <= 12 && FVector::Dist2D(O.Anchor, Q.Anchor) < 6000.f) { Into = Sq[b]; }
		}
		if (Into < 0) { continue; }
		uint32 Taken = 0;
		for (const FUnit& U : Units) { if (U.bUsed && U.bAlive && U.Squad == Into) { Taken |= 1u << (U.Slot & 31); } }
		for (FUnit& U : Units)
		{
			if (!U.bUsed || !U.bAlive || U.Squad != Sq[a]) { continue; }
			int32 Free = 0;
			while (Free < 31 && (Taken & (1u << Free))) { ++Free; }
			Taken |= 1u << Free;
			U.Squad = Into;
			U.Slot = (uint8)Free;
		}
		Squads[Into].Members += Q.Members;
		Squads[Into].Start = FMath::Max(Squads[Into].Start, Squads[Into].Members);
		Q.bUsed = false;
		Q.Members = 0;
		Sq.RemoveAt(a);
	}

	// --- il bersaglio: uno solo, finche' non e' preso ---
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	auto Friend = [&](int32 p)
	{
		for (const AEyeSurvivor* P : All) { if (P && !P->IsDead() && P->GetFaction() == Side && FVector::Dist2D(P->GetActorLocation(), L->Points[p].BarracksFeet()) < 5000.f) { return true; } }
		return false;
	};
	auto Score = [&](int32 p)
	{
		if (PointOwner(this, p) == Side) { return -1e9f; }
		const FPoint& Pt = L->Points[p];
		float S = -FVector::Dist2D(Mean, Pt.BarracksFeet()) / 5000.f;
		if (EyeConquest::IsSiegeTarget(this, City, Side, p)) { S += 12.f; }
		else if (!EyeConquest::CanTake(this, p, Side)) { S -= 12.f; }
		if (Friend(p)) { S += 7.f; }   // un giocatore dei nostri e' li'
		if (const FEyeNetFront* F = EyeConquest::Front(this, p); F && F->Capper == Side) { S += 5.f; }
		if (!EyeConquest::IsShielded(this, p)) { S += 2.f; }
		return S;
	};
	int32 Best = -1;
	float BestS = -1e8f;
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const float S = Score(p) + (p == A.Target ? 4.f : 0.f);
		if (S > BestS) { BestS = S; Best = p; }
	}
	if (Best < 0)
	{
		// e' tutta nostra: si difende
		for (int32 q : Sq) { Squads[q].Mode = Defend; Squads[q].Duty = DutyNone; Squads[q].GoalPoint = -1; Squads[q].Repath = 0.f; }
		A = FAttack();
		return;
	}
	const FPoint& Pt = L->Points[Best];
	const FVector Feet = Pt.BarracksFeet();
	if (Best != A.Target)
	{
		A = FAttack();
		A.Target = Best;
		A.Dir = (Mean - Feet).GetSafeNormal2D();
		if (A.Dir.IsNearlyZero()) { A.Dir = BaseFrame(Pt).GetUnitAxis(EAxis::X); }
		A.Rally = StreetSnap(City, Feet + A.Dir * RallyDist);
		A.Rally.Z = Feet.Z;
		A.Peak = Men;
	}
	A.Peak = FMath::Max(A.Peak, Men);

	// --- raduno, poi tutti insieme; decimati, si torna indietro ad aspettare la prossima ondata ---
	if (A.Stage == 0)
	{
		int32 There = 0;
		for (int32 q : Sq) { There += FVector::Dist2D(Squads[q].Anchor, A.Rally) < 2200.f || FVector::Dist2D(Squads[q].Anchor, Feet) < RallyDist * 0.8f ? Squads[q].Members : 0; }
		if (There > 0) { A.T += 3.f; }
		if (There >= 30 || There * 10 >= Men * 7 && (There >= 18 || A.T > 12.f) || A.T > 40.f || Friend(Best)) { A.Stage = 1; A.T = 0.f; }
	}
	else
	{
		A.T += 3.f;
		if (Men * 4 < A.Peak && Men < 14 && A.T > 20.f && !Friend(Best)) { A.Stage = 0; A.T = 0.f; A.Peak = Men; }
	}

	// --- i ruoli ---
	const FTransform X = BaseFrame(Pt);
	const FVector Perp(-A.Dir.Y, A.Dir.X, 0.f);
	int32 In = 0, Fi = 0;
	// (Claude di Manu, regola di Manu) FINCHE' LO SCUDO DELLA CITTA' E' SU ENTRANO SOLO I SOLDATI A PIEDI: una parte va al nucleo, una alle caserme.
	// I carri aspettano fuori, in fila attorno alla cupola. Nella guerra infinita due squadre su tre prendono prima le trincee.
	const bool bCoreUp = CityShield(this, City) && CityGovernor(this, City) != Side;
	const EyeCityShield::FDome Dome = EyeCityShield::Shape(this, City);
	const FVector CoreAt = L->Cities[City].CoreFeet(), Mid = L->Cities[City].Center();
	const float FaceYaw = (Mean - Mid).Rotation().Yaw;
	const EyeFrontline::FGraph* Fg = EyeFrontline::GraphOf(this, City);
	const int32 Ln = Fg && Side < 3 && Fg->Has[Side] ? EyeFrontline::Lines(this, Side, City) : EyeFrontline::NumLines;
	int32 Raids = 0, Foot = 0, Row = 0;
	for (int32 q : Sq) { Raids += Squads[q].bRaid ? 1 : 0; Foot += Squads[q].bTanks ? 0 : 1; }
	const int32 WantRaids = Ln < EyeFrontline::NumLines ? Foot / 3 : FMath::Max(1, (Foot + 1) / 2);
	// una citta' dei predoni non ha nucleo: una squadra su tre va dritta alle caserme, le altre prendono prima le trincee
	const bool bLines = Ln < EyeFrontline::NumLines && CityGovernor(this, City) != Side;
	for (int32 k = 0; k < Sq.Num(); ++k)
	{
		FSquad& Q = Squads[Sq[k]];
		FVector Goal;
		if (!bCoreUp && !bLines) { Q.bRaid = false; }
		else if (!Q.bTanks && !Q.bRaid && Raids < WantRaids) { Q.bRaid = true; ++Raids; }
		if (bCoreUp ? (Q.bRaid || (EyeCityShield::Depth(Dome, Q.Anchor) >= 1.0 && (Q.bTanks || Ln < EyeFrontline::NumLines))) : (bLines && !Q.bRaid && EyeCityShield::Depth(Dome, Q.Anchor) >= 1.0))
		{
			Q.Role = RoleAssault;
			Q.Order = 0;
			if (Q.bRaid) { Goal = CoreAt + (Q.Anchor - CoreAt).GetSafeNormal2D() * 900.f; if (Q.GoalPoint == -1 && FVector::Dist2D(Q.Goal, CoreAt) < 1000.f) { continue; } }
			else
			{
				const int32 At = Row++;
				// (guerra infinita) prima il corridoio: la prossima trincea
				if (Ln < EyeFrontline::NumLines)
				{
					const FVector& To = Fg->Line[Side][Ln];
					const FVector Dir = (To - Mid).GetSafeNormal2D();
					Goal = To + FVector(-Dir.Y, Dir.X, 0.f) * (((At % 2) ? 1.f : -1.f) * ((At + 1) / 2) * 650.f) + Dir * (Q.bTanks ? 1500.f : 0.f);
				}
				else Goal = Mid + FRotator(0.f, FaceYaw + ((At % 2) ? 1.f : -1.f) * ((At + 1) / 2) * FMath::RadiansToDegrees(1500.f / Dome.R), 0.f).Vector() * (Dome.R + 3200.f);
				if (Q.GoalPoint == -1 && FVector::DistSquared2D(Goal, Q.Goal) < 700.f * 700.f) { continue; }   // resta dov'e'
			}
			Goal.Z = CoreAt.Z;
			Q.GoalPoint = -1;
			Q.Goal = Goal;
			if (!Q.bRaid || FVector::Dist2D(Q.Anchor, Goal) < 5000.f) { Q.Path.Reset(); Q.PathI = 0; Q.Path.Add(Goal); }
			else { PlanPath(Q, Goal); }
			continue;
		}
		if (A.Stage == 0)
		{
			Q.Role = RoleAssault;
			Goal = A.Rally + Perp * ((k % 2) ? 1.f : -1.f) * ((k + 1) / 2) * 900.f + A.Dir * (k / 3) * 700.f;
			Q.Order = (uint8)k;
		}
		else if (Q.bTanks || (k % 4) == 3)
		{
			Q.Role = RoleFire;
			Q.Order = (uint8)Fi++;
			Goal = Feet + (A.Dir + Perp * ((Q.Order % 2) ? 0.55f : -0.55f) * (Fi > 1 || Q.bTanks ? 1.f : 0.f)).GetSafeNormal2D() * (Q.bTanks ? FireDist + 1300.f : FireDist);
		}
		else
		{
			Q.Role = RoleAssault;
			Q.Order = (uint8)In++;
			Goal = Pt.BarracksDoor();
		}
		if (Q.City >= 0 && Q.Role != RoleAssault) { Goal = StreetSnap(Q.City, Goal); }
		Goal.Z = Feet.Z;
		const bool bNew = Q.GoalPoint != Best || FVector::DistSquared2D(Goal, Q.Goal) > 400.f * 400.f;
		Q.GoalPoint = Best;
		if (!bNew) { continue; }
		Q.Goal = Goal;
		// gia' vicini: dritti (l'angolo della caserma lo gira ognuno); se no per le strade
		if (FVector::Dist2D(Q.Anchor, Goal) < 5000.f) { Q.Path.Reset(); Q.PathI = 0; Q.Path.Add(Goal); }
		else { PlanPath(Q, Goal); }
	}
	(void)X;
}

void AEyeHorde::GuardCore(int32 City)
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(City) || !CityShield(this, City)) { return; }
	const FCityInfo& CI = L->Cities[City];
	const int32 Gov = CityGovernor(this, City);
	const FVector Core = CI.CoreFeet(), Post = Core + (Core - CI.Center()).GetSafeNormal2D() * 1100.f;
	int32 Best = -1;
	float Bd = 1e30f;
	for (int32 q = 0; q < Squads.Num(); ++q)
	{
		const FSquad& Q = Squads[q];
		if (!Q.bUsed || Q.Side != Gov || Q.City != City || Q.Members < 4 || Q.bTanks || Q.Leader.IsValid()) { continue; }
		if (Q.Mode == HoldPos && FVector::Dist2D(Q.Goal, Core) < 1600.f) { return; }   // c'e' gia'
		if (Q.Mode != Defend) { continue; }
		const float D = FVector::Dist2D(Q.Anchor, Core) + (Q.Duty == DutyGuard ? 20000.f : 0.f);
		if (D < Bd) { Bd = D; Best = q; }
	}
	if (Best < 0) { return; }
	FSquad& Q = Squads[Best];
	Q.Mode = HoldPos;
	Q.Duty = DutyNone;
	Q.GoalPoint = -1;
	Q.Goal = Post;
	PlanPath(Q, Post);
}

// ----------------------------------------------------------------------
// I rinforzi: le squadre escono dal portone, una dopo l'altra
// ----------------------------------------------------------------------
bool AEyeHorde::CanMuster(int32 Point, int32 Side) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(Point) || PointOwner(this, Point) != Side || BarracksHP(this, Point) <= 0) { return false; }
	// (se la stanno prendendo non ne esce piu' nessuno: se no il rettangolo non si libererebbe mai)
	if (const FEyeNetFront* F = EyeConquest::Front(this, Point); F && F->Capper >= 0 && F->Capper != Side && F->Progress > 0) { return false; }
	if (UEyeBaseHeart::Life(this, Point) == 0.f)
	{
		static const bool bSay = FParse::Param(FCommandLine::Get(), TEXT("EyeCuoreProva"));
		if (bSay) { UE_LOG(LogTemp, Display, TEXT("EyeCuoreProva: nascita fermata alla caserma %d"), Point); }
		return false;
	}   // (Claude delle costruzioni) rotto il cuore, li' non nasce nessuno finche' non e' rifatto
	const FPoint& Pt = L->Points[Point];
	TArray<AEyeSurvivor*> All;
	EyeNet::Survivors(this, All);
	for (const AEyeSurvivor* P : All) { if (P && !P->IsDead() && P->GetFaction() != Side && FVector::Dist2D(P->GetActorLocation(), Pt.BarracksFeet()) < Pt.Half + 600.f) { return false; } }
	int32 N[4] = { 0, 0, 0, 0 };
	CountAt(Pt.BarracksFeet(), Pt.Half + 600.f, N);
	int32 Foe = 0;
	for (int32 s = 0; s < 4; ++s) { Foe += s != Side ? N[s] : 0; }
	return Foe < 4;
}

void AEyeHorde::Muster(int32 City, int32 Side, int32 Point, int32 Post, bool bAttack)
{
	float At = Time;
	for (const FMuster& M : Musters) { if (M.Point == Point) { At = FMath::Max(At, M.At + 4.5f); } }
	Musters.Add({ City, Point, Post, (uint8)Side, bAttack, At });
}

void AEyeHorde::MusterTick()
{
	const FLayout* L = EyeConquest::Get(this);
	static const bool bSay = FParse::Param(FCommandLine::Get(), TEXT("EyeCuoreProva"));
	static int32 SayQ = -1;      // la squadra della prova: esce davvero dalla porta nuova?
	if (static float SayAt = -1.f; bSay && L && L->Points.IsValidIndex(UEyeBaseHeart::TrialPoint) && Time > SayAt)
	{
		SayAt = Time + 3.f;
		const int32 p = UEyeBaseHeart::TrialPoint, Own = PointOwner(this, p);
		int32 N[4] = { 0, 0, 0, 0 };
		CountAt(L->Points[p].BarracksFeet(), L->Points[p].Half + 600.f, N);
		UE_LOG(LogTemp, Display, TEXT("EyeCuoreProva: %.0f s, cuore %d, rifatto %d, padrone %d, puo' nascere %s, vicini %d %d %d %d"), Time, EyeConquest::HeartHP(this, p), EyeConquest::HeartRepair(this, p), Own, CanMuster(p, Own) ? TEXT("SI") : TEXT("NO"), N[0], N[1], N[2], N[3]);
		if (static bool bAsked = false; !bAsked && CanMuster(p, Own)) { bAsked = true; Muster(L->Points[p].City, Own, p, p, false); SayQ = -2; }
		if (SayQ >= 0)
		{
			const FTransform X = BaseFrame(L->Points[p]);
			const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
			int32 In = 0, All = 0, Stuck = 0;
			FString Where;
			for (const FUnit& U : Units)
			{
				if (U.Squad != SayQ || U.HP <= 0.f) { continue; }
				const FVector P = X.InverseTransformPosition(U.Pos);
				++All;
				In += FMath::Abs(P.X) < L->Points[p].Half && FMath::Abs(P.Y) < L->Points[p].Half;
				Stuck += W && W->IsSolid(W->ToVoxel(U.Pos + FVector(0.f, 0.f, 75.f)));
				if (All % 3 == 1) { Where += FString::Printf(TEXT(" (%.0f %.0f %.0f)"), P.X / 50.f, P.Y / 50.f, P.Z / 50.f); }
			}
			UE_LOG(LogTemp, Display, TEXT("EyeCuoreProva: squadra della prova: vivi %d, ancora dentro il recinto %d, dentro un muro %d, dove%s"), All, In, Stuck, *Where);
		}
	}
	for (int32 k = Musters.Num() - 1; k >= 0; --k)
	{
		const FMuster M = Musters[k];
		if (Time < M.At) { continue; }
		Musters.RemoveAt(k);
		if (!L || !LiveCities.Contains(M.City) || !CanMuster(M.Point, M.Side)) { continue; }
		const FPoint& Pt = L->Points[M.Point];
		const FTransform X = BaseFrame(Pt);
		const FHall H = HallOf(this, M.Point);
		const int32 Q = SpawnSquad(M.City, M.Side, 12, X.TransformPosition(FVector(H.X1 - 120.0, 0.0, 0.0)), Pt.BarracksDoor(), false, false, 125.f);
		if (Q < 0) { continue; }
		if (SayQ == -2 && M.Point == UEyeBaseHeart::TrialPoint) { SayQ = Q; }
		FSquad& S = Squads[Q];
		S.Mode = M.bAttack ? Attack : Defend;
		S.GoalPoint = M.bAttack ? -1 : M.Post;
		if (!M.bAttack && L->Points.IsValidIndex(M.Post))
		{
			S.Duty = DutyGuard;
			S.Goal = L->Points[M.Post].BarracksDoor();
			PlanPath(S, S.Goal);
			if (M.Post == M.Point) { S.Path.Reset(); S.Path.Add(S.Goal); }
			else { S.Path.Insert(Pt.BarracksDoor(), 0); }
		}
		else
		{
			// fuori dalla porta e avanti: il piano d'attacco (o la ronda) la prende in mano da li'
			S.Goal = Pt.BarracksDoor() + X.GetUnitAxis(EAxis::X) * 900.f;
			S.Path.Reset();
			S.Path.Add(S.Goal);
			S.Repath = 3.f;
		}
	}
}

// ----------------------------------------------------------------------
// Il posto di ogni soldato attorno a una caserma. bHold: ci resta anche sotto il fuoco (non si sposta sui fianchi)
// ----------------------------------------------------------------------
bool AEyeHorde::PostOf(const FUnit& U, const FSquad& Q, FVector& Out, bool& bHold) const
{
	bHold = false;
	const FLayout* L = EyeConquest::Get(this);
	const AEyeWar* War = AEyeWar::Get(this);
	if (!L || !War || !L->Points.IsValidIndex(Q.GoalPoint) || Q.Leader.IsValid()) { return false; }
	const FPoint& Pt = L->Points[Q.GoalPoint];
	const FTransform X = BaseFrame(Pt);
	const double W = Walls(Pt);
	const int32 S = U.Slot % 12;
	const bool bUp = BarracksHP(this, Q.GoalPoint) > 0;
	// il giro attorno alla caserma: un quadrato largo R
	auto Around = [&](double Turn, double R)
	{
		FVector2D D(FMath::Cos(Turn), FMath::Sin(Turn));
		D /= FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y));
		return X.TransformPosition(FVector(D.X * R, D.Y * R, 0.0));
	};
	auto Inside = [&](int32 k)
	{
		if (!bUp) { return X.TransformPosition(FVector(((k / 4) - 1) * W * 0.55, ((k % 4) - 1.5) * W * 0.42, 0.0)); }
		const FHall H = HallOf(this, Q.GoalPoint);
		const double Lx = H.X1 - H.X0 - 260.0;
		return X.TransformPosition(FVector(H.X0 + 130.0 + Lx * (k / 3) / 3.0, ((k % 3) - 1) * (H.Y - 170.0), 0.0));
	};
	if (Q.Mode == Attack)
	{
		const FAttack* A = Attacks.Find(Q.City * Sides + Q.Side);
		if (!A || A->Target != Q.GoalPoint || A->Stage == 0) { return false; }
		if (Q.Role == RoleFire)
		{
			const FVector Dir = (Q.Goal - Pt.BarracksFeet()).GetSafeNormal2D();
			Out = Q.Goal + FVector(-Dir.Y, Dir.X, 0.f) * (Q.bTanks ? ((S % 2) ? 700.f : -700.f) : (S - 5.5f) * 190.f) + Dir * (S % 3) * 140.f;
			bHold = U.Kind == EyeHordeKind::Sniper || U.Kind == EyeHordeKind::Heavy || U.Kind == EyeHordeKind::Rocket;
		}
		else if (Q.Order == 0) { Out = Inside(S); bHold = true; return true; }
		else { Out = Around(((S + 0.5) / 12.0 + Q.Order * 0.04) * 2.0 * PI, W + 420.0 + Q.Order * 160.0 + (S % 2) * 130.0); }
	}
	else if (Q.Mode == Defend && Q.Duty == DutyGuard)
	{
		// quattro dentro, gli altri ai lati del portone e agli angoli
		static const FVector2D Post[8] = { { 1.0, 0.34 }, { 1.0, -0.34 }, { 1.0, 0.85 }, { 1.0, -0.85 }, { 0.2, 1.0 }, { -0.1, -1.0 }, { -1.0, 0.7 }, { -1.0, -0.7 } };
		if (S < 4) { Out = Inside(S * 3 + 1 - (S % 2)); bHold = true; return true; }
		const FVector2D P = Post[S - 4] * (W + 340.0 + ((U.Squad + S) % 3) * 90.0);
		Out = X.TransformPosition(FVector(P.X, P.Y, 0.0));
	}
	else if (Q.Mode == Defend && Q.Duty == DutyPatrol)
	{
		Out = Around(((S + 0.5) / 12.0 + (U.Squad % 5) * 0.13) * 2.0 * PI, W + 520.0 + (U.Squad % 3) * 170.0);
	}
	else { return false; }
	if (Q.City >= 0) { Out = StreetSnap(Q.City, Out); }
	return true;
}

// ----------------------------------------------------------------------
// Camminare attorno alle caserme (e dentro)
// ----------------------------------------------------------------------
void AEyeHorde::NearBase(FUnit& U) const
{
	U.Base = -1;
	U.Dome = -1;
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Cities.IsValidIndex(U.City)) { return; }
	const FCityInfo& CI = L->Cities[U.City];
	for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
	{
		const FPoint& Pt = L->Points[p];
		const FVector D = U.Pos - Pt.BarracksFeet();
		if (FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) > Pt.Half + 2200.f) { continue; }
		U.Base = (int16)p;
		if (FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) < Pt.Half && EyeConquest::IsShielded(this, p)) { U.Dome = (int16)p; }
		return;
	}
}

FVector AEyeHorde::Route(const FUnit& U, const FVector& To) const
{
	const FLayout* L = EyeConquest::Get(this);
	if (!L || !L->Points.IsValidIndex(U.Base) || BarracksHP(this, U.Base) <= 0) { return To; }
	const FPoint& Pt = L->Points[U.Base];
	const FTransform X = BaseFrame(Pt);
	const FVector A3 = X.InverseTransformPosition(U.Pos), B3 = X.InverseTransformPosition(To);
	if (A3.Z > 350.0 && FMath::Abs(B3.Z - A3.Z) < 250.0) { return To; }   // (Claude delle costruzioni) e' gia' di sopra, nella sala rotonda del tempio: niente portone
	const FVector2D A(A3.X, A3.Y), B(B3.X, B3.Y);
	const double H = Walls(Pt) + 60.0, O = H + 300.0;   // i muri coi contrafforti, e il giro largo
	auto In = [&](const FVector2D& P) { return FMath::Abs(P.X) < H && FMath::Abs(P.Y) < H; };
	const FHall Ha = HallOf(this, U.Base);
	const FVector2D Sill(Ha.X1 - 60.0, 0.0), Porch(Ha.X1 + 190.0, 0.0), Out(O + 60.0, 0.0);
	auto World = [&](const FVector2D& P) { FVector R = X.TransformPosition(FVector(P.X, P.Y, 0.0)); R.Z = To.Z; return R; };
	const bool bIn = In(A), bTo = In(B);
	if (bIn)
	{
		const bool bHall = A.X < Ha.X1 + 80.0;   // di qua dal muro del portone
		if (bTo && bHall && B.X < Ha.X1 + 80.0) { return To; }
		if (bHall) { return FMath::Abs(A.Y) > 90.0 && A.X < Ha.X1 - 160.0 || FMath::Abs(A.Y) > 140.0 ? World(Sill) : World(Out); }
		// sotto il portico
		if (bTo) { return FMath::Abs(A.Y) > 110.0 ? World(Porch) : World(Sill); }
		return FMath::Abs(A.Y) > 130.0 && A.X < H - 60.0 ? World(Porch) : World(Out);
	}
	if (bTo && A.X > H && FMath::Abs(A.Y) < 130.0) { return World(Sill); }
	const FVector2D G = bTo ? Out : B;
	if (!Crosses(A, G, H)) { return World(G); }
	double BestD = 1e18;
	FVector2D Pick = G;
	for (int32 k = 0; k < 4; ++k)
	{
		const FVector2D C((k & 1) ? O : -O, (k & 2) ? O : -O);
		if (FVector2D::Distance(A, C) < 110.0 || Crosses(A, C, H)) { continue; }
		const double D = FVector2D::Distance(A, C) + FVector2D::Distance(C, G) + (Crosses(C, G, H) ? 2.0 * O : 0.0);
		if (D < BestD) { BestD = D; Pick = C; }
	}
	return World(Pick);
}

bool AEyeHorde::Walled(const FVector& P, float FeetZ) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return false; }
	// un gradino di un blocco si sale; al ginocchio e al petto no
	const FIntVector V = AEyeVoxelWorld::ToVoxel(FVector(P.X, P.Y, FeetZ + 78.f));
	return W->IsSolid(V) || W->IsSolid(V + FIntVector(0, 0, 1));
}

void AEyeHorde::StepUnit(FUnit& U, float Dt)
{
	FVector Next = U.Pos + U.Vel * Dt * AEyeFieldProps::DragAt(this, U.Pos, U.Side);   // (Claude di Simo) i fili di seta
	// (Claude di Manu, regola di Manu) lo scudo della citta' ferma i mezzi: I SOLDATI A PIEDI PASSANO SEMPRE, di tutte le parti
	if (U.Kind == EyeHordeKind::Tank && EyeCityShield::Wall(this, U.Pos, Next, 420.f, U.Side, true)) { U.Vel *= 0.3f; }
	const FLayout* L = EyeConquest::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!L || !W || !L->Points.IsValidIndex(U.Base) || U.Kind == EyeHordeKind::Tank)
	{
		U.Pos = Next;
		return;
	}
	const FPoint& Pt = L->Points[U.Base];
	// i muri: si scivola di lato; incastrato da un pezzo, passa (meglio che fermo per sempre)
	const FVector D = Next - Pt.BarracksFeet();
	const bool bClose = FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y)) < Pt.Half + 200.f;
	U.Ghost = FMath::Max(0.f, U.Ghost - Dt);
	if (bClose && U.Ghost <= 0.f && W->IsGeneratedAt(U.Pos) && !Walled(U.Pos, U.Pos.Z) && Walled(Next, U.Pos.Z))
	{
		const FVector Nx(Next.X, U.Pos.Y, U.Pos.Z), Ny(U.Pos.X, Next.Y, U.Pos.Z);
		if (!Walled(Nx, U.Pos.Z)) { Next = Nx; }
		else if (!Walled(Ny, U.Pos.Z)) { Next = Ny; }
		else { Next = U.Pos; }
		U.Stuck += Dt;
		if (U.Stuck > 2.f) { U.Stuck = 0.f; U.Ghost = 1.2f; }
	}
	else { U.Stuck = FMath::Max(0.f, U.Stuck - Dt * 0.5f); }
	U.Pos = Next;
}

bool AEyeHorde::AttackOn(int32 City, int32 Side, int32& OutPoint, FVector& OutRally) const
{
	const FAttack* A = Attacks.Find(City * Sides + Side);
	if (!A || A->Target < 0) { return false; }
	OutPoint = A->Target;
	OutRally = A->Rally;
	return true;
}

FString AEyeHorde::DebugPlan() const
{
	FString Out;
	const FLayout* L = EyeConquest::Get(this);
	for (const TPair<int32, FAttack>& It : Attacks)
	{
		const FAttack& A = It.Value;
		if (A.Target < 0 || !L || !L->Points.IsValidIndex(A.Target)) { continue; }
		int32 N[3] = { 0, 0, 0 }, M = 0;
		for (const FSquad& Q : Squads) { if (Q.bUsed && Q.City * Sides + Q.Side == It.Key && Q.Mode == Attack) { ++N[Q.Role % 3]; M += Q.Members; } }
		int32 In[4];
		CountInRect(L->Points[A.Target].BarracksFeet(), L->Points[A.Target].Half, In);
		Out += FString::Printf(TEXT("[%s -> %s: %s da %.0f s, %d uomini, squadre assalto %d fuoco %d, dentro %d/%d/%d/%d, scudo %d] "), SideName(It.Key % Sides), *L->Points[A.Target].Name,
			A.Stage == 0 ? TEXT("raduno") : TEXT("assalto"), A.T, M, N[RoleAssault], N[RoleFire], In[0], In[1], In[2], In[3], EyeConquest::ShieldHP(this, A.Target));
	}
	return Out;
}
