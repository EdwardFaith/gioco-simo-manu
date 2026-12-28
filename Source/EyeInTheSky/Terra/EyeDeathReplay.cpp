// EYE IN THE SKY - (Claude di Simo) il replay della tua morte: vedi EyeDeathReplay.h
#include "Terra/EyeDeathReplay.h"
#include "Terra/EyeBeast.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeImpact.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVehicle.h"
#include "Terra/EyeVoxelWorld.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

namespace
{
	struct FReplayMark { TWeakObjectPtr<AActor> A; FVector Pos; float Yaw, Pitch; };
	struct FReplayFrame { double At; FVector Pos; float Yaw, Pitch; TArray<FReplayMark> Near; };
	struct FReplayHit { double At; TWeakObjectPtr<AActor> By; FVector From; float Damage; uint8 Blow; };
	struct FReplayLog
	{
		TWeakObjectPtr<AEyeSurvivor> Me;
		TArray<FReplayFrame> Film;
		TArray<FReplayHit> Taken;
		float Wait = 0.f, Dead = 0.f;
		bool bDone = false;
		TWeakObjectPtr<AEyeDeathReplay> Show;
	};
	FReplayLog GFilm;
	constexpr float Tape = 3.4f;   // quanto si ricorda
	FReplayLog& Log(AEyeSurvivor* Me) { if (GFilm.Me.Get() != Me) { GFilm = FReplayLog(); GFilm.Me = Me; } return GFilm; }

	FString Title(const AActor* A)
	{
		if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(A)) { return FString::Printf(TEXT("%s, %s"), *EyeNet::NameOf(S), S->GetKind() > 0 ? FEyeAvatar::KindName(S->GetFaction(), S->GetKind()) : EyeFaction::Name(S->GetFaction())); }
		if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(A))
		{
			const int32 F = E->GetSoldierFaction();
			if (F >= 0 && E->GetClassKind() > 0) { return FString::Printf(TEXT("%s DEI %s"), FEyeAvatar::KindName(F, E->GetClassKind()), EyeFaction::Name(F)); }
			return F >= 0 ? FString::Printf(TEXT("UN SOLDATO DEI %s"), EyeFaction::Name(F)) : FString(TEXT("UNA CREATURA"));
		}
		if (Cast<AEyeVehicle>(A)) { return TEXT("UN MEZZO NEMICO"); }
		if (Cast<AEyeBeast>(A)) { return TEXT("LA BESTIA"); }
		return TEXT("IL FUOCO NEMICO");
	}
}

AEyeDeathReplay::AEyeDeathReplay()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;
	for (int32 k = 0; k < 2; ++k)
	{
		Stand[k] = CreateDefaultSubobject<USceneComponent>(k ? TEXT("Lui") : TEXT("Tu"));
		Stand[k]->SetupAttachment(Base);
		Stand[k]->SetUsingAbsoluteLocation(true);
		Stand[k]->SetUsingAbsoluteRotation(true);
	}
}

void AEyeDeathReplay::Hurt(AEyeSurvivor* Me, AActor* By, const FVector& From, float Damage)
{
	if (!Me || Me->IsRemoteCopy() || Damage < 1.f || By == Me) { return; }
	FReplayLog& L = Log(Me);
	const double Now = Me->GetWorld()->GetTimeSeconds();
	const FVector At = By ? By->GetActorLocation() + FVector(0.f, 0.f, 120.f) : From;
	L.Taken.Add({ Now, By, At, Damage, EyeImpact::Now().Hit });
	L.Taken.RemoveAll([Now](const FReplayHit& X) { return Now - X.At > Tape + 2.0; });
}

const AEyeDeathReplay* AEyeDeathReplay::Live(const UObject* Ctx)
{
	const AEyeDeathReplay* R = GFilm.Show.Get();
	return R && Ctx && R->GetWorld() == Ctx->GetWorld() && !R->bOver ? R : nullptr;
}

