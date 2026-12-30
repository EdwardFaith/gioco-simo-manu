// EYE IN THE SKY - (Claude di Manu) LA CAMPAGNA (EyeStory.h): i salvataggi, i comandi, le frasi, lo schermo, B-E-P-E che ti segue.
// Il risveglio sta in Terra/EyeAwakening.cpp, la citta' di sotto e la base in Terra/EyeDescent.cpp, i dialoghi in Terra/EyeTalk.cpp.
#include "Terra/EyeStory.h"
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeBepe.h"
#include "Terra/EyeDeepCity.h"
#include "Terra/EyeDoll.h"
#include "Terra/EyeShots.h"
#include "Terra/EyeStoryHands.h"
#include "Terra/EyeTalk.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeTerraItems.h"
#include "Terra/EyeVoxelWorld.h"
#include "Terra/EyeWingShip.h"
#include "Core/EyeAssets.h"
#include "Net/EyeNet.h"
#include "Net/EyeNetTypes.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

using namespace EyeTerra;

// ----------------------------------------------------------------------
// Le cose della storia nel mondo: modelli, scritte, luci
// ----------------------------------------------------------------------
AEyeStoryProps::AEyeStoryProps()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

UStaticMeshComponent* AEyeStoryProps::Put(const TCHAR* Model, const FVector& At, const FRotator& Rot, const FVector& Scale, const FIntVector& Min, const FIntVector& Num, uint8 Under, bool bLoose)
{
	UStaticMesh* M = EyeAssets::CloseBody(Model);
	if (!M) { UE_LOG(LogTemp, Warning, TEXT("EyeStoria: manca il modello %s"), Model); return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(RootComponent);
	C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);   // a fare da muro sono i blocchi nascosti sotto
	C->SetWorldTransform(FTransform(Rot, At, Scale));
	C->SetCullDistance(30000.f);
	C->RegisterComponent();
	FProp P;
	P.C = C; P.Min = Min; P.Num = Num; P.Under = Under;
	P.Want = Num.X * Num.Y * Num.Z;
	if (AEyeVoxelWorld* W = bLoose ? AEyeVoxelWorld::Get(this) : nullptr)
	{
		P.Want = 0;
		for (int32 x = 0; x < Num.X; ++x) for (int32 y = 0; y < Num.Y; ++y) for (int32 z = 0; z < Num.Z; ++z) { P.Want += (W->GetVoxel(EyeStory::S.C + Min + FIntVector(x, y, z)) & 0x7F) == HiddenHull ? 1 : 0; }
	}
	if (Num.X > 0) { Props.Add(P); }
	return C;
}

UTextRenderComponent* AEyeStoryProps::Sign(const FString& Text, const FVector& At, float Yaw, float Size, const FColor& C)
{
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
	T->SetupAttachment(RootComponent);
	T->SetAbsolute(true, true, true);
	T->SetHorizontalAlignment(EHTA_Center);
	T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetWorldSize(Size);
	T->SetTextRenderColor(C);
	T->SetText(FText::FromString(Text));
	T->SetCastShadow(false);
	T->SetCullDistance(9000.f);
	T->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	T->RegisterComponent();
	Signs.Add({ T, AEyeVoxelWorld::ToVoxel(At - FRotator(0.f, Yaw, 0.f).Vector() * 40.f) });
	return T;
}

UPointLightComponent* AEyeStoryProps::Light(const FVector& At, const FLinearColor& C, float Power, float Radius, float Far)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetUsingAbsoluteLocation(true);
	L->SetWorldLocation(At);
	L->SetLightColor(C);
	L->SetIntensity(Power);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->MaxDrawDistance = Far; L->MaxDistanceFadeRange = Far / 6.f;
	L->RegisterComponent();
	return L;
}

void AEyeStoryProps::Tick(float Dt)
{
	Super::Tick(Dt);
	AEyeVoxelWorld* W = AEyeVoxelWorld::Get(this);
	if (!W) { return; }
	const FIntVector O = EyeStory::S.C;
	for (int32 n = 0; n < 14 && Props.Num() > 0; ++n)
	{
		Next = (Next + 1) % Props.Num();
		FProp& P = Props[Next];
		UStaticMeshComponent* C = P.C.Get();
		if (!C) { Props.RemoveAtSwap(Next); Next = 0; continue; }
		int32 Here1 = 0;
		for (int32 x = 0; x < P.Num.X; ++x) for (int32 y = 0; y < P.Num.Y; ++y) for (int32 z = 0; z < P.Num.Z; ++z) { Here1 += (W->GetVoxel(O + P.Min + FIntVector(x, y, z)) & 0x7F) == HiddenHull ? 1 : 0; }
		if (Here1 >= P.Want) { continue; }
		// il guscio va in pezzi: restano i cubetti che c'erano sotto
		EyeNet::FApplyScope Here;
		for (int32 x = 0; x < P.Num.X; ++x) for (int32 y = 0; y < P.Num.Y; ++y) for (int32 z = 0; z < P.Num.Z; ++z)
		{
			const FIntVector V = O + P.Min + FIntVector(x, y, z);
			if ((W->GetVoxel(V) & 0x7F) == HiddenHull) { W->SetVoxel(V, P.Under); }
		}
		const FVector Mid = C->Bounds.Origin;
		if (AEyeTerraFX* FX = AEyeTerraFX::Get(this))
		{
			FX->Debris(Mid, BlockColor(P.Under), 34, FVector(0.f, 0.f, 160.f), 420.f, 10.f);
			FX->Sparks(Mid, FVector(0.f, 0.f, 1.f), 26, FLinearColor(0.5f, 0.9f, 1.f), 700.f);
		}
		if (UEyeSfx* Sfx = UEyeSfx::Get(this)) { Sfx->Play(TEXT("metal_break"), Mid, 1.f, 0.9f, 6000.f); }
		C->DestroyComponent();
		Props.RemoveAtSwap(Next);
		Next = 0;
	}
	// una scritta senza piu' il suo muro cade
	for (int32 n = 0; n < 4 && Signs.Num() > 0; ++n)
	{
		NextSign = (NextSign + 1) % Signs.Num();
		UTextRenderComponent* T = Signs[NextSign].C.Get();
		if (!T || (W->GetVoxel(Signs[NextSign].On) & 0x7F) == 0) { if (T) { T->DestroyComponent(); } Signs.RemoveAtSwap(NextSign); NextSign = 0; }
	}
}

namespace EyeStory
{
	FState S;

	namespace
	{
		const TCHAR* Section = TEXT("EyeInTheSky");
		constexpr int32 Version = 3;   // tutti i salvataggi di prima ricominciano dal risveglio

