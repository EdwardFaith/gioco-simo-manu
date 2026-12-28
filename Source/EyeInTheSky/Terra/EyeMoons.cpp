// EYE IN THE SKY - (Claude di Simo) LE LUNE (chiesto dall'utente).
//
// Ogni luna e' una mappa piccola con la gravita' bassa (Terra/EyeTerraGenMoon.cpp). Al centro c'e' la sua base: via la
// guarnigione e dodici secondi li' (Terra/EyePosts.cpp) e la luna e' della tua fazione, col suo bonus.
// Al quadro di comando (F) si accendono i quattro motori: sulla mappa del pianeta si sceglie il punto, SPAZIO e la luna
// parte. In 45 secondi cade, e finche' cade la si puo' ancora correggere. Lo schianto e' vero: un cratere di 400 metri, i
// palazzi rasi al suolo, la citta' colpita senza guarnigione, mura e caserme. La luna non c'e' piu' (e nemmeno il bonus)
// fino a una nuova guerra. Le tre capitali hanno uno scudo che la devia: li' si nasce.
// Decide chi ospita (FEyeNetConquest::Impacts e Fall, ordine EyeGeneral::MoonGo); crateri ed effetti li fa ogni computer.
#include "Terra/EyeMoons.h"
#include "Terra/EyeConquest.h"
#include "Terra/EyePlanetMap.h"
#include "Terra/EyePosts.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSpiderBot.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraPlaces.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWar.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeGroundMap.h"
#include "Space/EyeTerraSpace.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	EyeMoons::FView GView;
	float GSend = 0.f;
	// dopo lo schianto: il fumo sopra il cratere
	FVector GSmokeAt = FVector::ZeroVector;
	float GSmoke = 0.f;

	const FEyeNetConquest* State(const UObject* Ctx)
	{
		const AEyeNetState* NS = AEyeNetState::Get(Ctx);
		return NS ? &NS->Conquest : nullptr;
	}

	FVector WorldOf(int32 Planet, const FIntPoint& Local, float Z = 0.f)
	{
		return FVector(PlanetCenterX(Planet) + (double)Local.X * VoxelSize, (double)Local.Y * VoxelSize, Z);
	}
}

float EyeMoons::FallSeconds()
{
	static const float V = [] { float S = 45.f; FParse::Value(FCommandLine::Get(), TEXT("EyeLunaCade="), S); return S; }();
	return V;
}

FString EyeMoons::GiftText(int32 Body)
{
	switch (GiftOf(Body))
	{
	case Men: return FString::Printf(TEXT("+%d ARMATE A OGNI TURNO"), MenPerMoon);
	case Goods: return FString::Printf(TEXT("+%d RISORSE DI GUERRA A OGNI TURNO"), GoodsPerMoon);
	case Radar: return EyeConquest::BonusText(EyeConquest::EBonus::Radar);
	case Factory: return EyeConquest::BonusText(EyeConquest::EBonus::Factory);
	case Hangar: return EyeConquest::BonusText(EyeConquest::EBonus::Hangar);
	default: return EyeConquest::BonusText(EyeConquest::EBonus::Hospital);
	}
}

int32 EyeMoons::OwnerOf(const UObject* Ctx, int32 Body)
{
	if (!IsMoon(Body) || IsMoonGone(Body)) { return -1; }
	if (const FEyeNetConquest* S = State(Ctx))
	{
		const int64 Id = (int64)FGenerator::MoonBaseOf(Body).Id;
		const FEyeNetPost* X = S->Posts.FindByPredicate([Id](const FEyeNetPost& Y) { return Y.Id == Id; });
		if (X && X->Owner < 3) { return X->Owner; }
	}
	const uint8 O = Planet(MoonParent(Body)).Owner;
	return O < 3 ? O : 3;
}

static int32 CountGift(const UObject* Ctx, int32 Side, EyeMoons::EGift G)
{
	int32 N = 0;
	for (int32 b = SystemCount; b < BodyCount; ++b) { N += EyeMoons::GiftOf(b) == G && EyeMoons::OwnerOf(Ctx, b) == Side ? 1 : 0; }
	return N;
}
int32 EyeMoons::ArmiesOf(const UObject* Ctx, int32 Side) { return CountGift(Ctx, Side, Men) * MenPerMoon; }
int32 EyeMoons::GoodsOf(const UObject* Ctx, int32 Side) { return CountGift(Ctx, Side, Goods) * GoodsPerMoon; }
int32 EyeMoons::PerksOf(const UObject* Ctx, int32 Side)
{
	using EyeConquest::EBonus;
	int32 P = 0;
	if (CountGift(Ctx, Side, Radar)) { P |= 1 << (int32)EBonus::Radar; }
	if (CountGift(Ctx, Side, Factory)) { P |= 1 << (int32)EBonus::Factory; }
	if (CountGift(Ctx, Side, Hangar)) { P |= 1 << (int32)EBonus::Hangar; }
	if (CountGift(Ctx, Side, Hospital)) { P |= 1 << (int32)EBonus::Hospital; }
	return P;
}

