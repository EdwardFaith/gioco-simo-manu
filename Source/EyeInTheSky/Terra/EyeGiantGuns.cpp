// EYE IN THE SKY - (Claude di Manu) LE ARMI DEI COLOSSI. Prima sparavano due pallottole a 160 m e quasi mai: ora ognuno ha le sue.
//
//   TITANO DELL'OCCHIO   clic: cannone pesante (una granata grossa e dritta)     destro: salva di otto missili dalle spalle
//   ANGELO COLOSSALE     clic: raggio sacro che si tiene premuto e taglia i muri destro: ventaglio di piume di luce che scoppiano
//   RAGNO TITANO         clic: due mitragliatrici                                destro: mortaio di acido, cinque colpi a parabola
//
// Le usano uguali l'IA e chi guida. Il danno lo fa chi ospita; gli altri vedono il colpo (Multicast_GiantShot). Chi e' entrato e guida
// manda ogni colpo a chi ospita (Server_GiantShot). Bersagli: fino a 350 m, gente, folla, mezzi, altri colossi, caserme nemiche.
#include "Terra/EyeGiant.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyeHorde.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "InputCoreTypes.h"

namespace
{
	constexpr float GunRange = 35000.f;
	const FLinearColor GunCol[3] = { FLinearColor(1.f, 0.22f, 0.1f), FLinearColor(1.f, 0.8f, 0.35f), FLinearColor(0.4f, 1.f, 0.25f) };
	enum EKind : uint8 { Shell = 0, Missile, Beam, Acid, Feather, Slug };
	struct FKind { float Speed, Arc, Radius, Damage; };
	const FKind Kinds[4] = { { 14000.f, 0.f, 480.f, 170.f }, { 7500.f, 0.16f, 240.f, 60.f }, { 0.f, 0.f, 200.f, 22.f }, { 5500.f, 0.28f, 300.f, 70.f } };
}

bool AEyeGiant::FindMark(AActor* Tgt, FVector& Out) const
{
	const FVector Me = GetActorLocation();
	if (Tgt && FVector::Dist(Tgt->GetActorLocation(), Me) < GunRange) { Out = Tgt->GetActorLocation() + FVector(0.f, 0.f, 100.f); return true; }
	float Best = GunRange;
	bool bAny = false;
	auto Take = [&](const FVector& P, float Weight) { const float D = FVector::Dist(P, Me) * Weight; if (D < Best && D > 1500.f * Weight) { Best = D; Out = P; bAny = true; } };
	for (TActorIterator<AEyeGiant> It(GetWorld()); It; ++It) { if (*It != this && !It->bDead && !It->bOff && It->Faction != Faction) { Take(It->GetEyePoint(), 0.5f); } }
	for (TActorIterator<AEyeVehicle> It(GetWorld()); It; ++It) { if (!It->IsWrecked() && !It->IsHidden() && It->IsArmyEnemyOf(uint8(EyeTeam::FactionFirst + Faction), false)) { Take(It->GetActorLocation() + FVector(0.f, 0.f, 120.f), 0.8f); } }
	if (const AEyeHorde* H = AEyeHorde::Get(this))
	{
		for (int32 s = 0; s < 3; ++s) { FVector U; if (s != Faction && H->NearestUnit(Me, s, U)) { Take(U + FVector(0.f, 0.f, 90.f), 1.f); } }
	}
	if (!bAny)
	{
		// nessuno in vista: la caserma nemica piu' vicina
		if (const EyeConquest::FLayout* L = EyeConquest::Get(this))
		{
			for (int32 p = 0; p < L->Points.Num(); ++p)
			{
				const FVector B = L->Points[p].BarracksFeet();
				if (FVector::DistSquared2D(B, Me) < GunRange * GunRange && EyeConquest::PointOwner(this, p) != Faction && EyeConquest::BarracksHP(this, p) > 0) { Take(B + FVector(0.f, 0.f, 700.f), 1.f); }
			}
		}
	}
	return bAny;
}

/** Da dove parte il colpo numero N di quel tipo. false: il pezzo che lo spara non c'e' piu'. */
bool AEyeGiant::GunFrom(uint8 Kind, int32 N, FVector& Out) const
{
	TArray<FVector> M;
	Muzzles(M);
	if (Kind == Missile || Kind == Acid)
	{
		// dalle spalle (il ragno: dalla schiena)
		const int32 I = Parts.IsValidIndex(Chest) && !Parts[Chest].bGone ? Chest : Body;
		const FPart& P = Parts[I];
		const FVector C = P.Box.GetCenter(), E = P.Box.GetExtent();
		Out = P.Pivot->GetComponentTransform().TransformPosition(FVector(C.X, C.Y + E.Y * (Kind == Acid ? 0.f : (N % 2 ? 0.6f : -0.6f)), P.Box.Max.Z + 60.f));
		return true;
	}
	if (Kind == Beam) { if (EyeNow <= 0) { return false; } Out = GetEyePoint() + GetActorForwardVector() * 200.f; return true; }
	if (M.Num() == 0) { if (EyeNow <= 0) { return false; } Out = GetEyePoint(); return true; }
	Out = Kind == Shell ? M.Last() : M[N % M.Num()];
	return true;
}

