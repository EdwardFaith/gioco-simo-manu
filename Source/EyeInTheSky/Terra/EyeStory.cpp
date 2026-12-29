// EYE IN THE SKY - (Claude di Manu) LA CAMPAGNA A CAPITOLI (EyeStory.h): la tabella, i salvataggi, le frasi, lo schermo, i capitoli 2 e 3.
// Il capitolo 1 sta in Terra/EyeAwakening.cpp.
#include "Terra/EyeStory.h"
#include "Terra/EyeStoryKit.h"
#include "Terra/EyeFrontline.h"
#include "Terra/EyeReward.h"
#include "Terra/EyeSfx.h"
#include "Terra/EyeSurvivor.h"
#include "Terra/EyeTerraDirector.h"
#include "Terra/EyeTerraEnemy.h"
#include "Terra/EyeTerraFX.h"
#include "Terra/EyeTerraGen.h"
#include "Terra/EyeVoxelWorld.h"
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

UStaticMeshComponent* AEyeStoryProps::Put(const TCHAR* Model, const FVector& At, const FRotator& Rot, const FVector& Scale, const FIntVector& Min, const FIntVector& Num, uint8 Under)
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

UPointLightComponent* AEyeStoryProps::Light(const FVector& At, const FLinearColor& C, float Power, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(RootComponent);
	L->SetUsingAbsoluteLocation(true);
	L->SetWorldLocation(At);
	L->SetLightColor(C);
	L->SetIntensity(Power);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->MaxDrawDistance = 9000.f; L->MaxDistanceFadeRange = 1500.f;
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
		bool bHole = false;
		for (int32 x = 0; x < P.Num.X && !bHole; ++x) for (int32 y = 0; y < P.Num.Y && !bHole; ++y) for (int32 z = 0; z < P.Num.Z && !bHole; ++z) { bHole = (W->GetVoxel(O + P.Min + FIntVector(x, y, z)) & 0x7F) != HiddenHull; }
		if (!bHole) { continue; }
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
		constexpr int32 Built = 3;   // i capitoli gia' giocabili
		struct FChapter { const TCHAR* Name; const TCHAR* What; };
		const FChapter GChapters[8] = { { TEXT(""), TEXT("") },
			{ TEXT("ACCENSIONE"), TEXT("SVEGLIATI") }, { TEXT("SOLDATO"), TEXT("COMBATTI PER L'OCCHIO") }, { TEXT("DISERTORE"), TEXT("TIENI QUELLO CHE HAI PRESO") }, { TEXT("IL NIDO"), TEXT("ENTRA NELLA MENTE DI UNA REGINA FNORD") },
			{ TEXT("LA FLOTTA"), TEXT("PORTA LA GUERRA NELLO SPAZIO") }, { TEXT("GLI ARCHIVI"), TEXT("SCOPRI CHI HA COMINCIATO") }, { TEXT("LA PORTA"), TEXT("DOVE SONO ANDATI TUTTI") } };
		const TCHAR* Section = TEXT("EyeInTheSky");

		int32 Saved(const TCHAR* Key) { int32 V = 0; if (GConfig) { GConfig->GetInt(Section, Key, V, GGameUserSettingsIni); } return V; }
		void Save(int32 Chapter, int32 Step)
		{
			if (Test() || !GConfig) { return; }
			GConfig->SetInt(Section, TEXT("StoriaCapitolo"), Chapter, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaPasso"), Step, GGameUserSettingsIni);
			GConfig->SetInt(Section, TEXT("StoriaNastri"), S.Tapes, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		int32 From() { static const int32 V = []() { int32 K = 0; FParse::Value(FCommandLine::Get(), TEXT("EyeStoriaDa="), K); return K; }(); return V; }

		bool Single(const UObject* Ctx) { return !EyeNet::IsNet(Ctx) && !EyeFrontline::On(Ctx); }
		/** Da dove si parte: 0 la storia non c'e' (partita vecchia, altra fazione, finita). */
		int32 Wanted(const AEyeSurvivor* P, int32& Step)
		{
			Step = 0;
			if (!Single(P) || P->GetFaction() != 0) { return 0; }
			if (Test() || From() > 0) { Step = From() % 100; return FMath::Clamp(From() / 100, 1, Built); }
			if (FParse::Param(FCommandLine::Get(), TEXT("nomenu"))) { return 0; }
			const int32 Ch = Saved(TEXT("StoriaCapitolo"));
			if (Ch == 0) { return Saved(TEXT("TutorialStep")) > 0 || Saved(TEXT("FactionPoints")) > 0 ? 0 : 1; }   // chi giocava gia' non viene spostato
			Step = Saved(TEXT("StoriaPasso"));
			S.Tapes = (uint8)Saved(TEXT("StoriaNastri"));
			return Ch <= Built ? Ch : 0;
		}

		bool HeldF(const AEyeSurvivor* P)
		{
			const APlayerController* PC = Cast<APlayerController>(P->GetController());
			return PC && PC->IsInputKeyDown(EKeys::F);
		}

		// ---- l'avamposto della campana, fuori dall'ascensore ----
		constexpr int32 PostX = 286, PostR = 13, LineX = 214;
		int32 PostZ = 0;   // il pavimento, in blocchi da C
		FVector Ground(const AEyeVoxelWorld* W, float X, float Y) { FVector P = At(X, Y); P.Z = (W->GetGen().Sample(FMath::FloorToInt(P.X / VoxelSize), FMath::FloorToInt(P.Y / VoxelSize)).Height + 0.2) * VoxelSize; P.Z = FMath::Max(P.Z, (double)W->GroundNear(P, 260.f) + 4.0); return P; }
		FVector Mast() { return At(PostX, 0.f, PostZ + 1.f); }
		void Flag(AEyeVoxelWorld* W, uint8 T) { EyeNet::FApplyScope Here; for (int32 y = 1; y <= 6; ++y) for (int32 z = 11; z <= 14; ++z) { Put(W, PostX, y, PostZ + z, T); } }
		void BuildPost(AEyeVoxelWorld* W)
		{
			EyeNet::FApplyScope Here;
			FRandomStream R(77);
			const FGenerator& G = W->GetGen();
			PostZ = G.Sample(S.C.X + PostX, S.C.Y).Height - S.C.Z;
			for (int32 x = -PostR; x <= PostR; ++x) for (int32 y = -PostR; y <= PostR; ++y)
			{
				const int32 X = PostX + x, H = G.Sample(S.C.X + X, S.C.Y + y).Height - S.C.Z, E = FMath::Max(FMath::Abs(x), FMath::Abs(y));
				for (int32 z = FMath::Min(H, PostZ) - 1; z < PostZ; ++z) { Put(W, X, y, z, z == PostZ - 1 ? (R.FRand() < 0.75f ? (uint8)Concrete : (uint8)Rubble) : (uint8)Dirt); }
				for (int32 z = PostZ; z < FMath::Max(H + 1, PostZ + 17); ++z) { Put(W, X, y, z, 0); }
				// il muro rotto, col varco verso di noi e uno dietro
				if (E == PostR && FMath::Abs(y) > 2) { const int32 Hw = 3 + R.RandRange(-2, 1); for (int32 z = 0; z < Hw; ++z) { const float Q = R.FRand(); Put(W, X, y, PostZ + z, Q < 0.5f ? (uint8)ScrapWall : (Q < 0.85f ? (uint8)ConcreteDark : (uint8)RustMetal)); } }
				if (E == PostR - 2 && FMath::Abs(y) > 4 && (x + y) % 5 != 0) { Put(W, X, y, PostZ, Cloth); }
			}
			// la torre della campana: quattro gambe di marmo antico, la campana d'oro
			for (int32 sx : { -1, 1 }) for (int32 sy : { -1, 1 }) { for (int32 z = 0; z < 13; ++z) { for (int32 k = 0; k < 2; ++k) { Put(W, PostX - 7 + sx * 3, sy * 3 - (k ? sy : 0), PostZ + z, z % 5 == 4 ? (uint8)MarbleGold : (uint8)MarbleOld); } } }
			for (int32 x = -4; x <= 4; ++x) for (int32 y = -4; y <= 4; ++y) { if (R.FRand() < 0.93f) { Put(W, PostX - 7 + x, y, PostZ + 13, MarbleOld); } if (FMath::Max(FMath::Abs(x), FMath::Abs(y)) <= 2) { Put(W, PostX - 7 + x, y, PostZ + 14, MarbleGold); } }
			for (int32 z = 7; z <= 12; ++z) { const float Ra = z >= 12 ? 0.8f : (z >= 9 ? 1.6f : 2.3f); for (int32 x = -2; x <= 2; ++x) for (int32 y = -2; y <= 2; ++y) { const float D = FVector2D(x, y).Size(); if (D <= Ra && (z >= 11 || D > Ra - 1.1f)) { Put(W, PostX - 7 + x, y, PostZ + z, HaloGold); } } }
			// l'asta, coi colori di chi lo tiene oggi
			for (int32 z = 0; z < 15; ++z) { Put(W, PostX, 0, PostZ + z, Steel); }
			for (int32 x = -1; x <= 1; ++x) for (int32 y = -1; y <= 1; ++y) { if (x || y) { Put(W, PostX + x, y, PostZ, ConcreteDark); } }
			for (int32 k = 0; k < 9; ++k) { const int32 x = R.RandRange(-PostR + 3, PostR - 3), y = (k % 2 ? 1 : -1) * R.RandRange(6, 10); Put(W, PostX + x, y, PostZ, Crate); if (k % 3 == 0) { Put(W, PostX + x, y, PostZ + 1, Crate); } }
			// la nostra trincea: sacchi, un camminamento, un relitto
			for (int32 y = -18; y <= 18; ++y)
			{
				if (FMath::Abs(y) <= 1) { continue; }
				const int32 H = G.Sample(S.C.X + LineX, S.C.Y + y).Height - S.C.Z;
				for (int32 x = -2; x <= 1; ++x) { const int32 Hh = G.Sample(S.C.X + LineX + x, S.C.Y + y).Height - S.C.Z; for (int32 z = FMath::Min(H, Hh) - 2; z < Hh + 3; ++z) { Put(W, LineX + x, y, z, z < H - 2 ? (uint8)Dirt : (uint8)0); } }
				for (int32 z = 0; z < 2; ++z) { if ((y + z) % 6 != 0) { Put(W, LineX + 2, y, G.Sample(S.C.X + LineX + 2, S.C.Y + y).Height - S.C.Z + z, Cloth); } }
			}
			Flag(W, HaloGold);
			S.bPost = true;
			UE_LOG(LogTemp, Display, TEXT("EyeStoria: l'avamposto della campana a quota %d"), PostZ + S.C.Z);
		}

		// ---- i soldati dei capitoli 2 e 3 ----
		float SpawnT = 0.f;
		int32 Killed = 0;
		void Foes(AEyeSurvivor* P, AEyeVoxelWorld* W, int32 Num, float X, bool bRush)
		{
			for (int32 k = 0; k < Num; ++k)
			{
				const float Y = (k % 2 ? 1.f : -1.f) * (2.f + 2.6f * k);
				if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Ground(W, X + FMath::FRandRange(-3.f, 3.f), Y), 1)) { E->SetPost(bRush ? Mast() + FVector(0.f, Y * 20.f, 0.f) : Ground(W, X - 9.f, Y), 180.f, false, bRush); S.Foes.Add(E); }
			}
		}
		void Friends(AEyeSurvivor* P, AEyeVoxelWorld* W, int32 Num, float X, float To)
		{
			for (int32 k = 0; k < Num; ++k)
			{
				const float Y = (k % 2 ? 1.f : -1.f) * (3.f + 2.4f * k);
				if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Ground(W, X, Y), 0)) { E->SetPost(Ground(W, To, Y), 0.f, false, true); S.Pals.Add(E); }
			}
		}
		void Sound(const AEyeSurvivor* P, const TCHAR* N, float V = 1.f, float Pt = 1.f) { if (UEyeSfx* Sfx = UEyeSfx::Get(P)) { Sfx->Play2D(N, V, Pt); } }

		enum EWar : int32 { March = 0, Fight, Take, Bell };
		enum EDesert : int32 { Order = 0, Minds, Node, Keep, Free };

		void War(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
		{
			const FVector Me = P->GetActorLocation();
			const float X = Me.X / VoxelSize - S.C.X;
			SpawnT -= Dt;
			const int32 Were = S.Foes.Num(), Down = Were - Alive(S.Foes);
			if (S.Step == Fight) { Killed += Down; }
			if (S.Step <= Take && SpawnT <= 0.f)
			{
				// la battaglia non si ferma: chi cade viene rimpiazzato
				SpawnT = 6.f;
				if (Alive(S.Pals) < 4) { Friends(P, W, 2, LineX - 12.f, S.Step >= Take ? PostX - 4.f : LineX + 22.f); }
				if (S.Step == Fight && S.Foes.Num() < 5 && Killed < 14) { Foes(P, W, 2, PostX - 4.f, false); }
			}
			switch (S.Step)
			{
			case March:
				if (S.T < 0.1f) { return; }
				if (S.Hold == 0.f) { S.Hold = 1.f; Friends(P, W, 4, LineX - 4.f, LineX + 12.f); Foes(P, W, 5, PostX - 22.f, false); SpawnT = 6.f; Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("BENVENUTO DI SOPRA. LA VEDI QUELLA CAMPANA? OGGI E' DEI FEDELI. STASERA E' NOSTRA."), 5.f); Say(TEXT("NOVE"), TEXT("QUANTE VOLTE L'ABBIAMO PRESA?"), 3.f); Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("NON SI CONTANO. CORRI."), 3.f); }
				if (X > LineX - 6.f) { Killed = 0; Go(2, Fight, true); }
				break;
			case Fight:
				if (Killed >= 10 || X > PostX - 8.f) { Go(2, Take, true); Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("CEDONO! TUTTI ALLA CAMPANA! STAI SOTTO LA BANDIERA!"), 3.5f); }
				break;
			case Take:
			{
				const bool bIn = FVector::Dist2D(Me, Mast()) < (PostR - 1) * VoxelSize;
				int32 Near = 0;
				for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { Near += E.IsValid() && !E->IsDead() && FVector::Dist2D(E->GetActorLocation(), Mast()) < PostR * VoxelSize; }
				S.Hold = FMath::Clamp(S.Hold + (bIn ? (Near > 1 ? 0.35f : 1.f) : -0.5f) * Dt / 12.f, 0.f, 1.f);
				if (S.Hold >= 1.f)
				{
					Flag(W, NeonRed);
					Sound(P, TEXT("bandiera_su"), 1.f, 1.f); Sound(P, TEXT("bell"), 1.f, 0.6f);
					Go(2, Bell, true);
					Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("PRESA! SCRIVETELO: OGGI ABBIAMO VINTO NOI."), 4.f);
					EyeReward::Show(P, EyeReward::Great, TEXT("AVAMPOSTO PRESO"), TEXT("LA CAMPANA E' DELL'OCCHIO"), FLinearColor(1.f, 0.3f, 0.2f));
				}
				break;
			}
			case Bell:
				if (S.T > 9.f) { ShowTitle(TEXT("DISERTORE"), TEXT("CAPITOLO 3")); Go(3, Order, true); }
				break;
			default: break;
			}
		}

		void Desert(AEyeSurvivor* P, AEyeVoxelWorld* W, float Dt)
		{
			const FVector Me = P->GetActorLocation();
			switch (S.Step)
			{
			case Order:
				if (S.Hold == 0.f && S.T > 4.f)
				{
					S.Hold = 0.01f;
					for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid()) { E->Destroy(); } }
					S.Foes.Reset();
					Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("ORDINE DALL'ALTO: L'AVAMPOSTO SI RESTITUISCE ALL'ALBA. IN FILA, SI RIENTRA."), 5.f);
					Say(TEXT("NOVE"), TEXT("LO ABBIAMO APPENA PRESO."), 2.8f);
					Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("E DOMANI LO RIPRENDIAMO. COSI' LA GUERRA NON FINISCE, E NESSUNO RESTA SENZA LAVORO."), 5.f);
					Say(TEXT("VOCE ALLA RADIO"), TEXT("ADESSO HAI VISTO. CENTOMILA ANNI COSI'. PUOI RIENTRARE IN FILA... O PUOI RESTARE."), 5.f);
				}
				if (S.T > 12.f && FVector::Dist2D(Me, Mast()) < 420.f && Holding(P, Dt, 1.8f, TEXT("TIENI F   RESTA")))
				{
					Say(TEXT(""), TEXT("NO."), 2.5f);
					Go(3, Minds, true);
				}
				break;
			case Minds:
			{
				if (S.T > 2.f && S.Wave != 30)
				{
					S.Wave = 30; S.Hacked = 0;
					for (int32 k = 0; k < 2; ++k) { if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Ground(W, PostX - 10.f, k ? 3.f : -3.f), 0)) { E->NpcName = k ? TEXT("UNITA' 31") : TEXT("UNITA' 30"); E->SetPost(Ground(W, PostX - 4.f, k ? 4.f : -4.f), 0.f, true, true); S.Foes.Add(E); } }
					Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("UNITA' SENZA NUMERO, CONSEGNA L'ARMA. TRENTA, TRENTUNO: PORTATEMELA."), 4.f);
					Say(TEXT("VOCE ALLA RADIO"), TEXT("NON SPARARE. APRI LE LORO TESTE E LASCIA ENTRARE UN PO' DI SILENZIO."), 4.5f);
				}
				if (S.Wave != 30) { break; }
				AEyeTerraEnemy* Best = nullptr;
				float Bd = 360.f;
				int32 Left = 0;
				for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead() && !E->IsAlly()) { ++Left; const float D = FVector::Dist2D(E->GetActorLocation(), Me); if (D < Bd) { Bd = D; Best = E.Get(); } } }
				if (Best && Holding(P, Dt, 1.3f, TEXT("TIENI F   ENTRA NELLA SUA MENTE")))
				{
					Best->Recruit(P);
					Sound(P, TEXT("power_hack"), 1.f, 1.f);
					if (AEyeTerraFX* FX = AEyeTerraFX::Get(P)) { FX->Sparks(Best->GetHeadLocation(), FVector(0.f, 0.f, 1.f), 40, FLinearColor(0.4f, 0.9f, 1.f), 500.f); }
					++S.Hacked; --Left;
					Say(*Best->NpcName, S.Hacked == 1 ? TEXT("NON SENTO PIU' L'ORDINE. NON SENTO PIU' NIENTE. E' BELLISSIMO.") : TEXT("DOVE CI METTIAMO?"), 3.5f);
				}
				if (!Left && S.T > 4.f)
				{
					Say(TEXT("SERGENTE DELL'OCCHIO"), TEXT("CHE COSA SEI TU? ...RITIRATA! QUI C'E' UNO CHE PARLA DENTRO!"), 4.f);
					Go(3, Node, true);
				}
				break;
			}
			case Node:
				if (FVector::Dist2D(Me, Mast()) < 420.f && Holding(P, Dt, 3.f, TEXT("TIENI F   ACCENDI IL NODO")))
				{
					{
						EyeNet::FApplyScope Here;
						for (int32 z = 0; z < 15; ++z) { Put(W, PostX, 0, PostZ + z, z % 3 == 1 ? (uint8)NeonCyan : (uint8)Electronics); }
						for (int32 a = 0; a < 40; ++a) { const float An = a * PI / 20.f; Put(W, PostX + FMath::RoundToInt(FMath::Cos(An) * 5.f), FMath::RoundToInt(FMath::Sin(An) * 5.f), PostZ - 1, NeonCyan); }
					}
					Flag(W, NeonCyan);
					Sound(P, TEXT("power_eye"), 1.f, 0.7f); Sound(P, TEXT("bell"), 1.f, 1.f);
					Say(TEXT("VOCE ALLA RADIO"), TEXT("UN NODO. FINCHE' E' ACCESO, QUESTO POSTO E' TUO E NON TORNA INDIETRO. LI SENTI? ARRIVANO TUTTI."), 5.f);
					Go(3, Keep); S.Wave = 0; Foes(P, W, 5, PostX + 34.f, true);
				}
				break;
			case Keep:
				if (S.T > 1.f && !Alive(S.Foes, 100.f))
				{
					if (++S.Wave < 3) { Foes(P, W, 4 + S.Wave * 2, PostX + 36.f, true); Sound(P, TEXT("ship_horn"), 0.8f, 0.8f); }
					else
					{
						ShowTitle(TEXT("IL PRIMO NODO"), TEXT("LA GUERRA SI RIPRENDE TUTTO, TRANNE QUELLO CHE TIENI TU"));
						EyeReward::Show(P, EyeReward::Epic, TEXT("NODO ACCESO"), TEXT("QUESTO POSTO NON TORNA INDIETRO"), FLinearColor(0.3f, 0.95f, 1.f));
						Say(TEXT("NOVE"), TEXT("E ADESSO?"), 2.5f);
						Say(TEXT("VOCE ALLA RADIO"), TEXT("ADESSO C'E' UNA REGINA CHE DEVI CONOSCERE. MA NON OGGI. OGGI GUARDA LA TUA BANDIERA."), 5.f);
						Go(3, Free);
					}
				}
				break;
			case Free:
				if (S.T > 11.f && !S.Lines.Num())
				{
					Save(4, 0);
					if (GConfig && !Test()) { GConfig->SetInt(Section, TEXT("StoriaNodi"), 1, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
					S.Chapter = 4; S.Step = 0; S.bOn = false;
					P->ShowMessage(TEXT("CAPITOLO 4, IL NIDO: ANCORA IN COSTRUZIONE. INTANTO LA GUERRA E' TUTTA TUA"), 8.f, true);
				}
				break;
			default: break;
			}
		}

		void Load(AEyeSurvivor* P, AEyeVoxelWorld* W, int32 Chapter, int32 Step)
		{
			// il mondo attorno si prepara: si resta sospesi nel buio
			S.Screen = EScreen::Black; S.bLock = true;
			P->Teleport(At(105.f, 0.f, 60.f + S.Top - S.C.Z));
			const bool bThere = EyeAwakening::Ready(W) && (Chapter < 2 || (W->IsAreaReady(At(PostX, 0.f), 1) && W->IsAreaReady(At(LineX, 0.f), 1)));
			if (!bThere) { if (S.T > 90.f) { UE_LOG(LogTemp, Warning, TEXT("EyeStoria: il terreno non arriva, si gioca senza")); S = FState(); S.bAsked = true; S.World = P->GetWorld(); P->Teleport(P->GetBirthPoint()); } return; }
			EyeAwakening::Build(P, W);
			S.bBuilt = true;
			S.Chapter = Chapter; S.Step = Step; S.T = 0.f; S.Hold = 0.f;
			if (Chapter == 1 && Step < EyeAwakening::Hall) { S.Step = EyeAwakening::Boot; P->Teleport(At(4.f, 0.f, 0.1f)); return; }
			EyeAwakening::Resume(P);
			if (Chapter > 1)
			{
				S.bArmed = S.bGive = true; S.bLock = false;
				BuildPost(W);
				P->Teleport(Ground(W, Chapter == 3 ? PostX - 5.f : (Step > March ? LineX - 5.f : 172.f), 4.f));
				if (Chapter == 3) { Flag(W, NeonRed); }
			}
			if (Chapter > 1 || Step > EyeAwakening::Mind)
			{
				if (AEyeTerraEnemy* N = Spawn(P, EEyeEnemyKind::Bandit, P->GetActorLocation() + FVector(-90.f, 120.f, 4.f), 0)) { N->Recruit(P); N->NpcName = TEXT("NOVE"); S.Nine = N; }
			}
		}
		int32 WantCh = 0, WantSt = 0;
		float NineT = 0.f;
	}

	bool Test() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("EyeRisveglioTest")); return b; }
	FVector At(float X, float Y, float Z) { return FVector((S.C.X + X + 0.5f) * VoxelSize, (S.C.Y + Y + 0.5f) * VoxelSize, (S.C.Z + Z) * VoxelSize); }
	void Put(AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z, uint8 T) { W->SetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z), T); }
	uint8 Get(const AEyeVoxelWorld* W, int32 X, int32 Y, int32 Z) { return W->GetVoxel(FIntVector(S.C.X + X, S.C.Y + Y, S.C.Z + Z)) & 0x7F; }
	void Say(const TCHAR* Who, const TCHAR* Text, float Sec)
	{
		FLine L;
		L.Who = Who; L.Text = Text;
		L.Sec = Sec > 0.f ? Sec : 2.f + 0.055f * L.Text.Len();
		L.C = L.Who.IsEmpty() ? FLinearColor(0.55f, 0.93f, 1.f) : (L.Who.StartsWith(TEXT("SERGENTE")) ? FLinearColor(1.f, 0.42f, 0.3f) : (L.Who.StartsWith(TEXT("REGISTRAZIONE")) ? FLinearColor(1.f, 0.78f, 0.4f) : (L.Who.StartsWith(TEXT("VOCE")) ? FLinearColor(0.75f, 1.f, 0.7f) : FLinearColor(1.f, 0.66f, 0.42f))));
		S.Lines.Add(L);
	}
	void Quiet() { S.Lines.Reset(); S.LineT = 0.f; }
	void ShowTitle(const TCHAR* Big, const TCHAR* Small) { S.Title = Big; S.Sub = Small; S.TitleT = 0.f; }
	void Go(int32 Chapter, int32 Step, bool bRemember)
	{
		UE_LOG(LogTemp, Display, TEXT("EyeStoria: capitolo %d passo %d (dopo %.0f s)"), Chapter, Step, S.T);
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
		if (E && Soldier >= 0) { E->MakeSoldier(Soldier, Soldier == 0); }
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
	bool OwnsUse() { return S.bOn && S.bMineUse; }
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
		if (!GConfig) { return; }
		GConfig->SetInt(Section, TEXT("StoriaCapitolo"), 1, GGameUserSettingsIni);
		for (const TCHAR* K : { TEXT("StoriaPasso"), TEXT("StoriaNastri"), TEXT("StoriaNodi") }) { GConfig->SetInt(Section, K, 0, GGameUserSettingsIni); }
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	void Input(const AEyeSurvivor* P, FEyeSurvivorInput& In)
	{
		if (!S.bOn || !P) { return; }
		S.Move = In.Move; S.Look = In.Look; S.bUse = In.bUse; S.bJump = In.bJumpPressed;
		S.bAny = In.bJumpPressed || In.bUse || In.bFirePressed;
		if (S.bLock)
		{
			FEyeSurvivorInput Q;
			Q.bEscape = In.bEscape;
			In = Q;
			return;
		}
		if (S.bThird) { S.bThird = false; In.bThirdKey = true; }   // solo la prova
		if (S.bMineUse) { In.bUse = false; }
		if (S.Chapter == 1) { In.bCallShip = In.bShipEditor = In.bBuild = In.bMenuMap = false; }
		if (S.bArmed)
		{
			if (S.bGive) { In.SelectWeapon = 1; if (P->GetGunIndex() == 1) { S.bGive = false; } }
			return;
		}
		// finche' nessuno ti da' un'arma c'e' solo il piccone
		In.SelectWeapon = P->GetGunIndex() != 3 ? 3 : -1;
		In.Scroll = 0; In.PowerKey = -1;
		In.bGrenade = In.bAbility = In.bFactionKey = In.bPower = In.bNextPower = In.bCastPower = In.bReload = false;
	}

	void Tick(AEyeSurvivor* P, float Dt)
	{
		if (!P || !P->GetWorld() || !P->IsReady()) { return; }
		if (S.World.Get() != P->GetWorld()) { S = FState(); S.World = P->GetWorld(); }
		AEyeVoxelWorld* W = AEyeVoxelWorld::Get(P);
		if (!W) { return; }
		Dt = FMath::Min(Dt, 0.1f);
		S.Clock += Dt;
		if (!S.bAsked)
		{
			if (S.Clock < 0.3f) { return; }
			S.bAsked = true;
			WantCh = Wanted(P, WantSt);
			if (WantCh == 0) { return; }
			if (!EyeAwakening::FindPlace(W, P->GetBirthPoint())) { UE_LOG(LogTemp, Warning, TEXT("EyeStoria: nessun posto per la citta' sepolta")); return; }
			S.bOn = true; S.Chapter = 1; S.Step = EyeAwakening::Load; S.T = 0.f;
		}
		if (!S.bOn) { return; }
		S.T += Dt; S.BootT += Dt; S.LineT += Dt; if (S.TitleT >= 0.f) { S.TitleT += Dt; }
		S.White = FMath::Max(0.f, S.White - Dt * 1.6f);
		S.Prompt.Reset(); S.bMineUse = false;
		if (!S.bPromptOn) { S.PromptK = 0.f; }
		S.bPromptOn = false;
		if (S.Lines.Num() && S.LineT > S.Lines[0].Sec) { S.Lines.RemoveAt(0); S.LineT = 0.f; }
		if (AEyeTerraDirector* D = AEyeTerraDirector::Get(P)) { D->bSpawning = S.Chapter > 3; }   // qui dentro ci sono solo i nemici della storia

		if (S.Step == EyeAwakening::Load && !S.bBuilt) { Load(P, W, WantCh, WantSt); return; }
		if (P->IsDead()) { S.bWasDead = true; return; }
		if (S.bWasDead)
		{
			// la coscienza salta in un altro rottame
			S.bWasDead = false;
			S.White = 1.f;
			for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && S.Chapter == 1) { E->Destroy(); } }
			if (S.Chapter == 1) { S.Foes.Reset(); if (S.Step == EyeAwakening::Square) { S.Wave = 0; } if (S.Step == EyeAwakening::Brood || S.Step == EyeAwakening::Mother) { S.Step = EyeAwakening::Brood; S.Wave = 1; } S.T = 0.f; EyeAwakening::Resume(P); }
			else { P->Teleport(Ground(W, S.Chapter == 3 ? PostX - 6.f : LineX - 5.f, 4.f)); S.bGive = true; }
			Quiet();
			Say(TEXT(""), TEXT("UN ALTRO CORPO. UN ALTRO ME. FINCHE' QUALCUNO MI RICORDA, NON FINISCO."), 4.f);
		}
		if (Test()) { P->bGodMode = true; }
		// NOVE sta con te: se resta indietro ti raggiunge, se lo rompono si rimonta
		if (S.Chapter > 1 || S.Step > EyeAwakening::Mind)
		{
			AEyeTerraEnemy* N = S.Nine.Get();
			const FVector Back = P->GetActorLocation() - FRotator(0.f, P->GetView().Yaw, 0.f).Vector() * 170.f;
			if (N && !N->IsDead()) { NineT = 0.f; if (FVector::Dist(N->GetActorLocation(), P->GetActorLocation()) > 2600.f && W->GetVoxel(AEyeVoxelWorld::ToVoxel(Back + FVector(0.f, 0.f, 60.f))) == 0) { N->SetActorLocation(Back + FVector(0.f, 0.f, 6.f)); } }
			else if ((NineT += Dt) > 25.f)
			{
				NineT = 0.f;
				if (AEyeTerraEnemy* E = Spawn(P, EEyeEnemyKind::Bandit, Back + FVector(0.f, 0.f, 6.f), 0)) { E->Recruit(P); E->NpcName = TEXT("NOVE"); S.Nine = E; Say(TEXT("NOVE"), TEXT("MI SONO RIMONTATO. MANCA QUALCHE VITE."), 3.f); }
			}
		}
		if (S.Chapter > 1 && !S.bPost)
		{
			if (!W->IsAreaReady(At(PostX, 0.f), 1) || !W->IsAreaReady(At(LineX, 0.f), 1)) { return; }
			BuildPost(W);
		}
		if (S.Chapter == 1) { if (Test()) { EyeAwakening::Play(P, W); } EyeAwakening::Tick(P, W, Dt); }
		else if (S.Chapter == 2) { War(P, W, Dt); }
		else if (S.Chapter == 3) { Desert(P, W, Dt); }

		if (Test())
		{
			if (S.Chapter == 1) { return; }
			static int32 Seen = -1; static float Tt = 0.f, Kt = 0.f;
			const int32 Now = S.Chapter * 100 + S.Step;
			if (Seen != Now) { Seen = Now; Tt = Kt = 0.f; }
			const float Was = Tt; Tt += Dt; Kt += Dt;
			auto Once = [&](float T) { return Was < T && Tt >= T; };
			auto Kill = [&](float Every) { if (Kt > Every) { Kt = 0.f; for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead()) { E->DebugKill(FVector(-1.f, 0.f, 0.3f)); break; } } } };
			switch (Now)
			{
			case 200: if (Once(1.f)) { P->Teleport(Ground(W, 190.f, 3.f)); P->SetView(0.f, 2.f); } if (Once(4.f)) { Snap(TEXT("30guerra")); } if (Once(4.4f)) { S.bThird = true; P->SetView(150.f, -8.f); } if (Once(5.6f)) { Snap(TEXT("38fuori")); } if (Once(6.4f)) { S.bThird = true; P->SetView(0.f, 2.f); P->Teleport(Ground(W, LineX + 1.f, 6.f)); } break;
			case 201: if (Once(4.f)) { Snap(TEXT("31trincea")); } if (Tt > 5.f) { Kill(0.7f); } break;
			case 202: if (Once(1.f)) { P->Teleport(Ground(W, PostX - 9.f, 6.f)); P->SetView(-20.f, 14.f); } if (Once(4.f)) { Snap(TEXT("32campana")); } break;
			case 203: if (Once(2.f)) { Snap(TEXT("33presa")); } break;
			case 300: if (Once(8.f)) { P->Teleport(Mast() + FVector(-190.f, 0.f, 0.f)); P->SetView(180.f, 0.f); Snap(TEXT("34ordine")); } break;
			case 301: if (Once(6.f)) { Snap(TEXT("35menti")); } if (Tt > 7.f) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead() && !E->IsAlly()) { P->Teleport(E->GetActorLocation() + FVector(-170.f, 0.f, 4.f)); P->SetView(0.f, 0.f); break; } } } break;
			case 302: if (Once(1.f)) { P->Teleport(Mast() + FVector(-190.f, 60.f, 0.f)); P->SetView(-15.f, 25.f); } break;
			case 303: if (Once(1.f)) { P->Teleport(Ground(W, PostX + 9.f, 5.f)); P->SetView(0.f, 2.f); } if (Once(5.f)) { Snap(TEXT("36difesa")); } if (Tt > 6.f) { Kill(0.6f); } break;
			case 304: if (Once(1.f)) { P->Teleport(Ground(W, PostX - 12.f, 8.f)); P->SetView(-25.f, 12.f); } if (Once(3.f)) { Snap(TEXT("37nodo")); } break;
			default: break;
			}
			if (!S.bOn) { UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: OK tre capitoli in %.0f s"), S.Clock); UE_LOG(LogTemp, Display, TEXT("EyeRisveglioTest: FINE")); FGenericPlatformMisc::RequestExit(false); }
		}
	}

	bool GetGoal(FVector& Out)
	{
		if (!S.bOn || S.bLock) { return false; }
		if (S.Chapter == 1) { return EyeAwakening::Goal(Out); }
		if (!S.bPost) { return false; }
		if (S.Chapter == 2 && S.Step == March) { Out = At(LineX, 0.f, PostZ + 2.f); return true; }
		if (S.Chapter == 3 && S.Step == Minds) { for (const TWeakObjectPtr<AEyeTerraEnemy>& E : S.Foes) { if (E.IsValid() && !E->IsDead() && !E->IsAlly()) { Out = E->GetHeadLocation(); return true; } } }
		Out = Mast() + FVector(0.f, 0.f, 200.f);
		return true;
	}

	bool GetPanel(const AEyeSurvivor* P, FString& OutTitle, TArray<FString>& Out, float& OutBar)
	{
		Out.Reset();
		OutBar = -1.f;
		if (!S.bOn || !P || S.Screen != EScreen::None) { return false; }
		OutTitle = FString::Printf(TEXT("CAPITOLO %d   %s"), S.Chapter, GChapters[FMath::Clamp(S.Chapter, 0, 7)].Name);
		if (S.Chapter == 1) { EyeAwakening::Panel(Out, OutBar); }
		else if (S.Chapter == 2)
		{
			switch (S.Step)
			{
			case March: Out = { TEXT("RAGGIUNGI LA TRINCEA") }; break;
			case Fight: Out = { TEXT("ROMPI LA LORO LINEA"), FString::Printf(TEXT("FEDELI CADUTI  %d / 10"), FMath::Min(Killed, 10)) }; OutBar = Killed / 10.f; break;
			case Take: Out = { TEXT("PRENDI L'AVAMPOSTO DELLA CAMPANA"), TEXT("RESTA SOTTO LA BANDIERA") }; OutBar = S.Hold; break;
			default: Out = { TEXT("L'AVAMPOSTO E' PRESO") }; break;
			}
		}
		else if (S.Chapter == 3)
		{
			switch (S.Step)
			{
			case Order: Out = { TEXT("RESTITUIRE L'AVAMPOSTO?"), TEXT("SE NON SEI D'ACCORDO, VA' ALLA BANDIERA E TIENI F") }; break;
			case Minds: Out = { TEXT("NON SPARARE: ENTRA NELLA LORO MENTE"), FString::Printf(TEXT("ROBOT LIBERATI  %d / 2"), S.Hacked) }; break;
			case Node: Out = { TEXT("ACCENDI IL NODO SULL'ASTA DELLA BANDIERA") }; OutBar = S.PromptK; break;
			case Keep: Out = { TEXT("DIFENDI IL NODO"), FString::Printf(TEXT("ONDATA %d / 3"), FMath::Min(S.Wave + 1, 3)) }; break;
			default: Out = { TEXT("IL PRIMO NODO E' ACCESO") }; break;
			}
		}
		return Out.Num() > 0;
	}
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
		for (int32 k = 0; k < 5; ++k) { const float A = 0.16f, D = Lid + (k + 1) * 14.f * U; DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, 0.f, W, D); DrawRect(FLinearColor(0.f, 0.f, 0.f, A), 0.f, H - D, W, D); }
		Boot(W * 0.06f, H * 0.16f, 0.8f * U, 44.f * U);
		break;
	}
	default: break;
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
		const float Sc = 0.72f * U, Max = W * 0.56f, A = FMath::Clamp(St.LineT * 5.f, 0.f, 1.f);
		TArray<FString> Rows;
		{
			TArray<FString> Words;
			L.Text.ParseIntoArray(Words, TEXT(" "));
			FString R;
			for (const FString& Q : Words) { const FString Try = R.IsEmpty() ? Q : R + TEXT(" ") + Q; if (TextWidth(Try, Sc) > Max && !R.IsEmpty()) { Rows.Add(R); R = Q; } else { R = Try; } }
			if (!R.IsEmpty()) { Rows.Add(R); }
		}
		float Wd = L.Who.IsEmpty() ? 0.f : TextWidth(L.Who, 0.5f * U);
		for (const FString& R : Rows) { Wd = FMath::Max(Wd, TextWidth(R, Sc)); }
		const float Hh = (L.Who.IsEmpty() ? 14.f : 38.f) * U + Rows.Num() * 34.f * U, Y0 = H * 0.80f - Hh;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f * A), W * 0.5f - Wd * 0.5f - 24.f * U, Y0, Wd + 48.f * U, Hh);
		DrawRect(FLinearColor(L.C.R, L.C.G, L.C.B, A), W * 0.5f - Wd * 0.5f - 24.f * U, Y0, 3.f * U, Hh);
		float Y = Y0 + 5.f * U;
		if (!L.Who.IsEmpty()) { Text(L.Who, W * 0.5f, Y, L.C, 0.5f * U, true); Y += 24.f * U; }
		for (const FString& R : Rows) { Text(R, W * 0.5f, Y, L.Who.IsEmpty() ? L.C : FLinearColor(0.95f, 0.93f, 0.88f), Sc, true); Y += 34.f * U; }
	}
	// il tasto
	if (!St.Prompt.IsEmpty())
	{
		const float Sc = 0.7f * U, Wd = TextWidth(St.Prompt, Sc), Y = H * 0.635f;
		DrawRect(FLinearColor(0.f, 0.02f, 0.03f, 0.72f), W * 0.5f - Wd * 0.5f - 22.f * U, Y, Wd + 44.f * U, 44.f * U);
		Text(St.Prompt, W * 0.5f, Y + 7.f * U, Ice, Sc, true);
		if (St.PromptK > 0.f) { DrawRect(Ice, W * 0.5f - Wd * 0.5f - 22.f * U, Y + 41.f * U, (Wd + 44.f * U) * St.PromptK, 4.f * U); }
	}
	return St.Screen != EScreen::None;
}