		int32 Saved(const TCHAR* Key) { int32 V = 0; if (GConfig) { GConfig->GetInt(Section, Key, V, GGameUserSettingsIni); } return V; }
		void Save(int32 Chapter, int32 Step)
		{
			if (Test() || !GConfig) { return; }
			GConfig->SetInt(Section, TEXT("StoriaCapitolo"), Chapter, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaPasso"), Step, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaNastri"), S.Tapes, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaNome"), EyeTalk::NameIndex(), GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaVersione"), Version, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaBraccio"), S.bHand ? 1 : 0, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaDaSolo"), S.bSent ? 1 : 0, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaArmi"), S.GunsMask, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		int32 From() { static const int32 V = []() { int32 K = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeStoriaDa="), K); return K; }(); return V; }

		bool Single(const UObject* Ctx) { return !EyeNet::IsNet(Ctx) && !EyeFrontline::On(Ctx); }
		/** Si gioca la storia? E da che passo. */
		bool Wanted(const AEyeSurvivor* P, int32& Step)
		{
			Step = 0;
			if (!Single(P) || P->GetFaction() != 0) { return false; }
			if (Test() || From() > 0) { Step = From() % 100; return true; }
			if (FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { return false; }
			// la campagna comincia sempre dal risveglio: nessun salvataggio vecchio porta piu' in una capitale
			if (Saved(TEXT("StoriaCapitolo")) > 0 && Saved(TEXT("StoriaVersione")) == Version) { Step = Saved(TEXT("StoriaPasso")); S.Tapes = (uint8)Saved(TEXT("StoriaNastri")); EyeTalk::SetName(Saved(TEXT("StoriaNome"))); }
			return true;
		}
		bool HeldF(const AEyeSurvivor* P)
		{
			const APlayerController* PC = Cast<APlayerController>(P->GetController());
			return PC && PC->IsInputKeyDown(EKeys::F);
		}
		void Sound(const AEyeSurvivor* P, const TCHAR* N, float V = 1.f, float Pt = 1.f) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(N, V, Pt); } }

		int32 WantSt = 0;
		FVector DeadAt = FVector::ZeroVector;

		void Load(AEyeSurvivor* P, AEyeVoxelWorld* W, int32 Step)
		{
			// il mondo attorno si prepara: si resta sospesi nel buio
			S.Screen = EScreen::Black; S.bLock = true;
			const bool bUp = Step >= EyeAwakening::Base;   // chi era gia' fuori riparte da fuori
			P->Teleport(bUp ? Uv(196.f, 14.f, 180.f) : At(150.f, 0.f, 60.f + S.Top - S.C.Z));
			if (bUp ? !(W->IsAreaReady(Uv(150.f, 14.f), 1) && W->IsAreaReady(Uv(210.f, 14.f), 1) && W->IsAreaReady(Uv(250.f, 14.f), 1)) : !EyeAwakening::Ready(W)) { static float Told = 0.f; if (S.T > Told + 30.f) { Told = S.T; UE_LOG(LogTemp, Warning, TEXT("EyeStoria: il terreno non arriva ancora (%.0f s)"), S.T); } return; }
			S.Chapter = 1; S.Step = Step; S.T = 0.f; S.Hold = 0.f;
			EyeAwakening::Build(P, W);
			S.bBuilt = true;
			if (Step >= EyeAwakening::Hall) { S.bHand = Step >= EyeAwakening::Base || Saved(TEXT("StoriaBraccio")) > 0 || Test(); S.bSent = Saved(TEXT("StoriaDaSolo")) > 0 && !Test(); if (const int32 M = Saved(TEXT("StoriaArmi")); M > 0 && !Test()) { S.GunsMask = (uint8)M | (1 << RifleSlot); } }
			if (Step < EyeAwakening::Hall) { S.Step = EyeAwakening::Boot; S.bHand = S.bArmed = false; P->Teleport(At(4.f, 0.f, 0.1f)); return; }
			EyeAwakening::Resume(P);
		}

		/** B-E-P-E fuori dalle scene: sale con te, scende con te, ti ricuce quando sei rotto, ti rifa' i colpi. */
		void Companion(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
		{
			AEyeBepe* B = S.Bepe.Get();
			if (!B) { return; }
			const FVector Me = P->GetActorLocation();
			if (S.Step >= EyeAwakening::Fly)
			{
				if (P->IsRiding() || (S.Step == EyeAwakening::Fly && EyeShots::On())) { if (!B->IsAway()) { B->Hide(true); } S.bMend = false; return; }
				if (B->IsAway()) { const FVector D = Me + FRotator(0.f, P->GetView().Yaw + 70.f, 0.f).Vector() * 150.f; B->Hide(false); B->Place(FVector(D.X, D.Y, W->GroundNear(D + FVector(0.f, 0.f, 60.f), 260.f)), 0.f); B->Follow(P); }
			}
			S.MendSay -= Dt;
			// i passi in cui ha altro da fare
			const int32 St = S.Step;
			const uint32 Limbs = P->GetLostLimbs() & (S.bHand ? 0x0F : 0x0E);
			if (S.bLock || EyeTalk::On() || P->IsRiding() || St < EyeAwakening::Power || St == EyeAwakening::Reveal || St == EyeAwakening::Ride || St == EyeAwakening::Blast || St == EyeAwakening::Hack) { S.bMend = false; return; }
			const bool bCalm = P->SinceHurt() > 3.f;
			if (!S.bMend)
			{
				if (bCalm && (P->GetHealth() < 85.f || Limbs)) { S.bMend = true; S.Mend = 0.f; B->Feel(EBepeMood::Worried); if (S.MendSay <= 0.f && !S.Lines.Num()) { S.MendSay = 40.f; Say(TEXT("B-E-P-E"), Limbs ? TEXT("FERMO! TI E' CADUTO UN PEZZO. L'HO PRESO IO.") : (S.bSent ? TEXT("NON SONO TORNATO. SONO DI PASSAGGIO, CON LA FIAMMA ACCESA.") : TEXT("FERMO. TI RICUCIO.")), 2.6f); } }
			}
			else
			{
				S.Mend += Dt;
				const FVector Off = (B->Feet() - Me).GetSafeNormal2D();
				const float D = FVector::Dist2D(B->Feet(), Me);
				if (D > 95.f) { B->Go(Me + (Off.IsZero() ? FVector::ForwardVector : Off) * 66.f, (-Off).Rotation().Yaw); if (D > 420.f) { S.Mend = 0.f; } }
				else
				{
					B->Weld(Me + Off * 26.f + FVector(0.f, 0.f, 62.f), 0.3f);
					P->Heal(12.f * Dt);
				}
				const bool bDone = P->GetHealth() >= 99.5f;
				if (bDone || !bCalm || S.Mend > 20.f)
				{
					if (bDone && Limbs) { P->RestoreLimbs(); }
					if (bDone) { B->Feel(EBepeMood::Proud); B->Beep(); }
					S.bMend = false; B->Arms(EBepeArms::Idle); if (!S.bSent) { B->Follow(P); }
				}
			}
			if (S.bArmed && bCalm && P->GetGunIndex() != 3 && P->GetGun().Ammo + P->GetGun().Reserve < (P->GetGunIndex() == RifleSlot ? 45 : 4) && FVector::Dist2D(B->Feet(), Me) < 500.f)
			{
				P->RefillAmmo(); Sound(P, TEXT("reload_mag"), 0.9f, 1.1f); B->Arms(EBepeArms::Hold, 1.6f);
				Say(TEXT("B-E-P-E"), TEXT("TI HO FATTO ALTRI COLPI. PRIMA ERANO CUCCHIAI."), 3.2f);
			}
		}
	}

	bool Test() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeRisveglioTest")); return b; }
	FVector At(float X, float Y, float Z) { return FVector((S.C.X + X + 0.5f) * VoxelSize, (S.C.Y + Y + 0.5f) * VoxelSize, (S.C.Z + Z) * VoxelSize); }
	FVector Uv(float U, float V, float H) { return At(U + EyeDeep::StoryU, V - EyeDeep::StoryV, H + EyeDeep::Floor - EyeDeep::StoryZ); }
	void Put(AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z, uint8 T) { W->SetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z), T); }
	uint8 Get(const AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z) { return W->GetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z)) & 0x7F; }
	void Say(const TCHAR* Who, const TCHAR* Text, float Sec)
	{
		FLine L;
		L.Who = Who; L.Text = FString(Text).Replace(TEXT("%N%"), *EyeTalk::Name());
		L.Sec = Sec > 0.f ? Sec : 2.f + 0.055f * L.Text.Len();
		L.C = L.Who.IsEmpty() ? FLinearColor(0.55f, 0.93f, 1.f) : (L.Who.StartsWith(TEXT("B-E")) ? FLinearColor(0.48f, 1.f, 0.78f) : (L.Who.StartsWith(TEXT("SERGENTE")) || L.Who.StartsWith(TEXT("ISTRUTTORE")) ? FLinearColor(1.f, 0.42f, 0.3f) : (L.Who.StartsWith(TEXT("REGISTRAZIONE")) ? FLinearColor(1.f, 0.78f, 0.4f) : FLinearColor(1.f, 0.66f, 0.42f))));
		S.Lines.Add(L);
	}
	void Quiet() { S.Lines.Reset(); S.LineT = 0.f; }
	void ShowTitle(const TCHAR* Big, const TCHAR* Small) { S.Title = Big; S.Sub = Small; S.TitleT = 0.f; }
	void Go(int32 Chapter, int32 Step, bool bRemember)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeStoria: passo %d (dopo %.0f s)"), Step, S.T);
		S.Chapter = Chapter; S.Step = Step; S.T = 0.f; S.Hold = 0.f;
		if (bRemember) { Save(Chapter, Step); }
	}
	bool Holding(const AEyeSurvivor* P, float Dt, float Sec, const TCHAR* What)
	{
		S.Prompt = What; S.bMineUse = true;
		const bool bDown = HeldF(P) || Test();
		S.PromptK = FMath::Clamp(S.PromptK + (bDown ? Dt / Sec : -Dt * 2.f), 0.f, 1.f);
		S.bPromptOn = true;
		if (S.PromptK < 1.f) { return false; }
		S.PromptK = 0.f;
		return true;
	}
	AEyeTerraEnemy* Spawn(AEyeSurvivor* P, EEyeEnemyKind Kind, const FVector& Feet, int32 Soldier, uint8 Wild)
	{
		AEyeTerraDirector* D = AEyeTerraDirector::Get(P);
		AEyeTerraEnemy* E = D ? D->SpawnEnemy(Kind, Feet, Wild) : nullptr;
		if (E && Soldier >= 0) { E->MakeSoldier(Soldier, false); }
		return E;
	}
	int32 Alive(TArray<TWeakObjectPtr<AEyeTerraEnemy>>& L, float Limit)
	{
		L.RemoveAll([](const TWeakObjectPtr<AEyeTerraEnemy>& E) { return !E.IsValid() || E->IsDead(); });
		if (Limit > 0.f && S.T > Limit) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : L) { E->DebugKill(FVector::UpVector); } S.T = 1.f; }   // incastrato da qualche parte: non si resta fermi per lui
		return L.Num();
	}
	void Snap(const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("EyeRisveglio_%s"), Name), true, false); }

	bool Active() { return S.bOn; }
	EMusic Music()
	{
		if (!S.bOn || !S.bBuilt) { return EMusic::Off; }
		const int32 St = S.Step;
		if (St < EyeAwakening::Stand) { return EMusic::Hush; }                                // finche' sei per terra: solo le macchine
		if (St < EyeAwakening::Reveal || St == EyeAwakening::City) { return EMusic::Under; }
		if (St == EyeAwakening::Reveal || St == EyeAwakening::Ride) { return EMusic::Rise; }
		if (St == EyeAwakening::Blast) { return EMusic::Huge; }
		return St == EyeAwakening::Board || St == EyeAwakening::Fly ? EMusic::Fly : EMusic::Off;   // sulla base e da libero sceglie la guerra
	}
	bool HasSave() { return Saved(TEXT("StoriaVersione")) == Version && Saved(TEXT("StoriaPasso")) > 0; }
	bool OwnsUse() { return S.bOn && S.bMineUse; }
	bool Bare() { return S.bOn && !S.bHand && !S.bArmed; }
	bool HandOnly() { return S.bOn && S.bHand && !S.bArmed; }
	int32 Slots(int32 Normal) { return S.bOn ? (S.bHand ? 1 : 0) : Normal; }
	int32 Ship() { return !S.bOn ? -1 : (S.Step < EyeAwakening::Fly ? 0 : 1); }
	bool Loner(const AEyeSurvivor* P) { return S.bOn && (!P || !P->IsRemoteCopy()); }
	int32 SideOf(const AEyeSurvivor* P) { return !P || Loner(P) ? -1 : (int32)P->GetFaction(); }
	bool Guarded(const FVector& Center, float Radius)
	{
		if (!S.bOn || !S.bBuilt || S.bOwnBomb || S.Step >= EyeAwakening::Fly) { return false; }
		const FVector D = Center / VoxelSize;
		if (!EyeDeep::Covers(FMath::FloorToInt(D.X), FMath::FloorToInt(D.Y), 20.f)) { return false; }
		if (S.Step >= EyeAwakening::Base && Center.Z > Uv(0.f, 0.f, 60.f).Z && Center.Z < Uv(0.f, 0.f, (float)(EyeDeep::Top - EyeDeep::Floor)).Z - 120.f) { return true; }   // davanti alla base i crateri restano bassi: non diventano pozzi
		const AEyeSurvivor* P = S.World.IsValid() ? EyeNet::LocalSurvivor(S.World.Get()) : nullptr;
		if (Radius <= 600.f && P && FVector::Dist(P->GetActorLocation(), Center) < 3500.f) { return false; }
		static int32 Told = 0;
		if (Told++ < 12) { UE_LOG(LogTemp, Display, TEXT("EyeStoria: una bomba della guerra non scava il percorso (raggio %.0f a %.0f %.0f %.0f)"), Radius, D.X, D.Y, D.Z); }
		return true;
	}
	bool Escaping() { return S.bOn && (S.Step < EyeAwakening::Free || S.T < 12.f); }
	float Lens(float Fov) { return !S.bOn ? Fov : (EyeTalk::On() && !EyeTalk::OnRadio() ? (EyeTalk::View().bNear ? 60.f : 84.f) : (S.Zoom > 1.f ? S.Zoom : Fov)); }
	bool SpawnSpot(FVector& OutAt, float& OutYaw)
	{
		if (!S.bOn || !S.bBuilt) { return false; }
		OutYaw = 0.f;
		OutAt = EyeAwakening::Spot();
		if (S.Step < EyeAwakening::Free || DeadAt.IsZero()) { return true; }
		// fuori, da liberi: vicino a dove sei caduto (se li' c'e' terra), non nella capitale di qualcuno
		const AEyeVoxelWorld* W = S.World.IsValid() ? AEyeVoxelWorld::Get(S.World.Get()) : nullptr;
		if (!W) { return true; }
		for (int32 k = 0; k < 10; ++k)
		{
			const FVector Q = DeadAt + FRotator(0.f, k * 36.f, 0.f).Vector() * (1500.f + 300.f * (k % 3));
			const FColumnSample C = W->GetGen().Sample(FMath::FloorToInt(Q.X / VoxelSize), FMath::FloorToInt(Q.Y / VoxelSize));
			if (C.Height <= WaterLevel + 1 || C.CityWeight > 0.f || FMath::Abs(C.Height * VoxelSize - DeadAt.Z) > 9000.f) { continue; }
			OutAt = FVector(Q.X, Q.Y, (C.Height + 1) * VoxelSize + 6.f);
			break;
		}
		return true;
	}
	bool Hero(const AActor* Owner)
	{
		const AEyeSurvivor* P = Cast<AEyeSurvivor>(Owner);
		if (!P || P->GetFaction() != 0 || !P->GetWorld() || !Single(P)) { return false; }
		static const bool bModels = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Modelli/SM_KP_GuscioPetto.SM_KP_GuscioPetto")) != nullptr;
		return bModels;
	}
	void Forget()
	{
		S = FState();
		EyeDeep::Clear();
		EyeTalk::Forget();
		if (!GConfig) { return; }
		GConfig->SetInt(Section, TEXT("StoriaCapitolo"), 1, GGameUserSettingsIni);
		GConfig->SetInt(Section, TEXT("StoriaVersione"), Version, GGameUserSettingsIni);
		for (const TCHAR* K : { TEXT("StoriaPasso"), TEXT("StoriaNastri"), TEXT("StoriaNome"), TEXT("StoriaBraccio"), TEXT("StoriaDaSolo"), TEXT("StoriaArmi") }) { GConfig->SetInt(Section, K, 0, GGameUserSettingsIni); }
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	void Input(AEyeSurvivor* P, FEyeSurvivorInput& In)
	{
		if (!S.bOn || !P) { return; }
		S.Move = In.Move; S.Look = In.Look; S.bUse = In.bUse || S.bUseTest; S.bJump = In.bJumpPressed; S.bUseTest = false;
		S.bAny = In.bJumpPressed || In.bUse || In.bFirePressed;
		if (S.bLock || (EyeTalk::On() && !EyeTalk::OnRadio()))
		{
			FEyeSurvivorInput Q;
			Q.bEscape = In.bEscape;
			In = Q;
			return;
		}
		if (S.bThird) { S.bThird = false; In.bThirdKey = true; }   // solo la prova
		if (S.bWalkTest) { In.Move = FVector2D(0.f, 1.f); S.Move = In.Move; }
		if (S.Lame > 0.f && !S.bArmed) { In.Move *= FMath::Lerp(0.62f, 0.34f, S.Lame); In.bSprint = In.bJump = In.bJumpPressed = In.bCrouch = In.bCrouchPressed = In.bThirdKey = false; }   // con la stampella si va piano
		if (S.bMineUse) { In.bUse = false; }
		const bool bFire = In.bGrenade || S.bQuick;
		S.bQuick = false;
		// quello che questo corpo non ha: classi, poteri degli altri, granate, siringhe, navi da chiamare prima di averne rubata una
		In.bGrenade = In.bAbility = In.bFactionKey = In.bNextPower = In.bMedkit = In.bBuild = In.bShipEditor = false;
		const int32 Turn = In.Scroll;
		In.PowerKey = -1; In.Scroll = 0;
		if (S.Step < EyeAwakening::Fly) { In.bCallShip = false; }
		if (S.Step < EyeAwakening::Free) { In.bMenuMap = false; }
		if (Bare()) { In.bPower = In.bCastPower = In.bFire = In.bFirePressed = In.bAim = In.bReload = In.bKick = In.bKickHeld = false; In.SelectWeapon = -1; return; }
		if (HandOnly())
		{
			// solo il pugno di fuoco: sempre alzato, tutti e due i tasti lanciano
			In.SelectWeapon = -1; In.bPower = In.bReload = false;
			if (!P->IsPowerHand()) { P->SetPowerHand(true); }
			if (bFire) { In.bCastPower = true; }
			return;
		}
		// le armi: il tuo fucile e quelle che hai preso ai Seguaci. 1, 2, 3 nell'ordine, o la rotella
		TArray<int32, TInlineAllocator<8>> Own;
		for (int32 k = 0; k < 8; ++k) { const int32 G = (k + RifleSlot) % 8; if (S.GunsMask & (1 << G)) { Own.Add(G); } }
		const int32 Have = P->GetGunIndex(), At0 = Own.Find(Have);
		if (S.bGive) { In.SelectWeapon = RifleSlot; if (P->IsPowerHand()) { P->SetPowerHand(false); } if (Have == RifleSlot) { S.bGive = false; } }
		else if (S.WantGun >= 0) { In.SelectWeapon = S.WantGun; if (P->IsPowerHand()) { P->SetPowerHand(false); } if (Have == S.WantGun || (S.WantT += 0.02f) > 3.f) { S.WantGun = -1; S.WantT = 0.f; } }
		else if (At0 == INDEX_NONE) { In.SelectWeapon = RifleSlot; }
		else if (In.SelectWeapon >= 0) { const int32 Pick = Own.IsValidIndex(In.SelectWeapon) ? Own[In.SelectWeapon] : Have; In.SelectWeapon = Pick != Have || P->IsPowerHand() ? Pick : -1; }
		else if (Turn != 0 && Own.Num() > 1) { In.SelectWeapon = Own[(At0 + (Turn > 0 ? 1 : Own.Num() - 1)) % Own.Num()]; }
		if (!S.bHand) { In.bPower = In.bCastPower = false; if (P->IsPowerHand()) { P->SetPowerHand(false); } }   // il braccio l'hai rifiutato
		if (bFire && S.bHand && !P->IsRiding() && !P->GetDriving()) { P->StoryCast(); }
	}

	void Tick(AEyeSurvivor* P, float Dt)
	{
		if (!P || !P->GetWorld() || !P->IsReady()) { return; }
		if (S.World.Get() != P->GetWorld()) { S = FState(); S.World = P->GetWorld(); EyeTalk::Stop(); EyeDeep::Clear(); }   // un altro mondo: la citta' di sotto c'e' solo in campagna
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P);
		if (!W) { return; }
		Dt = FMath::Min(Dt, 0.1f);
		S.Clock += Dt;
		if (!S.bAsked)
		{
			if (S.Clock < 0.3f) { return; }
			S.bAsked = true;
			if (!Wanted(P, WantSt)) { return; }
			if (!EyeAwakening::FindPlace(W, P->GetBirthPoint())) { UE_LOG(LogTemp, Warning, TEXT("EyeStoria: nessun posto per la citta' sepolta")); return; }
			S.bOn = true; S.Chapter = 1; S.Step = EyeAwakening::Load; S.T = 0.f; DeadAt = FVector::ZeroVector;
			EyeTalk::GAuto = Test();
		}
		static bool bKept = false;   // e' la storia che ti protegge adesso
		if (!S.bOn) { if (bKept) { bKept = false; P->bGodMode = false; } return; }
		P->StoryKit(S.bHand);
		S.T += Dt; S.BootT += Dt; S.LineT += Dt; if (S.TitleT >= 0.f) { S.TitleT += Dt; }
		S.White = FMath::Max(0.f, S.White - Dt * 1.6f);
		S.Bars = FMath::FInterpTo(S.Bars, S.Screen == EScreen::Film ? 1.f : 0.f, Dt, 5.f);
		S.Prompt.Reset(); S.bMineUse = false; S.Zoom = 0.f;
		if (!S.bPromptOn) { S.PromptK = 0.f; }
		S.bPromptOn = false;
		if (S.Lines.Num() && S.LineT > S.Lines[0].Sec) { S.Lines.RemoveAt(0); S.LineT = 0.f; }
		if (AEyeBepe* B = S.Bepe.Get(); B && (!EyeTalk::On() || EyeTalk::OnRadio())) { B->Speak(S.Lines.Num() && S.Lines[0].Who == TEXT("B-E-P-E") && S.LineT < S.Lines[0].Text.Len() * 0.05f); }
		if (AEyeTerraDirector* D = AEyeTerraDirector::Get(P)) { D->bSpawning = S.Step >= EyeAwakening::Free; }   // prima ci sono solo i nemici della storia

		if (S.Step == EyeAwakening::Load && !S.bBuilt) { Load(P, W, WantSt); return; }
		if (P->IsDead()) { if (!S.bWasDead) { S.bWasDead = true; DeadAt = P->GetActorLocation(); S.Lines.Reset(); } return; }
		if (S.bWasDead)
		{
			// la coscienza salta in un altro rottame, e B-E-P-E ci rimonta il braccio
			S.bWasDead = false;
			S.White = 1.f; S.T = 0.f;
			if (S.Step < EyeAwakening::Free) { EyeAwakening::Resume(P); } else { S.bGive = true; }
			Quiet();
			Say(TEXT(""), TEXT("UN ALTRO CORPO. UN ALTRO ME."), 2.6f);
			Say(TEXT("B-E-P-E"), TEXT("PRESO! STAVI CADENDO DI NUOVO NEL MURO. NON FARLO PIU'."), 3.6f);
		}
		// finche' non sei padrone del corpo (schermo nero, telecamere, risveglio, dialoghi) niente ti puo' uccidere
		const bool bKeep = Test() || S.bLock || S.Screen != EScreen::None || (EyeTalk::On() && !EyeTalk::OnRadio());
		if (bKeep || bKept) { P->bGodMode = bKeep; bKept = bKeep; if (bKeep && !Test() && S.Step < EyeAwakening::Hall) { P->Heal(100.f); } }
		P->AddPowerEnergy(Dt * 7.f);   // niente siringhe qui: il braccio si ricarica da solo
		if (Test()) { EyeAwakening::Play(P, W); if (S.bThrust) { if (AEyeWingShip* Sh = AEyeWingShip::Mine(P); Sh && P->IsRiding()) { Sh->DebugFly(FVector(-1500.f, -200.f, 1700.f)); } } }
		EyeAwakening::Tick(P, W, Dt);
		Companion(P, W, Dt);
	}

	bool GetGoal(FVector& Out) { return S.bOn && !S.bLock && S.bBuilt && EyeAwakening::Goal(Out); }

	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar)
	{
		Out.Reset();
		OutBar = -1.f;
		if (!S.bOn || !P || S.Screen != EScreen::None) { return false; }
		OutTitle = S.Step >= EyeAwakening::Free ? TEXT("DI NESSUNO") : (S.Step >= EyeAwakening::Base ? TEXT("LA SUPERFICIE") : (S.Step >= EyeAwakening::City ? TEXT("LA CITTA' DI SOTTO") : TEXT("ACCENSIONE")));
		EyeAwakening::Panel(Out, OutBar);
		return Out.Num() > 0;
	}
}

