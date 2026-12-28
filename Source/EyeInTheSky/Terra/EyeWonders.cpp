// EYE IN THE SKY - (Claude di Manu) LE MERAVIGLIE SOSPESE sopra i monoliti.
//
// Prima erano un cubo nero, una palla a specchio e un cerchio di stecche. Adesso ogni fazione ha la sua, fatta in Blender
// (Tools/meraviglie_blender.py): l'occhio meccanico dei Seguaci, la ruota degli occhi dei Fedeli, il bozzolo dei Fnord. Attorno gira un
// anello di tredici metri, e piu' in la' i piccoli. Sono come tutto il resto: fuori un modello vero, sotto cubetti (Terra/EyeCubes) che si
// rompono dove colpisci; quando del cuore ne resta meno di meta' viene giu' tutto insieme.
#include "Terra/EyeTerraPlaces.h"

#include "Components/StaticMeshComponent.h"
#include "Core/EyeAssets.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Terra/EyeBlocks.h"
#include "Terra/EyeCubes.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSolid.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeVoxelWorld.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

namespace
{
	const FLinearColor Inside[3] = { FLinearColor(0.21f, 0.11f, 0.09f), FLinearColor(0.7f, 0.55f, 0.32f), FLinearColor(0.16f, 0.32f, 0.1f) };
	constexpr float InGlow = 1.4f;

	AEyeSurvivor* Watcher(const UObject* Ctx)
	{
		const UWorld* W = Ctx->GetWorld();
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		return PC ? Cast<AEyeSurvivor>(PC->GetPawn()) : nullptr;
	}
	const EyeCubes::FModel& ModelOf(const UStaticMesh* SM, uint8 Style) { return EyeCubes::Of(SM, Inside[Style], InGlow, false); }
}

void AEyeTerraPlaces::BuildWonder(const FPlace& P)
{
	Wonders.Add(P.Id);
	const float G = P.Ground * VoxelSize;
	const FVector C(P.Center.X * VoxelSize + 25.f, P.Center.Y * VoxelSize + 25.f, G);
	FRandomStream Rn((int32)(P.Seed & 0x7FFFFFFF));
	if (P.Type == EPlace::Skyscraper)
	{
		// sul tetto del grattacielo, la luce rossa dell'antenna lampeggia: la vedi da lontano, nella nebbia
		const int32 W = 18 + (int32)(P.Seed % 3u) * 2;
		const float Roof = (P.Ground + FMath::Max(3, P.Floor / 8) * 8 + 13) * VoxelSize;
		FWonderShape S;
		S.Base = FVector((P.Center.X - W / 2 + 5) * VoxelSize + 25.f, (P.Center.Y - W / 2 + W - 5) * VoxelSize + 25.f, Roof + 25.f);
		S.Root = NewRoot(S.Base);
		S.Phase = Rn.FRandRange(0.f, 6.f);
		UStaticMeshComponent* M = Box(S.Root, FVector::ZeroVector, FVector(60.f), FLinearColor(1.f, 0.05f, 0.02f), 0.5f, 0.f, 80.f, FRotator::ZeroRotator, TEXT("Sphere"));
		M->bNeverDistanceCull = true;
		M->SetCastShadow(false);
		WonderShapes.Add(S);
		return;
	}
	if (P.Type != EPlace::Monolith) { return; }
	const uint8 Style = (uint8)FMath::Min<int32>(CityStyle(PlanetAt(P.Center.X)), 2);
	const int32 Heart = WonderShapes.Num();
	const float Up = 5600.f + (int32)(P.Seed % 3u) * 500.f, Beat = Rn.FRandRange(0.f, 6.f);
	// Under: attaccato al cuore, gira con lui (l'anello, che poggia sui suoi bracci)
	auto Add = [&](const TCHAR* Part, USceneComponent* Under, const FRotator& Rot, const FRotator& Spin, const FVector& Off, bool bShadow)
	{
		UStaticMesh* SM = EyeAssets::CloseBody(*FString::Printf(TEXT("MER_%c%s"), TEXT("ROV")[Style], Part));
		if (!SM) { return; }
		FWonderShape S;
		S.Base = C + FVector(0, 0, Up);
		S.Spin = Spin;
		S.Phase = Beat;
		S.Style = Style;
		S.Group = Heart;
		S.Reach = SM->GetBounds().SphereRadius;
		if (Under)
		{
			S.Root = NewObject<USceneComponent>(this);
			S.Root->SetupAttachment(Under);
			S.Root->SetRelativeRotation(Rot);
			S.Root->RegisterComponent();
		}
		else { S.Root = NewRoot(S.Base, Rot); S.Bob = 130.f; }
		S.Mesh = NewObject<UStaticMeshComponent>(this);
		S.Mesh->SetupAttachment(S.Root);
		S.Mesh->SetStaticMesh(SM);
		S.Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		S.Mesh->SetRelativeLocationAndRotation(Off, FRotator(0.f, Off.IsZero() ? 0.f : 90.f, 0.f));
		S.Mesh->bNeverDistanceCull = true;
		S.Mesh->SetCastShadow(bShadow);
		S.Mesh->RegisterComponent();
		WonderShapes.Add(S);
	};
	const float Way = Rn.FRand() < 0.5f ? -1.f : 1.f;
	Add(TEXT(""), nullptr, FRotator(0.f, Rn.FRandRange(0.f, 360.f), 0.f), FRotator(0.f, 5.f * Way, 0.f), FVector::ZeroVector, true);
	if (WonderShapes.Num() == Heart) { return; }   // manca il modello
	Add(TEXT("_A"), WonderShapes[Heart].Root, FRotator(Style == 1 ? 64.f : 21.f, 0.f, 0.f), FRotator(0.f, -13.f * Way, 0.f), FVector::ZeroVector, true);
	for (int32 i = 0; i < 5; ++i)
	{
		const float Far = 1950.f + i * 170.f + Rn.FRandRange(0.f, 120.f);
		Add(TEXT("_S"), nullptr, FRotator(Rn.FRandRange(-12.f, 12.f), i * 72.f + Rn.FRandRange(0.f, 40.f), Rn.FRandRange(-12.f, 12.f)), FRotator(0.f, (i & 1 ? -1.f : 1.f) * Rn.FRandRange(7.f, 15.f), 0.f),
			FVector(Far, 0.f, Rn.FRandRange(-900.f, 900.f)), false);
	}
}

