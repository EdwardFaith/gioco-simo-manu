// EYE IN THE SKY - (Claude di Manu) I CANNONI DEGLI INCROCIATORI CHE TI COLPISCONO DAVVERO (stessa classe di EyeSkyWar.cpp).
//
// Prima le bordate andavano solo sull'incrociatore rivale e le torrette vedevano solo la navetta: con la nave-casa si girava
// attorno a un incrociatore nemico senza un graffio. Adesso ogni incrociatore nemico entro 1,6 km tira alla nave che guidi una
// BORDATA PESANTE: quattro granate che volano (si vedono arrivare) verso il punto dove SARAI se non cambi rotta. Vai dritto: ti
// prendono. Viri, freni o cambi quota: scoppiano a vuoto. Ogni computer lo fa per la nave di chi gioca li', come la contraerea.
#include "Terra/EyeSkyWar.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeSkyCraft.h"
#include "Terra/EyeStory.h"
#include "Terra/EyeSolid.h"
#include "Engine/StaticMesh.h"
#include "UnrealClient.h"
#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "Terra/EyeTerraEnemy.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeTerraBase.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeWingShip.h"
#include "Space/EyeSpacePirates.h"
#include "Net/EyeNet.h"
#include "Terra/EyeVoxelWorld.h"
#include "Components/StaticMeshComponent.h"

namespace
{
	constexpr float SalvoRange = 160000.f, SalvoSpeed = 26000.f, SalvoBurst = 1500.f;
	constexpr float HurtWing = 17.f, HurtHome = 20.f;
}

/** La nave che guida (o su cui viaggia) chi gioca qui. */
bool AEyeSkyWar::LocalShip(FVector& OutAt, AEyeWingShip*& OutWing, AEyeTerraBase*& OutHome) const
{
	OutWing = nullptr;
	OutHome = nullptr;
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!Me || Me->IsDead()) { return false; }
	OutWing = AEyeWingShip::PilotedBy(Me);
	if (OutWing) { OutAt = OutWing->GetPos(); return true; }
	AEyeTerraBase* HB = AEyeTerraBase::Get(this);
	FVector Off;
	if (!HB || !HB->IsFlying() || (HB->GetPilot() != Me && !HB->IsAboard(Me->GetActorLocation(), Off))) { return false; }
	OutHome = HB;
	OutAt = HB->GetShipCenter();
	return true;
}