/** Preme il grilletto: mette in fila i colpi dell'arma W (0 principale, 1 secondaria). */
void AEyeGiant::Trigger(int32 W, const FVector& At, AActor* By, bool bTrack)
{
	auto Add = [&](uint8 Kind, int32 N, float Delay, const FVector& To) { FGunShot& S = Shots.AddDefaulted_GetRef(); S.Kind = Kind; S.N = N; S.T = -Delay; S.To = To; S.By = By; S.bTrack = bTrack; };
	const FVector Side = FVector::CrossProduct(FVector::UpVector, (At - GetActorLocation()).GetSafeNormal2D());
	auto Near = [&](float R) { return At + FVector(FMath::FRandRange(-R, R), FMath::FRandRange(-R, R), 0.f); };
	if (Faction == 0)
	{
		if (W == 0) { Add(Shell, 0, 0.f, bTrack ? Near(350.f) : At); }
		else { for (int32 i = 0; i < 8; ++i) { Add(Missile, i, i * 0.13f, Near(750.f)); } }
	}
	else if (Faction == 1)
	{
		// il raggio dell'IA spazza di traverso sul bersaglio (si schiva); chi guida lo tiene lui, un pezzo per volta
		if (W == 0) { const int32 Num = bTrack ? 22 : 1; for (int32 i = 0; i < Num; ++i) { Add(Beam, i, bTrack ? 0.9f + i * 0.12f : 0.f, bTrack ? At + Side * FMath::Lerp(-1100.f, 1100.f, i / 21.f) : At); } }
		else { for (int32 i = 0; i < 12; ++i) { Add(Feather, i, i * 0.05f, At + Side * ((i - 5.5f) * 130.f)); } }
	}
	else
	{
		if (W == 0) { const int32 Num = bTrack ? 26 : 2; for (int32 i = 0; i < Num; ++i) { Add(Slug, NextMuzzle++, i * 0.065f, At); } }
		else { for (int32 i = 0; i < 5; ++i) { Add(Acid, i, i * 0.28f, Near(650.f)); } }
	}
}

/** Il colpo parte. bReal: fa danno (solo da chi ospita). */
void AEyeGiant::Launch(FGunShot& S, bool bReal)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* Sfx = UEyeSfx::Get(this);
	AEyeTerraDirector* D = AEyeTerraDirector::Get(this);
	const FLinearColor Col = GunCol[Faction];
	S.T = 0.f; S.bLive = true; S.bReal = bReal;
	++ShotsFired;
	const FVector Dir = (S.To - S.From).GetSafeNormal();
	if (S.Kind >= Feather)
	{
		// pallottole vere del direttore (le vede tutta la rete da sole)
		if (bReal && D) { D->FireBullet(S.From, (Dir + FMath::VRand() * (S.Kind == Slug ? 0.018f : 0.006f)).GetSafeNormal() * (S.Kind == Slug ? 16000.f : 11000.f), S.Kind == Slug ? 9.f : 16.f, this, Col, S.Kind == Slug ? 0.f : 150.f, Faction); }
		if (FX) { FX->Flash(S.From, Col, 12.f, 1500.f, 0.07f); }
		if (Sfx && S.N % 3 == 0) { Sfx->PlayFar(TEXT("explosion_far"), S.From, 0.35f, S.Kind == Slug ? 2.3f : 1.8f, 40000.f); }
		S.Len = 0.f;
		return;
	}
	if (S.Kind == Beam)
	{
		const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
		FIntVector V; FVector Hit, N; float Dd = 0.f;
		const float Far = FVector::Dist(S.From, S.To) + 1500.f;
		if (W && W->Raycast(S.From, Dir, Far, V, Hit, N, Dd)) { S.To = Hit; }
		if (FX) { FX->Lance(S.From, S.To, Col, 60.f, 0.2f); FX->Flash(S.From, Col, 30.f, 3000.f, 0.14f); FX->Sparks(S.To, -Dir, 14, Col, 1500.f); }
		if (Sfx && S.N % 4 == 0) { Sfx->PlayFar(TEXT("explosion_far"), S.From, 0.5f, 2.6f, 60000.f); }
		S.Len = 0.f;
		if (bReal) { Boom(S.To, Kinds[Beam].Radius, Kinds[Beam].Damage * (S.bTrack ? 0.45f : 1.f), S.By.Get()); }
		return;
	}
	const float Dist = FVector::Dist(S.From, S.To);
	S.Len = FMath::Max(0.12f, Dist / Kinds[S.Kind].Speed);
	S.Arc = Dist * Kinds[S.Kind].Arc + (Kinds[S.Kind].Arc > 0.f ? 900.f : 0.f);
	S.Last = S.From;
	if (FX) { FX->Flash(S.From, Col, 40.f, 4500.f, 0.15f); FX->Smoke(S.From, S.Kind == Shell ? 6 : 2, S.Kind == Shell ? 420.f : 200.f, FLinearColor(0.2f, 0.19f, 0.18f), 3.f, 60.f); }
	if (Sfx) { Sfx->PlayFar(S.Kind == Shell ? TEXT("naval_gun") : TEXT("explosion_far"), S.From, S.Kind == Shell ? 1.f : 0.5f, S.Kind == Shell ? 1.f : 1.5f, 90000.f); }
	if (S.Kind == Shell) { AEyeSurvivor::Shake(this, S.From, 0.4f, 12000.f); }
}