void AEyeTerraPlaces::UpdateWonders(float Dt)
{
	WonderTime += Dt;
	// (Manu) piu' leggero: solo le meraviglie di questo pianeta, quelle vicine sempre e le lontane una volta ogni 8 (a turno)
	static uint32 Turn = 0;
	++Turn;
	const AEyeSurvivor* Viewer = Watcher(this);
	const FVector Me = Viewer ? Viewer->GetActorLocation() : FVector::ZeroVector;
	bool bReady = false;
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		FWonderShape& S = WonderShapes[i];
		if (!S.Root || S.bGone) { continue; }
		const double D = FVector::Dist2D(S.Base, Me);
		if (Viewer && D > 2000000.0) { continue; }
		if (S.Group < 0)
		{
			// le luci delle antenne: un lampo ogni due secondi
			const bool bOn = FMath::Fmod(WonderTime + S.Phase, 2.f) < 0.25f;
			if (S.Root->GetVisibleFlag() != bOn) { S.Root->SetVisibility(bOn, true); }
			continue;
		}
		// i cubetti si preparano prima, uno alla volta, quando ci si avvicina: al primo colpo sono pronti
		if (!bReady && Viewer && D < 26000.0 && (Turn & 15) == 0 && !EyeCubes::Known(S.Mesh->GetStaticMesh())) { ModelOf(S.Mesh->GetStaticMesh(), S.Style); bReady = true; }
		if (S.bBitten && (Turn & 7) == 0 && S.Body.IsValid()) { S.bBitten = false; EyeCubes::DropLoose(S.Body.Get(), ModelOf(S.Mesh->GetStaticMesh(), S.Style), true); }
		const bool bSlow = Viewer && D > 60000.0;
		if (bSlow && (((uint32)S.Group + Turn) % 8) != 0) { continue; }
		const float Step = bSlow ? Dt * 8.f : Dt;
		if (S.Bob > 0.f) { S.Root->SetWorldLocation(S.Base + FVector(0, 0, FMath::Sin(WonderTime * 0.35f + S.Phase) * S.Bob)); }
		S.Root->AddLocalRotation(S.Spin * Step);
	}
}

bool AEyeTerraPlaces::NearestWonder(const FVector& From, FVector& OutPos) const
{
	double Best = 1e18;
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		const FWonderShape& S = WonderShapes[i];
		if (S.Group != i || S.bGone) { continue; }
		if (const double D = FVector::DistSquared(S.Base, From); D < Best) { Best = D; OutPos = S.Mesh->GetComponentLocation(); }
	}
	return Best < 1e18;
}