bool EyeMoons::GetFall(const UObject* Ctx, FFall& Out)
{
	Out = FFall();
	const FEyeNetConquest* S = State(Ctx);
	if (!S || !IsMoon(S->Fall.Body) || IsMoonGone(S->Fall.Body)) { return false; }
	Out.Body = S->Fall.Body;
	Out.Side = S->Fall.Side;
	Out.Length = S->Fall.Length > 0.f ? S->Fall.Length : FallSeconds();
	Out.T = FMath::Clamp((S->Clock - S->Fall.Start) / Out.Length, 0.f, 1.f);
	const int32 Pl = MoonParent(Out.Body);
	Out.At = WorldOf(Pl, FIntPoint(S->Fall.X, S->Fall.Y));
	if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx))
	{
		// (la quota del suolo si chiede solo quando il punto cambia)
		static FIntPoint Last(INT_MAX, 0);
		static float Z = 0.f;
		const FIntPoint V(Pl * PlanetSpacing + S->Fall.X, S->Fall.Y);
		if (V != Last) { Last = V; Z = W->GetGen().SampleNow(V.X, V.Y).Height * (float)VoxelSize; }
		Out.At.Z = Z;
	}
	return true;
}

FIntPoint EyeMoons::Allowed(const UObject* Ctx, int32 Pl, FIntPoint At, bool* bPushed)
{
	if (bPushed) { *bPushed = false; }
	const int32 T = TileOf(Pl);
	At = FIntPoint(WrapAround(At.X, 0, T), WrapAround(At.Y, 0, T));
	const EyeConquest::FLayout* L = EyeConquest::Get(Ctx);
	if (!L || !L->PlanetCities.IsValidIndex(Pl)) { return At; }
	for (int32 c : L->PlanetCities[Pl])
	{
		const FCity& C = L->Cities[c].City;
		if (C.Capital > 2) { continue; }
		const float Safe = C.Radius + ImpactRadius * 1.4f + 60.f;
		FVector2f D((float)WrapAround(At.X - (C.Center.X - Pl * PlanetSpacing), 0, T), (float)WrapAround(At.Y - C.Center.Y, 0, T));
		const float Len = D.Size();
		if (Len >= Safe) { continue; }
		D = Len > 1.f ? D / Len : FVector2f(1.f, 0.f);
		At = FIntPoint(C.Center.X - Pl * PlanetSpacing + FMath::RoundToInt(D.X * Safe), C.Center.Y + FMath::RoundToInt(D.Y * Safe));
		if (bPushed) { *bPushed = true; }
	}
	return At;
}

bool EyeMoons::IsDriving() { return GView.bDriving; }
const EyeMoons::FView& EyeMoons::GetView() { return GView; }

// ----------------------------------------------------------------------
// Chi ospita: la partenza, la correzione, lo schianto
// ----------------------------------------------------------------------
void AEyeWar::MoonOrder(FEyeNetConquest& S, AEyeSurvivor* By, int32 F, int32 Body, const FVector& Aim)
{
	if (!By || !IsMoon(Body) || F < 0 || F > 2 || EyeMoons::OwnerOf(this, Body) != F) { return; }
	const int32 Pl = MoonParent(Body);
	const FIntPoint At = EyeMoons::Allowed(this, Pl, FIntPoint(FMath::RoundToInt(FMath::Clamp(Aim.X, -1.0e6, 1.0e6)), FMath::RoundToInt(FMath::Clamp(Aim.Y, -1.0e6, 1.0e6))));
	if (S.Fall.Body == Body)
	{
		// la correzione durante la caduta: a passi corti (non si puo' saltare da una parte all'altra)
		const int32 T = TileOf(Pl);
		const FVector2f D((float)WrapAround(At.X - S.Fall.X, 0, T), (float)WrapAround(At.Y - S.Fall.Y, 0, T));
		if (D.Size() > 600.f || S.Fall.Side != F) { return; }
		S.Fall.X = At.X;
		S.Fall.Y = At.Y;
		return;
	}
	if (IsMoon(S.Fall.Body)) { return; }   // una alla volta
	// i motori si accendono solo dal quadro
	if (FVector::Dist(By->GetActorLocation(), AEyeTerraPlaces::PlaceLocation(FGenerator::MoonBaseOf(Body))) > 3000.f) { return; }
	BeginFall(S, Body, At, F, 0.f);
	Announce(FString::Printf(TEXT("I %s HANNO ACCESO I MOTORI DI %s: LA LUNA CADE SU %s!"), EyeConquest::SideName(F), *Planet(Body).Name, *Planet(Pl).Name));
}

void AEyeWar::BeginFall(FEyeNetConquest& S, int32 Body, const FIntPoint& At, int32 F, float Length)
{
	const int32 Pl = MoonParent(Body);
	S.Fall.Length = Length;
	S.Fall.Body = (int16)Body;
	S.Fall.X = At.X;
	S.Fall.Y = At.Y;
	S.Fall.Side = (uint8)F;
	S.Fall.Start = S.Clock;
	UE_LOG(LogTemp, Display, TEXT("EyeMoons: %s parte verso %s, punto %d %d"), *Planet(Body).Name, *Planet(Pl).Name, At.X, At.Y);
}