void AEyeDeathReplay::Watch(AEyeSurvivor* Me, float Dt)
{
	if (!Me || Me->IsRemoteCopy() || !Me->IsReady()) { return; }
	FReplayLog& L = Log(Me);
	const double Now = Me->GetWorld()->GetTimeSeconds();
	if (!Me->IsDead())
	{
		if (AEyeDeathReplay* R = L.Show.Get()) { R->Finish(); }
		// prova: -EyeReplayFoto, dopo 40 s il nemico piu' vicino ti colpisce ogni mezzo secondo finche' cadi
		static const bool bTry = FParse::Param(FCommandLine::Get(), TEXT("EyeReplayFoto"));
		if (bTry)
		{
			static float Age = 0.f, Next = 40.f;
			static int32 Falls = 0;
			Age += Dt;
			if (Age > Next && Falls < 1)
			{
				Next = Age + 0.5f;
				if (EyeFrontline::InOwnCamp(Me))   // nel proprio campo non ci si fa male: la prova si sposta fuori
				{
					FVector Out = Me->GetActorLocation() + FVector(5200.f, 5200.f, 0.f);
					if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(Me)) { Out.Z = Vw->GroundZ(Out) + 20.f; }
					Me->SetActorLocation(Out);
					Next = Age + 5.f;
					UE_LOG(LogTemp, Display, TEXT("EyeReplay: fuori dal campo"));
					return;
				}
				AEyeTerraEnemy* Foe = nullptr;
				float Best = FMath::Square(13000.f);
				for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It)
				{
					const float D = FVector::DistSquared(It->GetActorLocation(), Me->GetActorLocation());
					if (!It->IsDead() && It->IsHostileTo(Me) && It->GetClassKind() > 0 && D < Best) { Best = D; Foe = *It; }
				}
				if (Foe)
				{
					EyeImpact::FScope Sc(EyeImpact::Rifle, 1.f);
					Me->TakeDamage(80.f, FDamageEvent(), nullptr, Foe);
					if (Me->IsDead()) { ++Falls; }
				}
				else if (AEyeTerraDirector* Dr = AEyeTerraDirector::Get(Me))
				{
					const FVector Fw = FRotator(0.f, Me->GetView().Yaw, 0.f).Vector();
					FVector Spot = Me->GetActorLocation() + Fw * 1500.f;
					if (const AEyeVoxelWorld* Vw = AEyeVoxelWorld::Get(Me)) { Spot.Z = Vw->GroundNear(Spot, 600.f) + 4.f; }
					if (AEyeTerraEnemy* E = Dr->SpawnEnemy(EEyeEnemyKind::Bandit, Spot))
					{
						E->SetClassKind(1); E->MakeSoldier((Me->GetFaction() + 1) % 3, false); E->SetPost(Spot, (Fw * -1.f).Rotation().Yaw, false);
					}
					Next = Age + 4.f;
				}
			}
		}
		L.Dead = 0.f; L.bDone = false;
		if ((L.Wait -= Dt) > 0.f) { return; }
		L.Wait = 0.1f;
		FReplayFrame& F = L.Film.AddDefaulted_GetRef();
		F.At = Now; F.Pos = Me->GetActorLocation(); F.Yaw = Me->GetView().Yaw; F.Pitch = Me->GetView().Pitch;
		auto Add = [&F](AActor* A, float Pitch) { if (F.Near.Num() < 40) { F.Near.Add({ A, A->GetActorLocation(), float(A->GetActorRotation().Yaw), Pitch }); } };
		// chi puo' averti nel mirino: i nemici vicini e gli altri giocatori
		for (TActorIterator<AEyeSurvivor> It(Me->GetWorld()); It; ++It) { if (*It != Me && !It->IsDead() && FVector::DistSquared(It->GetActorLocation(), F.Pos) < FMath::Square(20000.f)) { Add(*It, It->GetAnyView().Pitch); } }
		for (TActorIterator<AEyeTerraEnemy> It(Me->GetWorld()); It; ++It) { if (!It->IsDead() && It->IsHostileTo(Me) && FVector::DistSquared(It->GetActorLocation(), F.Pos) < FMath::Square(14000.f)) { Add(*It, 0.f); } }
		while (L.Film.Num() && Now - L.Film[0].At > Tape) { L.Film.RemoveAt(0, EAllowShrinking::No); }
		return;
	}
	// morto: un secondo per cadere, poi il film
	L.Dead += Dt;
	if (L.bDone || L.Dead < 0.9f) { return; }
	L.bDone = true;
	APlayerController* PC = Cast<APlayerController>(Me->GetController());
	if (!PC || L.Taken.Num() == 0 || L.Film.Num() < 6) { return; }
	const FReplayHit Last = L.Taken.Last();
	if (L.Film.Last().At - Last.At > 1.5) { return; }   // caduto, annegato: nessuno da mostrare
	// un colpo senza un posto da cui viene (chi l'ha tirato non c'e' piu'): niente film
	if (FVector::DistSquared(Last.From, L.Film.Last().Pos) > FMath::Square(60000.0)) { return; }
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEyeDeathReplay* R = Me->GetWorld()->SpawnActor<AEyeDeathReplay>(AEyeDeathReplay::StaticClass(), FTransform(L.Film.Last().Pos), SP);
	if (!R) { return; }
	L.Show = R;
	R->Hero = Me;
	AActor* By = Last.By.Get();
	R->Slayer = By;
	// il film ci sta tutto prima di rinascere (con l'ospedale si torna in fretta)
	const double T0 = FMath::Max(L.Film[0].At, L.Film.Last().At - FMath::Max(1.5, EyeFrontline::RespawnTime(Me) - 1.9));
	R->Long = float(L.Film.Last().At - T0);
	for (const FReplayFrame& F : L.Film)
	{
		if (F.At < T0) { continue; }
		R->Path[0].Add({ float(F.At - T0), F.Pos, F.Yaw, F.Pitch });
		for (const FReplayMark& M : F.Near) { if (By && M.A.Get() == By) { R->Path[1].Add({ float(F.At - T0), M.Pos, M.Yaw, M.Pitch }); } }
	}
	float Sum = 0.f;
	for (const FReplayHit& X : L.Taken)
	{
		if (X.At < T0 || X.By.Get() != By) { continue; }
		R->Blows.Add({ float(X.At - T0), X.From });
		Sum += X.Damage; ++R->Hits;
	}
	R->Hurts = FMath::RoundToInt(Sum);
	R->Who = Title(By);
	R->How = Last.Blow != EyeImpact::None ? EyeImpact::Style(Last.Blow).Name : TEXT("");
	if (R->Path[1].Num() < 2) { R->Path[1].Reset(); R->Path[1].Add({ 0.f, Last.From - FVector(0.f, 0.f, 120.f), 0.f, 0.f }); }
	R->Meters = FMath::RoundToInt(FVector::Dist(R->Path[1].Last().Pos, R->Path[0].Last().Pos) / 100.f);
	// le due figure
	R->Body[0].Build(R, R->Stand[0], Me->GetFaction(), 0, EyeMarks::Pack(Me->GetKind(), 0), 0);
	int32 F = -1, K = 0;
	if (const AEyeSurvivor* S = Cast<AEyeSurvivor>(By)) { F = S->GetFaction(); K = S->GetKind(); }
	else if (const AEyeTerraEnemy* E = Cast<AEyeTerraEnemy>(By)) { F = E->GetSoldierFaction(); K = E->GetClassKind(); }
	R->bGhost = F >= 0;
	if (R->bGhost) { R->Body[1].Build(R, R->Stand[1], F, 0, EyeMarks::Pack(FMath::Max(1, K), 0), 0); }
	R->Cam = Me->GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(R->Path[1][0].Pos), SP);
	if (R->Cam) { R->Cam->GetCameraComponent()->bConstrainAspectRatio = false; R->Cam->GetCameraComponent()->SetFieldOfView(70.f); PC->SetViewTarget(R->Cam); }
	// quelli veri, solo per i tuoi occhi, spariscono finche' dura
	PC->HiddenActors.AddUnique(Me);
	if (By && R->bGhost) { PC->HiddenActors.AddUnique(By); }
	if (UEyeSfx* Sx = UEyeSfx::Get(Me)) { Sx->Play2D(TEXT("weapon_switch"), 0.6f, 0.5f); }
	UE_LOG(LogTemp, Display, TEXT("EyeReplay: %s, %d m, %d colpi, %d danni, film di %.1f s"), *R->Who, R->Meters, R->Hits, R->Hurts, R->Long);
}