void AEyeGiant::TickShots(float Dt)
{
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	const bool bGuest = EyeNet::IsClient(this);
	static const bool bTell = FParse::Param(FCommandLine::Get(), TEXT("EyeDifettiTest")) || FParse::Param(FCommandLine::Get(), TEXT("EyeGiantTest"));
	if (bTell && !bDead && (int32)(GetWorld()->GetTimeSeconds() / 8.f) != (int32)((GetWorld()->GetTimeSeconds() - Dt) / 8.f))
	{
		UE_LOG(LogTemp, Display, TEXT("EyeGiantArmi: %s spento %d, bersaglio %d a %.0f m, colpi partiti %d, in volo %d, blocchi calpestati %d, blocchi suoi %d, a %s"), NameOf(Faction), bOff ? 1 : 0, bMark ? 1 : 0, bMark ? FVector::Dist(Mark, GetActorLocation()) / 100.f : 0.f, ShotsFired, Shots.Num(), Trampled, CellsNow, *GetActorLocation().ToCompactString());
	}
	for (int32 i = 0; i < Shots.Num(); ++i)
	{
		FGunShot S = Shots[i];
		S.T += Dt;
		if (!S.bLive)
		{
			// il raggio dell'angelo: si vede che carica
			if (S.Kind == Beam && S.N == 0 && FX && FMath::FRand() < Dt * 16.f) { FX->Flash(GetEyePoint(), GunCol[Faction], 50.f, 4000.f, 0.14f); }
			if (S.T < 0.f) { Shots[i] = S; continue; }
			if (bDead || !GunFrom(S.Kind, S.N, S.From)) { Shots.RemoveAt(i--); continue; }
			if (S.bTrack && S.Kind >= Feather && bMark) { S.To = S.Kind == Slug ? Mark : S.To; }
			if (bGuest) { if (AEyeTerraController* C = EyeNet::LocalController(this)) { C->Server_GiantShot(NetId, S.Kind, S.From, S.To); } }
			else if (S.Kind < Feather && EyeNet::IsNet(this) && NetId != 0) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_GiantShot(NetId, S.Kind, S.From, S.To); } }
			Launch(S, !bGuest);
			if (S.Len <= 0.f) { Shots.RemoveAt(i--); continue; }
			Shots[i] = S;
			continue;
		}
		const float K = FMath::Min(1.f, S.T / S.Len);
		FVector P = FMath::Lerp(S.From, S.To, K) + FVector(0.f, 0.f, S.Arc * 4.f * K * (1.f - K));
		bool bHit = K >= 1.f;
		const FVector Step = P - S.Last;
		FIntVector V; FVector Hit, N; float D = 0.f;
		if (W && Step.Size() > 1.f && W->Raycast(S.Last, Step.GetSafeNormal(), Step.Size(), V, Hit, N, D)) { P = Hit; bHit = true; }
		if (FX)
		{
			const float Th = S.Kind == Shell ? 130.f : (S.Kind == Acid ? 110.f : 55.f);
			FEyeParticle Q;
			Q.Pos = (S.Last + P) * 0.5f;
			Q.Size = FVector(FMath::Max(Step.Size(), Th * 2.f), Th, Th);
			Q.Rot = Step.ToOrientationQuat();
			Q.Life = Q.MaxLife = Dt * 1.3f;
			Q.Gravity = 0.f;
			Q.Color = GunCol[Faction];
			Q.Emissive = 40.f;
			FX->Spawn(Q, true);
			if (S.Kind != Shell && FMath::FRand() < Dt * 22.f) { FX->Smoke(P, 1, 150.f, S.Kind == Acid ? FLinearColor(0.12f, 0.35f, 0.08f) : FLinearColor(0.4f, 0.38f, 0.36f), 1.6f, 20.f); }
		}
		S.Last = P;
		if (!bHit) { Shots[i] = S; continue; }
		Shots.RemoveAt(i--);
		if (S.bReal) { Boom(P, Kinds[S.Kind].Radius, Kinds[S.Kind].Damage * (S.bTrack ? 0.45f : 1.f), S.By.IsValid() ? S.By.Get() : (AActor*)this); }
		if (S.Kind == Acid && FX) { FX->Smoke(P, 5, 420.f, FLinearColor(0.1f, 0.4f, 0.06f), 5.f, 30.f); }
	}
}