void AEyeWar::UpdateMoons(FEyeNetConquest& S)
{
	if (!IsMoon(S.Fall.Body) || S.Clock - S.Fall.Start < (S.Fall.Length > 0.f ? S.Fall.Length : EyeMoons::FallSeconds())) { return; }
	const EyeConquest::FLayout* L = EyeConquest::Get(this);
	const int32 Body = S.Fall.Body, Pl = MoonParent(Body), F = S.Fall.Side;
	FEyeNetImpact K;
	K.Body = (int16)Body;
	K.X = S.Fall.X;
	K.Y = S.Fall.Y;
	S.Fall = FEyeNetMoonFall();
	S.Impacts.Add(K);
	S.Posts.RemoveAll([Body](const FEyeNetPost& X) { return EyeMoons::BodyOfPlace((uint64)X.Id) == Body; });
	// le citta' sotto: niente guarnigione, mura, scudi, contraerea; le caserme nella conca sono in rovina e di nessuno
	const FVector At = WorldOf(Pl, FIntPoint(K.X, K.Y));
	const float R = ImpactRadius * (float)VoxelSize;
	FString Hit;
	for (int32 c : L->PlanetCities[Pl]) { if (S.Cores.IsValidIndex(c) && EyeConquest::WrapDist2D(At, L->Cities[c].Center()) <= R * 1.2f + L->Cities[c].Radius()) { S.Cores[c] = 0; CoreHPF.Remove(c); } }   // (Claude di Manu) e il nucleo
	for (int32 c : L->PlanetCities[Pl])
	{
		const EyeConquest::FCityInfo& CI = L->Cities[c];
		if (EyeConquest::WrapDist2D(At, CI.Center()) > R * 1.2f + CI.Radius()) { continue; }
		int32 Down = 0;
		for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p)
		{
			S.Generators[p] = 0;
			if (S.Hearts.IsValidIndex(p)) { S.Hearts[p] = 0; }
			GenHPF.Remove(p);
			if (S.Flaks.IsValidIndex(p) && S.Flaks[p] > 0) { S.Flaks[p] = 0; }
			if (EyeConquest::WrapDist2D(At, L->Points[p].Feet()) > R * 1.25f) { continue; }
			S.Barracks[p] = 0;
			S.Owners[p] = (uint8)EyeConquest::Neutral;
			++Down;
		}
		const float Keep = Down > 0 ? 0.1f : 0.5f;
		for (int32 s = 0; s < EyeConquest::Sides; ++s) { uint16& M = S.Garrison[c * EyeConquest::Sides + s]; M = (uint16)(M * Keep); }
		if (S.Walls.IsValidIndex(c)) { S.Walls[c] = 0; }
		Hit += (Hit.IsEmpty() ? TEXT("") : TEXT(", ")) + CI.Name;
		UE_LOG(LogTemp, Display, TEXT("EyeMoons: %s colpita, %d caserme distrutte su %d"), *CI.Name, Down, CI.NumPoints);
	}
	// chi sta sotto (nemici, soldati, bestie) muore
	TArray<AEyeTerraEnemy*> Die;
	for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead() && PlanetAtWorld(It->GetActorLocation().X) == Pl && EyeConquest::WrapDist2D(At, It->GetActorLocation()) < R * 1.15f) { Die.Add(*It); }
	}
	for (AEyeTerraEnemy* E : Die) { E->TakeDamage(1.0e6f, FDamageEvent(), nullptr, nullptr); }
	Announce(FString::Printf(TEXT("%s SI E' SCHIANTATA SU %s%s%s"), *Planet(Body).Name, *Planet(Pl).Name, Hit.IsEmpty() ? TEXT("") : TEXT(": COLPITA "), *Hit));
	UE_LOG(LogTemp, Display, TEXT("EyeMoons: SCHIANTO di %s (dei %s) su %s a %d %d, nemici morti %d"), *Planet(Body).Name, EyeConquest::SideName(F), *Planet(Pl).Name, K.X, K.Y, Die.Num());
	Save();
}

void AEyeWar::SendMoon(AEyeSurvivor* Me, int32 Body, const FIntPoint& Aim)
{
	const FVector At(Aim.X, Aim.Y, 0.f);
	if (AEyeTerraController* PC = EyeNet::IsClient(Me) ? EyeNet::LocalController(Me) : nullptr) { PC->Server_General(EyeGeneral::MoonGo, At, Me->GetActorLocation(), Body, (uint8)Me->GetFaction()); return; }
	if (AEyeNetState* NS = AEyeNetState::Get(this)) { MoonOrder(NS->Conquest, Me, Me->GetFaction(), Body, At); }
}