/** Il modello intero diventa i suoi cubetti (col guscio liscio sopra), nello stesso punto e girando con la sua radice. */
bool AEyeTerraPlaces::OpenWonder(FWonderShape& S)
{
	if (S.Body.IsValid()) { return true; }
	const EyeCubes::FModel& M = ModelOf(S.Mesh->GetStaticMesh(), S.Style);
	if (!M.bOk) { return false; }
	UEyeBlockMesh* B = EyeCubes::Open(this, S.Mesh->GetStaticMesh(), M, S.Mesh->GetComponentTransform(), Inside[S.Style], InGlow);
	if (!B) { return false; }
	B->AttachToComponent(S.Root, FAttachmentTransformRules::KeepWorldTransform);
	S.Mesh->SetVisibility(false, true);
	S.Body = B;
	return true;
}

bool AEyeTerraPlaces::HitWonders(const FVector& Start, const FVector& Dir, float MaxDist, float& OutDist)
{
	int32 Best = -1;
	double BestT = MaxDist;
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		const FWonderShape& S = WonderShapes[i];
		if (S.Group < 0 || S.bGone || !S.Mesh) { continue; }
		const FTransform X = S.Mesh->GetComponentTransform();
		const FVector To = X.TransformPosition(S.Mesh->GetStaticMesh()->GetBounds().Origin) - Start;
		const double Along = FVector::DotProduct(To, Dir), Off2 = To.SizeSquared() - Along * Along, R2 = FMath::Square((double)S.Reach);
		if (Off2 > R2) { continue; }
		const double Half = FMath::Sqrt(R2 - Off2), T0 = FMath::Max(0.0, Along - Half), T1 = FMath::Min(BestT, Along + Half);
		if (T0 >= T1) { continue; }
		const EyeCubes::FModel& M = ModelOf(S.Mesh->GetStaticMesh(), S.Style);
		if (!M.bOk) { continue; }
		const FVector L = X.InverseTransformPosition(Start), Ld = X.InverseTransformVectorNoScale(Dir);
		double T = 0.0;
		if (EyeCubes::Ray(S.Body.IsValid() ? S.Body->Cells : M.Cells, M.Res, L, Ld, T0, T1, T) && T < BestT) { BestT = T; Best = i; }
	}
	if (Best < 0) { return false; }
	OutDist = (float)BestT;
	const FVector At = Start + Dir * BestT;
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Debris(At, Inside[WonderShapes[Best].Style] * 1.4f, 6, -Dir * 160.f, 420.f, 9.f);
		if (WonderShapes[Best].Style != 2) { FX->Sparks(At, -Dir, 6, FLinearColor(1.f, 0.6f, 0.25f), 700.f); }
	}
	BiteWonder(Best, At, 48.f);
	return true;
}

void AEyeTerraPlaces::BiteWonder(int32 I, const FVector& At, float Radius)
{
	if (!WonderShapes.IsValidIndex(I) || WonderShapes[I].bGone || !OpenWonder(WonderShapes[I])) { return; }
	FWonderShape& S = WonderShapes[I];
	UEyeBlockMesh* B = S.Body.Get();
	const EyeCubes::FModel& M = ModelOf(S.Mesh->GetStaticMesh(), S.Style);
	if (B->Blast(At, FMath::Max(Radius, M.Res * 0.9f)) == 0) { return; }
	S.bBitten = true;   // i pezzi rimasti per aria cadono fra un attimo (UpdateWonders): una volta sola anche per una raffica
	// i piccoli e l'anello vanno giu' da soli, il cuore si porta dietro tutto
	if (B->Intact() < (S.Group == I ? 0.55f : 0.4f)) { FallWonder(I, At); }
}

void AEyeTerraPlaces::BlastWonders(const FVector& Center, float Radius)
{
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		const FWonderShape& S = WonderShapes[i];
		if (S.Group < 0 || S.bGone || !S.Mesh) { continue; }
		if (FVector::Dist(S.Mesh->Bounds.Origin, Center) < S.Reach + Radius) { BiteWonder(i, Center, Radius * 0.9f); }
	}
}