void AEyeSkyWar::UpdateSalvos(float Dt)
{
	if (Dt <= 0.f) { return; }
	AEyeWingShip* Wing = nullptr;
	AEyeTerraBase* Home = nullptr;
	FVector At = FVector::ZeroVector;
	const bool bShip = LocalShip(At, Wing, Home);
	AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	UEyeSfx* S = UEyeSfx::Get(this);
	// la velocita' vera, misurata dallo spostamento (un salto o un cambio di nave non e' velocita')
	const void* Who = Wing ? (const void*)Wing : (const void*)Home;
	const FVector Now = (At - PreyAt) / Dt;
	if (!bShip || Who != PreyWho || Now.Size() > 90000.f) { PreyVel = FVector::ZeroVector; PreyJink = 0.f; }
	else
	{
		PreyJink = FMath::Max(PreyJink * FMath::Exp(-1.2f * Dt), float((Now - PreyVel).Size()));
		PreyVel = FMath::Lerp(PreyVel, Now, FMath::Clamp(Dt * 5.f, 0.f, 1.f));
	}
	PreyAt = At;
	PreyWho = Who;

	// gli scoppi
	for (int32 k = Salvos.Num() - 1; k >= 0; --k)
	{
		FSalvo& Sh = Salvos[k];
		Sh.T -= Dt;
		if (Sh.T > 0.f) { continue; }
		const FVector P = Sh.At;
		Salvos.RemoveAtSwap(k);
		if (FX)
		{
			FX->Fireball(P, 650.f);
			FX->Flash(P, FLinearColor(1.f, 0.6f, 0.25f), 30.f, 9000.f, 0.2f);
			FX->Smoke(P, 2, 900.f, FLinearColor(0.04f, 0.035f, 0.03f), 7.f, 40.f);
		}
		if (S) { S->Play(TEXT("explosion_near"), P, 1.f, FMath::FRandRange(0.7f, 0.9f), 40000.f); }
		if (!bShip) { continue; }
		const float D = FVector::Dist(P, At);
		if (D > SalvoBurst) { continue; }
		const float K = FMath::GetMappedRangeValueClamped(FVector2f(500.f, SalvoBurst), FVector2f(1.f, 0.35f), D);
		const FVector Skin = At + (P - At).GetClampedToMaxSize(500.f);
		++SalvoHits;
		if (Wing) { Wing->ApplyHit(HurtWing * K, Skin); }
		else if (Home) { Home->DamageShip(HurtHome * K, Skin); }
		AEyeSurvivor::Shake(this, At, 0.7f * K, 9000.f);
	}

	// chi spara
	if (SalvoWait.Num() != Capitals.Num()) { SalvoWait.Init(3.f, Capitals.Num()); }
	if (!bShip || !Me || Me->bScripted) { return; }
	if (EyeStory::Music() == EyeStory::EMusic::Fly) { return; }   // la fuga del primo capitolo: ti cercano ancora sotto terra
	for (int32 i = 0; i < Capitals.Num(); ++i)
	{
		const FEyeCapital& C = Capitals[i];
		SalvoWait[i] -= Dt;
		if (SalvoWait[i] > 0.f || !C.Root || C.bSinking || C.Side == Me->GetFaction() || C.Guns.Num() == 0) { continue; }
		if (CommandCap == i || (RemoteCmd.IsValidIndex(i) && RemoteCmd[i] >= 0)) { continue; }
		const FTransform Hull = C.Root->GetComponentTransform();
		if (FVector::Dist(Hull.GetLocation(), At) > SalvoRange) { continue; }
		if (Wing && (Wing->IsDeckBusy() || Wing->GetDeckCap() >= 0)) { continue; }   // sulla pista: ci pensa la guarnigione
		if (Home && Home->GetPadPhase() != 0) { continue; }
		SalvoWait[i] = FMath::FRandRange(4.5f, 6.5f);
		// le bocche piu' vicine a te
		TArray<FVector> Mouths;
		for (const FVector& G : C.Guns) { Mouths.Add(Hull.TransformPosition(G)); }
		Mouths.Sort([&At](const FVector& A, const FVector& B) { return FVector::DistSquared(A, At) < FVector::DistSquared(B, At); });
		const FLinearColor Col = C.Side == 0 ? FLinearColor(1.f, 0.28f, 0.05f) : (C.Side == 1 ? FLinearColor(1.f, 0.72f, 0.2f) : FLinearColor(0.2f, 1.f, 0.12f));
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector From = Mouths[k % FMath::Min(3, Mouths.Num())];
			FVector To = At;
			float T = 0.f;
			for (int32 it = 0; it < 3; ++it) { T = FVector::Dist(From, To) / SalvoSpeed; To = At + PreyVel * T; }
			To += FMath::VRand() * FMath::FRandRange(0.f, 650.f);
			T = FVector::Dist(From, To) / SalvoSpeed;
			Salvos.Add({ To, T });
			if (FX)
			{
				FX->Shell(From, To, Col, SalvoSpeed, 260.f);
				FX->Flash(From, Col, 40.f, 9000.f, 0.2f);
				FX->Smoke(From, 2, 900.f, FLinearColor(0.12f, 0.1f, 0.09f), 5.f, 120.f);
			}
		}
		++SalvosFired;
		if (S) { S->PlayFar(TEXT("naval_gun"), Mouths[0], 1.f, 0.6f, 300000.f); }
		if (Time - SalvoSaid > 6.f)
		{
			SalvoSaid = Time;
			Me->ShowMessage(FString::Printf(TEXT("BORDATA DA %s! VIRA!"), CapitalName(C.Side)), 1.8f, true);
		}
	}
}