// ----------------------------------------------------------------------
// Ogni computer
// ----------------------------------------------------------------------
/** La luna non c'e' piu': chi ci stava sopra (con la sua nave) si ritrova sull'argine del cratere. Chi stava sotto, no. */
static void Boom(UObject* Ctx, AEyeSurvivor* Me, const FMoonImpact& K)
{
	const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	if (!Me || !W) { return; }
	const int32 Pl = K.Planet();
	const FVector C((K.X + 0.5) * VoxelSize, (K.Y + 0.5) * VoxelSize, W->GetGen().SampleNow(K.X, K.Y).Height * (double)VoxelSize);
	const float R = ImpactRadius * (float)VoxelSize;
	const FVector At = Me->GetActorLocation();
	const int32 Here = PlanetAtWorld(At.X);
	GView = EyeMoons::FView();
	AEyeWingShip* Wing = AEyeWingShip::Mine(Me);
	AEyeTerraBase* Home = AEyeTerraBase::Get(Ctx);
	FVector Off;
	const bool bAboard = Home && Home->IsFlying() && (Home->GetPilot() == Me || Home->IsAboard(At, Off));
	if (Here == K.Body)
	{
		Me->SetSeatCam(false);
		AEyeTerraSpace::ForgetFreeOrbit(Ctx);
		// il punto dell'argine piu' alto
		FIntPoint Best(K.X + ImpactRadius, K.Y);
		int32 BestH = -1;
		for (int32 i = 0; i < 48; ++i)
		{
			const float A = i * PI / 24.f;
			const FIntPoint V(K.X + FMath::RoundToInt(FMath::Cos(A) * ImpactRadius * 1.06f), K.Y + FMath::RoundToInt(FMath::Sin(A) * ImpactRadius * 1.06f));
			const int32 H = W->GetGen().SampleNow(V.X, V.Y).Height;
			if (H > BestH) { BestH = H; Best = V; }
		}
		const FVector To((Best.X + 0.5) * VoxelSize, (Best.Y + 0.5) * VoxelSize, (BestH + 3) * (double)VoxelSize);
		if (bAboard) { if (Home->IsMine()) { Home->OrbitShift(Home->GetShipCenter(), To + FVector(0, 0, 60000.f), FQuat::Identity); } }
		else if (AEyeWingShip* Ride = AEyeWingShip::PilotedBy(Me)) { Ride->OrbitShift(Ride->GetActorLocation(), To + FVector(0, 0, 40000.f), FQuat::Identity); }
		else
		{
			if (Wing && PlanetAtWorld(Wing->GetActorLocation().X) == K.Body) { Wing->OrbitShift(Wing->GetActorLocation(), To + (To - C).GetSafeNormal2D() * 9000.f + FVector(0, 0, 3000.f), FQuat::Identity); }
			Me->Teleport(To);
			const FRotator Rv = (C - To).Rotation();
			Me->SetView(Rv.Yaw, FMath::Clamp(Rv.Pitch, -35.f, 0.f));
		}
		Me->ShowMessage(FString::Printf(TEXT("SEI SALTATO GIU' IN TEMPO. %s NON C'E' PIU'"), *Planet(K.Body).Name), 6.f, true);
		if (AEyeSpiderBot* Bot = AEyeSpiderBot::Get(Ctx)) { Bot->Say(TEXT("Abbiamo parcheggiato una luna. Male. Ma l'abbiamo parcheggiata.")); }
	}
	else if (Here == Pl)
	{
		const float D = EyeConquest::WrapDist2D(At, C);
		const float Up = AEyeTerraSpace::AltitudeOf(Ctx, At);
		if (D < R * 1.12f && Up < 45000.f) { Me->TakeDamage(1.0e6f, FDamageEvent(), nullptr, nullptr); }
		else if (D < R * 3.f && Up < 45000.f) { Me->TakeDamage(70.f * (1.f - (D - R) / (R * 2.f)), FDamageEvent(), nullptr, nullptr); }
		if (Wing && !Wing->IsActorBeingDestroyed() && AEyeWingShip::PilotedBy(Me) == nullptr && EyeConquest::WrapDist2D(Wing->GetActorLocation(), C) < R * 1.12f)
		{
			Me->ShowMessage(TEXT("LA TUA NAVE ERA SOTTO LA LUNA: RICHIAMALA (K)"), 5.f);
			const FVector Dir = (Wing->GetActorLocation() - C).GetSafeNormal2D();
			Wing->OrbitShift(Wing->GetActorLocation(), C + (Dir.IsNearlyZero() ? FVector::ForwardVector : Dir) * R * 1.3f + FVector(0, 0, 9000.f), FQuat::Identity);
		}
	}
	else { return; }   // altrove si legge solo la notizia
	AEyeSurvivor::Shake(Ctx, Me->GetActorLocation(), 1.f, 100000.f);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx))
	{
		FX->Flash(Me->GetActorLocation() + FVector(0, 0, 3000.f), FLinearColor(1.f, 0.75f, 0.5f), 90.f, 60000.f, 1.6f);
		FX->Flash(C + FVector(0, 0, 9000.f), FLinearColor(1.f, 0.5f, 0.2f), 140.f, 200000.f, 3.f);
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("explosion_far"), 1.f, 0.35f); Sfx->Play2D(TEXT("explosion_far"), 0.9f, 0.6f); }
	GSmokeAt = C;
	GSmoke = 26.f;
}