// ----------------------------------------------------------------------
// Quello che il giocatore ha in campagna, e la navetta posata dalla storia
// ----------------------------------------------------------------------
void AEyeSurvivor::StoryKit(bool bArm)
{
	const uint32 Want = bArm ? 1u << EyeItems::P_Fire : 0u;
	if (PowersOwned != Want)
	{
		PowersOwned = Want;
		for (int32& Q : Equipped) { Q = EyeItems::P_Fire; }
		CurrentPower = EyeItems::P_Fire;
		bPowersDirty = false;
		if (bArm) { LostLimbs &= ~EyeLimb::ArmL; LimbHealth[0] = 45.f; }
		else { bPowerHand = false; }
		Guns[EyeStory::RifleSlot].Name = TEXT("FUCILE");
		RefreshViewModel();
	}
	if (!bArm && !(LostLimbs & EyeLimb::ArmL)) { LostLimbs |= EyeLimb::ArmL; RefreshViewModel(); }
	// le armi: solo il fucile, e quelle prese ai Seguaci (coi loro colpi, la prima volta)
	for (int32 k = 0; k < (int32)UE_ARRAY_COUNT(Guns); ++k)
	{
		const bool bMine = k < 8 && (EyeStory::S.GunsMask & (1 << k)) != 0;
		if (bMine && !(EyeStory::S.GunsLoaded & (1 << k))) { EyeStory::S.GunsLoaded |= 1 << k; Guns[k].Ammo = Guns[k].Mag; Guns[k].Reserve = FMath::Max(Guns[k].Reserve, Guns[k].Mag * 3); }
		Guns[k].bOwned = bMine;
	}
}