void AEyeGiant::NetShot(uint8 Kind, const FVector& From, const FVector& To, AActor* By, bool bReal)
{
	if (Kind > Slug || Shots.Num() > 80) { return; }
	FGunShot S;
	S.Kind = Kind; S.From = From; S.To = To; S.By = By;
	if (bReal && Kind < Feather) { if (AEyeNetState* NS = AEyeNetState::Get(this)) { NS->Multicast_GiantShot(NetId, Kind, From, To); } }
	Launch(S, bReal);
	if (S.Len > 0.f) { Shots.Add(S); }
}

// ---------------------------------------------------------------------------
// L'IA: mira al bersaglio trovato da FindMark, un'arma alla volta
// ---------------------------------------------------------------------------
void AEyeGiant::UpdateGuns(float Dt)
{
	bAiming = bMark;
	if (!bMark || Aim < 0.6f) { return; }
	GunCool[0] -= Dt;
	GunCool[1] -= Dt;
	static const float Every[3][2] = { { 3.6f, 13.f }, { 7.5f, 5.5f }, { 4.2f, 11.f } };
	for (int32 w = 1; w >= 0; --w)
	{
		if (GunCool[w] > 0.f) { continue; }
		GunCool[w] = Every[Faction][w] * FMath::FRandRange(0.85f, 1.25f);
		GunCool[1 - w] = FMath::Max(GunCool[1 - w], 1.6f);
		Trigger(w, Mark, this, true);
		return;
	}
}

// ---------------------------------------------------------------------------
// Chi guida: clic l'arma principale, clic destro la seconda. Si mira dove si guarda, fino a 350 m
// ---------------------------------------------------------------------------
void AEyeGiant::PilotGuns(float Dt, AEyeSurvivor* P, APlayerController* PC, bool bMenu)
{
	GunCool[0] -= Dt;
	GunCool[1] -= Dt;
	const bool bA = !bMenu && (PC->IsInputKeyDown(EKeys::LeftMouseButton) || GTestFire), bB = !bMenu && (PC->IsInputKeyDown(EKeys::RightMouseButton) || GTestFire);
	bAiming = bA || bB;
	if (Faction == 1) { BeamHeat = FMath::Clamp(BeamHeat + (bA && !bBeamHot ? Dt / 4.f : -Dt / 2.5f), 0.f, 1.f); if (BeamHeat >= 1.f) { bBeamHot = true; } else if (BeamHeat <= 0.f) { bBeamHot = false; } }
	if (!bAiming || Aim < 0.5f) { return; }
	const int32 w = bB && GunCool[1] <= 0.f ? 1 : 0;
	if (GunCool[w] > 0.f || (w == 0 && !bA) || (w == 0 && Faction == 1 && bBeamHot)) { return; }
	static const float Every[3][2] = { { 1.3f, 6.f }, { 0.12f, 1.6f }, { 0.13f, 5.f } };
	GunCool[w] = Every[Faction][w];
	const FVector Eye = P->GetEye(), Dir = P->GetView().Vector();
	const float Skip = GThirdView ? FMath::Max(900.f, FVector::DotProduct(GetActorLocation() + FVector(0.f, 0.f, 3000.f) - Eye, Dir) + 1500.f) : 900.f;   // da fuori: oltre il colosso
	const FVector A = Eye + Dir * Skip;
	float Far = GunRange;
	FIntVector V; FVector Hit, N; float D = 0.f;
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && W->Raycast(A, Dir, Far, V, Hit, N, D)) { Far = D; }
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(EyeGiantAim), false, this);
	Q.AddIgnoredActor(P);
	if (GetWorld()->LineTraceSingleByChannel(H, A, A + Dir * Far, ECC_Visibility, Q)) { Far = H.Distance; }
	Trigger(w, A + Dir * Far, P, false);
}