/** I crateri di questo computer diventano quelli di chi ospita. */
static void SyncImpacts(UObject* Ctx, AEyeSurvivor* Me, const FEyeNetConquest& S)
{
	static TWeakObjectPtr<UWorld> Seen;   // entrando in una partita i crateri ci sono gia': niente botto
	const bool bFirst = Seen.Get() != Ctx->GetWorld();
	Seen = Ctx->GetWorld();
	TArray<FMoonImpact> Now, Old;
	for (const FEyeNetImpact& X : S.Impacts) { if (IsMoon(X.Body)) { FMoonImpact& K = Now.AddDefaulted_GetRef(); K.Body = X.Body; K.X = MoonParent(X.Body) * PlanetSpacing + X.X; K.Y = X.Y; } }
	GetImpacts(Old);
	if (Now == Old) { return; }
	SetImpacts(Now);
	EyeGroundMap::Forget();
	EyePlanetMap::Forget();
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	auto Redo = [W](const FMoonImpact& K) { if (W) { W->RegenArea(FVector(K.X * (double)VoxelSize, K.Y * (double)VoxelSize, 0.0), ImpactRadius * 2.0 * VoxelSize); } };
	for (const FMoonImpact& K : Old) { if (!Now.Contains(K)) { Redo(K); } }
	for (const FMoonImpact& K : Now) { if (!Old.Contains(K)) { Redo(K); if (!bFirst) { Boom(Ctx, Me, K); } } }
	UE_LOG(LogTemp, Display, TEXT("EyeMoons: %d lune cadute su questo computer"), Now.Num());
}