void AEyeSurvivor::StoryCast()
{
	if (!bPowerHand) { SetPowerHand(true); PadCast = 0.7f; }
	In.bCastPower = true;
}

USceneComponent* AEyeSurvivor::StoryRifle(AActor* On, const FTransform& Where)
{
	USceneComponent* Model = Guns[EyeStory::S.CopyGun].Model;
	if (!On || !Model) { return nullptr; }
	USceneComponent* Base = NewObject<USceneComponent>(On);
	Base->SetupAttachment(On->GetRootComponent());
	Base->SetAbsolute(true, true, true);
	Base->RegisterComponent();
	Base->SetWorldTransform(Where);
	// i pezzi dell'arma, nella posa in cui stanno fra loro (l'arma nello zaino dorme: si leggono le posizioni, non i mondi)
	// nelle scene tutta la vista e' nascosta (PutAwayView): li' i pezzi che non si vedono mai sono quelli col segno
	const bool bAway = ViewRoot && ViewRoot->bHiddenInGame;
	auto Unseen = [bAway](const USceneComponent* C) { return bAway ? C->ComponentHasTag(TEXT("EyeEraNascosto")) || C->ComponentHasTag(TEXT("EyeVecchiaScatola")) : (bool)C->bHiddenInGame; };
	int32 Parts = 0;
	TFunction<void(USceneComponent*, const FTransform&)> Copy = [&](USceneComponent* K, const FTransform& Rel)
	{
		if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(K); M && M->GetStaticMesh() && !Unseen(M))
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(On);
			C->SetStaticMesh(M->GetStaticMesh());
			C->SetupAttachment(Base);
			C->SetRelativeTransform(Rel);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			for (int32 i = 0; i < M->GetNumMaterials(); ++i) { C->SetMaterial(i, M->GetMaterial(i)); }
			const TArray<float>& D = M->GetCustomPrimitiveData().Data;
			for (int32 i = 0; i < D.Num(); ++i) { C->SetCustomPrimitiveDataFloat(i, D[i]); }
			C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
			C->RegisterComponent(); ++Parts;
		}
		for (USceneComponent* Kid : K->GetAttachChildren()) { if (Kid) { Copy(Kid, Kid->GetRelativeTransform() * Rel); } }
	};
	Copy(Model, FTransform::Identity);
	UE_LOG(LogTemp, Display, TEXT("EyeRisveglio: arma %d per terra, %d pezzi"), EyeStory::S.CopyGun, Parts);
	return Base;
}