void AEyeTerraPlaces::FallWonder(int32 I, const FVector& From)
{
	const bool bAll = WonderShapes[I].Group == I;
	const FVector Mid = WonderShapes[I].Mesh->Bounds.Origin;
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		FWonderShape& S = WonderShapes[i];
		if (S.bGone || !S.Mesh || !(i == I || (bAll && S.Group == I))) { continue; }
		const EyeCubes::FModel& M = ModelOf(S.Mesh->GetStaticMesh(), S.Style);
		const UEyeBlockMesh* B = S.Body.Get();
		if (M.bOk) { EyeCubes::Crumble(this, B ? B->Cells : M.Cells, M.Res, S.Mesh->GetComponentTransform(), i == I ? From : Mid, i == I && bAll ? 90 : (S.Reach > 800.f ? 60 : 12)); }
		S.bGone = true;
		if (S.Body.IsValid()) { S.Body->DestroyComponent(); }
		S.Mesh->SetVisibility(false);
	}
	if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
	{
		FX->Fireball(Mid, bAll ? 1300.f : 320.f);
		if (bAll) { for (int32 k = 0; k < 6; ++k) { FX->Fireball(Mid + FMath::VRand() * FMath::FRandRange(500.f, 1200.f), FMath::FRandRange(380.f, 700.f)); } }
	}
	if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("explosion_near"), Mid, bAll ? 1.6f : 0.9f, bAll ? 0.6f : 1.f, 60000.f); }
}

bool AEyeTerraPlaces::PushWonders(FVector& Center, float Radius)
{
	bool bAny = false;
	for (int32 i = 0; i < WonderShapes.Num(); ++i)
	{
		FWonderShape& S = WonderShapes[i];
		if (S.Group < 0 || S.bGone || !S.Mesh) { continue; }
		const FVector Mid = S.Mesh->Bounds.Origin;
		if (FVector::DistSquared(Mid, Center) > FMath::Square((double)S.Reach + Radius)) { continue; }
		if (Radius < 250.f) { if (OpenWonder(S)) { bAny |= EyeSolid::PushFromBlocks(S.Body.Get(), Center, Radius); } continue; }
		// una nave intera: il cuore la ferma come una palla di ferro, l'anello e i piccoli li sfonda (se li tocca davvero)
		if (S.Group == i)
		{
			const FVector D = Center - S.Mesh->GetComponentLocation();
			const double L = D.Size(), Min = 640.0 + Radius;
			if (L < Min) { Center += (L > 1.0 ? D / L : FVector::UpVector) * (Min - L); bAny = true; }
			continue;
		}
		const EyeCubes::FModel& M = ModelOf(S.Mesh->GetStaticMesh(), S.Style);
		const FVector Lc = S.Mesh->GetComponentTransform().InverseTransformPosition(Center) / M.Res;
		const double R2 = FMath::Square(Radius / M.Res);
		for (const TPair<FIntVector, UEyeBlockMesh::FCell>& It : S.Body.IsValid() ? S.Body->Cells : M.Cells) { if (FVector::DistSquared(FVector(It.Key), Lc) < R2) { FallWonder(i, Center); break; } }
	}
	return bAny;
}