void EyeMoons::Tick(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	const FEyeNetConquest* S = State(Ctx);
	if (!S || !Me) { return; }
	static TWeakObjectPtr<UWorld> Last;
	if (Last.Get() != Ctx->GetWorld()) { Last = Ctx->GetWorld(); GView = FView(); GSmoke = 0.f; }
	if (S->Owners.Num() > 0) { SyncImpacts(Ctx, Me, *S); }
	// chi si ritrova su una luna che non c'e' piu' (partita ripresa, viaggio a meta') torna sul pianeta
	static float Lost = 0.f;
	if (Me->IsReady() && !Me->IsDead() && !Me->IsRemoteCopy() && IsMoonGone(PlanetAtWorld(Me->GetActorLocation().X)))
	{
		if ((Lost += Dt) > 3.f)
		{
			Lost = 0.f;
			TArray<FMoonImpact> All;
			GetImpacts(All);
			const int32 On = PlanetAtWorld(Me->GetActorLocation().X);
			for (const FMoonImpact& K : All) { if (K.Body == On) { Boom(Ctx, Me, K); break; } }
		}
	}
	else { Lost = 0.f; }
	AEyeTerraFX* FX = AEyeTerraFX::Get(Ctx);
	if (GSmoke > 0.f && FX)
	{
		// la colonna di fumo e polvere sul cratere
		GSmoke -= Dt;
		// i primi secondi: il fuoco che sale dalla conca
		if (GSmoke > 20.f && FMath::FRand() < Dt * 9.f)
		{
			const float A = FMath::FRandRange(0.f, 2.f * PI), Rd = FMath::Sqrt(FMath::FRand()) * ImpactRadius * VoxelSize * 0.8f;
			FX->Fireball(GSmokeAt + FVector(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, FMath::FRandRange(500.f, 9000.f)), FMath::FRandRange(1800.f, 4200.f));
		}
		if (FMath::FRand() < Dt * 14.f)
		{
			const float A = FMath::FRandRange(0.f, 2.f * PI), Rd = FMath::FRand() * ImpactRadius * VoxelSize * 0.7f;
			const float K = FMath::Clamp(GSmoke / 26.f, 0.f, 1.f);
			FX->Smoke(GSmokeAt + FVector(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 200.f), 1, 900.f + 1500.f * FMath::FRand(), FMath::Lerp(FLinearColor(0.2f, 0.18f, 0.17f), FLinearColor(0.5f, 0.24f, 0.1f), K * 0.6f), 9.f, 1500.f * K + 300.f);
		}
	}
	FFall Fall;
	GetFall(Ctx, Fall);
	const FVector At = Me->GetActorLocation();
	const int32 Here = PlanetAtWorld(At.X);
	GView.bFalling = Fall.Body >= 0;
	GView.Prompt.Reset();
	if (Fall.Body >= 0)
	{
		GView.Left = (1.f - Fall.T) * Fall.Length;
		if (Here == MoonParent(Fall.Body) || Here == Fall.Body) { AEyeSurvivor::Shake(Ctx, At, Dt * FMath::Lerp(0.15f, 1.1f, FMath::Square(Fall.T)), 100000.f); }
	}
	if (!IsMoon(Here)) { if (GView.bDriving) { GView.bDriving = false; Me->SetSeatCam(false); } GView.Body = Fall.Body; GView.Planet = Fall.Body >= 0 ? MoonParent(Fall.Body) : 0; return; }
	const FPlace Base = FGenerator::MoonBaseOf(Here);
	const FVector C = AEyeTerraPlaces::PlaceLocation(Base);
	// i motori accesi: fuoco dai quattro ugelli
	if (Fall.Body == Here && FX && FVector::Dist(At, C) < 60000.f)
	{
		for (int32 i = 0; i < 4; ++i)
		{
			const FVector E = C + FVector((i & 1) ? 900.f : -900.f, (i & 2) ? 900.f : -900.f, 1000.f);
			if (FMath::FRand() < Dt * 9.f) { FX->Flash(E + FVector(0, 0, 300.f), FLinearColor(0.45f, 0.7f, 1.f), 12.f, 3500.f, 0.25f); }
			if (FMath::FRand() < Dt * 14.f) { FX->Smoke(E, 1, 130.f, FLinearColor(0.35f, 0.6f, 1.f), 0.7f, 5200.f); }
		}
	}
	const APlayerController* PC = Cast<APlayerController>(Me->GetController());
	const int32 F = Me->GetFaction();
	const bool bMine = OwnerOf(Ctx, Here) == F;
	const bool bNear = FVector::Dist2D(At, C) < 330.f && FMath::Abs(At.Z - C.Z) < 400.f;
	const bool bOtherFall = Fall.Body >= 0 && Fall.Body != Here;
	if (!PC || Me->IsRemoteCopy()) { return; }
	if (!GView.bDriving)
	{
		if (!bNear || Me->IsDead() || Me->IsInMenu() || Me->IsRiding()) { return; }
		if (!bMine) { GView.Prompt = TEXT("QUADRO DI COMANDO: PRIMA CONQUISTA LA LUNA"); return; }
		if (bOtherFall) { GView.Prompt = TEXT("C'E' GIA' UNA LUNA CHE CADE: UNA ALLA VOLTA"); return; }
		GView.Prompt = Fall.Body == Here ? TEXT("[F] RIPRENDI I COMANDI DELLA LUNA") : TEXT("[F] GUIDA LA LUNA");
		static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeLuneTest"));
		if (!PC->WasInputKeyJustPressed(EKeys::F) && !bTest) { return; }
		if (bTest && !FParse::Param(FCommandLine::Get(), TEXT("EyeLuneGuida"))) { return; }
		GView.bDriving = true;
		GView.Body = Here;
		GView.Planet = MoonParent(Here);
		GView.Aim = Fall.Body == Here ? FVector2D(S->Fall.X, S->Fall.Y) : FVector2D(1500.0, 1500.0);
		if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("bell"), 0.4f, 0.6f); }
		return;
	}
	// AI COMANDI: la vista sopra la base, col pianeta davanti
	if (Me->IsDead() || !bMine || bOtherFall || (Fall.Body < 0 && (PC->WasInputKeyJustPressed(EKeys::F) || PC->WasInputKeyJustPressed(EKeys::BackSpace))) || (Fall.Body == Here && PC->WasInputKeyJustPressed(EKeys::BackSpace)))
	{
		GView.bDriving = false;
		Me->SetSeatCam(false);
		return;
	}
	const FVector Dir = ParentDir();
	Me->SetSeatCam(true, C + FVector(-Dir.X * 11000.f, 0.f, 2600.f), true, FRotator(12.f, 22.f, 0.f));   // la mappa sta a destra: base e pianeta a sinistra
	auto Key = [PC](const FKey& A, const FKey& B) { return PC->IsInputKeyDown(A) || PC->IsInputKeyDown(B); };
	FVector2D Move(0.0, 0.0);
	if (!Me->IsInMenu())
	{
		Move.X = (Key(EKeys::D, EKeys::Right) ? 1.0 : 0.0) - (Key(EKeys::A, EKeys::Left) ? 1.0 : 0.0);
		Move.Y = (Key(EKeys::S, EKeys::Down) ? 1.0 : 0.0) - (Key(EKeys::W, EKeys::Up) ? 1.0 : 0.0);
	}
	const double Speed = Fall.Body == Here ? 260.0 : (PC->IsInputKeyDown(EKeys::LeftShift) ? 6000.0 : 2600.0);
	GView.Aim += Move.GetSafeNormal() * Speed * Dt;
	const FIntPoint Ok = Allowed(Ctx, GView.Planet, FIntPoint(FMath::RoundToInt(GView.Aim.X), FMath::RoundToInt(GView.Aim.Y)));
	if (FMath::Abs(Ok.X - GView.Aim.X) > 1.0 || FMath::Abs(Ok.Y - GView.Aim.Y) > 1.0) { GView.Aim = FVector2D(Ok); }
	AEyeWar* War = AEyeWar::Get(Ctx);
	GSend -= Dt;
	if (Fall.Body < 0)
	{
		if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) && War && GSend <= 0.f)
		{
			GSend = 1.f;
			War->SendMoon(Me, Here, Ok);
			if (UEyeSfx* Sfx = UEyeSfx::Get(Ctx)) { Sfx->Play2D(TEXT("explosion_far"), 0.7f, 0.5f); }
		}
	}
	else if (!Move.IsNearlyZero() && GSend <= 0.f && War) { GSend = 0.25f; War->SendMoon(Me, Here, Ok); }
}