// ---------------------------------------------------------------------------
// GLI ANGELI CADUTI (Manu: "quando cadono devono lasciare il buco e non sparire"): i caccia dei Fedeli. Quello che cade torna in
// battaglia da un hangar dopo qualche secondo, quindi a terra resta una COPIA dei suoi pezzi (quelli che aveva ancora), piantata nel cratere.
// ---------------------------------------------------------------------------
/** Suolo da non bucare: la base di casa (gia' zona sicura per i nemici) e dove sta posata la nave di qualcuno. bShip: proprio addosso a una nave. */
bool EyeSkyCalmGround(const UObject* Ctx, const FVector& P, bool& bShip)
{
	bShip = false;
	TArray<AEyeTerraBase*> Ships;
	AEyeTerraBase::All(Ctx, Ships);
	for (const AEyeTerraBase* B : Ships) { bShip |= B && !B->IsFlying() && FVector::Dist2D(B->GetShipCenter(), P) < 5000.f; }
	const AEyeTerraDirector* Dir = AEyeTerraDirector::Get(Ctx);
	return bShip || (Dir && Dir->IsSafeZone(P, 1200.f));
}

void AEyeSkyWar::LayWreck(FEyeFighter& F)
{
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	if (!F.Root || F.Craft.Parts.Num() == 0 || (Me && FVector::Dist2D(Me->GetActorLocation(), F.Pos) > 200000.f)) { return; }
	// il caccia caduto diventa il relitto, coi suoi cubi e i suoi buchi; al suo posto ne parte un altro
	FSkyWreck W;
	W.Src = int32(&F - Fighters.GetData());
	W.Side = F.Side;
	W.Root = F.Root;
	W.Craft = MoveTemp(F.Craft);
	W.At = F.Pos;
	W.Root->SetWorldLocationAndRotation(F.Pos, FRotator(FMath::FRandRange(-16.f, -9.f), F.Dir.Rotation().Yaw, FMath::FRandRange(5.f, 13.f) * (F.Side == 2 ? -1.f : 1.f)));
	W.Root->SetVisibility(true, true);
	EyeSkyCraft::HideBlocks(EyeBlocks::MeshOf(W.Root));
	for (EyeRobot::FPart& P : W.Craft.Parts)
	{
		P.Anim = EyeRobot::EAnim::None;   // morto: niente ali che battono
		if (!P.C) { continue; }
		if (P.bGone && !P.bFalling) { P.C->SetVisibility(false); }
		P.C->SetCastShadow(true);
	}
	if (const UStaticMeshComponent* Body = W.Craft.Parts[0].C; Body && Body->GetStaticMesh())
	{
		W.Size = FMath::Clamp(float(Body->GetStaticMesh()->GetBounds().SphereRadius * Body->GetComponentScale().GetAbsMax()), 400.f, 1200.f);
	}
	Wrecks.Add(MoveTemp(W));
	const double T0 = FPlatformTime::Seconds();
	NewCraft(F, Wrecks.Last().Src);
	UE_LOG(LogTemp, Display, TEXT("EyeRelitti: caduto un caccia %d (ne restano %d a terra), quello nuovo in %.1f ms"), F.Side, Wrecks.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

void AEyeSkyWar::DropWreck(int32 i)
{
	FSkyWreck& W = Wrecks[i];
	if (W.Root)
	{
		// torna nuovo, pronto a volare
		if (UEyeBlockMesh* M = EyeBlocks::MeshOf(W.Root)) { M->Restore(); }
		EyeSkyCraft::Fix(W.Craft);
		FSpare& Sp = Spares.AddDefaulted_GetRef();
		Sp.Side = W.Side;
		Sp.Root = W.Root;
		// le animazioni che il relitto aveva spento: le ali battono, gli anelli girano (vedi EyeSkyCraft::Fighter)
		for (EyeRobot::FPart& P : W.Craft.Parts)
		{
			if (!P.C) { continue; }
			P.C->SetCastShadow(false);
			P.Anim = P.BornAnim;
		}
		Sp.Craft = MoveTemp(W.Craft);
		W.Root->SetVisibility(false, true);
	}
	Wrecks.RemoveAt(i);
}

void AEyeSkyWar::BlowWreck(FSkyWreck& W, bool bHost)
{
	if (W.Dead > 0.f || !W.Root) { return; }
	UE_LOG(LogTemp, Display, TEXT("EyeRelitti: un caccia a terra scoppia (%s)"), bHost ? TEXT("chi ospita") : TEXT("chi e' entrato"));
	W.Dead = 13.f;   // prima: l'esplosione qui sotto non deve ricolpirlo
	const FVector C = W.At;
	if (UEyeBlockMesh* M = EyeBlocks::MeshOf(W.Root)) { M->Blast(C, 1500.f, true); }
	EyeRobot::BreakAll(W.Craft, true);
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(C, 1500.f);
		FX->Smoke(C, 8, 1500.f, FLinearColor(0.05f, 0.045f, 0.04f), 10.f, 220.f);
	}
	AEyeVoxelWorld* World = AEyeVoxelWorld::Get(this);
	bool bShip = false;
	if (World && bHost && World->IsGeneratedAt(C) && !EyeSkyCalmGround(this, C, bShip)) { World->Detonate(C, 480.f, 160.f, nullptr); }
	else if (World) { World->DetonateFX(C, 480.f); }
}

bool AEyeSkyWar::CraftNear(const FVector& A, const FVector& B, float R) const
{
	auto Close = [&](const USceneComponent* Root, float Far) { return Root && FMath::PointDistToSegment(Root->GetComponentLocation(), A, B) < Far + R; };
	for (const FSkyWreck& W : Wrecks) { if (W.Dead <= 0.f && Close(W.Root, 2800.f)) { return true; } }
	for (const FEyeFighter& F : Fighters) { if (F.Respawn <= 0.f && Close(F.Root, 2800.f)) { return true; } }
	for (const FEyeLander& L : Landers) { if (L.State != 0 && Close(L.Root, 9000.f)) { return true; } }
	return false;
}

void AEyeSkyWar::UpdateWrecks(float Dt)
{
	if (Wrecks.Num() == 0) { return; }
	AEyeVoxelWorld* World = AEyeVoxelWorld::Get(this);
	AEyeTerraFX* FX = AEyeTerraFX::Get(this);
	const AEyeSurvivor* Me = EyeNet::LocalSurvivor(this);
	const bool bClient = EyeNet::IsClient(this);
	for (int32 i = Wrecks.Num() - 1; i >= 0; --i)
	{
		FSkyWreck& W = Wrecks[i];
		W.T += Dt;
		bool bFall = false;
		for (const EyeRobot::FPart& P : W.Craft.Parts) { bFall |= P.bFalling || P.Flash > 0.f; }
		if (bFall) { EyeRobot::Tick(W.Craft, Dt, this); }
		if (W.Dead > 0.f && (W.Dead -= Dt) <= 0.f) { DropWreck(i); continue; }
		// se ne tengono dodici, dieci minuti, e solo dalle tue parti
		if (Wrecks.Num() - i > 12 || W.T > 600.f || (Me && FVector::Dist2D(Me->GetActorLocation(), W.At) > 250000.f)) { DropWreck(i); continue; }
		if (W.Dead > 0.f) { continue; }
		if (FX && W.T < 45.f && FMath::FRand() < Dt * 2.f) { FX->Smoke(W.At + FMath::VRand() * W.Size * 0.4f, 1, W.Size * 0.45f, FLinearColor(0.06f, 0.055f, 0.05f), 7.f, 160.f); }
		// i blocchi sotto e dentro le ali cedono, un po' per volta
		if (World && !bClient)
		{
			for (int32 k = 0; k < 8 && W.Crush.Num(); ++k)
			{
				const FVector P = W.Crush.Pop(EAllowShrinking::No);
				if (World->IsSolid(AEyeVoxelWorld::ToVoxel(P))) { World->Carve(P, 115.f, false, 2); }
			}
		}
		// il cratere, appena li' il mondo c'e' (subito se sei vicino, quando ci arrivi se e' caduto lontano); chi e' in rete lo riceve da chi ospita
		if (W.bDug || !World || World->IsSuspended() || !World->IsGeneratedAt(W.At) || (bClient && W.T < 1.5f)) { continue; }
		W.bDug = true;
		// a casa e sulle navi posate niente crateri: addosso a una nave il relitto scoppia, altrove resta appoggiato
		bool bShip = false;
		const bool bCalm = EyeSkyCalmGround(this, W.At, bShip);
		if (bCalm) { UE_LOG(LogTemp, Display, TEXT("EyeAngeli: caduto a casa a %s, nessun buco%s"), *W.At.ToCompactString(), bShip ? TEXT(" (sulla nave: scoppia)") : TEXT("")); }
		if (bShip || EyeStory::Guarded(W.At, 99999.f)) { BlowWreck(W, false); continue; }   // (Claude di Manu) e non resta sdraiato sul percorso della campagna
		FVector Ground = W.At;
		Ground.Z = World->GroundZ(W.At);
		const float R = W.Size * 0.6f;
		if (!bClient && !bCalm) { World->Carve(Ground + FVector(0.f, 0.f, R * 0.4f), R, true, 60); }
		FIntVector V;
		FVector Hit, N;
		float D = 0.f;
		FVector Floor = Ground;
		if (World->Raycast(Ground + FVector(0.f, 0.f, 50.f), FVector(0.f, 0.f, -1.f), R * 1.5f, V, Hit, N, D)) { Floor = Hit; }
		const FVector Move = Floor + FVector(0.f, 0.f, W.Size * 0.42f) - W.At;
		W.Root->AddWorldOffset(Move);
		W.At += Move;
		// dove lo scafo e le ali toccano il mondo, il mondo si rompe: niente ali infilate nei palazzi
		if (const UEyeBlockMesh* M = bClient || bCalm ? nullptr : EyeBlocks::MeshOf(W.Root))
		{
			TSet<FIntVector> Seen;
			const FTransform T = M->GetComponentTransform();
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
			{
				const FVector P = T.TransformPositionNoScale((FVector(It.Key) + 0.5f) * M->Res);
				bool bHad = false;
				Seen.Add(FIntVector(FMath::FloorToInt(P.X / 100.f), FMath::FloorToInt(P.Y / 100.f), FMath::FloorToInt(P.Z / 100.f)), &bHad);
				if (!bHad && World->IsSolid(AEyeVoxelWorld::ToVoxel(P))) { W.Crush.Add(P); }
			}
			W.Crush.Sort([](const FVector& A, const FVector& B) { return A.Z < B.Z; });   // si toglie dal fondo della lista: prima i piu' alti
		}
		UE_LOG(LogTemp, Display, TEXT("EyeAngeli: un caccia e' a terra (%d pezzi, grande %.0f cm, buco di %.0f cm, schiaccia %d punti)"), W.Craft.Parts.Num(), W.Size, Ground.Z - Floor.Z, W.Crush.Num());
	}
}

bool AEyeSkyWar::DebugDropAngel(const FVector& At)
{
	for (FEyeFighter& F : Fighters)
	{
		if (F.Side != 1 || F.bFalling || F.Respawn > 0.f || !F.Root) { continue; }
		F.Pos = At;
		F.bFalling = true;
		F.FallVel = FVector(500.f, 200.f, -2200.f);
		return true;
	}
	return false;
}

// -------------------------------------------------------------------------------------------------------------------
// PROVA -EyeRelittoTest (circa 45 s): tre caccia, uno per fazione, cadono vicino a te (con -EyeRelittoCitta sui palazzi):
// dentro lo scafo non deve restare un solo blocco, ci si deve sbattere contro, i colpi lo bucano e alla fine scoppia.
// -------------------------------------------------------------------------------------------------------------------
void AEyeSkyWar::WreckTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static FVector O;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!Me || !W || !W->IsGeneratedAt(Me->GetActorLocation())) { return; }
	// -EyeInDue: si comincia quando e' entrato anche il secondo giocatore, e da un po'
	static const bool bTwo = FParse::Param(FCommandLine::Get(), TEXT("EyeInDue"));
	static float Wait = 0.f;
	if (bTwo && (Wait += GetWorld()->GetNumPlayerControllers() > 1 ? Dt : 0.f) < 60.f) { return; }
	const float Was = T;
	T += Dt;
	auto At = [&](float S) { return Was < S && T >= S; };
	auto Shot = [](const TCHAR* N) { FScreenshotRequest::RequestScreenshot(N, true, false); };
	if (At(6.f))
	{
		O = Me->GetActorLocation();
		const FVector Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector(), Rt = FRotator(0.f, Me->GetView().Yaw + 90.f, 0.f).Vector();
		for (int32 s = 0; s < 3; ++s)
		{
			FVector P = O + Fw * 6500.f + Rt * ((s - 1) * 5200.f);
			for (FEyeFighter& F : Fighters)
			{
				if (F.Side != s || F.bFalling || F.Respawn > 0.f) { continue; }
				P.Z = W->GroundZ(P) + 5000.f;
				F.Pos = P;
				F.bFalling = true;
				F.FallVel = FVector(300.f, 100.f, -2000.f);
				break;
			}
		}
	}
	if (T > 6.f) { Me->SetView((O + FRotator(0.f, Me->GetView().Yaw, 0.f).Vector() * 100.f - O).Rotation().Yaw, -2.f); }
	auto Inside = [&](const FSkyWreck& Wr)
	{
		const UEyeBlockMesh* M = EyeBlocks::MeshOf(Wr.Root);
		int32 N = 0;
		if (M) { for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells) { N += W->IsSolid(AEyeVoxelWorld::ToVoxel(M->GetComponentTransform().TransformPositionNoScale((FVector(It.Key) + 0.5f) * M->Res))) ? 1 : 0; } }
		return N;
	};
	if (At(11.f)) { Shot(TEXT("Relitto_1")); }
	if (At(22.f))
	{
		Shot(TEXT("Relitto_2"));
		UE_LOG(LogTemp, Display, TEXT("EyeRelitto: %s a terra %d su 3"), Wrecks.Num() >= 3 ? TEXT("OK") : TEXT("NO"), Wrecks.Num());
		for (const FSkyWreck& Wr : Wrecks)
		{
			const UEyeBlockMesh* M = EyeBlocks::MeshOf(Wr.Root);
			if (!M) { continue; }
			const int32 In = Inside(Wr);
			int32 Ok = 0, N = 0, Ray = 0;
			for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : M->Cells)
			{
				if (N++ % 37) { continue; }
				FVector C = M->GetComponentTransform().TransformPositionNoScale((FVector(It.Key) + 0.5f) * M->Res);
				Ok += EyeSolid::PushOut(Me, C, 40.f) ? 1 : 0;
				FVector H;
				Ray += RayHit(C + FVector(0.f, 0.f, 4000.f), FVector(0.f, 0.f, -1.f), 5000.f, H) ? 1 : 0;
			}
			const int32 Tried = (N + 36) / 37;
			UE_LOG(LogTemp, Display, TEXT("EyeRelitto: %s caccia %d: blocchi del mondo dentro %d (su %d cubi), solido %d/%d, colpibile %d/%d"), In * 100 <= N && Ok * 20 >= Tried * 19 && Ray * 20 >= Tried * 19 ? TEXT("OK") : TEXT("NO"), Wr.Side, In, N, Ok, Tried, Ray, Tried);
		}
	}
	if (At(23.f))
	{
		for (int32 i = 0; i < Wrecks.Num(); ++i)
		{
			UEyeBlockMesh* M = EyeBlocks::MeshOf(Wrecks[i].Root);
			const int32 A = M ? M->NumCells() : 0;
			FVector H;
			int32 Hits = 0;
			for (int32 k = 0; k < 12; ++k) { if (RayHit(Wrecks[i].At + FVector(k * 60.f - 360.f, 0.f, 4000.f), FVector(0.f, 0.f, -1.f), 6000.f, H)) { TakeShot(H, false, 110.f); ++Hits; } }
			UE_LOG(LogTemp, Display, TEXT("EyeRelitto: %s fucilate a segno %d, cubi %d -> %d, vita %.1f"), M && M->NumCells() < A ? TEXT("OK") : TEXT("NO"), Hits, A, M ? M->NumCells() : 0, Wrecks[i].HP);
		}
	}
	if (At(25.f)) { Shot(TEXT("Relitto_3_colpi")); }
	if (At(26.f) && Wrecks.Num())
	{
		int32 k = 0;
		FVector H;
		while (k < 12 && Wrecks[0].Dead <= 0.f && RayHit(Wrecks[0].At + FVector(0.f, 0.f, 4000.f), FVector(0.f, 0.f, -1.f), 6000.f, H)) { TakeShot(H, true, 700.f); ++k; }
		UE_LOG(LogTemp, Display, TEXT("EyeRelitto: %s scoppiato dopo %d razzi"), Wrecks[0].Dead > 0.f ? TEXT("OK") : TEXT("NO"), k);
	}
	if (At(26.5f)) { Shot(TEXT("Relitto_4_scoppio")); }
	if (At(42.f)) { UE_LOG(LogTemp, Display, TEXT("EyeRelitto: %s il primo e' sparito, pronti a tornare %d"), Spares.Num() > 0 ? TEXT("OK") : TEXT("NO"), Spares.Num()); UE_LOG(LogTemp, Display, TEXT("EyeRelitto: FINE")); FPlatformMisc::RequestExit(false); }
}