// ----------------------------------------------------------------------
// LA PROVA: -EyeMeraviglieTest: un pianeta per fazione; da sotto, da vicino, trenta colpi, un'esplosione, il crollo. Foto Merav<stile>_<passo>.
// ----------------------------------------------------------------------
void AEyeTerraPlaces::TestWonders(float Dt)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("EyeMeraviglieTest"));
	AEyeSurvivor* Me = bOn ? Watcher(this) : nullptr;
	AEyeVoxelWorld* W = Me ? AEyeVoxelWorld::Get(this) : nullptr;
	if (!W || !Me->IsReady()) { return; }
	static const int32 On[3] = { 1, 4, 2 };
	static int32 Style = -1, Step = 0, Bad = 0, Heart = -1;
	static float T = 0.f;
	static FVector C, From, At;
	T += Dt;
	Me->bGodMode = true;
	if (Style > 2) { return; }
	auto Say = [&](const TCHAR* What, bool bOk) { Bad += bOk ? 0 : 1; UE_LOG(LogTemp, Display, TEXT("EyeMeraviglie: %d %s: %s"), Style, What, bOk ? TEXT("OK") : TEXT("SBAGLIATO")); };
	auto Shoot = [&](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Merav%d_%s"), Style, Name), false, false); };
	if (Step > 0)
	{
		Me->SetActorLocation(From);
		const FRotator L = (At - From).Rotation();
		Me->SetView(L.Yaw, L.Pitch);
	}
	auto Next = [&]() { ++Step; T = 0.f; };
	switch (Step)
	{
	case 0:
	{
		if (T < (Style < 0 ? 6.f : 0.5f)) { return; }
		if (++Style > 2) { UE_LOG(LogTemp, Display, TEXT("EyeMeraviglie: FINE, sbagliati %d"), Bad); FGenericPlatformMisc::RequestExit(false); return; }
		if (APlayerController* PC = Cast<APlayerController>(Me->GetController()); PC && PC->MyHUD) { PC->MyHUD->bShowHUD = false; }
		TArray<FPlace> Out;
		const int32 PX = On[Style] * PlanetSpacing;
		bool bGot = false;
		double Best = 1e18;
		for (int32 j = -3; j <= 3; ++j) for (int32 i = -3; i <= 3; ++i)
		{
			W->GetGen().PlacesNear(PX + i * 1800, j * 1800, 1300, Out);
			for (const FPlace& P : Out)
			{
				const double D = FVector2D(P.Center.X - PX, P.Center.Y).SizeSquared();
				if (P.Type == EPlace::Monolith && D < Best) { Best = D; bGot = true; C = PlaceLocation(P); }
			}
		}
		Say(TEXT("trovato un monolito"), bGot);
		if (!bGot) { T = 0.f; return; }
		From = C + FVector(-3600.f, -1500.f, 400.f); At = C + FVector(0, 0, 5400.f);
		Me->Teleport(From);
		Next();
		break;
	}
	case 1:
		if (T < 6.f || (!(W->IsAreaReady(From, 4) && W->GetPendingCount() == 0) && T < 24.f)) { return; }
		Heart = -1;
		for (int32 i = 0; i < WonderShapes.Num(); ++i) { if (WonderShapes[i].Group == i && FVector::Dist2D(WonderShapes[i].Base, C) < 200.0) { Heart = i; } }
		Say(TEXT("la meraviglia c'e'"), Heart >= 0);
		if (Heart < 0) { Step = 0; T = 0.f; return; }
		At = WonderShapes[Heart].Base;
		Shoot(TEXT("1sotto")); Next();
		break;
	case 2:
		if (T < 0.7f) { return; }
		From = At + WonderShapes[Heart].Root->GetComponentRotation().RotateVector(FVector(3300.f, 700.f, 250.f)); Next();
		break;
	case 3:
		if (T < 2.f) { return; }
		Shoot(TEXT("2vicino")); Next();
		break;
	case 4:
	{
		if (T < 0.6f) { return; }
		int32 Hits = 0; float D = 0.f;
		const double T0 = FPlatformTime::Seconds();
		for (int32 i = 0; i < 30; ++i) { Hits += HitWonders(From, (At + FMath::VRand() * 420.f - From).GetSafeNormal(), 90000.f, D) ? 1 : 0; }
		const FWonderShape& S = WonderShapes[Heart];
		UE_LOG(LogTemp, Display, TEXT("EyeMeraviglie: %d colpi a segno %d/30 a %.0f cm, resta %.3f di %d cubetti, %.1f ms"), Style, Hits, D, S.Body.IsValid() ? S.Body->Intact() : 1.f, S.Body.IsValid() ? S.Body->StartCells : 0, (FPlatformTime::Seconds() - T0) * 1000.0);
		Say(TEXT("i colpi fanno i buchi"), Hits > 10 && S.Body.IsValid() && S.Body->Intact() < 1.f && !S.bGone);
		FVector Q = At + FVector(300.f, 0.f, 0.f); const FVector Q0 = Q;
		Say(TEXT("la nave non ci passa dentro"), PushWonders(Q, 800.f) && FVector::Dist(Q, At) > 1300.0 && FVector::Dist(Q, Q0) > 1.0);
		Next();
		break;
	}
	case 5:
		if (T < 1.2f) { return; }
		Shoot(TEXT("3colpi")); Next();
		break;
	case 6:
		if (T < 0.6f) { return; }
		W->Detonate(At + (From - At).GetSafeNormal() * 520.f + FVector(0, 0, 260.f), 520.f, 200.f, nullptr); Next();
		break;
	case 7:
		if (T < 4.f) { return; }
		Say(TEXT("dopo un'esplosione sta ancora su, bucata"), !WonderShapes[Heart].bGone && WonderShapes[Heart].Body->Intact() < 0.985f);
		Shoot(TEXT("4bucata")); Next();
		break;
	case 8:
		if (T < 0.6f) { return; }
		for (int32 k = 0; k < 14 && !WonderShapes[Heart].bGone; ++k) { BlastWonders(At + FMath::VRand() * 420.f, 620.f); }
		Say(TEXT("alla fine viene giu' tutto"), WonderShapes[Heart].bGone && WonderShapes[Heart + 1].bGone);
		Next();
		break;
	case 9:
		if (T < 0.55f) { return; }
		Shoot(TEXT("5crollo")); Next();
		break;
	case 10:
		if (T < 1.6f) { return; }
		Shoot(TEXT("6dopo")); Next();
		break;
	default:
		if (T > 0.7f) { Step = 0; T = 0.f; }
		break;
	}
}