// ----------------------------------------------------------------------
// -EyeLuneTest: la luna, la sua base, la conquista, i comandi, la caduta e il cratere (foto Luna_*)
// ----------------------------------------------------------------------
void EyeMoons::Test(UObject* Ctx, AEyeSurvivor* Me, float Dt)
{
	static float T = 0.f;
	static int32 Step = 0;
	static int32 Body = -1;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(Ctx);
	AEyeWar* War = AEyeWar::Get(Ctx);
	const EyeConquest::FLayout* L = EyeConquest::Get(Ctx);
	if (!W || !War || !L || !Me->IsReady()) { return; }
	T += Dt;
	static const bool bHost = FParse::Param(FCommandLine::Get(), TEXT("EyeLuneOspite"));
	if (bHost || EyeNet::IsClient(Ctx))
	{
		// in due: chi entra guida la luna, chi ospita la guarda cadere
		const int32 B = MoonBody(0, 0);
		FFall F; GetFall(Ctx, F);
		static float Next = 0.f;
		static bool bGone = false, bShot = false;
		auto Snap = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(FString(N), true, false); };
		if (!bHost)
		{
			if (Step == 0 && T > 8.f) { Me->Teleport(AEyeTerraPlaces::PlaceLocation(FGenerator::MoonBaseOf(B)) + FVector(-250.f, 0.f, 30.f)); Step = 1; T = 0.f; }
			if (Step == 1 && T > 12.f) { War->SendMoon(Me, B, FIntPoint(1728, 896)); UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: chi entra manda la luna")); Step = 2; T = 0.f; }
			if (Step == 2 && T > 10.f) { War->SendMoon(Me, B, FIntPoint(1900, 896)); Step = 3; }
		}
		else if (F.Body >= 0 && Step == 0) { Step = 1; Me->Teleport(F.At + FVector(-ImpactRadius * VoxelSize * 1.5f, 0.f, 6000.f)); Me->SetView(0.f, 15.f); }
		if ((Next -= Dt) < 0.f) { Next = 6.f; UE_LOG(LogTemp, Display, TEXT("EyeLuneTest %s: cade %d t %.2f punto %.0f, sparita %d, sono sul corpo %d a %s, vita %.0f"), bHost ? TEXT("OSPITE") : TEXT("CLIENTE"), F.Body, F.T, (F.At.X - PlanetCenterX(0)) / VoxelSize, IsMoonGone(B) ? 1 : 0, PlanetAtWorld(Me->GetActorLocation().X), *Me->GetActorLocation().ToCompactString(), Me->GetHealth()); }
		if (IsMoonGone(B) && !bGone) { bGone = true; T = 0.f; }
		if (bGone && !bShot && T > 5.f) { bShot = true; Snap(bHost ? TEXT("LunaDue_ospite.png") : TEXT("LunaDue_cliente.png")); }
		return;
	}
	if (Me->GetHealth() < 60.f) { Me->Heal(100.f); }
	static int32 Which = -1;
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot((Which >= 0 ? FString::Printf(TEXT("L%d_"), Which) : FString()) + N, true, false); };
	if (Body < 0)
	{
		Body = MoonBody(0, 0);
		FParse::Value(FCommandLine::Get(), TEXT("EyeLuna="), Body);
		if (Body != MoonBody(0, 0)) { Which = Body; }
		// le lune dell'elenco sono quelle dei pianeti
		int32 Sum = 0;
		for (int32 j = 0; j < SystemCount; ++j) { Sum += Planet(j).Moons; if (Planet(j).Moons != MoonsOf[j]) { UE_LOG(LogTemp, Error, TEXT("EyeLuneTest: %s ha %d lune, l'elenco dice %d"), *Planet(j).Name, Planet(j).Moons, MoonsOf[j]); } }
		UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: %d lune (elenco %d), prova con %s, gravita' %.0f"), Sum, MoonCount, *Planet(Body).Name, GravityOf(Body));
	}
	const int32 Pa = MoonParent(Body);
	const FPlace Base = FGenerator::MoonBaseOf(Body);
	const FVector C = AEyeTerraPlaces::PlaceLocation(Base);
	const FEyeNetConquest* S = State(Ctx);
	static FVector Rim;
	static float Peak = 0.f, Z0 = 0.f;
	// la citta' da colpire: la prima che non e' una capitale
	static int32 City = -1;
	if (City < 0) { for (int32 c : L->PlanetCities[Pa]) { if (L->Cities[c].City.Capital > 2) { City = c; break; } } }
	auto Next = [](float At) { T = At; ++Step; };
	switch (Step)
	{
	case 0: if (T > 6.f) { FVector To = C + FVector(-9000.f, -5000.f, 0.f); To.Z = W->GetGen().SampleNow(FMath::FloorToInt(To.X / VoxelSize), FMath::FloorToInt(To.Y / VoxelSize)).Height * VoxelSize + 150.f; Me->Teleport(To); Me->SetView(20.f, 12.f); Next(0.f); } break;
	case 1: if (T > 14.f) { Shot(TEXT("Luna_1_suolo.png")); Z0 = Me->GetActorLocation().Z; Peak = 0.f; Me->DebugJump(); Next(0.f); } break;
	case 2: Peak = FMath::Max(Peak, (float)Me->GetActorLocation().Z - Z0); if (T > 5.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: salto alto %.0f cm"), Peak); Me->Teleport(C + FVector(-2300.f, 0.f, 30.f)); Me->SetView(0.f, 14.f); Next(0.f); } break;
	case 3: if (T > 7.f) { Shot(TEXT("Luna_2_base.png")); Next(0.f); } break;
	case 4:
		if (T > 1.f)
		{
			int32 N = 0;
			for (TActorIterator<AEyeTerraEnemy> It(Ctx->GetWorld()); It; ++It) { if (!It->IsDead() && It->PlaceId == Base.Id) { ++N; It->TakeDamage(1.0e6f, FDamageEvent(), nullptr, nullptr); } }
			UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: guarnigione %d, padrone %d, io %d"), N, OwnerOf(Ctx, Body), Me->GetFaction());
			Me->Teleport(C + FVector(-250.f, 0.f, 30.f));
			Next(0.f);
		}
		break;
	case 5:
		if (OwnerOf(Ctx, Body) == Me->GetFaction() && T > 2.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: conquistata in %.0f s; armate dalle lune %d, risorse %d, bonus %d"), T, ArmiesOf(Ctx, Me->GetFaction()), GoodsOf(Ctx, Me->GetFaction()), PerksOf(Ctx, Me->GetFaction())); Next(0.f); }
		else if (T > 40.f) { UE_LOG(LogTemp, Error, TEXT("EyeLuneTest: NON conquistata")); Next(0.f); }
		break;
	case 6:
	{
		// ai comandi, col mirino sulla citta'
		const EyeConquest::FCityInfo& CI = L->Cities[City];
		GView.bDriving = true; GView.Body = Body; GView.Planet = Pa;
		GView.Aim = FVector2D(CI.City.Center.X - Pa * PlanetSpacing, CI.City.Center.Y);
		bool bPush = false;
		const FCity& Cap = L->Cities[L->PlanetCities[Pa][0]].City;
		const FIntPoint Off = Allowed(Ctx, Pa, FIntPoint(Cap.Center.X - Pa * PlanetSpacing, Cap.Center.Y), &bPush);
		UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: sulla capitale lo scudo %s (a %.0f voxel dal centro)"), bPush ? TEXT("devia") : TEXT("NON DEVIA"), FVector2D(Off.X - (Cap.Center.X - Pa * PlanetSpacing), Off.Y - Cap.Center.Y).Size());
		Next(0.f);
		break;
	}
	case 7: if (T > 4.f) { Shot(TEXT("Luna_3_comandi.png")); Next(0.f); } break;
	case 8: if (T > 1.f) { War->SendMoon(Me, Body, FIntPoint(FMath::RoundToInt(GView.Aim.X), FMath::RoundToInt(GView.Aim.Y))); Next(0.f); } break;
	case 9: if (T > 24.f) { Shot(TEXT("Luna_4_caduta.png")); Next(0.f); } break;
	case 10:
		// giu' sul pianeta, ai bordi, a guardarla arrivare
		if (T > 1.f)
		{
			GView.bDriving = false; Me->SetSeatCam(false);
			FFall F; GetFall(Ctx, F);
			Rim = F.At + FVector(-ImpactRadius * VoxelSize * 1.25f, 0.f, 0.f);
			Rim.Z = W->GetGen().SampleNow(FMath::FloorToInt(Rim.X / VoxelSize), FMath::FloorToInt(Rim.Y / VoxelSize)).Height * VoxelSize + 3500.f;
			Me->Teleport(Rim); Me->SetView(0.f, 25.f);
			Me->DebugCamera(true, Rim + FVector(0.f, 0.f, 6000.f), FRotator(34.f, 0.f, 0.f));
			Next(0.f);
		}
		break;
	case 11: if (S->Fall.Body == Body && S->Clock - S->Fall.Start > FallSeconds() - 5.f) { Shot(TEXT("Luna_5_dal_pianeta.png")); Next(0.f); } else if (T > 40.f) { Next(0.f); } break;
	case 12:
		if (S->Impacts.Num() > 0)
		{
			int32 Ruin = 0, Free = 0;
			const EyeConquest::FCityInfo& CI = L->Cities[City];
			for (int32 p = CI.FirstPoint; p < CI.FirstPoint + CI.NumPoints; ++p) { Ruin += S->Barracks[p] == 0 ? 1 : 0; Free += S->Owners[p] == 3 ? 1 : 0; }
			UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: SCHIANTO su %s: caserme distrutte %d su %d, libere %d, luna sparita %d, vita %.0f"), *CI.Name, Ruin, CI.NumPoints, Free, IsMoonGone(Body) ? 1 : 0, Me->GetHealth());
			Me->Teleport(Rim); Next(0.f);
		}
		else if (T > 30.f) { UE_LOG(LogTemp, Error, TEXT("EyeLuneTest: nessuno schianto")); Next(0.f); }
		break;
	case 13: Me->DebugCamera(true, Rim + FVector(0.f, 0.f, 6000.f), FRotator(0.f, 0.f, 0.f)); if (T > 1.5f) { Shot(TEXT("Luna_6_botto.png")); Next(0.f); } break;
	case 14: if (T > 22.f) { Me->DebugCamera(true, Rim + FVector(0.f, 0.f, 2500.f), FRotator(-14.f, 0.f, 0.f)); Next(0.f); } break;
	case 15: if (T > 2.f) { Shot(TEXT("Luna_7_cratere.png")); Next(0.f); } break;
	case 16: if (T > 3.f) { UE_LOG(LogTemp, Display, TEXT("EyeLuneTest: FINE")); FPlatformMisc::RequestExit(false); Next(0.f); } break;
	default: break;
	}
}