AEyeWingShip* AEyeWingShip::ParkForStory(AEyeSurvivor* By, const FVector& Feet, float Yaw)
{
	if (!By) { return nullptr; }
	AEyeWingShip* W = Mine(By);
	if (!W) { W = Spawn(By->GetWorld(), Feet, Yaw, true, EyeNet::LocalPlayerId(By), 0); }
	if (!W || W->bPiloted) { return W; }
	W->TakeOff();
	W->Dock = W->DockGoal = -1; W->DeckPhase = 0; W->bComing = W->bAutoLand = W->bLanding = false;
	W->Rot = FRotator(0.f, Yaw, 0.f);
	int32 MinZ = INT_MAX;
	for (const FIntVector& L : W->LocalCols) { MinZ = FMath::Min(MinZ, L.Z); }
	W->Pos = Feet + FVector(0.f, 0.f, (CenterLocal().Z - MinZ) * VoxelSize);
	W->Settle(nullptr);
	W->ApplyTransform();
	return W;
}

// ----------------------------------------------------------------------
// Lo schermo: il nero dell'avvio, le telecamere, le palpebre, i sottotitoli, i titoli
// ----------------------------------------------------------------------
bool AEyeTerraHUD::DrawStory(AEyeSurvivor* P)
{
	using namespace EyeStory;
	FState& St = EyeStory::S;
	if (!St.bOn) { return false; }
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	const FLinearColor Ice(0.62f, 0.95f, 1.f), Dim(0.35f, 0.55f, 0.6f);
	const bool bBlink = FMath::Fmod(St.Clock, 1.f) < 0.55f;
	// una sfumatura nera che parte da Y e va in su (-1) o in giu' (1)
	auto Shade = [&](float Y, float Dir, float Tall)
	{
		// righe intere di due punti, attaccate e mai una sopra l'altra: se no si vedono le strisce
		const int32 N = FMath::Max(1, FMath::RoundToInt(Tall * 0.5f)), Y0 = Dir > 0.f ? FMath::CeilToInt(Y) : FMath::FloorToInt(Y);
		for (int32 k = 0; k < N; ++k) { const float A = FMath::Square(1.f - (k + 0.5f) / N); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, (float)(Dir > 0.f ? Y0 + k * 2 : Y0 - (k + 1) * 2), W, 2.f); }
	};
	auto Boot = [&](float X, float Y, float Sc, float Row)
	{
		for (int32 i = 0; i < St.Boot.Num(); ++i)
		{
			const bool bLast = i == St.Boot.Num() - 1;
			const int32 N = bLast ? FMath::Min(St.Boot[i].Len(), FMath::FloorToInt(St.BootT * 60.f)) : St.Boot[i].Len();
			Text(St.Boot[i].Left(N), X, Y, bLast ? Ice : Dim, Sc);
			if (bLast && bBlink) { DrawRect(Ice, X + TextWidth(St.Boot[i].Left(N), Sc) + 6.f * U, Y + 5.f * U, 12.f * U, 30.f * Sc); }
			Y += Row;
		}
	};
	switch (St.Screen)
	{
	case EScreen::Black:
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, 0.f, W, H);
		if (St.Boot.Num()) { Boot(W * 0.16f, H * 0.20f, 1.05f * U, 60.f * U); }
		else if (bBlink) { DrawRect(Ice, W * 0.16f, H * 0.20f, 16.f * U, 32.f * U); }
		break;
	case EScreen::Camera:
	{
		DrawRect(FLinearColor(0.02f, 0.10f, 0.11f, 0.20f), 0.f, 0.f, W, H);
		const float Row = 4.f * FMath::Max(1.f, U);
		for (float y = FMath::Fmod(St.Clock * 9.f, Row); y < H; y += Row) { DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.17f), 0.f, y, W, Row * 0.45f); }
		const float Band = FMath::Fmod(St.Clock * 0.17f, 1.3f) * H;
		DrawRect(FLinearColor(0.6f, 0.9f, 1.f, 0.035f), 0.f, Band - 90.f * U, W, 90.f * U);
		for (int32 k = 0; k < 6; ++k) { const float A = 0.10f, D = (6 - k) * 20.f * U; DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, 0.f, W, D); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, H - D, W, D); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, 0.f, D * 1.5f, H); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), W - D * 1.5f, 0.f, D * 1.5f, H); }
		const float M = 54.f * U, L = 60.f * U, Th = 3.f * U;
		for (int32 k = 0; k < 4; ++k) { const float X = k % 2 ? W - M : M, Y = k / 2 ? H - M : M; DrawRect(Ice, k % 2 ? X - L : X, Y, L, Th); DrawRect(Ice, X, k / 2 ? Y - L : Y, Th, L); }
		if (bBlink) { DrawRect(FLinearColor(1.f, 0.12f, 0.08f), M + 24.f * U, M + 25.f * U, 16.f * U, 16.f * U); }
		Text(TEXT("REC"), M + 50.f * U, M + 16.f * U, FLinearColor(1.f, 0.4f, 0.35f), 0.7f * U);
		Text(St.CamName, W * 0.5f, M + 16.f * U, Ice, 0.7f * U, true);
		{ const FString Tm = TEXT("ORA: ERRORE"); Text(Tm, W - M - 24.f * U - TextWidth(Tm, 0.6f * U), M + 18.f * U, Dim, 0.6f * U); }
		Text(TEXT("A   D   CAMBIA TELECAMERA        MOUSE   GUARDATI INTORNO"), W * 0.5f, H - M - 44.f * U, Dim, 0.56f * U, true);
		break;
	}
	case EScreen::Eyes:
	{
		const float Lid = FMath::Clamp(St.Lids, 0.f, 1.f) * H * 0.52f;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, 0.f, W, Lid); DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, H - Lid, W, Lid);
		if (Lid > 1.f) { Shade(Lid, 1.f, 110.f * U); Shade(H - Lid, -1.f, 110.f * U); }   // l'ombra delle ciglia: solo finche' l'occhio si apre
		Boot(W * 0.06f, H * 0.16f, 0.8f * U, 44.f * U);
		break;
	}
	case EScreen::Talk:
	{
		// le bande del cinema, la frase che si scrive, le risposte
		const EyeTalk::FView& V = EyeTalk::View();
		if (!EyeTalk::On()) { break; }
		const float K = FMath::SmoothStep(0.f, 1.f, V.Bars), Ask = V.Rows.Num() ? FMath::SmoothStep(0.f, 0.3f, V.RowsT) : 0.f;
		const float RowH = 44.f * U, Need = 140.f * U + V.Rows.Num() * RowH;
		const float Top = H * 0.085f * K, Low = FMath::Lerp(H * 0.17f, FMath::Max(H * 0.17f, Need), Ask) * K;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, 0.f, W, Top);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, H - Low, W, Low);
		Shade(H - Low, -1.f, 120.f * U);
		if (V.Text.IsEmpty()) { break; }
		const float X0 = W * 0.5f - 640.f * U, Sc = 0.98f * U, Max = 1260.f * U;
		float Y = H - Low + 12.f * U;
		DrawRect(V.C, X0, Y + 4.f * U, 4.f * U, 26.f * U);
		Text(V.Who, X0 + 16.f * U, Y, V.C, 0.66f * U);
		Y += 36.f * U;
		{
			// si va a capo sulla frase intera, cosi' le parole non saltano mentre si scrive
			TArray<FString> Words, Rows;
			V.Text.ParseIntoArray(Words, TEXT(" "));
			FString R;
			for (const FString& Q : Words) { const FString Try = R.IsEmpty() ? Q : R + TEXT(" ") + Q; if (TextWidth(Try, Sc) > Max && !R.IsEmpty()) { Rows.Add(R); R = Q; } else { R = Try; } }
			if (!R.IsEmpty()) { Rows.Add(R); }
			int32 Left = V.Shown;
			for (const FString& Q : Rows) { Text(Q.Left(FMath::Max(0, Left)), X0 + 16.f * U, Y, Ask > 0.f ? FLinearColor(0.62f, 0.62f, 0.60f) : FLinearColor(0.97f, 0.96f, 0.92f), Sc); Left -= Q.Len() + 1; Y += 43.f * U; }
		}
		if (V.bWait && bBlink && !V.Rows.Num()) { Text(TEXT("F"), X0 + Max + 6.f * U, H - 46.f * U, V.C, 0.6f * U); }
		Y = H - V.Rows.Num() * RowH - 16.f * U;
		for (int32 k = 0; k < V.Rows.Num(); ++k)
		{
			const EyeTalk::FRow& Q = V.Rows[k];
			const float A = FMath::Clamp((V.RowsT - 0.24f - k * 0.05f) * 6.f, 0.f, 1.f);   // prima la banda si allarga, poi arrivano le risposte
			const bool bPick = k == V.Pick;
			const FLinearColor Ink = bPick ? FLinearColor(1.f, 1.f, 1.f, A) : (Q.bAsked ? FLinearColor(0.36f, 0.40f, 0.42f, A) : FLinearColor(0.70f, 0.76f, 0.78f, A));
			if (bPick) { DrawRect(FLinearColor(0.48f, 1.f, 0.78f, 0.16f * A), X0, Y, Max + 16.f * U, RowH - 4.f * U); DrawRect(FLinearColor(0.48f, 1.f, 0.78f, A), X0, Y, 4.f * U, RowH - 4.f * U); }
			float X = X0 + 18.f * U + (1.f - A) * 26.f * U;
			Text(FString::FromInt(k + 1), X, Y + 3.f * U, FLinearColor(0.48f, 1.f, 0.78f, A * (bPick ? 1.f : 0.6f)), 0.78f * U);
			X += 40.f * U;
			if (!Q.Tag.IsEmpty()) { Text(Q.Tag, X, Y + 3.f * U, Q.Tag == TEXT("[ATTACCA]") ? FLinearColor(1.f, 0.32f, 0.22f, A) : FLinearColor(1.f, 0.80f, 0.36f, A), 0.78f * U); X += TextWidth(Q.Tag, 0.78f * U) + 14.f * U; }
			Text(Q.Text, X, Y + 3.f * U, Ink, 0.78f * U);
			Y += RowH;
		}
		break;
	}
	default: break;
	}
	// le bande del cinema nelle riprese, e come si saltano
	if (St.Bars > 0.01f && St.Screen != EScreen::Talk)
	{
		const float Hb = H * 0.115f * FMath::SmoothStep(0.f, 1.f, St.Bars);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, 0.f, W, Hb); DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, H - Hb, W, Hb);
		if (St.Skip > 0.01f) { const FString Sk = TEXT("SPAZIO   SALTA"); const float Wd = TextWidth(Sk, 0.6f * U), X = W - Wd - 60.f * U, Y = H - Hb + 22.f * U; Text(Sk, X, Y, Dim, 0.6f * U); DrawRect(Ice, X, Y + 32.f * U, Wd * St.Skip, 3.f * U); }
	}
	// la radio: chi parla sta in alto a sinistra, si risponde coi numeri senza lasciare i comandi
	if (EyeTalk::OnRadio())
	{
		const EyeTalk::FView& V = EyeTalk::View();
		const float X0 = W * 0.045f, Sc = 0.74f * U, Max = 720.f * U;
		float Y = H * 0.30f;
		TArray<FString> Words, Rows;
		V.Text.ParseIntoArray(Words, TEXT(" "));
		FString R;
		for (const FString& Q : Words) { const FString Try = R.IsEmpty() ? Q : R + TEXT(" ") + Q; if (TextWidth(Try, Sc) > Max && !R.IsEmpty()) { Rows.Add(R); R = Q; } else { R = Try; } }
		if (!R.IsEmpty()) { Rows.Add(R); }
		const float Hh = 54.f * U + Rows.Num() * 34.f * U + (V.Rows.Num() ? 14.f * U + V.Rows.Num() * 36.f * U : 0.f);
		DrawRect(FLinearColor(0.f, 0.02f, 0.03f, 0.66f), X0 - 18.f * U, Y - 12.f * U, Max + 60.f * U, Hh);
		DrawRect(V.C, X0 - 18.f * U, Y - 12.f * U, 4.f * U, Hh);
		Text(V.Who, X0, Y, V.C, 0.56f * U);
		// la voce che si muove
		for (int32 k = 0; k < 14; ++k) { const float A = V.Rows.Num() ? 2.f : 3.f + 15.f * FMath::Abs(FMath::PerlinNoise1D(St.Clock * 7.f + k * 1.7f)); DrawRect(V.C, X0 + Max - 90.f * U + k * 7.f * U, Y + 14.f * U - A * 0.5f * U, 3.f * U, A * U); }
		Y += 34.f * U;
		int32 Left = V.Shown;
		for (const FString& Q : Rows) { Text(Q.Left(FMath::Max(0, Left)), X0, Y, V.Rows.Num() ? FLinearColor(0.62f, 0.62f, 0.60f) : FLinearColor(0.97f, 0.96f, 0.92f), Sc); Left -= Q.Len() + 1; Y += 34.f * U; }
		if (V.Rows.Num()) { Y += 10.f * U; }
		for (int32 k = 0; k < V.Rows.Num(); ++k)
		{
			const float A = FMath::Clamp((V.RowsT - k * 0.06f) * 6.f, 0.f, 1.f);
			Text(FString::FromInt(k + 1), X0, Y, FLinearColor(0.48f, 1.f, 0.78f, A), Sc);
			Text(V.Rows[k].Text, X0 + 34.f * U, Y, V.Rows[k].bAsked ? FLinearColor(0.36f, 0.40f, 0.42f, A) : FLinearColor(0.82f, 0.88f, 0.9f, A), Sc);
			Y += 36.f * U;
		}
	}
	if (St.White > 0.01f)
	{
		DrawRect(FLinearColor(0.72f, 0.95f, 1.f, St.White * 0.85f), 0.f, 0.f, W, H);
		for (int32 k = 0; k < 26; ++k) { const float Y = FMath::FRand() * H; DrawRect(FLinearColor(1.f, 1.f, 1.f, St.White * FMath::FRand() * 0.6f), 0.f, Y, W, FMath::FRandRange(1.f, 9.f) * U); }
	}
	// il titolo del capitolo
	if (St.TitleT >= 0.f && St.TitleT < 6.5f)
	{
		const float A = FMath::Clamp(St.TitleT / 0.8f, 0.f, 1.f) * FMath::Clamp((6.5f - St.TitleT) / 1.2f, 0.f, 1.f), Wd = W * 0.24f * FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(St.TitleT / 1.6f, 0.f, 1.f), 3.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.42f * A), 0.f, H * 0.30f, W, 168.f * U);
		Text(St.Title, W * 0.5f, H * 0.30f + 20.f * U, FLinearColor(1.f, 0.93f, 0.8f, A), 1.9f * U, true);
		DrawRect(FLinearColor(1.f, 0.3f, 0.18f, A), W * 0.5f - Wd, H * 0.30f + 104.f * U, Wd * 2.f, 3.f * U);
		Text(St.Sub, W * 0.5f, H * 0.30f + 116.f * U, FLinearColor(0.85f, 0.85f, 0.85f, A), 0.6f * U, true);
	}
	// le frasi
	if (St.Lines.Num())
	{
		const FLine& L = St.Lines[0];
		const float Sc = 0.88f * U, Max = W * 0.60f, A = FMath::Clamp(St.LineT * 5.f, 0.f, 1.f);
		TArray<FString> Rows;
		{
			TArray<FString> Words;
			L.Text.ParseIntoArray(Words, TEXT(" "));
			FString R;
			for (const FString& Q : Words) { const FString Try = R.IsEmpty() ? Q : R + TEXT(" ") + Q; if (TextWidth(Try, Sc) > Max && !R.IsEmpty()) { Rows.Add(R); R = Q; } else { R = Try; } }
			if (!R.IsEmpty()) { Rows.Add(R); }
		}
		float Wd = L.Who.IsEmpty() ? 0.f : TextWidth(L.Who, 0.58f * U);
		for (const FString& R : Rows) { Wd = FMath::Max(Wd, TextWidth(R, Sc)); }
		const float Hh = (L.Who.IsEmpty() ? 14.f : 42.f) * U + Rows.Num() * 40.f * U, Y0 = H * (St.Screen == EScreen::Camera ? 0.885f : (St.Screen == EScreen::Film ? 0.865f : 0.80f)) - Hh;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f * A), W * 0.5f - Wd * 0.5f - 24.f * U, Y0, Wd + 48.f * U, Hh);
		DrawRect(FLinearColor(L.C.R, L.C.G, L.C.B, A), W * 0.5f - Wd * 0.5f - 24.f * U, Y0, 3.f * U, Hh);
		float Y = Y0 + 5.f * U;
		if (!L.Who.IsEmpty()) { Text(L.Who, W * 0.5f, Y, L.C, 0.58f * U, true); Y += 28.f * U; }
		for (const FString& R : Rows) { Text(R, W * 0.5f, Y, L.Who.IsEmpty() ? L.C : FLinearColor(0.95f, 0.93f, 0.88f), Sc, true); Y += 40.f * U; }
	}
	// il tasto
	if (!St.Prompt.IsEmpty())
	{
		const float Sc = 0.80f * U, Wd = TextWidth(St.Prompt, Sc), Y = H * 0.56f;
		DrawRect(FLinearColor(0.f, 0.02f, 0.03f, 0.72f), W * 0.5f - Wd * 0.5f - 22.f * U, Y, Wd + 44.f * U, 44.f * U);
		Text(St.Prompt, W * 0.5f, Y + 7.f * U, Ice, Sc, true);
		if (St.PromptK > 0.f) { DrawRect(Ice, W * 0.5f - Wd * 0.5f - 22.f * U, Y + 41.f * U, (Wd + 44.f * U) * St.PromptK, 4.f * U); }
	}
	return St.Screen != EScreen::None;
}