// PROVA -EyeSbarcoTest (circa 45 s): una nave da sbarco arriva, i soldati saltano dalla stiva e cadono a terra, riparte (foto Sbarco_1..5)
void AEyeSkyWar::DropTest(float Dt, AEyeSurvivor* Me)
{
	static float T = 0.f;
	static FVector G;
	static TWeakObjectPtr<ACameraActor> Cam;
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W || !Landers.Num() || !W->IsGeneratedAt(Me->GetActorLocation())) { return; }
	const float Was = T;
	T += Dt;
	FEyeLander& L = Landers[0];
	auto At = [&](float S) { return Was < S && T >= S; };
	if (At(6.f))
	{
		G = Me->GetActorLocation() + FVector(7000.f, 0.f, 0.f);
		G.Z = W->GroundZ(G);
		ForceLander(G, L.Side);
		L.State = 1; L.T = 16.f; L.Yaw = -34.f; L.Dropped = 0; L.DropTimer = 1.f;
		Me->bGodMode = true;
		Cam = GetWorld()->SpawnActor<ACameraActor>();
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController())) { PC->SetViewTarget(Cam.Get()); if (PC->MyHUD) { PC->MyHUD->bShowHUD = false; } }
	}
	if (T < 6.f || !Cam.IsValid()) { return; }
	const bool bNear = T > 16.f && T < 26.f;
	const FVector From = G + (bNear ? FVector(-2600.f, 1500.f, 900.f) : FVector(-9000.f, 6500.f, 3200.f));
	Cam->SetActorLocationAndRotation(From, ((bNear ? G + FVector(0.f, 0.f, 1100.f) : L.Pos) - From).Rotation());
	const TCHAR* N[] = { TEXT("Sbarco_1_frena"), TEXT("Sbarco_2_fermo"), TEXT("Sbarco_3_salto"), TEXT("Sbarco_4_terra"), TEXT("Sbarco_5_riparte") };
	const float When[] = { 9.f, 15.5f, 18.f, 22.f, 34.f };
	for (int32 i = 0; i < 5; ++i) { if (At(When[i])) { FScreenshotRequest::RequestScreenshot(N[i], false, false); } }
	if (At(27.f)) { L.T = 39.f; }
	static int32 Air = 0, Down = 0;
	if (T < 27.f)
	{
		int32 A = 0, D = 0;
		for (TActorIterator<AEyeTerraEnemy> It(GetWorld()); It; ++It)
		{
			const FVector P = It->GetActorLocation();
			if (FVector::Dist2D(P, G) > 1500.f) { continue; }
			(P.Z > W->GroundZ(P) + 500.f ? A : D)++;
		}
		Air = FMath::Max(Air, A); Down = FMath::Max(Down, D);
	}
	if (At(36.f)) { UE_LOG(LogTemp, Display, TEXT("EyeSbarcoTest: %s saltati %d, in aria insieme %d, vivi a terra %d, reattori a %.0f gradi"), Air > 0 && Down > 2 ? TEXT("OK") : TEXT("NO"), L.Dropped, Air, Down, L.Vector); FGenericPlatformMisc::RequestExit(false); }
}