void AEyeNetState::Multicast_GiantShot_Implementation(int32 Id, uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To)
{
	if (HasAuthority()) { return; }
	AEyeGiant* G = AEyeGiant::FindByNetId(this, Id);
	if (G && !G->IsPiloted()) { G->NetShot(Kind, From, To, nullptr, false); }   // (chi lo guida il suo colpo l'ha gia' visto)
}

void AEyeTerraController::Server_GiantShot_Implementation(int32 Id, uint8 Kind, FVector_NetQuantize From, FVector_NetQuantize To)
{
	AEyeGiant* G = AEyeGiant::FindByNetId(this, Id);
	if (!G || G->IsDead() || !PlayerState || G->GetRemotePilot() != PlayerState->GetPlayerId()) { return; }
	if (FVector::DistSquared(From, G->GetActorLocation()) > FMath::Square(12000.0) || FVector::DistSquared(From, To) > FMath::Square(45000.0)) { return; }
	G->NetShot(Kind, From, To, GetPawn(), true);
}

// ---------------------------------------------------------------------------
// CAMMINANDO DISTRUGGE: tutto quello che il corpo tocca (case, muri, ponti, alberi) si sbriciola; il terreno no
// ---------------------------------------------------------------------------
float AEyeGiant::TrueGround(const FVector& P) const
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return P.Z; }
	const EyeTerra::FColumnSample S = W->SampleAt(P);
	const float T = FMath::Max(S.CityWeight > 0.5f ? S.CityGround : S.Height, EyeTerra::WaterLevel) * EyeTerra::VoxelSize;
	const float G = W->IsGeneratedAt(P) ? W->GroundZ(P) : T;
	return FMath::Min(G, T + EyeTerra::VoxelSize);
}

void AEyeGiant::Smash(float Dt, float Fwd, AActor* By)
{
	SmashCool -= Dt;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || bPuppet || SmashCool > 0.f || FMath::Abs(Fwd) < 0.1f) { return; }
	SmashCool = 0.14f;
	const FVector Me = GetActorLocation(), Dir = FRotator(0.f, Heading, 0.f).Vector() * FMath::Sign(Fwd), Sd(-Dir.Y, Dir.X, 0.f);
	const float Wide = Faction == 2 ? 1500.f : 900.f, Tall = Faction == 2 ? 2600.f : 5200.f, R = 430.f;
	int32 Done = 0, Gone = 0;
	FVector Last = Me;
	for (int32 a = 0; a < 3 && Done < 3; ++a) for (int32 s = 0; s < 5 && Done < 3; ++s)
	{
		const float Side = (s % 2 ? -1.f : 1.f) * ((s + 1) / 2) * Wide * 0.5f;
		const FVector Q = Me + Dir * (a * 550.f + 150.f) + Sd * Side;
		if (!W->IsGeneratedAt(Q)) { continue; }
		const float G = TrueGround(Q), Top = FMath::Min(W->GroundZ(Q), Me.Z + Tall);
		if (Top - G < 220.f) { continue; }
		// dal basso: quello che sta sopra perde l'appoggio e crolla da solo
		for (float Z = G + R * 0.75f; Z < Top + R * 0.5f && Done < 3; Z += R * 1.2f)
		{
			const FVector At(Q.X, Q.Y, Z);
			bool bFull = false;
			for (int32 k = 0; k < 7 && !bFull; ++k) { static const FVector O[7] = { FVector(0, 0, 0), FVector(200, 0, 0), FVector(-200, 0, 0), FVector(0, 200, 0), FVector(0, -200, 0), FVector(0, 0, 200), FVector(0, 0, -200) }; bFull = W->IsSolid(AEyeVoxelWorld::ToVoxel(At + O[k])); }
			if (!bFull) { continue; }
			const int32 N = W->Carve(At, R, false, 10);
			++Done;
			if (N > 0) { Gone += N; Last = At; }
		}
	}
	if (Gone == 0) { return; }
	Trampled += Gone;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this)) { FX->Smoke(Last, 3, 520.f, FLinearColor(0.3f, 0.27f, 0.24f), 4.f, 60.f); }
	if (FMath::FRand() < 0.35f)
	{
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->PlayFar(TEXT("explosion_far"), Last, 0.7f, FMath::FRandRange(0.6f, 0.8f), 50000.f); }
		AEyeSurvivor::Shake(this, Last, 0.35f, 9000.f);
	}
}