void AEyeDeathReplay::Tick(float Dt)
{
	Super::Tick(Dt);
	AEyeSurvivor* P = Hero.Get();
	APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr;
	if (!PC || !P->IsDead()) { Finish(); return; }
	if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) { bOver = true; }
	T += FMath::Min(Dt, 0.05f);
	if (bOver || T > Long + 0.9f) { Finish(); return; }   // l'ultimo colpo resta fermo un attimo
	const float Tm = FMath::Min(T, Long);
	auto Where = [Tm](const TArray<FSnap>& A, FSnap& Out, FVector& Vel)
	{
		Vel = FVector::ZeroVector;
		Out = A.Last();
		for (int32 i = 0; i + 1 < A.Num(); ++i)
		{
			if (Tm > A[i + 1].At) { continue; }
			const float Gap = FMath::Max(0.001f, A[i + 1].At - A[i].At), K = FMath::Clamp((Tm - A[i].At) / Gap, 0.f, 1.f);
			Out.Pos = FMath::Lerp(A[i].Pos, A[i + 1].Pos, K);
			Out.Yaw = A[i].Yaw + FRotator::NormalizeAxis(A[i + 1].Yaw - A[i].Yaw) * K;
			Out.Pitch = FMath::Lerp(A[i].Pitch, A[i + 1].Pitch, K);
			Vel = (A[i + 1].Pos - A[i].Pos) / Gap;
			return;
		}
	};
	FSnap At[2];
	FVector Vel[2];
	for (int32 k = 0; k < 2; ++k) { Where(Path[k], At[k], Vel[k]); }
	bool bFell = T >= Long;
	for (int32 k = 0; k < 2; ++k)
	{
		if (!Body[k].IsBuilt()) { continue; }
		if (k == 1 && Slayer.IsValid() && Slayer->IsA<AEyeTerraEnemy>()) { At[1].Yaw = (At[0].Pos - At[1].Pos).Rotation().Yaw; At[1].Pitch = FMath::Clamp(float((At[0].Pos - At[1].Pos).Rotation().Pitch), -50.f, 50.f); }
		const FQuat Q = FRotator(0.f, At[k].Yaw, 0.f).Quaternion();
		Stand[k]->SetWorldLocationAndRotation(At[k].Pos, k == 0 && bFell ? Q * FRotator(FMath::Min(80.f, (T - Long) * 260.f), 0.f, 0.f).Quaternion() : Q);
		FEyeAvatarIn In;
		In.Gun = 0;
		In.Pitch = At[k].Pitch;
		In.Speed = float(Vel[k].Size2D());
		In.LocalVelocity = Q.UnrotateVector(Vel[k]);
		In.Flags = k == 1 ? EyePoseFlags::Aim : 0;
		Body[k].Tick(Dt, In);
	}
	// i colpi: la scia da lui a te, al momento giusto
	const FVector Eye = At[1].Pos + FVector(0.f, 0.f, 135.f), Chest = At[0].Pos + FVector(0.f, 0.f, 105.f);
	while (Shown < Blows.Num() && Blows[Shown].At <= Tm)
	{
		++Shown;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			const FVector D = Chest - Eye;
			FEyeParticle X;
			X.Pos = (Chest + Eye) * 0.5f; X.Rot = D.ToOrientationQuat(); X.Size = FVector(D.Size(), 3.5f, 3.5f);
			X.Color = FLinearColor(1.f, 0.2f, 0.06f); X.Emissive = 9.f; X.Life = 0.34f; X.MaxLife = 0.34f; X.Gravity = 0.f;
			FX->Spawn(X, true);
			FX->Sparks(Chest, -D.GetSafeNormal(), 9, FLinearColor(1.f, 0.4f, 0.12f));
		}
		if (UEyeSfx* Sx = UEyeSfx::Get(this)) { Sx->Play2D(TEXT("feel_colpo"), 0.6f, 0.8f); }
	}
	// dietro la sua spalla, verso di te; mai dentro a un muro
	if (Cam)
	{
		const FVector D = (Chest - Eye).GetSafeNormal(), Rt = FVector::CrossProduct(FVector::UpVector, D).GetSafeNormal();
		const float Far = FVector::Dist(Eye, Chest), Back = Far < 500.f ? 330.f : 270.f;
		// dietro la spalla destra, la sinistra, dall'alto, di fianco, alle tue spalle: il primo posto libero che vede tutti e due
		const FVector Up = FVector::UpVector, Mid = (Eye + Chest) * 0.5f, Seen[8] = {
			Eye - D * Back + Rt * 105.f + Up * 55.f, Eye - D * Back - Rt * 105.f + Up * 55.f, Eye - D * Back + Rt * 60.f + Up * 230.f,
			Mid + Rt * (Far * 0.45f + 420.f) + Up * 160.f, Mid - Rt * (Far * 0.45f + 420.f) + Up * 160.f,
			Chest + D * 330.f + Rt * 130.f + Up * 90.f, Chest + D * 330.f - Rt * 130.f + Up * 90.f, Mid - D * 60.f + Up * (Far * 0.6f + 400.f) };
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this); W && View < 0)
		{
			auto Open = [W](const FVector& A, const FVector& B)
			{
				FIntVector V; FVector H, N; float Hd = 0.f;
				const float Len = FVector::Dist(A, B);
				return W->Raycast(A, (B - A).GetSafeNormal(), Len, V, H, N, Hd) ? Hd / FMath::Max(1.f, Len) : 1.f;
			};
			float Top = -1.f;
			for (int32 i = 0; i < 8; ++i)
			{
				const float Q = FMath::Min(Open(i < 3 ? Eye : Chest, Seen[i]), Open(Seen[i], Chest) * 0.5f + Open(Seen[i], Eye) * 0.5f);
				if (Q > Top + 0.02f) { Top = Q; View = i; }
				if (Top > 0.99f) { break; }
			}
			// un muro in mezzo: dall'alto si vedrebbero solo i tetti, meglio stare alle tue spalle
			if (View == 7 && Top < 0.9f) { View = Open(Chest, Seen[5]) >= Open(Chest, Seen[6]) ? 5 : 6; }
			UE_LOG(LogTemp, Display, TEXT("EyeReplay: vista %d, libera %.2f"), View, Top);
		}
		FVector Want = Seen[FMath::Clamp(View, 0, 7)];
		const FVector Look = View >= 3 ? Mid : Chest, Anchor = View < 3 ? Eye : Chest;
		if (const AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this))
		{
			FIntVector V; FVector H, N; float Hd = 0.f;
			const FVector To = Want - Anchor;
			if (W->Raycast(Anchor, To.GetSafeNormal(), To.Size(), V, H, N, Hd)) { Want = Anchor + To.GetSafeNormal() * FMath::Max(150.f, Hd - 25.f); }
		}
		CamAt = CamAt.IsZero() ? Want : FMath::VInterpTo(CamAt, Want, Dt, 9.f);
		Cam->SetActorLocationAndRotation(CamAt, (Look - CamAt).Rotation());
		// da lontano la vista si stringe su di te
		Cam->GetCameraComponent()->SetFieldOfView(View >= 3 ? 72.f : FMath::Clamp(FMath::Lerp(70.f, 2.f * FMath::RadiansToDegrees(FMath::Atan(520.f / FMath::Max(300.f, Far))), FMath::Clamp(T / 2.4f, 0.f, 1.f)), 14.f, 70.f));
	}
	static const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("EyeReplayFoto"));
	if (bTest) { static int32 Ph = 0; if (Ph < 3 && T > 0.6f + Ph * 1.25f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Replay_%d"), Ph++), true, false); } }
}

void AEyeDeathReplay::Finish()
{
	if (IsActorBeingDestroyed()) { return; }
	bOver = true;
	Destroy();
}

void AEyeDeathReplay::EndPlay(const EEndPlayReason::Type Why)
{
	AEyeSurvivor* P = Hero.Get();
	if (APlayerController* PC = P ? Cast<APlayerController>(P->GetController()) : nullptr)
	{
		PC->HiddenActors.Remove(P);
		if (AActor* K = Slayer.Get()) { PC->HiddenActors.Remove(K); }
		if (Cam && PC->GetViewTarget() == Cam) { PC->SetViewTarget(P); }
	}
	if (Cam) { Cam->Destroy(); }
	Super::EndPlay(Why);
}
